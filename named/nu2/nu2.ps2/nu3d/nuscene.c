#include "nu2.h"

#define SCENE_FILE "..\\nu2.ps2\\nu3d\\nuscene.c"

/* Little-endian IFF block IDs (our names). */
#define IFF_TSH0 0x30485354
#define IFF_TXM0 0x304d5854
#define IFF_TST0 0x30545354
#define IFF_MS00 0x3030534d
#define IFF_GST0 0x30545347
#define IFF_INST 0x54534e49
#define IFF_INID 0x44494e49
#define IFF_NTBL 0x4c42544e
#define IFF_SST0 0x30545353
#define IFF_ALIB 0x42494c41
#define IFF_TAS0 0x30534154
#define IFF_NU20 0x3032554e
#define IFF_GSC0 0x30435347

/* Read a texture set from an IFF scene file and register each texture with the renderer. */
void ReadNuIFFTextureSet(NUFILE file, NUSCENE *scene)
{
    int count;
    int i, j;
    int size;
    short *tids;
    void *bits;
    unsigned char *pal;
    NUTEX tex;
    unsigned char col[4];

    NuDebugMsgProlog(SCENE_FILE, 346)("Reading texture set header...");
    NuFileBeginBlkRead(file, IFF_TSH0);
    count = NuFileReadInt(file);
    NuFileEndBlkRead(file);
    if (count != 0) {
        scene->numtids = 0;
        tids = NuMemAllocFn(count * sizeof(short), SCENE_FILE, 357);
        tids[0] = 0;
        scene->tids = tids;
        for (i = 0; i < count; i++) {
            NuFileBeginBlkRead(file, IFF_TXM0);
            tex.type = NuFileReadInt(file);
            tex.width = NuFileReadInt(file);
            tex.height = NuFileReadInt(file);
            tex.mmcnt = NuFileReadInt(file);
            if (tex.mmcnt == 1) {
                tex.mmcnt = 0;
            }
            tex.pal = NULL;
            size = NuTexImgSizeMM(tex.type, tex.width, tex.height, tex.mmcnt);
            bits = NuMemAllocFn(size, SCENE_FILE, 394);
            tex.bits = bits;
            NuFileRead(file, bits, size);
            size = NuTexPalSize(tex.type);
            if (size != 0) {
                tex.pal = NuMemAllocFn(size, SCENE_FILE, 403);
                NuFileRead(file, tex.pal, size);
                pal = (unsigned char *)tex.pal;
                for (j = 0; j < size; j += 4) {
                    col[0] = pal[j];
                    col[1] = pal[j + 1];
                    col[2] = pal[j + 2];
                    col[3] = pal[j + 3];
                    pal[j] = col[3];
                    pal[j + 1] = col[2];
                    pal[j + 2] = col[1];
                    pal[j + 3] = col[0] >> 1;
                }
            }
            NuTexSwizzelBits(&tex);
            scene->tids[scene->numtids++] = NuTexCreate(&tex);
            if (tex.pal != NULL) {
                NuMemFreeFn(tex.pal, SCENE_FILE, 427);
            }
            NuMemFreeFn(bits, SCENE_FILE, 428);
            NuFileEndBlkRead(file);
        }
    }
}

/* Read a set of materials from an IFF scene file and update their scene texture IDs. */
void ReadNuIFFMaterialSet(NUFILE file, NUSCENE *scene)
{
    int count;
    int i;
    NUMTL *mtl;

    NuDebugMsgProlog(SCENE_FILE, 443)("Reading Material set...");
    count = NuFileReadInt(file);
    if (count != 0) {
        scene->mtls = NuMemAllocFn(count * sizeof(NUMTL *), SCENE_FILE, 452);
        scene->nummtls = count;
        for (i = 0; i < count; i++) {
            mtl = NuMtlRead(file);
            scene->mtls[i] = mtl;
            if (show_strip) {
                mtl->tid = -1;
            }
        }
        NuSceneMtlUpdate(scene);
    }
}

