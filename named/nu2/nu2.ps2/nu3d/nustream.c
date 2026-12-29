#include "nustream.h"
#include "nucamera.h"
#include "numtx.h"
#include "numtl.h"
#include "nutex.h"
#include "nuvport.h"

#define NU_STREAM_FILE "..\\nu2.ps2\\nu3d\\nustream.c"
#define STREAM_ALIGN __attribute__((aligned(32)))
#define NU_STREAM_AUTO_PERIOD 10
#define NU_STREAM_AUTO_RANGE 1024
#define NU_STREAM_INIT_SIZE 1
#define NU_DMA_MARK_ZBUF 12
#define NU_DMA_MARK_END 13
#define NU_DMA_MARK_LOCAL 20
#define NU_DMA_MARK_LIGHT 21
#define NU_DMA_MARK_FX 23
#define NU_VU_LOCAL 0
#define NU_VU_VIEW 4
#define NU_VU_CLIP 8
#define NU_VU_MISC 12
#define NU_VU_FACEY 22
#define NU_VU_LIGHT_MODE 23
#define NU_VU_MTX_QWORDS 4
#define NU_LIGHT_QWORDS 7
#define NU_SPECULAR_QWORDS 5
#define NU_FX_QWORDS 4
#define NU_Z_PACKET_QWORDS 3
#define NU_Z_GIF_QWORDS 2
/* Guess from the factors used in FaceYDirStream, for GS 12.4 coordinates. */
#define NU_FACEY_WIDTH 640
#define NU_FACEY_HEIGHT 224
#define NU_GS_SUBPIXELS 16

static int nurndr_maxstreamsize = 0;
static int rndrstream_buffid = 0;
static float rndrstream_oldzfix = 0.0f;
short rndrstream_view_mtx_id = -1;
static int rndrstream_local_mtx_buffer_size = NU_STREAM_INIT_SIZE;
static int rndrstream_view_mtx_buffer_size = NU_STREAM_INIT_SIZE;
int rndrstream_local_mtx_id = -1;
static NUVEC rndrstream_specular_dir = { 0.0f, 0.0f, 1.0f };
static NUCOLOUR4 rndrstream_specular_intensity = { 1.0f, 1.0f, 1.0f, 0.0f };
static int force_fbmask = 0;
short rndrstream_scissor_id = -1;
short rndrstream_xyoffset_id = -1;
static int stream_start_offset = 0;
static int stream_start_automove = 0;
static int stream_start_automove_cnt = 0;
static int stream_start_automove_range = NU_STREAM_AUTO_RANGE;
int sortstreams_enabled = 1;

static u_char *rndrstream_a, *rndrstream_b;
static RNDRSTREAM rndrstreams[NU_MAX_STREAMS];
static RNDRSTREAM *sortstreams[NU_MAX_STREAMS];
static int numstreams;
static NUMTX rndrstream_zfix_mtx STREAM_ALIGN;
static NUMTX rndrstream_view_nozfix_mtx STREAM_ALIGN;
static NuLocalPacket rndrstream_local_mtx_buffer STREAM_ALIGN;
static NuViewPacket rndrstream_view_mtx_buffer_vpc STREAM_ALIGN;
static NuViewPacket rndrstream_view_mtx_buffer_scc STREAM_ALIGN;
static NuFaceYPacket rndrstream_facey_buffer STREAM_ALIGN;
static NuScissorPacket rndrstream_offscis_buff STREAM_ALIGN;
static NuFramePacket rndrstream_frame_buff STREAM_ALIGN;
static int rndrstream_clip_flag;
static NuSpecularPacket rndrstream_specular_buffer STREAM_ALIGN;
static VARIPTR rndrstream_specular_addr;
static NuFxPacket rndrstream_fx_mtx_buffer STREAM_ALIGN;
static u_long rndrstream_scissor, rndrstream_xyoffset;
static NuZPacket zbstatebuff STREAM_ALIGN;
static NUVEC nurndr_plbuff[3];

/* The original VU0 block moves use a bank of vector registers to hold
 * a packet between aligned quadword loads and stores. */
#define VU_PAIR(op, v, a, w, b, p) \
    __asm__(#op " $vf" #v ", " #a "(%0)\n\t" #op " $vf" #w ", " #b "(%0)" : : "r"(p))
#define VU_ONE(op, v, a, p) __asm__(#op " $vf" #v ", " #a "(%0)" : : "r"(p))
#define VU_BLOCK_2(op, p)  VU_PAIR(op, 1, 0, 2, 16, p)
#define VU_BLOCK_3(op, p)  VU_BLOCK_2(op, p); VU_ONE(op, 3, 32, p)
#define VU_BLOCK_4(op, p)  VU_BLOCK_2(op, p); VU_PAIR(op, 3, 32, 4, 48, p)
#define VU_BLOCK_6(op, p)  VU_BLOCK_4(op, p); VU_PAIR(op, 5, 64, 6, 80, p)
#define VU_BLOCK_7(op, p) \
    VU_ONE(op, 1, 0, p); VU_ONE(op, 2, 16, p); VU_ONE(op, 3, 32, p); VU_ONE(op, 4, 48, p); \
    VU_ONE(op, 5, 64, p); VU_ONE(op, 6, 80, p); VU_ONE(op, 7, 96, p)
#define VU_BLOCK_8(op, p)  VU_BLOCK_6(op, p); VU_PAIR(op, 7, 96, 8, 112, p)
#define VU_BLOCK_10(op, p) VU_BLOCK_8(op, p); VU_PAIR(op, 9, 128, 10, 144, p)
#define VU_COPY(n, dst, src) VU_BLOCK_##n(lqc2, src); VU_BLOCK_##n(sqc2, dst)
#define VU_COPY_FACEY(dst) VU_BLOCK_2(lqc2, &rndrstream_facey_buffer); VU_PAIR(sqc2, 1, 160, 2, 176, dst)

#define NU_PRIORITY_SYSTEM 0x7fffffff
#define NU_PRIORITY_3D 0x10000000
#define NU_PRIORITY_MATERIAL 0x01000000
#define NU_PRIORITY_EFFECT 0x00ffffff
#define NU_PRIORITY_2D 0x00100000
#define NU_STREAM_3D 0x3c
#define NU_STREAM_3D_LIT (NU_STREAM_3D | NU_STREAM_LIGHT)
#define NU_FRAME_TIME_SLOT 0
#define NU_DMA_CHAIN 1

/* Start a new frame and set PRMODECONT through the system stream. */
static void NuRndrInitStreams(void)
{
    RNDRSTREAM *rs;

    if (stream_start_automove) {
        if (!stream_start_automove_cnt) {
            stream_start_automove_cnt = NU_STREAM_AUTO_PERIOD;
            /* BUG (guess): a post-increment inside the wrap calculation.
             * The writes are unsequenced in C. This EE compiler keeps the
             * zero-divisor trap but stores the increment without wrapping. */
            stream_start_offset = stream_start_offset++ % stream_start_automove_range;
        }
        stream_start_automove_cnt--;
    }

    switch (rndrstream_buffid) {
    case 0:
        rndrstream_free.u8 = rndrstream_a + stream_start_offset;
        break;
    case 1:
        rndrstream_free.u8 = rndrstream_b + stream_start_offset;
        break;
    case 2:
        /* Guess: retain the current pointer. Normal swaps select 0 or 1. */
        break;
    }
    if (rndrstream_free.intaddr & NU_ALIGN_MASK)
        rndrstream_free.intaddr = NU_ALIGN16(rndrstream_free.intaddr);

    frame_base = rndrstream_free;
    rndrstream_start.voidptr = NULL;
    rndrstream_end.voidptr = NULL;
    txtrstream_start.voidptr = NULL;
    txtrstream_end.voidptr = NULL;
    NuRndrStreamResetStreams(1);

    rs = rndrstream_system;
    NuRndrStreamLink(rs);
    rs->ptr = vpDmaTag_CntEx(rs->ptr.voidptr, NU_VIF_FLUSHA, NU_VIF_DIRECT);
    rs->ptr.viftag--;
    rs->ptr = vtBeginDirect(rs->ptr.voidptr, 0);
    rs->ptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 0, 0, 0, 1, NU_GIF_AD);
    *rs->ptr.u64++ = 0;
    *rs->ptr.u64++ = NU_GS_PRMODECONT;
    rs->ptr = gsCloseGifPacket(rs->ptr.voidptr);
    rs->ptr = vtCloseDirect(rs->ptr.voidptr);
    vpDmaTag_Close(rs->ptr.voidptr);
    rndrstream_free = vpDmaTag_Next(rs->ptr.voidptr, NULL);

    NuMtxSetIdentity(&rndrstream_zfix_mtx);
}

