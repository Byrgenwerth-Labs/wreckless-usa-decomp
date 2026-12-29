#include "ps2txtr.h"

#define SOURCE NU_FILE3D("nunrmmap")
#define NRM_SIZE 16
#define NRM_TINT 0x7f7f7f7f
#define NRM_PAL_WIDTH 8
#define NRM_QUAD_BASE 0x1c0
#define NRM_DRAW 0x5000000c
#define NRM_REGS 0x512512ee
#define NRM_AD 0xeee
#define NRM_FRAME 0x4d
#define NRM_ALPHA 0x48
#define NRM_PRMODE 0x1b
#define NRM_BLEND 0x21001
#define NRM_TEXTURE 0x218
#define NRM_FLAT 0x208
#define NRM_RESTORE 0x18
#define NRM_RESTORE_BLEND 0x58

int temp_pal = 0;
static float env_u = 0.0f, env_v = 0.0f;
static int thecolour = 0x7fdfa080;
static short Kval = 1;
static int Kfilter = 2;
static int nrmmap_init = 0;
int temp_pal_addr = 0;

/* Swap the middle CLUT banks and reserve index zero. */
static void descrambleNormalTexture(NUTEX *tex)
{
    int count = tex->width * tex->height;
    unsigned char *bits = tex->bits;
    int i, index, base, offset, result;
    for (i = 0; i < count; i++) {
        index = bits[i];
        base = (index / 32) * 32;
        offset = index - base;
        switch (offset / 8) {
        case 0: index = base + offset; break;
        case 3: index = base + offset; break;
        case 1: index = base + offset + 8; break;
        case 2: index = base + offset - 8; break;
        default: NuErrorProlog(SOURCE, 92)("Invalid coordinate");
        }
        if (index < 0 || index > 255)
            NuErrorProlog(SOURCE, 96)("Invalid coordinate");
        result = (unsigned char)index;
        if (!result)
            result = 1;
        bits[i] = result;
    }
}

/* Compute scaled slopes from the first channel of the indexed height field. */
static int normalMapCreate(int width, int height, unsigned char *src, unsigned char *dst,
                           int *palette, float scale)
{
    float max = 0.0f, here, right, below, dx, dy, inv, levels;
    int x, y;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            here = (palette[src[y*width+x]] & 255) / 255.0f;
            right = (palette[src[y*width+(x+1)%width]] & 255) / 255.0f;
            below = (palette[src[((y+1)%height)*width+x]] & 255) / 255.0f;
            dx = right - here;
            dy = below - here;
            if (dx < 0.0f) dx = -dx;
            if (dy < 0.0f) dy = -dy;
            if (x < width-1 && y < height-1) {
                if (dx > max) max = dx;
                if (dy > max) max = dy;
            }
        }
    }
    inv = 1.0f / max;
    levels = NRM_SIZE;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            here = (palette[src[y*width+x]] & 255) / 255.0f;
            right = (palette[src[y*width+(x+1)%width]] & 255) / 255.0f;
            below = (palette[src[((y+1)%height)*width+x]] & 255) / 255.0f;
            dx = (right - here) * inv;
            dy = (below - here) * inv;
            dx = NuFloor((dx + 1.0f) * 0.5f * levels);
            dy = NuFloor((dy + 1.0f) * 0.5f * levels);
            if (dx >= levels) dx = levels - 1.0f;
            if (dy >= levels) dy = levels - 1.0f;
            if (dx < 0.0f) dx = 0.0f;
            if (dy < 0.0f) dy = 0.0f;
            dst[y*width+x] = ((int)dx & 15) | (((int)dy & 15) << 4);
        }
    }
    return 0;
}

/* Allocate an empty 8-bit texture with a full palette. */
static void create8(NUTEX *tex, int width, int height)
{
    tex->width = width;
    tex->height = height;
    tex->mmcnt = 0;
    tex->pal = NuMemAllocFn(TX_CLUT_BYTES, SOURCE, 284);
    tex->type = NUTEX_PAL8;
    tex->bits = NuMemAllocFn(tex->width * tex->height, SOURCE, 286);
    memset(tex->bits, 0, tex->width * tex->height);
    memset(tex->pal, 0, TX_CLUT_BYTES);
}

