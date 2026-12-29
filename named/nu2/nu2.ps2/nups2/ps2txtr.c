#include "ps2txtr.h"

#define SOURCE "..\\nu2.ps2\\nups2\\ps2txtr.c"
#define TX_MIN_SIZE 8
#define TX_QUANT_BUFFER (512 * 512)
#define TX_MAX_TRANSFER 0x7d000
#define TX_HEADER_SIZE 144
#define TX_DIRECT_SIZE 32
#define TX_PAL_OVERHEAD 128
#define TX_PAL_TAIL 0x418
#define TX_PAL_MARK 3
#define TX_EIGHT_WIDTH 128
#define TX_BACK -1
#define TX_DEPTH -2
#define TX_FRONT -3

int nutex_force_quantisation = 0;
int nutex_force_overbrighten = 0;
static unsigned char *txbuff = NULL;
static int palcnt = 0;
static int palette[TX_CLUT8];
static short psmt4_col96off[] = {10,11,14,15,26,27,30,31,42,43,46,47,58,59,62,63};

/* Intern a reduced-precision pixel in the temporary 8-bit palette. */
static inline int paletteIndex(int colour)
{
    int i;
    for (i = 0; i < palcnt; i++)
        if (palette[i] == colour)
            return i;
    if (i >= TX_CLUT8)
        return -1;
    palette[i] = colour;
    palcnt++;
    return i;
}

/* Try to represent a direct colour texture with at most 256 distinct entries. */
static void QuantizeTexture(NUTEX *tex)
{
    unsigned char *src;
    unsigned char *rgba;
    int x, y, alpha, colour, index = -1, out = 0;
    if (!txbuff)
        txbuff = NuMemAllocFn(TX_QUANT_BUFFER, SOURCE, 409);
    palcnt = 0;
    switch (tex->type) {
    case NUTEX_RGB24:
    case NUTEX_RGBA32:
        break;
    default:
        NuDebugMsgProlog(SOURCE, 420)("Cannot quantise alpha textures");
        return;
    }

    src = tex->bits;
    rgba = (unsigned char *)&colour;
    for (y = 0; y < tex->height; y++) {
        for (x = 0; x < tex->width; x++) {
            switch (tex->type) {
            case NUTEX_RGB24:
                rgba[3] = TX_ALPHA;
                rgba[2] = *src++ & 0xf0;
                rgba[1] = *src++ & 0xf8;
                rgba[0] = *src++ & 0xf8;
                index = paletteIndex(colour);
                break;
            case NUTEX_RGBA32:
                alpha = (*src++ & 0xf0) * 255 / 240;
                rgba[3] = MIN(alpha, TX_ALPHA);
                rgba[2] = *src++ & 0xf0;
                rgba[1] = *src++ & 0xf8;
                rgba[0] = *src++ & 0xf0;
                index = paletteIndex(colour);
                break;
            }
            if (index == -1) {
                palcnt = 0;
                NuDebugMsgProlog(SOURCE, 450)("***********************************************");
                NuDebugMsgProlog(SOURCE, 451)("*********too many colours at (%d, %d)**********", x, y);
                NuDebugMsgProlog(SOURCE, 452)("***********************************************");
                return;
            }
            txbuff[out++] = index;
        }
    }
}

/* Set up the host-to-local image transfer registers. */
static inline void *beginImage(void *dst, int width, int height)
{
    VARIPTR p;
    p.voidptr = gsBeginGifPacket(dst, 0, 1, 0, 0, 0, 1, GIF_AD);
    GS_WRITE(p, GS_TRXPOS, 0);
    GS_WRITE(p, GS_TRXREG, width | GS_FIELD(height, 32));
    GS_WRITE(p, GS_TRXDIR, 0);
    return gsCloseGifPacket(p.voidptr);
}

/* Close a direct GIF transfer and its containing DMA tag. */
static inline void *endImage(void *dst)
{
    dst = gsCloseGifPacket(dst);
    dst = vtCloseDirect(dst);
    return vpDmaTag_Close(dst);
}

