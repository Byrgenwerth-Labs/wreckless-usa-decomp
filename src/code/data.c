// data.c -- the objects that can be hit, the trees and the lights of a city: where they stand and what they
// look like when they break

#include "common.h"

short norms_counter = 0;    // entries in numbers_done
NUVEC arrow_pos = { 701.957f, 80.0f, 7082.24f };
short objects_unaccounted = 0;
short non_collide_not_counted = 0;
int objects_used_in_scene = 0;
int game_time;    // of this mission, in frames
short game_collides_hit;
short game_cars_hit;
RED_ARROW_TYPE red_arrows[20];
OBJECT_TYPE_CONTROL control_object[74];    // how each type of object breaks
NON_COLLIDE_OBJECT_CONTROL non_collide_control_object[NUMBER_OF_NON_COLLIDABLE_OBJECT_TYPE];
NON_COLLIDE_OBJECT_TYPE *non_collide_data;
COLLIDE_OBJECT_TYPE *collide_object_data;    // sorted by piece of the city and by type
short number_of_collides_in_city;
short number_of_non_collides_in_city;
short number_of_red_arrows;
short red_arrows_in_level;    // 1 if the mission has arrows on the road
short tree3_cnt;
short tree4_cnt;
short tree7_cnt;
short tree9_cnt;
short tree8_cnt;
short tree10_cnt;
short number_of_trees_in_scene;
short printed_name[250];    // how often each name was found; for the messages only
short numbers_done[250];    // the numbers of the names, in the order in which they were found
short curr_object;    // the number of the name that was found last
collidable_outputfile_struct collidable_outputfile;
int loaded_collidable_data;
short seat_r2u;    // not used

/*
================
load_collidable_datafile

Reads the finished tables of objects and trees for the city from its file. loaded_collidable_data is 1 when
the file could be opened, even if it has another version and nothing was read.
================
*/
void load_collidable_datafile(void)
{
    NUFILE file;
    unsigned char *bptr;
    int length;

    switch (city_level) {
    default:
        return;
        break;
    case CITY_I2L:
        if (SNDMAN_Mission_Level == 11) {
            file = NuFileOpen("scene\\coll_b2.dat", NUFILE_READ);
        } else if (CAR_night_time == NIGHT_TIME) {
            file = NuFileOpen("scene\\coll_a6.dat", NUFILE_READ);
        } else {
            file = NuFileOpen("scene\\coll_i2l.dat", NUFILE_READ);
        }
        break;
    case CITY_A2G:
        file = NuFileOpen("scene\\coll_a2g.dat", NUFILE_READ);
        break;
    case CITY_S2S:
        file = NuFileOpen("scene\\coll_s2s.dat", NUFILE_READ);
        break;
    case CITY_O2O:
        file = NuFileOpen("scene\\coll_o2o.dat", NUFILE_READ);
        break;
    case CITY_N2N:
        file = NuFileOpen("scene\\coll_n2n.dat", NUFILE_READ);
        break;
    case CITY_P2P:
        file = NuFileOpen("scene\\coll_p2p.dat", NUFILE_READ);
        break;
    case CITY_R2U:
        file = NuFileOpen("scene\\coll_r2u.dat", NUFILE_READ);
        break;
    case CITY_M2U:
        file = NuFileOpen("scene\\coll_m2u.dat", NUFILE_READ);
        break;
    }
    loaded_collidable_data = 0;

    if (file) {
        bptr = (unsigned char *) &collidable_outputfile;
        length = sizeof(collidable_outputfile);
        NuFileRead(file, bptr, length);
        if (collidable_outputfile.version == 7) {
            bptr = (unsigned char *) collide_object_data;
            length = collidable_outputfile.total_collidable_objects * sizeof(COLLIDE_OBJECT_TYPE);
            NuFileRead(file, bptr, length);

            bptr = (unsigned char *) non_collide_data;
            length = collidable_outputfile.total_noncollidable_objects * sizeof(NON_COLLIDE_OBJECT_TYPE);
            NuFileRead(file, bptr, length);

            bptr = (unsigned char *) index_to_collide_object;
            length = sizeof(index_to_collide_object);
            NuFileRead(file, bptr, length);

            bptr = (unsigned char *) index_to_non_collide_object;
            length = sizeof(index_to_non_collide_object);
            NuFileRead(file, bptr, length);
        }
        NuFileClose(file);
        loaded_collidable_data = 1;
    }
}

/*
================
save_collidable_datafile

Writes the tables of objects and trees for the city to its file, for load_collidable_datafile. Stops for ever
when the file can't be opened. In the city I2L, mission 1, which is at night, has a file of its own; the loader
takes that one for all missions at night.
================
*/
void save_collidable_datafile(void)
{
    NUFILE file;
    unsigned char *bptr;
    int length;

    switch (city_level) {
    default:
        return;
        break;
    case CITY_I2L:
        if (SNDMAN_Mission_Level == 1) {
            file = NuFileOpen("scene\\coll_a6.dat", NUFILE_WRITE);
        } else if (SNDMAN_Mission_Level == 11) {
            file = NuFileOpen("scene\\coll_b2.dat", NUFILE_WRITE);
        } else {
            file = NuFileOpen("scene\\coll_i2l.dat", NUFILE_WRITE);
        }
        break;
    case CITY_A2G:
        file = NuFileOpen("scene\\coll_a2g.dat", NUFILE_WRITE);
        break;
    case CITY_S2S:
        file = NuFileOpen("scene\\coll_s2s.dat", NUFILE_WRITE);
        break;
    case CITY_O2O:
        file = NuFileOpen("scene\\coll_o2o.dat", NUFILE_WRITE);
        break;
    case CITY_N2N:
        file = NuFileOpen("scene\\coll_n2n.dat", NUFILE_WRITE);
        break;
    case CITY_P2P:
        file = NuFileOpen("scene\\coll_p2p.dat", NUFILE_WRITE);
        break;
    case CITY_R2U:
        file = NuFileOpen("scene\\coll_r2u.dat", NUFILE_WRITE);
        break;
    case CITY_M2U:
        file = NuFileOpen("scene\\coll_m2u.dat", NUFILE_WRITE);
        break;
    }
    if (!file) {
        printf("NuFileOpen failed.\n");
        while (1) {
        }
    }

    collidable_outputfile.version = 7;
    collidable_outputfile.total_collidable_objects = number_of_collides_in_city;
    collidable_outputfile.total_noncollidable_objects = number_of_non_collides_in_city;
    bptr = (unsigned char *) &collidable_outputfile;
    length = sizeof(collidable_outputfile);
    NuFileWrite(file, bptr, length);

    bptr = (unsigned char *) collide_object_data;
    length = collidable_outputfile.total_collidable_objects * sizeof(COLLIDE_OBJECT_TYPE);
    NuFileWrite(file, bptr, length);

    bptr = (unsigned char *) non_collide_data;
    length = collidable_outputfile.total_noncollidable_objects * sizeof(NON_COLLIDE_OBJECT_TYPE);
    NuFileWrite(file, bptr, length);

    bptr = (unsigned char *) index_to_collide_object;
    length = sizeof(index_to_collide_object);
    NuFileWrite(file, bptr, length);

    bptr = (unsigned char *) index_to_non_collide_object;
    length = sizeof(index_to_non_collide_object);
    NuFileWrite(file, bptr, length);

    NuFileClose(file);
}

