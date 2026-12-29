#include "nutex.h"
#include "nufile.h"
#include "numtl.h"
#include "nuvport.h"
#include "nustream.h"
#include "constants.h"

#define NUTEX_SOURCE "..\\nu2.ps2\\nu3d\\nutex.c"
#define NU_BMP_HEADER_BYTES 14
#define NUTEX_PAL4_COLOURS 16
#define NUTEX_PAL8_COLOURS 256
#define NU_TEX_FILTER_MIP 2
#define NU_TEX_LOD_FRAC_BITS 4
#define NU_TEX_PAGE_MIN 0.1f
#define NU_TEX_PAGE_MAX 0.9f
#define NU_TEX_PAGE_GAP 0.01f
#define NU_TEX_PREVIEW_X 16
#define NU_TEX_PREVIEW_Y 8
#define NU_TEX_NATIVE_VERSION 1
#define NU_TEX_DMA_ALIGNMENT 128
#define NU_TEX_ALIGN_DMA(n) (((n) + NU_TEX_DMA_ALIGNMENT - 1) & ~(NU_TEX_DMA_ALIGNMENT - 1U))
#define NU_GS_TEXFLUSH 0x3f
#define NU_GS_TEX1_1 0x14UL
#define NU_GS_TEX1_2 0x15UL
#define NU_GS_CLAMP_1 0x08UL
#define NU_GS_CLAMP_2 0x09UL

/* Our names for the GS TEX1 and CLAMP register fields used here. */
#define NU_GS_MXL_SHIFT 2
#define NU_GS_MMAG_SHIFT 5
#define NU_GS_MMIN_SHIFT 6
#define NU_GS_L_SHIFT 19
#define NU_GS_K_SHIFT 32
#define NU_GS_WMT_SHIFT 2

static int initialised = 0;
static NuTexInfo *tinfo = NULL;
static int tpid = 0;
int nutex_alloc_cnt = 0;
static PS2TEX_T *gst_curr = NULL;
static PS2TEX_T *gst_head = NULL;
static PS2TEX_T *gst_tail = NULL;
static int nutex_reserve_sp = 0;
int nutex_total_xfer_this_frame = 0;
int nutex_peak_xfer_per_frame = 0;

static int tex_allocmax;
static int gs_bottom;
static int nutex_reserve_stack[NU_TEX_MAX_RESERVES];
static int gs_tempaddr;

/* Reserve a free texture slot, wrapping around the table. Name is ours. */
static inline int AllocateTexture(void)
{
    int first = tpid;

    while (tinfo[tpid].used) {
        if (first == ++tpid)
            return -1;
        if (tpid >= tex_allocmax)
            tpid = 0;
    }
    ++nutex_alloc_cnt;
    return tpid;
}

/* Set up a texture table in caller-supplied memory. Name is ours. */
static inline void InitTextureTable(VARIPTR *buffer, int count)
{
    if (initialised)
        NuTexClose();

    ps2videoGetFreeMem(&gs_bottom, NULL);
    gs_botfree = gs_bottom;
    gs_top = NU_TEX_GS_BLOCKS;
    gs_ptr = gs_top;
    gst_curr = gst_head = gst_tail = NULL;

    buffer->intaddr = NU_ALIGN16(buffer->intaddr);
    tinfo = buffer->voidptr;
    memset(tinfo, 0, count * sizeof(NuTexInfo));
    buffer->intaddr += count * sizeof(NuTexInfo);
    tex_allocmax = count;
    tpid = 0;
    nutex_alloc_cnt = 0;
    initialised = 1;
}

/* Allocate the default texture table once and initialise it. */
void NuTexInit(void)
{
    static NuTexInfo *default_tinfo = NULL;
    VARIPTR buffer;

    if (!default_tinfo)
        default_tinfo = NuMemAllocFn(NU_TEX_DEFAULT_COUNT * sizeof(NuTexInfo), NUTEX_SOURCE, 484);
    buffer.voidptr = default_tinfo;
    InitTextureTable(&buffer, NU_TEX_DEFAULT_COUNT);
}

int txupload_on = 1;
int nutex_use_path3 = 0;
int nutex_display_lod = 0;

/* Turn the bottom-up bitmap into top-down scanlines. Name is ours. */
static inline void FlipBitmap(NUTEX *tex, unsigned char *row, int stride)
{
    unsigned char *top = tex->bits;
    unsigned char *bottom = top + NuTexImgSize(tex->type, tex->width, tex->height) - stride;

    while (top < bottom) {
        memcpy(row, top, stride);
        memcpy(top, bottom, stride);
        memcpy(bottom, row, stride);
        top += stride;
        bottom -= stride;
    }
}

