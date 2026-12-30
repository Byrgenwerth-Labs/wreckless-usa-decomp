#include "numtlstate.h"
#include "nustream.h"

#define MTL_FILE "..\\nu2.ps2\\nu3d\\numtl.c"
#define MTL_ALPHA_MASK 0xff000000
#define MTL_SORT_KEY(mtl) (((mtl)->sort_pri << 16) + MAX((mtl)->tid, 0))

static int NuMtlReadEventDefault(void);
static void NuMtlInsert(NUMTL *mtl, int plane);

static int initialised = 0;
static int numtl_renderplane = 0;
static NUMTL *mtl_store = NULL;
static int mtl_allocix = 0;
static int mtl_allocmax = 0;

int numtl_lighting_disabled = 0;
int numtl_force_colour = 0;
int numtl_force_mtlsize = 0;
int numtl_force_lit = 0;
int numtl_force_mipmap = 0;
int global_default_normalmap_tid = MTL_NO_TEXTURE;
int numtl_sortpri_pre_glass = 0x400;
int numtl_sortpri_glass = 0x40f;
int numtl_sortpri_environment = 0x600;
int numtl_sortpri_bump_map = 0x680;
int numtl_sortpri_fur = 0x680;
int numtl_sortpri_water_refraction = 0x700;
int numtl_sortpri_water_specular = 0x780;
int numtl_sortpri_specular = 0x800;
int nurenderplane_water = 8;
NUMTLREADEVENTFN *NuMtlReadEvent = NuMtlReadEventDefault;
static int iiiii = 0;

static NUMTL *smlist[NU_RENDER_PLANES];
static float smtime[NU_RENDER_PLANES];
static unsigned char render_plane_order[NU_RENDER_PLANES];
static unsigned char render_plane_ix[NU_RENDER_PLANES];
static NURPCBINFO *rpcb_begin[NU_RENDER_PLANES];
static NURPCBINFO *rpcb_end[NU_RENDER_PLANES];
static NUMTLPRICBINFO *numtlpricbinfolist[NU_RENDER_PLANES];

/* Build a returning DMA chain with GS state, diffuse colour and VU attributes. */
static int CreateStateBlock(NUMTL *mtl, int keep)
{
    VARIPTR ptr;
    int texture, blend, test, fail;
    int ztest, zmask, shade, uv;
    u_long alpha;

    ptr.u64 = mtl->sbdata;
    fail = mtl->attrib.afail;
    test = mtl->attrib.atst;
    blend = mtl->attrib.alpha != 0;
    texture = mtl->tid != 0;

    switch (mtl->attrib.alpha) {
    default:
    case MTL_ALPHA_BLEND: alpha = NU_MTL_ALPHA(0, 1, 0, 1); break;
    case MTL_ALPHA_ADD: alpha = NU_MTL_ALPHA(0, 2, 0, 1); break;
    case MTL_ALPHA_SUB: alpha = NU_MTL_ALPHA(2, 0, 0, 1); break;
    case MTL_ALPHA_ADD_DST: alpha = NU_MTL_ALPHA(1, 2, 0, 1); break;
    case MTL_ALPHA_FADE_DST: alpha = NU_MTL_ALPHA(2, 1, 0, 1); break;
    case MTL_ALPHA_SCALE_DST: alpha = NU_MTL_ALPHA(1, 2, 0, 2); break;
    case MTL_ALPHA_SCALE_SRC: alpha = NU_MTL_ALPHA(0, 2, 0, 2); break;
    case MTL_ALPHA_COPY_SRC: alpha = NU_MTL_ALPHA(2, 2, 0, 0); break;
    }

    switch (mtl->attrib.zmode) {
    default:
    case PS2_ZMODE_CMPUPD:
        ztest = NU_GS_Z_GEQUAL;
        zmask = 0;
        break;
    case PS2_ZMODE_CMP:
        ztest = NU_GS_Z_GEQUAL;
        zmask = 1;
        break;
    case PS2_ZMODE_UPD:
        ztest = NU_GS_Z_ALWAYS;
        zmask = 0;
        break;
    case PS2_ZMODE_DISABLED:
        ztest = NU_GS_Z_ALWAYS;
        zmask = 1;
        break;
    }

    ptr = vpDmaTag_RetEx(ptr.voidptr, NU_MTL_VIF_FLUSHE, NU_VIF_DIRECT);
    ptr.dmatag[-1].mark = PS2_DMA_MARK_MTL;
    uv = mtl->attrib.uvmode;
    shade = mtl->attrib.shade;
    ptr = vtBeginDirect(ptr.viftag - 1, 0);
    ptr = gsBeginGifPacket(ptr.voidptr, 0, 1, 0, 0, 0, 1, NU_GIF_AD);
    *ptr.u64++ = NU_MTL_PRMODE(shade, texture, blend, uv);
    *ptr.u64++ = NU_GS_PRMODE;
    *ptr.u64++ = alpha;
    *ptr.u64++ = NU_GS_ALPHA_1 + mtl->context;
    *ptr.u64++ = NU_MTL_ZBUF(ps2video_display_cfg.draw01.zbuf1.ZBP,
                            ps2video_display_cfg.draw01.zbuf1.PSM, zmask);
    *ptr.u64++ = NU_GS_ZBUF_1 + mtl->context;
    *ptr.u64++ = NU_MTL_TEST(blend, test, mtl->attrib.aref, fail,
                            mtl->attrib.date, mtl->attrib.datm, 1, ztest);
    *ptr.u64++ = NU_GS_TEST_1 + mtl->context;
    if (mtl->tid)
        ptr = NuTexWriteMaterialSettings(ptr, mtl);
    ptr = gsCloseGifPacket(ptr.voidptr);
    ptr = vtCloseDirect(ptr.voidptr);

    *ptr.viftag++ = NU_MTL_VIF_STCYCL_1_1;
    *ptr.viftag++ = NU_VIF_V4_32(3, NU_MTL_VU_BASE);
    *ptr.f32++ = mtl->diffuse.r * NU_MTL_COLOUR_SCALE;
    *ptr.f32++ = mtl->diffuse.g * NU_MTL_COLOUR_SCALE;
    *ptr.f32++ = mtl->diffuse.b * NU_MTL_COLOUR_SCALE;
    *ptr.f32++ = mtl->alpha * NU_MTL_COLOUR_SCALE;

    mtl->vuattr = ptr;
    if (keep) {
        ptr.u32 += NU_MTL_ATTR_WORDS;
    } else {
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.f32++ = 0.0f;
        *ptr.viftag++ = NU_MTL_VIF_STROW;
        *ptr.u32++ = 0;
        *ptr.u32++ = 0;
        *ptr.u32++ = 0;
        *ptr.u32++ = 0;
    }
    vpDmaTag_Close(ptr.voidptr);
    return 1;
}

