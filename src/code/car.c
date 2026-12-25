// car.c -- the cars: start values, forces of the wheels, movement, collisions with walls and with each other,
// drawing

#include "common.h"

float PAL_SPEED_FRIG = 1.0f;
float PAL_SPEED_FRIG_TWO = 1.2f;
float PAL_SPEED_FRIG_TWO_Y = 1.0f;
float PAL_ALONG_VEL_INCREMENT = 0.0f;
float PAL_ALONG_VEL_INCREMENT_Y = 0.0f;
int get_out_timer = 0;
NUVEC ZERO_VECTOR = { 0.0f };
float extra_bit = 0.0f;
unsigned int SF_DBG_SND = 8191;
int car_init_frig = 1;
unsigned char CAR_night_time;
float DBG_LIGHT;
short wall_impact;
short wall_impact2;
unsigned short CAR_global_id;
int CAR_damage;
VEHICLE_TYPE temp_car;

/*
================
CAR_Init_A_Vehicle_Structure

Puts a car of the given template at a place with a direction and a speed, and gives its state the start
values. Outside the car menu the car is set on the ground below and tilted to fit it, which changes the
caller's initial_rot. An initial speed of 10000 stands for 0.66 of the speed where the template's thrust ends.
Damage, owner and grip are left alone while car_init_frig is 0.

Two pieces have no effect: the test for 100 inside the search for the ground, which is never true, and the loop
without a round behind grade_of_physics. They leave no instruction in this release; July's build has the code of
both.
================
*/
void CAR_Init_A_Vehicle_Structure(VEHICLE_TYPE *ptr_to_vehicle, int vehicle_template, NUVEC *initial_pos,
        NUVEC *initial_rot, float initial_speed)
{
    int i;
    NUVEC position;
    NUMTX temp_mtx;
    int flavour = vehicle_template;
    NUVEC temp_pos;
    float hc = 0.0f;
    float hf;
    float hs;

    ptr_to_vehicle->index = ptr_to_vehicle - vehicle;

    if (ptr_to_vehicle->index == (Wreckless_Sound.Car.Manual_Upkeep.play_car_screech & 0xFFFF)) {
        Wreckless_Sound.Car.Manual_Upkeep.play_car_screech = 0;
    }
    if (ptr_to_vehicle->index == (Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech & 0xFFFF)) {
        Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech = 0;
    }
    if (ptr_to_vehicle->index == (Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech & 0xFFFF)) {
        Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech = 0;
    }

    if (flavour < Y_DRIVER) {
        ptr_to_vehicle->ctemplate = &car_template[flavour];
    } else {
        ptr_to_vehicle->ctemplate = &y_car_template[CAR_template_list[flavour]];
    }

    for (i = 0; i < 4; i++) {
        ptr_to_vehicle->prev_links[i] = 0;
        ptr_to_vehicle->next_links[i] = 0;
        ptr_to_vehicle->box_nums[i] = 0;
    }

    ptr_to_vehicle->number_of_barrels_remaining = ptr_to_vehicle->ctemplate->number_of_barrels;
    ptr_to_vehicle->col_count = 0;
    ptr_to_vehicle->pos = *initial_pos;

    if (SS_game_state != FE_CAR_MENU) {
        // up until there is ground below: NewShadow returns 2000000 where it finds none
        for (i = 0; i < 100; i++) {
            hc = NewShadow(&ptr_to_vehicle->pos, 0.0f, 0.0f, 0);
            if (hc == 2000000.0f) {
                ptr_to_vehicle->pos.x += 0.0f;
                ptr_to_vehicle->pos.y += 1.0f;
            } else {
                break;
            }
            // never true, because the loop ends at 99
            if (i == 100) {
                exit(0);
            }
        }
        ptr_to_vehicle->pos.y = hc - ptr_to_vehicle->ctemplate->vertical_distance_from_car_centre_to_wheel + 1.0f
                + extra_bit;

        temp_pos = ptr_to_vehicle->pos;

        temp_pos.z += COS16(initial_rot->y) * 5.0f;
        temp_pos.x += SIN16(initial_rot->y) * 5.0f;
        hf = NewShadow(&temp_pos, 0.0f, 0.0f, 0);

        initial_rot->x = -NuAtan2D(hf - hc, 5.0f);

        temp_pos = ptr_to_vehicle->pos;

        temp_pos.x += COS16(initial_rot->y) * 5.0f;
        temp_pos.z -= SIN16(initial_rot->y) * 5.0f;
        hs = NewShadow(&temp_pos, 0.0f, 0.0f, 0);

        initial_rot->z = NuAtan2D(hs - hc, 5.0f);
    }

    ptr_to_vehicle->rot = *initial_rot;
    CAR_Set_Car_Rotation_Matrices_From_Euler(ptr_to_vehicle);

    ptr_to_vehicle->linear_velocity = ZERO_VECTOR;
    ptr_to_vehicle->speed = 0.0f;
    ptr_to_vehicle->car_thrust = 0.0f;
    ptr_to_vehicle->car_thrust_both = 0;
    ptr_to_vehicle->steering_amount = 0.0f;
    ptr_to_vehicle->move_com = ZERO_VECTOR;

    ptr_to_vehicle->generated_collision_points = 0;
    ptr_to_vehicle->have_we_collided = 0;
    ptr_to_vehicle->hit_by_rocket = 0;
    ptr_to_vehicle->wall_damage = 0;
    ptr_to_vehicle->reversing = 0;

    ptr_to_vehicle->damage_frames_hit = 0;

    for (i = 0; i < 8; i++) {
        ptr_to_vehicle->col_force[i].origin_pos = ZERO_VECTOR;
        ptr_to_vehicle->col_force[i].force_vector = ZERO_VECTOR;
    }

    for (i = 0; i < NUMBER_OF_WHEELS; i++) {
        ptr_to_vehicle->wheel[i].pos = ptr_to_vehicle->ctemplate->wheel_pos[i];

        temp_mtx = numtx_identity;
        NuMtxTranslate(&temp_mtx, &ptr_to_vehicle->wheel[i].pos);
        NuMtxMul(&temp_mtx, &temp_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxTranslate(&temp_mtx, &ptr_to_vehicle->pos);
        NuVecMtxTransform(&position, &ZERO_VECTOR, &temp_mtx);

        ptr_to_vehicle->wheel[i].old_tyre_position = position;
        ptr_to_vehicle->wheel[i].old_tyre_1_on_ground = position;
        ptr_to_vehicle->wheel[i].old_tyre_2_on_ground = position;

        ptr_to_vehicle->wheel[i].rot.y = 0.0f;
        ptr_to_vehicle->wheel[i].rot.x = 0.0f;
        ptr_to_vehicle->wheel[i].rot.z = 0.0f;
        ptr_to_vehicle->wheel[i].distance_travelled = 0.0f;
        ptr_to_vehicle->wheel[i].old_travel = 1.0f;
        ptr_to_vehicle->wheel[i].distance_travelled = 0.0f;
    }

    ptr_to_vehicle->total_car_linear_force = ZERO_VECTOR;
    ptr_to_vehicle->total_car_torque = ZERO_VECTOR;

    ptr_to_vehicle->grade_of_physics = 1;
    if (SS_game_state != FE_CAR_MENU) {
        // no round: the car isn't moved here
        for (i = 0; i < 0; i++) {
            CAR_From_Forces_Move_and_Collide_Car(ptr_to_vehicle);
            CAR_Calculate_Car_Forces_And_Position_Wheels(ptr_to_vehicle);
        }
    }

    if (TWO_PLAYER) {
        if ((ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1])
                && ptr_to_vehicle->ctemplate->enviroment_map_special) {
            ptr_to_vehicle->environment_mapping = 1;
        } else {
            ptr_to_vehicle->environment_mapping = 0;
        }
    } else if (ptr_to_vehicle->ctemplate->enviroment_map_special) {
        ptr_to_vehicle->environment_mapping = 1;
    }
    ptr_to_vehicle->high_poly = 1;
    ptr_to_vehicle->separate_wheels = ptr_to_vehicle->ctemplate->draw_wheels;
    ptr_to_vehicle->shadow = 1;
    ptr_to_vehicle->can_generate_skids = 1;
    ptr_to_vehicle->grade_of_physics = 1;
    ptr_to_vehicle->terrain_risk = 0;
    ptr_to_vehicle->expensive_tyre_collision = 1;

    ptr_to_vehicle->red_light = 0;
    ptr_to_vehicle->gre_light = 0;
    ptr_to_vehicle->blu_light = 0;
    ptr_to_vehicle->brightness = 0;

    if (ptr_to_vehicle->index >= 2) {
        ptr_to_vehicle->expensive_tyre_collision = 0;
        ptr_to_vehicle->environment_mapping = 0;
        ptr_to_vehicle->high_poly = 0;
        ptr_to_vehicle->separate_wheels = 0;
        ptr_to_vehicle->shadow = 0;
        ptr_to_vehicle->grade_of_physics = 4;
        ptr_to_vehicle->terrain_risk = 1;
    }

    if (initial_speed == 10000.0f) {
        initial_speed = ptr_to_vehicle->ctemplate->SPEED_FOR_THRUST_CUTOUT * 0.66f;
    }

    ptr_to_vehicle->linear_velocity.x = SIN16(initial_rot->y - 0x8000) * initial_speed;
    ptr_to_vehicle->linear_velocity.y = 0.0f;
    ptr_to_vehicle->linear_velocity.z = COS16(initial_rot->y - 0x8000) * initial_speed;

    if (car_init_frig) {
        ptr_to_vehicle->damage_accumulated = 0.0f;
        ptr_to_vehicle->total_damage = 0;
        ptr_to_vehicle->major_damage_state = 0;
        ptr_to_vehicle->lives = 6;

        // the kind of owner is one bit: 1 for the players, 8 for the traffic, 2 for the others. A car takes damage from
        // the kinds in its collision_bits, here from all
        if (ptr_to_vehicle->index < 2) {
            ptr_to_vehicle->owner_type = 1;
        } else if (ptr_to_vehicle->index < 18) {
            ptr_to_vehicle->owner_type = 2;
        } else if (ptr_to_vehicle->index < 49) {
            ptr_to_vehicle->owner_type = 8;
        } else {
            ptr_to_vehicle->owner_type = 2;
        }
        ptr_to_vehicle->collision_bits = 15;

        ptr_to_vehicle->shunt_ability = ptr_to_vehicle->ctemplate->default_shunt_ability;
        ptr_to_vehicle->shunt_ability_with_player = ptr_to_vehicle->ctemplate->default_shunt_ability;

        if (cheats[CHEAT_VERY_SOLID_CAR].activated == 1
                && (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1])) {
            ptr_to_vehicle->shunt_ability = 0.1f;
            ptr_to_vehicle->shunt_ability_with_player = 0.1f;
        }

        ptr_to_vehicle->extra_grip_multiplier = 1.0f;

        ptr_to_vehicle->handbrake = 0.0f;

        ptr_to_vehicle->car_collision_rotation_multiplier = 1.0f;
        ptr_to_vehicle->car_collision_rotation_multiplier_xz = 1.0f;
        ptr_to_vehicle->damaged = 0;
        ptr_to_vehicle->all_damage = 0;
        ptr_to_vehicle->over_water = 0;
        ptr_to_vehicle->top_speed_multiplier = 1.0f;
        ptr_to_vehicle->flashing = 0;
    }

    ptr_to_vehicle->rolling = 0;
}

float temp_5 = 2.0f;
float temp_6 = 10.0f;
float temp_7 = 2.0f;
float tom1 = 15.0f;
float tom2 = 150.0f;