/* Read a BMP into the caller's arena or the heap and sample RGB24 mip levels. */
NUTEX *NuTexReadBitmapMMEx(char *name, int mip_count, VARIPTR *buffer, VARIPTR *end)
{
    NuBmpFile filehdr;
    NuBmpInfo info;
    NuBmpColour pal[NUTEX_PAL8_COLOURS];
    NUTEX *tex = NULL;
    NUFILE file = NuFileOpen(name, NUFILE_READ);
    int start;
    int pal_size = 0;
    int stride, width, height, count, size;
    NuBmpColour *colour, pixel;
    int blue;
    unsigned char *row, *dest;
    int step, x, y;

    if (file) {
        if (buffer) {
            buffer->intaddr = NU_ALIGN16(buffer->intaddr);
            tex = buffer->voidptr;
            buffer->intaddr += sizeof(*tex);
            if (buffer->intaddr > end->intaddr)
                NuErrorProlog(NUTEX_SOURCE, 658)("Buffer overflow");
        } else {
            tex = NuMemAllocFn(sizeof(*tex), NUTEX_SOURCE, 661);
        }
        if (tex) {
            memset(tex, 0, sizeof(*tex));
            start = NuFilePos(file);
            NuFileRead(file, &filehdr.type, NU_BMP_HEADER_BYTES);
            NuFileRead(file, &info, sizeof(info));

            switch (info.bit_count) {
            case 32:
                tex->type = NUTEX_RGBA32;
                pal_size = 0;
                break;
            case 24:
                tex->type = NUTEX_RGB24;
                pal_size = 0;
                break;
            case 4:
                tex->type = NUTEX_PAL4;
                pal_size = NUTEX_PAL4_COLOURS * sizeof(*pal);
                NuFileRead(file, pal, pal_size);
                colour = pal;
                for (count = 0; count < NUTEX_PAL4_COLOURS; ++count) {
                    pixel = *colour;
                    blue = pixel.b;
                    pixel.b = pixel.r;
                    pixel.r = blue;
                    *colour++ = pixel;
                }
                break;
            case 8:
                tex->type = NUTEX_PAL8;
                NuFileRead(file, pal, sizeof(pal));
                pal_size = sizeof(pal);
                colour = pal;
                for (count = 0; count < NUTEX_PAL8_COLOURS; ++count) {
                    pixel = *colour;
                    blue = pixel.b;
                    pixel.b = pixel.r;
                    pixel.r = blue;
                    *colour++ = pixel;
                }
                break;
            default:
                NuErrorProlog(NUTEX_SOURCE, 709)("NuTexLoadBitmap:Bad BitCount <%d> on loading bitmap <%s>",
                                                 info.bit_count, name);
                break;
            }
            tex->width = info.width;
            tex->height = info.height;
            tex->mmcnt = mip_count + 1;
            stride = (tex->width * NuTexPixelSize(tex->type) + 7) / 8;

            width = tex->width;
            height = tex->height;
            size = 0;
            count = mip_count + 1;
            do {
                size += NuTexImgSize(tex->type, width, height);
                --count;
                width >>= 1;
                height >>= 1;
            } while (count);

            if (buffer) {
                buffer->intaddr = NU_ALIGN16(buffer->intaddr);
                tex->bits = buffer->voidptr;
                buffer->intaddr += size + pal_size;
                if (buffer->intaddr > end->intaddr)
                    NuErrorProlog(NUTEX_SOURCE, 730)("Buffer overflow");
            } else {
                tex->bits = NuMemAllocFn(size + pal_size, NUTEX_SOURCE, 733);
            }
            FlushCache(0);
            NuFileSeek(file, filehdr.offset, start);
            NuFileRead(file, tex->bits, NuTexImgSize(tex->type, tex->width, tex->height));

            if (buffer) {
                buffer->intaddr = NU_ALIGN16(buffer->intaddr);
                row = buffer->u8;
                buffer->intaddr += stride;
                if (buffer->intaddr > end->intaddr)
                    NuErrorProlog(NUTEX_SOURCE, 742)("Buffer overflow");
            } else {
                row = NuMemAllocFn(stride, NUTEX_SOURCE, 745);
            }
            FlipBitmap(tex, row, stride);
            if (!buffer)
                NuMemFreeFn(row, NUTEX_SOURCE, 760);

            dest = tex->bits;
            dest += NuTexImgSize(tex->type, tex->width, tex->height);
            step = 2;
            while (mip_count) {
                unsigned char *bits;

                --mip_count;
                bits = tex->bits;
                if (tex->type == NUTEX_RGB24) {
                    for (y = 0; y < tex->height; y += step) {
                        int line = y * tex->width * 3;
                        for (x = 0; x < tex->width; x += step) {
                            unsigned char *pixel = bits + (x * 3 + line);
                            *dest++ = pixel[0];
                            *dest++ = pixel[1];
                            *dest++ = pixel[2];
                        }
                    }
                } else {
                    NuErrorProlog(NUTEX_SOURCE, 781)("Doh");
                }
                step <<= 1;
            }
            if (pal_size) {
                tex->pal = (int *)((unsigned char *)tex->bits + size);
                memcpy(tex->pal, pal, pal_size);
            }
        }
        NuFileClose(file);
    }
    return tex;
}

/* Guess: scan for the maximum mip level. The memory loader discards
 * the result. With two zero dimensions the EE loop never finds a bit. */
static inline int BitmapMaxLevel(unsigned int width, unsigned int height)
{
    int dimension = width > height ? width : height;
    int bit = 31;

    while (!((dimension >> bit) & 1))
        --bit;
    return bit;
}

