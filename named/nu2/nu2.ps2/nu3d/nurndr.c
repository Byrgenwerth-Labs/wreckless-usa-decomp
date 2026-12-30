#include "nurndr.h"

/* Parameter names, private signatures and interpretations of effect data are guesses.
 * Packet lengths, field offsets and table values come from SLUS_204.31. */

int nurndr_shadowson = 1, nurndr_fogon = 1;
float *nurndr_lightfan = NULL;
NUMTL *nurndr_forced_mtl = NULL, **nurndr_forced_mtl_table = NULL;
static int maxotitem = 0, maxotitembuff = 0, ot_initialised = 0;
static NUOTITEM *otitem = NULL, *otitembuff = NULL;
float otscale = 2.0f, ottri_scale = 3.0f;
static int global_frame_count = 0, global_frame_count_paused = 0;
static NUMTL *screen_copy_mtl = NULL;
static int screen_copy_tex = -1, screen_copied = 0, screen_copy_mtls = 0;
int debug_flush_vram = 0;
/* The ELF keeps these debug controls in writable data. */
static int geom_dbg = 0, gobj_enabled = 1;
NUMTL *geom_mtl_dbg = NULL;
static NUGOBJ *burst_gobj = NULL;
static nurndrburst_fn *burst_cb = NULL;
int max_burst_objs = MAX_BURST;
int skinskipix = -1, skindebug_skip_data_cnt = 0, skindebug_packet_cnt = 0, skindebug_skip_data = 0;
int shadplayer = 1;
float my_factors[32] = {0};
int LineCnt3dDbg = 0, LineCnt2dDbg = 0, tri2dz = 1;
NuWave Hazetab[WAVE_ROWS][WAVE_COLS] = {{{0}}};
NuWave watertab[WAVE_ROWS][WAVE_COLS] = {{{0}}};
float testmultl = 4.0f;
float waveampx = 64, waveampy = 32;
int wavespeedx = 512, wavespeedy = 512, wavetime = 444;
float wavescrollx = 128, wavescrolly = 32;
int wavescrspeed = 0;
float NuRndrWaterLevel = WATER_LEVEL_OFF;
float NuRndrHackWaterLevel = WATER_LEVEL_OFF, OldNuRndrWaterLevel = WATER_LEVEL_OFF;
int NuRndrShadDist = SHADOW_DEFAULT_DIST;
NUVEC NuRndrShadBox[2] = {{0}};
int testflip = 0, testcnt = 0, timev = 0, testmat = 0;
NUVEC4 NuRndrFacePos = {0}, NuRndrFacePos2 = {0};
sceGsFrame cur_rt = {0};
int nurndr_pixel_width = 0, nurndr_pixel_height = 0, nurndr_half_offset = 0;
int nurndr_pixel_p2w = 0, nurndr_pixel_p2h = 0;
int nurndr_curr_rt = 0, nurndr_curr_zt = 0, nurndr_curr_ho = 0;
int NuRndrShadowCnt = 0;
NuShadowPol NuRndrShadPolDat[MAX_SHADOWS] = {{{0}}};
int NuRndrWaterRipCnt = 0;
NuRipple NuRndrWaterRipDat[MAX_RIPPLES] = {{{0}}};
void *NRCylCapData = NULL, *NRCylData = NULL, *NRFanData = NULL;
NUGSPLINE *NuRndrShadMasks[MAX_MASKS] = {0};
int NuRndrShadMaskCount = 0;
int nurndr_tritot_this_frame = 0;
NuOTTri *ot_tri[OT_BUCKETS] = {0}, ot_tribuff[OT_TRIANGLES] = {{0}};
NuOTTri *ot_free = NULL;
int ot_highest = 0;
NUVEC curlight = {0};
unsigned int curlightcol = 0;
float curlightfade = 0, curlightfadefar = 0;
NuShadowStore shadstore[MAX_CASTERS] = {{{0}}};
int shadstorecnt = 0;
PartHeader *testforcepart = NULL;
int DebugPart = 0;
int shadidcounter = 0;
NuLine3D line3dbbuf[MAX_LINES] = {{{0}}};
NuLine2D line2dbbuf[MAX_LINES] = {{0}};
int NuRndrWaterTint = 0;
NuFootprint NuRndrFootData[MAX_FOOTPRINTS] = {{{{0}}}};
int NuRndrFootFree = 0;
int testfootcol = 0;
NuShadedPol ShadedPol[MAX_SHADED] = {{{{0}}}};
int NuRndrShadedCnt = 0, NuRndrOldShadedCnt = 0;

static NUMTX *skinjointmtx;
static NUMTX rndr_node_offset;
static sceDmaTag null_dwa[2] __attribute__((aligned(16)));
static NUMTL *globalmtl;
static int otitembuffcnt;
static NuDmaPair ot_tritag[4] __attribute__((aligned(16)));
static NuDmaPair ot_cliptritag[2] __attribute__((aligned(16)));
static float screen_copy_u, screen_copy_v;
static NUMTX burst_mtxs[MAX_BURST];
static int burst_outcodes[MAX_BURST], num_burst_objs;
static NUMTX *burst_mtx_ptr, *burst_mtx_base;
static int *burst_outcode_ptr, *burst_outcode_base;

static unsigned int NuRndrBuff[3][128] __attribute__((aligned(16)));
NUVEC lightfan[FAN_POINTS] = {{0}};
int NuRndrShadFanBuff = 0;
int testshadcnt[8] = {0}, testcntp = 0, testdebug = 0;

static void NuRndrOTFlush(void);

/* Private names for operations also expanded inside the renderer (guesses). */
/* Build the VU packet for a single channel. */
static inline void *BuildColourPacket(int code, FxBlueOrGreenData *data)
{
    VARIPTR p;
    void *packet = NuRndrStreamAlloc(16);

    p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, 4, VU_BASE));
    FX_GIF(p, FX_TAG_COLOUR, GS_RGBAQ);
    FX_GIF(p, FX_TAG_ST, FX_ST_REGS);
    *p.f32++ = data->x;
    *p.f32++ = data->y;
    *p.f32++ = data->w;
    *p.f32++ = data->h;
    *p.f32++ = data->xoff;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = VIF_MSCAL(code);
    *p.u32++ = VIF_FLUSHA;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Resolve a direction into pitch and yaw. */
static inline void GetLightAngles(NUVEC *v, float *pitch, float *yaw)
{
    *yaw = NuAtan2D(v->x, v->z);
    *pitch = NuAtan2D(-v->y, NuFsqrt(v->x * v->x + v->z * v->z));
}

/* Rotate a cylinder point about X and then Y. */
static inline void RotateCylinderPoint(NUVEC *v, float pitch, float yaw)
{
    float sx = SIN16(pitch);
    float cx = COS16(pitch);
    float sy = SIN16(yaw);
    float cy = COS16(yaw);
    float z = v->y * sx + v->z * cx;
    float x = v->x;
    v->y = v->y * cx - v->z * sx;
    v->z = z * cy - x * sy;
    v->x = z * sy + x * cy;
}

/* Determine the X and Z rotations of a direction from the Y axis. */
static inline void GetSurfaceAngles(NUVEC *v, NUVEC *angles)
{
    NUVEC local;
    angles->x = NuAtan2D(v->z, v->y);
    NuVecRotateX(&local, v, -angles->x);
    angles->z = -NuAtan2D(local.x, local.y);
}

/* Start an instance stream, checking that the previous one has ended. */
static inline int OpenBurst(NUGOBJ *obj, nurndrburst_fn *callback, NUMTX *matrices, int *outcodes)
{
    if (burst_gobj)
        NuErrorProlog(RNDR_FILE, 2530)("Attempted to open more than one burst render stream");
    burst_gobj = obj;
    burst_cb = callback;
    num_burst_objs = 0;
    burst_mtx_base = burst_mtx_ptr = matrices;
    burst_outcode_base = burst_outcode_ptr = outcodes;
    return 1;
}

/* Open a stream with the renderer's built-in instance storage. */
static inline int OpenDefaultBurst(NUGOBJ *obj, nurndrburst_fn *callback)
{
    return OpenBurst(obj, callback, burst_mtxs, burst_outcodes);
}

/* Insert an item at the head of its depth bucket. */
static inline void LinkDepthItem(NUOTITEM *item)
{
    NUOTITEM *bucket;
    int depth = (int)(item->csz.f32 * otscale);
    depth = MAX(depth, 0);
    depth = MIN(depth, maxotitem - 1);
    bucket = &otitem[depth];
    item->succ = bucket->succ;
    bucket->succ = item;
}

/* Clear the triangle buckets and reset the upper depth bound. */
static inline void ResetTriBuckets(void)
{
    memset(ot_tri, 0, sizeof(ot_tri));
    ot_highest = 0;
}

/* Insert a triangle into a clamped bucket if the node pool has room. */
static inline int LinkDepthTri(NUVUTRI *tri, float z)
{
    if (ot_free > ot_tribuff) {
        int depth = (int)z;
        depth = MIN(depth, OT_BUCKETS - 1);
        depth = MAX(depth, 0);
        ot_free--;
        ot_free->dma = &tri->dt;
        ot_highest = MAX(depth, ot_highest);
        ot_free->next = ot_tri[depth];
        ot_tri[depth] = ot_free;
        return 1;
    }
    return 0;
}

/* Store light direction and fade limits, halving RGB and doubling alpha. */
static inline void SetShadowLight(NUVEC *light, unsigned colour, float fade, float farFade)
{
    curlight = *light;
    curlightcol = ((colour >> 24) << 25) + ((colour >> 1) & RGB_HALF_MASK);
    curlightfade = fade;
    curlightfadefar = farFade;
}

/* Select a texture, display buffer or normal depth buffer for Z writes. */
void NuRndrSetZBuffer(RNDRSTREAM *rs, int depth)
{
    sceGsFrame frame;
    nurndr_curr_zt = depth;
    if (depth <= 0) {
        NuRndrStreamClearZBState();
        rs->ptr.voidptr = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSH, VIF_DIRECT);
        rs->ptr.dmatag[-1].mark = DMA_MARK_Z;
        rs->ptr.voidptr = vtBeginDirect(--rs->ptr.viftag, 0);
        GIF_BEGIN(rs);
        switch (depth) {
        default:
            NuPs2GetCurrentBackBuffer(&frame);
            NuRndrStreamSetZBState(frame.FBP << 5, frame.PSM, 0);
            rs->ptr.voidptr = NuRndrStreamAddZBState(rs->ptr.voidptr, 1);
            break;
        case FRONT_TARGET:
            NuPs2GetCurrentFrontBuffer(&frame);
            NuRndrStreamSetZBState(frame.FBP << 5, frame.PSM, 0);
            rs->ptr.voidptr = NuRndrStreamAddZBState(rs->ptr.voidptr, 1);
            break;
        case DEFAULT_DEPTH:
            rs->ptr.voidptr = NuPs2CopyCurrentZBuffer(rs->ptr.voidptr);
            break;
        }
        GIF_END(rs);
    } else {
        rs->ptr.voidptr = NuTexSetZBuffer(rs->ptr.voidptr, depth);
    }
}

/* Bind a render texture or map one of the display buffers to FRAME. */
void NuRndrSetRTarget(RNDRSTREAM *rs, int target)
{
    NuFramePacket state;
    void *packet;

    nurndr_curr_rt = target;
    if (target <= 0) {
        rs->ptr.voidptr = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSHA, VIF_DIRECT);
        rs->ptr.dmatag[-1].mark = DMA_MARK_FRAME;
        rs->ptr.voidptr = vtBeginDirect(--rs->ptr.viftag, 0);
        GIF_BEGIN(rs);
        packet = &state;
        switch (target) {
        default:
            NuPs2CopyCurrentBackBuffer(packet);
            rs->ptr.voidptr = NuPs2CopyCurrentBackBuffer(rs->ptr.voidptr);
            break;
        case FRONT_TARGET:
            NuPs2CopyCurrentFrontBuffer(packet);
            rs->ptr.voidptr = NuPs2CopyCurrentFrontBuffer(rs->ptr.voidptr);
            break;
        case DEFAULT_DEPTH:
            NuPs2GetCurrentBackBuffer(&state.frame);
            NuPs2GetCurrentZBuffer(&state.z);
            state.frame.FBP = state.z.ZBP;
            state.frame.PSM = state.z.PSM | DEPTH_FORMAT;
            *rs->ptr.frame++ = state.frame;
            *rs->ptr.u64++ = GS_FRAME_1;
            break;
        case Z32_TARGET:
            NuPs2GetCurrentBackBuffer(&state.frame);
            NuPs2GetCurrentZBuffer(&state.z);
            state.frame.FBP = state.z.ZBP;
            state.frame.PSM = DEPTH_FORMAT;
            *rs->ptr.frame++ = state.frame;
            *rs->ptr.u64++ = GS_FRAME_1;
            break;
        }
        GIF_END(rs);
        nurndr_pixel_width = PS2_REZ_W;
        nurndr_pixel_height = PS2_REZ_H;
        nurndr_pixel_p2w = Ps2TxValToPowerOfTwo(PS2_REZ_W);
        nurndr_pixel_p2h = Ps2TxValToPowerOfTwo(PS2_REZ_H);
        cur_rt.FBP = state.frame.FBP;
        cur_rt.FBW = state.frame.FBW;
        cur_rt.PSM = state.frame.PSM;
    } else {
        rs->ptr.voidptr = NuTexSetRenderTarget(rs->ptr.voidptr, target);
    }
}

/* Update the GS origin with the selected field offset. */
void NuRndrSetHalfPixel(RNDRSTREAM *rs, int enable)
{
    nurndr_curr_ho = enable ? nurndr_half_offset : 0;
    rs->ptr.voidptr = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSHA, VIF_DIRECT);
    rs->ptr.voidptr = vtBeginDirect(--rs->ptr.viftag, 0);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = GS_XOFF | ((unsigned long)(GS_YOFF + nurndr_curr_ho) << 32);
    *rs->ptr.u64++ = GS_XYOFFSET_1;
    GIF_END(rs);
}

/* Select the colour and depth buffers and reset the drawing area. */
int NuRndrBeginSceneEx(int target, int depth, int halfPixel)
{
    RNDRSTREAM *rs = rndrstream_system;

    NuRndrStreamLink(rs);
    NuRndrSetRTarget(rs, target);
    NuRndrSetZBuffer(rs, depth);
    rndrstream_free.voidptr = vpDmaTag_Next(rs->ptr.voidptr, NULL);
    nurndr_curr_ho = halfPixel ? nurndr_half_offset : 0;
    NuRndrSetXYOffset(GS_XOFF, GS_YOFF + nurndr_curr_ho);
    NuRndrSetScissor(0, 0, nurndr_pixel_width - 1, nurndr_pixel_height - 1);
    if (target <= 0)
        NuRndrSetFrameMask(FRAME_ALPHA_MASK, 0);
    else
        NuRndrSetFrameMask(0, 1);
    return 1;
}

/* Submit the selected material priorities and ordering table. */
void NuRndrFlush(int mask)
{
    if (mask & MTLS_MASK)
        NuMtlBuildRenderList(mask & MTLS_MASK);
    if (mask & OT_MASK)
        NuRndrOTFlush();
    NuRndrStreamFlush();
}

/* End a scene with the given flush mask. */
void NuRndrEndSceneEx(int mask)
{
    NuRndrFlush(mask);
}

/* Flush all scene queues. */
void NuRndrEndScene(void)
{
    NuRndrEndSceneEx(MTLS_MASK | OT_MASK);
}

/* Clear the scissored area in 64-pixel columns on the system stream. */
void NuRndrClear(int flags, int colour, float depth)
{
    RNDRSTREAM *rs;
    int mask, z, x, right, y, bottom, *offset;
    unsigned short *scissor;

    if (flags & CLEAR_KEEP_QUEUES)
        NuRndrFlush(0);
    else
        NuRndrFlush(MTLS_MASK | OT_MASK);
    rs = rndrstream_system;
    NuRndrStreamLink(rs);
    mask = cur_rt.FBMSK;
    cur_rt.FBMSK = 0;
    NuRndrStreamSetMisc(rs);
    cur_rt.FBMSK = mask;
    scissor = NuRndrStreamGetScissor();
    offset = NuRndrStreamGetOffset();
    BEGIN_DIRECT(rs, 0);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = ps2video_display_cfg.draw01.zbuf1.ZBP | (ps2video_display_cfg.draw01.zbuf1.PSM << 24);
    *rs->ptr.u64++ = GS_ZBUF_1;
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    rs->ptr.voidptr = NuRndrStreamAddZBStateNoDmaTag(rs->ptr.voidptr, 1);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = 0;
    *rs->ptr.u64++ = GS_PRMODE;
    *rs->ptr.u64 = 0;
    switch (flags & (CLEAR_COLOUR | CLEAR_DEPTH)) {
    case CLEAR_COLOUR:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 1;
        break;
    case CLEAR_DEPTH:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 2;
        break;
    case CLEAR_COLOUR | CLEAR_DEPTH:
    default:
        rs->ptr.test->ATE = 0;
        break;
    }
    rs->ptr.test->DATE = 0;
    rs->ptr.test->ZTE = 1;
    rs->ptr.test->ZTST = 1;
    rs->ptr.test++;
    *rs->ptr.u64++ = GS_TEST_1;
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    z = (1.0f - depth) * CLEAR_Z_MAX;
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 1, GS_SPRITE,
                                      GIF_PACKED, 3, GS_RGBAQ, GS_XYZ2, GS_XYZ2);
    x = (scissor[0] << 4) + offset[0];
    right = (scissor[1] << 4) + offset[0] + 16;
    y = (scissor[2] << 4) + offset[1];
    bottom = (scissor[3] << 4) + offset[1] + 16;
    do {
        int next = x + CLEAR_STEP;
        PUT_RGBA(rs->ptr, colour);
        PUT_XYZ(rs->ptr, x, y, z);
        PUT_XYZ(rs->ptr, MIN(right, next), bottom, z);
        x = next;
    } while (x < right);
    GIF_END(rs);
    STREAM_END(rs);
}

/* Clear the scissored area in 64-pixel columns on the material stream. */
void NuRndrClearMtl(int flags, int colour, float depth, NUMTL *mtl)
{
    RNDRSTREAM *rs;
    int mask, z, x, right, y, bottom, *offset;
    unsigned short *scissor;

    if (!mtl)
        mtl = numtl_defaultmtl2d;
    rs = &mtl->rs;
    NuRndrStreamLink(rs);
    mask = cur_rt.FBMSK;
    cur_rt.FBMSK = 0;
    NuRndrStreamSetMisc(rs);
    cur_rt.FBMSK = mask;
    scissor = NuRndrStreamGetScissor();
    offset = NuRndrStreamGetOffset();
    BEGIN_DIRECT(rs, 0);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = ps2video_display_cfg.draw01.zbuf1.ZBP | (ps2video_display_cfg.draw01.zbuf1.PSM << 24);
    *rs->ptr.u64++ = GS_ZBUF_1;
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    rs->ptr.voidptr = NuRndrStreamAddZBStateNoDmaTag(rs->ptr.voidptr, 1);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = 0;
    *rs->ptr.u64++ = GS_PRMODE;
    *rs->ptr.u64 = 0;
    switch (flags & (CLEAR_COLOUR | CLEAR_DEPTH)) {
    case CLEAR_COLOUR:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 1;
        break;
    case CLEAR_DEPTH:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 2;
        break;
    case CLEAR_COLOUR | CLEAR_DEPTH:
    default:
        rs->ptr.test->ATE = 0;
        break;
    }
    rs->ptr.test->DATE = 0;
    rs->ptr.test->ZTE = 1;
    rs->ptr.test->ZTST = 1;
    rs->ptr.test++;
    *rs->ptr.u64++ = GS_TEST_1;
    rs->ptr.voidptr = gsCloseGifPacket(rs->ptr.voidptr);
    z = (1.0f - depth) * CLEAR_Z_MAX;
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 1, GS_SPRITE,
                                      GIF_PACKED, 3, GS_RGBAQ, GS_XYZ2, GS_XYZ2);
    x = (scissor[0] << 4) + offset[0];
    right = (scissor[1] << 4) + offset[0] + 16;
    y = (scissor[2] << 4) + offset[1];
    bottom = (scissor[3] << 4) + offset[1] + 16;
    do {
        int next = x + CLEAR_STEP;
        PUT_RGBA(rs->ptr, colour);
        PUT_XYZ(rs->ptr, x, y, z);
        PUT_XYZ(rs->ptr, MIN(right, next), bottom, z);
        x = next;
    } while (x < right);
    GIF_END(rs);
    STREAM_END(rs);
}

/* Clear with a vertical colour gradient over the viewport. */
void NuRndrGradClear(int flags, int top, int bottom, float depth)
{
    RNDRSTREAM *rs;
    int z;

    if (flags & CLEAR_KEEP_QUEUES)
        NuRndrFlush(0);
    else
        NuRndrFlush(MTLS_MASK | OT_MASK);
    rs = rndrstream_system;
    NuRndrStreamLink(rs);
    NuRndrStreamSetMisc(rs);
    BEGIN_DIRECT(rs, 0);
    GIF_BEGIN(rs);
    *rs->ptr.u64++ = ps2video_display_cfg.draw01.zbuf1.ZBP | (ps2video_display_cfg.draw01.zbuf1.PSM << 24);
    *rs->ptr.u64++ = GS_ZBUF_1;
    GIF_END(rs);
    rs->ptr.voidptr = NuRndrStreamAddZBState(rs->ptr.voidptr, 1);
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_CLEAR;
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = 0;
    *rs->ptr.u32++ = VIF_FLUSHE;
    *rs->ptr.u32++ = VIF_DIRECT | 12;
    *rs->ptr.u64++ = GIF_CLEAR_MODE;
    *rs->ptr.u64++ = GIF_CLEAR_REGS;
    *rs->ptr.u64++ = 8;
    *rs->ptr.u64++ = GS_PRMODE;
    *rs->ptr.u64 = 0;
    switch (flags) {
    case CLEAR_COLOUR:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 1;
        break;
    case CLEAR_DEPTH:
        rs->ptr.test->ATE = 1;
        rs->ptr.test->ATST = 0;
        rs->ptr.test->AFAIL = 2;
        break;
    case CLEAR_COLOUR | CLEAR_DEPTH:
    default:
        rs->ptr.test->ATE = 0;
        break;
    }
    rs->ptr.test->DATE = 0;
    rs->ptr.test->ZTE = 1;
    rs->ptr.test->ZTST = 1;
    rs->ptr.test++;
    *rs->ptr.u64++ = GS_TEST_1;
    z = (1.0f - depth) * CLEAR_Z_MAX;
    *rs->ptr.u64++ = GIF_GRADIENT_TAG;
    *rs->ptr.u64++ = GIF_GRADIENT_REGS;
    *rs->ptr.u32++ = top & 255;
    *rs->ptr.u32++ = (top >> 8) & 255;
    *rs->ptr.u32++ = (top >> 16) & 255;
    *rs->ptr.u32++ = 128;
    PUT_XYZ(rs->ptr, (int)NuVpPixelWidth(0.0f), (int)NuVpPixelHeight(0.0f), z);
    *rs->ptr.u32++ = top & 255;
    *rs->ptr.u32++ = (top >> 8) & 255;
    *rs->ptr.u32++ = (top >> 16) & 255;
    *rs->ptr.u32++ = 128;
    PUT_XYZ(rs->ptr, (int)NuVpPixelWidth(1.0f), (int)NuVpPixelHeight(0.0f), z);
    *rs->ptr.u32++ = bottom & 255;
    *rs->ptr.u32++ = (bottom >> 8) & 255;
    *rs->ptr.u32++ = (bottom >> 16) & 255;
    *rs->ptr.u32++ = 128;
    PUT_XYZ(rs->ptr, (int)NuVpPixelWidth(0.0f), (int)NuVpPixelHeight(1.0f), z);
    *rs->ptr.u32++ = bottom & 255;
    *rs->ptr.u32++ = (bottom >> 8) & 255;
    *rs->ptr.u32++ = (bottom >> 16) & 255;
    *rs->ptr.u32++ = 128;
    PUT_XYZ(rs->ptr, (int)NuVpPixelWidth(1.0f), (int)NuVpPixelHeight(1.0f), z);
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    STREAM_END(rs);
}

/* Clip and submit a scene object and its sorted triangles by material. */
int NuRndrGScnObj(NUGOBJ *obj, NUMTX *mtx)
{
    NUGEOM *geom;
    NUFACEONGEOM *face;
    RNDRSTREAM *last = NULL;
    NUMTL *lastMtl = NULL, *mtl;
    int clip;
    int index;

    if (!gobj_enabled)
        return 1;
    clip = NuCameraClipTestExtents(&obj->min, &obj->max, mtx);
    if (clip) {
        NuRndrSetLocalMtx(mtx, clip);
        index = -1;
        for (geom = obj->geom; geom; geom = geom->next) {
            index++;
            if (geom_mtl_dbg && geom_mtl_dbg != geom->mtl)
                continue;
            if (geom_dbg && index != geom_dbg)
                continue;
            mtl = nurndr_forced_mtl ? nurndr_forced_mtl : geom->mtl;
            if (nurndr_forced_mtl_table && mtl->special_id && nurndr_forced_mtl_table[mtl->special_id])
                mtl = nurndr_forced_mtl_table[mtl->special_id];
            do {
                if (mtl != lastMtl) {
                    rndrstream_3d = &mtl->rs;
                    lastMtl = mtl;
                    if (last != rndrstream_3d) {
                        if (last)
                            STREAM_END(last);
                        last = rndrstream_3d;
                        NuRndrStreamLink(rndrstream_3d);
                        NuRndrStreamSetMisc(rndrstream_3d);
                        NuRndrStreamSetViewMtx(rndrstream_3d);
                        NuRndrStreamSetLocalMtx(rndrstream_3d);
                    }
                }
                if (geom->dmastream)
                    DRAW_GEOM(rndrstream_3d, geom->dmastream);
                if (geom->tristream) {
                    STREAM_END(rndrstream_3d);
                    NuRndrOTInsertTriBatch(mtx, clip, mtl, geom->tristream->tris, geom->tristream->count);
                    NuRndrStreamLink(rndrstream_3d);
                }
                mtl = mtl->next;
            } while (mtl);
        }
        for (face = obj->faceon_geom; face; face = face->next) {
            mtl = face->mtl;
            if (mtl != lastMtl) {
                rndrstream_3d = &mtl->rs;
                lastMtl = mtl;
                if (last != rndrstream_3d) {
                    if (last)
                        STREAM_END(last);
                    last = rndrstream_3d;
                    NuRndrStreamLink(rndrstream_3d);
                    NuRndrStreamSetMisc(rndrstream_3d);
                    NuRndrStreamSetViewMtx(rndrstream_3d);
                    if (!face->faceon_type)
                        NuRndrStreamSetLocalMtxEx(rndrstream_3d, 1);
                    else
                        NuRndrStreamSetLocalMtxEx(rndrstream_3d, 2);
                }
            }
            if (face->dmastream)
                DRAW_GEOM(rndrstream_3d, face->dmastream);
        }
        if (last)
            STREAM_END(rndrstream_3d);
    }
    return clip;
}

