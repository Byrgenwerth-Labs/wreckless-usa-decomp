#include "mp2play.h"

#define AU_HDR_SIZE (sizeof(SpuStreamHeader) + sizeof(SpuStreamBody))
#define UNIT_SIZE 1024
#define ZERO_BUFF_SIZE 2048
#define AUTODMA_CH 0
#define IOP_ADDR_MASK 0x00ffffff
#define SPU_ZERO_ADDR 0x4000
#define INPUT_VOLUME_MAX 0x7fff

/* Sony libsdr/sdmacro constants (our names, from PS2 SDK conventions). */
#define rSdSetParam 0x8010
#define rSdVoiceTrans 0x80d0
#define rSdBlockTrans 0x80e0
#define rSdBlockTransStatus 0x8100

#define SD_P_BVOLL ((0x0f << 8) + (0x01 << 7))
#define SD_P_BVOLR ((0x10 << 8) + (0x01 << 7))

#define SD_TRANS_MODE_WRITE 0
#define SD_TRANS_MODE_STOP 2
#define SD_TRANS_MODE_WRITE_FROM 3
#define SD_TRANS_BY_DMA 0
#define SD_BLOCK_LOOP (1 << 4)

u_char _0_buf[ZERO_BUFF_SIZE];

void changeInputVolume(u_int val);
void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos);
int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);
int sendToIOP(int dst, u_char *src, int size);

/* Pause audio playback, save the current IOP play position, and clear SPU2 input memory. */
void audioDecPause(AudioDec *ad)
{
    int ret;

    ad->state = AU_STATE_PAUSE;
    changeInputVolume(0);

    ret = sceSdRemote(1, rSdBlockTrans, AUTODMA_CH,
        SD_TRANS_MODE_STOP, NULL, 0) & IOP_ADDR_MASK;
    ad->iopPausePos = ret - ad->iopBuff;

    sceSdRemote(1, rSdVoiceTrans, AUTODMA_CH,
        SD_TRANS_MODE_WRITE | SD_TRANS_BY_DMA,
        ad->iopZero, SPU_ZERO_ADDR, ZERO_BUFF_SIZE);
}

/* Commit bytes written to the audio header or ring buffer and log stream info once the header completes. */
void audioDecEndPut(AudioDec *ad, int size)
{
    if (ad->state == AU_STATE_INIT) {
        int hdr_add = MP2_MIN(size, (int)AU_HDR_SIZE - ad->hdrCount);

        ad->hdrCount += hdr_add;

        if (ad->hdrCount >= AU_HDR_SIZE) {
            ad->state = AU_STATE_PRESET;

            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\n"
                "header size:                            %d\n"
                "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                "sampling rate:                          %dHz\n"
                "channels:                               %d\n"
                "interleave size:                        %d\n"
                "interleave start block address:         %d\n"
                "interleave end block address:           %d\n",
                ad->sshd.id[0],
                ad->sshd.id[1],
                ad->sshd.id[2],
                ad->sshd.id[3],
                ad->sshd.size,
                ad->sshd.type,
                ad->sshd.rate,
                ad->sshd.ch,
                ad->sshd.interSize,
                ad->sshd.loopStart,
                ad->sshd.loopEnd);

            printf("[%c%c%c%c]\n"
                "data size:                              %d\n",
                ad->ssbd.id[0],
                ad->ssbd.id[1],
                ad->ssbd.id[2],
                ad->ssbd.id[3],
                ad->ssbd.size);
        }

        size -= hdr_add;
    }

    ad->put = (ad->put + size) % ad->size;
    ad->count += size;
    ad->totalBytes += size;
}

