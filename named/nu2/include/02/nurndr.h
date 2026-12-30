#ifndef NURNDR_H
#define NURNDR_H
#include "nu2.h"

/* Private names and field interpretations here are ours (guesses). */
#define RNDR_FILE "..\\nu2.ps2\\nu3d\\nurndr.c"
#define MTLS_MASK 0xffffff
#define OT_MASK 0x1000000
#define DISPLAY_TARGET (-1)
#define DEFAULT_DEPTH (-2)
#define SWAP_NOW (-3)
#define FRAME_ALPHA_MASK 0xff000000
#define GS_CENTER 2048
#define GS_XOFF ((GS_CENTER - (nurndr_pixel_width >> 1)) << 4)
#define GS_YOFF ((GS_CENTER - (nurndr_pixel_height >> 1)) << 4)
#define MAX_LINES 128
#define MAX_BURST 128
#define MAX_SHADOWS 128
#define MAX_CASTERS 256
#define MAX_RIPPLES 32
#define MAX_FOOTPRINTS 64
#define MAX_MASKS 32
#define MAX_SHADED 32
#define MAX_JOINTS 256
#define OT_BUCKETS 4096
#define OT_DEFAULT_ITEMS 1024
#define RNDR_DEFAULT_BYTES (1024 * 1024)
#define OT_TRIANGLES 2048
#define SURFACE_BIAS 0.01f
#define GS_WHITE 0x80808080
#define VIF_FLUSHA 0x13000000
#define VIF_CYCLE_1 0x01000101
#define VIF_MSCAL(addr) (0x14000000 | (addr))
#define VIF_UNPACK(cmd,n,addr) ((cmd) | ((n) << 16) | (addr))
#define VIF_S32 0x60000000
#define VIF_V4_32 0x6c000000
#define VIF_V4_16 0x6d000000
#define PARTICLE_X_SCALE 16384.0f
#define PARTICLE_Y_SCALE 4096.0f
#define VU_WEIGHTS 99
#define VU_BASE 0x8000

typedef struct {
    NUVEC from, to;
    int colour;
} NuLine3D;
typedef struct {
    int x0, y0, x1, y1, depth, colour;
} NuLine2D;
typedef struct {
    NUVEC pos;
    float start, end, radius;
    unsigned int colour, current;
    short timer, duration;
} NuRipple;
typedef struct {
    NUVEC pos;
    float radius;
    short shade, angleX, angleY, angleZ;
} NuShadowPol;
typedef struct {
    NUMTX mtx;
    NUELLIPSOID *ellipsoids;
    NUCYLINDER *cylinders;
    NUSHADOWMESH *meshes;
    NUVEC light;
    int alpha;
    float fade, farFade;
    unsigned char nellipsoids, ncylinders, nmeshes, id;
} NuShadowStore;
typedef struct {
    NUVEC points[4];
    short alpha;
    signed char timer, uv;
    int colour;
} NuFootprint;
typedef struct {
    NUVEC points[4];
    int colour0, colour1;
} NuShadedPol;
/* Our name for a DMA tag viewed as a pair of 64-bit words. */
typedef union {
    sceDmaTag tag;
    unsigned long words[2];
} NuDmaPair;
typedef struct NuOTTri {
    struct NuOTTri *next;
    void *dma;  /* Address of the triangle DMA tag. */
} NuOTTri;