/*
================
CAR_Calculate_Roof_Forces

Adds the forces of the ground on four points of the roof, one above each wheel, to the car's total force and
torque. It is for a car that lies on its side or roof. The player's car makes a bash sound when such a point
is all the way down.
================
*/
void CAR_Calculate_Roof_Forces(VEHICLE_TYPE *ptr_to_vehicle)
{
    int i;
    CAR_TEMPLATE_TYPE *ptr_to_template = ptr_to_vehicle->ctemplate;
    NUVEC displacement;
    NUVEC position;
    float magnitude;
    float xx_dot_nn;
    NUMTX temp_mtx;
    NUVEC vertical_displacement;
    float compression;
    float new;
    NUVEC origin = { 0.0f, 0.0f, 0.0f };
    NUVEC local_torque;
    float one_over_physics_grade;
    float t_travel;
    NUVEC force_pos;
    NUVEC force_vector;
    NUVEC temp_pos_of_point;

    for (i = 0; i < NUMBER_OF_WHEELS; i++) {
        temp_mtx = numtx_identity;
        temp_pos_of_point = ptr_to_vehicle->wheel[i].pos;
        temp_pos_of_point.y = ptr_to_template->bounding_box[i].y;
        NuMtxTranslate(&temp_mtx, &temp_pos_of_point);
        NuMtxMul(&temp_mtx, &temp_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxTranslate(&temp_mtx, &ptr_to_vehicle->pos);

        NuVecMtxTransform(&position, &origin, &temp_mtx);

        new = NewShadow(&position, 0.0f, 8.0f, 0);
        t_travel = position.y - new;
        if (t_travel > 2.0f) {
            t_travel = 2.0f;
        }
        if (t_travel < 0.0f) {
            t_travel = 0.0f;
        }
        compression = 2.0f - t_travel;

        if (t_travel == 0.0f) {
            if (ptr_to_vehicle == &vehicle[0]) {
                Wreckless_Sound.Car.Fire_And_Forget.play_car_bash = ptr_to_vehicle->index + (CAR_global_id << 16);
                Wreckless_Sound.Car.Volume.volume_bash = (0x3FFF - SNDMAN_SFXVolume) / 2;
                ptr_to_vehicle->global_id = CAR_global_id++;
                if (CAR_global_id > 65534) {
                    CAR_global_id = 0;
                }
            }
        }

        force_pos = position;
        force_vector = ZERO_VECTOR;

        magnitude = compression * compression * GLOBAL_GRAVITY * temp_7;

        if (t_travel > ptr_to_vehicle->roof_old_travel[i]) {
            magnitude *= 0.25;
        }
        ptr_to_vehicle->roof_old_travel[i] = t_travel;

        force_vector.x = ShadNorm.x * -magnitude;
        force_vector.y = ShadNorm.y * -magnitude;
        force_vector.z = ShadNorm.z * -magnitude;

        one_over_physics_grade = 1.0f / ptr_to_vehicle->grade_of_physics;

        displacement.x = (position.x - ptr_to_vehicle->roof_old_point[i].x) * one_over_physics_grade;
        displacement.y = (position.y - ptr_to_vehicle->roof_old_point[i].y) * one_over_physics_grade;
        displacement.z = (position.z - ptr_to_vehicle->roof_old_point[i].z) * one_over_physics_grade;
        ptr_to_vehicle->roof_old_point[i] = position;

        xx_dot_nn = displacement.x * ShadNorm.x + displacement.y * ShadNorm.y + displacement.z * ShadNorm.z;
        vertical_displacement.x = xx_dot_nn * ShadNorm.x;
        vertical_displacement.y = xx_dot_nn * ShadNorm.y;
        vertical_displacement.z = xx_dot_nn * ShadNorm.z;
        displacement.x -= vertical_displacement.x;
        displacement.y -= vertical_displacement.y;
        displacement.z -= vertical_displacement.z;

        magnitude = -temp_5 * compression;
        if (ptr_to_vehicle->rolling == 1) {
            magnitude = 0.0f;
        }
        force_vector.x += displacement.x * magnitude;
        force_vector.y += displacement.y * magnitude;
        force_vector.z += displacement.z * magnitude;

        xx_dot_nn = displacement.x * ShadNorm.x + displacement.y * ShadNorm.y + displacement.z * ShadNorm.z;
        vertical_displacement.x = xx_dot_nn * ShadNorm.x;
        vertical_displacement.y = xx_dot_nn * ShadNorm.y;
        vertical_displacement.z = xx_dot_nn * ShadNorm.z;
        displacement.x -= vertical_displacement.x;
        displacement.y -= vertical_displacement.y;
        displacement.z -= vertical_displacement.z;

        if (t_travel == 0.0f) {
            force_vector.x -= vertical_displacement.x * tom2;
            force_vector.y -= vertical_displacement.y * tom2;
            force_vector.z -= vertical_displacement.z * tom2;

            force_vector.x += ShadNorm.x * tom1;
            force_vector.y += ShadNorm.y * tom1;
            force_vector.z += ShadNorm.z * tom1;
        }

        ptr_to_vehicle->total_car_linear_force.x += force_vector.x;
        ptr_to_vehicle->total_car_linear_force.y += force_vector.y;
        ptr_to_vehicle->total_car_linear_force.z += force_vector.z;

        displacement.x = force_pos.x - (ptr_to_vehicle->pos.x + ptr_to_vehicle->move_com.x);
        displacement.y = force_pos.y - (ptr_to_vehicle->pos.y + ptr_to_vehicle->move_com.y);
        displacement.z = force_pos.z - (ptr_to_vehicle->pos.z + ptr_to_vehicle->move_com.z);
        local_torque.x = displacement.y * force_vector.z - displacement.z * force_vector.y;
        local_torque.y = -(displacement.x * force_vector.z) + displacement.z * force_vector.x;
        local_torque.z = displacement.x * force_vector.y - displacement.y * force_vector.x;
        ptr_to_vehicle->total_car_torque.x += local_torque.x;
        ptr_to_vehicle->total_car_torque.y += local_torque.y;
        ptr_to_vehicle->total_car_torque.z += local_torque.z;
    }
}

float temp_101 = 0.15f;
float temp_spe = 1.0f;
float temp_mul = 1.75f;
float tyty = 0.05f;
float power_one = 0.5f;
float shadow_lower = 0.25f;
float power_two = 0.2f;
float extra_bounce = 2.0f;

/*
================
CAR_Calculate_Car_Forces_And_Position_Wheels

Works out the force and torque that the four wheels give a car by suspension, friction, thrust and steering,
and sets the wheels on the ground. It also remembers the last safe places, takes a car out of the water,
starts skid marks and screeching, and blends the car's light from the kind of ground. A car whose count of
rolling is above 150 is set up again where it is. A car is only worked out in one of grade_of_physics frames.
================
*/
void CAR_Calculate_Car_Forces_And_Position_Wheels(VEHICLE_TYPE *ptr_to_vehicle)
{
    int i;
    WHEEL_TYPE *wheel;
    CAR_TEMPLATE_TYPE *ptr_to_template = ptr_to_vehicle->ctemplate;
    NUVEC displacement;
    NUVEC position;
    NUVEC position_2;
    float magnitude;
    float xx_dot_nn;
    NUMTX temp_mtx;
    NUVEC fore_position;
    NUVEC unit_wheel_direction;
    NUVEC forward_wheel_motion;
    NUVEC vertical_displacement;
    float travel;
    float new;
    float new_2;
    float mag_disp;
    NUVEC unit_fore = { 0.0f, 0.0f, -1.0f };
    NUVEC unit_up = { 0.0f, 1.0f, 0.0f };
    NUVEC origin = { 0.0f, 0.0f, 0.0f };
    NUVEC origin_2 = { 0.5f, 0.0f, 0.0f };
    int draw_skid;
    int just_update_values;
    float current_friction_parameter;
    NUVEC local_torque;
    float one_over_physics_grade;
    float compression;
    int tempi = 0;
    float current_steering_amount;
    float k = 0.0f;
    float actual_suspension_damping;
    NUVEC unit_up_direction;
    NUVEC up_position;
    NUVEC force_vector;
    NUVEC force_pos;
    char lets_add_friction_to_stop;
    float local_cutout;
    float mag_save[4];
    int new_red = 0;
    int new_gre = 0;
    int new_blu = 0;
    float save_keenness;
    int back_didnt_skid = 1;

    if (ptr_to_vehicle->rolling > 150) {
        VEH_destroy_box_link(ptr_to_vehicle - vehicle);
        car_init_frig = 0;
        CAR_Init_A_Vehicle_Structure(ptr_to_vehicle, ptr_to_vehicle->ctemplate->index, &ptr_to_vehicle->pos,
                &ptr_to_vehicle->rot, 0.0f);

        car_init_frig = 1;
        VEH_update_box_links(ptr_to_vehicle - vehicle, 12);
        ptr_to_vehicle->rolling = 0;
    }

    if (paused) {
        return;
    }

    ptr_to_vehicle->generated_collision_points = 0;
    ptr_to_vehicle->have_we_collided = 0;
    ptr_to_vehicle->hit_strength = 0.0f;
    ptr_to_vehicle->collision_damage = 0.0f;

    if ((SS_clock + ptr_to_vehicle->index) % ptr_to_vehicle->grade_of_physics != 0) {
        return;
    }

    if ((ptr_to_vehicle->index < 18 && current_level != MISSION_B10_EASY
            && current_level != MISSION_B10_HARD) || ptr_to_vehicle->index < 2) {
        if (ptr_to_vehicle->over_water == 0) {
            float t1;
            float t2;

            t1 = ptr_to_vehicle->safe_points[0].x - ptr_to_vehicle->pos.x;
            t2 = ptr_to_vehicle->safe_points[0].z - ptr_to_vehicle->pos.z;
            if (t1 > 48.0f || t1 < -48.0f || t2 > 48.0f || t2 < -48.0f) {
                if (ptr_to_vehicle->wheel[FRONT_LEFT].old_travel != 2.0f
                        && ptr_to_vehicle->wheel[FRONT_RIGHT].old_travel != 2.0f
                        && ptr_to_vehicle->wheel[BACK_LEFT].old_travel != 2.0f
                        && ptr_to_vehicle->wheel[BACK_RIGHT].old_travel != 2.0f) {
                    t1 = ptr_to_vehicle->wheel[FRONT_LEFT].old_tyre_position.y
                            - ptr_to_vehicle->wheel[FRONT_RIGHT].old_tyre_position.y;
                    t2 = ptr_to_vehicle->wheel[FRONT_LEFT].old_tyre_position.y
                            - ptr_to_vehicle->wheel[BACK_LEFT].old_tyre_position.y;

                    if (t1 < 0.5f && t1 > -0.5f && t2 < 2.5f && t2 > -2.5f) {
                        ptr_to_vehicle->safe_rots[1] = ptr_to_vehicle->safe_rots[0];
                        ptr_to_vehicle->safe_rots[0] = ptr_to_vehicle->rot.y;
                        ptr_to_vehicle->safe_points[1] = ptr_to_vehicle->safe_points[0];
                        ptr_to_vehicle->safe_points[0].x = ptr_to_vehicle->pos.x;
                        ptr_to_vehicle->safe_points[0].y = ptr_to_vehicle->pos.y;
                        ptr_to_vehicle->safe_points[0].z = ptr_to_vehicle->pos.z;
                    }
                }
            }
        }
        if (ptr_to_vehicle->pos.y < world_base_y && ptr_to_vehicle->over_water
                && ptr_to_vehicle->lchk_y >= world_base_y) {
            VEH_repos_vehicle_after_water(ptr_to_vehicle - vehicle);
            if (ptr_to_vehicle->index < 2) {
                Wreckless_Sound.Car.Fire_And_Forget.play_car_into_water_large_splash = 1;
                for (i = 0; i < 20; i++) {
                    save_keenness = camera_settings[new_camera_view].keenness_to_camera_position;
                    camera_settings[new_camera_view].keenness_to_camera_position = 1.0f;
                    CAMERA_General(new_camera_view);
                    camera_settings[new_camera_view].keenness_to_camera_position = save_keenness;
                }
            }
        }
        ptr_to_vehicle->lchk_y = ptr_to_vehicle->pos.y;
    }

    actual_suspension_damping = ptr_to_template->SUS_DAMPING / ptr_to_vehicle->grade_of_physics;

    local_cutout = ptr_to_template->SPEED_FOR_THRUST_CUTOUT;
    if (cheats[CHEAT_SUPER_SPEED].activated == 1 && (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1])) {
        local_cutout *= 1.33f;
    }
    if (TWO_PLAYER) {
        local_cutout *= 0.85f;
    }

    current_friction_parameter = ((local_cutout - ptr_to_vehicle->speed) * ptr_to_template->FRICTION_LOW_SPEED
            + ptr_to_vehicle->speed * ptr_to_template->FRICTION_TOP_SPEED) / local_cutout;

    i = ptr_to_template - car_template;
    if ((ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1]) && (i < TAXI_R || i == YAKUZA)) {
        if (ptr_to_vehicle->speed < 1.0f) {
            current_friction_parameter *= 2.0f;
        } else if (ptr_to_vehicle->speed < 0.5) {
            // BUG: never reached, because the test above takes these speeds as well
            current_friction_parameter *= 4.0f;
        }
    }

    current_friction_parameter *= ptr_to_vehicle->extra_grip_multiplier;

    if (cheats[CHEAT_LOW_FRICTION].activated == 1) {
        current_friction_parameter /= 2.0f;
    }
    if (cheats[CHEAT_HIGH_FRICTION].activated == 1) {
        current_friction_parameter *= 2.0f;
    }

    ptr_to_vehicle->car_thrust /= current_friction_parameter;

    current_steering_amount = ((local_cutout - ptr_to_vehicle->speed) * ptr_to_vehicle->steering_amount
            + ptr_to_vehicle->speed * (ptr_to_vehicle->steering_amount * ptr_to_template->MAX_SPEED_STEERING_SCALING))
            / local_cutout;

    if (ptr_to_vehicle->car_thrust_both) {
        current_steering_amount = ptr_to_vehicle->steering_amount;
    }

    if (cheats[CHEAT_SUPER_STEERING].activated == 1) {
        current_steering_amount *= 1.5f;
    }

    ptr_to_vehicle->car_thrust = ((local_cutout - ptr_to_vehicle->speed) * ptr_to_vehicle->car_thrust
            * ptr_to_template->LOW_SPEED_THRUST_SCALING + ptr_to_vehicle->speed * ptr_to_vehicle->car_thrust)
            / local_cutout;

    i = ptr_to_template - car_template;
    if (ptr_to_vehicle->speed < temp_spe && (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1])
            && (i < TAXI_R || i == YAKUZA)) {
        ptr_to_vehicle->car_thrust *= temp_mul;
    }

    if ((ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1]) && ptr_to_vehicle->handbrake != 1.0f) {
        if (ptr_to_vehicle->car_thrust < 0.0f && ptr_to_vehicle->reversing == 0) {
            ptr_to_vehicle->handbrake = tyty;
        } else {
            ptr_to_vehicle->handbrake = 0.0f;
        }
    }

    if (ptr_to_vehicle->speed > local_cutout * ptr_to_vehicle->top_speed_multiplier && ptr_to_vehicle->car_thrust > 0.0f
            && ptr_to_vehicle->reversing == 0) {
        ptr_to_vehicle->car_thrust = 0.0f;
    }
    if (ptr_to_vehicle->speed > ptr_to_template->SPEED_FOR_THRUST_CUTOUT && ptr_to_vehicle->car_thrust < 0.0f
            && ptr_to_vehicle->reversing == 1) {
        ptr_to_vehicle->car_thrust = 0.0f;
    }

    if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
        ptr_to_vehicle->wheel[FRONT_LEFT].rot.y = current_steering_amount;
        ptr_to_vehicle->wheel[FRONT_RIGHT].rot.y = current_steering_amount;
    }

    if (ptr_to_vehicle->terrain_risk == 0) {
        new = NewShadow(&ptr_to_vehicle->pos, 0.0f, 8.0f, 0);
        tempi = ShadowInfo();
        if (new == 2000000.0f) {
            ShadNorm.x = 0.0f;
            ShadNorm.y = 1.0f;
            ShadNorm.z = 0.0f;
        }

        k = ptr_to_vehicle->pos.x * ShadNorm.x + new * ShadNorm.y + ptr_to_vehicle->pos.z * ShadNorm.z;
    }

    NuVecMtxTransform(&position, &unit_up, &ptr_to_vehicle->car_position_matrix);
    if (position.y < 0.5f) {
        ptr_to_vehicle->rolling++;

        NuVecMtxTransform(&position, &unit_fore, &ptr_to_vehicle->car_position_matrix);
        if (position.y > 0.5f || position.y < -0.5) {
            ptr_to_vehicle->rolling += 2;
        }
    } else {
        ptr_to_vehicle->rolling = 0;
    }

    NuVecMtxTransform(&ptr_to_vehicle->move_com, &ptr_to_template->COM_FOR_FORCES,
            &ptr_to_vehicle->car_position_matrix);

    ptr_to_vehicle->total_car_linear_force = ZERO_VECTOR;
    ptr_to_vehicle->total_car_torque = ZERO_VECTOR;

    if (ptr_to_vehicle->rolling) {
        CAR_Calculate_Roof_Forces(ptr_to_vehicle);
    } else {
        ptr_to_vehicle->total_car_linear_force = ZERO_VECTOR;
        ptr_to_vehicle->total_car_torque = ZERO_VECTOR;
    }

    for (i = BACK_RIGHT; i >= 0; i--) {
        wheel = &ptr_to_vehicle->wheel[i];

        temp_mtx = numtx_identity;
        wheel->pos.y = ptr_to_template->vertical_distance_from_car_centre_to_wheel;
        if (i < BACK_LEFT) {
            NuMtxRotateY(&temp_mtx, (int) wheel->rot.y);
        }
        NuMtxTranslate(&temp_mtx, &wheel->pos);
        NuMtxMul(&temp_mtx, &temp_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxTranslate(&temp_mtx, &ptr_to_vehicle->pos);

        if (i == FRONT_LEFT || i == BACK_LEFT) {
            origin_2.x = ptr_to_vehicle->ctemplate->tyre_width;
        } else {
            origin_2.x = -ptr_to_vehicle->ctemplate->tyre_width;
        }

        NuVecMtxTransform(&position, &origin, &temp_mtx);
        NuVecMtxTransform(&position_2, &origin_2, &temp_mtx);
        NuVecMtxTransform(&fore_position, &unit_fore, &temp_mtx);
        unit_wheel_direction.x = fore_position.x - position.x;
        unit_wheel_direction.y = fore_position.y - position.y;
        unit_wheel_direction.z = fore_position.z - position.z;
        NuVecMtxTransform(&up_position, &unit_up, &temp_mtx);
        unit_up_direction.x = up_position.x - position.x;
        unit_up_direction.y = up_position.y - position.y;
        unit_up_direction.z = up_position.z - position.z;

        if (ptr_to_vehicle->terrain_risk) {
            new = NewShadow(&position, 0.0f, 8.0f, 0);
            if (new == 2000000.0f) {
                ShadNorm.x = 0.0f;
                ShadNorm.y = 1.0f;
                ShadNorm.z = 0.0f;
            }

            if (ptr_to_vehicle->expensive_tyre_collision) {
                new_2 = NewShadow(&position_2, 0.0f, 8.0f, 0);
                if (new_2 == 2000000.0f) {
                    ShadNorm.x = 0.0f;
                    ShadNorm.y = 1.0f;
                    ShadNorm.z = 0.0f;
                }

                if (new_2 > new) {
                    new = new_2;
                }
            }
            tempi = ShadowInfo();
        } else {
            new = (k - position.x * ShadNorm.x - position.z * ShadNorm.z) / ShadNorm.y;
        }

        travel = position.y - new;

        if (travel > 2.0f) {
            travel = 2.0f;
        }
        if (travel < 0.0f) {
            travel = 0.0f;
        }
        compression = 2.0f - travel;
        magnitude = compression * compression * GLOBAL_GRAVITY;

        compression = 2.0f - travel;

        wheel->pos.y = ptr_to_template->vertical_distance_from_wheel_centre_to_floor
                + ptr_to_template->vertical_distance_from_car_centre_to_wheel - travel;

        if (ptr_to_vehicle->terrain_risk == 0 && tempi == 1) {
            tempi = 4;
        }
        ptr_to_vehicle->over_water = 0;
        // the kind of ground: 11 is water, and 15 to 20 are the kinds in tunnels
        switch (tempi) {
        case 3:
            new_red += 160;
            new_gre += 160;
            new_blu += 160;
            break;
        case 2:
            new_red += 192;
            new_gre += 192;
            new_blu += 192;
            break;
        case 4:
            new_red += 128;
            new_gre += 128;
            new_blu += 128;
            break;
        case 1:
            new_red += 96;
            new_gre += 96;
            new_blu += 96;
            break;
        case 15:
            new_red += 255;
            new_gre += 255;
            new_blu += 170;
            break;
        case 5:
            new_red += 255;
            new_gre += 255;
            new_blu += 170;
            break;
        case 16:
            new_red += 222;
            new_gre += 180;
            new_blu += 100;
            break;
        case 6:
            new_red += 222;
            new_gre += 180;
            new_blu += 100;
            break;
        case 17:
            new_red += 190;
            new_gre += 130;
            new_blu += 35;
            break;
        case 7:
            new_red += 190;
            new_gre += 130;
            new_blu += 35;
            break;
        case 8:
            new_red += 180;
            new_gre += 60;
            break;
        case 9:
            new_red += 150;
            new_blu += 20;
            break;
        case 10:
            new_red += 255;
            new_gre += 255;
            new_blu += 170;
            break;
        case 11:
            new_red += 128;
            new_gre += 128;
            new_blu += 128;
            ptr_to_vehicle->over_water = 1;
            break;
        case 18:
            new_red += 96;
            new_gre += 96;
            new_blu += 96;
            break;
        case 19:
            new_red += 160;
            new_gre += 160;
            new_blu += 160;
            break;
        case 20:
            new_red += 128;
            new_gre += 128;
            new_blu += 128;
            break;
        default:
            new_red += 128;
            new_gre += 128;
            new_blu += 128;
            break;
        }

        if (ptr_to_vehicle == &vehicle[0]) {
            LENS_TerrainID = tempi;
        }

        force_pos = position;

        if (travel == 0.0f && wheel->old_travel == 0.0f) {
            magnitude *= extra_bounce;
        } else {
            if (travel > wheel->old_travel
                    || (cheats[CHEAT_HIGH_UNSTABLE_SUSPENSION].activated == 1
                    && (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1]))) {
                magnitude *= actual_suspension_damping;
            }
            wheel->old_travel = travel;
        }

        if (travel == 0.0f || ptr_to_vehicle->rolling) {
            force_vector.x = ShadNorm.x * -magnitude;
            force_vector.y = ShadNorm.y * -magnitude;
            force_vector.z = ShadNorm.z * -magnitude;
        } else {
            force_vector.x = unit_up_direction.x * -magnitude;
            force_vector.y = unit_up_direction.y * -magnitude;
            force_vector.z = unit_up_direction.z * -magnitude;
        }

        one_over_physics_grade = 1.0f / ptr_to_vehicle->grade_of_physics;
        displacement.x = (position.x - wheel->old_tyre_position.x) * one_over_physics_grade;
        displacement.y = (position.y - wheel->old_tyre_position.y) * one_over_physics_grade;
        displacement.z = (position.z - wheel->old_tyre_position.z) * one_over_physics_grade;
        wheel->old_tyre_position = position;

        if (ptr_to_vehicle->grade_of_physics == 1 && NuFabs(displacement.x) < temp_101
                && NuFabs(displacement.y) < temp_101 && NuFabs(displacement.z) < temp_101
                && ptr_to_vehicle->car_thrust == 0.0f) {
            lets_add_friction_to_stop = 1;
        } else {
            lets_add_friction_to_stop = 0;
        }

        xx_dot_nn = displacement.x * ShadNorm.x + displacement.y * ShadNorm.y + displacement.z * ShadNorm.z;
        vertical_displacement.x = xx_dot_nn * ShadNorm.x;
        vertical_displacement.y = xx_dot_nn * ShadNorm.y;
        vertical_displacement.z = xx_dot_nn * ShadNorm.z;
        displacement.x -= vertical_displacement.x;
        displacement.y -= vertical_displacement.y;
        displacement.z -= vertical_displacement.z;

        if (travel == 0.0f) {
            force_vector.x -= vertical_displacement.x * tom2;
            force_vector.y -= vertical_displacement.y * tom2;
            force_vector.z -= vertical_displacement.z * tom2;

            force_vector.x += ShadNorm.x * tom1;
            force_vector.y += ShadNorm.y * tom1;
            force_vector.z += ShadNorm.z * tom1;
        }

        xx_dot_nn = displacement.x * unit_wheel_direction.x + displacement.y * unit_wheel_direction.y
                + displacement.z * unit_wheel_direction.z;
        forward_wheel_motion.x = xx_dot_nn * unit_wheel_direction.x;
        forward_wheel_motion.y = xx_dot_nn * unit_wheel_direction.y;
        forward_wheel_motion.z = xx_dot_nn * unit_wheel_direction.z;

        displacement.x -= forward_wheel_motion.x * (1.0f - ptr_to_vehicle->handbrake);
        displacement.y -= forward_wheel_motion.y * (1.0f - ptr_to_vehicle->handbrake);
        displacement.z -= forward_wheel_motion.z * (1.0f - ptr_to_vehicle->handbrake);

        magnitude = -current_friction_parameter * compression * 0.5f;

        if (lets_add_friction_to_stop) {
            magnitude *= 10.0f;
        }

        if (cheats[CHEAT_BACK_SLIDE_OUT].activated == 1
                && (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1])) {
            if (i < BACK_LEFT) {
                magnitude *= ptr_to_template->FRONT_WHEEL_FRICTION_WEIGHTING + 1.0f;
            } else {
                magnitude *= 0.5f;
            }
        } else if (i < BACK_LEFT) {
            magnitude *= 1.0f + ptr_to_template->FRONT_WHEEL_FRICTION_WEIGHTING;
        } else {
            magnitude *= 1.0f - ptr_to_template->FRONT_WHEEL_FRICTION_WEIGHTING;
        }

        if (i == FRONT_LEFT || i == BACK_LEFT) {
            wheel->rot.x += xx_dot_nn * ptr_to_template->ROTATING_WHEEL_SPEED;
        } else {
            wheel->rot.x -= xx_dot_nn * ptr_to_template->ROTATING_WHEEL_SPEED;
        }
        if (xx_dot_nn < 0.0f) {
            ptr_to_vehicle->reversing = 1;
        } else {
            ptr_to_vehicle->reversing = 0;
        }

        if (ptr_to_vehicle->ctemplate->brake_light && xx_dot_nn * ptr_to_template->ROTATING_WHEEL_SPEED < 0.0f
                && ptr_to_vehicle->car_thrust < 0.0f) {
            ptr_to_vehicle->car_is_braking = 1;
        } else {
            ptr_to_vehicle->car_is_braking = 0;
        }

        if (ptr_to_vehicle->car_thrust_both) {
            if ((i < BACK_LEFT && ptr_to_vehicle->reversing == 0)
                    || (i >= BACK_LEFT && ptr_to_vehicle->reversing == 1)) {
                displacement.x *= power_one;
                displacement.y *= power_one;
                displacement.z *= power_one;
            } else {
                displacement.x *= power_two;
                displacement.y *= power_two;
                displacement.z *= power_two;
            }
        }

        mag_save[i] = magnitude;
        if (i >= BACK_LEFT || mag_save[i + 2] != 0.0f) {
            displacement.x -= unit_wheel_direction.x * ptr_to_vehicle->car_thrust;
            displacement.y -= unit_wheel_direction.y * ptr_to_vehicle->car_thrust;
            displacement.z -= unit_wheel_direction.z * ptr_to_vehicle->car_thrust;
        }

        if (ptr_to_vehicle->can_generate_skids) {
            mag_disp = NuFsqrt(displacement.x * displacement.x + displacement.y * displacement.y
                    + displacement.z * displacement.z);
            mag_disp *= -magnitude;

            draw_skid = 0;
            just_update_values = 0;

            if ((mag_disp < ptr_to_template->SKID_THRESHOLD || mag_disp > 25.0f || (back_didnt_skid && i < BACK_LEFT))
                    && ptr_to_vehicle->car_thrust_both == 0 && camera_clock > 140) {
                if (wheel->distance_travelled != 0.0f) {
                    draw_skid = 1;
                    wheel->distance_travelled = 0.0f;
                    if (ptr_to_vehicle == &vehicle[0]) {
                        Wreckless_Sound.Car.Manual_Upkeep.play_car_screech = 0;
                    } else {
                        if (ptr_to_vehicle->index == (Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech & 0xFFFF)) {
                            Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech = 0;
                        }
                        if (ptr_to_vehicle->index == (Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech & 0xFFFF)) {
                            Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech = 0;
                        }
                    }
                }
            } else {
                if (i >= BACK_LEFT) {
                    back_didnt_skid = 0;
                }
                if (ptr_to_template->SKID_THRESHOLD + 5.0f < mag_disp) {
                    if (ptr_to_vehicle == &vehicle[0]) {
                        Wreckless_Sound.Car.Manual_Upkeep.play_car_screech = ptr_to_vehicle->index
                                + (CAR_global_id << 16);
                        vehicle[0].global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                    } else if (Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech == 0) {
                        Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech = ptr_to_vehicle->index
                                + (CAR_global_id << 16);
                        ptr_to_vehicle->global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                    } else if (Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech) {
                        // BUG: always true after the test above, so that Car3 never screeches
                        int temp;

                        temp = SNDMAN_DetermineClosestVehicle(ptr_to_vehicle->index,
                                Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech & 0xFFFF);
                        Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech = temp + (CAR_global_id << 16);
                        ptr_to_vehicle->global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                    } else if (Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech == 0) {
                        Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech = ptr_to_vehicle->index
                                + (CAR_global_id << 16);
                        ptr_to_vehicle->global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                    } else if (Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech) {
                        int temp;

                        temp = SNDMAN_DetermineClosestVehicle(ptr_to_vehicle->index,
                                Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech & 0xFFFF);
                        Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech = temp + (CAR_global_id << 16);
                        ptr_to_vehicle->global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                    }
                }
                if (wheel->distance_travelled != 0.0f) {
                    wheel->distance_travelled += NuFabs(xx_dot_nn);
                    if (wheel->distance_travelled > 3.0f) {
                        draw_skid = 1;
                        wheel->distance_travelled = 0.001f;
                    }
                } else {
                    just_update_values = 1;
                    wheel->distance_travelled = 0.001f;
                }
            }

            if (draw_skid || just_update_values) {
                position_2.y = new;
                position.y = new;
                position.x += position.x - position_2.x;
                position.z += position.z - position_2.z;
            }
            if (draw_skid) {
                if (ptr_to_template->SKID_THRESHOLD + 5.0f < mag_disp) {
                    EFFECTS_tyresmoke(ptr_to_vehicle->index);
                    TYRES_Add_Skid_Track(&position, &position_2, &wheel->old_tyre_1_on_ground,
                            &wheel->old_tyre_2_on_ground, 0);
                } else if (ptr_to_vehicle == &vehicle[0]) {
                    TYRES_Add_Skid_Track(&position, &position_2, &wheel->old_tyre_1_on_ground,
                            &wheel->old_tyre_2_on_ground, 1);
                }
            }

            if (draw_skid || just_update_values) {
                wheel->old_tyre_1_on_ground = position;
                wheel->old_tyre_2_on_ground = position_2;
            }
        }

        force_vector.x += displacement.x * magnitude;
        force_vector.y += displacement.y * magnitude;
        force_vector.z += displacement.z * magnitude;

        ptr_to_vehicle->total_car_linear_force.x += force_vector.x;
        ptr_to_vehicle->total_car_linear_force.y += force_vector.y;
        ptr_to_vehicle->total_car_linear_force.z += force_vector.z;

        displacement.x = force_pos.x - (ptr_to_vehicle->pos.x + ptr_to_vehicle->move_com.x);
        displacement.y = force_pos.y - (ptr_to_vehicle->pos.y + ptr_to_vehicle->move_com.y);
        displacement.z = force_pos.z - (ptr_to_vehicle->pos.z + ptr_to_vehicle->move_com.z);
        local_torque.x = displacement.y * force_vector.z - displacement.z * force_vector.y;
        local_torque.y = -(displacement.x * force_vector.z) + displacement.z * force_vector.x;
        local_torque.z = displacement.x * force_vector.y - displacement.y * force_vector.x;
        ptr_to_vehicle->total_car_torque.x += local_torque.x;
        ptr_to_vehicle->total_car_torque.y += local_torque.y;
        ptr_to_vehicle->total_car_torque.z += local_torque.z;
    }

    ptr_to_vehicle->red_light = (ptr_to_vehicle->red_light * 4 + new_red) / 8;
    ptr_to_vehicle->gre_light = (ptr_to_vehicle->gre_light * 4 + new_gre) / 8;
    ptr_to_vehicle->blu_light = (ptr_to_vehicle->blu_light * 4 + new_blu) / 8;

    ptr_to_vehicle->brightness = (ptr_to_vehicle->red_light + ptr_to_vehicle->gre_light + ptr_to_vehicle->blu_light) / 3
            - 96;

    if (ptr_to_vehicle->brightness < 0) {
        ptr_to_vehicle->brightness = 0;
    }
}

