#include "terrain.h"

void *crashdata;
int PlatImpactId;
int curSphereter;
int curPickInst;
void *TerrPoly;
int platinrange;
void *ShadPoly;
void *EShadPoly;
void *ShadRoofPoly;
void *EShadRoofPoly;
NUVEC ShadNorm;
NUVEC EShadNorm;
float EShadY;
NUVEC ShadRoofNorm;
NUVEC EShadRoofNorm;
float ShadRoofY;
float EShadRoofY;
short castnum;
short ecastnum;
short castroofnum;
short ecastroofnum;
short shadhit;
short eshadhit;
short shadroofhit;
short eshadroofhit;
int terraincnt;
int TerrShapeAdjCnt;
TerrainData *CurTerr;
TerrainPickupData *PickupTerr;
int PlatCodeCallback;
TerPlatCallback PlatCallback[8];
int cntrots;
NUVEC WallSplList[128];
int WallSplCount;
TerInfo *TerI;

/* Loads a .ter terrain file into buffer, populates terrain items, wall splines and crash data,
 * and precomputes XZ bounding boxes for 16-segment wall spline chunks. */
int ReadTerrain(char *name, int startIndex, short **buffer, TerrainData *terr) {
    char filename[100];
    TerFilePrefix *prefix;
    TerFileHeader *hdr;
    TerWallSpline *spline;
    int i;
    int count;

    NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\terrain.c", 1078)("store adv (%d)", buffer);
    strcpy(filename, name);
    strcat(filename, ".ter");
    if (!NuFileLoadBuffer(filename, *buffer, 0x7fffffff)) {
        return -1;
    }

    prefix = (TerFilePrefix *)*buffer;
    hdr = (TerFileHeader *)(*buffer + prefix->hdrOffset);
    *buffer += 2;
    terr->wallSplines = NULL;
    crashdata = NULL;
    count = 0;
    terr->version = hdr->version;

    for (i = 0; i < hdr->count; i++) {
        switch (hdr->entries[i].type) {
        case 0:
        case 1: {
            TerItem *item = &terr->items[startIndex++];
            item->id = hdr->entries[i].id;
            item->type = hdr->entries[i].type;
            item->instId = hdr->entries[i].instId;
            item->data = *buffer;
            item->pos.x = hdr->entries[i].pos.x;
            item->pos.y = hdr->entries[i].pos.y;
            item->pos.z = hdr->entries[i].pos.z;
            item->flags = hdr->entries[i].flags;
            count++;
            break;
        }
        case 2: {
            TerWallSplineChunk *chunk = (TerWallSplineChunk *)*buffer;
            if (chunk->link.magic == 0x12345678) {
                void *prev = terr->wallSplines;
                chunk->spline.count--;
                terr->wallSplines = &chunk->spline;
                chunk->link.next = prev;
            }
            break;
        }
        case 3:
            crashdata = *buffer;
            break;
        case -1:
            break;
        }
        *buffer += hdr->entries[i].size;
    }

    spline = (TerWallSpline *)terr->wallSplines;
    while (spline != NULL) {
        for (i = 0; i < spline->count; i += 16) {
            if (spline->pts[i].y != 2147483648.0f) {
                if (i + 15 < spline->count) {
                    float minX = spline->pts[i].x;
                    float maxX = minX;
                    float minZ = spline->pts[i].z;
                    float maxZ = minZ;
                    int j;
                    for (j = i + 1; j <= i + 16; j++) {
                        if (spline->pts[j].x < minX) {
                            minX = spline->pts[j].x;
                        }
                        if (spline->pts[j].x > maxX) {
                            maxX = spline->pts[j].x;
                        }
                        if (spline->pts[j].z < minZ) {
                            minZ = spline->pts[j].z;
                        }
                        if (spline->pts[j].z > maxZ) {
                            maxZ = spline->pts[j].z;
                        }
                    }
                    spline->pts[i].y = minX;
                    spline->pts[i + 1].y = maxX;
                    spline->pts[i + 2].y = minZ;
                    spline->pts[i + 3].y = maxZ;
                } else {
                    spline->pts[i].y = 2147483648.0f;
                }
            }
        }
        spline = ((TerWallSpline **)spline)[-1];
    }

    return count;
}

/* Allocates and initializes the terrain runtime structure, loads the .ter file,
 * unpacks polygon flags and bounds, partitions static terrain into a 7x7 grid, and binds platforms. */
short *terraininit(int situation, short **buffer, int a, int b, char *name, NUGSCENE *scene, int flags) {
    short cell[2048];
    float itemMinX[2048];
    float itemMaxX[2048];
    float itemMinZ[2048];
    float itemMaxZ[2048];
    TerrainData *terr;
    TerItem *item;
    int i;
    int c;
    int oldBuffering;
    int platCount;
    int gridX;
    int gridZ;
    float minX;
    float maxX;
    float minY;
    float maxY;
    float minZ;
    float maxZ;
    float maxRadiusSqr;

    terr = (TerrainData *)*buffer;
    *buffer += sizeof(TerrainData) / 2;
    terr->items = (TerItem *)*buffer;
    *buffer += (2176 * sizeof(TerItem)) / 2;

    for (i = 0; i < 17; i++) {
        terr->unk814c[i].field18 = 0;
        terr->unk814c[i].field1c = 0;
    }

    memset(terr->items, 0, 2048 * sizeof(TerItem));

    item = terr->items;
    for (i = 0; i < 2048; i++, item++) {
        item->type = -1;
    }

    for (i = 256; i >= 0; i--) {
        terr->cells[i].count = 0;
    }

    for (i = 0; i < 180; i++) {
        terr->platforms[i].mtx = NULL;
        terr->platforms[i].callback = NULL;
        terr->platforms[i].field54 = 0;
        terr->platforms[i].field58 = 0;
        terr->platforms[i].field5c = 0;
        terr->platforms[i].field64 = 0;
        terr->platforms[i].field60 = 0;
    }

    for (i = 0; i < 4; i++) {
        terr->unk4cd0[i].field00 = 0;
        terr->unk4cd0[i].field0a = 0;
    }

    oldBuffering = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    terr->field4cac = 0;
    PlatImpactId = -1;
    curSphereter = 0;
    TerrPoly = NULL;
    platinrange = 0;
    platCount = 0;
    ShadPoly = NULL;
    terraincnt = 0;

    terr->numTerr = ReadTerrain(name, 0, buffer, terr);
    if (terr->numTerr < 0) {
        *buffer = (short *)terr;
        return NULL;
    }

    terr->minY = 0x7fffffff;
    item = terr->items;
    for (i = 0; i < 2048; i++, item++) {
        if (item->type == 0 || item->type == 1) {
            TerGroup *group = (TerGroup *)item->data;
            minX = 200000000.0f;
            maxX = -200000000.0f;
            minY = 200000000.0f;
            maxRadiusSqr = 0.0f;
            minZ = 200000000.0f;
            maxY = -200000000.0f;
            maxZ = -200000000.0f;

            while (group->id >= 0) {
                int polyCount = group->numPolys;
                group++;
                while (polyCount > 0) {
                    TerPoly *poly = (TerPoly *)group;
                    float distSqr;

                    if (poly->extra >= 0xf0) {
                        poly->flags3 |= (poly->extra - 239) << 2;
                        poly->extra = 0;
                    }
                    if (poly->surface == 0xff) {
                        poly->surface = poly->extra;
                        poly->extra = 0;
                        poly->flags2 |= 0x80;
                    } else if (poly->surface & 0x80) {
                        poly->surface &= 0x7f;
                        poly->flags2 |= 0x40;
                    }

                    if (terr->version == 0) {
                        poly->flags3 &= ~3;
                        if (poly->norm[0].y <= 0.707f) {
                            poly->flags3 |= 1;
                        }
                        if (poly->norm[1].y <= 0.707f) {
                            poly->flags3 |= 2;
                        }
                    }

                    if (poly->minX < minX) {
                        minX = poly->minX;
                    }
                    if (poly->minY < minY) {
                        minY = poly->minY;
                    }
                    if (poly->minZ < minZ) {
                        minZ = poly->minZ;
                    }
                    if (poly->maxX > maxX) {
                        maxX = poly->maxX;
                    }
                    if (poly->maxY > maxY) {
                        maxY = poly->maxY;
                    }
                    if (poly->maxZ > maxZ) {
                        maxZ = poly->maxZ;
                    }

                    if (poly->v[0].y + item->pos.y < terr->minY) {
                        terr->minY = (int)(poly->v[0].y + item->pos.y);
                    }
                    if (poly->v[1].y + item->pos.y < terr->minY) {
                        terr->minY = (int)(poly->v[1].y + item->pos.y);
                    }
                    if (poly->v[2].y + item->pos.y < terr->minY) {
                        terr->minY = (int)(poly->v[2].y + item->pos.y);
                    }
                    if (poly->v[3].y + item->pos.y < terr->minY) {
                        terr->minY = (int)(poly->v[3].y + item->pos.y);
                    }

                    distSqr = poly->v[0].x * poly->v[0].x + poly->v[0].y * poly->v[0].y + poly->v[0].z * poly->v[0].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[1].x * poly->v[1].x + poly->v[1].y * poly->v[1].y + poly->v[1].z * poly->v[1].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[2].x * poly->v[2].x + poly->v[2].y * poly->v[2].y + poly->v[2].z * poly->v[2].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[3].x * poly->v[3].x + poly->v[3].y * poly->v[3].y + poly->v[3].z * poly->v[3].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }

                    group = (TerGroup *)(poly + 1);
                    polyCount--;
                }
            }

            item->radiusSqr = maxRadiusSqr;
            if (item->type == 1) {
                item->min.x = minX;
                item->min.y = minY;
                item->min.z = minZ;
                item->max.x = maxX;
                item->max.y = maxY;
                item->max.z = maxZ;
            } else {
                item->min.x = minX + item->pos.x;
                item->min.y = minY + item->pos.y;
                item->min.z = minZ + item->pos.z;
                item->max.x = maxX + item->pos.x;
                item->max.y = maxY + item->pos.y;
                item->max.z = maxZ + item->pos.z;
            }
            terraincnt++;
        }
    }

    minX = 200000000.0f;
    maxX = -200000000.0f;
    minZ = 200000000.0f;
    maxZ = -200000000.0f;
    item = terr->items;
    for (i = 0; i < 2048; i++, item++) {
        if (item->type == 0 || item->type == 1) {
            TerGroup *group = (TerGroup *)item->data;
            while (group->id >= 0) {
                if (group->minX + item->pos.x < minX) {
                    minX = group->minX + item->pos.x;
                }
                if (group->maxX + item->pos.x > maxX) {
                    maxX = group->maxX + item->pos.x;
                }
                if (group->minZ + item->pos.z < minZ) {
                    minZ = group->minZ + item->pos.z;
                }
                if (group->maxZ + item->pos.z > maxZ) {
                    maxZ = group->maxZ + item->pos.z;
                }
                group = (TerGroup *)((TerPoly *)(group + 1) + group->numPolys);
            }
        }
    }

    terr->numGridEntries = 0;
    gridX = 7;
    gridZ = 7;
    item = terr->items;
    for (i = 0; i < 2048; i++, item++) {
        if (item->type == 0) {
            TerGroup *group = (TerGroup *)item->data;
            int gx;
            int gz;

            itemMinX[i] = 200000000.0f;
            itemMinZ[i] = 200000000.0f;
            itemMaxX[i] = -200000000.0f;
            itemMaxZ[i] = -200000000.0f;
            while (group->id >= 0) {
                if (group->minX + item->pos.x < itemMinX[i]) {
                    itemMinX[i] = group->minX + item->pos.x;
                }
                if (group->maxX + item->pos.x > itemMaxX[i]) {
                    itemMaxX[i] = group->maxX + item->pos.x;
                }
                if (group->minZ + item->pos.z < itemMinZ[i]) {
                    itemMinZ[i] = group->minZ + item->pos.z;
                }
                if (group->maxZ + item->pos.z > itemMaxZ[i]) {
                    itemMaxZ[i] = group->maxZ + item->pos.z;
                }
                group = (TerGroup *)((TerPoly *)(group + 1) + group->numPolys);
            }

            gz = (int)((itemMinZ[i] + itemMaxZ[i]) * 0.5f - minZ);
            gx = (int)((itemMinX[i] + itemMaxX[i]) * 0.5f - minX);
            gz = (int)((gz * gridZ) / (maxZ - minZ));
            gx = (int)((gx * gridX) / (maxX - minX));
            if (gz < 0) {
                gz = 0;
            }
            if (gz >= gridZ) {
                gz = gridZ - 1;
            }
            if (gx < 0) {
                gx = 0;
            }
            if (gx >= gridX) {
                gx = gridX - 1;
            }
            cell[i] = gx + gz * gridX;
        }
    }

    terr->numCells = 0;
    for (c = 0; c < gridX * gridZ; c++) {
        minZ = 200000000.0f;
        maxZ = -200000000.0f;
        minX = 200000000.0f;
        maxX = -200000000.0f;

        terr->cells[terr->numCells].start = terr->numGridEntries;
        item = terr->items;
        for (i = 0; i < 2048; i++, item++) {
            if (cell[i] == c && item->type == 0) {
                if (itemMinX[i] < minX) {
                    minX = itemMinX[i];
                }
                if (itemMinZ[i] < minZ) {
                    minZ = itemMinZ[i];
                }
                if (itemMaxX[i] > maxX) {
                    maxX = itemMaxX[i];
                }
                if (itemMaxZ[i] > maxZ) {
                    maxZ = itemMaxZ[i];
                }
                terr->cells[terr->numCells].count++;
                terr->gridIndices[terr->numGridEntries++] = i;
            }
        }
        if (terr->cells[terr->numCells].count != 0) {
            terr->cells[terr->numCells].minX = minX;
            terr->cells[terr->numCells].minZ = minZ;
            terr->cells[terr->numCells].maxX = maxX;
            terr->cells[terr->numCells].maxZ = maxZ;
            terr->numCells++;
        }
    }

    terr->cells[256].start = terr->numGridEntries;
    item = terr->items;
    for (i = 0; i < 2048; i++, item++) {
        if (item->type == 1) {
            terr->gridIndices[terr->numGridEntries++] = i;
            terr->cells[256].count++;
            if (platCount < 180) {
                int instId = item->instId;
                item->instId = platCount;
                if (instId < scene->numinstance) {
                    terr->platforms[item->instId].flag0 = item->flags & 1;
                    if (scene->instances[instId].anim != NULL) {
                        terr->platforms[item->instId].mtx = &scene->instances[instId].anim->mtx;
                    } else {
                        terr->platforms[item->instId].mtx = &scene->instances[instId].mtx;
                    }
                    terr->platforms[item->instId].instId = instId;
                    terr->platforms[item->instId].terrIdx = i;
                    terr->platforms[item->instId].instFlags = &scene->instances[instId].flags;
                    platCount++;
                } else {
                    item->type = -1;
                }
            } else {
                item->type = -1;
            }
        }
    }

    nufile_buffering_enabled = oldBuffering;
    TerrShapeAdjCnt = 0;
    return (short *)terr;
}

/* Loads a pickup .ter file into buffer, populates pickup terrain items and ID lookup table,
 * and links any wall splines or crash data. */
int ReadTerrainPickup(char *name, short **buffer, TerrainPickupData *pickup) {
    char filename[100];
    TerFilePrefix *prefix;
    TerFileHeader *hdr;
    int i;
    int count;

    strcpy(filename, name);
    strcat(filename, ".ter");
    NuFileLoadBuffer(filename, *buffer, 0x7fffffff);

    crashdata = NULL;
    prefix = (TerFilePrefix *)*buffer;
    hdr = (TerFileHeader *)(*buffer + prefix->hdrOffset);
    *buffer += 2;
    count = 0;

    for (i = 0; i < hdr->count; i++) {
        switch (hdr->entries[i].type) {
        case 0:
        case 1: {
            TerItem *item = &pickup->items[count];
            item->id = hdr->entries[i].id;
            if (item->id >= 0 && item->id < 128) {
                pickup->idMap[item->id] = count;
            }
            item->type = hdr->entries[i].type;
            item->instId = hdr->entries[i].instId;
            item->data = *buffer;
            item->pos.x = hdr->entries[i].pos.x;
            item->pos.y = hdr->entries[i].pos.y;
            item->pos.z = hdr->entries[i].pos.z;
            item->flags = hdr->entries[i].flags;
            count++;
            break;
        }
        case 2: {
            TerWallSplineChunk *chunk = (TerWallSplineChunk *)*buffer;
            if (chunk->link.magic == 0x12345678) {
                void *prev = pickup->wallSplines;
                chunk->spline.count--;
                pickup->wallSplines = &chunk->spline;
                chunk->link.next = prev;
            }
            break;
        }
        case 3:
            crashdata = *buffer;
            break;
        case -1:
            break;
        }
        *buffer += hdr->entries[i].size;
    }

    return count;
}

/* Allocates and initializes pickup terrain data, loads the pickup .ter file,
 * unpacks polygon bounds and surface flags, and registers PickupTerr. */
void terrainpickupinit(char *name, short **buffer) {
    TerrainPickupData *pickup;
    TerItem *item;
    int i;
    int oldBuffering;
    float minX;
    float maxX;
    float minY;
    float maxY;
    float minZ;
    float maxZ;
    float maxRadiusSqr;

    pickup = (TerrainPickupData *)*buffer;
    *buffer += sizeof(TerrainData) / 2;
    pickup->items = (TerItem *)*buffer;
    *buffer += (32 * sizeof(TerItem)) / 2;
    pickup->instItems = (TerItem *)*buffer;
    *buffer += (128 * sizeof(TerItem)) / 2;

    memset(pickup->items, 0, 32 * sizeof(TerItem));

    item = pickup->items;
    for (i = 0; i < 32; i++, item++) {
        item->type = -1;
    }

    for (i = 0; i < 32; i++) {
        pickup->platforms[i].mtx = NULL;
        pickup->platforms[i].field54 = 0.0f;
        pickup->platforms[i].field58 = 0.0f;
        pickup->platforms[i].field5c = 0.0f;
        pickup->platforms[i].field64 = 0.0f;
        pickup->platforms[i].field60 = 0.0f;
    }

    i = 128;
    while (i--) {
        pickup->idMap[i] = -1;
    }

    oldBuffering = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    PlatImpactId = -1;
    curPickInst = 0;
    curSphereter = 0;
    ShadPoly = NULL;
    platinrange = 0;
    TerrPoly = NULL;
    terraincnt = 0;

    pickup->numTerr = ReadTerrainPickup(name, buffer, pickup);

    item = pickup->items;
    for (i = 0; i < 32; i++, item++) {
        if (item->type == 0 || item->type == 1) {
            TerGroup *group = (TerGroup *)item->data;
            minY = 200000000.0f;
            maxY = -200000000.0f;
            minX = 200000000.0f;
            maxRadiusSqr = 0.0f;
            minZ = 200000000.0f;
            maxX = -200000000.0f;
            maxZ = -200000000.0f;

            while (group->id >= 0) {
                int polyCount = group->numPolys;
                TerPoly *poly = (TerPoly *)(group + 1);
                while (polyCount > 0) {
                    float distSqr;

                    if (poly->surface == 0xff) {
                        poly->surface = poly->extra;
                        poly->extra = 0;
                        poly->flags2 |= 0x80;
                    }

                    if (poly->minX < minX) {
                        minX = poly->minX;
                    }
                    if (poly->minY < minY) {
                        minY = poly->minY;
                    }
                    if (poly->minZ < minZ) {
                        minZ = poly->minZ;
                    }
                    if (poly->maxX > maxX) {
                        maxX = poly->maxX;
                    }
                    if (poly->maxY > maxY) {
                        maxY = poly->maxY;
                    }
                    if (poly->maxZ > maxZ) {
                        maxZ = poly->maxZ;
                    }

                    distSqr = poly->v[0].x * poly->v[0].x + poly->v[0].y * poly->v[0].y + poly->v[0].z * poly->v[0].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[1].x * poly->v[1].x + poly->v[1].y * poly->v[1].y + poly->v[1].z * poly->v[1].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[2].x * poly->v[2].x + poly->v[2].y * poly->v[2].y + poly->v[2].z * poly->v[2].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }
                    distSqr = poly->v[3].x * poly->v[3].x + poly->v[3].y * poly->v[3].y + poly->v[3].z * poly->v[3].z;
                    if (distSqr > maxRadiusSqr) {
                        maxRadiusSqr = distSqr;
                    }

                    poly++;
                    polyCount--;
                }
                group = (TerGroup *)poly;
            }

            item->max.z = maxZ;
            item->radiusSqr = maxRadiusSqr;
            item->min.x = minX;
            item->min.y = minY;
            item->min.z = minZ;
            item->max.x = maxX;
            item->max.y = maxY;
            terraincnt++;
            item->type = 0;
        }
    }

    for (i = 0; i < 32; i++) {
        pickup->items[i].instId = i;
        pickup->platforms[i].mtx = NULL;
    }

    nufile_buffering_enabled = oldBuffering;
    PickupTerr = pickup;
}

/* Removes queued dynamic platform instances, snapshots previous platform matrices,
 * and ticks down auxiliary terrain timers before scene animation updates. */
void TerrainPlatformOldUpdate(void) {
    int i;

    if (CurTerr == NULL) {
        return;
    }

    curPickInst = 0;
    for (i = 0; i < CurTerr->field4cac; i++) {
        DeletePlatinst(CurTerr->delPlatIds[i]);
    }
    CurTerr->field4cac = 0;
    curSphereter = 0;

    for (i = 0; i < 180; i++) {
        if (CurTerr->platforms[i].mtx != NULL) {
            CurTerr->platforms[i].oldMtx = *CurTerr->platforms[i].mtx;
        }
    }

    for (i = 0; i < 4; i++) {
        if (CurTerr->unk4cd0[i].field00 != 0) {
            if (CurTerr->unk4cd0[i].field08 > 0) {
                CurTerr->unk4cd0[i].field08--;
            }
            if (CurTerr->unk4cd0[i].field0a > 0) {
                CurTerr->unk4cd0[i].field0a--;
            }
        }
    }
}

/* Runs queued platform callbacks, updates camera-frustum bounds, steps platform bounce
 * physics, syncs platform positions from matrices, and builds the active platform list. */
