#include "nu3d.h"

#define SCENE_FILE "..\\nu2.ps2\\nu3d\\nugscn.c"
#define ASCII_LOWER(c) (((c) >= 'A' && (c) <= 'Z') ? (c) + ('a' - 'A') : (c))
#define NEXT_ARG(ap,type) (*(type *)(((ap) = (long *)(ap) + 1), (long *)(ap) - 1))

int nugscn_generate_colourref = 0;
float global_windscale = 1.0f;
float global_windspeed = 1.0f;
static int scene_version = 6;
NUSPLINE *cvt_splines = NULL;
int cvt_numsplines = 0;
NUVEC *cvt_spline_cvs = NULL;
int nugscn_mtlupdate_enabled = 1;
int in_protected_bit = 0;
static NUGSCFG *nugscn_cfg = NULL;
int gscn_dbg = 0;
int gscn_showsplines = 0;

static VARIPTR buffer_start;
static VARIPTR *buffer_freeptr;
static VARIPTR buffer_tmpptr, buffer_endptr;
static VARIPTR buffer_tmpstart, buffer_tmpend;
static VARIPTR readfile_base;
static NUFILE fhout;
static NUMTL *cvtmtls;
static NUVTX_TC1 *cvtvtx;
static int cvtvtxcnt;
static NUCOLOUR32 *cvtvtx_prelight;
static int cvtvtx_prelight_cnt, cvtvtx_prelight_type;
static short *cvtpd;
static VARIPTR dmabuff, dmabase;
static NUINSTANCE *instances;
static int refcnt;
static NUFSPECIAL *fspecials;
static int speccnt;
static NUTRISTREAM *tristream_header;
static int sc_nnodes;
static char **sc_names, *sc_strings;
static VARIPTR splout, sploutptr;
static NUGSCENE *gscene;
static NuSceneLoad gsc_load_context;

static void CvtNuIFFGeomDef(NUFILE file);
static void CvtNuIFFGeom(NUFILE file, int emit);
static void CvtNuIFFFaceOnGeom(NUFILE file);
static void ReadNuIFFGeomVtx(NUFILE file);
static void ReadNuIFFGeomVtxPrelight(NUFILE file);
static void CvtNuIFFGeomPrim(NUFILE file, int material, int emit);
static void MakeFaceOnDma(NUFILE file, NUFACEONGEOM *geom, int material);
static void CvtNuIFFGeomTri(NUFILE file, int material, int emit);
static void CvtNuIFFGeomTriStrip(NUFILE file, int material, int emit);
static void CvtNuIFFPortalSet(NUFILE file);
static void CvtNuIFFBoundsSet(NUFILE file);

/* Locate the next aligned address without advancing the buffer. */
static inline unsigned int sceneAddress(int alignment)
{
    return NU_ALIGN(buffer_freeptr->intaddr, alignment);
}

/* Reserve permanent scene data from the low end of the buffer. */
static inline void *sceneAlloc(int size, int alignment)
{
    unsigned int addr = sceneAddress(alignment);
    VARIPTR result;

    if (addr + size < buffer_tmpptr.intaddr) {
        result.intaddr = addr;
        buffer_freeptr->intaddr = result.intaddr + size;
    } else {
        NuErrorProlog(SCENE_FILE, 493)("NuGScnBufferAllocAligned failed, scene buffer overrun. ");
        result.voidptr = NULL;
    }
    return result.voidptr;
}

/* Exchange red and blue without changing alpha. */
static inline NUCOLOUR32 sceneColour(NUCOLOUR32 colour)
{
    NuVertexColour in, out;

    in.value = colour;
    out.component.r = in.component.b;
    out.component.g = in.component.g;
    out.component.b = in.component.r;
    out.component.a = in.component.a;
    return out.value;
}

/* Find the largest squared distance to a corner of the box. */
static inline float cornerRadius2(NUVEC *lo, NUVEC *hi)
{
    float x0 = lo->x * lo->x, x1 = hi->x * hi->x;
    float y0 = lo->y * lo->y, y1 = hi->y * hi->y;
    float z0 = lo->z * lo->z, z1 = hi->z * hi->z;
    float r = x0 + y0 + z0;

    r = MAX(r, x1 + y0 + z0);
    r = MAX(r, x0 + y1 + z0);
    r = MAX(r, x1 + y1 + z0);
    r = MAX(r, x0 + y0 + z1);
    r = MAX(r, x1 + y0 + z1);
    r = MAX(r, x0 + y1 + z1);
    return MAX(r, x1 + y1 + z1);
}

/* Return the larger of two floats using a strict greater-than test. */
static inline float maxFloat(float a, float b)
{
    return a > b ? a : b;
}

/* Look up the spline point size, defaulting to a single vector. */
static inline int splinePointSize(char *name)
{
    NUGSCFG *cfg = nugscn_cfg;

    if (cfg) {
        while (cfg->name) {
            if (strstr(name, cfg->name))
                return cfg->datasize;
            cfg++;
        }
    }
    return sizeof(NUVEC);
}

/* Allocate temporary scene data downwards, respecting the permanent allocations. */
static void *NuGScnBufferTmpAllocAligned(int size, int alignment)
{
    if (buffer_tmpstart.voidptr) {
        if (buffer_tmpstart.intaddr + size + alignment < buffer_tmpptr.intaddr) {
            buffer_tmpptr.intaddr = (buffer_tmpptr.intaddr - size) & -alignment;
            return buffer_tmpptr.voidptr;
        }
    } else if (buffer_freeptr->intaddr + size + alignment < buffer_tmpptr.intaddr) {
        buffer_tmpptr.intaddr = (buffer_tmpptr.intaddr - size) & -alignment;
        return buffer_tmpptr.voidptr;
    }
    NuErrorProlog(SCENE_FILE, 472)("Temp buffer underrun");
    return NULL;
}

