// draw.c -- draws the city: the pieces of the terrain that are in view and the objects on them

#include "common.h"

float conedistance = 20.0f;
int collide_anim = 1;
int tphHOW = 11000;    // the limit for the polygons of the terrain
float anim_spd_for_scene_n = 0.0f;
int anim_reset = 0;
float anim_pos_for_scene_n = 0.0f;
float anim_stop_pos = -1.0f;
int drawsea = 1;
NUVEC light_for_objects = { 0.9f, 0.9f, 1.1f };
NUCOLOUR3 local_light_col = { 0.06f, 0.06f, 0.03f };
short old_current_terrain = 0;
// the squares of the distances up to which each type of object (TREE_1 to GLOW_LIGHT_3) is drawn
int noncoll_drawdist[24] = {
    256000, 356000, 1400000, 1356000, 150000, 150000, 1600000, 1384000, 1384000, 1256000, 256000, 256000, 256000,
    256000, 256000, 128000, 128000, 128000, 128000, 128000, 1256000
};
NUANG car_y_angle;
NUANG linear_velocity_angle;
u_char scanline_variable;
short collide_in_view[70];
short non_collide_in_view[70];
short high_building_areas[70];
short collides_drawn;
short non_collides_drawn;
int polys_drawn;
int polys_drawn_collides;
int poly_count_for_high_buildings;
short high_building_sections;
short specials_to_switch_on[70];
short sections_drawn;
NUVEC camera_bound[2];
NUVEC car_bound_collide[58][2];
// 1 in the frames in which scanline_variable is 0 or 2, in which it is 1, and in which it is 3
u_char every_2_frames;
u_char every_4_frames;
u_char every_4_frames_2;
NUVEC *ptr_car_bound_collide;
VEHICLE_TYPE *ptr_to_vechicle;
rocket_struc *ptr_to_rocket;
collidables_onmap_struct collidables_onmap[192];
LINE_OBJECT cone[4];
short current_terrain;
short current_terrain_overlap[3];
int number_of_collidables_onmap;

