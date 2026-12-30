#include "nulight.h"

static LightSlot lights[LIGHT_COUNT];
static NUVEC ldirs[DIR_COUNT];
static NUCOLOUR3 lcols[DIR_COUNT];
static LightSlot *assignment[DIR_COUNT];
static int assignment_age[DIR_COUNT];
static NUCOLOUR3 lamb;
static int update_count;
static u_long128 NuLightBuff[96];

NUCOLOUR32 *NuLgtFogPal = NULL;
int NuLgtSeed = 12345;
int NuLgtShadeFog = 0;
unsigned char NuRndrTopBit[256] = {
    0, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7
};
float Hazeampx = 24.0f, Hazeampy = 24.0f;
unsigned int HazeColour = 0;
float testmult = 217.0f, testbasespeed = 117.0f;
float testfogmult = 32.0f, testfogheight = 1.0f;
int SkyCam = 1;
NUCOLOUR32 FogSkyTab[8] = {
    0, 0, 0x60001030, 0x60002050, 0x60504030, 0x60483020, 0x30201000, 0
};
int fogshade_enable = 1;
float testmove = -0.15f;
int testflare = 255;
NUMTL *NuLightAddMat = NULL, *NuLightAddMat2 = NULL;
int NuLgtHSurf[SURFACE_COUNT] = {0};
NUMTL *NuLgtSurf[SURFACE_COUNT] = {NULL};
NUMTL *NuLightZBufMat = NULL, *NuLgtBackBuff = NULL, *NuLgtGreyNZMat = NULL;
LightFlare NuLgtFlareData[FLARE_COUNT] = {{{0}}};
LightLaser NuLgtLaserData[LASER_COUNT] = {{{0}}};
ArcLaser NuLgtArcLaserData[ARC_COUNT] = {{{0}}};
LaserSprite NuLgtLaserSprData[SPRITE_COUNT] = {{{0}}};
int NuLgtFlareCnt = 0, NuLgtFlareOldCnt = 0;
int NuLgtLaserCnt = 0, NuLgtLaserOldCnt = 0;
int NuLgtArcLaserCnt = 0, NuLgtArcLaserOldCnt = 0, NuLgtArcLaserFrame = 0;
NUMTL *NuLgtArcMtl = NULL;
float NuLgtArcU0 = 0.0f, NuLgtArcV0 = 0.0f, NuLgtArcU1 = 0.0f, NuLgtArcV1 = 0.0f;
int NuLightHazePolyCnt = 0;
NUMTL *NuLightHazePolymtl = NULL;
float NuLightHazePolyus[4] = {0}, NuLightHazePolyvs[4] = {0};
PolyHaze NuLgtPolyHazeData[HAZE_COUNT] = {{{0}}};
LightSpot NuLightSpots[SPOT_COUNT] = {{{0}}};
int NuLightSpotCnt = 0, NuLightOldSpotCnt = 0;
int NuLgtHFogMat[3] = {0}, NuLgtHLightMat[24] = {0};
NUMTL *NuLgtFogMat[3] = {NULL}, *NuLgtLightMat[24] = {NULL};
NUMTL *NuLgtGreyMat = NULL, *NuLightZMat = NULL, *NuLgtBackAlphaBuff = NULL;
VARIPTR NuLgtBuff = {0};
void *NuLgtFxSetCall = NULL, *NuLgtFxFogCop = NULL, *NuLgtFxFogClr = NULL;
float NuRndrFogNear = 0.0f, NuRndrFogFar = 0.0f;
NUCOLOUR32 NuRndrFogCol = 0, NuRndrFogBlur = 0, NuRndrFogClear = 0;
int testmax = 0, NuLgtFogDrawModeN = 0;
float scaleset = 0.0f, scaletest = 0.0f;
int tflip = 0;
NUVEC4 NuLgtTAxis __attribute__((aligned(16))) = {0};
NUMTX *NuLgtFogMtx = NULL;
NUVEC NuLgtFogAxis[4] = {{0}};
NUCOLOUR32 *NuLgtFogColTab = NULL;
int NuLgtUpTime = 0;
float NuLgtTime = 0.0f;
int packidx = 0;
int packinf[256] = {0};
u_long128 FogMeshBuffer[1024] = {0};
void *NuLgtFogMesh = NULL, *NuLgtPackOut = NULL, *NuLgtPackIn = NULL;
int testfogspeed = 0;

/* Append a quad with transposed texture axes. */
void NuLightQuadMake(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                    NUCOLOUR32 colour, int z)
{
    x += (PS2_VCNTR_X - (PS2_REZ_W >> 1)) << 4;
    y += (PS2_VCNTR_Y - (PS2_REZ_H >> 1)) << 4;
    *NuLgtBuff.u64++ = GIF_STRIP;
    *NuLgtBuff.u32++ = colour;
    *NuLgtBuff.f32++ = 1.0f;
    *NuLgtBuff.f32++ = u0;
    *NuLgtBuff.f32++ = v0;
    *NuLgtBuff.u16++ = x;
    *NuLgtBuff.u16++ = y;
    *NuLgtBuff.u32++ = z;
    *NuLgtBuff.f32++ = u0;
    *NuLgtBuff.f32++ = v1;
    *NuLgtBuff.u16++ = x + w;
    *NuLgtBuff.u16++ = y;
    *NuLgtBuff.u32++ = z;
    *NuLgtBuff.f32++ = u1;
    *NuLgtBuff.f32++ = v0;
    *NuLgtBuff.u16++ = x;
    *NuLgtBuff.u16++ = y + h;
    *NuLgtBuff.u32++ = z;
    *NuLgtBuff.f32++ = u1;
    *NuLgtBuff.f32++ = v1;
    *NuLgtBuff.u16++ = x + w;
    *NuLgtBuff.u16++ = y + h;
    *NuLgtBuff.u32++ = z;
}

/* Create a temporary texture and its screen-space material. */
#define FX_SURFACE(m, handle, kind, w, h, z, filt, wrap, blend, opacity) { \
    tex.type = (kind); \
    tex.width = (w); \
    tex.height = (h); \
    (handle) = NuTexCreate(&tex); \
    (m) = NuMtlCreate(1); \
    (m)->diffuse.r = 1.0f; \
    (m)->diffuse.g = 1.0f; \
    (m)->diffuse.b = 1.0f; \
    (m)->attrib.cull = PS2_CULLMODE_CCW; \
    (m)->attrib.zmode = (z); \
    (m)->attrib.filter = (filt); \
    (m)->attrib.lighting = 2; \
    (m)->attrib.colour = 1; \
    (m)->attrib.utc = (wrap); \
    (m)->attrib.vtc = (wrap); \
    (m)->alpha = (opacity); \
    (m)->attrib.alpha = (blend); \
    (m)->attrib.afail = 1; \
    (m)->tid = (handle); \
    (m)->sort_pri = FX_PRIORITY; \
}

#define SCREEN_SURFACE(index, kind, z, filt, blend, opacity) \
    FX_SURFACE(NuLgtSurf[index], NuLgtHSurf[index], kind, PS2_REZ_W, PS2_REZ_H, z, filt, 1, blend, opacity)

/* Map the right-hand fog strip into the screen space texture coordinates. */
#define FOG_STRIP_UV(m) { \
    (m)->vuattr.f32[0] = (PS2_REZ_W * 0.5f * SUBPIXEL - GS_CENTRE) * FOG_WIDTH / \
                         (NuPower2(PS2_REZ_W) * 10240.0f) + (float)FOG_X / NuPower2(PS2_REZ_W); \
    (m)->vuattr.f32[1] = (PS2_REZ_H * 0.5f * SUBPIXEL - GS_CENTRE) / (NuPower2(PS2_REZ_H) * 16.0f); \
    (m)->vuattr.f32[2] = 0.0f; \
    (m)->vuattr.f32[3] = 0.0f; \
    (m)->vuattr.f32[4] = FOG_WIDTH / (NuPower2(PS2_REZ_W) * 10240.0f); \
    (m)->vuattr.f32[5] = 1.0f / (NuPower2(PS2_REZ_H) * 16.0f); \
    (m)->vuattr.f32[6] = 32.0f; \
    (m)->vuattr.f32[7] = 32.0f; \
}

/* Allocate the render targets, depth palettes and materials used by the effects passes. */
void NuLightMatInit(void)
{
    NUTEX tex;
    NUCOLOUR32 palette[FOG_PALETTE];
    int i;

    NuLightReset();
    NuLgtCreateFogMesh();

    SCREEN_SURFACE(FX_Z24, NUTEX_RZT24, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_Z24]);

    tex.type = NUTEX_RTT32;
    tex.width = PS2_REZ_W;
    tex.height = PS2_REZ_H;
    NuLgtHSurf[FX_TEMP] = NuTexCreate(&tex);
    NuLgtSurf[FX_TEMP] = NuMtlCreate(1);
    NuLgtSurf[FX_TEMP]->diffuse.r = 1.0f;
    NuLgtSurf[FX_TEMP]->diffuse.g = 1.0f;
    NuLgtSurf[FX_TEMP]->diffuse.b = 1.0f;
    NuLgtSurf[FX_TEMP]->attrib.cull = PS2_CULLMODE_CCW;
    NuLgtSurf[FX_TEMP]->attrib.zmode = PS2_ZMODE_DISABLED;
    NuLgtSurf[FX_TEMP]->attrib.filter = 1;
    NuLgtSurf[FX_TEMP]->attrib.lighting = 2;
    NuLgtSurf[FX_TEMP]->attrib.colour = 1;
    NuLgtSurf[FX_TEMP]->attrib.utc = 1;
    NuLgtSurf[FX_TEMP]->attrib.vtc = 1;
    NuLgtSurf[FX_TEMP]->alpha = FX_SURFACE_ALPHA;
    NuLgtSurf[FX_TEMP]->attrib.alpha = 3;
    NuLgtSurf[FX_TEMP]->attrib.afail = 1;
    NuLgtSurf[FX_TEMP]->attrib.date = 1;
    NuLgtSurf[FX_TEMP]->attrib.datm = 1;
    NuLgtSurf[FX_TEMP]->sort_pri = FX_PRIORITY;
    NuLgtSurf[FX_TEMP]->tid = NuLgtHSurf[FX_TEMP];
    NuMtlUpdate(NuLgtSurf[FX_TEMP]);

    SCREEN_SURFACE(FX_Z32, NUTEX_RZT32, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_Z32]);
    SCREEN_SURFACE(FX_POLY_HAZE, NUTEX_RTT32, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_POLY_HAZE]);
    FX_SURFACE(NuLgtSurf[FX_SQUARE], NuLgtHSurf[FX_SQUARE], NUTEX_RTT32, 256, 256,
               PS2_ZMODE_CMPUPD, 1, 0, 1, FX_SURFACE_ALPHA);
    NuLgtSurf[FX_SQUARE]->attrib.aref = 0;
    NuMtlUpdate(NuLgtSurf[FX_SQUARE]);
    SCREEN_SURFACE(FX_HAZE, NUTEX_RTT24, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_HAZE]);
    SCREEN_SURFACE(FX_GREY, NUTEX_RT8H, PS2_ZMODE_CMP, 0, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_GREY]);
    for (i = 0; i < FOG_PALETTE; i++)
        palette[i] = i + (i << 8) + (i << 16) + (i << 24);
    NuTexPalChange(NuLgtSurf[FX_GREY]->tid, palette);

    SCREEN_SURFACE(FX_FOG_N, NUTEX_RT8H, PS2_ZMODE_CMP, 0, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_FOG_N]);
    for (i = 0; i < FOG_PALETTE; i++)
        palette[255 - i] = i + (i << 8) + (i << 16) + ((i >> 2) << 24);
    NuTexPalChange(NuLgtSurf[FX_FOG_N]->tid, palette);
    FOG_STRIP_UV(NuLgtSurf[FX_FOG_N]);

    SCREEN_SURFACE(FX_SHADE_TARGET, NUTEX_RTT32, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_SHADE_TARGET]);
    SCREEN_SURFACE(FX_DEPTH_TARGET, NUTEX_RTT32, PS2_ZMODE_DISABLED, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_DEPTH_TARGET]);
    SCREEN_SURFACE(FX_DEPTH_COPY, NUTEX_RTT24, PS2_ZMODE_DISABLED, 0, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_DEPTH_COPY]);
    SCREEN_SURFACE(FX_RGB, NUTEX_RTT32, PS2_ZMODE_CMP, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_RGB]);
    SCREEN_SURFACE(FX_BLUR, NUTEX_RTT32, PS2_ZMODE_CMP, 1, 1, FX_BLUR_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_BLUR]);
    FOG_STRIP_UV(NuLgtSurf[FX_BLUR]);
    SCREEN_SURFACE(FX_COPY, NUTEX_RTT32, PS2_ZMODE_CMP, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_COPY]);
    FX_SURFACE(NuLgtSurf[FX_TALL], NuLgtHSurf[FX_TALL], NUTEX_RTT32, PS2_REZ_W, PS2_REZ_H * 4,
               PS2_ZMODE_CMP, 1, 1, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_TALL]);

    NuLightZMat = NuMtlCreate(1);
    NuLightZMat->attrib.cull = PS2_CULLMODE_CCW;
    NuLightZMat->attrib.zmode = PS2_ZMODE_DISABLED;
    NuLightZMat->attrib.filter = 0;
    NuLightZMat->attrib.lighting = 2;
    NuLightZMat->attrib.colour = 1;
    NuLightZMat->attrib.utc = 1;
    NuLightZMat->attrib.vtc = 1;
    NuLightZMat->attrib.alpha = 0;
    NuLightZMat->attrib.afail = 1;
    NuLightZMat->diffuse.r = 1.0f;
    NuLightZMat->diffuse.g = 1.0f;
    NuLightZMat->diffuse.b = 1.0f;
    NuLightZMat->alpha = FX_SURFACE_ALPHA;
    NuLightZMat->tid = DEPTH_BUFFER;
    NuLightZMat->sort_pri = FX_PRIORITY;
    NuMtlUpdate(NuLightZMat);

    FX_SURFACE(NuLgtSurf[FX_TALL_GREY], NuLgtHSurf[FX_TALL_GREY], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
               PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_TALL_GREY]);
    for (i = 0; i < FOG_PALETTE; i++)
        palette[i] = i + (i << 8) + (i << 16) + (128 << 24);
    NuTexPalChange(NuLgtSurf[FX_TALL_GREY]->tid, palette);
    SCREEN_SURFACE(FX_HAZE_COPY, NUTEX_RTT32, PS2_ZMODE_CMP, 0, 1, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_HAZE_COPY]);
    SCREEN_SURFACE(FX_OPAQUE, NUTEX_RTT32, PS2_ZMODE_CMP, 0, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_OPAQUE]);

    FX_SURFACE(NuLgtFogMat[1], NuLgtHFogMat[1], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
               PS2_ZMODE_DISABLED, 0, 1, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtFogMat[1]);
    FX_SURFACE(NuLgtFogMat[0], NuLgtHFogMat[0], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
               PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtFogMat[0]);
    FX_SURFACE(NuLgtFogMat[2], NuLgtHFogMat[2], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
               PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtFogMat[2]);

    for (i = 0; i < SPOT_COUNT; i++) {
        FX_SURFACE(NuLgtLightMat[i], NuLgtHLightMat[i], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
                   PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
        NuMtlUpdate(NuLgtLightMat[i]);
    }
    for (i = SPOT_COUNT; i < 2 * SPOT_COUNT; i++) {
        FX_SURFACE(NuLgtLightMat[i], NuLgtHLightMat[i], NUTEX_RT8H, PS2_REZ_W, PS2_REZ_H,
                   PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
        NuMtlUpdate(NuLgtLightMat[i]);
    }
    for (i = 2 * SPOT_COUNT; i < 3 * SPOT_COUNT; i++) {
        FX_SURFACE(NuLgtLightMat[i], NuLgtHLightMat[i], NUTEX_RTT8, PS2_REZ_W, PS2_REZ_H * 4,
                   PS2_ZMODE_DISABLED, 0, 1, 2, FX_SURFACE_ALPHA);
        NuMtlUpdate(NuLgtLightMat[i]);
    }

    /* The binary repeats the U and V settings for both grey materials. */
    NuLgtGreyMat = NuMtlCreate(1);
    NuLgtGreyMat->attrib.zmode = PS2_ZMODE_CMP;
    NuLgtGreyMat->attrib.filter = 0;
    NuLgtGreyMat->attrib.lighting = 2;
    NuLgtGreyMat->attrib.utc = 1;
    NuLgtGreyMat->attrib.vtc = 1;
    NuLgtGreyMat->attrib.colour = 1;
    NuLgtGreyMat->attrib.utc = 1;
    NuLgtGreyMat->attrib.vtc = 1;
    NuLgtGreyMat->attrib.alpha = 0;
    NuLgtGreyMat->attrib.afail = 1;
    NuMtlUpdate(NuLgtGreyMat);

    NuLgtGreyNZMat = NuMtlCreate(1);
    NuLgtGreyNZMat->attrib.zmode = PS2_ZMODE_DISABLED;
    NuLgtGreyNZMat->attrib.filter = 0;
    NuLgtGreyNZMat->attrib.lighting = 2;
    NuLgtGreyNZMat->attrib.utc = 1;
    NuLgtGreyNZMat->attrib.vtc = 1;
    NuLgtGreyNZMat->attrib.colour = 1;
    NuLgtGreyNZMat->attrib.utc = 1;
    NuLgtGreyNZMat->attrib.vtc = 1;
    NuLgtGreyNZMat->attrib.alpha = 0;
    NuLgtGreyNZMat->attrib.afail = 1;
    NuMtlUpdate(NuLgtGreyNZMat);

    NuLightZBufMat = NuMtlCreate(1);
    NuLightZBufMat->attrib.cull = PS2_CULLMODE_CCW;
    NuLightZBufMat->attrib.zmode = PS2_ZMODE_DISABLED;
    NuLightZBufMat->attrib.filter = 0;
    NuLightZBufMat->attrib.lighting = 2;
    NuLightZBufMat->attrib.colour = 1;
    NuLightZBufMat->attrib.alpha = 0;
    NuLightZBufMat->attrib.afail = 1;
    NuLightZBufMat->diffuse.r = 1.0f;
    NuLightZBufMat->diffuse.g = 1.0f;
    NuLightZBufMat->diffuse.b = 1.0f;
    NuLightZBufMat->alpha = FX_SURFACE_ALPHA;
    NuLightZBufMat->tid = DEPTH_BUFFER;
    NuLightZBufMat->sort_pri = FX_PRIORITY;
    NuMtlUpdate(NuLightZBufMat);

    NuLightAddMat = NuMtlCreate(1);
    NuLightAddMat->attrib.cull = PS2_CULLMODE_CCW;
    NuLightAddMat->attrib.zmode = PS2_ZMODE_CMP;
    NuLightAddMat->attrib.alpha = 2;
    NuLightAddMat->attrib.utc = 1;
    NuLightAddMat->attrib.vtc = 1;
    NuLightAddMat->attrib.lighting = 2;
    NuLightAddMat->attrib.afail = 1;
    NuLightAddMat->diffuse.r = 1.0f;
    NuLightAddMat->diffuse.g = 1.0f;
    NuLightAddMat->diffuse.b = 1.0f;
    NuLightAddMat->alpha = FX_SURFACE_ALPHA;
    NuLightAddMat->tid = 0;
    NuLightAddMat->sort_pri = 2 * FX_PRIORITY;
    NuMtlUpdate(NuLightAddMat);

    NuLightAddMat2 = NuMtlCreate(1);
    NuLightAddMat2->attrib.cull = PS2_CULLMODE_CCW;
    NuLightAddMat2->attrib.zmode = PS2_ZMODE_CMP;
    NuLightAddMat2->attrib.alpha = 2;
    NuLightAddMat2->attrib.utc = 1;
    NuLightAddMat2->attrib.vtc = 1;
    NuLightAddMat2->attrib.lighting = 2;
    NuLightAddMat2->attrib.afail = 1;
    NuLightAddMat2->attrib.shade = 0;
    NuLightAddMat2->diffuse.r = 1.0f;
    NuLightAddMat2->diffuse.g = 1.0f;
    NuLightAddMat2->diffuse.b = 1.0f;
    NuLightAddMat2->alpha = FX_SURFACE_ALPHA;
    NuLightAddMat2->tid = 0;
    NuLightAddMat2->sort_pri = 2 * FX_PRIORITY;
    NuMtlUpdate(NuLightAddMat2);

    NuLgtBackBuff = NuMtlCreate(1);
    NuLgtBackBuff->attrib.cull = PS2_CULLMODE_CCW;
    NuLgtBackBuff->attrib.zmode = PS2_ZMODE_DISABLED;
    NuLgtBackBuff->attrib.filter = 1;
    NuLgtBackBuff->attrib.lighting = 2;
    NuLgtBackBuff->attrib.colour = 1;
    NuLgtBackBuff->attrib.alpha = 0;
    NuLgtBackBuff->attrib.afail = 1;
    NuLgtBackBuff->diffuse.r = 1.0f;
    NuLgtBackBuff->diffuse.g = 1.0f;
    NuLgtBackBuff->diffuse.b = 1.0f;
    NuLgtBackBuff->alpha = FX_SURFACE_ALPHA;
    NuLgtBackBuff->tid = BACK_BUFFER;
    NuLgtBackBuff->sort_pri = FX_PRIORITY;
    NuMtlUpdate(NuLgtBackBuff);

    NuLgtBackAlphaBuff = NuMtlCreate(1);
    NuLgtBackAlphaBuff->attrib.cull = PS2_CULLMODE_CCW;
    NuLgtBackAlphaBuff->attrib.zmode = PS2_ZMODE_CMP;
    NuLgtBackAlphaBuff->attrib.filter = 1;
    NuLgtBackAlphaBuff->attrib.lighting = 2;
    NuLgtBackAlphaBuff->attrib.colour = 1;
    NuLgtBackAlphaBuff->attrib.alpha = 1;
    NuLgtBackAlphaBuff->attrib.afail = 1;
    NuLgtBackAlphaBuff->diffuse.r = 1.0f;
    NuLgtBackAlphaBuff->diffuse.g = 1.0f;
    NuLgtBackAlphaBuff->diffuse.b = 1.0f;
    NuLgtBackAlphaBuff->alpha = FX_SURFACE_ALPHA;
    NuLgtBackAlphaBuff->tid = BACK_BUFFER;
    NuLgtBackAlphaBuff->sort_pri = FX_PRIORITY;
    NuMtlUpdate(NuLgtBackAlphaBuff);

    FX_SURFACE(NuLgtSurf[FX_Z16], NuLgtHSurf[FX_Z16], NUTEX_RZT16, PS2_REZ_W, PS2_REZ_H * 2,
               PS2_ZMODE_DISABLED, 0, 1, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_Z16]);
    FX_SURFACE(NuLgtSurf[FX_FOG_16], NuLgtHSurf[FX_FOG_16], NUTEX_RTT16, PS2_REZ_W, PS2_REZ_H * 2,
               PS2_ZMODE_DISABLED, 0, 1, 0, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_FOG_16]);
    SCREEN_SURFACE(FX_FOG_G, NUTEX_RT8H, PS2_ZMODE_CMP, 1, 2, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_FOG_G]);
    for (i = 0; i < FOG_PALETTE; i++)
        palette[255 - i] = i + (i << 8) + (i << 16) + ((i >> 2) << 24);
    NuTexPalChange(NuLgtSurf[FX_FOG_G]->tid, palette);
    NuLgtSurf[FX_FOG_G]->vuattr.f32[0] = (PS2_REZ_W * 0.5f * SUBPIXEL - GS_CENTRE) / (NuPower2(PS2_REZ_W) * 16.0f);
    NuLgtSurf[FX_FOG_G]->vuattr.f32[1] = (PS2_REZ_H * 0.5f * SUBPIXEL - GS_CENTRE) / (NuPower2(PS2_REZ_H) * 16.0f);
    NuLgtSurf[FX_FOG_G]->vuattr.f32[2] = 0.0f;
    NuLgtSurf[FX_FOG_G]->vuattr.f32[3] = 0.0f;
    NuLgtSurf[FX_FOG_G]->vuattr.f32[4] = 1.0f / (NuPower2(PS2_REZ_W) * 16.0f);
    NuLgtSurf[FX_FOG_G]->vuattr.f32[5] = 1.0f / (NuPower2(PS2_REZ_H) * 16.0f);
    NuLgtSurf[FX_FOG_G]->vuattr.f32[6] = 32.0f;
    NuLgtSurf[FX_FOG_G]->vuattr.f32[7] = 32.0f;

    SCREEN_SURFACE(FX_BLEND, NUTEX_RTT32, PS2_ZMODE_DISABLED, 0, 1, FX_SURFACE_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_BLEND]);

    tex.type = NUTEX_RTT32;
    tex.width = PS2_REZ_W;
    tex.height = PS2_REZ_H;
    NuLgtHSurf[FX_BLEND_UV] = NuTexCreate(&tex);
    NuLgtSurf[FX_BLEND_UV] = NuMtlCreate(1);
    NuLgtSurf[FX_BLEND_UV]->diffuse.r = 1.0f;
    NuLgtSurf[FX_BLEND_UV]->diffuse.g = 1.0f;
    NuLgtSurf[FX_BLEND_UV]->diffuse.b = 1.0f;
    NuLgtSurf[FX_BLEND_UV]->attrib.cull = PS2_CULLMODE_CCW;
    NuLgtSurf[FX_BLEND_UV]->attrib.zmode = PS2_ZMODE_CMP;
    NuLgtSurf[FX_BLEND_UV]->attrib.filter = 0;
    NuLgtSurf[FX_BLEND_UV]->attrib.lighting = 2;
    NuLgtSurf[FX_BLEND_UV]->attrib.colour = 1;
    NuLgtSurf[FX_BLEND_UV]->attrib.uvmode = 1;
    NuLgtSurf[FX_BLEND_UV]->attrib.utc = 1;
    NuLgtSurf[FX_BLEND_UV]->attrib.vtc = 1;
    NuLgtSurf[FX_BLEND_UV]->alpha = FX_SURFACE_ALPHA;
    NuLgtSurf[FX_BLEND_UV]->attrib.alpha = 1;
    NuLgtSurf[FX_BLEND_UV]->attrib.afail = 1;
    NuLgtSurf[FX_BLEND_UV]->sort_pri = FX_PRIORITY;
    NuLgtSurf[FX_BLEND_UV]->tid = NuLgtHSurf[FX_BLEND_UV];
    NuMtlUpdate(NuLgtSurf[FX_BLEND_UV]);

    SCREEN_SURFACE(FX_FLARE, NUTEX_RTT24, PS2_ZMODE_DISABLED, 1, 1, FX_BLUR_ALPHA);
    NuMtlUpdate(NuLgtSurf[FX_FLARE]);
}

