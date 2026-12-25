// driver.c -- the two people who can be seen in a player's car: Madoka and Yan, or Hou and Chan

#include "common.h"

// the animations in Driver_AnimData: those of the driver first, then those of the other person
enum {
    MADOKA_LTURN,
    MADOKA_RTURN,
    MADOKA_ACCELERATE,
    MADOKA_BRAKE,
    MADOKA_JOLT,
    MADOKA_REVERSE,
    YAN_LTURN,
    YAN_RTURN,
    YAN_ACCELERATE,
    YAN_BRAKE,
    YAN_JOLT,
    YAN_REVERSE
};

// what the car does: old_we_are_steering
enum {
    LEFT,
    RIGHT,
    JOLT,
    REVERSE,
    ACCELERATE,
    BRAKE,
    DRIVER_CENTRE
};

int DRIVER_Cheat = 0;
NUHGOBJ *driver1;
NUHGOBJ *driver2;
NUHGOBJ *driver1_1;
NUHGOBJ *driver2_1;
NUHGOBJ *driver1_2;
NUHGOBJ *driver2_2;
DRIVER_INFO_TYPE *Driver_Cheat;
DRIVER_INFO_TYPE *Driver_Normal;
DRIVER_INFO_TYPE Driver_Cheat_1[41];
DRIVER_INFO_TYPE Driver_Normal_1[41];
DRIVER_INFO_TYPE Driver_Cheat_2[41];
DRIVER_INFO_TYPE Driver_Normal_2[41];
DRIVER_ANIM_TYPE *Driver_AnimData;
DRIVER_ANIM_TYPE Driver_AnimData_1[15];
DRIVER_ANIM_TYPE Driver_AnimData_2[15];
DRIVER_CURRENT_ANIM_TYPE *Driver1_Anim;
DRIVER_CURRENT_ANIM_TYPE *Driver2_Anim;
DRIVER_CURRENT_ANIM_TYPE Player1_Driver1_Anim;
DRIVER_CURRENT_ANIM_TYPE Player1_Driver2_Anim;
DRIVER_CURRENT_ANIM_TYPE Player2_Driver1_Anim;
DRIVER_CURRENT_ANIM_TYPE Player2_Driver2_Anim;
short *old_we_are_steering;

/*
================
DRIVER_Reset

Lets the four figures of both players sit still.
================
*/
void DRIVER_Reset(void)
{
    Player1_Driver1_Anim.current_frame = Player1_Driver2_Anim.current_frame = 0.0f;
    Player1_Driver2_Anim.anim_type = NULL;
    Player1_Driver1_Anim.anim_type = NULL;
    Player1_Driver2_Anim.old_we_are_steering = DRIVER_CENTRE;
    Player1_Driver1_Anim.old_we_are_steering = DRIVER_CENTRE;

    Player2_Driver1_Anim.current_frame = Player2_Driver2_Anim.current_frame = 0.0f;
    Player2_Driver2_Anim.anim_type = NULL;
    Player2_Driver1_Anim.anim_type = NULL;
    Player2_Driver2_Anim.old_we_are_steering = DRIVER_CENTRE;
    Player2_Driver1_Anim.old_we_are_steering = DRIVER_CENTRE;
}

