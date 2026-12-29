#include "nu2.h"

extern int balls_up;
extern void *ballsbase;
extern unsigned char *randtab_ptr;
extern int nutex_force_overbrighten;
void CheckRandomTable(void);

/* Ensures the scratch buffer for loading .raw textures is allocated, warning if
 * it has to be allocated on the fly (or erroring if .raw loading is disabled). */
void BallsInitWarn(void)
{
    if (balls_up) {
        NuErrorProlog("..\\nu2.ps2\\gamelib\\glutils.c", 60)(
            "You have attempted to load a .raw file - this feature has been disabled");
    }
    if (ballsbase == NULL) {
        ballsbase = NuMemAllocFn(0x80000, "..\\nu2.ps2\\gamelib\\glutils.c", 63);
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
 * RGBA with 0x03e0 treated as transparent black, and builds an alpha-blended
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
        unsigned short pixel;
        unsigned int rgba;

        pixel = *--src;
        pixel = (pixel >> 8) | ((pixel & 0xff) << 8);
        dst--;
        pixel = (pixel == 0x3e0) ? 0 : (pixel | 0x8000);
        rgba = (((pixel & 0x1f) * 255) / 31) << 24;
        rgba |= ((((pixel >> 5) & 0x1f) * 255) / 31) << 16;
        rgba |= ((((pixel >> 10) & 0x1f) * 255) / 31) << 8;
        rgba |= 0x80;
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

    BallsInitWarn();
    dst = ballsbase;
    if (highstate == 0) {
        tmp = dst + 0x10000;
    } else {
        tmp = dst;
    }
    src = dst + 0x20000;
    NuFileLoadBuffer(filename, src, 0x40000);

    for (i = 0; i < width * height * 4; i += 4) {
        int src_off = (i & ((width - 1) * 4)) * 2 + (i / (width * 4)) * width * 16;
        int r = src[src_off + 2];
        int g = src[src_off + 1];
        int b = src[src_off];
        int dr = r - src[src_off + 6];
        int dg = g - src[src_off + 5];
        int db = b - src[src_off + 4];
        int max_diff = 0;
        int best_off = src_off;
        int diff;

        diff = dr * dr + dg * dg + db * db;
        if (diff > max_diff) {
            max_diff = diff;
            best_off = src_off + 4;
        }
        diff = abs((r - src[src_off + width * 8 + 2]) +
                   (g - src[src_off + width * 8 + 1]) +
                   (b - src[src_off + width * 8]));
        if (diff > max_diff) {
            max_diff = diff;
            best_off = src_off + width * 8;
        }

        dst[i + 3] = b;
        dst[i] = 128;
        dst[i + 1] = r;
        dst[i + 2] = g;
        tmp[i + 3] = b;
        tmp[i] = 128;
        tmp[i + 1] = r;
        tmp[i + 2] = g;
        CheckRandomTable();
    }

    for (i = 0; i < width * height * 4; i += 4) {
        int src_off = (i & ((width - 1) * 4)) * 2 + (i / (width * 4)) * width * 16;
        int avg_r, avg_g, avg_b;
        int dr, dg, db;

        avg_r = src[src_off + 2];
        avg_r += src[src_off + 6];
        avg_r += src[src_off + width * 8 + 2];
        avg_r += src[src_off + width * 8 + 6];
        avg_r /= 4;

        avg_g = src[src_off + 1];
        avg_g += src[src_off + 5];
        avg_g += src[src_off + width * 8 + 1];
        avg_g += src[src_off + width * 8 + 5];
        avg_g /= 4;

        avg_b = src[src_off];
        avg_b += src[src_off + 4];
        avg_b += src[src_off + width * 8];
        avg_b += src[src_off + width * 8 + 4];
        avg_b /= 4;

        dr = ((src[src_off + 2] - avg_r) * 200) >> 7;
        dg = ((src[src_off + 1] - avg_g) * 200) >> 7;
        db = ((src[src_off] - avg_b) * 200) >> 7;
        if (abs(dr) > 48 || abs(dg) > 48 || abs(db) > 48) {
            dr += avg_r;
            dg += avg_g;
            db += avg_b;
            if (db > 255) {
                db = 255;
            }
            if (dr > 255) {
                dr = 255;
            }
            if (dg > 255) {
                dg = 255;
            }
            if (dr < 0) {
                dr = 0;
            }
            if (dg < 0) {
                dg = 0;
            }
            if (db < 0) {
                db = 0;
            }
            src[src_off + 2] = dr;
            src[src_off + 1] = dg;
            src[src_off] = db;
        }

        dr = ((src[src_off + 6] - avg_r) * 200) >> 7;
        dg = ((src[src_off + 5] - avg_g) * 200) >> 7;
        db = ((src[src_off + 4] - avg_b) * 200) >> 7;
        if (abs(dr) > 32 || abs(dg) > 32 || abs(db) > 32) {
            dr += avg_r;
            dg += avg_g;
            db += avg_b;
            if (db > 255) {
                db = 255;
            }
            if (dr > 255) {
                dr = 255;
            }
            if (dg > 255) {
                dg = 255;
            }
            if (dr < 0) {
                dr = 0;
            }
            if (dg < 0) {
                dg = 0;
            }
            if (db < 0) {
                db = 0;
            }
            src[src_off + 4] = db;
            src[src_off + 6] = dr;
            src[src_off + 5] = dg;
        }

        dr = ((src[src_off + width * 8 + 2] - avg_r) * 200) >> 7;
        dg = ((src[src_off + width * 8 + 1] - avg_g) * 200) >> 7;
        db = ((src[src_off + width * 8] - avg_b) * 200) >> 7;
        if (abs(dr) > 32 || abs(dg) > 32 || abs(db) > 32) {
            dr += avg_r;
            dg += avg_g;
            db += avg_b;
            if (dg > 255) {
                dg = 255;
            }
            if (dr > 255) {
                dr = 255;
            }
            if (db > 255) {
                db = 255;
            }
            if (dr < 0) {
                dr = 0;
            }
            if (dg < 0) {
                dg = 0;
            }
            if (db < 0) {
                db = 0;
            }
            src[src_off + width * 8 + 2] = dr;
            src[src_off + width * 8] = db;
            src[src_off + width * 8 + 1] = dg;
        }

        dr = ((src[src_off + width * 8 + 6] - avg_r) * 200) >> 7;
        dg = ((src[src_off + width * 8 + 5] - avg_g) * 200) >> 7;
        db = ((src[src_off + width * 8 + 4] - avg_b) * 200) >> 7;
        if (abs(dr) > 32 || abs(dg) > 32 || abs(db) > 32) {
            dr += avg_r;
            dg += avg_g;
            db += avg_b;
            if (dg > 255) {
                dg = 255;
            }
            if (dr > 255) {
                dr = 255;
            }
            if (db > 255) {
                db = 255;
            }
            if (dr < 0) {
                dr = 0;
            }
            if (dg < 0) {
                dg = 0;
            }
            if (db < 0) {
                db = 0;
            }
            src[src_off + width * 8 + 6] = dr;
            src[src_off + width * 8 + 4] = db;
            src[src_off + width * 8 + 5] = dg;
        }
    }

    if (highstate == 0) {
        int x, y;

        for (i = 0; i < 128; i++) {
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++) {
                    int src_off = x * 8 + y * width * 16;
                    int a = dst[(x + y * width) * 4];
                    int cr = (dst[(x + y * width) * 4 + 1] * a) >> 7;
                    int cg = (dst[(x + y * width) * 4 + 2] * a) >> 7;
                    int cb = (dst[(x + y * width) * 4 + 3] * a) >> 7;
                    int best_off = src_off + 4;
                    int target_sum, est_sum, err;
                    int target2, est2, err2;
                    int r, g, b;

                    target_sum = (src[src_off + 6] + src[src_off + 5] + src[src_off + 4]) * 2;
                    est_sum = (cr + ((dst[((x + 1) % width + y * width) * 4 + 1] * a) >> 7)) +
                              (cg + ((dst[((x + 1) % width + y * width) * 4 + 2] * a) >> 7)) +
                              (cb + ((dst[((x + 1) % width + y * width) * 4 + 3] * a) >> 7));
                    err = est_sum - target_sum;

                    est2 = (cr + ((dst[(x + ((y + 1) % height) * width) * 4 + 1] * a) >> 7)) +
                           (cg + ((dst[(x + ((y + 1) % height) * width) * 4 + 2] * a) >> 7)) +
                           (cb + ((dst[(x + ((y + 1) % height) * width) * 4 + 3] * a) >> 7));
                    target2 = (src[src_off + width * 8 + 2] + src[src_off + width * 8 + 1] + src[src_off + width * 8]) * 2;
                    err2 = est2 - target2;
                    if (abs(err2) > abs(err)) {
                        best_off = src_off + width * 8;
                        est_sum = est2;
                        target_sum = target2;
                        err = err2;
                    }

                    est2 = (cr + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 1] * a) >> 7)) +
                           (cg + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 2] * a) >> 7)) +
                           (cb + ((dst[((x + 1) % width + ((y + 1) % height) * width) * 4 + 3] * a) >> 7));
                    target2 = (src[src_off + width * 8 + 6] + src[src_off + width * 8 + 5] + src[src_off + width * 8 + 4]) * 2;
                    err2 = est2 - target2;
                    if (abs(err2) > abs(err)) {
                        best_off = src_off + width * 8 + 4;
                        est_sum = est2;
                        target_sum = target2;
                        err = err2;
                    }

                    if (est_sum < target_sum) {
                        a += 16;
                    }
                    if (est_sum > target_sum) {
                        a -= 16;
                    }

                    if (abs(err) > 64 && i > 64 && i < 100) {
                        int tr = tmp[(x + y * width) * 4 + 1];
                        int tg = tmp[(x + y * width) * 4 + 2];
                        int tb = tmp[(x + y * width) * 4 + 3];
                        int sr = src[best_off + 2];
                        int sg = src[best_off + 1];
                        int sb = src[best_off];

                        tr += (sr - tr) / 2;
                        tg += (sg - tg) / 2;
                        tb += (sb - tb) / 2;
                        tmp[(x + y * width) * 4 + 3] = tb;
                        tmp[(x + y * width) * 4 + 1] = tr;
                        tmp[(x + y * width) * 4 + 2] = tg;
                    }

                    if (a < 128) {
                        a -= 8;
                        if (a < 56) {
                            a = 56;
                        }
                        do {
                            a += 8;
                            b = (tmp[(x + y * width) * 4 + 3] << 7) / a;
                            r = (tmp[(x + y * width) * 4 + 1] << 7) / a;
                            g = (tmp[(x + y * width) * 4 + 2] << 7) / a;
                        } while (b > 300 || g > 300 || r > 300);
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
    pixels = ballsbase;
    NuFileLoadBuffer(filename, pixels, 0x40000);

    for (i = 0; i < width * height * 4; i += 4) {
        unsigned int c0 = pixels[i];
        unsigned int c1 = pixels[i + 1];
        unsigned int c2 = pixels[i + 2];
        unsigned int a = (*randtab_ptr++ & 1) * 127 + 128;

        if (a > 255) {
            a = 255;
        }
        c0 = (c0 << 7) / a;
        if (c0 > 255) {
            c0 = 255;
        }
        c1 = (c1 << 7) / a;
        if (c1 > 255) {
            c1 = 255;
        }
        c2 = (c2 << 7) / a;
        if (c2 > 255) {
            c2 = 255;
        }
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

/* Sets the scratch buffer for .raw texture loading from a VARIPTR cursor, or
 * disables .raw loading when buff is NULL. */
void SetBalls(VARIPTR *buff)
{
    if (buff == NULL) {
        balls_up = 1;
    } else {
        ballsbase = buff->voidptr;
        buff->voidptr = (char *)buff->voidptr + 0x80000;
    }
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
