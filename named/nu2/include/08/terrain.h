#ifndef NU2_TERRAIN_H
#define NU2_TERRAIN_H

#include "nu2.h"

/* The names for the terrain records and fields in this header are ours. */

/* Our name for the flags copied as one word from a terrain entry. */
typedef struct {
    unsigned int rotating : 1;
    unsigned int reserved : 31;
} TerItemFlags;

/* Our names for terrain file and scan constants. */
#define TER_WALL_MAGIC 0x12345678
#define TER_WALL_NO_BOUNDS 2147483648.0f
#define TER_MAX_ITEMS 2048
#define TER_MAX_PLATFORMS 180
#define TER_PLATFORM_CELL 256
#define TER_PICKUP_IDS 128
#define TER_PICKUP_SLOTS 32
#define TER_GRID_SIDE 7
#define TER_MAX_TRACKS 4
#define TER_MAX_CALLBACKS 8
#define TER_MAX_SPHERES 16
#define TER_MAX_GRID_ENTRIES 4096
#define TER_MAX_ACTIVE_PLATFORMS 72
#define TER_MAX_WALL_SEGMENTS 64
#define TER_MAX_TEMP_PLATFORMS 16
#define TER_CHUNK_WALL 2
#define TER_CHUNK_CRASH 3
#define TER_POLY_SCAN_MASK 0x40
#define TER_POLY_CRUSH_MASK 0x80
#define TER_SCAN_RANGE 0
#define TER_SCAN_SWEPT 1
#define TER_PLATFORM_SCRATCH_BYTES 0xd0
#define TER_SCAN_SLOTS 512
#define TER_SCAN_LIMIT (TER_SCAN_SLOTS - 3)
#define TER_SCAN_RESERVE 100
#define TER_CACHE_SLOTS 16
#define TER_CACHE_LIFETIME 8
#define TER_CACHE_REFRESH_AGE 6
#define TER_TRIANGLE_THRESHOLD 65535.0f
#define TER_DEBUG_POLY_MARK 0x6f
#define TER_WALL_GROUP_SIZE 16
#define TER_NO_HEIGHT 2000000.0f
#define TER_SINGLE_TRIANGLE 65536.0f

/* TerInfo.hitType combines the contact kind with an initial overlap bit. */
#define TER_HIT_NONE 0
#define TER_HIT_FACE 1
#define TER_HIT_EDGE 2
#define TER_HIT_VERTEX 3
#define TER_HIT_SPHERE 4
#define TER_HIT_KIND_MASK 0xf
#define TER_HIT_OVERLAP 0x10

/* Edges in TerrainPolyEdge are ordered pairs of polygon vertex indices. */
#define TER_EDGE_01 1
#define TER_EDGE_12 2
#define TER_EDGE_20 3
#define TER_EDGE_13 4
#define TER_EDGE_32 5

/* Bits accumulated in terrhitflags during a movement step. */
#define TER_CONTACT_WALL 1
#define TER_CONTACT_GROUND 2
#define TER_CONTACT_SPHERE 4
#define TER_CONTACT_NONPLATFORM_WALL 0x10

typedef struct {
    int hdrOffset;          /* 0x00: offset to TerFileHeader in 16-bit halfwords */
} TerFilePrefix;

typedef struct {
    int size;               /* 0x00: chunk size in 16-bit halfwords */
    NUVEC pos;              /* 0x04: chunk world position */
    short type;             /* 0x10: chunk type (0=static, 1=platform, 2=wall spline, 3=crashdata) */
    short instId;           /* 0x12: scene instance index for platform chunks */
    char pad14[0x14];       /* 0x14 */
    TerItemFlags flags;     /* 0x28: chunk flags */
    short pad2c;            /* 0x2c */
    short id;               /* 0x2e: terrain or pickup identifier */
    int pad30;              /* 0x30 */
} TerFileEntry;             /* 0x34 bytes */

typedef struct {
    short count;            /* 0x00: number of chunk entries */
    short version;          /* 0x02: terrain format version / flags */
    TerFileEntry entries[1];/* 0x04 */
} TerFileHeader;

