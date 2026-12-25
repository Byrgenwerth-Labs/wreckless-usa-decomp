// over_2.c -- the page behind a mission: what the player achieved, the medal, and what that unlocks

#include "common.h"

enum {
    EASY = 0,
    HARD = 1,
    BONUS = 2
};

// what a mission is rated by
enum {
    CHK_COLLIDES = 0,
    CHK_TIME = 1,
    CHK_CARS = 2,
    CHK_PEDEST = 3,
    CHK_REMAIN = 4,
    CHK_ITEMS = 5
};

// The pictures of the pages in a pause and behind a mission, with the members of panel_gfx in overlays.c. 0 says that
// the mission is complete, 1 that it has failed, 2 that the game is paused, and 3 is shown during a demo. 4 to 7 are
// the menu's bronze, silver and gold medal and its sign for a locked mission, 8 to 10 the lights of the games for two,
// and 11 to 13 the bronze, silver and gold medal behind a mission
panel_gfx_struct o2_pause_gfx[] = {
    { 3, MAT_PAUSE, 0.0f, 0.0f, 255.0f, 31.0f, 0, 0, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_PAUSE, 0.0f, 32.0f, 255.0f, 31.0f, 0, 0, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_PAUSE, 0.0f, 64.0f, 255.0f, 31.0f, 0, 0, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_PAUSE, 0.0f, 96.0f, 255.0f, 31.0f, 0, 0, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, FE_MEDALS, 0.0f, 0.0f, 63.0f, 23.0f, 64, 128, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x80505050 },
    { 3, FE_MEDALS, 0.0f, 24.0f, 63.0f, 23.0f, 64, 128, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x80808080 },
    { 3, FE_MEDALS, 0.0f, 48.0f, 63.0f, 23.0f, 64, 128, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x80808080 },
    { 3, FE_MEDALS, 0.0f, 72.0f, 63.0f, 23.0f, 64, 128, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x80808080 },
    { 3, MAT_2PL_LIGHTS, 0.0f, 0.0f, 41.0f, 41.0f, 128, 64, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_2PL_LIGHTS, 42.0f, 0.0f, 41.0f, 41.0f, 128, 64, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_2PL_LIGHTS, 84.0f, 0.0f, 41.0f, 41.0f, 128, 64, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_OSD1, 425.0f, 239.0f, 47.0f, 23.0f, 512, 512, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_OSD1, 425.0f, 263.0f, 47.0f, 23.0f, 512, 512, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 },
    { 3, MAT_OSD1, 425.0f, 287.0f, 47.0f, 23.0f, 512, 512, 42 * 16, 20 * 16, 0, 0, 16384.0f, 0x802A5B72 }
};
// for each mission what it is rated by, and the values for gold and for silver: numbers of things hit, or seconds
MISSION_SUCCESS_LEVELS mission_success_levels[60] = {
    { CHK_COLLIDES, 150, 120 },    // MISSION_A1_EASY
    { CHK_COLLIDES, 200, 150 },    // MISSION_A1_HARD
    { CHK_CARS, 60, 40 },    // MISSION_A1_BONUS
    { CHK_COLLIDES, 400, 300 },    // MISSION_A2_EASY
    { CHK_CARS, 55, 45 },    // MISSION_A2_HARD
    { CHK_TIME, 180, 210 },    // MISSION_A2_BONUS
    { CHK_COLLIDES, 150, 100 },    // MISSION_A3_EASY
    { CHK_CARS, 55, 45 },    // MISSION_A3_HARD
    { CHK_TIME, 220, 240 },    // MISSION_A3_BONUS
    { CHK_CARS, 35, 25 },    // MISSION_A4_EASY
    { CHK_CARS, 70, 60 },    // MISSION_A4_HARD
    { CHK_REMAIN, 20, 10 },    // MISSION_A4_BONUS
    { CHK_REMAIN, 60, 30 },    // MISSION_A5_EASY
    { CHK_REMAIN, 60, 30 },    // MISSION_A5_HARD
    { CHK_CARS, 60, 40 },    // MISSION_A5_BONUS
    { CHK_TIME, 270, 300 },    // MISSION_A6_EASY
    { CHK_TIME, 180, 210 },    // MISSION_A6_HARD
    { CHK_CARS, 60, 40 },    // MISSION_A6_BONUS
    { CHK_COLLIDES, 800, 650 },    // MISSION_A7_EASY
    { CHK_COLLIDES, 1000, 800 },    // MISSION_A7_HARD
    { CHK_CARS, 60, 40 },    // MISSION_A7_BONUS
    { CHK_REMAIN, 60, 45 },    // MISSION_A8_EASY
    { CHK_TIME, 130, 140 },    // MISSION_A8_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_A8_BONUS
    { CHK_TIME, 225, 240 },    // MISSION_A9_EASY
    { CHK_TIME, 210, 240 },    // MISSION_A9_HARD
    { CHK_CARS, 60, 40 },    // MISSION_A9_BONUS
    { CHK_TIME, 60, 90 },    // MISSION_A10_EASY
    { CHK_REMAIN, 20, 10 },    // MISSION_A10_HARD
    { CHK_REMAIN, 10, 5 },    // MISSION_A10_BONUS
    { CHK_REMAIN, 30, 20 },    // MISSION_B1_EASY
    { CHK_REMAIN, 15, 10 },    // MISSION_B1_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B1_BONUS
    { CHK_TIME, 250, 300 },    // MISSION_B2_EASY
    { CHK_TIME, 250, 300 },    // MISSION_B2_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B2_BONUS
    { CHK_COLLIDES, 600, 450 },    // MISSION_B3_EASY
    { CHK_COLLIDES, 500, 400 },    // MISSION_B3_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B3_BONUS
    { CHK_CARS, 100, 80 },    // MISSION_B4_EASY
    { CHK_CARS, 135, 120 },    // MISSION_B4_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B4_BONUS
    { CHK_TIME, 330, 345 },    // MISSION_B5_EASY
    { CHK_REMAIN, 20, 10 },    // MISSION_B5_HARD
    { CHK_CARS, 60, 40 },    // MISSION_B5_BONUS
    { CHK_TIME, 390, 420 },    // MISSION_B6_EASY
    { CHK_TIME, 360, 420 },    // MISSION_B6_HARD
    { CHK_REMAIN, 30, 15 },    // MISSION_B6_BONUS
    { CHK_COLLIDES, 500, 400 },    // MISSION_B7_EASY
    { CHK_REMAIN, 60, 30 },    // MISSION_B7_HARD
    { CHK_TIME, 150, 180 },    // MISSION_B7_BONUS
    { CHK_COLLIDES, 500, 400 },    // MISSION_B8_EASY
    { CHK_COLLIDES, 500, 400 },    // MISSION_B8_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B8_BONUS
    { CHK_REMAIN, 30, 15 },    // MISSION_B9_EASY
    { CHK_TIME, 110, 120 },    // MISSION_B9_HARD
    { CHK_COLLIDES, 500, 400 },    // MISSION_B9_BONUS
    { CHK_TIME, 240, 270 },    // MISSION_B10_EASY
    { CHK_REMAIN, 60, 30 },    // MISSION_B10_HARD
    { CHK_CARS, 60, 40 }    // MISSION_B10_BONUS
};
short over2_offset;
int over2_1stentry;
int over2_time;
int over2_remain;
int over2_collides;
int over2_numcars;
int over2_numpeds;
int over2_status;

