// front2.c -- the tables behind the menus: the missions of both stories, the cheats, the options and the cars.
// The game changes them while it is played, and the saved game holds a copy

#include "common.h"

// The missions of the first story and of the second, ten rows each with an easy, a hard and a bonus mission. In order:
// the points reached (0 not completed yet, -1 locked); a car and a cheat, -1 in all of them; the row of the name in the
// picture ALL_TEXT, or for a bonus mission in BONUS_MISSION_NAMES, whose rows have another order than the missions; the
// texts on how to unlock the mission, on the mission, and on its second task; the script; traffic; city; the number for
// SNDMAN_Mission_Level; the time of day; the number for current_level
FE_MISSION_SQUARE ams[10][3] = {
    {
        { 0, -1, -1, DESTROY_YAKUZA_CARS, TEXT_COMPLETE_PREV_MISSION, TEXT_A1_DESC, TEXT_SUBMISSION_A1EASY,
                "scrcomp\\lev1a", LIGHT_TRAFFIC, CITY_A2G, 0, DAY_TIME, MISSION_A1_EASY },
        { 0, -1, -1, DESTROY_YAKUZA_CARS, TEXT_COMPLETE_PREV_MISSION, TEXT_A1_DESC, TEXT_SUBMISSION_A1HARD,
                "scrcomp\\lev1a", HEAVY_TRAFFIC, CITY_A2G, 0, DAY_TIME, MISSION_A1_HARD },
        { -1, -1, -1, MISSION_C1_TEXT, TEXT_COMPLETE_A1_HARD_MISSION, TEXT_C1_DESC, TEXT_SUBMISSION_A1BONUS,
                "scrcomp\\lev1c", HEAVY_TRAFFIC, CITY_I2L, 20, DAY_TIME, MISSION_A1_BONUS }
    },
    {
        { -1, -1, -1, DESTROY_DIMSUM_STANDS, TEXT_COMPLETE_A1_EITHER_MISSION, TEXT_A2_DESC, TEXT_SUBMISSION_A2EASY,
                "scrcomp\\lev2a", LIGHT_TRAFFIC, CITY_I2L, 1, NIGHT_TIME, MISSION_A2_EASY },
        { -1, -1, -1, DESTROY_DIMSUM_STANDS, TEXT_COMPLETE_A1_EITHER_MISSION, TEXT_A2_DESC, TEXT_SUBMISSION_A2HARD,
                "scrcomp\\lev2a", HEAVY_TRAFFIC, CITY_I2L, 1, NIGHT_TIME, MISSION_A2_HARD },
        { -1, -1, -1, MISSION_C5_TEXT, TEXT_COMPLETE_A2_HARD_MISSION, TEXT_C2_DESC, TEXT_SUBMISSION_A2BONUS,
                "scrcomp\\lev2c", HEAVY_TRAFFIC, CITY_A2G, 21, DAY_TIME, MISSION_A2_BONUS }
    },
    {
        { -1, -1, -1, CLEAR_WAY_FOR_BUS, TEXT_COMPLETE_A2_EITHER_MISSION, TEXT_A3_DESC, TEXT_SUBMISSION_A3EASY,
                "scrcomp\\lev3a", LIGHT_TRAFFIC, CITY_A2G, 2, DAY_TIME, MISSION_A3_EASY },
        { -1, -1, -1, CLEAR_WAY_FOR_BUS, TEXT_COMPLETE_A2_EITHER_MISSION, TEXT_A3_DESC, TEXT_SUBMISSION_A3HARD,
                "scrcomp\\lev3a", HEAVY_TRAFFIC, CITY_A2G, 2, DAY_TIME, MISSION_A3_HARD },
        { -1, -1, -1, MISSION_C7_TEXT, TEXT_COMPLETE_A3_HARD_MISSION, TEXT_C3_DESC, TEXT_SUBMISSION_A3BONUS,
                "scrcomp\\lev3c", HEAVY_TRAFFIC, CITY_I2L, 22, DAY_TIME, MISSION_A3_BONUS }
    },
    {
        { -1, -1, -1, DESTROY_RIVAL_CAR, TEXT_COMPLETE_A3_EITHER_MISSION, TEXT_A4_DESC, TEXT_SUBMISSION_A4EASY,
                "scrcomp\\lev4a", LIGHT_TRAFFIC, CITY_I2L, 3, DAY_TIME, MISSION_A4_EASY },
        { -1, -1, -1, DESTROY_RIVAL_CAR, TEXT_COMPLETE_A3_EITHER_MISSION, TEXT_A4_DESC, TEXT_SUBMISSION_A4HARD,
                "scrcomp\\lev4a", HEAVY_TRAFFIC, CITY_I2L, 3, DAY_TIME, MISSION_A4_HARD },
        { -1, -1, -1, MISSION_C3_TEXT, TEXT_COMPLETE_A4_HARD_MISSION, TEXT_C4_DESC, TEXT_SUBMISSION_A4BONUS,
                "scrcomp\\lev4c", HEAVY_TRAFFIC, CITY_O2O, 23, NIGHT_TIME, MISSION_A4_BONUS }
    },
    {
        { -1, -1, -1, BLOOD_PACK_TRANSFER, TEXT_COMPLETE_A4_EITHER_MISSION, TEXT_A5_DESC, TEXT_SUBMISSION_A5EASY,
                "scrcomp\\lev5a", LIGHT_TRAFFIC, CITY_R2U, 4, TWILIGHT, MISSION_A5_EASY },
        { -1, -1, -1, BLOOD_PACK_TRANSFER, TEXT_COMPLETE_A4_EITHER_MISSION, TEXT_A5_DESC, TEXT_SUBMISSION_A5HARD,
                "scrcomp\\lev5a", HEAVY_TRAFFIC, CITY_R2U, 4, TWILIGHT, MISSION_A5_HARD },
        { -1, -1, -1, MISSION_D7_TEXT, TEXT_COMPLETE_A5_HARD_MISSION, TEXT_C5_DESC, TEXT_SUBMISSION_A5BONUS,
                "scrcomp\\lev5c", HEAVY_TRAFFIC, CITY_R2U, 24, TWILIGHT, MISSION_A5_BONUS }
    },
    {
        { -1, -1, -1, RESCUE_POLICE_CHIEF, TEXT_COMPLETE_A5_EITHER_MISSION, TEXT_A6_DESC, TEXT_SUBMISSION_A6EASY,
                "scrcomp\\lev6a", LIGHT_TRAFFIC, CITY_N2N, 5, NIGHT_TIME, MISSION_A6_EASY },
        { -1, -1, -1, RESCUE_POLICE_CHIEF, TEXT_COMPLETE_A5_EITHER_MISSION, TEXT_A6_DESC, TEXT_SUBMISSION_A6HARD,
                "scrcomp\\lev6a", HEAVY_TRAFFIC, CITY_N2N, 5, NIGHT_TIME, MISSION_A6_HARD },
        { -1, -1, -1, MISSION_D8_TEXT, TEXT_COMPLETE_A6_HARD_MISSION, TEXT_C6_DESC, TEXT_SUBMISSION_A6BONUS,
                "scrcomp\\lev6c", HEAVY_TRAFFIC, CITY_M2U, 25, TWILIGHT, MISSION_A6_BONUS }
    },
    {
        { -1, -1, -1, GET_MONEY_PLATES, TEXT_COMPLETE_A6_EITHER_MISSION, TEXT_A7_DESC, TEXT_SUBMISSION_A7EASY,
                "scrcomp\\lev7a", LIGHT_TRAFFIC, CITY_I2L, 6, DAY_TIME, MISSION_A7_EASY },
        { -1, -1, -1, GET_MONEY_PLATES, TEXT_COMPLETE_A6_EITHER_MISSION, TEXT_A7_DESC, TEXT_SUBMISSION_A7HARD,
                "scrcomp\\lev7a", HEAVY_TRAFFIC, CITY_I2L, 6, DAY_TIME, MISSION_A7_HARD },
        { -1, -1, -1, MISSION_D3_TEXT, TEXT_COMPLETE_A7_HARD_MISSION, TEXT_C7_DESC, TEXT_SUBMISSION_A7BONUS,
                "scrcomp\\lev7c", HEAVY_TRAFFIC, CITY_A2G, 26, DAY_TIME, MISSION_A7_BONUS }
    },
    {
        { -1, -1, -1, RESCUE_PROFFESSOR, TEXT_COMPLETE_A7_EITHER_MISSION, TEXT_A8_DESC, TEXT_SUBMISSION_A8EASY,
                "scrcomp\\lev8a", LIGHT_TRAFFIC, CITY_A2G, 7, DAY_TIME, MISSION_A8_EASY },
        { -1, -1, -1, RESCUE_PROFFESSOR, TEXT_COMPLETE_A7_EITHER_MISSION, TEXT_A8_DESC, TEXT_SUBMISSION_A8HARD,
                "scrcomp\\lev8a", HEAVY_TRAFFIC, CITY_A2G, 7, DAY_TIME, MISSION_A8_HARD },
        { -1, -1, -1, MISSION_C4_TEXT, TEXT_COMPLETE_A8_HARD_MISSION, TEXT_C8_DESC, TEXT_SUBMISSION_A8BONUS,
                "scrcomp\\lev8c", HEAVY_TRAFFIC, CITY_A2G, 27, DAY_TIME, MISSION_A8_BONUS }
    },
    {
        { -1, -1, -1, CONVENTION_CENTRE, TEXT_COMPLETE_A8_EITHER_MISSION, TEXT_A9_DESC, TEXT_SUBMISSION_A9EASY,
                "scrcomp\\lev9a", LIGHT_TRAFFIC, CITY_A2G, 8, DAY_TIME, MISSION_A9_EASY },
        { -1, -1, -1, CONVENTION_CENTRE, TEXT_COMPLETE_A8_EITHER_MISSION, TEXT_A9_DESC, TEXT_SUBMISSION_A9HARD,
                "scrcomp\\lev9a", HEAVY_TRAFFIC, CITY_A2G, 8, DAY_TIME, MISSION_A9_HARD },
        { -1, -1, -1, MISSION_D4_TEXT, TEXT_COMPLETE_A9_HARD_MISSION, TEXT_C9_DESC, TEXT_SUBMISSION_A9BONUS,
                "scrcomp\\lev9c", HEAVY_TRAFFIC, CITY_I2L, 28, NIGHT_TIME, MISSION_A9_BONUS }
    },
    {
        { -1, -1, -1, TAKE_DOWN_TIGER_TAKAGI, TEXT_COMPLETE_A9_EITHER_MISSION, TEXT_A10_DESC, TEXT_SUBMISSION_A10EASY,
                "scrcomp\\lev10a", LIGHT_TRAFFIC, CITY_P2P, 9, NIGHT_TIME, MISSION_A10_EASY },
        { -1, -1, -1, TAKE_DOWN_TIGER_TAKAGI, TEXT_COMPLETE_A9_EITHER_MISSION, TEXT_A10_DESC, TEXT_SUBMISSION_A10HARD,
                "scrcomp\\lev10a", HEAVY_TRAFFIC, CITY_P2P, 9, NIGHT_TIME, MISSION_A10_HARD },
        { -1, -1, -1, MISSION_C6_TEXT, TEXT_COMPLETE_A10_HARD_MISSION, TEXT_C10_DESC, TEXT_SUBMISSION_A10BONUS,
                "scrcomp\\lev10c", HEAVY_TRAFFIC, CITY_A2G, 29, DAY_TIME, MISSION_A10_BONUS }
    }
};
FE_MISSION_SQUARE bms[10][3] = {
    {
        { 0, -1, -1, DESTROY_ARMOURED_CAR, TEXT_COMPLETE_PREV_MISSION, TEXT_B1_DESC, TEXT_SUBMISSION_B1EASY,
                "scrcomp\\lev1b", LIGHT_TRAFFIC, CITY_M2U, 10, TWILIGHT, MISSION_B1_EASY },
        { 0, -1, -1, DESTROY_ARMOURED_CAR, TEXT_COMPLETE_PREV_MISSION, TEXT_B1_DESC, TEXT_SUBMISSION_B1HARD,
                "scrcomp\\lev1b", HEAVY_TRAFFIC, CITY_M2U, 10, TWILIGHT, MISSION_B1_HARD },
        { -1, -1, -1, MISSION_D1_TEXT, TEXT_COMPLETE_B1_HARD_MISSION, TEXT_D1_DESC, TEXT_SUBMISSION_B1BONUS,
                "scrcomp\\lev1d", HEAVY_TRAFFIC, CITY_A2G, 30, DAY_TIME, MISSION_B1_BONUS }
    },
    {
        { -1, -1, -1, YAKUZA_RACE, TEXT_COMPLETE_B1_EITHER_MISSION, TEXT_B2_DESC, TEXT_SUBMISSION_B2EASY,
                "scrcomp\\lev2b", NO_TRAFFIC, CITY_I2L, 11, NIGHT_TIME, MISSION_B2_EASY },
        { -1, -1, -1, YAKUZA_RACE, TEXT_COMPLETE_B1_EITHER_MISSION, TEXT_B2_DESC, TEXT_SUBMISSION_B2HARD,
                "scrcomp\\lev2b", NO_TRAFFIC, CITY_I2L, 11, NIGHT_TIME, MISSION_B2_HARD },
        { -1, -1, -1, MISSION_D10_TEXT, TEXT_COMPLETE_B2_HARD_MISSION, TEXT_D2_DESC, TEXT_SUBMISSION_B2BONUS,
                "scrcomp\\lev2d", HEAVY_TRAFFIC, CITY_I2L, 31, DAY_TIME, MISSION_B2_BONUS }
    },
    {
        { -1, -1, -1, RECOVER_PLUTONIUM, TEXT_COMPLETE_B2_EITHER_MISSION, TEXT_B3_DESC, TEXT_SUBMISSION_B3EASY,
                "scrcomp\\lev3b", LIGHT_TRAFFIC, CITY_A2G, 12, DAY_TIME, MISSION_B3_EASY },
        { -1, -1, -1, RECOVER_PLUTONIUM, TEXT_COMPLETE_B2_EITHER_MISSION, TEXT_B3_DESC, TEXT_SUBMISSION_B3HARD,
                "scrcomp\\lev3b", HEAVY_TRAFFIC, CITY_A2G, 12, DAY_TIME, MISSION_B3_HARD },
        { -1, -1, -1, MISSION_C10_TEXT, TEXT_COMPLETE_B3_HARD_MISSION, TEXT_D3_DESC, TEXT_SUBMISSION_B3BONUS,
                "scrcomp\\lev3d", HEAVY_TRAFFIC, CITY_I2L, 32, NIGHT_TIME, MISSION_B3_BONUS }
    },
    {
        { -1, -1, -1, GET_MONEY_PLATES_2, TEXT_COMPLETE_B3_EITHER_MISSION, TEXT_B4_DESC, TEXT_SUBMISSION_B4EASY,
                "scrcomp\\lev4b", LIGHT_TRAFFIC, CITY_I2L, 13, DAY_TIME, MISSION_B4_EASY },
        { -1, -1, -1, GET_MONEY_PLATES_2, TEXT_COMPLETE_B3_EITHER_MISSION, TEXT_B4_DESC, TEXT_SUBMISSION_B4HARD,
                "scrcomp\\lev4b", HEAVY_TRAFFIC, CITY_I2L, 13, DAY_TIME, MISSION_B4_HARD },
        { -1, -1, -1, MISSION_D9_TEXT, TEXT_COMPLETE_B4_HARD_MISSION, TEXT_D4_DESC, TEXT_SUBMISSION_B4BONUS,
                "scrcomp\\lev4d", HEAVY_TRAFFIC, CITY_A2G, 33, DAY_TIME, MISSION_B4_BONUS }
    },
    {
        { -1, -1, -1, PHOTO_TIGER_TAKAGI, TEXT_COMPLETE_B4_EITHER_MISSION, TEXT_B5_DESC, TEXT_SUBMISSION_B5EASY,
                "scrcomp\\lev5b", LIGHT_TRAFFIC, CITY_S2S, 14, NIGHT_TIME, MISSION_B5_EASY },
        { -1, -1, -1, PHOTO_TIGER_TAKAGI, TEXT_COMPLETE_B4_EITHER_MISSION, TEXT_B5_DESC, TEXT_SUBMISSION_B5HARD,
                "scrcomp\\lev5b", HEAVY_TRAFFIC, CITY_S2S, 14, NIGHT_TIME, MISSION_B5_HARD },
        { -1, -1, -1, MISSION_D6_TEXT, TEXT_COMPLETE_B5_HARD_MISSION, TEXT_D5_DESC, TEXT_SUBMISSION_B5BONUS,
                "scrcomp\\lev5d", HEAVY_TRAFFIC, CITY_M2U, 34, TWILIGHT, MISSION_B5_BONUS }
    },
    {
        { -1, -1, -1, GET_JADE_CANE, TEXT_COMPLETE_B5_EITHER_MISSION, TEXT_B6_DESC, TEXT_SUBMISSION_B6EASY,
                "scrcomp\\lev6b", LIGHT_TRAFFIC, CITY_N2N, 15, NIGHT_TIME, MISSION_B6_EASY },
        { -1, -1, -1, GET_JADE_CANE, TEXT_COMPLETE_B5_EITHER_MISSION, TEXT_B6_DESC, TEXT_SUBMISSION_B6HARD,
                "scrcomp\\lev6b", HEAVY_TRAFFIC, CITY_N2N, 15, NIGHT_TIME, MISSION_B6_HARD },
        { -1, -1, -1, MISSION_D5_TEXT, TEXT_COMPLETE_B6_HARD_MISSION, TEXT_D6_DESC, TEXT_SUBMISSION_B6BONUS,
                "scrcomp\\lev6d", HEAVY_TRAFFIC, CITY_I2L, 35, DAY_TIME, MISSION_B6_BONUS }
    },
    {
        { -1, -1, -1, FIND_MICROFILM, TEXT_COMPLETE_B6_EITHER_MISSION, TEXT_B7_DESC, TEXT_SUBMISSION_B7EASY,
                "scrcomp\\lev7b", LIGHT_TRAFFIC, CITY_I2L, 16, DAY_TIME, MISSION_B7_EASY },
        { -1, -1, -1, FIND_MICROFILM, TEXT_COMPLETE_B6_EITHER_MISSION, TEXT_B7_DESC, TEXT_SUBMISSION_B7HARD,
                "scrcomp\\lev7b", HEAVY_TRAFFIC, CITY_I2L, 16, DAY_TIME, MISSION_B7_HARD },
        { -1, -1, -1, MISSION_C9_TEXT, TEXT_COMPLETE_B7_HARD_MISSION, TEXT_D7_DESC, TEXT_SUBMISSION_B7BONUS,
                "scrcomp\\lev7d", HEAVY_TRAFFIC, CITY_A2G, 36, DAY_TIME, MISSION_B7_BONUS }
    },
    {
        { -1, -1, -1, SPACE_SHUTTLE, TEXT_COMPLETE_B7_EITHER_MISSION, TEXT_B8_DESC, TEXT_SUBMISSION_B8EASY,
                "scrcomp\\lev8b", LIGHT_TRAFFIC, CITY_R2U, 17, TWILIGHT, MISSION_B8_EASY },
        { -1, -1, -1, SPACE_SHUTTLE, TEXT_COMPLETE_B7_EITHER_MISSION, TEXT_B8_DESC, TEXT_SUBMISSION_B8HARD,
                "scrcomp\\lev8b", HEAVY_TRAFFIC, CITY_R2U, 17, TWILIGHT, MISSION_B8_HARD },
        { -1, -1, -1, MISSION_C8_TEXT, TEXT_COMPLETE_B8_HARD_MISSION, TEXT_D8_DESC, TEXT_SUBMISSION_B8BONUS,
                "scrcomp\\lev8d", HEAVY_TRAFFIC, CITY_I2L, 37, DAY_TIME, MISSION_B8_BONUS }
    },
    {
        { -1, -1, -1, PRESENT_DROP, TEXT_COMPLETE_B8_EITHER_MISSION, TEXT_B9_DESC, TEXT_SUBMISSION_B9EASY,
                "scrcomp\\lev9b", LIGHT_TRAFFIC, CITY_I2L, 18, NIGHT_TIME, MISSION_B9_EASY },
        { -1, -1, -1, PRESENT_DROP, TEXT_COMPLETE_B8_EITHER_MISSION, TEXT_B9_DESC, TEXT_SUBMISSION_B9HARD,
                "scrcomp\\lev9b", HEAVY_TRAFFIC, CITY_I2L, 18, NIGHT_TIME, MISSION_B9_HARD },
        { -1, -1, -1, MISSION_C2_TEXT, TEXT_COMPLETE_B9_HARD_MISSION, TEXT_D9_DESC, TEXT_SUBMISSION_B9BONUS,
                "scrcomp\\lev9d", HEAVY_TRAFFIC, CITY_A2G, 38, DAY_TIME, MISSION_B9_BONUS }
    },
    {
        { -1, -1, -1, YOU_VS_YAKUZA, TEXT_COMPLETE_B9_EITHER_MISSION, TEXT_B10_DESC, TEXT_SUBMISSION_B10EASY,
                "scrcomp\\lev10b", LIGHT_TRAFFIC, CITY_I2L, 19, DAY_TIME, MISSION_B10_EASY },
        { -1, -1, -1, YOU_VS_YAKUZA, TEXT_COMPLETE_B9_EITHER_MISSION, TEXT_B10_DESC, TEXT_SUBMISSION_B10HARD,
                "scrcomp\\lev10b", HEAVY_TRAFFIC, CITY_I2L, 19, DAY_TIME, MISSION_B10_HARD },
        { -1, -1, -1, MISSION_D2_TEXT, TEXT_COMPLETE_B10_HARD_MISSION, TEXT_D10_DESC, TEXT_SUBMISSION_B10BONUS,
                "scrcomp\\lev10d", HEAVY_TRAFFIC, CITY_A2G, 39, DAY_TIME, MISSION_B10_BONUS }
    }
};
// the cheats, all locked (-1): their names, how to unlock them, and what they do
FE_CHEATS_MENU cheats[NUMBER_OF_CHEATS] = {
    { -1, TEXT_CHEAT_LOWFRICTION, TEXT_GET_GOLD_BONUSA1, TEXT_CHEAT_DESC1 },
    { -1, TEXT_CHEAT_HIGHFRICTION, TEXT_GET_GOLD_BONUSA2, TEXT_CHEAT_DESC2 },
    { -1, TEXT_CHEAT_BACKSLIDE, TEXT_GET_GOLD_BONUSA3, TEXT_CHEAT_DESC3 },
    { -1, TEXT_CHEAT_SUPERSPEED, TEXT_GET_GOLD_BONUSA4, TEXT_CHEAT_DESC4 },
    { -1, TEXT_CHEAT_LOWGRAVITY, TEXT_GET_GOLD_BONUSA5, TEXT_CHEAT_DESC5 },
    { -1, TEXT_CHEAT_SOLIDCAR, TEXT_GET_GOLD_BONUSA6, TEXT_CHEAT_DESC6 },
    { -1, TEXT_CHEAT_HIGHGRAVITY, TEXT_GET_GOLD_BONUSA7, TEXT_CHEAT_DESC7 },
    { -1, TEXT_CHEAT_HIJACK, TEXT_GET_GOLD_BONUSA8, TEXT_CHEAT_DESC8 },
    { -1, TEXT_CHEAT_NOTRAFFIC, TEXT_GET_GOLD_BONUSA9, TEXT_CHEAT_DESC9 },
    { -1, TEXT_CHEAT_NOCOLLISIONS, TEXT_GET_GOLD_BONUSA10, TEXT_CHEAT_DESC10 },
    { -1, TEXT_CHEAT_GIANTPEDEST, TEXT_GET_GOLD_BONUSB1, TEXT_CHEAT_DESC11 },
    { -1, TEXT_CHEAT_FISHEYE, TEXT_GET_GOLD_BONUSB2, TEXT_CHEAT_DESC12 },
    { -1, TEXT_CHEAT_UNLIM_ROCKETS, TEXT_GET_GOLD_BONUSB3, TEXT_CHEAT_DESC13 },
    { -1, TEXT_CHEAT_UNLIM_BOOST, TEXT_GET_GOLD_BONUSB4, TEXT_CHEAT_DESC14 },
    { -1, TEXT_CHEAT_UNSTABLE_SUSPENSION, TEXT_GET_GOLD_BONUSB5, TEXT_CHEAT_DESC15 },
    { -1, TEXT_CHEAT_SUPERSTEERING, TEXT_GET_GOLD_BONUSB6, TEXT_CHEAT_DESC16 },
    { -1, TEXT_CHEAT_UNLIMITEDTIME, TEXT_GET_GOLD_BONUSB7, TEXT_CHEAT_DESC17 },
    { -1, TEXT_CHEAT_CARSSLOWER, TEXT_GET_GOLD_BONUSB8, TEXT_CHEAT_DESC18 },
    { -1, TEXT_CHEAT_CARSFASTER, TEXT_GET_GOLD_BONUSB9, TEXT_CHEAT_DESC19 },
    { -1, TEXT_CHEAT_UNUSUALCAMERA, TEXT_GET_GOLD_BONUSB10, TEXT_CHEAT_DESC20 }
};
// value, greatest, least and step: load, save and replay, which are only chosen, then the volume of the music and of
// the sounds, and the vibration
FE_OPTIONS_TYPE options[6] = {
    { 1, 1, 0, 1 },
    { 1, 1, 0, 1 },
    { 1, 1, 0, 1 },
    { 64, 128, 0, 1 },
    { 64, 128, 0, 1 },
    { 0, 128, 0, 1 }
};
// The cars that can be chosen, by SNDMAN_Mission_Level: 0 to 9 the first story, 10 to 19 the second, and from 20 on the
// bonus missions of both. available is 1 for a car that can be driven, 0 for one that is shown as locked, and 2 for one
// that isn't shown
CARS_AVAILABLE mission_cars_available[40][12] = {
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { RED_SPORTS_CAR, 1 }, { BUBBLE, 1 }, { BUGGY, 1 }, { TIGER, 0 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 0 },
        { ARMOURED_POLICE_CAR, 0 }, { VAULT_SAFE, 2 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { LOTUS, 2 }, { GREY_FORD_BUGGY, 2 },
        { BLACK_TAXI, 2 }, { MONSTER_TRUCK, 2 }, { YAKUZA, 2 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 2 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    },
    {
        { BUGGY, 2 }, { BUBBLE, 2 }, { RED_SPORTS_CAR, 2 }, { TIGER, 2 }, { GREY_FORD_BUGGY, 1 }, { LOTUS, 1 },
        { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 0 }, { YAKUZA, 0 }, { SUPER_LARGE_PICKUP_TRUCK, 2 },
        { ARMOURED_POLICE_CAR, 2 }, { VAULT_SAFE, 0 }
    }
};
CARS_AVAILABLE bonus_cars_available[40][20] = {
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 2 }, { TAXI_Y, 2 }, { TRUCK, 2 }, { NIKTRUCK, 2 }, { TANKER, 2 }, { VAN, 2 }, { POLICE_VAN, 2 },
        { COUPE, 2 }, { COUPE_YELLOW, 2 }, { DUST_CART, 2 }, { SEDAN, 2 }, { SEDAN_WHITE, 2 }, { MX5, 2 },
        { POLICE_CAR, 2 }, { RV_GREEN, 2 }, { RV_WHITE, 2 }, { MEDICAL, 2 }, { MIXER, 2 }, { WAGBUS, 1 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    },
    {
        { TAXI_R, 0 }, { TAXI_Y, 0 }, { TRUCK, 0 }, { NIKTRUCK, 0 }, { TANKER, 0 }, { VAN, 0 }, { POLICE_VAN, 0 },
        { COUPE, 0 }, { COUPE_YELLOW, 0 }, { DUST_CART, 0 }, { SEDAN, 0 }, { SEDAN_WHITE, 0 }, { MX5, 0 },
        { POLICE_CAR, 0 }, { RV_GREEN, 0 }, { RV_WHITE, 0 }, { MEDICAL, 0 }, { MIXER, 0 }, { WAGBUS, 0 },
        { YELLOW_BUS, 2 }
    }
};
// the same for two players
CARS_AVAILABLE mission_cars_two_player[12] = {
    { BUBBLE, 1 }, { BUGGY, 1 }, { RED_SPORTS_CAR, 1 }, { TIGER, 1 }, { LOTUS, 1 }, { GREY_FORD_BUGGY, 1 },
    { BLACK_TAXI, 1 }, { MONSTER_TRUCK, 1 }, { SUPER_LARGE_PICKUP_TRUCK, 1 }, { ARMOURED_POLICE_CAR, 1 },
    { VAULT_SAFE, 1 }, { YAKUZA, 1 }
};
CARS_AVAILABLE bonus_cars_two_player[20] = {
    { TAXI_R, 1 }, { TAXI_Y, 1 }, { TRUCK, 1 }, { NIKTRUCK, 1 }, { TANKER, 1 }, { VAN, 1 }, { POLICE_VAN, 1 },
    { COUPE, 1 }, { COUPE_YELLOW, 1 }, { DUST_CART, 1 }, { SEDAN, 1 }, { SEDAN_WHITE, 1 }, { MX5, 1 },
    { POLICE_CAR, 1 }, { RV_GREEN, 1 }, { RV_WHITE, 1 }, { MEDICAL, 1 }, { MIXER, 1 }, { WAGBUS, 1 },
    { YELLOW_BUS, 2 }
};