/* Update both VU representations of a texture coordinate. */
#define MTL_SET_UV(mtl, axis, value) \
    (mtl)->vuattr.f32[axis] = (value); \
    (mtl)->vuattr.s32[MTL_UV_FIXED_BASE + (axis)] = (int)((value) * MTL_UV_SCALE)

/* Advance texture animation on the selected render planes. */
void NuMtlAnimate(float time, int planeMask)
{
    int plane = 0;
    NUMTL *mtl;
    float elapsed, offset;

    planeMask &= MTL_PLANE_MASK;
    while (planeMask) {
        if (planeMask & 1) {
            smtime[plane] += time;
            elapsed = smtime[plane];
            for (mtl = smlist[plane]; mtl; mtl = mtl->snext) {
                switch (mtl->uanmmode) {
                case MTL_UV_OFF:
                    break;
                case MTL_UV_SET:
                    offset = mtl->du;
                    MTL_SET_UV(mtl, 0, offset);
                    break;
                case MTL_UV_SCROLL:
                    mtl->du += mtl->su * time;
                    mtl->du -= NuFloor(mtl->du);
                    offset = mtl->du;
                    MTL_SET_UV(mtl, 0, offset);
                    break;
                case MTL_UV_SIN:
                    offset = SIN16(elapsed * mtl->su * NU_TURN) * mtl->du;
                    MTL_SET_UV(mtl, 0, offset);
                    break;
                case MTL_UV_COS:
                    /* Truncate the angle before COS16 adds the quarter turn. */
                    offset = COS16((int)(elapsed * mtl->su * NU_TURN)) * mtl->du;
                    MTL_SET_UV(mtl, 0, offset);
                    break;
                }
                switch (mtl->vanmmode) {
                case MTL_UV_OFF:
                    break;
                case MTL_UV_SET:
                    offset = mtl->dv;
                    MTL_SET_UV(mtl, 1, offset);
                    break;
                case MTL_UV_SCROLL:
                    mtl->dv += mtl->sv * time;
                    mtl->dv -= NuFloor(mtl->dv);
                    offset = mtl->dv;
                    MTL_SET_UV(mtl, 1, offset);
                    break;
                case MTL_UV_SIN:
                    offset = SIN16(elapsed * mtl->sv * NU_TURN) * mtl->dv;
                    MTL_SET_UV(mtl, 1, offset);
                    break;
                case MTL_UV_COS:
                    offset = COS16((int)(elapsed * mtl->sv * NU_TURN)) * mtl->dv;
                    MTL_SET_UV(mtl, 1, offset);
                    break;
                }
            }
        }
        ++plane;
        planeMask >>= 1;
    }
}

/* Clear the begin and end callback lists for all render planes. */
void NuMtlInitialiseRenderPlaneCallbacks(void)
{
    memset(rpcb_begin, 0, sizeof(rpcb_begin));
    memset(rpcb_end, 0, sizeof(rpcb_end));
}

/* Clear the priority callback lists. */
void NuMtlInitialisePriCallBacks(void)
{
    memset(numtlpricbinfolist, 0, sizeof(numtlpricbinfolist));
}

/* Unlink a priority callback and count the planes where it had neighbours. */
int NuMtlRemovePriCallBack(NUMTLPRICBINFO *info)
{
    int plane, count = 0;

    for (plane = 0; plane < NU_RENDER_PLANES; ++plane) {
        if (info->succ[plane])
            info->succ[plane]->prev[plane] = info->prev[plane];
        if (info->prev[plane])
            info->prev[plane]->succ[plane] = info->succ[plane];
        else
            numtlpricbinfolist[plane] = info->succ[plane];
        if (info->succ[plane] || info->prev[plane])
            ++count;
        info->succ[plane] = info->prev[plane] = NULL;
    }
    return count;
}

/* Invoke the callbacks for this plane in list order. Helper name is our guess. */
static inline void RunPlaneCallbacks(RNDRSTREAM *stream, NURPCBINFO *rpcb, int order)
{
    for (; rpcb; rpcb = rpcb->succ)
        rpcb->cb(stream, render_plane_order[order]);
}

