#ifndef NUFONT_H
#define NUFONT_H

#include "nu2.h"
#include "constants.h"

/* Our names for the limits, masks and alignment values. */
#define FNT_MAX_COLOURS 256
#define FNT_MAX_CHARS 256
#define FNT_RGB_MASK 0x00ffffff
#define FNT_PAL_ALPHA 0x7f000000
#define FNT_FILENAME_SIZE 256
#define FNT_TEXT_SIZE 1024
#define FNT_BITMAP_BUFFER (256 * 1024)
#define FNT_TEXTURE_ALIGN 128
#define FNT_MISSING 0xff
#define FNT_UNIT 16
#define FNT_GS_CENTRE (2048 * FNT_UNIT)
#define FNT_WHITE 0x80
/* Coordinates and scales have four fraction bits. The vertical unit is halved. */
#define FNT_XSIZE(w) ((((w) << 4) * scale_x) >> 4)
#define FNT_YSIZE(h) ((((h) << 3) * scale_y) >> 4)
#define FNT_LEFT_EDGE ((PS2_VCNTR_X - (PS2_REZ_W >> 1)) << 4)
#define FNT_TOP_EDGE ((PS2_VCNTR_Y - (PS2_REZ_H >> 1)) << 4)
#define FNT_SIZE(count) (sizeof(NUFNT) + ((count) - 1) * sizeof(NUFNTCHAR))

/* Our names for text alignment and colour components. */
enum { FNT_LEFT, FNT_RIGHT, FNT_CENTRE };
enum { FNT_R, FNT_G, FNT_B, FNT_A };

/* Our names for VIF instructions, GS sprite and packed GIF registers. */
#define FNT_VIF_FLUSHE 0x10000000
#define FNT_VIF_DIRECT 0x50000000
enum { FNT_GIF_PACKED = 0, FNT_GIF_RGBAQ = 1, FNT_GIF_ST = 2, FNT_GIF_XYZ2 = 5 };
#define FNT_GS_SPRITE 6

/* The EE C library's character table starts with an entry for EOF. */
extern const unsigned char _ctype_[257];
#define FNT_UPPER 0x01
#define FNT_LOWER 0x02
#define FNT_DIGIT 0x04
#define isupper(c) ((_ctype_ + 1)[(int)(c)] & FNT_UPPER)
#define islower(c) ((_ctype_ + 1)[(int)(c)] & FNT_LOWER)
#define isdigit(c) ((_ctype_ + 1)[(int)(c)] & FNT_DIGIT)

/* Convert a lower-case character using the EE character table. */
static inline int toupper(int ch)
{
    return islower(ch) ? ch - 'a' + 'A' : ch;
}

/* Convert an upper-case character using the EE character table. */
static inline int tolower(int ch)
{
    return isupper(ch) ? ch - 'A' + 'a' : ch;
}

int strcasecmp(const char *a, const char *b);

NUFPAR *NuFParCreate(char *path);
int NuFParGetLine(NUFPAR *parser);
int NuFParGetWord(NUFPAR *parser);
int NuFParGetInt(NUFPAR *parser);
void NuFParDestroy(NUFPAR *parser);
NUTEX *NuTexReadBitmapMem(void *bitmap);
int NuTexRecoverNativeData(int tid, void *buffer, int size);

extern int PS2_REZ_W, PS2_REZ_H, PS2_VCNTR_X, PS2_VCNTR_Y;
extern RNDRSTREAM *rndrstream_2d;
extern VARIPTR rndrstream_free;
void NuRndrStreamLink(RNDRSTREAM *stream);
int NuRndrStreamAddMtl(RNDRSTREAM *stream, NUMTL *mtl);
void *vpDmaTag_CntEx(void *ptr, unsigned int vif0, unsigned int vif1);
void *vpDmaTag_Next(void *ptr, void *next);
void *vpDmaTag_Close(void *ptr);
void *vtBeginDirect(void *ptr, int irq);
void *vtCloseDirect(void *ptr);
void *gsBeginGifPacket(void *ptr, int loops, int eop, int pre, int prim, int mode, int nregs, ...);
void *gsCloseGifPacket(void *ptr);

/* Sizes of the two built-in data arrays from the ELF symbol table. */
extern unsigned char ariel16_fnt[2208], ariel16_bmp[8310];
extern NUFNT *NuFntCur, *system_font;
extern int nufnt_upcase, no_default_font;
extern int NuFntHeight, NuFntBase, NuFntPrintLength, NuFntPrintHeight;

int NuFntLoadColours(char *name);
void NuFntDestroy(NUFNT *font);
NUFNT *NuFntLoad(char *name);
NUFNT *NuFntLoadPtr(char *name, VARIPTR *buffer, VARIPTR *end);
void NuFntWrite(char *name, NUFNT *font);
NUFNT *NuFntLoadMem(void *data, int size, void *bitmap);
NUFNT *NuFntCreate(char *bitmap, int height, int base, int transparent, char *charset);
int NuFntPrintV(char *format, va_list args);
int NuFntPrintLenV(char *format, va_list args);
int NuFntPrintLen(char *format, ...);
int NuFntPrintEx(int x, int y, int align, char *format, ...);
void NuFntMoveRel(int x, int y);
void NuFntPos(int *x, int *y);
void NuFntSetPen(NUCOLOUR32 colour);

#endif
