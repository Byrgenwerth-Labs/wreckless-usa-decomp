// control.c -- what the players do to their vehicles with the controllers

#include "common.h"

float temp_3 = 0.00065f;
NUPAD *pad1;
float ideal_angle;
float diff_in_angle;
float speed;

/*
================
CONTROL_Apply_Player_Controls_To_Vehicle

Turns the state of a controller into thrust, handbrake and steering of a vehicle. Cross accelerates, square
brakes and then reverses, and triangle only brakes. The vehicle with the template DRIVER is a person on foot: that
one walks to where the left stick points, seen from the camera, and jumps with cross. With one player and the cheat
for it, triangle lets the driver get out of a car that hardly moves: the driver appears as vehicle 1 and changes
places with vehicle 0. CAR_Generate_Collisions_Forces_Between_Two_Cars lets the driver get into another car. The
cheat CHEAT_FISH_EYE turns the steering around.
================
*/
void CONTROL_Apply_Player_Controls_To_Vehicle(VEHICLE_TYPE *ptr_to_vehicle, NUPAD *pad)
{
    int tgv;
    float brakereverse;
    float thrust_method_1 = 0.0f;
    float thrust_method_2 = 0.0f;
    NUVEC temp_pos;
    NUVEC temp_rot;

    ptr_to_vehicle->car_thrust = 0.0f;
    ptr_to_vehicle->handbrake = 0.0f;
    ptr_to_vehicle->top_speed_multiplier = 1.0f;

    tgv = 0;
    brakereverse = pad->r_algpad_l;
    if (pad->r_algpad_u > pad->r_algpad_l) {
        tgv = 1;
        if (ptr_to_vehicle->brake_light_count < 10 && pad->r_algpad_d == 0 && paused == 0) {
            ptr_to_vehicle->brake_light_count++;
        }
        if (ptr_to_vehicle->car_is_braking || ptr_to_vehicle->reversing == 0) {
            brakereverse = pad->r_algpad_u;
        }
        if (ptr_to_vehicle->reversing) {
            brakereverse = -pad->r_algpad_u;
        }
    }

    thrust_method_1 = 0.0f;
    thrust_method_2 = 0.0f;
    thrust_method_2 += pad->r_algpad_d * ptr_to_vehicle->ctemplate->CONSTANT_CAR_THRUST / 256.0f;
    if (pad->r_algpad_d) {
        thrust_method_1 += ptr_to_vehicle->ctemplate->CONSTANT_CAR_THRUST;
    } else {
        ptr_to_vehicle->car_thrust_both = 0;
        thrust_method_2 -= brakereverse * ptr_to_vehicle->ctemplate->CONSTANT_CAR_THRUST / 256.0f;
    }

    if (pad->r_algpad_d && brakereverse != 0.0f) {
        ptr_to_vehicle->car_thrust_both = 90;
    } else if (ptr_to_vehicle->car_thrust_both) {
        ptr_to_vehicle->car_thrust_both--;
    }

    if (NuFabs(thrust_method_2) > NuFabs(thrust_method_1)) {
        ptr_to_vehicle->car_thrust = thrust_method_2;
    } else {
        ptr_to_vehicle->car_thrust = thrust_method_1 * 0.67f + thrust_method_2 * 0.33f;
    }

    ptr_to_vehicle->steering_amount = (pad->l_alg_x - 128) * ptr_to_vehicle->ctemplate->MAX_STEERING / 128.0f;
    ptr_to_vehicle->steering_amount *= NuFsqrt(NuFabs(ptr_to_vehicle->steering_amount));
    ptr_to_vehicle->steering_amount /= NuFsqrt(ptr_to_vehicle->ctemplate->MAX_STEERING);

    on_foot_now = 0;
    if (ptr_to_vehicle->ctemplate == &car_template[DRIVER]) {
        on_foot_now = 1;
        if (pad->r_algpad_d > 50 && ptr_to_vehicle->wheel[FRONT_LEFT].old_travel < 2.0f) {
            ptr_to_vehicle->linear_velocity.y += pad->r_algpad_d * temp_3;
        }

        ideal_angle = NuAtan2D(pad->l_alg_x - 128, 128 - pad->l_alg_y);
        speed = NuFsqrt((float) (pad->l_alg_x - 128) * (pad->l_alg_x - 128)
                + (float) (pad->l_alg_y - 128) * (pad->l_alg_y - 128));

        ptr_to_vehicle->car_thrust = speed * ptr_to_vehicle->ctemplate->CONSTANT_CAR_THRUST / 181.0f;
        if (speed < 32.0f) {
            ptr_to_vehicle->car_thrust = 0.0f;
            ptr_to_vehicle->handbrake = 1.0f;
        } else {
            ptr_to_vehicle->handbrake = 0.0f;
        }

        ideal_angle += camera_1.rot.y;

        CAR_Set_Car_Euler_Rotation_From_Matrix(ptr_to_vehicle);

        diff_in_angle = ptr_to_vehicle->rot.y - (ideal_angle + 0x8000);

        while (diff_in_angle < -0x8000) {
            diff_in_angle += 0x10000;
        }
        while (diff_in_angle >= 0x8000) {
            diff_in_angle -= 0x10000;
        }
        if (diff_in_angle < 0.0f) {
            ptr_to_vehicle->steering_amount = ptr_to_vehicle->ctemplate->MAX_STEERING * 0x8000 / 0x8000;
        }
        if (diff_in_angle > 0.0f) {
            ptr_to_vehicle->steering_amount = ptr_to_vehicle->ctemplate->MAX_STEERING * -0x8000 / 0x8000;
        }

        if (diff_in_angle < -20000.0f || diff_in_angle > 20000.0f) {
            ptr_to_vehicle->car_thrust = -ptr_to_vehicle->car_thrust;
            ptr_to_vehicle->steering_amount = -ptr_to_vehicle->steering_amount;
        }
    }

    if (get_out_timer) {
        get_out_timer--;
    }

    if (cheats[CHEAT_GET_OUT_AND_HIGHJACK].activated == 1 && pad0->r_algpad_u > 24 && TWO_PLAYER == 0
            && vehicle[0].ctemplate != &car_template[DRIVER] && get_out_timer == 0) {
        if (vehicle[0].speed < 0.5) {
            vehicle[0].handbrake = 1.0f;

            temp_pos = vehicle[0].pos;
            CAR_Set_Car_Euler_Rotation_From_Matrix(&vehicle[0]);
            temp_rot = vehicle[0].rot;
            VEH_destroy_box_link(0);
            VEH_destroy_box_link(1);
            VEH_remove_from_sort(0);
            VEH_remove_from_sort(1);
            CAR_Init_A_Vehicle_Structure(&vehicle[1], DRIVER, &temp_pos, &temp_rot, 10000.0f);

            CAR_Swap_Car_Details(&vehicle[0], &vehicle[1]);
            get_out_timer = 120;
        } else {
            ptr_to_vehicle->handbrake = 0.25f;
        }
    }

    if (tgv && ptr_to_vehicle->reversing && ptr_to_vehicle->car_thrust < 0.0f) {
        ptr_to_vehicle->car_thrust = 0.0f;
    }

    if (cheats[CHEAT_FISH_EYE].activated == 1) {
        ptr_to_vehicle->steering_amount = -ptr_to_vehicle->steering_amount;
    }
}

