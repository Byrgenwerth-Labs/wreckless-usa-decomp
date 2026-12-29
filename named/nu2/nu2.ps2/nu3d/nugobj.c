#include "nugobj.h"
#include "numtl.h"
#include "nudma.h"

/* Source path and line numbers recorded by the debug allocator. */
#define GOBJ_FILE "..\\nu2.ps2\\nu3d\\nugobj.c"
#define GOBJ_ALLOC(size, line) NuMemAllocFn(size, GOBJ_FILE, line)
#define GOBJ_FREE(ptr, line) NuMemFreeFn(ptr, GOBJ_FILE, line)
#define GOBJ_FLT_MAX 3.402823466e+38f
#define GOBJ_BEZPATCH_POINTS 16
#define GOBJ_SQR(a) ((a) * (a))
#define GOBJ_MAG_SQR(v) (GOBJ_SQR((v).x) + GOBJ_SQR((v).y) + GOBJ_SQR((v).z))

/* Our name for the common append operation on the four geometry lists. */
#define GOBJ_APPEND(type, head, item)                 \
    {                                                 \
        type *node, *last = NULL;                     \
        for (node = (head); node; node = node->next)  \
            last = node;                              \
        if (last)                                     \
            last->next = (item);                      \
        else                                          \
            (head) = (item);                          \
    }

static int sysinit = 0;
static NUGOBJ *sysgobj = NULL;
static int hasHWTnL = 0;
static int geomid = 0;

/* Release the object's render streams, meshes and face-ons, then unlink it. */
void NuGobjDestroy(NUGOBJ *obj)
{
    NUGEOM *geom = obj->geom;
    NUFACEONGEOM *face = obj->faceon_geom;

    NuPs2DestroyRenderStream(obj);
    while (geom) {
        NUGEOM *next = geom->next;
        if (geom->blendgeom) {
            if (geom->blendgeom->blend_offsets)
                GOBJ_FREE(geom->blendgeom->blend_offsets, 197);
            if (geom->blendgeom->offsets)
                GOBJ_FREE(geom->blendgeom->offsets, 200);
            if (geom->blendgeom->ix)
                GOBJ_FREE(geom->blendgeom->ix, 203);
            GOBJ_FREE(geom->blendgeom, 205);
        }
        NuGeomDestroy(geom);
        geom = next;
    }
    if (face && face->dmastream)
        GOBJ_FREE(face->dmastream, 215);
    while (face) {
        NUFACEONGEOM *next = face->next;
        NuFaceOnGeomDestroy(face);
        face = next;
    }
    if (obj->sysnext)
        obj->sysnext->syslast = obj->syslast;
    if (obj->syslast)
        obj->syslast->sysnext = obj->sysnext;
    else
        sysgobj = obj->sysnext;
    GOBJ_FREE(obj, 231);
}

