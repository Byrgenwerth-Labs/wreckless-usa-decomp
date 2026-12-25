// rockets.c -- the player's rockets, and the damage that explosions do to cars

#include "common.h"

short on_foot_now;
int rockets_enabled;
rocket_struc rocket[4];
CAR_TEMPLATE_TYPE rocket_template;
VEHICLE_TYPE rocket_veh;
int rocket_num;
int adren_num;
int rocket_firing_timer;

/*
================
ROCKET_reset

Fills up for a new game: the player has 3 boosts of adrenalin and, where rockets are allowed, 8 rockets, none of
them in the air.
================
*/
void ROCKET_reset(void)
{
    int i;

    adren_num = 3;
    rocket_firing_timer = 0;
    if (rockets_enabled == 0) {
        return;
    }
    rocket_num = 8;
    for (i = 0; i < 4; i++) {
        rocket[i].timer = 0;
        rocket[i].id_allowed = 0;
    }
}

/*
================
ROCKET_explosion

Starts the effect of an explosion where a street object stands. obj_type isn't used.
================
*/
void ROCKET_explosion(COLLIDE_OBJECT_TYPE *obj, int obj_type)
{
    NUVEC p;

    p.x = obj->mtx._30;
    p.y = obj->mtx._31;
    p.z = obj->mtx._32;
    EFFECTS_trigger(p.x, p.y, p.z, 1);
}

/*
================
ROCKET_do_damage

Damages what is near an explosion that is not a rocket of the player's. Vehicles in the same box of the map
that touch a sphere of radius 30 around it are pushed away, and those from number 18 on start to flash.
CHEAT_NO_COLLISION_WITH_CARS is switched off for the time of the collision.
================
*/
void ROCKET_do_damage(float x, float y, float z)
{
    VEHICLE_TYPE *ptr_to_vehicle;
    int j;
    int xb;
    int zb;
    int box;
    int j1;
    float xt;
    float zt;
    float d;
    NUVEC initial_rot;

    EFFECTS_trigger(x, y, z, 1);

    ptr_to_vehicle = &rocket_veh;
    initial_rot.x = 0.0f;
    initial_rot.y = 0.0f;
    initial_rot.z = 0.0f;

    rocket_template.radius_of_collision_sphere[0] = 30;

    xb = x;
    zb = z;
    xb = (xb >> 5) & 0x7F;
    zb = (zb >> 5) & 0x7F;
    box = xb + zb * 128;
    if (VEH_box_array[box]) {
        j = VEH_box_array[box];
        while (j) {
            j--;
            j1 = j & 3;
            j >>= 2;

            if (vehicle[j].flashing == 0) {
                xt = vehicle[j].pos.x;
                zt = vehicle[j].pos.z;
                d = (xt - x) * (xt - x) + (zt - z) * (zt - z);
                if (d < 1024.0f) {
                    int tc;

                    ptr_to_vehicle->have_we_collided = 0;
                    ptr_to_vehicle->rot = initial_rot;
                    CAR_Set_Car_Rotation_Matrices_From_Euler(ptr_to_vehicle);
                    ptr_to_vehicle->pos.x = x;
                    ptr_to_vehicle->pos.y = y;
                    ptr_to_vehicle->pos.z = z;
                    ptr_to_vehicle->generated_collision_points = 0;

                    tc = cheats[CHEAT_NO_COLLISION_WITH_CARS].activated;
                    cheats[CHEAT_NO_COLLISION_WITH_CARS].activated = 0;
                    CAR_Generate_Collisions_Forces_Between_Two_Cars(&vehicle[j], ptr_to_vehicle);
                    cheats[CHEAT_NO_COLLISION_WITH_CARS].activated = tc;

                    if (ptr_to_vehicle->have_we_collided) {
                        if (j >= 18) {
                            vehicle[j].flashing = 128;
                        }
                    }
                }
            }

            j = vehicle[j].next_links[j1];
        }
    }
}