/*
================
over2_init

Completes o2_pause_gfx as OVERLAYS_Init does panel_gfx: calcpos says whether the places in the texture are
turned from pixels into parts of it (1), and whether the size on the screen is worked out from them (2), or as
w and h times as much, where 256 stands for 1 (4). w and h of a row are the size of its texture until then, 0 for
256 by 128.
================
*/
void over2_init(void)
{
    int lp;
    int entries;
    panel_gfx_struct *pg;
    float w;
    float h;

    entries = sizeof(o2_pause_gfx) / sizeof(o2_pause_gfx[0]);

    pg = o2_pause_gfx;

    for (lp = 0; lp < entries; lp++) {
        w = 256.0f;
        h = 128.0f;

        if (pg->w) {
            w = pg->w;
        }
        if (pg->h) {
            h = pg->h;
        }
        if (pg->calcpos & 1) {
            pg->u0 /= w;
            pg->v0 /= h;
            pg->u1 /= w;
            pg->v1 /= h;
        }
        if (pg->calcpos & 2) {
            pg->w = pg->u1 * w * 16.0f;
            pg->h = pg->v1 * h * 16.0f;
        }
        if (pg->calcpos & 4) {
            pg->w = pg->w * (pg->u1 * w * 16.0f) / 256.0f;
            pg->h = pg->h * (pg->v1 * h * 16.0f) / 256.0f;
        }
        pg->h /= 2;
        pg++;
    }
}

/*
================
OVER_2_unlock_cars

Unlocks a car in the rows f1 to f2 - 1 and f3 to f4 - 1 of mission_cars_available and bonus_cars_available: 0 to
9 belong to the first story, 10 to 19 to the second, 20 to 29 and 30 to 39 to their bonus missions. Returns 1 if
it was locked in one of them. With change_it 0 it only looks.
================
*/
int OVER_2_unlock_cars(int f1, int f2, int f3, int f4, int cart, int change_it)
{
    int i;
    int j;
    int extra_car;

    extra_car = 0;
    for (i = f1; i < f2; i++) {
        for (j = 0; j < 12; j++) {
            if (mission_cars_available[i][j].car_type == cart) {
                if (mission_cars_available[i][j].available == 0) {
                    extra_car = 1;
                    if (change_it) {
                        mission_cars_available[i][j].available = 1;
                    }
                }
            }
        }
        for (j = 0; j < 20; j++) {
            if (bonus_cars_available[i][j].car_type == cart) {
                if (bonus_cars_available[i][j].available == 0) {
                    extra_car = 1;
                    if (change_it) {
                        bonus_cars_available[i][j].available = 1;
                    }
                }
            }
        }
    }
    for (i = f3; i < f4; i++) {
        for (j = 0; j < 12; j++) {
            if (mission_cars_available[i][j].car_type == cart) {
                if (mission_cars_available[i][j].available == 0) {
                    extra_car = 1;
                    if (change_it) {
                        mission_cars_available[i][j].available = 1;
                    }
                }
            }
        }
        for (j = 0; j < 20; j++) {
            if (bonus_cars_available[i][j].car_type == cart) {
                if (bonus_cars_available[i][j].available == 0) {
                    extra_car = 1;
                    if (change_it) {
                        bonus_cars_available[i][j].available = 1;
                    }
                }
            }
        }
    }
    return extra_car;
}

