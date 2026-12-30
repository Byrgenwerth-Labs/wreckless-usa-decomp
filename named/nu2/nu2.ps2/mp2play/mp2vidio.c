#include "mp2play.h"

#define MP2VIDIO_FILE "..\\nu2.ps2\\mp2play\\mp2vidio.c"

/* DMAC enable and channel control bits (our names). */
#define DMAC_SUSPEND (1 << 16)
#define CHCR_MEM_TO_IPU 1
#define CHCR_CHAIN (1 << 2)
#define CHCR_START (1 << 8)

/* Our name: tests whether circular index i lies within [start, start + len) mod size. */
#define IsInRegion(i, start, len, size) \
    (0 <= (((i) + (size) - (start)) % (size)) && \
     (((i) + (size) - (start)) % (size)) < (len))

/* Return nonzero if circular byte position tgt falls inside [pos, pos + len) mod size. */
inline int IsPtsInRegion(int tgt, int pos, int len, int size)
{
    return (tgt + size - pos) % size < len;
}

/* Convert a DMA address in the video input ring buffer to its element index. */
inline int getFIFOindex(ViBuf *f, void *addr)
{
    if (addr == DmaAddr(f->tag + (f->n + 1))) {
        return 0;
    } else {
        return ((u_int)addr - (u_int)f->data) / VIBUF_ELM_SIZE;
    }
}

/* Write a source-chain DMA tag (64-bit low half: qwc, id, and address). */
inline void scTag2(u_long128 *q, void *addr, u_int id, u_int qwc)
{
    Mp2DmaTag *val = (Mp2DmaTag *)q;

    val->lo = ((u_long)(u_int)addr << 32) | ((u_long)id << 28) | (u_long)qwc;
}

/* Safely write DMAC channel 3 CHCR while interrupts are disabled and DMA is suspended. */
void setD3_CHCR(u_int val)
{
    DIntr();
    *D_ENABLEW = (*D_ENABLER) | DMAC_SUSPEND;
    *D3_CHCR = val;
    *D_ENABLEW = (*D_ENABLER) & ~DMAC_SUSPEND;
    EIntr();
}

/* Safely write DMAC channel 4 CHCR while interrupts are disabled and DMA is suspended. */
void setD4_CHCR(u_int val)
{
    DIntr();
    *D_ENABLEW = (*D_ENABLER) | DMAC_SUSPEND;
    *D4_CHCR = val;
    *D_ENABLEW = (*D_ENABLER) & ~DMAC_SUSPEND;
    EIntr();
}

/* Reset the video input ring buffer, clear timestamps, rebuild DMA tags, and initialize channel 4. */
int viBufReset(ViBuf *f)
{
    int i;

    f->isActive = 1;
    f->dmaStart = 0;
    f->dmaN = 0;
    f->readBytes = 0;
    f->count_ts = 0;
    f->wt_ts = 0;

    for (i = 0; i < f->n_ts; i++) {
        f->ts[i].pts = TS_NONE;
        f->ts[i].dts = TS_NONE;
        f->ts[i].pos = 0;
        f->ts[i].len = 0;
    }

    for (i = 0; i < f->n; i++) {
        scTag2(
            (u_long128 *)(f->tag + i),
            DmaAddr(f->data + (VIBUF_ELM_SIZE / 16) * i),
            DMA_ID_REF,
            VIBUF_ELM_SIZE / 16);
    }
    scTag2(
        (u_long128 *)(f->tag + i),
        DmaAddr(f->tag),
        DMA_ID_NEXT,
        0);

    *D4_QWC = 0;
    *D4_MADR = (u_int)DmaAddr(f->data);
    *D4_TADR = (u_int)DmaAddr(f->tag);
    setD4_CHCR(CHCR_CHAIN | CHCR_MEM_TO_IPU);

    return 1;
}

/* Compute up to two contiguous free write spans in the video input ring buffer. */
void viBufBeginPut(ViBuf *f, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int es;
    int en;
    int fs;
    int used;

    WaitSema(f->sema);

    used = f->dmaN + 2;
    fs = (f->dmaStart + f->dmaN) * VIBUF_ELM_SIZE + f->readBytes;
    en = (f->n - used) * VIBUF_ELM_SIZE - f->readBytes;
    es = fs % f->buffSize;

    if (f->buffSize - es >= en) {
        *ptr0 = (u_char *)f->data + es;
        *len0 = en;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = (u_char *)f->data + es;
        *len0 = f->buffSize - es;
        *ptr1 = (u_char *)f->data;
        *len1 = en - (f->buffSize - es);
    }

    SignalSema(f->sema);
}