/* Start or continue an image on a new DMA tag. */
static inline void *imageChunk(void *dst, int width, int height, int first)
{
    VARIPTR p;
    p.voidptr = vpDmaTag_CntEx(dst, 0, VIF_DIRECT);
    p.voidptr = vtBeginDirect(p.u32-1, 0);
    if (first)
        p.voidptr = beginImage(p.voidptr, width, height);
    return gsBeginGifPacket(p.voidptr, 0, 1, 0, 0, GIF_IMAGE, 0);
}

/* Write one RGBA pixel in GS byte order. */
static inline unsigned char *writeRGBA(unsigned char *out, unsigned char *in)
{
    *out++ = in[3];
    *out++ = in[2];
    *out++ = in[1];
    *out++ = nutex_force_overbrighten ? in[0] : in[0] >> 1;
    return out;
}

/* Create the upload packet and GS storage description for the next mip level. */
static int GenTextureLoad(NUTEX *tex, PS2TEX_T *ps)
{
    int level = ps->levels;
    int width = tex->width, height = tex->height;
    int bytes, bpp, pairBytes, psm, tcc, texa, pageWidth, pageHeight, bw;
    int x, y, i, offset = 0, step, first = 1, odd, pixel;
    unsigned char *bits = tex->bits, *src, *out;
    sceDmaTag *tag = NULL;
    if (!width || !height)
        return 0;
    width >>= level;
    height >>= level;
    if (tex->mmcnt) {
        step = 1;
        for (i = 0; i < level; i++)
            offset += (tex->width >> i) * (tex->height >> i);
    } else {
        step = 1 << level;
    }
    switch (tex->type) {
    case NUTEX_PAL4:
        bits += offset >> 1;
        bytes = NU_ALIGN16(width * height / 2);
        psm = PSMT4;
        pairBytes = 1;
        bpp = 4;
        tcc = 1;
        texa = 0;
        pageWidth = pageHeight = 128;
        break;
    case NUTEX_PAL8:
        bits += offset;
        bytes = NU_ALIGN16(width * height);
        psm = PSMT8;
        pairBytes = 2;
        bpp = 8;
        tcc = 1;
        texa = 0;
        pageWidth = 128;
        pageHeight = 64;
        break;
    case NUTEX_RGB16:
    case NUTEX_RGBA16:
        bits += offset * 2;
        bytes = NU_ALIGN16(width * height * 2);
        psm = PSMCT16;
        pairBytes = 4;
        bpp = 16;
        tcc = 1;
        texa = 1;
        pageWidth = pageHeight = 64;
        break;
    case NUTEX_RGB24:
        bits += offset * 3;
        bytes = NU_ALIGN16(width * height * 3);
        psm = PSMCT24;
        pairBytes = 6;
        bpp = 32;
        tcc = 0;
        texa = 1;
        pageWidth = 64;
        pageHeight = 32;
        break;
    case NUTEX_RGBA32:
    case NUTEX_PAL4_S:
    case NUTEX_PAL8_S:
        bits += offset * 4;
        bytes = NU_ALIGN16(width * height * 4);
        psm = PSMCT32;
        pairBytes = 8;
        bpp = 32;
        tcc = 1;
        texa = 0;
        pageWidth = 64;
        pageHeight = 32;
        break;
    default:
        return 0;
    }
    if (width < TX_MIN_SIZE || height < TX_MIN_SIZE || ps->levels >= TX_LEVELS)
        return 0;
    bytes += TX_HEADER_SIZE;
    bytes += ((bytes + TX_MAX_TRANSFER - 1) / TX_MAX_TRANSFER) * TX_DIRECT_SIZE;
    bw = TX_ALIGN(width, pageWidth) / TX_ROW;
    ps->storage[level] = TX_ALIGN((bw * bpp * (MAX(height, pageHeight) * TX_ROW)) >> 3, TX_PAGE);
    ps->load[ps->levels] = NuMemAllocFn(bytes, SOURCE, 617);
    ps->packet_size[ps->levels] = bytes;
    if (!ps->load[ps->levels])
        return 0;
    ps->tbw[ps->levels] = bw;
    ps->tcc = tcc;
    ps->texa = texa;
    ps->psm = psm;
    out = ps->load[ps->levels];

    if (tex->mmcnt) {
        for (y = 0; y < height; y++) {
            if (!y || (out - (unsigned char *)tag >= TX_MAX_TRANSFER && !((unsigned int)out & NU_ALIGN_MASK))) {
                if (tag)
                    out = endImage(out);
                tag = (sceDmaTag *)out;
                out = imageChunk(out, width, height, first);
                first = 0;
            }
            src = bits + pairBytes * y * width / 2;
            for (x = 0; x < width; x += 2) {
                switch (tex->type) {
                case NUTEX_PAL4:
                    pixel = *src++;
                    *out++ = (pixel << 4) | (pixel >> 4);
                    break;
                case NUTEX_PAL4_S:
                case NUTEX_PAL8_S:
                    for (i = 0; i < 8; i++)
                        *out++ = *src++;
                    break;
                case NUTEX_PAL8:
                    *out++ = *src++;
                    *out++ = *src++;
                    break;
                case NUTEX_RGB16:
                case NUTEX_RGBA16:
                    for (i = 0; i < 4; i++)
                        *out++ = *src++;
                    break;
                case NUTEX_RGB24:
                    *out++ = src[2];
                    *out++ = src[1];
                    *out++ = src[0];
                    *out++ = src[5];
                    *out++ = src[4];
                    *out++ = src[3];
                    src += 6;
                    break;
                case NUTEX_RGBA32:
                    out = writeRGBA(out, src);
                    out = writeRGBA(out, src + 4);
                    src += 8;
                    break;
                }
            }
        }
    } else {
        for (y = 0; y < tex->height; y += step) {
            if (!y || (out - (unsigned char *)tag >= TX_MAX_TRANSFER && !((unsigned int)out & NU_ALIGN_MASK))) {
                if (tag)
                    out = endImage(out);
                tag = (sceDmaTag *)out;
                out = imageChunk(out, width, height, first);
                first = 0;
            }
            src = bits + pairBytes * y * tex->width / 2;
            odd = 0;
            for (x = 0; x < tex->width; x += step) {
                switch (tex->type) {
                case NUTEX_PAL4:
                    pixel = (src[x/2] >> (4 - (x & 1) * 4)) & 15;
                    if (odd)
                        *out++ |= pixel << 4;
                    else
                        *out = pixel;
                    odd = 1 - odd;
                    break;
                case NUTEX_PAL4_S:
                case NUTEX_PAL8_S:
                    for (i = 0; i < 4; i++)
                        *out++ = *src++;
                    break;
                case NUTEX_PAL8:
                    *out++ = *src;
                    src += step;
                    break;
                case NUTEX_RGB16:
                case NUTEX_RGBA16:
                    *out++ = src[0];
                    *out++ = src[1];
                    src += step * 2;
                    break;
                case NUTEX_RGB24:
                    *out++ = src[2];
                    *out++ = src[1];
                    *out++ = src[0];
                    src += step * 3;
                    break;
                case NUTEX_RGBA32:
                    out = writeRGBA(out, src);
                    src += step * 4;
                    break;
                }
            }
        }
    }
    endImage(out);
    tag->id = DMA_RET;

    /* Small mip levels share a GS page with a larger image. */
    if (level && psm == PSMT4 && width <= 32) {
        switch (width) {
        case 32: ps->storage[level] = 8; break;
        case 16: ps->storage[level] = 10; break;
        case 8: ps->storage[level] = psmt4_col96off[MAX(1, (height*2) >> 4)]; break;
        default: ps->blocks += ps->storage[level] >> 8; break;
        }
    } else if (level && psm == PSMT8 && (width == 32 || width == 16 || width == 8)) {
        ps->storage[level] = width == 32 ? 16 : width == 16 ? 20 : 21;
    } else if (level && (psm == PSMCT32 || psm == PSMCT24) && (width == 16 || width == 8)) {
        ps->storage[level] = width == 16 ? 16 : 20;
    } else {
        ps->blocks += ps->storage[level] >> 8;
    }
    ps->upload_psm = psm;
    ps->upload_width[level] = ps->tbw[level];
    if (tex->type == NUTEX_PAL4_S || tex->type == NUTEX_PAL8_S) {
        ps->tbw[level] = TX_ALIGN(tex->width * 2, TX_EIGHT_WIDTH) >> 6;
        ps->psm = tex->type == NUTEX_PAL4_S ? PSMT4 : PSMT8;
        ps->tw++;
        ps->th += tex->type == NUTEX_PAL4_S ? 2 : 1;
    }
    ps->levels++;
    return 1;
}