/* Copy an IFF payload under the requested tag to the converted scene. */
static void CvtNuIFFPassThrough(NUFILE file, int tag, int alignment)
{
    int size = NuFileGetBlkSize(file) - sizeof(NUIFFHDR);
    void *data = NuMemAllocFn(size, SCENE_FILE, 606);

    NuFileRead(file, data, size);
    NuFileBeginBlkWrite(fhout, tag, alignment);
    NuFileWrite(fhout, data, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(data, SCENE_FILE, 621);
}

/* Copy the texture animations and their shared array of texture IDs. */
static void CvtNuIFFTexAnimSet(NUFILE file)
{
    NUTEXANIMF *anims;
    short *tids;
    int count, size, ntids;

    NuDebugMsgProlog(SCENE_FILE, 636)("Reading Animated texture set...");
    NuFileBeginBlkWrite(fhout, NU_TEXANIMS, 0);
    count = NuFileReadInt(file);
    NuFileReadInt(file);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    size = count * sizeof(*anims);
    anims = NuMemAllocFn(size, SCENE_FILE, 647);
    NuFileRead(file, anims, size);
    NuFileWrite(fhout, anims, size);
    ntids = NuFileReadInt(file);
    NuFileWriteInt(fhout, ntids);
    size = ntids * sizeof(*tids);
    tids = NuMemAllocFn(size, SCENE_FILE, 654);
    NuFileRead(file, tids, size);
    NuFileWrite(fhout, tids, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(anims, SCENE_FILE, 661);
    NuMemFreeFn(tids, SCENE_FILE, 662);
}

/* Swizzle each source texture and write the native data on a DMA boundary. */
static void CvtNuIFFTextureSet(NUFILE file)
{
    NUTEX tex;
    unsigned char colour[4], *pal;
    void *storage = NuMemAllocFn(MAX_NATIVE_TEXTURE + GSC_FILE_ALIGN - 1, SCENE_FILE, 674);
    void *native = (void *)NU_ALIGN((unsigned int)storage, GSC_FILE_ALIGN);
    int count, i, k, imgsize, palsize, size, tid, pad, words;
    unsigned int pos;

    NuDebugMsgProlog(SCENE_FILE, 677)("Reading texture set header...");
    NuFileBeginBlkRead(file, NU_TEX_HEADER);
    count = NuFileReadInt(file);
    NuFileEndBlkRead(file);
    info_texturecount += count;
    NuFileBeginBlkWrite(fhout, NU_TEXTURES, 0);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    for (i = 0; i < count; i++) {
        NuFileBeginBlkRead(file, NU_TEX_IMAGE);
        tex.type = NuFileReadInt(file);
        tex.width = NuFileReadInt(file);
        tex.height = NuFileReadInt(file);
        tex.mmcnt = NuFileReadInt(file);
        tex.pal = NULL;
        if (tex.mmcnt == 1)
            tex.mmcnt = 0;
        tex.pal = NULL;
        imgsize = NuTexImgSizeMM(tex.type, tex.width, tex.height, tex.mmcnt);
        tex.bits = NuMemAllocFn(imgsize, SCENE_FILE, 709);
        NuFileRead(file, tex.bits, imgsize);
        palsize = NuTexPalSize(tex.type);
        if (palsize) {
            int j = 0;

            tex.pal = NuMemAllocFn(palsize, SCENE_FILE, 717);
            NuFileRead(file, tex.pal, palsize);
            pal = (unsigned char *)tex.pal;
            while (j < palsize) {
                colour[0] = pal[j];
                colour[1] = pal[j + 1];
                colour[2] = pal[j + 2];
                colour[3] = pal[j + 3];
                pal[j] = colour[3];
                pal[j + 1] = colour[2];
                pal[j + 2] = colour[1];
                pal[j + 3] = colour[0] >> 1;
                j += 4;
            }
        }
        NuFileEndBlkRead(file);
        if (tex.type == NUTEX_NRMBUMP8)
            NuNormalMapCreate(&tex);
        NuTexSwizzelBits(&tex);
        tid = NuTexCreate(&tex);
        size = NuTexRecoverNativeData(tid, native, MAX_NATIVE_TEXTURE);
        if (!size)
            NuErrorProlog(SCENE_FILE, 747)("Native Texture has no size");
        size = NU_ALIGN16(size);
        info_texturesize += size;
        NuFileWriteInt(fhout, size);
        pos = NuFilePos(fhout);
        pad = NU_ALIGN(pos, GSC_FILE_ALIGN) - pos - sizeof(int);
        NuFileWriteInt(fhout, pad);
        words = pad / 4;
        for (k = 0; k < words; k++)
            NuFileWriteInt(fhout, 0);
        NuFileWrite(fhout, native, size);
        NuTexDestroy(tid);
        if (tex.pal)
            NuMemFreeFn(tex.pal, SCENE_FILE, 770);
        if (tex.bits)
            NuMemFreeFn(tex.bits, SCENE_FILE, 772);
    }
    NuMemFreeFn(storage, SCENE_FILE, 774);
    NuFileEndBlkWrite(fhout);
}

/* Save a contiguous copy of the material set for geometry conversion. */
static void CvtNuIFFMaterialSet(NUFILE file)
{
    int count, i;
    NUMTL *mtl;

    NuDebugMsgProlog(SCENE_FILE, 793)("Reading Material set...");
    count = NuFileReadInt(file);
    cvtmtls = NuMemAllocFn(count * sizeof(NUMTL), SCENE_FILE, 799);
    for (i = 0; i < count; i++) {
        mtl = NuMtlRead(file);
        cvtmtls[i] = *mtl;
        NuMtlDestroy(mtl);
    }
    NuFileBeginBlkWrite(fhout, NU_MATERIALS, 0);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    NuFileWrite(fhout, cvtmtls, count * sizeof(NUMTL));
    NuFileEndBlkWrite(fhout);
}

/* Convert the object set with an optional colour reference table. */
static void CvtNuIFFGobjSet(NUFILE file)
{
    int count;

    NuDebugMsgProlog(SCENE_FILE, 832)("Reading geometry set header...");
    count = NuFileReadInt(file);
    NuFileBeginBlkWrite(fhout, NU_OBJECTS, 0);
    NuFileWriteInt(fhout, count);
    if (nugscn_generate_colourref)
        NuFileWriteInt(fhout, 1);
    else
        NuFileWriteInt(fhout, 0);
    if (count > 0) {
        do {
            CvtNuIFFGeomDef(file);
        } while (--count);
    }
    NuFileEndBlkWrite(fhout);
}

/* Load splines and distribute the shared control points in order. */
static void CvtNuIFFSplineSet(NUFILE file)
{
    int count, size, points, pointSize, i;
    NUVEC *cv;
    NUSPLINE *spline;

    NuDebugMsgProlog(SCENE_FILE, 874)("Reading Spline set...");
    count = NuFileReadInt(file);
    size = count * sizeof(NUSPLINE);
    cvt_splines = NuMemAllocFn(size, SCENE_FILE, 880);
    cvt_numsplines = count;
    if (count) {
        NuFileRead(file, cvt_splines, size);
        points = NuFileReadInt(file);
        if (points) {
            pointSize = points * sizeof(NUVEC);
            cvt_spline_cvs = NuMemAllocFn(pointSize, SCENE_FILE, 888);
            NuFileRead(file, cvt_spline_cvs, pointSize);
            cv = cvt_spline_cvs;
            for (i = 0; i < count; i++) {
                spline = &cvt_splines[i];
                spline->cvs = cv;
                cv += spline->ncvs;
            }
        }
    }
}

/* Transfer the packed spline data and its length. */
static void CvtNuIFFGSplineSet(NUFILE file)
{
    int size;
    void *data;

    NuDebugMsgProlog(SCENE_FILE, 915)("Converting Spline set...");
    NuFileBeginBlkWrite(fhout, NU_SPLINES, 0);
    NuFileWriteInt(fhout, NuFileReadInt(file));
    size = NuFileReadInt(file);
    NuFileWriteInt(fhout, size);
    data = NuMemAllocFn(size, SCENE_FILE, 929);
    NuFileRead(file, data, size);
    NuFileWrite(fhout, data, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(data, SCENE_FILE, 935);
}

/* Expand the object bounds by each billboard's larger dimension. */
static void CalcDimsAddFaceOn(NUFACEONGEOM *geom)
{
    int i;

    for (i = 0; i < geom->nfaceons; i++) {
        NUFACEON *face = &geom->faceons[i];
        float r = face->width;
        if (r < face->height)
            r = face->height;
        if (face->point.x - r < nugscn_gobj_min.x)
            nugscn_gobj_min.x = face->point.x - r;
        if (face->point.y - r < nugscn_gobj_min.y)
            nugscn_gobj_min.y = face->point.y - r;
        if (face->point.z - r < nugscn_gobj_min.z)
            nugscn_gobj_min.z = face->point.z - r;
        if (face->point.x + r > nugscn_gobj_max.x)
            nugscn_gobj_max.x = face->point.x + r;
        if (face->point.y + r > nugscn_gobj_max.y)
            nugscn_gobj_max.y = face->point.y + r;
        if (face->point.z + r > nugscn_gobj_max.z)
            nugscn_gobj_max.z = face->point.z + r;
    }
}

/* Write the two box corners and two reserved words. The unused argument is a guess. */
static void CalcDimsWrite(NUVEC *origin)
{
    NuFileWrite(fhout, &nugscn_gobj_min, sizeof(NUVEC));
    NuFileWrite(fhout, &nugscn_gobj_max, sizeof(NUVEC));
    NuFileWriteInt(fhout, 0);
    NuFileWriteInt(fhout, 0);
}

/* Measure mesh geometry before emitting its packets and patching the triangle count. */
static void CvtNuIFFGeomDef(NUFILE file)
{
    NUVEC origin;
    char *refs;
    int lod, type, count, i, j, start, patch, end, triangles, size;

    NuFileWriteInt(fhout, NuFileReadInt(file));
    /* The reader discards these three padding words. */
    NuFileWriteInt(fhout, 1);
    NuFileWriteInt(fhout, 2);
    NuFileWriteInt(fhout, 3);
    if (nugscn_generate_colourref) {
        refs = NuMemAllocFn(GSC_COLOUR_BYTES, SCENE_FILE, 1050);
        NuCvtGeoBeginColourRef(refs);
    }
    /* Single-iteration loop preserved from the original object converter (guess). */
    for (lod = 0; lod < 1; lod++) {
        type = NuFileReadInt(file);
        NuFileWriteInt(fhout, type);
        nugscn_gobj_min.x = GSC_EXTREME;
        nugscn_gobj_min.y = GSC_EXTREME;
        nugscn_gobj_min.z = GSC_EXTREME;
        nugscn_gobj_max.x = -GSC_EXTREME;
        nugscn_gobj_max.y = -GSC_EXTREME;
        nugscn_gobj_max.z = -GSC_EXTREME;
        switch (type) {
        case NUGOBJ_MESH:
            NuFileRead(file, &origin, sizeof(origin));
            count = NuFileReadInt(file);
            NuFileWriteInt(fhout, count);
            NuFileWrite(fhout, &origin, sizeof(origin));
            patch = NuFilePos(fhout);
            NuFileWriteInt(fhout, 0);
            NuFileWriteInt(fhout, 0);
            NuFileWriteInt(fhout, 0);
            triangles = info_tricount + info_tristripcount;
            start = NuFilePos(file);
            for (i = 0; i < count; i++)
                CvtNuIFFGeom(file, 0);
            NuFileSeek(file, start, NUFILE_SEEK_START);
            for (j = 0; j < count; j++)
                CvtNuIFFGeom(file, 1);
            end = NuFilePos(fhout);
            NuFileSeek(fhout, patch, NUFILE_SEEK_START);
            NuFileWriteInt(fhout, info_tricount + info_tristripcount - triangles);
            NuFileSeek(fhout, end, NUFILE_SEEK_START);
            break;
        case NUGOBJ_FACEON:
            count = NuFileReadInt(file);
            NuFileWriteInt(fhout, count);
            NuFileWriteInt(fhout, 0);
            NuFileWriteInt(fhout, 0);
            for (i = 0; i < count; i++)
                CvtNuIFFFaceOnGeom(file);
            break;
        }
        CalcDimsWrite(&origin);
    }
    if (nugscn_generate_colourref) {
        size = NU_ALIGN16(NuCvtGeoEndColourRef() - refs);
        NuFileWriteInt(fhout, size);
        NuFileWriteInt(fhout, 0);
        NuFileWriteInt(fhout, 0);
        NuFileWriteInt(fhout, 0);
        if (size) {
            NuFileWrite(fhout, refs, size);
            info_colourrefsize += size;
        }
        NuMemFreeFn(refs, SCENE_FILE, 1135);
    }
}

/* Consume and discard the skin matrices and weights in a scene mesh. */
static void ReadNuIFFGeomSkin(NUFILE file)
{
    int count = NuFileReadInt(file);
    int i, j, size;
    NUSKIN *skin;

    if (count) {
        if (NuFileReadChar(file)) {
            NuErrorProlog(SCENE_FILE, 1207)("Skin in a scene !");
        } else {
            for (i = 0; i < count; i++) {
                skin = NuMemAllocFn(sizeof(*skin), SCENE_FILE, 1215);
                memset(skin, 0, sizeof(*skin));
                skin->vtxoffset = NuFileReadInt(file);
                skin->vtxcnt = NuFileReadInt(file);
                skin->mtxcnt = NuFileReadInt(file);
                skin->mtxid = NuMemAllocFn(skin->mtxcnt * sizeof(int), SCENE_FILE, 1220);
                for (j = 0; j < skin->mtxcnt; j++)
                    skin->mtxid[j] = NuFileReadInt(file);
                size = sizeof(float) * skin->vtxcnt * skin->mtxcnt;
                skin->weights = NuMemAllocFn(size, SCENE_FILE, 1224);
                NuFileRead(file, skin->weights, size);
                NuMemFreeFn(skin->weights, SCENE_FILE, 1228);
                NuMemFreeFn(skin->mtxid, SCENE_FILE, 1229);
                NuMemFreeFn(skin, SCENE_FILE, 1230);
            }
        }
    }
}

/* Read one mesh part and optionally emit aligned geometry packets. */
static void CvtNuIFFGeom(NUFILE file, int emit)
{
    unsigned int pad = 0;
    int material, aligned;

    if (emit) {
        pad = NuFilePos(fhout) + GSC_GEOM_HEADER;
        aligned = NU_ALIGN(pad, GSC_FILE_ALIGN);
        pad = aligned - pad;
        NuFileWriteInt(fhout, 0);
        NuFileWriteInt(fhout, pad);
    }
    material = NuFileReadInt(file);
    if (emit)
        NuFileWriteInt(fhout, material);
    ReadNuIFFGeomVtx(file);
    ReadNuIFFGeomVtxPrelight(file);
    if (emit) {
        while (pad) {
            NuFileWriteInt(fhout, 0);
            pad -= sizeof(int);
        }
    }
    CvtNuIFFGeomPrim(file, material, emit);
    ReadNuIFFGeomSkin(file);
    NuFileReadInt(file);
    NuMemFreeFn(cvtvtx, SCENE_FILE, 1287);
    if (cvtvtx_prelight) {
        NuMemFreeFn(cvtvtx_prelight, SCENE_FILE, 1290);
        cvtvtx_prelight = NULL;
        cvtvtx_prelight_nsets = 0;
        cvtvtx_prelight_cnt = 0;
    }
}

/* Convert a group of billboards and include them in the object bounds. */
static void CvtNuIFFFaceOnGeom(NUFILE file)
{
    NUFACEONGEOM geom;
    int material = NuFileReadInt(file);
    int size;

    NuFileWriteInt(fhout, material);
    geom.nfaceons = NuFileReadInt(file);
    geom.faceon_type = NuFileReadInt(file);
    NuFileWriteInt(fhout, geom.faceon_type);
    ReadNuIFFGeomVtxPrelight(file);
    geom.faceon_radius = 0.0f;
    NuFileWriteFloat(fhout, geom.faceon_radius);
    size = geom.nfaceons * sizeof(NUFACEON);
    geom.faceons = NuMemAllocFn(size, SCENE_FILE, 1333);
    NuFileRead(file, geom.faceons, size);
    MakeFaceOnDma(file, &geom, material);
    CalcDimsAddFaceOn(&geom);
    NuMemFreeFn(geom.faceons, SCENE_FILE, 1340);
    if (cvtvtx_prelight) {
        NuMemFreeFn(cvtvtx_prelight, SCENE_FILE, 1345);
        cvtvtx_prelight = NULL;
        cvtvtx_prelight_nsets = 0;
        cvtvtx_prelight_cnt = 0;
    }
}

/* Read vertices, expand the bounding box and convert diffuse colours. */
static void ReadNuIFFGeomVtx(NUFILE file)
{
    int count = NuFileReadInt(file);
    int size, i;

    cvtvtxcnt = count;
    if (count < 3)
        NuDebugMsgProlog(SCENE_FILE, 1380)("vtx cnt < 3");
    if (count) {
        size = count * sizeof(NUVTX_TC1);
        cvtvtx = NuMemAllocFn(size, SCENE_FILE, 1383);
        if (!cvtvtx)
            NuErrorProlog(SCENE_FILE, 1386)("Allocation error");
        NuFileRead(file, cvtvtx, size);
        for (i = 0; i < count; i++) {
            if (cvtvtx[i].pnt.x < nugscn_gobj_min.x)
                nugscn_gobj_min.x = cvtvtx[i].pnt.x;
            if (cvtvtx[i].pnt.y < nugscn_gobj_min.y)
                nugscn_gobj_min.y = cvtvtx[i].pnt.y;
            if (cvtvtx[i].pnt.z < nugscn_gobj_min.z)
                nugscn_gobj_min.z = cvtvtx[i].pnt.z;
            if (cvtvtx[i].pnt.x > nugscn_gobj_max.x)
                nugscn_gobj_max.x = cvtvtx[i].pnt.x;
            if (cvtvtx[i].pnt.y > nugscn_gobj_max.y)
                nugscn_gobj_max.y = cvtvtx[i].pnt.y;
            if (cvtvtx[i].pnt.z > nugscn_gobj_max.z)
                nugscn_gobj_max.z = cvtvtx[i].pnt.z;
            cvtvtx[i].diffuse = sceneColour(cvtvtx[i].diffuse);
        }
    }
}

/* Read prelighting sets and convert the first set of colours. */
static void ReadNuIFFGeomVtxPrelight(NUFILE file)
{
    int size, i;

    cvtvtx_prelight_nsets = NuFileReadInt(file);
    if (cvtvtx_prelight_nsets) {
        cvtvtx_prelight_type = NuFileReadInt(file);
        cvtvtx_prelight_cnt = NuFileReadInt(file);
        size = sizeof(NUCOLOUR32) * cvtvtx_prelight_cnt * cvtvtx_prelight_nsets;
        cvtvtx_prelight = NuMemAllocFn(size, SCENE_FILE, 1435);
        if (!cvtvtx_prelight)
            NuErrorProlog(SCENE_FILE, 1438)("Allocation error");
        NuFileRead(file, cvtvtx_prelight, size);
        for (i = 0; i < cvtvtx_prelight_cnt; i++)
            cvtvtx_prelight[i] = sceneColour(cvtvtx_prelight[i]);
    } else {
        cvtvtx_prelight_cnt = 0;
        cvtvtx_prelight = NULL;
        cvtvtx_prelight_type = 0;
    }
}

/* Dispatch indexed primitives and close the DMA chain on the output pass. */
static void CvtNuIFFGeomPrim(NUFILE file, int material, int emit)
{
    int count = NuFileReadInt(file);
    unsigned int size;
    int pos, start;

    if (!count)
        return;
    dmabuff = dmabase;
    pos = NuFilePos(fhout);
    start = dmabuff.intaddr - sizeof(int);
    NuCvtGeoSetColourRefOffset(pos - start);
    nucvtgeo_lasttag = NULL;
    tristream_header = NULL;
    if (count > 0) {
        do {
            switch (NuFileReadInt(file)) {
            case NUPT_NDXTRI:
                CvtNuIFFGeomTri(file, material, emit);
                break;
            case NUPT_NDXTRISTRIP:
                CvtNuIFFGeomTriStrip(file, material, emit);
                break;
            default:
                NuErrorProlog(SCENE_FILE, 1513)("Unknown primitive type");
                break;
            }
        } while (--count);
    }
    if (!emit)
        return;
    if (nucvtgeo_lasttag)
        nucvtgeo_lasttag->id = GSC_DMA_RETURN;
    else
        dmabuff.dmatag = vpDmaTag_Ret(dmabuff.dmatag);
    size = NU_ALIGN16(dmabuff.intaddr - dmabase.intaddr);
    if (size >= GSC_DMA_BYTES)
        NuErrorProlog(SCENE_FILE, 1529)("dmabuff overflow");
    NuFileWriteInt(fhout, size);
    NuFileWrite(fhout, dmabase.voidptr, size);
}

/* Build and write the DMA data for camera-facing or upright billboards. */
static void MakeFaceOnDma(NUFILE file, NUFACEONGEOM *geom, int material)
{
    unsigned int size;
    int pos, start;

    dmabuff = dmabase;
    if (!dmabuff.voidptr)
        NuErrorProlog(SCENE_FILE, 1563)("Allocation error");
    pos = NuFilePos(fhout);
    start = dmabuff.intaddr - sizeof(int);
    NuCvtGeoSetColourRefOffset(pos - start);
    switch (geom->faceon_type) {
    case NUFACEON_FACEON:
        NuCvtDmaFaceOn(&dmabuff, geom->faceons, geom->nfaceons, cvtvtx_prelight_nsets,
                       cvtvtx_prelight, &cvtmtls[material]);
        break;
    case NUFACEON_FACEY:
        NuCvtDmaFaceY(&dmabuff, geom->faceons, geom->nfaceons, cvtvtx_prelight_nsets,
                      cvtvtx_prelight, &cvtmtls[material]);
        break;
    default:
        NuErrorProlog(SCENE_FILE, 1572)("Unknown faceon type");
        break;
    }
    dmabuff.dmatag = vpDmaTag_Ret(dmabuff.dmatag);
    size = NU_ALIGN16(dmabuff.intaddr - dmabase.intaddr);
    if (size >= GSC_DMA_BYTES)
        NuErrorProlog(SCENE_FILE, 1580)("dmabuff overflow");
    NuFileWriteInt(fhout, size);
    NuFileWrite(fhout, dmabase.voidptr, size);
}

/* Convert indexed triangles in batches of complete triangles to a triangle stream or DMA. */
static void CvtNuIFFGeomTri(NUFILE file, int material, int emit)
{
    int count = NuFileReadInt(file);
    int size = count * sizeof(short);
    short *indices;
    int batch;

    cvtpd = NuMemAllocFn(size, SCENE_FILE, 1610);
    if (!cvtpd)
        NuErrorProlog(SCENE_FILE, 1612)("Allocation error");
    NuFileRead(file, cvtpd, size);
    if (emit) {
        indices = cvtpd;
        NuCvtCalcFastPoint(&nugscn_gobj_min, &nugscn_gobj_max, &cvtmtls[material]);
        if (cvtmtls[material].attrib.ot == 1) {
            if (!tristream_header) {
                tristream_header = dmabuff.tristream;
                dmabuff.u8 += sizeof(sceDmaTag);
                tristream_header->count = 0;
            }
            tristream_header->count += NuCvtTriStreamCFromIdx(&dmabuff, cvtvtx, indices,
                                                              count, &cvtmtls[material]);
        } else {
            while (count > 0) {
                batch = MIN(count, GSC_BATCH_INDICES);
                count -= GSC_BATCH_INDICES;
                if (batch < 3 || batch % 3)
                    NuErrorProlog(SCENE_FILE, 1635)("dodgy makecnt");
                if (nucvtgeo_lasttag) {
                    nucvtgeo_lasttag->id = GSC_DMA_NEXT;
                    nucvtgeo_lasttag->next = (sceDmaTag *)(dmabuff.intaddr - dmabase.intaddr);
                }
                NuCvtDmaTriCFromIdx(&dmabuff, cvtvtx, cvtvtx_prelight_nsets, cvtvtx_prelight,
                                        indices, batch, &cvtmtls[material]);
                indices += batch;
                dmabuff.intaddr = NU_ALIGN(dmabuff.intaddr, GSC_FILE_ALIGN);
            }
        }
        if (NU_ALIGN16(dmabuff.intaddr - dmabase.intaddr) >= GSC_DMA_BYTES)
            NuErrorProlog(SCENE_FILE, 1648)("dmabuff overflow");
    }
    NuMemFreeFn(cvtpd, SCENE_FILE, 1650);
}

/* Convert indexed strips in whole-strip batches to a triangle stream or DMA. */
static void CvtNuIFFGeomTriStrip(NUFILE file, int material, int emit)
{
    int count = NuFileReadInt(file);
    int size = count * sizeof(short);
    short *indices;
    int batch;

    cvtpd = NuMemAllocFn(size, SCENE_FILE, 1735);
    if (!cvtpd)
        NuErrorProlog(SCENE_FILE, 1737)("Allocation error");
    NuFileRead(file, cvtpd, size);
    if (emit) {
        indices = cvtpd;
        NuCvtCalcFastPoint(&nugscn_gobj_min, &nugscn_gobj_max, &cvtmtls[material]);
        if (cvtmtls[material].attrib.ot == 1) {
            if (!tristream_header) {
                tristream_header = dmabuff.tristream;
                dmabuff.u8 += sizeof(sceDmaTag);
                tristream_header->count = 0;
            }
            tristream_header->count += NuCvtTriStripStreamCFromIdx(&dmabuff, cvtvtx, indices,
                                                              count, &cvtmtls[material]);
        } else {
            while (count > 0) {
                short *strip = indices;
                int limit = GSC_BATCH_INDICES;

                batch = 0;
                while (batch < count) {
                    int points = *strip;
                    int end = batch + 1;  /* Include the strip length word. */

                    end += points;
                    strip += points + 1;
                    if (end > limit)
                        break;
                    batch = end;
                }
                count -= batch;
                if (nucvtgeo_lasttag) {
                    nucvtgeo_lasttag->id = GSC_DMA_NEXT;
                    nucvtgeo_lasttag->next = (sceDmaTag *)(dmabuff.intaddr - dmabase.intaddr);
                }
                NuCvtDmaTriStripCFromIdx(&dmabuff, cvtvtx, cvtvtx_prelight_nsets, cvtvtx_prelight,
                                        indices, batch, &cvtmtls[material]);
                indices += batch;
                dmabuff.intaddr = NU_ALIGN(dmabuff.intaddr, GSC_FILE_ALIGN);
            }
        }
        if (NU_ALIGN16(dmabuff.intaddr - dmabase.intaddr) >= GSC_DMA_BYTES)
            NuErrorProlog(SCENE_FILE, 1782)("dmabuff overflow");
        NuCvtCalcFastPoint(&nugscn_gobj_min, &nugscn_gobj_max, NULL);
    }
    NuMemFreeFn(cvtpd, SCENE_FILE, 1787);
}

/* Copy a length-prefixed name table. */
static void CvtNuIFFNameTable(NUFILE file)
{
    int size = NuFileReadInt(file);
    char *names = NuMemAllocFn(size, SCENE_FILE, 1835);

    NuFileRead(file, names, size);
    NuFileBeginBlkWrite(fhout, NU_NAMES, 0);
    NuFileWriteInt(fhout, size);
    NuFileWrite(fhout, names, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(names, SCENE_FILE, 1844);
}

/* Convert ASCII names to lower case before writing the name table. */
static void WriteNameTable(void)
{
    int size = nametable_free - nametable_base;
    int i;

    if (size) {
        NuFileBeginBlkWrite(fhout, NU_NAMES, 0);
        NuFileWriteInt(fhout, size);
        for (i = 0; i < size; i++) {
            nametable_base[i] = ASCII_LOWER(nametable_base[i]);
        }
        NuFileWrite(fhout, nametable_base, size);
        NuFileEndBlkWrite(fhout);
    }
}

/* Write the collected special object records if present. */
static void WriteSpecials(void)
{
    if (speccnt) {
        NuFileBeginBlkWrite(fhout, NU_SPECIALS, 0);
        NuFileWriteInt(fhout, speccnt);
        NuFileWriteInt(fhout, 0);
        NuFileWrite(fhout, fspecials, speccnt * sizeof(*fspecials));
        NuFileEndBlkWrite(fhout);
    }
}

/* Write the collected spline data if present. */
static void WriteSplines(void)
{
    if (splcnt) {
        NuFileBeginBlkWrite(fhout, NU_SPLINES, 0);
        NuFileWriteInt(fhout, splcnt);
        NuFileWriteInt(fhout, sploutptr.intaddr - splout.intaddr);
        NuFileWrite(fhout, splout.voidptr, sploutptr.intaddr - splout.intaddr);
        NuFileEndBlkWrite(fhout);
    }
}

/* Convert instances and their optional animation block. */
static void CvtNuIFFInstSet(NUFILE file)
{
    int count = NuFileReadInt(file);
    int size, animCount, animSize;
    NUINSTANCE *list;
    NUINSTANIM *anims;

    size = count * sizeof(*list);
    list = NuMemAllocFn(size, SCENE_FILE, 1930);
    NuFileRead(file, list, size);
    NuFileBeginBlkWrite(fhout, NU_INSTANCES, 0);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    NuFileWrite(fhout, list, size);
    NuFileEndBlkWrite(fhout);
    animCount = NuFileReadInt(file);
    if (animCount) {
        animSize = animCount * sizeof(*anims);
        anims = NuMemAllocFn(animSize, SCENE_FILE, 1944);
        NuFileRead(file, anims, animSize);
        NuFileBeginBlkWrite(fhout, NU_INST_ANIMS, 0);
        NuFileWriteInt(fhout, animCount);
        NuFileWriteInt(fhout, 0);
        NuFileWrite(fhout, anims, animSize);
        NuFileEndBlkWrite(fhout);
        NuMemFreeFn(anims, SCENE_FILE, 1954);
    }
    NuMemFreeFn(list, SCENE_FILE, 1957);
}

/* Convert the instance ID array. */
static void CvtNuIFFInstIds(NUFILE file)
{
    int count = NuFileReadInt(file);
    int size;
    short *ids;

    size = count * sizeof(*ids);
    ids = NuMemAllocFn(size, SCENE_FILE, 1969);
    NuFileRead(file, ids, size);
    NuFileBeginBlkWrite(fhout, NU_INST_IDS, 0);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    NuFileWrite(fhout, ids, size);
    NuFileEndBlkWrite(fhout);
}

/* Emit the animation graph with address fixups for every pointer in the file. */
static void CvtNuIFFAnimationLibrary(NUFILE file)
{
    unsigned char i, j, k, channel;
    int used = 0;
    NUANIMDATA **table, *anim;
    unsigned int count;
    NUANIMDATACHUNK *chunk;
    NUANIMCURVESET *set;
    NUANIMCURVE *curve;

    NuFileInitAddress(GSC_ADDRESS_COUNT);
    count = (unsigned char)NuFileReadChar(file);
    if (count) {
        table = NuMemAllocFn(count * sizeof(*table), SCENE_FILE, 1993);
        memset(table, 0, count * sizeof(*table));
        for (i = 0; i < count; i++)
            if (NuFileReadChar(file))
                table[i] = NuAnimDataRead(file);

        NuFileBeginBlkWrite(fhout, NU_ANIMLIB, 0);
        NuFileWriteInt(fhout, count);
        NuFileWriteInt(fhout, 0);
        for (i = 0; i < count; i++) {
            if (table[i]) {
                used++;
                NuFileWriteAddress(fhout, table[i]);
            } else {
                NuFileWriteInt(fhout, 0);
            }
        }
        NuFileAlign(file, NU_ALIGN_MASK);
        NuFileWriteInt(fhout, used);
        for (i = 0; i < count; i++) {
            anim = table[i];
            if (!anim)
                continue;
            NuFileSetAddress(fhout, anim);
            NuFileWriteFloat(fhout, anim->time);
            NuFileWriteInt(fhout, 0);
            NuFileWriteInt(fhout, anim->nchunks);
            NuFileWriteAddress(fhout, anim->chunks);
            NuFileSetAddress(fhout, anim->chunks);
            for (j = 0; j < anim->nchunks; j++)
                NuFileWriteAddress(fhout, anim->chunks[j]);
            NuFileAlign(file, NU_ALIGN_MASK);

            for (j = 0; j < anim->nchunks; j++) {
                chunk = anim->chunks[j];
                NuFileSetAddress(fhout, chunk);
                NuFileWriteInt(fhout, chunk->numnodes);
                NuFileWriteInt(fhout, chunk->num_valid_animcurvesets);
                NuFileWriteAddress(fhout, chunk->animcurvesets);
                NuFileWriteInt(fhout, 0);
                NuFileWriteInt(fhout, 0);
                NuFileAlign(file, NU_ALIGN_MASK);
                NuFileSetAddress(fhout, chunk->animcurvesets);
                for (k = 0; k < chunk->numnodes; k++)
                    NuFileWriteAddress(fhout, chunk->animcurvesets[k]);
                NuFileAlign(file, NU_ALIGN_MASK);

                for (k = 0; k < chunk->numnodes; k++) {
                    set = chunk->animcurvesets[k];
                    NuFileSetAddress(fhout, set);
                    NuFileWriteInt(fhout, set->flags);
                    NuFileWriteAddress(fhout, set->constants);
                    NuFileWriteAddress(fhout, set->set);
                    NuFileWriteChar(fhout, set->ncurves);
                    NuFileWriteChar(fhout, set->pad[0]);
                    NuFileWriteChar(fhout, set->pad[1]);
                    NuFileWriteChar(fhout, set->pad[2]);
                    NuFileSetAddress(fhout, set->set);
                    for (channel = 0; channel < set->ncurves; channel++)
                        NuFileWriteAddress(fhout, set->set[channel]);
                    NuFileAlign(file, NU_ALIGN_MASK);
                    for (channel = 0; channel < set->ncurves; channel++) {
                        curve = set->set[channel];
                        if (curve) {
                            NuFileSetAddress(fhout, curve);
                            NuFileWriteInt(fhout, curve->mask);
                            NuFileWriteAddress(fhout, curve->animkeys);
                            NuFileWriteInt(fhout, curve->numkeys);
                            NuFileWriteInt(fhout, curve->flags);
                        }
                    }
                    NuFileAlign(file, NU_ALIGN_MASK);
                    for (channel = 0; channel < set->ncurves; channel++) {
                        curve = set->set[channel];
                        if (curve) {
                            NuFileSetAddress(fhout, curve->animkeys);
                            NuFileWrite(fhout, curve->animkeys, curve->numkeys * sizeof(NUANIMKEY));
                        }
                    }
                    NuFileSetAddress(fhout, set->constants);
                    NuFileWrite(fhout, set->constants, set->ncurves * sizeof(float));
                    NuFileAlign(file, NU_ALIGN_MASK);
                }
            }
        }
        NuFileEndBlkWrite(fhout);
        for (i = 0; i < count; i++)
            if (table[i])
                NuAnimDataDestroy(table[i]);
        NuFilePatchAddress(fhout);
        NuMemFreeFn(table, SCENE_FILE, 2123);
    }
    NuFileTidyAddress();
}

/* Convert the special objects. */
static void CvtNuIFFSpecialObjects(NUFILE file)
{
    int count = NuFileReadInt(file);
    int size;
    NUFSPECIAL *specials;

    if (!count)
        return;
    size = count * sizeof(*specials);
    specials = NuMemAllocFn(size, SCENE_FILE, 2136);
    NuFileRead(file, specials, size);
    NuFileBeginBlkWrite(fhout, NU_SPECIALS, 0);
    NuFileWriteInt(fhout, count);
    NuFileWriteInt(fhout, 0);
    NuFileWrite(fhout, specials, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(specials, SCENE_FILE, 2146);
}

/* Convert a source scene and write its collected names, specials and splines. */
static void CvtNuIFFScene(NUFILE file)
{
    int tag, size, i;

    refcnt = 0;
    speccnt = 0;
    instances = NuMemAllocFn(GSC_MAX_INSTANCES * sizeof(*instances), SCENE_FILE, 2165);
    fspecials = NuMemAllocFn(GSC_MAX_INSTANCES * sizeof(*fspecials), SCENE_FILE, 2166);
    splout.voidptr = NuMemAllocFn(GSC_SPLINE_BYTES, SCENE_FILE, 2167);
    sploutptr = splout;
    splcnt = 0;
    while ((tag = NuFileBeginBlkRead(file, 0)) != 0) {
        switch (tag) {
        case NU_TEXTURES:
            CvtNuIFFTextureSet(file);
            break;
        case NU_MATERIALS:
            CvtNuIFFMaterialSet(file);
            break;
        case NU_GEOM_SET:
            CvtNuIFFGobjSet(file);
            break;
        case NU_SPLINES:
            CvtNuIFFSplineSet(file);
            break;
        case NU_NODE_SET:
            sc_nnodes = NuFileReadInt(file);
            size = NuFileReadInt(file);
            sc_names = NuMemAllocFn(sc_nnodes * sizeof(char *), SCENE_FILE, 1810);
            sc_strings = NuMemAllocFn(size, SCENE_FILE, 1811);
            NuFileRead(file, sc_strings, size);
            for (i = 0; i < sc_nnodes; i++)
                sc_names[i] = &sc_strings[NuFileReadInt(file)];
            break;
        }
        NuFileEndBlkRead(file);
    }
    WriteNameTable();
    WriteSpecials();
    WriteSplines();
    if (splout.voidptr)
        NuMemFreeFn(splout.voidptr, SCENE_FILE, 2191);
}

/* Convert game scene blocks. */
static void CvtNuIFFGScene(NUFILE file)
{
    int tag;

    refcnt = 0;
    speccnt = 0;
    instances = NuMemAllocFn(GSC_MAX_INSTANCES * sizeof(*instances), SCENE_FILE, 2210);
    fspecials = NuMemAllocFn(GSC_MAX_INSTANCES * sizeof(*fspecials), SCENE_FILE, 2211);
    splout.voidptr = NuMemAllocFn(GSC_SPLINE_BYTES, SCENE_FILE, 2212);
    sploutptr = splout;
    splcnt = 0;
    while ((tag = NuFileBeginBlkRead(file, 0)) != 0) {
        switch (tag) {
        case NU_TEXTURES:
            CvtNuIFFTextureSet(file);
            break;
        case NU_MATERIALS:
            CvtNuIFFMaterialSet(file);
            break;
        case NU_GEOM_SET:
            CvtNuIFFGobjSet(file);
            break;
        case NU_SPLINES:
            CvtNuIFFGSplineSet(file);
            break;
        case NU_INSTANCES:
            CvtNuIFFInstSet(file);
            break;
        case NU_INST_IDS:
            CvtNuIFFInstIds(file);
            break;
        case NU_ANIMLIB:
            CvtNuIFFAnimationLibrary(file);
            break;
        case NU_NAMES:
            CvtNuIFFNameTable(file);
            break;
        case NU_SPECIALS:
            CvtNuIFFSpecialObjects(file);
            break;
        case NU_TEXANIMS:
            CvtNuIFFTexAnimSet(file);
            break;
        case NU_PORTALS:
            CvtNuIFFPortalSet(file);
            break;
        case NU_BOUNDS:
            CvtNuIFFBoundsSet(file);
            break;
        case NU_PRELIGHT:
            CvtNuIFFPassThrough(file, NU_PRELIGHT, 0);
            break;
        }
        NuFileEndBlkRead(file);
    }
    if (splout.voidptr)
        NuMemFreeFn(splout.voidptr, SCENE_FILE, 2241);
}

/* Convert a scene file to native blocks and log its resource totals. */
int NuGScnConvertScene(char *output, char *input)
{
    NUFILE file;
    void *storage;

    info_pktcnt = 0;
    info_tristripcount = 0;
    info_tricount = 0;
    info_stripcount = 0;
    info_texturecount = 0;
    info_texturesize = 0;
    cvtmtls = NULL;
    nametable_base = nametable_free = NuMemAllocFn(GSC_NAME_BYTES, SCENE_FILE, 2271);
    storage = NuMemAllocFn(GSC_DMA_BYTES + sizeof(int), SCENE_FILE, 2272);
    dmabase.intaddr = NU_ALIGN((unsigned int)storage, GSC_FILE_ALIGN);
    fhout = NuFileOpen(output, NUFILE_WRITE);
    if (fhout) {
        NuFileBeginBlkWrite(fhout, NU_SCENE, 1);
        NuFileWriteInt(fhout, scene_version);
        NuFileWriteInt(fhout, 0);
        file = NuFileOpen(input, NUFILE_READ);
        if (file) {
            switch (NuFileBeginBlkRead(file, 0)) {
            case NU_SCENE:
                CvtNuIFFScene(file);
                break;
            case NU_GSCENE:
                CvtNuIFFGScene(file);
                break;
            }
            NuFileEndBlkRead(file);
            NuFileClose(file);
        }
        NuFileEndBlkWrite(fhout);
        NuFileClose(fhout);
        if (cvtmtls)
            NuMemFreeFn(cvtmtls, SCENE_FILE, 2303);
        if (storage)
            NuMemFreeFn(storage, SCENE_FILE, 2306);
    }
    NuDebugMsgProlog(SCENE_FILE, 2309)("***************************************************************");
    NuDebugMsgProlog(SCENE_FILE, 2310)("Total strips in scene: %d", info_stripcount);
    NuDebugMsgProlog(SCENE_FILE, 2311)("Total triangles in strips in scene: %d", info_tristripcount);
    NuDebugMsgProlog(SCENE_FILE, 2312)("Total individual triangles in scene: %d", info_tricount);
    NuDebugMsgProlog(SCENE_FILE, 2313)("Total textures in scene: %d", info_texturecount);
    NuDebugMsgProlog(SCENE_FILE, 2314)("Total texture memory used by scene: %d", info_texturesize);
    NuDebugMsgProlog(SCENE_FILE, 2315)("Total memory used by colourrefs: %d", info_colourrefsize);
    NuDebugMsgProlog(SCENE_FILE, 2316)("***************************************************************");
    return 1;
}

/* Create native textures in order, skipping the alignment data in the file. */
static void ReadTextureSet(NUFILE file)
{
    int count, i, size, skip;
    void *data;

    NuDebugMsgProlog(SCENE_FILE, 2406)("Reading type 2 texture set header...");
    count = NuFileReadInt(file);
    NuFileReadInt(file);
    gscene->tids = sceneAlloc(count * sizeof(int), 4);
    memset(gscene->tids, 0, count * sizeof(int));
    gscene->numtid = count;
    for (i = 0; i < count; i++) {
        size = NuFileReadInt(file);
        skip = NuFileReadInt(file);
        if (!skip) {
            NuFileReadInt(file);
            NuFileReadInt(file);
        } else {
            NuFileSeek(file, skip, NUFILE_SEEK_CURRENT);
        }
        data = NuMemFileAddr(file);
        NuMemFileSeek(file, size, NUFILE_SEEK_CURRENT);
        gscene->tids[i] = NuTexCreateNative(data);
    }
}

/* Resolve the second material for effects which use another context. */
static void SpecialGSceneMtlFixup(NUGSCENE *scene, int index)
{
    NUMTL *mtl = scene->mtls[index];

    if (mtl->fxid == NU_FX_PAIR_A || mtl->fxid == NU_FX_PAIR_B) {
        mtl->fx2.voidptr = scene->mtls[mtl->fx1.s32];
        scene->mtls[mtl->fx1.s32]->context = 1;
        NuMtlUpdate(scene->mtls[mtl->fx1.s32]);
    }
}

/* Register in-place materials and reconnect texture IDs and material chains. */
static void ReadMaterialSet(NUFILE file)
{
    int count, i;
    NUMTL *next;

    NuDebugMsgProlog(SCENE_FILE, 2502)("Reading Type 2 Material set...");
    count = NuFileReadInt(file);
    NuFileReadInt(file);
    gscene->mtls = sceneAlloc(count * sizeof(NUMTL *), 4);
    gscene->nummtl = count;
    for (i = 0; i < count; i++) {
        gscene->mtls[i] = NuMemFileAddr(file);
        NuMemFileSeek(file, sizeof(NUMTL), NUFILE_SEEK_CURRENT);
        if (gscene->mtls[i]->tid == NU_NO_TEXTURE)
            gscene->mtls[i]->tid = 0;
        else
            gscene->mtls[i]->tid = gscene->tids[gscene->mtls[i]->tid];
        if ((int)gscene->mtls[i]->next == NU_NO_MATERIAL)
            gscene->mtls[i]->next = NULL;
        next = gscene->mtls[i]->next;
        if (nugscn_mtlupdate_enabled) {
            NuDisableVBlank();
            in_protected_bit = 1;
            NuMtlAdd(gscene->mtls[i]);
            gscene->mtls[i]->next = next;
            if (!NuMtlReadEvent(gscene->mtls[i]))
                NuMtlUpdate(gscene->mtls[i]);
            in_protected_bit = 0;
            NuEnableVBlank();
        }
    }
    for (i = 0; i < count; i++) {
        /* The stored link is a one-based index until this pass. */
        unsigned int link = (unsigned int)gscene->mtls[i]->next;

        if (link == (unsigned int)NU_NO_MATERIAL)
            gscene->mtls[i]->next = NULL;
        else if (link > 0 && link <= NU_MATERIAL_INDEX_MAX)
            gscene->mtls[i]->next = gscene->mtls[link - 1];
        SpecialGSceneMtlFixup(gscene, i);
    }
    NuDebugMsgProlog(SCENE_FILE, 2568)("Added %d scene materials", count);
}

/* Duplicate a scene with private instance and special arrays and shared resources. */
NUGSCENE *NuGScnDuplicate(NUGSCENE *scene, VARIPTR *buffer)
{
    NUGSCENE *copy;
    int i;

    ALIGN_BUFFER(buffer);
    copy = buffer->voidptr;
    buffer->u8 += sizeof(*copy);
    *copy = *scene;
    ALIGN_BUFFER(buffer);
    copy->instances = buffer->voidptr;
    buffer->u8 += copy->numinstance * sizeof(NUINSTANCE);
    for (i = 0; i < copy->numinstance; i++)
        copy->instances[i] = scene->instances[i];
    ALIGN_BUFFER(buffer);
    copy->specials = buffer->voidptr;
    buffer->u8 += copy->numspecial * sizeof(NUSPECIAL);
    for (i = 0; i < copy->numspecial; i++) {
        copy->specials[i] = scene->specials[i];
        copy->specials[i].instance = &copy->instances[scene->specials[i].instance - scene->instances];
    }
    return copy;
}

/* Bind mesh and billboard packets in place, fix DMA links and compute object radii. */
static void ReadObjSet(NUFILE file)
{
    NUVEC origin;
    int count, colours, i, j, k, lod, flags, parts, pad, size, triangles;
    NUGOBJ *obj;
    NUGEOM *geom;
    NUFACEONGEOM *face;
    sceDmaTag *tag, *base;

    memset(&origin, 0, sizeof(origin));
    NuDebugMsgProlog(SCENE_FILE, 2635)("Reading Objset set...");
    count = NuFileReadInt(file);
    colours = NuFileReadInt(file);
    gscene->gobjs = sceneAlloc(count * sizeof(*gscene->gobjs), 4);
    memset(gscene->gobjs, 0, count * sizeof(*gscene->gobjs));
    gscene->numgobj = count;
    for (i = 0; i < count; i++) {
        flags = NuFileReadInt(file);
        NuFileReadInt(file);
        NuFileReadInt(file);
        NuFileReadInt(file);
        obj = sceneAlloc(sizeof(NUGOBJ), 4);
        gscene->gobjs[i] = obj;
        memset(obj, 0, sizeof(*obj));
        obj->flags = flags;
        /* Single-iteration loop preserved from the original loader (guess). */
        for (lod = 0; lod < 1; lod++, obj++) {
            obj->type = NuFileReadInt(file);
            switch (obj->type) {
            case NUGOBJ_MESH:
                parts = NuFileReadInt(file);
                NuFileRead(file, &obj->origin, sizeof(NUVEC));
                geom = sceneAlloc(parts * sizeof(*geom), 4);
                memset(geom, 0, parts * sizeof(*geom));
                triangles = NuFileReadInt(file);
                NuFileReadInt(file);
                NuFileReadInt(file);
                obj->geom = geom;
                /* The mesh array is cleared again after the three header reads. */
                memset(geom, 0, parts * sizeof(*geom));
                for (j = 0; j < parts; j++, geom++) {
                    if (j != parts - 1)
                        geom->next = geom + 1;
                    NuFileReadInt(file);
                    pad = NuFileReadInt(file);
                    geom->mtl = gscene->mtls[NuFileReadInt(file)];
                    NuMemFileSeek(file, pad, NUFILE_SEEK_CURRENT);
                    size = NuFileReadInt(file);
                    if (size & NU_ALIGN_MASK)
                        NuErrorProlog(SCENE_FILE, 2694)("invalid qwc");
                    if (geom->mtl->attrib.ot == 1) {
                        geom->tristream = NuMemFileAddr(file);
                        for (k = 0; k < geom->tristream->count; k++)
                            geom->tristream->tris[k].dt.next = (sceDmaTag *)geom->tristream->tris[k].pnts;
                    } else {
                        geom->dmastream = NuMemFileAddr(file);
                        if ((unsigned int)geom->dmastream & (GSC_FILE_ALIGN - 1))
                            NuDebugMsgProlog(SCENE_FILE, 2705)("Geom DMASTREAM not 128 byte aligned");
                        base = tag = geom->dmastream;
                        while (tag->id == GSC_DMA_NEXT) {
                            tag->next = (sceDmaTag *)((int)tag->next + (int)base);
                            tag = tag->next;
                        }
                    }
                    NuMemFileSeek(file, size, NUFILE_SEEK_CURRENT);
                }
                obj->colourref_size = triangles;
                break;
            case NUGOBJ_FACEON:
                parts = NuFileReadInt(file);
                NuFileReadInt(file);
                NuFileReadInt(file);
                obj->origin = origin;
                face = sceneAlloc(parts * sizeof(*face), 4);
                memset(face, 0, parts * sizeof(*face));
                obj->faceon_geom = face;
                for (j = 0; j < parts; j++, face++) {
                    if (j != parts - 1)
                        face->next = face + 1;
                    face->mtl = gscene->mtls[NuFileReadInt(file)];
                    face->faceon_type = NuFileReadInt(file);
                    face->faceon_radius = NuFileReadFloat(file);
                    size = NuFileReadInt(file);
                    face->dmastream = NuMemFileAddr(file);
                    NuMemFileSeek(file, size, NUFILE_SEEK_CURRENT);
                }
                break;
            default:
                NuErrorProlog(SCENE_FILE, 2755)("Unknown geom type");
                break;
            }
            NuFileRead(file, &obj->min, sizeof(NUVEC));
            NuFileRead(file, &obj->max, sizeof(NUVEC));
            NuFileReadInt(file);
            NuFileReadInt(file);
            obj->cntr.x = (obj->min.x + obj->max.x) * 0.5f;
            obj->cntr.y = (obj->min.y + obj->max.y) * 0.5f;
            obj->cntr.z = (obj->min.z + obj->max.z) * 0.5f;
            obj->r2 = obj->min.x * obj->min.x + obj->min.y * obj->min.y + obj->min.z * obj->min.z;
            obj->r2 = maxFloat(obj->r2, obj->max.x * obj->max.x + obj->min.y * obj->min.y + obj->min.z * obj->min.z);
            obj->r2 = maxFloat(obj->r2, obj->min.x * obj->min.x + obj->max.y * obj->max.y + obj->min.z * obj->min.z);
            obj->r2 = maxFloat(obj->r2, obj->max.x * obj->max.x + obj->max.y * obj->max.y + obj->min.z * obj->min.z);
            obj->r2 = maxFloat(obj->r2, obj->min.x * obj->min.x + obj->min.y * obj->min.y + obj->max.z * obj->max.z);
            obj->r2 = maxFloat(obj->r2, obj->max.x * obj->max.x + obj->min.y * obj->min.y + obj->max.z * obj->max.z);
            obj->r2 = maxFloat(obj->r2, obj->min.x * obj->min.x + obj->max.y * obj->max.y + obj->max.z * obj->max.z);
            obj->r2 = maxFloat(obj->r2, obj->max.x * obj->max.x + obj->max.y * obj->max.y + obj->max.z * obj->max.z);
            obj->r = NuFsqrt(obj->r2);
            obj->cntr_r2 = (obj->min.x - obj->cntr.x) * (obj->min.x - obj->cntr.x)
                         + (obj->min.y - obj->cntr.y) * (obj->min.y - obj->cntr.y)
                         + (obj->min.z - obj->cntr.z) * (obj->min.z - obj->cntr.z);
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->max.x - obj->cntr.x) * (obj->max.x - obj->cntr.x)
                                                + (obj->min.y - obj->cntr.y) * (obj->min.y - obj->cntr.y)
                                                + (obj->min.z - obj->cntr.z) * (obj->min.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->min.x - obj->cntr.x) * (obj->min.x - obj->cntr.x)
                                                + (obj->max.y - obj->cntr.y) * (obj->max.y - obj->cntr.y)
                                                + (obj->min.z - obj->cntr.z) * (obj->min.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->max.x - obj->cntr.x) * (obj->max.x - obj->cntr.x)
                                                + (obj->max.y - obj->cntr.y) * (obj->max.y - obj->cntr.y)
                                                + (obj->min.z - obj->cntr.z) * (obj->min.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->min.x - obj->cntr.x) * (obj->min.x - obj->cntr.x)
                                                + (obj->min.y - obj->cntr.y) * (obj->min.y - obj->cntr.y)
                                                + (obj->max.z - obj->cntr.z) * (obj->max.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->max.x - obj->cntr.x) * (obj->max.x - obj->cntr.x)
                                                + (obj->min.y - obj->cntr.y) * (obj->min.y - obj->cntr.y)
                                                + (obj->max.z - obj->cntr.z) * (obj->max.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->min.x - obj->cntr.x) * (obj->min.x - obj->cntr.x)
                                                + (obj->max.y - obj->cntr.y) * (obj->max.y - obj->cntr.y)
                                                + (obj->max.z - obj->cntr.z) * (obj->max.z - obj->cntr.z));
            obj->cntr_r2 = maxFloat(obj->cntr_r2, (obj->max.x - obj->cntr.x) * (obj->max.x - obj->cntr.x)
                                                + (obj->max.y - obj->cntr.y) * (obj->max.y - obj->cntr.y)
                                                + (obj->max.z - obj->cntr.z) * (obj->max.z - obj->cntr.z));
            obj->cntr_r = NuFsqrt(obj->cntr_r2);
        }
        gscene->gobjs[i]->focolourref = NULL;
        gscene->gobjs[i]->colourref = NULL;
        if (colours == 1) {
            gscene->gobjs[i]->colourref_size = NuFileReadInt(file);
            NuFileReadInt(file);
            NuFileReadInt(file);
            NuFileReadInt(file);
            if (gscene->gobjs[i]->colourref_size) {
                gscene->gobjs[i]->colourref = NuMemFileAddr(file);
                NuMemFileSeek(file, gscene->gobjs[i]->colourref_size, NUFILE_SEEK_CURRENT);
                NuCvtGeoFixup(gscene->gobjs[i]->colourref, readfile_base.voidptr);
            }
        }
    }
}

/* Resolve in-place texture animations and link their script environments. */
static void ReadTexAnimSet(NUFILE file)
{
    static int i;
    int j;
    short *tids;
    VARIPTR cursor, start;
    NUTEXANIM *anim;
    NUTEXANIMF *stored;
    NUTEXANIMPROG *prog;

    NuDebugMsgProlog(SCENE_FILE, 2848)("Reading Animated texture set...");
    gscene->numtexanims = NuFileReadInt(file);
    NuFileReadInt(file);
    gscene->texanims = NuMemFileAddr(file);
    NuMemFileSeek(file, gscene->numtexanims * sizeof(NUTEXANIM), NUFILE_SEEK_CURRENT);
    NuFileReadInt(file);
    tids = NuMemFileAddr(file);
    for (i = 0; i < gscene->numtexanims; i++) {
        anim = &gscene->texanims[i];
        stored = (NUTEXANIMF *)anim;
        anim->succ = NULL;
        anim->prev = NULL;
        anim->tids = &tids[stored->tids];
        /* This compiler reuses the original tids word in the remap loop. */
        for (j = 0; j < anim->numtids; j++)
            anim->tids[j] = gscene->tids[anim->tids[j]];
        anim->ntaname = &gscene->nametable[stored->ntaname];
        anim->scriptname = &gscene->nametable[stored->scriptname];
        anim->mtl = gscene->mtls[stored->mtl];
        anim->dynalloc = 0;
        prog = NuTexAnimProgFind(anim->scriptname);
        start.intaddr = sceneAddress(16);
        cursor = start;
        anim->env = NuTexAnimEnvCreate(&cursor, anim->mtl, anim->tids, prog);
        sceneAlloc(cursor.intaddr - start.intaddr, 16);
    }
    for (i = 0; i < gscene->numtexanims - 1; i++) {
        gscene->texanims[i].succ = &gscene->texanims[i] + 1;
        gscene->texanims[i].succ->prev = &gscene->texanims[i];
    }
    NuTexAnimAddList(gscene->texanims);
}

/* Resolve allocated texture animations and link their script environments. */
void ReadNuIFFTexAnimSet(NUFILE file, NUGSCENE *scene, short *tids)
{
    int i, j, size;
    NUTEXANIM *anim;
    NUTEXANIMF *stored;
    NUTEXANIMPROG *prog;

    NuDebugMsgProlog(SCENE_FILE, 2904)("Reading Animated texture set...");
    scene->numtexanims = NuFileReadInt(file);
    NuFileReadInt(file);
    scene->texanims = NuMemAllocFn(scene->numtexanims * sizeof(NUTEXANIM), SCENE_FILE, 2911);
    NuFileRead(file, scene->texanims, scene->numtexanims * sizeof(NUTEXANIM));
    size = NuFileReadInt(file) * sizeof(short);
    scene->texanim_tids = NuMemAllocFn(size, SCENE_FILE, 2916);
    NuFileRead(file, scene->texanim_tids, size);
    for (i = 0; i < scene->numtexanims; i++) {
        short *ids = scene->texanim_tids;

        anim = &scene->texanims[i];
        stored = (NUTEXANIMF *)anim;
        anim->succ = NULL;
        anim->prev = NULL;
        anim->dynalloc = 0;
        anim->tids = &ids[stored->tids];
        /* This compiler reuses the original tids word in the remap loop. */
        for (j = 0; j < anim->numtids; j++)
            anim->tids[j] = tids[anim->tids[j]];
        anim->ntaname = &scene->nametable[stored->ntaname];
        anim->scriptname = &scene->nametable[stored->scriptname];
        anim->mtl = scene->mtls[stored->mtl];
        prog = NuTexAnimProgFind(anim->scriptname);
        anim->env = NuTexAnimEnvCreate(NULL, anim->mtl, anim->tids, prog);
    }
    for (i = 0; i < scene->numtexanims - 1; i++) {
        scene->texanims[i].succ = &scene->texanims[i] + 1;
        scene->texanims[i].succ->prev = &scene->texanims[i];
    }
    NuTexAnimAddList(scene->texanims);
}

/* Resolve the field-relative offsets in a scene animation library. */
static void ReadAnimationLibrary(NUFILE file)
{
    int count, i, j, k, channel;
    NUANIMDATA *anim;
    NUANIMDATACHUNK *chunk;
    NUANIMCURVESET *set;
    NUANIMCURVE *curve;

    count = NuFileReadInt(file);
    NuFileReadInt(file);
    gscene->instanimdata = NuMemFileAddr(file);
    for (i = 0; i < count; i++) {
        FIX_RELATIVE(gscene->instanimdata[i]);
        anim = gscene->instanimdata[i];
        if (!anim)
            continue;
        FIX_RELATIVE(anim->chunks);
        for (j = 0; j < anim->nchunks; j++) {
            FIX_RELATIVE(anim->chunks[j]);
            chunk = anim->chunks[j];
            FIX_RELATIVE(chunk->animcurvesets);
            for (k = 0; k < chunk->numnodes; k++) {
                FIX_RELATIVE(chunk->animcurvesets[k]);
                set = chunk->animcurvesets[k];
                FIX_RELATIVE(set->constants);
                FIX_RELATIVE(set->set);
                for (channel = 0; channel < set->ncurves; channel++) {
                    if (set->set[channel]) {
                        FIX_RELATIVE(set->set[channel]);
                        curve = set->set[channel];
                        FIX_RELATIVE(curve->animkeys);
                    }
                }
            }
        }
    }
}

/* Copy the portal block to the converted scene. */
static void CvtNuIFFPortalSet(NUFILE file)
{
    int size = NuFileGetBlkSize(file);
    void *data = NuMemAllocFn(size, SCENE_FILE, 3077);

    NuFileRead(file, data, size);
    NuFileBeginBlkWrite(fhout, NU_PORTALS, 0);
    NuFileWrite(fhout, data, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(data, SCENE_FILE, 3092);
}

/* Map portal arrays and turn the point and room indices into pointers. */
static void ReadPortalSet(NUFILE file)
{
    NUPORTALINFO *info = &gscene->portal_info;
    int i;

    NuDebugMsgProlog(SCENE_FILE, 3104)("Reading Portal set...");
    info->nportals = NuFileReadShort(file);
    info->nrooms = NuFileReadShort(file);
    info->ninstances = NuFileReadShort(file);
    info->nplanes = NuFileReadShort(file);
    info->npoints = NuFileReadShort(file);
    info->nportal_index = NuFileReadShort(file);
    NuFileReadShort(file);
    NuFileReadShort(file);
    info->instances = NuMemFileAddr(file);
    NuMemFileSeek(file, info->ninstances * sizeof(short), NUFILE_SEEK_CURRENT);
    info->planes = NuMemFileAddr(file);
    NuMemFileSeek(file, info->nplanes * sizeof(NUVEC4), NUFILE_SEEK_CURRENT);
    info->portal_index = NuMemFileAddr(file);
    NuMemFileSeek(file, info->nportal_index * sizeof(short), NUFILE_SEEK_CURRENT);
    info->points = NuMemFileAddr(file);
    NuMemFileSeek(file, info->npoints * sizeof(NUVEC), NUFILE_SEEK_CURRENT);
    info->rooms = NuMemFileAddr(file);
    NuMemFileSeek(file, info->nrooms * sizeof(NUROOM), NUFILE_SEEK_CURRENT);
    /* The original advances by a room-sized record here. */
    info->portals = NuMemFileAddr(file);
    NuMemFileSeek(file, info->nportals * sizeof(NUROOM), NUFILE_SEEK_CURRENT);
    for (i = 0; i < info->nportals; i++)
        info->portals[i].points = &info->points[(int)info->portals[i].points];
    for (i = 0; i < info->nrooms; i++) {
        NUROOM *room = &info->rooms[i];
        room->instances = &info->instances[(int)room->instances];
        room->plane_eqns = &info->planes[(int)room->plane_eqns];
        room->portals = &info->portal_index[(int)room->portals];
    }
}

/* Copy the bounds block to the converted scene. */
static void CvtNuIFFBoundsSet(NUFILE file)
{
    int size = NuFileGetBlkSize(file);
    void *data = NuMemAllocFn(size, SCENE_FILE, 3171);

    NuFileRead(file, data, size);
    NuFileBeginBlkWrite(fhout, NU_BOUNDS, 0);
    NuFileWrite(fhout, data, size);
    NuFileEndBlkWrite(fhout);
    NuMemFreeFn(data, SCENE_FILE, 3186);
}

/* Locate the sphere and box arrays in a memory-backed bounds block. */
static void ReadBoundsSet(NUFILE file)
{
    NUBOUNDS *bounds = &gscene->bounds;

    NuDebugMsgProlog(SCENE_FILE, 3197)("Reading Bounds set...");
    NuFileReadInt(file);
    /* Both counts come from the second word. */
    bounds->nbounds = bounds->nspheres = NuFileReadInt(file);
    NuFileReadInt(file);
    NuFileReadInt(file);
    bounds->spheres = NuMemFileAddr(file);
    NuMemFileSeek(file, bounds->nspheres * sizeof(NUVEC4), NUFILE_SEEK_CURRENT);
    bounds->boxes = NuMemFileAddr(file);
    NuMemFileSeek(file, bounds->nbounds * 2 * sizeof(NUVEC4), NUFILE_SEEK_CURRENT);
}

/* Map vertex and billboard prelighting arrays without copying them. */
static void ReadPrelightSet(NUFILE file)
{
    NUPRELIGHTINFO *info = &gscene->prelight_info;

    NuDebugMsgProlog(SCENE_FILE, 3222)("Reading Prelighting set...");
    info->ngobjs = NuFileReadInt(file);
    info->nvtx = NuFileReadInt(file);
    info->nface = NuFileReadInt(file);
    info->ngeoms = NuFileReadInt(file);
    info->nfgeoms = NuFileReadInt(file);
    if (info->nvtx) {
        info->vtx = NuMemFileAddr(file);
        NuMemFileSeek(file, info->nvtx * sizeof(NUVTX_TC1), NUFILE_SEEK_CURRENT);
        info->vindex = NuMemFileAddr(file);
        NuMemFileSeek(file, (info->ngobjs + 1) * sizeof(short), NUFILE_SEEK_CURRENT);
        info->geommtl = NuMemFileAddr(file);
        NuMemFileSeek(file, info->ngeoms * 2 * sizeof(short), NUFILE_SEEK_CURRENT);
        info->gobjgeom = NuMemFileAddr(file);
        NuMemFileSeek(file, info->ngobjs * sizeof(short), NUFILE_SEEK_CURRENT);
    }
    if (info->nface) {
        info->face = NuMemFileAddr(file);
        NuMemFileSeek(file, info->nface * sizeof(NUFACEON), NUFILE_SEEK_CURRENT);
        info->findex = NuMemFileAddr(file);
        NuMemFileSeek(file, (info->ngobjs + 1) * sizeof(short), NUFILE_SEEK_CURRENT);
        info->fgeommtl = NuMemFileAddr(file);
        NuMemFileSeek(file, info->nfgeoms * 2 * sizeof(short), NUFILE_SEEK_CURRENT);
        info->fgobjgeom = NuMemFileAddr(file);
        NuMemFileSeek(file, info->ngobjs * sizeof(short), NUFILE_SEEK_CURRENT);
    }
}

/* Turn packed special records into handles on the corresponding instances. */
static void ReadSpecialSet(NUFILE file)
{
    NUFSPECIAL *stored;
    NUSPECIAL *special;
    int i;

    gscene->numspecial = NuFileReadInt(file);
    NuFileReadInt(file);
    gscene->specials = NuMemFileAddr(file);
    stored = NuMemFileAddr(file);
    NuMemFileSeek(file, gscene->numspecial * sizeof(*stored), NUFILE_SEEK_CURRENT);
    special = gscene->specials;
    for (i = 0; i < gscene->numspecial; i++, special++, stored++) {
        special->mtx = gscene->instances[stored->instanceix].mtx;
        special->instance = &gscene->instances[stored->instanceix];
        special->name = &gscene->nametable[stored->nameix];
        special->flags.ext = 0;
    }
}

/* Expand packed points into the configured stride for each named spline. */
static void ReadSplineSet(NUFILE file)
{
    int size, i, j;
    VARIPTR src, dst;

    gscene->numsplines = NuFileReadInt(file);
    size = NuFileReadInt(file);
    gscene->splines = sceneAlloc(gscene->numsplines * sizeof(NUGSPLINE), 4);
    src.voidptr = NuGScnBufferTmpAllocAligned(size, 4);
    NuFileRead(file, src.voidptr, size);
    for (i = 0; i < gscene->numsplines; i++) {
        gscene->splines[i].len = *src.u32++;
        gscene->splines[i].name = (char *)(*src.u32++ + (unsigned int)gscene->nametable);
        gscene->splines[i].ptsize = splinePointSize(gscene->splines[i].name);
        gscene->splines[i].pts = sceneAlloc(gscene->splines[i].ptsize * gscene->splines[i].len, 4);
        dst.voidptr = gscene->splines[i].pts;
        for (j = 0; j < gscene->splines[i].len; j++) {
            *dst.vec3 = *src.vec3++;
            dst.u8 += gscene->splines[i].ptsize;
        }
    }
    if (buffer_tmpstart.voidptr)
        buffer_tmpptr = buffer_tmpend;
    else
        buffer_tmpptr = buffer_endptr;
}

/* Load a scene file and retain the buffer limits for the fixup pass. */
int NuGScnLoad(VARIPTR *buffer, VARIPTR end, char *name)
{
    void *base;
    int size;

    ALIGN_BUFFER(buffer);
    buffer_start = *buffer;
    buffer_freeptr = buffer;
    buffer_endptr = end;
    if (buffer_tmpstart.voidptr)
        buffer_tmpptr = buffer_tmpend;
    else
        buffer_tmpptr = end;
    base = sceneAlloc(0, GSC_FILE_ALIGN);
    readfile_base.voidptr = base;
    size = NuFileLoadBuffer(name, readfile_base.voidptr, end.intaddr - buffer->intaddr);
    gsc_load_context.size = size;
    gsc_load_context.base = base;
    gsc_load_context.buffer = buffer;
    gsc_load_context.end = end;
    gsc_load_context.name = name;
    return size;
}

/* Log the current timer and a readable block name. */
void DbgBlkType(int tag)
{
    char *name;
    int time;

    switch (tag) {
    case NU_TEXTURES2: name = "TEXSET2"; break;
    case NU_TEXTURES: name = "TEXSET"; break;
    case NU_MATERIALS2: name = "MTLSET2"; break;
    case NU_MATERIALS: name = "MTLSET"; break;
    case NU_OBJECTS: name = "OBJSET"; break;
    case NU_INSTANCES: name = "INSTSET"; break;
    case NU_NAMES: name = "NAMETABLE"; break;
    case NU_SPECIALS: name = "SPECIALSET"; break;
    case NU_SPLINES: name = "SPLINESET"; break;
    case NU_INST_ANIMS: name = "INSTANIMBLOCK"; break;
    case NU_ANIMLIB: name = "ANIMLIB"; break;
    case NU_INST_IDS: name = "INSTIDS"; break;
    case NU_TEXANIMS: name = "TEXANIMSET"; break;
    default: name = "unknown"; break;
    }
    time = timeUserRead();
    NuDebugMsgProlog(SCENE_FILE, 3756)("Tod %d Block Type = %s", time, name);
}

/* Construct the scene and bind its arrays directly to the loaded native blocks. */
NUGSCENE *NuGScnLoadFix(void)
{
    int size, version, tag, i, j, length;
    void *data;
    char *name;
    VARIPTR *buffer;
    NUFILE file;
    NUINSTANIM *anim;

    gscene = NULL;
    timeUserReset();
    size = gsc_load_context.size;
    buffer = gsc_load_context.buffer;
    name = gsc_load_context.name;
    if (size <= 0)
        return gscene;
    data = sceneAlloc(size, 16);
    if (!data)
        NuErrorProlog(SCENE_FILE, 3788)("GSC File too large, \"%s\" ", name);
    gscene = sceneAlloc(sizeof(*gscene), 4);
    if (gscene) {
        memset(gscene, 0, sizeof(*gscene));
        file = NuMemFileOpen(data, size, NUFILE_READ);
        if (file) {
            NuFileBeginBlkRead(file, NU_SCENE);
            version = NuFileReadInt(file);
            NuFileReadInt(file);
            if (version < scene_version)
                NuErrorProlog(SCENE_FILE, 3800)("GSC File out of date - need newer \"%s\" file", name);
            if (version > scene_version)
                NuErrorProlog(SCENE_FILE, 3803)("Loader out of date - need newer 3D");
            while ((tag = NuFileBeginBlkRead(file, 0)) != 0) {
                DbgBlkType(tag);
                switch (tag) {
                case NU_TEXTURES2:
                case NU_TEXTURES:
                    ReadTextureSet(file);
                    break;
                case NU_MATERIALS2:
                case NU_MATERIALS:
                    ReadMaterialSet(file);
                    break;
                case NU_OBJECTS:
                    ReadObjSet(file);
                    break;
                case NU_INSTANCES:
                    gscene->numinstance = NuFileReadInt(file);
                    NuFileReadInt(file);
                    gscene->instances = NuMemFileAddr(file);
                    NuMemFileSeek(file, gscene->numinstance * sizeof(NUINSTANCE), NUFILE_SEEK_CURRENT);
                    for (i = 0; i < gscene->numinstance; i++)
                        gscene->instances[i].flags.visitest = 1;
                    break;
                case NU_NAMES:
                    length = NuFileReadInt(file);
                    gscene->nametable = NuMemFileAddr(file);
                    NuMemFileSeek(file, length, NUFILE_SEEK_CURRENT);
                    for (j = 0; j < length; j++) {
                        gscene->nametable[j] = ASCII_LOWER(gscene->nametable[j]);
                    }
                    break;
                case NU_SPECIALS:
                    ReadSpecialSet(file);
                    break;
                case NU_SPLINES:
                    ReadSplineSet(file);
                    break;
                case NU_INST_ANIMS:
                    NuFileReadInt(file);
                    NuFileReadInt(file);
                    gscene->instanimblock = anim = NuMemFileAddr(file);
                    if (anim) {
                        for (i = 0; i < gscene->numinstance; i++) {
                            if (gscene->instances[i].anim) {
                                gscene->instances[i].anim = anim++;
                                gscene->instances[i].anim->mtx = gscene->instances[i].mtx;
                            }
                        }
                    }
                    break;
                case NU_ANIMLIB:
                    ReadAnimationLibrary(file);
                    break;
                case NU_INST_IDS:
                    gscene->numinstanceixs = NuFileReadInt(file);
                    NuFileReadInt(file);
                    gscene->instanceixs = NuMemFileAddr(file);
                    break;
                case NU_TEXANIMS:
                    ReadTexAnimSet(file);
                    break;
                case NU_PORTALS:
                    ReadPortalSet(file);
                    break;
                case NU_BOUNDS:
                    ReadBoundsSet(file);
                    break;
                case NU_PRELIGHT:
                    ReadPrelightSet(file);
                    break;
                }
                NuFileEndBlkRead(file);
            }
            NuFileEndBlkRead(file);
            NuMemFileClose(file);
        }
        ALIGN_BUFFER(buffer);
        NuRndrSplineSearch(gscene);
    }
    return gscene;
}

/* Advance visible instance animations, then process the current crossfade. */
void NuGScnUpdate(NUGSCENE *scene, float time)
{
    int count = scene->numinstance;
    NUINSTANCE *instance = scene->instances + count;
    NUINSTANIM *anim;
    NUANIMDATA *data;
    NUANIMTIME sample;
    NUMTX pose;
    float frame = 0.0f;

    while (count) {
        --instance;
        --count;
        if (gscn_dbg && gscn_dbg != count)
            continue;
        if (!(instance->flags.visitest || instance->flags.novisitest) || !instance->flags.visible)
            continue;
        anim = instance->anim;
        if (anim && scene->instanimdata && (data = scene->instanimdata[anim->anim_ix])) {
            if (anim->playing) {
                anim->ltime += time * anim->tfactor;
                if (anim->waiting && anim->ltime >= anim->tfirst) {
                    anim->waiting = 0;
                    anim->ltime -= anim->tfirst - 1.0f;
                }
                if (!anim->waiting) {
                    if (anim->ltime >= data->time + anim->tinterval) {
                        if (anim->repeating) {
                            anim->ltime -= NuFloor((anim->ltime - 1.0f) / (data->time + anim->tinterval - 1.0f))
                                         * (data->time + anim->tinterval - 1.0f);
                            frame = anim->ltime;
                        } else {
                            anim->playing = 0;
                            frame = anim->ltime = data->time;
                        }
                    } else {
                        frame = anim->ltime > data->time ? data->time : anim->ltime;
                    }
                    if (anim->backwards)
                        frame = data->time + 1.0f - frame;
                }
            } else {
                frame = anim->ltime;
            }
            NuAnimDataCalcTime(data, frame, &sample);
            NuAnimCurveSetApplyToMatrix(data->chunks[sample.chunk]->animcurvesets[0], &sample, &pose);
            anim->mtx = pose;
            NuMtxTranslate(&anim->mtx, (NUVEC *)&instance->mtx._30);
        }
    }
    NuGSceneProcessCrossFade(scene);
}

/* Combine three harmonics per axis with a repeatable phase for this wind speed. */
static void WindDirection(float *x, float *z, NUINSTANCE *instance)
{
    float scale = instance->windscale / WIND_RANGE * global_windscale;
    float speed = instance->windspeed / WIND_RANGE * global_windspeed;
    float phase, time;

    NuRandSeed((unsigned int)instance->windspeed);
    phase = NuRandFloat() * WIND_PI * 2.0f;
    time = NuRndrGlobalFrameCount() * speed + phase;
    *x = (SIN16(time * NU_ANGLES_PER_RAD) +
          SIN16(time * 2.1f * NU_ANGLES_PER_RAD) * 0.5f +
          SIN16(time * 4.2f * NU_ANGLES_PER_RAD) * 0.25f) * scale;
    *z = (COS16((int)(time * 1.1f * NU_ANGLES_PER_RAD)) +
          COS16((int)(time * 2.3f * NU_ANGLES_PER_RAD)) * 0.5f +
          COS16((int)(time * 4.4f * NU_ANGLES_PER_RAD)) * 0.25f) * scale;
}

#define SPLINE_START_COLOUR COLOUR32(0, 0, 255, 255U)
#define SPLINE_LIT COLOUR32(255, 255, 255, 255U)
#define SPLINE_DARK COLOUR32(0, 0, 0, 0)
#define SPLINE_PATTERN_SIZE 8

/* Draw debug splines with an optional moving pattern of lit segments. */
static void NuGScnRenderSplines(NUGSCENE *scene)
{
    static int cchase = 0;
    NUVTX_TC1 line[2];
    int chase = gscn_showsplines > 1;
    int count = scene->numsplines;
    NUCOLOUR32 colours[SPLINE_PATTERN_SIZE] = {
        SPLINE_LIT, SPLINE_LIT, SPLINE_LIT, SPLINE_LIT,
        SPLINE_DARK, SPLINE_DARK, SPLINE_DARK, SPLINE_DARK
    };
    int i, phase;
    NUGSPLINE *spline;
    char *point;

    cchase--;
    while (count) {
        spline = &scene->splines[--count];
        phase = chase * cchase;
        point = spline->pts;
        line[0].pnt = *(NUVEC *)point;
        line[0].diffuse = SPLINE_START_COLOUR;
        for (i = 1; i < spline->len; i++) {
            point += spline->ptsize;
            line[1].pnt = *(NUVEC *)point;
            phase += chase;
            line[1].diffuse = colours[phase & (SPLINE_PATTERN_SIZE - 1)];
            NuRndrLine3d(line, NULL, NULL);
            line[0] = line[1];
        }
    }
}

static int disable_crossfade = 0;
NUVEC nugscn_gobj_min = { 0.0f, 0.0f, 0.0f };
NUVEC nugscn_gobj_max = { 0.0f, 0.0f, 0.0f };
int info_texturecount = 0;
int info_texturesize = 0;
int info_colourrefsize = 0;
int cvtvtx_prelight_nsets = 0;
char *nametable_base = NULL;
char *nametable_free = NULL;
int splcnt = 0;

/* Render visible instances with their current animation or wind transform and draw external specials. */
void NuGScnRndr3(NUGSCENE *scene)
{
    int count = scene->numinstance;
    NUINSTANCE *instance = scene->instances + count;
    NUSPECIAL *special;
    NUMTX m;
    float x, z;

    while (count) {
        --instance;
        --count;
        if (gscn_dbg && gscn_dbg != count)
            continue;
        if (!(instance->flags.visitest || instance->flags.novisitest) || !instance->flags.visible)
            continue;
        if (instance->anim) {
            instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &instance->anim->mtx);
        } else if (instance->windscale == 0.0f) {
            instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &instance->mtx);
        } else {
            WindDirection(&x, &z, instance);
            m = instance->mtx;
            m._10 = instance->mtx._10 + instance->mtx._00 * x + instance->mtx._20 * z;
            m._11 = instance->mtx._11 + instance->mtx._01 * x + instance->mtx._21 * z;
            m._12 = instance->mtx._12 + instance->mtx._02 * x + instance->mtx._22 * z;
            m._13 = instance->mtx._13 + instance->mtx._03 * x + instance->mtx._23 * z;
            instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &m);
        }
    }
    count = scene->numexspecials;
    while (count) {
        special = &scene->exspecials[--count];
        if (!special->flags.ext)
            continue;
        if (special->flags.ext_vis)
            special->flags.ext_onscreen = NuRndrGScnObj(scene->gobjs[special->instance->objid], &special->mtx);
    }
    if (gscn_showsplines)
        NuGScnRenderSplines(scene);
}

/* Advance animations, apply wind and render instances and external specials. */
void NuGScnRndr2(NUGSCENE *scene, float time)
{
    int count = scene->numinstance;
    NUINSTANCE *instance = scene->instances + count;
    NUSPECIAL *special;
    NUMTX m;
    NUINSTANIM *anim;
    NUANIMDATA *data;
    NUANIMTIME sample;
    NUMTX pose;
    float frame = 0.0f;
    float x, z;

    while (count) {
        --instance;
        --count;
        if (gscn_dbg && gscn_dbg != count)
            continue;
        if (!(instance->flags.visitest || instance->flags.novisitest) || !instance->flags.visible)
            continue;
        anim = instance->anim;
        if (anim) {
            if (scene->instanimdata && (data = scene->instanimdata[anim->anim_ix])) {
                if (anim->playing) {
                    anim->ltime += time * anim->tfactor;
                    if (anim->waiting && anim->ltime >= anim->tfirst) {
                        anim->waiting = 0;
                        anim->ltime -= anim->tfirst - 1.0f;
                    }
                    if (!anim->waiting) {
                        if (anim->ltime >= data->time + anim->tinterval) {
                            if (anim->repeating) {
                                anim->ltime -= NuFloor((anim->ltime - 1.0f) / (data->time + anim->tinterval - 1.0f))
                                             * (data->time + anim->tinterval - 1.0f);
                                frame = anim->ltime;
                            } else {
                                anim->playing = 0;
                                frame = anim->ltime = data->time;
                            }
                        } else {
                            frame = anim->ltime > data->time ? data->time : anim->ltime;
                        }
                        if (anim->backwards)
                            frame = data->time + 1.0f - frame;
                    }
                } else {
                    frame = anim->ltime;
                }
                NuAnimDataCalcTime(data, frame, &sample);
                NuAnimCurveSetApplyToMatrix(data->chunks[sample.chunk]->animcurvesets[0], &sample, &pose);
                anim->mtx = pose;
                NuMtxTranslate(&anim->mtx, (NUVEC *)&instance->mtx._30);
            }
            NuRndrGScnObj(scene->gobjs[instance->objid], &anim->mtx);
        } else if (instance->windscale == 0.0f) {
            instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &instance->mtx);
        } else {
            WindDirection(&x, &z, instance);
            m = instance->mtx;
            m._10 = instance->mtx._10 + instance->mtx._00 * x + instance->mtx._20 * z;
            m._11 = instance->mtx._11 + instance->mtx._01 * x + instance->mtx._21 * z;
            m._12 = instance->mtx._12 + instance->mtx._02 * x + instance->mtx._22 * z;
            m._13 = instance->mtx._13 + instance->mtx._03 * x + instance->mtx._23 * z;
            instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &m);
        }
    }
    count = scene->numexspecials;
    while (count) {
        special = &scene->exspecials[--count];
        if (!special->flags.ext)
            continue;
        if (special->flags.ext_vis)
            special->flags.ext_onscreen = NuRndrGScnObj(scene->gobjs[special->instance->objid], &special->mtx);
    }
    if (gscn_showsplines)
        NuGScnRenderSplines(scene);
}

