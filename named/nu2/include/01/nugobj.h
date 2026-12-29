#ifndef NUGOBJ_H
#define NUGOBJ_H

#include "nu2.h"

/* Our name for the two halves of a star GIF tag. VIF UNPACK leaves the
 * destination word aligned, so the tag must be emitted one word at a time. */
typedef union {
    sceGifTag tag;
    u_long halves[2];
    u_int words[4];
} NuStarTag;

void NuGobjDestroy(NUGOBJ *obj);
void NuGobjCalcFaceOnDims(NUGOBJ *obj);
void NuGobjCalcDims(NUGOBJ *obj);
void NuGeomDestroy(NUGEOM *geom);
void NuFaceOnGeomDestroy(NUFACEONGEOM *geom);
void NuPrimDestroy(NUPRIM *prim);
void NuPrimCalcPlanes(NUPRIM *prim, NUGEOM *geom);
/* Parameter order is a guess. Count arrives in a0 and radius in f12. */
NUSTARFIELD *NuCreateStarfield(int count, float radius);
void NuGobjClose(void);
NUGOBJ *NuGobjCreate(void);
void NuGobjAddGeom(NUGOBJ *obj, NUGEOM *geom);
void NuGobjAddFaceOnGeom(NUGOBJ *obj, NUFACEONGEOM *geom);
void NuGobjCalcPlanes(NUGOBJ *obj);
int NuGobjApplyCrossFade(NUGOBJ *obj, short blend, int count, NUCOLOURREF **cursor);
NUGEOM *NuGeomCreate(void);
NUFACEONGEOM *NuFaceOnGeomCreate(void);
void NuGeomCalcPlanes(NUGEOM *geom);
void NuGeomAddPrim(NUGEOM *geom, NUPRIM *prim);
void NuGeomAddSkin(NUGEOM *geom, NUSKIN *skin);
NUPRIM *NuPrimCreate(int count, NUPRIMTYPE type);
int NuVtxStride(NUVTXTYPE type);
int NuPrimStride(NUPRIMTYPE type);
void NuGobjSetRenderPlane(NUGOBJ *obj, int plane);

void NuPs2DestroyRenderStream(NUGOBJ *obj);
int NuGobjColourBlendGobj(NUCOLOURREF *ref, short blend, int count, NUCOLOURREF **cursor);

#endif