/* Emit a packed STQ, colour and screen position for a sprite corner. */
static inline void putCorner(RNDRSTREAM *rs, NUVTX_TLTC1 *v, float u, float t)
{
    unsigned char *colour = (unsigned char *)&v->diffuse;
    *rs->ptr.f32++ = u;
    *rs->ptr.f32++ = t;
    *rs->ptr.f32++ = 1.0f;
    rs->ptr.f32++;
    *rs->ptr.u32++ = colour[0];
    *rs->ptr.u32++ = colour[1];
    *rs->ptr.u32++ = colour[2];
    *rs->ptr.u32++ = colour[3];
    *rs->ptr.u32++ = (int)(NuVpPixelWidth(0.0f) + v->pnt.x);
    *rs->ptr.u32++ = (int)(NuVpPixelHeight(0.0f) + v->pnt.y);
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
}

/* Set the environment texture coordinates on both corners. */
static inline void offsetCorners(NUVTX_TLTC1 *v)
{
    v[0].tc[0] += env_u;
    v[0].tc[1] += env_v;
    v[1].tc[0] += env_u;
    v[1].tc[1] += env_v;
}

/* Queue a palette sprite and the view matrix for the normal-map microprogram. */
static void addQuadDraw(RNDRSTREAM *rs, int address, NUMTL *mtl, float offset)
{
    NUVTX_TLTC1 v[2] = {
        {{0, 0, 0}, 1, NRM_TINT, {0, 0}},
        {{255, 255, 0}, 1, NRM_TINT, {0.0625f, 0.0625f}}
    };
    offsetCorners(v);
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = VIF_FLUSHE;
    *rs->ptr.u32++ = VIF_UNPACK_V4_32(18, address);
    *rs->ptr.u64++ = 0xc003400000008001UL;
    *rs->ptr.u32++ = NRM_REGS;
    *rs->ptr.u32++ = NRM_AD;
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, NRM_TEXTURE);
    putCorner(rs, v, v[0].tc[0], v[0].tc[1]);
    putCorner(rs, v+1, v[1].tc[0], v[1].tc[1]);
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, NRM_RESTORE_BLEND);
    GS_WRITE(rs->ptr, GS_TEX0_1, NuTexGetTex0(mtl->tid, temp_pal));
    *rs->ptr.u64++ = 0x3002400000008003UL;
    *rs->ptr.u64++ = 0x512;
    *rs->ptr.f32++ = v[0].tc[0];
    *rs->ptr.f32++ = v[0].tc[1];
    *rs->ptr.f32++ = 1.0f;
    rs->ptr.f32++;
    *rs->ptr.mtx44++ = *NuCameraGetViewMtx();
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
}

/* Switch the GS frame to the CLUT area or restore the render frame. */
static inline void setFrame(RNDRSTREAM *rs, int palette)
{
    rs->ptr.voidptr = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSHA, VIF_DIRECT);
    rs->ptr.u32--;
    rs->ptr.voidptr = vtBeginDirect(rs->ptr.voidptr, 0);
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 1, 1, 0, 0, 0, 1, GIF_AD);
    *rs->ptr.frame = *NuRndrGetFrame();
    if (palette)
        rs->ptr.frame->FBP = temp_pal_addr >> 5;
    rs->ptr.frame->FBMSK = 0;
    rs->ptr.frame++;
    *rs->ptr.u64++ = NRM_FRAME;
    if (palette) {
        GS_WRITE(rs->ptr, NRM_ALPHA, NRM_BLEND);
    } else {
        GS_WRITE(rs->ptr, NRM_PRMODE, NRM_RESTORE);
    }
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    rs->ptr.voidptr = vtCloseDirect(rs->ptr.voidptr);
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
}

/* Draw the environment palette on pass two and restore the frame on pass three. */
void NuNormalMapCallback(NUMTL *mtl, RNDRSTREAM *rs, int pass)
{
    switch (pass) {
    case 2:
        NuRndrStreamAddMtl(rs, mtl->fx2.voidptr);
        setFrame(rs, 1);
        addQuadDraw(rs, NRM_QUAD_BASE, mtl, 0.0f);
        break;
    case 3:
        setFrame(rs, 0);
        break;
    }
}

