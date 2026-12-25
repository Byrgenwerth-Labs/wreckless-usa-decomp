// spline.c -- takes the pieces of a city's terrain and the splines around them out of the scenes, and finds
// the piece or the replay camera's box that a point lies in

#include "common.h"

// for each city, the pieces of its terrain with the number of polygons that they have
SPECIAL_TERRAIN_INFO i2l_poly_count[51] = {
    { 1842, "p01" },
    { 4090, "p02" },
    { 1361, "p03" },
    { 2194, "p04" },
    { 573, "p05" },
    { 1235, "p06" },
    { 2061, "p07" },
    { 2161, "p08" },
    { 796, "p09" },
    { 943, "p10" },
    { 1364, "p11" },
    { 801, "p12" },
    { 767, "p13" },
    { 894, "p14" },
    { 1662, "p15" },
    { 1614, "p16" },
    { 1706, "p17" },
    { 1666, "p18" },
    { 1077, "p19" },
    { 2093, "p20" },
    { 1802, "p21" },
    { 1985, "p22" },
    { 1931, "p23" },
    { 2122, "p24" },
    { 1466, "p25" },
    { 898, "p26" },
    { 1423, "p27" },
    { 27, "p28" },
    { 581, "p29" },
    { 1385, "p30" },
    { 435, "p31" },
    { 2149, "p32" },
    { 978, "p33" },
    { 514, "p34" },
    { 971, "p35" },
    { 1528, "p36" },
    { 2512, "p37" },
    { 572, "p38" },
    { 1138, "p39" },
    { 625, "p40" },
    { 753, "p41" },
    { 870, "p42" },
    { 860, "p43" },
    { 875, "p44" },
    { 469, "p45" },
    { 1451, "p46" },
    { 678, "p47" },
    { 706, "p48" },
    { 1171, "p49" },
    { 635, "p50" },
    { 2094, "p51" }
};
SPECIAL_TERRAIN_INFO r2u_poly_count[54] = {
    { 1046, "p1" },
    { 885, "p2" },
    { 1724, "p3" },
    { 1269, "p4" },
    { 1381, "p5" },
    { 1003, "p6" },
    { 1158, "p7" },
    { 1557, "p8" },
    { 996, "p9" },
    { 665, "p10" },
    { 856, "p11" },
    { 728, "p12" },
    { 745, "p13" },
    { 50, "p14" },
    { 480, "p15" },
    { 291, "p16" },
    { 482, "p17" },
    { 509, "p18" },
    { 1125, "p19" },
    { 1341, "p20" },
    { 712, "p21" },
    { 124, "p22" },
    { 578, "p23" },
    { 874, "p24" },
    { 1143, "p25" },
    { 448, "p26" },
    { 923, "p27" },
    { 789, "p28" },
    { 1853, "p29" },
    { 479, "p30" },
    { 639, "p31" },
    { 1419, "p32" },
    { 1064, "p33" },
    { 361, "p34" },
    { 480, "p35" },
    { 352, "p36" },
    { 272, "p37" },
    { 751, "p38" },
    { 1116, "p39" },
    { 594, "p40" },
    { 2075, "p41" },
    { 538, "p42" },
    { 1594, "p43" },
    { 910, "p44" },
    { 393, "p45" },
    { 289, "p46" },
    { 464, "p47" },
    { 85, "p48" },
    { 1240, "p49" },
    { 4034, "p50" },
    { 912, "p51" },
    { 1677, "p52" },
    { 1587, "p53" },
    { 331, "p54" }
};
SPECIAL_TERRAIN_INFO m2u_poly_count[89] = {
    { 993, "p1" },
    { 8, "p2" },
    { 656, "p3" },
    { 822, "p4" },
    { 261, "p5" },
    { 844, "p6" },
    { 1381, "p7" },
    { 642, "p8" },
    { 606, "p9" },
    { 228, "p10" },
    { 480, "p11" },
    { 392, "p12" },
    { 492, "p13" },
    { 348, "p14" },
    { 803, "p15" },
    { 1845, "p16" },
    { 527, "p17" },
    { 1234, "p18" },
    { 1323, "p19" },
    { 818, "p20" },
    { 1303, "p21" },
    { 1264, "p22" },
    { 1515, "p23" },
    { 1652, "p24" },
    { 706, "p25" },
    { 691, "p26" },
    { 648, "p27" },
    { 639, "p28" },
    { 306, "p29" },
    { 380, "p30" },
    { 468, "p31" },
    { 1433, "p32" },
    { 981, "p33" },
    { 579, "p34" },
    { 633, "p35" },
    { 572, "p36" },
    { 576, "p37" },
    { 292, "p38" },
    { 187, "p39" },
    { 1019, "p40" },
    { 667, "p41" },
    { 303, "p42" },
    { 388, "p43" },
    { 537, "p44" },
    { 523, "p45" },
    { 362, "p46" },
    { 1389, "p47" },
    { 525, "p48" },
    { 193, "p49" },
    { 523, "p50" },
    { 1016, "p51" },
    { 1220, "p52" },
    { 889, "p53" },
    { 123, "p54" },
    { 197, "p55" },
    { 109, "p56" },
    { 454, "p57" },
    { 1497, "p58" },
    { 311, "p59" },
    { 329, "p60" },
    { 120, "p61" },
    { 663, "p63" },
    { 73, "p64" },
    { 581, "p65" },
    { 353, "p66" },
    { 1469, "p67" },
    { 1577, "p68" },
    { 1892, "p69" },
    { 793, "p70" },
    { 377, "p71" },
    { 212, "p72" },
    { 1855, "p73" },
    { 996, "p74" },
    { 671, "p75" },
    { 973, "p76" },
    { 667, "p77" },
    { 464, "p78" },
    { 931, "p79" },
    { 606, "p80" },
    { 90, "p81" },
    { 374, "p82" },
    { 318, "p83" },
    { 298, "p84" },
    { 569, "p85" },
    { 208, "p86" },
    { 227, "p87" },
    { 407, "p88" },
    { 545, "p89" },
    { 725, "p0" }
};
SPECIAL_TERRAIN_INFO n2n_poly_count[10] = {
    { 2000, "p1" },
    { 2000, "p2" },
    { 2000, "p3" },
    { 2000, "p4" },
    { 2000, "p5" },
    { 2000, "p6" },
    { 2000, "p7" },
    { 2000, "p8" },
    { 2000, "p9" },
    { 2000, "p10" }
};
SPECIAL_TERRAIN_INFO a2g_poly_count[84] = {
    { 925, "p0" },
    { 1464, "p1" },
    { 1607, "p2" },
    { 1079, "p3" },
    { 343, "p5" },
    { 773, "p7" },
    { 1491, "p8" },
    { 689, "p9" },
    { 371, "p10" },
    { 496, "p12" },
    { 457, "p14" },
    { 749, "p17" },
    { 1512, "p19" },
    { 1223, "p22" },
    { 1373, "p23" },
    { 1521, "p24" },
    { 752, "p25" },
    { 885, "p26" },
    { 854, "p28" },
    { 308, "p29" },
    { 445, "p30" },
    { 477, "p31" },
    { 1107, "p33" },
    { 1056, "p34" },
    { 788, "p35" },
    { 720, "p36" },
    { 721, "p37" },
    { 292, "p38" },
    { 187, "p39" },
    { 726, "p41" },
    { 408, "p42" },
    { 494, "p43" },
    { 741, "p44" },
    { 905, "p45" },
    { 480, "p46" },
    { 792, "p47" },
    { 283, "p49" },
    { 962, "p50" },
    { 567, "p51" },
    { 735, "p52" },
    { 889, "p53" },
    { 129, "p54" },
    { 197, "p55" },
    { 635, "p56" },
    { 454, "p57" },
    { 584, "p59" },
    { 369, "p60" },
    { 200, "p61" },
    { 362, "p63" },
    { 33, "p64" },
    { 560, "p65" },
    { 369, "p66" },
    { 781, "p67" },
    { 1754, "p69" },
    { 150, "p70" },
    { 259, "p71" },
    { 346, "p72" },
    { 612, "p73" },
    { 1405, "p74" },
    { 1842, "p75" },
    { 888, "p77" },
    { 1440, "p78" },
    { 923, "p79" },
    { 1422, "p80" },
    { 1823, "p81" },
    { 698, "p82" },
    { 531, "p83" },
    { 432, "p84" },
    { 872, "p85" },
    { 241, "p87" },
    { 860, "p88" },
    { 1124, "p89" },
    { 584, "p90" },
    { 2261, "p91" },
    { 492, "p92" },
    { 981, "p94" },
    { 605, "p95" },
    { 227, "p96" },
    { 208, "p97" },
    { 87, "p98" },
    { 140, "p99" },
    { 926, "p100" },
    { 591, "p104" },
    { 991, "p105" }
};
// the pieces from which the sea can be seen; in N2N these are all but one
char *areas_with_no_sea_n2n[1] = { "p3" };
char *sea_viewable_areas_a2g[28] = {
    "p92", "p71", "p79", "p67", "p3", "p19", "p87", "p80", "p34", "p8", "p45", "p56", "p94", "p77", "p26", "p50",
    "p52", "p47", "p54", "p51", "p55", "p53", "p57", "p60", "p97", "p69", "p74", "p59"
};
char *sea_viewable_areas_i2l[16] = {
    "p47", "p46", "p50", "p49", "p48", "p43", "p39", "p42", "p38", "p30", "p34", "p01", "p05", "p51", "p40", "p29"
};
char *sea_viewable_areas_m2u[31] = {
    "p53", "p52", "p86", "p85", "p57", "p56", "p60", "p59", "p58", "p47", "p46", "p51", "p50", "p55", "p54", "p62",
    "p63", "p75", "p74", "p73", "p72", "p68", "p67", "p32", "p31", "p34", "p33", "p40", "p39", "p27", "p26"
};
char *sea_viewable_areas_r2u[33] = {
    "p53", "p48", "p52", "p47", "p51", "p46", "p50", "p45", "p49", "p44", "p25", "p22", "p26", "p53", "p42", "p32",
    "p31", "p26", "p24", "p34", "p20", "p41", "p44", "p37", "p30", "p27", "p23", "p28", "p16", "p15", "p17", "p18",
    "p19"
};
short splines_found_to_specials = 0;
short unaccounted_points = 0;
TERRAIN_OBJECT_TYPE terrain_data[90];
short pieces_already_counted_for[3];
short terrain_with_polycount;
short number_of_x_specials;
short number_of_replay_cam_splines;