/* Bound the face-ons about the origin and about the centre of their box. */
void NuGobjCalcFaceOnDims(NUGOBJ *obj)
{
    NUFACEONGEOM *geom = obj->faceon_geom;
    NUFACEON *face;
    NUVEC delta;
    float size, maxSize, dist2;
    int i;

    obj->min.x = GOBJ_FLT_MAX;
    obj->min.y = GOBJ_FLT_MAX;
    obj->min.z = GOBJ_FLT_MAX;
    obj->max.x = -GOBJ_FLT_MAX;
    obj->max.y = -GOBJ_FLT_MAX;
    obj->max.z = -GOBJ_FLT_MAX;
    obj->r2 = 0.0f;
    maxSize = obj->r2;
    for (; geom; geom = geom->next) {
        for (i = 0; i < geom->nfaceons; i++) {
            face = &geom->faceons[i];
            size = face->width;
            if (size < face->height)
                size = face->height;
            if (face->point.x - size < obj->min.x)
                obj->min.x = face->point.x - size;
            if (face->point.y - size < obj->min.y)
                obj->min.y = face->point.y - size;
            if (face->point.z - size < obj->min.z)
                obj->min.z = face->point.z - size;
            if (face->point.x + size > obj->max.x)
                obj->max.x = face->point.x + size;
            if (face->point.y + size > obj->max.y)
                obj->max.y = face->point.y + size;
            if (face->point.z + size > obj->max.z)
                obj->max.z = face->point.z + size;
            dist2 = GOBJ_MAG_SQR(face->point);
            if (dist2 > obj->r2)
                obj->r2 = dist2;
        }
    }
    obj->r = NuFsqrt(obj->r2);
    obj->cntr.x = (obj->min.x + obj->max.x) * 0.5f;
    obj->cntr.y = (obj->min.y + obj->max.y) * 0.5f;
    obj->cntr.z = (obj->min.z + obj->max.z) * 0.5f;
    obj->cntr_r2 = 0.0f;
    for (geom = obj->faceon_geom; geom; geom = geom->next) {
        for (i = 0; i < geom->nfaceons; i++) {
            face = &geom->faceons[i];
            size = face->width;
            if (size < face->height)
                size = face->height;
            if (size > maxSize)
                maxSize = size;
            NuVecSub(&delta, &face->point, &obj->cntr);
            if (delta.x < 0.0f)
                delta.x = -delta.x;
            if (delta.y < 0.0f)
                delta.y = -delta.y;
            if (delta.z < 0.0f)
                delta.z = -delta.z;
            dist2 = GOBJ_SQR(delta.x + size) + GOBJ_SQR(delta.y + size)
                  + GOBJ_SQR(delta.z + size);
            if (dist2 > obj->cntr_r2)
                obj->cntr_r2 = dist2;
        }
    }
    obj->min.x -= maxSize;
    obj->min.y -= maxSize;
    obj->min.z -= maxSize;
    obj->max.x += maxSize;
    obj->max.y += maxSize;
    obj->max.z += maxSize;
    obj->cntr_r = NuFsqrt(obj->cntr_r2);
}

/* Find the vertex bounds, then measure the radius from the box centre. */
void NuGobjCalcDims(NUGOBJ *obj)
{
    NUGEOM *geom = obj->geom;
    VARIPTR vertex, end;
    NUVEC delta;
    float dist2;
    int stride;

    if (obj->type == NUGOBJ_FACEON) {
        NuGobjCalcFaceOnDims(obj);
        return;
    }

    obj->min.x = GOBJ_FLT_MAX;
    obj->min.y = GOBJ_FLT_MAX;
    obj->min.z = GOBJ_FLT_MAX;
    obj->max.x = -GOBJ_FLT_MAX;
    obj->max.y = -GOBJ_FLT_MAX;
    obj->max.z = -GOBJ_FLT_MAX;
    obj->r2 = 0.0f;
    for (; geom; geom = geom->next) {
        stride = NuVtxStride(geom->vtxtype);
        vertex.voidptr = geom->vtxptr;
        if (!vertex.voidptr)
            NuErrorProlog(GOBJ_FILE, 390)("NuGobjCalcDims : Lock VB failed!");
        end.u8 = vertex.u8 + stride * geom->vtxcnt;
        for (; vertex.u8 < end.u8; vertex.u8 += stride) {
            if (vertex.vec3->x < obj->min.x)
                obj->min.x = vertex.vec3->x;
            if (vertex.vec3->y < obj->min.y)
                obj->min.y = vertex.vec3->y;
            if (vertex.vec3->z < obj->min.z)
                obj->min.z = vertex.vec3->z;
            if (vertex.vec3->x > obj->max.x)
                obj->max.x = vertex.vec3->x;
            if (vertex.vec3->y > obj->max.y)
                obj->max.y = vertex.vec3->y;
            if (vertex.vec3->z > obj->max.z)
                obj->max.z = vertex.vec3->z;
            dist2 = GOBJ_MAG_SQR(*vertex.vec3);
            if (dist2 > obj->r2)
                obj->r2 = dist2;
        }
    }
    obj->r = NuFsqrt(obj->r2);
    obj->cntr.x = (obj->min.x + obj->max.x) * 0.5f;
    obj->cntr.y = (obj->min.y + obj->max.y) * 0.5f;
    obj->cntr.z = (obj->min.z + obj->max.z) * 0.5f;
    obj->cntr_r2 = 0.0f;
    for (geom = obj->geom; geom; geom = geom->next) {
        stride = NuVtxStride(geom->vtxtype);
        vertex.voidptr = geom->vtxptr;
        if (!vertex.voidptr)
            NuErrorProlog(GOBJ_FILE, 417)("NuGobjCalcDims : Lock VB failed!");
        end.u8 = vertex.u8 + stride * geom->vtxcnt;
        for (; vertex.u8 < end.u8; vertex.u8 += stride) {
            NuVecSub(&delta, vertex.vec3, &obj->cntr);
            dist2 = GOBJ_MAG_SQR(delta);
            if (dist2 > obj->cntr_r2)
                obj->cntr_r2 = dist2;
        }
    }
    obj->cntr_r = NuFsqrt(obj->cntr_r2);
}

