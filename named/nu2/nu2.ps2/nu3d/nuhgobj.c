#include "nu3d.h"

#define HGO_FILE "..\\nu2.ps2\\nu3d\\nuhgobj.c"
static int ghg_version = 0;

#define GHG_POSITION(cursor,base) ((cursor).intaddr - (unsigned int)(base))
#define GHG_OFFSET(p,base) ((void *)((char *)(p) - (base)))
#define GHG_ADDRESS(base,offset) ((void *)((base) + (int)(offset)))
#define GHG_MOVE(p,base,source) ((void *)((char *)(p) + ((unsigned int)(base) - (source)->data_start.intaddr)))
#define GHG_FIXUP(p,base) ((void *)((unsigned int)(p) + (unsigned int)(base)))
#define GHG_RELOCATE(p,base,source) \
    ((void *)((unsigned int)(p) + (unsigned int)(base) - (source)->data_start.intaddr))
#define MAG_SQR(v) ((v).x * (v).x + (v).y * (v).y + (v).z * (v).z)
#define SQUARE(x) ((x) * (x))

static void ReadNuIFFHGobj(NUFILE file, NUHGOBJ *obj);
static void ReadNuIFFHGobjSet(NUFILE file, NUHGOBJ *obj);
static void ReadNuIFFCollideData(NUFILE file, NUHGOBJ *obj);

/* Create a dynamic object, initially without any attached resources. */
static inline NUHGOBJ *newHGobj(void)
{
    NUHGOBJ *obj = NuMemAllocFn(sizeof(*obj), HGO_FILE, 265);

    memset(obj, 0, sizeof(*obj));
    obj->loadtype = HG_DYNAMIC;
    obj->tbrdist = 1.0f;
    return obj;
}

/* Resolve geometry offsets, material indices and embedded skin packets. */
static inline void fixupGobj(char *base, NUGOBJ *obj, NUHGOBJ *owner)
{
    NUGEOM *geom;

    while (obj) {
        if (obj->geom) {
            obj->geom = (NUGEOM *)((char *)obj->geom + (int)base);
            geom = obj->geom;
            while (geom) {
                geom->mtl = owner->mtls[(int)geom->mtl];
                if (geom->dmastream)
                    geom->dmastream = (char *)geom->dmastream + (int)base;
                if (geom->skindma) {
                    geom->skindma = (char *)geom->skindma + (int)base;
                    NuCvtSknInstFix(geom->skindma);
                }
                if (geom->next) {
                    geom->next = (NUGEOM *)((char *)geom->next + (int)base);
                    geom = geom->next;
                } else {
                    geom = NULL;
                }
            }
        }
        if (obj->next_gobj) {
            obj->next_gobj = (NUGOBJ *)((char *)obj->next_gobj + (int)base);
            obj = obj->next_gobj;
        } else {
            obj = NULL;
        }
    }
}

/* Relocate the object and geometry chains after a block move. */
static inline void relocateGobj(char *base, char *old, NUGOBJ *obj)
{
    NUGEOM *geom;

    while (obj) {
        if (obj->geom) {
            obj->geom = (NUGEOM *)((char *)obj->geom + (base - old));
            geom = obj->geom;
            while (geom) {
                if (geom->mtl)
                    geom->mtl = (NUMTL *)((char *)geom->mtl + (base - old));
                if (geom->dmastream)
                    geom->dmastream = (char *)geom->dmastream + (base - old);
                if (geom->skindma) {
                    geom->skindma = (char *)geom->skindma + (base - old);
                    NuCvtSknInstRelocate(geom->skindma, base - old);
                }
                if (geom->next) {
                    geom->next = (NUGEOM *)((char *)geom->next + (base - old));
                    geom = geom->next;
                } else {
                    geom = NULL;
                }
            }
        }
        if (obj->next_gobj) {
            obj->next_gobj = (NUGOBJ *)((char *)obj->next_gobj + (base - old));
            obj = obj->next_gobj;
        } else {
            obj = NULL;
        }
    }
}

/* Release the separately allocated geometry, shadow, animation and resource arrays. */
static void NuHGobjDestroyDynamic(NUHGOBJ *obj)
{
    NUSHADOWDATA *shadow;
    int i, j;

    if (obj->texanims)
        NuTexAnimRemoveList(obj->texanims);
    if (obj->shadow_data) {
        for (shadow = obj->shadow_data; shadow->joint != NU_INDEX_NONE; shadow++) {
            if (shadow->ellipsoids)
                NuMemFreeFn(shadow->ellipsoids, HGO_FILE, 290);
            if (shadow->cylinders)
                NuMemFreeFn(shadow->cylinders, HGO_FILE, 293);
            if (shadow->shadow_meshes) {
                while (shadow->nshadow_meshes) {
                    shadow->nshadow_meshes--;
                    if (shadow->shadow_meshes[shadow->nshadow_meshes].normals)
                        NuMemFreeFn(shadow->shadow_meshes[shadow->nshadow_meshes].normals, HGO_FILE, 299);
                    if (shadow->shadow_meshes[shadow->nshadow_meshes].verts)
                        NuMemFreeFn(shadow->shadow_meshes[shadow->nshadow_meshes].verts, HGO_FILE, 301);
                }
                NuMemFreeFn(shadow->shadow_meshes, HGO_FILE, 303);
            }
        }
        NuMemFreeFn(obj->shadow_data, HGO_FILE, 307);
    }
    if (obj->string_table)
        NuMemFreeFn(obj->string_table, HGO_FILE, 311);
    if (obj->joints)
        NuMemFreeFn(obj->joints, HGO_FILE, 313);
    if (obj->T)
        NuMemFreeFn(obj->T, HGO_FILE, 315);
    if (obj->INV_WT)
        NuMemFreeFn(obj->INV_WT, HGO_FILE, 317);
    if (obj->layers) {
        for (i = 0; i < obj->num_layers; i++) {
            if (obj->layers[i].gobjs) {
                for (j = 0; j < obj->num_joints; j++)
                    if (obj->layers[i].gobjs[j])
                        NuGobjDestroy(obj->layers[i].gobjs[j]);
                NuMemFreeFn(obj->layers[i].gobjs, HGO_FILE, 330);
            }
            if (obj->layers[i].blend_gobjs) {
                for (j = 0; j < obj->num_joints; j++)
                    if (obj->layers[i].blend_gobjs[j])
                        NuGobjDestroy(obj->layers[i].blend_gobjs[j]);
                NuMemFreeFn(obj->layers[i].blend_gobjs, HGO_FILE, 340);
            }
            if (obj->layers[i].skin_gobj)
                NuGobjDestroy(obj->layers[i].skin_gobj);
            if (obj->layers[i].blend_skin_gobj)
                NuGobjDestroy(obj->layers[i].blend_skin_gobj);
        }
        NuMemFreeFn(obj->layers, HGO_FILE, 348);
    }
    if (obj->mtls) {
        for (i = 0; i < obj->nummtl; i++) {
            while (obj->mtls[i]->next)
                NuMtlDetachMtl(obj->mtls[i]);
            NuMtlDestroy(obj->mtls[i]);
        }
        NuMemFreeFn(obj->mtls, HGO_FILE, 359);
    }
    if (obj->tids) {
        for (i = 0; i < obj->numtid; i++)
            NuTexDestroy(obj->tids[i]);
        NuMemFreeFn(obj->tids, HGO_FILE, 367);
    }
    if (obj->texanims)
        NuTexAnimRemoveList(obj->texanims);
    for (i = 0; i < obj->numtexanims; i++)
        NuTexAnimDestroy(&obj->texanims[i]);
    if (obj->texanims)
        NuMemFreeFn(obj->texanims, HGO_FILE, 376);
    if (obj->texanim_tids)
        NuMemFreeFn(obj->texanim_tids, HGO_FILE, 379);
    if (obj->poi_ixs)
        NuMemFreeFn(obj->poi_ixs, HGO_FILE, 382);
    if (obj->joint_ixs)
        NuMemFreeFn(obj->joint_ixs, HGO_FILE, 385);
    if (obj->points_of_interest)
        NuMemFreeFn(obj->points_of_interest, HGO_FILE, 388);
    if (obj->collision_data)
        NuMemFreeFn(obj->collision_data, HGO_FILE, 391);
    NuMemFreeFn(obj, HGO_FILE, 393);
}

