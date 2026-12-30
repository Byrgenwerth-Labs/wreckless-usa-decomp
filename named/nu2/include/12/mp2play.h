#ifndef MP2PLAY_H
#define MP2PLAY_H

#include "nu2.h"

/* Types and constants for the PS2 MPEG2 video player (adapted from Sony's
 * ezmovie sample). Struct layouts follow the binary offsets; names not
 * present in types.h or the symbol table are ours (taken from Sony's PS2 SDK
 * / ezmovie conventions where applicable). */

#define DMAC_GIF 2
#define SCE_GS_PSMCT32 0

/* Memory-mapped EE registers (eeregs.h). Each read samples the hardware,
 * and writes to command and enable registers must reach the device. */
#define D_CTRL ((volatile u_int *)0x1000e000)
#define D_STAT ((volatile u_int *)0x1000e010)
#define D_ENABLER ((volatile u_int *)0x1000f520)
#define D_ENABLEW ((volatile u_int *)0x1000f590)
#define D3_CHCR ((volatile u_int *)0x1000b000)
#define D3_MADR ((volatile u_int *)0x1000b010)
#define D3_QWC ((volatile u_int *)0x1000b020)
#define D4_CHCR ((volatile u_int *)0x1000b400)
#define D4_MADR ((volatile u_int *)0x1000b410)
#define D4_QWC ((volatile u_int *)0x1000b420)
#define D4_TADR ((volatile u_int *)0x1000b430)
#define IPU_CMD ((volatile u_int *)0x10002000)
#define IPU_CTRL ((volatile u_int *)0x10002010)
#define IPU_BP ((volatile u_int *)0x10002020)
#define GS_CSR ((volatile u_long *)0x12001000)

/* Inline assembly (original is assembly): Sony eekernel.h ExitHandler waits for writes and re-enables interrupts. */
#define ExitHandler() __asm__("sync.l; ei") /* assembly: original interrupt exit */

/* Sony GS/GIF register addresses and packing macros (from eestruct.h). */
#define SCE_GIF_PACKED 0
#define SCE_GIF_IMAGE 2
#define SCE_GIF_PACKED_AD 0xe

#define SCE_GS_PRIM 0x00
#define SCE_GS_RGBAQ 0x01
#define SCE_GS_UV 0x03
#define SCE_GS_XYZ2 0x05
#define SCE_GS_TEX0_1 0x06
#define SCE_GS_TEX1_1 0x14
#define SCE_GS_TEXFLUSH 0x3f
#define SCE_GS_BITBLTBUF 0x50
#define SCE_GS_TRXPOS 0x51
#define SCE_GS_TRXREG 0x52
#define SCE_GS_TRXDIR 0x53

#define SCE_GIF_CLEAR_TAG(x) (*(u_long128 *)(x) = (u_long128)0)
#define SCE_GIF_SET_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((u_long)(nloop) | ((u_long)(eop) << 15) | ((u_long)(pre) << 46) | \
     ((u_long)(prim) << 47) | ((u_long)(flg) << 58) | ((u_long)(nreg) << 60))
#define SCE_GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u_long)(prim) | ((u_long)(iip) << 3) | ((u_long)(tme) << 4) | \
     ((u_long)(fge) << 5) | ((u_long)(abe) << 6) | ((u_long)(aa1) << 7) | \
     ((u_long)(fst) << 8) | ((u_long)(ctxt) << 9) | ((u_long)(fix) << 10))
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u_long)(r) | ((u_long)(g) << 8) | ((u_long)(b) << 16) | \
     ((u_long)(a) << 24) | ((u_long)(q) << 32))
#define SCE_GS_SET_UV(u, v) \
    ((u_long)(u) | ((u_long)(v) << 16))
#define SCE_GS_SET_XYZ2(x, y, z) \
    ((u_long)(x) | ((u_long)(y) << 16) | ((u_long)(z) << 32))
#define SCE_GS_SET_XYOFFSET_1(ofx, ofy) \
    ((u_long)(ofx) | ((u_long)(ofy) << 32))
#define SCE_GS_SET_TEX0_1(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u_long)(tbp) | ((u_long)(tbw) << 14) | ((u_long)(psm) << 20) | \
     ((u_long)(tw) << 26) | ((u_long)(th) << 30) | ((u_long)(tcc) << 34) | \
     ((u_long)(tfx) << 35) | ((u_long)(cbp) << 37) | ((u_long)(cpsm) << 51) | \
     ((u_long)(csm) << 55) | ((u_long)(csa) << 56) | ((u_long)(cld) << 61))
