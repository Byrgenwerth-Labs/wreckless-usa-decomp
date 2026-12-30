#include "nu3d.h"

#define SOURCE NU_FILE3D("bitconv")
#define COLUMN_BYTES 64
#define BLOCK_BYTES 256
#define BLOCKS_PER_PAGE 32
#define PAGE_BYTES (BLOCK_BYTES * BLOCKS_PER_PAGE)
#define PAGE_WIDTH 128
#define PAGE_HEIGHT4 128
#define PAGE_HEIGHT8 64
#define GS_MAX_SIZE 1024
#define GS_SIZE_COUNT 11

/* Repack one 8-bit GS block in the order used for 32-bit uploads. */
static inline int convertBlock8(unsigned char *src, unsigned char *dst)
{
    static unsigned int lut[] = {
        0, 36, 8, 44, 1, 37, 9, 45, 2, 38, 10, 46, 3, 39, 11, 47,
        4, 32, 12, 40, 5, 33, 13, 41, 6, 34, 14, 42, 7, 35, 15, 43,
        16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63,
        20, 48, 28, 56, 21, 49, 29, 57, 22, 50, 30, 58, 23, 51, 31, 59,
        4, 32, 12, 40, 5, 33, 13, 41, 6, 34, 14, 42, 7, 35, 15, 43,
        0, 36, 8, 44, 1, 37, 9, 45, 2, 38, 10, 46, 3, 39, 11, 47,
        20, 48, 28, 56, 21, 49, 29, 57, 22, 50, 30, 58, 23, 51, 31, 59,
        16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63,
    };
    unsigned int column, word, byte, index, out = 0;

    for (column = 0; column < 4; column++) {
        index = (column & 1) * 64;
        for (word = 0; word < 16; word++) {
            for (byte = 0; byte < 4; byte++) {
                dst[out++] = src[lut[index++]];
            }
        }
        src += COLUMN_BYTES;
    }
    return 0;
}

/* Repack one 4-bit GS block in the order used for 32-bit uploads. */
int BlockConv4to32(unsigned char *src, unsigned char *dst)
{
    static unsigned int lut[] = {
        0, 68, 8, 76, 16, 84, 24, 92, 1, 69, 9, 77, 17, 85, 25, 93,
        2, 70, 10, 78, 18, 86, 26, 94, 3, 71, 11, 79, 19, 87, 27, 95,
        4, 64, 12, 72, 20, 80, 28, 88, 5, 65, 13, 73, 21, 81, 29, 89,
        6, 66, 14, 74, 22, 82, 30, 90, 7, 67, 15, 75, 23, 83, 31, 91,
        32, 100, 40, 108, 48, 116, 56, 124, 33, 101, 41, 109, 49, 117, 57, 125,
        34, 102, 42, 110, 50, 118, 58, 126, 35, 103, 43, 111, 51, 119, 59, 127,
        36, 96, 44, 104, 52, 112, 60, 120, 37, 97, 45, 105, 53, 113, 61, 121,
        38, 98, 46, 106, 54, 114, 62, 122, 39, 99, 47, 107, 55, 115, 63, 123,
        4, 64, 12, 72, 20, 80, 28, 88, 5, 65, 13, 73, 21, 81, 29, 89,
        6, 66, 14, 74, 22, 82, 30, 90, 7, 67, 15, 75, 23, 83, 31, 91,
        0, 68, 8, 76, 16, 84, 24, 92, 1, 69, 9, 77, 17, 85, 25, 93,
        2, 70, 10, 78, 18, 86, 26, 94, 3, 71, 11, 79, 19, 87, 27, 95,
        36, 96, 44, 104, 52, 112, 60, 120, 37, 97, 45, 105, 53, 113, 61, 121,
        38, 98, 46, 106, 54, 114, 62, 122, 39, 99, 47, 107, 55, 115, 63, 123,
        32, 100, 40, 108, 48, 116, 56, 124, 33, 101, 41, 109, 49, 117, 57, 125,
        34, 102, 42, 110, 50, 118, 58, 126, 35, 103, 43, 111, 51, 119, 59, 127,
    };
    unsigned int column, word, byte, index, out = 0;
    unsigned int pixel, shift, offset;
    unsigned char packed;
    unsigned char low, high;

    for (column = 0; column < 4; column++) {
        index = (column & 1) * 128;
        for (word = 0; word < 16; word++) {
            for (byte = 0; byte < 4; byte++) {
                pixel = lut[index++];
                offset = pixel / 2;
                shift = (pixel & 1) * 4;
                packed = src[offset];
                low = packed & (15 << shift);
                low >>= shift;
                pixel = lut[index++];
                offset = pixel / 2;
                shift = (pixel & 1) * 4;
                packed = src[offset];
                high = packed & (15 << shift);
                high >>= shift;
                dst[out++] = low | ((high << 4) & 0xf0);
            }
        }
        src += COLUMN_BYTES;
    }
    return 0;
}

