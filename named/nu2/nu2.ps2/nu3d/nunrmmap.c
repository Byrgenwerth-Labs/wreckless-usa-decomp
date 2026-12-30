#include "ps2txtr.h"

#define SOURCE NU_FILE3D("nunrmmap")
#define NRM_SIZE 16
#define NRM_DEFAULT_COLOUR 0x7fdfa080
#define NRM_GIF_SPRITE 0xc003400000008001UL
#define NRM_GIF_PALETTE 0xb003400000008001UL
#define NRM_GIF_TRIANGLE 0x3002400000008003UL
#define NRM_GIF_TRIANGLE_REGS 0x512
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
static int thecolour = NRM_DEFAULT_COLOUR;
/* Both initial values survive in the executable at 0x3bf718 and 0x3bf71c. */
static short Kval = 1;
static int Kfilter = 2;
static int nrmmap_init = 0;
unsigned int temp_pal_addr = 0;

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
    int levels = NRM_SIZE;
    float max = 0.0f, here, right, below, dx, dy, inv;
    int x, y, index;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            index = *(src + y * width + x);
            here = (palette[index] & 255) / 255.0f;
            index = *(src + y * width + (x + 1) % width);
            right = (palette[index] & 255) / 255.0f;
            index = *(src + ((y + 1) % height) * width + x);
            below = (palette[index] & 255) / 255.0f;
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
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            index = *(src + y * width + x);
            here = (palette[index] & 255) / 255.0f;
            index = *(src + y * width + (x + 1) % width);
            right = (palette[index] & 255) / 255.0f;
            index = *(src + ((y + 1) % height) * width + x);
            below = (palette[index] & 255) / 255.0f;
            dx = (right - here) * inv;
            dy = (below - here) * inv;
            dx = (dx + 1.0f) * 0.5f * levels;
            dy = (dy + 1.0f) * 0.5f * levels;
            dx = NuFloor(dx);
            dy = NuFloor(dy);
            if (dx >= levels) dx = levels - 1.0f;
            if (dy >= levels) dy = levels - 1.0f;
            if (dx < 0.0f) dx = 0.0f;
            if (dy < 0.0f) dy = 0.0f;
            dst[y*width+x] = (((int)dy & 15) << 4) | ((int)dx & 15);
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
    NUMTX mtx, *view;
    offsetCorners(v);
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = VIF_FLUSHE;
    *rs->ptr.u32++ = VIF_UNPACK_V4_32(18, address);
    *rs->ptr.u64++ = NRM_GIF_SPRITE;
    *rs->ptr.u32++ = NRM_REGS;
    *rs->ptr.u32++ = NRM_AD;
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, NRM_TEXTURE);
    offset = 0.0f;
    *rs->ptr.f32++ = v[0].tc[0];
    *rs->ptr.f32++ = v[0].tc[1];
    *rs->ptr.f32++ = 1.0f;
    rs->ptr.f32++;
    *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[0];
    *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[1];
    *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[2];
    *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[3];
    *rs->ptr.u32++ = (int)(NuVpPixelWidth(offset) + v[0].pnt.x);
    *rs->ptr.u32++ = (int)(NuVpPixelHeight(offset) + v[0].pnt.y);
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    *rs->ptr.f32++ = v[1].tc[0];
    *rs->ptr.f32++ = v[1].tc[1];
    *rs->ptr.f32++ = 1.0f;
    rs->ptr.f32++;
    *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[0];
    *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[1];
    *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[2];
    *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[3];
    *rs->ptr.u32++ = (int)(NuVpPixelWidth(offset) + v[1].pnt.x);
    *rs->ptr.u32++ = (int)(NuVpPixelHeight(offset) + v[1].pnt.y);
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
    GS_WRITE(rs->ptr, NRM_PRMODE, NRM_RESTORE_BLEND);
    GS_WRITE(rs->ptr, GS_TEX0_1, NuTexGetTex0(mtl->tid, temp_pal));
    *rs->ptr.u64++ = NRM_GIF_TRIANGLE;
    *rs->ptr.u64++ = NRM_GIF_TRIANGLE_REGS;
    *rs->ptr.f32++ = v[0].tc[0];
    *rs->ptr.f32++ = v[0].tc[1];
    *rs->ptr.f32++ = 1.0f;
    rs->ptr.f32++;
    /* The original builds this translated identity on the stack, then emits the view matrix. */
    memset(&mtx, 0, sizeof(NUMTX));
    mtx._00 = 1.0f;
    mtx._11 = 1.0f;
    mtx._22 = 1.0f;
    mtx._33 = 1.0f;
    view = NuCameraGetViewMtx();
    mtx._30 = view->_30 * 1024.0f;
    mtx._32 = view->_32 * 1024.0f;
    *rs->ptr.mtx44++ = *view;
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
    case 1:
        break;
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

