// frontend.c -- the menus: memory card, the first menu, the missions of both stories, two players, cheats,
// options, loading and saving, and the choice of the car

#include "common.h"

int main_option = 0;
int fe_legal_and_start_main_option = 0;
short FE_Memory_Card = SAVEGAME_CHECKING_MEMORY_CARD;
short number_of_players = 0;
short player_count = 0;
int FRONTEND_car_menu_option = BUGGY;
short SS_game_state_old = 0;
short start_transition = 25;
short old_car_selection = 400;
short Bonus_Mission = 0;
int demo_clock = 0;
int cur_demo = 0;
// the missions and cars of the recorded demos
_demo_inf_struc DEMO_INFO[] = {
    { MISSION_A3_HARD, RED_SPORTS_CAR },
    { MISSION_B8_HARD, LOTUS },
    { MISSION_A2_HARD, RED_SPORTS_CAR }
};
float lower = -50.0f;
int first_go = 1;
float pad_vibration_damping;
short current_level;
short city_level;
char fe_sox[3];
char fe_soy[3];
char script_filename[64];
int yyxx;
int save_game_overwrite;
int FE_Format_Option;    // the answer to a question: 0 yes, 1 no
int came_from_menu;
int memcard_status;
short traffic_level;
int temp;
int soy;
int sox;
int y;
int soy0;
int soy1;
short index_to_cheat;
short number_of_bonus_cars;
short number_of_mission_cars;
FE_MISSION_SQUARE *temp_mission_ptr;
TWO_PLAYER_PARAMS *temp_two_player_ptr;
u_char show_continue;
float ideal_rot[NUMBER_OF_CAR_TEMPLATES];
int car_flash;
u_char move_up;
u_char move_down;
u_char move_left;
u_char move_right;
u_char l3_button;
u_char old_x_analog_left;
u_char old_x_analog_right;
u_char old_y_analog_up;
u_char old_y_analog_down;
u_char old_l3_button;