/* Clip and submit a scene object and its sorted triangles to an open stream. */
int NuRndrGScnObjStream(NUGOBJ *obj, NUMTX *mtx, RNDRSTREAM *rs)
{
    NUGEOM *geom;
    NUFACEONGEOM *face;
    RNDRSTREAM *last = NULL;
    NUMTL *lastMtl = NULL, *mtl;
    int clip;
    int index;

    if (!gobj_enabled)
        return 1;
    clip = NuCameraClipTestExtents(&obj->min, &obj->max, mtx);
    if (clip) {
        NuRndrSetLocalMtx(mtx, clip);
        index = -1;
        for (geom = obj->geom; geom; geom = geom->next) {
            index++;
            if (geom_mtl_dbg && geom_mtl_dbg != geom->mtl)
                continue;
            if (geom_dbg && index != geom_dbg)
                continue;
            mtl = nurndr_forced_mtl ? nurndr_forced_mtl : geom->mtl;
            if (nurndr_forced_mtl_table && mtl->special_id && nurndr_forced_mtl_table[mtl->special_id])
                mtl = nurndr_forced_mtl_table[mtl->special_id];
            do {
                if (mtl != lastMtl) {
                    lastMtl = mtl;
                    if (last != rs) {
                        last = rs;
                        NuRndrStreamSetViewMtx(last);
                        NuRndrStreamSetLocalMtx(last);
                    }
                }
                if (geom->dmastream)
                    DRAW_GEOM(rs, geom->dmastream);
                if (geom->tristream) {
                    STREAM_END(rs);
                    NuRndrOTInsertTriBatch(mtx, clip, mtl, geom->tristream->tris, geom->tristream->count);
                    NuRndrStreamLink(rs);
                }
                mtl = mtl->next;
            } while (mtl);
        }
        for (face = obj->faceon_geom; face; face = face->next) {
            mtl = face->mtl;
            if (mtl != lastMtl) {
                lastMtl = mtl;
                if (last != rs) {
                    last = rs;
                    NuRndrStreamSetViewMtx(last);
                    if (!face->faceon_type)
                        NuRndrStreamSetLocalMtxEx(last, 1);
                    else
                        NuRndrStreamSetLocalMtxEx(last, 2);
                }
            }
            if (face->dmastream)
                DRAW_GEOM(rs, face->dmastream);
        }
    }
    return clip;
}

/* Add a visible instance to a burst and restart the burst when full. */
int NuRndrBurstObjAdd(NUMTX *mtx)
{
    if (burst_gobj) {
        int clip = NuCameraClipTestExtents(&burst_gobj->min, &burst_gobj->max, mtx);
        if (clip) {
            *burst_outcode_ptr++ = clip;
            *burst_mtx_ptr++ = *mtx;
            if (++num_burst_objs >= max_burst_objs) {
                NUGOBJ *obj = burst_gobj;
                NuRndrBurstObjEnd();
                OpenDefaultBurst(obj, burst_cb);
            }
            return clip;
        }
    } else {
        NuErrorProlog(RNDR_FILE, 2572)("NuRndrBurstObjAdd without NuRndrBurstObjBegin");
    }
    return 0;
}

/* Append an instance known to be on screen. */
void NuRndrBurstObjAddOn(NUMTX *mtx)
{
    *burst_outcode_ptr++ = 1;
    *burst_mtx_ptr++ = *mtx;
    if (++num_burst_objs >= max_burst_objs) {
        NUGOBJ *obj = burst_gobj;
        NuRndrBurstObjEnd();
        OpenDefaultBurst(obj, burst_cb);
    }
}

/* Submit burst geometry using each instance clip code. */
void NuRndrBurstObjEnd(void)
{
    NuDmaPair call;
    sceDmaTag *tag;
    NUGEOM *geom;
    NUMTL *mtl;
    RNDRSTREAM *rs;

    if (num_burst_objs) {
        tag = &call.tag;
        for (geom = burst_gobj->geom; geom; geom = geom->next) {
            vpDmaTag_Call(tag, geom->dmastream);
            if (!geom->dmastream)
                continue;
            for (mtl = geom->mtl; mtl; mtl = mtl->next) {
                rs = &mtl->rs;
                if (rs) {
                    NuRndrStreamLink(rs);
                    NuRndrStreamSetMisc(rs);
                    NuRndrStreamSetViewMtx(rs);
                    burst_mtx_ptr = burst_mtx_base + num_burst_objs;
                    burst_outcode_ptr = burst_outcode_base + num_burst_objs;
                    if (burst_cb) {
                        while (burst_mtx_ptr > burst_mtx_base) {
                            NuDmaPair *dst;
                            NuRndrSetLocalMtx(--burst_mtx_ptr, *--burst_outcode_ptr);
                            NuRndrStreamSetLocalMtx(rs);
                            burst_cb(rs, burst_mtx_ptr, *burst_outcode_ptr);
                            dst = rs->ptr.voidptr;
                            *dst++ = call;
                            rs->ptr.voidptr = dst;
                        }
                    } else {
                        while (burst_mtx_ptr > burst_mtx_base) {
                            NuDmaPair *dst;
                            NuRndrSetLocalMtx(--burst_mtx_ptr, *--burst_outcode_ptr);
                            NuRndrStreamSetLocalMtx(rs);
                            dst = rs->ptr.voidptr;
                            *dst++ = call;
                            rs->ptr.voidptr = dst;
                        }
                    }
                    STREAM_END(rs);
                }
            }
        }
    }
    num_burst_objs = 0;
    burst_gobj = NULL;
}

/* Finish a burst with a caller-supplied instance count. */
void NuRndrBurstObjEndCnt(int count)
{
    num_burst_objs = count;
    NuRndrBurstObjEnd();
}

/* Submit burst geometry without clipping. */
void NuRndrBurstObjEndNoClip(void)
{
    NuDmaPair call;
    sceDmaTag *tag;
    NUGEOM *geom;
    NUMTL *mtl;
    RNDRSTREAM *rs;

    if (num_burst_objs) {
        tag = &call.tag;
        for (geom = burst_gobj->geom; geom; geom = geom->next) {
            vpDmaTag_Call(tag, geom->dmastream);
            if (!geom->dmastream)
                continue;
            for (mtl = geom->mtl; mtl; mtl = mtl->next) {
                rs = &mtl->rs;
                if (rs) {
                    NuRndrStreamLink(rs);
                    NuRndrStreamSetMisc(rs);
                    NuRndrStreamSetViewMtx(rs);
                    burst_mtx_ptr = burst_mtx_base + num_burst_objs;
                    if (burst_cb) {
                        while (burst_mtx_ptr > burst_mtx_base) {
                            NuDmaPair *dst;
                            NuRndrSetLocalMtx(--burst_mtx_ptr, 1);
                            NuRndrStreamSetLocalMtx(rs);
                            burst_cb(rs, burst_mtx_ptr, *burst_outcode_ptr);
                            dst = rs->ptr.voidptr;
                            *dst++ = call;
                            rs->ptr.voidptr = dst;
                        }
                    } else {
                        while (burst_mtx_ptr > burst_mtx_base) {
                            NuDmaPair *dst;
                            NuRndrSetLocalMtx(--burst_mtx_ptr, 1);
                            NuRndrStreamSetLocalMtx(rs);
                            dst = rs->ptr.voidptr;
                            *dst++ = call;
                            rs->ptr.voidptr = dst;
                        }
                    }
                    STREAM_END(rs);
                }
            }
        }
    }
    num_burst_objs = 0;
    burst_gobj = NULL;
}

/* Finish a burst with an explicit count and no clipping. */
void NuRndrBurstObjEndCntNoClip(int count)
{
    num_burst_objs = count;
    NuRndrBurstObjEndNoClip();
}

/* Submit burst geometry and upload the grass displacement table. */
void NuRndrBurstGrass(void *dma, NUVEC *offset, int phase, int step, float size)
{
    NuDmaPair call;
    sceDmaTag *tag;
    NUGEOM *geom;
    NUMTL *mtl;
    RNDRSTREAM *rs;
    int i, angle;

    if (num_burst_objs) {
        tag = &call.tag;
        for (geom = burst_gobj->geom; geom; geom = geom->next) {
            vpDmaTag_Call(tag, geom->dmastream);
            if (!geom->dmastream)
                continue;
            for (mtl = geom->mtl; mtl; mtl = mtl->next) {
                rs = &mtl->rs;
                if (rs) {
                    NuRndrStreamLink(rs);
                    NuRndrStreamSetMisc(rs);
                    NuRndrStreamSetViewMtx(rs);
                    burst_mtx_ptr = burst_mtxs + num_burst_objs;
                    burst_outcode_ptr = burst_outcodes + num_burst_objs;
                    while (burst_mtx_ptr > burst_mtxs) {
                        NuDmaPair *dst;
                        NuRndrSetLocalMtx(--burst_mtx_ptr, *--burst_outcode_ptr);
                        NuRndrStreamSetLocalMtx(rs);
                        dst = rs->ptr.voidptr;
                        *dst++ = call;
                        rs->ptr.voidptr = dst;
                    }
                    angle = phase;
                    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
                    *rs->ptr.u32++ = VIF_FLUSHA;
                    *rs->ptr.u32++ = VIF_UNPACK(VIF_V3_32, 64, VU_GRASS);
                    for (i = 63; i >= 0; i--, angle += step) {
                        *rs->ptr.f32++ = size + SIN16(angle) * size * 0.5f;
                        *rs->ptr.f32++ = offset->y;
                        *rs->ptr.f32++ = size + COS16(angle) * size * 0.5f;
                    }
                    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
                    rs->ptr.voidptr = vpDmaTag_Call(rs->ptr.voidptr, dma);
                    STREAM_END(rs);
                }
            }
        }
    }
    num_burst_objs = 0;
    burst_gobj = NULL;
}

/* Clip and submit linked objects with their origin offsets by material. */
int NuRndrGobj(NUGOBJ *obj, NUMTX *mtx)
{
    NUGEOM *geom;
    NUFACEONGEOM *face;
    RNDRSTREAM *last = NULL;
    NUMTL *lastMtl = NULL, *mtl;
    int clip;
    int result = -1;
    int linked = obj->next_gobj != NULL;
    NUMTX local, offset;

    for (; obj; obj = obj->next_gobj) {
        if (linked) {
            NuMtxSetIdentity(&offset);
            offset._30 = obj->origin.x;
            offset._31 = obj->origin.y;
            offset._32 = obj->origin.z;
            NuMtxMul(&local, &offset, mtx);
            clip = NuCameraClipTestExtents(&obj->min, &obj->max, &local);
        } else {
            clip = NuCameraClipTestExtents(&obj->min, &obj->max, mtx);
        }
        if (result == -1)
            result = clip;
        else if ((result == 1 && clip != 1) || (result == 0 && clip != 0))
            result = 2;
        if (!clip)
            continue;
        if (linked)
            NuRndrSetLocalMtx(&local, clip);
        else
            NuRndrSetLocalMtx(mtx, clip);
        for (geom = obj->geom; geom; geom = geom->next) {
            mtl = geom->mtl;
            if (!mtl)
                NuDebugMsgProlog(RNDR_FILE, 2865)("Warning - geom has no material");
            else if (nurndr_forced_mtl)
                mtl = nurndr_forced_mtl;
            else if (nurndr_forced_mtl_table && mtl->special_id && nurndr_forced_mtl_table[mtl->special_id])
                mtl = nurndr_forced_mtl_table[mtl->special_id];
            do {
                if (mtl != lastMtl) {
                    rndrstream_3d = &mtl->rs;
                    lastMtl = mtl;
                    if (last != rndrstream_3d) {
                        if (last)
                            STREAM_END(last);
                        last = rndrstream_3d;
                        NuRndrStreamLink(rndrstream_3d);
                        NuRndrStreamSetMisc(rndrstream_3d);
                        NuRndrStreamSetViewMtx(rndrstream_3d);
                        NuRndrStreamSetLocalMtx(rndrstream_3d);
                    }
                }
                DRAW_GEOM(rndrstream_3d, geom->dmastream);
                mtl = mtl->next;
            } while (mtl);
        }
        for (face = obj->faceon_geom; face; face = face->next) {
            if (!face->mtl)
                NuDebugMsgProlog(RNDR_FILE, 2915)("Warning - fgeom has no material");
            mtl = face->mtl;
            if (mtl != lastMtl) {
                rndrstream_3d = &mtl->rs;
                lastMtl = mtl;
                if (last != rndrstream_3d) {
                    if (last)
                        STREAM_END(last);
                    last = rndrstream_3d;
                    NuRndrStreamLink(rndrstream_3d);
                    NuRndrStreamSetMisc(rndrstream_3d);
                    NuRndrStreamSetViewMtx(rndrstream_3d);
                    if (!face->faceon_type)
                        NuRndrStreamSetLocalMtxEx(rndrstream_3d, 1);
                    else
                        NuRndrStreamSetLocalMtxEx(rndrstream_3d, 2);
                }
            }
            DRAW_GEOM(rndrstream_3d, face->dmastream);
        }
        if (last) {
            STREAM_END(rndrstream_3d);
            last = NULL;
            lastMtl = NULL;
        }
    }
    return result;
}

/* Clip and submit linked objects with their origin offsets to an open stream. */
int NuRndrGobjStream(NUGOBJ *obj, NUMTX *mtx, RNDRSTREAM *rs)
{
    NUGEOM *geom;
    NUFACEONGEOM *face;
    RNDRSTREAM *last = NULL;
    NUMTL *lastMtl = NULL, *mtl;
    int clip;
    int result = -1;
    int linked = obj->next_gobj != NULL;
    NUMTX local, offset;

    for (; obj; obj = obj->next_gobj) {
        if (linked) {
            NuMtxSetIdentity(&offset);
            offset._30 = obj->origin.x;
            offset._31 = obj->origin.y;
            offset._32 = obj->origin.z;
            NuMtxMul(&local, &offset, mtx);
            clip = NuCameraClipTestExtents(&obj->min, &obj->max, &local);
        } else {
            clip = NuCameraClipTestExtents(&obj->min, &obj->max, mtx);
        }
        if (result == -1)
            result = clip;
        else if ((result == 1 && clip != 1) || (result == 0 && clip != 0))
            result = 2;
        if (!clip)
            continue;
        if (linked)
            NuRndrSetLocalMtx(&local, clip);
        else
            NuRndrSetLocalMtx(mtx, clip);
        for (geom = obj->geom; geom; geom = geom->next) {
            mtl = geom->mtl;
            if (!mtl)
                NuDebugMsgProlog(RNDR_FILE, 3023)("Warning - geom has no material");
            else if (nurndr_forced_mtl)
                mtl = nurndr_forced_mtl;
            else if (nurndr_forced_mtl_table && mtl->special_id && nurndr_forced_mtl_table[mtl->special_id])
                mtl = nurndr_forced_mtl_table[mtl->special_id];
            do {
                if (mtl != lastMtl) {
                    lastMtl = mtl;
                    if (last != rs) {
                        last = rs;
                        NuRndrStreamSetViewMtx(rs);
                        NuRndrStreamSetLocalMtx(rs);
                    }
                }
                DRAW_GEOM(rs, geom->dmastream);
                mtl = mtl->next;
            } while (mtl);
        }
        for (face = obj->faceon_geom; face; face = face->next) {
            if (!face->mtl)
                NuDebugMsgProlog(RNDR_FILE, 3071)("Warning - fgeom has no material");
            mtl = face->mtl;
            if (mtl != lastMtl) {
                lastMtl = mtl;
                if (last != rs) {
                    last = rs;
                    NuRndrStreamSetViewMtx(rs);
                    if (!face->faceon_type)
                        NuRndrStreamSetLocalMtxEx(rs, 1);
                    else
                        NuRndrStreamSetLocalMtxEx(rs, 2);
                }
            }
            DRAW_GEOM(rs, face->dmastream);
        }
        if (last) {
            last = NULL;
            lastMtl = NULL;
        }
    }
    return result;
}

/* Snapshot the particle header and chain its body and draw data. */
void NuRndrParticleGroup(void *dma, PartHeader *header, NUMTL *mtl, NUMTX *matrix,
                         float time, int id, float sx, float sy, float fade)
{
    PartHeader *copy;
    if (testforcepart)
        header = testforcepart;
    copy = NuRndrStreamAlloc(3);
    header->gtime = time;
    header->gsx = sx / PARTICLE_X_SCALE;
    header->gsy = sy / PARTICLE_Y_SCALE;
    header->fd = fade;
    memcpy(copy, header, sizeof(header->DmaHeader) + 8 * sizeof(float));
    NuRndrStreamLink(rndrstream_ptl);
    NuRndrStreamSetMisc(rndrstream_ptl);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_CntEx(rndrstream_ptl->ptr.voidptr, VIF_FLUSHA, 0);
    STREAM_END(rndrstream_ptl);
    NuRndrSetLocalMtx(matrix, 1);
    NuRndrStreamLink(rndrstream_ptl);
    NuRndrStreamSetMisc(rndrstream_ptl);
    rndrstream_ptl->view_mtx_id = -1;
    NuRndrStreamSetViewMtx(rndrstream_ptl);
    NuRndrStreamSetLocalMtx(rndrstream_ptl);
    NuRndrStreamAddMtl(rndrstream_ptl, mtl);
    PartDebugHeader(header, id);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_Call(rndrstream_ptl->ptr.voidptr, copy);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_Call(rndrstream_ptl->ptr.voidptr, header->DmaBody);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_Call(rndrstream_ptl->ptr.voidptr, dma);
    rndrstream_ptl->ptr.voidptr = vpDmaTag_CntEx(rndrstream_ptl->ptr.voidptr, VIF_FLUSHA, 0);
    STREAM_END(rndrstream_ptl);
}

/* Build the VU packet for both colour channels. */
void *NuRndrFxBlueAndGreenData(int code, void *data)
{
    VARIPTR p;
    void *packet = NuRndrStreamAlloc(24);
    sceGifPackAd ad;
    int i;

    p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, 21, VU_BASE));
    FX_GIF(p, FX_TAG_COLOUR, GS_RGBAQ);
    FX_GIF(p, FX_TAG_COLOUR, GIF_AD);
    ad.DATA = FX_ALPHA_SOURCE;
    ad.ADDR = GS_ALPHA_1;
    *p.u64++ = ad.DATA;
    *p.u64++ = ad.ADDR;
    ad.DATA = FX_ALPHA_ADD;
    ad.ADDR = GS_ALPHA_1;
    *p.u64++ = ad.DATA;
    *p.u64++ = ad.ADDR;
    FX_GIF(p, FX_TAG_ST, FX_ST_REGS);
    for (i = 0; i < FX_CHANNEL_STRIPS; i++) {
        float u = i * 128.0f / 1024.0f + 0.0625f;
        float x = (i & 1) * FX_CHANNEL_WIDTH;
        float y = (i & 0xfe) * 16.0f;
        *p.f32++ = 0.0f;
        *p.f32++ = u;
        *p.f32++ = x * 16.0f;
        *p.f32++ = y * 16.0f;
        *p.f32++ = 0.015625f;
        *p.f32++ = u;
        *p.f32++ = (x + 64.0f) * 16.0f;
        *p.f32++ = y * 16.0f;
    }
    *p.u32++ = VIF_MSCAL(code);
    *p.u32++ = VIF_FLUSHA;
    *p.u32++ = 0;
    *p.u32++ = 0;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Build the VU packet for sprite tracks. */
void *NuRndrFxSpriteSet(int code, FxSpriteSet *data)
{
    VARIPTR p;
    void *packet = NuRndrStreamAlloc(8 + data->tablecount * 5);
    int i;

    p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, data->tablecount * 5 + 4, VU_BASE));
    FX_GIF(p, FX_TAG_SPRITE, GS_RGBAQ);
    FX_GIF(p, FX_TAG_ST, FX_ST_REGS);
    *p.f32++ = data->zval;
    *p.f32++ = 0.0f;
    *p.u32++ = data->oiterations;
    *p.u32++ = data->tablecount;
    *p.f32++ = data->oustep;
    *p.f32++ = data->ovstep;
    *p.f32++ = data->oxstep;
    *p.f32++ = data->oystep;
    for (i = 0; i < data->tablecount; i++) {
        *p.u32++ = 0;
        *p.u32++ = 0;
        *p.u32++ = 0;
        *p.u32++ = data->iterations[i];
        *p.u32++ = data->rgba[i];
        *p.u32++ = data->rgba[i] >> 8;
        *p.u32++ = data->rgba[i] >> 16;
        *p.u32++ = data->rgba[i] >> 24;
        *p.f32++ = data->ustart[i];
        *p.f32++ = data->vstart[i];
        *p.f32++ = data->xstart[i];
        *p.f32++ = data->ystart[i];
        *p.f32++ = data->uw[i];
        *p.f32++ = data->vh[i];
        *p.f32++ = data->xw[i];
        *p.f32++ = data->yh[i];
        *p.f32++ = data->ustep[i];
        *p.f32++ = data->vstep[i];
        *p.f32++ = data->xstep[i];
        *p.f32++ = data->ystep[i];
    }
    *p.u32++ = VIF_MSCAL(code);
    *p.u32++ = VIF_FLUSHA;
    *p.u32++ = 0;
    *p.u32++ = 0;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Build the VU packet for paired sprite tracks. */
void *NuRndrFxSprite2Set(int code, FxSprite2Set *data)
{
    VARIPTR p;
    void *packet = NuRndrStreamAlloc(8 + data->tablecount * 8);
    int i;

    p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, data->tablecount * 8 + 4, VU_BASE));
    FX_GIF(p, FX_TAG_SPRITE, GS_RGBAQ);
    FX_GIF(p, FX_TAG_ST, FX_ST_REGS);
    *p.u32++ = (int)data->zval;
    *p.f32++ = 0.0f;
    *p.u32++ = data->oiterations;
    *p.u32++ = data->tablecount;
    *p.f32++ = data->oustep;
    *p.f32++ = data->ovstep;
    *p.f32++ = data->oxstep;
    *p.f32++ = data->oystep;
    for (i = 0; i < data->tablecount; i++) {
        *p.u32++ = 0;
        *p.u32++ = 0;
        *p.u32++ = 0;
        *p.u32++ = data->iterations[i];
        *p.u32++ = data->rgba[i];
        *p.u32++ = data->rgba[i] >> 8;
        *p.u32++ = data->rgba[i] >> 16;
        *p.u32++ = data->rgba[i] >> 24;
        *p.f32++ = data->ustart[i];
        *p.f32++ = data->vstart[i];
        *p.f32++ = data->xstart[i];
        *p.f32++ = data->ystart[i];
        *p.f32++ = data->uw[i];
        *p.f32++ = data->vh[i];
        *p.f32++ = data->xw[i];
        *p.f32++ = data->yh[i];
        *p.f32++ = data->ustep[i];
        *p.f32++ = data->vstep[i];
        *p.f32++ = data->xstep[i];
        *p.f32++ = data->ystep[i];
        *p.f32++ = data->ustart2[i];
        *p.f32++ = data->vstart2[i];
        *p.f32++ = data->xstart2[i];
        *p.f32++ = data->ystart2[i];
        *p.f32++ = data->uw2[i];
        *p.f32++ = data->vh2[i];
        *p.f32++ = data->xw2[i];
        *p.f32++ = data->yh2[i];
        *p.f32++ = data->ustep2[i];
        *p.f32++ = data->vstep2[i];
        *p.f32++ = data->xstep2[i];
        *p.f32++ = data->ystep2[i];
    }
    *p.u32++ = VIF_MSCAL(code);
    *p.u32++ = VIF_FLUSHA;
    *p.u32++ = 0;
    *p.u32++ = 0;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Dispatch an effect packet with a temporary zero GS origin. */
void NuRndrFxCode(int code, void *data, void *setup, NUMTL *mtl)
{
    void *packet;
    switch (code) {
    case FX_BLUE:
    case FX_GREEN:
        {
            FxBlueOrGreenData *fx = data;
            VARIPTR p;
            NuGif header;
            packet = NuRndrStreamAlloc(16);
            p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, 4, VU_BASE));
            header.value[0] = FX_TAG_COLOUR;
            *p.u32 = header.words[0]; p.u32++;
            *p.u32 = header.words[1]; p.u32++;
            *p.u32 = GS_RGBAQ; p.u32++;
            *p.u32 = 0; p.u32++;
            header.value[0] = FX_TAG_ST;
            *p.u32 = header.words[0]; p.u32++;
            *p.u32 = header.words[1]; p.u32++;
            *p.u32 = FX_ST_REGS; p.u32++;
            *p.u32 = 0; p.u32++;
            *p.f32 = fx->x; p.f32++;
            *p.f32 = fx->y; p.f32++;
            *p.f32 = fx->w; p.f32++;
            *p.f32 = fx->h; p.f32++;
            *p.f32 = fx->xoff; p.f32++;
            *p.u32 = 0; p.u32++;
            *p.u32 = 0; p.u32++;
            *p.u32 = 0; p.u32++;
            *p.u32 = VIF_MSCAL(code); p.u32++;
            *p.u32 = VIF_FLUSHA; p.u32++;
            vpDmaTag_Close(p.voidptr);
        }
        break;
    case FX_BOTH:
        packet = NuRndrFxBlueAndGreenData(code, data);
        break;
    case FX_SPRITES:
        packet = NuRndrFxSpriteSet(code, data);
        break;
    case FX_DOUBLE:
    case FX_DOUBLE_ALT:
        packet = NuRndrFxSprite2Set(code, data);
        break;
    default:
        return;
    }
    LINK_MTL(rndrstream_fx, mtl);
    BEGIN_DIRECT(rndrstream_fx, 0);
    GIF_BEGIN(rndrstream_fx);
    *rndrstream_fx->ptr.u64++ = 0;
    *rndrstream_fx->ptr.u64++ = GS_XYOFFSET_1;
    GIF_END(rndrstream_fx);
    if (setup)
        rndrstream_fx->ptr.voidptr = vpDmaTag_Call(rndrstream_fx->ptr.voidptr, setup);
    rndrstream_fx->ptr.voidptr = vpDmaTag_Call(rndrstream_fx->ptr.voidptr, packet);
    BEGIN_DIRECT(rndrstream_fx, VIF_FLUSHA);
    GIF_BEGIN(rndrstream_fx);
    *rndrstream_fx->ptr.u64++ = TARGET_X | ((unsigned long)TARGET_Y << 32);
    *rndrstream_fx->ptr.u64++ = GS_XYOFFSET_1;
    GIF_END(rndrstream_fx);
    STREAM_END(rndrstream_fx);
}

