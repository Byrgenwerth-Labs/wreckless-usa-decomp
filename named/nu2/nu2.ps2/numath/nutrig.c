#include "nu2.h"

#define ATAN_STEPS 512
#define NU_THREE_QUARTERS (3 * NU_QUARTER_TURN)

/* Original first-octant arctangents, indexed by a slope from 0 to 1. */
static unsigned short ang[ATAN_STEPS + 1] = {
    0, 20, 41, 61, 81, 102, 122, 143, 163, 183, 204, 224,
    244, 265, 285, 305, 326, 346, 367, 387, 407, 428, 448, 468,
    489, 509, 529, 550, 570, 590, 610, 631, 651, 671, 692, 712,
    732, 752, 773, 793, 813, 833, 854, 874, 894, 914, 935, 955,
    975, 995, 1015, 1036, 1056, 1076, 1096, 1116, 1136, 1156, 1177, 1197,
    1217, 1237, 1257, 1277, 1297, 1317, 1337, 1357, 1377, 1397, 1417, 1437,
    1457, 1477, 1497, 1517, 1537, 1557, 1577, 1597, 1617, 1637, 1656, 1676,
    1696, 1716, 1736, 1756, 1775, 1795, 1815, 1835, 1854, 1874, 1894, 1914,
    1933, 1953, 1973, 1992, 2012, 2031, 2051, 2071, 2090, 2110, 2129, 2149,
    2168, 2188, 2207, 2227, 2246, 2266, 2285, 2305, 2324, 2343, 2363, 2382,
    2401, 2421, 2440, 2459, 2478, 2498, 2517, 2536, 2555, 2574, 2594, 2613,
    2632, 2651, 2670, 2689, 2708, 2727, 2746, 2765, 2784, 2803, 2822, 2841,
    2860, 2879, 2897, 2916, 2935, 2954, 2973, 2991, 3010, 3029, 3047, 3066,
    3085, 3103, 3122, 3141, 3159, 3178, 3196, 3215, 3233, 3252, 3270, 3289,
    3307, 3325, 3344, 3362, 3380, 3399, 3417, 3435, 3453, 3472, 3490, 3508,
    3526, 3544, 3562, 3580, 3599, 3617, 3635, 3653, 3670, 3688, 3706, 3724,
    3742, 3760, 3778, 3796, 3813, 3831, 3849, 3867, 3884, 3902, 3920, 3937,
    3955, 3972, 3990, 4007, 4025, 4042, 4060, 4077, 4095, 4112, 4129, 4147,
    4164, 4181, 4199, 4216, 4233, 4250, 4267, 4284, 4302, 4319, 4336, 4353,
    4370, 4387, 4404, 4421, 4438, 4454, 4471, 4488, 4505, 4522, 4539, 4555,
    4572, 4589, 4605, 4622, 4639, 4655, 4672, 4688, 4705, 4721, 4738, 4754,
    4771, 4787, 4803, 4820, 4836, 4852, 4869, 4885, 4901, 4917, 4933, 4949,
    4966, 4982, 4998, 5014, 5030, 5046, 5062, 5078, 5094, 5109, 5125, 5141,
    5157, 5173, 5188, 5204, 5220, 5235, 5251, 5267, 5282, 5298, 5313, 5329,
    5344, 5360, 5375, 5391, 5406, 5421, 5437, 5452, 5467, 5483, 5498, 5513,
    5528, 5543, 5559, 5574, 5589, 5604, 5619, 5634, 5649, 5664, 5679, 5694,
    5708, 5723, 5738, 5753, 5768, 5782, 5797, 5812, 5826, 5841, 5856, 5870,
    5885, 5899, 5914, 5928, 5943, 5957, 5972, 5986, 6000, 6015, 6029, 6043,
    6058, 6072, 6086, 6100, 6114, 6128, 6142, 6157, 6171, 6185, 6199, 6213,
    6227, 6240, 6254, 6268, 6282, 6296, 6310, 6323, 6337, 6351, 6365, 6378,
    6392, 6406, 6419, 6433, 6446, 6460, 6473, 6487, 6500, 6514, 6527, 6540,
    6554, 6567, 6580, 6594, 6607, 6620, 6633, 6646, 6660, 6673, 6686, 6699,
    6712, 6725, 6738, 6751, 6764, 6777, 6790, 6803, 6815, 6828, 6841, 6854,
    6867, 6879, 6892, 6905, 6917, 6930, 6943, 6955, 6968, 6980, 6993, 7005,
    7018, 7030, 7043, 7055, 7068, 7080, 7092, 7105, 7117, 7129, 7141, 7154,
    7166, 7178, 7190, 7202, 7214, 7226, 7238, 7250, 7262, 7274, 7286, 7298,
    7310, 7322, 7334, 7346, 7358, 7369, 7381, 7393, 7405, 7416, 7428, 7440,
    7451, 7463, 7475, 7486, 7498, 7509, 7521, 7532, 7544, 7555, 7566, 7578,
    7589, 7601, 7612, 7623, 7635, 7646, 7657, 7668, 7679, 7691, 7702, 7713,
    7724, 7735, 7746, 7757, 7768, 7779, 7790, 7801, 7812, 7823, 7834, 7845,
    7856, 7866, 7877, 7888, 7899, 7910, 7920, 7931, 7942, 7952, 7963, 7974,
    7984, 7995, 8005, 8016, 8026, 8037, 8047, 8058, 8068, 8079, 8089, 8100,
    8110, 8120, 8131, 8141, 8151, 8161, 8172, 8182, 8192
};
float NuTrigTable[NU_HALF_TURN] = { 0.0f };