int over2_cars = 0;
int over2_levels = 0;
int over2_cheats = 0;
// what the missions unlock: the mission, the points that it takes, a second mission with its points or -1, the kind
// (0 a car, 1 a car for both stories, 2 a cheat, 3 a mission), and what is unlocked. A bronze medal has 1 point, silver
// 4 and gold 6. The end is a mission of -1
_unlock_struc unlock_stuff[] = {
    // cars
    { MISSION_A3_EASY, 1, -1, -1, 0, SUPER_LARGE_PICKUP_TRUCK },
    { MISSION_A3_HARD, 1, -1, -1, 0, SUPER_LARGE_PICKUP_TRUCK },
    { MISSION_A7_EASY, 1, -1, -1, 0, TIGER },
    { MISSION_A7_HARD, 1, -1, -1, 0, TIGER },
    { MISSION_A10_EASY, 1, -1, -1, 0, ARMOURED_POLICE_CAR },
    { MISSION_A10_HARD, 1, -1, -1, 0, ARMOURED_POLICE_CAR },
    { MISSION_B3_EASY, 1, -1, -1, 0, MONSTER_TRUCK },
    { MISSION_B3_HARD, 1, -1, -1, 0, MONSTER_TRUCK },
    { MISSION_B7_EASY, 1, -1, -1, 0, YAKUZA },
    { MISSION_B7_HARD, 1, -1, -1, 0, YAKUZA },
    { MISSION_B10_EASY, 1, -1, -1, 0, VAULT_SAFE },
    { MISSION_B10_HARD, 1, -1, -1, 0, VAULT_SAFE },
    // missions
    { MISSION_A1_EASY, 1, -1, -1, 3, MISSION_A2_EASY },
    { MISSION_A1_EASY, 1, -1, -1, 3, MISSION_A2_HARD },
    { MISSION_A1_HARD, 1, -1, -1, 3, MISSION_A2_EASY },
    { MISSION_A1_HARD, 1, -1, -1, 3, MISSION_A2_HARD },
    { MISSION_A1_HARD, 1, -1, -1, 3, MISSION_A1_BONUS },
    { MISSION_A2_EASY, 1, -1, -1, 3, MISSION_A3_EASY },
    { MISSION_A2_EASY, 1, -1, -1, 3, MISSION_A3_HARD },
    { MISSION_A2_HARD, 1, -1, -1, 3, MISSION_A3_EASY },
    { MISSION_A2_HARD, 1, -1, -1, 3, MISSION_A3_HARD },
    { MISSION_A2_HARD, 1, -1, -1, 3, MISSION_A2_BONUS },
    { MISSION_A3_EASY, 1, -1, -1, 3, MISSION_A4_EASY },
    { MISSION_A3_EASY, 1, -1, -1, 3, MISSION_A4_HARD },
    { MISSION_A3_HARD, 1, -1, -1, 3, MISSION_A4_EASY },
    { MISSION_A3_HARD, 1, -1, -1, 3, MISSION_A4_HARD },
    { MISSION_A3_HARD, 1, -1, -1, 3, MISSION_A3_BONUS },
    { MISSION_A4_EASY, 1, -1, -1, 3, MISSION_A5_EASY },
    { MISSION_A4_EASY, 1, -1, -1, 3, MISSION_A5_HARD },
    { MISSION_A4_HARD, 1, -1, -1, 3, MISSION_A5_EASY },
    { MISSION_A4_HARD, 1, -1, -1, 3, MISSION_A5_HARD },
    { MISSION_A4_HARD, 1, -1, -1, 3, MISSION_A4_BONUS },
    { MISSION_A5_EASY, 1, -1, -1, 3, MISSION_A6_EASY },
    { MISSION_A5_EASY, 1, -1, -1, 3, MISSION_A6_HARD },
    { MISSION_A5_HARD, 1, -1, -1, 3, MISSION_A6_EASY },
    { MISSION_A5_HARD, 1, -1, -1, 3, MISSION_A6_HARD },
    { MISSION_A5_HARD, 1, -1, -1, 3, MISSION_A5_BONUS },
    { MISSION_A6_EASY, 1, -1, -1, 3, MISSION_A7_EASY },
    { MISSION_A6_EASY, 1, -1, -1, 3, MISSION_A7_HARD },
    { MISSION_A6_HARD, 1, -1, -1, 3, MISSION_A7_EASY },
    { MISSION_A6_HARD, 1, -1, -1, 3, MISSION_A7_HARD },
    { MISSION_A6_HARD, 1, -1, -1, 3, MISSION_A6_BONUS },
    { MISSION_A7_EASY, 1, -1, -1, 3, MISSION_A8_EASY },
    { MISSION_A7_EASY, 1, -1, -1, 3, MISSION_A8_HARD },
    { MISSION_A7_HARD, 1, -1, -1, 3, MISSION_A8_EASY },
    { MISSION_A7_HARD, 1, -1, -1, 3, MISSION_A8_HARD },
    { MISSION_A7_HARD, 1, -1, -1, 3, MISSION_A7_BONUS },
    { MISSION_A8_EASY, 1, -1, -1, 3, MISSION_A9_EASY },
    { MISSION_A8_EASY, 1, -1, -1, 3, MISSION_A9_HARD },
    { MISSION_A8_HARD, 1, -1, -1, 3, MISSION_A9_EASY },
    { MISSION_A8_HARD, 1, -1, -1, 3, MISSION_A9_HARD },
    { MISSION_A8_HARD, 1, -1, -1, 3, MISSION_A8_BONUS },
    { MISSION_A9_EASY, 1, -1, -1, 3, MISSION_A10_EASY },
    { MISSION_A9_EASY, 1, -1, -1, 3, MISSION_A10_HARD },
    { MISSION_A9_HARD, 1, -1, -1, 3, MISSION_A10_EASY },
    { MISSION_A9_HARD, 1, -1, -1, 3, MISSION_A10_HARD },
    { MISSION_A9_HARD, 1, -1, -1, 3, MISSION_A9_BONUS },
    { MISSION_A10_HARD, 1, -1, -1, 3, MISSION_A10_BONUS },
    { MISSION_B1_EASY, 1, -1, -1, 3, MISSION_B2_EASY },
    { MISSION_B1_EASY, 1, -1, -1, 3, MISSION_B2_HARD },
    { MISSION_B1_HARD, 1, -1, -1, 3, MISSION_B2_EASY },
    { MISSION_B1_HARD, 1, -1, -1, 3, MISSION_B2_HARD },
    { MISSION_B1_HARD, 1, -1, -1, 3, MISSION_B1_BONUS },
    { MISSION_B2_EASY, 1, -1, -1, 3, MISSION_B3_EASY },
    { MISSION_B2_EASY, 1, -1, -1, 3, MISSION_B3_HARD },
    { MISSION_B2_HARD, 1, -1, -1, 3, MISSION_B3_EASY },
    { MISSION_B2_HARD, 1, -1, -1, 3, MISSION_B3_HARD },
    { MISSION_B2_HARD, 1, -1, -1, 3, MISSION_B2_BONUS },
    { MISSION_B3_EASY, 1, -1, -1, 3, MISSION_B4_EASY },
    { MISSION_B3_EASY, 1, -1, -1, 3, MISSION_B4_HARD },
    { MISSION_B3_HARD, 1, -1, -1, 3, MISSION_B4_EASY },
    { MISSION_B3_HARD, 1, -1, -1, 3, MISSION_B4_HARD },
    { MISSION_B3_HARD, 1, -1, -1, 3, MISSION_B3_BONUS },
    { MISSION_B4_EASY, 1, -1, -1, 3, MISSION_B5_EASY },
    { MISSION_B4_EASY, 1, -1, -1, 3, MISSION_B5_HARD },
    { MISSION_B4_HARD, 1, -1, -1, 3, MISSION_B5_EASY },
    { MISSION_B4_HARD, 1, -1, -1, 3, MISSION_B5_HARD },
    { MISSION_B4_HARD, 1, -1, -1, 3, MISSION_B4_BONUS },
    { MISSION_B5_EASY, 1, -1, -1, 3, MISSION_B6_EASY },
    { MISSION_B5_EASY, 1, -1, -1, 3, MISSION_B6_HARD },
    { MISSION_B5_HARD, 1, -1, -1, 3, MISSION_B6_EASY },
    { MISSION_B5_HARD, 1, -1, -1, 3, MISSION_B6_HARD },
    { MISSION_B5_HARD, 1, -1, -1, 3, MISSION_B5_BONUS },
    { MISSION_B6_EASY, 1, -1, -1, 3, MISSION_B7_EASY },
    { MISSION_B6_EASY, 1, -1, -1, 3, MISSION_B7_HARD },
    { MISSION_B6_HARD, 1, -1, -1, 3, MISSION_B7_EASY },
    { MISSION_B6_HARD, 1, -1, -1, 3, MISSION_B7_HARD },
    { MISSION_B6_HARD, 1, -1, -1, 3, MISSION_B6_BONUS },
    { MISSION_B7_EASY, 1, -1, -1, 3, MISSION_B8_EASY },
    { MISSION_B7_EASY, 1, -1, -1, 3, MISSION_B8_HARD },
    { MISSION_B7_HARD, 1, -1, -1, 3, MISSION_B8_EASY },
    { MISSION_B7_HARD, 1, -1, -1, 3, MISSION_B8_HARD },
    { MISSION_B7_HARD, 1, -1, -1, 3, MISSION_B7_BONUS },
    { MISSION_B8_EASY, 1, -1, -1, 3, MISSION_B9_EASY },
    { MISSION_B8_EASY, 1, -1, -1, 3, MISSION_B9_HARD },
    { MISSION_B8_HARD, 1, -1, -1, 3, MISSION_B9_EASY },
    { MISSION_B8_HARD, 1, -1, -1, 3, MISSION_B9_HARD },
    { MISSION_B8_HARD, 1, -1, -1, 3, MISSION_B8_BONUS },
    { MISSION_B9_EASY, 1, -1, -1, 3, MISSION_B10_EASY },
    { MISSION_B9_EASY, 1, -1, -1, 3, MISSION_B10_HARD },
    { MISSION_B9_HARD, 1, -1, -1, 3, MISSION_B10_EASY },
    { MISSION_B9_HARD, 1, -1, -1, 3, MISSION_B10_HARD },
    { MISSION_B9_HARD, 1, -1, -1, 3, MISSION_B9_BONUS },
    { MISSION_B10_HARD, 1, -1, -1, 3, MISSION_B10_BONUS },
    // cheats
    { MISSION_A1_BONUS, 6, -1, -1, 2, CHEAT_LOW_FRICTION },
    { MISSION_A2_BONUS, 6, -1, -1, 2, CHEAT_HIGH_FRICTION },
    { MISSION_A3_BONUS, 6, -1, -1, 2, CHEAT_BACK_SLIDE_OUT },
    { MISSION_A4_BONUS, 6, -1, -1, 2, CHEAT_SUPER_SPEED },
    { MISSION_A5_BONUS, 6, -1, -1, 2, CHEAT_LOW_GRAVITY },
    { MISSION_A6_BONUS, 6, -1, -1, 2, CHEAT_VERY_SOLID_CAR },
    { MISSION_A7_BONUS, 6, -1, -1, 2, CHEAT_HIGH_GRAVITY },
    { MISSION_A8_BONUS, 6, -1, -1, 2, CHEAT_GET_OUT_AND_HIGHJACK },
    { MISSION_A9_BONUS, 6, -1, -1, 2, CHEAT_NO_TRAFFIC },
    { MISSION_A10_BONUS, 6, -1, -1, 2, CHEAT_NO_COLLISION_WITH_CARS },
    { MISSION_B1_BONUS, 6, -1, -1, 2, CHEAT_GIANT_PEDESTRIANS },
    { MISSION_B2_BONUS, 6, -1, -1, 2, CHEAT_FISH_EYE },
    { MISSION_B3_BONUS, 6, -1, -1, 2, CHEAT_UNLIMITED_ROCKETS },
    { MISSION_B4_BONUS, 6, -1, -1, 2, CHEAT_UNLIMITED_ADRENALIN_BOOST },
    { MISSION_B5_BONUS, 6, -1, -1, 2, CHEAT_HIGH_UNSTABLE_SUSPENSION },
    { MISSION_B6_BONUS, 6, -1, -1, 2, CHEAT_SUPER_STEERING },
    { MISSION_B7_BONUS, 6, -1, -1, 2, CHEAT_UNLIMITED_TIME },
    { MISSION_B8_BONUS, 6, -1, -1, 2, CHEAT_ALL_OTHER_CARS_SLOWER },
    { MISSION_B9_BONUS, 6, -1, -1, 2, CHEAT_ALL_OTHER_CARS_FASTER },
    { MISSION_B10_BONUS, 6, -1, -1, 2, CHEAT_UNISUAL_CAMERA },
    // cars for both stories
    { MISSION_A1_EASY, 6, -1, -1, 1, TAXI_R },
    { MISSION_A2_HARD, 6, -1, -1, 1, TAXI_Y },
    { MISSION_A3_EASY, 6, -1, -1, 1, TRUCK },
    { MISSION_A4_HARD, 6, -1, -1, 1, NIKTRUCK },
    { MISSION_A5_EASY, 6, -1, -1, 1, TANKER },
    { MISSION_A6_HARD, 6, -1, -1, 1, VAN },
    { MISSION_A7_EASY, 6, -1, -1, 1, POLICE_VAN },
    { MISSION_A8_HARD, 6, -1, -1, 1, COUPE },
    { MISSION_A9_EASY, 6, -1, -1, 1, COUPE_YELLOW },
    { MISSION_A10_HARD, 6, -1, -1, 1, DUST_CART },
    { MISSION_B1_EASY, 6, -1, -1, 1, SEDAN },
    { MISSION_B2_HARD, 6, -1, -1, 1, SEDAN_WHITE },
    { MISSION_B3_EASY, 6, -1, -1, 1, MX5 },
    { MISSION_B4_HARD, 6, -1, -1, 1, POLICE_CAR },
    { MISSION_B5_EASY, 6, -1, -1, 1, RV_GREEN },
    { MISSION_B6_HARD, 6, -1, -1, 1, RV_WHITE },
    { MISSION_B7_EASY, 6, -1, -1, 1, MEDICAL },
    { MISSION_B8_HARD, 6, -1, -1, 1, MIXER },
    { MISSION_B9_EASY, 6, -1, -1, 1, WAGBUS },
    { -1, -1, -1, -1, -1, -1 }
};