/* Release vertices, primitive lists and skinning data owned by a mesh. */
void NuGeomDestroy(NUGEOM *geom)
{
    NUPRIM *prim = geom->prim;

    if (geom->vtxptr)
        GOBJ_FREE(geom->vtxptr, 462);
    while (prim) {
        NUPRIM *next = prim->next;
        NuPrimDestroy(prim);
        prim = next;
    }
    while (geom->skin) {
        NUSKIN *next = geom->skin->next;
        if (geom->skin->mtxid)
            GOBJ_FREE(geom->skin->mtxid, 474);
        if (geom->skin->weights)
            GOBJ_FREE(geom->skin->weights, 476);
        GOBJ_FREE(geom->skin, 477);
        geom->skin = next;
    }
    if (geom->vtxskininfo)
        GOBJ_FREE(geom->vtxskininfo, 482);
    GOBJ_FREE(geom, 485);
}

/* Free the face-on array and its geometry record. */
void NuFaceOnGeomDestroy(NUFACEONGEOM *geom)
{
    if (geom->faceons)
        GOBJ_FREE(geom->faceons, 505);
    GOBJ_FREE(geom, 508);
}

/* Release a primitive list, its vertex indices and its plane equations. */
void NuPrimDestroy(NUPRIM *prim)
{
    if (prim) {
        if (prim->vid)
            GOBJ_FREE(prim->vid, 600);
        if (prim->pln)
            GOBJ_FREE(prim->pln, 601);
        GOBJ_FREE(prim, 602);
    }
}

/* Build one plane per triangle, reversing alternate triangles in a strip.
 * Both strip allocations in the original subtract two bytes after scaling. */
void NuPrimCalcPlanes(NUPRIM *prim, NUGEOM *geom)
{
    int i, plane = 0;
    NUVTX_TC1 *vtx = geom->vtxptr;

    switch (prim->type) {
    case NUPT_TRI:
        prim->pln = GOBJ_ALLOC(sizeof(NUPLANE) * geom->vtxcnt / 3, 620);
        for (i = 0; i < prim->cnt; i += 3)
            NuPlnEqn(&prim->pln[plane++], &vtx[i].pnt, &vtx[i+1].pnt, &vtx[i+2].pnt);
        break;
    case NUPT_TRISTRIP:
        prim->pln = GOBJ_ALLOC(sizeof(NUPLANE) * geom->vtxcnt - 2, 627);
        for (i = 0; i < prim->cnt - 2; i++) {
            if (i & 1)
                NuPlnEqn(&prim->pln[plane++], &vtx[i].pnt, &vtx[i+2].pnt, &vtx[i+1].pnt);
            else
                NuPlnEqn(&prim->pln[plane++], &vtx[i].pnt, &vtx[i+1].pnt, &vtx[i+2].pnt);
        }
        break;
    case NUPT_NDXTRI:
        prim->pln = GOBJ_ALLOC(sizeof(NUPLANE) * prim->cnt / 3, 639);
        for (i = 0; i < prim->cnt; i += 3)
            NuPlnEqn(&prim->pln[plane++], &vtx[prim->vid[i]].pnt,
                     &vtx[prim->vid[i+1]].pnt, &vtx[prim->vid[i+2]].pnt);
        break;
    case NUPT_NDXTRISTRIP:
        prim->pln = GOBJ_ALLOC(sizeof(NUPLANE) * prim->cnt - 2, 646);
        for (i = 0; i < prim->cnt - 2; i++) {
            if (i & 1)
                NuPlnEqn(&prim->pln[plane++], &vtx[prim->vid[i]].pnt,
                         &vtx[prim->vid[i+2]].pnt, &vtx[prim->vid[i+1]].pnt);
            else
                NuPlnEqn(&prim->pln[plane++], &vtx[prim->vid[i]].pnt,
                         &vtx[prim->vid[i+1]].pnt, &vtx[prim->vid[i+2]].pnt);
        }
        break;
    }
}

