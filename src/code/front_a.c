// front_a.c -- draws the menus: backgrounds, headings, boxes, icons and texts of every page, the loading
// screen, and the change from one menu to the next. Places and sizes are in sixteenths of a pixel, for a
// screen of 640 by 240; many heights are worked out for 480 lines and halved. language is 0 for English, 1 for
// French and 2 for German

#include "common.h"

// nothing uses these
enum { DONE = 0, WOW = 1, POOR = 2 };

// the names of the levels in English, French and German; the page of the options shows that of the saved replay
char *replay_names2[60] = {
    "MISSION A1 EASY", "MISSION A1 HARD", "MISSION A1 BONUS", "MISSION A2 EASY", "MISSION A2 HARD",
    "MISSION A2 BONUS", "MISSION A3 EASY", "MISSION A3 HARD", "MISSION A3 BONUS", "MISSION A4 EASY",
    "MISSION A4 HARD", "MISSION A4 BONUS", "MISSION A5 EASY", "MISSION A5 HARD", "MISSION A5 BONUS",
    "MISSION A6 EASY", "MISSION A6 HARD", "MISSION A6 BONUS", "MISSION A7 EASY", "MISSION A7 HARD",
    "MISSION A7 BONUS", "MISSION A8 EASY", "MISSION A8 HARD", "MISSION A8 BONUS", "MISSION A9 EASY",
    "MISSION A9 HARD", "MISSION A9 BONUS", "MISSION A10 EASY", "MISSION A10 HARD", "MISSION A10 BONUS",
    "MISSION B1 EASY", "MISSION B1 HARD", "MISSION B1 BONUS", "MISSION B2 EASY", "MISSION B2 HARD",
    "MISSION B2 BONUS", "MISSION B3 EASY", "MISSION B3 HARD", "MISSION B3 BONUS", "MISSION B4 EASY",
    "MISSION B4 HARD", "MISSION B4 BONUS", "MISSION B5 EASY", "MISSION B5 HARD", "MISSION B5 BONUS",
    "MISSION B6 EASY", "MISSION B6 HARD", "MISSION B6 BONUS", "MISSION B7 EASY", "MISSION B7 HARD",
    "MISSION B7 BONUS", "MISSION B8 EASY", "MISSION B8 HARD", "MISSION B8 BONUS", "MISSION B9 EASY",
    "MISSION B9 HARD", "MISSION B9 BONUS", "MISSION B10 EASY", "MISSION B10 HARD", "MISSION B10 BONUS"
};
char *replay_names_french[60] = {
    "MISSION A1 FACILE", "MISSION A1 DURE", "MISSION A1 BONUS", "MISSION A2 FACILE", "MISSION A2 DURE",
    "MISSION A2 BONUS", "MISSION A3 FACILE", "MISSION A3 DURE", "MISSION A3 BONUS", "MISSION A4 FACILE",
    "MISSION A4 DURE", "MISSION A4 BONUS", "MISSION A5 FACILE", "MISSION A5 DURE", "MISSION A5 BONUS",
    "MISSION A6 FACILE", "MISSION A6 DURE", "MISSION A6 BONUS", "MISSION A7 FACILE", "MISSION A7 DURE",
    "MISSION A7 BONUS", "MISSION A8 FACILE", "MISSION A8 DURE", "MISSION A8 BONUS", "MISSION A9 FACILE",
    "MISSION A9 DURE", "MISSION A9 BONUS", "MISSION A10 FACILE", "MISSION A10 DURE", "MISSION A10 BONUS",
    "MISSION B1 FACILE", "MISSION B1 DURE", "MISSION B1 BONUS", "MISSION B2 FACILE", "MISSION B2 DURE",
    "MISSION B2 BONUS", "MISSION B3 FACILE", "MISSION B3 DURE", "MISSION B3 BONUS", "MISSION B4 FACILE",
    "MISSION B4 DURE", "MISSION B4 BONUS", "MISSION B5 FACILE", "MISSION B5 DURE", "MISSION B5 BONUS",
    "MISSION B6 FACILE", "MISSION B6 DURE", "MISSION B6 BONUS", "MISSION B7 FACILE", "MISSION B7 DURE",
    "MISSION B7 BONUS", "MISSION B8 FACILE", "MISSION B8 DURE", "MISSION B8 BONUS", "MISSION B9 FACILE",
    "MISSION B9 DURE", "MISSION B9 BONUS", "MISSION B10 FACILE", "MISSION B10 DURE", "MISSION B10 BONUS"
};
char *replay_names_german[60] = {
    "AUFTRAG A1 LEICHT", "AUFTRAG A1 SCHWER", "AUFTRAG A1 BONUS", "AUFTRAG A2 LEICHT", "AUFTRAG A2 SCHWER",
    "AUFTRAG A2 BONUS", "AUFTRAG A3 LEICHT", "AUFTRAG A3 SCHWER", "AUFTRAG A3 BONUS", "AUFTRAG A4 LEICHT",
    "AUFTRAG A4 SCHWER", "AUFTRAG A4 BONUS", "AUFTRAG A5 LEICHT", "AUFTRAG A5 SCHWER", "AUFTRAG A5 BONUS",
    "AUFTRAG A6 LEICHT", "AUFTRAG A6 SCHWER", "AUFTRAG A6 BONUS", "AUFTRAG A7 LEICHT", "AUFTRAG A7 SCHWER",
    "AUFTRAG A7 BONUS", "AUFTRAG A8 LEICHT", "AUFTRAG A8 SCHWER", "AUFTRAG A8 BONUS", "AUFTRAG A9 LEICHT",
    "AUFTRAG A9 SCHWER", "AUFTRAG A9 BONUS", "AUFTRAG A10 LEICHT", "AUFTRAG A10 SCHWER", "AUFTRAG A10 BONUS",
    "AUFTRAG B1 LEICHT", "AUFTRAG B1 SCHWER", "AUFTRAG B1 BONUS", "AUFTRAG B2 LEICHT", "AUFTRAG B2 SCHWER",
    "AUFTRAG B2 BONUS", "AUFTRAG B3 LEICHT", "AUFTRAG B3 SCHWER", "AUFTRAG B3 BONUS", "AUFTRAG B4 LEICHT",
    "AUFTRAG B4 SCHWER", "AUFTRAG B4 BONUS", "AUFTRAG B5 LEICHT", "AUFTRAG B5 SCHWER", "AUFTRAG B5 BONUS",
    "AUFTRAG B6 LEICHT", "AUFTRAG B6 SCHWER", "AUFTRAG B6 BONUS", "AUFTRAG B7 LEICHT", "AUFTRAG B7 SCHWER",
    "AUFTRAG B7 BONUS", "AUFTRAG B8 LEICHT", "AUFTRAG B8 SCHWER", "AUFTRAG B8 BONUS", "AUFTRAG B9 LEICHT",
    "AUFTRAG B9 SCHWER", "AUFTRAG B9 BONUS", "AUFTRAG B10 LEICHT", "AUFTRAG B10 SCHWER", "AUFTRAG B10 BONUS"
};
short ching_counter = 0;
short start0 = 0;
short end0 = 6;
short start1 = 0;
short end1 = 6;
short y_index0 = 0;
short y_index1 = 0;
int y_pos1 = -960;
int y_pos2 = -960;
short negative_flag = 0;
short sillouette_number = 0;
short temp_sill = 0;
short scrolling_city_scape1 = 0;
short scrolling_city_scape2 = 8192;
short scrolling_city_scape3 = 16384;
short scrolling_city_scape4 = 24576;
short test_angle = 360;
float lens_scale_x = 1.0f;
float lens_scale_y = 1.0f;
float lens_distance_multiplier = 1.2f;
float oscillate = 495.0f;
float lens_speed = 0.7f;
short opening = 0;
short flip_speed = 5;
u_int default_colour = 0x80808080;
u_int yellow_colour = 0x802A5B72;
u_char do_once = 1;
short last_centre_of_lens = 0;
short lens_timer = 0;
// all cars of the right column of the car menu, then those of the left one: the number of the template, the icon, the
// row of the name in the picture CAR_NAMES_EXTRA or CAR_NAMES, and where the name stands for the second player
CAR_SELECT bonus_cars_all[20] = {
    { TAXI_R, TAXI_ICON, TAXI_NAME, 306 },
    { TRUCK, LORRY_ICON, DELIVERY_TRUCK, 232 },
    { NIKTRUCK, TRUCK_ICON, DELIVERY_TRUCK, 232 },
    { TANKER, TANKER_ICON, OIL_TANKER_NAME, 285 },
    { VAN, VAN_ICON, DELIVERY_VAN_NAME, 258 },
    { POLICE_VAN, POLICE_VAN_ICON, POLICE_VAN_NAME, 285 },
    { SEDAN, SEDAN2_ICON, FAMILY_SALOON, 256 },
    { SEDAN_WHITE, SEDAN1_ICON, FAMILY_SALOON, 256 },
    { COUPE, COUPE1_ICON, SPORTS_COUPE, 252 },
    { COUPE_YELLOW, COUPE2_ICON, SPORTS_COUPE, 252 },
    { DUST_CART, BIFFA_ICON, GARBAGE_TRUCK, 240 },
    { MX5, MX5_ICON, ROADSTER, 218 },
    { RV_WHITE, LAND_ROVER_WHITE_ICON, SUV, 196 },
    { TAXI_Y, YELLOW_TAXI_ICON, TAXI_NAME, 306 },
    { POLICE_CAR, POLICE_CAR_ICON, POLICE_CAR_NAME, 286 },
    { MEDICAL, AMBULANCE_ICON, AMBULANCE, 282 },
    { MIXER, CEMENT_TRUCK_ICON, CEMENT_MIXER, 245 },
    { WAGBUS, OBUS_ICON, MINI_BUS, 311 },
    { RV_GREEN, LAND_ROVER_GREEN_ICON, SUV, 196 },
    { YELLOW_BUS, BUS_ICON, DOUBLE_DECKER, 236 }
};
CAR_SELECT mission_cars_all[12] = {
    { BUGGY, BUGGY_ICON, FUNNY_BUG, 291 },
    { BUBBLE, BUBBLE_CAR_ICON, PATROL_1, 309 },
    { GREY_FORD_BUGGY, SUPERBUGGY_ICON, SUPER_BUGGY, 263 },
    { BLACK_TAXI, OLD_TAXI_ICON, OLD_TAXI, 273 },
    { ARMOURED_POLICE_CAR, AUV_ICON, AUV, 297 },
    { VAULT_SAFE, VAULT_ICON, VAULTSAFE, 290 },
    { YAKUZA, YAKUZA_ICON, YAKUZA_CAR, 280 },
    { RED_SPORTS_CAR, DRAGON_SPL_ICON, DRAGON_SPL, 279 },
    { LOTUS, SUPERCAR_ICON, SUPER_CAR, 289 },
    { TIGER, TIGER_SPL_ICON, TIGER_SPL, 299 },
    { SUPER_LARGE_PICKUP_TRUCK, BIG4WD_ICON, BIG_4WD, 297 },
    { MONSTER_TRUCK, BIG_TRUCK_ICON, BIG_TRUCK, 295 }
};
// where the French and German names stand; they replace text_offset in both tables
short french_mission_cars_offsets[12] = { 285, 277, 277, 256, 313, 251, 249, 290, 273, 307, 273, 307 };
short french_bonus_cars_offsets[20] =
        { 359, 204, 204, 248, 204, 193, 255, 255, 341, 341, 233, 214, 302, 359, 224, 293, 290, 318, 302, 200 };
short german_mission_cars_offsets[12] = { 341, 309, 274, 296, 282, 266, 258, 257, 268, 275, 265, 251 };
short german_bonus_cars_offsets[20] =
        { 302, 253, 253, 289, 271, 201, 232, 232, 282, 282, 286, 201, 180, 302, 286, 253, 256, 317, 180, 200 };
