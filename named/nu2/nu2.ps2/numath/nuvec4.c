#include "nu2.h"

/* Adds two 4D vectors component-wise and stores the result in dst. */
void NuVec4Add(NUVEC4 *dst, NUVEC4 *a, NUVEC4 *b)
{
    dst->w = a->w + b->w;
    dst->x = a->x + b->x;
    dst->y = a->y + b->y;
    dst->z = a->z + b->z;
}

/* Returns the 4D dot product of vectors a and b. */
float NuVec4Dot(NUVEC4 *a, NUVEC4 *b)
{
    return a->w * b->w + a->x * b->x + a->y * b->y + a->z * b->z;
}

/* Subtracts 4D vector b from a component-wise and stores the result in dst. */
void NuVec4Sub(NUVEC4 *dst, NUVEC4 *a, NUVEC4 *b)
{
    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
    dst->w = a->w - b->w;
}

/* Returns the Euclidean magnitude of a 4D vector. */
float NuVec4Mag(NUVEC4 *v)
{
    return NuFsqrt(v->w * v->w + v->x * v->x + v->y * v->y + v->z * v->z);
}

/* Returns the squared magnitude of a 4D vector. */
float NuVec4MagSqr(NUVEC4 *v)
{
    return v->w * v->w + v->x * v->x + v->y * v->y + v->z * v->z;
}

/* Scales a 4D vector by a scalar factor and stores the result in dst. */
void NuVec4Scale(NUVEC4 *dst, NUVEC4 *v, float scale)
{
    dst->x = v->x * scale;
    dst->y = v->y * scale;
    dst->z = v->z * scale;
    dst->w = v->w * scale;
}

/* Adds v scaled by scale into dst component-wise. */
void NuVec4ScaleAccum(NUVEC4 *dst, NUVEC4 *v, float scale)
{
    dst->x += v->x * scale;
    dst->y += v->y * scale;
    dst->z += v->z * scale;
    dst->w += v->w * scale;
}

/* Transforms a 3D point (with implicit w = 1) by a 4x4 matrix into a 4D vector; v type NUVEC4 * is a guess. */
void NuVec4MtxTransform(NUVEC4 *dst, NUVEC4 *v, NUMTX *mtx)
{
    float y;
    float z;
    float w;

    y = v->x * mtx->_01 + v->y * mtx->_11 + v->z * mtx->_21 + mtx->_31;
    z = v->x * mtx->_02 + v->y * mtx->_12 + v->z * mtx->_22 + mtx->_32;
    w = v->x * mtx->_03 + v->y * mtx->_13 + v->z * mtx->_23 + mtx->_33;
    dst->x = v->x * mtx->_00 + v->y * mtx->_10 + v->z * mtx->_20 + mtx->_30;
    dst->y = y;
    dst->z = z;
    dst->w = w;
}

/* Transforms a homogeneous 4D vector by a 4x4 matrix and stores the result in dst. */
void NuVec4MtxTransformH(NUVEC4 *dst, NUVEC4 *v, NUMTX *mtx)
{
    float w;
    float y;
    float z;

    w = v->x * mtx->_03 + v->y * mtx->_13 + v->z * mtx->_23 + v->w * mtx->_33;
    y = v->x * mtx->_01 + v->y * mtx->_11 + v->z * mtx->_21 + v->w * mtx->_31;
    z = v->x * mtx->_02 + v->y * mtx->_12 + v->z * mtx->_22 + v->w * mtx->_32;
    dst->x = v->x * mtx->_00 + v->y * mtx->_10 + v->z * mtx->_20 + v->w * mtx->_30;
    dst->w = w;
    dst->y = y;
    dst->z = z;
}

/* Linearly interpolates from b toward a by t (b + (a - b) * t) and stores the result in dst. */
void NuVec4Lerp(NUVEC4 *dst, NUVEC4 *a, NUVEC4 *b, float t)
{
    dst->x = b->x + (a->x - b->x) * t;
    dst->y = b->y + (a->y - b->y) * t;
    dst->z = b->z + (a->z - b->z) * t;
    dst->w = b->w + (a->w - b->w) * t;
}
