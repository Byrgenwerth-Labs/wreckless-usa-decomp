// load.c -- loads and releases what the menus and the missions need, and draws the dots that show how far it
// is. Three blocks of memory hold everything: Perm_Scene_Buffer all the time, FE_scene_buffer during the
// menus, multi_scene_buffer during a mission

#include "common.h"

// The levels in the order that they had before: easy, hard and bonus for ten missions of each story
enum {
    a1e = 0, a1h = 1, a1b = 2,
    a2e = 3, a2h = 4, a2b = 5,
    a3e = 6, a3h = 7, a3b = 8,
    a4e = 9, a4h = 10, a4b = 11,
    a5e = 12, a5h = 13, a5b = 14,
    a6e = 15, a6h = 16, a6b = 17,
    a7e = 18, a7h = 19, a7b = 20,
    a8e = 21, a8h = 22, a8b = 23,
    a9e = 24, a9h = 25, a9b = 26,
    a10e = 27, a10h = 28, a10b = 29,
    b1e = 30, b1h = 31, b1b = 32,
    b2e = 33, b2h = 34, b2b = 35,
    b3e = 36, b3h = 37, b3b = 38,
    b4e = 39, b4h = 40, b4b = 41,
    b5e = 42, b5h = 43, b5b = 44,
    b6e = 45, b6h = 46, b6b = 47,
    b7e = 48, b7h = 49, b7b = 50,
    b8e = 51, b8h = 52, b8b = 53,
    b9e = 54, b9h = 55, b9b = 56,
    b10e = 57, b10h = 58, b10b = 59
};

// Their old numbers by the new ones (MISSION_A1_EASY and so on), for the choice of the map. The last one, b2b, is
// missing, but LOAD_Load_Ingame_Specific has a case of its own for that mission
char map2dremap[60] = {
    a1e, a1h, a1b,    // A1
    a6e, a6h, a5b,    // A2
    a10e, a10h, a7b,  // A3
    a3e, a3h, a4e,    // A4
    a9e, a9h, b7b,    // A5
    a7e, a7h, b8b,    // A6
    a5e, a5h, b3b,    // A7
    a2e, a2h, a4b,    // A8
    a3b, a3b, b4b,    // A9
    a8e, a8h, a6b,    // A10
    b1e, b1h, b1b,    // B1
    b2e, b2h, b10b,   // B2
    b5e, b5h, a10b,   // B3
    b6e, b6h, b9b,    // B4
    b3e, b3h, b6b,    // B5
    b4e, b4h, b5b,    // B6
    b7e, b7h, a9b,    // B7
    b8e, b8h, a8b,    // B8
    b9e, b9h, a2b,    // B9
    b10e, b10h        // B10
};
// where the pictures of the menus lie in the file FE_USA.DAT, FE_FR.DAT or FE_GE.DAT, and how long they are. The places
// are worked out by LOAD_Load_Permanent_Structures
MATERIAL_OFFSET_TYPE LOAD_RawFileOffset[NUMBER_OF_USED_MATERIALS] = {
    { 0, 0 },         // MAT_START_PERMANENT_MATERIALS
    { 0, 0 },         // MAT_FONT
    { 0, 0 },         // MAT_ENV_SCREEN
    { 0, 0 },         // MAT_ENV_SCREEN_FRONT
    { 0, 0 },         // MAT_ENV_FILTER_BACK
    { 0, 0 },         // MAT_ENV_CAR_REPLACEMENT
    { 0, 0 },         // MAT_HAZE
    { 0, 0 },         // MAT_BLUR
    { 0, 0 },         // MAT_ADREN
    { 0, 0 },         // MAT_END_PERMANENT_MATERIALS
    { 0, 0 },         // MAT_START_FRONTEND_MATERIALS
    { 0, 34176 },     // MAT_RED_1
    { 0, 34176 },     // MAT_RED_2
    { 0, 16348 },     // MAT_CORNER
    { 0, 2432 },      // MAT_EGDE
    { 0, 17792 },     // SELECT_BACK
    { 0, 9600 },      // LOADING_WORD
    { 0, 66944 },     // SILLOUETTE_A1
    { 0, 66944 },     // SILLOUETTE_A2
    { 0, 66944 },     // SILLOUETTE_A3
    { 0, 66944 },     // SILLOUETTE_A4
    { 0, 66944 },     // SILLOUETTE_A5
    { 0, 66944 },     // SILLOUETTE_A6
    { 0, 66944 },     // SILLOUETTE_A7
    { 0, 66944 },     // SILLOUETTE_A8
    { 0, 66944 },     // SILLOUETTE_A9
    { 0, 66944 },     // SILLOUETTE_A10
    { 0, 66944 },     // SILLOUETTE_B1
    { 0, 66944 },     // SILLOUETTE_B2
    { 0, 66944 },     // SILLOUETTE_B3
    { 0, 66944 },     // SILLOUETTE_B4
    { 0, 66944 },     // SILLOUETTE_B5
    { 0, 66944 },     // SILLOUETTE_B6
    { 0, 66944 },     // SILLOUETTE_B7
    { 0, 66944 },     // SILLOUETTE_B8
    { 0, 66944 },     // SILLOUETTE_B9
    { 0, 66944 },     // SILLOUETTE_B10
    { 0, 263552 },    // ALL_TEXT
    { 0, 132480 },    // CAR_NAMES
    { 0, 132480 },    // CAR_NAMES_EXTRA
    { 0, 263552 },    // TWO_PLAYER_MISSION_NAMES
    { 0, 66944 },     // CITY_BACKGROUND_1
    { 0, 66944 },     // CITY_BACKGROUND_2
    { 0, 66944 },     // CITY_BACKGROUND_3
    { 0, 66944 },     // CITY_BACKGROUND_4
    { 0, 66944 },     // REFLECT_CITY_1
    { 0, 66944 },     // REFLECT_CITY_2
    { 0, 66944 },     // REFLECT_CITY_3
    { 0, 66944 },     // REFLECT_CITY_4
    { 0, 66944 },     // MAT_WRECKLESS_LOGO
    { 0, 66944 },     // LEGAL_MSG
    { 0, 66944 },     // SCENARIO_A_OFF
    { 0, 66944 },     // SCENARIO_A_ON
    { 0, 66944 },     // SCENARIO_B_OFF
    { 0, 66944 },     // SCENARIO_B_ON
    { 0, 5504 },      // AMBULANCE_ICON
    { 0, 5504 },      // AUV_ICON
    { 0, 5504 },      // BIFFA_ICON
    { 0, 5504 },      // BIG4WD_ICON
    { 0, 5504 },      // BIG_TRUCK_ICON
    { 0, 5504 },      // BUBBLE_CAR_ICON
    { 0, 5504 },      // BUGGY_ICON
    { 0, 5504 },      // BUS_ICON
    { 0, 5504 },      // CEMENT_TRUCK_ICON
    { 0, 5504 },      // COUPE1_ICON
    { 0, 5504 },      // COUPE2_ICON
    { 0, 5504 },      // DRAGON_SPL_ICON
    { 0, 5504 },      // LORRY_ICON
    { 0, 5504 },      // MX5_ICON
    { 0, 5504 },      // OBUS_ICON
    { 0, 5504 },      // OLD_TAXI_ICON
    { 0, 5504 },      // POLICE_CAR_ICON
    { 0, 5504 },      // POLICE_VAN_ICON
    { 0, 5504 },      // LAND_ROVER_GREEN_ICON
    { 0, 5504 },      // LAND_ROVER_WHITE_ICON
    { 0, 5504 },      // SEDAN1_ICON
    { 0, 5504 },      // SEDAN2_ICON
    { 0, 5504 },      // SUPERCAR_ICON
    { 0, 5504 },      // SUPERBUGGY_ICON
    { 0, 5504 },      // TANKER_ICON
    { 0, 5504 },      // TAXI_ICON
    { 0, 5504 },      // TIGER_SPL_ICON
    { 0, 5504 },      // TRUCK_ICON
    { 0, 5504 },      // VAN_ICON
    { 0, 5504 },      // VAULT_ICON
    { 0, 5504 },      // YAKUZA_ICON
    { 0, 5504 },      // YELLOW_TAXI_ICON
    { 0, 66944 },     // MAT_LENS_1
    { 0, 2432 },      // MAT_LENS_2
    { 0, 1664 },      // MAT_LENS_3
    { 0, 1664 },      // MAT_LENS_4
    { 0, 17792 },     // MAT_LENS_5
    { 0, 17792 },     // MAT_LENS_6
    { 0, 2432 },      // MAT_LENS_7
    { 0, 5504 },      // MAT_LENS_8
    { 0, 5504 },      // MAT_LENS_9
    { 0, 17792 },     // MAT_LENS_10
    { 0, 2432 },      // MAT_LENS_11
    { 0, 2432 },      // MAT_LENS_12
    { 0, 9600 },      // FE_MEDALS
    { 0, 132480 },    // BONUS_MISSION_NAMES
    { 0, 66944 },     // CHING_1
    { 0, 66944 },     // CHING_2
    { 0, 66944 },     // CHING_3
    { 0, 66944 },     // CHING_4
    { 0, 66944 },     // CHING_5
    { 0, 66944 },     // CHING_6
    { 0, 66944 },     // CHING_7
    { 0, 66944 },     // CHING_8
    { 0, 9600 },      // BIG_BOX_ON
    { 0, 9600 },      // BIG_BOX_OFF
    { 0, 3456 },      // NUMBER_BOX_ON
    { 0, 3456 },      // NUMBER_BOX_OFF
    { 0, 3456 },      // SMALL_BOX_ON
    { 0, 3456 },      // SMALL_BOX_OFF
    { 0, 32768 },     // MISSION_NUMBERS
    { 0, 9600 },      // EASY_HARD
    { 0, 9600 },      // CAR_BIG_BOX_OFF
    { 0, 9600 },      // CAR_BIG_BOX_ON
    { 0, 5504 },      // CAR_SMALL_BOX_OFF
    { 0, 5504 },      // CAR_SMALL_BOX_ON
    { 0, 9600 },      // CAR_SELECT_MENU
    { 0, 2432 },      // CAR_ARROW
    { 0, 9600 },      // OPTIONS_BAR_ON
    { 0, 9600 },      // OPTIONS_BAR_OFF
    { 0, 2432 },      // OPTIONS_STUFF
    { 0, 17792 },     // TWO_PLAYER_BAR_ON
    { 0, 5504 },      // TWO_PLAYER_BAR_OFF
    { 0, 9600 },      // CHEAT_BAR_ON
    { 0, 9600 },      // CHEAT_BAR_OFF
    { 0, 9600 }       // CHEAT_BAR_LOCKED
};
int can_use_terrain_buffer_as_load_buffer = 1;
int ideal_alpha;
short index_to_collide_object[90][74][2];
short index_to_non_collide_object[90][24][2];
VEHICLE_TYPE vehicle[54];
NUPAD *pad0;
NUGSCENE *scene_ptr_a1;
NUGSCENE *bridge_ptr;
NUGSCENE *scene_ptr_sky;
NUGSCENE *scene_ptr_sea;
VARIPTR Perm_Scene_Buffer_Pointer;
char *Perm_Scene_Buffer;
VARIPTR FE_pointer_to_scene_buffer;
VARIPTR pointer_to_scene_buffer;
char *multi_scene_buffer;
char *FE_scene_buffer;
short *collision_buffer;
VARIPTR pointer_to_start_of_city_scene;
VARIPTR pointer_to_end_of_city_scene;
NUGSCENE *special_obj_dataptr[5];
NUHSPECIAL special_obj_objptr[5];
short *collision_ptr_all;
SS_CAMERA_TYPE camera_1;
SS_CAMERA_TYPE camera_2;
SS_CAMERA_TYPE camera_3;
SS_CAMERA_TYPE camera_4;
SS_CAMERA_TYPE zero_dummy_camera;
NUMTL *mat_pad_middle;
NUMTL *mat_pad_corner;
NUMTL *mat_pad_left;
NUMTL *mat_pad_corner_right;
NUMTL *mat_yes_no;
NUGSCENE *rocket_launcher_scene;
NUHSPECIAL rocket_launcher;
u_char collides_already_loaded;
NUGSCENE *fe_cube_scene;
NUMTL *select_material;
NUHSPECIAL arrow_obj;
NUANIMDATA *character_stand_anim_ptr;
NUANIMDATA *character_walk_anim_ptr;
NUGSCENE *collide_objects_ptr[74];
NUGSCENE *trees_ptr;
NUGSCENE *arrow_ptr;
NUGSCENE *red_arrow_ptr;
NUGSCENE *spline_ptr;
VARIPTR CAR_player_car_pointer_to_scene_buffer;
char *SI_TEMP_BUFFER;
VARIPTR SI_TEMP_PTR;
int DEBUG_MemoryLeft;

