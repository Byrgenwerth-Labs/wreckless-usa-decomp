#include "nu3d.h"
#define SOURCE NU_FILE3D("nucvtgeo")
#define GEOM_BATCH 6000
#define GIF_TRIANGLE 0x3002400000008000UL
#define GIF_STRIP 0x3002c00000008000UL
#define GIF_BEZIER 0x3001c00000008000UL
#define GIF_REGS 0x512
#define GIF_FACE_ON 0x5003400000008000UL
#define GIF_FACE_ON_REGS 0x52521
#define GIF_FACE_Y 0xc002400000008000UL
#define GIF_FACE_Y_REGS 0x12512512
#define GIF_FACE_Y_REGS_HI 0x5125
#define FACE_ON_COUNT 20
#define FACE_Y_COUNT 10
#define FACE_ON_DRAW 0x304
#define FACE_Y_DRAW 0x306
#define STRIP_TAG_BASE 0x56
#define FACE_SCALE_X 1960.0f
#define FACE_SCALE_Y 2300.0f
#define FACE_VIEW_WIDTH 640.0f
#define CVT_MARK 5
#define BEZ_COUNT 9
#define GAMMA_MAX 255
#define REF_HEADER (sizeof(NUCOLOURREF) - sizeof(refhdr->cols[0]))
#define NEXT_REF(ref) ((NUCOLOURREF *)&(ref)->cols[(ref)->count])
#define FAST_LIGHTING 2
#define SPAN_EXP 0x7f800000
#define SPAN_BIAS 0x05008000

static int colourref_enabled = 0, colourref_offset = 0;
static NUCOLOURREF *colourref_start, *refhdr;
static unsigned char gamma_table[GAMMA_MAX + 1];
int nugscn_generate_colourindex = 0;
int nugscn_generate_packetinfo = 0;
int *info_pktdata = NULL;
int NuCvtPntEna = 1;
float NuCvtMaxSpan = 32.0f;
sceDmaTag *nucvtgeo_lasttag = NULL;
int info_tristripcount = 0, info_tricount = 0, info_stripcount = 0;
int info_pktcnt = 0, info_pktsizecnt = 0;
VARIPTR info_pktbuff = {0};
int NuCvtPntOn = 0, NuCvtUvOn = 0;
NUVEC NuCvtPntSpan = {0}, NuCvtPntMid = {0};

/* Apply the gamma lookup to the three colour bytes. */
static inline void correctRGB(unsigned char *rgb)
{
    rgb[0] = gamma_table[rgb[0]];
    rgb[1] = gamma_table[rgb[1]];
    rgb[2] = gamma_table[rgb[2]];
}

/* Shift RGB and halve alpha for the PS2 colour range. */
static inline unsigned int scaleColour(unsigned int colour, int shift)
{
    unsigned int red = (colour & 255) >> shift;
    unsigned int green = ((colour >> 8) & 255) >> shift;
    unsigned int blue = ((colour >> 16) & 255) >> shift;
    return COLOUR32(red, green, blue, colour >> 25);
}

/* Append two converted colours or a colour and its source index. */
static void NuCvtGeoAddVtxToColourRef(unsigned int first, unsigned int second, int shift, int index)
{
    if (colourref_enabled) {
        first = scaleColour(first, shift);
        second = scaleColour(second, shift);
        correctRGB((unsigned char *)&first);
        correctRGB((unsigned char *)&second);
        refhdr->cols[refhdr->count][0] = first;
        if (nugscn_generate_colourindex)
            refhdr->cols[refhdr->count][1] = index;
        else
            refhdr->cols[refhdr->count][1] = second;
        refhdr->count++;
    }
}

static void NuCvtGeoAddColourRef(unsigned int *address);

/* Open a colour run for the next consecutive group of vertices. */
static inline void beginRun(unsigned int *address)
{
    if (colourref_enabled) {
        if (!refhdr)
            refhdr = colourref_start;
        else
            refhdr = NEXT_REF(refhdr);
        refhdr->addr = (unsigned int *)((unsigned char *)address + colourref_offset);
        refhdr->count = 0;
    }
}

/* Write a DMA packet for screen aligned faces. */
sceDmaTag *NuCvtDmaFaceOn(VARIPTR *dst, NUFACEON *faces, int count,
                          int flags, unsigned int *colours, NUMTL *mtl)
{
    NuGif tag;
    NuGif triangle;
    VARIPTR p;
    sceDmaTag *start;
    int n, i, shift = mtl->tid != 0;

    tag.halves[0] = GIF_FACE_ON;
    tag.halves[1] = GIF_FACE_ON_REGS;
    /* The original also initializes this triangle tag at sp + 0x10. */
    triangle.halves[0] = GIF_BEZIER | 3;
    triangle.halves[1] = GIF_REGS;
    p = *dst;
    if (!p.voidptr)
        return NULL;
    start = p.dmatag;
    p.voidptr = vpDmaTag_CntEx(p.voidptr, 0, 0);
    while (count) {
        n = MIN(count, FACE_ON_COUNT);
        tag.tag.NLOOP = n;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP);
        NU_WRITE_TAG(p, tag);
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 1);
        *p.u16++ = n * 3;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_CYCLE(1, 3);
        *p.u32++ = VIF_UNPACK(VIF_V3_32, n, VIF_TOP + 4);
        for (i = 0; i < n; i++) {
            *p.f32++ = faces[i].point.x;
            *p.f32++ = faces[i].point.y;
            *p.f32++ = faces[i].point.z;
        }
        *p.u32++ = VIF_UNPACK(VIF_V2_32, n, VIF_TOP + 5);
        for (i = 0; i < n; i++) {
            *p.f32++ = -faces[i].width * FACE_SCALE_X * FACE_VIEW_WIDTH / 256.0f;
            *p.f32++ = -faces[i].height * FACE_SCALE_Y;
        }
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VIF_TOP + VIF_UNSIGNED + 6);
        beginRun(p.u32);
        for (i = 0; i < n; i++) {
            *p.u8++ = ((faces[i].colour >> 16) & 0xff) >> shift;
            *p.u8++ = ((faces[i].colour >> 8) & 0xff) >> shift;
            *p.u8++ = (faces[i].colour & 0xff) >> shift;
            *p.u8++ = ((faces[i].colour >> 24) & 0xff) >> 1;
            correctRGB(p.u8 - 4);
            if (colours)
                NuCvtGeoAddVtxToColourRef(faces[i].colour, colours[i], shift, i);
        }
        *p.u32++ = VIF_CYCLE(1, 1);
        *p.u32++ = VIF_MSCAL(FACE_ON_DRAW);
        count -= n;
        faces += n;
    }
    dst->voidptr = vpDmaTag_Close(p.voidptr);
    return start;
}

/* Write a DMA packet for Y-axis aligned faces. */
sceDmaTag *NuCvtDmaFaceY(VARIPTR *dst, NUFACEON *faces, int count,
                          int flags, unsigned int *colours, NUMTL *mtl)
{
    NuGif tag;
    NuGif triangle;
    VARIPTR p;
    sceDmaTag *start;
    int n, i, shift = mtl->tid != 0;

    tag.halves[0] = GIF_FACE_Y;
    tag.words[2] = GIF_FACE_Y_REGS;
    tag.words[3] = GIF_FACE_Y_REGS_HI;
    triangle.halves[0] = GIF_STRIP;
    triangle.halves[1] = GIF_REGS;
    p = *dst;
    if (!p.voidptr)
        return NULL;
    start = p.dmatag;
    nucvtgeo_lasttag = start;
    p.voidptr = vpDmaTag_Cnt(p.voidptr);
    p.dmatag[-1].mark = CVT_MARK;
    *p.u32++ = VIF_UNPACK_V4_32(1, STRIP_TAG_BASE);
    NU_WRITE_TAG(p, triangle);
    while (count) {
        n = MIN(count, FACE_Y_COUNT);
        tag.tag.NLOOP = n;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP);
        NU_WRITE_TAG(p, tag);
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 1);
        *p.u16++ = n * 3;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_CYCLE(1, 3);
        *p.u32++ = VIF_UNPACK(VIF_V3_32, n, VIF_TOP + 4);
        for (i = 0; i < n; i++) {
            *p.f32++ = faces[i].point.x;
            *p.f32++ = faces[i].point.y;
            *p.f32++ = faces[i].point.z;
        }
        *p.u32++ = VIF_UNPACK(VIF_V2_32, n, VIF_TOP + 5);
        for (i = 0; i < n; i++) {
            *p.f32++ = faces[i].width * 0.5f;
            *p.f32++ = faces[i].height * 0.5f;
        }
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VIF_TOP + VIF_UNSIGNED + 6);
        beginRun(p.u32);
        for (i = 0; i < n; i++) {
            *p.u8++ = ((faces[i].colour >> 16) & 0xff) >> shift;
            *p.u8++ = ((faces[i].colour >> 8) & 0xff) >> shift;
            *p.u8++ = (faces[i].colour & 0xff) >> shift;
            *p.u8++ = ((faces[i].colour >> 24) & 0xff) >> 1;
            correctRGB(p.u8 - 4);
            if (colours)
                NuCvtGeoAddVtxToColourRef(faces[i].colour, colours[i], shift, i);
        }
        *p.u32++ = VIF_CYCLE(1, 1);
        *p.u32++ = VIF_MSCAL(FACE_Y_DRAW);
        count -= n;
        faces += n;
    }
    dst->voidptr = vpDmaTag_Close(p.voidptr);
    return start;
}

