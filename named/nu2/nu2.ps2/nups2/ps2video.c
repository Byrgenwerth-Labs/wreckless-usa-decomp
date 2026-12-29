#include "ps2video.h"

#define BAR_WIDTH 0.025f
#define BAR_TOP 0.05f
#define BAR_X(i) ((int)((int)(PS2_REZ_W * BAR_WIDTH) * ((i) + 1) * 3 + PS2_REZ_W * BAR_WIDTH * 0.5f) << 4)
#define FONT_CENTRE 2
#define TIMER_DELTA(t) ((t) + ((t) > TIMER_MASK) * TIMER_MASK)
#define INTC_RETURN() asm("sync.l\n\tei")

sceDmaChan *dmachan_vif1 = NULL;
int nuvideo_global_vbcnt = 0;
int nuvideo_global_framerate = NTSC_RATE;
NuTimeBars *sys_tb = NULL;
int tb_peak_reset = 0;
unsigned int def_cols[TB_SLOTS] = {
    0x00000040, 0x22222240, 0x00004440, 0x00008840,
    0x44000040, 0x88000040, 0x44004440, 0x88008840,
    0x00440040, 0x00880040, 0x00444440, 0x00888840,
    0x44440040, 0x88880040, 0x44444440, 0x88888840
};
int framestarttime = 0, frameendtime = 0;
u_int frametime = 0;
int PS2_REZ_W = 0, PS2_REZ_H = 0, PS2_VCNTR_X = 0, PS2_VCNTR_Y = 0;
int auto_screen_swap_enabled = 0, ps2video_novsync = 0, nuvideo_in_vb = 0;
NuVideoSettings videocfg = { 0 };
int nusound_irx_loaded = 0;
int vbe_set = 0;
NUINTHANDLER *vbe_chain = NULL;
int vbe_dis_cnt = 0, vbs_set = 0;
NUINTHANDLER *vbs_chain = NULL;
int vbs_dis_cnt = 0, all_handlers_initialised = 0;
int hold_last_chain = 0, channel1_waiting = 0, channel2_waiting = 0;
int ch2_ends = 0, ch1_waits = 0;
int gs_dma_countdownval = GS_DMA_INTERVAL, gs_dma_countdown = GS_DMA_INTERVAL;
int max_avi_frame_cnt = 1200, AVI_REZ_W = 720, AVI_REZ_H = 480;
int avi_framerate = 30, avi_framescale = 1;
int frame_start_wait = 0;
int crta = 1, crtb = VIDEO_NTSC, crtc = 1;
int ps2video_ignore_frameout = 0;
int ps2_video_fmt = 0, ps2_zb_fmt = 0, ps2_video_size = 0;
sceGsDBuffDc ps2video_display_cfg __attribute__((aligned(16))) = { 0 };
int nuvideo_progressive_scan = 0;

int odev, frame, threadid, invbi;
int nu_intc_vif1, nu_intc_vblank_e, nu_intc_vblank_s;
int nu_dmac_vif1, nu_dmac_gif;
int displayx[2], displayy[2];
int chunkstarts[MAX_CHUNKS], numchunks;
int mainheader_offset, streamheader_offset;
NUFILE avi_fh;
int avi_frame_cnt;
u_char *avi_output, *avi_buff[2];
int avi_frame;
int *frame_idx;
int avi_x_fill_left, avi_x_fill_right, avi_y_fill_top, avi_y_fill_bot;
u_char *avi_gamma_table;
int elapsed_time;

/* Release a set of timing bars. */
void tbsetDestroy(NuTimeBars *bars)
{
    NuMemFreeFn(bars, VIDEO_FILE, 555);
}

/* Inline helper matching tbslotReset (defined below in address order). */
static inline void tbslotResetInline(NuTimeBars *bars, int slot)
{
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    bars->last[slot] ^= 1;
    bars->value[slot][!bars->last[slot]] = 0;
}

/* Plot the last samples, peak values and labels for the sixteen timers. */
void tbRender(NuTimeBars *bars)
{
    NUVTX_TLTC1 quad[4];
    int i, x, y, value;
    int reset = 1;
    float scale, top, rez_h;

    if (!bars) {
        reset = 0;
        bars = sys_tb;
    }
    if (system_font)
        NuFntSet(system_font);
    top = BAR_TOP;
    scale = 1.0f / PS2_REZ_H;
    for (i = 0; i < TB_SLOTS; i++) {
        if (bars->value[i][bars->last[i]]) {
            if (bars->peak[i] < bars->value[i][bars->last[i]])
                bars->peak[i] = bars->value[i][bars->last[i]];
            quad[0].pnt.x = (i + 1) * BAR_WIDTH * 3.0f;
            quad[0].pnt.y = top;
            quad[0].pnt.z = 0;
            quad[0].rhw = 1.0f;
            quad[0].diffuse = bars->colour[i];
            quad[1] = quad[2] = quad[3] = quad[0];
            quad[3].pnt.x = quad[1].pnt.x += BAR_WIDTH;
            quad[3].pnt.y = quad[2].pnt.y += bars->value[i][bars->last[i]] * scale;
            NuRndrQuad2d(quad, NULL);
            rez_h = PS2_REZ_H;
            if (system_font) {
                value = bars->value[i][bars->last[i]];
                x = BAR_X(i);
                if (value) {
                    y = ((int)(rez_h * BAR_TOP) << 4) + NuFntHeight * 4;
                    y -= NuFntHeight;
                    NuFntPrintEx(x, y, FONT_CENTRE, "%d", value % 10);
                    value /= 10;
                    y -= NuFntHeight;
                    NuFntPrintEx(x, y, FONT_CENTRE, "%d", value % 10);
                    value /= 10;
                    y -= NuFntHeight;
                    NuFntPrintEx(x, y, FONT_CENTRE, "%d", value % 10);
                }
                if (bars->peak[i]) {
                    y = (PS2_REZ_H << 4) - 2 * NuFntHeight;
                    NuFntPrintEx(BAR_X(i), y + NuFntBase,
                                 FONT_CENTRE, "%d", bars->peak[i]);
                }
                if (bars->label[i]) {
                    y = (PS2_REZ_H << 4) - NuFntHeight;
                    NuFntPrintEx(BAR_X(i), y + NuFntBase,
                                 FONT_CENTRE, bars->label[i]);
                }
            }
        }
        if (reset)
            tbslotResetInline(bars, i);
        if (tb_peak_reset)
            bars->peak[i] = 0;
    }
    tb_peak_reset = 0;
}