/* Sprite packets shared by initialization and the public packet builders. */
static inline void *OpenSprites(int count)
{
    void *start = NuLgtBuff.voidptr;

    NuLgtBuff.u32 = vpDmaTag_RetEx(NuLgtBuff.voidptr, VIF_FLUSHE, VIF_DIRECT) - 1;
    NuLgtBuff.voidptr = vtBeginDirect(NuLgtBuff.voidptr, 0);
    *NuLgtBuff.u64++ = GIF_REGS(6, GIF_SPRITE, count);
    *NuLgtBuff.u64++ = GIF_SPRITE_REGS;
    return start;
}

/* Emit one screen-aligned sprite. */
static inline void PutSprite(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                             NUCOLOUR32 colour, int z)
{
    x += (PS2_VCNTR_X - (PS2_REZ_W >> 1)) << 4;
    y += (PS2_VCNTR_Y - (PS2_REZ_H >> 1)) << 4;
    *NuLgtBuff.u64++ = GIF_SPRITE;
    *NuLgtBuff.u32++ = colour;
    *NuLgtBuff.f32++ = 1.0f;
    *NuLgtBuff.f32++ = u0;
    *NuLgtBuff.f32++ = v0;
    *NuLgtBuff.u16++ = x;
    *NuLgtBuff.u16++ = y;
    *NuLgtBuff.u32++ = z;
    *NuLgtBuff.f32++ = u1;
    *NuLgtBuff.f32++ = v1;
    *NuLgtBuff.u16++ = x + w;
    *NuLgtBuff.u16++ = y + h;
    *NuLgtBuff.u32++ = z;
}

/* Finish a callable sprite list. */
static inline void CloseSprites(void)
{
    NuLgtBuff.voidptr = vtCloseDirect(NuLgtBuff.voidptr);
    NuLgtBuff.voidptr = vpDmaTag_Close(NuLgtBuff.voidptr);
}

/* Clear assignments and prebuild the depth, fog copy and clear packets. */
void NuLightInit(void)
{
    int i, x, right;

    for (i = 0; i < DIR_COUNT; i++) {
        lcols[i].r = lcols[i].g = lcols[i].b = 0.0f;
        assignment[i] = NULL;
        assignment_age[i] = 0;
    }
    lamb.g = 0.15f;
    lamb.r = 0.15f;
    lamb.b = 0.15f;
    for (i = 0; i < LIGHT_COUNT; i++) {
        lights[i].index = i;
        lights[i].used = 0;
    }
    update_count = 0;
    NuLightSpotCnt = 0;
    NuLightOldSpotCnt = 0;
    NuLightHazePolyCnt = 0;
    NuLgtArcLaserCnt = 0;
    NuLgtArcLaserOldCnt = 0;
    NuLightHazePolymtl = NULL;
    NuLgtBuff.voidptr = NuLightBuff;

    NuLgtFxSetCall = OpenSprites(FOG_STRIPS);
    for (i = 0; i < FOG_STRIPS; i++) {
        x = i * DEPTH_STRIP_WIDTH;
        right = (i + 1) * DEPTH_STRIP_WIDTH;
        PutSprite(x - 8, 0, right - x, (PS2_REZ_H * SUBPIXEL) - 8,
                  (i * 64.0f + 0.5f) / FX_TEXTURE_WIDTH, 0.0f, (i * 64.0f + 63.5f) / FX_TEXTURE_WIDTH,
                  (float)PS2_REZ_H / NuPower2(PS2_REZ_H), GS_NEUTRAL, 0);
    }
    CloseSprites();

    NuLgtFxFogCop = OpenSprites(FOG_TILES);
    for (i = 0; i < FOG_TILES; i++) {
        PutSprite(((FOG_X + i * FOG_TILE) << 4) - 4, -4, FOG_TILE << 4, PS2_REZ_H * SUBPIXEL,
                  i * 64.0f / FX_TEXTURE_WIDTH, 0.0f, (i * 64.0f + 64.0f) / FX_TEXTURE_WIDTH,
                  (float)PS2_REZ_H / NuPower2(PS2_REZ_H), GS_WHITE, FX_TEXTURE_Z);
    }
    CloseSprites();

    NuLgtFxFogClr = OpenSprites(FOG_TILES);
    for (i = 0; i < FOG_TILES; i++)
        PutSprite(((FOG_X + i * FOG_TILE) << 4) - 4, -4, FOG_TILE << 4, PS2_REZ_H * SUBPIXEL,
                  0.0f, 0.0f, 0.0f, 0.0f, 0, -1);
    CloseSprites();
}

/* Choose a directional slot, rotate the forward vector and submit all three lights. */
void NuLightUpdate(NULIGHT *light)
{
    LightSlot *slot = (LightSlot *)light;
    NUVEC forward;
    int i, oldest, age;

    /* Only slot zero has the early exit for a repeated light. */
    for (i = 0; i < DIR_COUNT; i++) {
        if (i == 0) {
            oldest = i;
            age = assignment_age[i];
            if (assignment[i] == slot)
                break;
        }
        if (assignment_age[i] < age) {
            age = assignment_age[i];
            oldest = i;
        }
    }
    if (i >= DIR_COUNT)
        i = oldest;
    forward.x = 0.0f;
    forward.y = 0.0f;
    forward.z = -1.0f;
    NuVecMtxRotate(&ldirs[i], &forward, &light->mtx);
    lcols[i] = light->diffuse;
    assignment_age[i] = ++update_count;
    assignment[i] = slot;
    NuRndrSetDirectionalLights(&ldirs[0], &lcols[0], &ldirs[1], &lcols[1], &ldirs[2], &lcols[2]);
}

/* Update the projected light parameters, resetting last frame's visibility. */
static inline void SetSpot(LightSpot *spot, NUVEC *pos, float size, NUCOLOUR32 colour, NULIGHT_MODE mode)
{
    spot->pos = *pos;
    spot->size = size;
    spot->mode = mode;
    spot->scale = 1.0f;
    /* Both slot paths also write the colour before this shared update. */
    spot->colour = colour;
    spot->visible = spot->edgeAlpha = 0;
}

/* Refresh a spot keyed by its source pointer or claim an unused entry.
 * The unused argument before decay is a flags word (guess). */
void NuLightAddSpot(NUVEC *pos, float size, NUCOLOUR32 colour, NULIGHT_MODE mode, int flags, int decay)
{
    unsigned int i;
    LightSpot *spot;

    for (i = 0; i < SPOT_COUNT; i++) {
        spot = &NuLightSpots[i];
        if (spot->source == pos && spot->active) {
            spot->colour = colour;
            spot->updated = 1;
            spot->intensity = SPOT_FULL;
            SetSpot(spot, pos, size, colour, mode);
            return;
        }
    }

    for (i = 0; i < SPOT_COUNT; i++) {
        spot = &NuLightSpots[i];
        if (!spot->active) {
            spot->colour = colour;
            spot->source = pos;
            spot->active = 1;
            spot->updated = 1;
            spot->decay = decay;
            spot->intensity = SPOT_FULL;
            SetSpot(spot, pos, size, colour, mode);
            return;
        }
    }
}

/* Build the depth pass and share its temporary storage with the effect surfaces. */
void NuLightFxSetup(void)
{
    static int ang, ang2;
    int upload;

    NuTexFlushTemp();
    NuTexAssignTempAddr(NuLgtHSurf[FX_Z24]);
    NuTexAssignTempAddr(NuLgtHSurf[FX_TEMP]);
    upload = txupload_on;
    txupload_on = 0;
    if (NuRndrBeginSceneEx(NuLgtHSurf[FX_Z24], DEPTH_BUFFER, 0)) {
        rndrstream_3d = rndrstream_3d_u;
        rndrstream_3d->mtl = NULL;
        rndrstream_3d->tid = 0;
        NuRndrStreamLink(rndrstream_3d);
        NuRndrStreamSetMisc(rndrstream_3d);
        NuRndrStreamAddMtl(rndrstream_3d, NuLightZMat);
        DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFxSetCall);
        rndrstream_free = vpDmaTag_Next(DRAW_PTR.voidptr, NULL);
        NuRndrEndSceneEx(0);
    }
    NuTexCloneTempAddr(NuLgtSurf[FX_Z32]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_GREY]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_DEPTH_TARGET]->tid, NuLgtSurf[FX_Z24]->tid);
    if (NuLgtShadeFog)
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_N]->tid, NuLgtSurf[FX_TEMP]->tid);
    else
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_N]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_TALL]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_DEPTH_COPY]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_SHADE_TARGET]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_COPY]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_TALL_GREY]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_HAZE]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_RGB]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_BLUR]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_HAZE_COPY]->tid, NuLgtSurf[FX_TEMP]->tid);
    NuTexCloneTempAddr(NuLgtSurf[FX_SQUARE]->tid, NuLgtSurf[FX_Z24]->tid);
    NuTexCloneZbufferAddr(NuLgtSurf[FX_Z16]->tid);
    if (NuLgtShadeFog) {
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_16]->tid, NuLgtSurf[FX_TEMP]->tid);
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_G]->tid, NuLgtSurf[FX_TEMP]->tid);
    } else {
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_16]->tid, NuLgtSurf[FX_Z24]->tid);
        NuTexCloneTempAddr(NuLgtSurf[FX_FOG_G]->tid, NuLgtSurf[FX_Z24]->tid);
    }
    txupload_on = upload;
    ang += 111;
    ang2 += 371;
}

/* Link the unbuffered stream for an effects pass. */
#define START_EFFECTS() { \
    rndrstream_3d = rndrstream_3d_u; \
    rndrstream_3d->mtl = NULL; \
    rndrstream_3d->tid = 0; \
    NuRndrStreamLink(rndrstream_3d); \
    NuRndrStreamSetMisc(rndrstream_3d); \
}

/* Terminate the current effects stream. */
#define END_EFFECTS() { \
    rndrstream_free = vpDmaTag_Next(DRAW_PTR.voidptr, NULL); \
    NuRndrEndSceneEx(0); \
}

#define DIRECT_BEGIN(ptr, flush) { \
    (ptr).u32 = vpDmaTag_CntEx((ptr).voidptr, flush, VIF_DIRECT) - 1; \
    (ptr).voidptr = vtBeginDirect((ptr).voidptr, 0); \
}
#define DIRECT_END(ptr) { \
    (ptr).voidptr = vtCloseDirect((ptr).voidptr); \
    (ptr).voidptr = vpDmaTag_Close((ptr).voidptr); \
}
#define AD_BEGIN(ptr, flush) { \
    DIRECT_BEGIN(ptr, flush); \
    (ptr).voidptr = gsBeginGifPacket((ptr).voidptr, 0, 1, 0, 0, 0, 1, GIF_AD); \
}
#define AD_WRITE(ptr, reg, value) { \
    *(ptr).u64++ = (value); \
    *(ptr).u64++ = (reg); \
}
#define GIF_END(ptr) { \
    (ptr).voidptr = gsCloseGifPacket((ptr).voidptr); \
    DIRECT_END(ptr); \
}

/* Start a strip packet with one colour followed by four ST/XYZ pairs. */
static inline void BeginHaze(void)
{
    DIRECT_BEGIN(DRAW_PTR, VIF_FLUSHE);
    DRAW_PTR.voidptr = gsBeginGifPacket(DRAW_PTR.voidptr, 0, 1, 1, GIF_STRIP, 0, 9,
                                        1, 2, 5, 2, 5, 2, 5, 2, 5);
}

/* Emit the four packed colour components. */
static inline void HazeWhite(void)
{
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
}

#define HAZE_VERTEX(x, y, u, v, adc) { \
    *DRAW_PTR.f32++ = (u); \
    *DRAW_PTR.f32++ = (v) / NuPower2(PS2_REZ_H); \
    *DRAW_PTR.f32++ = 1.0f; \
    DRAW_PTR.u32++; \
    *DRAW_PTR.u32++ = (x); \
    *DRAW_PTR.u32++ = (y); \
    *DRAW_PTR.u32++ = GS_Z_MAX; \
    *DRAW_PTR.u32++ = (adc); \
}

/* Emit the four packed colour components with zero alpha for polygon haze. */
static inline void HazeClear(void)
{
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 0;
}

/* Set the blend equation on the current 3D stream. */
static inline void LightAlpha(int alpha)
{
    AD_BEGIN(DRAW_PTR, VIF_FLUSH);
    AD_WRITE(DRAW_PTR, GS_ALPHA_1, alpha);
    GIF_END(DRAW_PTR);
}

