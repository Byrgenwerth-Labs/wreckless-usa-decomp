#include "nu2.h"

/* VU0 test routine (guess: scratch test of VU0 accumulate and integer/fractional conversion).
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecTestVU0(NUVEC4 *a, NUVEC4 *b)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf17, 0x0(%0)\n\t"
        "lqc2 vf18, 0x0(%1)\n\t"
        "vsubaz.w ACC, vf17, vf17\n\t"
        "vmadda.w ACC, vf18, vf0\n\t"
        "vmsubaz.w ACC, vf0, vf18\n\t"
        "vmaddz.w vf21, vf0, vf17\n\t"
        "vftoi0.z vf22, vf17\n\t"
        "vitof0.z vf22, vf22\n\t"
        "vsub.z vf23, vf17, vf22\n\t"
        ".set reorder\n\t"
        :
        : "r"(a), "r"(b)
    );
}

/* Transform a 3D vector by a 4x4 matrix using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecMtxTransformVU0(NUVEC *d, NUVEC *v, NUMTX *m)
{
    __asm__(
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lqc2 vf21, 0x30(%2)\n\t"
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "vmulax.xyzw ACC, vf18, vf1\n\t"
        "vmadday.xyzw ACC, vf19, vf1\n\t"
        "vmaddaz.xyzw ACC, vf20, vf1\n\t"
        "vmaddw.xyzw vf1, vf21, vf0\n\t"
        "qmfc2 $8, vf1\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "$8", "$9", "$10", "memory"
    );
}

/* Transform a 4D vector by a 4x4 matrix with homogeneous perspective divide by w using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4MtxTransformHVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lqc2 vf21, 0x30(%2)\n\t"
        "vmulax.xyzw ACC, vf18, vf1\n\t"
        "vmadday.xyzw ACC, vf19, vf1\n\t"
        "vmaddaz.xyzw ACC, vf20, vf1\n\t"
        "vmaddw.xyzw vf2, vf21, vf0\n\t"
        "vdiv Q, vf0w, vf2w\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vmulq.xyz vf2, vf2, Q\n\t"
        "sqc2 vf2, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "memory"
    );
}

/* Inverse-transform a 3D vector by an orthonormal 4x4 matrix using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecInvMtxTransformVU0(NUVEC *d, NUVEC *v, NUMTX *m)
{
    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lqc2 vf21, 0x30(%2)\n\t"
        "lqc2 vf18, 0x0(%2)\n\t"
        "pextlw $8, $10, $8\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "vsub.xyz vf2, vf1, vf21\n\t"
        "vmul.xyz vf3, vf18, vf2\n\t"
        "vmul.xyz vf4, vf19, vf2\n\t"
        "vmul.xyz vf5, vf20, vf2\n\t"
        "vaddy.x vf3, vf3, vf3\n\t"
        "vaddx.y vf4, vf4, vf4\n\t"
        "vaddx.z vf5, vf5, vf5\n\t"
        "vaddz.x vf1, vf3, vf3\n\t"
        "vaddz.y vf1, vf4, vf4\n\t"
        "vaddy.z vf1, vf5, vf5\n\t"
        "qmfc2 $8, vf1\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "$8", "$9", "$10", "memory"
    );
}

/* Transform a 3D point by a matrix and return its 6-bit VU0 clip flags.
 * Written in hand-written VU0 macro-mode assembly. */
int NuVecClipTestPointVU0(NUVEC *v, NUMTX *m)
{
    int clip;

    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lqc2 vf21, 0x30(%2)\n\t"
        "vmulax.xyzw ACC, vf18, vf1\n\t"
        "vmadday.xyzw ACC, vf19, vf1\n\t"
        "vmaddaz.xyzw ACC, vf20, vf1\n\t"
        "vmaddw.xyzw vf2, vf21, vf0\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vclipw.xyz vf2xyz, vf2w\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "cfc2 $8, $vi18\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "andi %0, $8, 0x3f\n\t"
        : "=&r"(clip)
        : "r"(v), "r"(m)
        : "$8", "$9", "$10"
    );
    return clip;
}