/* Count DMA bytes for packets of six-index Bezier triangles. */
int NuCvtSizeDmaBezTriCFromIdx(WORD *indices, int count)
{
    VARIPTR p;
    int i;
    p.voidptr = vpDmaTag_Cnt(NULL);
    p.dmatag[-1].mark = CVT_MARK;
    while (count) {
        int batch = MIN(count, BEZ_COUNT);
        p.u32 += 15;
        for (i = 0; i < batch * 2; i += 6)
            p.f32 += 12;
        p.u32++;
        for (i = 0; i < batch * 2; i += 6)
            p.u32 += 6;
        p.u32++;
        for (i = 0; i < batch * 2; i += 6)
            p.u32 += 3;
        p.u32 += 7;
        for (i = 0; i < batch * 2; i += 6)
            p.f32 += 9;
        p.u32++;
        count -= batch;
    }
    return NU_ALIGN16(p.intaddr);
}

#define TRI_BATCH 42
#define TRI_OVERLAP 2
#define TRI_BUFFER_LIMIT 0x100000
#define TRI_GIF_BASE 0xd2
#define TRI_DRAW 0x300
#define BEZ_DRAW 0x308
#define TRI_QWORDS 9
#define FIX_SCALE 4096.0f
#define BEZ_RGB_SCALE 16.0f
#define BEZ_ALPHA_SCALE 128.0f
#define ALPHA_MAX 127.0f
#define ADC_FLAG 0x8001
#define VIF_STROW 0x30000000
#define VIF_STMOD_ADD 0x05000001
#define VIF_STMOD_NORMAL 0x05000000
#define VIF_V2_16 0x65000000
#define DEBUG_TRI_COLOUR 0x80ff0000
#define UV_MIN(a,b) ((a) < (b) ? (a) : (b))
#define UV_MIN3(a,b,c) UV_MIN(a, UV_MIN(b,c))
int show_strip = 0;

/* Write the three corner vertices and three control points of each Bezier patch. */
sceDmaTag *NuCvtDmaBezTriCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices, int count)
{
    NuGif tag, triangle;
    VARIPTR p;
    sceDmaTag *start;
    int i, n, nidx;
    float u, v, r, g, b, a;
    float rgbScale = BEZ_RGB_SCALE;

    tag.halves[0] = GIF_BEZIER;
    tag.halves[1] = GIF_REGS;
    triangle.halves[0] = GIF_BEZIER | 3;
    triangle.halves[1] = GIF_REGS;
    p = *dst;
    nucvtgeo_lasttag = start = p.dmatag;
    p.voidptr = vpDmaTag_Cnt(p.voidptr);
    p.dmatag[-1].mark = CVT_MARK;
    while (count) {
        n = MIN(count, BEZ_COUNT);
        tag.tag.NLOOP = n;
        nidx = n * 2;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + TRI_GIF_BASE);
        NU_WRITE_TAG(p, tag);
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + 1);
        NU_WRITE_TAG(p, triangle);
        *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 2);
        *p.u16++ = n * 3;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u16++ = 0;
        *p.u32++ = VIF_CYCLE(1, 3);
        *p.u32++ = VIF_UNPACK_V4_32(n, VIF_TOP + 3);
        for (i = 0; i < nidx; i += 6) {
            *p.f32++ = vertices[indices[i]].pnt.x;
            *p.f32++ = vertices[indices[i]].pnt.y;
            *p.f32++ = vertices[indices[i]].pnt.z;
            *p.f32++ = vertices[indices[i]].nrm.x;
            *p.f32++ = vertices[indices[i + 3]].pnt.x;
            *p.f32++ = vertices[indices[i + 3]].pnt.y;
            *p.f32++ = vertices[indices[i + 3]].pnt.z;
            *p.f32++ = vertices[indices[i + 3]].nrm.x;
            *p.f32++ = vertices[indices[i + 5]].pnt.x;
            *p.f32++ = vertices[indices[i + 5]].pnt.y;
            *p.f32++ = vertices[indices[i + 5]].pnt.z;
            *p.f32++ = vertices[indices[i + 5]].nrm.x;
        }
        *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VIF_TOP + 4);
        for (i = 0; i < nidx; i += 6) {
            u = UV_MIN3(vertices[indices[i]].tc[0], vertices[indices[i + 3]].tc[0],
                        vertices[indices[i + 5]].tc[0]);
            v = UV_MIN3(vertices[indices[i]].tc[1], vertices[indices[i + 3]].tc[1],
                        vertices[indices[i + 5]].tc[1]);
            u = NuFloor(u);
            v = NuFloor(v);
            *p.s16++ = (vertices[indices[i]].tc[0] - u) * FIX_SCALE;
            *p.s16++ = (vertices[indices[i]].tc[1] - v) * FIX_SCALE;
            *p.s16++ = vertices[indices[i]].nrm.y * FIX_SCALE;
            *p.s16++ = vertices[indices[i]].nrm.z * FIX_SCALE;
            *p.s16++ = (vertices[indices[i + 3]].tc[0] - u) * FIX_SCALE;
            *p.s16++ = (vertices[indices[i + 3]].tc[1] - v) * FIX_SCALE;
            *p.s16++ = vertices[indices[i + 3]].nrm.y * FIX_SCALE;
            *p.s16++ = vertices[indices[i + 3]].nrm.z * FIX_SCALE;
            *p.s16++ = (vertices[indices[i + 5]].tc[0] - u) * FIX_SCALE;
            *p.s16++ = (vertices[indices[i + 5]].tc[1] - v) * FIX_SCALE;
            *p.s16++ = vertices[indices[i + 5]].nrm.y * FIX_SCALE;
            *p.s16++ = vertices[indices[i + 5]].nrm.z * FIX_SCALE;
        }
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VIF_TOP + VIF_UNSIGNED + 5);
        for (i = 0; i < nidx; i += 6) {
            r = (vertices[indices[i]].diffuse & 0xff) * rgbScale;
            if (r > 255.0f)
                r = 255.0f;
            g = ((vertices[indices[i]].diffuse >> 8) & 0xff) * rgbScale;
            if (g > 255.0f)
                g = 255.0f;
            b = ((vertices[indices[i]].diffuse >> 16) & 0xff) * rgbScale;
            if (b > 255.0f)
                b = 255.0f;
            a = ((vertices[indices[i]].diffuse >> 24) & 0xff) * BEZ_ALPHA_SCALE;
            if (a > 255.0f)
                a = 255.0f;
            *p.u8++ = r;
            *p.u8++ = g;
            *p.u8++ = b;
            *p.u8++ = a;

            r = (vertices[indices[i + 3]].diffuse & 0xff) * rgbScale;
            if (r > 255.0f)
                r = 255.0f;
            g = ((vertices[indices[i + 3]].diffuse >> 8) & 0xff) * rgbScale;
            if (g > 255.0f)
                g = 255.0f;
            b = ((vertices[indices[i + 3]].diffuse >> 16) & 0xff) * rgbScale;
            if (b > 255.0f)
                b = 255.0f;
            a = ((vertices[indices[i + 3]].diffuse >> 24) & 0xff) * BEZ_ALPHA_SCALE;
            if (a > 255.0f)
                a = 255.0f;
            *p.u8++ = r;
            *p.u8++ = g;
            *p.u8++ = b;
            *p.u8++ = a;

            r = (vertices[indices[i + 5]].diffuse & 0xff) * rgbScale;
            if (r > 255.0f)
                r = 255.0f;
            g = ((vertices[indices[i + 5]].diffuse >> 8) & 0xff) * rgbScale;
            if (g > 255.0f)
                g = 255.0f;
            b = ((vertices[indices[i + 5]].diffuse >> 16) & 0xff) * rgbScale;
            if (b > 255.0f)
                b = 255.0f;
            a = ((vertices[indices[i + 5]].diffuse >> 24) & 0xff) * BEZ_ALPHA_SCALE;
            if (a > 255.0f)
                a = 255.0f;
            *p.u8++ = r;
            *p.u8++ = g;
            *p.u8++ = b;
            *p.u8++ = a;
        }
        *p.u32++ = VIF_CYCLE(1, 1);
        tag.tag.NLOOP = n * 4;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP | (n * 3 + 3));
        NU_WRITE_TAG(p, tag);
        *p.u32++ = VIF_UNPACK(VIF_V3_32, n, VIF_TOP | (n * 3 + 4));
        for (i = 0; i < nidx; i += 6) {
            *p.f32++ = vertices[indices[i + 1]].pnt.x;
            *p.f32++ = vertices[indices[i + 1]].pnt.y;
            *p.f32++ = vertices[indices[i + 1]].pnt.z;
            *p.f32++ = vertices[indices[i + 2]].pnt.x;
            *p.f32++ = vertices[indices[i + 2]].pnt.y;
            *p.f32++ = vertices[indices[i + 2]].pnt.z;
            *p.f32++ = vertices[indices[i + 4]].pnt.x;
            *p.f32++ = vertices[indices[i + 4]].pnt.y;
            *p.f32++ = vertices[indices[i + 4]].pnt.z;
        }
        *p.u32++ = VIF_MSCAL(BEZ_DRAW);
        count -= n;
        indices += n * 2;
    }
    dst->voidptr = vpDmaTag_Close(p.voidptr);
    return start;
}

