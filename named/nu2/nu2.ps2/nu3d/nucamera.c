#include "nucamera.h"
#include "nuclip.h"
#include "numtx.h"
#include "nuvport.h"
#include "nustream.h"

#define CAMERA_SOURCE "..\\nu2.ps2\\nu3d\\nucamera.c"
#define NU_CAMERA_DEFAULT_NEAR 0.15f
#define NU_CAMERA_DEFAULT_FAR 10000.0f
#define NU_CAMERA_DEFAULT_FOV 0.75f
#define NU_CAMERA_DEFAULT_ASPECT 0.75f

/* guess based on vw and vh and the sixteenth-pixel GS coordinates. */
#define NU_CAMERA_HALF_WIDTH 320.0f
#define NU_CAMERA_HALF_HEIGHT 112.0f
#define NU_CAMERA_SCREEN_LIMIT 2047.0f
#define NU_CAMERA_SUBPIXELS 16.0f
#define CAMERA_POSITION ((NUVEC *)&global_camera.mtx._30)

static NUCAMFX camfx = NUCAMFX_NONE;
static NUVEC cam_axes = { 1.0f, 1.0f, 1.0f };
static int cam_state_count = 0;
static int prev_lock = 0;

float vw = NU_CAMERA_HALF_WIDTH, vh = NU_CAMERA_HALF_HEIGHT;
float sw = NU_CAMERA_SCREEN_LIMIT, sh = NU_CAMERA_SCREEN_LIMIT;
float nucamera_farclip_hack = 0.1f;
NUCAMERA global_camera __attribute__((aligned(16))) = { 0 };

static NUREFLECT global_reflect;
static float zx, zy, zxs, zys;
/* The VU0 matrix loads require quadword alignment. */
static NUMTX __attribute__((aligned(16))) vmtx, pmtx, smtx, vpmtx;
static NUMTX __attribute__((aligned(16))) vpc_sci_mtx, vpc_vport_mtx, pc_vport_mtx;
static NUMTX __attribute__((aligned(16))) vpsmtx, psmtx, clip_planes;
static NuCameraState cam_state[NU_CAMERA_STATES];
static NUCAMERA cam_copy, locked_camera;

/* Free a camera if present. */
void NuCameraDestroy(NUCAMERA *camera)
{
    if (camera)
        NuMemFreeFn(camera, CAMERA_SOURCE, 96);
}

/* Build the viewport clip projection unless it can be reused, then apply the view. */
void NuCameraSetVPortClipMtx(NUMTX *dst, NUMTX *view, NUCAMERA *camera, int reuse)
{
    if (!reuse) {
        NUVIEWPORT *vp = NuVpGetCurrentViewport();
        NUANG halfAngle = camera->fov * 0.5f * NU_ANGLES_PER_RAD;
        float cotangent = COS16(halfAngle) / SIN16(halfAngle);
        float nearclip = camera->nearclip;
        float farclip = camera->farclip - nucamera_farclip_hack;
        float width = vp->clip_w * (camera->aspect * cotangent);
        float height = vp->clip_h * cotangent;

        memset(&pc_vport_mtx, 0, sizeof(NUMTX));
        pc_vport_mtx._00 = width;
        pc_vport_mtx._11 = height;
        pc_vport_mtx._22 = (farclip + nearclip) / (farclip - nearclip);
        pc_vport_mtx._23 = 1.0f;
        pc_vport_mtx._32 = -2.0f * farclip * nearclip / (farclip - nearclip);
    }
    NuMtxMulVU0(dst, view, &pc_vport_mtx);
}

/* Convert the view matrix to scissor clip space, caching the projection. */
void NuCameraSetScissorClipMtx(NUMTX *dst, NUMTX *view, NUCAMERA *camera, int reuse)
{
    static NUMTX cmtx __attribute__((aligned(16)));

    if (!reuse) {
        NUVIEWPORT *vp = NuVpGetCurrentViewport();
        NUANG halfAngle = camera->fov * 0.5f * NU_ANGLES_PER_RAD;
        float cotangent = COS16(halfAngle) / SIN16(halfAngle);
        float nearclip = camera->nearclip;
        float farclip = camera->farclip - nucamera_farclip_hack;
        float width = vp->scis_w * camera->aspect * cotangent;
        float height = vp->scis_h * cotangent;

        memset(&cmtx, 0, sizeof(NUMTX));
        cmtx._00 = width;
        cmtx._11 = height;
        cmtx._22 = (farclip + nearclip) / (farclip - nearclip);
        cmtx._23 = 1.0f;
        cmtx._32 = -2.0f * farclip * nearclip / (farclip - nearclip);
    }
    NuMtxMulVU0(dst, view, &cmtx);
}

