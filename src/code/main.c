// main.c -- the start of the program and its loop: the state of the game (SS_game_state) decides in every
// frame whether the menus, the loading screen or the game run

#include "common.h"

short pad_boot_clock = 180;
int pad_not_plugged_in = 0;
int pad2_not_plugged_in = 0;
int si_nodraw = 0;
int small_motor = 0;
int big_motor = 0;
short big_motor_countdown = 0;
int small_motor2 = 0;
int big_motor2 = 0;
short big_motor_countdown2 = 0;
// nothing uses these
FOG_Struct FOG_Rgb[3] = {
    { 0x305090B0, 200.0f, 4000.0f },
    { 0x4080B0FF, 500.0f, 4000.0f },
    { 0x30404050, 300.0f, 4000.0f }
};
int SS_clock = 0;
float SS_float_clock = 0.0f;
short Ready_to_reload = 0;
int loading_X = 220;
int loading_Y = 110;
int off_X = 1;
int off_Y = 1;
// nothing uses this
NUSOUND_FILENAME_INFO sfx_fileinfo[] = {
    { "AUDIO\\GEN\\SFX\\SYS\\SYS000ED.VAG", 32000, 1, 4096 },
    { "", 0, 1, -1 }
};
int SS_standard_delay;
int SS_game_state;
int SS_debug_x;
int SS_debug_y;
NUMTL *materials[NUMBER_OF_USED_MATERIALS];
NUMTL *materials2[NUMBER_OF_MATERIAL2_PERM];
int SS_game_level;
// 0 the player drives, 1 a demo, 2 the saved replay from the options; 3 a button has ended it, 4 it has ended by itself
int demo_mode;
NUMTL *ScenarioA_Load;
NUMTL *ScenarioB_Load;
NUMTL *legal_screen;
NUDATHDR *GameDatFile;
int boot_temp;
int g1;    // frames until the menus are loaded after a mission
int oldStack;