/* Convert a 4-bit page, mapping its blocks to their 32-bit coordinates. */
int PageConv4to32(int width, int height, unsigned char *src, unsigned char *dst)
{
    static int block_table4[] = {
        0, 2, 8, 10, 1, 3, 9, 11, 4, 6, 12, 14, 5, 7, 13, 15,
        16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31,
    };
    static int block_table32[] = {
        0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
        8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31,
    };
    unsigned char in[BLOCK_BYTES], out[BLOCK_BYTES];
    int *blockX, *blockY;
    int x, y, index, block, nx, ny, row;
    int blockIndex;
    int inPitch = 64, outPitch = 256, inBlockRow, outBlockRow;
    unsigned char *from, *to, *outPtr, *dest;

    blockX = malloc(BLOCKS_PER_PAGE * sizeof(int));
    blockY = malloc(BLOCKS_PER_PAGE * sizeof(int));
    index = 0;
    for (y = 0; y < 4; y++) {
        for (x = 0; x < 8; x++) {
            block = block_table32[index++];
            blockX[block] = x;
            blockY[block] = y;
        }
    }
    nx = width / 32;
    ny = height / 16;
    memset(in, 0, sizeof(in));
    memset(out, 0, sizeof(out));
    for (y = 0; y < ny; y++) {
        for (x = 0; x < nx; x++) {
            blockIndex = block_table4[y * nx + x];
            inBlockRow = inPitch * 16;
            from = src + y * inBlockRow + x * 16;
            to = in;
            for (row = 0; row < 16; row++) {
                memcpy(to, from, 16);
                to += 16;
                from += inPitch;
            }
            BlockConv4to32(in, out);
            outBlockRow = outPitch * 8;
            dest = dst + blockY[blockIndex] * outBlockRow + blockX[blockIndex] * 32;
            outPtr = out;
            for (row = 0; row < 8; row++) {
                memcpy(dest, outPtr, 32);
                outPtr += 32;
                dest += outPitch;
            }
        }
    }
    free(blockX);
    free(blockY);
    return 0;
}

/* Convert an 8-bit page, mapping its blocks to their 32-bit coordinates. */
int PageConv8to32(int width, int height, unsigned char *src, unsigned char *dst)
{
    static int block_table8[] = {
        0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
        8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31,
    };
    static int block_table32[] = {
        0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
        8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31,
    };
    unsigned char in[BLOCK_BYTES], out[BLOCK_BYTES];
    int *blockX, *blockY;
    int x, y, index, block, nx, ny, row;
    int blockIndex;
    int inPitch, outPitch, inBlockRow, outBlockRow;
    unsigned char *from, *to, *outPtr, *dest;

    blockX = malloc(BLOCKS_PER_PAGE * sizeof(int));
    blockY = malloc(BLOCKS_PER_PAGE * sizeof(int));
    index = 0;
    for (y = 0; y < 4; y++) {
        for (x = 0; x < 8; x++) {
            block = block_table32[index++];
            blockX[block] = x;
            blockY[block] = y;
        }
    }
    inPitch = 128;
    outPitch = 256;
    nx = width / 16;
    ny = height / 16;
    memset(in, 0, sizeof(in));
    memset(out, 0, sizeof(out));
    for (y = 0; y < ny; y++) {
        for (x = 0; x < nx; x++) {
            blockIndex = block_table8[y * nx + x];
            inBlockRow = inPitch * 16;
            from = src + y * inBlockRow + x * 16;
            to = in;
            for (row = 0; row < 16; row++) {
                memcpy(to, from, 16);
                to += 16;
                from += inPitch;
            }
            convertBlock8(in, out);
            outBlockRow = outPitch * 8;
            dest = dst + blockY[blockIndex] * outBlockRow + blockX[blockIndex] * 32;
            outPtr = out;
            for (row = 0; row < 8; row++) {
                memcpy(dest, outPtr, 32);
                outPtr += 32;
                dest += outPitch;
            }
        }
    }
    free(blockX);
    free(blockY);
    return 0;
}

/* Stage a power-of-two 4-bit image a page at a time. */
int Conv4to32(int width, int height, unsigned char *src, unsigned char *dst)
{
    unsigned char in[PAGE_BYTES], out[PAGE_BYTES];
    unsigned char *imagePtr, *bufferPtr;
    int x, y, nx, ny, row;
    int inWidth, inHeight, outWidth, outHeight, inRows, outRows;

    for (y = 0; y < GS_SIZE_COUNT; y++)
        if (width == (GS_MAX_SIZE >> y))
            break;
    if (y == GS_SIZE_COUNT)
        return -1;
    memset(in, 0, sizeof(in));
    memset(out, 0, sizeof(out));
    for (y = 0; y < GS_SIZE_COUNT; y++)
        if (height == (GS_MAX_SIZE >> y))
            break;
    if (y == GS_SIZE_COUNT)
        return -1;

    nx = (width - 1) / PAGE_WIDTH + 1;
    ny = (height - 1) / PAGE_HEIGHT4 + 1;
    if (nx == 1) {
        inWidth = width / 2;
        outHeight = width / 4;
    } else {
        inWidth = 64;
        outHeight = 32;
    }
    if (ny == 1) {
        inHeight = height;
        outWidth = height * 2;
    } else {
        inHeight = PAGE_HEIGHT4;
        outWidth = 256;
    }
    for (y = 0; y < ny; y++) {
        for (x = 0; x < nx; x++) {
            inRows = nx * PAGE_HEIGHT4;
            imagePtr = src + inWidth * y * inRows + inWidth * x;
            bufferPtr = in;
            for (row = 0; row < inHeight; row++) {
                memcpy(bufferPtr, imagePtr, inWidth);
                bufferPtr += 64;
                imagePtr += inWidth * nx;
            }
            PageConv4to32(PAGE_WIDTH, PAGE_HEIGHT4, in, out);
            outRows = nx * 32;
            imagePtr = dst + outWidth * y * outRows + outWidth * x;
            bufferPtr = out;
            for (row = 0; row < outHeight; row++) {
                memcpy(imagePtr, bufferPtr, outWidth);
                imagePtr += outWidth * nx;
                bufferPtr += 256;
            }
        }
    }
    return 0;
}

