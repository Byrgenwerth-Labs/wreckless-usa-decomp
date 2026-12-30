#include "terrain.h"

int TerrPlatDis = -1;
void *crashdata;
int PlatImpactId;
int curSphereter;
int curPickInst;
TerPoly *TerrPoly;
int platinrange;
TerPoly *ShadPoly;
TerPoly *EShadPoly;
TerPoly *ShadRoofPoly;
TerPoly *EShadRoofPoly;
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
TerrShapeType *TerrShape;
int TerrShapeAdjCnt;
TerrainData *CurTerr;
TerrainPickupData *PickupTerr;
int PlatCodeCallback;
TerPlatCallback PlatCallback[TER_MAX_CALLBACKS];
int cntrots;
NUVEC WallSplList[2 * TER_MAX_WALL_SEGMENTS];
int WallSplCount;
TerInfo *TerI;
TerPoly *ScaleTerrain;
TerPoly ScaleTerrainT1[TER_SCAN_SLOTS];
TerPoly ScaleTerrainT2[TER_SCAN_SLOTS];
TerScanSlot TempScanStack[TEMP_STACK_SIZE];
TerScanSlot *TempStackPtr;
TerScanSlot *TerrOverRideScan;
/* The VU0 transform reads and writes whole quadwords. */
NUMTX tertempmat __attribute__((aligned(16)));
NUVEC4 tertempvec4 __attribute__((aligned(16)));
TerSphere SphereData[TER_MAX_SPHERES];
TerTrackInfo *CurTrackInfo;
TerPoly TerrPolyInfo;
int TerrPolyObj;
int terrhitflags;
float wallover;
NUVEC TerrWallNorm;
int PlatCrush;
int plathitid;
NUVEC PlatImpactNorm;
TerPoly PlatImpactTer;

/* Loads a .ter terrain file into buffer, populates terrain items, wall splines and crash data,
 * and precomputes XZ bounding boxes for 16-segment wall spline chunks. */
