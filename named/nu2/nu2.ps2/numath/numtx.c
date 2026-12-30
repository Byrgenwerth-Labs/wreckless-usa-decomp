#include "numtx.h"

#define IDENTITY_MATRIX { \
    1.0f, 0.0f, 0.0f, 0.0f, \
    0.0f, 1.0f, 0.0f, 0.0f, \
    0.0f, 0.0f, 1.0f, 0.0f, \
    0.0f, 0.0f, 0.0f, 1.0f  \
}

/* The product is built here before copying to a possibly aliased operand. */
static NUMTX gm = IDENTITY_MATRIX;
NUMTX numtx_identity = IDENTITY_MATRIX;
NUMTX numtx_zero = { 0.0f };

/* Minor expansion shared with the inverse (our macro name). */
#define MTX_DET3(m) \
    ((m)->_00 * ((m)->_11 * (m)->_22 - (m)->_12 * (m)->_21) \
   - (m)->_01 * ((m)->_10 * (m)->_22 - (m)->_12 * (m)->_20) \
   + (m)->_02 * ((m)->_10 * (m)->_21 - (m)->_11 * (m)->_20))

/* Our name for the pairwise exchanges shared by transposes and inverses. */
#define TRANSPOSE_PAIR(dst, src, a, b, temp) \
    (temp) = (src)->a; \
    (dst)->a = (src)->b; \
    (dst)->b = (temp)

/* Our names for the row vector operations in alignment and orthogonalization. */
#define MTX_ROW(m, row) ((NUVEC *)&(m)->_##row##0)
#define MAG_SQR(v) ((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z)
#define RESCALE_AXIS(v, scale) \
    (v)->x *= (scale); \
    (v)->y *= (scale); \
    (v)->z *= (scale)
#define NORMALIZE_AXIS(v) { \
    float inv = 1.0f / NuFsqrt(MAG_SQR(v)); \
    RESCALE_AXIS(v, inv); \
}
#define CROSS_AXES(d, a, b) \
    (d)->x = (a)->y * (b)->z - (a)->z * (b)->y; \
    (d)->y = (a)->z * (b)->x - (a)->x * (b)->z; \
    (d)->z = (a)->x * (b)->y - (a)->y * (b)->x
#define ALIGN_AXIS(a, b, c, axis) \
    (a)->x = (axis)->x; \
    (a)->y = (axis)->y; \
    (a)->z = (axis)->z; \
    CROSS_AXES(c, a, b); \
    NORMALIZE_AXIS(c); \
    CROSS_AXES(b, c, a)

/* Our name for the shared direction calculation in the look-at functions. */
#define TARGET_DIR(v, target, m) \
    (v).x = (target)->x - (m)->_30; \
    (v).y = (target)->y - (m)->_31; \
    (v).z = (target)->z - (m)->_32; \
    NuVecNorm(&(v), &(v))

/* Guess: switch the reference axis at cos(30 degrees). */
#define ALIGN_Z_THRESHOLD 0.8660254f