/* Rotate a 3D vector by the upper 3x3 of a matrix using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecMtxRotateVU0(NUVEC *d, NUVEC *v, NUMTX *m)
{
    __asm__(
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "vmulax.xyzw ACC, vf18, vf1\n\t"
        "vmadday.xyzw ACC, vf19, vf1\n\t"
        "vmaddz.xyzw vf1, vf20, vf1\n\t"
        "qmfc2 $8, vf1\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "$8", "$9", "$10", "memory"
    );
}

/* Return the magnitude of a 3D vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVecMagVU0(NUVEC *v)
{
    float mag;

    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf3\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vsqrt Q, vf4x\n\t"
        "vwaitq\n\t"
        "vaddq.x vf5, vf0, Q\n\t"
        "qmfc2 $8, vf5\n\t"
        "mtc1 $8, %0\n\t"
        : "=f"(mag)
        : "r"(v)
        : "$8", "$9", "$10"
    );
    return mag;
}

/* Return the squared magnitude of a 3D vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVecMagSqrVU0(NUVEC *v)
{
    float mag_sqr;

    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf3\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "qmfc2 $8, vf4\n\t"
        "mtc1 $8, %0\n\t"
        : "=f"(mag_sqr)
        : "r"(v)
        : "$8", "$9", "$10"
    );
    return mag_sqr;
}

/* Return the distance between two 3D vectors using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVecDiffVU0(NUVEC *a, NUVEC *b)
{
    float dist;

    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "lwu $8, 0(%2)\n\t"
        "lwu $9, 4(%2)\n\t"
        "lwu $10, 8(%2)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf2\n\t"
        "vsub.xyz vf3, vf1, vf2\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vsqrt Q, vf4x\n\t"
        "vwaitq\n\t"
        "vaddq.x vf5, vf0, Q\n\t"
        "qmfc2 $8, vf5\n\t"
        "mtc1 $8, %0\n\t"
        : "=f"(dist)
        : "r"(a), "r"(b)
        : "$8", "$9", "$10"
    );
    return dist;
}

/* Return the squared distance between two 3D vectors using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVecDiffSqrVU0(NUVEC *a, NUVEC *b)
{
    float dist_sqr;

    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "lwu $8, 0(%2)\n\t"
        "lwu $9, 4(%2)\n\t"
        "lwu $10, 8(%2)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf2\n\t"
        "vsub.xyz vf3, vf1, vf2\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "qmfc2 $8, vf4\n\t"
        "mtc1 $8, %0\n\t"
        : "=f"(dist_sqr)
        : "r"(a), "r"(b)
        : "$8", "$9", "$10"
    );
    return dist_sqr;
}

/* Normalize a 3D vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecNormVU0(NUVEC *d, NUVEC *v)
{
    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf3\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vrsqrt Q, vf0w, vf4x\n\t"
        "vwaitq\n\t"
        "vmulq.xyz vf3, vf3, Q\n\t"
        "qmfc2 $8, vf3\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(v)
        : "$8", "$9", "$10", "memory"
    );
}

/* Linearly interpolate two 3D vectors as a * t + b * (1 - t) using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecLerpVU0(NUVEC *d, NUVEC *a, NUVEC *b, float t)
{
    __asm__(
        "lwu $8, 0(%2)\n\t"
        "lwu $9, 4(%2)\n\t"
        "lwu $10, 8(%2)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf2\n\t"
        "mfc1 $8, %3\n\t"
        "qmtc2 $8, vf3\n\t"
        "vmr32.w vf4, vf3\n\t"
        "vsub.w vf4, vf0, vf4\n\t"
        "vmulaw.xyz ACC, vf1, vf4\n\t"
        "vmaddx.xyz vf1, vf2, vf3\n\t"
        "qmfc2 $8, vf1\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(a), "r"(b), "f"(t)
        : "$8", "$9", "$10", "memory"
    );
}

/* Convert a 3D float vector to a 3D integer vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVecConvertToIntVU0(NUIVEC *d, NUVEC *v)
{
    __asm__(
        "lwu $8, 0(%1)\n\t"
        "lwu $9, 4(%1)\n\t"
        "lwu $10, 8(%1)\n\t"
        "pextlw $8, $10, $8\n\t"
        "pextlw $8, $9, $8\n\t"
        "qmtc2 $8, vf1\n\t"
        "vftoi0.xyz vf1, vf1\n\t"
        "qmfc2 $8, vf1\n\t"
        "pextuw $10, $8, $8\n\t"
        "prot3w $9, $8\n\t"
        "sw $8, 0(%0)\n\t"
        "sw $9, 4(%0)\n\t"
        "sw $10, 8(%0)\n\t"
        :
        : "r"(d), "r"(v)
        : "$8", "$9", "$10", "memory"
    );
}

/* Transform a 4D vector by a 4x4 matrix using VU0:
 * void NuVec4MtxTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot). */
