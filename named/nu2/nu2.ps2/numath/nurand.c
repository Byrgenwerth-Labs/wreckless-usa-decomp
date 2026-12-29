#include "nu2.h"

static NURAND global_rand = { 1 };
static long fseed = 0;
int NuWindQS = 0x1365;

#define WIND_MULT 0x24cd
#define WIND_MASK 0xffff
#define RAND_MULT 16807
#define RAND_MOD 2147483647
#define RAND_QUOT 127773
#define RAND_REM 2836
#define RAND_MASK 123459876
#define SEED_MULT 1664525
#define SEED_ADD 1013904223
#define FLOAT_FRACTION 0x007fffff
#define FLOAT_ONE 0x3f800000

/* Advance the 16-bit wind generator. */
int NuWindRand(void)
{
    NuWindQS = (NuWindQS * WIND_MULT + 1) & WIND_MASK;
    return NuWindQS;
}

/* Select a caller's random stream or the shared stream and seed it. */
void NuRandSetSeed(NURAND *state, int seed)
{
    if (!state)
        state = &global_rand;
    state->idum = seed;
}

/* Advance the masked Park-Miller generator and return its new state. */
int NuRand(NURAND *state)
{
    int k;

    if (state) {
        if (!state->idum)
            state->idum = 1;
    } else {
        state = &global_rand;
    }

    state->idum ^= RAND_MASK;
    k = state->idum / RAND_QUOT;
    state->idum = RAND_MULT * (state->idum - k * RAND_QUOT) - k * RAND_REM;
    if (state->idum < 0)
        state->idum += RAND_MOD;
    state->idum ^= RAND_MASK;
    return state->idum;
}

/* Scale a masked random integer into the unit interval. */
float NuFloatRand(NURAND *state)
{
    return NuRand(state) * (1.0f / RAND_MOD);
}

/* Fill the mantissa of a number in [1,2) and shift it down by one. */
float NuRandFloat(void)
{
    NuFloatBits value;
    fseed = fseed * SEED_MULT + SEED_ADD;
    value.bits = (fseed & FLOAT_FRACTION) | FLOAT_ONE;
    return value.f - 1.0f;
}

/* Return the low word of the new congruential seed. */
int NuRandInt(void)
{
    fseed = fseed * SEED_MULT + SEED_ADD;
    return fseed;
}

/* Start the congruential generator at seed. */
void NuRandSeed(int seed)
{
    fseed = seed;
}

/* Read back its full state. */
long NuRandReadSeed(void)
{
    return fseed;
}