/*
================
DRIVER_Load

Loads the figures of the mission: Madoka and Yan for the first story and its bonus missions (SNDMAN_Mission_Level
0 to 9 and 20 to 29), Hou and Chan for the second (10 to 19 and 30 to 39), both pairs with two players. Hou uses
the entries of Madoka in the list of animations, Chan those of Yan. Then it notes where the pair sits in each car.
================
*/
void DRIVER_Load(void)
{
    VARIPTR anim_buffer_end;

    if (player_count >= 2 || SNDMAN_Mission_Level < 10 || (SNDMAN_Mission_Level >= 20 && SNDMAN_Mission_Level < 30)) {
        driver1_1 = NuGHGRead(&pointer_to_scene_buffer, "GHG\\A\\MADOKA2.GHG");
        if (!driver1_1) {
            NuErrorProlog("code/driver.c", 114)("unable to load MADOKA ghg");
        }
        driver2_1 = NuGHGRead(&pointer_to_scene_buffer, "GHG\\A\\YAN2.GHG");
        if (!driver2_1) {
            NuErrorProlog("code/driver.c", 117)("unable to load YAN ghg");
        }
        // BUG: 13478216 is the size of the whole buffer, so that this lies behind its end
        anim_buffer_end.u8 = pointer_to_scene_buffer.u8 + 13478216;
        Driver_AnimData_1[MADOKA_LTURN].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadL14.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_LTURN].max_frames = 14.0f;
        Driver_AnimData_1[MADOKA_RTURN].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadR22.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_RTURN].max_frames = 14.0f;
        Driver_AnimData_1[MADOKA_ACCELERATE].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadAcc6.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_ACCELERATE].max_frames = 6.0f;
        Driver_AnimData_1[MADOKA_BRAKE].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadBra10.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_BRAKE].max_frames = 10.0f;
        Driver_AnimData_1[MADOKA_JOLT].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadJol14.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_JOLT].max_frames = 14.0f;
        Driver_AnimData_1[MADOKA_REVERSE].anim =
                NuAnimData2LoadBuff("GHG\\A\\MadREv8.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[MADOKA_REVERSE].max_frames = 8.0f;
        Driver_AnimData_1[YAN_LTURN].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanL9.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_LTURN].max_frames = 14.0f;
        Driver_AnimData_1[YAN_RTURN].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanR9.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_RTURN].max_frames = 14.0f;
        Driver_AnimData_1[YAN_ACCELERATE].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanAcc6.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_ACCELERATE].max_frames = 6.0f;
        Driver_AnimData_1[YAN_BRAKE].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanBra10.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_BRAKE].max_frames = 10.0f;
        Driver_AnimData_1[YAN_JOLT].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanJol14.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_JOLT].max_frames = 14.0f;
        Driver_AnimData_1[YAN_REVERSE].anim =
                NuAnimData2LoadBuff("GHG\\A\\YanRev8.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_1[YAN_REVERSE].max_frames = 8.0f;
        DRIVER_Reset();
        Player1_Driver1_Anim.anim_type = &Driver_AnimData_1[MADOKA_LTURN];

        Driver_Normal_1[BUGGY].pos.x = 0.0f;
        Driver_Normal_1[BUGGY].pos.y = -0.6f;
        Driver_Normal_1[BUGGY].pos.z = 0.4f;
        Driver_Normal_1[BUGGY].distance = 0.1f;
        Driver_Normal_1[BUGGY].scale = 1.2f;

        Driver_Normal_1[BUBBLE].pos.x = 0.0f;
        Driver_Normal_1[BUBBLE].pos.y = 0.1f;
        Driver_Normal_1[BUBBLE].pos.z = -1.0f;
        Driver_Normal_1[BUBBLE].distance = 0.5f;
        Driver_Normal_1[BUBBLE].scale = 1.15f;

        Driver_Normal_1[RED_SPORTS_CAR].pos.x = 0.0f;
        Driver_Normal_1[RED_SPORTS_CAR].pos.y = -1.2f;
        Driver_Normal_1[RED_SPORTS_CAR].pos.z = 0.6f;
        Driver_Normal_1[RED_SPORTS_CAR].distance = -0.2f;
        Driver_Normal_1[RED_SPORTS_CAR].scale = 1.15f;

        Driver_Normal_1[TIGER].pos.x = 0.0f;
        Driver_Normal_1[TIGER].pos.y = -1.2f;
        Driver_Normal_1[TIGER].pos.z = 0.6f;
        Driver_Normal_1[TIGER].distance = -0.2f;
        Driver_Normal_1[TIGER].scale = 1.15f;

        Driver_Normal_1[LOTUS].pos.x = 0.0f;
        Driver_Normal_1[LOTUS].pos.y = -1.4f;
        Driver_Normal_1[LOTUS].pos.z = 0.8f;
        Driver_Normal_1[LOTUS].distance = -0.1f;
        Driver_Normal_1[LOTUS].scale = 1.2f;

        Driver_Normal_1[GREY_FORD_BUGGY].pos.x = -0.1f;
        Driver_Normal_1[GREY_FORD_BUGGY].pos.y = -0.2f;
        Driver_Normal_1[GREY_FORD_BUGGY].pos.z = 0.6f;
        Driver_Normal_1[GREY_FORD_BUGGY].distance = -0.1f;
        Driver_Normal_1[GREY_FORD_BUGGY].scale = 1.2f;

        Driver_Normal_1[BLACK_TAXI].pos.x = 0.2f;
        Driver_Normal_1[BLACK_TAXI].pos.y = -0.1f;
        Driver_Normal_1[BLACK_TAXI].pos.z = -0.6f;
        Driver_Normal_1[BLACK_TAXI].distance = 0.2f;
        Driver_Normal_1[BLACK_TAXI].scale = 1.15f;

        Driver_Normal_1[MONSTER_TRUCK].pos.x = -0.3f;
        Driver_Normal_1[MONSTER_TRUCK].pos.y = 3.9f;
        Driver_Normal_1[MONSTER_TRUCK].pos.z = -2.8f;
        Driver_Normal_1[MONSTER_TRUCK].distance = -0.4f;
        Driver_Normal_1[MONSTER_TRUCK].scale = 1.0f;

        Driver_Normal_1[SUPER_LARGE_PICKUP_TRUCK].pos.x = -0.1f;
        Driver_Normal_1[SUPER_LARGE_PICKUP_TRUCK].pos.y = 5.0f;
        Driver_Normal_1[SUPER_LARGE_PICKUP_TRUCK].pos.z = -5.1f;
        Driver_Normal_1[SUPER_LARGE_PICKUP_TRUCK].distance = -0.7f;
        Driver_Normal_1[SUPER_LARGE_PICKUP_TRUCK].scale = 0.8f;

        Driver_Normal_1[ARMOURED_POLICE_CAR].pos.x = -0.1f;
        Driver_Normal_1[ARMOURED_POLICE_CAR].pos.y = 2.1f;
        Driver_Normal_1[ARMOURED_POLICE_CAR].pos.z = -11.1f;
        Driver_Normal_1[ARMOURED_POLICE_CAR].distance = -0.5f;
        Driver_Normal_1[ARMOURED_POLICE_CAR].scale = 1.15f;
    }

    if (player_count >= 2 || (SNDMAN_Mission_Level >= 10 && SNDMAN_Mission_Level < 20)
            || (SNDMAN_Mission_Level >= 30 && SNDMAN_Mission_Level < 40)) {
        driver1_2 = NuGHGRead(&pointer_to_scene_buffer, "GHG\\B\\HOU.GHG");
        if (!driver1_2) {
            NuErrorProlog("code/driver.c", 201)("unable to load MADOKA ghg");
        }
        driver2_2 = NuGHGRead(&pointer_to_scene_buffer, "GHG\\B\\CHAN.GHG");
        if (!driver2_2) {
            NuErrorProlog("code/driver.c", 204)("unable to load YAN ghg");
        }
        anim_buffer_end.u8 = pointer_to_scene_buffer.u8 + 13478216;
        Driver_AnimData_2[MADOKA_LTURN].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUL.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_LTURN].max_frames = 14.0f;
        Driver_AnimData_2[MADOKA_RTURN].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUR.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_RTURN].max_frames = 14.0f;
        Driver_AnimData_2[MADOKA_ACCELERATE].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUAcc.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_ACCELERATE].max_frames = 6.0f;
        Driver_AnimData_2[MADOKA_BRAKE].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUBra.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_BRAKE].max_frames = 10.0f;
        Driver_AnimData_2[MADOKA_JOLT].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUJolt.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_JOLT].max_frames = 14.0f;
        Driver_AnimData_2[MADOKA_REVERSE].anim =
                NuAnimData2LoadBuff("GHG\\B\\HOUREv.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[MADOKA_REVERSE].max_frames = 8.0f;
        Driver_AnimData_2[YAN_LTURN].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHAL.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_LTURN].max_frames = 14.0f;
        Driver_AnimData_2[YAN_RTURN].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHAR.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_RTURN].max_frames = 14.0f;
        Driver_AnimData_2[YAN_ACCELERATE].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHAAcc.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_ACCELERATE].max_frames = 6.0f;
        Driver_AnimData_2[YAN_BRAKE].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHABra.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_BRAKE].max_frames = 10.0f;
        Driver_AnimData_2[YAN_JOLT].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHAJolt.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_JOLT].max_frames = 14.0f;
        Driver_AnimData_2[YAN_REVERSE].anim =
                NuAnimData2LoadBuff("GHG\\B\\CHARev.ani", &pointer_to_scene_buffer, &anim_buffer_end);
        Driver_AnimData_2[YAN_REVERSE].max_frames = 8.0f;
        DRIVER_Reset();
        Player2_Driver1_Anim.anim_type = &Driver_AnimData_2[MADOKA_LTURN];

        Driver_Cheat_2[BUGGY].pos.x = -0.1f;
        Driver_Cheat_2[BUGGY].pos.y = 1.3f;
        Driver_Cheat_2[BUGGY].pos.z = -4.5f;
        Driver_Cheat_2[BUGGY].distance = 0.5f;
        Driver_Cheat_2[BUGGY].scale = 1.94f;

        Driver_Normal_2[BUGGY].pos.x = 0.1f;
        Driver_Normal_2[BUGGY].pos.y = 0.6f;
        Driver_Normal_2[BUGGY].pos.z = -0.1f;
        Driver_Normal_2[BUGGY].distance = 0.2f;
        Driver_Normal_2[BUGGY].scale = 1.0f;

        Driver_Normal_2[LOTUS].pos.x = 0.1f;
        Driver_Normal_2[LOTUS].pos.y = -1.0f;
        Driver_Normal_2[LOTUS].pos.z = 0.75f;
        Driver_Normal_2[LOTUS].distance = 0.5f;
        Driver_Normal_2[LOTUS].scale = 0.95f;

        Driver_Normal_2[RED_SPORTS_CAR].pos.x = 0.2f;
        Driver_Normal_2[RED_SPORTS_CAR].pos.y = -0.6f;
        Driver_Normal_2[RED_SPORTS_CAR].pos.z = 1.0f;
        Driver_Normal_2[RED_SPORTS_CAR].distance = 0.5f;
        Driver_Normal_2[RED_SPORTS_CAR].scale = 0.95f;

        Driver_Normal_2[TIGER].pos.x = 0.2f;
        Driver_Normal_2[TIGER].pos.y = -0.6f;
        Driver_Normal_2[TIGER].pos.z = 1.0f;
        Driver_Normal_2[TIGER].distance = 0.5f;
        Driver_Normal_2[TIGER].scale = 0.95f;

        Driver_Normal_2[GREY_FORD_BUGGY].pos.x = -0.0f;
        Driver_Normal_2[GREY_FORD_BUGGY].pos.y = 0.3f;
        Driver_Normal_2[GREY_FORD_BUGGY].pos.z = 0.3f;
        Driver_Normal_2[GREY_FORD_BUGGY].distance = 0.5f;
        Driver_Normal_2[GREY_FORD_BUGGY].scale = 1.0f;

        Driver_Normal_2[BLACK_TAXI].pos.x = 0.1f;
        Driver_Normal_2[BLACK_TAXI].pos.y = 0.7f;
        Driver_Normal_2[BLACK_TAXI].pos.z = -0.5f;
        Driver_Normal_2[BLACK_TAXI].distance = -0.1f;
        Driver_Normal_2[BLACK_TAXI].scale = 0.95f;

        Driver_Normal_2[SUPER_LARGE_PICKUP_TRUCK].pos.x = -0.2f;
        Driver_Normal_2[SUPER_LARGE_PICKUP_TRUCK].pos.y = 5.0f;
        Driver_Normal_2[SUPER_LARGE_PICKUP_TRUCK].pos.z = -5.2f;
        Driver_Normal_2[SUPER_LARGE_PICKUP_TRUCK].distance = 0.56f;
        Driver_Normal_2[SUPER_LARGE_PICKUP_TRUCK].scale = 0.75f;

        Driver_Normal_2[MONSTER_TRUCK].pos.x = -0.2f;
        Driver_Normal_2[MONSTER_TRUCK].pos.y = 4.19f;
        Driver_Normal_2[MONSTER_TRUCK].pos.z = -3.0f;
        Driver_Normal_2[MONSTER_TRUCK].distance = 0.7f;
        Driver_Normal_2[MONSTER_TRUCK].scale = 0.9f;

        Driver_Normal_2[ARMOURED_POLICE_CAR].pos.x = -0.2f;
        Driver_Normal_2[ARMOURED_POLICE_CAR].pos.y = 2.2f;
        Driver_Normal_2[ARMOURED_POLICE_CAR].pos.z = -11.0f;
        Driver_Normal_2[ARMOURED_POLICE_CAR].distance = 1.0f;
        Driver_Normal_2[ARMOURED_POLICE_CAR].scale = 1.0f;

        Driver_Normal_2[BUBBLE].pos.x = 0.2f;
        Driver_Normal_2[BUBBLE].pos.y = 0.7f;
        Driver_Normal_2[BUBBLE].pos.z = -1.3f;
        Driver_Normal_2[BUBBLE].distance = -0.3f;
        Driver_Normal_2[BUBBLE].scale = 0.95f;
    }
}