/* A link replaces the magic word just before the segment count. */
typedef struct TerWallSpline {
    unsigned short count;   /* 0x00: number of segments */
    short pad02;            /* 0x02 */
    NUVEC pts[1];           /* 0x04: 2D XZ points; y holds chunk bounds or 2^31 sentinel */
} TerWallSpline;

/* Our name for the link word immediately preceding a wall spline. */
typedef union {
    int magic;
    TerWallSpline *next;
} TerWallLink;

typedef struct {
    TerWallLink link;
    TerWallSpline spline;
} TerWallSplineChunk;

typedef struct {
    short id;               /* 0x00: negative terminates the group list */
    short numPolys;         /* 0x02 */
    float minX;             /* 0x04 */
    float maxX;             /* 0x08 */
    float minZ;             /* 0x0c */
    float maxZ;             /* 0x10 */
} TerGroup;                 /* 0x14 bytes */

/* Our name for the four attributes that travel together in a scaled polygon. */
typedef union {
    struct {
        unsigned char surface;
        unsigned char extra;
        unsigned char flags2;
        unsigned char flags3;
    } bytes;
    int word;
} TerPolyAttr;

typedef struct {
    float minX;             /* 0x00 */
    float maxX;             /* 0x04 */
    float minY;             /* 0x08 */
    float maxY;             /* 0x0c */
    float minZ;             /* 0x10 */
    float maxZ;             /* 0x14 */
    NUVEC v[4];             /* 0x18 */
    NUVEC norm[2];          /* 0x48 */
    TerPolyAttr attr;       /* 0x60 */
} TerPoly;                  /* 0x64 bytes */

typedef enum {
    TER_ITEM_NONE = -1,
    TER_ITEM_STATIC = 0,
    TER_ITEM_PLATFORM = 1
} TerItemType;

typedef struct {
    NUVEC pos;              /* 0x00 */
    short *data;            /* 0x0c */
    NUVEC min;              /* 0x10 */
    NUVEC max;              /* 0x1c */
    TerItemFlags flags;     /* 0x28 */
    TerItemType type;       /* 0x2c */
    short instId;           /* 0x30 */
    short id;               /* 0x32 */
    float radiusSqr;        /* 0x34 */
} TerItem;                  /* 0x38 bytes */

typedef struct {
    NUMTX oldMtx;           /* 0x00 */
    NUMTX *mtx;             /* 0x40 */
    NUMTX *mtx44;           /* 0x44: second matrix pointer (guess), only cleared here */
    short terrIdx;          /* 0x48 */
    short instId;           /* 0x4a */
    unsigned int flag0 : 1; /* 0x4c */
    unsigned int flag1 : 1; /* 0x4c */
    unsigned int pad4c : 30;/* 0x4c */
    short bounceCnt;        /* 0x50 */
    short pad52;            /* 0x52 */
    float bounceForce;      /* 0x54: bounce force (guess) */
    float bounceOffset;     /* 0x58: bounce displacement (guess) */
    float bounceVelocity;   /* 0x5c: bounce velocity (guess) */
    float bounceSpring;     /* 0x60: bounce spring constant (guess) */
    float bounceDamping;    /* 0x64: bounce damping (guess) */
    NUINSTFLAGS *instFlags; /* 0x68 */
} TerPlatform;              /* 0x6c bytes */

typedef struct {
    void (*func)(void *);   /* 0x00 */
    void *arg;              /* 0x04 */
} TerPlatCallback;          /* 0x08 bytes */

typedef struct {
    short start;            /* 0x00 */
    short count;            /* 0x02 */
    float minX;             /* 0x04 */
    float minZ;             /* 0x08 */
    float maxX;             /* 0x0c */
    float maxZ;             /* 0x10 */
} TerGridCell;              /* 0x14 bytes */

typedef struct {
    char *trackId;          /* 0x00: tracked object groundFlags pointer / ID (guess) */
    short platIdx;          /* 0x04: platform instance index (guess) */
    unsigned short flags;   /* 0x06: tracking flags (bit 0 = on platform) (guess) */
    short platformTimer;    /* 0x08: platform contact timer (guess) */
    short wallTimer;        /* 0x0a: wall contact timer (guess) */
    NUVEC wallNorm;         /* 0x0c: last wall impact normal (guess) */
} TerTrackInfo;             /* 0x18 bytes */