/*
================
LOAD_Init

Takes the memory for what stays loaded all the time and loads the font.
================
*/
void LOAD_Init(void)
{
    Perm_Scene_Buffer = NuMemAllocFn(6546680, "code/load.c", 356);
    Perm_Scene_Buffer_Pointer.voidptr = Perm_Scene_Buffer;
    FONT_load_font();
}

/*
================
LOAD_LoadingGFX

Loads the pictures that are seen while the game loads: the loading screens of both stories and the legal text
in the language of the game, and the three pictures of the dots.
================
*/
void LOAD_LoadingGFX(void)
{
    if (language == 0) {
        ScenarioA_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\load_a.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        ScenarioB_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\load_b.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        legal_screen = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\englegal.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    } else if (language == 1) {
        ScenarioA_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\frload_a.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        ScenarioB_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\frload_b.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        legal_screen = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\frelegal.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    } else if (language == 2) {
        ScenarioA_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\geload_a.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        ScenarioB_Load = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\geload_b.pnt",
                0, 1, 0, PS2_ZMODE_DISABLED);
        legal_screen = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\gerlegal.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    }
    materials2[MAT_LOAD_BLACK] = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "raw\\ditblack.pnt", 0,
            1, 0, PS2_ZMODE_DISABLED);
    materials2[MAT_LOAD_MIDRED] = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "raw\\ditmid.pnt", 0,
            1, 0, PS2_ZMODE_DISABLED);
    materials2[MAT_LOAD_FULLRED] = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "raw\\ditred.pnt", 0,
            1, 0, PS2_ZMODE_DISABLED);
}

/*
================
LOAD_Load_Permanent_Structures

Loads what stays in memory until the game is switched off: materials, the lens, the cars that aren't loaded
for each mission, most things that can be knocked over, the rocket launcher and the people. Also works out
where each picture of the menus lies in its file, and sets up the cameras.
================
*/
void LOAD_Load_Permanent_Structures(void)
{
    int i;
    int start_pos;

    materials[MAT_COLOUR_REV] = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "raw\\col_rev.pnt", 0,
            1, 0, PS2_ZMODE_DISABLED);
    materials[MAT_BLACK_REV] = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "raw\\bla_rev.pnt", 0, 1,
            0, PS2_ZMODE_DISABLED);

    collision_buffer = Perm_Scene_Buffer_Pointer.voidptr;

    materials[MAT_RESTORE_BRIGHTNESS] = CreateAlphaBlendTextureXY3D(32, 32, "raw\\test32.raw", 0, 2, 0, PS2_ZMODE_CMP,
            24, 0.5f, 10, 31767);
    materials[MAT_REMOVE_BRIGHTNESS] = CreateAlphaBlendTextureXY3D(32, 32, "raw\\test32.raw", 0, 3, 0, PS2_ZMODE_CMP,
            24, 0.5f, 10, 31767);
    materials[MAT_FOG] = CreateAlphaBlendTextureXY3D(32, 32, "raw\\fog.raw", 0, 1, 0, PS2_ZMODE_CMPUPD, 32, 0.5f, 10,
            31768);
    materials[MAT_FOG]->diffuse.r = 0.0f;
    materials[MAT_FOG]->diffuse.g = 0.0f;
    materials[MAT_FOG]->diffuse.b = 0.0f;
    NuMtlUpdate(materials[MAT_FOG]);

    mat_pad_corner_right = CreateAlphaBlendTextureXY(32, 32, "FRONTEND\\LOAD\\PADCORNR.raw", 0, 1, 0,
            PS2_ZMODE_DISABLED, 24);
    mat_pad_corner = CreateAlphaBlendTextureXY(32, 32, "FRONTEND\\LOAD\\PADCORN.raw", 0, 1, 0, PS2_ZMODE_DISABLED, 24);
    mat_pad_middle = CreateAlphaBlendTextureXY(32, 32, "FRONTEND\\LOAD\\PADMID.raw", 0, 1, 0, PS2_ZMODE_DISABLED, 24);
    mat_pad_left = CreateAlphaBlendTextureXY(32, 32, "FRONTEND\\LOAD\\PADLEFT.raw", 0, 1, 0, PS2_ZMODE_DISABLED, 24);
    LENS_Load();

    materials[MAT_FILTER] = CreateAlphaBlendTextureXY(32, 32, "raw\\filters\\blackbar.raw", 0, 1, 0, PS2_ZMODE_DISABLED,
            24);
    materials[MAT_WHITE_SQUARE] = CreateAlphaBlendTextureXY(32, 32, "raw\\filters\\white.raw", 0, 1, 0,
            PS2_ZMODE_DISABLED, 24);

    materials[MAT_SKID_GRASS] = CreateAlphaBlendTextureXY3D(32, 32, "raw\\skid.raw", 0, 1, 0, PS2_ZMODE_CMPUPD, 24,
            0.5f, 10, 31767);
    // in CAR_cars_to_load 1 marks a car that is loaded, 2 one that is to be loaded, and 4 one that is to be released
    memset(&CAR_cars_to_load[VAULT_SAFE], 3, NUMBER_OF_CAR_TEMPLATES - VAULT_SAFE);
    CAR_Init_Player_Car(3, 6546680);

    if (language == 0) {
        select_material = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\buttons.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    } else if (language == 1) {
        select_material = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\frenbutt.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    } else if (language == 2) {
        select_material = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer,
                "Frontend\\FE_Text\\germbutt.pnt", 0, 1, 0, PS2_ZMODE_DISABLED);
    }

    // every picture in FE_USA.DAT and so on starts at a multiple of 2048 bytes, a sector of the disc
    start_pos = 2048;
    for (i = 0; i < MAT_END_FRONTEND_MATERIALS; i++) {
        LOAD_RawFileOffset[i].start = start_pos;
        start_pos += LOAD_RawFileOffset[i].size;
        start_pos += 2047;
        start_pos &= ~2047;
    }

    SS_InitCamera(&zero_dummy_camera);
    SS_InitCamera(&camera_1);
    SS_InitCamera(&camera_3);
    SS_InitCamera(&camera_4);
    camera_1.nu_camera->farclip = 40000.0f;

    SS_InitCamera(&camera_2);
    camera_2.rot.x = 0.0f;
    camera_2.rot.y = 0.0f;
    camera_2.rot.z = 0.0f;
    camera_2.pos.x = 0.0f;
    camera_2.pos.y = 0.0f;
    camera_2.pos.z = 0.0f;
    camera_1.nu_camera->farclip = 40000.0f;

    SS_InitCamera(&camera_3);
    camera_3.rot.x = 0.0f;
    camera_3.rot.y = 0.0f;
    camera_3.rot.z = 0.0f;
    camera_3.pos.x = 755.0f;
    camera_3.pos.y = 78.0f;
    camera_3.pos.z = 7011.0f;
    camera_3.nu_camera->farclip = 40000.0f;

    CAR_Load_and_Setup_Car_Templates();

    LOAD_DrawDotsForStartOfGame(1);
    collide_objects_ptr[7] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4phone.gsc");

    collide_objects_ptr[0] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4fence.gsc");

    collide_objects_ptr[1] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4fence_e.gsc");

    collide_objects_ptr[2] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4fence_h.gsc");

    collide_objects_ptr[3] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4fence_g.gsc");

    collide_objects_ptr[4] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4fence_5.gsc");

    collide_objects_ptr[8] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4bin.gsc");

    collide_objects_ptr[10] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4bench.gsc");

    collide_objects_ptr[9] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4cone.gsc");

    collide_objects_ptr[12] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4stop.gsc");

    collide_objects_ptr[13] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4pagoda.gsc");

    collide_objects_ptr[14] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4table.gsc");

    collide_objects_ptr[15] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4vend.gsc");

    collide_objects_ptr[16] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4barrels.gsc");

    collide_objects_ptr[17] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4barrel.gsc");

    collide_objects_ptr[18] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4seat.gsc");

    collide_objects_ptr[19] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4map_mc.gsc");

    collide_objects_ptr[20] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4column.gsc");

    collide_objects_ptr[11] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4boxes.gsc");

    collide_objects_ptr[6] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4wall.gsc");

    collide_objects_ptr[5] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4d_wall.gsc");

    collide_objects_ptr[21] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4busseat.gsc");

    collide_objects_ptr[22] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4boxes6.gsc");

    collide_objects_ptr[25] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4mall1.gsc");

    collide_objects_ptr[26] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4mall2.gsc");

    collide_objects_ptr[27] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4mall3.gsc");

    collide_objects_ptr[51] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4grfence.gsc");

    collide_objects_ptr[52] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4scaff.gsc");

    LOAD_DrawDotsForStartOfGame(2);

    collide_objects_ptr[28] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4roadbar.gsc");

    collide_objects_ptr[29] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4trolley.gsc");

    collide_objects_ptr[30] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\yel_dsum.gsc");

    collide_objects_ptr[31] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\red_dsum.gsc");

    collide_objects_ptr[32] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\gre_dsum.gsc");

    collide_objects_ptr[36] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4plant1.gsc");

    collide_objects_ptr[23] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4carbar.gsc");

    collide_objects_ptr[24] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4carbar2.gsc");

    collide_objects_ptr[37] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4roadsi.gsc");

    collide_objects_ptr[38] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4jctbox.gsc");

    collide_objects_ptr[39] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4mstall1.gsc");

    collide_objects_ptr[40] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4mstall2.gsc");

    collide_objects_ptr[41] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll3\\4mstall5.gsc");

    collide_objects_ptr[42] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4plant3.gsc");

    collide_objects_ptr[43] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4firehyd.gsc");

    collide_objects_ptr[44] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll1\\4b_ball.gsc");

    collide_objects_ptr[45] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4tem_sml.gsc");

    collide_objects_ptr[46] = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "scene\\wrek\\t_coll2\\4petrol.gsc");

    rocket_launcher_scene = NuGScnRead(&Perm_Scene_Buffer_Pointer, (VARIPTR) (void *) (Perm_Scene_Buffer + 6546680),
            "paths\\rocket.gsc");

    NuSpecialFind(rocket_launcher_scene, &rocket_launcher, "MissileLauncher");

    PEDEST_perm_load();
    DATA_SetUpControlObjectType();
    LOAD_DrawDotsForStartOfGame(3);
}