/* Destroy dynamic objects or release the resources of a buffered object. */
void NuHGobjDestroy(NUHGOBJ *obj)
{
    int i;

    if (!obj)
        return;
    switch (obj->loadtype & HG_LOAD_MASK) {
    case HG_DYNAMIC:
    default:
        NuHGobjDestroyDynamic(obj);
        return;
    case HG_BUFFER:
        if (obj->texanims)
            NuTexAnimRemoveList(obj->texanims);
        for (i = 0; i < obj->nummtl; i++) {
            while (obj->mtls[i]->next)
                NuMtlDetachMtl(obj->mtls[i]);
            NuMtlDestroy(obj->mtls[i]);
        }
        for (i = 0; i < obj->numtid; i++)
            NuTexDestroy(obj->tids[i]);
        break;
    }
}

/* Load a hierarchical object from an IFF file in temporary memory. */
NUHGOBJ *NuHGobjLoad(char *name)
{
    NUHGOBJ *obj = NULL;
    int size = NuFileSize(name);
    void *data = NuMemAllocFn(size, HGO_FILE, 456);
    NUFILE file;

    if (data) {
        size = NuFileLoadBuffer(name, data, size);
        file = NuMemFileOpen(data, size, NUFILE_READ);
        if (file) {
            NuDebugMsgProlog(HGO_FILE, 465)("Reading scene file %s...", strlwr(name));
            NuFileBeginBlkRead(file, NU_HGO_FILE);
            obj = newHGobj();
            ReadNuIFFHGobj(file, obj);
            NuFileEndBlkRead(file);
            NuFileClose(file);
        } else {
            NuDebugMsgProlog(HGO_FILE, 475)("Failed to open HGO file %s!", strlwr(name));
        }
        NuMemFreeFn(data, HGO_FILE, 477);
    } else {
        NuErrorProlog(HGO_FILE, 480)("Unable to allocate %d bytes", size);
    }
    return obj;
}

/* Read the object and its resource blocks using the scene readers. */
static void ReadNuIFFHGobj(NUFILE file, NUHGOBJ *obj)
{
    NUSCENE scene;
    NUGSCENE gscene;
    int tag;

    memset(&scene, 0, sizeof(scene));
    memset(&gscene, 0, sizeof(gscene));
    /* The original explicitly resets both tables after the bulk clears. */
    scene.numtids = 0;
    scene.tids = NULL;
    scene.nummtls = 0;
    scene.mtls = NULL;
    while ((tag = NuFileBeginBlkRead(file, 0)) != 0) {
        switch (tag) {
        case NU_NAMES:
            obj->string_table = ReadNuIFFNameTable(file, &obj->string_table_size);
            break;
        case NU_TEXTURES:
            ReadNuIFFTextureSet(file, &scene);
            obj->numtid = scene.numtids;
            obj->tids = NuMemAllocFn(scene.numtids * sizeof(int), HGO_FILE, 532);
            /* Reuse the block local as the copy index, matching the original's $a1 allocation. */
            for (tag = 0; tag < scene.numtids; tag++)
                obj->tids[tag] = scene.tids[tag];
            break;
        case NU_MATERIALS:
            ReadNuIFFMaterialSet(file, &scene);
            gscene.mtls = obj->mtls = scene.mtls;
            gscene.nummtl = obj->nummtl = scene.nummtls;
            break;
        case NU_HGO_SET:
            ReadNuIFFHGobjSet(file, obj);
            break;
        case NU_COLLISIONS:
            ReadNuIFFCollideData(file, obj);
            break;
        case NU_TEXANIMS:
            gscene.nametable = obj->string_table;
            ReadNuIFFTexAnimSet(file, &gscene, scene.tids);
            obj->texanim_tids = gscene.texanim_tids;
            obj->texanims = gscene.texanims;
            obj->numtexanims = gscene.numtexanims;
            break;
        default:
            ReadNuIFFUnknown(file);
            break;
        }
        NuFileEndBlkRead(file);
    }
    if (scene.tids)
        NuMemFreeFn(scene.tids, HGO_FILE, 566);
    scene.tids = NULL;
}

/* Read joints, layer geometry, attachment points, shadows and bounding volumes. */
static void ReadNuIFFHGobjSet(NUFILE file, NUHGOBJ *obj)
{
    int i, j, name, count, size;
    NUSHADOWDATA *shadow;

    obj->num_joints = NuFileReadChar(file);
    if (obj->num_joints) {
        obj->joints = NuMemAllocFn(obj->num_joints * sizeof(*obj->joints), HGO_FILE, 597);
        memset(obj->joints, 0, obj->num_joints * sizeof(*obj->joints));
        obj->T = NuMemAllocFn(obj->num_joints * sizeof(*obj->T), HGO_FILE, 599);
        memset(obj->T, 0, obj->num_joints * sizeof(*obj->T));
        obj->INV_WT = NuMemAllocFn(obj->num_joints * sizeof(*obj->INV_WT), HGO_FILE, 601);
        memset(obj->INV_WT, 0, obj->num_joints * sizeof(*obj->INV_WT));
        for (i = 0; i < obj->num_joints; i++) {
            NuFileRead(file, &obj->joints[i].flags, 1);
            NuFileRead(file, &obj->T[i], sizeof(NUMTX));
            NuFileRead(file, &obj->INV_WT[i], sizeof(NUMTX));
            NuFileRead(file, &obj->joints[i].orient, sizeof(NUMTX));
            NuFileRead(file, &obj->joints[i].locator_offset, sizeof(NUVEC));
            obj->joints[i].parent_ix = NuFileReadChar(file);
            name = NuFileReadInt(file);
            if (name)
                obj->joints[i].name = &obj->string_table[name - 1];
        }
        obj->num_joint_ixs = NuFileReadChar(file);
        if (obj->num_joint_ixs) {
            obj->joint_ixs = NuMemAllocFn(obj->num_joint_ixs, HGO_FILE, 635);
            NuFileRead(file, obj->joint_ixs, obj->num_joint_ixs);
        }
        obj->num_poi_ixs = NuFileReadChar(file);
        if (obj->num_poi_ixs) {
            obj->poi_ixs = NuMemAllocFn(obj->num_poi_ixs, HGO_FILE, 642);
            NuFileRead(file, obj->poi_ixs, obj->num_poi_ixs);
        }
        obj->num_layers = NuFileReadChar(file);
        if (obj->num_layers) {
            obj->layers = NuMemAllocFn(obj->num_layers * sizeof(*obj->layers), HGO_FILE, 652);
            memset(obj->layers, 0, obj->num_layers * sizeof(*obj->layers));
            for (i = 0; i < obj->num_layers; i++) {
                name = NuFileReadInt(file);
                if (name)
                    obj->layers[i].name = &obj->string_table[name - 1];
                if (NuFileReadChar(file)) {
                    obj->layers[i].gobjs = NuMemAllocFn(obj->num_joints * sizeof(*obj->layers[i].gobjs), HGO_FILE, 666);
                    memset(obj->layers[i].gobjs, 0, obj->num_joints * sizeof(*obj->layers[i].gobjs));
                    for (j = 0; j < obj->num_joints; j++)
                        if (NuFileReadChar(file))
                            obj->layers[i].gobjs[j] = ReadNuIFFGeom(file, obj->mtls);
                }
                if (NuFileReadChar(file))
                    obj->layers[i].skin_gobj = ReadNuIFFGeom(file, obj->mtls);
                if (NuFileReadChar(file)) {
                    obj->layers[i].blend_gobjs = NuMemAllocFn(obj->num_joints * sizeof(*obj->layers[i].blend_gobjs), HGO_FILE, 684);
                    memset(obj->layers[i].blend_gobjs, 0, obj->num_joints * sizeof(*obj->layers[i].blend_gobjs));
                    for (j = 0; j < obj->num_joints; j++)
                        if (NuFileReadChar(file))
                            obj->layers[i].blend_gobjs[j] = ReadNuIFFGeom(file, obj->mtls);
                }
                if (NuFileReadChar(file))
                    obj->layers[i].blend_skin_gobj = ReadNuIFFGeom(file, obj->mtls);
            }
        }
        obj->num_points_of_interest = NuFileReadChar(file);
        if (obj->num_points_of_interest) {
            obj->points_of_interest = NuMemAllocFn(obj->num_points_of_interest * sizeof(*obj->points_of_interest), HGO_FILE, 705);
            memset(obj->points_of_interest, 0, obj->num_points_of_interest * sizeof(*obj->points_of_interest));
            for (i = 0; i < obj->num_points_of_interest; i++) {
                obj->points_of_interest[i].parent_joint_ix = NuFileReadChar(file);
                NuFileRead(file, &obj->points_of_interest[i].offset, sizeof(NUMTX));
                name = NuFileReadInt(file);
                if (name)
                    obj->points_of_interest[i].name = &obj->string_table[name - 1];
            }
        }
        count = NuFileReadChar(file);
        if (count) {
            obj->shadow_data = NuMemAllocFn((count + 1) * sizeof(NUSHADOWDATA), HGO_FILE, 729);
            if (!obj->shadow_data)
                NuErrorProlog(HGO_FILE, 732)("failed to alloc shadow data");
            memset(obj->shadow_data, 0, (count + 1) * sizeof(NUSHADOWDATA));
            obj->shadow_data[count].joint = NU_INDEX_NONE;
            for (i = 0; i < count; i++) {
                shadow = &obj->shadow_data[i];
                shadow->ellipsoids = NULL;
                shadow->shadow_meshes = NULL;
                shadow->cylinders = NULL;
                shadow->nellipsoids = NuFileReadChar(file);
                if (shadow->nellipsoids) {
                    size = shadow->nellipsoids * sizeof(*shadow->ellipsoids);
                    shadow->ellipsoids = NuMemAllocFn(size, HGO_FILE, 751);
                    if (!shadow->ellipsoids)
                        NuErrorProlog(HGO_FILE, 753)("failed to alloc shadow ellipsoids");
                    NuFileRead(file, shadow->ellipsoids, size);
                }
                shadow->ncylinders = NuFileReadChar(file);
                if (shadow->ncylinders) {
                    size = shadow->ncylinders * sizeof(*shadow->cylinders);
                    shadow->cylinders = NuMemAllocFn(size, HGO_FILE, 762);
                    if (!shadow->cylinders)
                        NuErrorProlog(HGO_FILE, 764)("failed to alloc shadow cylinders");
                    NuFileRead(file, shadow->cylinders, size);
                }
                shadow->nshadow_meshes = NuFileReadChar(file);
                if (shadow->nshadow_meshes) {
                    size = shadow->nshadow_meshes * sizeof(*shadow->shadow_meshes);
                    shadow->shadow_meshes = NuMemAllocFn(size, HGO_FILE, 773);
                    if (!shadow->shadow_meshes)
                        NuErrorProlog(HGO_FILE, 775)("failed to alloc shadow_meshes");
                    memset(shadow->shadow_meshes, 0, size);
                    for (j = 0; j < shadow->nshadow_meshes; j++) {
                        size = NuFileReadInt(file) * sizeof(NUVEC4);
                        shadow->shadow_meshes[j].normals = NuMemAllocFn(size, HGO_FILE, 783);
                        NuFileRead(file, shadow->shadow_meshes[j].normals, size);
                        size = NuFileReadInt(file) * sizeof(NUVEC4);
                        shadow->shadow_meshes[j].verts = NuMemAllocFn(size, HGO_FILE, 788);
                        NuFileRead(file, shadow->shadow_meshes[j].verts, size);
                    }
                }
                shadow->joint = NuFileReadChar(file);
            }
        }
    }
    obj->sphere_radius = NuFileReadFloat(file);
    obj->sphere_yoff = NuFileReadFloat(file);
    obj->min.x = NuFileReadFloat(file);
    obj->min.y = NuFileReadFloat(file);
    obj->min.z = NuFileReadFloat(file);
    obj->max.x = NuFileReadFloat(file);
    obj->max.y = NuFileReadFloat(file);
    obj->max.z = NuFileReadFloat(file);
    obj->cylinder_yoff = NuFileReadFloat(file);
    obj->cylinder_height = NuFileReadFloat(file);
    obj->cylinder_radius = NuFileReadFloat(file);
    if (obj->min.x == 0.0f && obj->min.y == 0.0f && obj->min.z == 0.0f)
        obj->min.x = obj->min.y = obj->min.z = -1.0f;
    if (obj->max.x == 0.0f && obj->max.y == 0.0f && obj->max.z == 0.0f)
        obj->max.x = obj->max.y = obj->max.z = 1.0f;
}