/* Swap the middle groups of eight colours in each 32-entry CLUT block. */
static inline int *copyCLUT(int *dst, int *src)
{
    int block, i;
    for (block = 0; block < 8; block++) {
        for (i = 0; i < 8; i++) {
            dst[i] = src[i];
            dst[i+8] = src[i+16];
            dst[i+16] = src[i+8];
            dst[i+24] = src[i+24];
        }
        src += 32;
        dst += 32;
    }
    return dst;
}

/* Build a callable palette upload for indexed textures. */
static int GenPaletteLoad(NUTEX *tex, PS2TEX_T *ps)
{
    int width, height, bytes, psm, size;
    VARIPTR p;
    int *src;
    switch (tex->type) {
    case NUTEX_PAL4:
    case NUTEX_PAL4_S:
        psm = PSMCT32;
        bytes = TX_CLUT4 * sizeof(int);
        width = 8;
        height = 2;
        break;
    case NUTEX_PAL8:
    case NUTEX_PAL8_S:
    case NUTEX_RT8:
    case NUTEX_RTT8:
    case NUTEX_RT8H:
    case NUTEX_RTT8H:
        psm = PSMCT32;
        bytes = TX_CLUT_BYTES;
        width = height = 16;
        break;
    default: return 0;
    }
    size = bytes + TX_PAL_OVERHEAD;
    ps->pal_storage = TX_PAGE;
    p.voidptr = ps->palette = NuMemAllocFn(size, SOURCE, 1031);
    if (!p.voidptr)
        return 0;
    ps->pal_size = size;
    ps->cpsm = psm;
    ps->cbw = (width + TX_ROW - 1) / TX_ROW;
    p.voidptr = vpDmaTag_RetEx(p.voidptr, 0, VIF_DIRECT);
    p.voidptr = vtBeginDirect(p.u32 - 1, 0);
    p.voidptr = beginImage(p.voidptr, width, height);
    p.voidptr = gsBeginGifPacket(p.voidptr, 0, 1, 0, 0, GIF_IMAGE, 0);
    src = tex->pal;
    switch (tex->type) {
    case NUTEX_PAL4:
    case NUTEX_PAL4_S:
        memcpy(p.voidptr, src, TX_CLUT4 * sizeof(int));
        p.u32 += TX_CLUT4;
        break;
    case NUTEX_PAL8:
    case NUTEX_PAL8_S:
    case NUTEX_RT8:
    case NUTEX_RTT8:
    case NUTEX_RT8H:
    case NUTEX_RTT8H:
        p.voidptr = copyCLUT(p.voidptr, src);
        break;
    }
    endImage(p.u8 + bytes);
    ps->blocks += ps->pal_storage >> 8;
    return 1;
}