/*
================
ROCKET_init

Builds the template and the vehicle that stand for a rocket when it collides with a car. ROCKET_do_damage and
ROCKET_move put them where they need them.
================
*/
void ROCKET_init(void)
{
    CAR_TEMPLATE_TYPE *ptr_to_template;
    VEHICLE_TYPE *ptr_to_vehicle;
    int i;

    ptr_to_vehicle = &rocket_veh;

    ptr_to_template = &rocket_template;
    strcpy(ptr_to_template->name, "Rocket");

    ptr_to_template->CAR_COLLISION_SPHERE = 5.0f;
    ptr_to_template->COLLIDE_UP = 6.5f;
    ptr_to_template->TRAVEL_OF_COLLISION_SPHERE = 4.0f;
    ptr_to_template->WALL_COLLISION_ELAST = 0.25f;
    ptr_to_template->WALL_COLLISION_FRICTION = 0.98f;

    ptr_to_template->bounding_box[4].x = -4.0f;
    ptr_to_template->bounding_box[4].y = 0.0f;
    ptr_to_template->bounding_box[4].z = -8.0f;

    ptr_to_template->bounding_box[1].x = 4.0f;
    ptr_to_template->bounding_box[1].y = 6.0f;
    ptr_to_template->bounding_box[1].z = 9.0f;

    CAR_flesh_out_bounding_box(ptr_to_template->bounding_box);

    ptr_to_template->radius_of_bounding_collision_box = 9.0f;

    ptr_to_template->number_of_collision_spheres = 1;

    ptr_to_template->centre_of_collision_sphere[0].x = 1.5f;
    ptr_to_template->centre_of_collision_sphere[0].y = 2.0f;
    ptr_to_template->centre_of_collision_sphere[0].z = -5.5f;

    ptr_to_template->radius_of_collision_sphere[0] = 3;

    ptr_to_template->default_shunt_ability = 1.0f;

    ptr_to_template->ambient_light_adjuster = 1.0f;

    ptr_to_vehicle->index = 0;
    ptr_to_vehicle->ctemplate = &rocket_template;
    for (i = 0; i < 4; i++) {
        ptr_to_vehicle->prev_links[i] = 0;
        ptr_to_vehicle->next_links[i] = 0;
        ptr_to_vehicle->box_nums[i] = 0;
    }
    ptr_to_vehicle->shunt_ability = ptr_to_vehicle->ctemplate->default_shunt_ability;
    ptr_to_vehicle->extra_grip_multiplier = 1.0f;
    ptr_to_vehicle->linear_velocity = ZERO_VECTOR;
    ptr_to_vehicle->speed = 0.0f;
    ptr_to_vehicle->car_thrust = 0.0f;
    ptr_to_vehicle->steering_amount = 0.0f;
    ptr_to_vehicle->move_com = ZERO_VECTOR;

    ptr_to_vehicle->generated_collision_points = 0;
    ptr_to_vehicle->have_we_collided = 0;

    ptr_to_vehicle->handbrake = 0.0f;
    ptr_to_vehicle->total_car_linear_force = ZERO_VECTOR;
    ptr_to_vehicle->total_car_torque = ZERO_VECTOR;

    ptr_to_vehicle->brightness = 0;
    ptr_to_vehicle->red_light = 0;
    ptr_to_vehicle->gre_light = 0;
    ptr_to_vehicle->blu_light = 0;

    ptr_to_vehicle->linear_velocity.x = 0.0f;
    ptr_to_vehicle->linear_velocity.y = 0.0f;
    ptr_to_vehicle->linear_velocity.z = 0.0f;

    ptr_to_vehicle->damaged = 0;
    ptr_to_vehicle->rolling = 0;

    for (i = 0; i < 4; i++) {
        rocket[i].timer = 0;
        rocket[i].id_allowed = 0;
    }
}