float step_down_when_enviro_goes = 0.75f;
float anim_stage = 0.0f;
int which_char = 4;
float temp_10 = 4.0f;
float temp_11 = 1.3f;
float temp_12 = 2.0f;
float DBG_SPEED = 1.0f;
float DBG_SCALE = 1.0f;
float DBG2 = 1.0f;
NUVEC driver_scale = { 0.05f, 0.05f, 0.05f };

/*
================
CAR_Draw_Car

Draws a car with its barrels, driver, glows, lamps, shadow and wheels, in the light of the time of day.
Damaged and far cars have other models. The template DRIVER is the player on foot, who is drawn as a walking
figure instead.
================
*/
void CAR_Draw_Car(VEHICLE_TYPE *ptr_to_vehicle, NUVEC *Local_LightDirection)
{
    int i;
    NUMTX temp_mtx;
    NUMTX particle_mtx;
    NUVEC car_light;
    NUVEC temp_scale;
    NUVEC car_brake_light;
    WHEEL_TYPE *wheel;
    NUCOLOUR3 local_light_col;
    NUCOLOUR3 dummy_light_col = { 0.0f, 0.0f, 0.0f };
    NUCOLOUR3 dummy_brake_light_col = { 0.0f, 0.0f, 0.0f };
    NUVEC dummy_light_dir = { 0.0f, 0.0f, 0.0f };
    float adjuster_red;
    float adjuster_gre;
    float adjuster_blu;
    float temp;
    short layerlist[] = { 0 };
    NUMTX mtxarray[16];
    short brake_light_modifier = 1;
    NUVEC temp_light_direction;

    if (CAR_night_time == NIGHT_TIME && SS_game_state >= INGAME_START) {
        temp_light_direction.x = 0.0f;
        temp_light_direction.y = 10.0f;
        temp_light_direction.z = 0.0f;
    } else {
        temp_light_direction = *Local_LightDirection;
    }

    adjuster_red = ptr_to_vehicle->red_light;
    adjuster_gre = ptr_to_vehicle->gre_light;
    adjuster_blu = ptr_to_vehicle->blu_light;

    if (ptr_to_vehicle == &vehicle[0] && vehicle[0].lives < 6) {
        if (ptr_to_vehicle->speed <= 0.25f) {
            NUVEC pos;

            pos = ptr_to_vehicle->pos;
            pos.y += ptr_to_vehicle->ctemplate->bounding_box[1].y;
            HAZE_DrawHaze(&pos);
        }
    }

    if (ptr_to_vehicle->lives < 4 || ptr_to_vehicle->high_poly == 0 || ptr_to_vehicle->environment_mapping == 0) {
        adjuster_red *= step_down_when_enviro_goes;
        adjuster_gre *= step_down_when_enviro_goes;
        adjuster_blu *= step_down_when_enviro_goes;
    }

    if (ptr_to_vehicle->separate_wheels && ptr_to_vehicle->lives < 6) {
        EFFECTS_car_damage(ptr_to_vehicle->index);
    }

    local_light_col.r = car_params[CAR_DIRECTIONAL_LIGHT].value * adjuster_red;
    local_light_col.g = car_params[CAR_DIRECTIONAL_LIGHT].value * adjuster_gre;
    local_light_col.b = car_params[CAR_DIRECTIONAL_LIGHT].value * adjuster_blu;

    if (ptr_to_vehicle == &vehicle[0]) {
        car_light.x = car_params[CAR_AMBIENT_LIGHT].value * 0.8f * adjuster_red
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
        car_light.y = car_params[CAR_AMBIENT_LIGHT].value * 0.8f * adjuster_gre
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
        car_light.z = car_params[CAR_AMBIENT_LIGHT].value * 0.8f * adjuster_blu
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
    } else {
        car_light.x = car_params[CAR_AMBIENT_LIGHT].value * adjuster_red
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
        car_light.y = car_params[CAR_AMBIENT_LIGHT].value * adjuster_gre
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
        car_light.z = car_params[CAR_AMBIENT_LIGHT].value * adjuster_blu
                * ptr_to_vehicle->ctemplate->ambient_light_adjuster;
    }

    if (SS_game_state >= INGAME_START || SS_game_state == PAUSE_MENU) {
        switch (CAR_night_time) {
        case DAY_TIME:
            car_light.x *= 0.75f;
            car_light.y *= 0.75f;
            break;
        case NIGHT_TIME:
            car_light.x *= 0.5f;
            car_light.y *= 0.5f;
            car_light.z *= 0.6f;
            break;
        case TWILIGHT:
            car_light.x *= 0.85f;
            car_light.y *= 0.6f;
            car_light.z *= 0.45f;
            break;
        }
    } else {
        car_light.x *= 0.75f;
        car_light.y *= 0.75f;
    }

    if (ptr_to_vehicle->ctemplate->index == HELICOPTER) {
        car_light.x = 1.0f;
        car_light.y = 1.0f;
        car_light.z = 1.0f;
        local_light_col.r = 0.005f;
        local_light_col.g = 0.005f;
        local_light_col.b = 0.005f;
    }

    NuRndrSetAmbientLight(&car_light);
    NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir, &dummy_light_col,
            &dummy_light_dir, &dummy_light_col);

    if (ptr_to_vehicle->separate_wheels && ((SS_clock + ptr_to_vehicle->index) & 1)) {
        int i;

        for (i = 0; ptr_to_vehicle->ctemplate->number_of_exhausts > i; i++) {
            particle_mtx = numtx_identity;
            NuMtxPreTranslate(&particle_mtx, &ptr_to_vehicle->ctemplate->exhaust_pnt[i]);
            NuMtxMul(&particle_mtx, &particle_mtx, &ptr_to_vehicle->car_position_matrix);
            NuMtxTranslate(&particle_mtx, &ptr_to_vehicle->pos);
            ptr_to_vehicle->exhaust_pnt[i].x = particle_mtx._30;
            ptr_to_vehicle->exhaust_pnt[i].y = particle_mtx._31;
            ptr_to_vehicle->exhaust_pnt[i].z = particle_mtx._32;
        }

        if (ptr_to_vehicle->lives < 6) {
            particle_mtx = numtx_identity;
            NuMtxPreTranslate(&particle_mtx, &ptr_to_vehicle->ctemplate->engine_pnt[0]);
            NuMtxMul(&particle_mtx, &particle_mtx, &ptr_to_vehicle->car_position_matrix);
            NuMtxTranslate(&particle_mtx, &ptr_to_vehicle->pos);
            ptr_to_vehicle->engine_pnt[0].x = particle_mtx._30;
            ptr_to_vehicle->engine_pnt[0].y = particle_mtx._31;
            ptr_to_vehicle->engine_pnt[0].z = particle_mtx._32;

            particle_mtx = numtx_identity;
            NuMtxPreTranslate(&particle_mtx, &ptr_to_vehicle->ctemplate->engine_pnt[1]);
            NuMtxMul(&particle_mtx, &particle_mtx, &ptr_to_vehicle->car_position_matrix);
            NuMtxTranslate(&particle_mtx, &ptr_to_vehicle->pos);
            ptr_to_vehicle->engine_pnt[1].x = particle_mtx._30;
            ptr_to_vehicle->engine_pnt[1].y = particle_mtx._31;
            ptr_to_vehicle->engine_pnt[1].z = particle_mtx._32;
        }
    }

    if (ptr_to_vehicle->ctemplate == &car_template[DRIVER]) {
        if ((SS_game_state == INGAME_NORMAL || SS_game_state == INGAME_REPLAY) && ptr_to_vehicle == &vehicle[0]) {
            temp_mtx = numtx_identity;
            CAR_Set_Car_Euler_Rotation_From_Matrix(ptr_to_vehicle);
            NuMtxScale(&temp_mtx, &driver_scale);
            NuMtxRotateY(&temp_mtx, (int) (ptr_to_vehicle->rot.y + 0x8000));
            *(NUVEC *) &temp_mtx._30 = ptr_to_vehicle->pos;

            anim_stage = ptr_to_vehicle->wheel[BACK_RIGHT].rot.x;
            anim_stage -= anim_stage / pedest_animlist[2].numframes;

            while (anim_stage >= pedest_animlist[2].numframes) {
                anim_stage -= pedest_animlist[2].numframes;
            }
            while (anim_stage < 0.0f) {
                anim_stage += pedest_animlist[2].numframes;
            }
            NuHGobjEvalAnim2(pedest_gfxobj[which_char].nu_object, pedest_animlist[2].animptr, anim_stage, 0, NULL,
                    mtxarray);
            NuHGobjRndrMtx(pedest_gfxobj[which_char].nu_object, &temp_mtx, 1, layerlist, mtxarray);
        }
        return;
    }

    temp_mtx = ptr_to_vehicle->car_position_matrix;
    *(NUVEC *) &temp_mtx._30 = ptr_to_vehicle->pos;

    if (ptr_to_vehicle->ctemplate == &car_template[CONCRETE_BLOCK]) {
        temp_scale.x = 5.0f;
        temp_scale.y = 1.5f;
        temp_scale.z = 1.4f;
        NuMtxPreScale(&temp_mtx, &temp_scale);
    }

    for (i = 0; ptr_to_vehicle->number_of_barrels_remaining > i; i++) {
        NUMTX barrel_mtx;
        NUMTX barrel2_mtx;
        NUMTX barrel_orig_mtx;
        NUVEC temp_pos;
        NUVEC temp_pos2;
        NUVEC barrel_orig_pos;

        barrel_mtx = barrel2_mtx = barrel_orig_mtx = numtx_identity;
        temp_pos = ptr_to_vehicle->ctemplate->barrel_pos[i];
        temp_pos2 = ptr_to_vehicle->ctemplate->barrel_pos[i];

        barrel_orig_pos = ptr_to_vehicle->ctemplate->barrel_pos[i];

        temp_pos.x -= 5.0f;
        temp_pos2.x += 5.0f;
        NuMtxPreTranslate(&barrel_mtx, &temp_pos);
        NuMtxPreTranslate(&barrel2_mtx, &temp_pos2);

        NuMtxPreTranslate(&barrel_orig_mtx, &barrel_orig_pos);

        NuMtxMul(&barrel_mtx, &barrel_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxMul(&barrel2_mtx, &barrel2_mtx, &ptr_to_vehicle->car_position_matrix);

        NuMtxMul(&barrel_orig_mtx, &barrel_orig_mtx, &ptr_to_vehicle->car_position_matrix);

        NuMtxTranslate(&barrel_mtx, &ptr_to_vehicle->pos);
        NuMtxTranslate(&barrel2_mtx, &ptr_to_vehicle->pos);

        NuMtxTranslate(&barrel_orig_mtx, &ptr_to_vehicle->pos);

        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->barrel_object, &barrel_mtx);
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->barrel_object, &barrel2_mtx);
        ptr_to_vehicle->actual_barrel_pos.x = barrel_orig_mtx._30;
        ptr_to_vehicle->actual_barrel_pos.y = barrel_orig_mtx._31;
        ptr_to_vehicle->actual_barrel_pos.z = barrel_orig_mtx._32;
    }

    if (SS_game_state >= INGAME_NORMAL
            && (ptr_to_vehicle == &vehicle[0] || (ptr_to_vehicle == &vehicle[1] && player_count >= 2))) {
        DRIVER_Draw(ptr_to_vehicle, &temp_mtx);
        for (i = 0; i < ptr_to_vehicle->ctemplate->number_of_extra_specials; i++) {
            if (i != ptr_to_vehicle->ctemplate->engine_flicker
                    && ptr_to_vehicle->ctemplate->off_at_damage_state[i] > ptr_to_vehicle->major_damage_state) {
                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->extra_poly_special[i], &temp_mtx);
            }
        }

        if (ptr_to_vehicle->environment_mapping && ptr_to_vehicle->ctemplate->enviroment_map_special) {
            if (ptr_to_vehicle->ctemplate->index < VAULT_SAFE
                    || (ptr_to_vehicle->ctemplate->index >= Y_MINI
                    && ptr_to_vehicle->ctemplate->index < Y_VAULT_SAFE)) {
                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->enviroment_map_special, &temp_mtx);
            } else if (ptr_to_vehicle->lives >= 4
                    && ((ptr_to_vehicle->ctemplate->index >= VAULT_SAFE
                    && ptr_to_vehicle->ctemplate->index < Y_DRIVER)
                    || ptr_to_vehicle->ctemplate->index >= Y_MINI)) {
                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->enviroment_map_special, &temp_mtx);
            }
        }
    }

    // here car_speed is the global, the speed of the first player's car; in the block it is this car's
    if (ptr_to_vehicle->ctemplate->draw_glows && car_speed * 55.55f > 20.0f) {
        int mod;
        int rot1 = 0;
        int rot2 = 0;
        float car_speed;

        car_speed = NuFsqrt(ptr_to_vehicle->linear_velocity.x * ptr_to_vehicle->linear_velocity.x
                + ptr_to_vehicle->linear_velocity.z * ptr_to_vehicle->linear_velocity.z);

        if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
            mod = car_speed * 55.55f / 28.0f;
            if (mod <= 0) {
                mod = 1;
            }
            rot1 = ptr_to_vehicle->rot1 - mod;
            rot2 = ptr_to_vehicle->rot2 + mod;
            if (rot1 > 360) {
                rot1 -= 360;
            }
            if (rot2 > 360) {
                rot2 -= 360;
            }
            if (rot1 < 0) {
                rot1 += 360;
            }
            if (rot2 < 0) {
                rot2 += 360;
            }

            ptr_to_vehicle->rot1 = rot1;
            ptr_to_vehicle->rot2 = rot2;
        }

        for (i = 0; ptr_to_vehicle->ctemplate->number_of_glows > i; i++) {
            NUVEC scale;
            float difference;
            float scale_mod;
            NUVEC rgb;
            NUVEC difference_rgb;
            NUMTX glow_mtx;
            NUCOLOUR3 ZERO_VECTOR = { 0.0f, 0.0f, 0.0f };

            glow_mtx = numtx_identity;

            difference = ptr_to_vehicle->ctemplate->glow_max_scale - ptr_to_vehicle->ctemplate->glow_min_scale;
            scale_mod = car_speed * 55.55f / 139.0f < 1.0f ? difference * (car_speed * 55.55f / 139.0f) : difference;

            scale.x = scale.y = scale.z = ptr_to_vehicle->ctemplate->glow_min_scale + scale_mod;

            if (ptr_to_vehicle->ctemplate->engine_flicker) {
                float temp;

                temp = SS_clock % 100;
                if (temp > 50.0f) {
                    scale.x += (temp - 50.0f) / 100.0f;
                    scale.y += (temp - 50.0f) / 100.0f;
                    scale.z += (temp - 50.0f) / 100.0f;
                } else {
                    scale.x += (50.0f - temp) / 100.0f;
                    scale.y += (50.0f - temp) / 100.0f;
                    scale.z += (50.0f - temp) / 100.0f;
                }
            }

            NuMtxPreScale(&glow_mtx, &scale);
            if (i >= 2) {
                NuMtxPreRotateZ(&glow_mtx, (int) (rot1 * (0x10000 / 360.0f)));
            } else {
                NuMtxPreRotateZ(&glow_mtx, (int) (rot2 * (0x10000 / 360.0f)));
            }
            NuMtxTranslate(&glow_mtx, &ptr_to_vehicle->ctemplate->glow_pos[i]);
            NuMtxMul(&glow_mtx, &glow_mtx, &ptr_to_vehicle->car_position_matrix);
            NuMtxTranslate(&glow_mtx, &ptr_to_vehicle->pos);

            if (car_speed * 55.55f <= 40.0f) {
                difference_rgb.x = ptr_to_vehicle->ctemplate->glow_rgb[0].x;
                difference_rgb.y = ptr_to_vehicle->ctemplate->glow_rgb[0].y;
                difference_rgb.z = ptr_to_vehicle->ctemplate->glow_rgb[0].z;
                rgb.x = car_speed * 55.55f / 40.0f < 1.0f ? difference_rgb.x * (car_speed * 55.55f / 40.0f)
                        : difference_rgb.x;
                rgb.y = car_speed * 55.55f / 40.0f < 1.0f ? difference_rgb.y * (car_speed * 55.55f / 40.0f)
                        : difference_rgb.y;
                rgb.z = car_speed * 55.55f / 40.0f < 1.0f ? difference_rgb.z * (car_speed * 55.55f / 40.0f)
                        : difference_rgb.z;
            } else if (car_speed * 55.55f <= 100.0f && car_speed * 55.55f >= 40.0f) {
                difference_rgb.x = ptr_to_vehicle->ctemplate->glow_rgb[1].x
                        - ptr_to_vehicle->ctemplate->glow_rgb[0].x;
                difference_rgb.y = ptr_to_vehicle->ctemplate->glow_rgb[1].y
                        - ptr_to_vehicle->ctemplate->glow_rgb[0].y;
                difference_rgb.z = ptr_to_vehicle->ctemplate->glow_rgb[1].z
                        - ptr_to_vehicle->ctemplate->glow_rgb[0].z;
                rgb.x = (car_speed * 55.55f - 40.0f) / 60.0f < 1.0f
                        ? difference_rgb.x * ((car_speed * 55.55f - 40.0f) / 60.0f) : difference_rgb.x;
                rgb.y = (car_speed * 55.55f - 40.0f) / 60.0f < 1.0f
                        ? difference_rgb.y * ((car_speed * 55.55f - 40.0f) / 60.0f) : difference_rgb.y;
                rgb.z = (car_speed * 55.55f - 40.0f) / 60.0f < 1.0f
                        ? difference_rgb.z * ((car_speed * 55.55f - 40.0f) / 60.0f) : difference_rgb.z;
                rgb.x += ptr_to_vehicle->ctemplate->glow_rgb[0].x;
                rgb.y += ptr_to_vehicle->ctemplate->glow_rgb[0].y;
                rgb.z += ptr_to_vehicle->ctemplate->glow_rgb[0].z;
            } else {
                difference_rgb.x = ptr_to_vehicle->ctemplate->glow_rgb[2].x
                        - ptr_to_vehicle->ctemplate->glow_rgb[1].x;
                difference_rgb.y = ptr_to_vehicle->ctemplate->glow_rgb[2].y
                        - ptr_to_vehicle->ctemplate->glow_rgb[1].y;
                difference_rgb.z = ptr_to_vehicle->ctemplate->glow_rgb[2].z
                        - ptr_to_vehicle->ctemplate->glow_rgb[1].z;
                rgb.x = (car_speed * 55.55f - 100.0f) / 70.0f < 1.0f
                        ? difference_rgb.x * ((car_speed * 55.55f - 100.0f) / 70.0f) : difference_rgb.x;
                rgb.y = (car_speed * 55.55f - 100.0f) / 70.0f < 1.0f
                        ? difference_rgb.y * ((car_speed * 55.55f - 100.0f) / 70.0f) : difference_rgb.y;
                rgb.z = (car_speed * 55.55f - 100.0f) / 70.0f < 1.0f
                        ? difference_rgb.z * ((car_speed * 55.55f - 100.0f) / 70.0f) : difference_rgb.z;
                rgb.x += ptr_to_vehicle->ctemplate->glow_rgb[1].x;
                rgb.y += ptr_to_vehicle->ctemplate->glow_rgb[1].y;
                rgb.z += ptr_to_vehicle->ctemplate->glow_rgb[1].z;
            }

            NuRndrSetAmbientLight(&rgb);
            NuRndrSetDirectionalLights(&temp_light_direction, &ZERO_VECTOR, &dummy_light_dir, &ZERO_VECTOR,
                    &dummy_light_dir, &ZERO_VECTOR);

            if (ptr_to_vehicle->reversing == 0) {
                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->glow_object, &glow_mtx);
            }
            NuRndrSetAmbientLight(&car_light);
            NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir, &dummy_light_col,
                    &dummy_light_dir, &dummy_light_col);
        }

        if (ptr_to_vehicle->reversing == 0) {
            for (i = 0; ptr_to_vehicle->ctemplate->number_of_cone_objects > i; i++) {
                NUMTX cone_mtx;
                NUVEC rgb;
                NUCOLOUR3 ZERO_VECTOR = { 0.0f, 0.0f, 0.0f };
                NUVEC scale;

                cone_mtx = numtx_identity;
                scale.x = scale.y = scale.z = ptr_to_vehicle->cone_scale;
                scale.z *= 1.25;

                ptr_to_vehicle->cone_scale = car_speed * 55.55f / 140.0f;
                if (ptr_to_vehicle->cone_scale < ptr_to_vehicle->old_cone_scale) {
                    float difference;

                    difference = ptr_to_vehicle->old_cone_scale - ptr_to_vehicle->cone_scale;
                    difference /= 2.0f;
                    ptr_to_vehicle->cone_scale += difference;
                    ptr_to_vehicle->old_cone_scale = ptr_to_vehicle->cone_scale;
                } else {
                    ptr_to_vehicle->old_cone_scale = ptr_to_vehicle->cone_scale;
                }
                NuMtxPreScale(&cone_mtx, &scale);
                NuMtxTranslate(&cone_mtx, &ptr_to_vehicle->ctemplate->cone_pos[i]);
                NuMtxMul(&cone_mtx, &cone_mtx, &ptr_to_vehicle->car_position_matrix);
                NuMtxTranslate(&cone_mtx, &ptr_to_vehicle->pos);
                rgb.x = rgb.y = rgb.z = 2.0f;
                NuRndrSetAmbientLight(&rgb);
                NuRndrSetDirectionalLights(&temp_light_direction, &ZERO_VECTOR, &dummy_light_dir, &ZERO_VECTOR,
                        &dummy_light_dir, &ZERO_VECTOR);

                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->cone_object, &cone_mtx);
                NuRndrSetAmbientLight(&car_light);
                NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir, &dummy_light_col,
                        &dummy_light_dir, &dummy_light_col);
            }
        }
    }

    // in mission A10, against Tiger Takagi, vehicle 2 always has its best model, however damaged it is
    if (SNDMAN_Mission_Level == 9 && ptr_to_vehicle == &vehicle[2]) {
        ptr_to_vehicle->high_poly = 1;
    }

    if (ptr_to_vehicle->lives < 3 && (SNDMAN_Mission_Level != 9 || ptr_to_vehicle != &vehicle[2])) {
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->damaged_poly_special, &temp_mtx);
    } else if (ptr_to_vehicle->high_poly) {
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->high_poly_special, &temp_mtx);
        if (ptr_to_vehicle != &vehicle[0] && ptr_to_vehicle != &vehicle[1]) {
            if (ptr_to_vehicle->ctemplate->draw_for_ai_only && SS_game_state != FE_CAR_MENU) {
                NuSpecialDrawAt(ptr_to_vehicle->ctemplate->draw_for_ai_only, &temp_mtx);
            }
            for (i = 0; i < ptr_to_vehicle->ctemplate->number_of_extra_specials; i++) {
                if (i != ptr_to_vehicle->ctemplate->engine_flicker
                        && ptr_to_vehicle->ctemplate->off_at_damage_state[i] > ptr_to_vehicle->major_damage_state) {
                    NuSpecialDrawAt(ptr_to_vehicle->ctemplate->extra_poly_special[i], &temp_mtx);
                }
            }
            if (ptr_to_vehicle->environment_mapping && ptr_to_vehicle->ctemplate->enviroment_map_special) {
                if (ptr_to_vehicle->ctemplate->index < VAULT_SAFE
                        || (ptr_to_vehicle->ctemplate->index >= Y_MINI
                        && ptr_to_vehicle->ctemplate->index < Y_VAULT_SAFE)) {
                    NuSpecialDrawAt(ptr_to_vehicle->ctemplate->enviroment_map_special, &temp_mtx);
                } else if (ptr_to_vehicle->lives >= 4
                        && ((ptr_to_vehicle->ctemplate->index >= VAULT_SAFE
                        && ptr_to_vehicle->ctemplate->index < Y_DRIVER)
                        || ptr_to_vehicle->ctemplate->index >= Y_MINI)) {
                    NuSpecialDrawAt(ptr_to_vehicle->ctemplate->enviroment_map_special, &temp_mtx);
                }
            }
        }
    } else {
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->low_poly_special, &temp_mtx);
    }

    if (ptr_to_vehicle->ctemplate->head_light && CAR_night_time
            && (SS_game_state >= INGAME_START || SS_game_state == PAUSE_MENU)) {
        NUVEC head_light_colour = { 1.0f, 1.0f, 1.0f };
        NUVEC rear_light_colour = { -0.5f, -0.5f, -0.5f };
        NUCOLOUR3 col_for_lights;

        col_for_lights = local_light_col;

        if (ptr_to_vehicle->major_damage_state <= 0) {
            NuRndrSetAmbientLight(&head_light_colour);
            NuRndrSetDirectionalLights(&dummy_light_dir, &dummy_brake_light_col, &dummy_light_dir,
                    &dummy_brake_light_col, &dummy_light_dir, &dummy_brake_light_col);

            NuSpecialDrawAt(ptr_to_vehicle->ctemplate->head_light, &temp_mtx);
        }

        col_for_lights.r = col_for_lights.g = col_for_lights.b = 0.0f;
        NuRndrSetAmbientLight(&rear_light_colour);

        NuRndrSetDirectionalLights(&dummy_light_dir, &col_for_lights, &dummy_light_dir, &dummy_light_col,
                &dummy_light_dir, &dummy_light_col);

        if (ptr_to_vehicle->ctemplate->index != GREY_FORD_BUGGY || ptr_to_vehicle->major_damage_state <= 0) {
            NuSpecialDrawAt(ptr_to_vehicle->ctemplate->brake_light, &temp_mtx);
        }

        NuRndrSetAmbientLight(&car_light);
        NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir, &dummy_light_col,
                &dummy_light_dir, &dummy_light_col);
    }

    if (ptr_to_vehicle->ctemplate->brake_light && SS_game_state >= INGAME_START
            && (ptr_to_vehicle->ctemplate->index != GREY_FORD_BUGGY || ptr_to_vehicle->major_damage_state <= 0)) {
        if (ptr_to_vehicle->car_thrust < 0.0f && game_status == GAMESTATUS_RUNNING && paused == 0) {
            ptr_to_vehicle->brake_light_count = ptr_to_vehicle->brake_light_count < 7
                    ? ptr_to_vehicle->brake_light_count + 1 : ptr_to_vehicle->brake_light_count;
        }
        if (ptr_to_vehicle->brake_light_count) {
            if (ptr_to_vehicle->car_thrust >= 0.0f && game_status == GAMESTATUS_RUNNING && paused == 0) {
                ptr_to_vehicle->brake_light_count--;
            }
            if (ptr_to_vehicle->brake_light_count < 2) {
                brake_light_modifier = 300;
            }
            if (ptr_to_vehicle->brake_light_count >= 2 && ptr_to_vehicle->brake_light_count < 6) {
                brake_light_modifier = 150;
            }
            if (ptr_to_vehicle->brake_light_count >= 6) {
                brake_light_modifier = 1;
            }
            car_brake_light.x = car_light.x / brake_light_modifier;
            car_brake_light.y = car_light.y / brake_light_modifier;
            car_brake_light.z = car_light.z / brake_light_modifier;
            if (CAR_night_time) {
                car_brake_light.x *= 2.0f;
                car_brake_light.y *= 2.0f;
                car_brake_light.z *= 2.0f;
            }
            dummy_brake_light_col.r = dummy_light_col.r / brake_light_modifier;
            dummy_brake_light_col.g = dummy_light_col.g / brake_light_modifier;
            dummy_brake_light_col.b = dummy_light_col.b / brake_light_modifier;
            NuRndrSetAmbientLight(&car_brake_light);
            NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir,
                    &dummy_brake_light_col, &dummy_light_dir, &dummy_brake_light_col);

            NuSpecialDrawAt(ptr_to_vehicle->ctemplate->brake_light, &temp_mtx);
            NuRndrSetAmbientLight(&car_light);
            NuRndrSetDirectionalLights(&temp_light_direction, &local_light_col, &dummy_light_dir, &dummy_light_col,
                    &dummy_light_dir, &dummy_light_col);
        }
    }

    if (ptr_to_vehicle->ctemplate->rotating_object) {
        float angle;
        NUMTX rotate_mtx;

        angle = (int) (SS_clock % 360 * (0x10000 / 360.0f)) * ptr_to_vehicle->ctemplate->rotating_speed;
        rotate_mtx = numtx_identity;
        NuMtxPreRotateY(&rotate_mtx, (int) angle);
        NuMtxTranslate(&rotate_mtx, &ptr_to_vehicle->ctemplate->rotating_pos);
        NuMtxMul(&rotate_mtx, &rotate_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxTranslate(&rotate_mtx, &ptr_to_vehicle->pos);
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->rotating_object, &rotate_mtx);
    }

    if (ptr_to_vehicle->shadow && ptr_to_vehicle->ctemplate->has_shadow
            && ptr_to_vehicle->pos.y - vehicle[0].pos.y <= 15.0f && ptr_to_vehicle->separate_wheels) {
        NUVEC light_direction;

        light_direction = DebugLightDirection;
        if (CAR_night_time == NIGHT_TIME) {
            light_direction.x = 0.0f;
            light_direction.y = 10.0f;
            light_direction.z = 0.0f;
        }
        MiniShadow.mtx = temp_mtx;
        for (i = 0; i < 8; i++) {
            MiniShadow.pnt[i] = ptr_to_vehicle->ctemplate->bounding_box[i];
        }
        if (ptr_to_vehicle != &vehicle[0]
                || (ptr_to_vehicle == &vehicle[0] && replay_camera_view != REPLAY_FRONT_WHEEL_CAM_RIGHT
                && replay_camera_view != REPLAY_FRONT_WHEEL_CAM_LEFT)) {
            SHADOW_Draw(&MiniShadow, &light_direction, (int) (ptr_to_vehicle->brightness * shadow_lower));
        }
    }

    if (ptr_to_vehicle->separate_wheels && ptr_to_vehicle->ctemplate->high_poly_wheel_special) {
        for (i = 0; i < NUMBER_OF_WHEELS; i++) {
            wheel = &ptr_to_vehicle->wheel[i];
            temp_mtx = numtx_identity;

            temp = ptr_to_vehicle->ctemplate->suspension_bend;

            NuMtxRotateX(&temp_mtx, (int) wheel->rot.x);
            if (temp != 0.0f) {
                NuMtxRotateZ(&temp_mtx, (int) ((1.0f - wheel->old_travel) * temp));
            }
            if (i == FRONT_RIGHT || i == BACK_RIGHT) {
                NuMtxRotateY(&temp_mtx, (int) (wheel->rot.y + 0x8000));
            } else {
                NuMtxRotateY(&temp_mtx, (int) wheel->rot.y);
            }
            NuMtxTranslate(&temp_mtx, &wheel->pos);
            NuMtxMul(&temp_mtx, &temp_mtx, &ptr_to_vehicle->car_position_matrix);
            NuMtxTranslate(&temp_mtx, &ptr_to_vehicle->pos);
            NuSpecialDrawAt(ptr_to_vehicle->ctemplate->high_poly_wheel_special, &temp_mtx);
        }

        return;
    }

    if (ptr_to_vehicle->ctemplate->low_poly_wheels_special) {
        NuSpecialDrawAt(ptr_to_vehicle->ctemplate->low_poly_wheels_special, &temp_mtx);
    }
}