void TerrainPlatformNewUpdate(void) {
    int i;
    short *gridPtr;
    float minX;
    float maxX;
    float minY;
    float maxY;
    float minZ;
    float maxZ;
    float val;

    if (CurTerr == NULL) {
        return;
    }

    for (i = 0; i < PlatCodeCallback; i++) {
        PlatCallback[i].func(PlatCallback[i].arg);
    }
    PlatCodeCallback = 0;
    cntrots = 0;

    minX = global_camera.mtx._00 * -1.5f + global_camera.mtx._20 * -1.5f;
    maxX = minX;
    minZ = global_camera.mtx._02 * -1.5f + global_camera.mtx._22 * -1.5f;
    maxZ = minZ;
    minY = -3.0f;
    maxY = 6.0f;

    val = global_camera.mtx._00 * -2.5f + global_camera.mtx._20 * 4.0f;
    if (val < minX) {
        minX = val;
    }
    if (val > maxX) {
        maxX = val;
    }
    val = global_camera.mtx._02 * -2.5f + global_camera.mtx._22 * 4.0f;
    if (val < minZ) {
        minZ = val;
    }
    if (val > maxZ) {
        maxZ = val;
    }

    val = global_camera.mtx._00 * 2.5f + global_camera.mtx._20 * 4.0f;
    if (val < minX) {
        minX = val;
    }
    if (val > maxX) {
        maxX = val;
    }
    val = global_camera.mtx._02 * 2.5f + global_camera.mtx._22 * 4.0f;
    if (val < minZ) {
        minZ = val;
    }
    if (val > maxZ) {
        maxZ = val;
    }

    val = global_camera.mtx._00 * 1.5f + global_camera.mtx._20 * -1.5f;
    if (val < minX) {
        minX = val;
    }
    if (val > maxX) {
        maxX = val;
    }
    val = global_camera.mtx._02 * 1.5f + global_camera.mtx._22 * -1.5f;
    if (val < minZ) {
        minZ = val;
    }
    if (val > maxZ) {
        maxZ = val;
    }

    minX += global_camera.mtx._30 - 1.0f;
    maxX += global_camera.mtx._30 + 1.0f;
    minY += global_camera.mtx._31 - 1.0f;
    maxY += global_camera.mtx._31 + 1.0f;
    minZ += global_camera.mtx._32 - 1.0f;
    maxZ += global_camera.mtx._32 + 1.0f;

    CurTerr->numActivePlats = 0;
    CurTerr->camMin.x = minX;
    CurTerr->camMin.y = minY;
    CurTerr->camMin.z = minZ;
    CurTerr->camMax.x = maxX;
    CurTerr->camMax.y = maxY;
    CurTerr->camMax.z = maxZ;

    gridPtr = &CurTerr->gridIndices[CurTerr->cells[256].start];
    for (i = 0; i < CurTerr->cells[256].count; i++, gridPtr++) {
        TerItem *item = &CurTerr->items[*gridPtr];

        if (CurTerr->platforms[item->instId].mtx != NULL) {
            if (CurTerr->platforms[item->instId].bounceCnt != 0) {
                if (CurTerr->platforms[item->instId].bounceCnt >= 125) {
                    CurTerr->platforms[item->instId].field5c +=
                        CurTerr->platforms[item->instId].field54 -
                        CurTerr->platforms[item->instId].field5c * CurTerr->platforms[item->instId].field64;
                } else {
                    CurTerr->platforms[item->instId].field5c +=
                        -CurTerr->platforms[item->instId].field5c * CurTerr->platforms[item->instId].field64;
                }
                CurTerr->platforms[item->instId].field5c +=
                    NuFabs(CurTerr->platforms[item->instId].field58) *
                        -CurTerr->platforms[item->instId].field58 *
                        CurTerr->platforms[item->instId].field60 * 0.5f -
                    CurTerr->platforms[item->instId].field58 * CurTerr->platforms[item->instId].field60;
                CurTerr->platforms[item->instId].field58 += CurTerr->platforms[item->instId].field5c;
                CurTerr->platforms[item->instId].bounceCnt--;
                CurTerr->platforms[item->instId].mtx->_31 += CurTerr->platforms[item->instId].field58;
            }
            item->pos.x = CurTerr->platforms[item->instId].mtx->_30;
            item->pos.y = CurTerr->platforms[item->instId].mtx->_31;
            item->pos.z = CurTerr->platforms[item->instId].mtx->_32;
        }

        if (CurTerr->platforms[item->instId].flag1) {
            CurTerr->platforms[item->instId].bounceCnt = 128;
        }
        CurTerr->platforms[item->instId].flag1 = 0;
        CurTerr->platforms[item->instId].callback = NULL;

        if (CurTerr->platforms[item->instId].flag0) {
            if (!(item->pos.x - item->radiusSqr > maxX ||
                  item->pos.x + item->radiusSqr < minX ||
                  item->pos.x - item->radiusSqr > maxZ ||
                  item->pos.z + item->radiusSqr < minZ)) {
                if (CurTerr->numActivePlats < 72) {
                    CurTerr->activePlats[CurTerr->numActivePlats++] = *gridPtr;
                }
            }
        } else {
            if (!(item->pos.x + item->min.x > maxX ||
                  item->pos.x + item->max.x < minX ||
                  item->pos.x + item->min.z > maxZ ||
                  item->pos.z + item->max.z < minZ)) {
                if (CurTerr->numActivePlats < 72) {
                    CurTerr->activePlats[CurTerr->numActivePlats++] = *gridPtr;
                }
            }
        }
    }
}

/* Debug-draws a terrain polygon (triangle or quad) and its two surface normals
 * at the world position of CurTerr->items[itemIdx]. */
void TerrDraw(TerPoly *poly, short itemIdx) {
    char r;
    char g;
    int i;

    r = itemIdx & ~0xf;
    g = (itemIdx & 0xf) << 4;

    if (65535.0f < poly->norm[1].y) {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + poly->v[0].x,
                CurTerr->items[itemIdx].pos.y + poly->v[0].y,
                CurTerr->items[itemIdx].pos.z + poly->v[0].z,
                CurTerr->items[itemIdx].pos.x + poly->v[1].x + (float)i * (poly->v[2].x - poly->v[1].x),
                CurTerr->items[itemIdx].pos.y + poly->v[1].y + (float)i * (poly->v[2].y - poly->v[1].y),
                CurTerr->items[itemIdx].pos.z + poly->v[1].z + (float)i * (poly->v[2].z - poly->v[1].z),
                (g << 8) + r + 0x400000);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + poly->v[1].x,
                CurTerr->items[itemIdx].pos.y + poly->v[1].y,
                CurTerr->items[itemIdx].pos.z + poly->v[1].z,
                CurTerr->items[itemIdx].pos.x + poly->v[0].x + (float)i * (poly->v[2].x - poly->v[0].x),
                CurTerr->items[itemIdx].pos.y + poly->v[0].y + (float)i * (poly->v[2].y - poly->v[0].y),
                CurTerr->items[itemIdx].pos.z + poly->v[0].z + (float)i * (poly->v[2].z - poly->v[0].z),
                (g << 8) + r + 0x400000);
        }
    } else {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + poly->v[0].x + (float)i * (poly->v[1].x - poly->v[0].x),
                CurTerr->items[itemIdx].pos.y + poly->v[0].y + (float)i * (poly->v[1].y - poly->v[0].y),
                CurTerr->items[itemIdx].pos.z + poly->v[0].z + (float)i * (poly->v[1].z - poly->v[0].z),
                CurTerr->items[itemIdx].pos.x + poly->v[2].x + (float)i * (poly->v[3].x - poly->v[2].x),
                CurTerr->items[itemIdx].pos.y + poly->v[2].y + (float)i * (poly->v[3].y - poly->v[2].y),
                CurTerr->items[itemIdx].pos.z + poly->v[2].z + (float)i * (poly->v[3].z - poly->v[2].z),
                (g << 8) + r);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + poly->v[0].x + (float)i * (poly->v[2].x - poly->v[0].x),
                CurTerr->items[itemIdx].pos.y + poly->v[0].y + (float)i * (poly->v[2].y - poly->v[0].y),
                CurTerr->items[itemIdx].pos.z + poly->v[0].z + (float)i * (poly->v[2].z - poly->v[0].z),
                CurTerr->items[itemIdx].pos.x + poly->v[1].x + (float)i * (poly->v[3].x - poly->v[1].x),
                CurTerr->items[itemIdx].pos.y + poly->v[1].y + (float)i * (poly->v[3].y - poly->v[1].y),
                CurTerr->items[itemIdx].pos.z + poly->v[1].z + (float)i * (poly->v[3].z - poly->v[1].z),
                (g << 8) + r);
        }
    }

    NuRndrLine3dDbg(
        CurTerr->items[itemIdx].pos.x + poly->v[0].x,
        CurTerr->items[itemIdx].pos.y + poly->v[0].y,
        CurTerr->items[itemIdx].pos.z + poly->v[0].z,
        CurTerr->items[itemIdx].pos.x + poly->v[0].x + poly->norm[0].x,
        CurTerr->items[itemIdx].pos.y + poly->v[0].y + poly->norm[0].y,
        CurTerr->items[itemIdx].pos.z + poly->v[0].z + poly->norm[0].z,
        0xff);
    NuRndrLine3dDbg(
        CurTerr->items[itemIdx].pos.x + poly->v[3].x,
        CurTerr->items[itemIdx].pos.y + poly->v[3].y,
        CurTerr->items[itemIdx].pos.z + poly->v[3].z,
        CurTerr->items[itemIdx].pos.x + poly->v[3].x + poly->norm[1].x,
        CurTerr->items[itemIdx].pos.y + poly->v[3].y + poly->norm[1].y,
        CurTerr->items[itemIdx].pos.z + poly->v[3].z + poly->norm[1].z,
        0xff);
}

/* Debug-draws a terrain polygon (triangle or quad) offset by pos. */
void TerrDrawSitu(TerPoly *poly, NUVEC *pos) {
    char r;
    char g;
    int i;

    r = 0x80;
    g = 0x80;

    if (poly->norm[1].y > 65535.0f) {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                pos->x + poly->v[0].x,
                pos->y + poly->v[0].y,
                pos->z + poly->v[0].z,
                pos->x + poly->v[1].x + (float)i * (poly->v[2].x - poly->v[1].x),
                pos->y + poly->v[1].y + (float)i * (poly->v[2].y - poly->v[1].y),
                pos->z + poly->v[1].z + (float)i * (poly->v[2].z - poly->v[1].z),
                (g << 8) + r + 0x400000);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                pos->x + poly->v[1].x,
                pos->y + poly->v[1].y,
                pos->z + poly->v[1].z,
                pos->x + poly->v[0].x + (float)i * (poly->v[2].x - poly->v[0].x),
                pos->y + poly->v[0].y + (float)i * (poly->v[2].y - poly->v[0].y),
                pos->z + poly->v[0].z + (float)i * (poly->v[2].z - poly->v[0].z),
                (g << 8) + r + 0x400000);
        }
    } else {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                pos->x + poly->v[0].x + (float)i * (poly->v[1].x - poly->v[0].x),
                pos->y + poly->v[0].y + (float)i * (poly->v[1].y - poly->v[0].y),
                pos->z + poly->v[0].z + (float)i * (poly->v[1].z - poly->v[0].z),
                pos->x + poly->v[2].x + (float)i * (poly->v[3].x - poly->v[2].x),
                pos->y + poly->v[2].y + (float)i * (poly->v[3].y - poly->v[2].y),
                pos->z + poly->v[2].z + (float)i * (poly->v[3].z - poly->v[2].z),
                (g << 8) + r);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                pos->x + poly->v[0].x + (float)i * (poly->v[2].x - poly->v[0].x),
                pos->y + poly->v[0].y + (float)i * (poly->v[2].y - poly->v[0].y),
                pos->z + poly->v[0].z + (float)i * (poly->v[2].z - poly->v[0].z),
                pos->x + poly->v[1].x + (float)i * (poly->v[3].x - poly->v[1].x),
                pos->y + poly->v[1].y + (float)i * (poly->v[3].y - poly->v[1].y),
                pos->z + poly->v[1].z + (float)i * (poly->v[3].z - poly->v[1].z),
                (g << 8) + r);
        }
    }
}

/* Debug-draws a platform terrain polygon (triangle or quad) and its primary normal,
 * rotating vertices by the platform matrix when enabled and colouring by surface flags. */
void TerrDrawPlat(TerPoly *poly, short itemIdx) {
    NUVEC4 v[4];
    NUVEC4 norm;
    char r;
    char g;
    int col;
    int i;

    r = itemIdx & ~0xf;
    g = (itemIdx & 0xf) << 4;

    if (CurTerr->platforms[CurTerr->items[itemIdx].instId].instFlags != NULL &&
        !CurTerr->platforms[CurTerr->items[itemIdx].instId].instFlags->visible) {
        return;
    }

    v[0].x = poly->v[0].x;
    v[0].y = poly->v[0].y;
    v[0].z = poly->v[0].z;
    v[0].w = 0.0f;

    v[1].x = poly->v[1].x;
    v[1].y = poly->v[1].y;
    v[1].z = poly->v[1].z;
    v[1].w = 0.0f;

    v[2].x = poly->v[2].x;
    v[2].y = poly->v[2].y;
    v[2].z = poly->v[2].z;
    v[2].w = 0.0f;

    v[3].x = poly->v[3].x;
    v[3].y = poly->v[3].y;
    v[3].z = poly->v[3].z;
    v[3].w = 0.0f;

    norm.x = poly->norm[0].x * 0.2f;
    norm.y = poly->norm[0].y * 0.2f;
    norm.z = poly->norm[0].z * 0.2f;
    norm.w = 0.0f;

    if (poly->flags2 & 0x80) {
        col = 0xffff;
    } else if (poly->extra != 0) {
        poly->flags3 = 0x6f;
        col = 0xff;
    } else {
        col = 0xff0000;
    }

    if (CurTerr->platforms[CurTerr->items[itemIdx].instId].flag0) {
        NuVec4MtxTransformVU0(&v[0], &v[0], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&v[1], &v[1], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&v[2], &v[2], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&v[3], &v[3], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&norm, &norm, CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
    }

    if (poly->norm[1].y > 65535.0f) {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x,
                CurTerr->items[itemIdx].pos.y + v[0].y,
                CurTerr->items[itemIdx].pos.z + v[0].z,
                CurTerr->items[itemIdx].pos.x + v[1].x + (float)i * (v[2].x - v[1].x),
                CurTerr->items[itemIdx].pos.y + v[1].y + (float)i * (v[2].y - v[1].y),
                CurTerr->items[itemIdx].pos.z + v[1].z + (float)i * (v[2].z - v[1].z),
                col);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[1].x,
                CurTerr->items[itemIdx].pos.y + v[1].y,
                CurTerr->items[itemIdx].pos.z + v[1].z,
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[2].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[2].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[2].z - v[0].z),
                col);
        }
    } else {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[1].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[1].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[1].z - v[0].z),
                CurTerr->items[itemIdx].pos.x + v[2].x + (float)i * (v[3].x - v[2].x),
                CurTerr->items[itemIdx].pos.y + v[2].y + (float)i * (v[3].y - v[2].y),
                CurTerr->items[itemIdx].pos.z + v[2].z + (float)i * (v[3].z - v[2].z),
                col);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[2].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[2].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[2].z - v[0].z),
                CurTerr->items[itemIdx].pos.x + v[1].x + (float)i * (v[3].x - v[1].x),
                CurTerr->items[itemIdx].pos.y + v[1].y + (float)i * (v[3].y - v[1].y),
                CurTerr->items[itemIdx].pos.z + v[1].z + (float)i * (v[3].z - v[1].z),
                col);
        }
    }

    NuRndrLine3dDbg(
        CurTerr->items[itemIdx].pos.x + v[0].x,
        CurTerr->items[itemIdx].pos.y + v[0].y,
        CurTerr->items[itemIdx].pos.z + v[0].z,
        CurTerr->items[itemIdx].pos.x + v[0].x + norm.x,
        CurTerr->items[itemIdx].pos.y + v[0].y + norm.y,
        CurTerr->items[itemIdx].pos.z + v[0].z + norm.z,
        (g << 8) + r);
}

/* Debug-draws a platform terrain polygon and its normals using a specified colour. */
void TerrDrawPlatCol(TerPoly *poly, short itemIdx, int col) {
    NUVEC4 v[4];
    NUVEC4 norm[2];
    int i;

    if (CurTerr->platforms[CurTerr->items[itemIdx].instId].instFlags != NULL &&
        !CurTerr->platforms[CurTerr->items[itemIdx].instId].instFlags->visible) {
        return;
    }

    v[0].x = poly->v[0].x;
    v[0].y = poly->v[0].y;
    v[0].z = poly->v[0].z;
    v[0].w = 0.0f;

    v[1].x = poly->v[1].x;
    v[1].y = poly->v[1].y;
    v[1].z = poly->v[1].z;
    v[1].w = 0.0f;

    v[2].x = poly->v[2].x;
    v[2].y = poly->v[2].y;
    v[2].z = poly->v[2].z;
    v[2].w = 0.0f;

    norm[0].x = poly->norm[0].x * 0.2f;
    norm[0].y = poly->norm[0].y * 0.2f;
    norm[0].z = poly->norm[0].z * 0.2f;
    norm[0].w = 0.0f;

    if (CurTerr->platforms[CurTerr->items[itemIdx].instId].flag0) {
        NuVec4MtxTransformVU0(&v[0], &v[0], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&v[1], &v[1], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&v[2], &v[2], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
        NuVec4MtxTransformVU0(&norm[0], &norm[0], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);
    }

    if (poly->norm[1].y > 65535.0f) {
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x,
                CurTerr->items[itemIdx].pos.y + v[0].y,
                CurTerr->items[itemIdx].pos.z + v[0].z,
                CurTerr->items[itemIdx].pos.x + v[1].x + (float)i * (v[2].x - v[1].x),
                CurTerr->items[itemIdx].pos.y + v[1].y + (float)i * (v[2].y - v[1].y),
                CurTerr->items[itemIdx].pos.z + v[1].z + (float)i * (v[2].z - v[1].z),
                col);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[1].x,
                CurTerr->items[itemIdx].pos.y + v[1].y,
                CurTerr->items[itemIdx].pos.z + v[1].z,
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[2].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[2].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[2].z - v[0].z),
                col);
        }
    } else {
        v[3].x = poly->v[3].x;
        v[3].y = poly->v[3].y;
        v[3].z = poly->v[3].z;
        v[3].w = 0.0f;
        NuVec4MtxTransformVU0(&v[3], &v[3], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);

        norm[1].x = poly->norm[1].x * 0.2f;
        norm[1].y = poly->norm[1].y * 0.2f;
        norm[1].z = poly->norm[1].z * 0.2f;
        norm[1].w = 0.0f;
        NuVec4MtxTransformVU0(&norm[0], &norm[0], CurTerr->platforms[CurTerr->items[itemIdx].instId].mtx);

        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[1].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[1].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[1].z - v[0].z),
                CurTerr->items[itemIdx].pos.x + v[2].x + (float)i * (v[3].x - v[2].x),
                CurTerr->items[itemIdx].pos.y + v[2].y + (float)i * (v[3].y - v[2].y),
                CurTerr->items[itemIdx].pos.z + v[2].z + (float)i * (v[3].z - v[2].z),
                col);
        }
        for (i = 0; i < 2; i++) {
            NuRndrLine3dDbg(
                CurTerr->items[itemIdx].pos.x + v[0].x + (float)i * (v[2].x - v[0].x),
                CurTerr->items[itemIdx].pos.y + v[0].y + (float)i * (v[2].y - v[0].y),
                CurTerr->items[itemIdx].pos.z + v[0].z + (float)i * (v[2].z - v[0].z),
                CurTerr->items[itemIdx].pos.x + v[1].x + (float)i * (v[3].x - v[1].x),
                CurTerr->items[itemIdx].pos.y + v[1].y + (float)i * (v[3].y - v[1].y),
                CurTerr->items[itemIdx].pos.z + v[1].z + (float)i * (v[3].z - v[1].z),
                col);
        }
        NuRndrLine3dDbg(
            CurTerr->items[itemIdx].pos.x + v[3].x,
            CurTerr->items[itemIdx].pos.y + v[3].y,
            CurTerr->items[itemIdx].pos.z + v[3].z,
            CurTerr->items[itemIdx].pos.x + v[3].x + norm[1].x,
            CurTerr->items[itemIdx].pos.y + v[3].y + norm[1].y,
            CurTerr->items[itemIdx].pos.z + v[3].z + norm[1].z,
            0xff);
    }

    NuRndrLine3dDbg(
        CurTerr->items[itemIdx].pos.x + v[0].x,
        CurTerr->items[itemIdx].pos.y + v[0].y,
        CurTerr->items[itemIdx].pos.z + v[0].z,
        CurTerr->items[itemIdx].pos.x + v[0].x + norm[0].x,
        CurTerr->items[itemIdx].pos.y + v[0].y + norm[0].y,
        CurTerr->items[itemIdx].pos.z + v[0].z + norm[0].z,
        0xff);
}

/* Debug-draws a wireframe ellipsoid resting at pos with horizontal radius and vertical scale yScale. */
void SphereDraw(NUVEC *pos, float radius, float yScale) {
    int i;
    int ang;
    float r0;
    float r1;
    float y0;
    float y1;

    for (i = 0; i < 8; i++) {
        if (i < 4) {
            r0 = SIN16(i * 0x1000) * radius;
        } else {
            r0 = SIN16((8 - i) * 0x1000) * radius;
        }
        if (i < 3) {
            r1 = SIN16((i + 1) * 0x1000) * radius;
        } else {
            r1 = SIN16((7 - i) * 0x1000) * radius;
        }

        y0 = NuFsqrt(radius * radius - r0 * r0) * yScale;
        y1 = NuFsqrt(radius * radius - r1 * r1) * yScale;

        if (i > 4) {
            y0 = -y0;
        }
        if (i > 3) {
            y1 = -y1;
        }

        y0 += pos->y + radius * yScale;
        y1 += pos->y + radius * yScale;

        for (ang = 0; ang <= 0xffff; ang += 0x800) {
            NuRndrLine3dDbg(
                pos->x + COS16(ang) * r0,
                y0,
                pos->z + SIN16(ang) * r0,
                pos->x + COS16(ang) * r1,
                y1,
                pos->z + SIN16(ang) * r1,
                0x400000);
            NuRndrLine3dDbg(
                pos->x + COS16(ang) * r0,
                y0,
                pos->z + SIN16(ang) * r0,
                pos->x + COS16(ang + 0x800) * r0,
                y0,
                pos->z + SIN16(ang + 0x800) * r0,
                0x400000);
        }
    }
}

/* Debug-draws the collected wall spline segments in WallSplList at height y. */
void DrawWallSpline(float y) {
    NUVEC end;
    NUVEC start;
    int i;

    if (WallSplCount == 0) {
        return;
    }

    for (i = 0; i < WallSplCount; i += 2) {
        start.x = WallSplList[i].x;
        start.z = WallSplList[i].z;
        if (i == WallSplCount) {
            end.x = start.x;
            end.z = start.z;
        } else {
            end.x = WallSplList[i + 1].x;
            end.z = WallSplList[i + 1].z;
        }
        NuRndrLine3dDbg(start.x, y, start.z, end.x, y, end.z, 0x80808080);
    }
}

/* Computes yaw/pitch angles (TerI->rotY, TerI->rotX) and length (TerI->moveLen) for TerI->move. */
void DerotateMovementVector(void) {
    TerI->rotY = NuAtan2DA(TerI->move.x, TerI->move.z);
    TerI->rotX = NuAtan2DA(-TerI->move.y, NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z));
    TerI->moveLen = NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.y * TerI->move.y + TerI->move.z * TerI->move.z);
}

/* Rotates src by TerI->rotX around X and TerI->rotY around Y into dst. */
void RotateVec(NUVEC *src, NUVEC *dst) {
    float z;

    z = src->y * SIN16(TerI->rotX) + src->z * COS16(TerI->rotX);
    dst->y = src->y * COS16(TerI->rotX) - src->z * SIN16(TerI->rotX);
    dst->z = z * COS16(TerI->rotY) - src->x * SIN16(TerI->rotY);
    dst->x = z * SIN16(TerI->rotY) + src->x * COS16(TerI->rotY);
}