int ReadTerrain(char *name, int startIndex, short **buffer, TerrainData *terr) {
    char filename[100];
    TerFileHeader *hdr;
    TerWallSpline *spline;
    short *data;
    int offset;
    int count;
    int group;
    int i;

    NuDebugMsgProlog("..\\nu2.ps2\\gamelib\\terrain.c", 1078)("store adv (%d)", buffer);
    strcpy(filename, name);
    strcat(filename, ".ter");
    if (!NuFileLoadBuffer(filename, *buffer, 0x7fffffff)) {
        return -1;
    }

    data = *buffer;
    offset = ((TerFilePrefix *)data)->hdrOffset;
    *buffer += 2;
    hdr = (TerFileHeader *)(data + offset);
    terr->wallSplines = NULL;
    crashdata = NULL;
    count = 0;
    terr->version = hdr->version;

    for (i = 0; i < hdr->count; i++) {
        switch (hdr->entries[i].type) {
        case TER_ITEM_STATIC:
        case TER_ITEM_PLATFORM: {
            terr->items[startIndex].id = hdr->entries[i].id;
            terr->items[startIndex].type = hdr->entries[i].type;
            terr->items[startIndex].instId = hdr->entries[i].instId;
            terr->items[startIndex].pos.x = hdr->entries[i].pos.x;
            terr->items[startIndex].pos.y = hdr->entries[i].pos.y;
            terr->items[startIndex].pos.z = hdr->entries[i].pos.z;
            terr->items[startIndex].data = *buffer;
            terr->items[startIndex].flags = hdr->entries[i].flags;
            count++;
            startIndex++;
            break;
        }
        case TER_CHUNK_WALL: {
            TerWallSplineChunk *chunk = (TerWallSplineChunk *)*buffer;
            if (chunk->link.magic == TER_WALL_MAGIC) {
                TerWallSpline **next = &chunk->link.next;
                TerWallSpline *prev = terr->wallSplines;
                terr->wallSplines = &chunk->spline;
                terr->wallSplines->count--;
                *next = prev;
            }
            break;
        }
        case TER_CHUNK_CRASH:
            crashdata = *buffer;
            break;
        case TER_ITEM_NONE:
            break;
        }
        *buffer += hdr->entries[i].size;
    }

    spline = terr->wallSplines;
    while (spline != NULL) {
        for (group = 0; group < spline->count; group += TER_WALL_GROUP_SIZE) {
            if (spline->pts[group].y != TER_WALL_NO_BOUNDS) {
                if (group + TER_WALL_GROUP_SIZE - 1 < spline->count) {
                    float minX = spline->pts[group].x;
                    float maxX = minX;
                    float minZ = spline->pts[group].z;
                    float maxZ = minZ;
                    int j;
                    for (j = group + 1; j <= group + TER_WALL_GROUP_SIZE; j++) {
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
                    spline->pts[group].y = minX;
                    spline->pts[group + 1].y = maxX;
                    spline->pts[group + 2].y = minZ;
                    spline->pts[group + 3].y = maxZ;
                } else {
                    spline->pts[group].y = TER_WALL_NO_BOUNDS;
                }
            }
        }
        spline = ((TerWallLink *)spline)[-1].next;
    }

    return count;
}

/* Allocates and initializes the terrain runtime structure, loads the .ter file,
 * unpacks polygon flags and bounds, partitions static terrain into a 7x7 grid, and binds platforms. */
short *terraininit(int situation, VARIPTR *cursor, int unusedA, int unusedB, char *name, NUGSCENE *scene, int flags) {
    short cell[TER_MAX_ITEMS];
    float itemMinX[TER_MAX_ITEMS];
    float itemMaxX[TER_MAX_ITEMS];
    float itemMinZ[TER_MAX_ITEMS];
    float itemMaxZ[TER_MAX_ITEMS];
    TerrainData *terr;
    TerItem *item;
    int i;
    int c;
    int polyCount;
    int instId;
    TerGroup *group;
    TerPoly *poly;
    short **buffer = &cursor->s16;
    short *start = *buffer;
    int oldBuffering;
    int platCount;
    int gx;
    int gz;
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
    *buffer += sizeof(TerrainData) / sizeof(short);
    terr->items = (TerItem *)*buffer;
    *buffer += (TER_MAX_ITEMS + TER_PICKUP_IDS) * sizeof(TerItem) / sizeof(short);

    for (c = 0; c < TER_CACHE_SLOTS + 1; c++) {
        terr->scanCache[c].age = 0;
        terr->scanCache[c].firstHeader = 0;
    }

    memset(terr->items, 0, TER_MAX_ITEMS * sizeof(TerItem));

    item = terr->items;
    for (i = 0; i < TER_MAX_ITEMS; i++, item++) {
        item->type = TER_ITEM_NONE;
    }

    for (i = TER_PLATFORM_CELL; i >= 0; i--) {
        terr->cells[i].count = 0;
    }

    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        terr->platforms[i].mtx = NULL;
        terr->platforms[i].mtx44 = NULL;
        terr->platforms[i].bounceForce = 0;
        terr->platforms[i].bounceOffset = 0;
        terr->platforms[i].bounceVelocity = 0;
        terr->platforms[i].bounceDamping = 0;
        terr->platforms[i].bounceSpring = 0;
    }

    for (i = 0; i < TER_MAX_TRACKS; i++) {
        terr->tracks[i].trackId = 0;
        terr->tracks[i].wallTimer = 0;
    }

    oldBuffering = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    terr->numDelPlats = 0;
    PlatImpactId = -1;
    curSphereter = 0;
    platinrange = 0;
    ShadPoly = NULL;
    platCount = 0;
    TerrPoly = NULL;
    terraincnt = 0;

    terr->numTerr = ReadTerrain(name, 0, buffer, terr);
    if (terr->numTerr < 0) {
        *buffer = start;
        return NULL;
    }

    terr->minY = 0x7fffffff;
    item = terr->items;
    for (i = 0; i < TER_MAX_ITEMS; i++, item++) {
        if (item->type == TER_ITEM_STATIC || item->type == TER_ITEM_PLATFORM) {
            group = (TerGroup *)item->data;
            minX = 200000000.0f;
            maxX = -200000000.0f;
            minY = 200000000.0f;
            maxRadiusSqr = 0.0f;
            minZ = 200000000.0f;
            maxY = -200000000.0f;
            maxZ = -200000000.0f;

            while (group->id >= 0) {
                poly = (TerPoly *)(group + 1);
                for (polyCount = group->numPolys; polyCount > 0; polyCount--, poly++) {
                    float distSqr;

                    if (poly->attr.bytes.extra >= 0xf0) {
                        poly->attr.bytes.flags3 |= (poly->attr.bytes.extra - 239) << 2;
                        poly->attr.bytes.extra = 0;
                    }
                    if (poly->attr.bytes.surface == 0xff) {
                        poly->attr.bytes.surface = poly->attr.bytes.extra;
                        poly->attr.bytes.extra = 0;
                        poly->attr.bytes.flags2 |= TER_POLY_CRUSH_MASK;
                    } else if (poly->attr.bytes.surface & 0x80) {
                        poly->attr.bytes.surface &= 0x7f;
                        poly->attr.bytes.flags2 |= TER_POLY_SCAN_MASK;
                    }

                    if (terr->version == 0) {
                        poly->attr.bytes.flags3 &= ~3;
                        if (poly->norm[0].y <= 0.707f) {
                            poly->attr.bytes.flags3 |= 1;
                        }
                        if (poly->norm[1].y <= 0.707f) {
                            poly->attr.bytes.flags3 |= 2;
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
                }
                group = (TerGroup *)poly;
            }

            item->radiusSqr = maxRadiusSqr;
            if (item->type == TER_ITEM_PLATFORM) {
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
    for (i = 0; i < TER_MAX_ITEMS; i++, item++) {
        if (item->type == TER_ITEM_STATIC || item->type == TER_ITEM_PLATFORM) {
            group = (TerGroup *)item->data;
            while (group->id >= 0) {
                polyCount = group->numPolys;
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
                group++;
                group = (TerGroup *)((TerPoly *)group + polyCount);
            }
        }
    }

    gridX = TER_GRID_SIDE;
    terr->numGridEntries = 0;
    gridZ = TER_GRID_SIDE;
    for (i = 0, item = terr->items; i < TER_MAX_ITEMS; item++, i++) {
        if (item->type == TER_ITEM_STATIC) {
            group = (TerGroup *)item->data;

            itemMinX[i] = 200000000.0f;
            itemMinZ[i] = 200000000.0f;
            itemMaxX[i] = -200000000.0f;
            itemMaxZ[i] = -200000000.0f;
            while (group->id >= 0) {
                polyCount = group->numPolys;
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
                group++;
                group = (TerGroup *)((TerPoly *)group + polyCount);
            }

            gx = (int)((itemMinX[i] + itemMaxX[i]) * 0.5f - minX);
            gz = (int)((itemMinZ[i] + itemMaxZ[i]) * 0.5f - minZ);
            gx = (int)((gx * gridX) / (maxX - minX));
            gz = (int)((gz * gridZ) / (maxZ - minZ));
            if (gz < 0) {
                gz = 0;
            }
            if (gz > gridZ - 1) {
                gz = gridZ - 1;
            }
            if (gx < 0) {
                gx = 0;
            }
            if (gx > gridX - 1) {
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
        for (i = 0, item = terr->items; i < TER_MAX_ITEMS; item++, i++) {
            if (cell[i] == c && item->type == TER_ITEM_STATIC) {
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

    terr->cells[TER_PLATFORM_CELL].start = terr->numGridEntries;
    for (i = 0, item = terr->items; i < TER_MAX_ITEMS; item++, i++) {
        if (item->type == TER_ITEM_PLATFORM) {
            terr->gridIndices[terr->numGridEntries++] = i;
            terr->cells[TER_PLATFORM_CELL].count++;
            if (platCount < TER_MAX_PLATFORMS) {
                instId = item->instId;
                item->instId = platCount;
                if (instId < scene->numinstance) {
                    terr->platforms[item->instId].flag0 = item->flags.rotating;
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
                    item->type = TER_ITEM_NONE;
                }
            } else {
                item->type = TER_ITEM_NONE;
            }
        }
    }

    nufile_buffering_enabled = oldBuffering;
    TerrShapeAdjCnt = 0;
    return start;
}

/* Loads a pickup .ter file into buffer, populates pickup terrain items and ID lookup table,
 * and links any wall splines or crash data. */
int ReadTerrainPickup(char *name, short **buffer, TerrainPickupData *pickup) {
    char filename[100];
    TerFileHeader *hdr;
    short *data;
    int offset;
    int count;
    int i;

    strcpy(filename, name);
    strcat(filename, ".ter");
    NuFileLoadBuffer(filename, *buffer, 0x7fffffff);

    crashdata = NULL;
    data = *buffer;
    offset = ((TerFilePrefix *)data)->hdrOffset;
    *buffer += 2;
    hdr = (TerFileHeader *)(data + offset);
    count = 0;

    for (i = 0; i < hdr->count; i++) {
        switch (hdr->entries[i].type) {
        case TER_ITEM_STATIC:
        case TER_ITEM_PLATFORM: {
            pickup->items[count].id = hdr->entries[i].id;
            if ((unsigned short)pickup->items[count].id < TER_PICKUP_IDS) {
                pickup->idMap[pickup->items[count].id] = count;
            }
            pickup->items[count].type = hdr->entries[i].type;
            pickup->items[count].instId = hdr->entries[i].instId;
            pickup->items[count].pos.x = hdr->entries[i].pos.x;
            pickup->items[count].pos.y = hdr->entries[i].pos.y;
            pickup->items[count].pos.z = hdr->entries[i].pos.z;
            pickup->items[count].data = *buffer;
            pickup->items[count].flags = hdr->entries[i].flags;
            count++;
            break;
        }
        case TER_CHUNK_WALL: {
            TerWallSplineChunk *chunk = (TerWallSplineChunk *)*buffer;
            if (chunk->link.magic == TER_WALL_MAGIC) {
                TerWallSpline **next = &chunk->link.next;
                TerWallSpline *prev = pickup->wallSplines;
                pickup->wallSplines = &chunk->spline;
                pickup->wallSplines->count--;
                *next = prev;
            }
            break;
        }
        case TER_CHUNK_CRASH:
            crashdata = *buffer;
            break;
        case TER_ITEM_NONE:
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
    *buffer += sizeof(TerrainData) / sizeof(short);
    pickup->items = (TerItem *)*buffer;
    *buffer += (TER_PICKUP_SLOTS * sizeof(TerItem)) / sizeof(short);
    pickup->instItems = (TerItem *)*buffer;
    *buffer += (TER_PICKUP_IDS * sizeof(TerItem)) / sizeof(short);

    memset(pickup->items, 0, TER_PICKUP_SLOTS * sizeof(TerItem));

    item = pickup->items;
    for (i = 0; i < TER_PICKUP_SLOTS; i++, item++) {
        item->type = TER_ITEM_NONE;
    }

    for (i = 0; i < TER_PICKUP_SLOTS; i++) {
        pickup->platforms[i].mtx = NULL;
        pickup->platforms[i].bounceForce = 0.0f;
        pickup->platforms[i].bounceOffset = 0.0f;
        pickup->platforms[i].bounceVelocity = 0.0f;
        pickup->platforms[i].bounceDamping = 0.0f;
        pickup->platforms[i].bounceSpring = 0.0f;
    }

    for (i = 0; i < TER_PICKUP_IDS; i++) {
        pickup->idMap[i] = -1;
    }

    oldBuffering = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    PlatImpactId = -1;
    curPickInst = 0;
    curSphereter = 0;
    platinrange = 0;
    ShadPoly = NULL;
    TerrPoly = NULL;
    terraincnt = 0;

    pickup->numTerr = ReadTerrainPickup(name, buffer, pickup);

    item = pickup->items;
    for (i = 0; i < TER_PICKUP_SLOTS; i++, item++) {
        if (item->type == TER_ITEM_STATIC || item->type == TER_ITEM_PLATFORM) {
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

                    if (poly->attr.bytes.surface == 0xff) {
                        poly->attr.bytes.surface = poly->attr.bytes.extra;
                        poly->attr.bytes.extra = 0;
                        poly->attr.bytes.flags2 |= TER_POLY_CRUSH_MASK;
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
            item->type = TER_ITEM_STATIC;
        }
    }

    for (i = 0, item = pickup->items; i < TER_PICKUP_SLOTS; item++, i++) {
        item->instId = i;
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
    for (i = 0; i < CurTerr->numDelPlats; i++) {
        DeletePlatinst(CurTerr->delPlatIds[i]);
    }
    CurTerr->numDelPlats = 0;
    curSphereter = 0;

    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx != NULL) {
            CurTerr->platforms[i].oldMtx = *CurTerr->platforms[i].mtx;
        }
    }

    for (i = 0; i < TER_MAX_TRACKS; i++) {
        if (CurTerr->tracks[i].trackId != 0) {
            if (CurTerr->tracks[i].platformTimer > 0) {
                CurTerr->tracks[i].platformTimer--;
            }
            if (CurTerr->tracks[i].wallTimer > 0) {
                CurTerr->tracks[i].wallTimer--;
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

    gridPtr = &CurTerr->gridIndices[CurTerr->cells[TER_PLATFORM_CELL].start];
    for (i = 0; i < CurTerr->cells[TER_PLATFORM_CELL].count; i++, gridPtr++) {
        TerItem *item = &CurTerr->items[*gridPtr];

        if (CurTerr->platforms[item->instId].mtx != NULL) {
            if (CurTerr->platforms[item->instId].bounceCnt != 0) {
                if (CurTerr->platforms[item->instId].bounceCnt >= 125) {
                    CurTerr->platforms[item->instId].bounceVelocity +=
                        CurTerr->platforms[item->instId].bounceForce -
                        CurTerr->platforms[item->instId].bounceVelocity * CurTerr->platforms[item->instId].bounceDamping;
                } else {
                    CurTerr->platforms[item->instId].bounceVelocity +=
                        -CurTerr->platforms[item->instId].bounceVelocity * CurTerr->platforms[item->instId].bounceDamping;
                }
                CurTerr->platforms[item->instId].bounceVelocity +=
                    NuFabs(CurTerr->platforms[item->instId].bounceOffset) *
                        -CurTerr->platforms[item->instId].bounceOffset *
                        CurTerr->platforms[item->instId].bounceSpring * 0.5f -
                    CurTerr->platforms[item->instId].bounceOffset * CurTerr->platforms[item->instId].bounceSpring;
                CurTerr->platforms[item->instId].bounceOffset += CurTerr->platforms[item->instId].bounceVelocity;
                CurTerr->platforms[item->instId].bounceCnt--;
                CurTerr->platforms[item->instId].mtx->_31 += CurTerr->platforms[item->instId].bounceOffset;
            }
            item->pos.x = CurTerr->platforms[item->instId].mtx->_30;
            item->pos.y = CurTerr->platforms[item->instId].mtx->_31;
            item->pos.z = CurTerr->platforms[item->instId].mtx->_32;
        }

        if (CurTerr->platforms[item->instId].flag1) {
            CurTerr->platforms[item->instId].bounceCnt = 128;
        }
        CurTerr->platforms[item->instId].flag1 = 0;
        CurTerr->platforms[item->instId].mtx44 = NULL;

        if (CurTerr->platforms[item->instId].flag0) {
            if (!(item->pos.x - item->radiusSqr > maxX ||
                  item->pos.x + item->radiusSqr < minX ||
                  item->pos.x - item->radiusSqr > maxZ ||
                  item->pos.z + item->radiusSqr < minZ)) {
                if (CurTerr->numActivePlats < TER_MAX_ACTIVE_PLATFORMS) {
                    CurTerr->activePlats[CurTerr->numActivePlats++] = *gridPtr;
                }
            }
        } else {
            if (!(item->pos.x + item->min.x > maxX ||
                  item->pos.x + item->max.x < minX ||
                  item->pos.x + item->min.z > maxZ ||
                  item->pos.z + item->max.z < minZ)) {
                if (CurTerr->numActivePlats < TER_MAX_ACTIVE_PLATFORMS) {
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

    if (TER_TRIANGLE_THRESHOLD < poly->norm[1].y) {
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

    if (poly->norm[1].y > TER_TRIANGLE_THRESHOLD) {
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

    if (poly->attr.bytes.flags2 & TER_POLY_CRUSH_MASK) {
        col = 0xffff;
    } else if (poly->attr.bytes.extra != 0) {
        poly->attr.bytes.flags3 = TER_DEBUG_POLY_MARK;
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

    if (poly->norm[1].y > TER_TRIANGLE_THRESHOLD) {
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

    if (poly->norm[1].y > TER_TRIANGLE_THRESHOLD) {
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

    if (poly->norm[1].y < TER_SINGLE_TRIANGLE) {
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

    if (poly->norm[1].y < TER_SINGLE_TRIANGLE) {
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
static inline short InsideLine(float px, float py, float x1, float y1, float x2, float y2) {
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
            if (InsideLine(px, pz, 0.0f, 0.0f, ax, az) &&
                InsideLine(px, pz, bx, bz, 0.0f, 0.0f) &&
                InsideLine(px, pz, ax, az, bx, bz)) {
                return 1;
            }
        } else if (InsideLine(px, pz, ax, az, 0.0f, 0.0f) &&
                InsideLine(px, pz, 0.0f, 0.0f, bx, bz) &&
                InsideLine(px, pz, bx, bz, ax, az)) {
            return 1;
        }
    } else if (NuFabs(norm->x) >= NuFabs(norm->y) && NuFabs(norm->x) >= NuFabs(norm->z)) {
        if (norm->x < 0.0f) {
            if (InsideLine(py, pz, ay, az, 0.0f, 0.0f) &&
                InsideLine(py, pz, 0.0f, 0.0f, by, bz) &&
                InsideLine(py, pz, by, bz, ay, az)) {
                return 1;
            }
        } else if (InsideLine(py, pz, 0.0f, 0.0f, ay, az) &&
                InsideLine(py, pz, by, bz, 0.0f, 0.0f) &&
                InsideLine(py, pz, ay, az, by, bz)) {
            return 1;
        }
    } else {
        if (norm->z < 0.0f) {
            if (InsideLine(py, px, 0.0f, 0.0f, ay, ax) &&
                InsideLine(py, px, by, bx, 0.0f, 0.0f) &&
                InsideLine(py, px, ay, ax, by, bx)) {
                return 1;
            }
        } else if (InsideLine(py, px, ay, ax, 0.0f, 0.0f) &&
                InsideLine(py, px, 0.0f, 0.0f, by, bx) &&
                InsideLine(py, px, by, bx, ay, ax)) {
            return 1;
        }
    }
    return 0;
}

/* Copies all four polygon attributes as one word (our helper, guess). */
static inline void CopyPolyAttr(int *dst, const int *src) {
    *dst = *src;
}

/* Scans static terrain (via a 16-slot XZ cache) and optionally moving platforms around pos,
 * collecting polygons overlapping the query box and matching mask into TerI->scanBuf. */
void NewScan(NUVEC *pos, int mask, int scanPlats) {
    NUVEC p;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;
    TerPoly **outPtr;
    TerPoly **outEnd;
    TerPoly **srcPoly;
    short *outHdr;
    short *srcHdr;
    short *gridPtr;
    float minX;
    float maxX;
    float minZ;
    float maxZ;
    float relMinX;
    float relMaxX;
    float relMaxZ;
    float relMinZ;
    int outCount;
    int count;
    int hitIdx;
    int oldestIdx;
    int i;
    int j;
    int cellIdx;
    int itemIdx;

    p = *pos;
    oldestIdx = -1;
    j = 0x7fffffff;
    hitIdx = -1;

    for (i = 0; i < TER_CACHE_SLOTS; i++) {
        if (CurTerr->scanCache[i].age > 0 &&
            p.x + 1.0f - CurTerr->scanCache[i].pos.x < 2.0f &&
            p.z + 1.0f - CurTerr->scanCache[i].pos.z < 2.0f &&
            p.x + 1.0f - CurTerr->scanCache[i].pos.x > 0.0f &&
            p.z + 1.0f - CurTerr->scanCache[i].pos.z > 0.0f) {
            hitIdx = i;
            break;
        }
        if (CurTerr->scanCache[i].age < j) {
            j = CurTerr->scanCache[i].age;
            oldestIdx = i;
        }
    }

    if (hitIdx >= 0) {
        outHdr = (short *)TerI->scanBuf;
        outPtr = (TerPoly **)(outHdr + 2);
        outEnd = outPtr + (TER_SCAN_LIMIT - 1);
        CurTerr->scanCache[hitIdx].age = TER_CACHE_LIFETIME;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        minX = p.x - 0.1f;
        minZ = p.z - 0.1f;
        outCount = 0;
        srcHdr = (short *)&CurTerr->scanCache[hitIdx].firstHeader;

        while (srcHdr[0] > 0) {
            itemIdx = srcHdr[1];
            srcPoly = (TerPoly **)(srcHdr + 2);
            item = &CurTerr->items[itemIdx];

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                relMaxX = maxX - item->pos.x;
                relMinX = minX - item->pos.x;
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ - item->pos.z;

                for (i = srcHdr[0]; i > 0; i--, srcPoly++) {
                    poly = *srcPoly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                        *outPtr++ = poly;
                        outCount++;
                    }
                }
                srcHdr = (short *)srcPoly;
                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = itemIdx;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            } else {
                srcHdr = (short *)(srcPoly + srcHdr[0]);
            }
        }
    } else {
        outHdr = (short *)&CurTerr->scanCache[oldestIdx].firstHeader;
        outPtr = (TerPoly **)(outHdr + 2);
        maxX = p.x + 1.0f;
        maxZ = p.z + 1.0f;
        minX = p.x - 1.0f;
        minZ = p.z - 1.0f;
        outEnd = outPtr + (TER_SCAN_LIMIT - 1);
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
                        relMaxX = maxX - item->pos.x;
                        relMinX = minX - item->pos.x;
                        relMaxZ = maxZ - item->pos.z;
                        relMinZ = minZ - item->pos.z;
                        group = (TerGroup *)item->data;

                        while (group->id >= 0) {
                            poly = (TerPoly *)(group + 1);
                            count = group->numPolys;

                            if (group->minX <= relMaxX && group->maxX > relMinX) {
                                if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                    for (; count > 0; count--, poly++) {
                                        if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                            poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                            outPtr < outEnd) {
                                            *outPtr++ = poly;
                                            outCount++;
                                        }
                                    }
                                    group = (TerGroup *)poly;
                                } else {
                                    group = (TerGroup *)(poly + count);
                                }
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        }

                        if (outCount != 0) {
                            outHdr[0] = outCount;
                            outHdr[1] = *gridPtr;
                            outCount = 0;
                            outHdr = (short *)outPtr;
                            outPtr = (TerPoly **)(outHdr + 2);
                        }
                    }
                }
            }
        }

        CurTerr->scanCache[oldestIdx].pos.x = pos->x;
        CurTerr->scanCache[oldestIdx].pos.z = pos->z;
        CurTerr->scanCache[oldestIdx].age = TER_CACHE_LIFETIME;
        outHdr[0] = 0;
        outHdr[1] = 0;

        outHdr = (short *)TerI->scanBuf;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        minX = p.x - 0.1f;
        minZ = p.z - 0.1f;
        outPtr = (TerPoly **)(outHdr + 2);
        outEnd = outPtr + (TER_SCAN_LIMIT - 1);
        outCount = 0;
        srcHdr = (short *)&CurTerr->scanCache[oldestIdx].firstHeader;

        while (srcHdr[0] > 0) {
            itemIdx = srcHdr[1];
            srcPoly = (TerPoly **)(srcHdr + 2);
            item = &CurTerr->items[itemIdx];

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                relMaxX = maxX - item->pos.x;
                relMinX = minX - item->pos.x;
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ - item->pos.z;

                for (i = srcHdr[0]; i > 0; i--, srcPoly++) {
                    poly = *srcPoly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                        *outPtr++ = poly;
                        outCount++;
                    }
                }
                srcHdr = (short *)srcPoly;
                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = itemIdx;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            } else {
                srcHdr = (short *)(srcPoly + srcHdr[0]);
            }
        }
    }

    minX -= 0.05f;
    maxX += 0.05f;
    minZ -= 0.05f;
    maxZ += 0.05f;

    if (scanPlats) {
        cellIdx = TER_PLATFORM_CELL;
        gridPtr = &CurTerr->gridIndices[CurTerr->cells[cellIdx].start];
        for (j = 0; j < CurTerr->cells[cellIdx].count; j++, gridPtr++) {
            item = &CurTerr->items[*gridPtr];
            count = 1;

            if (CurTerr->platforms[item->instId].instFlags != NULL) {
                if (!CurTerr->platforms[item->instId].instFlags->visible) {
                    count = 0;
                }
            }

            if (count) {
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
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX - item->pos.x;
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ - item->pos.z;
                }

                if (item->min.x <= relMaxX && item->min.z <= relMaxZ &&
                    item->max.x >= relMinX && item->max.z > relMinZ &&
                    item->type != TER_ITEM_NONE) {
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        count = group->numPolys;

                        if (group->minX <= relMaxX && group->maxX > relMinX) {
                            if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                for (; count > 0; count--, poly++) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        outPtr < outEnd &&
                                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                        *outPtr++ = poly;
                                        outCount++;
                                    }
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        } else {
                            group = (TerGroup *)(poly + count);
                        }
                    }

                    if (outCount != 0) {
                        outHdr[0] = outCount;
                        outHdr[1] = *gridPtr;
                        outCount = 0;
                        outHdr = (short *)outPtr;
                        outPtr = (TerPoly **)(outHdr + 2);
                    }
                }
            }
        }
    }

    outHdr[0] = 0;
    outHdr[1] = 0;
}

/* Scans static terrain and platforms around pos into TerI->scanBuf, transforming rotating
 * platform polygons into world-oriented copies in ScaleTerrain using VU0 scratch vectors. */
void NewScanRot(NUVEC *pos, int mask) {
    NUVEC p;
    int scaleIdx;
    NUVEC4 *v;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;
    TerPoly **outPtr;
    TerPoly **outEnd;
    TerPoly **srcPoly;
    short *outHdr;
    short *srcHdr;
    short *gridPtr;
    float minX;
    float maxX;
    float minZ;
    float maxZ;
    float relMinX;
    float relMaxX;
    float relMaxZ;
    float relMinZ;
    int outCount;
    int polyCount;
    int oldestIdx;
    int i;
    int j;
    int cellIdx;
    int itemIdx;

    scaleIdx = 0;
    /* The aligned vector before v holds the first normal for the four-vector transform. */
    v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(TER_PLATFORM_SCRATCH_BYTES) + sizeof(NUVEC4));

    p = *pos;
    oldestIdx = -1;
    j = 0x7fffffff;
    for (i = 0; i < TER_CACHE_SLOTS; i++) {
        if (CurTerr->scanCache[i].age > 0 &&
            p.x + 1.0f - CurTerr->scanCache[i].pos.x < 2.0f &&
            p.z + 1.0f - CurTerr->scanCache[i].pos.z < 2.0f &&
            p.x + 1.0f - CurTerr->scanCache[i].pos.x > 0.0f &&
            p.z + 1.0f - CurTerr->scanCache[i].pos.z > 0.0f) {
            break;
        }
        if (CurTerr->scanCache[i].age < j) {
            j = CurTerr->scanCache[i].age;
            oldestIdx = i;
        }
    }

    /* The executable searches the cache, then selects slot zero for the rotated scan. */
    oldestIdx = 0;

    if (CurTerr->scanCache[oldestIdx].age < TER_CACHE_REFRESH_AGE) {
        outPtr = (TerPoly **)CurTerr->scanCache[oldestIdx].polys;
        outHdr = (short *)&CurTerr->scanCache[oldestIdx].firstHeader;
        maxX = p.x + 1.0f;
        maxZ = p.z + 1.0f;
        minX = p.x - 1.0f;
        minZ = p.z - 1.0f;
    } else {
        maxX = p.x + 0.1f;
        minX = p.x - 0.1f;
        maxZ = p.z + 0.1f;
        minZ = p.z - 0.1f;
        outPtr = (TerPoly **)&TerI->scanBuf[1];
        outHdr = (short *)TerI->scanBuf;
    }

    outEnd = outPtr + (TER_SCAN_LIMIT - 1);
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
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX - item->pos.x;
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ - item->pos.z;
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        polyCount = group->numPolys;

                        if (group->minX <= relMaxX && group->maxX > relMinX) {
                            if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                for (; polyCount > 0; polyCount--, poly++) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        outPtr < outEnd) {
                                        *outPtr++ = poly;
                                        outCount++;
                                    }
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + polyCount);
                            }
                        } else {
                            group = (TerGroup *)(poly + polyCount);
                        }
                    }

                    if (outCount != 0) {
                        outHdr[0] = outCount;
                        outCount = 0;
                        outHdr[1] = *gridPtr;
                        outHdr = (short *)outPtr;
                        outPtr = (TerPoly **)(outHdr + 2);
                    }
                }
            }
        }
    }

    if (CurTerr->scanCache[oldestIdx].age < TER_CACHE_REFRESH_AGE) {
        CurTerr->scanCache[oldestIdx].age = TER_CACHE_LIFETIME;
        CurTerr->scanCache[oldestIdx].pos.x = pos->x;
        CurTerr->scanCache[oldestIdx].pos.z = pos->z;
        outHdr[0] = 0;
        outHdr[1] = 0;

        outHdr = (short *)TerI->scanBuf;
        maxX = p.x + 0.1f;
        maxZ = p.z + 0.1f;
        minZ = p.z - 0.1f;
        minX = p.x - 0.1f;
        outPtr = (TerPoly **)(outHdr + 2);
        outEnd = outPtr + (TER_SCAN_LIMIT - 1);
        outCount = 0;
        srcHdr = (short *)&CurTerr->scanCache[oldestIdx].firstHeader;

        while (srcHdr[0] > 0) {
            itemIdx = srcHdr[1];
            srcPoly = (TerPoly **)(srcHdr + 2);
            item = &CurTerr->items[itemIdx];

            if (item->min.x <= maxX && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.z > minZ &&
                item->type != TER_ITEM_NONE) {
                relMaxX = maxX - item->pos.x;
                relMinX = minX - item->pos.x;
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ - item->pos.z;

                for (i = srcHdr[0]; i > 0; i--, srcPoly++) {
                    poly = *srcPoly;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        outPtr < outEnd &&
                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                        *outPtr++ = poly;
                        outCount++;
                    }
                }
                srcHdr = (short *)srcPoly;
                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = itemIdx;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            } else {
                srcHdr = (short *)(srcPoly + srcHdr[0]);
            }
        }
    }

    minX -= 0.05f;
    maxX += 0.05f;
    minZ -= 0.05f;
    maxZ += 0.05f;

    cellIdx = TER_PLATFORM_CELL;
    if (minX > CurTerr->camMin.x && maxX < CurTerr->camMax.x &&
        minZ > CurTerr->camMin.z && maxZ < CurTerr->camMax.z) {
        gridPtr = CurTerr->activePlats;
        j = CurTerr->numActivePlats;
    } else {
        gridPtr = &CurTerr->gridIndices[CurTerr->cells[cellIdx].start];
        j = CurTerr->cells[cellIdx].count;
    }

    while (j > 0) {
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
            relMaxX = maxX - item->pos.x;
            relMinX = minX - item->pos.x;
            relMaxZ = maxZ - item->pos.z;
            relMinZ = minZ - item->pos.z;
        }

        if (CurTerr->platforms[item->instId].flag0) {
            float dx = (maxX + minX) * 0.5f - item->pos.x;
            float dz = (maxZ + minZ) * 0.5f - item->pos.z;
            float distSqr = dx * dx + dz * dz;

            if (item->type != TER_ITEM_NONE && distSqr < item->radiusSqr + 0.00001f) {
                group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    poly = (TerPoly *)(group + 1);
                    polyCount = group->numPolys;

                    for (; polyCount > 0; polyCount--, poly++) {
                        if (outPtr < outEnd && (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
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

                            if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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

                                CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                                ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                                ScaleTerrain[scaleIdx].v[0].y = v[0].y;
                                ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                                ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                                ScaleTerrain[scaleIdx].v[1].y = v[1].y;
                                ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                                ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                                ScaleTerrain[scaleIdx].v[2].y = v[2].y;
                                ScaleTerrain[scaleIdx].v[2].z = v[2].z;

                                if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
                                    ScaleTerrain[scaleIdx].v[3].x = v[3].x;
                                    ScaleTerrain[scaleIdx].v[3].y = v[3].y;
                                    ScaleTerrain[scaleIdx].v[3].z = v[3].z;

                                    invLen = 1.0f / NuFsqrt(v[4].x * v[4].x + v[4].y * v[4].y + v[4].z * v[4].z);
                                    ScaleTerrain[scaleIdx].norm[1].x = v[4].x * invLen;
                                    ScaleTerrain[scaleIdx].norm[1].y = v[4].y * invLen;
                                    ScaleTerrain[scaleIdx].norm[1].z = v[4].z * invLen;
                                } else {
                                    ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                }

                                invLen = 1.0f / NuFsqrt(v[-1].x * v[-1].x + v[-1].y * v[-1].y + v[-1].z * v[-1].z);
                                ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * invLen;
                                ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * invLen;
                                ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * invLen;

                                *outPtr++ = &ScaleTerrain[scaleIdx];
                                outCount++;
                                scaleIdx++;
                            }
                        }
                    }
                    group = (TerGroup *)poly;
                }

                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = *gridPtr;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            }
        } else {
            if (item->min.x <= relMaxX && item->min.z <= relMaxZ &&
                item->max.x >= relMinX && item->max.z > relMinZ &&
                item->type != TER_ITEM_NONE) {
                group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    poly = (TerPoly *)(group + 1);
                    polyCount = group->numPolys;

                    if (group->minX <= relMaxX && group->maxX > relMinX) {
                        if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                            for (; polyCount > 0; polyCount--, poly++) {
                                if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                    poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                    outPtr < outEnd &&
                                    (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                    *outPtr++ = poly;
                                    outCount++;
                                }
                            }
                            group = (TerGroup *)poly;
                        } else {
                            group = (TerGroup *)(poly + polyCount);
                        }
                    } else {
                        group = (TerGroup *)(poly + polyCount);
                    }
                }

                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = *gridPtr;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            }
        }

        j--;
        gridPtr++;
    }

    NuScratchRelease();
    outHdr[0] = 0;
    outHdr[1] = 0;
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
    int itemIdx;
    int polyCount;
    TerPoly **polyPtr;
    TerPoly *poly;
    float relX;
    float relZ;
    int hit;
    float y;

    belowPoly = NULL;
    abovePoly = NULL;
    eBelowPoly = NULL;
    eAbovePoly = NULL;
    eAboveItem = -1;
    aboveItem = -1;
    castnum = -1;
    ecastnum = -1;
    belowY = -TER_NO_HEIGHT;
    aboveY = TER_NO_HEIGHT;
    eBelowY = -TER_NO_HEIGHT;
    eAboveY = TER_NO_HEIGHT;
    hdrPtr = (short *)&TerI->scanBuf[0];

    while (hdrPtr[0] > 0) {
        itemIdx = hdrPtr[1];
        polyPtr = (TerPoly **)(hdrPtr + 2);
        relX = pos->x - CurTerr->items[itemIdx].pos.x;
        relZ = pos->z - CurTerr->items[itemIdx].pos.z;

        for (polyCount = hdrPtr[0]; polyCount > 0; polyCount--, polyPtr++) {
            poly = *polyPtr;

            if (poly->norm[1].y > TER_TRIANGLE_THRESHOLD) {
                hit = 0;
                if (poly->norm[0].y > 0.0f) {
                    if (InsideLine(relX, relZ, poly->v[1].x, poly->v[1].z, poly->v[0].x, poly->v[0].z) &&
                        InsideLine(relX, relZ, poly->v[0].x, poly->v[0].z, poly->v[2].x, poly->v[2].z) &&
                        InsideLine(relX, relZ, poly->v[2].x, poly->v[2].z, poly->v[1].x, poly->v[1].z)) {
                        hit = 1;
                    }
                } else if (poly->norm[0].y < 0.0f) {
                    if (InsideLine(relX, relZ, poly->v[0].x, poly->v[0].z, poly->v[1].x, poly->v[1].z) &&
                        InsideLine(relX, relZ, poly->v[2].x, poly->v[2].z, poly->v[0].x, poly->v[0].z) &&
                        InsideLine(relX, relZ, poly->v[1].x, poly->v[1].z, poly->v[2].x, poly->v[2].z)) {
                        hit = 2;
                    }
                }

                if (hit != 0) {
                    y = (poly->norm[0].x * (relX - poly->v[0].x) + poly->norm[0].z * (relZ - poly->v[0].z)) /
                            -poly->norm[0].y +
                        (poly->v[0].y + CurTerr->items[itemIdx].pos.y);

                    if (poly->attr.bytes.extra != 0) {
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
                hit = 0;
                if (poly->norm[0].y > 0.0f) {
                    if (InsideLine(relX, relZ, poly->v[1].x, poly->v[1].z, poly->v[0].x, poly->v[0].z) &&
                        InsideLine(relX, relZ, poly->v[0].x, poly->v[0].z, poly->v[2].x, poly->v[2].z) &&
                        InsideLine(relX, relZ, poly->v[3].x, poly->v[3].z, poly->v[1].x, poly->v[1].z) &&
                        InsideLine(relX, relZ, poly->v[2].x, poly->v[2].z, poly->v[3].x, poly->v[3].z)) {
                        hit = 1;
                    }
                } else if (poly->norm[0].y < 0.0f) {
                    if (InsideLine(relX, relZ, poly->v[0].x, poly->v[0].z, poly->v[1].x, poly->v[1].z) &&
                        InsideLine(relX, relZ, poly->v[2].x, poly->v[2].z, poly->v[0].x, poly->v[0].z) &&
                        InsideLine(relX, relZ, poly->v[1].x, poly->v[1].z, poly->v[3].x, poly->v[3].z) &&
                        InsideLine(relX, relZ, poly->v[3].x, poly->v[3].z, poly->v[2].x, poly->v[2].z)) {
                        hit = 2;
                    }
                }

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

                        if (poly->attr.bytes.extra != 0) {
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

                        if (poly->attr.bytes.extra != 0) {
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
        }

        hdrPtr = (short *)polyPtr;
    }

    if (eAboveY < TER_NO_HEIGHT && eAboveNorm.y < 0.0f) {
        EShadRoofY = eAboveY;
        eshadroofhit = 1;
        EShadRoofNorm.x = eAboveNorm.x;
        EShadRoofNorm.y = eAboveNorm.y;
        EShadRoofNorm.z = eAboveNorm.z;
        EShadRoofPoly = eAbovePoly;
        ecastroofnum = eAboveItem;
    } else {
        EShadRoofPoly = NULL;
        EShadRoofY = TER_NO_HEIGHT;
    }

    if (eAboveY < TER_NO_HEIGHT && eAboveNorm.y > 0.0f) {
        EShadY = eAboveY;
        EShadPoly = eAbovePoly;
        eshadhit = 1;
        ecastnum = eAboveItem;
        EShadNorm.x = eAboveNorm.x;
        EShadNorm.y = eAboveNorm.y;
        EShadNorm.z = eAboveNorm.z;
    } else if (eBelowY > -TER_NO_HEIGHT) {
        EShadY = eBelowY;
        EShadPoly = eBelowPoly;
        eshadhit = 2;
        EShadNorm.x = eBelowNorm.x;
        EShadNorm.y = eBelowNorm.y;
        EShadNorm.z = eBelowNorm.z;
    } else {
        eshadhit = 3;
        EShadY = TER_NO_HEIGHT;
        EShadNorm.y = 1.0f;
        EShadPoly = NULL;
    }

    if (aboveY < TER_NO_HEIGHT && aboveNorm.y < 0.0f) {
        ShadRoofY = aboveY;
        shadroofhit = 1;
        ShadRoofNorm.x = aboveNorm.x;
        ShadRoofNorm.y = aboveNorm.y;
        ShadRoofNorm.z = aboveNorm.z;
        ShadRoofPoly = abovePoly;
        castroofnum = aboveItem;
    } else {
        ShadRoofPoly = NULL;
        ShadRoofY = TER_NO_HEIGHT;
    }

    if (aboveY < TER_NO_HEIGHT && aboveNorm.y > 0.0f) {
        shadhit = 1;
        pos->y = aboveY;
        ShadNorm.x = aboveNorm.x;
        ShadNorm.y = aboveNorm.y;
        ShadNorm.z = aboveNorm.z;
        ShadPoly = abovePoly;
        castnum = aboveItem;
    } else if (belowY > -TER_NO_HEIGHT) {
        ShadNorm.x = belowNorm.x;
        ShadPoly = belowPoly;
        ShadNorm.y = belowNorm.y;
        ShadNorm.z = belowNorm.z;
        shadhit = 2;
        pos->y = belowY;
    } else {
        pos->y = TER_NO_HEIGHT;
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
                TerI->hitType = TER_HIT_EDGE | TER_HIT_OVERLAP;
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

    hitZ = -(v.x * perp.x + v.y * perp.y) / s;
    tmp.x = perp.y * edge.z;
    tmp.y = -(perp.x * edge.z);
    tmp.z = perp.x * edge.y - perp.y * edge.x;
    s = NuFsqrt(tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z);
    tmp.z /= s;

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
                TerI->hitType = TER_HIT_EDGE;
                TerI->hitTime = hitZ / TerI->moveLen;
                TerI->hitNorm.x = -(TerI->rotV[v0].x + edge.x * s);
                TerI->hitNorm.y = -(TerI->rotV[v0].y + edge.y * s);
                TerI->hitNorm.z = hitZ - (TerI->rotV[v0].z + edge.z * s);
                *vertMask &= clearMask;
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
        if (d < 0.0f || s < d) {
            return 0;
        }

        edge.x = edge.x * d + TerI->rotV[v0].x;
        edge.y = edge.y * d + TerI->rotV[v0].y;
        edge.z = edge.z * d + TerI->rotV[v0].z;
        d = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
        if (d < TerI->radiusSqr) {
            d = 1.0f / NuFsqrt(d);
            TerI->hitType = TER_HIT_EDGE | TER_HIT_OVERLAP;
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
            TerI->hitType = TER_HIT_VERTEX | TER_HIT_OVERLAP;
            TerI->hitTime = 0.0f;
            TerI->hitNorm.x = -TerI->rotV[vIdx].x * dz;
            TerI->hitNorm.y = -TerI->rotV[vIdx].y * dz;
            TerI->hitNorm.z = -TerI->rotV[vIdx].z * dz;
            return 1;
        }
    } else {
        dist = hitZ / TerI->moveLen;
        if (dist < TerI->hitTime) {
            TerI->hitType = TER_HIT_VERTEX;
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
            TerI->hitType = TER_HIT_SPHERE | TER_HIT_OVERLAP;
            TerI->hitTime = 0.0f;
            TerI->hitNorm.x = -pos->x * dz;
            TerI->hitNorm.y = -pos->y * dz;
            TerI->hitNorm.z = -pos->z * dz;
            return 1;
        }
    } else {
        dist = hitZ / TerI->moveLen;
        if (dist < TerI->hitTime) {
            TerI->hitType = TER_HIT_SPHERE;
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
int HitPoly(float d0Start, float d0End, float d1Start, float d1End, TerPoly *poly) {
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
            TerI->hitType = (d0Start > 0.0f) ? TER_HIT_FACE : (TER_HIT_FACE | TER_HIT_OVERLAP);
            hit = 1;
            TerI->hitTime = t;
            TerI->hitNorm.x = poly->norm[0].x;
            TerI->hitNorm.y = poly->norm[0].y;
            TerI->hitNorm.z = poly->norm[0].z;
            TerI->wallHit = poly->attr.bytes.flags3 & 1;
        }
    }

    if (poly->norm[1].y < TER_SINGLE_TRIANGLE) {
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
                    TerI->hitType = TER_HIT_FACE;
                    TerI->hitTime = t;
                    TerI->hitNorm.x = poly->norm[1].x;
                    TerI->hitNorm.y = poly->norm[1].y;
                    TerI->hitNorm.z = poly->norm[1].z;
                } else {
                    TerI->hitType = TER_HIT_FACE | TER_HIT_OVERLAP;
                    TerI->hitTime = t;
                    TerI->hitNorm.x = poly->norm[1].x;
                    TerI->hitNorm.y = poly->norm[1].y;
                    TerI->hitNorm.z = poly->norm[1].z;
                }
                hit = 1;
                TerI->wallHit = (poly->attr.bytes.flags3 & 2) >> 1;
            }
        }
    }

    if (TerI->yOffset != 0.0f) {
        vertMask = 0xf;
        DeRotateTerrain(poly);

        if (d0Start >= -TerI->yOffset) {
            if (CheckCylinder(0, 1, &vertMask, 0xc)) {
                TerI->hitEdge = TER_EDGE_01;
                hit |= 1;
                TerI->wallHit = poly->attr.bytes.flags3 & 1;
            }
            if (CheckCylinder(2, 0, &vertMask, 0xa)) {
                TerI->hitEdge = TER_EDGE_20;
                hit |= 1;
                TerI->wallHit = poly->attr.bytes.flags3 & 1;
            }
        }

        if (CheckCylinder(1, 2, &vertMask, 9)) {
            TerI->hitEdge = TER_EDGE_12;
            hit |= 1;
            TerI->wallHit = (poly->attr.bytes.flags3 & 1) | ((poly->attr.bytes.flags3 & 2) >> 1);
        }

        if (poly->norm[1].y < TER_SINGLE_TRIANGLE && d1Start >= -TerI->yOffset) {
            if (CheckCylinder(1, 3, &vertMask, 5)) {
                TerI->hitEdge = TER_EDGE_13;
                hit |= 1;
                TerI->wallHit = (poly->attr.bytes.flags3 & 2) >> 1;
            }
            if (CheckCylinder(3, 2, &vertMask, 3)) {
                TerI->hitEdge = TER_EDGE_32;
                hit |= 1;
                TerI->wallHit = (poly->attr.bytes.flags3 & 2) >> 1;
            }
            if ((vertMask & 8) && CheckSphere(3)) {
                hit = 1;
                TerI->wallHit = (poly->attr.bytes.flags3 & 2) >> 1;
            }
        }

        if (d0Start >= -TerI->yOffset) {
            if ((vertMask & 1) && CheckSphere(0)) {
                hit = 1;
                TerI->wallHit = poly->attr.bytes.flags3 & 1;
            }
            if ((vertMask & 2) && CheckSphere(1)) {
                hit = 1;
                TerI->wallHit = (poly->attr.bytes.flags3 & 1) | ((poly->attr.bytes.flags3 & 2) >> 1);
            }
        }

        if ((vertMask & 4) && CheckSphere(2)) {
            hit = 1;
            TerI->wallHit = (poly->attr.bytes.flags3 & 1) | ((poly->attr.bytes.flags3 & 2) >> 1);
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
                        TerI->hitType = (dStart > 0.0f) ? TER_HIT_FACE : (TER_HIT_FACE | TER_HIT_OVERLAP);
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
                                TerI->hitType = TER_HIT_FACE;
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
                            TerI->hitType = TER_HIT_FACE | TER_HIT_OVERLAP;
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
                        TerI->hitType = TER_HIT_FACE | TER_HIT_OVERLAP;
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
                    TerI->hitType = TER_HIT_FACE | TER_HIT_OVERLAP;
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
    short *scanPtr;
    float d0End;
    float d0Start;
    float d1End;
    float d1Start;
    float radius;
    TerPoly **polyPtr;
    int hit;
    int i;

    d0End = 0.0f;
    d0Start = 0.0f;
    d1End = 0.0f;
    d1Start = 0.0f;

    if (TerrOverRideScan == NULL) {
        scanPtr = (short *)TerI->scanBuf;
    } else {
        scanPtr = (short *)TerrOverRideScan;
    }

    hit = 0;
    radius = TerI->yOffset;
    TerI->wallHit = 0;
    TerI->hitType = TER_HIT_NONE;
    TerI->hitTime = 999.9f;
    HitWallSpline();
    TerI->moveXZLen = NuFsqrt(TerI->move.x * TerI->move.x + TerI->move.z * TerI->move.z);

nextBlock:
    while (scanPtr[0] > 0) {
        TerI->relPos.x = TerI->pos.x - CurTerr->items[scanPtr[1]].pos.x;
        TerI->relPos.y = TerI->pos.y - CurTerr->items[scanPtr[1]].pos.y;
        TerI->relPos.z = TerI->pos.z - CurTerr->items[scanPtr[1]].pos.z;
        TerI->relEnd.x = TerI->pos.x + TerI->move.x - CurTerr->items[scanPtr[1]].pos.x;
        TerI->relEnd.y = TerI->pos.y + TerI->move.y - CurTerr->items[scanPtr[1]].pos.y;
        TerI->relEnd.z = TerI->pos.z + TerI->move.z - CurTerr->items[scanPtr[1]].pos.z;

        polyPtr = (TerPoly **)(scanPtr + 2);
        for (i = scanPtr[0]; i > 0; i--, polyPtr++) {
            TerPoly *poly = *polyPtr;
            int checkPoly = 0;

            /* The original spins on the marker set by the platform drawing code. */
            while (poly->attr.bytes.flags3 == TER_DEBUG_POLY_MARK) {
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

            if (poly->norm[1].y < TER_SINGLE_TRIANGLE) {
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

            if (checkPoly && HitPoly(d0Start, d0End, d1Start, d1End, poly)) {
                hit = 1;
                TerI->hitItem = scanPtr[1];
                if ((TerI->hitType & TER_HIT_OVERLAP) &&
                    (TerI->hitPoly->attr.bytes.flags2 & TER_POLY_CRUSH_MASK)) {
                    PlatCrush = TerI->hitPoly->attr.bytes.surface + 1;
                }
            }
        }

        scanPtr = (short *)polyPtr;
    }

    if (scanPtr[0] < 0) {
        while (scanPtr[0] < 0) {
            scanPtr += ABS(scanPtr[0]) * 2 + 2;
        }
        /* Resume the positive-count scan after skipping consecutive masked runs. */
        goto nextBlock;
    }

    for (i = 0; i < curSphereter; i++) {
        NUVEC pt;

        pt = SphereData[i].pos;
        pt.y = pt.y * TerI->sphereYScale - TerI->yOffset * TerI->sphereYOffScale;
        DeRotatePoint(&pt);
        hit |= CheckSphereTer(&pt, SphereData[i].radius);
    }

    if (TerI->hitType != TER_HIT_NONE && TerI->hitItem != -1 &&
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
    TerI->hitType = TER_HIT_NONE;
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

    if (poly->norm[1].y < TER_SINGLE_TRIANGLE) {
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
        if (HitPoly(d0Start, d0End, d1Start, d1End, poly)) {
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
    TerPoly **outEnd;
    short *outHdr;
    TerPoly **outPtr;
    float range;
    float length;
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
    int count;
    TerPoly *poly;
    TerGroup *group;
    TerItem *item;
    short *gridPtr;
    TerWallSpline *spline;

    ScaleTerrain = ScaleTerrainT1;
    outEnd = (TerPoly **)&TerI->scanBuf[TER_SCAN_LIMIT];
    platinrange = 0;
    scaleIdx = 0;
    TerI->field86 = -1;
    outHdr = (short *)TerI->scanBuf;
    outPtr = (TerPoly **)(outHdr + 2);
    outCount = 0;

    if (TerI->scanMode != TER_SCAN_SWEPT) {
        range = NuFsqrt(TerI->move.x * TerI->move.x +
                        TerI->move.y * TerI->move.y +
                        TerI->move.z * TerI->move.z);
        range += TerI->yOffset + 1.0f;
        maxX = TerI->pos.x + 0.05f + range;
        maxY = TerI->pos.y + 0.05f + range * TerI->sphereYOffScale;
        maxZ = TerI->pos.z + 0.05f + range;
        minX = TerI->pos.x - 0.05f - range;
        minY = TerI->pos.y - 0.05f - range * TerI->sphereYOffScale;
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
                item = &CurTerr->items[*gridPtr];

                if (item->min.x <= maxX && item->min.y <= maxY && item->min.z <= maxZ &&
                    item->max.x >= minX && item->max.y > minY && item->max.z > minZ &&
                    item->type != TER_ITEM_NONE) {
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX - item->pos.x;
                    relMaxY = maxY - item->pos.y;
                    relMinY = minY - item->pos.y;
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ - item->pos.z;
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        count = group->numPolys;

                        if (group->minX <= relMaxX && group->maxX > relMinX) {
                            if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                for (; count > 0; count--, poly++) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        poly->minY <= relMaxY && poly->maxY > relMinY &&
                                        outPtr < outEnd &&
                                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0) &&
                                        (poly->attr.bytes.flags2 & flags2Mask) != TER_POLY_SCAN_MASK) {
                                        if (TerI->sphereYOffScale == 1.0f) {
                                            *outPtr++ = poly;
                                            outCount++;
                                        } else {
                                            ScaleTerrain[scaleIdx].attr.bytes.surface = poly->attr.bytes.surface;
                                            ScaleTerrain[scaleIdx].attr.bytes.extra = poly->attr.bytes.extra;
                                            ScaleTerrain[scaleIdx].attr.bytes.flags2 = poly->attr.bytes.flags2;
                                            ScaleTerrain[scaleIdx].attr.bytes.flags3 = poly->attr.bytes.flags3;

                                            ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                            ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                            ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                            ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                            ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                            ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                            ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
                                                ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                                ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                                ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                length = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                        poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                        poly->norm[1].z * poly->norm[1].z);
                                                ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * length;
                                                ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * length;
                                                ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * length;
                                            } else {
                                                ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                            }

                                            length = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                    poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                    poly->norm[0].z * poly->norm[0].z);
                                            ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * length;
                                            ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * length;
                                            ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * length;

                                            *outPtr++ = &ScaleTerrain[scaleIdx];
                                            outCount++;
                                            scaleIdx++;
                                        }
                                    }
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        } else {
                            group = (TerGroup *)(poly + count);
                        }
                    }

                    if (outCount != 0) {
                        outHdr[0] = outCount;
                        outHdr[1] = *gridPtr;
                        outCount = 0;
                        outHdr = (short *)outPtr;
                        outPtr = (TerPoly **)(outHdr + 2);
                    }
                }
            }
        }
    }

    if (curPickInst != 0) {
        for (i = 0; i < curPickInst; i++) {
            item = &CurTerr->items[i + TER_MAX_ITEMS];

            relMaxX = maxX - item->pos.x;
            relMinX = minX - item->pos.x;
            relMaxY = maxY - item->pos.y;
            relMinY = minY - item->pos.y;
            relMaxZ = maxZ - item->pos.z;
            relMinZ = minZ - item->pos.z;

            if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
                item->type != TER_ITEM_NONE) {
                group = (TerGroup *)item->data;

                while (group->id >= 0) {
                    poly = (TerPoly *)(group + 1);
                    count = group->numPolys;

                    if (group->minX <= relMaxX && group->maxX > relMinX) {
                        if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                            for (; count > 0; count--, poly++) {
                                if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                    poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                    poly->minY <= relMaxY && poly->maxY > relMinY &&
                                    outPtr < outEnd &&
                                    (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0) &&
                                    (poly->attr.bytes.flags2 & flags2Mask) != TER_POLY_SCAN_MASK) {
                                    if (TerI->sphereYOffScale == 1.0f) {
                                        *outPtr++ = poly;
                                        outCount++;
                                    } else {
                                        ScaleTerrain[scaleIdx].attr.bytes.surface = poly->attr.bytes.surface;
                                        ScaleTerrain[scaleIdx].attr.bytes.extra = poly->attr.bytes.extra;
                                        ScaleTerrain[scaleIdx].attr.bytes.flags2 = poly->attr.bytes.flags2;
                                        ScaleTerrain[scaleIdx].attr.bytes.flags3 = poly->attr.bytes.flags3;

                                        ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                        ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                        ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                        ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                        ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                        ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                        ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
                                            ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                            ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                            ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                            length = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                    poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                    poly->norm[1].z * poly->norm[1].z);
                                            ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * length;
                                            ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * length;
                                            ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * length;
                                        } else {
                                            ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                        }

                                        length = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                poly->norm[0].z * poly->norm[0].z);
                                        ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * length;
                                        ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * length;
                                        ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * length;

                                        *outPtr++ = &ScaleTerrain[scaleIdx];
                                        outCount++;
                                        scaleIdx++;
                                    }
                                }
                            }
                            group = (TerGroup *)poly;
                        } else {
                            group = (TerGroup *)(poly + count);
                        }
                    } else {
                        group = (TerGroup *)(poly + count);
                    }
                }

                if (outCount != 0) {
                    outHdr[0] = outCount;
                    outHdr[1] = i + TER_MAX_ITEMS;
                    outCount = 0;
                    outHdr = (short *)outPtr;
                    outPtr = (TerPoly **)(outHdr + 2);
                }
            }
        }
    }

    TerI->platScanStart = (TerScanSlot *)outHdr;
    i = TER_PLATFORM_CELL;
    minX -= 0.05f;
    maxX += 0.05f;
    minY -= 0.05f;
    maxY += 0.05f;
    minZ -= 0.05f;
    maxZ += 0.05f;

    if (scanPlats) {
        if (minX > CurTerr->camMin.x && maxX < CurTerr->camMax.x &&
            minZ > CurTerr->camMin.z && maxZ < CurTerr->camMax.z) {
            gridPtr = CurTerr->activePlats;
            j = CurTerr->numActivePlats;
        } else {
            gridPtr = &CurTerr->gridIndices[CurTerr->cells[i].start];
            j = CurTerr->cells[i].count;
        }

        for (; j > 0; gridPtr++, j--) {
            item = &CurTerr->items[*gridPtr];
            count = 1;

            if (CurTerr->platforms[item->instId].instFlags != NULL) {
                if (!CurTerr->platforms[item->instId].instFlags->visible) {
                    count = 0;
                }
            }

            if (count) {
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
                    length = ((maxX + minX) * 0.5f - item->pos.x) * ((maxX + minX) * 0.5f - item->pos.x) +
                              (((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale) *
                              (((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale) +
                              ((maxZ + minZ) * 0.5f - item->pos.z) * ((maxZ + minZ) * 0.5f - item->pos.z);

                    if (item->type != TER_ITEM_NONE && length < item->radiusSqr + range) {
                        group = (TerGroup *)item->data;

                        while (group->id >= 0) {
                            poly = (TerPoly *)(group + 1);
                            count = group->numPolys;

                            for (; count > 0; count--, poly++) {
                                if (outPtr < outEnd &&
                                    (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0) &&
                                    (poly->attr.bytes.flags2 & flags2Mask) != TER_POLY_SCAN_MASK) {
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

                                    if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                                        platinrange = 1;
                                        ScaleTerrain[scaleIdx].attr.bytes.surface = poly->attr.bytes.surface;
                                        ScaleTerrain[scaleIdx].attr.bytes.extra = poly->attr.bytes.extra;
                                        ScaleTerrain[scaleIdx].attr.bytes.flags2 = poly->attr.bytes.flags2;
                                        ScaleTerrain[scaleIdx].attr.bytes.flags3 = poly->attr.bytes.flags3;

                                        ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                                        ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                                        ScaleTerrain[scaleIdx].v[0].y = (v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                                        ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                                        ScaleTerrain[scaleIdx].v[1].y = (v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                                        ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                                        ScaleTerrain[scaleIdx].v[2].y = (v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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

                                            length = 1.0f / NuFsqrt(ScaleTerrain[scaleIdx].norm[1].x * ScaleTerrain[scaleIdx].norm[1].x +
                                                                    ScaleTerrain[scaleIdx].norm[1].y * ScaleTerrain[scaleIdx].norm[1].y +
                                                                    ScaleTerrain[scaleIdx].norm[1].z * ScaleTerrain[scaleIdx].norm[1].z);
                                            ScaleTerrain[scaleIdx].norm[1].x *= length;
                                            ScaleTerrain[scaleIdx].norm[1].y *= length;
                                            ScaleTerrain[scaleIdx].norm[1].z *= length;
                                        } else {
                                            ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                        }

                                        v[0].x = ScaleTerrain[scaleIdx].v[2].x - ScaleTerrain[scaleIdx].v[0].x;
                                        v[0].y = ScaleTerrain[scaleIdx].v[2].y - ScaleTerrain[scaleIdx].v[0].y;
                                        v[0].z = ScaleTerrain[scaleIdx].v[2].z - ScaleTerrain[scaleIdx].v[0].z;
                                        v[1].x = ScaleTerrain[scaleIdx].v[1].x - ScaleTerrain[scaleIdx].v[0].x;
                                        v[1].y = ScaleTerrain[scaleIdx].v[1].y - ScaleTerrain[scaleIdx].v[0].y;
                                        v[1].z = ScaleTerrain[scaleIdx].v[1].z - ScaleTerrain[scaleIdx].v[0].z;
                                        ScaleTerrain[scaleIdx].norm[0] = TerCrossProductInline(&v[0], &v[1]);

                                        length = 1.0f / NuFsqrt(ScaleTerrain[scaleIdx].norm[0].x * ScaleTerrain[scaleIdx].norm[0].x +
                                                                ScaleTerrain[scaleIdx].norm[0].y * ScaleTerrain[scaleIdx].norm[0].y +
                                                                ScaleTerrain[scaleIdx].norm[0].z * ScaleTerrain[scaleIdx].norm[0].z);
                                        ScaleTerrain[scaleIdx].norm[0].x *= length;
                                        ScaleTerrain[scaleIdx].norm[0].y *= length;
                                        ScaleTerrain[scaleIdx].norm[0].z *= length;

                                        *outPtr++ = &ScaleTerrain[scaleIdx];
                                        outCount++;
                                        scaleIdx++;
                                    }
                                }
                            }
                            group = (TerGroup *)poly;
                        }

                        if (outCount != 0) {
                            outHdr[0] = outCount;
                            outHdr[1] = *gridPtr;
                            outCount = 0;
                            outHdr = (short *)outPtr;
                            outPtr = (TerPoly **)(outHdr + 2);
                        }
                    }
                } else {
                    if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                        item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
                        item->type != TER_ITEM_NONE) {
                        group = (TerGroup *)item->data;

                        while (group->id >= 0) {
                            poly = (TerPoly *)(group + 1);
                            count = group->numPolys;

                            if (group->minX <= relMaxX && group->maxX > relMinX) {
                                if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                    for (; count > 0; count--, poly++) {
                                        if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                            poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                            poly->minY <= relMaxY && poly->maxY > relMinY &&
                                            outPtr < outEnd &&
                                            (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0) &&
                                            (poly->attr.bytes.flags2 & flags2Mask) != TER_POLY_SCAN_MASK) {
                                            platinrange = 1;
                                            if (TerI->sphereYOffScale == 1.0f) {
                                                *outPtr++ = poly;
                                                outCount++;
                                            } else {
                                                ScaleTerrain[scaleIdx].attr.bytes.surface = poly->attr.bytes.surface;
                                                ScaleTerrain[scaleIdx].attr.bytes.extra = poly->attr.bytes.extra;
                                                ScaleTerrain[scaleIdx].attr.bytes.flags2 = poly->attr.bytes.flags2;
                                                ScaleTerrain[scaleIdx].attr.bytes.flags3 = poly->attr.bytes.flags3;

                                                ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                                ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                                ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                                ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                                ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                                ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                                ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
                                                    ScaleTerrain[scaleIdx].v[3].x = poly->v[3].x;
                                                    ScaleTerrain[scaleIdx].v[3].z = poly->v[3].z;
                                                    ScaleTerrain[scaleIdx].v[3].y = (poly->v[3].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                                    length = 1.0f / NuFsqrt(poly->norm[1].x * poly->norm[1].x +
                                                                            poly->norm[1].y * poly->norm[1].y * TerI->sphereYScaleSqr +
                                                                            poly->norm[1].z * poly->norm[1].z);
                                                    ScaleTerrain[scaleIdx].norm[1].x = poly->norm[1].x * length;
                                                    ScaleTerrain[scaleIdx].norm[1].y = poly->norm[1].y * TerI->sphereYOffScale * length;
                                                    ScaleTerrain[scaleIdx].norm[1].z = poly->norm[1].z * length;
                                                } else {
                                                    ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                                }

                                                length = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                        poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                        poly->norm[0].z * poly->norm[0].z);
                                                ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * length;
                                                ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * length;
                                                ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * length;

                                                *outPtr++ = &ScaleTerrain[scaleIdx];
                                                outCount++;
                                                scaleIdx++;
                                            }
                                        }
                                    }
                                    group = (TerGroup *)poly;
                                } else {
                                    group = (TerGroup *)(poly + count);
                                }
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        }

                        if (outCount != 0) {
                            outHdr[0] = outCount;
                            outHdr[1] = *gridPtr;
                            outCount = 0;
                            outHdr = (short *)outPtr;
                            outPtr = (TerPoly **)(outHdr + 2);
                        }
                    }
                }
            }
        }
    }

    outHdr[0] = 0;
    outHdr[1] = 0;
    minX -= 0.02f;
    minZ -= 0.02f;
    maxX += 0.02f;
    maxZ += 0.02f;
    WallSplCount = 0;

    spline = CurTerr->wallSplines;
    while (spline != NULL) {
        for (i = 0; i < spline->count; i += TER_WALL_GROUP_SIZE) {
            if (spline->pts[i].y != TER_WALL_NO_BOUNDS) {
                if (spline->pts[i + 1].y >= minX &&
                    spline->pts[i].y <= maxX &&
                    spline->pts[i + 3].y >= minZ &&
                    spline->pts[i + 2].y <= maxZ) {
                    count = i + TER_WALL_GROUP_SIZE;
                    if (count > spline->count) {
                        count = spline->count;
                    }
                } else {
                    count = 0;
                }
            } else {
                count = spline->count;
            }

            for (j = i; j < count; j++) {
                if (((spline->pts[j].x >= minX && spline->pts[j + 1].x <= maxX) ||
                     (spline->pts[j + 1].x >= minX && spline->pts[j].x <= maxX)) &&
                    ((spline->pts[j].z >= minZ && spline->pts[j + 1].z <= maxZ) ||
                     (spline->pts[j + 1].z >= minZ && spline->pts[j].z <= maxZ))) {
                    if (WallSplCount < TER_MAX_WALL_SEGMENTS) {
                        WallSplList[WallSplCount++] = spline->pts[j];
                        WallSplList[WallSplCount++] = spline->pts[j + 1];
                    }
                }
            }
        }
        spline = ((TerWallLink *)spline)[-1].next;
    }

    TerrOverRideScan = NULL;
}