/* Allocate one of the named built-in frame streams. */
static inline void AllocDefaultStream(RNDRSTREAM **stream, u_int pri, u_char *mpg, u_int flags)
{
    *stream = NuRndrStreamAllocStream(pri, mpg, flags);
}

/* Allocate both output buffers and the default set of rendering streams. */
void NuRndrStreamInit(int size)
{
    numstreams = 0;
    rndrstream_a = NuMemAllocFn(size, NU_STREAM_FILE, 589);
    rndrstream_b = NuMemAllocFn(size, NU_STREAM_FILE, 590);
    nurndr_maxstreamsize = size;

    AllocDefaultStream(&rndrstream_system, NU_PRIORITY_SYSTEM, NULL, 0);
    AllocDefaultStream(&rndrstream_mtl_sort, NU_PRIORITY_MATERIAL, NULL, NU_STREAM_3D_LIT);
    AllocDefaultStream(&rndrstream_faceon, NU_PRIORITY_MATERIAL, vu_load_faceon_mpg, NU_STREAM_3D);
    AllocDefaultStream(&rndrstream_3d_u, NU_PRIORITY_3D, vu_load_tricu_mpg, NU_STREAM_3D);
    AllocDefaultStream(&rndrstream_3d_l, NU_PRIORITY_3D, vu_load_tric_mpg, NU_STREAM_3D_LIT);
    AllocDefaultStream(&rndrstream_2d, NU_PRIORITY_2D, NULL, NU_STREAM_MATERIAL);
    AllocDefaultStream(&rndrstream_ptl, NU_PRIORITY_EFFECT, vu_load_ptl_mpg, NU_STREAM_3D);
    AllocDefaultStream(&rndrstream_fx, NU_PRIORITY_EFFECT, vu_load_fx_mpg, NU_STREAM_3D);
    AllocDefaultStream(&rndrstream_ot_sort, NU_PRIORITY_EFFECT, NULL, NU_STREAM_3D_LIT);
    rndrstream_buffid = 0;
    memset(rndrstream_a, 0, size);
    memset(rndrstream_b, 0, size);
    rndrstream_fx_microcode = vu_load_fx_mpg;
    NuRndrInitStreams();
}

/* Track the previous frame's size and start using the other output buffer. */
void NuRndrSwapStreamBuffers(void)
{
    switch (rndrstream_buffid) {
    case 0:
        rndrstream_used = rndrstream_free.u8 - (rndrstream_a + stream_start_offset);
        break;
    case 1:
        rndrstream_used = rndrstream_free.u8 - (rndrstream_b + stream_start_offset);
        break;
    }
    if (rndrstream_used > rndrstream_max_used)
        rndrstream_max_used = rndrstream_used;
    rndrstream_buffid = (rndrstream_buffid + 1) % 2;
    NuRndrInitStreams();
}

/* Use the original EE SYNC before flushing the cache and submitting DMA. */
void NuRndrVu1Draw(void)
{
    __asm__("sync");
    FlushCache(0);
    if (txtrstream_start.voidptr)
        GS_DmaWrite(txtrstream_start.voidptr, NU_DMA_CHAIN);
    VU1_DmaWrite(rndrstream_start.voidptr, NU_DMA_CHAIN);
    tbslotReset(NU_FRAME_TIME_SLOT, 1);
    tbslotReset(NU_FRAME_TIME_SLOT, 0);
    tbslotBeginFn(NU_FRAME_TIME_SLOT, 1);
    tbslotBeginFn(NU_FRAME_TIME_SLOT, 0);
}

/* Use the original EE SYNC and interrupt cache flush to submit the DMA chains. */
void iNuRndrVu1Draw(void)
{
    __asm__("sync");
    iFlushCache(0);
    if (txtrstream_start.voidptr)
        GS_DmaWrite(txtrstream_start.voidptr, NU_DMA_CHAIN);
    VU1_DmaWrite(rndrstream_start.voidptr, NU_DMA_CHAIN);
}

