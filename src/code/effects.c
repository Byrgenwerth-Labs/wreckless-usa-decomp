// effects.c -- smoke, sparks and explosions, made from nu2's particles

#include "common.h"

NUFNT *app_fnt = NULL;
static NUVEC objpos;
static NUCAMERA *eff_camera;
int eff_keys[27];

/*
================
EFFECTS_reset

Lets 200 steps of the particles pass, so that they burn out, and removes all of them
================
*/
void EFFECTS_reset(void)
{
    int i;

    for (i = 0; i < 200; i++) {
        Debris(0);
    }
    edppDestroyAllParticles();
    ParticleReset();
}

/*
================
EFFECTS_init

Loads the particles' texture and descriptions and looks up the 27 effects of the game by name. eff_keys holds
what was found; the other functions take an index into it.
================
*/
void EFFECTS_init(void)
{
    int i;
    VARIPTR big_buffer;
    VARIPTR big_buffer_ptr;

    eff_camera = NuCameraCreate();
    if (!eff_camera) {
        NuErrorProlog("code/effects.c", 49)("unable to allocate camera");
    }

    big_buffer.voidptr = NuMemAllocFn(0x100000, "code/effects.c", 52);
    big_buffer_ptr.voidptr = big_buffer.voidptr;

    DebrisSetup(&big_buffer_ptr, "effects\\particle.pnt", 128);
    eff_camera->farclip = 40000.0f;

    ParticleReset();
    if (NuFileSize("effects\\general.ptl") > 0) {
        edppLoadPage("effects\\general.ptl", 0, 0);
    }

    for (i = 0; i < 27; i++) {
        eff_keys[i] = -1;
    }
    eff_keys[0] = LookupDebrisEffect("ROCKETTRAIL");
    eff_keys[1] = LookupDebrisEffect("S17");
    eff_keys[2] = LookupDebrisEffect("DUST1");
    eff_keys[3] = LookupDebrisEffect("S1");
    eff_keys[4] = LookupDebrisEffect("S2");
    eff_keys[5] = LookupDebrisEffect("S14");
    eff_keys[6] = LookupDebrisEffect("S15");
    eff_keys[7] = LookupDebrisEffect("S16");
    eff_keys[8] = LookupDebrisEffect("S3");
    eff_keys[9] = LookupDebrisEffect("S4");
    eff_keys[10] = LookupDebrisEffect("S5");
    eff_keys[11] = LookupDebrisEffect("S6");
    eff_keys[12] = LookupDebrisEffect("S7");
    eff_keys[13] = LookupDebrisEffect("S8");
    eff_keys[14] = LookupDebrisEffect("S9");
    eff_keys[15] = LookupDebrisEffect("S10");
    eff_keys[16] = LookupDebrisEffect("S11");
    eff_keys[17] = LookupDebrisEffect("S12");
    eff_keys[18] = LookupDebrisEffect("S13");
    eff_keys[19] = LookupDebrisEffect("HELI");
    eff_keys[20] = LookupDebrisEffect("CLOUD");
    eff_keys[21] = LookupDebrisEffect("S18");
    eff_keys[22] = LookupDebrisEffect("S19");
    eff_keys[23] = LookupDebrisEffect("S20");
    eff_keys[24] = LookupDebrisEffect("S21");
    eff_keys[25] = LookupDebrisEffect("BLACKEXP");
    eff_keys[26] = LookupDebrisEffect("GENDUST");
}

/*
================
EFFECTS_render

Moves the particles on, if things may move, and draws them, unless drawing is switched off
================
*/
void EFFECTS_render(void)
{
    if (moveallowed) {
        Debris(0);
    }
    if (nodraw == 0) {
        DebrisDraw(0, 1);
        DebrisDraw(0, 0);
    }
}

/*
================
EFFECTS_trigger

Starts one shot of an effect at a point of the world. Nothing happens in a pause, or when the effect wasn't
found.
================
*/
void EFFECTS_trigger(float x, float y, float z, int eff_num)
{
    if (paused) {
        return;
    }
    if (eff_keys[eff_num] != -1) {
        objpos.x = x;
        objpos.y = y;
        objpos.z = z;
        AddVariableShotDebrisEffectMtx3(eff_keys[eff_num], &objpos, NULL, 1, NULL, NULL);
    }
}

/*
================
EFFECTS_trigger_qty

The same as EFFECTS_trigger, with qty shots
================
*/
void EFFECTS_trigger_qty(float x, float y, float z, int eff_num, int qty)
{
    if (paused) {
        return;
    }
    if (eff_keys[eff_num] != -1) {
        objpos.x = x;
        objpos.y = y;
        objpos.z = z;
        AddVariableShotDebrisEffectMtx3(eff_keys[eff_num], &objpos, NULL, qty, NULL, NULL);
    }
}