/*
================
SPLINE_Extract_Terrain_And_Splines

Fills terrain_data for a city: each named object of the scene is a piece of terrain, or, when its name begins
with x, the high buildings of one. The spline with the piece's name and an s gives the border and the list of
pieces to draw from there. Then it reads the replay cameras' boxes and splines from a scene of their own. A
city that doesn't fit the tables in this file stops the game.
================
*/
void SPLINE_Extract_Terrain_And_Splines(NUGSCENE *scene_ptr_a1)
{
    short i;
    short k;
    short j;
    short nl;
    short number_of_splines;
    short number_of_spline_points;
    char temp_name[10];
    char poly_no_name[5];
    char spline_name[10];
    short temp_section_storage[70];
    NUVEC temp_pos;
    NUVEC *point;
    NUVEC vector;
    VARIPTR t_vari;
    char *temp_buffer_for_camera_splines;
    NUGSCENE *replay_splines;
    float spline_points[90][70][2];

    number_of_total_specials_in_scene = scene_ptr_a1->numspecial;
    number_of_splines = spline_ptr->numsplines;

    splines_found_to_specials = 0;
    terrain_with_polycount = 0;
    number_of_terrain_pieces_in_city = 0;
    number_of_x_specials = 0;

    for (i = 0; i < number_of_total_specials_in_scene; i++) {
        strcpy(temp_name, scene_ptr_a1->specials[i].name);
        if (temp_name[0] == 'x' || temp_name[0] == 'X') {
            number_of_x_specials++;
            continue;
        }
        number_of_terrain_pieces_in_city++;

        strlen(temp_name);    // the result isn't used
        NuSpecialFind(scene_ptr_a1, &terrain_data[i].special_obj, temp_name);

        if (city_level == CITY_A2G) {
            for (nl = 0; nl < number_of_total_specials_in_scene; nl++) {
                strcpy(poly_no_name, a2g_poly_count[nl].name);

                if (!strcmp(temp_name, poly_no_name)) {
                    terrain_with_polycount++;
                    terrain_data[i].number_of_polys = a2g_poly_count[nl].number_of_polys;
                    break;
                }
            }
        } else if (city_level == CITY_I2L) {
            for (nl = 0; nl < number_of_total_specials_in_scene; nl++) {
                strcpy(poly_no_name, i2l_poly_count[nl].name);

                if (!strcmp(temp_name, poly_no_name)) {
                    terrain_with_polycount++;
                    terrain_data[i].number_of_polys = i2l_poly_count[nl].number_of_polys;
                    break;
                }
            }
        } else if (city_level == CITY_N2N) {
            for (nl = 0; nl < number_of_total_specials_in_scene; nl++) {
                strcpy(poly_no_name, n2n_poly_count[nl].name);

                if (!strcmp(temp_name, poly_no_name)) {
                    terrain_with_polycount++;
                    terrain_data[i].number_of_polys = n2n_poly_count[nl].number_of_polys;
                    break;
                }
            }
        } else if (city_level == CITY_R2U) {
            for (nl = 0; nl < number_of_total_specials_in_scene; nl++) {
                strcpy(poly_no_name, r2u_poly_count[nl].name);

                if (!strcmp(temp_name, poly_no_name)) {
                    terrain_with_polycount++;
                    terrain_data[i].number_of_polys = r2u_poly_count[nl].number_of_polys;
                    break;
                }
            }
        } else if (city_level == CITY_M2U) {
            for (nl = 0; nl < number_of_total_specials_in_scene; nl++) {
                strcpy(poly_no_name, m2u_poly_count[nl].name);

                if (!strcmp(temp_name, poly_no_name)) {
                    terrain_with_polycount++;
                    terrain_data[i].number_of_polys = m2u_poly_count[nl].number_of_polys;
                    break;
                }
            }
        } else {
            terrain_with_polycount = number_of_total_specials_in_scene;
            terrain_data[i].number_of_polys = 100;
        }

        strcpy(terrain_data[i].name_of_special, temp_name);
        strcat(temp_name, "s");

        for (k = 0; k < number_of_splines; k++) {
            strcpy(spline_name, spline_ptr->splines[k].name);

            if (!strcmp(temp_name, spline_name)) {
                splines_found_to_specials++;

                number_of_spline_points = spline_ptr->splines[k].len;

                if (number_of_spline_points > 70) {
                    printf("Spline points exceeded maximum allocated space !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
                    exit(0);
                }

                point = (NUVEC *) spline_ptr->splines[k].pts;

                for (j = 0; j < number_of_spline_points; j++) {
                    if (j < 5) {
                        terrain_data[i].border_points[j][0] = point[j].x;
                        terrain_data[i].border_points[j][1] = point[j].z;
                    }

                    spline_points[i][j][0] = point[j].x;
                    spline_points[i][j][1] = point[j].z;
                }

                terrain_data[i].number_of_sections = number_of_spline_points - 5;

                if (terrain_data[i].number_of_sections == 0) {
                    printf("Faulty spline, not enough spline points in spline %s\n", spline_name);
                    exit(0);
                }
                if (terrain_data[i].number_of_sections < 3) {
                    if (city_level == CITY_I2L || city_level == CITY_A2G || city_level == CITY_R2U
                            || city_level == CITY_M2U) {
                        printf("2 or less boxes, very suspisious!!!!!! spline %s\n", spline_name);
                        exit(0);
                    }
                }
                goto found;
            }
        }

        printf("Spline Not Find spline %s!!!!!!!!!!!!!!!!!!!\n", spline_name);
        exit(0);

    found:
        terrain_data[i].centre_pos.x =
                (terrain_data[i].border_points[0][0] + terrain_data[i].border_points[1][0]
                + terrain_data[i].border_points[2][0] + terrain_data[i].border_points[3][0]) / 4.0f;

        terrain_data[i].centre_pos.z =
                (terrain_data[i].border_points[0][1] + terrain_data[i].border_points[1][1]
                + terrain_data[i].border_points[2][1] + terrain_data[i].border_points[3][1]) / 4.0f;

        terrain_data[i].centre_pos.y = 0.0f;
    }

    if (city_level == CITY_I2L) {
        if (number_of_splines != 51) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 51) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_A2G) {
        if (number_of_splines != 84) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 84) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_S2S) {
        if (number_of_splines != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_O2O) {
        if (number_of_splines != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_P2P) {
        if (number_of_splines != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 1) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_N2N) {
        if (number_of_splines != 10) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 10) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_R2U) {
        if (number_of_splines != 54) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 54) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else if (city_level == CITY_M2U) {
        if (number_of_splines != 89) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
        if (number_of_terrain_pieces_in_city != 89) {
            printf("Number of Splines not matching to #define terrain number!!!!!!!!!!!!!!!!!!\n");
            exit(0);
        }
    } else {
        printf("More debug code for new city!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
        exit(0);
    }

    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        terrain_data[i].high_buildings_present = 0;
    }

    // a special whose name begins with x holds the high buildings of the piece whose name follows from the third
    // letter on
    for (i = 0; i < number_of_total_specials_in_scene; i++) {
        strcpy(temp_name, scene_ptr_a1->specials[i].name);
        if (temp_name[0] == 'x' || temp_name[0] == 'X') {
            char temp_name_edited[10];

            temp_name_edited[0] = '\0';

            strcat(temp_name_edited, temp_name + 2);

            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                char terrain_name[10];

                strcpy(terrain_name, terrain_data[k].name_of_special);
                if (!strcmp(terrain_name, temp_name_edited)) {
                    terrain_data[k].high_buildings_present = 1;
                    NuSpecialFind(scene_ptr_a1, &terrain_data[k].high_buildings, temp_name);
                }
            }
        }
    }

    for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
        terrain_data[k].draw_sea = 0;
    }
    if (city_level == CITY_I2L) {
        for (i = 0; i < 16; i++) {
            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                if (!strcmp(sea_viewable_areas_i2l[i], terrain_data[k].name_of_special)) {
                    terrain_data[k].draw_sea = 1;
                }
            }
        }
    } else if (city_level == CITY_A2G) {
        for (i = 0; i < 28; i++) {
            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                if (!strcmp(sea_viewable_areas_a2g[i], terrain_data[k].name_of_special)) {
                    terrain_data[k].draw_sea = 1;
                }
            }
        }
    } else if (city_level == CITY_R2U) {
        for (i = 0; i < 33; i++) {
            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                if (!strcmp(sea_viewable_areas_r2u[i], terrain_data[k].name_of_special)) {
                    terrain_data[k].draw_sea = 1;
                }
            }
        }
    } else if (city_level == CITY_M2U) {
        for (i = 0; i < 31; i++) {
            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                if (!strcmp(sea_viewable_areas_m2u[i], terrain_data[k].name_of_special)) {
                    terrain_data[k].draw_sea = 1;
                }
            }
        }
    } else if (city_level == CITY_N2N) {
        for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
            terrain_data[k].draw_sea = 1;
        }
        for (i = 0; i < 1; i++) {
            for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
                if (!strcmp(areas_with_no_sea_n2n[i], terrain_data[k].name_of_special)) {
                    terrain_data[k].draw_sea = 0;
                }
            }
        }
    } else {
        for (k = 0; k < number_of_terrain_pieces_in_city; k++) {
            terrain_data[k].draw_sea = 1;
        }
    }

    if (terrain_with_polycount != number_of_terrain_pieces_in_city) {
        printf("POLY COUNT DOES NOT MATCH UP WITH NUMBER OF TERRAIN PIECES\n");
        exit(0);
    }

    // each spline point behind the five of the border lies in the box of one piece that belongs to this one's list
    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        for (j = 0; j < terrain_data[i].number_of_sections; j++) {
            temp_pos.x = spline_points[i][j + 5][0];
            temp_pos.z = spline_points[i][j + 5][1];

            temp_section_storage[j] = SPLINE_WhichSectionNumber(temp_pos.x, temp_pos.z);

            if (temp_section_storage[j] == -1) {
                printf("Point not in any box, terrain %d\n", i);
                unaccounted_points++;
                exit(0);
            }
        }

        SPLINE_SortSectionsByDistance(terrain_data[i].number_of_sections, temp_section_storage);

        vector.x = terrain_data[i].border_points[2][0] - terrain_data[i].border_points[0][0];
        vector.z = terrain_data[i].border_points[2][1] - terrain_data[i].border_points[0][1];

        terrain_data[i].check_centre_1.x = terrain_data[i].border_points[0][0] + vector.x * 0.333f;
        terrain_data[i].check_centre_1.z = terrain_data[i].border_points[0][1] + vector.z * 0.333f;

        terrain_data[i].check_centre_2.x = terrain_data[i].border_points[0][0] + vector.x * 0.666f;
        terrain_data[i].check_centre_2.z = terrain_data[i].border_points[0][1] + vector.z * 0.666f;
    }

    // The boxes and splines of the replay cameras. NuGScnRead's second argument is the end of the buffer, as nu2's
    // union of pointers
    temp_buffer_for_camera_splines = NuMemAllocFn(25000, "code/spline.c", 701);

    t_vari.voidptr = temp_buffer_for_camera_splines;

    if (city_level == CITY_I2L) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\world\\cam_i2l.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_A2G) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\world\\cam_a2g.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_R2U) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worldr2u\\cam_r2u.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_N2N) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worldn2n\\cam_n2n.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_M2U) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worldm2u\\cam_m2u.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_P2P) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worldp2p\\cam_p2p.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_O2O) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worldo2o\\cam_o2o.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else if (city_level == CITY_S2S) {
        replay_splines = NuGScnRead(&t_vari, (VARIPTR) (void *) (temp_buffer_for_camera_splines + 25000),
                "scene\\wrek\\worlds2s\\cam_s2s.gsc");

        number_of_replay_cam_splines = replay_splines->numsplines;
    } else {
        printf("No camera_splines\n");
        number_of_replay_cam_splines = 0;
        exit(0);
    }

    for (i = 0; i < number_of_replay_cam_splines; i++) {
        point = (NUVEC *) replay_splines->splines[i].pts;

        number_of_spline_points = replay_splines->splines[i].len;
        if (number_of_spline_points != 7) {
            printf("Spline point count not equal to 7, spline No: %d\n", i);
            exit(0);
        }

        for (j = 0; j < 4; j++) {
            replay_camera_boxes[i].bounding_box[j].x = point[j].x;
            replay_camera_boxes[i].bounding_box[j].z = point[j].z;
        }

        replay_camera_boxes[i].cam_spline[0].x = point[5].x;
        replay_camera_boxes[i].cam_spline[0].y = point[5].y;
        replay_camera_boxes[i].cam_spline[0].z = point[5].z;
        replay_camera_boxes[i].cam_spline[1].x = point[6].x;
        replay_camera_boxes[i].cam_spline[1].y = point[6].y;
        replay_camera_boxes[i].cam_spline[1].z = point[6].z;
    }

    if (replay_splines) {
        NuGScnRemove(replay_splines);
    }
    NuMemFreeFn(temp_buffer_for_camera_splines, "code/spline.c", 803);

    if (spline_ptr) {
        NuGScnRemove(spline_ptr);
    }
}