/* Rotate a ray through the image plane into world space. */
void NuCameraRayCast(NUVEC *dir, float x, float y)
{
    dir->x = x * zx;
    dir->y = y * zy;
    dir->z = 1.0f;
    NuVecMtxRotate(dir, dir, &global_camera.mtx);
}

/* Construct the perspective matrix for a depth range of zero to one.
 * SetProjection is our name for the shared inline calculation. */
static inline void SetProjection(NUMTX *m, float fov, float aspect, float nearclip, float farclip)
{
    NUANG halfAngle = fov * 0.5f * NU_ANGLES_PER_RAD;
    float height = COS16(halfAngle) / SIN16(halfAngle);
    float width = aspect * height;
    float depth = farclip / (farclip - nearclip);

    memset(m, 0, sizeof(NUMTX));
    m->_00 = width;
    m->_11 = height;
    m->_22 = depth;
    m->_23 = 1.0f;
    m->_32 = -depth * nearclip;
}

/* Set up the view and submit it to the renderer. A view-only update
 * reuses the projection, clipping coefficients and viewport dimensions. */
void NuCameraSetEx(NUCAMERA *camera, int reuse)
{
    global_camera = *camera;
    FaceYDirStream(NuAtan2D(-global_camera.mtx._20, -global_camera.mtx._22));
    if (!reuse)
        NuVpUpdate();

    if (camfx == NUCAMFX_NONE) {
        NuMtxInvVU0(&vmtx, &global_camera.mtx);
        NuMtxScaleVU0(&vmtx, &global_camera.scale);
    } else {
        NUMTX inverseCamera, inverseReflect, flip;

        flip = numtx_identity;
        flip._11 = -1.0f;
        NuMtxInv(&inverseCamera, &global_camera.mtx);
        NuMtxInv(&inverseReflect, &global_reflect.mtx);
        vmtx = inverseReflect;
        if (camfx == NUCAMFX_REFLECT)
            NuMtxMul(&vmtx, &vmtx, &flip);
        NuMtxMul(&vmtx, &vmtx, &global_reflect.mtx);
        NuMtxMul(&vmtx, &vmtx, &inverseCamera);
    }

    if (!reuse)
        SetProjection(&pmtx, global_camera.fov, global_camera.aspect,
                      global_camera.nearclip, global_camera.farclip);
    NuCameraSetVPortClipMtx(&vpc_vport_mtx, &vmtx, &global_camera, reuse);
    NuCameraSetScissorClipMtx(&vpc_sci_mtx, &vmtx, &global_camera, reuse);
    NuVpGetScalingMtx(&smtx);
    NuMtxMulVU0(&vpmtx, &vmtx, &pmtx);
    NuMtxMulVU0(&vpsmtx, &vpmtx, &smtx);
    NuMtxMulVU0(&psmtx, &pmtx, &smtx);
    global_reflect.uvmtx = vpc_vport_mtx;

    if (!reuse) {
        NUANG halfAngle = global_camera.fov * 0.5f * NU_ANGLES_PER_RAD;
        float sine = SIN16(halfAngle);
        float cosine = COS16(halfAngle);
        float slope, normal;

        clip_planes._02 = 0.0f;
        clip_planes._12 = cosine;
        clip_planes._32 = 0.0f;
        clip_planes._03 = 0.0f;
        clip_planes._13 = -cosine;
        clip_planes._33 = 0.0f;
        clip_planes._22 = clip_planes._23 = sine;

        zy = sine / cosine;
        zx = zy / global_camera.aspect;
        slope = zy / camera->aspect;
        normal = 1.0f / NuFsqrt(slope * slope + 1.0f);
        clip_planes._00 = -normal;
        clip_planes._10 = 0.0f;
        clip_planes._20 = slope * normal;
        clip_planes._30 = 0.0f;
        clip_planes._01 = normal;
        clip_planes._11 = 0.0f;
        clip_planes._21 = slope * normal;
        clip_planes._31 = 0.0f;
        zxs = zx * (NU_CAMERA_HALF_WIDTH * NU_CAMERA_SUBPIXELS);
        zys = zy * (NU_CAMERA_HALF_HEIGHT * NU_CAMERA_SUBPIXELS);
    }
    NuRndrSetViewMtx(&vpsmtx, &vpc_vport_mtx, &vpc_sci_mtx);
    NuRndrSetSpecularLight(NULL, NULL);
}

