#include "nufont.h"

/* File and line numbers used by the original allocation and error macros. */
#define FNT_FILE "..\\nu2.ps2\\nu3d\\nufont.c"

/* The font material uses a white diffuse colour and vertex modulation. */
#define FNT_DIFFUSE(font)                                 \
    (font)->mtl->diffuse.r = 1.0f;                        \
    (font)->mtl->diffuse.g = 1.0f;                        \
    (font)->mtl->diffuse.b = 1.0f

#define FNT_MATERIAL(font, texture)                       \
    (font)->mtl->attrib.cull = PS2_CULLMODE_CCW;          \
    (font)->mtl->attrib.zmode = PS2_ZMODE_DISABLED;       \
    (font)->mtl->alpha = 1.0f;                            \
    (font)->mtl->attrib.alpha = 1;                        \
    (font)->mtl->attrib.colour = 1;                       \
    (font)->mtl->tid = (texture);                         \
    NuMtlUpdate((font)->mtl)

#define FNT_MOVE(x, y)                                    \
    crsr_x = (x) + FNT_LEFT_EDGE;                         \
    crsr_y = (y) - NuFntBase + FNT_TOP_EDGE

#define FNT_PEN(colour)                                   \
    fnt_fg_rgba[FNT_R] = (colour) & 0xff;                 \
    fnt_fg_rgba[FNT_G] = ((colour) >> 8) & 0xff;          \
    fnt_fg_rgba[FNT_B] = ((colour) >> 16) & 0xff;         \
    fnt_fg_rgba[FNT_A] = ((colour) >> 24) & 0xff

/* Set RGBAQ, then start a packed stream of ST and XYZ2 pairs. */
#define FNT_STREAM rndrstream_2d->ptr
#define FNT_BEGIN_SPRITES()                                                    \
    FNT_STREAM.voidptr = gsBeginGifPacket(FNT_STREAM.voidptr, 0, 1, 0, 0,      \
                                        FNT_GIF_PACKED, 1, FNT_GIF_RGBAQ);     \
    *FNT_STREAM.u32++ = fnt_fg_rgba[FNT_R];                                    \
    *FNT_STREAM.u32++ = fnt_fg_rgba[FNT_G];                                    \
    *FNT_STREAM.u32++ = fnt_fg_rgba[FNT_B];                                    \
    *FNT_STREAM.u32++ = fnt_fg_rgba[FNT_A];                                    \
    FNT_STREAM.voidptr = gsCloseGifPacket(FNT_STREAM.voidptr);                 \
    FNT_STREAM.voidptr = gsBeginGifPacket(FNT_STREAM.voidptr, 0, 1, 1,         \
                                        FNT_GS_SPRITE, FNT_GIF_PACKED, 2,      \
                                        FNT_GIF_ST, FNT_GIF_XYZ2)

extern unsigned char ariel16_fnt[];                       // the font is data of the game: not in this project

extern unsigned char ariel16_bmp[];                       // the font is data of the game: not in this project

NUFNT *NuFntCur = NULL;
static int scale_x = FNT_UNIT;
static int scale_y = FNT_UNIT;
static int crsr_x = FNT_GS_CENTRE;
static int crsr_y = FNT_GS_CENTRE;
static int fnt_fg_rgba[4] = { FNT_WHITE, FNT_WHITE, FNT_WHITE, FNT_WHITE };
int nufnt_upcase = 0;
static int num_colour_codes = 0;
static NUCOLOUR32 colour_codes[FNT_MAX_COLOURS];
NUFNT *system_font = NULL;
int no_default_font = 0;
static int nufnt_init = 0;
int NuFntHeight = 0;
int NuFntBase = 0;
int NuFntPrintLength = 0;
int NuFntPrintHeight = 0;