/*
================
SPLINE_SortSectionsByDistance

Sorts the list of pieces by their distance from its first one, whose list it is, and stores it there
================
*/
void SPLINE_SortSectionsByDistance(short no_of_sections, short *sections)
{
    short i;
    short j;
    float distance[70];
    float tmp;
    NUVEC centre;
    NUVEC temp_terrain;
    NUVEC vector;
    short current_terrain;
    short tmp_sections;

    for (i = 0; i < 70; i++) {
        distance[i] = 0.0f;
    }

    current_terrain = *sections;

    centre.x = terrain_data[current_terrain].centre_pos.x;
    centre.y = 0.0f;
    centre.z = terrain_data[current_terrain].centre_pos.z;

    for (i = 0; i < no_of_sections; i++) {
        temp_terrain.x = terrain_data[sections[i]].centre_pos.x;
        temp_terrain.y = 0.0f;
        temp_terrain.z = terrain_data[sections[i]].centre_pos.z;

        NuVecSub(&vector, &centre, &temp_terrain);
        distance[i] = NuVecMag(&vector);
    }

    for (i = 0; i < no_of_sections - 1; i++) {
        for (j = 0; j < no_of_sections - 1 - i; j++) {
            if (distance[j + 1] < distance[j]) {
                tmp = distance[j];
                distance[j] = distance[j + 1];
                distance[j + 1] = tmp;

                tmp_sections = sections[j];
                sections[j] = sections[j + 1];
                sections[j + 1] = tmp_sections;
            }
        }
    }

    for (i = 0; i < no_of_sections; i++) {
        terrain_data[current_terrain].sections_on_spline[i] = sections[i];
    }
}