/*
================
LOAD_Load_Frontend_Specific

Loads the menus: their pictures, their cars and their sounds. After a mission with a film at its end that film
is shown first; when the game starts, the first two films are shown once the pictures are loaded.

In the sums for the pictures the place in the file comes first, as in the original; with the pointer in front the
order of the two would change.
================
*/
void LOAD_Load_Frontend_Specific(void)
{
    VARIPTR start_of_buffer;
    VARIPTR end_of_buffer;
    int a = Frame_Count;
    int b;
    int c;

    // Four missions end with a film: A1, A10, B1 and B8. The film of A10 has the number that the mission had before
    if ((SS_game_state == RELOAD_FRONTEND || SS_game_state == RETURN_FRONTEND) && game_status == GAMESTATUS_SUCCESS) {
        switch (SNDMAN_Mission_Level) {
        case 0:
            SS_PlayMPEG("MPEG\\NTSC\\A1_END.PSS", NULL, NULL);
            break;
        case 9:
            SS_PlayMPEG("MPEG\\NTSC\\A8_END.PSS", NULL, NULL);
            break;
        case 10:
            SS_PlayMPEG("MPEG\\NTSC\\B1_END.PSS", NULL, NULL);
            break;
        case 17:
            SS_PlayMPEG("MPEG\\NTSC\\B8_END.PSS", NULL, NULL);
            break;
        }
    }

    // the dots of the loading screen, unless one of these films was shown
    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(0);
        }
    }
    SI_TEMP_BUFFER = NuMemAllocFn(5242880, "code/load.c", 770);
    SI_TEMP_PTR.voidptr = SI_TEMP_BUFFER;

    mat_yes_no = CreateAlphaBlendTexture_STEALTH_PNT(&SI_TEMP_PTR, "FRONTEND\\LOAD\\YESNO.pnt", 0, 1, 0,
            PS2_ZMODE_DISABLED);

    FE_scene_buffer = NuMemAllocFn(7107200, "code/load.c", 775);
    FE_pointer_to_scene_buffer.voidptr = FE_scene_buffer;
    memset(FE_scene_buffer, 0, 7107200);

    // all pictures of the menus are in one file
    if (language == 0) {
        NuFileLoadBuffer("FE_USA.DAT", FE_pointer_to_scene_buffer.voidptr, 7107200);
    } else if (language == 1) {
        NuFileLoadBuffer("FE_FR.DAT", FE_pointer_to_scene_buffer.voidptr, 7107200);
    } else if (language == 2) {
        NuFileLoadBuffer("FE_GE.DAT", FE_pointer_to_scene_buffer.voidptr, 7107200);
    }
    materials[MAT_RED_1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_RED_1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_RED_1].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_RED_2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_RED_2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_RED_2].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_CORNER] = CreateAlphaBlendTextureXYMem(64, 64,
            (char *) (LOAD_RawFileOffset[MAT_CORNER].start + (int) FE_scene_buffer), 0, 1, 0, PS2_ZMODE_DISABLED, 24);

    materials[MAT_EGDE] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_EGDE].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_EGDE].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SELECT_BACK] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SELECT_BACK].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SELECT_BACK].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[LOADING_WORD] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[LOADING_WORD].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[LOADING_WORD].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A1].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A2].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A3].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A4].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A5] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A5].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A5].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A6] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A6].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A6].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(1);
        }
    }
    materials[SILLOUETTE_A7] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A7].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A7].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A8] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A8].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A8].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A9] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A9].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A9].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_A10] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_A10].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_A10].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B1].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B2].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B3].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B4].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B5] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B5].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B5].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B6] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B6].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B6].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B7] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B7].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B7].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B8] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B8].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B8].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B9] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B9].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B9].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SILLOUETTE_B10] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SILLOUETTE_B10].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SILLOUETTE_B10].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[ALL_TEXT] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[ALL_TEXT].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[ALL_TEXT].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CAR_NAMES] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_NAMES].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_NAMES].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CAR_NAMES_EXTRA] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_NAMES_EXTRA].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_NAMES_EXTRA].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[TWO_PLAYER_MISSION_NAMES] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TWO_PLAYER_MISSION_NAMES].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TWO_PLAYER_MISSION_NAMES].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CITY_BACKGROUND_1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CITY_BACKGROUND_1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CITY_BACKGROUND_1].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CITY_BACKGROUND_2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CITY_BACKGROUND_2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CITY_BACKGROUND_2].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CITY_BACKGROUND_3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CITY_BACKGROUND_3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CITY_BACKGROUND_3].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CITY_BACKGROUND_4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CITY_BACKGROUND_4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CITY_BACKGROUND_4].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(2);
        }
    }
    materials[REFLECT_CITY_1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[REFLECT_CITY_1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[REFLECT_CITY_1].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[REFLECT_CITY_2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[REFLECT_CITY_2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[REFLECT_CITY_2].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[REFLECT_CITY_3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[REFLECT_CITY_3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[REFLECT_CITY_3].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[REFLECT_CITY_4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[REFLECT_CITY_4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[REFLECT_CITY_4].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[MAT_WRECKLESS_LOGO] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_WRECKLESS_LOGO].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_WRECKLESS_LOGO].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[LEGAL_MSG] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[LEGAL_MSG].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[LEGAL_MSG].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SCENARIO_A_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SCENARIO_A_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SCENARIO_A_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SCENARIO_A_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SCENARIO_A_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SCENARIO_A_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SCENARIO_B_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SCENARIO_B_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SCENARIO_B_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SCENARIO_B_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SCENARIO_B_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SCENARIO_B_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[AMBULANCE_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[AMBULANCE_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[AMBULANCE_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[AUV_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[AUV_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[AUV_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BIFFA_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BIFFA_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BIFFA_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BIG4WD_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BIG4WD_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BIG4WD_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BIG_TRUCK_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BIG_TRUCK_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BIG_TRUCK_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[BUBBLE_CAR_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BUBBLE_CAR_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BUBBLE_CAR_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[BUGGY_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BUGGY_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BUGGY_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BUS_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BUS_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BUS_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CEMENT_TRUCK_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CEMENT_TRUCK_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CEMENT_TRUCK_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[COUPE1_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[COUPE1_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[COUPE1_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[COUPE2_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[COUPE2_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[COUPE2_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[DRAGON_SPL_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[DRAGON_SPL_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[DRAGON_SPL_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[LORRY_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[LORRY_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[LORRY_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MX5_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MX5_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MX5_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[OBUS_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[OBUS_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[OBUS_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[OLD_TAXI_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[OLD_TAXI_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[OLD_TAXI_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[POLICE_CAR_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[POLICE_CAR_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[POLICE_CAR_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[POLICE_VAN_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[POLICE_VAN_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[POLICE_VAN_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[LAND_ROVER_GREEN_ICON] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[LAND_ROVER_GREEN_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[LAND_ROVER_GREEN_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[LAND_ROVER_WHITE_ICON] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[LAND_ROVER_WHITE_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[LAND_ROVER_WHITE_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SEDAN1_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SEDAN1_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SEDAN1_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SEDAN2_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SEDAN2_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SEDAN2_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SUPERCAR_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SUPERCAR_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SUPERCAR_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SUPERBUGGY_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SUPERBUGGY_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SUPERBUGGY_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[TANKER_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TANKER_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TANKER_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[TAXI_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TAXI_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TAXI_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[TIGER_SPL_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TIGER_SPL_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TIGER_SPL_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[TRUCK_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TRUCK_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TRUCK_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[VAN_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[VAN_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[VAN_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[VAULT_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[VAULT_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[VAULT_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[YAKUZA_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[YAKUZA_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[YAKUZA_ICON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[YELLOW_TAXI_ICON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[YELLOW_TAXI_ICON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[YELLOW_TAXI_ICON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[MAT_LENS_1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_1].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_2].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_3].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_4].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_5] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_5].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_5].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_6] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_6].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_6].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_7] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_7].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_7].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_8] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_8].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_8].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_9] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_9].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_9].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_10] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_10].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_10].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_11] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_11].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_11].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[MAT_LENS_12] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[MAT_LENS_12].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[MAT_LENS_12].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[FE_MEDALS] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[FE_MEDALS].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[FE_MEDALS].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BONUS_MISSION_NAMES] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BONUS_MISSION_NAMES].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BONUS_MISSION_NAMES].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(3);
        }
    }
    materials[CHING_1] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_1].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_1].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_2] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_2].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_2].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_3] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_3].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_3].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_4] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_4].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_4].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_5] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_5].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_5].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_6] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_6].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_6].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_7] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_7].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_7].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHING_8] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHING_8].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHING_8].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BIG_BOX_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BIG_BOX_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BIG_BOX_ON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[BIG_BOX_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[BIG_BOX_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[BIG_BOX_OFF].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[NUMBER_BOX_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[NUMBER_BOX_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[NUMBER_BOX_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[NUMBER_BOX_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[NUMBER_BOX_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[NUMBER_BOX_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[SMALL_BOX_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SMALL_BOX_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SMALL_BOX_ON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[SMALL_BOX_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[SMALL_BOX_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[SMALL_BOX_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[MISSION_NUMBERS] = CreateAlphaBlendTextureXYMem(128, 64,
            (char *) (LOAD_RawFileOffset[MISSION_NUMBERS].start + (int) FE_scene_buffer), 0, 1, 0, PS2_ZMODE_DISABLED,
            24);

    materials[EASY_HARD] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[EASY_HARD].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[EASY_HARD].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CAR_BIG_BOX_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_BIG_BOX_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_BIG_BOX_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CAR_BIG_BOX_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_BIG_BOX_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_BIG_BOX_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CAR_SMALL_BOX_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_SMALL_BOX_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_SMALL_BOX_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CAR_SMALL_BOX_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_SMALL_BOX_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_SMALL_BOX_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CAR_SELECT_MENU] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_SELECT_MENU].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_SELECT_MENU].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CAR_ARROW] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CAR_ARROW].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CAR_ARROW].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[OPTIONS_BAR_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[OPTIONS_BAR_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[OPTIONS_BAR_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[OPTIONS_BAR_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[OPTIONS_BAR_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[OPTIONS_BAR_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[OPTIONS_STUFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[OPTIONS_STUFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[OPTIONS_STUFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[TWO_PLAYER_BAR_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TWO_PLAYER_BAR_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TWO_PLAYER_BAR_ON].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[TWO_PLAYER_BAR_OFF] =
            CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[TWO_PLAYER_BAR_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[TWO_PLAYER_BAR_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CHEAT_BAR_ON] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHEAT_BAR_ON].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHEAT_BAR_ON].size, &SI_TEMP_PTR, 0, 1, 0, PS2_ZMODE_DISABLED);

    materials[CHEAT_BAR_OFF] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHEAT_BAR_OFF].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHEAT_BAR_OFF].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    materials[CHEAT_BAR_LOCKED] = CreateAlphaBlendTextureXYMemPNT((char *) (LOAD_RawFileOffset[CHEAT_BAR_LOCKED].start
            + (int) FE_scene_buffer), LOAD_RawFileOffset[CHEAT_BAR_LOCKED].size, &SI_TEMP_PTR, 0, 1, 0,
            PS2_ZMODE_DISABLED);

    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(4);
        }
    }

    b = Frame_Count;
    c = b - a;
    printf("++++++TOOK %d frames to load\n", c);

    // now the buffer is free for the first films and then for the cars of the car menu
    FE_pointer_to_scene_buffer.voidptr = FE_scene_buffer;
    start_of_buffer.voidptr = FE_scene_buffer;
    end_of_buffer = (VARIPTR) (void *) (FE_scene_buffer + 7107200);
    if (SS_game_state == FIRST_LOAD_FRONT_END) {
        SS_PlayMPEG("MPEG\\ACTI.PSS", &start_of_buffer, &end_of_buffer);

        SS_PlayMPEG("MPEG\\T_TOTAL.PSS", &start_of_buffer, &end_of_buffer);
    }

    memset(CAR_cars_to_load, 3, VAULT_SAFE);
    a = Frame_Count;
    CAR_Init_Player_Car(1, 7107200);
    b = Frame_Count;
    c = b - a;
    printf("++++++CARS FE took %d to load\n", c);
    a = Frame_Count;
    SNDMAN_Load();
    b = Frame_Count;
    c = b - a;
    printf("++++++SOUND FE took %d to load\n", c);
    // BUG: the buffer has 7107200 bytes; 13478216 is the size of the one for the missions
    fe_cube_scene = NuGScnRead(&FE_pointer_to_scene_buffer, (VARIPTR) (void *) (FE_scene_buffer + 13478216),
            "scene\\wrek\\vehicles\\fe_cube.gsc");

    Shared_Material_Array[1] = fe_cube_scene->mtls[0];
    Shared_Material_Array[2] = fe_cube_scene->mtls[0];

    if (SS_game_state != FIRST_LOAD_FRONT_END) {
        if (game_status != GAMESTATUS_SUCCESS || (game_status == GAMESTATUS_SUCCESS && SNDMAN_Mission_Level
                && SNDMAN_Mission_Level != 9 && SNDMAN_Mission_Level != 10 && SNDMAN_Mission_Level != 17)) {
            LOAD_DrawDotsForStartOfGame2(5);
        }
    }
}

/*
================
LOAD_release_materials

Destroys the materials from start to end, end included, and the textures that no other material uses.
================
*/
void LOAD_release_materials(int start, int end)
{
    int tid;
    int lp;
    int m;
    int used;

    for (lp = start; lp <= end; lp++) {
        if (materials[lp]) {
            tid = materials[lp]->tid;
            used = 0;
            for (m = 0; m < NUMBER_OF_USED_MATERIALS; m++) {
                if (m != lp) {
                    if (materials[m]) {
                        if (tid == materials[m]->tid) {
                            used++;
                        }
                    }
                }
            }
            NuMtlDestroy(materials[lp]);
            materials[lp] = NULL;
            if (used == 0) {
                NuTexDestroy(tid);
            }
        }
    }
}

/*
================
LOAD_MissionIntro

Leaves the menus: releases their cars and their memory and shows the film with which four of the missions
begin (A1, A10, B1 and B8).
================
*/
void LOAD_MissionIntro(void)
{
    int i;
    VARIPTR start_of_buffer;
    VARIPTR end_of_buffer;

    SNDMAN_ClearSound();
    // 4: to be released
    for (i = 0; i < VAULT_SAFE; i++) {
        CAR_cars_to_load[i] += 4;
    }
    CAR_Release_Player_Cars();
    // nothing uses these two: the films below get no buffer
    start_of_buffer.voidptr = FE_scene_buffer;
    end_of_buffer = (VARIPTR) (void *) (FE_scene_buffer + 7107200);
    NuGScnRemove(fe_cube_scene);
    NuMemFreeFn(FE_scene_buffer, "code/load.c", 1170);
    switch (SNDMAN_Mission_Level) {
    case 0:
        SS_PlayMPEG("MPEG\\NTSC\\A1_START.PSS", NULL, NULL);
        break;
    case 9:
        SS_PlayMPEG("MPEG\\NTSC\\A8_START.PSS", NULL, NULL);
        break;
    case 10:
        SS_PlayMPEG("MPEG\\NTSC\\B1_START.PSS", NULL, NULL);
        break;
    case 17:
        SS_PlayMPEG("MPEG\\NTSC\\B8_START.PSS", NULL, NULL);
        break;
    default:
        break;
    }
    printf("end of mpeg player\n");
}

/*
================
LOAD_Release_Frontend_Specific

Releases the pictures of the menus. The memory of their cars is already given back by LOAD_MissionIntro.
================
*/
void LOAD_Release_Frontend_Specific(void)
{
    LOAD_release_materials(MAT_START_FRONTEND_MATERIALS, MAT_END_FRONTEND_MATERIALS);
    NuTexDestroy(mat_yes_no->tid);
    NuMtlDestroy(mat_yes_no);
    NuMemFreeFn(SI_TEMP_BUFFER, "code/load.c", 1288);
    Shared_Material_Array[1] = materials[MAT_ENV_CAR_REPLACEMENT];
    Shared_Material_Array[2] = materials[MAT_ENV_CAR_REPLACEMENT];
}

/*
================
LOAD_Load_Ingame_Streamed_Scene

Empty in this release. thread.c calls it to load a part of the city during a mission.
================
*/
void LOAD_Load_Ingame_Streamed_Scene(short type, short id)
{
}

/*
================
ALLOC_mem

Takes size bytes of the memory for the mission and returns their start; the next piece starts at a multiple of
16. Nothing checks whether there is enough left.
================
*/
VARIPTR *ALLOC_mem(int size)
{
    VARIPTR *ptr;
    int p;

    ptr = pointer_to_scene_buffer.voidptr;
    p = (int) ptr;
    p = p + (size + 15);
    p &= 0xFFFFFFF0;
    pointer_to_scene_buffer.voidptr = (void *) p;
    return ptr;
}

/*
================
PERM_ALLOC_mem

The same for the memory of what stays loaded all the time.
================
*/
VARIPTR *PERM_ALLOC_mem(int size)
{
    VARIPTR *ptr;
    int p;

    ptr = Perm_Scene_Buffer_Pointer.voidptr;
    p = (int) ptr;
    p = p + (size + 15);
    p &= 0xFFFFFFF0;
    Perm_Scene_Buffer_Pointer.voidptr = (void *) p;
    return ptr;
}

/*
================
LOAD_Load_Ingame_Specific

Loads a mission: its script, the traffic, the people and the yakuza, the map, the pictures for the screen, sky
and sea, the things that can be knocked over, the city with its lines and its ground, the player's car and the
sounds. Prints how many frames each part took.
================
*/
void LOAD_Load_Ingame_Specific(void)
{
    int err;
    int i;
    int texture_index;
    int switch_value;
    char template;
    char *bptr;
    char *dptr;
    int start_time;
    int start_time2;
    int total;
    int stop_load;

    template = 0;

    printf("\n\n** S.F Pre Ingame Load bits **\n\n");

    NuMemDumpFn(100);

    NuRndrSwapStreamBuffers();
    start_time = Frame_Count;

    LOAD_DrawFlashingPolyForLoading(0);

    game_status = GAMESTATUS_RUNNING;
    OVERLAY_Victory_MPEG = 1;
    collision_buffer = NuMemAllocFn(3774604, "code/load.c", 1466);
    multi_scene_buffer = NuMemAllocFn(13478216, "code/load.c", 1467);
    pointer_to_scene_buffer.voidptr = multi_scene_buffer;

    // the script says which cars the mission needs. The templates from Y_DRIVER on are those of the yakuza; the first
    // of them need the car of the same kind, too
    memset(CAR_cars_to_load, 0, sizeof(CAR_cars_to_load));
    memset(CAR_Mission_cars_to_preserve, 0, sizeof(CAR_Mission_cars_to_preserve));
    memset(CAR_Mission_cars_to_preserve, 0, sizeof(CAR_Mission_cars_to_preserve));
    memset(CAR_template_list, -1, sizeof(CAR_template_list));
    memset(y_car_template, 0, sizeof(y_car_template));
    VEH_init_defaults();

    SCRIPT_load();
    YAKUZA_init();
    SCRIPT_restart(0);
    SCRIPT_main();
    memcpy(CAR_Mission_cars_to_preserve, CAR_cars_to_load, sizeof(CAR_Mission_cars_to_preserve));

    // The script also names the files, in filenames: the paths of the yakuza (0), the traffic (1) and the people (2),
    // the neon box (3), the points of the first path (4), the city (5), its lines (6) and its ground (7), the neon
    // line (8), the rocket (9) and the briefcase (10)

    template = 0;
    for (i = Y_DRIVER; i < TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES; i++) {
        if (CAR_Mission_cars_to_preserve[i]) {
            if (i < Y_VAULT_SAFE) {
                CAR_Mission_cars_to_preserve[i - Y_DRIVER] = 3;
                CAR_cars_to_load[i - Y_DRIVER] = 3;
            }
            CAR_template_list[i] = template;
            template++;
            if (template >= 8) {
                printf("\n+++++ Warning: trying to use too many templates +++++\n");
                BREAKPOINT();
            }
        }
    }

    // these are in memory all the time, or have a template of their own
    memset(&CAR_cars_to_load[VAULT_SAFE], 0, NUMBER_OF_CAR_TEMPLATES - VAULT_SAFE);
    memset(&CAR_cars_to_load[Y_DRIVER], 0, TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES - Y_DRIVER);

    stop_load = Frame_Count;
    total = stop_load - start_time;
    printf("++++++SCRIPT LOADING %d\n", total);

    start_time2 = Frame_Count;
    VEH_load();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++VEH_INIT LOADING %d\n", total);
    start_time2 = Frame_Count;
    PEDEST_load();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++PEDESTRIAN LOADING %d\n", total);

    start_time2 = Frame_Count;
    YAKUZA_load();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++YAKUZA LOADING %d\n", total);

    if (MULTI_player_1_vehicle < VAULT_SAFE) {
        CAR_cars_to_load[MULTI_player_1_vehicle] = 3;
    }
    if (MULTI_player_2_vehicle >= 0 && MULTI_player_2_vehicle < VAULT_SAFE) {
        CAR_cars_to_load[MULTI_player_2_vehicle] = 3;
    }
    if (NuStrLen((char *) filenames[4]) > 0) {
        err = YAKUZA_load_pospointsplines((char *) filenames[4]);
        if (err) {
            YAKUZA_creatpositionpointspline((char *) filenames[4]);
            YAKUZA_load_pospointsplines((char *) filenames[4]);
        }
    }
    EDITOR_load();

    LOAD_DrawFlashingPolyForLoading(1);

    // the objects of the mission that the script names
    if (NuStrLen((char *) filenames[3]) > 0) {
        special_obj_dataptr[0] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), (char *) filenames[3]);
        if (!NuSpecialFind(special_obj_dataptr[0], &special_obj_objptr[0], "glowbox")) {
            printf("Failed to load neonbox\n");
        }
    }
    if (NuStrLen((char *) filenames[10]) > 0) {
        special_obj_dataptr[4] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), (char *) filenames[10]);
        if (!NuSpecialFind(special_obj_dataptr[4], &special_obj_objptr[4], "glowbox")) {
            printf("Failed to load briefcase\n");
        }
    }
    if (TWO_PLAYER) {
        special_obj_dataptr[0] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "paths\\neonbox.gsc");
        if (!NuSpecialFind(special_obj_dataptr[0], &special_obj_objptr[0], "glowbox")) {
            printf("Failed to load neonbox\n");
            exit(0);
        }
    }
    if (NuStrLen((char *) filenames[8]) > 0) {
        special_obj_dataptr[1] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), (char *) filenames[8]);
        if (!NuSpecialFind(special_obj_dataptr[1], &special_obj_objptr[1], "line")) {
            printf("Failed to load neonline\n");
        }
    }
    rockets_enabled = 0;
    if (NuStrLen((char *) filenames[9]) > 0) {
        special_obj_dataptr[2] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), (char *) filenames[9]);
        if (!NuSpecialFind(special_obj_dataptr[2], &special_obj_objptr[2], "Missile")) {
            printf("Failed to load rocket\n");
        }
        if (!NuSpecialFind(special_obj_dataptr[2], &special_obj_objptr[3], "MissileLauncher")) {
            printf("Failed to load rocketlauncher\n");
        }
        rockets_enabled = 1;
    }

    NuRndrSwapStreamBuffers();
    start_time2 = Frame_Count;

    // The map. Each picture is read to the place just behind the memory that it gets, and copied from there into it.
    // map2d says which part of the picture is which part of the city, a row of map2d_info
    bptr = (char *) ALLOC_mem(69504);
    dptr = bptr + 69504;

    if (TWO_PLAYER) {
        switch (city_level) {
        default:
            NuFileLoadBuffer("2dmaps\\world.pnt", dptr, 68992);
            map2d = 0;
            break;
        case CITY_I2L:
            NuFileLoadBuffer("2dmaps\\mapi2lsm.pnt", dptr, 68992);
            map2d = 2;
            break;
        case CITY_A2G:
            NuFileLoadBuffer("2dmaps\\mapa2gsm.pnt", dptr, 68992);
            map2d = 1;
            break;
        }
    } else {
        switch (current_level) {
        case MISSION_A5_EASY:
        case MISSION_A5_HARD:
            NuFileLoadBuffer("2dmaps\\a5.pnt", dptr, 68992);
            map2d = 10;
            break;
        case MISSION_A6_EASY:
        case MISSION_A6_HARD:
            NuFileLoadBuffer("2dmaps\\a6.pnt", dptr, 68992);
            map2d = 5;
            break;
        case MISSION_A4_BONUS:
            NuFileLoadBuffer("2dmaps\\a4b.pnt", dptr, 68992);
            map2d = 11;
            break;
        case MISSION_B3_BONUS:
            NuFileLoadBuffer("2dmaps\\b3b.pnt", dptr, 68992);
            map2d = 2;
            break;
        case MISSION_B5_EASY:
        case MISSION_B5_HARD:
            NuFileLoadBuffer("2dmaps\\b5.pnt", dptr, 68992);
            map2d = 12;
            break;
        case MISSION_B6_BONUS:
            NuFileLoadBuffer("2dmaps\\b6b.pnt", dptr, 68992);
            map2d = 2;
            break;
        case MISSION_B10_BONUS:
            NuFileLoadBuffer("2dmaps\\mapa2gsm.pnt", dptr, 68992);
            map2d = 1;
            break;
        case MISSION_A8_EASY:
        case MISSION_A8_HARD:
            NuFileLoadBuffer("2dmaps\\a8.pnt", dptr, 68992);
            map2d = 13;
            break;
        case MISSION_B9_EASY:
        case MISSION_B9_HARD:
            NuFileLoadBuffer("2dmaps\\b9.pnt", dptr, 68992);
            map2d = 2;
            break;
        default:
            switch (map2dremap[current_level]) {
            default:
                NuFileLoadBuffer("2dmaps\\world.pnt", dptr, 68992);
                map2d = 0;
                break;
            case a2b:
            case a3b:
            case a4b:
            case a5b:
            case a9b:
            case b1b:
            case b2b:
            case b3b:
            case b5e:
            case b5h:
            case b9b:
                NuFileLoadBuffer("2dmaps\\mapa2gsm.pnt", dptr, 68992);
                map2d = 1;
                break;
            case a3e:
            case a3h:
            case a5e:
            case a5h:
            case a6e:
            case a6h:
            case a7b:
            case a8b:
            case b4b:
            case b6e:
            case b6h:
            case b7e:
            case b7h:
            case b10e:
            case b10h:
            case b10b:
                NuFileLoadBuffer("2dmaps\\mapi2lsm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case a1e:
            case a1h:
                NuFileLoadBuffer("2dmaps\\mapa1sm.pnt", dptr, 68992);
                map2d = 1;
                break;
            case a10e:
            case a10h:
                NuFileLoadBuffer("2dmaps\\mapa10sm.pnt", dptr, 68992);
                map2d = 1;
                break;
            case a6b:
                NuFileLoadBuffer("2dmaps\\mapc6sm.pnt", dptr, 68992);
                map2d = 1;
                break;
            case a1b:
                NuFileLoadBuffer("2dmaps\\mapi2lsm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case b2e:
            case b2h:
                NuFileLoadBuffer("2dmaps\\mapb2sm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case b9e:
            case b9h:
                NuFileLoadBuffer("2dmaps\\mapb2sm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case a10b:
                NuFileLoadBuffer("2dmaps\\mapc10sm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case b5b:
                NuFileLoadBuffer("2dmaps\\mapb2sm.pnt", dptr, 68992);
                map2d = 2;
                break;
            case a8e:
            case a8h:
                NuFileLoadBuffer("2dmaps\\mappsm.pnt", dptr, 68992);
                map2d = 3;
                break;
            case a2e:
            case a2h:
                NuFileLoadBuffer("2dmaps\\mapa2sm.pnt", dptr, 68992);
                map2d = 4;
                break;
            case a7e:
            case a7h:
            case b4e:
            case b4h:
                NuFileLoadBuffer("2dmaps\\mapa5sm.pnt", dptr, 68992);
                map2d = 5;
                break;
            case a9e:
            case a9h:
                NuFileLoadBuffer("2dmaps\\mapa9sm.pnt", dptr, 68992);
                map2d = 6;
                break;
            case b1e:
            case b1h:
                NuFileLoadBuffer("2dmaps\\mapb1sm.pnt", dptr, 68992);
                map2d = 7;
                break;
            }

            break;
        }
    }

    materials[MAT_MAP1] = CreateAlphaBlendTextureXYMemPNT(dptr, 68992, (VARIPTR *) &bptr, 0, 1, 0, PS2_ZMODE_DISABLED);

    bptr = (char *) ALLOC_mem(264704);
    dptr = bptr + 264704;

    if (language == 0) {
        NuFileLoadBuffer("raw\\bigosd.pnt", dptr, 264192);
    } else if (language == 1) {
        NuFileLoadBuffer("raw\\frenosd.pnt", dptr, 264192);
    } else if (language == 2) {
        NuFileLoadBuffer("raw\\germosd.pnt", dptr, 264192);
    }

    materials[MAT_OSD1] = CreateAlphaBlendTextureXYMemPNT(dptr, 264192, (VARIPTR *) &bptr, 0, 1, 0, PS2_ZMODE_DISABLED);

    bptr = (char *) ALLOC_mem(35328);
    dptr = bptr + 35328;

    if (language == 0) {
        NuFileLoadBuffer("pausegfx\\misscomp.pnt", dptr, 34816);
    } else if (language == 1) {
        NuFileLoadBuffer("pausegfx\\missfren.pnt", dptr, 34816);
    } else if (language == 2) {
        NuFileLoadBuffer("pausegfx\\missgerm.pnt", dptr, 34816);
    }
    materials[MAT_PAUSE] = CreateAlphaBlendTextureXYMemPNT(dptr, 34816, (VARIPTR *) &bptr, 0, 1, 0, PS2_ZMODE_DISABLED);

    if (current_level == MISSION_B7_EASY || current_level == MISSION_B7_HARD) {
        bptr = (char *) ALLOC_mem(264704);
        dptr = bptr + 264704;
        NuFileLoadBuffer("raw\\osd_loc.pnt", dptr, 264192);
        materials[MAT_OSDLOC] = CreateAlphaBlendTextureXYMemPNT(dptr, 264192, (VARIPTR *) &bptr, 0, 1, 0,
                PS2_ZMODE_DISABLED);
    }

    LOAD_DrawFlashingPolyForLoading(2);

    if (TWO_PLAYER) {
        bptr = (char *) ALLOC_mem(10752);
        dptr = bptr + 10752;
        NuFileLoadBuffer("pausegfx\\starter.pnt", dptr, 10240);
        materials[MAT_2PL_LIGHTS] = CreateAlphaBlendTextureXYMemPNT(dptr, 10240, (VARIPTR *) &bptr, 0, 1, 0,
                PS2_ZMODE_DISABLED);

        for (i = 0; i < 2; i++) {
            if (i == 0) {
                texture_index = MAT_PLAYER1_ICON;
                switch_value = MULTI_player_1_vehicle;
            } else {
                texture_index = MAT_PLAYER2_ICON;
                switch_value = MULTI_player_2_vehicle;
            }

            bptr = (char *) ALLOC_mem(8192);
            dptr = bptr + 8192;

            switch (switch_value) {
            case BUBBLE:
                NuFileLoadBuffer("FRONTEND\\car_icon\\bubb.pnt", dptr, 8192);
                break;
            case BUGGY:
                NuFileLoadBuffer("FRONTEND\\car_icon\\bug.pnt", dptr, 8192);
                break;
            case RED_SPORTS_CAR:
                NuFileLoadBuffer("FRONTEND\\car_icon\\dragon.pnt", dptr, 8192);
                break;
            case TIGER:
                NuFileLoadBuffer("FRONTEND\\car_icon\\tiger.pnt", dptr, 8192);
                break;
            case LOTUS:
                NuFileLoadBuffer("FRONTEND\\car_icon\\super.pnt", dptr, 8192);
                break;
            case GREY_FORD_BUGGY:
                NuFileLoadBuffer("FRONTEND\\car_icon\\superbug.pnt", dptr, 8192);
                break;
            case BLACK_TAXI:
                NuFileLoadBuffer("FRONTEND\\car_icon\\oldtaxi.pnt", dptr, 8192);
                break;
            case MONSTER_TRUCK:
                NuFileLoadBuffer("FRONTEND\\car_icon\\bigtrk.pnt", dptr, 8192);
                break;
            case SUPER_LARGE_PICKUP_TRUCK:
                NuFileLoadBuffer("FRONTEND\\car_icon\\big4wd.pnt", dptr, 8192);
                break;
            case ARMOURED_POLICE_CAR:
                NuFileLoadBuffer("FRONTEND\\car_icon\\auv.pnt", dptr, 8192);
                break;
            case DUMP_TRUCK:
                NuFileLoadBuffer("FRONTEND\\car_icon\\biff.pnt", dptr, 8192);
                break;
            case VAULT_SAFE:
                NuFileLoadBuffer("FRONTEND\\car_icon\\vault.pnt", dptr, 8192);
                break;
            case TAXI_R:
                NuFileLoadBuffer("FRONTEND\\car_icon\\taxi.pnt", dptr, 8192);
                break;
            case TAXI_Y:
                NuFileLoadBuffer("FRONTEND\\car_icon\\ytaxi.pnt", dptr, 8192);
                break;
            case NIKTRUCK:
                NuFileLoadBuffer("FRONTEND\\car_icon\\truck.pnt", dptr, 8192);
                break;
            case TRUCK:
                NuFileLoadBuffer("FRONTEND\\car_icon\\lorry.pnt", dptr, 8192);
                break;
            case TANKER:
                NuFileLoadBuffer("FRONTEND\\car_icon\\tanker.pnt", dptr, 8192);
                break;
            case VAN:
                NuFileLoadBuffer("FRONTEND\\car_icon\\van.pnt", dptr, 8192);
                break;
            case POLICE_VAN:
                NuFileLoadBuffer("FRONTEND\\car_icon\\PVAN.pnt", dptr, 8192);
                break;
            case YAKUZA:
                NuFileLoadBuffer("FRONTEND\\car_icon\\yakuz.pnt", dptr, 8192);
                break;
            case COUPE:
                NuFileLoadBuffer("FRONTEND\\car_icon\\coup1.pnt", dptr, 8192);
                break;
            case COUPE_YELLOW:
                NuFileLoadBuffer("FRONTEND\\car_icon\\coup2.pnt", dptr, 8192);
                break;
            case DUST_CART:
                NuFileLoadBuffer("FRONTEND\\car_icon\\biff.pnt", dptr, 8192);
                break;
            case SEDAN:
                NuFileLoadBuffer("FRONTEND\\car_icon\\sedan2.pnt", dptr, 8192);
                break;
            case SEDAN_WHITE:
                NuFileLoadBuffer("FRONTEND\\car_icon\\sedan1.pnt", dptr, 8192);
                break;
            case MX5:
                NuFileLoadBuffer("FRONTEND\\car_icon\\mx5.pnt", dptr, 8192);
                break;
            case POLICE_CAR:
                NuFileLoadBuffer("FRONTEND\\car_icon\\pcar.pnt", dptr, 8192);
                break;
            case RV_GREEN:
                NuFileLoadBuffer("FRONTEND\\car_icon\\rv1.pnt", dptr, 8192);
                break;
            case RV_WHITE:
                NuFileLoadBuffer("FRONTEND\\car_icon\\rv2.pnt", dptr, 8192);
                break;
            case MEDICAL:
                NuFileLoadBuffer("FRONTEND\\car_icon\\ambu.pnt", dptr, 8192);
                break;
            case MIXER:
                NuFileLoadBuffer("FRONTEND\\car_icon\\cement.pnt", dptr, 8192);
                break;
            case WAGBUS:
                NuFileLoadBuffer("FRONTEND\\car_icon\\obus.pnt", dptr, 8192);
                break;
            case YELLOW_BUS:
                NuFileLoadBuffer("FRONTEND\\car_icon\\bus.pnt", dptr, 8192);
                break;
            default:
                NuFileLoadBuffer("FRONTEND\\car_icon\\bug.pnt", dptr, 8192);
                break;
            }
            materials[texture_index] = CreateAlphaBlendTextureXYMemPNT(dptr, 8192, (VARIPTR *) &bptr, 0, 1, 0,
                    PS2_ZMODE_DISABLED);
        }
    }

    TYRES_Init_Skid_Tracks();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++RAW FILE LOADING %d\n", total);

    start_time2 = Frame_Count;
    // sky, sea and trees for the city and the time of day
    if (city_level == CITY_S2S) {
        scene_ptr_sky = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\n_sky.gsc");

        scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\s_sea.gsc");
    } else if (city_level == CITY_N2N) {
        scene_ptr_sky = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\sky_n2n.gsc");

        scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\sea_n2n.gsc");
    } else if (CAR_night_time == DAY_TIME) {
        if (city_level == CITY_I2L) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\i2lsea_d.gsc");
        } else if (city_level == CITY_A2G || city_level == CITY_R2U) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\a2gsea_d.gsc");
        } else {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\sea.gsc");
        }

        scene_ptr_sky = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\sky.gsc");
    } else if (CAR_night_time == NIGHT_TIME) {
        if (city_level == CITY_I2L) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\i2lsea_n.gsc");
        } else if (city_level == CITY_A2G || city_level == CITY_R2U) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\a2gsea_n.gsc");
        } else {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\n_sea.gsc");
        }

        scene_ptr_sky = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\n_sky.gsc");
    } else if (CAR_night_time == TWILIGHT) {
        if (city_level == CITY_I2L) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\i2lsea_t.gsc");
        } else if (city_level == CITY_A2G || city_level == CITY_R2U || city_level == CITY_M2U) {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\a2gsea_t.gsc");
        } else {
            scene_ptr_sea = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                    "scene\\wrek\\Sea_Sky\\t_sea.gsc");
        }

        scene_ptr_sky = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\Sea_Sky\\twi_dome.gsc");
    }
    if (CAR_night_time == TWILIGHT) {
        trees_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\non_coll\\4trees_t.gsc");
    }
    if (CAR_night_time == DAY_TIME) {
        trees_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\non_coll\\4trees_d.gsc");
    }
    if (CAR_night_time == NIGHT_TIME) {
        trees_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
                "scene\\wrek\\non_coll\\4trees_n.gsc");
    }
    LOAD_DrawFlashingPolyForLoading(3);
    DATA_SetUpTheTrees();

    // things on the road that not every city has
    COLL_CUS_FindWhichCollidesToLoad();

    if (collide_draw_distance[47]) {
        collide_objects_ptr[47] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\green_hs\\gh_cen.gsc");
    }

    if (collide_draw_distance[48]) {
        collide_objects_ptr[48] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\green_hs\\gh_door.gsc");
    }

    if (collide_draw_distance[49]) {
        collide_objects_ptr[49] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\green_hs\\gh_mid.gsc");
    }

    if (collide_draw_distance[50]) {
        collide_objects_ptr[50] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\green_hs\\gh_end.gsc");
    }

    if (collide_draw_distance[53]) {
        collide_objects_ptr[53] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\t_coll3\\4harbour.gsc");
    }

    if (collide_draw_distance[54]) {
        collide_objects_ptr[54] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\t_coll3\\4boat.gsc");
    }

    if (collide_draw_distance[55]) {
        collide_objects_ptr[55] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\t_coll3\\4boat2.gsc");
    }

    if (collide_draw_distance[56]) {
        collide_objects_ptr[56] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\t_coll3\\4pillar.gsc");
    }

    if (collide_draw_distance[57]) {
        collide_objects_ptr[57] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\t_coll3\\4mine.gsc");
    }

    if (collide_draw_distance[58]) {
        collide_objects_ptr[58] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4bcase.gsc");
    }

    if (collide_draw_distance[59]) {
        collide_objects_ptr[59] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4secret.gsc");
    }

    if (collide_draw_distance[60]) {
        collide_objects_ptr[60] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4ngas.gsc");
    }

    if (collide_draw_distance[61]) {
        collide_objects_ptr[61] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4bomb.gsc");
    }

    if (collide_draw_distance[62]) {
        collide_objects_ptr[62] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4jcane.gsc");
    }

    if (collide_draw_distance[63]) {
        collide_objects_ptr[63] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4pizza.gsc");
    }

    if (collide_draw_distance[64]) {
        collide_objects_ptr[64] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4cheese.gsc");
    }

    if (collide_draw_distance[65]) {
        collide_objects_ptr[65] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4tomato.gsc");
    }

    if (collide_draw_distance[66]) {
        collide_objects_ptr[66] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4sausage.gsc");
    }

    if (collide_draw_distance[67]) {
        collide_objects_ptr[67] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4onion.gsc");
    }

    if (collide_draw_distance[68]) {
        collide_objects_ptr[68] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4mustard.gsc");
    }

    if (collide_draw_distance[69]) {
        collide_objects_ptr[69] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4pepper.gsc");
    }

    if (collide_draw_distance[70]) {
        collide_objects_ptr[70] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4ribs.gsc");
    }

    if (collide_draw_distance[71]) {
        collide_objects_ptr[71] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4noodle.gsc");
    }

    if (collide_draw_distance[72]) {
        collide_objects_ptr[72] = NuGScnRead(&pointer_to_scene_buffer,
                (VARIPTR) (void *) (multi_scene_buffer + 13478216), "scene\\wrek\\gameobj\\4tnt.gsc");
    }

    arrow_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
            "scene\\wrek\\NON_COLL\\arrow.gsc");

    red_arrow_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
            "scene\\wrek\\non_coll\\red_arr.gsc");

    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++COLLIDABLE LOADING %d\n", total);

    start_time2 = Frame_Count;
    DRIVER_Load();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("+++++DRIVER LOADING %d\n", total);

    start_time2 = Frame_Count;
    spline_ptr = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
            (char *) filenames[6]);

    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++MAIN SPLINE LOADING %d\n", total);

    LOAD_DrawFlashingPolyForLoading(4);
    start_time2 = Frame_Count;
    // the city
    THREAD_ThreadStruct.Start_Of_Major_Scene.voidptr = pointer_to_scene_buffer.voidptr;
    pointer_to_start_of_city_scene.voidptr = pointer_to_scene_buffer.voidptr;
    scene_ptr_a1 = NuGScnRead(&pointer_to_scene_buffer, (VARIPTR) (void *) (multi_scene_buffer + 13478216),
            (char *) filenames[5]);
    pointer_to_end_of_city_scene.voidptr = pointer_to_scene_buffer.voidptr;
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++MAIN CITY LOADING %d\n", total);

    switch (city_level) {
    case CITY_I2L:
        THREAD_LoadedScenaryInfo[I2L] = scene_ptr_a1;
        THREAD_LoadedCollisionLayer[I2L] = collision_buffer;
        THREAD_ThreadStruct.old_index = 2;
        break;
    case CITY_A2G:
        THREAD_LoadedScenaryInfo[A2G] = scene_ptr_a1;
        THREAD_LoadedCollisionLayer[A2G] = collision_buffer;
        THREAD_ThreadStruct.old_index = 0;
        break;
    }

    start_time2 = Frame_Count;
    NuSpecialFind(arrow_ptr, &arrow_obj, "arrow");

    SPLINE_Extract_Terrain_And_Splines(scene_ptr_a1);

    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++SPLINE EXTRACTION TIME %d\n", total);

    start_time2 = Frame_Count;

    collision_ptr_all = collision_buffer;

    LOAD_DrawFlashingPolyForLoading(5);
    terraininit(0, (VARIPTR *) &collision_ptr_all, 0, 0, (char *) filenames[7], scene_ptr_a1, 0);

    collision_ptr_all = collision_buffer;
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++TERRAIN LAYER LOADING %d\n", total);

    NuRndrSwapStreamBuffers();

    DATA_SetUpControlObjectType();

    start_time2 = Frame_Count;
    CAR_player_car_pointer_to_scene_buffer.voidptr = pointer_to_scene_buffer.voidptr;
    CAR_Init_Player_Car(2, 13478216);
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++CAR LOADING %d\n", total);

    start_time2 = Frame_Count;
    SNDMAN_Load();
    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++SOUND LOADING %d\n", total);

    backup_city_level = city_level;

    start_time2 = Frame_Count;

    DATA_LoadTheCollidableObjects(0);
    collides_already_loaded = 1;

    stop_load = Frame_Count;
    total = stop_load - start_time2;
    printf("++++++DATA_LoadTheCollidableObjects %d\n", total);

    NuMemDumpFn(100);

    DEBUG_MemoryLeft = (int) multi_scene_buffer + 13478216 - (int) pointer_to_scene_buffer.voidptr;

    stop_load = Frame_Count;
    total = stop_load - start_time;
    printf("++++++TOTAL =%d\n", total);
}