/* Install a camera and refresh its projections. */
void NuCameraSet(NUCAMERA *camera)
{
    NuCameraSetEx(camera, 0);
}

/* Store a camera state, returning a one-based index or zero if full. */
int NuCameraSaveState(void)
{
    NuCameraState *state;
    int id;

    if (cam_state_count < NU_CAMERA_STATES) {
        id = cam_state_count + 1;
        state = &cam_state[cam_state_count++];
        state->camera = global_camera;
        state->view = vmtx;
        state->projection = pmtx;
        state->scaling = smtx;
        state->viewProjection = vpmtx;
        state->scissorClip = vpc_sci_mtx;
        state->viewportClip = vpc_vport_mtx;
        state->projectionClip = pc_vport_mtx;
        state->viewProjectionScale = vpsmtx;
        state->projectionScale = psmtx;
        state->effect = camfx;
        state->zx = zx;
        state->zy = zy;
        state->zxs = zxs;
        state->zys = zys;
    } else {
        id = 0;
    }
    return id;
}

/* Reload a saved camera and resubmit its orientation and projection.
 * Like the original, this expects a positive ID from a successful save. */
void NuCameraRestoreState(int id)
{
    NuCameraState *state;

    --id;
    if (id < cam_state_count) {
        state = &cam_state[id];
        global_camera = state->camera;
        vmtx = state->view;
        pmtx = state->projection;
        smtx = state->scaling;
        vpmtx = state->viewProjection;
        vpc_sci_mtx = state->scissorClip;
        vpc_vport_mtx = state->viewportClip;
        pc_vport_mtx = state->projectionClip;
        vpsmtx = state->viewProjectionScale;
        psmtx = state->projectionScale;
        camfx = state->effect;
        zx = state->zx;
        zy = state->zy;
        zxs = state->zxs;
        zys = state->zys;
        FaceYDirStream(NuAtan2D(-global_camera.mtx._20, -global_camera.mtx._22));
        NuRndrSetViewMtx(&vpsmtx, &vpc_vport_mtx, &vpc_sci_mtx);
    }
}

/* Reapply the camera saved by the last lock. */
void NuCameraUnlock(void)
{
    if (prev_lock == 1)
        NuCameraSet(&cam_copy);
}

/* Make an identity camera with the default perspective and depth limits. */
NUCAMERA *NuCameraCreate(void)
{
    NUCAMERA *camera = NuMemAllocFn(sizeof(NUCAMERA), CAMERA_SOURCE, 80);

    NuMtxSetIdentity(&camera->mtx);
    camera->nearclip = NU_CAMERA_DEFAULT_NEAR;
    camera->farclip = NU_CAMERA_DEFAULT_FAR;
    camera->fov = NU_CAMERA_DEFAULT_FOV;
    camera->aspect = NU_CAMERA_DEFAULT_ASPECT;
    camera->portalnearclip = 0.0f;
    camera->scale.x = camera->scale.y = camera->scale.z = 1.0f;
    return camera;
}

/* Fill a projection matrix with the specified camera parameters. */
void NuCameraSetProjectionMtx(NUMTX *m, float fov, float aspect, float nearclip, float farclip)
{
    SetProjection(m, fov, aspect, nearclip, farclip);
}

/* Discard all saved camera states. */
void NuCameraClearStateBuffer(void)
{
    cam_state_count = 0;
}

/* Install a camera with the supplied reflection data and return the updated data. */
void NuCameraSetReflect(NUCAMERA *camera, NUREFLECT *reflect)
{
    global_reflect = *reflect;
    NuCameraSet(camera);
    *reflect = global_reflect;
}