/* Compute a point of interest transform by ID. */
void NuHGobjPOIMtx(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out)
{
    NUPOINTOFINTEREST *poi;

    poi = &obj->points_of_interest[obj->poi_ixs[id]];
    NuMtxMulVU0(out, &poi->offset, &joints[poi->parent_joint_ix]);
    NuMtxMulVU0(out, out, world);
}

/* Compute a point of interest transform by array index. */
void NuHGobjPOIMtxFromIX(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out)
{
    NUPOINTOFINTEREST *poi;

    poi = &obj->points_of_interest[id];
    NuMtxMulVU0(out, &poi->offset, &joints[poi->parent_joint_ix]);
    NuMtxMulVU0(out, out, world);
}

/* Compute a joint transform by ID. */
void NuHGobjJointMtx(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out)
{
    NuMtxMulVU0(out, &joints[obj->joint_ixs[id]], world);
}

/* Pack a geometry chain with file offsets for the links and both DMA streams. */
char *NuGHGWriteGobj(char *base, char *ptr, NUHGOBJ *owner, NUGOBJ *obj, NUGOBJ **first)
{
    NuGHGObject *previous = NULL, *out;
    NuGHGPart *last, *part;
    NUGEOM *geom;
    VARIPTR cursor;

    cursor.voidptr = ptr;
    *first = NULL;
    while (obj) {
        unsigned int wordMask = ~(sizeof(int) - 1U);

        cursor.intaddr = (cursor.intaddr + sizeof(int) - 1) & wordMask;
        out = cursor.voidptr;
        if (previous)
            previous->next_gobj = GHG_POSITION(cursor, base);
        else
            *first = GHG_OFFSET(cursor.u8, base);
        cursor = (VARIPTR)(void *)(out + 1);
        *out = *(NuGHGObject *)obj;
        out->faceon_geom = 0;
        last = NULL;
        for (geom = obj->geom; geom; geom = geom->next) {
            cursor.intaddr = (cursor.intaddr + sizeof(int) - 1) & wordMask;
            part = cursor.voidptr;
            if (last)
                last->next = GHG_POSITION(cursor, base);
            else
                out->geom = GHG_POSITION(cursor, base);
            cursor = (VARIPTR)(void *)(part + 1);
            part->next = 0;
            part->material = geom->mtl_id;
            if (geom->dmastream) {
                cursor.intaddr = NU_ALIGN16(cursor.intaddr);
                part->dmastream = GHG_POSITION(cursor, base);
                memcpy(cursor.u8, geom->dmastream, geom->dma_len);
                cursor.u8 += geom->dma_len;
            } else {
                part->dmastream = 0;
            }
            if (geom->skindma) {
                cursor.intaddr = NU_ALIGN16(cursor.intaddr);
                part->skindma = GHG_POSITION(cursor, base);
                NuCvtSknInstUnFix(geom->skindma);
                memcpy(cursor.u8, geom->skindma, geom->dma_len);
                NuCvtSknInstFix(geom->skindma);
                cursor.u8 += geom->dma_len;
            } else {
                part->skindma = 0;
            }
            last = part;
        }
        previous = out;
        obj = obj->next_gobj;
    }
    return cursor.voidptr;
}

/* Advance to the next aligned block of native data. */
static inline void alignGHG(VARIPTR *cursor)
{
    ALIGN_BUFFER(cursor);
}