/* Write texture, CLUT, alpha and mip-map state for a GS context. */
void *Ps2TxSetStateData(void *dst, PS2TEX_T *tex, PS2TEX_T *pal, char context)
{
    VARIPTR p;
    int cld = 0;
    unsigned int base;
    p.voidptr = dst;
    if (!pal)
        pal = tex;
    if (pal->cbw) {
        GS_WRITE(p, GS_TEXCLUT, pal->cbw);
        cld = context ? 4 : 2;
    }
    GS_WRITE(p, GS_TEXFLUSH, 1);
    base = tex->tbp[0];
    if (!base) {
        base = tex->base;
        if (!base)
            base = gs_botfree;
    }
    GS_WRITE(p, context ? GS_TEX0_2 : GS_TEX0_1,
        GS_TEX0(base, tex->tbw[0], tex->psm, tex->tw, tex->th, tex->tcc,
                tex->tfx, pal->cbp, pal->cpsm, cld));
    switch (tex->texa) {
    case 0: break;
    case 1: GS_WRITE(p, GS_TEXA, TX_ALPHA); break;
    case 2: GS_WRITE(p, GS_TEXA, GS_FIELD(TX_ALPHA, 32)); break;
    }
    if (tex->levels > 1) {
        GS_WRITE(p, context ? GS_MIPTBP1_2 : GS_MIPTBP1_1, GS_MIP(tex, 1));
        if (tex->levels > 4) {
            GS_WRITE(p, context ? GS_MIPTBP2_2 : GS_MIPTBP2_1, GS_MIP(tex, 4));
        }
    }
    return p.voidptr;
}