/* A batch unpacks two GIF tags, a count vector and up to 42 stars. */
#define STAR_BATCH 42
#define STAR_HEADER_QWORDS 3
#define STAR_PACKET_BYTES ((STAR_BATCH + STAR_HEADER_QWORDS) * sizeof(NUVEC4) + 2 * sizeof(u_int))
#define STAR_VIF_ADDR 0x80d2
#define STAR_VU_ENTRY 0x300
#define STAR_INTENSITY 255.0f /* Guess for the fourth component of the star vector. */
#define STAR_GIF_RGBAQ 1
#define STAR_GIF_XYZ2 5
#define STAR_GIF_EOP (1UL << 15)
#define STAR_GIF_PRE (1UL << 46)
#define STAR_GIF_NREG(n) ((u_long)(n) << 60)
#define STAR_WRITE_TAG(ptr, gif)       \
    {                                  \
        *(ptr).u32++ = (gif).words[0]; \
        *(ptr).u32++ = (gif).words[1]; \
        *(ptr).u32++ = (gif).words[2]; \
        *(ptr).u32++ = (gif).words[3]; \
    }

/* Build a DMA chain for stars at random rotations of a common radius. */
NUSTARFIELD *NuCreateStarfield(int count, float radius)
{
    NuStarTag gif;
    NUSTARFIELD *stars;
    VARIPTR packet;
    NUVEC point;
    int i, n;
    int batches = (count + STAR_BATCH - 1) / STAR_BATCH;

    gif.halves[0] = STAR_GIF_EOP | STAR_GIF_PRE | STAR_GIF_NREG(2);
    gif.halves[1] = STAR_GIF_RGBAQ | (STAR_GIF_XYZ2 << 4);
    stars = GOBJ_ALLOC(batches * STAR_PACKET_BYTES + sizeof(sceDmaTag), 718);
    if (stars) {
        packet = vpDmaTag_RetEx(stars, 0, 0);
        while (count > 0) {
            n = MIN(count, STAR_BATCH);
            *packet.viftag++ = NU_VIF_V4_32(n + STAR_HEADER_QWORDS, STAR_VIF_ADDR);
            gif.tag.NLOOP = n;
            STAR_WRITE_TAG(packet, gif);
            STAR_WRITE_TAG(packet, gif);
            *packet.u32++ = n;
            *packet.u32++ = 0;
            *packet.u32++ = 0;
            *packet.u32++ = 0;
            for (i = 0; i < n; i++) {
                point.x = 0.0f;
                point.y = 0.0f;
                point.z = radius;
                NuVecRotateX(&point, &point, NuRand(NULL));
                NuVecRotateY(&point, &point, NuRand(NULL) * 2);
                *packet.vec3++ = point;
                *packet.f32++ = STAR_INTENSITY;
            }
            *packet.viftag++ = NU_VIF_MSCAL(STAR_VU_ENTRY);
            count -= STAR_BATCH;
        }
        vpDmaTag_Close(packet.voidptr);
    }
    return stars;
}

/* Start an empty system list, releasing any objects left from a previous run. */
void NuGobjInit(void)
{
    if (sysinit)
        NuGobjClose();
    sysgobj = NULL;
    sysinit = 1;
    hasHWTnL = 0;
}

/* Destroy each object in the system list. */
void NuGobjClose(void)
{
    NUGOBJ *next;

    if (sysinit) {
        while (sysgobj) {
            next = sysgobj->sysnext;
            NuGobjDestroy(sysgobj);
            sysgobj = next;
        }
    }
}

/* Allocate an empty object and link it at the head of the system list. */
NUGOBJ *NuGobjCreate(void)
{
    NUGOBJ *obj = GOBJ_ALLOC(sizeof(NUGOBJ), 159);
    memset(obj, 0, sizeof(NUGOBJ));
    obj->sysnext = sysgobj;
    if (sysgobj)
        sysgobj->syslast = obj;
    sysgobj = obj;
    return obj;
}

