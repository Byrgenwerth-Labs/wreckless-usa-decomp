#ifndef NU_LIGHT_H
#define NU_LIGHT_H

#include "nu2.h"
#include "constants.h"

/* Our names for the private records and constants. Field meanings are guesses
 * where only the packet writers and the drawing loops use the data. */
enum {
    LIGHT_COUNT = 8, DIR_COUNT = 3, SPOT_COUNT = 8, SPOT_FULL = 0x4000,
    FLARE_COUNT = 16, ARC_COUNT = 16, LASER_COUNT = 64,
    SPRITE_COUNT = 64, HAZE_COUNT = 32, SURFACE_COUNT = 28,
    SUBPIXEL = 16, LIGHT_RAND_MULT = 0x24cd, LIGHT_RAND_MASK = 0xffff
};

/* Our names for the target and texture slots. Roles are guesses from their use. */
enum {
    FX_Z24 = 1, FX_TEMP = 2, FX_Z32 = 3, FX_POLY_HAZE = 4, FX_HAZE = 5, FX_GREY = 6,
    FX_SHADE_TARGET = 7, FX_DEPTH_TARGET = 8, FX_RGB = 9, FX_BLUR = 10, FX_COPY = 11,
    FX_HAZE_COPY = 12, FX_TALL = 13, FX_TALL_GREY = 14, FX_OPAQUE = 15, FX_FOG_N = 16,
    FX_DEPTH_COPY = 17, FX_SQUARE = 18, FX_Z16 = 20, FX_FOG_16 = 21, FX_FOG_G = 22,
    FX_BLEND = 23, FX_BLEND_UV = 24, FX_FLARE = 25
};

typedef struct {
    NULIGHT light;
    int index, used;
} LightSlot;

typedef struct {
    NUVEC pos;
    float size;
    NUCOLOUR32 colour;
    NULIGHT_MODE mode;
    float scale;
    short intensity, decay;
    unsigned char edgeAlpha, visible, active, updated;
    NUVEC *source;
} LightSpot;

typedef struct {
    NUVEC pos;
    float width, endWidth, height, endHeight;
    NUCOLOUR32 colour, centreColour;
} LightFlare;

typedef struct {
    NUVEC pos;
    float length, halfWidth;
    NUCOLOUR32 initialColour, colour;
    short life, duration, angle, row;
} LaserSprite;

typedef struct {
    NUVEC pos;
    float width, height;
} PolyHaze;

typedef struct {
    NUVEC start, end, offset;
    float width, spacing, jitter, bend;
    unsigned char type;
    NUCOLOUR32 colour;
    int seed;
} ArcLaser;

typedef struct {
    NUVEC start, end;
    float width, spacing, jitter, widthRatio, taper;
    unsigned char type, fade;
    unsigned int colour;
    int seed;
} LightLaser;

void NuVec4MtxInvTransformVU0(NUVEC4 *dst, NUVEC4 *v, NUMTX *m);
int NuLgtRand(void);
void NuLightFogDrawN(int paused);
void NuLightFogDrawG(int paused);

extern int PS2_REZ_W, PS2_REZ_H, PS2_VCNTR_X, PS2_VCNTR_Y;
extern int nurndr_pixel_width, nurndr_pixel_height, txupload_on;
extern RNDRSTREAM *rndrstream_3d, *rndrstream_3d_u;
extern void *rndrstream_free;
extern sceGsFrame cur_rt;
unsigned int *vpDmaTag_RetEx(void *ptr, int vif0, int vif1);
unsigned int *vpDmaTag_CntEx(void *ptr, int vif0, int vif1);
void *vpDmaTag_Call(void *ptr, void *dest);
void *vpDmaTag_Next(void *ptr, void *dest);
void *vpDmaTag_Close(void *ptr);
void *vtBeginDirect(void *ptr, int length);
void *vtCloseDirect(void *ptr);
void *gsBeginGifPacket(void *ptr, int count, int eop, int pre, int prim, int format, int nreg, ...);
void *gsCloseGifPacket(void *ptr);
int NuTexGetTextAddr(int tid);
void NuTexFlushTemp(void);
void NuTexAssignTempAddr(int tid);
void NuTexCloneTempAddr(int dst, int src);
void NuTexCloneZbufferAddr(int tid);
void NuRndrStreamLink(RNDRSTREAM *rs);
void NuRndrStreamSetMisc(RNDRSTREAM *rs);
int NuRndrStreamAddMtl(RNDRSTREAM *rs, NUMTL *mtl);
void NuRndrEndSceneEx(int mode);
void NuLightReset(void);
void NuLgtCreateFogMesh(void);