/*
================
DRAW_DrawScene

Draws the terrain, the objects, the sky and the sea around camera_1, and sets the light by the time of day.
Before that it finds the terrain's piece under the camera and works out what other files use in this frame:
the boxes around the cars and rockets for collisions, the first car's speed and direction, and the flags
every_2_frames to every_4_frames_2. The debug menu can switch everything but the terrain off (DM_COLLIDE).
================
*/
void DRAW_DrawScene(void)
{
    int i;
    int k;
    int start;
    int end;
    NUVEC temp_vector;
    NUVEC offset = { 0.0f, 0.0f, -10.0f };
    NUCOLOUR3 dummy_light_col;
    NUVEC dummy_light_dir;

    memset(&dummy_light_col, 0, sizeof(dummy_light_col));
    memset(&dummy_light_dir, 0, sizeof(dummy_light_dir));

    scanline_variable = SS_clock % 4;

    if (scanline_variable == 0 || scanline_variable == 2) {
        every_2_frames = 1;
    } else {
        every_2_frames = 0;
    }
    if (scanline_variable == 1) {
        every_4_frames = 1;
    } else {
        every_4_frames = 0;
    }
    if (scanline_variable == 3) {
        every_4_frames_2 = 1;
    } else {
        every_4_frames_2 = 0;
    }

    for (i = 0; i < 3; i++) {
        pieces_already_counted_for[i] = -1;
    }
    current_terrain = SPLINE_WhichSectionNumber(camera_1.pos.x, camera_1.pos.z);
    current_terrain_overlap[0] =
            SPLINE_WhichSectionNumber_SecondPassForOverlaps(camera_1.pos.x, camera_1.pos.z, current_terrain, 0);

    if (current_terrain_overlap[0] == -1) {
        current_terrain_overlap[1] = -1;
        current_terrain_overlap[2] = -1;
    } else {
        current_terrain_overlap[1] =
                SPLINE_WhichSectionNumber_SecondPassForOverlaps(camera_1.pos.x, camera_1.pos.z,
                        current_terrain_overlap[0], 1);

        if (current_terrain_overlap[1] == -1) {
            current_terrain_overlap[2] = -1;
        } else {
            current_terrain_overlap[2] =
                    SPLINE_WhichSectionNumber_SecondPassForOverlaps(camera_1.pos.x, camera_1.pos.z,
                            current_terrain_overlap[1], 2);
        }
    }

    NuVecMtxRotate(&temp_vector, &offset, &vehicle[0].car_position_matrix);
    car_y_angle = NuAtan2D(temp_vector.x, temp_vector.z);

    linear_velocity_angle = NuAtan2D(vehicle[0].linear_velocity.x, vehicle[0].linear_velocity.z);

    while (car_y_angle > 0xFFFF) {
        car_y_angle -= 0xFFFF;
    }
    while (car_y_angle < 0) {
        car_y_angle += 0xFFFF;
    }

    car_speed = NuFsqrt(vehicle[0].linear_velocity.x * vehicle[0].linear_velocity.x
            + vehicle[0].linear_velocity.z * vehicle[0].linear_velocity.z);

    if (current_terrain != -1 && THREAD_ThreadStruct.Dont_show_major_scene == 0 && nodraw == 0) {
        DRAW_SplineAndTerrain();
    } else {
        current_terrain = -1;
    }

    camera_bound[0].x = camera_1.pos.x - 250.0f;
    camera_bound[0].y = camera_1.pos.y;
    camera_bound[0].z = camera_1.pos.z + 250.0f;
    camera_bound[1].x = camera_1.pos.x + 250.0f;
    camera_bound[1].y = camera_1.pos.y;
    camera_bound[1].z = camera_1.pos.z - 250.0f;

    ptr_car_bound_collide = car_bound_collide[0];
    ptr_to_vechicle = vehicle;
    for (i = 0; i < 54; i++) {
        ptr_car_bound_collide->x = ptr_to_vechicle->pos.x - 10.0f;
        ptr_car_bound_collide->y = ptr_to_vechicle->pos.y;
        ptr_car_bound_collide->z = ptr_to_vechicle->pos.z + 10.0f;
        ptr_car_bound_collide++;

        ptr_car_bound_collide->x = ptr_to_vechicle->pos.x + 10.0f;
        ptr_car_bound_collide->y = ptr_to_vechicle->pos.y;
        ptr_car_bound_collide->z = ptr_to_vechicle->pos.z - 10.0f;
        ptr_car_bound_collide++;
        ptr_to_vechicle++;
    }

    ptr_car_bound_collide = car_bound_collide[54];
    ptr_to_rocket = rocket;
    for (i = 54; i < 58; i++) {
        ptr_car_bound_collide->x = ptr_to_rocket->pos.x - ptr_to_rocket->radius * 10 / 3.0f;
        ptr_car_bound_collide->y = ptr_to_rocket->pos.y;
        ptr_car_bound_collide->z = ptr_to_rocket->pos.z + ptr_to_rocket->radius * 10 / 3.0f;
        ptr_car_bound_collide++;
        ptr_car_bound_collide->x = ptr_to_rocket->pos.x + ptr_to_rocket->radius * 10 / 3.0f;
        ptr_car_bound_collide->y = ptr_to_rocket->pos.y;
        ptr_car_bound_collide->z = ptr_to_rocket->pos.z - ptr_to_rocket->radius * 10 / 3.0f;
        ptr_car_bound_collide++;
        ptr_to_rocket++;
    }

    if (nodraw == 0) {
        switch (CAR_night_time) {
        case DAY_TIME:
            light_for_objects.x = 0.9f;
            light_for_objects.y = 0.9f;
            light_for_objects.z = 1.1f;
            break;
        case NIGHT_TIME:
            light_for_objects.x = 0.5f;
            light_for_objects.y = 0.5f;
            light_for_objects.z = 0.55f;
            break;
        case TWILIGHT:
            light_for_objects.x = 0.85f;
            light_for_objects.y = 0.6f;
            light_for_objects.z = 0.45f;
            break;
        }

        local_light_col.r = 0.06f;
        local_light_col.g = 0.06f;
        local_light_col.b = 0.06f;

        // the missions A7 and B4
        if (SNDMAN_Mission_Level == 15 || SNDMAN_Mission_Level == 5) {
            light_for_objects.x = 0.7f;
            light_for_objects.y = 0.5f;
            light_for_objects.z = 0.6f;
            local_light_col.r = 0.06f;
            local_light_col.g = 0.04f;
            local_light_col.b = 0.03f;
        }

        NuRndrSetAmbientLight(&light_for_objects);
        NuRndrSetDirectionalLights(&DebugLightDirection, &local_light_col, &dummy_light_dir, &dummy_light_col,
                &dummy_light_dir, &dummy_light_col);
    }

    if (debug_menu[DM_COLLIDE].value) {
        if (nodraw == 0) {
            if (city_level == CITY_I2L || city_level == CITY_A2G || city_level == CITY_M2U || city_level == CITY_R2U
                    || city_level == CITY_S2S) {
                for (i = 0; i < non_collides_drawn; i++) {
                    for (k = 0; k < 24; k++) {
                        if (noncoll_drawdist[k]) {
                            start = index_to_non_collide_object[non_collide_in_view[i]][k][0];
                            end = index_to_non_collide_object[non_collide_in_view[i]][k][1];
                            DRAW_TheNonCollidableObjects(start, end);
                        }
                    }
                }
            }
        }

        if (nodraw == 0) {
            OVERLAYS_Draw2DTargetsOverVehicles();
        }

        for (i = 0; i < collides_drawn; i++) {
            for (k = 0; k < 74; k++) {
                if (collide_draw_distance[k]) {
                    start = index_to_collide_object[collide_in_view[i]][k][0];
                    end = index_to_collide_object[collide_in_view[i]][k][1];

                    if (end) {
                        DRAW_AndCollideObjects(start, end, k);
                    }
                }
            }
        }

        YAKUZA_collidedimsums();

        TerrainSetCur(collision_ptr_all);

        if (nodraw == 0) {
            NuGScnRndr(scene_ptr_sky);
        }

        if ((frame_rate_really_in_trouble == 0 || adren_boost) && drawsea && nodraw == 0) {
            if (current_level != MISSION_A10_EASY && current_level != MISSION_A10_HARD) {
                if (terrain_data[current_terrain].draw_sea) {
                    NuGScnRndr(scene_ptr_sea);
                }
            }
        }

        if (hit_something_start_particle == 1) {
            EFFECTS_sparks(particle_position, vehicle[0].linear_velocity, 3);

            hit_something_start_particle = 0;
        }
    }
}

