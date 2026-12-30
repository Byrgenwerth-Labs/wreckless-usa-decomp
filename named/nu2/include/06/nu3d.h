#ifndef NU3D_H
#define NU3D_H
#include "nu2.h"

/* Our names for private structures, masks and script limits. */
#define NU_ALIGN4(n) (((n) + 3U) & ~3U)
#define NU_FILE3D(name) "..\\nu2.ps2\\nu3d\\" name ".c"
#define NTA_LABELS 64
#define NTA_GLOBALS 256
#define NTA_LABEL_LEN 20
#define NTA_LISTS 64
#define NTA_SIGNALS 32
#define NTA_STACK 16
typedef struct NuTexAnimList {
    NUTEXANIM *head;
    struct NuTexAnimList *next, *prev;
} NuTexAnimList;

int strcasecmp(const char *s, const char *t);
int abs(int x);
NUFPAR *NuFParCreate(char *filename);
int NuFParGetInt(NUFPAR *parser);
int NuFParGetLine(NUFPAR *parser);
int NuFParGetWord(NUFPAR *parser);
int NuFParInterpretWord(NUFPAR *parser);
void NuFParDestroy(NUFPAR *parser);
void NuFParPushCom(NUFPAR *parser, NUFPCOMJMP *commands);
void NuDisableVBlank(void);
void NuEnableVBlank(void);
void NuTexAnimProgDestroy(NUTEXANIMPROG *prog);
void NuTexAnimProgWrite(char *filename, NUTEXANIMPROG *prog);
void NuTexAnimProgAssembleEnd(NUTEXANIMPROG *prog);
void NuTexAnimEnvDestroy(NUTEXANIMENV *env);
NUTEXANIMPROG *NuTexAnimProgReadScript(VARIPTR *buffer, char *file);
void NuTexAnimEnvProc(NUTEXANIMENV *env);
void NuTexAnimAddList(NUTEXANIM *anim);
void NuTexAnimRemoveList(NUTEXANIM *anim);
void NuTexAnimDestroy(NUTEXANIM *anim);
void NuTexAnimProgSysInit(void);
void NuTexAnimProgRelease(void);
NUTEXANIMPROG *NuTexAnimProgFind(char *name);
NUTEXANIMPROG *NuTexAnimProgCreate(VARIPTR *buffer, int bytes, char *name);
NUTEXANIMPROG *NuTexAnimProgRead(VARIPTR *buffer, char *name);
NUTEXANIMENV *NuTexAnimEnvCreate(VARIPTR *buffer, NUMTL *mtl, short *tids, NUTEXANIMPROG *prog);
void NuTexAnimEnvReset(NUTEXANIMENV *env);
void NuTexAnimRestart(void);
void NuTexAnimSetSignals(unsigned int signals);
void NuTexAnimProcessList(NUTEXANIM *anim);
NUTEXANIM *NuTexAnimFind(NUTEXANIM *anim, char *name);
NUTEXANIM *NuTexAnimCreate(VARIPTR *buffer, NUTEXANIMPROG *prog, NUMTL *mtl, short *tids, int count);
void NuTexAnimProcess(void);
void NuTexAnimProgInit(NUTEXANIMPROG *prog);
void NuTexAnimResetList(NUTEXANIM *anim);
void NuRndrCopyScreen(RNDRSTREAM *stream);
int NuRndrCopyScreenInit(void);
void NuRndrCopyScreenTerminate(void);
extern int numtl_sortpri_pre_glass;
int NuMtlAddPriCallBack(NUMTLPRICBINFO *info, int mask);
void NuMtlRemovePriCallBack(NUMTLPRICBINFO *info);

extern NUCAMERA global_camera;
void NuMtxInvR(NUMTX *dst, NUMTX *src);
NUMTL *NuMtlIterate(int reset);
void *vpDmaTag_Cnt(void *ptr);
void *vpDmaTag_Close(void *ptr);
void *vpDmaTag_RefEx(void *ptr, void *ref, unsigned int vif0, unsigned int vif1);
#define VIF_FLUSHE 0x10000000
#define VIF_UNPACK_V4_32(n,addr) (0x6c000000 | ((n) << 16) | (addr))