#define VIF_FLUSHE 0x10000000
#define VIF_FLUSH  0x11000000
#define VIF_DIRECT 0x50000000
#define GIF_REGS(n, prim, count) (((unsigned long)(n) << 60) | (1UL << 58) | ((unsigned long)(prim) << 47) | (1UL << 46) | (u_long)((count) | 0x8000))
#define GIF_SPRITE 6
#define GIF_STRIP 4
#define GIF_AD 14
#define GIF_PRIM_RGBAQ 0x10
#define GIF_XYZ2_PAIR 0x55
#define GIF_SPRITE_REGS 0x525210
#define GIF_QUAD_REGS 0x52525210
#define GIF_ST_XYZ2 0x52
#define GS_ZBUF_1 0x4e
#define GS_FRAME_1 0x4c
#define DRAW_PTR rndrstream_3d->ptr
#define LIGHT_RANDOM() (NuLgtSeed = (NuLgtSeed * LIGHT_RAND_MULT + 1) & LIGHT_RAND_MASK)

enum {
    FOG_COLOURS = 10, FOG_STEP = NU_TURN / 32, FOG_RING = NU_TURN / 16,
    FOG_WIRE = 0x80ff00ff, FOG_PALETTE = 256, FX_PRIORITY = 128,
    BACK_BUFFER = -1, DEPTH_BUFFER = -2, FOG_X = 384, FOG_WIDTH = 256,
    GS_CENTRE = 32768, SCREEN_WIDTH = 640
};
#define FX_SURFACE_ALPHA 0.999f
#define FX_BLUR_ALPHA 0.10101f
#define FOG_VERTEX_COLOUR 0x80800000
#define FOG_VERTEX_CAPACITY 1632
#define FOG_STRIP_LENGTH 16
#define FOG_FLOOR (-0.35f)
#define FOG_MESH_DROP 0.1f
extern NUCAMERA global_camera;
void NuTexPalChange(int tid, int *pal);
void NuCameraSetEx(NUCAMERA *cam, int mode);
void NuRndrStreamFxMPGEx(int mpg, RNDRSTREAM *rs);
void NuRndrSetLocalMtx(NUMTX *m, int mode);
void NuRndrStreamSetViewMtx(RNDRSTREAM *rs);
void NuRndrStreamSetLocalMtx(RNDRSTREAM *rs);
void NuRndrLine3dDbg(float x0, float y0, float z0, float x1, float y1, float z1, int colour);
void *NuRndrStream3dClipKickModStaticData(NUVTX_TC1 *vtx, int count, int stripLength,
                                          void *data, int *size, void *info, int *index);

/* Our name for the two angles and increments of a haze grid point. */
typedef struct {
    short x, y, dx, dy;
} HazePoint;

#define HAZE_PHASE_COLS 21
#define HAZE_PHASE_ROWS 33
extern HazePoint Hazetab[HAZE_PHASE_ROWS][HAZE_PHASE_COLS];
extern RNDRSTREAM *rndrstream_fx;
extern int nurndr_half_offset;
void *NuScratchAlloc32(int size);
void NuScratchRelease(void);
NUMTX *NuCameraGetVPCSMtx(void);
NUMTX *NuCameraGetPCSMtx(void);
NUMTX *NuCameraGetScalingMtx(void);
NUMTX *NuCameraGetProjectionMtx(void);
NUMTX *NuCameraGetViewMtx(void);
void NuCameraGetClippingRatios(float *x, float *y);
NUVIEWPORT *NuVpGetCurrentViewport(void);
void NuVec4MtxTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4ScaleXYZVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuVec4ScaleVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuVecConvertToIntVU0(NUIVEC *d, NUVEC4 *src);
void NuRndrRectUV3di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 colour, int z);
void NuRndrSetRTarget(RNDRSTREAM *rs, int tid);
void NuTexPalChangeStreamTemp(int tid, int *palette);
void NuLgtRectUV3di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 colour, int z);
void NuLgtRect3di(int x, int y, int w, int h, int z);
void NuLgtSetSpriteMode(NUCOLOUR32 colour);
void NuLigthSetModeMaskRS(RNDRSTREAM *rs, int tid, int format, int frameMask, int zMask);
#define GS_ALPHA_1 0x42
#define GS_ALPHA_ADD 0x48
#define GS_NEUTRAL 0x80808080
#define GS_WHITE 0x808080
#define GS_ADC 0x8000
#define GS_Z_MAX 0xffffff
#define FX_TEXTURE_WIDTH 1024.0f
#define HAZE_U_MAX (639.5f / FX_TEXTURE_WIDTH)
#define HAZE_COLS 10
#define HAZE_CELL_WIDTH 64
#define HAZE_CELL_HEIGHT 16
#define FOG_PALETTE_BYTES 2048
#define FOG_FIXED_ONE 65536
#define FOG_SHADE_NEAR 0x40808080
#define FOG_G_THRESHOLD 0x3000
#define FOG_Z_LIMIT 0x7fffff
#define FOG_JITTER 0.05f
#define FOG_JITTER_LIMIT 5
#define FOG_STRIPS 10
#define FOG_STRIP_WIDTH ((float)FOG_WIDTH / FOG_STRIPS)
#define FOG_TILE 64
#define BLUR_OFFSET 2
#define BLUR_SPAN (FOG_TILE - BLUR_OFFSET)
#define FOG_TILES (FOG_WIDTH / FOG_TILE)
#define DEPTH_STRIP_WIDTH (FOG_WIDTH * (float)SUBPIXEL / FOG_STRIPS)
#define FOG_DEPTH_BITS 8
#define FOG_ALPHA 0x44
#define BLUR_ALPHA 0x54