/* Read the numbered pen colours from the font's .col file. */
int NuFntLoadColours(char *name)
{
    char path[FNT_FILENAME_SIZE];
    NUFPAR *parser;
    int r, g, b, a;

    sprintf(path, "%s.col", name);
    parser = NuFParCreate(path);
    if (parser) {
        num_colour_codes = 0;
        while (NuFParGetLine(parser)) {
            NuFParGetWord(parser);
            if (strcasecmp(parser->wbuff, "col") == 0) {
                r = NuFParGetInt(parser);
                g = NuFParGetInt(parser);
                b = NuFParGetInt(parser);
                a = NuFParGetInt(parser);
                colour_codes[num_colour_codes] = COLOUR32(r, g, b, a);
                num_colour_codes++;
            }
        }
        NuFParDestroy(parser);
        return 1;
    }
    return 0;
}

/* Release a font together with its texture and material. */
void NuFntDestroy(NUFNT *font)
{
    if (font) {
        if (font->mtl) {
            if (font->mtl->tid)
                NuTexDestroy(font->mtl->tid);
            NuMtlDestroy(font->mtl);
        }
        NuMemFreeFn(font, FNT_FILE, 90);
    }
}

/* Load the font metrics and create a texture from the corresponding bitmap. */
NUFNT *NuFntLoad(char *name)
{
    char path[FNT_FILENAME_SIZE];
    NUFNT *font;
    NUTEX *tex;
    NUFILE file;
    int size, tid;

    sprintf(path, "%s.fnt", name);
    size = NuFileSize(path);
    if (size) {
        font = NuMemAllocFn(size, FNT_FILE, 122);
        if (font) {
            file = NuFileOpen(path, NUFILE_READ);
            if (file) {
                NuFileRead(file, font, size);
                NuFileClose(file);
            }

            sprintf(path, "%s.bmp", name);
            tex = NuTexReadBitmap(path);
            if (tex) {
                tid = NuTexCreate(tex);
                if (tid) {
                    font->mtl = NuMtlCreate(1);
                    if (font->mtl) {
                        FNT_DIFFUSE(font);
                        FNT_MATERIAL(font, tid);
                        NuMemFreeFn(tex->bits, FNT_FILE, 147);
                        NuMemFreeFn(tex, FNT_FILE, 148);
                        return font;
                    }
                    NuTexDestroy(tid);
                }
                NuMemFreeFn(tex->bits, FNT_FILE, 154);
                NuMemFreeFn(tex, FNT_FILE, 155);
            }
        }
    }
    NuErrorProlog(FNT_FILE, 159)("unable to create font %s", name);
    return NULL;
}

/* Load the font and native texture into a caller's buffer, restoring it on failure. */
NUFNT *NuFntLoadPtr(char *name, VARIPTR *buffer, VARIPTR *end)
{
    char path[FNT_FILENAME_SIZE];
    VARIPTR start;
    NUFNT *font;
    void *texture;
    int size, tid, ch;

    start = *buffer;
    buffer->intaddr = NU_ALIGN16(buffer->intaddr);
    sprintf(path, "%s.fnt", name);
    size = NuFileLoadBuffer(path, buffer->voidptr, end->intaddr - buffer->intaddr);
    if (size) {
        font = buffer->voidptr;
        buffer->u8 += size;
        sprintf(path, "%s.pnt", name);
        buffer->intaddr = (buffer->intaddr + FNT_TEXTURE_ALIGN - 1) & ~(FNT_TEXTURE_ALIGN - 1);
        texture = buffer->voidptr;
        size = NuFileLoadBuffer(path, texture, end->intaddr - buffer->intaddr);
        buffer->u8 += size;
        if (size) {
            tid = NuTexCreateNative(texture);
            if (tid) {
                font->mtl = NuMtlCreate(1);
                if (font->mtl) {
                    FNT_DIFFUSE(font);
                    FNT_MATERIAL(font, tid);
                    for (ch = 'a'; ch <= 'z'; ch++) {
                        if (font->chrix[ch] == FNT_MISSING)
                            font->chrix[ch] = font->chrix[toupper(ch)];
                    }
                    return font;
                }
                NuTexDestroy(tid);
            }
        }
    }
    NuDebugMsgProlog(FNT_FILE, 218)("unable to create font %s", name);
    *buffer = start;
    return NULL;
}

