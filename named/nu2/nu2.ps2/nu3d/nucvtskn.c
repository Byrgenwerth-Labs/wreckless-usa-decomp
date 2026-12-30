#include "nu3d.h"
#define SOURCE NU_FILE3D("nucvtskn")
#define WEIGHT_INDEX_MASK 7
#define EDGE_COUNT_UNSET 0x7fffffff
#define SKIN_HEAD_MARK 7
#define SKIN_REF_MARK 8
#define SKIN_BODY_MARK 6
#define SKIN_GIF_TRIANGLE 0x3002400000008003UL
#define SKIN_GIF_REGS 0x512
#define GIF_EOP 0x8000

static int allocid = 0;
static int prevvidlimit = 100, callcnt = 0;
VARIPTR skinbuffer_free = {0};
int packet_unique[SKIN_POINTS] = {0};
static unsigned char *skinbuffer_base, *tmp_skinbuffer_base, *tmp_skinbuffer_free;
static unsigned int skinbuffer_size, tmp_skinbuffer_size;
static NuSkinPrim *primdefs, *primdefs_sorted;
static int stats[SKIN_MATRICES];
static int pktcnt, pkttot, pktdupes, prevvidcnt;
static float pktweights[SKIN_POINTS][SKIN_MATRICES];
static int pktwcnts[SKIN_POINTS], pktvid[SKIN_POINTS], pktvrtix[SKIN_POINTS];
static NuSkinPrim *pktprim[SKIN_POINTS];
static int ptcache[3], pktvtxcolour, pktcolourshift;
static VARIPTR pktgt, pkthdr, pktupaddr;
static int tritot, stritot, totaldupes, totalpts, maxweightspervtx;
static VARIPTR stripptr;
static NuSkinPrim *stripprimdefs;

/* Allocate and clear the skin packet arena. */
void InitSkinning(int size)
{
    unsigned char *buffer = NuMemAllocFn(size, SOURCE, 84);
    skinbuffer_base = buffer;
    skinbuffer_free.u8 = buffer;
    skinbuffer_size = size;
    memset(skinbuffer_base, 0, size);
}

