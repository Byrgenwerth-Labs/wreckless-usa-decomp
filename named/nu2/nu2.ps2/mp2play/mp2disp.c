#include "mp2play.h"

#define MP2DISP_FILE "..\\nu2.ps2\\mp2play\\mp2disp.c"

#define bound(val, x) ((((val) + (x) - 1) / (x)) * (x))

#define GS_TEX_BASE 0x2500
#define GS_PRIM_SPRITE 6
#define GS_ORIGIN 2048
#define MB_SIDE 16
#define MB_BYTES (MB_SIDE * MB_SIDE * 4)
#define MB_QWC (MB_BYTES / 16)

/* Display state shared with the VBlank and GIF interrupt handlers. */
volatile int isCountVblank = 0;
volatile int vblankCount = 0;
volatile int isFrameEnd = 0;
volatile int oddeven = 0;
volatile int handler_error = 0;
int frd;

/* Clear GS video memory to the given RGB color using a full-VRAM sprite packet.
 * guess: Sony ezmovie's 5th parameter (disp_height) was replaced by PS2_REZ_H * 2. */
void clearGsMem(int r, int g, int b, int disp_width)
{
    u_long giftag[2] = {
        SCE_GIF_SET_TAG(0, 1, 0, 0, SCE_GIF_PACKED, 1),
        SCE_GIF_PACKED_AD
    };
    sceGifPacket packet;
    u_long128 *packetBase;
    sceDmaChan *dmaGif;
    int disp_height;

    packetBase = NuMemAllocFn(sizeof(u_long128) * 6, MP2DISP_FILE, 52);
    dmaGif = sceDmaGetChan(DMAC_GIF);
    disp_height = PS2_REZ_H * 2;

    SCE_GIF_CLEAR_TAG(&playvideo_db.giftag0);
    playvideo_db.giftag0.NLOOP = 8;
    playvideo_db.giftag0.EOP = 1;
    playvideo_db.giftag0.NREG = 1;
    playvideo_db.giftag0.REGS0 = SCE_GIF_PACKED_AD;

    sceGsSetDefDrawEnv(&playvideo_db.draw0, SCE_GS_PSMCT32, disp_width,
        bound(disp_height >> 1, 32) * 2 + bound(disp_height, 32) * 2,
        0, 0);
    *(u_long *)&playvideo_db.draw0.xyoffset1 = SCE_GS_SET_XYOFFSET_1(0, 0);

    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsPutDrawEnv(&playvideo_db.giftag0);

    sceGifPkInit(&packet, packetBase);
    sceGifPkReset(&packet);

    sceGifPkEnd(&packet, 0, 0, 0);

    sceGifPkOpenGifTag(&packet, *(u_long128 *)giftag);
    sceGifPkAddGsAD(&packet, SCE_GS_PRIM,
        SCE_GS_SET_PRIM(GS_PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_RGBAQ,
        SCE_GS_SET_RGBAQ(r, g, b, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2,
        SCE_GS_SET_XYZ2(0, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2,
        SCE_GS_SET_XYZ2(MAX_WIDTH << 4, (MAX_HEIGHT * 5) << 4, 0));
    sceGifPkCloseGifTag(&packet);

    sceGifPkTerminate(&packet);

    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceDmaSend(dmaGif, packet.pBase);
    sceGsSyncPath(0, 0);

    NuMemFreeFn(packetBase, MP2DISP_FILE, 100);
}

/* Build GIF DMA tags to upload macroblocks (when index == 0) and draw a textured fullscreen sprite. */
void setImageTag(u_int *tags, void *image, int index, int image_w, int image_h)
{
    Mp2Rect tex;
    Mp2Rect poly;
    sceGifPacket packet;
    u_long giftag[2] = {
        SCE_GIF_SET_TAG(0, 0, 0, 0, SCE_GIF_PACKED, 1),
        SCE_GIF_PACKED_AD
    };
    u_long eoptag[2] = {
        SCE_GIF_SET_TAG(0, 1, 0, 0, SCE_GIF_PACKED, 1),
        SCE_GIF_PACKED_AD
    };
    int mbx = image_w >> 4;
    int mby = image_h >> 4;
    int disp_width;
    int disp_height;
    int tbp = GS_TEX_BASE;
    int tbw = bound(MAX_WIDTH, 64) / 64;
    int psm = SCE_GS_PSMCT32;
    int tw = 10;
    int th = 10;
    int tcc = 0;
    int tfx = 1;
    int i;
    int j;

    sceGifPkInit(&packet, (u_long128 *)UncachedAddr(tags));
    sceGifPkReset(&packet);

    if (index == 0) {
        sceGifPkCnt(&packet, 0, 0, 0);

        sceGifPkOpenGifTag(&packet, *(u_long128 *)giftag);
        sceGifPkAddGsAD(&packet, SCE_GS_BITBLTBUF,
            SCE_GS_SET_BITBLTBUF(0, 0, 0, tbp, tbw, psm));
        sceGifPkAddGsAD(&packet, SCE_GS_TRXREG, SCE_GS_SET_TRXREG(MB_SIDE, MB_SIDE));
        sceGifPkCloseGifTag(&packet);

        for (i = 0; i < mbx; i++) {
            for (j = 0; j < mby; j++) {
                u_long *pTag;

                sceGifPkCnt(&packet, 0, 0, 0);

                sceGifPkOpenGifTag(&packet, *(u_long128 *)giftag);
                sceGifPkAddGsAD(&packet, SCE_GS_TRXPOS,
                    SCE_GS_SET_TRXPOS(0, 0, MB_SIDE * i, MB_SIDE * j, 0));
                sceGifPkAddGsAD(&packet, SCE_GS_TRXDIR, SCE_GS_SET_TRXDIR(0));
                sceGifPkCloseGifTag(&packet);

                pTag = (u_long *)sceGifPkReserve(&packet, 4);
                pTag[0] = SCE_GIF_SET_TAG(MB_QWC, 0, 0, 0, SCE_GIF_IMAGE, 0);
                pTag[1] = 0;

                sceGifPkRef(&packet, (u_long128 *)DmaAddr(image), MB_QWC, 0, 0, 0);
                image = (u_char *)image + MB_BYTES;
            }
        }
    }

    tex.w = image_w << 4;
    tex.h = image_h << 4;
    tex.x = 8;
    tex.y = 8;

    disp_width = PS2_REZ_W;
    poly.x = (GS_ORIGIN - (disp_width >> 1)) << 4;
    disp_height = PS2_REZ_H * 2;
    poly.y = (GS_ORIGIN - (disp_height / 4)) << 4;
    poly.w = disp_width << 4;
    poly.h = (disp_height >> 1) << 4;

    sceGifPkEnd(&packet, 0, 0, 0);

    sceGifPkOpenGifTag(&packet, *(u_long128 *)eoptag);
    sceGifPkAddGsAD(&packet, SCE_GS_TEXFLUSH, 0);
    sceGifPkAddGsAD(&packet, SCE_GS_TEX1_1,
        SCE_GS_SET_TEX1_1(0, 0, 1, 1, 0, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_TEX0_1,
        SCE_GS_SET_TEX0_1(tbp, tbw, psm, tw, th, tcc, tfx, 0, 0, 0, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_PRIM,
        SCE_GS_SET_PRIM(GS_PRIM_SPRITE, 0, 1, 0, 0, 0, 1, 0, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_UV,
        SCE_GS_SET_UV(tex.x, tex.y));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2,
        SCE_GS_SET_XYZ2(poly.x, poly.y, 0));
    sceGifPkAddGsAD(&packet, SCE_GS_UV,
        SCE_GS_SET_UV(tex.x + tex.w, tex.y + tex.h));
    sceGifPkAddGsAD(&packet, SCE_GS_XYZ2,
        SCE_GS_SET_XYZ2(poly.x + poly.w, poly.y + poly.h, 0));
    sceGifPkCloseGifTag(&packet);

    sceGifPkTerminate(&packet);
}

/* VBlank callback that updates field parity, swaps GS buffers, and dispatches top/bottom field GIF tags. */
void vblankHandler(void)
{
    sceDmaChan *dmaGif = sceDmaGetChan(DMAC_GIF);
    VoTag *tag;

    oddeven = ((*GS_CSR) >> 13) & 1;

    if (isCountVblank) {
        vblankCount++;

        handler_error = sceGsSyncPath(1, 0);
        if (handler_error) {
            return;
        }

        tag = voBufGetTag(&voBuf);
        if (!tag) {
            frd++;
            return;
        }

        sceGsSetHalfOffset(
            (oddeven & 1) ? (sceGsDrawEnv1 *)UncachedAddr(&playvideo_db.draw1)
                          : (sceGsDrawEnv1 *)UncachedAddr(&playvideo_db.draw0),
            GS_ORIGIN, GS_ORIGIN, oddeven ^ 1);

        if (oddeven == 0 && tag->status == VOBUF_STATUS_FULL) {
            sceGsSwapDBuff(&playvideo_db, 0);
            sceGsSyncPath(0, 0);
            sceDmaSend(dmaGif, tag->v[0]);
            tag->status = VOBUF_STATUS_TOPDONE;
        } else if (oddeven == 1 && tag->status == VOBUF_STATUS_TOPDONE) {
            sceGsSwapDBuff(&playvideo_db, 1);
            sceGsSyncPath(0, 0);
            sceDmaSend(dmaGif, tag->v[1]);
            tag->status = VOBUF_STATUS_EMPTY;
            isFrameEnd = 1;
        }
    }
}

/* Wait for the desired VSync field parity, reset drop/vblank counters, and enable VBlank frame dispatch. */
void startDisplay(int waitEven)
{
    while (sceGsSyncV(0) == waitEven) {
    }
    frd = 0;
    isCountVblank = 1;
    vblankCount = 0;
}

/* Disable VBlank frame dispatch and clear the dropped-frame counter. */
void endDisplay(void)
{
    isCountVblank = 0;
    frd = 0;
}

/* Release a frame after the final GIF transfer. ExitHandler uses the original
 * interrupt exit assembly to synchronize writes and re-enable interrupts. */
int handler_endimage(int ca)
{
    if (isFrameEnd) {
        voBufDecCount(&voBuf);
        isFrameEnd = 0;
    }
    ExitHandler();
    return 0;
}