// length, weight and power of each template, and the text on how to unlock it
CAR_DESCRIPTIONS car_des[NUMBER_OF_CAR_TEMPLATES] = {
    { "2.0 m", "78 kg", "205", TEXT_UNLOCK_CAR_DUMMY },
    { "4.4 m", "1025 kg", "120", TEXT_UNLOCK_CAR_DUMMY },
    { "3.12 m", "651 kg", "110", TEXT_UNLOCK_CAR_DUMMY },
    { "4.65 m", "1254 kg", "256", TEXT_UNLOCK_CAR_DUMMY },
    { "5.98 m", "2254 kg", "508", TEXT_UNLOCK_CAR_DUMMY },
    { "5.72 m", "1371 kg", "521", TEXT_UNLOCK_CAR_A7 },
    { "5.30 m", "1451 kg", "471", TEXT_UNLOCK_CAR_DUMMY },
    { "4.96 m", "2321 kg", "384", TEXT_UNLOCK_CAR_DUMMY },
    { "4.58 m", "1250 kg", "289", TEXT_UNLOCK_CAR_DUMMY },
    { "5.97 m", "2054 kg", "439", TEXT_UNLOCK_CAR_B3 },
    { "5.59 m", "2212 kg", "297", TEXT_UNLOCK_CAR_A3 },
    { "5.95 m", "3523 kg", "452", TEXT_UNLOCK_CAR_A10 },
    { "8.24 m", "6654 kg", "402", TEXT_UNLOCK_CAR_DUMMY },
    { "4.78 m", "3211 kg", "361", TEXT_UNLOCK_CAR_DUMMY },
    { "3.52 m", "1154 kg", "215", TEXT_UNLOCK_CAR_DUMMY },
    { "3.52 m", "1154 kg", "215", TEXT_UNLOCK_CAR_DUMMY },
    { "3.88 m", "1500 kg", "214", TEXT_UNLOCK_CAR_DUMMY },
    { "6.29 m", "2237 kg", "481", TEXT_UNLOCK_CAR_B10 },
    { "4.78 m", "1214 kg", "149", TEXT_UNLOCK_CAR_A1EASY },
    { "4.78 m", "1214 kg", "149", TEXT_UNLOCK_CAR_A2HARD },
    { "7.89 m", "2587 kg", "277", TEXT_UNLOCK_CAR_A3EASY },
    { "7.77 m", "2421 kg", "285", TEXT_UNLOCK_CAR_A4HARD },
    { "8.96 m", "4212 kg", "489", TEXT_UNLOCK_CAR_A5EASY },
    { "6.24 m", "2151 kg", "312", TEXT_UNLOCK_CAR_A6HARD },
    { "6.92 m", "2345 kg", "402", TEXT_UNLOCK_CAR_A7EASY },
    { "5.26 m", "2001 kg", "299", TEXT_UNLOCK_CAR_B7 },
    { "4.41 m", "1259 kg", "263", TEXT_UNLOCK_CAR_A8HARD },
    { "4.26 m", "1212 kg", "262", TEXT_UNLOCK_CAR_A9EASY },
    { "6.21 m", "4212 kg", "505", TEXT_UNLOCK_CAR_A10HARD },
    { "4.22 m", "1017 kg", "148", TEXT_UNLOCK_CAR_B1EASY },
    { "4.22 m", "1025 kg", "144", TEXT_UNLOCK_CAR_B2HARD },
    { "4.21 m", "1120 kg", "189", TEXT_UNLOCK_CAR_B3EASY },
    { "4.88 m", "1205 kg", "170", TEXT_UNLOCK_CAR_B4HARD },
    { "5.26 m", "2013 kg", "366", TEXT_UNLOCK_CAR_B5EASY },
    { "5.28 m", "2019 kg", "355", TEXT_UNLOCK_CAR_B6HARD },
    { "6.29 m", "2227 kg", "299", TEXT_UNLOCK_CAR_B7EASY },
    { "7.53 m", "4515 kg", "569", TEXT_UNLOCK_CAR_B8HARD },
    { "7.56 m", "3414 kg", "403", TEXT_UNLOCK_CAR_B9EASY },
    { "7.56 m", "4212 kg", "363", TEXT_UNLOCK_CAR_B10HARD },
    { "7.56 m", "4212 kg", "363", TEXT_UNLOCK_CAR_DUMMY },
    { "7.56 m", "4212 kg", "363", TEXT_UNLOCK_CAR_DUMMY }
};
// Where the words stand in the pictures: the corners, and width and height in pixels.
// The digits 1 to 9 and 0 of the mission numbers in MISSION_NUMBERS
UVS uvs_1[10] = {
    { 0.15625f, 0.0f, 0.203125f, 0.3125f, 6, 10 },
    { 0.203125f, 0.0f, 0.28125f, 0.3125f, 10, 10 },
    { 0.28125f, 0.0f, 0.3671875f, 0.3125f, 11, 10 },
    { 0.3671875f, 0.0f, 0.453125f, 0.3125f, 11, 10 },
    { 0.453125f, 0.0f, 0.53125f, 0.3125f, 10, 10 },
    { 0.53125f, 0.0f, 0.609375f, 0.3125f, 10, 10 },
    { 0.609375f, 0.0f, 0.6875f, 0.3125f, 10, 10 },
    { 0.6875f, 0.0f, 0.765625f, 0.3125f, 10, 10 },
    { 0.765625f, 0.0f, 0.8515625f, 0.3125f, 11, 10 },
    { 0.8515625f, 0.0f, 0.9296875f, 0.3125f, 10, 10 }
};
// three words of the same picture; nothing uses them
UVS uvs_2[3] = {
    { 0.0f, 0.3125f, 0.2890625f, 0.59375f, 37, 9 },
    { 0.2890625f, 0.3125f, 0.578125f, 0.59375f, 37, 9 },
    { 0.578125f, 0.3125f, 0.9140625f, 0.59375f, 43, 9 }
};
// smaller digits of the same picture, 1 to 9 and 0, and the percent sign
UVS uvs_3[11] = {
    { 0.0f, 0.59375f, 0.0546875f, 0.875f, 7, 9 },
    { 0.0546875f, 0.59375f, 0.1328125f, 0.875f, 10, 9 },
    { 0.1328125f, 0.59375f, 0.203125f, 0.875f, 9, 9 },
    { 0.203125f, 0.59375f, 0.2890625f, 0.875f, 11, 9 },
    { 0.2890625f, 0.59375f, 0.3671875f, 0.875f, 10, 9 },
    { 0.3671875f, 0.59375f, 0.4375f, 0.875f, 9, 9 },
    { 0.4375f, 0.59375f, 0.5234375f, 0.875f, 11, 9 },
    { 0.5234375f, 0.59375f, 0.6015625f, 0.875f, 10, 9 },
    { 0.6015625f, 0.59375f, 0.6796875f, 0.875f, 10, 9 },
    { 0.6796875f, 0.59375f, 0.7578125f, 0.875f, 10, 9 },
    { 0.7578125f, 0.59375f, 0.8828125f, 0.875f, 16, 9 }
};
// the rows of ALL_TEXT, NEW_GAME to CHOOSE_VEHICLE_BIG
UVS uvs_4[45] = {
    { 0.0f, 0.0f, 0.25f, 0.046875f, 128, 12 },
    { 0.0f, 0.046875f, 0.25f, 0.09375f, 128, 12 },
    { 0.0f, 0.09375f, 0.25f, 0.140625f, 128, 12 },
    { 0.25f, 0.0f, 0.5f, 0.046875f, 128, 12 },
    { 0.25f, 0.046875f, 0.5f, 0.09375f, 128, 12 },
    { 0.25f, 0.09375f, 0.5f, 0.140625f, 128, 12 },
    { 0.0f, 0.14257812f, 0.5f, 0.18945312f, 256, 12 },
    { 0.0f, 0.1875f, 0.5f, 0.234375f, 256, 12 },
    { 0.0f, 0.234375f, 0.5f, 0.28125f, 256, 12 },
    { 0.0f, 0.28320312f, 0.5f, 0.328125f, 256, 12 },
    { 0.0f, 0.33007812f, 0.5f, 0.375f, 256, 12 },
    { 0.0f, 0.37695312f, 0.5f, 0.421875f, 256, 12 },
    { 0.0f, 0.42382812f, 0.5f, 0.46875f, 256, 12 },
    { 0.0f, 0.47070312f, 0.5f, 0.515625f, 256, 12 },
    { 0.0f, 0.5175781f, 0.5f, 0.5625f, 256, 12 },
    { 0.0f, 0.5644531f, 0.5f, 0.609375f, 256, 12 },
    { 0.0f, 0.6113281f, 0.5f, 0.65625f, 256, 12 },
    { 0.0f, 0.6582031f, 0.5f, 0.703125f, 256, 12 },
    { 0.0f, 0.7050781f, 0.5f, 0.7519531f, 256, 12 },
    { 0.0f, 0.75390625f, 0.5f, 0.7988281f, 256, 12 },
    { 0.0f, 0.80078125f, 0.5f, 0.8535156f, 256, 14 },
    { 0.0f, 0.8574219f, 0.5f, 0.9121094f, 256, 14 },
    { 0.0f, 0.9140625f, 0.5f, 0.96484375f, 256, 14 },
    { 0.5f, 0.0f, 0.640625f, 0.046875f, 72, 12 },
    { 0.5f, 0.046875f, 0.640625f, 0.09375f, 72, 12 },
    { 0.640625f, 0.0f, 1.0f, 0.046875f, 184, 12 },
    { 0.640625f, 0.046875f, 1.0f, 0.09375f, 184, 12 },
    { 0.5f, 0.09375f, 1.0f, 0.140625f, 256, 12 },
    { 0.5f, 0.14257812f, 1.0f, 0.1875f, 256, 12 },
    { 0.5f, 0.18945312f, 1.0f, 0.234375f, 256, 12 },
    { 0.5f, 0.23632812f, 1.0f, 0.28125f, 256, 12 },
    { 0.5f, 0.28320312f, 1.0f, 0.328125f, 256, 12 },
    { 0.5f, 0.33007812f, 1.0f, 0.375f, 256, 12 },
    { 0.5f, 0.37695312f, 1.0f, 0.421875f, 256, 12 },
    { 0.5f, 0.42382812f, 1.0f, 0.46875f, 256, 12 },
    { 0.5f, 0.47070312f, 1.0f, 0.515625f, 256, 12 },
    { 0.5f, 0.5175781f, 1.0f, 0.5625f, 256, 12 },
    { 0.5f, 0.5644531f, 1.0f, 0.609375f, 256, 12 },
    { 0.5f, 0.6113281f, 1.0f, 0.65625f, 256, 12 },
    { 0.5f, 0.6582031f, 1.0f, 0.703125f, 256, 12 },
    { 0.5f, 0.7050781f, 1.0f, 0.76171875f, 256, 14 },
    { 0.5f, 0.76171875f, 1.0f, 0.8183594f, 256, 14 },
    { 0.5f, 0.8203125f, 1.0f, 0.875f, 256, 14 },
    { 0.5f, 0.875f, 1.0f, 0.9316406f, 256, 14 },
    { 0.5f, 0.93359375f, 1.0f, 0.9902344f, 256, 14 }
};
// the rows of CAR_NAMES, PATROL_1 to BLANK2
UVS uvs_5[17] = {
    { 0.0f, 0.0f, 1.0f, 0.056640625f, 256, 14 },
    { 0.0f, 0.056640625f, 1.0f, 0.11328125f, 256, 14 },
    { 0.0f, 0.11328125f, 1.0f, 0.16992188f, 256, 14 },
    { 0.0f, 0.16992188f, 1.0f, 0.2265625f, 256, 14 },
    { 0.0f, 0.2265625f, 1.0f, 0.28320312f, 256, 14 },
    { 0.0f, 0.28320312f, 1.0f, 0.33984375f, 256, 14 },
    { 0.0f, 0.33984375f, 1.0f, 0.39648438f, 256, 14 },
    { 0.0f, 0.39648438f, 1.0f, 0.453125f, 256, 14 },
    { 0.0f, 0.453125f, 1.0f, 0.5097656f, 256, 14 },
    { 0.0f, 0.5097656f, 1.0f, 0.56640625f, 256, 14 },
    { 0.0f, 0.56640625f, 1.0f, 0.6230469f, 256, 14 },
    { 0.0f, 0.6230469f, 1.0f, 0.6796875f, 256, 14 },
    { 0.0f, 0.6796875f, 1.0f, 0.7363281f, 256, 14 },
    { 0.0f, 0.7363281f, 1.0f, 0.79296875f, 256, 14 },
    { 0.0f, 0.79296875f, 1.0f, 0.8496094f, 256, 14 },
    { 0.0f, 0.8496094f, 1.0f, 0.90625f, 256, 14 },
    { 0.0f, 0.90625f, 1.0f, 0.9628906f, 256, 14 }
};
// the rows of CAR_NAMES_EXTRA, DELIVERY_TRUCK to DELIVERY_VAN_NAME
UVS uvs_6[NUMBER_OF_EXTRA_CARS] = {
    { 0.0f, 0.0f, 1.0f, 0.056640625f, 256, 14 },
    { 0.0f, 0.056640625f, 1.0f, 0.11328125f, 256, 14 },
    { 0.0f, 0.11328125f, 1.0f, 0.16992188f, 256, 14 },
    { 0.0f, 0.16992188f, 1.0f, 0.2265625f, 256, 14 },
    { 0.0f, 0.2265625f, 1.0f, 0.28320312f, 256, 14 },
    { 0.0f, 0.28320312f, 1.0f, 0.33984375f, 256, 14 },
    { 0.0f, 0.33984375f, 1.0f, 0.39648438f, 256, 14 },
    { 0.0f, 0.39648438f, 1.0f, 0.453125f, 256, 14 },
    { 0.0f, 0.453125f, 1.0f, 0.5097656f, 256, 14 },
    { 0.0f, 0.5097656f, 1.0f, 0.56640625f, 256, 14 },
    { 0.0f, 0.56640625f, 1.0f, 0.6230469f, 256, 14 },
    { 0.0f, 0.6230469f, 1.0f, 0.6796875f, 256, 14 },
    { 0.0f, 0.6796875f, 1.0f, 0.7363281f, 256, 14 },
    { 0.0f, 0.7363281f, 1.0f, 0.79296875f, 256, 14 },
    { 0.0f, 0.79296875f, 1.0f, 0.8496094f, 256, 14 },
    { 0.0f, 0.8496094f, 1.0f, 0.90625f, 256, 14 },
    { 0.0f, 0.90625f, 1.0f, 0.9628906f, 256, 14 }
};
// the rows of TWO_PLAYER_MISSION_NAMES, CURRENT_SETTINGS to UNISUAL_CAMERA
UVS uvs_7[NUMBER_OF_2_PLAYER_MISSION_NAMES_AND_CHEATS] = {
    { 0.0f, 0.0f, 0.5f, 0.046875f, 256, 12 },
    { 0.0f, 0.046875f, 0.5f, 0.09375f, 256, 12 },
    { 0.0f, 0.09375f, 0.5f, 0.140625f, 256, 12 },
    { 0.0f, 0.14257812f, 0.5f, 0.18945312f, 256, 12 },
    { 0.0f, 0.1875f, 0.5f, 0.234375f, 256, 12 },
    { 0.0f, 0.234375f, 0.5f, 0.28125f, 256, 12 },
    { 0.0f, 0.28125f, 0.5f, 0.328125f, 256, 12 },
    { 0.0f, 0.328125f, 0.5f, 0.375f, 256, 12 },
    { 0.0f, 0.375f, 0.5f, 0.421875f, 256, 12 },
    { 0.0f, 0.421875f, 0.5f, 0.46875f, 256, 12 },
    { 0.0f, 0.46875f, 0.5f, 0.515625f, 256, 12 },
    { 0.0f, 0.515625f, 0.5f, 0.5625f, 256, 12 },
    { 0.0f, 0.5625f, 0.5f, 0.609375f, 256, 12 },
    { 0.0f, 0.609375f, 0.5f, 0.65625f, 256, 12 },
    { 0.0f, 0.65625f, 0.5f, 0.703125f, 256, 12 },
    { 0.0f, 0.703125f, 0.5f, 0.75f, 256, 12 },
    { 0.0f, 0.7519531f, 0.5f, 0.7988281f, 256, 12 },
    { 0.0f, 0.7988281f, 0.5f, 0.85546875f, 256, 14 },
    { 0.0f, 0.85546875f, 0.5f, 0.9121094f, 256, 14 },
    { 0.0f, 0.9121094f, 0.5f, 0.9667969f, 256, 14 },
    { 0.5f, 0.0f, 1.0f, 0.046875f, 256, 12 },
    { 0.5f, 0.048828125f, 1.0f, 0.09375f, 256, 12 },
    { 0.5f, 0.095703125f, 1.0f, 0.140625f, 256, 12 },
    { 0.5f, 0.14648438f, 1.0f, 0.18945312f, 256, 12 },
    { 0.5f, 0.18945312f, 1.0f, 0.234375f, 256, 12 },
    { 0.5f, 0.23632812f, 1.0f, 0.28125f, 256, 12 },
    { 0.5f, 0.28320312f, 1.0f, 0.328125f, 256, 12 },
    { 0.5f, 0.33007812f, 1.0f, 0.375f, 256, 12 },
    { 0.5f, 0.37695312f, 1.0f, 0.421875f, 256, 12 },
    { 0.5f, 0.42382812f, 1.0f, 0.46875f, 256, 12 },
    { 0.5f, 0.47070312f, 1.0f, 0.515625f, 256, 12 },
    { 0.5f, 0.5175781f, 1.0f, 0.5625f, 256, 12 },
    { 0.5f, 0.5644531f, 1.0f, 0.609375f, 256, 12 },
    { 0.5f, 0.6113281f, 1.0f, 0.65625f, 256, 12 },
    { 0.5f, 0.6582031f, 1.0f, 0.703125f, 256, 12 },
    { 0.5f, 0.7050781f, 1.0f, 0.75f, 256, 12 },
    { 0.5f, 0.7519531f, 1.0f, 0.7988281f, 256, 12 },
    { 0.5f, 0.80078125f, 1.0f, 0.8457031f, 256, 12 },
    { 0.5f, 0.84765625f, 1.0f, 0.8925781f, 256, 12 },
    { 0.5f, 0.89453125f, 1.0f, 0.9394531f, 256, 12 },
    { 0.5f, 0.94140625f, 1.0f, 0.98828125f, 256, 12 }
};
// the rows of BONUS_MISSION_NAMES, MISSION_C1_TEXT to MISSION_D10_TEXT
UVS uvs_8[NUMBER_OF_BONUS_MISSION] = {
    { 0.0f, 0.0f, 1.0f, 0.046875f, 256, 12 },
    { 0.0f, 0.048828125f, 1.0f, 0.09375f, 256, 12 },
    { 0.0f, 0.095703125f, 1.0f, 0.140625f, 256, 12 },
    { 0.0f, 0.14648438f, 1.0f, 0.18945312f, 256, 12 },
    { 0.0f, 0.18945312f, 1.0f, 0.234375f, 256, 12 },
    { 0.0f, 0.23632812f, 1.0f, 0.28125f, 256, 12 },
    { 0.0f, 0.28320312f, 1.0f, 0.328125f, 256, 12 },
    { 0.0f, 0.33007812f, 1.0f, 0.375f, 256, 12 },
    { 0.0f, 0.37695312f, 1.0f, 0.421875f, 256, 12 },
    { 0.0f, 0.42382812f, 1.0f, 0.46875f, 256, 12 },
    { 0.0f, 0.47070312f, 1.0f, 0.515625f, 256, 12 },
    { 0.0f, 0.5175781f, 1.0f, 0.5625f, 256, 12 },
    { 0.0f, 0.5644531f, 1.0f, 0.609375f, 256, 12 },
    { 0.0f, 0.6113281f, 1.0f, 0.65625f, 256, 12 },
    { 0.0f, 0.6582031f, 1.0f, 0.703125f, 256, 12 },
    { 0.0f, 0.7050781f, 1.0f, 0.75f, 256, 12 },
    { 0.0f, 0.7519531f, 1.0f, 0.7988281f, 256, 12 },
    { 0.0f, 0.80078125f, 1.0f, 0.8457031f, 256, 12 },
    { 0.0f, 0.84765625f, 1.0f, 0.8925781f, 256, 12 },
    { 0.0f, 0.89453125f, 1.0f, 0.9394531f, 256, 12 }
};
// the light, and eleven spots that swing around the middle of the lens: place, distance from the middle, and size
LENS_CONTROL lens_flare[12] = {
    { 336.0f, 224, -2384.0f, -2576.0f, 4800, 4800 },
    { 6992.0f, 2384, 4272.0f, -416.0f, 192, 736 },
    { 5232.0f, 2704, 2512.0f, -96.0f, 96, 96 },
    { 5904.0f, 2640, 3184.0f, -160.0f, 224, 224 },
    { 1328.0f, 2256, -1392.0f, -544.0f, 992, 992 },
    { 5776.0f, 2048, 3056.0f, -752.0f, 1376, 1376 },
    { 6352.0f, 2592, 3632.0f, -208.0f, 384, 384 },
    { 3920.0f, 2480, 1200.0f, -320.0f, 560, 560 },
    { 6000.0f, 2384, 3280.0f, -416.0f, 768, 768 },
    { 3584.0f, 2240, 864.0f, -560.0f, 1088, 1088 },
    { 3760.0f, 2592, 1040.0f, -208.0f, 384, 384 },
    { 4512.0f, 2592, 1792.0f, -208.0f, 384, 384 }
};
short y_debug;
short x_debug;
float x_float;
float y_float;
short lang_offset;
char two_player_game;
float step1;
float step2;
short ideal_rotation;
float lens_counter;
int topleft_ideal_x;
int topright_ideal_x;
int bottom_ideal_y;
int topleft_x;
int topright_x;
int bottom_y;
short counter;
CAR_SELECT bonus_cars[20];
CAR_SELECT mission_cars[12];
int fa_x;
int fa_y;