/* Write the variable-length font and its native texture to separate files. */
void NuFntWrite(char *name, NUFNT *font)
{
    char path[FNT_FILENAME_SIZE];
    NUFILE file;
    void *buffer;
    int size;

    sprintf(path, "%s.fnt", name);
    file = NuFileOpen(path, NUFILE_WRITE);
    if (file) {
        NuFileWrite(file, font, FNT_SIZE(font->nchars));
        NuFileClose(file);
    }

    buffer = NuMemAllocFn(FNT_BITMAP_BUFFER, FNT_FILE, 240);
    if (!buffer)
        NuErrorProlog(FNT_FILE, 242)("NuFntWrite Could not allocate buffer");
    sprintf(path, "%s.pnt", name);
    file = NuFileOpen(path, NUFILE_WRITE);
    if (file) {
        size = NuTexRecoverNativeData(font->mtl->tid, buffer, FNT_BITMAP_BUFFER);
        NuFileWrite(file, buffer, size);
        NuFileClose(file);
    }
    NuMemFreeFn(buffer, FNT_FILE, 250);
}

/* Copy a memory-resident font and build its material from bitmap data. */
NUFNT *NuFntLoadMem(void *data, int size, void *bitmap)
{
    NUFNT *font;
    NUTEX *tex;
    int tid;

    font = NuMemAllocFn(size, FNT_FILE, 262);
    if (font) {
        memcpy(font, data, size);
        tex = NuTexReadBitmapMem(bitmap);
        if (tex) {
            tid = NuTexCreate(tex);
            if (tid) {
                font->mtl = NuMtlCreate(1);
                if (font->mtl) {
                    FNT_DIFFUSE(font);
                    font->mtl->attrib.filter = 0;
                    FNT_MATERIAL(font, tid);
                    NuMemFreeFn(tex->bits, FNT_FILE, 284);
                    NuMemFreeFn(tex, FNT_FILE, 285);
                    return font;
                }
                NuTexDestroy(tid);
            }
            NuMemFreeFn(tex->bits, FNT_FILE, 291);
            NuMemFreeFn(tex, FNT_FILE, 292);
        }
    }
    NuErrorProlog(FNT_FILE, 295)("unable to create memfont");
    return NULL;
}

/* The names of the inlined bitmap helpers are ours. */

/* Check a column for any visible pixels in the current row of glyphs. */
static inline int FontColumn(NUTEX *tex, int x, int y, int height, int transparent)
{
    unsigned char *pixel;
    int row;

    pixel = tex->bits;
    pixel += tex->width * y;
    pixel += x;
    for (row = 0; row < height; row++) {
        if (*pixel != transparent)
            return 1;
        pixel += tex->width;
    }
    return 0;
}

/* Skip the clear columns before a glyph. */
static inline int FindFontStart(NUTEX *tex, int *x, int *y, int height, int transparent)
{
    for (;;) {
        if (FontColumn(tex, *x, *y, height, transparent))
            return 1;
        (*x)++;
        if (*x >= tex->width) {
            *x = 0;
            *y += height;
            if (*y + height > tex->height)
                return 0;
        }
    }
}

/* Find the first clear column after a glyph. */
static inline int FindFontEnd(NUTEX *tex, int *x, int *y, int height, int transparent)
{
    for (;;) {
        if (!FontColumn(tex, *x, *y, height, transparent))
            return 1;
        (*x)++;
        if (*x >= tex->width) {
            *x = 0;
            *y += height;
            if (*y + height > tex->height)
                return 0;
        }
    }
}