/* Load an in-memory BMP, retaining the palette byte order. */
NUTEX *NuTexReadBitmapMem(unsigned char *data)
{
    NuBmpFile filehdr;
    NuBmpInfo info;
    NuBmpColour pal[NUTEX_PAL8_COLOURS];
    VARIPTR cursor;
    unsigned char *row;
    int stride, size, pal_size = 0;
    NUTEX *tex = NuMemAllocFn(sizeof(*tex), NUTEX_SOURCE, 832);

    if (tex) {
        memset(tex, 0, sizeof(*tex));
        cursor.u8 = data;
        memcpy(&filehdr.type, cursor.u8, NU_BMP_HEADER_BYTES);
        cursor.u8 += NU_BMP_HEADER_BYTES;
        memcpy(&info, cursor.u8, sizeof(info));
        cursor.u8 += sizeof(info);

        switch (info.bit_count) {
        case 32:
            tex->type = NUTEX_RGBA32;
            break;
        case 24:
            tex->type = NUTEX_RGB24;
            break;
        case 4:
            tex->type = NUTEX_PAL4;
            memcpy(pal, cursor.u8, NUTEX_PAL4_COLOURS * sizeof(*pal));
            pal_size = NUTEX_PAL4_COLOURS * sizeof(*pal);
            break;
        case 8:
            tex->type = NUTEX_PAL8;
            pal_size = sizeof(pal);
            memcpy(pal, cursor.u8, sizeof(pal));
            break;
        default:
            NuErrorProlog(NUTEX_SOURCE, 871)("NuTexLoadBitmap:Bad BitCount <%d> on loading memory bitmap",
                                            info.bit_count);
            break;
        }

        tex->width = info.width;
        tex->height = info.height;
        BitmapMaxLevel(tex->width, tex->height);
        tex->mmcnt = 0;
        stride = (tex->width * NuTexPixelSize(tex->type) + 7) / 8;
        size = NuTexImgSize(tex->type, tex->width, tex->height);
        tex->bits = NuMemAllocFn(size + pal_size, NUTEX_SOURCE, 886);
        FlushCache(0);
        memcpy(tex->bits, data + filehdr.offset, size);
        row = NuMemAllocFn(stride, NUTEX_SOURCE, 892);
        FlipBitmap(tex, row, stride);
        NuMemFreeFn(row, NUTEX_SOURCE, 902);
        if (pal_size) {
            tex->pal = (int *)((unsigned char *)tex->bits + NuTexImgSize(tex->type, tex->width, tex->height));
            memcpy(tex->pal, pal, pal_size);
        }
    }
    return tex;
}

/* Start a direct GIF packet inside an open VIF DMA tag. Name is ours. */
#define BeginTexturePacket(ptr) \
    ptr = vtBeginDirect(ptr.viftag - 1, 0); \
    ptr = gsBeginGifPacket(ptr.voidptr, 0, 1, 0, 0, 0, 1, NU_GIF_AD)

/* Finish the GIF packet, VIF direct command and DMA tag. Name is ours. */
#define EndTexturePacket(ptr) \
    ptr = gsCloseGifPacket(ptr.voidptr); \
    ptr = vtCloseDirect(ptr.voidptr); \
    ptr = vpDmaTag_Close(ptr.voidptr)

/* Select a framebuffer texture and publish its dimensions. */
VARIPTR NuTexSetRenderTarget(VARIPTR ptr, int tid)
{
    if (tinfo[tid - 1].used) {
        NuTexInfo *info = &tinfo[tid - 1];
        int addr;

        ptr = vpDmaTag_CntEx(ptr.voidptr, NU_VIF_FLUSHA, NU_VIF_DIRECT);
        ptr.dmatag[-1].mark = PS2_DMA_MARK_BEGINSCENE_FBT;
        BeginTexturePacket(ptr);

        addr = info->platform.ps2.tbp[0];
        if (!addr)
            addr = info->platform.ps2.temp_addr;
        if (!addr)
            addr = gs_botfree;
        cur_rt.FBP = addr >> NU_GS_PAGE_SHIFT;
        cur_rt.FBW = info->platform.ps2.tbw[0];
        cur_rt.PSM = info->platform.ps2.psm;

        *ptr.u64++ = 0;
        *ptr.u64++ = NU_GS_TEXFLUSH;
        *ptr.u64++ = cur_rt.FBP | (cur_rt.FBW << NU_GS_FBW_SHIFT) |
                     (cur_rt.PSM << NU_GS_PSM_SHIFT) |
                     ((unsigned long)cur_rt.FBMSK << NU_GS_FBMSK_SHIFT);
        *ptr.u64++ = NU_GS_FRAME_1;
        EndTexturePacket(ptr);

        nurndr_pixel_width = info->tex.width;
        nurndr_pixel_height = info->tex.height;
        nurndr_pixel_p2w = info->platform.ps2.p2w;
        nurndr_pixel_p2h = info->platform.ps2.p2h;
    }
    return ptr;
}

/* Build a texture with optional externally allocated upload data. */
int NuTexCreateEx(NUTEX *tex, VARIPTR *buffer, VARIPTR *end)
{
    int id;

    NuDisableVBlank();
    id = AllocateTexture();
    if (id >= 0) {
        memset(&tinfo[id], 0, sizeof(NuTexInfo));
        if (tex)
            tinfo[id].tex = *tex;
        if (buffer)
            NuMemSetExternal(buffer, end);
        if (NuPs2TxCreate(&tinfo[id].tex, &tinfo[id].platform.ps2)) {
            tinfo[id].tex.bits = NULL;
            tinfo[id].used = -1;
            if (buffer) {
                tinfo[id].external = -1;
                NuMemSetExternal(NULL, NULL);
            } else {
                tinfo[id].external = !tex;
            }
            NuEnableVBlank();
            return id + 1;
        }
        if (buffer)
            NuMemSetExternal(NULL, NULL);
    }
    NuEnableVBlank();
    NuErrorProlog(NUTEX_SOURCE, 1071)("Unable to allocate texture");
    return 0;
}

