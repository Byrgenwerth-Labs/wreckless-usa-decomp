#include "nuvport.h"

/* Device coordinates have four fractional bits. */
#define VP_PIXEL 16
#define VP_SCISSOR_SPAN (3600.0f * VP_PIXEL)

static NUVIEWPORT vpDevice;
static NUVIEWPORT vpCurrent;
static NUMTX smtx;
static int vport_inval;

static void NuVpSetScalingMtx(void);

/* Start with a centred, unclipped device viewport. */
void NuVpInit(void)
{
    NuPs2GetViewport(&vpDevice);
    vpDevice.centre_x = 0.5f;
    vpDevice.centre_y = 0.5f;
    vpDevice.clipmin_x = 0.0f;
    vpDevice.clipmin_y = 0.0f;
    vpDevice.clipmax_x = 1.0f;
    vpDevice.clipmax_y = 1.0f;
    vpCurrent = vpDevice;
    vport_inval = 1;
    NuVpUpdate();
}

/* Recalculate the screen transform and the two clipping ratios for each axis. */
void NuVpUpdate(void)
{
    if (vport_inval) {
        vport_inval = 0;
        NuVpSetScalingMtx();

        if (vpCurrent.clipmin_x == 0.0f && vpCurrent.clipmax_x == 1.0f) {
            vpCurrent.clip_w = 1.0f;
            vpCurrent.scis_w = vpCurrent.width / VP_SCISSOR_SPAN;
        } else {
            vpCurrent.clip_w = vpCurrent.scis_w = 1.0f / (vpCurrent.clipmax_x - vpCurrent.clipmin_x);
        }

        if (vpCurrent.clipmin_y == 0.0f && vpCurrent.clipmax_y == 1.0f) {
            vpCurrent.clip_h = 1.0f;
            vpCurrent.scis_h = vpCurrent.height / VP_SCISSOR_SPAN;
        } else {
            vpCurrent.clip_h = vpCurrent.scis_h = 1.0f / (vpCurrent.clipmax_y - vpCurrent.clipmin_y);
        }
    }
}

/* Map to device coordinates with a one-pixel border and an inverted Y axis. */
static void NuVpSetScalingMtx(void)
{
    float width = vpCurrent.width + 2 * VP_PIXEL;
    float height = vpCurrent.height + 2 * VP_PIXEL;

    smtx._00 = width * 0.5f;
    smtx._01 = 0.0f;
    smtx._02 = 0.0f;
    smtx._03 = 0.0f;
    smtx._10 = 0.0f;
    smtx._11 = -height * 0.5f;
    smtx._12 = 0.0f;
    smtx._13 = 0.0f;
    smtx._20 = 0.0f;
    smtx._21 = 0.0f;
    smtx._22 = vpCurrent.zmax - vpCurrent.zmin;
    smtx._23 = 0.0f;
    smtx._30 = vpCurrent.x - VP_PIXEL + width * vpCurrent.centre_x;
    smtx._31 = vpCurrent.y - VP_PIXEL + height * vpCurrent.centre_y;
    smtx._32 = vpCurrent.zmin;
    smtx._33 = 1.0f;
}

/* Restore the device viewport and mark it for recalculation. */
void NuVpRestore(void)
{
    vpCurrent = vpDevice;
    vport_inval = 1;
}

/* Set the device-space viewport origin. */
void NuVpSetPosition(float x, float y)
{
    vpCurrent.x = x;
    vpCurrent.y = y;
    vport_inval = 1;
}

/* Set the device-space viewport dimensions. */
void NuVpSetSize(float width, float height)
{
    vpCurrent.width = width;
    vpCurrent.height = height;
    vport_inval = 1;
}

/* Set the two endpoints of the depth mapping. */
void NuVpSetZRange(float zmin, float zmax)
{
    vpCurrent.zmin = zmin;
    vpCurrent.zmax = zmax;
    vport_inval = 1;
}

/* Set the centre in fractions of the viewport dimensions. */
void NuVpSetCentre(float x, float y)
{
    vpCurrent.centre_x = x;
    vpCurrent.centre_y = y;
    vport_inval = 1;
}

/* Limit the clip rectangle to the viewport edges. */
void NuVpSetClipping(float xmin, float ymin, float xmax, float ymax)
{
    vpCurrent.clipmin_x = xmin < 0.0f ? 0.0f : xmin;
    vpCurrent.clipmin_y = ymin < 0.0f ? 0.0f : ymin;
    vpCurrent.clipmax_x = xmax > 1.0f ? 1.0f : xmax;
    vpCurrent.clipmax_y = ymax > 1.0f ? 1.0f : ymax;
    vport_inval = 1;
}

/* Copy the cached screen transform if a destination was supplied. */
void NuVpGetScalingMtx(NUMTX *m)
{
    if (m != NULL)
        *m = smtx;
}

/* Express a width as a fraction of the current viewport. */
float NuVpVirtualWidth(float width)
{
    return width / vpCurrent.width;
}

/* Express a height as a fraction of the current viewport. */
float NuVpVirtualHeight(float height)
{
    return height / vpCurrent.height;
}

/* Convert a horizontal fraction to a device X coordinate. */
float NuVpPixelWidth(float x)
{
    return x * vpCurrent.width + vpCurrent.x;
}

/* Convert a vertical fraction to a device Y coordinate. */
float NuVpPixelHeight(float y)
{
    return y * vpCurrent.height + vpCurrent.y;
}

/* Return the active viewport. */
NUVIEWPORT *NuVpGetCurrentViewport(void)
{
    return &vpCurrent;
}