extern int PS2_REZ_W, PS2_REZ_H, PS2_VCNTR_X, PS2_VCNTR_Y;
extern int nutex_total_xfer_this_frame, nutex_peak_xfer_per_frame;
extern NUCAMERA global_camera;
extern NUMTL *numtl_defaultmtl3d, *numtl_defaultmtl2d, *NuLightAddMat;
extern RNDRSTREAM *rndrstream_fx, *rndrstream_system, *rndrstream_3d, *rndrstream_2d, *rndrstream_ot_sort;
extern VARIPTR rndrstream_free;
void NuRndrStreamInit(int size);
void NuFntInit(void);
void NuMtxSetIdentity(NUMTX *m);
void NuRndrVu1Draw(void);
void NuPs2FlushVRam(int r, int g, int b);
void NuRndrStreamFlush(void);
void NuMtlBuildRenderList(int mask);
void NuTexUnReserve(void);
int NuTexReserve(int size);
int NuTexGetReqSize(int tid, int level);
void NuTexAssignAddr(int tid, int addr);
int NuSplineFindAllSub(NUGSCENE *scene, char *key, NUGSPLINE **out, int count);
int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *m);
int NuCameraClipTestPoints(NUVEC *points, int count, NUMTX *m);
void NuVec4MtxTransformVU0(NUVEC4 *out, NUVEC4 *v, NUMTX *m);
void *NuRndrStreamAlloc(int qwords);
void NuRndrStreamLink(RNDRSTREAM *rs);
void NuRndrStreamSetMisc(RNDRSTREAM *rs);
int NuRndrStreamAddMtl(RNDRSTREAM *rs, NUMTL *mtl);
void NuRndrSetLocalMtx(NUMTX *m, int clip);
int NuRndrStreamSetViewMtxScissorClip(RNDRSTREAM *rs);
int NuRndrStreamSetLocalMtx(RNDRSTREAM *rs);
int NuRndrStreamSetViewMtx(RNDRSTREAM *rs);
void NuRndrStreamFxMPG(int code);
void NuRndrSetXYOffset(int x, int y);
void NuRndrSetScissor(int left, int top, int right, int bottom);
void NuRndrSetFrameMask(unsigned mask, int mode);
VARIPTR vpDmaTag_RetEx(void *ptr, int vif0, int vif1);
VARIPTR vpDmaTag_RefEx(VARIPTR ptr, void *addr, int vif0, int vif1);
void *vpDmaTag_Next(void *ptr, void *addr);
void *vpDmaTag_Call(void *ptr, void *addr);
void *vpDmaTag_Close(void *ptr);
void NuRndrSetRTarget(RNDRSTREAM *rs, int target);
void NuRndrSetZBuffer(RNDRSTREAM *rs, int depth);
void NuRndrBurstObjEnd(void);
void NuRndrBurstObjEndNoClip(void);
void NuRndrShadowDirCol(NUVEC *light, unsigned colour, float fade, float farFade);
void NuRndrOTInit(int size, int count);
void *NuRndrCylCapMakeData(void);
void *NuRndrCylMakeData(void);
int NuRndrBurstObjBeginEx(NUGOBJ *obj, nurndrburst_fn *callback, NUMTX *matrices, int *outcodes);
int NuRndrStreamTri3dClip(NUVTX_TC1 *v, int n, NUMTX *mtx, RNDRSTREAM *rs);
int NuRndrStreamTriStrip3dClip(NUVTX_TC1 *v, int n, NUMTX *mtx, RNDRSTREAM *rs);
int NuRndrQuad2d(NUVTX_TLTC1 *v, NUMTL *mtl);
int NuRndrStreamQuadWRip(RNDRSTREAM *rs, short *indices);
int NuRndrStreamShadedData(RNDRSTREAM *rs);
void NuRndrRectUVStream(RNDRSTREAM *rs, int x, int y, int w, int h,
                        float u0, float v0, float u1, float v1, int colour, int z);