/* Our name for one cached water table. */
typedef struct {
    float *data;
    float speed, amplitude;
} NuWaterTable;
/* Our overlay for GIF tags copied a word at a time into VIF packets. */
typedef union {
    sceGifTag tag;
    unsigned long halves[2];
    unsigned int words[4];
} NuGif;
#define DMA_CALL 0x50
#define DMA_RET 0x60
#define VIF_CYCLE(wl,cl) (0x01000000 | ((wl)<<8) | (cl))
#define VIF_UNPACK(format,n,addr) ((format) | ((n)<<16) | (addr))
#define VIF_V4_16 0x6d000000
#define VIF_V3_32 0x68000000
#define VIF_V2_32 0x64000000
#define VIF_V4_8 0x6e000000
#define VIF_UNSIGNED 0x4000
#define VIF_TOP 0x8000
#define VIF_MSCAL(addr) (0x14000000 | (addr))
#define NU_WRITE_TAG(p,g) { *p.u32++ = g.words[0]; *p.u32++ = g.words[1]; \
                            *p.u32++ = g.words[2]; *p.u32++ = g.words[3]; }
void *vpDmaTag_CntEx(void *ptr, unsigned int vif0, unsigned int vif1);
void *vpDmaTag_Ret(void *ptr);
double pow(double x, double y);
sceDmaTag *NuCvtDmaFaceOn(VARIPTR *dst, NUFACEON *faces, int count,
                          int flags, unsigned int *colours, NUMTL *mtl);
sceDmaTag *NuCvtDmaFaceY(VARIPTR *dst, NUFACEON *faces, int count,
                          int flags, unsigned int *colours, NUMTL *mtl);
int NuCvtSizeDmaBezTriCFromIdx(WORD *indices, int count);
sceDmaTag *NuCvtDmaBezTriCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices, int count);
int NuCvtTriStreamCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices,
                           int count, NUMTL *mtl);
int NuCvtTriStripStreamCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices,
                                int count, NUMTL *mtl);
int NuCvtSizeDmaTriCFromIdx(WORD *indices, int count, NUMTL *mtl, int *colourSize);
sceDmaTag *NuCvtDmaTriCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, int flags,
                               unsigned int *colours, WORD *indices, int count, NUMTL *mtl);
int NuCvtSizeDmaTriStripCFromIdx(WORD *indices, int count, NUMTL *mtl, int *colourSize);
sceDmaTag *NuCvtDmaTriStripCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, int flags,
                               unsigned int *colours, WORD *indices, int count, NUMTL *mtl);
void NuPs2CreateFaceOn(NUGOBJ *obj);
void NuCvtCalcFastPoint(NUVEC *min, NUVEC *max, NUMTL *mtl);
void NuPs2CreateRenderStream(NUGOBJ *obj);
void NuPs2DestroyRenderStream(NUGOBJ *obj);
void NuCvtDestroyPacketInfo(void);
void GammaCorrect(unsigned char *rgb);
unsigned char *GenerateGammaTable(float gamma);
void NuCvtGeoSetColourRefOffset(int offset);
void NuCvtGeoFixup(NUCOLOURREF *ref, unsigned char *base);
void NuCvtGeoBeginColourRef(NUCOLOURREF *start);
NUCOLOURREF *NuCvtGeoEndColourRef(void);
int NuCvtSizeDmaFaceOn(NUFACEON *faces, int count, int flags, int *colourSize);
int NuCvtSizeDmaFaceY(NUFACEON *faces, int count, int flags, int *colourSize);
void NuCvtSetMaxSpan(float span);
extern int nugscn_generate_colourref;
void *NuStreamGetOutputBuffer(int index);
void NuPs2CreateSkinNorm(NUGOBJ *obj);
void NuPs2CreateSkinSmooth(NUGOBJ *obj);

/* Our names for the conversion-time primitive and packet layouts. */
#define SKIN_MATRICES 8
#define SKIN_TRIS 14
#define SKIN_POINTS (SKIN_TRIS * 3)
typedef struct {
    NUVTX_TC1 vtx[6];
    int vid[6];
    int edge[3];
    float weights[3][SKIN_MATRICES];
    int mtx[SKIN_MATRICES];
    int nummtx, used, group, id;
} NuSkinPrim;

typedef union {
    float weight;
    unsigned char bytes[4];
} NuSkinWeight;
void *vpDmaTag_Call(void *ptr, void *ref);
void *vpDmaTag_RetEx(void *ptr, unsigned int vif0, unsigned int vif1);
#define VIF_S_32 0x60000000
#define VIF_S_16 0x61000000
#define VIF_FLUSHA 0x13000000
#define VIF_MSCNT 0x17000000
#define VIF_V4_32 0x6c000000
#define SKIN_MATRIX_BASE 0x18
#define SKIN_BLEND_BASE 0x38
#define SKIN_GIF_BASE 0xd2
#define SKIN_DRAW 0x302
#define SKIN_BLEND 12

#endif