/* Pack a hierarchical object and its native resources into one offset-based file. */
void NuGHGWrite(NUHGOBJ *obj, char *name, int capacity)
{
    char *base = NuMemAllocFn(capacity, HGO_FILE, 1115);
    VARIPTR ptr;
    NuGHGHeader *header;
    int *textureOffsets, *materialOffsets;
    int i, j, k, size;
    NUMTL *mtl;
    NUJOINTDATA *joint;
    NUPOINTOFINTEREST *poi;
    NULAYERDATA *layer;
    NUGOBJ **list;
    NUCOLLISIONDATA *collision;
    NUCOLLISIONHDR *items;
    NUTEXANIMF *anim;
    short *tids;
    NUSHADOWDATA *shadow, *packed;
    NUELLIPSOID *ellipsoids;
    NUCYLINDER *cylinders;
    NUSHADOWMESH *meshes, *mesh, *dst;
    NUVEC4 *vectors;
    int shadows, ellipsoidCount, cylinderCount, meshCount;
    int normalCount, vertexCount, normals;
    NUFILE file;

    if (!base)
        return;
    ptr.voidptr = base;
    header = ptr.voidptr;
    memset(ptr.voidptr, 0, capacity);
    header->version = ghg_version;
    header->tbrdist = obj->tbrdist;
    ptr.u8 += sizeof(*header);
    ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
    header->numtid = obj->numtid;
    textureOffsets = ptr.voidptr;
    if (header->numtid) {
        header->textures = GHG_POSITION(ptr, base);
        ptr.s32 += obj->numtid;
        for (i = 0; i < obj->numtid; i++) {
            alignGHG(&ptr);
            textureOffsets[i] = GHG_POSITION(ptr, base);
            ptr.u8 += NuTexRecoverNativeData(obj->tids[i], ptr.voidptr, capacity);
        }
    }
    NuDebugMsgProlog(HGO_FILE, 1146)("Written Textures %d", GHG_POSITION(ptr, base));

    ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
    header->nummtl = obj->nummtl;
    header->materials = GHG_POSITION(ptr, base);
    materialOffsets = ptr.voidptr;
    ptr.s32 += obj->nummtl;
    for (i = 0; i < obj->nummtl; i++) {
        alignGHG(&ptr);
        mtl = ptr.mtl;
        materialOffsets[i] = (char *)mtl - base;
        *mtl = *obj->mtls[i];
        memset(mtl->sbdata, 0, sizeof(mtl->sbdata));
        mtl->snext = NULL;
        mtl->slast = NULL;
        if (mtl->next) {
            for (j = 0; j < obj->nummtl; j++) {
                if (mtl->next == obj->mtls[j]) {
                    mtl->next = (NUMTL *)(j + 1);
                    break;
                }
            }
        }
        mtl->callback = NULL;
        if (mtl->tid) {
            for (j = 0; j < obj->numtid; j++) {
                if (mtl->tid == obj->tids[j]) {
                    mtl->tid = j + 1;
                    break;
                }
            }
            if (j == obj->numtid)
                mtl->tid = 0;
        }
        ptr.mtl = mtl + 1;
    }
    NuDebugMsgProlog(HGO_FILE, 1193)("Written Materials %d", GHG_POSITION(ptr, base));
    header->string_table = GHG_POSITION(ptr, base);
    header->string_table_size = obj->string_table_size;
    memcpy(ptr.voidptr, obj->string_table, obj->string_table_size);
    ptr.u8 += obj->string_table_size;
    NuDebugMsgProlog(HGO_FILE, 1202)("Written String %d", GHG_POSITION(ptr, base));

    header->num_joints = obj->num_joints;
    alignGHG(&ptr);
    header->joints = GHG_POSITION(ptr, base);
    joint = ptr.voidptr;
    for (i = 0; i < obj->num_joints; i++, joint++) {
        *joint = obj->joints[i];
        joint->name = (char *)(joint->name - obj->string_table + header->string_table);
    }
    ptr.u8 += obj->num_joints * sizeof(*joint);
    alignGHG(&ptr);
    header->T = GHG_POSITION(ptr, base);
    memcpy(ptr.voidptr, obj->T, obj->num_joints * sizeof(NUMTX));
    ptr.mtx44 += obj->num_joints;
    alignGHG(&ptr);
    header->INV_WT = GHG_POSITION(ptr, base);
    memcpy(ptr.voidptr, obj->INV_WT, obj->num_joints * sizeof(NUMTX));
    ptr.mtx44 += obj->num_joints;
    header->num_joint_ixs = obj->num_joint_ixs;
    header->joint_ixs = GHG_POSITION(ptr, base);
    for (i = 0; i < obj->num_joint_ixs; i++)
        *ptr.u8++ = obj->joint_ixs[i];
    NuDebugMsgProlog(HGO_FILE, 1233)("Written Joints %d", GHG_POSITION(ptr, base));

    if (obj->num_poi_ixs) {
        header->num_poi_ixs = obj->num_poi_ixs;
        header->poi_ixs = GHG_POSITION(ptr, base);
        for (i = 0; i < obj->num_poi_ixs; i++)
            *ptr.u8++ = obj->poi_ixs[i];
    }
    if (obj->num_points_of_interest) {
        alignGHG(&ptr);
        header->num_points_of_interest = obj->num_points_of_interest;
        header->points_of_interest = GHG_POSITION(ptr, base);
        poi = ptr.voidptr;
        ptr.u8 += obj->num_points_of_interest * sizeof(*poi);
        for (i = 0; i < obj->num_points_of_interest; i++, poi++) {
            *poi = obj->points_of_interest[i];
            if (poi->name)
                poi->name = (char *)(poi->name - obj->string_table + header->string_table);
        }
    }
    NuDebugMsgProlog(HGO_FILE, 1259)("Written Points of interest %d", GHG_POSITION(ptr, base));

    ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
    header->num_layers = obj->num_layers;
    header->layers = GHG_POSITION(ptr, base);
    layer = ptr.voidptr;
    ptr.u8 += obj->num_layers * sizeof(*layer);
    for (i = 0; i < obj->num_layers; i++, layer++) {
        if (obj->layers[i].name) {
            layer->name = GHG_OFFSET(ptr.u8, base);
            NuStrCpy(ptr.voidptr, obj->layers[i].name);
            ptr.u8 += NuStrLen(obj->layers[i].name) + 1;
        } else {
            layer->name = NULL;
        }
        if (obj->layers[i].gobjs) {
            ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
            layer->gobjs = GHG_OFFSET(ptr.u8, base);
            list = ptr.voidptr;
            ptr.u8 += obj->num_joints * sizeof(*list);
            for (j = 0; j < obj->num_joints; j++)
                ptr.voidptr = NuGHGWriteGobj(base, ptr.voidptr, obj, obj->layers[i].gobjs[j], &list[j]);
        } else {
            layer->gobjs = NULL;
        }
        if (obj->layers[i].blend_gobjs) {
            ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
            layer->blend_gobjs = GHG_OFFSET(ptr.u8, base);
            list = ptr.voidptr;
            ptr.u8 += obj->num_joints * sizeof(*list);
            for (j = 0; j < obj->num_joints; j++)
                ptr.voidptr = NuGHGWriteGobj(base, ptr.voidptr, obj, obj->layers[i].blend_gobjs[j], &list[j]);
        } else {
            layer->blend_gobjs = NULL;
        }
        ptr.voidptr = NuGHGWriteGobj(base, ptr.voidptr, obj, obj->layers[i].skin_gobj, &layer->skin_gobj);
        ptr.voidptr = NuGHGWriteGobj(base, ptr.voidptr, obj, obj->layers[i].blend_skin_gobj, &layer->blend_skin_gobj);
        NuDebugMsgProlog(HGO_FILE, 1309)("Written Layer(%d) %d", i, GHG_POSITION(ptr, base));
    }

    header->sphere_radius = obj->sphere_radius;
    header->sphere_yoff = obj->sphere_yoff;
    header->min = obj->min;
    header->max = obj->max;
    header->cylinder_yoff = obj->cylinder_yoff;
    header->cylinder_height = obj->cylinder_height;
    header->cylinder_radius = obj->cylinder_radius;
    header->collision_data = 0;
    if (obj->collision_data) {
        ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
        header->collision_data = GHG_POSITION(ptr, base);
        collision = ptr.voidptr;
        memcpy(ptr.voidptr, obj->collision_data, sizeof(*collision));
        ptr.u8 += sizeof(*collision);
        collision->hdrs = GHG_OFFSET(ptr.u8, base);
        items = ptr.voidptr;
        memcpy(ptr.voidptr, obj->collision_data->hdrs, obj->collision_data->nitems * sizeof(*items));
        ptr.u8 += obj->collision_data->nitems * sizeof(*items);
        ptr.intaddr = NU_ALIGN(ptr.intaddr, 4);
        for (i = 0; i < obj->collision_data->nitems; i++) {
            items[i].data = GHG_OFFSET(ptr.u8, base);
            if (obj->collision_data->hdrs[i].type == NUCOLLISIONSPHERETYPE) {
                memcpy(ptr.voidptr, obj->collision_data->hdrs[i].data, sizeof(NUCOLLISIONSPHERE));
                ptr.u8 += sizeof(NUCOLLISIONSPHERE);
            }
        }
    }

    header->numtexanims = obj->numtexanims;
    if (obj->numtexanims) {
        alignGHG(&ptr);
        header->texanims = GHG_POSITION(ptr, base);
        anim = ptr.voidptr;
        tids = (short *)(anim + obj->numtexanims);
        for (i = 0; i < obj->numtexanims; i++, anim++) {
            memcpy(anim, &obj->texanims[i], sizeof(NUTEXANIM));
            for (j = 0; j < obj->nummtl; j++) {
                if ((NUMTL *)anim->mtl == obj->mtls[j]) {
                    anim->mtl = j;
                    break;
                }
            }
            anim->scriptname = (char *)anim->scriptname - obj->string_table + header->string_table;
            anim->ntaname = (char *)anim->ntaname - obj->string_table + header->string_table;
            anim->tids = (char *)tids - base;
            tids += anim->numtids;
        }
        ptr.u8 += obj->numtexanims * sizeof(NUTEXANIM);
        for (i = 0; i < obj->numtexanims; i++) {
            for (j = 0; j < obj->texanims[i].numtids; j++) {
                for (k = 0; k < obj->numtid; k++) {
                    if (obj->texanims[i].tids[j] == obj->tids[k]) {
                        *ptr.s16 = k;
                        break;
                    }
                }
                ptr.s16++;
            }
        }
        NuDebugMsgProlog(HGO_FILE, 1411)("Written animated textures %d", GHG_POSITION(ptr, base));
    }

    header->shadow_data = 0;
    if (obj->shadow_data) {
        ellipsoidCount = cylinderCount = meshCount = normalCount = vertexCount = 0;
        shadows = 0;
        for (shadow = obj->shadow_data; shadow->joint != NU_INDEX_NONE; shadow++, shadows++) {
            ellipsoidCount += shadow->nellipsoids;
            cylinderCount += shadow->ncylinders;
            meshCount += shadow->nshadow_meshes;
            if (shadow->nshadow_meshes) {
                for (i = 0; i < shadow->nshadow_meshes; i++) {
                    meshes = &shadow->shadow_meshes[i];
                    normals = ((NUIVEC4 *)meshes->verts)->w;
                    normalCount += normals;
                    for (j = 0; j < normals; j++)
                        vertexCount += ((NUIVEC4 *)meshes->normals)[j].w;
                }
            }
        }
        alignGHG(&ptr);
        shadows++;  /* Include the terminating joint record. */
        packed = ptr.voidptr;
        ptr.u8 += shadows * sizeof(*packed);
        memcpy(packed, obj->shadow_data, shadows * sizeof(*packed));
        header->shadow_data = (char *)packed - base;
        /* Each array is used only by meshes or joints counted above. */
        if (ellipsoidCount) {
            alignGHG(&ptr);
            ellipsoids = ptr.voidptr;
            ptr.u8 += ellipsoidCount * sizeof(*ellipsoids);
        }
        if (cylinderCount) {
            alignGHG(&ptr);
            cylinders = ptr.voidptr;
            ptr.u8 += cylinderCount * sizeof(*cylinders);
        }
        if (meshCount) {
            alignGHG(&ptr);
            meshes = ptr.voidptr;
            ptr.u8 += meshCount * sizeof(*meshes);
        }
        if (normalCount + vertexCount) {
            alignGHG(&ptr);
            vectors = ptr.voidptr;
            ptr.u8 += (normalCount + vertexCount) * sizeof(*vectors);
        }
        for (shadow = obj->shadow_data; shadow->joint != NU_INDEX_NONE; shadow++, packed++) {
            if (shadow->nellipsoids) {
                packed->ellipsoids = GHG_OFFSET(ellipsoids, base);
                memcpy(ellipsoids, shadow->ellipsoids, shadow->nellipsoids * sizeof(*ellipsoids));
                ellipsoids += shadow->nellipsoids;
            }
            if (shadow->ncylinders) {
                packed->cylinders = GHG_OFFSET(cylinders, base);
                memcpy(cylinders, shadow->cylinders, shadow->ncylinders * sizeof(*cylinders));
                cylinders += shadow->ncylinders;
            }
            if (shadow->nshadow_meshes) {
                packed->shadow_meshes = GHG_OFFSET(meshes, base);
                memcpy(meshes, shadow->shadow_meshes, shadow->nshadow_meshes * sizeof(*meshes));
                dst = meshes;
                meshes += shadow->nshadow_meshes;
                mesh = shadow->shadow_meshes;
                for (j = 0; j < shadow->nshadow_meshes; j++, mesh++, dst++) {
                    normals = ((NUIVEC4 *)mesh->verts)->w;
                    vertexCount = 0;
                    dst->normals = GHG_OFFSET(vectors, base);
                    memcpy(vectors, mesh->normals, normals * sizeof(*vectors));
                    vectors += normals;
                    for (k = 0; k < normals; k++)
                        vertexCount += ((NUIVEC4 *)mesh->normals)[k].w;
                    dst->verts = GHG_OFFSET(vectors, base);
                    memcpy(vectors, mesh->verts, vertexCount * sizeof(*vectors));
                    vectors += vertexCount;
                }
            }
        }
        NuDebugMsgProlog(HGO_FILE, 1551)("Written shadow data %d", GHG_POSITION(ptr, base));
    }
    size = GHG_POSITION(ptr, base);
    header->size = size;
    file = NuFileOpen(name, NUFILE_WRITE);
    if (file) {
        NuFileWrite(file, base, size);
        NuFileClose(file);
    }
    NuMemFreeFn(base, HGO_FILE, 1566);
}