/* Scan an indexed bitmap for glyph runs and build the character lookup table. */
NUFNT *NuFntCreate(char *bitmap, int height, int base, int transparent, char *charset)
{
    NUFNTCHAR chars[FNT_MAX_CHARS];
    unsigned char chrix[FNT_MAX_CHARS];
    int x, y, start;
    int i, count, tid;
    NUTEX *tex;
    NUFNT *font = NULL;

    memset(chars, 0, sizeof(chars));
    memset(chrix, FNT_MISSING, sizeof(chrix));
    tex = NuTexReadBitmap(bitmap);
    if (tex) {
        if (tex->type != NUTEX_PAL8)
            NuErrorProlog(FNT_FILE, 389)("Can only create fonts from 8 bit palettized");
        for (i = 0; i < FNT_MAX_COLOURS; i++) {
            if (i == transparent)
                tex->pal[transparent] &= FNT_RGB_MASK;
            else
                tex->pal[i] |= FNT_PAL_ALPHA;
        }

        x = y = 0;
        count = 0;
        while (*charset) {
            if (*charset == ' ') {
                /* The four stores at 0x1c1fe0..0x1c1ff0 target x1, y2, x1, y2.
                 * A copy/paste error is a guess. The memset supplies y1 and x2. */
                chars[count].x1 = 0.0f;
                chars[count].y2 = 0.0f;
                chars[count].x1 = 0.0f;
                chars[count].y2 = 0.0f;
                chars[count].w = height >> 2;
                chars[count].h = height;
            } else {
                if (!FindFontStart(tex, &x, &y, height, transparent))
                    NuErrorProlog(FNT_FILE, 414)("Off end of map guvnor");
                start = x;
                chars[count].x1 = (float)x / tex->width;
                chars[count].y1 = (float)y / tex->height;
                if (!FindFontEnd(tex, &x, &y, height, transparent))
                    NuErrorProlog(FNT_FILE, 420)("Off end of map guvnor");
                chars[count].x2 = (float)x / tex->width;
                chars[count].y2 = ((float)y + height - 1.0f) / tex->height;
                chars[count].w = x - start;
                chars[count].h = height;
            }
            chrix[(unsigned char)*charset] = count;
            charset++;
            count++;
        }

        /* The allocation includes the glyph already present in NUFNT. */
        font = NuMemAllocFn(sizeof(NUFNT) + count * sizeof(NUFNTCHAR), FNT_FILE, 431);
        if (!font)
            NuErrorProlog(FNT_FILE, 433)("could not allocate font");
        memcpy(font->chrix, chrix, sizeof(chrix));
        memcpy(font->chars, chars, count * sizeof(NUFNTCHAR));
        font->hi = height;
        font->bi = base;
        font->nchars = count;

        tid = NuTexCreate(tex);
        if (!tid)
            NuErrorProlog(FNT_FILE, 443)("could not create font texture");
        font->mtl = NuMtlCreate(1);
        if (!font->mtl)
            NuErrorProlog(FNT_FILE, 446)("could not create font material");
        FNT_DIFFUSE(font);
        FNT_MATERIAL(font, tid);
        NuMemFreeFn(tex->bits, FNT_FILE, 457);
        NuMemFreeFn(tex, FNT_FILE, 458);
    }
    return font;
}

/* Emit opposite sprite corners for a glyph, or just advance for a missing glyph. */
static int NuFntPrintChar(char ch)
{
    NUFNTCHAR *glyph;
    int index, w, h;

    if (NuFntCur) {
        index = NuFntCur->chrix[(unsigned char)ch];
        if (index != FNT_MISSING) {
            glyph = &NuFntCur->chars[index];
            w = FNT_XSIZE(glyph->w - 1);
            h = FNT_YSIZE(glyph->h - 1);

            /* Each STQ register occupies four words, with its last word unused. */
            *FNT_STREAM.f32++ = glyph->x1;
            *FNT_STREAM.f32++ = glyph->y1;
            *FNT_STREAM.f32++ = 1.0f;
            FNT_STREAM.u32++;
            *FNT_STREAM.u32++ = crsr_x;
            *FNT_STREAM.u32++ = crsr_y;
            *FNT_STREAM.u32++ = 0;
            *FNT_STREAM.u32++ = 0;

            *FNT_STREAM.f32++ = glyph->x2;
            *FNT_STREAM.f32++ = glyph->y2;
            *FNT_STREAM.f32++ = 1.0f;
            FNT_STREAM.u32++;
            *FNT_STREAM.u32++ = crsr_x + w;
            *FNT_STREAM.u32++ = crsr_y + h;
            *FNT_STREAM.u32++ = 0;
            *FNT_STREAM.u32++ = 0;
        } else {
            w = FNT_XSIZE(NuFntCur->chars[0].w - 1);
        }
        return w;
    }
    return 0;
}

