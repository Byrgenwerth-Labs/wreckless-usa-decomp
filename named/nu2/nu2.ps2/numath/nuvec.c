#include "nu2.h"

NUVEC nuvec_zero = { 0.0f, 0.0f, 0.0f };
NUVEC nuvec_one = { 1.0f, 1.0f, 1.0f };
NUVEC nuvec_minus_one = { -1.0f, -1.0f, -1.0f };
NUVEC nuvec_x = { 1.0f, 0.0f, 0.0f };
NUVEC nuvec_y = { 0.0f, 1.0f, 0.0f };
NUVEC nuvec_z = { 0.0f, 0.0f, 1.0f };

/* Apply three rotations in table-angle units. The unused axis argument is a guess. */
void NuVecRotateAxis(NUVEC *d, NUVEC *v, NUVEC *axis, NUVEC *angles)
{
    float cx = COS16(angles->x), cy = COS16(angles->y), cz = COS16(angles->z);
    float sx = SIN16(angles->x), sy = SIN16(angles->y), sz = SIN16(angles->z);
    float x, y;

    x = v->x * (cy * cz) + v->y * (sx * sy * cz - cx * sz) + v->z * (cx * sy * cz + sx * sz);
    y = v->x * (cy * sz) + v->y * (sx * sy * sz + cx * cz) + v->z * (cx * sy * sz - sx * cz);
    d->z = v->z * cx * cy + v->y * sx * cy - v->x * sy;
    d->x = x;
    d->y = y;
}

/* Subtract the matrix translation and apply the transposed rotation. */
static inline void ToLocal(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float x = v->x - m->_30;
    float y = v->y - m->_31;
    float z = v->z - m->_32;

    d->x = m->_00 * x + m->_01 * y + m->_02 * z;
    d->y = m->_10 * x + m->_11 * y + m->_12 * z;
    d->z = m->_20 * x + m->_21 * y + m->_22 * z;
}

/* Test a line segment in the local coordinates of a box expanded by radius. */
int BoundingBoxToLine(NUVEC *min, NUVEC *max, NUMTX *m, NUVEC *start, NUVEC *end, float radius)
{
    NUVEC a, b, dir, hit, low, high;
    int sideA, sideB;
    float invLength;

    low.x = min->x - radius;
    low.y = min->y - radius;
    low.z = min->z - radius;
    high.x = max->x + radius;
    high.y = max->y + radius;
    high.z = max->z + radius;
    ToLocal(&a, start, m);
    sideA = NuPointRelToBoundingBox(&a, &high, &low);
    if (!sideA)
        return 1;
    ToLocal(&b, end, m);
    sideB = NuPointRelToBoundingBox(&b, &high, &low);
    if (!sideB)
        return 1;
    if (sideA & sideB)
        return 0;

    dir.x = b.x - a.x;
    dir.y = b.y - a.y;
    dir.z = b.z - a.z;
    invLength = 1.0f / NuFsqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    dir.x *= invLength;
    dir.y *= invLength;
    dir.z *= invLength;
    if (sideA & NU_BOX_RIGHT) {
        NuClipXPlane(&hit, &a, &dir, &high.x);
        if (hit.y < high.y && hit.y > low.y && hit.z < high.z && hit.z > low.z)
            return 1;
    } else if (sideA & NU_BOX_LEFT) {
        NuClipXPlane(&hit, &a, &dir, &low.x);
        if (hit.y < high.y && hit.y > low.y && hit.z < high.z && hit.z > low.z)
            return 1;
    }
    if (sideA & NU_BOX_TOP) {
        NuClipYPlane(&hit, &a, &dir, &high.y);
        if (hit.x < high.x && hit.x > low.x && hit.z < high.z && hit.z > low.z)
            return 1;
    } else if (sideA & NU_BOX_BOTTOM) {
        NuClipYPlane(&hit, &a, &dir, &low.y);
        if (hit.x < high.x && hit.x > low.x && hit.z < high.z && hit.z > low.z)
            return 1;
    }
    if (sideA & NU_BOX_FRONT) {
        NuClipZPlane(&hit, &a, &dir, &high.z);
        if (hit.x < high.x && hit.x > low.x && hit.y < high.y && hit.y > low.y)
            return 1;
    } else if (sideA & NU_BOX_BACK) {
        NuClipZPlane(&hit, &a, &dir, &low.z);
        if (hit.x < high.x && hit.x > low.x && hit.y < high.y && hit.y > low.y)
            return 1;
    }
    return 0;
}