/* Rotates the vertices of poly by TerI->rotX and TerI->rotY into TerI->rotV. */
void RotateTerrain(TerPoly *poly) {
    float sinX;
    float cosX;
    float sinY;
    float cosY;
    float z;

    sinX = SIN16(TerI->rotX);
    cosX = COS16(TerI->rotX);
    sinY = SIN16(TerI->rotY);
    cosY = COS16(TerI->rotY);

    TerI->rotV[0].y = poly->v[0].y * cosX - poly->v[0].z * sinX;
    z = poly->v[0].y * sinX + poly->v[0].z * cosX;
    TerI->rotV[0].z = z * cosY - poly->v[0].x * sinY;
    TerI->rotV[0].x = z * sinY + poly->v[0].x * cosY;

    TerI->rotV[1].y = poly->v[1].y * cosX - poly->v[1].z * sinX;
    z = poly->v[1].y * sinX + poly->v[1].z * cosX;
    TerI->rotV[1].z = z * cosY - poly->v[1].x * sinY;
    TerI->rotV[1].x = z * sinY + poly->v[1].x * cosY;

    TerI->rotV[2].y = poly->v[2].y * cosX - poly->v[2].z * sinX;
    z = poly->v[2].y * sinX + poly->v[2].z * cosX;
    TerI->rotV[2].z = z * cosY - poly->v[2].x * sinY;
    TerI->rotV[2].x = z * sinY + poly->v[2].x * cosY;

    if (poly->norm[1].y < 65536.0f) {
        TerI->rotV[3].y = poly->v[3].y * cosX - poly->v[3].z * sinX;
        z = poly->v[3].y * sinX + poly->v[3].z * cosX;
        TerI->rotV[3].z = z * cosY - poly->v[3].x * sinY;
        TerI->rotV[3].x = z * sinY + poly->v[3].x * cosY;
    }
}

/* Translates poly vertices relative to TerI->relPos and rotates them by -TerI->rotY then -TerI->rotX
 * into TerI->rotV, recording pre- and post-rotation squared distances (debug arrays, guess). */
void DeRotateTerrain(TerPoly *poly) {
    float distBefore[4];
    float distAfter[4];
    float sinX;
    float cosX;
    float sinY;
    float cosY;
    float z;

    sinX = SIN16(-TerI->rotX);
    cosX = COS16(-TerI->rotX);
    sinY = SIN16(-TerI->rotY);
    cosY = COS16(-TerI->rotY);

    distBefore[0] = (poly->v[0].x - TerI->relPos.x) * (poly->v[0].x - TerI->relPos.x) +
                    (poly->v[0].y - TerI->relPos.y) * (poly->v[0].y - TerI->relPos.y) +
                    (poly->v[0].z - TerI->relPos.z) * (poly->v[0].z - TerI->relPos.z);
    distBefore[1] = (poly->v[1].x - TerI->relPos.x) * (poly->v[1].x - TerI->relPos.x) +
                    (poly->v[1].y - TerI->relPos.y) * (poly->v[1].y - TerI->relPos.y) +
                    (poly->v[1].z - TerI->relPos.z) * (poly->v[1].z - TerI->relPos.z);
    distBefore[2] = (poly->v[2].x - TerI->relPos.x) * (poly->v[2].x - TerI->relPos.x) +
                    (poly->v[2].y - TerI->relPos.y) * (poly->v[2].y - TerI->relPos.y) +
                    (poly->v[2].z - TerI->relPos.z) * (poly->v[2].z - TerI->relPos.z);
    distBefore[3] = (poly->v[3].x - TerI->relPos.x) * (poly->v[3].x - TerI->relPos.x) +
                    (poly->v[3].y - TerI->relPos.y) * (poly->v[3].y - TerI->relPos.y) +
                    (poly->v[3].z - TerI->relPos.z) * (poly->v[3].z - TerI->relPos.z);

    z = (poly->v[0].z - TerI->relPos.z) * cosY - (poly->v[0].x - TerI->relPos.x) * sinY;
    TerI->rotV[0].x = (poly->v[0].z - TerI->relPos.z) * sinY + (poly->v[0].x - TerI->relPos.x) * cosY;
    TerI->rotV[0].y = (poly->v[0].y - TerI->relPos.y) * cosX - z * sinX;
    TerI->rotV[0].z = (poly->v[0].y - TerI->relPos.y) * sinX + z * cosX;

    z = (poly->v[1].z - TerI->relPos.z) * cosY - (poly->v[1].x - TerI->relPos.x) * sinY;
    TerI->rotV[1].x = (poly->v[1].z - TerI->relPos.z) * sinY + (poly->v[1].x - TerI->relPos.x) * cosY;
    TerI->rotV[1].y = (poly->v[1].y - TerI->relPos.y) * cosX - z * sinX;
    TerI->rotV[1].z = (poly->v[1].y - TerI->relPos.y) * sinX + z * cosX;

    z = (poly->v[2].z - TerI->relPos.z) * cosY - (poly->v[2].x - TerI->relPos.x) * sinY;
    TerI->rotV[2].x = (poly->v[2].z - TerI->relPos.z) * sinY + (poly->v[2].x - TerI->relPos.x) * cosY;
    TerI->rotV[2].y = (poly->v[2].y - TerI->relPos.y) * cosX - z * sinX;
    TerI->rotV[2].z = (poly->v[2].y - TerI->relPos.y) * sinX + z * cosX;

    if (poly->norm[1].y < 65536.0f) {
        z = (poly->v[3].z - TerI->relPos.z) * cosY - (poly->v[3].x - TerI->relPos.x) * sinY;
        TerI->rotV[3].x = (poly->v[3].z - TerI->relPos.z) * sinY + (poly->v[3].x - TerI->relPos.x) * cosY;
        TerI->rotV[3].y = (poly->v[3].y - TerI->relPos.y) * cosX - z * sinX;
        TerI->rotV[3].z = (poly->v[3].y - TerI->relPos.y) * sinX + z * cosX;
    }

    distAfter[0] = TerI->rotV[0].x * TerI->rotV[0].x + TerI->rotV[0].y * TerI->rotV[0].y + TerI->rotV[0].z * TerI->rotV[0].z;
    distAfter[1] = TerI->rotV[1].x * TerI->rotV[1].x + TerI->rotV[1].y * TerI->rotV[1].y + TerI->rotV[1].z * TerI->rotV[1].z;
    distAfter[2] = TerI->rotV[2].x * TerI->rotV[2].x + TerI->rotV[2].y * TerI->rotV[2].y + TerI->rotV[2].z * TerI->rotV[2].z;
    distAfter[3] = TerI->rotV[3].x * TerI->rotV[3].x + TerI->rotV[3].y * TerI->rotV[3].y + TerI->rotV[3].z * TerI->rotV[3].z;
}

/* Translates pt relative to TerI->pos (offsetting Y by TerI->yOffset) and rotates it in place
 * by -TerI->rotY around Y then -TerI->rotX around X. */
void DeRotatePoint(NUVEC *pt) {
    float sinX;
    float cosX;
    float sinY;
    float cosY;
    float z;

    sinX = SIN16(-TerI->rotX);
    cosX = COS16(-TerI->rotX);
    sinY = SIN16(-TerI->rotY);
    cosY = COS16(-TerI->rotY);

    z = (pt->z - TerI->pos.z) * cosY - (pt->x - TerI->pos.x) * sinY;
    pt->x = (pt->z - TerI->pos.z) * sinY + (pt->x - TerI->pos.x) * cosY;
    pt->z = (pt->y + TerI->yOffset - TerI->pos.y) * sinX + z * cosX;
    pt->y = (pt->y + TerI->yOffset - TerI->pos.y) * cosX - z * sinX;
}

/* Returns 1 if 2D point (px, py) lies on the inside half-plane of directed edge (x1, y1)->(x2, y2) (our helper name, guess). */
static inline int InsideLine(float px, float py, float x1, float y1, float x2, float y2) {
    if ((px - x1) * (y2 - y1) + (py - y1) * (x1 - x2) < 0.0f) {
        return 0;
    }
    return 1;
}

/* Tests whether point (px, py, pz) lies inside the triangle formed by the origin, (ax, ay, az),
 * and (bx, by, bz) by projecting onto the plane perpendicular to the dominant axis of norm. */
int InsidePolLines(NUVEC *norm, float px, float py, float pz, float ax, float ay, float az, float bx, float by, float bz) {
    if (NuFabs(norm->y) >= NuFabs(norm->x) && NuFabs(norm->y) >= NuFabs(norm->z)) {
        if (norm->y < 0.0f) {
            if (!InsideLine(px, pz, 0.0f, 0.0f, ax, az)) {
                return 0;
            }
            if (!InsideLine(px, pz, bx, bz, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(px, pz, ax, az, bx, bz)) {
                return 0;
            }
            return 1;
        } else {
            if (!InsideLine(px, pz, ax, az, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(px, pz, 0.0f, 0.0f, bx, bz)) {
                return 0;
            }
            if (!InsideLine(px, pz, bx, bz, ax, az)) {
                return 0;
            }
            return 1;
        }
    } else if (NuFabs(norm->x) >= NuFabs(norm->y) && NuFabs(norm->x) >= NuFabs(norm->z)) {
        if (norm->x < 0.0f) {
            if (!InsideLine(py, pz, ay, az, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(py, pz, 0.0f, 0.0f, by, bz)) {
                return 0;
            }
            if (!InsideLine(py, pz, by, bz, ay, az)) {
                return 0;
            }
            return 1;
        } else {
            if (!InsideLine(py, pz, 0.0f, 0.0f, ay, az)) {
                return 0;
            }
            if (!InsideLine(py, pz, by, bz, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(py, pz, ay, az, by, bz)) {
                return 0;
            }
            return 1;
        }
    } else {
        if (norm->z < 0.0f) {
            if (!InsideLine(py, px, 0.0f, 0.0f, ay, ax)) {
                return 0;
            }
            if (!InsideLine(py, px, by, bx, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(py, px, ay, ax, by, bx)) {
                return 0;
            }
            return 1;
        } else {
            if (!InsideLine(py, px, ay, ax, 0.0f, 0.0f)) {
                return 0;
            }
            if (!InsideLine(py, px, 0.0f, 0.0f, by, bx)) {
                return 0;
            }
            if (!InsideLine(py, px, by, bx, ay, ax)) {
                return 0;
            }
            return 1;
        }
    }
}

/* Scans static terrain (via a 16-slot XZ cache) and optionally moving platforms around pos,
 * collecting polygons overlapping the query box and matching mask into TerI->scanBuf. */
void NewScan(NUVEC *pos, int mask, int scanPlats) {
    NUVEC p;
    int i;
    int cellIdx;
    int j;
    int hitIdx;
    int oldestIdx;
    int minAge;
    int outCount;
    float minX;
    float minZ;
    float maxX;
    float maxZ;
    TerScanSlot *outHdr;
    TerScanSlot *outPtr;
    TerScanSlot *outEnd;
    TerScanSlot *srcHdr;
    short *gridPtr;

    p = *pos;
    oldestIdx = -1;
    minAge = 0x7fffffff;
    hitIdx = -1;

    for (i = 0; i < 16; i++) {
        if (CurTerr->unk814c[i].field18 > 0 &&
            p.x + 1.0f - CurTerr->unk814c[i].pos.x < 2.0f &&
            p.z + 1.0f - CurTerr->unk814c[i].pos.z < 2.0f &&
            p.x + 1.0f - CurTerr->unk814c[i].pos.x > 0.0f &&
            p.z + 1.0f - CurTerr->unk814c[i].pos.z > 0.0f) {
            hitIdx = i;
            break;
        }
        if (CurTerr->unk814c[i].field18 < minAge) {
            minAge = CurTerr->unk814c[i].field18;
            oldestIdx = i;
        }
    }

    if (hitIdx >= 0) {
        CurTerr->unk814c[hitIdx].field18 = 8;
        minX = p.x - 0.1f;
        minZ = p.z - 0.1f;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        outEnd = &TerI->scanBuf[509];
        outHdr = &TerI->scanBuf[0];
        outPtr = &TerI->scanBuf[1];
        outCount = 0;
        srcHdr = (TerScanSlot *)&CurTerr->unk814c[hitIdx].field1c;

        while (srcHdr->hdr.count > 0) {
            short srcCount = srcHdr->hdr.count;
            short itemIdx = srcHdr->hdr.itemIdx;
            TerItem *item = &CurTerr->items[itemIdx];
            srcHdr++;

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                float relMinX = minX - item->pos.x;
                float relMinZ = minZ - item->pos.z;
                float relMaxX = maxX - item->pos.x;
                float relMaxZ = maxZ - item->pos.z;

                while (srcCount > 0) {
                    TerPoly *poly = srcHdr->poly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->extra == 0 || (poly->extra & mask) != 0)) {
                        outPtr->poly = poly;
                        outCount++;
                        outPtr++;
                    }
                    srcHdr++;
                    srcCount--;
                }
                if (outCount != 0) {
                    outHdr->hdr.count = outCount;
                    outHdr->hdr.itemIdx = itemIdx;
                    outCount = 0;
                    outHdr = outPtr;
                    outPtr = outHdr + 1;
                }
            } else {
                srcHdr += srcCount;
            }
        }
    } else {
        minX = p.x - 1.0f;
        minZ = p.z - 1.0f;
        maxX = p.x + 1.0f;
        maxZ = p.z + 1.0f;
        outCount = 0;
        outHdr = (TerScanSlot *)&CurTerr->unk814c[oldestIdx].field1c;
        outEnd = outHdr + 509;
        outPtr = outHdr + 1;

        for (cellIdx = 0; cellIdx < CurTerr->numCells; cellIdx++) {
            if (CurTerr->cells[cellIdx].minX <= maxX &&
                CurTerr->cells[cellIdx].minZ <= maxZ &&
                CurTerr->cells[cellIdx].maxX >= minX &&
                CurTerr->cells[cellIdx].maxZ >= minZ) {
                gridPtr = &CurTerr->gridIndices[CurTerr->cells[cellIdx].start];
                for (j = 0; j < CurTerr->cells[cellIdx].count; j++, gridPtr++) {
                    TerItem *item = &CurTerr->items[*gridPtr];

                    if (item->min.x <= maxX && item->min.z <= maxZ &&
                        item->max.x >= minX && item->max.z > minZ &&
                        item->type != TER_ITEM_NONE) {
                        TerGroup *group = (TerGroup *)item->data;
                        float relMinX = minX - item->pos.x;
                        float relMinZ = minZ - item->pos.z;
                        float relMaxX = maxX - item->pos.x;
                        float relMaxZ = maxZ - item->pos.z;

                        while (group->id >= 0) {
                            int polyCount = group->numPolys;
                            TerPoly *poly = (TerPoly *)(group + 1);

                            if (group->minX <= relMaxX && group->maxX > relMinX &&
                                group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                while (polyCount > 0) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        outPtr < outEnd) {
                                        outPtr->poly = poly;
                                        outCount++;
                                        outPtr++;
                                    }
                                    poly++;
                                    polyCount--;
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + polyCount);
                            }
                        }

                        if (outCount != 0) {
                            outHdr->hdr.count = outCount;
                            outHdr->hdr.itemIdx = *gridPtr;
                            outCount = 0;
                            outHdr = outPtr;
                            outPtr = outHdr + 1;
                        }
                    }
                }
            }
        }

        CurTerr->unk814c[oldestIdx].pos.x = pos->x;
        CurTerr->unk814c[oldestIdx].pos.z = pos->z;
        CurTerr->unk814c[oldestIdx].field18 = 8;
        outHdr->hdr.count = 0;
        outHdr->hdr.itemIdx = 0;

        minX = p.x - 0.1f;
        minZ = p.z - 0.1f;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        outCount = 0;
        outEnd = &TerI->scanBuf[509];
        outHdr = &TerI->scanBuf[0];
        outPtr = &TerI->scanBuf[1];
        srcHdr = (TerScanSlot *)&CurTerr->unk814c[oldestIdx].field1c;

        while (srcHdr->hdr.count > 0) {
            short srcCount = srcHdr->hdr.count;
            short itemIdx = srcHdr->hdr.itemIdx;
            TerItem *item = &CurTerr->items[itemIdx];
            srcHdr++;

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                float relMinX = minX - item->pos.x;
                float relMinZ = minZ - item->pos.z;
                float relMaxX = maxX - item->pos.x;
                float relMaxZ = maxZ - item->pos.z;

                while (srcCount > 0) {
                    TerPoly *poly = srcHdr->poly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->extra == 0 || (poly->extra & mask) != 0)) {
                        outPtr->poly = poly;
                        outCount++;
                        outPtr++;
                    }
                    srcHdr++;
                    srcCount--;
                }
                if (outCount != 0) {
                    outHdr->hdr.count = outCount;
                    outHdr->hdr.itemIdx = itemIdx;
                    outCount = 0;
                    outHdr = outPtr;
                    outPtr = outHdr + 1;
                }
            } else {
                srcHdr += srcCount;
            }
        }
    }

    maxZ += 0.05f;
    minX -= 0.05f;
    maxX += 0.05f;
    minZ -= 0.05f;

    if (scanPlats) {
        gridPtr = &CurTerr->gridIndices[CurTerr->cells[256].start];
        for (j = 0; j < CurTerr->cells[256].count; j++, gridPtr++) {
            TerItem *item = &CurTerr->items[*gridPtr];
            int active = 1;

            if (CurTerr->platforms[item->instId].instFlags != NULL) {
                if (!CurTerr->platforms[item->instId].instFlags->visible) {
                    active = 0;
                }
            }

            if (active) {
                float relMinX;
                float relMinZ;
                float relMaxX;
                float relMaxZ;

                if (CurTerr->platforms[item->instId].mtx != NULL) {
                    if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                        relMinX = minX - item->pos.x;
                        relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
                    } else {
                        relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
                        relMaxX = maxX - item->pos.x;
                    }
                    if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                        relMinZ = minZ - item->pos.z;
                        relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
                    } else {
                        relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
                        relMaxZ = maxZ - item->pos.z;
                    }
                } else {
                    relMinX = minX - item->pos.x;
                    relMinZ = minZ - item->pos.z;
                    relMaxX = maxX - item->pos.x;
                    relMaxZ = maxZ - item->pos.z;
                }

                if (item->min.x <= relMaxX && item->min.z <= relMaxZ &&
                    item->max.x >= relMinX && item->max.z > relMinZ &&
                    item->type != TER_ITEM_NONE) {
                    TerGroup *group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        int polyCount = group->numPolys;
                        TerPoly *poly = (TerPoly *)(group + 1);

                        if (group->minX <= relMaxX && group->maxX > relMinX &&
                            group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                            while (polyCount > 0) {
                                if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                    poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                    outPtr < outEnd &&
                                    (poly->extra == 0 || (poly->extra & mask) != 0)) {
                                    outPtr->poly = poly;
                                    outCount++;
                                    outPtr++;
                                }
                                poly++;
                                polyCount--;
                            }
                            group = (TerGroup *)poly;
                        } else {
                            group = (TerGroup *)(poly + polyCount);
                        }
                    }

                    if (outCount != 0) {
                        outHdr->hdr.count = outCount;
                        outHdr->hdr.itemIdx = *gridPtr;
                        outCount = 0;
                        outHdr = outPtr;
                        outPtr = outHdr + 1;
                    }
                }
            }
        }
    }

    outHdr->hdr.itemIdx = 0;
    outHdr->hdr.count = 0;
}

/* Scans static terrain and platforms around pos into TerI->scanBuf, transforming rotating
 * platform polygons into world-oriented copies in ScaleTerrain using VU0 scratch vectors. */