/*
================
FRONT_A_DrawMemcardScreen

Draws the page of the memory card, without its text. message is the heading, FE_MEMCARD_CHECK_TEXT or
FE_MEMCARD_RESULT_TEXT.
================
*/
void FRONT_A_DrawMemcardScreen(int message)
{
    // the city stands still under a question
    if (SS_game_state == FE_SAVE_LOOP && (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED
            || FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME)) {
        FRONT_A_DrawRedBarsInBackground();
        FRONT_A_DrawScrollingCity(108, 0, 1);
        FRONT_A_DrawLensFlare(3);
    } else {
        FRONT_A_DrawRedBarsInBackground();
        FRONT_A_DrawScrollingCity(108, 6, 1);
        FRONT_A_DrawLensFlare(3);
    }

    SS_NuRndrRect2di_480(2976, 0, 64, 2720, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 2720, 10240, 32, 0x80808080, materials[MAT_EGDE]);

    FRONT_A_DrawBorders();

    SS_NuRndrRect2di_480(-400, 752, 4560, 2352, 0x80000000, materials[SILLOUETTE_A5]);
    SS_NuRndrRectUV2di_480(3104, 704, uvs_7[BLANK_SMALL3].width * 16, uvs_7[BLANK_SMALL3].height * 16,
            uvs_7[BLANK_SMALL3].x1, uvs_7[BLANK_SMALL3].y1, uvs_7[BLANK_SMALL3].x2, uvs_7[BLANK_SMALL3].y2,
            yellow_colour, materials[TWO_PLAYER_MISSION_NAMES]);
    SS_NuRndrRectUV2di_480(3104, 320, uvs_7[BLANK_BIG1 + message].width * 16, uvs_7[BLANK_BIG1 + message].height * 16,
            uvs_7[BLANK_BIG1 + message].x1, uvs_7[BLANK_BIG1 + message].y1, uvs_7[BLANK_BIG1 + message].x2,
            uvs_7[BLANK_BIG1 + message].y2, 0x80808080, materials[TWO_PLAYER_MISSION_NAMES]);
}

/*
================
FRONT_A_WriteMemoryCardMessage

Writes one of the memory card's messages (SAVEGAME_...) with an outline on that page.
================
*/
void FRONT_A_WriteMemoryCardMessage(int message)
{
    FONT_WriteQuestion(SAVEGAME_MemoryCardMessages[message], 13, 3104, 1008, 0x40000A37, LEFT_JUSTIFY, 370, 11);
    FONT_WriteQuestion(SAVEGAME_MemoryCardMessages[message], 13, 3168, 1008, 0x40000A37, LEFT_JUSTIFY, 370, 11);
    FONT_WriteQuestion(SAVEGAME_MemoryCardMessages[message], 13, 3104, 1040, 0x40000A37, LEFT_JUSTIFY, 370, 11);
    FONT_WriteQuestion(SAVEGAME_MemoryCardMessages[message], 13, 3168, 1040, 0x40000A37, LEFT_JUSTIFY, 370, 11);
    FONT_WriteQuestion(SAVEGAME_MemoryCardMessages[message], 13, 3136, 1024, 0x80808080, LEFT_JUSTIFY, 370, 11);
}

/*
================
FRONT_A_DrawFrontLegalFeatures

Draws the light, the logo and the two dividing lines of the first menu.
================
*/
void FRONT_A_DrawFrontLegalFeatures(void)
{
    FRONT_A_DrawLensFlare(1);

    SS_NuRndrRect2di_480(784, 328, 8192, 1024, 0x80808080, materials[MAT_WRECKLESS_LOGO]);
    SS_NuRndrRect2di_480(5712, 0, 64, 2456, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 2456, 10240, 32, 0x80808080, materials[MAT_EGDE]);
}

/*
================
FRONT_A_DrawMainMenuFeatures

Draws the main menu: the pictures of both stories, the games for two players, the cheats and the options.
main_option, 0 to 4, stands out.
================
*/
void FRONT_A_DrawMainMenuFeatures(short main_option)
{
    u_int colour;
    short temp_y;

    temp_y = 15;

    FRONT_A_DrawLensFlare(3);

    if (language == 0) {
        lang_offset = 0;
    }
    if (language == 1) {
        lang_offset = 0;
    }
    if (language == 2) {
        lang_offset = 8;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 238) * 16, 320, uvs_4[MAIN_MENU_BIG].width * 16,
            uvs_4[MAIN_MENU_BIG].height * 16, uvs_4[MAIN_MENU_BIG].x1, uvs_4[MAIN_MENU_BIG].y1, uvs_4[MAIN_MENU_BIG].x2,
            uvs_4[MAIN_MENU_BIG].y2, 0x80808080, materials[ALL_TEXT]);

    if (main_option == 0) {
        SS_NuRndrRect2di_480(1648, (temp_y + 88) / 2 * 16, 8192, 1024, 0x80808080, materials[SCENARIO_A_ON]);

        if (language == 0) {
            SS_NuRndrRectUV2di_480(4208, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, yellow_colour, materials[ALL_TEXT]);
        } else if (language == 1) {
            SS_NuRndrRectUV2di_480(3568, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, yellow_colour, materials[ALL_TEXT]);
        } else if (language == 2) {
            SS_NuRndrRectUV2di_480(4336, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, yellow_colour, materials[ALL_TEXT]);
        }
    } else {
        SS_NuRndrRect2di_480(1648, (temp_y + 88) / 2 * 16, 8192, 1024, 0x80808080, materials[SCENARIO_A_OFF]);

        if (language == 0) {
            SS_NuRndrRectUV2di_480(4208, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 1) {
            SS_NuRndrRectUV2di_480(3568, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 2) {
            SS_NuRndrRectUV2di_480(4336, (temp_y + 90) / 2 * 16, uvs_4[DRAGON_ADVENTURE].width * 16,
                    uvs_4[DRAGON_ADVENTURE].height * 16, uvs_4[DRAGON_ADVENTURE].x1, uvs_4[DRAGON_ADVENTURE].y1,
                    uvs_4[DRAGON_ADVENTURE].x2, uvs_4[DRAGON_ADVENTURE].y2, 0x80808080, materials[ALL_TEXT]);
        }
    }
    if (main_option == 1) {
        SS_NuRndrRect2di_480(1648, (temp_y + 170) / 2 * 16, 8192, 1024, 0x80808080, materials[SCENARIO_B_ON]);

        if (language == 0) {
            SS_NuRndrRectUV2di_480(5312, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, yellow_colour, materials[ALL_TEXT]);
        } else if (language == 1) {
            SS_NuRndrRectUV2di_480(3856, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, yellow_colour, materials[ALL_TEXT]);
        } else if (language == 2) {
            SS_NuRndrRectUV2di_480(4480, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, yellow_colour, materials[ALL_TEXT]);
        }
    } else {
        SS_NuRndrRect2di_480(1648, (temp_y + 170) / 2 * 16, 8192, 1024, 0x80808080, materials[SCENARIO_B_OFF]);

        if (language == 0) {
            SS_NuRndrRectUV2di_480(5312, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 1) {
            SS_NuRndrRectUV2di_480(3856, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 2) {
            SS_NuRndrRectUV2di_480(4480, (temp_y + 170) / 2 * 16, uvs_4[SPY_STORY].width * 16,
                    uvs_4[SPY_STORY].height * 16, uvs_4[SPY_STORY].x1, uvs_4[SPY_STORY].y1, uvs_4[SPY_STORY].x2,
                    uvs_4[SPY_STORY].y2, 0x80808080, materials[ALL_TEXT]);
        }
    }

    if (main_option == 2) {
        colour = yellow_colour;
    } else {
        colour = 0x80808080;
    }
    if (language == 0) {
        SS_NuRndrRectUV2di_480(4208, (temp_y + 261) / 2 * 16, uvs_4[TWO_PLAYER_MISSION].width * 16,
                uvs_4[TWO_PLAYER_MISSION].height * 16, uvs_4[TWO_PLAYER_MISSION].x1, uvs_4[TWO_PLAYER_MISSION].y1,
                uvs_4[TWO_PLAYER_MISSION].x2, uvs_4[TWO_PLAYER_MISSION].y2, colour, materials[ALL_TEXT]);
    } else if (language == 1) {
        SS_NuRndrRectUV2di_480(4352, (temp_y + 261) / 2 * 16, uvs_4[TWO_PLAYER_MISSION].width * 16,
                uvs_4[TWO_PLAYER_MISSION].height * 16, uvs_4[TWO_PLAYER_MISSION].x1, uvs_4[TWO_PLAYER_MISSION].y1,
                uvs_4[TWO_PLAYER_MISSION].x2, uvs_4[TWO_PLAYER_MISSION].y2, colour, materials[ALL_TEXT]);
    } else if (language == 2) {
        SS_NuRndrRectUV2di_480(4192, (temp_y + 261) / 2 * 16, uvs_4[TWO_PLAYER_MISSION].width * 16,
                uvs_4[TWO_PLAYER_MISSION].height * 16, uvs_4[TWO_PLAYER_MISSION].x1, uvs_4[TWO_PLAYER_MISSION].y1,
                uvs_4[TWO_PLAYER_MISSION].x2, uvs_4[TWO_PLAYER_MISSION].y2, colour, materials[ALL_TEXT]);
    }

    if (main_option == 3) {
        colour = yellow_colour;
    } else {
        colour = 0x80808080;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 0;
    } else if (language == 2) {
        lang_offset = 3;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 359) * 16, (temp_y + 293) / 2 * 16, uvs_4[CHEATS].width * 16,
            uvs_4[CHEATS].height * 16, uvs_4[CHEATS].x1, uvs_4[CHEATS].y1, uvs_4[CHEATS].x2, uvs_4[CHEATS].y2, colour,
            materials[ALL_TEXT]);

    if (main_option == 4) {
        colour = yellow_colour;
    } else {
        colour = 0x80808080;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 0;
    } else if (language == 2) {
        lang_offset = -4;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 355) * 16, (temp_y + 325) / 2 * 16, uvs_4[OPTIONS].width * 16,
            uvs_4[OPTIONS].height * 16, uvs_4[OPTIONS].x1, uvs_4[OPTIONS].y1, uvs_4[OPTIONS].x2, uvs_4[OPTIONS].y2,
            colour, materials[ALL_TEXT]);
    SS_NuRndrRect2di_480(6848, 0, 64, (temp_y + 356) / 2 * 16, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, (temp_y + 356) / 2 * 16, 10240, 32, 0x80808080, materials[MAT_EGDE]);
}

/*
================
FRONT_A_DrawScenarioScreen

Draws the page of a story's missions, a table of ten rows with an easy, a hard and a bonus mission, with a
lock or a medal for each. x_index and y_index are the cursor; scenario is 1 for the dragon adventure and 2 for
the spy story. The texts on the mission are written by the caller.
================
*/
void FRONT_A_DrawScenarioScreen(short x_index, short y_index, short scenario)
{
    short i;
    short p;
    short x;
    short y;
    short x_pos;
    short y_pos;
    short norm_x;
    short temp;
    short left_alignment;
    FE_MISSION_SQUARE *temp_mission_ptr;
    u_int colour;
    u_char norm;    // set for a flashing colour, but nothing uses it
    panel_gfx_struct *pg;

    left_alignment = 250;

    FRONT_A_DrawLensFlare(2);
    FRONT_A_DrawScrollingCity(116, 6, 0);

    // the headings, a picture for the mission, and its name
    SS_NuRndrRectUV2di_480(left_alignment * 16, 320, uvs_4[YOUR_MISSIONS_BIG].width * 16,
            uvs_4[YOUR_MISSIONS_BIG].height * 16, uvs_4[YOUR_MISSIONS_BIG].x1, uvs_4[YOUR_MISSIONS_BIG].y1,
            uvs_4[YOUR_MISSIONS_BIG].x2, uvs_4[YOUR_MISSIONS_BIG].y2, yellow_colour, materials[ALL_TEXT]);

    if (scenario == 1) {
        SS_NuRndrRectUV2di_480(left_alignment * 16, 720, uvs_4[DRAGON_ADVENTURE_BIG].width * 16,
                uvs_4[DRAGON_ADVENTURE_BIG].height * 16, uvs_4[DRAGON_ADVENTURE_BIG].x1, uvs_4[DRAGON_ADVENTURE_BIG].y1,
                uvs_4[DRAGON_ADVENTURE_BIG].x2, uvs_4[DRAGON_ADVENTURE_BIG].y2, 0x80808080, materials[ALL_TEXT]);
        SS_NuRndrRect2di_480(5936, 1120, 4096, 2048, 0x80000000, materials[SILLOUETTE_A1 + y_index]);
    }

    if (scenario == 2) {
        SS_NuRndrRectUV2di_480(left_alignment * 16, 720, uvs_4[SPY_STORY_BIG].width * 16,
                uvs_4[SPY_STORY_BIG].height * 16, uvs_4[SPY_STORY_BIG].x1, uvs_4[SPY_STORY_BIG].y1,
                uvs_4[SPY_STORY_BIG].x2, uvs_4[SPY_STORY_BIG].y2, 0x80808080, materials[ALL_TEXT]);
        SS_NuRndrRect2di_480(5728, 1120, 4096, 2048, 0x80000000, materials[SILLOUETTE_B1 + y_index]);
    }

    if (scenario == 1) {
        temp = ams[y_index][x_index].mission_index;
        p = ams[y_index][x_index].percentage;
    }
    if (scenario == 2) {
        temp = bms[y_index][x_index].mission_index;
        p = bms[y_index][x_index].percentage;
    }

    if (p != -1) {
        if (language == 0) {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 2960, uvs_4[SUB_MISSION].width * 16,
                    uvs_4[SUB_MISSION].height * 16, uvs_4[SUB_MISSION].x1, uvs_4[SUB_MISSION].y1, uvs_4[SUB_MISSION].x2,
                    uvs_4[SUB_MISSION].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 1) {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 2960, (uvs_4[SUB_MISSION].width + 32) * 16,
                    uvs_4[SUB_MISSION].height * 16, uvs_4[SUB_MISSION].x1, uvs_4[SUB_MISSION].y1,
                    uvs_4[SUB_MISSION].x2 + 0.125f, uvs_4[SUB_MISSION].y2, 0x80808080, materials[ALL_TEXT]);
        } else if (language == 2) {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 2960, uvs_4[SUB_MISSION].width * 16,
                    uvs_4[SUB_MISSION].height * 16, uvs_4[SUB_MISSION].x1, uvs_4[SUB_MISSION].y1, uvs_4[SUB_MISSION].x2,
                    uvs_4[SUB_MISSION].y2, 0x80808080, materials[ALL_TEXT]);
        }
    }

    if (x_index < 2) {
        SS_NuRndrRectUV2di_480(left_alignment * 16, 976, uvs_4[temp].width * 16, uvs_4[temp].height * 16,
                uvs_4[temp].x1, uvs_4[temp].y1, uvs_4[temp].x2, uvs_4[temp].y2, yellow_colour, materials[ALL_TEXT]);
    } else {
        SS_NuRndrRectUV2di_480(left_alignment * 16, 976, uvs_8[temp].width * 16, uvs_8[temp].height * 16,
                uvs_8[temp].x1, uvs_8[temp].y1, uvs_8[temp].x2, uvs_8[temp].y2, yellow_colour,
                materials[BONUS_MISSION_NAMES]);
    }

    // on the left the numbers of the missions, A1 to A10 or B1 to B10
    for (i = 0; i < 10; i++) {
        if (y_index == i) {
            SS_NuRndrRect2di_480(448, (i * 27 + 160) * 8, 1024, 256, 0x80808064, materials[NUMBER_BOX_ON]);

            if (scenario == 1) {
                SS_NuRndrRectUV2di_480(512, (i * 27 + 162) * 8, 160, 160, 0.0f, 0.0f, 0.078125f, 0.3125f, yellow_colour,
                        materials[MISSION_NUMBERS]);
            }

            if (scenario == 2) {
                SS_NuRndrRectUV2di_480(512, (i * 27 + 162) * 8, 160, 160, 0.078125f, 0.0f, 0.15625f, 0.3125f,
                        yellow_colour, materials[MISSION_NUMBERS]);
            }

            if (i < 9) {
                SS_NuRndrRectUV2di_480(720, (i * 27 + 162) * 8, uvs_1[i].width * 16, uvs_1[i].height * 16, uvs_1[i].x1,
                        uvs_1[i].y1, uvs_1[i].x2, uvs_1[i].y2, yellow_colour, materials[MISSION_NUMBERS]);
            } else {
                SS_NuRndrRectUV2di_480(688, (i * 27 + 162) * 8, uvs_1[0].width * 16, uvs_1[0].height * 16, uvs_1[0].x1,
                        uvs_1[0].y1, uvs_1[0].x2, uvs_1[0].y2, yellow_colour, materials[MISSION_NUMBERS]);
                SS_NuRndrRectUV2di_480(768, (i * 27 + 162) * 8, uvs_1[i].width * 16, uvs_1[i].height * 16, uvs_1[i].x1,
                        uvs_1[i].y1, uvs_1[i].x2, uvs_1[i].y2, yellow_colour, materials[MISSION_NUMBERS]);
            }

            continue;
        }

        SS_NuRndrRect2di_480(448, (i * 27 + 160) * 8, 1024, 256, 0x80808080, materials[NUMBER_BOX_OFF]);

        if (scenario == 1) {
            SS_NuRndrRectUV2di_480(512, (i * 27 + 162) * 8, 160, 160, 0.0f, 0.0f, 0.078125f, 0.3125f, 0x80808080,
                    materials[MISSION_NUMBERS]);
        }

        if (scenario == 2) {
            SS_NuRndrRectUV2di_480(512, (i * 27 + 162) * 8, 160, 160, 0.078125f, 0.0f, 0.15625f, 0.3125f, 0x80808080,
                    materials[MISSION_NUMBERS]);
        }

        if (i < 9) {
            SS_NuRndrRectUV2di_480(720, (i * 27 + 162) * 8, uvs_1[i].width * 16, uvs_1[i].height * 16, uvs_1[i].x1,
                    uvs_1[i].y1, uvs_1[i].x2, uvs_1[i].y2, 0x80808080, materials[MISSION_NUMBERS]);
        } else {
            SS_NuRndrRectUV2di_480(688, (i * 27 + 162) * 8, uvs_1[0].width * 16, uvs_1[0].height * 16, uvs_1[0].x1,
                    uvs_1[0].y1, uvs_1[0].x2, uvs_1[0].y2, 0x80808080, materials[MISSION_NUMBERS]);
            SS_NuRndrRectUV2di_480(768, (i * 27 + 162) * 8, uvs_1[i].width * 16, uvs_1[i].height * 16, uvs_1[i].x1,
                    uvs_1[i].y1, uvs_1[i].x2, uvs_1[i].y2, 0x80808080, materials[MISSION_NUMBERS]);
        }
    }

    // the columns: easy, hard and bonus
    for (i = 0; i < 3; i++) {
        if (i == 2) {
            norm_x = 57;
        } else {
            norm_x = 53;
        }
        if (x_index == i) {
            SS_NuRndrRect2di_480((i * norm_x + 63) * 16, 320, 1024, 1024, 0x80808064, materials[BIG_BOX_ON]);
        } else {
            SS_NuRndrRect2di_480((i * norm_x + 63) * 16, 320, 1024, 1024, 0x80808080, materials[BIG_BOX_OFF]);
        }
    }

    if (language == 2) {
        SS_NuRndrRectUV2di_480(1360, 416, 224, 1024, 0.0f, 0.0f, 0.2109375f, 1.0f, 0x80808080, materials[EASY_HARD]);
        SS_NuRndrRectUV2di_480(2192, 416, 288, 1024, 0.21875f, 0.0f, 0.5f, 1.0f, 0x80808080, materials[EASY_HARD]);
        SS_NuRndrRectUV2di_480(3168, 400, 512, 1024, 0.5f, 0.0f, 1.0f, 1.0f, 0x80808080, materials[EASY_HARD]);
    } else {
        SS_NuRndrRectUV2di_480(1360, 416, 256, 1024, 0.0f, 0.0f, 0.25f, 1.0f, 0x80808080, materials[EASY_HARD]);
        SS_NuRndrRectUV2di_480(2192, 416, 256, 1024, 0.25f, 0.0f, 0.5f, 1.0f, 0x80808080, materials[EASY_HARD]);
        SS_NuRndrRectUV2di_480(3168, 400, 512, 1024, 0.5f, 0.0f, 1.0f, 1.0f, 0x80808080, materials[EASY_HARD]);
    }

    // the boxes with a lock or a medal: bronze, from 4 points on silver, from 6 on gold
    for (y = 0; y < 10; y++) {
        for (x = 0; x < 3; x++) {
            if (scenario == 1) {
                temp_mission_ptr = &ams[y][x];
            }
            if (scenario == 2) {
                temp_mission_ptr = &bms[y][x];
            }
            if (x == 2) {
                x_pos = x * 57 + 63;
            } else {
                x_pos = x * 53 + 63;
            }
            y_pos = (y * 27 + 160) * 8;

            if (x == x_index && y == y_index) {
                SS_NuRndrRect2di_480(x_pos * 16, y_pos, 1024, 256, 0x80808064, materials[SMALL_BOX_ON]);

                colour = yellow_colour;
                if (SS_clock % 64 < 32) {
                    norm = 0;
                } else {
                    norm = 1;
                }
            } else {
                SS_NuRndrRect2di_480(x_pos * 16, y_pos, 1024, 256, 0x80808080, materials[SMALL_BOX_OFF]);

                colour = 0x801A4359;
                norm = 1;
            }

            pg = NULL;
            if (temp_mission_ptr->percentage == -1) {
                pg = &o2_pause_gfx[7];
            }
            if (temp_mission_ptr->percentage > 0) {
                pg = &o2_pause_gfx[4];
            }
            if (temp_mission_ptr->percentage >= 4) {
                pg = &o2_pause_gfx[5];
            }
            if (temp_mission_ptr->percentage >= 6) {
                pg = &o2_pause_gfx[6];
            }
            if (pg) {
                OVERLAYS_NuRndrRectUV2di_480(x_pos * 16, y_pos, pg->w, pg->h, pg->u0, pg->v0, pg->u0 + pg->u1,
                        pg->v0 + pg->v1, pg->col, materials[pg->mat]);
            }
        }
    }

    SS_NuRndrRect2di_480(3808, 0, 64, 4240, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(3808, 2848, 7680, 32, 0x80808080, materials[MAT_EGDE]);
}