/* Begin a direct sequence of GS register writes. */
static inline void *beginRegisters(unsigned int *ptr)
{
    void *p = vtBeginDirect(ptr - 1, 0);
    return gsBeginGifPacket(p, 0, 1, 0, 0, 0, 1, GIF_AD);
}

/* Write the CLUT destination before calling the selected upload packet. */
void *NuPs2TxUploadPal(void *dst, PS2TEX_T *tex, int end)
{
    VARIPTR p;
    void *packet = tex->palette;
    if (tex->temp_palette)
        packet = tex->temp_palette;
    tex->top = end;
    p.voidptr = dst;
    if (packet) {
        end -= tex->pal_storage >> 8;
        tex->cbp = end;
        p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, VIF_DIRECT);
        p.voidptr = beginRegisters(p.u32);
        GS_WRITE(p, GS_TEXFLUSH, 1);
        GS_WRITE(p, GS_BITBLTBUF, GS_BITBLT(0, 0, tex->cbp, tex->cbw, tex->cpsm));
        p.voidptr = endImage(p.voidptr);
        p.voidptr = vpDmaTag_Call(p.voidptr, packet);
    }
    tex->bottom = end;
    return p.voidptr;
}

/* Return the exponent of the smallest power of two containing a dimension. */
static inline int dimensionPower(int value)
{
    int n = value, power = 0;
    while (n > 1) {
        n >>= 1;
        power++;
    }
    if (value & ((1 << power) - 1))
        power++;
    return power;
}

/* Bind the current back, front or depth surface as a texture. */
void *Ps2TxSetSurfaceStateData(void *dst, int surface)
{
    sceGsFrame frame;
    sceGsZbuf z;
    VARIPTR p;
    int base, psm, tcc, tw, th;
    p.voidptr = dst;
    switch (surface) {
    case TX_BACK:
        NuPs2GetCurrentBackBuffer(&frame);
        base = frame.FBP << 5;
        psm = PSMCT24;
        break;
    case TX_FRONT:
        NuPs2GetCurrentFrontBuffer(&frame);
        base = frame.FBP << 5;
        psm = frame.PSM;
        break;
    case TX_DEPTH:
        NuPs2GetCurrentZBuffer(&z);
        base = z.ZBP << 5;
        psm = z.PSM | PSMZ32;
        break;
    default: return dst;
    }
    switch (psm) {
    case PSMCT32: tcc = 1; break;
    case PSMCT24:
    default: tcc = 0; break;
    }
    tw = dimensionPower(PS2_REZ_W);
    th = dimensionPower(PS2_REZ_H);
    GS_WRITE(p, GS_TEXFLUSH, 1);
    GS_WRITE(p, GS_TEX0_1, GS_TEX0(base, PS2_REZ_W / TX_ROW, psm, tw, th, tcc, 0, 0, 0, 0));
    GS_WRITE(p, GS_TEXA, TX_ALPHA);
    return p.voidptr;
}