#define VIF_FLUSH 0x11000000
#define VIF_DIRECT 0x50000000
#define GIF_AD 14
#define GS_FRAME_1 76
#define GS_XYOFFSET_1 24
#define DEPTH_FORMAT 48
#define FRONT_TARGET (-3)
#define Z32_TARGET (-4)
#define DMA_MARK_FRAME 9
#define DMA_MARK_Z 11
#define DMA_MARK_GEOM 4
#define VIF_V3_32 0x68000000
#define VU_GRASS 392
#define STREAM_END(rs) (rndrstream_free.voidptr = vpDmaTag_Next((rs)->ptr.voidptr, NULL))
#define GIF_BEGIN(rs) ((rs)->ptr.voidptr = gsBeginGifPacket((rs)->ptr.voidptr, 0, 1, 0, 0, 0, 1, GIF_AD))
#define GIF_END(rs) { \
    (rs)->ptr.voidptr = gsCloseGifPacket((rs)->ptr.voidptr); \
    (rs)->ptr.voidptr = vtCloseDirect((rs)->ptr.voidptr); \
    (rs)->ptr.voidptr = vpDmaTag_Close((rs)->ptr.voidptr); \
}
void *gsBeginGifPacket(void *p, int n, int end, int pre, int prim, int mode, int regs, ...);
void *gsCloseGifPacket(void *p);
void *vtBeginDirect(void *p, int count);
void *vtCloseDirect(void *p);
void *vpDmaTag_CntEx(void *p, int vif0, int vif1);
void *vpDmaTag_Cnt(void *p);
void *vpDmaTag_CallEx(void *p, void *addr, int vif0, int vif1);
void *vpDmaTag_Copy(void *p, sceDmaTag *tag);
void *vpDmaTag_RepointCopy(void *p, sceDmaTag *tag, void *addr);
void NuRndrStreamClearZBState(void);
void NuRndrStreamSetZBState(int addr, int format, int mask);
void *NuRndrStreamAddZBState(void *p, int context);
void NuPs2GetCurrentFrontBuffer(sceGsFrame *frame);
void NuPs2GetCurrentBackBuffer(sceGsFrame *frame);
void NuPs2GetCurrentZBuffer(sceGsZbuf *z);
void *NuPs2CopyCurrentFrontBuffer(void *p);
void *NuPs2CopyCurrentBackBuffer(void *p);
void *NuPs2CopyCurrentZBuffer(void *p);
void *NuTexSetZBuffer(void *p, int tid);
void *NuTexSetRenderTarget(void *p, int tid);
int Ps2TxValToPowerOfTwo(int n);
int NuRndrStreamSetLocalMtxEx(RNDRSTREAM *rs, int mode);
void NuRndrOTInsertTriBatch(NUMTX *m, int clip, NUMTL *mtl, NUVUTRI *tris, int count);
int NuRndrBurstObjBegin(NUGOBJ *obj, nurndrburst_fn *callback);

#define DMA_CNT 0x10
#define DMA_REF 0x30
#define DMA_CALL 0x50
#define DMA_RET 0x60
#define NO_JOINT 255
#define VU_OT_TAG 210
#define VU_OT_DRAW 0x300
#define VU_OT_CLIP 86
#define VU_OT_SETUP 0x30a
#define OT_BATCH_SIZE 14
#define GIF_TRIANGLE_TAG 0x3002400000008000UL
#define GIF_CLIP_TAG 0x3002c00000008000UL
#define GIF_TRIANGLE_REGS 0x512
#define DRAW_GEOM(rs,addr) { \
    (rs)->ptr.voidptr = vpDmaTag_Call((rs)->ptr.voidptr, addr); \
    (rs)->ptr.dmatag[-1].mark = DMA_MARK_GEOM; \
}
void NuMtxInv(NUMTX *out, NUMTX *m);
void NuMtxMulH(NUMTX *out, NUMTX *a, NUMTX *b);
void NuMtxMulVU0(NUMTX *out, NUMTX *a, NUMTX *b);
void NuMtxMulArrayVU0(NUMTX *out, NUMTX *a, NUMTX *b, int n);
float XFormVuTriZ(float *z, NUVUTRI *tri, NUMTX *m, int n);
void *vpDmaTag_Ret(void *p);
void OTTriInit(void);
int OTTriInsert(NUVUTRI *tri, float z);
void NuRndrOTInsertItem(NUOTITEM *item);
DEFORMERWEIGHTSARRAY *NuRndrCreateBlendShapeDeformerWeightsArray(int count);