typedef union {
    int val;
    TerPoly *poly;
    NUVEC *vec;
    struct {
        short count;
        short itemIdx;
    } hdr;
} TerScanSlot;              /* 0x04 bytes */

typedef struct {
    NUVEC pos;              /* 0x00 */
    char pad0c[0x0c];       /* 0x0c */
    short age;              /* 0x18: remaining cache lifetime (guess) */
    short pad1a;            /* 0x1a */
    int firstHeader;        /* 0x1c: first packed count and item index */
    TerScanSlot polys[TER_SCAN_SLOTS - 1]; /* 0x20 */
} TerScanCache;             /* 0x81c bytes */

typedef struct {
    TerItem *items;             /* 0x0000 */
    TerPlatform platforms[TER_MAX_PLATFORMS]; /* 0x0004 */
    short activePlats[TER_MAX_ACTIVE_PLATFORMS]; /* 0x4bf4 */
    int numActivePlats;         /* 0x4c84 */
    NUVEC camMin;               /* 0x4c88 */
    NUVEC camMax;               /* 0x4c94 */
    TerWallSpline *wallSplines; /* 0x4ca0 */
    short numTerr;              /* 0x4ca4 */
    short version;              /* 0x4ca6 */
    int numGridEntries;         /* 0x4ca8 */
    int numDelPlats;            /* 0x4cac */
    short delPlatIds[TER_MAX_TEMP_PLATFORMS];       /* 0x4cb0 */
    TerTrackInfo tracks[TER_MAX_TRACKS]; /* 0x4cd0 */
    TerGridCell cells[TER_PLATFORM_CELL + 1]; /* 0x4d30 */
    int minY;                   /* 0x6144 */
    int numCells;               /* 0x6148 */
    short gridIndices[TER_MAX_GRID_ENTRIES]; /* 0x614c */
    TerScanCache scanCache[TER_CACHE_SLOTS + 1]; /* 0x814c */
} TerrainData;                  /* 0x10b28 bytes */

typedef struct {
    TerItem *items;             /* 0x000 */
    TerItem *instItems;         /* 0x004 */
    int numTerr;                /* 0x008 */
    short idMap[TER_PICKUP_IDS]; /* 0x00c */
    TerPlatform platforms[TER_PICKUP_SLOTS];  /* 0x10c */
    TerWallSpline *wallSplines; /* 0xe8c */
} TerrainPickupData;

/* Our name for a collision sphere entry in SphereData. */
typedef struct {
    NUVEC pos;                  /* 0x00 */
    float radius;               /* 0x0c */
} TerSphere;                    /* 0x10 bytes */