/* Copy the skin DMA chain, relocating joint references to the stream matrices. */
int NuRndrGobjSkin(NUGOBJ *obj, NUMTX *place, int count, NUMTX *matrices, DEFORMERWEIGHTSARRAY *weights, int clip)
{
    RNDRSTREAM *last = NULL;
    NUMTL *lastMtl = NULL, *mtl;
    NUGEOM *geom;
    NuDmaPair *tag;
    int index;

    if (clip) {
        NuRndrSetLocalMtx(place, clip);
        for (geom = obj->geom, index = 0; geom; geom = geom->next, index++) {
            if (skinskipix != index && skinskipix != -1)
                continue;
            mtl = nurndr_forced_mtl ? nurndr_forced_mtl : geom->mtl;
            if (!mtl)
                NuDebugMsgProlog(RNDR_FILE, 3555)("No Material!!!");
            else if (nurndr_forced_mtl_table && mtl->special_id && nurndr_forced_mtl_table[mtl->special_id])
                mtl = nurndr_forced_mtl_table[mtl->special_id];
            do {
                if (mtl != lastMtl) {
                    lastMtl = mtl;
                    rndrstream_3d = &mtl->rs;
                    if (last != rndrstream_3d) {
                        if (last)
                            STREAM_END(last);
                        last = rndrstream_3d;
                        NuRndrStreamLink(rndrstream_3d);
                        NuRndrStreamSetMisc(rndrstream_3d);
                        NuRndrStreamSetViewMtxScissorClip(rndrstream_3d);
                        NuRndrStreamSetLocalMtx(rndrstream_3d);
                        if (weights)
                            rndrstream_3d->ptr.voidptr = vpDmaTag_CallEx(rndrstream_3d->ptr.voidptr, weights, 0, 0);
                        else
                            rndrstream_3d->ptr.voidptr = vpDmaTag_CallEx(rndrstream_3d->ptr.voidptr, null_dwa, 0, 0);
                        rndrstream_3d->ptr.dmatag[-1].mark = DMA_MARK_GEOM;
                    }
                }
                tag = geom->skindma;
                skindebug_skip_data = skindebug_skip_data_cnt;
                skindebug_packet_cnt = 0;
                while (tag->tag.id != DMA_RET) {
                    if (skindebug_skip_data) {
                        skindebug_skip_data--;
                        tag++;
                        continue;
                    }
                    switch (tag->tag.id) {
                    case DMA_CNT:
                        rndrstream_3d->ptr.voidptr = vpDmaTag_Copy(rndrstream_3d->ptr.voidptr, &tag++->tag);
                        break;
                    case DMA_REF:
                        rndrstream_3d->ptr.voidptr = vpDmaTag_RepointCopy(rndrstream_3d->ptr.voidptr, &tag->tag,
                                                      (char *)tag->tag.next + (unsigned)skinjointmtx);
                        tag++;
                        break;
                    case DMA_CALL:
                    default:
                        {
                            NuDmaPair *dst = rndrstream_3d->ptr.voidptr;
                            *dst++ = *tag++;
                            rndrstream_3d->ptr.voidptr = dst;
                        }
                        break;
                    }
                    skindebug_packet_cnt++;
                }
                mtl = mtl->next;
            } while (mtl);
        }
        STREAM_END(rndrstream_3d);
    }
    return clip;
}

/* Reset shadow storage and seed the water and haze displacement grids. */
void NuRndrShadowInit(unsigned char *data)
{
    int x, y;
    data += WAVE_DATA_OFFSET;
    shadstorecnt = 0;
    for (x = 0; x < WAVE_COLS; x++) {
        for (y = 0; y < (NuPower2(PS2_REZ_H) >> 4) + 1; y++) {
            watertab[y][x].du = 0;
            watertab[y][x].dv = 0;
            watertab[y][x].speedU = *data++ * 5 + 256;
            watertab[y][x].speedV = *data++ * 5 + 256;
        }
    }
    for (x = 0; x < WAVE_COLS; x++) {
        for (y = 0; y < (NuPower2(PS2_REZ_H) >> 4) + 1; y++) {
            Hazetab[y][x].du = 0;
            Hazetab[y][x].dv = 0;
            Hazetab[y][x].speedU = *data++ * 8 + 128;
            Hazetab[y][x].speedV = *data++ * 8 + 128;
        }
    }
}

/* Stream four-vertex strips with packed colours. */
int NuRndrStreamQuad3dClip(NUVTX_TC1 *v, int count, NUMTX *mtx,
                                  RNDRSTREAM *rs)
{
    static unsigned char kickval[] = {
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0
    };
    NuGif draw, clip;
    int first, n, i;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n &= VU_QUAD_COUNT_MASK;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i++) {
            *rs->ptr.u32++ = v[first + i].diffuse;
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i++, first++) {
            NUVTX_TC1 *vertex = &v[first];
            *rs->ptr.f32++ = vertex->pnt.x;
            *rs->ptr.f32++ = vertex->pnt.y;
            *rs->ptr.f32++ = vertex->pnt.z;
            *rs->ptr.u32++ = VU_KICK_VERTEX + kickval[i];
            *rs->ptr.u32++ = (int)(vertex->tc[0] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->tc[1] * VU_FIXED);
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = 0;
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_DRAW_QUADS);
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Pack strips with normals and a caller-selected restart interval. */
int NuRndrStreamQuad3dClipKickMod(NUVTX_TC1 *v, int count, int stride,
                                  RNDRSTREAM *rs)
{
    NuGif draw, clip;
    int first, n, i;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n -= n % stride;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i++) {
            *rs->ptr.u32++ = v[first + i].diffuse;
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i++, first++) {
            NUVTX_TC1 *vertex = &v[first];
            *rs->ptr.f32++ = vertex->pnt.x;
            *rs->ptr.f32++ = vertex->pnt.y;
            *rs->ptr.f32++ = vertex->pnt.z;
            *rs->ptr.f32 = vertex->nrm.x;
            *rs->ptr.u16 = i % stride < 2 ? VU_NOKICK : 0;
            rs->ptr.u32++;
            *rs->ptr.u32++ = (int)(vertex->tc[0] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->tc[1] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.y * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.z * VU_FIXED);
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_OT_DRAW);
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Pack strips with separate position and texture data. */
int NuRndrStreamQuad3dClipKickModNoNorm(NUVTX_TC1 *v, int count, int stride,
                                  RNDRSTREAM *rs)
{
    NuGif draw, clip;
    int first, n, i;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n -= n % stride;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        *rs->ptr.u64++ = draw.value[0];
        *rs->ptr.u64++ = draw.value[1];
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u32++ = n * 3;
        *rs->ptr.u32++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i++) {
            *rs->ptr.u32++ = v[first + i].diffuse;
        }
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, n, VU_POSITIONS);
        for (i = 0; i < n; i++) {
            NUVTX_TC1 *vertex = &v[first + i];
            *rs->ptr.f32++ = vertex->pnt.x;
            *rs->ptr.f32++ = vertex->pnt.y;
            *rs->ptr.f32++ = vertex->pnt.z;
            *rs->ptr.u32++ = i % stride < 2 ? VU_NOKICK : 0;
        }
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V2_32, n, VU_UVS);
        for (i = 0; i < n; i++) {
            NUVTX_TC1 *vertex = &v[first];
            *rs->ptr.u32++ = (int)(vertex->tc[0] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->tc[1] * VU_FIXED);
            first++;
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_OT_DRAW);
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Build a reusable clipped strip packet and record editable spans. */
void *NuRndrStream3dClipKickModStaticData(NUVTX_TC1 *v, int count, int stride,
                                  void *buffer, int *bytes, NURNDRPACKINF *info, int *index)
{
    NuGif draw, clip;
    int first, n, i;
    VARIPTR p;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    p.voidptr = vpDmaTag_RetEx(buffer, VIF_CYCLE_1, 0);
    p.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(p, clip);
    *p.u32++ = VIF_FLUSHA;
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n -= n % stride;
        if (info)
            info[*index].cnt = n;
        draw.tag.NLOOP = n;
        *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(p, draw);
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *p.u16++ = n * 3;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_CYCLE_13;
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        if (info)
            info[*index].rgba = p.u32;
        for (i = 0; i < n; i++) {
            *p.u32++ = v[first + i].diffuse;
        }
        *p.u32++ = VIF_CYCLE_13;
        *p.u32++ = VIF_UNPACK(VIF_V4_32, n, VU_POSITIONS);
        if (info)
            info[*index].pntnormx = p.f32;
        for (i = 0; i < n; i++) {
            NUVTX_TC1 *vertex = &v[first + i];
            *p.f32++ = vertex->pnt.x;
            *p.f32++ = vertex->pnt.y;
            *p.f32++ = vertex->pnt.z;
            *p.f32 = vertex->nrm.x;
            *p.u16 = i % stride < 2 ? VU_NOKICK : 0;
            p.u32++;
        }
        *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VU_UVS);
        if (info)
            info[(*index)++].uvnormyz = p.s16;
        for (i = 0; i < n; i++) {
            NUVTX_TC1 *vertex = &v[first];
            *p.s16++ = (int)(vertex->tc[0] * VU_FIXED);
            *p.s16++ = (int)(vertex->tc[1] * VU_FIXED);
            *p.s16++ = (int)(vertex->nrm.y * VU_FIXED);
            *p.s16++ = (int)(vertex->nrm.z * VU_FIXED);
            first++;
        }
        *p.u32++ = VIF_CYCLE_1;
        *p.u32++ = VIF_MSCAL(VU_OT_DRAW);
        count -= n;
    }
    *p.u32++ = VIF_FLUSHA;
    p.voidptr = vpDmaTag_Close(p.voidptr);
    *bytes = p.intaddr - (unsigned)buffer;
    return buffer;
}

/* Prepare the triangle DMA templates and allocate the two ordering tables. */
void NuRndrOTInit(int size, int count)
{
    VARIPTR p;

    if (ot_initialised)
        return;
    p.voidptr = ot_tritag;
    p = vpDmaTag_RefEx(p, p.dmatag + 1, 0, VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG));
    p.dmatag[-1].qwc = 2;
    *p.u64++ = GIF_TRIANGLE_TAG | 3;
    *p.u64++ = GIF_TRIANGLE_REGS;
    *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
    *p.u16++ = 9;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u32++ = VIF_MSCAL(VU_OT_SETUP);

    p.voidptr = ot_cliptritag;
    p = vpDmaTag_RefEx(p, p.dmatag + 1, 0, VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP));
    p.dmatag[-1].qwc = 1;
    *p.u64++ = GIF_CLIP_TAG;
    *p.u64++ = GIF_TRIANGLE_REGS;
    maxotitem = size;
    maxotitembuff = count;
    otitembuffcnt = count;
    otitem = NULL;
    otitembuff = NULL;
    if (size && count) {
        otitem = NuMemAllocFn(sizeof(NUOTITEM) * size, RNDR_FILE, 4146);
        if (!otitem)
            NuErrorProlog(RNDR_FILE, 4148)("unable to allocation %d otitems", size);
        otitem->dma = NULL;
        otitembuff = NuMemAllocFn(sizeof(NUOTITEM) * count, RNDR_FILE, 4151);
        if (!otitembuff)
            NuErrorProlog(RNDR_FILE, 4153)("unable to allocation %d otitems", count);
    }
    ot_initialised = 1;
}

/* Sort transformed triangles by depth and build batches of up to fourteen. */
void NuRndrOTInsertTriBatch(NUMTX *mtx, int clip, NUMTL *mtl, NUVUTRI *tris, int count)
{
    static int first_time = 1;
    NUMTX local, view, *transform, *copy;
    float depths[OT_TRIANGLES], *z, centre;
    NUVUTRI *tri;
    NuOTTri *node, **bucket;
    NUOTITEM *item;
    VARIPTR p;
    int n, addr;

    if (!otitem)
        return;
    if (first_time) {
        first_time = 0;
        ResetTriBuckets();
    }
    if (count > OT_TRIANGLES)
        return;
    ot_free = ot_tribuff + OT_TRIANGLES;
    NuMtxInv(&view, &global_camera.mtx);
    if (mtx) {
        NuMtxMulH(&local, mtx, &view);
        transform = &local;
    } else {
        transform = &view;
        mtx = &numtx_identity;
    }
    if (!otitembuffcnt)
        return;
    z = &depths[OT_TRIANGLES - 1];
    tri = &tris[count - 1];
    centre = XFormVuTriZ(z, tri, transform, count);
    do {
        if (!LinkDepthTri(tri, *z)) {
            memset(ot_tri, 0, sizeof(ot_tri));
            memset(ot_tribuff, 0, sizeof(ot_tribuff));
            return;
        }
        tri--;
        z--;
    } while (tri >= tris);
    node = NULL;
    copy = NuRndrStreamAlloc(4);
    *copy = *mtx;
    p.voidptr = NuRndrStreamAlloc(0);
    item = &otitembuff[--otitembuffcnt];
    bucket = &ot_tri[ot_highest];
    item->mtx = copy;
    item->clipcode = clip;
    item->mtl = mtl;
    item->csz.f32 = centre;
    item->dma = p.dmatag;
    while (count) {
        n = MIN(count, OT_BATCH_SIZE);
        count -= n;
        p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG));
        p.dmatag[-1].qwc = 2;
        *p.u64++ = GIF_PRIM_TAG(GS_TRI_STRIP, 3 * n);
        *p.u64++ = GIF_TRIANGLE_REGS;
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *p.u16++ = n * 9;
        *p.u16++ = 1;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_CYCLE_1;
        addr = 3;
        while (n) {
            if (!node) {
                node = *bucket;
                *bucket-- = NULL;
            }
            if (node) {
                NuDmaPair *src = node->dma;
                NuDmaPair *dst = p.voidptr;
                *dst++ = *src;
                p.voidptr = dst;
                p.u16[-2] = VU_BASE | addr;
                addr += 9;
                node = node->next;
                n--;
            }
        }
        p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, VIF_MSCAL(VU_OT_DRAW));
    }
    ot_highest = 0;
    p.voidptr = vpDmaTag_Ret(p.voidptr);
    NuRndrStreamAlloc((p.intaddr - (unsigned)item->dma) >> 4);
    LinkDepthItem(item);
}

/* Draw occupied depth buckets from back to front and recycle the item pool. */
static void NuRndrOTFlush(void)
{
    NUMTX *matrix = NULL;
    NUMTL *mtl = NULL;
    int clip = -1;
    unsigned char *mpg = NULL;
    RNDRSTREAM *rs;
    NUOTITEM *bucket, *item;
    NuDmaPair *dst;

    if (otitembuffcnt != maxotitembuff) {
        rs = rndrstream_ot_sort;
        NuRndrStreamLink(rs);
        NuRndrStreamSetMisc(rs);
        NuRndrStreamSetViewMtx(rs);
        dst = rs->ptr.voidptr;
        *dst++ = ot_cliptritag[0];
        rs->ptr.voidptr = dst;
        bucket = &otitem[maxotitem - 1];
        do {
            for (item = bucket->succ; item; item = item->succ) {
                if (item->mtl != mtl) {
                    mtl = item->mtl;
                    NuRndrStreamAddMtl(rs, mtl);
                    if (mtl->rs.mpg != mpg) {
                        mpg = mtl->rs.mpg;
                        rs->ptr.voidptr = vpDmaTag_Call(rs->ptr.voidptr, mpg);
                    }
                }
                if (item->mtx != matrix || item->clipcode != clip) {
                    matrix = item->mtx;
                    clip = item->clipcode;
                    NuRndrSetLocalMtx(matrix, clip);
                    NuRndrStreamSetLocalMtx(rs);
                }
                rs->ptr.voidptr = vpDmaTag_Call(rs->ptr.voidptr, item->dma);
            }
            bucket->succ = NULL;
        } while (--bucket >= otitem);
        STREAM_END(rs);
        otitembuffcnt = maxotitembuff;
    }
}

/* Stream a clipped triangle strip. */
int NuRndrStreamTriStrip3dClip(NUVTX_TC1 *v, int count, NUMTX *mtx,
                                  RNDRSTREAM *rs)
{
    NuGif draw, clip;
    int first, n, i;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    if (!mtx)
        mtx = &numtx_identity;
    NuRndrSetLocalMtx(mtx, 2);
    NuRndrStreamLink(rs);
    NuRndrStreamSetMisc(rs);
    NuRndrStreamSetViewMtx(rs);
    NuRndrStreamSetLocalMtx(rs);
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_STRIP;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i++) {
            *rs->ptr.u32++ = v[first + i].diffuse;
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i++, first++) {
            NUVTX_TC1 *vertex = &v[first];
            *rs->ptr.f32++ = vertex->pnt.x;
            *rs->ptr.f32++ = vertex->pnt.y;
            *rs->ptr.f32++ = vertex->pnt.z;
            *rs->ptr.f32 = vertex->nrm.x;
            *rs->ptr.u8 = i < 2;
            rs->ptr.u32++;
            *rs->ptr.u32++ = (int)(vertex->tc[0] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->tc[1] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.y * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.z * VU_FIXED);
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_OT_DRAW);
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    STREAM_END(rs);
    return 1;
}

/* Stream independent clipped triangles. */
int NuRndrStreamTri3dClip(NUVTX_TC1 *v, int count, NUMTX *mtx,
                                  RNDRSTREAM *rs)
{
    static unsigned char kickval[] = {
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0
    };
    NuGif draw, clip;
    int first, n, i;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    if (!mtx)
        mtx = &numtx_identity;
    NuRndrSetLocalMtx(mtx, 2);
    NuRndrStreamLink(rs);
    NuRndrStreamSetMisc(rs);
    NuRndrStreamSetViewMtx(rs);
    NuRndrStreamSetLocalMtx(rs);
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_TRI;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, n, VU_COLOURS);
        for (i = 0; i < n; i++) {
            PUT_RGBA(rs->ptr, v[first + i].diffuse);
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i++, first++) {
            NUVTX_TC1 *vertex = &v[first];
            *rs->ptr.f32++ = vertex->pnt.x;
            *rs->ptr.f32++ = vertex->pnt.y;
            *rs->ptr.f32++ = vertex->pnt.z;
            *rs->ptr.f32 = vertex->nrm.x;
            *rs->ptr.u8 = kickval[i];
            rs->ptr.u32++;
            *rs->ptr.u32++ = (int)(vertex->tc[0] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->tc[1] * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.y * VU_FIXED);
            *rs->ptr.u32++ = (int)(vertex->nrm.z * VU_FIXED);
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_OT_DRAW);
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    STREAM_END(rs);
    return 1;
}

/* Build the rounded outline packet for cylinder shadows. */
void *NuRndrCylCapMakeData(void)
{
    NuGif draw, clip;
    VARIPTR p;
    void *packet;

    p.voidptr = NuRndrBuff[0];
    packet = p.voidptr;
    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    p.voidptr = vpDmaTag_RetEx(p.voidptr, 0, VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP));
    *p.u32 = clip.words[0]; p.u32++;
    *p.u32 = clip.words[1]; p.u32++;
    *p.u32 = clip.words[2]; p.u32++;
    *p.u32 = clip.words[3]; p.u32++;
    draw.tag.NLOOP = 18;
    *p.u32 = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG); p.u32++;
    *p.u32 = draw.words[0]; p.u32++;
    *p.u32 = draw.words[1]; p.u32++;
    *p.u32 = draw.words[2]; p.u32++;
    *p.u32 = draw.words[3]; p.u32++;
    *p.u32 = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2); p.u32++;
    *p.u16 = 54; p.u16++;
    *p.u16 = 0; p.u16++;
    *p.u16 = 0; p.u16++;
    *p.u16 = 0; p.u16++;
    *p.u32 = VIF_UNPACK(VIF_V4_32, 10, VU_BASE | VU_SHAPE); p.u32++;
    *p.u32 = 9; p.u32++;
    *p.u32 = 0; p.u32++;
    *p.u32 = 0; p.u32++;
    *p.u32 = 0; p.u32++;
    *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++;
    *p.f32 = -1.0f; p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++;
    *p.f32 = -1.0f; p.f32++; *p.f32 = -SIN16(FAN_STEP); p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = COS16(FAN_STEP); p.f32++;
    *p.f32 = -1.0f; p.f32++; *p.f32 = -COS16(FAN_STEP); p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = COS16(3 * FAN_STEP); p.f32++;
    *p.f32 = -1.0f; p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = -1.0f; p.f32++; *p.f32 = 0.0f; p.f32++;
    *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = -1.0f; p.f32++; *p.f32 = 0.0f; p.f32++;
    *p.f32 = 1.0f; p.f32++; *p.f32 = SIN16(FAN_STEP); p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = -COS16(FAN_STEP); p.f32++;
    *p.f32 = 1.0f; p.f32++; *p.f32 = COS16(FAN_STEP); p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = -COS16(3 * FAN_STEP); p.f32++;
    *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++; *p.f32 = 1.0f; p.f32++; *p.f32 = 0.0f; p.f32++;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Build the four-sided outline packet for cylinder shadows. */
void *NuRndrCylMakeData(void)
{
    NuGif draw, clip;
    VARIPTR p;
    void *packet;

    p.voidptr = NuRndrBuff[1];
    packet = p.voidptr;
    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    p.voidptr = vpDmaTag_RetEx(p.voidptr, 0, VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP));
    GIF_COPY(p, clip);
    draw.tag.NLOOP = 10;
    *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
    GIF_COPY(p, draw);
    *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
    *p.u16++ = 30;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u32++ = VIF_UNPACK(VIF_V4_32, 6, VU_BASE | VU_SHAPE);
    *p.u32++ = 5;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = 0;
    PUT_VEC4F(p, 1.0f, 0.0f, 1.0f, 0.0f);
    PUT_VEC4F(p, -1.0f, 0.0f, 1.0f, 0.0f);
    PUT_VEC4F(p, -1.0f, 0.0f, -1.0f, 0.0f);
    PUT_VEC4F(p, 1.0f, 0.0f, -1.0f, 0.0f);
    PUT_VEC4F(p, 1.0f, 0.0f, 1.0f, 0.0f);
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Stream the transform and axes for each cylinder shadow. */
void NuRndrShadowCylinderCap(NUMTX *mtx, NUCYLINDER *shape, int count, NUVEC *light)
{
    int i;
    NuFloatBits flags;

    for (i = 0; i < count; i++, shape++) {
        flags.f = shape->centre.x;
        if (flags.bits & 1) {
            rndrstream_fx->ptr.voidptr = vpDmaTag_Call(rndrstream_fx->ptr.voidptr, NRCylCapData);
            testshadcnt[4]++;
        } else {
            rndrstream_fx->ptr.voidptr = vpDmaTag_Call(rndrstream_fx->ptr.voidptr, NRCylData);
            testshadcnt[3]++;
        }
        rndrstream_fx->ptr.voidptr = vpDmaTag_Cnt(rndrstream_fx->ptr.voidptr);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_SHADOW_START);
        PUT_VEC4F(rndrstream_fx->ptr, global_camera.mtx._30, global_camera.mtx._31, global_camera.mtx._32, 0);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 4, VU_BASE | (VU_SHADOW_START + 1));
        PUT_MATRIX(rndrstream_fx->ptr, mtx);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V3_32, 5, VU_BASE | (VU_SHADOW_START + 5));
        PUT_VEC3(rndrstream_fx->ptr, *light);
        PUT_VEC3(rndrstream_fx->ptr, shape->centre);
        PUT_VEC3(rndrstream_fx->ptr, shape->y_axis);
        PUT_VEC3(rndrstream_fx->ptr, shape->x_axis);
        PUT_VEC3(rndrstream_fx->ptr, shape->z_axis);
        *rndrstream_fx->ptr.u32++ = VIF_MSCAL(VU_SHADOW_CYL);
        rndrstream_fx->ptr.voidptr = vpDmaTag_Close(rndrstream_fx->ptr.voidptr);
    }
}

/* Stream the transform and axes for each ellipsoid shadow. */
void NuRndrShadowEllipse(NUMTX *mtx, NUELLIPSOID *shape, int count, NUVEC *light)
{
    int i;

    for (i = 0; i < count; i++, shape++) {
        rndrstream_fx->ptr.voidptr = vpDmaTag_Call(rndrstream_fx->ptr.voidptr, NRFanData);
        rndrstream_fx->ptr.voidptr = vpDmaTag_Cnt(rndrstream_fx->ptr.voidptr);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_SHADOW_START);
        PUT_VEC4F(rndrstream_fx->ptr, global_camera.mtx._30, global_camera.mtx._31, global_camera.mtx._32, 0);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 4, VU_BASE | (VU_SHADOW_START + 1));
        PUT_MATRIX(rndrstream_fx->ptr, mtx);
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V3_32, 5, VU_BASE | (VU_SHADOW_START + 5));
        PUT_VEC3(rndrstream_fx->ptr, *light);
        PUT_VEC3(rndrstream_fx->ptr, shape->centre);
        PUT_VEC3(rndrstream_fx->ptr, shape->y_axis);
        PUT_VEC3(rndrstream_fx->ptr, shape->x_axis);
        PUT_VEC3(rndrstream_fx->ptr, shape->z_axis);
        *rndrstream_fx->ptr.u32++ = VIF_MSCAL(VU_SHADOW_ELLIPSE);
        rndrstream_fx->ptr.voidptr = vpDmaTag_Close(rndrstream_fx->ptr.voidptr);
    }
}

/* Pack shadow polygons into the two VU buffers. Counts occupy the fourth components. */
void NuRndrShadowPols(NUMTX *mtx, NuShadowNormal *normals, NUVEC4 *verts, NUVEC *light)
{
    NuGif draw, clip;
    NuFloatBits count;
    int polygons, n, used, second, addr;
    unsigned int unpack, vertexData;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rndrstream_fx->ptr.voidptr = vpDmaTag_Cnt(rndrstream_fx->ptr.voidptr);
    SHADOW_POL_SETUP(rndrstream_fx->ptr, draw, clip, mtx, light);
    second = 0;
    used = 0;
    addr = VU_SHADOW_START;
    count.f = verts->w;
    polygons = count.signedBits;
    while (polygons > 0) {
        if (used + normals->count + 1 >= SHADOW_BATCH) {
            SHADOW_POL_DRAW(rndrstream_fx->ptr, addr);
            if (!second) {
                SHADOW_POL_SETUP(rndrstream_fx->ptr, draw, clip, mtx, light);
                second = 1;
            }
            used = 0;
            addr = VU_SHADOW_START;
        }
        *rndrstream_fx->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | addr);
        PUT_VEC3(rndrstream_fx->ptr, normals->normal);
        *rndrstream_fx->ptr.u32++ = normals->count;
        vertexData = VIF_V3_32 | (addr + 1);
        unpack = (normals->count << 16) | VU_BASE;
        *rndrstream_fx->ptr.u32++ = vertexData | unpack;
        n = normals->count;
        while (n > 0) {
            n--;
            PUT_VEC3(rndrstream_fx->ptr, *verts);
            verts++;
        }
        used += 1 + normals->count;
        addr += 1 + normals->count;
        polygons--;
        normals++;
    }
    if (used) {
        SHADOW_POL_DRAW(rndrstream_fx->ptr, addr);
    }
    rndrstream_fx->ptr.voidptr = vpDmaTag_Close(rndrstream_fx->ptr.voidptr);
}