/*
================
EFFECTS_trigger_roty

The same as EFFECTS_trigger, turned around the upright axis by angle (0x10000 is a whole circle)
================
*/
void EFFECTS_trigger_roty(float x, float y, float z, int eff_num, int angle)
{
    NUMTX mtx;

    if (paused) {
        return;
    }
    if (eff_keys[eff_num] != -1) {
        mtx = numtx_identity;
        NuMtxRotateY(&mtx, angle);
        objpos.x = x;
        objpos.y = y;
        objpos.z = z;
        AddVariableShotDebrisEffectMtx3(eff_keys[eff_num], &objpos, NULL, 1, &mtx, NULL);
    }
}

/*
================
EFFECTS_trigger_roty_mtx

The same as EFFECTS_trigger_roty. mtx isn't used.
================
*/
void EFFECTS_trigger_roty_mtx(float x, float y, float z, int eff_num, int angle, NUMTX *mtx)
{
    NUMTX mtx2;

    if (paused) {
        return;
    }
    if (eff_keys[eff_num] != -1) {
        mtx2 = numtx_identity;
        NuMtxRotateY(&mtx2, angle);
        objpos.x = x;
        objpos.y = y;
        objpos.z = z;
        AddVariableShotDebrisEffectMtx3(eff_keys[eff_num], &objpos, NULL, 1, &mtx2, NULL);
    }
}

/*
================
EFFECTS_sparks

Starts 32 shots of an effect at a point. dir isn't used.
================
*/
void EFFECTS_sparks(NUVEC pos, NUVEC dir, int type)
{
    if (paused) {
        return;
    }
    if (eff_keys[type] != -1) {
        AddVariableShotDebrisEffectMtx3(eff_keys[type], &pos, NULL, 32, NULL, NULL);
    }
}

/*
================
EFFECTS_wallsparks

Sparks and dust where a car touches a wall, in every second frame
================
*/
void EFFECTS_wallsparks(float dx, float dy, float dz)
{
    if (SS_clock & 1) {
        EFFECTS_trigger_qty(dx, dy, dz, 13, 32);
        EFFECTS_trigger_qty(dx, dy, dz, 10, 16);
    }
}

/*
================
EFFECTS_car2car_sparks

Three effects half-way between two cars, in every second frame
================
*/
void EFFECTS_car2car_sparks(int id1, int id2)
{
    float dx;
    float dy;
    float dz;

    if ((SS_clock + id1) & 1) {
        dx = vehicle[id1].pos.x + (vehicle[id2].pos.x - vehicle[id1].pos.x) / 2.0f;
        dy = vehicle[id1].pos.y + (vehicle[id2].pos.y - vehicle[id1].pos.y) / 2.0f;
        dz = vehicle[id1].pos.z + (vehicle[id2].pos.z - vehicle[id1].pos.z) / 2.0f;

        EFFECTS_trigger(dx, dy, dz, 15);
        EFFECTS_trigger(dx, dy, dz, 16);
        EFFECTS_trigger(dx, dy, dz, 26);
    }
}

/*
================
EFFECTS_blood

Does nothing
================
*/
void EFFECTS_blood(float dx, float dy, float dz)
{
}

/*
================
EFFECTS_coll_debris

Starts the effect of something that was hit. The upper half of type is the number of shots, 0 for 32, and the
lower half the effect.
================
*/
void EFFECTS_coll_debris(int type, float dx, float dy, float dz)
{
    int qty;

    qty = type >> 16;
    type &= 0xFFFF;
    if (qty == 0) {
        qty = 32;
    }
    EFFECTS_trigger_qty(dx, dy, dz, type, qty);
}

/*
================
EFFECTS_tyresmoke

Smoke at all four wheels of a car, in every second frame. Cars of the template DRIVER, people on foot, have
none.
================
*/
void EFFECTS_tyresmoke(int id)
{
    float dx;
    float dy;
    float dz;

    if ((SS_clock + id) & 1) {
        if (vehicle[id].ctemplate != &car_template[DRIVER]) {
            dx = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.x;
            dy = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.y;
            dz = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.z;
            EFFECTS_trigger(dx, dy, dz, 2);
            dx = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.x;
            dy = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.y;
            dz = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.z;
            EFFECTS_trigger(dx, dy, dz, 2);
            dx = vehicle[id].wheel[BACK_LEFT].old_tyre_position.x;
            dy = vehicle[id].wheel[BACK_LEFT].old_tyre_position.y;
            dz = vehicle[id].wheel[BACK_LEFT].old_tyre_position.z;
            EFFECTS_trigger(dx, dy, dz, 2);
            dx = vehicle[id].wheel[BACK_RIGHT].old_tyre_position.x;
            dy = vehicle[id].wheel[BACK_RIGHT].old_tyre_position.y;
            dz = vehicle[id].wheel[BACK_RIGHT].old_tyre_position.z;
            EFFECTS_trigger(dx, dy, dz, 2);
        }
    }
}