/* Render visible instances at their base transforms and draw external specials. */
void NuGScnRndr(NUGSCENE *scene)
{
    int count = scene->numinstance;
    NUINSTANCE *instance = scene->instances + count;
    NUSPECIAL *special;

    while (count) {
        --instance;
        --count;
        if (gscn_dbg && gscn_dbg != count)
            continue;
        if (!(instance->flags.visitest || instance->flags.novisitest) || !instance->flags.visible)
            continue;
        instance->flags.onscreen = NuRndrGScnObj(scene->gobjs[instance->objid], &instance->mtx);
    }
    count = scene->numexspecials;
    while (count) {
        special = &scene->exspecials[--count];
        if (!special->flags.ext)
            continue;
        if (special->flags.ext_vis)
            special->flags.ext_onscreen = NuRndrGScnObj(scene->gobjs[special->instance->objid], &special->mtx);
    }
    if (gscn_showsplines)
        NuGScnRenderSplines(scene);
}

/* Attach and initialise storage for external specials. */
void NuGScnAddExt(NUGSCENE *scene, int count, NUSPECIAL *specials)
{
    scene->numexspecials = count;
    scene->exspecials = specials;
    scene->exallocix = 0;
    memset(specials, 0, count * sizeof(*specials));
}

/* Interpolate at a random fraction of a randomly chosen spline segment. */
void NuSplineGetRandomPoint(NUGSPLINE *spline, NUVEC *point)
{
    int index = rand() % spline->len;
    int next = (index + 1) % spline->len;
    NUVEC *points = (NUVEC *)spline->pts;

    NuVecLerp(point, &points[spline->ptsize * index], &points[spline->ptsize * next],
              (rand() & NU_RAND_MASK) * (1.0f / (NU_RAND_MASK + 1)));
}