/*
================
LOAD_Release_Ingame_Specific

Releases all that LOAD_Load_Ingame_Specific has loaded.
================
*/
void LOAD_Release_Ingame_Specific(void)
{
    int lp;
    int i;

    THREAD_ThreadStruct.Load_Always_Load = 0;
    SNDMAN_ClearSound();
    DRIVER_Release();
    VEH_release();
    SCRIPT_release();
    PEDEST_release();
    YAKUZA_release();
    EDITOR_release();
    LENS_Release();
    for (i = 0; i < VAULT_SAFE; i++) {
        if (CAR_cars_to_load[i] & 1) {
            CAR_cars_to_load[i] += 4;
        }
    }
    CAR_Release_Player_Cars();

    LOAD_release_materials(MAT_MAP1, MAT_MAP1);
    LOAD_release_materials(MAT_GRASS, MAT_END_INGAME_MATERIALS);

    if (scene_ptr_a1) {
        NuGScnRemove(scene_ptr_a1);
    }

    if (scene_ptr_sky) {
        NuGScnRemove(scene_ptr_sky);
    }
    if (scene_ptr_sea) {
        NuGScnRemove(scene_ptr_sea);
    }
    for (lp = 0; lp < 5; lp++) {
        if (special_obj_dataptr[lp]) {
            NuGScnRemove(special_obj_dataptr[lp]);
            special_obj_dataptr[lp] = NULL;
        }
    }

    // those from 0 to 46, and 51 and 52, stay in memory
    for (lp = 47; lp < 74; lp++) {
        if (lp != 51 && lp != 52) {
            if (collide_objects_ptr[lp]) {
                NuGScnRemove(collide_objects_ptr[lp]);
                collide_objects_ptr[lp] = NULL;
            }
        }
    }

    if (trees_ptr) {
        NuGScnRemove(trees_ptr);
    }
    if (arrow_ptr) {
        NuGScnRemove(arrow_ptr);
    }
    if (red_arrow_ptr) {
        NuGScnRemove(red_arrow_ptr);
    }

    NuMemFreeFn(multi_scene_buffer, "code/load.c", 2399);
    NuMemFreeFn(collision_buffer, "code/load.c", 2400);

    ResetSkinning();
    can_use_terrain_buffer_as_load_buffer = 1;

    NuMemDumpFn(0);
}