/* Transform a point. */
void NuVecMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float y = v->x * m->_01 + v->y * m->_11 + v->z * m->_21 + m->_31;
    float z = v->x * m->_02 + v->y * m->_12 + v->z * m->_22 + m->_32;

    d->x = v->x * m->_00 + v->y * m->_10 + v->z * m->_20 + m->_30;
    d->y = y;
    d->z = z;
}

/* Transform a point and divide by w. */
void NuVecMtxTransformH(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float w = 1.0f / (v->x * m->_03 + v->y * m->_13 + v->z * m->_23 + m->_33);
    float y = (v->x * m->_01 + v->y * m->_11 + v->z * m->_21 + m->_31) * w;
    float z = (v->x * m->_02 + v->y * m->_12 + v->z * m->_22 + m->_32) * w;

    d->x = (v->x * m->_00 + v->y * m->_10 + v->z * m->_20 + m->_30) * w;
    d->y = y;
    d->z = z;
}

/* Apply only the translation. */
void NuVecMtxTranslate(NUVEC *d, NUVEC *v, NUMTX *m)
{
    d->x = v->x + m->_30;
    d->y = v->y + m->_31;
    d->z = v->z + m->_32;
}

/* Apply the linear part. */
void NuVecMtxRotate(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float y = v->x * m->_01 + v->y * m->_11 + v->z * m->_21;
    float z = v->x * m->_02 + v->y * m->_12 + v->z * m->_22;

    d->x = v->x * m->_00 + v->y * m->_10 + v->z * m->_20;
    d->y = y;
    d->z = z;
}

/* Rotate the X component. */
void NuVecMtxRotateValX(NUVEC *d, float value, NUMTX *m)
{
    d->x = value * m->_00;
    d->y = value * m->_01;
    d->z = value * m->_02;
}

/* Rotate the Y component. */
void NuVecMtxRotateValY(NUVEC *d, float value, NUMTX *m)
{
    d->x = value * m->_10;
    d->y = value * m->_11;
    d->z = value * m->_12;
}

/* Rotate the Z component. */
void NuVecMtxRotateValZ(NUVEC *d, float value, NUMTX *m)
{
    d->x = value * m->_20;
    d->y = value * m->_21;
    d->z = value * m->_22;
}

/* Rotate a direction and divide by w. */
void NuVecMtxRotateH(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float w = 1.0f / (v->x * m->_03 + v->y * m->_13 + v->z * m->_23);
    float y = (v->x * m->_01 + v->y * m->_11 + v->z * m->_21) * w;
    float z = (v->x * m->_02 + v->y * m->_12 + v->z * m->_22) * w;

    d->x = (v->x * m->_00 + v->y * m->_10 + v->z * m->_20) * w;
    d->y = y;
    d->z = z;
}

/* Scale by the diagonal. */
void NuVecMtxScale(NUVEC *d, NUVEC *v, NUMTX *m)
{
    d->x = v->x * m->_00;
    d->y = v->y * m->_11;
    d->z = v->z * m->_22;
}

/* Transform a point using the inverse. */
void NuVecInvMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m)
{
    ToLocal(d, v, m);
}

/* Apply only the translation using the inverse. */
void NuVecInvMtxTranslate(NUVEC *d, NUVEC *v, NUMTX *m)
{
    d->x = v->x - m->_30;
    d->y = v->y - m->_31;
    d->z = v->z - m->_32;
}

/* Apply the linear part using the inverse. */
void NuVecInvMtxRotate(NUVEC *d, NUVEC *v, NUMTX *m)
{
    float y = v->x * m->_10 + v->y * m->_11 + v->z * m->_12;
    float z = v->x * m->_20 + v->y * m->_21 + v->z * m->_22;

    d->x = v->x * m->_00 + v->y * m->_01 + v->z * m->_02;
    d->y = y;
    d->z = z;
}

/* Use the updated x in both remaining products, as in the original. */
void NuVecInvMtxRotateValX(NUVEC *d, NUMTX *m)
{
    d->x = d->x * m->_00;
    d->y = d->x * m->_10;
    d->z = d->x * m->_20;
}