/* Discard the two DMA chains, optionally invalidating cached stream state. */
static inline void ResetStream(RNDRSTREAM *rs, int resetState)
{
    rs->base.voidptr = NULL;
    rs->ptr.voidptr = NULL;
    rs->t_base.voidptr = NULL;
    rs->t_ptr.voidptr = NULL;
    if (resetState) {
        rs->local_mtx_id = NU_STREAM_INVALID_ID;
        rs->view_mtx_id = NU_STREAM_INVALID_ID;
        rs->scissor_id = NU_STREAM_INVALID_ID;
        rs->xyoffset_id = NU_STREAM_INVALID_ID;
        rs->misc_addr.voidptr = NULL;
        rs->tid = 0;
        rs->fx_mtx_id = NU_STREAM_INVALID_ID;
        rs->gs_ptr = gs_top;
    }
}

/* Reset each allocated stream and forget frame-local data references. */
static inline void ResetStreams(int resetState)
{
    int i;

    for (i = 0; i < numstreams; i++) {
        rndrstreams[i].mtl = NULL;
        ResetStream(&rndrstreams[i], resetState);
    }
    rndrstream_rt_light_addr.voidptr = NULL;
    rndrstream_specular_addr.voidptr = NULL;
    rndrstream_fx_mtx_addr.voidptr = NULL;
    rndrstream_fx_microcode = vu_load_fx_mpg;
}

/* Allocate a stream and optionally insert it in descending draw priority. */
RNDRSTREAM *NuRndrStreamAllocStream(u_int drawpri, u_char *mpg, u_int attr)
{
    RNDRSTREAM *rs;
    int i, j;

    if (numstreams < NU_MAX_STREAMS) {
        rs = &rndrstreams[numstreams];
        memset(rs, 0, sizeof(RNDRSTREAM));
        rs->mpg = mpg;
        rs->attr = attr;
        rs->mtl = NULL;
        rs->drawpri = drawpri;
        ResetStream(rs, 1);
        sortstreams[numstreams] = rs;
        if (sortstreams_enabled) {
            for (i = 0; i < numstreams; i++) {
                if (drawpri >= sortstreams[i]->drawpri) {
                    /* The original shift includes the entry after the new one. */
                    for (j = numstreams + 1; j > i; j--)
                        sortstreams[j] = sortstreams[j - 1];
                    sortstreams[i] = rs;
                    break;
                }
            }
        }
        numstreams++;
        return rs;
    }
    return NULL;
}

/* Join the sorted geometry and texture chains, terminate both and reset the streams. */
void NuRndrStreamFlush(void)
{
    u_char *mpg = NULL;
    RNDRSTREAM *rs;
    int i;

    if (rndrstream_free.u8 > frame_base.u8 + nurndr_maxstreamsize)
        NuErrorProlog(NU_STREAM_FILE, 905)("Stream buffer overflow - crash soon");

    for (i = 0; i < numstreams; i++) {
        rs = sortstreams[i];
        if (rs->base.voidptr) {
            if (i == 0 && !rndrstream_start.voidptr) {
                mpg = NuRndrStreamPrependMPG(rs, mpg);
                rndrstream_start = rs->base;
            }
            if (rndrstream_end.voidptr) {
                mpg = NuRndrStreamPrependMPG(rs, mpg);
                rndrstream_end.dmatag->next = rs->base.dmatag;
                rndrstream_end.dmatag->id = NU_DMA_NEXT;
            }
            rndrstream_end = rs->ptr;
        }
        if (rs->t_base.voidptr) {
            if (!txtrstream_start.voidptr)
                txtrstream_start = rs->t_base;
            if (txtrstream_end.voidptr) {
                txtrstream_end.dmatag->next = rs->t_base.dmatag;
                txtrstream_end.dmatag->id = (txtrstream_end.dmatag->id & NU_DMA_IRQ) | NU_DMA_NEXT;
            }
            txtrstream_end = rs->t_ptr;
        }
    }
    if (rndrstream_end.voidptr) {
        rndrstream_end.dmatag->id = NU_DMA_END;
        rndrstream_end.dmatag->mark = NU_DMA_MARK_END;
        rndrstream_end.dmatag->p[0] = NU_VIF_FLUSHA;
        rndrstream_end.dmatag->p[1] = 0;
    }
    if (txtrstream_end.voidptr)
        txtrstream_end.dmatag->id = (txtrstream_end.dmatag->id & NU_DMA_IRQ) | NU_DMA_END;
    ResetStreams(1);
}

/* Prepare inline and reference DMA tags for a VIF data block. */
#define INIT_MISC_TAGS(packet, count, tagMark) \
    p.dmatag = &(packet).cnt; \
    p = vpDmaTag_CntEx(p.voidptr, 0, NU_VIF_V4_32(count, NU_VU_MISC)); \
    p.dmatag[-1].mark = (tagMark); \
    p.dmatag[-1].qwc = (count); \
    p.dmatag = &(packet).ref.tag; \
    p = vpDmaTag_RefEx(p.voidptr, NULL, 0, NU_VIF_V4_32(count, NU_VU_MISC)); \
    p.dmatag[-1].mark = (tagMark); \
    p.dmatag[-1].qwc = (count)

/* Open and close a packed address-and-data GIF packet inside VIF DIRECT. */
#define BEGIN_MISC_PACKET(buffer) \
    p = vpDmaTag_CntEx(buffer, NU_VIF_FLUSHA, NU_VIF_DIRECT); \
    p = vtBeginDirect(--p.viftag, 0); \
    p = gsBeginGifPacket(p.voidptr, 0, 1, 0, 0, 0, 1, NU_GIF_AD)
#define END_MISC_PACKET() \
    p = gsCloseGifPacket(p.voidptr); \
    p = vtCloseDirect(p.voidptr); \
    vpDmaTag_Close(p.voidptr)