#define SCE_GS_SET_TEX1_1(lcm, mxl, mmag, mmin, mtba, l, k) \
    ((u_long)(lcm) | ((u_long)(mxl) << 2) | ((u_long)(mmag) << 5) | \
     ((u_long)(mmin) << 6) | ((u_long)(mtba) << 9) | ((u_long)(l) << 19) | \
     ((u_long)(k) << 32))
#define SCE_GS_SET_BITBLTBUF(sbp, sbw, spsm, dbp, dbw, dpsm) \
    ((u_long)(sbp) | ((u_long)(sbw) << 16) | ((u_long)(spsm) << 24) | \
     ((u_long)(dbp) << 32) | ((u_long)(dbw) << 48) | ((u_long)(dpsm) << 56))
#define SCE_GS_SET_TRXPOS(ssax, ssay, dsax, dsay, dir) \
    ((u_long)(ssax) | ((u_long)(ssay) << 16) | ((u_long)(dsax) << 32) | \
     ((u_long)(dsay) << 48) | ((u_long)(dir) << 59))
#define SCE_GS_SET_TRXREG(rrw, rrh) \
    ((u_long)(rrw) | ((u_long)(rrh) << 32))
#define SCE_GS_SET_TRXDIR(xdr) ((u_long)(xdr))

#define DMA_ID_REFE 0
#define DMA_ID_NEXT 2
#define DMA_ID_REF 3
#define TS_NONE (-1)

#define VOBUF_STATUS_EMPTY 0
#define VOBUF_STATUS_TOPDONE 1
#define VOBUF_STATUS_FULL 2

#define MAX_WIDTH 720
#define MAX_HEIGHT 576
#define MAX_MBX (MAX_WIDTH / 16)
#define MAX_MBY (MAX_HEIGHT / 16)

#define N_VOBUF 2
#define N_GSBUF 2
#define VO_TAG_HEADER_SIZE 0x40 /* Offset of the first field packet (our name). */
#define VO_TAG_SIZE 0x99c0 /* 0x26700 bytes per field tag buffer; our name */

#define VIBUF_SIZE 256
#define VIBUF_ELM_SIZE 2048
#define VIBUF_TS_SIZE (VIBUF_SIZE * 2)

#define READ_UNIT_SIZE (64 * 1024)
#define N_READ_UNIT 5
#define READ_BUFF_SIZE (N_READ_UNIT * READ_UNIT_SIZE)

#define IOP_BUFF_SIZE (12288 * 2)
#define AUDIO_BUFF_SIZE (IOP_BUFF_SIZE * 2)
#define VIDEO_DEC_STACK_SIZE (16 * 1024)
#define MPEG_WORK_SIZE 0x1c9168 /* SCE_MPEG_BUFFER_SIZE(720, 576) */

#define MP2_ALIGN64(n) (((n) + 63) & ~63) /* our name */
#define MP2_MIN(x, y) (((x) < (y)) ? (x) : (y)) /* our name */
#define UncachedAddr(val) ((void *)((u_int)(val) | NU_UNCACHED)) /* from Sony ezmovie */
#define DmaAddr(val) ((void *)((u_int)(val) & 0x0fffffff)) /* from Sony ezmovie */
#define MP2_VOBUF_DATA_SIZE MP2_ALIGN64(sizeof(VoData) * N_VOBUF)
#define MP2_VOBUF_TAG_SIZE MP2_ALIGN64(sizeof(VoTag) * N_VOBUF)
#define MP2_VIBUF_TAG_SIZE MP2_ALIGN64(sizeof(sceDmaTag) * (VIBUF_SIZE + 1))
#define MP2_MPEG_WORK_SIZE MP2_ALIGN64(MPEG_WORK_SIZE)
#define MP2_READ_BUF_SIZE MP2_ALIGN64(sizeof(ReadBuf))
#define MP2_AUDIO_BUFF_SIZE MP2_ALIGN64(AUDIO_BUFF_SIZE)
#define MP2_VIBUF_DATA_SIZE MP2_ALIGN64(VIBUF_SIZE * VIBUF_ELM_SIZE)
#define MP2_DEC_STACK_SIZE MP2_ALIGN64(VIDEO_DEC_STACK_SIZE)
#define MP2_TIMESTAMP_SIZE MP2_ALIGN64(sizeof(TimeStamp) * VIBUF_TS_SIZE)
#define MP2_TOTAL_BUF_SIZE (64 + MP2_VOBUF_DATA_SIZE + MP2_VOBUF_TAG_SIZE + \
    MP2_VIBUF_TAG_SIZE + MP2_MPEG_WORK_SIZE + MP2_READ_BUF_SIZE + \
    MP2_AUDIO_BUFF_SIZE + MP2_VIBUF_DATA_SIZE + MP2_DEC_STACK_SIZE + \
    MP2_TIMESTAMP_SIZE)

