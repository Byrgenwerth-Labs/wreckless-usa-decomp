#ifndef NUMTL_H
#define NUMTL_H

#include "nu2.h"

#define NU_RENDER_PLANES 24
#define MTL_PLANE_MASK ((1 << NU_RENDER_PLANES) - 1)

/* Our names for material constants. Filter and lighting names are guesses. */
enum { MTL_UV_OFF, MTL_UV_SET, MTL_UV_SCROLL, MTL_UV_SIN, MTL_UV_COS };
enum { MTL_PRE_STATE = 1, MTL_POST_STATE, MTL_POST_DRAW };
enum { MTL_PRI_AT_LEAST, MTL_PRI_GREATER, MTL_PRI_EQUAL };
enum { MTL_FILTER_LINEAR = 1, MTL_FILTER_MIPMAP };
enum { MTL_FAIL_FRAME = 1, MTL_FAIL_RGB = 3 };
#define MTL_TEST_GEQUAL 5
#define MTL_DEFAULT_LOD_BIAS (-90)
#define MTL_GREY_LOD_BIAS (-100)
#define MTL_ALPHA_REF 0x7f
#define MTL_MAX_ALPHA_REF 0xff
#define MTL_LAST_PRIORITY 0x7fff
#define MTL_NO_TEXTURE (-1)
#define MTL_UNLIT 2
#define MTL_UV_SCALE 4096.0f
#define MTL_UV_FIXED_BASE 9

extern int numtl_lighting_disabled;
extern int numtl_force_colour, numtl_force_mtlsize, numtl_force_lit, numtl_force_mipmap;
extern int global_default_normalmap_tid;
extern int numtl_sortpri_pre_glass, numtl_sortpri_glass, numtl_sortpri_environment;
extern int numtl_sortpri_bump_map, numtl_sortpri_fur, numtl_sortpri_water_refraction;
extern int numtl_sortpri_water_specular, numtl_sortpri_specular;
extern int nurenderplane_water;
extern NUMTLREADEVENTFN *NuMtlReadEvent;
extern NUMTL *numtl_defaultmtl2d, *numtl_defaultmtl3d;
extern int tidfind, tidreplace;

void NuDisableVBlank(void);
void NuEnableVBlank(void);

void NuRndrCopyScreenFree(void);
void NuMtlBuildRenderList(int planeMask);
NUMTL *NuMtlRead(NUFILE file);
void NuMtlInitialiseRenderPlaneCallbacks(void);
void NuMtlInitialisePriCallBacks(void);
int NuMtlRemovePriCallBack(NUMTLPRICBINFO *info);
void NuMtlInitEx(VARIPTR *buffer, int count);
void NuMtlRelease(void);
NUMTL *NuMtlCreateEx(int count, int plane);
void NuMtlRemove(NUMTL *mtl);
NUMTL *NuMtlIterate(int first);
void NuMtlUpdateEx(NUMTL *mtl, int flags);
void NuMtlAddEx(NUMTL *mtl, int plane);
void NuMtlAdd(NUMTL *mtl);
void NuMtlDetachMtl(NUMTL *mtl);
void NuMtlSetRenderPlane(NUMTL *mtl, int plane);
void NuMtlSetRenderPlaneOrder(int plane, int order);
void NuMtlGetRenderPlaneDrawOrders(unsigned char *order, int count);
void NuMtlGetRenderPlanesInDrawOrder(unsigned char *planes, int count);
int NuMtlAddPriCallBack(NUMTLPRICBINFO *info, unsigned int mask);
void NuMtlAddRenderPlaneBeginCallBack(NURPCBINFO *info, int plane);
void NuMtlAddRenderPlaneEndCallBack(NURPCBINFO *info, int plane);
void NuMtlRemoveRenderPlaneCallBack(NURPCBINFO *info);
int NuMtlValid(NUMTL *mtl);
int NuMtlGetSysBuffSize(int count);
void NuMtlClose(void);
int NuMtlWrite(NUFILE file, NUMTL *mtl);
NUMTLREADEVENTFN *NuMtlReadEventSetHandler(NUMTLREADEVENTFN *handler);
sceDmaTag *NuMtlGetStateBlockDma(NUMTL *mtl);
int NuMtlGetZupd(NUMTL *mtl);
void NuMtlAppendMtl(NUMTL *mtl, NUMTL *next);
int NuMtlSetCurrentRenderPlane(int plane);
void NuMtlCheckRenderList(void);
void NuMtlSetRenderPlaneBefore(int plane, int other);
void NuMtlSetRenderPlaneAfter(int plane, int other);
void breakout(void);

#endif