/* Link the queued material streams in render plane and priority order. */
void NuMtlBuildRenderList(int planeMask)
{
    RNDRSTREAM *stream = rndrstream_mtl_sort;
    unsigned char *mpg = NULL;
    NUMTL *mtl;
    NUMTLPRICBINFO *priority;
    int i;
    int selected;
    int invoke;
    short key;
    int threshold;
    int order;

    order = 0;
    invoke = 0;
    NuRndrStreamLink(stream);
    stream->tid = 0;
    stream->mtl = NULL;

    selected = planeMask & MTL_PLANE_MASK;
    planeMask = 0;
    for (i = NU_RENDER_PLANES; i >= 0; --i)
        if ((selected >> i) & 1)
            planeMask |= 1 << render_plane_ix[i];

    while (planeMask) {
        if (planeMask & 1) {
            mtl = smlist[render_plane_order[order]];
            priority = numtlpricbinfolist[render_plane_order[order]];
            RunPlaneCallbacks(stream, rpcb_begin[render_plane_order[order]], order);

            while (mtl) {
                if (mtl->fxid == NU_MTL_FX_PATCH_SPHERE)
                    ++iiiii;
                if (mtl->rs.base.voidptr && mtl->rs.ptr.voidptr != mtl->rs.base.voidptr) {
                    if (priority) {
                        key = priority->primask & mtl->sort_pri;
                        do {
                            threshold = priority->pri;
                            if (threshold > key)
                                break;
                            switch (priority->cc) {
                            case MTL_PRI_AT_LEAST:
                            default:
                                invoke = 1;
                                break;
                            case MTL_PRI_GREATER:
                                if (threshold < key)
                                    invoke = 1;
                                break;
                            case MTL_PRI_EQUAL:
                                if (threshold == key)
                                    invoke = 1;
                                break;
                            }
                            if (invoke) {
                                priority->cb(stream, mtl, render_plane_order[order]);
                                invoke = 0;
                            }
                            priority = priority->succ[render_plane_order[order]];
                        } while (priority);
                    }

                    if (mtl->callback)
                        mtl->callback(mtl, stream, MTL_PRE_STATE);
                    if (mtl->tid != stream->tid) {
                        NuTexAccomodateRS(stream, mtl->tid, 0);
                        stream->ptr = NuTexSet(stream->ptr, mtl->tid, mtl->context);
                        stream->tid = mtl->tid;
                    }
                    if (mpg != mtl->rs.mpg) {
                        stream->ptr = vpDmaTag_Call(stream->ptr.voidptr, mtl->rs.mpg);
                        mpg = mtl->rs.mpg;
                    }
                    stream->ptr = vpDmaTag_Call(stream->ptr.voidptr, mtl->sbdata);
                    stream->ptr = NuRndrStreamAddZBState(stream->ptr, mtl->zupd);
                    stream->mtl = mtl;
                    if (mtl->callback)
                        mtl->callback(mtl, stream, MTL_POST_STATE);
                    stream->ptr = vpDmaTag_Next(stream->ptr.voidptr, mtl->rs.base.voidptr);
                    mtl->rs.ptr.dmatag->next = stream->ptr.dmatag;
                    if (mtl->callback)
                        mtl->callback(mtl, stream, MTL_POST_DRAW);
                    NuRndrStreamResetStream(&mtl->rs, 1);
                }
                mtl->rs.base.voidptr = NULL;
                mtl->rs.ptr.voidptr = NULL;
                mtl = mtl->snext;
            }
            RunPlaneCallbacks(stream, rpcb_end[render_plane_order[order]], order);
        }
        ++order;
        planeMask >>= 1;
    }
    rndrstream_free = vpDmaTag_Next(stream->ptr.voidptr, NULL);
    stream->tid = 0;
    stream->mtl = NULL;
    NuRndrCopyScreenFree();
}

/* Create the default grey 3D and 2D materials. */
static void NuMtlCreateDefault(void)
{
    numtl_defaultmtl3d = NuMtlCreate(1);
    numtl_defaultmtl3d->attrib.zmode = PS2_ZMODE_CMPUPD;
    numtl_defaultmtl3d->attrib.alpha = 0;
    numtl_defaultmtl3d->diffuse.r = 0.5f;
    numtl_defaultmtl3d->diffuse.g = 0.5f;
    numtl_defaultmtl3d->diffuse.b = 0.5f;
    numtl_defaultmtl3d->alpha = 1.0f;
    numtl_defaultmtl3d->K = MTL_GREY_LOD_BIAS;
    numtl_defaultmtl3d->L = 0;
    NuMtlUpdate(numtl_defaultmtl3d);

    numtl_defaultmtl2d = NuMtlCreate(1);
    numtl_defaultmtl2d->attrib.cull = PS2_CULLMODE_CCW;
    numtl_defaultmtl2d->attrib.zmode = PS2_ZMODE_DISABLED;
    numtl_defaultmtl2d->attrib.alpha = 0;
    numtl_defaultmtl2d->alpha = 1.0f;
    numtl_defaultmtl2d->diffuse.r = 0.5f;
    numtl_defaultmtl2d->diffuse.g = 0.5f;
    numtl_defaultmtl2d->diffuse.b = 0.5f;
    /* The second LOD setup also writes the 3D material. */
    numtl_defaultmtl3d->K = MTL_GREY_LOD_BIAS;
    numtl_defaultmtl3d->L = 0;
    NuMtlUpdate(numtl_defaultmtl2d);
}