/* Use the updated y in the z product, as in the original. */
void NuVecInvMtxRotateValY(NUVEC *d, NUMTX *m)
{
    d->x = d->y * m->_01;
    d->y = d->y * m->_11;
    d->z = d->y * m->_21;
}

/* Rotate the Z component using the inverse. */
void NuVecInvMtxRotateValZ(NUVEC *d, NUMTX *m)
{
    d->x = d->z * m->_02;
    d->y = d->z * m->_12;
    d->z = d->z * m->_22;
}

/* Scale by the diagonal using the inverse. */
void NuVecInvMtxScale(NUVEC *d, NUVEC *v, NUMTX *m)
{
    d->x = v->x / m->_00;
    d->y = v->y / m->_11;
    d->z = v->z / m->_22;
}

/* Rotate about the x axis. */
void NuVecRotateX(NUVEC *d, NUVEC *v, NUANG angle)
{
    float c = COS16(angle), s = SIN16(angle);
    float y = v->y;

    d->x = v->x;
    d->y = y * c - v->z * s;
    d->z = y * s + v->z * c;
}

/* Rotate about the y axis. */
void NuVecRotateY(NUVEC *d, NUVEC *v, NUANG angle)
{
    float c = COS16(angle), s = SIN16(angle);
    float x = v->x;

    d->x = x * c + v->z * s;
    d->y = v->y;
    d->z = v->z * c - x * s;
}

/* Rotate about the z axis. */
void NuVecRotateZ(NUVEC *d, NUVEC *v, NUANG angle)
{
    float c = COS16(angle), s = SIN16(angle);
    float x = v->x;

    d->x = x * c - v->y * s;
    d->y = x * s + v->y * c;
    d->z = v->z;
}

/* Add corresponding components. */
void NuVecAdd(NUVEC *d, NUVEC *a, NUVEC *b)
{
    d->x = a->x + b->x;
    d->y = a->y + b->y;
    d->z = a->z + b->z;
}

/* Subtract b from a. */
void NuVecSub(NUVEC *d, NUVEC *a, NUVEC *b)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}

/* Scale all three components. */
void NuVecScale(NUVEC *d, NUVEC *v, float scale)
{
    d->x = v->x * scale;
    d->y = v->y * scale;
    d->z = v->z * scale;
}

/* Add a scaled vector to the accumulator. */
void NuVecScaleAccum(NUVEC *d, NUVEC *v, float scale)
{
    d->x += v->x * scale;
    d->y += v->y * scale;
    d->z += v->z * scale;
}

/* Divide by a scalar using its reciprocal. */
void NuVecInvScale(NUVEC *d, NUVEC *v, float scale)
{
    scale = 1.0f / scale;
    d->x = v->x * scale;
    d->y = v->y * scale;
    d->z = v->z * scale;
}

/* Compute the cross product, allowing the output to alias an input. */
void NuVecCross(NUVEC *d, NUVEC *a, NUVEC *b)
{
    float y = a->z * b->x - a->x * b->z;
    float z = a->x * b->y - a->y * b->x;

    d->x = a->y * b->z - a->z * b->y;
    d->y = y;
    d->z = z;
}

/* Cross two displacements from the same origin. */
void NuVecCrossRel(NUVEC *d, NUVEC *origin, NUVEC *a, NUVEC *b)
{
    float y = (a->z - origin->z) * (b->x - origin->x) - (a->x - origin->x) * (b->z - origin->z);
    float z = (a->x - origin->x) * (b->y - origin->y) - (a->y - origin->y) * (b->x - origin->x);

    d->x = (a->y - origin->y) * (b->z - origin->z) - (a->z - origin->z) * (b->y - origin->y);
    d->y = y;
    d->z = z;
}

/* Return the scalar product. */
float NuVecDot(NUVEC *a, NUVEC *b)
{
    return a->x*b->x + a->y*b->y + a->z*b->z;
}

/* Take the larger value on each axis. */
void NuVecMax(NUVEC *d, NUVEC *a, NUVEC *b)
{
    if (a->x > b->x)
        d->x = a->x;
    else
        d->x = b->x;
    if (a->y > b->y)
        d->y = a->y;
    else
        d->y = b->y;
    if (a->z > b->z)
        d->z = a->z;
    else
        d->z = b->z;
}