/* Insert a blanking end callback in priority order. */
void NuIntAddVBlankE(NUINTHANDLER *handler)
{
    NUINTHANDLER *prev, *next;

    DisableIntc(INTC_VB_E);
    prev = NULL;
    next = vbe_chain;
    while (next && next->pri <= handler->pri) {
        prev = next;
        next = next->succ;
    }
    if (prev) {
        handler->succ = prev->succ;
        handler->prev = prev;
        prev->succ = handler;
        if (handler->succ)
            handler->succ->prev = handler;
    } else {
        if (vbe_chain)
            vbe_chain->prev = handler;
        handler->succ = vbe_chain;
        handler->prev = NULL;
        vbe_chain = handler;
    }
    EnableIntc(INTC_VB_E);
}

/* Release one disable on the blanking end interrupt. */
void NuEnableVBlankE(void)
{
    if (vbe_set && --vbe_dis_cnt == 0)
        EnableIntc(INTC_VB_E);
}

/* Unlink a blanking end callback. */
void NuIntRemVBlankE(NUINTHANDLER *handler)
{
    DisableIntc(INTC_VB_E);
    if (handler->prev)
        handler->prev->succ = handler->succ;
    else
        vbe_chain = handler->succ;
    if (handler->succ)
        handler->succ->prev = handler->prev;
    EnableIntc(INTC_VB_E);
}

/* Insert a blanking start callback in priority order. */
void NuIntAddVBlankS(NUINTHANDLER *handler)
{
    NUINTHANDLER *prev, *next;

    DisableIntc(INTC_VB_S);
    prev = NULL;
    next = vbs_chain;
    while (next && next->pri <= handler->pri) {
        prev = next;
        next = next->succ;
    }
    if (prev) {
        handler->succ = prev->succ;
        handler->prev = prev;
        prev->succ = handler;
        if (handler->succ)
            handler->succ->prev = handler;
    } else {
        if (vbs_chain)
            vbs_chain->prev = handler;
        handler->succ = vbs_chain;
        handler->prev = NULL;
        vbs_chain = handler;
    }
    EnableIntc(INTC_VB_S);
}

/* Release one disable on the blanking start interrupt. */
void NuEnableVBlankS(void)
{
    if (vbs_set && --vbs_dis_cnt == 0)
        EnableIntc(INTC_VB_S);
}

/* Unlink a blanking start callback. */
void NuIntRemVBlankS(NUINTHANDLER *handler)
{
    DisableIntc(INTC_VB_S);
    if (handler->prev)
        handler->prev->succ = handler->succ;
    else
        vbs_chain = handler->succ;
    if (handler->succ)
        handler->succ->prev = handler->prev;
    EnableIntc(INTC_VB_S);
}

/* Release both blanking interrupts. */
void NuEnableVBlank(void)
{
    NuEnableVBlankS();
    NuEnableVBlankE();
}

/* Install the video and DMA interrupt handlers once. */
void NuIntAddAllHandlers(void)
{
    if (!all_handlers_initialised) {
        nu_intc_vif1 = AddIntcHandler(INTC_VIF1, ifnVif1, 0);
        EnableIntc(INTC_VIF1);
        vbe_chain = NULL;
        nu_intc_vblank_e = AddIntcHandler(INTC_VB_E, ifnVBlankE, -1);
        EnableIntc(INTC_VB_E);
        vbe_set = 1;
        vbs_chain = NULL;
        sceGsSyncVCallback(ifnVBlankS);
        nu_intc_vblank_s = 0;
        EnableIntc(INTC_VB_S);
        vbs_set = 1;
        nu_dmac_vif1 = AddDmacHandler(DMAC_VIF1, idmacVif1, 0);
        EnableDmac(DMAC_VIF1);
        nu_dmac_gif = AddDmacHandler(DMAC_GIF, idmacGs, 0);
        EnableDmac(DMAC_GIF);
        all_handlers_initialised = 1;
    }
}

/* Handle GIF completion and resume stalled transfers via the EE DMA registers. */
int idmacGs(int channel)
{
    sceDmaTag **address;
    sceDmaTag *tag;
    int mark, id, countdown;

    if (channel == DMAC_GIF) {
        address = (sceDmaTag **)(READ_REG(D_MADR(DMA_GIF)) & DMA_NO_SPR);
        mark = ((u_int)READ_REG(DMA_GIF) >> 16) & 0xff;
        id = ((u_int)READ_REG(DMA_GIF) >> 28) & 7;
        if (id == TAG_END)
            gs_dma_status = 0;
        if (mark == DMA_MARK_FINISH) {
            ch2_ends++;
            if (channel1_waiting) {
                u_int *enablew = (u_int *)DMAC_ENABLEW;
                u_int *vif1 = (u_int *)DMA_VIF1;
                WRITE_REG(enablew, DMAC_SUSPEND);
                *(int *)DMA_GIF |= DMA_BUSY;
                WRITE_REG(vif1, READ_REG(vif1) | DMA_BUSY);
                WRITE_REG(enablew, 0);
                channel1_waiting = 0;
            } else {
                if (nutex_use_path3) {
                    tag = (sceDmaTag *)((u_int)*address | NU_UNCACHED);
                    tag->id &= ~DMA_IRQ;
                }
                countdown = gs_dma_countdown;
                if (countdown) {
                    if (gs_dma_status) {
                        u_int *enablew = (u_int *)DMAC_ENABLEW;
                        WRITE_REG(enablew, DMAC_SUSPEND);
                        *(int *)DMA_GIF |= DMA_BUSY;
                        WRITE_REG(enablew, 0);
                    }
                    gs_dma_countdown = countdown - 1;
                } else {
                    channel2_waiting = 1;
                    gs_dma_countdown = gs_dma_countdownval;
                }
            }
        } else
            gs_dma_status = 0;
    }
    return 1;
}

/* Inline helper matching tbslotEndFn (defined below in address order). */
static inline int tbslotEndInline(NuTimeBars *bars, int slot)
{
    u_int ticks;
    u_int wrap;
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    ticks = READ_REG(T1_COUNT) - bars->start[slot];
    wrap = ticks > TIMER_MASK;
    ticks += wrap * TIMER_MASK;
    bars->value[slot][1 - bars->last[slot]] += ticks;
    return bars->value[slot][1 - bars->last[slot]];
}