/* Append GS state and the selected VU data, using the original VU0 block copies. */
void NuRndrStreamSetMisc(RNDRSTREAM *rs)
{
    static int misc_first_time = 1;
    VARIPTR p, src, dst, ref;

    if (misc_first_time) {
        misc_first_time = 0;
        INIT_MISC_TAGS(rndrstream_rt_light_buffer, NU_LIGHT_QWORDS, NU_DMA_MARK_LIGHT);
        INIT_MISC_TAGS(rndrstream_specular_buffer, NU_SPECULAR_QWORDS, NU_DMA_MARK_FX);
        INIT_MISC_TAGS(rndrstream_fx_mtx_buffer, NU_FX_QWORDS, NU_DMA_MARK_FX);

        BEGIN_MISC_PACKET(&rndrstream_offscis_buff);
        *p.u64++ = rndrstream_xyoffset;
        *p.u64++ = NU_GS_XYOFFSET_1;
        *p.u64++ = rndrstream_scissor;
        *p.u64++ = NU_GS_SCISSOR_1;
        END_MISC_PACKET();

        BEGIN_MISC_PACKET(&rndrstream_frame_buff);
        *p.frame++ = cur_rt;
        *p.u64++ = NU_GS_FRAME_1;
        END_MISC_PACKET();
    }

    if (rs->mtl && !force_fbmask)
        cur_rt.FBMSK = rs->mtl->fb_mask;
    rndrstream_frame_buff.frame = cur_rt;
    dst = rs->ptr;
    src.voidptr = &rndrstream_frame_buff;
    VU_COPY(3, dst.voidptr, src.voidptr);
    rs->ptr.u8 = dst.u8 + sizeof(NuFramePacket);

    if (rs->scissor_id != rndrstream_scissor_id || rs->xyoffset_id != rndrstream_xyoffset_id) {
        dst = rs->ptr;
        src.voidptr = &rndrstream_offscis_buff;
        VU_COPY(4, dst.voidptr, src.voidptr);
        rs->ptr.u8 = dst.u8 + sizeof(NuScissorPacket);
        rs->scissor_id = rndrstream_scissor_id;
        rs->xyoffset_id = rndrstream_xyoffset_id;
    }

    switch (rs->attr & NU_STREAM_MISC) {
    case 0:
        break;
    case NU_STREAM_LIGHT:
        if (!rndrstream_rt_light_addr.voidptr) {
            rndrstream_rt_light_addr.dmatag = rs->ptr.dmatag + 1;
            /* The light path issues both copies to the same destination. */
            NuMemCopy128(rs->ptr.voidptr, &rndrstream_rt_light_buffer, NU_LIGHT_QWORDS + 1);
            dst = rs->ptr;
            src.voidptr = &rndrstream_rt_light_buffer;
            VU_COPY(8, dst.voidptr, src.voidptr);
            rs->ptr.dmatag = dst.dmatag + NU_LIGHT_QWORDS + 1;
            rndrstream_rt_light_buffer.ref.tag.next = rndrstream_rt_light_addr.dmatag;
        } else if (rs->misc_addr.voidptr != rndrstream_rt_light_addr.voidptr) {
            ref = rs->ptr;
            ref.u64[0] = rndrstream_rt_light_buffer.ref.words[0];
            ref.u64[1] = rndrstream_rt_light_buffer.ref.words[1];
            ref.dmatag++;
            rs->ptr = ref;
        }
        rs->misc_addr = rndrstream_rt_light_addr;
        break;
    case NU_STREAM_SPECULAR:
        if (!rndrstream_specular_addr.voidptr) {
            rndrstream_specular_addr.dmatag = rs->ptr.dmatag + 1;
            NuMemCopy128(rs->ptr.voidptr, &rndrstream_specular_buffer, NU_SPECULAR_QWORDS + 1);
            rs->ptr.dmatag += NU_SPECULAR_QWORDS + 1;
            rndrstream_specular_buffer.ref.tag.next = rndrstream_specular_addr.dmatag;
        } else if (rs->misc_addr.voidptr != rndrstream_specular_addr.voidptr) {
            ref = rs->ptr;
            ref.u64[0] = rndrstream_specular_buffer.ref.words[0];
            ref.u64[1] = rndrstream_specular_buffer.ref.words[1];
            ref.dmatag++;
            rs->ptr = ref;
        }
        rs->misc_addr = rndrstream_specular_addr;
        break;
    case NU_STREAM_FX:
        if (!rndrstream_fx_mtx_addr.voidptr) {
            rndrstream_fx_mtx_addr.dmatag = rs->ptr.dmatag + 1;
            NuMemCopy128(rs->ptr.voidptr, &rndrstream_fx_mtx_buffer, NU_FX_QWORDS + 1);
            rs->ptr.dmatag += NU_FX_QWORDS + 1;
            rndrstream_fx_mtx_buffer.ref.tag.next = rndrstream_fx_mtx_addr.dmatag;
        } else if (rs->misc_addr.voidptr != rndrstream_fx_mtx_addr.voidptr) {
            ref = rs->ptr;
            ref.u64[0] = rndrstream_fx_mtx_buffer.ref.words[0];
            ref.u64[1] = rndrstream_fx_mtx_buffer.ref.words[1];
            ref.dmatag++;
            rs->ptr = ref;
        }
        rs->misc_addr = rndrstream_fx_mtx_addr;
        break;
    default:
        NuErrorProlog(NU_STREAM_FILE, 1368)("Invalid attribute combination in stream");
        break;
    }
}

#define NU_VU_MTX_CLIP 0
#define NU_VU_MTX_NOCLIP 2
#define NU_VU_CLIP_TEST 10
#define NU_VU_FCLIP_TEST 14
#define NU_VU_MODE_EFFECT 4

/* Upload the changed local packet with the original VU0 copy, then optionally test clipping. */
int NuRndrStreamSetLocalMtxEx(RNDRSTREAM *rs, int clip)
{
    VARIPTR src, dst;

    if (rs->local_mtx_id != rndrstream_local_mtx_id && (rs->attr & NU_STREAM_LOCAL)) {
        switch (rs->attr & NU_STREAM_MISC) {
        case NU_STREAM_LIGHT:
            rndrstream_local_mtx_buffer.mode[0] = NU_STREAM_LIGHT;
            break;
        case NU_STREAM_SPECULAR:
        case NU_STREAM_FX:
            rndrstream_local_mtx_buffer.mode[0] = NU_VU_MODE_EFFECT;
            break;
        default:
            rndrstream_local_mtx_buffer.mode[0] = 0;
            break;
        }

        rndrstream_last_mtx = rs->ptr;
        dst = rs->ptr;
        src.voidptr = &rndrstream_local_mtx_buffer;
        VU_COPY(7, dst.voidptr, src.voidptr);
        rs->ptr.u8 = dst.u8 + rndrstream_local_mtx_buffer_size;
        rs->local_mtx_id = rndrstream_local_mtx_id;
        if (clip) {
            if (testfclip)
                rs->ptr = vpDmaTag_CntEx(rs->ptr.voidptr, NU_VIF_MSCAL(NU_VU_FCLIP_TEST), NU_VIF_MSCNT);
            else
                rs->ptr = vpDmaTag_CntEx(rs->ptr.voidptr, NU_VIF_MSCAL(NU_VU_CLIP_TEST), NU_VIF_MSCNT);
        }
        return 1;
    }
    return 0;
}

