#include "glutils.h"

#define RAW_BUFFER_SIZE 0x80000
#define RAW_GREEN_KEY 0x03e0
#define RAW_ALPHA_BIT 0x8000
#define RAW_RGB555_MAX 31
#define RAW_UNIT_ALPHA 128
#define RAW_SHARPEN_GAIN 200
#define RAW_SHARPEN_TOP_LEFT 48
#define RAW_SHARPEN_LIMIT 32
#define RAW_FIT_PASSES 128
#define RAW_FIT_LIMIT 300
#define RAW_ALPHA_STEP 16
#define RAW_ALPHA_RETRY_STEP 8
#define RAW_MIN_ALPHA 64
#define RAW_COLOUR_ERROR_LIMIT 64
#define RAW_FIRST_COLOUR_PASS 65
#define RAW_LAST_COLOUR_PASS 99

static int balls_up = 0;
static char *ballsbase;

/* Ensures the scratch buffer for loading .raw textures is allocated, warning if
 * it has to be allocated on the fly (or erroring if .raw loading is disabled). */
void BallsInitWarn(void)
{
    if (balls_up) {
        NuErrorProlog("..\\nu2.ps2\\gamelib\\glutils.c", 60)(
            "You have attempted to load a .raw file - this feature has been disabled");
    }
    if (ballsbase == NULL) {
        ballsbase = NuMemAllocFn(RAW_BUFFER_SIZE, "..\\nu2.ps2\\gamelib\\glutils.c", 63);
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 64)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 65)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 66)(
            "+ I've just nicked 256K off you 'cos you're using .raw files");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 67)(
            "+ You can avoid this by;");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 68)(
            "+ 1. Convert your .raws to .pnt files");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 69)(
            "+ 2. Call SetBalls and tell it where it can temporarily get the memory from");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 70)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 71)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 72)(
            "+ Remember - that's 256K you wont be seing again unless you heed this warning!");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 73)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
        NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\glutils.c", 74)(
            "+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+");
    }
}

/* Loads a 256x256 16-bit big-endian RGB555 .raw texture, expands it to 32-bit
 * colour with the green key mapped to black, and builds an alpha-blended
 * material for it. */
NUMTL *CreateAlphaBlendTexture256(char *filename, int uvmode, int alpha)
{
    NUTEX tex;
    NUMTL *mtl;
    void *buf;
    unsigned short *src;
    unsigned int *dst;
    int i;

    BallsInitWarn();
    buf = ballsbase;
    NuFileLoadBuffer(filename, buf, 0x7fffffff);

    tex.type = NUTEX_RGBA32;
    tex.width = 256;
    tex.height = 256;
    tex.mmcnt = 0;
    tex.bits = buf;

    dst = (unsigned int *)buf + 256 * 256;
    src = (unsigned short *)buf + 256 * 256;
    for (i = 0; i < 256 * 256; i++) {
        unsigned short raw, pixel;
        int swapped;
        unsigned int rgba;

        raw = *--src;
        swapped = (raw >> 8) | ((raw & 0xff) << 8);
        dst--;

        if (swapped == RAW_GREEN_KEY) {
            swapped = 0;
        } else {
            swapped |= RAW_ALPHA_BIT;
        }

        rgba = (unsigned int)(((swapped & RAW_RGB555_MAX) * 255) / RAW_RGB555_MAX) << 24;
        pixel = swapped;
        rgba |= ((((pixel >> 5) & RAW_RGB555_MAX) * 255) / RAW_RGB555_MAX) << 16;
        rgba |= ((((pixel >> 10) & RAW_RGB555_MAX) * 255) / RAW_RGB555_MAX) << 8;
        rgba |= RAW_UNIT_ALPHA;
        *dst = rgba;
    }

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = 1;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
        mtl->attrib.shade = 0;
    }
    mtl->attrib.utc = 1;
    mtl->attrib.vtc = 1;
    mtl->tid = NuTexCreate(&tex);
    mtl->attrib.afail = 1;
    mtl->sort_pri = 256;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a 256x256 32-bit .raw texture, reverses each pixel's byte order, and
 * builds an alpha-blended material with the requested z-mode and sort priority. */