/*
================
CAR_Swap_Car_Details

Exchanges two cars in vehicle[]. Environment mapping, owner, shadow, grade of physics, high_poly and the place
in the sorted list stay with the slot, so that they aren't exchanged. index isn't among them: it moves along with
the car and then names the slot that the car came from.
================
*/
void CAR_Swap_Car_Details(VEHICLE_TYPE *car1, VEHICLE_TYPE *car2)
{
    temp_car.environment_mapping = car1->environment_mapping;
    car1->environment_mapping = car2->environment_mapping;
    car2->environment_mapping = temp_car.environment_mapping;

    temp_car.owner_type = car1->owner_type;
    car1->owner_type = car2->owner_type;
    car2->owner_type = temp_car.owner_type;

    temp_car.shadow = car1->shadow;
    car1->shadow = car2->shadow;
    car2->shadow = temp_car.shadow;

    temp_car.grade_of_physics = car1->grade_of_physics;
    car1->grade_of_physics = car2->grade_of_physics;
    car2->grade_of_physics = temp_car.grade_of_physics;

    temp_car.high_poly = car1->high_poly;
    car1->high_poly = car2->high_poly;
    car2->high_poly = temp_car.high_poly;

    temp_car.sortpos = car1->sortpos;
    car1->sortpos = car2->sortpos;
    car2->sortpos = temp_car.sortpos;

    temp_car = *car1;
    *car1 = *car2;
    *car2 = temp_car;

    VEH_update_box_links(car1 - vehicle, 12);
    VEH_update_box_links(car2 - vehicle, 12);
}