/* Build a fixed palette using a textured sprite and a smaller flat tint. */
void NuNormalMapFixedPaletteCallback(NUMTL *mtl, RNDRSTREAM *rs, int pass)
{
    static float uoff = 0.0f, voff = 0.0f;
    NUVTX_TLTC1 v[2] = {
        {{0, 0, 0}, 1, NRM_TINT, {0, 0}},
        {{255, 255, 0}, 1, NRM_TINT, {0.25f, 0.25f}}
    };
    int alpha;
    if (mtl->attrib.alpha)
        alpha = 1;
    else
        alpha = 0;
    offsetCorners(v);
    switch (pass) {
    case 1:
        break;
    case 2:
        NuRndrStreamAddMtl(rs, mtl->fx2.voidptr);
        setFrame(rs, 1);
        v[0].diffuse = NRM_TINT;
        v[1].diffuse = NRM_TINT;
        v[0].pnt.x = 0.0f;
        v[0].pnt.y = 0.0f;
        v[1].pnt.x = 255.0f;
        v[1].pnt.y = 255.0f;
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = VIF_FLUSHE;
        *rs->ptr.u32++ = NRM_DRAW;
        *rs->ptr.u64++ = NRM_GIF_PALETTE;
        *rs->ptr.u32++ = NRM_REGS;
        *rs->ptr.u32++ = NRM_AD;
        GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
        GS_WRITE(rs->ptr, NRM_PRMODE, NRM_TEXTURE);
        *rs->ptr.f32++ = v[0].tc[0] + uoff;
        *rs->ptr.f32++ = v[0].tc[1] + voff;
        *rs->ptr.f32++ = 1.0f;
        rs->ptr.f32++;
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[0];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[1];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[2];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[3];
        *rs->ptr.u32++ = (int)(NuVpPixelWidth(0.0f) + v[0].pnt.x);
        *rs->ptr.u32++ = (int)(NuVpPixelHeight(0.0f) + v[0].pnt.y);
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        *rs->ptr.f32++ = v[1].tc[0] + uoff;
        *rs->ptr.f32++ = v[1].tc[1] + voff;
        *rs->ptr.f32++ = 1.0f;
        rs->ptr.f32++;
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[0];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[1];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[2];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[3];
        *rs->ptr.u32++ = (int)(NuVpPixelWidth(0.0f) + v[1].pnt.x);
        *rs->ptr.u32++ = (int)(NuVpPixelHeight(0.0f) + v[1].pnt.y);
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
        GS_WRITE(rs->ptr, NRM_PRMODE, NRM_RESTORE_BLEND);
        GS_WRITE(rs->ptr, GS_TEX0_1, NuTexGetTex0(mtl->tid, temp_pal));
        rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);

        v[0].diffuse = thecolour;
        v[1].diffuse = thecolour;
        v[0].pnt.x = 0.0f;
        v[0].pnt.y = 0.0f;
        v[1].pnt.x = NRM_SIZE - 1;
        v[1].pnt.y = NRM_SIZE - 1;
        rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = VIF_FLUSHE;
        *rs->ptr.u32++ = NRM_DRAW;
        *rs->ptr.u64++ = NRM_GIF_PALETTE;
        *rs->ptr.u32++ = NRM_REGS;
        *rs->ptr.u32++ = NRM_AD;
        GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
        GS_WRITE(rs->ptr, NRM_PRMODE, NRM_FLAT);
        *rs->ptr.f32++ = v[0].tc[0] + uoff;
        *rs->ptr.f32++ = v[0].tc[1] + voff;
        *rs->ptr.f32++ = 1.0f;
        rs->ptr.f32++;
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[0];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[1];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[2];
        *rs->ptr.u32++ = ((unsigned char *)&v[0].diffuse)[3];
        *rs->ptr.u32++ = (int)(NuVpPixelWidth(0.0f) + v[0].pnt.x);
        *rs->ptr.u32++ = (int)(NuVpPixelHeight(0.0f) + v[0].pnt.y);
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        *rs->ptr.f32++ = v[1].tc[0] + uoff;
        *rs->ptr.f32++ = v[1].tc[1] + voff;
        *rs->ptr.f32++ = 1.0f;
        rs->ptr.f32++;
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[0];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[1];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[2];
        *rs->ptr.u32++ = ((unsigned char *)&v[1].diffuse)[3];
        *rs->ptr.u32++ = (int)(NuVpPixelWidth(0.0f) + v[1].pnt.x);
        *rs->ptr.u32++ = (int)(NuVpPixelHeight(0.0f) + v[1].pnt.y);
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = 0;
        GS_WRITE(rs->ptr, GS_TEXFLUSH, 0);
        GS_WRITE(rs->ptr, NRM_PRMODE, NRM_RESTORE | GS_FIELD(alpha, 6));
        GS_WRITE(rs->ptr, GS_TEX0_1, NuTexGetTex0(mtl->tid, temp_pal));
        rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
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