/* Stage a power-of-two 8-bit image a page at a time. */
int Conv8to32(int width, int height, unsigned char *src, unsigned char *dst)
{
    unsigned char in[PAGE_BYTES], out[PAGE_BYTES];
    int nx, ny, x, y, row;
    int inWidth, inHeight, outWidth, outHeight, inRows;
    unsigned char *imagePtr, *bufferPtr;

    for (y = 0; y < GS_SIZE_COUNT; y++)
        if (width == (GS_MAX_SIZE >> y))
            break;
    if (y == GS_SIZE_COUNT)
        return -1;
    for (y = 0; y < GS_SIZE_COUNT; y++)
        if (height == (GS_MAX_SIZE >> y))
            break;
    if (y == GS_SIZE_COUNT)
        return -1;
    memset(in, 0, sizeof(in));
    memset(out, 0, sizeof(out));

    nx = (width - 1) / PAGE_WIDTH + 1;
    ny = (height - 1) / PAGE_HEIGHT8 + 1;
    if (nx == 1) {
        inWidth = width;
        outWidth = inWidth * 2;
    } else {
        inWidth = 128;
        outWidth = 256;
    }
    if (ny == 1) {
        inHeight = height;
        outHeight = height / 2;
    } else {
        inHeight = PAGE_HEIGHT8;
        outHeight = 32;
    }
    for (y = 0; y < ny; y++) {
        for (x = 0; x < nx; x++) {
            inRows = nx * PAGE_HEIGHT8;
            imagePtr = src + inWidth * y * inRows + inWidth * x;
            bufferPtr = in;
            for (row = 0; row < inHeight; row++) {
                memcpy(bufferPtr, imagePtr, inWidth);
                bufferPtr += 128;
                imagePtr += inWidth * nx;
            }
            PageConv8to32(PAGE_WIDTH, PAGE_HEIGHT8, in, out);
            {
                int outRows = nx * outHeight;
                imagePtr = dst + outWidth * y * outRows + outWidth * x;
                bufferPtr = out;
                for (row = 0; row < outHeight; row++) {
                    memcpy(imagePtr, bufferPtr, outWidth);
                    imagePtr += outWidth * nx;
                    bufferPtr += 256;
                }
            }
        }
    }
    return 0;
}

/* Swizzle supported paletted images in place and update the transfer dimensions. */
void NuTexSwizzelBits(NUTEX *tex)
{
    int last, level, width, height, size, i;
    unsigned char *bits, *temp;

    if (tex->mmcnt > 1)
        return;
    last = tex->mmcnt ? tex->mmcnt - 1 : 0;
    switch (tex->type) {
    case NUTEX_PAL4:
        if ((tex->width >> last) < PAGE_WIDTH)
            return;
        bits = tex->bits;
        for (level = 0; level <= last; level++) {
            width = tex->width >> level;
            height = tex->height >> level;
            size = (width * height) >> 1;
            for (i = 0; i < size; i++)
                bits[i] = (bits[i] << 4) | (bits[i] >> 4);
            temp = NuMemAllocFn(size, SOURCE, 736);
            Conv4to32(width, height, bits, temp);
            memcpy(bits, temp, size);
            bits += size;
            NuMemFreeFn(temp, SOURCE, 740);
        }
        tex->type = NUTEX_PAL4_S;
        tex->width /= 2;
        tex->height /= 4;
        break;
    case NUTEX_PAL8:
        if ((tex->width >> last) < PAGE_WIDTH)
            return;
        bits = tex->bits;
        for (level = 0; level <= last; level++) {
            width = tex->width >> level;
            height = tex->height >> level;
            size = width * height;
            temp = NuMemAllocFn(size, SOURCE, 755);
            Conv8to32(width, height, bits, temp);
            memcpy(bits, temp, size);
            bits += size;
            NuMemFreeFn(temp, SOURCE, 759);
        }
        tex->type = NUTEX_PAL8_S;
        tex->width /= 2;
        tex->height /= 2;
        break;
    }
}

/* Convert one indexed 8-bit block using the page converter's lookup table. */
int BlockConv8to32(unsigned char *src, unsigned char *dst)
{
    return convertBlock8(src, dst);
}