/* Distort the back buffer when the haze colour has nonzero alpha. */
void NuLightHaze(int depth, int paused)
{
    int i, j;
    int x0, x1, x2, x3, y0, y1, y2, y3;
    int nextPhaseColumn, nextRow;
    int upload;
    unsigned int colour = HazeColour;
    int left, right, top;

    if (!(colour >> 24))
        return;
    upload = txupload_on;
    txupload_on = 0;
    if (NuRndrBeginSceneEx(NuLgtHSurf[FX_HAZE], DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtBackBuff);
        BeginHaze();
        for (i = 0; i < HAZE_COLS; i++) {
            nextPhaseColumn = i + 1;
            for (j = 0; j < (NuPower2(PS2_REZ_H) >> 4); j++) {
                int columnX = i * (HAZE_CELL_WIDTH * SUBPIXEL);
                int rightColumn = i + 1;
                int dx0, dx1, dx2, xOffset, dx3;
                int dy0, dy1, dy2, yOffset, dy3;

                /* Sample the four phase pairs and centre the texels on half pixels. */
                nextRow = j + 1;
                dx0 = (int)(SIN16(Hazetab[j][i].x) * Hazeampx) - SUBPIXEL / 2;
                dx1 = (int)(SIN16(Hazetab[j][nextPhaseColumn].x) * Hazeampx) - SUBPIXEL / 2;
                dx2 = (int)(SIN16(Hazetab[nextRow][i].x) * Hazeampx) - SUBPIXEL / 2;
                xOffset = (int)(SIN16(Hazetab[nextRow][nextPhaseColumn].x) * Hazeampx);
                dx3 = xOffset - SUBPIXEL / 2;
                dy0 = (int)(COS16(Hazetab[j][i].y) * Hazeampy) - SUBPIXEL / 2;
                dy1 = (int)(COS16(Hazetab[j][nextPhaseColumn].y) * Hazeampy) - SUBPIXEL / 2;
                dy2 = (int)(COS16(Hazetab[nextRow][i].y) * Hazeampy) - SUBPIXEL / 2;
                yOffset = (int)(COS16(Hazetab[nextRow][nextPhaseColumn].y) * Hazeampy);
                dy3 = yOffset - SUBPIXEL / 2;
                left = (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) * SUBPIXEL;
                top = (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) * SUBPIXEL;
                x0 = columnX + left + dx0;
                x1 = rightColumn * (HAZE_CELL_WIDTH * SUBPIXEL) + left + dx1;
                x2 = columnX + left + dx2;
                x3 = rightColumn * (HAZE_CELL_WIDTH * SUBPIXEL) + left + dx3;
                y0 = j * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy0;
                y1 = j * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy1;
                y2 = nextRow * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy2;
                y3 = nextRow * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy3;
                HazeWhite();
                HAZE_VERTEX(x0, y0, i * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(j * HAZE_CELL_HEIGHT), GS_ADC);
                HAZE_VERTEX(x1, y1, rightColumn * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(j * HAZE_CELL_HEIGHT), GS_ADC);
                HAZE_VERTEX(x2, y2, i * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(nextRow * HAZE_CELL_HEIGHT), 0);
                HAZE_VERTEX(x3, y3, rightColumn * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(nextRow * HAZE_CELL_HEIGHT), 0);
            }
        }
        x0 = (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4;
        y0 = (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4;
        right = x0 + (SCREEN_WIDTH << 4);
        HazeWhite();
        HAZE_VERTEX(x0, y0, 0.0f, 0.0f, GS_ADC);
        HAZE_VERTEX(x0 + 64, y0, 3.5f / FX_TEXTURE_WIDTH, 0.0f, GS_ADC);
        HAZE_VERTEX(x0, (PS2_REZ_H << 4) + y0, 0.0f, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(x0 + 64, (PS2_REZ_H << 4) + y0, 3.5f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HazeWhite();
        HAZE_VERTEX(right - 64, y0, 636.0f / FX_TEXTURE_WIDTH, 0.0f, GS_ADC);
        HAZE_VERTEX(right, y0, HAZE_U_MAX, 0.0f, GS_ADC);
        HAZE_VERTEX(right - 64, (PS2_REZ_H << 4) + y0, 636.0f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(right, (PS2_REZ_H << 4) + y0, 639.0f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HazeWhite();
        HAZE_VERTEX(x0, y0, 0.0f, 0.5f, GS_ADC);
        HAZE_VERTEX(right, y0, HAZE_U_MAX, 0.5f, GS_ADC);
        HAZE_VERTEX(x0, y0 + 48, 0.0f, 2.5f, 0);
        HAZE_VERTEX(right, y0 + 48, HAZE_U_MAX, 2.5f, 0);
        HazeWhite();
        HAZE_VERTEX(x0, ((PS2_REZ_H - 3) << 4) + y0, 0.0f, (float)(PS2_REZ_H - 3), GS_ADC);
        HAZE_VERTEX(right, ((PS2_REZ_H - 3) << 4) + y0, HAZE_U_MAX, (float)(PS2_REZ_H - 3), GS_ADC);
        HAZE_VERTEX(x0, (PS2_REZ_H << 4) + y0, 0.0f, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(right, (PS2_REZ_H << 4) + y0, HAZE_U_MAX, PS2_REZ_H - 0.5f, 0);
        GIF_END(DRAW_PTR);
        END_EFFECTS();
    }
    if (!paused) {
        for (i = 0; i < HAZE_PHASE_COLS; i++) {
            for (j = 0; j < (NuPower2(PS2_REZ_H) >> 4) + 1; j++) {
                Hazetab[j][i].x += Hazetab[j][i].dx;
                Hazetab[j][i].y += Hazetab[j][i].dy;
            }
        }
    }
    if (NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_HAZE_COPY]);
        LightAlpha(FOG_ALPHA);
        NuRndrRectUV3di(-8, -8, SCREEN_WIDTH << 4, PS2_REZ_H << 4, 0.0f, 0.0f,
                        HAZE_U_MAX, (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), colour, depth);
        END_EFFECTS();
    }
    txupload_on = upload;
}

/* Project queued haze quads into the distortion pass and composite the result. */
void NuLightPolyHaze(int paused)
{
    int i, j;
    int x0, x1, x2, x3, y0, y1, y2, y3;
    int nextPhaseColumn, nextRow;
    int upload;
    NUVEC4 *v;
    NUMTX *view;
    NUVIEWPORT *vp;
    float clipX, clipY, scale;
    int left, right, top;

    if (!NuLightHazePolyCnt)
        return;
    v = NuScratchAlloc32(8 * sizeof(NUVEC4));
    upload = txupload_on;
    txupload_on = 0;
    if (NuRndrBeginSceneEx(NuLgtHSurf[FX_POLY_HAZE], DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtBackBuff);
        BeginHaze();
        for (i = 0; i < HAZE_COLS; i++) {
            nextPhaseColumn = i + 1;
            for (j = 0; j < (NuPower2(PS2_REZ_H) >> 4); j++) {
                int columnX = i * (HAZE_CELL_WIDTH * SUBPIXEL);
                int rightColumn = i + 1;
                int dx0, dx1, dx2, xOffset, dx3;
                int dy0, dy1, dy2, yOffset, dy3;

                /* Sample the four phase pairs and centre the texels on half pixels. */
                nextRow = j + 1;
                dx0 = (int)(SIN16(Hazetab[j][i].x) * Hazeampx) - SUBPIXEL / 2;
                dx1 = (int)(SIN16(Hazetab[j][nextPhaseColumn].x) * Hazeampx) - SUBPIXEL / 2;
                dx2 = (int)(SIN16(Hazetab[nextRow][i].x) * Hazeampx) - SUBPIXEL / 2;
                xOffset = (int)(SIN16(Hazetab[nextRow][nextPhaseColumn].x) * Hazeampx);
                dx3 = xOffset - SUBPIXEL / 2;
                dy0 = (int)(COS16(Hazetab[j][i].y) * Hazeampy) - SUBPIXEL / 2;
                dy1 = (int)(COS16(Hazetab[j][nextPhaseColumn].y) * Hazeampy) - SUBPIXEL / 2;
                dy2 = (int)(COS16(Hazetab[nextRow][i].y) * Hazeampy) - SUBPIXEL / 2;
                yOffset = (int)(COS16(Hazetab[nextRow][nextPhaseColumn].y) * Hazeampy);
                dy3 = yOffset - SUBPIXEL / 2;
                left = (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) * SUBPIXEL;
                top = (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) * SUBPIXEL;
                x0 = columnX + left + dx0;
                x1 = rightColumn * (HAZE_CELL_WIDTH * SUBPIXEL) + left + dx1;
                x2 = columnX + left + dx2;
                x3 = rightColumn * (HAZE_CELL_WIDTH * SUBPIXEL) + left + dx3;
                y0 = j * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy0;
                y1 = j * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy1;
                y2 = nextRow * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy2;
                y3 = nextRow * (HAZE_CELL_HEIGHT * SUBPIXEL) + top + dy3;
                HazeClear();
                HAZE_VERTEX(x0, y0, i * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(j * HAZE_CELL_HEIGHT), GS_ADC);
                HAZE_VERTEX(x1, y1, rightColumn * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(j * HAZE_CELL_HEIGHT), GS_ADC);
                HAZE_VERTEX(x2, y2, i * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(nextRow * HAZE_CELL_HEIGHT), 0);
                HAZE_VERTEX(x3, y3, rightColumn * (float)HAZE_CELL_WIDTH / FX_TEXTURE_WIDTH, (float)(nextRow * HAZE_CELL_HEIGHT), 0);
            }
        }
        x0 = (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4;
        y0 = (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4;
        right = x0 + (SCREEN_WIDTH << 4);
        HazeClear();
        HAZE_VERTEX(x0, y0, 0.0f, 0.0f, GS_ADC);
        HAZE_VERTEX(x0 + 64, y0, 3.5f / FX_TEXTURE_WIDTH, 0.0f, GS_ADC);
        HAZE_VERTEX(x0, (PS2_REZ_H << 4) + y0, 0.0f, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(x0 + 64, (PS2_REZ_H << 4) + y0, 3.5f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HazeClear();
        HAZE_VERTEX(right - 64, y0, 636.0f / FX_TEXTURE_WIDTH, 0.0f, GS_ADC);
        HAZE_VERTEX(right, y0, HAZE_U_MAX, 0.0f, GS_ADC);
        HAZE_VERTEX(right - 64, (PS2_REZ_H << 4) + y0, 636.0f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(right, (PS2_REZ_H << 4) + y0, 639.0f / FX_TEXTURE_WIDTH, PS2_REZ_H - 0.5f, 0);
        HazeClear();
        HAZE_VERTEX(x0, y0, 0.0f, 0.0f, GS_ADC);
        HAZE_VERTEX(right, y0, HAZE_U_MAX, 0.0f, GS_ADC);
        HAZE_VERTEX(x0, y0 + 48, 0.0f, 2.5f, 0);
        HAZE_VERTEX(right, y0 + 48, HAZE_U_MAX, 2.5f, 0);
        HazeClear();
        HAZE_VERTEX(x0, ((PS2_REZ_H - 3) << 4) + y0, 0.0f, (float)(PS2_REZ_H - 3), GS_ADC);
        HAZE_VERTEX(right, ((PS2_REZ_H - 3) << 4) + y0, HAZE_U_MAX, (float)(PS2_REZ_H - 3), GS_ADC);
        HAZE_VERTEX(x0, (PS2_REZ_H << 4) + y0, 0.0f, PS2_REZ_H - 0.5f, 0);
        HAZE_VERTEX(right, (PS2_REZ_H << 4) + y0, HAZE_U_MAX, PS2_REZ_H - 0.5f, 0);
        GIF_END(DRAW_PTR);
        txupload_on = 1;
        NuRndrStreamAddMtl(rndrstream_3d, NuLightHazePolymtl);
        txupload_on = 0;
        AD_BEGIN(DRAW_PTR, VIF_FLUSHE);
        AD_WRITE(DRAW_PTR, GS_ALPHA_1, GS_ALPHA_ADD);
        GIF_END(DRAW_PTR);
        BeginHaze();
        view = NuCameraGetVPCSMtx();
        NuCameraGetClippingRatios(&clipX, &clipY);
        vp = NuVpGetCurrentViewport();
        /* The original doubles both ratios, then uses X for the width. */
        clipX *= 2.0f;
        clipY *= 2.0f;
        for (i = 0; i < NuLightHazePolyCnt; i++) {
            v[4].x = NuLgtPolyHazeData[i].pos.x;
            v[4].y = NuLgtPolyHazeData[i].pos.y + NuLgtPolyHazeData[i].height;
            v[4].z = NuLgtPolyHazeData[i].pos.z;
            v[4].w = 1.0f;
            NuVec4MtxTransformVU0(&v[4], &v[4], view);
            v[5].x = NuLgtPolyHazeData[i].pos.x;
            v[5].y = NuLgtPolyHazeData[i].pos.y;
            v[5].z = NuLgtPolyHazeData[i].pos.z;
            v[5].w = 1.0f;
            NuVec4MtxTransformVU0(&v[5], &v[5], view);
            if (v[4].w > 0.2f && v[5].w > 0.2f) {
                NuVec4ScaleXYZVU0(&v[4], &v[4], 1.0f / v[4].w);
                NuVec4ScaleXYZVU0(&v[5], &v[5], 1.0f / v[5].w);
                scale = (float)vp->width / (v[4].w * clipX);
                v[0].x = v[4].x - NuLgtPolyHazeData[i].width * scale;
                v[0].y = v[4].y;
                v[0].z = v[4].z;
                v[1].x = v[4].x + NuLgtPolyHazeData[i].width * scale;
                v[1].y = v[4].y;
                v[1].z = v[4].z;
                v[2].x = v[5].x - NuLgtPolyHazeData[i].width * scale;
                v[2].y = v[5].y;
                v[2].z = v[5].z;
                v[3].x = v[5].x + NuLgtPolyHazeData[i].width * scale;
                v[3].y = v[5].y;
                v[3].z = v[5].z;
                if (v[0].x > 0.0f && v[1].x < GS_COORD_MAX && v[0].y > 0.0f && v[2].y < GS_COORD_MAX) {
                    int k;

                    *DRAW_PTR.u32++ = 0;
                    *DRAW_PTR.u32++ = 0;
                    *DRAW_PTR.u32++ = 0;
                    *DRAW_PTR.u32++ = 160;
                    for (k = 0; k < 4; k++) {
                        *DRAW_PTR.f32++ = NuLightHazePolyus[k];
                        *DRAW_PTR.f32++ = NuLightHazePolyvs[k];
                        *DRAW_PTR.f32++ = 1.0f;
                        *DRAW_PTR.u32++ = 0;
                        NuVecConvertToIntVU0(DRAW_PTR.ivec3, &v[k]);
                        DRAW_PTR.ivec3++;
                        if (k < 2)
                            *DRAW_PTR.u32++ = GS_ADC;
                        else
                            *DRAW_PTR.u32++ = 0;
                    }
                }
            }
        }
        GIF_END(DRAW_PTR);
        END_EFFECTS();
    }
    if (!paused) {
        for (i = 0; i < HAZE_PHASE_COLS; i++) {
            for (j = 0; j < (NuPower2(PS2_REZ_H) >> 4) + 1; j++) {
                Hazetab[j][i].x += Hazetab[j][i].dx;
                Hazetab[j][i].y += Hazetab[j][i].dy;
            }
        }
    }
    if (NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_HAZE_COPY]);
        LightAlpha(FOG_ALPHA);
        NuRndrRectUV3di(-8, -8, SCREEN_WIDTH << 4, PS2_REZ_H << 4, 0.0f, 0.0f,
                        HAZE_U_MAX, (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), GS_NEUTRAL, FX_TEXTURE_Z);
        END_EFFECTS();
    }
    if (!paused)
        NuLightHazePolyCnt = 0;
    txupload_on = upload;
    NuScratchRelease();
}

/* Set the depth buffer and frame write masks on the active 3D stream. */
void NuLigthSetModeMask(int tid, int format, int frameMask, int zMask)
{
    int addr;

    DRAW_PTR.u32 = vpDmaTag_CntEx(DRAW_PTR.voidptr, VIF_FLUSH, VIF_DIRECT) - 1;
    DRAW_PTR.voidptr = vtBeginDirect(DRAW_PTR.voidptr, 0);
    DRAW_PTR.voidptr = gsBeginGifPacket(DRAW_PTR.voidptr, 0, 1, 0, 0, 0, 1, GIF_AD);
    addr = NuTexGetTextAddr(tid);
    if (addr) {
        *DRAW_PTR.u64++ = (addr >> 5) | ((u_long)format << 24) | ((u_long)zMask << 32);
        *DRAW_PTR.u64++ = GS_ZBUF_1;
    }
    *DRAW_PTR.u64++ = (int)cur_rt.FBP | ((int)cur_rt.FBW << 16) |
                      ((int)cur_rt.PSM << 24) | ((u_long)frameMask << 32);
    *DRAW_PTR.u64++ = GS_FRAME_1;
    DRAW_PTR.voidptr = gsCloseGifPacket(DRAW_PTR.voidptr);
    DRAW_PTR.voidptr = vtCloseDirect(DRAW_PTR.voidptr);
    DRAW_PTR.voidptr = vpDmaTag_Close(DRAW_PTR.voidptr);
}

/* Blend two packed colours by signed channel deltas. */
static inline NUCOLOUR32 BlendColour(NUCOLOUR32 from, NUCOLOUR32 to, float t)
{
    int r, g, b, a;

    if (t <= 0.0f)
        return from;
    if (t >= 1.0f)
        return to;
    r = (int)(((to & 255) - (from & 255)) * t);
    g = (int)((((to >> 8) & 255) - ((from >> 8) & 255)) * t);
    b = (int)((((to >> 16) & 255) - ((from >> 16) & 255)) * t);
    a = (int)((((to >> 24) & 255) - ((from >> 24) & 255)) * t);
    return from + r + (g << 8) + (b << 16) + (a << 24);
}

/* Interpolate the two cyclic colour ramps along the transformed fog axis. */
NUCOLOUR32 NuLgtCalcFogCol(NUVEC *v)
{
    NUVEC blend;
    NUCOLOUR32 low, high;
    int index;

    blend.x = NuLgtFogAxis[3].x * v->x + NuLgtFogAxis[3].z * v->z;
    blend.z = blend.x * 5.0f + 5.0f;
    if (blend.z < 0.0f)
        blend.z = 0.0f;
    if (blend.z > FOG_COLOURS)
        blend.z = FOG_COLOURS;
    index = (int)blend.z;
    blend.z -= index;
    low = BlendColour(NuLgtFogColTab[FOG_COLOURS + index % FOG_COLOURS],
                      NuLgtFogColTab[FOG_COLOURS + (index + 1) % FOG_COLOURS], blend.z);
    high = BlendColour(NuLgtFogColTab[index % FOG_COLOURS],
                       NuLgtFogColTab[(index + 1) % FOG_COLOURS], blend.z);
    /* The caller tests both endpoints before the clamped blend. */
    if (blend.x <= 0.0f)
        return low;
    if (blend.x >= 1.0f)
        return high;
    return BlendColour(low, high, blend.x);
}

/* Rotate one meridian sample and use vertical normals at the polar caps. */
#define FOG_MESH_VERTEX(vertex, azimuth, angle) { \
    radius = SIN16(angle); \
    height = COS16(angle); \
    if (height < FOG_FLOOR) \
        height = FOG_FLOOR; \
    (vertex).pnt.x = COS16(azimuth) * radius - SIN16(azimuth) * radius; \
    (vertex).pnt.y = height - FOG_MESH_DROP; \
    (vertex).pnt.z = SIN16(azimuth) * radius + COS16(azimuth) * radius; \
    if ((angle) <= FOG_RING) { \
        (vertex).nrm.x = 0.0f; \
        (vertex).nrm.y = 1.0f; \
        (vertex).nrm.z = 0.0f; \
    } else if ((angle) >= NU_HALF_TURN - FOG_RING) { \
        (vertex).nrm.x = 0.0f; \
        (vertex).nrm.y = -1.0f; \
        (vertex).nrm.z = 0.0f; \
    } else { \
        inv = 1.0f / NuFsqrt((vertex).pnt.x * (vertex).pnt.x + \
                            (vertex).pnt.y * (vertex).pnt.y + \
                            (vertex).pnt.z * (vertex).pnt.z); \
        (vertex).nrm.x = (vertex).pnt.x * inv; \
        (vertex).nrm.y = (vertex).pnt.y * inv; \
        (vertex).nrm.z = (vertex).pnt.z * inv; \
    } \
    (vertex).diffuse = FOG_VERTEX_COLOUR + (azimuth); \
    (vertex).tc[0] = 0.0f; \
    (vertex).tc[1] = 0.0f; \
}

/* Make 32 meridian strips and compile them into the static fog packet. */
void NuLgtCreateFogMesh(void)
{
    NUVTX_TC1 vertices[FOG_VERTEX_CAPACITY];
    float radius, height, inv;
    int size, count = 0, azimuth, angle;

    for (azimuth = 0; azimuth < NU_TURN; azimuth += FOG_STEP) {
        for (angle = 0; angle <= NU_HALF_TURN; angle += FOG_RING) {
            FOG_MESH_VERTEX(vertices[count], azimuth, angle);
            count++;
            if (angle & (NU_HALF_TURN - 1)) {
                FOG_MESH_VERTEX(vertices[count], azimuth + FOG_STEP, angle);
                count++;
            }
        }
    }
    packidx = 0;
    NuLgtFogMesh = NuRndrStream3dClipKickModStaticData(vertices, count, FOG_STRIP_LENGTH, FogMeshBuffer,
                                                       &size, packinf, &packidx);
}

/* Draw a wireframe of the fog shell around the camera. */
void NuLgtShowMesh(void)
{
    int azimuth, angle;
    float radius, height, nextRadius, nextHeight;

    for (azimuth = 0; azimuth < NU_TURN; azimuth += FOG_STEP) {
        for (angle = 0; angle <= NU_HALF_TURN; angle += FOG_RING) {
            radius = SIN16(angle);
            height = COS16(angle);
            if (height < FOG_FLOOR)
                height = FOG_FLOOR;
            nextRadius = SIN16(angle + FOG_RING);
            nextHeight = COS16(angle + FOG_RING);
            if (nextHeight < FOG_FLOOR)
                nextHeight = FOG_FLOOR;
            NuRndrLine3dDbg(global_camera.mtx._30 + COS16(azimuth) * radius - SIN16(azimuth) * radius,
                            global_camera.mtx._31 + height - testmove,
                            global_camera.mtx._32 + SIN16(azimuth) * radius + COS16(azimuth) * radius,
                            global_camera.mtx._30 + COS16(azimuth) * nextRadius - SIN16(azimuth) * nextRadius,
                            global_camera.mtx._31 + nextHeight - testmove,
                            global_camera.mtx._32 + SIN16(azimuth) * nextRadius + COS16(azimuth) * nextRadius, FOG_WIRE);
            NuRndrLine3dDbg(global_camera.mtx._30 + COS16(azimuth) * radius - SIN16(azimuth) * radius,
                            global_camera.mtx._31 + height - testmove,
                            global_camera.mtx._32 + SIN16(azimuth) * radius + COS16(azimuth) * radius,
                            global_camera.mtx._30 + COS16(azimuth + FOG_STEP) * radius - SIN16(azimuth + FOG_STEP) * radius,
                            global_camera.mtx._31 + height - testmove,
                            global_camera.mtx._32 + SIN16(azimuth + FOG_STEP) * radius + COS16(azimuth + FOG_STEP) * radius, FOG_WIRE);
        }
    }
}

/* Submit the fog shell with camera translation suppressed, then restore the view. */
void NuLgtColFogDraw(void)
{
    NUMTX saved = global_camera.mtx;

    global_camera.mtx._30 = 0.0f;
    global_camera.mtx._31 = 0.0f;
    global_camera.mtx._32 = 0.0f;
    NuCameraSetEx(&global_camera, 1);
    NuRndrStreamFxMPGEx(2, rndrstream_3d);
    NuRndrSetLocalMtx(NuLgtFogMtx, 2);
    NuRndrStreamSetViewMtx(rndrstream_3d);
    NuRndrStreamSetLocalMtx(rndrstream_3d);
    DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFogMesh);
    NuRndrStreamFxMPGEx(3, rndrstream_3d);
    global_camera.mtx = saved;
    NuCameraSetEx(&global_camera, 1);
}

/* Select the last depth below the near plane at the current palette precision. */
static inline int FogCutoff(int nearZ, int shift)
{
    return (((nearZ - 1) >> shift) << shift) - 1;
}

/* Extract eight depth bits into a narrow texture and composite fog and blur. */
void NuLightFogDrawN(int paused)
{
    int top = 0;
    int base, shift, upload, height;
    int nearZ, farZ, step, z, i, j;
    NUCOLOUR32 *pal;
    NUMTX *scaling, *projection;
    float a, b, range, scale;

    if (NuRndrFogFar <= NuRndrFogNear)
        return;
    if (tflip < FOG_JITTER_LIMIT)
        tflip = (tflip + 1) & 1;
    /* The unused scratch blocks match the spot projection arrays in size (guess). */
    NuScratchAlloc32(8 * sizeof(NUVEC4));
    NuScratchAlloc32(8 * sizeof(NUVEC));
    pal = NuScratchAlloc32(FOG_PALETTE_BYTES);
    NuCameraGetPCSMtx();
    scaling = NuCameraGetScalingMtx();
    projection = NuCameraGetProjectionMtx();
    upload = txupload_on;
    b = projection->_32 * scaling->_22;
    a = projection->_22 * scaling->_22 + scaling->_32;
    txupload_on = 0;
    height = nurndr_pixel_height;
    if (tflip < FOG_JITTER_LIMIT) {
        float offset = tflip * FOG_JITTER;

        nearZ = (int)(b / (NuRndrFogNear + offset) + a);
        farZ = (int)(b / (NuRndrFogFar + offset) + a);
    } else {
        nearZ = (int)(b / NuRndrFogNear + a);
        farZ = (int)(b / NuRndrFogFar + a);
    }
    range = nearZ - farZ;
    if (range < 256.0f)
        shift = 0;
    else if (range < 65536.0f)
        shift = NuRndrTopBit[(int)range >> 8] + 1;
    else
        shift = NuRndrTopBit[(int)range >> 16] + 9;
    while ((((farZ >> (shift + 8) << 8) + 255) << shift) < nearZ)
        shift++;
    base = farZ >> (shift + 8) << (shift + 8);
    if (shift >= 7 && shift <= 8 && farZ < FOG_G_THRESHOLD) {
        txupload_on = upload;
        NuScratchRelease();
        NuScratchRelease();
        NuScratchRelease();
        NuLightFogDrawG(paused);
        return;
    }
    if (NuLgtFogPal) {
        float bias = tflip ? 0.0f : (float)(2 << shift);

        scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
        z = base + ((FOG_PALETTE - 1) << shift);
        step = 1 << shift;
        for (i = 0; i < FOG_PALETTE; i++, z -= step) {
            if (z >= nearZ) {
                pal[i] = NuLgtFogPal[FOG_PALETTE - 1];
            } else if (z <= farZ) {
                pal[i] = NuLgtFogPal[FOG_PALETTE - 1];
            } else {
                unsigned int amount = (int)((nearZ - z + bias) * scale);

                if (amount > FOG_FIXED_ONE - 1) {
                    amount = FOG_FIXED_ONE - 1;
                }
                pal[i] = NuLgtFogPal[amount >> 8];
            }
        }
    } else {
        float bias = tflip ? 0.0f : (float)(2 << shift);
        unsigned int amount, grey, alpha;

        if (NuLgtShadeFog) {
            alpha = 128;
            scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
            z = base + ((FOG_PALETTE - 1) << shift);
            step = 1 << shift;
            for (i = 0; i < FOG_PALETTE; i++, z -= step) {
                if (z >= nearZ) {
                    pal[i] = FOG_SHADE_NEAR;
                } else if (z <= farZ) {
                    pal[i] = GS_NEUTRAL;
                } else {
                    amount = (int)((nearZ - z) * scale);
                    if (amount > FOG_FIXED_ONE) {
                        amount = FOG_FIXED_ONE;
                    }
                    grey = amount >> 9;
                    pal[i] = grey + (grey << 8) + (grey << 16) + (((alpha * amount) >> 16) << 24);
                }
            }
        } else {
            unsigned int red, green, blue;

            alpha = (unsigned int)NuRndrFogCol >> 24;
            red = NuRndrFogCol & 0xFF;
            green = NuRndrFogCol & 0xFF00;
            blue = NuRndrFogCol & 0xFF0000;
            scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
            z = base + ((FOG_PALETTE - 1) << shift);
            step = 1 << shift;
            for (i = 0; i < FOG_PALETTE; i++, z -= step) {
                if (z >= nearZ) {
                    pal[i] = (((alpha * (FOG_FIXED_ONE / 2)) >> 16) << 24) + red + green + blue;
                } else if (z <= farZ) {
                    pal[i] = NuRndrFogCol;
                } else {
                    amount = (int)((nearZ - z + bias) * scale);
                    if (amount > FOG_FIXED_ONE) {
                        amount = FOG_FIXED_ONE;
                    }
                    pal[i] = red + green + blue + (((alpha * amount) >> 16) << 24);
                }
            }
        }
    }
    NuTexPalChangeStreamTemp(NuLgtSurf[FX_FOG_N]->tid, pal);
    if (NuRndrBeginSceneEx(NuLgtHSurf[FX_DEPTH_TARGET], DEPTH_BUFFER, 0)) {
        unsigned int highBit = 0x80000000U;

        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_DEPTH_COPY]);
        LightAlpha(0);
        NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 0, 0, 1);
        DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFxFogCop);
        if (NuLgtShadeFog) {
            NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_SHADE_TARGET]);
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtGreyMat);
            DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFxFogClr);
            for (j = 0; j < FOG_DEPTH_BITS; j++) {
                int bit;

                NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_SHADE_TARGET]);
                NuRndrStreamAddMtl(rndrstream_3d, NuLightAddMat);
                NuLigthSetModeMask(NuLgtHSurf[FX_SHADE_TARGET], 1, ~(highBit >> j), 1);
                bit = j + 16;
                for (i = 0; i < FOG_TILES; i++)
                    NuRndrRectUV3di(((FOG_X + i * FOG_TILE) << 4) - 4, -4, FOG_TILE << 4, PS2_REZ_H << 4,
                                    0.0f, 0.0f, 0.0f, 0.0f, -1, base + (FOG_Z_LIMIT >> (bit - shift)));
                if (j < FOG_DEPTH_BITS - 1) {
                    NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_DEPTH_TARGET]);
                    NuRndrStreamAddMtl(rndrstream_3d, NuLgtGreyMat);
                    NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 0, ~((128 << shift) >> j), 1);
                    DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFxFogClr);
                }
            }
        } else {
            for (j = 0; j < FOG_DEPTH_BITS; j++) {
                int bit;

                NuRndrStreamAddMtl(rndrstream_3d, NuLightAddMat);
                NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 1, ~(highBit >> j), 1);
                bit = j + 16;
                for (i = 0; i < FOG_TILES; i++)
                    NuRndrRectUV3di(((FOG_X + i * FOG_TILE) << 4) - 4, -4, FOG_TILE << 4, PS2_REZ_H << 4,
                                    0.0f, 0.0f, 0.0f, 0.0f, 0xff000000, base + (FOG_Z_LIMIT >> (bit - shift)));
                if (j < FOG_DEPTH_BITS - 1) {
                    NuRndrStreamAddMtl(rndrstream_3d, NuLgtGreyMat);
                    NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 0, ~((128 << shift) >> j), 1);
                    DRAW_PTR.voidptr = vpDmaTag_Call(DRAW_PTR.voidptr, NuLgtFxFogClr);
                }
            }
        }
        END_EFFECTS();
    }
    if ((NuRndrFogCol || NuRndrFogBlur || (HazeColour >> 24)) &&
        NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        if (NuRndrFogCol) {
            if (NuLgtShadeFog) {
                NuLgtSurf[FX_FOG_N]->vuattr.f32[3] = FogCutoff(nearZ, shift);
                NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_N]);
                LightAlpha(FOG_ALPHA);
                NuLgtColFogDraw();
            } else {
                NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_N]);
                LightAlpha(FOG_ALPHA);
                for (i = 0; i < FOG_STRIPS; i++) {
                    float left = i * FOG_STRIP_WIDTH;
                    float right = left + FOG_STRIP_WIDTH;
                    left += FOG_X;
                    right += FOG_X;
                    NuRndrRectUV3di((i << 10) - 4, (top << 4) - 4, FOG_TILE << 4, (height << 4) - 8,
                                    left / FX_TEXTURE_WIDTH, 0.0f, right / FX_TEXTURE_WIDTH,
                                    (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), GS_NEUTRAL, FogCutoff(nearZ, shift));
                }
            }
        }
        if ((HazeColour >> 24) || NuRndrFogBlur) {
            NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_HAZE_COPY]);
            NuLigthSetModeMask(NuLgtHSurf[FX_HAZE_COPY], 1, 0, 1);
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_N]);
            LightAlpha(FOG_ALPHA);
            for (i = 0; i < FOG_STRIPS; i++) {
                float left = i * FOG_STRIP_WIDTH;
                float right = left + FOG_STRIP_WIDTH;
                left += FOG_X;
                right += FOG_X;
                NuRndrRectUV3di((i << 10) - 4, (top << 4) - 4, FOG_TILE << 4, (height << 4) - 8,
                                left / FX_TEXTURE_WIDTH, 0.0f, right / FX_TEXTURE_WIDTH,
                                (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), GS_NEUTRAL, GS_Z_MAX);
            }
        }
        END_EFFECTS();
    }
    if (NuRndrFogBlur && NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
        float last;

        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtBackAlphaBuff);
        LightAlpha(BLUR_ALPHA);
        for (i = 0; i < FOG_STRIPS - 1; i++) {
            float u = i * (float)FOG_TILE;

            NuRndrRectUV3di(i * FOG_TILE * SUBPIXEL - 4, (top << 4) - 4, BLUR_SPAN * SUBPIXEL, (height << 4) - 8,
                            (u + BLUR_OFFSET) / FX_TEXTURE_WIDTH, 0.5f / NuPower2(PS2_REZ_H),
                            (u + BLUR_SPAN + BLUR_OFFSET) / FX_TEXTURE_WIDTH, (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H),
                            NuRndrFogBlur + GS_WHITE, FogCutoff(nearZ, shift));
            NuRndrRectUV3di((i * FOG_TILE + BLUR_SPAN) * SUBPIXEL - 4, (top << 4) - 4,
                            BLUR_OFFSET * SUBPIXEL, (height << 4) - 8,
                            (u + FOG_TILE) / FX_TEXTURE_WIDTH, 0.5f / NuPower2(PS2_REZ_H),
                            (u + FOG_TILE + BLUR_OFFSET) / FX_TEXTURE_WIDTH, (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H),
                            NuRndrFogBlur + GS_WHITE, FogCutoff(nearZ, shift));
        }
        last = i * (float)FOG_TILE;
        NuRndrRectUV3di(i * FOG_TILE * SUBPIXEL - 4, (top << 4) - 8, BLUR_SPAN * SUBPIXEL, (height << 4) - 8,
                        (last + BLUR_OFFSET) / FX_TEXTURE_WIDTH, 0.5f / NuPower2(PS2_REZ_H),
                        (last + BLUR_SPAN + BLUR_OFFSET) / FX_TEXTURE_WIDTH, (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H),
                        NuRndrFogBlur + GS_WHITE, FogCutoff(nearZ, shift));
        END_EFFECTS();
    }
    NuScratchRelease();
    NuScratchRelease();
    NuScratchRelease();
    NuLightPolyHaze(paused);
    NuLightHaze(FogCutoff(nearZ, shift), paused);
    txupload_on = upload;
    NuLgtShadeFog = 0;
    NuLgtFogPal = NULL;
}