#define CURVE_COMPLEX 0x1a
#define JOINT_COMPLEX 8
#define CURVE_UNIT_SCALE 0x40
#define SET_UNIT_SCALE(v) { \
    (v)->x = 1.0f; \
    (v)->y = 1.0f; \
    (v)->z = 1.0f; \
}
void NuMtxSetRotateXYZVU0(NUMTX *m, NUANGVEC *angles);
void NuAnimDataCalcTime(NUANIMDATA *data, float frame, NUANIMTIME *time);
void NuAnimData2CalcTime(NUANIMDATA2 *data, float frame, NUANIMTIME *time);
float NuAnimCurveCalcVal2(NUANIMCURVE *curve, NUANIMTIME *time);
float NuAnimCurve2CalcVal(NUANIMCURVE2 *curve, NUANIMTIME *time, int flags);
void NuAnimCurveSetApplyToJoint2(NUANIMCURVESET *, NUANIMTIME *, NUJOINTDATA *, NUVEC *, NUVEC *, NUMTX *, NUJOINTANIM *);
void NuAnimCurveSetApplyToJointBasic(NUANIMCURVESET *, NUANIMTIME *, NUJOINTDATA *, NUVEC *, NUVEC *, NUMTX *, NUJOINTANIM *);
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *, char *, int, NUANIMTIME *, NUJOINTDATA *, NUVEC *, NUVEC *, NUMTX *, NUJOINTANIM *);
void NuAnimCurveSetApplyBlendToJoint2(NUANIMCURVESET *, NUANIMTIME *, NUANIMCURVESET *, NUANIMTIME *, float,
                                     NUJOINTDATA *, NUVEC *, NUVEC *, NUMTX *, NUJOINTANIM *);
void NuAnimCurve2SetApplyBlendToJoint2(NUANIMCURVE2 *, char *, int, NUANIMTIME *, NUANIMCURVE2 *, char *, int, NUANIMTIME *, float,
                                      NUJOINTDATA *, NUVEC *, NUVEC *, NUMTX *, NUJOINTANIM *);

#define VIF_FLUSHE 0x10000000
#define GS_LINE 1
#define GS_LINE_STRIP 2
#define GS_TRI 3
#define GS_TRI_STRIP 4
#define GS_SPRITE 6
#define GS_RGBAQ 1
#define GS_ST 2
#define GS_XYZ2 5
#define GIF_PACKED 0
#define GIF_PRIM_TAG(prim,n) (0x3000400000000000UL | ((unsigned long)(prim) << 47) | (0x8000 | (n)))
#define GIF_SPRITE_TAG 0x6403400000008001UL
#define GIF_SPRITE_REGS 0x525210
#define DISP_X ((PS2_VCNTR_X - (PS2_REZ_W >> 1)) << 4)
#define DISP_Y ((PS2_VCNTR_Y - (PS2_REZ_H >> 1)) << 4)
#define TARGET_X ((PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4)
#define TARGET_Y ((PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4)
#define LINK_MTL(rs,mtl) { \
    NuRndrStreamLink(rs); \
    NuRndrStreamSetMisc(rs); \
    NuRndrStreamAddMtl(rs, mtl); \
}
#define BEGIN_DIRECT(rs,flush) { \
    (rs)->ptr.voidptr = vpDmaTag_CntEx((rs)->ptr.voidptr, flush, VIF_DIRECT); \
    (rs)->ptr.voidptr = vtBeginDirect(--(rs)->ptr.viftag, 0); \
}
#define PUT_RGBA(p,c) { \
    *(p).u32++ = (c) & 255; \
    *(p).u32++ = ((c) >> 8) & 255; \
    *(p).u32++ = ((c) >> 16) & 255; \
    *(p).u32++ = ((c) >> 24) & 255; \
}
#define PUT_STQ(p,s,t,q) { \
    *(p).f32++ = (s); \
    *(p).f32++ = (t); \
    *(p).f32++ = (q); \
    (p).u32++; \
}
#define PUT_XYZ(p,x,y,z) { \
    *(p).u32++ = (x); \
    *(p).u32++ = (y); \
    *(p).u32++ = (z); \
    *(p).u32++ = 0; \
}
float NuVpPixelWidth(float x);
float NuVpPixelHeight(float y);
NUMTX *NuCameraGetVPCSMtx(void);
NUMTX *NuCameraGetVPCMtx(void);
NUMTX *NuCameraGetPCSMtx(void);