/* Look up the angle of an unsigned pair within one quadrant. */
static inline unsigned short ixy(unsigned int y, unsigned int x)
{
    if (y > x)
        return NU_QUARTER_TURN - ang[x * ATAN_STEPS / y];
    return ang[y * ATAN_STEPS / x];
}

/* Convert integer coordinates to a table angle. */
NUANG NuAtani(int y, int x)
{
    if (!y)
        return x < 0 ? NU_HALF_TURN : 0;
    if (!x)
        return y < 0 ? NU_THREE_QUARTERS : NU_QUARTER_TURN;
    if (y < 0) {
        if (x < 0)
            return ixy(-y, -x) + NU_HALF_TURN;
        return -ixy(-y, x);
    }
    if (x < 0)
        return NU_HALF_TURN - ixy(y, -x);
    return ixy(y, x);
}

/* Look up the first-quadrant angle in radians. */
static inline float ixyrad(unsigned int y, unsigned int x)
{
    if (y > x)
        return (NU_QUARTER_TURN - ang[x * ATAN_STEPS / y]) * NU_RAD_PER_ANGLE;
    return ang[y * ATAN_STEPS / x] * NU_RAD_PER_ANGLE;
}

/* Convert integer coordinates to radians. */
float NuAtanf(int y, int x)
{
    if (!y)
        return x < 0 ? NU_PI : 0.0f;
    if (!x)
        return y < 0 ? NU_PI * 1.5f : NU_PI * 0.5f;
    if (y < 0) {
        if (x < 0)
            return ixyrad(-y, -x) + NU_PI;
        return -ixyrad(-y, x);
    }
    if (x < 0)
        return NU_PI - ixyrad(y, -x);
    return ixyrad(y, x);
}

/* Interpolate between adjacent entries, treating the diagonal as the last entry. */
static unsigned short fxyda(float y, float x)
{
    float slope;
    int index;

    if (y > x) {
        slope = x * ATAN_STEPS / y;
        index = (int)slope;
        slope -= index;
        return (NU_QUARTER_TURN - ang[index]) * (1.0f - slope) +
               (NU_QUARTER_TURN - ang[index + 1]) * slope;
    }
    if (y == x)
        return ang[(int)(y * ATAN_STEPS / x)];
    slope = y * ATAN_STEPS / x;
    index = (int)slope;
    slope -= index;
    return ang[index] * (1.0f - slope) + ang[index + 1] * slope;
}