__asm__(
    ".text\n\t"
    ".globl NuVec4MtxTransformVU0\n\t"
    ".ent NuVec4MtxTransformVU0\n"
    "NuVec4MtxTransformVU0:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf1, vf21, vf1\n\t"
    "jr $31\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    ".set reorder\n\t"
    ".end NuVec4MtxTransformVU0\n"
);

/* Transform two contiguous 4D vectors by a 4x4 matrix using VU0:
 * void NuVec4MtxTransformVU0x2(NUVEC4 *d, NUVEC4 *v, NUMTX *m).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot). */
__asm__(
    ".text\n\t"
    ".globl NuVec4MtxTransformVU0x2\n\t"
    ".ent NuVec4MtxTransformVU0x2\n"
    "NuVec4MtxTransformVU0x2:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "lqc2 vf2, 0x10($5)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf1, vf21, vf1\n\t"
    "vmulax.xyzw ACC, vf18, vf2\n\t"
    "vmadday.xyzw ACC, vf19, vf2\n\t"
    "vmaddaz.xyzw ACC, vf20, vf2\n\t"
    "vmaddw.xyzw vf2, vf21, vf2\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    "jr $31\n\t"
    "sqc2 vf2, 0x10($4)\n\t"
    ".set reorder\n\t"
    ".end NuVec4MtxTransformVU0x2\n"
);

/* Transform three contiguous 4D vectors by a 4x4 matrix using VU0:
 * void NuVec4MtxTransformVU0x3(NUVEC4 *d, NUVEC4 *v, NUMTX *m).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot). */
__asm__(
    ".text\n\t"
    ".globl NuVec4MtxTransformVU0x3\n\t"
    ".ent NuVec4MtxTransformVU0x3\n"
    "NuVec4MtxTransformVU0x3:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "lqc2 vf2, 0x10($5)\n\t"
    "lqc2 vf3, 0x20($5)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf1, vf21, vf1\n\t"
    "vmulax.xyzw ACC, vf18, vf2\n\t"
    "vmadday.xyzw ACC, vf19, vf2\n\t"
    "vmaddaz.xyzw ACC, vf20, vf2\n\t"
    "vmaddw.xyzw vf2, vf21, vf2\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf3\n\t"
    "vmadday.xyzw ACC, vf19, vf3\n\t"
    "vmaddaz.xyzw ACC, vf20, vf3\n\t"
    "vmaddw.xyzw vf3, vf21, vf3\n\t"
    "sqc2 vf2, 0x10($4)\n\t"
    "jr $31\n\t"
    "sqc2 vf3, 0x20($4)\n\t"
    ".set reorder\n\t"
    ".end NuVec4MtxTransformVU0x3\n"
);

/* Transform four contiguous 4D vectors by a 4x4 matrix using VU0:
 * void NuVec4MtxTransformVU0x4(NUVEC4 *d, NUVEC4 *v, NUMTX *m).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot). */
