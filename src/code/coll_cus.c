// coll_cus.c -- up to which distance the street objects of each type are drawn, in every city. The tables hold the
// square of the distance; types with 0 are neither loaded nor drawn there

#include "common.h"

int draw_distance_i2l[74] = {
    48000, 48000, 48000, 48000, 48000, 48000, 48000, 100000, 100000, 64000, 64000, 64000, 64000, 128000, 64000,
    64000, 64000, 64000, 64000, 64000, 128000, 64000, 64000, 0, 0, 64000, 64000, 64000, 128000, 64000, 0, 0, 0, 0,
    0, 0, 64000, 64000, 64000, 48000, 48000, 48000, 64000, 32000, 64000, 64000, 64000, 256000, 256000, 256000,
    256000, 64000, 64000, 0, 0, 0, 0, 0, 64000, 64000, 0, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 64000,
    64000, 64000
};
int draw_distance_mission_a6[74] = {
    48000, 48000, 48000, 48000, 48000, 48000, 48000, 128000, 64000, 48000, 64000, 64000, 64000, 64000, 64000,
    64000, 64000, 64000, 64000, 64000, 128000, 64000, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 64000,
    64000, 64000, 64000, 64000, 64000, 64000, 64000, 48000, 48000, 48000, 48000, 48000, 64000, 64000, 64000,
    256000, 256000, 256000, 256000, 64000, 64000
};
int draw_distance_a2g[74] = {
    48000, 48000, 48000, 48000, 48000, 0, 0, 100000, 100000, 64000, 64000, 64000, 64000, 0, 64000, 64000, 64000,
    64000, 64000, 64000, 0, 64000, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 0, 0, 0, 0, 0, 64000,
    64000, 64000, 48000, 48000, 48000, 64000, 48000, 64000, 0, 0, 0, 0, 0, 0, 0, 64000, 0, 0, 0, 0, 0, 64000,
    64000, 64000, 64000
};
int draw_distance_mission_d9[74] = {
    48000, 48000, 48000, 48000, 48000, 0, 0, 100000, 64000, 64000, 64000, 64000, 64000, 0, 64000, 64000, 64000,
    64000, 64000, 64000, 0, 64000, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 84000, 84000, 84000, 84000,
    84000, 84000, 0, 64000, 64000, 48000, 48000, 48000, 0, 48000, 64000, 0, 0, 0, 0, 0, 0, 0, 64000
};
int draw_distance_o2o[74] = {
    128000, 0, 0, 128000, 0, 0, 0, 0, 128000, 128000, 0, 128000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128000, 128000, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 256000, 128000
};
int draw_distance_p2p[74] = { 0 };
int draw_distance_s2s[74] = {
    128000, 128000, 0, 128000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128000, 0, 0, 0, 128000, 0, 0, 0, 128000, 0, 0, 0, 0,
    0, 128000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 256000, 350000, 256000, 256000
};
int draw_distance_n2n[74] = {
    128000, 128000, 128000, 128000, 128000, 0, 0, 128000, 0, 128000, 0, 128000, 0, 0, 0, 0, 128000, 128000, 0, 0,
    0, 0, 128000, 0, 0, 0, 0, 0, 128000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 128000, 0, 0, 0, 0, 64000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 64000
};
int draw_distance_m2u[74] = {
    48000, 48000, 0, 48000, 48000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 0, 64000, 64000, 64000, 64000,
    64000, 64000, 0, 64000, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 0, 0, 0, 0, 0, 0, 64000, 64000,
    0, 0, 0, 0, 64000, 0, 0, 0, 0, 0, 0, 0, 0, 64000, 0, 0, 0, 0, 0, 0, 64000
};
int draw_distance_r2u[74] = {
    48000, 48000, 48000, 0, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 0, 64000, 64000, 64000, 64000,
    64000, 64000, 0, 64000, 64000, 0, 0, 64000, 64000, 64000, 64000, 64000, 64000, 0, 0, 0, 0, 0, 0, 64000, 64000,
    64000, 64000, 64000, 0, 48000, 64000, 0, 0, 0, 0, 0, 0, 0, 64000, 0, 0, 0, 0, 0, 0, 64000
};
int collide_draw_distance[74];

/*
================
COLL_CUS_FindWhichCollidesToLoad

Copies the table of draw distances for the current city to collide_draw_distance. Two missions have tables of
their own, which are named after other numbers than those of the game: A2, with the dim sum stands
(SNDMAN_Mission_Level 1), and the bonus mission of B4 (33).
================
*/
void COLL_CUS_FindWhichCollidesToLoad(void)
{
    short i;

    if (city_level == CITY_I2L) {
        for (i = 0; i < 74; i++) {
            if (SNDMAN_Mission_Level == 1) {
                collide_draw_distance[i] = draw_distance_mission_a6[i];
            } else {
                collide_draw_distance[i] = draw_distance_i2l[i];
            }
        }
    }

    if (city_level == CITY_A2G) {
        for (i = 0; i < 74; i++) {
            if (SNDMAN_Mission_Level == 33) {
                collide_draw_distance[i] = draw_distance_mission_d9[i];
            } else {
                collide_draw_distance[i] = draw_distance_a2g[i];
            }
        }
    }
    if (city_level == CITY_S2S) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_s2s[i];
        }
    }
    if (city_level == CITY_O2O) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_o2o[i];
        }
    }
    if (city_level == CITY_P2P) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_p2p[i];
        }
    }
    if (city_level == CITY_M2U) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_m2u[i];
        }
    }
    if (city_level == CITY_R2U) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_r2u[i];
        }
    }
    if (city_level == CITY_N2N) {
        for (i = 0; i < 74; i++) {
            collide_draw_distance[i] = draw_distance_n2n[i];
        }
    }
}