/* Synchronise VIF1 and GIF via the EE DMA registers and stop the VU timer. */
int idmacVif1(int channel)
{
    sceDmaTag *end;
    int mark;

    if (channel == DMAC_VIF1) {
        end = (sceDmaTag *)((READ_REG(D_MADR(DMA_VIF1)) & DMA_NO_SPR) | NU_UNCACHED);
        mark = ((u_int)READ_REG(DMA_VIF1) >> 16) & 0xff;
        if (mark == DMA_MARK_WAIT) {
            ch1_waits++;
            if (end[-1].id & DMA_IRQ)
                channel1_waiting = 1;
            else {
                u_int *enablew = (u_int *)DMAC_ENABLEW;
                WRITE_REG(enablew, DMAC_SUSPEND);
                *(int *)DMA_VIF1 |= DMA_BUSY;
                WRITE_REG(enablew, 0);
            }
            if (channel2_waiting) {
                u_int *enablew = (u_int *)DMAC_ENABLEW;
                u_int *gif = (u_int *)DMA_GIF;
                WRITE_REG(enablew, DMAC_SUSPEND);
                WRITE_REG(gif, READ_REG(gif) | DMA_BUSY);
                WRITE_REG(enablew, 0);
                channel2_waiting = 0;
            }
        } else {
            tbslotEndInline(NULL, TB_VU1);
            vu1_dma_status = 0;
        }
        return 1;
    }
    return 1;
}

/* Clear VRAM with a single full-size sprite. */
void NuPs2FlushVRam(int r, int g, int b)
{
    sceDmaTag list[16] __attribute__((aligned(16)));
    u_long *p, rgbaq;

    p = (u_long *)vpDmaTag_EndEx(list, 0, 0);
    p = gsBeginGifPacket(p, 0, 1, 0, 0, GIF_PACKED, 1, GIF_AD);
    *p++ = 1;
    *p++ = GS_PRMODECONT;
    *p++ = 16UL << 16;
    *p++ = GS_FRAME_1;
    *p++ = 0;
    *p++ = GS_XYOFFSET_1;
    *p++ = (1024UL << 48) | (1024UL << 16);
    *p++ = GS_SCISSOR_1;
    *p++ = 0;
    *p++ = GS_TEST_1;
    *p++ = GS_SPRITE;
    *p++ = GS_PRIM;
    rgbaq = (u_long)r | 0x3f80000000000000UL;
    rgbaq |= ((u_long)b << 16) | ((u_long)g << 8);
    *p++ = rgbaq;
    *p++ = GS_RGBAQ;
    *p++ = 0;
    *p++ = GS_XYZF2;
    *p++ = (1024 << 20) | (1024 << 4);
    *p++ = GS_XYZF2;
    p = gsCloseGifPacket(p);
    vpDmaTag_Close(p);
    FlushCache(WRITEBACK_DCACHE);
    GS_DmaWrite(list, 1);
}

/* Configure CRT timing, both display contexts and the EE timer and GIF registers. */
void NuPs2InitVideo(int w, int h, int psm, int zpsm, int mode)
{
    int interlace, field;

    ps2_video_fmt = mode;
    ps2_zb_fmt = zpsm;
    switch (mode) {
    case VIDEO_480:
        ps2_video_size = 480;
        nuvideo_global_framerate = NTSC_RATE;
        nuvideo_progressive_scan = 0;
        interlace = 0;
        field = 1;
        mode = VIDEO_NTSC;
        break;
    case VIDEO_PAL:
        ps2_video_size = PAL_LINES;
        nuvideo_global_framerate = PAL_RATE;
        nuvideo_progressive_scan = 0;
        interlace = 1;
        field = 1;
        break;
    case VIDEO_NTSC:
    default:
        ps2_video_size = NTSC_LINES;
        nuvideo_global_framerate = NTSC_RATE;
        nuvideo_progressive_scan = 0;
        interlace = 1;
        field = 1;
        break;
    case VIDEO_PAL_FRAME:
        ps2_video_size = PAL_LINES;
        nuvideo_global_framerate = PAL_RATE;
        interlace = 1;
        field = 0;
        mode = VIDEO_PAL;
        nuvideo_progressive_scan = 1;
        h *= 2;
        break;
    case VIDEO_NTSC_FRAME:
        ps2_video_size = NTSC_LINES;
        nuvideo_global_framerate = NTSC_RATE;
        interlace = 1;
        field = 0;
        mode = VIDEO_NTSC;
        nuvideo_progressive_scan = 1;
        h *= 2;
        break;
    case VIDEO_PAL_FIELD:
        ps2_video_size = PAL_LINES;
        nuvideo_global_framerate = PAL_RATE;
        nuvideo_progressive_scan = 0;
        interlace = 0;
        field = 1;
        mode = VIDEO_PAL;
        break;
    case VIDEO_NTSC_FIELD:
        ps2_video_size = NTSC_LINES;
        nuvideo_global_framerate = NTSC_RATE;
        nuvideo_progressive_scan = 0;
        interlace = 0;
        field = 1;
        mode = VIDEO_NTSC;
        break;
    }
    PS2_VCNTR_X = GS_CENTRE;
    PS2_VCNTR_Y = GS_CENTRE;
    PS2_REZ_H = h;
    PS2_REZ_W = w;
    sceGsResetGraph(0, interlace, mode, field);
    sceGsSetDefDBuffDc(&ps2video_display_cfg, psm, w, h, GS_GREATER, zpsm, 0);
    odev = !sceGsSyncV(0);
    frame = 0;
    WRITE_REG(T0_MODE, TIMER_VIDEO);
    NuIntAddAllHandlers();
    switch (PS2_REZ_W) {
    case 256: videocfg.magh = 9; break;
    case 320: videocfg.magh = 7; break;
    case 384: videocfg.magh = 6; break;
    case 512: videocfg.magh = 4; break;
    case 640: videocfg.magh = 3; break;
    }
    displayx[0] = ps2video_display_cfg.disp[0].display.DX;
    displayy[0] = ps2video_display_cfg.disp[0].display.DY;
    displayx[1] = ps2video_display_cfg.disp[1].display.DX;
    displayy[1] = ps2video_display_cfg.disp[1].display.DY;
    NuPs2FlushVRam(0, 0, 0);
    WRITE_REG(GIF_MODE, GIF_IMT);
}

