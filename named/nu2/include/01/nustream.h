#ifndef NUSTREAM_H
#define NUSTREAM_H

#include "nudma.h"

/* Our names for the stream packet layouts, flags and microprogram selectors.
 * The light, specular and FX packets each end with a reference tag for reuse. */
typedef union {
    sceDmaTag tag;
    u_long words[2];
} NuDmaRef;

typedef struct {
    sceDmaTag cnt;
    NUVEC4 direction[3];
    union {
        NUCOLOUR3 rgb;
        NUCOLOUR4 rgba;
    } colour[3];
    NUVEC4 ambient;
    NuDmaRef ref;
} NuRTLightPacket;

typedef struct {
    sceDmaTag cnt;
    NUMTX mtx;
    NUCOLOUR4 intensity;
    NuDmaRef ref;
} NuSpecularPacket;

typedef struct {
    sceDmaTag cnt;
    NUMTX mtx;
    NuDmaRef ref;
} NuFxPacket;

typedef struct {
    sceDmaTag cnt;
    NUMTX view;
    u_int vif[4];
    NUMTX clip;
} NuViewPacket;

typedef struct {
    sceDmaTag cnt;
    NUMTX local;
    u_int unpack;
    u_short mode[4];
    u_int mscal;
    u_int mscnt;
} __attribute__((aligned(16))) NuLocalPacket;

typedef struct {
    sceDmaTag cnt;
    NUVEC4 face;
} NuFaceYPacket;

typedef struct {
    sceDmaTag cnt;
    sceGifTag gif;
    u_long offset, offsetReg;
    u_long scissor, scissorReg;
} NuScissorPacket;

typedef struct {
    sceDmaTag cnt;
    sceGifTag gif;
    sceGsFrame frame;
    u_long frameReg;
} NuFramePacket;

typedef struct {
    sceDmaTag cnt;
    sceGifTag gif;
    u_int zbuf, mask;
    u_long zbufReg;
} NuZPacket;

#define NU_MAX_STREAMS 32
#define NU_STREAM_INVALID_ID (-2)
#define NU_STREAM_ID_MASK 0x7fff
#define NU_STREAM_LIGHT 1
#define NU_STREAM_SPECULAR 2
#define NU_STREAM_VIEW 4
#define NU_STREAM_LOCAL 8
#define NU_STREAM_MATERIAL 0x10
#define NU_STREAM_FX 0x40
#define NU_STREAM_MISC (NU_STREAM_LIGHT | NU_STREAM_SPECULAR | NU_STREAM_FX)

enum {
    NU_MPG_FX, NU_MPG_FX2, NU_MPG_FOG, NU_MPG_TRICU, NU_MPG_TRIC, NU_MPG_FX3
};

extern short rndrstream_view_mtx_id, rndrstream_scissor_id, rndrstream_xyoffset_id;
extern int rndrstream_local_mtx_id, sortstreams_enabled;
extern VARIPTR rndrstream_end, rndrstream_start, rndrstream_free;
extern VARIPTR txtrstream_end, txtrstream_start, frame_base;
extern RNDRSTREAM *rndrstream_3d, *rndrstream_system, *rndrstream_mtl_sort;
extern RNDRSTREAM *rndrstream_faceon, *rndrstream_2d, *rndrstream_3d_u, *rndrstream_3d_l;
extern RNDRSTREAM *rndrstream_ptl, *rndrstream_fx, *rndrstream_ot_sort;
extern u_char *rndrstream_fx_microcode;
extern NuRTLightPacket rndrstream_rt_light_buffer;
extern VARIPTR rndrstream_rt_light_addr, rndrstream_fx_mtx_addr, rndrstream_last_mtx;
extern u_int rndrstream_used, rndrstream_max_used;
extern int testfclip;

void NuRndrStreamLink(RNDRSTREAM *rs);
void NuRndrStreamInit(int size);
void NuRndrVu1Draw(void);
void iNuRndrVu1Draw(void);
RNDRSTREAM *NuRndrStreamAllocStream(u_int drawpri, u_char *mpg, u_int attr);
void NuRndrStreamFlush(void);
void NuRndrStreamSetMisc(RNDRSTREAM *rs);
int NuRndrStreamSetLocalMtxEx(RNDRSTREAM *rs, int clip);
int NuRndrSetLocalMtx(NUMTX *local, int clip);
int NuRndrSetViewMtx(NUMTX *view, NUMTX *vpc, NUMTX *scc);
void NuRndrSetDirectionalLightsPortrait(void);
void NuRndrSetDirectionalLightsLandscape(void);
int NuRndrSetSpecularLight(NUVEC *direction, NUCOLOUR4 *intensity);
void FaceYDirStream(int angle);
u_char *NuStreamGetOutputBuffer(int index);
void NuRndrSetXYOffset(int x, int y);
void NuRndrSetScissor(int x0, int y0, int x1, int y1);
int NuRndrSetZFix(int z);
int NuRndrSetDirectionalLights4(NUVEC *dir0, NUCOLOUR4 *colour0, NUVEC *dir1, NUCOLOUR4 *colour1,
                                NUVEC *dir2, NUCOLOUR4 *colour2);
int NuRndrSetGlobalAlpha(int alpha);
int NuRndrSetFxMtx(NUMTX *mtx);
u_long *NuRndrStreamGetScissor(void);
u_long *NuRndrStreamGetOffset(void);
void NuRndrStreamResetStream(RNDRSTREAM *rs, int resetState);
void NuRndrStreamResetStreams(int resetState);
void NuRndrStreamFxMPGEx(int program, RNDRSTREAM *rs);
void NuRndrStreamFxMPG(int program);
VARIPTR NuRndrStreamAlloc(int qwords);
int NuRndrStreamAddMtl(RNDRSTREAM *rs, NUMTL *mtl);
u_long NuRndrStreamAddTex(RNDRSTREAM *rs, int tid, char context);
int NuRndrStreamSetDirectionalLights(RNDRSTREAM *rs);
int NuRndrStreamSetAmbientLight(RNDRSTREAM *rs);
int NuRndrStreamSetViewMtx(RNDRSTREAM *rs);
int NuRndrStreamSetViewMtxScissorClip(RNDRSTREAM *rs);
int NuRndrStreamSetLocalMtx(RNDRSTREAM *rs);
void NuRndrSetFrameMask(u_int mask, int force);
u_char *NuRndrStreamPrependMPG(RNDRSTREAM *rs, u_char *previous);
void NuRndrStreamClearZBState(void);
void NuRndrStreamSetZBState(u_int addr, u_int psm, u_int mask);
VARIPTR NuRndrStreamAddZBState(VARIPTR ptr, int zupd);
VARIPTR NuRndrStreamAddZBStateNoDmaTag(VARIPTR ptr, int zupd);
void CheckRndrStream(void);

void GS_DmaWrite(void *chain, int mode);
void VU1_DmaWrite(void *chain, int mode);
void iFlushCache(int mode);
void tbslotReset(int slot, int counter);
void tbslotBeginFn(int slot, int counter);

#endif