/* Use the high depth byte to index full-width fog. */
void NuLightFogDrawG(int paused)
{
    int top = 0;
    int upload, height;
    int shift = FOG_DEPTH_BITS;
    int base;
    int nearZ, farZ, step, z, i;
    NUCOLOUR32 *pal;
    NUMTX *scaling, *projection;
    float a, b, scale;

    if (NuRndrFogFar <= NuRndrFogNear)
        return;
    if (tflip < FOG_JITTER_LIMIT)
        tflip = (tflip + 1) & 1;
    /* The unused scratch blocks match the spot projection arrays in size (guess). */
    NuScratchAlloc32(8 * sizeof(NUVEC4));
    NuScratchAlloc32(8 * sizeof(NUVEC));
    pal = NuScratchAlloc32(FOG_PALETTE_BYTES);
    NuCameraGetPCSMtx();
    scaling = NuCameraGetScalingMtx();
    projection = NuCameraGetProjectionMtx();
    upload = txupload_on;
    b = projection->_32 * scaling->_22;
    a = projection->_22 * scaling->_22 + scaling->_32;
    txupload_on = 0;
    height = nurndr_pixel_height;
    if (tflip < FOG_JITTER_LIMIT) {
        float offset = tflip * FOG_JITTER;

        nearZ = (int)(b / (NuRndrFogNear + offset) + a);
        farZ = (int)(b / (NuRndrFogFar + offset) + a);
    } else {
        nearZ = (int)(b / NuRndrFogNear + a);
        farZ = (int)(b / NuRndrFogFar + a);
    }
    if (farZ > 32768)
        farZ = 32768;
    if (nearZ > 65535)
        nearZ = 65535;
    base = (farZ >> 16) << 16;
    if (NuLgtFogPal) {
        float bias = tflip ? 0.0f : (float)(2 << shift);

        scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
        z = base + ((FOG_PALETTE - 1) << shift);
        step = 1 << shift;
        for (i = 0; i < FOG_PALETTE; i++, z -= step) {
            if (z >= nearZ) {
                pal[i] = NuLgtFogPal[FOG_PALETTE - 1];
            } else if (z <= farZ) {
                pal[i] = NuLgtFogPal[FOG_PALETTE - 1];
            } else {
                unsigned int amount = (int)((nearZ - z + bias) * scale);

                if (amount > FOG_FIXED_ONE - 1) {
                    amount = FOG_FIXED_ONE - 1;
                }
                pal[i] = NuLgtFogPal[amount >> 8];
            }
        }
    } else {
        float bias = tflip ? 0.0f : (float)(2 << shift);
        unsigned int amount, grey, alpha;

        if (NuLgtShadeFog) {
            alpha = 128;
            scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
            z = base + ((FOG_PALETTE - 1) << shift);
            step = 1 << shift;
            for (i = 0; i < FOG_PALETTE; i++, z -= step) {
                if (z >= nearZ) {
                    pal[FOG_PALETTE - 1 - i] = FOG_SHADE_NEAR;
                } else if (z <= farZ) {
                    pal[FOG_PALETTE - 1 - i] = GS_NEUTRAL;
                } else {
                    amount = (int)((nearZ - z) * scale);
                    if (amount > FOG_FIXED_ONE) {
                        amount = FOG_FIXED_ONE;
                    }
                    grey = amount >> 9;
                    pal[FOG_PALETTE - 1 - i] = grey + (grey << 8) + (grey << 16) + (((alpha * amount) >> 16) << 24);
                }
            }
        } else {
            unsigned int red, green, blue;

            alpha = (unsigned int)NuRndrFogCol >> 24;
            red = NuRndrFogCol & 0xFF;
            green = NuRndrFogCol & 0xFF00;
            blue = NuRndrFogCol & 0xFF0000;
            scale = (float)FOG_FIXED_ONE / (nearZ - farZ);
            z = base + ((FOG_PALETTE - 1) << shift);
            step = 1 << shift;
            for (i = 0; i < FOG_PALETTE; i++, z -= step) {
                if (z >= nearZ) {
                    pal[FOG_PALETTE - 1 - i] = (((alpha * (FOG_FIXED_ONE / 2)) >> 16) << 24) + red + green + blue;
                } else if (z <= farZ) {
                    pal[FOG_PALETTE - 1 - i] = NuRndrFogCol;
                } else {
                    amount = (int)((nearZ - z + bias) * scale);
                    if (amount > FOG_FIXED_ONE) {
                        amount = FOG_FIXED_ONE;
                    }
                    pal[FOG_PALETTE - 1 - i] = red + green + blue + (((alpha * amount) >> 16) << 24);
                }
            }
        }
    }
    NuTexPalChangeStreamTemp(NuLgtSurf[FX_FOG_G]->tid, pal);
    if (NuRndrBeginSceneEx(NuLgtHSurf[FX_FOG_16], DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_Z16]);
        for (i = 0; i < 40; i++) {
            NuRndrRectUV3di((i << 8) + 124, -4, 8 << 4, (nurndr_pixel_height << 4) - 8,
                            i * 16.0f / FX_TEXTURE_WIDTH, 0.0f, (i * 16.0f + 8.0f) / FX_TEXTURE_WIDTH,
                            (float)PS2_REZ_H / NuPower2(PS2_REZ_H), GS_NEUTRAL, GS_Z_MAX);
        }
        END_EFFECTS();
    }
    if ((NuRndrFogCol || NuRndrFogBlur || (HazeColour >> 24)) &&
        NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
        START_EFFECTS();
        if (NuRndrFogCol) {
            if (NuLgtShadeFog) {
                NuLgtSurf[FX_FOG_G]->vuattr.f32[3] = FogCutoff(nearZ, shift);
                NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_G]);
                LightAlpha(FOG_ALPHA);
                NuLgtColFogDraw();
            } else {
                NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_G]);
                LightAlpha(FOG_ALPHA);
                for (i = 0; i < FOG_STRIPS; i++) {
                    float u = i * (float)FOG_TILE;
                    float u1 = u + FOG_TILE;

                    NuRndrRectUV3di((i << 10) - 4, (top << 4) - 4, FOG_TILE << 4, (height << 4) - 8,
                                    u / FX_TEXTURE_WIDTH, 0.0f, u1 / FX_TEXTURE_WIDTH,
                                    (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), GS_NEUTRAL,
                                    FogCutoff(nearZ, shift));
                }
            }
        }
        if ((HazeColour >> 24) || NuRndrFogBlur) {
            NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_HAZE_COPY]);
            NuLigthSetModeMask(NuLgtHSurf[FX_HAZE_COPY], 1, 0, 1);
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_FOG_G]);
            LightAlpha(FOG_ALPHA);
            for (i = 0; i < FOG_STRIPS; i++) {
                float u = i * (float)FOG_TILE;
                float u1 = u + FOG_TILE;

                NuRndrRectUV3di((i << 10) - 4, (top << 4) - 4, FOG_TILE << 4, (height << 4) - 8,
                                u / FX_TEXTURE_WIDTH, 0.0f, u1 / FX_TEXTURE_WIDTH,
                                (PS2_REZ_H - 0.5f) / NuPower2(PS2_REZ_H), GS_NEUTRAL, GS_Z_MAX);
            }
        }
        END_EFFECTS();
    }
    NuScratchRelease();
    NuScratchRelease();
    NuScratchRelease();
    NuLightPolyHaze(paused);
    NuLightHaze(base + 65536, paused);
    txupload_on = upload;
    NuLgtShadeFog = 0;
    NuLgtFogPal = NULL;
}

