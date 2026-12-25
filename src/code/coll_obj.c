// coll_obj.c -- collisions of cars and rockets with the street objects that can be knocked over

#include "common.h"

short animation_to_play_1 = 1;
short animation_to_play_2 = 1;
short animation_to_play_3 = 1;
float car_speed;
short number_of_terrain_pieces_in_city;
short number_of_total_specials_in_scene;
short hit_something_start_particle;
NUVEC particle_position;
unsigned short COL_global_id;

/*
================
COLL_OBJ_DetectCollisionWithObject

Finds out whether a vehicle has reached one of the objects of type object_id that aren't checked every frame.
The first one within the type's distance_for_impact is marked as touched, and 1 is returned; 0 means that
there is none. The limit is compared with the square of the distance.
================
*/
short COLL_OBJ_DetectCollisionWithObject(short vehicle_number, short object_id)
{
    int i;
    int k;
    int start;
    int end;
    COLLIDE_OBJECT_TYPE *ptr_to_collide_object;
    NUVEC vector;
    NUVEC position_of_object;
    NUVEC car_pos;
    float distance_to_car;
    float distance;

    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        start = index_to_collide_object[i][object_id][0];
        end = index_to_collide_object[i][object_id][1];

        ptr_to_collide_object = &collide_object_data[start];
        car_pos = vehicle[vehicle_number].pos;

        for (k = start; k <= end; k++) {
            if (ptr_to_collide_object->every_frame_check_collide == 0) {
                position_of_object.x = ptr_to_collide_object->mtx._30;
                position_of_object.y = ptr_to_collide_object->mtx._31;
                position_of_object.z = ptr_to_collide_object->mtx._32;

                vector.x = car_pos.x - position_of_object.x;
                vector.y = car_pos.y - position_of_object.y;
                vector.z = car_pos.z - position_of_object.z;
                distance = control_object[object_id].distance_for_impact;

                distance_to_car = NuVecMagSqr(&vector);

                if (distance_to_car < distance) {
                    if (ptr_to_collide_object->terrain_number != collide_in_view[0]
                            && ptr_to_collide_object->terrain_number != collide_in_view[1]
                            && ptr_to_collide_object->terrain_number != collide_in_view[2]) {
                        // behind the end of the animation: nobody is there to see it
                        ptr_to_collide_object->current_frame = 5000.0f;
                    }
                    ptr_to_collide_object->every_frame_check_collide = 1;
                    ptr_to_collide_object->contact = 1;

                    return 1;
                }
            }

            ptr_to_collide_object++;
        }
    }

    return 0;
}

/*
================
COLL_OBJ_get_box_cars_for_collision

Tests an object against all vehicles in its box of the map (32 units wide; x and z are a position in the
world), and against the rockets that fly or have just exploded, which count as vehicles 54 to 57.
================
*/
void COLL_OBJ_get_box_cars_for_collision(int x, int z, COLLIDE_OBJECT_TYPE *ptr_to_object, short id)
{
    int bn;
    int bx;
    int bz;
    int cn;
    int ind1;
    short object_type;
    int i;

    bx = (x >> 5) & 0x7F;
    bz = (z >> 5) & 0x7F;
    bn = bx + bz * 128;

    object_type = ptr_to_object->object_type;
    if (VEH_box_array[bn]) {
        bn = VEH_box_array[bn];
        // a link is the vehicle's number * 4, plus the corner of the vehicle, plus 1; 0 ends the list
        cn = (bn - 1) >> 2;
        ind1 = (bn - 1) & 3;

        while (bn) {
            COLL_OBJ_collide(&vehicle[cn], object_type, ptr_to_object, cn, id);

            bn = vehicle[cn].next_links[ind1];
            cn = (bn - 1) >> 2;
            ind1 = (bn - 1) & 3;
        }
    }

    for (i = 0; i < 4; i++) {
        if (rocket[i].timer && rocket[i].radius) {
            COLL_OBJ_collide(NULL, object_type, ptr_to_object, i + 54, id);
        }
    }
}