/* Transfer available UNIT_SIZE-aligned audio data from the EE ring buffer to the IOP buffer. */
int audioDecSendToIOP(AudioDec *ad)
{
    int pd0;
    int d0;
    int pd1;
    int d1;
    u_char *ps0;
    int s0;
    u_char *ps1;
    int s1;
    int count_unit;
    int pos;
    int len = 0;

    switch (ad->state) {
    case AU_STATE_INIT:
        return 0;

    case AU_STATE_PRESET:
        pd0 = ad->iopBuff + (ad->totalBytesSent) % ad->iopBuffSize;
        d0 = ad->iopBuffSize - ad->totalBytesSent;
        pd1 = 0;
        d1 = 0;
        break;

    case AU_STATE_PLAY:
        pos = (sceSdRemote(1, rSdBlockTransStatus, AUTODMA_CH) & IOP_ADDR_MASK) - ad->iopBuff;
        iopGetArea(&pd0, &d0, &pd1, &d1, ad, pos);
        break;

    case AU_STATE_PAUSE:
        return 0;
    }

    count_unit = (ad->count / UNIT_SIZE) * UNIT_SIZE;
    ps0 = ad->data + (ad->put - ad->count + ad->size) % ad->size;
    s0 = MP2_MIN(ad->data + ad->size - ps0, count_unit);
    ps1 = ad->data;
    s1 = count_unit - s0;

    if (d0 + d1 >= UNIT_SIZE && s0 + s1 >= UNIT_SIZE) {
        len = sendToIOP2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);
    }

    ad->count -= len;
    ad->totalBytesSent += len;
    ad->iopLastPos = (ad->iopLastPos + len) % ad->iopBuffSize;

    return len;
}

/* Set left and right SPU2 input volume for the audio streaming channel. */
void changeInputVolume(u_int val)
{
    sceSdRemote(1, rSdSetParam, AUTODMA_CH | SD_P_BVOLL, val);
    sceSdRemote(1, rSdSetParam, AUTODMA_CH | SD_P_BVOLR, val);
}

/* Initialize the audio decoder state and allocate its IOP streaming and zero buffers. */
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuffSize)
{
    ad->state = AU_STATE_INIT;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;

    ad->iopBuffSize = iopBuffSize;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;

    ad->data = buff;
    ad->size = buffSize;

    ad->iopBuff = (int)sceSifAllocIopHeap(iopBuffSize);
    if (ad->iopBuff < 0) {
        printf("Cannot allocate IOP memory\n");
        return 0;
    }
    printf("IOP memory 0x%08x(size:%d) is allocated\n", ad->iopBuff, iopBuffSize);

    ad->iopZero = (int)sceSifAllocIopHeap(ZERO_BUFF_SIZE);
    if (ad->iopZero < 0) {
        printf("Cannot allocate IOP memory\n");
        return 0;
    }
    printf("IOP memory 0x%08x(size:%d) is allocated\n", ad->iopZero, ZERO_BUFF_SIZE);

    memset(_0_buf, 0, ZERO_BUFF_SIZE);
    sendToIOP(ad->iopZero, _0_buf, ZERO_BUFF_SIZE);

    return 1;
}

/* Free the IOP streaming and zero buffers owned by the audio decoder. */
int audioDecDelete(AudioDec *ad)
{
    sceSifFreeIopHeap((void *)ad->iopBuff);
    sceSifFreeIopHeap((void *)ad->iopZero);
    return 1;
}

/* Return up to two writable spans in the audio header or EE ring buffer. */
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1)
{
    int len;

    if (ad->state == AU_STATE_INIT) {
        *ptr0 = (u_char *)&ad->sshd + ad->hdrCount;
        *len0 = AU_HDR_SIZE - ad->hdrCount;
        *ptr1 = ad->data;
        *len1 = ad->size;
        return;
    }

    len = ad->size - ad->count;

    if (ad->size - ad->put >= len) {
        *ptr0 = ad->data + ad->put;
        *len0 = len;
        *ptr1 = NULL;
        *len1 = 0;
    } else {
        *ptr0 = ad->data + ad->put;
        *len0 = ad->size - ad->put;
        *ptr1 = ad->data;
        *len1 = len - (ad->size - ad->put);
    }
}