void NewScanRot(NUVEC *pos, int mask) {
    NUVEC p;
    NUVEC4 *v;
    int i;
    int cellIdx;
    int j;
    int oldestIdx;
    int minAge;
    int outCount;
    int platCount;
    int scaleIdx;
    int polyCount;
    float minX;
    float minZ;
    float maxX;
    float maxZ;
    float relMinX;
    float relMinZ;
    float relMaxX;
    float relMaxZ;
    short *outHdr;
    void **outPtr;
    void **outEnd;
    TerScanSlot *srcHdr;
    short *gridPtr;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;

    /* Reserve one aligned NUVEC4 before v so v[-1] holds norm[0] adjacent to v[0..2]. */
    v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(0xd0) + sizeof(NUVEC4));

    p = *pos;
    minAge = 0x7fffffff;
    for (i = 0; i < 16; i++) {
        if (CurTerr->unk814c[i].field18 > 0 &&
            p.x + 1.0f - CurTerr->unk814c[i].pos.x < 2.0f &&
            p.z + 1.0f - CurTerr->unk814c[i].pos.z < 2.0f &&
            p.x + 1.0f - CurTerr->unk814c[i].pos.x > 0.0f &&
            p.z + 1.0f - CurTerr->unk814c[i].pos.z > 0.0f) {
            break;
        }
        if (CurTerr->unk814c[i].field18 < minAge) {
            minAge = CurTerr->unk814c[i].field18;
            oldestIdx = i;
        }
    }

    /* Original overrides cache slot selection to slot 0 after the search loop. */
    oldestIdx = 0;

    if (CurTerr->unk814c[oldestIdx].field18 < 6) {
        outHdr = (short *)&CurTerr->unk814c[oldestIdx].field1c;
        outPtr = (void **)(outHdr + 2);
        minZ = p.z - 1.0f;
        minX = p.x - 1.0f;
        maxX = p.x + 1.0f;
        maxZ = p.z + 1.0f;
    } else {
        outHdr = (short *)&TerI->scanBuf[0];
        outPtr = (void **)(outHdr + 2);
        minZ = p.z - 0.1f;
        minX = p.x - 0.1f;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
    }

    outEnd = outPtr + 508;
    outCount = 0;

    for (cellIdx = 0; cellIdx < CurTerr->numCells; cellIdx++) {
        if (CurTerr->cells[cellIdx].minX <= maxX &&
            CurTerr->cells[cellIdx].minZ <= maxZ &&
            CurTerr->cells[cellIdx].maxX >= minX &&
            CurTerr->cells[cellIdx].maxZ >= minZ) {
            gridPtr = &CurTerr->gridIndices[CurTerr->cells[cellIdx].start];
            for (j = 0; j < CurTerr->cells[cellIdx].count; j++, gridPtr++) {
                item = &CurTerr->items[*gridPtr];

                if (item->min.x <= maxX && item->min.z <= maxZ &&
                    item->max.x >= minX && item->max.z > minZ &&
                    item->type != TER_ITEM_NONE) {
                    group = (TerGroup *)item->data;
                    relMinX = minX - item->pos.x;
                    relMinZ = minZ - item->pos.z;
                    relMaxX = maxX - item->pos.x;
                    relMaxZ = maxZ - item->pos.z;

                    while (group->id >= 0) {
                        polyCount = group->numPolys;
                        poly = (TerPoly *)(group + 1);

                        if (group->minX <= relMaxX && group->maxX > relMinX &&
                            group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                            while (polyCount > 0) {
                                if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                    poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                    outPtr < outEnd) {
                                    *outPtr = poly;
                                    outCount++;
                                    outPtr++;
                                }
                                poly++;
                                polyCount--;
                            }
                            group = (TerGroup *)poly;
                        } else {
                            group = (TerGroup *)(poly + polyCount);
                        }
                    }

                    if (outCount != 0) {
                        outHdr[0] = outCount;
                        outHdr[1] = *gridPtr;
                        outCount = 0;
                        outHdr = (short *)outPtr;
                        outPtr = (void **)(outHdr + 2);
                    }
                }
            }
        }
    }

    if (CurTerr->unk814c[oldestIdx].field18 < 6) {
        CurTerr->unk814c[oldestIdx].field18 = 8;
        CurTerr->unk814c[oldestIdx].pos.x = pos->x;
        CurTerr->unk814c[oldestIdx].pos.z = pos->z;
        outHdr[0] = 0;
        outHdr[1] = 0;

        minX = p.x - 0.1f;
        minZ = p.z - 0.1f;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        outCount = 0;
        outEnd = (void **)&TerI->scanBuf[509];
        outHdr = (short *)&TerI->scanBuf[0];
        outPtr = (void **)&TerI->scanBuf[1];
        srcHdr = (TerScanSlot *)&CurTerr->unk814c[oldestIdx].field1c;

        while (srcHdr->hdr.count > 0) {
            short srcCount = srcHdr->hdr.count;
            short itemIdx = srcHdr->hdr.itemIdx;
            item = &CurTerr->items[itemIdx];
            srcHdr++;

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                relMinZ = minZ - item->pos.z;
                relMinX = minX - item->pos.x;
                relMaxX = maxX - item->pos.x;
                relMaxZ = maxZ - item->pos.z;

                while (srcCount > 0) {
                    poly = srcHdr->poly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->extra == 0 || (poly->extra & mask) != 0)) {
                        *outPtr = poly;
                        outCount++;
                        outPtr++;
                    }
                    srcHdr++;
                    srcCount--;
                }
                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = itemIdx;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (void **)(outHdr + 2);
                }
            } else {
                srcHdr += srcCount;
            }
        }
    }

    maxZ += 0.05f;
    minX -= 0.05f;
    maxX += 0.05f;
    minZ -= 0.05f;

    cellIdx = 256;
    if (minX > CurTerr->camMin.x && maxX < CurTerr->camMax.x &&
        minZ > CurTerr->camMin.z && maxZ < CurTerr->camMax.z) {
        gridPtr = CurTerr->activePlats;
        platCount = CurTerr->numActivePlats;
    } else {
        gridPtr = &CurTerr->gridIndices[CurTerr->cells[cellIdx].start];
        platCount = CurTerr->cells[cellIdx].count;
    }

    scaleIdx = 0;
    while (platCount > 0) {
        item = &CurTerr->items[*gridPtr];

        if (CurTerr->platforms[item->instId].mtx != NULL) {
            if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                relMinX = minX - item->pos.x;
                relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
            } else {
                relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
                relMaxX = maxX - item->pos.x;
            }
            if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                relMinZ = minZ - item->pos.z;
                relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
            } else {
                relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
                relMaxZ = maxZ - item->pos.z;
            }
        } else {
            relMinX = minX - item->pos.x;
            relMinZ = minZ - item->pos.z;
            relMaxX = maxX - item->pos.x;
            relMaxZ = maxZ - item->pos.z;
        }

        if (CurTerr->platforms[item->instId].flag0) {
            float dx = (maxX + minX) * 0.5f - item->pos.x;
            float dz = (maxZ + minZ) * 0.5f - item->pos.z;
            float distSqr = dx * dx + dz * dz;

            if (item->type != TER_ITEM_NONE && distSqr < item->radiusSqr + 0.00001f) {
                group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    polyCount = group->numPolys;
                    poly = (TerPoly *)(group + 1);

                    while (polyCount > 0) {
                        if (outPtr < outEnd && (poly->extra == 0 || (poly->extra & mask) != 0)) {
                            v[-1].x = poly->norm[0].x;
                            v[-1].y = poly->norm[0].y;
                            v[-1].z = poly->norm[0].z;
                            v[-1].w = 0.0f;

                            v[0].x = poly->v[0].x;
                            v[0].y = poly->v[0].y;
                            v[0].z = poly->v[0].z;
                            v[0].w = 0.0f;

                            v[1].x = poly->v[1].x;
                            v[1].y = poly->v[1].y;
                            v[1].z = poly->v[1].z;
                            v[1].w = 0.0f;

                            v[2].x = poly->v[2].x;
                            v[2].y = poly->v[2].y;
                            v[2].z = poly->v[2].z;
                            v[2].w = 0.0f;

                            NuVec4MtxTransformVU0x4(&v[-1], &v[-1], CurTerr->platforms[item->instId].mtx);

                            if (poly->norm[1].y < 65535.0f) {
                                v[3].x = poly->v[3].x;
                                v[3].y = poly->v[3].y;
                                v[3].z = poly->v[3].z;
                                v[3].w = 0.0f;

                                v[4].x = poly->norm[1].x;
                                v[4].y = poly->norm[1].y;
                                v[4].z = poly->norm[1].z;
                                v[4].w = 0.0f;

                                NuVec4MtxTransformVU0x2(&v[3], &v[3], CurTerr->platforms[item->instId].mtx);
                            } else {
                                v[3] = v[2];
                            }

                            if ((v[0].x > relMinX || v[1].x > relMinX || v[2].x > relMinX || v[3].x > relMinX) &&
                                (v[0].x < relMaxX || v[1].x < relMaxX || v[2].x < relMaxX || v[3].x < relMaxX) &&
                                (v[0].z > relMinZ || v[1].z > relMinZ || v[2].z > relMinZ || v[3].z > relMinZ) &&
                                (v[0].z < relMaxZ || v[1].z < relMaxZ || v[2].z < relMaxZ || v[3].z < relMaxZ)) {
                                float invLen;

                                *(int *)&ScaleTerrain[scaleIdx].surface = *(int *)&poly->surface;

                                ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                                ScaleTerrain[scaleIdx].v[0].y = v[0].y;
                                ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                                ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                                ScaleTerrain[scaleIdx].v[1].y = v[1].y;
                                ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                                ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                                ScaleTerrain[scaleIdx].v[2].y = v[2].y;
                                ScaleTerrain[scaleIdx].v[2].z = v[2].z;

                                if (poly->norm[1].y < 65535.0f) {
                                    ScaleTerrain[scaleIdx].v[3].x = v[3].x;
                                    ScaleTerrain[scaleIdx].v[3].y = v[3].y;
                                    ScaleTerrain[scaleIdx].v[3].z = v[3].z;

                                    invLen = 1.0f / NuFsqrt(v[4].x * v[4].x + v[4].y * v[4].y + v[4].z * v[4].z);
                                    ScaleTerrain[scaleIdx].norm[1].x = v[4].x * invLen;
                                    ScaleTerrain[scaleIdx].norm[1].y = v[4].y * invLen;
                                    ScaleTerrain[scaleIdx].norm[1].z = v[4].z * invLen;
                                } else {
                                    ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                                }

                                invLen = 1.0f / NuFsqrt(v[-1].x * v[-1].x + v[-1].y * v[-1].y + v[-1].z * v[-1].z);
                                ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * invLen;
                                ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * invLen;
                                ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * invLen;

                                *outPtr = &ScaleTerrain[scaleIdx];
                                outCount++;
                                outPtr++;
                                scaleIdx++;
                            }
                        }
                        poly++;
                        polyCount--;
                    }
                    group = (TerGroup *)poly;
                }

                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = *gridPtr;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (void **)(outHdr + 2);
                }
            }
        } else {
            if (item->min.x <= relMaxX && item->min.z <= relMaxZ &&
                item->max.x >= relMinX && item->max.z > relMinZ &&
                item->type != TER_ITEM_NONE) {
                group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    polyCount = group->numPolys;
                    poly = (TerPoly *)(group + 1);

                    if (group->minX <= relMaxX && group->maxX > relMinX &&
                        group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                        while (polyCount > 0) {
                            if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                outPtr < outEnd &&
                                (poly->extra == 0 || (poly->extra & mask) != 0)) {
                                *outPtr = poly;
                                outCount++;
                                outPtr++;
                            }
                            poly++;
                            polyCount--;
                        }
                        group = (TerGroup *)poly;
                    } else {
                        group = (TerGroup *)(poly + polyCount);
                    }
                }

                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = *gridPtr;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (void **)(outHdr + 2);
                }
            }
        }

        platCount--;
        gridPtr++;
    }

    NuScratchRelease();
    outHdr[1] = 0;
    outHdr[0] = 0;
}

/* Tests whether 2D point (x, z) lies inside triangle poly in XZ, returning 1 if upward-facing,
 * 2 if downward-facing, or 0 if outside (our helper name, guess). */
static inline int InsideTriXZ(TerPoly *poly, float x, float z) {
    if (poly->norm[0].y > 0.0f) {
        if (!InsideLine(x, z, poly->v[1].x, poly->v[1].z, poly->v[0].x, poly->v[0].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[0].x, poly->v[0].z, poly->v[2].x, poly->v[2].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[2].x, poly->v[2].z, poly->v[1].x, poly->v[1].z)) {
            return 0;
        }
        return 1;
    } else if (poly->norm[0].y < 0.0f) {
        if (!InsideLine(x, z, poly->v[0].x, poly->v[0].z, poly->v[1].x, poly->v[1].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[2].x, poly->v[2].z, poly->v[0].x, poly->v[0].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[1].x, poly->v[1].z, poly->v[2].x, poly->v[2].z)) {
            return 0;
        }
        return 2;
    }
    return 0;
}

/* Tests whether 2D point (x, z) lies inside quad poly in XZ, returning 1 if upward-facing,
 * 2 if downward-facing, or 0 if outside (our helper name, guess). */
static inline int InsideQuadXZ(TerPoly *poly, float x, float z) {
    if (poly->norm[0].y > 0.0f) {
        if (!InsideLine(x, z, poly->v[1].x, poly->v[1].z, poly->v[0].x, poly->v[0].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[0].x, poly->v[0].z, poly->v[2].x, poly->v[2].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[3].x, poly->v[3].z, poly->v[1].x, poly->v[1].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[2].x, poly->v[2].z, poly->v[3].x, poly->v[3].z)) {
            return 0;
        }
        return 1;
    } else if (poly->norm[0].y < 0.0f) {
        if (!InsideLine(x, z, poly->v[0].x, poly->v[0].z, poly->v[1].x, poly->v[1].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[2].x, poly->v[2].z, poly->v[0].x, poly->v[0].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[1].x, poly->v[1].z, poly->v[3].x, poly->v[3].z)) {
            return 0;
        }
        if (!InsideLine(x, z, poly->v[3].x, poly->v[3].z, poly->v[2].x, poly->v[2].z)) {
            return 0;
        }
        return 2;
    }
    return 0;
}

/* Casts vertically at pos->x/pos->z against polygons collected in TerI->scanBuf, finding the
 * closest floor and ceiling hits within maxHeight for both regular and extra-flagged terrain,
 * updating pos->y and the Shad/EShad shadow and roof globals. */
float NewCast(NUVEC *pos, float maxHeight) {
    NUVEC belowNorm;
    NUVEC aboveNorm;
    NUVEC eBelowNorm;
    NUVEC eAboveNorm;
    short *hdrPtr;
    TerPoly *belowPoly;
    TerPoly *abovePoly;
    TerPoly *eBelowPoly;
    TerPoly *eAbovePoly;
    float belowY;
    float aboveY;
    float eBelowY;
    float eAboveY;
    short aboveItem;
    short eAboveItem;

    castnum = -1;
    ecastnum = -1;
    belowPoly = NULL;
    abovePoly = NULL;
    eBelowPoly = NULL;
    eAbovePoly = NULL;
    aboveItem = -1;
    eAboveItem = -1;
    belowY = -2000000.0f;
    aboveY = 2000000.0f;
    eBelowY = -2000000.0f;
    eAboveY = 2000000.0f;
    hdrPtr = (short *)&TerI->scanBuf[0];

    while (hdrPtr[0] > 0) {
        short polyCount = hdrPtr[0];
        int itemIdx = hdrPtr[1];
        TerPoly **polyPtr = (TerPoly **)(hdrPtr + 2);
        float relX = pos->x - CurTerr->items[itemIdx].pos.x;
        float relZ = pos->z - CurTerr->items[itemIdx].pos.z;

        while (polyCount > 0) {
            TerPoly *poly = *polyPtr;
            int hit;
            float y;

            if (poly->norm[1].y > 65535.0f) {
                hit = InsideTriXZ(poly, relX, relZ);

                if (hit != 0) {
                    y = (poly->norm[0].x * (relX - poly->v[0].x) + poly->norm[0].z * (relZ - poly->v[0].z)) /
                            -poly->norm[0].y +
                        (poly->v[0].y + CurTerr->items[itemIdx].pos.y);

                    if (poly->extra != 0) {
                        if (y <= pos->y && y > eBelowY && hit == 1) {
                            eBelowPoly = poly;
                            eBelowY = y;
                            eBelowNorm = poly->norm[0];
                            ecastnum = itemIdx;
                        } else if (y > pos->y && y <= eAboveY && y < pos->y + maxHeight &&
                                   (y != eAboveY || poly->norm[0].y < eAboveNorm.y)) {
                            eAbovePoly = poly;
                            eAboveY = y;
                            eAboveNorm = poly->norm[0];
                            eAboveItem = itemIdx;
                        }
                    } else {
                        if (y <= pos->y && y > belowY && hit == 1) {
                            belowPoly = poly;
                            belowY = y;
                            belowNorm = poly->norm[0];
                            castnum = itemIdx;
                        } else if (y > pos->y && y <= aboveY && y < pos->y + maxHeight &&
                                   (y != aboveY || poly->norm[0].y < aboveNorm.y)) {
                            abovePoly = poly;
                            aboveY = y;
                            aboveNorm = poly->norm[0];
                            aboveItem = itemIdx;
                        }
                    }
                }
            } else {
                hit = InsideQuadXZ(poly, relX, relZ);

                if (hit != 0) {
                    int inFirstTri;

                    if (hit == 1) {
                        inFirstTri = InsideLine(relX, relZ, poly->v[2].x, poly->v[2].z, poly->v[1].x, poly->v[1].z);
                    } else {
                        inFirstTri = InsideLine(relX, relZ, poly->v[1].x, poly->v[1].z, poly->v[2].x, poly->v[2].z);
                    }

                    if (inFirstTri || poly->norm[1].y == 0.0f) {
                        y = (poly->norm[0].x * (relX - poly->v[0].x) + poly->norm[0].z * (relZ - poly->v[0].z)) /
                                -poly->norm[0].y +
                            (poly->v[0].y + CurTerr->items[itemIdx].pos.y);

                        if (poly->extra != 0) {
                            if (y <= pos->y && y > eBelowY && hit == 1) {
                                eBelowPoly = poly;
                                eBelowY = y;
                                eBelowNorm = poly->norm[0];
                                ecastnum = itemIdx;
                            } else if (y > pos->y && y <= eAboveY && y < pos->y + maxHeight &&
                                       (y != eAboveY || poly->norm[0].y < eAboveNorm.y)) {
                                eAbovePoly = poly;
                                eAboveY = y;
                                eAboveNorm = poly->norm[0];
                                eAboveItem = itemIdx;
                            }
                        } else {
                            if (y <= pos->y && y > belowY && hit == 1) {
                                belowPoly = poly;
                                belowY = y;
                                belowNorm = poly->norm[0];
                                castnum = itemIdx;
                            } else if (y > pos->y && y <= aboveY && y < pos->y + maxHeight &&
                                       (y != aboveY || poly->norm[0].y < aboveNorm.y)) {
                                abovePoly = poly;
                                aboveY = y;
                                aboveNorm = poly->norm[0];
                                aboveItem = itemIdx;
                            }
                        }
                    } else {
                        y = (poly->norm[1].x * (relX - poly->v[3].x) + poly->norm[1].z * (relZ - poly->v[3].z)) /
                                -poly->norm[1].y +
                            (poly->v[3].y + CurTerr->items[itemIdx].pos.y);

                        if (poly->extra != 0) {
                            if (y <= pos->y && y > eBelowY && hit == 1) {
                                eBelowPoly = poly;
                                eBelowY = y;
                                eBelowNorm = poly->norm[1];
                                ecastnum = itemIdx;
                            } else if (y > pos->y && y <= eAboveY && y < pos->y + maxHeight &&
                                       (y != eAboveY || poly->norm[1].y < eAboveNorm.y)) {
                                eAbovePoly = poly;
                                eAboveY = y;
                                eAboveNorm = poly->norm[1];
                                eAboveItem = itemIdx;
                            }
                        } else {
                            if (y <= pos->y && y > belowY && hit == 1) {
                                belowPoly = poly;
                                belowY = y;
                                belowNorm = poly->norm[1];
                                castnum = itemIdx;
                            } else if (y > pos->y && y <= aboveY && y < pos->y + maxHeight &&
                                       (y != aboveY || poly->norm[1].y < aboveNorm.y)) {
                                abovePoly = poly;
                                aboveY = y;
                                aboveNorm = poly->norm[1];
                                aboveItem = itemIdx;
                            }
                        }
                    }
                }
            }

            polyPtr++;
            polyCount--;
        }

        hdrPtr = (short *)polyPtr;
    }

    if (eAboveY < 2000000.0f && eAboveNorm.y < 0.0f) {
        EShadRoofY = eAboveY;
        eshadroofhit = 1;
        EShadRoofNorm.x = eAboveNorm.x;
        EShadRoofNorm.y = eAboveNorm.y;
        EShadRoofNorm.z = eAboveNorm.z;
        EShadRoofPoly = eAbovePoly;
        ecastroofnum = eAboveItem;
    } else {
        EShadRoofPoly = NULL;
        EShadRoofY = 2000000.0f;
    }

    if (eAboveY < 2000000.0f && eAboveNorm.y > 0.0f) {
        EShadY = eAboveY;
        EShadPoly = eAbovePoly;
        eshadhit = 1;
        ecastnum = eAboveItem;
        EShadNorm.x = eAboveNorm.x;
        EShadNorm.y = eAboveNorm.y;
        EShadNorm.z = eAboveNorm.z;
    } else if (eBelowY > -2000000.0f) {
        EShadY = eBelowY;
        EShadPoly = eBelowPoly;
        eshadhit = 2;
        EShadNorm.x = eBelowNorm.x;
        EShadNorm.y = eBelowNorm.y;
        EShadNorm.z = eBelowNorm.z;
    } else {
        EShadY = 2000000.0f;
        eshadhit = 3;
        EShadNorm.y = 1.0f;
        EShadPoly = NULL;
    }

    if (aboveY < 2000000.0f && aboveNorm.y < 0.0f) {
        ShadRoofY = aboveY;
        shadroofhit = 1;
        ShadRoofNorm.x = aboveNorm.x;
        ShadRoofNorm.y = aboveNorm.y;
        ShadRoofNorm.z = aboveNorm.z;
        ShadRoofPoly = abovePoly;
        castroofnum = aboveItem;
    } else {
        ShadRoofPoly = NULL;
        ShadRoofY = 2000000.0f;
    }

    if (aboveY < 2000000.0f && aboveNorm.y > 0.0f) {
        pos->y = aboveY;
        ShadNorm.x = aboveNorm.x;
        shadhit = 1;
        ShadPoly = abovePoly;
        ShadNorm.z = aboveNorm.z;
        castnum = aboveItem;
        ShadNorm.y = aboveNorm.y;
    } else if (belowY > -2000000.0f) {
        ShadNorm.x = belowNorm.x;
        ShadPoly = belowPoly;
        ShadNorm.y = belowNorm.y;
        ShadNorm.z = belowNorm.z;
        shadhit = 2;
        pos->y = belowY;
    } else {
        pos->y = 2000000.0f;
        shadhit = 3;
        ShadNorm.y = 1.0f;
        ShadPoly = NULL;
    }

    return 0.0f;
}

/* Tests a swept sphere moving along +Z in derotated space against the cylinder around
 * polygon edge rotV[v0]->rotV[v1], updating TerI hit state and clearing vertMask bits when safe. */
int CheckCylinder(int v0, int v1, int *vertMask, int clearMask) {
    NUVEC perp;
    NUVEC edge;
    NUVEC tmp;
    NUVEC v;
    float d;
    float s;
    float perpDistSqr;
    float edgeLen;
    float hitZ;
    float halfChord;

    if ((TerI->rotV[v0].x > TerI->yOffset && TerI->rotV[v1].x > TerI->yOffset) ||
        (TerI->rotV[v0].x < -TerI->yOffset && TerI->rotV[v1].x < -TerI->yOffset) ||
        (TerI->rotV[v0].y > TerI->yOffset && TerI->rotV[v1].y > TerI->yOffset) ||
        (TerI->rotV[v0].y < -TerI->yOffset && TerI->rotV[v1].y < -TerI->yOffset) ||
        (TerI->rotV[v0].z < -TerI->yOffset && TerI->rotV[v1].z < -TerI->yOffset) ||
        (TerI->rotV[v0].z > TerI->yOffset + TerI->moveLen && TerI->rotV[v1].z > TerI->yOffset + TerI->moveLen)) {
        *vertMask &= clearMask;
        return 0;
    }

    edge.x = TerI->rotV[v1].x - TerI->rotV[v0].x;
    edge.y = TerI->rotV[v1].y - TerI->rotV[v0].y;
    d = edge.x * edge.x + edge.y * edge.y;
    if (d < 1e-12f) {
        if ((TerI->rotV[v0].z <= 0.0f && TerI->rotV[v1].z >= 0.0f) ||
            (TerI->rotV[v0].z >= 0.0f && TerI->rotV[v1].z <= 0.0f)) {
            d = TerI->rotV[v1].x * TerI->rotV[v1].x + TerI->rotV[v1].y * TerI->rotV[v1].y;
            if (d <= TerI->radiusSqr) {
                d = 1.0f / NuFsqrt(d);
                TerI->hitType = 0x12;
                TerI->hitTime = 0.0f;
                TerI->hitNorm.x = -TerI->rotV[v1].x * d;
                TerI->hitNorm.y = -TerI->rotV[v1].y * d;
                TerI->hitNorm.z = 0.0f;
                return 1;
            }
        }
        return 0;
    }

    s = TerI->rotV[v0].x * edge.y - TerI->rotV[v0].y * edge.x;
    if (s * s > TerI->radiusSqr * d) {
        *vertMask &= clearMask;
        return 0;
    }

    perpDistSqr = (s * s) / d;
    edge.z = TerI->rotV[v1].z - TerI->rotV[v0].z;
    edgeLen = NuFsqrt(d + edge.z * edge.z);
    d = 1.0f / edgeLen;
    edge.x *= d;
    edge.y *= d;
    edge.z *= d;

    perp.x = -edge.y;
    perp.y = edge.x;
    s = perp.x * perp.x + perp.y * perp.y;

    v.x = -TerI->rotV[v0].x;
    v.y = -TerI->rotV[v0].y;
    v.z = -TerI->rotV[v0].z;
    NuVecCross(&v, &v, &edge);

    tmp.x = perp.y * edge.z;
    tmp.y = -(perp.x * edge.z);
    tmp.z = perp.x * edge.y - perp.y * edge.x;
    hitZ = -(v.x * perp.x + v.y * perp.y) / s;
    tmp.z /= NuFsqrt(tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z);

    halfChord = NuFsqrt(TerI->radiusSqr - perpDistSqr) / tmp.z;
    if (halfChord < 0.0f) {
        hitZ += halfChord;
    } else {
        hitZ -= halfChord;
    }

    if (hitZ >= 0.0f && hitZ <= TerI->moveLen) {
        s = edge.x * -TerI->rotV[v0].x + edge.y * -TerI->rotV[v0].y + edge.z * (hitZ - TerI->rotV[v0].z);
        if (s > 0.0f && s <= edgeLen) {
            if (hitZ / TerI->moveLen < TerI->hitTime) {
                TerI->hitType = 2;
                TerI->hitTime = hitZ / TerI->moveLen;
                *vertMask &= clearMask;
                TerI->hitNorm.x = -(TerI->rotV[v0].x + edge.x * s);
                TerI->hitNorm.y = -(TerI->rotV[v0].y + edge.y * s);
                TerI->hitNorm.z = hitZ - (TerI->rotV[v0].z + edge.z * s);
                return 1;
            }
            *vertMask &= clearMask;
            return 0;
        }
    }

    if ((TerI->rotV[v0].z >= -TerI->yOffset || TerI->rotV[v1].z >= -TerI->yOffset) &&
        (TerI->rotV[v0].z <= TerI->yOffset || TerI->rotV[v1].z <= TerI->yOffset)) {
        d = -edge.x * TerI->rotV[v0].x - edge.y * TerI->rotV[v0].y - edge.z * TerI->rotV[v0].z;
        s = edge.x * (TerI->rotV[v1].x - TerI->rotV[v0].x) +
            edge.y * (TerI->rotV[v1].y - TerI->rotV[v0].y) +
            edge.z * (TerI->rotV[v1].z - TerI->rotV[v0].z);
        if (d < 0.0f || d > s) {
            return 0;
        }

        edge.x = edge.x * d + TerI->rotV[v0].x;
        edge.y = edge.y * d + TerI->rotV[v0].y;
        edge.z = edge.z * d + TerI->rotV[v0].z;
        d = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
        if (d < TerI->radiusSqr) {
            d = 1.0f / NuFsqrt(d);
            TerI->hitType = 0x12;
            TerI->hitTime = 0.0f;
            TerI->hitNorm.x = -edge.x * d;
            TerI->hitNorm.y = -edge.y * d;
            TerI->hitNorm.z = -edge.z * d;
            return 1;
        }
    }

    return 0;
}