/* Link the first unmatched edge common to two triangles, in either direction. */
static int ShareEdge(NuSkinPrim *prims, int first, int second)
{
    static int ei[3][2] = {{0, 1}, {1, 2}, {2, 0}};
    int i, j;
    NuSkinPrim *a = &prims[first], *b = &prims[second];
    for (i = 0; i < 3; i++) {
        if (a->edge[i] == -1) {
            for (j = 0; j < 3; j++) {
                if (b->edge[j] == -1) {
                    if (a->vid[ei[i][0]] == b->vid[ei[j][0]] &&
                        a->vid[ei[i][1]] == b->vid[ei[j][1]]) {
                        a->edge[i] = second;
                        b->edge[j] = first;
                        return 1;
                    }
                    if (a->vid[ei[i][0]] == b->vid[ei[j][1]] &&
                        a->vid[ei[i][1]] == b->vid[ei[j][0]]) {
                        a->edge[i] = second;
                        b->edge[j] = first;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Emit one or two unpack commands for the active matrix weights. */
static void *WriteWeights(VARIPTR p, int address, int count, float *weights)
{
    int i;
    switch (count) {
    case 0: break;
    case 1:
        *p.u32++ = VIF_UNPACK(VIF_S_32, 1, VIF_TOP | address);
        for (i = 0; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 2:
        *p.u32++ = VIF_UNPACK(VIF_V2_32, 1, VIF_TOP | address);
        for (i = 0; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 3:
        *p.u32++ = VIF_UNPACK(VIF_V3_32, 1, VIF_TOP | address);
        for (i = 0; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 4:
        *p.u32++ = VIF_UNPACK(VIF_V4_32, 1, VIF_TOP | address);
        for (i = 0; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 5:
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP | address);
        for (i = 0; i < 4; i++)
            *p.f32++ = weights[i];
        *p.u32++ = VIF_UNPACK(VIF_S_32, 1, VIF_TOP | (address + 1));
        for (i = 4; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 6:
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP | address);
        for (i = 0; i < 4; i++)
            *p.f32++ = weights[i];
        *p.u32++ = VIF_UNPACK(VIF_V2_32, 1, VIF_TOP | (address + 1));
        for (i = 4; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 7:
        *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP | address);
        for (i = 0; i < 4; i++)
            *p.f32++ = weights[i];
        *p.u32++ = VIF_UNPACK(VIF_V3_32, 1, VIF_TOP | (address + 1));
        for (i = 4; i < count; i++)
            *p.f32++ = weights[i];
        break;
    case 8:
        *p.u32++ = VIF_UNPACK(VIF_V4_32, 2, VIF_TOP | address);
        for (i = 0; i < SKIN_MATRICES; i++)
            *p.f32++ = weights[i];
        break;
    }
    return p.voidptr;
}

/* Look for a previous occurrence in the packet and count a hit. */
static inline int previousVertex(int vid)
{
    int i;
    if (prevvidcnt < prevvidlimit && pkttot) {
        for (i = 0; i < pkttot; i++) {
            if (pktvid[i] == vid) {
                prevvidcnt++;
                pktdupes++;
                return i;
            }
        }
    }
    return -1;
}

/* Locate a vertex after the three header vectors in VU memory. */
static inline int pointAddress(int index)
{
    return (pktvtxcolour ? index * 5 : index * 4) + 3;
}

/* Finish the current unpack run, reclaiming the unused command if it is empty. */
static inline void *finishPoints(void *end)
{
    if (pktcnt) {
        int address = pointAddress(*pktupaddr.u32) | VIF_TOP;
        *pktupaddr.u32 = pktvtxcolour
            ? (address | ((pktcnt * 3) << 16) | VIF_V4_32)
            : (address | ((pktcnt * 2) << 16) | VIF_V4_32);
    } else {
        end = pktupaddr.voidptr;
    }
    return end;
}

/* Pack a vertex, its tagged weights and the strip draw flag. A repeated point
 * can instead refer to an earlier vertex in the same VU packet. */
static void *AddPointDataToPacket(VARIPTR p, NuSkinPrim *prims, int triangle, int point, int skip)
{
    float weights[SKIN_MATRICES];
    int matrices[SKIN_MATRICES];
    int slot, i, j, count, id, colour;
    float first, second, temp;
    NuSkinWeight tagged;
    void *start = p.voidptr;
    if ((unsigned int)point >= 3)
        NuErrorProlog(SOURCE, 337)("point idx out of range");
    ptcache[2] = ptcache[1];
    ptcache[1] = ptcache[0];
    ptcache[0] = prims[triangle].vid[point];
    count = 0;
    for (slot = 0; slot < SKIN_MATRICES; slot++) {
        if (prims[triangle].mtx[slot] != -1) {
            tagged.weight = prims[triangle].weights[point][slot];
            if (tagged.weight != 0.0f) {
                tagged.bytes[0] &= ~WEIGHT_INDEX_MASK;
                tagged.bytes[0] |= slot;
                weights[count] = tagged.weight;
                matrices[count++] = prims[triangle].mtx[slot];
            }
        }
    }
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            /* Both magnitude reads use j in this build. */
            first = NuFabs(weights[j]);
            second = NuFabs(weights[j]);
            if (first > second || (first == second && matrices[j] > matrices[i])) {
                temp = weights[j];
                weights[j] = weights[i];
                weights[i] = temp;
                id = matrices[j];
                matrices[j] = matrices[i];
                matrices[i] = id;
            }
        }
    }

    pktvid[pkttot] = prims[triangle].vid[point];
    pktvrtix[pkttot] = point;
    pktprim[pkttot] = &prims[triangle];
    *p.f32++ = prims[triangle].vtx[point].pnt.x;
    *p.f32++ = prims[triangle].vtx[point].pnt.y;
    *p.f32++ = prims[triangle].vtx[point].pnt.z;
    p.f32[0] = prims[triangle].vtx[point].nrm.x;
    p.f32[1] = prims[triangle].vtx[point].tc[0];
    p.f32[2] = prims[triangle].vtx[point].tc[1];
    p.f32[3] = prims[triangle].vtx[point].nrm.y;
    p.f32[4] = prims[triangle].vtx[point].nrm.z;
    p.u8[0] = previousVertex(prims[triangle].vid[point]) + 1;
    if (p.u8[0])
        count = 0;
    else
        packet_unique[pkttot] = prims[triangle].vid[point];
    p.u8[12] = MAX(count - 4, 0);
    p.u8[8] = MIN(count, 4);
    p.u8[4] = 0;
    p.u8[16] = skip != 0;
    p.f32 += 5;
    if (pktvtxcolour) {
        colour = prims[triangle].vtx[point].diffuse;
        *p.f32++ = (colour & 255) >> pktcolourshift;
        *p.f32++ = ((colour >> 8) & 255) >> pktcolourshift;
        *p.f32++ = ((colour >> 16) & 255) >> pktcolourshift;
        *p.f32++ = (colour >> 24) & 255;
    }
    pktweights[pkttot][0] = weights[0];
    pktweights[pkttot][1] = weights[1];
    pktweights[pkttot][2] = weights[2];
    pktweights[pkttot][3] = weights[3];
    pktweights[pkttot][4] = weights[4];
    pktweights[pkttot][5] = weights[5];
    pktweights[pkttot][6] = weights[6];
    pktweights[pkttot][7] = weights[7];
    pktwcnts[pkttot] = count;
    if (!count) {
        int address;
        p.voidptr = finishPoints(start);
        address = (pktvtxcolour ? pkttot * 5 : pkttot * 4) + 3;
        *p.u32++ = VIF_UNPACK(VIF_S_16, 2, VIF_TOP | address);
        *p.u16++ = previousVertex(prims[triangle].vid[point]) + 1;
        *p.u16++ = skip != 0;
        pktupaddr = p;
        *p.u32++ = ++pkttot;
        pktcnt = 0;
    } else {
        pkttot++;
        pktcnt++;
    }
    return p.voidptr;
}

/* Emit nonzero blend offsets for unique vertices, dropping empty blend commands. */
static void *GenModData(VARIPTR p, NUGEOM *geom, int *resume, int stride)
{
    VARIPTR start;
    unsigned int *unpack;
    NUVEC *offset;
    int any = 0, i, j, vid, count;
    if (geom->blendgeom && geom->vtxptr) {
        *p.u32++ = VIF_CYCLE(1, 1);
        *p.u32++ = VIF_FLUSHA;
        for (i = 0; i < geom->blendgeom->nblends; i++) {
            start = p;
            *p.u32++ = VIF_UNPACK(VIF_V4_8, 1, SKIN_BLEND_BASE);
            *p.u8++ = 0;
            *p.u8++ = 0;
            *p.u8++ = 0;
            *p.u8++ = 0;
            unpack = p.u32++;
            count = 0;
            offset = geom->blendgeom->blend_offsets[i];
            if (offset) {
                for (j = 0; j < SKIN_POINTS; j++) {
                    vid = packet_unique[j];
                    if (vid >= 0 && (offset[vid].x || offset[vid].y || offset[vid].z)) {
                        *p.f32++ = offset[vid].x;
                        *p.f32++ = offset[vid].y;
                        *p.f32++ = offset[vid].z;
                        *p.u32++ = j * stride + 3;
                        count++;
                        NuDebugMsgProlog(SOURCE, 605)("offset (%d) %f %f %f", vid,
                            offset[vid].x, offset[vid].y, offset[vid].z);
                    }
                }
            }
            any |= count;
            if (count) {
                *unpack = (count << 16) | (VIF_V4_32 | (SKIN_BLEND_BASE + 1));
                NuDebugMsgProlog(SOURCE, 615)("VTX Blending - ix: %d cnt:%d", i, count);
                start.u8[4] = i;
                start.u8[5] = count + SKIN_BLEND_BASE + 2;
                *p.u32++ = VIF_MSCAL(SKIN_BLEND);
                *p.u32++ = VIF_MSCNT;
            } else {
                p = start;
            }
        }
        if (any)
            *resume = 0;
    }
    return p.voidptr;
}

/* Patch the packet counts, write weights and blend data, then start skinning. */
static void *EndSkinPacket(void *dst, NUGEOM *geom, int resume)
{
    VARIPTR p;
    int i, address;
    p.voidptr = dst;
    if (pkttot) {
        p.voidptr = finishPoints(p.voidptr);
        *pkthdr.u16 = pktvtxcolour ? pkttot * 5 : pkttot * 4;
        *pktgt.u16 = pkttot | GIF_EOP;
        *p.u32++ = VIF_CYCLE(1, 1);
        address = pktvtxcolour ? 6 : 5;
        for (i = 0; i < pkttot; i++) {
            p.voidptr = WriteWeights(p, address, pktwcnts[i], pktweights[i]);
            maxweightspervtx = MAX(maxweightspervtx, pktwcnts[i]);
            if (pktvtxcolour)
                address += 5;
            else
                address += 4;
        }
        p.voidptr = GenModData(p, geom, &resume, pktvtxcolour ? 5 : 4);
        if (resume)
            *p.u32++ = VIF_MSCNT;
        else
            *p.u32++ = VIF_MSCAL(SKIN_DRAW);
        totaldupes += pktdupes;
        totalpts += pkttot;
    }
    pkttot = 0;
    return p.voidptr;
}

/* Count neighbouring triangles still available for strip construction. */
static inline int openEdges(int tri, int base, int *used)
{
    int i, count = 0;
    for (i = 0; i < 3; i++) {
        int next = stripprimdefs[tri].edge[i];
        if (next != -1 && used[next - base] <= 1)
            count++;
    }
    return count;
}

/* Return the triangle if it contains both cached strip vertices, or -1. */
static inline int matchCachedEdge(int tri)
{
    int i, j;
    for (i = 0; i < 3; i++) {
        if (stripprimdefs[tri].vid[i] == ptcache[0]) {
            for (j = 0; j < 3; j++) {
                if (stripprimdefs[tri].vid[j] == ptcache[1])
                    return tri;
            }
        }
    }
    return -1;
}

/* Pick a well-connected second triangle, then follow the two cached vertices. */
static int FindStripNext(int tri, int base, int count, int length, int *used)
{
    int i, next, edges, best = -1, most = 0;
    if (length == 1) {
        for (i = 0; i < 3; i++) {
            next = stripprimdefs[tri].edge[i];
            if (next != -1 && !used[next - base]) {
                edges = openEdges(next, base, used);
                if (edges && edges > most) {
                    best = next;
                    most = edges;
                }
            }
        }
        return best;
    }
    next = -1;
    for (i = 0; i < count; i++) {
        if (i != tri - base && used[i] <= 0) {
            next = matchCachedEdge(i + base);
            if (next != -1)
                break;
        }
    }
    return next;
}

/* Find the corner of the first triangle outside the common edge. */
static inline int uniqueCorner(int first, int next)
{
    int i, j, found;
    for (i = 0; i < 3; i++) {
        found = 0;
        for (j = 0; j < 3; j++) {
            if (stripprimdefs[first].vid[i] == stripprimdefs[next].vid[j]) {
                found = 1;
                break;
            }
        }
        if (!found)
            return i;
    }
    return -1;
}

/* Seed a strip when necessary and append its new corner. */
static void AddStripTri(int tri, int prev, int length)
{
    int first, second, third, i, unused;
    if (length == 1) {
        first = uniqueCorner(prev, tri);
        switch (first) {
        default: first = 0;
        case 0: second = 1; third = 2; break;
        case 1: second = 0; third = 2; break;
        case 2: second = 0; third = 1; break;
        }
        stripptr.voidptr = AddPointDataToPacket(stripptr, stripprimdefs, prev, first, 1);
        stripptr.voidptr = AddPointDataToPacket(stripptr, stripprimdefs, prev, second, 1);
        stripptr.voidptr = AddPointDataToPacket(stripptr, stripprimdefs, prev, third, 0);
    }
    unused = -1;
    for (i = 0; i < 3; i++) {
        if (stripprimdefs[tri].vid[i] != ptcache[0] && stripprimdefs[tri].vid[i] != ptcache[1]) {
            if (unused != -1)
                NuErrorProlog(SOURCE, 789)("more than one unused");
            unused = i;
        }
    }
    if (unused == -1)
        NuErrorProlog(SOURCE, 794)("errm, all are used");
    stripptr.voidptr = AddPointDataToPacket(stripptr, stripprimdefs, tri, unused, 0);
}

/* Build strips starting with triangles having the fewest available edges. */
static void *GenStrips(NuSkinPrim *prims, void *dst, int base, int count, int *used, int colour, int shift)
{
    int *first;
    int best, edges, i, fewest, tri, next, length;
    stripprimdefs = prims;
    stripptr.voidptr = dst;
    callcnt++;
    for (;;) {
        ptcache[0] = ptcache[1] = ptcache[2] = -1;
        best = -1;
        fewest = EDGE_COUNT_UNSET;
        for (i = 0; i < count; i++) {
            if (!used[i]) {
                edges = openEdges(i + base, base, used);
                if (edges && edges < fewest) {
                    best = i + base;
                    fewest = edges;
                }
            }
        }
        if (best < 0)
            return stripptr.voidptr;
        tri = best;
        length = 1;
        first = &used[tri - base];
        *first = length;
        while ((next = FindStripNext(tri, base, count, length, used)) != -1) {
            AddStripTri(next, tri, length++);
            tri = next;
            used[next - base] = length;
        }
        *first = length;
        stritot += length;
    }
}

/* Begin a skin VU packet with its GIF tag, header and initial unpack placeholder. */
static inline void *StartSkinPacket(void *dst, int colour, int shift)
{
    NuGif tag;
    VARIPTR p;
    p.voidptr = dst;
    tag.halves[0] = SKIN_GIF_TRIANGLE;
    tag.halves[1] = SKIN_GIF_REGS;
    pktvtxcolour = colour;
    pktcolourshift = shift;
    pkttot = 0;
    pktdupes = 0;
    prevvidcnt = 0;
    *p.u32++ = VIF_UNPACK_V4_32(1, VIF_TOP | SKIN_GIF_BASE);
    pktgt = p;
    /* The tag follows one VIF word and only has word alignment. */
    NU_WRITE_TAG(p, tag);
    *p.u32++ = VIF_UNPACK(VIF_V4_16, 1, VIF_TOP + 2);
    pkthdr = p;
    *p.u16++ = 0;
    *p.u16++ = 1;
    *p.u16++ = 0;
    *p.u16++ = 0;
    if (pktvtxcolour)
        *p.u32++ = VIF_CYCLE(3, 5);
    else
        *p.u32++ = VIF_CYCLE(2, 4);
    memset(packet_unique, -1, sizeof(packet_unique));
    pktupaddr = p;
    *p.u32++ = pkttot;
    pktcnt = 0;
    return p.voidptr;
}

/* Lay out matrix references and calls before the groups of skin packets. */
static void *NuPs2CreateSkinDma(VARIPTR *buffer, NUGEOM *geom, NuSkinPrim *prims, int count)
{
    int used[SKIN_TRIS];
    unsigned char *start;
    int group = -1, matrices = 0, groups = 0;
    int base, left, points, i, j, edges, singles;
    int colour = geom->mtl->attrib.colour, shift = geom->mtl->tid != 0;
    VARIPTR head, data;
    int resume;

    for (base = 0; base < count; base++) {
        if (prims[base].group != group) {
            groups++;
            group = prims[base].group;
            matrices += prims[base].nummtx;
        }
    }
    start = buffer->u8;
    head.u8 = start;
    data.dmatag = head.dmatag + groups + matrices + groups + 1;
    base = 0;
    resume = 0;
    while (base < count) {
        group = prims[base].group;
        head.voidptr = vpDmaTag_CntEx(head.voidptr, VIF_CYCLE(1, 8), 0);
        head.dmatag[-1].mark = SKIN_HEAD_MARK;
        for (i = 0; i < prims[base].nummtx; i++) {
            if (i == 0) {
                head.voidptr = vpDmaTag_RefEx(head.voidptr,
                    (void *)(prims[base].mtx[0] * sizeof(NUMTX)), VIF_FLUSHE,
                    VIF_UNPACK_V4_32(4, SKIN_MATRIX_BASE));
                head.dmatag[-1].qwc = 4;
                head.dmatag[-1].mark = SKIN_REF_MARK;
            } else {
                head.voidptr = vpDmaTag_RefEx(head.voidptr,
                    (void *)(prims[base].mtx[i] * sizeof(NUMTX)), 0,
                    VIF_UNPACK_V4_32(4, SKIN_MATRIX_BASE + i));
                head.dmatag[-1].qwc = 4;
                head.dmatag[-1].mark = SKIN_REF_MARK;
            }
        }
        head.voidptr = vpDmaTag_Call(head.voidptr, (void *)(data.u8 - start));
        left = 0;
        for (i = base; i < count && prims[i].group == group; i++)
            left++;
        data.voidptr = vpDmaTag_RetEx(data.voidptr, VIF_CYCLE(1, 1), 0);
        data.dmatag[-1].mark = SKIN_BODY_MARK;
        while (left) {
            points = MIN(left, SKIN_TRIS);
            left -= points;
            points *= 3;
            for (i = 0; i < points; i += 3) {
                NuSkinPrim *prim = &prims[base+i/3];
                prim->edge[0] = -1;
                prim->edge[1] = -1;
                prim->edge[2] = -1;
            }
            edges = 0;
            memset(used, 0, sizeof(used));
            for (i = 0; i < points; i += 3)
                for (j = base + i/3 + 1; j < base + points/3; j++)
                    edges += ShareEdge(prims, base + i/3, j);
            data.voidptr = StartSkinPacket(data.voidptr, colour, shift);
            if (edges)
                data.voidptr = GenStrips(prims, data.voidptr, base, points/3, used, colour, shift);
            singles = 0;
            for (i = 0; i < points/3; i++)
                if (!used[i])
                    singles++;
            if (singles) {
                tritot += singles;
                for (i = 0; i < points; i += 3, base++) {
                    if (!used[i/3]) {
                        for (j = 0; j < 3; j++)
                            data.voidptr = AddPointDataToPacket(data, prims, base, j, j != 2);
                    }
                }
            } else {
                base += points/3;
            }
            data.voidptr = EndSkinPacket(data.voidptr, geom, resume);
            resume = 1;
        }
        data.voidptr = vpDmaTag_Close(data.voidptr);
    }
    vpDmaTag_Ret(head.voidptr);
    *buffer = data;
    return start;
}

/* Group primitives by shared matrix palettes and put weights in palette order. */
static int SortPrimdefs(NuSkinPrim *prims, int count)
{
    char present[256];
    NuSkinPrim temp;
    int i, j, k, m, next, group, diff, total;
    for (i = 0; i < count; i++) {
        for (j = i+1; j < count; j++) {
            if (prims[i].nummtx < prims[j].nummtx) {
                temp = prims[i];
                prims[i] = prims[j];
                prims[j] = temp;
            }
        }
    }
    next = 0;
    for (i = 0; i < count; i++) {
        if (prims[i].used)
            continue;
        group = next;
        prims[i].group = group;
        primdefs_sorted[next++] = prims[i];
        memset(present, 0, sizeof(present));
        for (j = 0; j < prims[i].nummtx; j++)
            present[prims[i].mtx[j]] = 1;
        for (j = i+1; j < count; j++) {
            int slot;
            if (prims[j].used || prims[j].nummtx > prims[i].nummtx)
                continue;
            diff = 0;
            for (slot = 0; slot < prims[j].nummtx; slot++)
                diff += abs(present[prims[j].mtx[slot]] - 1);
            if (diff)
                continue;
            prims[j].group = group;
            primdefs_sorted[next] = prims[j];
            prims[j].used = 1;
            for (k = 0; k < SKIN_MATRICES; k++) {
                primdefs_sorted[next].mtx[k] = -1;
                primdefs_sorted[next].weights[0][k] = 0;
                primdefs_sorted[next].weights[1][k] = 0;
                primdefs_sorted[next].weights[2][k] = 0;
            }
            for (k = 0; k < prims[i].nummtx; k++) {
                for (m = 0; m < prims[j].nummtx; m++) {
                    if (prims[i].mtx[k] == prims[j].mtx[m]) {
                        primdefs_sorted[next].weights[0][k] = prims[j].weights[0][m];
                        primdefs_sorted[next].weights[1][k] = prims[j].weights[1][m];
                        primdefs_sorted[next].weights[2][k] = prims[j].weights[2][m];
                        primdefs_sorted[next].mtx[k] = prims[i].mtx[k];
                    }
                }
            }
            next++;
        }
    }
    group = -1;
    for (i = 0, total = 0; i < next; i++) {
        if (primdefs_sorted[i].group != group) {
            group = primdefs_sorted[i].group;
            total += primdefs_sorted[i].nummtx;
        }
    }
    return total;
}

/* Find a matrix in the local palette or add it to the next free slot. */
static inline int addMatrix(NuSkinPrim *prim, int id)
{
    int i;
    for (i = 0; i < prim->nummtx; i++)
        if (prim->mtx[i] == id)
            return i;
    if (i >= SKIN_MATRICES) {
        NuDebugMsgProlog(SOURCE, 1355)("AddMtxToPrimDef:nummtx exceeded");
        return 0;
    }
    prim->mtx[i] = id;
    prim->nummtx++;
    return i;
}

/* Copy a corner or control vertex and collect the corner's skin weights. */
static void SetVtxSkinData(NuSkinPrim *prim, int point, NUVTX_TC1 *vertices, int id, NUGEOM *geom)
{
    NUSKIN *skin;
    int i, local, index;
    float *weights;
    prim->vtx[point] = vertices[id];
    prim->vid[point] = id;
    if (point < 3) {
        prim->edge[point] = -1;
        for (skin = geom->skin; skin; skin = skin->next) {
            local = id - skin->vtxoffset;
            if (local >= 0 && local < skin->vtxcnt) {
                weights = skin->weights + skin->mtxcnt * local;
                for (i = 0; i < skin->mtxcnt; i++) {
                    index = addMatrix(prim, skin->mtxid[i]);
                    prim->weights[point][index] = weights[i];
                }
                return;
            }
        }
        NuDebugMsgProlog(SOURCE, 1392)("Unable to determine vtx/skin relationship for vid %d", id);
    }
}


/* Adjust the subroutine targets up to the terminating DMA return. */
static inline void fixCalls(sceDmaTag *tag, int delta)
{
    for (;; tag++) {
        switch (tag->id) {
        case DMA_RET:
            return;
        case DMA_CALL:
            tag->next = (sceDmaTag *)((unsigned char *)tag->next + delta);
            break;
        }
    }
}

/* Unpack up to three joint influences from the indexed vertex. */
static inline void setJointData(NuSkinPrim *prim, int point, NUVTX_TC1 *vertices, int id, NUGEOM *geom)
{
    NUVTXSKININFO *skininfo;
    int i, index;
    prim->vtx[point] = vertices[id];
    prim->vid[point] = id;
    prim->edge[point] = -1;
    skininfo = geom->vtxskininfo;
    for (i = 0; i != 3 && skininfo[id].wts[i] != 0.0f; i++) {
        index = addMatrix(prim, skininfo[id].joint_ixs[i]);
        prim->weights[point][index] = skininfo[id].wts[i];
    }
}

/* Build skin packets for indexed triangles. */
void NuPs2CreateSkinNorm(NUGOBJ *obj)
{
    NUGEOM *geom;
    NuSkinPrim *prim;
    NUPRIM *list;
    NUVTX_TC1 *vertices;
    int i, count, total, matrices, peak, common;
    unsigned char *start = skinbuffer_free.u8;

    memset(stats, 0, sizeof(stats));
    matrices = 0;
    total = 0;
    totaldupes = 0;
    totalpts = 0;
    tritot = 0;
    stritot = 0;
    maxweightspervtx = 0;
    for (geom = obj->geom; geom; geom = geom->next) {
        if (!geom->skin && !geom->vtxskininfo)
            continue;
        prim = primdefs;
        list = geom->prim;
        vertices = geom->vtxptr;
        count = 0;
        for (i = 0; i < list->cnt; i += 3) {
            memset(prim, 0, sizeof(*prim));
            memset(prim->mtx, -1, sizeof(prim->mtx));
            if (geom->vtxskininfo) {
                setJointData(prim, 0, vertices, list->vid[i], geom);
                setJointData(prim, 1, vertices, list->vid[i+1], geom);
                setJointData(prim, 2, vertices, list->vid[i+2], geom);
            } else {
                SetVtxSkinData(prim, 0, vertices, list->vid[i], geom);
                SetVtxSkinData(prim, 1, vertices, list->vid[i+1], geom);
                SetVtxSkinData(prim, 2, vertices, list->vid[i+2], geom);
            }
            if (prim->vid[0] == prim->vid[1] || prim->vid[1] == prim->vid[2] ||
                prim->vid[0] == prim->vid[2]) {
                NuDebugMsgProlog(SOURCE, 1480)("Warning: collapsed polygon detected");
                prim--;
                count--;
            }
            prim->id = allocid++;
            stats[prim->nummtx]++;
            prim++;
            count++;
        }
        matrices += SortPrimdefs(primdefs, count);
        /* Guess: the same matrix statistics as the smooth paths, with the print disabled. */
        peak = common = 0;
        for (i = 0; i < SKIN_MATRICES; i++) {
            if (stats[i] && i > peak)
                peak = i;
            if (stats[i] >= stats[common])
                common = i;
        }
        geom->skindma = NuPs2CreateSkinDma(&skinbuffer_free, geom, primdefs_sorted, count);
        geom->dma_len = skinbuffer_free.u8 - (unsigned char *)geom->skindma;
        fixCalls(geom->skindma, (int)geom->skindma);
        total += count;
    }
    if (matrices) {
        NuDebugMsgProlog(SOURCE, 1517)("*Norm***************************************************");
        NuDebugMsgProlog(SOURCE, 1518)("total mtx for gobj %d total prims %d IDsize %d", matrices, total, 0);
        NuDebugMsgProlog(SOURCE, 1519)("Tris %d StripTris %d Pts %d Dupes %d Peak Weights %d Used %d bytes",
            tritot, stritot, totalpts, totaldupes, maxweightspervtx, skinbuffer_free.u8 - start);
        NuDebugMsgProlog(SOURCE, 1520)("********************************************************");
    }
    if (skinbuffer_free.u8 - skinbuffer_base > skinbuffer_size)
        NuDebugMsgProlog(SOURCE, 1523)("Warning - skin buffer has overflowed");
}

/* Build skin packets for the corner-only Bezier path. */
void NuPs2CreateSkinSmoothOld(NUGOBJ *obj)
{
    NUGEOM *geom;
    NuSkinPrim *prim;
    NUPRIM *list;
    NUVTX_TC1 *vertices;
    int i, total, matrices, peak, common;
    unsigned char *start = skinbuffer_free.u8;

    memset(stats, 0, sizeof(stats));
    matrices = 0;
    total = 0;
    totaldupes = 0;
    totalpts = 0;
    tritot = 0;
    stritot = 0;
    for (geom = obj->geom; geom; geom = geom->next) {
        int count;
        if (!geom->skin && !geom->vtxskininfo)
            continue;
        prim = primdefs;
        list = geom->prim;
        vertices = geom->vtxptr;
        count = 0;
        for (i = 0; i < list->cnt; count++, i += 6) {
            memset(prim, 0, sizeof(*prim));
            memset(prim->mtx, -1, sizeof(prim->mtx));
            if (geom->vtxskininfo) {
                setJointData(prim, 0, vertices, list->vid[i], geom);
                setJointData(prim, 1, vertices, list->vid[i+3], geom);
                setJointData(prim, 2, vertices, list->vid[i+5], geom);
            } else {
                SetVtxSkinData(prim, 0, vertices, list->vid[i], geom);
                SetVtxSkinData(prim, 1, vertices, list->vid[i+3], geom);
                SetVtxSkinData(prim, 2, vertices, list->vid[i+5], geom);
            }
            stats[prim->nummtx]++;
            prim++;
        }
        matrices += SortPrimdefs(primdefs, count);
        peak = common = 0;
        for (i = 0; i < SKIN_MATRICES; i++) {
            if (stats[i] && i > peak)
                peak = i;
            if (stats[i] >= stats[common])
                common = i;
        }
        NuDebugMsgProlog(SOURCE, 1601)("Peak mtx-poly %d most common mtx-poly %d", peak, common);
        geom->skindma = NuPs2CreateSkinDma(&skinbuffer_free, geom, primdefs_sorted, count);
        geom->dma_len = skinbuffer_free.u8 - (unsigned char *)geom->skindma;
        fixCalls(geom->skindma, (int)geom->skindma);
        total += count;
    }
    if (matrices) {
        NuDebugMsgProlog(SOURCE, 1612)("*Smooth Old*********************************************");
        NuDebugMsgProlog(SOURCE, 1613)("total mtx for gobj %d total prims %d IDsize %d", matrices, total, 0);
        NuDebugMsgProlog(SOURCE, 1614)("Tris %d StripTris %d Pts %d Dupes %d Used %d bytes",
            tritot, stritot, totalpts, totaldupes, skinbuffer_free.u8 - start);
        NuDebugMsgProlog(SOURCE, 1615)("********************************************************");
    }
    if (skinbuffer_free.u8 - skinbuffer_base > skinbuffer_size)
        NuDebugMsgProlog(SOURCE, 1618)("Warning - skin buffer has overflowed");
}

/* Build skin packets for Bezier triangles including control vertices. */
void NuPs2CreateSkinSmooth(NUGOBJ *obj)
{
    NUGEOM *geom;
    NuSkinPrim *prim;
    NUPRIM *list;
    NUVTX_TC1 *vertices;
    int i, count, total, matrices, peak, common;
    unsigned char *start = skinbuffer_free.u8;

    memset(stats, 0, sizeof(stats));
    matrices = 0;
    total = 0;
    totaldupes = 0;
    totalpts = 0;
    tritot = 0;
    stritot = 0;
    for (geom = obj->geom; geom; geom = geom->next) {
        if (!geom->skin && !geom->vtxskininfo)
            continue;
        prim = primdefs;
        list = geom->prim;
        vertices = geom->vtxptr;
        count = 0;
        for (i = 0; i < list->cnt; i += 6, count++) {
            memset(prim, 0, sizeof(*prim));
            memset(prim->mtx, -1, sizeof(prim->mtx));
            SetVtxSkinData(prim, 0, vertices, list->vid[i], geom);
            SetVtxSkinData(prim, 1, vertices, list->vid[i+3], geom);
            SetVtxSkinData(prim, 2, vertices, list->vid[i+5], geom);
            SetVtxSkinData(prim, 3, vertices, list->vid[i+1], geom);
            SetVtxSkinData(prim, 4, vertices, list->vid[i+2], geom);
            SetVtxSkinData(prim, 5, vertices, list->vid[i+4], geom);
            stats[prim->nummtx]++;
            prim++;
        }
        matrices += SortPrimdefs(primdefs, count);
        peak = common = 0;
        for (i = 0; i < SKIN_MATRICES; i++) {
            if (stats[i] && i > peak)
                peak = i;
            if (stats[i] >= stats[common])
                common = i;
        }
        NuDebugMsgProlog(SOURCE, 1684)("Peak mtx-poly %d most common mtx-poly %d", peak, common);
        geom->skindma = NuPs2CreateSkinDma(&skinbuffer_free, geom, primdefs_sorted, count);
        geom->dma_len = skinbuffer_free.u8 - (unsigned char *)geom->skindma;
        fixCalls(geom->skindma, (int)geom->skindma);
        total += count;
    }
    if (matrices) {
        NuDebugMsgProlog(SOURCE, 1695)("*Smooth*************************************************");
        NuDebugMsgProlog(SOURCE, 1696)("total mtx for gobj %d total prims %d IDsize %d", matrices, total, 0);
        NuDebugMsgProlog(SOURCE, 1697)("Tris %d StripTris %d Pts %d Dupes %d Used %d bytes",
            tritot, stritot, totalpts, totaldupes, skinbuffer_free.u8 - start);
        NuDebugMsgProlog(SOURCE, 1698)("********************************************************");
    }
    if (skinbuffer_free.u8 - skinbuffer_base > skinbuffer_size)
        NuDebugMsgProlog(SOURCE, 1701)("Warning - skin buffer has overflowed");
}

/* Use the stream work buffers to convert triangle or Bezier skin geometry. */
void NuPs2CreateSkin(NUGOBJ *obj)
{
    primdefs = NuStreamGetOutputBuffer(0);
    primdefs_sorted = NuStreamGetOutputBuffer(1);
    if (obj->geom) {
        if (obj->geom->prim->type == NUPT_NDXTRI)
            NuPs2CreateSkinNorm(obj);
        if (obj->geom->prim->type == NUPT_BEZTRI)
            NuPs2CreateSkinSmooth(obj);
    }
}

/* Free the per-geometry skin vectors and their shared index storage. */
void NuPs2DestroySkin(NUGOBJ *obj)
{
    NUGEOM *geom;
    for (geom = obj->geom; geom; geom = geom->next) {
        if (geom->skinv) {
            if (geom->skinv->pnts)
                NuMemFreeFn(geom->skinv->pnts, SOURCE, 1730);
            if (geom->skinv->nrms)
                NuMemFreeFn(geom->skinv->nrms, SOURCE, 1732);
            if (geom->skinv->pid)
                NuMemFreeFn(geom->skinv->pid, SOURCE, 1734);
            NuMemFreeFn(geom->skinv, SOURCE, 1736);
        }
    }
}

/* Release the skin arena. */
void CloseSkinning(void)
{
    if (skinbuffer_base)
        NuMemFreeFn(skinbuffer_base, SOURCE, 95);
    skinbuffer_base = NULL;
}

/* Rewind the arena for the next load. */
void ResetSkinning(void)
{
    skinbuffer_free.u8 = skinbuffer_base;
}

/* Install a temporary arena or restore the previous one. */
void NuPs2SetTempSkinBuffer(unsigned char *buffer, unsigned int size)
{
    if (buffer) {
        tmp_skinbuffer_base = skinbuffer_base;
        tmp_skinbuffer_free = skinbuffer_free.u8;
        tmp_skinbuffer_size = skinbuffer_size;
        skinbuffer_base = buffer;
        skinbuffer_free.u8 = buffer;
        skinbuffer_size = size;
    } else {
        skinbuffer_base = tmp_skinbuffer_base;
        skinbuffer_free.u8 = tmp_skinbuffer_free;
        skinbuffer_size = tmp_skinbuffer_size;
    }
}

/* Resolve offsets from the start of a skin instance. */
void NuCvtSknInstFix(sceDmaTag *tag)
{
    fixCalls(tag, (int)tag);
}

/* Replace absolute DMA call targets with instance-relative offsets. */
void NuCvtSknInstUnFix(sceDmaTag *tag)
{
    int base = (int)tag;
    for (;; tag++) {
        switch (tag->id) {
        case DMA_RET:
            return;
        case DMA_CALL:
            tag->next = (sceDmaTag *)((unsigned char *)tag->next - base);
            break;
        }
    }
}

/* Move all call targets by the displacement of a copied skin instance. */
void NuCvtSknInstRelocate(sceDmaTag *tag, int delta)
{
    fixCalls(tag, delta);
}

/* Find a previous packet vertex up to the reuse limit. */
int PrevPktIdx(int id)
{
    int i;
    if (prevvidcnt < prevvidlimit && pkttot) {
        for (i = 0; i < pkttot; i++) {
            if (pktvid[i] == id) {
                prevvidcnt++;
                pktdupes++;
                return i;
            }
        }
    }
    return -1;
}