NUMTL *CreateAlphaBlendTexture256_32(char *filename, int uvmode, int alpha, int sort_pri, int zmode)
{
    NUTEX tex;
    NUMTL *mtl;
    char *pixels;
    int i;

    BallsInitWarn();
    pixels = ballsbase;
    NuFileLoadBuffer(filename, pixels, 256 * 256 * 4);

    for (i = 0; i < 256 * 256 * 4; i += 4) {
        char c0 = pixels[i];
        char c1 = pixels[i + 1];
        char c2 = pixels[i + 2];
        char c3 = pixels[i + 3];

        pixels[i] = c3;
        pixels[i + 1] = c2;
        pixels[i + 2] = c1;
        pixels[i + 3] = c0;
    }

    tex.type = NUTEX_RGBA32;
    tex.width = 256;
    tex.height = 256;
    tex.mmcnt = 1;
    tex.bits = pixels;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreate(&tex);
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a 64x64 32-bit .raw texture, reverses each pixel's byte order, and
 * builds an alpha-blended material with the requested sort priority. */
NUMTL *CreateAlphaBlendTexture64(char *filename, int uvmode, int alpha, int sort_pri)
{
    NUTEX tex;
    NUMTL *mtl;
    char *pixels;
    int i;

    BallsInitWarn();
    pixels = ballsbase;
    NuFileLoadBuffer(filename, pixels, 64 * 64 * 4);

    for (i = 0; i < 64 * 64 * 4; i += 4) {
        char c0 = pixels[i];
        char c1 = pixels[i + 1];
        char c2 = pixels[i + 2];
        char c3 = pixels[i + 3];

        pixels[i] = c3;
        pixels[i + 1] = c2;
        pixels[i + 2] = c1;
        pixels[i + 3] = c0;
    }

    tex.type = NUTEX_RGBA32;
    tex.width = 64;
    tex.height = 64;
    tex.mmcnt = 0;
    tex.bits = pixels;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = 1;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreate(&tex);
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a 2x-resolution 32-bit .raw texture, sharpens 2x2 blocks, and (on the
 * first call) iteratively solves overbrightened RGBA pixels to approximate the
 * high-res subpixels under bilinear filtering before creating a material. */
NUMTL *CreateAlphaBlendTexturewhHigh_32(char *filename, int uvmode, int alpha, int sort_pri, int zmode, int width, int height)
{
    static int highstate;
    NUTEX tex;
    NUMTL *mtl;
    unsigned char *dst;
    unsigned char *tmp;
    unsigned char *src;
    int i;
    int old_overbrighten;
    int x, y;
    int src_off, best_off;
    int r, g, b, a;
    int worst_error, diff;
    int base_r, base_g, base_b;
    int target_sum, est_sum;
    int target, estimate;

    BallsInitWarn();
    dst = (unsigned char *)ballsbase;
    if (highstate == 0) {
        tmp = dst + 0x10000;
    } else {
        tmp = dst;
    }
    src = dst + 0x20000;
    NuFileLoadBuffer(filename, src, 0x40000);

    for (i = 0; i < width * height * 4; i += 4) {
        src_off = (i & ((width - 1) * 4)) * 2 + (i / (width * 4)) * width * 16;
        r = src[src_off + 2];
        g = src[src_off + 1];
        b = src[src_off];

        /* The original compares squared RGB distance to the right with
         * absolute brightness change below. It discards the comparison
         * and copies the top left sample to both buffers. */
        a = RAW_UNIT_ALPHA;
        dst[i + 3] = b;
        dst[i] = a;
        dst[i + 1] = r;
        dst[i + 2] = g;
        tmp[i + 3] = b;
        tmp[i] = a;
        tmp[i + 1] = r;
        tmp[i + 2] = g;
        CheckRandomTable();
    }

    /* Sharpen each sample relative to the mean of its 2 by 2 block. */
    for (i = 0; i < width * height * 4; i += 4) {
        src_off = (i & ((width - 1) * 4)) * 2 + (i / (width * 4)) * width * 16;

        base_r = src[src_off + 2];
        base_r += src[src_off + 6];
        base_r += src[src_off + width * 8 + 2];
        base_r += src[src_off + width * 8 + 6];
        base_r /= 4;

        base_g = src[src_off + 1];
        base_g += src[src_off + 5];
        base_g += src[src_off + width * 8 + 1];
        base_g += src[src_off + width * 8 + 5];
        base_g /= 4;

        base_b = src[src_off];
        base_b += src[src_off + 4];
        base_b += src[src_off + width * 8];
        base_b += src[src_off + width * 8 + 4];
        base_b /= 4;

        r = ((src[src_off + 2] - base_r) * RAW_SHARPEN_GAIN) >> 7;
        g = ((src[src_off + 1] - base_g) * RAW_SHARPEN_GAIN) >> 7;
        b = ((src[src_off] - base_b) * RAW_SHARPEN_GAIN) >> 7;
        if (abs(r) > RAW_SHARPEN_TOP_LEFT || abs(g) > RAW_SHARPEN_TOP_LEFT || abs(b) > RAW_SHARPEN_TOP_LEFT) {
            r += base_r;
            g += base_g;
            b += base_b;
            if (b > 255) {
                b = 255;
            }
            if (r > 255) {
                r = 255;
            }
            if (g > 255) {
                g = 255;
            }
            if (r < 0) {
                r = 0;
            }
            if (g < 0) {
                g = 0;
            }
            if (b < 0) {
                b = 0;
            }
            src[src_off + 2] = r;
            src[src_off + 1] = g;
            src[src_off] = b;
        }

        r = ((src[src_off + 6] - base_r) * RAW_SHARPEN_GAIN) >> 7;
        g = ((src[src_off + 5] - base_g) * RAW_SHARPEN_GAIN) >> 7;
        b = ((src[src_off + 4] - base_b) * RAW_SHARPEN_GAIN) >> 7;
        if (abs(r) > RAW_SHARPEN_LIMIT || abs(g) > RAW_SHARPEN_LIMIT || abs(b) > RAW_SHARPEN_LIMIT) {
            r += base_r;
            g += base_g;
            b += base_b;
            if (b > 255) {
                b = 255;
            }
            if (r > 255) {
                r = 255;
            }
            if (g > 255) {
                g = 255;
            }
            if (r < 0) {
                r = 0;
            }
            if (g < 0) {
                g = 0;
            }
            if (b < 0) {
                b = 0;
            }
            src[src_off + 4] = b;
            src[src_off + 6] = r;
            src[src_off + 5] = g;
        }

        r = ((src[src_off + width * 8 + 2] - base_r) * RAW_SHARPEN_GAIN) >> 7;
        g = ((src[src_off + width * 8 + 1] - base_g) * RAW_SHARPEN_GAIN) >> 7;
        b = ((src[src_off + width * 8] - base_b) * RAW_SHARPEN_GAIN) >> 7;
        if (abs(r) > RAW_SHARPEN_LIMIT || abs(g) > RAW_SHARPEN_LIMIT || abs(b) > RAW_SHARPEN_LIMIT) {
            r += base_r;
            g += base_g;
            b += base_b;
            if (g > 255) {
                g = 255;
            }
            if (r > 255) {
                r = 255;
            }
            if (b > 255) {
                b = 255;
            }
            if (r < 0) {
                r = 0;
            }
            if (g < 0) {
                g = 0;
            }
            if (b < 0) {
                b = 0;
            }
            src[src_off + width * 8 + 2] = r;
            src[src_off + width * 8] = b;
            src[src_off + width * 8 + 1] = g;
        }

        r = ((src[src_off + width * 8 + 6] - base_r) * RAW_SHARPEN_GAIN) >> 7;
        g = ((src[src_off + width * 8 + 5] - base_g) * RAW_SHARPEN_GAIN) >> 7;
        b = ((src[src_off + width * 8 + 4] - base_b) * RAW_SHARPEN_GAIN) >> 7;
        if (abs(r) > RAW_SHARPEN_LIMIT || abs(g) > RAW_SHARPEN_LIMIT || abs(b) > RAW_SHARPEN_LIMIT) {
            r += base_r;
            g += base_g;
            b += base_b;
            if (g > 255) {
                g = 255;
            }
            if (r > 255) {
                r = 255;
            }
            if (b > 255) {
                b = 255;
            }
            if (r < 0) {
                r = 0;
            }
            if (g < 0) {
                g = 0;
            }
            if (b < 0) {
                b = 0;
            }
            src[src_off + width * 8 + 6] = r;
            src[src_off + width * 8 + 4] = b;
            src[src_off + width * 8 + 5] = g;
        }
    }

    if (highstate == 0) {
        /* Adjust alpha using the largest error at the three interpolated samples. */
        for (i = 0; i < RAW_FIT_PASSES; i++) {
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    src_off = x * 8 + y * width * 16;
                    a = dst[(x + y * width) * 4];
                    base_r = (dst[(x + y * width) * 4 + 1] * a) >> 7;
                    base_g = (dst[(x + y * width) * 4 + 2] * a) >> 7;
                    base_b = (dst[(x + y * width) * 4 + 3] * a) >> 7;
                    best_off = src_off + 4;

                    r = src[src_off + 6];
                    g = src[src_off + 5];
                    b = src[src_off + 4];
                    target_sum = (r + g + b) * 2;
                    r = base_r + ((dst[((x + 1) % width + y * width) * 4 + 1] * a) >> 7);
                    g = base_g + ((dst[((x + 1) % width + y * width) * 4 + 2] * a) >> 7);
                    b = base_b + ((dst[((x + 1) % width + y * width) * 4 + 3] * a) >> 7);
                    est_sum = r + g + b;
                    worst_error = est_sum - target_sum;

                    r = src[src_off + width * 8 + 2];
                    g = src[src_off + width * 8 + 1];
                    b = src[src_off + width * 8];
                    target = (r + g + b) * 2;
                    r = base_r + ((dst[(x + ((y + 1) % height) * width) * 4 + 1] * a) >> 7);
                    g = base_g + ((dst[(x + ((y + 1) % height) * width) * 4 + 2] * a) >> 7);
                    b = base_b + ((dst[(x + ((y + 1) % height) * width) * 4 + 3] * a) >> 7);
                    estimate = r + g + b;
                    diff = estimate - target;
                    if (abs(diff) > abs(worst_error)) {
                        best_off = src_off + width * 8;
                        est_sum = estimate;
                        target_sum = target;
                        worst_error = diff;
                    }

                    r = src[src_off + width * 8 + 6];
                    g = src[src_off + width * 8 + 5];
                    b = src[src_off + width * 8 + 4];
                    target = (r + g + b) * 2;
                    r = base_r + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 1] * a) >> 7);
                    g = base_g + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 2] * a) >> 7);
                    b = base_b + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 3] * a) >> 7);
                    estimate = r + g + b;
                    diff = estimate - target;
                    if (abs(diff) > abs(worst_error)) {
                        best_off = src_off + (width * 8 + 4);
                        est_sum = estimate;
                        target_sum = target;
                        worst_error = diff;
                    }

                    if (est_sum < target_sum) {
                        a += RAW_ALPHA_STEP;
                    }
                    if (est_sum > target_sum) {
                        a -= RAW_ALPHA_STEP;
                    }

                    if (abs(worst_error) > RAW_COLOUR_ERROR_LIMIT &&
                        i >= RAW_FIRST_COLOUR_PASS && i <= RAW_LAST_COLOUR_PASS) {
                        int tr = tmp[(x + y * width) * 4 + 1];
                        int tg = tmp[(x + y * width) * 4 + 2];
                        int tb = tmp[(x + y * width) * 4 + 3];

                        r = src[best_off + 2];
                        g = src[best_off + 1];
                        b = src[best_off];

                        tr += (r - tr) / 2;
                        tg += (g - tg) / 2;
                        tb += (b - tb) / 2;
                        tmp[(x + y * width) * 4 + 3] = tb;
                        tmp[(x + y * width) * 4 + 1] = tr;
                        tmp[(x + y * width) * 4 + 2] = tg;
                    }

                    if (a < RAW_UNIT_ALPHA) {
                        a -= RAW_ALPHA_RETRY_STEP;
                        if (a < RAW_MIN_ALPHA - RAW_ALPHA_RETRY_STEP) {
                            a = RAW_MIN_ALPHA - RAW_ALPHA_RETRY_STEP;
                        }
                        do {
                            a += RAW_ALPHA_RETRY_STEP;
                            b = (tmp[(x + y * width) * 4 + 3] << 7) / a;
                            r = (tmp[(x + y * width) * 4 + 1] << 7) / a;
                            g = (tmp[(x + y * width) * 4 + 2] << 7) / a;
                        } while (b > RAW_FIT_LIMIT || g > RAW_FIT_LIMIT || r > RAW_FIT_LIMIT);
                        if (b > 255) {
                            b = 255;
                        }
                        if (g > 255) {
                            g = 255;
                        }
                        if (r > 255) {
                            r = 255;
                        }
                    } else {
                        if (a > 255) {
                            a = 255;
                        }
                        b = (tmp[(x + y * width) * 4 + 3] << 7) / a;
                        g = (tmp[(x + y * width) * 4 + 2] << 7) / a;
                        r = (tmp[(x + y * width) * 4 + 1] << 7) / a;
                    }

                    dst[(x + y * width) * 4 + 3] = b;
                    dst[(x + y * width) * 4] = a;
                    dst[(x + y * width) * 4 + 1] = r;
                    dst[(x + y * width) * 4 + 2] = g;
                }
            }
        }
    }
    highstate++;

    tex.type = NUTEX_RGBA32;
    tex.width = width;
    tex.height = height;
    tex.mmcnt = 1;
    tex.bits = dst;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    old_overbrighten = nutex_force_overbrighten;
    nutex_force_overbrighten = 1;
    mtl->tid = NuTexCreate(&tex);
    nutex_force_overbrighten = old_overbrighten;
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a width x height 32-bit .raw texture, applies random per-pixel alpha
 * overbrightening noise while rescaling RGB to match, and builds a material. */