/* Read the game scene's spline set and unpack each spline's control points. */
void ReadNuIFFGSplineSet(NUFILE file, NUGSCENE *gscene)
{
    int datasize;
    int i, j;
    VARIPTR src;
    VARIPTR dst;

    NuDebugMsgProlog(SCENE_FILE, 524)("Reading Spline set...");
    gscene->numsplines = NuFileReadInt(file);
    datasize = NuFileReadInt(file);
    if (gscene->numsplines != 0) {
        gscene->splinedata = NuMemAllocFn(datasize, SCENE_FILE, 534);
        src.voidptr = gscene->splinedata;
        NuFileRead(file, src.voidptr, datasize);
        gscene->splines = NuMemAllocFn(gscene->numsplines * sizeof(NUGSPLINE), SCENE_FILE, 536);
        for (i = 0; i < gscene->numsplines; i++) {
            gscene->splines[i].len = *src.s32++;
            gscene->splines[i].name = gscene->nametable + *src.s32++;
            gscene->splines[i].ptsize = FindSplinePtSize(gscene->splines[i].name);
            gscene->splines[i].pts = NuMemAllocFn(gscene->splines[i].ptsize * gscene->splines[i].len, SCENE_FILE, 544);
            dst.voidptr = gscene->splines[i].pts;
            for (j = 0; j < gscene->splines[i].len; j++) {
                *dst.vec3 = *src.vec3++;
                dst.s8 += gscene->splines[i].ptsize;
            }
        }
    }
}

/* Read a geometry object (mesh or face-on) from an IFF file and build its PS2 render streams. */
NUGOBJ *ReadNuIFFGeom(NUFILE file, NUMTL **mtls)
{
    NUVEC origin;
    int flags;
    NUGOBJ *gobj;
    NUGOBJ *prev;
    int i, j;
    int count;

    memset(&origin, 0, sizeof(NUVEC));
    flags = NuFileReadInt(file);
    /* The original keeps the loop and link code even though it reads only one object. */
    prev = NULL;
    for (i = 0; i < 1; i++) {
        gobj = NuGobjCreate();
        gobj->flags = flags;
        gobj->type = NuFileReadInt(file);
        switch (gobj->type) {
        case NUGOBJ_MESH:
            NuFileRead(file, &gobj->origin, sizeof(NUVEC));
            count = NuFileReadInt(file);
            for (j = 0; j < count; j++) {
                NUGEOM *geom = NuGeomCreate();
                geom->mtl_id = NuFileReadInt(file);
                geom->mtl = mtls[geom->mtl_id];
                ReadNuIFFGeomVtx(file, geom);
                ReadNuIFFGeomCntrl(file, geom);
                ReadNuIFFGeomPrim(file, geom);
                ReadNuIFFGeomSkin(file, geom);
                ReadNuIFFBlendShape(file, geom);
                NuGobjAddGeom(gobj, geom);
            }
            break;
        case NUGOBJ_FACEON:
            count = NuFileReadInt(file);
            for (j = 0; j < count; j++) {
                NUFACEONGEOM *faceon;
                gobj->origin = origin;
                faceon = NuFaceOnGeomCreate();
                faceon->mtl_id = NuFileReadInt(file);
                faceon->mtl = mtls[faceon->mtl_id];
                ReadNuIFFFaceOnGeom(file, faceon);
                NuGobjAddFaceOnGeom(gobj, faceon);
            }
            break;
        }
        NuGobjCalcDims(gobj);
        if (gobj->geom != NULL) {
            if (gobj->geom->skin == NULL) {
                int tricnt = info_tricount + info_tristripcount;
                NuPs2CreateRenderStream(gobj);
                NuPs2CreateFaceOn(gobj);
                gobj->colourref_size = (info_tricount + info_tristripcount) - tricnt;
            }
        } else {
            NuPs2CreateFaceOn(gobj);
        }
        NuPs2CreateSkin(gobj);
        if (prev != NULL) {
            prev->next_gobj = gobj;
        }
        prev = gobj;
    }
    return gobj;
}

/* Read vertex data for a mesh geometry and swap diffuse red and blue colour channels. */
void ReadNuIFFGeomVtx(NUFILE file, NUGEOM *geom)
{
    int count;
    int size;
    NUVTX_TC1 *vtx;
    int i;
    RGBA src, dst;

    count = NuFileReadInt(file);
    if (count != 0) {
        size = count * sizeof(NUVTX_TC1);
        vtx = NuMemAllocFn(size, SCENE_FILE, 760);
        geom->vtxptr = vtx;
        geom->vtxcnt = count;
        geom->vtxmax = count;
        if (vtx == NULL) {
            NuErrorProlog(SCENE_FILE, 767)("ReadNuIFFGeomVtx : Lock VB failed!");
        }
        NuFileRead(file, vtx, size);
        for (i = 0; i < count; i++) {
            src.all = vtx[i].diffuse;
            dst.comp.r = src.comp.b;
            dst.comp.g = src.comp.g;
            dst.comp.b = src.comp.r;
            dst.comp.a = src.comp.a;
            vtx[i].diffuse = dst.all;
        }
    }
}