/*
================
FRONT_A_ToUnlockCar

Writes how a locked car can be unlocked. car_num is the number of its template.
================
*/
void FRONT_A_ToUnlockCar(int car_num)
{
    FONT_WriteQuestion(text_ptrs[car_des[car_num].un1].ptr, 13, 5744, 2816, 0x80000000, LEFT_JUSTIFY, 200, 10);
    FONT_WriteQuestion(text_ptrs[car_des[car_num].un1].ptr, 13, 5776, 2816, 0x80000000, LEFT_JUSTIFY, 200, 10);
    FONT_WriteQuestion(text_ptrs[car_des[car_num].un1].ptr, 13, 5760, 2800, 0x80000000, LEFT_JUSTIFY, 200, 10);
    FONT_WriteQuestion(text_ptrs[car_des[car_num].un1].ptr, 13, 5760, 2832, 0x80000000, LEFT_JUSTIFY, 200, 10);
    FONT_WriteQuestion(text_ptrs[car_des[car_num].un1].ptr, 13, 5760, 2816, 0x80808080, LEFT_JUSTIFY, 200, 10);
}

/*
================
FRONT_A_DrawCarSelectFeatures

Draws the car menu without the car: two columns of icons, the name, and the length, weight and power of the
car under the cursor. For the second player (player_count 1) everything is mirrored. Returns the number of the
template under the cursor.
================
*/
short FRONT_A_DrawCarSelectFeatures(short x_index, short y_index, short player_count)
{
    short i;
    short new_i;
    short x_offset;
    char tstr[10];
    char ustr[10];

    switch (language) {
    case 0:
        strcpy(ustr, " bhp");
        break;
    case 1:
        strcpy(ustr, " ch");
        break;
    case 2:
        strcpy(ustr, " bhp");
        break;
    }
    if (player_count == 0) {
        FRONT_A_DrawLensFlare(2);
        x_offset = 0;
    }

    if (player_count == 1) {
        FRONT_A_DrawLensFlare(3);
        x_offset = 390;
    }

    if (x_index == 0) {
        y_index0 = y_index;
    }
    if (x_index == 1) {
        y_index1 = y_index;
    }

    if (player_count == 0) {
        SS_NuRndrRect2di_480(3024, 0, 64, 4240, 0x80808080, materials[MAT_EGDE]);
        SS_NuRndrRect2di_480(3024, 2560, 7680, 32, 0x80808080, materials[MAT_EGDE]);
    }

    if (player_count == 1) {
        SS_NuRndrRect2di_480(6576, 0, 64, 4240, 0x80808080, materials[MAT_EGDE]);
        SS_NuRndrRect2di_480(0, 2560, 6640, 32, 0x80808080, materials[MAT_EGDE]);
    }

    if (player_count == 0) {
        if (x_index == 0) {
            SS_NuRndrRectUV2di_480(3152, 640, uvs_5[mission_cars[y_index].CAR_TEXT].width * 16,
                    uvs_5[mission_cars[y_index].CAR_TEXT].height * 16, uvs_5[mission_cars[y_index].CAR_TEXT].x1,
                    uvs_5[mission_cars[y_index].CAR_TEXT].y1, uvs_5[mission_cars[y_index].CAR_TEXT].x2,
                    uvs_5[mission_cars[y_index].CAR_TEXT].y2, yellow_colour, materials[CAR_NAMES]);
        }

        if (x_index == 1) {
            SS_NuRndrRectUV2di_480(3152, 640, uvs_6[bonus_cars[y_index].CAR_TEXT].width * 16,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].height * 16, uvs_6[bonus_cars[y_index].CAR_TEXT].x1,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].y1, uvs_6[bonus_cars[y_index].CAR_TEXT].x2,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].y2, yellow_colour, materials[CAR_NAMES_EXTRA]);
        }
    }

    if (player_count == 1) {
        if (x_index == 0) {
            SS_NuRndrRectUV2di_480(mission_cars[y_index].text_offset * 16, 640,
                    uvs_5[mission_cars[y_index].CAR_TEXT].width * 16, uvs_5[mission_cars[y_index].CAR_TEXT].height * 16,
                    uvs_5[mission_cars[y_index].CAR_TEXT].x1, uvs_5[mission_cars[y_index].CAR_TEXT].y1,
                    uvs_5[mission_cars[y_index].CAR_TEXT].x2, uvs_5[mission_cars[y_index].CAR_TEXT].y2, yellow_colour,
                    materials[CAR_NAMES]);
        }

        if (x_index == 1) {
            SS_NuRndrRectUV2di_480(bonus_cars[y_index].text_offset * 16, 640,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].width * 16, uvs_6[bonus_cars[y_index].CAR_TEXT].height * 16,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].x1, uvs_6[bonus_cars[y_index].CAR_TEXT].y1,
                    uvs_6[bonus_cars[y_index].CAR_TEXT].x2, uvs_6[bonus_cars[y_index].CAR_TEXT].y2, yellow_colour,
                    materials[CAR_NAMES_EXTRA]);
        }
    }

    if (player_count == 0) {
        SS_NuRndrRectUV2di_480(3152, 2752, uvs_4[CAR_STATS].width * 16, uvs_4[CAR_STATS].height * 16,
                uvs_4[CAR_STATS].x1, uvs_4[CAR_STATS].y1, uvs_4[CAR_STATS].x2, uvs_4[CAR_STATS].y2, 0x80808080,
                materials[ALL_TEXT]);
    }

    if (player_count == 1) {
        if (language == 0) {
            lang_offset = 0;
        } else if (language == 1) {
            lang_offset = -43;
        } else if (language == 2) {
            lang_offset = -21;
        }
        SS_NuRndrRectUV2di_480((lang_offset + 278) * 16, 2752, uvs_4[CAR_STATS].width * 16,
                uvs_4[CAR_STATS].height * 16, uvs_4[CAR_STATS].x1, uvs_4[CAR_STATS].y1, uvs_4[CAR_STATS].x2,
                uvs_4[CAR_STATS].y2, 0x80808080, materials[ALL_TEXT]);
    }

    // length, weight and power
    if (start_transition > 25) {
        if (player_count == 0) {
            pause_text(text_ptrs[TEXT_LENGTH].ptr, 13, 3152, 2816, 0x80808080, LEFT_JUSTIFY);
            pause_text(text_ptrs[TEXT_WEIGHT].ptr, 13, 3152, 2976, 0x80808080, LEFT_JUSTIFY);
            pause_text(text_ptrs[TEXT_POWER].ptr, 13, 3152, 3136, 0x80808080, LEFT_JUSTIFY);

            if (x_index == 0) {
                pause_text(car_des[mission_cars[y_index].CAR_NAME].length, 13, 4272, 2816, 0x80808080, LEFT_JUSTIFY);
                pause_text(car_des[mission_cars[y_index].CAR_NAME].weight, 13, 4272, 2976, 0x80808080, LEFT_JUSTIFY);
                strcpy(tstr, car_des[mission_cars[y_index].CAR_NAME].power);
                strcat(tstr, ustr);
                pause_text(tstr, 13, 4272, 3136, 0x80808080, LEFT_JUSTIFY);
            } else {
                pause_text(car_des[bonus_cars[y_index].CAR_NAME].length, 13, 4272, 2816, 0x80808080, LEFT_JUSTIFY);
                pause_text(car_des[bonus_cars[y_index].CAR_NAME].weight, 13, 4272, 2976, 0x80808080, LEFT_JUSTIFY);
                strcpy(tstr, car_des[bonus_cars[y_index].CAR_NAME].power);
                strcat(tstr, ustr);
                pause_text(tstr, 13, 4272, 3136, 0x80808080, LEFT_JUSTIFY);
            }
        }
        if (player_count == 1) {
            pause_text(text_ptrs[TEXT_LENGTH].ptr, 13, 5280, 2816, 0x80808080, RIGHT_JUSTIFY);
            pause_text(text_ptrs[TEXT_WEIGHT].ptr, 13, 5280, 2976, 0x80808080, RIGHT_JUSTIFY);
            pause_text(text_ptrs[TEXT_POWER].ptr, 13, 5280, 3136, 0x80808080, RIGHT_JUSTIFY);

            if (x_index == 0) {
                pause_text(car_des[mission_cars[y_index].CAR_NAME].length, 13, 6480, 2816, 0x80808080, RIGHT_JUSTIFY);
                pause_text(car_des[mission_cars[y_index].CAR_NAME].weight, 13, 6480, 2976, 0x80808080, RIGHT_JUSTIFY);
                strcpy(tstr, car_des[mission_cars[y_index].CAR_NAME].power);
                strcat(tstr, ustr);
                pause_text(tstr, 13, 6480, 3136, 0x80808080, RIGHT_JUSTIFY);
            } else {
                pause_text(car_des[bonus_cars[y_index].CAR_NAME].length, 13, 6480, 2816, 0x80808080, RIGHT_JUSTIFY);
                pause_text(car_des[bonus_cars[y_index].CAR_NAME].weight, 13, 6480, 2976, 0x80808080, RIGHT_JUSTIFY);
                strcpy(tstr, car_des[bonus_cars[y_index].CAR_NAME].power);
                strcat(tstr, ustr);
                pause_text(tstr, 13, 6480, 3136, 0x80808080, RIGHT_JUSTIFY);
            }
        }
    }

    for (i = 0; i < 2; i++) {
        if (x_index == i) {
            SS_NuRndrRect2di_480((i * 76 + 33 + x_offset) * 16, 320, 2048, 512, 0x80808064, materials[CAR_BIG_BOX_ON]);
        } else {
            SS_NuRndrRect2di_480((i * 76 + 33 + x_offset) * 16, 320, 2048, 512, 0x80808080, materials[CAR_BIG_BOX_OFF]);
        }
    }

    SS_NuRndrRectUV2di_480((x_offset + 37) * 16, 368, 1024, 512, 0.0f, 0.0f, 0.5f, 1.0f, 0x80808080,
            materials[CAR_SELECT_MENU]);
    SS_NuRndrRectUV2di_480((x_offset + 121) * 16, 368, 1024, 512, 0.5f, 0.0f, 1.0f, 1.0f, 0x80808064,
            materials[CAR_SELECT_MENU]);

    // six cars of a column are seen at a time, and the next one below them
    if (x_index == 0) {
        if (y_index0 < 6) {
            start0 = 0;
            end0 = 6;
        } else {
            start0 = y_index0 - 5;
            end0 = start0 + 6;
        }
    }
    if (x_index == 1) {
        if (y_index1 < 6) {
            start1 = 0;
            end1 = 6;
        } else {
            start1 = y_index1 - 5;
            end1 = start1 + 6;
        }
    }

    for (i = 0; i < 7; i++) {
        if (player_count == 0) {
            SS_NuRndrRect2di_480(624, (i * 49 + 101) / 2 * 16, 1024, 512, 0x80808080, materials[CAR_SMALL_BOX_OFF]);
            SS_NuRndrRect2di_480(1840, (i * 49 + 101) / 2 * 16, 1024, 512, 0x80808080, materials[CAR_SMALL_BOX_OFF]);
        }

        if (player_count == 1) {
            SS_NuRndrRect2di_480(6864, (i * 49 + 101) / 2 * 16, 1024, 512, 0x80808080, materials[CAR_SMALL_BOX_OFF]);
            SS_NuRndrRect2di_480(8080, (i * 49 + 101) / 2 * 16, 1024, 512, 0x80808080, materials[CAR_SMALL_BOX_OFF]);
        }
    }

    for (i = start0; i < end0; i++) {
        if (y_index0 >= 6) {
            new_i = i - (y_index0 - 5);
        } else {
            new_i = i;
        }

        if (i == y_index && x_index == 0) {
            fa_x = (x_offset + 39) * 16;
            fa_y = (new_i * 49 + 101) / 2 * 16;
            SS_NuRndrRect2di_480(fa_x, fa_y, 1024, 512, 0x80808064, materials[CAR_SMALL_BOX_ON]);
        }

        if (mission_cars[i].CAR_NAME != 200) {    // 200: no car in this place
            SS_NuRndrRect2di_480((x_offset + 40) * 16, (new_i * 49 + 103) / 2 * 16, 1024, 512, 0x80000000,
                    materials[mission_cars[i].ICON_NAME]);

            if (i == end0 - 1 && y_index0 != number_of_mission_cars - 1 && number_of_mission_cars >= 7) {
                SS_NuRndrRect2di_480((x_offset + 40) * 16, ((new_i + 1) * 49 + 103) / 2 * 16, 1024, 512, 0x80000000,
                        materials[mission_cars[i + 1].ICON_NAME]);
            }
        }

        if (i == y_index && x_index == 0) {
            SS_NuRndrRect2di_480((x_offset + 40) * 16, (new_i * 49 + 103) / 2 * 16, 1024, 512, 0x80808080,
                    materials[mission_cars[i].ICON_NAME]);
        }
    }

    for (i = start1; i < end1; i++) {
        if (y_index1 >= 6) {
            new_i = i - (y_index1 - 5);
        } else {
            new_i = i;
        }

        if (i == y_index && x_index == 1) {
            fa_x = (x_offset + 115) * 16;
            fa_y = (new_i * 49 + 101) / 2 * 16;
            SS_NuRndrRect2di_480(fa_x, fa_y, 1024, 512, 0x80808064, materials[CAR_SMALL_BOX_ON]);
        }

        if (bonus_cars[i].ICON_NAME != 200) {    // 200: no car in this place
            SS_NuRndrRect2di_480((x_offset + 116) * 16, (new_i * 49 + 103) / 2 * 16, 1024, 512, 0x80000000,
                    materials[bonus_cars[i].ICON_NAME]);

            if (i == end1 - 1 && y_index1 != number_of_bonus_cars - 1 && number_of_bonus_cars >= 7) {
                SS_NuRndrRect2di_480((x_offset + 116) * 16, ((new_i + 1) * 49 + 103) / 2 * 16, 1024, 512, 0x80000000,
                        materials[bonus_cars[i + 1].ICON_NAME]);
            }
        }

        if (i == y_index && x_index == 1) {
            SS_NuRndrRect2di_480((x_offset + 116) * 16, (new_i * 49 + 103) / 2 * 16, 1024, 512, 0x80808080,
                    materials[bonus_cars[i].ICON_NAME]);
        }
    }

    // arrows that flash where a column goes on
    if (SS_clock % 60 >= 31) {
        if (y_index0 >= 6) {
            SS_NuRndrRectUV2di_480((x_offset + 56) * 16, 832, 512, 256, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080,
                    materials[CAR_ARROW]);
        }
        if (number_of_mission_cars >= 8 && y_index0 < number_of_mission_cars - 1) {
            SS_NuRndrRect2di_480((x_offset + 56) * 16, 3216, 512, 256, 0x80808080, materials[CAR_ARROW]);
        }

        if (y_index1 >= 6) {
            SS_NuRndrRectUV2di_480((x_offset + 133) * 16, 832, 512, 256, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080,
                    materials[CAR_ARROW]);
        }
        if (number_of_bonus_cars >= 8 && y_index1 < number_of_bonus_cars - 1) {
            SS_NuRndrRect2di_480((x_offset + 133) * 16, 3216, 512, 256, 0x80808080, materials[CAR_ARROW]);
        }
    }

    if (x_index == 0) {
        return mission_cars[y_index].CAR_NAME;
    } else {
        return bonus_cars[y_index].CAR_NAME;
    }
}