/* Reset the plane tables, create default materials and install callbacks. */
void NuMtlInit(void)
{
    int i;

    if (initialised)
        NuMtlClose();
    for (i = 0; i < NU_RENDER_PLANES; ++i) {
        smlist[i] = NULL;
        smtime[i] = 0.0f;
        render_plane_order[i] = i;
        render_plane_ix[i] = i;
    }
    initialised = 1;
    mtl_allocmax = 0;
    mtl_store = NULL;
    NuMtlCreateDefault();
    NuMtlReadEventSetHandler(NULL);
    NuMtlInitialisePriCallBacks();
    NuMtlInitialiseRenderPlaneCallbacks();
}

/* Set up a fixed material pool at the next aligned address in the buffer. */
void NuMtlInitEx(VARIPTR *buffer, int count)
{
    int i;

    NuMtlInit();
    mtl_allocix = 0;
    mtl_allocmax = count;
    buffer->intaddr = NU_ALIGN16(buffer->intaddr);
    mtl_store = buffer->mtl;
    buffer->mtl += count;
    memset(mtl_store, 0, sizeof(NUMTL) * count);
    for (i = 0; i < mtl_allocmax; ++i)
        mtl_store[i].fromblock = -1;
    NuMtlCreateDefault();
}

/* Release every listed material and recreate the defaults. */
void NuMtlRelease(void)
{
    int i;
    NUMTL *mtl, *next;

    if (mtl_store) {
        for (i = 0; i < mtl_allocmax; ++i)
            mtl_store[i].used = 0;
        memset(smlist, 0, sizeof(smlist));
    } else {
        for (i = 0; i < NU_RENDER_PLANES; ++i) {
            mtl = smlist[i];
            smlist[i] = NULL;
            while (mtl) {
                next = mtl->snext;
                NuMtlDestroy(mtl);
                mtl = next;
            }
        }
    }
    NuMtlCreateDefault();
}

/* Claim the next free pool entry or allocate a new material on the heap. */
static NUMTL *NuMtlAlloc(void)
{
    NUMTL *mtl = NULL;
    int i;

    if (mtl_allocmax) {
        i = mtl_allocix + 1;
        if (i >= mtl_allocmax)
            i = 0;
        while (i != mtl_allocix) {
            if (!mtl_store[i].used) {
                mtl = &mtl_store[i];
                memset(mtl, 0, sizeof(NUMTL));
                mtl->used = -1;
                mtl->fromblock = -1;
                mtl_allocix = i;
                break;
            }
            if (++i >= mtl_allocmax)
                i = 0;
        }
    } else {
        mtl = NuMemAllocFn(sizeof(NUMTL), MTL_FILE, 1337);
        memset(mtl, 0, sizeof(NUMTL));
        mtl->used = -1;
        mtl->intalloc = -1;
    }
    return mtl;
}

/* Allocate and insert materials, returning the last one created. */
NUMTL *NuMtlCreateEx(int count, int plane)
{
    NUMTL *mtl = NULL;
    int i;

    for (i = 0; i < count; ++i) {
        mtl = NuMtlAlloc();
        if (!mtl)
            NuErrorProlog(MTL_FILE, 1360)("Unable to allocate material");

        mtl->attrib.filter = MTL_FILTER_LINEAR;
        mtl->attrib.atst = MTL_TEST_GEQUAL;
        mtl->attrib.aref = MTL_ALPHA_REF;
        mtl->attrib.afail = MTL_FAIL_RGB;
        mtl->attrib.shade = 1;
        mtl->alpha = 1.0f;
        mtl->K = MTL_DEFAULT_LOD_BIAS;
        mtl->L = 0;
        mtl->sort_pri = MTL_LAST_PRIORITY;
        mtl->du = 0.0f;
        mtl->dv = 0.0f;
        mtl->su = 0.0f;
        mtl->sv = 1.0f;
        mtl->attrib.fill = 0;
        mtl->fb_mask = MTL_ALPHA_MASK;
        mtl->rs.mtl = mtl;
        mtl->rs.attr = NU_MTL_ATTR_TRI;
        NuRndrStreamResetStream(&mtl->rs, 1);
        NuMtlInsert(mtl, plane);
        mtl->next = NULL;
        mtl->fxid = 0;
        mtl->special_id = 0;
    }
    return mtl;
}

/* Release the texture, unlink the material and free owned storage. */
void NuMtlDestroy(NUMTL *mtl)
{
    if (mtl->tid)
        NuTexUnRef(mtl->tid);
    NuMtlRemove(mtl);
    if (mtl->fromblock) {
        if (!mtl->used)
            NuDebugMsgProlog(MTL_FILE, 1427)("Attempted to release a material that is already free");
        mtl->used = 0;
    } else {
        mtl->used = 0;
        if (mtl->intalloc)
            NuMemFreeFn(mtl, MTL_FILE, 1433);
    }
}