/* Save a bitmap, optionally interleaving the two display fields. */
void NuPs2VideoScreenDump(char *base, int both, int number, float gamma)
{
    NuBmpHeader header;
    NuBitmapInfo info;
    u_char *pixels[2];
    sceGsStoreImage image __attribute__((aligned(16)));
    char name[256];
    u_char line[PS2_REZ_W * PIXEL_BYTES];
    NUFILE file;
    int first, x, y;
    u_char *src;

    GenerateGammaTable(gamma);
    if (number >= 0)
        sprintf(name, "%s%d.bmp", base, number);
    else {
        sprintf(name, "%s.bmp", base);
        for (number = 0; ; number++) {
            if (NuFileSize(name) <= 0)
                break;
            sprintf(name, "%s%03d.bmp", base, number);
        }
    }
    header.signature = BMP_SIGNATURE;
    header.size = (sizeof(header) - sizeof(header.pad)) + sizeof(info)
                + PS2_REZ_W * PS2_REZ_H * PIXEL_BYTES;
    header.reserved1 = 0;
    header.reserved2 = 0;
    header.offset = (sizeof(header) - sizeof(header.pad)) + sizeof(info);
    info.size = sizeof(info);
    info.width = PS2_REZ_W;
    info.height = PS2_REZ_H * (both + 1);
    info.planes = 1;
    info.bits = PIXEL_BYTES * 8;
    info.compression = 0;
    info.imageSize = (both + 1) * (PS2_REZ_W * PS2_REZ_H * PIXEL_BYTES);
    info.xResolution = info.yResolution = 1;
    info.colours = 0;
    info.important = 0;
    file = NuFileOpen(name, NUFILE_WRITE);
    NuFileWrite(file, &header.signature, sizeof(header) - sizeof(header.pad));
    NuFileWrite(file, &info, sizeof(info));
    pixels[0] = NuMemAllocFn(PS2_REZ_W * 4, VIDEO_FILE, 1996);
    pixels[1] = NuMemAllocFn(PS2_REZ_W * 4, VIDEO_FILE, 1997);
    while (VU1_DmaGetStatus()) {}
    sceGsSyncPath(0, 0);
    first = ~(frame ^ odev) & 1;
    y = PS2_REZ_H;
    do {
        y--;
        if (both) {
            sceGsSetDefStoreImage(&image, !first ? 0 : GS_IMAGE_BLOCKS, PS2_REZ_W / GS_PAGE_W,
                                  GS_PSMCT32, 0, y, PS2_REZ_W, 1);
            FlushCache(WRITEBACK_DCACHE);
            sceGsExecStoreImage(&image, pixels[1]);
            sceGsSyncPath(0, 0);
            src = pixels[1];
            for (x = 0; x < PS2_REZ_W; x++) {
                GammaCorrect(src);
                line[x * PIXEL_BYTES] = src[2];
                line[x * PIXEL_BYTES + 1] = src[1];
                line[x * PIXEL_BYTES + 2] = src[0];
                src += 4;
            }
            NuFileWrite(file, line, PS2_REZ_W * PIXEL_BYTES);
        }
        sceGsSetDefStoreImage(&image, first ? 0 : GS_IMAGE_BLOCKS, PS2_REZ_W / GS_PAGE_W,
                              GS_PSMCT32, 0, y, PS2_REZ_W, 1);
        FlushCache(WRITEBACK_DCACHE);
        sceGsExecStoreImage(&image, pixels[0]);
        sceGsSyncPath(0, 0);
        src = pixels[0];
        for (x = 0; x < PS2_REZ_W; x++) {
            GammaCorrect(src);
            line[x * PIXEL_BYTES] = src[2];
            line[x * PIXEL_BYTES + 1] = src[1];
            line[x * PIXEL_BYTES + 2] = src[0];
            src += 4;
        }
        NuFileWrite(file, line, PS2_REZ_W * PIXEL_BYTES);
    } while (y);
    NuMemFreeFn(pixels[0], VIDEO_FILE, 2054);
    NuMemFreeFn(pixels[1], VIDEO_FILE, 2055);
    NuFileClose(file);
}

/* Read a rectangle from a display buffer, allocating storage if needed. */
u_char *NuPs2GrabScreen(u_char *buffer, int front, int x, int y, int width, int height)
{
    sceGsStoreImage image __attribute__((aligned(16)));
    int page;
    u_char *pixels;

    if (buffer)
        pixels = buffer;
    else
        pixels = NuMemAllocFn(width * height * 4, VIDEO_FILE, 2078);
    while (VU1_DmaGetStatus()) {}
    sceGsSyncPath(0, 0);
    page = frame & 1;
    if (front)
        page = 1 - page;
    sceGsSetDefStoreImage(&image, page ? 0 : GS_IMAGE_BLOCKS, PS2_REZ_W / GS_PAGE_W,
                          GS_PSMCT24, x, y, width, height);
    FlushCache(WRITEBACK_DCACHE);
    sceGsExecStoreImage(&image, pixels);
    sceGsSyncPath(0, 0);
    FlushCache(WRITEBACK_DCACHE);
    return pixels;
}

/* Inline helper matching StartChunk (defined below in address order). */
static inline int StartChunkInline(NUFILE file, char *id, char *type)
{
    int length = 0;
    NuFileWrite(file, id, AVI_FOURCC);
    chunkstarts[numchunks++] = NuFilePos(file);
    NuFileWrite(file, &length, sizeof(length));
    if (type)
        NuFileWrite(file, type, AVI_FOURCC);
    return numchunks - 1;
}

/* Inline helper matching EndChunk (defined below in address order). */
static inline void EndChunkInline(NUFILE file)
{
    int start = chunkstarts[--numchunks];
    int end = NuFilePos(file);
    int length = end - start - sizeof(length);
    NuFileSeek(file, start, NUFILE_SEEK_START);
    NuFileWrite(file, &length, sizeof(length));
    NuFileSeek(file, end, NUFILE_SEEK_START);
}

