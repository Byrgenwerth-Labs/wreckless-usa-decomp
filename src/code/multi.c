// multi.c -- the games for two players: one car is the cop, the other the robber

#include "common.h"

int MULTI_mission = FREE_CHASE;
int MULTI_sub_mission = 0;
int MULTI_traffic = HEAVY_TRAFFIC;
int MULTI_location = TEMPLE;
int MULTI_player_1_vehicle = BUGGY;
int MULTI_player_2_vehicle = BUGGY;
int TWO_PLAYER = 1;
float PREPARATION_SPEED = 0.2f;
// what MULTI_state says. The messages of a score stay for a while; then the game goes on, or both cars are put back on
// the road first
enum {
    MULTI_LEADIN = 0,    // shows the name of the game
    MULTI_RUNNING = 1,
    MULTI_COP_SCORE_AND_RESET = 2,
    MULTI_ROBBER_SCORE_AND_RESET = 3,
    MULTI_COP_SCORE_AND_CONTINUE = 4,
    MULTI_ROBBER_SCORE_AND_CONTINUE = 5,
    MULTI_ROBBER_SCORE_COP_SLOW_AND_RESET = 6,
    MULTI_RESET = 7,    // counts down with three lights
    MULTI_GAMEOVER = 8,    // shows the winner
    MULTI_TERMINATE = 9,
    MULTI_DO_NOTHING = 10
};

// the four versions of each game: its name, the traffic, the place and the game
TWO_PLAYER_PARAMS two_player[7][4] = {
    {
        { TEXT_2PL_DESC1, HEAVY_TRAFFIC, TEMPLE, FREE_CHASE },
        { TEXT_2PL_DESC2, LIGHT_TRAFFIC, PARK, FREE_CHASE },
        { TEXT_2PL_DESC3, HEAVY_TRAFFIC, JUNCTION, FREE_CHASE },
        { TEXT_2PL_DESC4, LIGHT_TRAFFIC, ZONE, FREE_CHASE }
    },
    {
        { TEXT_2PL_DESC5, LIGHT_TRAFFIC, TEMPLE, SURVIVOR },
        { TEXT_2PL_DESC6, HEAVY_TRAFFIC, PARK, SURVIVOR },
        { TEXT_2PL_DESC7, LIGHT_TRAFFIC, JUNCTION, SURVIVOR },
        { TEXT_2PL_DESC8, HEAVY_TRAFFIC, ZONE, SURVIVOR }
    },
    {
        { TEXT_2PL_DESC1, HEAVY_TRAFFIC, TEMPLE, CHECKPOINT_CHASE },
        { TEXT_2PL_DESC2, LIGHT_TRAFFIC, PARK, CHECKPOINT_CHASE },
        { TEXT_2PL_DESC3, HEAVY_TRAFFIC, JUNCTION, CHECKPOINT_CHASE },
        { TEXT_2PL_DESC4, HEAVY_TRAFFIC, ZONE, CHECKPOINT_CHASE }
    },
    {
        { TEXT_2PL_DESC5, HEAVY_TRAFFIC, TEMPLE, SAFE_DRIVING },
        { TEXT_2PL_DESC6, LIGHT_TRAFFIC, PARK, SAFE_DRIVING },
        { TEXT_2PL_DESC7, HEAVY_TRAFFIC, JUNCTION, SAFE_DRIVING },
        { TEXT_2PL_DESC8, LIGHT_TRAFFIC, ZONE, SAFE_DRIVING }
    },
    {
        { TEXT_2PL_DESC1, LIGHT_TRAFFIC, TEMPLE, BOMB_TAG },
        { TEXT_2PL_DESC2, HEAVY_TRAFFIC, PARK, BOMB_TAG },
        { TEXT_2PL_DESC3, LIGHT_TRAFFIC, JUNCTION, BOMB_TAG },
        { TEXT_2PL_DESC4, HEAVY_TRAFFIC, ZONE, BOMB_TAG }
    },
    {
        { TEXT_2PL_DESC5, HEAVY_TRAFFIC, TEMPLE, CAPTURE_THE_FLAG },
        { TEXT_2PL_DESC6, HEAVY_TRAFFIC, PARK, CAPTURE_THE_FLAG },
        { TEXT_2PL_DESC7, HEAVY_TRAFFIC, JUNCTION, CAPTURE_THE_FLAG },
        { TEXT_2PL_DESC8, LIGHT_TRAFFIC, ZONE, CAPTURE_THE_FLAG }
    },
    {
        { TEXT_2PL_DESC1, LIGHT_TRAFFIC, TEMPLE, SPEEDY_BUS },
        { TEXT_2PL_DESC2, HEAVY_TRAFFIC, PARK, SPEEDY_BUS },
        { TEXT_2PL_DESC3, LIGHT_TRAFFIC, JUNCTION, SPEEDY_BUS },
        { TEXT_2PL_DESC4, HEAVY_TRAFFIC, ZONE, SPEEDY_BUS }
    }
};
short two_player_description[7] = {
    TEXT_FE_2PL_DESC1, TEXT_FE_2PL_DESC2, TEXT_FE_2PL_DESC3, TEXT_FE_2PL_DESC4, TEXT_FE_2PL_DESC5, TEXT_FE_2PL_DESC6,
    TEXT_FE_2PL_DESC7
};
// place and direction of player 1, of player 2 and of the camera, and the checkpoints. A whole circle is 0x10000
TWO_PLAYER_LOCATION loc[NUMBER_OF_TWO_PLAYER_LOCATIONS] = {
    // TEMPLE
    {
        { 1225.0f, 64.0f, 6947.0f }, { 0.0f, 21000.0f, 0.0f }, { 1161.0f, 72.0f, 6981.0f },
        { 0.0f, 21000.0f, 0.0f }, { 1279.23f, 129.104f, 6991.9f }, { 2032.0f, -5000.0f, 0.0f },
        {
            { 857.85f, 71.13f, 6866.82f },
            { -209.65f, 10.26f, 5827.0f },
            { 289.29f, 32.22f, 6864.49f },
            { 1319.23f, 5.99f, 9333.64f },
            { 1207.0f, 18.75f, 4075.97f }
        }
    },
    // PARK
    {
        { 102.0f, 9.1f, 5532.0f }, { 135.0f, 49624.0f, 0.0f }, { 162.9f, 9.8f, 5524.1f },
        { -120.0f, 52184.0f, 0.0f }, { 357.3f, 34.0f, 5340.0f }, { 1927.0f, -10000.0f, 0.0f },
        {
            { 64.98f, 39.58f, 3647.86f },
            { 2446.0f, 11.0f, 9376.0f },
            { 762.0f, -35.0f, 5800.0f },
            { 2648.0f, 113.0f, 6813.0f },
            { -313.0f, 11.0f, 7388.0f }
        }
    },
    // JUNCTION
    {
        { -165.0f, 21.0f, -75.0f }, { 1122.0f, -135212.0f, 0.0f }, { -140.0f, 21.8f, -119.0f },
        { 1122.0f, -136304.0f, 0.0f }, { -218.77f, 123.412f, -313.9f }, { 4120.0f, 5702.0f, 0.0f },
        {
            { 2869.7f, 4.9f, 197.6f },
            { 489.7f, 3.6f, 749.4f },
            { 585.4f, -8.9f, -587.0f },
            { 1467.8f, 33.3f, 400.56f },
            { 2057.0f, -2.4f, -638.22f }
        }
    },
    // ZONE
    {
        { -2363.0f, -12.0f, 1557.0f }, { -595.7f, 65510.9f, 0.0f }, { -2372.0f, -12.0f, 1482.0f },
        { -595.7f, 65510.0f, 0.0f }, { -2026.5f, 53.4f, 1602.7f }, { -239.7f, 46251.0f, 0.0f },
        {
            { 3059.1f, 45.7f, 2089.5f },
            { -2457.0f, 37.94f, 83.38f },
            { -662.1f, 12.4f, -507.5f },
            { 4471.0f, 2.1f, 371.0f },
            { 764.8f, 6.2f, 629.4f }
        }
    }
};