/*
================
main

Starts the machine, nu2 and all parts of the game, loads what stays in memory, and then runs one frame after
the other. It never returns.
================
*/
int main(void)
{
    int VSyncLace;
    int lp;
    int show_TRUE_3D;
    int dat_size;

    show_TRUE_3D = 0;

    // the machine and nu2
    NuFileInit(3);

    NuPs2Init();
    NuPs2InitIOP();

    NuPs2InitVideo(640, 224, 0, 48, 2);

    NuPs2VideoSetPos(48, 0);
    NuPs2InitVU();
    NuTrigInit();
    NuVpInit();
    NuTexInit();
    NuMtlInit();
    NuGobjInit();

    NuRndrInitEx(0xE1000);

    NuLightInit();
    NuLightMatInit();

    pad0 = NuPs2OpenPad(0, 0);
    pad1 = NuPs2OpenPad(1, 0);

    GameDatFile = NuDatOpen("GAME.DAT", NULL, &dat_size);
    NuDatSet(GameDatFile);

    for (lp = 0; lp < NUMBER_OF_USED_MATERIALS; lp++) {
        materials[lp] = NULL;
    }

    // the pictures and sounds that stay
    LOAD_Init();

    language = 0;

    LOAD_LoadingGFX();

    THREAD_Init();

    NuRndrBeginScene(-1);
    NuRndrClear(0x100, 0, 1.0f);
    NuRndrEndScene();
    NuRndrSwapScreen(-1);
    NuRndrBeginScene(-1);
    NuRndrClear(0x100, 0, 1.0f);
    NuRndrEndScene();
    NuRndrSwapScreen(-1);

    // the legal text
    for (boot_temp = 0; boot_temp < 10; boot_temp++) {
        NuRndrBeginScene(-1);

        SS_NuRndrRect2di(64 * 16, 7 * 16, 512 * 16, 234 * 16, 0x80808080, legal_screen);

        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    }
    NuTexDestroy(legal_screen->tid);
    NuMtlDestroy(legal_screen);

    NuPs2EnableAutoScreenSwap();
    SNDMAN_Init();
    LOAD_DrawDotsForStartOfGame(0);

    NuSoundSetGlobalDat("AUDIO\\MAIN_SND.DAT");
    NuSoundInitEx(snd_menu, 511);

    NuRandSeed(54);
    SSRandSeed(54);

    FONT_load_language_file();

    SS_game_state = FIRST_LOAD_FRONT_END;

    PARTICLE_Init();
    LOAD_Load_Permanent_Structures();
    BLUR_BlurInit();
    SHADOW_Init();
    YAKUZA_init();
    LOAD_DrawDotsForStartOfGame(4);
    SCRIPT_init();
    EDITOR_init();
    PEDEST_init();
    VEH_init();
    HAZE_Init();
    OVERLAYS_Init();
    LENS_Init();
    LOAD_DrawDotsForStartOfGame(5);
    ENVIRO_Init();
    TYRES_Init_Skid_Tracks();
    SAVEGAME_Init();

    NuRndrSwapStreamBuffers();
    demo_mode = 0;

    // one round is one frame
    for (;;) {
        if (paused == 0) {
            SS_clock++;
            SS_float_clock += 1.0f / 60.0f;
        }

        SNDMAN_Update();
        NuSoundUpdate();
        SNDMAN_ResetFireAndForget();

        if (paused == 0) {
            if (SS_game_state < INGAME_START) {
                NuMtlAnimate(-0.016f, 1);
            } else {
                NuMtlAnimate(0.001f, 1);
            }
        }

        // the pads: which are missing, and how long their motors still run
        NuPs2ReadPad(pad0);
        NuPs2ReadPad(pad1);

        pad_boot_clock = pad_boot_clock > 0 ? pad_boot_clock - 1 : 0;

        if (!pad0->valid && pad_boot_clock == 0) {
            pad_not_plugged_in = 1;
        } else {
            pad_not_plugged_in = 0;
        }
        if (!pad1->valid && pad_boot_clock == 0) {
            pad2_not_plugged_in = 1;
        } else {
            pad2_not_plugged_in = 0;
        }

        if (moveallowed == 0 || no_player_control || SS_game_state != INGAME_NORMAL) {
            small_motor = 0;
            big_motor = 0;
            big_motor_countdown = 0;
            small_motor2 = 0;
            big_motor2 = 0;
            big_motor_countdown2 = 0;
        }

        if (SS_game_state == INGAME_NORMAL) {
            if (small_motor) {
                small_motor--;
            }
            if (big_motor > 0) {
                big_motor_countdown--;
            }

            if (big_motor_countdown == 0) {
                big_motor = 0;
            }

            if (pad_vibration_damping < 0.66f) {
                small_motor = 0;
            }
            if (game_status != GAMESTATUS_RUNNING) {
                small_motor = 0;
                big_motor = 0;
            }

            if (TWO_PLAYER) {
                if (small_motor2) {
                    small_motor2--;
                }
                if (big_motor2 > 0) {
                    big_motor_countdown2--;
                }

                if (big_motor_countdown2 == 0) {
                    big_motor2 = 0;
                }

                if (pad_vibration_damping < 0.66f) {
                    small_motor2 = 0;
                }
                if (game_status != GAMESTATUS_RUNNING) {
                    small_motor2 = 0;
                    big_motor2 = 0;
                }
            }
        }

        NuPs2PadSetMotors(pad0, small_motor, big_motor);
        NuPs2PadSetMotors(pad1, small_motor2, big_motor2);

        // any button ends a demo (demo_mode 1) and a replay from the options menu (2); the game itself doesn't see it
        if (SS_game_state == INGAME_REPLAY && demo_mode > 0) {
            if (pad0->paddata_db && (demo_mode == 1 || demo_mode == 2)) {
                demo_mode = 3;
                INGAME_exit_level();
            }
            pad0->paddata = 0;
            pad0->paddata_db = 0;
            pad0->r_algpad_d = 0;
            pad0->r_algpad_l = 0;
            pad0->l_algpad_d = 0;
            pad0->l_alg_x = 0;
        }

        // the 3D mode, which shows the two eyes in turn: L2 swaps them, up and down change their distance and left and
        // right their angle, and the screen shows both numbers for 60 frames after a swap
        if (SS_game_state == INGAME_NORMAL) {
            if (show_TRUE_3D) {
                show_TRUE_3D--;
            }
            if (TRUE_3D) {
                if (pad0->paddata_db & SCE_PADL2) {
                    Frame_Count++;
                    show_TRUE_3D = 60;
                }
                if (pad0->paddata & SCE_PADLup) {
                    translator += 0.02f;
                }
                if (pad0->paddata & SCE_PADLdown) {
                    translator -= 0.02f;
                }
                if (pad0->paddata & SCE_PADLleft) {
                    rotator += 5.0f;
                }
                if (pad0->paddata & SCE_PADLright) {
                    rotator -= 5.0f;
                }
            }
        }

        if (SS_game_state >= INGAME_NORMAL) {
            // these change nothing, but the original loads and stores each value
            pad0->paddata = pad0->paddata;
            pad0->paddata_db = pad0->paddata_db;
            pad1->paddata = pad1->paddata;
            pad1->paddata_db = pad1->paddata_db;
        }

        CONTROL_ReadAllPSPads();
        if (SS_game_state == INGAME_NORMAL) {
            REPLAY_record();
        }
        if (SS_game_state == INGAME_REPLAY) {
            REPLAY_playback();
        }

        // draw, unless this frame is left out to catch up
        if (nodraw == 0) {
            NuRndrBeginScene(-1);
        }

        if (nodraw == 0 && SS_game_state != RETURN_FRONTEND && SS_game_state != WAIT_FRONTEND) {
            NuRndrClear(0x300, 0, 1.0f);
        }

        if (nodraw == 0) {
            FONT_init_stored_letters();
        }

        if (nodraw == 0 && show_TRUE_3D) {
            NuFntScale(32, 32);
            NuFntMoveAbs(30 * 16, 100 * 16);
            NuFntPrint("3D MODE\n");
            NuFntPrint("Translator = %f\n", translator);
            NuFntPrint("Rotator = %f\n", rotator);
        }

        // the menus, the game, and what is loaded between them
        if (SS_game_state == FIRST_LOAD_FRONT_END) {
            LOAD_Load_Frontend_Specific();
            SS_game_state = FE_START;
            NuPs2DisableAutoScreenSwap();
        }
        if (SS_game_state >= FE_START && SS_game_state < LOAD_INGAME) {
            FRONTEND_FrontEnd();
        }
        if (SS_game_state == LOAD_THREAD_LOAD && THREAD_ThreadStruct.Load_Main_Game == 3) {
            // nothing under this test in the release
        }

        if (SS_game_state == LOAD_INGAME) {
            SS_game_state = LOAD_THREAD_LOAD;

            SS_standard_delay = 50;
        }

        if (SS_game_state == PAUSE_MENU || (SS_game_state >= INGAME_START && SS_game_state < RELOAD_FRONTEND)) {
            THREAD_ThreadStruct.Re_Load = 3;

            INGAME_InGame();
            if (SS_game_state >= INGAME_NORMAL && THREAD_ThreadStruct.Load_Always_Load != 1) {
                THREAD_ThreadStruct.Load_Always_Load = 1;
            }
        }

        // back to the menu that the mission was chosen in. Levels 0 to 9 and 20 to 29 belong to the first story
        if (SS_game_state == RETURN_FRONTEND) {
            player_count = 0;
            if (g1 >= 2) {
                NuRndrClear(0x100, 0, 1.0f);
            }
            if (SNDMAN_Mission_Level < 10 || (SNDMAN_Mission_Level >= 20 && SNDMAN_Mission_Level < 30)) {
                SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioA_Load);
            } else {
                SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioB_Load);
            }
            g1--;
            if (g1 == 0) {
                NuRndrEndScene();
                NuRndrSwapScreen(-1);
                NuPs2EnableAutoScreenSwap();
                LOAD_Release_Ingame_Specific();
                LOAD_Load_Frontend_Specific();
                Wreckless_Sound.Music.Fire_And_Forget.play_music_menu = 1;
                if (TWO_PLAYER) {
                    SS_game_state = FE_TWO_PLAYER;
                } else if (current_level >= MISSION_B1_EASY) {
                    SS_game_state = FE_SCENARIO_B;
                    main_option = 1;
                } else {
                    SS_game_state = FE_SCENARIO_A;
                    main_option = 0;
                }
                NuRndrBeginScene(-1);
            }
        }
        // back to the first menu
        if (SS_game_state == WAIT_FRONTEND) {
            if (g1 >= 2) {
                NuRndrClear(0x100, 0, 1.0f);
            }
            player_count = 0;
            if (SNDMAN_Mission_Level < 10 || (SNDMAN_Mission_Level >= 20 && SNDMAN_Mission_Level < 30)) {
                SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioA_Load);
            } else {
                SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioB_Load);
            }
            g1--;
            if (g1 == 0) {
                SS_game_state = RELOAD_FRONTEND;
            }
        }
        if (SS_game_state == RELOAD_FRONTEND) {
            NuRndrEndScene();
            NuRndrSwapScreen(-1);
            NuPs2EnableAutoScreenSwap();
            LOAD_Release_Ingame_Specific();
            LOAD_Load_Frontend_Specific();
            Wreckless_Sound.Music.Fire_And_Forget.play_music_menu = 1;

            SS_game_state = FE_LEGAL_AND_START;
            Ready_to_reload = 0;
            NuRndrBeginScene(-1);
        }
        if (SS_game_state == LOAD_THREAD_LOAD) {
            FRONT_A_DrawLoadingScreen();

            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                FONT_render_stored_letters();
                NuRndrEndScene();
                NuRndrSwapScreen(-1);
                NuPs2EnableAutoScreenSwap();
                LOAD_Release_Frontend_Specific();
                LOAD_Load_Ingame_Specific();

                SS_game_state = INGAME_START;
                NuPs2DisableAutoScreenSwap();
            }
        }

        if (nodraw == 0) {
            FONT_render_stored_letters();
        }
        // the message about a missing pad, in a box
        if (SS_game_state < FE_BRIEF_PAUSE_BEFORE_LOAD || (SS_game_state >= INGAME_PAUSE_BEFORE_INIT
                && SS_game_state < INGAME_EDITOR)) {
            if (pad_not_plugged_in || (player_count >= 2 && pad2_not_plugged_in)
                    || (player_count > 0 && pad2_not_plugged_in && SS_game_state < INGAME_PAUSE_BEFORE_INIT)) {
                if (nodraw == 0) {
                    FONT_init_stored_letters();
                }
                pad_colour = pad_colour + 4 < 129 ? pad_colour + 4 : 0;
                if (SS_game_state < INGAME_PAUSE_BEFORE_INIT) {
                    SS_NuRndrRect2di_480(0, 0, 10240, 4096, 0x40000000, materials[MAT_WHITE_SQUARE]);
                }

                SS_NuRndrRectUV2di_480(640, 3088, 512, 256, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, mat_pad_left);
                SS_NuRndrRectUV2di_480(8464, 3088, 512, 256, 1.0f, 0.0f, 0.0f, 1.0f, 0x80808080, mat_pad_left);
                SS_NuRndrRect2di_480(640, 2848, 512, 256, 0x80808080, mat_pad_corner);
                SS_NuRndrRectUV2di_480(640, 3264, 512, 256, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080, mat_pad_corner);
                SS_NuRndrRect2di_480(8464, 2848, 512, 256, 0x80808080, mat_pad_corner_right);
                SS_NuRndrRectUV2di_480(8464, 3264, 512, 256, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080, mat_pad_corner_right);
                SS_NuRndrRect2di_480(960, 2848, 7680, 256, 0x80808080, mat_pad_middle);
                SS_NuRndrRectUV2di_480(960, 3264, 7680, 256, 0.0f, 1.0f, 1.0f, 0.0f, 0x80808080, mat_pad_middle);
                SS_NuRndrRect2di_480(704, 3008, 8192, 272, 0, NULL);

                if (language == 0) {
                    if (pad_not_plugged_in) {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD_UNPLUGGED].ptr, 15, 4800, 2784,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 494, 11);
                    } else {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD2_UNPLUGGED].ptr, 15, 4800, 2784,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 504, 11);
                    }
                }

                if (language == 1) {
                    if (pad_not_plugged_in) {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD_UNPLUGGED].ptr, 15, 4800, 2784,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 494, 11);
                    } else {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD2_UNPLUGGED].ptr, 15, 4800, 2784,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 494, 11);
                    }
                }
                if (language == 2) {
                    if (pad_not_plugged_in) {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD_UNPLUGGED].ptr, 15, 4800, 2720,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 494, 11);
                    } else {
                        FONT_WriteQuestion(text_ptrs[TEXT_PAD2_UNPLUGGED].ptr, 15, 4800, 2720,
                                COLOUR32(pad_colour, pad_colour, pad_colour, 0x80), CENTRE, 494, 11);
                    }
                }
                if (nodraw == 0) {
                    FONT_render_stored_letters();
                }
            }
        }

        // Adrenaline: R1 starts it, and for 300 frames (framecompensation 2) every frame lasts for two pictures of the
        // screen, which is slow motion. Without it (1), a frame that took too long is followed by one that isn't drawn,
        // and force_rate does the same to the next few, so that the game keeps its speed
        if (framecompensation) {
            if (framecompensation == 1) {
                if (paused == 0 && pad0->r1_alg && adren_num && editor_enabled == 0 && player_count < 2
                        && camera_clock >= 150 && game_status == GAMESTATUS_RUNNING) {
                    Wreckless_Sound.Menu.Manual_Upkeep.play_heart_beat = 1;
                    adren_boost = 300;
                    if (cheats[CHEAT_UNLIMITED_ADRENALIN_BOOST].activated != 1) {
                        adren_num--;
                    }
                    framecompensation = 2;
                    force_rate = -1;
                }
            } else {
                if (paused == 0) {
                    adren_boost--;
                }
                if (adren_boost == 0) {
                    Wreckless_Sound.Menu.Manual_Upkeep.play_heart_beat = 0;
                    framecompensation = 1;
                    force_rate = 0;
                }
            }
            frames_done++;
            if (nodraw) {
                nodraw = 0;
            } else {
                if (force_rate && paused == 0) {
                    while (Frame_Count == last_frame) {
                        // Frame_Count goes on in an interrupt
                    }
                }
                if (Frame_Count != last_frame) {
                    if (framecompensation != 2) {
                        nodraw = 1;
                        if (force_rate == 0) {
                            force_rate = 3;
                        }
                    }
                }
                if (force_rate > 0) {
                    force_rate--;
                }
            }
            frames_used++;
        } else {
            nodraw = 0;
        }

        last_frame = Frame_Count + 1;

        if (nodraw == 0) {
            NuRndrEndScene();
        }

        if (nodraw == 0) {
            VSyncLace = NuRndrSwapScreen(-1);

            // in slow motion the picture is kept for the blur of the next one
            if (framecompensation == 2 && paused == 0) {
                NuRndrBeginScene(materials[MAT_ADREN]->tid);
                NuRndrClear(0x100, 0, 1.0f);

                NuRndrRectUV2di(0, 0, 640 * 16, 256 * 16, 0.0f, 0.0f, 0.625f, 0.99f, 0x768C8C8C,
                        materials[MAT_ENV_SCREEN]);

                NuRndrEndScene();
            }
        }
    }
}