/* Apply a sequence of visibility and transform attributes to a special. */
void NuSpecialSetAttr(NUHSPECIAL *handle, NUSPECIALATTR attr, ...)
{
    NUSPECIAL *special;
    NUMTX *m;
    NUVEC *pos;
    NUVEC saved;
    va_list args;
    int done = 0;

    va_start(args, attr);
    special = handle->special;
    m = special->flags.ext ? &special->mtx : &special->instance->mtx;
    do {
        switch (attr) {
        case NUSP_VISIBLE:
            if (special->flags.ext)
                special->flags.ext_vis = NEXT_ARG(args, int);
            else
                special->instance->flags.visible = NEXT_ARG(args, int);
            break;
        case NUSP_RESETMTX:
            *m = special->mtx;
            break;
        case NUSP_MTX:
            *m = *NEXT_ARG(args, NUMTX *);
            break;
        case NUSP_PREMTX:
            NuMtxMul(m, NEXT_ARG(args, NUMTX *), &special->instance->mtx);
            break;
        case NUSP_POSTMTX:
            NuMtxMul(m, &special->instance->mtx, NEXT_ARG(args, NUMTX *));
            break;
        case NUSP_RESETPOS:
            m->_30 = special->mtx._30;
            m->_31 = special->mtx._31;
            m->_32 = special->mtx._32;
            break;
        case NUSP_WPOS:
            pos = NEXT_ARG(args, NUVEC *);
            m->_30 = pos->x;
            m->_31 = pos->y;
            m->_32 = pos->z;
            break;
        case NUSP_WPOSR:
            NuMtxTranslate(m, NEXT_ARG(args, NUVEC *));
            break;
        case NUSP_LPOS:
            m->_30 = 0.0f;
            m->_31 = 0.0f;
            m->_32 = 0.0f;
            NuMtxPreTranslate(m, NEXT_ARG(args, NUVEC *));
            break;
        case NUSP_LPOSR:
            NuMtxPreTranslate(m, NEXT_ARG(args, NUVEC *));
            break;
        case NUSP_RESETROT:
            m->_00 = special->mtx._00;
            m->_01 = special->mtx._01;
            m->_02 = special->mtx._02;
            m->_10 = special->mtx._10;
            m->_11 = special->mtx._11;
            m->_12 = special->mtx._12;
            m->_20 = special->mtx._20;
            m->_21 = special->mtx._21;
            m->_22 = special->mtx._22;
            break;
        /* The original stores the translation into saved again instead of restoring m. */
        case NUSP_ROTX:
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            NuMtxSetRotationX(m, NEXT_ARG(args, int));
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            break;
        case NUSP_ROTY:
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            NuMtxSetRotationY(m, NEXT_ARG(args, int));
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            break;
        case NUSP_ROTZ:
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            NuMtxSetRotationZ(m, NEXT_ARG(args, int));
            saved.x = m->_30;
            saved.y = m->_31;
            saved.z = m->_32;
            break;
        case NUSP_ROTXR:
            NuMtxRotateX(m, NEXT_ARG(args, int));
            break;
        case NUSP_ROTYR:
            NuMtxRotateY(m, NEXT_ARG(args, int));
            break;
        case NUSP_ROTZR:
            NuMtxRotateZ(m, NEXT_ARG(args, int));
            break;
        case NUSP_PROTXR:
            NuMtxPreRotateX(m, NEXT_ARG(args, int));
            break;
        case NUSP_PROTYR:
            NuMtxPreRotateY(m, NEXT_ARG(args, int));
            break;
        case NUSP_PROTZR:
            NuMtxPreRotateZ(m, NEXT_ARG(args, int));
            break;
        case NUSP_SCALE:
            NuMtxSetScale(m, NEXT_ARG(args, NUVEC *));
            break;
        case NUSP_SCALER:
            NuMtxScale(m, NEXT_ARG(args, NUVEC *));
            break;
        case NUSP_END:
        default:
            done = 1;
            break;
        }
        attr = NEXT_ARG(args, NUSPECIALATTR);
    } while (!done);
    va_end(args);
}