/* Build a stream texture. The original tests tex for NULL after copying *tex. */
int NuTexCreateStream(NUTEX *tex)
{
    int id = AllocateTexture();

    if (id >= 0) {
        tinfo[id].tex = *tex;
        if (NuPs2TxCreate(tex, &tinfo[id].platform.ps2)) {
            tinfo[id].tex.bits = NULL;
            tinfo[id].used = -1;
            tinfo[id].external = !tex;
            return id + 1;
        }
    }
    return 0;
}

/* Upload the texture or just its palette, wrapping the GS cursor if needed. */
VARIPTR NuTexAccomodate(VARIPTR ptr, int tid, int first_level)
{
    NuTexInfo *info;
    PS2TEX_T *tx = NULL;

    if (tid <= 0)
        return ptr;

    if (txupload_on) {
        info = &tinfo[tid - 1];

        if (info->used) {
            tx = &info->platform.ps2;
            if (info->tex.type < NUTEX_RT8) {
                if (gs_ptr - tx->blocks < gs_botfree) {
                    gs_ptr = gs_top;
                    gst_curr = gst_head;
                }
                ptr = NuPs2TxGenUpload(ptr.voidptr, tx, gs_ptr, first_level);
                tx->uploaded = 1;
                gs_ptr -= tx->blocks;
            }
        } else {
            NuErrorProlog(NUTEX_SOURCE, 1358)("Attempted to accomodate released texture");
        }
    } else {
        info = &tinfo[tid - 1];

        if (info->used) {
            if (info->tex.type <= NUTEX_RT8H || info->tex.type == NUTEX_RTT8H) {
                tx = &info->platform.ps2;
                gst_curr = gst_head;
            } else {
                return ptr;
            }
        }
        gs_ptr = gs_top;
        ptr = NuPs2TxUploadPal(ptr.voidptr, tx, gs_ptr);
        tx->uploaded = 1;
    }
    return ptr;
}

/* Replace the palette in an existing texture's upload data. */
void NuTexPalChange(int tid, int *pal)
{
    if (tid > 0)
        NuPs2ChangeTexPal(&tinfo[tid - 1].platform.ps2, pal);
}

/* Set a palette for the current stream only. */
void NuTexPalChangeStreamTemp(int tid, int *pal)
{
    if (tid > 0)
        NuPs2ChangeTexPalStreamTemp(&tinfo[tid - 1].platform.ps2, pal);
}

/* Write state for a texture ID or a negative surface ID. */
VARIPTR NuTexSet(VARIPTR ptr, int tid, char context)
{
    if (tid > 0) {
        if (tinfo[tid - 1].used) {
            PS2TEX_T *tx = &tinfo[tid - 1].platform.ps2;

            ptr = vpDmaTag_CntEx(ptr.voidptr, NU_VIF_FLUSHA, NU_VIF_DIRECT);
            ptr.dmatag[-1].mark = PS2_DMA_MARK_TXTRSET;
            BeginTexturePacket(ptr);
            ptr = Ps2TxSetStateData(ptr, tx, NULL, context);
            EndTexturePacket(ptr);
        } else {
            NuErrorProlog(NUTEX_SOURCE, 1517)("Attempted to set released texture");
        }
    } else if (tid < 0) {
        ptr = vpDmaTag_CntEx(ptr.voidptr, NU_VIF_FLUSH, NU_VIF_DIRECT);
        BeginTexturePacket(ptr);
        ptr = Ps2TxSetSurfaceStateData(ptr, tid);
        EndTexturePacket(ptr);
    }
    return ptr;
}

/* Write texture state with a palette taken from another slot. */
VARIPTR NuTexSetPal(VARIPTR ptr, int tid, int palid, char context)
{
    if (tid > 0 && palid > 0) {
        if (tinfo[tid - 1].used) {
            PS2TEX_T *tx = &tinfo[tid - 1].platform.ps2;
            PS2TEX_T *pal = &tinfo[palid - 1].platform.ps2;

            ptr = vpDmaTag_CntEx(ptr.voidptr, NU_VIF_FLUSHA, NU_VIF_DIRECT);
            ptr.dmatag[-1].mark = PS2_DMA_MARK_TXTRSET;
            BeginTexturePacket(ptr);
            ptr = Ps2TxSetStateData(ptr, tx, pal, context);
            EndTexturePacket(ptr);
        } else {
            NuErrorProlog(NUTEX_SOURCE, 1559)("Attempted to set released texture");
        }
    }
    return ptr;
}

/* Choose the GS texture function for this texture. */
void NuTexSetTFXMode(int tid, int mode)
{
    if (tid > 0)
        Ps2TxSetTFXMode(&tinfo[--tid].platform.ps2, mode);
}

/* Test the formats considered translucent by the preview and query. Name is ours. */
static inline int TextureHasAlpha(int tid)
{
    if (--tid >= 0) {
        NUTEXTYPE type = tinfo[tid].tex.type;

        if (type == NUTEX_RGBA16 || type == NUTEX_RGBA32 ||
            type == NUTEX_PAL4 || type == NUTEX_PAL8 ||
            type == NUTEX_PAL4_S || type == NUTEX_PAL8_S)
            return 1;
    }
    return 0;
}