__asm__(
    ".text\n\t"
    ".globl NuVec4MtxTransformVU0x4\n\t"
    ".ent NuVec4MtxTransformVU0x4\n"
    "NuVec4MtxTransformVU0x4:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf2, 0x10($5)\n\t"
    "lqc2 vf3, 0x20($5)\n\t"
    "lqc2 vf4, 0x30($5)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf1, vf21, vf1\n\t"
    "vmulax.xyzw ACC, vf18, vf2\n\t"
    "vmadday.xyzw ACC, vf19, vf2\n\t"
    "vmaddaz.xyzw ACC, vf20, vf2\n\t"
    "vmaddw.xyzw vf2, vf21, vf2\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf3\n\t"
    "vmadday.xyzw ACC, vf19, vf3\n\t"
    "vmaddaz.xyzw ACC, vf20, vf3\n\t"
    "vmaddw.xyzw vf3, vf21, vf3\n\t"
    "sqc2 vf2, 0x10($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf4\n\t"
    "vmadday.xyzw ACC, vf19, vf4\n\t"
    "vmaddaz.xyzw ACC, vf20, vf4\n\t"
    "vmaddw.xyzw vf4, vf21, vf4\n\t"
    "sqc2 vf3, 0x20($4)\n\t"
    "jr $31\n\t"
    "sqc2 vf4, 0x30($4)\n\t"
    ".set reorder\n\t"
    ".end NuVec4MtxTransformVU0x4\n"
);

/* Inverse-transform a 4D vector (xyz) by an orthonormal 4x4 matrix using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4MtxInvTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lqc2 vf21, 0x30(%2)\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "vaddx.x vf12, vf0, vf18\n\t"
        "vaddx.y vf12, vf0, vf19\n\t"
        "vaddx.z vf12, vf0, vf20\n\t"
        "vaddy.x vf13, vf0, vf18\n\t"
        "vaddy.y vf13, vf0, vf19\n\t"
        "vaddy.z vf13, vf0, vf20\n\t"
        "vsub.xyz vf1, vf1, vf21\n\t"
        "vaddz.x vf14, vf0, vf18\n\t"
        "vaddz.y vf14, vf0, vf19\n\t"
        "vaddz.z vf14, vf0, vf20\n\t"
        "vmulax.xyz ACC, vf12, vf1\n\t"
        "vmadday.xyz ACC, vf13, vf1\n\t"
        "vmaddz.xyz vf1, vf14, vf1\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "memory"
    );
}

/* Transform a strided array of vectors by a 4x4 matrix using VU0:
 * void NuVecMtxTransformVU0NS(NUXFORMCFG *cfg).
 * Hand-written pipelined VU0 macro-mode assembly. */
__asm__(
    ".text\n\t"
    ".globl NuVecMtxTransformVU0NS\n\t"
    ".ent NuVecMtxTransformVU0NS\n"
    "NuVecMtxTransformVU0NS:\n\t"
    ".set noreorder\n\t"
    "lw $5, 4($4)\n\t"
    "lw $6, 8($4)\n\t"
    "lw $7, 0xc($4)\n\t"
    "lw $8, 0x10($4)\n\t"
    "lw $9, 0x14($4)\n\t"
    "lw $4, 0($4)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "sub $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "add $5, $5, $9\n"
    "1:\n\t"
    "add $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "add $5, $5, $9\n\t"
    "bnez $7, 1b\n\t"
    "sqc2 vf2, 0x0($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "add $4, $4, $8\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "sqc2 vf2, 0x0($4)\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end NuVecMtxTransformVU0NS\n"
);

/* Transform a strided array of vectors by a 4x4 matrix using VU0 and store only Z:
 * void NuVecMtxTransformZVU0NS(NUXFORMCFG *cfg).
 * Hand-written pipelined VU0 macro-mode assembly. */
__asm__(
    ".text\n\t"
    ".globl NuVecMtxTransformZVU0NS\n\t"
    ".ent NuVecMtxTransformZVU0NS\n"
    "NuVecMtxTransformZVU0NS:\n\t"
    ".set noreorder\n\t"
    "lw $5, 4($4)\n\t"
    "lw $6, 8($4)\n\t"
    "lw $7, 0xc($4)\n\t"
    "lw $8, 0x10($4)\n\t"
    "lw $9, 0x14($4)\n\t"
    "lw $4, 0($4)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "sub $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "add $5, $5, $9\n"
    "1:\n\t"
    "add $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "add $5, $5, $9\n\t"
    "vnop\n\t"
    "qmfc2 $10, vf2\n\t"
    "pexew $10, $10\n\t"
    "bnez $7, 1b\n\t"
    "sw $10, 0($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "add $4, $4, $8\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "qmfc2 $10, vf2\n\t"
    "pexew $10, $10\n\t"
    "sw $10, 0($4)\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end NuVecMtxTransformZVU0NS\n"
);