/* Dispatch fog drawing, including the speed test override. */
void NuLightFogDraw(int paused)
{
    if (NuLgtFogDrawModeN || testfogspeed)
        NuLightFogDrawN(paused);
    else
        NuLightFogDrawG(paused);
}

/* Start an untextured sprite with a constant colour. */
static inline void SpriteColour(NUCOLOUR32 colour)
{
    *DRAW_PTR.u64++ = GIF_REGS(2, GIF_SPRITE, 1);
    *DRAW_PTR.u64++ = GIF_PRIM_RGBAQ;
    *DRAW_PTR.u64++ = GIF_SPRITE;
    *DRAW_PTR.u32++ = colour;
    *DRAW_PTR.f32++ = 1.0f;
}

/* Write the two corners of an untextured rectangle. */
static inline void DrawPlainRect(int x, int y, int w, int h, int z)
{
    x += (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4;
    y += (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4;
    *DRAW_PTR.u64++ = GIF_REGS(2, GIF_SPRITE, 1);
    *DRAW_PTR.u64++ = GIF_XYZ2_PAIR;
    *DRAW_PTR.u16++ = x;
    *DRAW_PTR.u16++ = y;
    *DRAW_PTR.u32++ = z;
    *DRAW_PTR.u16++ = x + w;
    *DRAW_PTR.u16++ = y + h;
    *DRAW_PTR.u32++ = z;
}

/* Emit a direct textured sprite on the current 3D stream. */
static inline void DrawTexturedRect(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                    NUCOLOUR32 colour, int z)
{
    x += (PS2_VCNTR_X - (nurndr_pixel_width >> 1)) << 4;
    y += (PS2_VCNTR_Y - (nurndr_pixel_height >> 1)) << 4;
    DRAW_PTR.u32 = vpDmaTag_CntEx(DRAW_PTR.voidptr, 0, VIF_DIRECT) - 1;
    DRAW_PTR.voidptr = vtBeginDirect(DRAW_PTR.voidptr, 0);
    *DRAW_PTR.u64++ = GIF_REGS(6, GIF_SPRITE, 1);
    *DRAW_PTR.u64++ = GIF_SPRITE_REGS;
    *DRAW_PTR.u64++ = GIF_SPRITE;
    *DRAW_PTR.u32++ = colour;
    *DRAW_PTR.f32++ = 1.0f;
    *DRAW_PTR.f32++ = u0;
    *DRAW_PTR.f32++ = v0;
    *DRAW_PTR.u16++ = x;
    *DRAW_PTR.u16++ = y;
    *DRAW_PTR.u32++ = z;
    *DRAW_PTR.f32++ = u1;
    *DRAW_PTR.f32++ = v1;
    *DRAW_PTR.u16++ = x + w;
    *DRAW_PTR.u16++ = y + h;
    *DRAW_PTR.u32++ = z;
    DRAW_PTR.voidptr = vtCloseDirect(DRAW_PTR.voidptr);
    DRAW_PTR.voidptr = vpDmaTag_Close(DRAW_PTR.voidptr);
}

/* Fade unrefreshed lights before projecting the next set of spots. */
static inline void FadeSpots(void)
{
    int i;

    for (i = 0; i < SPOT_COUNT; i++) {
        if (NuLightSpots[i].active && !NuLightSpots[i].updated) {
            NuLightSpots[i].intensity -= NuLightSpots[i].decay;
            if (NuLightSpots[i].intensity <= 0)
                NuLightSpots[i].active = 0;
        }
    }
}

/* Split each horizontal span at texture tile boundaries. */
static inline int SpotTileEnd(int x, int end)
{
    if (end - x > FOG_TILE)
        return (x + FOG_TILE) & 0xfffc0;
    return end;
}

/* Write the neutral vertex colour with the requested spot alpha. */
static inline void SpotColour(int alpha)
{
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = 128;
    *DRAW_PTR.u32++ = alpha;
}

/* Write the projected texture coordinates and packed position of a spot vertex. */
static inline void SpotPoint(NUVEC4 *point, float z, int outer)
{
    float u = (point->x - GS_CENTRE) / SUBPIXEL + (SCREEN_WIDTH * 0.5f + 0.5f);

    if (outer)
        *DRAW_PTR.f32++ = u / FX_TEXTURE_WIDTH;
    else
        *DRAW_PTR.f32++ = u * FOG_WIDTH / (SCREEN_WIDTH * FX_TEXTURE_WIDTH) + FOG_X / FX_TEXTURE_WIDTH;
    *DRAW_PTR.f32++ = ((point->y - GS_CENTRE) / SUBPIXEL + 112.0f) / 255.0f;
    *DRAW_PTR.f32++ = 1.0f;
    *DRAW_PTR.f32++ = 0.0f;
    point->z = z;
    NuVecConvertToIntVU0(DRAW_PTR.ivec3, point);
    DRAW_PTR.ivec3++;
    *DRAW_PTR.u32++ = 0;
}

/* Extend a fan edge to the border of the modulation area. */
static inline void SpotBorder(NUVEC4 *point, int sector)
{
    switch ((sector + SPOT_SECTORS / 4) & (SPOT_SECTORS - 1)) {
    case 57 ... 63:
    case 0 ... 7:
        if (point->y > SPOT_BORDER_TOP)
            point->y = SPOT_BORDER_TOP;
        break;
    case 8:
        if (point->y > SPOT_BORDER_TOP)
            point->y = SPOT_BORDER_TOP;
        /* fall through */
    case 9 ... 23:
        if (point->x < SPOT_BORDER_RIGHT)
            point->x = SPOT_BORDER_RIGHT;
        break;
    case 24:
        if (point->x < SPOT_BORDER_RIGHT)
            point->x = SPOT_BORDER_RIGHT;
        /* fall through */
    case 25 ... 39:
        if (point->y < SPOT_BORDER_BOTTOM)
            point->y = SPOT_BORDER_BOTTOM;
        break;
    case 40:
        if (point->y < SPOT_BORDER_BOTTOM)
            point->y = SPOT_BORDER_BOTTOM;
        /* fall through */
    case 41 ... 55:
        if (point->x > SPOT_BORDER_LEFT)
            point->x = SPOT_BORDER_LEFT;
        break;
    case 56:
        if (point->x > SPOT_BORDER_LEFT)
            point->x = SPOT_BORDER_LEFT;
        if (point->y > SPOT_BORDER_TOP)
            point->y = SPOT_BORDER_TOP;
        break;
    }
}

/* Project one vertex of the fan into the GS coordinate range. */
static inline void SpotProject(NUVEC4 *v, float scale, float z)
{
    NuVec4ScaleXYZVU0(v, &v[2], scale);
    if (v->x < 0.0f)
        v->x = 0.0f;
    if (v->x > GS_COORD_MAX)
        v->x = GS_COORD_MAX;
    if (v->y < 0.0f)
        v->y = 0.0f;
    if (v->y > GS_COORD_MAX)
        v->y = GS_COORD_MAX;
    SpotPoint(v, z, 0);
}

/* Project active spots and build a per-spot depth palette and light fan. */
void NuLightProcessSpot(int paused)
{
    NUVEC4 *v;
    NUVEC *points;
    NUMTX *pcs, *scaling, *projection, *view;
    float depth;
    int base;
    NUCOLOUR32 *pal;
    int i;
    float b, a;
    int shift, top, bottom, upload;
    int left, right, x0, x1;
    int j, k, bit, z;
    unsigned int colour, rgb, edge;
    int nearZ, farZ, alpha;
    float extent, fraction, range, nearest, share, numerator, denom, step, sample;

    v = NuScratchAlloc32(8 * sizeof(NUVEC4));
    points = NuScratchAlloc32(8 * sizeof(NUVEC));
    pal = NuScratchAlloc32(FOG_PALETTE_BYTES);
    pcs = NuCameraGetPCSMtx();
    scaling = NuCameraGetScalingMtx();
    projection = NuCameraGetProjectionMtx();
    view = NuCameraGetViewMtx();
    upload = txupload_on;
    txupload_on = 0;
    a = projection->_22 * scaling->_22 + scaling->_32;
    b = projection->_32 * scaling->_22;
    if (paused)
        NuLightSpotCnt = NuLightOldSpotCnt;
    else
        FadeSpots();
    for (i = 0; i < SPOT_COUNT; i++) {
        if (!NuLightSpots[i].active)
            continue;
        NuLightSpots[i].updated = 0;
        colour = (((unsigned int)NuLightSpots[i].colour >> 24) * NuLightSpots[i].intensity) >> 14;
        colour = (colour << 24) + (NuLightSpots[i].colour & 0xffffff);
        v[2].x = NuLightSpots[i].pos.x;
        v[2].y = NuLightSpots[i].pos.y;
        v[2].z = NuLightSpots[i].pos.z;
        v[2].w = 1.0f;
        NuVec4MtxTransformVU0(&v[7], &v[2], view);
        extent = NuLightSpots[i].size * SPOT_EXTENT;
        if (!(v[7].z + extent > 1.0f))
            continue;
        if (v[7].z < 1.0f) {
            fraction = (v[7].z + extent - 1.0f) / extent;
            NuLightSpots[i].size *= fraction;
            colour = (colour & 0xffffff) + ((int)((colour >> 24) * fraction) << 24);
            v[7].z = 1.0f;
        }
        points[1].x = v[7].x;
        points[1].y = v[7].y;
        points[1].z = v[7].z + NuLightSpots[i].size * SPOT_EXTENT;
        v[2].x = points[1].x;
        v[2].y = points[1].y;
        v[2].z = points[1].z;
        v[2].w = 1.0f;
        NuVec4MtxTransformVU0(&v[2], &v[2], pcs);
        NuVec4ScaleXYZVU0(&v[2], &v[2], 1.0f / v[2].w);
        NuTexCloneTempAddr(NuLgtLightMat[i + SPOT_COUNT]->tid, NuLgtSurf[FX_Z24]->tid);
        NuVec4MtxTransformVU0(&v[1], &v[7], pcs);
        v->x = v[1].x - NuLightSpots[i].size * SPOT_X_SCALE;
        v->z = v[1].x + NuLightSpots[i].size * SPOT_X_SCALE;
        v->y = v[1].y - NuLightSpots[i].size * SPOT_Y_SCALE;
        v->w = v[1].y + NuLightSpots[i].size * SPOT_Y_SCALE;
        NuVec4ScaleVU0(v, v, 1.0f / v[1].w);
        if (!(v->x < GS_CENTRE + (nurndr_pixel_width << 3) &&
              v->z > GS_CENTRE - (nurndr_pixel_width << 3) &&
              v->y < GS_CENTRE + (nurndr_pixel_height << 3) &&
              v->w > GS_CENTRE - (nurndr_pixel_height << 3)))
            continue;
        left = (int)((v->x - GS_CENTRE) / SUBPIXEL + (nurndr_pixel_width >> 1));
        right = (int)((v->z - GS_CENTRE) / SUBPIXEL + (nurndr_pixel_width >> 1));
        top = (int)((v->y - GS_CENTRE) / SUBPIXEL + (nurndr_pixel_height >> 1));
        bottom = (int)((v->w - GS_CENTRE) / SUBPIXEL + (nurndr_pixel_height >> 1));
        left = MAX(left, 0);
        right = MIN(right, nurndr_pixel_width);
        top = MAX(top, 0);
        bottom = MIN(bottom, nurndr_pixel_height);
        if (NuLightSpots[i].mode == NULIGHT_MODE_MODCOL) {
            left = 0;
            right = nurndr_pixel_width;
            top = 0;
            bottom = nurndr_pixel_height;
        }
        if (left >= right || top >= bottom)
            continue;
        x0 = (left << 8) / SCREEN_WIDTH;
        x1 = ((right << 8) + 255) / SCREEN_WIDTH;
        points[2].x = v[7].x;
        points[2].y = v[7].y;
        points[2].z = v[7].z;
        if (v[7].z - NuLightSpots[i].size * SPOT_EXTENT < 1.0f) {
            points[3].z = 1.0f;
            depth = GS_Z_MAX;
        } else {
            points[3].z = v[7].z - NuLightSpots[i].size * SPOT_EXTENT;
            depth = 0.0f;
        }
        v[1].x = v[7].x;
        v[1].y = v[7].y;
        v[1].z = points[3].z;
        v[1].w = 1.0f;
        NuVec4MtxTransformVU0(&v[1], &v[1], pcs);
        NuVec4ScaleXYZVU0(v, &v[1], 1.0f / v[1].w);
        if (depth == 0.0f)
            depth = v->z;
        if (v->w <= 0.0f || v->z < 0.0f) {
            nearZ = GS_Z_MAX;
            farZ = (int)v[2].z;
        } else {
            nearZ = (int)v->z;
            farZ = (int)v[2].z;
        }
        range = nearZ - farZ;
        if (range < 256.0f)
            shift = 0;
        else if (range < 65536.0f)
            shift = NuRndrTopBit[(int)range >> 8] + 1;
        else
            shift = NuRndrTopBit[(int)range >> 16] + 9;
        while ((((farZ >> (shift + 8) << 8) + 255) << shift) < nearZ)
            shift++;
        base = (farZ >> (shift + 8)) << (shift + 8);
        alpha = colour >> 24;
        if (NuLightSpots[i].edgeAlpha) {
            unsigned int factor = 128 - NuLightSpots[i].edgeAlpha;
            unsigned int blue, green, red;

            blue = (((colour & 0xff0000) * factor) >> 7) & 0xff0000;
            green = (((colour & 0xff00) * factor) >> 7) & 0xff00;
            red = ((colour & 255) * factor) >> 7;
            rgb = (blue | green) + red;
            alpha = (alpha * factor) >> 7;
            edge = NuLightSpots[i].edgeAlpha << 24;
        } else {
            rgb = colour & 0xffffff;
            edge = 0;
        }
        numerator = -b;
        step = 1 << shift;
        denom = a - (base + (255 << shift));
        extent = 2.0f * (NuLightSpots[i].size * SPOT_EXTENT);
        nearest = points[1].z - extent;
        share = extent / 65536.0f;
        for (j = 0; j < FOG_PALETTE; j++, denom += step) {
            sample = numerator / denom;
            if (sample > points[1].z || sample < nearest) {
                pal[j] = edge;
            } else {
                int weight = (int)((points[1].z - sample) / share);

                if (weight > 32768)
                    weight = 65536 - weight;
                pal[j] = rgb + (((alpha * weight) >> 15) << 24) + edge;
            }
        }
        NuTexPalChangeStreamTemp(NuLgtLightMat[i + SPOT_COUNT]->tid, pal);
        if (NuRndrBeginSceneEx(NuLgtHSurf[FX_Z32], DEPTH_BUFFER, 0)) {
            int x, end;
            int full = !left && right == nurndr_pixel_width && !top && bottom == nurndr_pixel_height;

            START_EFFECTS();
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[FX_Z24]);
            AD_BEGIN(DRAW_PTR, 0);
            AD_WRITE(DRAW_PTR, GS_ALPHA_1, (128UL << 32) | 0x20);
            GIF_END(DRAW_PTR);
            for (x = x0; x < x1; x = end) {
                end = SpotTileEnd(x, x1);
                DrawTexturedRect(((FOG_X + x) << 4) - 4, (top << 4) - 4, (end - x) << 4, (bottom - top) << 4,
                                 x / FX_TEXTURE_WIDTH, top / 256.0f, end / FX_TEXTURE_WIDTH, bottom / 256.0f,
                                 GS_WHITE, FX_TEXTURE_Z);
            }
            NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_DEPTH_TARGET]);
            if (!full) {
                NuRndrStreamAddMtl(rndrstream_3d, NuLgtGreyMat);
                NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 1, 0xffffff, 1);
                for (x = x0; x < x1; x = end) {
                    end = SpotTileEnd(x, x1);
                    DrawTexturedRect(((FOG_X + x) << 4) - 4, (top << 4) - 4, (end - x) << 4, (bottom - top) << 4,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0, FX_TEXTURE_Z);
                }
            }
            for (k = 0; k < FOG_DEPTH_BITS; k++) {
                NuRndrStreamAddMtl(rndrstream_3d, NuLightAddMat);
                NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 1, ~(0x80000000U >> k), 1);
                DIRECT_BEGIN(DRAW_PTR, 0);
                SpriteColour(0xff000000);
                for (x = x0; x < x1; x = end) {
                    end = SpotTileEnd(x, x1);
                    bit = k + 16;
                    z = base + (FOG_Z_LIMIT >> (bit - shift));
                    DrawPlainRect(((FOG_X + x) << 4) - 4, (top << 4) - 4, (end - x) << 4, (bottom - top) << 4, z);
                }
                DIRECT_END(DRAW_PTR);
                if (k < FOG_DEPTH_BITS - 1) {
                    if (!full)
                        NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_Z24]);
                    NuRndrStreamAddMtl(rndrstream_3d, NuLgtGreyMat);
                    NuLigthSetModeMask(NuLgtHSurf[FX_DEPTH_TARGET], 0, ~((128 << shift) >> k), 1);
                    DIRECT_BEGIN(DRAW_PTR, VIF_FLUSHE);
                    SpriteColour(0);
                    for (x = x0; x < x1; x = end) {
                        end = SpotTileEnd(x, x1);
                        DrawPlainRect(((FOG_X + x) << 4) - 4, (top << 4) - 4, (end - x) << 4, (bottom - top) << 4, -1);
                    }
                    DIRECT_END(DRAW_PTR);
                    if (!full)
                        NuRndrSetRTarget(rndrstream_3d, NuLgtHSurf[FX_DEPTH_TARGET]);
                }
            }
            END_EFFECTS();
        }
        if (NuRndrBeginSceneEx(BACK_BUFFER, DEPTH_BUFFER, 0)) {
            int edgeAlpha, centreAlpha;
            float scale;
            VARIPTR rim;

            START_EFFECTS();
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtLightMat[i + SPOT_COUNT]);
            AD_BEGIN(DRAW_PTR, VIF_FLUSH);
            switch (NuLightSpots[i].mode) {
            case NULIGHT_MODE_MODSUB:
            default:
                *DRAW_PTR.u64++ = SPOT_ALPHA_DEFAULT;
                centreAlpha = 255;
                edgeAlpha = 0;
                break;
            case NULIGHT_MODE_MODCOL:
                *DRAW_PTR.u64++ = SPOT_ALPHA_MODULATE;
                if (NuLightSpots[i].edgeAlpha) {
                    centreAlpha = 255 - NuLightSpots[i].edgeAlpha;
                    edgeAlpha = NuLightSpots[i].edgeAlpha;
                    if (centreAlpha < 128)
                        centreAlpha = 128;
                } else {
                    edgeAlpha = 0;
                    centreAlpha = 255;
                }
                depth = SPOT_MODULATE_Z;
                break;
            case NULIGHT_MODE_ADD:
                *DRAW_PTR.u64++ = GS_ALPHA_ADD;
                centreAlpha = 255;
                edgeAlpha = 0;
                break;
            }
            *DRAW_PTR.u64++ = GS_ALPHA_1;
            GIF_END(DRAW_PTR);
            DIRECT_BEGIN(DRAW_PTR, VIF_FLUSHE);
            DRAW_PTR.voidptr = gsBeginGifPacket(DRAW_PTR.voidptr, 0, 1, 1, GS_FAN, 0, 3, 1, 2, 5);
            v[1].x = points[2].x;
            v[1].y = points[2].y;
            v[1].z = points[2].z;
            v[1].w = 1.0f;
            NuVec4MtxTransformVU0(&v[1], &v[1], pcs);
            scale = 1.0f / v[1].w;
            v[2].w = v[1].w;
            v[2].z = v[1].z;
            SpotColour(centreAlpha);
            v[2].x = v[1].x;
            v[2].y = v[1].y;
            SpotProject(v, scale, depth);
            rim = DRAW_PTR;
            for (j = 0; j <= SPOT_SECTORS; j++) {
                int angle = j * (NU_TURN / SPOT_SECTORS);
                float offsetX, offsetY;

                SpotColour(edgeAlpha);
                offsetX = COS16(angle) * SPOT_X_SCALE * NuLightSpots[i].size * NuLightSpots[i].scale;
                offsetY = SIN16(angle) * SPOT_Y_SCALE * NuLightSpots[i].size;
                v[2].x = v[1].x + offsetX;
                v[2].y = v[1].y + offsetY;
                SpotProject(v, scale, depth);
            }
            GIF_END(DRAW_PTR);
            if (NuLightSpots[i].mode == NULIGHT_MODE_MODCOL) {
                DIRECT_BEGIN(DRAW_PTR, VIF_FLUSHE);
                DRAW_PTR.voidptr = gsBeginGifPacket(DRAW_PTR.voidptr, 0, 1, 1, GIF_STRIP, 0, 3, 1, 2, 5);
                for (j = 0; j <= SPOT_SECTORS; j++) {
                    /* Copy RGBAQ, ST and XYZ2 from the fan into the outer strip. */
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.f32++ = *rim.f32++;
                    *DRAW_PTR.f32++ = *rim.f32++;
                    *DRAW_PTR.f32++ = *rim.f32++;
                    *DRAW_PTR.f32++ = *rim.f32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    *DRAW_PTR.u32++ = *rim.u32++;
                    SpotColour(edgeAlpha);
                    v->x = rim.u32[-4];
                    v->y = rim.u32[-3];
                    SpotBorder(v, j);
                    SpotPoint(v, depth, 1);
                }
                GIF_END(DRAW_PTR);
            }
            END_EFFECTS();
        }
    }
    NuScratchRelease();
    NuScratchRelease();
    NuScratchRelease();
    txupload_on = upload;
    NuLightOldSpotCnt = NuLightSpotCnt;
    NuLightSpotCnt = 0;
}

