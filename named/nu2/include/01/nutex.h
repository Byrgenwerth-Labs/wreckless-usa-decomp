#ifndef NUTEX_H
#define NUTEX_H

#include "nu2.h"

/* The ps2tex_s tag and PS2TEX_T typedef survive in types.h. Field names,
 * flags, private types and constants below are ours. */
#define NU_TEX_LEVELS 7
#define NU_TEX_DEFAULT_COUNT 1024
#define NU_TEX_MAX_RESERVES 256
#define NU_TEX_PAGE_SLOTS 64
#define NU_TEX_BLOCK_BYTES 256
#define NU_TEX_PAGE_BLOCKS 32
#define NU_TEX_GS_BLOCKS 0x4000
#define NU_TEX_PAGE_ALIGN(n) (((n) + NU_TEX_PAGE_BLOCKS - 1) & ~(NU_TEX_PAGE_BLOCKS - 1U))

struct ps2tex_s {
    PS2TEX_T *next, *prev;                  /* guess, GS residency list */
    unsigned short bottom, top, blocks;
    unsigned long uploaded : 1;
    unsigned short p2w, p2h;
    sceDmaTag *image[NU_TEX_LEVELS];
    unsigned int image_size[NU_TEX_LEVELS];
    unsigned int gs_size[NU_TEX_LEVELS];
    unsigned short tbp[NU_TEX_LEVELS];
    unsigned short tbw[NU_TEX_LEVELS];
    unsigned short dbw[NU_TEX_LEVELS];
    unsigned char levels, psm, upload_psm, tcc, texa, tfx;
    sceDmaTag *palette, *temp_palette;
    unsigned short cbp, cbw, cpsm, palette_gs_size, palette_size;
    int temp_addr;
};

/* All table indexing uses a 224-byte stride. The platform data area
 * is 192 bytes, of which the PS2 texture routines clear and use 176. */
typedef struct {
    NUTEX tex;
    short refs;
    int used : 1;
    int external : 1;
    union {
        PS2TEX_T ps2;
        unsigned char storage[192];
    } platform __attribute__((aligned(16)));
} NuTexInfo;

/* On-disk layouts, names are ours. Native version zero packs a square
 * upload width in each image header. Version one carries both widths. */
typedef struct {
    unsigned int width, height, blocks;
    unsigned char type, psm, levels, tcc;
} NuNativeTex0;

typedef struct {
    unsigned short width, version, height, reserved;
    unsigned int blocks;
    unsigned char type, psm, upload_psm;
    unsigned int levels : 7;
    unsigned int tcc : 1;
} NuNativeTex;

typedef struct {
    unsigned int size, gs_size, cbw, cpsm;
} NuNativePal;

typedef struct {
    unsigned int size, gs_size, tbw, skip;
} NuNativeImage0;

typedef struct {
    unsigned int size, gs_size, tbw, dbw, skip;
} NuNativeImage;

typedef struct {
    /* Place the 14-byte file header so the 32-bit fields are aligned. */
    unsigned short : 16;
    unsigned short type;
    unsigned int size;
    unsigned short reserved1, reserved2;
    unsigned int offset;
} NuBmpFile;

typedef struct {
    unsigned int size, width, height;
    unsigned short planes, bit_count;
    unsigned int compression, image_size;
    int x_pixels_per_metre, y_pixels_per_metre;
    unsigned int colours_used, colours_important;
} NuBmpInfo;

typedef struct {
    unsigned int b : 8, g : 8, r : 8, a : 8;
} NuBmpColour;

extern int nutex_alloc_cnt, nutex_total_xfer_this_frame, nutex_peak_xfer_per_frame;
extern int txupload_on, nutex_use_path3, nutex_display_lod, sys_mm_k, sys_mm_l;
extern int gs_top, gs_ptr, gs_botfree;