/* Specify a separate temporary scene buffer. */
void NuGScnSetTmpWkspc(VARIPTR start, VARIPTR end)
{
    buffer_tmpstart = start;
    buffer_tmpend = end;
}

/* Install the table of spline point formats. */
void NuGScnSetCfg(NUGSCFG *cfg)
{
    nugscn_cfg = cfg;
}

/* Unlink texture animations and destroy the scene's material and texture handles. */
void NuGScnRemove(NUGSCENE *scene)
{
    int i;

    if (scene->texanims)
        NuTexAnimRemoveList(scene->texanims);
    for (i = 0; i < scene->nummtl; i++) {
        while (scene->mtls[i]->next)
            NuMtlDetachMtl(scene->mtls[i]);
        NuMtlDestroy(scene->mtls[i]);
    }
    NuDebugMsgProlog(SCENE_FILE, 3586)("Removed %d scene materials", scene->nummtl);
    for (i = 0; i < scene->numtid; i++)
        NuTexDestroy(scene->tids[i]);
}

/* Read and fix a scene in the supplied buffer. */
NUGSCENE *NuGScnRead(VARIPTR *buffer, VARIPTR end, char *name)
{
    if (NuGScnLoad(buffer, end, name))
        return NuGScnLoadFix();
    return NULL;
}