/*
================
LOAD_DrawFlashingPolyForLoading

Draws the six dots at the right edge of the loading screen of a mission for ten frames: red for the parts that
are loaded, half red for the one that is next. loadstage is its number, 0 to 5.
================
*/
void LOAD_DrawFlashingPolyForLoading(short loadstage)
{
    short i;
    short k;
    short temp_x_off;
    short temp_y_off;

    NuPs2DisableAutoScreenSwap();

    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);

    temp_x_off = 24;
    temp_y_off = -2;

    for (i = 0; i < 10; i++) {
        NuRndrBeginScene(-1);

        SNDMAN_Update();
        NuSoundUpdate();
        SNDMAN_ResetFireAndForget();

        NuMtlAnimate(0.0f, 1);
        NuPs2ReadPad(pad0);
        NuPs2ReadPad(pad1);
        FONT_init_stored_letters();
        FONT_render_stored_letters();

        for (k = 0; k < 6; k++) {
            NuRndrRect2di(9536, (temp_x_off + 100 - (temp_y_off + 16) * k) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_BLACK]);
        }

        NuRndrRect2di(9536, (temp_x_off + 100 - (temp_y_off + 16) * loadstage) * 16, 256, 128, 0x80808080,
                materials2[MAT_LOAD_MIDRED]);

        for (k = 0; k < loadstage; k++) {
            NuRndrRect2di(9536, (temp_x_off + 100 - (temp_y_off + 16) * k) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_FULLRED]);
        }

        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    }
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);

    NuPs2EnableAutoScreenSwap();
}