/* Draw formatted sprites, honouring line breaks and #...# pen changes. */
int NuFntPrintV(char *format, va_list args)
{
    char text[FNT_TEXT_SIZE];
    char *p, *code;
    char ch;
    int start_x, width, advance;
    int half, twice, index;

    vsprintf(text, format, args);
    NuFntPrintLength = 0;
    if (NuFntCur) {
        NuRndrStreamLink(rndrstream_2d);
        NuRndrStreamAddMtl(rndrstream_2d, NuFntCur->mtl);
        FNT_STREAM.voidptr = vpDmaTag_CntEx(FNT_STREAM.voidptr, FNT_VIF_FLUSHE, FNT_VIF_DIRECT);
        FNT_STREAM.dmatag[-1].mark = PS2_DMA_MARK_TEXTPRINT;
        /* DIRECT starts in the last word of the DMA tag. */
        FNT_STREAM.u32--;
        FNT_STREAM.voidptr = vtBeginDirect(FNT_STREAM.voidptr, 0);
        FNT_BEGIN_SPRITES();

        /* The original formats again after opening the packet. */
        vsprintf(text, format, args);
        start_x = crsr_x;
        width = 0;
        for (p = text; *p; p++) {
            switch (*p) {
            case '\n':
                NuFntPrintLength = MAX(NuFntPrintLength, width);
                width = 0;
                crsr_x = start_x;
                crsr_y += NuFntHeight;
                NuFntPrintHeight += NuFntHeight;
                break;
            case '\r':
                NuFntPrintLength = MAX(NuFntPrintLength, width);
                width = 0;
                crsr_x = 0;
                crsr_y += NuFntHeight;
                NuFntPrintHeight += NuFntHeight;
                break;
            case '\t':
                break;
            case '#':
                code = p + 1;
                half = 0;
                if (tolower(*code) == 'h') {
                    code++;
                    half = 1;
                }
                twice = 0;
                if (tolower(*code) == 'd') {
                    code++;
                    twice = 1;
                }
                index = 0;
                while (isdigit(*code)) {
                    index *= 10;
                    index += *code++ - '0';
                }
                if (*code == '#') {
                    if (index < num_colour_codes) {
                        FNT_PEN(colour_codes[index]);
                        if (half) {
                            fnt_fg_rgba[FNT_R] >>= 1;
                            fnt_fg_rgba[FNT_G] >>= 1;
                            fnt_fg_rgba[FNT_B] >>= 1;
                            fnt_fg_rgba[FNT_A] >>= 1;
                        }
                        if (twice) {
                            fnt_fg_rgba[FNT_R] <<= 1;
                            fnt_fg_rgba[FNT_G] <<= 1;
                            fnt_fg_rgba[FNT_B] <<= 1;
                            fnt_fg_rgba[FNT_A] <<= 1;
                        }
                        FNT_STREAM.voidptr = gsCloseGifPacket(FNT_STREAM.voidptr);
                        FNT_BEGIN_SPRITES();
                    }
                    p = code;
                    break;
                }
                /* An unterminated code starts with a literal '#'. */
            default:
                ch = *p;
                if (nufnt_upcase)
                    ch = toupper(ch);
                advance = NuFntPrintChar(ch);
                crsr_x += advance;
                width += advance;
                NuFntPrintLength = MAX(NuFntPrintLength, width);
                break;
            }
        }

        FNT_STREAM.voidptr = gsCloseGifPacket(FNT_STREAM.voidptr);
        FNT_STREAM.voidptr = vtCloseDirect(FNT_STREAM.voidptr);
        FNT_STREAM.voidptr = vpDmaTag_Close(FNT_STREAM.voidptr);
        rndrstream_free.voidptr = vpDmaTag_Next(FNT_STREAM.voidptr, NULL);
    }
    return NuFntPrintLength;
}

/* Draw formatted text and return its width, rounded through single precision. */
int NuFntPrint(char *format, ...)
{
    va_list args;
    float width;

    va_start(args, format);
    width = NuFntPrintV(format, args);
    va_end(args);
    return width;
}