/* Transform a reverse-ordered array of NUVUTRI triangles with VU0, storing each
 * triangle's scaled summed Z into dst (walking backwards) and returning the minimum Z:
 * float XFormVuTriZ(float *dst, NUVUTRI *tris, NUMTX *mtx, int count).
 * Hand-written pipelined VU0 macro-mode assembly. */
__asm__(
    ".text\n\t"
    ".globl XFormVuTriZ\n\t"
    ".ent XFormVuTriZ\n"
    "XFormVuTriZ:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "lui $8, %hi(float_max)\n\t"
    "lw $8, %lo(float_max)($8)\n\t"
    "nop\n\t"
    "ctc2 $8, $vi21\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "vaddi.xyz vf4, vf0, I\n\t"
    "lui $8, %hi(ottri_scale)\n\t"
    "lw $8, %lo(ottri_scale)($8)\n\t"
    "nop\n\t"
    "ctc2 $8, $vi21\n\t"
    "lqc2 vf1, 0x10($5)\n\t"
    "lqc2 vf2, 0x40($5)\n\t"
    "lqc2 vf3, 0x70($5)\n\t"
    "addi $5, $5, -0xa0\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddaw.xyzw ACC, vf21, vf0\n"
    "1:\n\t"
    "vmaddax.xyzw ACC, vf18, vf2\n\t"
    "vmadday.xyzw ACC, vf19, vf2\n\t"
    "vmaddaz.xyzw ACC, vf20, vf2\n\t"
    "vmaddaw.xyzw ACC, vf21, vf0\n\t"
    "vmaddax.xyzw ACC, vf18, vf3\n\t"
    "vmadday.xyzw ACC, vf19, vf3\n\t"
    "vmaddaz.xyzw ACC, vf20, vf3\n\t"
    "vmaddw.xyzw vf6, vf21, vf0\n\t"
    "lqc2 vf1, 0x10($5)\n\t"
    "lqc2 vf2, 0x40($5)\n\t"
    "lqc2 vf3, 0x70($5)\n\t"
    "vmuli.xyz vf6, vf6, I\n\t"
    "addi $5, $5, -0xa0\n\t"
    "vmini.xyz vf4, vf4, vf6\n\t"
    "qmfc2 $8, vf6\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "addi $7, $7, -1\n\t"
    "pexew $8, $8\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddaw.xyzw ACC, vf21, vf0\n\t"
    "addi $4, $4, -4\n\t"
    "bne $0, $7, 1b\n\t"
    "sw $8, 4($4)\n\t"
    "qmfc2 $8, vf4\n\t"
    "pexew $8, $8\n\t"
    "mtc1 $8, $f0\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end XFormVuTriZ\n"
);

/* Transform a strided array of vectors by a 4x4 matrix using VU0 and store only W:
 * void NuVecMtxTransformWVU0NS(NUXFORMCFG *cfg).
 * Hand-written pipelined VU0 macro-mode assembly. */
__asm__(
    ".text\n\t"
    ".globl NuVecMtxTransformWVU0NS\n\t"
    ".ent NuVecMtxTransformWVU0NS\n"
    "NuVecMtxTransformWVU0NS:\n\t"
    ".set noreorder\n\t"
    "lw $5, 4($4)\n\t"
    "lw $6, 8($4)\n\t"
    "lw $7, 0xc($4)\n\t"
    "lw $8, 0x10($4)\n\t"
    "lw $9, 0x14($4)\n\t"
    "lw $4, 0($4)\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "sub $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "add $5, $5, $9\n"
    "1:\n\t"
    "add $4, $4, $8\n\t"
    "addi $7, $7, -1\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "add $5, $5, $9\n\t"
    "vnop\n\t"
    "qmfc2 $10, vf2\n\t"
    "pexew $10, $10\n\t"
    "pextuw $10, $10, $10\n\t"
    "pextuw $10, $10, $10\n\t"
    "bnez $7, 1b\n\t"
    "sw $10, 0($4)\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "vmaddw.xyzw vf2, vf21, vf0\n\t"
    "add $4, $4, $8\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "qmfc2 $10, vf2\n\t"
    "pexew $10, $10\n\t"
    "pextuw $10, $10, $10\n\t"
    "pextuw $10, $10, $10\n\t"
    "sw $10, 0($4)\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end NuVecMtxTransformWVU0NS\n"
);