/*
================
DRAW_SplineAndTerrain

Chooses the pieces of the terrain that are drawn: those in the view cone, in the order of current_terrain's
list, until they have tphHOW polygons. High buildings have a list and a limit of their own. The pieces for
DRAW_AndCollideObjects and DRAW_TheNonCollidableObjects go to collide_in_view and non_collide_in_view. In some
cities parts of the scene move as well, such as lifts.
================
*/
void DRAW_SplineAndTerrain(void)
{
    int i;
    int k;
    int num_of_spline_points;
    short viewable_section;
    short in_cone;
    u_char do_once_only_1;
    u_char do_once_only_2;
    u_char do_once_only_3;

    num_of_spline_points = terrain_data[current_terrain].number_of_sections + 5;    // not used

    sections_drawn = 0;
    collides_drawn = 0;
    polys_drawn = 0;
    poly_count_for_high_buildings = 0;
    non_collides_drawn = 0;
    high_building_sections = 0;

    do_once_only_1 = 1;
    do_once_only_2 = 1;
    do_once_only_3 = 1;

    DRAW_setupviewcone();

    for (i = 0; i < terrain_data[current_terrain].number_of_sections; i++) {
        viewable_section = terrain_data[current_terrain].sections_on_spline[i];

        in_cone = DRAW_IsItInViewCone(viewable_section);

        if (current_terrain == viewable_section) {
            in_cone = 1;
        }
        if (in_cone == 1) {
            if (polys_drawn < tphHOW) {
                if (current_terrain_overlap[0] != -1 && do_once_only_1 == 1) {
                    polys_drawn += terrain_data[current_terrain_overlap[0]].number_of_polys;
                    do_once_only_1 = 0;
                }
                if (current_terrain_overlap[1] != -1 && do_once_only_2 == 1) {
                    polys_drawn += terrain_data[current_terrain_overlap[1]].number_of_polys;
                    do_once_only_2 = 0;
                }
                if (current_terrain_overlap[2] != -1 && do_once_only_3 == 1) {
                    polys_drawn += terrain_data[current_terrain_overlap[2]].number_of_polys;
                    do_once_only_3 = 0;
                }

                specials_to_switch_on[sections_drawn] = viewable_section;
                polys_drawn += terrain_data[viewable_section].number_of_polys;
                sections_drawn++;
            }

            if (poly_count_for_high_buildings < 25000) {
                if (terrain_data[viewable_section].high_buildings_present == 1) {
                    high_building_areas[high_building_sections] = viewable_section;
                    poly_count_for_high_buildings += terrain_data[viewable_section].number_of_polys;
                    high_building_sections++;
                }
            }
        }
    }

    // the first ones of these also show their objects
    polys_drawn_collides = 0;
    for (i = 0; i < sections_drawn; i++) {
        if (polys_drawn_collides < 6850) {
            collide_in_view[collides_drawn] = specials_to_switch_on[i];
            collides_drawn++;
        }

        if (polys_drawn_collides < 7000) {
            non_collide_in_view[non_collides_drawn] = specials_to_switch_on[i];
            non_collides_drawn++;
        }

        polys_drawn_collides += terrain_data[specials_to_switch_on[i]].number_of_polys;
    }

    // everything is made invisible, and the chosen pieces visible again
    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        NuSpecialSetAttr(&terrain_data[i].special_obj, NUSP_VISIBLE, 0, NUSP_END);

        if (terrain_data[i].high_buildings_present == 1) {
            NuSpecialSetAttr(&terrain_data[i].high_buildings, NUSP_VISIBLE, 0, NUSP_END);
        }
    }

    if (old_current_terrain != current_terrain) {
        if (current_terrain == -1) {
            current_terrain = old_current_terrain;
        }
        old_current_terrain = current_terrain;
    }

    if (current_terrain_overlap[0] != -1) {
        NuSpecialSetAttr(&terrain_data[current_terrain_overlap[0]].special_obj, NUSP_VISIBLE, 1, NUSP_END);

        if (terrain_data[current_terrain_overlap[0]].high_buildings_present == 1) {
            NuSpecialSetAttr(&terrain_data[current_terrain_overlap[0]].high_buildings, NUSP_VISIBLE, 1, NUSP_END);
        }
    }

    if (current_terrain_overlap[1] != -1) {
        NuSpecialSetAttr(&terrain_data[current_terrain_overlap[1]].special_obj, NUSP_VISIBLE, 1, NUSP_END);

        if (terrain_data[current_terrain_overlap[1]].high_buildings_present == 1) {
            NuSpecialSetAttr(&terrain_data[current_terrain_overlap[1]].high_buildings, NUSP_VISIBLE, 1, NUSP_END);
        }
    }

    if (current_terrain_overlap[2] != -1) {
        NuSpecialSetAttr(&terrain_data[current_terrain_overlap[2]].special_obj, NUSP_VISIBLE, 1, NUSP_END);

        if (terrain_data[current_terrain_overlap[2]].high_buildings_present == 1) {
            NuSpecialSetAttr(&terrain_data[current_terrain_overlap[2]].high_buildings, NUSP_VISIBLE, 1, NUSP_END);
        }
    }

    for (i = 0; i < sections_drawn; i++) {
        k = specials_to_switch_on[i];
        NuSpecialSetAttr(&terrain_data[k].special_obj, NUSP_VISIBLE, 1, NUSP_END);
    }

    if (NO_DISTANCE == 0) {
        for (i = 0; i < high_building_sections; i++) {
            k = high_building_areas[i];
            NuSpecialSetAttr(&terrain_data[k].high_buildings, NUSP_VISIBLE, 1, NUSP_END);
        }
    }

    if (red_arrows_in_level == 1) {
        DRAW_TheRedAnimationArrows(number_of_red_arrows, red_arrows);
    }

    if (city_level == CITY_A2G || city_level == CITY_R2U || city_level == CITY_P2P || city_level == CITY_M2U
            || city_level == CITY_N2N || city_level == CITY_S2S) {
        if (anim_reset) {
            anim_reset--;
            TerrainPlatformOldUpdate();
            NuGScnRndr2(scene_ptr_a1, -scene_ptr_a1->instanimblock->ltime + anim_pos_for_scene_n);
            scene_ptr_a1->instanimblock->ltime = anim_pos_for_scene_n;
            TerrainPlatformNewUpdate();
        } else {
            TerrainPlatformOldUpdate();
            if (paused == 0) {
                NuGScnRndr2(scene_ptr_a1, anim_spd_for_scene_n);
                if (anim_spd_for_scene_n != 0.0f) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_lift = 1;
                } else {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_lift = 0;
                }
            } else {
                Wreckless_Sound.Menu.Fire_And_Forget.play_lift = 0;
                NuGScnRndr2(scene_ptr_a1, 0.0f);
            }
            TerrainPlatformNewUpdate();
        }
        if (anim_spd_for_scene_n != 0.0f && anim_stop_pos >= 0.0f) {
            if (scene_ptr_a1->instanimblock->ltime >= anim_stop_pos) {
                anim_spd_for_scene_n = 0.0f;
            }
        }
        return;
    }

    NuGScnRndr(scene_ptr_a1);
}