/*
================
FRONTEND_FrontEnd

Runs the menus for one frame. SS_game_state (FE_...) says which menu it is; the buttons move the cursor in sox
and soy and lead to the next menu. start_transition is set to 0 with every change and counts the frames since
then: up to 25 the change covers the screen, and the buttons that leave a menu don't work. At the end the
script, the city, the traffic, the time of day and the cars of the mission are chosen, and the state is
LOAD_INGAME.

The original contains the code under each `if (0)` in FE_START, behind a jump that always skips it.
================
*/
void FRONTEND_FrontEnd(void)
{
    int i;
    int left_x;
    int right_x;

    // paddata has the buttons that are held, paddata_db those just pressed. Cross (SCE_PADRdown) is for yes, triangle
    // (SCE_PADRup) for back

    // where yes and no stand in each language. The answer under the cursor has capital letters; a text is written four
    // times in a dark colour first, which gives it an outline
    if (language == 0) {
        left_x = 201;
        right_x = 245;
    }
    if (language == 1) {
        left_x = 204;
        right_x = 240;
    }
    if (language == 2) {
        left_x = 210;
        right_x = 239;
    }

    // The left stick and its button, as buttons: a push counts once. In buttons_hi a button that is held has a 0, and
    // 0xFD is the button of the left stick alone. While the second player chooses a car, it is the second pad
    if (player_count) {
        if (pad1->l_alg_x < 20) {
            if (old_x_analog_left == 1) {
                move_left = 0;
            } else {
                move_left = 1;
                old_x_analog_left = 1;
            }
        } else {
            old_x_analog_left = 0;
            move_left = 0;
        }
        if (pad1->l_alg_x > 220) {
            if (old_x_analog_right == 1) {
                move_right = 0;
            } else {
                move_right = 1;
                old_x_analog_right = 1;
            }
        } else {
            old_x_analog_right = 0;
            move_right = 0;
        }
        if (pad1->l_alg_y < 20) {
            if (old_y_analog_up == 1) {
                move_up = 0;
            } else {
                move_up = 1;
                old_y_analog_up = 1;
            }
        } else {
            old_y_analog_up = 0;
            move_up = 0;
        }
        if (pad1->l_alg_y > 220) {
            if (old_y_analog_down == 1) {
                move_down = 0;
            } else {
                move_down = 1;
                old_y_analog_down = 1;
            }
        } else {
            old_y_analog_down = 0;
            move_down = 0;
        }
        if (pad1->buttons_hi == 0xFD) {
            if (old_l3_button == 1) {
                l3_button = 0;
            } else {
                l3_button = 1;
                old_l3_button = 1;
            }
        } else {
            old_l3_button = 0;
            l3_button = 0;
        }
    } else {
        if (pad0->l_alg_x < 20) {
            if (old_x_analog_left == 1) {
                move_left = 0;
            } else {
                move_left = 1;
                old_x_analog_left = 1;
            }
        } else {
            old_x_analog_left = 0;
            move_left = 0;
        }
        if (pad0->l_alg_x > 220) {
            if (old_x_analog_right == 1) {
                move_right = 0;
            } else {
                move_right = 1;
                old_x_analog_right = 1;
            }
        } else {
            old_x_analog_right = 0;
            move_right = 0;
        }
        if (pad0->l_alg_y < 20) {
            if (old_y_analog_up == 1) {
                move_up = 0;
            } else {
                move_up = 1;
                old_y_analog_up = 1;
            }
        } else {
            old_y_analog_up = 0;
            move_up = 0;
        }
        if (pad0->l_alg_y > 220) {
            if (old_y_analog_down == 1) {
                move_down = 0;
            } else {
                move_down = 1;
                old_y_analog_down = 1;
            }
        } else {
            old_y_analog_down = 0;
            move_down = 0;
        }
        if (pad0->buttons_hi == 0xFD) {
            if (old_l3_button == 1) {
                l3_button = 0;
            } else {
                l3_button = 1;
                old_l3_button = 1;
            }
        } else {
            old_l3_button = 0;
            l3_button = 0;
        }
    }

    SNDMAN_ResetFireAndForget();

    norms_lets_goto_replay_mode = 0;

    // another menu than before: the cursor goes back to its last place in the menus that keep it
    if (SS_game_state != SS_game_state_old) {
        y = 0;
        sox = 0;
        soy = 0;
        SS_game_state_old = SS_game_state;
        i = 0;
        demo_clock = 0;
        switch (SS_game_state) {
        default:
            break;
        case FE_SCENARIO_A:
            i = 1;
            break;
        case FE_SCENARIO_B:
            i = 2;
            break;
        case FE_TWO_PLAYER:
            i = 3;
            break;
        }
        if (i && fe_sox[i - 1]) {
            sox = fe_sox[i - 1] - 1;
            soy = fe_soy[i - 1];
        }
    }

    demo_clock++;
    stored_rand++;
    stored_rand &= 0x7FF;

    // after 1800 frames without a button one of the three demos starts
    if (SS_game_state == FE_LEGAL_AND_START || SS_game_state == FE_MAIN_MENU) {
        if (pad0->paddata_db) {
            demo_clock = 0;
        }
        if (demo_clock >= 1800) {
            demo_clock = 0;

            current_level = DEMO_INFO[cur_demo].mission;
            FRONTEND_car_menu_option = DEMO_INFO[cur_demo].car;
            sox = current_level % 3;
            if (current_level >= MISSION_B1_EASY) {
                soy = (current_level - MISSION_B1_EASY) / 3;
                temp_mission_ptr = &bms[soy][sox];
            } else {
                soy = current_level / 3;
                temp_mission_ptr = &ams[soy][sox];
            }

            if (sox == 2) {
                Bonus_Mission = 1;
            } else {
                Bonus_Mission = 0;
            }
            NuStrCpy(script_filename, temp_mission_ptr->scriptname);
            traffic_level = temp_mission_ptr->traffic_level;
            VEH_density = traffic_level;
            city_level = temp_mission_ptr->city_level;
            SNDMAN_Mission_Level = temp_mission_ptr->SNDMAN_mission_level;
            CAR_night_time = temp_mission_ptr->night_time;
            current_level = temp_mission_ptr->current_mission;

            number_of_players = 1;
            TWO_PLAYER = 0;
            MULTI_player_2_vehicle = -1;
            start_transition = 0;
            soy1 = 0;
            soy0 = 0;
            demo_mode = 1;
            SS_game_state = FE_BRIEF_PAUSE_BEFORE_LOAD;
            SS_standard_delay = 4;
            start_transition = 0;
            cur_demo++;
            if (cur_demo == 3) {
                cur_demo = 0;
            }
        }
    }

    switch (SS_game_state) {
    case FE_START:
        SS_game_state = FE_ACTIVISION_MOVIE;
        SS_standard_delay = 0;
        save_cheats();

        // a start straight into a mission, switched off
        if (0) {
            first_go = 1;
            main_option = 0;
            SS_standard_delay = 4;
            SS_game_level = 1;

            if (0) {
                city_level = CITY_I2L;
                FRONTEND_car_menu_option = BUGGY;
                traffic_level = LIGHT_TRAFFIC;
                number_of_players = 1;
                TWO_PLAYER = 0;
            }

            if (0) {
                city_level = CITY_I2L;
                FRONTEND_car_menu_option = BUGGY;
                traffic_level = NO_TRAFFIC;
                number_of_players = 1;
                TWO_PLAYER = 0;
            }

            if (0) {
                city_level = CITY_I2L;
                FRONTEND_car_menu_option = BUBBLE;
                traffic_level = HEAVY_TRAFFIC;
                number_of_players = 1;
                TWO_PLAYER = 0;
            }

            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
            soy0 = 0;
            soy1 = -1;
            SS_game_state = FE_CAR_MENU;

            SS_game_state = FE_BRIEF_PAUSE_BEFORE_LOAD;
            start_transition = 0;
        }

        break;
    case FE_ACTIVISION_MOVIE:
        if (SS_standard_delay) {
            SS_standard_delay--;
        } else {
            NuMemDumpFn(100);

            SS_game_state = FE_MEMORY_CARD_CHECK;
            SS_standard_delay = 240;
            Wreckless_Sound.Music.Fire_And_Forget.play_music_menu = 1;
            FE_Format_Option = 1;
        }
        break;
    case FE_MEMORY_CARD_CHECK:
        FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
        FRONT_A_WriteMemoryCardMessage(SAVEGAME_CHECKING_MEMORY_CARD);
        if (SS_standard_delay) {
            SS_standard_delay--;
        } else {
            FE_Memory_Card = SAVEGAME_CheckMemoryCardStatus();

            SS_game_state = FE_AFTER_MEMORY_CARD_CHECK;
            SS_standard_delay = 300;
            memcard_status = 0;
        }

        break;
    case FE_AFTER_MEMORY_CARD_CHECK:
        // without a card, or without room on it, the player is asked: yes goes on, no checks again. Every other result
        // is shown for a while
        if (FE_Memory_Card != SAVEGAME_MEMORY_CARD_STATUS_OK) {
            if (FE_Memory_Card == SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT
                    || FE_Memory_Card == SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT) {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
                FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
                FRONT_A_DrawButtons();
                if (SS_standard_delay) {
                    SS_standard_delay--;
                } else {
                    FE_Memory_Card = SAVEGAME_CheckMemoryCardStatus();
                    SS_standard_delay = 300;
                }
                if (((pad0->paddata_db & SCE_PADLleft) || move_left) && start_transition > 25) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                    FE_Format_Option = 0;
                }
                if (((pad0->paddata_db & SCE_PADLright) || move_right) && start_transition > 25) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                    FE_Format_Option = 1;
                }

                if (FE_Format_Option == 1) {
                    SS_NuRndrRectUV2di_480(3136, 2336, 2048, 256, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, mat_yes_no);

                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, left_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                            300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, right_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                            300, 11);
                } else {
                    SS_NuRndrRectUV2di_480(2368, 2336, 2048, 256, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, mat_yes_no);

                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, left_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                            300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                            LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, right_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                            300, 11);
                }
                if ((pad0->paddata_db & SCE_PADRdown) || l3_button) {
                    if (FE_Format_Option == 1) {
                        SS_game_state = FE_MEMORY_CARD_CHECK;
                    } else {
                        memcard_status = 1;
                    }
                }
            } else {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
                FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
                if (SS_standard_delay) {
                    SS_standard_delay--;
                } else {
                    memcard_status = 1;
                }
            }
        } else {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_STATUS_OK) {
                came_from_menu = 1;
                SS_standard_delay = 300;
                memcard_status = 2;
            } else {
                memcard_status = 1;
            }
        }
        if (memcard_status == 1) {
            SS_game_state = FE_LEGAL_AND_START;
        }
        if (memcard_status == 2) {
            SS_game_state = FE_LEGAL_AND_START;
        }
        break;
    case FE_LEGAL_AND_START:
        {
            u_int colour;
            u_int colour2;
            short i;
            short j;    // unused in the original as well: the debug info lists it and the stack frame has room for it

            main_option = 0;

            FRONT_A_DrawRedBarsInBackground();
            FRONT_A_DrawScrollingCity(91, 6, 1);
            FRONT_A_DrawFrontLegalFeatures();
            FRONT_A_DrawBorders();
            FRONT_A_DrawButtons();
            FRONT_A_DrawAnimatingSillouettes();

            if (((pad0->paddata_db & SCE_PADLup) || move_up) && fe_legal_and_start_main_option) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                fe_legal_and_start_main_option--;
            }
            if (((pad0->paddata_db & SCE_PADLdown) || move_down) && fe_legal_and_start_main_option != 1) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                fe_legal_and_start_main_option++;
            }

            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                SS_game_level = 1;
                start_transition = 0;
                switch (fe_legal_and_start_main_option) {
                case 1:
                default:
                    SS_game_state = FE_PRE_LOAD_GAME;
                    came_from_menu = 1;
                    SS_standard_delay = 300;
                    break;
                case 0:
                    SS_game_state = FE_MAIN_MENU;
                    break;
                }
                fe_legal_and_start_main_option = 0;
            }

            if (fe_legal_and_start_main_option == 1) {
                colour = 0x802A5B72;
                colour2 = 0x80808080;
            }
            if (fe_legal_and_start_main_option == 0) {
                colour2 = 0x802A5B72;
                colour = 0x80808080;
            }

            // "continue" in place of "new game" once a mission was completed or unlocked
            show_continue = 0;
            if (ams[0][0].percentage == 0 && ams[0][1].percentage == 0 && ams[0][2].percentage == -1) {
                for (i = 1; i < 10; i++) {
                    if (ams[i][0].percentage != -1) {
                        show_continue = 1;
                    }
                    if (ams[i][1].percentage != -1) {
                        show_continue = 1;
                    }
                    if (ams[i][2].percentage != -1) {
                        show_continue = 1;
                    }
                }
            } else {
                show_continue = 1;
            }
            if (bms[0][0].percentage == 0 && bms[0][1].percentage == 0 && bms[0][2].percentage == -1) {
                for (i = 1; i < 10; i++) {
                    if (bms[i][0].percentage != -1) {
                        show_continue = 1;
                    }
                    if (bms[i][1].percentage != -1) {
                        show_continue = 1;
                    }
                    if (bms[i][2].percentage != -1) {
                        show_continue = 1;
                    }
                }
            } else {
                show_continue = 1;
            }

            if (show_continue == 1) {
                if (language == 0) {
                    SS_NuRndrRectUV2di_480(4272, 1936, uvs_7[BLANK_SMALL1].width * 16, uvs_7[BLANK_SMALL1].height * 16,
                            uvs_7[BLANK_SMALL1].x1, uvs_7[BLANK_SMALL1].y1, uvs_7[BLANK_SMALL1].x2,
                            uvs_7[BLANK_SMALL1].y2, colour2, materials[TWO_PLAYER_MISSION_NAMES]);
                } else if (language == 1) {
                    SS_NuRndrRectUV2di_480(4256, 1936, uvs_7[BLANK_SMALL1].width * 16, uvs_7[BLANK_SMALL1].height * 16,
                            uvs_7[BLANK_SMALL1].x1, uvs_7[BLANK_SMALL1].y1, uvs_7[BLANK_SMALL1].x2,
                            uvs_7[BLANK_SMALL1].y2, colour2, materials[TWO_PLAYER_MISSION_NAMES]);
                } else if (language == 2) {
                    SS_NuRndrRectUV2di_480(4624, 1936, uvs_7[BLANK_SMALL1].width * 16, uvs_7[BLANK_SMALL1].height * 16,
                            uvs_7[BLANK_SMALL1].x1, uvs_7[BLANK_SMALL1].y1, uvs_7[BLANK_SMALL1].x2,
                            uvs_7[BLANK_SMALL1].y2, colour2, materials[TWO_PLAYER_MISSION_NAMES]);
                }
            } else {
                if (language == 0) {
                    SS_NuRndrRectUV2di_480(4128, 1936, uvs_4[NEW_GAME].width * 16, uvs_4[NEW_GAME].height * 16,
                            uvs_4[NEW_GAME].x1, uvs_4[NEW_GAME].y1, uvs_4[NEW_GAME].x2, uvs_4[NEW_GAME].y2, colour2,
                            materials[ALL_TEXT]);
                } else if (language == 1) {
                    SS_NuRndrRectUV2di_480(3536, 1936, uvs_4[NEW_GAME].width * 16, uvs_4[NEW_GAME].height * 16,
                            uvs_4[NEW_GAME].x1, uvs_4[NEW_GAME].y1, uvs_4[NEW_GAME].x2, uvs_4[NEW_GAME].y2, colour2,
                            materials[ALL_TEXT]);
                } else if (language == 2) {
                    SS_NuRndrRectUV2di_480(4032, 1936, uvs_4[NEW_GAME].width * 16, uvs_4[NEW_GAME].height * 16,
                            uvs_4[NEW_GAME].x1, uvs_4[NEW_GAME].y1, uvs_4[NEW_GAME].x2, uvs_4[NEW_GAME].y2, colour2,
                            materials[ALL_TEXT]);
                }
            }
            if (language == 0) {
                SS_NuRndrRectUV2di_480(4064, 2192, uvs_4[LOAD_GAME_IMAGE].width * 16,
                        uvs_4[LOAD_GAME_IMAGE].height * 16, uvs_4[LOAD_GAME_IMAGE].x1, uvs_4[LOAD_GAME_IMAGE].y1,
                        uvs_4[LOAD_GAME_IMAGE].x2, uvs_4[LOAD_GAME_IMAGE].y2, colour, materials[ALL_TEXT]);
            } else if (language == 1) {
                SS_NuRndrRectUV2di_480(3600, 2192, uvs_4[LOAD_GAME_IMAGE].width * 16,
                        uvs_4[LOAD_GAME_IMAGE].height * 16, uvs_4[LOAD_GAME_IMAGE].x1, uvs_4[LOAD_GAME_IMAGE].y1,
                        uvs_4[LOAD_GAME_IMAGE].x2, uvs_4[LOAD_GAME_IMAGE].y2, colour, materials[ALL_TEXT]);
            } else if (language == 2) {
                SS_NuRndrRectUV2di_480(4064, 2192, uvs_4[LOAD_GAME_IMAGE].width * 16,
                        uvs_4[LOAD_GAME_IMAGE].height * 16, uvs_4[LOAD_GAME_IMAGE].x1, uvs_4[LOAD_GAME_IMAGE].y1,
                        uvs_4[LOAD_GAME_IMAGE].x2, uvs_4[LOAD_GAME_IMAGE].y2, colour, materials[ALL_TEXT]);
            }

            if (pad0->paddata_db & SCE_PADstart) {
                SS_game_level = 1;

                SS_game_state = FE_MAIN_MENU;
                start_transition = 0;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
            }

            first_go = 1;
            break;
        }
    case FE_MAIN_MENU:
        FE_Format_Option = 1;
        player_count = 0;
        Bonus_Mission = 0;
        demo_mode = 0;
        if (((pad0->paddata_db & SCE_PADLup) || move_up) && main_option) {
            main_option--;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLdown) || move_down) && main_option != 4) {
            main_option++;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
            main_option = 0;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
            SS_game_state = FE_LEGAL_AND_START;
            start_transition = 0;
        }

        // the two stories, the games for two players, the cheats and the options
        if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25) {
            switch (main_option) {
            case 0:
            default:
                SS_game_state = FE_SCENARIO_A;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_start = 1;
                break;
            case 1:
                SS_game_state = FE_SCENARIO_B;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_start = 1;
                break;
            case 2:
                SS_game_state = FE_TWO_PLAYER;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            case 3:
                SS_game_state = FE_CHEATS;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            case 4:
                SS_game_state = FE_OPTIONS;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            }
            main_option = 0;
            start_transition = 0;
        }

        FRONT_A_DrawRedBarsInBackground();
        FRONT_A_DrawScrollingCity(122, 6, 1);
        FRONT_A_DrawMainMenuFeatures(main_option);
        FRONT_A_DrawBorders();
        FRONT_A_DrawButtons();

        TWO_PLAYER = 0;
        break;
    case FE_SCENARIO_A:
        {
            short left_alignment = 250;
            short flash_text;    // BUG: it is read before it is set, unless the cursor was just moved

            demo_mode = 0;
            fe_sox[0] = sox + 1;
            fe_soy[0] = soy;
            player_count = 0;
            save_cheats();

            if (((pad0->paddata_db & SCE_PADLup) || move_up) && soy) {
                soy--;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLdown) || move_down) && soy != 9) {
                soy++;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLleft) || move_left) && sox) {
                sox--;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLright) || move_right) && sox != 2) {
                sox++;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }

            // what the mission is about, or how to unlock it; after a try to start it that text flashes
            temp_mission_ptr = &ams[soy][sox];

            car_flash++;
            if (start_transition > 25) {
                if (temp_mission_ptr->percentage != -1) {
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);

                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, left_alignment * 16,
                            1152, 0x80808080, LEFT_JUSTIFY, 270, 11);

                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 2960, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 2960, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 2992, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 2992, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            left_alignment * 16, 2976, 0x80808080, LEFT_JUSTIFY, 300, 11);
                    flash_text = 0;
                } else if (flash_text == 0 || (car_flash & 0x20)) {
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment - 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment + 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment - 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment + 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            left_alignment * 16, 1152, 0x80808080, LEFT_JUSTIFY, 270, 11);
                }
            }

            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25) {
                if (ams[soy][sox].percentage != -1) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                    if (sox == 2) {
                        Bonus_Mission = 1;
                    } else {
                        Bonus_Mission = 0;
                    }
                    SS_game_state = FE_CAR_MENU;
                    NuStrCpy(script_filename, ams[soy][sox].scriptname);
                    traffic_level = ams[soy][sox].traffic_level;
                    city_level = ams[soy][sox].city_level;
                    SNDMAN_Mission_Level = ams[soy][sox].SNDMAN_mission_level;
                    CAR_night_time = ams[soy][sox].night_time;
                    number_of_players = 1;
                    TWO_PLAYER = 0;
                    start_transition = 0;
                    soy1 = 0;
                    soy0 = 0;
                    current_level = ams[soy][sox].current_mission;
                } else {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;

                    flash_text = 1;
                }
            }

            if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
                SS_game_state = FE_MAIN_MENU;
                start_transition = 0;
            }

            FRONT_A_DrawRedBarsInBackground();
            FRONT_A_DrawScenarioScreen(sox, soy, 1);
            FRONT_A_DrawBorders();
            FRONT_A_DrawButtons();
            break;
        }
    case FE_SCENARIO_B:
        {
            short left_alignment = 250;
            short flash_text;    // BUG: it is read before it is set, unless the cursor was just moved

            demo_mode = 0;
            fe_sox[1] = sox + 1;
            fe_soy[1] = soy;
            player_count = 0;
            save_cheats();

            if (((pad0->paddata_db & SCE_PADLup) || move_up) && soy) {
                soy--;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLdown) || move_down) && soy != 9) {
                soy++;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLleft) || move_left) && sox) {
                sox--;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            if (((pad0->paddata_db & SCE_PADLright) || move_right) && sox != 2) {
                sox++;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                flash_text = 0;
            }
            FRONT_A_DrawRedBarsInBackground();
            FRONT_A_DrawScenarioScreen(sox, soy, 2);
            FRONT_A_DrawBorders();
            FRONT_A_DrawButtons();

            // what the mission is about, or how to unlock it; after a try to start it that text flashes
            temp_mission_ptr = &bms[soy][sox];

            car_flash++;
            if (start_transition > 25) {
                if (temp_mission_ptr->percentage != -1) {
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);

                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->mission_description_1].ptr, 13, left_alignment * 16,
                            1152, 0x80808080, LEFT_JUSTIFY, 270, 11);

                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 2960, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 2960, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment - 2) * 16, 2992, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            (left_alignment + 2) * 16, 2992, 0x40000A37, LEFT_JUSTIFY, 300, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->sub_mission_description_1].ptr, 13,
                            left_alignment * 16, 2976, 0x80808080, LEFT_JUSTIFY, 300, 11);
                    flash_text = 0;
                } else if (flash_text == 0 || (car_flash & 0x20)) {
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment - 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment + 2) * 16, 1136, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment - 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);
                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            (left_alignment + 2) * 16, 1168, 0x40000A37, LEFT_JUSTIFY, 270, 11);

                    FONT_WriteQuestion(text_ptrs[temp_mission_ptr->how_to_get_mission_unlocked].ptr, 13,
                            left_alignment * 16, 1152, 0x80808080, LEFT_JUSTIFY, 270, 11);
                }
            }

            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25) {
                if (bms[soy][sox].percentage != -1) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                    if (sox == 2) {
                        Bonus_Mission = 1;
                    } else {
                        Bonus_Mission = 0;
                    }
                    SS_game_state = FE_CAR_MENU;
                    NuStrCpy(script_filename, bms[soy][sox].scriptname);
                    traffic_level = bms[soy][sox].traffic_level;
                    city_level = bms[soy][sox].city_level;
                    SNDMAN_Mission_Level = bms[soy][sox].SNDMAN_mission_level;
                    CAR_night_time = bms[soy][sox].night_time;
                    number_of_players = 1;
                    TWO_PLAYER = 0;
                    start_transition = 0;
                    soy1 = 0;
                    soy0 = 0;
                    current_level = bms[soy][sox].current_mission;
                } else {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;

                    flash_text = 1;
                }
            }
            if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
                SS_game_state = FE_MAIN_MENU;
                start_transition = 0;
            }

            break;
        }
    case FE_TWO_PLAYER:
        save_cheats();
        player_count = 0;
        fe_sox[2] = sox + 1;
        fe_soy[2] = soy;
        if (((pad0->paddata_db & SCE_PADLup) || move_up) && soy) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
            soy--;
            sox = 0;
        }
        if (((pad0->paddata_db & SCE_PADLdown) || move_down) && soy != SPEEDY_BUS) {
            soy++;
            sox = 0;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLleft) || move_left) && sox) {
            sox--;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLright) || move_right) && sox != ZONE) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
            sox++;
        }

        temp_two_player_ptr = &two_player[soy][sox];
        FRONT_A_DrawRedBarsInBackground();
        FRONT_A_DrawScrollingCity(116, 6, 0);
        FRONT_A_DrawTwoPlayerScreen(sox, soy);
        FRONT_A_DrawBorders();
        FRONT_A_DrawButtons();

        if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25) {
            SS_game_state = FE_CAR_MENU;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;

            traffic_level = HEAVY_TRAFFIC;
            CAR_night_time = DAY_TIME;
            if (sox < JUNCTION) {
                NuStrCpy(script_filename, "scrcomp\\roam");
                city_level = CITY_I2L;
                SNDMAN_Mission_Level = 22;
            } else {
                NuStrCpy(script_filename, "scrcomp\\roama2g");
                city_level = CITY_A2G;
                SNDMAN_Mission_Level = 20;
            }

            // this game has its own cars
            if (soy == SPEEDY_BUS) {
                MULTI_player_1_vehicle = WAGBUS;
                MULTI_player_2_vehicle = ARMOURED_POLICE_CAR;
                SS_game_state = FE_BRIEF_PAUSE_BEFORE_LOAD;
                start_transition = 0;
                demo_mode = 0;
                SS_standard_delay = 4;
                player_count = 2;
            }

            number_of_players = 2;
            TWO_PLAYER = 1;
            MULTI_mission = soy;
            MULTI_sub_mission = sox;
            start_transition = 0;
        }

        if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
            SS_game_state = FE_MAIN_MENU;
            start_transition = 0;
            main_option = 2;
        }

        break;
    case FE_CHEATS:
        save_cheats();
        if (((pad0->paddata_db & SCE_PADLup) || move_up) && soy) {
            soy--;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLdown) || move_down) && soy != 9) {
            soy++;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLleft) || move_left) && sox) {
            sox--;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        if (((pad0->paddata_db & SCE_PADLright) || move_right) && sox != 1) {
            sox++;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }
        FRONT_A_DrawRedBarsInBackground();
        FRONT_A_DrawScrollingCity(12, 6, 0);
        FRONT_A_DrawCheatsMenu(sox, soy, l3_button);
        FRONT_A_DrawBorders();
        FRONT_A_DrawButtons();

        if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
            SS_game_state = FE_MAIN_MENU;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
            start_transition = 0;
            main_option = 3;
        }

        break;
    case FE_OPTIONS:
        {
            int index_of_option;
            NUCOLOUR32 temp_colour_on;
            NUCOLOUR32 temp_colour_off;

            if (((pad0->paddata_db & SCE_PADLup) || move_up) && soy) {
                soy--;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
            }
            if (((pad0->paddata_db & SCE_PADLdown) || move_down) && soy != 5) {
                soy++;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
            }
            FRONT_A_DrawRedBarsInBackground();
            FRONT_A_DrawScrollingCity(115, 6, 1);

            temp_colour_on = 0x8020C0C0;
            temp_colour_off = 0x80808080;

            // load, save, and show the saved replay (replay_level 255: there is none)
            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && (start_transition > 25 && soy == 0)) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                came_from_menu = 0;
                SS_game_state = FE_PRE_LOAD_GAME;
                SS_standard_delay = 300;
                start_transition = 0;
            }
            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && (start_transition > 25 && soy == 1)) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                SS_game_state = FE_PRE_SAVE_GAME;
                save_game_overwrite = 0;
                SS_standard_delay = 300;
                start_transition = 0;
            }

            if (((pad0->paddata_db & SCE_PADRdown) || l3_button) && (start_transition > 25 && soy == 2
                    && replay_level != 255)) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                current_level = replay_level;
                sox = current_level % 3;
                if (current_level >= MISSION_B1_EASY) {
                    soy = (current_level - MISSION_B1_EASY) / 3;
                    temp_mission_ptr = &bms[soy][sox];
                } else {
                    soy = current_level / 3;
                    temp_mission_ptr = &ams[soy][sox];
                }

                NuStrCpy(script_filename, temp_mission_ptr->scriptname);
                traffic_level = temp_mission_ptr->traffic_level;
                VEH_density = traffic_level;
                city_level = temp_mission_ptr->city_level;
                SNDMAN_Mission_Level = temp_mission_ptr->SNDMAN_mission_level;
                CAR_night_time = temp_mission_ptr->night_time;

                number_of_players = 1;
                TWO_PLAYER = 0;
                start_transition = 0;
                soy1 = 0;
                soy0 = 0;
                FRONTEND_car_menu_option = replay_car;
                demo_mode = 2;
                SS_game_state = FE_BRIEF_PAUSE_BEFORE_LOAD;
                start_transition = 0;

                for (i = 0; i < NUMBER_OF_CHEATS; i++) {
                    cheats[i].activated = replay_cheats[i];
                }
            }

            if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
                SS_game_state = FE_MAIN_MENU;
                start_transition = 0;
                main_option = 4;
            }

            // the volume of the music and of the sounds, and the vibration, with left and right
            index_of_option = soy;
            FRONT_A_DrawOptionScreenFeatures(soy);
            FRONT_A_DrawBorders();
            FRONT_A_DrawButtons();

            if (((pad0->paddata & SCE_PADLleft) || pad0->l_alg_x < 40)
                    && options[index_of_option].value != options[index_of_option].min) {
                options[index_of_option].value -= options[index_of_option].increment;
                if ((index_of_option == 3 || index_of_option == 4 || index_of_option == 5)
                        && options[index_of_option].value % 5 == 0) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            }
            if (((pad0->paddata & SCE_PADLright) || pad0->l_alg_x > 200)
                    && options[index_of_option].value != options[index_of_option].max) {
                options[index_of_option].value += options[index_of_option].increment;
                if ((index_of_option == 3 || index_of_option == 4 || index_of_option == 5)
                        && options[index_of_option].value % 5 == 0) {
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            }

            pad_vibration_damping = options[5].value / 128.0f;
            break;
        }
    case FE_PRE_LOAD_GAME:
        // the question whether to load. came_from_menu says where to go afterwards: 1 the first menu, 0 the options
        if (start_transition > 25) {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
            FRONT_A_WriteMemoryCardMessage(SAVEGAME_DO_YOU_WANT_TO_LOAD_GAME);
            FRONT_A_DrawButtons();
            if (((pad0->paddata_db & SCE_PADLleft) || move_left) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 0;
            }
            if (((pad0->paddata_db & SCE_PADLright) || move_right) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 1;
            }

            if (FE_Format_Option == 1) {
                SS_NuRndrRectUV2di_480(3136, 2336, 2048, 256, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, left_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, right_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
            } else {
                SS_NuRndrRectUV2di_480(2368, 2336, 2048, 256, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, left_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, right_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
            }
            if ((pad0->paddata_db & SCE_PADRdown) || l3_button) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                if (FE_Format_Option == 1) {
                    start_transition = 0;
                    if (came_from_menu == 1) {
                        SS_game_state = FE_LEGAL_AND_START;
                    }
                    if (came_from_menu == 0) {
                        SS_game_state = FE_OPTIONS;
                    }
                } else {
                    SS_standard_delay = 300;
                    SS_game_state = FE_LOAD_GAME_CHECK;
                }
            }
            if (pad0->paddata_db & SCE_PADRup) {
                start_transition = 0;
                if (came_from_menu == 1) {
                    SS_game_state = FE_LEGAL_AND_START;
                }
                if (came_from_menu == 0) {
                    SS_game_state = FE_OPTIONS;
                }
            }
        }
        break;
    case FE_LOAD_GAME_CHECK:
        // is there something to load?
        if (start_transition > 25) {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
            FRONT_A_WriteMemoryCardMessage(SAVEGAME_CHECKING_MEMORY_CARD);
            FE_Format_Option = 1;
        }
        if (SS_standard_delay) {
            SS_standard_delay--;
        } else {
            FE_Memory_Card = SAVEGAME_PreMenuLoadGame();
            if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_STATUS_OK) {
                SS_standard_delay = 300;
                SS_game_state = FE_LOAD_GAME;
            } else {
                SS_game_state = FE_LOAD_LOOP;
            }
        }
        break;
    case FE_LOAD_GAME:
        {
            int i;
            int j;

            if (start_transition > 25) {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
                FRONT_A_WriteMemoryCardMessage(SAVEGAME_MEMORY_CARD_LOADING);
                FE_Format_Option = 1;
            }
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                FE_Memory_Card = SAVEGAME_MenuLoadGame();
                if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_LOAD_SUCCESS) {
                    options[0] = Wreckless_SaveGame.options[0];
                    options[1] = Wreckless_SaveGame.options[1];
                    options[2] = Wreckless_SaveGame.options[2];
                    options[3] = Wreckless_SaveGame.options[3];
                    options[4] = Wreckless_SaveGame.options[4];
                    options[5] = Wreckless_SaveGame.options[5];
                    for (i = 0; i < 10; i++) {
                        for (j = 0; j < 3; j++) {
                            ams[i][j].index_of_bonus_car = Wreckless_SaveGame.ams[i][j].index_of_bonus_car;
                            ams[i][j].index_of_cheat = Wreckless_SaveGame.ams[i][j].index_of_cheat;
                            ams[i][j].percentage = Wreckless_SaveGame.ams[i][j].percentage;
                            ams[i][j].traffic_level = Wreckless_SaveGame.ams[i][j].traffic_level;
                            bms[i][j].index_of_bonus_car = Wreckless_SaveGame.bms[i][j].index_of_bonus_car;
                            bms[i][j].index_of_cheat = Wreckless_SaveGame.bms[i][j].index_of_cheat;
                            bms[i][j].percentage = Wreckless_SaveGame.bms[i][j].percentage;
                            bms[i][j].traffic_level = Wreckless_SaveGame.bms[i][j].traffic_level;
                        }
                    }
                    for (i = 0; i < NUMBER_OF_CHEATS; i++) {
                        cheats[i] = Wreckless_SaveGame.cheats[i];
                        replay_cheats[i] = Wreckless_SaveGame.replay_cheats[i];
                    }
                    save_cheats();
                    for (i = 0; i < 18000; i++) {
                        pad_recording[i] = Wreckless_SaveGame.pad_recording[i];
                    }
                    frame_count_for_pad_recording = Wreckless_SaveGame.framecount;

                    replay_level = Wreckless_SaveGame.replay_level;
                    replay_car = Wreckless_SaveGame.replay_car;
                    replay_rand = Wreckless_SaveGame.replay_rand;
                    memcpy(mission_cars_two_player, Wreckless_SaveGame.mission_cars_two_player,
                            sizeof(mission_cars_two_player));
                    memcpy(bonus_cars_two_player, Wreckless_SaveGame.bonus_cars_two_player,
                            sizeof(bonus_cars_two_player));
                    memcpy(mission_cars_available, Wreckless_SaveGame.mission_cars_available,
                            sizeof(mission_cars_available));
                    memcpy(bonus_cars_available, Wreckless_SaveGame.bonus_cars_available, sizeof(bonus_cars_available));
                }
                SS_game_state = FE_LOAD_LOOP;
                SS_standard_delay = 180;
            }
            break;
        }
    case FE_LOAD_LOOP:
        // the result: success goes away by itself, an error with the button for back
        if (start_transition > 25) {
            FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
            // an error and a success look the same in this release
            if (FE_Memory_Card >= SAVEGAME_SAVE_IS_CORRUPT
                    && FE_Memory_Card <= SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT) {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            } else {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            }
            if (FE_Memory_Card != SAVEGAME_MEMORY_CARD_LOAD_SUCCESS) {
                FRONT_A_DrawButtons();
            }
        }

        if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_LOAD_SUCCESS) {
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                start_transition = 0;
                if (came_from_menu == 1) {
                    SS_game_state = FE_LEGAL_AND_START;
                }
                if (came_from_menu == 0) {
                    SS_game_state = FE_OPTIONS;
                }
            }
        }
        if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25
                && FE_Memory_Card != SAVEGAME_MEMORY_CARD_LOAD_SUCCESS) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
            start_transition = 0;
            if (came_from_menu == 1) {
                SS_game_state = FE_LEGAL_AND_START;
            }
            if (came_from_menu == 0) {
                SS_game_state = FE_OPTIONS;
            }
            if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_OPERATION_SUCCESS) {
                FE_Memory_Card = SAVEGAME_MEMORY_CARD_STATUS_OK;
            } else {
                FE_Memory_Card = SAVEGAME_NO_MEMORY_CARD_PRESENT;
            }
            start_transition = 0;
        }
        break;
    case FE_PRE_SAVE_GAME:
        // the question whether to save
        if (start_transition > 25) {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
            FRONT_A_WriteMemoryCardMessage(SAVEGAME_DO_YOU_WANT_TO_SAVE_GAME);
            FRONT_A_DrawButtons();
            if (((pad0->paddata_db & SCE_PADLleft) || move_left) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 0;
            }
            if (((pad0->paddata_db & SCE_PADLright) || move_right) && start_transition > 25) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 1;
            }
            if (FE_Format_Option == 1) {
                SS_NuRndrRectUV2di_480(3136, 2336, 2048, 256, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, left_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, right_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
            } else {
                SS_NuRndrRectUV2di_480(2368, 2336, 2048, 256, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, left_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, right_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
            }
            if ((pad0->paddata_db & SCE_PADRdown) || l3_button) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                if (FE_Format_Option == 1) {
                    start_transition = 0;
                    SS_game_state = FE_OPTIONS;
                } else {
                    SS_standard_delay = 300;
                    SS_game_state = FE_SAVE_GAME_CHECK;
                }
            }
            if (pad0->paddata_db & SCE_PADRup) {
                start_transition = 0;
                SS_game_state = FE_OPTIONS;
            }
        }
        break;
    case FE_SAVE_GAME_CHECK:
        // can the card take it? Over an older game only after the question in FE_SAVE_LOOP
        if (start_transition > 25) {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
            FRONT_A_WriteMemoryCardMessage(SAVEGAME_CHECKING_MEMORY_CARD);
            FE_Format_Option = 1;
        }
        if (SS_standard_delay) {
            SS_standard_delay--;
        } else {
            FE_Memory_Card = SAVEGAME_PreMenuSaveGame();
            if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_STATUS_OK || (FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME
                    && save_game_overwrite == 1)) {
                SS_standard_delay = 300;
                SS_game_state = FE_SAVE_GAME;
            } else {
                if (FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
                    SAVEGAME_MenuLoadGame();
                }
                SS_game_state = FE_SAVE_LOOP;
                SS_standard_delay = 30;
            }
        }
        break;
    case FE_SAVE_GAME:
        {
            int j;

            if (start_transition > 25) {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
                FRONT_A_WriteMemoryCardMessage(SAVEGAME_MEMORY_CARD_SAVING);
                FE_Format_Option = 1;
            }
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                strcpy(Wreckless_SaveGame.SaveGameData, "SAVE SLOT 1");
                Wreckless_SaveGame.saved_game = 0x1001001001001001L;
                Wreckless_SaveGame.options[0] = options[0];
                Wreckless_SaveGame.options[1] = options[1];
                Wreckless_SaveGame.options[2] = options[2];
                Wreckless_SaveGame.options[3] = options[3];
                Wreckless_SaveGame.options[4] = options[4];
                Wreckless_SaveGame.options[5] = options[5];
                for (i = 0; i < 10; i++) {
                    for (j = 0; j < 3; j++) {
                        Wreckless_SaveGame.ams[i][j] = ams[i][j];
                        Wreckless_SaveGame.bms[i][j] = bms[i][j];
                    }
                }
                for (i = 0; i < NUMBER_OF_CHEATS; i++) {
                    Wreckless_SaveGame.cheats[i] = cheats[i];
                    Wreckless_SaveGame.replay_cheats[i] = replay_cheats[i];
                }
                for (i = 0; i < 18000; i++) {
                    Wreckless_SaveGame.pad_recording[i] = pad_recording[i];
                }
                Wreckless_SaveGame.framecount = frame_count_for_pad_recording;

                Wreckless_SaveGame.replay_level = replay_level;
                Wreckless_SaveGame.replay_car = replay_car;
                Wreckless_SaveGame.replay_rand = replay_rand;
                Wreckless_SaveGame.Frame_Count = Frame_Count;
                memcpy(Wreckless_SaveGame.mission_cars_two_player, mission_cars_two_player,
                        sizeof(Wreckless_SaveGame.mission_cars_two_player));
                memcpy(Wreckless_SaveGame.bonus_cars_two_player, bonus_cars_two_player,
                        sizeof(Wreckless_SaveGame.bonus_cars_two_player));
                memcpy(Wreckless_SaveGame.mission_cars_available, mission_cars_available,
                        sizeof(Wreckless_SaveGame.mission_cars_available));
                memcpy(Wreckless_SaveGame.bonus_cars_available, bonus_cars_available,
                        sizeof(Wreckless_SaveGame.bonus_cars_available));
                FE_Memory_Card = SAVEGAME_MenuSaveGame();
                SS_game_state = FE_SAVE_LOOP;
                SS_standard_delay = 24;
            }
            break;
        }
    case FE_SAVE_LOOP:
        // The result, and two questions: whether to format the card, and whether to replace the older game. While a
        // question is shown the card is checked again and again, in case that it was changed
        if (start_transition > 25) {
            if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED || FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
                SS_clock--;    // the background stands still
            }
            FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
            // an error and a success look the same in this release
            if (FE_Memory_Card >= SAVEGAME_SAVE_IS_CORRUPT
                    && FE_Memory_Card <= SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT) {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            } else {
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            }
            if (FE_Memory_Card != SAVEGAME_MEMORY_CARD_SAVE_SUCCESS) {
                FRONT_A_DrawButtons();
            }
        }
        if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_SAVE_SUCCESS) {
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                SS_game_state = FE_OPTIONS;
                start_transition = 0;
            }
        }

        if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25
                && FE_Memory_Card != SAVEGAME_MEMORY_CARD_SAVE_SUCCESS) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
            SS_game_state = FE_OPTIONS;
            start_transition = 0;
        }

        if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED || FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
            if (FE_Format_Option == 1) {
                SS_NuRndrRectUV2di_480(3136, 2336, 2048, 256, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_yes], 13, left_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_NO], 13, right_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
            } else {
                SS_NuRndrRectUV2di_480(2368, 2336, 2048, 256, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, mat_yes_no);

                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, (left_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_YES], 13, left_x * 16, 2208, 0x802A5B72, LEFT_JUSTIFY,
                        300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2192, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x - 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, (right_x + 2) * 16, 2224, 0x40000A37,
                        LEFT_JUSTIFY, 300, 11);
                FONT_WriteQuestion(SAVEGAME_ExtraMsg[SAVEGAME_no], 13, right_x * 16, 2208, 0x80808080, LEFT_JUSTIFY,
                        300, 11);
            }
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                int temp_id = Wreckless_SaveGame.Frame_Count;

                if (FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
                    FONT_render_stored_letters();
                    NuRndrEndScene();
                    NuRndrSwapScreen(-1);
                    NuPs2EnableAutoScreenSwap();
                    FE_Memory_Card = SAVEGAME_PreMenuSaveGame();
                    SS_standard_delay = 24;
                    if (FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
                        int yy;

                        yy = SAVE_TEST();
                        if (yy != temp_id) {
                            SS_standard_delay = 300;
                            SS_game_state = FE_SAVE_GAME_CHECK;
                        }
                    } else {
                        SS_game_state = FE_SAVE_GAME_CHECK;
                        SS_standard_delay = 300;
                    }
                    NuPs2DisableAutoScreenSwap();
                    NuRndrBeginScene(-1);
                    FONT_init_stored_letters();
                } else if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED) {
                    FE_Memory_Card = SAVEGAME_PreMenuSaveGame();
                    SS_standard_delay = 30;
                    if (FE_Memory_Card != SAVEGAME_MEMORY_CARD_IS_UNFORMATTED) {
                        SS_game_state = FE_SAVE_GAME_CHECK;
                    } else {
                        FE_Memory_Card = SAVEGAME_MEMORY_CARD_IS_UNFORMATTED;
                    }
                }
            }
            if (((pad0->paddata & SCE_PADLleft) || move_left) && (start_transition > 25 && SS_standard_delay - 1 > 0
                    && FE_Format_Option)) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 0;
            }
            if (((pad0->paddata & SCE_PADLright) || move_right) && (start_transition > 25 && SS_standard_delay - 1 > 0
                    && FE_Format_Option != 1)) {
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                FE_Format_Option = 1;
            }
            if ((pad0->paddata_db & SCE_PADRdown) || l3_button) {
                if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED) {
                    if (FE_Format_Option == 1) {
                        Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                        SS_game_state = FE_OPTIONS;
                        start_transition = 0;
                    } else {
                        FE_Memory_Card = SAVEGAME_PreMenuSaveGame();
                        if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_IS_UNFORMATTED) {
                            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                            SS_game_state = FE_FORMAT_MEMORY_CARD;
                            start_transition = 0;
                            SS_standard_delay = 240;
                        } else {
                            SS_standard_delay = 300;
                            SS_game_state = FE_SAVE_GAME_CHECK;
                        }
                    }
                }
                if (FE_Memory_Card == SAVEGAME_PREVIOUS_SAVEGAME) {
                    if (FE_Format_Option == 1) {
                        Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                        SS_game_state = FE_OPTIONS;
                        start_transition = 0;
                    } else {
                        int yy;
                        int temp_id;

                        FONT_render_stored_letters();
                        NuRndrEndScene();
                        NuRndrSwapScreen(-1);
                        NuPs2EnableAutoScreenSwap();
                        temp_id = Wreckless_SaveGame.Frame_Count;
                        yy = SAVE_TEST();
                        if (yy != temp_id || yy == -1) {
                            SS_standard_delay = 300;
                            SS_game_state = FE_SAVE_GAME_CHECK;
                            save_game_overwrite = 0;
                        } else {
                            save_game_overwrite = 1;
                        }
                        NuPs2DisableAutoScreenSwap();
                        NuRndrBeginScene(-1);
                        FONT_init_stored_letters();
                        Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                        SS_game_state = FE_SAVE_GAME_CHECK;
                        start_transition = 0;
                        SS_standard_delay = 300;
                    }
                }
            }
        }
        break;
    case FE_FORMAT_MEMORY_CARD:
        if (start_transition > 25) {
            FRONT_A_DrawMemcardScreen(FE_MEMCARD_CHECK_TEXT);
            FRONT_A_WriteMemoryCardMessage(SAVEGAME_MEMORY_CARD_FORMATTING);
        }
        if (SS_standard_delay) {
            SS_standard_delay--;
        } else {
            FE_Memory_Card = SAVEGAME_MenuFormatCard();
            SS_game_state = FE_FORMAT_MEMORY_CARD_LOOP;
            SS_standard_delay = 240;
            start_transition = 0;
        }
        break;
    case FE_FORMAT_MEMORY_CARD_LOOP:
        // the result: then the game is saved, or back to the options
        if (start_transition > 25) {
            if (FE_Memory_Card != SAVEGAME_MEMORY_CARD_FORMAT_SUCCESS) {
                FRONT_A_WriteMemoryCardMessage(SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT);
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
                FRONT_A_DrawButtons();
                if ((pad0->paddata_db & SCE_PADRup) && start_transition > 25) {
                    SS_game_state = FE_OPTIONS;
                    SS_standard_delay = 240;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
                    start_transition = 0;
                }
            } else {
                FRONT_A_WriteMemoryCardMessage(FE_Memory_Card);
                FRONT_A_DrawMemcardScreen(FE_MEMCARD_RESULT_TEXT);
            }
        }

        if (SS_standard_delay) {
            SS_standard_delay--;
        } else if (FE_Memory_Card == SAVEGAME_MEMORY_CARD_FORMAT_SUCCESS) {
            SS_game_state = FE_SAVE_GAME;
            SS_standard_delay = 240;
        }
        break;
    case FE_CAR_MENU:
        {
            int car_selection;
            int car_col;
            int paddata_db;
            u_char temp_car;
            u_char k;
            u_char j;
            u_char l;

            VEH_density = traffic_level;

            paddata_db = pad0->paddata_db;
            if (player_count) {
                paddata_db = pad1->paddata_db;
            }
            // The cars for this mission: the left column has the cars of the missions, the right one the others
            number_of_bonus_cars = 0;
            number_of_mission_cars = 0;

            if (soy1 == -1) {
                soy1 = 0;
                sox = 0;
            }

            // the names of the cars stand elsewhere in the French and German pictures
            if (language == 1) {
                for (i = 0; i < 12; i++) {
                    mission_cars_all[i].text_offset = french_mission_cars_offsets[i];
                }
                for (i = 0; i < 20; i++) {
                    bonus_cars_all[i].text_offset = french_bonus_cars_offsets[i];
                }
            } else if (language == 2) {
                for (i = 0; i < 12; i++) {
                    mission_cars_all[i].text_offset = german_mission_cars_offsets[i];
                }
                for (i = 0; i < 20; i++) {
                    bonus_cars_all[i].text_offset = german_bonus_cars_offsets[i];
                }
            }
            // The cars of the mission, those that can be driven (available 1) in front of the locked ones (0); 2 isn't
            // shown. The places behind them get 200, which means none
            if (TWO_PLAYER == 0) {
                for (i = 0; i < 12; i++) {
                    if (mission_cars_available[SNDMAN_Mission_Level][i].available != 2) {
                        number_of_mission_cars++;
                    }
                }
                for (i = 0; i < 20; i++) {
                    if (bonus_cars_available[SNDMAN_Mission_Level][i].available != 2) {
                        number_of_bonus_cars++;
                    }
                }
                k = 0;
                l = 0;

                for (i = 0; i < 12; i++) {
                    if (mission_cars_available[SNDMAN_Mission_Level][i].available != 2) {
                        temp_car = mission_cars_available[SNDMAN_Mission_Level][i].car_type;
                        for (j = 0; j < 12; j++) {
                            if (mission_cars_all[j].CAR_NAME == temp_car) {
                                mission_cars[k].CAR_NAME = mission_cars_all[j].CAR_NAME;
                                mission_cars[k].CAR_TEXT = mission_cars_all[j].CAR_TEXT;
                                mission_cars[k].ICON_NAME = mission_cars_all[j].ICON_NAME;
                                mission_cars[k].text_offset = mission_cars_all[j].text_offset;
                                if (mission_cars_available[SNDMAN_Mission_Level][i].available == 1) {
                                    if (l != k) {
                                        mission_cars[k].CAR_NAME = mission_cars[l].CAR_NAME;
                                        mission_cars[k].CAR_TEXT = mission_cars[l].CAR_TEXT;
                                        mission_cars[k].ICON_NAME = mission_cars[l].ICON_NAME;
                                        mission_cars[k].text_offset = mission_cars[l].text_offset;
                                        mission_cars[l].CAR_NAME = mission_cars_all[j].CAR_NAME;
                                        mission_cars[l].CAR_TEXT = mission_cars_all[j].CAR_TEXT;
                                        mission_cars[l].ICON_NAME = mission_cars_all[j].ICON_NAME;
                                        mission_cars[l].text_offset = mission_cars_all[j].text_offset;
                                    }
                                    l++;
                                }
                                k++;
                            }
                        }
                    }
                }

                for (i = k; i < 12; i++) {
                    mission_cars[i].CAR_NAME = 200;
                    mission_cars[i].CAR_TEXT = 200;
                    mission_cars[i].ICON_NAME = 200;
                    mission_cars[i].text_offset = 200;
                }

                k = 0;
                l = 0;

                for (i = 0; i < 20; i++) {
                    if (bonus_cars_available[SNDMAN_Mission_Level][i].available != 2) {
                        temp_car = bonus_cars_available[SNDMAN_Mission_Level][i].car_type;
                        for (j = 0; j < 20; j++) {
                            if (bonus_cars_all[j].CAR_NAME == temp_car) {
                                bonus_cars[k].CAR_NAME = bonus_cars_all[j].CAR_NAME;
                                bonus_cars[k].CAR_TEXT = bonus_cars_all[j].CAR_TEXT;
                                bonus_cars[k].ICON_NAME = bonus_cars_all[j].ICON_NAME;
                                bonus_cars[k].text_offset = bonus_cars_all[j].text_offset;
                                if (bonus_cars_available[SNDMAN_Mission_Level][i].available == 1) {
                                    if (l != k) {
                                        bonus_cars[k].CAR_NAME = bonus_cars[l].CAR_NAME;
                                        bonus_cars[k].CAR_TEXT = bonus_cars[l].CAR_TEXT;
                                        bonus_cars[k].ICON_NAME = bonus_cars[l].ICON_NAME;
                                        bonus_cars[k].text_offset = bonus_cars[l].text_offset;
                                        bonus_cars[l].CAR_NAME = bonus_cars_all[j].CAR_NAME;
                                        bonus_cars[l].CAR_TEXT = bonus_cars_all[j].CAR_TEXT;
                                        bonus_cars[l].ICON_NAME = bonus_cars_all[j].ICON_NAME;
                                        bonus_cars[l].text_offset = bonus_cars_all[j].text_offset;
                                    }
                                    l++;
                                }
                                k++;
                            }
                        }
                    }
                }

                for (i = k; i < 20; i++) {
                    bonus_cars[i].CAR_NAME = 200;
                    bonus_cars[i].CAR_TEXT = 200;
                    bonus_cars[i].ICON_NAME = 200;
                    bonus_cars[i].text_offset = 200;
                }
            }

            // For two players: only cars that can be driven, and not the one that the first player has
            if (TWO_PLAYER) {
                k = 0;
                for (i = 0; i < 12; i++) {
                    if (mission_cars_two_player[i].available == 1) {
                        temp_car = mission_cars_two_player[i].car_type;
                        for (j = 0; j < 12; j++) {
                            if (mission_cars_all[j].CAR_NAME == temp_car) {
                                if (player_count && temp_car == MULTI_player_1_vehicle) {
                                    continue;
                                }

                                number_of_mission_cars++;
                                mission_cars[k].CAR_NAME = mission_cars_all[j].CAR_NAME;
                                mission_cars[k].CAR_TEXT = mission_cars_all[j].CAR_TEXT;
                                mission_cars[k].ICON_NAME = mission_cars_all[j].ICON_NAME;
                                mission_cars[k].text_offset = mission_cars_all[j].text_offset;
                                k++;
                            }
                        }
                    }
                }

                for (i = k; i < 12; i++) {
                    mission_cars[i].CAR_NAME = 200;
                    mission_cars[i].CAR_TEXT = 200;
                    mission_cars[i].ICON_NAME = 200;
                    mission_cars[i].text_offset = 200;
                }

                k = 0;

                for (i = 0; i < 20; i++) {
                    if (bonus_cars_two_player[i].available == 1) {
                        temp_car = bonus_cars_two_player[i].car_type;
                        for (j = 0; j < 21; j++) {    // BUG: bonus_cars_all has only 20
                            if (bonus_cars_all[j].CAR_NAME == temp_car) {
                                if (player_count && temp_car == MULTI_player_1_vehicle) {
                                    continue;
                                }

                                number_of_bonus_cars++;
                                bonus_cars[k].CAR_NAME = bonus_cars_all[j].CAR_NAME;
                                bonus_cars[k].CAR_TEXT = bonus_cars_all[j].CAR_TEXT;
                                bonus_cars[k].ICON_NAME = bonus_cars_all[j].ICON_NAME;
                                bonus_cars[k].text_offset = bonus_cars_all[j].text_offset;
                                k++;
                            }
                        }
                    }
                }

                for (i = k; i < 20; i++) {
                    bonus_cars[i].CAR_NAME = 200;
                    bonus_cars[i].CAR_TEXT = 200;
                    bonus_cars[i].ICON_NAME = 200;
                    bonus_cars[i].text_offset = 200;
                }
            }

            // the cursor, with its own row in each column
            if (number_of_bonus_cars > 0 && number_of_mission_cars > 0) {
                if (((paddata_db & SCE_PADLleft) || move_left) && sox) {
                    sox--;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
                if (((paddata_db & SCE_PADLright) || move_right) && sox != 1) {
                    sox++;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            }
            if (number_of_bonus_cars == 0) {
                sox = 0;
            }
            if (number_of_mission_cars == 0) {
                sox = 1;
            }

            if (sox == 0) {
                if (((paddata_db & SCE_PADLup) || move_up) && soy0) {
                    soy0--;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
                if (((paddata_db & SCE_PADLdown) || move_down) && soy0 != number_of_mission_cars - 1) {
                    soy0++;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            }
            if (sox == 1) {
                if (((paddata_db & SCE_PADLup) || move_up) && soy1) {
                    soy1--;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
                if (((paddata_db & SCE_PADLdown) || move_down) && soy1 != number_of_bonus_cars - 1) {
                    soy1++;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            }

            FRONT_A_DrawRedBarsInBackground();
            FRONT_A_DrawScrollingCity(97, 6, 0);

            if (sox == 0) {
                car_selection = FRONT_A_DrawCarSelectFeatures(sox, soy0, player_count);
            }
            if (sox == 1) {
                car_selection = FRONT_A_DrawCarSelectFeatures(sox, soy1, player_count);
            }
            if (car_selection != old_car_selection) {
                ideal_rot[car_selection] = 0x1000;
                old_car_selection = car_selection;
            }

            // a locked car is drawn black, with a text on how to unlock it, and can't be chosen
            car_col = 1;
            car_flash++;

            switch (TWO_PLAYER) {
            case 0:
                if (sox == 0) {
                    for (j = 0; j < 12; j++) {
                        if (mission_cars_available[SNDMAN_Mission_Level][j].car_type == car_selection) {
                            if (mission_cars_available[SNDMAN_Mission_Level][j].available != 1) {
                                car_col = 0;
                                if (start_transition >= 22) {
                                    pause_text(text_ptrs[TEXT_VEHICLE_LOCKED].ptr, 18, 5760, 1600, 0x802A5B72, CENTRE);
                                    if (car_flash & 0x10) {
                                        FRONT_A_ToUnlockCar(car_selection);
                                    }
                                }
                                if (paddata_db & SCE_PADRdown) {
                                    paddata_db ^= 0x40;
                                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;
                                }

                                if (l3_button) {
                                    l3_button = 0;
                                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;
                                }
                            }
                        }
                    }
                } else {
                    for (j = 0; j < 20; j++) {
                        if (bonus_cars_available[SNDMAN_Mission_Level][j].car_type == car_selection) {
                            if (bonus_cars_available[SNDMAN_Mission_Level][j].available != 1) {
                                car_col = 0;
                                if (start_transition >= 22) {
                                    pause_text(text_ptrs[TEXT_VEHICLE_LOCKED].ptr, 18, 5760, 1600, 0x802A5B72, CENTRE);
                                    if (car_flash & 0x10) {
                                        FRONT_A_ToUnlockCar(car_selection);
                                    }
                                }
                                if (paddata_db & SCE_PADRdown) {
                                    paddata_db ^= 0x40;
                                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;
                                }

                                if (l3_button) {
                                    l3_button = 0;
                                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_error = 1;
                                }
                            }
                        }
                    }
                }
            }

            // the car in 3D, above what was drawn so far
            if (start_transition > 25) {
                NuRndrEndScene();
                NuRndrBeginScene(-1);
                FRONTEND_Draw3DCars(car_selection, car_col);
            }

            FRONT_A_DrawBorders();
            FRONT_A_DrawButtons();

            if (TWO_PLAYER) {
                if (player_count == 0) {
                    SS_NuRndrRectUV2di_480(3152, 320, uvs_5[PLAYER_1_CAR_SELECT_BIG].width * 16,
                            uvs_5[PLAYER_1_CAR_SELECT_BIG].height * 16, uvs_5[PLAYER_1_CAR_SELECT_BIG].x1,
                            uvs_5[PLAYER_1_CAR_SELECT_BIG].y1, uvs_5[PLAYER_1_CAR_SELECT_BIG].x2,
                            uvs_5[PLAYER_1_CAR_SELECT_BIG].y2, 0x80808080, materials[CAR_NAMES]);
                }

                if (player_count == 1) {
                    if (language == 0) {
                        lang_offset = 0;
                    } else if (language == 1) {
                        lang_offset = 0;
                    } else if (language == 2) {
                        lang_offset = -27;
                    }
                    SS_NuRndrRectUV2di_480((lang_offset + 175) * 16, 320, uvs_5[PLAYER_2_CAR_SELECT_BIG].width * 16,
                            uvs_5[PLAYER_2_CAR_SELECT_BIG].height * 16, uvs_5[PLAYER_2_CAR_SELECT_BIG].x1,
                            uvs_5[PLAYER_2_CAR_SELECT_BIG].y1, uvs_5[PLAYER_2_CAR_SELECT_BIG].x2,
                            uvs_5[PLAYER_2_CAR_SELECT_BIG].y2, 0x80808080, materials[CAR_NAMES]);
                }
            } else {
                SS_NuRndrRectUV2di_480(3152, 320, uvs_4[CHOOSE_VEHICLE_BIG].width * 16,
                        uvs_4[CHOOSE_VEHICLE_BIG].height * 16, uvs_4[CHOOSE_VEHICLE_BIG].x1,
                        uvs_4[CHOOSE_VEHICLE_BIG].y1, uvs_4[CHOOSE_VEHICLE_BIG].x2, uvs_4[CHOOSE_VEHICLE_BIG].y2,
                        0x80808080, materials[ALL_TEXT]);
            }

            // one more player has chosen: start the mission, or let the second player choose
            if (((paddata_db & SCE_PADRdown) || l3_button) && start_transition > 25
                    && (player_count == 0 || car_selection != MULTI_player_1_vehicle)) {
                l3_button = 0;
                start_transition = 0;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                FRONTEND_car_menu_option = car_selection;
                if (player_count == 0) {
                    MULTI_player_1_vehicle = car_selection;
                }
                if (player_count == 1) {
                    MULTI_player_2_vehicle = car_selection;
                }

                player_count++;
                if (player_count == number_of_players) {
                    if (player_count >= 2) {
                        // nothing under this test in the release
                    } else {
                        MULTI_player_2_vehicle = -1;
                    }
                    SS_game_state = FE_BRIEF_PAUSE_BEFORE_LOAD;
                    start_transition = 0;
                    demo_mode = 0;
                    SS_standard_delay = 4;
                } else {
                    SS_game_state = FE_CAR_MENU;
                    soy0 = 0;
                    soy1 = -1;
                }
            }

            // back: to the menu of the missions, or to the first player's choice; there the first pad does it, too, if
            // the second is missing
            if (((TWO_PLAYER && player_count && !pad1->valid && (pad0->paddata_db & SCE_PADRup))
                    || (paddata_db & SCE_PADRup)) && start_transition > 25) {
                if (TWO_PLAYER) {
                    if (player_count) {
                        player_count--;
                        soy0 = 0;
                        soy1 = 0;
                    } else {
                        SS_game_state = FE_TWO_PLAYER;
                        main_option = 2;
                    }
                } else if (current_level >= MISSION_B1_EASY) {
                    SS_game_state = FE_SCENARIO_B;
                    main_option = 1;
                } else {
                    SS_game_state = FE_SCENARIO_A;
                    main_option = 0;
                }

                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cancel = 1;
                player_count = 0;
                start_transition = 0;
            }

            // nothing uses the result
            for (i = 0; i < NUMBER_OF_CAR_TEMPLATES; i++) {
                if (FRONTEND_car_menu_option == i) {
                    temp = 192;
                } else {
                    temp = 32;
                }
            }

            first_go = 0;
            break;
        }
    case FE_BRIEF_PAUSE_BEFORE_LOAD:
        l3_button = 0;
        if (start_transition > 25) {
            SNDMAN_ClearSound();
            SS_game_state = LOAD_INGAME;
            if (demo_mode == 0) {
                REPLAY_Prepare_For_New_Recording();
            }
            LOAD_MissionIntro();
        }
        break;
    }

    if (start_transition <= 25) {
        FRONT_A_Transition();
    }
}

// how far away each car is drawn, in lengths of the car, so that all of them fill the same space
float deb_scale[40] = {
    1.0f, 1.0f, 3.0f, 2.3f, 2.1f, 2.1f, 2.1f, 2.2f, 1.8f, 2.5f, 3.0f, 2.1f, 2.1f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f,
    2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.2f, 2.0f, 2.0f, 2.0f, 2.2f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f,
    2.0f, 2.0f, 2.0f, 2.0f
};

float deb_height = -0.15f;

/*
================
FRONTEND_Draw3DCars

Draws a car of the car menu, which turns a little further with every frame. i is the number of its template.
With car_col 0 it is black, for a car that is locked. The first player's car stands on the right, the second
player's on the left.
================
*/
void FRONTEND_Draw3DCars(short i, int car_col)
{
    NUVEC temp_pos = { 0.0f };
    NUVEC temp_rot = { 0.0f };

    camera_2.pos.x = 0.0f;
    camera_2.pos.y = 0.0f;
    camera_2.pos.z = 0.0f;

    if (player_count == 0) {
        camera_2.rot.x = 2400.0f;
        camera_2.rot.y = -950.0f;
        camera_2.rot.z = 0.0f;
    } else if (player_count == 1) {
        camera_2.rot.x = 2400.0f;
        camera_2.rot.y = 1725.0f;
        camera_2.rot.z = 0.0f;
    }

    CAR_Init_A_Vehicle_Structure(&vehicle[i], i, &temp_pos, &temp_rot, 0.0f);

    SS_SetWorldCamera(&camera_2);

    camera_2.pos.x = 0.0f;
    camera_2.pos.y = 0.0f;
    camera_2.pos.z = 0.0f;
    camera_2.rot.x = 0.0f;
    camera_2.rot.y = 0.0f;
    camera_2.rot.z = 0.0f;

    ideal_rot[i] -= 100.0f;

    temp_rot.y = ideal_rot[i];

    CAR_Init_A_Vehicle_Structure(&vehicle[i], i, &temp_pos, &temp_rot, 0.0f);

    vehicle[i].environment_mapping = 1;
    vehicle[i].shadow = 0;
    vehicle[i].high_poly = 1;
    vehicle[i].separate_wheels = 1;

    vehicle[i].pos.y = (vehicle[i].ctemplate->bounding_box[1].z - vehicle[i].ctemplate->bounding_box[4].z)
            * deb_scale[i] * deb_height;
    vehicle[i].pos.y -= (vehicle[i].ctemplate->bounding_box[1].y - vehicle[i].ctemplate->bounding_box[4].y) * 0.5f;
    vehicle[i].pos.z = (vehicle[i].ctemplate->bounding_box[1].z - vehicle[i].ctemplate->bounding_box[4].z)
            * deb_scale[i];

    if (car_col) {
        vehicle[i].red_light = 128;
        vehicle[i].gre_light = 128;
        vehicle[i].blu_light = 128;
    } else {
        vehicle[i].red_light = 0;
        vehicle[i].gre_light = 0;
        vehicle[i].blu_light = 0;
        vehicle[i].environment_mapping = 0;
    }
    CAR_Draw_Car(&vehicle[i], &DebugLightDirection);
}