int NuTexGetSysBuffSize(int count);
void NuTexInitEx(VARIPTR *buffer, int count);
void NuTexClose(void);
int NuTexReserve(int size);
void NuTexUnReserve(void);
NUTEX *NuTexReadBitmap(char *name);
NUTEX *NuTexReadBitmapMMEx(char *name, int mip_count, VARIPTR *buffer, VARIPTR *end);
NUTEX *NuTexReadBitmapMM(char *name, int mip_count);
NUTEX *NuTexReadBitmapMem(unsigned char *data);
VARIPTR NuTexSetRenderTarget(VARIPTR ptr, int tid);
int NuTexCreate(NUTEX *tex);
void NuTexDestroy(int tid);
int NuTexCreateEx(NUTEX *tex, VARIPTR *buffer, VARIPTR *end);
int NuTexCreateStream(NUTEX *tex);
VARIPTR NuTexAccomodate(VARIPTR ptr, int tid, int first_level);
void NuTexPalChange(int tid, int *pal);
void NuTexPalChangeStreamTemp(int tid, int *pal);
VARIPTR NuTexSet(VARIPTR ptr, int tid, char context);
VARIPTR NuTexSetPal(VARIPTR ptr, int tid, int palid, char context);
void NuTexSetTFXMode(int tid, int mode);
void NuTexDisplayTexturePage(int page, int alpha, float depth);
int NuTexRecoverNativeDataEx(int tid, unsigned char *data, int size,
                             int header, int palette, int images);
VARIPTR NuTexWriteMaterialSettings(VARIPTR ptr, NUMTL *mtl);
int NuTexRef(int tid);
int NuTexUnRef(int tid);
NUTEXTYPE NuTexType(int tid);
int NuTexWidth(int tid);
int NuTexHeight(int tid);
int NuTexHasAlpha(int tid);
int NuTexAlphaBits(NUTEXTYPE type);
int NuTexPixelSize(NUTEXTYPE type);
int NuTexImgSize(NUTEXTYPE type, int width, int height);
int NuTexImgSizeMM(NUTEXTYPE type, int width, int height, int mip_count);
int NuTexPalSize(NUTEXTYPE type);
int NuTexRecoverNativeData(int tid, unsigned char *data, int size);
int NuTexReadNative(char *name, unsigned char *buffer, int size, int *used);
int NuTexGetPointers(int tid, NUTEX **tex, PS2TEX_T **ps2);
void NuTexFlushTemp(void);
void NuTexAssignAddr(int tid, int addr);
void NuTexAssignTempAddr(int tid);
int NuTexGetReqSize(int tid, int level);
void NuTexCloneTempAddr(int tid, int source);
void NuTexCloneZbufferAddr(int tid);
unsigned long NuTexGetTex0(int tid, int palid);
void NuTexAccomodateRS(RNDRSTREAM *rs, int tid, int first_level);
VARIPTR NuTexSetZBuffer(VARIPTR ptr, int tid);
int NuTexGetTextAddr(int tid);
void NuTexSetTempAddr(int tid, int addr);

void ps2videoGetFreeMem(int *bottom, int *top);
void NuPs2GetCurrentZBuffer(sceGsZbuf *zbuf);
int NuPs2TxDestroy(PS2TEX_T *tx);
int NuPs2TxCreate(NUTEX *tex, PS2TEX_T *tx);
void NuPs2ChangeTexPal(PS2TEX_T *tx, int *pal);
void NuPs2ChangeTexPalStreamTemp(PS2TEX_T *tx, int *pal);
void Ps2TxSetTFXMode(PS2TEX_T *tx, int mode);
VARIPTR NuPs2TxGenUpload(void *ptr, PS2TEX_T *tx, int addr, int first_level);
VARIPTR NuPs2TxUploadPal(void *ptr, PS2TEX_T *tx, int addr);
VARIPTR Ps2TxSetStateData(VARIPTR ptr, PS2TEX_T *tx, PS2TEX_T *pal, char context);
VARIPTR Ps2TxSetSurfaceStateData(VARIPTR ptr, int surface);
unsigned long Ps2TxGetTex0(PS2TEX_T *tx, PS2TEX_T *pal);
void NuRndrRect(NURECT *rect);

#endif