/*
================
DRAW_checkviewcone

Returns 1 when a point lies in the widened view cone, cone[2] and cone[3]. The height doesn't count.
================
*/
int DRAW_checkviewcone(NUVEC *pos)
{
    if (insideline(pos->x, pos->z, cone[2].vertex1.x, cone[2].vertex1.z, cone[2].vertex2.x, cone[2].vertex2.z)) {
        if (insideline(pos->x, pos->z, cone[3].vertex2.x, cone[3].vertex2.z, cone[3].vertex1.x, cone[3].vertex1.z)) {
            return 1;
        }
    }

    return 0;
}

/*
================
DRAW_setupviewcone

Works out the borders of the view on the ground, 2000 long, for camera_3 in a replay and for camera_1
otherwise: cone[0] on the right, cone[1] on the left. cone[2] and cone[3] are the same lines, moved outwards
by conedistance.
================
*/
void DRAW_setupviewcone(void)
{
    NUVEC left_cone;
    NUVEC right_cone;

    if (SS_game_state == INGAME_REPLAY) {
        // 16380 is nearly a quarter of a circle (0x4000), and 0x2000 the eighth to each side that is in view
        right_cone.z = SIN16(16380.0f - (camera_3.rot.y + 0x2000)) * 2000.0f + camera_3.pos.z;
        right_cone.x = COS16(16380.0f - (camera_3.rot.y + 0x2000)) * 2000.0f + camera_3.pos.x;
        right_cone.y = camera_3.pos.y;

        left_cone.z = SIN16(16380.0f - (camera_3.rot.y - 0x2000)) * 2000.0f + camera_3.pos.z;
        left_cone.x = COS16(16380.0f - (camera_3.rot.y - 0x2000)) * 2000.0f + camera_3.pos.x;
        left_cone.y = camera_3.pos.y;

        cone[0].vertex1.x = camera_3.pos.x;
        cone[1].vertex1.x = camera_3.pos.x;
        cone[0].vertex1.y = camera_3.pos.y;
        cone[1].vertex1.y = camera_3.pos.y;
        cone[0].vertex1.z = camera_3.pos.z;
        cone[1].vertex1.z = camera_3.pos.z;
        cone[0].vertex2.x = right_cone.x;
        cone[1].vertex2.x = left_cone.x;
        cone[0].vertex2.y = right_cone.y;
        cone[1].vertex2.y = left_cone.y;
        cone[0].vertex2.z = right_cone.z;
        cone[1].vertex2.z = left_cone.z;

        cone[2].vertex1.x = camera_3.pos.x + conedistance * COS16(camera_3.rot.y);
        cone[2].vertex1.z = camera_3.pos.z + conedistance * COS16(camera_3.rot.y + 0x4000);
        cone[2].vertex1.y = camera_3.pos.y;
        cone[2].vertex2.x = right_cone.x + conedistance * COS16(camera_3.rot.y);
        cone[2].vertex2.z = right_cone.z + conedistance * COS16(camera_3.rot.y + 0x4000);
        cone[2].vertex2.y = camera_3.pos.y;

        cone[3].vertex1.x = camera_3.pos.x - conedistance * COS16(camera_3.rot.y);
        cone[3].vertex1.z = camera_3.pos.z - conedistance * COS16(camera_3.rot.y + 0x4000);
        cone[3].vertex1.y = camera_3.pos.y;
        cone[3].vertex2.x = left_cone.x - conedistance * COS16(camera_3.rot.y);
        cone[3].vertex2.z = left_cone.z - conedistance * COS16(camera_3.rot.y + 0x4000);
        cone[3].vertex2.y = camera_3.pos.y;
    } else {
        right_cone.z = SIN16(16380.0f - (camera_1.rot.y + 0x2000)) * 2000.0f + camera_1.pos.z;
        right_cone.x = COS16(16380.0f - (camera_1.rot.y + 0x2000)) * 2000.0f + camera_1.pos.x;
        right_cone.y = camera_1.pos.y;

        left_cone.z = SIN16(16380.0f - (camera_1.rot.y - 0x2000)) * 2000.0f + camera_1.pos.z;
        left_cone.x = COS16(16380.0f - (camera_1.rot.y - 0x2000)) * 2000.0f + camera_1.pos.x;
        left_cone.y = camera_1.pos.y;

        cone[0].vertex1.x = camera_1.pos.x;
        cone[1].vertex1.x = camera_1.pos.x;
        cone[0].vertex1.y = camera_1.pos.y;
        cone[1].vertex1.y = camera_1.pos.y;
        cone[0].vertex1.z = camera_1.pos.z;
        cone[1].vertex1.z = camera_1.pos.z;
        cone[0].vertex2.x = right_cone.x;
        cone[1].vertex2.x = left_cone.x;
        cone[0].vertex2.y = right_cone.y;
        cone[1].vertex2.y = left_cone.y;
        cone[0].vertex2.z = right_cone.z;
        cone[1].vertex2.z = left_cone.z;

        cone[2].vertex1.x = camera_1.pos.x + conedistance * COS16(camera_1.rot.y);
        cone[2].vertex1.z = camera_1.pos.z + conedistance * COS16(camera_1.rot.y + 0x4000);
        cone[2].vertex1.y = camera_1.pos.y;
        cone[2].vertex2.x = right_cone.x + conedistance * COS16(camera_1.rot.y);
        cone[2].vertex2.z = right_cone.z + conedistance * COS16(camera_1.rot.y + 0x4000);
        cone[2].vertex2.y = camera_1.pos.y;

        cone[3].vertex1.x = camera_1.pos.x - conedistance * COS16(camera_1.rot.y);
        cone[3].vertex1.z = camera_1.pos.z - conedistance * COS16(camera_1.rot.y + 0x4000);
        cone[3].vertex1.y = camera_1.pos.y;
        cone[3].vertex2.x = left_cone.x - conedistance * COS16(camera_1.rot.y);
        cone[3].vertex2.z = left_cone.z - conedistance * COS16(camera_1.rot.y + 0x4000);
        cone[3].vertex2.y = camera_1.pos.y;
    }
}