#define CLEAR_COLOUR 0x100
#define CLEAR_DEPTH 0x200
#define CLEAR_KEEP_QUEUES 0x400
#define CLEAR_STEP (64 << 4)
#define CLEAR_Z_MAX 8388607.0f
#define GS_ZBUF_1 78
#define GS_TEST_1 71
#define GS_PRMODE 27
#define DMA_MARK_CLEAR 16
#define GIF_CLEAR_MODE 0x2002000000000001UL
#define GIF_CLEAR_REGS 0xeee
#define GIF_GRADIENT_TAG 0x2002400000008004UL
#define GIF_GRADIENT_REGS 0x51
extern sceGsDBuffDc ps2video_display_cfg;
unsigned short *NuRndrStreamGetScissor(void);
int *NuRndrStreamGetOffset(void);
void *NuRndrStreamAddZBStateNoDmaTag(void *p, int context);
extern RNDRSTREAM *rndrstream_ptl;
void PartDebugHeader(PartHeader *header, int id);

/* Our names for the packet views and displacement grid fields. */
typedef union {
    unsigned long value[2];
    unsigned words[4];
    sceGifTag tag;
} NuGif;
typedef struct {
    short du, dv, speedU, speedV;
} NuWave;
#define WAVE_DATA_OFFSET 20
#define WAVE_COLS 21
#define WAVE_ROWS 33
#define VIF_CYCLE_13 0x01000103
#define VIF_CYCLE_23 0x01000203
#define VIF_V4_8 0x6e000000
#define VIF_V2_32 0x64000000
#define VU_COLOURS 0xc005
#define VU_POSITIONS 0x8003
#define VU_UVS 0x8004
#define VU_MAX_VERTS 42
#define VU_QUAD_COUNT_MASK 0xfc
#define VU_KICK_VERTEX 0x7fff
#define VU_FIXED 4096.0f
#define VU_NOKICK 0x8001
#define VU_DRAW_QUADS 0x306
#define GIF_COPY(p,g) { \
    *(p).u32++ = (g).words[0]; \
    *(p).u32++ = (g).words[1]; \
    *(p).u32++ = (g).words[2]; \
    *(p).u32++ = (g).words[3]; \
}
/* The effect packets write the 64-bit tag and the register list separately. */
#define FX_GIF(p,header,tagval,regs) { \
    header.value[0] = (tagval); \
    *(p).u32++ = header.words[0]; \
    *(p).u32++ = header.words[1]; \
    *(p).u32++ = (regs); \
    *(p).u32++ = 0; \
}
#define FX_TAG_COLOUR 0x1003000000008001UL
#define FX_TAG_SPRITE 0x1003400000008001UL
#define FX_TAG_ST 0x4403400000008001UL
#define FX_ST_REGS 0x5252
#define GS_ALPHA_1 66
#define FX_ALPHA_SOURCE 0x0aUL
#define FX_ALPHA_ADD 0x8000000068UL
#define FX_CHANNEL_STRIPS 8
#define FX_CHANNEL_WIDTH 320.0f
#define FX_BLUE 0x300
#define FX_GREEN 0x302
#define FX_BOTH 0x304
#define FX_SPRITES 0x306
#define FX_DOUBLE 0x308
#define FX_DOUBLE_ALT 0x30a
void *NuRndrFxBlueOrGreenData(int code, FxBlueOrGreenData *data);
#define DMA_MARK_TRI 17
#define DMA_MARK_QUAD 18
#define DMA_MARK_STRIP 19