/*
================
SPLINE_WhichSectionForReplay

Returns the number of the replay camera's box that the point lies in, the last one if there are several, or -1
================
*/
short SPLINE_WhichSectionForReplay(float x_pos, float z_pos)
{
    float x1;
    float x2;
    float z1;
    float z2;
    float za;
    float xa;
    float temp_test;
    int i;
    int k;
    int side_counter;
    int box_number;

    box_number = -1;

    za = z_pos;
    xa = x_pos;

    for (i = 0; i < number_of_replay_cam_splines; i++) {
        side_counter = 0;
        for (k = 0; k < 4; k++) {
            if (k < 3) {
                x1 = replay_camera_boxes[i].bounding_box[k].x;
                x2 = replay_camera_boxes[i].bounding_box[k + 1].x;
                z1 = replay_camera_boxes[i].bounding_box[k].z;
                z2 = replay_camera_boxes[i].bounding_box[k + 1].z;
            } else {
                x1 = replay_camera_boxes[i].bounding_box[k].x;
                x2 = replay_camera_boxes[i].bounding_box[0].x;
                z1 = replay_camera_boxes[i].bounding_box[k].z;
                z2 = replay_camera_boxes[i].bounding_box[0].z;
            }

            temp_test = z1 * (xa - x2) - z2 * (xa - x1) - za * (x1 - x2);
            if (temp_test < 0.0f) {
                break;
            }
            side_counter++;
        }
        if (side_counter == 4) {
            box_number = i;
        }
    }

    return box_number;
}