/*
================
FRONT_A_DrawOptionScreenFeatures

Draws the page of the options: loading, saving, the saved replay with the name of its level, both volumes and
the vibration. y_index is the cursor.
================
*/
void FRONT_A_DrawOptionScreenFeatures(short y_index)
{
    u_int colour;
    short i;
    short nl;

    FRONT_A_DrawLensFlare(4);
    nl = -7;

    SS_NuRndrRect2di_480(2976, 0, 64, 2848, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 2848, 10240, 32, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(5328, 912, 4800, 2400, 0x80000000, materials[SILLOUETTE_A9]);
    SS_NuRndrRectUV2di_480(3104, 320, uvs_4[OPTIONS_BIG].width * 16, uvs_4[OPTIONS_BIG].height * 16,
            uvs_4[OPTIONS_BIG].x1, uvs_4[OPTIONS_BIG].y1, uvs_4[OPTIONS_BIG].x2, uvs_4[OPTIONS_BIG].y2, 0x80808080,
            materials[ALL_TEXT]);
    SS_NuRndrRectUV2di_480(3104, 704, uvs_7[CURRENT_SETTINGS].width * 16, uvs_7[CURRENT_SETTINGS].height * 16,
            uvs_7[CURRENT_SETTINGS].x1, uvs_7[CURRENT_SETTINGS].y1, uvs_7[CURRENT_SETTINGS].x2,
            uvs_7[CURRENT_SETTINGS].y2, yellow_colour, materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == 0) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -35;
    } else if (language == 2) {
        lang_offset = -5;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 88) * 16, (nl + 156) / 2 * 16, uvs_4[LOAD_GAME2].width * 16,
            uvs_4[LOAD_GAME2].height * 16, uvs_4[LOAD_GAME2].x1, uvs_4[LOAD_GAME2].y1, uvs_4[LOAD_GAME2].x2,
            uvs_4[LOAD_GAME2].y2, colour, materials[ALL_TEXT]);

    if (y_index == 1) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -24;
    } else if (language == 2) {
        lang_offset = -34;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 86) * 16, (nl + 189) / 2 * 16, uvs_4[SAVE_GAME2].width * 16,
            uvs_4[SAVE_GAME2].height * 16, uvs_4[SAVE_GAME2].x1, uvs_4[SAVE_GAME2].y1, uvs_4[SAVE_GAME2].x2,
            uvs_4[SAVE_GAME2].y2, colour, materials[ALL_TEXT]);

    if (y_index == 2) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 12;
    } else if (language == 2) {
        lang_offset = -51;
    }

    if (language == 1) {
        SS_NuRndrRectUV2di_480((lang_offset + 117) * 16, (nl + 223) / 2 * 16, (uvs_4[REPLAY2].width - 64) * 16,
                uvs_4[REPLAY2].height * 16, uvs_4[REPLAY2].x1 + 0.125f, uvs_4[REPLAY2].y1, uvs_4[REPLAY2].x2,
                uvs_4[REPLAY2].y2, colour, materials[ALL_TEXT]);
    } else {
        SS_NuRndrRectUV2di_480((lang_offset + 117) * 16, (nl + 223) / 2 * 16, uvs_4[REPLAY2].width * 16,
                uvs_4[REPLAY2].height * 16, uvs_4[REPLAY2].x1, uvs_4[REPLAY2].y1, uvs_4[REPLAY2].x2, uvs_4[REPLAY2].y2,
                colour, materials[ALL_TEXT]);
    }

    if (y_index == 3) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -12;
    } else if (language == 2) {
        lang_offset = -19;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 57) * 16, (nl + 257) / 2 * 16, uvs_4[MUSIC_VOLUME].width * 16,
            uvs_4[MUSIC_VOLUME].height * 16, uvs_4[MUSIC_VOLUME].x1, uvs_4[MUSIC_VOLUME].y1, uvs_4[MUSIC_VOLUME].x2,
            uvs_4[MUSIC_VOLUME].y2, colour, materials[ALL_TEXT]);

    if (y_index == 4) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 6;
    } else if (language == 2) {
        lang_offset = -48;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 78) * 16, (nl + 291) / 2 * 16, uvs_4[SFX_VOLUME].width * 16,
            uvs_4[SFX_VOLUME].height * 16, uvs_4[SFX_VOLUME].x1, uvs_4[SFX_VOLUME].y1, uvs_4[SFX_VOLUME].x2,
            uvs_4[SFX_VOLUME].y2, colour, materials[ALL_TEXT]);

    if (y_index == 5) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 35;
    } else if (language == 1) {
        lang_offset = 31;
    } else if (language == 2) {
        lang_offset = 41;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 61) * 16, (nl + 325) / 2 * 16, uvs_7[BLANK_SMALL2].width * 16,
            uvs_7[BLANK_SMALL2].height * 16, uvs_7[BLANK_SMALL2].x1, uvs_7[BLANK_SMALL2].y1, uvs_7[BLANK_SMALL2].x2,
            uvs_7[BLANK_SMALL2].y2, colour, materials[TWO_PLAYER_MISSION_NAMES]);

    for (i = 0; i < 6; i++) {
        if (i == y_index) {
            SS_NuRndrRect2di_480(3104, (i * 34 + 155 + nl) / 2 * 16, 4096, 256, 0x80808080, materials[OPTIONS_BAR_ON]);
        } else {
            SS_NuRndrRect2di_480(3104, (i * 34 + 155 + nl) / 2 * 16, 4096, 256, 0x80808080, materials[OPTIONS_BAR_OFF]);
        }
    }

    // on the right what is chosen
    if (start_transition > 25) {
        if (y_index == 0) {
            colour = yellow_colour;
        } else {
            colour = 0x80808080;
        }
        if (language == 0) {
            FONT_WriteStringFlash("LOAD SAVED GAME", 12, 4800, 1128, colour, CENTRE);
        } else if (language == 1) {
            FONT_WriteStringFlash("CHARGER SAUVEGARDE", 12, 4800, 1128, colour, CENTRE);
        } else if (language == 2) {
            FONT_WriteStringFlash("SPIEL LADEN", 12, 4800, 1128, colour, CENTRE);
        }

        if (y_index == 1) {
            colour = yellow_colour;
        } else {
            colour = 0x80808080;
        }
        if (language == 0) {
            FONT_WriteStringFlash("SAVE CURRENT STATE", 12, 4800, 1380, colour, CENTRE);
        } else if (language == 1) {
            FONT_WriteStringFlash("SAUV. PARTIE EN COURS", 12, 4800, 1380, colour, CENTRE);
        } else if (language == 2) {
            FONT_WriteStringFlash("SPIEL SPEICHERN", 12, 4800, 1380, colour, CENTRE);
        }

        if (y_index == 2) {
            colour = yellow_colour;
        } else {
            colour = 0x80808080;
        }
        if (replay_level == 255) {
            if (language == 0) {
                FONT_WriteStringFlash("NO REPLAY SAVED", 12, 4800, 1636, colour, CENTRE);
            } else if (language == 1) {
                FONT_WriteStringFlash("AUCUNE VIDEO SAUV.", 12, 4800, 1636, colour, CENTRE);
            } else if (language == 2) {
                FONT_WriteStringFlash("KEINE WIEDERHOLUNG", 12, 4800, 1636, colour, CENTRE);
            }
        } else if (language == 0) {
            FONT_WriteStringFlash(replay_names2[replay_level], 12, 4800, 1636, colour, CENTRE);
        } else if (language == 1) {
            FONT_WriteStringFlash(replay_names_french[replay_level], 12, 4800, 1636, colour, CENTRE);
        } else if (language == 2) {
            FONT_WriteStringFlash(replay_names_german[replay_level], 12, 4800, 1636, colour, CENTRE);
        }
    }

    SS_NuRndrRectUV2di_480(6256, (nl + 263) / 2 * 16, 192, 128, 0.0f, 0.0f, 0.1875f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);
    SS_NuRndrRectUV2di_480(6256, (nl + 297) / 2 * 16, 192, 128, 0.0f, 0.0f, 0.1875f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);
    SS_NuRndrRectUV2di_480(6256, (nl + 331) / 2 * 16, 192, 128, 0.0f, 0.0f, 0.1875f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);
    SS_NuRndrRectUV2di_480(3200, (nl + 266) / 2 * 16, 176, 128, 0.1875f, 0.0f, 0.359375f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);
    SS_NuRndrRectUV2di_480(3200, (nl + 301) / 2 * 16, 176, 128, 0.1875f, 0.0f, 0.359375f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);
    SS_NuRndrRectUV2di_480(3200, (nl + 336) / 2 * 16, 176, 128, 0.1875f, 0.0f, 0.359375f, 1.0f, 0x80808080,
            materials[OPTIONS_STUFF]);

    // the volumes and the vibration, 27 bars for 128 steps
    for (i = 0; i < 27; i++) {
        if ((float) (i + 1) * 4.74 > options[3].value) {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 266) / 2 * 16, 64, 128, 0.421875f, 0.0f, 0.484375f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        } else {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 263) / 2 * 16, 64, 128, 0.359375f, 0.0f, 0.421875f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        }

        if ((float) (i + 1) * 4.74 > options[4].value) {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 301) / 2 * 16, 64, 128, 0.421875f, 0.0f, 0.484375f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        } else {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 297) / 2 * 16, 64, 128, 0.359375f, 0.0f, 0.421875f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        }

        if ((float) (i + 1) * 4.74 > options[5].value) {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 336) / 2 * 16, 64, 128, 0.421875f, 0.0f, 0.484375f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        } else {
            SS_NuRndrRectUV2di_480((i * 6 + 221) * 16, (nl + 331) / 2 * 16, 64, 128, 0.359375f, 0.0f, 0.421875f, 1.0f,
                    0x80808080, materials[OPTIONS_STUFF]);
        }
    }
}