/* Build the VIF local matrix packet once, then replace its transform and clip entry point. */
int NuRndrSetLocalMtx(NUMTX *local, int clip)
{
    static int localmtx_id = 0;
    static int firsttime = 1;
    VARIPTR p;

    if (firsttime) {
        firsttime = 0;
        p.voidptr = &rndrstream_local_mtx_buffer;
        p = vpDmaTag_CntEx(p.voidptr, 0, NU_VIF_V4_32(NU_VU_MTX_QWORDS, NU_VU_LOCAL));
        p.dmatag[-1].mark = NU_DMA_MARK_LOCAL;
        NuMemCopy128(p.mtx44++, local, NU_VU_MTX_QWORDS);
        *p.viftag++ = NU_VIF_V4_16(1, NU_VU_LIGHT_MODE);
        *p.u16 = 0;
        p.u16 += 4;
        p.viftag[0] = clip != 1 ? NU_VIF_MSCAL(NU_VU_MTX_NOCLIP) : NU_VIF_MSCAL(NU_VU_MTX_CLIP);
        p.viftag[1] = NU_VIF_MSCNT;
        p.viftag += 2;
        p = vpDmaTag_Close(p.voidptr);
        rndrstream_local_mtx_buffer_size = p.u8 - (u_char *)&rndrstream_local_mtx_buffer;
    } else {
        NuMemCopy128(&rndrstream_local_mtx_buffer.local, local, NU_VU_MTX_QWORDS);
        rndrstream_local_mtx_buffer.mscal =
            clip != 1 ? NU_VIF_MSCAL(NU_VU_MTX_NOCLIP) : NU_VIF_MSCAL(NU_VU_MTX_CLIP);
    }
    rndrstream_clip_flag = clip;
    rndrstream_local_mtx_id = localmtx_id++;
    localmtx_id &= NU_STREAM_ID_MASK;
    return 1;
}

/* Fill the paired view and clipping matrix uploads for one clipping volume. */
static inline VARIPTR BuildViewPacket(NuViewPacket *packet, NUMTX *clip)
{
    VARIPTR p;

    p = vpDmaTag_CntEx(packet, 0, NU_VIF_V4_32(NU_VU_MTX_QWORDS, NU_VU_VIEW));
    if (rndrstream_oldzfix != 0.0f)
        NuMtxMulH(p.mtx44++, &rndrstream_view_nozfix_mtx, &rndrstream_zfix_mtx);
    else
        NuMemCopy128(p.mtx44++, &rndrstream_view_nozfix_mtx, NU_VU_MTX_QWORDS);
    *p.u64++ = 0;
    *p.u32++ = 0;
    *p.viftag++ = NU_VIF_V4_32(NU_VU_MTX_QWORDS, NU_VU_CLIP);
    NuMemCopy128(p.mtx44++, clip, NU_VU_MTX_QWORDS);
    return vpDmaTag_Close(p.voidptr);
}

static int viewmtx_id = 0;

/* Cache viewport and scissor versions of the view transform under one ID. */
int NuRndrSetViewMtx(NUMTX *view, NUMTX *vpc, NUMTX *scc)
{
    static int firsttime = 1;
    VARIPTR p;

    rndrstream_view_nozfix_mtx = *view;
    if (firsttime) {
        firsttime = 0;
        p = BuildViewPacket(&rndrstream_view_mtx_buffer_vpc, vpc);
        rndrstream_view_mtx_buffer_size = p.u8 - (u_char *)&rndrstream_view_mtx_buffer_vpc;
        BuildViewPacket(&rndrstream_view_mtx_buffer_scc, scc);
    } else {
        if (rndrstream_oldzfix != 0.0f) {
            NuMtxMulH(&rndrstream_view_mtx_buffer_vpc.view, &rndrstream_view_nozfix_mtx, &rndrstream_zfix_mtx);
            NuMtxMulH(&rndrstream_view_mtx_buffer_scc.view, &rndrstream_view_nozfix_mtx, &rndrstream_zfix_mtx);
        } else {
            NuMemCopy128(&rndrstream_view_mtx_buffer_vpc.view, &rndrstream_view_nozfix_mtx, NU_VU_MTX_QWORDS);
            NuMemCopy128(&rndrstream_view_mtx_buffer_scc.view, &rndrstream_view_nozfix_mtx, NU_VU_MTX_QWORDS);
        }
        NuMemCopy128(&rndrstream_view_mtx_buffer_vpc.clip, vpc, NU_VU_MTX_QWORDS);
        NuMemCopy128(&rndrstream_view_mtx_buffer_scc.clip, scc, NU_VU_MTX_QWORDS);
    }

    rndrstream_view_mtx_id = viewmtx_id++;
    viewmtx_id &= NU_STREAM_ID_MASK;
    return 1;
}

static int zbstate_set = 0;
static int nurndr_llset = 0;

/* Restore the saved portrait light directions after a landscape pass. */
void NuRndrSetDirectionalLightsPortrait(void)
{
    if (nurndr_llset) {
        rndrstream_rt_light_buffer.direction[0].x = nurndr_plbuff[0].x;
        rndrstream_rt_light_buffer.direction[1].x = nurndr_plbuff[1].x;
        rndrstream_rt_light_buffer.direction[2].x = nurndr_plbuff[2].x;
        rndrstream_rt_light_buffer.direction[0].y = nurndr_plbuff[0].y;
        rndrstream_rt_light_buffer.direction[1].y = nurndr_plbuff[1].y;
        rndrstream_rt_light_buffer.direction[2].y = nurndr_plbuff[2].y;
        rndrstream_rt_light_buffer.direction[0].z = nurndr_plbuff[0].z;
        rndrstream_rt_light_buffer.direction[1].z = nurndr_plbuff[1].z;
        rndrstream_rt_light_buffer.direction[2].z = nurndr_plbuff[2].z;
        nurndr_llset = 0;
        rndrstream_rt_light_addr.voidptr = NULL;
    }
}

/* Each column holds one light. Rotate its camera-space (x, y) to (y, -x). */
#define LANDSCAPE_LIGHT(axis, m) \
    x = nurndr_plbuff[0].axis * (m)->_00 + nurndr_plbuff[1].axis * (m)->_01 + \
        nurndr_plbuff[2].axis * (m)->_02; \
    y = nurndr_plbuff[0].axis * (m)->_10 + nurndr_plbuff[1].axis * (m)->_11 + \
        nurndr_plbuff[2].axis * (m)->_12; \
    z = nurndr_plbuff[0].axis * (m)->_20 + nurndr_plbuff[1].axis * (m)->_21 + \
        nurndr_plbuff[2].axis * (m)->_22; \
    rndrstream_rt_light_buffer.direction[0].axis = y * (m)->_00 - x * (m)->_10 + z * (m)->_20; \
    rndrstream_rt_light_buffer.direction[1].axis = y * (m)->_01 - x * (m)->_11 + z * (m)->_21; \
    rndrstream_rt_light_buffer.direction[2].axis = y * (m)->_02 - x * (m)->_12 + z * (m)->_22