/*
================
CAR_Generate_Collisions_Forces_Between_Two_Cars

Tests the collision spheres of two cars against each other and records the forces that push them apart, the
strength of the hit and the other car's index + 1. When car1 is the player on foot and triangle is pressed, the
player takes the car that was touched. It has to stand almost still, and its owner_type mustn't be 2; any other car
is braked.
================
*/
void CAR_Generate_Collisions_Forces_Between_Two_Cars(VEHICLE_TYPE *car1, VEHICLE_TYPE *car2)
{
    NUVEC diff;
    float dist;
    NUVEC force;
    float temp;
    int i1;
    int i2;
    int i;
    int j;
    FORCE_TYPE *ptr_to_force_1;
    FORCE_TYPE *ptr_to_force_2;
    float total_radius;
    CAR_TEMPLATE_TYPE *t1;
    CAR_TEMPLATE_TYPE *t2;
    CAR_TEMPLATE_TYPE *t_ptr;
    VEHICLE_TYPE *car_ptr;
    float proportion_of_force_to_car_1;
    float proportion_of_force_to_car_2;
    NUVEC position;
    int number_of_collisions;
    float reduction;

    t1 = car1->ctemplate;
    t2 = car2->ctemplate;

    if (paused) {
        return;
    }

    total_radius = t1->radius_of_bounding_collision_box + t2->radius_of_bounding_collision_box;
    temp = NuFabs(car1->pos.x - car2->pos.x);
    if (temp > total_radius) {
        return;
    }
    temp = NuFabs(car1->pos.z - car2->pos.z);
    if (temp > total_radius) {
        return;
    }
    temp = NuFabs(car1->pos.y - car2->pos.y);
    if (temp > total_radius) {
        return;
    }

    for (j = 0; j < 2; j++) {
        if (j == 0) {
            car_ptr = car1;
        } else {
            car_ptr = car2;
        }
        if (car_ptr->generated_collision_points == 0) {
            t_ptr = car_ptr->ctemplate;
            for (i = 0; i < t_ptr->number_of_collision_spheres; i++) {
                NuVecMtxTransform(&position, &t_ptr->centre_of_collision_sphere[i], &car_ptr->car_position_matrix);
                position.x += car_ptr->pos.x;
                position.y += car_ptr->pos.y;
                position.z += car_ptr->pos.z;
                car_ptr->col_force[i].origin_pos = position;
                car_ptr->col_force[i].force_vector.x = 0.0f;
                car_ptr->col_force[i].force_vector.y = 0.0f;
                car_ptr->col_force[i].force_vector.z = 0.0f;
            }
            car_ptr->generated_collision_points = 1;
        }
    }

    if (cheats[CHEAT_NO_COLLISION_WITH_CARS].activated == 1) {
        return;
    }

    // has no effect, because both branches below set the value again. It leaves no instruction in this release; July's
    // build has the code for it
    if (t1 == &car_template[DRIVER]) {
        proportion_of_force_to_car_1 = 2.0f;
    }
    if (car1 == &vehicle[0] || car2 == &vehicle[0]) {
        proportion_of_force_to_car_1 = car1->shunt_ability_with_player - car2->shunt_ability_with_player + 1.0f;
        proportion_of_force_to_car_2 = 2.0f - proportion_of_force_to_car_1;
    } else {
        proportion_of_force_to_car_1 = car1->shunt_ability - car2->shunt_ability + 1.0f;
        proportion_of_force_to_car_2 = 2.0f - proportion_of_force_to_car_1;
    }

    number_of_collisions = 0;

    ptr_to_force_1 = car1->col_force;
    for (i1 = 0; i1 < t1->number_of_collision_spheres; i1++) {
        ptr_to_force_2 = car2->col_force;
        for (i2 = 0; i2 < t2->number_of_collision_spheres; i2++) {
            diff.x = ptr_to_force_1->origin_pos.x - ptr_to_force_2->origin_pos.x;
            diff.y = ptr_to_force_1->origin_pos.y - ptr_to_force_2->origin_pos.y;
            diff.z = ptr_to_force_1->origin_pos.z - ptr_to_force_2->origin_pos.z;

            dist = NuFsqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

            total_radius = t1->radius_of_collision_sphere[i1] + t2->radius_of_collision_sphere[i2];

            if (dist < total_radius) {
                temp = (total_radius - dist) * car_params[CAR_CAR_BOUNCE].value;

                force.x = temp * diff.x;
                force.y = temp * diff.y;
                force.z = temp * diff.z;

                ptr_to_force_1->force_vector.x += force.x * proportion_of_force_to_car_1;
                ptr_to_force_1->force_vector.y += force.y * proportion_of_force_to_car_1;
                ptr_to_force_1->force_vector.z += force.z * proportion_of_force_to_car_1;

                ptr_to_force_2->force_vector.x -= force.x * proportion_of_force_to_car_2;
                ptr_to_force_2->force_vector.y -= force.y * proportion_of_force_to_car_2;
                ptr_to_force_2->force_vector.z -= force.z * proportion_of_force_to_car_2;

                if (car1->have_we_collided == 0) {
                    car1->have_we_collided = car2 - vehicle + 1;
                }
                if (car2->have_we_collided == 0) {
                    car2->have_we_collided = car1 - vehicle + 1;
                }
                car1->hit_strength = car1->hit_strength > total_radius - dist ? car1->hit_strength
                        : total_radius - dist;
                car2->hit_strength = car2->hit_strength > total_radius - dist ? car2->hit_strength
                        : total_radius - dist;

                if (car1->didnt_col > 3 && car2->didnt_col > 3) {
                    car2->didnt_col = 0;
                }

                EFFECTS_car2car_sparks(car1->index, car1->have_we_collided - 1);

                number_of_collisions++;
            }
            ptr_to_force_2++;
        }
        ptr_to_force_1++;
    }

    if (number_of_collisions) {
        car1->all_damage++;
        car2->all_damage++;
        car1->col_this_frame = 1;
        car2->col_this_frame = 1;

        if (car1 == &vehicle[0] && car1->ctemplate != &car_template[DRIVER]) {
            car2->damaged++;
        }

        if (car1->owner_type & car2->collision_bits) {
            car2->collision_damage = car2->hit_strength > car2->collision_damage ? car2->hit_strength
                    : car2->collision_damage;
        }
        if (car2->owner_type & car1->collision_bits) {
            car1->collision_damage = car1->hit_strength > car1->collision_damage ? car1->hit_strength
                    : car1->collision_damage;
        }

        reduction = 1.0f / number_of_collisions;

        ptr_to_force_1 = car1->col_force;
        for (i1 = 0; i1 < t1->number_of_collision_spheres; i1++) {
            ptr_to_force_1->force_vector.x *= reduction;
            ptr_to_force_1->force_vector.y *= reduction;
            ptr_to_force_1->force_vector.z *= reduction;
            ptr_to_force_1++;
        }

        ptr_to_force_2 = car2->col_force;
        for (i2 = 0; i2 < t2->number_of_collision_spheres; i2++) {
            ptr_to_force_2->force_vector.x *= reduction;
            ptr_to_force_2->force_vector.y *= reduction;
            ptr_to_force_2->force_vector.z *= reduction;
            ptr_to_force_2++;
        }

        if (car1 == &vehicle[0] && t1 == &car_template[DRIVER] && pad0->r_algpad_u > 24 && get_out_timer == 0) {
            if (car2->speed < 0.5 && car2->owner_type != 2) {
                VEH_destroy_box_link(car1 - vehicle);
                VEH_destroy_box_link(car2 - vehicle);
                CAR_Swap_Car_Details(car1, car2);
                VEH_remove_from_sort(car1 - vehicle);
                VEH_remove_from_sort(car2 - vehicle);

                // the car that the player had left, vehicle 1, takes the place of the new one
                VEH_destroy_box_link(1);
                VEH_destroy_box_link(car2 - vehicle);
                CAR_Swap_Car_Details(car2, &vehicle[1]);
                VEH_add_to_sort(car2 - vehicle, 1000.0f);
                car1->handbrake = 0.0f;
                car2->handbrake = 0.0f;
                get_out_timer = 120;
            } else {
                car2->handbrake = 1.0f;
            }
        }
    }

    car1->col_last_frame = car1->col_this_frame;
    car2->col_last_frame = car2->col_this_frame;
}