/* Set up the GS format, allocation and optional ramp palette for a render target. */
int NuPs2CreateRenderTarget(NUTEX *tex, PS2TEX_T *ps)
{
    int pal[TX_CLUT8];
    int i, size = 0, align = 0;
    memset(ps, 0, sizeof(*ps));
    ps->tw = dimensionPower(tex->width);
    ps->th = dimensionPower(tex->height);
    switch (tex->type) {
    case NUTEX_RT8:
    case NUTEX_RTT8:
        ps->psm = PSMT8;
        ps->tcc = 1;
        ps->texa = 0;
        ps->cpsm = PSMCT32;
        size = NU_ALIGN16(tex->width * tex->height * 2);
        align = TX_EIGHT_WIDTH;
        tex->pal = pal;
        for (i = TX_CLUT8-1; i >= 0; i--)
            pal[i] = i << 8;
        GenPaletteLoad(tex, ps);
        break;
    case NUTEX_RT8H:
    case NUTEX_RTT8H:
        ps->psm = PSMT8H;
        ps->tcc = 1;
        ps->texa = 0;
        ps->cpsm = PSMCT32;
        size = NU_ALIGN16(tex->width * tex->height * 2);
        align = TX_ROW;
        tex->pal = pal;
        for (i = TX_CLUT8-1; i >= 0; i--)
            pal[i] = i << 8;
        GenPaletteLoad(tex, ps);
        break;
    case NUTEX_RT16:
    case NUTEX_RTT16:
    case NUTEX_RZT16:
        ps->psm = PSMCT16;
        ps->tcc = 1;
        ps->texa = 2;
        size = NU_ALIGN16(tex->width * tex->height * 2);
        align = TX_ROW;
        break;
    case NUTEX_RT24:
    case NUTEX_RTT24:
    case NUTEX_RZT24:
        ps->psm = PSMCT24;
        ps->tcc = 0;
        ps->texa = 1;
        size = NU_ALIGN16(tex->width * tex->height * 4);
        align = TX_ROW;
        break;
    case NUTEX_RT32:
    case NUTEX_RTT32:
    case NUTEX_RZT32:
        ps->psm = PSMCT32;
        ps->tcc = 1;
        ps->texa = 0;
        size = NU_ALIGN16(tex->width * tex->height * 4);
        align = TX_ROW;
        break;
    default:
        NuErrorProlog(SOURCE, 1442)("unsupported rendertarget type");
    }
    switch (tex->type) {
    case NUTEX_RZT24: ps->psm = PSMZ24; break;
    case NUTEX_RZT32: ps->psm = PSMZ32; break;
    case NUTEX_RZT16: ps->psm = PSMZ16; break;
    }
    switch (tex->type) {
    case NUTEX_RT32:
    case NUTEX_RT24:
    case NUTEX_RT16:
        ps->tbp[0] = NuTexReserve(size);
        ps->tbw[0] = TX_ALIGN(tex->width, align) / TX_ROW;
        break;
    case NUTEX_RT8:
    case NUTEX_RTT8:
    case NUTEX_RT8H:
    case NUTEX_RTT8H:
    case NUTEX_RTT32:
    case NUTEX_RTT24:
    case NUTEX_RTT16:
    case NUTEX_RZT32:
    case NUTEX_RZT24:
    case NUTEX_RZT16:
        ps->tbp[0] = 0;
        ps->tbw[0] = TX_ALIGN(tex->width, align) / TX_ROW;
        break;
    default:
        NuErrorProlog(SOURCE, 1488)("unsupported rendertarget type");
    }
    ps->packet_size[0] = (size + TX_BLOCK - 1) / TX_BLOCK;
    return 1;
}

/* Replace the palette in a private copy of the upload packet for this stream. */
void NuPs2ChangeTexPalStreamTemp(PS2TEX_T *tex, int *colours)
{
    int *dst;
    int block, i;
    if (tex->palette) {
        tex->temp_palette = NuRndrStreamAlloc(tex->pal_size >> 4);
        memcpy(tex->temp_palette, tex->palette, TX_CLUT_HEADER);
        dst = (int *)tex->temp_palette;
        dst += TX_CLUT_HEADER / sizeof(int);
        if (tex->psm == PSMT4) {
            memcpy(dst, colours, TX_CLUT4 * sizeof(int));
        } else {
            memcpy((unsigned char *)tex->temp_palette + TX_PAL_TAIL,
                   (unsigned char *)tex->palette + TX_PAL_TAIL,
                   tex->pal_size - TX_CLUT_HEADER - TX_CLUT_BYTES);
            for (block = 0; block < 8; block++) {
                for (i = 0; i < 8; i++) {
                    dst[i] = colours[i];
                    dst[i+8] = colours[i+16];
                    dst[i+16] = colours[i+8];
                    dst[i+24] = colours[i+24];
                }
                colours += 32;
                dst += 32;
            }
        }
    }
}