/* Tests a swept sphere moving along +Z in derotated space against polygon vertex TerI->rotV[vIdx],
 * updating TerI hit state on an earlier swept hit or initial overlap. */
int CheckSphere(int vIdx) {
    float dist;
    float dz;
    float hitZ;

    if (TerI->rotV[vIdx].z < -TerI->yOffset || TerI->rotV[vIdx].z > TerI->yOffset + TerI->moveLen) {
        return 0;
    }

    dist = TerI->rotV[vIdx].x * TerI->rotV[vIdx].x + TerI->rotV[vIdx].y * TerI->rotV[vIdx].y;
    if (dist > TerI->radiusSqr) {
        return 0;
    }

    dz = NuFsqrt(TerI->radiusSqr - dist);
    hitZ = TerI->rotV[vIdx].z - dz;
    if (hitZ < 0.0f || hitZ > TerI->moveLen) {
        dist += TerI->rotV[vIdx].z * TerI->rotV[vIdx].z;
        if (dist < TerI->radiusSqr) {
            dz = 1.0f / NuFsqrt(dist);
            TerI->hitType = 0x13;
            TerI->hitTime = 0.0f;
            TerI->hitNorm.x = -TerI->rotV[vIdx].x * dz;
            TerI->hitNorm.y = -TerI->rotV[vIdx].y * dz;
            TerI->hitNorm.z = -TerI->rotV[vIdx].z * dz;
            return 1;
        }
    } else {
        dist = hitZ / TerI->moveLen;
        if (dist < TerI->hitTime) {
            TerI->hitType = 3;
            TerI->hitTime = dist;
            TerI->hitNorm.x = -TerI->rotV[vIdx].x;
            TerI->hitNorm.y = -TerI->rotV[vIdx].y;
            TerI->hitNorm.z = -dz;
            return 1;
        }
    }

    return 0;
}

/* Tests a swept sphere moving along +Z in derotated space against a terrain sphere at pos
 * with radius, updating TerI hit state on an earlier swept hit or initial overlap. */
int CheckSphereTer(NUVEC *pos, float radius) {
    float sumR;
    float sumRSqr;
    float dist;
    float dz;
    float hitZ;

    if (pos->z < -TerI->yOffset - radius) {
        return 0;
    }

    sumR = TerI->yOffset + radius;
    if (pos->z > sumR + TerI->moveLen) {
        return 0;
    }

    sumRSqr = sumR * sumR;
    dist = pos->x * pos->x + pos->y * pos->y;
    if (dist > sumRSqr) {
        return 0;
    }

    dz = NuFsqrt(sumRSqr - dist);
    hitZ = pos->z - dz;
    if (hitZ < 0.0f || hitZ > TerI->moveLen) {
        dist += pos->z * pos->z;
        if (dist < sumRSqr) {
            dz = 1.0f / NuFsqrt(dist);
            TerI->hitType = 0x14;
            TerI->hitTime = 0.0f;
            TerI->hitNorm.x = -pos->x * dz;
            TerI->hitNorm.y = -pos->y * dz;
            TerI->hitNorm.z = -pos->z * dz;
            return 1;
        }
    } else {
        dist = hitZ / TerI->moveLen;
        if (dist < TerI->hitTime) {
            TerI->hitType = 4;
            TerI->hitTime = dist;
            TerI->hitNorm.x = -pos->x;
            TerI->hitNorm.y = -pos->y;
            TerI->hitNorm.z = -dz;
            return 1;
        }
    }

    return 0;
}

/* Tests a swept sphere (or ray when TerI->yOffset == 0) against a terrain polygon's
 * triangle face(s), edges (CheckCylinder), and vertices (CheckSphere), recording the
 * earliest hit in TerI and returning non-zero if poly became the closest hit. */
int HitPoly(TerPoly *poly, float d0Start, float d0End, float d1Start, float d1End) {
    NUVEC pt;
    int vertMask;
    int hit;
    int checkInside;
    float t;

    hit = 0;
    checkInside = 0;
    t = 0.0f;
    pt.x = TerI->relPos.x - TerI->yOffset * poly->norm[0].x - poly->v[0].x;
    pt.y = TerI->relPos.y - TerI->yOffset * poly->norm[0].y - poly->v[0].y;
    pt.z = TerI->relPos.z - TerI->yOffset * poly->norm[0].z - poly->v[0].z;

    if (d0Start > 0.0f && d0End < 0.0f) {
        t = d0Start / (d0Start - d0End);
        pt.x += TerI->move.x * t;
        pt.y += TerI->move.y * t;
        pt.z += TerI->move.z * t;
        checkInside = 1;
    } else if (d0Start <= 0.0f && d0End <= 0.0f && d0Start >= -TerI->yOffset && d0End >= -TerI->yOffset) {
        pt.x += -d0Start * poly->norm[0].x;
        pt.y += -d0Start * poly->norm[0].y;
        pt.z += -d0Start * poly->norm[0].z;
        t = 1e-9f;
        checkInside = 1;
    }

    if (checkInside &&
        InsidePolLines(&poly->norm[0], pt.x, pt.y, pt.z,
                       poly->v[1].x - poly->v[0].x, poly->v[1].y - poly->v[0].y, poly->v[1].z - poly->v[0].z,
                       poly->v[2].x - poly->v[0].x, poly->v[2].y - poly->v[0].y, poly->v[2].z - poly->v[0].z)) {
        if (t <= TerI->hitTime) {
            TerI->hitType = (d0Start > 0.0f) ? 1 : 0x11;
            hit = 1;
            TerI->hitTime = t;
            TerI->hitNorm.x = poly->norm[0].x;
            TerI->hitNorm.y = poly->norm[0].y;
            TerI->hitNorm.z = poly->norm[0].z;
            TerI->wallHit = poly->flags3 & 1;
        }
    }

    if (poly->norm[1].y < 65536.0f) {
        checkInside = 0;
        pt.x = TerI->relPos.x - TerI->yOffset * poly->norm[1].x - poly->v[3].x;
        pt.y = TerI->relPos.y - TerI->yOffset * poly->norm[1].y - poly->v[3].y;
        pt.z = TerI->relPos.z - TerI->yOffset * poly->norm[1].z - poly->v[3].z;

        if (d1Start > 0.0f && d1End < 0.0f) {
            t = d1Start / (d1Start - d1End);
            pt.x += TerI->move.x * t;
            pt.y += TerI->move.y * t;
            pt.z += TerI->move.z * t;
            checkInside = 1;
        } else if (d1Start <= 0.0f && d1End <= 0.0f && d1Start >= -TerI->yOffset && d1End >= -TerI->yOffset) {
            pt.x += -d1Start * poly->norm[1].x;
            pt.y += -d1Start * poly->norm[1].y;
            pt.z += -d1Start * poly->norm[1].z;
            t = 1e-9f;
            checkInside = 1;
        }

        if (checkInside &&
            InsidePolLines(&poly->norm[1], pt.x, pt.y, pt.z,
                           poly->v[2].x - poly->v[3].x, poly->v[2].y - poly->v[3].y, poly->v[2].z - poly->v[3].z,
                           poly->v[1].x - poly->v[3].x, poly->v[1].y - poly->v[3].y, poly->v[1].z - poly->v[3].z)) {
            if (t < TerI->hitTime) {
                if (d1Start > 0.0f) {
                    TerI->hitType = 1;
                    TerI->hitTime = t;
                    TerI->hitNorm.x = poly->norm[1].x;
                    TerI->hitNorm.y = poly->norm[1].y;
                    TerI->hitNorm.z = poly->norm[1].z;
                } else {
                    TerI->hitType = 0x11;
                    TerI->hitTime = t;
                    TerI->hitNorm.x = poly->norm[1].x;
                    TerI->hitNorm.y = poly->norm[1].y;
                    TerI->hitNorm.z = poly->norm[1].z;
                }
                hit = 1;
                TerI->wallHit = (poly->flags3 & 2) >> 1;
            }
        }
    }

    if (TerI->yOffset != 0.0f) {
        vertMask = 0xf;
        DeRotateTerrain(poly);

        if (d0Start >= -TerI->yOffset) {
            if (CheckCylinder(0, 1, &vertMask, 0xc)) {
                TerI->hitEdge = 1;
                hit |= 1;
                TerI->wallHit = poly->flags3 & 1;
            }
            if (CheckCylinder(2, 0, &vertMask, 0xa)) {
                TerI->hitEdge = 3;
                hit |= 1;
                TerI->wallHit = poly->flags3 & 1;
            }
        }

        if (CheckCylinder(1, 2, &vertMask, 9)) {
            TerI->hitEdge = 2;
            hit |= 1;
            TerI->wallHit = (poly->flags3 & 1) | ((poly->flags3 & 2) >> 1);
        }

        if (poly->norm[1].y < 65536.0f && d1Start >= -TerI->yOffset) {
            if (CheckCylinder(1, 3, &vertMask, 5)) {
                TerI->hitEdge = 4;
                hit |= 1;
                TerI->wallHit = (poly->flags3 & 2) >> 1;
            }
            if (CheckCylinder(3, 2, &vertMask, 3)) {
                TerI->hitEdge = 5;
                hit |= 1;
                TerI->wallHit = (poly->flags3 & 2) >> 1;
            }
            if ((vertMask & 8) && CheckSphere(3)) {
                hit = 1;
                TerI->wallHit = (poly->flags3 & 2) >> 1;
            }
        }

        if (d0Start >= -TerI->yOffset) {
            if ((vertMask & 1) && CheckSphere(0)) {
                hit = 1;
                TerI->wallHit = poly->flags3 & 1;
            }
            if ((vertMask & 2) && CheckSphere(1)) {
                hit = 1;
                TerI->wallHit = (poly->flags3 & 1) | ((poly->flags3 & 2) >> 1);
            }
        }

        if ((vertMask & 4) && CheckSphere(2)) {
            hit = 1;
            TerI->wallHit = (poly->flags3 & 1) | ((poly->flags3 & 2) >> 1);
        }
    }

    if (hit) {
        TerI->hitPoly = poly;
    }
    return hit;
}

/* Tests the swept circle in XZ from TerI->pos along TerI->move against all 2D wall spline
 * segments and segment start vertices in WallSplList, recording the earliest hit in TerI. */
int HitWallSpline(void) {
    NUVEC norm;
    NUVEC edge;
    NUVEC pt;
    int i;
    float hit;
    float dStart;
    float dEnd;
    float t;
    float d;

    norm.y = 0.0f;
    if (WallSplCount == 0) {
        return 0;
    }

    hit = 0.0f;

    for (i = 0; i < WallSplCount; i += 2) {
        if (NuFabs(TerI->pos.x - WallSplList[i].x) < 64.0f &&
            NuFabs(TerI->pos.z - WallSplList[i].z) < 64.0f) {
            float maxDist;

            norm.x = WallSplList[i + 1].z - WallSplList[i].z;
            norm.z = WallSplList[i].x - WallSplList[i + 1].x;
            NuVecNorm(&norm, &norm);

            dStart = norm.x * (TerI->pos.x - WallSplList[i].x) +
                     norm.z * (TerI->pos.z - WallSplList[i].z) - TerI->yOffset;
            dEnd = norm.x * (TerI->pos.x + TerI->move.x - WallSplList[i].x) +
                   norm.z * (TerI->pos.z + TerI->move.z - WallSplList[i].z) - TerI->yOffset;

            if ((dEnd < 0.0f || dStart < 0.0f) && dStart > -TerI->yOffset) {
                edge.x = WallSplList[i + 1].x - WallSplList[i].x;
                edge.z = WallSplList[i + 1].z - WallSplList[i].z;
                if (dStart < 0.0f) {
                    t = 1e-9f;
                    pt.x = TerI->pos.x - norm.x * dStart - TerI->yOffset * norm.x;
                    pt.z = TerI->pos.z - norm.z * dStart - TerI->yOffset * norm.z;
                } else {
                    t = dStart / (dStart - dEnd);
                    pt.x = TerI->pos.x + TerI->move.x * t - TerI->yOffset * norm.x;
                    pt.z = TerI->pos.z + TerI->move.z * t - TerI->yOffset * norm.z;
                }

                d = edge.x * (pt.x - WallSplList[i].x) + edge.z * (pt.z - WallSplList[i].z);
                if (d >= -0.00005f &&
                    -edge.x * (pt.x - WallSplList[i + 1].x) - edge.z * (pt.z - WallSplList[i + 1].z) >= -0.00005f) {
                    if (t < TerI->hitTime) {
                        TerI->hitType = (dStart > 0.0f) ? 1 : 0x11;
                        hit = 1.0f;
                        TerI->hitTime = t;
                        TerI->hitItem = -1;
                        TerI->hitNorm.x = norm.x;
                        TerI->hitNorm.y = norm.y;
                        TerI->hitNorm.z = norm.z;
                        TerI->wallHit = 1;
                    }
                }
            }

            maxDist = TerI->yOffset + 0.005f + TerI->moveXZLen;
            d = maxDist * maxDist;
            if (NuFabs(WallSplList[i].x - TerI->pos.x) < 64.0f &&
                NuFabs(WallSplList[i].z - TerI->pos.z) < 64.0f &&
                (WallSplList[i].x - TerI->pos.x) * (WallSplList[i].x - TerI->pos.x) +
                (WallSplList[i].z - TerI->pos.z) * (WallSplList[i].z - TerI->pos.z) < d) {
                edge.x = TerI->move.x;
                edge.y = 0.0f;
                edge.z = TerI->move.z;
                NuVecNorm(&edge, &edge);

                d = edge.x * (WallSplList[i].x - TerI->pos.x) +
                    edge.z * (WallSplList[i].z - TerI->pos.z);
                if (d >= 0.0f) {
                    pt.x = TerI->pos.x + edge.x * d;
                    pt.z = TerI->pos.z + edge.z * d;
                    if ((WallSplList[i].x - pt.x) * (WallSplList[i].x - pt.x) +
                        (WallSplList[i].z - pt.z) * (WallSplList[i].z - pt.z) <=
                        (TerI->yOffset + 0.0005f) * (TerI->yOffset + 0.0005f)) {
                        d -= NuFsqrt(TerI->yOffset * TerI->yOffset -
                                     (WallSplList[i].x - pt.x) * (WallSplList[i].x - pt.x) -
                                     (WallSplList[i].z - pt.z) * (WallSplList[i].z - pt.z));
                        if (d >= -0.0005f &&
                            d * d <= TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z) {
                            float hitTime = d / NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z);
                            if (hitTime < 0.0f) {
                                hitTime = 0.0f;
                            }
                            if (hitTime < TerI->hitTime) {
                                hit = 1.0f;
                                norm.x = TerI->pos.x + edge.x * d - WallSplList[i].x;
                                norm.z = TerI->pos.z + edge.z * d - WallSplList[i].z;
                                NuVecNorm(&norm, &norm);
                                TerI->hitType = 1;
                                TerI->hitTime = hitTime;
                                TerI->hitNorm.x = norm.x;
                                TerI->hitNorm.y = norm.y;
                                TerI->hitNorm.z = norm.z;
                                TerI->wallHit = 1;
                                TerI->hitItem = -1;
                                TerI->hitPoly = NULL;
                            }
                        } else if ((WallSplList[i].x - TerI->pos.x) * (WallSplList[i].x - TerI->pos.x) +
                                   (WallSplList[i].z - TerI->pos.z) * (WallSplList[i].z - TerI->pos.z) <=
                                   (TerI->yOffset + 0.0005f) * (TerI->yOffset + 0.0005f)) {
                            hit = 1.0f;
                            norm.x = TerI->pos.x - WallSplList[i].x;
                            norm.z = TerI->pos.z - WallSplList[i].z;
                            NuVecNorm(&norm, &norm);
                            TerI->hitType = 0x11;
                            TerI->hitTime = 0.0f;
                            TerI->hitNorm.x = norm.x;
                            TerI->hitNorm.y = norm.y;
                            TerI->hitNorm.z = norm.z;
                            TerI->wallHit = 1;
                            TerI->hitItem = -1;
                            TerI->hitPoly = NULL;
                        }
                    } else if ((WallSplList[i].x - TerI->pos.x) * (WallSplList[i].x - TerI->pos.x) +
                               (WallSplList[i].z - TerI->pos.z) * (WallSplList[i].z - TerI->pos.z) <=
                               (TerI->yOffset + 0.0005f) * (TerI->yOffset + 0.0005f)) {
                        hit = 1.0f;
                        norm.x = TerI->pos.x - WallSplList[i].x;
                        norm.z = TerI->pos.z - WallSplList[i].z;
                        NuVecNorm(&norm, &norm);
                        TerI->hitType = 0x11;
                        TerI->hitTime = 0.0f;
                        TerI->hitNorm.x = norm.x;
                        TerI->hitNorm.y = norm.y;
                        TerI->hitNorm.z = norm.z;
                        TerI->wallHit = 1;
                        TerI->hitItem = -1;
                        TerI->hitPoly = NULL;
                    }
                } else if ((WallSplList[i].x - TerI->pos.x) * (WallSplList[i].x - TerI->pos.x) +
                           (WallSplList[i].z - TerI->pos.z) * (WallSplList[i].z - TerI->pos.z) <=
                           (TerI->yOffset + 0.0005f) * (TerI->yOffset + 0.0005f)) {
                    hit = 1.0f;
                    norm.x = TerI->pos.x - WallSplList[i].x;
                    norm.z = TerI->pos.z - WallSplList[i].z;
                    NuVecNorm(&norm, &norm);
                    TerI->hitType = 0x11;
                    TerI->hitTime = 0.0f;
                    TerI->hitNorm.x = norm.x;
                    TerI->hitNorm.y = norm.y;
                    TerI->hitNorm.z = norm.z;
                    TerI->wallHit = 1;
                    TerI->hitItem = -1;
                    TerI->hitPoly = NULL;
                }
            }
        }
    }

    return hit;
}

/* Tests the swept sphere in TerI against wall splines, all scanned terrain polygons in
 * TerrOverRideScan or TerI->scanBuf, and active collision spheres in SphereData, updating
 * PlatCrush, plathitid, and TerI hit state, and clearing TerrOverRideScan. */
int HitTerrain(void) {
    TerScanSlot *scanPtr;
    float d0End;
    float d0Start;
    float d1End;
    float d1Start;
    float radius;
    int hit;
    int i;

    d0End = 0.0f;
    d0Start = 0.0f;
    d1End = 0.0f;
    d1Start = 0.0f;

    if (TerrOverRideScan == NULL) {
        scanPtr = &TerI->scanBuf[0];
    } else {
        scanPtr = TerrOverRideScan;
    }

    hit = 0;
    radius = TerI->yOffset;
    TerI->wallHit = 0;
    TerI->hitType = 0;
    TerI->hitTime = 999.9f;
    HitWallSpline();
    TerI->moveXZLen = NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z);

nextBlock:
    while (scanPtr->hdr.count > 0) {
        int polyCount = scanPtr->hdr.count;
        int itemIdx = scanPtr->hdr.itemIdx;
        TerPoly **polyPtr = (TerPoly **)(scanPtr + 1);

        TerI->relPos.x = TerI->pos.x - CurTerr->items[itemIdx].pos.x;
        TerI->relPos.y = TerI->pos.y - CurTerr->items[itemIdx].pos.y;
        TerI->relPos.z = TerI->pos.z - CurTerr->items[itemIdx].pos.z;
        TerI->relEnd.x = TerI->pos.x + TerI->move.x - CurTerr->items[itemIdx].pos.x;
        TerI->relEnd.y = TerI->pos.y + TerI->move.y - CurTerr->items[itemIdx].pos.y;
        TerI->relEnd.z = TerI->pos.z + TerI->move.z - CurTerr->items[itemIdx].pos.z;

        while (polyCount > 0) {
            TerPoly *poly = *polyPtr;
            int checkPoly = 0;

            while (poly->flags3 == 0x6f) {
            }

            d0End = poly->norm[0].x * (TerI->relEnd.x - poly->v[0].x) +
                    poly->norm[0].y * (TerI->relEnd.y - poly->v[0].y) +
                    poly->norm[0].z * (TerI->relEnd.z - poly->v[0].z) - radius - TerI->planeBias;
            if (d0End < 0.0f) {
                d0Start = poly->norm[0].x * (TerI->relPos.x - poly->v[0].x) +
                          poly->norm[0].y * (TerI->relPos.y - poly->v[0].y) +
                          poly->norm[0].z * (TerI->relPos.z - poly->v[0].z) - radius;
                if (d0Start > -radius) {
                    checkPoly = 1;
                }
            }

            if (poly->norm[1].y < 65536.0f) {
                d1End = poly->norm[1].x * (TerI->relEnd.x - poly->v[3].x) +
                        poly->norm[1].y * (TerI->relEnd.y - poly->v[3].y) +
                        poly->norm[1].z * (TerI->relEnd.z - poly->v[3].z) - radius - TerI->planeBias;
                if (d1End < 0.0f) {
                    d1Start = poly->norm[1].x * (TerI->relPos.x - poly->v[3].x) +
                              poly->norm[1].y * (TerI->relPos.y - poly->v[3].y) +
                              poly->norm[1].z * (TerI->relPos.z - poly->v[3].z) - radius;
                    if (d1Start > -radius) {
                        checkPoly = 1;
                    }
                }
            }

            if (checkPoly && HitPoly(poly, d0Start, d0End, d1Start, d1End)) {
                hit = 1;
                TerI->hitItem = scanPtr->hdr.itemIdx;
                if ((TerI->hitType & 0x10) && (TerI->hitPoly->flags2 & 0x80)) {
                    PlatCrush = TerI->hitPoly->surface + 1;
                }
            }

            polyPtr++;
            polyCount--;
        }

        scanPtr = (TerScanSlot *)polyPtr;
    }

    if (scanPtr->hdr.count < 0) {
        while (scanPtr->hdr.count < 0) {
            scanPtr += ABS(scanPtr->hdr.count) + 1;
        }
        goto nextBlock;
    }

    for (i = 0; i < curSphereter; i++) {
        NUVEC pt;

        pt = SphereData[i].pos;
        pt.y = pt.y * TerI->sphereYScale - TerI->yOffset * TerI->sphereYOffScale;
        DeRotatePoint(&pt);
        hit |= CheckSphereTer(&pt, SphereData[i].radius);
    }

    if (TerI->hitType != 0 && TerI->hitItem != -1 &&
        CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
        plathitid = CurTerr->items[TerI->hitItem].instId;
    }

    TerrOverRideScan = NULL;
    return hit;
}