/*
================
CAR_Does_Proposed_New_Car_Intersect_Existing_Car

Returns 1 when a car of the given template at the given place and angle would touch an existing car, and 0
otherwise.
================
*/
int CAR_Does_Proposed_New_Car_Intersect_Existing_Car(VEHICLE_TYPE *existing_car1, int car2_vehicle_template,
        NUVEC *car2_initial_pos, float car2_initial_angle)
{
    NUVEC diff;
    float dist;
    float temp;
    int i1;
    int i2;
    int i;
    NUVEC *ptr_to_pos_1;
    NUVEC *ptr_to_pos_2;
    float total_radius;
    CAR_TEMPLATE_TYPE *t1;
    CAR_TEMPLATE_TYPE *t2;
    NUVEC position;
    NUVEC car1_col_pos[8];
    NUVEC car2_col_pos[8];
    NUMTX car2_position_matrix;

    t1 = existing_car1->ctemplate;
    t2 = &car_template[car2_vehicle_template];

    total_radius = t1->radius_of_bounding_collision_box + t2->radius_of_bounding_collision_box;
    temp = NuFabs(existing_car1->pos.x - car2_initial_pos->x);
    if (temp > total_radius) {
        return 0;
    }
    temp = NuFabs(existing_car1->pos.z - car2_initial_pos->z);
    if (temp > total_radius) {
        return 0;
    }
    temp = NuFabs(existing_car1->pos.y - car2_initial_pos->y);
    if (temp > total_radius) {
        return 0;
    }

    for (i = 0; i < t1->number_of_collision_spheres; i++) {
        NuVecMtxTransform(&position, &t1->centre_of_collision_sphere[i], &existing_car1->car_position_matrix);
        position.x += existing_car1->pos.x;
        position.y += existing_car1->pos.y;
        position.z += existing_car1->pos.z;
        car1_col_pos[i] = position;
    }

    car2_position_matrix = numtx_identity;
    NuMtxRotateY(&car2_position_matrix, (int) car2_initial_angle);

    for (i = 0; i < t2->number_of_collision_spheres; i++) {
        NuVecMtxTransform(&position, &t2->centre_of_collision_sphere[i], &car2_position_matrix);
        position.x += car2_initial_pos->x;
        position.y += car2_initial_pos->y;
        position.z += car2_initial_pos->z;
        car2_col_pos[i] = position;
    }

    ptr_to_pos_1 = car1_col_pos;
    for (i1 = 0; i1 < t1->number_of_collision_spheres; i1++) {
        ptr_to_pos_2 = car2_col_pos;
        for (i2 = 0; i2 < t2->number_of_collision_spheres; i2++) {
            diff.x = ptr_to_pos_1->x - ptr_to_pos_2->x;
            diff.y = ptr_to_pos_1->y - ptr_to_pos_2->y;
            diff.z = ptr_to_pos_1->z - ptr_to_pos_2->z;

            dist = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;

            total_radius = t1->radius_of_collision_sphere[i1] + t2->radius_of_collision_sphere[i2];
            total_radius *= total_radius;

            if (dist < total_radius) {
                return 1;
            }
            ptr_to_pos_2++;
        }
        ptr_to_pos_1++;
    }

    return 0;
}