/* Our name for the terrain scan/rotation working state pointed to by TerI. */
typedef struct {
    NUVEC startPos;             /* 0x00: saved/cast position (guess) */
    NUVEC startMove;            /* 0x0c: saved movement vector (guess) */
    NUVEC pos;                  /* 0x18 */
    NUVEC move;                 /* 0x24 */
    unsigned char scanMode;     /* 0x30: scan bounds mode (1=tight AABB, else=sphere range) (guess) */
    unsigned char wallHit;      /* 0x31: steep/wall flag of hit triangle (guess) */
    short field32;              /* 0x32: unknown short copied in TerrainPlatformEmbedded (guess) */
    float minMove;          /* 0x34: movement threshold (guess) */
    float moveXZLen;            /* 0x38: horizontal movement length in XZ (guess) */
    char *trackId;              /* 0x3c: groundFlags pointer / object ID for CurTrackInfo tracking (guess) */
    float rotX;                 /* 0x40 */
    float rotY;                 /* 0x44 */
    float moveLen;              /* 0x48 */
    float yOffset;              /* 0x4c: sphere radius / vertical offset applied in DeRotatePoint (guess) */
    float radiusSqr;            /* 0x50: squared sphere radius (guess) */
    float invRadius;            /* 0x54: reciprocal of sphere radius (guess) */
    float sphereYOffScale;      /* 0x58: sphere radius Y-bias scale for DeRotatePoint (guess) */
    float sphereYScaleSqr;      /* 0x5c: squared sphereYOffScale for normal renormalization (guess) */
    float sphereYScale;         /* 0x60: vertical scale applied to SphereData entries (guess) */
    float invSphereYScaleSqr;   /* 0x64: squared sphereYScale for world normal renormalization (guess) */
    short hitItem;              /* 0x68: CurTerr->items index of closest hit, or -1 (guess) */
    short pad6a;                /* 0x6a */
    NUVEC relPos;               /* 0x6c: terrain-local origin for DeRotateTerrain (guess) */
    NUVEC relEnd;               /* 0x78: terrain-local movement endpoint (guess) */
    unsigned char hitType;      /* 0x84: hit type (1=face, 2=edge, 3=vertex, 4=sphere, +0x10=overlap) (guess) */
    unsigned char hitEdge;      /* 0x85: hit polygon edge index (guess) */
    short field86;              /* 0x86: platform hit index reset to -1 in ScanTerrain (guess) */
    TerScanSlot *platScanStart; /* 0x88: start of platform entries in scanBuf (guess) */
    TerPoly *hitPoly;           /* 0x8c: closest hit polygon (guess) */
    float hitTime;              /* 0x90: parametric time [0..1] of closest hit (guess) */
    float hitTimeBias;          /* 0x94: parametric backoff subtracted from hitTime on impact (guess) */
    float planeBias;            /* 0x98: extra plane distance threshold for endpoint test (guess) */
    NUVEC hitNorm;              /* 0x9c: normal of closest hit (guess) */
    NUVEC worldNorm;            /* 0xa8: Y-unscaled world normal of closest hit (guess) */
    NUVEC platPos;              /* 0xb4: platform target/candidate position (guess) */
    NUVEC platNorm;             /* 0xc0: saved platform position / move-check hit normal (guess) */
    char padcc[0x18];           /* 0xcc */
    NUVEC rotV[4];              /* 0xe4 */
    char pad114[0x1c];          /* 0x114 */
    TerScanSlot scanBuf[TER_SCAN_SLOTS];   /* 0x130 */
} TerInfo;                      /* 0x930 bytes */

extern int nufile_buffering_enabled;
extern NUCAMERA global_camera;
extern void *crashdata;
extern int PlatImpactId;
extern int curSphereter;
extern int curPickInst;
extern TerPoly *TerrPoly;
extern int platinrange;
extern TerPoly *ShadPoly;
extern TerPoly *EShadPoly;
extern TerPoly *ShadRoofPoly;
extern TerPoly *EShadRoofPoly;
extern NUVEC EShadNorm;
extern float EShadY;
extern NUVEC ShadRoofNorm;
extern NUVEC EShadRoofNorm;
extern float ShadRoofY;
extern float EShadRoofY;
extern short castnum;
extern short ecastnum;
extern short castroofnum;
extern short ecastroofnum;
extern short shadhit;
extern short eshadhit;
extern short shadroofhit;
extern short eshadroofhit;
extern int terraincnt;
extern TerrShapeType *TerrShape;
extern int TerrShapeAdjCnt;
extern TerrainData *CurTerr;
extern TerrainPickupData *PickupTerr;
extern int PlatCodeCallback;
extern TerPlatCallback PlatCallback[TER_MAX_CALLBACKS];
extern int cntrots;
extern NUVEC WallSplList[2 * TER_MAX_WALL_SEGMENTS];
extern int WallSplCount;
extern TerInfo *TerI;
extern TerPoly *ScaleTerrain;
extern TerPoly ScaleTerrainT1[];
extern TerPoly ScaleTerrainT2[];
extern TerScanSlot *TempStackPtr;
#define TEMP_STACK_SIZE 2048
extern TerScanSlot TempScanStack[TEMP_STACK_SIZE];
/* Both handle builders use the same byte displacement in all three releases.
 * This limit lies past the 8192-byte array and does not prevent overflow. */