/*
================
EFFECTS_exhaust

Smoke at each exhaust of a car, in every second frame: the faster the car, the higher the effect's number (4
to 7). There is none while the frame rate is in trouble.
================
*/
void EFFECTS_exhaust(int id)
{
    int density;
    float spd;
    int i;

    if (!frame_rate_really_in_trouble) {
        if ((SS_clock + id) & 1) {
            density = 0;
            spd = vehicle[id].linear_velocity.x * vehicle[id].linear_velocity.x;
            spd += vehicle[id].linear_velocity.z * vehicle[id].linear_velocity.z;

            if (spd > 0.05f) {
                density = 1;
            }
            if (spd > 0.1f) {
                density = 2;
            }
            if (spd > 0.2f) {
                density = 3;
            }

            for (i = 0; i < vehicle[id].ctemplate->number_of_exhausts; i++) {
                EFFECTS_trigger_roty_mtx(vehicle[id].exhaust_pnt[i].x, vehicle[id].exhaust_pnt[i].y,
                        vehicle[id].exhaust_pnt[i].z, density + 4, vehicle[id].rot.y - 0x4000,
                        &vehicle[id].car_position_matrix);
            }
        }
    }
}

/*
================
EFFECTS_bonnet_smoke

Smoke between the front wheels of a car
================
*/
void EFFECTS_bonnet_smoke(int id)
{
    float dx;
    float dy;
    float dz;
    float tx;
    float ty;
    float tz;

    dx = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.x;
    dy = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.y;
    dz = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.z;

    tx = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.x;
    ty = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.y;
    tz = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.z;

    dx = dx + (tx - dx) * 0.5f;
    dy = dy + (ty - dy) * 0.5f + 1.0f;
    dz = dz + (tz - dz) * 0.5f;
    EFFECTS_trigger_roty(dx, dy, dz, 9, vehicle[id].rot.y - 0x4000);
}

float bonnetheight = 4.0f;

/*
================
EFFECTS_car_damage

Smoke from a car's engine: the fewer lives it has left (0 to 5), the worse. A car without lives also explodes
while it is flashing. While the frame rate is in trouble the first two cars have no smoke.
================
*/
void EFFECTS_car_damage(int id)
{
    float dx;
    float dy;
    float dz;
    float tx;
    float ty;
    float tz;

    if (frame_rate_really_in_trouble && id < 2) {
        return;
    }

    // the place between the front wheels, as in EFFECTS_bonnet_smoke; nothing reads it
    dx = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.x;
    dy = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.y;
    dz = vehicle[id].wheel[FRONT_LEFT].old_tyre_position.z;

    tx = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.x;
    ty = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.y;
    tz = vehicle[id].wheel[FRONT_RIGHT].old_tyre_position.z;

    dx = dx + (tx - dx) * 0.5f;
    dy = dy + (ty - dy) * 0.5f + 1.0f + bonnetheight;
    dz = dz + (tz - dz) * 0.5f;

    if ((SS_clock + id) & 1) {
        if (vehicle[id].lives < 0) {
            vehicle[id].lives = 0;
        }
        switch (vehicle[id].lives) {
        case 0:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    23, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    23, vehicle[id].rot.y - 0x4000);

            if (vehicle[id].flashing) {
                EFFECTS_trigger(vehicle[id].pos.x, vehicle[id].pos.y, vehicle[id].pos.z, 1);
            }
            break;
        case 1:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    9, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    9, vehicle[id].rot.y - 0x4000);
            break;
        case 2:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    22, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    22, vehicle[id].rot.y - 0x4000);
            break;
        case 3:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    22, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    22, vehicle[id].rot.y - 0x4000);
            break;
        case 4:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    21, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    21, vehicle[id].rot.y - 0x4000);
            break;
        case 5:
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[0].x, vehicle[id].engine_pnt[0].y, vehicle[id].engine_pnt[0].z,
                    21, vehicle[id].rot.y - 0x4000);
            EFFECTS_trigger_roty(vehicle[id].engine_pnt[1].x, vehicle[id].engine_pnt[1].y, vehicle[id].engine_pnt[1].z,
                    21, vehicle[id].rot.y - 0x4000);
            break;
        default:
            break;
        }
    }
}