/* Translate the scene instances in reverse order. */
void NuGScnTranslate(NUGSCENE *scene, NUVEC *offset)
{
    int count = scene->numinstance;
    NUINSTANCE *instance = scene->instances + count;

    while (count) {
        count--;
        instance--;
        NuMtxTranslate(&instance->mtx, offset);
    }
}

/* Copy a special into the next available external slot. */
int NuExtSpecialDuplicate(NUHSPECIAL *dst, NUHSPECIAL *src)
{
    NUGSCENE *scene = src->scene;
    int first = scene->exallocix;
    NUSPECIAL *slot;

    do {
        if (++scene->exallocix == scene->numexspecials)
            scene->exallocix = 0;
        slot = &scene->exspecials[scene->exallocix];
        if (!slot->flags.ext) {
            dst->special = slot;
            dst->scene = scene;
            *slot = *src->special;
            slot->flags.ext = 1;
            slot->flags.ext_vis = 1;
            return 1;
        }
    } while (scene->exallocix != first);
    return 0;
}

/* Mark an external special's slot as available. */
void NuExtSpecialDelete(NUHSPECIAL *handle)
{
    handle->special->flags.ext = 0;
}

/* Start a pass through the colour references when the fade value changes. */
void NuGSceneSetCrossFade(NUGSCENE *scene, short fade, short rate)
{
    if (fade != scene->crossfade) {
        scene->crossfade = fade;
        scene->crossfaderate = rate;
        scene->crossfadefirst = scene->crossfadegobj;
        scene->do_crossfade = 1;
    }
}