/* Advance from the packed block to the aligned runtime object. */
static inline void skipGHGBlock(VARIPTR *cursor)
{
    NuGHGHeader *block = cursor->voidptr;

    cursor->u8 += block->size;
    ALIGN_BUFFER(cursor);
}

/* Load a packed hierarchy, resolve offsets and create the runtime texture and material tables. */
NUHGOBJ *NuGHGRead(VARIPTR *buffer, char *name)
{
    VARIPTR ptr;
    char *base;
    NuGHGHeader *header;
    NUHGOBJ *obj = NULL;
    int *offsets, i, j;
    NUMTL *next;
    NULAYERDATA *layer;
    NUGOBJ **list;
    NUCOLLISIONDATA *collision;
    NUTEXANIM *anim;
    NUTEXANIMPROG *prog;
    NUSHADOWDATA *shadow;
    NUSHADOWMESH *mesh;

    ptr.intaddr = NU_ALIGN16(buffer->intaddr);
    base = ptr.voidptr;
    if (NuFileLoadBuffer(name, base, NU_FILE_MAX) > 0) {
        header = ptr.voidptr;
        if (header->version < ghg_version)
            NuErrorProlog(HGO_FILE, 1726)("GHG file is out of date - needs to be reconverted (FILE VER:%d SYS VER:%d)",
                                          header->version, ghg_version);
        if (header->version > ghg_version)
            NuErrorProlog(HGO_FILE, 1728)("GHG loader is out of date - need newer 3d system (FILE VER:%d SYS VER:%d)",
                                          header->version, ghg_version);
        NuDebugMsgProlog(HGO_FILE, 1731)("Reading %s", name);
        skipGHGBlock(&ptr);
        obj = ptr.voidptr;
        ptr.u8 += sizeof(*obj);
        memset(obj, 0, sizeof(*obj));
        obj->loadtype = HG_BUFFER;

        if (header->textures) {
            obj->tids = ptr.voidptr;
            ptr.u8 += header->numtid * sizeof(int);
            obj->numtid = header->numtid;
            offsets = GHG_ADDRESS(base, header->textures);
            for (i = 0; i < obj->numtid; i++)
                obj->tids[i] = NuTexCreateNative(base + offsets[i]);
        }
        if (header->materials) {
            obj->mtls = ptr.voidptr;
            ptr.u8 += header->nummtl * sizeof(NUMTL *);
            obj->nummtl = header->nummtl;
            offsets = GHG_ADDRESS(base, header->materials);
            for (i = 0; i < obj->nummtl; i++) {
                obj->mtls[i] = GHG_ADDRESS(base, offsets[i]);
                if (obj->mtls[i]->tid)
                    obj->mtls[i]->tid = obj->tids[obj->mtls[i]->tid - 1];
                NuDisableVBlank();
                next = obj->mtls[i]->next;
                NuMtlAdd(obj->mtls[i]);
                obj->mtls[i]->next = next;
                if (!NuMtlReadEvent(obj->mtls[i]))
                    NuMtlUpdate(obj->mtls[i]);
                NuEnableVBlank();
            }
            for (i = 0; i < obj->nummtl; i++) {
                unsigned int link = (unsigned int)obj->mtls[i]->next;

                if (link == (unsigned int)NU_NO_MATERIAL)
                    obj->mtls[i]->next = NULL;
                else if (link > 0 && link <= NU_MATERIAL_INDEX_MAX)
                    obj->mtls[i]->next = obj->mtls[link - 1];
            }
        }
        ALIGN_BUFFER(&ptr);
        obj->string_table = base + header->string_table;
        obj->string_table_size = header->string_table_size;
        obj->tbrdist = header->tbrdist;
        obj->num_joints = header->num_joints;
        obj->joints = GHG_ADDRESS(base, header->joints);
        obj->T = GHG_ADDRESS(base, header->T);
        obj->INV_WT = GHG_ADDRESS(base, header->INV_WT);
        obj->num_joint_ixs = header->num_joint_ixs;
        obj->joint_ixs = GHG_ADDRESS(base, header->joint_ixs);
        for (i = 0; i < obj->num_joints; i++)
            if (obj->joints[i].name)
                obj->joints[i].name = GHG_FIXUP(obj->joints[i].name, base);
        if (header->num_poi_ixs) {
            obj->num_poi_ixs = header->num_poi_ixs;
            obj->poi_ixs = GHG_ADDRESS(base, header->poi_ixs);
        }
        if (header->num_points_of_interest) {
            obj->num_points_of_interest = header->num_points_of_interest;
            obj->points_of_interest = GHG_ADDRESS(base, header->points_of_interest);
            for (i = 0; i < obj->num_points_of_interest; i++)
                if (obj->points_of_interest[i].name)
                    obj->points_of_interest[i].name = GHG_FIXUP(obj->points_of_interest[i].name, base);
        }

        layer = GHG_ADDRESS(base, header->layers);
        obj->layers = layer;
        obj->num_layers = header->num_layers;
        for (i = 0; i < obj->num_layers; i++, layer++) {
            if (layer->name)
                layer->name = GHG_FIXUP(layer->name, base);
            if (layer->gobjs) {
                layer->gobjs = GHG_FIXUP(layer->gobjs, base);
                list = layer->gobjs;
                for (j = 0; j < obj->num_joints; j++) {
                    if (list[j]) {
                        list[j] = GHG_FIXUP(list[j], base);
                        fixupGobj(base, list[j], obj);
                    }
                }
            }
            if (layer->skin_gobj) {
                layer->skin_gobj = GHG_FIXUP(layer->skin_gobj, base);
                fixupGobj(base, layer->skin_gobj, obj);
            }
            if (layer->blend_gobjs) {
                layer->blend_gobjs = GHG_FIXUP(layer->blend_gobjs, base);
                list = layer->blend_gobjs;
                for (j = 0; j < obj->num_joints; j++) {
                    if (list[j]) {
                        list[j] = GHG_FIXUP(list[j], base);
                        fixupGobj(base, list[j], obj);
                    }
                }
            }
            if (layer->blend_skin_gobj) {
                layer->blend_skin_gobj = GHG_FIXUP(layer->blend_skin_gobj, base);
                fixupGobj(base, layer->blend_skin_gobj, obj);
            }
        }
        obj->sphere_radius = header->sphere_radius;
        obj->sphere_yoff = header->sphere_yoff;
        obj->min = header->min;
        obj->max = header->max;
        obj->cylinder_yoff = header->cylinder_yoff;
        obj->cylinder_height = header->cylinder_height;
        obj->cylinder_radius = header->cylinder_radius;
        obj->collision_data = NULL;
        if (header->collision_data) {
            obj->collision_data = collision = GHG_FIXUP(header->collision_data, base);
            collision->hdrs = GHG_FIXUP(collision->hdrs, base);
            for (i = 0; i < collision->nitems; i++) {
                NUCOLLISIONHDR *item = &collision->hdrs[i];
                item->data = GHG_FIXUP(item->data, base);
            }
        }

        obj->numtexanims = header->numtexanims;
        if (obj->numtexanims) {
            obj->texanims = GHG_ADDRESS(base, header->texanims);
            for (i = 0; i < obj->numtexanims; i++) {
                anim = &obj->texanims[i];
                anim->prev = NULL;
                anim->succ = NULL;
                anim->tids = GHG_ADDRESS(base, anim->tids);
                for (j = 0; j < anim->numtids; j++)
                    anim->tids[j] = obj->tids[anim->tids[j]];
                anim->mtl = obj->mtls[(int)anim->mtl];
                anim->scriptname += (int)base;
                anim->ntaname += (int)base;
                prog = NuTexAnimProgFind(anim->scriptname);
                ALIGN_BUFFER(&ptr);
                anim->env = NuTexAnimEnvCreate(&ptr, anim->mtl, anim->tids, prog);
            }
            for (j = 0; j < obj->numtexanims - 1; j++) {
                obj->texanims[j].succ = &obj->texanims[j] + 1;
                obj->texanims[j].succ->prev = &obj->texanims[j];
            }
            NuTexAnimAddList(obj->texanims);
        }

        obj->shadow_data = NULL;
        if (header->shadow_data) {
            obj->shadow_data = GHG_FIXUP(header->shadow_data, base);
            for (shadow = obj->shadow_data; shadow->joint != NU_INDEX_NONE; shadow++) {
                if (shadow->nellipsoids)
                    shadow->ellipsoids = GHG_FIXUP(shadow->ellipsoids, base);
                if (shadow->ncylinders)
                    shadow->cylinders = GHG_FIXUP(shadow->cylinders, base);
                if (shadow->nshadow_meshes) {
                    shadow->shadow_meshes = GHG_FIXUP(shadow->shadow_meshes, base);
                    mesh = shadow->shadow_meshes;
                    for (i = 0; i < shadow->nshadow_meshes; i++, mesh++) {
                        mesh->verts = GHG_FIXUP(mesh->verts, base);
                        mesh->normals = GHG_FIXUP(mesh->normals, base);
                    }
                }
            }
        }
        ALIGN_BUFFER(&ptr);
        NuDebugMsgProlog(HGO_FILE, 1992)("Read %s Used %d bytes", name, ptr.intaddr - buffer->intaddr);
        *buffer = ptr;
        obj->data_start.voidptr = base;
        obj->data_end = ptr;
    }
    return obj;
}