/* Draw a page of previews using reusable materials. */
void NuTexDisplayTexturePage(int page, int alpha, float depth)
{
    static NUMTL *pgmtl[NU_TEX_PAGE_SLOTS];
    static int done = 0;
    NURECT rect;
    float x, y, w, h, row_height;
    int i, slot;

    if (!done) {
        for (slot = NU_TEX_PAGE_SLOTS - 1; slot >= 0; --slot)
            pgmtl[slot] = NULL;
        done = 1;
    }

    x = y = NU_TEX_PAGE_MIN;
    slot = 0;
    i = 0;
    row_height = 0.0f;
    for (; page >= 0 && i < tex_allocmax; ++i) {
        NuTexInfo *info = &tinfo[i];

        if (info->used) {
            w = NuVpVirtualWidth(info->tex.width * NU_TEX_PREVIEW_X);
            h = NuVpVirtualHeight(info->tex.height * NU_TEX_PREVIEW_Y);
            row_height = row_height < h ? h : row_height;
            if (x + w >= NU_TEX_PAGE_MAX) {
                x = NU_TEX_PAGE_MIN;
                y += row_height + NU_TEX_PAGE_GAP;
                row_height = 0.0f;
            }
            if (y + h >= NU_TEX_PAGE_MAX || slot >= NU_TEX_PAGE_SLOTS) {
                y = NU_TEX_PAGE_MIN;
                slot = 0;
                --page;
            }
            row_height = row_height < h ? h : row_height;
            if (page == 0) {
                NUMTL *mtl;

                if (!pgmtl[slot])
                    pgmtl[slot] = NuMtlCreate(1);
                pgmtl[slot]->attrib.alpha = TextureHasAlpha(i + 1) ? alpha : 0;
                pgmtl[slot]->attrib.filter = NU_TEX_FILTER_MIP;
                pgmtl[slot]->attrib.zmode = PS2_ZMODE_DISABLED;
                pgmtl[slot]->attrib.colour = 1;
                mtl = pgmtl[slot];
                mtl->ambient.r = mtl->ambient.g = mtl->ambient.b = 1.0f;
                mtl->diffuse.r = mtl->diffuse.g = mtl->diffuse.b = 1.0f;
                mtl->tid = i + 1;
                mtl->L = 0;
                pgmtl[slot]->K = nutex_display_lod << NU_TEX_LOD_FRAC_BITS;
                NuMtlUpdate(pgmtl[slot]);

                rect.x = x;
                rect.y = y;
                rect.w = w;
                rect.h = h;
                rect.depth = depth;
                rect.uvtl[0] = rect.uvtl[1] = 0.0f;
                rect.uvbr[0] = rect.uvbr[1] = 1.0f;
                rect.mtl = pgmtl[slot++];
                NuRndrRect(&rect);
            }
            x += w + NU_TEX_PAGE_GAP;
        }
    }
}

int sys_mm_k = -69;
int sys_mm_l = 0;

/* Check if the native stream includes a palette. Name is ours. */
static inline int NativeHasPalette(NUTEXTYPE type)
{
    return type >= NUTEX_PAL4 && type <= NUTEX_PAL8_S;
}

/* Serialize selected sections of a native texture, including DMA alignment. */
int NuTexRecoverNativeDataEx(int tid, unsigned char *data, int size,
                             int header, int palette, int images)
{
    NuTexInfo *info;
    PS2TEX_T *tx;
    /* The original only sets the output cursor when writing a header. */
    unsigned char *cursor;
    unsigned char *end;
    int i;

    if (tinfo[tid - 1].used) {
        end = data + size;
        info = &tinfo[tid - 1];
        tx = &info->platform.ps2;
        if (header) {
            NuNativeTex *hdr = (NuNativeTex *)data;
            hdr->version = NU_TEX_NATIVE_VERSION;
            hdr->reserved = 0;
            hdr->width = info->tex.width;
            hdr->height = info->tex.height;
            hdr->type = info->tex.type;
            hdr->psm = tx->psm;
            hdr->upload_psm = tx->upload_psm;
            hdr->blocks = tx->blocks;
            hdr->levels = tx->levels;
            hdr->tcc = tx->tcc;
            cursor = data + sizeof(*hdr);
        }
        if (palette && NativeHasPalette(info->tex.type)) {
            NuNativePal *pal = (NuNativePal *)cursor;

            cursor += sizeof(*pal);
            pal->size = NU_ALIGN16(tx->palette_size);
            pal->gs_size = tx->palette_gs_size;
            pal->cbw = tx->cbw;
            pal->cpsm = tx->cpsm;
            memcpy(cursor, tx->palette, pal->size);
            cursor += pal->size;
            pal->size += sizeof(*pal);
            if (cursor >= end)
                NuErrorProlog(NUTEX_SOURCE, 1791)("Recovery buffer overflow");
        }
        if (images) {
            for (i = 0; i < tx->levels; ++i) {
                NuNativeImage *image = (NuNativeImage *)cursor;

                cursor += sizeof(*image);
                image->size = NU_ALIGN16(tx->image_size[i]);
                image->gs_size = tx->gs_size[i];
                image->tbw = tx->tbw[i];
                image->dbw = tx->dbw[i];
                image->skip = NU_TEX_ALIGN_DMA((unsigned int)cursor) - (unsigned int)cursor;
                if (nutex_use_path3) {
                    if (!image->skip)
                        image->skip = NU_TEX_DMA_ALIGNMENT;
                    image->skip -= sizeof(sceDmaTag);
                }
                if (image->skip) {
                    memset(cursor, 0, image->skip);
                    cursor += image->skip;
                }
                memcpy(cursor, tx->image[i], image->size);
                cursor += image->size;
                image->size += sizeof(*image);
                if (cursor >= end)
                    NuErrorProlog(NUTEX_SOURCE, 1824)("Recovery buffer overflow");
            }
        }
        return cursor - data;
    }
    return 0;
}