/* Orient a shadow fan along the light direction and pack it at p (signature is a guess). */
void *NuRndrShadowLightFanAddr(NUVEC *light, VARIPTR p)
{
    NuGif draw, clip;
    NUVEC angles;
    void *packet;
    int i;

    GetLightAngles(light, &angles.x, &angles.y);
    if (angles.x < FAN_STEP)
        angles.x = FAN_STEP;
    light->x = 0;
    light->y = 0;
    light->z = 1;
    RotateCylinderPoint(light, angles.x, angles.y);

    packet = p.voidptr;
    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    p.voidptr = vpDmaTag_RetEx(p.voidptr, 0, VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP));
    GIF_COPY(p, clip);
    draw.tag.NLOOP = FAN_VERTICES;
    *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
    GIF_COPY(p, draw);
    *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
    *p.u16++ = FAN_VERTICES * 3;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u16++ = 0;
    *p.u32++ = VIF_UNPACK(VIF_V4_32, FAN_POINTS + 1, VU_BASE | VU_SHAPE);
    *p.u32++ = FAN_POINTS;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = 0;
    for (i = 0; i < FAN_SIDES; i++) {
        lightfan[i].x = COS16(i * FAN_STEP);
        lightfan[i].y = -SIN16(i * FAN_STEP);
        lightfan[i].z = 0;
        RotateCylinderPoint(&lightfan[i], angles.x, angles.y);
        PUT_VEC3(p, lightfan[i]);
        *p.f32++ = 0;
    }
    PUT_VEC3(p, lightfan[0]);
    *p.f32++ = 0;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Group shadow casters by object, adjust nearby lights and emit the shadow geometry (parameter is a guess). */
void NuRndrShadowStack(NUVEC *direction)
{
    NUVEC light;
    int prev = -1, enabled = 0;
    unsigned alpha = 0;
    int groups = 0, i;
    sceDmaTag *fans;
    float dx, dy, dz, dist2, t, fade, farFade;

    NuVpSetSize(4096.0f, PS2_REZ_H << 4);
    NuCameraSet(&global_camera);
    testcntp = 0;
    for (i = 0; i < shadstorecnt; i++) {
        if (shadstore[i].id != prev) {
            prev = shadstore[i].id;
            groups++;
        }
    }
    prev = -1;
    fans = NuRndrStreamAlloc(groups << 5);
    LINK_MTL(rndrstream_fx, NuLightAddMat2);
    for (i = 7; i >= 0; i--)
        testshadcnt[i] = 0;
    BEGIN_DIRECT(rndrstream_fx, VIF_FLUSH);
    GIF_BEGIN(rndrstream_fx);
    *rndrstream_fx->ptr.u64++ = 0;
    *rndrstream_fx->ptr.u64++ = GS_COLCLAMP;
    GIF_END(rndrstream_fx);
    NuRndrSetLocalMtx(&numtx_identity, 2);
    NuRndrStreamSetViewMtxScissorClip(rndrstream_fx);
    NuRndrStreamSetLocalMtx(rndrstream_fx);
    NuRndrStreamFxMPG(1);
    light.x = 0;
    light.y = 0;
    light.z = 0;
    for (i = 0; i < shadstorecnt; i++) {
        if (shadstore[i].id != prev) {
            prev = shadstore[i].id;
            dx = shadstore[i].mtx._30 - global_camera.mtx._30;
            dy = shadstore[i].mtx._31 - global_camera.mtx._31;
            dz = shadstore[i].mtx._32 - global_camera.mtx._32;
            dist2 = dx * dx + dy * dy + dz * dz;
            fade = shadstore[i].fade;
            farFade = shadstore[i].farFade;
            enabled = 0;
            if (!(dist2 >= farFade * farFade)) {
                enabled = 1;
                if (light.x != shadstore[i].light.x * 3 || light.y != shadstore[i].light.y * 3 ||
                    light.z != shadstore[i].light.z * 3 || dist2 < 9) {
                    light.x = shadstore[i].light.x;
                    light.y = shadstore[i].light.y;
                    light.z = shadstore[i].light.z;
                    alpha = shadstore[i].alpha;
                    if (dist2 < 9) {
                        t = light.x * global_camera.mtx._20 + light.y * global_camera.mtx._21 +
                              light.z * global_camera.mtx._22;
                        if (dist2 > 1) {
                            if (t < 0) {
                                if (t > -0.5f)
                                    t = ((NuFsqrt(dist2) - 1) * 0.5f - 1) * -t * 2 + 1;
                                else
                                    t = (NuFsqrt(dist2) - 1) * 0.5f;
                                light.x *= t;
                                light.y = -1.0f + t + light.y * t;
                                light.z *= t;
                            }
                        } else {
                            light.x = 0;
                            light.y = -1;
                            light.z = 0;
                        }
                        t = light.x * global_camera.mtx._20 + light.y * global_camera.mtx._21 +
                              light.z * global_camera.mtx._22;
                        t = (t - 0.25f) * (3 - NuFsqrt(dist2)) * 2 + 1.5f;
                        if (t > 1)
                            t = 1;
                        if (t > 0) {
                            light.x *= t;
                            light.y *= t;
                            light.z *= t;
                            if (t < 0.5f)
                                alpha = (int)(alpha * t * 2);
                        } else {
                            enabled = 0;
                        }
                    }
                    if (enabled) {
                        VARIPTR fanAddr;
                        /* The original reuses the group count as the fan offset here. */
                        fanAddr.dmatag = fans + groups;
                        NRFanData = NuRndrShadowLightFanAddr(&light, fanAddr);
                        light.x *= 4;
                        light.y *= 4;
                        light.z *= 4;
                    }
                }
                if (enabled) {
                    if (dist2 > fade * fade) {
                        int faded = (int)(alpha * (farFade - NuFsqrt(dist2)) / (farFade - fade));
                        alpha = ((127 - faded) << 24) - SHADOW_ALPHA_BIT;
                    } else {
                        int faded = alpha;
                        alpha = ((127 - faded) << 24) - SHADOW_ALPHA_BIT;
                    }
                    BEGIN_DIRECT(rndrstream_fx, VIF_FLUSH);
                    GIF_BEGIN(rndrstream_fx);
                    *rndrstream_fx->ptr.u64++ = cur_rt.FBP | (cur_rt.FBW << 16) |
                        (cur_rt.PSM << 24) | ((unsigned long)alpha << 32);
                    *rndrstream_fx->ptr.u64++ = GS_FRAME_1;
                    GIF_END(rndrstream_fx);
                }
            }
        }
        if (enabled) {
            if (shadstore[i].ncylinders)
                NuRndrShadowCylinderCap(&shadstore[i].mtx, shadstore[i].cylinders, shadstore[i].ncylinders, &light);
            if (shadstore[i].nellipsoids)
                NuRndrShadowEllipse(&shadstore[i].mtx, shadstore[i].ellipsoids, shadstore[i].nellipsoids, &light);
            if (shadstore[i].meshes)
                NuRndrShadowPols(&shadstore[i].mtx, (NuShadowNormal *)shadstore[i].meshes->normals, shadstore[i].meshes->verts, &light);
        }
    }
    NuRndrStreamFxMPG(0);
    STREAM_END(rndrstream_fx);
    NuVpSetSize(PS2_REZ_W << 4, PS2_REZ_H << 4);
    NuCameraSet(&global_camera);
    shadstorecnt = 0;
}

/* Transform a random point on the ellipsoid into world space. */
void NuRndrCalcRandEllipsePos(NUVEC4 *out, NUMTX *mtx, NUELLIPSOID *shape)
{
    NUVEC v;
    float scale;

    v.x = NuWindRand() - WIND_RAND_MID;
    v.y = NuWindRand() - WIND_RAND_MID;
    v.z = NuWindRand() - WIND_RAND_MID;
    scale = 1.0f / NuFsqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    v.x *= scale;
    v.y *= scale;
    v.z *= scale;
    out->x = shape->y_axis.x * v.x + shape->x_axis.x * v.y + shape->z_axis.x * v.z + shape->centre.x;
    out->y = shape->y_axis.y * v.x + shape->x_axis.y * v.y + shape->z_axis.y * v.z + shape->centre.y;
    out->z = shape->y_axis.z * v.x + shape->x_axis.z * v.y + shape->z_axis.z * v.z + shape->centre.z;
    out->w = 1.0f;
    NuVec4MtxTransformVU0(out, out, mtx);
}

/* Cull a hierarchy, queue joint shadows and submit its selected rigid and skinned layers. */
int NuHGobjRndrMtxDwa(NUHGOBJ *obj, NUMTX *place, int n, short *layers,
                      NUMTX *matrices, DEFORMERWEIGHTSARRAY **blend)
{
    /* Local debug switch present in the original data section. */
    static int hgobj_enabled = 1;
    NUMTX world;
    int result = 0, clip, i, j, layer;
    NUSHADOWDATA *shadow;
    DEFORMERWEIGHTSARRAY *weights;

    if (!hgobj_enabled)
        return 1;
    clip = NuCameraClipTestExtents(&obj->min, &obj->max, place);
    if (!clip)
        return 0;
    shadidcounter++;
    if (obj->shadow_data && !obj->shadowoff) {
        for (shadow = obj->shadow_data; shadow->joint != NO_JOINT; shadow++) {
            if (shadstorecnt < MAX_CASTERS && shadplayer) {
                NuMtxMulVU0(&world, &matrices[shadow->joint], place);
                shadstore[shadstorecnt].fade = curlightfade;
                shadstore[shadstorecnt].farFade = curlightfadefar;
                shadstore[shadstorecnt].light = curlight;
                shadstore[shadstorecnt].alpha = curlightcol >> 24;
                shadstore[shadstorecnt].mtx = world;
                shadstore[shadstorecnt].ellipsoids = shadow->ellipsoids;
                shadstore[shadstorecnt].cylinders = shadow->cylinders;
                if (shadow->nshadow_meshes)
                    shadstore[shadstorecnt].meshes = shadow->shadow_meshes;
                else
                    shadstore[shadstorecnt].meshes = NULL;
                shadstore[shadstorecnt].nellipsoids = shadow->nellipsoids;
                shadstore[shadstorecnt].ncylinders = shadow->ncylinders;
                shadstore[shadstorecnt].nmeshes = shadow->nshadow_meshes;
                shadstore[shadstorecnt].id = shadidcounter;
                shadstorecnt++;
            }
        }
    }
    for (i = 0; i < n; i++) {
        if (layers) {
            layer = layers[i];
            if (layer < 0 || layer >= obj->num_layers)
                continue;
        } else {
            n = 1;
            layer = 0;
        }
        weights = blend ? blend[layer] : NULL;
        if (obj->layers[layer].gobjs) {
            for (j = 0; j < obj->num_joints; j++) {
                if (obj->layers[layer].gobjs[j]) {
                    NuMtxMulVU0(&world, &matrices[j], place);
                    result |= NuRndrGobj(obj->layers[layer].gobjs[j], &world);
                }
            }
        }
        if (obj->layers[layer].blend_gobjs) {
            for (j = 0; j < obj->num_joints; j++) {
                if (obj->layers[layer].blend_gobjs[j]) {
                    NuMtxMulVU0(&world, &matrices[j], place);
                    result |= NuRndrGobj(obj->layers[layer].blend_gobjs[j], &world);
                }
            }
        }
        if (obj->layers[layer].skin_gobj || obj->layers[layer].blend_skin_gobj) {
            skinjointmtx = NuRndrStreamAlloc(obj->num_joints * 4);
            NuMtxMulArrayVU0(skinjointmtx, obj->INV_WT, matrices, obj->num_joints);
            if (obj->layers[layer].skin_gobj)
                result |= NuRndrGobjSkin(obj->layers[layer].skin_gobj, place,
                                         obj->num_joints, matrices, weights, clip);
            if (obj->layers[layer].blend_skin_gobj)
                result |= NuRndrGobjSkin(obj->layers[layer].blend_skin_gobj, place,
                                         obj->num_joints, matrices, weights, clip);
        }
    }
    return result;
}

/* Build joint matrices from the bind pose and optional joint adjustments. */
void NuHGobjEval(NUHGOBJ *obj, int n, NUJOINTANIM *joints, NUMTX *matrices)
{
    unsigned char i;
    /* The original retains the scale array and sentinel from NuHGobjEvalAnim. */
    NUVEC scale[MAX_JOINTS];
    NUJOINTANIM *overrides[MAX_JOINTS];
    NUANGVEC angles;
    NUMTX local, rotation, *transform;

    memset(overrides, 0, sizeof(overrides));
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    if (n) {
        for (i = 0; i < n; i++) {
            if (joints[i].joint_id < obj->num_joint_ixs) {
                unsigned char ix = obj->joint_ixs[joints[i].joint_id];
                if (ix != NO_JOINT)
                    overrides[ix] = &joints[i];
            }
        }
    }
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &matrices[i];
        NUJOINTANIM *joint = n ? overrides[i] : NULL;
        transform = &local;
        if (joint) {
            local = obj->T[i];
            angles.x = joint->rx * NU_ANGLES_PER_RAD;
            angles.y = joint->ry * NU_ANGLES_PER_RAD;
            angles.z = joint->rz * NU_ANGLES_PER_RAD;
            NuMtxSetRotateXYZVU0(&rotation, &angles);
            NuMtxTranslate(&rotation, (NUVEC *)&joint->tx);
            NuMtxMulVU0(transform, &rotation, transform);
        } else {
            transform = &obj->T[i];
        }
        if (obj->joints[i].parent_ix == NO_JOINT) {
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &matrices[obj->joints[i].parent_ix]);
        }
    }
}

/* Build joint matrices from per-joint curve sets. */
void NuHGobjEvalAnim(NUHGOBJ *obj, NUANIMDATA *anim, float frame, int n, NUJOINTANIM *joints, NUMTX *matrices)
{
    unsigned char i;
    NUMTX local, *transform;
    NUVEC scale[MAX_JOINTS];
    NUANIMTIME time;
    NUANIMDATACHUNK *chunk;
    NUJOINTANIM *overrides[MAX_JOINTS];

    memset(overrides, 0, sizeof(overrides));
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    NuAnimDataCalcTime(anim, frame, &time);
    chunk = anim->chunks[time.chunk];
    if (n) {
        for (i = 0; i < n; i++) {
            if (joints[i].joint_id < obj->num_joint_ixs) {
                unsigned char ix = obj->joint_ixs[joints[i].joint_id];
                if (ix != NO_JOINT)
                    overrides[ix] = &joints[i];
            }
        }
    }
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &matrices[i];
        NUJOINTANIM *joint = n ? overrides[i] : NULL;
        NUANIMCURVESET *set = chunk->animcurvesets[i];
        if (set) {
            if ((set->flags & CURVE_COMPLEX) || (obj->joints[i].flags & JOINT_COMPLEX))
                NuAnimCurveSetApplyToJoint2(set, &time, &obj->joints[i], &scale[i],
                                            &scale[obj->joints[i].parent_ix], &local, joint);
            else
                NuAnimCurveSetApplyToJointBasic(set, &time, &obj->joints[i], &scale[i],
                                               &scale[obj->joints[i].parent_ix], &local, joint);
            transform = &local;
        } else {
            transform = &obj->T[i];
        }
        if (obj->joints[i].parent_ix == NO_JOINT) {
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &matrices[obj->joints[i].parent_ix]);
        }
    }
}

/* Build joint matrices from packed animation curves. */
void NuHGobjEvalAnim2(NUHGOBJ *obj, NUANIMDATA2 *anim, float frame, int n, NUJOINTANIM *joints, NUMTX *matrices)
{
    unsigned char i;
    NUMTX local, *transform;
    NUVEC scale[MAX_JOINTS];
    NUANIMTIME time;
    NUJOINTANIM *overrides[MAX_JOINTS];

    memset(overrides, 0, sizeof(overrides));
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    NuAnimData2CalcTime(anim, frame, &time);
    if (n) {
        for (i = 0; i < n; i++) {
            if (joints[i].joint_id < obj->num_joint_ixs) {
                unsigned char ix = obj->joint_ixs[joints[i].joint_id];
                if (ix != NO_JOINT)
                    overrides[ix] = &joints[i];
            }
        }
    }
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &matrices[i];
        NUJOINTANIM *joint = n ? overrides[i] : NULL;
        int flags = anim->curvesetflags[i];
        NuAnimCurve2SetApplyToJoint(&anim->curves[anim->ncurves * i], &anim->curveflags[anim->ncurves * i],
                                    flags, &time, &obj->joints[i], &scale[i],
                                    &scale[obj->joints[i].parent_ix], &local, joint);
        transform = &local;
        if (obj->joints[i].parent_ix == NO_JOINT) {
            if (flags & CURVE_UNIT_SCALE) {
                NUVEC *s = &scale[i];
                s->x = s->y = s->z = 1.0f;
            }
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &matrices[obj->joints[i].parent_ix]);
        }
    }
}

/* Render one layer with per-joint curve sets. */
int NuHGobjRndrAnim(NUHGOBJ *obj, NUMTX *place, int layer, NUANIMDATA *anim, float frame,
                    NUANIMDATA *deform, float deformFrame)
{
    static NUMTX mtx_array[MAX_JOINTS];
    int i, result;
    NUMTX *out;
    NUMTX local, world, *transform;
    DEFORMERWEIGHTSARRAY *weights = NULL;
    NUVEC scale[MAX_JOINTS];
    NUANIMTIME time, time2;
    NUANIMDATACHUNK *chunk;
    int clip;

    clip = NuCameraClipTestExtents(&obj->min, &obj->max, place);
    if (!clip)
        return 0;
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    if (anim) {
        NuAnimDataCalcTime(anim, frame, &time);
        chunk = anim->chunks[time.chunk];
        for (i = 0; i < obj->num_joints; i++) {
            NUANIMCURVESET *set = chunk->animcurvesets[i];
            out = &mtx_array[i];
            if (set) {
                if ((set->flags & CURVE_COMPLEX) || (obj->joints[i].flags & JOINT_COMPLEX))
                    NuAnimCurveSetApplyToJoint2(set, &time, &obj->joints[i], &scale[i],
                                                &scale[obj->joints[i].parent_ix], &local, NULL);
                else
                    NuAnimCurveSetApplyToJointBasic(set, &time, &obj->joints[i], &scale[i],
                                                   &scale[obj->joints[i].parent_ix], &local, NULL);
                transform = &local;
            } else {
                transform = &obj->T[i];
            }
            if (obj->joints[i].parent_ix == NO_JOINT) {
                *out = *transform;
            } else {
                NuMtxMulVU0(out, transform, &mtx_array[obj->joints[i].parent_ix]);
            }
        }
    } else {
        for (i = 0; i < obj->num_joints; i++) {
            transform = &obj->T[i];
            out = &mtx_array[i];
            if (obj->joints[i].parent_ix == NO_JOINT)
                NuMtxMul(out, transform, place);
            else
                NuMtxMul(out, transform, &mtx_array[obj->joints[i].parent_ix]);
        }
    }
    if (deform) {
        int count;
        NUANIMCURVESET *set;
        NuAnimDataCalcTime(deform, deformFrame, &time2);
        count = deform->chunks[time2.chunk]->animcurvesets[layer]->ncurves;
        weights = NuRndrCreateBlendShapeDeformerWeightsArray(count);
        if (weights) {
            count = deform->chunks[time2.chunk]->animcurvesets[layer]->ncurves;
            for (i = 0; i < count; i++) {
                set = deform->chunks[time2.chunk]->animcurvesets[layer];
                if (set->set[i])
                    weights->blend_factors[i] = NuAnimCurveCalcVal2(set->set[i], &time2);
                else
                    weights->blend_factors[i] = set->constants[i];
            }
        }
    }
    result = 0;
    if (obj->layers[layer].gobjs) {
        for (i = 0; i < obj->num_joints; i++) {
            if (obj->layers[layer].gobjs[i]) {
                NuMtxMulVU0(&world, &mtx_array[i], place);
                result |= NuRndrGobj(obj->layers[layer].gobjs[i], &world);
            }
        }
    }
    if (obj->layers[layer].blend_gobjs) {
        for (i = 0; i < obj->num_joints; i++) {
            if (obj->layers[layer].blend_gobjs[i]) {
                NuMtxMulVU0(&world, &mtx_array[i], place);
                result |= NuRndrGobj(obj->layers[layer].blend_gobjs[i], &world);
            }
        }
    }
    if (obj->layers[layer].skin_gobj || obj->layers[layer].blend_skin_gobj) {
        skinjointmtx = NuRndrStreamAlloc(obj->num_joints * 4);
        NuMtxMulArrayVU0(skinjointmtx, obj->INV_WT, mtx_array, obj->num_joints);
        if (obj->layers[layer].skin_gobj)
            result |= NuRndrGobjSkin(obj->layers[layer].skin_gobj, place,
                                     obj->num_joints, mtx_array, NULL, clip);
        if (obj->layers[layer].blend_skin_gobj)
            result |= NuRndrGobjSkin(obj->layers[layer].blend_skin_gobj, place,
                                     obj->num_joints, mtx_array, weights, clip);
    }
    return result;
}

/* Evaluate chunked deformation tracks into per-layer packets. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa(int n, short *layers, NUANIMDATA *anim, float frame)
{
    NUANIMTIME time;
    DEFORMERWEIGHTSARRAY **list = NULL, *packet;
    int i, j, layer, count, size;
    NUANIMCURVESET *set;

    if (anim && n) {
        NuAnimDataCalcTime(anim, frame, &time);
        if (!layers)
            n = 1;
        size = (n + 3U) >> 2;
        list = NuRndrStreamAlloc(size);
        /* The original clears only this many bytes. */
        memset(list, 0, size);
        if (list) {
            for (i = 0; i < n; i++) {
                if (layers) {
                    layer = layers[i];
                    if (layer < 0)
                        continue;
                    if (layer >= anim->chunks[time.chunk]->numnodes) {
                        list[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                        continue;
                    }
                } else {
                    layer = 0;
                }
                set = anim->chunks[time.chunk]->animcurvesets[layer];
                if (set) {
                    count = set->ncurves;
                    list[i] = packet = NuRndrCreateBlendShapeDeformerWeightsArray(count);
                    if (packet) {
                        for (j = 0; j < count; j++) {
                            set = anim->chunks[time.chunk]->animcurvesets[layer];
                            if (set->set[j])
                                packet->blend_factors[j] = NuAnimCurveCalcVal2(set->set[j], &time);
                            else
                                packet->blend_factors[j] = set->constants[j];
                        }
                    }
                } else {
                    list[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                }
            }
        }
    }
    return list;
}

/* Evaluate packed deformation tracks into per-layer packets. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwa2(int n, short *layers, NUANIMDATA2 *anim, float frame)
{
    NUANIMTIME time;
    DEFORMERWEIGHTSARRAY **list = NULL, *packet;
    int i, j, layer, count, size;
    NUANIMCURVE2 *curves;
    char *flags;

    if (anim && n) {
        NuAnimData2CalcTime(anim, frame, &time);
        if (!layers)
            n = 1;
        size = (n + 3U) >> 2;
        list = NuRndrStreamAlloc(size);
        /* The original clears only this many bytes. */
        memset(list, 0, size);
        if (list) {
            for (i = 0; i < n; i++) {
                if (layers) {
                    layer = layers[i];
                    if (layer < 0)
                        continue;
                    if (layer >= anim->nnodes) {
                        list[i] = NuRndrCreateBlendShapeDeformerWeightsArray(0);
                        continue;
                    }
                } else {
                    layer = 0;
                }
                count = anim->ncurves;
                list[i] = packet = NuRndrCreateBlendShapeDeformerWeightsArray(count);
                curves = anim->curves + anim->ncurves * layer;
                flags = anim->curveflags + anim->ncurves * layer;
                if (packet) {
                    for (j = 0; j < count; j++) {
                        packet->blend_factors[j] = NuAnimCurve2CalcVal(&curves[j], &time, flags[j]);
                    }
                }
            }
        }
    }
    return list;
}

/* Blend chunked deformation tracks into per-layer packets. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend(int n, short *layers, NUANIMDATA *anim, float frame,
                                        NUANIMDATA *second, float frame2, float blend)
{
    NUANIMTIME time, time2;
    DEFORMERWEIGHTSARRAY **list = NULL, *packet;
    int i, j, layer, count, size;
    int n1, n2;
    NUANIMCURVESET *set, *set2;

    if ((anim || second) && n) {
        if (anim)
            NuAnimDataCalcTime(anim, frame, &time);
        if (second)
            NuAnimDataCalcTime(second, frame2, &time2);
        if (!layers)
            n = 1;
        size = (n + 3U) >> 2;
        list = NuRndrStreamAlloc(size);
        /* The original clears only this many bytes. */
        memset(list, 0, size);
        if (list) {
            for (i = 0; i < n; i++) {
                if (layers) {
                    layer = layers[i];
                    if (layer < 0)
                        continue;
                } else {
                    layer = 0;
                }
                if (anim && layer < anim->chunks[time.chunk]->numnodes &&
                    anim->chunks[time.chunk]->animcurvesets[layer])
                    n1 = anim->chunks[time.chunk]->animcurvesets[layer]->ncurves;
                else
                    n1 = 0;
                if (second && layer < second->chunks[time2.chunk]->numnodes &&
                    second->chunks[time2.chunk]->animcurvesets[layer])
                    n2 = second->chunks[time2.chunk]->animcurvesets[layer]->ncurves;
                else
                    n2 = 0;
                count = n1 > n2 ? n1 : n2;
                list[i] = packet = NuRndrCreateBlendShapeDeformerWeightsArray(count);
                if (packet) {
                    for (j = 0; j < count; j++) {
                        float a, b;
                        if (j < n1) {
                            set = anim->chunks[time.chunk]->animcurvesets[layer];
                            a = set->set[j] ? NuAnimCurveCalcVal2(set->set[j], &time) : set->constants[j];
                        } else {
                            a = 0.0f;
                        }
                        if (j < n2) {
                            set2 = second->chunks[time2.chunk]->animcurvesets[layer];
                            b = set2->set[j] ? NuAnimCurveCalcVal2(set2->set[j], &time2) : set2->constants[j];
                        } else {
                            b = 0.0f;
                        }
                        packet->blend_factors[j] = b * blend + a * (1.0f - blend);
                    }
                }
            }
        }
    }
    return list;
}

