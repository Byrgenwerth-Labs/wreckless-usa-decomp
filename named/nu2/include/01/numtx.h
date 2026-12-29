#ifndef NUMTX_H
#define NUMTX_H

#include "nu2.h"

/* The matrix entry points not already declared in nu2.h. */
void NuMtxSetRotateXYZ(NUMTX *m, NUANGVEC *angles);
void NuMtxMulH(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxMulR(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxInvRSS(NUMTX *d, NUMTX *m);
void NuMtxInvH(NUMTX *d, NUMTX *m);
void NuMtxAlignZ(NUMTX *m, NUVEC *axis);
void NuMtxLookAtX(NUMTX *m, NUVEC *target);
void NuMtxLookAtY(NUMTX *m, NUVEC *target);
void NuMtxOrth(NUMTX *m);
void NuMtxSetZero(NUMTX *m);
void NuMtxSetIdentity(NUMTX *m);
void NuMtxSetTranslation(NUMTX *m, NUVEC *t);
void NuMtxSetRotationX(NUMTX *m, int angle);
void NuMtxSetRotationY(NUMTX *m, int angle);
void NuMtxSetRotationAxis(NUMTX *m, NUANG angle, NUVEC *axis);
NUVEC NuMtxGetScale(NUMTX *m);
void NuMtxTransposeR(NUMTX *d, NUMTX *m);
void NuMtxTranspose(NUMTX *d, NUMTX *m);
void NuMtxInv(NUMTX *d, NUMTX *m);
void NuMtxInvR(NUMTX *d, NUMTX *m);
void NuMtxAlignX(NUMTX *m, NUVEC *axis);
void NuMtxAlignY(NUMTX *m, NUVEC *axis);
void NuMtxLookAtZ(NUMTX *m, NUVEC *target);
void NuMtxAddR(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxSubR(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxSkewSymmetric(NUMTX *m, NUVEC *v);
void NuMtxGetXAxis(NUMTX *m, NUVEC *v);
void NuMtxGetYAxis(NUMTX *m, NUVEC *v);
void NuMtxGetZAxis(NUMTX *m, NUVEC *v);
void NuMtxGetTranslation(NUMTX *m, NUVEC *v);

#endif