/* Tests the swept sphere in TerI against a single terrain polygon belonging to
 * CurTerr->items[itemIdx], updating TerI hit state and returning non-zero on a hit. */
int HitTerrPoly(TerPoly *poly, int itemIdx) {
    float d0End;
    float d0Start;
    float d1End;
    float d1Start;
    float radius;
    int hit;
    int checkPoly;

    d0End = 0.0f;
    d0Start = 0.0f;
    d1End = 0.0f;
    d1Start = 0.0f;

    hit = 0;
    radius = TerI->yOffset;
    TerI->hitType = 0;
    TerI->hitTime = 999.9f;
    TerI->moveXZLen = NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z);

    TerI->relPos.x = TerI->pos.x - CurTerr->items[itemIdx].pos.x;
    TerI->relPos.y = TerI->pos.y - CurTerr->items[itemIdx].pos.y;
    TerI->relPos.z = TerI->pos.z - CurTerr->items[itemIdx].pos.z;
    TerI->relEnd.x = TerI->pos.x + TerI->move.x - CurTerr->items[itemIdx].pos.x;
    TerI->relEnd.y = TerI->pos.y + TerI->move.y - CurTerr->items[itemIdx].pos.y;
    TerI->relEnd.z = TerI->pos.z + TerI->move.z - CurTerr->items[itemIdx].pos.z;

    checkPoly = 0;
    d0End = poly->norm[0].x * (TerI->relEnd.x - poly->v[0].x) +
            poly->norm[0].y * (TerI->relEnd.y - poly->v[0].y) +
            poly->norm[0].z * (TerI->relEnd.z - poly->v[0].z) - radius - TerI->planeBias;
    if (d0End < 0.0f) {
        d0Start = poly->norm[0].x * (TerI->relPos.x - poly->v[0].x) +
                  poly->norm[0].y * (TerI->relPos.y - poly->v[0].y) +
                  poly->norm[0].z * (TerI->relPos.z - poly->v[0].z) - radius;
        if (d0Start > -radius) {
            checkPoly = 1;
        }
    }

    if (poly->norm[1].y < 65536.0f) {
        d1End = poly->norm[1].x * (TerI->relEnd.x - poly->v[3].x) +
                poly->norm[1].y * (TerI->relEnd.y - poly->v[3].y) +
                poly->norm[1].z * (TerI->relEnd.z - poly->v[3].z) - radius - TerI->planeBias;
        if (d1End < 0.0f) {
            d1Start = poly->norm[1].x * (TerI->relPos.x - poly->v[3].x) +
                      poly->norm[1].y * (TerI->relPos.y - poly->v[3].y) +
                      poly->norm[1].z * (TerI->relPos.z - poly->v[3].z) - radius;
            if (d1Start > -radius) {
                checkPoly = 1;
            }
        }
    }

    if (checkPoly) {
        if (HitPoly(poly, d0Start, d0End, d1Start, d1End)) {
            hit = 1;
            TerI->hitItem = itemIdx;
        }
    }

    return hit;
}

/* Returns the 3D cross product of a and b (our static inline helper for TerCrossProduct, guess). */
static inline NUVEC TerCrossProductInline(NUVEC4 *a, NUVEC4 *b) {
    NUVEC res;

    res.x = a->y * b->z - a->z * b->y;
    res.y = a->z * b->x - a->x * b->z;
    res.z = a->x * b->y - a->y * b->x;
    return res;
}

/* Scans static terrain, pickup instances, moving/rotating platforms (when scanPlats is set),
 * and wall splines around the swept volume in TerI, filling TerI->scanBuf and WallSplList
 * while Y-scaling polygons into ScaleTerrain as needed, then clears TerrOverRideScan. */
void ScanTerrain(int scanPlats, int mask, int flags2Mask) {
    NUVEC4 v[4];
    NUVEC4 norm[2];
    TerScanSlot *outEnd;
    TerScanSlot *outHdr;
    TerScanSlot *outPtr;
    float range;
    float minX;
    float maxX;
    float maxY;
    float minY;
    float minZ;
    float maxZ;
    float relMaxX;
    float relMinX;
    float relMaxY;
    float relMinY;
    float relMaxZ;
    float relMinZ;
    int scaleIdx;
    int i;
    int j;
    int outCount;
    int platCount;
    short *gridPtr;
    TerWallSpline *spline;

    ScaleTerrain = ScaleTerrainT1;
    platinrange = 0;
    TerI->field86 = -1;
    outEnd = &TerI->scanBuf[509];
    scaleIdx = 0;
    outHdr = &TerI->scanBuf[0];
    outPtr = &TerI->scanBuf[1];
    outCount = 0;

    if (TerI->scanMode != 1) {
        range = NuFsqrt(TerI->move.x * TerI->move.x +
                        TerI->move.y * TerI->move.y +
                        TerI->move.z * TerI->move.z) +
                (TerI->yOffset + 1.0f);
        maxX = TerI->pos.x + 0.05f + range;
        minX = TerI->pos.x - 0.05f - range;
        maxY = TerI->pos.y + 0.05f + range * TerI->sphereYOffScale;
        minY = TerI->pos.y - 0.05f - range * TerI->sphereYOffScale;
        maxZ = TerI->pos.z + 0.05f + range;
        minZ = TerI->pos.z - 0.05f - range;
        range = range * range;
    } else {
        if (TerI->move.x > 0.0f) {
            minX = TerI->pos.x - 0.02f - TerI->yOffset;
            maxX = TerI->pos.x + TerI->move.x + 0.02f + TerI->yOffset;
        } else {
            maxX = TerI->pos.x + 0.02f + TerI->yOffset;
            minX = TerI->pos.x + TerI->move.x - 0.02f - TerI->yOffset;
        }

        if (TerI->move.y > 0.0f) {
            minY = TerI->pos.y - 0.02f - TerI->yOffset;
            maxY = TerI->pos.y + TerI->move.y + 0.02f + TerI->yOffset;
        } else {
            maxY = TerI->pos.y + 0.02f + TerI->yOffset;
            minY = TerI->pos.y + TerI->move.y - 0.02f - TerI->yOffset;
        }

        if (TerI->move.z > 0.0f) {
            minZ = TerI->pos.z - 0.02f - TerI->yOffset;
            maxZ = TerI->pos.z + TerI->move.z + 0.02f + TerI->yOffset;
        } else {
            maxZ = TerI->pos.z + 0.02f + TerI->yOffset;
            minZ = TerI->pos.z + TerI->move.z - 0.02f - TerI->yOffset;
        }

        range = (minX - maxX) * (minX - maxX) +
                (minY - maxY) * (minY - maxY) +
                (minZ - maxZ) * (minZ - maxZ);
        range += 0.02f;
    }

    for (i = 0; i < CurTerr->numCells; i++) {
        if (CurTerr->cells[i].minX <= maxX &&
            CurTerr->cells[i].minZ <= maxZ &&
            CurTerr->cells[i].maxX >= minX &&
            CurTerr->cells[i].maxZ >= minZ) {
            gridPtr = &CurTerr->gridIndices[CurTerr->cells[i].start];
            for (j = 0; j < CurTerr->cells[i].count; j++, gridPtr++) {
                TerItem *item = &CurTerr->items[*gridPtr];

                if (item->min.x <= maxX && item->min.y <= maxY && item->min.z <= maxZ &&
                    item->max.x >= minX && item->max.y > minY && item->max.z > minZ &&
                    item->type != TER_ITEM_NONE) {
                    TerGroup *group = (TerGroup *)item->data;

                    relMinX = minX - item->pos.x;
                    relMaxX = maxX - item->pos.x;
                    relMinY = minY - item->pos.y;
                    relMaxY = maxY - item->pos.y;
                    relMinZ = minZ - item->pos.z;
                    relMaxZ = maxZ - item->pos.z;

                    while (group->id >= 0) {
                        int polyCount = group->numPolys;
                        TerPoly *poly = (TerPoly *)(group + 1);

                        if (group->minX <= relMaxX && group->maxX > relMinX &&
                            group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                            while (polyCount > 0) {
                                if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                    poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                    poly->minY <= relMaxY && poly->maxY > relMinY &&
                                    outPtr < outEnd &&
                                    (poly->extra == 0 || (poly->extra & mask) != 0) &&
                                    (poly->flags2 & flags2Mask) != 0x40) {
                                    if (TerI->sphereYOffScale == 1.0f) {
                                        outPtr->poly = poly;
                                        outCount++;
                                        outPtr++;
                                    } else {
                                        float invLen;

                                        ScaleTerrain[scaleIdx].surface = poly->surface;
                                        ScaleTerrain[scaleIdx].extra = poly->extra;
                                        ScaleTerrain[scaleIdx].flags2 = poly->flags2;
                                        ScaleTerrain[scaleIdx].flags3 = poly->flags3;

                                        ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                        ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                        ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                        ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                        ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                        ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                        ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        if (poly->norm[1].y < 65535.0f) {
                                            ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                            ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                            ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            invLen = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                    poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                    poly->norm[1].z * poly->norm[1].z);
                                            ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * invLen;
                                            ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * invLen;
                                            ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * invLen;
                                        } else {
                                            ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                                        }

                                        invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                poly->norm[0].z * poly->norm[0].z);
                                        ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                                        ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                                        ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;

                                        outPtr->poly = &ScaleTerrain[scaleIdx];
                                        outCount++;
                                        outPtr++;
                                        scaleIdx++;
                                    }
                                }
                                poly++;
                                polyCount--;
                            }
                            group = (TerGroup *)poly;
                        } else {
                            group = (TerGroup *)(poly + polyCount);
                        }
                    }

                    if (outCount != 0) {
                        outHdr->hdr.count = outCount;
                        outHdr->hdr.itemIdx = *gridPtr;
                        outCount = 0;
                        outHdr = outPtr;
                        outPtr = outHdr + 1;
                    }
                }
            }
        }
    }

    if (curPickInst != 0) {
        for (i = 0; i < curPickInst; i++) {
            TerItem *item = &CurTerr->items[i + 2048];

            relMaxX = maxX - item->pos.x;
            relMinX = minX - item->pos.x;
            relMaxY = maxY - item->pos.y;
            relMinY = minY - item->pos.y;
            relMinZ = minZ - item->pos.z;
            relMaxZ = maxZ - item->pos.z;

            if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
                item->type != TER_ITEM_NONE) {
                TerGroup *group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    int polyCount = group->numPolys;
                    TerPoly *poly = (TerPoly *)(group + 1);

                    if (group->minX <= relMaxX && group->maxX > relMinX &&
                        group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                        while (polyCount > 0) {
                            if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                poly->minY <= relMaxY && poly->maxY > relMinY &&
                                outPtr < outEnd &&
                                (poly->extra == 0 || (poly->extra & mask) != 0) &&
                                (poly->flags2 & flags2Mask) != 0x40) {
                                if (TerI->sphereYOffScale == 1.0f) {
                                    outPtr->poly = poly;
                                    outCount++;
                                    outPtr++;
                                } else {
                                    float invLen;

                                    ScaleTerrain[scaleIdx].surface = poly->surface;
                                    ScaleTerrain[scaleIdx].extra = poly->extra;
                                    ScaleTerrain[scaleIdx].flags2 = poly->flags2;
                                    ScaleTerrain[scaleIdx].flags3 = poly->flags3;

                                    ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                    ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                    ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                    ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                    ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                    ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                    ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                    ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                    ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                    if (poly->norm[1].y < 65535.0f) {
                                        ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                        ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                        ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        invLen = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                poly->norm[1].z * poly->norm[1].z);
                                        ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * invLen;
                                        ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * invLen;
                                        ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * invLen;
                                    } else {
                                        ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                                    }

                                    invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                            poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                            poly->norm[0].z * poly->norm[0].z);
                                    ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                                    ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                                    ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;

                                    outPtr->poly = &ScaleTerrain[scaleIdx];
                                    outCount++;
                                    outPtr++;
                                    scaleIdx++;
                                }
                            }
                            poly++;
                            polyCount--;
                        }
                        group = (TerGroup *)poly;
                    } else {
                        group = (TerGroup *)(poly + polyCount);
                    }
                }

                if (outCount != 0) {
                    outHdr->hdr.count = outCount;
                    outHdr->hdr.itemIdx = i + 2048;
                    outCount = 0;
                    outHdr = outPtr;
                    outPtr = outHdr + 1;
                }
            }
        }
    }

    TerI->platScanStart = outHdr;
    i = 256;
    maxZ += 0.05f;
    minX -= 0.05f;
    maxX += 0.05f;
    minY -= 0.05f;
    maxY += 0.05f;
    minZ -= 0.05f;

    if (scanPlats) {
        if (minX > CurTerr->camMin.x && maxX < CurTerr->camMax.x &&
            minZ > CurTerr->camMin.z && maxZ < CurTerr->camMax.z) {
            gridPtr = CurTerr->activePlats;
            platCount = CurTerr->numActivePlats;
        } else {
            gridPtr = &CurTerr->gridIndices[CurTerr->cells[i].start];
            platCount = CurTerr->cells[i].count;
        }

        while (platCount > 0) {
            TerItem *item = &CurTerr->items[*gridPtr];
            int active = 1;

            if (CurTerr->platforms[item->instId].instFlags != NULL) {
                if (!CurTerr->platforms[item->instId].instFlags->visible) {
                    active = 0;
                }
            }

            if (active) {
                if (CurTerr->platforms[item->instId].mtx != NULL) {
                    if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                        relMinX = minX - item->pos.x;
                        relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) - item->pos.x;
                    } else {
                        relMaxX = maxX - item->pos.x;
                        relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) - item->pos.x;
                    }
                    if (CurTerr->platforms[item->instId].mtx->_31 > CurTerr->platforms[item->instId].oldMtx._31) {
                        relMinY = minY - item->pos.y;
                        relMaxY = maxY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) - item->pos.y;
                    } else {
                        relMaxY = maxY - item->pos.y;
                        relMinY = minY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) - item->pos.y;
                    }
                    if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                        relMinZ = minZ - item->pos.z;
                        relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) - item->pos.z;
                    } else {
                        relMaxZ = maxZ - item->pos.z;
                        relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) - item->pos.z;
                    }
                } else {
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX - item->pos.x;
                    relMaxY = maxY - item->pos.y;
                    relMinY = minY - item->pos.y;
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ - item->pos.z;
                }

                if (CurTerr->platforms[item->instId].flag0) {
                    float dx = (maxX + minX) * 0.5f - item->pos.x;
                    float dy = ((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale;
                    float dz = (maxZ + minZ) * 0.5f - item->pos.z;
                    float distSqr = dx * dx + dy * dy + dz * dz;

                    if (item->type != TER_ITEM_NONE && distSqr < item->radiusSqr + range) {
                        TerGroup *group = (TerGroup *)item->data;

                        while (group->id >= 0) {
                            int polyCount = group->numPolys;
                            TerPoly *poly = (TerPoly *)(group + 1);

                            while (polyCount > 0) {
                                if (outPtr < outEnd &&
                                    (poly->extra == 0 || (poly->extra & mask) != 0) &&
                                    (poly->flags2 & flags2Mask) != 0x40) {
                                    v[0].x = poly->v[0].x;
                                    v[0].y = poly->v[0].y;
                                    v[0].z = poly->v[0].z;
                                    v[0].w = 0.0f;

                                    v[1].x = poly->v[1].x;
                                    v[1].y = poly->v[1].y;
                                    v[1].z = poly->v[1].z;
                                    v[1].w = 0.0f;

                                    v[2].x = poly->v[2].x;
                                    v[2].y = poly->v[2].y;
                                    v[2].z = poly->v[2].z;
                                    v[2].w = 0.0f;

                                    NuVec4MtxTransformVU0(&v[0], &v[0], CurTerr->platforms[item->instId].mtx);
                                    NuVec4MtxTransformVU0(&v[1], &v[1], CurTerr->platforms[item->instId].mtx);
                                    NuVec4MtxTransformVU0(&v[2], &v[2], CurTerr->platforms[item->instId].mtx);

                                    norm[0].x = poly->norm[0].x;
                                    norm[0].y = poly->norm[0].y;
                                    norm[0].z = poly->norm[0].z;
                                    norm[0].w = 0.0f;
                                    NuVec4MtxTransformVU0(&norm[0], &norm[0], CurTerr->platforms[item->instId].mtx);

                                    if (poly->norm[1].y < 65535.0f) {
                                        v[3].x = poly->v[3].x;
                                        v[3].y = poly->v[3].y;
                                        v[3].z = poly->v[3].z;
                                        v[3].w = 0.0f;
                                        NuVec4MtxTransformVU0(&v[3], &v[3], CurTerr->platforms[item->instId].mtx);

                                        norm[1].x = poly->norm[1].x;
                                        norm[1].y = poly->norm[1].y;
                                        norm[1].z = poly->norm[1].z;
                                        norm[1].w = 0.0f;
                                        NuVec4MtxTransformVU0(&norm[1], &norm[1], CurTerr->platforms[item->instId].mtx);
                                    } else {
                                        v[3] = v[2];
                                    }

                                    if ((v[0].x > relMinX || v[1].x > relMinX || v[2].x > relMinX || v[3].x > relMinX) &&
                                        (v[0].x < relMaxX || v[1].x < relMaxX || v[2].x < relMaxX || v[3].x < relMaxX) &&
                                        (v[0].z > relMinZ || v[1].z > relMinZ || v[2].z > relMinZ || v[3].z > relMinZ) &&
                                        (v[0].z < relMaxZ || v[1].z < relMaxZ || v[2].z < relMaxZ || v[3].z < relMaxZ)) {
                                        float invLen;

                                        platinrange = 1;
                                        ScaleTerrain[scaleIdx].surface = poly->surface;
                                        ScaleTerrain[scaleIdx].extra = poly->extra;
                                        ScaleTerrain[scaleIdx].flags2 = poly->flags2;
                                        ScaleTerrain[scaleIdx].flags3 = poly->flags3;

                                        ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                                        ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                                        ScaleTerrain[scaleIdx].v[0].y = (v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                                        ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                                        ScaleTerrain[scaleIdx].v[1].y = (v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                                        ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                                        ScaleTerrain[scaleIdx].v[2].y = (v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        if (poly->norm[1].y < 65535.0f) {
                                            ScaleTerrain[scaleIdx].v[3].x = v[3].x;
                                            ScaleTerrain[scaleIdx].v[3].z = v[3].z;
                                            ScaleTerrain[scaleIdx].v[3].y = (v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            v[0].x = ScaleTerrain[scaleIdx].v[1].x - ScaleTerrain[scaleIdx].v[3].x;
                                            v[0].y = ScaleTerrain[scaleIdx].v[1].y - ScaleTerrain[scaleIdx].v[3].y;
                                            v[0].z = ScaleTerrain[scaleIdx].v[1].z - ScaleTerrain[scaleIdx].v[3].z;
                                            v[1].x = ScaleTerrain[scaleIdx].v[2].x - ScaleTerrain[scaleIdx].v[3].x;
                                            v[1].y = ScaleTerrain[scaleIdx].v[2].y - ScaleTerrain[scaleIdx].v[3].y;
                                            v[1].z = ScaleTerrain[scaleIdx].v[2].z - ScaleTerrain[scaleIdx].v[3].z;
                                            ScaleTerrain[scaleIdx].norm[1] = TerCrossProductInline(&v[0], &v[1]);

                                            invLen = 1.0f / NuFsqrt(ScaleTerrain[scaleIdx].norm[1].x * ScaleTerrain[scaleIdx].norm[1].x +
                                                                    ScaleTerrain[scaleIdx].norm[1].y * ScaleTerrain[scaleIdx].norm[1].y +
                                                                    ScaleTerrain[scaleIdx].norm[1].z * ScaleTerrain[scaleIdx].norm[1].z);
                                            ScaleTerrain[scaleIdx].norm[1].x *= invLen;
                                            ScaleTerrain[scaleIdx].norm[1].y *= invLen;
                                            ScaleTerrain[scaleIdx].norm[1].z *= invLen;
                                        } else {
                                            ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                                        }

                                        v[0].x = ScaleTerrain[scaleIdx].v[2].x - ScaleTerrain[scaleIdx].v[0].x;
                                        v[0].y = ScaleTerrain[scaleIdx].v[2].y - ScaleTerrain[scaleIdx].v[0].y;
                                        v[0].z = ScaleTerrain[scaleIdx].v[2].z - ScaleTerrain[scaleIdx].v[0].z;
                                        v[1].x = ScaleTerrain[scaleIdx].v[1].x - ScaleTerrain[scaleIdx].v[0].x;
                                        v[1].y = ScaleTerrain[scaleIdx].v[1].y - ScaleTerrain[scaleIdx].v[0].y;
                                        v[1].z = ScaleTerrain[scaleIdx].v[1].z - ScaleTerrain[scaleIdx].v[0].z;
                                        ScaleTerrain[scaleIdx].norm[0] = TerCrossProductInline(&v[0], &v[1]);

                                        invLen = 1.0f / NuFsqrt(ScaleTerrain[scaleIdx].norm[0].x * ScaleTerrain[scaleIdx].norm[0].x +
                                                                ScaleTerrain[scaleIdx].norm[0].y * ScaleTerrain[scaleIdx].norm[0].y +
                                                                ScaleTerrain[scaleIdx].norm[0].z * ScaleTerrain[scaleIdx].norm[0].z);
                                        ScaleTerrain[scaleIdx].norm[0].x *= invLen;
                                        ScaleTerrain[scaleIdx].norm[0].y *= invLen;
                                        ScaleTerrain[scaleIdx].norm[0].z *= invLen;

                                        outPtr->poly = &ScaleTerrain[scaleIdx];
                                        outCount++;
                                        outPtr++;
                                        scaleIdx++;
                                    }
                                }
                                poly++;
                                polyCount--;
                            }
                            group = (TerGroup *)poly;
                        }

                        if (outCount != 0) {
                            outHdr->hdr.count = outCount;
                            outHdr->hdr.itemIdx = *gridPtr;
                            outCount = 0;
                            outHdr = outPtr;
                            outPtr = outHdr + 1;
                        }
                    }
                } else {
                    if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                        item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
                        item->type != TER_ITEM_NONE) {
                        TerGroup *group = (TerGroup *)item->data;

                        while (group->id >= 0) {
                            int polyCount = group->numPolys;
                            TerPoly *poly = (TerPoly *)(group + 1);

                            if (group->minX <= relMaxX && group->maxX > relMinX &&
                                group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                while (polyCount > 0) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        poly->minY <= relMaxY && poly->maxY > relMinY &&
                                        outPtr < outEnd &&
                                        (poly->extra == 0 || (poly->extra & mask) != 0) &&
                                        (poly->flags2 & flags2Mask) != 0x40) {
                                        platinrange = 1;
                                        if (TerI->sphereYOffScale == 1.0f) {
                                            outPtr->poly = poly;
                                            outCount++;
                                            outPtr++;
                                        } else {
                                            float invLen;

                                            ScaleTerrain[scaleIdx].surface = poly->surface;
                                            ScaleTerrain[scaleIdx].extra = poly->extra;
                                            ScaleTerrain[scaleIdx].flags2 = poly->flags2;
                                            ScaleTerrain[scaleIdx].flags3 = poly->flags3;

                                            ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                            ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                            ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                            ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                            ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                            ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                            ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            if (poly->norm[1].y < 65535.0f) {
                                                ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                                ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                                ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                invLen = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                        poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                        poly->norm[1].z * poly->norm[1].z);
                                                ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * invLen;
                                                ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * invLen;
                                                ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * invLen;
                                            } else {
                                                ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                                            }

                                            invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                    poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                    poly->norm[0].z * poly->norm[0].z);
                                            ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                                            ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                                            ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;

                                            outPtr->poly = &ScaleTerrain[scaleIdx];
                                            outCount++;
                                            outPtr++;
                                            scaleIdx++;
                                        }
                                    }
                                    poly++;
                                    polyCount--;
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + polyCount);
                            }
                        }

                        if (outCount != 0) {
                            outHdr->hdr.count = outCount;
                            outHdr->hdr.itemIdx = *gridPtr;
                            outCount = 0;
                            outHdr = outPtr;
                            outPtr = outHdr + 1;
                        }
                    }
                }
            }

            platCount--;
            gridPtr++;
        }
    }

    outHdr->hdr.count = 0;
    outHdr->hdr.itemIdx = 0;
    maxZ += 0.02f;
    minX -= 0.02f;
    minZ -= 0.02f;
    maxX += 0.02f;
    WallSplCount = 0;

    spline = (TerWallSpline *)CurTerr->wallSplines;
    while (spline != NULL) {
        for (i = 0; i < spline->count; i += 16) {
            int endIdx;

            if (spline->pts[i].y == 2147483648.0f) {
                endIdx = spline->count;
            } else if (spline->pts[i + 1].y >= minX &&
                       spline->pts[i].y <= maxX &&
                       spline->pts[i + 3].y >= minZ &&
                       spline->pts[i + 2].y <= maxZ) {
                endIdx = MIN(i + 16, spline->count);
            } else {
                endIdx = 0;
            }

            for (j = i; j < endIdx; j++) {
                if (((spline->pts[j].x >= minX && spline->pts[j + 1].x <= maxX) ||
                     (spline->pts[j + 1].x >= minX && spline->pts[j].x <= maxX)) &&
                    ((spline->pts[j].z >= minZ && spline->pts[j + 1].z <= maxZ) ||
                     (spline->pts[j + 1].z >= minZ && spline->pts[j].z <= maxZ))) {
                    if (WallSplCount < 64) {
                        WallSplList[WallSplCount++] = spline->pts[j];
                        WallSplList[WallSplCount++] = spline->pts[j + 1];
                    }
                }
            }
        }
        spline = ((TerWallSpline **)spline)[-1];
    }

    TerrOverRideScan = NULL;
}