float prop = 0.5f;
float prop_b = 1.0f;
float repl_grav = -3.0f;

/*
================
CAR_From_Forces_Move_and_Collide_Car

Moves and turns a car by the force and torque worked out for it, including those of a collision. In the frames
that its grade_of_physics leaves out, it only gets a simple move. Every 16th frame the axes of its matrix are
given length 1 again; when one was far off, rolling becomes 150, and a car that doesn't stand upright then is
soon set up again.
================
*/
void CAR_From_Forces_Move_and_Collide_Car(VEHICLE_TYPE *ptr_to_vehicle)
{
    NUVEC total_linear_force;
    NUVEC linear_acceleration;
    int i;
    NUVEC total_torque;
    NUVEC local_torque;
    NUVEC rotational_acceleration;
    NUVEC displacement;
    float inv_normal;
    int loop;
    CAR_TEMPLATE_TYPE *ptr_to_template = ptr_to_vehicle->ctemplate;
    int doing_simple_move;
    NUVEC collision_linear_force;
    float DAMPING;
    float ONE_MINUS_DAMPING;
    int temp_total;

    if (paused) {
        return;
    }

    if ((SS_clock + ptr_to_vehicle->index) % ptr_to_vehicle->grade_of_physics != 0) {
        doing_simple_move = 1;
    } else {
        doing_simple_move = 0;
    }

    total_linear_force = ptr_to_vehicle->total_car_linear_force;

    temp_total = 0;
    if (ptr_to_vehicle->wheel[FRONT_LEFT].old_travel < 1.99f) {
        temp_total++;
    }
    if (ptr_to_vehicle->wheel[FRONT_RIGHT].old_travel < 1.99f) {
        temp_total++;
    }
    if (ptr_to_vehicle->wheel[BACK_LEFT].old_travel < 1.99f) {
        temp_total++;
    }
    if (ptr_to_vehicle->wheel[BACK_RIGHT].old_travel < 1.99f) {
        temp_total++;
    }
    if (temp_total == 0) {
        total_linear_force.y += (4 - temp_total) * repl_grav;
    } else {
        total_linear_force.y += GLOBAL_GRAVITY * 4.0f;
    }

    if (ptr_to_vehicle == &vehicle[0]) {
        temp_total = 0;
        if (ptr_to_vehicle->wheel[FRONT_LEFT].old_travel == 0.0f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[FRONT_RIGHT].old_travel == 0.0f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[BACK_LEFT].old_travel == 0.0f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[BACK_RIGHT].old_travel == 0.0f) {
            temp_total++;
        }
        if (temp_total) {
            Wreckless_Sound.Car.Fire_And_Forget.play_car_bash = ptr_to_vehicle->index + (CAR_global_id << 16);
            switch (temp_total) {
            case 1:
                Wreckless_Sound.Car.Volume.volume_bash = (0x3FFF - SNDMAN_SFXVolume) / 4;
                break;
            case 2:
                Wreckless_Sound.Car.Volume.volume_bash = (0x3FFF - SNDMAN_SFXVolume) / 3;
                break;
            case 3:
                Wreckless_Sound.Car.Volume.volume_bash = (0x3FFF - SNDMAN_SFXVolume) / 2;
                break;
            case 4:
                Wreckless_Sound.Car.Volume.volume_bash = 0x3FFF - SNDMAN_SFXVolume;
                break;
            }
            ptr_to_vehicle->global_id = CAR_global_id++;
            if (CAR_global_id > 65534) {
                CAR_global_id = 0;
            }
        }
    }

    if (doing_simple_move) {
        total_linear_force.y = 0.0f;

        temp_total = 0;
        if (ptr_to_vehicle->wheel[FRONT_LEFT].old_travel > 1.9f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[FRONT_RIGHT].old_travel > 1.9f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[BACK_LEFT].old_travel > 1.9f) {
            temp_total++;
        }
        if (ptr_to_vehicle->wheel[BACK_RIGHT].old_travel > 1.9f) {
            temp_total++;
        }
        total_linear_force.y += temp_total * GLOBAL_GRAVITY;
    }

    if (ptr_to_vehicle->have_we_collided) {
        collision_linear_force.x = 0.0f;
        collision_linear_force.y = 0.0f;
        collision_linear_force.z = 0.0f;
        loop = ptr_to_template->number_of_collision_spheres;
        for (i = 0; i < loop; i++) {
            collision_linear_force.x += ptr_to_vehicle->col_force[i].force_vector.x;
            collision_linear_force.y += ptr_to_vehicle->col_force[i].force_vector.y;
            collision_linear_force.z += ptr_to_vehicle->col_force[i].force_vector.z;
        }
        total_linear_force.x += collision_linear_force.x * prop;
        total_linear_force.y += collision_linear_force.y * prop * 0.0f;
        total_linear_force.z += collision_linear_force.z * prop;
    }

    linear_acceleration.x = total_linear_force.x * ptr_to_template->LINEAR_RESPONSIVENESS;
    linear_acceleration.y = total_linear_force.y * ptr_to_template->LINEAR_RESPONSIVENESS;
    linear_acceleration.z = total_linear_force.z * ptr_to_template->LINEAR_RESPONSIVENESS;

    ptr_to_vehicle->linear_velocity.x += linear_acceleration.x;
    ptr_to_vehicle->linear_velocity.y += linear_acceleration.y;
    ptr_to_vehicle->linear_velocity.z += linear_acceleration.z;

    ptr_to_vehicle->linear_velocity.x *= ptr_to_template->HORIZ_VEL_DAMP;
    if (doing_simple_move == 0) {
        ptr_to_vehicle->linear_velocity.y *= ptr_to_template->VERTI_VEL_DAMP;
    }
    ptr_to_vehicle->linear_velocity.z *= ptr_to_template->HORIZ_VEL_DAMP;

    if (ptr_to_vehicle->have_we_collided) {
        ptr_to_vehicle->linear_velocity.x += prop_b * collision_linear_force.x * ptr_to_template->LINEAR_RESPONSIVENESS;
        ptr_to_vehicle->linear_velocity.y += prop_b * collision_linear_force.y * ptr_to_template->LINEAR_RESPONSIVENESS;
        ptr_to_vehicle->linear_velocity.z += prop_b * collision_linear_force.z * ptr_to_template->LINEAR_RESPONSIVENESS;
    }
    CAR_Move_on_and_collide(&ptr_to_vehicle->linear_velocity, ptr_to_vehicle);

    if (ptr_to_vehicle->have_we_collided) {
        ptr_to_vehicle->linear_velocity.x -= prop_b * collision_linear_force.x * ptr_to_template->LINEAR_RESPONSIVENESS;
        ptr_to_vehicle->linear_velocity.y -= prop_b * collision_linear_force.y * ptr_to_template->LINEAR_RESPONSIVENESS;
        ptr_to_vehicle->linear_velocity.z -= prop_b * collision_linear_force.z * ptr_to_template->LINEAR_RESPONSIVENESS;
    }

    total_torque = ptr_to_vehicle->total_car_torque;
    total_torque.x *= 1.5f;
    total_torque.z *= 1.5f;

    if (ptr_to_vehicle->have_we_collided) {
        loop = ptr_to_template->number_of_collision_spheres;
        for (i = 0; i < loop; i++) {
            displacement.x = ptr_to_vehicle->col_force[i].origin_pos.x
                    - (ptr_to_vehicle->pos.x + ptr_to_vehicle->move_com.x);
            displacement.y = ptr_to_vehicle->col_force[i].origin_pos.y
                    - (ptr_to_vehicle->pos.y + ptr_to_vehicle->move_com.y);
            displacement.z = ptr_to_vehicle->col_force[i].origin_pos.z
                    - (ptr_to_vehicle->pos.z + ptr_to_vehicle->move_com.z);

            local_torque.x = displacement.y * ptr_to_vehicle->col_force[i].force_vector.z
                    - displacement.z * ptr_to_vehicle->col_force[i].force_vector.y;
            local_torque.y = -(displacement.x * ptr_to_vehicle->col_force[i].force_vector.z)
                    + displacement.z * ptr_to_vehicle->col_force[i].force_vector.x;
            local_torque.z = displacement.x * ptr_to_vehicle->col_force[i].force_vector.y
                    - displacement.y * ptr_to_vehicle->col_force[i].force_vector.x;

            if (ptr_to_vehicle->have_we_collided != 1) {
                total_torque.x += local_torque.x * ptr_to_vehicle->car_collision_rotation_multiplier_xz;
                total_torque.y += local_torque.y * ptr_to_vehicle->car_collision_rotation_multiplier;
                total_torque.z += local_torque.z * ptr_to_vehicle->car_collision_rotation_multiplier_xz;
            } else {
                total_torque.x += local_torque.x;
                total_torque.y += local_torque.y;
                total_torque.z += local_torque.z;
            }
        }
    }

    rotational_acceleration.x = total_torque.x * ptr_to_template->VERTI_ROT_RESPONSIVENESS;
    rotational_acceleration.y = total_torque.y * ptr_to_template->HORIZ_ROT_RESPONSIVENESS;
    rotational_acceleration.z = total_torque.z * ptr_to_template->VERTI_ROT_RESPONSIVENESS;

    if (doing_simple_move == 0) {
        NuMtxRotateX(&ptr_to_vehicle->car_velocity_matrix, (int) rotational_acceleration.x);
    }
    NuMtxRotateY(&ptr_to_vehicle->car_velocity_matrix, (int) rotational_acceleration.y);
    if (doing_simple_move == 0) {
        NuMtxRotateZ(&ptr_to_vehicle->car_velocity_matrix, (int) rotational_acceleration.z);
    }

    DAMPING = ptr_to_template->ROT_VEL_DAMPING;

    ONE_MINUS_DAMPING = 1.0f - DAMPING;
    ptr_to_vehicle->car_velocity_matrix._00 = ptr_to_vehicle->car_velocity_matrix._00 * DAMPING + ONE_MINUS_DAMPING;
    ptr_to_vehicle->car_velocity_matrix._01 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._02 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._10 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._11 = ptr_to_vehicle->car_velocity_matrix._11 * DAMPING + ONE_MINUS_DAMPING;
    ptr_to_vehicle->car_velocity_matrix._12 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._20 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._21 *= DAMPING;
    ptr_to_vehicle->car_velocity_matrix._22 = ptr_to_vehicle->car_velocity_matrix._22 * DAMPING + ONE_MINUS_DAMPING;

    NuMtxMul(&ptr_to_vehicle->car_position_matrix, &ptr_to_vehicle->car_position_matrix,
            &ptr_to_vehicle->car_velocity_matrix);

    if ((SS_clock & 0xF) == (ptr_to_vehicle->index & 0xF)) {
        inv_normal = NuFrsqrt(1.0f, ptr_to_vehicle->car_position_matrix._00 * ptr_to_vehicle->car_position_matrix._00
                + ptr_to_vehicle->car_position_matrix._10 * ptr_to_vehicle->car_position_matrix._10
                + ptr_to_vehicle->car_position_matrix._20 * ptr_to_vehicle->car_position_matrix._20);
        if (inv_normal < 0.75f || inv_normal > 1.25f) {
            ptr_to_vehicle->rolling = 150;
        }
        ptr_to_vehicle->car_position_matrix._00 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._10 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._20 *= inv_normal;

        inv_normal = NuFrsqrt(1.0f, ptr_to_vehicle->car_position_matrix._01 * ptr_to_vehicle->car_position_matrix._01
                + ptr_to_vehicle->car_position_matrix._11 * ptr_to_vehicle->car_position_matrix._11
                + ptr_to_vehicle->car_position_matrix._21 * ptr_to_vehicle->car_position_matrix._21);
        if (inv_normal < 0.75f || inv_normal > 1.25f) {
            ptr_to_vehicle->rolling = 150;
        }
        ptr_to_vehicle->car_position_matrix._01 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._11 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._21 *= inv_normal;

        inv_normal = NuFrsqrt(1.0f, ptr_to_vehicle->car_position_matrix._02 * ptr_to_vehicle->car_position_matrix._02
                + ptr_to_vehicle->car_position_matrix._12 * ptr_to_vehicle->car_position_matrix._12
                + ptr_to_vehicle->car_position_matrix._22 * ptr_to_vehicle->car_position_matrix._22);
        if (inv_normal < 0.75f || inv_normal > 1.25f) {
            ptr_to_vehicle->rolling = 150;
        }
        ptr_to_vehicle->car_position_matrix._02 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._12 *= inv_normal;
        ptr_to_vehicle->car_position_matrix._22 *= inv_normal;
    }
}

float temp_4 = 0.015f;
float temp_shift_out = 0.25f;
float UP_CULL = 0.05f;
float PLAYER_UP_CULL = 0.25f;