/*
================
COLL_OBJ_collide

Lets a vehicle, or a rocket (vehicle_number 54 to 57, where vehicle_ptr isn't used), hit an object if the object
lies in the vehicle's bounds and is near enough. Starts the sound and the debris that belong to the object type
and lets the player's controller vibrate, notes what was hit for the dim sum missions, and chooses the object's
animation, for some types by the direction in which the first player's car moves. Objects of types 0 to 6 have
no animation but take over the speed of the vehicle.
================
*/
void COLL_OBJ_collide(VEHICLE_TYPE *vehicle_ptr, short object_type, COLLIDE_OBJECT_TYPE *ptr_to_collide_object,
        short vehicle_number, short id)
{
    NUVEC vector;
    NUVEC position_of_object;
    short distance;
    float distance_to_car;
    float temp_car_rotation;
    NUVEC car_pos;
    NUVEC linear_velocity;
    int debris;
    int debris2;
    int rocketb;
    float dmul;
    int rn;

    position_of_object.x = ptr_to_collide_object->mtx._30;
    position_of_object.y = ptr_to_collide_object->mtx._31;
    position_of_object.z = ptr_to_collide_object->mtx._32;

    if (vehicle_number < 54) {
        car_pos = vehicle_ptr->pos;
        linear_velocity = vehicle_ptr->linear_velocity;
        dmul = 1.0f;
        rn = 0;
    } else {
        rn = vehicle_number - 53;
        car_pos = rocket[rn - 1].pos;

        linear_velocity.x = 0.0f;
        linear_velocity.y = 0.0f;
        linear_velocity.z = 0.0f;
        dmul = rocket[rn - 1].radius / 3.0f;
    }

    if (position_of_object.x > car_bound_collide[vehicle_number][0].x
            && position_of_object.x < car_bound_collide[vehicle_number][1].x
            && position_of_object.z < car_bound_collide[vehicle_number][0].z
            && position_of_object.z > car_bound_collide[vehicle_number][1].z) {
        vector.x = car_pos.x - position_of_object.x;
        vector.y = car_pos.y - position_of_object.y;
        vector.z = car_pos.z - position_of_object.z;
        distance = dmul * control_object[object_type].distance_for_impact;
        distance_to_car = NuVecMagSqr(&vector);

        if (distance > distance_to_car) {
            unsigned int temp;

            temp = id + (COL_global_id << 16);
            ptr_to_collide_object->global_id = COL_global_id++;
            // changes nothing: COL_global_id is an unsigned short
            COL_global_id &= 0xFFFF;
            if (COL_global_id > 65534) {
                COL_global_id = 0;
            }
            debris = 0;
            debris2 = 0;
            rocketb = 0;

            if (vehicle_number == 0) {
                game_collides_hit++;
                small_motor = 7;
            }
            if (vehicle_number == 1 && TWO_PLAYER) {
                small_motor2 = 7;
            }

            // the sound of the type; its debris, as EFFECTS_coll_debris takes it, or -1 for an explosion; and rocketb,
            // which stops a rocket unless it is 0: 2, 4 and 6 stand for the three kinds of dim sum stalls
            switch (object_type) {
            case 0:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_fence = temp;
                break;
            case 1:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_fence = temp;
                break;
            case 2:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_fence = temp;
                break;
            case 3:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_fence = temp;
                break;
            case 4:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_fence = temp;
                break;
            case 6:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            case 7:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_small_glass = temp;
                break;
            case 8:
                rocketb = 1;
                debris = 0x40000C;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            case 9:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_traffic_cone = temp;
                break;
            case 10:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_crate = temp;
                break;
            case 11:
                debris = 0x40000C;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            case 12:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_traffic_cone = temp;
                break;
            case 13:
                rocketb = 1;
                debris = 0x40000A;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 14:
                rocketb = 1;
                debris = 12;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_table = temp;
                break;
            case 15:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 16:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_drum_can = temp;
                break;
            case 17:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_drum_can = temp;
                break;
            case 18:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 19:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 20:
                rocketb = 1;
                debris = 0x40000A;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_post = temp;
                break;
            case 21:
                rocketb = 1;
                debris = 10;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            case 22:
                rocketb = 1;
                debris = 0x40000C;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            case 23:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 24:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 25:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_small_glass = temp;
                break;
            case 26:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_small_glass = temp;
                break;
            case 27:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_small_glass = temp;
                break;
            case 28:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 29:
                rocketb = 1;
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 30:
                rocketb = 2;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 31:
                rocketb = 4;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 32:
                rocketb = 6;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 33:
                rocketb = 2;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 34:
                rocketb = 4;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 35:
                rocketb = 6;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 0x40000B;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_street_stall = temp;
                break;
            case 36:
                rocketb = 1;
                debris = 10;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_stone_wall = temp;
                break;
            case 37:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_2 = temp;
                debris = 8;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_traffic_cone = temp;
                break;
            case 38:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_2 = temp;
                debris = 8;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 52:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_2 = temp;
                debris = 8;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 53:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_2 = temp;
                debris = 8;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 39:
                rocketb = 1;
                debris = 0x400018;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 40:
                rocketb = 1;
                debris = 0x400018;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 41:
                rocketb = 1;
                debris = 0x400018;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_shutter = temp;
                break;
            case 47:
                debris = 0x1000012;
                debris2 = 0x800011;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_large_glass = temp;
                break;
            case 48:
                debris = 0x1000012;
                debris2 = 0x800011;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_large_glass = temp;
                break;
            case 49:
                debris = 0x1000012;
                debris2 = 0x800011;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_large_glass = temp;
                break;
            case 50:
                debris = 0x1000012;
                debris2 = 0x800011;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_large_glass = temp;
                break;
            case 46:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 54:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 55:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_iron_prop = temp;
                break;
            case 57:
                rocketb = 1;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_1 = temp;
                debris = 11;
                break;
            case 56:
                rocketb = 1;
                debris = -1;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_stone_wall = temp;
                break;
            default:
                debris = 0;
                Wreckless_Sound.Collision.Fire_And_Forget.play_collision_cardboard = temp;
                break;
            }

            if (debris) {
                if (debris == -1) {
                    ROCKET_explosion(ptr_to_collide_object, object_type);
                } else {
                    EFFECTS_coll_debris(debris, position_of_object.x, position_of_object.y, position_of_object.z);
                    if (debris2) {
                        EFFECTS_coll_debris(debris2, position_of_object.x, position_of_object.y, position_of_object.z);
                    }
                }
            }
            if (rn) {
                rocket[rn - 1].debris_hit |= rocketb;
            } else {
                if (rocketb && collide_dim_sums) {
                    if (vehicle_number == 0) {
                        dimsumhit_player = rocketb;
                    } else {
                        if (vehicle_number == yakuza[0].num) {
                            dimsumhit_yakuza = rocketb;
                        }
                    }
                }
            }

            switch (object_type) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                hit_something_start_particle = 1;
                particle_position = position_of_object;

                ptr_to_collide_object->contact = 1;

                ptr_to_collide_object->linear_velocity.x = linear_velocity.x * 1.3f;
                ptr_to_collide_object->linear_velocity.y = linear_velocity.y * 1.3f;
                ptr_to_collide_object->linear_velocity.z = linear_velocity.z * 1.3f;
                break;
            default:
                hit_something_start_particle = 1;
                particle_position = position_of_object;

                ptr_to_collide_object->contact = 1;

                if (control_object[object_type].number_of_special_animations == 2) {
                    if (animation_to_play_2 >= 2) {
                        animation_to_play_2 = 0;
                    }
                    animation_to_play_2++;

                    ptr_to_collide_object->animation_to_play = animation_to_play_2;
                    ptr_to_collide_object->current_frame = control_object[ptr_to_collide_object->object_type]
                            .animations_frames[animation_to_play_2 - 1][0];
                } else {
                    if (control_object[object_type].number_of_special_animations == 3) {
                        if (car_speed < 0.75f) {
                            // BUG: the object itself isn't given the animation, so that its animation_to_play stays 0
                            animation_to_play_1 = 3;
                        } else {
                            if (animation_to_play_2 >= 2) {
                                animation_to_play_2 = 0;
                            }
                            animation_to_play_2++;

                            ptr_to_collide_object->animation_to_play = animation_to_play_2;
                            ptr_to_collide_object->current_frame = control_object[ptr_to_collide_object->object_type]
                                    .animations_frames[animation_to_play_2 - 1][0];
                        }
                    } else {
                        if (control_object[object_type].number_of_special_animations == 4) {
                            temp_car_rotation = linear_velocity_angle - ptr_to_collide_object->y_rotation;
                            while (temp_car_rotation > 0xFFFF) {
                                temp_car_rotation -= 0xFFFF;
                            }
                            while (temp_car_rotation < 0.0f) {
                                temp_car_rotation += 0xFFFF;
                            }
                            if (temp_car_rotation > 0xE000 || temp_car_rotation <= 0x2000) {
                                animation_to_play_3 = 2;
                            }
                            if (temp_car_rotation > 0x2000 && temp_car_rotation <= 0x6000) {
                                animation_to_play_3 = 3;
                            }
                            if (temp_car_rotation > 0x6000 && temp_car_rotation <= 0xA000) {
                                animation_to_play_3 = 4;
                            }
                            if (temp_car_rotation > 0xA000 && temp_car_rotation <= 0xE000) {
                                animation_to_play_3 = 1;
                            }
                            ptr_to_collide_object->animation_to_play = animation_to_play_3;
                            ptr_to_collide_object->current_frame = control_object[ptr_to_collide_object->object_type]
                                    .animations_frames[animation_to_play_3 - 1][0];
                        } else {
                            if (control_object[object_type].number_of_special_animations == 5) {
                                if (car_speed < 0.75f) {
                                    animation_to_play_1 = 5;
                                } else {
                                    temp_car_rotation = linear_velocity_angle - ptr_to_collide_object->y_rotation;
                                    while (temp_car_rotation > 0xFFFF) {
                                        temp_car_rotation -= 0xFFFF;
                                    }
                                    while (temp_car_rotation < 0.0f) {
                                        temp_car_rotation += 0xFFFF;
                                    }
                                    if (temp_car_rotation > 0xE000 || temp_car_rotation <= 0x2000) {
                                        animation_to_play_1 = 2;
                                    }
                                    if (temp_car_rotation > 0x2000 && temp_car_rotation <= 0x6000) {
                                        animation_to_play_1 = 3;
                                    }
                                    if (temp_car_rotation > 0x6000 && temp_car_rotation <= 0xA000) {
                                        animation_to_play_1 = 4;
                                    }
                                    if (temp_car_rotation > 0xA000 && temp_car_rotation <= 0xE000) {
                                        animation_to_play_1 = 1;
                                    }
                                }

                                ptr_to_collide_object->animation_to_play = animation_to_play_1;
                                ptr_to_collide_object->current_frame =
                                        control_object[ptr_to_collide_object->object_type]
                                        .animations_frames[animation_to_play_1 - 1][0];
                            }
                        }
                    }
                }

                break;
            }
        }
    }
}

/*
================
COLL_OBJ_MoveObject

Moves an object that was knocked away in x and z, and slows it down by a quarter. It has reached its final
position when it is slow. Nothing calls it.
================
*/
void COLL_OBJ_MoveObject(COLLIDE_OBJECT_TYPE *object)
{
    object->linear_velocity.x *= 0.75f;
    object->linear_velocity.y *= 0.75f;
    object->linear_velocity.z *= 0.75f;

    object->mtx._30 += object->linear_velocity.x;
    object->mtx._32 += object->linear_velocity.z;

    // BUG: a speed below zero always counts as slow
    if (object->linear_velocity.x < 1.0f && object->linear_velocity.z < 1.0f) {
        object->reached_final_position = 1;
    }
}