/* Copy a resident GHG block, recreate native resources and relocate internal pointers. */
NUHGOBJ *NuGHGRelocate(NUHGOBJ *source, VARIPTR *buffer)
{
    VARIPTR ptr;
    char *base;
    NuGHGHeader *header;
    NUHGOBJ *obj;
    int *offsets, i, j;
    int tid;
    NULAYERDATA *layer;
    NUGOBJ **list;
    NUCOLLISIONDATA *collision;
    NUTEXANIM *anim;
    NUTEXANIMPROG *prog;
    NUSHADOWDATA *shadow;
    NUSHADOWMESH *mesh;

    if ((source->loadtype & HG_LOAD_MASK) != HG_BUFFER)
        NuErrorProlog(HGO_FILE, 2024)("Attempted to relocate a dynamically allocated HGO");
    ptr.intaddr = NU_ALIGN16(buffer->intaddr);
    base = ptr.voidptr;
    header = ptr.voidptr;
    memcpy(base, source->data_start.voidptr, source->data_end.intaddr - source->data_start.intaddr);
    skipGHGBlock(&ptr);
    obj = ptr.voidptr;
    ptr.u8 += sizeof(*obj);
    memset(obj, 0, sizeof(*obj));
    obj->loadtype = HG_BUFFER;

    if (header->textures) {
        obj->tids = ptr.voidptr;
        ptr.u8 += header->numtid * sizeof(int);
        memset(obj->tids, 0, header->numtid * sizeof(int));
        obj->numtid = header->numtid;
        offsets = GHG_ADDRESS(base, header->textures);
        for (i = 0; i < obj->numtid; i++)
            obj->tids[i] = NuTexCreateNative(base + offsets[i]);
    }
    if (header->materials) {
        obj->mtls = ptr.voidptr;
        ptr.u8 += header->nummtl * sizeof(NUMTL *);
        memset(obj->mtls, 0, header->nummtl * sizeof(NUMTL *));
        obj->nummtl = header->nummtl;
        offsets = GHG_ADDRESS(base, header->materials);
        for (i = 0; i < obj->nummtl; i++) {
            obj->mtls[i] = GHG_ADDRESS(base, offsets[i]);
            tid = obj->mtls[i]->tid;
            if (tid) {
                obj->mtls[i]->tid = 0;
                for (j = 0; j < obj->numtid; j++) {
                    if (source->tids[j] == tid) {
                        obj->mtls[i]->tid = obj->tids[j];
                        break;
                    }
                }
            }
            NuDisableVBlank();
            NuMtlAdd(obj->mtls[i]);
            if (!NuMtlReadEvent(obj->mtls[i]))
                NuMtlUpdate(obj->mtls[i]);
            NuEnableVBlank();
        }
    }
    ALIGN_BUFFER(&ptr);
    obj->string_table = base + header->string_table;
    obj->string_table_size = header->string_table_size;
    obj->tbrdist = header->tbrdist;
    obj->num_joints = header->num_joints;
    obj->joints = GHG_ADDRESS(base, header->joints);
    obj->T = GHG_ADDRESS(base, header->T);
    obj->INV_WT = GHG_ADDRESS(base, header->INV_WT);
    obj->num_joint_ixs = header->num_joint_ixs;
    obj->joint_ixs = GHG_ADDRESS(base, header->joint_ixs);
    for (i = 0; i < obj->num_joints; i++)
        if (obj->joints[i].name)
            obj->joints[i].name = GHG_MOVE(obj->joints[i].name, base, source);
    if (header->num_poi_ixs) {
        obj->num_poi_ixs = header->num_poi_ixs;
        obj->poi_ixs = GHG_ADDRESS(base, header->poi_ixs);
    }
    if (header->num_points_of_interest) {
        obj->num_points_of_interest = header->num_points_of_interest;
        obj->points_of_interest = GHG_ADDRESS(base, header->points_of_interest);
        for (i = 0; i < obj->num_points_of_interest; i++)
            if (obj->points_of_interest[i].name)
                obj->points_of_interest[i].name = GHG_MOVE(obj->points_of_interest[i].name, base, source);
    }

    layer = GHG_ADDRESS(base, header->layers);
    obj->layers = layer;
    obj->num_layers = header->num_layers;
    for (i = 0; i < obj->num_layers; i++, layer++) {
        if (layer->name)
            layer->name = GHG_MOVE(layer->name, base, source);
        if (layer->gobjs) {
            layer->gobjs = GHG_MOVE(layer->gobjs, base, source);
            list = layer->gobjs;
            for (j = 0; j < obj->num_joints; j++) {
                if (list[j]) {
                    list[j] = GHG_MOVE(list[j], base, source);
                    relocateGobj(base, source->data_start.voidptr, list[j]);
                }
            }
        }
        if (layer->skin_gobj) {
            layer->skin_gobj = GHG_MOVE(layer->skin_gobj, base, source);
            relocateGobj(base, source->data_start.voidptr, layer->skin_gobj);
        }
        if (layer->blend_gobjs) {
            layer->blend_gobjs = GHG_MOVE(layer->blend_gobjs, base, source);
            list = layer->blend_gobjs;
            for (j = 0; j < obj->num_joints; j++) {
                if (list[j]) {
                    list[j] = GHG_MOVE(list[j], base, source);
                    relocateGobj(base, source->data_start.voidptr, list[j]);
                }
            }
        }
        if (layer->blend_skin_gobj) {
            layer->blend_skin_gobj = GHG_MOVE(layer->blend_skin_gobj, base, source);
            relocateGobj(base, source->data_start.voidptr, layer->blend_skin_gobj);
        }
    }
    obj->sphere_radius = header->sphere_radius;
    obj->sphere_yoff = header->sphere_yoff;
    obj->min = header->min;
    obj->max = header->max;
    obj->cylinder_yoff = header->cylinder_yoff;
    obj->cylinder_height = header->cylinder_height;
    obj->cylinder_radius = header->cylinder_radius;
    obj->collision_data = NULL;
    if (header->collision_data) {
        obj->collision_data = collision = GHG_FIXUP(header->collision_data, base);
        collision->hdrs = GHG_RELOCATE(collision->hdrs, base, source);
        for (i = 0; i < collision->nitems; i++) {
            NUCOLLISIONHDR *item = &collision->hdrs[i];
            item->data = GHG_RELOCATE(item->data, base, source);
        }
    }

    /* The original resolves texture animation fields as offsets even on relocation. */
    obj->numtexanims = header->numtexanims;
    if (obj->numtexanims) {
        obj->texanims = GHG_ADDRESS(base, header->texanims);
        for (i = 0; i < obj->numtexanims; i++) {
            anim = &obj->texanims[i];
            anim->prev = NULL;
            anim->succ = NULL;
            anim->tids = GHG_ADDRESS(base, anim->tids);
            for (j = 0; j < anim->numtids; j++)
                anim->tids[j] = obj->tids[anim->tids[j]];
            anim->mtl = obj->mtls[(int)anim->mtl];
            anim->scriptname += (int)base;
            anim->ntaname += (int)base;
            prog = NuTexAnimProgFind(anim->scriptname);
            ALIGN_BUFFER(&ptr);
            anim->env = NuTexAnimEnvCreate(&ptr, anim->mtl, anim->tids, prog);
        }
        for (j = 0; j < obj->numtexanims - 1; j++) {
            obj->texanims[j].succ = &obj->texanims[j] + 1;
            obj->texanims[j].succ->prev = &obj->texanims[j];
        }
        NuTexAnimAddList(obj->texanims);
    }

    obj->shadow_data = NULL;
    if (header->shadow_data) {
        obj->shadow_data = GHG_FIXUP(header->shadow_data, base);
        for (shadow = obj->shadow_data; shadow->joint != NU_INDEX_NONE; shadow++) {
            if (shadow->nellipsoids)
                shadow->ellipsoids = GHG_RELOCATE(shadow->ellipsoids, base, source);
            if (shadow->ncylinders)
                shadow->cylinders = GHG_RELOCATE(shadow->cylinders, base, source);
            if (shadow->nshadow_meshes) {
                shadow->shadow_meshes = GHG_RELOCATE(shadow->shadow_meshes, base, source);
                mesh = shadow->shadow_meshes;
                for (i = 0; i < shadow->nshadow_meshes; i++, mesh++) {
                    mesh->verts = GHG_RELOCATE(mesh->verts, base, source);
                    mesh->normals = GHG_RELOCATE(mesh->normals, base, source);
                }
            }
        }
    }
    ALIGN_BUFFER(&ptr);
    NuDebugMsgProlog(HGO_FILE, 2285)("Used %d bytes", ptr.intaddr - buffer->intaddr);
    *buffer = ptr;
    obj->data_start.voidptr = base;
    obj->data_end = ptr;
    return obj;
}

