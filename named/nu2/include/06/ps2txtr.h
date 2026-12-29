#ifndef PS2TXTR_H
#define PS2TXTR_H
#include "nu3d.h"

/* Our field names for the forward declaration in types.h. */
#define TX_LEVELS 7
#define TX_CLUT4 16
#define TX_CLUT8 256
#define TX_CLUT_HEADER 96
#define TX_CLUT_BYTES (TX_CLUT8 * sizeof(int))
#define TX_BLOCK 256
#define TX_PAGE 8192
#define TX_ROW 64
#define TX_ALPHA 128
#define TX_ALIGN(n,a) (((n)+(a)-1) & -(a))
struct ps2tex_s {
    int reserved[2];
    unsigned short bottom, top, blocks, pad;
    unsigned short tw, th;
    void *load[TX_LEVELS];
    int packet_size[TX_LEVELS];
    unsigned int storage[TX_LEVELS];
    unsigned short tbp[TX_LEVELS], tbw[TX_LEVELS], upload_width[TX_LEVELS];
    unsigned char levels, psm, upload_psm, tcc, texa, tfx;
    unsigned long *palette, *temp_palette;
    unsigned short cbp, cbw, cpsm, pal_storage, pal_size, pad2;
    unsigned int base;
};

/* Our names for GS register IDs, pixel formats and field packers. */
enum {
    GS_TEX0_1 = 6, GS_TEX0_2, GS_TEXCLUT = 0x1c,
    GS_MIPTBP1_1 = 0x34, GS_MIPTBP1_2, GS_MIPTBP2_1, GS_MIPTBP2_2,
    GS_TEXA = 0x3b, GS_TEXFLUSH = 0x3f, GS_BITBLTBUF = 0x50,
    GS_TRXPOS, GS_TRXREG, GS_TRXDIR
};
enum {
    PSMCT32 = 0, PSMCT24, PSMCT16, PSMT8 = 19, PSMT4, PSMT8H = 27,
    PSMZ32 = 48, PSMZ24, PSMZ16
};
#define GS_FIELD(v,n) ((unsigned long)(v) << (n))
#define GS_TEX0(bp,bw,psm,tw,th,tcc,tfx,cbp,cpsm,cld) \
    (GS_FIELD(bp,0) | GS_FIELD(bw,14) | GS_FIELD(psm,20) | GS_FIELD(tw,26) | \
     GS_FIELD(th,30) | GS_FIELD(tcc,34) | GS_FIELD(tfx,35) | GS_FIELD(cbp,37) | \
     GS_FIELD(cpsm,51) | GS_FIELD(cld,61))
#define GS_MIP(tex,i) (GS_FIELD((tex)->tbp[i],0) | GS_FIELD((tex)->tbw[i],14) | \
    GS_FIELD((tex)->tbp[(i)+1],20) | GS_FIELD((tex)->tbw[(i)+1],34) | \
    GS_FIELD((tex)->tbp[(i)+2],40) | GS_FIELD((tex)->tbw[(i)+2],54))
#define GS_BITBLT(sw,sp,db,dw,dp) (GS_FIELD(sw,16) | GS_FIELD(sp,24) | GS_FIELD(db,32) | \
    GS_FIELD(dw,48) | GS_FIELD(dp,56))
#define VIF_DIRECT 0x50000000
#define GIF_AD 14
#define GIF_IMAGE 2
#define GS_WRITE(p,reg,data) { *p.u64++ = (data); *p.u64++ = (reg); }
void *gsBeginGifPacket(void *ptr, int loops, int eop, int pre, int prim, int format, int nreg, ...);
void *gsCloseGifPacket(void *ptr);
void *vtBeginDirect(void *ptr, int size);
void *vtCloseDirect(void *ptr);
void *NuRndrStreamAlloc(int qwords);
void NuPs2GetCurrentBackBuffer(sceGsFrame *frame);
void NuPs2GetCurrentFrontBuffer(sceGsFrame *frame);
void NuPs2GetCurrentZBuffer(sceGsZbuf *zbuf);
extern int PS2_REZ_W, PS2_REZ_H, gs_botfree, numtl_force_mipmap;
int NuTexGetPointers(int id, NUTEX **tex, PS2TEX_T **ps2);
int NuTexReserve(int bytes);
void *NuPs2TxUploadPal(void *ptr, PS2TEX_T *tex, int end);
unsigned long Ps2TxGetTex0(PS2TEX_T *tex, PS2TEX_T *pal);
void NuPs2ChangeTexPalStreamTemp(PS2TEX_T *tex, int *palette);
void NuRndrStreamAddMtl(RNDRSTREAM *stream, NUMTL *mtl);
sceGsFrame *NuRndrGetFrame(void);
float NuVpPixelWidth(float x);
float NuVpPixelHeight(float y);
unsigned long NuTexGetTex0(int tid, int palette);
NUMTX *NuCameraGetViewMtx(void);
#endif