/* Look up a first-quadrant angle from floating point coordinates. */
static inline unsigned short fxyd(float y, float x)
{
    if (y > x)
        return NU_QUARTER_TURN - ang[(int)(x * ATAN_STEPS / y)];
    return ang[(int)(y * ATAN_STEPS / x)];
}

/* Find a table angle without interpolation. */
NUANG NuAtan2D(float y, float x)
{
    if (y == 0.0f)
        return x < 0.0f ? NU_HALF_TURN : 0;
    if (x == 0.0f)
        return y < 0.0f ? NU_THREE_QUARTERS : NU_QUARTER_TURN;
    if (y < 0.0f) {
        if (x < 0.0f)
            return fxyd(-y, -x) + NU_HALF_TURN;
        return -fxyd(-y, x);
    }
    if (x < 0.0f)
        return NU_HALF_TURN - fxyd(y, -x);
    return fxyd(y, x);
}

/* Fill the sine table with one sample per two angle units. */
void NuTrigInit(void)
{
    int i;

    for (i = 0; i < NU_HALF_TURN; i++)
        NuTrigTable[i] = sin(i * (2.0f * NU_RAD_PER_ANGLE));
}

/* Convert the table angle to radians. */
float NuAtan2(float y, float x)
{
    return NuAtan2D(y, x) * NU_RAD_PER_ANGLE;
}

/* Find an interpolated table angle in the appropriate quadrant. */
NUANG NuAtan2DA(float y, float x)
{
    if (y == 0.0f)
        return x < 0.0f ? NU_HALF_TURN : 0;
    if (x == 0.0f)
        return y < 0.0f ? NU_THREE_QUARTERS : NU_QUARTER_TURN;
    if (y < 0.0f) {
        if (x < 0.0f)
            return fxyda(-y, -x) + NU_HALF_TURN;
        return -fxyda(-y, x);
    }
    if (x < 0.0f)
        return NU_HALF_TURN - fxyda(y, -x);
    return fxyda(y, x);
}

/* Add two angles and wrap to a signed turn. */
NUANG NuAngAdd(NUANG a, NUANG b)
{
    a = (a + b) & NU_ANGLE_MASK;
    if (a >= NU_HALF_TURN)
        a -= NU_TURN;
    return a;
}

/* Subtract two angles and wrap to a signed turn. */
NUANG NuAngSub(NUANG a, NUANG b)
{
    a = (a - b) & NU_ANGLE_MASK;
    if (a >= NU_HALF_TURN)
        a -= NU_TURN;
    return a;
}

/* Return the smallest positive power of two at least n. */
int NuPower2(int n)
{
    int power = 1;

    while (power < n)
        power <<= 1;
    return power;
}

/* Return the shortest signed angular difference. */
NUANG NuAngDiff(NUANG a, NUANG b)
{
    return NuAngSub(a, b);
}

/* Approximate arcsine in signed table units, clamping at the endpoints. */
short NuASin(float x)
{
    int positive = x >= 0.0f;
    int angle;

    if (!positive)
        x = -x;
    if (x >= 1.0f) {
        if (positive)
            return NU_QUARTER_TURN;
        else
            return -NU_QUARTER_TURN;
    }

    angle = (NU_PI * 0.5f - NuFsqrt(1.0f - x) *
            (1.5707288f + x * -0.2121144f + x * 0.0742610f * x + x * -0.0187293f * x * x)) *
            NU_ANGLES_PER_RAD;
    if (positive)
        return angle;
    return -angle;
}

/* Obtain arccosine from the complementary angle. */
short NuACos(float x)
{
    return NU_QUARTER_TURN - NuASin(x);
}