/* Queue an arc, refreshing its random pattern every other frame. */
void NuLgtArcLaser(int type, NUVEC *start, NUVEC *end, NUVEC *offset,
                   float width, float spacing, float jitter, float bend, NUCOLOUR32 colour)
{
    int i;

    if (NuLgtArcLaserCnt < ARC_COUNT) {
        NuLgtArcLaserData[NuLgtArcLaserCnt].type = type;
        NuLgtArcLaserData[NuLgtArcLaserCnt].start = *start;
        NuLgtArcLaserData[NuLgtArcLaserCnt].end = *end;
        NuLgtArcLaserData[NuLgtArcLaserCnt].offset = *offset;
        NuLgtArcLaserData[NuLgtArcLaserCnt].width = width;
        NuLgtArcLaserData[NuLgtArcLaserCnt].spacing = spacing;
        NuLgtArcLaserData[NuLgtArcLaserCnt].jitter = jitter;
        NuLgtArcLaserData[NuLgtArcLaserCnt].bend = bend;
        NuLgtArcLaserData[NuLgtArcLaserCnt].colour = colour;
        if (!(NuLgtArcLaserFrame & 1) || !NuLgtArcLaserData[NuLgtArcLaserCnt].seed)
            NuLgtArcLaserData[NuLgtArcLaserCnt].seed = LIGHT_RANDOM();
        for (i = 0; i < 6; i++)
            LIGHT_RANDOM();
        NuLgtArcLaserCnt++;
    }
}

/* Draw the queued arcs with a sine displacement and seeded lateral noise. */
void NuLgtArcLaserDraw(int paused)
{
    NUVEC side, delta;
    float u[4], texV[4];
    NUVEC4 *v;
    NUMTX *view;
    int i, j, ang, savedSeed = NuLgtSeed;
    float dx, dy, dz, scale, step, t, jx, jy;
    unsigned char *col;

    texV[0] = NuLgtArcV0;
    texV[1] = NuLgtArcV0;
    texV[2] = NuLgtArcV1;
    texV[3] = NuLgtArcV1;
    if (paused)
        NuLgtArcLaserCnt = NuLgtArcLaserOldCnt;
    if (!NuLgtArcMtl || !NuLgtArcLaserCnt) {
        NuLgtArcLaserOldCnt = 0;
        return;
    }
    v = NuScratchAlloc32(12 * sizeof(NUVEC4));
    view = NuCameraGetVPCSMtx();
    START_EFFECTS();
    NuRndrStreamAddMtl(rndrstream_3d, NuLgtArcMtl);
    for (i = 0; i < NuLgtArcLaserCnt; i++) {
        v[4].x = NuLgtArcLaserData[i].start.x;
        v[4].y = NuLgtArcLaserData[i].start.y;
        v[4].z = NuLgtArcLaserData[i].start.z;
        v[4].w = 1.0f;
        NuVec4MtxTransformVU0(&v[4], &v[4], view);
        v[5].x = NuLgtArcLaserData[i].end.x;
        v[5].y = NuLgtArcLaserData[i].end.y;
        v[5].z = NuLgtArcLaserData[i].end.z;
        v[5].w = 1.0f;
        NuVec4MtxTransformVU0(&v[5], &v[5], view);
        if (v[4].w >= LASER_NEAR || v[5].w >= LASER_NEAR) {
            if (v[4].w < LASER_NEAR) {
                v[6].x = NuLgtArcLaserData[i].end.x +
                         (NuLgtArcLaserData[i].start.x - NuLgtArcLaserData[i].end.x) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].y = NuLgtArcLaserData[i].end.y +
                         (NuLgtArcLaserData[i].start.y - NuLgtArcLaserData[i].end.y) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].z = NuLgtArcLaserData[i].end.z +
                         (NuLgtArcLaserData[i].start.z - NuLgtArcLaserData[i].end.z) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].w = 1.0f;
            } else {
                v[6].x = NuLgtArcLaserData[i].start.x;
                v[6].y = NuLgtArcLaserData[i].start.y;
                v[6].z = NuLgtArcLaserData[i].start.z;
                v[6].w = 1.0f;
            }
            /* The arc path also computes the remaining length but discards the result. */
            dx = v[6].x - NuLgtArcLaserData[i].end.x;
            dy = v[6].y - NuLgtArcLaserData[i].end.y;
            dz = v[6].z - NuLgtArcLaserData[i].end.z;
            NuFsqrt(dx * dx + dy * dy + dz * dz);
            if (v[5].w < LASER_NEAR) {
                v[7].x = NuLgtArcLaserData[i].start.x +
                         (NuLgtArcLaserData[i].end.x - NuLgtArcLaserData[i].start.x) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].y = NuLgtArcLaserData[i].start.y +
                         (NuLgtArcLaserData[i].end.y - NuLgtArcLaserData[i].start.y) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].z = NuLgtArcLaserData[i].start.z +
                         (NuLgtArcLaserData[i].end.z - NuLgtArcLaserData[i].start.z) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].w = 1.0f;
            } else {
                v[7].x = NuLgtArcLaserData[i].end.x;
                v[7].y = NuLgtArcLaserData[i].end.y;
                v[7].z = NuLgtArcLaserData[i].end.z;
                v[7].w = 1.0f;
            }
            NuVec4MtxTransformVU0(&v[4], &v[6], view);
            NuVec4ScaleXYZVU0(&v[4], &v[4], 1.0f / v[4].w);
            NuVec4MtxTransformVU0(&v[5], &v[7], view);
            NuVec4ScaleXYZVU0(&v[5], &v[5], 1.0f / v[5].w);
            if ((v[4].x < GS_CENTRE - ARC_CLIP_X && v[5].x < GS_CENTRE - ARC_CLIP_X) ||
                (v[4].x > GS_CENTRE + ARC_CLIP_X && v[5].x > GS_CENTRE + ARC_CLIP_X) ||
                (v[4].y < GS_CENTRE - ARC_CLIP_Y && v[5].y < GS_CENTRE - ARC_CLIP_Y) ||
                (v[4].y > GS_CENTRE + ARC_CLIP_Y && v[5].y > GS_CENTRE + ARC_CLIP_Y))
                continue;
            side.x = (v[5].y - v[4].y) * LASER_ASPECT;
            side.y = v[4].x - v[5].x;
            side.z = 0.0f;
            NuVecNorm(&side, &side);
            side.x *= NuLgtArcLaserData[i].width * LASER_X_SCALE;
            side.y *= NuLgtArcLaserData[i].width * LASER_Y_SCALE;
            v[7].x -= v[6].x;
            v[7].y -= v[6].y;
            v[7].z -= v[6].z;
            v[7].w -= v[6].w;
            step = NuFsqrt(v[7].x * v[7].x + v[7].y * v[7].y + v[7].z * v[7].z);
            if (step > 0.0f) {
                v[10].x = NuLgtArcLaserData[i].offset.x;
                v[10].y = NuLgtArcLaserData[i].offset.y;
                v[10].z = NuLgtArcLaserData[i].offset.z;
                scale = v[10].x * v[10].x + v[10].y * v[10].y + v[10].z * v[10].z;
                if (scale > 0.0f)
                    scale = NuLgtArcLaserData[i].bend / NuFsqrt(scale);
                v[10].x *= scale;
                v[10].y *= scale;
                v[10].z *= scale;
                NuLgtSeed = NuLgtArcLaserData[i].seed;
                step = NuLgtArcLaserData[i].spacing / step;
                if (step > 1.0f)
                    step = 1.0f;
                u[0] = u[2] = NuLgtArcU0;
                u[1] = u[3] = NuLgtArcU1;
                v[4].x = v[6].x;
                v[4].y = v[6].y;
                v[4].z = v[6].z;
                v[4].w = 1.0f;
                NuVec4MtxTransformVU0(&v[4], &v[4], view);
                scale = 1.0f / v[4].w;
                NuVec4ScaleXYZVU0(&v[4], &v[4], scale);
                delta.x = side.x * scale;
                delta.y = side.y * scale;
                v[1].x = v[4].x - delta.x;
                v[1].y = v[4].y - delta.y;
                v[3].x = v[4].x + delta.x;
                v[3].y = v[4].y + delta.y;
                v[1].z = v[4].z;
                v[3].z = v[4].z;
                for (t = 0.0f; t < 1.0f; t += step) {
                    if (t + step >= 1.0f) {
                        v[5].x = v[6].x + v[7].x;
                        v[5].y = v[6].y + v[7].y;
                        v[5].z = v[6].z + v[7].z;
                        u[0] = u[2] = NuLgtArcU1 + (NuLgtArcU0 - NuLgtArcU1) * (1.0f - t) / step;
                    } else {
                        ang = (int)((t + step) * NU_HALF_TURN);
                        v[5].x = v[6].x + v[7].x * (t + step) + v[10].x * SIN16(ang);
                        v[5].y = v[6].y + v[7].y * (t + step) + v[10].y * SIN16(ang);
                        v[5].z = v[6].z + v[7].z * (t + step) + v[10].z * SIN16(ang);
                    }
                    v[5].w = 1.0f;
                    NuVec4MtxTransformVU0(&v[5], &v[5], view);
                    scale = 1.0f / v[5].w;
                    NuVec4ScaleXYZVU0(&v[5], &v[5], scale);
                    if (t < 1.0f - step * 1.5f && NuLgtSeed) {
                        jy = (LIGHT_RANDOM() & 255) - 128;
                        jx = side.x * jy * NuLgtArcLaserData[i].jitter * scale;
                        jy = side.y * jy * NuLgtArcLaserData[i].jitter * scale;
                    } else {
                        jx = jy = 0.0f;
                    }
                    delta.x = side.x * scale;
                    delta.y = side.y * scale;
                    v[0].x = v[5].x - delta.x + jx;
                    v[0].y = v[5].y - delta.y + jy;
                    v[2].x = v[5].x + delta.x + jx;
                    v[2].y = v[5].y + delta.y + jy;
                    v[0].z = v[5].z;
                    v[2].z = v[5].z;
                    if (!((v[0].x < GS_CENTRE - STRIP_CLIP_X && v[1].x < GS_CENTRE - STRIP_CLIP_X) ||
                          (v[0].x > GS_CENTRE + STRIP_CLIP_X && v[1].x > GS_CENTRE + STRIP_CLIP_X) ||
                          (v[0].y < GS_CENTRE - LASER_CLIP_Y && v[1].y < GS_CENTRE - LASER_CLIP_Y) ||
                          (v[0].y > GS_CENTRE + LASER_CLIP_Y && v[1].y > GS_CENTRE + LASER_CLIP_Y))) {
                        DRAW_PTR.u32 = vpDmaTag_CntEx(DRAW_PTR.voidptr, VIF_FLUSHE, VIF_DIRECT | 13);
                        *DRAW_PTR.u64++ = LASER_TAG | 4;
                        *DRAW_PTR.u64++ = LASER_REGS;
                        for (j = 0; j < 4; j++) {
                            col = (unsigned char *)&NuLgtArcLaserData[i].colour;
                            *DRAW_PTR.f32++ = u[j];
                            *DRAW_PTR.f32++ = texV[j];
                            *DRAW_PTR.f32++ = 1.0f;
                            *DRAW_PTR.u32++ = 0;
                            *DRAW_PTR.u32++ = col[0];
                            *DRAW_PTR.u32++ = col[1];
                            *DRAW_PTR.u32++ = col[2];
                            *DRAW_PTR.u32++ = col[3];
                            NuVecConvertToIntVU0(DRAW_PTR.ivec3, &v[j]);
                            DRAW_PTR.ivec3++;
                            *DRAW_PTR.u32++ = 0;
                        }
                        DRAW_PTR.voidptr = vpDmaTag_Close(DRAW_PTR.voidptr);
                    }
                    v[1].x = v[0].x;
                    v[1].y = v[0].y;
                    v[3].x = v[2].x;
                    v[3].y = v[2].y;
                    v[1].z = v[0].z;
                    v[3].z = v[2].z;
                }
            }
        }
    }
    rndrstream_free = vpDmaTag_Next(DRAW_PTR.voidptr, NULL);
    NuLgtSeed = savedSeed;
    NuLgtArcLaserOldCnt = NuLgtArcLaserCnt;
    NuLgtArcLaserCnt = 0;
    if (!paused)
        NuLgtArcLaserFrame++;
    NuScratchRelease();
}

/* Queue a beam from a start point and displacement. */
void NuLgtLaser(int type, NUVEC *start, NUVEC *delta, float width, float spacing,
                float jitter, float endWidth, float taper, NUCOLOUR32 colour)
{
    int i;

    if (NuLgtLaserCnt < LASER_COUNT) {
        NuLgtLaserData[NuLgtLaserCnt].type = type;
        NuLgtLaserData[NuLgtLaserCnt].fade = 0;
        NuLgtLaserData[NuLgtLaserCnt].width = width;
        NuLgtLaserData[NuLgtLaserCnt].jitter = jitter;
        NuLgtLaserData[NuLgtLaserCnt].spacing = spacing;
        NuLgtLaserData[NuLgtLaserCnt].widthRatio = endWidth / width;
        NuLgtLaserData[NuLgtLaserCnt].taper = taper;
        NuLgtLaserData[NuLgtLaserCnt].start = *start;
        NuLgtLaserData[NuLgtLaserCnt].end.x = delta->x + start->x;
        NuLgtLaserData[NuLgtLaserCnt].end.y = delta->y + start->y;
        NuLgtLaserData[NuLgtLaserCnt].end.z = delta->z + start->z;
        NuLgtLaserData[NuLgtLaserCnt].colour = colour;
        /* The seed test uses the arc count even for straight beams. */
        if (!(NuLgtArcLaserFrame & 1) || !NuLgtLaserData[NuLgtArcLaserCnt].seed)
            NuLgtLaserData[NuLgtLaserCnt].seed = LIGHT_RANDOM();
        for (i = 0; i < 6; i++)
            LIGHT_RANDOM();
        NuLgtLaserCnt++;
    }
}

/* Queue a fading beam from a start point and displacement. */
void NuLgtLaserFade(int type, NUVEC *start, NUVEC *delta, float width, float spacing,
                    float jitter, float endWidth, float taper, NUCOLOUR32 colour)
{
    int i;

    if (NuLgtLaserCnt < LASER_COUNT) {
        NuLgtLaserData[NuLgtLaserCnt].fade = 1;
        NuLgtLaserData[NuLgtLaserCnt].type = type;
        NuLgtLaserData[NuLgtLaserCnt].width = width;
        NuLgtLaserData[NuLgtLaserCnt].jitter = jitter;
        NuLgtLaserData[NuLgtLaserCnt].spacing = spacing;
        NuLgtLaserData[NuLgtLaserCnt].widthRatio = endWidth / width;
        NuLgtLaserData[NuLgtLaserCnt].taper = taper;
        NuLgtLaserData[NuLgtLaserCnt].start = *start;
        NuLgtLaserData[NuLgtLaserCnt].end.x = delta->x + start->x;
        NuLgtLaserData[NuLgtLaserCnt].end.y = delta->y + start->y;
        NuLgtLaserData[NuLgtLaserCnt].end.z = delta->z + start->z;
        NuLgtLaserData[NuLgtLaserCnt].colour = colour;
        /* The seed test uses the arc count even for straight beams. */
        if (!(NuLgtArcLaserFrame & 1) || !NuLgtLaserData[NuLgtArcLaserCnt].seed)
            NuLgtLaserData[NuLgtLaserCnt].seed = LIGHT_RANDOM();
        for (i = 0; i < 6; i++)
            LIGHT_RANDOM();
        NuLgtLaserCnt++;
    }
}