/* Store the camera axis factors. */
void NuCameraSetAxes(NUVEC *axes)
{
    cam_axes = *axes;
}

/* Copy out the camera axis factors. */
void NuCameraGetAxes(NUVEC *axes)
{
    *axes = cam_axes;
}

/* Return the current camera. */
NUCAMERA *NuCameraGetCam(void)
{
    return &global_camera;
}

/* Return the current camera matrix. */
NUMTX *NuCameraGetMtx(void)
{
    return &global_camera.mtx;
}

/* Return the view matrix. */
NUMTX *NuCameraGetViewMtx(void)
{
    return &vmtx;
}

/* Return the projection matrix. */
NUMTX *NuCameraGetProjectionMtx(void)
{
    return &pmtx;
}

/* Return the viewport scaling matrix. */
NUMTX *NuCameraGetScalingMtx(void)
{
    return &smtx;
}

/* Return the combined view, projection and scaling matrix. */
NUMTX *NuCameraGetVPCSMtx(void)
{
    return &vpsmtx;
}

/* Return the viewport clip projection. */
NUMTX *NuCameraGetPCMtx(void)
{
    return &pc_vport_mtx;
}

/* Return the scaled projection matrix. */
NUMTX *NuCameraGetPCSMtx(void)
{
    return &psmtx;
}

/* Return the combined view and viewport clip matrix. */
NUMTX *NuCameraGetVPCMtx(void)
{
    return &vpc_vport_mtx;
}

/* Copy either or both combined clipping matrices. */
void NuCameraGetClipMtx(NUMTX *viewport, NUMTX *scissor)
{
    if (viewport)
        *viewport = vpc_vport_mtx;
    if (scissor)
        *scissor = vpc_sci_mtx;
}

/* Transform points into view space, with an optional object matrix. */
void NuCameraTransformView(NUVEC *d, NUVEC *v, int n, NUMTX *m)
{
    NUMTX transform;
    NUVEC *end = v + n;

    if (m)
        NuMtxMul(&transform, m, &vmtx);
    else
        transform = vmtx;
    while (v < end)
        NuVecMtxTransform(d++, v++, &transform);
}

/* Transform points into perspective space, with an optional object matrix. */
void NuCameraTransformPerspective(NUVEC *d, NUVEC *v, int n, NUMTX *m)
{
    NUMTX transform;
    NUVEC *end = v + n;

    if (m)
        NuMtxMulH(&transform, m, &vpmtx);
    else
        transform = vpmtx;
    while (v < end)
        NuVecMtxTransformH(d++, v++, &transform);
}

/* Transform points into viewport clip space, with an optional object matrix. */
void NuCameraTransformScreenClip(NUVEC *d, NUVEC *v, int n, NUMTX *m)
{
    NUMTX transform;
    NUVEC *end = v + n;

    if (m)
        NuMtxMulH(&transform, m, &vpc_vport_mtx);
    else
        transform = vpc_vport_mtx;
    while (v < end)
        NuVecMtxTransformH(d++, v++, &transform);
}

/* Transform points into screen space, with an optional object matrix. */
void NuCameraTransformScreen(NUVEC *d, NUVEC *v, int n, NUMTX *m)
{
    NUMTX transform;
    NUVEC *end = v + n;

    if (m)
        NuMtxMulH(&transform, m, &vpsmtx);
    else
        transform = vpsmtx;
    while (v < end)
        NuVecMtxTransformH(d++, v++, &transform);
}

/* Transform points into screen space on VU0, with an optional object matrix. */
void NuCameraTransformScreenVU0(NUVEC4 *d, NUVEC4 *v, int n, NUMTX *m)
{
    NUMTX transform __attribute__((aligned(16)));
    NUVEC4 *end = v + n;

    if (m)
        NuMtxMulVU0(&transform, m, &vpsmtx);
    else
        transform = vpsmtx;
    while (v < end)
        NuVec4MtxTransformHVU0(d++, v++, &transform);
}

/* Classify a box by its common viewport bits and combined scissor bits. */
int NuCameraClipTestExtents(NUVEC *min, NUVEC *max, NUMTX *world)
{
    int flags;

    NuCameraInitClipTestVU0(&vpc_vport_mtx, &vpc_sci_mtx, world);
    flags = NuCameraClipTestExtentsVU0(min, max);
    if (flags & NU_CLIP_VIEWPORT)
        return NU_EXTENTS_OUTSIDE;
    if (!(flags & NU_CLIP_SCISSOR))
        return NU_EXTENTS_INSIDE;
    return NU_EXTENTS_CLIPPED;
}