/* Modulate a private copy of the 256 packed RGBA colours. */
void NuPs2TintTexPalStreamTemp(PS2TEX_T *tex, int tint)
{
    int r = tint & 255, g = (tint >> 8) & 255;
    int b = (tint >> 16) & 255, a = (unsigned int)tint >> 24;
    unsigned char *src, *out;
    int value, i;
    if (tex->palette) {
        tex->temp_palette = NuRndrStreamAlloc(tex->pal_size >> 4);
        memcpy(tex->temp_palette, tex->palette, TX_CLUT_HEADER);
        memcpy((unsigned char *)tex->temp_palette + TX_PAL_TAIL,
               (unsigned char *)tex->palette + TX_PAL_TAIL,
               tex->pal_size - TX_CLUT_HEADER - TX_CLUT_BYTES);
        src = (unsigned char *)tex->palette + TX_CLUT_HEADER;
        out = (unsigned char *)tex->temp_palette + TX_CLUT_HEADER;
        for (i = 0; i < TX_CLUT8 * 4; i += 4) {
            value = (src[i] * r) >> 7;
            if (value > 255)
                out[i] = 255;
            else
                out[i] = value;
            value = (src[i + 1] * g) >> 7;
            if (value > 255)
                out[i + 1] = 255;
            else
                out[i + 1] = value;
            value = (src[i + 2] * b) >> 7;
            if (value > 255)
                out[i + 2] = 255;
            else
                out[i + 2] = value;
            value = (src[i + 3] * a) >> 7;
            if (value > 255)
                out[i + 3] = 255;
            else
                out[i + 3] = value;
        }
    }
}


#define TX_POWER_WARN(d) "\r\n*********************************************\r\nTexture " d \
    " MUST be a power of two, not %d\r\n*********************************************"

/* Create an uploadable texture or dispatch a render target to its own allocator. */
int NuPs2TxCreate(NUTEX *tex, PS2TEX_T *ps)
{
    NUTEX indexed;
    int i;
    switch (tex->type) {
    case NUTEX_RGB16:
    case NUTEX_RGBA16:
    case NUTEX_RGB24:
    case NUTEX_RGBA32:
    case NUTEX_PAL4:
    case NUTEX_PAL8:
    case NUTEX_PAL4_S:
    case NUTEX_PAL8_S:
        break;
    case NUTEX_RT8:
    case NUTEX_RTT8:
    case NUTEX_RT8H:
    case NUTEX_RTT8H:
    case NUTEX_RT32:
    case NUTEX_RT24:
    case NUTEX_RT16:
    case NUTEX_RTT32:
    case NUTEX_RTT24:
    case NUTEX_RTT16:
    case NUTEX_RZT32:
    case NUTEX_RZT24:
    case NUTEX_RZT16:
        return NuPs2CreateRenderTarget(tex, ps);
    default:
        NuErrorProlog(SOURCE, 1644)("unsupported texture format");
        return 0;
    }
    memset(ps, 0, sizeof(*ps));
    palcnt = 0;
    if (nutex_force_quantisation)
        QuantizeTexture(tex);
    if (palcnt) {
        tex->type = NUTEX_PAL8;
        indexed = *tex;
        indexed.type = NUTEX_PAL8;
        indexed.bits = txbuff;
        indexed.pal = palette;
        tex = &indexed;
        NuDebugMsgProlog(SOURCE, 1663)("Quantized - %d colours", palcnt);
    }
    ps->tw = dimensionPower(tex->width);
    ps->th = dimensionPower(tex->height);
    if (tex->width && (1 << ps->tw) != tex->width)
        NuDebugMsgProlog(SOURCE, 1672)(TX_POWER_WARN("width"), tex->width);
    if (tex->height && (1 << ps->th) != tex->height)
        NuDebugMsgProlog(SOURCE, 1675)(TX_POWER_WARN("height"), tex->height);
    ps->blocks = 0;
    if (tex->bits) {
        GenTextureLoad(tex, ps);
        if (tex->mmcnt) {
            for (i = 1; i < tex->mmcnt; i++)
                GenTextureLoad(tex, ps);
        } else if (numtl_force_mipmap) {
            while (GenTextureLoad(tex, ps))
                ;
        }
    }
    GenPaletteLoad(tex, ps);
    switch (tex->type) {
    case NUTEX_PAL4_S:
        tex->width *= 2;
        tex->height *= 4;
        break;
    case NUTEX_PAL8_S:
        tex->width *= 2;
        tex->height *= 2;
        break;
    }
    return 1;
}