/*
================
FRONT_A_DrawTwoPlayerScreen

Draws the page of the games for two players. y_index is the game (FREE_CHASE to SPEEDY_BUS), x_index the place
(TEMPLE to ZONE). Leaves the game in two_player_game for the loading screen.
================
*/
void FRONT_A_DrawTwoPlayerScreen(short x_index, short y_index)
{
    u_int colour;
    short y_height;
    short y_height1;
    short y_height2;
    short i;

    two_player_game = y_index;

    car_flash++;

    FRONT_A_DrawLensFlare(5);
    SS_NuRndrRect2di_480(4960, 1056, 4096, 2048, 0x80000000, materials[SILLOUETTE_B10]);
    SS_NuRndrRect2di_480(3568, 0, 64, 2864, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 2864, 9600, 32, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRectUV2di_480(3712, 320, uvs_4[TWO_PLAYERS_BIG].width * 16, uvs_4[TWO_PLAYERS_BIG].height * 16,
            uvs_4[TWO_PLAYERS_BIG].x1, uvs_4[TWO_PLAYERS_BIG].y1, uvs_4[TWO_PLAYERS_BIG].x2, uvs_4[TWO_PLAYERS_BIG].y2,
            0x80808080, materials[ALL_TEXT]);

    if (y_index == FREE_CHASE) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -45;
    } else if (language == 2) {
        lang_offset = -38;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 118) * 16, 784, uvs_7[FREE_CHASE2].width * 16, uvs_7[FREE_CHASE2].height * 16,
            uvs_7[FREE_CHASE2].x1, uvs_7[FREE_CHASE2].y1, uvs_7[FREE_CHASE2].x2, uvs_7[FREE_CHASE2].y2, colour,
            materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == SURVIVOR) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 24;
    } else if (language == 2) {
        lang_offset = -16;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 139) * 16, 1056, uvs_7[SURVIVOR2].width * 16, uvs_7[SURVIVOR2].height * 16,
            uvs_7[SURVIVOR2].x1, uvs_7[SURVIVOR2].y1, uvs_7[SURVIVOR2].x2, uvs_7[SURVIVOR2].y2, colour,
            materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == CHECKPOINT_CHASE) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -24;
    } else if (language == 2) {
        lang_offset = -37;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 63) * 16, 1328, uvs_7[CHECKPOINT_CHASE2].width * 16,
            uvs_7[CHECKPOINT_CHASE2].height * 16, uvs_7[CHECKPOINT_CHASE2].x1, uvs_7[CHECKPOINT_CHASE2].y1,
            uvs_7[CHECKPOINT_CHASE2].x2, uvs_7[CHECKPOINT_CHASE2].y2, colour, materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == SAFE_DRIVING) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -43;
    } else if (language == 2) {
        lang_offset = -10;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 110) * 16, 1600, uvs_7[SAFE_DRIVING2].width * 16,
            uvs_7[SAFE_DRIVING2].height * 16, uvs_7[SAFE_DRIVING2].x1, uvs_7[SAFE_DRIVING2].y1, uvs_7[SAFE_DRIVING2].x2,
            uvs_7[SAFE_DRIVING2].y2, colour, materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == BOMB_TAG) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 5;
    } else if (language == 2) {
        lang_offset = -84;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 134) * 16, 1856, uvs_7[BOMB_TAG2].width * 16, uvs_7[BOMB_TAG2].height * 16,
            uvs_7[BOMB_TAG2].x1, uvs_7[BOMB_TAG2].y1, uvs_7[BOMB_TAG2].x2, uvs_7[BOMB_TAG2].y2, colour,
            materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == CAPTURE_THE_FLAG) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -13;
    } else if (language == 2) {
        lang_offset = 8;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 66) * 16, 2144, uvs_7[CAPTURE_THE_FLAG2].width * 16,
            uvs_7[CAPTURE_THE_FLAG2].height * 16, uvs_7[CAPTURE_THE_FLAG2].x1, uvs_7[CAPTURE_THE_FLAG2].y1,
            uvs_7[CAPTURE_THE_FLAG2].x2, uvs_7[CAPTURE_THE_FLAG2].y2, colour, materials[TWO_PLAYER_MISSION_NAMES]);

    if (y_index == SPEEDY_BUS) {
        colour = yellow_colour;
    } else {
        colour = default_colour;
    }
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -26;
    } else if (language == 2) {
        lang_offset = -38;
    }
    SS_NuRndrRectUV2di_480((lang_offset + 117) * 16, 2416, uvs_7[SPEEDY_BUS2].width * 16,
            uvs_7[SPEEDY_BUS2].height * 16, uvs_7[SPEEDY_BUS2].x1, uvs_7[SPEEDY_BUS2].y1, uvs_7[SPEEDY_BUS2].x2,
            uvs_7[SPEEDY_BUS2].y2, colour, materials[TWO_PLAYER_MISSION_NAMES]);

    // the bars on the right. That of the chosen game has the text of the
    // chosen place, and arrows that flash in turn
    for (i = 0; i < 7; i++) {
        y_height = i * 34 + 99;
        y_height1 = (short) (i * 31.7f + 95.0f) / 2.0f * 16.0f;
        y_height2 = i * 34 + 105;

        if (i == y_index) {
            if (language == 0 || language == 1) {
                SS_NuRndrRect2di_480(3712, y_height / 2 * 16, 8960, 272, 0x80808080, materials[TWO_PLAYER_BAR_ON]);

                if (start_transition > 25) {
                    FONT_WriteStringFlash(text_ptrs[temp_two_player_ptr->name_of_mode].ptr, 13, 6144, y_height1,
                            0x80808080, CENTRE);
                }

                if (x_index != ZONE && (car_flash & 0x20)) {
                    SS_NuRndrRectUV2di_480(8256, y_height2 / 2 * 16, 160, 128, 0.484375f, 0.0f, 0.640625f, 1.0f,
                            0x80808080, materials[OPTIONS_STUFF]);
                }

                if (x_index && !(car_flash & 0x20)) {
                    SS_NuRndrRectUV2di_480(3824, y_height2 / 2 * 16, 160, 128, 0.640625f, 0.0f, 0.796875f, 1.0f,
                            0x80808080, materials[OPTIONS_STUFF]);
                }
            } else {
                SS_NuRndrRect2di_480(3712, y_height / 2 * 16, 9600, 272, 0x80808080, materials[TWO_PLAYER_BAR_ON]);

                if (start_transition > 25) {
                    FONT_WriteStringFlash(text_ptrs[temp_two_player_ptr->name_of_mode].ptr, 13, 6304, y_height1,
                            0x80808080, CENTRE);
                }

                if (x_index != ZONE && (car_flash & 0x20)) {
                    SS_NuRndrRectUV2di_480(8608, y_height2 / 2 * 16, 160, 128, 0.484375f, 0.0f, 0.640625f, 1.0f,
                            0x80808080, materials[OPTIONS_STUFF]);
                }

                if (x_index && !(car_flash & 0x20)) {
                    SS_NuRndrRectUV2di_480(3824, y_height2 / 2 * 16, 160, 128, 0.640625f, 0.0f, 0.796875f, 1.0f,
                            0x80808080, materials[OPTIONS_STUFF]);
                }
            }

            continue;
        }
        SS_NuRndrRect2di_480(3712, y_height / 2 * 16, 2048, 256, 0x80808080, materials[TWO_PLAYER_BAR_OFF]);
    }

    if (start_transition > 25) {
        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, 4720, 2752, 0x80808080, CENTRE, 540, 9);
    }
}

// for each cheat the cheats that it turns off, a bit for each: bit n is cheat n
int disable_table[NUMBER_OF_CHEATS] =
        { 0x2, 0x1, 0, 0, 0x40, 0, 0x10, 0x4200, 0, 0x80, 0, 0, 0, 0, 0x80, 0, 0, 0x40000, 0x20000 };

/*
================
FRONT_checkcheats

Turns off the cheats that don't go together with cheat num, as disable_table has them.
================
*/
void FRONT_checkcheats(int num)
{
    int disable;

    disable = disable_table[num];

    if ((disable & 0x1) && cheats[CHEAT_LOW_FRICTION].activated == 1) {
        cheats[CHEAT_LOW_FRICTION].activated = 0;
    }
    if ((disable & 0x2) && cheats[CHEAT_HIGH_FRICTION].activated == 1) {
        cheats[CHEAT_HIGH_FRICTION].activated = 0;
    }
    if ((disable & 0x10) && cheats[CHEAT_LOW_GRAVITY].activated == 1) {
        cheats[CHEAT_LOW_GRAVITY].activated = 0;
    }
    if ((disable & 0x40) && cheats[CHEAT_HIGH_GRAVITY].activated == 1) {
        cheats[CHEAT_HIGH_GRAVITY].activated = 0;
    }
    if ((disable & 0x20000) && cheats[CHEAT_ALL_OTHER_CARS_SLOWER].activated == 1) {
        cheats[CHEAT_ALL_OTHER_CARS_SLOWER].activated = 0;
    }
    if ((disable & 0x40000) && cheats[CHEAT_ALL_OTHER_CARS_FASTER].activated == 1) {
        cheats[CHEAT_ALL_OTHER_CARS_FASTER].activated = 0;
    }
    if ((disable & 0x4000) && cheats[CHEAT_HIGH_UNSTABLE_SUSPENSION].activated == 1) {
        cheats[CHEAT_HIGH_UNSTABLE_SUSPENSION].activated = 0;
    }
    if ((disable & 0x80) && cheats[CHEAT_GET_OUT_AND_HIGHJACK].activated == 1) {
        cheats[CHEAT_GET_OUT_AND_HIGHJACK].activated = 0;
    }
    if ((disable & 0x200) && cheats[CHEAT_NO_COLLISION_WITH_CARS].activated == 1) {
        cheats[CHEAT_NO_COLLISION_WITH_CARS].activated = 0;
    }
}

/*
================
FRONT_A_DrawCheatsMenu

Draws the page of the cheats, two columns of ten, and turns the one under the cursor on or off when the button
is pressed. l3_button_a is the button of the left stick.
================
*/
void FRONT_A_DrawCheatsMenu(short x_index, short y_index, u_char l3_button_a)
{
    short i;
    short j;
    short x_pos;
    short y_pos;
    short temp;
    short y_height;
    short cheat_index;

    FRONT_A_DrawLensFlare(6);

    cheat_index = y_index + x_index * 10;

    SS_NuRndrRect2di_480(4784, 0, 64, 1200, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 1200, 9600, 32, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRectUV2di_480(592, 320, uvs_4[CHEATS_BIG].width * 16, uvs_4[CHEATS_BIG].height * 16, uvs_4[CHEATS_BIG].x1,
            uvs_4[CHEATS_BIG].y1, uvs_4[CHEATS_BIG].x2, uvs_4[CHEATS_BIG].y2, 0x80808080, materials[ALL_TEXT]);
    SS_NuRndrRectUV2di_480(592, 608, uvs_7[LOW_FRICTION + cheat_index].width * 16,
            uvs_7[LOW_FRICTION + cheat_index].height * 16, uvs_7[LOW_FRICTION + cheat_index].x1,
            uvs_7[LOW_FRICTION + cheat_index].y1, uvs_7[LOW_FRICTION + cheat_index].x2,
            uvs_7[LOW_FRICTION + cheat_index].y2, yellow_colour, materials[TWO_PLAYER_MISSION_NAMES]);

    if (start_transition > 25) {
        if (cheats[cheat_index].activated == 1 || cheats[cheat_index].activated == 0) {
            FONT_WriteStringFlash(text_ptrs[cheats[cheat_index].how_to_use_cheat].ptr, 13, 624, 832, 0x80808080,
                    LEFT_JUSTIFY);
        }
        if (cheats[cheat_index].activated == -1) {
            FONT_WriteStringFlash(text_ptrs[cheats[cheat_index].how_to_get_cheat].ptr, 13, 624, 832, 0x80808080,
                    LEFT_JUSTIFY);
        }
    }

    // On the cheat for unlimited time, L2, R1, right and circle in the same frame, without L1 and R2, unlock all
    // missions, cheats and cars
    if (cheat_index == CHEAT_UNLIMITED_TIME && (pad0->paddata_db & SCE_PADL2) && (pad0->paddata_db & SCE_PADR1)
            && (pad0->paddata_db & SCE_PADLright) && (pad0->paddata_db & SCE_PADRright)
            && !(pad0->paddata_db & SCE_PADL1) && !(pad0->paddata_db & SCE_PADR2)) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 3; j++) {
                ams[i][j].percentage = 100;
                bms[i][j].percentage = 100;
            }
        }

        for (i = 0; i < NUMBER_OF_CHEATS; i++) {
            cheats[i].activated = 0;
        }

        for (i = 0; i < 40; i++) {
            for (j = 0; j < 12; j++) {
                if (mission_cars_available[i][j].available == 0) {
                    mission_cars_available[i][j].available = 1;
                }
            }
        }
        for (i = 0; i < 40; i++) {
            for (j = 0; j < 20; j++) {
                if (bonus_cars_available[i][j].available == 0) {
                    bonus_cars_available[i][j].available = 1;
                }
            }
        }
    }

    if ((pad0->paddata_db & SCE_PADRdown) || l3_button_a) {
        Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
        switch (cheats[cheat_index].activated) {
        case 1:
            cheats[cheat_index].activated = 0;
            break;
        case 0:
            cheats[cheat_index].activated = 1;
            FRONT_checkcheats(cheat_index);
            break;
        }
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 10; j++) {
            x_pos = i * 275 + 37;
            y_pos = j * 28 + 166;

            temp = j + i * 10;

            if (temp == cheat_index) {
                SS_NuRndrRect2di_480(x_pos * 16, y_pos / 2 * 16, 4096, 256, 0x80808080, materials[CHEAT_BAR_ON]);
            } else if (cheats[temp].activated == 0 || cheats[temp].activated == 1) {
                SS_NuRndrRect2di_480(x_pos * 16, y_pos / 2 * 16, 4096, 256, 0x80808080, materials[CHEAT_BAR_OFF]);
            } else if (cheats[temp].activated == -1) {
                SS_NuRndrRect2di_480(x_pos * 16, y_pos / 2 * 16, 4096, 256, 0x80808080, materials[CHEAT_BAR_LOCKED]);
            }
            y_height = (short) (j * 26.2f + 158.0f) / 2.0f * 16.0f;

            if (start_transition > 25) {
                if (temp < 10) {
                    if (temp == cheat_index) {
                        if (cheats[temp].activated == 1) {
                            FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_ON].ptr, 13, 928, y_height, 0x80808080, CENTRE);
                        }
                        if (cheats[temp].activated == 0) {
                            FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_OFF].ptr, 13, 928, y_height, 0x80808080, CENTRE);
                        }
                        if (cheats[temp].activated != -1) {
                            FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 2816, y_height,
                                    0x80808080, CENTRE);
                        } else {
                            FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 2816, y_height,
                                    yellow_colour, CENTRE);
                        }
                    } else if (cheats[temp].activated == 1) {
                        FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_ON].ptr, 12, 928, y_height, 0x80808080, CENTRE);
                        FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 2816, y_height,
                                0x80808080, CENTRE);
                    } else if (cheats[temp].activated == 0) {
                        FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_OFF].ptr, 12, 928, y_height, yellow_colour, CENTRE);
                        FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 2816, y_height,
                                yellow_colour, CENTRE);
                    } else {
                        FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 2816, y_height,
                                yellow_colour, CENTRE);
                    }
                    continue;
                }

                if (temp == cheat_index) {
                    if (cheats[temp].activated == 1) {
                        FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_ON].ptr, 12, 5328, y_height, 0x80808080, CENTRE);
                    }
                    if (cheats[temp].activated == 0) {
                        FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_OFF].ptr, 12, 5328, y_height, 0x80808080, CENTRE);
                    }
                    if (cheats[temp].activated != -1) {
                        FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 7248, y_height,
                                0x80808080, CENTRE);
                    } else {
                        FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 7248, y_height,
                                yellow_colour, CENTRE);
                    }
                    continue;
                }

                if (cheats[temp].activated == 1) {
                    FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_ON].ptr, 12, 5328, y_height, 0x80808080, CENTRE);
                    FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 7248, y_height, 0x80808080,
                            CENTRE);
                } else if (cheats[temp].activated == 0) {
                    FONT_WriteStringFlash(text_ptrs[TEXT_CHEAT_OFF].ptr, 12, 5328, y_height, yellow_colour, CENTRE);
                    FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 7248, y_height, yellow_colour,
                            CENTRE);
                } else {
                    FONT_WriteStringFlash(text_ptrs[cheats[temp].title_of_cheat].ptr, 13, 7248, y_height, yellow_colour,
                            CENTRE);
                }
            }
        }
    }
}