/* Load a material record, expanding the file attributes to runtime fields. */
NUMTL *NuMtlRead(NUFILE file)
{
    NUFILEMTL record;
    NUMTL *mtl = NuMtlCreateEx(1, numtl_renderplane);

    if (numtl_force_mtlsize) {
        NuFileRead(file, mtl, numtl_force_mtlsize);
    } else {
        NuFileRead(file, &record, sizeof(record));
        mtl->next = record.next;
        mtl->ambient = record.ambient;
        mtl->diffuse = record.diffuse;
        mtl->fx1 = record.fx1;
        mtl->fx2 = record.fx2;
        mtl->fx3 = record.fx3;
        mtl->fx4 = record.fx4;
        mtl->power = record.power;
        mtl->alpha = record.alpha;
        mtl->tid = record.tid;
        mtl->sort_pri = record.sort_pri;
        mtl->K += record.K;
        mtl->L += record.L;
        mtl->uanmmode = record.uanmmode;
        mtl->vanmmode = record.vanmmode;
        mtl->du = record.du;
        mtl->dv = record.dv;
        mtl->su = record.su;
        mtl->sv = record.sv;
        mtl->fxid = record.fxid;
        mtl->special_id = record.special_id;

        mtl->attrib.alpha = record.attrib.alpha;
        mtl->attrib.filter = record.attrib.filter;
        mtl->attrib.fx = MTL_FX_OFF;
        mtl->attrib.utc = record.attrib.utc;
        mtl->attrib.vtc = record.attrib.vtc;
        mtl->attrib.cull = record.attrib.cull;
        mtl->attrib.zmode = record.attrib.zmode;
        mtl->attrib.lighting = record.attrib.lighting;
        mtl->attrib.colour = record.attrib.colour;
        mtl->attrib.fill = record.attrib.fill;
        mtl->attrib.atst = record.attrib.atst;
        mtl->attrib.aref = record.attrib.aref;
        mtl->attrib.afail = record.attrib.afail;
        mtl->attrib.uvmode = record.attrib.uvmode;
        mtl->attrib.ot = 0;

        if (mtl->attrib.alpha && mtl->attrib.atst == MTL_TEST_GEQUAL) {
            if (mtl->attrib.aref == MTL_MAX_ALPHA_REF) {
                mtl->attrib.ot = 1;
                mtl->attrib.aref = MTL_ALPHA_REF;
            }
        }
        mtl->attrib.shade = 1;
        if (mtl->attrib.afail == MTL_FAIL_FRAME)
            mtl->attrib.afail = MTL_FAIL_RGB;
    }
    if (numtl_lighting_disabled)
        mtl->attrib.lighting = MTL_UNLIT;
    if (mtl->attrib.alpha)
        ++mtl->sort_pri;
    if (numtl_force_mipmap)
        mtl->attrib.filter = MTL_FILTER_MIPMAP;
    if (mtl->tid != MTL_NO_TEXTURE) {
        mtl->diffuse.r *= 0.5f;
        mtl->diffuse.g *= 0.5f;
        mtl->diffuse.b *= 0.5f;
    }
    return mtl;
}

/* Insert a material into its plane by priority, then texture ID. */
static void NuMtlInsert(NUMTL *mtl, int plane)
{
    /* The original takes the list head before checking the plane. */
    NUMTL *cur = smlist[plane];
    NUMTL *prev = NULL;
    int key;

    NuDisableVBlank();
    if (plane < 0 || plane >= NU_RENDER_PLANES)
        NuErrorProlog(MTL_FILE, 1610)("NuMtlInsert - Renderplane out of range");

    mtl->renderplane_id = plane;
    mtl->snext = NULL;
    mtl->slast = NULL;
    key = MTL_SORT_KEY(mtl);

    while (cur && MTL_SORT_KEY(cur) < key) {
        prev = cur;
        cur = cur->snext;
    }
    if (prev) {
        mtl->slast = prev;
        mtl->snext = prev->snext;
        prev->snext = mtl;
    } else {
        mtl->snext = smlist[plane];
        smlist[plane] = mtl;
    }
    if (mtl->snext)
        mtl->snext->slast = mtl;
    NuEnableVBlank();
}

/* Unlink a material from its sorted plane list. */
void NuMtlRemove(NUMTL *mtl)
{
    NuDisableVBlank();
    if (mtl->slast)
        mtl->slast->snext = mtl->snext;
    else if (smlist[mtl->renderplane_id] == mtl)
        smlist[mtl->renderplane_id] = mtl->snext;
    else
        NuDebugMsgProlog(MTL_FILE, 1657)("Warning - attempted to remove material that was not already in system list");

    if (mtl->snext)
        mtl->snext->slast = mtl->slast;
    mtl->snext = mtl->slast = NULL;
    NuEnableVBlank();
}

/* Walk the material lists in plane index order, optionally restarting.
 * The original probes one slot past the array before testing the limit. */
NUMTL *NuMtlIterate(int first)
{
    static int plane = 0;
    static NUMTL *mtl = NULL;

    if (first) {
        mtl = NULL;
        plane = -1;
        while (smlist[++plane] == NULL && plane < NU_RENDER_PLANES)
            ;
        if (plane < NU_RENDER_PLANES)
            mtl = smlist[plane];
        return mtl;
    }
    if (mtl == NULL)
        return NULL;
    mtl = mtl->snext;
    if (!mtl) {
        while (smlist[++plane] == NULL && plane < NU_RENDER_PLANES)
            ;
        if (plane < NU_RENDER_PLANES)
            mtl = smlist[plane];
    }
    return mtl;
}

static NUMTL *trapmtl = NULL;
NUMTL *numtl_defaultmtl2d = NULL;
NUMTL *numtl_defaultmtl3d = NULL;
/* Guess: texture ID substitution settings, unused by this unit. */
int tidfind = 0;
int tidreplace = 0;