/* Rotate the saved light directions a quarter turn in camera space. */
void NuRndrSetDirectionalLightsLandscape(void)
{
    NUMTX *m;
    float x, y, z;

    if (!nurndr_llset) {
        nurndr_plbuff[0].x = rndrstream_rt_light_buffer.direction[0].x;
        nurndr_plbuff[1].x = rndrstream_rt_light_buffer.direction[1].x;
        nurndr_plbuff[2].x = rndrstream_rt_light_buffer.direction[2].x;
        nurndr_plbuff[0].y = rndrstream_rt_light_buffer.direction[0].y;
        nurndr_plbuff[1].y = rndrstream_rt_light_buffer.direction[1].y;
        nurndr_plbuff[2].y = rndrstream_rt_light_buffer.direction[2].y;
        nurndr_plbuff[0].z = rndrstream_rt_light_buffer.direction[0].z;
        nurndr_plbuff[1].z = rndrstream_rt_light_buffer.direction[1].z;
        nurndr_plbuff[2].z = rndrstream_rt_light_buffer.direction[2].z;
    }

    m = &global_camera.mtx;
    LANDSCAPE_LIGHT(x, m);
    LANDSCAPE_LIGHT(y, m);
    LANDSCAPE_LIGHT(z, m);

    rndrstream_rt_light_addr.voidptr = NULL;
    nurndr_llset = 1;
}

#undef LANDSCAPE_LIGHT

/* Aim the specular matrix along the half vector and fade forward highlights. */
int NuRndrSetSpecularLight(NUVEC *direction, NUCOLOUR4 *intensity)
{
    static NUVEC camvec = {0.0f, 0.0f, -1.0f};
    NUVEC half;

    if (direction)
        rndrstream_specular_dir = *direction;
    if (intensity)
        rndrstream_specular_intensity = *intensity;

    NuVecInvMtxRotate(&half, &rndrstream_specular_dir, &global_camera.mtx);
    rndrstream_specular_buffer.intensity = rndrstream_specular_intensity;
    if (half.z >= 0.5f)
        rndrstream_specular_buffer.intensity.a *= (1.0f - half.z) * 2.0f;

    NuVecLerp(&half, &half, &camvec, 0.5f);
    NuVecMtxRotate(&half, &half, &global_camera.mtx);
    NuVecNorm(&half, &half);
    rndrstream_specular_buffer.mtx = numtx_identity;
    NuMtxAlignZ(&rndrstream_specular_buffer.mtx, &half);
    rndrstream_specular_buffer.mtx._20 = -rndrstream_specular_buffer.mtx._20;
    rndrstream_specular_buffer.mtx._21 = -rndrstream_specular_buffer.mtx._21;
    rndrstream_specular_buffer.mtx._22 = -rndrstream_specular_buffer.mtx._22;
    rndrstream_specular_buffer.mtx._03 = rndrstream_specular_buffer.mtx._13 =
        rndrstream_specular_buffer.mtx._23 = 0.0f;
    rndrstream_specular_buffer.mtx._30 = 0.5f;
    rndrstream_specular_buffer.mtx._31 = 0.5f;
    rndrstream_specular_buffer.mtx._32 = 0.0f;
    rndrstream_specular_buffer.mtx._33 = 1.0f;
    rndrstream_specular_addr.voidptr = NULL;
    return 1;
}

/* Write the Y-facing rotation and viewport scale for VU1. */
void FaceYDirStream(int angle)
{
    NUVIEWPORT *vp = NuVpGetCurrentViewport();
    VARIPTR p;

    p = vpDmaTag_Cnt(&rndrstream_facey_buffer);
    --p.viftag;
    *p.viftag++ = NU_VIF_V4_32(1, NU_VU_FACEY);
    *p.f32++ = COS16(angle);
    *p.f32++ = vp->width * (1.0f / (NU_FACEY_WIDTH * NU_GS_SUBPIXELS));
    *p.f32++ = -SIN16(angle);
    *p.f32++ = vp->height * (1.0f / (NU_FACEY_HEIGHT * NU_GS_SUBPIXELS));
    vpDmaTag_Close(p.voidptr);
}

/* Return one of the two DMA output buffers. */
u_char *NuStreamGetOutputBuffer(int index)
{
    if (index)
        return rndrstream_b;
    return rndrstream_a;
}

/* Update the packed XYOFFSET register and its change counter. */
void NuRndrSetXYOffset(int x, int y)
{
    rndrstream_xyoffset_id = (rndrstream_xyoffset_id + 1) & NU_STREAM_ID_MASK;
    rndrstream_xyoffset = (u_long)x | ((u_long)y << 32);
    rndrstream_offscis_buff.offset = rndrstream_xyoffset;
}

/* Pack the GS scissor bounds and flag the next stream for update. */
void NuRndrSetScissor(int x0, int y0, int x1, int y1)
{
    rndrstream_scissor_id = (rndrstream_scissor_id + 1) & NU_STREAM_ID_MASK;
    rndrstream_scissor = (u_long)x0 | ((u_long)x1 << 16) | ((u_long)y0 << 32) | ((u_long)y1 << 48);
    rndrstream_offscis_buff.scissor = rndrstream_scissor;
}

/* Rebuild the two cached view transforms when the Z offset changes. */
int NuRndrSetZFix(int z)
{
    if (z != rndrstream_oldzfix) {
        rndrstream_oldzfix = z;
        rndrstream_zfix_mtx._32 = z;
        NuMtxMulH(&rndrstream_view_mtx_buffer_vpc.view, &rndrstream_view_nozfix_mtx, &rndrstream_zfix_mtx);
        NuMtxMulH(&rndrstream_view_mtx_buffer_scc.view, &rndrstream_view_nozfix_mtx, &rndrstream_zfix_mtx);
        rndrstream_view_mtx_id = viewmtx_id++;
        viewmtx_id &= NU_STREAM_ID_MASK;
    }
    return 1;
}

