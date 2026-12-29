#ifndef NUVPORT_H
#define NUVPORT_H

#include "nu2.h"

void NuPs2GetViewport(NUVIEWPORT *vp);
void NuVpUpdate(void);
void NuVpRestore(void);
void NuVpSetPosition(float x, float y);
void NuVpSetSize(float width, float height);
void NuVpSetZRange(float zmin, float zmax);
void NuVpSetCentre(float x, float y);
void NuVpSetClipping(float xmin, float ymin, float xmax, float ymax);
void NuVpGetScalingMtx(NUMTX *m);
float NuVpVirtualWidth(float width);
float NuVpVirtualHeight(float height);
float NuVpPixelWidth(float x);
float NuVpPixelHeight(float y);
NUVIEWPORT *NuVpGetCurrentViewport(void);

#endif
