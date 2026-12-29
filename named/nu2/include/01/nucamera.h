#ifndef NUCAMERA_H
#define NUCAMERA_H

#include "nu2.h"

/* Our names for the state record, its fields and the clipping bits. */
#define NU_CAMERA_STATES 16

typedef struct {
    NUCAMERA camera;
    NUMTX view, projection, scaling, viewProjection;
    NUMTX scissorClip, viewportClip, projectionClip;
    NUMTX viewProjectionScale, projectionScale;
    NUCAMFX effect;
    float zx, zy, zxs, zys;
} NuCameraState;

enum {
    NU_CLIP_LEFT = 1, NU_CLIP_RIGHT = 2,
    NU_CLIP_TOP = 4, NU_CLIP_BOTTOM = 8,
    NU_CLIP_FAR = 16, NU_CLIP_NEAR = 32,
    NU_CLIP_VIEWPORT = 0x3f, NU_CLIP_SCISSOR = 0x3f00
};

/* Our names for the outcomes of a box test. */
enum {
    NU_EXTENTS_OUTSIDE = 0,
    NU_EXTENTS_INSIDE = 1,
    NU_EXTENTS_CLIPPED = 2
};

extern float vw, vh, sw, sh;
extern float nucamera_farclip_hack;
extern NUCAMERA global_camera;

void NuMtxMulVU0(NUMTX *dst, NUMTX *a, NUMTX *b);
void NuMtxInvVU0(NUMTX *dst, NUMTX *src);
void NuMtxScaleVU0(NUMTX *m, NUVEC *scale);
void NuVec4MtxTransform(NUVEC4 *dst, NUVEC *src, NUMTX *m);
void NuVec4MtxTransformHVU0(NUVEC4 *dst, NUVEC4 *src, NUMTX *m);
int NuVecClipTestPointVU0(NUVEC *point, NUMTX *m);

void NuCameraDestroy(NUCAMERA *camera);
void NuCameraSetVPortClipMtx(NUMTX *dst, NUMTX *view, NUCAMERA *camera, int reuse);
void NuCameraSetScissorClipMtx(NUMTX *dst, NUMTX *view, NUCAMERA *camera, int reuse);
void NuCameraRayCast(NUVEC *dir, float x, float y);
void NuCameraSetEx(NUCAMERA *camera, int reuse);
int NuCameraSaveState(void);
void NuCameraRestoreState(int id);
void NuCameraUnlock(void);
void NuCameraSetProjectionMtx(NUMTX *m, float fov, float aspect, float nearclip, float farclip);
void NuCameraClearStateBuffer(void);
void NuCameraSetReflect(NUCAMERA *camera, NUREFLECT *reflect);
void NuCameraSetAxes(NUVEC *axes);
void NuCameraGetAxes(NUVEC *axes);
NUCAMERA *NuCameraGetCam(void);
NUMTX *NuCameraGetMtx(void);
NUMTX *NuCameraGetViewMtx(void);
NUMTX *NuCameraGetProjectionMtx(void);
NUMTX *NuCameraGetScalingMtx(void);
NUMTX *NuCameraGetVPCSMtx(void);
NUMTX *NuCameraGetPCMtx(void);
NUMTX *NuCameraGetPCSMtx(void);
NUMTX *NuCameraGetVPCMtx(void);
void NuCameraGetClipMtx(NUMTX *viewport, NUMTX *scissor);
void NuCameraTransformView(NUVEC *d, NUVEC *v, int n, NUMTX *m);
void NuCameraTransformPerspective(NUVEC *d, NUVEC *v, int n, NUMTX *m);
void NuCameraTransformScreenClip(NUVEC *d, NUVEC *v, int n, NUMTX *m);
void NuCameraTransformScreen(NUVEC *d, NUVEC *v, int n, NUMTX *m);
void NuCameraTransformScreenVU0(NUVEC4 *d, NUVEC4 *v, int n, NUMTX *m);
int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *world);
int NuCameraClipTestPoints(NUVEC *points, int n, NUMTX *m);
int NuCameraClipTestSphere(NUVEC *centre, float radius, NUMTX *m);
float NuCameraDistSqr(NUVEC *point);
float NuCameraDist(NUVEC *point);
void NuCameraGetTrans(NUVEC *pos);
void NuCameraGetClippingRatios(float *x, float *y);
int NuCameraClipTestPointVport(NUVEC *point);
int NuCameraClipTestPointScissor(NUVEC *point);
NUMTX *NuCameraGetClipPlanes(void);
void NuCameraLock(int lock);
void NuCameraGet(NUCAMERA *camera);
void NuCameraTransformScissorClip(NUVEC *d, NUVEC *v, int n, NUMTX *m);

#endif