/* Read the common native palette header and reference its DMA data. Name is ours. */
static inline unsigned char *ReadNativePalette(PS2TEX_T *tx, unsigned char *cursor)
{
    NuNativePal *pal = (NuNativePal *)cursor;

    tx->palette = (sceDmaTag *)(pal + 1);
    tx->palette_gs_size = pal->gs_size;
    tx->cbw = pal->cbw;
    tx->cpsm = pal->cpsm;
    tx->palette_size = pal->size - sizeof(*pal);
    return cursor + pal->size;
}

/* Calculate the exponent stored in TEX0. Name is ours. */
static inline int TexturePower(int size)
{
    int power = 0;

    while (size > 1) {
        size >>= 1;
        ++power;
    }
    return power;
}

/* Create a texture referencing the supplied native stream in place. */
int NuTexCreateNative(void *tex)
{
    int id = AllocateTexture();
    NuNativeTex *hdr = tex;
    NUTEX *texture;
    PS2TEX_T *tx;
    unsigned char *cursor;
    int i;

    if (id >= 0) {
        if (hdr->version == 0) {
            NuNativeTex0 *old = tex;
            cursor = (unsigned char *)(old + 1);

            tinfo[id].used = -1;
            tinfo[id].external = -1;
            texture = &tinfo[id].tex;
            tx = &tinfo[id].platform.ps2;
            texture->type = old->type;
            texture->width = old->width;
            texture->height = old->height;
            texture->mmcnt = old->levels - 1;
            texture->bits = NULL;
            texture->pal = NULL;
            memset(tx, 0, sizeof(*tx));
            tx->levels = old->levels;
            tx->psm = old->psm;
            tx->upload_psm = old->psm;
            tx->tcc = old->tcc;
            tx->blocks = old->blocks;

            if (NativeHasPalette(texture->type))
                cursor = ReadNativePalette(tx, cursor);
            for (i = 0; i < old->levels; ++i) {
                NuNativeImage0 *image = (NuNativeImage0 *)cursor;

                tx->image[i] = (sceDmaTag *)(cursor + sizeof(*image) + image->skip);
                tx->gs_size[i] = image->gs_size;
                tx->tbw[i] = image->tbw;
                tx->dbw[i] = image->tbw;
                tx->image_size[i] = image->size - sizeof(*image);
                cursor += image->size + image->skip;
            }
            tx->p2w = TexturePower(texture->width);
            tx->p2h = TexturePower(texture->height);
            return id + 1;
        }
        if (hdr->version == NU_TEX_NATIVE_VERSION) {
            cursor = (unsigned char *)(hdr + 1);
            tinfo[id].used = -1;
            tinfo[id].external = -1;
            texture = &tinfo[id].tex;
            tx = &tinfo[id].platform.ps2;
            texture->type = hdr->type;
            texture->width = hdr->width;
            texture->height = hdr->height;
            texture->mmcnt = hdr->levels - 1;
            texture->bits = NULL;
            texture->pal = NULL;
            memset(tx, 0, sizeof(*tx));
            tx->levels = hdr->levels;
            tx->psm = hdr->psm;
            tx->upload_psm = hdr->upload_psm;
            tx->tcc = hdr->tcc;
            tx->blocks = hdr->blocks;

            if (NativeHasPalette(texture->type))
                cursor = ReadNativePalette(tx, cursor);
            for (i = 0; i < hdr->levels; ++i) {
                NuNativeImage *image = (NuNativeImage *)cursor;

                tx->image[i] = (sceDmaTag *)(cursor + sizeof(*image) + image->skip);
                tx->gs_size[i] = image->gs_size;
                tx->tbw[i] = image->tbw;
                tx->dbw[i] = image->dbw;
                tx->image_size[i] = image->size - sizeof(*image);
                cursor += image->size + image->skip;
            }
            tx->p2w = TexturePower(texture->width);
            tx->p2h = TexturePower(texture->height);
            return id + 1;
        }
    }
    return 0;
}

/* Write mipmapping, filtering and texture coordinate clamping state. */
VARIPTR NuTexWriteMaterialSettings(VARIPTR ptr, NUMTL *mtl)
{
    static int tcaddr[] = { 0, 1, 0, 0 };
    static int mmag[] = { 0, 1, 1, 0 };
    static int mmin[] = { 0, 1, 5, 4 };
    int k, l, filter, max_level;

    if (numtl_force_mipmap) {
        k = sys_mm_k;
        l = sys_mm_l;
    } else {
        k = mtl->K;
        l = mtl->L;
    }
    filter = mtl->attrib.filter;
    if (mtl->tid > 0) {
        PS2TEX_T *tx = &tinfo[mtl->tid - 1].platform.ps2;
        max_level = filter == NU_TEX_FILTER_MIP ? tx->levels - 1 : 0;
    }
    else
        max_level = 0;

    *ptr.u64++ = 1;
    *ptr.u64++ = NU_GS_TEXFLUSH;
    *ptr.u64++ = ((unsigned long)MAX(max_level, 0) << NU_GS_MXL_SHIFT) |
                 ((unsigned long)mmag[filter] << NU_GS_MMAG_SHIFT) |
                 ((unsigned long)mmin[filter] << NU_GS_MMIN_SHIFT) |
                 ((unsigned long)l << NU_GS_L_SHIFT) | ((unsigned long)k << NU_GS_K_SHIFT);
    if (mtl->context)
        *ptr.u64++ = NU_GS_TEX1_2;
    else
        *ptr.u64++ = NU_GS_TEX1_1;
    *ptr.u64++ = (unsigned long)tcaddr[mtl->attrib.utc] |
                 ((unsigned long)tcaddr[mtl->attrib.vtc] << NU_GS_WMT_SHIFT);
    if (mtl->context)
        *ptr.u64++ = NU_GS_CLAMP_2;
    else
        *ptr.u64++ = NU_GS_CLAMP_1;
    return ptr;
}