/*
================
FRONT_A_DrawLoadingScreen

Draws the page that is seen while a mission is loaded: its picture and name, what it is about, and the second
task; for two players the game's rules.
================
*/
void FRONT_A_DrawLoadingScreen(void)
{
    short left_alignment = 255;
    short temp_piccy_to_show;
    short temp;
    int y_index;

    FRONT_A_DrawRedBarsInBackground();
    FRONT_A_DrawScrollingCity(112, 6, 0);

    FRONT_A_DrawLensFlare(7);

    SS_NuRndrRect2di_480(3840, 0, 64, 2800, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRect2di_480(0, 2800, 10240, 32, 0x80808080, materials[MAT_EGDE]);

    if (TWO_PLAYER) {
        SS_NuRndrRect2di_480(-256, 960, 4800, 2400, 0x80808080, materials[SILLOUETTE_A3]);
        SS_NuRndrRectUV2di_480(left_alignment * 16, 320, uvs_4[TWO_PLAYERS_BIG].width * 16,
                uvs_4[TWO_PLAYERS_BIG].height * 16, uvs_4[TWO_PLAYERS_BIG].x1, uvs_4[TWO_PLAYERS_BIG].y1,
                uvs_4[TWO_PLAYERS_BIG].x2, uvs_4[TWO_PLAYERS_BIG].y2, 0x80808080, materials[ALL_TEXT]);
        SS_NuRndrRectUV2di_480(left_alignment * 16, 640, uvs_7[FREE_CHASE2 + two_player_game].width * 16,
                uvs_7[FREE_CHASE2 + two_player_game].height * 16, uvs_7[FREE_CHASE2 + two_player_game].x1,
                uvs_7[FREE_CHASE2 + two_player_game].y1, uvs_7[FREE_CHASE2 + two_player_game].x2,
                uvs_7[FREE_CHASE2 + two_player_game].y2, yellow_colour, materials[TWO_PLAYER_MISSION_NAMES]);

        y_index = MULTI_mission;

        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, (left_alignment - 2) * 16, 944,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, (left_alignment + 2) * 16, 944,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, (left_alignment - 2) * 16, 976,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, (left_alignment + 2) * 16, 976,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[two_player_description[y_index]].ptr, 13, left_alignment * 16, 960, 0x80808080,
                LEFT_JUSTIFY, 320, 10);
    } else {
        // the bonus missions have the pictures of the others
        if (SNDMAN_Mission_Level >= 20) {
            temp_piccy_to_show = SNDMAN_Mission_Level - 20;
        } else {
            temp_piccy_to_show = SNDMAN_Mission_Level;
        }
        if (temp_piccy_to_show < 10) {
            SS_NuRndrRect2di_480(-256, 960, 4800, 2400, 0x80808080, materials[SILLOUETTE_A1 + temp_piccy_to_show]);
            SS_NuRndrRectUV2di_480(left_alignment * 16, 320, uvs_4[DRAGON_ADVENTURE_BIG].width * 16,
                    uvs_4[DRAGON_ADVENTURE_BIG].height * 16, uvs_4[DRAGON_ADVENTURE_BIG].x1,
                    uvs_4[DRAGON_ADVENTURE_BIG].y1, uvs_4[DRAGON_ADVENTURE_BIG].x2, uvs_4[DRAGON_ADVENTURE_BIG].y2,
                    0x80808080, materials[ALL_TEXT]);

            // for a bonus mission this reads behind the table, but temp is replaced below
            temp = ams[SNDMAN_Mission_Level][0].mission_index;
        }
        if (temp_piccy_to_show >= 10) {
            SS_NuRndrRect2di_480(-160, 800, 4800, 2400, 0x80808080, materials[SILLOUETTE_A1 + temp_piccy_to_show]);
            SS_NuRndrRectUV2di_480(left_alignment * 16, 320, uvs_4[SPY_STORY_BIG].width * 16,
                    uvs_4[SPY_STORY_BIG].height * 16, uvs_4[SPY_STORY_BIG].x1, uvs_4[SPY_STORY_BIG].y1,
                    uvs_4[SPY_STORY_BIG].x2, uvs_4[SPY_STORY_BIG].y2, 0x80808080, materials[ALL_TEXT]);

            temp = bms[SNDMAN_Mission_Level - 10][0].mission_index;
        }

        if (SNDMAN_Mission_Level < 20) {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 640, uvs_4[temp].width * 16, uvs_4[temp].height * 16,
                    uvs_4[temp].x1, uvs_4[temp].y1, uvs_4[temp].x2, uvs_4[temp].y2, yellow_colour, materials[ALL_TEXT]);
        } else {
            temp = temp_mission_ptr->mission_index;

            SS_NuRndrRectUV2di_480(left_alignment * 16, 640, uvs_8[temp].width * 16, uvs_8[temp].height * 16,
                    uvs_8[temp].x1, uvs_8[temp].y1, uvs_8[temp].x2, uvs_8[temp].y2, yellow_colour,
                    materials[BONUS_MISSION_NAMES]);
        }

        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, (left_alignment - 2) * 16, 944,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, (left_alignment + 2) * 16, 944,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, (left_alignment - 2) * 16, 976,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, (left_alignment + 2) * 16, 976,
                0x40000A37, LEFT_JUSTIFY, 320, 10);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, left_alignment * 16, 960,
                0x80808080, LEFT_JUSTIFY, 320, 10);

        if (language == 1) {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 2960, (uvs_4[SUB_MISSION].width + 32) * 16,
                    uvs_4[SUB_MISSION].height * 16, uvs_4[SUB_MISSION].x1, uvs_4[SUB_MISSION].y1,
                    uvs_4[SUB_MISSION].x2 + 0.125f, uvs_4[SUB_MISSION].y2, 0x80808080, materials[ALL_TEXT]);
        } else {
            SS_NuRndrRectUV2di_480(left_alignment * 16, 2912, uvs_4[SUB_MISSION].width * 16,
                    uvs_4[SUB_MISSION].height * 16, uvs_4[SUB_MISSION].x1, uvs_4[SUB_MISSION].y1, uvs_4[SUB_MISSION].x2,
                    uvs_4[SUB_MISSION].y2, 0x80808080, materials[ALL_TEXT]);
        }

        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13, (left_alignment - 2) * 16,
                2944, 0x40000A37, LEFT_JUSTIFY, 300, 11);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13, (left_alignment + 2) * 16,
                2944, 0x40000A37, LEFT_JUSTIFY, 300, 11);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13, (left_alignment - 2) * 16,
                2976, 0x40000A37, LEFT_JUSTIFY, 300, 11);
        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13, (left_alignment + 2) * 16,
                2976, 0x40000A37, LEFT_JUSTIFY, 300, 11);

        FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13, left_alignment * 16, 2960,
                0x80808080, LEFT_JUSTIFY, 300, 11);
    }

    FRONT_A_DrawBorders();

    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = -30;
    } else if (language == 2) {
        lang_offset = 20;
    }

    SS_NuRndrRect2di_480(9600, (lang_offset + 150) * 16, 512, 2048, 0x80808080, materials[LOADING_WORD]);
}

/*
================
FRONT_A_DrawRedBarsInBackground

Draws the two red pictures behind all menus, which move slowly up and down.
================
*/
void FRONT_A_DrawRedBarsInBackground(void)
{
    float temp1;
    float temp2;
    float movement1;
    float movement2;

    // every 30 frames another speed, one bar up and the other down
    if (SS_clock % 30 == 0) {
        switch (negative_flag) {
        case 0:
            temp1 = -SSRandFloat();
            temp2 = SSRandFloat();
            negative_flag = 1;
            break;
        case 1:
            temp1 = SSRandFloat();
            temp2 = -SSRandFloat();
            negative_flag = 0;
            break;
        }

        movement1 = temp1 * 20.0f * 16.0f;
        movement2 = temp2 * 20.0f * 16.0f;
        step1 = movement1 / 30.0f;
        step2 = movement2 / 30.0f;
    }

    // they stay between -1920 and -320, so the tests for -20 are always true
    if (y_pos1 <= -20 && y_pos1 >= -1920) {
        y_pos1 = y_pos1 + step1;
    }
    if (y_pos2 <= -20 && y_pos2 >= -1920) {
        y_pos2 = y_pos2 + step2;
    }
    if (y_pos1 > -320) {
        y_pos1 = -336;
    }
    if (y_pos1 < -1920) {
        y_pos1 = -1904;
    }
    if (y_pos2 > -320) {
        y_pos2 = -336;
    }
    if (y_pos2 < -1920) {
        y_pos2 = -1904;
    }

    SS_NuRndrRect2di(0, y_pos1 / 2, 10240, 4800, 0x80808064, materials[MAT_RED_1]);
    SS_NuRndrRect2di(0, y_pos2 / 2, 10240, 4800, 0x40808064, materials[MAT_RED_2]);
}

/*
================
FRONT_A_DrawBorders

Draws the frame around the menus with its four corners.
================
*/
void FRONT_A_DrawBorders(void)
{
    NuRndrRect2di(0, 0, 10240, 160, 0x80808080, materials[MAT_EGDE]);
    NuRndrRect2di(0, 3424, 10240, 160, 0x80808080, materials[MAT_EGDE]);
    NuRndrRect2di(0, 0, 336, 4096, 0x80808080, materials[MAT_EGDE]);
    NuRndrRect2di(9280, 0, 960, 4096, 0x80808080, materials[MAT_EGDE]);
    SS_NuRndrRectUV2di_480(0, 0, 1024, 512, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, materials[MAT_CORNER]);
    SS_NuRndrRectUV2di_480(0, 3328, 1024, 512, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080, materials[MAT_CORNER]);
    SS_NuRndrRectUV2di_480(8576, 0, 1024, 512, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, materials[MAT_CORNER]);
    SS_NuRndrRectUV2di_480(8576, 3328, 1024, 512, 1.0f, 1.0f, 0.0f, 0.0f, 0x80808080, materials[MAT_CORNER]);
}

/*
================
FRONT_A_DrawButtons

Draws the column at the right edge that says what the buttons do, as far as they do something in this menu.
================
*/
void FRONT_A_DrawButtons(void)
{
    // the picture holds the texts for select, back and so on, one below the other; its height decides which are seen,
    // and a plain rectangle covers the others
    if (SS_game_state == FE_LOAD_LOOP || SS_game_state == FE_SAVE_LOOP || SS_game_state == FE_FORMAT_MEMORY_CARD_LOOP
            || SS_game_state == FE_AFTER_MEMORY_CARD_CHECK) {
        if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED
                || FE_Memory_Card == SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT
                || FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME
                || FE_Memory_Card == SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT) {
            if (language == 0) {
                lang_offset = 0;
            } else if (language == 1) {
                lang_offset = 6;
            } else if (language == 2) {
                lang_offset = 0;
            }
            SS_NuRndrRect2di_480(9552, (lang_offset - 35) * 16, 512, 4096, 0x80808080, materials[SELECT_BACK]);

            if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT
                    || FE_Memory_Card == SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT) {
                if (language == 0) {
                    lang_offset = 0;
                }
                if (language == 1) {
                    lang_offset = -50;
                }
                if (language == 2) {
                    lang_offset = -10;
                }
                SS_NuRndrRect2di_480(9552, 0, 512, (lang_offset + 150) * 16, 0, NULL);
            }
        } else {
            if (language == 0) {
                lang_offset = 23;
            } else if (language == 1) {
                lang_offset = 85;
            } else if (language == 2) {
                lang_offset = 35;
            }
            NuRndrRect2di(9552, lang_offset * 16, 512, 4096, 0x80808080, materials[SELECT_BACK]);
            NuRndrRect2di(9552, 3360, 512, 2048, 0, NULL);
        }

        return;
    }

    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 6;
    } else if (language == 2) {
        lang_offset = 0;
    }
    SS_NuRndrRect2di_480(9552, (lang_offset - 35) * 16, 512, 4096, 0x80808080, materials[SELECT_BACK]);

    if (SS_game_state == FE_LEGAL_AND_START) {
        NuRndrRect2di(9552, 1280, 512, 960, 0x80808080, materials[MAT_EGDE]);
    }
}

/*
================
FRONT_A_DrawSelectForPause

Draws the column of FRONT_A_DrawButtons for the pause menu, from a picture that is always in memory.
================
*/
void FRONT_A_DrawSelectForPause(void)
{
    if (language == 0) {
        lang_offset = 0;
    } else if (language == 1) {
        lang_offset = 6;
    } else if (language == 2) {
        lang_offset = 0;
    }
    SS_NuRndrRect2di_480(9552, (lang_offset - 35) * 16, 512, 4096, 0x80808080, select_material);
    NuRndrRect2di(9552, 1280, 512, 960, 0x80000000, NULL);
}

/*
================
FRONT_A_DrawAnimatingSillouettes

Draws a picture of a mission on the first menu, and takes the next one after 120 frames: A1, B1, A2, B2 and so
on up to B5, then A1 again.
================
*/
void FRONT_A_DrawAnimatingSillouettes(void)
{
    short image_to_show;

    if (SS_clock % 120 == 0) {
        sillouette_number++;
    }
    if (sillouette_number == 10) {
        sillouette_number = 0;
    }

    if (sillouette_number % 2 == 0) {
        image_to_show = SILLOUETTE_A1 + sillouette_number / 2;
    }
    if (sillouette_number % 2 == 1) {
        image_to_show = SILLOUETTE_B1 + (sillouette_number - 1) / 2;
    }
    SS_NuRndrRect2di_480(384, 912, 4915, 2457, 0x80000000, materials[image_to_show]);
}

/*
================
FRONT_A_DrawPercentage

Draws a number from 1 to 100 with a percent sign, in yellow. Nothing in this release calls it.
================
*/
void FRONT_A_DrawPercentage(int number, int x_position, int y_position)
{
    short temp_number;
    short width1;
    short width2;

    if (number == -1) {
        // nothing under this test in the release
    }

    if (number == 100) {
        SS_NuRndrRectUV2di_480(x_position, y_position, uvs_3[0].width * 16, uvs_3[0].height * 16, uvs_3[0].x1,
                uvs_3[0].y1, uvs_3[0].x2, uvs_3[0].y2, yellow_colour, materials[MISSION_NUMBERS]);
        SS_NuRndrRectUV2di_480(x_position + 112, y_position, uvs_3[9].width * 16, uvs_3[9].height * 16, uvs_3[9].x1,
                uvs_3[9].y1, uvs_3[9].x2, uvs_3[9].y2, yellow_colour, materials[MISSION_NUMBERS]);
        SS_NuRndrRectUV2di_480(x_position + 272, y_position, uvs_3[9].width * 16, uvs_3[9].height * 16, uvs_3[9].x1,
                uvs_3[9].y1, uvs_3[9].x2, uvs_3[9].y2, yellow_colour, materials[MISSION_NUMBERS]);
        SS_NuRndrRectUV2di_480(x_position + 432, y_position, uvs_3[10].width * 16, uvs_3[10].height * 16, uvs_3[10].x1,
                uvs_3[10].y1, uvs_3[10].x2, uvs_3[10].y2, yellow_colour, materials[MISSION_NUMBERS]);
    }

    if (number >= 10 && number < 100) {
        x_position += 64;
        temp_number = (short) number / 10;

        SS_NuRndrRectUV2di_480(x_position, y_position, uvs_3[temp_number - 1].width * 16,
                uvs_3[temp_number - 1].height * 16, uvs_3[temp_number - 1].x1, uvs_3[temp_number - 1].y1,
                uvs_3[temp_number - 1].x2, uvs_3[temp_number - 1].y2, yellow_colour, materials[MISSION_NUMBERS]);

        width1 = uvs_3[temp_number - 1].width;
        temp_number *= 10;
        temp_number = number - temp_number;
        if (temp_number == 0) {
            temp_number = 10;
        }
        SS_NuRndrRectUV2di_480(width1 * 16 + x_position, y_position, uvs_3[temp_number - 1].width * 16,
                uvs_3[temp_number - 1].height * 16, uvs_3[temp_number - 1].x1, uvs_3[temp_number - 1].y1,
                uvs_3[temp_number - 1].x2, uvs_3[temp_number - 1].y2, yellow_colour, materials[MISSION_NUMBERS]);

        width2 = uvs_3[temp_number - 1].width;
        SS_NuRndrRectUV2di_480((width1 + width2) * 16 + x_position, y_position, uvs_3[10].width * 16,
                uvs_3[10].height * 16, uvs_3[10].x1, uvs_3[10].y1, uvs_3[10].x2, uvs_3[10].y2, yellow_colour,
                materials[MISSION_NUMBERS]);
    }

    if (number < 10 && number > 0) {
        x_position += 128;

        SS_NuRndrRectUV2di_480(x_position, y_position, uvs_3[number - 1].width * 16, uvs_3[number - 1].height * 16,
                uvs_3[number - 1].x1, uvs_3[number - 1].y1, uvs_3[number - 1].x2, uvs_3[number - 1].y2, yellow_colour,
                materials[MISSION_NUMBERS]);

        width1 = uvs_3[number - 1].width;
        SS_NuRndrRectUV2di_480(width1 * 16 + x_position, y_position, uvs_3[10].width * 16, uvs_3[10].height * 16,
                uvs_3[10].x1, uvs_3[10].y1, uvs_3[10].x2, uvs_3[10].y2, yellow_colour, materials[MISSION_NUMBERS]);
    }
}

