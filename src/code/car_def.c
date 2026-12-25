// car_def.c -- the vehicles: loads their scenes and fills in the table of their properties

#include "common.h"

NUHSPECIAL mini[6];
CAR_TEMPLATE_TYPE car_template[NUMBER_OF_CAR_TEMPLATES];
CAR_TEMPLATE_TYPE y_car_template[8];
char CAR_cars_to_load[TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES];
char CAR_Mission_cars_to_preserve[TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES];
char CAR_template_list[TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES];
VARIPTR CAR_ped_vehicle_buffer_ptr;
NUGSCENE *mini_scene;
NUGSCENE *taxi_y_scene;
NUHSPECIAL taxi_y[8];
NUGSCENE *taxi_r_scene;
NUHSPECIAL taxi_r[8];
NUGSCENE *truck_scene;
NUHSPECIAL truck[8];
NUGSCENE *niktruck_scene;
NUHSPECIAL niktruck[8];
NUGSCENE *van_scene;
NUHSPECIAL van[8];
NUGSCENE *police_van_scene;
NUHSPECIAL police_van[8];
NUGSCENE *medical_scene;
NUHSPECIAL medical[8];
NUGSCENE *mixer_scene;
NUHSPECIAL mixer[8];
NUGSCENE *wagbus_scene;
NUHSPECIAL wagbus[8];
NUGSCENE *concrete_block_scene;
NUHSPECIAL concrete_block[2];
NUGSCENE *box_scene;
NUHSPECIAL box_car[4];
NUGSCENE *helicopter_scene;
NUHSPECIAL helicopter[6];
NUGSCENE *tram_scene;
NUHSPECIAL tram[9];
NUGSCENE *tram_blue_scene;
NUHSPECIAL tram_blue[9];
NUGSCENE *vault_safe_scene;
NUHSPECIAL vault_safe[8];
NUGSCENE *yakuza_scene;
NUHSPECIAL yakuza_special[8];
NUGSCENE *coupe_scene;
NUHSPECIAL coupe_special[8];
NUGSCENE *coupe_yellow_scene;
NUHSPECIAL coupe_yellow_special[8];
NUGSCENE *sedan_scene;
NUHSPECIAL sedan_special[8];
NUGSCENE *sedan_white_scene;
NUHSPECIAL sedan_white_special[8];
NUGSCENE *mx5_scene;
NUHSPECIAL mx5_special[8];
NUGSCENE *police_car_scene;
NUHSPECIAL police_car_special[8];
NUGSCENE *rv_green_scene;
NUHSPECIAL rv_green_special[8];
NUGSCENE *rv_white_scene;
NUHSPECIAL rv_white_special[8];
NUGSCENE *YELLOW_BUS_scene;
NUHSPECIAL YELLOW_BUS_special[8];
NUGSCENE *bubble_scene;
NUHSPECIAL bubble[13];
NUGSCENE *buggy_scene;
NUHSPECIAL buggy[10];
NUGSCENE *red_sports_car_scene;
NUHSPECIAL red_sports_car[15];
NUGSCENE *lotus_scene;
NUHSPECIAL lotus[17];
NUGSCENE *tiger_scene;
NUHSPECIAL tiger[15];
NUGSCENE *grey_ford_buggy_scene;
NUHSPECIAL grey_ford_buggy[18];
NUGSCENE *black_taxi_scene;
NUHSPECIAL black_taxi[19];
NUGSCENE *super_large_pickup_truck_scene;
NUHSPECIAL super_large_pickup_truck[13];
NUGSCENE *monster_truck_scene;
NUHSPECIAL monster_truck[13];
NUGSCENE *armoured_police_car_scene;
NUHSPECIAL armoured_police_car[15];
NUGSCENE *dust_cart_scene;
NUHSPECIAL dust_cart[8];
NUGSCENE *dump_truck_scene;
NUHSPECIAL dump_truck[7];
NUGSCENE *herc_plane_scene;
NUHSPECIAL herc_plane[7];
NUGSCENE *tanker_scene;
NUHSPECIAL tanker[8];

/*
================
CAR_flesh_out_bounding_box

Fills in the other six corners of a box from corner 1, which has the largest coordinates, and corner 4, which
has the smallest.
================
*/
void CAR_flesh_out_bounding_box(NUVEC *box)
{
    box[0].x = box[4].x;
    box[0].y = box[1].y;
    box[0].z = box[1].z;
    box[2].x = box[1].x;
    box[2].y = box[1].y;
    box[2].z = box[4].z;
    box[3].x = box[4].x;
    box[3].y = box[1].y;
    box[3].z = box[4].z;
    box[5].x = box[4].x;
    box[5].y = box[4].y;
    box[5].z = box[1].z;
    box[6].x = box[1].x;
    box[6].y = box[4].y;
    box[6].z = box[1].z;
    box[7].x = box[1].x;
    box[7].y = box[4].y;
    box[7].z = box[4].z;
}

/*
================
CAR_Release_Player_Cars

Removes the scene of every vehicle whose entry in CAR_cars_to_load has the flag 4, and takes the flag away.
================
*/
void CAR_Release_Player_Cars(void)
{
    if (CAR_cars_to_load[MINI] & 4) {
        CAR_cars_to_load[MINI] -= 4;
        NuGScnRemove(mini_scene);
    }
    if (CAR_cars_to_load[BUBBLE] & 4) {
        CAR_cars_to_load[BUBBLE] -= 4;
        NuGScnRemove(bubble_scene);
    }
    if (CAR_cars_to_load[BUGGY] & 4) {
        CAR_cars_to_load[BUGGY] -= 4;
        NuGScnRemove(buggy_scene);
    }
    if (CAR_cars_to_load[RED_SPORTS_CAR] & 4) {
        CAR_cars_to_load[RED_SPORTS_CAR] -= 4;
        NuGScnRemove(red_sports_car_scene);
    }
    if (CAR_cars_to_load[TIGER] & 4) {
        CAR_cars_to_load[TIGER] -= 4;
        NuGScnRemove(tiger_scene);
    }
    if (CAR_cars_to_load[LOTUS] & 4) {
        CAR_cars_to_load[LOTUS] -= 4;
        NuGScnRemove(lotus_scene);
    }
    if (CAR_cars_to_load[BLACK_TAXI] & 4) {
        CAR_cars_to_load[BLACK_TAXI] -= 4;
        NuGScnRemove(black_taxi_scene);
    }
    if (CAR_cars_to_load[GREY_FORD_BUGGY] & 4) {
        CAR_cars_to_load[GREY_FORD_BUGGY] -= 4;
        NuGScnRemove(grey_ford_buggy_scene);
    }
    if (CAR_cars_to_load[SUPER_LARGE_PICKUP_TRUCK] & 4) {
        CAR_cars_to_load[SUPER_LARGE_PICKUP_TRUCK] -= 4;
        NuGScnRemove(super_large_pickup_truck_scene);
    }
    if (CAR_cars_to_load[MONSTER_TRUCK] & 4) {
        CAR_cars_to_load[MONSTER_TRUCK] -= 4;
        NuGScnRemove(monster_truck_scene);
    }
    if (CAR_cars_to_load[ARMOURED_POLICE_CAR] & 4) {
        CAR_cars_to_load[ARMOURED_POLICE_CAR] -= 4;
        NuGScnRemove(armoured_police_car_scene);
    }
    if (CAR_cars_to_load[VAULT_SAFE] & 4) {
        CAR_cars_to_load[VAULT_SAFE] -= 4;
        NuGScnRemove(vault_safe_scene);
    }
    if (CAR_cars_to_load[TAXI_R] & 4) {
        CAR_cars_to_load[TAXI_R] -= 4;
        NuGScnRemove(taxi_r_scene);
    }
    if (CAR_cars_to_load[TAXI_Y] & 4) {
        CAR_cars_to_load[TAXI_Y] -= 4;
        NuGScnRemove(taxi_y_scene);
    }
    if (CAR_cars_to_load[TRUCK] & 4) {
        CAR_cars_to_load[TRUCK] -= 4;
        NuGScnRemove(truck_scene);
    }
    if (CAR_cars_to_load[NIKTRUCK] & 4) {
        CAR_cars_to_load[NIKTRUCK] -= 4;
        NuGScnRemove(niktruck_scene);
    }
    if (CAR_cars_to_load[VAN] & 4) {
        CAR_cars_to_load[VAN] -= 4;
        NuGScnRemove(van_scene);
    }
    if (CAR_cars_to_load[POLICE_VAN] & 4) {
        CAR_cars_to_load[POLICE_VAN] -= 4;
        NuGScnRemove(police_van_scene);
    }
    if (CAR_cars_to_load[YAKUZA] & 4) {
        CAR_cars_to_load[YAKUZA] -= 4;
        NuGScnRemove(yakuza_scene);
    }
    if (CAR_cars_to_load[COUPE] & 4) {
        CAR_cars_to_load[COUPE] -= 4;
        NuGScnRemove(coupe_scene);
    }
    if (CAR_cars_to_load[COUPE_YELLOW] & 4) {
        CAR_cars_to_load[COUPE_YELLOW] -= 4;
        NuGScnRemove(coupe_yellow_scene);
    }
    if (CAR_cars_to_load[DUST_CART] & 4) {
        CAR_cars_to_load[DUST_CART] -= 4;
        NuGScnRemove(dust_cart_scene);
    }
    if (CAR_cars_to_load[DUMP_TRUCK] & 4) {
        CAR_cars_to_load[DUMP_TRUCK] -= 4;
        NuGScnRemove(dump_truck_scene);
    }
    if (CAR_cars_to_load[HERC_PLANE] & 4) {
        CAR_cars_to_load[HERC_PLANE] -= 4;
        NuGScnRemove(herc_plane_scene);
    }
    if (CAR_cars_to_load[TANKER] & 4) {
        CAR_cars_to_load[TANKER] -= 4;
        NuGScnRemove(tanker_scene);
    }
    if (CAR_cars_to_load[SEDAN] & 4) {
        CAR_cars_to_load[SEDAN] -= 4;
        NuGScnRemove(sedan_scene);
    }
    if (CAR_cars_to_load[SEDAN_WHITE] & 4) {
        CAR_cars_to_load[SEDAN_WHITE] -= 4;
        NuGScnRemove(sedan_white_scene);
    }
    if (CAR_cars_to_load[MX5] & 4) {
        CAR_cars_to_load[MX5] -= 4;
        NuGScnRemove(mx5_scene);
    }
    if (CAR_cars_to_load[POLICE_CAR] & 4) {
        CAR_cars_to_load[POLICE_CAR] -= 4;
        NuGScnRemove(police_car_scene);
    }
    if (CAR_cars_to_load[RV_GREEN] & 4) {
        CAR_cars_to_load[RV_GREEN] -= 4;
        NuGScnRemove(rv_green_scene);
    }
    if (CAR_cars_to_load[RV_WHITE] & 4) {
        CAR_cars_to_load[RV_WHITE] -= 4;
        NuGScnRemove(rv_white_scene);
    }
    if (CAR_cars_to_load[MEDICAL] & 4) {
        CAR_cars_to_load[MEDICAL] -= 4;
        NuGScnRemove(medical_scene);
    }
    if (CAR_cars_to_load[MIXER] & 4) {
        CAR_cars_to_load[MIXER] -= 4;
        NuGScnRemove(mixer_scene);
    }
    if (CAR_cars_to_load[WAGBUS] & 4) {
        CAR_cars_to_load[WAGBUS] -= 4;
        NuGScnRemove(wagbus_scene);
    }
    if (CAR_cars_to_load[CONCRETE_BLOCK] & 4) {
        CAR_cars_to_load[CONCRETE_BLOCK] -= 4;
        NuGScnRemove(concrete_block_scene);
    }
    if (CAR_cars_to_load[BOX_CAR] & 4) {
        CAR_cars_to_load[BOX_CAR] -= 4;
        NuGScnRemove(box_scene);
    }
    if (CAR_cars_to_load[HELICOPTER] & 4) {
        CAR_cars_to_load[HELICOPTER] -= 4;
        NuGScnRemove(helicopter_scene);
    }
    if (CAR_cars_to_load[TRAM] & 4) {
        CAR_cars_to_load[TRAM] -= 4;
        NuGScnRemove(tram_scene);
    }
    if (CAR_cars_to_load[TRAM_BLUE] & 4) {
        CAR_cars_to_load[TRAM_BLUE] -= 4;
        NuGScnRemove(tram_blue_scene);
    }
    if (CAR_cars_to_load[YELLOW_BUS] & 4) {
        CAR_cars_to_load[YELLOW_BUS] -= 4;
        NuGScnRemove(YELLOW_BUS_scene);
    }
}