/* Expand a triangle list into separately referenced DMA records. */
int NuCvtTriStreamCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices,
                           int count, NUMTL *mtl)
{
    int i, shift = mtl->tid != -1;
    NUVUTRI *tri = dst->vutri;
    int total = 0;
    RGBA src, tint;

    while (count) {
        vpDmaTag_RefEx(&tri->dt, tri->pnts, 0, VIF_UNPACK_V4_32(TRI_QWORDS, VIF_TOP + 3));
        tri->dt.qwc = TRI_QWORDS;
        total++;
        for (i = 0; i < 3; i++) {
            tri->pnts[i].px = vertices[*indices].pnt.x;
            tri->pnts[i].py = vertices[*indices].pnt.y;
            tri->pnts[i].pz = vertices[*indices].pnt.z;
            tri->pnts[i].nx.f32 = vertices[*indices].nrm.x;
            if (i < 2) {
                if (mtl->attrib.lighting == FAST_LIGHTING)
                    tri->pnts[i].nx.u16[0] = ADC_FLAG;
                else
                    tri->pnts[i].nx.u8[0] = 1;
            } else {
                if (mtl->attrib.lighting == FAST_LIGHTING)
                    tri->pnts[i].nx.u16[0] = 0;
                else
                    tri->pnts[i].nx.u8[0] = 0;
            }
            tri->pnts[i].u = vertices[*indices].tc[0] * FIX_SCALE;
            tri->pnts[i].v = vertices[*indices].tc[1] * FIX_SCALE;
            tri->pnts[i].ny = vertices[*indices].nrm.y * FIX_SCALE;
            tri->pnts[i].nz = vertices[*indices].nrm.z * FIX_SCALE;
            switch (mtl->attrib.colour) {
            case 0:
                if (mtl->attrib.lighting == FAST_LIGHTING) {
                    tri->pnts[i].r = (unsigned char)(mtl->diffuse.r * GAMMA_MAX) >> shift;
                    tri->pnts[i].g = (unsigned char)(mtl->diffuse.g * GAMMA_MAX) >> shift;
                    tri->pnts[i].b = (unsigned char)(mtl->diffuse.b * GAMMA_MAX) >> shift;
                    tri->pnts[i].a = (unsigned char)(mtl->alpha * ALPHA_MAX);
                    correctRGB((unsigned char *)&tri->pnts[i].r);
                } else {
                    tri->pnts[i].r = 0;
                    tri->pnts[i].g = 0;
                    tri->pnts[i].b = 0;
                    tri->pnts[i].a = (unsigned char)(mtl->alpha * ALPHA_MAX);
                    correctRGB((unsigned char *)&tri->pnts[i].r);
                }
                break;
            case 1:
                beginRun((unsigned int *)tri);
                tri->pnts[i].r = (unsigned int)((unsigned char *)&vertices[*indices].diffuse)[0] >> shift;
                tri->pnts[i].g = (unsigned int)((unsigned char *)&vertices[*indices].diffuse)[1] >> shift;
                tri->pnts[i].b = (unsigned int)((unsigned char *)&vertices[*indices].diffuse)[2] >> shift;
                tri->pnts[i].a = (unsigned int)((unsigned char *)&vertices[*indices].diffuse)[3] >> 1;
                correctRGB((unsigned char *)&tri->pnts[i].r);
                /* The reference lookup uses the loop index on the advancing cursor. */
                src.all = vertices[indices[i]].diffuse;
                tint.comp.r = src.comp.r * 0.3f;
                tint.comp.g = src.comp.g * 0.3f;
                tint.comp.b = src.comp.b * 1.0f;
                tint.comp.a = src.comp.a;
                NuCvtGeoAddVtxToColourRef(src.all, tint.all, shift, indices[i]);
                break;
            }
            indices++;
        }
        count -= 3;
        tri++;
    }
    if ((unsigned int)tri & NU_ALIGN_MASK)
        NuErrorProlog(SOURCE, 1126)("Blaaargh");
    dst->vutri = tri;
    return total;
}

/* Slide a three-index window over each length-prefixed strip. */
int NuCvtTriStripStreamCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, WORD *indices,
                                int count, NUMTL *mtl)
{
    int ids[3], remaining = 0;
    int i, shift = mtl->tid != -1;
    NUVUTRI *tri = dst->vutri;
    int total = 0;
    RGBA src, tint;

    while (count) {
        if (!remaining) {
            remaining = *indices++;
            remaining -= 2;
            ids[1] = *indices++;
            ids[2] = *indices++;
            count -= 3;
        }
        ids[0] = ids[1];
        ids[1] = ids[2];
        ids[2] = *indices++;
        vpDmaTag_RefEx(&tri->dt, tri->pnts, 0, VIF_UNPACK_V4_32(TRI_QWORDS, VIF_TOP + 3));
        tri->dt.qwc = TRI_QWORDS;
        total++;
        for (i = 0; i < 3; i++) {
            tri->pnts[i].px = vertices[ids[i]].pnt.x;
            tri->pnts[i].py = vertices[ids[i]].pnt.y;
            tri->pnts[i].pz = vertices[ids[i]].pnt.z;
            tri->pnts[i].nx.f32 = vertices[ids[i]].nrm.x;
            if (i < 2) {
                if (mtl->attrib.lighting == FAST_LIGHTING)
                    tri->pnts[i].nx.u16[0] = ADC_FLAG;
                else
                    tri->pnts[i].nx.u8[0] = 1;
            } else {
                if (mtl->attrib.lighting == FAST_LIGHTING)
                    tri->pnts[i].nx.u16[0] = 0;
                else
                    tri->pnts[i].nx.u8[0] = 0;
            }
            tri->pnts[i].u = vertices[ids[i]].tc[0] * FIX_SCALE;
            tri->pnts[i].v = vertices[ids[i]].tc[1] * FIX_SCALE;
            tri->pnts[i].ny = vertices[ids[i]].nrm.y * FIX_SCALE;
            tri->pnts[i].nz = vertices[ids[i]].nrm.z * FIX_SCALE;
            switch (mtl->attrib.colour) {
            case 0:
                if (mtl->attrib.lighting == FAST_LIGHTING) {
                    tri->pnts[i].r = (unsigned char)(mtl->diffuse.r * GAMMA_MAX) >> shift;
                    tri->pnts[i].g = (unsigned char)(mtl->diffuse.g * GAMMA_MAX) >> shift;
                    tri->pnts[i].b = (unsigned char)(mtl->diffuse.b * GAMMA_MAX) >> shift;
                    tri->pnts[i].a = (unsigned char)(mtl->alpha * ALPHA_MAX);
                    correctRGB((unsigned char *)&tri->pnts[i].r);
                } else {
                    tri->pnts[i].r = 0;
                    tri->pnts[i].g = 0;
                    tri->pnts[i].b = 0;
                    tri->pnts[i].a = (unsigned char)(mtl->alpha * ALPHA_MAX);
                    correctRGB((unsigned char *)&tri->pnts[i].r);
                }
                break;
            case 1:
                beginRun((unsigned int *)tri);
                tri->pnts[i].r = (unsigned int)((unsigned char *)&vertices[ids[i]].diffuse)[0] >> shift;
                tri->pnts[i].g = (unsigned int)((unsigned char *)&vertices[ids[i]].diffuse)[1] >> shift;
                tri->pnts[i].b = (unsigned int)((unsigned char *)&vertices[ids[i]].diffuse)[2] >> shift;
                tri->pnts[i].a = (unsigned int)((unsigned char *)&vertices[ids[i]].diffuse)[3] >> 1;
                correctRGB((unsigned char *)&tri->pnts[i].r);
                /* The reference lookup uses the loop index on the current strip cursor. */
                src.all = vertices[indices[i]].diffuse;
                tint.comp.r = src.comp.r * 0.3f;
                tint.comp.g = src.comp.g * 0.3f;
                tint.comp.b = src.comp.b * 1.0f;
                tint.comp.a = src.comp.a;
                NuCvtGeoAddVtxToColourRef(src.all, tint.all, shift, indices[i]);
                break;
            }
        }
        count--;
        tri++;
        remaining--;
    }
    if ((unsigned int)tri & NU_ALIGN_MASK)
        NuErrorProlog(SOURCE, 1232)("Blaaargh");
    dst->vutri = tri;
    return total;
}