/*
================
CAR_Move_on_and_collide

Moves a car by a velocity of at most 4 and stops it at walls. A hit slows the car down, turns it along the wall
and makes a bash sound; the pads of the players vibrate, and the first player's car gives sparks when it is fast.
A car that isn't worked out in every frame is only tested for walls while terrain_risk counts down, 180 frames from
a collision on. The first player's car and rolling cars move in two halves; the second one tests the other end
of the car.
================
*/
void CAR_Move_on_and_collide(NUVEC *velocity, VEHICLE_TYPE *ptr_to_vehicle)
{
    NUVEC temp_vel;
    NUVEC temp_pos;
    NUVEC into_object;
    NUVEC parallel_object;
    float xx_dot_nn;
    float nn_squared;
    float saved_xx_dot_nn = 0.0f;
    float mag;
    NUVEC shifter = { 0.0f, 0.0f, 0.0f };
    NUVEC new_shifter = { 0.0f, 0.0f, 0.0f };
    NUVEC unit_uppp = { 0.0f, 1.0f, 0.0f };
    NUVEC unit_fore = { 0.0f, 0.0f, -1.0f };
    NUVEC car_direction;
    CAR_TEMPLATE_TYPE *ptr_to_template = ptr_to_vehicle->ctemplate;
    float wall_a;
    float diff_a;
    float ftmp;
    NUVEC up_to_shift;
    NUVEC unit_up;
    int iter = 0;
    NUVEC amount_up;
    float temporary_f;

    if (velocity->y > 0.5f && ptr_to_vehicle->rolling) {
        velocity->y = 0.5f;
    }

    NuVecMtxTransform(&car_direction, &unit_uppp, &ptr_to_vehicle->car_position_matrix);
    xx_dot_nn = velocity->x * car_direction.x + velocity->y * car_direction.y + velocity->z * car_direction.z;
    nn_squared = car_direction.x * car_direction.x + car_direction.y * car_direction.y
            + car_direction.z * car_direction.z;
    if (nn_squared == 0.0f) {
        nn_squared = 0.0001f;
    }
    amount_up.x = xx_dot_nn * car_direction.x / nn_squared;
    amount_up.y = xx_dot_nn * car_direction.y / nn_squared;
    amount_up.z = xx_dot_nn * car_direction.z / nn_squared;

    if (ptr_to_vehicle->wheel[FRONT_LEFT].old_travel != 0.0f && ptr_to_vehicle->wheel[FRONT_RIGHT].old_travel != 0.0f
            && ptr_to_vehicle->wheel[BACK_LEFT].old_travel != 0.0f
            && ptr_to_vehicle->wheel[BACK_RIGHT].old_travel != 0.0f
            && ptr_to_vehicle->rolling == 0) {
        if (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle == &vehicle[1]) {
            if (xx_dot_nn > PLAYER_UP_CULL) {
                temporary_f = (xx_dot_nn - PLAYER_UP_CULL) / xx_dot_nn;
                velocity->x -= amount_up.x * temporary_f;
                velocity->y -= amount_up.y * temporary_f;
                velocity->z -= amount_up.z * temporary_f;
            }
        } else {
            if (xx_dot_nn > UP_CULL) {
                temporary_f = (xx_dot_nn - UP_CULL) / xx_dot_nn;
                velocity->x -= amount_up.x * temporary_f;
                velocity->y -= amount_up.y * temporary_f;
                velocity->z -= amount_up.z * temporary_f;
            }
        }
    }

    if (velocity->y > 0.75f && ptr_to_vehicle->rolling == 0) {
        velocity->y = 0.75f;
    }

    mag = NuFsqrt(velocity->x * velocity->x + velocity->y * velocity->y + velocity->z * velocity->z);

    ptr_to_vehicle->speed = mag;
    if (mag > 4.0f) {
        velocity->x = velocity->x * 4.0f / mag;
        velocity->y = velocity->y * 4.0f / mag;
        velocity->z = velocity->z * 4.0f / mag;
        mag = 4.0f;
    }

    if (mag < 0.015f) {
        *velocity = ZERO_VECTOR;
        ptr_to_vehicle->car_velocity_matrix = numtx_identity;
    }

    if (ptr_to_vehicle->have_we_collided || ptr_to_vehicle->grade_of_physics == 1) {
        ptr_to_vehicle->terrain_risk = 180;
    }
    if (ptr_to_vehicle->terrain_risk == 0) {
        ptr_to_vehicle->pos.x += velocity->x;
        ptr_to_vehicle->pos.y += velocity->y;
        ptr_to_vehicle->pos.z += velocity->z;
        return;
    }

    ptr_to_vehicle->terrain_risk--;

second_half:
    ptr_to_vehicle->pos.y += ptr_to_template->COLLIDE_UP;

    NuVecMtxTransform(&car_direction, &unit_fore, &ptr_to_vehicle->car_position_matrix);

    switch (iter) {
    case 0:
        if (mag > 0.001f) {
            shifter.x = velocity->x * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE / mag;
            shifter.y = velocity->y * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE / mag;
            shifter.z = velocity->z * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE / mag;
        } else {
            shifter = ZERO_VECTOR;
        }

        xx_dot_nn = shifter.x * car_direction.x + shifter.y * car_direction.y + shifter.z * car_direction.z;
        new_shifter.x = xx_dot_nn * car_direction.x;
        new_shifter.y = xx_dot_nn * car_direction.y;
        new_shifter.z = xx_dot_nn * car_direction.z;
        saved_xx_dot_nn = xx_dot_nn;
        break;
    case 1:
        if (saved_xx_dot_nn > 0.0f) {
            new_shifter.x = car_direction.x * -ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
            new_shifter.y = car_direction.y * -ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
            new_shifter.z = car_direction.z * -ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
        } else {
            new_shifter.x = car_direction.x * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
            new_shifter.y = car_direction.y * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
            new_shifter.z = car_direction.z * ptr_to_template->TRAVEL_OF_COLLISION_SPHERE;
        }
        break;
    }

    unit_up.x = 0.0f;
    unit_up.y = (ptr_to_template->bounding_box[1].y - ptr_to_template->bounding_box[4].y) * 0.5f;
    unit_up.z = 0.0f;
    NuVecMtxTransform(&up_to_shift, &unit_up, &ptr_to_vehicle->car_position_matrix);
    new_shifter.x += up_to_shift.x;
    new_shifter.y += up_to_shift.y;
    new_shifter.z += up_to_shift.z;

    ptr_to_vehicle->pos.x += new_shifter.x;
    ptr_to_vehicle->pos.y += new_shifter.y;
    ptr_to_vehicle->pos.z += new_shifter.z;

    ShadNorm.x = 0.0f;
    ShadNorm.y = 0.0f;
    ShadNorm.z = 0.0f;

    temp_vel = *velocity;
    temp_pos = ptr_to_vehicle->pos;

    NewRayCast(&temp_pos, &temp_vel, ptr_to_template->CAR_COLLISION_SPHERE, 0);

    if (ShadNorm.x != 0.0f || ShadNorm.y != 0.0f || ShadNorm.z != 0.0f) {
        xx_dot_nn = velocity->x * ShadNorm.x + velocity->y * ShadNorm.y + velocity->z * ShadNorm.z;
        nn_squared = ShadNorm.x * ShadNorm.x + ShadNorm.y * ShadNorm.y + ShadNorm.z * ShadNorm.z;
        if (nn_squared == 0.0f) {
            nn_squared = 0.0001f;
        }
        into_object.x = xx_dot_nn * ShadNorm.x / nn_squared;
        into_object.y = xx_dot_nn * ShadNorm.y / nn_squared;
        into_object.z = xx_dot_nn * ShadNorm.z / nn_squared;
        if (xx_dot_nn < 0.0f) {
            if (ptr_to_vehicle == &vehicle[1] && TWO_PLAYER) {
                wall_impact2 = xx_dot_nn * -10.0f;
                if (wall_impact2 == 0) {
                    big_motor2 = pad_vibration_damping * 85.0f;
                    big_motor_countdown2 = 7;
                } else if (wall_impact2 == 1) {
                    big_motor2 = pad_vibration_damping * 170.0f;
                    big_motor_countdown2 = 7;
                } else if (wall_impact2 >= 2) {
                    big_motor2 = pad_vibration_damping * 255.0f;
                    big_motor_countdown2 = 7;
                }
            }

            if (ptr_to_vehicle == &vehicle[0]) {
                wall_impact = xx_dot_nn * -10.0f;
                if (wall_impact == 0) {
                    big_motor = pad_vibration_damping * 85.0f;
                    big_motor_countdown = 7;
                } else if (wall_impact == 1) {
                    big_motor = pad_vibration_damping * 170.0f;
                    big_motor_countdown = 7;
                } else if (wall_impact >= 2) {
                    big_motor = pad_vibration_damping * 255.0f;
                    big_motor_countdown = 7;
                }

                Wreckless_Sound.Car.Fire_And_Forget.play_car_bash = ptr_to_vehicle->index + (CAR_global_id << 16);
                Wreckless_Sound.Car.Volume.volume_bash = -xx_dot_nn * (0x3FFF - SNDMAN_SFXVolume);
                if ((0x3FFF - SNDMAN_SFXVolume) / 4 > Wreckless_Sound.Car.Volume.volume_bash) {
                    Wreckless_Sound.Car.Volume.volume_bash = 0;
                    Wreckless_Sound.Car.Fire_And_Forget.play_car_bash = 0;
                }
                if (0x3FFF - SNDMAN_SFXVolume < Wreckless_Sound.Car.Volume.volume_bash) {
                    Wreckless_Sound.Car.Volume.volume_bash = 0x3FFF - SNDMAN_SFXVolume;
                }
                ptr_to_vehicle->global_id = CAR_global_id++;
                if (CAR_global_id > 65534) {
                    CAR_global_id = 0;
                }
                ftmp = ptr_to_vehicle->linear_velocity.x * ptr_to_vehicle->linear_velocity.x
                        + ptr_to_vehicle->linear_velocity.z * ptr_to_vehicle->linear_velocity.z;
                if (ftmp > 1.0f) {
                    EFFECTS_wallsparks(
                            ptr_to_vehicle->pos.x - ShadNorm.x * ptr_to_template->CAR_COLLISION_SPHERE * 0.5f,
                            ptr_to_vehicle->pos.y + -3.0f - ShadNorm.y * ptr_to_template->CAR_COLLISION_SPHERE * 0.5f,
                            ptr_to_vehicle->pos.z - ShadNorm.z * ptr_to_template->CAR_COLLISION_SPHERE * 0.5f);

                    if (xx_dot_nn < -0.5f) {
                        ptr_to_vehicle->wall_damage = 1;
                    }
                }
            } else {
                int *vol_ptr = NULL;
                int *var_ptr = NULL;
                int vol = -xx_dot_nn * (0x3FFF - SNDMAN_SFXVolume);

                if (vol > 0x3FFF - SNDMAN_SFXVolume) {
                    vol = 0x3FFF - SNDMAN_SFXVolume;
                }
                if (vol >= (0x3FFF - SNDMAN_SFXVolume) / 4) {
                    if (Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash == 0) {
                        vol_ptr = (int *) &Wreckless_Sound.Car2.Volume.volume_bash;
                        var_ptr = (int *) &Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash;
                    } else if (Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash == 0) {
                        vol_ptr = (int *) &Wreckless_Sound.Car3.Volume.volume_bash;
                        var_ptr = (int *) &Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash;
                    } else if (Wreckless_Sound.Car2.Volume.volume_bash < vol
                            && vol < Wreckless_Sound.Car3.Volume.volume_bash) {
                        vol_ptr = (int *) &Wreckless_Sound.Car2.Volume.volume_bash;
                        var_ptr = (int *) &Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash;
                    } else if (Wreckless_Sound.Car3.Volume.volume_bash < vol
                            && vol < Wreckless_Sound.Car2.Volume.volume_bash) {
                        vol_ptr = (int *) &Wreckless_Sound.Car3.Volume.volume_bash;
                        var_ptr = (int *) &Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash;
                    }

                    if (var_ptr) {
                        *var_ptr = ptr_to_vehicle->index + (CAR_global_id << 16);
                        *vol_ptr = vol;
                    }
                }
            }

            parallel_object.x = velocity->x - into_object.x;
            parallel_object.y = velocity->y - into_object.y;
            parallel_object.z = velocity->z - into_object.z;

            into_object.x = -ptr_to_template->WALL_COLLISION_ELAST * into_object.x;
            into_object.y = -ptr_to_template->WALL_COLLISION_ELAST * into_object.y;
            into_object.z = -ptr_to_template->WALL_COLLISION_ELAST * into_object.z;

            parallel_object.x *= ptr_to_template->WALL_COLLISION_FRICTION;
            parallel_object.y *= ptr_to_template->WALL_COLLISION_FRICTION;
            parallel_object.z *= ptr_to_template->WALL_COLLISION_FRICTION;

            velocity->x = into_object.x + parallel_object.x;
            if (ptr_to_vehicle != &vehicle[0] && ptr_to_vehicle != &vehicle[1]) {
                velocity->y = into_object.y + parallel_object.y;
            }
            velocity->z = into_object.z + parallel_object.z;

            ptr_to_vehicle->pos.x += ShadNorm.x * temp_shift_out;
            ptr_to_vehicle->pos.z += ShadNorm.z * temp_shift_out;
            ptr_to_vehicle->pos.y += 0.01f;

            wall_a = NuAtan2D(ShadNorm.x, ShadNorm.z);

            CAR_Set_Car_Euler_Rotation_From_Matrix(ptr_to_vehicle);

            diff_a = wall_a - ptr_to_vehicle->rot.y;

            while (diff_a < -0x8000) {
                diff_a += 0x10000;
            }
            while (diff_a >= 0x8000) {
                diff_a -= 0x10000;
            }
            if (diff_a > 0.0f) {
                diff_a -= 0x4000;
            } else {
                diff_a += 0x4000;
            }
            if (diff_a > 0.0f) {
                diff_a = 0x4000 - diff_a;
            } else {
                diff_a = -(diff_a + 0x4000);
            }

            ptr_to_vehicle->total_car_torque.y += diff_a * ptr_to_vehicle->speed * temp_4
                    / ptr_to_vehicle->grade_of_physics;
        }
    }

    ptr_to_vehicle->pos.x -= new_shifter.x;
    ptr_to_vehicle->pos.y -= new_shifter.y;
    ptr_to_vehicle->pos.z -= new_shifter.z;

    ptr_to_vehicle->pos.y -= ptr_to_template->COLLIDE_UP;

    if (ptr_to_vehicle == &vehicle[0] || ptr_to_vehicle->rolling) {
        ptr_to_vehicle->pos.x += velocity->x / 2.0f;
        ptr_to_vehicle->pos.y += velocity->y / 2.0f;
        ptr_to_vehicle->pos.z += velocity->z / 2.0f;
        if (iter == 0) {
            iter++;
            goto second_half;
        }
    } else {
        ptr_to_vehicle->pos.x += velocity->x;
        ptr_to_vehicle->pos.y += velocity->y;
        ptr_to_vehicle->pos.z += velocity->z;
    }
}

/*
================
CAR_Set_Car_Rotation_Matrices_From_Euler

Makes the car's position matrix from its angles and stops its turning.
================
*/
void CAR_Set_Car_Rotation_Matrices_From_Euler(VEHICLE_TYPE *ptr_to_vehicle)
{
    ptr_to_vehicle->car_position_matrix = numtx_identity;

    NuMtxRotateZ(&ptr_to_vehicle->car_position_matrix, (int) ptr_to_vehicle->rot.z);
    NuMtxRotateX(&ptr_to_vehicle->car_position_matrix, (int) ptr_to_vehicle->rot.x);
    NuMtxRotateY(&ptr_to_vehicle->car_position_matrix, (int) ptr_to_vehicle->rot.y);

    ptr_to_vehicle->car_velocity_matrix = numtx_identity;
}

/*
================
CAR_Set_Car_Euler_Rotation_From_Matrix

Works out the car's angles from its position matrix.
================
*/
void CAR_Set_Car_Euler_Rotation_From_Matrix(VEHICLE_TYPE *ptr_to_vehicle)
{
    NUVEC rotated_vector;
    NUVEC offset = { 0.0f, 0.0f, 100.0f };
    NUVEC offset_roll = { 100.0f, 0.0f, 0.0f };
    float length;

    NuVecMtxRotate(&rotated_vector, &offset, &ptr_to_vehicle->car_position_matrix);

    ptr_to_vehicle->rot.y = NuAtan2D(rotated_vector.x, rotated_vector.z);
    length = NuFsqrt(rotated_vector.z * rotated_vector.z + rotated_vector.x * rotated_vector.x);
    ptr_to_vehicle->rot.x = -NuAtan2D(rotated_vector.y, length);

    NuVecMtxRotate(&rotated_vector, &offset_roll, &ptr_to_vehicle->car_position_matrix);
    length = NuFsqrt(rotated_vector.z * rotated_vector.z + rotated_vector.x * rotated_vector.x);
    ptr_to_vehicle->rot.z = -NuAtan2D(rotated_vector.y, length);
}