NUMTL *CreateAlphaBlendTexturewhNoise_32(char *filename, int uvmode, int alpha, int sort_pri, int zmode, int width, int height)
{
    NUTEX tex;
    NUMTL *mtl;
    unsigned char *pixels;
    int i;
    int old_overbrighten;

    BallsInitWarn();
    pixels = (unsigned char *)ballsbase;
    NuFileLoadBuffer(filename, pixels, 0x40000);

    for (i = 0; i < width * height * 4; i += 4) {
        unsigned int c0 = pixels[i];
        unsigned int c1 = pixels[i + 1];
        unsigned int c2 = pixels[i + 2];
        unsigned int a = (*randtab_ptr++ & 1) * 127 + 128;

        a = MIN(255, a);
        c0 = (c0 << 7) / a;
        c0 = MIN(255, c0);
        c1 = (c1 << 7) / a;
        c1 = MIN(255, c1);
        c2 = (c2 << 7) / a;
        c2 = MIN(255, c2);
        pixels[i] = a;
        pixels[i + 3] = c0;
        pixels[i + 2] = c1;
        pixels[i + 1] = c2;
        CheckRandomTable();
    }

    tex.type = NUTEX_RGBA32;
    tex.width = width;
    tex.height = height;
    tex.mmcnt = 1;
    tex.bits = pixels;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    old_overbrighten = nutex_force_overbrighten;
    nutex_force_overbrighten = 1;
    mtl->tid = NuTexCreate(&tex);
    nutex_force_overbrighten = old_overbrighten;
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Reserves the raw texture buffer and advances the cursor. NULL disables loading. */
void SetBalls(char **buff)
{
    if (buff == NULL) {
        balls_up = 1;
        return;
    }
    ballsbase = *buff;
    *buff += RAW_BUFFER_SIZE;
}

/* Loads a bitmap texture, creates a subtractive-blended material for it, and
 * frees the temporary bitmap data. */
NUMTL *CreateSubtractiveTexture(char *filename)
{
    NUTEX *tex;
    NUMTL *mtl;

    tex = NuTexReadBitmap(filename);
    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = 1;
    mtl->attrib.alpha = 3;
    if (tex != NULL) {
        mtl->tid = NuTexCreate(tex);
        NuMemFreeFn(tex->bits, "..\\nu2.ps2\\gamelib\\glutils.c", 95);
        NuMemFreeFn(tex, "..\\nu2.ps2\\gamelib\\glutils.c", 96);
    }
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a native texture file into the given VARIPTR buffer, advances the
 * buffer by the file size, and creates an alpha-blended material for it. */
NUMTL *CreateAlphaBlendTexture(VARIPTR *buff, char *filename, int uvmode, int alpha, int sort_pri, int zmode)
{
    int size;
    int tid;
    NUMTL *mtl;

    size = NuFileLoadBuffer(filename, buff->voidptr, 0x100000);
    tid = NuTexCreateNative(buff->voidptr);
    buff->intaddr += size;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = tid;
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Loads a width x height 32-bit .raw texture, swizzles BGR bytes into ARGB
 * with opaque alpha (0xff), and builds an alpha-blended material for it. */
NUMTL *CreateAlphaBlendTexturewh_32(char *filename, int uvmode, int alpha, int sort_pri, int zmode, int width, int height)
{
    NUTEX tex;
    NUMTL *mtl;
    char *pixels;
    int i;

    BallsInitWarn();
    pixels = ballsbase;
    NuFileLoadBuffer(filename, pixels, 0x40000);

    for (i = 0; i < width * height * 4; i += 4) {
        char c0 = pixels[i];
        char c1 = pixels[i + 1];
        char c2 = pixels[i + 2];

        pixels[i] = 0xff;
        pixels[i + 1] = c2;
        pixels[i + 2] = c1;
        pixels[i + 3] = c0;
    }

    tex.type = NUTEX_RGBA32;
    tex.width = width;
    tex.height = height;
    tex.mmcnt = 1;
    tex.bits = pixels;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreate(&tex);
    mtl->sort_pri = sort_pri;
    NuMtlUpdate(mtl);
    return mtl;
}