/* Emit one sprite of the fixed palette and restore the texture binding. */
static inline void paletteSprite(RNDRSTREAM *rs, NUVTX_TLTC1 *v, NUMTL *mtl, int mode,
                                 int restore, float u, float t)
{
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = VIF_FLUSHE;
    *rs->ptr.u32++ = NRM_DRAW;
    *rs->ptr.u64++ = 0xb003400000008001UL;
    *rs->ptr.u32++ = NRM_REGS;
    *rs->ptr.u32++ = NRM_AD;
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, mode);
    putCorner(rs, v, v[0].tc[0] + u, v[0].tc[1] + t);
    putCorner(rs, v+1, v[1].tc[0] + u, v[1].tc[1] + t);
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, restore);
    GS_WRITE(rs->ptr, GS_TEX0_1, NuTexGetTex0(mtl->tid, temp_pal));
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
}

/* Build a fixed palette using a textured sprite and a smaller flat tint. */
void NuNormalMapFixedPaletteCallback(NUMTL *mtl, RNDRSTREAM *rs, int pass)
{
    static float uoff = 0.0f, voff = 0.0f;
    NUVTX_TLTC1 v[2] = {
        {{0, 0, 0}, 1, NRM_TINT, {0, 0}},
        {{255, 255, 0}, 1, NRM_TINT, {0.25f, 0.25f}}
    };
    int alpha;
    offsetCorners(v);
    alpha = mtl->attrib.alpha != 0;
    switch (pass) {
    case 2:
        NuRndrStreamAddMtl(rs, mtl->fx2.voidptr);
        setFrame(rs, 1);
        paletteSprite(rs, v, mtl, NRM_TEXTURE, NRM_RESTORE_BLEND, uoff, voff);
        v[1].pnt.x = v[1].pnt.y = NRM_SIZE-1;
        v[0].diffuse = v[1].diffuse = thecolour;
        rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
        paletteSprite(rs, v, mtl, NRM_FLAT, NRM_RESTORE | (alpha << 6), uoff, voff);
        break;
    case 3:
        setFrame(rs, 0);
        break;
    }
}

/* Create the temporary texture and reserve its palette in GS memory. */
void NuNormalMapInit(void)
{
    NUTEX tex, *source;
    PS2TEX_T *native;
    if (!nrmmap_init) {
        if (!temp_pal) {
            create8(&tex, NRM_PAL_WIDTH, NRM_PAL_WIDTH);
            temp_pal = NuTexCreate(&tex);
            if (tex.bits)
                NuMemFreeFn(tex.bits, SOURCE, 295);
            if (tex.pal)
                NuMemFreeFn(tex.pal, SOURCE, 297);
            tex.bits = NULL;
            tex.pal = NULL;
            NuTexGetPointers(temp_pal, &source, &native);
            temp_pal_addr = native->cbp = NuTexReserve(TX_CLUT_BYTES);
        }
        nrmmap_init = 1;
    } else {
        NuErrorProlog(SOURCE, 830)("NuNormalMapInit called without closing first");
    }
}

/* Destroy the palette texture and clear the initialisation flag. */
void NuNormalMapClose(void)
{
    if (nrmmap_init) {
        if (temp_pal) {
            NuTexDestroy(temp_pal);
            temp_pal = 0;
        }
        nrmmap_init = 0;
    } else {
        NuDebugMsgProlog(SOURCE, 846)("NuNormalMapClose called without Initialisation");
    }
}

/* Set the environment sampling offset. */
void NuNormalMapSetEnvUV(float u, float v)
{
    env_u = u;
    env_v = v;
}

/* Replace an indexed height texture with normal indices and a blank mip level. */
void NuNormalMapCreate(NUTEX *tex)
{
    int width = tex->width, height = tex->height;
    int size = width * height;
    unsigned char *bits = NuMemAllocFn(size + size/4, SOURCE, 253);
    normalMapCreate(width, height, tex->bits, bits, tex->pal, 8.0f);
    memset(bits + size, 0, size/4);
    NuMemFreeFn(tex->bits, SOURCE, 262);
    tex->bits = bits;
    descrambleNormalTexture(tex);
    tex->type = NUTEX_PAL8;
    tex->mmcnt = 2;
}