/*
================
OVER_2_put_gfx_text

Draws a picture of o2_pause_gfx in the given colour, with x at its right edge
================
*/
void OVER_2_put_gfx_text(int tn, int x, int y, int r, int g, int b, int a)
{
    panel_gfx_struct *pg;

    pg = &o2_pause_gfx[tn];
    pg->col = COLOUR32(r, g, b, a);
    OVERLAYS_NuRndrRectUV2di_480(x * 16 - pg->w, y * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
            pg->col, materials[pg->mat]);
}

/*
================
OVER_2_put_time_into_string

Writes a time in seconds as minutes and seconds, 99:59 at the most, and returns its length
================
*/
int OVER_2_put_time_into_string(char *gt, int time)
{
    int i;
    int j;
    int k;

    i = time / 600;
    j = i;
    k = 0;
    // no more than 99:59
    if (i >= 10) {
        gt[k++] = '9';
        j = 599;
    } else {
        if (time >= 600) {
            gt[k] = i + '0';
            k++;
        }
        j = time - j * 600;
    }
    i = j / 60;
    gt[k++] = i + '0';
    j -= i * 60;
    i = j / 10;
    gt[k++] = ':';
    gt[k++] = i + '0';
    j -= i * 10;
    gt[k++] = j + '0';
    gt[k] = '\0';
    return k;
}