/* Reserve AVI headers, start the movie list and clear the frame borders. */
int ScreenDumpAviBegin(char *name, int width, int height, int rate, int scale, float gamma)
{
    NuAviMain main;
    NuAviStream stream;
    NuBitmapInfo info;
    char dir[256];
    NUFILE file;
    int y, pos, frame_bytes;
    u_char *p;

    if (avi_fh) {
        NuDebugMsgProlog(VIDEO_FILE, 2247)("Cannot open new avi, already writing an AVI file");
        return 0;
    }
    avi_framerate = rate;
    avi_framescale = scale;
    AVI_REZ_W = width;
    AVI_REZ_H = height;
    frame_bytes = AVI_FRAME_BYTES;
    max_avi_frame_cnt = AVI_DATA_LIMIT / frame_bytes;
    avi_buff[0] = AVI_DATA + frame_bytes;
    avi_buff[1] = avi_buff[0] + PS2_REZ_W * PS2_REZ_H * PIXEL_BYTES;
    avi_frame_cnt = 0;
    avi_frame = 0;
    numchunks = 0;
    avi_output = AVI_DATA;
    NuFileGetCurrentDirectory(dir);
    NuFileSetCurrentDirectory("");
    avi_fh = file = NuFileOpen(name, NUFILE_WRITE);
    NuFileSetCurrentDirectory(dir);
    if (file) {
        avi_gamma_table = GenerateGammaTable(gamma);
        frame_idx = NuMemAllocFn(AVI_INDEX_COUNT * sizeof(int), VIDEO_FILE, 2273);

        StartChunkInline(file, "RIFF", "AVI ");
        StartChunkInline(file, "LIST", "hdrl");
        StartChunkInline(file, "avih", NULL);
        mainheader_offset = NuFilePos(file);
        NuFileWrite(file, &main, sizeof(main));
        EndChunkInline(file);
        StartChunkInline(file, "LIST", "strl");
        StartChunkInline(file, "strh", NULL);
        streamheader_offset = NuFilePos(file);
        NuFileWrite(file, &stream, sizeof(stream));
        EndChunkInline(file);
        StartChunkInline(file, "strf", NULL);
        info.size = sizeof(info);
        info.width = AVI_REZ_W;
        info.height = AVI_REZ_H;
        info.planes = 1;
        info.bits = PIXEL_BYTES * 8;
        info.compression = 0;
        info.imageSize = AVI_FRAME_BYTES;
        info.xResolution = info.yResolution = 1;
        info.colours = 0;
        info.important = 0;
        NuFileWrite(file, &info, sizeof(info));
        EndChunkInline(file);
        EndChunkInline(file);
        EndChunkInline(file);
        StartChunkInline(file, "JUNK", NULL);
        pos = NuFilePos(file);
        if (pos < AVI_MOVI_POS)
            NuFileWrite(file, frame_idx, AVI_MOVI_POS - pos);
        EndChunkInline(file);
        StartChunkInline(file, "LIST", "movi");

        avi_x_fill_left = AVI_REZ_W - PS2_REZ_W;
        if (avi_x_fill_left & 1) {
            avi_x_fill_left >>= 1;
            avi_x_fill_right = avi_x_fill_left + 1;
        } else
            avi_x_fill_left = avi_x_fill_right = avi_x_fill_left >> 1;
        avi_y_fill_top = AVI_REZ_H - PS2_REZ_H * 2;
        if (avi_y_fill_top & 1) {
            avi_y_fill_top >>= 1;
            avi_y_fill_bot = avi_y_fill_top + 1;
        } else
            avi_y_fill_top = avi_y_fill_bot = avi_y_fill_top >> 1;

        p = avi_output;
        if (avi_y_fill_top) {
            memset(p, 0, AVI_REZ_W * avi_y_fill_top * PIXEL_BYTES);
            p += AVI_REZ_W * avi_y_fill_top * PIXEL_BYTES;
        }
        for (y = PS2_REZ_H - 1; y >= 0; y--) {
            if (avi_x_fill_left) {
                memset(p, 0, avi_x_fill_left * PIXEL_BYTES);
                p += avi_x_fill_left * PIXEL_BYTES;
            }
            p += PS2_REZ_W * PIXEL_BYTES;
            if (avi_x_fill_right) {
                memset(p, 0, avi_x_fill_right * PIXEL_BYTES);
                p += avi_x_fill_right * PIXEL_BYTES;
            }
            if (avi_x_fill_left) {
                memset(p, 0, avi_x_fill_left * PIXEL_BYTES);
                p += avi_x_fill_left * PIXEL_BYTES;
            }
            p += PS2_REZ_W * PIXEL_BYTES;
            if (avi_x_fill_right) {
                memset(p, 0, avi_x_fill_right * PIXEL_BYTES);
                p += avi_x_fill_right * PIXEL_BYTES;
            }
        }
        if (avi_y_fill_bot)
            memset(p, 0, AVI_REZ_W * avi_y_fill_bot * PIXEL_BYTES);
        return 1;
    }
    return 0;
}

/* Inline helper matching StartChunkLength (defined below in address order). */
static inline int StartChunkLengthInline(NUFILE file, char *id, char *type, int length)
{
    NuChunkHeader header;
    int size = AVI_FOURCC + sizeof(length);
    memcpy(header.id, id, AVI_FOURCC);
    header.length = length;
    if (type) {
        memcpy(header.type, type, AVI_FOURCC);
        size += AVI_FOURCC;
    }
    NuFileWrite(file, &header, size);
    return numchunks;
}

/* Convert a packed RGB scanline to gamma-corrected AVI byte order. */
static inline void AviScanline(u_char *dest, u_char *src, int bytes)
{
    while (bytes) {
        dest[0] = avi_gamma_table[src[2]];
        dest[1] = avi_gamma_table[src[1]];
        dest[2] = avi_gamma_table[src[0]];
        src += PIXEL_BYTES;
        dest += PIXEL_BYTES;
        bytes -= PIXEL_BYTES;
    }
}

/* Capture a field and write the interleaved field pair on field zero. */
int ScreenDumpAviFrame(void)
{
    int y;
    u_char *p;

    if (avi_fh && avi_frame_cnt < max_avi_frame_cnt) {
        frame_idx[avi_frame_cnt] = NuFilePos(avi_fh) - chunkstarts[numchunks - 1] - sizeof(int);
        NuPs2GrabScreen(avi_buff[avi_frame], 0, 0, 0, PS2_REZ_W, PS2_REZ_H);
        if (avi_frame == 0) {
            StartChunkLengthInline(avi_fh, "00db", NULL, AVI_FRAME_BYTES);
            p = avi_output;
            if (avi_y_fill_top)
                p += AVI_REZ_W * avi_y_fill_top * PIXEL_BYTES;
            for (y = PS2_REZ_H - 1; y >= 0; y--) {
                if (avi_x_fill_left)
                    p += avi_x_fill_left * PIXEL_BYTES;
                AviScanline(p, avi_buff[1] + y * PS2_REZ_W * PIXEL_BYTES, PS2_REZ_W * PIXEL_BYTES);
                p += PS2_REZ_W * PIXEL_BYTES;
                if (avi_x_fill_right)
                    p += avi_x_fill_right * PIXEL_BYTES;
                if (avi_x_fill_left)
                    p += avi_x_fill_left * PIXEL_BYTES;
                AviScanline(p, avi_buff[0] + y * PS2_REZ_W * PIXEL_BYTES, PS2_REZ_W * PIXEL_BYTES);
                p += PS2_REZ_W * PIXEL_BYTES;
                if (avi_x_fill_right)
                    p += avi_x_fill_right * PIXEL_BYTES;
            }
            NuFileWrite(avi_fh, avi_output, AVI_FRAME_BYTES);
            avi_frame_cnt++;
        }
        avi_frame = 1 - avi_frame;
        return 1;
    }
    return 0;
}