/*
================
DRAW_IsItInViewCone

Returns 1 when a piece of the terrain is in view: one of its four corners, its centre or one of two more
points lies between cone[0] and cone[1]
================
*/
short DRAW_IsItInViewCone(short terrain_number)
{
    int i;
    NUVEC square[7];

    for (i = 0; i < 4; i++) {
        square[i].x = terrain_data[terrain_number].border_points[i][0];
        square[i].z = terrain_data[terrain_number].border_points[i][1];
    }

    square[4].x = terrain_data[terrain_number].centre_pos.x;
    square[4].z = terrain_data[terrain_number].centre_pos.z;
    square[5].x = terrain_data[terrain_number].check_centre_1.x;
    square[5].z = terrain_data[terrain_number].check_centre_1.z;
    square[6].x = terrain_data[terrain_number].check_centre_2.x;
    square[6].z = terrain_data[terrain_number].check_centre_2.z;

    for (i = 0; i < 7; i++) {
        if (insideline(square[i].x, square[i].z, cone[0].vertex1.x, cone[0].vertex1.z, cone[0].vertex2.x,
                cone[0].vertex2.z)) {
            if (insideline(square[i].x, square[i].z, cone[1].vertex2.x, cone[1].vertex2.z, cone[1].vertex1.x,
                    cone[1].vertex1.z)) {
                return 1;
            }
        }
    }

    return 0;
}

/*
================
DRAW_TheNonCollidableObjects

Draws the objects start to end of non_collide_data, such as trees and street lamps, if they are near enough to
the first car and in view. All have the same type. Lamps get their glow except by day.
================
*/
void DRAW_TheNonCollidableObjects(short start, short end)
{
    int i;
    float dist;
    float dx;
    float dz;
    NON_COLLIDE_OBJECT_TYPE *ptr_to_non_collide_object;
    NUHSPECIAL *ptr_to_special_object;

    ptr_to_non_collide_object = &non_collide_data[start];
    ptr_to_special_object = &non_collide_control_object[non_collide_data[start].object_type].special_obj;

    for (i = start; i <= end; i++) {
        dx = vehicle[0].pos.x - ptr_to_non_collide_object->mtx._30;
        dz = vehicle[0].pos.z - ptr_to_non_collide_object->mtx._32;
        dist = dx * dx + dz * dz;
        if (dist < noncoll_drawdist[ptr_to_non_collide_object->object_type]) {
            if (ptr_to_non_collide_object->object_type == TREE_3 || ptr_to_non_collide_object->object_type == TREE_4
                    || DRAW_checkviewcone((NUVEC *) &ptr_to_non_collide_object->mtx._30)) {
                DRAW_SpecialObject(ptr_to_special_object, &ptr_to_non_collide_object->mtx);

                if (CAR_night_time) {
                    if (ptr_to_non_collide_object->object_type == LIGHT_1) {
                        DRAW_SpecialObject(&non_collide_control_object[GLOW_LIGHT_1].special_obj,
                                &ptr_to_non_collide_object->mtx);
                    }
                    if (ptr_to_non_collide_object->object_type == LIGHT_2) {
                        DRAW_SpecialObject(&non_collide_control_object[GLOW_LIGHT_2].special_obj,
                                &ptr_to_non_collide_object->mtx);
                    }
                    if (ptr_to_non_collide_object->object_type == LIGHT_3) {
                        DRAW_SpecialObject(&non_collide_control_object[GLOW_LIGHT_3].special_obj,
                                &ptr_to_non_collide_object->mtx);
                    }
                }
            }
        }

        ptr_to_non_collide_object++;
    }
}