/* Return the mask of planes outside which all points lie. */
int NuCameraClipTestPoints(NUVEC *points, int n, NUMTX *m)
{
    NUMTX view;
    NUVEC p;
    int i, mask, common;

    if (m)
        NuMtxMulH(&view, m, &vmtx);
    else
        view = vmtx;
    common = -1;
    for (i = 0; i < n; ++i) {
        NuVecMtxTransform(&p, &points[i], &view);
        mask = 0;
        if (p.z < global_camera.nearclip)
            mask |= NU_CLIP_NEAR;
        if (p.z > global_camera.farclip)
            mask |= NU_CLIP_FAR;
        if (p.x < -p.z * zx)
            mask |= NU_CLIP_LEFT;
        if (p.x > p.z * zx)
            mask |= NU_CLIP_RIGHT;
        if (p.y < -p.z * zy)
            mask |= NU_CLIP_BOTTOM;
        if (p.y > p.z * zy)
            mask |= NU_CLIP_TOP;
        common &= mask;
    }
    return common;
}

/* Test a transformed sphere for complete rejection by any plane. */
int NuCameraClipTestSphere(NUVEC *centre, float radius, NUMTX *m)
{
    NUVEC4 distances;
    NUVEC p;
    NUCAMERA *camera = &global_camera;
    NUMTX *view = &vmtx;

    NuVecMtxTransform(&p, centre, m);
    NuVecMtxTransform(&p, &p, view);
    if (p.z - camera->nearclip + radius < 0.0f)
        return 1;
    if (camera->farclip - p.z + radius < 0.0f)
        return 1;
    NuVec4MtxTransform(&distances, &p, &clip_planes);
    if (distances.x < -radius)
        return 1;
    if (distances.y < -radius)
        return 1;
    if (distances.z < -radius)
        return 1;
    if (distances.w < -radius)
        return 1;
    return 0;
}

/* Return the squared distance from the point to the camera. */
float NuCameraDistSqr(NUVEC *point)
{
    return NuVecDistSqr(point, CAMERA_POSITION, NULL);
}

/* Return the distance from the point to the camera. */
float NuCameraDist(NUVEC *point)
{
    return NuVecDist(point, CAMERA_POSITION, NULL);
}

/* Copy the camera translation. */
void NuCameraGetTrans(NUVEC *pos)
{
    *pos = *CAMERA_POSITION;
}

/* Return the horizontal and vertical slopes of the frustum. */
void NuCameraGetClippingRatios(float *x, float *y)
{
    *x = zx;
    *y = zy;
}

/* Test a point against the viewport. */
int NuCameraClipTestPointVport(NUVEC *point)
{
    return !NuVecClipTestPointVU0(point, &vpc_vport_mtx);
}

/* Test a point against the scissor region. */
int NuCameraClipTestPointScissor(NUVEC *point)
{
    return !NuVecClipTestPointVU0(point, &vpc_sci_mtx);
}

/* Return the four side planes as columns of a matrix. */
NUMTX *NuCameraGetClipPlanes(void)
{
    return &clip_planes;
}

/* Save the pose when locking starts and apply it while the lock is held. */
void NuCameraLock(int lock)
{
    if (lock != prev_lock && !prev_lock)
        locked_camera = global_camera;
    if (lock) {
        cam_copy = global_camera;
        NuCameraSet(&locked_camera);
    }
    prev_lock = lock;
}

/* Copy the current camera. */
void NuCameraGet(NUCAMERA *camera)
{
    *camera = global_camera;
}

/* Transform points into scissor clip space, with an optional object matrix. */
void NuCameraTransformScissorClip(NUVEC *d, NUVEC *v, int n, NUMTX *m)
{
    NUMTX transform;
    NUVEC *end = v + n;

    if (m)
        NuMtxMulH(&transform, m, &vpc_sci_mtx);
    else
        transform = vpc_sci_mtx;
    while (v < end)
        NuVecMtxTransformH(d++, v++, &transform);
}