/*
================
LOAD_DrawDotsForStartOfGame

Draws the dots of the first loading screen for ten frames, six to the right of the middle and six to the left
of it. loadstage is the number of the part that is next, 0 to 5.
================
*/
void LOAD_DrawDotsForStartOfGame(short loadstage)
{
    int i;
    int k;
    int temp_y_off;
    int temp_x_off;

    temp_y_off = 0;
    temp_x_off = 0;

    NuPs2DisableAutoScreenSwap();
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);

    for (i = 0; i < 10; i++) {
        NuRndrBeginScene(-1);

        SNDMAN_Update();
        NuSoundUpdate();
        SNDMAN_ResetFireAndForget();

        NuMtlAnimate(0.0f, 1);
        NuPs2ReadPad(pad0);
        NuPs2ReadPad(pad1);
        FONT_init_stored_letters();
        FONT_render_stored_letters();

        for (k = 0; k < 6; k++) {
            NuRndrRect2di((k * 22 + 375 + temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_BLACK]);
        }

        NuRndrRect2di((loadstage * 22 + 375 + temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                materials2[MAT_LOAD_MIDRED]);

        for (k = 0; k < loadstage; k++) {
            NuRndrRect2di((k * 22 + 375 + temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_FULLRED]);
        }

        for (k = 0; k < 6; k++) {
            NuRndrRect2di((245 - k * 22 - temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_BLACK]);
        }

        NuRndrRect2di((245 - loadstage * 22 - temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                materials2[MAT_LOAD_MIDRED]);

        for (k = 0; k < loadstage; k++) {
            NuRndrRect2di((245 - k * 22 - temp_x_off) * 16, (temp_y_off + 112) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_FULLRED]);
        }

        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    }
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);
    NuPs2EnableAutoScreenSwap();
}