/* Assign GS addresses downwards and append calls for the required mip levels. */
void *NuPs2TxGenUpload(void *dst, PS2TEX_T *tex, int end, int first)
{
    VARIPTR p;
    int width, level, allocate = 1;
    p.voidptr = dst;
    tex->top = end;
    if (tex->palette) {
        end -= tex->pal_storage >> 8;
        tex->cbp = end;
        p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, VIF_DIRECT);
        p.dmatag[-1].mark = TX_PAL_MARK;
        p.voidptr = beginRegisters(p.u32);
        GS_WRITE(p, GS_TEXFLUSH, 1);
        GS_WRITE(p, GS_BITBLTBUF, GS_BITBLT(0, 0, tex->cbp, tex->cbw, tex->cpsm));
        p.voidptr = endImage(p.voidptr);
        p.voidptr = vpDmaTag_Call(p.voidptr, tex->temp_palette ? tex->temp_palette : tex->palette);
    }
    width = tex->tw;
    if (tex->upload_psm > PSMCT16)
        width--;
    for (level = 0; level < tex->levels; level++, width--) {
        if (tex->load[level]) {
            if (width >= 5 || allocate) {
                end -= tex->storage[level] >> 8;
                tex->tbp[level] = end;
                allocate = 0;
            } else {
                tex->tbp[level] = end + tex->storage[level];
            }
            if (tex->levels == 1 || level >= first) {
                p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, VIF_DIRECT);
                p.voidptr = beginRegisters(p.u32);
                GS_WRITE(p, GS_TEXFLUSH, 1);
                GS_WRITE(p, GS_BITBLTBUF, GS_BITBLT(tex->upload_width[level], tex->upload_psm,
                          tex->tbp[level], tex->upload_width[level], tex->upload_psm));
                p.voidptr = endImage(p.voidptr);
                p.voidptr = vpDmaTag_Call(p.voidptr, tex->load[level]);
            }
        }
    }
    tex->bottom = end;
    return p.voidptr;
}

/* Round a dimension up to a power of two and return its exponent. */
int Ps2TxValToPowerOfTwo(int value)
{
    int n = value;
    int power = 0;
    while (n > 1) {
        n >>= 1;
        power++;
    }
    if (value & ((1 << power) - 1))
        power++;
    return power;
}

/* Free the permanent mip and palette packets. */
int NuPs2TxDestroy(PS2TEX_T *tex)
{
    int i;
    for (i = 0; i < tex->levels; i++)
        NuMemFreeFn(tex->load[i], SOURCE, 335);
    if (tex->palette)
        NuMemFreeFn(tex->palette, SOURCE, 338);
    return 0;
}

/* Select the GS texture function. */
void Ps2TxSetTFXMode(PS2TEX_T *tex, int mode)
{
    tex->tfx = mode;
}

/* Replace the palette in the permanent packet. */
void NuPs2ChangeTexPal(PS2TEX_T *tex, int *colours)
{
    int *dst;
    int block, i;
    if (tex->palette) {
        dst = (int *)tex->palette;
        dst += TX_CLUT_HEADER / sizeof(int);
        if (tex->psm == PSMT4) {
            memcpy(dst, colours, TX_CLUT4 * sizeof(int));
        } else {
            for (block = 0; block < 8; block++) {
                for (i = 0; i < 8; i++) {
                    dst[i] = colours[i];
                    dst[i+8] = colours[i+16];
                    dst[i+16] = colours[i+8];
                    dst[i+24] = colours[i+24];
                }
                colours += 32;
                dst += 32;
            }
        }
    }
}

/* Compose TEX0 using an optional separate palette. */
unsigned long Ps2TxGetTex0(PS2TEX_T *tex, PS2TEX_T *pal)
{
    int cld = tex->palette ? 2 : 0;
    if (!pal)
        pal = tex;
    return GS_TEX0(tex->tbp[0], tex->tbw[0], tex->psm, tex->tw, tex->th, tex->tcc, 0,
                   pal->cbp, pal->cpsm, cld);
}

/* Report use of the disabled preload entry point. */
int GetTexturePreLoad(void)
{
    NuErrorProlog(SOURCE, 485)("dont call this");
    return 0;
}