/* Transform an array of n contiguous 4D vectors by a 4x4 matrix using VU0:
 * void NuVec4MtxTransformVU0N(NUVEC4 *d, NUVEC4 *v, NUMTX *m, int n).
 * Hand-written pipelined VU0 macro-mode assembly. */
__asm__(
    ".text\n\t"
    ".globl NuVec4MtxTransformVU0N\n\t"
    ".ent NuVec4MtxTransformVU0N\n"
    "NuVec4MtxTransformVU0N:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf18, 0x0($6)\n\t"
    "lqc2 vf19, 0x10($6)\n\t"
    "lqc2 vf20, 0x20($6)\n\t"
    "lqc2 vf21, 0x30($6)\n\t"
    "lqc2 vf1, 0x0($5)\n"
    "1:\n\t"
    "addiu $5, $5, 0x10\n\t"
    "addi $7, $7, -1\n\t"
    "vmulax.xyzw ACC, vf18, vf1\n\t"
    "vmadday.xyzw ACC, vf19, vf1\n\t"
    "vmaddaz.xyzw ACC, vf20, vf1\n\t"
    "addiu $4, $4, 0x10\n\t"
    "vmaddw.xyzw vf2, vf21, vf1\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "bnez $7, 1b\n\t"
    "sqc2 vf2, -0x10($4)\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end NuVec4MtxTransformVU0N\n"
);

/* Rotate a 4D vector (xyz) by the upper 3x3 of a matrix using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4MtxRotateVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf18, 0x0(%2)\n\t"
        "lqc2 vf19, 0x10(%2)\n\t"
        "lqc2 vf20, 0x20(%2)\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "vmulax.xyz ACC, vf18, vf1\n\t"
        "vmadday.xyz ACC, vf19, vf1\n\t"
        "vmaddz.xyz vf1, vf20, vf1\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v), "r"(m)
        : "memory"
    );
}

/* Return the xyz magnitude of a 4D vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVec4MagVU0(NUVEC4 *v)
{
    float mag;

    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf3, 0x0(%1)\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vsqrt Q, vf4x\n\t"
        "vwaitq\n\t"
        "vaddq.x vf5, vf0, Q\n\t"
        "qmfc2 $8, vf5\n\t"
        "mtc1 $8, %0\n\t"
        ".set reorder\n\t"
        : "=f"(mag)
        : "r"(v)
        : "$8"
    );
    return mag;
}

/* Return the squared xyz magnitude of a 4D vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVec4MagSqrVU0(NUVEC4 *v)
{
    float mag_sqr;

    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf3, 0x0(%1)\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "qmfc2 $8, vf4\n\t"
        "mtc1 $8, %0\n\t"
        ".set reorder\n\t"
        : "=f"(mag_sqr)
        : "r"(v)
        : "$8"
    );
    return mag_sqr;
}

/* Return the xyz distance between two 4D vectors using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVec4DiffVU0(NUVEC4 *a, NUVEC4 *b)
{
    float dist;

    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "lqc2 vf2, 0x0(%2)\n\t"
        "vsub.xyz vf3, vf1, vf2\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vsqrt Q, vf4x\n\t"
        "vwaitq\n\t"
        "vaddq.x vf5, vf0, Q\n\t"
        "qmfc2 $8, vf5\n\t"
        "mtc1 $8, %0\n\t"
        ".set reorder\n\t"
        : "=f"(dist)
        : "r"(a), "r"(b)
        : "$8"
    );
    return dist;
}

/* Return the squared xyz distance between two 4D vectors using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
float NuVec4DiffSqrVU0(NUVEC4 *a, NUVEC4 *b)
{
    float dist_sqr;

    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "lqc2 vf2, 0x0(%2)\n\t"
        "vsub.xyz vf3, vf1, vf2\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "qmfc2 $8, vf4\n\t"
        "mtc1 $8, %0\n\t"
        ".set reorder\n\t"
        : "=f"(dist_sqr)
        : "r"(a), "r"(b)
        : "$8"
    );
    return dist_sqr;
}

/* Normalize the xyz components of a 4D vector (preserving w) using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4NormVU0(NUVEC4 *d, NUVEC4 *v)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf3, 0x0(%1)\n\t"
        "vmul.xyz vf4, vf3, vf3\n\t"
        "vaddy.x vf4, vf4, vf4\n\t"
        "vaddz.x vf4, vf4, vf4\n\t"
        "vrsqrt Q, vf0w, vf4x\n\t"
        "vwaitq\n\t"
        "vmulq.xyz vf3, vf3, Q\n\t"
        "sqc2 vf3, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v)
        : "memory"
    );
}

/* Add two 4D vectors using VU0:
 * void NuVec4AddVU0(NUVEC4 *d, NUVEC4 *a, NUVEC4 *b).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot,
 * followed by a trailing nop). */