/*
================
CAR_Init_Player_Car

Loads the scene of every vehicle whose entry in CAR_cars_to_load has the flag 2, fills in its template, and
sets the entry to 1. MemFlag says where the scenes go: 1 is the front end's buffer, 2 the players' cars', 3
the permanent one; size is the size of that buffer. At the end the yakuza's vehicles get copies of the
templates in y_car_template.

The second argument of NuGScnRead is the end of the buffer, as nu2's union of pointers: the original adds size
anew for each call and has no variable for the sum.
================
*/
void CAR_Init_Player_Car(int MemFlag, int size)
{
    CAR_TEMPLATE_TYPE *ptr_to_template;
    VARIPTR temp_pointer_to_scene_buffer;
    NUGSPLINE *TempSpline;
    NUVEC *SplinePoint;
    char *temp_buffer;
    int i;
    NUVEC diff;
    float dist;
    float highest;

    switch (MemFlag) {
    case 1:
        temp_pointer_to_scene_buffer.voidptr = FE_pointer_to_scene_buffer.voidptr;
        temp_buffer = FE_scene_buffer;
        break;
    case 2:
        temp_pointer_to_scene_buffer.voidptr = CAR_player_car_pointer_to_scene_buffer.voidptr;
        temp_buffer = multi_scene_buffer;
        break;
    case 3:
        temp_pointer_to_scene_buffer.voidptr = Perm_Scene_Buffer_Pointer.voidptr;
        temp_buffer = Perm_Scene_Buffer;
        break;
    default:
        printf("CAR: Error CAR_Init_Player_Car was not called with correct MemFlag %d (USE 1 or 2) \n", MemFlag);
        exit(0);
        break;
    }

    for (i = 0; i < NUMBER_OF_CAR_TEMPLATES; i++) {
        if (CAR_cars_to_load[i] & 2) {
            ptr_to_template = &car_template[i];
            ptr_to_template->number_of_extra_specials = 0;
            ptr_to_template->COM_FOR_FORCES.z = 0.0f;
            ptr_to_template->COM_FOR_FORCES.y = 2.0f;

            // the same value either way: the test leaves no instruction in this release, but July's build has the code
            // for it
            if (i < TAXI_R) {
                ptr_to_template->default_shunt_ability = 1.0f;
            } else {
                ptr_to_template->default_shunt_ability = 1.0f;
            }
            ptr_to_template->number_of_exhausts = 0;

            ptr_to_template->HORIZ_VEL_DAMP = 0.999f;
            if (i >= TAXI_R && i != YAKUZA) {
                ptr_to_template->HORIZ_VEL_DAMP = 0.99f;
            }
            ptr_to_template->VERTI_VEL_DAMP = 0.99f;
            ptr_to_template->ROT_VEL_DAMPING = 0.97f;

            ptr_to_template->FRICTION_TOP_SPEED = 20.0f;
            ptr_to_template->FRICTION_LOW_SPEED = 20.0f;
            ptr_to_template->FRONT_WHEEL_FRICTION_WEIGHTING = 0.1f;
            if (i >= TAXI_R && i != YAKUZA) {
                ptr_to_template->FRICTION_TOP_SPEED = 15.0f;
                ptr_to_template->FRICTION_LOW_SPEED = 30.0f;
                ptr_to_template->FRONT_WHEEL_FRICTION_WEIGHTING = 0.2f;
            }
            ptr_to_template->SUS_DAMPING = 0.5f;

            ptr_to_template->SPEED_FOR_THRUST_CUTOUT = 3.0f;
            if (i >= TAXI_R && i != YAKUZA) {
                ptr_to_template->SPEED_FOR_THRUST_CUTOUT = 2.75f;
            }
            ptr_to_template->MAX_STEERING = 0x2000;
            ptr_to_template->MAX_SPEED_STEERING_SCALING = 0.33f;
            ptr_to_template->LOW_SPEED_THRUST_SCALING = 3.0f;
            if (i >= TAXI_R && i != YAKUZA) {
                ptr_to_template->LOW_SPEED_THRUST_SCALING = 0.5f;
            }
            ptr_to_template->SKID_THRESHOLD = 3.0f;
            ptr_to_template->ambient_light_adjuster = 1.0f;
            ptr_to_template->suspension_bend = 0.0f;
            ptr_to_template->tyre_width = 0.8f;
            ptr_to_template->CONSTANT_CAR_THRUST = 2.5f;
            if (i >= TAXI_R && i != YAKUZA) {
                ptr_to_template->CONSTANT_CAR_THRUST = 15.0f;
            }
            ptr_to_template->ROTATING_WHEEL_SPEED = -3200.0f;

            ptr_to_template->WALL_COLLISION_ELAST = 0.05f;
            ptr_to_template->WALL_COLLISION_FRICTION = 0.98f;
        }
    }

    // leaves room for two cars of the players, each as large as car02. The vehicles from COUPE on are loaded behind it
    if (SS_game_state == LOAD_THREAD_LOAD) {
        VARIPTR temp_ptr;

        temp_ptr.voidptr = temp_pointer_to_scene_buffer.voidptr;
        mini_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car02.gsc");

        NuGScnRemove(mini_scene);
        mini_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car02.gsc");

        NuGScnRemove(mini_scene);

        CAR_ped_vehicle_buffer_ptr.voidptr = temp_pointer_to_scene_buffer.voidptr;
        temp_pointer_to_scene_buffer.voidptr = temp_ptr.voidptr;
    }

    if (CAR_cars_to_load[MINI] & 2) {
        ptr_to_template = &car_template[MINI];
        strcpy(ptr_to_template->name, "Mini");
        mini_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\mini.gsc");

        if (!NuSpecialFind(mini_scene, &mini[0], "MiniBody")) {
            printf("Failed to load vehicle %d.\n", 1);
        }
        if (!NuSpecialFind(mini_scene, &mini[1], "RefMapShell")) {
            printf("Failed to load vehicle %d.\n", 1);
        }
        if (!NuSpecialFind(mini_scene, &mini[2], "MiniWheel")) {
            printf("Failed to load vehicle %d.\n", 1);
        }

        ptr_to_template->high_poly_special = &mini[0];
        ptr_to_template->low_poly_special = &mini[0];
        ptr_to_template->high_poly_wheel_special = &mini[2];
        ptr_to_template->enviroment_map_special = &mini[1];
        ptr_to_template->damaged_poly_special = &mini[0];
        ptr_to_template->low_poly_wheels_special = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_extra_specials = 0;
        ptr_to_template->is_car = IS_CAR;

        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.2f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -5.3f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.2f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -5.3f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.2f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.3f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.2f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.3f;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.74f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.29f;

        ptr_to_template->bounding_box[4].x = -4.0f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -8.0f;

        ptr_to_template->bounding_box[1].x = 4.0f;
        ptr_to_template->bounding_box[1].y = 6.0f;
        ptr_to_template->bounding_box[1].z = 9.0f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 1.5f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 3;

        ptr_to_template->centre_of_collision_sphere[1].x = -1.5f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -3.5f;
        ptr_to_template->radius_of_collision_sphere[1] = 3;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 4;

        ptr_to_template->centre_of_collision_sphere[3].x = 1.5f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 3.5f;
        ptr_to_template->radius_of_collision_sphere[3] = 3;

        ptr_to_template->centre_of_collision_sphere[4].x = -1.5f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[4] = 3;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[BUBBLE] & 2) {
        ptr_to_template = &car_template[BUBBLE];
        strcpy(ptr_to_template->name, "Bubble");
        bubble_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car00.gsc");

        printf("Found 1object %d\n", NuSpecialFind(bubble_scene, &bubble[0], "Car00Main"));
        printf("Found 2object %d\n", NuSpecialFind(bubble_scene, &bubble[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(bubble_scene, &bubble[2], "Car00Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(bubble_scene, &bubble[3], "DoorLeft"));
        printf("Found 5object %d\n", NuSpecialFind(bubble_scene, &bubble[4], "DoorRight"));
        printf("Found 6object %d\n", NuSpecialFind(bubble_scene, &bubble[5], "FrontLight_L"));
        printf("Found 7object %d\n", NuSpecialFind(bubble_scene, &bubble[6], "FrontLight_R"));
        printf("Found 8object %d\n", NuSpecialFind(bubble_scene, &bubble[7], "Car00TopLight"));
        printf("Found 8object %d\n", NuSpecialFind(bubble_scene, &bubble[8], "BrakeLight"));
        printf("Found 8object %d\n", NuSpecialFind(bubble_scene, &bubble[9], "HeadLights"));
        printf("Found 8object %d\n", NuSpecialFind(bubble_scene, &bubble[10], "DoorLeft_Shell"));
        printf("Found 8object %d\n", NuSpecialFind(bubble_scene, &bubble[11], "DoorRight_Shell"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(bubble_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(bubble_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &bubble[0];
        ptr_to_template->enviroment_map_special = &bubble[1];
        ptr_to_template->high_poly_wheel_special = &bubble[2];
        ptr_to_template->low_poly_special = &bubble[0];
        ptr_to_template->damaged_poly_special = &bubble[0];
        ptr_to_template->bmp_index = 1;
        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 5.75f;
        ptr_to_template->rocket_pos.z = -2.699f;

        ptr_to_template->number_of_extra_specials = 7;
        ptr_to_template->extra_poly_special[0] = &bubble[3];
        ptr_to_template->off_at_damage_state[0] = 3;
        ptr_to_template->extra_poly_special[1] = &bubble[4];
        ptr_to_template->off_at_damage_state[1] = 4;
        ptr_to_template->extra_poly_special[2] = &bubble[5];
        ptr_to_template->off_at_damage_state[2] = 1;
        ptr_to_template->extra_poly_special[3] = &bubble[6];
        ptr_to_template->off_at_damage_state[3] = 1;
        ptr_to_template->extra_poly_special[4] = &bubble[7];
        ptr_to_template->off_at_damage_state[4] = 2;
        ptr_to_template->extra_poly_special[5] = &bubble[10];
        ptr_to_template->off_at_damage_state[5] = 3;
        ptr_to_template->extra_poly_special[6] = &bubble[11];
        ptr_to_template->off_at_damage_state[6] = 4;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &bubble[8];
        ptr_to_template->head_light = &bubble[9];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;
        ptr_to_template->SNDMAN_engine_type = 2;
        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.4f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 0.85f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.52f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -4.125f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.52f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -4.125f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.52f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 4.125f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.52f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 4.125f;

        ptr_to_template->bounding_box[4].x = -4.51f;
        ptr_to_template->bounding_box[4].y = -0.55f;
        ptr_to_template->bounding_box[4].z = -6.6f;

        ptr_to_template->bounding_box[1].x = 4.51f;
        ptr_to_template->bounding_box[1].y = 5.5f;
        ptr_to_template->bounding_box[1].z = 6.6f;

        ptr_to_template->number_of_collision_spheres = 6;

        ptr_to_template->centre_of_collision_sphere[0].x = 1.65f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -3.85f;
        ptr_to_template->radius_of_collision_sphere[0] = 3;

        ptr_to_template->centre_of_collision_sphere[1].x = -1.65f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -3.85f;
        ptr_to_template->radius_of_collision_sphere[1] = 3;

        ptr_to_template->centre_of_collision_sphere[2].x = 1.65f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 3;

        ptr_to_template->centre_of_collision_sphere[3].x = -1.65f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 3;

        ptr_to_template->centre_of_collision_sphere[4].x = 1.65f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 3.85f;
        ptr_to_template->radius_of_collision_sphere[4] = 3;

        ptr_to_template->centre_of_collision_sphere[5].x = -1.65f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 3.85f;
        ptr_to_template->radius_of_collision_sphere[5] = 3;

        ptr_to_template->tyre_width = 0.6f;
        ptr_to_template->COM_FOR_FORCES.y = 1.5f;
        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[BUGGY] & 2) {
        ptr_to_template = &car_template[BUGGY];
        strcpy(ptr_to_template->name, "Buggy");
        buggy_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car01.gsc");

        printf("Found 1object %d\n", NuSpecialFind(buggy_scene, &buggy[0], "Car01_Main"));
        printf("Found 2object %d\n", NuSpecialFind(buggy_scene, &buggy[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(buggy_scene, &buggy[2], "Car01_Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(buggy_scene, &buggy[3], "Car01_Bonnet"));
        printf("Found 5object %d\n", NuSpecialFind(buggy_scene, &buggy[4], "Car01_FrontLight_L"));
        printf("Found 6object %d\n", NuSpecialFind(buggy_scene, &buggy[5], "Car01_FrontLight_R"));
        printf("Found 7object %d\n", NuSpecialFind(buggy_scene, &buggy[6], "Car01_FrontBumper"));
        printf("Found 7object %d\n", NuSpecialFind(buggy_scene, &buggy[7], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(buggy_scene, &buggy[8], "HeadLights"));
        printf("Found 7object %d\n", NuSpecialFind(buggy_scene, &buggy[9], "Bonnet_Ref"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(buggy_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(buggy_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;
        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &buggy[0];
        ptr_to_template->enviroment_map_special = &buggy[1];
        ptr_to_template->high_poly_wheel_special = &buggy[2];
        ptr_to_template->low_poly_special = &buggy[0];
        ptr_to_template->damaged_poly_special = &buggy[0];
        ptr_to_template->bmp_index = 0;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 3.349f;
        ptr_to_template->rocket_pos.z = -7.05f;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->number_of_extra_specials = 5;
        ptr_to_template->extra_poly_special[0] = &buggy[3];
        ptr_to_template->off_at_damage_state[0] = 4;
        ptr_to_template->extra_poly_special[1] = &buggy[4];
        ptr_to_template->off_at_damage_state[1] = 1;
        ptr_to_template->extra_poly_special[2] = &buggy[5];
        ptr_to_template->off_at_damage_state[2] = 2;
        ptr_to_template->extra_poly_special[3] = &buggy[6];
        ptr_to_template->off_at_damage_state[3] = 3;
        ptr_to_template->extra_poly_special[4] = &buggy[9];
        ptr_to_template->off_at_damage_state[4] = 4;

        ptr_to_template->head_light = &buggy[8];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &buggy[7];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.3f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.96f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.93f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.96f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.93f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 4.4f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.4f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 4.4f;

        ptr_to_template->bounding_box[4].x = -5.0f;
        ptr_to_template->bounding_box[4].y = -0.5f;
        ptr_to_template->bounding_box[4].z = -9.0f;

        ptr_to_template->bounding_box[1].x = 5.0f;
        ptr_to_template->bounding_box[1].y = 5.0f;
        ptr_to_template->bounding_box[1].z = 8.0f;

        ptr_to_template->number_of_collision_spheres = 6;

        ptr_to_template->centre_of_collision_sphere[0].x = 2.2f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.05f;
        ptr_to_template->radius_of_collision_sphere[0] = 4;

        ptr_to_template->centre_of_collision_sphere[1].x = -2.2f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -6.05f;
        ptr_to_template->radius_of_collision_sphere[1] = 4;

        ptr_to_template->centre_of_collision_sphere[2].x = 2.2f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -0.55f;
        ptr_to_template->radius_of_collision_sphere[2] = 4;

        ptr_to_template->centre_of_collision_sphere[3].x = -2.2f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -0.55f;
        ptr_to_template->radius_of_collision_sphere[3] = 4;

        ptr_to_template->centre_of_collision_sphere[4].x = 2.2f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 4.95f;
        ptr_to_template->radius_of_collision_sphere[4] = 4;

        ptr_to_template->centre_of_collision_sphere[5].x = -2.2f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 4.95f;
        ptr_to_template->radius_of_collision_sphere[5] = 4;

        ptr_to_template->suspension_bend = 3000.0f;
        ptr_to_template->tyre_width = 1.2f;
        ptr_to_template->COM_FOR_FORCES.z = -2.2f;

        ptr_to_template->FRICTION_TOP_SPEED = 23.0f;
        ptr_to_template->FRICTION_LOW_SPEED = 23.0f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[RED_SPORTS_CAR] & 2) {
        ptr_to_template = &car_template[RED_SPORTS_CAR];
        strcpy(ptr_to_template->name, "RedSportsCar");
        red_sports_car_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car05.gsc");

        printf("Found 1object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[1], "MainBody_Shell"));
        printf("Found 3object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[3], "Bonnet"));
        printf("Found 5object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[4], "DoorLeft"));
        printf("Found 6object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[5], "DoorRight"));
        printf("Found 7object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[6], "EngineObj"));
        printf("Found 8object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[7], "Bonnet_Shell"));
        printf("Found 9object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[8], "RearWindowCover"));
        printf("Found 10object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[9], "DoorLeft_Shell"));
        printf("Found 11object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[10], "DoorRight_Shell"));
        printf("Found 12object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[11], "RearPanel"));
        printf("Found 13object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[12], "RearPanel_Shell"));
        printf("Found 12object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[13], "BrakeLight"));
        printf("Found 12object %d\n", NuSpecialFind(red_sports_car_scene, &red_sports_car[14], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(red_sports_car_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(red_sports_car_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;
        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &red_sports_car[0];
        ptr_to_template->enviroment_map_special = &red_sports_car[1];
        ptr_to_template->high_poly_wheel_special = &red_sports_car[2];
        ptr_to_template->low_poly_special = &red_sports_car[0];
        ptr_to_template->damaged_poly_special = &red_sports_car[0];
        ptr_to_template->bmp_index = 6;
        ptr_to_template->SNDMAN_engine_type = 1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 4.59f;
        ptr_to_template->rocket_pos.z = 0.49f;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &red_sports_car[13];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->number_of_extra_specials = 10;
        ptr_to_template->extra_poly_special[0] = &red_sports_car[3];
        ptr_to_template->off_at_damage_state[0] = 1;
        ptr_to_template->extra_poly_special[1] = &red_sports_car[4];
        ptr_to_template->off_at_damage_state[1] = 2;
        ptr_to_template->extra_poly_special[2] = &red_sports_car[5];
        ptr_to_template->off_at_damage_state[2] = 3;
        ptr_to_template->extra_poly_special[3] = &red_sports_car[6];
        ptr_to_template->off_at_damage_state[3] = 100;
        ptr_to_template->extra_poly_special[4] = &red_sports_car[7];
        ptr_to_template->off_at_damage_state[4] = 1;
        ptr_to_template->extra_poly_special[5] = &red_sports_car[8];
        ptr_to_template->off_at_damage_state[5] = 4;
        ptr_to_template->extra_poly_special[6] = &red_sports_car[9];
        ptr_to_template->off_at_damage_state[6] = 2;
        ptr_to_template->extra_poly_special[7] = &red_sports_car[10];
        ptr_to_template->off_at_damage_state[7] = 3;
        ptr_to_template->extra_poly_special[8] = &red_sports_car[11];
        ptr_to_template->off_at_damage_state[8] = 4;
        ptr_to_template->extra_poly_special[9] = &red_sports_car[12];
        ptr_to_template->off_at_damage_state[9] = 4;

        ptr_to_template->head_light = &red_sports_car[14];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.15f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.45f - 0.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -5.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.1f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -5.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.1f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.875f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.1f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.875f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.99f;
        ptr_to_template->bounding_box[4].z = -9.68f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 3.85f;
        ptr_to_template->bounding_box[1].z = 9.68f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[0] = 4;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[1] = 4;

        ptr_to_template->centre_of_collision_sphere[2].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[2] = 4;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[3] = 4;

        ptr_to_template->centre_of_collision_sphere[4].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[4] = 4;

        ptr_to_template->centre_of_collision_sphere[5].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[5] = 4;

        ptr_to_template->centre_of_collision_sphere[6].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[6] = 4;

        ptr_to_template->centre_of_collision_sphere[7].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[7] = 4;

        ptr_to_template->CONSTANT_CAR_THRUST = 2.7f;
        ptr_to_template->suspension_bend = 2000.0f;
        ptr_to_template->tyre_width = 0.8f;
        ptr_to_template->default_shunt_ability = 0.9f;
    }

    if (CAR_cars_to_load[TIGER] & 2) {
        ptr_to_template = &car_template[TIGER];
        strcpy(ptr_to_template->name, "TIGER");
        tiger_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car07.gsc");

        printf("Found 1object %d\n", NuSpecialFind(tiger_scene, &tiger[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(tiger_scene, &tiger[1], "MainBody_Shell"));
        printf("Found 3object %d\n", NuSpecialFind(tiger_scene, &tiger[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(tiger_scene, &tiger[3], "Bonnet"));
        printf("Found 5object %d\n", NuSpecialFind(tiger_scene, &tiger[4], "DoorLeft"));
        printf("Found 6object %d\n", NuSpecialFind(tiger_scene, &tiger[5], "DoorRight"));
        printf("Found 7object %d\n", NuSpecialFind(tiger_scene, &tiger[6], "EngineObj"));
        printf("Found 8object %d\n", NuSpecialFind(tiger_scene, &tiger[7], "Bonnet_Shell"));
        printf("Found 9object %d\n", NuSpecialFind(tiger_scene, &tiger[8], "DoorLeft_Shell"));
        printf("Found 10bject %d\n", NuSpecialFind(tiger_scene, &tiger[9], "DoorRight_Shell"));
        printf("Found 11object %d\n", NuSpecialFind(tiger_scene, &tiger[10], "Tail"));
        printf("Found 12object %d\n", NuSpecialFind(tiger_scene, &tiger[11], "Tail_Shell"));
        printf("Found 12object %d\n", NuSpecialFind(tiger_scene, &tiger[12], "BrakeLight"));
        printf("Found 12object %d\n", NuSpecialFind(tiger_scene, &tiger[13], "HeadLights"));
        printf("Found 12object %d\n", NuSpecialFind(tiger_scene, &tiger[14], "BlankWindows"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(tiger_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(tiger_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &tiger[0];
        ptr_to_template->enviroment_map_special = &tiger[1];
        ptr_to_template->high_poly_wheel_special = &tiger[2];
        ptr_to_template->low_poly_special = &tiger[0];
        ptr_to_template->damaged_poly_special = &tiger[0];
        ptr_to_template->bmp_index = 9;
        ptr_to_template->SNDMAN_engine_type = 1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 4.59f;
        ptr_to_template->rocket_pos.z = 0.49f;

        ptr_to_template->number_of_extra_specials = 9;
        ptr_to_template->extra_poly_special[0] = &tiger[3];
        ptr_to_template->off_at_damage_state[0] = 1;
        ptr_to_template->extra_poly_special[1] = &tiger[4];
        ptr_to_template->off_at_damage_state[1] = 3;
        ptr_to_template->extra_poly_special[2] = &tiger[5];
        ptr_to_template->off_at_damage_state[2] = 2;
        ptr_to_template->extra_poly_special[3] = &tiger[6];
        ptr_to_template->off_at_damage_state[3] = 100;
        ptr_to_template->extra_poly_special[4] = &tiger[7];
        ptr_to_template->off_at_damage_state[4] = 1;
        ptr_to_template->extra_poly_special[5] = &tiger[8];
        ptr_to_template->off_at_damage_state[5] = 3;
        ptr_to_template->extra_poly_special[6] = &tiger[9];
        ptr_to_template->off_at_damage_state[6] = 2;
        ptr_to_template->extra_poly_special[7] = &tiger[10];
        ptr_to_template->off_at_damage_state[7] = 4;
        ptr_to_template->extra_poly_special[8] = &tiger[11];
        ptr_to_template->off_at_damage_state[8] = 4;
        ptr_to_template->draw_for_ai_only = &tiger[14];

        ptr_to_template->brake_light = &tiger[12];
        ptr_to_template->head_light = &tiger[13];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.8f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.45f - 0.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.125f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -5.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.125f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -5.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.125f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.875f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.125f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.875f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.99f;
        ptr_to_template->bounding_box[4].z = -9.68f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 3.85f;
        ptr_to_template->bounding_box[1].z = 9.68f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[0] = 4;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[1] = 4;

        ptr_to_template->centre_of_collision_sphere[2].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[2] = 4;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[3] = 4;

        ptr_to_template->centre_of_collision_sphere[4].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[4] = 4;

        ptr_to_template->centre_of_collision_sphere[5].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[5] = 4;

        ptr_to_template->centre_of_collision_sphere[6].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[6] = 4;

        ptr_to_template->centre_of_collision_sphere[7].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[7] = 4;

        ptr_to_template->CONSTANT_CAR_THRUST = 2.9f;
        ptr_to_template->tyre_width = 0.8f;
        ptr_to_template->default_shunt_ability = 0.9f;
    }

    if (CAR_cars_to_load[LOTUS] & 2) {
        ptr_to_template = &car_template[LOTUS];
        strcpy(ptr_to_template->name, "LOTUS");
        lotus_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car15.gsc");

        printf("Found 1object %d\n", NuSpecialFind(lotus_scene, &lotus[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(lotus_scene, &lotus[1], "RefMapShell"));
        printf("Found 13object %d\n", NuSpecialFind(lotus_scene, &lotus[2], "Wheel"));
        printf("Found 3object %d\n", NuSpecialFind(lotus_scene, &lotus[3], "EngineCoverLeft"));
        printf("Found 13object %d\n", NuSpecialFind(lotus_scene, &lotus[4], "EngineCoverRight"));
        printf("Found 5object %d\n", NuSpecialFind(lotus_scene, &lotus[5], "DoorLeft"));
        printf("Found 6object %d\n", NuSpecialFind(lotus_scene, &lotus[6], "DoorRight"));
        printf("Found 10object %d\n", NuSpecialFind(lotus_scene, &lotus[7], "DoorLeftShell"));
        printf("Found 11object %d\n", NuSpecialFind(lotus_scene, &lotus[8], "DoorRight_Shell"));
        printf("Found 4object %d\n", NuSpecialFind(lotus_scene, &lotus[9], "Bonnet"));
        printf("Found 8object %d\n", NuSpecialFind(lotus_scene, &lotus[10], "Bonnet_Shell"));
        printf("Found 9object %d\n", NuSpecialFind(lotus_scene, &lotus[11], "RearBumper"));
        printf("Found 12object %d\n", NuSpecialFind(lotus_scene, &lotus[12], "Tail"));
        printf("Found 12object %d\n", NuSpecialFind(lotus_scene, &lotus[13], "BrakeLight"));

        printf("Found 12object %d\n", NuSpecialFind(lotus_scene, &lotus[14], "EngineGlow"));
        printf("Found 12object %d\n", NuSpecialFind(lotus_scene, &lotus[15], "HeadLights"));
        printf("Found 12object %d\n", NuSpecialFind(lotus_scene, &lotus[16], "JetCone"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(lotus_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(lotus_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &lotus[0];
        ptr_to_template->enviroment_map_special = &lotus[1];
        ptr_to_template->high_poly_wheel_special = &lotus[2];
        ptr_to_template->low_poly_special = &lotus[0];
        ptr_to_template->damaged_poly_special = &lotus[0];
        ptr_to_template->bmp_index = 8;
        ptr_to_template->SNDMAN_engine_type = 1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 4.29f;
        ptr_to_template->rocket_pos.z = 1.39f;

        ptr_to_template->number_of_extra_specials = 10;
        ptr_to_template->extra_poly_special[0] = &lotus[3];
        ptr_to_template->off_at_damage_state[0] = 1;
        ptr_to_template->extra_poly_special[1] = &lotus[4];
        ptr_to_template->off_at_damage_state[1] = 1;
        ptr_to_template->extra_poly_special[2] = &lotus[5];
        ptr_to_template->off_at_damage_state[2] = 3;
        ptr_to_template->extra_poly_special[3] = &lotus[6];
        ptr_to_template->off_at_damage_state[3] = 2;
        ptr_to_template->extra_poly_special[4] = &lotus[7];
        ptr_to_template->off_at_damage_state[4] = 3;
        ptr_to_template->extra_poly_special[5] = &lotus[8];
        ptr_to_template->off_at_damage_state[5] = 2;
        ptr_to_template->extra_poly_special[6] = &lotus[9];
        ptr_to_template->off_at_damage_state[6] = 1;
        ptr_to_template->extra_poly_special[7] = &lotus[10];
        ptr_to_template->off_at_damage_state[7] = 1;
        ptr_to_template->extra_poly_special[8] = &lotus[11];
        ptr_to_template->off_at_damage_state[8] = 4;
        ptr_to_template->extra_poly_special[9] = &lotus[12];
        ptr_to_template->off_at_damage_state[9] = 4;

        ptr_to_template->head_light = &lotus[15];

        ptr_to_template->draw_glows = 1;
        ptr_to_template->number_of_glows = 4;
        ptr_to_template->glow_object = &lotus[14];
        ptr_to_template->cone_object = &lotus[16];
        ptr_to_template->number_of_cone_objects = 2;
        ptr_to_template->cone_pos[0].x = -1.75f;
        ptr_to_template->cone_pos[0].y = 3.45f;
        ptr_to_template->cone_pos[0].z = 10.6f;
        ptr_to_template->cone_pos[1].x = 1.75f;
        ptr_to_template->cone_pos[1].y = 3.45f;
        ptr_to_template->cone_pos[1].z = 10.6f;
        ptr_to_template->glow_pos[0].x = 1.75f;
        ptr_to_template->glow_pos[0].y = 3.45f;
        ptr_to_template->glow_pos[0].z = 10.4f;
        ptr_to_template->glow_pos[1].x = -1.75f;
        ptr_to_template->glow_pos[1].y = 3.45f;
        ptr_to_template->glow_pos[1].z = 10.4f;
        ptr_to_template->glow_pos[2].x = 1.75f;
        ptr_to_template->glow_pos[2].y = 3.45f;
        ptr_to_template->glow_pos[2].z = 10.85f;
        ptr_to_template->glow_pos[3].x = -1.75f;
        ptr_to_template->glow_pos[3].y = 3.45f;
        ptr_to_template->glow_pos[3].z = 10.85f;
        ptr_to_template->glow_rgb[0].x = 0.5f;
        ptr_to_template->glow_rgb[0].y = 0.5f;
        ptr_to_template->glow_rgb[0].z = 0.0f;
        ptr_to_template->glow_rgb[1].x = 1.0f;
        ptr_to_template->glow_rgb[1].y = 1.0f;
        ptr_to_template->glow_rgb[1].z = 0.0f;
        ptr_to_template->glow_rgb[2].x = 1.0f;
        ptr_to_template->glow_rgb[2].y = 1.0f;
        ptr_to_template->glow_rgb[2].z = 5.0f;
        ptr_to_template->glow_min_scale = 0.0f;
        ptr_to_template->glow_max_scale = 1.8f;

        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &lotus[13];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->engine_flicker = 15;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.75f + 0.85f - 0.05f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -5.3f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -5.3f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.8f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.8f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.99f;
        ptr_to_template->bounding_box[4].z = -9.68f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 3.85f;
        ptr_to_template->bounding_box[1].z = 9.0f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[0] = 4;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -6.138f;
        ptr_to_template->radius_of_collision_sphere[1] = 4;

        ptr_to_template->centre_of_collision_sphere[2].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.2f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[2] = 4;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.046f;
        ptr_to_template->radius_of_collision_sphere[3] = 4;

        ptr_to_template->centre_of_collision_sphere[4].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[4] = 4;

        ptr_to_template->centre_of_collision_sphere[5].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 2.046f;
        ptr_to_template->radius_of_collision_sphere[5] = 4;

        ptr_to_template->centre_of_collision_sphere[6].x = -0.858f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[6] = 4;

        ptr_to_template->centre_of_collision_sphere[7].x = 0.858f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 6.138f;
        ptr_to_template->radius_of_collision_sphere[7] = 4;

        ptr_to_template->CONSTANT_CAR_THRUST = 2.9f;
        ptr_to_template->tyre_width = 0.8f;
        ptr_to_template->default_shunt_ability = 0.9f;
    }

    if (CAR_cars_to_load[GREY_FORD_BUGGY] & 2) {
        ptr_to_template = &car_template[GREY_FORD_BUGGY];
        strcpy(ptr_to_template->name, "GreyFordBuggy");
        grey_ford_buggy_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car11.gsc");

        printf("Found 1object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[1], "MainBodyShell"));
        printf("Found 3object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[3], "Bonnet"));
        printf("Found 8object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[4], "Bonnet_Shell"));
        printf("Found 5object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[5], "PanelFrontLeft"));
        printf("Found 6object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[6], "PanelFrontLeft_Shell"));
        printf("Found 7object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[7], "PanelFrontRight"));
        printf("Found 9object %d\n",
                NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[8], "PanelFrontRight_Shell"));
        printf("Found 10object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[9], "PanelRearLeft"));
        printf("Found 11object %d\n",
                NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[10], "PanelRearLeft_Shell"));
        printf("Found 12object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[11], "PanelRearRight"));
        printf("Found 13object %d\n",
                NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[12], "PanelRearRight_Shell"));
        printf("Found 14object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[13], "BumperRear"));
        printf("Found 15object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[14], "BumperRear_Shell"));
        printf("Found 16object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[15], "BumperFront"));
        printf("Found 16object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[16], "BrakeLight"));
        printf("Found 16object %d\n", NuSpecialFind(grey_ford_buggy_scene, &grey_ford_buggy[17], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(grey_ford_buggy_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(grey_ford_buggy_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &grey_ford_buggy[0];
        ptr_to_template->enviroment_map_special = &grey_ford_buggy[1];
        ptr_to_template->high_poly_wheel_special = &grey_ford_buggy[2];
        ptr_to_template->low_poly_special = &grey_ford_buggy[0];
        ptr_to_template->damaged_poly_special = &grey_ford_buggy[0];
        ptr_to_template->bmp_index = 2;
        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 4.59f;
        ptr_to_template->rocket_pos.z = 4.199f;

        ptr_to_template->number_of_extra_specials = 13;
        ptr_to_template->extra_poly_special[0] = &grey_ford_buggy[3];
        ptr_to_template->off_at_damage_state[0] = 2;
        ptr_to_template->extra_poly_special[1] = &grey_ford_buggy[4];
        ptr_to_template->off_at_damage_state[1] = 2;
        ptr_to_template->extra_poly_special[2] = &grey_ford_buggy[5];
        ptr_to_template->off_at_damage_state[2] = 3;
        ptr_to_template->extra_poly_special[3] = &grey_ford_buggy[6];
        ptr_to_template->off_at_damage_state[3] = 3;
        ptr_to_template->extra_poly_special[4] = &grey_ford_buggy[7];
        ptr_to_template->off_at_damage_state[4] = 3;
        ptr_to_template->extra_poly_special[5] = &grey_ford_buggy[8];
        ptr_to_template->off_at_damage_state[5] = 3;
        ptr_to_template->extra_poly_special[6] = &grey_ford_buggy[9];
        ptr_to_template->off_at_damage_state[6] = 4;
        ptr_to_template->extra_poly_special[7] = &grey_ford_buggy[10];
        ptr_to_template->off_at_damage_state[7] = 4;
        ptr_to_template->extra_poly_special[8] = &grey_ford_buggy[11];
        ptr_to_template->off_at_damage_state[8] = 4;
        ptr_to_template->extra_poly_special[9] = &grey_ford_buggy[12];
        ptr_to_template->off_at_damage_state[9] = 4;
        ptr_to_template->extra_poly_special[10] = &grey_ford_buggy[13];
        ptr_to_template->off_at_damage_state[10] = 1;
        ptr_to_template->extra_poly_special[11] = &grey_ford_buggy[14];
        ptr_to_template->off_at_damage_state[11] = 1;
        ptr_to_template->extra_poly_special[12] = &grey_ford_buggy[15];
        ptr_to_template->off_at_damage_state[12] = 1;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &grey_ford_buggy[16];
        ptr_to_template->head_light = &grey_ford_buggy[17];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.2f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 2.1f - 0.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.4f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.7f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.4f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.7f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.6f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.4f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.6f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -9.35f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 5.5f;
        ptr_to_template->bounding_box[1].z = 8.8f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -1.1f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.05f;
        ptr_to_template->radius_of_collision_sphere[0] = 3;

        ptr_to_template->centre_of_collision_sphere[1].x = 1.1f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -6.05f;
        ptr_to_template->radius_of_collision_sphere[1] = 3;

        ptr_to_template->centre_of_collision_sphere[2].x = -1.1f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.2f;
        ptr_to_template->radius_of_collision_sphere[2] = 3;

        ptr_to_template->centre_of_collision_sphere[3].x = 1.1f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.2f;
        ptr_to_template->radius_of_collision_sphere[3] = 3;

        ptr_to_template->centre_of_collision_sphere[4].x = -1.1f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 1.65f;
        ptr_to_template->radius_of_collision_sphere[4] = 3;

        ptr_to_template->centre_of_collision_sphere[5].x = 1.1f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 1.65f;
        ptr_to_template->radius_of_collision_sphere[5] = 3;

        ptr_to_template->centre_of_collision_sphere[6].x = -1.1f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[6] = 3;

        ptr_to_template->centre_of_collision_sphere[7].x = 1.1f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[7] = 3;

        ptr_to_template->COM_FOR_FORCES.z = -1.75f;
        ptr_to_template->tyre_width = 1.0f;
        ptr_to_template->suspension_bend = 3000.0f;

        ptr_to_template->default_shunt_ability = 0.9f;
    }

    if (CAR_cars_to_load[BLACK_TAXI] & 2) {
        ptr_to_template = &car_template[BLACK_TAXI];
        strcpy(ptr_to_template->name, "BlackTaxi");
        black_taxi_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car10.gsc");

        printf("Found 1object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[3], "Bonnet"));
        printf("Found 8object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[4], "Bonnet_Shell"));
        printf("Found 5object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[5], "DoorRightFront"));
        printf("Found 6object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[6], "DoorRightFront_Shell"));
        printf("Found 7object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[7], "DoorLeftFront"));
        printf("Found 9object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[8], "DoorLeftFront_Shell"));
        printf("Found 10object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[9], "DoorRightRear"));
        printf("Found 11object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[10], "DoorRightRear_Shell"));
        printf("Found 12object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[11], "DoorLeftRear"));
        printf("Found 13object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[12], "DoorLeftRear_Shell"));
        printf("Found 14object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[13], "Boot"));
        printf("Found 15object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[14], "Boot_Shell"));
        printf("Found 16object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[15], "BumperFront"));
        printf("Found 17object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[16], "BumperRear"));
        printf("Found 18object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[17], "BrakeLight"));
        printf("Found 18object %d\n", NuSpecialFind(black_taxi_scene, &black_taxi[18], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(black_taxi_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(black_taxi_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &black_taxi[0];
        ptr_to_template->enviroment_map_special = &black_taxi[1];
        ptr_to_template->high_poly_wheel_special = &black_taxi[2];
        ptr_to_template->low_poly_special = &black_taxi[0];
        ptr_to_template->damaged_poly_special = &black_taxi[0];
        ptr_to_template->bmp_index = 3;
        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 6.05f;
        ptr_to_template->rocket_pos.z = -1.15f;

        ptr_to_template->number_of_extra_specials = 14;
        ptr_to_template->extra_poly_special[0] = &black_taxi[3];
        ptr_to_template->off_at_damage_state[0] = 1;
        ptr_to_template->extra_poly_special[1] = &black_taxi[4];
        ptr_to_template->off_at_damage_state[1] = 1;
        ptr_to_template->extra_poly_special[2] = &black_taxi[5];
        ptr_to_template->off_at_damage_state[2] = 2;
        ptr_to_template->extra_poly_special[3] = &black_taxi[6];
        ptr_to_template->off_at_damage_state[3] = 2;
        ptr_to_template->extra_poly_special[4] = &black_taxi[7];
        ptr_to_template->off_at_damage_state[4] = 2;
        ptr_to_template->extra_poly_special[5] = &black_taxi[8];
        ptr_to_template->off_at_damage_state[5] = 2;
        ptr_to_template->extra_poly_special[6] = &black_taxi[9];
        ptr_to_template->off_at_damage_state[6] = 3;
        ptr_to_template->extra_poly_special[7] = &black_taxi[10];
        ptr_to_template->off_at_damage_state[7] = 3;
        ptr_to_template->extra_poly_special[8] = &black_taxi[11];
        ptr_to_template->off_at_damage_state[8] = 3;
        ptr_to_template->extra_poly_special[9] = &black_taxi[12];
        ptr_to_template->off_at_damage_state[9] = 3;
        ptr_to_template->extra_poly_special[10] = &black_taxi[13];
        ptr_to_template->off_at_damage_state[10] = 4;
        ptr_to_template->extra_poly_special[11] = &black_taxi[14];
        ptr_to_template->off_at_damage_state[11] = 4;
        ptr_to_template->extra_poly_special[12] = &black_taxi[15];
        ptr_to_template->off_at_damage_state[12] = 1;
        ptr_to_template->extra_poly_special[13] = &black_taxi[16];
        ptr_to_template->off_at_damage_state[13] = 4;

        ptr_to_template->head_light = &black_taxi[18];
        ptr_to_template->brake_light = &black_taxi[17];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = 0.05f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.8f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -7.3f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.8f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -7.3f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.8f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.6f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.8f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.6f;

        ptr_to_template->bounding_box[4].x = -4.8f;
        ptr_to_template->bounding_box[4].y = -0.5f;
        ptr_to_template->bounding_box[4].z = -11.0f;

        ptr_to_template->bounding_box[1].x = 4.8f;
        ptr_to_template->bounding_box[1].y = 6.7f;
        ptr_to_template->bounding_box[1].z = 11.5f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.1f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = -0.1f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -7.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.1f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = -0.1f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.1f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 3.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->centre_of_collision_sphere[5].x = -0.1f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 3.0f;
        ptr_to_template->radius_of_collision_sphere[5] = 5;

        ptr_to_template->centre_of_collision_sphere[6].x = 0.1f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[6] = 5;

        ptr_to_template->centre_of_collision_sphere[7].x = -0.1f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[7] = 5;

        ptr_to_template->COM_FOR_FORCES.z = -1.75f;
        ptr_to_template->tyre_width = 0.7f;

        ptr_to_template->default_shunt_ability = 0.7f;
    }

    if (CAR_cars_to_load[MONSTER_TRUCK] & 2) {
        ptr_to_template = &car_template[MONSTER_TRUCK];
        strcpy(ptr_to_template->name, "MTruck");
        monster_truck_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car12.gsc");

        printf("Found 1object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[3], "FrontBumper"));
        printf("Found 8object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[4], "BrakeLight"));
        printf("Found 5object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[5], "DoorRight"));
        printf("Found 6object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[6], "DoorRight_Shell"));
        printf("Found 7object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[7], "DoorLeft"));
        printf("Found 9object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[8], "DoorLeft_Shell"));
        printf("Found 10object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[9], "Bonnet"));
        printf("Found 11object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[10], "Bonnet_Shell"));
        printf("Found 11object %d\n", NuSpecialFind(monster_truck_scene, &monster_truck[11], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(monster_truck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(monster_truck_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &monster_truck[0];
        ptr_to_template->enviroment_map_special = &monster_truck[1];
        ptr_to_template->high_poly_wheel_special = &monster_truck[2];
        ptr_to_template->low_poly_special = &monster_truck[0];
        ptr_to_template->damaged_poly_special = &monster_truck[0];

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 10.4f;
        ptr_to_template->rocket_pos.z = -4.39f;

        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->number_of_extra_specials = 7;
        ptr_to_template->extra_poly_special[0] = &monster_truck[3];
        ptr_to_template->off_at_damage_state[0] = 1;
        ptr_to_template->extra_poly_special[1] = &monster_truck[5];
        ptr_to_template->off_at_damage_state[1] = 4;
        ptr_to_template->extra_poly_special[2] = &monster_truck[6];
        ptr_to_template->off_at_damage_state[2] = 4;
        ptr_to_template->extra_poly_special[3] = &monster_truck[7];
        ptr_to_template->off_at_damage_state[3] = 3;
        ptr_to_template->extra_poly_special[4] = &monster_truck[8];
        ptr_to_template->off_at_damage_state[4] = 3;
        ptr_to_template->extra_poly_special[5] = &monster_truck[9];
        ptr_to_template->off_at_damage_state[5] = 2;
        ptr_to_template->extra_poly_special[6] = &monster_truck[10];
        ptr_to_template->off_at_damage_state[6] = 2;
        ptr_to_template->bmp_index = 11;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &monster_truck[4];
        ptr_to_template->head_light = &monster_truck[11];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.65f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 2.7f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 5.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -11.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -5.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -11.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -5.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 7.5f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 5.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 7.5f;

        ptr_to_template->bounding_box[4].x = -6.0f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -14.0f;

        ptr_to_template->bounding_box[1].x = 6.0f;
        ptr_to_template->bounding_box[1].y = 10.0f;
        ptr_to_template->bounding_box[1].z = 13.0f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -8.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -8.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->centre_of_collision_sphere[4].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 4.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 6;

        ptr_to_template->centre_of_collision_sphere[5].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 4.0f;
        ptr_to_template->radius_of_collision_sphere[5] = 6;

        ptr_to_template->centre_of_collision_sphere[6].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[6] = 6;

        ptr_to_template->centre_of_collision_sphere[7].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[7] = 6;

        ptr_to_template->tyre_width = 1.9f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[SUPER_LARGE_PICKUP_TRUCK] & 2) {
        ptr_to_template = &car_template[SUPER_LARGE_PICKUP_TRUCK];
        strcpy(ptr_to_template->name, "LargeTruck");
        super_large_pickup_truck_scene =
                NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car02.gsc");

        printf("Found 1object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[0], "MainBody"));
        printf("Found 2object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[1], "MainBody_Shell"));
        printf("Found 3object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[2], "Wheel"));
        printf("Found 4object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[3], "DoorLeft"));
        printf("Found 8object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[4], "DoorLeft_Shell"));
        printf("Found 5object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[5], "DoorRight"));
        printf("Found 6object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[6], "DoorRight_Shell"));
        printf("Found 7object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[7], "Bonnet"));
        printf("Found 9object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[8], "Bonnet_Shell"));
        printf("Found 10object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[9], "Siren"));
        printf("Found 11object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[10], "Trailer"));
        printf("Found 12object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[11], "BrakeLight"));
        printf("Found 13object %d\n",
                NuSpecialFind(super_large_pickup_truck_scene, &super_large_pickup_truck[12], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(super_large_pickup_truck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(super_large_pickup_truck_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 13.75f;
        ptr_to_template->rocket_pos.z = -6.25f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &super_large_pickup_truck[0];
        ptr_to_template->enviroment_map_special = &super_large_pickup_truck[1];
        ptr_to_template->high_poly_wheel_special = &super_large_pickup_truck[2];
        ptr_to_template->low_poly_special = &super_large_pickup_truck[0];
        ptr_to_template->damaged_poly_special = &super_large_pickup_truck[0];
        ptr_to_template->bmp_index = 10;
        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->number_of_extra_specials = 8;
        ptr_to_template->extra_poly_special[0] = &super_large_pickup_truck[3];
        ptr_to_template->off_at_damage_state[0] = 3;
        ptr_to_template->extra_poly_special[1] = &super_large_pickup_truck[4];
        ptr_to_template->off_at_damage_state[1] = 3;
        ptr_to_template->extra_poly_special[2] = &super_large_pickup_truck[5];
        ptr_to_template->off_at_damage_state[2] = 2;
        ptr_to_template->extra_poly_special[3] = &super_large_pickup_truck[6];
        ptr_to_template->off_at_damage_state[3] = 2;
        ptr_to_template->extra_poly_special[4] = &super_large_pickup_truck[7];
        ptr_to_template->off_at_damage_state[4] = 1;
        ptr_to_template->extra_poly_special[5] = &super_large_pickup_truck[8];
        ptr_to_template->off_at_damage_state[5] = 1;
        ptr_to_template->extra_poly_special[6] = &super_large_pickup_truck[9];
        ptr_to_template->off_at_damage_state[6] = 1;
        ptr_to_template->extra_poly_special[7] = &super_large_pickup_truck[10];
        ptr_to_template->off_at_damage_state[7] = 4;

        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &super_large_pickup_truck[11];
        ptr_to_template->head_light = &super_large_pickup_truck[12];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.15f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 2.2f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 5.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -8.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -5.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -8.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -5.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 8.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 5.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 8.0f;

        ptr_to_template->bounding_box[4].x = -6.0f;
        ptr_to_template->bounding_box[4].y = 1.5f;
        ptr_to_template->bounding_box[4].z = -12.0f;

        ptr_to_template->bounding_box[1].x = 6.0f;
        ptr_to_template->bounding_box[1].y = 10.0f;
        ptr_to_template->bounding_box[1].z = 12.5f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -7.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -2.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 3.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->centre_of_collision_sphere[5].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 3.0f;
        ptr_to_template->radius_of_collision_sphere[5] = 5;

        ptr_to_template->centre_of_collision_sphere[6].x = 1.0f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[6] = 5;

        ptr_to_template->centre_of_collision_sphere[7].x = -1.0f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[7] = 5;

        ptr_to_template->tyre_width = 1.7f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[ARMOURED_POLICE_CAR] & 2) {
        ptr_to_template = &car_template[ARMOURED_POLICE_CAR];
        strcpy(ptr_to_template->name, "ArmPolCar");
        armoured_police_car_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\car04.gsc");

        printf("Found 1object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[0], "MainBody"));
        printf("Found 2object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[1], "MainBody_Shell"));
        printf("Found 3object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[3], "DoorLeft"));
        printf("Found 8object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[4], "DoorLeft_Shell"));
        printf("Found 5object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[5], "DoorRight"));
        printf("Found 6object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[6], "DoorRight_Shell"));
        printf("Found 7object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[7], "BackDoorLeft"));
        printf("Found 9object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[8], "BackDoorLeft_Shell"));
        printf("Found 10object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[9], "BackDoorRight"));
        printf("Found 11object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[10], "BackDoorRight_Shell"));
        printf("Found 12object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[11], "ManHoleRear"));
        printf("Found 13object %d\n",
                NuSpecialFind(armoured_police_car_scene, &armoured_police_car[12], "WindowVisor"));
        printf("Found 13object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[13], "BrakeLight"));
        printf("Found 13object %d\n", NuSpecialFind(armoured_police_car_scene, &armoured_police_car[14], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(armoured_police_car_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(armoured_police_car_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 8.7f;
        ptr_to_template->rocket_pos.z = -8.15f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &armoured_police_car[0];
        ptr_to_template->enviroment_map_special = &armoured_police_car[1];
        ptr_to_template->high_poly_wheel_special = &armoured_police_car[2];
        ptr_to_template->low_poly_special = &armoured_police_car[0];
        ptr_to_template->damaged_poly_special = &armoured_police_car[0];
        ptr_to_template->bmp_index = 4;

        ptr_to_template->number_of_extra_specials = 10;
        ptr_to_template->extra_poly_special[0] = &armoured_police_car[3];
        ptr_to_template->off_at_damage_state[0] = 2;
        ptr_to_template->extra_poly_special[1] = &armoured_police_car[4];
        ptr_to_template->off_at_damage_state[1] = 2;
        ptr_to_template->extra_poly_special[2] = &armoured_police_car[5];
        ptr_to_template->off_at_damage_state[2] = 3;
        ptr_to_template->extra_poly_special[3] = &armoured_police_car[6];
        ptr_to_template->off_at_damage_state[3] = 3;
        ptr_to_template->extra_poly_special[4] = &armoured_police_car[7];
        ptr_to_template->off_at_damage_state[4] = 4;
        ptr_to_template->extra_poly_special[5] = &armoured_police_car[8];
        ptr_to_template->off_at_damage_state[5] = 4;
        ptr_to_template->extra_poly_special[6] = &armoured_police_car[9];
        ptr_to_template->off_at_damage_state[6] = 4;
        ptr_to_template->extra_poly_special[7] = &armoured_police_car[10];
        ptr_to_template->off_at_damage_state[7] = 4;
        ptr_to_template->extra_poly_special[8] = &armoured_police_car[11];
        ptr_to_template->off_at_damage_state[8] = 1;
        ptr_to_template->extra_poly_special[9] = &armoured_police_car[12];
        ptr_to_template->off_at_damage_state[9] = 1;

        ptr_to_template->head_light = &armoured_police_car[14];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &armoured_police_car[13];
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.65f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 2.7f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 6.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -8.8f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -6.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -8.8f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -6.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 10.5f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 6.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 10.5f;

        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->bounding_box[4].x = -7.8f;
        ptr_to_template->bounding_box[4].y = 0.55f;
        ptr_to_template->bounding_box[4].z = -16.5f;

        ptr_to_template->bounding_box[1].x = 7.8f;
        ptr_to_template->bounding_box[1].y = 8.8f;
        ptr_to_template->bounding_box[1].z = 17.38f;

        ptr_to_template->number_of_collision_spheres = 8;

        ptr_to_template->centre_of_collision_sphere[0].x = -0.374f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.1665f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.374f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -7.1665f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = -0.374f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -0.1705f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.374f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -0.1705f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->centre_of_collision_sphere[4].x = -0.374f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 6.8255f;
        ptr_to_template->radius_of_collision_sphere[4] = 6;

        ptr_to_template->centre_of_collision_sphere[5].x = 0.374f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 6.8255f;
        ptr_to_template->radius_of_collision_sphere[5] = 6;

        ptr_to_template->centre_of_collision_sphere[6].x = -0.374f;
        ptr_to_template->centre_of_collision_sphere[6].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[6].z = 13.8215f;
        ptr_to_template->radius_of_collision_sphere[6] = 6;

        ptr_to_template->centre_of_collision_sphere[7].x = 0.374f;
        ptr_to_template->centre_of_collision_sphere[7].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[7].z = 13.8215f;
        ptr_to_template->radius_of_collision_sphere[7] = 6;

        // has no effect, because it is set again below. July's build has the code for it
        ptr_to_template->default_shunt_ability = 0.2f;
        ptr_to_template->tyre_width = 1.2f;

        ptr_to_template->default_shunt_ability = 0.4f;
    }

    if (CAR_cars_to_load[BOX_CAR] & 2) {
        ptr_to_template = &car_template[BOX_CAR];
        strcpy(ptr_to_template->name, "Box");
        box_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\crate.gsc");

        printf("Found 1object %d\n", NuSpecialFind(box_scene, &box_car[0], "MainBody"));
        printf("Found 4object %d\n", NuSpecialFind(box_scene, &box_car[1], "MainBody_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(box_scene, &box_car[2], "MainBody_Broken"));

        ptr_to_template->is_car = NO_EXHAUST;
        ptr_to_template->high_poly_special = &box_car[0];
        ptr_to_template->enviroment_map_special = NULL;
        ptr_to_template->high_poly_wheel_special = NULL;
        ptr_to_template->low_poly_special = &box_car[1];
        ptr_to_template->damaged_poly_special = &box_car[2];
        ptr_to_template->low_poly_wheels_special = NULL;
        ptr_to_template->draw_wheels = 0;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = 0.0f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.925f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -10.34f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -10.34f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.05f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.05f;

        ptr_to_template->bounding_box[4].x = -3.5f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -5.5f;

        ptr_to_template->bounding_box[1].x = 3.5f;
        ptr_to_template->bounding_box[1].y = 5.0f;
        ptr_to_template->bounding_box[1].z = 5.0f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = 9.9f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 3.3f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -3.3f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -10.45f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;
    }

    if (CAR_cars_to_load[CONCRETE_BLOCK] & 2) {
        ptr_to_template = &car_template[CONCRETE_BLOCK];
        strcpy(ptr_to_template->name, "ConcBlock");
        concrete_block_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\concblok.gsc");

        printf("Found 1object %d\n", NuSpecialFind(concrete_block_scene, &concrete_block[0], "Barrier"));
        printf("Found 2object %d\n", NuSpecialFind(concrete_block_scene, &concrete_block[1], "Barrier_LOD"));

        ptr_to_template->is_car = NO_EXHAUST;
        ptr_to_template->high_poly_special = &concrete_block[0];
        ptr_to_template->enviroment_map_special = NULL;
        ptr_to_template->high_poly_wheel_special = NULL;
        ptr_to_template->low_poly_special = &concrete_block[1];
        ptr_to_template->damaged_poly_special = &concrete_block[0];
        ptr_to_template->low_poly_wheels_special = NULL;
        ptr_to_template->bmp_index = 15;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = NULL;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->head_light = NULL;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = 1.0f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -10.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -10.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.9f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.9f;

        ptr_to_template->bounding_box[4].x = -1.0f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -15.95f;

        ptr_to_template->bounding_box[1].x = 1.0f;
        ptr_to_template->bounding_box[1].y = 5.0f;
        ptr_to_template->bounding_box[1].z = 15.4f;

        ptr_to_template->number_of_collision_spheres = 6;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -16.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -10.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -4.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 2.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 8.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 6;

        ptr_to_template->centre_of_collision_sphere[5].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 14.0f;
        ptr_to_template->radius_of_collision_sphere[5] = 6;

        ptr_to_template->default_shunt_ability = 0.5f;
    }

    if (CAR_cars_to_load[HELICOPTER] & 2) {
        ptr_to_template = &car_template[HELICOPTER];
        strcpy(ptr_to_template->name, "Helicopter");
        helicopter_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\heli.gsc");

        printf("Found 1object %d\n", NuSpecialFind(helicopter_scene, &helicopter[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(helicopter_scene, &helicopter[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(helicopter_scene, &helicopter[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(helicopter_scene, &helicopter[3], "RefMapShell"));
        printf("Found 5object %d\n", NuSpecialFind(helicopter_scene, &helicopter[4], "Rotar"));
        printf("Found 6object %d\n", NuSpecialFind(helicopter_scene, &helicopter[5], "Rotar_LOD"));

        ptr_to_template->is_car = NO_EXHAUST;
        ptr_to_template->high_poly_special = &helicopter[0];
        ptr_to_template->enviroment_map_special = &helicopter[3];
        ptr_to_template->high_poly_wheel_special = NULL;
        ptr_to_template->low_poly_special = &helicopter[1];
        ptr_to_template->damaged_poly_special = &helicopter[2];
        ptr_to_template->low_poly_wheels_special = NULL;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->SNDMAN_engine_type = 3;

        ptr_to_template->rotating_object = &helicopter[4];
        ptr_to_template->has_shadow = 0;
        ptr_to_template->rotating_speed = 10.0f;
        ptr_to_template->rotating_pos.x = 0.0f;
        ptr_to_template->rotating_pos.y = 13.0f;
        ptr_to_template->rotating_pos.z = 0.0f;
        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.21f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.925f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 0.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = 0.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = 0.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = 0.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = 0.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 0.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 0.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 0.0f;

        ptr_to_template->bounding_box[4].x = -5.5f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -15.95f;

        ptr_to_template->bounding_box[1].x = 5.5f;
        ptr_to_template->bounding_box[1].y = 11.0f;
        ptr_to_template->bounding_box[1].z = 15.4f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = 9.9f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 3.3f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -3.3f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -10.45f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->default_shunt_ability = 0.5f;
    }

    if (CAR_cars_to_load[DUMP_TRUCK] & 2) {
        ptr_to_template = &car_template[DUMP_TRUCK];
        strcpy(ptr_to_template->name, "DumpTruck");
        dump_truck_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\Dumptruk.gsc");

        printf("Found 1object %d\n", NuSpecialFind(dump_truck_scene, &dump_truck[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(dump_truck_scene, &dump_truck[1], "MainBody_LOD"));
        printf("Found 4object %d\n", NuSpecialFind(dump_truck_scene, &dump_truck[2], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(dump_truck_scene, &dump_truck[3], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(dump_truck_scene, &dump_truck[4], "RefMapShell"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(dump_truck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &dump_truck[0];
        ptr_to_template->enviroment_map_special = &dump_truck[4];
        ptr_to_template->high_poly_wheel_special = &dump_truck[2];
        ptr_to_template->low_poly_special = &dump_truck[1];
        ptr_to_template->damaged_poly_special = &dump_truck[0];
        ptr_to_template->low_poly_wheels_special = &dump_truck[3];
        ptr_to_template->number_of_extra_specials = 0;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = NULL;
        ptr_to_template->head_light = NULL;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->bounding_box[4].x = -16.0f;
        ptr_to_template->bounding_box[4].y = -0.4f;
        ptr_to_template->bounding_box[4].z = -27.6f;

        ptr_to_template->bounding_box[1].x = 16.0f;
        ptr_to_template->bounding_box[1].y = 22.4f;
        ptr_to_template->bounding_box[1].z = 28.4f;

        ptr_to_template->barrel_object = control_object[16].special_obj;
        ptr_to_template->has_shadow = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->number_of_barrels = 3;
        ptr_to_template->barrel_pos[0].x = 0.0f;
        ptr_to_template->barrel_pos[0].y = 10.0f;
        ptr_to_template->barrel_pos[0].z = 0.0f;
        ptr_to_template->barrel_pos[1].x = 0.0f;
        ptr_to_template->barrel_pos[1].y = 12.0f;
        ptr_to_template->barrel_pos[1].z = 10.0f;
        ptr_to_template->barrel_pos[2].x = 0.0f;
        ptr_to_template->barrel_pos[2].y = 13.0f;
        ptr_to_template->barrel_pos[2].z = 20.0f;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -7.15f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 8.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 9.6f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -17.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -9.6f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -17.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -9.6f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 15.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 9.6f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 15.0f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -17.0f * 0.8f;
        ptr_to_template->radius_of_collision_sphere[0] = 16;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 1.0f * 0.8f;
        ptr_to_template->radius_of_collision_sphere[1] = 16;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 10.5f * 0.8f;
        ptr_to_template->radius_of_collision_sphere[2] = 16;

        ptr_to_template->default_shunt_ability = 0.5f;
    }

    if (CAR_cars_to_load[HERC_PLANE] & 2) {
        ptr_to_template = &car_template[HERC_PLANE];
        strcpy(ptr_to_template->name, "HERCPlane");
        herc_plane_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\herc.gsc");

        printf("Found 1object %d\n", NuSpecialFind(herc_plane_scene, &herc_plane[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(herc_plane_scene, &herc_plane[1], "Prop"));

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &herc_plane[0];
        ptr_to_template->enviroment_map_special = NULL;
        ptr_to_template->high_poly_wheel_special = &taxi_r[2];
        ptr_to_template->low_poly_special = &herc_plane[0];
        ptr_to_template->damaged_poly_special = &herc_plane[0];
        ptr_to_template->low_poly_wheels_special = NULL;
        ptr_to_template->has_shadow = 0;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = NULL;
        ptr_to_template->head_light = NULL;
        ptr_to_template->draw_wheels = 0;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->bounding_box[4].x = -20.0f;
        ptr_to_template->bounding_box[4].y = 2.0f;
        ptr_to_template->bounding_box[4].z = -50.0f;

        ptr_to_template->bounding_box[1].x = 20.0f;
        ptr_to_template->bounding_box[1].y = 28.0f;
        ptr_to_template->bounding_box[1].z = 50.0f;

        // BUG: off_at_damage_state[0] stays 0, so that CAR_Draw_Car never draws the propeller
        ptr_to_template->number_of_extra_specials = 1;
        ptr_to_template->extra_poly_special[0] = &herc_plane[1];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = 2.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 0.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 13.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -50.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -13.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -50.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -13.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 50.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 13.5f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 50.0f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -17.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 18;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 1.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 18;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 10.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 18;

        ptr_to_template->default_shunt_ability = 0.5f;
    }

    if (SS_game_state == LOAD_THREAD_LOAD) {
        temp_pointer_to_scene_buffer.voidptr = CAR_ped_vehicle_buffer_ptr.voidptr;
    }
    if (CAR_cars_to_load[COUPE] & 2) {
        ptr_to_template = &car_template[COUPE];
        strcpy(ptr_to_template->name, "coupe");
        coupe_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\coupe.gsc");

        printf("Found 1object %d\n", NuSpecialFind(coupe_scene, &coupe_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(coupe_scene, &coupe_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(coupe_scene, &coupe_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(coupe_scene, &coupe_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(coupe_scene, &coupe_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(coupe_scene, &coupe_special[5], "RefMapShell"));
        printf("Found 7object %d\n", NuSpecialFind(coupe_scene, &coupe_special[6], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(coupe_scene, &coupe_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(coupe_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(coupe_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &coupe_special[0];
        ptr_to_template->enviroment_map_special = &coupe_special[5];
        ptr_to_template->high_poly_wheel_special = &coupe_special[3];
        ptr_to_template->low_poly_special = &coupe_special[1];
        ptr_to_template->damaged_poly_special = &coupe_special[2];
        ptr_to_template->low_poly_wheels_special = &coupe_special[4];
        ptr_to_template->bmp_index = 22;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &coupe_special[6];
        ptr_to_template->has_shadow = 1;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.249f;
        ptr_to_template->rocket_pos.z = -8.45f;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->head_light = &coupe_special[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.41f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.6f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.41f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.6f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.41f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.6f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.41f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.6f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.55f;
        ptr_to_template->bounding_box[4].z = -11.0f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 5.28f;
        ptr_to_template->bounding_box[1].z = 12.0f;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->tyre_width = 0.8f;
        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[COUPE_YELLOW] & 2) {
        ptr_to_template = &car_template[COUPE_YELLOW];
        // BUG: the copy brings its own name along, so that this one is lost
        strcpy(ptr_to_template->name, "coupe2");
        *ptr_to_template = car_template[COUPE];
        coupe_yellow_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\coupe2.gsc");

        printf("Found 1object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[5], "RefMapShell"));
        printf("Found 7object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[6], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(coupe_yellow_scene, &coupe_yellow_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(coupe_yellow_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(coupe_yellow_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &coupe_yellow_special[0];
        ptr_to_template->enviroment_map_special = &coupe_yellow_special[5];
        ptr_to_template->high_poly_wheel_special = &coupe_yellow_special[3];
        ptr_to_template->low_poly_special = &coupe_yellow_special[1];
        ptr_to_template->damaged_poly_special = &coupe_yellow_special[2];
        ptr_to_template->low_poly_wheels_special = &coupe_yellow_special[4];
        ptr_to_template->bmp_index = 24;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &coupe_yellow_special[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.249f;
        ptr_to_template->rocket_pos.z = -8.45f;

        ptr_to_template->head_light = &coupe_yellow_special[7];
    }

    if (CAR_cars_to_load[TAXI_R] & 2) {
        ptr_to_template = &car_template[TAXI_R];
        strcpy(ptr_to_template->name, "Red Taxi");
        taxi_r_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\taxi_r.gsc");

        printf("Found 1object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[0], "TaxiBody"));
        printf("Found 2object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[2], "TaxiWheel"));
        printf("Found 4object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[3], "Taxi_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[4], "Taxi_Wheel_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_r_scene, &taxi_r[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(taxi_r_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(taxi_r_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.49f;
        ptr_to_template->rocket_pos.z = -9.0f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &taxi_r[0];
        ptr_to_template->enviroment_map_special = &taxi_r[1];
        ptr_to_template->high_poly_wheel_special = &taxi_r[2];
        ptr_to_template->low_poly_special = &taxi_r[3];
        ptr_to_template->damaged_poly_special = &taxi_r[5];
        ptr_to_template->low_poly_wheels_special = &taxi_r[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &taxi_r[6];
        ptr_to_template->bmp_index = 12;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.7f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 0.9f;

        ptr_to_template->head_light = &taxi_r[7];

        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.0f * 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.3f * 1.1f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.0f * 1.1f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.3f * 1.1f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.0f * 1.1f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.0f * 1.1f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.0f * 1.1f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.0f * 1.1f;

        ptr_to_template->bounding_box[4].x = -4.0f * 1.1f;
        ptr_to_template->bounding_box[4].y = -0.0f * 1.1f;
        ptr_to_template->bounding_box[4].z = -9.0f * 1.1f;

        ptr_to_template->bounding_box[1].x = 4.0f * 1.1f;
        ptr_to_template->bounding_box[1].y = 5.0f * 1.1f;
        ptr_to_template->bounding_box[1].z = 9.0f * 1.1f;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->tyre_width = 0.6f;
        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[TAXI_Y] & 2) {
        ptr_to_template = &car_template[TAXI_Y];
        *ptr_to_template = car_template[TAXI_R];
        strcpy(ptr_to_template->name, "Yellow Taxi");
        taxi_y_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\taxi_y.gsc");

        printf("Found 1object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[0], "TaxiBody"));
        printf("Found 2object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[2], "TaxiWheel"));
        printf("Found 4object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[3], "Taxi_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[4], "Taxi_Wheel_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(taxi_y_scene, &taxi_y[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(taxi_y_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(taxi_y_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &taxi_y[0];
        ptr_to_template->enviroment_map_special = &taxi_y[1];
        ptr_to_template->high_poly_wheel_special = &taxi_y[2];
        ptr_to_template->low_poly_special = &taxi_y[3];
        ptr_to_template->damaged_poly_special = &taxi_y[5];
        ptr_to_template->low_poly_wheels_special = &taxi_y[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &taxi_y[6];
        ptr_to_template->bmp_index = 28;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &taxi_y[7];

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.49f;
        ptr_to_template->rocket_pos.z = -9.0f;
    }

    if (CAR_cars_to_load[TRUCK] & 2) {
        ptr_to_template = &car_template[TRUCK];
        strcpy(ptr_to_template->name, "Truck");
        truck_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\truck.gsc");

        printf("Found 1object %d\n", NuSpecialFind(truck_scene, &truck[0], "TruckBody"));
        printf("Found 2object %d\n", NuSpecialFind(truck_scene, &truck[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(truck_scene, &truck[2], "TruckWheel"));
        printf("Found 4object %d\n", NuSpecialFind(truck_scene, &truck[3], "Truck_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(truck_scene, &truck[4], "Truck_Wheel_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(truck_scene, &truck[5], "Truck_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(truck_scene, &truck[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(truck_scene, &truck[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(truck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(truck_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 7.8f;
        ptr_to_template->rocket_pos.z = -10.95f;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &truck[0];
        ptr_to_template->enviroment_map_special = &truck[1];
        ptr_to_template->high_poly_wheel_special = &truck[2];
        ptr_to_template->low_poly_special = &truck[3];
        ptr_to_template->damaged_poly_special = &truck[5];
        ptr_to_template->low_poly_wheels_special = &truck[4];
        ptr_to_template->bmp_index = 14;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &truck[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &truck[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.35f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.07f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -9.35f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.07f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -9.35f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.07f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 8.25f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.07f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 8.25f;

        ptr_to_template->bounding_box[4].x = -4.95f;
        ptr_to_template->bounding_box[4].y = -0.55f;
        ptr_to_template->bounding_box[4].z = -14.3f;

        ptr_to_template->bounding_box[1].x = 4.95f;
        ptr_to_template->bounding_box[1].y = 12.1f;
        ptr_to_template->bounding_box[1].z = 14.3f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -9.35f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -3.3f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 3.3f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 9.35f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->tyre_width = 0.7f;

        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[NIKTRUCK] & 2) {
        ptr_to_template = &car_template[NIKTRUCK];
        strcpy(ptr_to_template->name, "Truck");
        niktruck_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\niktruck.gsc");

        printf("Found 1object %d\n", NuSpecialFind(niktruck_scene, &niktruck[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(niktruck_scene, &niktruck[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(niktruck_scene, &niktruck[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(niktruck_scene, &niktruck[3], "MainBody_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(niktruck_scene, &niktruck[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(niktruck_scene, &niktruck[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(niktruck_scene, &niktruck[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(niktruck_scene, &niktruck[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(niktruck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(niktruck_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &niktruck[0];
        ptr_to_template->enviroment_map_special = &niktruck[1];
        ptr_to_template->high_poly_wheel_special = &niktruck[2];
        ptr_to_template->low_poly_special = &niktruck[3];
        ptr_to_template->damaged_poly_special = &niktruck[5];
        ptr_to_template->low_poly_wheels_special = &niktruck[4];
        ptr_to_template->bmp_index = 16;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &niktruck[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        // the same points once more
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(niktruck_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(niktruck_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 8.55f;
        ptr_to_template->rocket_pos.z = -11.15f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &niktruck[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.65f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -9.35f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -9.35f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 10.25f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 10.25f;

        ptr_to_template->bounding_box[4].x = -4.95f;
        ptr_to_template->bounding_box[4].y = 0.5f;
        ptr_to_template->bounding_box[4].z = -13.5f;

        ptr_to_template->bounding_box[1].x = 4.95f;
        ptr_to_template->bounding_box[1].y = 9.0f;
        ptr_to_template->bounding_box[1].z = 14.3f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -9.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -4.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 1.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 6.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 10.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->tyre_width = 1.1f;

        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[VAN] & 2) {
        ptr_to_template = &car_template[VAN];
        strcpy(ptr_to_template->name, "Van");
        van_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\van.gsc");

        printf("Found 1object %d\n", NuSpecialFind(van_scene, &van[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(van_scene, &van[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(van_scene, &van[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(van_scene, &van[3], "MainBody_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(van_scene, &van[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(van_scene, &van[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(van_scene, &van[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(van_scene, &van[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(van_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(van_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 8.2f;
        ptr_to_template->rocket_pos.z = -7.25f;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &van[0];
        ptr_to_template->enviroment_map_special = &van[1];
        ptr_to_template->high_poly_wheel_special = &van[2];
        ptr_to_template->low_poly_special = &van[3];
        ptr_to_template->damaged_poly_special = &van[5];
        ptr_to_template->low_poly_wheels_special = &van[4];
        ptr_to_template->bmp_index = 18;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &van[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &van[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.5f + 0.85f + 0.3f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -11.2f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -11.2f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.0f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 7.3f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.0f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 7.3f;

        ptr_to_template->bounding_box[4].x = -4.95f;
        ptr_to_template->bounding_box[4].y = -1.0f;
        ptr_to_template->bounding_box[4].z = -14.0f;

        ptr_to_template->bounding_box[1].x = 4.95f;
        ptr_to_template->bounding_box[1].y = 8.5f;
        ptr_to_template->bounding_box[1].z = 13.0f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -9.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -4.5f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 1.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 6.5f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 8.5f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->tyre_width = 0.6f;
        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[POLICE_VAN] & 2) {
        ptr_to_template = &car_template[POLICE_VAN];
        strcpy(ptr_to_template->name, "POLICE_Van");
        police_van_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\polvan.gsc");

        printf("Found 1object %d\n", NuSpecialFind(police_van_scene, &police_van[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(police_van_scene, &police_van[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(police_van_scene, &police_van[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(police_van_scene, &police_van[3], "MainBody_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(police_van_scene, &police_van[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(police_van_scene, &police_van[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(police_van_scene, &police_van[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(police_van_scene, &police_van[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(police_van_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(police_van_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 8.1f;
        ptr_to_template->rocket_pos.z = -6.6f;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &police_van[0];
        ptr_to_template->enviroment_map_special = &police_van[1];
        ptr_to_template->high_poly_wheel_special = &police_van[2];
        ptr_to_template->low_poly_special = &police_van[3];
        ptr_to_template->damaged_poly_special = &police_van[5];
        ptr_to_template->low_poly_wheels_special = &police_van[4];
        ptr_to_template->bmp_index = 19;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &police_van[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &police_van[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.8f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -10.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.8f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -10.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.8f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 8.3f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.8f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 8.3f;

        ptr_to_template->bounding_box[4].x = -4.95f;
        ptr_to_template->bounding_box[4].y = -1.0f;
        ptr_to_template->bounding_box[4].z = -12.5f;

        ptr_to_template->bounding_box[1].x = 4.95f;
        ptr_to_template->bounding_box[1].y = 8.5f;
        ptr_to_template->bounding_box[1].z = 12.0f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -2.5f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 2.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 7.5f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->tyre_width = 0.6f;

        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[MEDICAL] & 2) {
        ptr_to_template = &car_template[MEDICAL];
        strcpy(ptr_to_template->name, "Medical Van");
        medical_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\medical.gsc");

        printf("Found 1object %d\n", NuSpecialFind(medical_scene, &medical[0], "Medical_Body"));
        printf("Found 2object %d\n", NuSpecialFind(medical_scene, &medical[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(medical_scene, &medical[2], "Medical_Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(medical_scene, &medical[3], "Medical_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(medical_scene, &medical[4], "Medical_Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(medical_scene, &medical[5], "Medical_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(medical_scene, &medical[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(medical_scene, &medical[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(medical_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(medical_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &medical[0];
        ptr_to_template->enviroment_map_special = &medical[1];
        ptr_to_template->high_poly_wheel_special = &medical[2];
        ptr_to_template->low_poly_special = &medical[3];
        ptr_to_template->damaged_poly_special = &medical[5];
        ptr_to_template->low_poly_wheels_special = &medical[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &medical[6];
        ptr_to_template->bmp_index = 30;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 9.3f;
        ptr_to_template->rocket_pos.z = -3.54f;

        ptr_to_template->head_light = &medical[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.2f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.2f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.18f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -10.25f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.18f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -10.25f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.18f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.65f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.18f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.65f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -12.65f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 9.9f;
        ptr_to_template->bounding_box[1].z = 12.65f;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.7f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -1.1f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->tyre_width = 0.8f;

        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[MIXER] & 2) {
        ptr_to_template = &car_template[MIXER];
        strcpy(ptr_to_template->name, "Mixer");
        mixer_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\mixer.gsc");

        printf("Found 1object %d\n", NuSpecialFind(mixer_scene, &mixer[0], "Mixer_Body"));
        printf("Found 2object %d\n", NuSpecialFind(mixer_scene, &mixer[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(mixer_scene, &mixer[2], "Mixer_Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(mixer_scene, &mixer[3], "Mixer_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(mixer_scene, &mixer[4], "Mixer_Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(mixer_scene, &mixer[5], "Mixer_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(mixer_scene, &mixer[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(mixer_scene, &mixer[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(mixer_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(mixer_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 9.7f;
        ptr_to_template->rocket_pos.z = -14.2f;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &mixer[0];
        ptr_to_template->enviroment_map_special = &mixer[1];
        ptr_to_template->high_poly_wheel_special = &mixer[2];
        ptr_to_template->low_poly_special = &mixer[3];
        ptr_to_template->damaged_poly_special = &mixer[5];
        ptr_to_template->low_poly_wheels_special = &mixer[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &mixer[6];
        ptr_to_template->bmp_index = 7;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &mixer[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.15f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.6f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -11.22f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -11.22f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.83f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.83f;

        ptr_to_template->bounding_box[4].x = -5.5f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -15.4f;

        ptr_to_template->bounding_box[1].x = 5.5f;
        ptr_to_template->bounding_box[1].y = 9.9f;
        ptr_to_template->bounding_box[1].z = 15.4f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -11.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -4.4f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 2.2f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 8.25f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        // has no effect, because it is set again below. July's build has the code for it
        ptr_to_template->default_shunt_ability = 0.5f;
        ptr_to_template->tyre_width = 0.8f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[WAGBUS] & 2) {
        ptr_to_template = &car_template[WAGBUS];
        strcpy(ptr_to_template->name, "Wagbus");
        wagbus_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\wagbus.gsc");

        printf("Found 1object %d\n", NuSpecialFind(wagbus_scene, &wagbus[0], "BusBody"));
        printf("Found 2object %d\n", NuSpecialFind(wagbus_scene, &wagbus[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(wagbus_scene, &wagbus[2], "BusWheel"));
        printf("Found 4object %d\n", NuSpecialFind(wagbus_scene, &wagbus[3], "Bus_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(wagbus_scene, &wagbus[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(wagbus_scene, &wagbus[5], "Bus_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(wagbus_scene, &wagbus[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(wagbus_scene, &wagbus[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(wagbus_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(wagbus_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &wagbus[0];
        ptr_to_template->enviroment_map_special = &wagbus[1];
        ptr_to_template->high_poly_wheel_special = &wagbus[2];
        ptr_to_template->low_poly_special = &wagbus[3];
        ptr_to_template->damaged_poly_special = &wagbus[5];
        ptr_to_template->low_poly_wheels_special = &wagbus[4];
        ptr_to_template->bmp_index = 15;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &wagbus[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 11.55f;
        ptr_to_template->rocket_pos.z = -13.7f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->head_light = &wagbus[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.2f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -10.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -10.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.95f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.9f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.95f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.9f;

        ptr_to_template->bounding_box[4].x = -5.5f;
        ptr_to_template->bounding_box[4].y = 0.0f;
        ptr_to_template->bounding_box[4].z = -15.95f;

        ptr_to_template->bounding_box[1].x = 5.5f;
        ptr_to_template->bounding_box[1].y = 11.0f;
        ptr_to_template->bounding_box[1].z = 15.4f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = 9.9f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 3.3f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -3.3f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = -10.45f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->tyre_width = 0.8f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[TRAM] & 2) {
        ptr_to_template = &car_template[TRAM];
        strcpy(ptr_to_template->name, "Tram");
        tram_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\fbus3.gsc");

        printf("Found 1object %d\n", NuSpecialFind(tram_scene, &tram[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(tram_scene, &tram[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(tram_scene, &tram[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(tram_scene, &tram[3], "MainBody_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(tram_scene, &tram[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(tram_scene, &tram[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(tram_scene, &tram[7], "HeadLights"));
        printf("Found 5object %d\n", NuSpecialFind(tram_scene, &tram[8], "Wheels_LOD"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(tram_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(tram_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &tram[0];
        ptr_to_template->enviroment_map_special = &tram[1];
        ptr_to_template->high_poly_wheel_special = &tram[2];
        ptr_to_template->low_poly_special = &tram[3];
        ptr_to_template->damaged_poly_special = &tram[5];
        ptr_to_template->low_poly_wheels_special = &tram[8];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &tram[6];
        ptr_to_template->bmp_index = 31;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 16.2f;
        ptr_to_template->rocket_pos.z = -22.19f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.4f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.3f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -15.4f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -15.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 13.75f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 13.75f;

        ptr_to_template->bounding_box[4].x = -6.6f;
        ptr_to_template->bounding_box[4].y = -1.1f;
        ptr_to_template->bounding_box[4].z = -22.55f;

        ptr_to_template->bounding_box[1].x = 6.6f;
        ptr_to_template->bounding_box[1].y = 16.5f;
        ptr_to_template->bounding_box[1].z = 22.55f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -15.95f;
        ptr_to_template->radius_of_collision_sphere[0] = 7;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -8.25f;
        ptr_to_template->radius_of_collision_sphere[1] = 7;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -0.55f;
        ptr_to_template->radius_of_collision_sphere[2] = 7;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 7.15f;
        ptr_to_template->radius_of_collision_sphere[3] = 7;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 14.85f;
        ptr_to_template->radius_of_collision_sphere[4] = 7;

        ptr_to_template->default_shunt_ability = 0.6f;
        ptr_to_template->head_light = &tram[7];
    }

    if (CAR_cars_to_load[TRAM_BLUE] & 2) {
        ptr_to_template = &car_template[TRAM_BLUE];
        // BUG: the copy brings its own name along, so that this one is lost
        strcpy(ptr_to_template->name, "Tram2");
        *ptr_to_template = car_template[TRAM];
        tram_blue_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\fbus2.gsc");

        printf("Found 1object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[1], "RefMapShell"));
        printf("Found 3object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[2], "Wheel"));
        printf("Found 4object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[3], "MainBody_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[5], "MainBody_Broken"));
        printf("Found 6object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[7], "HeadLights"));
        printf("Found 5object %d\n", NuSpecialFind(tram_blue_scene, &tram_blue[8], "Wheels_LOD"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(tram_blue_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(tram_blue_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &tram_blue[0];
        ptr_to_template->enviroment_map_special = &tram_blue[1];
        ptr_to_template->high_poly_wheel_special = &tram_blue[2];
        ptr_to_template->low_poly_special = &tram_blue[3];
        ptr_to_template->damaged_poly_special = &tram_blue[5];
        ptr_to_template->low_poly_wheels_special = &tram_blue[8];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &tram_blue[6];
        ptr_to_template->bmp_index = 31;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 16.2f;
        ptr_to_template->rocket_pos.z = -22.19f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.4f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.3f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -15.4f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -15.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 13.75f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 13.75f;

        ptr_to_template->bounding_box[4].x = -6.6f;
        ptr_to_template->bounding_box[4].y = -1.1f;
        ptr_to_template->bounding_box[4].z = -22.55f;

        ptr_to_template->bounding_box[1].x = 6.6f;
        ptr_to_template->bounding_box[1].y = 16.5f;
        ptr_to_template->bounding_box[1].z = 22.55f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -15.95f;
        ptr_to_template->radius_of_collision_sphere[0] = 7;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -8.25f;
        ptr_to_template->radius_of_collision_sphere[1] = 7;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -0.55f;
        ptr_to_template->radius_of_collision_sphere[2] = 7;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 7.15f;
        ptr_to_template->radius_of_collision_sphere[3] = 7;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 14.85f;
        ptr_to_template->radius_of_collision_sphere[4] = 7;

        ptr_to_template->default_shunt_ability = 0.6f;
        ptr_to_template->head_light = &tram_blue[7];
    }

    if (CAR_cars_to_load[VAULT_SAFE] & 2) {
        ptr_to_template = &car_template[VAULT_SAFE];
        strcpy(ptr_to_template->name, "VaultSafe");
        vault_safe_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\valtsafe.gsc");

        printf("Found 1object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(vault_safe_scene, &vault_safe[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(vault_safe_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(vault_safe_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &vault_safe[0];
        ptr_to_template->enviroment_map_special = &vault_safe[5];
        ptr_to_template->high_poly_wheel_special = &vault_safe[3];
        ptr_to_template->low_poly_special = &vault_safe[1];
        ptr_to_template->damaged_poly_special = &vault_safe[2];
        ptr_to_template->low_poly_wheels_special = &vault_safe[4];
        ptr_to_template->bmp_index = 5;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &vault_safe[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 7.85f;
        ptr_to_template->rocket_pos.z = -6.8f;

        ptr_to_template->head_light = &vault_safe[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.4f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -8.36f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.4f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -8.36f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 7.7f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.4f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 7.7f;

        ptr_to_template->bounding_box[4].x = -4.0f * 1.1f;
        ptr_to_template->bounding_box[4].y = -0.5f * 1.1f;
        ptr_to_template->bounding_box[4].z = -11.0f * 1.1f;

        ptr_to_template->bounding_box[1].x = 4.0f * 1.1f;
        ptr_to_template->bounding_box[1].y = 7.0f * 1.1f;
        ptr_to_template->bounding_box[1].z = 12.5f;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.325f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 6.325f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->tyre_width = 0.7f;

        ptr_to_template->default_shunt_ability = 0.8f;
    }

    if (CAR_cars_to_load[YAKUZA] & 2) {
        ptr_to_template = &car_template[YAKUZA];
        strcpy(ptr_to_template->name, "Yakuza");
        yakuza_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\yakuza.gsc");

        printf("Found 1object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[3], "Wheel"));
        printf("Found 8object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[4], "Wheels_LOD"));
        printf("Found 5object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[5], "RefMapShell"));
        printf("Found 5object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[6], "BrakeLight"));
        printf("Found 5object %d\n", NuSpecialFind(yakuza_scene, &yakuza_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(yakuza_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(yakuza_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.749f;
        ptr_to_template->rocket_pos.z = -9.0f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &yakuza_special[0];
        ptr_to_template->enviroment_map_special = &yakuza_special[5];
        ptr_to_template->high_poly_wheel_special = &yakuza_special[3];
        ptr_to_template->low_poly_special = &yakuza_special[1];
        ptr_to_template->damaged_poly_special = &yakuza_special[2];
        ptr_to_template->low_poly_wheels_special = &yakuza_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &yakuza_special[6];
        ptr_to_template->bmp_index = 13;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &yakuza_special[7];

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.1f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -7.81f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -7.81f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.83f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.83f;

        ptr_to_template->bounding_box[4].x = -4.0f * 1.1f;
        ptr_to_template->bounding_box[4].y = 0.0f * 1.1f;
        ptr_to_template->bounding_box[4].z = -9.5f * 1.1f;

        ptr_to_template->bounding_box[1].x = 4.0f * 1.1f;
        ptr_to_template->bounding_box[1].y = 4.9f * 1.1f;
        ptr_to_template->bounding_box[1].z = 9.5f * 1.1f;

        ptr_to_template->number_of_collision_spheres = 6;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.55f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = -0.55f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.55f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = -0.55f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.55f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->centre_of_collision_sphere[5].x = -0.55f;
        ptr_to_template->centre_of_collision_sphere[5].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[5].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[5] = 5;

        ptr_to_template->tyre_width = 0.6f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[DUST_CART] & 2) {
        ptr_to_template = &car_template[DUST_CART];
        strcpy(ptr_to_template->name, "DustCart");
        dust_cart_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\DustCart.gsc");

        printf("Found 1object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[5], "RefMapShell"));
        printf("Found 7object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[6], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(dust_cart_scene, &dust_cart[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(dust_cart_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(dust_cart_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &dust_cart[0];
        ptr_to_template->enviroment_map_special = &dust_cart[5];
        ptr_to_template->high_poly_wheel_special = &dust_cart[3];
        ptr_to_template->low_poly_special = &dust_cart[1];
        ptr_to_template->damaged_poly_special = &dust_cart[2];
        ptr_to_template->low_poly_wheels_special = &dust_cart[4];
        ptr_to_template->bmp_index = 25;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &dust_cart[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 10.25f;
        ptr_to_template->rocket_pos.z = -9.45f;

        ptr_to_template->head_light = &dust_cart[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.35f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.95f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -8.03f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -8.03f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 7.7f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 7.7f;

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->bounding_box[4].x = -5.5f;
        ptr_to_template->bounding_box[4].y = 0.55f;
        ptr_to_template->bounding_box[4].z = -13.42f;

        ptr_to_template->bounding_box[1].x = 5.5f;
        ptr_to_template->bounding_box[1].y = 11.55f;
        ptr_to_template->bounding_box[1].z = 13.2f;

        ptr_to_template->number_of_collision_spheres = 4;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -7.92f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -1.87f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 4.18f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 10.23f;
        ptr_to_template->radius_of_collision_sphere[3] = 6;

        ptr_to_template->tyre_width = 1.2f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[TANKER] & 2) {
        ptr_to_template = &car_template[TANKER];
        strcpy(ptr_to_template->name, "TANKER");
        tanker_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\tanker.gsc");

        printf("Found 1object %d\n", NuSpecialFind(tanker_scene, &tanker[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(tanker_scene, &tanker[1], "MainBody_LOD"));
        printf("Found 2object %d\n", NuSpecialFind(tanker_scene, &tanker[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(tanker_scene, &tanker[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(tanker_scene, &tanker[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(tanker_scene, &tanker[5], "RefMapShell"));
        printf("Found 7object %d\n", NuSpecialFind(tanker_scene, &tanker[6], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(tanker_scene, &tanker[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(tanker_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(tanker_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 8.55f;
        ptr_to_template->rocket_pos.z = -11.15f;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &tanker[0];
        ptr_to_template->enviroment_map_special = &tanker[5];
        ptr_to_template->high_poly_wheel_special = &tanker[3];
        ptr_to_template->low_poly_special = &tanker[1];
        ptr_to_template->damaged_poly_special = &tanker[2];
        ptr_to_template->low_poly_wheels_special = &tanker[4];
        ptr_to_template->bmp_index = 17;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &tanker[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &tanker[7];

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.65f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -9.35f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.5f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -9.35f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.5f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 10.25f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.5f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 10.25f;

        ptr_to_template->bounding_box[4].x = -4.95f;
        ptr_to_template->bounding_box[4].y = 0.5f;
        ptr_to_template->bounding_box[4].z = -13.5f;

        ptr_to_template->bounding_box[1].x = 4.95f;
        ptr_to_template->bounding_box[1].y = 9.0f;
        ptr_to_template->bounding_box[1].z = 14.3f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -9.0f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -4.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 1.0f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 6.0f;
        ptr_to_template->radius_of_collision_sphere[3] = 5;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 10.0f;
        ptr_to_template->radius_of_collision_sphere[4] = 5;

        ptr_to_template->tyre_width = 1.1f;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    if (CAR_cars_to_load[SEDAN] & 2) {
        ptr_to_template = &car_template[SEDAN];
        strcpy(ptr_to_template->name, "Sedan");
        sedan_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\Sedan.gsc");

        printf("Found 1object %d\n", NuSpecialFind(sedan_scene, &sedan_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(sedan_scene, &sedan_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(sedan_scene, &sedan_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(sedan_scene, &sedan_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(sedan_scene, &sedan_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(sedan_scene, &sedan_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(sedan_scene, &sedan_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(sedan_scene, &sedan_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(sedan_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(sedan_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.294f;
        ptr_to_template->rocket_pos.z = -9.25f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &sedan_special[0];
        ptr_to_template->enviroment_map_special = &sedan_special[5];
        ptr_to_template->high_poly_wheel_special = &sedan_special[3];
        ptr_to_template->low_poly_special = &sedan_special[1];
        ptr_to_template->damaged_poly_special = &sedan_special[2];
        ptr_to_template->low_poly_wheels_special = &sedan_special[4];
        ptr_to_template->bmp_index = 21;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &sedan_special[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &sedan_special[7];

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.2f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.3f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -7.7f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.3f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -7.7f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.3f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.38f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.3f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.38f;

        ptr_to_template->bounding_box[4].x = -4.8f;
        ptr_to_template->bounding_box[4].y = -0.22f;
        ptr_to_template->bounding_box[4].z = -12.5f;

        ptr_to_template->bounding_box[1].x = 4.8f;
        ptr_to_template->bounding_box[1].y = 6.05f;
        ptr_to_template->bounding_box[1].z = 12.5f;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.05f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.55f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 6.05f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->tyre_width = 0.8f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[SEDAN_WHITE] & 2) {
        ptr_to_template = &car_template[SEDAN_WHITE];
        // BUG: the copy brings its own name along, so that this one is lost
        strcpy(ptr_to_template->name, "sedan2");
        *ptr_to_template = car_template[SEDAN];
        sedan_white_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicle2\\sedan2.gsc");

        printf("Found 1object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[5], "RefMapShell"));
        printf("Found 7object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[6], "BrakeLight"));
        printf("Found 7object %d\n", NuSpecialFind(sedan_white_scene, &sedan_white_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(sedan_white_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(sedan_white_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &sedan_white_special[0];
        ptr_to_template->enviroment_map_special = &sedan_white_special[5];
        ptr_to_template->high_poly_wheel_special = &sedan_white_special[3];
        ptr_to_template->low_poly_special = &sedan_white_special[1];
        ptr_to_template->damaged_poly_special = &sedan_white_special[2];
        ptr_to_template->low_poly_wheels_special = &sedan_white_special[4];
        ptr_to_template->bmp_index = 20;
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &sedan_white_special[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;
        ptr_to_template->head_light = &sedan_white_special[7];

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.294f;
        ptr_to_template->rocket_pos.z = -9.25f;

        ptr_to_template->tyre_width = 0.8f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[MX5] & 2) {
        ptr_to_template = &car_template[MX5];
        strcpy(ptr_to_template->name, "MX5");
        mx5_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\MX5.gsc");

        printf("Found 1object %d\n", NuSpecialFind(mx5_scene, &mx5_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(mx5_scene, &mx5_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(mx5_scene, &mx5_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(mx5_scene, &mx5_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(mx5_scene, &mx5_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(mx5_scene, &mx5_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(mx5_scene, &mx5_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(mx5_scene, &mx5_special[7], "HeadLights"));

        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(mx5_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(mx5_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &mx5_special[0];
        ptr_to_template->enviroment_map_special = &mx5_special[5];
        ptr_to_template->high_poly_wheel_special = &mx5_special[3];
        ptr_to_template->low_poly_special = &mx5_special[1];
        ptr_to_template->damaged_poly_special = &mx5_special[2];
        ptr_to_template->low_poly_wheels_special = &mx5_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &mx5_special[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->bmp_index = 26;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;
        ptr_to_template->head_light = &mx5_special[7];

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 2.69f;
        ptr_to_template->rocket_pos.z = -7.8f;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.0f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.0f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.575f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.82f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.575f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.82f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.575f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 6.93f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.575f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 6.93f;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.22f;
        ptr_to_template->bounding_box[4].z = -11.0f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 5.5f;
        ptr_to_template->bounding_box[1].z = 12.0f;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[POLICE_CAR] & 2) {
        ptr_to_template = &car_template[POLICE_CAR];
        strcpy(ptr_to_template->name, "police_car");
        police_car_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\polcar.gsc");

        printf("Found 1object %d\n", NuSpecialFind(police_car_scene, &police_car_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(police_car_scene, &police_car_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(police_car_scene, &police_car_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(police_car_scene, &police_car_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(police_car_scene, &police_car_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(police_car_scene, &police_car_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(police_car_scene, &police_car_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(police_car_scene, &police_car_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(police_car_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(police_car_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 5.6f;
        ptr_to_template->rocket_pos.z = -0.099f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &police_car_special[0];
        ptr_to_template->enviroment_map_special = &police_car_special[5];
        ptr_to_template->high_poly_wheel_special = &police_car_special[3];
        ptr_to_template->low_poly_special = &police_car_special[1];
        ptr_to_template->damaged_poly_special = &police_car_special[2];
        ptr_to_template->low_poly_wheels_special = &police_car_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &police_car_special[6];
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->bmp_index = 29;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &police_car_special[7];

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -0.5f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 0.9f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.575f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -7.15f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.575f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -7.15f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.575f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 5.83f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.575f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 5.83f;

        ptr_to_template->SNDMAN_engine_type = 2;

        ptr_to_template->bounding_box[4].x = -4.4f;
        ptr_to_template->bounding_box[4].y = -0.22f;
        ptr_to_template->bounding_box[4].z = -10.45f;

        ptr_to_template->bounding_box[1].x = 4.4f;
        ptr_to_template->bounding_box[1].y = 5.5f;
        ptr_to_template->bounding_box[1].z = 10.45f;

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 5;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.0f;
        ptr_to_template->radius_of_collision_sphere[1] = 5;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 5.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 5;

        ptr_to_template->tyre_width = 0.6f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[RV_GREEN] & 2) {
        ptr_to_template = &car_template[RV_GREEN];
        strcpy(ptr_to_template->name, "RV_GREEN");
        rv_green_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\RV_GREEN.gsc");

        printf("Found 1object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(rv_green_scene, &rv_green_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(rv_green_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(rv_green_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 6.85f;
        ptr_to_template->rocket_pos.z = -0.9f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &rv_green_special[0];
        ptr_to_template->enviroment_map_special = &rv_green_special[5];
        ptr_to_template->high_poly_wheel_special = &rv_green_special[3];
        ptr_to_template->low_poly_special = &rv_green_special[1];
        ptr_to_template->damaged_poly_special = &rv_green_special[2];
        ptr_to_template->low_poly_wheels_special = &rv_green_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &rv_green_special[6];
        ptr_to_template->bmp_index = 23;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->head_light = &rv_green_special[7];

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.5f + 0.85f + 0.4f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.5f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -6.875f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -6.875f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -3.85f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 7.425f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 3.85f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 7.425f;

        ptr_to_template->bounding_box[4].x = -6.0f;
        ptr_to_template->bounding_box[4].y = -0.22f;
        ptr_to_template->bounding_box[4].z = -12.0f;

        ptr_to_template->bounding_box[1].x = 6.0f;
        ptr_to_template->bounding_box[1].y = 7.15f;
        ptr_to_template->bounding_box[1].z = 13.0f;

        CAR_flesh_out_bounding_box(ptr_to_template->bounding_box);

        ptr_to_template->number_of_collision_spheres = 3;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -6.5f;
        ptr_to_template->radius_of_collision_sphere[0] = 6;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = 0.5f;
        ptr_to_template->radius_of_collision_sphere[1] = 6;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = 6.5f;
        ptr_to_template->radius_of_collision_sphere[2] = 6;

        ptr_to_template->tyre_width = 1.0f;

        ptr_to_template->default_shunt_ability = 1.0f;
    }

    if (CAR_cars_to_load[RV_WHITE] & 2) {
        ptr_to_template = &car_template[RV_WHITE];
        *ptr_to_template = car_template[RV_GREEN];
        strcpy(ptr_to_template->name, "rv_white");
        rv_white_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\rv_white.gsc");

        printf("Found 1object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(rv_white_scene, &rv_white_special[7], "HeadLights"));
        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(rv_white_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(rv_white_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 6.85f;
        ptr_to_template->rocket_pos.z = -0.9f;

        ptr_to_template->is_car = IS_CAR;
        ptr_to_template->high_poly_special = &rv_white_special[0];
        ptr_to_template->enviroment_map_special = &rv_white_special[5];
        ptr_to_template->high_poly_wheel_special = &rv_white_special[3];
        ptr_to_template->low_poly_special = &rv_white_special[1];
        ptr_to_template->damaged_poly_special = &rv_white_special[2];
        ptr_to_template->low_poly_wheels_special = &rv_white_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &rv_white_special[6];
        ptr_to_template->bmp_index = 27;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;
        ptr_to_template->head_light = &rv_white_special[7];
    }

    if (CAR_cars_to_load[YELLOW_BUS] & 2) {
        ptr_to_template = &car_template[YELLOW_BUS];
        strcpy(ptr_to_template->name, "YELLOW_BUS");
        YELLOW_BUS_scene = NuGScnRead(&temp_pointer_to_scene_buffer, (VARIPTR) (void *) (temp_buffer + size),
                "scene\\wrek\\vehicles\\fbus.gsc");

        printf("Found 1object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[0], "MainBody"));
        printf("Found 2object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[1], "MainBody_LOD"));
        printf("Found 3object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[2], "MainBody_Broken"));
        printf("Found 4object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[3], "Wheel"));
        printf("Found 5object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[4], "Wheels_LOD"));
        printf("Found 6object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[5], "RefMapShell"));
        printf("Found 6object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[6], "BrakeLight"));
        printf("Found 6object %d\n", NuSpecialFind(YELLOW_BUS_scene, &YELLOW_BUS_special[7], "HeadLights"));

        ptr_to_template->number_of_exhausts = 2;
        TempSpline = NuSplineFind(YELLOW_BUS_scene, "Exhaust");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->exhaust_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->exhaust_pnt[1] = *SplinePoint;
        TempSpline = NuSplineFind(YELLOW_BUS_scene, "Engine");
        SplinePoint = (NUVEC *) TempSpline->pts;
        ptr_to_template->engine_pnt[0] = *SplinePoint;
        SplinePoint++;
        ptr_to_template->engine_pnt[1] = *SplinePoint;

        ptr_to_template->is_car = NON_CAR;
        ptr_to_template->high_poly_special = &YELLOW_BUS_special[0];
        ptr_to_template->enviroment_map_special = &YELLOW_BUS_special[5];
        ptr_to_template->high_poly_wheel_special = &YELLOW_BUS_special[3];
        ptr_to_template->low_poly_special = &YELLOW_BUS_special[1];
        ptr_to_template->damaged_poly_special = &YELLOW_BUS_special[2];
        ptr_to_template->low_poly_wheels_special = &YELLOW_BUS_special[4];
        ptr_to_template->draw_for_ai_only = NULL;
        ptr_to_template->brake_light = &YELLOW_BUS_special[6];
        ptr_to_template->bmp_index = 31;
        ptr_to_template->rotating_object = NULL;
        ptr_to_template->has_shadow = 1;
        ptr_to_template->number_of_barrels = 0;
        ptr_to_template->draw_wheels = 1;
        ptr_to_template->draw_glows = 0;
        ptr_to_template->number_of_glows = 0;
        ptr_to_template->engine_flicker = -1;

        ptr_to_template->rocket_pos.x = 0.0f;
        ptr_to_template->rocket_pos.y = 16.2f;
        ptr_to_template->rocket_pos.z = -22.19f;

        ptr_to_template->head_light = &YELLOW_BUS_special[7];

        ptr_to_template->SNDMAN_engine_type = 4;

        ptr_to_template->vertical_distance_from_car_centre_to_wheel = -1.4f + 0.85f;
        ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 1.3f;
        ptr_to_template->wheel_pos[FRONT_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[FRONT_LEFT].z = -15.4f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[FRONT_RIGHT].z = -15.4f;
        ptr_to_template->wheel_pos[BACK_RIGHT].x = -4.51f;
        ptr_to_template->wheel_pos[BACK_RIGHT].z = 13.75f;
        ptr_to_template->wheel_pos[BACK_LEFT].x = 4.51f;
        ptr_to_template->wheel_pos[BACK_LEFT].z = 13.75f;

        ptr_to_template->bounding_box[4].x = -6.6f;
        ptr_to_template->bounding_box[4].y = -1.1f;
        ptr_to_template->bounding_box[4].z = -22.55f;

        ptr_to_template->bounding_box[1].x = 6.6f;
        ptr_to_template->bounding_box[1].y = 16.5f;
        ptr_to_template->bounding_box[1].z = 22.55f;

        ptr_to_template->number_of_collision_spheres = 5;

        ptr_to_template->centre_of_collision_sphere[0].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[0].z = -15.95f;
        ptr_to_template->radius_of_collision_sphere[0] = 7;

        ptr_to_template->centre_of_collision_sphere[1].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[1].z = -8.25f;
        ptr_to_template->radius_of_collision_sphere[1] = 7;

        ptr_to_template->centre_of_collision_sphere[2].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[2].z = -0.55f;
        ptr_to_template->radius_of_collision_sphere[2] = 7;

        ptr_to_template->centre_of_collision_sphere[3].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[3].z = 7.15f;
        ptr_to_template->radius_of_collision_sphere[3] = 7;

        ptr_to_template->centre_of_collision_sphere[4].x = 0.0f;
        ptr_to_template->centre_of_collision_sphere[4].y = 2.0f;
        ptr_to_template->centre_of_collision_sphere[4].z = 14.85f;
        ptr_to_template->radius_of_collision_sphere[4] = 7;

        ptr_to_template->default_shunt_ability = 0.6f;
    }

    ptr_to_template = &car_template[DRIVER];
    *ptr_to_template = car_template[MINI];
    strcpy(ptr_to_template->name, "Driver");

    ptr_to_template->number_of_extra_specials = 0;

    ptr_to_template->vertical_distance_from_car_centre_to_wheel = 0.0f;
    ptr_to_template->vertical_distance_from_wheel_centre_to_floor = 0.0f;

    ptr_to_template->SPEED_FOR_THRUST_CUTOUT = 0.6f;
    ptr_to_template->SKID_THRESHOLD = 100.39f;

    ptr_to_template->ROTATING_WHEEL_SPEED = -1.5f;

    ptr_to_template->CAR_COLLISION_SPHERE = 3.0f;
    ptr_to_template->COLLIDE_UP = 3.5f;
    ptr_to_template->TRAVEL_OF_COLLISION_SPHERE = 0.0f;

    ptr_to_template->HORIZ_ROT_RESPONSIVENESS = 3.0f;
    ptr_to_template->VERTI_ROT_RESPONSIVENESS = 0.0f;

    ptr_to_template->FRICTION_TOP_SPEED = 10.0f;
    ptr_to_template->FRICTION_LOW_SPEED = 10.0f;

    ptr_to_template->SUS_DAMPING = 0.0f;

    ptr_to_template->wheel_pos[FRONT_LEFT].x = 2.0f;
    ptr_to_template->wheel_pos[FRONT_LEFT].z = -2.0f;
    ptr_to_template->wheel_pos[FRONT_RIGHT].x = -2.0f;
    ptr_to_template->wheel_pos[FRONT_RIGHT].z = -2.0f;
    ptr_to_template->wheel_pos[BACK_RIGHT].x = -2.0f;
    ptr_to_template->wheel_pos[BACK_RIGHT].z = 2.0f;
    ptr_to_template->wheel_pos[BACK_LEFT].x = 2.0f;
    ptr_to_template->wheel_pos[BACK_LEFT].z = 2.0f;

    ptr_to_template->bounding_box[4].x = -2.0f;
    ptr_to_template->bounding_box[4].y = -0.5f;
    ptr_to_template->bounding_box[4].z = -2.0f;

    ptr_to_template->bounding_box[1].x = 2.0f;
    ptr_to_template->bounding_box[1].y = 5.0f;
    ptr_to_template->bounding_box[1].z = 2.0f;

    ptr_to_template->number_of_collision_spheres = 4;

    ptr_to_template->centre_of_collision_sphere[0].x = 1.0f;
    ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
    ptr_to_template->centre_of_collision_sphere[0].z = 1.0f;
    ptr_to_template->radius_of_collision_sphere[0] = 2;

    ptr_to_template->centre_of_collision_sphere[1].x = -1.0f;
    ptr_to_template->centre_of_collision_sphere[1].y = 2.0f;
    ptr_to_template->centre_of_collision_sphere[1].z = 1.0f;
    ptr_to_template->radius_of_collision_sphere[1] = 2;

    ptr_to_template->centre_of_collision_sphere[2].x = 1.0f;
    ptr_to_template->centre_of_collision_sphere[2].y = 2.0f;
    ptr_to_template->centre_of_collision_sphere[2].z = -1.0f;
    ptr_to_template->radius_of_collision_sphere[2] = 2;

    ptr_to_template->centre_of_collision_sphere[3].x = -1.0f;
    ptr_to_template->centre_of_collision_sphere[3].y = 2.0f;
    ptr_to_template->centre_of_collision_sphere[3].z = -1.0f;
    ptr_to_template->radius_of_collision_sphere[3] = 2;

    for (i = 0; i < NUMBER_OF_CAR_TEMPLATES; i++) {
        ptr_to_template = &car_template[i];
        ptr_to_template->index = i;
        if (CAR_cars_to_load[i] & 2) {
            CAR_cars_to_load[i] = 1;

            ptr_to_template->CAR_COLLISION_SPHERE = NuFabs(ptr_to_template->bounding_box[1].x) + 2.0f;
            if (NuFabs(ptr_to_template->bounding_box[1].x) != NuFabs(ptr_to_template->bounding_box[4].x)) {
                printf("X Offset centre on car %s.\n", ptr_to_template->name);
                exit(0);
            }
            ptr_to_template->TRAVEL_OF_COLLISION_SPHERE =
                    (NuFabs(ptr_to_template->bounding_box[1].z) < NuFabs(ptr_to_template->bounding_box[4].z)
                    ? NuFabs(ptr_to_template->bounding_box[1].z) : NuFabs(ptr_to_template->bounding_box[4].z)) + 2.0f
                    - ptr_to_template->CAR_COLLISION_SPHERE;

            if (ptr_to_template->TRAVEL_OF_COLLISION_SPHERE < 0.0f
                    || NuFabs(ptr_to_template->bounding_box[1].z + ptr_to_template->bounding_box[4].z) > 1.0f) {
                printf("Z Offset centre on car %s.\n", ptr_to_template->name);
                exit(0);
            }

            CAR_flesh_out_bounding_box(ptr_to_template->bounding_box);

            ptr_to_template->COLLIDE_UP = ptr_to_template->CAR_COLLISION_SPHERE
                    - (ptr_to_template->bounding_box[1].y - ptr_to_template->bounding_box[4].y) * 0.5f;

            highest = NuFabs(ptr_to_template->bounding_box[4].x);
            if (highest < NuFabs(ptr_to_template->bounding_box[4].y)) {
                highest = NuFabs(ptr_to_template->bounding_box[4].y);
            }
            if (highest < NuFabs(ptr_to_template->bounding_box[4].z)) {
                highest = NuFabs(ptr_to_template->bounding_box[4].z);
            }
            if (highest < NuFabs(ptr_to_template->bounding_box[1].x)) {
                highest = NuFabs(ptr_to_template->bounding_box[1].x);
            }
            if (highest < NuFabs(ptr_to_template->bounding_box[1].y)) {
                highest = NuFabs(ptr_to_template->bounding_box[1].y);
            }
            if (highest < NuFabs(ptr_to_template->bounding_box[1].z)) {
                highest = NuFabs(ptr_to_template->bounding_box[1].z);
            }
            ptr_to_template->radius_of_bounding_collision_box = highest + 1.0f;

            diff.x = ptr_to_template->wheel_pos[FRONT_LEFT].x;
            diff.z = ptr_to_template->wheel_pos[FRONT_LEFT].z;
            dist = NuFsqrt(diff.x * diff.x + diff.z * diff.z);
            ptr_to_template->HORIZ_ROT_RESPONSIVENESS = 1.8f / dist * 7.0f
                    / ptr_to_template->radius_of_bounding_collision_box;
            if (ptr_to_template == &car_template[GREY_FORD_BUGGY]) {
                ptr_to_template->HORIZ_ROT_RESPONSIVENESS *= 1.36f;
            }
            ptr_to_template->VERTI_ROT_RESPONSIVENESS = 0.6 * 3.0 / ptr_to_template->radius_of_bounding_collision_box;

            ptr_to_template->LINEAR_RESPONSIVENESS = 0.00175f;

            // the sums with 0.85f and 0.5f above allow for these two
            ptr_to_template->vertical_distance_from_car_centre_to_wheel -= 0.85f;
            ptr_to_template->vertical_distance_from_wheel_centre_to_floor += 0.5f;
        }
    }

    for (i = Y_DRIVER; i < TOTAL_NUMBER_OF_CAR_TEMPLATES_AND_Y_CAR_TEMPLATES; i++) {
        if (CAR_template_list[i] != -1) {
            y_car_template[CAR_template_list[i]] = car_template[i - Y_DRIVER];
            y_car_template[CAR_template_list[i]].index = i;
        }
    }

    car_template[DUMP_TRUCK].CAR_COLLISION_SPHERE = 16.0f;
    car_template[HERC_PLANE].CAR_COLLISION_SPHERE = 5.0f;

    if (MemFlag == 2) {
        pointer_to_scene_buffer.voidptr = temp_pointer_to_scene_buffer.voidptr;
    } else if (MemFlag == 3) {
        Perm_Scene_Buffer_Pointer.voidptr = temp_pointer_to_scene_buffer.voidptr;
    } else {
        FE_pointer_to_scene_buffer.voidptr = temp_pointer_to_scene_buffer.voidptr;
    }
}

/*
================
CAR_Load_and_Setup_Car_Templates

Does nothing.
================
*/
void CAR_Load_and_Setup_Car_Templates(void)
{
}

/*
================
CAR_Remove_Memory

Does nothing, and nothing calls it.
================
*/
void CAR_Remove_Memory(void)
{
}