/* Copies the hit polygon into TerrPolyInfo and records TerrPoly / TerrPolyObj for polygon hits (our inline helper, guess). */
static inline void StoreTerrPolyInfo(void) {
    switch (TerI->hitType) {
    case 0:
    case 4:
    case 0x14:
        break;
    case 1:
    case 2:
    case 3:
    case 0x11:
    case 0x12:
    case 0x13:
        if (TerI->hitItem != -1) {
            TerrPolyInfo = *TerI->hitPoly;
            TerrPoly = &TerrPolyInfo;
            TerrPolyObj = TerI->hitItem;
        }
        break;
    }
}

/* Deflects vector v out of a plane with normal norm plus a small 0.0003f pushout (our inline helper for FullDeflect, guess). */
static inline void FullDeflectInline(NUVEC *v, NUVEC *norm) {
    float dot;

    dot = norm->x * -v->x + norm->y * -v->y + norm->z * -v->z;
    dot += 0.0003f;
    v->x = norm->x * dot + v->x;
    v->y = norm->y * dot + v->y;
    v->z = norm->z * dot + v->z;
}

/* Allocates a free tracking slot in CurTerr->unk4cd0 (our inline helper for AllocTerrId, guess). */
static inline TerUnk18 *AllocTerrIdInline(void) {
    int i;

    if (CurTerr == NULL) {
        return NULL;
    }
    for (i = 0; i < 4; i++) {
        if (CurTerr->unk4cd0[i].field00 == 0) {
            return &CurTerr->unk4cd0[i];
        }
    }
    return NULL;
}

/* Stores the hit polygon info, rotates and normalizes TerI->hitNorm for edge/vertex/sphere hits,
 * and computes the Y-unscaled world normal in TerI->worldNorm. */
void TerrainImpactNorm(void) {
    StoreTerrPolyInfo();

    switch (TerI->hitType) {
    case 4:
    case 0x14:
        terrhitflags |= 4;
        /* fall through */
    case 2:
    case 3:
    case 0x12:
    case 0x13:
        RotateVec(&TerI->hitNorm, &TerI->hitNorm);
        if (!(TerI->hitType & 0x10)) {
            TerI->hitNorm.x *= TerI->invRadius;
            TerI->hitNorm.y *= TerI->invRadius;
            TerI->hitNorm.z *= TerI->invRadius;
        }
        /* fall through */
    case 1:
    case 0x11:
        if (TerI->sphereYOffScale == 1.0f) {
            TerI->worldNorm.x = TerI->hitNorm.x;
            TerI->worldNorm.y = TerI->hitNorm.y;
            TerI->worldNorm.z = TerI->hitNorm.z;
        } else {
            float invLen;

            invLen = 1.0f / NuFsqrt(TerI->hitNorm.x * TerI->hitNorm.x +
                                    TerI->hitNorm.y * TerI->hitNorm.y * TerI->invSphereYScaleSqr +
                                    TerI->hitNorm.z * TerI->hitNorm.z);
            TerI->worldNorm.x = TerI->hitNorm.x * invLen;
            TerI->worldNorm.z = TerI->hitNorm.z * invLen;
            TerI->worldNorm.y = TerI->hitNorm.y * TerI->sphereYScale * invLen;
        }
        break;
    }
}

/* Stores the hit polygon info and writes the ray displacement to the impact point into ray
 * (scaled by clamped hitTime for swept hits, zeroed for overlaps, untouched on miss). */
void RayImpact(NUVEC *ray) {
    StoreTerrPolyInfo();

    switch (TerI->hitType) {
    case 0:
        break;
    case 1:
    case 2:
    case 3:
    case 4:
        TerI->hitTime -= TerI->hitTimeBias;
        if (TerI->hitTime < 0.0f) {
            TerI->hitTime = 0.0f;
        }
        ray->x = TerI->move.x * TerI->hitTime;
        ray->y = TerI->move.y * TerI->hitTime;
        ray->z = TerI->move.z * TerI->hitTime;
        break;
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
        ray->x = 0.0f;
        ray->y = 0.0f;
        ray->z = 0.0f;
        break;
    }
}

/* Resolves a swept-sphere terrain collision in TerI: saves the hit polygon, computes the
 * wall/floor slope threshold, advances position or deflects remaining movement and velocity
 * against wall or floor contacts, and updates CurTrackInfo / TerrWallNorm / platform flags. */
void TerrainImpact(NUVEC *outPos, NUVEC *vel, char *groundFlags) {
    float wallThresh;

    wallThresh = 0.0f;
    StoreTerrPolyInfo();

    if (TerI->hitType != 0) {
        if (TerI->hitPoly != NULL) {
            wallThresh = TerI->hitNorm.x * TerI->hitPoly->norm[0].x +
                         TerI->hitNorm.y * TerI->hitPoly->norm[0].y +
                         TerI->hitNorm.z * TerI->hitPoly->norm[0].z;
        } else {
            wallThresh = 0.707f;
        }

        if (TerI->hitItem != -1 && CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
            if ((TerI->hitType & 0xf) >= 2 && wallThresh < 0.95f) {
                wallThresh = 0.98f;
                if ((TerI->hitPoly->flags3 & 0x7c) == 4) {
                    TerI->pos.x += TerI->hitNorm.x * 0.001f;
                    TerI->pos.z += TerI->hitNorm.z * 0.001f;
                    wallThresh = 1.1f;
                }
            } else {
                wallThresh = 0.707f;
            }
        } else {
            wallThresh = -1.1f;
            if (TerI->wallHit != 0) {
                wallThresh = 1.1f;
            }
        }

        if (wallover != 0.0f) {
            wallThresh = wallover;
        }
    }

    switch (TerI->hitType) {
    case 0:
        groundFlags[0] = 0;
        outPos->x = TerI->pos.x + TerI->move.x;
        outPos->y = (TerI->pos.y + TerI->move.y) * TerI->sphereYOffScale - TerI->yOffset * TerI->sphereYOffScale;
        outPos->z = TerI->pos.z + TerI->move.z;
        break;
    case 1:
    case 2:
    case 3:
    case 4: {
        float dx;
        float dy;
        float dz;

        TerI->hitTime -= TerI->hitTimeBias;
        if (TerI->hitTime < 0.0f) {
            TerI->hitTime = 0.0f;
        }

        dx = TerI->move.x * TerI->hitTime;
        dy = TerI->move.y * TerI->hitTime;
        dz = TerI->move.z * TerI->hitTime;
        TerI->pos.x += dx;
        TerI->pos.y += dy;
        TerI->pos.z += dz;
        TerI->move.x -= dx;
        TerI->move.y -= dy;
        TerI->move.z -= dz;

        if (TerI->worldNorm.y < wallThresh) {
            groundFlags[0] = 0;
            terrhitflags |= 1;
            if (TerI->hitItem == -1 || CurTerr->items[TerI->hitItem].type != TER_ITEM_PLATFORM) {
                terrhitflags |= 0x10;
            }

            TerI->pos.x += TerI->hitNorm.x * 0.0006f;
            TerI->move.x += TerI->hitNorm.x * 0.0006f;
            TerI->pos.z += TerI->hitNorm.z * 0.0006f;
            TerI->move.z += TerI->hitNorm.z * 0.0006f;
            vel->x += TerI->hitNorm.x * 0.0009f;
            vel->z += TerI->hitNorm.z * 0.0009f;

            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);

            if (CurTrackInfo == NULL) {
                CurTrackInfo = AllocTerrIdInline();
                CurTrackInfo->field00 = TerI->trackId;
                CurTrackInfo->flags = 0;
                CurTrackInfo->platIdx = 0;
                CurTrackInfo->field08 = 0;
            }
            CurTrackInfo->field0a = 4;
            CurTrackInfo->wallNorm = TerI->worldNorm;
            TerrWallNorm = TerI->worldNorm;
        } else {
            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);
            terrhitflags |= 2;
            groundFlags[0] = 1;
            groundFlags[1] = 1;
            TerI->pos.y += TerI->hitNorm.y * 0.0003f;
            if (TerI->hitItem != -1 && CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
                CurTerr->platforms[CurTerr->items[TerI->hitItem].instId].flag1 = 1;
            }
        }
        break;
    }
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
        if (TerI->worldNorm.y < wallThresh) {
            TerI->pos.x += TerI->hitNorm.x * 0.005f;
            TerI->pos.y += TerI->hitNorm.y * 0.002f;
            TerI->pos.z += TerI->hitNorm.z * 0.005f;
            TerI->move.x += TerI->hitNorm.x * 0.005f;
            TerI->move.y += TerI->hitNorm.y * 0.002f;
            TerI->move.z += TerI->hitNorm.z * 0.005f;
            groundFlags[0] = 1;

            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);

            if (CurTrackInfo == NULL) {
                CurTrackInfo = AllocTerrIdInline();
                CurTrackInfo->field00 = TerI->trackId;
                CurTrackInfo->flags = 0;
                CurTrackInfo->platIdx = 0;
                CurTrackInfo->field08 = 0;
            }
            CurTrackInfo->field0a = 4;
            CurTrackInfo->wallNorm = TerI->worldNorm;
        } else {
            TerI->pos.y += TerI->hitNorm.y * 0.01f;
            TerI->move.y += TerI->hitNorm.y * 0.01f;
            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);
        }
        break;
    }

    if (TerI->hitType > 0 && TerI->hitType < 0x10 &&
        TerI->hitItem != -1 &&
        CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM &&
        TerI->worldNorm.y >= wallThresh) {
        short platIdx = CurTerr->items[TerI->hitItem].instId;

        if (CurTrackInfo != NULL) {
            CurTrackInfo->field08 = 4;
            CurTrackInfo->platIdx = platIdx;
            CurTrackInfo->flags |= 1;
        } else {
            CurTrackInfo = AllocTerrIdInline();
            if (CurTrackInfo != NULL) {
                TerI->move.y = 0.0f;
                CurTrackInfo->field08 = 4;
                CurTrackInfo->field00 = TerI->trackId;
                CurTrackInfo->flags |= 1;
                CurTrackInfo->platIdx = platIdx;
                vel->y = 0.0f;
            }
        }
    }
}

/* Resolves a platform-displacement sweep in TerI: saves the hit polygon, advances TerI->pos
 * up to impact, updates groundFlags, and returns 1 if already overlapping or unhandled, else 0. */
int TerrainImpactPlatform(char *groundFlags) {
    StoreTerrPolyInfo();

    switch (TerI->hitType) {
    case 0:
        groundFlags[0] = 0;
        TerI->pos.x += TerI->move.x;
        TerI->pos.y += TerI->move.y;
        TerI->pos.z += TerI->move.z;
        return 0;
    case 1:
    case 2:
    case 3:
    case 4:
        TerI->hitTime -= TerI->hitTimeBias;
        if (TerI->hitTime < 0.0f) {
            TerI->hitTime = 0.0f;
        }
        TerI->pos.x += TerI->move.x * TerI->hitTime;
        TerI->pos.y += TerI->move.y * TerI->hitTime;
        TerI->pos.z += TerI->move.z * TerI->hitTime;
        if (TerI->worldNorm.y < 0.707f) {
            groundFlags[0] = 0;
        } else {
            groundFlags[0] = 1;
            groundFlags[1] = 1;
            TerI->pos.y += TerI->hitNorm.y * 0.004f;
        }
        return 0;
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
        return 1;
    }

    return 1;
}

/* Tests moving from TerI->pos to pos while temporarily masking out platform platIdx from
 * TerI->platScanStart; optionally resolves the impact into pos/norm, restores TerI state,
 * and returns 1 if unobstructed or 0 on collision (guess). */
int TerrainPlatformMoveCheck(NUVEC *pos, NUVEC *norm, int platIdx, int resolve, int keepMasked) {
    NUVEC savedMove;
    NUVEC savedHitNorm;
    NUVEC savedWorldNorm;
    TerScanSlot *scanPtr;
    short itemIdx;
    short savedHitItem;
    short savedField86;
    unsigned char savedHitType;
    float savedHitTime;

    itemIdx = CurTerr->platforms[platIdx].terrIdx;
    scanPtr = TerI->platScanStart;
    while (scanPtr->hdr.count > 0) {
        if (scanPtr->hdr.itemIdx == itemIdx) {
            scanPtr->hdr.count = -ABS(scanPtr->hdr.count);
        }
        scanPtr += ABS(scanPtr->hdr.count) + 1;
    }

    if (pos->y > TerI->pos.y && pos->y < TerI->pos.y + 0.01f) {
        TerI->pos.y = pos->y;
    }

    savedMove = TerI->move;
    savedHitItem = TerI->hitItem;
    savedHitType = TerI->hitType;
    savedField86 = TerI->field86;
    savedHitTime = TerI->hitTime;
    savedHitNorm = TerI->hitNorm;
    savedWorldNorm = TerI->worldNorm;

    TerI->move.x = pos->x - TerI->pos.x;
    TerI->move.y = pos->y - TerI->pos.y;
    TerI->move.z = pos->z - TerI->pos.z;
    DerotateMovementVector();
    HitTerrain();

    if (resolve != 0 && TerI->hitType != 0) {
        TerrainImpactNorm();
        TerrainImpactPlatform(TerI->trackId);
        if (norm != NULL) {
            *norm = TerI->hitNorm;
        }
        *pos = TerI->pos;
    }

    TerI->move = savedMove;
    TerI->hitItem = savedHitItem;
    TerI->field86 = savedField86;
    TerI->hitTime = savedHitTime;
    TerI->hitNorm = savedHitNorm;
    TerI->worldNorm = savedWorldNorm;

    scanPtr = TerI->platScanStart;
    if (TerI->hitType < 0x10 || keepMasked == 0) {
        while (scanPtr->hdr.count != 0) {
            if (scanPtr->hdr.itemIdx == itemIdx) {
                scanPtr->hdr.count = ABS(scanPtr->hdr.count);
            }
            scanPtr += ABS(scanPtr->hdr.count) + 1;
        }
    }

    if (TerI->hitType != 0) {
        TerI->hitType = savedHitType;
        return 0;
    }
    TerI->hitType = savedHitType;
    return 1;
}

/* Resolves an object embedded inside a moving or rotating platform by sweeping it out along
 * the reversed platform displacement in a scratch TerInfo, checking floor clearance and
 * surrounding terrain, and updating TerI->pos and CurTrackInfo; returns 0 if resolved or 1 otherwise (guess). */