/* Draw clipped straight beams with optional fade and taper. */
void NuLgtLaserDraw(int paused)
{
    NUVEC side, delta;
    float u[4], texV[4];
    int rgba[4][4];
    NUVEC4 *v;
    NUMTX *view;
    int r, g, b, a;
    int i, j, end, savedSeed;
    float dx, dy, dz, distance, scale, step, t, jx, jy;

    if (paused)
        NuLgtLaserCnt = NuLgtLaserOldCnt;
    if (!NuLgtArcMtl || !NuLgtLaserCnt) {
        /* This path clears the saved arc count in the executable. */
        NuLgtArcLaserOldCnt = 0;
        return;
    }
    savedSeed = NuLgtSeed;
    texV[0] = NuLgtArcV0;
    texV[1] = NuLgtArcV0;
    texV[2] = NuLgtArcV1;
    texV[3] = NuLgtArcV1;
    v = NuScratchAlloc32(8 * sizeof(NUVEC4));
    view = NuCameraGetVPCSMtx();
    START_EFFECTS();
    NuRndrStreamAddMtl(rndrstream_3d, NuLgtArcMtl);
    for (i = 0; i < NuLgtLaserCnt; i++) {
        v[4].x = NuLgtLaserData[i].start.x;
        v[4].y = NuLgtLaserData[i].start.y;
        v[4].z = NuLgtLaserData[i].start.z;
        v[4].w = 1.0f;
        NuVec4MtxTransformVU0(&v[4], &v[4], view);
        v[5].x = NuLgtLaserData[i].end.x;
        v[5].y = NuLgtLaserData[i].end.y;
        v[5].z = NuLgtLaserData[i].end.z;
        v[5].w = 1.0f;
        NuVec4MtxTransformVU0(&v[5], &v[5], view);
        if (v[4].w >= LASER_NEAR || v[5].w >= LASER_NEAR) {
            if (v[4].w < LASER_NEAR) {
                if (!NuLgtLaserData[i].fade) {
                    r = NuLgtLaserData[i].colour & 0xff;
                    g = (NuLgtLaserData[i].colour >> 8) & 0xff;
                    b = (NuLgtLaserData[i].colour >> 16) & 0xff;
                    a = (NuLgtLaserData[i].colour >> 24) & 0xff;
                } else {
                    r = (int)((NuLgtLaserData[i].colour & 0xff) *
                              (v[5].w - LASER_NEAR) / (v[5].w - v[4].w));
                    g = (int)(((NuLgtLaserData[i].colour >> 8) & 0xff) *
                              (v[5].w - LASER_NEAR) / (v[5].w - v[4].w));
                    b = (int)(((NuLgtLaserData[i].colour >> 16) & 0xff) *
                              (v[5].w - LASER_NEAR) / (v[5].w - v[4].w));
                    a = (int)(((NuLgtLaserData[i].colour >> 24) & 0xff) *
                              (v[5].w - LASER_NEAR) / (v[5].w - v[4].w));
                }
                v[6].x = NuLgtLaserData[i].end.x +
                         (NuLgtLaserData[i].start.x - NuLgtLaserData[i].end.x) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].y = NuLgtLaserData[i].end.y +
                         (NuLgtLaserData[i].start.y - NuLgtLaserData[i].end.y) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].z = NuLgtLaserData[i].end.z +
                         (NuLgtLaserData[i].start.z - NuLgtLaserData[i].end.z) *
                         (v[5].w - LASER_NEAR) / (v[5].w - v[4].w);
                v[6].w = 1.0f;
            } else {
                r = NuLgtLaserData[i].colour & 0xff;
                g = (NuLgtLaserData[i].colour >> 8) & 0xff;
                b = (NuLgtLaserData[i].colour >> 16) & 0xff;
                a = (NuLgtLaserData[i].colour >> 24) & 0xff;
                v[6].x = NuLgtLaserData[i].start.x;
                v[6].y = NuLgtLaserData[i].start.y;
                v[6].z = NuLgtLaserData[i].start.z;
                v[6].w = 1.0f;
            }
            dx = v[6].x - NuLgtLaserData[i].end.x;
            dy = v[6].y - NuLgtLaserData[i].end.y;
            dz = v[6].z - NuLgtLaserData[i].end.z;
            distance = NuFsqrt(dx * dx + dy * dy + dz * dz);
            if (v[5].w < LASER_NEAR) {
                v[7].x = NuLgtLaserData[i].start.x +
                         (NuLgtLaserData[i].end.x - NuLgtLaserData[i].start.x) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].y = NuLgtLaserData[i].start.y +
                         (NuLgtLaserData[i].end.y - NuLgtLaserData[i].start.y) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].z = NuLgtLaserData[i].start.z +
                         (NuLgtLaserData[i].end.z - NuLgtLaserData[i].start.z) *
                         (v[4].w - LASER_NEAR) / (v[4].w - v[5].w);
                v[7].w = 1.0f;
            } else {
                v[7].x = NuLgtLaserData[i].end.x;
                v[7].y = NuLgtLaserData[i].end.y;
                v[7].z = NuLgtLaserData[i].end.z;
                v[7].w = 1.0f;
            }
            NuVec4MtxTransformVU0(&v[4], &v[6], view);
            NuVec4ScaleXYZVU0(&v[4], &v[4], 1.0f / v[4].w);
            NuVec4MtxTransformVU0(&v[5], &v[7], view);
            NuVec4ScaleXYZVU0(&v[5], &v[5], 1.0f / v[5].w);
            if ((v[4].x < GS_CENTRE - LASER_CLIP_X && v[5].x < GS_CENTRE - LASER_CLIP_X) ||
                (v[4].x > GS_CENTRE + LASER_CLIP_X && v[5].x > GS_CENTRE + LASER_CLIP_X) ||
                (v[4].y < GS_CENTRE - LASER_CLIP_Y && v[5].y < GS_CENTRE - LASER_CLIP_Y) ||
                (v[4].y > GS_CENTRE + LASER_CLIP_Y && v[5].y > GS_CENTRE + LASER_CLIP_Y))
                continue;
            side.x = (v[5].y - v[4].y) * LASER_ASPECT;
            side.y = v[4].x - v[5].x;
            side.z = 0.0f;
            NuVecNorm(&side, &side);
            side.x *= NuLgtLaserData[i].width * LASER_X_SCALE;
            side.y *= NuLgtLaserData[i].width * LASER_Y_SCALE;
            v[7].x -= v[6].x;
            v[7].y -= v[6].y;
            v[7].z -= v[6].z;
            v[7].w -= v[6].w;
            step = NuFsqrt(v[7].x * v[7].x + v[7].y * v[7].y + v[7].z * v[7].z);
            if (step > 0.0f) {
                NuLgtSeed = NuLgtLaserData[i].seed;
                step = NuLgtLaserData[i].spacing / step;
                if (step > 1.0f)
                    step = 1.0f;
                u[0] = u[2] = NuLgtArcU0;
                u[1] = u[3] = NuLgtArcU1;
                v[4].x = v[6].x;
                v[4].y = v[6].y;
                v[4].z = v[6].z;
                v[4].w = 1.0f;
                NuVec4MtxTransformVU0(&v[4], &v[4], view);
                scale = 1.0f / v[4].w;
                NuVec4ScaleXYZVU0(&v[4], &v[4], scale);
                if (distance < NuLgtLaserData[i].taper) {
                    if (distance < 0.0f)
                        scale *= NuLgtLaserData[i].widthRatio;
                    else
                        scale += (scale * NuLgtLaserData[i].widthRatio - scale) *
                                 (NuLgtLaserData[i].taper - distance) / NuLgtLaserData[i].taper;
                }
                delta.x = side.x * scale;
                delta.y = side.y * scale;
                v[1].x = v[4].x - delta.x;
                v[1].y = v[4].y - delta.y;
                v[3].x = v[4].x + delta.x;
                v[3].y = v[4].y + delta.y;
                v[1].z = v[4].z;
                v[3].z = v[4].z;
                rgba[0][0] = rgba[0][1] = r;
                rgba[1][0] = rgba[1][1] = g;
                rgba[2][0] = rgba[2][1] = b;
                rgba[3][0] = rgba[3][1] = a;
                distance -= NuLgtLaserData[i].spacing;
                for (t = 0.0f; t < 1.0f; t += step) {
                    if (t + step >= 1.0f) {
                        if (NuLgtLaserData[i].fade)
                            rgba[3][1] = 0;
                        v[5].x = v[6].x + v[7].x;
                        v[5].y = v[6].y + v[7].y;
                        v[5].z = v[6].z + v[7].z;
                        u[0] = u[2] = NuLgtArcU1 + (NuLgtArcU0 - NuLgtArcU1) * (1.0f - t) / step;
                    } else {
                        if (NuLgtLaserData[i].fade)
                            rgba[3][1] = (int)((1.0f - t - step) * a);
                        v[5].x = v[6].x + v[7].x * (t + step);
                        v[5].y = v[6].y + v[7].y * (t + step);
                        v[5].z = v[6].z + v[7].z * (t + step);
                    }
                    v[5].w = 1.0f;
                    NuVec4MtxTransformVU0(&v[5], &v[5], view);
                    scale = 1.0f / v[5].w;
                    NuVec4ScaleXYZVU0(&v[5], &v[5], scale);
                    if (distance < NuLgtLaserData[i].taper) {
                        if (distance < 0.0f)
                            scale *= NuLgtLaserData[i].widthRatio;
                        else
                            scale += (scale * NuLgtLaserData[i].widthRatio - scale) *
                                     (NuLgtLaserData[i].taper - distance) / NuLgtLaserData[i].taper;
                    }
                    if (t < 1.0f - step * 1.5f && NuLgtLaserData[i].seed) {
                        jy = (LIGHT_RANDOM() & 255) - 128;
                        jx = side.x * jy * NuLgtLaserData[i].jitter * scale;
                        jy = side.y * jy * NuLgtLaserData[i].jitter * scale;
                    } else {
                        jx = jy = 0.0f;
                    }
                    delta.x = side.x * scale;
                    delta.y = side.y * scale;
                    v[0].x = v[5].x - delta.x + jx;
                    v[0].y = v[5].y - delta.y + jy;
                    v[2].x = v[5].x + delta.x + jx;
                    v[2].y = v[5].y + delta.y + jy;
                    v[0].z = v[5].z;
                    v[2].z = v[5].z;
                    if (!((v[0].x < GS_CENTRE - STRIP_CLIP_X && v[1].x < GS_CENTRE - STRIP_CLIP_X) ||
                          (v[0].x > GS_CENTRE + STRIP_CLIP_X && v[1].x > GS_CENTRE + STRIP_CLIP_X) ||
                          (v[0].y < GS_CENTRE - LASER_CLIP_Y && v[1].y < GS_CENTRE - LASER_CLIP_Y) ||
                          (v[0].y > GS_CENTRE + LASER_CLIP_Y && v[1].y > GS_CENTRE + LASER_CLIP_Y))) {
                        DRAW_PTR.u32 = vpDmaTag_CntEx(DRAW_PTR.voidptr, VIF_FLUSHE, VIF_DIRECT | 13);
                        *DRAW_PTR.u64++ = LASER_TAG | 4;
                        *DRAW_PTR.u64++ = LASER_REGS;
                        for (j = 0; j < 4; j++) {
                            *DRAW_PTR.f32++ = u[j];
                            *DRAW_PTR.f32++ = texV[j];
                            *DRAW_PTR.f32++ = 1.0f;
                            *DRAW_PTR.u32++ = 0;
                            end = 1 - (j & 1);
                            *DRAW_PTR.u32++ = rgba[0][end];
                            *DRAW_PTR.u32++ = rgba[1][end];
                            *DRAW_PTR.u32++ = rgba[2][end];
                            *DRAW_PTR.u32++ = rgba[3][end];
                            NuVecConvertToIntVU0(DRAW_PTR.ivec3, &v[j]);
                            DRAW_PTR.ivec3++;
                            *DRAW_PTR.u32++ = 0;
                        }
                        DRAW_PTR.voidptr = vpDmaTag_Close(DRAW_PTR.voidptr);
                    }
                    v[1].x = v[0].x;
                    v[1].y = v[0].y;
                    v[1].z = v[0].z;
                    v[3].x = v[2].x;
                    v[3].y = v[2].y;
                    v[3].z = v[2].z;
                    rgba[3][0] = rgba[3][1];
                    distance -= NuLgtLaserData[i].spacing;
                }
            }
        }
    }
    rndrstream_free = vpDmaTag_Next(DRAW_PTR.voidptr, NULL);
    NuLgtSeed = savedSeed;
    NuLgtLaserOldCnt = NuLgtLaserCnt;
    NuLgtLaserCnt = 0;
    NuScratchRelease();
}

/* Set up the world-space effects stream with an identity local matrix. */
#define SPRITE_VIEW() { \
    NuRndrSetLocalMtx(&numtx_identity, 2); \
    NuRndrStreamSetViewMtxScissorClip(rndrstream_fx); \
    NuRndrStreamSetLocalMtx(rndrstream_fx); \
    NuRndrStreamFxMPG(1); \
}

/* Prepare the VU strip template and the corresponding GIF tag for each batch. */
#define SPRITE_PACKET(batchTag, baseTag) { \
    (batchTag).half[0] = LASER_TAG; \
    (baseTag).half[0] = LASER_TAG | (1UL << 47); \
    (batchTag).half[1] = LASER_REGS; \
    (baseTag).half[1] = LASER_REGS; \
    FX_PTR.u32 = vpDmaTag_CntEx(FX_PTR.voidptr, VIF_FLUSHA, 0); \
    FX_PTR.dmatag[-1].mark = PS2_DMA_MARK_CLIPQUAD3D; \
    *FX_PTR.u32++ = VIF_TAG_BASE; \
    *FX_PTR.u32++ = (baseTag).words[0]; \
    *FX_PTR.u32++ = (baseTag).words[1]; \
    *FX_PTR.u32++ = (baseTag).words[2]; \
    *FX_PTR.u32++ = (baseTag).words[3]; \
}

/* Set the batch vertex count and open the interleaved colour upload. */
#define SPRITE_BATCH(tag, count) { \
    (tag).gif.NLOOP = (count); \
    *FX_PTR.u32++ = VIF_TAG_BATCH; \
    *FX_PTR.u32++ = (tag).words[0]; \
    *FX_PTR.u32++ = (tag).words[1]; \
    *FX_PTR.u32++ = (tag).words[2]; \
    *FX_PTR.u32++ = (tag).words[3]; \
    *FX_PTR.u32++ = VIF_SPRITE_COUNT; \
    *FX_PTR.u16++ = (count) * 3; \
    *FX_PTR.u16++ = 0; \
    *FX_PTR.u16++ = 0; \
    *FX_PTR.u16++ = 0; \
    *FX_PTR.u32++ = VIF_STCYCL_1_3; \
    *FX_PTR.u32++ = VIF_COLOURS(count); \
}

/* Complete the vertex with its ADC bit and fixed-point texture coordinates. */
#define SPRITE_UV(adc, u, v) { \
    *FX_PTR.u32++ = (adc); \
    *FX_PTR.u32++ = (u); \
    *FX_PTR.u32++ = (v); \
    FX_PTR.u32 += 2; \
}

#define TAIL_LEFT_X(s) ((s)->length * COS16((s)->angle) + (s)->halfWidth * SIN16((s)->angle))
#define TAIL_LEFT_Y(s) ((s)->halfWidth * COS16((s)->angle) - (s)->length * SIN16((s)->angle))
#define TAIL_RIGHT_X(s) ((s)->length * COS16((s)->angle) - (s)->halfWidth * SIN16((s)->angle))
#define TAIL_RIGHT_Y(s) ((s)->halfWidth * COS16((s)->angle) + (s)->length * SIN16((s)->angle))

/* Advance laser sprite lifetimes and batch camera-facing quads for VU drawing. */
void NuLgtLaserSprDraw(int paused)
{
    NUVEC4 right, up;
    LightGifTag batchTag, baseTag;
    short indices[SPRITE_COUNT];
    int i, j, count = 0, first, batch;
    LaserSprite *spr;
    float fade;

    right.x = 0.5f;
    right.y = 0.0f;
    right.z = 0.0f;
    right.w = 0.0f;
    NuVec4MtxTransformVU0(&right, &right, &global_camera.mtx);
    up.x = 0.0f;
    up.y = 0.5f;
    up.z = 0.0f;
    up.w = 0.0f;
    NuVec4MtxTransformVU0(&up, &up, &global_camera.mtx);
    for (i = 0; i < SPRITE_COUNT; i++) {
        if (NuLgtLaserSprData[i].life) {
            indices[count] = i;
            if (!paused && --NuLgtLaserSprData[i].life > 0) {
                fade = 1.0f - (float)NuLgtLaserSprData[i].life / NuLgtLaserSprData[i].duration;
                NuLgtLaserSprData[i].colour =
                    ((int)(((unsigned int)NuLgtLaserSprData[i].initialColour >> 24) * fade) << 24) +
                    (NuLgtLaserSprData[i].initialColour & 0xffffff);
            }
            count++;
        }
    }
    if (!count)
        return;
    count *= 4;
    NuRndrStreamLink(rndrstream_fx);
    NuRndrStreamSetMisc(rndrstream_fx);
    NuRndrStreamAddMtl(rndrstream_fx, NuLgtArcMtl);
    SPRITE_VIEW();
    SPRITE_PACKET(batchTag, baseTag);
    first = 0;
    while (count) {
        batch = count;
        if (batch > MAX_FX_VERTICES)
            batch = MAX_FX_VERTICES;
        batch &= VIF_QUAD_COUNT_MASK;
        SPRITE_BATCH(batchTag, batch);
        for (j = 0; j < batch; j += 4) {
            spr = &NuLgtLaserSprData[indices[(first + j) >> 2]];
            *FX_PTR.u32++ = spr->colour;
            *FX_PTR.u32++ = spr->colour;
            *FX_PTR.u32++ = spr->colour;
            *FX_PTR.u32++ = spr->colour;
        }
        *FX_PTR.u32++ = VIF_STCYCL_2_3;
        *FX_PTR.u32++ = VIF_VERTICES(batch);
        for (j = 0; j < batch; j += 4) {
            spr = &NuLgtLaserSprData[indices[(first + j) >> 2]];
            *FX_PTR.f32++ = spr->pos.x - right.x * TAIL_LEFT_X(spr) - up.x * TAIL_LEFT_Y(spr);
            *FX_PTR.f32++ = spr->pos.y - right.y * TAIL_LEFT_X(spr) - up.y * TAIL_LEFT_Y(spr);
            *FX_PTR.f32++ = spr->pos.z - right.z * TAIL_LEFT_X(spr) - up.z * TAIL_LEFT_Y(spr);
            SPRITE_UV(GS_ADC, 0, spr->row * SUBPIXEL);

            *FX_PTR.f32++ = spr->pos.x + right.x * (-spr->halfWidth * SIN16(spr->angle)) - up.x * (spr->halfWidth * COS16(spr->angle));
            *FX_PTR.f32++ = spr->pos.y + right.y * (-spr->halfWidth * SIN16(spr->angle)) - up.y * (spr->halfWidth * COS16(spr->angle));
            *FX_PTR.f32++ = spr->pos.z + right.z * (-spr->halfWidth * SIN16(spr->angle)) - up.z * (spr->halfWidth * COS16(spr->angle));
            SPRITE_UV(GS_ADC, LASER_SPRITE_WIDTH * SUBPIXEL, spr->row * SUBPIXEL);

            *FX_PTR.f32++ = spr->pos.x - right.x * TAIL_RIGHT_X(spr) + up.x * TAIL_RIGHT_Y(spr);
            *FX_PTR.f32++ = spr->pos.y - right.y * TAIL_RIGHT_X(spr) + up.y * TAIL_RIGHT_Y(spr);
            *FX_PTR.f32++ = spr->pos.z - right.z * TAIL_RIGHT_X(spr) + up.z * TAIL_RIGHT_Y(spr);
            SPRITE_UV(0, 0, (spr->row + LASER_SPRITE_HEIGHT) * SUBPIXEL);

            *FX_PTR.f32++ = spr->pos.x + right.x * (spr->halfWidth * SIN16(spr->angle)) + up.x * (spr->halfWidth * COS16(spr->angle));
            *FX_PTR.f32++ = spr->pos.y + right.y * (spr->halfWidth * SIN16(spr->angle)) + up.y * (spr->halfWidth * COS16(spr->angle));
            *FX_PTR.f32++ = spr->pos.z + right.z * (spr->halfWidth * SIN16(spr->angle)) + up.z * (spr->halfWidth * COS16(spr->angle));
            SPRITE_UV(0, LASER_SPRITE_WIDTH * SUBPIXEL, (spr->row + LASER_SPRITE_HEIGHT) * SUBPIXEL);
        }
        *FX_PTR.u32++ = VIF_STCYCL_1_1;
        *FX_PTR.u32++ = VIF_SPRITE_KICK;
        first += batch;
        count -= batch;
    }
    FX_PTR.voidptr = vpDmaTag_Close(FX_PTR.voidptr);
    NuRndrStreamFxMPG(0);
    rndrstream_free = vpDmaTag_Next(FX_PTR.voidptr, NULL);
}

/* Set the depth buffer and frame write masks on a supplied stream. */
static inline void WriteModeMask(RNDRSTREAM *rs, int tid, int format, int frameMask, int zMask)
{
    int addr;

    rs->ptr.u32 = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSH, VIF_DIRECT) - 1;
    rs->ptr.voidptr = vtBeginDirect(rs->ptr.voidptr, 0);
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 0, 0, 0, 1, GIF_AD);
    addr = NuTexGetTextAddr(tid);
    if (addr) {
        *rs->ptr.u64++ = (addr >> 5) | ((u_long)format << 24) | ((u_long)zMask << 32);
        *rs->ptr.u64++ = GS_ZBUF_1;
    }
    *rs->ptr.u64++ = (int)cur_rt.FBP | ((int)cur_rt.FBW << 16) |
                      ((int)cur_rt.PSM << 24) | ((u_long)frameMask << 32);
    *rs->ptr.u64++ = GS_FRAME_1;
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    rs->ptr.voidptr = vtCloseDirect(rs->ptr.voidptr);
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
}

/* Emit one textured two-corner flare sprite into the effects stream. */
#define FLARE_SPRITE(x0, y0, x1, y1, z, u0, u1, colour) { \
    DIRECT_BEGIN(FX_PTR, 0); \
    *FX_PTR.u64++ = GIF_REGS(6, GIF_SPRITE, 1); \
    *FX_PTR.u64++ = GIF_SPRITE_REGS; \
    *FX_PTR.u64++ = GIF_SPRITE; \
    *FX_PTR.u32++ = (colour); \
    *FX_PTR.f32++ = 1.0f; \
    *FX_PTR.f32++ = (u0); \
    *FX_PTR.f32++ = 0.0f; \
    *FX_PTR.u16++ = (int)(x0); \
    *FX_PTR.u16++ = (int)(y0); \
    *FX_PTR.u32++ = (z); \
    *FX_PTR.f32++ = (u1); \
    *FX_PTR.f32++ = 31.0f / 256.0f; \
    *FX_PTR.u16++ = (int)(x1); \
    *FX_PTR.u16++ = (int)(y1); \
    *FX_PTR.u32++ = (z); \
    DIRECT_END(FX_PTR); \
}