#define VD_STATE_NORMAL 0
#define VD_STATE_ABORT 1
#define VD_STATE_FLUSH 2
#define VD_STATE_END 3

#define AU_STATE_INIT 0
#define AU_STATE_PRESET 1
#define AU_STATE_PLAY 2
#define AU_STATE_PAUSE 3

#define sceMpegStrM2V 0
#define sceMpegStrPCM 2

#define sceMpegCbError 0
#define sceMpegCbNodata 1
#define sceMpegCbStopDMA 2
#define sceMpegCbRestartDMA 3
#define sceMpegCbBackground 4
#define sceMpegCbTimeStamp 5

/* Sony libmpeg decoder handle (0x48 bytes). */
typedef struct {
    int width;
    int height;
    int frameCount;
    long pts;
    long dts;
    u_long flags;
    long pts2nd;
    long dts2nd;
    u_long sys_flags;
    void *nextstr;
    void *next_c;
} sceMpeg;

/* Timestamp entry for video input buffer (0x18 bytes; our name from ezmovie). */
typedef struct {
    long pts;
    long dts;
    int pos;
    int len;
} TimeStamp;

/* Union for writing the low 64 bits of a sceDmaTag header (our name). */
typedef union {
    sceDmaTag tag;
    u_long lo;
} Mp2DmaTag;

/* Saved IPU/DMA channel state for stop/restart (0x24 bytes; our name, from Sony ezmovie). */
typedef struct {
    u_int d4madr;
    u_int d4tadr;
    u_int d4qwc;
    u_int d4chcr;
    u_int d3madr;
    u_int d3qwc;
    u_int d3chcr;
    u_int ipubp;
    u_int ipuctrl;
} sceIpuDmaEnv;

/* Video input ring buffer (0x60 bytes; our name from Sony ezmovie). */
typedef struct {
    u_long128 *data;
    sceDmaTag *tag;
    int n;
    int dmaStart;
    int dmaN;
    int readBytes;
    int buffSize;
    sceIpuDmaEnv env;
    int sema;
    int isActive;
    long totalBytes;
    TimeStamp *ts;
    int n_ts;
    int count_ts;
    int wt_ts;
} ViBuf;

/* Video decoder state (0xb8 bytes; our name from ezmovie). */
typedef struct {
    sceMpeg mpeg;
    ViBuf vibuf;
    int state;
    int sema;
    int hid_endimage;
    int hid_vblank;
} VideoDec;

/* SPU2 stream header chunk (0x20 bytes; our name, from Sony ezmovie). */
typedef struct {
    char id[4];
    int size;
    int type;
    int rate;
    int ch;
    int interSize;
    int loopStart;
    int loopEnd;
} SpuStreamHeader;

/* SPU2 stream body chunk header (0x08 bytes; our name, from Sony ezmovie). */
typedef struct {
    char id[4];
    int size;
} SpuStreamBody;

/* Audio decoder state (0x5c bytes; our name, from Sony ezmovie). */
typedef struct {
    int state;
    SpuStreamHeader sshd;
    SpuStreamBody ssbd;
    int hdrCount;
    u_char *data;
    int put;
    int count;
    int size;
    int totalBytes;
    int iopBuff;
    int iopBuffSize;
    int iopLastPos;
    int iopPausePos;
    int totalBytesSent;
    int iopZero;
} AudioDec;

/* Ring buffer for reading MPEG stream chunks from file (0x5000c bytes). */
typedef struct {
    u_char data[READ_BUFF_SIZE];
    int put;
    int count;
    int size;
} ReadBuf;