/* Read Bezier control points for a mesh geometry. */
void ReadNuIFFGeomCntrl(NUFILE file, NUGEOM *geom)
{
    int size;

    geom->ncntrl_pts = NuFileReadInt(file);
    if (geom->ncntrl_pts != 0) {
        size = geom->ncntrl_pts * sizeof(NUVEC);
        geom->cntrl_pts = NuMemAllocFn(size, SCENE_FILE, 799);
        NuFileRead(file, geom->cntrl_pts, size);
    }
}

/* Read a face-on billboard geometry block from an IFF file. */
void ReadNuIFFFaceOnGeom(NUFILE file, NUFACEONGEOM *faceon)
{
    int size;

    faceon->nfaceons = NuFileReadInt(file);
    faceon->faceon_type = NuFileReadInt(file);
    faceon->faceon_radius = NuFileReadFloat(file);
    size = faceon->nfaceons * sizeof(NUFACEON);
    faceon->faceons = NuMemAllocFn(size, SCENE_FILE, 817);
    NuFileRead(file, faceon->faceons, size);
}

/* Read a triangle or triangle-strip primitive index array and attach it to a geometry. */
void ReadNuIFFGeomTri(NUFILE file, NUGEOM *geom, NUPRIMTYPE type)
{
    int count;
    NUPRIM *prim;

    count = NuFileReadInt(file);
    prim = NuPrimCreate(count, type);
    NuFileRead(file, prim->vid, count * sizeof(WORD));
    NuGeomAddPrim(geom, prim);
}

/* Read vertex skinning data (per-vertex skin info or skin weight blocks) for a geometry. */
void ReadNuIFFGeomSkin(NUFILE file, NUGEOM *geom)
{
    int count;
    int i, j;
    int size;
    NUSKIN *skin;

    count = NuFileReadInt(file);
    if (count != 0) {
        if (NuFileReadChar(file) != 0) {
            size = geom->vtxcnt * sizeof(NUVTXSKININFO);
            geom->vtxskininfo = NuMemAllocFn(size, SCENE_FILE, 895);
            NuFileRead(file, geom->vtxskininfo, size);
        } else {
            for (i = 0; i < count; i++) {
                skin = NuMemAllocFn(sizeof(NUSKIN), SCENE_FILE, 906);
                memset(skin, 0, sizeof(NUSKIN));
                skin->vtxoffset = NuFileReadInt(file);
                skin->vtxcnt = NuFileReadInt(file);
                skin->mtxcnt = NuFileReadInt(file);
                skin->mtxid = NuMemAllocFn(skin->mtxcnt * sizeof(int), SCENE_FILE, 911);
                for (j = 0; j < skin->mtxcnt; j++) {
                    skin->mtxid[j] = NuFileReadInt(file);
                }
                size = sizeof(float) * skin->vtxcnt * skin->mtxcnt;
                skin->weights = NuMemAllocFn(size, SCENE_FILE, 915);
                NuFileRead(file, skin->weights, size);
                NuGeomAddSkin(geom, skin);
            }
        }
    }
}

/* Read blend-shape morph targets and vertex offset tables for a geometry. */
void ReadNuIFFBlendShape(NUFILE file, NUGEOM *geom)
{
    int nblends;
    int size;
    int i;
    int offset;

    nblends = NuFileReadInt(file);
    if (nblends != 0) {
        geom->blendgeom = NuMemAllocFn(sizeof(NUBLENDGEOM), SCENE_FILE, 931);
        memset(geom->blendgeom, 0, sizeof(NUBLENDGEOM));
        geom->blendgeom->nblends = nblends;
        geom->blendgeom->blend_offsets = NuMemAllocFn(nblends * sizeof(NUVEC *), SCENE_FILE, 935);
        memset(geom->blendgeom->blend_offsets, 0, nblends * sizeof(NUVEC *));
        geom->blendgeom->ix = NuMemAllocFn(nblends * sizeof(int), SCENE_FILE, 939);
        NuFileRead(file, geom->blendgeom->ix, nblends * sizeof(int));
        size = NuFileReadInt(file);
        geom->blendgeom->offsets = NuMemAllocFn(size, SCENE_FILE, 944);
        NuFileRead(file, geom->blendgeom->offsets, size);
        offset = 0;
        for (i = 0; i < nblends; i++) {
            if (NuFileReadChar(file) != 0) {
                geom->blendgeom->blend_offsets[i] = &geom->blendgeom->offsets[offset];
                offset += geom->vtxcnt;
            }
        }
    }
}