/*
================
DRAW_AndCollideObjects

Draws the objects start to end of collide_object_data, all of one type, if they are near enough to the first
car and in view. Objects that were hit play their animation or, if they are light (types 0 to 6), fly away.
The others are tested for cars: in every frame up to 20 from the camera, in every second up to 75, and in
every fourth beyond.

position_of_object isn't set in a pause and for objects that were hit, but type 16, the barrels, draws its haze
there all the same.
================
*/
void DRAW_AndCollideObjects(short start, short end, short object_type)
{
    NUVEC position_of_object;
    int damaged_object;
    float animation_speed;
    int end_animation_object;
    int end_frame;
    int i;
    int j;
    int temp;
    COLLIDE_OBJECT_TYPE *ptr_to_collide_object;
    NUHSPECIAL *ptr_to_special_object;
    OBJECT_TYPE_CONTROL *ptr_to_control_object;
    float temp_distance_x;
    float temp_distance_z;
    float temp_distance;
    float dist;
    float dx;
    float dz;

    if (collide_draw_distance[object_type] <= 0.0f) {
        return;
    }
    ptr_to_collide_object = &collide_object_data[start];

    for (i = start; i <= end; i++) {
        dx = vehicle[0].pos.x - ptr_to_collide_object->mtx._30;
        dz = vehicle[0].pos.z - ptr_to_collide_object->mtx._32;
        dist = dx * dx + dz * dz;
        if (dist < collide_draw_distance[object_type]) {
            if (DRAW_checkviewcone((NUVEC *) &ptr_to_collide_object->mtx._30)) {
                if (ptr_to_collide_object->contact == 0 && paused == 0) {
                    position_of_object.x = ptr_to_collide_object->mtx._30;
                    position_of_object.y = ptr_to_collide_object->mtx._31;
                    position_of_object.z = ptr_to_collide_object->mtx._32;

                    temp_distance_z = position_of_object.z - camera_1.pos.z;
                    temp_distance_x = position_of_object.x - camera_1.pos.x;
                    if (temp_distance_x < 0.0f) {
                        temp_distance_x = -temp_distance_x;
                    }
                    if (temp_distance_z < 0.0f) {
                        temp_distance_z = -temp_distance_z;
                    }
                    if (temp_distance_x > temp_distance_z) {
                        temp_distance = temp_distance_x;
                    } else {
                        temp_distance = temp_distance_z;
                    }
                    if (temp_distance <= 20.0f) {
                        COLL_OBJ_get_box_cars_for_collision(position_of_object.x, position_of_object.z,
                                ptr_to_collide_object, i);
                    } else if (temp_distance > 20.0f && temp_distance <= 75.0f) {
                        if (every_2_frames) {
                            COLL_OBJ_get_box_cars_for_collision(position_of_object.x, position_of_object.z,
                                    ptr_to_collide_object, i);
                        }
                    } else if (temp_distance > 75.0f && temp_distance <= 130.0f) {
                        if (every_4_frames) {
                            COLL_OBJ_get_box_cars_for_collision(position_of_object.x, position_of_object.z,
                                    ptr_to_collide_object, i);
                        }
                    } else {
                        if (every_4_frames_2) {
                            COLL_OBJ_get_box_cars_for_collision(position_of_object.x, position_of_object.z,
                                    ptr_to_collide_object, i);
                        }
                    }
                }
            } else {
                if (ptr_to_collide_object->contact) {
                    ptr_to_collide_object->current_frame = 4000.0f;
                }
skip:
                ptr_to_collide_object++;
                continue;
            }
        } else {
            goto skip;
        }

        if (object_type == 16) {
            position_of_object.y += 10.0f;
            HAZE_DrawHaze(&position_of_object);
            position_of_object.y -= 10.0f;
        }

        if (collide_dim_sums) {
            if (ptr_to_collide_object->contact == 0) {
                OVERLAYS_Draw2DTargetsOverCollidableObjects(&position_of_object, object_type);
            }
        }

        ptr_to_control_object = &control_object[object_type];
        ptr_to_special_object = ptr_to_control_object->special_obj;
        if (ptr_to_collide_object->contact) {
            end_frame = ptr_to_control_object->animations_frames[0][1];
            damaged_object = ptr_to_control_object->destroyed_object[0];
            if (ptr_to_control_object->number_of_special_animations >= 2) {
                temp = ptr_to_collide_object->animation_to_play;
                end_frame = ptr_to_control_object->animations_frames[temp - 1][1];
                damaged_object = ptr_to_control_object->destroyed_object[temp - 1];
            }

            if (ptr_to_collide_object->current_frame < end_frame) {
                if (paused == 0 && moveallowed) {
                    animation_speed = ptr_to_control_object->animation_speed;
                    ptr_to_collide_object->current_frame += animation_speed;
                }
                end_animation_object = ptr_to_control_object->end_animating_object;
                if (object_type == 56) {
                    for (j = 1; j <= end_animation_object; j++) {
                        DRAW_SpecialObjectWithAnimation_and_effect(&ptr_to_special_object[j],
                                &ptr_to_collide_object->mtx, ptr_to_collide_object->current_frame);
                    }
                } else if (nodraw == 0) {
                    for (j = 1; j <= end_animation_object; j++) {
                        DRAW_SpecialObjectWithAnimation(&ptr_to_special_object[j], &ptr_to_collide_object->mtx,
                                ptr_to_collide_object->current_frame);
                    }
                }
            } else if (object_type != 56) {
                if (object_type >= 7) {
                    if (nodraw == 0) {
                        DRAW_SpecialObject(&ptr_to_special_object[damaged_object], &ptr_to_collide_object->mtx);
                    }
                } else {
                    if (ptr_to_collide_object->reached_final_position == 0) {
                        if (paused == 0 && moveallowed) {
                            DRAW_AnimateThePhysicsBasedObjects(ptr_to_collide_object, object_type);
                        }
                    }
                    if (nodraw == 0) {
                        DRAW_SpecialObject(&ptr_to_special_object[damaged_object], &ptr_to_collide_object->mtx);
                    }
                }
            }
        } else if (nodraw == 0) {
            DRAW_SpecialObject(ptr_to_special_object, &ptr_to_collide_object->mtx);
        }

        ptr_to_collide_object++;
    }
}