/* Count the list packet fields in the order written by NuCvtDmaTriCFromIdx. */
int NuCvtSizeDmaTriCFromIdx(WORD *indices, int count, NUMTL *mtl, int *colourSize)
{
    int fast = 0, refs, bytes, n, i;
    if (NuCvtPntEna && mtl->attrib.lighting == FAST_LIGHTING)
        fast = mtl->fxid == 0;
    refs = REF_HEADER;
    bytes = sizeof(sceDmaTag) + sizeof(int) + sizeof(NuGif);
    if (NuCvtPntOn) {
        bytes += sizeof(int);
        bytes += 4 * sizeof(float);
    }
    while (count) {
        n = MIN(count, TRI_BATCH);
        bytes += 24;
        bytes += NuCvtPntOn ? 16 : 8;
        bytes += 4;
        if (NuCvtPntOn)
            bytes += 4;
        bytes += 4;
        for (i = 0; i < n; i++) {
            if (!NuCvtPntOn)
                bytes += 4 * sizeof(float);
            else
                bytes += 4 * sizeof(short);
        }
        if (NuCvtPntOn)
            bytes += 4;
        if (NuCvtUvOn)
            bytes += 4;
        bytes += 4;
        for (i = 0; i < n; i++) {
            bytes += 2 * sizeof(short);
            if (!fast) {
                bytes += sizeof(short);
                bytes += sizeof(short);
            }
        }
        if (NuCvtUvOn)
            bytes += 4;
        bytes += 4;
        switch (mtl->attrib.colour) {
        case 0:
            if (mtl->attrib.lighting == FAST_LIGHTING) {
                for (i = 0; i < n; i++)
                    bytes += sizeof(NUCOLOUR32);
            } else {
                for (i = 0; i < n; i++)
                    bytes += 4 * sizeof(unsigned char);
            }
            break;
        case 1:
            refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
            for (i = 0; i < n; i++)
                bytes += sizeof(NUCOLOUR32);
            break;
        }
        bytes += 8;
        count -= n;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

#define TRI_VERTEX_WORDS 9
#define TRI_PACKET_WORDS 21
#define DEBUG_STRIP_COLOUR 0x800000ff
#define UV_UPPER 15.0f
#define UV_LOWER (-16.0f)
#define UV_WRAP 8.0f

/* Subtract the reference exponent and mantissa from a biased coordinate. */
static inline int spanValue(float biased, float base)
{
    NuFloatBits a, b;
    a.f = biased;
    b.f = base;
    return a.bits - b.bits;
}

/* Write indexed triangles in position, texture/normal and colour passes. */
sceDmaTag *NuCvtDmaTriCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, int flags,
                               unsigned int *colours, WORD *indices, int count, NUMTL *mtl)
{
    NuGif tag, strip;
    VARIPTR p;
    sceDmaTag *start;
    int i, shift, fast = 0;
    int size, n;
    float u, v;

    u = v = 0.0f;
    if (NuCvtPntEna && mtl->attrib.lighting == FAST_LIGHTING && !mtl->fxid)
        fast = 1;
    if (mtl->tid != -1)
        shift = 1;
    else
        shift = 0;
    tag.halves[0] = GIF_TRIANGLE;
    tag.halves[1] = GIF_REGS;
    strip.halves[0] = GIF_STRIP;
    strip.halves[1] = GIF_REGS;
    size = count * TRI_VERTEX_WORDS + 4;
    size = ((count + TRI_BATCH - 1) / TRI_BATCH * TRI_PACKET_WORDS + size) * 4;
    if (size >= TRI_BUFFER_LIMIT)
        NuErrorProlog(SOURCE, 1493)("vertex buffer too big %d (%d vrts)", size, count);
    p = *dst;
    nucvtgeo_lasttag = start = p.dmatag;
    p.voidptr = vpDmaTag_Cnt(p.voidptr);
    p.dmatag[-1].mark = CVT_MARK;
    if (NuCvtPntOn) {
        NUIVEC *span = (NUIVEC *)&NuCvtPntSpan;
        *p.u32++ = VIF_STROW;
        *p.u32++ = span->x;
        *p.u32++ = span->y;
        *p.u32++ = span->z;
        *p.u32++ = 0;
    }
    *p.u32++ = VIF_UNPACK_V4_32(1, STRIP_TAG_BASE);
    NU_WRITE_TAG(p, strip);
    while (count) {
        n = MIN(count, TRI_BATCH);
        tag.tag.NLOOP = n;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + TRI_GIF_BASE);
        NU_WRITE_TAG(p, tag);
        if (NuCvtPntOn) {
            *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + 2);
            *p.u32++ = 3 * n;
            *p.f32++ = NuCvtPntSpan.x - NuCvtPntMid.x;
            *p.f32++ = NuCvtPntSpan.y - NuCvtPntMid.y;
            *p.f32++ = NuCvtPntSpan.z - NuCvtPntMid.z;
        } else {
            *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 2);
            *p.u16++ = 3 * n;
            *p.u16++ = 0;
            *p.u16++ = 0;
            *p.u16++ = 0;
        }
        *p.u32++ = VIF_CYCLE(1, 3);
        if (NuCvtPntOn) {
            *p.u32++ = VIF_STMOD_ADD;
            *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VIF_TOP + 3);
        } else {
            *p.u32++ = VIF_UNPACK_V4_32(n, VIF_TOP + 3);
        }
        for (i = 0; i < n; i++) {
            if (!NuCvtPntOn) {
                *p.f32++ = vertices[indices[i]].pnt.x;
                *p.f32++ = vertices[indices[i]].pnt.y;
                *p.f32++ = vertices[indices[i]].pnt.z;
                *p.f32 = vertices[indices[i]].nrm.x;
            } else {
                NUVEC biased;
                biased.x = NuCvtPntSpan.x + (vertices[indices[i]].pnt.x - NuCvtPntMid.x);
                biased.y = NuCvtPntSpan.y + (vertices[indices[i]].pnt.y - NuCvtPntMid.y);
                biased.z = NuCvtPntSpan.z + (vertices[indices[i]].pnt.z - NuCvtPntMid.z);
                *p.s16++ = spanValue(biased.x, NuCvtPntSpan.x);
                *p.s16++ = spanValue(biased.y, NuCvtPntSpan.y);
                *p.s16++ = spanValue(biased.z, NuCvtPntSpan.z);
                *p.s16 = vertices[indices[i]].nrm.x;
            }
            if (i % 3 < 2)
                *p.u16 = ADC_FLAG;
            else
                *p.u16 = 0;
            if (NuCvtPntOn)
                p.u16++;
            else
                p.u32++;
        }
        if (NuCvtPntOn)
            *p.u32++ = VIF_STMOD_NORMAL;
        if (NuCvtUvOn)
            *p.u32++ = VIF_STMOD_ADD;
        if (fast)
            *p.u32++ = VIF_UNPACK(VIF_V2_16, n, VIF_TOP + 4);
        else
            *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VIF_TOP + 4);
        for (i = 0; i < n; i++) {
            if (i % 3 == 0) {
                info_tricount++;
                u = UV_MIN3(vertices[indices[i]].tc[0], vertices[indices[i+1]].tc[0],
                            vertices[indices[i+2]].tc[0]);
                v = UV_MIN3(vertices[indices[i]].tc[1], vertices[indices[i+1]].tc[1],
                            vertices[indices[i+2]].tc[1]);
                u = NuFloor(u);
                v = NuFloor(v);
            }
            *p.s16++ = (vertices[indices[i]].tc[0] - u) * FIX_SCALE;
            *p.s16++ = (vertices[indices[i]].tc[1] - v) * FIX_SCALE;
            if (!fast) {
                *p.s16++ = vertices[indices[i]].nrm.y * FIX_SCALE;
                *p.s16++ = vertices[indices[i]].nrm.z * FIX_SCALE;
            }
        }
        if (NuCvtUvOn)
            *p.u32++ = VIF_STMOD_NORMAL;
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VIF_TOP + VIF_UNSIGNED + 5);
        if (show_strip) {
            for (i = 0; i < n; i++)
                *p.u32++ = DEBUG_TRI_COLOUR;
        } else {
            switch (mtl->attrib.colour) {
            case 0:
                if (mtl->attrib.lighting == FAST_LIGHTING) {
                    for (i = 0; i < n; i++) {
                        *p.u8++ = (unsigned char)(mtl->diffuse.r * GAMMA_MAX) >> shift;
                        *p.u8++ = (unsigned char)(mtl->diffuse.g * GAMMA_MAX) >> shift;
                        *p.u8++ = (unsigned char)(mtl->diffuse.b * GAMMA_MAX) >> shift;
                        *p.u8++ = mtl->alpha * ALPHA_MAX;
                        correctRGB(p.u8 - 4);
                    }
                } else {
                    for (i = 0; i < n; i++) {
                        *p.u8++ = 0;
                        *p.u8++ = 0;
                        *p.u8++ = 0;
                        *p.u8++ = mtl->alpha * ALPHA_MAX;
                        correctRGB(p.u8 - 4);
                    }
                }
                break;
            case 1:
                beginRun(p.u32);
                for (i = 0; i < n; i++) {
                    *p.u8++ = ((unsigned char *)&vertices[indices[i]].diffuse)[0] >> shift;
                    *p.u8++ = ((unsigned char *)&vertices[indices[i]].diffuse)[1] >> shift;
                    *p.u8++ = ((unsigned char *)&vertices[indices[i]].diffuse)[2] >> shift;
                    *p.u8++ = ((vertices[indices[i]].diffuse >> 24) & 0xff) >> 1;
                    correctRGB(p.u8 - 4);
                    if (colours)
                        NuCvtGeoAddVtxToColourRef(vertices[indices[i]].diffuse, colours[indices[i]], shift, indices[i]);
                }
                break;
            }
        }
        *p.u32++ = VIF_CYCLE(1, 1);
        *p.u32++ = VIF_MSCAL(TRI_DRAW);
        count -= n;
        indices += n;
    }
    dst->voidptr = vpDmaTag_Close(p.voidptr);
    return start;
}