/* Read a Bezier-triangle primitive index array and attach it to a geometry. */
void ReadNuIFFGeomBezTri(NUFILE file, NUGEOM *geom)
{
    int count;
    NUPRIM *prim;

    count = NuFileReadInt(file);
    prim = NuPrimCreate(count, NUPT_BEZTRI);
    NuFileRead(file, prim->vid, count * sizeof(WORD));
    NuGeomAddPrim(geom, prim);
}

/* Read the game scene's instance index array from an IFF file. */
void ReadNuIFFInstIndexArray(NUFILE file, NUGSCENE *gscene)
{
    int size;

    gscene->numinstanceixs = NuFileReadInt(file);
    size = gscene->numinstanceixs * sizeof(short);
    if (size != 0) {
        gscene->instanceixs = NuMemAllocFn(size, SCENE_FILE, 1073);
        NuFileRead(file, gscene->instanceixs, size);
    }
}

/* Read the instance animation data library for a game scene from an IFF file. (guess: helper name) */
static void ReadNuIFFAnimLibrary(NUFILE file, NUGSCENE *gscene)
{
    unsigned char count;
    unsigned char i;

    count = NuFileReadChar(file);
    if (count != 0) {
        gscene->instanimdata = NuMemAllocFn(count * sizeof(NUANIMDATA *), SCENE_FILE, 506);
        memset(gscene->instanimdata, 0, count * sizeof(NUANIMDATA *));
        for (i = 0; i < count; i++) {
            if (NuFileReadChar(file) != 0) {
                gscene->instanimdata[i] = NuAnimDataRead(file);
            }
        }
    }
}

/* Log an unrecognized IFF block FourCC while reading a scene file. */
inline void ReadNuIFFUnknown(NUFILE file, int blk)
{
    NuDebugMsgProlog(SCENE_FILE, 1021)(
        "Unknown block type %c%c%c%c",
        blk & 0xff,
        (blk >> 8) & 0xff,
        (blk >> 16) & 0xff,
        (blk >> 24) & 0xff);
}

/* Read a set of geometry objects from an IFF file into a scene. */
inline void ReadNuIFFGobjSet(NUFILE file, NUSCENE *scene)
{
    int count;
    int i;

    NuDebugMsgProlog(SCENE_FILE, 562)("Reading geometry set header...");
    count = NuFileReadInt(file);
    if (scene->gobjs != NULL) {
        NuErrorProlog(SCENE_FILE, 569)("ReadNuIFFGobjSet : Object already defined!");
    }
    scene->gobjs = NuMemAllocFn(count * sizeof(NUGOBJ *), SCENE_FILE, 570);
    memset(scene->gobjs, 0, count * sizeof(NUGOBJ *));
    scene->numgobjs = 0;
    for (i = 0; i < count; i++) {
        ReadNuIFFGeomDef(file, scene);
    }
}

/* Read scene instances and optional per-instance animation blocks from an IFF file. */
inline int ReadNuIFFInstSet(NUFILE file, NUINSTANCE **instances, NUINSTANIM **instanimblock)
{
    int count;
    int animcount;
    int i;
    NUINSTANCE *inst;
    NUINSTANIM *anim;

    count = NuFileReadInt(file);
    *instances = NuMemAllocFn(count * sizeof(NUINSTANCE), SCENE_FILE, 1039);
    NuFileRead(file, *instances, count * sizeof(NUINSTANCE));
    animcount = NuFileReadInt(file);
    if (animcount != 0) {
        anim = NuMemAllocFn(animcount * sizeof(NUINSTANIM), SCENE_FILE, 1046);
        NuFileRead(file, anim, animcount * sizeof(NUINSTANIM));
        if (instanimblock != NULL) {
            *instanimblock = anim;
        }
        for (i = 0; i < count; i++) {
            inst = &(*instances)[i];
            if (inst->anim != NULL) {
                inst->anim = anim++;
                inst->anim->mtx = inst->mtx;
            }
        }
    }
    return count;
}