enum {
    MULTI_FREECHASE = 0,
    MULTI_SURVIVOR = 1,
    MULTI_CHECKPOINTCHASE = 2,
    MULTI_SAFEDRIVING = 3,
    MULTI_BOMBTAG = 4,
    MULTI_CAPTURETHEFLAG = 5,
    MULTI_SPEEDYBUS = 6
};

// the rules of each game, in the order of the structure; there are none for TETHERED. Times are in frames
MULTI_MISSION_DATA mmd[NUMBER_OF_TWO_PLAYER_MISSIONS] = {
    // MULTI_FREECHASE
    { 0, 0, 1, TWO_PLAYER_CAMERA2, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 7200, -1000.0f, 3 },
    // MULTI_SURVIVOR
    { 0, 0, 1, TWO_PLAYER_CAMERA2, 0, 0, 600, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 3600, -1000.0f, 1 },
    // MULTI_CHECKPOINTCHASE
    { 5, 0, 1, TWO_PLAYER_CAMERA2, 0, 0, 0, 0, 0, 3, 1, 1, 3, 0, 0, 0, 0, 7200, -1000.0f, 12 },
    // MULTI_SAFEDRIVING
    { 0, 0, 1, TWO_PLAYER_CAMERA2, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 3, 3, 7200, -1000.0f, 12 },
    // MULTI_BOMBTAG
    { 0, 1, 1, TWO_PLAYER_CAMERA2, 0, 0, 600, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 3600, -1000.0f, 12 },
    // MULTI_CAPTURETHEFLAG
    { 2, 1, 1, TWO_PLAYER_CAMERA2, 0, 0, 0, 0, 0, 0, 1, 1, 3, 0, 0, 0, 0, 9600, -1000.0f, 12 },
    // MULTI_SPEEDYBUS
    { 5, 0, 0, TWO_PLAYER_CAMERA_BUS, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 10800, 0.4f, 10 }
};
float ROBBER_CLEAR_DISTANCE = 100.0f;
float ROBBER_BACK_IN_RANGE_DISTANCE = 150.0f;
float ROBBER_ESCAPE_DISTANCE = 200.0f;
int MULTI_RESET_TIME = 300;
float MULTI_RESET_DISTANCE = 70.0f;
int MULTI_camera_merge = 60;    // frames since the roles were swapped, up to 60
float MULTI_dist;
int MULTI_main_timer;    // frames played so far; hits and escapes can change it
int MULTI_local_timer;    // frames until the current state ends
int MULTI_points_1;
int MULTI_points_2;
int MULTI_result;    // 0 = a draw, or the number of the player who won
int MULTI_state;
int MULTI_temp_score;
int MULTI_temp_timechange;
int MULTI_winning_car;
int active_checkpoint[5];
int MULTI_camera_toggle;    // 0 = player 1 is the cop and player 2 the robber, 1 = the other way round

/*
================
MULTI_Init

Puts both cars, the camera and the checkpoints of the chosen game in their places and sets its rules back to
the start. Checkpoints are laid on the ground.
================
*/
void MULTI_Init(void)
{
    int i;
    MULTI_MISSION_DATA *mission;
    TWO_PLAYER_LOCATION *location;

    mission = &mmd[MULTI_mission];
    location = &loc[two_player[MULTI_mission][MULTI_sub_mission].starting_pos];

    CAR_Init_A_Vehicle_Structure(&vehicle[0], MULTI_player_1_vehicle, &location->start_position_1,
            &location->start_rotation_1, 0.0f);

    CAR_Init_A_Vehicle_Structure(&vehicle[1], MULTI_player_2_vehicle, &location->start_position_2,
            &location->start_rotation_2, 0.0f);

    camera_starting_position = location->start_position_cam;
    camera_starting_rotation = location->start_rotation_cam;

    VEH_density = two_player[MULTI_mission][MULTI_sub_mission].traffic_load;

    MULTI_main_timer = mission->start_time;
    MULTI_local_timer = 0;
    MULTI_points_1 = 0;
    MULTI_points_2 = 0;
    MULTI_result = 0;
    MULTI_camera_toggle = 0;
    MULTI_camera_merge = 60;

    MULTI_state = MULTI_LEADIN;
    MULTI_local_timer = 120;

    new_camera_view = mission->default_camera_view;

    for (i = 0; i < mission->number_of_checkpoints; i++) {
        location->checkpoints[i].y = NewShadow(&location->checkpoints[i], 0.0f, 0.0f, 0);
        active_checkpoint[i] = 1;
    }
}