/* Copies the hit polygon into TerrPolyInfo and records TerrPoly / TerrPolyObj for polygon hits (our inline helper, guess). */
static inline void StoreTerrPolyInfo(void) {
    switch (TerI->hitType) {
    case TER_HIT_NONE:
    case TER_HIT_SPHERE:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        break;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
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

/* Allocates a free tracking slot in CurTerr->tracks (our inline helper for AllocTerrId, guess). */
static inline TerTrackInfo *AllocTerrIdInline(void) {
    int i;

    if (CurTerr == NULL) {
        return NULL;
    }
    for (i = 0; i < TER_MAX_TRACKS; i++) {
        if (CurTerr->tracks[i].trackId == 0) {
            return &CurTerr->tracks[i];
        }
    }
    return NULL;
}

/* Stores the hit polygon info, rotates and normalizes TerI->hitNorm for edge/vertex/sphere hits,
 * and computes the Y-unscaled world normal in TerI->worldNorm. */
void TerrainImpactNorm(void) {
    StoreTerrPolyInfo();

    switch (TerI->hitType) {
    case TER_HIT_SPHERE:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        terrhitflags |= TER_CONTACT_SPHERE;
        /* fall through */
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
        RotateVec(&TerI->hitNorm, &TerI->hitNorm);
        if (!(TerI->hitType & TER_HIT_OVERLAP)) {
            TerI->hitNorm.x *= TerI->invRadius;
            TerI->hitNorm.y *= TerI->invRadius;
            TerI->hitNorm.z *= TerI->invRadius;
        }
        /* fall through */
    case TER_HIT_FACE:
    case TER_HIT_FACE | TER_HIT_OVERLAP:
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
    case TER_HIT_NONE:
        break;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_SPHERE:
        TerI->hitTime -= TerI->hitTimeBias;
        if (TerI->hitTime < 0.0f) {
            TerI->hitTime = 0.0f;
        }
        ray->x = TerI->move.x * TerI->hitTime;
        ray->y = TerI->move.y * TerI->hitTime;
        ray->z = TerI->move.z * TerI->hitTime;
        break;
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        ray->x = 0.0f;
        ray->y = 0.0f;
        ray->z = 0.0f;
        break;
    }
}

/* Record contact with a moving platform. */
static inline void PlatformConnectInline(char *trackId, NUVEC *move, NUVEC *vel, int platIdx) {
    if (CurTrackInfo != NULL) {
        CurTrackInfo->platformTimer = 4;
        CurTrackInfo->platIdx = platIdx;
        CurTrackInfo->flags |= 1;
    } else {
        CurTrackInfo = AllocTerrIdInline();
        if (CurTrackInfo != NULL) {
            move->y = 0.0f;
            CurTrackInfo->trackId = trackId;
            CurTrackInfo->flags |= 1;
            CurTrackInfo->platIdx = platIdx;
            CurTrackInfo->platformTimer = 4;
            vel->y = 0.0f;
        }
    }
}

/* Resolves a swept-sphere terrain collision in TerI: saves the hit polygon, computes the
 * wall/floor slope threshold, advances position or deflects remaining movement and velocity
 * against wall or floor contacts, and updates CurTrackInfo / TerrWallNorm / platform flags. */
void TerrainImpact(NUVEC *outPos, NUVEC *vel, char *groundFlags) {
    float wallThresh;

    wallThresh = 0.0f;
    StoreTerrPolyInfo();

    if (TerI->hitType != TER_HIT_NONE) {
        if (TerI->hitPoly != NULL) {
            wallThresh = TerI->hitNorm.x * TerI->hitPoly->norm[0].x +
                         TerI->hitNorm.y * TerI->hitPoly->norm[0].y +
                         TerI->hitNorm.z * TerI->hitPoly->norm[0].z;
        } else {
            wallThresh = 0.707f;
        }

        if (TerI->hitItem != -1 && CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
            if ((TerI->hitType & TER_HIT_KIND_MASK) >= TER_HIT_EDGE && wallThresh < 0.95f) {
                wallThresh = 0.98f;
                if ((TerI->hitPoly->attr.bytes.flags3 & 0x7c) == 4) {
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
    case TER_HIT_NONE:
        groundFlags[0] = 0;
        outPos->x = TerI->pos.x + TerI->move.x;
        outPos->y = (TerI->pos.y + TerI->move.y) * TerI->sphereYOffScale - TerI->yOffset * TerI->sphereYOffScale;
        outPos->z = TerI->pos.z + TerI->move.z;
        break;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_SPHERE: {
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
            terrhitflags |= TER_CONTACT_WALL;
            if (TerI->hitItem == -1 || CurTerr->items[TerI->hitItem].type != TER_ITEM_PLATFORM) {
                terrhitflags |= TER_CONTACT_NONPLATFORM_WALL;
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
                CurTrackInfo->trackId = TerI->trackId;
                CurTrackInfo->flags = 0;
                CurTrackInfo->platIdx = 0;
                CurTrackInfo->platformTimer = 0;
            }
            CurTrackInfo->wallTimer = 4;
            CurTrackInfo->wallNorm = TerI->worldNorm;
            TerrWallNorm = TerI->worldNorm;
        } else {
            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);
            terrhitflags |= TER_CONTACT_GROUND;
            groundFlags[0] = 1;
            groundFlags[1] = 1;
            TerI->pos.y += TerI->hitNorm.y * 0.0003f;
            if (TerI->hitItem != -1 && CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
                CurTerr->platforms[CurTerr->items[TerI->hitItem].instId].flag1 = 1;
            }
        }
        break;
    }
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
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
                CurTrackInfo->trackId = TerI->trackId;
                CurTrackInfo->flags = 0;
                CurTrackInfo->platIdx = 0;
                CurTrackInfo->platformTimer = 0;
            }
            CurTrackInfo->wallTimer = 4;
            CurTrackInfo->wallNorm = TerI->worldNorm;
        } else {
            TerI->pos.y += TerI->hitNorm.y * 0.01f;
            TerI->move.y += TerI->hitNorm.y * 0.01f;
            FullDeflectInline(&TerI->move, &TerI->hitNorm);
            FullDeflectInline(vel, &TerI->worldNorm);
        }
        break;
    }

    if (TerI->hitType > TER_HIT_NONE && TerI->hitType < TER_HIT_OVERLAP &&
        TerI->hitItem != -1 &&
        CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM &&
        TerI->worldNorm.y >= wallThresh) {
        PlatformConnectInline(TerI->trackId, &TerI->move, vel, CurTerr->items[TerI->hitItem].instId);
    }
}

/* Resolves a platform-displacement sweep in TerI: saves the hit polygon, advances TerI->pos
 * up to impact, updates groundFlags, and returns 1 if already overlapping or unhandled, else 0. */
int TerrainImpactPlatform(char *groundFlags) {
    StoreTerrPolyInfo();

    switch (TerI->hitType) {
    case TER_HIT_NONE:
        groundFlags[0] = 0;
        TerI->pos.x += TerI->move.x;
        TerI->pos.y += TerI->move.y;
        TerI->pos.z += TerI->move.z;
        return 0;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_SPHERE:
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
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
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
    short *scanPtr;
    short itemIdx;
    short savedHitItem;
    short savedField86;
    unsigned char savedHitType;
    float savedHitTime;

    itemIdx = CurTerr->platforms[platIdx].terrIdx;
    scanPtr = (short *)TerI->platScanStart;
    while (scanPtr[0] > 0) {
        if (scanPtr[1] == itemIdx) {
            scanPtr[0] = -ABS(scanPtr[0]);
        }
        scanPtr += ABS(scanPtr[0]) * 2 + 2;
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

    if (resolve != 0 && TerI->hitType != TER_HIT_NONE) {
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

    scanPtr = (short *)TerI->platScanStart;
    if (TerI->hitType < TER_HIT_OVERLAP || keepMasked == 0) {
        while (scanPtr[0] != 0) {
            if (scanPtr[1] == itemIdx) {
                scanPtr[0] = ABS(scanPtr[0]);
            }
            scanPtr += ABS(scanPtr[0]) * 2 + 2;
        }
    }

    if (TerI->hitType != TER_HIT_NONE) {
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
    int savedSphereter;
    int scaleIdx;
    TerScanSlot *outHdr;
    TerPoly **outPtr;
    int platIdx;
    int outCount;
    int polyCount;

    scaleIdx = 0;
    platIdx = CurTerr->items[TerI->hitItem].instId;
    if (CurTerr->platforms[platIdx].mtx != NULL) {
        if (CurTerr->platforms[platIdx].oldMtx._30 == CurTerr->platforms[platIdx].mtx->_30 &&
            CurTerr->platforms[platIdx].oldMtx._31 == CurTerr->platforms[platIdx].mtx->_31 &&
            CurTerr->platforms[platIdx].oldMtx._32 == CurTerr->platforms[platIdx].mtx->_32) {
            if (!CurTerr->platforms[platIdx].flag0) {
                return 1;
            }
            if (CurTerr->platforms[platIdx].oldMtx._00 == CurTerr->platforms[platIdx].mtx->_00 &&
                CurTerr->platforms[platIdx].oldMtx._01 == CurTerr->platforms[platIdx].mtx->_01 &&
                CurTerr->platforms[platIdx].oldMtx._02 == CurTerr->platforms[platIdx].mtx->_02 &&
                CurTerr->platforms[platIdx].oldMtx._10 == CurTerr->platforms[platIdx].mtx->_10 &&
                CurTerr->platforms[platIdx].oldMtx._11 == CurTerr->platforms[platIdx].mtx->_11 &&
                CurTerr->platforms[platIdx].oldMtx._12 == CurTerr->platforms[platIdx].mtx->_12 &&
                CurTerr->platforms[platIdx].oldMtx._20 == CurTerr->platforms[platIdx].mtx->_20 &&
                CurTerr->platforms[platIdx].oldMtx._21 == CurTerr->platforms[platIdx].mtx->_21 &&
                CurTerr->platforms[platIdx].oldMtx._22 == CurTerr->platforms[platIdx].mtx->_22) {
                return 1;
            }
        }

        ScaleTerrain = ScaleTerrainT2;
        savedSphereter = curSphereter;
        curSphereter = 0;
        oldTerI = TerI;
        TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
        newTerI = TerI;
        /* The aligned vector before v holds the first normal for the four-vector transform. */
        v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(TER_PLATFORM_SCRATCH_BYTES) + sizeof(NUVEC4));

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
        TerI->minMove = oldTerI->minMove;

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
        outPtr = (TerPoly **)&TerI->scanBuf[1];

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
                    if (poly->attr.bytes.extra == 0) {
                        *outPtr = poly;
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
                    if (poly->attr.bytes.extra == 0) {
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

                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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

                        CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                        ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                        ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                        ScaleTerrain[scaleIdx].v[0].y = (v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                        ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                        ScaleTerrain[scaleIdx].v[1].y = (v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                        ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                        ScaleTerrain[scaleIdx].v[2].y = (v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                            ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                        }

                        invLen = 1.0f / NuFsqrt(v[-1].x * v[-1].x +
                                                v[-1].y * v[-1].y * TerI->sphereYScaleSqr +
                                                v[-1].z * v[-1].z);
                        outCount++;
                        ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * invLen;
                        ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * TerI->sphereYOffScale * invLen;
                        ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * invLen;
                        *outPtr = &ScaleTerrain[scaleIdx];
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
                    if (poly->attr.bytes.extra == 0) {
                        float invLen;

                        CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                        ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                        ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                        ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                        ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                        ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                        ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                        ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                            ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                        }

                        invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                poly->norm[0].z * poly->norm[0].z);
                        outCount++;
                        ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                        ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                        ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;
                        *outPtr = &ScaleTerrain[scaleIdx];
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
            outHdr = (TerScanSlot *)outPtr;
        }
        outHdr->hdr.count = 0;
        outHdr->hdr.itemIdx = 0;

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
        if (TerI->hitType > TER_HIT_NONE && TerI->hitType < TER_HIT_OVERLAP) {
            newTerI->startPos.y = TerI->move.y * TerI->hitTime + TerI->pos.y + 0.001f + 0.025f;
        } else {
            newTerI->startPos.y = TER_NO_HEIGHT;
        }

        groundFlags[0] = 0;
        TerI = oldTerI;
        if (newTerI->startPos.y >= TER_NO_HEIGHT) {
            newTerI->startPos.y = newTerI->pos.y;
        } else {
            float dy = newTerI->startPos.y - newTerI->pos.y;

            if (!(dy < -0.008f)) {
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
            TerI->trackId[1] = 1;
            PlatformConnectInline(oldTerI->trackId, &oldTerI->move, vel, CurTerr->items[castnum].instId);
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

    return 1;
}

/* Records the latest platform impact's instance ID, world-space normal, and polygon into
 * PlatImpactId, PlatImpactNorm, and PlatImpactTer when TerI hit a platform. */
void StorePlatImpact(void) {
    NUVEC norm;

    if (TerI->hitType == TER_HIT_NONE || TerI->hitItem == -1 ||
        CurTerr->items[TerI->hitItem].type != TER_ITEM_PLATFORM) {
        return;
    }

    norm = TerI->hitNorm;
    switch (TerI->hitType) {
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_SPHERE:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        RotateVec(&norm, &norm);
        if (!(TerI->hitType & TER_HIT_OVERLAP)) {
            norm.x *= TerI->invRadius;
            norm.y *= TerI->invRadius;
            norm.z *= TerI->invRadius;
        }
        /* fall through */
    case TER_HIT_FACE:
    case TER_HIT_FACE | TER_HIT_OVERLAP:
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
    if (dot > 0.0f) {
        return 1;
    }
    return 0;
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
    TerInfo *sourceInfo;
    short *src;
    short *dst;
    float tmp;
    int platIdx;
    int clear;

    oldTerI = TerI;
    if (!oldTerI->platScanStart) {
        return steps;
    }
    if (!oldTerI->platScanStart->hdr.count) {
        return steps;
    }
    if (!CurTrackInfo) {
        return steps;
    }
    if (!CurTrackInfo->platformTimer) {
        return steps;
    }

    sourceInfo = oldTerI;
    newTerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI = newTerI;

    src = (short *)oldTerI->platScanStart;
    dst = (short *)newTerI->scanBuf;
    while (src[0] > 0) {
        int n;

        n = dst[0] = src[0];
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
    TerI->platPos = sourceInfo->pos;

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

    if (newTerI->hitType == TER_HIT_NONE) {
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

    if (newTerI->hitType != TER_HIT_NONE && newTerI->hitNorm.y >= 0.707f &&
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
        if (TerI->hitType != TER_HIT_NONE && TerI->hitItem >= 0) {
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
                    dot = (dir.w - tmp) / dot;

                    if (dot < 0.8f) {
                        TerI->platPos.x = TerI->platPos.x * dot + TerI->pos.x;
                        TerI->platPos.y = TerI->platPos.y * dot + TerI->pos.y;
                        TerI->platPos.z = TerI->platPos.z * dot + TerI->pos.z;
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
        PlatformConnectInline(oldTerI->trackId, &oldTerI->move, vel, CurTerr->items[newTerI->hitItem].instId);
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

        if (idx != -1 && curPickInst < TER_PICKUP_IDS) {
            CurTerr->items[curPickInst + TER_MAX_ITEMS] = PickupTerr->items[idx];
            CurTerr->items[curPickInst + TER_MAX_ITEMS].pos = *(NUVEC *)&mtx->_30;
            curPickInst++;
        }
        return -1;
    }

    if (CurTerr->numGridEntries >= TER_MAX_GRID_ENTRIES) {
        return -1;
    }
    if (CurTerr->numTerr >= TER_MAX_ITEMS) {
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
    if (CurTerr->numDelPlats >= TER_MAX_TEMP_PLATFORMS) {
        return -1;
    }

    platIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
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
    CurTerr->platforms[platIdx].bounceForce = 0.0f;
    CurTerr->platforms[platIdx].bounceOffset = 0.0f;
    CurTerr->platforms[platIdx].bounceVelocity = 0.0f;
    CurTerr->platforms[platIdx].bounceDamping = 0.0f;
    CurTerr->platforms[platIdx].bounceSpring = 0.0f;
    CurTerr->platforms[platIdx].flag1 = 0;

    if (CurTerr->numActivePlats < TER_MAX_ACTIVE_PLATFORMS) {
        CurTerr->activePlats[CurTerr->numActivePlats++] = CurTerr->numTerr;
    }

    CurTerr->numTerr++;
    CurTerr->cells[TER_PLATFORM_CELL].count++;
    CurTerr->numDelPlats++;
    CurTerr->delPlatIds[CurTerr->numDelPlats - 1] = platIdx;
    return platIdx;
}

/* Finds the tracking slot in CurTerr->tracks matching id (our inline helper for ScanTerrId, guess). */
static inline TerTrackInfo *ScanTerrIdInline(void *id) {
    int i;

    if (CurTerr == NULL) {
        return NULL;
    }
    for (i = 0; i < TER_MAX_TRACKS; i++) {
        if (CurTerr->tracks[i].trackId == id) {
            return &CurTerr->tracks[i];
        }
    }
    return NULL;
}

/* Runs swept-sphere terrain collision for an object at pos moving by vel with sphere radius,
 * scanning nearby terrain and resolving up to 4 iterative impacts (float/int parameter order is a guess). */
void NewTerrain(NUVEC *pos, NUVEC *vel, float minMove, float radius, unsigned char *groundFlags, int field32, int flags2Mask) {
    int steps;

    if (CurTerr == NULL) {
        return;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;
    PlatCrush = 0;
    terrhitflags = 0;
    CurTrackInfo = ScanTerrIdInline(groundFlags);
    TerrOverRideScan = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->radiusSqr = radius * radius;
    TerI->invRadius = 1.0f / radius;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->sphereYOffScale = 1.0f;
    TerI->yOffset = radius;
    TerI->pos.x = pos->x;
    TerI->pos.y = pos->y + radius;
    TerI->pos.z = pos->z;
    TerI->move = *vel;
    TerI->minMove = minMove;
    TerI->field32 = field32;
    TerI->trackId = (char *)groundFlags;
    TerI->scanMode = TER_SCAN_RANGE;
    TerI->hitTimeBias = 0.01f;
    TerI->planeBias = 0.00001f;

    ScanTerrain(1, 0, flags2Mask);

    if (groundFlags[1] != 0 &&
        NuFabs(vel->x) < minMove &&
        NuFabs(vel->y) < minMove &&
        NuFabs(vel->z) < minMove &&
        platinrange == 0) {
        NuScratchRelease();
        TerrShapeAdjCnt = 0;
        return;
    }

    groundFlags[0] = 0;
    groundFlags[1] = 0;
    steps = 4;
    do {
        int doImpact;

        steps--;
        DerotateMovementVector();
        HitTerrain();
        StorePlatImpact();

        if (TerI->hitType > TER_HIT_OVERLAP &&
            TerI->hitItem != -1 &&
            CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
            doImpact = TerrainPlatformEmbedded(vel);
        } else {
            doImpact = 1;
        }

        if (doImpact) {
            TerrainImpactNorm();
            if (TerI->hitType != TER_HIT_NONE) {
                ShadNorm = TerI->worldNorm;
            }
            TerrainImpact(pos, vel, (char *)groundFlags);
        }
    } while (TerI->hitType != TER_HIT_NONE && steps > 0);

    if (TerI->hitType != TER_HIT_NONE) {
        pos->x = TerI->pos.x;
        pos->y = TerI->pos.y - TerI->yOffset;
        pos->z = TerI->pos.z;
    }

    NuScratchRelease();
    TerrShapeAdjCnt = 0;
}

/* Clamps TerrShape->offset in the XZ frame defined by dir to [-size, size] along dir and
 * [-0.2*size, 0.2*size] perpendicular to dir, adjusting pos by the clamped difference. */
void TerrainSideClamp(NUVEC *dir, NUVEC *pos) {
    float along;
    float perp;

    along = TerrShape->offset.x * dir->x + TerrShape->offset.z * dir->z;
    perp = TerrShape->offset.x * dir->z - TerrShape->offset.z * dir->x;

    if (along > TerrShape->size) {
        along = TerrShape->size;
    }
    if (along < -TerrShape->size) {
        along = -TerrShape->size;
    }
    if (perp > TerrShape->size * 0.2f) {
        perp = TerrShape->size * 0.2f;
    }
    if (perp < -TerrShape->size * 0.2f) {
        perp = -TerrShape->size * 0.2f;
    }

    pos->x -= (along * dir->x + perp * dir->z) - TerrShape->offset.x;
    pos->z -= (along * dir->z - perp * dir->x) - TerrShape->offset.z;
    TerrShape->offset.x = along * dir->x + perp * dir->z;
    TerrShape->offset.z = along * dir->z - perp * dir->x;
}

/* Attempts a lateral sidestep using TerrShape when TerI hits a wall, edge, or vertex,
 * sweeping horizontally until clear or TerrShapeAdjCnt expires, updating TerrShape->offset
 * and clamping with TerrainSideClamp; returns 0 if stepped or 1 if skipped (guess). */
int TerrShapeSideStep(NUVEC *pos, NUVEC *vel, char *flags) {
    NUVEC dir;
    NUVEC tmp;
    char groundFlags[2];
    int mode;

    switch (TerI->hitType) {
    case TER_HIT_NONE:
        return 1;
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
        if (TerI->worldNorm.y < 0.5f) {
            mode = 0;
        } else {
            mode = 1;
        }
        break;
    default:
        if (TerI->worldNorm.y >= 0.707f || TerI->worldNorm.y < -0.8f) {
            return 1;
        }
        mode = 0;
        break;
    }

    dir.x = COS16(TerrShape->ang);
    dir.y = 0.0f;
    dir.z = -SIN16(TerrShape->ang);

    TerI->startPos.x = TerI->pos.x;
    TerI->startPos.y = TerI->pos.y;
    TerI->startPos.z = TerI->pos.z;
    TerI->startMove.x = TerI->move.x;
    TerI->startMove.y = TerI->move.y;
    TerI->startMove.z = TerI->move.z;
    TerI->move.y = 0.0f;

    if (mode == 1) {
        TerI->move.x = TerI->hitNorm.x * TerrShape->size * 0.15f;
        TerI->move.z = TerI->hitNorm.z * TerrShape->size * 0.15f;
        TerrShape->offset.x += TerI->hitNorm.x * TerrShape->size * 0.05f;
        TerrShape->offset.z += TerI->hitNorm.z * TerrShape->size * 0.05f;
    } else {
        float side;

        side = dir.x * TerI->worldNorm.x + dir.z * TerI->worldNorm.z;
        if (side == 0.0f) {
            side = (TerrShape->offset.x * dir.x + TerrShape->offset.z * dir.z) / TerrShape->size;
            if (side == 0.0f) {
                return 1;
            }
        }

        if (side < 0.0f) {
            side = -NuFsqrt(-side);
        } else {
            side = NuFsqrt(side);
        }

        TerI->move.x = side * dir.x * TerrShape->size + TerrShape->offset.x;
        TerI->move.z = side * dir.z * TerrShape->size + TerrShape->offset.z;
    }

    do {
        DerotateMovementVector();
        HitTerrain();
        TerrainImpactNorm();
        TerrainImpact(&tmp, &tmp, groundFlags);
        TerrShapeAdjCnt--;
    } while (TerrShapeAdjCnt > 0 && TerI->hitType != TER_HIT_NONE);

    if (TerI->hitType == TER_HIT_NONE) {
        TerI->pos.x += TerI->move.x;
        TerI->pos.y += TerI->move.y;
        TerI->pos.z += TerI->move.z;
    }

    TerrShape->offset.x += TerI->startPos.x - TerI->pos.x;
    TerrShape->offset.z += TerI->startPos.z - TerI->pos.z;
    TerI->hitType = TER_HIT_FACE;
    TerI->move.x = TerI->startMove.x;
    TerI->move.y = TerI->startMove.y;
    TerI->move.z = TerI->startMove.z;
    TerrainSideClamp(&dir, &TerI->pos);
    return 0;
}

/* Finds the corner of an oriented cube (rotated from oldMtx to mtx) that moved forward along
 * norm with the minimum projection onto norm, and writes its scaled world position into outPos (guess). */
void CubeImpact(NUMTX *mtx, NUMTX *oldMtx, NUVEC *norm, NUVEC *outPos, float scale) {
    NUVEC corners[8] = {
        {  -1.0f,  -1.0f,  -1.0f },
        {   1.0f,  -1.0f,  -1.0f },
        {   1.0f,   1.0f,  -1.0f },
        {  -1.0f,   1.0f,  -1.0f },
        {  -1.0f,  -1.0f,   1.0f },
        {   1.0f,  -1.0f,   1.0f },
        {   1.0f,   1.0f,   1.0f },
        {  -1.0f,   1.0f,   1.0f }
    };
    NUVEC4 cur[8];
    NUVEC4 prev;
    float minDot;
    int bestIdx;
    int i;

    minDot = 10000.0f;
    bestIdx = 0;

    for (i = 0; i < 8; i++) {
        float curDot;
        float prevDot;

        cur[i].x = corners[i].x;
        cur[i].y = corners[i].y;
        cur[i].z = corners[i].z;
        cur[i].w = 0.0f;
        NuVec4MtxTransformVU0(&prev, &cur[i], oldMtx);
        NuVec4MtxTransformVU0(&cur[i], &cur[i], mtx);

        curDot = cur[i].x * norm->x + cur[i].y * norm->y + cur[i].z * norm->z;
        prevDot = prev.x * norm->x + prev.y * norm->y + prev.z * norm->z;
        if (prevDot < curDot && curDot < minDot) {
            bestIdx = i;
            minDot = curDot;
        }
    }

    outPos->x = mtx->_30 + cur[bestIdx].x * scale;
    outPos->y = mtx->_31 + cur[bestIdx].y * scale;
    outPos->z = mtx->_32 + cur[bestIdx].z * scale;
}

/* Deflects a forward step rotated by angle along the tracked wall normal when the object
 * recently hit a wall, adds a wall push-out to vel, and scales upward vel->y by yScale (float/int parameter order is a guess). */
void TerrainWallSideSlide(NUVEC *vel, char *groundFlags, int angle, float speed, float yScale) {
    NUVEC tmp;

    if (CurTerr == NULL) {
        return;
    }

    CurTrackInfo = ScanTerrIdInline(groundFlags);
    if (CurTrackInfo == NULL || CurTrackInfo->wallTimer == 0) {
        return;
    }

    if (speed != 0.0f) {
        tmp.x = 0.0f;
        tmp.y = 0.0f;
        tmp.z = speed;
        NuVecRotateY(&tmp, &tmp, angle);
        FullDeflectInline(&tmp, &CurTrackInfo->wallNorm);
        tmp.x += CurTrackInfo->wallNorm.x * speed * 0.4f;
        tmp.z += CurTrackInfo->wallNorm.z * speed * 0.4f;
        vel->x += tmp.x;
        vel->z += tmp.z;
    }

    if (vel->y > 0.0f) {
        vel->y *= yScale;
    }
}

/* Runs swept-ellipsoid (Y-scaled sphere) terrain collision for an object at pos moving by
 * vel with radius and vertical scale yScale, handling platform tracking, sidestepping, and
 * an optional downward floor-snap probe (float/int parameter order and snapDown/field32 roles are a guess). */
void NewTerrainScaleY(NUVEC *pos, NUVEC *vel, unsigned char *groundFlags, int field32,
                      float minMove, float radius, float yScale, int snapDown, int flags) {
    int steps;

    if (CurTerr == NULL) {
        return;
    }

    /* The first TerrPoly clear is conditional even though the reset below also clears it. */
    if (PadRecPtr() >= 1329) {
        TerrPoly = NULL;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;
    PlatCrush = 0;
    terrhitflags = 0;
    CurTrackInfo = ScanTerrIdInline(groundFlags);
    TerrOverRideScan = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYScaleSqr = yScale * yScale;
    TerI->radiusSqr = radius * radius;
    TerI->sphereYOffScale = yScale;
    TerI->yOffset = radius;
    TerI->sphereYScale = 1.0f / yScale;
    TerI->invRadius = 1.0f / radius;
    TerI->invSphereYScaleSqr = TerI->sphereYScale * TerI->sphereYScale;
    TerI->field32 = field32;
    TerI->trackId = (char *)groundFlags;
    TerI->startPos.x = TerI->pos.x = pos->x;
    TerI->startPos.y = TerI->pos.y = pos->y + radius * yScale;
    TerI->startPos.z = TerI->pos.z = pos->z;
    TerI->startMove.x = TerI->move.x = vel->x;
    TerI->startMove.y = TerI->move.y = vel->y;
    TerI->startMove.z = TerI->move.z = vel->z;
    TerI->minMove = minMove;
    TerI->scanMode = TER_SCAN_RANGE;
    TerI->hitTimeBias = 0.005f;
    TerI->planeBias = 0.000005f;

    ScanTerrain(1, 0, flags ? TER_POLY_SCAN_MASK : 0);

    if (groundFlags[1] != 0 &&
        NuFabs(vel->x) < minMove &&
        NuFabs(vel->y) < minMove &&
        NuFabs(vel->z) < minMove &&
        platinrange == 0) {
        NuScratchRelease();
        terrhitflags |= TER_CONTACT_GROUND;
        TerrShapeAdjCnt = 0;
        ShadNorm.x = 0.0f;
        ShadNorm.y = 1.0f;
        ShadNorm.z = 0.0f;
        return;
    }

    TerI->pos.y *= TerI->sphereYScale;
    TerI->move.y *= TerI->sphereYScale;
    groundFlags[0] = 0;
    groundFlags[1] = 0;

    /* Both recording paths use five steps. The comparison survives in the executable. */
    if (PadRecPtr() >= 895) {
        steps = PlatformChecks(5, vel);
    } else {
        steps = PlatformChecks(5, vel);
    }

    do {
        int doImpact;

        DerotateMovementVector();
        HitTerrain();
        StorePlatImpact();

        if (TerI->hitType > TER_HIT_OVERLAP &&
            TerI->hitItem != -1 &&
            CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
            steps--;
            doImpact = TerrainPlatformEmbedded(vel);
        } else {
            doImpact = 1;
        }

        if (doImpact) {
            steps--;
            TerrainImpactNorm();
            if (TerI->hitType != TER_HIT_NONE && TerI->hitItem >= 0) {
                float wallThresh;

                ShadNorm = TerI->worldNorm;
                if (TerI->hitPoly != NULL) {
                    wallThresh = TerI->hitNorm.x * TerI->hitPoly->norm[0].x +
                                 TerI->hitNorm.y * TerI->hitPoly->norm[0].y +
                                 TerI->hitNorm.z * TerI->hitPoly->norm[0].z;
                } else {
                    wallThresh = 0.707f;
                }

                if (CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
                    if ((TerI->hitType & TER_HIT_KIND_MASK) >= TER_HIT_EDGE && wallThresh < 0.95f) {
                        wallThresh = 0.98f;
                        if ((TerI->hitPoly->attr.bytes.flags3 & 0x7c) == 4) {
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

                if (TerI->worldNorm.y >= wallThresh &&
                    CurTerr->items[TerI->hitItem].type == TER_ITEM_PLATFORM) {
                    CurTerr->platforms[CurTerr->items[TerI->hitItem].instId].flag1 = 1;
                }
            }

            if (TerrShapeAdjCnt != 0) {
                if (TerrShapeSideStep(pos, vel, (char *)groundFlags) != 0) {
                    TerrainImpact(pos, vel, (char *)groundFlags);
                }
            } else {
                TerrainImpact(pos, vel, (char *)groundFlags);
            }
        }
    } while (TerI->hitType != TER_HIT_NONE &&
             steps > 0 &&
             TerI->hitNorm.x * TerI->hitNorm.x +
             TerI->hitNorm.y * TerI->hitNorm.y +
             TerI->hitNorm.z * TerI->hitNorm.z <= 1.5f);

    if (TerI->hitType != TER_HIT_NONE) {
        pos->x = TerI->pos.x;
        pos->y = TerI->pos.y * TerI->sphereYOffScale - TerI->yOffset * TerI->sphereYOffScale;
        pos->z = TerI->pos.z;
    } else if (steps >= 4 && groundFlags[0] == 0 && groundFlags[1] == 0 && snapDown != 0) {
        TerI->pos.x = pos->x;
        TerI->pos.y = pos->y * TerI->sphereYScale + TerI->yOffset + 0.003f;
        TerI->pos.z = pos->z;
        TerI->move.x = 0.0f;
        TerI->move.y = -0.007f;
        TerI->move.z = 0.0f;
        DerotateMovementVector();
        HitTerrain();

        if (TerI->hitType != TER_HIT_NONE) {
            TerrainImpactNorm();
            ShadNorm = TerI->worldNorm;
            TerI->startMove.x = vel->x;
            TerI->startMove.y = vel->y;
            TerI->startMove.z = vel->z;
            TerrainImpact(pos, vel, (char *)groundFlags);
            pos->x = TerI->pos.x;
            pos->y = TerI->pos.y * TerI->sphereYOffScale - TerI->yOffset * TerI->sphereYOffScale;
            pos->z = TerI->pos.z;
            vel->x = TerI->startMove.x;
            vel->y = TerI->startMove.y;
            vel->z = TerI->startMove.z;
        }
    }

    NuScratchRelease();
    TerrShapeAdjCnt = 0;
}

/* Casts a sphere of radius along ray from start against static terrain and platforms,
 * shortening ray to the hit point, recording ShadNorm on impact, and returning TerI->hitType. */
int NewRayCast(NUVEC *start, NUVEC *ray, float radius, int flags) {
    if (CurTerr == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerrOverRideScan = NULL;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = 0.01f;
    TerI->planeBias = 0.00001f;

    if (flags != 0) {
        flags = TER_POLY_SCAN_MASK;
    } else {
        flags = 0;
    }
    ScanTerrain(1, 0, flags);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Writes the world-space endpoints of the hit polygon edge into v0 and v1 when the last
 * collision in TerI was an edge hit. */
void TerrainPolyEdge(NUVEC *v0, NUVEC *v1) {
    if ((TerI->hitType & TER_HIT_KIND_MASK) == TER_HIT_EDGE) {
        switch (TerI->hitEdge) {
        case TER_EDGE_01:
            v0->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[0].x;
            v0->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[0].y;
            v0->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[0].z;
            v1->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[1].x;
            v1->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[1].y;
            v1->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[1].z;
            break;
        case TER_EDGE_12:
            v0->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[1].x;
            v0->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[1].y;
            v0->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[1].z;
            v1->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[2].x;
            v1->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[2].y;
            v1->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[2].z;
            break;
        case TER_EDGE_20:
            v0->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[2].x;
            v0->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[2].y;
            v0->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[2].z;
            v1->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[0].x;
            v1->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[0].y;
            v1->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[0].z;
            break;
        case TER_EDGE_13:
            v0->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[1].x;
            v0->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[1].y;
            v0->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[1].z;
            v1->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[3].x;
            v1->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[3].y;
            v1->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[3].z;
            break;
        case TER_EDGE_32:
            v0->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[3].x;
            v0->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[3].y;
            v0->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[3].z;
            v1->x = CurTerr->items[TerI->hitItem].pos.x + TerI->hitPoly->v[2].x;
            v1->y = CurTerr->items[TerI->hitItem].pos.y + TerI->hitPoly->v[2].y;
            v1->z = CurTerr->items[TerI->hitItem].pos.z + TerI->hitPoly->v[2].z;
            break;
        }
    }
}

/* Casts a sphere of radius along ray from start against static terrain filtered by extra mask
 * (excluding platforms), shortening ray and recording ShadNorm on impact (float/int parameter order is a guess). */
int NewRayCastMask(NUVEC *start, NUVEC *ray, float radius, int mask, int flags) {
    if (CurTerr == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerrOverRideScan = NULL;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = 0.01f;
    TerI->planeBias = 0.00001f;

    if (flags != 0) {
        flags = TER_POLY_SCAN_MASK;
    } else {
        flags = 0;
    }
    ScanTerrain(0, mask, flags);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Casts a sphere of radius along ray from start with caller-specified platform scanning and
 * hitTimeBias/planeBias tolerances, shortening ray and recording ShadNorm on impact (float/int parameter order is a guess). */
int NewRayCastSet(NUVEC *start, NUVEC *ray, float radius, int scanPlats, int flags,
                  float hitTimeBias, float planeBias) {
    if (CurTerr == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerrOverRideScan = NULL;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = hitTimeBias;
    TerI->planeBias = planeBias;

    if (flags != 0) {
        flags = TER_POLY_SCAN_MASK;
    } else {
        flags = 0;
    }
    ScanTerrain(scanPlats, 0, flags);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Casts a sphere of radius along ray from start with caller-specified platform scanning,
 * polygon extra mask, and hitTimeBias/planeBias tolerances (float/int parameter order is a guess). */
int NewRayCastSetMask(NUVEC *start, NUVEC *ray, float radius, int scanPlats, int mask,
                      int flags, float hitTimeBias, float planeBias) {
    if (CurTerr == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = hitTimeBias;
    TerI->planeBias = planeBias;

    if (flags != 0) {
        flags = TER_POLY_SCAN_MASK;
    } else {
        flags = 0;
    }
    ScanTerrain(scanPlats, mask, flags);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Duplicates an existing platform instance matching instId into a free platform slot
 * bound to mtx, copying its terrain item and flag0, and returns the new platform index or -1. */
int NewPlatInst(NUMTX *mtx, int instId) {
    int i;
    int platIdx;
    int srcIdx;

    if (CurTerr->numGridEntries >= TER_MAX_GRID_ENTRIES || CurTerr->numTerr >= TER_MAX_ITEMS || mtx == NULL) {
        return -1;
    }

    platIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx == NULL) {
            platIdx = i;
            break;
        }
    }
    if (platIdx == -1) {
        return -1;
    }

    srcIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx != NULL && CurTerr->platforms[i].instId == instId) {
            srcIdx = i;
            break;
        }
    }
    if (srcIdx == -1) {
        return -1;
    }

    CurTerr->items[CurTerr->numTerr] = CurTerr->items[CurTerr->platforms[srcIdx].terrIdx];
    CurTerr->items[CurTerr->numTerr].instId = platIdx;
    CurTerr->items[CurTerr->numTerr].type = TER_ITEM_PLATFORM;
    CurTerr->platforms[platIdx].terrIdx = CurTerr->numTerr;
    CurTerr->platforms[platIdx].instId = instId;
    CurTerr->platforms[platIdx].mtx = mtx;
    CurTerr->platforms[platIdx].instFlags = NULL;
    CurTerr->platforms[platIdx].flag0 = CurTerr->platforms[srcIdx].flag0;
    CurTerr->gridIndices[CurTerr->numGridEntries++] = CurTerr->numTerr;
    CurTerr->platforms[platIdx].bounceForce = 0.0f;
    CurTerr->platforms[platIdx].bounceOffset = 0.0f;
    CurTerr->platforms[platIdx].bounceVelocity = 0.0f;
    CurTerr->platforms[platIdx].bounceDamping = 0.0f;
    CurTerr->platforms[platIdx].bounceSpring = 0.0f;
    CurTerr->numTerr++;
    CurTerr->cells[TER_PLATFORM_CELL].count++;

    return platIdx;
}

/* Instantiates a pickup terrain entry by pickupId into a free platform slot bound to mtx,
 * initializing its position from mtx and bounce state, and returns the platform index or -1. */
int NewPlatPickupInst(NUMTX *mtx, int pickupId) {
    TerItem *item;
    int i;
    int platIdx;

    if (CurTerr == NULL || CurTerr->numGridEntries >= TER_MAX_GRID_ENTRIES || CurTerr->numTerr >= TER_MAX_ITEMS ||
        mtx == NULL || PickupTerr->idMap[pickupId] == -1) {
        return -1;
    }

    platIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx == NULL) {
            platIdx = i;
            break;
        }
    }
    if (platIdx == -1) {
        return -1;
    }

    item = &CurTerr->items[CurTerr->numTerr];
    *item = PickupTerr->items[PickupTerr->idMap[pickupId]];
    item->instId = platIdx;
    item->type = TER_ITEM_PLATFORM;
    CurTerr->platforms[platIdx].mtx = mtx;
    CurTerr->platforms[platIdx].flag0 = 0;
    CurTerr->platforms[platIdx].instFlags = NULL;
    item->pos.x = mtx->_30;
    item->pos.y = mtx->_31;
    item->pos.z = mtx->_32;
    CurTerr->platforms[platIdx].terrIdx = CurTerr->numTerr;
    CurTerr->platforms[platIdx].instId = 0;
    CurTerr->gridIndices[CurTerr->numGridEntries++] = CurTerr->numTerr;
    CurTerr->platforms[platIdx].bounceForce = 0.0f;
    CurTerr->platforms[platIdx].bounceOffset = 0.0f;
    CurTerr->platforms[platIdx].bounceVelocity = 0.0f;
    CurTerr->platforms[platIdx].bounceDamping = 0.0f;
    CurTerr->platforms[platIdx].bounceSpring = 0.0f;
    CurTerr->platforms[platIdx].flag1 = 0;
    CurTerr->numTerr++;
    CurTerr->cells[TER_PLATFORM_CELL].count++;

    return platIdx;
}

/* Removes a platform instance by index, compacting CurTerr->items and the platform grid list
 * by moving the last terrain item into its slot; returns 1 if removed or 0 if invalid/inactive. */
int DeletePlatinst(int id) {
    int i;
    int gridIdx;

    if (id < 0 || id >= TER_MAX_PLATFORMS || CurTerr->platforms[id].mtx == NULL) {
        return 0;
    }

    CurTerr->numTerr--;
    CurTerr->numGridEntries--;
    CurTerr->platforms[CurTerr->items[CurTerr->numTerr].instId].terrIdx =
        CurTerr->platforms[id].terrIdx;
    CurTerr->items[CurTerr->platforms[id].terrIdx] = CurTerr->items[CurTerr->numTerr];
    CurTerr->items[CurTerr->numTerr].type = TER_ITEM_NONE;
    CurTerr->platforms[id].mtx = NULL;

    for (i = 0, gridIdx = CurTerr->cells[TER_PLATFORM_CELL].start; i < CurTerr->cells[TER_PLATFORM_CELL].count; i++, gridIdx++) {
        if (CurTerr->gridIndices[gridIdx] == CurTerr->numTerr) {
            CurTerr->gridIndices[gridIdx] = CurTerr->gridIndices[CurTerr->numGridEntries];
            break;
        }
    }

    CurTerr->cells[TER_PLATFORM_CELL].count--;
    return 1;
}

/* Scans static terrain, platforms (when scanPlats is set), and wall splines overlapping the
 * swept box from pos along move padded by radius into TempScanStack, advancing TempStackPtr and
 * returning NULL if the first polygon slot exceeds the start limit (parameter order is a guess). */
TerScanSlot *NewScanHandelFull(NUVEC *pos, NUVEC *move, float radius, int scanPlats, int mask) {
    NUVEC4 *v;
    TerPoly **outEnd;
    short *outHdr;
    TerPoly **outPtr;
    TerScanSlot *start;
    int *wallPtr;
    float range;
    float length;
    float maxX;
    float minX;
    float maxY;
    float minY;
    float maxZ;
    float minZ;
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
    int count;
    short *gridPtr;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;
    TerWallSpline *spline;

    ScaleTerrain = ScaleTerrainT1;
    scaleIdx = 0;
    start = TempStackPtr;
    outHdr = (short *)start;
    outPtr = (TerPoly **)(outHdr + 2);
    outEnd = (TerPoly **)(start + TER_SCAN_LIMIT);
    if ((unsigned int)outPtr > TER_SCAN_LAST_START) {
        return NULL;
    }
    if ((unsigned int)outEnd > TER_SCAN_END) {
        outEnd = (TerPoly **)TER_SCAN_END;
    }

    outCount = 0;
    /* The aligned vector before v holds the first normal for the four-vector transform. */
    v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(TER_PLATFORM_SCRATCH_BYTES) + sizeof(NUVEC4));
    platinrange = 0;

    if (move->x > 0.0f) {
        minX = pos->x - 0.02f - radius;
        maxX = pos->x + move->x + 0.02f + radius;
    } else {
        maxX = pos->x + 0.02f + radius;
        minX = pos->x + move->x - 0.02f - radius;
    }

    if (move->y > 0.0f) {
        minY = pos->y - 0.02f - radius;
        maxY = pos->y + move->y + 0.02f + radius;
    } else {
        maxY = pos->y + 0.02f + radius;
        minY = pos->y + move->y - 0.02f - radius;
    }

    if (move->z > 0.0f) {
        minZ = pos->z - 0.02f - radius;
        maxZ = pos->z + move->z + 0.02f + radius;
    } else {
        maxZ = pos->z + 0.02f + radius;
        minZ = pos->z + move->z - 0.02f - radius;
    }

    range = (minX - maxX) * (minX - maxX) +
            (minY - maxY) * (minY - maxY) +
            (minZ - maxZ) * (minZ - maxZ);
    range += 1.02f;

    for (i = 0; i < CurTerr->numCells; i++) {
        if (CurTerr->cells[i].minX <= maxX &&
            CurTerr->cells[i].minZ <= maxZ &&
            CurTerr->cells[i].maxX >= minX &&
            CurTerr->cells[i].maxZ >= minZ) {
            gridPtr = &CurTerr->gridIndices[CurTerr->cells[i].start];
            for (j = 0; j < CurTerr->cells[i].count; j++, gridPtr++) {
                item = &CurTerr->items[*gridPtr];

                if (item->min.x <= maxX && item->min.y <= maxY && item->min.z <= maxZ &&
                    item->max.x >= minX && item->max.y > minY && item->max.z > minZ &&
                    item->type != TER_ITEM_NONE) {
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX - item->pos.x;
                    relMaxY = maxY - item->pos.y;
                    relMinY = minY - item->pos.y;
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ - item->pos.z;
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        count = group->numPolys;

                        if (group->minX <= relMaxX && group->maxX > relMinX) {
                            if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                for (; count > 0; count--, poly++) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        poly->minY <= relMaxY && poly->maxY > relMinY &&
                                        outPtr < outEnd &&
                                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                        *outPtr = poly;
                                        outCount++;
                                        outPtr++;
                                    }
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        } else {
                            group = (TerGroup *)(poly + count);
                        }
                    }

                    if (outCount != 0) {
                        outHdr[0] = outCount;
                        outHdr[1] = *gridPtr;
                        outCount = 0;
                        outHdr = (short *)outPtr;
                        outPtr = (TerPoly **)(outHdr + 2);
                    }
                }
            }
        }
    }

    TerI->platScanStart = (TerScanSlot *)outHdr;
    i = TER_PLATFORM_CELL;
    minX -= 0.05f;
    maxX += 0.05f;
    minY -= 0.05f;
    maxY += 0.05f;
    minZ -= 0.05f;
    maxZ += 0.05f;

    if (scanPlats) {
        gridPtr = &CurTerr->gridIndices[CurTerr->cells[i].start];
        for (j = 0; j < CurTerr->cells[i].count; j++, gridPtr++) {
            item = &CurTerr->items[*gridPtr];

            if (CurTerr->platforms[item->instId].mtx != NULL) {
                if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                    relMinX = minX - item->pos.x;
                    relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
                } else {
                    relMaxX = maxX - item->pos.x;
                    relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
                }
                if (CurTerr->platforms[item->instId].mtx->_31 > CurTerr->platforms[item->instId].oldMtx._31) {
                    relMinY = minY - item->pos.y;
                    relMaxY = maxY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
                } else {
                    relMaxY = maxY - item->pos.y;
                    relMinY = minY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
                }
                if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                    relMinZ = minZ - item->pos.z;
                    relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
                } else {
                    relMaxZ = maxZ - item->pos.z;
                    relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
                }
            } else {
                relMaxX = maxX - item->pos.x;
                relMinX = minX - item->pos.x;
                relMaxY = maxY - item->pos.y;
                relMinY = minY - item->pos.y;
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ - item->pos.z;
            }

            if (!CurTerr->platforms[item->instId].flag0) {
                if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                    item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
                    item->type != TER_ITEM_NONE) {
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        count = group->numPolys;

                        if (group->minX <= relMaxX && group->maxX > relMinX) {
                            if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                                for (; count > 0; count--, poly++) {
                                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                        poly->minY <= relMaxY && poly->maxY > relMinY) {
                                        platinrange = 1;
                                        if (outPtr < outEnd &&
                                            (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                            *outPtr = poly;
                                            outCount++;
                                            outPtr++;
                                        }
                                    }
                                }
                                group = (TerGroup *)poly;
                            } else {
                                group = (TerGroup *)(poly + count);
                            }
                        } else {
                            group = (TerGroup *)(poly + count);
                        }
                    }
                }
            } else {
                length = ((maxX + minX) * 0.5f - item->pos.x) * ((maxX + minX) * 0.5f - item->pos.x) +
                         (((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale) *
                         (((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale) +
                         ((maxZ + minZ) * 0.5f - item->pos.z) * ((maxZ + minZ) * 0.5f - item->pos.z);

                if (item->type != TER_ITEM_NONE && length < item->radiusSqr + range) {
                    group = (TerGroup *)item->data;

                    while (group->id >= 0) {
                        poly = (TerPoly *)(group + 1);
                        count = group->numPolys;

                        for (; count > 0; count--, poly++) {
                            platinrange = 1;
                            if (outPtr < outEnd &&
                                (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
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

                                if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                                    CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                                    ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                                    ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                                    ScaleTerrain[scaleIdx].v[0].y = v[0].y;

                                    ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                                    ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                                    ScaleTerrain[scaleIdx].v[1].y = v[1].y;

                                    ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                                    ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                                    ScaleTerrain[scaleIdx].v[2].y = v[2].y;

                                    if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
                                        ScaleTerrain[scaleIdx].v[3].x = v[3].x;
                                        ScaleTerrain[scaleIdx].v[3].z = v[3].z;
                                        ScaleTerrain[scaleIdx].v[3].y = v[3].y;

                                        length = 1.0f / NuFsqrt(v[4].x * v[4].x + v[4].y * v[4].y + v[4].z * v[4].z);
                                        ScaleTerrain[scaleIdx].norm[1].x = v[4].x * length;
                                        ScaleTerrain[scaleIdx].norm[1].y = v[4].y * length;
                                        ScaleTerrain[scaleIdx].norm[1].z = v[4].z * length;
                                    } else {
                                        ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                    }

                                    length = 1.0f / NuFsqrt(v[-1].x * v[-1].x + v[-1].y * v[-1].y + v[-1].z * v[-1].z);
                                    ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * length;
                                    ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * length;
                                    ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * length;

                                    *outPtr = &ScaleTerrain[scaleIdx];
                                    outCount++;
                                    outPtr++;
                                    scaleIdx++;
                                }
                            }
                        }
                        group = (TerGroup *)poly;
                    }
                }
            }

            if (outCount != 0) {
                outHdr[0] = outCount;
                outHdr[1] = *gridPtr;
                outCount = 0;
                outHdr = (short *)outPtr;
                outPtr = (TerPoly **)(outHdr + 2);
            }
        }
    }

    outHdr[0] = 0;
    outHdr[1] = 0;
    /* Store wall addresses as words after the polygon terminator. */
    wallPtr = (int *)(outHdr + 2);
    minX -= 0.02f;
    minZ -= 0.02f;
    maxX += 0.02f;
    maxZ += 0.02f;

    spline = CurTerr->wallSplines;
    while (spline != NULL) {
        for (i = 0; i < spline->count; i += TER_WALL_GROUP_SIZE) {
            if (spline->pts[i].y != TER_WALL_NO_BOUNDS) {
                if (spline->pts[i + 1].y >= minX &&
                    spline->pts[i].y <= maxX &&
                    spline->pts[i + 3].y >= minZ &&
                    spline->pts[i + 2].y <= maxZ) {
                    count = i + TER_WALL_GROUP_SIZE;
                    if (count > spline->count) {
                        count = spline->count;
                    }
                } else {
                    count = 0;
                }
            } else {
                count = spline->count;
            }

            for (j = i; j < count; j++) {
                if (((spline->pts[j].x >= minX && spline->pts[j + 1].x <= maxX) ||
                     (spline->pts[j + 1].x >= minX && spline->pts[j].x <= maxX)) &&
                    ((spline->pts[j].z >= minZ && spline->pts[j + 1].z <= maxZ) ||
                     (spline->pts[j + 1].z >= minZ && spline->pts[j].z <= maxZ))) {
                    if (WallSplCount < TER_MAX_WALL_SEGMENTS) {
                        *wallPtr = (int)&spline->pts[j];
                        wallPtr++;
                    }
                }
            }
        }
        spline = ((TerWallLink *)spline)[-1].next;
    }

    outHdr = (short *)wallPtr;
    outHdr[0] = 0;
    outHdr[1] = 0;
    TempStackPtr = (TerScanSlot *)(outHdr + 2);
    NuScratchRelease();
    return start;
}

/* Filters an existing scan handle (polygons and wall splines) to a smaller swept box from
 * pos along move padded by radius into TempScanStack, advancing TempStackPtr and returning the
 * new handle or NULL for a null scan or a start past the limit (parameter order is a guess). */
TerScanSlot *NewScanHandelSubset(TerScanSlot *scan, NUVEC *pos, NUVEC *move, float radius, int mask) {
    TerScanSlot *start;
    short *outHdr;
    TerPoly **outPtr;
    TerPoly **outEnd;
    int *scanPtr;
    int *wallPtr;
    float range;
    float maxX;
    float minX;
    float maxY;
    float minY;
    float maxZ;
    float minZ;
    float relMaxX;
    float relMinX;
    float relMaxY;
    float relMinY;
    float relMaxZ;
    float relMinZ;
    int outCount;
    TerItem *item;
    TerPoly **polyPtr;
    TerPoly *poly;

    if (scan == NULL) {
        return NULL;
    }

    start = TempStackPtr;
    outHdr = (short *)start;
    outPtr = (TerPoly **)(outHdr + 2);
    outEnd = (TerPoly **)(start + TER_SCAN_LIMIT);
    if ((unsigned int)outPtr > TER_SCAN_LAST_START) {
        return NULL;
    }
    if ((unsigned int)outEnd > TER_SCAN_END) {
        outEnd = (TerPoly **)TER_SCAN_END;
    }

    if (move->x > 0.0f) {
        minX = pos->x - 0.02f - radius;
        maxX = pos->x + move->x + 0.02f + radius;
    } else {
        maxX = pos->x + 0.02f + radius;
        minX = pos->x + move->x - 0.02f - radius;
    }

    if (move->y > 0.0f) {
        minY = pos->y - 0.02f - radius;
        maxY = pos->y + move->y + 0.02f + radius;
    } else {
        maxY = pos->y + 0.02f + radius;
        minY = pos->y + move->y - 0.02f - radius;
    }

    if (move->z > 0.0f) {
        minZ = pos->z - 0.02f - radius;
        maxZ = pos->z + move->z + 0.02f + radius;
    } else {
        maxZ = pos->z + 0.02f + radius;
        minZ = pos->z + move->z - 0.02f - radius;
    }

    range = (minX - maxX) * (minX - maxX) +
            (minY - maxY) * (minY - maxY) +
            (minZ - maxZ) * (minZ - maxZ);
    range += 1.02f;

    /* Each run starts with two signed halfwords in one 32-bit slot. */
    scanPtr = (int *)scan;
    outCount = 0;

    while (((short *)scanPtr)[0] > 0) {
        short *header = (short *)scanPtr;
        int itemIdx = header[1];

        item = &CurTerr->items[itemIdx];

        if (item->type == TER_ITEM_PLATFORM && CurTerr->platforms[item->instId].mtx != NULL) {
            if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                relMinX = minX - item->pos.x;
                relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
            } else {
                relMaxX = maxX - item->pos.x;
                relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
            }
            if (CurTerr->platforms[item->instId].mtx->_31 > CurTerr->platforms[item->instId].oldMtx._31) {
                relMinY = minY - item->pos.y;
                relMaxY = maxY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
            } else {
                relMaxY = maxY - item->pos.y;
                relMinY = minY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
            }
            if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                relMinZ = minZ - item->pos.z;
                relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
            } else {
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
            }

            if (!CurTerr->platforms[item->instId].flag0) {
                if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                    item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ) {
                    int count = header[0];

                    polyPtr = (TerPoly **)(scanPtr + 1);
                    while (count > 0) {
                        poly = *polyPtr;
                        if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                            poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                            poly->minY <= relMaxY && poly->maxY > relMinY &&
                            outPtr < outEnd &&
                            (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                            *outPtr = poly;
                            outCount++;
                            outPtr++;
                        }
                        polyPtr++;
                        count--;
                    }
                } else {
                    polyPtr = (TerPoly **)(scanPtr + 1);
                    polyPtr += header[0];
                }
            } else {
                float dx = (maxX + minX) * 0.5f - item->pos.x;
                float dy = ((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale;
                float dz = (maxZ + minZ) * 0.5f - item->pos.z;
                float distSqr = dx * dx + dy * dy + dz * dz;

                if (distSqr < item->radiusSqr + range) {
                    int count = header[0];

                    polyPtr = (TerPoly **)(scanPtr + 1);
                    while (count > 0) {
                        if (outPtr < outEnd &&
                            ((*polyPtr)->attr.bytes.extra == 0 || ((*polyPtr)->attr.bytes.extra & mask) != 0)) {
                            if (((*polyPtr)->v[0].x > relMinX || (*polyPtr)->v[1].x > relMinX || (*polyPtr)->v[2].x > relMinX || (*polyPtr)->v[3].x > relMinX) &&
                                ((*polyPtr)->v[0].x < relMaxX || (*polyPtr)->v[1].x < relMaxX || (*polyPtr)->v[2].x < relMaxX || (*polyPtr)->v[3].x < relMaxX) &&
                                ((*polyPtr)->v[0].z > relMinZ || (*polyPtr)->v[1].z > relMinZ || (*polyPtr)->v[2].z > relMinZ || (*polyPtr)->v[3].z > relMinZ) &&
                                ((*polyPtr)->v[0].z < relMaxZ || (*polyPtr)->v[1].z < relMaxZ || (*polyPtr)->v[2].z < relMaxZ || (*polyPtr)->v[3].z < relMaxZ)) {
                                *outPtr = *polyPtr;
                                outCount++;
                                outPtr++;
                            }
                        }
                        polyPtr++;
                        count--;
                    }
                } else {
                    polyPtr = (TerPoly **)(scanPtr + 1);
                    polyPtr += header[0];
                }
            }
        } else {
            relMaxX = maxX - item->pos.x;
            relMinX = minX - item->pos.x;
            relMaxY = maxY - item->pos.y;
            relMinY = minY - item->pos.y;
            relMaxZ = maxZ - item->pos.z;
            relMinZ = minZ - item->pos.z;

            if (item->min.x <= maxX && item->min.y <= maxY && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.y > minY && item->max.z > minZ) {
                int count = header[0];

                polyPtr = (TerPoly **)(scanPtr + 1);
                while (count > 0) {
                    poly = *polyPtr;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        poly->minY <= relMaxY && poly->maxY > relMinY &&
                        outPtr < outEnd &&
                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                        *outPtr = poly;
                        outCount++;
                        outPtr++;
                    }
                    polyPtr++;
                    count--;
                }
            } else {
                polyPtr = (TerPoly **)(scanPtr + 1);
                polyPtr += header[0];
            }
        }

        if (outCount != 0) {
            outHdr[0] = outCount;
            outHdr[1] = itemIdx;
            outCount = 0;
            outHdr = (short *)outPtr;
            outPtr = (TerPoly **)(outHdr + 2);
        }
        scanPtr = (int *)polyPtr;
    }

    scanPtr++;
    outHdr[0] = 0;
    outHdr[1] = 0;
    wallPtr = (int *)(outHdr + 2);
    minX -= 0.02f;
    minZ -= 0.02f;
    maxX += 0.02f;
    maxZ += 0.02f;

    /* The subset scan stops on a nonpositive address word. */
    while (*scanPtr > 0) {
        NUVEC **segment = (NUVEC **)scanPtr;

        if ((((*segment)[0].x >= minX && (*segment)[1].x <= maxX) ||
             ((*segment)[1].x >= minX && (*segment)[0].x <= maxX)) &&
            (((*segment)[0].z >= minZ && (*segment)[1].z <= maxZ) ||
             ((*segment)[1].z >= minZ && (*segment)[0].z <= maxZ))) {
            *wallPtr = *scanPtr;
            wallPtr++;
        }
        scanPtr++;
    }

    outHdr = (short *)wallPtr;
    outHdr[0] = 0;
    outHdr[1] = 0;
    TempStackPtr = (TerScanSlot *)(outHdr + 2);
    return start;
}

/* Allocates scratch TerInfo state and builds a TempScanStack terrain scan handle for pos along move
 * with radius, delegating to NewScanHandelFull when scan is NULL or NewScanHandelSubset otherwise
 * (float/int parameter order is a guess). */
TerScanSlot *NewScanHandel(NUVEC *pos, NUVEC *move, float radius, int scanPlats, TerScanSlot *scan) {
    TerScanSlot *ret;

    if (CurTerr == NULL) {
        return NULL;
    }

    TerrPlatDis = -1;
    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->radiusSqr = radius * radius;
    TerI->invRadius = 1.0f / radius;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->sphereYOffScale = 1.0f;
    TerI->yOffset = radius;
    TerI->startPos.x = TerI->pos.x = pos->x;
    TerI->startPos.y = TerI->pos.y = pos->y;
    TerI->startPos.z = TerI->pos.z = pos->z;
    TerI->startMove = TerI->move = *move;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;

    if (scan == NULL) {
        ret = NewScanHandelFull(pos, move, radius, scanPlats, 0xff);
    } else {
        ret = NewScanHandelSubset(scan, pos, move, radius, 0xff);
    }

    NuScratchRelease();
    return ret;
}

/* Filters a pre-scanned terrain handle (polygons and wall splines) against the swept bounds
 * in TerI and extra mask, filling TerI->scanBuf and WallSplList, then resets TerrPlatDis. */
void ScanTerrainHandel(int mask, TerScanSlot *scan) {
    TerPoly **outEnd;
    short *outHdr;
    TerPoly **outPtr;
    int *scanPtr;
    TerPoly **polyPtr;
    float range;
    float maxX;
    float minX;
    float maxY;
    float minY;
    float maxZ;
    float minZ;
    float relMaxX;
    float relMinX;
    float relMaxY;
    float relMinY;
    float relMaxZ;
    float relMinZ;
    int outCount;
    int count;
    TerItem *item;
    TerPoly *poly;

    if (scan == NULL) {
        return;
    }

    platinrange = 0;
    TerI->field86 = -1;
    outEnd = (TerPoly **)&TerI->scanBuf[TER_SCAN_LIMIT];
    outHdr = (short *)&TerI->scanBuf[0];
    outPtr = (TerPoly **)&TerI->scanBuf[1];

    if (TerI->scanMode != TER_SCAN_SWEPT) {
        range = TerI->move.x * TerI->move.x +
                TerI->move.y * TerI->move.y +
                TerI->move.z * TerI->move.z;
        range += TerI->radiusSqr + 0.02f;
        maxX = TerI->pos.x + range;
        minX = TerI->pos.x - range;
        maxY = TerI->pos.y + range * TerI->sphereYOffScale;
        minY = TerI->pos.y - range * TerI->sphereYOffScale;
        maxZ = TerI->pos.z + range;
        minZ = TerI->pos.z - range;
        range += 1.0f;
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
        range += 1.02f;
    }

    /* Each run starts with two signed halfwords in one 32-bit slot. */
    scanPtr = (int *)scan;
    outCount = 0;

    while (((short *)scanPtr)[0] > 0) {
        short *header = (short *)scanPtr;
        int itemIdx = header[1];

        polyPtr = (TerPoly **)(scanPtr + 1);
        item = &CurTerr->items[itemIdx];

        if (item->type == TER_ITEM_PLATFORM && CurTerr->platforms[item->instId].mtx != NULL) {
            if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
                relMinX = minX - item->pos.x;
                relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
            } else {
                relMaxX = maxX - item->pos.x;
                relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
            }
            if (CurTerr->platforms[item->instId].mtx->_31 > CurTerr->platforms[item->instId].oldMtx._31) {
                relMinY = minY - item->pos.y;
                relMaxY = maxY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
            } else {
                relMaxY = maxY - item->pos.y;
                relMinY = minY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
            }
            if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
                relMinZ = minZ - item->pos.z;
                relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
            } else {
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
            }

            if (item->instId != TerrPlatDis) {
                if (!CurTerr->platforms[item->instId].flag0) {
                    if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
                        item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ) {
                        count = header[0];
                        while (count > 0) {
                            poly = *polyPtr;
                            if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                poly->minY <= relMaxY && poly->maxY > relMinY &&
                                outPtr < outEnd &&
                                (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                *outPtr = poly;
                                outCount++;
                                outPtr++;
                            }
                            polyPtr++;
                            count--;
                        }
                    } else {
                        polyPtr += header[0];
                    }
                } else {
                    float dx = (maxX + minX) * 0.5f - item->pos.x;
                    float dy = ((maxY + minY) * 0.5f - item->pos.y) * TerI->sphereYScale;
                    float dz = (maxZ + minZ) * 0.5f - item->pos.z;
                    float distSqr = dx * dx + dy * dy + dz * dz;

                    if (distSqr < item->radiusSqr + range) {
                        count = header[0];
                        while (count > 0) {
                            if (outPtr < outEnd &&
                                ((*polyPtr)->attr.bytes.extra == 0 || ((*polyPtr)->attr.bytes.extra & mask) != 0)) {
                                if (((*polyPtr)->v[0].x > relMinX || (*polyPtr)->v[1].x > relMinX || (*polyPtr)->v[2].x > relMinX || (*polyPtr)->v[3].x > relMinX) &&
                                    ((*polyPtr)->v[0].x < relMaxX || (*polyPtr)->v[1].x < relMaxX || (*polyPtr)->v[2].x < relMaxX || (*polyPtr)->v[3].x < relMaxX) &&
                                    ((*polyPtr)->v[0].z > relMinZ || (*polyPtr)->v[1].z > relMinZ || (*polyPtr)->v[2].z > relMinZ || (*polyPtr)->v[3].z > relMinZ) &&
                                    ((*polyPtr)->v[0].z < relMaxZ || (*polyPtr)->v[1].z < relMaxZ || (*polyPtr)->v[2].z < relMaxZ || (*polyPtr)->v[3].z < relMaxZ)) {
                                    *outPtr = *polyPtr;
                                    outCount++;
                                    outPtr++;
                                }
                            }
                            polyPtr++;
                            count--;
                        }
                    } else {
                        polyPtr += header[0];
                    }
                }
            } else {
                polyPtr += header[0];
            }
        } else {
            if (item->min.x <= maxX && item->min.y <= maxY && item->min.z <= maxZ &&
                item->max.x >= minX && item->max.y > minY && item->max.z > minZ) {
                relMaxX = maxX - item->pos.x;
                relMinX = minX - item->pos.x;
                relMaxY = maxY - item->pos.y;
                relMinY = minY - item->pos.y;
                relMaxZ = maxZ - item->pos.z;
                relMinZ = minZ - item->pos.z;
                count = header[0];
                while (count > 0) {
                    poly = *polyPtr;
                    if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                        poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                        poly->minY <= relMaxY && poly->maxY > relMinY &&
                        outPtr < outEnd &&
                        (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                        *outPtr = poly;
                        outCount++;
                        outPtr++;
                    }
                    polyPtr++;
                    count--;
                }
            } else {
                polyPtr += header[0];
            }
        }

        if (outCount != 0) {
            outHdr[0] = outCount;
            outHdr[1] = itemIdx;
            outCount = 0;
            outHdr = (short *)outPtr;
            outPtr = (TerPoly **)(outHdr + 2);
        }
        scanPtr = (int *)polyPtr;
    }

    WallSplCount = 0;
    scanPtr++;
    outHdr[0] = 0;
    outHdr[1] = 0;
    minX -= 0.02f;
    minZ -= 0.02f;
    maxX += 0.02f;
    maxZ += 0.02f;

    /* The zero header is followed by a list of wall addresses. */
    while (*scanPtr != 0) {
        NUVEC **segment = (NUVEC **)scanPtr;

        if ((((*segment)[0].x >= minX && (*segment)[1].x <= maxX) ||
             ((*segment)[1].x >= minX && (*segment)[0].x <= maxX)) &&
            (((*segment)[0].z >= minZ && (*segment)[1].z <= maxZ) ||
             ((*segment)[1].z >= minZ && (*segment)[0].z <= maxZ))) {
            if (WallSplCount < TER_MAX_WALL_SEGMENTS) {
                WallSplList[WallSplCount] = (*segment)[0];
                WallSplCount++;
                WallSplList[WallSplCount] = (*segment)[1];
                WallSplCount++;
            }
        }
        scanPtr++;
    }

    TerrPlatDis = -1;
}

/* Casts a sphere of radius along ray from start against a pre-scanned terrain handle scan
 * filtered by mask with caller-specified hitTimeBias/planeBias tolerances, shortening ray and
 * recording ShadNorm and TerrPoly on impact (float/int parameter order is a guess). */
int NewRayCastSetHandel(NUVEC *start, NUVEC *ray, float radius, TerScanSlot *scan, int mask,
                        float hitTimeBias, float planeBias) {
    if (CurTerr == NULL) {
        return 0;
    }
    if (scan == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerrOverRideScan = NULL;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = hitTimeBias;
    TerI->planeBias = planeBias;

    ScanTerrainHandel(mask, scan);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
        TerrPoly = TerI->hitPoly;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Sweeps a sphere of radius back along -dir toward pos against the last hit polygon
 * (TerrPoly / TerrPolyObj), writing the backed-off impact position into outPos and
 * returning TerI->hitType (float/int parameter order is a guess). */
int TerrainTrackBack(NUVEC *pos, NUVEC *dir, float radius, NUVEC *outPos, float hitTimeBias) {
    if (CurTerr == NULL || TerrPolyObj == -1) {
        return 0;
    }

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->radiusSqr = radius * radius;
    TerI->invRadius = 1.0f / radius;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->sphereYOffScale = 1.0f;
    TerI->yOffset = radius;
    TerI->pos.x = pos->x + dir->x * (radius + 0.5f);
    TerI->pos.y = pos->y + dir->y * (radius + 0.5f);
    TerI->pos.z = pos->z + dir->z * (radius + 0.5f);
    TerI->move.x = -dir->x * (radius + 0.8f);
    TerI->move.y = -dir->y * (radius + 0.8f);
    TerI->move.z = -dir->z * (radius + 0.8f);
    TerI->field32 = -1;
    TerI->trackId = NULL;

    DerotateMovementVector();
    HitTerrPoly(TerrPoly, TerrPolyObj);

    switch (TerI->hitType) {
    case TER_HIT_NONE:
        break;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_SPHERE:
        TerI->hitTime -= hitTimeBias;
        if (TerI->hitTime < 0.0f) {
            TerI->hitTime = 0.0f;
        }
        outPos->x = TerI->pos.x + TerI->move.x * TerI->hitTime;
        outPos->y = TerI->pos.y + TerI->move.y * TerI->hitTime;
        outPos->z = TerI->pos.z + TerI->move.z * TerI->hitTime;
        break;
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        outPos->x = TerI->pos.x;
        outPos->y = TerI->pos.y;
        outPos->z = TerI->pos.z;
        break;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Scans a single platform terrain item at CurTerr->items[itemIdx] against the swept bounds in
 * TerI and extra mask, filling TerI->scanBuf (transforming and Y-scaling into ScaleTerrain as
 * needed) and terminating the scan buffer. */
void ScanTerrainPlatform(int itemIdx, int mask) {
    NUVEC4 *v;
    int outCount;
    TerPoly **outEnd;
    TerScanSlot *outHdr;
    TerPoly **outPtr;
    int scaleIdx;
    int polyCount;
    float range;
    float maxX;
    float minX;
    float maxY;
    float minY;
    float maxZ;
    float minZ;
    float relMaxX;
    float relMinX;
    float relMaxY;
    float relMinY;
    float relMaxZ;
    float relMinZ;
    TerItem *item;
    TerGroup *group;
    TerPoly *poly;

    /* The aligned vector before v holds the first normal for the four-vector transform. */
    v = (NUVEC4 *)NU_ALIGN16((unsigned int)NuScratchAlloc32(TER_PLATFORM_SCRATCH_BYTES) + sizeof(NUVEC4));
    ScaleTerrain = ScaleTerrainT1;
    platinrange = 0;
    TerI->field86 = -1;
    outEnd = (TerPoly **)&TerI->scanBuf[TER_SCAN_LIMIT];
    scaleIdx = 0;
    outHdr = &TerI->scanBuf[0];
    outPtr = (TerPoly **)&TerI->scanBuf[1];
    outCount = 0;

    if (TerI->scanMode != TER_SCAN_SWEPT) {
        range = TerI->move.x * TerI->move.x +
                TerI->move.y * TerI->move.y +
                TerI->move.z * TerI->move.z;
        range += TerI->radiusSqr + 0.02f;
        maxX = TerI->pos.x + range;
        minX = TerI->pos.x - range;
        maxY = TerI->pos.y + range * TerI->sphereYOffScale;
        minY = TerI->pos.y - range * TerI->sphereYOffScale;
        maxZ = TerI->pos.z + range;
        minZ = TerI->pos.z - range;
        range += 1.0f;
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
        range += TerI->yOffset + 1.02f;
    }

    TerI->platScanStart = outHdr;
    minX -= 0.05f;
    maxX += 0.05f;
    minY -= 0.05f;
    maxY += 0.05f;
    minZ -= 0.05f;
    maxZ += 0.05f;

    item = &CurTerr->items[itemIdx];

    if (CurTerr->platforms[item->instId].mtx != NULL) {
        if (CurTerr->platforms[item->instId].mtx->_30 > CurTerr->platforms[item->instId].oldMtx._30) {
            relMinX = minX - item->pos.x;
            relMaxX = maxX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
        } else {
            relMaxX = maxX - item->pos.x;
            relMinX = minX + (CurTerr->platforms[item->instId].mtx->_30 - CurTerr->platforms[item->instId].oldMtx._30) * 1.5f - item->pos.x;
        }
        if (CurTerr->platforms[item->instId].mtx->_31 > CurTerr->platforms[item->instId].oldMtx._31) {
            relMinY = minY - item->pos.y;
            relMaxY = maxY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
        } else {
            relMaxY = maxY - item->pos.y;
            relMinY = minY + (CurTerr->platforms[item->instId].mtx->_31 - CurTerr->platforms[item->instId].oldMtx._31) * 1.5f - item->pos.y;
        }
        if (CurTerr->platforms[item->instId].mtx->_32 > CurTerr->platforms[item->instId].oldMtx._32) {
            relMinZ = minZ - item->pos.z;
            relMaxZ = maxZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
        } else {
            relMaxZ = maxZ - item->pos.z;
            relMinZ = minZ + (CurTerr->platforms[item->instId].mtx->_32 - CurTerr->platforms[item->instId].oldMtx._32) * 1.5f - item->pos.z;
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

        /* Original code reuses relMinX for the squared center distance here. */
        relMinX = dx * dx + dy * dy + dz * dz;

        if (item->type != TER_ITEM_NONE && relMinX < item->radiusSqr + range) {
            group = (TerGroup *)item->data;

            while (group->id >= 0) {
                polyCount = group->numPolys;
                poly = (TerPoly *)(group + 1);

                while (polyCount > 0) {
                    platinrange = 1;
                    if (outPtr < outEnd && (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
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

                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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

                            CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                            ScaleTerrain[scaleIdx].v[0].x = v[0].x;
                            ScaleTerrain[scaleIdx].v[0].z = v[0].z;
                            ScaleTerrain[scaleIdx].v[0].y = (v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[1].x = v[1].x;
                            ScaleTerrain[scaleIdx].v[1].z = v[1].z;
                            ScaleTerrain[scaleIdx].v[1].y = (v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            ScaleTerrain[scaleIdx].v[2].x = v[2].x;
                            ScaleTerrain[scaleIdx].v[2].z = v[2].z;
                            ScaleTerrain[scaleIdx].v[2].y = (v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                            if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                                ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                            }

                            invLen = 1.0f / NuFsqrt(v[-1].x * v[-1].x +
                                                    v[-1].y * v[-1].y * TerI->sphereYScaleSqr +
                                                    v[-1].z * v[-1].z);
                            ScaleTerrain[scaleIdx].norm[0].x = v[-1].x * invLen;
                            ScaleTerrain[scaleIdx].norm[0].y = v[-1].y * TerI->sphereYOffScale * invLen;
                            ScaleTerrain[scaleIdx].norm[0].z = v[-1].z * invLen;
                            outCount++;
                            *outPtr = &ScaleTerrain[scaleIdx];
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
                outHdr->hdr.itemIdx = itemIdx;
                outHdr = (TerScanSlot *)outPtr;
            }
        }
    } else {
        if (item->min.x <= relMaxX && item->min.y <= relMaxY && item->min.z <= relMaxZ &&
            item->max.x >= relMinX && item->max.y > relMinY && item->max.z > relMinZ &&
            item->type != TER_ITEM_NONE) {
            group = (TerGroup *)item->data;

            while (group->id >= 0) {
                polyCount = group->numPolys;
                poly = (TerPoly *)(group + 1);

                if (group->minX <= relMaxX && group->maxX > relMinX) {
                    if (group->minZ <= relMaxZ && group->maxZ > relMinZ) {
                        while (polyCount > 0) {
                            if (poly->minX <= relMaxX && poly->maxX > relMinX &&
                                poly->minZ <= relMaxZ && poly->maxZ > relMinZ &&
                                poly->minY <= relMaxY && poly->maxY > relMinY) {
                                platinrange = 1;
                                if (outPtr < outEnd && (poly->attr.bytes.extra == 0 || (poly->attr.bytes.extra & mask) != 0)) {
                                    if (TerI->sphereYOffScale == 1.0f) {
                                        *outPtr = poly;
                                        outPtr++;
                                        outCount++;
                                    } else {
                                        float invLen;

                                        CopyPolyAttr(&ScaleTerrain[scaleIdx].attr.word, &poly->attr.word);

                                        ScaleTerrain[scaleIdx].v[0].x = poly->v[0].x;
                                        ScaleTerrain[scaleIdx].v[0].z = poly->v[0].z;
                                        ScaleTerrain[scaleIdx].v[0].y = (poly->v[0].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[1].x = poly->v[1].x;
                                        ScaleTerrain[scaleIdx].v[1].z = poly->v[1].z;
                                        ScaleTerrain[scaleIdx].v[1].y = (poly->v[1].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        ScaleTerrain[scaleIdx].v[2].x = poly->v[2].x;
                                        ScaleTerrain[scaleIdx].v[2].z = poly->v[2].z;
                                        ScaleTerrain[scaleIdx].v[2].y = (poly->v[2].y + item->pos.y) * TerI->sphereYScale - item->pos.y;

                                        if (poly->norm[1].y < TER_TRIANGLE_THRESHOLD) {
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
                                            ScaleTerrain[scaleIdx].norm[1].y = TER_SINGLE_TRIANGLE;
                                        }

                                        invLen = 1.0f / NuFsqrt(poly->norm[0].x * poly->norm[0].x +
                                                                poly->norm[0].y * poly->norm[0].y * TerI->sphereYScaleSqr +
                                                                poly->norm[0].z * poly->norm[0].z);
                                        ScaleTerrain[scaleIdx].norm[0].x = poly->norm[0].x * invLen;
                                        ScaleTerrain[scaleIdx].norm[0].y = poly->norm[0].y * TerI->sphereYOffScale * invLen;
                                        ScaleTerrain[scaleIdx].norm[0].z = poly->norm[0].z * invLen;
                                        outCount++;
                                        *outPtr = &ScaleTerrain[scaleIdx];
                                        outPtr++;
                                        scaleIdx++;
                                    }
                                }
                            }
                            poly++;
                            polyCount--;
                        }
                        group = (TerGroup *)poly;
                    } else {
                        group = (TerGroup *)(poly + polyCount);
                    }
                } else {
                    group = (TerGroup *)(poly + polyCount);
                }
            }

            if (outCount != 0) {
                outHdr->hdr.count = outCount;
                outHdr->hdr.itemIdx = itemIdx;
                outHdr = (TerScanSlot *)outPtr;
            }
        }
    }

    NuScratchRelease();
    outHdr->hdr.count = 0;
    outHdr->hdr.itemIdx = 0;
}

/* Casts a sphere of radius along ray from start against a single platform platIdx filtered by
 * mask with hitTimeBias, shortening ray and recording ShadNorm on impact (float/int parameter order is a guess). */
int NewRayCastPlatForm(NUVEC *start, NUVEC *ray, float radius, int platIdx, int mask, float hitTimeBias) {
    if (CurTerr == NULL) {
        return 0;
    }

    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = radius;
    TerI->invRadius = 1.0f / TerI->yOffset;
    TerI->radiusSqr = TerI->yOffset * TerI->yOffset;
    TerrOverRideScan = NULL;
    TerI->startPos.x = TerI->pos.x = start->x;
    TerI->startPos.y = TerI->pos.y = start->y;
    TerI->startPos.z = TerI->pos.z = start->z;
    TerI->startMove = TerI->move = *ray;
    TerI->field32 = -1;
    TerI->trackId = NULL;
    TerI->scanMode = TER_SCAN_SWEPT;
    TerI->hitTimeBias = hitTimeBias;
    TerI->planeBias = 0.0f;

    ScanTerrainPlatform(CurTerr->platforms[platIdx].terrIdx, mask);
    DerotateMovementVector();
    HitTerrain();

    if (TerI->hitType != TER_HIT_NONE) {
        RayImpact(ray);
        TerrainImpactNorm();
        ShadNorm = TerI->hitNorm;
    }

    NuScratchRelease();
    return TerI->hitType;
}

/* Scans terrain around the current global_camera position into scratch TerI->scanBuf for
 * debug display (such as a subsequent DrawHitTerrain call). */
void TerrShowCamTerr(void) {
    plathitid = -1;
    TerrPolyObj = -1;
    TerrPoly = NULL;
    PlatCrush = 0;
    terrhitflags = 0;

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    TerI->sphereYOffScale = 1.0f;
    TerI->sphereYScaleSqr = 1.0f;
    TerI->sphereYScale = 1.0f;
    TerI->invSphereYScaleSqr = 1.0f;
    TerI->yOffset = 0.1f;
    TerI->invRadius = 1.0f / 0.1f;
    TerI->radiusSqr = 0.1f * 0.1f;
    TerI->field32 = 0;
    TerI->trackId = NULL;
    TerI->startPos.x = TerI->pos.x = global_camera.mtx._30 - 2.0f;
    TerI->startPos.y = TerI->pos.y = global_camera.mtx._31 - 2.0f;
    TerI->startPos.z = TerI->pos.z = global_camera.mtx._32 - 2.0f;
    TerI->startMove.x = TerI->move.x = 4.0f;
    TerI->startMove.y = TerI->move.y = 4.0f;
    TerI->startMove.z = TerI->move.z = 4.0f;
    TerI->minMove = 0.0f;
    TerI->scanMode = TER_SCAN_RANGE;
    TerI->hitTimeBias = 0.01f;
    TerI->planeBias = 0.00001f;

    ScanTerrain(1, 1, 0);
    NuScratchRelease();
}

/* Debug-draws all static and platform terrain polygons currently listed in scratch TerI->scanBuf,
 * skipping any negative-count blocks. */
void DrawHitTerrain(void) {
    TerScanSlot *scanPtr;

    if (CurTerr == NULL) {
        return;
    }

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    scanPtr = &TerI->scanBuf[0];

    for (;;) {
        while (scanPtr->hdr.count > 0) {
            int polyCount = scanPtr->hdr.count;
            TerPoly **polyPtr = (TerPoly **)(scanPtr + 1);

            while (polyCount > 0) {
                TerPoly *poly = *polyPtr;

                if (CurTerr->items[scanPtr->hdr.itemIdx].type == TER_ITEM_STATIC) {
                    TerrDraw(poly, scanPtr->hdr.itemIdx);
                } else {
                    TerrDrawPlat(poly, scanPtr->hdr.itemIdx);
                }
                polyCount--;
                polyPtr++;
            }

            scanPtr = (TerScanSlot *)polyPtr;
        }

        if (scanPtr->hdr.count < 0) {
            while (scanPtr->hdr.count < 0) {
                scanPtr += ABS(scanPtr->hdr.count) + 1;
            }
        } else {
            break;
        }
    }

    NuScratchRelease();
}

/* Sets the active terrain runtime pointer CurTerr. */
void TerrainSetCur(void *terrain) {
    CurTerr = (TerrainData *)terrain;
}

/* Returns the active terrain runtime pointer CurTerr. */
void *TerrainGetCur(void) {
    return CurTerr;
}

/* Finds the ground height beneath pos by scanning with mask flags and vertically casting
 * within maxHeight, returning the resulting height or TER_NO_HEIGHT if CurTerr is NULL. */
float NewShadow(NUVEC *pos, float size, float maxHeight, int flags) {
    NUVEC tmp;

    if (CurTerr == NULL) {
        return TER_NO_HEIGHT;
    }

    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    tmp = *pos;
    NewScanRot(&tmp, flags);
    NewCast(&tmp, maxHeight);
    NuScratchRelease();
    return tmp.y;
}

/* Appends a collision sphere at pos with radius to SphereData if fewer than 16 are registered. */
void AddCollisionSphere(NUVEC *pos, float radius) {
    if (curSphereter < TER_MAX_SPHERES) {
        SphereData[curSphereter].pos = *pos;
        SphereData[curSphereter].radius = radius;
        curSphereter++;
    }
}

/* Copies the pickup terrain item for id into the next pickup instance slot in CurTerr at pos. */
void AddPickupTerr(int id, NUVEC *pos) {
    short idx;

    if (CurTerr == NULL) {
        return;
    }

    idx = PickupTerr->idMap[id];
    if (idx != -1 && curPickInst < TER_PICKUP_IDS) {
        CurTerr->items[curPickInst + TER_MAX_ITEMS] = PickupTerr->items[idx];
        CurTerr->items[curPickInst + TER_MAX_ITEMS].pos = *pos;
        curPickInst++;
    }
}

/* Activates TerrShape for lateral axis freedom, resets TerrShapeAdjCnt to 2, and clamps its
 * offset along shape->ang against pos via TerrainSideClamp. */
void NewTerrAxisFreedom(TerrShapeType *shape, NUVEC *pos) {
    NUVEC dir;

    TerrShape = shape;
    TerrShapeAdjCnt = 2;
    dir.y = 0.0f;
    dir.z = -SIN16(shape->ang);
    dir.x = COS16(shape->ang);
    TerrainSideClamp(&dir, pos);
}

/* Zeroes the lateral offset vector of a TerrShapeType. */
void NewShapeInit(TerrShapeType *shape) {
    shape->offset.x = 0.0f;
    shape->offset.y = 0.0f;
    shape->offset.z = 0.0f;
}

/* Returns the crashdata pointer loaded from the terrain file. */
void *CrashDataPtr(void) {
    return crashdata;
}

/* Resets terrain runtime state and clears CurTerr when no terrain file is loaded. */
void noterraininit(void) {
    int oldBuffering;

    oldBuffering = nufile_buffering_enabled;
    nufile_buffering_enabled = 0;
    terraincnt = 0;
    curSphereter = 0;
    platinrange = 0;
    ShadPoly = NULL;
    TerI = (TerInfo *)NuScratchAlloc32(sizeof(TerInfo));
    NuScratchRelease();
    nufile_buffering_enabled = oldBuffering;
    CurTerr = NULL;
    TerrShapeAdjCnt = 0;
}

/* Returns the surface type of the last hit terrain polygon TerrPoly, or -1 if none. */
int TerrainInfo(void) {
    if (TerrPoly != NULL) {
        return TerrPoly->attr.bytes.surface;
    }
    return -1;
}

/* Returns the extra flags byte of the last hit terrain polygon TerrPoly, or -1 if none. */
int TerrainInfoExtra(void) {
    if (TerrPoly != NULL) {
        return TerrPoly->attr.bytes.extra;
    }
    return -1;
}

/* Returns the surface type of the last shadow ground polygon ShadPoly, or -1 if none. */
int ShadowInfo(void) {
    if (ShadPoly != NULL) {
        return ShadPoly->attr.bytes.surface;
    }
    return -1;
}

/* Returns the surface type of the last shadow ceiling polygon ShadRoofPoly, or -1 if none. */
int ShadowRoofInfo(void) {
    if (ShadRoofPoly != NULL) {
        return ShadRoofPoly->attr.bytes.surface;
    }
    return -1;
}

/* Returns the extra flags byte of the last extra-flagged shadow ceiling polygon EShadRoofPoly, or -1 if none. */
int EShadowRoofInfo(void) {
    if (EShadRoofPoly != NULL) {
        return EShadRoofPoly->attr.bytes.extra;
    }
    return -1;
}

/* Writes the edge vector v[1] - v[0] of the last shadow ground polygon ShadPoly into dir. */
void ShadowDir(NUVEC *dir) {
    if (ShadPoly != NULL) {
        dir->x = ShadPoly->v[1].x - ShadPoly->v[0].x;
        dir->y = ShadPoly->v[1].y - ShadPoly->v[0].y;
        dir->z = ShadPoly->v[1].z - ShadPoly->v[0].z;
    }
}

/* Returns the extra flags byte of the last extra-flagged shadow ground polygon EShadPoly, or -1 if none. */
int EShadowInfo(void) {
    if (EShadPoly != NULL) {
        return EShadPoly->attr.bytes.extra;
    }
    return -1;
}

/* Returns 1 if an active platform instance exists for instId, or 0 otherwise. */
int CheckForPlatInst(int instId) {
    int i;
    int platIdx;

    platIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx != NULL && CurTerr->platforms[i].instId == instId) {
            platIdx = i;
            break;
        }
    }
    return platIdx != -1;
}

/* Reassigns a platform instance's terrain geometry, bounds, and bounding radius from a pickup terrain entry. */
void ReassignPickupInst(int platIdx, int pickupId) {
    TerItem *dst;
    TerItem *src;

    if (CurTerr == NULL || platIdx == -1 || PickupTerr->idMap[pickupId] == -1) {
        return;
    }

    dst = &CurTerr->items[CurTerr->platforms[platIdx].terrIdx];
    src = &PickupTerr->items[PickupTerr->idMap[pickupId]];
    dst->data = src->data;
    dst->min = src->min;
    dst->max = src->max;
    dst->radiusSqr = src->radiusSqr;
}

/* Returns the platform slot index matching instId, or -1 if instId is -1 or not found. */
int FindPlatInst(int instId) {
    int i;
    int platIdx;

    if (instId == -1) {
        return -1;
    }

    platIdx = -1;
    for (i = 0; i < TER_MAX_PLATFORMS; i++) {
        if (CurTerr->platforms[i].mtx != NULL && CurTerr->platforms[i].instId == instId) {
            platIdx = i;
            break;
        }
    }
    return platIdx;
}

/* Enables or disables collision on platform platIdx by setting its terrain item type to platform or none. */
void PlatOnOff(int platIdx, int on) {
    if (CurTerr == NULL) {
        return;
    }
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        if (on) {
            CurTerr->items[CurTerr->platforms[platIdx].terrIdx].type = TER_ITEM_PLATFORM;
        } else {
            CurTerr->items[CurTerr->platforms[platIdx].terrIdx].type = TER_ITEM_NONE;
        }
    }
}

/* Updates the transform matrix pointer of platform platIdx to mtx. */
void UpdatePlatinst(int platIdx, NUMTX *mtx) {
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        CurTerr->platforms[platIdx].mtx = mtx;
    }
}

/* Sets or clears the rotation flag (flag0) on platform platIdx. */
void PlatInstRotate(int platIdx, int rotate) {
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        CurTerr->platforms[platIdx].flag0 = rotate;
    }
}

/* Configures bounce force, spring constant, and damping on platform platIdx,
 * resetting displacement and velocity when bounce force was previously zero (float/int parameter order is a guess). */
void PlatInstBounce(int platIdx, float force, float spring, float damping) {
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        if (CurTerr->platforms[platIdx].bounceForce == 0.0f) {
            CurTerr->platforms[platIdx].bounceOffset = 0.0f;
            CurTerr->platforms[platIdx].bounceVelocity = 0.0f;
        }
        CurTerr->platforms[platIdx].bounceForce = force;
        CurTerr->platforms[platIdx].bounceSpring = spring;
        CurTerr->platforms[platIdx].bounceDamping = damping;
    }
}

/* Returns whether platform platIdx was hit (flag1), or 0 if CurTerr is NULL or platIdx is out of range. */
int PlatInstGetHit(int platIdx) {
    if (CurTerr == NULL) {
        return 0;
    }
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        return CurTerr->platforms[platIdx].flag1;
    }
    return 0;
}

/* Copies the world position of platform platIdx's terrain item into center. */
void PlatInstCenter(int platIdx, NUVEC *center) {
    if (CurTerr == NULL) {
        return;
    }
    if (platIdx >= 0 && platIdx < TER_MAX_PLATFORMS) {
        *center = CurTerr->items[CurTerr->platforms[platIdx].terrIdx].pos;
    }
}

/* Outputs the last platform impact normal, surface type, and extra flags if recorded,
 * resets PlatImpactId to -1, and returns the previous PlatImpactId. */
int PlatImpactInfo(NUVEC *norm, int *surface, int *extra) {
    int id;

    if (PlatImpactId != -1) {
        *norm = PlatImpactNorm;
        *surface = PlatImpactTer.attr.bytes.surface;
        *extra = PlatImpactTer.attr.bytes.extra;
    }
    id = PlatImpactId;
    PlatImpactId = -1;
    return id;
}

/* Returns the platform crush state flag PlatCrush. */
int PlatformCrush(void) {
    return PlatCrush;
}

/* Outputs pointers to the previous-frame matrix (oldMtx) and current matrix (mtx) for platform platIdx. */
void TerrainPlatGetMtx(int platIdx, NUMTX **oldMtx, NUMTX **mtx) {
    if (platIdx >= 0) {
        *oldMtx = &CurTerr->platforms[platIdx].oldMtx;
        *mtx = CurTerr->platforms[platIdx].mtx;
    }
}

/* Returns the platform index hit by the last ray cast (plathitid). */
int TerrainPlatId(void) {
    return plathitid;
}

/* Clears all four terrain tracking slots in CurTerr->tracks. */
void TerrainTrackFlush(void) {
    int i;

    if (CurTerr != NULL) {
        for (i = 0; i < TER_MAX_TRACKS; i++) {
            CurTerr->tracks[i].trackId = NULL;
        }
    }
}

/* Resets TempStackPtr to the start of TempScanStack and clears TerrPlatDis. */
void NewScanInit(void) {
    TempStackPtr = TempScanStack;
    TerrPlatDis = -1;
}

/* Sets the platform index to ignore during ray-cast handle scanning (TerrPlatDis). */
void NewRaySetDisablePalt(int platIdx) {
    TerrPlatDis = platIdx;
}

/* Debug-draws all terrain polygons belonging to platform platIdx via TerrDrawPlat. */
void DrawPlatform(int platIdx) {
    if (platIdx >= 0) {
        TerItem *item = &CurTerr->items[CurTerr->platforms[platIdx].terrIdx];

        if (item->type == TER_ITEM_STATIC || item->type == TER_ITEM_PLATFORM) {
            TerGroup *group = (TerGroup *)item->data;

            while (group->id >= 0) {
                int polyCount = group->numPolys;
                TerPoly *poly = (TerPoly *)(group + 1);

                while (polyCount > 0) {
                    TerrDrawPlat(poly, CurTerr->platforms[platIdx].terrIdx);
                    poly++;
                    polyCount--;
                }
                group = (TerGroup *)poly;
            }
        }
    }
}

/* Sets the wall slope angle override threshold (wallover). */
void TerrainWallAng(float ang) {
    wallover = ang;
}

/* Queues a platform update callback and argument to run in TerrainPlatformNewUpdate (up to 8 entries). */
void PlatformUpdateCallback(void (*func)(void *), void *arg) {
    if (PlatCodeCallback < TER_MAX_CALLBACKS) {
        PlatCallback[PlatCodeCallback].func = func;
        PlatCallback[PlatCodeCallback].arg = arg;
        PlatCodeCallback++;
    }
}

/* Deflects vector src along surface normal norm into dst with a small 0.0003f outward bias. */
void FullDeflect(NUVEC *norm, NUVEC *src, NUVEC *dst) {
    float dot;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    dot += 0.0003f;
    dst->x = norm->x * dot + src->x;
    dst->y = norm->y * dot + src->y;
    dst->z = norm->z * dot + src->z;
}

/* Reflects vector src across surface normal norm into dst. */
void FullReflect(NUVEC *norm, NUVEC *src, NUVEC *dst) {
    float dot;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    dst->x = norm->x * dot * 2.0f + src->x;
    dst->y = norm->y * dot * 2.0f + src->y;
    dst->z = norm->z * dot * 2.0f + src->z;
}

/* Resets the terrain shape adjustment counter TerrShapeAdjCnt to zero. */
void TerrFlush(void) {
    TerrShapeAdjCnt = 0;
}

/* Debug-draws all terrain polygons belonging to terrain item itemIdx via TerrDraw. */
void DrawMSitu(int itemIdx) {
    TerItem *item = &CurTerr->items[itemIdx];

    if (item->type == TER_ITEM_STATIC || item->type == TER_ITEM_PLATFORM) {
        TerGroup *group = (TerGroup *)item->data;

        while (group->id >= 0) {
            int polyCount = group->numPolys;
            TerPoly *poly = (TerPoly *)(group + 1);

            while (polyCount > 0) {
                TerrDraw(poly, itemIdx);
                poly++;
                polyCount--;
            }
            group = (TerGroup *)poly;
        }
    }
}

/* Returns 1 if 2D point (px, py) lies on the inside half-plane of directed edge (x1, y1)->(x2, y2), else 0. */
int InsideLineF(float px, float py, float x1, float y1, float x2, float y2) {
    if ((px - x1) * (y2 - y1) + (py - y1) * (x1 - x2) < 0.0f) {
        return 0;
    }
    return 1;
}

/* Searches CurTerr->tracks for a tracking slot matching id and returns it, or NULL if not found. */
TerTrackInfo *ScanTerrId(void *id) {
    int i;

    if (CurTerr == NULL) {
        return NULL;
    }
    for (i = 0; i < TER_MAX_TRACKS; i++) {
        if (CurTerr->tracks[i].trackId == id) {
            return &CurTerr->tracks[i];
        }
    }
    return NULL;
}

/* Returns the first free tracking slot in CurTerr->tracks, or NULL if CurTerr is NULL or all 4 slots are in use. */
TerTrackInfo *AllocTerrId(void) {
    int i;

    if (CurTerr == NULL) {
        return NULL;
    }
    for (i = 0; i < TER_MAX_TRACKS; i++) {
        if (CurTerr->tracks[i].trackId == NULL) {
            return &CurTerr->tracks[i];
        }
    }
    return NULL;
}

/* Computes and returns the 3D cross product of vectors a and b. */
NUVEC TerCrossProduct(NUVEC *a, NUVEC *b) {
    NUVEC res;

    res.x = a->y * b->z - a->z * b->y;
    res.y = a->z * b->x - a->x * b->z;
    res.z = a->x * b->y - a->y * b->x;
    return res;
}

/* Deflects vector src along surface normal norm into dst with a 0.0003f bias, returning 1 if dot > 0 else 0. */
int FullDeflectTest(NUVEC *norm, NUVEC *src, NUVEC *dst) {
    float dot;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    dot += 0.0003f;
    dst->x = norm->x * dot + src->x;
    dst->y = norm->y * dot + src->y;
    dst->z = norm->z * dot + src->z;
    if (dot > 0.0f) {
        return 1;
    }
    return 0;
}

/* Deflects vector src along surface normal norm into dst and rescales dst toward src's original length. */
void FullDeflectSize(NUVEC *norm, NUVEC *src, NUVEC *dst) {
    float dot;
    float origLen;
    float newLen;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    origLen = NuFsqrt(src->x * src->x + src->y * src->y + src->z * src->z);
    dst->x = norm->x * dot + src->x;
    dst->y = norm->y * dot + src->y;
    dst->z = norm->z * dot + src->z;
    newLen = NuFsqrt(dst->x * dst->x + dst->y * dst->y + dst->z * dst->z);
    if (newLen != 0.0f) {
        origLen = (origLen * 0.75f) / newLen + 0.25f;
        dst->x *= origLen;
        dst->y *= origLen;
        dst->z *= origLen;
    }
}

/* Reflects vector src across surface normal norm into dst and rescales dst to match src's original length. */
void FullReflectTest(NUVEC *norm, NUVEC *src, NUVEC *dst) {
    float dot;
    float origLen;
    float newLen;

    dot = norm->x * -src->x + norm->y * -src->y + norm->z * -src->z;
    origLen = NuFsqrt(src->x * src->x + src->y * src->y + src->z * src->z);
    dst->x = norm->x * dot * 2.0f + src->x;
    dst->y = norm->y * dot * 2.0f + src->y;
    dst->z = norm->z * dot * 2.0f + src->z;
    newLen = NuFsqrt(dst->x * dst->x + dst->y * dst->y + dst->z * dst->z);
    if (newLen != 0.0f) {
        origLen /= newLen;
        dst->x *= origLen;
        dst->y *= origLen;
        dst->z *= origLen;
    }
}

/* Copies TerI->hitPoly into TerrPolyInfo and updates TerrPoly and TerrPolyObj for polygon hits. */
void TerrainMoveImpactData(void) {
    switch (TerI->hitType) {
    case TER_HIT_NONE:
    case TER_HIT_SPHERE:
    case TER_HIT_SPHERE | TER_HIT_OVERLAP:
        break;
    case TER_HIT_FACE:
    case TER_HIT_EDGE:
    case TER_HIT_VERTEX:
    case TER_HIT_FACE | TER_HIT_OVERLAP:
    case TER_HIT_EDGE | TER_HIT_OVERLAP:
    case TER_HIT_VERTEX | TER_HIT_OVERLAP:
        if (TerI->hitItem != -1) {
            TerrPolyInfo = *TerI->hitPoly;
            TerrPoly = &TerrPolyInfo;
            TerrPolyObj = TerI->hitItem;
        }
        break;
    }
}

/* Attaches or updates the active CurTrackInfo slot for a platform contact, zeroing vertical move and velocity on new attachment. */
void PlatformConnect(char *trackId, NUVEC *move, NUVEC *vel, int platIdx) {
    if (CurTrackInfo != NULL) {
        CurTrackInfo->platformTimer = 4;
        CurTrackInfo->platIdx = platIdx;
        CurTrackInfo->flags |= 1;
    } else {
        CurTrackInfo = AllocTerrId();
        if (CurTrackInfo != NULL) {
            move->y = 0.0f;
            CurTrackInfo->trackId = trackId;
            CurTrackInfo->flags |= 1;
            CurTrackInfo->platIdx = platIdx;
            CurTrackInfo->platformTimer = 4;
            vel->y = 0.0f;
        }
    }
}

/* Empty stub called when leaving a platform (guess). */
void OffPlat(void) {
}