/* Append the AVI index and patch the movie and stream headers. */
void ScreenDumpAviEnd(void)
{
    NuAviMain main;
    NuAviStream stream;
    NuAviIndex index;
    int i, rate_bytes;

    if (avi_fh) {
        EndChunkInline(avi_fh);
        index.id = AVI_00DB;
        index.flags = AVI_KEYFRAME;
        index.size = AVI_FRAME_BYTES;
        StartChunkInline(avi_fh, "idx1", NULL);
        for (i = 0; i < avi_frame_cnt; i++) {
            index.offset = frame_idx[i];
            NuFileWrite(avi_fh, &index, sizeof(index));
        }
        EndChunkInline(avi_fh);
        EndChunkInline(avi_fh);
        NuFileSeek(avi_fh, mainheader_offset, NUFILE_SEEK_START);
        main.microseconds = USEC_PER_SEC * avi_framescale / (avi_framerate / 2);
        rate_bytes = (avi_framerate / 2) * PIXEL_BYTES;
        main.bytesPerSecond = rate_bytes * (AVI_REZ_H * AVI_REZ_W) / avi_framescale;
        main.padding = 0;
        main.flags = AVI_FLAGS;
        main.frames = avi_frame_cnt;
        main.initialFrames = 0;
        main.streams = 1;
        main.bufferSize = AVI_REZ_H * AVI_REZ_W * 4;
        main.width = AVI_REZ_W;
        main.height = AVI_REZ_H;
        main.reserved[0] = 0;
        main.reserved[1] = 0;
        main.reserved[2] = 0;
        main.reserved[3] = 0;
        NuFileWrite(avi_fh, &main, sizeof(main));
        NuFileSeek(avi_fh, streamheader_offset, NUFILE_SEEK_START);
        stream.type = AVI_VIDEO;
        stream.handler = AVI_DIB;
        stream.flags = 0;
        stream.priorityAndLanguage = 0;
        stream.initialFrames = 0;
        stream.scale = avi_framescale;
        stream.rate = avi_framerate / 2;
        stream.start = 0;
        stream.length = avi_frame_cnt;
        stream.bufferSize = AVI_REZ_W * AVI_REZ_H * 4;
        stream.quality = 1;
        stream.sampleSize = 0;
        stream.left = 0;
        stream.top = 0;
        stream.right = AVI_REZ_W;
        stream.bottom = AVI_REZ_H;
        NuFileWrite(avi_fh, &stream, sizeof(stream));
        NuMemFreeFn(frame_idx, VIDEO_FILE, 2514);
        NuFileClose(avi_fh);
        avi_fh = 0;
    } else
        NuDebugMsgProlog(VIDEO_FILE, 2519)("Cannot end avi, no avi file currently open");
}

/* Inline helper matching tbslotEndFn (defined below in address order). */
static inline int tbslotEndMaskInline(NuTimeBars *bars, int slot)
{
    u_int ticks, mask;

    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    ticks = READ_REG(T1_COUNT) - bars->start[slot];
    mask = TIMER_MASK;
    ticks += (ticks > mask) * mask;
    bars->value[slot][1 - bars->last[slot]] += ticks;
    return bars->value[slot][1 - bars->last[slot]];
}

/* Time the frame with T1, update field offsets and optionally exchange buffers. */
int NuPs2ScreenSwap(int swap)
{
    int half;

    if (!invbi) {
        while (VU1_DmaGetStatus()) {}
        tbslotEndMaskInline(NULL, TB_CPU);
        sceGsSyncPath(0, 0);
    }
    frameendtime = READ_REG(T1_COUNT);
    frametime = frameendtime - framestarttime;
    if (frametime > TIMER_MASK)
        frametime += TIMER_MASK;
    if (ps2video_ignore_frameout || invbi)
        frametime = SWAP_ENABLE_DELAY;
    if (swap)
        frame++;
    else
        NuDebugMsgProlog(VIDEO_FILE, 2591)("swap not");

    if (!invbi) {
        if (ps2video_novsync)
            odev = 0;
        else
            odev = sceGsSyncV(0);
    } else
        odev = 1 - odev;
    if (avi_fh)
        odev = 1 - avi_frame;
    if (avi_fh || (frametime <= ps2_video_size && !nuvideo_progressive_scan)) {
        sceGsSetHalfOffset(frame & 1 ? &ps2video_display_cfg.draw11 : &ps2video_display_cfg.draw01,
                           PS2_VCNTR_X, PS2_VCNTR_Y, odev);
        sceGsSetHalfOffset2(frame & 1 ? &ps2video_display_cfg.draw02 : &ps2video_display_cfg.draw12,
                            PS2_VCNTR_X, PS2_VCNTR_Y, odev);
        nurndr_half_offset = odev << 3;
        half = 1;
    } else {
        sceGsSetHalfOffset(frame & 1 ? &ps2video_display_cfg.draw11 : &ps2video_display_cfg.draw01,
                           PS2_VCNTR_X, PS2_VCNTR_Y, 0);
        sceGsSetHalfOffset2(frame & 1 ? &ps2video_display_cfg.draw02 : &ps2video_display_cfg.draw12,
                            PS2_VCNTR_X, PS2_VCNTR_Y, 0);
        nurndr_half_offset = 0;
        half = 0;
    }
    if (!invbi)
        FlushCache(WRITEBACK_DCACHE);
    else
        iFlushCache(WRITEBACK_DCACHE);
    if (swap)
        sceGsSwapDBuffDc(&ps2video_display_cfg, frame & 1);
    else
        half = 1;
    framestarttime = READ_REG(T1_COUNT);
    if (!invbi)
        sceGsSyncPath(0, 0);
    return half;
}

/* Inline helper matching GetElapsedTime (defined below in address order). */
static inline int GetElapsedTimeInline(void)
{
    elapsed_time = READ_REG(T1_COUNT) - framestarttime;
    if (elapsed_time < 0)
        elapsed_time += TIMER_PERIOD;
    return elapsed_time;
}