/* Return nonzero once enough audio data has been sent to preset the IOP buffer. */
int audioDecIsPreset(AudioDec *ad)
{
    return ad->totalBytesSent >= ad->iopBuffSize;
}

/* Start SPU2 block-transfer audio playback from the current IOP position. */
void audioDecStart(AudioDec *ad)
{
    changeInputVolume(INPUT_VOLUME_MAX);

    sceSdRemote(1, rSdBlockTrans, AUTODMA_CH,
        SD_TRANS_MODE_WRITE_FROM | SD_BLOCK_LOOP,
        ad->iopBuff, (ad->iopBuffSize / UNIT_SIZE) * UNIT_SIZE,
        ad->iopBuff + ad->iopPausePos);

    ad->state = AU_STATE_PLAY;
}

/* Pause audio playback and reset decoder state and ring buffer counters. */
void audioDecReset(AudioDec *ad)
{
    audioDecPause(ad);

    ad->state = AU_STATE_INIT;
    ad->hdrCount = 0;
    ad->put = 0;
    ad->count = 0;
    ad->totalBytes = 0;
    ad->totalBytesSent = 0;
    ad->iopLastPos = 0;
    ad->iopPausePos = 0;
}

/* Resume paused SPU2 block-transfer audio playback from the saved IOP position. */
void audioDecResume(AudioDec *ad)
{
    changeInputVolume(INPUT_VOLUME_MAX);

    sceSdRemote(1, rSdBlockTrans, AUTODMA_CH,
        SD_TRANS_MODE_WRITE_FROM | SD_BLOCK_LOOP,
        ad->iopBuff, (ad->iopBuffSize / UNIT_SIZE) * UNIT_SIZE,
        ad->iopBuff + ad->iopPausePos);

    ad->state = AU_STATE_PLAY;
}

/* Compute up to two writable spans in the IOP circular buffer up to the current play position. */
void iopGetArea(int *pd0, int *d0, int *pd1, int *d1, AudioDec *ad, int pos)
{
    int len = (pos + ad->iopBuffSize - ad->iopLastPos - UNIT_SIZE) % ad->iopBuffSize;

    len = (len / UNIT_SIZE) * UNIT_SIZE;

    if (ad->iopBuffSize - ad->iopLastPos >= len) {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = len;
        *pd1 = 0;
        *d1 = 0;
    } else {
        *pd0 = ad->iopBuff + ad->iopLastPos;
        *d0 = ad->iopBuffSize - ad->iopLastPos;
        *pd1 = ad->iopBuff;
        *d1 = len - (ad->iopBuffSize - ad->iopLastPos);
    }
}

/* Transfer audio data from up to two EE source spans into up to two IOP destination spans. */
int sendToIOP2area(int pd0, int d0, int pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        int diff = (s0 + s1) - (d0 + d1);

        if (diff >= s1) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }

    if (s0 >= d0) {
        sendToIOP(pd0, ps0, d0);
        sendToIOP(pd1, ps0 + d0, s0 - d0);
        sendToIOP(pd1 + s0 - d0, ps1, s1);
    } else {
        if (s1 >= d0 - s0) {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, d0 - s0);
            sendToIOP(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
        } else {
            sendToIOP(pd0, ps0, s0);
            sendToIOP(pd0 + s0, ps1, s1);
        }
    }

    return s0 + s1;
}

/* Flush EE data cache and synchronously DMA a contiguous buffer from EE memory to IOP memory. */
int sendToIOP(int dst, u_char *src, int size)
{
    sceSifDmaData transData;
    u_int did;

    if (size <= 0) {
        return 0;
    }

    transData.data = (u_int)src;
    transData.addr = (u_int)dst;
    transData.size = size;
    transData.mode = 0;
    FlushCache(0);

    did = sceSifSetDma(&transData, 1);

    while (sceSifDmaStat(did) >= 0) {
    }

    return size;
}