/* Append a mesh to the object. */
void NuGobjAddGeom(NUGOBJ *obj, NUGEOM *geom)
{
    GOBJ_APPEND(NUGEOM, obj->geom, geom);
}

/* Append face-on geometry to the object. */
void NuGobjAddFaceOnGeom(NUGOBJ *obj, NUFACEONGEOM *geom)
{
    GOBJ_APPEND(NUFACEONGEOM, obj->faceon_geom, geom);
}

/* Build the primitive planes for all meshes on the object. */
void NuGobjCalcPlanes(NUGOBJ *obj)
{
    NUGEOM *geom;
    for (geom = obj->geom; geom; geom = geom->next)
        NuGeomCalcPlanes(geom);
}

/* Resume blending colours at the saved reference, or start at the first one. */
int NuGobjApplyCrossFade(NUGOBJ *obj, short blend, int count, NUCOLOURREF **cursor)
{
    if (obj->colourref) {
        if (cursor && *cursor && (*cursor)->count)
            count = NuGobjColourBlendGobj(*cursor, blend, count, cursor);
        else
            count = NuGobjColourBlendGobj(obj->colourref, blend, count, cursor);
    }
    return count;
}

/* Allocate a cleared mesh with a new geometry ID. */
NUGEOM *NuGeomCreate(void)
{
    NUGEOM *geom = GOBJ_ALLOC(sizeof(NUGEOM), 447);
    memset(geom, 0, sizeof(NUGEOM));
    geom->id = geomid++;
    return geom;
}

/* Face-on geometry gets the same allocation size as a mesh. */
NUFACEONGEOM *NuFaceOnGeomCreate(void)
{
    NUFACEONGEOM *geom = GOBJ_ALLOC(sizeof(NUGEOM), 494);
    memset(geom, 0, sizeof(NUGEOM));
    return geom;
}

/* Calculate planes for each primitive list using the mesh vertices. */
void NuGeomCalcPlanes(NUGEOM *geom)
{
    NUPRIM *prim;
    for (prim = geom->prim; prim; prim = prim->next)
        NuPrimCalcPlanes(prim, geom);
}

/* Append a primitive list to the mesh. */
void NuGeomAddPrim(NUGEOM *geom, NUPRIM *prim)
{
    GOBJ_APPEND(NUPRIM, geom->prim, prim);
}

/* Append a skin to the mesh. */
void NuGeomAddSkin(NUGEOM *geom, NUSKIN *skin)
{
    GOBJ_APPEND(NUSKIN, geom->skin, skin);
}

/* Create a primitive list and allocate its index storage where required. */
NUPRIM *NuPrimCreate(int count, NUPRIMTYPE type)
{
    NUPRIM *prim = GOBJ_ALLOC(sizeof(NUPRIM), 575);
    memset(prim, 0, sizeof(NUPRIM));
    prim->type = type;
    prim->cnt = count;
    prim->max = count;
    if (type == NUPT_BEZPATCH)
        prim->vid = GOBJ_ALLOC(count * sizeof(WORD), 585);
    else if (type >= NUPT_TRISTRIP)
        prim->vid = GOBJ_ALLOC(count * sizeof(WORD), 589);
    return prim;
}

/* Return the byte stride of a supported vertex format. */
int NuVtxStride(NUVTXTYPE type)
{
    switch (type) {
    case NUVT_TC1:
        return sizeof(NUVTX_TC1);
    case NUVT_TLTC1:
        return sizeof(NUVTX_TLTC1);
    }
    return 0;
}

/* Return the number of index bytes for one fixed-size primitive. */
int NuPrimStride(NUPRIMTYPE type)
{
    switch (type) {
    case NUPT_NDXLINE:
        return 2 * sizeof(WORD);
    case NUPT_NDXTRI:
        return 3 * sizeof(WORD);
    case NUPT_BEZPATCH:
        return GOBJ_BEZPATCH_POINTS * sizeof(WORD);
    }
    return 0;
}

/* Move each mesh material to the requested render plane. */
void NuGobjSetRenderPlane(NUGOBJ *obj, int plane)
{
    NUGEOM *geom;
    for (geom = obj->geom; geom; geom = geom->next) {
        NUMTL *mtl = geom->mtl;
        NuMtlRemove(mtl);
        NuMtlSetRenderPlane(mtl, plane);
    }
}