/*
================
OVER_2_CalculatePerformanceUnlockGoodies

Draws the page behind a mission for one frame. On its first frame it also keeps the results and unlocks what
unlock_stuff has for this mission. status is one of GAMESTATUS_TIMEOUT, GAMESTATUS_FAILED and
GAMESTATUS_SUCCESS; after a replay the kept one counts. Returns GOLD, SILVER or BRONZE, and GOLD as well if the
mission failed. With two players it only offers a new game and the exit.
================
*/
short OVER_2_CalculatePerformanceUnlockGoodies(short status)
{
    int b;
    int performance_rating;
    int game_points;
    int i;
    int j;
    int k;
    int l;
    int curr_mission;
    int difficulty;
    char gtimes[64];
    char gtimes2[64];
    int game_time_seconds;
    int extra_car;
    int extra_lev;
    int extra_cheat;
    int py;
    int vpos;
    panel_gfx_struct *pg;
    unsigned int col;

    performance_rating = GOLD;
    extra_car = -1;

    // the page appears during the last 64 frames of the countdown
    b = 128 - game_exit_counter * 2;
    if (b < 0) {
        b = 0;
    }
    if (b >= 128) {
        b = 128;
    }
    if (SS_game_state == INGAME_REPLAY) {
        if (over2_1stentry == 0) {
            status = over2_status;
        }
    }

    if (status == GAMESTATUS_SUCCESS) {
        NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, COLOUR32(0x2F, 0x8D, 0x9A, b),
                materials[MAT_ENV_SCREEN]);
        NuRndrRect2di(0, 0, 640 * 16, 256 * 16, 0x20965000, materials[MAT_WHITE_SQUARE]);
    } else {
        NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, COLOUR32(0x80, 0, 0, b),
                materials[MAT_ENV_SCREEN]);
        NuRndrRect2di(0, 0, 640 * 16, 256 * 16, 0x202A0040, materials[MAT_WHITE_SQUARE]);
    }
    Pause_menu_box(55, 360, 1, b);

    if (TWO_PLAYER == 0) {
        if (over2_1stentry) {
            over2_time = timer / 60;
            over2_remain = game_clock / 60;
            over2_status = status;

            over2_collides = game_collides_hit;
            over2_numcars = game_cars_hit;
            over2_numpeds = game_pedest_hit;
        }
        game_time_seconds = over2_time;

        difficulty = current_level % 3;
        vpos = 62;

        // What was reached, with "of" and the value for the medal if there is one, and what silver and gold take. For
        // pause_numtext -(number + 1) stands for a number with a second one, which is in the last argument, times 8
        switch (mission_success_levels[current_level].checkfor) {
        case CHK_COLLIDES:
            pause_text(text_ptrs[TEXT_OBJECTSHIT].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            if (mission_success_levels[current_level].data1 <= over2_collides) {
                pause_numtext(-(over2_collides + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data1 << 3);
                vpos += 14;
            } else if (mission_success_levels[current_level].data2 <= over2_collides) {
                pause_numtext(-(over2_collides + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data2 << 3);
                vpos += 14;
            } else {
                pause_numtext(over2_collides, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data2 > over2_collides) {
                pause_numtext(mission_success_levels[current_level].data2, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_SILVERNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data1 > over2_collides) {
                pause_numtext(mission_success_levels[current_level].data1, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_GOLDNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            break;
        case CHK_CARS:
            pause_text(text_ptrs[TEXT_CARSHIT].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            if (mission_success_levels[current_level].data1 <= over2_numcars) {
                pause_numtext(-(over2_numcars + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data1 << 3);
                vpos += 14;
            } else if (mission_success_levels[current_level].data2 <= over2_numcars) {
                pause_numtext(-(over2_numcars + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data2 << 3);
                vpos += 14;
            } else {
                pause_numtext(over2_numcars, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data2 > over2_numcars) {
                pause_numtext(mission_success_levels[current_level].data2, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_SILVERNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data1 > over2_numcars) {
                pause_numtext(mission_success_levels[current_level].data1, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_GOLDNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            break;
        case CHK_PEDEST:
            pause_text(text_ptrs[TEXT_PEDESTHIT].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            if (mission_success_levels[current_level].data1 <= over2_numpeds) {
                pause_numtext(-(over2_numpeds + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data1 << 3);
                vpos += 14;
            } else if (mission_success_levels[current_level].data2 <= over2_numpeds) {
                pause_numtext(-(over2_numpeds + 1), 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        mission_success_levels[current_level].data2 << 3);
                vpos += 14;
            } else {
                pause_numtext(over2_numpeds, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data2 > over2_numpeds) {
                pause_numtext(mission_success_levels[current_level].data2, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_SILVERNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data1 > over2_numpeds) {
                pause_numtext(mission_success_levels[current_level].data1, 16, 372 * 16, vpos * 16,
                        COLOUR32(0xC0, 0xC0, 0xC0, b), 0);
                pause_text(text_ptrs[TEXT_GOLDNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            break;
        case CHK_ITEMS:
            break;
        case CHK_REMAIN:
            pause_text(text_ptrs[TEXT_TIMEREMAIN].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            OVER_2_put_time_into_string(gtimes, over2_remain);
            if (mission_success_levels[current_level].data1 <= over2_remain) {
                OVER_2_put_time_into_string(gtimes2, mission_success_levels[current_level].data1);
                strcat(gtimes, " ");
                strcat(gtimes, text_ptrs[TEXT_OF].ptr);
                strcat(gtimes, " ");
                strcat(gtimes, gtimes2);
            } else if (mission_success_levels[current_level].data2 <= over2_remain) {
                OVER_2_put_time_into_string(gtimes2, mission_success_levels[current_level].data2);
                strcat(gtimes, " ");
                strcat(gtimes, text_ptrs[TEXT_OF].ptr);
                strcat(gtimes, " ");
                strcat(gtimes, gtimes2);
            }
            pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
            vpos += 14;
            if (mission_success_levels[current_level].data2 > over2_remain) {
                OVER_2_put_time_into_string(gtimes, mission_success_levels[current_level].data2);
                pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
                pause_text(text_ptrs[TEXT_SILVERNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data1 > over2_remain) {
                OVER_2_put_time_into_string(gtimes, mission_success_levels[current_level].data1);
                pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
                pause_text(text_ptrs[TEXT_GOLDNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            break;
        case CHK_TIME:
            pause_text(text_ptrs[TEXT_TIMETAKEN].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            OVER_2_put_time_into_string(gtimes, over2_time);
            if (mission_success_levels[current_level].data1 >= over2_time) {
                OVER_2_put_time_into_string(gtimes2, mission_success_levels[current_level].data1);
                strcat(gtimes, " ");
                strcat(gtimes, text_ptrs[TEXT_OF].ptr);
                strcat(gtimes, " ");
                strcat(gtimes, gtimes2);
            } else if (mission_success_levels[current_level].data2 >= over2_time) {
                OVER_2_put_time_into_string(gtimes2, mission_success_levels[current_level].data2);
                strcat(gtimes, " ");
                strcat(gtimes, text_ptrs[TEXT_OF].ptr);
                strcat(gtimes, " ");
                strcat(gtimes, gtimes2);
            }
            pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
            vpos += 14;
            vpos += 14;
            if (mission_success_levels[current_level].data2 < over2_time) {
                OVER_2_put_time_into_string(gtimes, mission_success_levels[current_level].data2);
                pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
                pause_text(text_ptrs[TEXT_SILVERNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            if (mission_success_levels[current_level].data1 < over2_time) {
                OVER_2_put_time_into_string(gtimes, mission_success_levels[current_level].data1);
                pause_text(gtimes, 16, 372 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), LEFT_JUSTIFY);
                pause_text(text_ptrs[TEXT_GOLDNEEDS].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                vpos += 14;
            }
            break;
        }

        if (status == GAMESTATUS_FAILED || status == GAMESTATUS_TIMEOUT) {
            if (language == 0) {
                over2_offset = 0;
            } else if (language == 1) {
                over2_offset = -45;
            } else if (language == 2) {
                over2_offset = -78;
            }
            OVER_2_put_gfx_text(1, over2_offset + 428, 41, 114, 91, 42, b);
            pause_text(text_ptrs[TEXT_EXIT].ptr, 16, 350 * 16, 194 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), RIGHT_JUSTIFY);
        } else if (status == GAMESTATUS_SUCCESS) {
            if (language == 0) {
                over2_offset = 0;
            } else if (language == 1) {
                over2_offset = 15;
            } else if (language == 2) {
                over2_offset = -5;
            }
            OVER_2_put_gfx_text(0, over2_offset + 384, 41, 114, 91, 42, b);
            game_points = 1;

            // BUG: for numbers of things hit the value itself isn't enough, though the page says it is
            switch (mission_success_levels[current_level].checkfor) {
            case CHK_COLLIDES:
                if (game_collides_hit > mission_success_levels[current_level].data1) {
                    game_points = 6;
                } else if (game_collides_hit > mission_success_levels[current_level].data2) {
                    game_points = 4;
                }
                break;
            case CHK_TIME:
                if (mission_success_levels[current_level].data1 >= game_time_seconds) {
                    game_points = 6;
                } else if (mission_success_levels[current_level].data2 >= game_time_seconds) {
                    game_points = 4;
                }
                break;
            case CHK_CARS:
                if (game_cars_hit > mission_success_levels[current_level].data1) {
                    game_points = 6;
                } else if (game_cars_hit > mission_success_levels[current_level].data2) {
                    game_points = 4;
                }
                break;
            case CHK_PEDEST:
                if (mission_success_levels[current_level].data1 < game_pedest_hit) {
                    game_points = 6;
                } else if (mission_success_levels[current_level].data2 < game_pedest_hit) {
                    game_points = 4;
                }
                break;
            case CHK_REMAIN:
                if (mission_success_levels[current_level].data1 <= over2_remain) {
                    game_points = 6;
                } else if (mission_success_levels[current_level].data2 <= over2_remain) {
                    game_points = 4;
                }
                break;
            case CHK_ITEMS:
                break;
            }

            pause_text(text_ptrs[TEXT_RATING].ptr, 16, 350 * 16, vpos * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
            if (game_points >= 6) {
                performance_rating = GOLD;

                pg = &o2_pause_gfx[13];
                pg->col = COLOUR32(0x80, 0x80, 0x80, b);
            } else if (game_points >= 4) {
                performance_rating = SILVER;

                pg = &o2_pause_gfx[12];
                pg->col = COLOUR32(0x80, 0x80, 0x80, b);
            } else {
                performance_rating = BRONZE;

                pg = &o2_pause_gfx[11];
                pg->col = COLOUR32(0x50, 0x50, 0x50, b);
            }
            OVERLAYS_NuRndrRectUV2di_480(370 * 16, (vpos + 8) * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                    pg->v0 + pg->v1, pg->col, materials[pg->mat]);

            vpos += 14;

            if (current_level >= 30) {
                curr_mission = current_level - 30;
            } else {
                curr_mission = current_level;
            }
            curr_mission = (short) curr_mission / 3;

            // unlock what the mission has earned, if a second mission that it takes has its points, too
            if (over2_1stentry) {
                extra_car = -1;
                extra_cheat = -1;
                extra_lev = -1;
                i = 0;
                while (unlock_stuff[i].lev != -1) {
                    if (unlock_stuff[i].lev == current_level) {
                        if (unlock_stuff[i].points <= game_points) {
                            j = 1;
                            if (unlock_stuff[i].other != -1) {
                                j = unlock_stuff[i].other;
                                l = j % 3;
                                if (j >= 30) {
                                    k = (j - 30) / 3;
                                    j = 0;
                                    if (unlock_stuff[i].o_points <= bms[k][l].percentage) {
                                        j = 1;
                                    }
                                } else {
                                    k = j / 3;
                                    j = 0;
                                    if (unlock_stuff[i].o_points <= ams[k][l].percentage) {
                                        j = 1;
                                    }
                                }
                            }
                            if (j) {
                                switch (unlock_stuff[i].what) {
                                case 0:
                                    if (current_level >= 30) {
                                        extra_car = OVER_2_unlock_cars(10, 20, 30, 40, unlock_stuff[i].data, 1);
                                    } else {
                                        extra_car = OVER_2_unlock_cars(0, 10, 20, 30, unlock_stuff[i].data, 1);
                                    }
                                    break;
                                case 1:
                                    extra_car = OVER_2_unlock_cars(10, 20, 30, 40, unlock_stuff[i].data, 1);
                                    extra_car = OVER_2_unlock_cars(0, 10, 20, 30, unlock_stuff[i].data, 1);
                                    break;
                                case 2:
                                    extra_cheat = 0;
                                    if (cheats[unlock_stuff[i].data].activated == -1) {
                                        extra_cheat = 1;
                                        cheats[unlock_stuff[i].data].activated = 0;
                                    }

                                    break;
                                case 3:
                                    j = unlock_stuff[i].data;
                                    l = j % 3;
                                    if (j >= 30) {
                                        k = (j - 30) / 3;
                                        j = 0;
                                        // in the second story only while this mission's bonus mission is locked
                                        if (bms[curr_mission][BONUS].percentage == -1) {
                                            if (bms[k][l].percentage == -1) {
                                                bms[k][l].percentage = 0;
                                                if (extra_lev == -1) {
                                                    extra_lev = 0;
                                                }
                                                extra_lev++;
                                            }
                                        }
                                    } else {
                                        k = j / 3;
                                        j = 0;
                                        if (ams[k][l].percentage == -1) {
                                            ams[k][l].percentage = 0;
                                            if (extra_lev == -1) {
                                                extra_lev = 0;
                                            }
                                            extra_lev++;
                                        }
                                    }
                                    break;
                                }
                            }
                        }
                    }

                    i++;
                }

                over2_cars = extra_car;
                over2_levels = extra_lev;
                over2_cheats = extra_cheat;

                over2_1stentry = 0;
                if (current_level >= 30) {
                    if (bms[curr_mission][difficulty].percentage < game_points) {
                        bms[curr_mission][difficulty].percentage = game_points;
                    }
                } else if (ams[curr_mission][difficulty].percentage < game_points) {
                    ams[curr_mission][difficulty].percentage = game_points;
                }
            }

            py = vpos * 16;
            if (over2_levels > 0) {
                // the text is the same for one mission and for several
                if (over2_levels == 1) {
                    pause_text(text_ptrs[TEXT_LEVELS_UNLOCKED].ptr, 16, 350 * 16, py, COLOUR32(0xC0, 0xC0, 0xC0, b),
                            RIGHT_JUSTIFY);
                } else {
                    pause_text(text_ptrs[TEXT_LEVELS_UNLOCKED].ptr, 16, 350 * 16, py, COLOUR32(0xC0, 0xC0, 0xC0, b),
                            RIGHT_JUSTIFY);
                }
                pause_text(text_ptrs[TEXT_PM_YES].ptr, 16, 372 * 16, py, COLOUR32(0x72, 0x5B, 0x2A, b), LEFT_JUSTIFY);
                py += 14 * 16;
            }
            if (over2_cars > 0) {
                pause_text(text_ptrs[TEXT_BONUSCAR_UNLOCKED].ptr, 16, 350 * 16, py, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                if (extra_car == 2) {
                    pause_text(text_ptrs[TEXT_PM_NO].ptr, 16, 372 * 16, py, COLOUR32(0x72, 0x5B, 0x2A, b),
                            LEFT_JUSTIFY);
                } else {
                    pause_text(text_ptrs[TEXT_PM_YES].ptr, 16, 372 * 16, py, COLOUR32(0x72, 0x5B, 0x2A, b),
                            LEFT_JUSTIFY);
                }
                py += 14 * 16;
            }
            if (over2_cheats > 0) {
                pause_text(text_ptrs[TEXT_CHEATUNLOCKED].ptr, 16, 350 * 16, py, COLOUR32(0xC0, 0xC0, 0xC0, b),
                        RIGHT_JUSTIFY);
                pause_text(text_ptrs[TEXT_PM_YES].ptr, 16, 372 * 16, py, COLOUR32(0x72, 0x5B, 0x2A, b), LEFT_JUSTIFY);
                py += 14 * 16;
            }
            pause_text(text_ptrs[TEXT_PM_CONTINUE].ptr, 16, 350 * 16, 194 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                    RIGHT_JUSTIFY);
        }

        pause_text(text_ptrs[TEXT_RETRY_MISSION].ptr, 16, 350 * 16, 180 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                RIGHT_JUSTIFY);
        pause_text(text_ptrs[TEXT_VIEW_REPLAY].ptr, 16, 350 * 16, 166 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                RIGHT_JUSTIFY);
        pg = &panel_gfx[PANELGFX_TRIANGLE_BUTTON];
        col = (pg->col & 0xFFFFFF) | (b << 24);
        OVERLAYS_NuRndrRectUV2di_480(372 * 16, 178 * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                col, materials[pg->mat]);

        pg = &panel_gfx[PANELGFX_CROSS_BUTTON];
        col = (pg->col & 0xFFFFFF) | (b << 24);
        OVERLAYS_NuRndrRectUV2di_480(372 * 16, 206 * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                col, materials[pg->mat]);
        pg = &panel_gfx[PANELGFX_SQUARE_BUTTON];
        col = (pg->col & 0xFFFFFF) | (b << 24);
        OVERLAYS_NuRndrRectUV2di_480(372 * 16, 192 * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                col, materials[pg->mat]);
    } else {
        pause_text(text_ptrs[TEXT_2PL_COMPLETE].ptr, 20, 350 * 16, 38 * 16, COLOUR32(0x72, 0x5B, 0x2A, b),
                RIGHT_JUSTIFY);
        pause_text(text_ptrs[TEXT_2PL_RESTART].ptr, 16, 350 * 16, 180 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b),
                RIGHT_JUSTIFY);
        pause_text(text_ptrs[TEXT_EXIT].ptr, 16, 350 * 16, 194 * 16, COLOUR32(0xC0, 0xC0, 0xC0, b), RIGHT_JUSTIFY);

        pg = &panel_gfx[PANELGFX_CROSS_BUTTON];
        col = (pg->col & 0xFFFFFF) | (b << 24);
        OVERLAYS_NuRndrRectUV2di_480(372 * 16, 206 * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                col, materials[pg->mat]);
        pg = &panel_gfx[PANELGFX_SQUARE_BUTTON];
        col = (pg->col & 0xFFFFFF) | (b << 24);
        OVERLAYS_NuRndrRectUV2di_480(372 * 16, 192 * 16, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1,
                col, materials[pg->mat]);
    }

    return performance_rating;
}