/*
================
MULTI_Flash_On_Vehicle

Writes words with a shadow above a car, in letters that grow and shrink between half of max_size and all of
it. With sync 1 they do so in the opposite rhythm of sync 0. Nothing is written when the car isn't in front of
the camera, except for the car that the camera follows.
================
*/
void MULTI_Flash_On_Vehicle(VEHICLE_TYPE *ptr_to_vehicle, char *words, int max_size, int sync)
{
    NUVEC pos;
    NUVEC scrpos;
    int size;

    pos = ptr_to_vehicle->pos;
    pos.y += 5.0f;

    size = (SIN16(SS_clock * 1500.0f + sync * 0x8000) + 3.0f) * 0.25f * max_size;

    OVERLAYS_GetScreenCoord(&pos, &scrpos);

    if (ptr_to_vehicle == camera_settings[new_camera_view].origin) {
        scrpos.y = scrpos.y < 180.0f * 16.0f ? scrpos.y : 180.0f * 16.0f;
    }

    if ((scrpos.z > -5.0f && scrpos.z < 80000.0f) || ptr_to_vehicle == camera_settings[new_camera_view].origin) {
        FONT_WriteStringFlash(words, size, scrpos.x + 32.0f, scrpos.y - size * 8 + 16.0f, 0x80000000, CENTRE);
        FONT_WriteStringFlash(words, size, scrpos.x, scrpos.y - size * 8, 0x8020C0C0, CENTRE);
    }
}

/*
================
MULTI_Reset_To_Nearest_Node

Puts both cars back on the road: the cop at the point of the road that is nearest to the robber and leads
about the same way as the camera looks, the robber MULTI_RESET_DISTANCE further on. If one of them would stand
more than 8 higher than the other, the next point of the road is tried, up to 256 times.
================
*/
void MULTI_Reset_To_Nearest_Node(void)
{
    VEHICLE_TYPE *ptr_to_vehicle;
    NUVEC temp_rot;
    NUVEC temp_pos;
    int i;
    int best_point;
    float best_distance;
    float dist;
    float direction_of_road;
    float diff_in_angle;
    NUVEC diff;
    int cop_car;
    int robber_car;
    int bail_counter;

    bail_counter = 0;

    if (MULTI_camera_toggle == 0) {
        cop_car = 0;
        robber_car = 1;
    } else {
        cop_car = 1;
        robber_car = 0;
    }

    best_point = -1;
    best_distance = 10000000.0f;
    ptr_to_vehicle = &vehicle[robber_car];

    for (i = 0; i < VEH_numpoints; i++) {
        diff.x = ptr_to_vehicle->pos.x - VEH_roads[i].sx;
        diff.y = ptr_to_vehicle->pos.y - VEH_roads[i].sy;
        diff.z = ptr_to_vehicle->pos.z - VEH_roads[i].sz;
        dist = NuFsqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

        diff.x = VEH_roads[VEH_roads[i].next].sx - VEH_roads[i].sx;
        diff.z = VEH_roads[VEH_roads[i].next].sz - VEH_roads[i].sz;
        direction_of_road = NuAtan2D(diff.x, diff.z);
        diff_in_angle = direction_of_road - camera_1.rot.y;
        while (diff_in_angle < -0x8000) {
            diff_in_angle += 0x10000;
        }
        while (diff_in_angle >= 0x8000) {
            diff_in_angle -= 0x10000;
        }

        if (dist < best_distance && diff_in_angle < 0x4000 && diff_in_angle > -0x4000
                && VEH_roads[i].next != 0xFFFF) {
            best_point = i;
            best_distance = dist;
        }
    }

next_point:
    bail_counter++;

    VEH_destroy_visible_cars();

    temp_pos.x = VEH_roads[best_point].sx;
    temp_pos.y = VEH_roads[best_point].sy + 3.0f;
    temp_pos.z = VEH_roads[best_point].sz;
    ptr_to_vehicle = &vehicle[cop_car];
    temp_rot = camera_1.rot;

    diff.x = VEH_roads[VEH_roads[best_point].next].sx - VEH_roads[best_point].sx;
    diff.z = VEH_roads[VEH_roads[best_point].next].sz - VEH_roads[best_point].sz;
    direction_of_road = NuAtan2D(diff.x, diff.z);
    temp_rot.y = direction_of_road + 0x8000;

    VEH_destroy_box_link(cop_car);
    CAR_Init_A_Vehicle_Structure(ptr_to_vehicle, ptr_to_vehicle->ctemplate - car_template, &temp_pos, &temp_rot,
            0.0f);

    ptr_to_vehicle->pos.y += 0.0f;    // no height is added in this release
    VEH_update_box_links(cop_car, 12);

    temp_pos.x = VEH_roads[VEH_roads[best_point].next].sx;
    temp_pos.y = VEH_roads[VEH_roads[best_point].next].sy + 3.0f;
    temp_pos.z = VEH_roads[VEH_roads[best_point].next].sz;

    diff.x = temp_pos.x - vehicle[cop_car].pos.x;
    diff.y = temp_pos.y - vehicle[cop_car].pos.y;
    diff.z = temp_pos.z - vehicle[cop_car].pos.z;
    dist = NuFsqrt(diff.x * diff.x + diff.z * diff.z);
    if (dist > 150.0f) {
        printf("Dist : %f.\n", dist);
    }
    temp_pos.x = vehicle[cop_car].pos.x + diff.x * MULTI_RESET_DISTANCE / dist;
    temp_pos.y = vehicle[cop_car].pos.y + diff.y * MULTI_RESET_DISTANCE / dist + 20.0f;
    temp_pos.z = vehicle[cop_car].pos.z + diff.z * MULTI_RESET_DISTANCE / dist;

    ptr_to_vehicle = &vehicle[robber_car];

    diff.x = VEH_roads[VEH_roads[VEH_roads[best_point].next].next].sx - VEH_roads[VEH_roads[best_point].next].sx;
    diff.z = VEH_roads[VEH_roads[VEH_roads[best_point].next].next].sz - VEH_roads[VEH_roads[best_point].next].sz;
    direction_of_road = NuAtan2D(diff.x, diff.z);
    temp_rot = camera_1.rot;
    temp_rot.y = direction_of_road + 0x8000;

    VEH_destroy_box_link(robber_car);
    CAR_Init_A_Vehicle_Structure(ptr_to_vehicle, ptr_to_vehicle->ctemplate - car_template, &temp_pos, &temp_rot,
            0.0f);

    ptr_to_vehicle->pos.y += 0.0f;    // no height is added in this release
    VEH_update_box_links(robber_car, 12);

    if (NuFabs(vehicle[robber_car].pos.y - vehicle[cop_car].pos.y) > 8.0f && bail_counter < 256) {
        best_point = VEH_roads[best_point].next;
        goto next_point;
    }
}