/* Commit bytes written to the video input ring buffer. */
void viBufEndPut(ViBuf *f, int size)
{
    WaitSema(f->sema);

    f->readBytes += size;
    f->totalBytes += size;

    SignalSema(f->sema);
}

/* Reclaim completed DMA chunks, chain newly filled chunks as DMA tags, and resume channel 4. */
int viBufAddDMA(ViBuf *f)
{
    int i;
    int index;
    int id;
    int dman;
    int d4done;
    int oldTag;
    int isNewdata = 0;
    int start;
    u_int d4chcr;

    WaitSema(f->sema);

    if (!f->isActive) {
        NuErrorProlog(MP2VIDIO_FILE, 269)("DMA ADD not active\n");
        return 0;
    }

    setD4_CHCR(CHCR_CHAIN | CHCR_MEM_TO_IPU);
    d4chcr = *D4_CHCR;

    index = getFIFOindex(f, (void *)*D4_MADR);
    d4done = (index + f->n - f->dmaStart) % f->n;
    f->dmaStart = (f->dmaStart + d4done) % f->n;
    f->dmaN -= d4done;

    start = (f->dmaStart + f->dmaN) % f->n;
    dman = f->readBytes / VIBUF_ELM_SIZE;
    f->readBytes -= dman * VIBUF_ELM_SIZE;

    if (dman > 0) {
        int lastOffset = f->n - 1;

        isNewdata = 1;
        oldTag = (f->dmaStart + f->dmaN + lastOffset) % f->n;
        scTag2(
            (u_long128 *)(f->tag + oldTag),
            f->data + (VIBUF_ELM_SIZE / 16) * oldTag,
            DMA_ID_REF,
            VIBUF_ELM_SIZE / 16);
    }

    for (i = 0, index = start; i < dman; i++) {
        id = (i == dman - 1) ? DMA_ID_REFE : DMA_ID_REF;
        scTag2(
            (u_long128 *)(f->tag + index),
            f->data + (VIBUF_ELM_SIZE / 16) * index,
            id,
            VIBUF_ELM_SIZE / 16);
        index = (index + 1) % f->n;
    }

    f->dmaN += dman;

    if (f->dmaN) {
        if (isNewdata) {
            d4chcr = (d4chcr & 0x0fffffff) | (DMA_ID_REF << 28);
        }
        setD4_CHCR(d4chcr | CHCR_START);
    }

    SignalSema(f->sema);
    return 1;
}

/* Roll back and restart IPU/DMAC channels 3 and 4 from the saved environment. */
int viBufRestartDMA(ViBuf *f)
{
    int bp = f->env.ipubp & 0x7f;
    int fp = (f->env.ipubp >> 16) & 0x3;
    int ifc = (f->env.ipubp >> 8) & 0xf;
    u_int d4madr_next = f->env.d4madr - ((fp + ifc) << 4);
    u_int d4qwc_next = f->env.d4qwc + (fp + ifc);
    u_int d4tadr_next = f->env.d4tadr;
    u_int d4chcr_next = f->env.d4chcr | CHCR_START;
    int index;
    int index_next;
    int id;

    WaitSema(f->sema);

    if (d4madr_next < (u_int)f->data) {
        d4qwc_next = ((u_int)f->data - d4madr_next) >> 4;
        d4madr_next += f->n * VIBUF_ELM_SIZE;
        d4tadr_next = (u_int)DmaAddr(f->tag);
        id = (f->env.d4madr == (u_int)f->data
            || f->env.d4madr == (u_int)f->data + f->n * VIBUF_ELM_SIZE)
            ? DMA_ID_REFE : DMA_ID_REF;
        d4chcr_next = (f->env.d4chcr & 0x0fffffff) | (id << 28) | CHCR_START;

        if (!IsInRegion(0, f->dmaStart, f->dmaN, f->n)) {
            f->dmaStart = f->n - 1;
            f->dmaN++;
        }
    } else {
        index = getFIFOindex(f, (void *)f->env.d4madr);
        index_next = getFIFOindex(f, (void *)d4madr_next);

        if (index != index_next) {
            d4tadr_next = (u_int)DmaAddr(f->tag + index);
            d4qwc_next = ((u_int)(f->data + (VIBUF_ELM_SIZE / 16) * index) - d4madr_next) >> 4;
            id = (((u_int)f->data + (f->env.d4madr - (u_int)f->data) % (u_int)(f->n * VIBUF_ELM_SIZE))
                == (u_int)(f->data + (VIBUF_ELM_SIZE / 16) * ((f->dmaStart + f->dmaN) % f->n)))
                ? DMA_ID_REFE : DMA_ID_REF;
            d4chcr_next = (f->env.d4chcr & 0x0fffffff) | (id << 28) | CHCR_START;

            if (!IsInRegion(index_next, f->dmaStart, f->dmaN, f->n)) {
                f->dmaStart = index_next;
                f->dmaN++;
            }
        }
    }

    if (f->env.d3madr && f->env.d3qwc) {
        *D3_MADR = f->env.d3madr;
        *D3_QWC = f->env.d3qwc;
        setD3_CHCR(f->env.d3chcr | CHCR_START);
    }

    if (f->dmaN) {
        while ((int)*IPU_CTRL < 0) {
        }
        *IPU_CMD = bp;
        while ((int)*IPU_CTRL < 0) {
        }
    }

    *D4_MADR = d4madr_next;
    *D4_TADR = d4tadr_next;
    *D4_QWC = d4qwc_next;

    if (f->dmaN) {
        setD4_CHCR(d4chcr_next);
    }

    *IPU_CTRL = f->env.ipuctrl;
    f->isActive = 1;

    SignalSema(f->sema);
    return 1;
}