/*
================
DRIVER_Release

Frees the figures that DRIVER_Load has loaded.
================
*/
void DRIVER_Release(void)
{
    int i;

    if (driver1_1) {
        NuHGobjDestroy(driver1_1);
        NuHGobjDestroy(driver2_1);
        // BUG: there are 12 animations; the last one, YAN_REVERSE, stays. The same below
        for (i = 0; i < 11; i++) {
            Driver_AnimData_1[i].anim = NULL;
        }
        driver1_1 = NULL;
        driver2_1 = NULL;
    }

    if (driver1_2) {
        NuHGobjDestroy(driver1_2);
        NuHGobjDestroy(driver2_2);
        for (i = 0; i < 11; i++) {
            Driver_AnimData_2[i].anim = NULL;
        }
        driver1_2 = NULL;
        driver2_2 = NULL;
    }
}

NUVEC DRIVER_Group = { 0.0f };
float DRIVER_Distance = 0.0f;
NUVEC DRIVER_scale = { 1.2f, 1.2f, 1.2f };

/*
================
DRIVER_Draw

Draws both figures in a player's car, at the place that DRIVER_Load has noted for the car; a car with a scale
of 0 shows nobody. Unless the game is paused, their animation follows what the car does. A new one starts only
after the old one has run back to its beginning; a crash cuts the old one short.
================
*/
void DRIVER_Draw(VEHICLE_TYPE *ptr_to_vehicle, NUMTX *temp_mtx)
{
    short layerlist[] = { 0 };
    NUMTX driver1_mtx;
    NUMTX driver2_mtx;
    NUVEC driver1_vec;
    NUVEC driver2_vec;
    NUMTX mtx[256];
    short we_are_steering;
    short display_drivers;
    float temp_unit;
    float temp_max_frame;
    int a;
    int b;

    temp_max_frame = 0.0f;

    if (player_count >= 2) {
        if (ptr_to_vehicle == &vehicle[0]) {
            Driver1_Anim = &Player1_Driver1_Anim;
            Driver2_Anim = &Player1_Driver2_Anim;
            Driver_AnimData = Driver_AnimData_1;
            old_we_are_steering = &Player1_Driver1_Anim.old_we_are_steering;
            driver1 = driver1_1;
            driver2 = driver2_1;
            Driver_Cheat = Driver_Cheat_1;
            Driver_Normal = Driver_Normal_1;
        } else {
            Driver1_Anim = &Player2_Driver1_Anim;
            Driver2_Anim = &Player2_Driver2_Anim;
            Driver_AnimData = Driver_AnimData_2;
            old_we_are_steering = &Player2_Driver1_Anim.old_we_are_steering;
            driver1 = driver1_2;
            driver2 = driver2_2;
            Driver_Cheat = Driver_Cheat_2;
            Driver_Normal = Driver_Normal_2;
        }
    } else if (SNDMAN_Mission_Level < 10 || (SNDMAN_Mission_Level >= 20 && SNDMAN_Mission_Level < 30)) {
        Driver1_Anim = &Player1_Driver1_Anim;
        Driver2_Anim = &Player1_Driver2_Anim;
        Driver_AnimData = Driver_AnimData_1;
        old_we_are_steering = &Player1_Driver1_Anim.old_we_are_steering;
        driver1 = driver1_1;
        driver2 = driver2_1;
        Driver_Cheat = Driver_Cheat_1;
        Driver_Normal = Driver_Normal_1;
    } else {
        Driver1_Anim = &Player2_Driver1_Anim;
        Driver2_Anim = &Player2_Driver2_Anim;
        Driver_AnimData = Driver_AnimData_2;
        old_we_are_steering = &Player2_Driver1_Anim.old_we_are_steering;
        driver1 = driver1_2;
        driver2 = driver2_2;
        Driver_Cheat = Driver_Cheat_2;
        Driver_Normal = Driver_Normal_2;
    }

    // (a - b) / sizeof(CAR_TEMPLATE_TYPE) is the number of the car's template
    a = (int) ptr_to_vehicle->ctemplate;
    b = (int) car_template;
    if (DRIVER_Cheat == 0) {
        DRIVER_Group = Driver_Normal[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].pos;
        DRIVER_Distance = Driver_Normal[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].distance;
        DRIVER_scale.x = DRIVER_scale.y = DRIVER_scale.z = Driver_Normal[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].scale;
    } else {
        DRIVER_Group = Driver_Cheat[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].pos;
        DRIVER_Distance = Driver_Cheat[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].distance;
        DRIVER_scale.x = DRIVER_scale.y = DRIVER_scale.z = Driver_Cheat[(a - b) / sizeof(CAR_TEMPLATE_TYPE)].scale;
    }

    if (DRIVER_scale.x != 0.0f) {
        display_drivers = 1;
    } else {
        display_drivers = 0;
    }
    if (display_drivers) {
        driver2_mtx = *temp_mtx;
        driver1_mtx = driver2_mtx;
        driver2_vec = DRIVER_Group;
        driver1_vec = driver2_vec;
        driver1_vec.x += DRIVER_Distance;
        driver2_vec.x -= DRIVER_Distance;
        NuMtxPreTranslate(&driver1_mtx, &driver1_vec);
        NuMtxPreTranslate(&driver2_mtx, &driver2_vec);
        NuMtxPreScale(&driver1_mtx, &DRIVER_scale);
        NuMtxPreScale(&driver2_mtx, &DRIVER_scale);

        if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
            if (*old_we_are_steering == JOLT && Driver1_Anim->current_frame < Driver1_Anim->anim_type->max_frames) {
                we_are_steering = JOLT;
            } else if (*old_we_are_steering == JOLT
                    && Driver1_Anim->current_frame >= Driver1_Anim->anim_type->max_frames) {
                we_are_steering = DRIVER_CENTRE;
                *old_we_are_steering = DRIVER_CENTRE;
                Driver1_Anim->current_frame = 0.0f;
                Driver1_Anim->anim_type = NULL;
            } else if (Wreckless_Sound.Car.Fire_And_Forget.play_car_crash
                    || Wreckless_Sound.Car.Fire_And_Forget.play_car_bash) {
                we_are_steering = JOLT;
                *old_we_are_steering = JOLT;
                Driver1_Anim->current_frame = 0.0f;
            }
            // BUG: this replaces JOLT in every case, so that the figures never play the jolt
            if (ptr_to_vehicle->car_is_braking) {
                we_are_steering = BRAKE;
            } else if (ptr_to_vehicle->car_thrust < 0.0f) {
                we_are_steering = REVERSE;
            } else if (ptr_to_vehicle->steering_amount < -1000.0f) {
                temp_unit = -8000.0f / Driver_AnimData[MADOKA_LTURN].max_frames;
                temp_max_frame = ptr_to_vehicle->steering_amount / temp_unit;
                we_are_steering = LEFT;
            } else if (ptr_to_vehicle->steering_amount > 1000.0f) {
                temp_unit = 8000.0f / Driver_AnimData[MADOKA_RTURN].max_frames;
                temp_max_frame = ptr_to_vehicle->steering_amount / temp_unit;
                we_are_steering = RIGHT;
            } else if (ptr_to_vehicle->car_thrust > 0.0f) {
                we_are_steering = ACCELERATE;
            } else {
                we_are_steering = DRIVER_CENTRE;
            }
            if (we_are_steering == *old_we_are_steering && Driver1_Anim->anim_type) {
                if (temp_max_frame != 0.0f) {
                    if (Driver1_Anim->current_frame < temp_max_frame) {
                        if (we_are_steering == REVERSE) {
                            Driver1_Anim->current_frame = MIN(Driver1_Anim->current_frame + 0.2f, temp_max_frame);
                        } else if (we_are_steering <= RIGHT) {
                            Driver1_Anim->current_frame = MIN(Driver1_Anim->current_frame + 0.6f, temp_max_frame);
                        } else {
                            Driver1_Anim->current_frame = MIN(Driver1_Anim->current_frame + 0.4f, temp_max_frame);
                        }
                    }
                } else if (Driver1_Anim->current_frame < Driver1_Anim->anim_type->max_frames) {
                    if (we_are_steering == REVERSE) {
                        Driver1_Anim->current_frame =
                                MIN(Driver1_Anim->current_frame + 0.2f, Driver1_Anim->anim_type->max_frames);
                    } else if (we_are_steering <= RIGHT) {
                        Driver1_Anim->current_frame =
                                MIN(Driver1_Anim->current_frame + 0.6f, Driver1_Anim->anim_type->max_frames);
                    } else {
                        Driver1_Anim->current_frame =
                                MIN(Driver1_Anim->current_frame + 0.4f, Driver1_Anim->anim_type->max_frames);
                    }
                }
            }
            if (Driver1_Anim->current_frame <= 0.0f) {
                *old_we_are_steering = we_are_steering;
                switch (we_are_steering) {
                case LEFT:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_LTURN];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_LTURN];
                    break;
                case RIGHT:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_RTURN];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_RTURN];
                    break;
                case JOLT:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_JOLT];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_JOLT];
                    break;
                case REVERSE:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_REVERSE];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_REVERSE];
                    break;
                case ACCELERATE:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_ACCELERATE];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_ACCELERATE];
                    break;
                case BRAKE:
                    Driver1_Anim->anim_type = &Driver_AnimData[MADOKA_BRAKE];
                    Driver2_Anim->anim_type = &Driver_AnimData[YAN_BRAKE];
                    break;
                case DRIVER_CENTRE:
                    Driver1_Anim->anim_type = NULL;
                    Driver1_Anim->current_frame = 0.0f;
                    Driver2_Anim->anim_type = NULL;
                    Driver2_Anim->current_frame = 0.0f;
                    break;
                }
            }

            if (we_are_steering != *old_we_are_steering && Driver1_Anim->current_frame > 0.0f) {
                if (we_are_steering == REVERSE) {
                    // BUG: the step is 0.2, but the test takes 2.0, so that the last two frames are left out
                    Driver1_Anim->current_frame = Driver1_Anim->current_frame - 2.0f >= 0.0f
                            ? Driver1_Anim->current_frame - 0.2f : 0.0f;
                } else if (we_are_steering <= RIGHT) {
                    Driver1_Anim->current_frame = MAX(Driver1_Anim->current_frame - 0.8f, 0.0f);
                } else {
                    Driver1_Anim->current_frame = MAX(Driver1_Anim->current_frame - 0.4f, 0.0f);
                }
            }
            if (we_are_steering == *old_we_are_steering && temp_max_frame != 0.0f
                    && Driver1_Anim->current_frame > temp_max_frame) {
                if (we_are_steering == REVERSE) {
                    // BUG: as above
                    Driver1_Anim->current_frame = Driver1_Anim->current_frame - 2.0f >= temp_max_frame
                            ? Driver1_Anim->current_frame - 0.2f : temp_max_frame;
                } else if (we_are_steering <= RIGHT) {
                    Driver1_Anim->current_frame = MAX(Driver1_Anim->current_frame - 0.8f, temp_max_frame);
                } else {
                    Driver1_Anim->current_frame = MAX(Driver1_Anim->current_frame - 0.4f, temp_max_frame);
                }
            }
        }
        if (!Driver1_Anim->anim_type) {
            NuHGobjRndr(driver1, &driver1_mtx, 1, layerlist);
        } else {
            NuHGobjEvalAnim2(driver1, Driver1_Anim->anim_type->anim, Driver1_Anim->current_frame, 0, NULL, mtx);
            NuHGobjRndrMtx(driver1, &driver1_mtx, 1, layerlist, mtx);
        }

        if (!Driver2_Anim->anim_type) {
            NuHGobjRndr(driver2, &driver2_mtx, 1, layerlist);
        } else {
            NuHGobjEvalAnim2(driver2, Driver2_Anim->anim_type->anim, Driver1_Anim->current_frame, 0, NULL, mtx);
            NuHGobjRndrMtx(driver2, &driver2_mtx, 1, layerlist, mtx);
        }
    }
}