/* Read a game scene's IFF blocks into a NUGSCENE structure. */
void ReadNuIFFGScene(NUFILE file, NUGSCENE *gscene)
{
    NUSCENE scene;
    int blk;
    int i;

    memset(&scene, 0, sizeof(NUSCENE));
    while ((blk = NuFileBeginBlkRead(file, 0)) != 0) {
        switch (blk) {
        case IFF_TST0:
            ReadNuIFFTextureSet(file, &scene);
            gscene->tids = NuMemAllocFn(scene.numtids * sizeof(int), SCENE_FILE, 1125);
            for (i = 0; i < scene.numtids; i++) {
                gscene->tids[i] = scene.tids[i];
            }
            gscene->numtid = scene.numtids;
            break;
        case IFF_MS00:
            ReadNuIFFMaterialSet(file, &scene);
            gscene->mtls = scene.mtls;
            gscene->nummtl = scene.nummtls;
            break;
        case IFF_GST0:
            ReadNuIFFGobjSet(file, &scene);
            break;
        case IFF_INST:
            gscene->numinstance = ReadNuIFFInstSet(file, &gscene->instances, &gscene->instanimblock);
            break;
        case IFF_INID:
            ReadNuIFFInstIndexArray(file, gscene);
            break;
        case IFF_NTBL:
            gscene->nametable = ReadNuIFFNameTable(file, NULL);
            break;
        case IFF_SST0:
            ReadNuIFFGSplineSet(file, gscene);
            break;
        case IFF_ALIB:
            ReadNuIFFAnimLibrary(file, gscene);
            break;
        case IFF_TAS0:
            ReadNuIFFTexAnimSet(file, gscene, scene.tids);
            break;
        default:
            ReadNuIFFUnknown(file, blk);
            break;
        }
        NuFileEndBlkRead(file);
    }
    if (scene.tids != NULL) {
        NuMemFreeFn(scene.tids, SCENE_FILE, 1152);
    }
    gscene->numgobj = scene.numgobjs;
    gscene->gobjs = scene.gobjs;
    scene.tids = NULL;
}

/* Load a scene file by path, allocating its NUSCENE and NUGSCENE structures. */
NUSCENE *NuSceneLoad(char *filename)
{
    NUFILE file;
    NUSCENE *scene;
    int blk;

    scene = NULL;
    file = NuFileOpen(filename, NUFILE_READ);
    if (file != 0) {
        NuDebugMsgProlog(SCENE_FILE, 1178)("Reading scene file %s...", strlwr(filename));
        blk = NuFileBeginBlkRead(file, 0);
        scene = NuMemAllocFn(sizeof(NUSCENE), SCENE_FILE, 1181);
        memset(scene, 0, sizeof(NUSCENE));
        switch (blk) {
        case IFF_NU20:
            NuErrorProlog(SCENE_FILE, 1188)("NuScene no longer supported.");
            for (;;) {
            }
        case IFF_GSC0:
            scene->gscene = NuMemAllocFn(sizeof(NUGSCENE), SCENE_FILE, 1193);
            memset(scene->gscene, 0, sizeof(NUGSCENE));
            ReadNuIFFGScene(file, scene->gscene);
            break;
        }
        NuFileClose(file);
    } else {
        NuDebugMsgProlog(SCENE_FILE, 1202)("Failed to open scene file %s!", strlwr(filename));
    }
    return scene;
}

/* Destroy a game scene and free all of its textures, materials, geometry, and tables. */
void NuGSceneDestroy(NUGSCENE *gscene)
{
    int i;

    for (i = 0; i < gscene->numtid; i++) {
        NuTexDestroy(gscene->tids[i]);
    }
    NuMemFreeFn(gscene->tids, SCENE_FILE, 1221);
    for (i = 0; i < gscene->nummtl; i++) {
        NuMtlDestroy(gscene->mtls[i]);
    }
    NuMemFreeFn(gscene->mtls, SCENE_FILE, 1226);
    for (i = 0; i < gscene->numgobj; i++) {
        NuGobjDestroy(gscene->gobjs[i]);
    }
    NuMemFreeFn(gscene->gobjs, SCENE_FILE, 1231);
    if (gscene->instances != NULL) {
        NuMemFreeFn(gscene->instances, SCENE_FILE, 1235);
    }
    /* The original checks the same field again after the first free. */
    if (gscene->instances != NULL) {
        NuMemFreeFn(gscene->instances, SCENE_FILE, 1239);
    }
    if (gscene->instanimblock != NULL) {
        NuMemFreeFn(gscene->instanimblock, SCENE_FILE, 1243);
    }
    if (gscene->instanimdata != NULL) {
        NuMemFreeFn(gscene->instanimdata, SCENE_FILE, 1246);
    }
    if (gscene->numsplines != 0) {
        NuMemFreeFn(gscene->splinedata, SCENE_FILE, 1251);
        NuMemFreeFn(gscene->splines, SCENE_FILE, 1252);
    }
    if (gscene->nametable != NULL) {
        NuMemFreeFn(gscene->nametable, SCENE_FILE, 1257);
    }
    if (gscene->specials != NULL) {
        NuMemFreeFn(gscene->exspecials, SCENE_FILE, 1261);
    }
    for (i = 0; i < gscene->numtexanims; i++) {
        NuTexAnimDestroy(&gscene->texanims[i]);
    }
    NuMemFreeFn(gscene->texanims, SCENE_FILE, 1266);
    NuMemFreeFn(gscene->texanim_tids, SCENE_FILE, 1267);
    NuMemFreeFn(gscene, SCENE_FILE, 1270);
}