#define GIF_LINE_TAG 0x5400400000008001UL
#define GIF_LINE_REGS 0x51510
#define MAX_FX_VERTS 2048
#define FOOT_LIFE 16
#define TRAIL_BREAK (-10000.0f)
#define WIND_RAND_MID 32768
#define RGB_WHITE 0xffffff
#define TRAIL_EDGE_COLOUR 0xfffff
#define ALPHA_BLEND 68
void NuVec4Lerp(NUVEC4 *, NUVEC4 *, NUVEC4 *, float);
void NuVec4MtxTransformH(NUVEC4 *, NUVEC4 *, NUMTX *);
unsigned int fptoui(float x);
void NuRndrAnglesZX(NUVEC *v, NUVEC *angles);

#define SPHERE_BANDS 8
#define SPHERE_SLICES 32
#define SPHERE_LAT_STEP (NU_HALF_TURN / SPHERE_BANDS)
#define CYL_SIDES 4
#define CYL_POINTS (CYL_SIDES + 1)
#define CYL_VERTICES (2 * CYL_POINTS)
#define FAN_SIDES 8
#define FAN_STEP (NU_TURN / FAN_SIDES)
#define FAN_POINTS (FAN_SIDES + 1)
#define FAN_VERTICES (2 * FAN_POINTS)
#define VU_SHAPE 175
#define VU_SHADOW_START 165
#define VU_SHADOW_POL_CAMERA 190
#define VU_SHADOW_CYL 0x300
#define VU_SHADOW_ELLIPSE 0x302
#define VU_SHADOW_POL 0x304
#define VU_SHADOW_DEBUG 0x30e
#define SHADOW_BATCH 16
#define GS_COLCLAMP 70
#define SHADOW_ALPHA_BIT (128 << 24)
void DeRotateVectorAngles(NUVEC *v, float *pitch, float *yaw);
void RotateCyl(NUVEC *v, float pitch, float yaw);
extern NUMTL *NuLightAddMat2;
void NuVpSetSize(float width, float height);
#define PUT_VEC3(p,v) { \
    *(p).f32++ = (v).x; \
    *(p).f32++ = (v).y; \
    *(p).f32++ = (v).z; \
}
#define PUT_VEC4F(p,x,y,z,w) { \
    *(p).f32++ = (x); \
    *(p).f32++ = (y); \
    *(p).f32++ = (z); \
    *(p).f32++ = (w); \
}
#define PUT_MATRIX(p,m) { \
    PUT_VEC4F(p, (m)->_00, (m)->_01, (m)->_02, (m)->_03); \
    PUT_VEC4F(p, (m)->_10, (m)->_11, (m)->_12, (m)->_13); \
    PUT_VEC4F(p, (m)->_20, (m)->_21, (m)->_22, (m)->_23); \
    PUT_VEC4F(p, (m)->_30, (m)->_31, (m)->_32, (m)->_33); \
}
#define SHADOW_POL_SETUP(p,draw,clip,matrix,light) { \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP); \
    GIF_COPY(p, clip); \
    (draw).tag.NLOOP = 0; \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG); \
    GIF_COPY(p, draw); \
    *(p).u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2); \
    *(p).u16++ = 0; \
    *(p).u16++ = 0; \
    *(p).u16++ = 0; \
    *(p).u16++ = 0; \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_SHADOW_POL_CAMERA); \
    PUT_VEC4F(p, global_camera.mtx._30, global_camera.mtx._31, global_camera.mtx._32, 0); \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 4, VU_BASE | (VU_SHADOW_POL_CAMERA + 1)); \
    PUT_MATRIX(p, matrix); \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | (VU_SHADOW_POL_CAMERA + 5)); \
    PUT_VEC3(p, *(light)); \
    *(p).f32++ = 0; \
}
#define SHADOW_POL_DRAW(p,addr) { \
    *(p).u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | (addr)); \
    PUT_VEC4F(p, 0, 0, 0, 0); \
    if (testdebug) \
        *(p).u32++ = VIF_MSCAL(VU_SHADOW_DEBUG); \
    else \
        *(p).u32++ = VIF_MSCAL(VU_SHADOW_POL); \
}
#define FACE_QWORDS 13
#define FACE_Z_BIAS 500000.0f
void NuCameraTransformView(NUVEC *out, NUVEC *v, int n, NUMTX *m);
void NuCameraGetClippingRatios(float *x, float *y);
NUVIEWPORT *NuVpGetCurrentViewport(void);
void NuVec4ScaleXYZVU0(NUVEC4 *out, NUVEC4 *v, float s);
void NuVecConvertToIntVU0(void *out, NUVEC4 *v);
#define VU_SKIP_VERTEX 0x8000
#define VU_TEXEL_ONE 0x1000
#define RIPPLE_U0 0x940
#define RIPPLE_U1 0xac0
#define RIPPLE_V0 0x200
#define RIPPLE_V1 0x3f0
void NuMtxSetRotationY(NUMTX *m, int angle);
#define SHADOW_SLICE_SHIFT 10
#define SHADOW_SLICE (1 << SHADOW_SLICE_SHIFT)
#define SHADOW_U_STEP 25.6f
#define RGB_HALF_MASK 0x7f7f7f
#define SHADOW_NEUTRAL 0x7f7f7f
#define SHADOW_TINT 0x80404040
#define SHADOW_MASK 0xff80808000000000UL
#define SHADOW_LIGHT_COLOUR 0x202020
#define SHADOW_MASK_RANGE 20.0f
#define SHADOW_DEFAULT_COLOUR 0x10808080
#define SHADOW_DEFAULT_DIST 0x40000
#define SHADOW_WAVE_STEP 3700
#define SHADOW_WAVE_SWING 1111
#define SHADOW_WAVE_SPEED 2111
#define WATER_LEVEL_OFF (-10000.0f)
#define WATER_TINT 0x80c08040
#define WATER_SURFACE 9
#define WATER_SURFACE_MASKED 10
#define SHADOW_SURFACE 2
#define SHADOW_DEPTH 1
extern int txupload_on, NuLgtHSurf[28];
extern NUMTL *NuLgtSurf[28], *NuLgtGreyNZMat, *NuLgtBackBuff;
extern RNDRSTREAM *rndrstream_3d_u;
void NuVec4ScaleVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuLgtFlareDraw(int paused);
void NuLgtLaserDraw(int paused);
void NuLgtLaserSprDraw(int paused);
void NuLgtArcLaserDraw(int paused);
void NuLightFxSetup(void);
void NuLightProcessSpot(int paused);
void NuLightFogDraw(int paused);
#define WATER_LEFT 0x6bf8
#define WATER_RIGHT 0x9408
#define WATER_TOP 0x7800
#define WATER_BOTTOM 0x8800
#define WATER_CLIP_Y 34944.0f
#define WATER_EDGE_STEP 0.1f
#define WATER_CELL_WIDTH 64.0f
#define WATER_CELL_X_SHIFT 10
#define WATER_CELL_Y_SHIFT 8
#define WATER_TEXTURE_W 1024
#define WATER_TEXTURE_H 256.0f
#define WATER_SCREEN_WIDTH 0x2800
#define WATER_DEPTH 0xffffff
#define WATER_TINT_DEPTH 0x1ffffff
#define WATER_COLS 10
#define WATER_ROWS 14
#define WATER_MASK_VERTEX(p,x,y,a) { \
    *(p).u32++ = 0; \
    *(p).u32++ = 0; \
    *(p).u32++ = 0; \
    *(p).u32++ = (a); \
    PUT_XYZ(p, x, (int)(y), WATER_DEPTH); \
}
/* Our name for the normal and integer vertex count in a packed shadow mesh. */
typedef struct {
    NUVEC normal;
    int count;
} NuShadowNormal;

/* Our name for the FRAME pair. Z replaces the address word for depth targets. */
typedef struct {
    sceGsFrame frame;
    sceGsZbuf z;
} NuFramePacket;

#endif