/*
================
DRAW_SpecialObject

Draws an object of a scene with its own matrix, followed by the given one
================
*/
void DRAW_SpecialObject(NUHSPECIAL *special_obj, NUMTX *matrix)
{
    NUMTX new_matrix;

    new_matrix = special_obj->special->instance->mtx;
    NuMtxMul(&new_matrix, &new_matrix, matrix);
    NuSpecialDrawAt(special_obj, &new_matrix);
}

/*
================
DRAW_SpecialObjectWithAnimation

The same as DRAW_SpecialObject, at one frame of the object's animation
================
*/
void DRAW_SpecialObjectWithAnimation(NUHSPECIAL *special_obj, NUMTX *matrix, float frame)
{
    NUMTX new_matrix;

    special_obj->special->instance->anim->ltime = frame;
    NuGScnUpdate(special_obj->scene, 0.0f);
    special_obj->special->instance->anim->ltime = frame;

    new_matrix = special_obj->special->instance->anim->mtx;
    NuMtxMul(&new_matrix, &new_matrix, matrix);
    NuSpecialDrawAt(special_obj, &new_matrix);
}

/*
================
DRAW_SpecialObjectWithAnimation_and_effect

The same as DRAW_SpecialObjectWithAnimation. The object also does the damage of a rocket where it is.
================
*/
void DRAW_SpecialObjectWithAnimation_and_effect(NUHSPECIAL *special_obj, NUMTX *matrix, float frame)
{
    NUMTX new_matrix;

    special_obj->special->instance->anim->ltime = frame;
    NuGScnUpdate(special_obj->scene, 0.0f);
    special_obj->special->instance->anim->ltime = frame;

    new_matrix = special_obj->special->instance->anim->mtx;
    NuMtxMul(&new_matrix, &new_matrix, matrix);
    if (nodraw == 0) {
        NuSpecialDrawAt(special_obj, &new_matrix);
    }
    ROCKET_do_damage(new_matrix._30, new_matrix._31, new_matrix._32);
}