int TerrainPlatformEmbedded(NUVEC *vel) {
    char groundFlags[2];
    TerInfo *oldTerI;
    TerInfo *newTerI;
    NUVEC4 *v;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;
    TerScanSlot *outHdr;
    TerScanSlot *outPtr;
    int platIdx;
    int savedSphereter;
    int scaleIdx;
    int outCount;
    int polyCount;

    scaleIdx = 0;
    platIdx = CurTerr->items[TerI->hitItem].instId;
    if (CurTerr->platforms[platIdx].mtx != NULL) {
        if (CurTerr->platforms[platIdx].oldMtx._30 != CurTerr->platforms[platIdx].mtx->_30 ||
            CurTerr->platforms[platIdx].oldMtx._31 != CurTerr->platforms[platIdx].mtx->_31 ||
            CurTerr->platforms[platIdx].oldMtx._32 != CurTerr->platforms[platIdx].mtx->_32 ||
            (CurTerr->platforms[platIdx].flag0 &&
             (CurTerr->platforms[platIdx].oldMtx._00 != CurTerr->platforms[platIdx].mtx->_00 ||
              CurTerr->platforms[platIdx].oldMtx._01 != CurTerr->platforms[platIdx].mtx->_01 ||
              CurTerr->platforms[platIdx].oldMtx._02 != CurTerr->platforms[platIdx].mtx->_02 ||
              CurTerr->platforms[platIdx].oldMtx._10 != CurTerr->platforms[platIdx].mtx->_10 ||
              CurTerr->platforms[platIdx].oldMtx._11 != CurTerr->platforms[platIdx].mtx->_11 ||
              CurTerr->platforms[platIdx].oldMtx._12 != CurTerr->platforms[platIdx].mtx->_12 ||
              CurTerr->platforms[platIdx].oldMtx._20 != CurTerr->platforms[platIdx].mtx->_20 ||
              CurTerr->platforms[platIdx].oldMtx._21 != CurTerr->platforms[platIdx].mtx->_21 ||
              CurTerr->platforms[platIdx].oldMtx._22 != CurTerr->platforms[platIdx].mtx->_22))) {
            ScaleTerrain = ScaleTerrainT2;
            savedSphereter = curSphereter;
            curSphereter = 0;
            oldTerI = TerI;
            newTerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
            TerI = newTerI;
            /* Reserve one aligned NUVEC4 before v so v[-1] holds norm[0] adjacent to v[0..2]. */
            v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(0xd0) + sizeof(NUVEC4));

            TerI->yOffset = oldTerI->yOffset;
            TerI->sphereYOffScale = oldTerI->sphereYOffScale;
            TerI->field32 = oldTerI->field32;
            TerI->trackId = oldTerI->trackId;
            TerI->invSphereYScaleSqr = oldTerI->invSphereYScaleSqr;
            TerI->invRadius = oldTerI->invRadius;
            TerI->hitTimeBias = oldTerI->hitTimeBias;
            TerI->sphereYScale = oldTerI->sphereYScale;
            TerI->planeBias = oldTerI->planeBias;
            TerI->radiusSqr = oldTerI->radiusSqr;
            TerI->sphereYScaleSqr = oldTerI->sphereYScaleSqr;
            TerI->scanMode = oldTerI->scanMode;
            TerI->field34 = oldTerI->field34;

            TerI->move.x = (CurTerr->platforms[platIdx].oldMtx._30 - CurTerr->platforms[platIdx].mtx->_30) * 1.73f;
            TerI->move.y = (CurTerr->platforms[platIdx].oldMtx._31 - CurTerr->platforms[platIdx].mtx->_31) * 1.73f * TerI->sphereYScale;
            TerI->move.z = (CurTerr->platforms[platIdx].oldMtx._32 - CurTerr->platforms[platIdx].mtx->_32) * 1.73f;

            if (CurTerr->platforms[platIdx].flag0) {
                NuMtxInvRSS(&tertempmat, &CurTerr->platforms[platIdx].oldMtx);
                tertempvec4.x = oldTerI->pos.x - CurTerr->platforms[platIdx].oldMtx._30;
                tertempvec4.y = (oldTerI->pos.y - TerI->yOffset) * TerI->sphereYOffScale - CurTerr->platforms[platIdx].oldMtx._31;
                tertempvec4.z = oldTerI->pos.z - CurTerr->platforms[platIdx].oldMtx._32;
                tertempvec4.w = 1.0f;
                NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, &tertempmat);
                NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, CurTerr->platforms[platIdx].mtx);
                TerI->move.x = (oldTerI->pos.x - tertempvec4.x) * 1.3f;
                TerI->move.y = (oldTerI->pos.y - (tertempvec4.y * TerI->sphereYScale + TerI->yOffset)) * 1.3f;
                TerI->move.z = (oldTerI->pos.z - tertempvec4.z) * 1.3f;
            }

            outCount = 0;
            outHdr = &TerI->scanBuf[0];
            outPtr = &TerI->scanBuf[1];

            TerI->move.x -= oldTerI->worldNorm.x * 0.01f;
            TerI->move.y -= oldTerI->worldNorm.y * 0.01f;
            TerI->move.z -= oldTerI->worldNorm.z * 0.01f;

            TerI->pos.x = oldTerI->pos.x - TerI->move.x * 0.91f;
            TerI->pos.y = oldTerI->pos.y - TerI->move.y * 0.91f;
            TerI->pos.z = oldTerI->pos.z - TerI->move.z * 0.91f;

            item = &CurTerr->items[oldTerI->hitItem];
            group = (TerGroup *)item->data;
            if (TerI->sphereYOffScale == 1.0f) {
                while (group->id >= 0) {
                    polyCount = group->numPolys;
                    poly = (TerPoly *)(group + 1);
                    while (polyCount > 0) {
                        if (poly->extra == 0) {
                            outPtr->poly = poly;
                            outPtr++;
                            outCount++;
                        }
                        poly++;
                        polyCount--;
                    }
                    group = (TerGroup *)poly;
                }
            } else if (CurTerr->platforms[platIdx].flag0) {
                while (group->id >= 0) {
                    polyCount = group->numPolys;
                    poly = (TerPoly *)(group + 1);
                    while (polyCount > 0) {
                        if (poly->extra == 0) {
                            float invLen;

                            v[-1].x = poly->norm[0].x;
                            v[-1].y = poly->norm[0].y;
                            v[-1].z = poly->norm[0].z;
                            v[-1].w = 0.0f;

                            v[0].x = poly->v[0].x;
                            v[0].y = poly->v[0].y;
                            v[0].z = poly->v[0].z;
                            v[0].w = 0.0f;

                            v[1].x = poly->v[1].x;
                            v[1].y = poly->v[1].y;
                            v[1].z = poly->v[1].z;
                            v[1].w = 0.0f;

                            v[2].x = poly->v[2].x;
                            v[2].y = poly->v[2].y;
                            v[2].z = poly->v[2].z;
                            v[2].w = 0.0f;

                            NuVec4MtxTransformVU0x4(&v[-1], &v[-1], CurTerr->platforms[item->instId].mtx);

                            if (poly->norm[1].y < 65535.0f) {
                                v[3].x = poly->v[3].x;
                                v[3].y = poly->v[3].y;
                                v[3].z = poly->v[3].z;
                                v[3].w = 0.0f;

                                v[4].x = poly->norm[1].x;
                                v[4].y = poly->norm[1].y;
                                v[4].z = poly->norm[1].z;
                                v[4].w = 0.0f;

                                NuVec4MtxTransformVU0x2(&v[3], &v[3], CurTerr->platforms[item->instId].mtx);
                            } else {
                                v[3] = v[2];
                            }

                            *(int *)&ScaleTerrain[scaleIdx].surface = *(int *)&poly->surface;

                            ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                            ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                            ScaleTerrain[scaleIdx].v[0].y = (v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                            ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                            ScaleTerrain[scaleIdx].v[1].y = (v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                            ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                            ScaleTerrain[scaleIdx].v[2].y = (v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            if (poly->norm[1].y < 65535.0f) {
                                ScaleTerrain[scaleIdx].v[3].x = v[3].x;
                                ScaleTerrain[scaleIdx].v[3].z = v[3].z;
                                ScaleTerrain[scaleIdx].v[3].y = (v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                invLen = 1.0f / NuFsqrt(v[4].x * v[4].x +
                                                        v[4].y * v[4].y * TerI->sphereYScaleSqr +
                                                        v[4].z * v[4].z);
                                ScaleTerrain[scaleIdx].norm[1].x = v[4].x * invLen;
                                ScaleTerrain[scaleIdx].norm[1].y = v[4].y * TerI->sphereYOffScale * invLen;
                                ScaleTerrain[scaleIdx].norm[1].z = v[4].z * invLen;
                            } else {
                                ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                            }

                            invLen = 1.0f / NuFsqrt(v[-1].x * v[-1].x +
                                                    v[-1].y * v[-1].y * TerI->sphereYScaleSqr +
                                                    v[-1].z * v[-1].z);
                            ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * invLen;
                            ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * TerI->sphereYOffScale * invLen;
                            ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * invLen;

                            outPtr->poly = &ScaleTerrain[scaleIdx];
                            outCount++;
                            outPtr++;
                            scaleIdx++;
                        }
                        poly++;
                        polyCount--;
                    }
                    group = (TerGroup *)poly;
                }
            } else {
                while (group->id >= 0) {
                    polyCount = group->numPolys;
                    poly = (TerPoly *)(group + 1);
                    while (polyCount > 0) {
                        if (poly->extra == 0) {
                            float invLen;

                            *(int *)&ScaleTerrain[scaleIdx].surface = *(int *)&poly->surface;

                            ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                            ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                            ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                            ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                            ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                            ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                            ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            if (poly->norm[1].y < 65535.0f) {
                                ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                invLen = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                        poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                        poly->norm[1].z * poly->norm[1].z);
                                ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * invLen;
                                ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * invLen;
                                ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * invLen;
                            } else {
                                ScaleTerrain[scaleIdx].norm[1].y = 65536.0f;
                            }

                            invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                    poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                    poly->norm[0].z * poly->norm[0].z);
                            ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                            ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                            ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;

                            outPtr->poly = &ScaleTerrain[scaleIdx];
                            outCount++;
                            outPtr++;
                            scaleIdx++;
                        }
                        poly++;
                        polyCount--;
                    }
                    group = (TerGroup *)poly;
                }
            }

            if (outCount != 0) {
                outHdr->hdr.count = outCount;
                outHdr->hdr.itemIdx = oldTerI->hitItem;
                outHdr = outPtr;
            }
            outHdr->hdr.itemIdx = 0;
            outHdr->hdr.count = 0;

            groundFlags[0] = 0;
            groundFlags[1] = 0;
            DerotateMovementVector();
            HitTerrain();
            TerrainImpactNorm();
            if (TerrainImpactPlatform(groundFlags) != 0) {
                NuScratchRelease();
                NuScratchRelease();
                ScaleTerrain = ScaleTerrainT1;
                curSphereter = savedSphereter;
                TerI = oldTerI;
                return 1;
            }

            newTerI->startPos = newTerI->pos;
            TerI->pos.y = newTerI->startPos.y + 0.025f;
            TerI->move.x = 0.0f;
            TerI->move.y = -0.05f;
            TerI->move.z = 0.0f;
            DerotateMovementVector();
            TerrOverRideScan = &oldTerI->scanBuf[0];
            HitTerrain();

            TerI->pos.y = newTerI->startPos.y;
            if (TerI->hitType > 0 && TerI->hitType < 0x10) {
                newTerI->startPos.y = newTerI->startPos.y + TerI->move.y * TerI->hitTime + 0.001f + 0.025f;
            } else {
                newTerI->startPos.y = 2000000.0f;
            }

            groundFlags[0] = 0;
            TerI = oldTerI;
            if (newTerI->startPos.y >= 2000000.0f) {
                newTerI->startPos.y = newTerI->pos.y;
            } else {
                float dy = newTerI->startPos.y - newTerI->pos.y;

                if (dy >= -0.008f) {
                    if (dy < 0.01f) {
                        newTerI->pos.y += dy;
                        groundFlags[0] = 1;
                    } else if ((dy - 0.0025f) * (dy - 0.0025f) <
                               newTerI->move.x * newTerI->move.x + newTerI->move.z * newTerI->move.z) {
                        newTerI->pos.y += dy;
                        groundFlags[0] = 1;
                    }
                }
            }

            if (!TerrainPlatformMoveCheck(&newTerI->pos, NULL, platIdx, 1, 1)) {
                groundFlags[0] = 0;
            }

            TerI->pos.x = newTerI->pos.x;
            TerI->pos.y = newTerI->pos.y;
            TerI->pos.z = newTerI->pos.z;

            if (groundFlags[0] != 0 && CurTerr->items[castnum].type == TER_ITEM_PLATFORM) {
                short castPlatIdx;

                TerI->trackId[1] = 1;
                castPlatIdx = CurTerr->items[castnum].instId;
                if (CurTrackInfo != NULL) {
                    CurTrackInfo->field08 = 4;
                    CurTrackInfo->platIdx = castPlatIdx;
                    CurTrackInfo->flags |= 1;
                } else {
                    CurTrackInfo = AllocTerrIdInline();
                    if (CurTrackInfo != NULL) {
                        oldTerI->move.y = 0.0f;
                        CurTrackInfo->field08 = 4;
                        CurTrackInfo->field00 = oldTerI->trackId;
                        CurTrackInfo->flags |= 1;
                        CurTrackInfo->platIdx = castPlatIdx;
                        vel->y = 0.0f;
                    }
                }
            } else if (CurTrackInfo != NULL) {
                CurTrackInfo->flags &= ~1;
            }

            NuScratchRelease();
            NuScratchRelease();
            ScaleTerrain = ScaleTerrainT1;
            curSphereter = savedSphereter;
            TerI = oldTerI;
            return 0;
        }
    }

    return 1;
}

/* Records the latest platform impact's instance ID, world-space normal, and polygon into
 * PlatImpactId, PlatImpactNorm, and PlatImpactTer when TerI hit a platform. */
void StorePlatImpact(void) {
    NUVEC norm;

    if (TerI->hitType == 0 || TerI->hitItem == -1 ||
        CurTerr->items[TerI->hitItem].type != TER_ITEM_PLATFORM) {
        return;
    }

    norm = TerI->hitNorm;
    switch (TerI->hitType) {
    case 2:
    case 3:
    case 4:
    case 0x12:
    case 0x13:
    case 0x14:
        RotateVec(&norm, &norm);
        if (!(TerI->hitType & 0x10)) {
            norm.x *= TerI->invRadius;
            norm.y *= TerI->invRadius;
            norm.z *= TerI->invRadius;
        }
        /* fall through */
    case 1:
    case 0x11:
        if (TerI->sphereYOffScale != 1.0f) {
            float invLen;

            invLen = 1.0f / NuFsqrt(norm.x * norm.x +
                                    norm.y * norm.y * TerI->invSphereYScaleSqr +
                                    norm.z * norm.z);
            norm.x *= invLen;
            norm.y *= TerI->sphereYScale * invLen;
            norm.z *= invLen;
        }
        PlatImpactId = CurTerr->items[TerI->hitItem].instId;
        PlatImpactNorm = norm;
        PlatImpactTer = *TerI->hitPoly;
        break;
    }
}

/* Deflects src out of a plane with normal norm into dst and returns whether dot > 0 (our inline helper for FullDeflectTest, guess). */
static inline int FullDeflectTestInline(NUVEC *dst, NUVEC *src, NUVEC *norm) {
    float dot;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    dot += 0.0003f;
    dst->x = norm->x * dot + src->x;
    dst->y = norm->y * dot + src->y;
    dst->z = norm->z * dot + src->z;
    return dot > 0.0f;
}

/* Tracks an object riding a moving or rotating platform: projects its position by the
 * platform's frame delta, probes downward onto scanned platforms, iteratively resolves
 * obstructing terrain along the displacement, and updates TerI->pos, vel, and CurTrackInfo (guess). */
int PlatformChecks(int steps, NUVEC *vel) {
    NUVEC4 dir;
    NUVEC startPos;
    char groundFlags[2];
    TerInfo *oldTerI;
    TerInfo *newTerI;
    short *src;
    short *dst;
    float tmp;
    int platIdx;
    int clear;

    if (TerI->platScanStart == NULL ||
        TerI->platScanStart->hdr.count == 0 ||
        CurTrackInfo == NULL ||
        CurTrackInfo->field08 == 0) {
        return steps;
    }

    oldTerI = TerI;
    newTerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI = newTerI;

    src = (short *)oldTerI->platScanStart;
    dst = (short *)newTerI->scanBuf;
    while (src[0] > 0) {
        int n;

        dst[0] = src[0];
        n = src[0];
        dst[1] = src[1];
        src += 2;
        dst += 2;
        while (n > 0) {
            *dst++ = *src++;
            *dst++ = *src++;
            n--;
        }
    }
    dst[0] = 0;
    dst[1] = 0;

    TerI->yOffset = oldTerI->yOffset;
    TerI->sphereYOffScale = oldTerI->sphereYOffScale;
    TerI->invSphereYScaleSqr = oldTerI->invSphereYScaleSqr;
    TerI->invRadius = oldTerI->invRadius;
    TerI->hitTimeBias = oldTerI->hitTimeBias;
    TerI->sphereYScale = oldTerI->sphereYScale;
    TerI->planeBias = oldTerI->planeBias;
    TerI->radiusSqr = oldTerI->radiusSqr;
    TerI->sphereYScaleSqr = oldTerI->sphereYScaleSqr;
    TerI->platPos = oldTerI->pos;

    if (CurTrackInfo != NULL && (CurTrackInfo->flags & 1)) {
        if (CurTerr->platforms[CurTrackInfo->platIdx].flag0) {
            NuMtxInvRSS(&tertempmat, &CurTerr->platforms[CurTrackInfo->platIdx].oldMtx);
            tertempvec4.x = oldTerI->pos.x - CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._30;
            tertempvec4.y = (oldTerI->pos.y - TerI->yOffset) * TerI->sphereYOffScale -
                            CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._31;
            tertempvec4.z = oldTerI->pos.z - CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._32;
            tertempvec4.w = 1.0f;
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, &tertempmat);
            NuVec4MtxTransformVU0(&tertempvec4, &tertempvec4, CurTerr->platforms[CurTrackInfo->platIdx].mtx);
            TerI->platPos.x = tertempvec4.x;
            TerI->platPos.y = tertempvec4.y * TerI->sphereYScale + TerI->yOffset;
            TerI->platPos.z = tertempvec4.z;
        } else {
            TerI->platPos.x += CurTerr->platforms[CurTrackInfo->platIdx].mtx->_30 -
                               CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._30;
            TerI->platPos.y += (CurTerr->platforms[CurTrackInfo->platIdx].mtx->_31 -
                                CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._31) *
                               oldTerI->sphereYScale;
            TerI->platPos.z += CurTerr->platforms[CurTrackInfo->platIdx].mtx->_32 -
                               CurTerr->platforms[CurTrackInfo->platIdx].oldMtx._32;
        }
    }

    TerI->pos = TerI->platNorm = TerI->platPos;
    TerI->pos.y += 0.2f;
    TerI->move.y = -0.4f;
    TerI->move.z = 0.0f;
    TerI->move.x = 0.0f;
    DerotateMovementVector();

    tmp = TerI->hitTimeBias;
    TerI->hitTimeBias = 0.0f;
    HitTerrain();
    StorePlatImpact();
    TerI->hitTimeBias = tmp;
    TerrainImpactNorm();
    TerrainImpactPlatform(groundFlags);

    TerI->platPos.y = TerI->pos.y - TerI->yOffset;
    TerI = oldTerI;

    if (newTerI->hitType == 0) {
        NuScratchRelease();
        return steps;
    }

    if (NuFabs(newTerI->platNorm.y - newTerI->platPos.y - oldTerI->yOffset) > 0.05f) {
        NuScratchRelease();
        return steps;
    }

    if (newTerI->hitNorm.y < 0.707f) {
        NuScratchRelease();
        return steps;
    }

    platIdx = CurTerr->items[newTerI->hitItem].instId;
    if (vel->y > 0.055f &&
        vel->y > CurTerr->platforms[platIdx].mtx->_31 + 0.055f - CurTerr->platforms[platIdx].oldMtx._31) {
        NuScratchRelease();
        return steps;
    }

    if (newTerI->hitType != 0 && newTerI->hitNorm.y >= 0.707f &&
        newTerI->hitItem >= 0 &&
        CurTerr->items[newTerI->hitItem].type == TER_ITEM_PLATFORM) {
        CurTerr->platforms[CurTerr->items[newTerI->hitItem].instId].flag1 = 1;
    }

    TerI->platPos.x = newTerI->platPos.x;
    if (CurTerr->platforms[CurTrackInfo->platIdx].flag0) {
        TerI->platPos.y = newTerI->platPos.y + TerI->yOffset;
    } else {
        TerI->platPos.y = newTerI->platPos.y + TerI->yOffset + 0.0025f;
    }
    TerI->platPos.z = newTerI->platPos.z;

    dir.x = TerI->platPos.x - TerI->pos.x;
    dir.y = TerI->platPos.y - TerI->pos.y;
    dir.z = TerI->platPos.z - TerI->pos.z;
    dir.w = NuFsqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir.x /= dir.w;
    dir.y /= dir.w;
    dir.z /= dir.w;

    startPos.x = TerI->pos.x;
    startPos.y = TerI->pos.y;
    startPos.z = TerI->pos.z;

    do {
        clear = TerrainPlatformMoveCheck(&TerI->platPos, &TerI->platNorm, platIdx, 1, 0);
        if (TerI->hitType != 0 && TerI->hitItem >= 0) {
            if (CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
                CurTrackInfo->platIdx = CurTerr->items[TerI->hitItem].instId;
            }
            if (dir.x * TerI->platNorm.x + dir.y * TerI->platNorm.y + dir.z * TerI->platNorm.z < -0.7f) {
                clear = 1;
            }
        }

        steps--;
        if (clear == 0 && steps > 0) {
            tmp = dir.x * (TerI->pos.x - startPos.x) +
                  dir.y * (TerI->pos.y - startPos.y) +
                  dir.z * (TerI->pos.z - startPos.z);
            if (tmp < dir.w && FullDeflectTestInline(&TerI->platPos, (NUVEC *)&dir, &TerI->platNorm)) {
                float dot;

                dot = dir.x * TerI->platPos.x + dir.y * TerI->platPos.y + dir.z * TerI->platPos.z;
                if (dot > 0.0f) {
                    float scale = (dir.w - tmp) / dot;

                    if (scale < 0.8f) {
                        TerI->platPos.x = TerI->platPos.x * scale + TerI->pos.x;
                        TerI->platPos.y = TerI->platPos.y * scale + TerI->pos.y;
                        TerI->platPos.z = TerI->platPos.z * scale + TerI->pos.z;
                        tmp = 1.0f;
                    } else {
                        tmp = 0.0f;
                    }
                } else {
                    tmp = 0.0f;
                }
            } else {
                tmp = 0.0f;
            }
        }
    } while (clear == 0 && steps > 0 && tmp != 0.0f);

    if (clear != 0) {
        short hitPlatIdx;

        TerrPoly = newTerI->hitPoly;
        TerI->pos = TerI->platPos;
        if (vel->y < 0.0f) {
            FullDeflectInline(&TerI->move, &ShadNorm);
            FullDeflectInline(vel, &ShadNorm);
        } else {
            TerI->move.y *= 0.75f;
            vel->y *= 0.75f;
        }

        TerI->trackId[1] = 1;
        hitPlatIdx = CurTerr->items[newTerI->hitItem].instId;
        if (CurTrackInfo != NULL) {
            CurTrackInfo->field08 = 4;
            CurTrackInfo->platIdx = hitPlatIdx;
            CurTrackInfo->flags |= 1;
        } else {
            CurTrackInfo = AllocTerrIdInline();
            if (CurTrackInfo != NULL) {
                oldTerI->move.y = 0.0f;
                CurTrackInfo->field08 = 4;
                CurTrackInfo->field00 = oldTerI->trackId;
                CurTrackInfo->flags |= 1;
                CurTrackInfo->platIdx = hitPlatIdx;
                vel->y = 0.0f;
            }
        }
    }

    NuScratchRelease();
    TerI = oldTerI;
    return steps;
}

/* Registers a pickup terrain object in CurTerr for the current frame, either as a static
 * pickup instance (when oldMtx is NULL and rot is 0) or as a temporary moving/rotating
 * platform queued for deletion next frame; returns the platform slot index or -1. */
int AddPickupTerrRot(int id, NUMTX *mtx, NUMTX *oldMtx, int rot) {
    TerItem *item;
    int platIdx;
    int i;

    if (CurTerr == NULL) {
        return -1;
    }

    if (oldMtx == NULL && rot == 0) {
        short idx = PickupTerr->idMap[id];

        if (idx != -1 && curPickInst < 128) {
            CurTerr->items[curPickInst + 2048] = PickupTerr->items[idx];
            CurTerr->items[curPickInst + 2048].pos = *(NUVEC *)&mtx->_30;
            curPickInst++;
        }
        return -1;
    }

    if (CurTerr->numGridEntries >= 4096) {
        return -1;
    }
    if (CurTerr->numTerr >= 2048) {
        return -1;
    }
    if (mtx == NULL) {
        return -1;
    }
    if (oldMtx == NULL && rot != 0) {
        return -1;
    }
    if (PickupTerr->idMap[id] == -1) {
        return -1;
    }
    if (CurTerr->field4cac >= 16) {
        return -1;
    }

    platIdx = -1;
    for (i = 0; i < 180; i++) {
        if (CurTerr->platforms[i].mtx == NULL) {
            platIdx = i;
            break;
        }
    }
    if (platIdx == -1) {
        return -1;
    }

    item = &CurTerr->items[CurTerr->numTerr];
    *item = PickupTerr->items[PickupTerr->idMap[id]];
    item->type = TER_ITEM_PLATFORM;
    item->instId = platIdx;
    CurTerr->platforms[platIdx].mtx = mtx;

    if (rot != 0) {
        CurTerr->platforms[platIdx].oldMtx = *oldMtx;
        CurTerr->platforms[platIdx].flag0 = 1;
    } else {
        if (oldMtx != NULL) {
            CurTerr->platforms[platIdx].oldMtx._30 = oldMtx->_30;
            CurTerr->platforms[platIdx].oldMtx._31 = oldMtx->_31;
            CurTerr->platforms[platIdx].oldMtx._32 = oldMtx->_32;
        } else {
            CurTerr->platforms[platIdx].oldMtx._30 = mtx->_30;
            CurTerr->platforms[platIdx].oldMtx._31 = mtx->_31;
            CurTerr->platforms[platIdx].oldMtx._32 = mtx->_32;
        }
        CurTerr->platforms[platIdx].flag0 = 0;
    }

    item->pos.x = mtx->_30;
    item->pos.y = mtx->_31;
    item->pos.z = mtx->_32;
    CurTerr->platforms[platIdx].terrIdx = CurTerr->numTerr;
    CurTerr->platforms[platIdx].instFlags = NULL;
    CurTerr->platforms[platIdx].instId = 0;
    CurTerr->gridIndices[CurTerr->numGridEntries++] = CurTerr->numTerr;
    CurTerr->platforms[platIdx].field54 = 0.0f;
    CurTerr->platforms[platIdx].field58 = 0.0f;
    CurTerr->platforms[platIdx].field5c = 0.0f;
    CurTerr->platforms[platIdx].field64 = 0.0f;
    CurTerr->platforms[platIdx].field60 = 0.0f;
    CurTerr->platforms[platIdx].flag1 = 0;

    if (CurTerr->numActivePlats < 72) {
        CurTerr->activePlats[CurTerr->numActivePlats++] = CurTerr->numTerr;
    }

    CurTerr->numTerr++;
    CurTerr->cells[256].count++;
    CurTerr->field4cac++;
    CurTerr->delPlatIds[CurTerr->field4cac - 1] = platIdx;
    return platIdx;
}