int tempt = 60;    // how far the lights of MULTI_Running stand from the left and the right edge, in pixels

/*
================
MULTI_Running

Runs one frame of a game for two players: finds out who has scored, shows the messages and the count down
between two rounds, and ends the level when the time is up or a player has enough points. MULTI_state says
what is going on.
================
*/
void MULTI_Running(void)
{
    MULTI_MISSION_DATA *mission = &mmd[MULTI_mission];
    TWO_PLAYER_LOCATION *location = &loc[two_player[MULTI_mission][MULTI_sub_mission].starting_pos];
    NUVEC diff;
    NUMTX temp_mtx;
    NUVEC temp_scale_m = { 1.0f, 1.0f, 1.0f };
    int i;
    int robber_hit_checkpoint;
    float dist;
    float closest_dist;
    int closest_one;
    int cop_car;
    int robber_car;
    float master_seconds;
    NUVEC scrpos;
    int size;
    int max_size;
    char words[32];
    float shift;
    int bright;

    if (MULTI_camera_toggle == 0) {
        cop_car = 0;
        robber_car = 1;
    } else {
        cop_car = 1;
        robber_car = 0;
    }

    diff.x = vehicle[cop_car].pos.x - vehicle[robber_car].pos.x;
    diff.y = vehicle[cop_car].pos.y - vehicle[robber_car].pos.y;
    diff.z = vehicle[cop_car].pos.z - vehicle[robber_car].pos.z;
    MULTI_dist = NuFsqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

    // the camera moves to its new car after the roles have been swapped
    if (MULTI_camera_merge < 60) {
        MULTI_camera_merge++;
        if (camera_clock < 150) {
            camera_clock += 2;
        } else {
            camera_clock = 150;
        }
        new_camera_view = mission->default_camera_view;
    } else {
        new_camera_view = mission->default_camera_view;
    }

    camera_settings[new_camera_view].origin = &vehicle[cop_car];
    camera_settings[new_camera_view].target_origin = &vehicle[robber_car];

    if ((MULTI_state == MULTI_GAMEOVER || MULTI_state == MULTI_TERMINATE || MULTI_state == MULTI_DO_NOTHING)
            && MULTI_result && MULTI_mission != MULTI_SPEEDYBUS) {
        new_camera_view = FLOAT_CAM_LOW;
        camera_settings[new_camera_view].origin = &vehicle[MULTI_winning_car];
        camera_settings[new_camera_view].target_origin = &vehicle[MULTI_winning_car];
    }

    // draw the checkpoints that are left, and find the one nearest to the robber and one that the robber is in
    robber_hit_checkpoint = -1;
    closest_one = 0;
    closest_dist = 1000000.0f;
    for (i = 0; i < mission->number_of_checkpoints; i++) {
        if (active_checkpoint[i]) {
            NuMtxSetScale(&temp_mtx, &temp_scale_m);
            *(NUVEC *) &temp_mtx._30 = location->checkpoints[i];
            NuSpecialDrawAt(special_obj_objptr, &temp_mtx);

            OVERLAYS_AddPositionsOfOtherObjects(&location->checkpoints[i], 5, NULL);

            diff.x = vehicle[robber_car].pos.x - location->checkpoints[i].x;
            diff.y = vehicle[robber_car].pos.y - location->checkpoints[i].y;
            diff.z = vehicle[robber_car].pos.z - location->checkpoints[i].z;
            dist = NuFsqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
            if (dist < 20.0f) {
                robber_hit_checkpoint = i;
            }
            if (dist < closest_dist) {
                closest_dist = dist;
                closest_one = i;
            }
        }
    }

    // what the arrow points to
    if (mission->number_of_checkpoints) {
        overlay_arrowtarget = location->checkpoints[closest_one];
    } else {
        overlay_arrowtarget = vehicle[robber_car].pos;
    }

    if (mission->number_of_checkpoints == 2) {
        if (MULTI_camera_toggle == 0) {
            overlay_arrowtarget = location->checkpoints[1];
        } else {
            overlay_arrowtarget = location->checkpoints[0];
        }
    }

    // a robber far ahead gets slower
    if (ROBBER_ESCAPE_DISTANCE / 2.0f < MULTI_dist) {
        vehicle[robber_car].top_speed_multiplier = (ROBBER_ESCAPE_DISTANCE * 2.0f - MULTI_dist)
                / (ROBBER_ESCAPE_DISTANCE * 1.5);
    }

    switch (MULTI_state) {
    case MULTI_LEADIN:
        if (MULTI_local_timer) {
            max_size = 32;
            scrpos.x = 320.0f * 16.0f;
            scrpos.y = 120.0f * 16.0f;

            switch (MULTI_mission) {
            case MULTI_FREECHASE:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE1].ptr);
                break;
            case MULTI_SURVIVOR:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE2].ptr);
                break;
            case MULTI_CHECKPOINTCHASE:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE3].ptr);
                break;
            case MULTI_SAFEDRIVING:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE4].ptr);
                break;
            case MULTI_BOMBTAG:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE5].ptr);
                break;
            case MULTI_CAPTURETHEFLAG:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE6].ptr);
                break;
            case MULTI_SPEEDYBUS:
                strcpy(words, text_ptrs[TEXT_2PL_TITLE7].ptr);
                break;
            }
            size = max_size;

            bright = 128;
            if (MULTI_local_timer < 30) {
                bright = MULTI_local_timer * 128 / 30;
            }
            if (paused == 0 && moveallowed) {
                FONT_WriteStringFlash(words, size, scrpos.x + 32.0f, scrpos.y - size * 8 + 16.0f,
                        COLOUR32(0, 0, 0, bright), CENTRE);
                FONT_WriteStringFlash(words, size, scrpos.x, scrpos.y - size * 8, COLOUR32(0xC0, 0xC0, 0x20, bright),
                        CENTRE);

                MULTI_local_timer--;
            }
        } else {
            MULTI_state = MULTI_RUNNING;
        }
        break;
    case MULTI_RUNNING:
        if (paused == 0 && moveallowed) {
            if (cheats[CHEAT_UNLIMITED_TIME].activated != 1) {
                MULTI_main_timer++;
            }
        }
        if (MULTI_mission == MULTI_CAPTURETHEFLAG && MULTI_main_timer < 180 && paused == 0
                && cheats[CHEAT_UNLIMITED_TIME].activated != 1) {
            MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_FLAG_CARRIER].ptr, 24, 0);
        }

        if (robber_hit_checkpoint != -1 && mission->number_of_checkpoints != 2) {
            MULTI_state = MULTI_ROBBER_SCORE_AND_CONTINUE;
            MULTI_local_timer = 180;
            MULTI_points_2 += mission->points_for_reaching_checkpoint;
            MULTI_temp_score = mission->points_for_reaching_checkpoint;
            active_checkpoint[robber_hit_checkpoint] = 0;
        } else if (robber_hit_checkpoint != -1 && mission->number_of_checkpoints == 2) {
            if (robber_hit_checkpoint == 0 && MULTI_camera_toggle == 1) {
                MULTI_state = MULTI_ROBBER_SCORE_AND_RESET;
                MULTI_local_timer = 180;
                MULTI_points_1 += mission->points_for_reaching_checkpoint;
                MULTI_temp_score = mission->points_for_reaching_checkpoint;
            }
            if (robber_hit_checkpoint == 1 && MULTI_camera_toggle == 0) {
                MULTI_state = MULTI_ROBBER_SCORE_AND_RESET;
                MULTI_local_timer = 180;
                MULTI_points_2 += mission->points_for_reaching_checkpoint;
                MULTI_temp_score = mission->points_for_reaching_checkpoint;
            }
        } else {
            if ((vehicle[cop_car].have_we_collided == robber_car + 1
                    || vehicle[robber_car].have_we_collided == cop_car + 1) && MULTI_mission != MULTI_SPEEDYBUS) {
                MULTI_points_1 += mission->points_for_hitting_robber;
                MULTI_temp_score = mission->points_for_hitting_robber;
                MULTI_main_timer += mission->time_change_for_hitting_robber;
                MULTI_temp_timechange = mission->time_change_for_hitting_robber;
                MULTI_state = MULTI_COP_SCORE_AND_RESET;
                MULTI_local_timer = 180;
                if (mission->swap_roles_on_impact) {
                    MULTI_camera_toggle = 1 - MULTI_camera_toggle;

                    camera_clock = 0;
                    camera_starting_position = camera_1.pos;
                    camera_starting_rotation = camera_1.rot;

                    MULTI_camera_merge = 0;
                    MULTI_state = MULTI_COP_SCORE_AND_CONTINUE;
                }
                goto scored;    // a hit is the only score of this frame
            }

            if (MULTI_dist > ROBBER_ESCAPE_DISTANCE && mission->reset_when_robber_escape) {
                if (MULTI_camera_toggle == 0) {
                    MULTI_points_2 += mission->points_for_robber_escape;
                    MULTI_temp_score = mission->points_for_robber_escape;
                    MULTI_temp_timechange = mission->time_change_for_robber_escape;
                    MULTI_main_timer += mission->time_change_for_robber_escape;
                    MULTI_state = MULTI_ROBBER_SCORE_AND_RESET;
                    MULTI_local_timer = 180;
                    if (mission->robber_too_slow_flag) {
                        MULTI_state = MULTI_ROBBER_SCORE_COP_SLOW_AND_RESET;
                    }
                } else {
                    MULTI_points_1 += mission->points_for_robber_escape;
                    MULTI_temp_score = mission->points_for_robber_escape;
                    MULTI_temp_timechange = mission->time_change_for_robber_escape;
                    MULTI_main_timer += mission->time_change_for_robber_escape;
                    MULTI_state = MULTI_COP_SCORE_AND_RESET;
                    MULTI_local_timer = 180;
                    if (mission->robber_too_slow_flag) {
                        MULTI_state = MULTI_ROBBER_SCORE_COP_SLOW_AND_RESET;
                    }
                }
            } else {
                if (vehicle[cop_car].have_we_collided && vehicle[cop_car].have_we_collided != robber_car + 1) {
                    MULTI_main_timer += mission->time_change_for_cop_hitting_traffic;
                    MULTI_temp_timechange = mission->time_change_for_cop_hitting_traffic;
                    MULTI_points_2 += mission->points_for_robber_when_cop_hits_traffic;
                    MULTI_temp_score = mission->points_for_robber_when_cop_hits_traffic;
                    if (MULTI_temp_score) {
                        MULTI_state = MULTI_ROBBER_SCORE_AND_RESET;
                        MULTI_local_timer = 180;
                    }
                }

                if (vehicle[robber_car].have_we_collided && vehicle[robber_car].have_we_collided != cop_car + 1) {
                    MULTI_main_timer += mission->time_change_for_robber_hitting_traffic;
                    MULTI_temp_timechange = mission->time_change_for_robber_hitting_traffic;
                    MULTI_points_1 += mission->points_for_cop_when_robber_hits_traffic;
                    MULTI_temp_score = mission->points_for_cop_when_robber_hits_traffic;
                    if (MULTI_temp_score) {
                        MULTI_state = MULTI_COP_SCORE_AND_RESET;
                        MULTI_local_timer = 180;
                    }
                }
            scored:
                ;
            }
        }

        if (MULTI_main_timer < 0) {
            MULTI_main_timer = 0;
        }

        // is the game over?
        if (MULTI_main_timer >= mission->time_when_level_ends) {
            if (MULTI_camera_toggle == 0) {
                MULTI_points_1 += mission->points_for_cop_if_time_up;
                MULTI_points_2 += mission->points_for_robber_if_time_up;
            } else {
                MULTI_points_2 += mission->points_for_cop_if_time_up;
                MULTI_points_1 += mission->points_for_robber_if_time_up;
            }
        }

        if (MULTI_main_timer >= mission->time_when_level_ends || MULTI_points_1 >= mission->points_when_level_ends
                || MULTI_points_2 >= mission->points_when_level_ends
                || (vehicle[0].speed < mission->speed_when_level_end && MULTI_main_timer >= 241)) {
            if (MULTI_points_1 > MULTI_points_2) {
                MULTI_result = 1;
                MULTI_winning_car = 0;
            } else if (MULTI_points_1 < MULTI_points_2) {
                MULTI_result = 2;
                MULTI_winning_car = 1;
            } else {
                MULTI_result = 0;
                MULTI_winning_car = NuRandFloat() * 2.0f;
            }

            if ((vehicle[0].speed < mission->speed_when_level_end && MULTI_main_timer >= 241)
                    || MULTI_mission == MULTI_BOMBTAG) {
                vehicle[0].linear_velocity.y += 2.0f;
                NuMtxRotateX(&vehicle[0].car_velocity_matrix, 500);
                NuMtxRotateY(&vehicle[0].car_velocity_matrix, 500);
                NuMtxRotateZ(&vehicle[0].car_velocity_matrix, 500);

                if (MULTI_mission == MULTI_BOMBTAG) {
                    EFFECTS_trigger(vehicle[0].pos.x, vehicle[0].pos.y, vehicle[0].pos.z, 1);
                }
            }

            MULTI_state = MULTI_GAMEOVER;
            MULTI_local_timer = 300;
        }

        break;
    case MULTI_COP_SCORE_AND_CONTINUE:
        if (MULTI_local_timer) {
            if (MULTI_mission == MULTI_BOMBTAG && MULTI_local_timer < 120) {
                if (paused == 0 && moveallowed) {
                    MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_BOMBONBOARD].ptr, 24, 0);
                }
            }
            if (MULTI_mission == MULTI_CAPTURETHEFLAG && MULTI_local_timer < 120) {
                if (paused == 0 && moveallowed) {
                    MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_YOUGOTTHEFLAG].ptr, 24, 0);
                }
            }
            if (MULTI_temp_score) {
                if (paused == 0 && moveallowed) {
                    MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_POINTS].ptr, 16, 0);
                    FONT_WriteStringNumberFlash(text_ptrs[TEXT_2PL_PL1SCORES].ptr, MULTI_temp_score, 48, 320 * 16,
                            50 * 16, 0x8020C0C0, CENTRE);
                }
            }

            if (MULTI_temp_timechange && paused == 0 && moveallowed) {
                FONT_WriteStringNumberFlash(text_ptrs[TEXT_2PL_TIMEBONUS].ptr, MULTI_temp_timechange / 60, 48,
                        320 * 16, 50 * 16, 0x8020C0C0, CENTRE);
            }
            if (paused == 0 && moveallowed) {
                MULTI_local_timer--;
            }
        } else {
            MULTI_state = MULTI_RUNNING;
        }
        break;
    case MULTI_ROBBER_SCORE_AND_CONTINUE:
        if (MULTI_local_timer) {
            if (MULTI_temp_score && paused == 0 && moveallowed) {
                if (MULTI_temp_score == 1) {
                    MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_CCBONUS].ptr, 24, 0);
                } else if (MULTI_temp_score == 3) {
                    MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_CHECKPOINT3PTS].ptr, 24, 0);
                } else {
                    MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_CHECKPOINT2PTS].ptr, 24, 0);
                }
            }
            if (MULTI_temp_timechange && paused == 0) {
                FONT_WriteStringNumberFlash(text_ptrs[TEXT_2PL_TIMEREDUCED].ptr, MULTI_temp_timechange / 60, 48,
                        320 * 16, 50 * 16, 0x8020C0C0, CENTRE);
            }
            if (paused == 0 && moveallowed) {
                MULTI_local_timer--;
            }
        } else {
            MULTI_state = MULTI_RUNNING;
        }
        break;
    case MULTI_ROBBER_SCORE_COP_SLOW_AND_RESET:
        if (MULTI_local_timer) {
            if (paused == 0 && moveallowed) {
                if (MULTI_temp_score) {
                    MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_BONUS1POINT].ptr, 24, 0);
                }
                MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_TOOSLOW].ptr, 24, 1);
                MULTI_local_timer--;
            }
        } else {
            MULTI_local_timer = MULTI_RESET_TIME;
            MULTI_Reset_To_Nearest_Node();
            camera_clock = 0;
            camera_starting_position = camera_1.pos;
            camera_starting_rotation = camera_1.rot;
            MULTI_state = MULTI_RESET;
        }
        break;
    case MULTI_COP_SCORE_AND_RESET:
        if (MULTI_local_timer) {
            if (MULTI_temp_score) {
                if (MULTI_mission == MULTI_SAFEDRIVING) {
                    if (paused == 0 && moveallowed) {
                        if (MULTI_temp_score == 1) {
                            MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_TOOSLOW].ptr, 24, 1);
                            MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_BONUS1POINT].ptr, 24, 0);
                        } else {
                            MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_SAFETYBONUS3POINTS].ptr, 24,
                                    0);
                        }
                    }
                } else if (MULTI_mission == MULTI_CAPTURETHEFLAG) {
                    if (paused == 0 && moveallowed) {
                        if (MULTI_temp_score == 1) {
                            MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_HIT1POINT].ptr, 24, 0);
                        } else if (MULTI_temp_score == 3) {
                            MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_FLAGSAFE3POINTS].ptr, 24, 0);
                        } else {
                            MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_CCHIT].ptr, 24, 0);
                        }
                    }
                } else if (paused == 0 && moveallowed) {
                    if (MULTI_temp_score == 1) {
                        MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_HIT1POINT].ptr, 24, 0);
                    } else if (MULTI_temp_score == 3) {
                        MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_HIT3POINTS].ptr, 24, 0);
                    } else {
                        MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_CCHIT].ptr, 24, 0);
                    }
                }
            }
            if (MULTI_temp_timechange && paused == 0 && moveallowed) {
                MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_TOOSLOWTIMEREDUCED].ptr, 24, 0);
            }

            if (paused == 0 && moveallowed) {
                MULTI_local_timer--;
            }
        } else {
            MULTI_local_timer = MULTI_RESET_TIME;
            MULTI_Reset_To_Nearest_Node();
            camera_clock = 0;
            camera_starting_position = camera_1.pos;
            camera_starting_rotation = camera_1.rot;
            MULTI_state = MULTI_RESET;
        }
        break;
    case MULTI_ROBBER_SCORE_AND_RESET:
        if (MULTI_local_timer) {
            if (paused == 0 && moveallowed) {
                if (MULTI_temp_score) {
                    if (MULTI_mission == MULTI_SAFEDRIVING) {
                        MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_SAFETYBONUS3POINTS].ptr, 24,
                                0);
                    } else if (MULTI_mission == MULTI_CAPTURETHEFLAG) {
                        if (MULTI_temp_score == 1) {
                            MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_HIT1POINT].ptr, 24, 0);
                        } else if (MULTI_temp_score == 3) {
                            MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_FLAGSAFE3POINTS].ptr, 24,
                                    0);
                        } else {
                            MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_CCHIT].ptr, 24, 0);
                        }
                    } else {
                        MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_ESCAPED1POINT].ptr, 24, 0);
                    }
                }
                if (MULTI_temp_timechange) {
                    MULTI_Flash_On_Vehicle(&vehicle[cop_car], text_ptrs[TEXT_2PL_TOOSLOWTIMEREDUCED].ptr, 24, 0);
                }
                MULTI_local_timer--;
            }
        } else {
            MULTI_state = MULTI_RESET;
            MULTI_local_timer = MULTI_RESET_TIME;

            if (MULTI_mission == MULTI_CAPTURETHEFLAG) {
                MULTI_camera_toggle = 1 - MULTI_camera_toggle;
            }

            MULTI_Reset_To_Nearest_Node();
            camera_clock = 0;
            camera_starting_position = camera_1.pos;
            camera_starting_rotation = camera_1.rot;
        }
        break;
    case MULTI_RESET:
        if (MULTI_local_timer) {
            vehicle[0].handbrake = 1.0f;
            vehicle[0].car_thrust = 0.0f;
            vehicle[1].handbrake = 1.0f;
            vehicle[1].car_thrust = 0.0f;

            VEH_destroy_visible_cars();

            if (MULTI_mission == MULTI_CAPTURETHEFLAG && paused == 0 && moveallowed) {
                MULTI_Flash_On_Vehicle(&vehicle[robber_car], text_ptrs[TEXT_2PL_FLAG_CARRIER].ptr, 24, 0);
            }

            // the three lights come in from both sides, stay, and leave again
            if (MULTI_local_timer >= 301) {
                shift = -30.0f;
            }
            if (MULTI_local_timer < 301 && MULTI_local_timer >= 271) {
                shift = 270 - MULTI_local_timer;
            }
            if (MULTI_local_timer < 271 && MULTI_local_timer >= 31) {
                shift = 0.0f;
            }
            if (MULTI_local_timer < 31) {
                shift = MULTI_local_timer - 30;
            }
            if (paused == 0 && moveallowed) {
                panel_gfx_struct *pg;
                int l1;
                int l2;
                int l3;

                // the pictures: 10 at first, then 8, one light after the other, and 9 for all three at the start
                if (MULTI_local_timer >= 241) {
                    l1 = 10;
                    l2 = 10;
                    l3 = 10;
                } else if (MULTI_local_timer >= 181) {
                    l1 = 10;
                    l2 = 10;
                    l3 = 8;
                } else if (MULTI_local_timer >= 121) {
                    l1 = 10;
                    l2 = 8;
                    l3 = 8;
                } else if (MULTI_local_timer >= 61) {
                    l1 = 8;
                    l2 = 8;
                    l3 = 8;
                } else {
                    l1 = 9;
                    l2 = 9;
                    l3 = 9;
                }
                pg = &o2_pause_gfx[l1];
                OVERLAYS_NuRndrRectUV2di_480((shift * 4.0f + tempt) * 16.0f - pg->w / 2, 100 * 16, pg->w, pg->h,
                        pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                OVERLAYS_NuRndrRectUV2di_480((640.0f - (shift * 4.0f + tempt)) * 16.0f - pg->w / 2, 100 * 16, pg->w,
                        pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);

                pg = &o2_pause_gfx[l2];
                OVERLAYS_NuRndrRectUV2di_480((shift * 4.0f + tempt) * 16.0f - pg->w / 2, 130 * 16, pg->w, pg->h,
                        pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                OVERLAYS_NuRndrRectUV2di_480((640.0f - (shift * 4.0f + tempt)) * 16.0f - pg->w / 2, 130 * 16, pg->w,
                        pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);

                pg = &o2_pause_gfx[l3];
                OVERLAYS_NuRndrRectUV2di_480((shift * 4.0f + tempt) * 16.0f - pg->w / 2, 160 * 16, pg->w, pg->h,
                        pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
                OVERLAYS_NuRndrRectUV2di_480((640.0f - (shift * 4.0f + tempt)) * 16.0f - pg->w / 2, 160 * 16, pg->w,
                        pg->h, pg->u0, pg->v0, pg->u0 + pg->u1, pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }

            if (MULTI_local_timer == 240) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_beep = 1;
            }
            if (MULTI_local_timer == 180) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_beep = 1;
            }
            if (MULTI_local_timer == 120) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_beep = 1;
            }
            if (MULTI_local_timer == 60) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_long_beep = 1;
            }

            if (paused == 0 && moveallowed) {
                MULTI_local_timer--;
            }
        } else {
            MULTI_state = MULTI_RUNNING;
        }
        break;
    case MULTI_GAMEOVER:
        if (MULTI_local_timer) {
            if (paused == 0 && moveallowed) {
                MULTI_local_timer--;
                if (MULTI_mission == MULTI_BOMBTAG) {
                    if (MULTI_result == 2) {
                        EFFECTS_trigger(vehicle[0].pos.x, vehicle[0].pos.y, vehicle[0].pos.z, 1);
                    } else if (MULTI_result == 1) {
                        EFFECTS_trigger(vehicle[1].pos.x, vehicle[1].pos.y, vehicle[1].pos.z, 1);
                    }
                }
                if (MULTI_mission == MULTI_SPEEDYBUS) {
                    if (MULTI_points_1 == 10 || MULTI_points_2 == 10) {
                        MULTI_Flash_On_Vehicle(&vehicle[1], text_ptrs[TEXT_2PL_WINNER].ptr, 48, 1);
                        MULTI_Flash_On_Vehicle(&vehicle[0], text_ptrs[TEXT_2PL_WINNER].ptr, 48, 0);
                    } else {
                        FONT_WriteStringFlash(text_ptrs[TEXT_2PL_BOOMTOOSLOW].ptr, 32, 320 * 16, 100 * 16, 0x8020C0C0,
                                CENTRE);
                        EFFECTS_trigger(vehicle[0].pos.x, vehicle[0].pos.y, vehicle[0].pos.z, 1);
                    }
                } else {
                    switch (MULTI_result) {
                    case 0:
                        FONT_WriteStringFlash(text_ptrs[TEXT_2PL_GAMEOVER].ptr, 24, 322 * 16, 151 * 16, 0x80000000,
                                CENTRE);
                        FONT_WriteStringFlash(text_ptrs[TEXT_2PL_GAMEOVER].ptr, 24, 320 * 16, 150 * 16, 0x8020C0C0,
                                CENTRE);
                        break;
                    case 1:
                        MULTI_Flash_On_Vehicle(&vehicle[1], text_ptrs[TEXT_2PL_LOSER].ptr, 24, 1);
                        MULTI_Flash_On_Vehicle(&vehicle[0], text_ptrs[TEXT_2PL_WINNER].ptr, 48, 0);
                        break;
                    case 2:
                        MULTI_Flash_On_Vehicle(&vehicle[0], text_ptrs[TEXT_2PL_LOSER].ptr, 24, 0);
                        MULTI_Flash_On_Vehicle(&vehicle[1], text_ptrs[TEXT_2PL_WINNER].ptr, 48, 1);
                        break;
                    }
                }
            }
        } else {
            MULTI_state = MULTI_TERMINATE;
        }
        break;
    case MULTI_TERMINATE:
        game_status = GAMESTATUS_SUCCESS;
        game_exit_counter = 120;
        MULTI_state = MULTI_DO_NOTHING;
        break;
    case MULTI_DO_NOTHING:
        break;
    }

    // the clock and the points
    if (MULTI_state != MULTI_TERMINATE && MULTI_state != MULTI_DO_NOTHING) {
        master_seconds = mission->time_when_level_ends / 60 - MULTI_main_timer / 60;

        if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
            OVERLAYS_drawlargeclock(master_seconds * 60.0f);

            switch (MULTI_mission) {
            case MULTI_FREECHASE:
            case MULTI_CHECKPOINTCHASE:
            case MULTI_SAFEDRIVING:
            case MULTI_CAPTURETHEFLAG:
                NuRndrRectUV2di(50 * 16, 180 * 16, 80 * 16, 40 * 16, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080,
                        materials[MAT_PLAYER1_ICON]);
                FONT_WriteNumberFlash(MULTI_points_1, 24, 40 * 16, 190 * 16, 0x8020C0C0, LEFT_JUSTIFY);
                NuRndrRectUV2di(500 * 16, 180 * 16, 80 * 16, 40 * 16, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080,
                        materials[MAT_PLAYER2_ICON]);
                FONT_WriteNumberFlash(MULTI_points_2, 24, 570 * 16, 190 * 16, 0x8020C0C0, LEFT_JUSTIFY);
                break;
            case MULTI_SPEEDYBUS:
                NuRndrRectUV2di(500 * 16, 180 * 16, 80 * 16, 40 * 16, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080,
                        materials[MAT_PLAYER2_ICON]);
                FONT_WriteNumberFlash(MULTI_points_2, 24, 570 * 16, 190 * 16, 0x8020C0C0, LEFT_JUSTIFY);
                break;
            }

            if (MULTI_mission == MULTI_CAPTURETHEFLAG) {
                if (robber_car == 0) {
                    NuRndrRectUV2di(50 * 16, 165 * 16, 43 * 16, 27 * 8, 421.0f / 512.0f, 129.0f / 512.0f,
                            464.0f / 512.0f, 156.0f / 512.0f, 0x80808080, materials[MAT_OSD1]);
                } else if (robber_car == 1) {
                    NuRndrRectUV2di(515 * 16, 165 * 16, 43 * 16, 27 * 8, 421.0f / 512.0f, 129.0f / 512.0f,
                            464.0f / 512.0f, 156.0f / 512.0f, 0x80808080, materials[MAT_OSD1]);
                }
            }
        }
    }
}