/* Choose a microprogram, set material state and optionally update the draw order. */
void NuMtlUpdateEx(NUMTL *mtl, int flags)
{
    int priority;

    NuDisableVBlank();
    if (!(flags & NU_MTL_KEEP_VU_ATTR))
        memset(mtl->sbdata, 0, sizeof(mtl->sbdata));

    switch (mtl->attrib.zmode) {
    default:
    case PS2_ZMODE_CMPUPD:
    case PS2_ZMODE_UPD:
        mtl->zupd = -1;
        break;
    case PS2_ZMODE_CMP:
    case PS2_ZMODE_DISABLED:
        mtl->zupd = 0;
        break;
    }

    switch (mtl->attrib.lighting) {
    case MTL_TRICA:
        mtl->rs.mpg = vu_load_trica_mpg;
        mtl->rs.attr = NU_MTL_ATTR_TRI;
        break;
    case MTL_UNLIT:
        mtl->rs.mpg = vu_load_tricu_mpg;
        mtl->rs.attr = NU_MTL_ATTR_TRICU;
        break;
    default:
    case MTL_LIT:
        if (mtl->attrib.colour == 1)
            mtl->rs.mpg = vu_load_tric_mpg;
        else
            mtl->rs.mpg = vu_load_tri_mpg;
        mtl->rs.attr = NU_MTL_ATTR_TRI;
        break;
    case MTL_XFORMUV:
        mtl->rs.mpg = vu_load_xformuv_mpg;
        mtl->rs.attr = NU_MTL_ATTR_XFORMUV;
        break;
    }

    switch (mtl->attrib.fx) {
    case MTL_FX_OFF:
        break;
    case MTL_FX_ENV:
        mtl->rs.mpg = vu_load_xformuv_mpg;
        mtl->rs.attr = NU_MTL_ATTR_ENV;
        break;
    }

    switch (mtl->fxid) {
    default:
    case NU_MTL_FX_DEFAULT:
        priority = mtl->sort_pri;
        break;
    case NU_MTL_FX_SPECULAR:
        priority = numtl_sortpri_specular;
        break;
    case NU_MTL_FX_WATER_SCREEN:
        mtl->tid = nuwater_rt;
        /* fall through */
    case NU_MTL_FX_WATER:
        priority = numtl_sortpri_water_specular;
        mtl->callback = NuWaterRndrStreamCallback;
        mtl->rs.mpg = vu_load_water_mpg;
        break;
    case NU_MTL_FX_WATER_UV:
        priority = numtl_sortpri_water_specular;
        mtl->callback = NuWaterRndrStreamCallback;
        mtl->rs.mpg = vu_load_wateruv_mpg;
        break;
    case NU_MTL_FX_BUMP:
        priority = numtl_sortpri_bump_map;
        break;
    case NU_MTL_FX_FUR:
        priority = numtl_sortpri_fur;
        break;
    case NU_MTL_FX_ENVIRONMENT:
        priority = numtl_sortpri_environment;
        mtl->rs.mpg = vu_load_xformuv_mpg;
        mtl->rs.attr = NU_MTL_ATTR_ENV;
        break;
    case NU_MTL_FX_GLASS:
        priority = numtl_sortpri_glass;
        mtl->rs.mpg = vu_load_triglass_mpg;
        mtl->rs.attr = NU_MTL_ATTR_ENV;
        mtl->tid = nuglass_rt;
        mtl->attrib.utc = MTL_CLAMP;
        mtl->attrib.vtc = MTL_CLAMP;
        mtl->attrib.atst = NU_GS_TEST_ALWAYS;
        mtl->attrib.fx = MTL_FX_ENV;
        mtl->attrib.zmode = PS2_ZMODE_CMPUPD;
        mtl->attrib.colour = 1;
        break;
    case NU_MTL_FX_NORMAL:
        mtl->rs.mpg = vu_load_nrmmap_mpg;
        mtl->callback = NuNormalMapCallback;
        priority = mtl->sort_pri;
        if (!mtl->tid && global_default_normalmap_tid != MTL_NO_TEXTURE)
            mtl->tid = global_default_normalmap_tid;
        break;
    case NU_MTL_FX_NORMAL_FIXED:
        mtl->rs.mpg = vu_load_tricu_mpg;
        mtl->callback = NuNormalMapFixedPaletteCallback;
        priority = mtl->sort_pri;
        if (!mtl->tid && global_default_normalmap_tid != MTL_NO_TEXTURE)
            mtl->tid = global_default_normalmap_tid;
        break;
    case NU_MTL_FX_PATCH_SPHERE:
        /* The original leaves priority unset on this path. */
        mtl->rs.mpg = vu_load_patchsphere_mpg;
        break;
    }

    if (!(flags & NU_MTL_KEEP_SORT_PRI))
        mtl->sort_pri = priority;
    if (numtl_lighting_disabled)
        mtl->attrib.lighting = MTL_UNLIT;
    if (numtl_force_colour)
        mtl->attrib.colour = 1;
    if (numtl_force_lit)
        mtl->attrib.lighting = MTL_LIT;

    CreateStateBlock(mtl, flags & NU_MTL_KEEP_VU_ATTR);
    switch (mtl->fxid) {
    case NU_MTL_FX_GLASS:
        mtl->vuattr.f32[0] = (PS2_REZ_W * 0.5f * NU_GS_SUBPIXELS - NU_GS_CENTER) /
                             (NuPower2(PS2_REZ_W) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[1] = (PS2_REZ_H * 0.5f * NU_GS_SUBPIXELS - NU_GS_CENTER) /
                             (NuPower2(PS2_REZ_H) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[2] = mtl->fx1.f32;
        mtl->vuattr.f32[3] = 0.0f;
        mtl->vuattr.f32[4] = 1.0f / (NuPower2(PS2_REZ_W) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[5] = 1.0f / (NuPower2(PS2_REZ_H) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[6] = (PS2_REZ_W - 1.0f) / NuPower2(PS2_REZ_W);
        mtl->vuattr.f32[7] = (PS2_REZ_H - 1.0f) / NuPower2(PS2_REZ_H);
        break;
    case NU_MTL_FX_UV_SCALE:
        mtl->vuattr.f32[6] = mtl->fx1.f32;
        mtl->vuattr.f32[7] = 0.25f;
        break;
    case NU_MTL_FX_WATER_SCREEN:
    case NU_MTL_FX_WATER:
        mtl->vuattr.f32[2] = mtl->fx2.f32 / MTL_WATER_SCALE / mtl->fx4.f32;
        mtl->vuattr.f32[3] = 0.0f;
        mtl->vuattr.f32[4] = 1.0f / (NuMtlTextureSize(PS2_REZ_W) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[5] = 1.0f / (NuMtlTextureSize(PS2_REZ_H) * NU_GS_SUBPIXELS);
        mtl->vuattr.f32[6] = PS2_REZ_W;
        mtl->vuattr.f32[7] = PS2_REZ_H;
        break;
    case NU_MTL_FX_WATER_UV:
        mtl->vuattr.f32[2] = mtl->fx3.f32 / mtl->fx4.f32;
        break;
    }

    if (flags & NU_MTL_REINSERT) {
        NuMtlRemove(mtl);
        NuMtlInsert(mtl, mtl->renderplane_id);
    }
    NuEnableVBlank();
}

/* Rebuild material state and update its list position. */
void NuMtlUpdate(NUMTL *mtl)
{
    NuMtlUpdateEx(mtl, NU_MTL_REINSERT);
}

/* Register a caller-owned material and reset its rendering stream. */
void NuMtlAddEx(NUMTL *mtl, int plane)
{
    mtl->next = NULL;
    mtl->vuattr.voidptr = NULL;
    mtl->slast = NULL;
    mtl->snext = NULL;
    mtl->used = -1;
    mtl->fromblock = 0;
    mtl->intalloc = 0;
    mtl->accesscount = 0;
    if (mtl->attrib.fill)
        mtl->fb_mask = 0;
    else
        mtl->fb_mask = MTL_ALPHA_MASK;

    /* Guess: debugger trap for a selected material. */
    while (mtl == trapmtl)
        ;
    mtl->rs.mtl = mtl;
    NuRndrStreamResetStream(&mtl->rs, 1);
    NuMtlInsert(mtl, plane);
}

/* Register a material on the current plane. */
void NuMtlAdd(NUMTL *mtl)
{
    NuMtlAddEx(mtl, numtl_renderplane);
}

/* Detach the following material and release it on its last reference. */
void NuMtlDetachMtl(NUMTL *mtl)
{
    NUMTL *next = mtl->next;
    mtl->next = next->next;
    if (--next->accesscount <= 0)
        NuMtlDestroy(next);
}

/* Set the plane on an unlinked material and insert it. */
void NuMtlSetRenderPlane(NUMTL *mtl, int plane)
{
    mtl->renderplane_id = plane;
    NuMtlInsert(mtl, mtl->renderplane_id);
}

/* Shift a plane to a new draw position, keeping both lookup tables in sync. */
void NuMtlSetRenderPlaneOrder(int plane, int order)
{
    int old, i;

    if (order >= NU_RENDER_PLANES)
        NuErrorProlog(MTL_FILE, 2096)("neworder of %d exceeds maximum renderplane position of %d",
                                     order, NU_RENDER_PLANES - 1);
    old = render_plane_ix[plane];
    if (old < order) {
        for (i = old; i != order; ++i) {
            render_plane_order[i] = render_plane_order[i + 1];
            render_plane_ix[render_plane_order[i]] = i;
        }
        render_plane_order[i] = plane;
        render_plane_ix[plane] = i;
    } else if (old > order) {
        for (i = old; i != order; --i) {
            render_plane_order[i] = render_plane_order[i - 1];
            render_plane_ix[render_plane_order[i]] = i;
        }
        render_plane_order[i] = plane;
        render_plane_ix[plane] = i;
    }
}

/* Copy the draw position of each plane. */
void NuMtlGetRenderPlaneDrawOrders(unsigned char *order, int count)
{
    if (count > NU_RENDER_PLANES)
        count = NU_RENDER_PLANES;
    memcpy(order, render_plane_ix, count);
}

/* Copy the plane IDs in draw order. */
void NuMtlGetRenderPlanesInDrawOrder(unsigned char *planes, int count)
{
    if (count > NU_RENDER_PLANES)
        count = NU_RENDER_PLANES;
    memcpy(planes, render_plane_order, count);
}

/* Insert a callback by ascending priority on each plane in the mask. */
int NuMtlAddPriCallBack(NUMTLPRICBINFO *info, unsigned int mask)
{
    NUMTLPRICBINFO *cur, *prev;
    int plane = 0, count = 0;

    for (; mask; ++plane, mask >>= 1) {
        if (mask & 1) {
            prev = NULL;
            cur = numtlpricbinfolist[plane];
            while (cur && cur->pri < info->pri) {
                prev = cur;
                cur = cur->succ[plane];
            }
            info->prev[plane] = prev;
            info->succ[plane] = cur;
            if (prev)
                prev->succ[plane] = info;
            else
                numtlpricbinfolist[plane] = info;
            if (cur)
                cur->prev[plane] = info;
            ++count;
        }
    }
    return count;
}

/* Insert a begin callback in descending priority order. */
void NuMtlAddRenderPlaneBeginCallBack(NURPCBINFO *info, int plane)
{
    NURPCBINFO *cur = rpcb_begin[plane];
    NURPCBINFO *prev = NULL;

    while (cur && cur->pri > info->pri) {
        prev = cur;
        cur = cur->succ;
    }
    info->prev = prev;
    info->succ = cur;
    if (prev)
        prev->succ = info;
    else
        rpcb_begin[plane] = info;
    if (cur)
        cur->prev = info;
    info->rpix = plane;
    info->end = 0;
}

/* Insert an end callback in descending priority order. */
void NuMtlAddRenderPlaneEndCallBack(NURPCBINFO *info, int plane)
{
    NURPCBINFO *cur = rpcb_end[plane];
    NURPCBINFO *prev = NULL;

    while (cur && cur->pri > info->pri) {
        prev = cur;
        cur = cur->succ;
    }
    info->prev = prev;
    info->succ = cur;
    if (prev)
        prev->succ = info;
    else
        rpcb_end[plane] = info;
    if (cur)
        cur->prev = info;
    info->rpix = plane;
    info->end = 1;
}

/* Unlink a callback from its plane's begin or end list. */
void NuMtlRemoveRenderPlaneCallBack(NURPCBINFO *info)
{
    if (info->prev)
        info->prev->succ = info->succ;
    else if (info->end)
        rpcb_end[info->rpix] = info->succ;
    else
        rpcb_begin[info->rpix] = info->succ;
    if (info->succ)
        info->succ->prev = info->prev;
    info->succ = info->prev = NULL;
}

/* Return the allocation flag. */
int NuMtlValid(NUMTL *mtl)
{
    return mtl->used;
}

/* Return the bytes needed for the material pool. */
int NuMtlGetSysBuffSize(int count)
{
    return count * sizeof(NUMTL);
}

/* Release materials and mark the system closed. */
void NuMtlClose(void)
{
    if (initialised) {
        NuMtlRelease();
        initialised = 0;
    }
}

/* Create materials on the current render plane. */
NUMTL *NuMtlCreate(int count)
{
    return NuMtlCreateEx(count, numtl_renderplane);
}

/* Write one complete in-memory material record. */
int NuMtlWrite(NUFILE file, NUMTL *mtl)
{
    NuFileWrite(file, mtl, sizeof(NUMTL));
    return sizeof(NUMTL);
}

/* Replace the read callback, returning the old one. */
NUMTLREADEVENTFN *NuMtlReadEventSetHandler(NUMTLREADEVENTFN *handler)
{
    NUMTLREADEVENTFN *old = NuMtlReadEvent;

    if (handler)
        NuMtlReadEvent = handler;
    else
        NuMtlReadEvent = NuMtlReadEventDefault;
    return old;
}

/* Locate the DMA tag at the start of the material state block. */
sceDmaTag *NuMtlGetStateBlockDma(NUMTL *mtl)
{
    return (sceDmaTag *)mtl->sbdata;
}

/* Return the depth write flag. */
int NuMtlGetZupd(NUMTL *mtl)
{
    return mtl->zupd;
}

/* Append a material to a chain and acquire a reference. */
void NuMtlAppendMtl(NUMTL *mtl, NUMTL *next)
{
    if (mtl) {
        while (mtl->next)
            mtl = mtl->next;
        mtl->next = next;
    }
    ++next->accesscount;
}

/* Select the default render plane and return the previous one. */
int NuMtlSetCurrentRenderPlane(int plane)
{
    int old;

    if (plane < 0 || plane >= NU_RENDER_PLANES)
        NuErrorProlog(MTL_FILE, 2075)("NuMtlSetCurrentRenderPlane out of range");
    old = numtl_renderplane;
    numtl_renderplane = plane;
    return old;
}

/* Report material streams still queued at the end of a frame. */
void NuMtlCheckRenderList(void)
{
    int plane;
    NUMTL *mtl;

    plane = NU_RENDER_PLANES;
    do {
        --plane;
        for (mtl = smlist[plane]; mtl; mtl = mtl->snext)
            if (mtl->rs.base.voidptr)
                NuDebugMsgProlog(MTL_FILE, 935)("Material %08x has not been flushed at end of frame", mtl);
    } while (plane);
}

/* Draw a plane immediately before the specified plane. */
void NuMtlSetRenderPlaneBefore(int plane, int other)
{
    unsigned int order, target;

    if (plane == other)
        NuErrorProlog(MTL_FILE, 2127)("Cannot set renderplane %d before itself", plane);
    order = render_plane_ix[plane];
    target = render_plane_ix[other];
    if (order == target - 1)
        return;
    if (order < target)
        NuMtlSetRenderPlaneOrder(plane, target - 1);
    else
        NuMtlSetRenderPlaneOrder(plane, target);
}

/* Draw a plane immediately after the specified plane. */
void NuMtlSetRenderPlaneAfter(int plane, int other)
{
    unsigned int order, target;

    if (plane == other)
        NuErrorProlog(MTL_FILE, 2144)("Cannot set renderplane %d after itself", plane);
    order = render_plane_ix[plane];
    target = render_plane_ix[other];
    if (order == target + 1)
        return;
    if (order < target)
        NuMtlSetRenderPlaneOrder(plane, target);
    else
        NuMtlSetRenderPlaneOrder(plane, target + 1);
}

/* Default read handler leaves the material unchanged. */
static int NuMtlReadEventDefault(void)
{
    return 0;
}

/* Increment the material debug counter. */
void breakout(void)
{
    ++iiiii;
}