/* Take the smaller value on each axis. */
void NuVecMin(NUVEC *d, NUVEC *a, NUVEC *b)
{
    if (a->x < b->x)
        d->x = a->x;
    else
        d->x = b->x;
    if (a->y < b->y)
        d->y = a->y;
    else
        d->y = b->y;
    if (a->z < b->z)
        d->z = a->z;
    else
        d->z = b->z;
}

/* Compute vector length. */
float NuVecMag(NUVEC *v)
{
    return NuFsqrt(v->x*v->x + v->y*v->y + v->z*v->z);
}

/* Compute squared length. */
float NuVecMagSqr(NUVEC *v)
{
    return v->x*v->x + v->y*v->y + v->z*v->z;
}

/* Scale to unit length and return the original magnitude. */
float NuVecNorm(NUVEC *d, NUVEC *v)
{
    float length = NuVecMag(v);
    NuVecInvScale(d, v, length);
    return length;
}

/* Find the unit normal to a triangle. */
void NuVecSurfaceNormal(NUVEC *d, NUVEC *a, NUVEC *b, NUVEC *c)
{
    NUVEC ab, ac;

    NuVecSub(&ab, a, b);
    NuVecSub(&ac, a, c);
    NuVecCross(d, &ac, &ab);
    NuVecNorm(d, d);
}

/* Find the distance and optionally return the displacement. */
float NuVecDist(NUVEC *a, NUVEC *b, NUVEC *delta)
{
    NUVEC temp;

    if (delta) {
        NuVecSub(delta, a, b);
        return NuVecMag(delta);
    } else {
        NuVecSub(&temp, a, b);
        return NuVecMag(&temp);
    }
}

/* Find the squared distance and optionally return the displacement. */
float NuVecDistSqr(NUVEC *a, NUVEC *b, NUVEC *delta)
{
    NUVEC temp;

    if (delta) {
        NuVecSub(delta, a, b);
        return NuVecMagSqr(delta);
    } else {
        NuVecSub(&temp, a, b);
        return NuVecMagSqr(&temp);
    }
}

/* Find the horizontal distance and optionally return the displacement. */
float NuVecXZDist(NUVEC *a, NUVEC *b, NUVEC *delta)
{
    NUVEC temp;

    if (delta) {
        delta->x = a->x - b->x;
        delta->y = 0.0f;
        delta->z = a->z - b->z;
        return NuVecMag(delta);
    } else {
        temp.x = a->x - b->x;
        temp.y = 0.0f;
        temp.z = a->z - b->z;
        return NuVecMag(&temp);
    }
}

/* Find the squared horizontal distance and optionally return the displacement. */
float NuVecXZDistSqr(NUVEC *a, NUVEC *b, NUVEC *delta)
{
    NUVEC temp;

    if (delta) {
        delta->x = a->x - b->x;
        delta->y = 0.0f;
        delta->z = a->z - b->z;
        return NuVecMagSqr(delta);
    } else {
        temp.x = a->x - b->x;
        temp.y = 0.0f;
        temp.z = a->z - b->z;
        return NuVecMagSqr(&temp);
    }
}

/* Interpolate from b to a. */
void NuVecLerp(NUVEC *d, NUVEC *a, NUVEC *b, float t)
{
    float u = 1.0f - t;

    d->x = a->x * t + b->x * u;
    d->y = a->y * t + b->y * u;
    d->z = a->z * t + b->z * u;
}

/* Compute the two line parameters from determinants. */
void NuLineLineIntersect(NUVEC *a, NUVEC *dirA, NUVEC *b, NUVEC *dirB, float *s, float *t)
{
    NUMTX m;
    NUVEC normal;
    float inv;

    NuVecCross(&normal, dirA, dirB);
    inv = 1.0f / NuVecMag(&normal);
    inv *= inv;
    m._00 = b->x - a->x;
    m._01 = b->y - a->y;
    m._02 = b->z - a->z;
    m._10 = dirB->x;
    m._11 = dirB->y;
    m._12 = dirB->z;
    m._20 = normal.x;
    m._21 = normal.y;
    m._22 = normal.z;
    *s = NuMtxDet3(&m) * inv;
    m._10 = dirA->x;
    m._11 = dirA->y;
    m._12 = dirA->z;
    *t = NuMtxDet3(&m) * inv;
}
