#ifndef NUMTLSTATE_H
#define NUMTLSTATE_H

#include "numtl.h"
#include "nutex.h"
#include "nudma.h"
#include "constants.h"

/* Our names for material update flags, effects and stream attributes.
 * Effect names are guesses based on the microprograms and callbacks. */
enum {
    NU_MTL_REINSERT = 1,
    NU_MTL_KEEP_VU_ATTR = 2,
    NU_MTL_KEEP_SORT_PRI = 4
};

enum {
    NU_MTL_FX_DEFAULT = 0x80,
    NU_MTL_FX_SPECULAR = 0x81,
    NU_MTL_FX_GLASS = 0x82,
    NU_MTL_FX_ENVIRONMENT = 0x83,
    NU_MTL_FX_WATER_SCREEN = 0x84,
    NU_MTL_FX_WATER = 0x85,
    NU_MTL_FX_WATER_UV = 0x86,
    NU_MTL_FX_BUMP = 0x87,
    NU_MTL_FX_FUR = 0x88,
    NU_MTL_FX_NORMAL = 0x8a,
    NU_MTL_FX_UV_SCALE = 0x8b,
    NU_MTL_FX_PATCH_SPHERE = 0x8c,
    NU_MTL_FX_NORMAL_FIXED = 0x8d
};

enum {
    NU_MTL_ATTR_TRICU = 0x3c,
    NU_MTL_ATTR_TRI = 0x3d,
    NU_MTL_ATTR_XFORMUV = 0x3e,
    NU_MTL_ATTR_ENV = 0x7c
};

enum {
    MTL_ALPHA_BLEND = 1, MTL_ALPHA_ADD, MTL_ALPHA_SUB,
    MTL_ALPHA_ADD_DST, MTL_ALPHA_FADE_DST, MTL_ALPHA_SCALE_DST,
    MTL_ALPHA_SCALE_SRC, MTL_ALPHA_COPY_SRC
};
enum { MTL_LIT = 0, MTL_XFORMUV = 1, MTL_TRICA = 3 };
enum { MTL_FX_OFF, MTL_FX_ENV };
#define MTL_CLAMP 1
#define MTL_WATER_SCALE 48.0f

/* Our names for GS codes and the material constants in VU memory. */
#define NU_GS_PRMODE 0x1b
#define NU_GS_ALPHA_1 0x42
#define NU_GS_TEST_1 0x47
#define NU_GS_Z_ALWAYS 1
#define NU_GS_Z_GEQUAL 2
#define NU_GS_TEST_ALWAYS 1
#define NU_GS_SUBPIXELS 16.0f
#define NU_GS_CENTER 32768.0f
#define NU_MTL_COLOUR_SCALE 128.0f
#define NU_MTL_VIF_FLUSHE 0x10000000
#define NU_MTL_VIF_STCYCL_1_1 0x01000101
#define NU_MTL_VIF_STROW 0x30000000
#define NU_MTL_VU_BASE 19
#define NU_MTL_ATTR_WORDS 13

/* GS ALPHA represents (A - B) * C + D. A, B and D select the source
 * (0), destination (1) or zero (2). Here C always selects source alpha (0). */
#define NU_MTL_ALPHA(a, b, c, d) ((a) | ((b) << 2) | ((c) << 4) | ((d) << 6))
#define NU_MTL_PRMODE(iip, tme, abe, fst) \
    (((u_long)(iip) << 3) | ((u_long)(tme) << 4) | ((u_long)(abe) << 6) | ((u_long)(fst) << 8))
#define NU_MTL_ZBUF(zbp, psm, mask) \
    ((zbp) | ((psm) << 24) | ((u_long)(mask) << 32))
#define NU_MTL_TEST(ate, atst, aref, afail, date, datm, zte, ztst) \
    ((u_long)(ate) | ((u_long)(atst) << 1) | ((u_long)(aref) << 4) | \
     ((u_long)(afail) << 12) | ((u_long)(date) << 14) | ((u_long)(datm) << 15) | \
     ((u_long)(zte) << 16) | ((u_long)(ztst) << 17))

extern int nuwater_rt, nuglass_rt;
void NuWaterRndrStreamCallback(NUMTL *mtl, RNDRSTREAM *stream, int event);
void NuNormalMapCallback(NUMTL *mtl, RNDRSTREAM *stream, int event);
void NuNormalMapFixedPaletteCallback(NUMTL *mtl, RNDRSTREAM *stream, int event);

/* Round a render target dimension up for the water texture. Our helper name. */
static inline int NuMtlTextureSize(int size)
{
    int power = 1;

    while (power < size)
        power <<= 1;
    return power;
}

#endif