/* Blend packed deformation tracks into per-layer packets. */
DEFORMERWEIGHTSARRAY **NuHGobjEvalDwaBlend2(int n, short *layers, NUANIMDATA2 *anim, float frame,
                                        NUANIMDATA2 *second, float frame2, float blend)
{
    NUANIMTIME time, time2;
    DEFORMERWEIGHTSARRAY **list = NULL, *packet;
    int i, j, layer, count, size;
    int n1, n2;
    NUANIMCURVE2 *curves = NULL, *curves2 = NULL;
    char *flags = NULL, *flags2 = NULL;

    if ((anim || second) && n) {
        if (anim)
            NuAnimData2CalcTime(anim, frame, &time);
        if (second)
            NuAnimData2CalcTime(second, frame2, &time2);
        if (!layers)
            n = 1;
        size = (n + 3U) >> 2;
        list = NuRndrStreamAlloc(size);
        /* The original clears only this many bytes. */
        memset(list, 0, size);
        if (list) {
            for (i = 0; i < n; i++) {
                if (layers) {
                    layer = layers[i];
                    if (layer < 0)
                        continue;
                } else {
                    layer = 0;
                }
                if (anim && layer < anim->nnodes) {
                    n1 = anim->ncurves;
                    curves = anim->curves + n1 * layer;
                    flags = anim->curveflags + n1 * layer;
                }
                else
                    n1 = 0;
                if (second && layer < second->nnodes) {
                    n2 = second->ncurves;
                    curves2 = second->curves + n2 * layer;
                    flags2 = second->curveflags + n2 * layer;
                }
                else
                    n2 = 0;
                count = n1 > n2 ? n1 : n2;
                list[i] = packet = NuRndrCreateBlendShapeDeformerWeightsArray(count);
                if (packet) {
                    for (j = 0; j < count; j++) {
                        float a = j < n1 ? NuAnimCurve2CalcVal(&curves[j], &time, flags[j]) : 0.0f;
                        float b = j < n2 ? NuAnimCurve2CalcVal(&curves2[j], &time2, flags2[j]) : 0.0f;
                        packet->blend_factors[j] = b * blend + a * (1.0f - blend);
                    }
                }
            }
        }
    }
    return list;
}

/* Build joint matrices from two blended animations. */
void NuHGobjEvalAnimBlend(NUHGOBJ *obj, NUANIMDATA *anim, float frame,
                          NUANIMDATA *second, float frame2, float blend,
                          int n, NUJOINTANIM *joints, NUMTX *matrices)
{
    unsigned char i;
    NUMTX local, *transform;
    NUVEC scale[MAX_JOINTS];
    NUANIMTIME time, time2;
    NUANIMDATACHUNK *chunk, *chunk2;
    NUJOINTANIM *overrides[MAX_JOINTS];

    memset(overrides, 0, sizeof(overrides));
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    NuAnimDataCalcTime(anim, frame, &time);
    chunk = anim->chunks[time.chunk];
    NuAnimDataCalcTime(second, frame2, &time2);
    chunk2 = second->chunks[time2.chunk];
    if (n) {
        for (i = 0; i < n; i++) {
            if (joints[i].joint_id < obj->num_joint_ixs) {
                unsigned char ix = obj->joint_ixs[joints[i].joint_id];
                if (ix != NO_JOINT)
                    overrides[ix] = &joints[i];
            }
        }
    }
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &matrices[i];
        NUJOINTANIM *joint = n ? overrides[i] : NULL;
        if (chunk->animcurvesets[i] && chunk2->animcurvesets[i]) {
            NuAnimCurveSetApplyBlendToJoint2(chunk->animcurvesets[i], &time, chunk2->animcurvesets[i], &time2,
                                            blend, &obj->joints[i], &scale[i], &scale[obj->joints[i].parent_ix],
                                            &local, joint);
            transform = &local;
        } else {
            transform = &obj->T[i];
        }
        if (obj->joints[i].parent_ix == NO_JOINT) {
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &matrices[obj->joints[i].parent_ix]);
        }
    }
}

/* Build joint matrices from two blended packed animations. */
void NuHGobjEvalAnimBlend2(NUHGOBJ *obj, NUANIMDATA2 *anim, float frame,
                           NUANIMDATA2 *second, float frame2, float blend,
                           int n, NUJOINTANIM *joints, NUMTX *matrices)
{
    unsigned char i;
    NUMTX local, *transform;
    NUVEC scale[MAX_JOINTS];
    /* The original declares and initializes a second unused scale array. */
    NUVEC scale2[MAX_JOINTS];
    NUANIMTIME time, time2;
    NUJOINTANIM *overrides[MAX_JOINTS];

    memset(overrides, 0, sizeof(overrides));
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    scale2[NO_JOINT].z = scale2[NO_JOINT].y = scale2[NO_JOINT].x = 1.0f;
    NuAnimData2CalcTime(anim, frame, &time);
    NuAnimData2CalcTime(second, frame2, &time2);
    if (n) {
        for (i = 0; i < n; i++) {
            if (joints[i].joint_id < obj->num_joint_ixs) {
                unsigned char ix = obj->joint_ixs[joints[i].joint_id];
                if (ix != NO_JOINT)
                    overrides[ix] = &joints[i];
            }
        }
    }
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &matrices[i];
        NUJOINTANIM *joint = n ? overrides[i] : NULL;
        int flags = anim->curvesetflags[i];
        NuAnimCurve2SetApplyBlendToJoint2(&anim->curves[anim->ncurves * i], &anim->curveflags[anim->ncurves * i],
                                          flags, &time,
                                          &second->curves[second->ncurves * i], &second->curveflags[second->ncurves * i],
                                          second->curvesetflags[i], &time2, blend, &obj->joints[i],
                                          &scale[i], &scale[obj->joints[i].parent_ix], &local, joint);
        transform = &local;
        if (obj->joints[i].parent_ix == NO_JOINT) {
            if (flags & CURVE_UNIT_SCALE) {
                NUVEC *s = &scale[i];
                s->x = s->y = s->z = 1.0f;
            }
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &matrices[obj->joints[i].parent_ix]);
        }
    }
}

/* Render one layer with two blended animations. */
int NuHGobjRndrAnimBlend(NUHGOBJ *obj, NUMTX *place, int layer, NUANIMDATA *anim, float frame,
                         NUANIMDATA *second, float frame2, float blend)
{
    static NUMTX mtx_array[MAX_JOINTS];
    int i, result;
    NUMTX local, world, *transform;
    NUVEC scale[MAX_JOINTS];
    NUANIMTIME time, time2;
    NUANIMDATACHUNK *chunk, *chunk2;
    int clip;

    clip = NuCameraClipTestExtents(&obj->min, &obj->max, place);
    if (!clip)
        return 0;
    scale[NO_JOINT].z = scale[NO_JOINT].y = scale[NO_JOINT].x = 1.0f;
    NuAnimDataCalcTime(anim, frame, &time);
    chunk = anim->chunks[time.chunk];
    NuAnimDataCalcTime(second, frame2, &time2);
    chunk2 = second->chunks[time2.chunk];
    for (i = 0; i < obj->num_joints; i++) {
        NUMTX *out = &mtx_array[i];
        if (chunk->animcurvesets[i] && chunk2->animcurvesets[i]) {
            NuAnimCurveSetApplyBlendToJoint2(chunk->animcurvesets[i], &time, chunk2->animcurvesets[i], &time2,
                                            blend, &obj->joints[i], &scale[i], &scale[obj->joints[i].parent_ix],
                                            &local, NULL);
            transform = &local;
        } else {
            transform = &obj->T[i];
        }
        if (obj->joints[i].parent_ix == NO_JOINT) {
            *out = *transform;
        } else {
            NuMtxMulVU0(out, transform, &mtx_array[obj->joints[i].parent_ix]);
        }
    }
    result = 0;
    if (obj->layers[layer].gobjs) {
        for (i = 0; i < obj->num_joints; i++) {
            if (obj->layers[layer].gobjs[i]) {
                NuMtxMulVU0(&world, &mtx_array[i], place);
                result |= NuRndrGobj(obj->layers[layer].gobjs[i], &world);
            }
        }
    }
    if (obj->layers[layer].blend_gobjs) {
        for (i = 0; i < obj->num_joints; i++) {
            if (obj->layers[layer].blend_gobjs[i]) {
                NuMtxMulVU0(&world, &mtx_array[i], place);
                result |= NuRndrGobj(obj->layers[layer].blend_gobjs[i], &world);
            }
        }
    }
    if (obj->layers[layer].skin_gobj || obj->layers[layer].blend_skin_gobj) {
        skinjointmtx = NuRndrStreamAlloc(obj->num_joints * 4);
        NuMtxMulArrayVU0(skinjointmtx, obj->INV_WT, mtx_array, obj->num_joints);
        if (obj->layers[layer].skin_gobj)
            result |= NuRndrGobjSkin(obj->layers[layer].skin_gobj, place,
                                     obj->num_joints, mtx_array, NULL, clip);
        if (obj->layers[layer].blend_skin_gobj)
            result |= NuRndrGobjSkin(obj->layers[layer].blend_skin_gobj, place,
                                     obj->num_joints, mtx_array, NULL, clip);
    }
    return result;
}

/* Send transformed vertices as a line. */
int NuRndrLine2d(NUVTX_TLTC1 *v, NUMTL *mtl)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSH;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * 2);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_LINE, 2);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < 2; i++, v++) {
        PUT_STQ(rndrstream_2d->ptr, v->tc[0], v->tc[1], v->rhw);
        PUT_RGBA(rndrstream_2d->ptr, v->diffuse);
        PUT_XYZ(rndrstream_2d->ptr, (int)NuVpPixelWidth(v->pnt.x), (int)NuVpPixelHeight(v->pnt.y), (int)v->pnt.z);
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Send transformed vertices as a line strip. */
int NuRndrLineStrip2d(NUVTX_TLTC1 *v, NUMTL *mtl, int count)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSHE;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * count);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_LINE, count);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < count; i++, v++) {
        PUT_STQ(rndrstream_2d->ptr, v->tc[0], v->tc[1], v->rhw);
        PUT_RGBA(rndrstream_2d->ptr, v->diffuse);
        PUT_XYZ(rndrstream_2d->ptr, (int)NuVpPixelWidth(v->pnt.x), (int)NuVpPixelHeight(v->pnt.y), (int)v->pnt.z);
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Clip one line endpoint against the six homogeneous frustum planes. */
void ClipLinePoint(NUVEC4 *point, NUVEC4 *other, NUVEC4 *a, NUVEC4 *b)
{
    float w = NuFabs(a->w);
    float t;

    if (a->x > w) {
        t = (a->x - a->w) / (b->w - a->w - b->x + a->x);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
    if (a->x < -w) {
        t = (-a->x - a->w) / (b->x - a->x + b->w - a->w);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
    if (a->y > w) {
        t = (a->y - a->w) / (b->w - a->w - b->y + a->y);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
    if (a->y < -w) {
        t = (-a->y - a->w) / (b->y - a->y + b->w - a->w);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
    if (a->z > w) {
        t = (a->w - a->z) / (b->z - a->z - b->w + a->w);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
    if (a->z < -w) {
        t = (-a->z - a->w) / (b->z - a->z + b->w - a->w);
        NuVec4Lerp(point, other, point, t);
        NuVec4Lerp(a, b, a, t);
        w = NuFabs(a->w);
    }
}

/* Reject, clip and project a line before sending it to the GS. */
int NuRndrLine3d(NUVTX_TC1 *v, NUMTL *mtl, NUMTX *mtx)
{
    NUMTX localScreen, localVP, *screen, *vp;
    NUVEC4 p[2], clip[2];
    int code[2], colour[2];
    float q;

    colour[0] = v[0].diffuse;
    colour[1] = v[1].diffuse;
    screen = NuCameraGetVPCSMtx();
    vp = NuCameraGetVPCMtx();
    if (mtx) {
        NuMtxMulH(&localScreen, mtx, screen);
        screen = &localScreen;
        NuMtxMulH(&localVP, mtx, vp);
        vp = &localVP;
    }
    code[0] = NuCameraClipTestPoints(&v[0].pnt, 1, mtx);
    code[1] = NuCameraClipTestPoints(&v[1].pnt, 1, mtx);
    if (code[0] & code[1])
        return 0;
    p[0].x = v[0].pnt.x;
    p[0].y = v[0].pnt.y;
    p[0].z = v[0].pnt.z;
    p[1].x = v[1].pnt.x;
    p[1].y = v[1].pnt.y;
    p[1].z = v[1].pnt.z;
    p[1].w = p[0].w = 1.0f;
    if (code[0] | code[1]) {
        NuVec4MtxTransformH(&clip[0], &p[0], vp);
        NuVec4MtxTransformH(&clip[1], &p[1], vp);
        NuVec4MtxTransformH(&p[0], &p[0], screen);
        NuVec4MtxTransformH(&p[1], &p[1], screen);
        if (code[0])
            ClipLinePoint(&p[0], &p[1], &clip[0], &clip[1]);
        if (code[1])
            ClipLinePoint(&p[1], &p[0], &clip[1], &clip[0]);
    } else {
        NuVec4MtxTransformH(&p[0], &p[0], screen);
        NuVec4MtxTransformH(&p[1], &p[1], screen);
    }
    if (!mtl)
        mtl = numtl_defaultmtl3d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_CntEx(rndrstream_2d->ptr.voidptr, VIF_FLUSHE, VIF_DIRECT | 4);
    *rndrstream_2d->ptr.u64++ = GIF_LINE_TAG;
    *rndrstream_2d->ptr.u64++ = GIF_LINE_REGS;
    *rndrstream_2d->ptr.u64++ = GS_LINE;
    q = 1.0f / p[0].w;
    *rndrstream_2d->ptr.u32++ = colour[0];
    *rndrstream_2d->ptr.f32++ = 1.0f;
    *rndrstream_2d->ptr.u16++ = (int)(p[0].x * q);
    *rndrstream_2d->ptr.u16++ = (int)(p[0].y * q);
    *rndrstream_2d->ptr.u32++ = (int)(p[0].z * q);
    q = 1.0f / p[1].w;
    *rndrstream_2d->ptr.u32++ = colour[1];
    *rndrstream_2d->ptr.f32++ = 1.0f;
    *rndrstream_2d->ptr.u16++ = (int)(p[1].x * q);
    *rndrstream_2d->ptr.u16++ = (int)(p[1].y * q);
    *rndrstream_2d->ptr.u32++ = (int)(p[1].z * q);
    *rndrstream_2d->ptr.u64++ = 0;
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Flush the 3D and screen-space debug line queues together. */
void NuRndrLine3dDbgFlush(void)
{
    NUVEC4 p[2], clip[2];
    int code[2];
    int j;
    NUMTX *screen, *vp;
    unsigned i;

    if (!LineCnt3dDbg && !LineCnt2dDbg)
        return;
    screen = NuCameraGetVPCSMtx();
    vp = NuCameraGetVPCMtx();
    LINK_MTL(rndrstream_2d, numtl_defaultmtl3d);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    /* The original starts two GIF packets here before writing the first line. */
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_LINE,
                                                GIF_PACKED, 3, GS_ST, GS_RGBAQ, GS_XYZ2);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_LINE,
                                                GIF_PACKED, 3, GS_ST, GS_RGBAQ, GS_XYZ2);
    for (i = 0; i < LineCnt3dDbg; i++) {
        p[0].x = line3dbbuf[i].from.x;
        p[0].y = line3dbbuf[i].from.y;
        p[0].z = line3dbbuf[i].from.z;
        p[1].x = line3dbbuf[i].to.x;
        p[1].y = line3dbbuf[i].to.y;
        p[1].z = line3dbbuf[i].to.z;
        p[1].w = p[0].w = 1.0f;
        code[0] = NuCameraClipTestPoints((NUVEC *)&p[0], 1, NULL);
        code[1] = NuCameraClipTestPoints((NUVEC *)&p[1], 1, NULL);
        if (code[0] & code[1])
            continue;
        if (code[0] | code[1]) {
            NuVec4MtxTransformH(&clip[0], &p[0], vp);
            NuVec4MtxTransformH(&clip[1], &p[1], vp);
            NuVec4MtxTransformH(&p[0], &p[0], screen);
            NuVec4MtxTransformH(&p[1], &p[1], screen);
            if (code[0])
                ClipLinePoint(&p[0], &p[1], &clip[0], &clip[1]);
            if (code[1])
                ClipLinePoint(&p[1], &p[0], &clip[1], &clip[0]);
        } else {
            NuVec4MtxTransformH(&p[0], &p[0], screen);
            NuVec4MtxTransformH(&p[1], &p[1], screen);
        }
        for (j = 0; j < 2; j++) {
            float q = 1.0f / p[j].w;
            PUT_STQ(rndrstream_2d->ptr, 0.0f, 0.0f, 1.0f);
            PUT_RGBA(rndrstream_2d->ptr, line3dbbuf[i].colour);
            /* The original casts each coordinate to int before multiplying by q. */
            PUT_XYZ(rndrstream_2d->ptr, (int)p[j].x * q, (int)p[j].y * q, (int)p[j].z * q);
        }
    }
    for (i = 0; i < LineCnt2dDbg; i++) {
        PUT_STQ(rndrstream_2d->ptr, 0.0f, 0.0f, 1.0f);
        PUT_RGBA(rndrstream_2d->ptr, line2dbbuf[i].colour);
        PUT_XYZ(rndrstream_2d->ptr, line2dbbuf[i].x0, line2dbbuf[i].y0, line2dbbuf[i].depth);
        PUT_STQ(rndrstream_2d->ptr, 0.0f, 0.0f, 1.0f);
        PUT_RGBA(rndrstream_2d->ptr, line2dbbuf[i].colour);
        PUT_XYZ(rndrstream_2d->ptr, line2dbbuf[i].x1, line2dbbuf[i].y1, line2dbbuf[i].depth);
    }
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
    LineCnt2dDbg = 0;
    LineCnt3dDbg = 0;
}

/* Queue a debug line in GS coordinates. */
void NuRndr2dLine(int x0, int y0, int x1, int y1, int depth, int colour)
{
    if (LineCnt2dDbg < MAX_LINES) {
        line2dbbuf[LineCnt2dDbg].x0 = x0 + DISP_X;
        line2dbbuf[LineCnt2dDbg].y0 = y0 + DISP_Y;
        line2dbbuf[LineCnt2dDbg].x1 = x1 + DISP_X;
        line2dbbuf[LineCnt2dDbg].y1 = y1 + DISP_Y;
        line2dbbuf[LineCnt2dDbg].depth = depth;
        line2dbbuf[LineCnt2dDbg].colour = colour;
        LineCnt2dDbg++;
    }
}

/* Send transformed vertices as a triangle. */
int NuRndrTri2d(NUVTX_TLTC1 *v, NUMTL *mtl)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSHE;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * 3);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_TRI, 3);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < 3; i++, v++) {
        PUT_STQ(rndrstream_2d->ptr, v->tc[0], v->tc[1], v->rhw);
        PUT_RGBA(rndrstream_2d->ptr, v->diffuse);
        PUT_XYZ(rndrstream_2d->ptr, (int)NuVpPixelWidth(v->pnt.x), (int)NuVpPixelHeight(v->pnt.y), (int)v->pnt.z);
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Send transformed vertices as a triangle strip. */
int NuRndrTriStrip2d(NUVTX_TLTC1 *v, NUMTL *mtl, int count)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSHE;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * count);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_TRI_STRIP, count);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < count; i++, v++) {
        PUT_STQ(rndrstream_2d->ptr, v->tc[0], v->tc[1], v->rhw);
        PUT_RGBA(rndrstream_2d->ptr, v->diffuse);
        PUT_XYZ(rndrstream_2d->ptr, (int)NuVpPixelWidth(v->pnt.x), (int)NuVpPixelHeight(v->pnt.y), (int)v->pnt.z);
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Project a strip and write its vertices directly to the 2D stream. */
int NuRndrTriStrip3d(NUVTX_TC1 *v, int count, NUMTL *mtl, NUMTX *mtx)
{
    NUMTX *view = NuCameraGetVPCSMtx();
    NUMTX transform;
    NUVEC pos;
    RNDRSTREAM *rs;
    if (mtx) {
        NuMtxMulH(&transform, mtx, view);
        view = &transform;
    }
    if (!mtl)
        mtl = numtl_defaultmtl3d;
    LINK_MTL(rndrstream_2d, mtl);
    rs = rndrstream_2d;
    BEGIN_DIRECT(rs, VIF_FLUSH);
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 1, GS_TRI_STRIP, GIF_PACKED,
                                     3, GS_RGBAQ, GS_ST, GS_XYZ2);
    while (count) {
        NuVecMtxTransformH(&pos, &v->pnt, view);
        PUT_RGBA(rs->ptr, v->diffuse);
        PUT_STQ(rs->ptr, v->tc[0], v->tc[1], 1.0f);
        PUT_XYZ(rs->ptr, (int)pos.x, (int)pos.y, (int)pos.z);
        v++;
        count--;
    }
    GIF_END(rs);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Draw a solid rectangle in fixed-point screen coordinates. */
void NuRndrRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += DISP_X;
    y += DISP_Y;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_SPRITE, GIF_PACKED,
                                      5, GS_RGBAQ, GS_ST, GS_XYZ2, GS_ST, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colour);
    PUT_STQ(rndrstream_2d->ptr, 0.0f, 0.0f, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    PUT_STQ(rndrstream_2d->ptr, 1.0f, 1.0f, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y + h, 0);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a rectangle with four vertex colours in fixed-point screen coordinates. */
void NuRndrGradRect2di(int x, int y, int w, int h, int *colours, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += DISP_X;
    y += DISP_Y;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_TRI_STRIP, GIF_PACKED,
                                      9, GS_RGBAQ, GS_ST, GS_XYZ2, GS_RGBAQ, GS_XYZ2,
                                      GS_RGBAQ, GS_XYZ2, GS_RGBAQ, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colours[0]);
    PUT_STQ(rndrstream_2d->ptr, 0.0f, 0.0f, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    PUT_RGBA(rndrstream_2d->ptr, colours[1]);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y, 0);
    PUT_RGBA(rndrstream_2d->ptr, colours[2]);
    PUT_XYZ(rndrstream_2d->ptr, x, y + h, 0);
    PUT_RGBA(rndrstream_2d->ptr, colours[3]);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y + h, 0);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a textured rectangle in fixed-point screen coordinates. */
void NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += TARGET_X;
    y += TARGET_Y;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_SPRITE, GIF_PACKED,
                                      5, GS_RGBAQ, GS_ST, GS_XYZ2, GS_ST, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colour);
    PUT_STQ(rndrstream_2d->ptr, u0, v0, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    PUT_STQ(rndrstream_2d->ptr, u1, v1, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y + h, 0);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a textured rectangle at a specified depth in fixed-point screen coordinates. */
void NuRndrRectZUV2di(int x, int y, int z, int w, int h,
                      float u0, float v0, float u1, float v1, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += TARGET_X;
    y += TARGET_Y;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_SPRITE, GIF_PACKED,
                                      5, GS_RGBAQ, GS_ST, GS_XYZ2, GS_ST, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colour);
    PUT_STQ(rndrstream_2d->ptr, u0, v0, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x, y, z);
    PUT_STQ(rndrstream_2d->ptr, u1, v1, 1.0f);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y + h, z);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a textured sprite in an open stream in fixed-point screen coordinates. */
void NuRndrRectUVStream(RNDRSTREAM *rs, int x, int y, int w, int h,
                        float u0, float v0, float u1, float v1, int colour, int z)
{
    x += TARGET_X;
    y += TARGET_Y;
    BEGIN_DIRECT(rs, VIF_FLUSHE);
    rs->ptr.voidptr = gsBeginGifPacket(rs->ptr.voidptr, 0, 1, 1, GS_SPRITE, GIF_PACKED,
                                      5, GS_RGBAQ, GS_ST, GS_XYZ2, GS_ST, GS_XYZ2);
    PUT_RGBA(rs->ptr, colour);
    PUT_STQ(rs->ptr, u0, v0, 1.0f);
    PUT_XYZ(rs->ptr, x, y, z);
    PUT_STQ(rs->ptr, u1, v1, 1.0f);
    PUT_XYZ(rs->ptr, x + w, y + h, z);
    GIF_END(rs);
}

/* Draw a line segment in fixed-point screen coordinates. */
void NuRndrLine2di(int x, int y, int x1, int y1, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += DISP_X;
    y += DISP_Y;
    x1 += DISP_X;
    y1 += DISP_Y;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_LINE, GIF_PACKED,
                                      3, GS_RGBAQ, GS_XYZ2, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colour);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    PUT_XYZ(rndrstream_2d->ptr, x1, y1, 0);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a rectangular outline in fixed-point screen coordinates. */
void NuRndrLineRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    x += DISP_X;
    y += DISP_Y;
    w -= 16;
    h -= 8;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_LINE_STRIP, GIF_PACKED,
                                      6, GS_RGBAQ, GS_XYZ2, GS_XYZ2, GS_XYZ2, GS_XYZ2, GS_XYZ2);
    PUT_RGBA(rndrstream_2d->ptr, colour);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y, 0);
    PUT_XYZ(rndrstream_2d->ptr, x + w, y + h, 0);
    PUT_XYZ(rndrstream_2d->ptr, x, y + h, 0);
    PUT_XYZ(rndrstream_2d->ptr, x, y, 0);
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw independent triangles in fixed-point screen coordinates. */
void NuRndrTri2di(int *points, float *uvs, int count, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_TRI, GIF_PACKED,
                                      3, GS_RGBAQ, GS_ST, GS_XYZ2);
    while (count) {
        int i;
        count--;
        for (i = 0; i < 3; i++) {
            PUT_RGBA(rndrstream_2d->ptr, colour);
            if (uvs) {
                *rndrstream_2d->ptr.f32++ = *uvs++;
                *rndrstream_2d->ptr.f32++ = *uvs++;
            } else {
                *rndrstream_2d->ptr.f32++ = 0;
                *rndrstream_2d->ptr.f32++ = 0;
            }
            *rndrstream_2d->ptr.f32++ = 1.0f;
            rndrstream_2d->ptr.u32++;
            PUT_XYZ(rndrstream_2d->ptr, *points++ + TARGET_X, *points++ + TARGET_Y, tri2dz);
        }
    }
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a triangle strip in fixed-point screen coordinates. */
void NuRndrTriStrip2di(int *points, float *uvs, int count, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_TRI_STRIP, GIF_PACKED,
                                      3, GS_RGBAQ, GS_ST, GS_XYZ2);
    while (count) {
        count--;
        PUT_RGBA(rndrstream_2d->ptr, colour);
        if (uvs) {
            *rndrstream_2d->ptr.f32++ = *uvs++;
            *rndrstream_2d->ptr.f32++ = *uvs++;
        } else {
            *rndrstream_2d->ptr.f32++ = 0;
            *rndrstream_2d->ptr.f32++ = 0;
        }
        *rndrstream_2d->ptr.f32++ = 1.0f;
        rndrstream_2d->ptr.u32++;
        PUT_XYZ(rndrstream_2d->ptr, *points++ + DISP_X, *points++ + DISP_Y, 0);
    }
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Draw a line strip in fixed-point screen coordinates. */
void NuRndrLineStrip2di(int *points, float *uvs, int count, int colour, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    BEGIN_DIRECT(rndrstream_2d, VIF_FLUSHE);
    rndrstream_2d->ptr.voidptr = gsBeginGifPacket(rndrstream_2d->ptr.voidptr, 0, 1, 1, GS_LINE_STRIP, GIF_PACKED,
                                      3, GS_RGBAQ, GS_ST, GS_XYZ2);
    while (count) {
        count--;
        PUT_RGBA(rndrstream_2d->ptr, colour);
        if (uvs) {
            *rndrstream_2d->ptr.f32++ = *uvs++;
            *rndrstream_2d->ptr.f32++ = *uvs++;
        } else {
            *rndrstream_2d->ptr.f32++ = 0;
            *rndrstream_2d->ptr.f32++ = 0;
        }
        *rndrstream_2d->ptr.f32++ = 1.0f;
        rndrstream_2d->ptr.u32++;
        PUT_XYZ(rndrstream_2d->ptr, *points++ + DISP_X, *points++ + DISP_Y, 0);
    }
    GIF_END(rndrstream_2d);
    STREAM_END(rndrstream_2d);
}