/*
================
DATA_LoadTheCollidableObjects

Gets the tables of objects, trees and lights for city_level: from the finished file, or worked out from the
scenes when there is none. With do_shadow 1 the file isn't read; the objects are laid on the ground and the
file is written again. After that the arrows on the road of the mission are read.
================
*/
void DATA_LoadTheCollidableObjects(short do_shadow)
{
    NUHSPECIAL temp_special_object;
    char temp_name[35];
    char temp_name_2[35];
    int i;
    int q;
    NUGSCENE *objects_ptr_1;
    NUGSCENE *tree_lights_ptr;
    char *temp_buffer_for_stuff_gsc;
    char arrow_name[40];
    VARIPTR temp_scene_buffer;
    VARIPTR t_vari;
    RED_ARROW_TYPE *temp_buffer_for_red_arrows;
    NUGSCENE *red_arrows_placement_ptr;
    RED_ARROW_TYPE *temp_arrow_ptr;
    NUHSPECIAL temp_arrow_special;
    COLLIDE_OBJECT_TYPE *temp_buffer_index_ptr;
    NON_COLLIDE_OBJECT_TYPE *temp_buffer_non_collide;
    COLLIDE_OBJECT_TYPE *start_of_collide_object_type_ptr;
    NON_COLLIDE_OBJECT_TYPE *start_of_non_collide_type_ptr;

    if (city_level == CITY_A2G) {
        number_of_non_collides_in_city = 2629;
        number_of_collides_in_city = 6332;
    } else if (city_level == CITY_S2S) {
        number_of_non_collides_in_city = 257;
        number_of_collides_in_city = 338;
    } else if (city_level == CITY_O2O) {
        number_of_non_collides_in_city = 1;
        number_of_collides_in_city = 273;
    } else if (city_level == CITY_N2N) {
        number_of_non_collides_in_city = 1;
        number_of_collides_in_city = 915;
    } else if (city_level == CITY_P2P) {
        number_of_non_collides_in_city = 1;
        number_of_collides_in_city = 1;
    } else if (city_level == CITY_R2U) {
        number_of_non_collides_in_city = 1756;
        number_of_collides_in_city = 3957;
    } else if (city_level == CITY_M2U) {
        number_of_non_collides_in_city = 3214;
        number_of_collides_in_city = 5372;
    } else if (city_level == CITY_I2L) {
        number_of_non_collides_in_city = 1227;
        number_of_collides_in_city = 8166;
    }
    non_collide_data = (NON_COLLIDE_OBJECT_TYPE *) ALLOC_mem(number_of_non_collides_in_city
            * sizeof(NON_COLLIDE_OBJECT_TYPE));
    collide_object_data = (COLLIDE_OBJECT_TYPE *) ALLOC_mem(number_of_collides_in_city * sizeof(COLLIDE_OBJECT_TYPE));

    if (do_shadow == 0) {
        load_collidable_datafile();
    }
    // without the data file everything is worked out again from the scenes
    if (loaded_collidable_data == 0) {
        temp_buffer_for_stuff_gsc = NuMemAllocFn(35000000, "code/data.c", 283);
        temp_scene_buffer.voidptr = temp_buffer_for_stuff_gsc;

        // the second argument is the end of the buffer, as nu2's union of pointers
        if (city_level == CITY_I2L) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\world\\4stuff2.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\world\\4_tl_i2l.gsc");
        }

        if (city_level == CITY_A2G) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\world\\4stuff3.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\world\\4_tl_a2g.gsc");
        }

        if (city_level == CITY_S2S) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worlds2s\\4stuff4.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worlds2s\\4_tl_s2s.gsc");
        }

        if (city_level == CITY_O2O) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worldo2o\\4stuff5.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worldo2o\\4_tl_o2o.gsc");
        }

        if (city_level == CITY_N2N) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worldn2n\\4stuff6.gsc");

            // the trees and lights of O2O are read here, too
            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worldo2o\\4_tl_o2o.gsc");
        }

        if (city_level == CITY_P2P) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worldp2p\\4stuff7.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worldp2p\\4_tl_p.gsc");
        }

        if (city_level == CITY_R2U) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worldr2u\\4stuff8.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worldr2u\\4_tl_r.gsc");
        }

        if (city_level == CITY_M2U) {
            objects_ptr_1 = NuGScnRead(&temp_scene_buffer, (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000),
                    "scene\\wrek\\worldm2u\\4stuff9.gsc");

            tree_lights_ptr = NuGScnRead(&temp_scene_buffer,
                    (VARIPTR) (void *) (temp_buffer_for_stuff_gsc + 35000000), "scene\\wrek\\worldm2u\\4_tl_m.gsc");
        }

        start_of_collide_object_type_ptr = NuMemAllocFn(number_of_collides_in_city * sizeof(COLLIDE_OBJECT_TYPE),
                "code/data.c", 368);

        temp_buffer_index_ptr = start_of_collide_object_type_ptr;

        start_of_non_collide_type_ptr = NuMemAllocFn(number_of_non_collides_in_city * sizeof(NON_COLLIDE_OBJECT_TYPE),
                "code/data.c", 372);

        temp_buffer_non_collide = start_of_non_collide_type_ptr;
    }

    if (loaded_collidable_data == 0) {
        float temp;
        float temp2;
        float new_height;
        NUVEC temp_vector;
        NUVEC offset = { 0.0f, 0.0f, 10.0f };
        NUVEC temp_pos;

        // Each object of the scene gets its type from its name. Types from 74 on aren't kept: the next object
        // overwrites the entry
        objects_used_in_scene = 0;
        TerrainSetCur(collision_ptr_all);

        for (i = 0; i < objects_ptr_1->numspecial; i++) {
            u_char lenght_of_string;

            strcpy(temp_name, objects_ptr_1->specials[i].name);
            NuSpecialFind(objects_ptr_1, &temp_special_object, temp_name);
            NuSpecialGetMtx(&temp_special_object, &temp_buffer_index_ptr->mtx);

            lenght_of_string = strlen(temp_name);

            for (q = 0; q < lenght_of_string; q++) {
                temp_name[q] = temp_name[q] >= 'A' && temp_name[q] <= 'Z' ? temp_name[q] + ('a' - 'A') : temp_name[q];
            }
            strcpy(temp_name_2, temp_name);

            if (!strncmp(temp_name_2, "col_s_bencha", 12)) {
                temp_buffer_index_ptr->object_type = 10;
                printed_name[0]++;
                curr_object = 0;
            } else if (!strncmp(temp_name_2, "col_y_saku_d", 12)) {
                temp_buffer_index_ptr->object_type = 0;
                printed_name[1]++;
                curr_object = 1;
            } else if (!strncmp(temp_name_2, "col_y_corn_a", 12)) {
                temp_buffer_index_ptr->object_type = 9;
                printed_name[2]++;
                curr_object = 2;
            } else if (!strncmp(temp_name_2, "col_tel_box_", 12)) {
                temp_buffer_index_ptr->object_type = 7;
                printed_name[3]++;
                curr_object = 3;
            } else if (!strncmp(temp_name_2, "col_o_gomiba", 12)) {
                temp_buffer_index_ptr->object_type = 8;
                printed_name[4]++;
                curr_object = 4;
            } else if (!strncmp(temp_name_2, "col_s_hako_3", 12)) {
                temp_buffer_index_ptr->object_type = 11;
                printed_name[5]++;
                curr_object = 5;
            } else if (!strncmp(temp_name_2, "col_s_bookst", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[6]++;
                curr_object = 6;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_tome", 19)) {
                temp_buffer_index_ptr->object_type = 12;
                printed_name[7]++;
                curr_object = 7;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_h", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[8]++;
                curr_object = 8;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_i", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[9]++;
                curr_object = 9;
            } else if (!strncmp(temp_name_2, "col_s_garasu", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[10]++;
                curr_object = 10;
            } else if (!strncmp(temp_name_2, "col_o_tera_t", 12)) {
                temp_buffer_index_ptr->object_type = 13;
                printed_name[11]++;
                curr_object = 11;
            } else if (!strncmp(temp_name_2, "col_oda_tuku", 12)) {
                temp_buffer_index_ptr->object_type = 14;
                printed_name[12]++;
                curr_object = 12;
            } else if (!strncmp(temp_name_2, "col_o_post_a", 12)) {
                temp_buffer_index_ptr->object_type = 15;
                printed_name[13]++;
                curr_object = 13;
            } else if (!strncmp(temp_name_2, "col_y_doraa5", 12)) {
                temp_buffer_index_ptr->object_type = 16;
                printed_name[14]++;
                curr_object = 14;
            } else if (!strncmp(temp_name_2, "col_y_kussyo", 12)) {
                temp_buffer_index_ptr->object_type = 17;
                printed_name[15]++;
                curr_object = 15;
            } else if (!strncmp(temp_name_2, "col_oda_isu_", 12)) {
                temp_buffer_index_ptr->object_type = 18;
                printed_name[16]++;
                curr_object = 16;
            } else if (!strncmp(temp_name_2, "col_s_lan_ma", 12)) {
                temp_buffer_index_ptr->object_type = 19;
                printed_name[17]++;
                curr_object = 17;
            } else if (!strncmp(temp_name_2, "col_o_terabo", 12)) {
                temp_buffer_index_ptr->object_type = 20;
                printed_name[18]++;
                curr_object = 18;
            } else if (!strncmp(temp_name_2, "col_y_doraa1", 12)) {
                temp_buffer_index_ptr->object_type = 17;
                printed_name[19]++;
                curr_object = 19;
            } else if (!strncmp(temp_name_2, "col_o_tera_isisakub", 19)) {
                temp_buffer_index_ptr->object_type = 5;
                printed_name[20]++;
                curr_object = 20;
            } else if (!strncmp(temp_name_2, "col_o_tera_isisaku", 18)) {
                temp_buffer_index_ptr->object_type = 6;
                printed_name[21]++;
                curr_object = 21;
            } else if (!strncmp(temp_name_2, "col_s_land_a", 12)) {
                temp_buffer_index_ptr->object_type = 25;
                printed_name[22]++;
                curr_object = 22;
            } else if (!strncmp(temp_name_2, "col_s_land_b", 12)) {
                temp_buffer_index_ptr->object_type = 26;
                printed_name[23]++;
                curr_object = 23;
            } else if (!strncmp(temp_name_2, "col_s_land_c", 12)) {
                temp_buffer_index_ptr->object_type = 27;
                printed_name[24]++;
                curr_object = 24;
            } else if (!strncmp(temp_name_2, "col_s_land_d", 12)) {
                temp_buffer_index_ptr->object_type = 25;
                printed_name[25]++;
                curr_object = 25;
            } else if (!strncmp(temp_name_2, "col_s_land_e", 12)) {
                temp_buffer_index_ptr->object_type = 26;
                printed_name[26]++;
                curr_object = 26;
            } else if (!strncmp(temp_name_2, "col_s_land_f", 12)) {
                temp_buffer_index_ptr->object_type = 27;
                printed_name[27]++;
                curr_object = 27;
            } else if (!strncmp(temp_name_2, "colb_o_tera_gaitou", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[28]++;
                curr_object = 28;
            } else if (!strncmp(temp_name_2, "col_o_shoukasen_a", 17)) {
                temp_buffer_index_ptr->object_type = 43;
                printed_name[29]++;
                curr_object = 29;
            } else if (!strncmp(temp_name_2, "col_o_denkibako_a", 17)) {
                temp_buffer_index_ptr->object_type = 38;
                printed_name[30]++;
                curr_object = 30;
            } else if (!strncmp(temp_name_2, "col_s_goal_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[31]++;
                curr_object = 31;
            } else if (!strncmp(temp_name_2, "col_o_shadanki", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[32]++;
                curr_object = 32;
            } else if (!strncmp(temp_name_2, "col_o_tera_chibirou", 19)) {
                temp_buffer_index_ptr->object_type = 45;
                printed_name[33]++;
                curr_object = 33;
            } else if (!strncmp(temp_name_2, "col_o_tera_kama", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[34]++;
                curr_object = 34;
            } else if (!strncmp(temp_name_2, "col_o_tera_ksmski", 17)) {
                temp_buffer_index_ptr->object_type = 36;
                printed_name[35]++;
                curr_object = 35;
            } else if (!strncmp(temp_name_2, "col_y_hidarituukou", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[36]++;
                curr_object = 36;
            } else if (!strncmp(temp_name_2, "col_y_tvcam", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[37]++;
                curr_object = 37;
            } else if (!strncmp(temp_name_2, "col_y_tvtable", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[38]++;
                curr_object = 38;
            } else if (!strncmp(temp_name_2, "col_y_daisya_a", 14)) {
                temp_buffer_index_ptr->object_type = 29;
                printed_name[39]++;
                curr_object = 39;
            } else if (!strncmp(temp_name_2, "col_o_ckikahaizara", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[40]++;
                curr_object = 40;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokan_a", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[42]++;
                curr_object = 42;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokan_b", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[43]++;
                curr_object = 43;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokan_c", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[44]++;
                curr_object = 44;
            } else if (!strncmp(temp_name_2, "col_o_chika_rosen_a", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[45]++;
                curr_object = 45;
            } else if (!strncmp(temp_name_2, "col_o_chika_rosen_b", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[46]++;
                curr_object = 46;
            } else if (!strncmp(temp_name_2, "col_o_chika_minikana", 20)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[47]++;
                curr_object = 47;
            } else if (!strncmp(temp_name_2, "col_o_chika_minikanb", 20)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[48]++;
                curr_object = 48;
            } else if (!strncmp(temp_name_2, "col_o_chika_tatekan", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[49]++;
                curr_object = 49;
            } else if (!strncmp(temp_name_2, "col_o_11f_bou_a", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[50]++;
                curr_object = 50;
            } else if (!strncmp(temp_name_2, "col_o_cp_isu_a", 14)) {
                temp_buffer_index_ptr->object_type = 21;
                printed_name[51]++;
                curr_object = 51;
            } else if (!strncmp(temp_name_2, "col_o_cp_obj_a", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[52]++;
                curr_object = 52;
            } else if (!strncmp(temp_name_2, "col_o_j_aobou", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[53]++;
                curr_object = 53;
            } else if (!strncmp(temp_name_2, "col_o_j_mado", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[54]++;
                curr_object = 54;
            } else if (!strncmp(temp_name_2, "col_o_k_monsaka", 15)) {
                temp_buffer_index_ptr->object_type = 51;
                printed_name[55]++;
                curr_object = 55;
            } else if (!strncmp(temp_name_2, "col_o_l_nagakanban_a", 20)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[56]++;
                curr_object = 56;
            } else if (!strncmp(temp_name_2, "col_o_u_ginbou", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[58]++;
                curr_object = 57;
            } else if (!strncmp(temp_name_2, "col_o_aidaru_dkia01", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[59]++;
                curr_object = 59;
            } else if (!strncmp(temp_name_2, "col_o_chika_buru", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[60]++;
                curr_object = 60;
            } else if (!strncmp(temp_name_2, "col_o_chika_gurin", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[61]++;
                curr_object = 61;
            } else if (!strncmp(temp_name_2, "col_o_chika_orenji", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[62]++;
                curr_object = 62;
            } else if (!strncmp(temp_name_2, "col_o_kanaami_a", 15)) {
                temp_buffer_index_ptr->object_type = 4;
                printed_name[63]++;
                curr_object = 63;
            } else if (!strncmp(temp_name_2, "col_o_kao_kanban_c", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[64]++;
                curr_object = 64;
            } else if (!strncmp(temp_name_2, "col_o_kao_kanban_d", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[65]++;
                curr_object = 65;
            } else if (!strncmp(temp_name_2, "col_o_keikoutou", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[66]++;
                curr_object = 66;
            } else if (!strncmp(temp_name_2, "col_o_kisaku_a", 14)) {
                temp_buffer_index_ptr->object_type = 3;
                printed_name[67]++;
                curr_object = 67;
            } else if (!strncmp(temp_name_2, "col_o_kuda_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[68]++;
                curr_object = 68;
            } else if (!strncmp(temp_name_2, "col_o_lippo_isu_mado", 20)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[69]++;
                curr_object = 69;
            } else if (!strncmp(temp_name_2, "col_o_sakabil_a_maku", 20)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[70]++;
                curr_object = 70;
            } else if (!strncmp(temp_name_2, "col_o_takezaoa", 14)) {
                temp_buffer_index_ptr->object_type = 52;
                printed_name[71]++;
                curr_object = 71;
            } else if (!strncmp(temp_name_2, "col_o_ueki_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[72]++;
                curr_object = 72;
            } else if (!strncmp(temp_name_2, "col_o_ura_bila_kan", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[73]++;
                curr_object = 74;
            } else if (!strncmp(temp_name_2, "col_o_ura_bila_tare", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[75]++;
                curr_object = 75;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_e", 16)) {
                temp_buffer_index_ptr->object_type = 37;
                printed_name[76]++;
                curr_object = 76;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_f", 16)) {
                temp_buffer_index_ptr->object_type = 37;
                printed_name[77]++;
                curr_object = 77;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_ga", 17)) {
                temp_buffer_index_ptr->object_type = 37;
                printed_name[78]++;
                curr_object = 78;
            } else if (!strncmp(temp_name_2, "col_s_hyousiki_ha", 17)) {
                temp_buffer_index_ptr->object_type = 37;
                printed_name[79]++;
                curr_object = 79;
            } else if (!strncmp(temp_name_2, "col_y_6db", 9)) {
                temp_buffer_index_ptr->object_type = 22;
                printed_name[80]++;
                curr_object = 80;
            } else if (!strncmp(temp_name_2, "col_y_danbox", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[81]++;
                curr_object = 81;
            } else if (!strncmp(temp_name_2, "col_y_hashiraa", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[82]++;
                curr_object = 82;
            } else if (!strncmp(temp_name_2, "col_y_kuraob5syuu", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[83]++;
                curr_object = 83;
            } else if (!strncmp(temp_name_2, "col_y_saku_e", 12)) {
                temp_buffer_index_ptr->object_type = 1;
                printed_name[84]++;
                curr_object = 84;
            } else if (!strncmp(temp_name_2, "col_y_saku_f", 12)) {
                temp_buffer_index_ptr->object_type = 28;
                printed_name[85]++;
                curr_object = 85;
            } else if (!strncmp(temp_name_2, "col_y_saku_g", 12)) {
                temp_buffer_index_ptr->object_type = 3;
                printed_name[86]++;
                curr_object = 86;
            } else if (!strncmp(temp_name_2, "col_y_saku_h", 12)) {
                temp_buffer_index_ptr->object_type = 2;
                printed_name[87]++;
                curr_object = 87;
            } else if (!strncmp(temp_name_2, "col_y_tarea", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[88]++;
                curr_object = 88;
            } else if (!strncmp(temp_name_2, "col_y_tarec", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[89]++;
                curr_object = 89;
            } else if (!strncmp(temp_name_2, "col_y_tared", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[90]++;
                curr_object = 90;
            } else if (!strncmp(temp_name_2, "col_y_taree", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[91]++;
                curr_object = 91;
            } else if (!strncmp(temp_name_2, "col_y_taref", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[92]++;
                curr_object = 92;
            } else if (!strncmp(temp_name_2, "col_y_tareh", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[93]++;
                curr_object = 93;
            } else if (!strncmp(temp_name_2, "o_nyonin_mameden", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[94]++;
                curr_object = 94;
            } else if (!strncmp(temp_name_2, "col_s_hakoa", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[95]++;
                curr_object = 95;
            } else if (!strncmp(temp_name_2, "col_s_hakob", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[96]++;
                curr_object = 96;
            } else if (!strncmp(temp_name_2, "col_s_hakoc", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[97]++;
                curr_object = 97;
            } else if (!strncmp(temp_name_2, "col_s_hakod", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[98]++;
                curr_object = 98;
            } else if (!strncmp(temp_name_2, "col_o_ueki_b", 12)) {
                temp_buffer_index_ptr->object_type = 42;
                printed_name[99]++;
                curr_object = 99;
            } else if (!strncmp(temp_name_2, "col_s_nigurumaa", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[100]++;
                curr_object = 100;
            } else if (!strncmp(temp_name_2, "col_s_roten_takekagoa", 21)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[101]++;
                curr_object = 101;
            } else if (!strncmp(temp_name_2, "col_s_rotena", 12)) {
                temp_buffer_index_ptr->object_type = 39;
                printed_name[102]++;
                curr_object = 102;
            } else if (!strncmp(temp_name_2, "col_s_rotenb", 12)) {
                temp_buffer_index_ptr->object_type = 40;
                printed_name[103]++;
                curr_object = 103;
            } else if (!strncmp(temp_name_2, "col_s_rotenc", 12)) {
                temp_buffer_index_ptr->object_type = 41;
                printed_name[104]++;
                curr_object = 104;
            } else if (!strncmp(temp_name_2, "col_s_rotend", 12)) {
                temp_buffer_index_ptr->object_type = 40;
                printed_name[105]++;
                curr_object = 105;
            } else if (!strncmp(temp_name_2, "col_s_rotene", 12)) {
                temp_buffer_index_ptr->object_type = 41;
                printed_name[106]++;
                curr_object = 106;
            } else if (!strncmp(temp_name_2, "col_s_roten_tensina", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[107]++;
                curr_object = 107;
            } else if (!strncmp(temp_name_2, "col_s_tenjohasigoa", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[108]++;
                curr_object = 108;
            } else if (!strncmp(temp_name_2, "col_s_tetutukuea", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[109]++;
                curr_object = 109;
            } else if (!strncmp(temp_name_2, "col_s_yataia", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[110]++;
                curr_object = 110;
            } else if (!strncmp(temp_name_2, "col_sbill023_madoa", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[111]++;
                curr_object = 111;
            } else if (!strncmp(temp_name_2, "col_sbill023_madob", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[112]++;
                curr_object = 112;
            } else if (!strncmp(temp_name_2, "col_o_a_nanasaku", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[113]++;
                curr_object = 113;
            } else if (!strncmp(temp_name_2, "col_o_aidamadob", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[114]++;
                curr_object = 114;
            } else if (!strncmp(temp_name_2, "col_o_aidaru_dkia", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[115]++;
                curr_object = 115;
            } else if (!strncmp(temp_name_2, "col_o_uraroji_doa", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[116]++;
                curr_object = 116;
            } else if (!strncmp(temp_name_2, "col_o_wakamemado", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[117]++;
                curr_object = 117;
            } else if (!strncmp(temp_name_2, "col_y_13db", 10)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[118]++;
                curr_object = 118;
            } else if (!strncmp(temp_name_2, "col_y_3db", 9)) {
                temp_buffer_index_ptr->object_type = 11;
                printed_name[119]++;
                curr_object = 119;
            } else if (!strncmp(temp_name_2, "col_y_4corn_a", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[120]++;
                curr_object = 120;
            } else if (!strncmp(temp_name_2, "col_y_bus_stop", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[121]++;
                curr_object = 121;
            } else if (!strncmp(temp_name_2, "col_y_hk_bminato01", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[122]++;
                curr_object = 122;
            } else if (!strncmp(temp_name_2, "col_y_hk_bminatosaku", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[123]++;
                curr_object = 123;
            } else if (!strncmp(temp_name_2, "col_y_hk_g_obj", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[124]++;
                curr_object = 124;
            } else if (!strncmp(temp_name_2, "col_y_kimonb", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[125]++;
                curr_object = 125;
            } else if (!strncmp(temp_name_2, "col_y_kura_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[126]++;
                curr_object = 126;
            } else if (!strncmp(temp_name_2, "col_y_kuraob5", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[127]++;
                curr_object = 127;
            } else if (!strncmp(temp_name_2, "col_y_saku_c", 12)) {
                temp_buffer_index_ptr->object_type = 28;
                printed_name[128]++;
                curr_object = 128;
            } else if (!strncmp(temp_name_2, "col_y_toi_a", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[129]++;
                curr_object = 129;
            } else if (!strncmp(temp_name_2, "col_s_busstop_a", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[130]++;
                curr_object = 130;
            } else if (!strncmp(temp_name_2, "col_s_post_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[131]++;
                curr_object = 131;
            } else if (!strncmp(temp_name_2, "o_nyonin_densen", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[132]++;
                curr_object = 132;
            } else if (!strncmp(temp_name_2, "y_hk_bminato", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[133]++;
                curr_object = 133;
            } else if (!strncmp(temp_name_2, "y_koujyou_saku", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[134]++;
                curr_object = 134;
            } else if (!strncmp(temp_name_2, "col_s_bill22kanaami", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[135]++;
                curr_object = 135;
            } else if (!strncmp(temp_name_2, "col_s_chinatable", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[136]++;
                curr_object = 136;
            } else if (!strncmp(temp_name_2, "col_s_lan_ki_a", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[137]++;
                curr_object = 137;
            } else if (!strncmp(temp_name_2, "col_s_lan_ki_b", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[138]++;
                curr_object = 138;
            } else if (!strncmp(temp_name_2, "col_s_lan_ki_c", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[139]++;
                curr_object = 139;
            } else if (!strncmp(temp_name_2, "col_o_chikahaizara", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[140]++;
                curr_object = 140;
            } else if (!strncmp(temp_name_2, "col_o_post_kanbana", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[141]++;
                curr_object = 141;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_kiisua", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[142]++;
                curr_object = 142;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_kisaku", 19)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[143]++;
                curr_object = 143;
            } else if (!strncmp(temp_name_2, "col_s_goala", 11)) {
                temp_buffer_index_ptr->object_type = 44;
                printed_name[144]++;
                curr_object = 144;
            } else if (!strncmp(temp_name_2, "col_s_jucehakoa", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[145]++;
                curr_object = 145;
            } else if (!strncmp(temp_name_2, "col_o_tera_kanban", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[146]++;
                curr_object = 146;
            } else if (!strncmp(temp_name_2, "col_y_goal_a", 12)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[147]++;
                curr_object = 147;
            } else if (!strncmp(temp_name_2, "col_o_chika_rosena", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[148]++;
                curr_object = 148;
            } else if (!strncmp(temp_name_2, "col_o_chika_rosenb", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[149]++;
                curr_object = 149;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokana", 21)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[150]++;
                curr_object = 150;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokanb", 21)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[151]++;
                curr_object = 151;
            } else if (!strncmp(temp_name_2, "col_o_chika_senrokanc", 21)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[152]++;
                curr_object = 152;
            } else if (!strncmp(temp_name_2, "col_o_cp_bou_a", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[153]++;
                curr_object = 153;
            } else if (!strncmp(temp_name_2, "col_sbill023_sakua", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[154]++;
                curr_object = 154;
            } else if (!strncmp(temp_name_2, "a10_col_y_doraa5", 16)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[155]++;
                curr_object = 155;
            } else if (!strncmp(temp_name_2, "dimsum1", 7)) {
                temp_buffer_index_ptr->object_type = 30;
                printed_name[156]++;
                curr_object = 156;
            } else if (!strncmp(temp_name_2, "dimsum2", 7)) {
                temp_buffer_index_ptr->object_type = 31;
                printed_name[157]++;
                curr_object = 157;
            } else if (!strncmp(temp_name_2, "dimsum3", 7)) {
                temp_buffer_index_ptr->object_type = 32;
                printed_name[158]++;
                curr_object = 158;
            } else if (!strncmp(temp_name_2, "dimsumai1", 9)) {
                temp_buffer_index_ptr->object_type = 33;
                printed_name[159]++;
                curr_object = 159;
            } else if (!strncmp(temp_name_2, "dimsumai2", 9)) {
                temp_buffer_index_ptr->object_type = 34;
                printed_name[160]++;
                curr_object = 160;
            } else if (!strncmp(temp_name_2, "dimsumai3", 9)) {
                temp_buffer_index_ptr->object_type = 35;
                printed_name[161]++;
                curr_object = 161;
            } else if (!strncmp(temp_name_2, "centre", 6)) {
                temp_buffer_index_ptr->object_type = 47;
                printed_name[162]++;
                curr_object = 162;
            } else if (!strncmp(temp_name_2, "door", 4)) {
                temp_buffer_index_ptr->object_type = 48;
                printed_name[163]++;
                curr_object = 163;
            } else if (!strncmp(temp_name_2, "mid", 3)) {
                temp_buffer_index_ptr->object_type = 49;
                printed_name[164]++;
                curr_object = 164;
            } else if (!strncmp(temp_name_2, "door1", 5)) {
                temp_buffer_index_ptr->object_type = 48;
                printed_name[165]++;
                curr_object = 165;
            } else if (!strncmp(temp_name_2, "end1", 4)) {
                temp_buffer_index_ptr->object_type = 50;
                printed_name[166]++;
                curr_object = 166;
            } else if (!strncmp(temp_name_2, "mid1", 4)) {
                temp_buffer_index_ptr->object_type = 49;
                printed_name[168]++;
                curr_object = 167;
            } else if (!strncmp(temp_name_2, "end", 3)) {
                temp_buffer_index_ptr->object_type = 50;
                printed_name[169]++;
                curr_object = 169;
            } else if (!strncmp(temp_name_2, "col_y_hk_s_hashira", 18)) {
                temp_buffer_index_ptr->object_type = 53;
                printed_name[170]++;
                curr_object = 170;
            } else if (!strncmp(temp_name_2, "col_ship_renraku_aka", 20)) {
                temp_buffer_index_ptr->object_type = 54;
                printed_name[171]++;
                curr_object = 171;
            } else if (!strncmp(temp_name_2, "col_ship_wood", 13)) {
                temp_buffer_index_ptr->object_type = 55;
                printed_name[172]++;
                curr_object = 172;
            } else if (!strncmp(temp_name_2, "col_y_hk_smona", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[173]++;
                curr_object = 173;
            } else if (!strncmp(temp_name_2, "col_y_hk_smonb", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[174]++;
                curr_object = 174;
            } else if (!strncmp(temp_name_2, "col_y_tarek", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[175]++;
                curr_object = 175;
            } else if (!strncmp(temp_name_2, "col_y_taren", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[176]++;
                curr_object = 176;
            } else if (!strncmp(temp_name_2, "col_y_hk_o_ha_ishi_h", 20)) {
                temp_buffer_index_ptr->object_type = 56;
                printed_name[177]++;
                curr_object = 177;
            } else if (!strncmp(temp_name_2, "col_y_hk_o_ha", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[178]++;
                curr_object = 178;
            } else if (!strncmp(temp_name_2, "col_y_hk_ojirai", 15)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[179]++;
                curr_object = 179;
            } else if (!strncmp(temp_name_2, "col_y_kanbanaa", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[180]++;
                curr_object = 180;
            } else if (!strncmp(temp_name_2, "col_y_kanbanag", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[181]++;
                curr_object = 181;
            } else if (!strncmp(temp_name_2, "col_y_kanbanal", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[182]++;
                curr_object = 182;
            } else if (!strncmp(temp_name_2, "col_y_signdai03", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[183]++;
                curr_object = 183;
            } else if (!strncmp(temp_name_2, "col_y_signdai04", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[184]++;
                curr_object = 184;
            } else if (!strncmp(temp_name_2, "col_y_signdaib", 14)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[185]++;
                curr_object = 185;
            } else if (!strncmp(temp_name_2, "y_hk_o_hashiraa", 15)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[186]++;
                curr_object = 186;
            } else if (!strncmp(temp_name_2, "col_b5_y_hashiraa", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[177]++;
                curr_object = 177;
            } else if (!strncmp(temp_name_2, "col_y_doraa", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[177]++;
                curr_object = 177;
            } else if (!strncmp(temp_name_2, "col_y_tekotudai_h", 17)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[177]++;
                curr_object = 177;
            } else if (!strncmp(temp_name_2, "col_o_kibakoa", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[177]++;
                curr_object = 177;
            } else if (!strncmp(temp_name_2, "col_o_gsmamdo", 13)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[178]++;
                curr_object = 178;
            } else if (!strncmp(temp_name_2, "col_o_gs", 8)) {
                temp_buffer_index_ptr->object_type = 46;
                printed_name[179]++;
                curr_object = 179;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotua", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[180]++;
                curr_object = 180;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotub", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[181]++;
                curr_object = 181;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuc", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[182]++;
                curr_object = 182;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotud", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[183]++;
                curr_object = 183;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotue", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[184]++;
                curr_object = 184;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuf", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[185]++;
                curr_object = 185;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotug", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[186]++;
                curr_object = 186;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuh", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[187]++;
                curr_object = 187;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotui", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[188]++;
                curr_object = 188;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuj", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[189]++;
                curr_object = 189;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuk", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[190]++;
                curr_object = 190;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotul", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[191]++;
                curr_object = 191;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotum", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[192]++;
                curr_object = 192;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotun", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[193]++;
                curr_object = 193;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotuo", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[194]++;
                curr_object = 194;
            } else if (!strncmp(temp_name_2, "col_mapp_tekkotup", 17)) {
                temp_buffer_index_ptr->object_type = 57;
                printed_name[195]++;
                curr_object = 195;
            } else if (!strncmp(temp_name_2, "col_s_bigb", 10)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[196]++;
                curr_object = 196;
            } else if (!strncmp(temp_name_2, "dim_sum_c9r", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[197]++;
                curr_object = 197;
            } else if (!strncmp(temp_name_2, "dim_sum_c9b", 11)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[198]++;
                curr_object = 198;
            } else if (!strncmp(temp_name_2, "test", 4)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[199]++;
                curr_object = 199;
            } else if (!strncmp(temp_name_2, "col_o_mini_hana", 15)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[200]++;
                curr_object = 200;
            } else if (!strncmp(temp_name_2, "col_o_yama_kanbana", 18)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[201]++;
                curr_object = 201;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_isu_a", 18)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[202]++;
                curr_object = 202;
            } else if (!strncmp(temp_name_2, "col_o_binkan", 12)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[203]++;
                curr_object = 203;
            } else if (!strncmp(temp_name_2, "col_s_pin", 9)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[204]++;
                curr_object = 204;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_tukue_a", 20)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[205]++;
                curr_object = 205;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_tatekan_a", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[206]++;
                curr_object = 206;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_tatekan_b", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[207]++;
                curr_object = 207;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_tatekan_c", 22)) {
                temp_buffer_index_ptr->object_type = 121;
                printed_name[208]++;
                curr_object = 208;
            } else if (!strncmp(temp_name_2, "col_o_yoropa_isu_b", 18)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[209]++;
                curr_object = 209;
            } else if (!strncmp(temp_name_2, "col_y_hk_r_irimon", 17)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[210]++;
                curr_object = 210;
            } else if (!strncmp(temp_name_2, "col_y_mon_a", 11)) {
                temp_buffer_index_ptr->object_type = 112;
                printed_name[211]++;
                curr_object = 211;
            } else {
                // an unknown name
                temp_buffer_index_ptr->object_type = 111;
                printf("%s\n", temp_name_2);
                objects_unaccounted++;
            }

            // print each name once
            if (printed_name[curr_object] == 1) {
                printf("%s\n", temp_name_2);

                numbers_done[norms_counter] = curr_object;
                norms_counter++;
            }

            temp = SSRandFloat() * 100.0f;
            temp2 = SSRandFloat();
            if (temp2 > 0.5) {
                temp *= -1.0f;
            }
            temp_buffer_index_ptr->random_number = temp;

            temp_buffer_index_ptr->terrain_number = SPLINE_WhichSectionNumber(temp_buffer_index_ptr->mtx._30,
                    temp_buffer_index_ptr->mtx._32);

            temp_buffer_index_ptr->reached_final_position = 0;
            temp_buffer_index_ptr->animation_to_play = 0;
            temp_buffer_index_ptr->current_frame = 0.0f;

            NuVecMtxRotate(&temp_vector, &offset, &temp_buffer_index_ptr->mtx);
            temp_buffer_index_ptr->y_rotation = NuAtan2D(temp_vector.x, temp_vector.z);

            while (temp_buffer_index_ptr->y_rotation < 0) {
                temp_buffer_index_ptr->y_rotation += 0x10000;
            }
            while (temp_buffer_index_ptr->y_rotation >= 0x10000) {
                temp_buffer_index_ptr->y_rotation -= 0x10000;
            }

            if (temp_buffer_index_ptr->y_rotation < 0 || temp_buffer_index_ptr->y_rotation > 0x10000) {
                printf("Angle too big or small\n\n !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
            }

            // lay the object on the ground, except the harbour and the boats
            if (do_shadow == 1) {
                if (temp_buffer_index_ptr->object_type == 53 || temp_buffer_index_ptr->object_type == 54
                        || temp_buffer_index_ptr->object_type == 55) {
                    // nothing under this test in the release
                } else {
                    temp_pos.x = temp_buffer_index_ptr->mtx._30;
                    temp_pos.y = temp_buffer_index_ptr->mtx._31 + 5.0f;
                    temp_pos.z = temp_buffer_index_ptr->mtx._32;

                    new_height = NewShadow(&temp_pos, 0.0f, 0.0f, 0);

                    temp_buffer_index_ptr->orig_y = new_height;
                    temp_buffer_index_ptr->mtx._31 = new_height;
                }
            }

            temp_buffer_index_ptr->every_frame_check_collide = 0;

            if (temp_buffer_index_ptr->object_type < 74) {
                objects_used_in_scene++;
                temp_buffer_index_ptr++;
            }
        }

        // The trees and lights. Of five kinds of tree only every second one is used, and TREE_8 not at all. 121 stands
        // for what isn't drawn
        number_of_trees_in_scene = 0;

        for (i = 0; i < number_of_non_collides_in_city; i++) {
            u_char lenght_of_string;

            strcpy(temp_name, tree_lights_ptr->specials[i].name);
            lenght_of_string = strlen(temp_name);

            for (q = 0; q < lenght_of_string; q++) {
                temp_name_2[q] = temp_name[q] >= 'A' && temp_name[q] <= 'Z' ? temp_name[q] + ('a' - 'A')
                        : temp_name[q];
            }
            if (!strncmp(temp_name_2, "colt_oda_ki2_shou", 17)) {
                temp_buffer_non_collide->object_type = TREE_1;
            } else if (!strncmp(temp_name_2, "colt_oda_kikatamaria", 20)) {
                temp_buffer_non_collide->object_type = TREE_2;
            } else if (!strncmp(temp_name_2, "colt_oda_kisyuugoub", 19)) {
                if (!(tree4_cnt % 2)) {
                    temp_buffer_non_collide->object_type = TREE_4;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree4_cnt++;
            } else if (!strncmp(temp_name_2, "colt_oda_kisyuugou", 18)) {
                if (!(tree3_cnt % 2)) {
                    temp_buffer_non_collide->object_type = TREE_3;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree3_cnt++;
            } else if (!strncmp(temp_name_2, "colt_oda_yama_ki_b", 18)) {
                temp_buffer_non_collide->object_type = TREE_5;
            } else if (!strncmp(temp_name_2, "colt_oda_yama_ki_c", 18)) {
                temp_buffer_non_collide->object_type = TREE_6;
            } else if (!strncmp(temp_name_2, "colt_oda_yama_ki_d", 18)) {
                if (!(tree7_cnt % 2)) {
                    temp_buffer_non_collide->object_type = TREE_7;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree7_cnt++;
            } else if (!strncmp(temp_name_2, "colt_oda_yama_ki_e", 18)) {
                if (!(tree8_cnt % 2)) {
                    temp_buffer_non_collide->object_type = 121;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree8_cnt++;
            } else if (!strncmp(temp_name_2, "colt_oda_ki2_dai", 16)) {
                if (!(tree9_cnt % 2)) {
                    temp_buffer_non_collide->object_type = TREE_9;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree9_cnt++;
            } else if (!strncmp(temp_name_2, "colt_oda_ki2_chuu", 17)) {
                if (!(tree10_cnt % 2)) {
                    temp_buffer_non_collide->object_type = TREE_10;
                } else {
                    temp_buffer_non_collide->object_type = 121;
                }
                tree10_cnt++;
            } else if (!strncmp(temp_name_2, "colb_y_gaitou_a", 15)) {
                temp_buffer_non_collide->object_type = LIGHT_1;
            } else if (!strncmp(temp_name_2, "colb_y_gaitou_b", 15)) {
                temp_buffer_non_collide->object_type = LIGHT_2;
            } else if (!strncmp(temp_name_2, "colb_y_gaitou_d", 15)) {
                temp_buffer_non_collide->object_type = LIGHT_3;
            } else if (!strncmp(temp_name_2, "colb_y_gaitou_c", 15)) {
                temp_buffer_non_collide->object_type = LIGHT_4;
            } else if (!strncmp(temp_name_2, "colb_o_gaitou_a", 15)) {
                temp_buffer_non_collide->object_type = LIGHT_5;
            } else if (!strncmp(temp_name_2, "colb_y_shingou_a", 16)) {
                temp_buffer_non_collide->object_type = EXTRA_1;
            } else if (!strncmp(temp_name_2, "colb_y_shingou_b", 16)) {
                temp_buffer_non_collide->object_type = EXTRA_2;
            } else if (!strncmp(temp_name_2, "colb_y_shingou_c", 16)) {
                temp_buffer_non_collide->object_type = EXTRA_3;
            } else if (!strncmp(temp_name_2, "colb_y_shingou_d", 16)) {
                temp_buffer_non_collide->object_type = EXTRA_4;
            } else if (!strncmp(temp_name_2, "colb_y_shingou_e", 16)) {
                temp_buffer_non_collide->object_type = EXTRA_5;
            } else if (!strncmp(temp_name_2, "colb_o_yamamichi_gaitou_a", 25)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colk_y_ueki_a", 13)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colt_y_xmastree", 15)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colt_y_yas", 10)) {
                temp_buffer_non_collide->object_type = PALM_TREE;
            } else if (!strncmp(temp_name_2, "o_sutajiamu_lighta", 18)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colb_o_yoropa_gaitou_a", 22)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colt_y_re_kituika", 17)) {
                temp_buffer_non_collide->object_type = 121;
            } else if (!strncmp(temp_name_2, "colb_o_daburu_gaitou", 20)) {
                temp_buffer_non_collide->object_type = 121;
            } else {
                temp_buffer_non_collide->object_type = 121;
                printf("%s\n", temp_name_2);
            }
            if (temp_buffer_non_collide->object_type >= 51) {
                non_collide_not_counted++;
            } else {
                number_of_trees_in_scene++;
            }

            NuSpecialFind(tree_lights_ptr, &temp_special_object, temp_name);
            NuSpecialGetMtx(&temp_special_object, &temp_buffer_non_collide->mtx);

            temp_buffer_non_collide->terrain_number = SPLINE_WhichSectionNumber(temp_buffer_non_collide->mtx._30,
                    temp_buffer_non_collide->mtx._32);

            temp_buffer_non_collide++;
        }

        DATA_ProcessTheCollidableObjects(start_of_collide_object_type_ptr);
        DATA_ProcessTheNonCollidableObjects(start_of_non_collide_type_ptr);

        if (do_shadow == 1) {
            save_collidable_datafile();
        }
        NuGScnRemove(objects_ptr_1);
        NuGScnRemove(tree_lights_ptr);
        NuMemFreeFn(temp_buffer_for_stuff_gsc, "code/data.c", 1245);

        NuMemFreeFn(start_of_collide_object_type_ptr, "code/data.c", 1249);
        NuMemFreeFn(start_of_non_collide_type_ptr, "code/data.c", 1250);
    }

    // the arrows on the road; only some missions have them
    red_arrows_in_level = 1;
    strcpy(arrow_name, "scene\\wrek\\arrowpos\\");
    if (SNDMAN_Mission_Level == 0) {
        strcat(arrow_name, "a1_arr.gsc");
    } else if (SNDMAN_Mission_Level == 7) {
        strcat(arrow_name, "a2_arr.gsc");
    } else if (SNDMAN_Mission_Level == 9) {
        strcat(arrow_name, "a8_arr.gsc");
    } else if (SNDMAN_Mission_Level == 4) {
        strcat(arrow_name, "a9_arr.gsc");
    } else if (SNDMAN_Mission_Level == 2) {
        strcat(arrow_name, "a10_arr.gsc");
    } else if (SNDMAN_Mission_Level == 10) {
        strcat(arrow_name, "b1_arr.gsc");
    } else if (SNDMAN_Mission_Level == 11) {
        strcat(arrow_name, "b2_arr.gsc");
    } else if (SNDMAN_Mission_Level == 14) {
        strcat(arrow_name, "b3_arr.gsc");
    } else if (SNDMAN_Mission_Level == 15) {
        strcat(arrow_name, "b4_arr.gsc");
    } else if (SNDMAN_Mission_Level == 19) {
        strcat(arrow_name, "b10_arr.gsc");
    } else if (SNDMAN_Mission_Level == 35) {
        strcat(arrow_name, "d5_arr.gsc");
    } else if (SNDMAN_Mission_Level == 5) {
        strcat(arrow_name, "a7_arr.gsc");
    } else {
        red_arrows_in_level = 0;
    }

    if (red_arrows_in_level == 1) {
        temp_buffer_for_red_arrows = NuMemAllocFn(100000, "code/data.c", 1294);
        t_vari.voidptr = temp_buffer_for_red_arrows;

        // BUG: temp_buffer_for_red_arrows points to structures, so the end of the buffer is 80 times too far away
        red_arrows_placement_ptr = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_red_arrows + 100000),
                arrow_name);

        temp_arrow_ptr = temp_buffer_for_red_arrows;

        number_of_red_arrows = red_arrows_placement_ptr->numspecial;

        for (i = 0; i < number_of_red_arrows; i++) {
            NUMTX matrix;

            strcpy(temp_name, red_arrows_placement_ptr->specials[i].name);
            NuSpecialFind(red_arrows_placement_ptr, &temp_arrow_special, temp_name);
            NuSpecialGetMtx(&temp_arrow_special, &matrix);
            red_arrows[i].mtx = matrix;

            if (!strncmp(temp_name, "arrows0", 7)) {
                red_arrows[i].arrow_group = 0;
            } else if (!strncmp(temp_name, "arrows1", 7)) {
                red_arrows[i].arrow_group = 1;
            } else if (!strncmp(temp_name, "arrows2", 7)) {
                red_arrows[i].arrow_group = 2;
            } else if (!strncmp(temp_name, "arrows3", 7)) {
                red_arrows[i].arrow_group = 3;
            } else if (!strncmp(temp_name, "arrows4", 7)) {
                red_arrows[i].arrow_group = 4;
            } else if (!strncmp(temp_name, "arrows5", 7)) {
                red_arrows[i].arrow_group = 5;
            }

            red_arrows[i].animation_frames = 14;
            NuSpecialFind(red_arrow_ptr, &red_arrows[i].special_object, "redarrow");
            red_arrows[i].current_frame = 0.0f;

            red_arrows[i].terrain_number = SPLINE_WhichSectionNumber(red_arrows[i].mtx._30, red_arrows[i].mtx._32);

            temp_arrow_ptr++;
        }

        NuGScnRemove(red_arrows_placement_ptr);
        NuMemFreeFn(temp_buffer_for_red_arrows, "code/data.c", 1342);
    }
}

/*
================
DATA_ProcessTheNonCollidableObjects

Copies the trees and lights to non_collide_data, sorted by piece of the city and then by type, and notes in
index_to_non_collide_object where each group begins and where it ends.
================
*/
void DATA_ProcessTheNonCollidableObjects(NON_COLLIDE_OBJECT_TYPE *start_of_array)
{
    short start;
    short end;
    short x;
    short i;
    short k;
    NON_COLLIDE_OBJECT_TYPE *temp_buffer_index_ptr;

    start = 0;
    end = 0;
    for (x = 0; x < number_of_terrain_pieces_in_city; x++) {
        for (k = 0; k < NUMBER_OF_NON_COLLIDABLE_OBJECT_TYPE; k++) {
            temp_buffer_index_ptr = start_of_array;
            start = end;
            for (i = 0; i < number_of_non_collides_in_city; i++) {
                if (temp_buffer_index_ptr->terrain_number == x && temp_buffer_index_ptr->object_type == k) {
                    non_collide_data[end] = *temp_buffer_index_ptr;
                    index_to_non_collide_object[x][k][0] = start;
                    index_to_non_collide_object[x][k][1] = end;
                    end++;
                }
                temp_buffer_index_ptr++;
            }
        }
    }
}

/*
================
DATA_ProcessTheCollidableObjects

Copies the objects to collide_object_data, sorted by piece of the city and then by type, and notes in
index_to_collide_object where each group begins and where it ends.
================
*/
void DATA_ProcessTheCollidableObjects(COLLIDE_OBJECT_TYPE *start_of_array)
{
    short start;
    short end;
    short x;
    short i;
    short k;
    COLLIDE_OBJECT_TYPE *temp_buffer_index_ptr;

    start = 0;
    end = 0;
    for (x = 0; x < number_of_terrain_pieces_in_city; x++) {
        for (k = 0; k < 74; k++) {
            temp_buffer_index_ptr = start_of_array;
            start = end;
            for (i = 0; i < number_of_collides_in_city; i++) {
                if (temp_buffer_index_ptr->terrain_number == x && temp_buffer_index_ptr->object_type == k) {
                    collide_object_data[end] = *temp_buffer_index_ptr;
                    index_to_collide_object[x][k][0] = start;
                    index_to_collide_object[x][k][1] = end;
                    end++;
                }
                temp_buffer_index_ptr++;
            }
        }
    }
}

/*
================
DATA_SetUpControlObjectType

Fills control_object for each type of object whose model is loaded: the whole object, its moving pieces, what
is left of it in the end, and the frames of up to five ways to break.
================
*/
void DATA_SetUpControlObjectType(void)
{
    if (collide_objects_ptr[73]) {    // the "placehold" of trees_ptr
        NuSpecialFind(trees_ptr, &control_object[73].special_obj[0], "placehold");
        NuSpecialFind(trees_ptr, &control_object[73].special_obj[1], "placehold");
        control_object[73].number_of_special_animations = 0;
        control_object[73].animations_frames[0][0] = 0;
        control_object[73].animations_frames[0][1] = 0;
        control_object[73].destroyed_object[0] = 1;
        control_object[73].end_animating_object = 0;
        control_object[73].animation_speed = 0.0f;
        control_object[73].distance_for_impact = 49;
    }

    if (collide_objects_ptr[8]) {    // 4bin.gsc
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[1], "Bin1");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[2], "Bin2");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[3], "Static1");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[4], "Static2");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[5], "Static3");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[6], "Static4");
        NuSpecialFind(collide_objects_ptr[8], &control_object[8].special_obj[7], "Static5");
        control_object[8].number_of_special_animations = 5;
        control_object[8].animations_frames[0][0] = 1;
        control_object[8].animations_frames[0][1] = 22;
        control_object[8].animations_frames[1][0] = 23;
        control_object[8].animations_frames[1][1] = 44;
        control_object[8].animations_frames[2][0] = 45;
        control_object[8].animations_frames[2][1] = 64;
        control_object[8].animations_frames[3][0] = 65;
        control_object[8].animations_frames[3][1] = 86;
        control_object[8].animations_frames[4][0] = 87;
        control_object[8].animations_frames[4][1] = 97;
        control_object[8].destroyed_object[0] = 3;
        control_object[8].destroyed_object[1] = 4;
        control_object[8].destroyed_object[2] = 5;
        control_object[8].destroyed_object[3] = 6;
        control_object[8].destroyed_object[4] = 7;
        control_object[8].end_animating_object = 2;
        control_object[8].animation_speed = 0.18f;
        control_object[8].distance_for_impact = 80;
    }

    if (collide_objects_ptr[10]) {    // 4bench.gsc
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[10], &control_object[10].special_obj[8], "Static1");
        control_object[10].number_of_special_animations = 1;
        control_object[10].animations_frames[0][0] = 1;
        control_object[10].animations_frames[0][1] = 12;
        control_object[10].destroyed_object[0] = 8;
        control_object[10].end_animating_object = 7;
        control_object[10].animation_speed = 0.18f;
        control_object[10].distance_for_impact = 100;
    }

    if (collide_objects_ptr[22]) {    // 4boxes6.gsc
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[1], "Box1");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[2], "Box2");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[3], "Box3");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[4], "Box4");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[5], "Box5");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[6], "Box6");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[8], "Static2");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[9], "Static3");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[10], "Static4");
        NuSpecialFind(collide_objects_ptr[22], &control_object[22].special_obj[11], "Static5");
        control_object[22].number_of_special_animations = 5;
        control_object[22].animations_frames[0][0] = 1;
        control_object[22].animations_frames[0][1] = 16;
        control_object[22].animations_frames[1][0] = 17;
        control_object[22].animations_frames[1][1] = 32;
        control_object[22].animations_frames[2][0] = 33;
        control_object[22].animations_frames[2][1] = 48;
        control_object[22].animations_frames[3][0] = 49;
        control_object[22].animations_frames[3][1] = 60;
        control_object[22].animations_frames[4][0] = 61;
        control_object[22].animations_frames[4][1] = 80;
        control_object[22].destroyed_object[0] = 7;
        control_object[22].destroyed_object[1] = 8;
        control_object[22].destroyed_object[2] = 9;
        control_object[22].destroyed_object[3] = 10;
        control_object[22].destroyed_object[4] = 11;
        control_object[22].end_animating_object = 6;
        control_object[22].animation_speed = 0.18f;
        control_object[22].distance_for_impact = 75;
    }
    if (collide_objects_ptr[7]) {    // 4phone.gsc
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[6], "Static1");
        NuSpecialFind(collide_objects_ptr[7], &control_object[7].special_obj[7], "Static2");
        control_object[7].number_of_special_animations = 2;
        control_object[7].animations_frames[0][0] = 1;
        control_object[7].animations_frames[0][1] = 18;
        control_object[7].animations_frames[1][0] = 19;
        control_object[7].animations_frames[1][1] = 32;
        control_object[7].destroyed_object[0] = 6;
        control_object[7].destroyed_object[1] = 7;
        control_object[7].end_animating_object = 5;
        control_object[7].animation_speed = 0.18f;
        control_object[7].distance_for_impact = 100;
    }

    if (collide_objects_ptr[28]) {    // 4roadbar.gsc
        NuSpecialFind(collide_objects_ptr[28], &control_object[28].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[28], &control_object[28].special_obj[1], "RoadWorkBarrier");
        NuSpecialFind(collide_objects_ptr[28], &control_object[28].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[28], &control_object[28].special_obj[3], "Static2");
        control_object[28].number_of_special_animations = 2;
        control_object[28].animations_frames[0][0] = 1;
        control_object[28].animations_frames[0][1] = 12;
        control_object[28].animations_frames[1][0] = 13;
        control_object[28].animations_frames[1][1] = 24;
        control_object[28].destroyed_object[0] = 2;
        control_object[28].destroyed_object[1] = 3;
        control_object[28].end_animating_object = 1;
        control_object[28].animation_speed = 0.18f;
        control_object[28].distance_for_impact = 75;
    }

    if (collide_objects_ptr[53]) {    // 4harbour.gsc
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[53], &control_object[53].special_obj[5], "Static1");
        control_object[53].number_of_special_animations = 1;
        control_object[53].animations_frames[0][0] = 1;
        control_object[53].animations_frames[0][1] = 16;
        control_object[53].destroyed_object[0] = 5;
        control_object[53].end_animating_object = 4;
        control_object[53].animation_speed = 0.18f;
        control_object[53].distance_for_impact = 100;
    }

    if (collide_objects_ptr[1]) {    // 4fence_e.gsc
        NuSpecialFind(collide_objects_ptr[1], &control_object[1].special_obj[0], "Unbroken");
        NuSpecialFind(collide_objects_ptr[1], &control_object[1].special_obj[1], "Broken");
        control_object[1].number_of_special_animations = 0;
        control_object[1].animations_frames[0][0] = 0;
        control_object[1].animations_frames[0][1] = 0;
        control_object[1].destroyed_object[0] = 1;
        control_object[1].end_animating_object = 0;
        control_object[1].animation_speed = 0.0f;
        control_object[1].distance_for_impact = 49;
    }

    if (collide_objects_ptr[0]) {    // 4fence.gsc
        NuSpecialFind(collide_objects_ptr[0], &control_object[0].special_obj[0], "Unbroken");
        NuSpecialFind(collide_objects_ptr[0], &control_object[0].special_obj[1], "Broken");
        control_object[0].number_of_special_animations = 0;
        control_object[0].animations_frames[0][0] = 0;
        control_object[0].animations_frames[0][1] = 0;
        control_object[0].destroyed_object[0] = 1;
        control_object[0].end_animating_object = 0;
        control_object[0].animation_speed = 0.0f;
        control_object[0].distance_for_impact = 49;
    }
    if (collide_objects_ptr[2]) {    // 4fence_h.gsc
        NuSpecialFind(collide_objects_ptr[2], &control_object[2].special_obj[0], "Unbroken");
        NuSpecialFind(collide_objects_ptr[2], &control_object[2].special_obj[1], "Broken");
        control_object[2].number_of_special_animations = 0;
        control_object[2].animations_frames[0][0] = 0;
        control_object[2].animations_frames[0][1] = 0;
        control_object[2].destroyed_object[0] = 1;
        control_object[2].end_animating_object = 0;
        control_object[2].animation_speed = 0.0f;
        control_object[2].distance_for_impact = 49;
    }
    if (collide_objects_ptr[3]) {    // 4fence_g.gsc
        NuSpecialFind(collide_objects_ptr[3], &control_object[3].special_obj[0], "Unbroken");
        NuSpecialFind(collide_objects_ptr[3], &control_object[3].special_obj[1], "Broken");
        control_object[3].number_of_special_animations = 0;
        control_object[3].animations_frames[0][0] = 0;
        control_object[3].animations_frames[0][1] = 0;
        control_object[3].destroyed_object[0] = 1;
        control_object[3].end_animating_object = 0;
        control_object[3].animation_speed = 0.0f;
        control_object[3].distance_for_impact = 49;
    }
    if (collide_objects_ptr[4]) {    // 4fence_5.gsc
        NuSpecialFind(collide_objects_ptr[4], &control_object[4].special_obj[0], "Unbroken");
        NuSpecialFind(collide_objects_ptr[4], &control_object[4].special_obj[1], "Broken");
        control_object[4].number_of_special_animations = 0;
        control_object[4].animations_frames[0][0] = 0;
        control_object[4].animations_frames[0][1] = 0;
        control_object[4].destroyed_object[0] = 1;
        control_object[4].end_animating_object = 0;
        control_object[4].animation_speed = 0.0f;
        control_object[4].distance_for_impact = 49;
    }

    if (collide_objects_ptr[6]) {    // 4wall.gsc
        NuSpecialFind(collide_objects_ptr[6], &control_object[6].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[6], &control_object[6].special_obj[1], "Static1");
        control_object[6].number_of_special_animations = 0;
        control_object[6].animations_frames[0][0] = 0;
        control_object[6].animations_frames[0][1] = 0;
        control_object[6].destroyed_object[0] = 1;
        control_object[6].end_animating_object = 0;
        control_object[6].animation_speed = 0.0f;
        control_object[6].distance_for_impact = 49;
    }

    if (collide_objects_ptr[5]) {    // 4d_wall.gsc
        NuSpecialFind(collide_objects_ptr[5], &control_object[5].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[5], &control_object[5].special_obj[1], "Static1");
        control_object[5].number_of_special_animations = 0;
        control_object[5].animations_frames[0][0] = 0;
        control_object[5].animations_frames[0][1] = 0;
        control_object[5].destroyed_object[0] = 1;
        control_object[5].end_animating_object = 0;
        control_object[5].animation_speed = 0.0f;
        control_object[5].distance_for_impact = 49;
    }

    if (collide_objects_ptr[12]) {    // 4stop.gsc
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[1], "StopSign");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[12], &control_object[12].special_obj[6], "Static5");
        control_object[12].number_of_special_animations = 5;
        control_object[12].animations_frames[0][0] = 1;
        control_object[12].animations_frames[0][1] = 13;
        control_object[12].animations_frames[1][0] = 14;
        control_object[12].animations_frames[1][1] = 24;
        control_object[12].animations_frames[2][0] = 25;
        control_object[12].animations_frames[2][1] = 34;
        control_object[12].animations_frames[3][0] = 35;
        control_object[12].animations_frames[3][1] = 45;
        control_object[12].animations_frames[4][0] = 46;
        control_object[12].animations_frames[4][1] = 60;
        control_object[12].destroyed_object[0] = 2;
        control_object[12].destroyed_object[1] = 3;
        control_object[12].destroyed_object[2] = 4;
        control_object[12].destroyed_object[3] = 5;
        control_object[12].destroyed_object[4] = 6;
        control_object[12].end_animating_object = 1;
        control_object[12].animation_speed = 0.18f;
        control_object[12].distance_for_impact = 100;
    }

    if (collide_objects_ptr[9]) {    // 4cone.gsc
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[1], "Cone1");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[9], &control_object[9].special_obj[6], "Static5");
        control_object[9].number_of_special_animations = 5;
        control_object[9].animations_frames[0][0] = 1;
        control_object[9].animations_frames[0][1] = 10;
        control_object[9].animations_frames[1][0] = 11;
        control_object[9].animations_frames[1][1] = 20;
        control_object[9].animations_frames[2][0] = 21;
        control_object[9].animations_frames[2][1] = 32;
        control_object[9].animations_frames[3][0] = 33;
        control_object[9].animations_frames[3][1] = 44;
        control_object[9].animations_frames[4][0] = 45;
        control_object[9].animations_frames[4][1] = 52;
        control_object[9].destroyed_object[0] = 2;
        control_object[9].destroyed_object[1] = 3;
        control_object[9].destroyed_object[2] = 4;
        control_object[9].destroyed_object[3] = 5;
        control_object[9].destroyed_object[4] = 6;
        control_object[9].end_animating_object = 1;
        control_object[9].animation_speed = 0.18f;
        control_object[9].distance_for_impact = 75;
    }

    if (collide_objects_ptr[29]) {    // 4trolley.gsc
        NuSpecialFind(collide_objects_ptr[29], &control_object[29].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[29], &control_object[29].special_obj[1], "Trolley");
        NuSpecialFind(collide_objects_ptr[29], &control_object[29].special_obj[2], "Static1");
        control_object[29].number_of_special_animations = 1;
        control_object[29].animations_frames[0][0] = 1;
        control_object[29].animations_frames[0][1] = 12;
        control_object[29].destroyed_object[0] = 2;
        control_object[29].end_animating_object = 1;
        control_object[29].animation_speed = 0.18f;
        control_object[29].distance_for_impact = 100;
    }

    if (collide_objects_ptr[14]) {    // 4table.gsc
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[14], &control_object[14].special_obj[6], "Static1");
        control_object[14].number_of_special_animations = 1;
        control_object[14].animations_frames[0][0] = 1;
        control_object[14].animations_frames[0][1] = 16;
        control_object[14].destroyed_object[0] = 6;
        control_object[14].end_animating_object = 5;
        control_object[14].animation_speed = 0.18f;
        control_object[14].distance_for_impact = 100;
    }

    if (collide_objects_ptr[20]) {    // 4column.gsc
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[4], "Static1");
        NuSpecialFind(collide_objects_ptr[20], &control_object[20].special_obj[5], "Static2");
        control_object[20].number_of_special_animations = 2;
        control_object[20].animations_frames[0][0] = 1;
        control_object[20].animations_frames[0][1] = 20;
        control_object[20].animations_frames[1][0] = 21;
        control_object[20].animations_frames[1][1] = 35;
        control_object[20].destroyed_object[0] = 4;
        control_object[20].destroyed_object[1] = 5;
        control_object[20].end_animating_object = 3;
        control_object[20].animation_speed = 0.18f;
        control_object[20].distance_for_impact = 100;
    }

    if (collide_objects_ptr[15]) {    // 4vend.gsc
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[1], "VendingMachine");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[15], &control_object[15].special_obj[6], "Static5");
        control_object[15].number_of_special_animations = 5;
        control_object[15].animations_frames[0][0] = 1;
        control_object[15].animations_frames[0][1] = 13;
        control_object[15].animations_frames[1][0] = 14;
        control_object[15].animations_frames[1][1] = 26;
        control_object[15].animations_frames[2][0] = 27;
        control_object[15].animations_frames[2][1] = 41;
        control_object[15].animations_frames[3][0] = 42;
        control_object[15].animations_frames[3][1] = 54;
        control_object[15].animations_frames[4][0] = 55;
        control_object[15].animations_frames[4][1] = 65;
        control_object[15].destroyed_object[0] = 2;
        control_object[15].destroyed_object[1] = 3;
        control_object[15].destroyed_object[2] = 4;
        control_object[15].destroyed_object[3] = 5;
        control_object[15].destroyed_object[4] = 6;
        control_object[15].end_animating_object = 1;
        control_object[15].animation_speed = 0.18f;
        control_object[15].distance_for_impact = 100;
    }

    if (collide_objects_ptr[19]) {    // 4map_mc.gsc
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[8], "Shard8");
        NuSpecialFind(collide_objects_ptr[19], &control_object[19].special_obj[9], "Static1");
        control_object[19].number_of_special_animations = 1;
        control_object[19].animations_frames[0][0] = 1;
        control_object[19].animations_frames[0][1] = 12;
        control_object[19].destroyed_object[0] = 9;
        control_object[19].end_animating_object = 8;
        control_object[19].animation_speed = 0.18f;
        control_object[19].distance_for_impact = 100;
    }
    if (collide_objects_ptr[21]) {    // 4busseat.gsc
        NuSpecialFind(collide_objects_ptr[21], &control_object[21].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[21], &control_object[21].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[21], &control_object[21].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[21], &control_object[21].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[21], &control_object[21].special_obj[4], "Static1");
        control_object[21].number_of_special_animations = 1;
        control_object[21].animations_frames[0][0] = 1;
        control_object[21].animations_frames[0][1] = 15;
        control_object[21].destroyed_object[0] = 4;
        control_object[21].end_animating_object = 3;
        control_object[21].animation_speed = 0.18f;
        control_object[21].distance_for_impact = 75;
    }

    if (collide_objects_ptr[13]) {    // 4pagoda.gsc
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[13], &control_object[13].special_obj[7], "Static1");
        control_object[13].number_of_special_animations = 1;
        control_object[13].animations_frames[0][0] = 1;
        control_object[13].animations_frames[0][1] = 24;
        control_object[13].destroyed_object[0] = 7;
        control_object[13].end_animating_object = 6;
        control_object[13].animation_speed = 0.18f;
        control_object[13].distance_for_impact = 75;
    }

    if (collide_objects_ptr[16]) {    // 4barrels.gsc
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[1], "Barrel1");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[2], "Barrel2");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[3], "Barrel3");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[4], "Barrel4");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[5], "Static1");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[6], "Static2");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[7], "Static3");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[8], "Static4");
        NuSpecialFind(collide_objects_ptr[16], &control_object[16].special_obj[9], "Static5");
        control_object[16].number_of_special_animations = 5;
        control_object[16].animations_frames[0][0] = 1;
        control_object[16].animations_frames[0][1] = 20;
        control_object[16].animations_frames[1][0] = 21;
        control_object[16].animations_frames[1][1] = 40;
        control_object[16].animations_frames[2][0] = 41;
        control_object[16].animations_frames[2][1] = 55;
        control_object[16].animations_frames[3][0] = 56;
        control_object[16].animations_frames[3][1] = 79;
        control_object[16].animations_frames[4][0] = 80;
        control_object[16].animations_frames[4][1] = 95;
        control_object[16].destroyed_object[0] = 5;
        control_object[16].destroyed_object[1] = 6;
        control_object[16].destroyed_object[2] = 7;
        control_object[16].destroyed_object[3] = 8;
        control_object[16].destroyed_object[4] = 9;
        control_object[16].end_animating_object = 4;
        control_object[16].animation_speed = 0.18f;
        control_object[16].distance_for_impact = 75;
    }

    if (collide_objects_ptr[17]) {    // 4barrel.gsc
        NuSpecialFind(collide_objects_ptr[17], &control_object[17].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[17], &control_object[17].special_obj[1], "StripeyBarrel");
        NuSpecialFind(collide_objects_ptr[17], &control_object[17].special_obj[2], "Static1");
        control_object[17].number_of_special_animations = 1;
        control_object[17].animations_frames[0][0] = 1;
        control_object[17].animations_frames[0][1] = 12;
        control_object[17].destroyed_object[0] = 2;
        control_object[17].end_animating_object = 1;
        control_object[17].animation_speed = 0.18f;
        control_object[17].distance_for_impact = 100;
    }

    if (collide_objects_ptr[18]) {    // 4seat.gsc
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[1], "Seat");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[18], &control_object[18].special_obj[6], "Static5");
        control_object[18].number_of_special_animations = 5;
        control_object[18].animations_frames[0][0] = 1;
        control_object[18].animations_frames[0][1] = 15;
        control_object[18].animations_frames[1][0] = 16;
        control_object[18].animations_frames[1][1] = 30;
        control_object[18].animations_frames[2][0] = 31;
        control_object[18].animations_frames[2][1] = 45;
        control_object[18].animations_frames[3][0] = 46;
        control_object[18].animations_frames[3][1] = 60;
        control_object[18].animations_frames[4][0] = 61;
        control_object[18].animations_frames[4][1] = 75;
        control_object[18].destroyed_object[0] = 2;
        control_object[18].destroyed_object[1] = 3;
        control_object[18].destroyed_object[2] = 4;
        control_object[18].destroyed_object[3] = 5;
        control_object[18].destroyed_object[4] = 6;
        control_object[18].end_animating_object = 1;
        control_object[18].animation_speed = 0.18f;
        control_object[18].distance_for_impact = 100;
    }

    if (collide_objects_ptr[11]) {    // 4boxes.gsc
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[0], "Staticstart");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[1], "Box1");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[2], "Box2");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[3], "Box3");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[4], "Static1");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[5], "Static2");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[6], "Static3");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[7], "Static4");
        NuSpecialFind(collide_objects_ptr[11], &control_object[11].special_obj[8], "Static5");
        control_object[11].number_of_special_animations = 5;
        control_object[11].animations_frames[0][0] = 1;
        control_object[11].animations_frames[0][1] = 12;
        control_object[11].animations_frames[1][0] = 13;
        control_object[11].animations_frames[1][1] = 23;
        control_object[11].animations_frames[2][0] = 24;
        control_object[11].animations_frames[2][1] = 34;
        control_object[11].animations_frames[3][0] = 35;
        control_object[11].animations_frames[3][1] = 46;
        control_object[11].animations_frames[4][0] = 47;
        control_object[11].animations_frames[4][1] = 60;
        control_object[11].destroyed_object[0] = 4;
        control_object[11].destroyed_object[1] = 5;
        control_object[11].destroyed_object[2] = 6;
        control_object[11].destroyed_object[3] = 7;
        control_object[11].destroyed_object[4] = 8;
        control_object[11].end_animating_object = 3;
        control_object[11].animation_speed = 0.18f;
        control_object[11].distance_for_impact = 75;
    }

    if (collide_objects_ptr[25]) {    // 4mall1.gsc
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[1], "MallSign1");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[25], &control_object[25].special_obj[6], "Static5");
        control_object[25].number_of_special_animations = 5;
        control_object[25].animations_frames[0][0] = 1;
        control_object[25].animations_frames[0][1] = 9;
        control_object[25].animations_frames[1][0] = 10;
        control_object[25].animations_frames[1][1] = 20;
        control_object[25].animations_frames[2][0] = 21;
        control_object[25].animations_frames[2][1] = 31;
        control_object[25].animations_frames[3][0] = 32;
        control_object[25].animations_frames[3][1] = 42;
        control_object[25].animations_frames[4][0] = 43;
        control_object[25].animations_frames[4][1] = 55;
        control_object[25].destroyed_object[0] = 2;
        control_object[25].destroyed_object[1] = 3;
        control_object[25].destroyed_object[2] = 4;
        control_object[25].destroyed_object[3] = 5;
        control_object[25].destroyed_object[4] = 6;
        control_object[25].end_animating_object = 1;
        control_object[25].animation_speed = 0.18f;
        control_object[25].distance_for_impact = 75;
    }

    if (collide_objects_ptr[26]) {    // 4mall2.gsc
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[1], "MallSign1");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[26], &control_object[26].special_obj[6], "Static5");
        control_object[26].number_of_special_animations = 5;
        control_object[26].animations_frames[0][0] = 1;
        control_object[26].animations_frames[0][1] = 9;
        control_object[26].animations_frames[1][0] = 10;
        control_object[26].animations_frames[1][1] = 20;
        control_object[26].animations_frames[2][0] = 21;
        control_object[26].animations_frames[2][1] = 31;
        control_object[26].animations_frames[3][0] = 32;
        control_object[26].animations_frames[3][1] = 42;
        control_object[26].animations_frames[4][0] = 43;
        control_object[26].animations_frames[4][1] = 55;
        control_object[26].destroyed_object[0] = 2;
        control_object[26].destroyed_object[1] = 3;
        control_object[26].destroyed_object[2] = 4;
        control_object[26].destroyed_object[3] = 5;
        control_object[26].destroyed_object[4] = 6;
        control_object[26].end_animating_object = 1;
        control_object[26].animation_speed = 0.18f;
        control_object[26].distance_for_impact = 75;
    }
    if (collide_objects_ptr[27]) {    // 4mall3.gsc
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[1], "MallSign1");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[27], &control_object[27].special_obj[6], "Static5");
        control_object[27].number_of_special_animations = 5;
        control_object[27].animations_frames[0][0] = 1;
        control_object[27].animations_frames[0][1] = 9;
        control_object[27].animations_frames[1][0] = 10;
        control_object[27].animations_frames[1][1] = 20;
        control_object[27].animations_frames[2][0] = 21;
        control_object[27].animations_frames[2][1] = 31;
        control_object[27].animations_frames[3][0] = 32;
        control_object[27].animations_frames[3][1] = 42;
        control_object[27].animations_frames[4][0] = 43;
        control_object[27].animations_frames[4][1] = 55;
        control_object[27].destroyed_object[0] = 2;
        control_object[27].destroyed_object[1] = 3;
        control_object[27].destroyed_object[2] = 4;
        control_object[27].destroyed_object[3] = 5;
        control_object[27].destroyed_object[4] = 6;
        control_object[27].end_animating_object = 1;
        control_object[27].animation_speed = 0.18f;
        control_object[27].distance_for_impact = 75;
    }

    if (collide_objects_ptr[30]) {    // yel_dsum.gsc
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[30], &control_object[30].special_obj[8], "Static2");
        control_object[30].number_of_special_animations = 2;
        control_object[30].animations_frames[0][0] = 0;
        control_object[30].animations_frames[0][1] = 20;
        control_object[30].animations_frames[1][0] = 21;
        control_object[30].animations_frames[1][1] = 50;
        control_object[30].destroyed_object[0] = 7;
        control_object[30].destroyed_object[1] = 8;
        control_object[30].end_animating_object = 6;
        control_object[30].animation_speed = 0.18f;
        control_object[30].distance_for_impact = 75;
    }

    if (collide_objects_ptr[31]) {    // red_dsum.gsc
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[31], &control_object[31].special_obj[8], "Static2");
        control_object[31].number_of_special_animations = 2;
        control_object[31].animations_frames[0][0] = 0;
        control_object[31].animations_frames[0][1] = 20;
        control_object[31].animations_frames[1][0] = 21;
        control_object[31].animations_frames[1][1] = 50;
        control_object[31].destroyed_object[0] = 7;
        control_object[31].destroyed_object[1] = 8;
        control_object[31].end_animating_object = 6;
        control_object[31].animation_speed = 0.18f;
        control_object[31].distance_for_impact = 75;
    }

    if (collide_objects_ptr[32]) {    // gre_dsum.gsc
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[32], &control_object[32].special_obj[8], "Static2");
        control_object[32].number_of_special_animations = 2;
        control_object[32].animations_frames[0][0] = 0;
        control_object[32].animations_frames[0][1] = 20;
        control_object[32].animations_frames[1][0] = 21;
        control_object[32].animations_frames[1][1] = 50;
        control_object[32].destroyed_object[0] = 7;
        control_object[32].destroyed_object[1] = 8;
        control_object[32].end_animating_object = 6;
        control_object[32].animation_speed = 0.18f;
        control_object[32].distance_for_impact = 75;
    }

    if (collide_objects_ptr[30]) {    // yel_dsum.gsc
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[30], &control_object[33].special_obj[8], "Static2");
        control_object[33].number_of_special_animations = 2;
        control_object[33].animations_frames[0][0] = 0;
        control_object[33].animations_frames[0][1] = 20;
        control_object[33].animations_frames[1][0] = 21;
        control_object[33].animations_frames[1][1] = 50;
        control_object[33].destroyed_object[0] = 7;
        control_object[33].destroyed_object[1] = 8;
        control_object[33].end_animating_object = 6;
        control_object[33].animation_speed = 0.18f;
        control_object[33].distance_for_impact = 75;
    }

    if (collide_objects_ptr[31]) {    // red_dsum.gsc
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[31], &control_object[34].special_obj[8], "Static2");
        control_object[34].number_of_special_animations = 2;
        control_object[34].animations_frames[0][0] = 0;
        control_object[34].animations_frames[0][1] = 20;
        control_object[34].animations_frames[1][0] = 21;
        control_object[34].animations_frames[1][1] = 50;
        control_object[34].destroyed_object[0] = 7;
        control_object[34].destroyed_object[1] = 8;
        control_object[34].end_animating_object = 6;
        control_object[34].animation_speed = 0.18f;
        control_object[34].distance_for_impact = 75;
    }

    if (collide_objects_ptr[32]) {    // gre_dsum.gsc
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[7], "Static1");
        NuSpecialFind(collide_objects_ptr[32], &control_object[35].special_obj[8], "Static2");
        control_object[35].number_of_special_animations = 2;
        control_object[35].animations_frames[0][0] = 0;
        control_object[35].animations_frames[0][1] = 20;
        control_object[35].animations_frames[1][0] = 21;
        control_object[35].animations_frames[1][1] = 50;
        control_object[35].destroyed_object[0] = 7;
        control_object[35].destroyed_object[1] = 8;
        control_object[35].end_animating_object = 6;
        control_object[35].animation_speed = 0.18f;
        control_object[35].distance_for_impact = 75;
    }

    if (collide_objects_ptr[36]) {    // 4plant1.gsc
        NuSpecialFind(collide_objects_ptr[36], &control_object[36].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[36], &control_object[36].special_obj[1], "Plant1");
        NuSpecialFind(collide_objects_ptr[36], &control_object[36].special_obj[2], "Static1");
        control_object[36].number_of_special_animations = 1;
        control_object[36].animations_frames[0][0] = 1;
        control_object[36].animations_frames[0][1] = 9;
        control_object[36].destroyed_object[0] = 2;
        control_object[36].end_animating_object = 1;
        control_object[36].animation_speed = 0.18f;
        control_object[36].distance_for_impact = 75;
    }

    if (collide_objects_ptr[23]) {    // 4carbar.gsc
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[5], "Static1");
        NuSpecialFind(collide_objects_ptr[23], &control_object[23].special_obj[6], "Static2");
        control_object[23].number_of_special_animations = 2;
        control_object[23].animations_frames[0][0] = 1;
        control_object[23].animations_frames[0][1] = 11;
        control_object[23].animations_frames[1][0] = 12;
        control_object[23].animations_frames[1][1] = 24;
        control_object[23].destroyed_object[0] = 5;
        control_object[23].destroyed_object[1] = 6;
        control_object[23].end_animating_object = 4;
        control_object[23].animation_speed = 0.18f;
        control_object[23].distance_for_impact = 75;
    }
    if (collide_objects_ptr[24]) {    // 4carbar2.gsc
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[5], "Static1");
        NuSpecialFind(collide_objects_ptr[24], &control_object[24].special_obj[6], "Static2");
        control_object[24].number_of_special_animations = 2;
        control_object[24].animations_frames[0][0] = 1;
        control_object[24].animations_frames[0][1] = 12;
        control_object[24].animations_frames[1][0] = 13;
        control_object[24].animations_frames[1][1] = 24;
        control_object[24].destroyed_object[0] = 5;
        control_object[24].destroyed_object[1] = 6;
        control_object[24].end_animating_object = 4;
        control_object[24].animation_speed = 0.18f;
        control_object[24].distance_for_impact = 75;
    }

    if (collide_objects_ptr[51]) {    // 4grfence.gsc
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[4], "Static1");
        NuSpecialFind(collide_objects_ptr[51], &control_object[51].special_obj[5], "Static2");
        control_object[51].number_of_special_animations = 2;
        control_object[51].animations_frames[0][0] = 1;
        control_object[51].animations_frames[0][1] = 15;
        control_object[51].animations_frames[1][0] = 16;
        control_object[51].animations_frames[1][1] = 30;
        control_object[51].destroyed_object[0] = 4;
        control_object[51].destroyed_object[1] = 5;
        control_object[51].end_animating_object = 3;
        control_object[51].animation_speed = 0.18f;
        control_object[51].distance_for_impact = 75;
    }

    if (collide_objects_ptr[37]) {    // 4roadsi.gsc
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[4], "Static1");
        NuSpecialFind(collide_objects_ptr[37], &control_object[37].special_obj[5], "Static2");
        control_object[37].number_of_special_animations = 2;
        control_object[37].animations_frames[0][0] = 1;
        control_object[37].animations_frames[0][1] = 12;
        control_object[37].animations_frames[1][0] = 13;
        control_object[37].animations_frames[1][1] = 24;
        control_object[37].destroyed_object[0] = 4;
        control_object[37].destroyed_object[1] = 5;
        control_object[37].end_animating_object = 3;
        control_object[37].animation_speed = 0.18f;
        control_object[37].distance_for_impact = 75;
    }

    if (collide_objects_ptr[38]) {    // 4jctbox.gsc
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[1], "JunctionBox");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[38], &control_object[38].special_obj[6], "Static5");
        control_object[38].number_of_special_animations = 5;
        control_object[38].animations_frames[0][0] = 1;
        control_object[38].animations_frames[0][1] = 13;
        control_object[38].animations_frames[1][0] = 14;
        control_object[38].animations_frames[1][1] = 26;
        control_object[38].animations_frames[2][0] = 27;
        control_object[38].animations_frames[2][1] = 38;
        control_object[38].animations_frames[3][0] = 39;
        control_object[38].animations_frames[3][1] = 50;
        control_object[38].animations_frames[4][0] = 51;
        control_object[38].animations_frames[4][1] = 62;
        control_object[38].destroyed_object[0] = 2;
        control_object[38].destroyed_object[1] = 3;
        control_object[38].destroyed_object[2] = 4;
        control_object[38].destroyed_object[3] = 5;
        control_object[38].destroyed_object[4] = 6;
        control_object[38].end_animating_object = 1;
        control_object[38].animation_speed = 0.18f;
        control_object[38].distance_for_impact = 75;
    }

    if (collide_objects_ptr[39]) {    // 4mstall1.gsc
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[39], &control_object[39].special_obj[8], "Static1");
        control_object[39].number_of_special_animations = 1;
        control_object[39].animations_frames[0][0] = 1;
        control_object[39].animations_frames[0][1] = 13;
        control_object[39].destroyed_object[0] = 8;
        control_object[39].end_animating_object = 7;
        control_object[39].animation_speed = 0.18f;
        control_object[39].distance_for_impact = 75;
    }

    if (collide_objects_ptr[40]) {    // 4mstall2.gsc
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[40], &control_object[40].special_obj[8], "Static1");
        control_object[40].number_of_special_animations = 1;
        control_object[40].animations_frames[0][0] = 1;
        control_object[40].animations_frames[0][1] = 15;
        control_object[40].destroyed_object[0] = 8;
        control_object[40].end_animating_object = 7;
        control_object[40].animation_speed = 0.18f;
        control_object[40].distance_for_impact = 75;
    }

    if (collide_objects_ptr[41]) {    // 4mstall5.gsc
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[41], &control_object[41].special_obj[8], "Static1");
        control_object[41].number_of_special_animations = 1;
        control_object[41].animations_frames[0][0] = 1;
        control_object[41].animations_frames[0][1] = 15;
        control_object[41].destroyed_object[0] = 8;
        control_object[41].end_animating_object = 7;
        control_object[41].animation_speed = 0.18f;
        control_object[41].distance_for_impact = 75;
    }

    if (collide_objects_ptr[42]) {    // 4plant3.gsc
        NuSpecialFind(collide_objects_ptr[42], &control_object[42].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[42], &control_object[42].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[42], &control_object[42].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[42], &control_object[42].special_obj[3], "Static1");
        control_object[42].number_of_special_animations = 1;
        control_object[42].animations_frames[0][0] = 1;
        control_object[42].animations_frames[0][1] = 10;
        control_object[42].destroyed_object[0] = 3;
        control_object[42].end_animating_object = 2;
        control_object[42].animation_speed = 0.18f;
        control_object[42].distance_for_impact = 75;
    }

    if (collide_objects_ptr[43]) {    // 4firehyd.gsc
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[1], "Firehydrant");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[3], "Static2");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[4], "Static3");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[5], "Static4");
        NuSpecialFind(collide_objects_ptr[43], &control_object[43].special_obj[6], "Static5");
        control_object[43].number_of_special_animations = 5;
        control_object[43].animations_frames[0][0] = 1;
        control_object[43].animations_frames[0][1] = 20;
        control_object[43].animations_frames[1][0] = 21;
        control_object[43].animations_frames[1][1] = 40;
        control_object[43].animations_frames[2][0] = 41;
        control_object[43].animations_frames[2][1] = 60;
        control_object[43].animations_frames[3][0] = 61;
        control_object[43].animations_frames[3][1] = 80;
        control_object[43].animations_frames[4][0] = 81;
        control_object[43].animations_frames[4][1] = 95;
        control_object[43].destroyed_object[0] = 2;
        control_object[43].destroyed_object[1] = 3;
        control_object[43].destroyed_object[2] = 4;
        control_object[43].destroyed_object[3] = 5;
        control_object[43].destroyed_object[4] = 6;
        control_object[43].end_animating_object = 1;
        control_object[43].animation_speed = 0.18f;
        control_object[43].distance_for_impact = 75;
    }

    if (collide_objects_ptr[44]) {    // 4b_ball.gsc
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[44], &control_object[44].special_obj[6], "Static1");
        control_object[44].number_of_special_animations = 1;
        control_object[44].animations_frames[0][0] = 1;
        control_object[44].animations_frames[0][1] = 15;
        control_object[44].destroyed_object[0] = 6;
        control_object[44].end_animating_object = 5;
        control_object[44].animation_speed = 0.18f;
        control_object[44].distance_for_impact = 75;
    }

    if (collide_objects_ptr[45]) {    // 4tem_sml.gsc
        NuSpecialFind(collide_objects_ptr[45], &control_object[45].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[45], &control_object[45].special_obj[1], "SmallLight");
        NuSpecialFind(collide_objects_ptr[45], &control_object[45].special_obj[2], "Static1");
        control_object[45].number_of_special_animations = 1;
        control_object[45].animations_frames[0][0] = 1;
        control_object[45].animations_frames[0][1] = 15;
        control_object[45].destroyed_object[0] = 2;
        control_object[45].end_animating_object = 1;
        control_object[45].animation_speed = 0.18f;
        control_object[45].distance_for_impact = 75;
    }

    if (collide_objects_ptr[46]) {    // 4petrol.gsc
        NuSpecialFind(collide_objects_ptr[46], &control_object[46].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[46], &control_object[46].special_obj[1], "petrolpump");
        NuSpecialFind(collide_objects_ptr[46], &control_object[46].special_obj[2], "Static1");
        NuSpecialFind(collide_objects_ptr[46], &control_object[46].special_obj[3], "Static2");
        control_object[46].number_of_special_animations = 2;
        control_object[46].animations_frames[0][0] = 1;
        control_object[46].animations_frames[0][1] = 12;
        control_object[46].animations_frames[1][0] = 13;
        control_object[46].animations_frames[1][1] = 25;
        control_object[46].destroyed_object[0] = 2;
        control_object[46].destroyed_object[1] = 3;
        control_object[46].end_animating_object = 1;
        control_object[46].animation_speed = 0.18f;
        control_object[46].distance_for_impact = 75;
    }

    if (collide_objects_ptr[52]) {    // 4scaff.gsc
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[52], &control_object[52].special_obj[7], "Static1");
        control_object[52].number_of_special_animations = 1;
        control_object[52].animations_frames[0][0] = 1;
        control_object[52].animations_frames[0][1] = 18;
        control_object[52].destroyed_object[0] = 7;
        control_object[52].end_animating_object = 6;
        control_object[52].animation_speed = 0.18f;
        control_object[52].distance_for_impact = 75;
    }

    if (collide_objects_ptr[47]) {    // gh_cen.gsc
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[0], "centre");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[1], "frag");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[2], "frag5");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[3], "frag6");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[4], "frag7");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[5], "frag8");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[6], "frag9");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[7], "frag10");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[8], "frag11");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[9], "frag12");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[10], "base");
        NuSpecialFind(collide_objects_ptr[47], &control_object[47].special_obj[11], "rubble");
        control_object[47].number_of_special_animations = 1;
        control_object[47].animations_frames[0][0] = 1;
        control_object[47].animations_frames[0][1] = 28;
        control_object[47].destroyed_object[0] = 11;
        control_object[47].end_animating_object = 10;
        control_object[47].animation_speed = 0.18f;
        control_object[47].distance_for_impact = 600;
    }

    if (collide_objects_ptr[48]) {    // gh_door.gsc
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[0], "door");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[1], "frag");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[2], "frag1");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[3], "frag2");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[4], "frag3");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[5], "frag4");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[6], "frag5");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[7], "tree3");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[8], "tree4");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[9], "base");
        NuSpecialFind(collide_objects_ptr[48], &control_object[48].special_obj[10], "rubble");
        control_object[48].number_of_special_animations = 1;
        control_object[48].animations_frames[0][0] = 1;
        control_object[48].animations_frames[0][1] = 37;
        control_object[48].destroyed_object[0] = 10;
        control_object[48].end_animating_object = 9;
        control_object[48].animation_speed = 0.18f;
        control_object[48].distance_for_impact = 600;
    }

    if (collide_objects_ptr[49]) {    // gh_mid.gsc
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[0], "mid");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[1], "frag");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[2], "frag5");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[3], "frag6");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[4], "frag7");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[5], "frag8");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[6], "frag9");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[7], "frag10");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[8], "frag11");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[9], "base");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[10], "tree");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[11], "tree1");
        NuSpecialFind(collide_objects_ptr[49], &control_object[49].special_obj[12], "rubble");
        control_object[49].number_of_special_animations = 1;
        control_object[49].animations_frames[0][0] = 1;
        control_object[49].animations_frames[0][1] = 34;
        control_object[49].destroyed_object[0] = 12;
        control_object[49].end_animating_object = 11;
        control_object[49].animation_speed = 0.18f;
        control_object[49].distance_for_impact = 600;
    }

    if (collide_objects_ptr[50]) {    // gh_end.gsc
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[0], "end");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[1], "frag1");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[2], "frag2");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[3], "frag3");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[4], "frag4");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[5], "frag5");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[6], "frag6");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[7], "frag7");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[8], "frag");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[9], "base");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[10], "tree1");
        NuSpecialFind(collide_objects_ptr[50], &control_object[50].special_obj[11], "rubble");
        control_object[50].number_of_special_animations = 1;
        control_object[50].animations_frames[0][0] = 1;
        control_object[50].animations_frames[0][1] = 28;
        control_object[50].destroyed_object[0] = 11;
        control_object[50].end_animating_object = 10;
        control_object[50].animation_speed = 0.18f;
        control_object[50].distance_for_impact = 600;
    }

    if (collide_objects_ptr[54]) {    // 4boat.gsc
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[8], "Shard8");
        NuSpecialFind(collide_objects_ptr[54], &control_object[54].special_obj[9], "Static1");
        control_object[54].number_of_special_animations = 1;
        control_object[54].animations_frames[0][0] = 1;
        control_object[54].animations_frames[0][1] = 60;
        control_object[54].destroyed_object[0] = 9;
        control_object[54].end_animating_object = 8;
        control_object[54].animation_speed = 0.18f;
        control_object[54].distance_for_impact = 150;
    }

    if (collide_objects_ptr[55]) {    // 4boat2.gsc
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[8], "Shard8");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[9], "Shard9");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[10], "Shard10");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[11], "Shard11");
        NuSpecialFind(collide_objects_ptr[55], &control_object[55].special_obj[12], "Static1");
        control_object[55].number_of_special_animations = 1;
        control_object[55].animations_frames[0][0] = 1;
        control_object[55].animations_frames[0][1] = 90;
        control_object[55].destroyed_object[0] = 12;
        control_object[55].end_animating_object = 11;
        control_object[55].animation_speed = 0.18f;
        control_object[55].distance_for_impact = 150;
    }

    if (collide_objects_ptr[56]) {    // 4pillar.gsc
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[1], "Shard1");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[2], "Shard2");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[3], "Shard3");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[4], "Shard4");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[5], "Shard5");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[6], "Shard6");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[7], "Shard7");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[8], "Shard8");
        NuSpecialFind(collide_objects_ptr[56], &control_object[56].special_obj[9], "Static1");
        control_object[56].number_of_special_animations = 1;
        control_object[56].animations_frames[0][0] = 1;
        control_object[56].animations_frames[0][1] = 27;
        control_object[56].destroyed_object[0] = 9;
        control_object[56].end_animating_object = 8;
        control_object[56].animation_speed = 0.18f;
        control_object[56].distance_for_impact = 100;
    }

    if (collide_objects_ptr[57]) {    // 4mine.gsc
        NuSpecialFind(collide_objects_ptr[57], &control_object[57].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[57], &control_object[57].special_obj[1], "Mine");
        NuSpecialFind(collide_objects_ptr[57], &control_object[57].special_obj[2], "Static1");
        control_object[57].number_of_special_animations = 1;
        control_object[57].animations_frames[0][0] = 1;
        control_object[57].animations_frames[0][1] = 3;
        control_object[57].destroyed_object[0] = 2;
        control_object[57].end_animating_object = 1;
        control_object[57].animation_speed = 0.18f;
        control_object[57].distance_for_impact = 75;
    }

    if (collide_objects_ptr[72]) {    // 4tnt.gsc
        NuSpecialFind(collide_objects_ptr[72], &control_object[72].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[72], &control_object[72].special_obj[1], "tnt");
        NuSpecialFind(collide_objects_ptr[72], &control_object[72].special_obj[2], "Static1");
        control_object[72].number_of_special_animations = 1;
        control_object[72].animations_frames[0][0] = 1;
        control_object[72].animations_frames[0][1] = 2;
        control_object[72].destroyed_object[0] = 2;
        control_object[72].end_animating_object = 1;
        control_object[72].animation_speed = 0.18f;
        control_object[72].distance_for_impact = 75;
    }

    if (collide_objects_ptr[71]) {    // 4noodle.gsc
        NuSpecialFind(collide_objects_ptr[71], &control_object[71].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[71], &control_object[71].special_obj[1], "BoxNoodles");
        NuSpecialFind(collide_objects_ptr[71], &control_object[71].special_obj[2], "Static1");
        control_object[71].number_of_special_animations = 1;
        control_object[71].animations_frames[0][0] = 1;
        control_object[71].animations_frames[0][1] = 2;
        control_object[71].destroyed_object[0] = 2;
        control_object[71].end_animating_object = 1;
        control_object[71].animation_speed = 0.18f;
        control_object[71].distance_for_impact = 75;
    }

    if (collide_objects_ptr[70]) {    // 4ribs.gsc
        NuSpecialFind(collide_objects_ptr[70], &control_object[70].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[70], &control_object[70].special_obj[1], "BoxSpareRib");
        NuSpecialFind(collide_objects_ptr[70], &control_object[70].special_obj[2], "Static1");
        control_object[70].number_of_special_animations = 1;
        control_object[70].animations_frames[0][0] = 1;
        control_object[70].animations_frames[0][1] = 2;
        control_object[70].destroyed_object[0] = 2;
        control_object[70].end_animating_object = 1;
        control_object[70].animation_speed = 0.18f;
        control_object[70].distance_for_impact = 75;
    }
    if (collide_objects_ptr[69]) {    // 4pepper.gsc
        NuSpecialFind(collide_objects_ptr[69], &control_object[69].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[69], &control_object[69].special_obj[1], "BoxPepper");
        NuSpecialFind(collide_objects_ptr[69], &control_object[69].special_obj[2], "Static1");
        control_object[69].number_of_special_animations = 1;
        control_object[69].animations_frames[0][0] = 1;
        control_object[69].animations_frames[0][1] = 2;
        control_object[69].destroyed_object[0] = 2;
        control_object[69].end_animating_object = 1;
        control_object[69].animation_speed = 0.18f;
        control_object[69].distance_for_impact = 75;
    }
    if (collide_objects_ptr[68]) {    // 4mustard.gsc
        NuSpecialFind(collide_objects_ptr[68], &control_object[68].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[68], &control_object[68].special_obj[1], "BoxMustard");
        NuSpecialFind(collide_objects_ptr[68], &control_object[68].special_obj[2], "Static1");
        control_object[68].number_of_special_animations = 1;
        control_object[68].animations_frames[0][0] = 1;
        control_object[68].animations_frames[0][1] = 2;
        control_object[68].destroyed_object[0] = 2;
        control_object[68].end_animating_object = 1;
        control_object[68].animation_speed = 0.18f;
        control_object[68].distance_for_impact = 75;
    }
    if (collide_objects_ptr[67]) {    // 4onion.gsc
        NuSpecialFind(collide_objects_ptr[67], &control_object[67].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[67], &control_object[67].special_obj[1], "BoxOnion");
        NuSpecialFind(collide_objects_ptr[67], &control_object[67].special_obj[2], "Static1");
        control_object[67].number_of_special_animations = 1;
        control_object[67].animations_frames[0][0] = 1;
        control_object[67].animations_frames[0][1] = 2;
        control_object[67].destroyed_object[0] = 2;
        control_object[67].end_animating_object = 1;
        control_object[67].animation_speed = 0.18f;
        control_object[67].distance_for_impact = 75;
    }
    if (collide_objects_ptr[66]) {    // 4sausage.gsc
        NuSpecialFind(collide_objects_ptr[66], &control_object[66].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[66], &control_object[66].special_obj[1], "BoxSausage");
        NuSpecialFind(collide_objects_ptr[66], &control_object[66].special_obj[2], "Static1");
        control_object[66].number_of_special_animations = 1;
        control_object[66].animations_frames[0][0] = 1;
        control_object[66].animations_frames[0][1] = 2;
        control_object[66].destroyed_object[0] = 2;
        control_object[66].end_animating_object = 1;
        control_object[66].animation_speed = 0.18f;
        control_object[66].distance_for_impact = 75;
    }

    if (collide_objects_ptr[65]) {    // 4tomato.gsc
        NuSpecialFind(collide_objects_ptr[65], &control_object[65].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[65], &control_object[65].special_obj[1], "BoxTomato");
        NuSpecialFind(collide_objects_ptr[65], &control_object[65].special_obj[2], "Static1");
        control_object[65].number_of_special_animations = 1;
        control_object[65].animations_frames[0][0] = 1;
        control_object[65].animations_frames[0][1] = 2;
        control_object[65].destroyed_object[0] = 2;
        control_object[65].end_animating_object = 1;
        control_object[65].animation_speed = 0.18f;
        control_object[65].distance_for_impact = 75;
    }
    if (collide_objects_ptr[64]) {    // 4cheese.gsc
        NuSpecialFind(collide_objects_ptr[64], &control_object[64].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[64], &control_object[64].special_obj[1], "BoxCheese");
        NuSpecialFind(collide_objects_ptr[64], &control_object[64].special_obj[2], "Static1");
        control_object[64].number_of_special_animations = 1;
        control_object[64].animations_frames[0][0] = 1;
        control_object[64].animations_frames[0][1] = 2;
        control_object[64].destroyed_object[0] = 2;
        control_object[64].end_animating_object = 1;
        control_object[64].animation_speed = 0.18f;
        control_object[64].distance_for_impact = 75;
    }

    if (collide_objects_ptr[63]) {    // 4pizza.gsc
        NuSpecialFind(collide_objects_ptr[63], &control_object[63].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[63], &control_object[63].special_obj[1], "BoxPizza");
        NuSpecialFind(collide_objects_ptr[63], &control_object[63].special_obj[2], "Static1");
        control_object[63].number_of_special_animations = 1;
        control_object[63].animations_frames[0][0] = 1;
        control_object[63].animations_frames[0][1] = 2;
        control_object[63].destroyed_object[0] = 2;
        control_object[63].end_animating_object = 1;
        control_object[63].animation_speed = 0.18f;
        control_object[63].distance_for_impact = 75;
    }
    if (collide_objects_ptr[62]) {    // 4jcane.gsc
        NuSpecialFind(collide_objects_ptr[62], &control_object[62].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[62], &control_object[62].special_obj[1], "JadeCane");
        NuSpecialFind(collide_objects_ptr[62], &control_object[62].special_obj[2], "Static1");
        control_object[62].number_of_special_animations = 1;
        control_object[62].animations_frames[0][0] = 1;
        control_object[62].animations_frames[0][1] = 2;
        control_object[62].destroyed_object[0] = 2;
        control_object[62].end_animating_object = 1;
        control_object[62].animation_speed = 0.18f;
        control_object[62].distance_for_impact = 75;
    }

    if (collide_objects_ptr[61]) {    // 4bomb.gsc
        NuSpecialFind(collide_objects_ptr[61], &control_object[61].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[61], &control_object[61].special_obj[1], "Bomb");
        NuSpecialFind(collide_objects_ptr[61], &control_object[61].special_obj[2], "Static1");
        control_object[61].number_of_special_animations = 1;
        control_object[61].animations_frames[0][0] = 1;
        control_object[61].animations_frames[0][1] = 2;
        control_object[61].destroyed_object[0] = 2;
        control_object[61].end_animating_object = 1;
        control_object[61].animation_speed = 0.18f;
        control_object[61].distance_for_impact = 75;
    }

    if (collide_objects_ptr[60]) {    // 4ngas.gsc
        NuSpecialFind(collide_objects_ptr[60], &control_object[60].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[60], &control_object[60].special_obj[1], "NerveGas");
        NuSpecialFind(collide_objects_ptr[60], &control_object[60].special_obj[2], "Static1");
        control_object[60].number_of_special_animations = 1;
        control_object[60].animations_frames[0][0] = 1;
        control_object[60].animations_frames[0][1] = 2;
        control_object[60].destroyed_object[0] = 2;
        control_object[60].end_animating_object = 1;
        control_object[60].animation_speed = 0.18f;
        control_object[60].distance_for_impact = 75;
    }
    if (collide_objects_ptr[59]) {    // 4secret.gsc
        NuSpecialFind(collide_objects_ptr[59], &control_object[59].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[59], &control_object[59].special_obj[1], "SecretItem");
        NuSpecialFind(collide_objects_ptr[59], &control_object[59].special_obj[2], "Static1");
        control_object[59].number_of_special_animations = 1;
        control_object[59].animations_frames[0][0] = 1;
        control_object[59].animations_frames[0][1] = 2;
        control_object[59].destroyed_object[0] = 2;
        control_object[59].end_animating_object = 1;
        control_object[59].animation_speed = 0.18f;
        control_object[59].distance_for_impact = 75;
    }
    if (collide_objects_ptr[58]) {    // 4bcase.gsc
        NuSpecialFind(collide_objects_ptr[58], &control_object[58].special_obj[0], "StaticStart");
        NuSpecialFind(collide_objects_ptr[58], &control_object[58].special_obj[1], "Suitcase");
        NuSpecialFind(collide_objects_ptr[58], &control_object[58].special_obj[2], "Static1");
        control_object[58].number_of_special_animations = 1;
        control_object[58].animations_frames[0][0] = 1;
        control_object[58].animations_frames[0][1] = 2;
        control_object[58].destroyed_object[0] = 2;
        control_object[58].end_animating_object = 1;
        control_object[58].animation_speed = 0.18f;
        control_object[58].distance_for_impact = 75;
    }
}