/*
================
SPLINE_WhichSectionNumber

Returns the number of the first piece of terrain whose border goes around the point, or -1. In the cities A2G,
R2U and M2U the borders run the other way round.
================
*/
short SPLINE_WhichSectionNumber(float x_pos, float z_pos)
{
    float x1;
    float x2;
    float z1;
    float z2;
    float za;
    float xa;
    float temp_test;
    int i;
    int k;
    int side_counter;
    int box_number;

    box_number = -1;

    za = z_pos;
    xa = x_pos;

    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        side_counter = 0;
        for (k = 0; k < 4; k++) {
            if (city_level == CITY_A2G || city_level == CITY_R2U || city_level == CITY_M2U) {
                x2 = terrain_data[i].border_points[k][0];
                x1 = terrain_data[i].border_points[k + 1][0];
                z2 = terrain_data[i].border_points[k][1];
                z1 = terrain_data[i].border_points[k + 1][1];
            } else {
                x1 = terrain_data[i].border_points[k][0];
                x2 = terrain_data[i].border_points[k + 1][0];
                z1 = terrain_data[i].border_points[k][1];
                z2 = terrain_data[i].border_points[k + 1][1];
            }

            temp_test = z1 * (xa - x2) - z2 * (xa - x1) - za * (x1 - x2);
            if (temp_test < 0.0f) {
                break;
            }
            side_counter++;
        }
        if (side_counter == 4) {
            box_number = i;
            break;
        }
    }

    return box_number;
}