/* Wait for the safe interval and disable automatic swapping. */
void NuPs2DisableAutoScreenSwap(void)
{
    if (auto_screen_swap_enabled) {
        while (abs(GetElapsedTimeInline()) >= SWAP_DISABLE_DELAY) {}
        auto_screen_swap_enabled = 0;
        sceGsSyncPath(0, 0);
    }
}

/* Allocate a timing bar set using the supplied palette or the default colours. */
NuTimeBars *tbsetCreate(u_int *colours)
{
    NuTimeBars *bars;
    int i;

    bars = NuMemAllocFn(sizeof(NuTimeBars), VIDEO_FILE, 531);
    if (bars) {
        memset(bars, 0, sizeof(NuTimeBars));
        if (colours) {
            for (i = 0; i < TB_SLOTS; i++)
                bars->colour[i] = colours[i];
        } else
            memcpy(bars->colour, def_cols, sizeof(def_cols));
    }
    return bars;
}

/* Publish this sample and clear the other half of the slot. */
void tbslotReset(NuTimeBars *bars, int slot)
{
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    bars->last[slot] ^= 1;
    bars->value[slot][!bars->last[slot]] = 0;
}

/* Return the most recently published sample. */
int tbslotLastValue(NuTimeBars *bars, int slot)
{
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    return bars->value[slot][bars->last[slot]];
}

/* Start an unlabelled timing interval with the T1 count register. */
void tbslotBeginFn(NuTimeBars *bars, int slot)
{
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    bars->label[slot] = NULL;
    bars->start[slot] = READ_REG(T1_COUNT);
}

/* Start a labelled interval with the T1 count register. */
void tbslotBeginExFn(NuTimeBars *bars, int slot, char *label)
{
    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    bars->start[slot] = READ_REG(T1_COUNT);
    bars->label[slot] = label;
}

/* Accumulate elapsed T1 ticks, including the original wrap correction. */
int tbslotEndFn(NuTimeBars *bars, int slot)
{
    u_int ticks, mask;

    if (!bars)
        bars = sys_tb;
    slot &= TB_SLOTS - 1;
    ticks = READ_REG(T1_COUNT) - bars->start[slot];
    mask = TIMER_MASK;
    ticks += (ticks > mask) * mask;
    bars->value[slot][1 - bars->last[slot]] += ticks;
    return bars->value[slot][1 - bars->last[slot]];
}

/* Count horizontal blanks on EE timer 1 and set up the default bars. */
void tbInit(void)
{
    WRITE_TIMER_REG(T1_MODE, TIMER_HBLANK);
    sys_tb = tbsetCreate(NULL);
}

/* Return the draw width in pixels. */
float NuPs2GetRenderWidth(void)
{
    return PS2_REZ_W;
}

/* Return the draw height in pixels. */
float NuPs2GetRenderHeight(void)
{
    return PS2_REZ_H;
}

/* Reset the graphics and DMA units, then initialise profiling. */
void NuPs2Init(void)
{
    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);
    dmachan_vif1 = sceDmaGetChan(DMAC_VIF1);
    dmachan_vif1->chcr.TTE = 1;
    threadid = GetThreadId();
    tbInit();
}

/* Apply a position offset relative to the initial display origins. */
void NuPs2VideoSetPos(int x, int y)
{
    ps2video_display_cfg.disp[0].display.DX = displayx[0] + x;
    ps2video_display_cfg.disp[0].display.DY = displayy[0] + y;
    ps2video_display_cfg.disp[1].display.DX = displayx[1] + x;
    ps2video_display_cfg.disp[1].display.DY = displayy[1] + y;
}

/* Set the display pages and pitch for both fields. */
void NuPs2VideoSetDisplayAddr(int page, int pitch, int single)
{
    int page2;

    if (page > GS_PAGES)
        page = GS_PAGES;
    if (page < 0)
        page = 0;
    ps2video_display_cfg.disp[0].dispfb.FBP = page;
    page2 = page;
    if (!single)
        page2 += PS2_REZ_W * PS2_REZ_H / GS_PAGE_PIXELS;
    ps2video_display_cfg.disp[1].dispfb.FBP = page2;
    ps2video_display_cfg.disp[0].dispfb.FBW = pitch;
    ps2video_display_cfg.disp[1].dispfb.FBW = pitch;
}

/* Synchronise the graphics path before enabling blanking-time swaps. */
void NuPs2EnableAutoScreenSwap(void)
{
    if (!auto_screen_swap_enabled) {
        while (VU1_DmaGetStatus()) {}
        sceGsSyncPath(0, 0);
        while (abs(GetElapsedTimeInline()) < SWAP_ENABLE_DELAY) {}
        auto_screen_swap_enabled = 1;
    }
}

/* Initialise the viewport in GS subpixel units with reversed depth. */
void NuPs2GetViewport(NUVIEWPORT *vp)
{
    memset(vp, 0, sizeof(NUVIEWPORT));
    vp->zmin = GS_MAX_DEPTH;
    vp->x = (PS2_VCNTR_X - PS2_REZ_W / 2) << 4;
    vp->y = (PS2_VCNTR_Y - PS2_REZ_H / 2) << 4;
    vp->width = PS2_REZ_W << 4;
    vp->height = PS2_REZ_H << 4;
    vp->zmax = 0;
}

/* Nest a disable of the blanking end interrupt. */
void NuDisableVBlankE(void)
{
    if (vbe_set) {
        if (!vbe_dis_cnt)
            DisableIntc(INTC_VB_E);
        vbe_dis_cnt++;
    }
}

/* Nest a disable of the blanking start interrupt. */
void NuDisableVBlankS(void)
{
    if (vbs_set) {
        if (!vbs_dis_cnt)
            DisableIntc(INTC_VB_S);
        vbs_dis_cnt++;
    }
}

/* Disable both blanking interrupts. */
void NuDisableVBlank(void)
{
    NuDisableVBlankE();
    NuDisableVBlankS();
}

/* Return the first free GS block and the bytes left after three buffers. */
void ps2videoGetFreeMem(int *first, int *size)
{
    int blocks = ((PS2_REZ_W + GS_PAGE_W - 1) / GS_PAGE_W)
               * ((PS2_REZ_H + GS_PAGE_H - 1) / GS_PAGE_H) * (3 * GS_PAGE_BLOCKS);
    if (first)
        *first = blocks;
    if (size)
        *size = GS_VRAM_SIZE - blocks * GS_BLOCK_BYTES;
}