/* Capture the visible flare area and draw a fading stack of camera-facing strips. */
void NuLgtFlareDraw(int paused)
{
    NUVEC4 right, up, corners[4];
    LightGifTag batchTag, baseTag;
    NUMTX *view;
    LightFlare *flare;
    int i, j, count, first, batch, base, layer, upload, colour, alpha;
    float us, vs, du, dv, u0, v0, u1, v1, width, height;
    u_long xy;

    NuTexFlushTemp();
    NuTexAssignTempAddr(NuLgtHSurf[FX_FLARE]);
    us = 1.0f / (NuPower2(PS2_REZ_W) * 16.0f);
    vs = 1.0f / (NuPower2(PS2_REZ_H) * 16.0f);
    du = (PS2_REZ_W * 0.5f * SUBPIXEL - GS_CENTRE) / (NuPower2(PS2_REZ_W) * 16.0f);
    dv = (PS2_REZ_H * 0.5f * SUBPIXEL - GS_CENTRE) / (NuPower2(PS2_REZ_H) * 16.0f);
    view = NuCameraGetVPCSMtx();
    right.x = 0.5f;
    right.y = 0.0f;
    right.z = 0.0f;
    right.w = 0.0f;
    NuVec4MtxTransformVU0(&right, &right, &global_camera.mtx);
    up.x = 0.0f;
    up.y = -0.5f;
    up.z = 0.0f;
    up.w = 0.0f;
    NuVec4MtxTransformVU0(&up, &up, &global_camera.mtx);
    if (paused)
        NuLgtFlareCnt = NuLgtFlareOldCnt;
    if (!NuLgtFlareCnt) {
        NuLgtFlareOldCnt = 0;
        return;
    }
    NuRndrStreamLink(rndrstream_fx);
    NuRndrStreamSetMisc(rndrstream_fx);
    SPRITE_VIEW();
    for (i = 0; i < NuLgtFlareCnt; i++) {
        flare = &NuLgtFlareData[i];
        corners[0].x = flare->pos.x - right.x * flare->width - up.x * flare->height;
        corners[0].y = flare->pos.y - right.y * flare->width - up.y * flare->height;
        corners[0].z = flare->pos.z - right.z * flare->width - up.z * flare->height;
        corners[0].w = 1.0f;
        NuVec4MtxTransformVU0(&corners[0], &corners[0], view);
        if (!(corners[0].w > LASER_NEAR))
            continue;
        NuVec4ScaleXYZVU0(&corners[0], &corners[0], 1.0f / corners[0].w);
        corners[1].x = flare->pos.x + right.x * flare->width + up.x * flare->height;
        corners[1].y = flare->pos.y + right.y * flare->width + up.y * flare->height;
        corners[1].z = flare->pos.z + right.z * flare->width + up.z * flare->height;
        corners[1].w = 1.0f;
        NuVec4MtxTransformVU0(&corners[1], &corners[1], view);
        NuVec4ScaleXYZVU0(&corners[1], &corners[1], 1.0f / corners[1].w);
        if ((corners[0].x < GS_CENTRE - (PS2_REZ_W - 16) * 8.0f &&
             corners[1].x < GS_CENTRE - (PS2_REZ_W - 16) * 8.0f) ||
            (corners[0].x > GS_CENTRE + (PS2_REZ_W - 16) * 8.0f &&
             corners[1].x > GS_CENTRE + (PS2_REZ_W - 16) * 8.0f) ||
            (corners[0].y < GS_CENTRE - (PS2_REZ_H - 16) * 8.0f &&
             corners[1].y < GS_CENTRE - (PS2_REZ_H - 16) * 8.0f) ||
            (corners[0].y > GS_CENTRE + (PS2_REZ_H - 16) * 8.0f &&
             corners[1].y > GS_CENTRE + (PS2_REZ_H - 16) * 8.0f))
            continue;
        if (flare->centreColour) {
            NuRndrStreamAddMtl(rndrstream_fx, NuLgtArcMtl);
            AD_BEGIN(FX_PTR, 0);
            AD_WRITE(FX_PTR, GS_ALPHA_1, GS_ALPHA_ADD);
            GIF_END(FX_PTR);
            FLARE_SPRITE(corners[0].x, corners[0].y, corners[1].x, corners[1].y, (int)corners[0].z,
                         208.0f / 256.0f, 239.0f / 256.0f, flare->centreColour);
        }
        if (testflare & FLARE_CAPTURE) {
            NuRndrStreamAddMtl(rndrstream_fx, NuLightAddMat);
            NuRndrSetRTarget(rndrstream_fx, NuLgtHSurf[FX_FLARE]);
            AD_BEGIN(FX_PTR, 0);
            AD_WRITE(FX_PTR, GS_ALPHA_1, FLARE_ALPHA_CAPTURE);
            xy = ((2048 - (nurndr_pixel_width >> 1)) << 4) |
                 ((u_long)((2048 - (nurndr_pixel_height >> 1)) << 4) << 32);
            AD_WRITE(FX_PTR, GS_XYOFFSET_1, xy);
            GIF_END(FX_PTR);
            FLARE_SPRITE(corners[0].x - FLARE_CLEAR_MARGIN, corners[0].y - FLARE_CLEAR_MARGIN,
                         corners[1].x + FLARE_CLEAR_MARGIN, corners[1].y + FLARE_CLEAR_MARGIN,
                         GS_Z_MAX, 146.0f / 256.0f, 175.0f / 256.0f, 0x80000000);
            NuRndrStreamAddMtl(rndrstream_fx, NuLgtArcMtl);
            AD_BEGIN(FX_PTR, 0);
            AD_WRITE(FX_PTR, GS_ALPHA_1, FLARE_ALPHA_CAPTURE);
            GIF_END(FX_PTR);
            FLARE_SPRITE(corners[0].x, corners[0].y, corners[1].x, corners[1].y, (int)corners[0].z,
                         146.0f / 256.0f, 175.0f / 256.0f, GS_NEUTRAL);
        }
        if (testflare & FLARE_COMPOSITE) {
            NuRndrSetRTarget(rndrstream_fx, BACK_BUFFER);
            u0 = (corners[0].x * us + du) * FLARE_TEX_SCALE;
            v0 = (corners[0].y * vs + dv) * FLARE_TEX_SCALE;
            u1 = (corners[1].x * us + du) * FLARE_TEX_SCALE;
            v1 = (corners[1].y * vs + dv) * FLARE_TEX_SCALE;
            WriteModeMask(rndrstream_fx, DEPTH_BUFFER, 1, 0xff000000, 1);
            upload = txupload_on;
            txupload_on = 0;
            NuRndrStreamAddMtl(rndrstream_fx, NuLgtSurf[FX_FLARE]);
            txupload_on = upload;
            AD_BEGIN(FX_PTR, 0);
            AD_WRITE(FX_PTR, GS_ALPHA_1, GS_ALPHA_ADD);
            AD_WRITE(FX_PTR, GS_CLAMP_1, ((u_long)(PS2_REZ_W - 2) << 14) | 10 |
                     ((u_long)(PS2_REZ_H - 2) << 34));
            GIF_END(FX_PTR);
            count = FLARE_LAYERS * 4;
            SPRITE_PACKET(batchTag, baseTag);
            first = 0;
            while (count) {
                batch = FLARE_LAYERS * 4;
                SPRITE_BATCH(batchTag, batch);
                base = first & FLARE_LAYERS;
                for (j = 0; j < FLARE_LAYERS; j++) {
                    width = (FLARE_STEPS - j - base) / (float)FLARE_STEPS;
                    alpha = (int)(((unsigned int)flare->colour >> 24) * width);
                    colour = (alpha << 24) + (flare->colour & 0xffffff);
                    *FX_PTR.u32++ = colour;
                    *FX_PTR.u32++ = colour;
                    *FX_PTR.u32++ = colour;
                    *FX_PTR.u32++ = colour;
                }
                *FX_PTR.u32++ = VIF_STCYCL_2_3;
                *FX_PTR.u32++ = VIF_VERTICES(batch);
                for (j = 0; j < FLARE_LAYERS; j++) {
                    layer = j + base;
                    width = (flare->width * ((float)FLARE_STEPS - layer) + flare->endWidth * layer) /
                            (float)FLARE_STEPS;
                    height = (flare->height * ((float)FLARE_STEPS - layer) + flare->endHeight * layer) /
                             (float)FLARE_STEPS;
                    *FX_PTR.f32++ = flare->pos.x - right.x * width - up.x * height;
                    *FX_PTR.f32++ = flare->pos.y - right.y * width - up.y * height;
                    *FX_PTR.f32++ = flare->pos.z - right.z * width - up.z * height;
                    SPRITE_UV(GS_ADC, (int)u0, (int)v0);
                    *FX_PTR.f32++ = flare->pos.x + right.x * width - up.x * height;
                    *FX_PTR.f32++ = flare->pos.y + right.y * width - up.y * height;
                    *FX_PTR.f32++ = flare->pos.z + right.z * width - up.z * height;
                    SPRITE_UV(GS_ADC, (int)u1, (int)v0);
                    *FX_PTR.f32++ = flare->pos.x - right.x * width + up.x * height;
                    *FX_PTR.f32++ = flare->pos.y - right.y * width + up.y * height;
                    *FX_PTR.f32++ = flare->pos.z - right.z * width + up.z * height;
                    SPRITE_UV(0, (int)u0, (int)v1);
                    *FX_PTR.f32++ = flare->pos.x + right.x * width + up.x * height;
                    *FX_PTR.f32++ = flare->pos.y + right.y * width + up.y * height;
                    *FX_PTR.f32++ = flare->pos.z + right.z * width + up.z * height;
                    SPRITE_UV(0, (int)u1, (int)v1);
                }
                *FX_PTR.u32++ = VIF_STCYCL_1_1;
                *FX_PTR.u32++ = VIF_SPRITE_KICK;
                first += batch;
                count -= batch;
            }
            FX_PTR.voidptr = vpDmaTag_Close(FX_PTR.voidptr);
        }
        AD_BEGIN(FX_PTR, 0);
        xy = ((2048 - (nurndr_pixel_width >> 1)) << 4) |
             ((u_long)(((2048 - (nurndr_pixel_height >> 1)) << 4) + nurndr_half_offset) << 32);
        AD_WRITE(FX_PTR, GS_XYOFFSET_1, xy);
        GIF_END(FX_PTR);
    }
    NuRndrStreamFxMPG(0);
    rndrstream_free = vpDmaTag_Next(FX_PTR.voidptr, NULL);
    NuLgtFlareOldCnt = NuLgtFlareCnt;
    NuLgtFlareCnt = 0;
}

/* No light resources are released here. */
void NuLightClose(void)
{
}

/* Reserve the first free light. */
NULIGHT *NuLightCreate(void)
{
    int i;

    for (i = 0; i < LIGHT_COUNT; i++) {
        if (!lights[i].used) {
            lights[i].used = 1;
            return &lights[i].light;
        }
    }
    return NULL;
}

/* Release a light and black out any directional slots assigned to it. */
void NuLightDestroy(NULIGHT *light)
{
    LightSlot *slot = (LightSlot *)light;
    int i;

    slot->used = 0;
    for (i = 0; i < DIR_COUNT; i++) {
        if (assignment[i] == slot) {
            assignment[i] = NULL;
            lcols[i].r = lcols[i].g = lcols[i].b = 0.0f;
        }
    }
}

/* Return the public part of a light slot. */
NULIGHT *NuLightGetLight(int index)
{
    return &lights[index].light;
}

/* Expand the two UV limits into strip order. */
void NuLigthSetPolyHazeMat(NUMTL *mtl, float *u, float *v)
{
    NuLightHazePolymtl = mtl;
    NuLightHazePolyus[0] = u[0];
    NuLightHazePolyus[1] = u[1];
    NuLightHazePolyus[2] = u[0];
    NuLightHazePolyus[3] = u[1];
    NuLightHazePolyvs[0] = v[0];
    NuLightHazePolyvs[1] = v[0];
    NuLightHazePolyvs[2] = v[1];
    NuLightHazePolyvs[3] = v[1];
}

/* Set the fog range and colours for the N pass. */
void NuLightFog(float nearDist, float farDist, NUCOLOUR32 colour, int blur, NUCOLOUR32 haze)
{
    NuRndrFogNear = nearDist;
    NuRndrFogFar = farDist;
    NuRndrFogCol = colour;
    NuRndrFogBlur = blur << 24;
    HazeColour = haze;
    NuLgtFogDrawModeN = 1;
}

/* Set the fog range and colours for the G pass. */
void NuLightFogG(float nearDist, float farDist, NUCOLOUR32 colour, int blur, NUCOLOUR32 haze)
{
    NuRndrFogNear = nearDist;
    NuRndrFogFar = farDist;
    NuRndrFogCol = colour;
    NuRndrFogBlur = blur << 24;
    HazeColour = haze;
    NuLgtFogDrawModeN = 0;
}

/* Select the fog palette. */
void NuLightFogPal(NUCOLOUR32 *palette)
{
    NuLgtFogPal = palette;
}

/* Set the fog clear colour. */
void NuLightFogClear(NUCOLOUR32 colour)
{
    NuRndrFogClear = colour;
}

/* Set the arc texture and its UV bounds. */
void NuLgtSetArcMat(NUMTL *mtl, float u0, float v0, float u1, float v1)
{
    NuLgtArcMtl = mtl;
    NuLgtArcU0 = u0;
    NuLgtArcV0 = v0;
    NuLgtArcU1 = u1;
    NuLgtArcV1 = v1;
}

/* Queue a flare with equal horizontal and vertical sizes. */
void NuLgtFlare(NUVEC *pos, float size, float endSize, NUCOLOUR32 colour, NUCOLOUR32 centreColour)
{
    if (NuLgtFlareCnt < FLARE_COUNT) {
        NuLgtFlareData[NuLgtFlareCnt].pos = *pos;
        NuLgtFlareData[NuLgtFlareCnt].width = size;
        NuLgtFlareData[NuLgtFlareCnt].height = size;
        NuLgtFlareData[NuLgtFlareCnt].endWidth = endSize;
        NuLgtFlareData[NuLgtFlareCnt].endHeight = endSize;
        NuLgtFlareData[NuLgtFlareCnt].colour = colour;
        NuLgtFlareData[NuLgtFlareCnt].centreColour = centreColour;
        NuLgtFlareCnt++;
    }
}

/* Queue a flare with independent horizontal and vertical sizes. */
void NuLgtFlareXY(NUVEC *pos, float width, float height, float endWidth, float endHeight, NUCOLOUR32 colour, NUCOLOUR32 centreColour)
{
    if (NuLgtFlareCnt < FLARE_COUNT) {
        NuLgtFlareData[NuLgtFlareCnt].pos = *pos;
        NuLgtFlareData[NuLgtFlareCnt].width = width;
        NuLgtFlareData[NuLgtFlareCnt].height = height;
        NuLgtFlareData[NuLgtFlareCnt].endWidth = endWidth;
        NuLgtFlareData[NuLgtFlareCnt].endHeight = endHeight;
        NuLgtFlareData[NuLgtFlareCnt].colour = colour;
        NuLgtFlareData[NuLgtFlareCnt].centreColour = centreColour;
        NuLgtFlareCnt++;
    }
}

/* Start a sprite in the first slot whose lifetime has expired. */
void NuLgtLaserSprite(NUVEC *pos, float length, float width, int angle, NUCOLOUR32 colour, int life, int row)
{
    int i;

    for (i = 0; i < SPRITE_COUNT; i++) {
        LaserSprite *spr = &NuLgtLaserSprData[i];
        if (!spr->life) {
            spr->pos = *pos;
            spr->length = length;
            spr->halfWidth = width * 0.5f;
            spr->angle = angle;
            spr->colour = spr->initialColour = colour;
            spr->life = spr->duration = life;
            spr->row = 128 + row * SUBPIXEL;
            return;
        }
    }
}

/* Save the fog axes, transform the first axis and derive the angular palette offset. */
void NuLgtFogShadeAxis(NUVEC *axis, NUCOLOUR32 *colours, float *time, NUMTX *mtx)
{
    NuLgtTAxis.x = axis[0].x;
    NuLgtTAxis.y = axis[0].y;
    NuLgtTAxis.z = axis[0].z;
    NuVec4MtxInvTransformVU0(&NuLgtTAxis, &NuLgtTAxis, mtx);
    NuLgtFogAxis[3].x = NuLgtTAxis.x;
    NuLgtFogAxis[3].y = NuLgtTAxis.y;
    NuLgtFogAxis[3].z = NuLgtTAxis.z;
    NuLgtFogAxis[0] = axis[0];
    NuLgtFogAxis[1] = axis[1];
    NuLgtFogAxis[2] = axis[2];
    NuLgtFogColTab = colours;
    NuLgtFogMtx = mtx;
    NuLgtTime = *time;
    NuLgtUpTime = (NuAtan2DA(NuLgtFogAxis[2].z, -NuLgtFogAxis[2].x) - NU_HALF_TURN) & NU_ANGLE_MASK;
    NuLgtShadeFog = fogshade_enable;
}

/* Interpolate packed colour channels with truncation towards the starting colour. */
NUCOLOUR32 CrossFadeColour(NUCOLOUR32 from, NUCOLOUR32 to, float t)
{
    return BlendColour(from, to, t);
}

/* Queue a world position and dimensions for polygon haze. */
void NuLightAddHazePoly(NUVEC *pos, float width, float height)
{
    if (NuLightHazePolyCnt < HAZE_COUNT) {
        NuLgtPolyHazeData[NuLightHazePolyCnt].pos = *pos;
        NuLgtPolyHazeData[NuLightHazePolyCnt].width = width;
        NuLgtPolyHazeData[NuLightHazePolyCnt].height = height;
        NuLightHazePolyCnt++;
    }
}

/* Begin a callable DMA packet for two-corner sprites. */
void *NuLightSprDmaOpen(int count)
{
    return OpenSprites(count);
}

/* Begin a callable DMA packet for four-vertex strips. */
void *NuLightQuadDmaOpen(int count)
{
    void *start = NuLgtBuff.voidptr;

    NuLgtBuff.u32 = vpDmaTag_RetEx(NuLgtBuff.voidptr, VIF_FLUSHE, VIF_DIRECT) - 1;
    NuLgtBuff.voidptr = vtBeginDirect(NuLgtBuff.voidptr, 0);
    *NuLgtBuff.u64++ = GIF_REGS(10, GIF_STRIP, count);
    *NuLgtBuff.u32++ = GIF_QUAD_REGS;
    *NuLgtBuff.u32++ = GIF_ST_XYZ2;
    return start;
}

/* Close the direct transfer and backfill its DMA length. */
void NuLightSprDmaClose(void)
{
    CloseSprites();
}

/* Append a textured sprite to the effects packet. */
void NuLightSprMake(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                    NUCOLOUR32 colour, int z)
{
    PutSprite(x, y, w, h, u0, v0, u1, v1, colour, z);
}

/* Clear the current fog parameters. */
void NuLightReset(void)
{
    NuRndrFogNear = 0.0f;
    NuRndrFogFar = 0.0f;
    NuRndrFogCol = 0;
    NuRndrFogBlur = 0;
    NuRndrFogClear = 0;
}

/* Set the depth buffer and frame write masks on a supplied stream. */
void NuLigthSetModeMaskRS(RNDRSTREAM *rs, int tid, int format, int frameMask, int zMask)
{
    WriteModeMask(rs, tid, format, frameMask, zMask);
}

/* Emit a direct textured sprite on the current 3D stream. */
void NuLgtRectUV3di(int x, int y, int w, int h, float u0, float v0, float u1, float v1,
                    NUCOLOUR32 colour, int z)
{
    DrawTexturedRect(x, y, w, h, u0, v0, u1, v1, colour, z);
}

/* Write the two corners of an untextured rectangle. */
void NuLgtRect3di(int x, int y, int w, int h, int z)
{
    DrawPlainRect(x, y, w, h, z);
}

/* Start an untextured sprite with a constant colour. */
void NuLgtSetSpriteMode(NUCOLOUR32 colour)
{
    SpriteColour(colour);
}

/* Fade spots that were not refreshed this frame. */
void NuLgtCheckSpots(void)
{
    FadeSpots();
}

/* Advance the lighting effects' 16-bit random sequence. */
int NuLgtRand(void)
{
    return LIGHT_RANDOM();
}