#define LASER_NEAR 0.5f
#define LASER_ASPECT (640.0f / 224.0f)
#define LASER_X_SCALE 5714.2856f
#define LASER_Y_SCALE 2000.0f
#define LASER_REGS 0x512
#define LASER_CLIP_X 7680.0f
#define LASER_CLIP_Y 2560.0f
#define ARC_CLIP_X 10240.0f
#define ARC_CLIP_Y 4096.0f
#define STRIP_CLIP_X 8192.0f
#define LASER_TAG ((3UL << 60) | (GIF_STRIP * (1UL << 47)) | (1UL << 46) | 0x8000)
#define VIF_FLUSHA 0x13000000
#define VIF_STCYCL_1_3 0x01000103
#define VIF_STCYCL_2_3 0x01000203
#define VIF_STCYCL_1_1 0x01000101
#define VIF_SPRITE_KICK 0x14000306
#define VIF_TAG_BASE 0x6c010056
#define VIF_TAG_BATCH 0x6c0180d2
#define VIF_SPRITE_COUNT 0x6d018002
#define VIF_COLOURS(n) (0x6e00c005 | ((n) << 16))
#define VIF_VERTICES(n) (0x6c008003 | ((n) << 17))
#define FX_PTR rndrstream_fx->ptr
#define MAX_FX_VERTICES 42
#define VIF_QUAD_COUNT_MASK 0xfc
#define LASER_SPRITE_WIDTH 64
#define LASER_SPRITE_HEIGHT 16
void NuRndrStreamSetViewMtxScissorClip(RNDRSTREAM *rs);
void NuRndrStreamFxMPG(int enable);

#define GS_XYOFFSET_1 0x18
#define GS_CLAMP_1 8
#define FLARE_CAPTURE 1
#define FLARE_COMPOSITE 16
#define FLARE_LAYERS 8
#define FLARE_STEPS 15
#define FLARE_TEX_SCALE 4096.0f
#define FLARE_CLEAR_MARGIN (3.0f * SUBPIXEL)
#define FLARE_ALPHA_CAPTURE 0x88

/* Our name for the GIF tag and its word view in the VIF stream. */
typedef union {
    sceGifTag gif;
    u_long half[2];
    unsigned int words[4];
} LightGifTag;
#define SPOT_EXTENT 1.2f
#define SPOT_SECTORS 64
#define SPOT_ALPHA_MODULATE 9
#define SPOT_ALPHA_DEFAULT 0x41
#define SPOT_MODULATE_Z 33554432.0f
#define SPOT_BORDER_LEFT 26624.0f
#define SPOT_BORDER_RIGHT 38912.0f
#define SPOT_BORDER_TOP 28672.0f
#define SPOT_BORDER_BOTTOM 36864.0f
#define SPOT_X_SCALE 8192.0f
#define SPOT_Y_SCALE 4096.0f
#define FX_TEXTURE_Z 0x1ffffff
#define GS_FAN 5
#define GS_COORD_MAX 65535.0f

#endif