/* Test a segment against the expanded local box by clipping to its near faces. */
int NuHGobjBoundingBoxToLine(NUHGOBJ *obj, NUMTX *world, NUVEC *start, NUVEC *end, float radius)
{
    NUVEC a, b, dir, hit, min, max;
    int first, last;

    min.x = obj->min.x - radius;
    min.y = obj->min.y - radius;
    min.z = obj->min.z - radius;
    max.x = obj->max.x + radius;
    max.y = obj->max.y + radius;
    max.z = obj->max.z + radius;
    NuVecInvMtxTransform(&a, start, world);
    first = NuPointRelToBoundingBox(&a, &max, &min);
    if (!first)
        return 1;
    NuVecInvMtxTransform(&b, end, world);
    last = NuPointRelToBoundingBox(&b, &max, &min);
    if (!last)
        return 1;
    if (first & last)
        return 0;
    NuVecSub(&dir, &b, &a);
    NuVecNorm(&dir, &dir);
    if (first & NU_BOX_RIGHT) {
        NuClipXPlane(&hit, &a, &dir, &max.x);
        if (hit.y < max.y && hit.y > min.y && hit.z < max.z && hit.z > min.z)
            return 1;
    } else if (first & NU_BOX_LEFT) {
        NuClipXPlane(&hit, &a, &dir, &min.x);
        if (hit.y < max.y && hit.y > min.y && hit.z < max.z && hit.z > min.z)
            return 1;
    }
    if (first & NU_BOX_TOP) {
        NuClipYPlane(&hit, &a, &dir, &max.y);
        if (hit.x < max.x && hit.x > min.x && hit.z < max.z && hit.z > min.z)
            return 1;
    } else if (first & NU_BOX_BOTTOM) {
        NuClipYPlane(&hit, &a, &dir, &min.y);
        if (hit.x < max.x && hit.x > min.x && hit.z < max.z && hit.z > min.z)
            return 1;
    }
    if (first & NU_BOX_FRONT) {
        NuClipZPlane(&hit, &a, &dir, &max.z);
        if (hit.x < max.x && hit.x > min.x && hit.y < max.y && hit.y > min.y)
            return 1;
    } else if (first & NU_BOX_BACK) {
        NuClipZPlane(&hit, &a, &dir, &min.z);
        if (hit.x < max.x && hit.x > min.x && hit.y < max.y && hit.y > min.y)
            return 1;
    }
    return 0;
}

