#include "nu2.h"

static float fetol = 0.01f;

/* Clear the sign bit. */
float NuFabs(float x)
{
    NuFloatBits value;
    value.f = x;
    value.bits &= NU_MAG_BITS;
    return value.f;
}

/* Set the sign bit. */
float NuFnabs(float x)
{
    NuFloatBits value;
    value.f = x;
    value.bits |= NU_SIGN_BIT;
    return value.f;
}

/* Reverse the sign bit. */
float NuFneg(float x)
{
    NuFloatBits value;
    value.f = x;
    value.bits ^= NU_SIGN_BIT;
    return value.f;
}

/* Return one with the sign of x, including signed zero. */
float NuFsign(float x)
{
    NuFloatBits value;
    value.f = x;
    return value.bits & NU_SIGN_BIT ? -1.0f : 1.0f;
}

/* Test whether two numbers are closer than the current tolerance. */
int NuEquiv(float a, float b)
{
    return NuFabs(a - b) < fetol;
}

/* Set the absolute tolerance used by NuEquiv. */
void NuEquivTollerance(float tolerance)
{
    fetol = tolerance;
}

/* Round down, correcting truncation for negative fractions. */
float NuFloor(float x)
{
    float whole = (int)x;
    if (x < whole)
        return whole - 1.0f;
    return whole;
}