/* Send transformed vertices as a triangle strip. */
int NuRndrQuad2d(NUVTX_TLTC1 *v, NUMTL *mtl)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSHE;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * 4);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_TRI_STRIP, 4);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < 4; i++, v++) {
        PUT_STQ(rndrstream_2d->ptr, v->tc[0] * v->rhw, v->tc[1] * v->rhw, v->rhw);
        PUT_RGBA(rndrstream_2d->ptr, v->diffuse);
        PUT_XYZ(rndrstream_2d->ptr, (int)NuVpPixelWidth(v->pnt.x), (int)NuVpPixelHeight(v->pnt.y), (int)v->pnt.z);
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Send prepacked GIF data as a triangle strip. */
int NuRndrTriStripGif(VARIPTR data, int count, NUMTL *mtl)
{
    int i;
    if (!mtl)
        mtl = numtl_defaultmtl2d;
    LINK_MTL(rndrstream_2d, mtl);
    rndrstream_2d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_2d->ptr.voidptr);
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = 0;
    *rndrstream_2d->ptr.u32++ = VIF_FLUSHE;
    *rndrstream_2d->ptr.u32++ = VIF_DIRECT | (1 + 3 * count);
    *rndrstream_2d->ptr.u64++ = GIF_PRIM_TAG(GS_TRI_STRIP, count);
    *rndrstream_2d->ptr.u64++ = GIF_TRIANGLE_REGS;
    for (i = 0; i < count; i++) {
        *rndrstream_2d->ptr.f32++ = *data.f32++;
        *rndrstream_2d->ptr.f32++ = *data.f32++;
        *rndrstream_2d->ptr.f32++ = *data.f32++;
        *rndrstream_2d->ptr.f32++ = *data.f32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
        *rndrstream_2d->ptr.u32++ = *data.u32++;
    }
    rndrstream_2d->ptr.voidptr = vpDmaTag_Close(rndrstream_2d->ptr.voidptr);
    STREAM_END(rndrstream_2d);
    return 1;
}

/* Project the four corners of a view-space billboard. */
int NuRndrOldFaceOn(VUFACEON *face, NUMTL *mtl, NUMTX *mtx)
{
    /* The UV indices span the adjacent uvtl and uvbr pairs in VUFACEON. */
    static int uvidx[8] = {0, 1, 2, 1, 0, 3, 2, 3};
    NUVEC4 v[4];
    NUVEC pos;
    int i, *index;
    NUMTX *projection;
    float wc, ws, hc, hs;

    if (!mtl)
        mtl = numtl_defaultmtl3d;
    if (!NuCameraClipTestPoints(&face->pnt, 1, mtx)) {
        NuCameraTransformView(&pos, &face->pnt, 1, mtx);
        if (face->rsin == 0 && face->rcos == 1) {
            v[0].x = pos.x - face->w;
            v[0].y = pos.y - face->h;
            v[0].z = pos.z;
            v[0].w = 1;
            v[1].x = pos.x + face->w;
            v[1].y = pos.y - face->h;
            v[1].z = pos.z;
            v[1].w = 1;
            v[2].x = pos.x - face->w;
            v[2].y = pos.y + face->h;
            v[2].z = pos.z;
            v[2].w = 1;
            v[3].x = pos.x + face->w;
            v[3].y = pos.y + face->h;
            v[3].z = pos.z;
            v[3].w = 1;
        } else {
            wc = face->w * face->rcos;
            ws = face->w * face->rsin;
            hc = face->h * face->rcos;
            hs = face->h * face->rsin;
            v[0].x = pos.x - wc + hs;
            v[0].y = pos.y + ws + hc;
            v[0].z = pos.z;
            v[0].w = 1;
            v[1].x = pos.x + wc + hs;
            v[1].y = pos.y - ws + hc;
            v[1].z = pos.z;
            v[1].w = 1;
            v[2].x = pos.x - wc - hs;
            v[2].y = pos.y + ws - hc;
            v[2].z = pos.z;
            v[2].w = 1;
            v[3].x = pos.x + wc - hs;
            v[3].y = pos.y - ws - hc;
            v[3].z = pos.z;
            v[3].w = 1;
        }
        projection = NuCameraGetPCSMtx();
        rndrstream_3d = &mtl->rs;
        NuRndrStreamLink(rndrstream_3d);
        NuRndrStreamSetMisc(rndrstream_3d);
        rndrstream_3d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_3d->ptr.voidptr);
        *rndrstream_3d->ptr.u32++ = 0;
        *rndrstream_3d->ptr.u32++ = 0;
        *rndrstream_3d->ptr.u32++ = VIF_FLUSHE;
        *rndrstream_3d->ptr.u32++ = VIF_DIRECT | FACE_QWORDS;
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_TAG | 4;
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_REGS;
        index = uvidx;
        for (i = 0; i < 4; i++) {
            NuVec4MtxTransformH(&v[i], &v[i], projection);
            v[i].w = 1.0f / v[i].w;
            PUT_STQ(rndrstream_3d->ptr, face->uvtl[index[0]] * v[i].w, face->uvtl[index[1]] * v[i].w, v[i].w);
            index += 2;
            *rndrstream_3d->ptr.u32++ = face->r;
            *rndrstream_3d->ptr.u32++ = face->g;
            *rndrstream_3d->ptr.u32++ = face->b;
            *rndrstream_3d->ptr.u32++ = face->a;
            PUT_XYZ(rndrstream_3d->ptr, (int)(v[i].x * v[i].w), (int)(v[i].y * v[i].w), (int)(v[i].z * v[i].w));
        }
        rndrstream_3d->ptr.voidptr = vpDmaTag_Close(rndrstream_3d->ptr.voidptr);
        STREAM_END(rndrstream_3d);
    }
    return 0;
}

/* Expand a projected billboard in viewport coordinates. */
int NuRndrFaceOn(VUFACEON *face, NUMTL *mtl, NUMTX *mtx)
{
    /* The UV indices span the adjacent uvtl and uvbr pairs in VUFACEON. */
    static int uvidx[8] = {0, 1, 2, 1, 0, 3, 2, 3};
    NUVEC4 v[4];
    NUVEC4 pos;
    NUVIEWPORT *vp;
    float sx, sy, q, z;
    int i, *index;
    NUMTX *projection;
    float wc, ws, hc, hs;

    if (!mtl)
        mtl = numtl_defaultmtl3d;
    if (!NuCameraClipTestPoints(&face->pnt, 1, mtx)) {
        projection = NuCameraGetVPCSMtx();
        NuCameraGetClippingRatios(&sx, &sy);
        vp = NuVpGetCurrentViewport();
        pos.x = face->pnt.x;
        pos.y = face->pnt.y;
        pos.z = face->pnt.z;
        pos.w = 1;
        NuVec4MtxTransformVU0(&pos, &pos, projection);
        q = 1.0f / pos.w;
        NuVec4ScaleXYZVU0(&pos, &pos, q);
        sx = vp->width / (pos.w * sx * 2);
        sy = vp->height / (pos.w * sy * 2);
        if (face->rsin == 0 && face->rcos == 1) {
            face->w *= sx;
            face->h *= sy;
            z = pos.z + q * q * FACE_Z_BIAS;
            v[0].x = pos.x - face->w;
            v[0].y = pos.y - face->h;
            v[0].z = z;
            v[1].x = pos.x + face->w;
            v[1].y = pos.y - face->h;
            v[1].z = z;
            v[2].x = pos.x - face->w;
            v[2].y = pos.y + face->h;
            v[2].z = z;
            v[3].x = pos.x + face->w;
            v[3].y = pos.y + face->h;
            v[3].z = z;
        } else {
            wc = face->w * face->rcos;
            ws = face->w * face->rsin;
            hc = face->h * face->rcos;
            hs = face->h * face->rsin;
            v[0].x = pos.x + sx * (-wc + hs);
            v[0].y = pos.y + sy * (ws + hc);
            v[0].z = pos.z;
            v[1].x = pos.x + sx * (wc + hs);
            v[1].y = pos.y + sy * (-ws + hc);
            v[1].z = pos.z;
            v[2].x = pos.x + sx * (-wc - hs);
            v[2].y = pos.y + sy * (ws - hc);
            v[2].z = pos.z;
            v[3].x = pos.x + sx * (wc - hs);
            v[3].y = pos.y + sy * (-ws - hc);
            v[3].z = pos.z;
        }
        rndrstream_3d = &mtl->rs;
        NuRndrStreamLink(rndrstream_3d);
        NuRndrStreamSetMisc(rndrstream_3d);
        rndrstream_3d->ptr.voidptr = vpDmaTag_CntEx(rndrstream_3d->ptr.voidptr,
                                                    VIF_FLUSHE, VIF_DIRECT | FACE_QWORDS);
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_TAG | 4;
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_REGS;
        index = uvidx;
        for (i = 0; i < 4; i++) {
            PUT_STQ(rndrstream_3d->ptr, face->uvtl[index[0]], face->uvtl[index[1]], 1);
            index += 2;
            *rndrstream_3d->ptr.u32++ = face->r;
            *rndrstream_3d->ptr.u32++ = face->g;
            *rndrstream_3d->ptr.u32++ = face->b;
            *rndrstream_3d->ptr.u32++ = face->a;
            NuVecConvertToIntVU0(rndrstream_3d->ptr.voidptr, &v[i]);
            rndrstream_3d->ptr.u32 += 3;
            *rndrstream_3d->ptr.u32++ = 0;
        }
        rndrstream_3d->ptr.voidptr = vpDmaTag_Close(rndrstream_3d->ptr.voidptr);
        STREAM_END(rndrstream_3d);
    }
    return 0;
}

/* Project an unrotated view-space billboard. */
int NuRndrFaceY(VUFACEON *face, NUMTL *mtl, NUMTX *mtx)
{
    /* The UV indices span the adjacent uvtl and uvbr pairs in VUFACEON. */
    static int uvidx[8] = {0, 1, 2, 1, 0, 3, 2, 3};
    NUVEC4 v[4];
    NUVEC pos;
    int i, *index;
    NUMTX *projection;

    if (!mtl)
        mtl = numtl_defaultmtl3d;
    if (!NuCameraClipTestPoints(&face->pnt, 1, mtx)) {
        NuCameraTransformView(&pos, &face->pnt, 1, mtx);
        v[0].x = pos.x - face->w;
        v[0].y = pos.y - face->h;
        v[0].z = pos.z;
        v[0].w = 1;
        v[1].x = pos.x + face->w;
        v[1].y = pos.y - face->h;
        v[1].z = pos.z;
        v[1].w = 1;
        v[2].x = pos.x - face->w;
        v[2].y = pos.y + face->h;
        v[2].z = pos.z;
        v[2].w = 1;
        v[3].x = pos.x + face->w;
        v[3].y = pos.y + face->h;
        v[3].z = pos.z;
        v[3].w = 1;
        projection = NuCameraGetPCSMtx();
        rndrstream_3d = &mtl->rs;
        NuRndrStreamLink(rndrstream_3d);
        NuRndrStreamSetMisc(rndrstream_3d);
        rndrstream_3d->ptr.voidptr = vpDmaTag_Cnt(rndrstream_3d->ptr.voidptr);
        *rndrstream_3d->ptr.u32++ = 0;
        *rndrstream_3d->ptr.u32++ = 0;
        *rndrstream_3d->ptr.u32++ = VIF_FLUSHE;
        *rndrstream_3d->ptr.u32++ = VIF_DIRECT | FACE_QWORDS;
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_TAG | 4;
        *rndrstream_3d->ptr.u64++ = GIF_TRIANGLE_REGS;
        index = uvidx;
        for (i = 0; i < 4; i++) {
            NuVec4MtxTransformH(&v[i], &v[i], projection);
            v[i].w = 1.0f / v[i].w;
            PUT_STQ(rndrstream_3d->ptr, face->uvtl[index[0]] * v[i].w, face->uvtl[index[1]] * v[i].w, v[i].w);
            index += 2;
            *rndrstream_3d->ptr.u32++ = face->r;
            *rndrstream_3d->ptr.u32++ = face->g;
            *rndrstream_3d->ptr.u32++ = face->b;
            *rndrstream_3d->ptr.u32++ = face->a;
            PUT_XYZ(rndrstream_3d->ptr, (int)(v[i].x * v[i].w), (int)(v[i].y * v[i].w), (int)(v[i].z * v[i].w));
        }
        rndrstream_3d->ptr.voidptr = vpDmaTag_Close(rndrstream_3d->ptr.voidptr);
        STREAM_END(rndrstream_3d);
    }
    return 0;
}

/* Build the empty blend-weight packet for undeformed geometry. */
static void NuRndrDeformerWeightsArrayInit(void)
{
    unsigned int *p;
    p = vpDmaTag_RetEx(null_dwa, VIF_FLUSHA, VIF_CYCLE_1);
    *p++ = VIF_UNPACK(VIF_S32, 1, VU_WEIGHTS);
    *p++ = 0;
    vpDmaTag_Close(p);
}

/* Emit a register-list sprite in a new DIRECT packet. */
void NuRndrRectUV3di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, int z)
{
    x += TARGET_X;
    y += TARGET_Y;
    BEGIN_DIRECT(rndrstream_3d, VIF_FLUSHE);
    *rndrstream_3d->ptr.u64++ = GIF_SPRITE_TAG;
    *rndrstream_3d->ptr.u64++ = GIF_SPRITE_REGS;
    *rndrstream_3d->ptr.u64++ = GS_SPRITE;
    *rndrstream_3d->ptr.u32++ = colour;
    *rndrstream_3d->ptr.f32++ = 1.0f;
    *rndrstream_3d->ptr.f32++ = u0;
    *rndrstream_3d->ptr.f32++ = v0;
    *rndrstream_3d->ptr.u16++ = x;
    *rndrstream_3d->ptr.u16++ = y;
    *rndrstream_3d->ptr.u32++ = z;
    *rndrstream_3d->ptr.f32++ = u1;
    *rndrstream_3d->ptr.f32++ = v1;
    *rndrstream_3d->ptr.u16++ = x + w;
    *rndrstream_3d->ptr.u16++ = y + h;
    *rndrstream_3d->ptr.u32++ = z;
    rndrstream_3d->ptr.voidptr = vtCloseDirect(rndrstream_3d->ptr.voidptr);
    rndrstream_3d->ptr.voidptr = vpDmaTag_Close(rndrstream_3d->ptr.voidptr);
}

/* Project the waterline, mask the lower screen and distort the back buffer with a wave grid. */
void NuRndrWater(int paused)
{
    NUVEC4 edge, farEdge;
    NUMTX *projection;
    int angle, i, j;

    if (NuRndrHackWaterLevel) {
        NuRndrWaterLevel = NuRndrHackWaterLevel;
        NuRndrWaterTint = WATER_TINT;
    }
    if (paused)
        NuRndrWaterLevel = OldNuRndrWaterLevel;
    else
        OldNuRndrWaterLevel = NuRndrWaterLevel;
    if (!(NuRndrWaterLevel > WATER_LEVEL_OFF && global_camera.mtx._31 - 0.5f < NuRndrWaterLevel))
        return;

    projection = NuCameraGetPCSMtx();
    angle = NuAtan2D(global_camera.mtx._11, global_camera.mtx._21);
    edge.x = 0;
    edge.y = (NuRndrWaterLevel - global_camera.mtx._31 - global_camera.nearclip * COS16(angle)) / SIN16(angle);
    edge.z = global_camera.nearclip;
    edge.w = 1;
    NuVec4MtxTransformVU0(&edge, &edge, projection);
    NuVec4ScaleVU0(&edge, &edge, 1.0f / edge.w);
    if (!(edge.y < WATER_CLIP_Y))
        return;
    farEdge.x = 0;
    farEdge.y = (NuRndrWaterLevel - global_camera.mtx._31 - (global_camera.nearclip + WATER_EDGE_STEP) * COS16(angle)) / SIN16(angle);
    farEdge.z = global_camera.nearclip + WATER_EDGE_STEP;
    farEdge.w = 1;
    NuVec4MtxTransformVU0(&farEdge, &farEdge, projection);
    NuVec4ScaleVU0(&farEdge, &farEdge, 1.0f / farEdge.w);
    /* The original uses the spare X component to sort the two fade heights. */
    if (farEdge.y < edge.y) {
        farEdge.x = edge.y;
        edge.y = farEdge.y;
        farEdge.y = farEdge.x;
    }

    if (farEdge.y > WATER_TOP && NuRndrBeginSceneEx(DISPLAY_TARGET, DEFAULT_DEPTH, 0)) {
        rndrstream_3d = rndrstream_3d_u;
        rndrstream_3d->mtl = NULL;
        rndrstream_3d->tid = 0;
        LINK_MTL(rndrstream_3d, NuLightAddMat);
        BEGIN_DIRECT(rndrstream_3d, VIF_FLUSHE);
        rndrstream_3d->ptr.voidptr = gsBeginGifPacket(rndrstream_3d->ptr.voidptr, 0, 1, 1,
            GS_TRI_STRIP, GIF_PACKED, 8, GS_RGBAQ, GS_XYZ2, GS_RGBAQ, GS_XYZ2,
            GS_RGBAQ, GS_XYZ2, GS_RGBAQ, GS_XYZ2);
        if (farEdge.y > edge.y) {
            WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_LEFT, edge.y, 0);
            WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_RIGHT, edge.y, 0);
            WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_LEFT, farEdge.y, 128);
            WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_RIGHT, farEdge.y, 128);
        }
        WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_LEFT, farEdge.y, 128);
        WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_RIGHT, farEdge.y, 128);
        WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_LEFT, WATER_BOTTOM, 128);
        WATER_MASK_VERTEX(rndrstream_3d->ptr, WATER_RIGHT, WATER_BOTTOM, 128);
        GIF_END(rndrstream_3d);
        STREAM_END(rndrstream_3d);
        rndrstream_3d = rndrstream_3d_u;
        rndrstream_3d->tid = 0;
        rndrstream_3d->mtl = NULL;
        NuRndrEndSceneEx(0);
    }

    if (NuRndrBeginSceneEx(NuLgtHSurf[WATER_SURFACE], DEFAULT_DEPTH, 0)) {
        LINK_MTL(rndrstream_3d, NuLgtBackBuff);
        for (i = 0; i < WATER_COLS; i++) {
            BEGIN_DIRECT(rndrstream_3d, VIF_FLUSHE);
            rndrstream_3d->ptr.voidptr = gsBeginGifPacket(rndrstream_3d->ptr.voidptr, 0, 1, 1,
                GS_TRI_STRIP, GIF_PACKED, 9, GS_RGBAQ, GS_ST, GS_XYZ2, GS_ST, GS_XYZ2,
                GS_ST, GS_XYZ2, GS_ST, GS_XYZ2);
            for (j = 0; j < WATER_ROWS; j++) {
                int dx, dy;
                int x00, y00, x10, y10, x01, y01, x11, y11;
                dx = (int)(SIN16(watertab[j][i].du) * waveampx) - 8;
                dy = (int)(COS16(watertab[j][i].dv) * waveampy) - 8;
                x00 = (i << WATER_CELL_X_SHIFT) + TARGET_X + dx;
                y00 = (j << WATER_CELL_Y_SHIFT) + TARGET_Y + dy;
                dx = (int)(SIN16(watertab[j][i + 1].du) * waveampx) - 8;
                dy = (int)(COS16(watertab[j][i + 1].dv) * waveampy) - 8;
                x10 = ((i + 1) << WATER_CELL_X_SHIFT) + TARGET_X + dx;
                y10 = (j << WATER_CELL_Y_SHIFT) + TARGET_Y + dy;
                dx = (int)(SIN16(watertab[j + 1][i].du) * waveampx) - 8;
                dy = (int)(COS16(watertab[j + 1][i].dv) * waveampy) - 8;
                x01 = (i << WATER_CELL_X_SHIFT) + TARGET_X + dx;
                y01 = ((j + 1) << WATER_CELL_Y_SHIFT) + TARGET_Y + dy;
                dx = (int)(SIN16(watertab[j + 1][i + 1].du) * waveampx) - 8;
                dy = (int)(COS16(watertab[j + 1][i + 1].dv) * waveampy) - 8;
                x11 = ((i + 1) << WATER_CELL_X_SHIFT) + TARGET_X + dx;
                y11 = ((j + 1) << WATER_CELL_Y_SHIFT) + TARGET_Y + dy;
                PUT_RGBA(rndrstream_3d->ptr, GS_WHITE);
                PUT_STQ(rndrstream_3d->ptr, i * WATER_CELL_WIDTH / WATER_TEXTURE_W, (j << 4) / WATER_TEXTURE_H, 1);
                PUT_XYZ(rndrstream_3d->ptr, x00, y00, WATER_DEPTH);
                PUT_STQ(rndrstream_3d->ptr, (i + 1) * WATER_CELL_WIDTH / WATER_TEXTURE_W, (j << 4) / WATER_TEXTURE_H, 1);
                PUT_XYZ(rndrstream_3d->ptr, x10, y10, WATER_DEPTH);
                PUT_STQ(rndrstream_3d->ptr, i * WATER_CELL_WIDTH / WATER_TEXTURE_W, ((j + 1) << 4) / WATER_TEXTURE_H, 1);
                PUT_XYZ(rndrstream_3d->ptr, x01, y01, WATER_DEPTH);
                PUT_STQ(rndrstream_3d->ptr, (i + 1) * WATER_CELL_WIDTH / WATER_TEXTURE_W, ((j + 1) << 4) / WATER_TEXTURE_H, 1);
                PUT_XYZ(rndrstream_3d->ptr, x11, y11, WATER_DEPTH);
            }
            GIF_END(rndrstream_3d);
        }
        STREAM_END(rndrstream_3d);
        NuRndrEndSceneEx(0);
    }
    if (!paused) {
        for (i = 0; i < WAVE_COLS; i++) {
            for (j = 0; j <= WATER_ROWS; j++) {
                watertab[j][i].du += watertab[j][i].speedU;
                watertab[j][i].dv += watertab[j][i].speedV;
            }
        }
    }
    if (NuRndrBeginSceneEx(DISPLAY_TARGET, DEFAULT_DEPTH, 0)) {
        NuRndrStreamLink(rndrstream_3d);
        NuRndrStreamSetMisc(rndrstream_3d);
        if (farEdge.y > WATER_TOP)
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[WATER_SURFACE_MASKED]);
        else
            NuRndrStreamAddMtl(rndrstream_3d, NuLgtSurf[WATER_SURFACE]);
        NuRndrRectUV3di(-8, -8, WATER_SCREEN_WIDTH, nurndr_pixel_height << 4,
                        1.0f / 256, 1.0f / 64, 159.0f / 256, 55.0f / 64,
                        NuRndrWaterTint, WATER_TINT_DEPTH);
        STREAM_END(rndrstream_3d);
        NuRndrEndSceneEx(0);
    }
}

/* Render the shadow mask to its own surface and composite the visible strips. */
void NuRndrShadow(int paused)
{
    NUVEC light;
    int bounds[2], i, x;
    int upload = txupload_on;

    txupload_on = 0;
    light = curlight;
    if (NuRndrBeginSceneEx(NuLgtHSurf[SHADOW_SURFACE], NuLgtHSurf[SHADOW_DEPTH], 0)) {
        LINK_MTL(rndrstream_fx, NuLgtGreyNZMat);
        for (i = 0; i < 4; i++) {
            NuRndrRectUVStream(rndrstream_fx, i * SHADOW_SLICE, 0,
                               SHADOW_SLICE - 8, (PS2_REZ_H << 4) - 8,
                               0, 0, 0, 0, SHADOW_NEUTRAL, 1);
        }
        STREAM_END(rndrstream_fx);
        light.x *= testmultl;
        light.y *= testmultl;
        light.z *= testmultl;
        NuRndrShadowStack(&light);
        LINK_MTL(rndrstream_fx, NuLightAddMat);
        BEGIN_DIRECT(rndrstream_fx, VIF_FLUSH);
        GIF_BEGIN(rndrstream_fx);
        *rndrstream_fx->ptr.u64++ = cur_rt.FBP | (cur_rt.FBW << 16) | (cur_rt.PSM << 24) | SHADOW_MASK;
        *rndrstream_fx->ptr.u64++ = GS_FRAME_1;
        *rndrstream_fx->ptr.u64++ = 0;
        *rndrstream_fx->ptr.u64++ = GS_PRMODE;
        *rndrstream_fx->ptr.u64++ = 1;
        *rndrstream_fx->ptr.u64++ = GS_COLCLAMP;
        GIF_END(rndrstream_fx);
        for (x = -8, i = 3; i >= 0; x += SHADOW_SLICE, i--) {
            NuRndrRectUVStream(rndrstream_fx, x, -8, SHADOW_SLICE, PS2_REZ_H << 4,
                               0, 0, 0, 0, 0, RGB_WHITE);
        }
        STREAM_END(rndrstream_fx);
        NuRndrEndSceneEx(0);
    }
    if (NuRndrBeginSceneEx(DISPLAY_TARGET, DEFAULT_DEPTH, 0)) {
        LINK_MTL(rndrstream_3d, NuLgtSurf[SHADOW_SURFACE]);
        for (i = (int)NuRndrShadBox[0].x >> SHADOW_SLICE_SHIFT;
             i < ((int)NuRndrShadBox[1].x + SHADOW_SLICE - 1) >> SHADOW_SLICE_SHIFT; i++) {
            bounds[0] = i * SHADOW_SLICE;
            bounds[1] = (i + 1) * SHADOW_SLICE;
            if (bounds[0] < NuRndrShadBox[0].x)
                bounds[0] = NuRndrShadBox[0].x;
            if (bounds[1] > NuRndrShadBox[1].x)
                bounds[1] = NuRndrShadBox[1].x;
            NuRndrRectUVStream(rndrstream_3d, bounds[0] - 8, (int)NuRndrShadBox[0].y - 8,
                               bounds[1] - bounds[0], (int)NuRndrShadBox[1].y - (int)NuRndrShadBox[0].y,
                               bounds[0] / (float)SHADOW_SLICE * SHADOW_U_STEP / NuPower2(PS2_REZ_W),
                               NuRndrShadBox[0].y / (NuPower2(PS2_REZ_H) << 4),
                               bounds[1] / (float)SHADOW_SLICE * SHADOW_U_STEP / NuPower2(PS2_REZ_W),
                               NuRndrShadBox[1].y / (NuPower2(PS2_REZ_H) << 4), SHADOW_TINT, 0);
        }
        STREAM_END(rndrstream_3d);
        NuRndrEndSceneEx(0);
    }
    txupload_on = upload;
}