/* Round buffered byte count up to a multiple of VIBUF_ELM_SIZE so remaining data can be DMA'd. */
void viBufFlush(ViBuf *f)
{
    WaitSema(f->sema);

    f->readBytes = ((f->readBytes + VIBUF_ELM_SIZE - 1) / VIBUF_ELM_SIZE) * VIBUF_ELM_SIZE;

    SignalSema(f->sema);
}

/* Trim or invalidate existing timestamp entries overlapped by a newly written region. */
int viBufModifyPts(ViBuf *f, TimeStamp *new_ts)
{
    int rd = (f->wt_ts - f->count_ts + f->n_ts) % f->n_ts;
    int datasize = f->n * VIBUF_ELM_SIZE;
    int loop = 1;

    if (f->count_ts > 0) {
        while (loop) {
            TimeStamp *ts = &f->ts[rd];

            if (ts->len == 0 || new_ts->len == 0) {
                break;
            }
            if (IsPtsInRegion(ts->pos, new_ts->pos, new_ts->len, datasize)) {
                int overlap = MP2_MIN(new_ts->pos + new_ts->len - ts->pos, ts->len);

                ts->pos = (ts->pos + overlap) % datasize;
                ts->len -= overlap;

                if (ts->len == 0) {
                    if (ts->pts >= 0) {
                        ts->pts = TS_NONE;
                        ts->dts = TS_NONE;
                        ts->pos = 0;
                        ts->len = 0;
                    }
                    f->count_ts = MAX(f->count_ts - 1, 0);
                }
            } else {
                loop = 0;
            }
            rd = (rd + 1) % f->n_ts;
        }
    }

    return 0;
}

/* Look up and consume the presentation and decode timestamps matching the current DMA/IPU position. */
int viBufGetTs(ViBuf *f, TimeStamp *ts)
{
    u_int d4madr = *D4_MADR;
    u_int ipubp = *IPU_BP;
    int bp = f->env.ipubp & 0x7f;
    int fp = (ipubp >> 16) & 0x3;
    int ifc = (ipubp >> 8) & 0xf;
    u_int d4madr_next = d4madr - ((fp + ifc) << 4);
    int datasize = f->n * VIBUF_ELM_SIZE;
    int isCleared = 0;
    int dmapos;
    int write;
    int len;
    int i;

    WaitSema(f->sema);

    ts->pts = TS_NONE;
    ts->dts = TS_NONE;

    dmapos = (d4madr_next + (bp >> 3) + datasize - (u_int)f->data) % datasize;
    len = f->count_ts;
    write = f->wt_ts;

    for (i = 0; i < len && !isCleared; i++) {
        int index = (write - len + f->n_ts + i) % f->n_ts;

        if (IsPtsInRegion(dmapos, f->ts[index].pos, f->ts[index].len, datasize)) {
            ts->pts = f->ts[index].pts;
            ts->dts = f->ts[index].dts;
            isCleared = 1;
            f->ts[index].pts = TS_NONE;
            f->ts[index].dts = TS_NONE;
            f->count_ts -= MP2_MIN(1, f->count_ts);
        }
    }

    SignalSema(f->sema);
    return 1;
}

/* Mark the current video output buffer slot full and advance the write cursor with interrupts disabled. */
void voBufIncCount(VoBuf *f)
{
    DIntr();

    f->tag[f->write].status = VOBUF_STATUS_FULL;
    f->count++;
    f->write = (f->write + 1) % f->size;

    EIntr();
}