/*
================
FRONT_A_DrawScrollingCity

Draws the skyline that moves to the left, four pictures one behind the other, and with reflect 1 its
reflection below. y_position is in lines, speed in sixteenths of a pixel for a frame.
================
*/
void FRONT_A_DrawScrollingCity(short y_position, short speed, u_char reflect)
{
    scrolling_city_scape1 -= speed;
    scrolling_city_scape2 -= speed;
    scrolling_city_scape3 -= speed;
    scrolling_city_scape4 -= speed;

    if (scrolling_city_scape1 < -8192) {
        scrolling_city_scape1 = scrolling_city_scape4 + 8192;
    }
    if (scrolling_city_scape2 < -8192) {
        scrolling_city_scape2 = scrolling_city_scape1 + 8192;
    }
    if (scrolling_city_scape3 < -8192) {
        scrolling_city_scape3 = scrolling_city_scape2 + 8192;
    }
    if (scrolling_city_scape4 < -8192) {
        scrolling_city_scape4 = scrolling_city_scape3 + 8192;
    }

    if (scrolling_city_scape1 <= 10240 && scrolling_city_scape1 >= -8192) {
        SS_NuRndrRect2di_480(scrolling_city_scape1, y_position * 16, 8192, 1024, 0x80808064,
                materials[CITY_BACKGROUND_1]);
    }
    if (scrolling_city_scape2 <= 10240 && scrolling_city_scape2 >= -8192) {
        SS_NuRndrRect2di_480(scrolling_city_scape2, y_position * 16, 8192, 1024, 0x80808064,
                materials[CITY_BACKGROUND_2]);
    }
    if (scrolling_city_scape3 <= 10240 && scrolling_city_scape3 >= -8192) {
        SS_NuRndrRect2di_480(scrolling_city_scape3, y_position * 16, 8192, 1024, 0x80808064,
                materials[CITY_BACKGROUND_3]);
    }
    if (scrolling_city_scape4 <= 10240 && scrolling_city_scape4 >= -8192) {
        SS_NuRndrRect2di_480(scrolling_city_scape4, y_position * 16, 8192, 1024, 0x80808064,
                materials[CITY_BACKGROUND_4]);
    }
    if (reflect == 1) {
        if (scrolling_city_scape1 <= 10240 && scrolling_city_scape1 >= -8192) {
            SS_NuRndrRect2di_480(scrolling_city_scape1, (y_position + 64) * 16, 8192, 1024, 0x80808064,
                    materials[REFLECT_CITY_1]);
        }
        if (scrolling_city_scape2 <= 10240 && scrolling_city_scape2 >= -8192) {
            SS_NuRndrRect2di_480(scrolling_city_scape2, (y_position + 64) * 16, 8192, 1024, 0x80808064,
                    materials[REFLECT_CITY_2]);
        }
        if (scrolling_city_scape3 <= 10240 && scrolling_city_scape3 >= -8192) {
            SS_NuRndrRect2di_480(scrolling_city_scape3, (y_position + 64) * 16, 8192, 1024, 0x80808064,
                    materials[REFLECT_CITY_3]);
        }
        if (scrolling_city_scape4 <= 10240 && scrolling_city_scape4 >= -8192) {
            SS_NuRndrRect2di_480(scrolling_city_scape4, (y_position + 64) * 16, 8192, 1024, 0x80808064,
                    materials[REFLECT_CITY_4]);
        }
    }
}

/*
================
FRONT_A_DrawLensFlare

Draws a light and the spots that it leaves in the lens. centre_of_lens, 1 to 7, says where: every menu has its
own place.
================
*/
void FRONT_A_DrawLensFlare(short centre_of_lens)
{
    short i;
    int position_x;
    int position_y;
    NUVEC vec1;
    NUVEC vec2;
    float new_distance;
    float new_scale_x;
    float new_scale_y;

    if (last_centre_of_lens != centre_of_lens) {
        do_once = 1;
        last_centre_of_lens = centre_of_lens;
    }

    // the places for each menu; only that of lens_flare[0] is used below
    if (centre_of_lens == 1 && do_once == 1) {
        lens_flare[0].x_position = 448.0f;
        lens_flare[0].y_position = 384;
        lens_flare[1].x_position = 6992.0f;
        lens_flare[1].y_position = 2384;
        lens_flare[2].x_position = 5232.0f;
        lens_flare[2].y_position = 2704;
        lens_flare[3].x_position = 5904.0f;
        lens_flare[3].y_position = 2640;
        lens_flare[4].x_position = 1328.0f;
        lens_flare[4].y_position = 2256;
        lens_flare[5].x_position = 5776.0f;
        lens_flare[5].y_position = 2048;
        lens_flare[6].x_position = 6352.0f;
        lens_flare[6].y_position = 2592;
        lens_flare[7].x_position = 3920.0f;
        lens_flare[7].y_position = 2480;
        lens_flare[8].x_position = 6000.0f;
        lens_flare[8].y_position = 2384;
        lens_flare[9].x_position = 3584.0f;
        lens_flare[9].y_position = 2240;
        lens_flare[10].x_position = 3760.0f;
        lens_flare[10].y_position = 2592;
        lens_flare[11].x_position = 4512.0f;
        lens_flare[11].y_position = 2592;

        do_once = 0;
    }
    if (centre_of_lens == 2 && do_once == 1) {
        lens_flare[0].x_position = 5584.0f;
        lens_flare[0].y_position = 256;
        lens_flare[1].x_position = 12240.0f;
        lens_flare[1].y_position = 2064;
        lens_flare[2].x_position = 10480.0f;
        lens_flare[2].y_position = 2384;
        lens_flare[3].x_position = 11152.0f;
        lens_flare[3].y_position = 2320;
        lens_flare[4].x_position = 6576.0f;
        lens_flare[4].y_position = 1936;
        lens_flare[5].x_position = 11024.0f;
        lens_flare[5].y_position = 1728;
        lens_flare[6].x_position = 11600.0f;
        lens_flare[6].y_position = 2272;
        lens_flare[7].x_position = 9168.0f;
        lens_flare[7].y_position = 2160;
        lens_flare[8].x_position = 11248.0f;
        lens_flare[8].y_position = 2064;
        lens_flare[9].x_position = 8832.0f;
        lens_flare[9].y_position = 1920;
        lens_flare[10].x_position = 9008.0f;
        lens_flare[10].y_position = 2272;
        lens_flare[11].x_position = 9760.0f;
        lens_flare[11].y_position = 2272;

        do_once = 0;
    }
    if (centre_of_lens == 3 && do_once == 1) {
        lens_flare[0].x_position = -560.0f;
        lens_flare[0].y_position = 224;
        lens_flare[1].x_position = 6096.0f;
        lens_flare[1].y_position = 2384;
        lens_flare[2].x_position = 4336.0f;
        lens_flare[2].y_position = 2704;
        lens_flare[3].x_position = 5008.0f;
        lens_flare[3].y_position = 2640;
        lens_flare[4].x_position = 432.0f;
        lens_flare[4].y_position = 2256;
        lens_flare[5].x_position = 4880.0f;
        lens_flare[5].y_position = 2048;
        lens_flare[6].x_position = 5456.0f;
        lens_flare[6].y_position = 2592;
        lens_flare[7].x_position = 3024.0f;
        lens_flare[7].y_position = 2480;
        lens_flare[8].x_position = 5104.0f;
        lens_flare[8].y_position = 2384;
        lens_flare[9].x_position = 2688.0f;
        lens_flare[9].y_position = 2240;
        lens_flare[10].x_position = 2864.0f;
        lens_flare[10].y_position = 2592;
        lens_flare[11].x_position = 3616.0f;
        lens_flare[11].y_position = 2592;

        do_once = 0;
    }
    if (centre_of_lens == 4 && do_once == 1) {
        lens_flare[0].x_position = 5360.0f;
        lens_flare[0].y_position = 0;
        lens_flare[1].x_position = 11904.0f;
        lens_flare[1].y_position = 2544;
        lens_flare[2].x_position = 10144.0f;
        lens_flare[2].y_position = 2864;
        lens_flare[3].x_position = 10816.0f;
        lens_flare[3].y_position = 2800;
        lens_flare[4].x_position = 6240.0f;
        lens_flare[4].y_position = 2416;
        lens_flare[5].x_position = 10688.0f;
        lens_flare[5].y_position = 2208;
        lens_flare[6].x_position = 11264.0f;
        lens_flare[6].y_position = 2752;
        lens_flare[7].x_position = 8832.0f;
        lens_flare[7].y_position = 2640;
        lens_flare[8].x_position = 10912.0f;
        lens_flare[8].y_position = 2544;
        lens_flare[9].x_position = 8496.0f;
        lens_flare[9].y_position = 2400;
        lens_flare[10].x_position = 8672.0f;
        lens_flare[10].y_position = 2752;
        lens_flare[11].x_position = 9424.0f;
        lens_flare[11].y_position = 2752;

        do_once = 0;
    }
    if (centre_of_lens == 5 && do_once == 1) {
        lens_flare[0].x_position = 4800.0f;
        lens_flare[0].y_position = 176;
        lens_flare[1].x_position = 11456.0f;
        lens_flare[1].y_position = 2384;
        lens_flare[2].x_position = 9696.0f;
        lens_flare[2].y_position = 2704;
        lens_flare[3].x_position = 10368.0f;
        lens_flare[3].y_position = 2640;
        lens_flare[4].x_position = 5792.0f;
        lens_flare[4].y_position = 2256;
        lens_flare[5].x_position = 10240.0f;
        lens_flare[5].y_position = 2048;
        lens_flare[6].x_position = 10816.0f;
        lens_flare[6].y_position = 2592;
        lens_flare[7].x_position = 8384.0f;
        lens_flare[7].y_position = 2480;
        lens_flare[8].x_position = 10464.0f;
        lens_flare[8].y_position = 2384;
        lens_flare[9].x_position = 8048.0f;
        lens_flare[9].y_position = 2240;
        lens_flare[10].x_position = 8224.0f;
        lens_flare[10].y_position = 2592;
        lens_flare[11].x_position = 8976.0f;
        lens_flare[11].y_position = 2592;

        do_once = 0;
    }

    if (centre_of_lens == 6 && do_once == 1) {
        lens_flare[0].x_position = 4640.0f;
        lens_flare[0].y_position = -1120;
        lens_flare[1].x_position = 11456.0f;
        lens_flare[1].y_position = 2384;
        lens_flare[2].x_position = 9696.0f;
        lens_flare[2].y_position = 2704;
        lens_flare[3].x_position = 10368.0f;
        lens_flare[3].y_position = 2640;
        lens_flare[4].x_position = 5792.0f;
        lens_flare[4].y_position = 2256;
        lens_flare[5].x_position = 10240.0f;
        lens_flare[5].y_position = 2048;
        lens_flare[6].x_position = 10816.0f;
        lens_flare[6].y_position = 2592;
        lens_flare[7].x_position = 8384.0f;
        lens_flare[7].y_position = 2480;
        lens_flare[8].x_position = 10464.0f;
        lens_flare[8].y_position = 2384;
        lens_flare[9].x_position = 8048.0f;
        lens_flare[9].y_position = 2240;
        lens_flare[10].x_position = 8224.0f;
        lens_flare[10].y_position = 2592;
        lens_flare[11].x_position = 8976.0f;
        lens_flare[11].y_position = 2592;

        do_once = 0;
    }
    if (centre_of_lens == 7 && do_once == 1) {
        lens_flare[0].x_position = -400.0f;
        lens_flare[0].y_position = 224;
        lens_flare[1].x_position = 6096.0f;
        lens_flare[1].y_position = 2384;
        lens_flare[2].x_position = 4336.0f;
        lens_flare[2].y_position = 2704;
        lens_flare[3].x_position = 5008.0f;
        lens_flare[3].y_position = 2640;
        lens_flare[4].x_position = 432.0f;
        lens_flare[4].y_position = 2256;
        lens_flare[5].x_position = 4880.0f;
        lens_flare[5].y_position = 2048;
        lens_flare[6].x_position = 5456.0f;
        lens_flare[6].y_position = 2592;
        lens_flare[7].x_position = 3024.0f;
        lens_flare[7].y_position = 2480;
        lens_flare[8].x_position = 5104.0f;
        lens_flare[8].y_position = 2384;
        lens_flare[9].x_position = 2688.0f;
        lens_flare[9].y_position = 2240;
        lens_flare[10].x_position = 2864.0f;
        lens_flare[10].y_position = 2592;
        lens_flare[11].x_position = 3616.0f;
        lens_flare[11].y_position = 2592;

        do_once = 0;
    }

    // the middle of the lens
    if (centre_of_lens == 1) {
        position_x = 2520;
        position_y = 2970;
    }
    if (centre_of_lens == 2) {
        position_x = 7776;
        position_y = 2896;
    }
    if (centre_of_lens == 3) {
        position_x = 1760;
        position_y = 2800;
    }
    if (centre_of_lens == 4) {
        position_x = 7792;
        position_y = 2576;
    }
    if (centre_of_lens == 5) {
        position_x = 6992;
        position_y = 2704;
    }
    if (centre_of_lens == 6) {
        position_x = 7136;
        position_y = 1456;
    }
    if (centre_of_lens == 7) {
        position_x = 1920;
        position_y = 2800;
    }

    if (ideal_rotation > test_angle) {
        lens_counter += 1.0f;
    }

    if (oscillate < 495.0f) {
        oscillate += lens_speed;
    } else {
        oscillate = 135.0f;
    }

    lens_scale_x = 1.0f;
    lens_scale_y = 1.0f;

    // The spots swing from side to side. While a mission is loaded, and under a question about the memory card, only
    // the light is seen. test_angle and oscillate are in degrees; 182 is one degree of a circle of 0x10000
    if ((SS_game_state != LOAD_THREAD_LOAD && SS_game_state != FE_SAVE_LOOP)
            || (SS_game_state == FE_SAVE_LOOP && FE_Memory_Card != SAVEGAME_MEMORY_CARD_IS_UNFORMATTED
            && FE_Memory_Card != SAVEGAME_PREVIOUS_SAVEGAME)) {
        for (i = 11; i > 0; i--) {
            new_distance = lens_flare[i].distance_x * lens_distance_multiplier;
            new_scale_x = lens_flare[i].scale_x * lens_scale_x;
            new_scale_y = lens_flare[i].scale_y * lens_scale_y;

            vec1.x = new_distance * SIN16(oscillate * 182.0f) + new_scale_x / 2.0f;

            vec1.y = lens_flare[i].distance_y + new_scale_y / 2.0f;
            vec1.z = 0.0f;

            NuVecRotateZ(&vec2, &vec1, test_angle * 182);
            vec2.x = position_x + vec2.x - new_scale_x / 2.0f;
            vec2.y = position_y + vec2.y - new_scale_y / 2.0f;

            SS_NuRndrRect2di_480((int) vec2.x, (int) (vec2.y / 2.0f), (int) new_scale_x, (int) (new_scale_y / 2.0f),
                    0x80808080, materials[MAT_LENS_1 + i]);
        }
    }

    SS_NuRndrRect2di_480((int) lens_flare[0].x_position, lens_flare[0].y_position / 2, lens_flare[0].scale_x,
            lens_flare[0].scale_y / 2, 0x80808080, materials[MAT_LENS_1]);
}

/*
================
FRONT_A_Transition

Draws one frame of the change between two menus: MAT_EGDE over the whole screen, and a picture that gets
smaller, another one each time. Counts start_transition up; from 26 on nobody calls it.
================
*/
void FRONT_A_Transition(void)
{
    short i;
    short width_height;

    SS_NuRndrRect2di_480(0, 0, 10240, 4096, 0x80808080, materials[MAT_EGDE]);

    if (start_transition == 0) {
        ching_counter++;
        if (ching_counter >= 8) {
            ching_counter = 0;
        }
    }

    // one of the pictures CHING_1 to CHING_8: 7 frames large, then smaller and smaller
    if (start_transition < 7) {
        SS_NuRndrRect2di_480(1024, -256, 8192, 4096, 0x80110F54, materials[CHING_1 + ching_counter]);
    }

    if (start_transition >= 7 && start_transition < 21) {
        i = start_transition - 6;
        width_height = 512 - i * 36;

        SS_NuRndrRect2di_480((320 - width_height / 2) * 16, (240 - width_height / 2) / 2 * 16, width_height * 16,
                width_height / 2 * 16, 0x80110F54, materials[CHING_1 + ching_counter]);
    }

    start_transition++;
}