/* Apply a budgeted pass over the objects, resuming at the saved reference. */
void NuGSceneProcessCrossFade(NUGSCENE *scene)
{
    int remaining;

    if (disable_crossfade)
        return;
    if (!scene->gobjs[0]->colourref && !scene->gobjs[0]->focolourref)
        return;
    if (scene->do_crossfade) {
        remaining = scene->crossfaderate;
        do {
            remaining = NuGobjApplyCrossFade(scene->gobjs[scene->crossfadegobj], scene->crossfade,
                                             remaining, &scene->crossfadecref);
            if (remaining <= 0) {
                if (!scene->crossfadecref->count)
                    scene->crossfadegobj++;
                if (scene->crossfadegobj >= scene->numgobj)
                    scene->crossfadegobj = 0;
                break;
            }
            if (++scene->crossfadegobj >= scene->numgobj)
                scene->crossfadegobj = 0;
        } while (scene->crossfadegobj != scene->crossfadefirst);
        if (scene->crossfadegobj == scene->crossfadefirst)
            scene->do_crossfade = 0;
    }
}

/* The material update hook is empty in this build. */
void NuGScnMtlUpdate(NUGSCENE *scene)
{
}

/* Look up a special by name, ignoring case. */
int NuSpecialFind(NUGSCENE *scene, NUHSPECIAL *handle, char *name)
{
    NUSPECIAL *special = scene->specials;
    int i;

    for (i = 0; i < scene->numspecial; i++, special++) {
        if (!strcasecmp(name, special->name)) {
            handle->scene = scene;
            handle->special = special;
            return 1;
        }
    }
    NuDebugMsgProlog(SCENE_FILE, 4533)("NuSpecialFind: Unable to find special object <%s>", name);
    return 0;
}