/* Decoded RGBA32 video frame buffer (0x195000 bytes). */
typedef struct {
    u_char v[MAX_WIDTH * MAX_HEIGHT * 4];
} VoData;

/* GS image transfer DMA tag buffer for both fields (0x4ce40 bytes). */
typedef struct {
    int status;
    u_char padding[VO_TAG_HEADER_SIZE - sizeof(int)];
    u_int v[N_GSBUF][VO_TAG_SIZE];
} VoTag;

/* Rectangle in 12.4 fixed-point GS coordinates (our name, from Sony ezmovie). */
typedef struct {
    int x, y, w, h;
} Mp2Rect;

/* Video output double buffer (0x14 bytes). */
typedef struct {
    VoData *data;
    VoTag *tag;
    /* The decoder advances write and count together with interrupts masked.
     * VBlank reads both, and the end-of-image interrupt decrements count. */
    volatile int write;
    volatile int count;
    int size;
} VoBuf;

/* Sony libmpeg callback data structures (from libmpeg.h; names not in types.h are ours). */
typedef struct {
    int type;
    char *errMessage;
} sceMpegCbDataError;

typedef struct {
    int type;
    long pts;
    long dts;
} sceMpegCbDataTimeStamp;

typedef struct {
    int type;
    u_char *header;
    u_char *data;
    int len;
    long pts;
    long dts;
} sceMpegCbDataStr;

typedef union {
    int type;
    sceMpegCbDataError error;
    sceMpegCbDataTimeStamp ts;
    sceMpegCbDataStr str;
} sceMpegCbData;

typedef int (*sceMpegCallback)(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);

/* Sony kernel interrupt helpers and libmpeg/libsdr functions */
int DIntr(void);
int EIntr(void);
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work_area, int work_area_size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, void *rgb32, int mbcount);
int sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, int type, sceMpegCallback callback, void *anydata);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, int strType, int ch, sceMpegCallback callback, void *anydata);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *ring, int ringSize);
int sceSdRemoteInit(void);
int sceSdRemote(int arg, ...);
void *sceSifAllocIopHeap(u_int size);
int sceSifFreeIopHeap(void *addr);
u_int sceSifSetDma(sceSifDmaData *sdd, int len);
int sceSifDmaStat(u_int id);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
void sceGsPutDrawEnv(sceGifTag *giftag);
void sceGsSwapDBuff(sceGsDBuff *db, int id);
void sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short refx, short refy, short half);
sceDmaChan *sceDmaGetChan(int id);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceGifPkInit(sceGifPacket *pPacket, u_long128 *pBase);
void sceGifPkReset(sceGifPacket *pPacket);
u_int sceGifPkTerminate(sceGifPacket *pPacket);
void sceGifPkCnt(sceGifPacket *pPacket, int opt1, int opt2, int opt3);
void sceGifPkRef(sceGifPacket *pPacket, u_long128 *pRef, u_int size, int opt1, int opt2, int opt3);
void sceGifPkEnd(sceGifPacket *pPacket, int opt1, int opt2, int opt3);
u_int *sceGifPkReserve(sceGifPacket *pPacket, u_int count);
void sceGifPkOpenGifTag(sceGifPacket *pPacket, u_long128 gifTag);
void sceGifPkCloseGifTag(sceGifPacket *pPacket);
void sceGifPkAddGsAD(sceGifPacket *pPacket, u_int addr, u_long data);

/* Globals shared across mp2play translation units */
extern int isWithAudio;
extern void *allocbuff;
extern nuplayvideohandler *PlaybackHandlerFn;
extern sceGsDBuff playvideo_db;
extern VoBuf voBuf;
extern ReadBuf *readBuf;
extern int videoDecTh;
extern NUFILE infile;
extern VideoDec videoDec;
extern AudioDec audioDec;
extern NUINTHANDLER vbshan;

extern VoData *voBufData;
extern VoTag *voBufTag;
extern sceDmaTag *viBufTag;
extern u_char *mpegWork;
extern u_char *audioBuff;
extern u_long128 *viBufData;
extern u_char *videoDecStack;
extern TimeStamp *timeStamp;