int gs_top = 0;
int gs_ptr = 0;
int gs_botfree = 0;

/* Return the table space needed for count textures. */
int NuTexGetSysBuffSize(int count)
{
    return count * sizeof(NuTexInfo);
}

/* Initialise the GS pool and carve a texture table out of the caller's buffer. */
void NuTexInitEx(VARIPTR *buffer, int count)
{
    InitTextureTable(buffer, count);
}

/* Free images and release active texture slots. */
void NuTexClose(void)
{
    int i;

    for (i = 0; i < tex_allocmax; ++i) {
        if (tinfo[i].tex.bits) {
            NuMemFreeFn(tinfo[i].tex.bits, NUTEX_SOURCE, 501);
            tinfo[i].tex.bits = NULL;
        }
        if (tinfo[i].used)
            NuTexDestroy(i + 1);
    }
    tpid = 0;
    nutex_alloc_cnt = 0;
    initialised = 0;
}

/* Reserve page-aligned GS memory and save the old lower bound. */
int NuTexReserve(int size)
{
    int addr;

    if (nutex_reserve_sp >= NU_TEX_MAX_RESERVES)
        return 0;

    size += NU_TEX_BLOCK_BYTES - 1;
    size /= NU_TEX_BLOCK_BYTES;
    nutex_reserve_stack[nutex_reserve_sp++] = gs_botfree;
    addr = NU_TEX_PAGE_ALIGN(gs_botfree);
    gs_botfree = addr + size;
    return addr;
}

/* Pop the last GS reservation. */
void NuTexUnReserve(void)
{
    if (nutex_reserve_sp)
        gs_botfree = nutex_reserve_stack[--nutex_reserve_sp];
}

/* Load a bitmap without generating additional mip levels. */
NUTEX *NuTexReadBitmap(char *name)
{
    return NuTexReadBitmapMMEx(name, 0, NULL, NULL);
}

/* Load a bitmap and its requested mip levels using heap storage. */
NUTEX *NuTexReadBitmapMM(char *name, int mip_count)
{
    return NuTexReadBitmapMMEx(name, mip_count, NULL, NULL);
}

/* Create a texture using the default allocator. */
int NuTexCreate(NUTEX *tex)
{
    return NuTexCreateEx(tex, NULL, NULL);
}

/* Release owned storage and mark the slot free. */
void NuTexDestroy(int tid)
{
    --tid;
    if (tid >= 0) {
        if (!tinfo[tid].external) {
            if (tinfo[tid].tex.bits) {
                NuMemFreeFn(tinfo[tid].tex.bits, NUTEX_SOURCE, 1113);
                tinfo[tid].tex.bits = NULL;
            }
            NuPs2TxDestroy(&tinfo[tid].platform.ps2);
        }
        tinfo[tid].used = 0;
        nutex_alloc_cnt--;
    }
}

/* Add a texture reference and return the new count. */
int NuTexRef(int tid)
{
    if (--tid >= 0)
        return ++tinfo[tid].refs;
    return 0;
}

/* Drop a texture reference and return the new count. */
int NuTexUnRef(int tid)
{
    if (--tid >= 0)
        return --tinfo[tid].refs;
    return 0;
}

/* Look up the texture format. */
NUTEXTYPE NuTexType(int tid)
{
    if (--tid >= 0)
        return tinfo[tid].tex.type;
    return 0;
}

/* Look up the texture width. */
int NuTexWidth(int tid)
{
    if (--tid >= 0)
        return tinfo[tid].tex.width;
    return 0;
}

/* The original height query also reads the width field. */
int NuTexHeight(int tid)
{
    if (--tid >= 0)
        return tinfo[tid].tex.width;
    return 0;
}

/* Test for an RGBA or indexed texture. */
int NuTexHasAlpha(int tid)
{
    return TextureHasAlpha(tid);
}

/* Return the alpha precision of a direct colour format. */
int NuTexAlphaBits(NUTEXTYPE type)
{
    switch (type) {
    case NUTEX_RGB16:
    case NUTEX_RGB24:
        return 0;
    case NUTEX_RGBA16:
        return 4;
    case NUTEX_RGBA32:
        return 8;
    }
    return 0;
}

/* Return the number of bits in one source pixel. */
int NuTexPixelSize(NUTEXTYPE type)
{
    switch (type) {
    case NUTEX_PAL4:
        return 4;
    case NUTEX_PAL8:
    case NUTEX_NRMBUMP8:
        return 8;
    case NUTEX_RGB16:
    case NUTEX_RGBA16:
        return 16;
    case NUTEX_RGB24:
        return 24;
    case NUTEX_RGBA32:
        return 32;
    }
    return 0;
}

/* Return the packed byte count of a single image. */
int NuTexImgSize(NUTEXTYPE type, int width, int height)
{
    return width * height * NuTexPixelSize(type) >> 3;
}