/* Orient the cached shadow fan along the light direction. */
void *NuRndrShadowLightFan(void)
{
    NuGif draw, clip;
    NUVEC angles;
    VARIPTR p;
    int i;
    float *start = NULL;
    NUVEC *light = &curlight;

    NuRndrShadFanBuff = 0;

    GetLightAngles(light, &angles.x, &angles.y);
    if (angles.x < FAN_STEP)
        angles.x = FAN_STEP;
    light->x = 0;
    light->y = 0;
    light->z = 1;
    RotateCylinderPoint(light, angles.x, angles.y);

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    if (!nurndr_lightfan) {
        p.voidptr = vpDmaTag_RetEx(&NuRndrBuff[2][NuRndrShadFanBuff], 0, VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP));
        GIF_COPY(p, clip);
        draw.tag.NLOOP = FAN_VERTICES;
        *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(p, draw);
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *p.u16++ = FAN_VERTICES * 3;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_UNPACK(VIF_V4_32, FAN_POINTS + 1, VU_BASE | VU_SHAPE);
        *p.u32++ = FAN_POINTS;
        *p.u32++ = 0;
        *p.u32++ = 0;
        *p.u32++ = 0;
    }
    if (!nurndr_lightfan)
        start = p.f32;
    else
        p.f32 = nurndr_lightfan;
    for (i = 0; i < FAN_SIDES; i++) {
        lightfan[i].x = COS16(i * FAN_STEP);
        lightfan[i].y = -SIN16(i * FAN_STEP);
        lightfan[i].z = 0;
        RotateCylinderPoint(&lightfan[i], angles.x, angles.y);
        PUT_VEC3(p, lightfan[i]);
        *p.f32++ = 0;
    }
    PUT_VEC3(p, lightfan[0]);
    *p.f32++ = 0;
    if (!nurndr_lightfan) {
        vpDmaTag_Close(p.voidptr);
        nurndr_lightfan = start;
    }
    return &NuRndrBuff[2][NuRndrShadFanBuff];
}

/* Find the nearest shadow mask, project its bounds and update the light direction. */
void NuRndrShadowStencil(int paused, NUVEC *pos)
{
    static int cursin, cursin2;
    NUVEC light;
    NUVEC4 v;
    NUMTX *projection;
    NUVEC *points, *p;
    float dist, wave;
    int i, mask;

    NuRndrShadBox[0].x = 0;
    NuRndrShadBox[0].y = 0;
    NuRndrShadBox[1].x = nurndr_pixel_width << 4;
    NuRndrShadBox[1].y = nurndr_pixel_height << 4;
    if (!NuRndrShadMaskCount || !shadstorecnt)
        return;

    mask = -1;
    dist = 1000000.0f;
    points = NULL;
    for (i = 0; i < NuRndrShadMaskCount; i++) {
        float dx, dz, d;
        p = (NUVEC *)NuRndrShadMasks[i]->pts;
        dx = p->x - pos->x;
        dz = p->z - pos->z;
        d = dx * dx + dz * dz;
        if (d < dist) {
            dist = d;
            points = p;
            mask = i;
        }
    }
    if (mask < 0)
        return;
    if (dist > SHADOW_MASK_RANGE * SHADOW_MASK_RANGE) {
        shadstorecnt = 0;
        return;
    }
    if (!paused) {
        cursin2 += SHADOW_WAVE_STEP;
        cursin += SIN16(cursin2) * SHADOW_WAVE_SWING + SHADOW_WAVE_SPEED;
    }
    light.x = points[2].x;
    light.z = points[2].z;
    for (i = 3; i < NuRndrShadMasks[mask]->len; i++) {
        light.x += points[i].x;
        light.z += points[i].z;
    }
    light.x = points[0].x - light.x / (NuRndrShadMasks[mask]->len - 2);
    light.z = points[0].z - light.z / (NuRndrShadMasks[mask]->len - 2);
    dist = 2.0f / NuFsqrt(light.x * light.x + light.z * light.z);
    light.x *= dist;
    light.z *= dist;
    wave = COS16(cursin2) * 0.5f + SIN16(cursin);
    light.x = pos->x - points[0].x - light.x - wave * (points[0].x - points[1].x) * 0.15f;
    light.z = pos->z - points[0].z - light.z - wave * (points[0].z - points[1].z) * 0.15f;
    dist = 2.0f / NuFsqrt(light.x * light.x + light.z * light.z);
    light.x *= dist;
    light.z *= dist;
    light.y = -0.2f;

    projection = NuCameraGetVPCSMtx();
    NuRndrShadBox[0].x = nurndr_pixel_width << 4;
    NuRndrShadBox[0].y = nurndr_pixel_height << 4;
    NuRndrShadBox[1].x = 0;
    NuRndrShadBox[1].y = 0;
    for (i = 2; i < NuRndrShadMasks[mask]->len; i++) {
        v.x = points[i].x;
        v.y = points[i].y;
        v.z = points[i].z;
        v.w = 1;
        NuVec4MtxTransformVU0(&v, &v, projection);
        if (v.w > 0.25f) {
            NuVec4ScaleXYZVU0(&v, &v, 1.0f / v.w);
            v.x -= (GS_CENTER << 4) - ((nurndr_pixel_width >> 1) << 4);
            v.y -= (GS_CENTER << 4) - ((nurndr_pixel_height >> 1) << 4);
            if (v.x < NuRndrShadBox[0].x)
                NuRndrShadBox[0].x = v.x;
            if (v.x > NuRndrShadBox[1].x)
                NuRndrShadBox[1].x = v.x;
            if (v.y < NuRndrShadBox[0].y)
                NuRndrShadBox[0].y = v.y;
            if (v.y > NuRndrShadBox[1].y)
                NuRndrShadBox[1].y = v.y;
        }
    }
    if (!NuRndrShadBox[1].x || NuRndrShadBox[0].x == nurndr_pixel_width * 16.0f ||
        !NuRndrShadBox[1].y || NuRndrShadBox[0].y == nurndr_pixel_height * 16.0f) {
        shadstorecnt = 0;
    } else {
        SetShadowLight(&light, SHADOW_LIGHT_COLOUR, 4.0f, 6.0f);
    }
}

/* Draw light effects, shadows, fog and water in scene order. */
void NuRndrFx(int paused, NUVEC *pos)
{
    if (NuRndrBeginSceneEx(DISPLAY_TARGET, DEFAULT_DEPTH, 0)) {
        NuLgtFlareDraw(paused);
        NuLgtLaserDraw(paused);
        NuLgtLaserSprDraw(paused);
        NuLgtArcLaserDraw(paused);
        NuRndrEndSceneEx(0);
    }
    NuRndrShadowStencil(paused, pos);
    NuLightFxSetup();
    if (nurndr_shadowson)
        NuRndrShadow(paused);
    NuLightProcessSpot(paused);
    NuLightFogDraw(paused);
    NuRndrWater(paused);
}

/* Walk the trail ring backwards and feather both edges of each segment. */
void NuRndrTrail(int head, TRAIL *trail, int size)
{
    /* Only positions and diffuse colours are written here in the original. */
    NUVTX_TC1 vertices[MAX_FX_VERTS];
    int count = 0, last = -1, intensity = 0, start = 0;
    int end = head + 1;
    int index, prior;

    for (; head > end - size; head--) {
        index = head & (size - 1);
        if (trail[index].pos1.x != TRAIL_BREAK) {
            if (last != -1) {
                int prev1 = (head - 1) & (size - 1);
                int prev2 = (head - 2) & (size - 1);
                int next = trail[index].intensity;

                prior = intensity;
                if (trail[prev1].pos1.x == TRAIL_BREAK || head - 1 <= end - size)
                    intensity = 0;
                else if (trail[prev2].pos1.x == TRAIL_BREAK || start)
                    intensity = ((next >> 24) / 2) << 24;
                else
                    intensity = next;
                start = 0;
                vertices[count].pnt = trail[last].pos1;
                vertices[count + 1].pnt = trail[index].pos1;
                vertices[count + 2].pnt.x = (trail[last].pos2.x - trail[last].pos1.x) * 0.25f + trail[last].pos1.x;
                vertices[count + 2].pnt.y = (trail[last].pos2.y - trail[last].pos1.y) * 0.25f + trail[last].pos1.y;
                vertices[count + 2].pnt.z = (trail[last].pos2.z - trail[last].pos1.z) * 0.25f + trail[last].pos1.z;
                vertices[count + 3].pnt.x = (trail[index].pos2.x - trail[index].pos1.x) * 0.25f + trail[index].pos1.x;
                vertices[count + 3].pnt.y = (trail[index].pos2.y - trail[index].pos1.y) * 0.25f + trail[index].pos1.y;
                vertices[count + 3].pnt.z = (trail[index].pos2.z - trail[index].pos1.z) * 0.25f + trail[index].pos1.z;
                if (prior < 0) {
                    vertices[count].diffuse = -prior;
                    vertices[count + 2].diffuse = 0;
                } else {
                    vertices[count].diffuse = prior + RGB_WHITE;
                    vertices[count + 2].diffuse = RGB_WHITE;
                }
                if (intensity < 0) {
                    vertices[count + 1].diffuse = -intensity;
                    vertices[count + 3].diffuse = 0;
                } else {
                    vertices[count + 1].diffuse = intensity + RGB_WHITE;
                    vertices[count + 3].diffuse = RGB_WHITE;
                }
                count += 4;
                vertices[count].pnt = trail[last].pos2;
                vertices[count + 1].pnt = trail[index].pos2;
                vertices[count + 2].pnt.x = (trail[last].pos1.x - trail[last].pos2.x) * 0.25f + trail[last].pos2.x;
                vertices[count + 2].pnt.y = (trail[last].pos1.y - trail[last].pos2.y) * 0.25f + trail[last].pos2.y;
                vertices[count + 2].pnt.z = (trail[last].pos1.z - trail[last].pos2.z) * 0.25f + trail[last].pos2.z;
                vertices[count + 3].pnt.x = (trail[index].pos1.x - trail[index].pos2.x) * 0.25f + trail[index].pos2.x;
                vertices[count + 3].pnt.y = (trail[index].pos1.y - trail[index].pos2.y) * 0.25f + trail[index].pos2.y;
                vertices[count + 3].pnt.z = (trail[index].pos1.z - trail[index].pos2.z) * 0.25f + trail[index].pos2.z;
                if (prior < 0) {
                    vertices[count].diffuse = TRAIL_EDGE_COLOUR - prior;
                    vertices[count + 2].diffuse = RGB_WHITE;
                } else {
                    vertices[count].diffuse = prior;
                    vertices[count + 2].diffuse = 0;
                }
                if (intensity < 0) {
                    vertices[count + 1].diffuse = RGB_WHITE - intensity;
                    vertices[count + 3].diffuse = RGB_WHITE;
                } else {
                    vertices[count + 1].diffuse = intensity;
                    vertices[count + 3].diffuse = 0;
                }
                count += 4;
                last = index;
            } else {
                last = index;
                intensity = 0;
                start = 1;
            }
        } else {
            last = -1;
        }
    }
    if (count) {
        LINK_MTL(rndrstream_fx, NuLightAddMat);
        BEGIN_DIRECT(rndrstream_fx, VIF_FLUSH);
        GIF_BEGIN(rndrstream_fx);
        *rndrstream_fx->ptr.u64++ = ALPHA_BLEND;
        *rndrstream_fx->ptr.u64++ = GS_ALPHA_1;
        GIF_END(rndrstream_fx);
        NuRndrSetLocalMtx(&numtx_identity, 2);
        NuRndrStreamSetViewMtxScissorClip(rndrstream_fx);
        NuRndrStreamSetLocalMtx(rndrstream_fx);
        NuRndrStreamFxMPG(1);
        NuRndrStreamQuad3dClip(vertices, count, NULL, rndrstream_fx);
        STREAM_END(rndrstream_fx);
    }
}

/* Orient the four corners of a footprint to the ground and age older entries. */
void NuRndrAddFootPrint(int angle, float width, float length, int alpha,
                        NUVEC *pos, NUVEC *normal, int tile, int colour)
{
    NUVEC4 corners[4];
    NUVEC angles;
    NUMTX m;
    float s = SIN16(angle), c = COS16(angle);
    int slot, i;

    corners[0].y = corners[1].y = corners[2].y = corners[3].y = 0.0f;
    corners[0].w = corners[1].w = corners[2].w = corners[3].w = 0.0f;
    corners[0].x = c * width + s * length;
    corners[0].z = -s * width + c * length;
    corners[1].x = c * (-width) + s * length;
    corners[1].z = -s * (-width) + c * length;
    corners[2].x = c * width + s * (-length);
    corners[2].z = -s * width + c * (-length);
    corners[3].x = c * (-width) + s * (-length);
    corners[3].z = -s * (-width) + c * (-length);
    GetSurfaceAngles(normal, &angles);
    NuMtxSetIdentity(&m);
    NuMtxRotateZ(&m, angles.z);
    NuMtxRotateX(&m, angles.x);
    NuVec4MtxTransformVU0(&corners[0], &corners[0], &m);
    NuVec4MtxTransformVU0(&corners[1], &corners[1], &m);
    NuVec4MtxTransformVU0(&corners[2], &corners[2], &m);
    NuVec4MtxTransformVU0(&corners[3], &corners[3], &m);
    slot = NuRndrFootFree & (MAX_FOOTPRINTS - 1);
    NuRndrFootData[slot].points[0].x = corners[0].x + pos->x;
    NuRndrFootData[slot].points[0].y = corners[0].y + pos->y;
    NuRndrFootData[slot].points[0].z = corners[0].z + pos->z;
    NuRndrFootData[slot].points[1].x = corners[1].x + pos->x;
    NuRndrFootData[slot].points[1].y = corners[1].y + pos->y;
    NuRndrFootData[slot].points[1].z = corners[1].z + pos->z;
    NuRndrFootData[slot].points[2].x = corners[2].x + pos->x;
    NuRndrFootData[slot].points[2].y = corners[2].y + pos->y;
    NuRndrFootData[slot].points[2].z = corners[2].z + pos->z;
    NuRndrFootData[slot].points[3].x = corners[3].x + pos->x;
    NuRndrFootData[slot].points[3].y = corners[3].y + pos->y;
    NuRndrFootData[slot].points[3].z = corners[3].z + pos->z;
    NuRndrFootData[slot].alpha = alpha;
    NuRndrFootData[slot].timer = FOOT_LIFE;
    NuRndrFootData[slot].uv = tile * 4;
    NuRndrFootData[slot].colour = colour;
    NuRndrFootFree++;
    for (i = NuRndrFootFree; i < NuRndrFootFree + 8; i++) {
        slot = i & (MAX_FOOTPRINTS - 1);
        if (NuRndrFootData[slot].timer >= FOOT_LIFE)
            NuRndrFootData[slot].timer = FOOT_LIFE - 1;
    }
}

/* Fade active footprints and stream them as textured quads. */
void NuRndrFootPrints(NUMTL *mtl, float *u, float *v)
{
    NUVTX_TC1 vertices[MAX_FX_VERTS];
    NUVTX_TC1 *out = vertices;
    int count = 0, colour, i;

    for (i = 0; i < MAX_FOOTPRINTS; i++) {
        if (NuRndrFootData[i].timer > 0) {
            if (testfootcol)
                NuRndrFootData[i].colour = testfootcol;
            if (NuRndrFootData[i].timer < FOOT_LIFE)
                NuRndrFootData[i].timer--;
            colour = ((NuRndrFootData[i].alpha * NuRndrFootData[i].timer >> 4) << 24) + NuRndrFootData[i].colour;
            out[0].pnt = NuRndrFootData[i].points[0];
            out[0].tc[0] = u[NuRndrFootData[i].uv];
            out[0].tc[1] = v[NuRndrFootData[i].uv];
            out[1].pnt = NuRndrFootData[i].points[1];
            out[1].tc[0] = u[NuRndrFootData[i].uv + 1];
            out[1].tc[1] = v[NuRndrFootData[i].uv + 1];
            out[2].pnt = NuRndrFootData[i].points[2];
            out[2].tc[0] = u[NuRndrFootData[i].uv + 2];
            out[2].tc[1] = v[NuRndrFootData[i].uv + 2];
            out[3].pnt = NuRndrFootData[i].points[3];
            out[3].tc[0] = u[NuRndrFootData[i].uv + 3];
            out[3].tc[1] = v[NuRndrFootData[i].uv + 3];
            out[0].diffuse = out[1].diffuse = out[2].diffuse = out[3].diffuse = colour;
            out += 4;
            count += 4;
        }
    }
    if (count) {
        LINK_MTL(rndrstream_fx, mtl);
        BEGIN_DIRECT(rndrstream_fx, VIF_FLUSH);
        GIF_BEGIN(rndrstream_fx);
        *rndrstream_fx->ptr.u64++ = ALPHA_BLEND;
        *rndrstream_fx->ptr.u64++ = GS_ALPHA_1;
        GIF_END(rndrstream_fx);
        NuRndrSetLocalMtx(&numtx_identity, 2);
        NuRndrStreamSetViewMtxScissorClip(rndrstream_fx);
        NuRndrStreamSetLocalMtx(rndrstream_fx);
        NuRndrStreamFxMPG(1);
        NuRndrStreamQuad3dClip(vertices, count, NULL, rndrstream_fx);
        STREAM_END(rndrstream_fx);
    }
}

/* Stream rotated ground shadow quads. */
int NuRndrStreamQuadShad(RNDRSTREAM *rs)
{
    NuGif draw, clip;
    NUMTX rotation;
    NUVEC corner[4], offset;
    int n, first = 0, i;
    int count = NuRndrShadowCnt * 4;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n &= VU_QUAD_COUNT_MASK;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            *rs->ptr.u32++ = NuRndrShadPolDat[k].shade << 24;
            *rs->ptr.u32++ = NuRndrShadPolDat[k].shade << 24;
            *rs->ptr.u32++ = NuRndrShadPolDat[k].shade << 24;
            *rs->ptr.u32++ = NuRndrShadPolDat[k].shade << 24;
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            NuMtxSetRotationY(&rotation, NuRndrShadPolDat[k].angleY);
            if (NuRndrShadPolDat[k].angleZ)
                NuMtxRotateZ(&rotation, NuRndrShadPolDat[k].angleZ);
            if (NuRndrShadPolDat[k].angleX)
                NuMtxRotateX(&rotation, NuRndrShadPolDat[k].angleX);
            offset.y = 0;
            offset.x = -NuRndrShadPolDat[k].radius;
            offset.z = -NuRndrShadPolDat[k].radius;
            NuVecMtxRotate(&corner[0], &offset, &rotation);
            offset.x = NuRndrShadPolDat[k].radius;
            offset.z = -NuRndrShadPolDat[k].radius;
            NuVecMtxRotate(&corner[1], &offset, &rotation);
            offset.x = -NuRndrShadPolDat[k].radius;
            offset.z = NuRndrShadPolDat[k].radius;
            NuVecMtxRotate(&corner[2], &offset, &rotation);
            offset.x = NuRndrShadPolDat[k].radius;
            offset.z = NuRndrShadPolDat[k].radius;
            NuVecMtxRotate(&corner[3], &offset, &rotation);
            *rs->ptr.f32++ = corner[0].x + NuRndrShadPolDat[k].pos.x;
            *rs->ptr.f32++ = corner[0].y + NuRndrShadPolDat[k].pos.y;
            *rs->ptr.f32++ = corner[0].z + NuRndrShadPolDat[k].pos.z;
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = 0;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = corner[1].x + NuRndrShadPolDat[k].pos.x;
            *rs->ptr.f32++ = corner[1].y + NuRndrShadPolDat[k].pos.y;
            *rs->ptr.f32++ = corner[1].z + NuRndrShadPolDat[k].pos.z;
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            *rs->ptr.u32++ = VU_TEXEL_ONE;
            *rs->ptr.u32++ = 0;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = corner[2].x + NuRndrShadPolDat[k].pos.x;
            *rs->ptr.f32++ = corner[2].y + NuRndrShadPolDat[k].pos.y;
            *rs->ptr.f32++ = corner[2].z + NuRndrShadPolDat[k].pos.z;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = VU_TEXEL_ONE;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = corner[3].x + NuRndrShadPolDat[k].pos.x;
            *rs->ptr.f32++ = corner[3].y + NuRndrShadPolDat[k].pos.y;
            *rs->ptr.f32++ = corner[3].z + NuRndrShadPolDat[k].pos.z;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = VU_TEXEL_ONE;
            *rs->ptr.u32++ = VU_TEXEL_ONE;
            rs->ptr.u32 += 2;
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_DRAW_QUADS);
        first += n;
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Expand live ripples and fade them in over the first quarter of their life. */
void NuRndrWaterRippleUpdate(int ticks)
{
    int i;
    float t;

    for (i = 0; i < MAX_RIPPLES; i++) {
        if (NuRndrWaterRipDat[i].timer) {
            NuRndrWaterRipDat[i].timer -= ticks;
            if (NuRndrWaterRipDat[i].timer <= 0) {
                NuRndrWaterRipDat[i].timer = 0;
            } else {
                t = (float)NuRndrWaterRipDat[i].timer / NuRndrWaterRipDat[i].duration;
                NuRndrWaterRipDat[i].radius = (NuRndrWaterRipDat[i].start - NuRndrWaterRipDat[i].end) * t +
                                              NuRndrWaterRipDat[i].end;
                if (t > 0.75f)
                    t = (1.0f - t) * 4.0f;
                else
                    t *= 4.0f / 3.0f;
                NuRndrWaterRipDat[i].current = ((int)((NuRndrWaterRipDat[i].colour >> 24) * t) << 24) +
                                               (NuRndrWaterRipDat[i].colour & RGB_WHITE);
            }
        }
    }
}

/* Stream the selected ripple quads with their atlas coordinates. */
int NuRndrStreamQuadWRip(RNDRSTREAM *rs, short *indices)
{
    NuGif draw, clip;
    int n, first, i;
    int count = NuRndrWaterRipCnt * 4;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_Cnt(rs->ptr.voidptr);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n &= VU_QUAD_COUNT_MASK;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            *rs->ptr.u32++ = NuRndrWaterRipDat[indices[k]].current;
            *rs->ptr.u32++ = NuRndrWaterRipDat[indices[k]].current;
            *rs->ptr.u32++ = NuRndrWaterRipDat[indices[k]].current;
            *rs->ptr.u32++ = NuRndrWaterRipDat[indices[k]].current;
        }
        *rs->ptr.u32++ = VIF_CYCLE_23;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 2 * n, VU_POSITIONS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.x - NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.y;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.z - NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            *rs->ptr.u32++ = RIPPLE_U0;
            *rs->ptr.u32++ = RIPPLE_V0;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.x + NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.y;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.z - NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            *rs->ptr.u32++ = RIPPLE_U1;
            *rs->ptr.u32++ = RIPPLE_V0;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.x - NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.y;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.z + NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = RIPPLE_U0;
            *rs->ptr.u32++ = RIPPLE_V1;
            rs->ptr.u32 += 2;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.x + NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.y;
            *rs->ptr.f32++ = NuRndrWaterRipDat[indices[k]].pos.z + NuRndrWaterRipDat[indices[k]].radius;
            *rs->ptr.u32++ = 0;
            *rs->ptr.u32++ = RIPPLE_U1;
            *rs->ptr.u32++ = RIPPLE_V1;
            rs->ptr.u32 += 2;
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_DRAW_QUADS);
        first += n;
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Collect active ripples passing the point test and draw them together. */
void NuRndrWaterRip(NUMTL *mtl)
{
    short indices[MAX_RIPPLES];
    int i;
    RNDRSTREAM *rs;

    NuRndrWaterRipCnt = 0;
    for (i = 0; i < MAX_RIPPLES; i++) {
        if (NuRndrWaterRipDat[i].timer && !NuCameraClipTestPoints(&NuRndrWaterRipDat[i].pos, 1, NULL)) {
            indices[NuRndrWaterRipCnt] = i;
            NuRndrWaterRipCnt++;
        }
    }
    if (NuRndrWaterRipCnt) {
        rs = rndrstream_fx;
        NuRndrStreamLink(rs);
        NuRndrStreamSetMisc(rs);
        NuRndrStreamAddMtl(rs, mtl);
        NuRndrSetLocalMtx(&numtx_identity, 2);
        NuRndrStreamSetViewMtxScissorClip(rs);
        NuRndrStreamSetLocalMtx(rs);
        NuRndrStreamFxMPG(1);
        NuRndrStreamQuadWRip(rs, indices);
        NuRndrStreamFxMPG(0);
        rndrstream_free.voidptr = vpDmaTag_Next(rs->ptr.voidptr, NULL);
    }
}