/* Collect handles for specials whose names contain a substring. */
int NuSpecialFindMulti(NUGSCENE *scene, NUHSPECIAL *handles, char *name)
{
    NUSPECIAL *special = scene->specials;
    int i, count = 0;

    for (i = 0; i < scene->numspecial; i++, special++) {
        if (NuStrIStr(special->name, name)) {
            handles->scene = scene;
            handles->special = special;
            handles++;
            count++;
        }
    }
    return count;
}

/* Get the position of an external special or its scene instance. */
void NuSpecialGetPos(NUHSPECIAL *handle, NUVEC *pos)
{
    NUSPECIAL *special = handle->special;
    NUMTX *m = special->flags.ext ? &special->mtx : &special->instance->mtx;

    pos->x = m->_30;
    pos->y = m->_31;
    pos->z = m->_32;
}

/* Get the transform of an external special or its scene instance. */
void NuSpecialGetMtx(NUHSPECIAL *handle, NUMTX *out)
{
    NUSPECIAL *special = handle->special;
    NUMTX *m = special->flags.ext ? &special->mtx : &special->instance->mtx;

    *out = *m;
}

/* Render a special's geometry with a supplied transform. */
int NuSpecialDrawAt(NUHSPECIAL *handle, NUMTX *m)
{
    return NuRndrGScnObj(handle->scene->gobjs[handle->special->instance->objid], m);
}

/* Find a named spline, ignoring case. */
NUGSPLINE *NuSplineFind(NUGSCENE *scene, char *name)
{
    NUGSPLINE *spline;
    int i;

    if (scene) {
        spline = scene->splines;
        for (i = 0; i < scene->numsplines; i++, spline++)
            if (!strcasecmp(name, spline->name))
                return spline;
    }
    return NULL;
}

/* Collect at most limit splines whose names contain the substring. */
int NuSplineFindAllSub(NUGSCENE *scene, char *name, NUGSPLINE **out, int limit)
{
    NUGSPLINE *spline;
    int i, count;

    if (limit <= 0)
        return 0;
    count = 0;
    spline = scene->splines;
    for (i = 0; i < scene->numsplines; i++, spline++) {
        if (NuStrIStr(spline->name, name)) {
            out[count++] = spline;
            if (count >= limit)
                return count;
        }
    }
    return count;
}

/* Resolve texture animation scripts again and restart their environments. */
void NuSceneReAssignTexAnims(NUTEXANIM *anim, int count)
{
    int i;
    if (anim) {
        for (i = 0; i < count; i++) {
            anim->env->prog = NuTexAnimProgFind(anim->scriptname);
            NuTexAnimEnvReset(anim->env);
            anim++;
        }
    }
}

/* Look up the spline point size, defaulting to a single vector. */
int FindSplinePtSize(char *name)
{
    return splinePointSize(name);
}