/* Validate the ID and compute a point of interest transform by ID. */
int NuHGobjPOIMtxWithCheck(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out)
{
    NUPOINTOFINTEREST *poi;

    if (id < obj->num_poi_ixs) {
        unsigned char index = obj->poi_ixs[id];
        if (index != NU_INDEX_NONE) {
            poi = &obj->points_of_interest[index];
            NuMtxMulVU0(out, &poi->offset, &joints[poi->parent_joint_ix]);
            NuMtxMulVU0(out, out, world);
            return 1;
        }
    }
    return 0;
}

/* Return a point of interest if the ID has an entry. */
NUPOINTOFINTEREST *NuHGobjGetPOI(NUHGOBJ *obj, unsigned char id)
{
    if (id < obj->num_poi_ixs) {
        id = obj->poi_ixs[id];
        if (id != NU_INDEX_NONE)
            return &obj->points_of_interest[id];
    }
    return NULL;
}

/* Validate the ID and compute a joint transform by ID. */
int NuHGobjJointMtxWithCheck(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out)
{
    if (id < obj->num_joint_ixs) {
        unsigned char index = obj->joint_ixs[id];
        if (index != NU_INDEX_NONE) {
            NuMtxMulVU0(out, &joints[index], world);
            return 1;
        }
    }
    return 0;
}

/* Test the transformed bounding sphere against a second sphere. */
int NuHGobjBoundingSphereToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius)
{
    NUVEC d;

    if (obj->sphere_yoff == 0.0f) {
        d.x = m->_30 - centre->x;
        d.y = m->_31 - centre->y;
        d.z = m->_32 - centre->z;
        if (MAG_SQR(d) > SQUARE(radius + obj->sphere_radius))
            return 0;
    } else {
        d.x = d.z = 0.0f;
        d.y = obj->sphere_yoff;
        NuVecMtxRotate(&d, &d, m);
        d.x = m->_30 + d.x - centre->x;
        d.y = m->_31 + d.y - centre->y;
        d.z = m->_32 + d.z - centre->z;
        if (MAG_SQR(d) > SQUARE(radius + obj->sphere_radius))
            return 0;
    }
    return 1;
}

/* Reject a sphere outside any of the six box planes. */
int NuHGobjBoundingBoxToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius)
{
    NUVEC p;

    NuVecInvMtxTransform(&p, centre, m);
    if (p.x - radius > obj->max.x)
        return 0;
    if (p.x + radius < obj->min.x)
        return 0;
    if (p.y - radius > obj->max.y)
        return 0;
    if (p.y + radius < obj->min.y)
        return 0;
    if (p.z - radius > obj->max.z)
        return 0;
    if (p.z + radius < obj->min.z)
        return 0;
    return 1;
}

/* Check the cylinder's radial and vertical bounds in object space. */
int NuHGobjBoundingCylinderToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius)
{
    NUVEC p;

    NuVecInvMtxTransform(&p, centre, m);
    if (p.x * p.x + p.z * p.z > SQUARE(radius + obj->cylinder_radius))
        return 0;
    if (obj->cylinder_yoff + obj->cylinder_height < p.y - radius)
        return 0;
    if (p.y + radius < obj->cylinder_yoff)
        return 0;
    return 1;
}

/* Compare squared line distance with the expanded bounding sphere. */
int NuHGobjBoundingSphereToLine(NUHGOBJ *obj, NUMTX *m, NUVEC *start, NUVEC *end, float radius)
{
    NUVEC centre;
    float distance;

    if (obj->sphere_yoff == 0.0f) {
        distance = NuLineToPointDistSqr(start, end, (NUVEC *)&m->_30);
    } else {
        centre.x = centre.z = 0.0f;
        centre.y = obj->sphere_yoff;
        NuVecMtxTransform(&centre, &centre, m);
        distance = NuLineToPointDistSqr(start, end, &centre);
    }
    if (distance < SQUARE(radius + obj->sphere_radius))
        return 1;
    return 0;
}

/* Check the object bound, then any joint spheres, returning the bound centre on contact. */
int NuHGobjCollideSphere(NUHGOBJ *obj, NUMTX *m, NUMTX *joints, NUVEC *centre, float radius, NUVEC *hit)
{
    NUVEC d;
    NUMTX world;
    NUCOLLISIONDATA *data;
    NUCOLLISIONSPHERE *sphere;
    NUCOLLISIONHDR *header;
    int i;
    float combined;

    d.x = centre->x - m->_30;
    d.y = centre->y - (m->_31 + obj->sphere_yoff);
    d.z = centre->z - m->_32;
    combined = obj->sphere_radius + radius;
    if (MAG_SQR(d) < SQUARE(combined)) {
        if (obj->collision_data) {
            data = obj->collision_data;
            for (i = 0; i < data->nitems; i++) {
                header = &data->hdrs[i];
                if (header->type == NUCOLLISIONSPHERETYPE) {
                    sphere = header->data;
                    NuMtxMul(&world, &joints[sphere->joint], m);
                    NuVecInvMtxTransform(&d, centre, &world);
                    NuVecSub(&d, &d, &sphere->offset);
                    if (MAG_SQR(d) < SQUARE(radius + sphere->r)) {
                        if (hit) {
                            hit->x = m->_30;
                            hit->y = m->_31 + obj->sphere_yoff;
                            hit->z = m->_32;
                        }
                        return 1;
                    }
                }
            }
        } else {
            if (hit) {
                hit->x = m->_30;
                hit->y = m->_31 + obj->sphere_yoff;
                hit->z = m->_32;
            }
            return 1;
        }
    }
    return 0;
}

/* Read a cutscene object sharing the cutscene's textures and materials. */
NUHGOBJ *NuHGobjReadForCutScene(NUFILE file, NUCUTSCENE *scene)
{
    NUHGOBJ *obj = newHGobj();

    obj->nummtl = scene->nummtl;
    obj->mtls = scene->mtls;
    obj->numtid = scene->numtid;
    obj->tids = scene->tids;
    NuFileBeginBlkRead(file, NU_HGO_SET);
    ReadNuIFFHGobjSet(file, obj);
    NuFileEndBlkRead(file);
    return obj;
}

/* Load the collision block and resolve offsets relative to their pointer fields. */
static void ReadNuIFFCollideData(NUFILE file, NUHGOBJ *obj)
{
    int size = NuFileGetBlkSize(file);
    int i;

    obj->collision_data = NuMemAllocFn(size, HGO_FILE, 577);
    NuFileRead(file, obj->collision_data, size);
    FIX_RELATIVE(obj->collision_data->hdrs);
    for (i = 0; i < obj->collision_data->nitems; i++) {
        FIX_RELATIVE(obj->collision_data->hdrs[i].data);
    }
}

/* Resolve geometry offsets, material indices and embedded skin packets. */
void NuGHGFixupGobj(char *base, NUGOBJ *obj, NUHGOBJ *owner)
{
    fixupGobj(base, obj, owner);
}

/* Relocate the object and geometry chains after a block move. */
void NuGHGRelocateGobj(char *base, char *old, NUGOBJ *obj)
{
    relocateGobj(base, old, obj);
}