/* Stream shaded quads with a colour for each edge. */
int NuRndrStreamShadedData(RNDRSTREAM *rs)
{
    NuGif draw, clip;
    int first, n, i;
    int count = NuRndrShadedCnt * 4;

    draw.value[0] = GIF_TRIANGLE_TAG;
    draw.value[1] = GIF_TRIANGLE_REGS;
    clip.value[0] = GIF_CLIP_TAG;
    clip.value[1] = GIF_TRIANGLE_REGS;
    rs->ptr.voidptr = vpDmaTag_CntEx(rs->ptr.voidptr, VIF_FLUSHA, 0);
    rs->ptr.dmatag[-1].mark = DMA_MARK_QUAD;
    first = 0;
    *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_OT_CLIP);
    GIF_COPY(rs->ptr, clip);
    while (count) {
        n = MIN(count, VU_MAX_VERTS);
        n &= VU_QUAD_COUNT_MASK;
        draw.tag.NLOOP = n;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, 1, VU_BASE | VU_OT_TAG);
        GIF_COPY(rs->ptr, draw);
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_16, 1, VU_BASE | 2);
        *rs->ptr.u16++ = n * 3;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u16++ = 0;
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_8, n, VU_COLOURS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            *rs->ptr.u32++ = ShadedPol[k].colour0;
            *rs->ptr.u32++ = ShadedPol[k].colour0;
            *rs->ptr.u32++ = ShadedPol[k].colour1;
            *rs->ptr.u32++ = ShadedPol[k].colour1;
        }
        *rs->ptr.u32++ = VIF_CYCLE_13;
        *rs->ptr.u32++ = VIF_UNPACK(VIF_V4_32, n, VU_POSITIONS);
        for (i = 0; i < n; i += 4) {
            int k = (first + i) >> 2;
            PUT_VEC3(rs->ptr, ShadedPol[k].points[0]);
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            PUT_VEC3(rs->ptr, ShadedPol[k].points[1]);
            *rs->ptr.u32++ = VU_SKIP_VERTEX;
            PUT_VEC3(rs->ptr, ShadedPol[k].points[2]);
            *rs->ptr.u32++ = 0;
            PUT_VEC3(rs->ptr, ShadedPol[k].points[3]);
            *rs->ptr.u32++ = 0;
        }
        *rs->ptr.u32++ = VIF_CYCLE_1;
        *rs->ptr.u32++ = VIF_MSCAL(VU_DRAW_QUADS);
        first += n;
        count -= n;
    }
    rs->ptr.voidptr = vpDmaTag_Close(rs->ptr.voidptr);
    return 1;
}

/* Draw the shaded quads, optionally replaying the preceding batch. */
void NuRndrDrawShadedPols(int replay)
{
    if (replay)
        NuRndrShadedCnt = NuRndrOldShadedCnt;
    if (!NuRndrShadedCnt) {
        NuRndrOldShadedCnt = 0;
        return;
    }
    NuRndrStreamLink(rndrstream_fx);
    NuRndrStreamSetMisc(rndrstream_fx);
    NuRndrStreamAddMtl(rndrstream_fx, NuLightAddMat);
    NuRndrSetLocalMtx(&numtx_identity, 2);
    NuRndrStreamSetViewMtxScissorClip(rndrstream_fx);
    NuRndrStreamSetLocalMtx(rndrstream_fx);
    NuRndrStreamFxMPG(1);
    NuRndrStreamShadedData(rndrstream_fx);
    NuRndrStreamFxMPG(0);
    rndrstream_free.voidptr = vpDmaTag_Next(rndrstream_fx->ptr.voidptr, NULL);
    NuRndrOldShadedCnt = NuRndrShadedCnt;
    NuRndrShadedCnt = 0;
}

/* Calculate successive ring heights. This build emits no sphere vertices. */
void NuRndrSphere(float radius)
{
    int i, angle;
    float r0, r1;
    for (i = 0; i < 8; i++) {
        if (i < 4)
            r0 = SIN16(i * (NU_TURN / 16)) * radius;
        else
            r0 = SIN16((8 - i) * (NU_TURN / 16)) * radius;
        if (i < 3)
            r1 = SIN16((i + 1) * (NU_TURN / 16)) * radius;
        else
            r1 = SIN16((7 - i) * (NU_TURN / 16)) * radius;
        NuFsqrt(radius * radius - r0 * r0);
        NuFsqrt(radius * radius - r1 * r1);
        for (angle = 0; angle < NU_TURN; angle += NU_TURN / 32) {
            /* The original traverses each longitude without drawing. */
        }
    }
}

/* Create a screen-sized render texture and its copy material once. */
int NuRndrCopyScreenInit(void)
{
    NUTEX tex;
    int width;

    if (screen_copy_mtls)
        return screen_copy_tex;
    width = NuPower2(PS2_REZ_W);
    screen_copy_u = (PS2_REZ_W - 1.0f) / width;
    width = NuPower2(PS2_REZ_H);
    screen_copy_v = (PS2_REZ_H - 1.0f) / width;
    tex.type = NUTEX_RTT24;
    tex.width = PS2_REZ_W;
    tex.height = PS2_REZ_H;
    screen_copy_tex = NuTexCreate(&tex);
    screen_copy_mtl = NuMtlCreate(1);
    screen_copy_mtl->attrib.cull = 2;
    screen_copy_mtl->attrib.zmode = 3;
    screen_copy_mtl->attrib.filter = 0;
    screen_copy_mtl->attrib.lighting = 2;
    screen_copy_mtl->attrib.colour = 1;
    screen_copy_mtl->diffuse.b = screen_copy_mtl->diffuse.g = screen_copy_mtl->diffuse.r = 1.0f;
    screen_copy_mtl->alpha = 0.999f;
    screen_copy_mtl->attrib.alpha = 0;
    screen_copy_mtl->tid = DISPLAY_TARGET;
    NuMtlUpdate(screen_copy_mtl);
    screen_copy_mtls = 1;
    return screen_copy_tex;
}

/* Copy the display into reserved texture memory and restore the render target. */
void NuRndrCopyScreen(RNDRSTREAM *rs)
{
    int target;

    if (!screen_copied && screen_copy_mtls) {
        target = nurndr_curr_rt;
        NuRndrSetRTarget(rs, screen_copy_tex);
        NuTexAssignAddr(screen_copy_tex, NuTexReserve(NuTexGetReqSize(screen_copy_tex, 0)));
        NuRndrSetXYOffset(GS_XOFF, GS_YOFF);
        NuRndrStreamSetMisc(rs);
        NuRndrStreamAddMtl(rs, screen_copy_mtl);
        NuRndrRectUVStream(rs, 0, 0, PS2_REZ_W << 4, PS2_REZ_H << 4,
                           0.0f, 0.0f, screen_copy_u, screen_copy_v, GS_WHITE, 0);
        NuRndrSetXYOffset(GS_XOFF, GS_YOFF + nurndr_curr_ho);
        NuRndrSetRTarget(rs, target);
        screen_copied = 1;
    }
}

/* Queue a group of shadow cylinders with their transform. */
void NuRndrAddShadowCylinder(NUCYLINDER *cylinders, NUMTX *mtx, int count)
{
    if (shadstorecnt < MAX_CASTERS) {
        shadstore[shadstorecnt].mtx = *mtx;
        shadstore[shadstorecnt].ncylinders = count;
        shadstore[shadstorecnt].cylinders = cylinders;
        shadstore[shadstorecnt].nellipsoids = 0;
        shadstore[shadstorecnt].ellipsoids = NULL;
        shadstore[shadstorecnt].nmeshes = 0;
        shadstore[shadstorecnt].meshes = NULL;
        shadstorecnt++;
    }
}

/* Queue a group of shadow ellipsoids with their transform. */
void NuRndrAddShadowEllips(NUELLIPSOID *ellipsoids, NUMTX *mtx, int count)
{
    if (shadstorecnt < MAX_CASTERS) {
        shadstore[shadstorecnt].mtx = *mtx;
        shadstore[shadstorecnt].nellipsoids = count;
        shadstore[shadstorecnt].ellipsoids = ellipsoids;
        shadstore[shadstorecnt].ncylinders = 0;
        shadstore[shadstorecnt].cylinders = NULL;
        shadstore[shadstorecnt].nmeshes = 0;
        shadstore[shadstorecnt].meshes = NULL;
        shadstorecnt++;
    }
}

/* Queue a group of shadow meshes with their transform. */
void NuRndrAddShadowMesh(NUSHADOWMESH *meshes, NUMTX *mtx, int count)
{
    if (shadstorecnt < MAX_CASTERS) {
        shadstore[shadstorecnt].mtx = *mtx;
        shadstore[shadstorecnt].nmeshes = count;
        shadstore[shadstorecnt].meshes = meshes;
        shadstore[shadstorecnt].ncylinders = 0;
        shadstore[shadstorecnt].cylinders = NULL;
        shadstore[shadstorecnt].nellipsoids = 0;
        shadstore[shadstorecnt].ellipsoids = NULL;
        shadstorecnt++;
    }
}

/* Reserve a DMA return packet with room for the given number of weights. */
DEFORMERWEIGHTSARRAY *NuRndrCreateBlendShapeDeformerWeightsArray(int count)
{
    unsigned int *p;
    DEFORMERWEIGHTSARRAY *packet = NuRndrStreamAlloc((count + 10U) >> 2);
    if (packet) {
        p = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_CYCLE_1);
        *p++ = VIF_UNPACK(VIF_S32, count + 1, VU_WEIGHTS);
        *p++ = count;
        vpDmaTag_Close(p + count);
    }
    return packet;
}

/* Evaluate the default pose and draw the requested layers. */
int NuHGobjRndr(NUHGOBJ *object, NUMTX *place, int n, short *layers)
{
    static NUMTX mtx_array[MAX_JOINTS];
    NuHGobjEval(object, 0, NULL, mtx_array);
    return NuHGobjRndrMtxDwa(object, place, n, layers, mtx_array, NULL);
}

/* Render an evaluated hierarchy without blend weights. */
int NuHGobjRndrMtx(NUHGOBJ *object, NUMTX *place, int n, short *layers, NUMTX *matrices)
{
    return NuHGobjRndrMtxDwa(object, place, n, layers, matrices, NULL);
}

/* Initialise stream storage, fonts, sorting and shadow geometry. */
void NuRndrInitEx(int size)
{
    static NUVEC light = { 0.0f, -0.75f, -0.75f };
    int i;

    NuRndrStreamInit(size);
    NuFntInit();
    NuMtxSetIdentity(&rndr_node_offset);
    NuRndrDeformerWeightsArrayInit();
    NuRndrOTInit(OT_BUCKETS, OT_DEFAULT_ITEMS);
    NRCylCapData = NuRndrCylCapMakeData();
    NRCylData = NuRndrCylMakeData();
    NuRndrShadowDirCol(&light, SHADOW_DEFAULT_COLOUR, 4.0f, 6.0f);
    NuRndrShadowCnt = 0;
    for (i = MAX_RIPPLES - 1; i >= 0; i--)
        NuRndrWaterRipDat[i].timer = 0;
}

/* Use the default one-megabyte render stream. */
void NuRndrInit(void)
{
    NuRndrInitEx(RNDR_DEFAULT_BYTES);
}

/* This build performs no renderer shutdown here. */
void NuRndrClose(void)
{
}

/* Begin rendering with the default depth buffer. */
int NuRndrBeginScene(int target)
{
    return NuRndrBeginSceneEx(target, DEFAULT_DEPTH, target == DISPLAY_TARGET);
}

/* Swap display and stream buffers and update the per-frame statistics. */
int NuRndrSwapScreen(int wait)
{
    int result;

    NuPs2DisableAutoScreenSwap();
    if (wait == SWAP_NOW)
        result = NuPs2ScreenSwap(0);
    else
        result = NuPs2ScreenSwap(1);
    NuRndrVu1Draw();
    if (debug_flush_vram) {
        debug_flush_vram = 0;
        NuPs2FlushVRam(255, 0, 255);
    }
    NuRndrSwapStreamBuffers();
    if (nutex_total_xfer_this_frame > nutex_peak_xfer_per_frame)
        nutex_peak_xfer_per_frame = nutex_total_xfer_this_frame;
    nutex_total_xfer_this_frame = 0;
    nurndr_tritot_this_frame = 0;
    if (!global_frame_count_paused)
        global_frame_count++;
    return result;
}

/* Set the global material. */
void NuRndrGlobalMtl(NUMTL *mtl)
{
    globalmtl = mtl;
}

/* This build ignores this fog setting (signature is a guess). */
void NuRndrFogColour(int colour)
{
}

/* This build ignores this fog setting (signature is a guess). */
void NuRndrFogDistance(float nearDist, float farDist)
{
}

/* This build ignores this fog setting (signature is a guess). */
void NuRndrFogMode(int mode)
{
}

/* Report that starfields are unsupported. */
void NuRndrStarfield(NUSTARFIELD *stars)
{
    NuErrorProlog(RNDR_FILE, 2020)("unsupported guff");
}

/* Open a burst using the built-in instance arrays. */
int NuRndrBurstObjBegin(NUGOBJ *obj, nurndrburst_fn *callback)
{
    return OpenDefaultBurst(obj, callback);
}

/* Bind the object and caller's instance buffers to the burst stream. */
int NuRndrBurstObjBeginEx(NUGOBJ *obj, nurndrburst_fn *callback, NUMTX *matrices, int *outcodes)
{
    return OpenBurst(obj, callback, matrices, outcodes);
}

/* Expand a rectangle to four transformed vertices. */
void NuRndrRect(NURECT *rect)
{
    NUVTX_TLTC1 v[4];

    v[0].pnt.x = rect->x;
    v[0].pnt.y = rect->y;
    v[0].pnt.z = CLEAR_Z_MAX;
    if (rect->depth > 1.0f)
        v[0].rhw = 1.0f / rect->depth;
    else
        v[0].rhw = 1.0f;
    if (rect->mtl && rect->mtl->tid)
        v[0].diffuse = GS_WHITE;
    else
        v[0].diffuse = -1;
    v[0].tc[0] = rect->uvtl[0];
    v[0].tc[1] = rect->uvtl[1];
    v[1] = v[0];
    v[1].pnt.x += rect->w;
    v[1].tc[0] = rect->uvbr[0];
    v[2] = v[0];
    v[2].pnt.y += rect->h;
    v[2].tc[1] = rect->uvbr[1];
    v[3] = v[2];
    v[3].pnt.x = v[1].pnt.x;
    v[3].tc[0] = rect->uvbr[0];
    NuRndrQuad2d(v, rect->mtl);
}

/* This build ignores this debug line request (signature is a guess). */
void NuRndrLine3dDbg(NUVTX_TC1 *v)
{
}

/* This build ignores this debug line request (signature is a guess). */
void NuRndrLine2dDbg(NUVTX_TLTC1 *v)
{
}

/* Queue a coloured line for the 3D debug pass. */
void NuRndr3dLine(float x0, float y0, float z0, float x1, float y1, float z1, int colour)
{
    if (LineCnt3dDbg < MAX_LINES) {
        line3dbbuf[LineCnt3dDbg].from.x = x0;
        line3dbbuf[LineCnt3dDbg].from.y = y0;
        line3dbbuf[LineCnt3dDbg].from.z = z0;
        line3dbbuf[LineCnt3dDbg].to.x = x1;
        line3dbbuf[LineCnt3dDbg].to.y = y1;
        line3dbbuf[LineCnt3dDbg].to.z = z1;
        line3dbbuf[LineCnt3dDbg].colour = colour;
        LineCnt3dDbg++;
    }
}

/* Submit triangles to the material's clipped stream. */
int NuRndrTri3dClip(NUVTX_TC1 *v, int count, NUMTX *mtx, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl3d;
    return NuRndrStreamTri3dClip(v, count, mtx, &mtl->rs);
}

/* Submit a strip to the material's clipped stream. */
int NuRndrTriStrip3dClip(NUVTX_TC1 *v, int count, NUMTX *mtx, NUMTL *mtl)
{
    if (!mtl)
        mtl = numtl_defaultmtl3d;
    return NuRndrStreamTriStrip3dClip(v, count, mtx, &mtl->rs);
}

/* The 3D quad entry point always reports success in this build. */
int NuRndrQuad3d(NUVTX_TC1 *v, NUMTL *mtl)
{
    return 1;
}

/* Draw the three axes through a point. */
void NuRndrCrossHair(NUVEC *pos, float size)
{
    NUVEC p = *pos;
    NUVTX_TC1 v[2];

    v[1].diffuse = v[0].diffuse = -1;
    v[0].pnt.x = p.x - size;
    v[0].pnt.y = p.y;
    v[0].pnt.z = p.z;
    v[1].pnt.x = p.x + size;
    v[1].pnt.y = p.y;
    v[1].pnt.z = p.z;
    NuRndrLine3d(v, NULL, NULL);
    v[0].pnt.x = p.x;
    v[0].pnt.y = p.y - size;
    v[0].pnt.z = p.z;
    v[1].pnt.x = p.x;
    v[1].pnt.y = p.y + size;
    v[1].pnt.z = p.z;
    NuRndrLine3d(v, NULL, NULL);
    v[0].pnt.x = p.x;
    v[0].pnt.y = p.y;
    v[0].pnt.z = p.z - size;
    v[1].pnt.x = p.x;
    v[1].pnt.y = p.y;
    v[1].pnt.z = p.z + size;
    NuRndrLine3d(v, NULL, NULL);
}

/* Enable or disable the shadow pass. */
void NuRndrShadowOnOff(int enabled)
{
    nurndr_shadowson = enabled;
}

/* Emit a register-list sprite inside an existing packet. */
void NuRndrRectUV3diNS(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, int z)
{
    x += TARGET_X;
    y += TARGET_Y;
    *rndrstream_3d->ptr.u64++ = GS_SPRITE;
    *rndrstream_3d->ptr.u32++ = colour;
    *rndrstream_3d->ptr.f32++ = 1.0f;
    *rndrstream_3d->ptr.f32++ = u0;
    *rndrstream_3d->ptr.f32++ = v0;
    *rndrstream_3d->ptr.u16++ = x;
    *rndrstream_3d->ptr.u16++ = y;
    *rndrstream_3d->ptr.u32++ = z;
    *rndrstream_3d->ptr.f32++ = u1;
    *rndrstream_3d->ptr.f32++ = v1;
    *rndrstream_3d->ptr.u16++ = x + w;
    *rndrstream_3d->ptr.u16++ = y + h;
    *rndrstream_3d->ptr.u32++ = z;
}

/* Store light direction and fade limits, halving RGB and doubling alpha. */
void NuRndrShadowDirCol(NUVEC *light, unsigned colour, float fade, float farFade)
{
    SetShadowLight(light, colour, fade, farFade);
}

/* Set the water surface height and tint. */
void NuRndrWaterLevelTint(float level, int tint)
{
    NuRndrWaterLevel = level;
    NuRndrWaterTint = tint;
}

/* Test the shadow footprint against the camera before queuing it. */
void NuRndrAddShadow(NUVEC *pos, float radius, int shade, int ax, int ay, int az)
{
    NUVEC min, max;

    min.x = pos->x - radius;
    min.y = pos->y;
    min.z = pos->z - radius;
    max.x = pos->x + radius;
    max.y = pos->y;
    max.z = pos->z + radius;
    if (!NuCameraClipTestExtents(&min, &max, NULL) && NuRndrShadowCnt < MAX_SHADOWS) {
        pos->y += SURFACE_BIAS;
        NuRndrShadPolDat[NuRndrShadowCnt].pos = *pos;
        NuRndrShadPolDat[NuRndrShadowCnt].radius = radius;
        NuRndrShadPolDat[NuRndrShadowCnt].shade = shade;
        NuRndrShadPolDat[NuRndrShadowCnt].angleX = ax;
        NuRndrShadPolDat[NuRndrShadowCnt].angleY = ay;
        NuRndrShadPolDat[NuRndrShadowCnt].angleZ = az;
        NuRndrShadowCnt++;
    }
}

/* Start a ripple in the first free slot. */
void NuRndrAddWaterRipple(NUVEC *pos, float start, float end, int duration, unsigned colour)
{
    int i;

    for (i = 0; i < MAX_RIPPLES; i++) {
        if (!NuRndrWaterRipDat[i].timer) {
            pos->y += SURFACE_BIAS;
            NuRndrWaterRipDat[i].pos = *pos;
            NuRndrWaterRipDat[i].start = start;
            NuRndrWaterRipDat[i].radius = start;
            NuRndrWaterRipDat[i].end = end;
            NuRndrWaterRipDat[i].colour = colour;
            NuRndrWaterRipDat[i].current = 0;
            NuRndrWaterRipDat[i].duration = NuRndrWaterRipDat[i].timer = duration;
            return;
        }
    }
}

/* Queue a four-point polygon with two colours. */
void NuRndrAddShadedPol(NUVEC *points, int colour0, int colour1)
{
    if (NuRndrShadedCnt < MAX_SHADED) {
        ShadedPol[NuRndrShadedCnt].points[0] = points[0];
        ShadedPol[NuRndrShadedCnt].points[1] = points[1];
        ShadedPol[NuRndrShadedCnt].points[2] = points[2];
        ShadedPol[NuRndrShadedCnt].points[3] = points[3];
        ShadedPol[NuRndrShadedCnt].colour0 = colour0;
        ShadedPol[NuRndrShadedCnt].colour1 = colour1;
        NuRndrShadedCnt++;
    }
}

/* Clear the stencil spline list and all footprint lifetimes. */
void NuRndrInitWorld(void)
{
    int i;
    NuRndrShadMaskCount = 0;
    for (i = MAX_FOOTPRINTS - 1; i >= 0; i--)
        NuRndrFootData[i].timer = 0;
}

/* Read the renderer frame count. */
int NuRndrGlobalFrameCount(void)
{
    return global_frame_count;
}

/* Control whether screen swaps advance the frame count. */
void NuRndrGlobalFrameCountPause(int paused)
{
    global_frame_count_paused = paused;
}

/* Return the screen copy texture ID. */
int NuRndrCopyScreenTex(void)
{
    return screen_copy_tex;
}

/* Release the temporary screen copy reservation. */
void NuRndrCopyScreenFree(void)
{
    if (screen_copied) {
        NuTexUnReserve();
        screen_copied = 0;
    }
}

/* Destroy the screen copy material and render texture. */
void NuRndrCopyScreenTerminate(void)
{
    if (screen_copy_mtl) {
        NuMtlDestroy(screen_copy_mtl);
        screen_copy_mtl = NULL;
    }
    if (screen_copy_tex != -1) {
        NuTexDestroy(screen_copy_tex);
        screen_copy_tex = -1;
    }
    screen_copy_mtls = 0;
}

/* Transform a random point on the cylinder side into world space. */
void NuRndrCalcRandCylinderPos(NUVEC4 *out, NUMTX *mtx, NUELLIPSOID *shape)
{
    NUVEC v;
    float scale;

    v.x = (NuWindRand() - WIND_RAND_MID) / (float)WIND_RAND_MID;
    v.y = NuWindRand() - WIND_RAND_MID;
    v.z = NuWindRand() - WIND_RAND_MID;
    scale = 1.0f / NuFsqrt(v.y * v.y + v.z * v.z);
    v.y *= scale;
    v.z *= scale;
    out->x = shape->y_axis.x * v.x + shape->x_axis.x * v.y + shape->z_axis.x * v.z + shape->centre.x;
    out->y = shape->y_axis.y * v.x + shape->x_axis.y * v.y + shape->z_axis.y * v.z + shape->centre.y;
    out->z = shape->y_axis.z * v.x + shape->x_axis.z * v.y + shape->z_axis.z * v.z + shape->centre.z;
    out->w = 1.0f;
    NuVec4MtxTransformVU0(out, out, mtx);
}

/* Append stencil splines from this scene to the shadow mask list. */
void NuRndrSplineSearch(NUGSCENE *scene)
{
    NuRndrShadMaskCount += NuSplineFindAllSub(scene, "stencil", NuRndrShadMasks + NuRndrShadMaskCount,
                                              MAX_MASKS - NuRndrShadMaskCount);
}

/* Return the active frame descriptor. */
sceGsFrame *NuRndrGetFrame(void)
{
    return &cur_rt;
}

/* Expose the active frame as a GS register. */
sceGsFrame *NuRndrGetGsFrame(void)
{
    return &cur_rt;
}

/* Build the VU packet for a single channel. */
void *NuRndrFxBlueOrGreenData(int code, FxBlueOrGreenData *data)
{
    VARIPTR p;
    NuGif header;
    void *packet = NuRndrStreamAlloc(16);

    p.voidptr = vpDmaTag_RetEx(packet, VIF_FLUSHA, VIF_UNPACK(VIF_V4_32, 4, VU_BASE));
    header.value[0] = FX_TAG_COLOUR;
    *p.u32++ = header.words[0];
    *p.u32++ = header.words[1];
    *p.u32++ = GS_RGBAQ;
    *p.u32++ = 0;
    header.value[0] = FX_TAG_ST;
    *p.u32++ = header.words[0];
    *p.u32++ = header.words[1];
    *p.u32++ = FX_ST_REGS;
    *p.u32++ = 0;
    *p.f32++ = data->x;
    *p.f32++ = data->y;
    *p.f32++ = data->w;
    *p.f32++ = data->h;
    *p.f32++ = data->xoff;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = 0;
    *p.u32++ = VIF_MSCAL(code);
    *p.u32++ = VIF_FLUSHA;
    vpDmaTag_Close(p.voidptr);
    return packet;
}

/* Release both ordering table allocations. */
void NuRndrOTClose(void)
{
    if (ot_initialised) {
        ot_initialised = 0;
        if (otitembuff)
            NuMemFreeFn(otitembuff, RNDR_FILE, 4168);
        if (otitem)
            NuMemFreeFn(otitem, RNDR_FILE, 4170);
        otitembuff = NULL;
        otitem = NULL;
    }
}

/* Insert an item at the head of its depth bucket. */
void NuRndrOTInsertItem(NUOTITEM *item)
{
    LinkDepthItem(item);
}

/* Clear the triangle buckets and reset the upper depth bound. */
void OTTriInit(void)
{
    ResetTriBuckets();
}

/* Insert a triangle into a clamped bucket if the node pool has room. */
int OTTriInsert(NUVUTRI *tri, float z)
{
    return LinkDepthTri(tri, z);
}

/* Compute the signed facing of a triangle relative to the global camera. */
float GlobalCam3DNClip(NUVEC *a, NUVEC *b, NUVEC *c)
{
    NUVEC normal;
    NuVecCrossRel(&normal, a, b, c);
    return (a->x - global_camera.mtx._30) * normal.x +
           (a->y - global_camera.mtx._31) * normal.y +
           (a->z - global_camera.mtx._32) * normal.z;
}

/* Resolve a direction into pitch and yaw. */
void DeRotateVectorAngles(NUVEC *v, float *pitch, float *yaw)
{
    GetLightAngles(v, pitch, yaw);
}

/* Rotate a cylinder point about X and then Y. */
void RotateCyl(NUVEC *v, float pitch, float yaw)
{
    RotateCylinderPoint(v, pitch, yaw);
}

/* Determine the X and Z rotations of a direction from the Y axis. */
void NuRndrAnglesZX(NUVEC *v, NUVEC *angles)
{
    GetSurfaceAngles(v, angles);
}