/*
================
DRAW_AnimateThePhysicsBasedObjects

Moves a light object on that was hit: it slows down, flies in a curve and turns. The flight ends when it is
below the ground, which is tested in every fourth frame.
================
*/
void DRAW_AnimateThePhysicsBasedObjects(COLLIDE_OBJECT_TYPE *ptr_to_collide_object, u_char object_type)
{
    float a = -10.8f;
    NUVEC temp_position;

    ptr_to_collide_object->linear_velocity.x *= 0.95f;
    ptr_to_collide_object->linear_velocity.y *= 0.95f;
    ptr_to_collide_object->linear_velocity.z *= 0.95f;

    ptr_to_collide_object->contact_magnitude =
            ptr_to_collide_object->linear_velocity.x * ptr_to_collide_object->linear_velocity.x
            + ptr_to_collide_object->linear_velocity.y * ptr_to_collide_object->linear_velocity.y
            + ptr_to_collide_object->linear_velocity.z * ptr_to_collide_object->linear_velocity.z;

    if (moveallowed) {
        ptr_to_collide_object->current_frame += 0.05f;
    }

    temp_position.x = ptr_to_collide_object->mtx._30 += ptr_to_collide_object->linear_velocity.x;

    temp_position.y = ptr_to_collide_object->mtx._31 =
            a * 0.5f * (ptr_to_collide_object->current_frame * ptr_to_collide_object->current_frame)
            + ptr_to_collide_object->current_frame * 8.0f + ptr_to_collide_object->orig_y;

    temp_position.z = ptr_to_collide_object->mtx._32 += ptr_to_collide_object->linear_velocity.z;

    if (object_type < 5) {
        NuMtxPreRotateY(&ptr_to_collide_object->mtx,
                ptr_to_collide_object->contact_magnitude * (ptr_to_collide_object->random_number * 7.0f));
        NuMtxPreRotateZ(&ptr_to_collide_object->mtx,
                ptr_to_collide_object->contact_magnitude * (ptr_to_collide_object->random_number * 3.0f));
    } else if (object_type == 5 || object_type == 6) {
        NuMtxPreRotateX(&ptr_to_collide_object->mtx,
                ptr_to_collide_object->contact_magnitude * (ptr_to_collide_object->random_number * 8.0f));
    }

    if (object_type == 0) {
        if (scanline_variable == 0) {
            if (ptr_to_collide_object->mtx._31 < NewShadow(&temp_position, 0.0f, 0.0f, 0)) {
                ptr_to_collide_object->reached_final_position = 1;
            }
        }
    } else if (object_type == 1) {
        if (scanline_variable == 1) {
            if (ptr_to_collide_object->mtx._31 < NewShadow(&temp_position, 0.0f, 0.0f, 0)) {
                ptr_to_collide_object->reached_final_position = 1;
            }
        }
    } else {
        if (scanline_variable == 2) {
            if (ptr_to_collide_object->mtx._31 < NewShadow(&temp_position, 0.0f, 0.0f, 0)) {
                ptr_to_collide_object->reached_final_position = 1;
            }
        }
    }
}

/*
================
DRAW_setup_collidables_onmap

Collects the dim sum stands (types 30 to 35) for the map, 192 at the most
================
*/
void DRAW_setup_collidables_onmap(void)
{
    int lp;
    int num;

    num = 0;
    for (lp = 0; lp < number_of_collides_in_city; lp++) {
        if (num < 192) {
            switch (collide_object_data[lp].object_type) {
            default:
                break;
            case 30:
            case 31:
            case 32:
            case 33:
            case 34:
            case 35:
                collidables_onmap[num].pos.x = collide_object_data[lp].mtx._30;
                collidables_onmap[num].pos.y = collide_object_data[lp].mtx._31;
                collidables_onmap[num].pos.z = collide_object_data[lp].mtx._32;
                collidables_onmap[num].id = lp;
                collidables_onmap[num].type = 7;
                collidables_onmap[num].hit = 0;
                num++;
                break;
            }
        }
    }
    number_of_collidables_onmap = num;
}

float drawonmap_distance = 524288.0f;    // the square of it

/*
================
DRAW_DrawCollidablesOnMap

Puts the dim sum stands on the map that are near the first car and haven't been hit
================
*/
void DRAW_DrawCollidablesOnMap(void)
{
    int lp;
    float dx;
    float dz;

    for (lp = 0; lp < number_of_collidables_onmap; lp++) {
        if (!collidables_onmap[lp].hit) {
            if (collide_object_data[collidables_onmap[lp].id].contact) {
                collidables_onmap[lp].hit = 1;
            } else {
                dx = vehicle[0].pos.x - collidables_onmap[lp].pos.x;
                dz = vehicle[0].pos.z - collidables_onmap[lp].pos.z;
                if (dx * dx + dz * dz < drawonmap_distance) {
                    OVERLAYS_AddPositionsOfOtherObjects(&collidables_onmap[lp].pos, collidables_onmap[lp].type, NULL);
                }
            }
        }
    }
}

/*
================
DRAW_TheRedAnimationArrows

Moves and draws the red arrows of the current group (arrow_group) that stand on pieces of the terrain in view.
ptr_arrow isn't used.
================
*/
void DRAW_TheRedAnimationArrows(short number_of_arrows, RED_ARROW_TYPE *ptr_arrow)
{
    int i;
    int j;
    int k;

    for (i = 0; i < sections_drawn; i++) {
        k = specials_to_switch_on[i];

        for (j = 0; j < number_of_arrows; j++) {
            if (k == red_arrows[j].terrain_number) {
                if (red_arrows[j].arrow_group == arrow_group) {
                    if (red_arrows[j].current_frame > red_arrows[j].animation_frames * 3000) {
                        red_arrows[j].current_frame = 0.0f;
                    } else {
                        if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
                            red_arrows[j].current_frame += 0.3f;
                        }
                    }
                    DRAW_SpecialObjectWithAnimation(&red_arrows[j].special_object, &red_arrows[j].mtx,
                            red_arrows[j].current_frame);
                }
            }
        }
    }
}

/*
================
Reset_anim

Stops the moving parts of the scene and sets them to start_pos. This is repeated for start_delay frames, at
least once.
================
*/
void Reset_anim(float start_pos, int start_delay)
{
    anim_pos_for_scene_n = start_pos;
    anim_reset = start_delay;
    if (anim_reset == 0) {
        anim_reset++;
    }
    anim_spd_for_scene_n = 0.0f;
}

/*
================
Start_anim

Moves the parts of the scene on with the given speed until stop_pos; if that is negative, they don't stop
================
*/
void Start_anim(float speed, float stop_pos)
{
    anim_spd_for_scene_n = speed;
    anim_stop_pos = stop_pos;
}