/* Build a rotation about X, then Y, then Z. */
void NuMtxSetRotateXYZ(NUMTX *m, NUANGVEC *angles)
{
    float cx = COS16(angles->x);
    float sx = SIN16(angles->x);
    float cy = COS16(angles->y);
    float sy = SIN16(angles->y);
    float cz = COS16(angles->z);
    float sz = SIN16(angles->z);

    m->_00 = cy * cz;
    m->_01 = cy * sz;
    m->_02 = -sy;
    m->_03 = 0.0f;
    m->_10 = sx * sy * cz - cx * sz;
    m->_11 = sx * sy * sz + cx * cz;
    m->_12 = sx * cy;
    m->_13 = 0.0f;
    m->_20 = cx * sy * cz + sx * sz;
    m->_21 = cx * sy * sz - sx * cz;
    m->_22 = cx * cy;
    m->_23 = 0.0f;
    m->_30 = 0.0f;
    m->_31 = 0.0f;
    m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Multiply two affine transforms. */
void NuMtxMul(NUMTX *d, NUMTX *a, NUMTX *b)
{
    gm._00 = a->_00 * b->_00 + a->_01 * b->_10 + a->_02 * b->_20;
    gm._01 = a->_00 * b->_01 + a->_01 * b->_11 + a->_02 * b->_21;
    gm._02 = a->_00 * b->_02 + a->_01 * b->_12 + a->_02 * b->_22;
    gm._03 = 0.0f;

    gm._10 = a->_10 * b->_00 + a->_11 * b->_10 + a->_12 * b->_20;
    gm._11 = a->_10 * b->_01 + a->_11 * b->_11 + a->_12 * b->_21;
    gm._12 = a->_10 * b->_02 + a->_11 * b->_12 + a->_12 * b->_22;
    gm._13 = 0.0f;

    gm._20 = a->_20 * b->_00 + a->_21 * b->_10 + a->_22 * b->_20;
    gm._21 = a->_20 * b->_01 + a->_21 * b->_11 + a->_22 * b->_21;
    gm._22 = a->_20 * b->_02 + a->_21 * b->_12 + a->_22 * b->_22;
    gm._23 = 0.0f;

    gm._30 = a->_30 * b->_00 + a->_31 * b->_10 + a->_32 * b->_20 + b->_30;
    gm._31 = a->_30 * b->_01 + a->_31 * b->_11 + a->_32 * b->_21 + b->_31;
    gm._32 = a->_30 * b->_02 + a->_31 * b->_12 + a->_32 * b->_22 + b->_32;
    gm._33 = 1.0f;
    *d = gm;
}

/* Multiply all four rows and columns. */
void NuMtxMulH(NUMTX *d, NUMTX *a, NUMTX *b)
{
    gm._00 = a->_00 * b->_00 + a->_01 * b->_10 + a->_02 * b->_20 + a->_03 * b->_30;
    gm._01 = a->_00 * b->_01 + a->_01 * b->_11 + a->_02 * b->_21 + a->_03 * b->_31;
    gm._02 = a->_00 * b->_02 + a->_01 * b->_12 + a->_02 * b->_22 + a->_03 * b->_32;
    gm._03 = a->_00 * b->_03 + a->_01 * b->_13 + a->_02 * b->_23 + a->_03 * b->_33;

    gm._10 = a->_10 * b->_00 + a->_11 * b->_10 + a->_12 * b->_20 + a->_13 * b->_30;
    gm._11 = a->_10 * b->_01 + a->_11 * b->_11 + a->_12 * b->_21 + a->_13 * b->_31;
    gm._12 = a->_10 * b->_02 + a->_11 * b->_12 + a->_12 * b->_22 + a->_13 * b->_32;
    gm._13 = a->_10 * b->_03 + a->_11 * b->_13 + a->_12 * b->_23 + a->_13 * b->_33;

    gm._20 = a->_20 * b->_00 + a->_21 * b->_10 + a->_22 * b->_20 + a->_23 * b->_30;
    gm._21 = a->_20 * b->_01 + a->_21 * b->_11 + a->_22 * b->_21 + a->_23 * b->_31;
    gm._22 = a->_20 * b->_02 + a->_21 * b->_12 + a->_22 * b->_22 + a->_23 * b->_32;
    gm._23 = a->_20 * b->_03 + a->_21 * b->_13 + a->_22 * b->_23 + a->_23 * b->_33;

    gm._30 = a->_30 * b->_00 + a->_31 * b->_10 + a->_32 * b->_20 + a->_33 * b->_30;
    gm._31 = a->_30 * b->_01 + a->_31 * b->_11 + a->_32 * b->_21 + a->_33 * b->_31;
    gm._32 = a->_30 * b->_02 + a->_31 * b->_12 + a->_32 * b->_22 + a->_33 * b->_32;
    gm._33 = a->_30 * b->_03 + a->_31 * b->_13 + a->_32 * b->_23 + a->_33 * b->_33;
    *d = gm;
}

/* Multiply just the linear parts, clearing the translation. */
void NuMtxMulR(NUMTX *d, NUMTX *a, NUMTX *b)
{
    gm._00 = a->_00 * b->_00 + a->_01 * b->_10 + a->_02 * b->_20;
    gm._01 = a->_00 * b->_01 + a->_01 * b->_11 + a->_02 * b->_21;
    gm._02 = a->_00 * b->_02 + a->_01 * b->_12 + a->_02 * b->_22;
    gm._03 = 0.0f;

    gm._10 = a->_10 * b->_00 + a->_11 * b->_10 + a->_12 * b->_20;
    gm._11 = a->_10 * b->_01 + a->_11 * b->_11 + a->_12 * b->_21;
    gm._12 = a->_10 * b->_02 + a->_11 * b->_12 + a->_12 * b->_22;
    gm._13 = 0.0f;

    gm._20 = a->_20 * b->_00 + a->_21 * b->_10 + a->_22 * b->_20;
    gm._21 = a->_20 * b->_01 + a->_21 * b->_11 + a->_22 * b->_21;
    gm._22 = a->_20 * b->_02 + a->_21 * b->_12 + a->_22 * b->_22;
    gm._23 = 0.0f;
    gm._30 = gm._31 = gm._32 = 0.0f;
    gm._33 = 1.0f;
    *d = gm;
}

/* Invert the upper 3 by 3 block by cofactors. Source and destination must be distinct. */
void NuMtxInvRSS(NUMTX *d, NUMTX *m)
{
    float invDet = 1.0f / MTX_DET3(m);

    d->_00 = (m->_11 * m->_22 - m->_12 * m->_21) * invDet;
    d->_10 = (m->_10 * m->_22 - m->_12 * m->_20) * -invDet;
    d->_20 = (m->_10 * m->_21 - m->_11 * m->_20) * invDet;
    d->_01 = (m->_01 * m->_22 - m->_02 * m->_21) * -invDet;
    d->_11 = (m->_00 * m->_22 - m->_02 * m->_20) * invDet;
    d->_21 = (m->_00 * m->_21 - m->_01 * m->_20) * -invDet;
    d->_02 = (m->_01 * m->_12 - m->_02 * m->_11) * invDet;
    d->_12 = (m->_00 * m->_12 - m->_02 * m->_10) * -invDet;
    d->_22 = (m->_00 * m->_11 - m->_01 * m->_10) * invDet;
    d->_33 = 1.0f;
    d->_03 = 0.0f;
    d->_13 = 0.0f;
    d->_23 = 0.0f;
    d->_30 = 0.0f;
    d->_31 = 0.0f;
    d->_32 = 0.0f;
}

/* Invert a full matrix by scaled pivoting. On a zero pivot leave the destination unchanged. */
void NuMtxInvH(NUMTX *d, NUMTX *m)
{
    sceVu0FMATRIX a;
    int pivot[4];
    int i, j, k;
    int n = 4;
    float best, ratio, sum, divisor, temp;

    a[0][0] = m->_00;
    a[0][1] = m->_01;
    a[0][2] = m->_02;
    a[0][3] = m->_03;
    a[1][0] = m->_10;
    a[1][1] = m->_11;
    a[1][2] = m->_12;
    a[1][3] = m->_13;
    a[2][0] = m->_20;
    a[2][1] = m->_21;
    a[2][2] = m->_22;
    a[2][3] = m->_23;
    a[3][0] = m->_30;
    a[3][1] = m->_31;
    a[3][2] = m->_32;
    a[3][3] = m->_33;

    for (k = 0; k < n; k++) {
        best = 0.0f;
        pivot[k] = 0;
        for (i = k; i < n; i++) {
            sum = 0.0f;
            for (j = k; j < n; j++)
                sum += NuFabs(a[i][j]);
            ratio = NuFabs(a[i][k]) / sum;
            if (ratio > best) {
                pivot[k] = i;
                best = ratio;
            }
        }
        if (best == 0.0f)
            return;

        if (pivot[k] != k) {
            for (j = 0; j < n; j++) {
                temp = a[k][j];
                a[k][j] = a[pivot[k]][j];
                a[pivot[k]][j] = temp;
            }
        }

        divisor = a[k][k];
        for (j = 0; j < n; j++) {
            if (j != k) {
                a[k][j] = -a[k][j] / divisor;
                for (i = 0; i < n; i++) {
                    if (i != k)
                        a[i][j] += a[i][k] * a[k][j];
                }
            }
        }
        for (i = 0; i < n; i++)
            a[i][k] /= divisor;
        a[k][k] = 1.0f / divisor;
    }

    /* Undo the row exchanges in reverse order, now on columns. */
    for (k = n - 1; k >= 0; k--) {
        if (pivot[k] != k) {
            for (i = 0; i < n; i++) {
                temp = a[i][k];
                a[i][k] = a[i][pivot[k]];
                a[i][pivot[k]] = temp;
            }
        }
    }

    d->_00 = a[0][0];
    d->_01 = a[0][1];
    d->_02 = a[0][2];
    d->_03 = a[0][3];
    d->_10 = a[1][0];
    d->_11 = a[1][1];
    d->_12 = a[1][2];
    d->_13 = a[1][3];
    d->_20 = a[2][0];
    d->_21 = a[2][1];
    d->_22 = a[2][2];
    d->_23 = a[2][3];
    d->_30 = a[3][0];
    d->_31 = a[3][1];
    d->_32 = a[3][2];
    d->_33 = a[3][3];
}

/* Align Z to the given vector while preserving all three axis lengths. */
void NuMtxAlignZ(NUMTX *m, NUVEC *axis)
{
    float xSqr = MAG_SQR(MTX_ROW(m, 0));
    float ySqr = MAG_SQR(MTX_ROW(m, 1));
    float zSqr = MAG_SQR(MTX_ROW(m, 2));
    float scale;

    scale = NuFsqrt(zSqr / MAG_SQR(axis));
    m->_20 = scale * axis->x;
    m->_21 = scale * axis->y;
    m->_22 = scale * axis->z;
    if (NuFabs(NuVecDot(MTX_ROW(m, 1), MTX_ROW(m, 2))) > ALIGN_Z_THRESHOLD) {
        NuVecCross(MTX_ROW(m, 1), MTX_ROW(m, 2), MTX_ROW(m, 0));
        scale = NuFsqrt(ySqr / MAG_SQR(MTX_ROW(m, 1)));
        RESCALE_AXIS(MTX_ROW(m, 1), scale);
        NuVecCross(MTX_ROW(m, 0), MTX_ROW(m, 1), MTX_ROW(m, 2));
        scale = NuFsqrt(xSqr / MAG_SQR(MTX_ROW(m, 0)));
        RESCALE_AXIS(MTX_ROW(m, 0), scale);
    } else {
        NuVecCross(MTX_ROW(m, 0), MTX_ROW(m, 1), MTX_ROW(m, 2));
        scale = NuFsqrt(xSqr / MAG_SQR(MTX_ROW(m, 0)));
        RESCALE_AXIS(MTX_ROW(m, 0), scale);
        NuVecCross(MTX_ROW(m, 1), MTX_ROW(m, 2), MTX_ROW(m, 0));
        scale = NuFsqrt(ySqr / MAG_SQR(MTX_ROW(m, 1)));
        RESCALE_AXIS(MTX_ROW(m, 1), scale);
    }
}

/* Point the X axis at the target from the matrix origin. */
void NuMtxLookAtX(NUMTX *m, NUVEC *target)
{
    NUVEC dir;

    TARGET_DIR(dir, target, m);
    ALIGN_AXIS(MTX_ROW(m, 0), MTX_ROW(m, 1), MTX_ROW(m, 2), &dir);
}

/* Point the Y axis at the target from the matrix origin. */
void NuMtxLookAtY(NUMTX *m, NUVEC *target)
{
    NUVEC dir;

    TARGET_DIR(dir, target, m);
    ALIGN_AXIS(MTX_ROW(m, 1), MTX_ROW(m, 2), MTX_ROW(m, 0), &dir);
}

/* Normalize X and Y, then rebuild Z and Y to form perpendicular axes. */
void NuMtxOrth(NUMTX *m)
{
    float scale;

    scale = 1.0f / NuFsqrt(MAG_SQR(MTX_ROW(m, 0)));
    RESCALE_AXIS(MTX_ROW(m, 0), scale);
    scale = 1.0f / NuFsqrt(MAG_SQR(MTX_ROW(m, 1)));
    RESCALE_AXIS(MTX_ROW(m, 1), scale);
    CROSS_AXES(MTX_ROW(m, 2), MTX_ROW(m, 0), MTX_ROW(m, 1));
    CROSS_AXES(MTX_ROW(m, 1), MTX_ROW(m, 2), MTX_ROW(m, 0));
}

/* Copy the zero matrix. */
void NuMtxSetZero(NUMTX *m)
{
    *m = numtx_zero;
}

/* Copy the identity matrix. */
void NuMtxSetIdentity(NUMTX *m)
{
    *m = numtx_identity;
}

/* Build a translation matrix. */
void NuMtxSetTranslation(NUMTX *m, NUVEC *t)
{
    m->_30 = t->x;
    m->_31 = t->y;
    m->_32 = t->z;
    m->_01 = m->_02 = m->_03 = m->_10 = m->_12 = m->_13 = m->_20 = m->_21 = m->_23 = 0.0f;
    m->_00 = m->_11 = m->_22 = m->_33 = 1.0f;
}

/* Build a diagonal scaling matrix. */
void NuMtxSetScale(NUMTX *m, NUVEC *scale)
{
    m->_00 = scale->x;
    m->_11 = scale->y;
    m->_22 = scale->z;
    m->_01 = m->_02 = m->_03 = m->_10 = m->_12 = m->_13 =
        m->_20 = m->_21 = m->_23 = m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Build a rotation about the X axis. */
void NuMtxSetRotationX(NUMTX *m, int angle)
{
    m->_11 = m->_22 = COS16(angle);
    m->_12 = SIN16(angle);
    m->_21 = -m->_12;
    m->_00 = 1.0f;
    m->_01 = m->_02 = m->_03 = m->_23 = m->_10 = m->_20 = m->_13 =
        m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Build a rotation about the Y axis. */
void NuMtxSetRotationY(NUMTX *m, int angle)
{
    m->_00 = m->_22 = COS16(angle);
    m->_20 = SIN16(angle);
    m->_02 = -m->_20;
    m->_11 = 1.0f;
    m->_01 = m->_10 = m->_03 = m->_23 = m->_12 = m->_21 = m->_13 =
        m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Build a rotation about the Z axis. */
void NuMtxSetRotationZ(NUMTX *m, int angle)
{
    m->_00 = m->_11 = COS16(angle);
    m->_01 = SIN16(angle);
    m->_10 = -m->_01;
    m->_22 = 1.0f;
    m->_02 = m->_12 = m->_03 = m->_23 = m->_20 = m->_21 = m->_13 =
        m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Build a rotation from the quaternion of a unit axis and its half-angle. */
void NuMtxSetRotationAxis(NUMTX *m, NUANG angle, NUVEC *axis)
{
    float s = SIN16(angle >> 1);
    float x = s * axis->x;
    float y = s * axis->y;
    float z = s * axis->z;
    float w = COS16(angle >> 1);
    float x2 = x + x;
    float y2 = y + y;
    float z2 = z + z;
    float wx = w * x2, wy = w * y2, wz = w * z2;
    float xx = x * x2, xy = x * y2, xz = x * z2;
    float yy = y * y2, yz = y * z2, zz = z * z2;

    m->_00 = 1.0f - (yy + zz);
    m->_01 = xy + wz;
    m->_02 = xz - wy;
    m->_10 = xy - wz;
    m->_11 = 1.0f - (xx + zz);
    m->_12 = yz + wx;
    m->_20 = xz + wy;
    m->_21 = yz - wx;
    m->_22 = 1.0f - (xx + yy);
    m->_03 = 0.0f;
    m->_13 = 0.0f;
    m->_23 = 0.0f;
    m->_30 = m->_31 = m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Translate the matrix in world space. */
void NuMtxTranslate(NUMTX *m, NUVEC *t)
{
    m->_30 += t->x;
    m->_31 += t->y;
    m->_32 += t->z;
}

/* Translate along the local axes. */
void NuMtxPreTranslate(NUMTX *m, NUVEC *t)
{
    m->_30 += t->x * m->_00 + t->y * m->_10 + t->z * m->_20;
    m->_31 += t->x * m->_01 + t->y * m->_11 + t->z * m->_21;
    m->_32 += t->x * m->_02 + t->y * m->_12 + t->z * m->_22;
}

/* Scale the columns, including the translation. */
void NuMtxScale(NUMTX *m, NUVEC *scale)
{
    m->_00 *= scale->x;
    m->_01 *= scale->y;
    m->_02 *= scale->z;
    m->_10 *= scale->x;
    m->_11 *= scale->y;
    m->_12 *= scale->z;
    m->_20 *= scale->x;
    m->_21 *= scale->y;
    m->_22 *= scale->z;
    m->_30 *= scale->x;
    m->_31 *= scale->y;
    m->_32 *= scale->z;
}

/* Return the lengths of the three basis vectors. */
NUVEC NuMtxGetScale(NUMTX *m)
{
    NUVEC scale;

    scale.x = NuFsqrt(MAG_SQR(MTX_ROW(m, 0)));
    scale.y = NuFsqrt(MAG_SQR(MTX_ROW(m, 1)));
    scale.z = NuFsqrt(MAG_SQR(MTX_ROW(m, 2)));
    return scale;
}

/* Scale the three basis vectors. */
void NuMtxPreScale(NUMTX *m, NUVEC *scale)
{
    m->_00 *= scale->x;
    m->_01 *= scale->x;
    m->_02 *= scale->x;
    m->_10 *= scale->y;
    m->_11 *= scale->y;
    m->_12 *= scale->y;
    m->_20 *= scale->z;
    m->_21 *= scale->z;
    m->_22 *= scale->z;
}

/* Rotate the basis and translation about the world X axis. */
void NuMtxRotateX(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_01;
    float y = m->_11;
    float z = m->_21;
    float t = m->_31;

    m->_01 = x * c - m->_02 * s;
    m->_02 = x * s + m->_02 * c;
    m->_11 = y * c - m->_12 * s;
    m->_12 = y * s + m->_12 * c;
    m->_21 = z * c - m->_22 * s;
    m->_22 = z * s + m->_22 * c;
    m->_31 = t * c - m->_32 * s;
    m->_32 = t * s + m->_32 * c;
}

/* Prepend a rotation about the local X axis. */
void NuMtxPreRotateX(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_10;
    float y = m->_11;
    float z = m->_12;

    m->_10 = c * x + s * m->_20;
    m->_11 = c * y + s * m->_21;
    m->_12 = c * z + s * m->_22;
    m->_20 = c * m->_20 - s * x;
    m->_21 = c * m->_21 - s * y;
    m->_22 = c * m->_22 - s * z;
}

/* Rotate the basis and translation about the world Y axis. */
void NuMtxRotateY(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_00;
    float y = m->_10;
    float z = m->_20;
    float t = m->_30;

    m->_00 = x * c + m->_02 * s;
    m->_02 = m->_02 * c - x * s;
    m->_10 = y * c + m->_12 * s;
    m->_12 = m->_12 * c - y * s;
    m->_20 = z * c + m->_22 * s;
    m->_22 = m->_22 * c - z * s;
    m->_30 = t * c + m->_32 * s;
    m->_32 = m->_32 * c - t * s;
}

/* Prepend a rotation about the local Y axis. */
void NuMtxPreRotateY(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_00;
    float y = m->_01;
    float z = m->_02;

    m->_00 = c * x - s * m->_20;
    m->_01 = c * y - s * m->_21;
    m->_02 = c * z - s * m->_22;
    m->_20 = s * x + c * m->_20;
    m->_21 = s * y + c * m->_21;
    m->_22 = s * z + c * m->_22;
}

/* Rotate the basis and translation about the world Z axis. */
void NuMtxRotateZ(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_00;
    float y = m->_10;
    float z = m->_20;
    float t = m->_30;

    m->_00 = x * c - m->_01 * s;
    m->_01 = x * s + m->_01 * c;
    m->_10 = y * c - m->_11 * s;
    m->_11 = y * s + m->_11 * c;
    m->_20 = z * c - m->_21 * s;
    m->_21 = z * s + m->_21 * c;
    m->_30 = t * c - m->_31 * s;
    m->_31 = t * s + m->_31 * c;
}

/* Prepend a rotation about the local Z axis. */
void NuMtxPreRotateZ(NUMTX *m, int angle)
{
    float c = COS16(angle);
    float s = SIN16(angle);
    float x = m->_00;
    float y = m->_01;
    float z = m->_02;

    m->_00 = c * x + s * m->_10;
    m->_01 = c * y + s * m->_11;
    m->_02 = c * z + s * m->_12;
    m->_10 = c * m->_10 - s * x;
    m->_11 = c * m->_11 - s * y;
    m->_12 = c * m->_12 - s * z;
}

/* Transpose the linear part, copying row 3 and leaving the perspective terms alone. */
void NuMtxTransposeR(NUMTX *d, NUMTX *m)
{
    float temp;

    TRANSPOSE_PAIR(d, m, _01, _10, temp);
    TRANSPOSE_PAIR(d, m, _02, _20, temp);
    TRANSPOSE_PAIR(d, m, _12, _21, temp);
    d->_00 = m->_00;
    d->_11 = m->_11;
    d->_22 = m->_22;
    d->_30 = m->_30;
    d->_31 = m->_31;
    d->_32 = m->_32;
    d->_33 = m->_33;
}

/* Transpose all four rows. Each off-diagonal pair is visited twice, so use distinct matrices. */
void NuMtxTranspose(NUMTX *d, NUMTX *m)
{
    float temp;

    TRANSPOSE_PAIR(d, m, _01, _10, temp);
    TRANSPOSE_PAIR(d, m, _02, _20, temp);
    TRANSPOSE_PAIR(d, m, _03, _30, temp);
    TRANSPOSE_PAIR(d, m, _10, _01, temp);
    TRANSPOSE_PAIR(d, m, _12, _21, temp);
    TRANSPOSE_PAIR(d, m, _13, _31, temp);
    TRANSPOSE_PAIR(d, m, _20, _02, temp);
    TRANSPOSE_PAIR(d, m, _21, _12, temp);
    TRANSPOSE_PAIR(d, m, _23, _32, temp);
    TRANSPOSE_PAIR(d, m, _30, _03, temp);
    TRANSPOSE_PAIR(d, m, _31, _13, temp);
    TRANSPOSE_PAIR(d, m, _32, _23, temp);
    d->_00 = m->_00;
    d->_11 = m->_11;
    d->_22 = m->_22;
    d->_33 = m->_33;
}

/* Invert a rigid transform by rotating its negated translation into local space. */
void NuMtxInv(NUMTX *d, NUMTX *m)
{
    float x = -m->_30;
    float y = -m->_31;
    float z = -m->_32;
    float temp;

    TRANSPOSE_PAIR(d, m, _01, _10, temp);
    TRANSPOSE_PAIR(d, m, _02, _20, temp);
    TRANSPOSE_PAIR(d, m, _12, _21, temp);
    d->_00 = m->_00;
    d->_11 = m->_11;
    d->_22 = m->_22;
    d->_30 = x * d->_00 + y * d->_10 + z * d->_20;
    d->_31 = x * d->_01 + y * d->_11 + z * d->_21;
    d->_32 = x * d->_02 + y * d->_12 + z * d->_22;
    d->_03 = d->_13 = d->_23 = 0.0f;
    d->_33 = 1.0f;
}

/* Invert an orthogonal basis by transposing it and clearing the translation. */
void NuMtxInvR(NUMTX *d, NUMTX *m)
{
    float temp;

    TRANSPOSE_PAIR(d, m, _01, _10, temp);
    TRANSPOSE_PAIR(d, m, _02, _20, temp);
    TRANSPOSE_PAIR(d, m, _12, _21, temp);
    d->_00 = m->_00;
    d->_11 = m->_11;
    d->_22 = m->_22;
    d->_30 = d->_31 = d->_32 = d->_03 = d->_13 = d->_23 = 0.0f;
    d->_33 = 1.0f;
}

/* Compute the determinant of the upper 3 by 3 block. */
float NuMtxDet3(NUMTX *m)
{
    return MTX_DET3(m);
}

/* Set the X axis and rebuild the other two axes by cross products. */
void NuMtxAlignX(NUMTX *m, NUVEC *axis)
{
    ALIGN_AXIS(MTX_ROW(m, 0), MTX_ROW(m, 1), MTX_ROW(m, 2), axis);
}

/* Set the Y axis and rebuild the other two axes by cross products. */
void NuMtxAlignY(NUMTX *m, NUVEC *axis)
{
    ALIGN_AXIS(MTX_ROW(m, 1), MTX_ROW(m, 2), MTX_ROW(m, 0), axis);
}

/* Point the Z axis at the target from the matrix origin. */
void NuMtxLookAtZ(NUMTX *m, NUVEC *target)
{
    NUVEC dir;

    TARGET_DIR(dir, target, m);
    NuMtxAlignZ(m, &dir);
}

/* Add the linear parts, clearing the translation. */
void NuMtxAddR(NUMTX *d, NUMTX *a, NUMTX *b)
{
    d->_00 = a->_00 + b->_00;
    d->_01 = a->_01 + b->_01;
    d->_02 = a->_02 + b->_02;
    d->_03 = 0.0f;
    d->_10 = a->_10 + b->_10;
    d->_11 = a->_11 + b->_11;
    d->_12 = a->_12 + b->_12;
    d->_13 = 0.0f;
    d->_20 = a->_20 + b->_20;
    d->_21 = a->_21 + b->_21;
    d->_22 = a->_22 + b->_22;
    d->_23 = 0.0f;
    d->_30 = 0.0f;
    d->_31 = 0.0f;
    d->_32 = 0.0f;
    d->_33 = 1.0f;
}

/* Subtract the linear parts, clearing the translation. */
void NuMtxSubR(NUMTX *d, NUMTX *a, NUMTX *b)
{
    d->_00 = a->_00 - b->_00;
    d->_01 = a->_01 - b->_01;
    d->_02 = a->_02 - b->_02;
    d->_03 = 0.0f;
    d->_10 = a->_10 - b->_10;
    d->_11 = a->_11 - b->_11;
    d->_12 = a->_12 - b->_12;
    d->_13 = 0.0f;
    d->_20 = a->_20 - b->_20;
    d->_21 = a->_21 - b->_21;
    d->_22 = a->_22 - b->_22;
    d->_23 = 0.0f;
    d->_30 = 0.0f;
    d->_31 = 0.0f;
    d->_32 = 0.0f;
    d->_33 = 1.0f;
}

/* Build the skew-symmetric matrix of a vector. */
void NuMtxSkewSymmetric(NUMTX *m, NUVEC *v)
{
    m->_00 = 0.0f;
    m->_01 = -v->z;
    m->_02 = v->y;
    m->_03 = 0.0f;
    m->_10 = v->z;
    m->_11 = 0.0f;
    m->_12 = -v->x;
    m->_13 = 0.0f;
    m->_20 = -v->y;
    m->_21 = v->x;
    m->_22 = 0.0f;
    m->_23 = 0.0f;
    m->_30 = 0.0f;
    m->_31 = 0.0f;
    m->_32 = 0.0f;
    m->_33 = 1.0f;
}

/* Extract the X axis from the matrix. */
void NuMtxGetXAxis(NUMTX *m, NUVEC *v)
{
    v->x = m->_00;
    v->y = m->_01;
    v->z = m->_02;
}

/* Extract the Y axis from the matrix. */
void NuMtxGetYAxis(NUMTX *m, NUVEC *v)
{
    v->x = m->_10;
    v->y = m->_11;
    v->z = m->_12;
}

/* Extract the Z axis from the matrix. */
void NuMtxGetZAxis(NUMTX *m, NUVEC *v)
{
    v->x = m->_20;
    v->y = m->_21;
    v->z = m->_22;
}

/* Extract the translation from the matrix. */
void NuMtxGetTranslation(NUMTX *m, NUVEC *v)
{
    v->x = m->_30;
    v->y = m->_31;
    v->z = m->_32;
}