/*
================
SPLINE_WhichSectionNumber_SecondPassForOverlaps

Like SPLINE_WhichSectionNumber, but passes over up to three pieces that were found before. current_box is
noted as number test_no of them.
================
*/
short SPLINE_WhichSectionNumber_SecondPassForOverlaps(float x_pos, float z_pos, short current_box, short test_no)
{
    float x1;
    float x2;
    float z1;
    float z2;
    float za;
    float xa;
    float temp_test;
    int i;
    int k;
    int side_counter;
    int box_number;

    box_number = -1;

    pieces_already_counted_for[test_no] = current_box;

    za = z_pos;
    xa = x_pos;

    for (i = 0; i < number_of_terrain_pieces_in_city; i++) {
        if (i == pieces_already_counted_for[0]) {
            continue;
        }
        if (i == pieces_already_counted_for[1]) {
            continue;
        }
        if (i == pieces_already_counted_for[2]) {
            continue;
        }

        side_counter = 0;
        for (k = 0; k < 4; k++) {
            if (city_level == CITY_A2G || city_level == CITY_R2U || city_level == CITY_M2U) {
                x2 = terrain_data[i].border_points[k][0];
                x1 = terrain_data[i].border_points[k + 1][0];
                z2 = terrain_data[i].border_points[k][1];
                z1 = terrain_data[i].border_points[k + 1][1];
            } else {
                x1 = terrain_data[i].border_points[k][0];
                x2 = terrain_data[i].border_points[k + 1][0];
                z1 = terrain_data[i].border_points[k][1];
                z2 = terrain_data[i].border_points[k + 1][1];
            }

            temp_test = z1 * (xa - x2) - z2 * (xa - x1) - za * (x1 - x2);
            if (temp_test < 0.0f) {
                break;
            }
            side_counter++;
        }
        if (side_counter == 4) {
            box_number = i;
            break;
        }
    }

    return box_number;
}