/*
================
CONTROL_Apply_AI_Controls_To_Vehicle

Takes the thrust and the steering away from a vehicle. Nothing calls it.
================
*/
void CONTROL_Apply_AI_Controls_To_Vehicle(VEHICLE_TYPE *ptr_to_vehicle)
{
    ptr_to_vehicle->car_thrust = 0.0f;
    ptr_to_vehicle->steering_amount = 0.0f;
}

/*
================
CONTROL_TheCarAtStartOfGame

Does nothing, and nothing calls it.
================
*/
void CONTROL_TheCarAtStartOfGame(void)
{
}

/*
================
CONTROL_ReadAllPSPads

Makes up the analogue values that the game reads from the digital buttons: left and right count as the stick's
end positions, and on the three types of controllers whose buttons don't measure how hard they are pressed (0x73
DualShock, 0x53 analogue joystick, 0x41 digital), a pressed button counts as pressed all the way. The second
controller is only looked at with two players.
================
*/
void CONTROL_ReadAllPSPads(void)
{
    if (pad0->paddata & SCE_PADLleft) {
        pad0->l_alg_x = 0;
    }
    if (pad0->paddata & SCE_PADLright) {
        pad0->l_alg_x = 255;
    }

    if ((pad0->id == 7 && pad0->read_id == 0x73) || (pad0->id == 5 && pad0->read_id == 0x53)
            || (pad0->id == 4 && pad0->read_id == 0x41)) {
        if (pad0->paddata & SCE_PADRdown) {
            pad0->r_algpad_d = 255;
        }
        if (pad0->paddata & SCE_PADRleft) {
            pad0->r_algpad_l = 255;
        }
        if (pad0->paddata & SCE_PADRup) {
            pad0->r_algpad_u = 255;
        }
        if (pad0->paddata & SCE_PADR1) {
            pad0->r1_alg = 255;
        }
        if (pad0->paddata & SCE_PADL1) {
            pad0->l1_alg = 255;
        }
    }

    if (TWO_PLAYER) {
        if (pad1->paddata & SCE_PADLleft) {
            pad1->l_alg_x = 0;
        }
        if (pad1->paddata & SCE_PADLright) {
            pad1->l_alg_x = 255;
        }

        if ((pad1->id == 7 && pad1->read_id == 0x73) || (pad1->id == 5 && pad1->read_id == 0x53)
                || (pad1->id == 4 && pad1->read_id == 0x41)) {
            if (pad1->paddata & SCE_PADRdown) {
                pad1->r_algpad_d = 255;
            }
            if (pad1->paddata & SCE_PADRleft) {
                pad1->r_algpad_l = 255;
            }
            if (pad1->paddata & SCE_PADRup) {
                pad1->r_algpad_u = 255;
            }
            if (pad1->paddata & SCE_PADR1) {
                pad1->r1_alg = 255;
            }
            if (pad1->paddata & SCE_PADL1) {
                pad1->l1_alg = 255;
            }
        }
    }
}