/* Append the current back buffer register and its GS address. */
u_int *NuPs2CopyCurrentBackBuffer(u_int *dest)
{
    if (frame & 1)
        memcpy(dest, &ps2video_display_cfg.draw01.frame1, sizeof(sceGifTag));
    else
        memcpy(dest, &ps2video_display_cfg.draw11.frame1, sizeof(sceGifTag));
    return dest + 4;
}

/* Append the current front buffer register and its GS address. */
u_int *NuPs2CopyCurrentFrontBuffer(u_int *dest)
{
    if (frame & 1)
        memcpy(dest, &ps2video_display_cfg.draw11.frame1, sizeof(sceGifTag));
    else
        memcpy(dest, &ps2video_display_cfg.draw01.frame1, sizeof(sceGifTag));
    return dest + 4;
}

/* Append the current z buffer register and its GS address. */
u_int *NuPs2CopyCurrentZBuffer(u_int *dest)
{
    if (frame & 1)
        memcpy(dest, &ps2video_display_cfg.draw01.zbuf1, sizeof(sceGifTag));
    else
        memcpy(dest, &ps2video_display_cfg.draw11.zbuf1, sizeof(sceGifTag));
    return dest + 4;
}

/* Fetch the current back buffer register. */
void NuPs2GetCurrentBackBuffer(sceGsFrame *dest)
{
    if (frame & 1)
        *dest = ps2video_display_cfg.draw01.frame1;
    else
        *dest = ps2video_display_cfg.draw11.frame1;
}

/* Fetch the current front buffer register. */
void NuPs2GetCurrentFrontBuffer(sceGsFrame *dest)
{
    if (frame & 1)
        *dest = ps2video_display_cfg.draw11.frame1;
    else
        *dest = ps2video_display_cfg.draw01.frame1;
}

/* Fetch the current z buffer register. */
void NuPs2GetCurrentZBuffer(sceGsZbuf *dest)
{
    if (frame & 1)
        *dest = ps2video_display_cfg.draw01.zbuf1;
    else
        *dest = ps2video_display_cfg.draw11.zbuf1;
}

/* Return the GS coordinate range. */
float NuPs2GetRenderRange(void)
{
    return GS_RANGE;
}

/* Return the horizontal rendering origin. */
float NuPs2GetRenderXCentre(void)
{
    return PS2_VCNTR_X;
}

/* Return the vertical rendering origin. */
float NuPs2GetRenderYCentre(void)
{
    return PS2_VCNTR_Y;
}

/* Set the user clock mode and clear the EE timer 0 count register. */
void timeUserReset(void)
{
    WRITE_TIMER_REG(T0_MODE, TIMER_USER);
    WRITE_TIMER_REG(T0_COUNT, 0);
}

/* Read the EE timer 0 count register. */
int timeUserRead(void)
{
    return READ_REG(T0_COUNT);
}

/* Remove installed handlers and clear both callback chains. */
void NuIntRemoveAllHandlers(void)
{
    if (all_handlers_initialised) {
        vbe_set = 0;
        vbs_set = 0;
        DisableDmac(DMAC_GIF);
        RemoveDmacHandler(DMAC_GIF, nu_dmac_gif);
        DisableDmac(DMAC_VIF1);
        RemoveDmacHandler(DMAC_VIF1, nu_dmac_vif1);
        sceGsSyncVCallback(NULL);
        DisableIntc(INTC_VB_E);
        RemoveIntcHandler(INTC_VB_E, nu_intc_vblank_e);
        DisableIntc(INTC_VIF1);
        RemoveIntcHandler(INTC_VIF1, nu_intc_vif1);
        vbe_chain = NULL;
        vbs_chain = NULL;
        all_handlers_initialised = 0;
    }
}

/* Acknowledge VIF1 with the original EE sync and interrupt enable instructions. */
int ifnVif1(int cause)
{
    INTC_RETURN();
    return 0;
}

/* Swap and dispatch blanking end callbacks, then re-enable EE interrupts. */
int ifnVBlankE(int cause)
{
    NUINTHANDLER *handler;

    invbi = 1;
    if (auto_screen_swap_enabled)
        NuPs2ScreenSwap(1);
    for (handler = vbe_chain; handler; handler = handler->succ)
        handler->func();
    invbi = 0;
    nuvideo_in_vb = 0;
    INTC_RETURN();
    return 1;
}

/* Count fields and run blanking start callbacks, then re-enable EE interrupts. */
int ifnVBlankS(int cause)
{
    NUINTHANDLER *handler;

    nuvideo_in_vb = 1;
    invbi = 1;
    nuvideo_global_vbcnt++;
    for (handler = vbs_chain; handler; handler = handler->succ)
        handler->func();
    invbi = 0;
    INTC_RETURN();
    return 1;
}

/* Write a RIFF chunk header and remember the length field for patching. */
int StartChunk(NUFILE file, char *id, char *type)
{
    int length = 0;
    NuFileWrite(file, id, AVI_FOURCC);
    chunkstarts[numchunks++] = NuFilePos(file);
    NuFileWrite(file, &length, sizeof(length));
    if (type)
        NuFileWrite(file, type, AVI_FOURCC);
    return numchunks - 1;
}

/* Emit a chunk header whose length is already known. */
int StartChunkLength(NUFILE file, char *id, char *type, int length)
{
    NuChunkHeader header;
    int size = AVI_FOURCC + sizeof(length);
    memcpy(header.id, id, AVI_FOURCC);
    header.length = length;
    if (type) {
        memcpy(header.type, type, AVI_FOURCC);
        size += AVI_FOURCC;
    }
    NuFileWrite(file, &header, size);
    return numchunks;
}

/* Patch the innermost chunk length and restore the file position. */
void EndChunk(NUFILE file)
{
    int start = chunkstarts[--numchunks];
    int end = NuFilePos(file);
    int length = end - start - sizeof(length);
    NuFileSeek(file, start, NUFILE_SEEK_START);
    NuFileWrite(file, &length, sizeof(length));
    NuFileSeek(file, end, NUFILE_SEEK_START);
}

/* Return elapsed T1 count register ticks since the last swap. */
int GetElapsedTime(void)
{
    elapsed_time = READ_REG(T1_COUNT) - framestarttime;
    if (elapsed_time < 0)
        elapsed_time += TIMER_PERIOD;
    return elapsed_time;
}
