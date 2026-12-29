#ifndef NUCLIP_H
#define NUCLIP_H

#include "nu2.h"

/* The VU0 clip tests use the two matrices retained in vf1..vf8. */
void NuCameraInitClipTestVU0(NUMTX *viewport, NUMTX *scissor, NUMTX *world);
int NuCameraScreenTestPointsVU0(NUVEC4 *points, int count);
int NuCameraScissorTestPointsVU0(NUVEC4 *points, int count);
int NuCameraClipTestPointsVU0(NUVEC4 *points, int count);
int NuCameraClipTestExtentsVU0(NUVEC *min, NUVEC *max);

#endif