/* Measure strips, including the two vertices carried over across packet boundaries. */
int NuCvtSizeDmaTriStripCFromIdx(WORD *indices, int count, NUMTL *mtl, int *colourSize)
{
    int refs;
    int n = 0, consumed = 0, part = 0;
    int remaining, continuing, run, k;
    int fast = 0, size, bytes, i;

    if (NuCvtPntEna && mtl->attrib.lighting == FAST_LIGHTING)
        fast = mtl->fxid == 0;
    refs = REF_HEADER;
    size = count * TRI_VERTEX_WORDS + 4;
    size = ((count + TRI_BATCH - 1) / TRI_BATCH * TRI_PACKET_WORDS + size) * 4;
    if (size >= TRI_BUFFER_LIMIT)
        NuErrorProlog(SOURCE, 1748)("vertex buffer too big %d (%d vrts)", size, count);
    bytes = sizeof(sceDmaTag) + sizeof(int) + sizeof(NuGif);
    if (NuCvtPntOn) {
        bytes += sizeof(int);
        bytes += 4 * sizeof(float);
    }
    remaining = 0;
    continuing = 0;
    while (count) {
        int tagPos;
        if (!remaining) {
            run = *indices;
            if (run > TRI_BATCH) {
                remaining = run;
                count--;
                indices++;
                continuing = 0;
            } else {
                int left;
                n = 0;
                left = count;
                consumed = 0;
                while (left > 0 && n + run <= TRI_BATCH) {
                    n += run;
                    consumed += run + 1;
                    left -= 1 + run;
                    if (left > 0)
                        run = indices[consumed];
                }
            }
        }
        if (remaining) {
            part = n = MIN(remaining, TRI_BATCH - TRI_OVERLAP);
            if (continuing) {
                n += TRI_OVERLAP;
                count += TRI_OVERLAP;
                indices -= TRI_OVERLAP;
            }
            consumed = n;
        }
        tagPos = bytes + sizeof(int);
        if (n < 2)
            NuErrorProlog(SOURCE, 1819)("invalid pkt count");
        if (n > TRI_BATCH)
            NuErrorProlog(SOURCE, 1821)("invalid pkt count");
        bytes = tagPos;
        bytes += sizeof(NuGif);
        if (NuCvtPntOn)
            bytes += 4;
        bytes += 4;
        /* The original uses the opposite widths here from the packet writer. */
        if (!NuCvtPntOn)
            bytes += 4 * sizeof(float);
        else
            bytes += 4 * sizeof(short);
        bytes += 8;
        info_pktsizecnt++;
        run = 0;
        k = 0;
        for (i = 0; i < n; i++) {
            if (!run && !remaining)
                run = indices[k++];
            if (!NuCvtPntOn)
                bytes += 4 * sizeof(float);
            else
                bytes += 4 * sizeof(short);
            k++;
            run--;
        }
        if (NuCvtPntOn)
            bytes += 4;
        if (remaining)
            continuing = 1;
        if (NuCvtUvOn)
            bytes += 4;
        bytes += 4;
        run = k = 0;
        for (i = 0; i < n; i++) {
            if (!run && !remaining)
                run = indices[k++];
            bytes += 2 * sizeof(short);
            if (!fast) {
                bytes += sizeof(short);
                bytes += sizeof(short);
            }
            k++;
            run--;
        }
        if (NuCvtUvOn)
            bytes += 4;
        bytes += 4;
        run = k = 0;
        switch (mtl->attrib.colour) {
        case 0:
            if (mtl->attrib.lighting == FAST_LIGHTING) {
                for (i = 0; i < n; i++)
                    bytes += sizeof(NUCOLOUR32);
            } else {
                for (i = 0; i < n; i++)
                    bytes += 4 * sizeof(unsigned char);
            }
            break;
        case 1:
            refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
            for (i = 0; i < n; i++) {
                if (!run && !remaining)
                    run = indices[k++];
                bytes += sizeof(NUCOLOUR32);
                k++;
                run--;
            }
            break;
        }
        bytes += 8;
        count -= consumed;
        indices += consumed;
        if (remaining)
            remaining -= part;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

#define UV_MAX(a,b) ((a) > (b) ? (a) : (b))
#define GIF_TAG(nloop, eop, pre, prim, flg, nreg) \
    ((nloop) | ((eop) << 15) | ((unsigned long)(pre) << 46) | \
     ((unsigned long)(prim) << 47) | ((unsigned long)(flg) << 58) | \
     ((unsigned long)(nreg) << 60))

/* Write length-prefixed strips in position, texture/normal and colour passes. */
sceDmaTag *NuCvtDmaTriStripCFromIdx(VARIPTR *dst, NUVTX_TC1 *vertices, int flags,
                               unsigned int *colours, WORD *indices, int count, NUMTL *mtl)
{
    NuGif tag, strip;
    VARIPTR p;
    sceDmaTag *start;
    int n, consumed, fast, shift;
    int remaining, continuing, part;
    int i, j, run, k, skip;
    float u, v, du, dv;

    n = 0;
    consumed = 0;
    part = 0;
    fast = 0;
    if (NuCvtPntEna && mtl->attrib.lighting == FAST_LIGHTING)
        fast = mtl->fxid == 0;
    shift = mtl->tid != -1;
    tag.halves[0] = GIF_TAG(0, 1, 1, 4, 0, 3);
    tag.halves[1] = GIF_REGS;
    strip.halves[0] = GIF_TAG(0, 1, 1, 5, 0, 3);
    strip.halves[1] = GIF_REGS;
    p = *dst;
    nucvtgeo_lasttag = start = p.dmatag;
    p.voidptr = vpDmaTag_Cnt(p.voidptr);
    p.dmatag[-1].mark = CVT_MARK;
    if (NuCvtPntOn) {
        NUIVEC *span = (NUIVEC *)&NuCvtPntSpan;
        *p.u32++ = VIF_STROW;
        *p.u32++ = span->x;
        *p.u32++ = span->y;
        *p.u32++ = span->z;
        *p.u32++ = 0;
    }
    remaining = 0;
    continuing = 0;
    *p.u32++ = VIF_UNPACK_V4_32(1, STRIP_TAG_BASE);
    NU_WRITE_TAG(p, strip);
    while (count) {
        if (!remaining) {
            run = *indices;
            if (run > TRI_BATCH) {
                remaining = run;
                count--;
                indices++;
                continuing = 0;
            } else {
                int left;
                n = 0;
                left = count;
                consumed = 0;
                while (left > 0 && n + run <= TRI_BATCH) {
                    n += run;
                    consumed += run + 1;
                    left -= 1 + run;
                    if (left > 0)
                        run = indices[consumed];
                }
            }
        }
        if (remaining) {
            part = n = MIN(remaining, TRI_BATCH - TRI_OVERLAP);
            if (continuing) {
                n += TRI_OVERLAP;
                count += TRI_OVERLAP;
                indices -= TRI_OVERLAP;
            }
            consumed = n;
        }
        if (n < 2)
            NuErrorProlog(SOURCE, 2124)("invalid pkt count");
        if (n > TRI_BATCH)
            NuErrorProlog(SOURCE, 2126)("invalid pkt count");
        tag.halves[0] = GIF_TAG(n, 1, 1, 4, 0, 3);
        tag.halves[1] = GIF_REGS;
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + TRI_GIF_BASE);
        NU_WRITE_TAG(p, tag);
        if (NuCvtPntOn) {
            *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP + 2);
            *p.u32++ = 3 * n;
            *p.f32++ = NuCvtPntSpan.x - NuCvtPntMid.x;
            *p.f32++ = NuCvtPntSpan.y - NuCvtPntMid.y;
            *p.f32++ = NuCvtPntSpan.z - NuCvtPntMid.z;
        } else {
            *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 2);
            *p.u16++ = 3 * n;
            *p.u16++ = 0;
            *p.u16++ = 0;
            *p.u16++ = 0;
        }
        *p.u32++ = VIF_CYCLE(1, 3);
        if (NuCvtPntOn) {
            *p.u32++ = VIF_STMOD_ADD;
            *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VIF_TOP + 3);
        } else {
            *p.u32++ = VIF_UNPACK_V4_32(n, VIF_TOP + 3);
        }
        k = run = 0;
        skip = TRI_OVERLAP;
        if (nugscn_generate_packetinfo) {
            info_pktdata[info_pktcnt * 2] = p.u8 - info_pktbuff.u8;
            info_pktdata[info_pktcnt * 2 + 1] = n;
        }
        info_pktcnt++;
        for (i = 0; i < n; i++) {
            if (!run && !remaining) {
                run = indices[k++];
                skip = TRI_OVERLAP;
            }
            if (!NuCvtPntOn) {
                *p.f32++ = vertices[indices[k]].pnt.x;
                *p.f32++ = vertices[indices[k]].pnt.y;
                *p.f32++ = vertices[indices[k]].pnt.z;
                *p.f32 = vertices[indices[k]].nrm.x;
            } else {
                NUVEC biased;
                biased.x = NuCvtPntSpan.x + (vertices[indices[k]].pnt.x - NuCvtPntMid.x);
                biased.y = NuCvtPntSpan.y + (vertices[indices[k]].pnt.y - NuCvtPntMid.y);
                biased.z = NuCvtPntSpan.z + (vertices[indices[k]].pnt.z - NuCvtPntMid.z);
                *p.s16++ = spanValue(biased.x, NuCvtPntSpan.x);
                *p.s16++ = spanValue(biased.y, NuCvtPntSpan.y);
                *p.s16++ = spanValue(biased.z, NuCvtPntSpan.z);
                *p.s16 = vertices[indices[k]].nrm.x;
            }
            if (skip)
                *p.u16 = ADC_FLAG;
            else
                *p.u16 = 0;
            if (skip) {
                skip--;
                if (!skip)
                    info_stripcount++;
            } else {
                info_tristripcount++;
            }
            if (!NuCvtPntOn)
                p.u32++;
            else
                p.u16++;
            k++;
            run--;
        }
        if (NuCvtPntOn)
            *p.u32++ = VIF_STMOD_NORMAL;
        if (remaining)
            continuing = 1;
        if (NuCvtUvOn)
            *p.u32++ = VIF_STMOD_ADD;
        if (fast)
            *p.u32++ = VIF_UNPACK(VIF_V2_16, n, VIF_TOP + 4);
        else
            *p.u32++ = VIF_UNPACK(VIF_V4_16, n, VIF_TOP + 4);
        k = run = 0;
        u = v = 0.0f;
        if (remaining) {
            float maxU, maxV;
            u = maxU = vertices[indices[0]].tc[0];
            v = maxV = vertices[indices[0]].tc[1];
            for (j = 1; j < n; j++) {
                u = UV_MIN(vertices[indices[j]].tc[0], u);
                v = UV_MIN(vertices[indices[j]].tc[1], v);
                maxU = UV_MAX(vertices[indices[j]].tc[0], maxU);
                maxV = UV_MAX(vertices[indices[j]].tc[1], maxV);
            }
            u = NuFloor(u);
            v = NuFloor(v);
            if (NuFabs(u - maxU) > UV_WRAP || u < -UV_WRAP)
                u += UV_WRAP;
            if (NuFabs(v - maxV) > UV_WRAP || v < -UV_WRAP)
                v += UV_WRAP;
        }
        for (i = 0; i < n; i++) {
            if (!run && !remaining) {
                float maxU, maxV;
                run = indices[k++];
                u = maxU = vertices[indices[k]].tc[0];
                v = maxV = vertices[indices[k]].tc[1];
                for (j = 1; j < run; j++) {
                    u = UV_MIN(vertices[indices[k + j]].tc[0], u);
                    v = UV_MIN(vertices[indices[k + j]].tc[1], v);
                    maxU = UV_MAX(vertices[indices[k + j]].tc[0], maxU);
                    maxV = UV_MAX(vertices[indices[k + j]].tc[1], maxV);
                }
                u = NuFloor(u);
                v = NuFloor(v);
                if (NuFabs(u - maxU) > UV_WRAP || u < -UV_WRAP)
                    u += UV_WRAP;
                if (NuFabs(v - maxV) > UV_WRAP || v < -UV_WRAP)
                    v += UV_WRAP;
            }
            du = vertices[indices[k]].tc[0] - u;
            dv = vertices[indices[k]].tc[1] - v;
            if (du > UV_UPPER)
                NuDebugMsgProlog(SOURCE, 2330)("texture U out of range > 15 (%f) [%d] <%f>", du, remaining, u);
            if (dv > UV_UPPER)
                NuDebugMsgProlog(SOURCE, 2332)("texture V out of range > 15 (%f) [%d] <%f>", dv, remaining, v);
            if (du < UV_LOWER)
                NuDebugMsgProlog(SOURCE, 2334)("texture U out of range < -16 (%f) [%d] <%f>", du, remaining, u);
            if (dv < UV_LOWER)
                NuDebugMsgProlog(SOURCE, 2336)("texture V out of range < -16 (%f) [%d] <%f>", dv, remaining, v);
            *p.s16++ = du * FIX_SCALE;
            *p.s16++ = dv * FIX_SCALE;
            if (!fast) {
                *p.s16++ = vertices[indices[k]].nrm.y * FIX_SCALE;
                *p.s16++ = vertices[indices[k]].nrm.z * FIX_SCALE;
            }
            k++;
            run--;
        }
        if (NuCvtUvOn)
            *p.u32++ = VIF_STMOD_NORMAL;
        *p.u32++ = VIF_UNPACK(VIF_V4_8, n, VIF_TOP + VIF_UNSIGNED + 5);
        k = run = 0;
        if (show_strip) {
            for (i = 0; i < n; i++)
                *p.u32++ = DEBUG_STRIP_COLOUR;
        } else {
            switch (mtl->attrib.colour) {
            case 0:
                if (mtl->attrib.lighting == FAST_LIGHTING) {
                    for (i = 0; i < n; i++) {
                        *p.u8++ = (unsigned char)(mtl->diffuse.r * GAMMA_MAX) >> shift;
                        *p.u8++ = (unsigned char)(mtl->diffuse.g * GAMMA_MAX) >> shift;
                        *p.u8++ = (unsigned char)(mtl->diffuse.b * GAMMA_MAX) >> shift;
                        *p.u8++ = mtl->alpha * ALPHA_MAX;
                        correctRGB(p.u8 - 4);
                    }
                } else {
                    for (i = 0; i < n; i++) {
                        *p.u8++ = 0;
                        *p.u8++ = 0;
                        *p.u8++ = 0;
                        *p.u8++ = mtl->alpha * ALPHA_MAX;
                        correctRGB(p.u8 - 4);
                    }
                }
                break;
            case 1:
                beginRun(p.u32);
                for (i = 0; i < n; i++) {
                    if (!run && !remaining)
                        run = indices[k++];
                    *p.u8++ = ((unsigned char *)&vertices[indices[k]].diffuse)[0] >> shift;
                    *p.u8++ = ((unsigned char *)&vertices[indices[k]].diffuse)[1] >> shift;
                    *p.u8++ = ((unsigned char *)&vertices[indices[k]].diffuse)[2] >> shift;
                    *p.u8++ = ((vertices[indices[k]].diffuse >> 24) & 0xff) >> 1;
                    correctRGB(p.u8 - 4);
                    if (colours)
                        NuCvtGeoAddVtxToColourRef(vertices[indices[k]].diffuse, colours[indices[k]], shift, indices[k]);
                    k++;
                    run--;
                }
                break;
            }
        }
        *p.u32++ = VIF_CYCLE(1, 1);
        *p.u32++ = VIF_MSCAL(TRI_DRAW);
        count -= consumed;
        indices += consumed;
        if (remaining)
            remaining -= part;
    }
    dst->voidptr = vpDmaTag_Close(p.voidptr);
    return start;
}