__asm__(
    ".text\n\t"
    ".globl NuVec4AddVU0\n\t"
    ".ent NuVec4AddVU0\n"
    "NuVec4AddVU0:\n\t"
    ".set noreorder\n\t"
    "lqc2 vf1, 0x0($5)\n\t"
    "lqc2 vf2, 0x0($6)\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "vadd.xyzw vf1, vf1, vf2\n\t"
    "vnop\n\t"
    "vnop\n\t"
    "jr $31\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end NuVec4AddVU0\n"
);

/* Linearly interpolate two 4D vectors as a * (*t) + b * (1 - *t) using VU0:
 * void NuVec4LerpVU0(NUVEC4 *d, NUVEC4 *a, NUVEC4 *b, float *t) (guess: t is float *).
 * Hand-written VU0 macro-mode assembly (sqc2 is placed in the jr $ra delay slot). */
__asm__(
    ".text\n\t"
    ".globl NuVec4LerpVU0\n\t"
    ".ent NuVec4LerpVU0\n"
    "NuVec4LerpVU0:\n\t"
    ".set noreorder\n\t"
    "lwu $8, 0($7)\n\t"
    "lqc2 vf1, 0x0($6)\n\t"
    "qmtc2 $8, vf3\n\t"
    "lqc2 vf2, 0x0($5)\n\t"
    "vsubx.w vf4, vf0, vf3\n\t"
    "vmulax.xyzw ACC, vf2, vf3\n\t"
    "vmaddw.xyzw vf1, vf1, vf4\n\t"
    "jr $31\n\t"
    "sqc2 vf1, 0x0($4)\n\t"
    ".set reorder\n\t"
    ".end NuVec4LerpVU0\n"
);

/* Convert a 4D float vector to a 4D integer vector using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4ConvertToIntVU0(NUIVEC4 *d, NUVEC4 *v)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "vftoi0.xyzw vf1, vf1\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v)
        : "memory"
    );
}

/* Scale all four components of a 4D vector by a scalar using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4ScaleVU0(NUVEC4 *d, NUVEC4 *v, float scale)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, vf2\n\t"
        "vmulx.xyzw vf1, vf1, vf2\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v), "f"(scale)
        : "$8", "memory"
    );
}

/* Scale the xyz components of a 4D vector (preserving w) by a scalar using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4ScaleXYZVU0(NUVEC4 *d, NUVEC4 *v, float scale)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, vf2\n\t"
        "vmulx.xyz vf1, vf1, vf2\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v), "f"(scale)
        : "$8", "memory"
    );
}

/* Perspective-divide the xyz components of a 4D vector by w (preserving w) using VU0.
 * Written in hand-written VU0 macro-mode assembly. */
void NuVec4PersXYZVU0(NUVEC4 *d, NUVEC4 *v)
{
    __asm__(
        ".set noreorder\n\t"
        "lqc2 vf1, 0x0(%1)\n\t"
        "vdiv Q, vf0w, vf1w\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vmulq.xyz vf1, vf1, Q\n\t"
        "sqc2 vf1, 0x0(%0)\n\t"
        ".set reorder\n\t"
        :
        : "r"(d), "r"(v)
        : "memory"
    );
}