/* Measure the formatted lines, skipping tabs and delimited pen codes. */
int NuFntPrintLenV(char *format, va_list args)
{
    char text[FNT_TEXT_SIZE];
    char *p, *code;
    unsigned char ch;
    int width = 0;

    NuFntPrintHeight = NuFntHeight;
    NuFntPrintLength = 0;
    if (NuFntCur) {
        vsprintf(text, format, args);
        for (p = text; *p; p++) {
            switch (*p) {
            case '\n':
            case '\r':
                NuFntPrintLength = MAX(NuFntPrintLength, width);
                NuFntPrintHeight += NuFntHeight;
                width = 0;
                break;
            case '\t':
                break;
            case '#':
                code = p + 1;
                if (tolower(*code) == 'h')
                    code++;
                if (tolower(*code) == 'd')
                    code++;
                while (isdigit(*code))
                    code++;
                if (*code == '#') {
                    p = code;
                    break;
                }
                /* An unterminated code starts with a literal '#'. */
            default:
                ch = *p;
                if (nufnt_upcase)
                    ch = toupper(ch);
                if (NuFntCur->chrix[ch] != FNT_MISSING)
                    width += FNT_XSIZE(NuFntCur->chars[NuFntCur->chrix[ch]].w - 1);
                else
                    width += FNT_XSIZE(NuFntCur->chars[0].w - 1);
                break;
            }
        }
        /* The original applies the extra shift only to the final line. */
        NuFntPrintLength = MAX(NuFntPrintLength, width << 4);
    }
    return NuFntPrintLength >> 4;
}

/* Measure formatted text with a variable argument list. */
int NuFntPrintLen(char *format, ...)
{
    va_list args;
    int width;

    va_start(args, format);
    width = NuFntPrintLenV(format, args);
    va_end(args);
    return width;
}

/* Measure the text, position the pen for the requested alignment and draw. */
int NuFntPrintEx(int x, int y, int align, char *format, ...)
{
    va_list args;
    int width;

    va_start(args, format);
    width = NuFntPrintLenV(format, args);
    switch (align) {
    case FNT_LEFT:
        FNT_MOVE(x, y);
        break;
    case FNT_RIGHT:
        FNT_MOVE(x - width, y);
        break;
    case FNT_CENTRE:
        FNT_MOVE(x - (width >> 1), y);
        break;
    }
    width = NuFntPrintV(format, args);
    va_end(args);
    return width;
}

/* Load and select the built-in font once, unless disabled. */
void NuFntInit(void)
{
    if (!no_default_font && !nufnt_init) {
        nufnt_init = 1;
        system_font = NuFntLoadMem(ariel16_fnt, sizeof(ariel16_fnt), ariel16_bmp);
        NuFntCur = system_font;
        NuFntHeight = FNT_YSIZE(NuFntCur->hi);
        NuFntBase = FNT_YSIZE(NuFntCur->bi);
    }
}

/* Release the system font and allow another initialisation. */
void NuFntClose(void)
{
    if (system_font)
        NuFntDestroy(system_font);
    system_font = NULL;
    nufnt_init = 0;
}

/* Select a font, defaulting to the system font, and scale its metrics. */
void NuFntSet(NUFNT *font)
{
    if (!font)
        font = system_font;
    NuFntCur = font;
    NuFntHeight = FNT_YSIZE(NuFntCur->hi);
    NuFntBase = FNT_YSIZE(NuFntCur->bi);
}

/* Set both scale factors and refresh the line height and baseline. */
void NuFntScale(int w, int h)
{
    scale_x = w;
    scale_y = h;
    NuFntHeight = FNT_YSIZE(NuFntCur->hi);
    NuFntBase = FNT_YSIZE(NuFntCur->bi);
}

/* Place the text baseline at the given screen coordinates. */
void NuFntMoveAbs(int x, int y)
{
    FNT_MOVE(x, y);
}

/* Offset the current drawing position. */
void NuFntMoveRel(int x, int y)
{
    crsr_x += x;
    crsr_y += y;
}

/* Return the glyph origin relative to the top left of the screen. */
void NuFntPos(int *x, int *y)
{
    *x = crsr_x - FNT_LEFT_EDGE;
    *y = crsr_y - FNT_TOP_EDGE;
}

/* Unpack the foreground colour into the four GS components. */
void NuFntSetPen(NUCOLOUR32 colour)
{
    FNT_PEN(colour);
}