/* Functions in mp2play.c */
int NuPlayVideoAssignBuffers(VARIPTR *buffer, VARIPTR *end);
void NuPlayVideoReleaseBuffers(void);
int readMpeg(VideoDec *vd, ReadBuf *rb, NUFILE file);
void switchThread(void);
void initAll(char *bsfilename);
void termAll(void);
void proceedAudio(void);
void videoDecSetDecodeMode(VideoDec *vd, int ni, int np, int nb);
void videoDecBeginPut(VideoDec *vd, u_char **ptr0, int *len0, u_char **ptr1, int *len1);
void videoDecEndPut(VideoDec *vd, int size);
int decBs0(VideoDec *vd);
void videoDecReset(VideoDec *vd);
int videoDecCreate(VideoDec *vd, u_char *work, int workSize, u_long128 *data,
    sceDmaTag *tag, int tagSize, TimeStamp *pts, int n_pts);
int videoDecDelete(VideoDec *vd);
void videoDecAbort(VideoDec *vd);
u_int videoDecGetState(VideoDec *vd);
u_int videoDecSetState(VideoDec *vd, u_int state);
int videoDecInputCount(VideoDec *vd);
int videoDecInputSpaceCount(VideoDec *vd);
int videoDecFlush(VideoDec *vd);
int videoDecIsFlushed(VideoDec *vd);
int videoDecSetStream(VideoDec *vd, int strType, int ch, sceMpegCallback cb, void *data);
int videoDecPutTs(VideoDec *vd, long pts_val, long dts_val, u_char *start, int length);
int movie(char *name);
int isAudioOK(void);
void videoDecMain(void *arg);
int videoCallback(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int pcmCallback(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
void readBufCreate(ReadBuf *b);
void readBufDelete(ReadBuf *b);
int readBufBeginPut(ReadBuf *b, u_char **ptr);
int readBufEndPut(ReadBuf *b, int size);
int readBufBeginGet(ReadBuf *b, u_char **ptr);
int readBufEndGet(ReadBuf *b, int size);
int mpegError(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int mpegNodata(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int mpegStopDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int mpegRestartDMA(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int mpegTS(sceMpeg *mp, sceMpegCbData *cbdata, void *anydata);
int cpy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);
int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

/* Functions in mp2vidio.c */
void setD3_CHCR(u_int val);
void setD4_CHCR(u_int val);
int viBufCreate(ViBuf *f, u_long128 *data, sceDmaTag *tag, int size, TimeStamp *ts, int n_ts);
int viBufDelete(ViBuf *f);
int viBufReset(ViBuf *f);
void viBufBeginPut(ViBuf *f, u_char **ptr0, int *len0, u_char **ptr1, int *len1);
void viBufEndPut(ViBuf *f, int size);
int viBufAddDMA(ViBuf *f);
int viBufStopDMA(ViBuf *f);
int viBufRestartDMA(ViBuf *f);
int viBufIsActive(ViBuf *f);
void viBufFlush(ViBuf *f);
int viBufModifyPts(ViBuf *f, TimeStamp *new_ts);
int viBufPutTs(ViBuf *f, TimeStamp *ts);
int viBufGetTs(ViBuf *f, TimeStamp *ts);
int viBufCount(ViBuf *f);
void voBufCreate(VoBuf *f, VoData *data, VoTag *tag, int size);
void voBufReset(VoBuf *f);
int voBufIsFull(VoBuf *f);
VoData *voBufGetData(VoBuf *f);
void voBufDelete(VoBuf *f);
int voBufIsEmpty(VoBuf *f);
VoTag *voBufGetTag(VoBuf *f);
void voBufIncCount(VoBuf *f);
void voBufDecCount(VoBuf *f);

/* Functions in mp2audec.c */
int audioDecCreate(AudioDec *ad, u_char *buff, int buffSize, int iopBuffSize);
int audioDecDelete(AudioDec *ad);
void audioDecBeginPut(AudioDec *ad, u_char **ptr0, int *len0, u_char **ptr1, int *len1);
void audioDecEndPut(AudioDec *ad, int size);
int audioDecIsPreset(AudioDec *ad);
void audioDecStart(AudioDec *ad);
void audioDecReset(AudioDec *ad);
void audioDecPause(AudioDec *ad);
void audioDecResume(AudioDec *ad);
int audioDecSendToIOP(AudioDec *ad);

/* Functions in mp2disp.c */
void clearGsMem(int r, int g, int b, int disp_width);
void setImageTag(u_int *tags, void *image, int index, int image_w, int image_h);
void vblankHandler(void);
void startDisplay(int waitEven);
void endDisplay(void);
int handler_endimage(int ca);

#endif