/*
================
ROCKET_move

Fires a rocket when the player presses L1, and moves the four that can be in the air. A rocket follows the
height of the ground, flies for 600 frames at most, and turns into an explosion of 120 frames when it meets a
wall, a car, a street object or one of the script's objects. In flight it reaches 3 units, in the first frame of
the explosion 30 units, but then not the first 18 cars. Those are only pushed when the rocket itself hits them, a
quarter as hard; the traffic, cars 18 to 48, starts to flash and loses its lives as well. Nothing happens in the
first 150 frames of the camera clock.
================
*/
void ROCKET_move(void)
{
    int i;
    int j;
    int ang;
    NUVEC temp;
    float dx;
    float dz;
    float oldy;
    float xt;
    float zt;
    float d;
    int xb;
    int zb;
    int box;
    int j1;
    int collide = 0;
    int collision;
    VEHICLE_TYPE *ptr_to_vehicle;
    NUVEC initial_rot;

    if (rockets_enabled == 0 || camera_clock < 150) {
        return;
    }
    ptr_to_vehicle = &rocket_veh;
    initial_rot.x = 0.0f;
    initial_rot.y = 0.0f;
    initial_rot.z = 0.0f;

    if (rocket_firing_timer) {
        rocket_firing_timer--;
    }
    if (pad0->l1_alg && rocket_firing_timer == 0 && rocket_num && on_foot_now == 0) {
        big_motor = pad_vibration_damping * 255.0f * 1.5;
        if (big_motor >= 255) {
            big_motor = 255;
        }
        big_motor_countdown = 15;

        i = 0;
        j = 0;
        while (i < 4 && j == 0) {
            if (rocket[i].timer == 0 && rocket[i].id_allowed == 0) {
                j = 1;
                rocket_firing_timer = 120;
                if (cheats[CHEAT_UNLIMITED_ROCKETS].activated != 1) {
                    rocket_num--;
                }
            } else {
                i++;
            }
        }
        if (j) {
            SNDMAN_ExplosionPos = vehicle[0].pos;
            Wreckless_Sound.FX.Fire_And_Forget.play_fx_missile_discharge = 1;
            CAR_Set_Car_Euler_Rotation_From_Matrix(&vehicle[0]);
            rocket[i].timer = 600;
            rocket[i].type = 0;
            rocket[i].car_id = 0;
            rocket[i].debris_hit = 0;
            rocket[i].radius = 3;

            rocket[i].pos.x = vehicle[0].pos.x;
            rocket[i].pos.y = vehicle[0].pos.y + 3.0f;
            rocket[i].pos.z = vehicle[0].pos.z;
            ang = vehicle[0].rot.y;
            rocket[i].ang = ang;
            d = vehicle[0].speed + 3.0f;
            if (d > 6.0f) {
                d = 6.0f;
            }
            dx = SIN16((ang + 0x8000) & 0xFFFF) * d;
            dz = COS16((ang + 0x8000) & 0xFFFF) * d;
            rocket[i].dir.x = dx;
            rocket[i].dir.z = dz;
            rocket[i].ignore_cast = 1;
            rocket[i].source_veh = 0;
            temp.x = rocket[i].pos.x + rocket[i].dir.x * 8.0f;
            temp.y = rocket[i].pos.y + 18.0f;
            temp.z = rocket[i].pos.z + rocket[i].dir.z * 8.0f;
            rocket[i].dir.y = (NewShadow(&temp, 0.0f, 0.0f, 0) + 3.0f - rocket[i].pos.y) / 8.0f;
        }
    }

    for (i = 0; i < 4; i++) {
        if (rocket[i].timer) {
            if (rocket[i].debris_hit) {
                if (rocket[i].debris_hit & 6) {
                    YAKUZA_rockethitdimsum((rocket[i].debris_hit >> 1) - 1);
                }
                if (rocket[i].type == 0) {
                    rocket[i].type = 1;
                    rocket[i].timer = 119;
                }
                rocket[i].debris_hit = 0;
            }

            // type 0 flies, type 1 explodes. collide is how far the rocket reaches in this frame
            switch (rocket[i].type) {
            case 0:
                collide = 3;
                oldy = rocket[i].pos.y;
                rocket[i].pos.x += rocket[i].dir.x;
                rocket[i].pos.y += rocket[i].dir.y;
                rocket[i].pos.z += rocket[i].dir.z;

                if (!((SS_clock + i + 4) & 7)) {
                    temp.x = rocket[i].pos.x + rocket[i].dir.x * 8.0f;
                    temp.y = rocket[i].pos.y + 18.0f;
                    temp.z = rocket[i].pos.z + rocket[i].dir.z * 8.0f;
                    rocket[i].dir.y = (NewShadow(&temp, 0.0f, 0.0f, 0) + 3.0f - oldy) / 8.0f;
                }
                oldy -= rocket[i].pos.y;

                if (!((SS_clock + i) & 7)) {
                    rocket[i].rvec.x = rocket[i].dir.x * 8.0f;
                    rocket[i].rvec.y = rocket[i].dir.y * 8.0f;
                    rocket[i].rvec.z = rocket[i].dir.z * 8.0f;

                    if (rocket[i].ignore_cast) {
                        rocket[i].ignore_cast = 0;
                    } else {
                        if (NewRayCast(&rocket[i].pos, &rocket[i].rvec, 0.1f, 0)) {
                            rocket[i].type = 1;
                            rocket[i].timer = 120;
                            collide = 30;
                        }
                    }
                }
                rocket[i].timer--;
                break;
            case 1:
                if (rocket[i].timer == 119) {
                    SNDMAN_ExplosionPos = rocket[i].pos;
                    SNDMAN_RocketHitThisFrame = 1;
                    Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
                    collide = 30;
                } else {
                    collide = 0;
                }
                rocket[i].timer--;
                break;
            }

            rocket[i].radius = collide;

            if (collide) {
                rocket_template.radius_of_collision_sphere[0] = collide;
                xb = rocket[i].pos.x;
                zb = rocket[i].pos.z;
                xb = (xb >> 5) & 0x7F;
                zb = (zb >> 5) & 0x7F;
                box = xb + zb * 128;
                if (VEH_box_array[box]) {
                    j = VEH_box_array[box];
                    collision = 0;
                    while (j) {
                        j--;
                        j1 = j & 3;
                        j >>= 2;

                        if (j != rocket[i].source_veh) {
                            if (j != rocket[i].car_id) {
                                if (j >= 18 || rocket[i].type == 0) {
                                    xt = vehicle[j].pos.x;
                                    zt = vehicle[j].pos.z;
                                    d = (xt - rocket[i].pos.x) * (xt - rocket[i].pos.x)
                                            + (zt - rocket[i].pos.z) * (zt - rocket[i].pos.z);
                                    if (d < 1024.0f) {
                                        int tc;

                                        ptr_to_vehicle->have_we_collided = 0;
                                        ptr_to_vehicle->rot = initial_rot;
                                        CAR_Set_Car_Rotation_Matrices_From_Euler(ptr_to_vehicle);
                                        ptr_to_vehicle->pos = rocket[i].pos;
                                        ptr_to_vehicle->generated_collision_points = 0;

                                        tc = cheats[CHEAT_NO_COLLISION_WITH_CARS].activated;
                                        cheats[CHEAT_NO_COLLISION_WITH_CARS].activated = 0;
                                        CAR_Generate_Collisions_Forces_Between_Two_Cars(&vehicle[j], ptr_to_vehicle);
                                        cheats[CHEAT_NO_COLLISION_WITH_CARS].activated = tc;

                                        if (ptr_to_vehicle->have_we_collided) {
                                            vehicle[j].terrain_risk = 180;
                                            rocket[i].car_id = j;
                                            collision = 1;
                                            if (vehicle[j].hit_by_rocket == 0) {
                                                vehicle[j].hit_by_rocket = 7;
                                            }
                                            if (j < 18) {
                                                vehicle[j].linear_velocity.x += rocket[i].dir.x / 4.0f;
                                                vehicle[j].linear_velocity.y += rocket[i].dir.y / 4.0f + 0.3f;
                                                vehicle[j].linear_velocity.z += rocket[i].dir.z / 4.0f;
                                            } else if (j < 49) {
                                                vehicle[j].linear_velocity.x += rocket[i].dir.x;
                                                vehicle[j].linear_velocity.y += rocket[i].dir.y + 0.4f;
                                                vehicle[j].linear_velocity.z += rocket[i].dir.z;
                                                if (vehicle[j].flashing == 0) {
                                                    vehicle[j].flashing = 128;
                                                }
                                                vehicle[j].lives = 0;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        j = vehicle[j].next_links[j1];
                    }
                    if (collision && rocket[i].type == 0) {
                        rocket[i].type = 1;
                        rocket[i].timer = 120;
                    }
                }

                for (j = 0; j < 16; j++) {
                    if (SCRIPT_specialworldobject[j].id >= 0 && !SCRIPT_specialworldobject[j].hit
                            && SCRIPT_specialworldobject[j].hit_by_rocket == 0) {
                        dx = rocket[i].pos.x - SCRIPT_specialworldobject[j].mtx._30;
                        dz = rocket[i].pos.z - SCRIPT_specialworldobject[j].mtx._32;
                        d = dx * dx + dz * dz;
                        if (collide * collide * 4 > d) {
                            SCRIPT_specialworldobject[j].hit_by_rocket = 1;
                            if (rocket[i].type == 0) {
                                rocket[i].type = 1;
                                rocket[i].timer = 120;
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
================
ROCKET_display

Draws the rockets in the air, each with its trail, and starts the effect of those that explode.
================
*/
void ROCKET_display(void)
{
    int i;
    NUMTX mat;
    NUVEC scale;
    float dx;
    float dy;
    float dz;

    if (rockets_enabled == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (rocket[i].timer) {
            scale.x = 4.0f;
            scale.y = 4.0f;
            scale.z = 4.0f;
            mat = numtx_identity;
            NuMtxSetScale(&mat, &scale);
            NuMtxRotateY(&mat, rocket[i].ang);
            NuMtxTranslate(&mat, &rocket[i].pos);
            dx = rocket[i].pos.x;
            dy = rocket[i].pos.y;
            dz = rocket[i].pos.z;
            if (rocket[i].type == 1) {
                EFFECTS_trigger(dx, dy, dz, 1);
            } else {
                EFFECTS_trigger(dx, dy, dz, 0);
            }

            if (rocket[i].type != 1) {
                NUVEC amb_light = { 1.0f, 1.0f, 1.0f };

                NuRndrSetAmbientLight(&amb_light);
                DRAW_SpecialObject(&special_obj_objptr[2], &mat);
            }
        }
    }
}