#define TER_SCAN_END ((unsigned int)TempScanStack + 0x4a6f8)
#define TER_SCAN_LAST_START (TER_SCAN_END - TER_SCAN_RESERVE * sizeof(TerScanSlot))
extern NUMTX tertempmat;
extern NUVEC4 tertempvec4;
extern TerScanSlot *TerrOverRideScan;
extern int TerrPlatDis;
extern int PlatCrush;
extern int plathitid;
extern TerSphere SphereData[TER_MAX_SPHERES];
extern TerPoly TerrPolyInfo;
extern int TerrPolyObj;
extern int terrhitflags;
extern float wallover;
extern TerTrackInfo *CurTrackInfo;
extern NUVEC TerrWallNorm;
extern NUVEC PlatImpactNorm;
extern TerPoly PlatImpactTer;

void *NuScratchAlloc32(int size);
void NuScratchRelease(void);
int PadRecPtr(void);
void NuMtxInvRSS(NUMTX *d, NUMTX *m);
void NuVec4MtxTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformVU0x4(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformVU0x2(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuRndrLine3dDbg(float x1, float y1, float z1, float x2, float y2, float z2, int colour);
int NewPlatInst(NUMTX *mtx, int instId);
int NewPlatPickupInst(NUMTX *mtx, int pickupId);
int DeletePlatinst(int id);
TerScanSlot *NewScanHandelFull(NUVEC *pos, NUVEC *move, float radius, int scanPlats, int mask);
TerScanSlot *NewScanHandelSubset(TerScanSlot *scan, NUVEC *pos, NUVEC *move, float radius, int mask);
TerScanSlot *NewScanHandel(NUVEC *pos, NUVEC *move, float radius, int scanPlats, TerScanSlot *scan);
int ReadTerrain(char *name, int startIndex, short **buffer, TerrainData *terr);
int ReadTerrainPickup(char *name, short **buffer, TerrainPickupData *pickup);
void terrainpickupinit(char *name, short **buffer);
void TerrDraw(TerPoly *poly, short itemIdx);
void TerrDrawSitu(TerPoly *poly, NUVEC *pos);
void TerrDrawPlat(TerPoly *poly, short itemIdx);
void TerrDrawPlatCol(TerPoly *poly, short itemIdx, int col);
void SphereDraw(NUVEC *pos, float radius, float yScale);
void DrawWallSpline(float y);
void DerotateMovementVector(void);
void RotateVec(NUVEC *src, NUVEC *dst);
void RotateTerrain(TerPoly *poly);
void DeRotateTerrain(TerPoly *poly);
void DeRotatePoint(NUVEC *pt);
int InsidePolLines(NUVEC *norm, float px, float py, float pz, float ax, float ay, float az, float bx, float by, float bz);
void NewScan(NUVEC *pos, int mask, int scanPlats);
void NewScanRot(NUVEC *pos, int mask);
float NewCast(NUVEC *pos, float maxHeight);
int CheckCylinder(int v0, int v1, int *vertMask, int clearMask);
int CheckSphere(int vIdx);
int CheckSphereTer(NUVEC *pos, float radius);
int HitPoly(float d0Start, float d0End, float d1Start, float d1End, TerPoly *poly);
int HitWallSpline(void);
int HitTerrain(void);
int HitTerrPoly(TerPoly *poly, int itemIdx);
void ScanTerrain(int scanPlats, int mask, int flags2Mask);
void TerrainImpactNorm(void);
void RayImpact(NUVEC *ray);
void TerrainImpact(NUVEC *outPos, NUVEC *vel, char *groundFlags);
int TerrainImpactPlatform(char *groundFlags);
int TerrainPlatformMoveCheck(NUVEC *pos, NUVEC *norm, int platIdx, int resolve, int keepMasked);
int TerrainPlatformEmbedded(NUVEC *vel);
void StorePlatImpact(void);
int PlatformChecks(int steps, NUVEC *vel);
int AddPickupTerrRot(int id, NUMTX *mtx, NUMTX *oldMtx, int rot);
void NewTerrain(NUVEC *pos, NUVEC *vel, float minMove, float radius, unsigned char *groundFlags, int field32, int flags2Mask);
void TerrainSideClamp(NUVEC *dir, NUVEC *pos);
int TerrShapeSideStep(NUVEC *pos, NUVEC *vel, char *flags);
void CubeImpact(NUMTX *mtx, NUMTX *oldMtx, NUVEC *norm, NUVEC *outPos, float scale);
void TerrainWallSideSlide(NUVEC *vel, char *groundFlags, int angle, float speed, float yScale);
void NewTerrainScaleY(NUVEC *pos, NUVEC *vel, unsigned char *groundFlags, int field32,
                      float minMove, float radius, float yScale, int snapDown, int flags);
void TerrainPolyEdge(NUVEC *v0, NUVEC *v1);
int NewRayCastMask(NUVEC *start, NUVEC *ray, float radius, int mask, int flags);
int NewRayCastSet(NUVEC *start, NUVEC *ray, float radius, int scanPlats, int flags,
                  float hitTimeBias, float planeBias);
int NewRayCastSetMask(NUVEC *start, NUVEC *ray, float radius, int scanPlats, int mask,
                      int flags, float hitTimeBias, float planeBias);
void ScanTerrainHandel(int mask, TerScanSlot *scan);
int NewRayCastSetHandel(NUVEC *start, NUVEC *ray, float radius, TerScanSlot *scan, int mask,
                        float hitTimeBias, float planeBias);
int TerrainTrackBack(NUVEC *pos, NUVEC *dir, float radius, NUVEC *outPos, float hitTimeBias);
void ScanTerrainPlatform(int itemIdx, int mask);
int NewRayCastPlatForm(NUVEC *start, NUVEC *ray, float radius, int platIdx, int mask, float hitTimeBias);
void TerrShowCamTerr(void);
void DrawHitTerrain(void);
void *TerrainGetCur(void);
void AddCollisionSphere(NUVEC *pos, float radius);
void AddPickupTerr(int id, NUVEC *pos);
void NewTerrAxisFreedom(TerrShapeType *shape, NUVEC *pos);
void NewShapeInit(TerrShapeType *shape);
void *CrashDataPtr(void);
void noterraininit(void);
int TerrainInfo(void);
int TerrainInfoExtra(void);
int ShadowRoofInfo(void);
int EShadowRoofInfo(void);
void ShadowDir(NUVEC *dir);
int EShadowInfo(void);
int CheckForPlatInst(int instId);
void ReassignPickupInst(int platIdx, int pickupId);
int FindPlatInst(int instId);
void PlatOnOff(int platIdx, int on);
void UpdatePlatinst(int platIdx, NUMTX *mtx);
void PlatInstRotate(int platIdx, int rotate);
void PlatInstBounce(int platIdx, float force, float spring, float damping);
int PlatInstGetHit(int platIdx);
void PlatInstCenter(int platIdx, NUVEC *center);
int PlatImpactInfo(NUVEC *norm, int *surface, int *extra);
int PlatformCrush(void);
void TerrainPlatGetMtx(int platIdx, NUMTX **oldMtx, NUMTX **mtx);
int TerrainPlatId(void);
void TerrainTrackFlush(void);
void NewScanInit(void);
void NewRaySetDisablePalt(int platIdx);
void DrawPlatform(int platIdx);
void TerrainWallAng(float ang);
void PlatformUpdateCallback(void (*func)(void *), void *arg);
void FullDeflect(NUVEC *norm, NUVEC *src, NUVEC *dst);
void FullReflect(NUVEC *norm, NUVEC *src, NUVEC *dst);
void TerrFlush(void);
void DrawMSitu(int itemIdx);
int InsideLineF(float px, float py, float x1, float y1, float x2, float y2);
TerTrackInfo *ScanTerrId(void *id);
TerTrackInfo *AllocTerrId(void);
NUVEC TerCrossProduct(NUVEC *a, NUVEC *b);
int FullDeflectTest(NUVEC *norm, NUVEC *src, NUVEC *dst);
void FullDeflectSize(NUVEC *norm, NUVEC *src, NUVEC *dst);
void FullReflectTest(NUVEC *norm, NUVEC *src, NUVEC *dst);
void TerrainMoveImpactData(void);
void PlatformConnect(char *trackId, NUVEC *move, NUVEC *vel, int platIdx);
void OffPlat(void);

#endif