/* Count screen-aligned face packet bytes and the optional colour-reference storage. */
static inline int faceOnSize(int count, int *colourSize)
{
    int refs = REF_HEADER, i, n;
    int bytes = sizeof(sceDmaTag);
    while (count) {
        n = MIN(count, FACE_ON_COUNT);
        bytes += 40;
        for (i = 0; i < n; i++)
            bytes += sizeof(NUVEC);
        bytes += sizeof(int);
        for (i = 0; i < n; i++)
            bytes += 2 * sizeof(float);
        bytes += sizeof(int);
        refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
        for (i = 0; i < n; i++)
            bytes += sizeof(NUCOLOUR32);
        bytes += 2 * sizeof(int);
        count -= n;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

/* Count Y-axis aligned face packet bytes and the optional colour-reference storage. */
static inline int faceYSize(int count, int *colourSize)
{
    int refs = REF_HEADER, i, n;
    int bytes = sizeof(sceDmaTag) + 20;
    while (count) {
        n = MIN(count, FACE_Y_COUNT);
        bytes += 40;
        for (i = 0; i < n; i++)
            bytes += sizeof(NUVEC);
        bytes += sizeof(int);
        for (i = 0; i < n; i++)
            bytes += 2 * sizeof(float);
        bytes += sizeof(int);
        refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
        for (i = 0; i < n; i++)
            bytes += sizeof(NUCOLOUR32);
        bytes += 2 * sizeof(int);
        count -= n;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

/* Set up the first run of colour references. */
static inline void beginRefs(NUCOLOURREF *start)
{
    colourref_start = start;
    refhdr = NULL;
    colourref_enabled = 1;
    colourref_offset = 0;
}

/* Close the last colour run and return the next free slot. */
static inline NUCOLOURREF *endRefs(void)
{
    NUCOLOURREF *end;
    NuCvtGeoAddColourRef(NULL);
    end = NEXT_REF(refhdr);
    colourref_enabled = 0;
    return end;
}

/* Allocate face streams together, followed by their colour references. */
void NuPs2CreateFaceOn(NUGOBJ *obj)
{
    int size = 0, refSize = 0, bytes;
    void *buf;
    VARIPTR dst;
    NUCOLOURREF *start;
    NUFACEONGEOM *geom;
    int left, n;

    geom = obj->faceon_geom;
    if (geom) {
        for (; geom; geom = geom->next) {
            left = geom->nfaceons;
            while (left > 0) {
                n = MIN(left, GEOM_BATCH);
                left -= GEOM_BATCH;
                switch (geom->faceon_type) {
                case NUFACEON_FACEON:
                    size += faceOnSize(n, &bytes);
                    refSize += bytes;
                    break;
                case NUFACEON_FACEY:
                    size += faceYSize(n, &bytes);
                    refSize += bytes;
                    break;
                }
            }
            size += sizeof(sceDmaTag);
        }
        buf = NuMemAllocFn(size + refSize, SOURCE, 2510);
        dst.voidptr = buf;
        if (nugscn_generate_colourref) {
            start = (NUCOLOURREF *)((unsigned char *)buf + size);
            obj->colourref = start;
            beginRefs(start);
        }
        for (geom = obj->faceon_geom; geom; geom = geom->next) {
            NuDebugMsgProlog(SOURCE, 2521)("mtl alpha=%d", geom->mtl->attrib.alpha);
            geom->dmastream = dst.voidptr;
            left = geom->nfaceons;
            while (left > 0) {
                n = MIN(left, GEOM_BATCH);
                left -= GEOM_BATCH;
                switch (geom->faceon_type) {
                case NUFACEON_FACEON:
                    NuCvtDmaFaceOn(&dst, geom->faceons, n, 0, NULL, geom->mtl);
                    break;
                case NUFACEON_FACEY:
                    NuCvtDmaFaceY(&dst, geom->faceons, n, 0, NULL, geom->mtl);
                    break;
                default:
                    NuDebugMsgProlog(SOURCE, 2540)("unknown faceon type =%d", geom->faceon_type);
                }
            }
            dst.voidptr = vpDmaTag_Ret(dst.voidptr);
        }
    }
    if (nugscn_generate_colourref) {
        obj->focolourref_size = (unsigned char *)endRefs() - (unsigned char *)start;
    }
}

/* Choose a point format from the material and bounds, then compute packing biases. */
void NuCvtCalcFastPoint(NUVEC *min, NUVEC *max, NUMTL *mtl)
{
    NUIVEC *span;
    int fast;
    if (mtl) {
        fast = mtl->attrib.lighting == FAST_LIGHTING && !mtl->fxid &&
               !mtl->uanmmode && !mtl->vanmmode;
        if (mtl->uanmmode || mtl->vanmmode || !NuCvtPntEna)
            NuCvtUvOn = 1;
        else
            NuCvtUvOn = 0;
        if (NuCvtPntEna)
            NuCvtPntOn = fast;
        else
            NuCvtPntOn = 0;
    } else {
        NuCvtUvOn = 1;
        NuCvtPntOn = 0;
    }
    NuCvtPntSpan.x = max->x - min->x;
    NuCvtPntSpan.y = max->y - min->y;
    NuCvtPntSpan.z = max->z - min->z;
    if (NuCvtPntSpan.x >= NuCvtMaxSpan || NuCvtPntSpan.y >= NuCvtMaxSpan ||
        NuCvtPntSpan.z >= NuCvtMaxSpan)
        NuCvtPntOn = 0;
    NuCvtPntMid.x = (max->x + min->x) * 0.5f;
    NuCvtPntMid.y = (max->y + min->y) * 0.5f;
    NuCvtPntMid.z = (max->z + min->z) * 0.5f;
    span = (NUIVEC *)&NuCvtPntSpan;
    span->x = (span->x & SPAN_EXP) + SPAN_BIAS;
    span->y = (span->y & SPAN_EXP) + SPAN_BIAS;
    span->z = (span->z & SPAN_EXP) + SPAN_BIAS;
}

/* Only split a geometry batch at a strip header. */
static inline int stripBatch(WORD *indices, int left, int limit)
{
    int n = 0, next = 0;
    while (next < left) {
        int length = *indices;
        next += 1 + length;
        indices += 1 + length;
        if (next > limit)
            break;
        n = next;
    }
    return n;
}

/* Measure the object, then build the non-skinned streams in a shared allocation. */
void NuPs2CreateRenderStream(NUGOBJ *obj)
{
    int refSize;
    void *buf;
    VARIPTR dst;
    NUCOLOURREF *start;
    NUGEOM *geom;
    int needed, size = 0, refs = 0;
    int n, left, bytes;
    WORD *indices;

    needed = 0;
    geom = obj->geom;
    info_pktsizecnt = 0;
    info_pktcnt = 0;
    NuCvtCalcFastPoint(&obj->min, &obj->max, NULL);
    for (; geom; geom = geom->next) {
        if (!geom->skin && !geom->vtxskininfo)
            needed = 1;
        if (NuCvtPntEna)
            NuCvtCalcFastPoint(&obj->min, &obj->max, geom->mtl);
        if (geom->prim) {
            switch (geom->prim->type) {
            case NUPT_NDXTRI:
                indices = geom->prim->vid;
                for (left = geom->prim->cnt; left > 0; left -= GEOM_BATCH) {
                    n = MIN(left, GEOM_BATCH);
                    size += NuCvtSizeDmaTriCFromIdx(indices, n, geom->mtl, &refSize);
                    refs += refSize;
                    indices += n;
                }
                break;
            case NUPT_NDXTRISTRIP:
                indices = geom->prim->vid;
                for (left = geom->prim->cnt; left > 0; left -= n) {
                    n = stripBatch(indices, left, GEOM_BATCH);
                    size += NuCvtSizeDmaTriStripCFromIdx(indices, n, geom->mtl, &refSize);
                    refs += refSize;
                    indices += n;
                }
                break;
            default:
                NuErrorProlog(SOURCE, 2728)("Unsupported prim type");
            }
        }
        size += sizeof(sceDmaTag);
    }
    if (needed) {
        buf = NuMemAllocFn(size + refs, SOURCE, 2745);
        dst.voidptr = buf;
        if (nugscn_generate_packetinfo) {
            info_pktdata = NuMemAllocFn(info_pktsizecnt * 2 * sizeof(int), SOURCE, 2749);
            info_pktbuff.voidptr = buf;
        }
        info_pktsizecnt = 0;
        if (nugscn_generate_colourref) {
            start = (NUCOLOURREF *)((unsigned char *)buf + size);
            obj->colourref = start;
            beginRefs(start);
        }
        for (geom = obj->geom; geom; geom = geom->next) {
            if (geom->skin || geom->vtxskininfo)
                continue;
            geom->dmastream = dst.voidptr;
            info_pktbuff = dst;
            if (geom->prim) {
                switch (geom->prim->type) {
                case NUPT_NDXTRI:
                    indices = geom->prim->vid;
                    for (left = geom->prim->cnt; left > 0; left -= GEOM_BATCH) {
                        n = MIN(left, GEOM_BATCH);
                        bytes = NuCvtSizeDmaTriCFromIdx(indices, n, geom->mtl, NULL);
                        memset(dst.voidptr, 0, bytes);
                        NuCvtDmaTriCFromIdx(&dst, geom->vtxptr, 0, NULL, indices, n, geom->mtl);
                        indices += n;
                    }
                    break;
                case NUPT_NDXTRISTRIP:
                    indices = geom->prim->vid;
                    for (left = geom->prim->cnt; left > 0; left -= n) {
                        n = stripBatch(indices, left, GEOM_BATCH);
                        bytes = NuCvtSizeDmaTriStripCFromIdx(indices, n, geom->mtl, NULL);
                        memset(dst.voidptr, 0, bytes);
                        NuCvtDmaTriStripCFromIdx(&dst, geom->vtxptr, 0, NULL, indices, n, geom->mtl);
                        indices += n;
                    }
                    break;
                default:
                    NuErrorProlog(SOURCE, 2814)("Unsupported prim type");
                }
            }
            dst.voidptr = vpDmaTag_Ret(dst.voidptr);
            geom->dma_len = dst.u8 - (unsigned char *)geom->dmastream;
        }
        if (nugscn_generate_colourref) {
            obj->colourref_size = (unsigned char *)endRefs() - (unsigned char *)start;
        }
        NuCvtPntOn = 0;
    }
}

/* Release the stream shared by the object's geometry chain. */
void NuPs2DestroyRenderStream(NUGOBJ *obj)
{
    if (obj->geom && obj->geom->dmastream)
        NuMemFreeFn(obj->geom->dmastream, SOURCE, 2863);
}

/* Free the packet statistics buffer. */
void NuCvtDestroyPacketInfo(void)
{
    if (info_pktdata)
        NuMemFreeFn(info_pktdata, SOURCE, 2869);
}

/* Correct RGB in place, preserving alpha. */
void GammaCorrect(unsigned char *rgb)
{
    correctRGB(rgb);
}

/* Build the 8-bit power curve normalized at white. */
unsigned char *GenerateGammaTable(float gamma)
{
    float scale = GAMMA_MAX / pow(GAMMA_MAX, gamma);
    int i;
    for (i = 0; i <= GAMMA_MAX; i++)
        gamma_table[i] = scale * pow((float)i, gamma);
    return gamma_table;
}

/* Set the byte adjustment applied to new colour runs. */
void NuCvtGeoSetColourRefOffset(int offset)
{
    colourref_offset = offset;
}

/* Relocate a terminated chain of colour references. */
void NuCvtGeoFixup(NUCOLOURREF *ref, unsigned char *base)
{
    while (ref->count) {
        ref->addr = (unsigned int *)(base + (unsigned int)ref->addr);
        ref = NEXT_REF(ref);
    }
}

/* Enable colour-reference output to the supplied buffer. */
void NuCvtGeoBeginColourRef(NUCOLOURREF *start)
{
    beginRefs(start);
}

/* Terminate the chain and return its end. */
NUCOLOURREF *NuCvtGeoEndColourRef(void)
{
    return endRefs();
}

/* Measure the packet for screen-aligned faces. */
int NuCvtSizeDmaFaceOn(NUFACEON *faces, int count, int flags, int *colourSize)
{
    int refs = REF_HEADER, i, n;
    int bytes = sizeof(sceDmaTag);
    while (count) {
        n = MIN(count, FACE_ON_COUNT);
        bytes += 40;
        for (i = 0; i < n; i++)
            bytes += sizeof(NUVEC);
        bytes += sizeof(int);
        for (i = 0; i < n; i++)
            bytes += 2 * sizeof(float);
        bytes += sizeof(int);
        refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
        for (i = 0; i < n; i++)
            bytes += sizeof(NUCOLOUR32);
        bytes += 2 * sizeof(int);
        count -= n;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

/* Measure the packet for Y-axis aligned faces. */
int NuCvtSizeDmaFaceY(NUFACEON *faces, int count, int flags, int *colourSize)
{
    int refs = REF_HEADER, i, n;
    int bytes = sizeof(sceDmaTag) + 20;
    while (count) {
        n = MIN(count, FACE_Y_COUNT);
        bytes += 40;
        for (i = 0; i < n; i++)
            bytes += sizeof(NUVEC);
        bytes += sizeof(int);
        for (i = 0; i < n; i++)
            bytes += 2 * sizeof(float);
        bytes += sizeof(int);
        refs += REF_HEADER + n * sizeof(refhdr->cols[0]);
        for (i = 0; i < n; i++)
            bytes += sizeof(NUCOLOUR32);
        bytes += 2 * sizeof(int);
        count -= n;
    }
    bytes = NU_ALIGN16(bytes);
    if (colourSize)
        *colourSize = refs;
    return bytes;
}

/* Set the maximum extent for compressed points. */
void NuCvtSetMaxSpan(float span)
{
    NuCvtMaxSpan = span;
    if (span <= 0.0f)
        NuCvtPntEna = 0;
    else
        NuCvtPntEna = 1;
}

/* Start a run at the given output address. */
static void NuCvtGeoAddColourRef(unsigned int *address)
{
    beginRun(address);
}

/* Return the difference between the two float bit patterns. */
int NuCvtSpanValue(float a, float b)
{
    NuFloatBits x, y;
    x.f = a;
    y.f = b;
    return x.bits - y.bits;
}