/* Pack three directional lights with RGB colours into the stream buffer. */
int NuRndrSetDirectionalLights(NUVEC *dir0, NUCOLOUR3 *colour0,
                               NUVEC *dir1, NUCOLOUR3 *colour1,
                               NUVEC *dir2, NUCOLOUR3 *colour2)
{
    NuRTLightPacket *light = &rndrstream_rt_light_buffer;

    light->direction[0].x = dir0->x;
    light->direction[0].y = dir1->x;
    light->direction[0].z = dir2->x;
    light->direction[1].x = dir0->y;
    light->direction[1].y = dir1->y;
    light->direction[1].z = dir2->y;
    light->direction[2].x = dir0->z;
    light->direction[2].y = dir1->z;
    light->direction[2].z = dir2->z;
    light->colour[0].rgb = *colour0;
    light->colour[1].rgb = *colour1;
    light->colour[2].rgb = *colour2;
    light->colour[0].rgba.a = 0.0f;
    light->colour[1].rgba.a = 0.0f;
    light->colour[2].rgba.a = 1.0f;
    rndrstream_rt_light_addr.voidptr = NULL;
    nurndr_llset = 0;
    return 1;
}

/* Pack three directional lights with RGBA colours into the stream buffer. */
int NuRndrSetDirectionalLights4(NUVEC *dir0, NUCOLOUR4 *colour0,
                                NUVEC *dir1, NUCOLOUR4 *colour1,
                                NUVEC *dir2, NUCOLOUR4 *colour2)
{
    NuRTLightPacket *light = &rndrstream_rt_light_buffer;

    light->direction[0].x = dir0->x;
    light->direction[1].x = dir0->y;
    light->direction[2].x = dir0->z;
    light->direction[0].y = dir1->x;
    light->direction[1].y = dir1->y;
    light->direction[2].y = dir1->z;
    light->direction[0].z = dir2->x;
    light->direction[1].z = dir2->y;
    light->direction[2].z = dir2->z;
    light->colour[0].rgba = *colour0;
    light->colour[1].rgba = *colour1;
    light->colour[2].rgba = *colour2;
    rndrstream_rt_light_addr.voidptr = NULL;
    nurndr_llset = 0;
    return 1;
}

/* Update the ambient colour and invalidate the cached light packet. */
int NuRndrSetAmbientLight(NUVEC *colour)
{
    rndrstream_rt_light_buffer.ambient.x = colour->x;
    rndrstream_rt_light_buffer.ambient.y = colour->y;
    rndrstream_rt_light_buffer.ambient.z = colour->z;
    rndrstream_rt_light_buffer.ambient.w = 0.0f;
    rndrstream_rt_light_addr.voidptr = NULL;
    return 1;
}

/* This build accepts global alpha without changing the stream (argument is a guess). */
int NuRndrSetGlobalAlpha(int alpha)
{
    return 1;
}

/* Replace the FX matrix and invalidate its reference tag. */
int NuRndrSetFxMtx(NUMTX *mtx)
{
    rndrstream_fx_mtx_buffer.mtx = *mtx;
    rndrstream_fx_mtx_addr.voidptr = NULL;
    return 1;
}

/* Return the packed SCISSOR register. */
u_long *NuRndrStreamGetScissor(void)
{
    return &rndrstream_scissor;
}

/* Return the packed XYOFFSET register. */
u_long *NuRndrStreamGetOffset(void)
{
    return &rndrstream_xyoffset;
}

/* Reset a single stream, including its cached data when requested. */
void NuRndrStreamResetStream(RNDRSTREAM *rs, int resetState)
{
    ResetStream(rs, resetState);
}

/* Reset all streams for the next packet list. */
void NuRndrStreamResetStreams(int resetState)
{
    ResetStreams(resetState);
}

/* Insert the selected effect microprogram if VU1 needs a different one. */
void NuRndrStreamFxMPGEx(int program, RNDRSTREAM *rs)
{
    u_char *mpg;

    switch (program) {
    default:
    case NU_MPG_FX:
        mpg = vu_load_fx_mpg;
        break;
    case NU_MPG_FX2:
        mpg = vu_load_fx2_mpg;
        break;
    case NU_MPG_FOG:
        mpg = vu_load_fog_mpg;
        break;
    case NU_MPG_TRICU:
        mpg = vu_load_tricu_mpg;
        break;
    case NU_MPG_TRIC:
        mpg = vu_load_tric_mpg;
        break;
    case NU_MPG_FX3:
        mpg = vu_load_fx3_mpg;
        break;
    }
    if (rndrstream_fx_microcode != mpg) {
        rs->ptr = vpDmaTag_Call(rs->ptr.voidptr, mpg);
        rndrstream_fx_microcode = mpg;
    }
}

/* Change microprograms on the default FX stream. */
void NuRndrStreamFxMPG(int program)
{
    NuRndrStreamFxMPGEx(program, rndrstream_fx);
}

/* Reserve space in the current frame's buffer, in quadwords. */
VARIPTR NuRndrStreamAlloc(int qwords)
{
    VARIPTR ptr = rndrstream_free;

    rndrstream_free.dmatag += qwords;
    return ptr;
}

/* Select a material, loading texture and Z state only for a change. */
int NuRndrStreamAddMtl(RNDRSTREAM *rs, NUMTL *mtl)
{
    if (NuMtlValid(mtl)) {
        if (mtl && mtl != rs->mtl && (rs->attr & NU_STREAM_MATERIAL)) {
            if (rs->tid != mtl->tid) {
                rs->tid = mtl->tid;
                NuTexAccomodateRS(rs, mtl->tid, 0);
                rs->ptr = NuTexSet(rs->ptr, mtl->tid, mtl->context);
            }
            rs->ptr = vpDmaTag_Call(rs->ptr.voidptr, NuMtlGetStateBlockDma(mtl));
            rs->ptr = NuRndrStreamAddZBState(rs->ptr, NuMtlGetZupd(mtl));
        }
        rs->mtl = mtl;
        return 1;
    }
    return 0;
}

/* Set a texture on the stream and return the GS TEX0 value. */
u_long NuRndrStreamAddTex(RNDRSTREAM *rs, int tid, char context)
{
    NuTexAccomodateRS(rs, tid, 0);
    rs->ptr = NuTexSet(rs->ptr, tid, context);
    return NuTexGetTex0(tid, 0);
}

/* This build reports no per-stream directional light change (argument is a guess). */
int NuRndrStreamSetDirectionalLights(RNDRSTREAM *rs)
{
    return 0;
}

/* This build reports no per-stream ambient light change (argument is a guess). */
int NuRndrStreamSetAmbientLight(RNDRSTREAM *rs)
{
    return 0;
}