/* Initialize a video input ring buffer, create its semaphore, reset DMA/timestamp state, and zero totalBytes. */
int viBufCreate(ViBuf *f, u_long128 *data, sceDmaTag *tag, int size, TimeStamp *ts, int n_ts)
{
    struct SemaParam param;

    f->data = data;
    f->tag = UncachedAddr(tag);
    f->n = size;
    f->buffSize = size * VIBUF_ELM_SIZE;

    f->ts = ts;
    f->n_ts = n_ts;

    param.initCount = 1;
    param.maxCount = 1;
    f->sema = CreateSema(&param);

    viBufReset(f);

    f->totalBytes = 0;

    return 1;
}

/* Stop channel 4 DMA, clear its registers, and delete the video input buffer semaphore. */
int viBufDelete(ViBuf *f)
{
    setD4_CHCR(CHCR_CHAIN | CHCR_MEM_TO_IPU);
    *D4_QWC = 0;
    *D4_MADR = 0;
    *D4_TADR = 0;

    DeleteSema(f->sema);

    return 1;
}

/* Stop DMAC channels 4 and 3 after draining the IPU output FIFO and save their state. */
int viBufStopDMA(ViBuf *f)
{
    WaitSema(f->sema);

    f->isActive = 0;

    setD4_CHCR(CHCR_CHAIN | CHCR_MEM_TO_IPU);
    f->env.d4madr = *D4_MADR;
    f->env.d4tadr = *D4_TADR;
    f->env.d4qwc = *D4_QWC;
    f->env.d4chcr = *D4_CHCR;

    while (*IPU_CTRL & 0xf0) {
    }

    setD3_CHCR(0);
    f->env.d3madr = *D3_MADR;
    f->env.d3qwc = *D3_QWC;
    f->env.d3chcr = *D3_CHCR;
    f->env.ipubp = *IPU_BP;
    f->env.ipuctrl = *IPU_CTRL;

    SignalSema(f->sema);

    return 1;
}

/* Return whether the video input buffer DMA is currently active. */
int viBufIsActive(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->isActive;

    SignalSema(f->sema);

    return ret;
}

/* Append a presentation/decode timestamp entry to the video input buffer if space permits. */
int viBufPutTs(ViBuf *f, TimeStamp *ts)
{
    int ret = 0;

    WaitSema(f->sema);

    if (f->count_ts < f->n_ts) {
        viBufModifyPts(f, ts);

        if (ts->pts >= 0 || ts->dts >= 0) {
            f->ts[f->wt_ts].pts = ts->pts;
            f->ts[f->wt_ts].dts = ts->dts;
            f->ts[f->wt_ts].pos = ts->pos;
            f->ts[f->wt_ts].len = ts->len;

            f->count_ts++;
            f->wt_ts = (f->wt_ts + 1) % f->n_ts;
        }
        ret = 1;
    }

    SignalSema(f->sema);

    return ret;
}

/* Return the total number of buffered bytes currently held in the video input buffer. */
int viBufCount(ViBuf *f)
{
    int ret;

    WaitSema(f->sema);

    ret = f->dmaN * VIBUF_ELM_SIZE + f->readBytes;

    SignalSema(f->sema);

    return ret;
}

/* Initialize a video output ring buffer and mark all tag slots empty. */
void voBufCreate(VoBuf *f, VoData *data, VoTag *tag, int size)
{
    int i;

    f->data = data;
    f->tag = tag;
    f->size = size;
    f->count = 0;
    f->write = 0;

    for (i = 0; i < size; i++) {
        f->tag[i].status = VOBUF_STATUS_EMPTY;
    }
}

/* Reset the video output buffer write index and frame count to zero. */
void voBufReset(VoBuf *f)
{
    f->count = 0;
    f->write = 0;
}

/* Return nonzero if the video output buffer is full. */
int voBufIsFull(VoBuf *f)
{
    return f->count == f->size;
}

/* Return a pointer to the next writable video output frame buffer, or NULL if full. */
VoData *voBufGetData(VoBuf *f)
{
    return voBufIsFull(f) ? NULL : &f->data[f->write];
}

/* Delete a video output buffer (no-op). */
void voBufDelete(VoBuf *f)
{
}

/* Return nonzero if the video output buffer is empty. */
int voBufIsEmpty(VoBuf *f)
{
    return f->count == 0;
}

/* Return a pointer to the oldest queued video output tag, or NULL if empty. */
VoTag *voBufGetTag(VoBuf *f)
{
    if (!voBufIsEmpty(f)) {
        return f->tag + ((f->write - f->count + f->size) % f->size);
    }
    return NULL;
}

/* Decrement the queued video output frame count if any frames are queued. */
void voBufDecCount(VoBuf *f)
{
    if (f->count > 0) {
        f->count--;
    }
}