/*
================
LOAD_DrawDotsForStartOfGame2

Draws the six dots for ten frames while the menus are loaded after a mission. loadstage is the number of the
part that is next, 0 to 5.
================
*/
void LOAD_DrawDotsForStartOfGame2(short loadstage)
{
    int i;
    int k;
    int temp_y_off;

    temp_y_off = 0;

    NuPs2DisableAutoScreenSwap();
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);

    for (i = 0; i < 10; i++) {
        NuRndrBeginScene(-1);

        SNDMAN_Update();
        NuSoundUpdate();
        SNDMAN_ResetFireAndForget();

        NuMtlAnimate(0.0f, 1);
        NuPs2ReadPad(pad0);
        NuPs2ReadPad(pad1);
        FONT_init_stored_letters();
        FONT_render_stored_letters();

        for (k = 0; k < 6; k++) {
            NuRndrRect2di((k * 26 + 343) * 16, (temp_y_off + 145) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_BLACK]);
        }

        NuRndrRect2di((loadstage * 26 + 343) * 16, (temp_y_off + 145) * 16, 256, 128, 0x80808080,
                materials2[MAT_LOAD_MIDRED]);

        for (k = 0; k < loadstage; k++) {
            NuRndrRect2di((k * 26 + 343) * 16, (temp_y_off + 145) * 16, 256, 128, 0x80808080,
                    materials2[MAT_LOAD_FULLRED]);
        }

        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    }
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
    }
    NuRndrSwapScreen(-1);
    NuPs2EnableAutoScreenSwap();
}