/* Append a changed view and the Y-facing data using the original VU0 packet copies. */
int NuRndrStreamSetViewMtx(RNDRSTREAM *rs)
{
    if (rs->view_mtx_id != rndrstream_view_mtx_id && (rs->attr & NU_STREAM_VIEW) &&
        rndrstream_view_mtx_buffer_size != NU_STREAM_INIT_SIZE) {
        VARIPTR p, src;

        p = rs->ptr;
        src.voidptr = &rndrstream_view_mtx_buffer_vpc;
        VU_COPY(10, p.voidptr, src.voidptr);
        VU_COPY_FACEY(p.voidptr);
        rs->ptr.u8 = p.u8 + sizeof(NuViewPacket) + sizeof(rndrstream_facey_buffer);
        rs->view_mtx_id = rndrstream_view_mtx_id;
        return 1;
    }
    return 0;
}

/* Write the scissor view using the original VU0 copy, invalidating the cached view ID. */
int NuRndrStreamSetViewMtxScissorClip(RNDRSTREAM *rs)
{
    if ((rs->attr & NU_STREAM_VIEW) && rndrstream_view_mtx_buffer_size != NU_STREAM_INIT_SIZE) {
        VARIPTR p = rs->ptr;

        VU_COPY(10, p.voidptr, &rndrstream_view_mtx_buffer_scc);
        rs->ptr.u8 = p.u8 + rndrstream_view_mtx_buffer_size;
        rs->view_mtx_id = NU_STREAM_INVALID_ID;
        return 1;
    }
    return 0;
}

/* Append the local matrix without starting a clip pass. */
int NuRndrStreamSetLocalMtx(RNDRSTREAM *rs)
{
    return NuRndrStreamSetLocalMtxEx(rs, 0);
}

/* Set the GS framebuffer write mask and the material override flag. */
void NuRndrSetFrameMask(u_int mask, int force)
{
    force_fbmask = force;
    cur_rt.FBMSK = mask;
}

/* Prefix a DMA call if the preceding stream uses different microcode. */
u_char *NuRndrStreamPrependMPG(RNDRSTREAM *rs, u_char *previous)
{
    VARIPTR base;

    if (rs->mpg && rs->mpg != previous) {
        base = rndrstream_free;
        rndrstream_free = vpDmaTag_Call(rndrstream_free.voidptr, rs->mpg);
        rndrstream_free = vpDmaTag_Next(rndrstream_free.voidptr, rs->base.voidptr);
        rs->base = base;
        previous = rs->mpg;
    }
    return previous;
}

/* Stop adding a ZBUF command to the material stream. */
void NuRndrStreamClearZBState(void)
{
    zbstate_set = 0;
}

/* Prepare a direct GS packet for the Z buffer's address, format and mask. */
void NuRndrStreamSetZBState(u_int addr, u_int psm, u_int mask)
{
    VARIPTR p;

    p = vpDmaTag_CntEx(&zbstatebuff, NU_VIF_FLUSH, NU_VIF_DIRECT);
    p.dmatag[-1].mark = NU_DMA_MARK_ZBUF;
    p = vtBeginDirect(--p.viftag, 0);
    p = gsBeginGifPacket(p.voidptr, 0, 1, 0, 0, 0, 1, NU_GIF_AD);
    *p.u64++ = (u_long)(addr >> NU_GS_PAGE_SHIFT) |
               ((u_long)psm << NU_GS_PSM_SHIFT) | ((u_long)mask << NU_GS_ZMSK_SHIFT);
    *p.u64++ = NU_GS_ZBUF_1;
    p = gsCloseGifPacket(p.voidptr);
    p = vtCloseDirect(p.voidptr);
    vpDmaTag_Close(p.voidptr);
    zbstate_set = 1;
}

/* Copy the cached ZBUF packet, applying the material's Z write enable. */
VARIPTR NuRndrStreamAddZBState(VARIPTR ptr, int zupd)
{
    static u_int mask[] = { ~0U, 0 };

    if (zbstate_set) {
        zbstatebuff.mask = mask[zupd];
        NuMemCopy128(ptr.voidptr, &zbstatebuff, NU_Z_PACKET_QWORDS);
        ptr.dmatag += NU_Z_PACKET_QWORDS;
    }
    return ptr;
}

/* Emit the same ZBUF command inside an existing DMA packet. */
VARIPTR NuRndrStreamAddZBStateNoDmaTag(VARIPTR ptr, int zupd)
{
    static u_int mask[] = { ~0U, 0 };

    if (zbstate_set) {
        zbstatebuff.mask = mask[zupd];
        NuMemCopy128(ptr.voidptr, &zbstatebuff.gif, NU_Z_GIF_QWORDS);
        ptr.dmatag += NU_Z_GIF_QWORDS;
    }
    return ptr;
}

/* Report nonzero bytes in either output buffer. */
void CheckRndrStream(void)
{
    int i;

    for (i = 0; i < nurndr_maxstreamsize; i++) {
        if (rndrstream_a[i])
            NuDebugMsgProlog(NU_STREAM_FILE, 638)("trashed stream a");
        if (rndrstream_b[i])
            NuDebugMsgProlog(NU_STREAM_FILE, 641)("trashed stream b");
    }
}

/* Shared stream state. */
VARIPTR rndrstream_end = { NULL };
VARIPTR rndrstream_start = { NULL };
RNDRSTREAM *rndrstream_3d = NULL;
RNDRSTREAM *rndrstream_system = NULL;
RNDRSTREAM *rndrstream_mtl_sort = NULL;
RNDRSTREAM *rndrstream_faceon = NULL;
RNDRSTREAM *rndrstream_2d = NULL;
RNDRSTREAM *rndrstream_3d_u = NULL;
RNDRSTREAM *rndrstream_3d_l = NULL;
RNDRSTREAM *rndrstream_ptl = NULL;
RNDRSTREAM *rndrstream_fx = NULL;
RNDRSTREAM *rndrstream_ot_sort = NULL;
VARIPTR rndrstream_free = { NULL };
VARIPTR txtrstream_end = { NULL };
VARIPTR txtrstream_start = { NULL };
VARIPTR frame_base = { NULL };
u_char *rndrstream_fx_microcode = NULL;
NuRTLightPacket rndrstream_rt_light_buffer STREAM_ALIGN = { 0 };
VARIPTR rndrstream_rt_light_addr = { NULL };
VARIPTR rndrstream_fx_mtx_addr = { NULL };
u_int rndrstream_used = 0;
u_int rndrstream_max_used = 0;
VARIPTR rndrstream_last_mtx = { NULL };
int testfclip = 0;