/* Destroy a scene, its owned resources, and any attached game scene. */
void NuSceneDestroy(NUSCENE *scene)
{
    int i;

    NuMemFreeFn(scene->names, SCENE_FILE, 1282);
    NuMemFreeFn(scene->nodes, SCENE_FILE, 1283);
    NuMemFreeFn(scene->strings, SCENE_FILE, 1284);
    if (scene->tids != NULL) {
        for (i = 0; i < scene->numtids; i++) {
            NuTexDestroy(scene->tids[i]);
        }
        NuMemFreeFn(scene->tids, SCENE_FILE, 1291);
    }
    for (i = 0; i < scene->nummtls; i++) {
        NuMtlDestroy(scene->mtls[i]);
    }
    if (scene->mtls != NULL) {
        NuMemFreeFn(scene->mtls, SCENE_FILE, 1297);
    }
    for (i = 0; i < scene->numgobjs; i++) {
        NuGobjDestroy(scene->gobjs[i]);
    }
    if (scene->gobjs != NULL) {
        NuMemFreeFn(scene->gobjs, SCENE_FILE, 1303);
    }
    if (scene->splines != NULL) {
        NuMemFreeFn(scene->splines, SCENE_FILE, 1307);
    }
    if (scene->spline_cvs != NULL) {
        NuMemFreeFn(scene->spline_cvs, SCENE_FILE, 1309);
    }
    if (scene->gscene != NULL) {
        NuGSceneDestroy(scene->gscene);
    }
    NuMemFreeFn(scene, SCENE_FILE, 1318);
}

/* Resolve scene texture IDs and chained material pointers, then update each material. */
void NuSceneMtlUpdate(NUSCENE *scene)
{
    int i;
    NUMTL *mtl;

    for (i = 0; i < scene->nummtls; i++) {
        mtl = scene->mtls[i];
        if (mtl->tid == -1) {
            mtl->tid = 0;
        } else {
            mtl->tid = scene->tids[mtl->tid];
        }
        if (mtl->next != NULL) {
            mtl->next = scene->mtls[(int)mtl->next - 1];
        }
        if (!NuMtlReadEvent(scene->mtls[i])) {
            NuMtlUpdate(scene->mtls[i]);
        }
    }
}

/* Read a string name table from an IFF file and optionally return its byte size. */
char *ReadNuIFFNameTable(NUFILE file, int *size)
{
    int len;
    char *table;

    len = NuFileReadInt(file);
    table = NuMemAllocFn(len, SCENE_FILE, 1331);
    NuFileRead(file, table, len);
    if (size != NULL) {
        *size = len;
    }
    return table;
}

/* Read one geometry object definition from an IFF file and append it to a scene. */
void ReadNuIFFGeomDef(NUFILE file, NUSCENE *scene)
{
    scene->gobjs[scene->numgobjs++] = ReadNuIFFGeom(file, scene->mtls);
}

/* Read all primitive index lists for a mesh geometry from an IFF file. */
void ReadNuIFFGeomPrim(NUFILE file, NUGEOM *geom)
{
    int count;
    int i;

    count = NuFileReadInt(file);
    if (count != 0) {
        for (i = 0; i < count; i++) {
            switch (NuFileReadInt(file)) {
            case NUPT_NDXTRI:
                ReadNuIFFGeomTri(file, geom, NUPT_NDXTRI);
                break;
            case NUPT_NDXTRISTRIP:
                ReadNuIFFGeomTri(file, geom, NUPT_NDXTRISTRIP);
                break;
            case NUPT_BEZTRI:
                ReadNuIFFGeomBezTri(file, geom);
                break;
            default:
                NuErrorProlog(SCENE_FILE, 844)("Unknown primitive type");
                break;
            }
        }
    }
}