/*
================
DRIVER_Debug

Moves and scales the figures with the direction buttons of the first controller. With R1 held they move in x and
z, with R2 in y and apart from each other; with neither, up and down change their size. Nothing calls it, and
DRIVER_Draw would set the three variables again. guess: it served to find the values in DRIVER_Load.
================
*/
void DRIVER_Debug(void)
{
    if ((pad0->paddata & SCE_PADR1) && (pad0->paddata_db & SCE_PADLup)) {
        DRIVER_Group.z -= 0.1;
    }
    if ((pad0->paddata & SCE_PADR1) && (pad0->paddata_db & SCE_PADLdown)) {
        DRIVER_Group.z += 0.1;
    }
    if ((pad0->paddata & SCE_PADR1) && (pad0->paddata_db & SCE_PADLleft)) {
        DRIVER_Group.x -= 0.1;
    }
    if ((pad0->paddata & SCE_PADR1) && (pad0->paddata_db & SCE_PADLright)) {
        DRIVER_Group.x += 0.1;
    }
    if ((pad0->paddata & SCE_PADR2) && (pad0->paddata_db & SCE_PADLup)) {
        DRIVER_Group.y += 0.1;
    }
    if ((pad0->paddata & SCE_PADR2) && (pad0->paddata_db & SCE_PADLdown)) {
        DRIVER_Group.y -= 0.1;
    }

    if ((pad0->paddata & SCE_PADR2) && (pad0->paddata_db & SCE_PADLleft)) {
        DRIVER_Distance += 0.1;
    }
    if ((pad0->paddata & SCE_PADR2) && (pad0->paddata_db & SCE_PADLright)) {
        DRIVER_Distance -= 0.1;
    }
    if ((pad0->paddata_db & SCE_PADLup) && !(pad0->paddata & SCE_PADR1) && !(pad0->paddata & SCE_PADR2)) {
        DRIVER_scale.x += 0.05f;
        DRIVER_scale.y += 0.05f;
        DRIVER_scale.z += 0.05f;
    }
    if ((pad0->paddata_db & SCE_PADLdown) && !(pad0->paddata & SCE_PADR1) && !(pad0->paddata & SCE_PADR2)) {
        DRIVER_scale.x -= 0.05f;
        DRIVER_scale.y -= 0.05f;
        DRIVER_scale.z -= 0.05f;
    }
}
