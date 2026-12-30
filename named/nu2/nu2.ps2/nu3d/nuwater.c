#include "nu3d.h"

#define WATER_STEP 0.1f
#define WATER_SEED 17
#define WATER_COUNT 32
#define WATER_VU_BASE 0x1b2
#define WATER_UNPACK VIF_UNPACK_V4_32(WATER_COUNT, WATER_VU_BASE)
#define WATER_DEFAULT 0xffffffffU
#define WATER_ANGLE 6.284f
#define FX_WATER 4
#define FX_WATER_COPY 0x84
#define FX_WATER_LAST 0x86

static float theta_step = WATER_STEP;
static int water_use_ref_tables = 0;
static int water_initialised = 0;
static float theta = 0.7f;
static unsigned int nwater_tables = 0;
int nuwater_rt = 0;
static NuWaterTable water_table[16];

/* Discard the cached tables and release the screen copy. */
void NuWaterTerminate(void)
{
    water_initialised = 0;
    nwater_tables = 0;
    NuRndrCopyScreenTerminate();
}

/* Generate a repeatable wave pattern and write its view-space offsets to VU memory. */
static float *createWaterTable(NUMTL *mtl, RNDRSTREAM *stream, float scale, float phase)
{
    NUVEC wave, offset;
    NUMTX inv;
    NUVEC half = {0.5f, 0.5f, 0.5f};
    float amplitude, angle;
    float *table;
    int i;
    NuMtxInvR(&inv, &global_camera.mtx);
    NuMtxScale(&inv, &half);
    phase *= mtl->fx1.f32;
    amplitude = mtl->fx4.f32 * scale;
    inv._03 = inv._13 = inv._23 = 0.0f;
    stream->ptr.voidptr = vpDmaTag_Cnt(stream->ptr.voidptr);
    *stream->ptr.u32++ = 0;
    *stream->ptr.u32++ = 0;
    *stream->ptr.u32++ = VIF_FLUSHE;
    *stream->ptr.u32++ = WATER_UNPACK;
    table = stream->ptr.f32;
    NuRandSeed(WATER_SEED);
    for (i = WATER_COUNT - 1; i >= 0; i--) {
        angle = phase * (NuRandFloat() * 0.4f + 0.8f) + NuRandFloat() * WATER_ANGLE;
        angle *= NU_ANGLES_PER_RAD;
        wave.x = SIN16(angle) * amplitude;
        wave.y = 0.0f;
        angle = phase * (NuRandFloat() * 0.4f + 0.7f) + NuRandFloat() * WATER_ANGLE;
        angle *= NU_ANGLES_PER_RAD;
        wave.z = SIN16(angle) * amplitude;
        NuVecMtxTransformH(&offset, &wave, &inv);
        *stream->ptr.f32++ = offset.x;
        *stream->ptr.f32++ = offset.y;
        *stream->ptr.f32++ = 1.0f;
        *stream->ptr.f32++ = wave.x;
    }
    stream->ptr.voidptr = vpDmaTag_Close(stream->ptr.voidptr);
    return table;
}

/* Find the table already generated for these material parameters. */
static inline float *findTable(float speed, float amplitude)
{
    unsigned int i;
    for (i = 0; i < nwater_tables; i++) {
        NuWaterTable *table = &water_table[i];
        if (table->speed == speed && table->amplitude == amplitude)
            return table->data;
    }
    return NULL;
}

/* Copy the screen on pass one, then supply a new or reused water table. */
void NuWaterRndrStreamCallback(NUMTL *mtl, RNDRSTREAM *stream, int pass)
{
    float *data;
    if (mtl->fxid == FX_WATER_COPY && pass == 1)
        NuRndrCopyScreen(stream);
    switch (pass) {
    case 2:
        if (water_use_ref_tables) {
            data = findTable(mtl->fx1.f32, mtl->fx4.f32);
            if (data) {
                stream->ptr.voidptr = vpDmaTag_RefEx(stream->ptr.voidptr, data, VIF_FLUSHE, WATER_UNPACK);
                stream->ptr.dmatag[-1].qwc = WATER_COUNT;
            } else {
                NuWaterTable *table = &water_table[nwater_tables];
                table->speed = mtl->fx1.f32;
                table->amplitude = mtl->fx4.f32;
                data = createWaterTable(mtl, stream, WATER_STEP, theta);
                water_table[nwater_tables++].data = data;
            }
        } else {
            data = createWaterTable(mtl, stream, WATER_STEP, theta);
        }
        break;
    }
}

/* Acquire the screen texture used for water. */
void NuWaterInit(void)
{
    nuwater_rt = NuRndrCopyScreenInit();
}

/* The standalone water render hook is empty in this build. */
void NuWaterRender(void)
{
}

/* Override selected water parameters and update the VU scale. */
void NuWaterOverride(float fx1, float fx2, float fx3, float fx4)
{
    NUMTL *mtl;
    float unchanged = WATER_DEFAULT;
    for (mtl = NuMtlIterate(1); mtl; mtl = NuMtlIterate(0)) {
        switch (mtl->fxid) {
        case FX_WATER:
        case FX_WATER_COPY:
        case FX_WATER_COPY + 1:
        case FX_WATER_LAST:
            if (fx1 != unchanged) mtl->fx1.f32 = fx1;
            if (fx2 != unchanged) mtl->fx2.f32 = fx2;
            if (fx3 != unchanged) mtl->fx3.f32 = fx3;
            if (fx4 != unchanged) mtl->fx4.f32 = fx4;
            if (mtl->fxid == FX_WATER_LAST)
                mtl->vuattr.f32[2] = mtl->fx3.f32 / mtl->fx4.f32;
            else
                mtl->vuattr.f32[2] = mtl->fx2.f32 / 48.0f / mtl->fx4.f32;
            break;
        }
    }
}

/* Set the phase increment. */
void NuWaterSpeed(float speed)
{
    theta_step = speed * WATER_STEP;
}

/* Advance the phase and start a new table cache. */
void NuWaterReset(void)
{
    water_use_ref_tables = 1;
    nwater_tables = 0;
    theta += theta_step;
}