/*
================
DATA_SetUpTheTrees

Finds the models of the trees and lights. A missing one is only reported.
================
*/
void DATA_SetUpTheTrees(void)
{
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_1].special_obj, "Colt_ODA_ki2_shou")) {
        printf("special not found TREE_1!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_2].special_obj, "Colt_ODA_kikatamariA")) {
        printf("special not found TREE_2!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_3].special_obj, "Colt_ODA_kisyuugou")) {
        printf("special not found TREE_3!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_4].special_obj, "Colt_ODA_kisyuugouB")) {
        printf("special not found TREE_4!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_5].special_obj, "Colt_ODA_yama_ki_B")) {
        printf("special not found TREE_5!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_6].special_obj, "Colt_ODA_yama_ki_C")) {
        printf("special not found TREE_6!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_7].special_obj, "Colt_ODA_yama_ki_D")) {
        printf("special not found TREE_7!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_8].special_obj, "Colt_ODA_yama_ki_E")) {
        printf("special not found TREE_8!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_9].special_obj, "Colt_ODA_ki2_dai")) {
        printf("special not found TREE_9!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[TREE_10].special_obj, "Colt_ODA_ki2_chuu")) {
        printf("special not found TREE_10!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[LIGHT_1].special_obj, "Colb_Y_Gaitou_A")) {
        printf("special not found LIGHT_1!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[LIGHT_2].special_obj, "Colb_Y_Gaitou_B")) {
        printf("special not found LIGHT_2!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[LIGHT_3].special_obj, "Colb_Y_Gaitou_D")) {
        printf("special not found LIGHT_3!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[LIGHT_4].special_obj, "Colb_Y_Gaitou_C")) {
        printf("special not found LIGHT_4!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[LIGHT_5].special_obj, "Colb_O_gaitou_a")) {
        printf("special not found LIGHT_5!!!!!!!!!!!!!!!!!!!\n");
    }

    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[EXTRA_1].special_obj, "Colb_Y_Shingou_A")) {
        printf("special not found EXTRA_1!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[EXTRA_2].special_obj, "Colb_Y_Shingou_B")) {
        printf("special not found EXTRA_2!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[EXTRA_3].special_obj, "Colb_Y_Shingou_C")) {
        printf("special not found EXTRA_3!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[EXTRA_4].special_obj, "Colb_Y_Shingou_D")) {
        printf("special not found EXTRA_4!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[EXTRA_5].special_obj, "Colb_Y_Shingou_E")) {
        printf("special not found EXTRA_5!!!!!!!!!!!!!!!!!!!\n");
    }

    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[PALM_TREE].special_obj, "O_U_yasida")) {
        printf("special not found PALM_TREE!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[GLOW_LIGHT_1].special_obj, "G_Colb_Y_Gaitou_A")) {
        printf("special not found GLOW_LIGHT_1!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[GLOW_LIGHT_2].special_obj, "G_Colb_Y_Gaitou_B")) {
        printf("special not found GLOW_LIGHT_2!!!!!!!!!!!!!!!!!!!\n");
    }
    if (!NuSpecialFind(trees_ptr, &non_collide_control_object[GLOW_LIGHT_3].special_obj, "G_Colb_Y_Gaitou_D")) {
        printf("special not found GLOW_LIGHT_3!!!!!!!!!!!!!!!!!!!\n");
    }
}
