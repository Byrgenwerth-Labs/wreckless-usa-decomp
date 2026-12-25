// camera.c -- the cameras: camera_1 follows the first car, camera_3 shows the replay

#include "common.h"

short do_we_call_camera_general_fnt = 1;
float fov_photo = 0.75f;
short pause_for_shutters = 0;
short increment_sutters = 0;
u_char last_type_of_cam = 100;    // 100 is none
u_char last_camera_type = 100;
float nudge_down = 5.5f;
float norman_camera_distance = 22.0f;
float fov_ratio = 0.00045f;
float percent_of_spline = 0.0f;
float fov_ratio_spline = 1.0f;
NUVEC actual_amount_from_vel = { 0.0f };
// which cars each view follows and looks at, as camera_settings has them before multi.c changes them
BACKUP_CAM camera_settings_backup_ptrs[17] = {
    { vehicle, &vehicle[1] },
    { vehicle, &vehicle[1] },
    { vehicle, &vehicle[1] },
    { vehicle, &vehicle[1] },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, vehicle },
    { vehicle, &test_target }
};
// the views of CAMERA_General
CAMERA_PARAMETERS camera_settings[17] = {
    {    // TWO_PLAYER_CAMERA
        vehicle, { 0.0f, 5.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 1.0f, 0,
        &vehicle[1], { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.75f, 0.0f }
    },
    {    // TWO_PLAYER_CAMERA2
        vehicle, { 0.0f, 0.0f, 2.5f }, { 0.0f, 12.0f, 0.0f }, 30.0f, 10.0f, { 0.25f, 0.25f, 0.25f }, 1.0f, 0,
        &vehicle[1], { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0.0f, 0.0f, 0.0f, { 0.85f, 0.85f, 0.85f },
        { 0.25f, 0.25f, 0.25f }
    },
    {    // TWO_PLAYER_CAMERA_BUS
        vehicle, { 0.0f, 0.0f, 2.5f }, { 0.0f, 12.0f, 0.0f }, 30.0f, 10.0f, { 0.25f, 0.25f, 0.25f }, 1.0f, 0,
        &vehicle[1], { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0.0f, 0.0f, 0.0f, { 0.85f, 0.85f, 0.85f },
        { 0.25f, 0.25f, 0.25f }
    },
    {    // TWO_PLAYER_CAMERA_SWITCH
        vehicle, { 0.0f, 0.0f, 2.5f }, { 0.0f, 18.0f, 0.0f }, 30.0f, 10.0f, { 0.25f, 0.95f, 0.25f }, 1.0f, 0,
        &vehicle[1], { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0.0f, 0.0f, 0.0f, { 0.85f, 0.85f, 0.85f },
        { 0.25f, 0.25f, 0.25f }
    },
    {    // FLOAT_CAM_LOW
        vehicle, { 0.0f, 0.0f, 0.0f }, { 0.0f, 5.0f, 0.0f }, 30.0f, 10.0f, { 0.5f, 0.5f, 0.5f }, 0.035f, 1,
        vehicle, { 0.0f, 2.0f, -6.0f }, { 0.0f, 0.0f, 0.0f }, 0, 14.0f, 4.5f, 10.0f, { 0.85f, 0.85f, 0.85f },
        { 0.5f, 0.5f, 0.5f }
    },
    {    // FLOAT_CAM_TARGET_LOW
        vehicle, { 0.0f, 9.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 20.0f, { 0.75f, 0.95f, 0.75f }, 0.25f, 1,
        vehicle, { 0.0f, 5.0f, -10.0f }, { 0.75f, 0.75f, 0.75f }, 0, 10.0f, 5.0f, 2.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // FLOAT_CAM_HIGH
        vehicle, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 45.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.0f, 1,
        vehicle, { 0.0f, 5.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, 0, 17.0f, 5.0f, 2.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // FLOAT_CAM_TARGET_HIGH
        vehicle, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 45.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.25f, 1,
        vehicle, { 0.0f, 5.0f, -10.0f }, { 0.75f, 0.75f, 0.75f }, 0, 17.0f, 5.0f, 2.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // BONNET_CAM
        vehicle, { 0.0f, 3.5f, -6.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, vehicle,
        { 0.0f, -3.0f, -100.0f }, { 0.0f, 0.0f, 0.0f }, 1, 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }
    },
    {    // RIGHT_FRONT_WHEEL_CAM
        vehicle, { -5.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, vehicle,
        { 0.0f, 0.0f, -100.0f }, { 0.75f, 0.75f, 0.75f }, 0, 0.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // RIGHT_REAR_WHEEL_CAM
        vehicle, { -5.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, vehicle,
        { 0.0f, 0.0f, 100.0f }, { 0.75f, 0.75f, 0.75f }, 0, 0.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // LEFT_FRONT_WHEEL_CAM
        vehicle, { 5.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, vehicle,
        { 0.0f, 0.0f, -100.0f }, { 0.75f, 0.75f, 0.75f }, 0, 0.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // LEFT_REAR_WHEEL_CAM
        vehicle, { 5.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0, vehicle,
        { 0.0f, 0.0f, 100.0f }, { 0.75f, 0.75f, 0.75f }, 0, 0.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // FACING_CAR_CAM
        vehicle, { 0.0f, 5.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 30.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.5f, 1,
        vehicle, { 0.0f, 0.0f, 10.0f }, { 0.75f, 0.75f, 0.75f }, 0, 9.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // SIDE_TRACK_LEFT
        vehicle, { 0.0f, 8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 25.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.5f, 1,
        vehicle, { 25.0f, 0.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, 0, 8.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // SIDE_TRACK_RIGHT
        vehicle, { 0.0f, 8.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 25.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.5f, 1,
        vehicle, { -25.0f, 0.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, 0, 8.0f, 0.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    },
    {    // TARGET_CAM
        vehicle, { 0.0f, 5.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 25.0f, 0.0f, { 0.75f, 0.95f, 0.75f }, 0.5f, 1,
        &test_target, { 0.0f, 0.0f, 0.0f }, { 0.75f, 0.75f, 0.75f }, 0, 5.0f, 10.0f, 0.0f, { 0.75f, 0.75f, 0.75f },
        { 0.75f, 0.75f, 0.75f }
    }
};
NUVEC camera_starting_position;
NUVEC camera_starting_rotation;
float ideal_camera[6];    // what camera_1 is moving to: x, y, z and the angles around them
REPLAY_CAMERA_BOXES replay_camera_boxes[83];
NUVEC actual_rotation;
float difference_1;
float x_float_cam;
float y_float_cam;
float z_float_cam;
int CAMERA_start_up_last_value;
float glob_camera_distance;
VEHICLE_TYPE test_target;
NUVEC ideal_target;
NUVEC target;
float lin_vel_multiple;
float zoom_speed;
float distance;
float camera_distance_from_car;
int cam_speed_to_back_of_car;
short damping_effect;
float distance_to_cam_damped;
float camera_height_above_ground;
float camera_height_above_car;
float last_terrain_height;
float terrain_height;
float horiz_speed;
float cam_speed;
float ideal_fov_ratio;
NUVEC spline_cam[2];
float distance_of_car_from_start_of_spline;
float distance_of_car_to_cam;
float ideal_fov;
NUVEC camera_interest;
NUVEC target_position;
int contact_with_wall;
short replay_box_no;
short replay_box_no_old;
short hit_wall_counter;

/*
================
CAMERA_Init

Sets camera_1 and everything the cameras remember to their starting values. The lens comes from
zero_dummy_camera, except that the view reaches 40000.
================
*/
void CAMERA_Init(void)
{
    camera_1.pos.x = 0.0f;
    camera_1.pos.y = 0.0f;
    camera_1.pos.z = 0.0f;
    camera_1.rot.x = 0.0f;
    camera_1.rot.y = 0.0f;
    camera_1.rot.z = 0.0f;
    camera_1.nu_camera->aspect = zero_dummy_camera.nu_camera->aspect;
    camera_1.nu_camera->farclip = 40000.0f;
    camera_1.nu_camera->fov = zero_dummy_camera.nu_camera->fov;
    camera_1.nu_camera->mtx = zero_dummy_camera.nu_camera->mtx;
    camera_1.nu_camera->nearclip = zero_dummy_camera.nu_camera->nearclip;
    camera_1.nu_camera->portalnearclip = zero_dummy_camera.nu_camera->portalnearclip;
    camera_1.nu_camera->scale = zero_dummy_camera.nu_camera->scale;
    camera_1.pad = zero_dummy_camera.pad;

    do_we_call_camera_general_fnt = 1;
    x_float_cam = 0.0f;
    y_float_cam = 0.0f;
    z_float_cam = 0.0f;
    camera_starting_position.x = 0.0f;
    camera_starting_position.y = 0.0f;
    camera_starting_position.z = 0.0f;
    camera_starting_rotation.x = 0.0f;
    camera_starting_rotation.y = 0.0f;
    camera_starting_rotation.z = 0.0f;
    camera_clock = 0;
    current_terrain = 0;
    last_type_of_cam = 100;
    last_camera_type = 100;
    glob_camera_distance = 0.0f;
    ideal_camera[0] = 0.0f;
    ideal_camera[1] = 0.0f;
    ideal_camera[2] = 0.0f;
    ideal_camera[3] = 0.0f;
    ideal_camera[4] = 0.0f;
    ideal_camera[5] = 0.0f;
    ideal_target.x = 0.0f;
    ideal_target.y = 0.0f;
    ideal_target.z = 0.0f;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 0.0f;
    lin_vel_multiple = 0.0f;
    norman_camera_distance = 22.0f;
    zoom_speed = 0.0f;
    distance = 0.0f;
    camera_distance_from_car = 0.0f;
    cam_speed_to_back_of_car = 0;
    damping_effect = 0;
    distance_to_cam_damped = 0.0f;
    camera_height_above_ground = 0.0f;
    camera_height_above_car = 0.0f;
    last_terrain_height = 0.0f;
    terrain_height = 0.0f;
    horiz_speed = 0.0f;
    cam_speed = 0.0f;
    fov_ratio = 0.00045f;
    ideal_fov_ratio = 0.0f;
    spline_cam[0].x = 0.0f;
    spline_cam[0].y = 0.0f;
    spline_cam[0].z = 0.0f;
    spline_cam[1].x = 0.0f;
    spline_cam[1].y = 0.0f;
    spline_cam[1].z = 0.0f;
    percent_of_spline = 0.0f;
    distance_of_car_from_start_of_spline = 0.0f;
    distance_of_car_to_cam = 0.0f;
    fov_ratio_spline = 1.0f;
    ideal_fov = 0.0f;
    camera_interest.x = 0.0f;
    camera_interest.y = 0.0f;
    camera_interest.z = 0.0f;
    target_position.x = 0.0f;
    target_position.y = 0.0f;
    target_position.z = 0.0f;
    contact_with_wall = 0;
    actual_amount_from_vel.x = 0.0f;
    actual_amount_from_vel.y = 0.0f;
    actual_amount_from_vel.z = 0.0f;
    replay_box_no = 0;
    replay_box_no_old = 0;
    hit_wall_counter = 0;
    actual_rotation.x = 0.0f;
    actual_rotation.y = 0.0f;
    actual_rotation.z = 0.0f;
    difference_1 = 0.0f;
    fov_photo = 0.75f;
    pause_for_shutters = 0;
    increment_sutters = 0;
    CAMERA_start_up_last_value = 0;
}

/*
================
CAMERA_General

Moves camera_1 one frame on with one of the views of camera_settings (TWO_PLAYER_CAMERA to TARGET_CAM). The
camera keeps its distance from the car, comes nearer when a wall stands between them, stays above the ground
if the view wants it, and looks at a target that runs ahead of the car the faster it is. Position and rotation
approach their aims by the view's damping. Does nothing while do_we_call_camera_general_fnt is 0.
================
*/
void CAMERA_General(u_char type_of_cam)
{
    VEHICLE_TYPE *original_vehicle;
    VEHICLE_TYPE *target_vehicle;
    NUVEC camera_ref_point;
    NUVEC around_car;
    NUVEC unit_vector;
    NUVEC target_offset;
    NUVEC position_next_to_car;
    NUVEC ideal_amount_from_vel;
    float keenness_to_camera_position;
    float modulus;
    float length;
    float multiplier_for_velocity;
    float minimum_camera_distance;
    float cam_height_above_ground;
    float cam_height_above_car;
    float camera_distance;
    NUVEC vector;
    NUVEC damping_amount_pos;
    NUVEC damping_amount_rot;
    NUVEC target_damping;
    NUVEC ideal_position_around_car;
    NUVEC camera_offset;
    NUVEC linear_velocity_damping;
    NUVEC temp_pos;
    float distance_of_wall;
    int hit_wall;

    distance_of_wall = 0.0f;

    if (do_we_call_camera_general_fnt == 0) {
        return;
    }

    test_target.pos.x = 872.0f;
    test_target.pos.y = 82.0f;
    test_target.pos.z = 7207.0f;

    cam_height_above_ground = camera_settings[type_of_cam].cam_height_above_ground;
    cam_height_above_car = camera_settings[type_of_cam].cam_height_above_car;
    damping_amount_pos = camera_settings[type_of_cam].damping;
    damping_amount_rot = camera_settings[type_of_cam].final_rotation_damping;
    target_damping = camera_settings[type_of_cam].target_damping;
    keenness_to_camera_position = camera_settings[type_of_cam].keenness_to_camera_position;
    camera_offset = camera_settings[type_of_cam].offset;
    original_vehicle = camera_settings[type_of_cam].origin;
    target_vehicle = camera_settings[type_of_cam].target_origin;
    multiplier_for_velocity = camera_settings[type_of_cam].multiplier_for_velocity;
    target_offset = camera_settings[type_of_cam].target_offset;
    minimum_camera_distance = camera_settings[type_of_cam].min_camera_distance;
    linear_velocity_damping = camera_settings[type_of_cam].damping_for_result_of_mult_for_vel;
    camera_distance = camera_settings[type_of_cam].ideal_camera_distance;

    // a new view begins behind the car and at its own distance
    if (last_type_of_cam != type_of_cam) {
        keenness_to_camera_position = 1.0f;

        glob_camera_distance = camera_settings[type_of_cam].ideal_camera_distance;
        last_type_of_cam = type_of_cam;
        camera_1.rot.z = 0.0f;
        ideal_camera[5] = 0.0f;
    }

    // the point that the distance is measured from: the car's place with the offset of the view
    NuVecMtxRotate(&ideal_position_around_car, &camera_offset, &original_vehicle->car_position_matrix);
    NuVecAdd(&camera_ref_point, &ideal_position_around_car, &original_vehicle->pos);

    camera_ref_point.y += original_vehicle->ctemplate->bounding_box[1].y - 5.0f;

    camera_ref_point.x += camera_settings[type_of_cam].abs_offset.x;
    camera_ref_point.y += camera_settings[type_of_cam].abs_offset.y;
    camera_ref_point.z += camera_settings[type_of_cam].abs_offset.z;

    // the target
    NuVecMtxRotate(&position_next_to_car, &target_offset, &target_vehicle->car_position_matrix);

    position_next_to_car.y += (original_vehicle->ctemplate->bounding_box[1].y - 5.0f) / 2.0f;

    ideal_target.x = target_vehicle->pos.x + position_next_to_car.x;
    ideal_target.y = target_vehicle->pos.y + position_next_to_car.y;
    ideal_target.z = target_vehicle->pos.z + position_next_to_car.z;

    target.x = target_damping.x * target.x + (1.0f - target_damping.x) * ideal_target.x;
    target.y = target_damping.y * target.y + (1.0f - target_damping.y) * ideal_target.y;
    target.z = target_damping.z * target.z + (1.0f - target_damping.z) * ideal_target.z;

    // the distance: shorter at once if there is a wall in between, and longer again by half a unit per frame
    vector.x = camera_1.pos.x - camera_ref_point.x;
    vector.y = camera_1.pos.y - camera_ref_point.y;
    vector.z = camera_1.pos.z - camera_ref_point.z;

    ShadNorm.x = 0.0f;
    ShadNorm.y = 0.0f;
    ShadNorm.z = 0.0f;

    NewRayCast(&camera_ref_point, &vector, 3.0f, 0);

    if (ShadNorm.x != 0.0f || ShadNorm.y != 0.0f || ShadNorm.z != 0.0f) {
        hit_wall = 1;
    } else {
        hit_wall = 0;
    }
    if (hit_wall) {
        modulus = NuVecMag(&vector);
        distance_of_wall = modulus;
    } else {
        distance_of_wall = camera_distance;
    }
    if (distance_of_wall > glob_camera_distance) {
        glob_camera_distance += 0.5f;
    }
    if (distance_of_wall < glob_camera_distance) {
        glob_camera_distance = distance_of_wall;
    }

    camera_distance = glob_camera_distance;
    if (minimum_camera_distance > camera_distance) {
        camera_distance = minimum_camera_distance;
    }

    // the place on the ground: between the one on the camera's own side of the car and the one opposite the target, as
    // keenness_to_camera_position says
    temp_pos = camera_1.pos;

    NuVecSub(&vector, &camera_ref_point, &temp_pos);
    modulus = NuFsqrt(vector.x * vector.x + vector.z * vector.z);
    if (modulus > 0.0001f) {
        ideal_camera[0] = camera_ref_point.x - camera_distance * (camera_ref_point.x - temp_pos.x) / modulus;
        ideal_camera[2] = camera_ref_point.z - camera_distance * (camera_ref_point.z - temp_pos.z) / modulus;
    }

    NuVecSub(&vector, &target, &camera_ref_point);
    modulus = NuFsqrt(vector.x * vector.x + vector.z * vector.z);
    unit_vector.x = vector.x / modulus;
    unit_vector.z = vector.z / modulus;
    around_car.x = -unit_vector.x * camera_distance + camera_ref_point.x;
    around_car.z = -unit_vector.z * camera_distance + camera_ref_point.z;
    ideal_camera[0] = (1.0f - keenness_to_camera_position) * ideal_camera[0]
            + keenness_to_camera_position * around_car.x;
    ideal_camera[2] = (1.0f - keenness_to_camera_position) * ideal_camera[2]
            + keenness_to_camera_position * around_car.z;

    temp_pos.x = ideal_camera[0];
    temp_pos.z = ideal_camera[2];

    // the height
    terrain_height = NewShadow(&camera_1.pos, 0.0f, 0.0f, 0) - nudge_down;
    if (camera_settings[type_of_cam].tracking_terrain == 1) {
        if (terrain_height > 3000.0f) {
            terrain_height = last_terrain_height;
        }
        last_terrain_height = terrain_height;

        terrain_height += cam_height_above_ground;

        ideal_camera[1] = camera_ref_point.y + cam_height_above_car < terrain_height ? terrain_height
                : camera_ref_point.y + cam_height_above_car;
    } else {
        ideal_camera[1] = camera_ref_point.y + cam_height_above_car;
    }

    // the target runs ahead of its car
    ideal_amount_from_vel.x = multiplier_for_velocity * target_vehicle->linear_velocity.x;
    ideal_amount_from_vel.y = multiplier_for_velocity * target_vehicle->linear_velocity.y;
    ideal_amount_from_vel.z = multiplier_for_velocity * target_vehicle->linear_velocity.z;
    actual_amount_from_vel.x = linear_velocity_damping.x * actual_amount_from_vel.x
            + (1.0f - linear_velocity_damping.x) * ideal_amount_from_vel.x;
    actual_amount_from_vel.y = linear_velocity_damping.y * actual_amount_from_vel.y
            + (1.0f - linear_velocity_damping.y) * ideal_amount_from_vel.y;
    actual_amount_from_vel.z = linear_velocity_damping.z * actual_amount_from_vel.z
            + (1.0f - linear_velocity_damping.z) * ideal_amount_from_vel.z;
    target.x += actual_amount_from_vel.x;
    target.y += actual_amount_from_vel.y;
    target.z += actual_amount_from_vel.z;

    // the angles to the target, on the shorter way round
    length = NuFsqrt((target.x - ideal_camera[0]) * (target.x - ideal_camera[0])
            + (target.z - ideal_camera[2]) * (target.z - ideal_camera[2]));

    ideal_camera[3] = -NuAtan2D(target.y - ideal_camera[1], length);

    ideal_camera[4] = NuAtan2D(target.x - ideal_camera[0], target.z - ideal_camera[2]);
    ideal_camera[4] = (int) ideal_camera[4] % 0x10000;
    camera_1.rot.y = (int) camera_1.rot.y % 0x10000;
    while (ideal_camera[3] - camera_1.rot.x > 0x8000) {
        camera_1.rot.x += 0x10000;
    }
    while (camera_1.rot.x - ideal_camera[3] > 0x8000) {
        ideal_camera[3] += 0x10000;
    }
    while (ideal_camera[4] - camera_1.rot.y > 0x8000) {
        camera_1.rot.y += 0x10000;
    }
    while (camera_1.rot.y - ideal_camera[4] > 0x8000) {
        ideal_camera[4] += 0x10000;
    }

    // lean over with the car
    if (camera_settings[type_of_cam].z_rotation == 1) {
        NUVEC roll_vector;
        NUVEC offset_roll = { 10.0f, 0.0f, 0.0f };

        NuVecMtxRotate(&roll_vector, &offset_roll, &original_vehicle->car_position_matrix);
        length = NuFsqrt(roll_vector.z * roll_vector.z + roll_vector.x * roll_vector.x);
        ideal_camera[5] = -NuAtan2D(roll_vector.y, length);
    }

    camera_1.pos.x = damping_amount_pos.x * camera_1.pos.x + (1.0f - damping_amount_pos.x) * ideal_camera[0];
    camera_1.pos.y = damping_amount_pos.y * camera_1.pos.y + (1.0f - damping_amount_pos.y) * ideal_camera[1];
    camera_1.pos.z = damping_amount_pos.z * camera_1.pos.z + (1.0f - damping_amount_pos.z) * ideal_camera[2];
    camera_1.rot.x = damping_amount_rot.x * camera_1.rot.x + (1.0f - damping_amount_rot.x) * ideal_camera[3];
    camera_1.rot.y = damping_amount_rot.y * camera_1.rot.y + (1.0f - damping_amount_rot.y) * ideal_camera[4];
    camera_1.rot.z = damping_amount_rot.z * camera_1.rot.z + (1.0f - damping_amount_rot.z) * ideal_camera[5];
}

/*
================
CAMERA_ReplayCamera_3

Places camera_3 for one of the replay's views (REPLAY_DEBUG to REPLAY_FRONT_WHEEL_CAM_LEFT). Returns 1 when
the view is no good: the car is outside the boxes that have camera paths, something hides it, the camera is in
the ground, or the car touches another one.

BUG: when the car is outside the boxes, replay_box_no is -1, and the path is read from in front of
replay_camera_boxes.
================
*/
short CAMERA_ReplayCamera_3(short camera_type)
{
    short is_camera_in_trouble = 0;

    camera_3.nu_camera->fov = 0.75f;

    if (last_camera_type != camera_type) {
        last_camera_type = camera_type;
        camera_3.rot.z = 0.0f;
    }

    switch (camera_type) {
    case REPLAY_DEBUG:
        if (pad0->paddata & SCE_PADRdown) {
            cam_speed += 0.05f;
        }
        if (pad0->paddata & SCE_PADRleft) {
            cam_speed -= 0.05f;
        }
        if (pad0->paddata & SCE_PADLleft) {
            camera_3.rot.y -= 256.0f;
        }
        if (pad0->paddata & SCE_PADLright) {
            camera_3.rot.y += 256.0f;
        }
        if (pad0->paddata & SCE_PADLup) {
            camera_3.rot.x += 256.0f;
        }
        if (pad0->paddata & SCE_PADLdown) {
            camera_3.rot.x -= 256.0f;
        }

        camera_3.pos.y -= cam_speed * SIN16(camera_3.rot.x);
        horiz_speed = cam_speed * COS16(camera_3.rot.x);

        camera_3.pos.x += horiz_speed * SIN16(camera_3.rot.y);
        camera_3.pos.z += horiz_speed * COS16(camera_3.rot.y);
        break;
    case REPLAY_HELI_CAM:
        camera_3.pos.x = vehicle[0].pos.x;
        camera_3.pos.y = vehicle[0].pos.y + 70.0f;
        camera_3.pos.z = vehicle[0].pos.z;

        CAMERA_MakeCameraPointToCarCamera_3();
        break;
    case REPLAY_STATIONARY_CAM_FOV_CHANGE:
        {
            float fov;
            float length;
            float one_percent;
            NUVEC vector;
            NUVEC unit_vector;

            fov = 1.0f;

            CAMERA_MakeCameraPointToCarCamera_3();
            NuVecSub(&vector, &vehicle[0].pos, &camera_3.pos);

            NuVecMag(&vector);    // the length isn't used

            replay_box_no = SPLINE_WhichSectionForReplay(vehicle[0].pos.x, vehicle[0].pos.z);
            if (replay_box_no == -1) {
                is_camera_in_trouble = 1;
            }
            if (replay_box_no_old != replay_box_no) {
                replay_box_no_old = replay_box_no;

                spline_cam[0].x = replay_camera_boxes[replay_box_no].cam_spline[0].x;
                spline_cam[0].y = replay_camera_boxes[replay_box_no].cam_spline[0].y;
                spline_cam[0].z = replay_camera_boxes[replay_box_no].cam_spline[0].z;
                spline_cam[1].x = replay_camera_boxes[replay_box_no].cam_spline[1].x;
                spline_cam[1].y = replay_camera_boxes[replay_box_no].cam_spline[1].y;
                spline_cam[1].z = replay_camera_boxes[replay_box_no].cam_spline[1].z;

                unit_vector.x = spline_cam[0].x - spline_cam[1].x;
                unit_vector.y = spline_cam[0].y - spline_cam[1].y;
                unit_vector.z = spline_cam[0].z - spline_cam[1].z;

                CAMERA_MakeCameraPointToCarCamera_3();

                length = NuVecMag(&unit_vector);
                one_percent = length / 100.0f;

                unit_vector.x /= length;
                unit_vector.y /= length;
                unit_vector.z /= length;

                NuVecSub(&vector, &vehicle[0].pos, spline_cam);
                distance_of_car_from_start_of_spline = NuVecMag(&vector);

                camera_3.pos.x = spline_cam[0].x - one_percent * 50.0f * unit_vector.x;
                camera_3.pos.y = vehicle[0].pos.y + 50.0f;
                camera_3.pos.z = spline_cam[0].z - one_percent * 50.0f * unit_vector.z;
            }

            NuVecSub(&vector, &vehicle[0].pos, &camera_3.pos);
            distance_of_car_to_cam = NuVecMag(&vector);
            distance_of_car_to_cam -= 6.0f;

            if (distance_of_car_to_cam > 125.0f) {
                distance_of_car_to_cam = 125.0f;
            }
            fov -= distance_of_car_to_cam * 0.007f;
            if (fov < 0.025f) {
                fov = 0.025f;
            }
            camera_3.nu_camera->fov = fov;

            if (!is_camera_in_trouble) {
                is_camera_in_trouble = CAMERA_CheckToSeeIfObjectInWayOfCar();
            }

            break;
        }
    case REPLAY_INGAME_CAMERA:
        camera_3.pos = camera_1.pos;
        camera_3.rot = camera_1.rot;
        camera_3.nu_camera->fov = camera_1.nu_camera->fov;
        break;
    case REPLAY_TRACKING_CAR_ON_SPLINE_CAM:
        {
            NUVEC unit_vector;
            NUVEC vector;
            short replay_height;
            float length;
            float one_percent;
            float fov = 1.0f;
            NUVEC behind_car = { 0.0f, 0.0f, 20.0f };
            NUVEC position_behind_car;
            float height_of_ground;

            replay_box_no = SPLINE_WhichSectionForReplay(vehicle[0].pos.x, vehicle[0].pos.z);
            replay_height = 10;

            NuVecMtxRotate(&position_behind_car, &behind_car, &vehicle[0].car_position_matrix);
            NuVecAdd(&position_behind_car, &position_behind_car, &vehicle[0].pos);

            if (replay_box_no == -1) {
                is_camera_in_trouble = 1;
            }

            spline_cam[0].x = replay_camera_boxes[replay_box_no].cam_spline[0].x;
            spline_cam[0].y = replay_camera_boxes[replay_box_no].cam_spline[0].y;
            spline_cam[0].z = replay_camera_boxes[replay_box_no].cam_spline[0].z;
            spline_cam[1].x = replay_camera_boxes[replay_box_no].cam_spline[1].x;
            spline_cam[1].y = replay_camera_boxes[replay_box_no].cam_spline[1].y;
            spline_cam[1].z = replay_camera_boxes[replay_box_no].cam_spline[1].z;

            unit_vector.x = spline_cam[0].x - spline_cam[1].x;
            unit_vector.y = spline_cam[0].y - spline_cam[1].y;
            unit_vector.z = spline_cam[0].z - spline_cam[1].z;

            CAMERA_MakeCameraPointToCarCamera_3();

            length = NuVecMag(&unit_vector);
            one_percent = length / 100.0f;

            unit_vector.x /= length;
            unit_vector.y /= length;
            unit_vector.z /= length;

            NuVecSub(&vector, &position_behind_car, spline_cam);

            distance_of_car_from_start_of_spline = NuVecMag(&vector);

            percent_of_spline = distance_of_car_from_start_of_spline / length * 100.0f;

            if (percent_of_spline > 100.0f) {
                percent_of_spline = 100.0f;
            }
            if (percent_of_spline < 0.0f) {
                percent_of_spline = 0.0f;
            }
            height_of_ground = NewShadow(&camera_3.pos, 0.0f, 0.0f, 0);

            camera_3.pos.x = spline_cam[0].x - percent_of_spline * one_percent * unit_vector.x;
            camera_3.pos.y = height_of_ground + replay_height;
            camera_3.pos.z = spline_cam[0].z - percent_of_spline * one_percent * unit_vector.z;

            NuVecSub(&vector, &vehicle[0].pos, &camera_3.pos);
            distance_of_car_to_cam = NuVecMag(&vector);
            distance_of_car_to_cam -= 6.0f;

            if (distance_of_car_to_cam > 120.0f) {
                distance_of_car_to_cam = 120.0f;
            }
            fov -= distance_of_car_to_cam * 0.007f;
            if (fov < 0.025f) {
                fov = 0.025f;
            }
            camera_3.nu_camera->fov = fov;

            if (!is_camera_in_trouble) {
                is_camera_in_trouble = CAMERA_CheckToSeeIfObjectInWayOfCar();
            }
            break;
        }
    case REPLAY_BONNET_CAM:
        {
            NUVEC position_next_to_car;
            NUVEC roll_vector;
            NUVEC offset = { 0.0f, 2.0f, -6.0f };
            NUVEC offset_roll = { 10.0f, 0.0f, 0.0f };
            float length;

            NuVecMtxRotate(&position_next_to_car, &offset, &vehicle[0].car_position_matrix);
            NuVecAdd(&camera_3.pos, &position_next_to_car, &vehicle[0].pos);

            camera_3.rot.y = NuAtan2D(position_next_to_car.x, position_next_to_car.z);

            length = NuFsqrt(position_next_to_car.z * position_next_to_car.z
                    + position_next_to_car.x * position_next_to_car.x);

            camera_3.rot.x = -NuAtan2D(position_next_to_car.y, length) + 3000;

            NuVecMtxRotate(&roll_vector, &offset_roll, &vehicle[0].car_position_matrix);
            length = NuFsqrt(roll_vector.z * roll_vector.z + roll_vector.x * roll_vector.x);
            camera_3.rot.z = -NuAtan2D(roll_vector.y, length);
            break;
        }
    case REPLAY_FRONT_WHEEL_CAM_RIGHT:
        {
            NUVEC position_next_to_car;
            NUVEC offset = { -6.0f, 1.0f, 0.0f };
            NUVEC pos_in_front_of_car = { 0.0f, 0.0f, -1000000.0f };
            NUVEC replay_target;

            NuVecMtxRotate(&position_next_to_car, &offset, &vehicle[0].car_position_matrix);
            NuVecAdd(&camera_3.pos, &position_next_to_car, &vehicle[0].pos);

            NuVecMtxRotate(&replay_target, &pos_in_front_of_car, &vehicle[0].car_position_matrix);
            NuVecAdd(&replay_target, &replay_target, &vehicle[0].pos);
            CAMERA_MakeCameraPointToTargetCamera_3(&replay_target);

            is_camera_in_trouble = CAMERA_CheckToSeeIfCameraInGround();
            break;
        }
    case REPLAY_FRONT_WHEEL_CAM_LEFT:
        {
            NUVEC position_next_to_car;
            NUVEC offset = { 6.0f, 1.0f, 0.0f };
            NUVEC pos_in_front_of_car = { 0.0f, 0.0f, -1000000.0f };
            NUVEC replay_target;

            NuVecMtxRotate(&position_next_to_car, &offset, &vehicle[0].car_position_matrix);
            NuVecAdd(&camera_3.pos, &position_next_to_car, &vehicle[0].pos);

            NuVecMtxRotate(&replay_target, &pos_in_front_of_car, &vehicle[0].car_position_matrix);
            NuVecAdd(&replay_target, &replay_target, &vehicle[0].pos);
            CAMERA_MakeCameraPointToTargetCamera_3(&replay_target);

            is_camera_in_trouble = CAMERA_CheckToSeeIfCameraInGround();
            break;
        }
    }

    return is_camera_in_trouble;
}

/*
================
CAMERA_MakeCameraPointToCarCamera_3

Turns camera_3 to the first car
================
*/
void CAMERA_MakeCameraPointToCarCamera_3(void)
{
    float length;
    NUVEC camera_interest;

    camera_interest.x = vehicle[0].pos.x;
    camera_interest.y = vehicle[0].pos.y;
    camera_interest.z = vehicle[0].pos.z;

    length = NuFsqrt((camera_interest.x - camera_3.pos.x) * (camera_interest.x - camera_3.pos.x)
            + (camera_interest.z - camera_3.pos.z) * (camera_interest.z - camera_3.pos.z));

    camera_3.rot.x = -NuAtan2D(camera_interest.y - camera_3.pos.y, length);
    camera_3.rot.y = NuAtan2D(camera_interest.x - camera_3.pos.x, camera_interest.z - camera_3.pos.z);

    camera_3.rot.x = (int) camera_3.rot.x % 0x10000;
    camera_3.rot.y = (int) camera_3.rot.y % 0x10000;
}

/*
================
CAMERA_MakeCameraPointToTargetCamera_3

Turns camera_3 to a point
================
*/
void CAMERA_MakeCameraPointToTargetCamera_3(NUVEC *replay_target)
{
    float length;
    NUVEC camera_interest;

    camera_interest.x = replay_target->x;
    camera_interest.y = replay_target->y;
    camera_interest.z = replay_target->z;

    length = NuFsqrt((camera_interest.x - camera_3.pos.x) * (camera_interest.x - camera_3.pos.x)
            + (camera_interest.z - camera_3.pos.z) * (camera_interest.z - camera_3.pos.z));

    camera_3.rot.x = -NuAtan2D(camera_interest.y - camera_3.pos.y, length);
    camera_3.rot.y = NuAtan2D(camera_interest.x - camera_3.pos.x, camera_interest.z - camera_3.pos.z);

    camera_3.rot.x = (int) camera_3.rot.x % 0x10000;
    camera_3.rot.y = (int) camera_3.rot.y % 0x10000;
}

/*
================
CAMERA_DebugCamera_1

Prints where camera_1 is and flies it with the first pad: cross and square change the speed, the direction
buttons turn it
================
*/
void CAMERA_DebugCamera_1(void)
{
    NuFntScale(32, 32);
    NuFntMoveAbs(30 * 16, 30 * 16);
    NuFntPrint("Camera Position : %02f, %02f,  %02f\n", camera_1.pos.x, camera_1.pos.y, camera_1.pos.z);
    NuFntPrint("Camera Rotation : %02f, %02f,  %02f\n", camera_1.rot.x, camera_1.rot.y, camera_1.rot.z);

    if (pad0->paddata & SCE_PADRdown) {
        cam_speed += 0.05f;
    }
    if (pad0->paddata & SCE_PADRleft) {
        cam_speed -= 0.05f;
    }
    if (pad0->paddata & SCE_PADLleft) {
        camera_1.rot.y -= 256.0f;
    }
    if (pad0->paddata & SCE_PADLright) {
        camera_1.rot.y += 256.0f;
    }
    if (pad0->paddata & SCE_PADLup) {
        camera_1.rot.x += 256.0f;
    }
    if (pad0->paddata & SCE_PADLdown) {
        camera_1.rot.x -= 256.0f;
    }

    camera_1.pos.y -= cam_speed * SIN16(camera_1.rot.x);
    horiz_speed = cam_speed * COS16(camera_1.rot.x);

    camera_1.pos.x += horiz_speed * SIN16(camera_1.rot.y);
    camera_1.pos.z += horiz_speed * COS16(camera_1.rot.y);
}

/*
================
CAMERA_Zoom

Moves camera_1 by zoom_speed towards the first car (ZOOM_IN) or away from it (ZOOM_OUT)
================
*/
void CAMERA_Zoom(u_char zoom_type)
{
    NUVEC vector;
    NUVEC unit_vector;
    float modulus;

    NuVecSub(&vector, &camera_1.pos, &vehicle[0].pos);
    modulus = NuVecMag(&vector);

    unit_vector.x = vector.x / modulus;
    unit_vector.y = vector.y / modulus;
    unit_vector.z = vector.z / modulus;

    if (zoom_type == ZOOM_IN) {
        camera_1.pos.x -= unit_vector.x * zoom_speed;
        camera_1.pos.y -= unit_vector.y * zoom_speed;
        camera_1.pos.z -= unit_vector.z * zoom_speed;
    }
    if (zoom_type == ZOOM_OUT) {
        camera_1.pos.x -= unit_vector.x * -zoom_speed;
        camera_1.pos.y -= unit_vector.y * -zoom_speed;
        camera_1.pos.z -= unit_vector.z * -zoom_speed;
    }
}

/*
================
CAMERA_Perform_Raycast

Returns how far from the first car the camera can be without a wall between them, cam_dis_from_car at the
most. With temp 1, camera_position is relative to the car. With temp 0 it is a place in the world, and the
result is distance_to_cam_damped, which shrinks at once and grows by 0.25 per call.
================
*/
float CAMERA_Perform_Raycast(float cam_dis_from_car, NUVEC *camera_position, short temp)
{
    NUVEC vector;
    NUVEC raised_car;
    float modulus;
    float ideal_distance = 0.0f;

    if (temp == 1) {
        vector.x = camera_position->x;
        vector.y = camera_position->y;
        vector.z = camera_position->z;
    }
    if (temp == 0) {
        vector.x = camera_position->x - vehicle[0].pos.x;
        vector.y = camera_position->y - vehicle[0].pos.y;
        vector.z = camera_position->z - vehicle[0].pos.z;
    }

    raised_car.x = vehicle[0].pos.x;
    raised_car.y = vehicle[0].pos.y + 3.0f;
    raised_car.z = vehicle[0].pos.z;

    contact_with_wall = NewRayCast(&raised_car, &vector, 3.0f, 0);

    if (contact_with_wall) {
        modulus = NuVecMag(&vector);
        if (cam_dis_from_car > modulus) {
            ideal_distance = modulus;
            distance_to_cam_damped = modulus;
        }

        if (modulus > cam_dis_from_car) {
            ideal_distance = cam_dis_from_car;
        }
    } else {
        ideal_distance = cam_dis_from_car;
    }

    if (ideal_distance >= distance_to_cam_damped) {
        distance_to_cam_damped += 0.25;
    }

    if (temp == 0) {
        return distance_to_cam_damped;
    } else {
        return ideal_distance;
    }
}

/*
================
CAMERA_GetNewDistanceOfCamera

Shortens an offset from the first car so that no wall lies in between
================
*/
void CAMERA_GetNewDistanceOfCamera(NUVEC *offset_1)
{
    NUVEC unit;
    float new_distance;

    camera_distance_from_car = NuVecMag(offset_1);
    unit.x = offset_1->x / camera_distance_from_car;
    unit.y = offset_1->y / camera_distance_from_car;
    unit.z = offset_1->z / camera_distance_from_car;

    new_distance = CAMERA_Perform_Raycast(camera_distance_from_car, offset_1, 1);

    offset_1->x = unit.x * new_distance;
    offset_1->y = unit.y * new_distance;
    offset_1->z = unit.z * new_distance;
}

/*
================
CAMERA_DampeningCamera

Moves camera_1 towards ideal_camera, the slower the higher damping_effect is, and slower still in height
================
*/
void CAMERA_DampeningCamera(void)
{
    if (contact_with_wall == 0) {
        if (ideal_camera[1] < terrain_height) {
            ideal_camera[1] = terrain_height;
        }
    }
    camera_1.pos.x = (damping_effect * camera_1.pos.x + ideal_camera[0]) / (damping_effect + 1);
    camera_1.pos.y = ((damping_effect + 10) * camera_1.pos.y + ideal_camera[1]) / (damping_effect + 11);
    camera_1.pos.z = (damping_effect * camera_1.pos.z + ideal_camera[2]) / (damping_effect + 1);
    camera_1.rot.x = (damping_effect * camera_1.rot.x + ideal_camera[3]) / (damping_effect + 1);
    camera_1.rot.y = (damping_effect * camera_1.rot.y + ideal_camera[4]) / (damping_effect + 1);
}

/*
================
CAMERA_StartUp

Lets camera_1 fly from camera_starting_position to its place behind the car during the 150 frames that
camera_clock counts at the start. It stays 2 above the ground.
================
*/
void CAMERA_StartUp(void)
{
    NUVEC vector;
    float height_of_ground;
    float prop_of_current;
    float prop_of_final;
    float increment_was;

    if (NuFabs(camera_clock - CAMERA_start_up_last_value) == 3.0f) {
        increment_was = 3.0f;
    } else {
        increment_was = 1.0f;
    }
    CAMERA_start_up_last_value = camera_clock;

    if (150 - camera_clock >= 2) {
        prop_of_final = increment_was / (150 - camera_clock);
    } else {
        prop_of_final = 1.0f;
    }
    prop_of_current = 1.0f - prop_of_final;

    vector.x = (camera_starting_position.x - camera_1.pos.x) / 150.0f;
    vector.y = (camera_starting_position.y - camera_1.pos.y) / 150.0f;
    vector.z = (camera_starting_position.z - camera_1.pos.z) / 150.0f;
    camera_1.pos.x = camera_starting_position.x - camera_clock * vector.x;
    camera_1.pos.y = camera_starting_position.y - camera_clock * vector.y;
    camera_1.pos.z = camera_starting_position.z - camera_clock * vector.z;

    while (camera_starting_rotation.y - 0x8000 > camera_1.rot.y) {
        camera_starting_rotation.y -= 0x10000;
    }
    while (camera_starting_rotation.y + 0x8000 < camera_1.rot.y) {
        camera_starting_rotation.y += 0x10000;
    }

    camera_starting_rotation.x = prop_of_current * camera_starting_rotation.x + prop_of_final * camera_1.rot.x;

    camera_starting_rotation.y = prop_of_current * camera_starting_rotation.y + prop_of_final * camera_1.rot.y;

    camera_starting_rotation.z = prop_of_current * camera_starting_rotation.z + prop_of_final * camera_1.rot.z;

    camera_1.rot.x = camera_starting_rotation.x;
    camera_1.rot.y = camera_starting_rotation.y;
    camera_1.rot.z = camera_starting_rotation.z;

    height_of_ground = NewShadow(&camera_1.pos, 0.0f, 8.0f, 0);
    if (camera_1.pos.y - 2.0f < height_of_ground && height_of_ground < 100000.0f) {
        camera_1.pos.y = height_of_ground + 2.0f;
    }
}

/*
================
CAMERA_TakePhotos

Takes a photo of target from 15 above pos_of_camera: draws the viewfinder, turns camera_1 to the target, zooms
in until the field of view is cam_fov, and closes and opens the shutter. To be called in every frame; returns
0 in the frame in which the photo is done, otherwise 1.
================
*/
short CAMERA_TakePhotos(NUVEC *target, NUVEC *pos_of_camera, float cam_fov)
{
    float length;
    NUVEC rotation_of_target;
    NUVEC ideal_rotation_of_target_1;

    do_we_call_camera_general_fnt = 0;
    difference_1 = 200.0f;

    NuRndrRect2di(60 * 16, 30 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(60 * 16, 30 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(500 * 16, 30 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(580 * 16, 30 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);

    NuRndrRect2di(580 * 16, 154 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(500 * 16, 194 * 16, 84 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(60 * 16, 154 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
    NuRndrRect2di(60 * 16, 194 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);

    NuRndrRect2di(60 * 16, 112 * 16, 520 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);

    camera_1.pos.x = pos_of_camera->x;
    camera_1.pos.y = pos_of_camera->y + 15.0f;
    camera_1.pos.z = pos_of_camera->z;

    length = NuFsqrt((target->x - camera_1.pos.x) * (target->x - camera_1.pos.x)
            + (target->z - camera_1.pos.z) * (target->z - camera_1.pos.z));

    rotation_of_target.x = -NuAtan2D(target->y - camera_1.pos.y, length);
    rotation_of_target.y = NuAtan2D(target->x - camera_1.pos.x, target->z - camera_1.pos.z);

    ideal_rotation_of_target_1.x = rotation_of_target.x;
    ideal_rotation_of_target_1.y = rotation_of_target.y;

    camera_1.rot.x = (int) camera_1.rot.x % 0x10000;
    camera_1.rot.y = (int) camera_1.rot.y % 0x10000;

    if (difference_1 >= 40.0f) {
        camera_1.rot.x = (camera_1.rot.x * 12.0f + ideal_rotation_of_target_1.x) / 13.0f;
        camera_1.rot.y = (camera_1.rot.y * 12.0f + ideal_rotation_of_target_1.y) / 13.0f;
        difference_1 = camera_1.rot.x - ideal_rotation_of_target_1.x;
        if (difference_1 < 0.0f) {
            difference_1 *= -1.0f;
        }
    }
    if (difference_1 < 40.0f) {
        if (fov_photo > cam_fov) {
            fov_photo -= 0.01f;
            camera_1.nu_camera->fov = fov_photo;
        } else {
            if (pause_for_shutters == 0) {
                pause_for_shutters = 100;
            }
        }
    }

    // the shutter closes for three frames, is shut for one, and opens for three
    if (pause_for_shutters > 0) {
        if (pause_for_shutters == 37 || pause_for_shutters == 36 || pause_for_shutters == 35) {
            increment_sutters += 38;
            NuRndrRect2di(0, (increment_sutters - 120) * 16, 640 * 16, 120 * 16, 0x80000000,
                    materials[MAT_WHITE_SQUARE]);
            NuRndrRect2di(0, (240 - increment_sutters) * 16, 640 * 16, 120 * 16, 0x80000000,
                    materials[MAT_WHITE_SQUARE]);
        }
        if (pause_for_shutters == 34) {
            NuRndrRect2di(0, 0, 640 * 16, 240 * 16, 0x80000000, materials[MAT_WHITE_SQUARE]);
        }
        if (pause_for_shutters == 33 || pause_for_shutters == 32 || pause_for_shutters == 31) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_camera_shutter = 1;
            increment_sutters -= 38;
            NuRndrRect2di(0, (increment_sutters - 112) * 16, 640 * 16, 120 * 16, 0x80000000,
                    materials[MAT_WHITE_SQUARE]);
            NuRndrRect2di(0, (224 - increment_sutters) * 16, 640 * 16, 120 * 16, 0x80000000,
                    materials[MAT_WHITE_SQUARE]);
        }

        pause_for_shutters--;
    }

    if (pause_for_shutters == 0) {
        return 1;
    } else if (pause_for_shutters == 1) {
        increment_sutters = 0;
        pause_for_shutters = 0;
        fov_photo = 0.75f;
        camera_1.nu_camera->fov = 0.75f;
        return 0;
    }

    return 1;
}

/*
================
CAMERA_TrackingBetweenTwoSplinesPoints

Puts camera_1 on the line between two points, percent (0 to 1) of the way from the first to the second, and
turns it to target_object
================
*/
void CAMERA_TrackingBetweenTwoSplinesPoints(NUVEC *spline_vec_1, NUVEC *spline_vec_2, NUVEC *target_object,
        float percent)
{
    NUVEC unit_vector;
    float length;
    float one_percent;
    float percentage;

    do_we_call_camera_general_fnt = 0;

    percentage = percent * 100.0f;

    if (percentage > 100.0f) {
        percentage = 100.0f;
    }
    if (percentage < 0.0f) {
        percentage = 0.0f;
    }
    unit_vector.x = spline_vec_1->x - spline_vec_2->x;
    unit_vector.y = spline_vec_1->y - spline_vec_2->y;
    unit_vector.z = spline_vec_1->z - spline_vec_2->z;

    length = NuVecMag(&unit_vector);
    one_percent = length / 100.0f;

    unit_vector.x /= length;
    unit_vector.y /= length;
    unit_vector.z /= length;

    camera_1.pos.x = spline_vec_1->x - percentage * one_percent * unit_vector.x;
    camera_1.pos.y = spline_vec_1->y - percentage * one_percent * unit_vector.y;
    camera_1.pos.z = spline_vec_1->z - percentage * one_percent * unit_vector.z;

    length = NuFsqrt((target_object->x - camera_1.pos.x) * (target_object->x - camera_1.pos.x)
            + (target_object->z - camera_1.pos.z) * (target_object->z - camera_1.pos.z));

    camera_1.rot.x = -NuAtan2D(target_object->y - camera_1.pos.y, length);
    camera_1.rot.y = NuAtan2D(target_object->x - camera_1.pos.x, target_object->z - camera_1.pos.z);
}

/*
================
CAMERA_CheckToSeeIfCameraInGround

Returns 1 when camera_3 is below the ground or the first car touches another one
================
*/
short CAMERA_CheckToSeeIfCameraInGround(void)
{
    short is_camera_in_trouble = 0;
    float temp_terrain_height;

    if (vehicle[0].have_we_collided > 0) {
        is_camera_in_trouble = 1;
    }

    temp_terrain_height = NewShadow(&camera_3.pos, 0.0f, 0.0f, 0);
    if (camera_3.pos.y < temp_terrain_height) {
        is_camera_in_trouble = 1;
    }

    return is_camera_in_trouble;
}

/*
================
CAMERA_CheckToSeeIfObjectInWayOfCar

Returns 1 when something has stood between camera_3 and the first car in four frames running
================
*/
short CAMERA_CheckToSeeIfObjectInWayOfCar(void)
{
    short is_camera_in_trouble = 0;
    int hit_wall = 0;
    NUVEC vector;
    NUVEC raised_car;

    vector.x = camera_3.pos.x - vehicle[0].pos.x;
    vector.y = camera_3.pos.y - (vehicle[0].pos.y + 10.0f);
    vector.z = camera_3.pos.z - vehicle[0].pos.z;

    raised_car.x = vehicle[0].pos.x;
    raised_car.y = vehicle[0].pos.y + 10.0f;
    raised_car.z = vehicle[0].pos.z;

    ShadNorm.x = 0.0f;
    ShadNorm.y = 0.0f;
    ShadNorm.z = 0.0f;

    NewRayCast(&raised_car, &vector, 0.0f, 0);

    if (ShadNorm.x != 0.0f || ShadNorm.y != 0.0f || ShadNorm.z != 0.0f) {
        hit_wall = 1;
    }
    if (hit_wall) {
        hit_wall_counter++;
        if (hit_wall_counter >= 4) {
            is_camera_in_trouble = 1;
            hit_wall_counter = 0;
        }
    } else {
        hit_wall_counter = 0;
    }

    return is_camera_in_trouble;
}

/*
================
CAMERA_RestoreCameraPointers

Gives all views back the cars that they follow and look at
================
*/
void CAMERA_RestoreCameraPointers(void)
{
    short i;

    for (i = 0; i < NUMBER_OF_CAMERA_VIEWS; i++) {
        camera_settings[i].origin = camera_settings_backup_ptrs[i].origin;
        camera_settings[i].target_origin = camera_settings_backup_ptrs[i].target_origin;
    }
}
