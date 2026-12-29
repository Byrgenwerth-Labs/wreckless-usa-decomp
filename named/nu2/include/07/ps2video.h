#ifndef PS2VIDEO_H
#define PS2VIDEO_H
#include "nups2.h"

#define VIDEO_FILE "..\\nu2.ps2\\nups2\\ps2video.c"
#define TB_SLOTS 16
#define TB_VU1 1
#define TB_CPU 0
#define T0_COUNT 0x10000000
#define T0_MODE 0x10000010
#define T1_COUNT 0x10000800
#define T1_MODE 0x10000810
#define TIMER_HBLANK 0x83
#define TIMER_USER 0x82
#define TIMER_VIDEO 0x9f
#define TIMER_MASK 0xffff
#define TIMER_PERIOD 0x10000
#define GS_RANGE 4096
#define GS_CENTRE (GS_RANGE / 2)
#define GS_MAX_DEPTH 8388607.0f
#define GS_PAGE_PIXELS 2048
#define GS_PAGES 512
#define GS_PAGE_W 64
#define GS_PAGE_H 32
#define GS_BLOCK_BYTES 256
#define GS_PAGE_BLOCKS 32
#define GS_VRAM_SIZE (4 * 1024 * 1024)
#define INTC_VB_S 2
#define INTC_VB_E 3
#define INTC_VIF1 5
#define DMAC_VIF1 1
#define DMAC_GIF 2
#define DMAC_ENABLEW 0x1000f590
#define DMAC_SUSPEND 0x10000
#define DMA_MARK_WAIT 24
#define DMA_MARK_FINISH 25
#define DMA_NO_SPR 0x7fffffff
#define DMA_IRQ 0x80
#define GIF_MODE 0x10003010
#define GIF_IMT 2
#define GIF_AD 14
#define GS_PRMODECONT 0x1a
#define GS_FRAME_1 0x4c
#define GS_XYOFFSET_1 0x18
#define GS_SCISSOR_1 0x40
#define GS_TEST_1 0x47
#define GS_PRIM 0
#define GS_RGBAQ 1
#define GS_XYZF2 4
#define GS_SPRITE 6
#define GS_GREATER 3
#define MAX_CHUNKS 32
#define AVI_FOURCC 4
#define NTSC_LINES 262
#define PAL_LINES 312
#define NTSC_RATE 60
#define PAL_RATE 50
#define SWAP_ENABLE_DELAY 50
#define SWAP_DISABLE_DELAY 100
#define GS_DMA_INTERVAL 4
enum { VIDEO_480, VIDEO_AUTO, VIDEO_NTSC, VIDEO_PAL, VIDEO_PAL_FRAME,
       VIDEO_NTSC_FRAME, VIDEO_PAL_FIELD, VIDEO_NTSC_FIELD };

/* Our names for the timing bar layout, video settings and RIFF header.
 * The first two and last three video settings are unknown. */
typedef struct NuTimeBars {
    int value[TB_SLOTS][2];
    int start[TB_SLOTS];
    int peak[TB_SLOTS];
    unsigned int colour[TB_SLOTS];
    int last[TB_SLOTS];
    char *label[TB_SLOTS];
} NuTimeBars;

typedef struct {
    int unknown[2];
    int magh;
    int other[3];
} NuVideoSettings;

typedef struct {
    char id[4];
    int length;
    char type[4];
} NuChunkHeader;

int AddIntcHandler(int cause, int (*handler)(int), int next);
int AddDmacHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int RemoveDmacHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int EnableDmac(int cause);
int DisableDmac(int cause);
void *sceGsSyncVCallback(int (*handler)(int));
int sceGsSyncPath(int mode, unsigned short timeout);
void sceDevVif0Reset(void);
void sceDevVif1Reset(void);
void sceDevVu0Reset(void);
void sceDevVu1Reset(void);
void sceGsResetPath(void);
void sceDmaReset(int mode);
sceDmaChan *sceDmaGetChan(int chan);
void sceGsResetGraph(short mode, short interlace, short output, short field);
void sceGsSetDefDBuffDc(sceGsDBuffDc *db, short psm, short w, short h, short ztest, short zpsm, short clear);
void sceGsSetHalfOffset(sceGsDrawEnv1 *env, short x, short y, short field);
void sceGsSetHalfOffset2(sceGsDrawEnv2 *env, short x, short y, short field);
void sceGsSwapDBuffDc(sceGsDBuffDc *db, int frame);
void iFlushCache(int mode);
int NuFilePos(NUFILE file);
int ifnVif1(int cause);
int ifnVBlankE(int cause);
int ifnVBlankS(int cause);
int idmacGs(int channel);
int idmacVif1(int channel);
int GetElapsedTime(void);
void tbslotReset(NuTimeBars *bars, int slot);
int tbslotEndFn(NuTimeBars *bars, int slot);
int StartChunk(NUFILE file, char *id, char *type);
int StartChunkLength(NUFILE file, char *id, char *type, int length);
void EndChunk(NUFILE file);
extern int nutex_use_path3, nurndr_half_offset;
extern NUFNT *system_font;
extern int NuFntHeight, NuFntBase;
void NuFntSet(NUFNT *font);
void NuFntPrintEx(int x, int y, int align, char *format, ...);
void NuRndrQuad2d(NUVTX_TLTC1 *vertices, NUMTL *material);
/* Our names for the standard bitmap, AVI and index records. */
typedef struct {
    unsigned short pad;
    unsigned short signature;
    unsigned int size;
    unsigned short reserved1, reserved2;
    unsigned int offset;
} NuBmpHeader;

typedef struct {
    int size, width, height;
    unsigned short planes, bits;
    int compression, imageSize, xResolution, yResolution, colours, important;
} NuBitmapInfo;

typedef struct {
    int microseconds, bytesPerSecond, padding, flags;
    int frames, initialFrames, streams, bufferSize;
    int width, height, reserved[4];
} NuAviMain;

typedef struct {
    int type, handler, flags, priorityAndLanguage, initialFrames;
    int scale, rate, start, length, bufferSize, quality, sampleSize;
    short left, top, right, bottom;
} NuAviStream;

typedef struct {
    int id, flags, offset, size;
} NuAviIndex;

#define BMP_SIGNATURE 0x4d42
#define PIXEL_BYTES 3
#define GS_PSMCT32 0
#define GS_PSMCT24 1
#define AVI_DATA ((u_char *)0x04000000)
#define AVI_DATA_LIMIT 0x3ffff800
#define AVI_INDEX_COUNT 72000
#define AVI_MOVI_POS (2048 - 12)
#define AVI_FLAGS 0x810
#define AVI_KEYFRAME 0x10
#define AVI_VIDEO 0x73646976
#define AVI_DIB 0x20424944
#define AVI_00DB 0x62643030
#define USEC_PER_SEC 1000000
#define AVI_FRAME_BYTES (AVI_REZ_W * AVI_REZ_H * PIXEL_BYTES)
#define GS_IMAGE_BLOCKS (PS2_REZ_W * PS2_REZ_H / GS_PAGE_W)
void sceGsSetDefStoreImage(sceGsStoreImage *image, short base, short pitch, short format,
                           short x, short y, short width, short height);
void sceGsExecStoreImage(sceGsStoreImage *image, void *buffer);
void NuFileGetCurrentDirectory(char *dir);
void NuFileSetCurrentDirectory(char *dir);
u_char *GenerateGammaTable(float gamma);
void GammaCorrect(u_char *pixel);
int abs(int value);
#endif