/* Sum the base image and the requested smaller mip levels. */
int NuTexImgSizeMM(NUTEXTYPE type, int width, int height, int mip_count)
{
    int size = NuTexImgSize(type, width, height);
    int i;

    i = 0;
    while (i < mip_count) {
        ++i;
        size += ((width >> i) * (height >> i) * NuTexPixelSize(type)) >> 3;
    }
    return size;
}

/* Return the byte count of the source palette. */
int NuTexPalSize(NUTEXTYPE type)
{
    switch (type) {
    case NUTEX_PAL8:
    case NUTEX_NRMBUMP8:
        return NUTEX_PAL8_COLOURS * sizeof(int);
    case NUTEX_PAL4:
        return NUTEX_PAL4_COLOURS * sizeof(int);
    }
    return 0;
}

/* Recover the complete native texture. */
int NuTexRecoverNativeData(int tid, unsigned char *data, int size)
{
    return NuTexRecoverNativeDataEx(tid, data, size, 1, 1, 1);
}

/* Load and register native data, counting the buffer alignment adjustment. */
int NuTexReadNative(char *name, unsigned char *buffer, int size, int *used)
{
    int align = -((unsigned int)buffer & NU_ALIGN_MASK) & NU_ALIGN_MASK;
    int bytes;

    buffer += align;
    bytes = align + NuFileLoadBuffer(name, buffer, size - align);
    if (bytes) {
        if (used)
            *used = bytes;
        return NuTexCreateNative(buffer);
    }
    return 0;
}

/* Return either or both texture descriptors for a live ID. */
int NuTexGetPointers(int tid, NUTEX **tex, PS2TEX_T **ps2)
{
    --tid;
    if (tid >= 0 && tinfo[tid].used) {
        if (tex)
            *tex = &tinfo[tid].tex;
        if (ps2)
            *ps2 = &tinfo[tid].platform.ps2;
        return 1;
    }
    if (tex)
        *tex = NULL;
    if (ps2)
        *ps2 = NULL;
    return 0;
}

/* Reset temporary allocation to the end of the reserved GS area. */
void NuTexFlushTemp(void)
{
    gs_tempaddr = gs_botfree;
}

/* Assign a GS block address to the texture. */
void NuTexAssignAddr(int tid, int addr)
{
    if (tid > 0) {
        --tid;
        tinfo[tid].platform.ps2.temp_addr = addr;
    }
}

/* Allocate a page-aligned address for a temporary texture. */
void NuTexAssignTempAddr(int tid)
{
    if (tid > 0) {
        --tid;
        gs_tempaddr = NU_TEX_PAGE_ALIGN(gs_tempaddr);
        tinfo[tid].platform.ps2.temp_addr = gs_tempaddr;
        gs_tempaddr += tinfo[tid].platform.ps2.image_size[0];
    }
}

/* Return the recorded space requirement of an image level. */
int NuTexGetReqSize(int tid, int level)
{
    if (tid > 0)
        return tinfo[--tid].platform.ps2.image_size[level];
    return 0;
}

/* Reuse another texture's temporary address. */
void NuTexCloneTempAddr(int tid, int source)
{
    if (tid > 0 && source > 0) {
        --tid;
        --source;
        tinfo[tid].platform.ps2.temp_addr = tinfo[source].platform.ps2.temp_addr;
    }
}

/* Use the current Z buffer as the texture's temporary storage. */
void NuTexCloneZbufferAddr(int tid)
{
    sceGsZbuf zbuf;

    if (tid > 0) {
        --tid;
        NuPs2GetCurrentZBuffer(&zbuf);
        tinfo[tid].platform.ps2.temp_addr = (int)zbuf.ZBP * NU_TEX_PAGE_BLOCKS;
    }
}

/* Build TEX0. The original tests the palette slot before applying its fallback. */
unsigned long NuTexGetTex0(int tid, int palid)
{
    --tid;
    --palid;
    if (tid >= 0 && tinfo[tid].used && tinfo[palid].used) {
        PS2TEX_T *tx = &tinfo[tid].platform.ps2;
        return Ps2TxGetTex0(tx, palid >= 0 ? &tinfo[palid].platform.ps2 : tx);
    }
    return 0;
}

/* Accommodate a texture with the stream's own GS allocation cursor. */
void NuTexAccomodateRS(RNDRSTREAM *rs, int tid, int first_level)
{
    gs_ptr = rs->gs_ptr;
    rs->ptr = NuTexAccomodate(rs->ptr, tid, first_level);
    rs->gs_ptr = gs_ptr;
}

/* Bind a texture as the Z buffer and emit the stream state. */
VARIPTR NuTexSetZBuffer(VARIPTR ptr, int tid)
{
    if (tinfo[tid - 1].used) {
        NuTexInfo *info = &tinfo[tid - 1];
        int addr = info->platform.ps2.tbp[0];

        NuRndrStreamSetZBState(addr ? addr : gs_botfree, info->platform.ps2.psm, 0);
        ptr = NuRndrStreamAddZBState(ptr, 1);
    }
    return ptr;
}

/* Get the base GS address of a live texture, falling back to free memory. */
int NuTexGetTextAddr(int tid)
{
    if (tinfo[tid - 1].used) {
        NuTexInfo *info = &tinfo[tid - 1];
        int addr = info->platform.ps2.tbp[0];

        if (!addr)
            addr = gs_botfree;
        return addr;
    }
    return 0;
}

/* Override a temporary texture's address. */
void NuTexSetTempAddr(int tid, int addr)
{
    if (tid > 0) {
        --tid;
        tinfo[tid].platform.ps2.temp_addr = addr;
    }
}
