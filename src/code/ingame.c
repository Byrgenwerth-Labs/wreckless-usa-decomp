// ingame.c -- the game while a mission runs: the main function for each frame, the pause menu, and the reset
// at the start of a mission

#include "common.h"

enum {
    DEBUGMENUTYPE_TOGGLE = 0,
    DEBUGMENUTYPE_VALUE = 1
};

// places of mission A1 with much to draw: the middle, how far they reach to each side, the limit for the polygons of
// the terrain there (tphHOW), and whether the high buildings are left out (NO_DISTANCE)
FRAME_FIX_TYPE frame_fix[2] = {
    { { -2741.0f, 0.0f, 198.0f }, 150.0f, 10000, 1 },
    { { -1561.0f, 0.0f, -67.0f }, 50.0f, 5000, 0 }
};
int NO_DISTANCE = 0;
int no_player_control = 0;
int no_player_movement = 0;
// how the picture before is laid over the new one in slow motion: the place and size, the colour and the material
int gx0 = 0;
int gy0 = 0;
int gx1 = 640;
int gy1 = 222;
int gr = 0x80;
int gg = 0x80;
int gb = 0x80;
int ga = 0x54;
int gmat = MAT_ADREN;
short current_cam_view = 0;
short replay_cam_time = 0;
// the views of the replay: camera, filter and time in frames
REPLAY_MODES replay_modes[9] = {
    { REPLAY_INGAME_CAMERA, NO_FILTER, 300 },
    { REPLAY_INGAME_CAMERA, FISH_EYE, 300 },
    { REPLAY_BONNET_CAM, NO_FILTER, 300 },
    { REPLAY_BONNET_CAM, FISH_EYE, 300 },
    { REPLAY_HELI_CAM, NIGHT_VISION, 300 },
    { REPLAY_FRONT_WHEEL_CAM_RIGHT, NO_FILTER, 300 },
    { REPLAY_FRONT_WHEEL_CAM_LEFT, NO_FILTER, 300 },
    { REPLAY_TRACKING_CAR_ON_SPLINE_CAM, NO_FILTER, 600 },
    { REPLAY_STATIONARY_CAM_FOV_CHANGE, TV_SCROLL, 600 }
};
// the order in which the replay goes through replay_modes
u_char replay_camera_playing_order[24] = { 7, 2, 4, 7, 0, 5, 7, 2, 8, 7, 0, 1, 7, 2, 4, 7, 0, 6, 7, 2, 8, 7, 0, 3 };
float dfov = 0.92f;
float stored_fov = 0.5f;
float gu = 0.6265f;
float gv = 0.88f;
int frames_done = 0;
int frames_used = 0;
int last_frame = 0;
int nodraw = 0;
int framecompensation = 0;
int adren_boost = 0;
int moveallowed = 1;
int paused = 0;
int pausedby = 0;
int pause_stage = 0;
int pause_timer = 0;
int pause_clock = 0;
int force_rate = 0;
int replay_camera_view = 1;
short last_car_hit = 9000;
float DebugLightSourceAngle = 0x2000;
NUVEC DebugLightDirection = { -10.0f, 10.0f, -10.0f };
float DebugLightSourceHeight = 10.0f;
int switch_option = 0;
debug_menu_struct debug_menu[] = {
    { "World:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_WORLD },
    { "Collidables:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_COLLIDE },
    { "Main Car:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_MAINCAR },
    { "Vehicles:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_VEHICLES },
    { "Yakuza:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_YAKUZA },
    { "Pedestrians:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_PEDESTRIANS },
    { "Effects:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_EFFECTS },
    { "Haze Flares:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_HAZEFLARES },
    { "Blur:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_BLUR },
    { "Debug Menu:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_DEBUG_MENU },
    { "Cameras:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_CAMERAS },
    { "Particles:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_PARTICLES },
    { "Get Screen:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_GET_SCREEN_TEXTURE },
    { "Car Colls:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_CAR_COLLISIONS },
    { "Skids:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_SKIDS },
    { "Overlays:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_OVERLAYS },
    { "Profile Calls:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_PROFILE_CALLS },
    { "Render Admin:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_RENDER_ADMIN },
    { "ALL,as a test:", DEBUGMENUTYPE_TOGGLE, 1, 0, 1, DM_ALL },
    { "Number Test:", DEBUGMENUTYPE_VALUE, 7, 0, 15, DM_NUM },
    { "Debug Scene Load:", DEBUGMENUTYPE_TOGGLE, 0, 0, 1, DM_DEBUG_LOAD_SCENE }
};
int stop_main_car;
int frame_rate_in_trouble;
int frame_rate_really_in_trouble;
int able_to_pause;
float GLOBAL_GRAVITY;
short new_camera_view;
u_char move_up2;
u_char move_down2;
u_char move_left2;
u_char move_right2;
u_char l3_button2;
u_char old_x_analog_left2;
u_char old_x_analog_right2;
u_char old_y_analog_up2;
u_char old_y_analog_down2;
u_char old_l3_button2;
short ingame_offset;
int pad_colour;
short arrow_group;
int disallow_pad;
int game_exit_counter;
int cpu;
int vu1;
short pause_musvol;
short pause_sfxvol;
short pause_counter;
int level_exit;
int level_exit_counter;
short camera_clock;
int filter_type;
int pause_menu_option;
short norms_lets_goto_replay_mode;
float world_base_y;

/*
================
INGAME_exit_level

Leaves the mission: stops the sounds, goes back to the menus, and puts back the cheats
================
*/
void INGAME_exit_level(void)
{
    SNDMAN_ClearSound();

    SS_game_state = WAIT_FRONTEND;
    g1 = 4;
    frames_used = 0;
    frames_done = 0;
    nodraw = 0;
    framecompensation = 0;
    demo_mode = 0;
    demo_clock = 0;
    restore_cheats();
}

// the texts of the pause menu, with their colours: two groups of red, green and blue, the second for the chosen line.
// The code takes the rows by number: 1 to 5 are the lines of the menu; in a replay 13 stands for the first of them, and
// 14 is a sixth; 8 is the question with its answers 9 and 10, 11 and 12 are the volumes, and 15 is for stage 100
_pause_menu_struct pause_menu[] = {
    { TEXT_PM_PAUSED, { 0xC0, 0xC0, 0x20, 0xC0, 0xC0, 0x20 } },
    { TEXT_PM_CONTINUE, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_RESTARTLEVEL, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_ENDLEVEL, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_SFXVOL, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_MUSVOL, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_REPLAY, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_DEBUG1, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_AREYOUSURE, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_YES, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_NO, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_NUM1, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_NUM2, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_CONTINUEREPLAY, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_RESTARTREPLAY, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } },
    { TEXT_PM_QUITTOTITLE, { 0x80, 0x80, 0x80, 0x72, 0x5B, 0x2A } }
};

/*
================
pause_text

Writes a text with a black edge around the letters. The parameters are those of FONT_WriteStringFlash.
================
*/
void pause_text(char *txt, int scl, int px, int py, int col, int just)
{
    FONT_WriteStringFlash(txt, scl, px - 16, py, COLOUR32(0, 0, 0, col >> 24), just);
    FONT_WriteStringFlash(txt, scl, px + 16, py, COLOUR32(0, 0, 0, col >> 24), just);
    FONT_WriteStringFlash(txt, scl, px, py - 16, COLOUR32(0, 0, 0, col >> 24), just);
    FONT_WriteStringFlash(txt, scl, px, py + 16, COLOUR32(0, 0, 0, col >> 24), just);
    FONT_WriteStringFlash(txt, scl, px, py, col, just);
}

/*
================
pause_numtext

Writes a number with commas behind the millions and the thousands, with a black edge. A negative number stands
for -(number + 1) followed by "of" and a second number, which is in just above its lowest three bits.
================
*/
void pause_numtext(int number, int scl, int px, int py, int col, int just)
{
    int string_position;
    int string_position2;
    int numchk;
    int num2;
    char temp_string[64];
    char temp_string2[64];

    string_position = 0;
    numchk = 10000000;
    num2 = -1;

    if (number < 0) {
        number = -(number + 1);
        num2 = just >> 3;
        just &= 7;
    }

    while (numchk >= 2) {
        if (number >= numchk || string_position) {
            temp_string[string_position] = number / numchk + '0';
            number %= numchk;
            string_position++;
            if (numchk == 1000 || numchk == 1000000) {
                temp_string[string_position] = ',';
                string_position++;
            }
        }
        numchk /= 10;
    }
    temp_string[string_position++] = number + '0';
    temp_string[string_position] = '\0';
    if (num2 != -1) {
        numchk = 10000000;
        string_position2 = 0;
        while (numchk >= 2) {
            if (num2 >= numchk || string_position2) {
                temp_string2[string_position2] = num2 / numchk + '0';
                num2 %= numchk;
                string_position2++;
                if (numchk == 1000 || numchk == 1000000) {
                    temp_string2[string_position2] = ',';
                    string_position2++;
                }
            }
            numchk /= 10;
        }
        temp_string2[string_position2++] = num2 + '0';
        temp_string2[string_position2] = '\0';

        strcat(temp_string, " ");
        strcat(temp_string, text_ptrs[TEXT_OF].ptr);
        strcat(temp_string, " ");
        strcat(temp_string, temp_string2);
    }

    pause_text(temp_string, scl, px, py, col, just);
}

int pmb1 = 0;
int pmb2 = 0;
int pmb3 = 0;
int pmb4 = 0;
int pmbs = 0;
int pmba1 = -128;
int pmba2 = 128;

/*
================
pause_caps

Turns the small letters of a text into capital ones. Letters with accents stay.
================
*/
void pause_caps(char *ptr)
{
    while (*ptr) {
        if (*ptr >= 'a' && *ptr <= 'z') {
            *ptr -= 32;
        }
        ptr++;
    }
}

/*
================
Pause_menu_box

Draws the black frame, with round corners, of the pause menu and of the page with the results. hl is the height
of the line across and vl1 the place of the line down, which goes from there to the bottom or, if vls is 0, to
the top. alpha is the opacity.
================
*/
void Pause_menu_box(int hl, int vl1, int vls, int alpha)
{
    SS_NuRndrRect2di(22 * 16, hl * 16, 558 * 16, 2 * 16, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);

    if (vls) {
        SS_NuRndrRect2di(vl1 * 16, hl * 16, 4 * 16, (256 - hl) * 16, COLOUR32(0, 0, 0, alpha),
                materials[MAT_WHITE_SQUARE]);
    } else {
        SS_NuRndrRect2di(vl1 * 16, 18 * 16, 4 * 16, (hl - 18) * 16, COLOUR32(0, 0, 0, alpha),
                materials[MAT_WHITE_SQUARE]);
    }

    SS_NuRndrRect2di(580 * 16, 0, 60 * 16, 256 * 16, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(0, 0, 22 * 16, 256 * 16, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(0, 0, 640 * 16, 18 * 16, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(0, 212 * 16, 640 * 16, 12 * 16, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);

    // the corners, in steps of half a line: top right, top left, bottom right, bottom left
    SS_NuRndrRect2di(566 * 16, 288, 14 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(570 * 16, 296, 10 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(572 * 16, 304, 8 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(573 * 16, 312, 7 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(574 * 16, 320, 6 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(575 * 16, 328, 5 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(576 * 16, 336, 4 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(577 * 16, 344, 3 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(578 * 16, 352, 2 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(579 * 16, 360, 16, 32, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);

    SS_NuRndrRect2di(22 * 16, 288, 14 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 296, 10 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 304, 8 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 312, 7 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 320, 6 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 328, 5 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 336, 4 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 344, 3 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 352, 2 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 360, 16, 32, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);

    SS_NuRndrRect2di(566 * 16, 3384, 14 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(570 * 16, 3376, 10 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(572 * 16, 3368, 8 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(573 * 16, 3360, 7 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(574 * 16, 3352, 6 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(575 * 16, 3344, 5 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(576 * 16, 3336, 4 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(577 * 16, 3328, 3 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(578 * 16, 3320, 2 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(579 * 16, 3288, 16, 32, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);

    SS_NuRndrRect2di(22 * 16, 3384, 14 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3376, 10 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3368, 8 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3360, 7 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3352, 6 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3344, 5 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3336, 4 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3328, 3 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3320, 2 * 16, 8, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
    SS_NuRndrRect2di(22 * 16, 3288, 16, 32, COLOUR32(0, 0, 0, alpha), materials[MAT_WHITE_SQUARE]);
}

/*
================
INGAME_InGame

Runs the mission for one frame. First comes the pause menu or, if the game isn't paused, what SS_game_state
asks for: the start of the mission, the buttons for start and for the other view, the menu for testing. Then
the script, the cameras, the pedestrians and the cars move and are drawn, the cars bump into each other, and
their damage is worked out. Last come the effects, the map and the other displays, and the page of the pause
menu.
================
*/
void INGAME_InGame(void)
{
    int i;
    int j;
    int k;
    int pausex;
    int pausey;
    int pause_pad;
    int pause_pad2;
    int pause_pad3;
    int temp;
    char c1;
    char c2;
    char c3;
    short is_camera_in_trouble;
    int r;
    int g;
    int b;
    int a;
    int damage;
    NUVEC temp_effects_pos;

    // The left stick and its button, as buttons for the pause menu: a push counts once. In buttons_hi a bit is 0 while
    // its button is down; 0xFD is the stick's button alone
    if (paused) {
        if (pausedby && TWO_PLAYER) {
            if (pad1->l_alg_x < 20) {
                if (old_x_analog_left2 == 1) {
                    move_left2 = 0;
                } else {
                    old_x_analog_left2 = 1;
                    move_left2 = 1;
                }
            } else {
                old_x_analog_left2 = 0;
                move_left2 = 0;
            }
            if (pad1->l_alg_x > 220) {
                if (old_x_analog_right2 == 1) {
                    move_right2 = 0;
                } else {
                    old_x_analog_right2 = 1;
                    move_right2 = 1;
                }
            } else {
                old_x_analog_right2 = 0;
                move_right2 = 0;
            }
            if (pad1->l_alg_y < 20) {
                if (old_y_analog_up2 == 1) {
                    move_up2 = 0;
                } else {
                    old_y_analog_up2 = 1;
                    move_up2 = 1;
                }
            } else {
                old_y_analog_up2 = 0;
                move_up2 = 0;
            }
            if (pad1->l_alg_y > 220) {
                if (old_y_analog_down2 == 1) {
                    move_down2 = 0;
                } else {
                    old_y_analog_down2 = 1;
                    move_down2 = 1;
                }
            } else {
                old_y_analog_down2 = 0;
                move_down2 = 0;
            }
            if (pad1->buttons_hi == 0xFD) {
                if (old_l3_button2 == 1) {
                    l3_button2 = 0;
                } else {
                    old_l3_button2 = 1;
                    l3_button2 = 1;
                }
            } else {
                old_l3_button2 = 0;
                l3_button2 = 0;
            }
        } else {
            if (pad0->l_alg_x < 20) {
                if (old_x_analog_left2 == 1) {
                    move_left2 = 0;
                } else {
                    old_x_analog_left2 = 1;
                    move_left2 = 1;
                }
            } else {
                old_x_analog_left2 = 0;
                move_left2 = 0;
            }
            if (pad0->l_alg_x > 220) {
                if (old_x_analog_right2 == 1) {
                    move_right2 = 0;
                } else {
                    old_x_analog_right2 = 1;
                    move_right2 = 1;
                }
            } else {
                old_x_analog_right2 = 0;
                move_right2 = 0;
            }
            if (pad0->l_alg_y < 20) {
                if (old_y_analog_up2 == 1) {
                    move_up2 = 0;
                } else {
                    old_y_analog_up2 = 1;
                    move_up2 = 1;
                }
            } else {
                old_y_analog_up2 = 0;
                move_up2 = 0;
            }
            if (pad0->l_alg_y > 220) {
                if (old_y_analog_down2 == 1) {
                    move_down2 = 0;
                } else {
                    old_y_analog_down2 = 1;
                    move_down2 = 1;
                }
            } else {
                old_y_analog_down2 = 0;
                move_down2 = 0;
            }
            if (pad0->buttons_hi == 0xFD) {
                if (old_l3_button2 == 1) {
                    l3_button2 = 0;
                } else {
                    old_l3_button2 = 1;
                    l3_button2 = 1;
                }
            } else {
                old_l3_button2 = 0;
                l3_button2 = 0;
            }
        }
    }

    do_we_call_camera_general_fnt = 1;

    if (game_status != GAMESTATUS_RUNNING) {
        able_to_pause = 0;
    }

    // start and select, held for 120 frames, lead back to the menus
    if ((pad0->paddata & (SCE_PADstart | SCE_PADselect)) == (SCE_PADstart | SCE_PADselect)
            || (TWO_PLAYER
            && (pad1->paddata & (SCE_PADstart | SCE_PADselect)) == (SCE_PADstart | SCE_PADselect))) {
        pause_timer++;
        if (pause_timer >= 120) {
            paused = 0;
            pausedby = 0;
            moveallowed = 1;
            pause_stage = 0;
            SNDMAN_ClearSound();
            g1 = 4;
            SS_game_state = WAIT_FRONTEND;
            frames_used = 0;
            frames_done = 0;
            nodraw = 0;
            framecompensation = 0;
            demo_mode = 0;
            demo_clock = 0;
            norms_lets_goto_replay_mode = 0;
            THREAD_ThreadStruct.Re_Load = 0;
            THREAD_ThreadStruct.Load_Always_Load = 0;
            game_status = GAMESTATUS_RUNNING;
            stored_rand = rand_point;
        }
    } else {
        pause_timer = 0;
    }

    // pause_stage says which page is shown: 0 the menu, 1 and 2 the question whether to start again or to leave the
    // mission. 100, a menu with two lines, and 101, the question whether to leave from there, are never reached: only
    // 101 leads to 100
    if (paused) {
        small_motor = 0;
        big_motor = 0;
        big_motor_countdown = 0;
        small_motor2 = 0;
        big_motor2 = 0;
        big_motor_countdown2 = 0;

        pause_counter++;
        moveallowed = 0;
        pause_pad = pad0->paddata_db;
        pause_pad2 = pad0->paddata;

        if (pausedby && TWO_PLAYER) {
            pause_pad = pad1->paddata_db;
            pause_pad2 = pad1->paddata;
        }
        // for the volumes a button that is held counts again every 16 frames
        pause_pad3 = pause_pad;
        if ((pause_counter & 0xF) == 8) {
            pause_pad3 |= pause_pad2;
        }
        if (pause_pad & SCE_PADstart) {
            if (pause_stage < 100) {
                paused = 0;
                pausedby = 0;
                moveallowed = 1;
                pause_stage = 0;
            } else if (!(pause_pad2 & SCE_PADselect)) {
                paused = 0;
                pausedby = 0;
                moveallowed = 1;
                pause_stage = 0;
            }
        }

        if (((pause_pad & SCE_PADLup) || move_up2) && pause_menu_option) {
            pause_menu_option--;
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
        }

        if (pause_stage == 0) {
            k = 4;
            if (SS_game_state == INGAME_REPLAY) {
                k = 5;
            }
        } else {
            k = 1;
        }
        if (pause_menu_option >= k) {
            pause_menu_option = k;
        }
        if (((pause_pad & SCE_PADLdown) || move_down2) && pause_menu_option != k) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
            pause_menu_option++;
        }

        // options[3] is the volume of the music, options[4] that of the other sounds
        if (((pause_pad3 & SCE_PADLright) || move_right2) && pause_stage == 0
                && (pause_menu_option == 3 || pause_menu_option == 4)) {
            if (pause_menu_option == 3) {
                pause_sfxvol += options[4].increment;
                if (pause_sfxvol > options[4].max) {
                    pause_sfxvol = options[4].max;
                } else {
                    pause_counter = 0;
                    options[4].value = pause_sfxvol;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            } else {
                pause_musvol += options[3].increment;
                if (pause_musvol > options[3].max) {
                    pause_musvol = options[3].max;
                } else {
                    pause_counter = 0;
                    options[3].value = pause_musvol;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_pause_menu_cursor = 1;
                }
            }
        }

        if (((pause_pad3 & SCE_PADLleft) || move_left2) && pause_stage == 0
                && (pause_menu_option == 3 || pause_menu_option == 4)) {
            if (pause_menu_option == 3) {
                pause_sfxvol -= options[4].increment;
                if (pause_sfxvol < options[4].min) {
                    pause_sfxvol = options[4].min;
                } else {
                    options[4].value = pause_sfxvol;
                    pause_counter = 0;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_menu_cursor = 1;
                }
            } else {
                pause_musvol -= options[3].increment;
                if (pause_musvol < options[3].min) {
                    pause_musvol = options[3].min;
                } else {
                    options[3].value = pause_musvol;
                    Wreckless_Sound.Menu.Fire_And_Forget.play_pause_menu_cursor = 1;
                    pause_counter = 0;
                }
            }
        }

        if (pause_pad & SCE_PADRup) {
            switch (pause_stage) {
            case 101:
                pause_stage = 100;
                pause_menu_option = 1;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            case 1:
                pause_stage = 0;
                pause_menu_option = 1;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            case 2:
                pause_stage = 0;
                pause_menu_option = 2;
                Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
                break;
            }
        } else if ((pause_pad & SCE_PADRdown) || l3_button2) {
            Wreckless_Sound.Menu.Fire_And_Forget.play_menu_confirm = 1;
            collides_already_loaded = 0;
            switch (pause_stage) {
            case 100:
            default:
                switch (pause_menu_option) {
                case 0:
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 1;
                    pause_stage = 0;
                    break;
                case 1:
                    pause_stage = 101;
                    pause_menu_option = 1;
                    break;
                }
                break;
            case 101:
                if (pause_menu_option == 0) {
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 1;
                    pause_stage = 0;
                    SNDMAN_ClearSound();
                    g1 = 4;
                    SS_game_state = WAIT_FRONTEND;
                    frames_used = 0;
                    frames_done = 0;
                    nodraw = 0;
                    framecompensation = 0;
                    demo_mode = 0;
                    demo_clock = 0;
                    norms_lets_goto_replay_mode = 0;
                    THREAD_ThreadStruct.Re_Load = 0;
                    THREAD_ThreadStruct.Load_Always_Load = 0;
                    game_status = GAMESTATUS_RUNNING;
                    stored_rand = rand_point;
                } else {
                    pause_stage = 100;
                    pause_menu_option = 1;
                }
                break;
            case 0:
                switch (pause_menu_option) {
                case 0:
                default:
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 1;
                    pause_stage = 0;
                    INGAME_ResetAnalogPadState();
                    break;
                case 1:
                    pause_stage = 1;
                    pause_menu_option = 1;
                    break;
                case 2:
                    pause_stage = 2;
                    pause_menu_option = 1;
                    break;
                case 3:
                    options[4].value = pause_sfxvol;
                    SNDMAN_SFXVolume = 0x4000 - options[4].value * 128;
                    break;
                case 4:
                    options[3].value = pause_musvol;
                    SNDMAN_MusicVolume = 0x4000 - options[3].value * 128;
                    break;
                case 5:
                    SS_game_state = INGAME_START;
                    norms_lets_goto_replay_mode = 1;
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 1;
                    pause_stage = 0;
                    break;
                }
                break;
            case 1:
                if (pause_menu_option == 0) {
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 1;
                    pause_stage = 0;
                    SS_game_state = INGAME_START;
                    REPLAY_Prepare_For_New_Recording();
                    norms_lets_goto_replay_mode = 0;
                    THREAD_ThreadStruct.Re_Load = 0;
                    THREAD_ThreadStruct.Load_Always_Load = 0;
                    game_status = GAMESTATUS_RUNNING;
                    stored_rand = rand_point;
                } else {
                    pause_stage = 0;
                    pause_menu_option = 1;
                }
                break;
            case 2:
                if (pause_menu_option == 0) {
                    paused = 0;
                    pausedby = 0;
                    moveallowed = 0;
                    pause_stage = 0;

                    game_status = GAMESTATUS_FAILED;
                    game_exit_counter = 0;
                    disallow_pad = 10;
                    norms_lets_goto_replay_mode = 0;
                } else {
                    pause_stage = 0;
                    pause_menu_option = 2;
                }
                break;
            }
        }
    } else {
        switch (SS_game_state) {
        case INGAME_START:
            SS_game_state = INGAME_PAUSE_BEFORE_INIT;
            SS_standard_delay = 5;
            return;
        case INGAME_PAUSE_BEFORE_INIT:
            // while the delay runs out, the loading thread is told to load the city, and says 3 when it has
            if (SS_standard_delay) {
                SS_standard_delay--;
            } else {
                if (THREAD_ThreadStruct.Re_Load == 0) {
                    city_level = backup_city_level;
                    THREAD_ThreadStruct.Re_Load = 1;
                }

                if (THREAD_ThreadStruct.Re_Load == 3) {
                    THREAD_ThreadStruct.Re_Load = 0;
                    if (norms_lets_goto_replay_mode == 0 && demo_mode == 0) {
                        SS_game_state = INGAME_NORMAL;
                    } else {
                        SS_game_state = INGAME_REPLAY;
                    }
                    THREAD_ThreadStruct.Load_Always_Load = 1;

                    TerrainSetCur(collision_ptr_all);
                    INGAME_Reset_Level();
                    Wreckless_Sound.Music.Fire_And_Forget.play_music_ingame = 1;

                    SNDMAN_MissionIntro();
                }
            }

            return;
        case INGAME_NORMAL:
            if (pad0->paddata_db & SCE_PADstart) {
                if (able_to_pause) {
                    paused = 1;
                }
                pausedby = 0;
                pause_stage = 0;
            }

            if (TWO_PLAYER && (pad1->paddata_db & SCE_PADstart)) {
                if (able_to_pause) {
                    paused = 1;
                }
                pausedby = 1;
                pause_stage = 0;
            }

            if ((pad0->paddata_db & SCE_PADselect) && editor_enabled == 0 && game_status == GAMESTATUS_RUNNING
                    && camera_clock >= 150) {
                if (TWO_PLAYER == 0) {
                    switch (new_camera_view) {
                    case FLOAT_CAM_LOW:
                        new_camera_view = BONNET_CAM;
                        break;
                    case BONNET_CAM:
                        new_camera_view = FLOAT_CAM_LOW;
                        break;
                    default:
                        new_camera_view = FLOAT_CAM_LOW;
                        break;
                    }
                }
            }

            // the cheat turns the picture round
            if (cheats[CHEAT_FISH_EYE].activated == 1) {
                camera_1.nu_camera->scale.x = -1.0f;
                camera_3.nu_camera->scale.x = -1.0f;
            } else {
                camera_1.nu_camera->scale.x = 1.0f;
                camera_3.nu_camera->scale.x = 1.0f;
            }
            break;
        case INGAME_EDITOR:
            if (pad0->paddata_db & SCE_PADRright) {
                SS_game_state = INGAME_NORMAL;
            }
            break;
        case INGAME_DEBUG:
            if ((pad0->paddata_db & SCE_PADL2) && (pad0->paddata_db & SCE_PADR2)) {
                SS_game_state = INGAME_CHANGE_PARAMETERS;
            }
            break;
        case INGAME_CHANGE_PARAMETERS:
            if ((pad0->paddata_db & SCE_PADL2) && (pad0->paddata_db & SCE_PADR2)) {
                SS_game_state = INGAME_NORMAL;
            }
            break;
        case INGAME_REPLAY:
            if (pad0->paddata_db & SCE_PADstart) {
                if (able_to_pause) {
                    paused = 1;
                }
                pausedby = 0;
                pause_stage = 0;
            }

            // BUG: this has to be pad1, as in INGAME_NORMAL
            if (TWO_PLAYER && (pad0->paddata_db & SCE_PADstart)) {
                if (able_to_pause) {
                    paused = 1;
                }
                pausedby = 1;
                pause_stage = 0;
            }
            break;
        }

        // the menu for testing: L1 and L2 choose a line, R1 and R2 change its value
        if (SS_game_state == INGAME_DEBUG) {
            if ((pad0->paddata_db & SCE_PADL1) && switch_option > 0) {
                switch_option--;
            }
            if ((pad0->paddata_db & SCE_PADL2) && switch_option < sizeof(debug_menu) / sizeof(debug_menu[0]) - 1) {
                switch_option++;
            }
            if (pad0->paddata_db & SCE_PADR2) {
                switch (debug_menu[switch_option].type) {
                case DEBUGMENUTYPE_TOGGLE:
                    debug_menu[switch_option].value = 1 - debug_menu[switch_option].value;
                    break;
                case DEBUGMENUTYPE_VALUE:
                    if (debug_menu[switch_option].value > debug_menu[switch_option].min) {
                        debug_menu[switch_option].value--;
                    }
                    break;
                }
            }
            if (pad0->paddata_db & SCE_PADR1) {
                switch (debug_menu[switch_option].type) {
                case DEBUGMENUTYPE_TOGGLE:
                    debug_menu[switch_option].value = 1 - debug_menu[switch_option].value;
                    break;
                case DEBUGMENUTYPE_VALUE:
                    if (debug_menu[switch_option].value < debug_menu[switch_option].max) {
                        debug_menu[switch_option].value++;
                    }
                    break;
                }
            }

            if (debug_menu[DM_DEBUG_MENU].value && nodraw == 0) {
                for (i = 0; i < sizeof(debug_menu) / sizeof(debug_menu[0]); i++) {
                    if ((switch_option == i && (SS_clock & 7) < 4) || switch_option != i) {
                        j = FONT_WriteStringFlash(debug_menu[i].text, 8, 370 * 16, (i * 6 + 60) * 16, 0x80208080,
                                LEFT_JUSTIFY);
                        switch (debug_menu[i].type) {
                        case DEBUGMENUTYPE_TOGGLE:
                            if (debug_menu[i].value) {
                                FONT_WriteStringFlash("On", 8, j + 370 * 16, (i * 6 + 60) * 16, 0x80208080,
                                        LEFT_JUSTIFY);
                            } else {
                                FONT_WriteStringFlash("Off", 8, j + 370 * 16, (i * 6 + 60) * 16, 0x80208080,
                                        LEFT_JUSTIFY);
                            }
                            break;
                        case DEBUGMENUTYPE_VALUE:
                            FONT_WriteNumberFlash(debug_menu[i].value, 8, j + 370 * 16, (i * 6 + 60) * 16, 0x80208080,
                                    LEFT_JUSTIFY);
                            break;
                        }
                    }
                }
            }
        }
    }

    if (debug_menu[DM_ALL].value) {
        {
            int ii;

            for (ii = 0; ii < 55; ii++) {
                vehicle[ii].col_this_frame = 0;
            }
        }

        if (moveallowed) {
            SCRIPT_main();
        }

        // If the frame rate is in danger twice within a second, some effects are left out for two seconds, and less is
        // drawn far away. guess: cpu and vu1 are the times that both processors needed for the last frame, in lines
        cpu = tbslotLastValue(0, 0);
        vu1 = tbslotLastValue(0, 1);

        if (frame_rate_in_trouble) {
            frame_rate_in_trouble--;
            if ((cpu >= 246 || vu1 >= 246) && frame_rate_in_trouble < 59) {
                frame_rate_really_in_trouble = 120;
            }
        } else if (cpu >= 246 || vu1 >= 246) {
            frame_rate_in_trouble = 60;
        }

        if (frame_rate_really_in_trouble) {
            frame_rate_really_in_trouble--;
        }

        if (frame_rate_really_in_trouble) {
            tphHOW = 9000;
        } else {
            tphHOW = 11000;
        }

        NO_DISTANCE = 0;
        if (current_level == MISSION_A1_EASY || current_level == MISSION_A1_HARD) {
            for (i = 0; i < 2; i++) {
                if (NuFabs(camera_1.pos.x - (frame_fix + i)->coord.x) < (frame_fix + i)->radius
                        && NuFabs(camera_1.pos.z - (frame_fix + i)->coord.z) < (frame_fix + i)->radius) {
                    tphHOW = (frame_fix + i)->viewing;
                    NO_DISTANCE = (frame_fix + i)->no_dist;
                }
            }
        }

        // the two nearest cars are those whose engines sound
        for (i = 2; i < 54; i++) {
            int old_snd;
            int old_snd2;
            int returned_id;

            if (vehicle[i].ctemplate && vehicle[i].box_nums[0]) {
                old_snd = Wreckless_Sound.Car2.Manual_Upkeep.play_car_jimo_car_travelling & 0xFFFF;
                old_snd2 = Wreckless_Sound.Car3.Manual_Upkeep.play_car_jimo_car_travelling & 0xFFFF;
                if (i != old_snd && i != old_snd2) {
                    returned_id = SNDMAN_DetermineNearestVehicleForEngine(i, 1);
                    if (returned_id == old_snd) {
                        SNDMAN_DetermineNearestVehicleForEngine(i, 2);
                    }
                    if ((Wreckless_Sound.Car2.Manual_Upkeep.play_car_jimo_car_travelling & 0xFFFF)
                            == (Wreckless_Sound.Car3.Manual_Upkeep.play_car_jimo_car_travelling & 0xFFFF)) {
                        Wreckless_Sound.Car3.Manual_Upkeep.play_car_jimo_car_travelling = 0;
                    }
                }
            }
        }

        if (debug_menu[DM_CAMERAS].value && paused == 0) {
            if (SS_game_state == INGAME_DEBUG) {
                CAMERA_DebugCamera_1();
            }

            if (SS_game_state == INGAME_NORMAL || SS_game_state == INGAME_CHANGE_PARAMETERS) {
                CAMERA_General(new_camera_view);
            }

            if (SS_game_state == INGAME_REPLAY) {
                short tunnel_check;

                CAMERA_General(new_camera_view);
                if (do_we_call_camera_general_fnt == 0) {
                    replay_camera_view = REPLAY_INGAME_CAMERA;
                    filter_type = NO_FILTER;
                } else if (replay_cam_time > replay_modes[replay_camera_playing_order[current_cam_view]].time) {
                    // BUG: the table has 24 entries, and the 25th is read as well
                    current_cam_view++;
                    if (current_cam_view >= 25) {
                        current_cam_view = 0;
                    }
                    replay_cam_time = 0;

                    if (city_level == CITY_N2N) {
                        if (replay_camera_playing_order[current_cam_view] == 4) {
                            current_cam_view++;
                        }
                    }
                    replay_camera_view = replay_modes[replay_camera_playing_order[current_cam_view]].replay_camera;
                    filter_type = replay_modes[replay_camera_playing_order[current_cam_view]].replay_filter;
                }

                if (game_status == GAMESTATUS_RUNNING) {
                    replay_cam_time++;
                }

                NewShadow(&vehicle[0].pos, 0.0f, 0.0f, 0);
                tunnel_check = ShadowInfo();
                // In a tunnel the game's own camera shows the car. No view lasts for 6000 frames, so that the next one
                // follows at the end of the tunnel
                if (tunnel_check >= 15 && tunnel_check < 21) {
                    replay_camera_view = replay_modes[0].replay_camera;
                    filter_type = replay_modes[0].replay_filter;
                    replay_cam_time = 6000;
                }

                if (game_status == GAMESTATUS_RUNNING) {
                    is_camera_in_trouble = CAMERA_ReplayCamera_3(replay_camera_view);
                    if (is_camera_in_trouble == 1) {
                        for (j = current_cam_view; j < 24; j++) {
                            if (replay_camera_playing_order[j] < 5) {
                                current_cam_view = j;
                                break;
                            }
                        }
                        replay_cam_time = 6000;
                        current_cam_view--;
                    }
                }

                if (SS_clock % 60 > 30 && nodraw == 0) {
                    if (demo_mode > 0 && demo_mode != 2) {
                        if (language == 0) {
                            ingame_offset = 0;
                        } else if (language == 1) {
                            ingame_offset = 0;
                        } else if (language == 2) {
                            ingame_offset = 40;
                        }
                        OVER_2_put_gfx_text(3, ingame_offset + 500, 104, 114, 91, 42, 128);
                    } else if (game_status == GAMESTATUS_RUNNING) {
                        if (language == 0) {
                            FONT_WriteStringFlash("REPLAY", 16, 50 * 16, 200 * 16, 0x802A5B72, LEFT_JUSTIFY);
                        } else if (language == 1) {
                            FONT_WriteStringFlash("VIDEO", 16, 50 * 16, 200 * 16, 0x802A5B72, LEFT_JUSTIFY);
                        } else if (language == 2) {
                            FONT_WriteStringFlash("WIEDERHOLUNG", 16, 50 * 16, 200 * 16, 0x802A5B72, LEFT_JUSTIFY);
                        }
                    }
                }
            }

            if (camera_clock < 150) {
                camera_clock++;
                CAMERA_StartUp();
                if (camera_clock >= 150) {
                    stop_game_clock = 0;
                } else {
                    stop_game_clock = 1;
                }
            }

            if (editor_enabled) {
                EDITOR_main();
            }

            if (SS_game_state == INGAME_CHANGE_PARAMETERS) {
                DEBUG_ChangeCarSettings();
            }
        }

        if (SS_game_state == INGAME_NORMAL || SS_game_state == INGAME_DEBUG || SS_game_state == INGAME_EDITOR
                || SS_game_state == INGAME_REPLAY) {
            if (debug_menu[DM_YAKUZA].value && paused == 0) {
                YAKUZA_main();
            }

            if (debug_menu[DM_PEDESTRIANS].value) {
                pedvehicle.x = vehicle[0].pos.x;
                pedvehicle.y = vehicle[0].pos.y;
                pedvehicle.z = vehicle[0].pos.z;
                pedvehicle.xvel = vehicle[0].linear_velocity.x;
                pedvehicle.zvel = vehicle[0].linear_velocity.z;
                if (moveallowed) {
                    if (paused == 0) {
                        PEDEST_main();
                        PEDEST_drawshadows();
                    }
                }
            }

            if (moveallowed) {
                if (debug_menu[DM_VEHICLES].value && paused == 0) {
                    VEH_main();
                }
            }

            if (debug_menu[DM_WORLD].value) {
                DRAW_DrawScene();
            }
        }

        if (debug_menu[DM_PEDESTRIANS].value && nodraw == 0) {
            PEDEST_drawpeds();
        }
        SCRIPT_drawspecialobjects();
        SCRIPT_drawpedestrians();

        if (debug_menu[DM_BLUR].value && nodraw == 0) {
            BLUR_DrawBlur(0x40, 0x063C5A5A);
        }

        if (debug_menu[DM_PROFILE_CALLS].value) {
            // nothing under this test in the release
        }

        if (SS_game_state >= INGAME_NORMAL) {
            if (debug_menu[DM_MAINCAR].value) {
                if (no_player_control) {
                    vehicle[0].car_thrust = 0.0f;
                    vehicle[0].handbrake = 1.0f;
                    vehicle[0].steering_amount = 0.0f;
                } else if (camera_clock >= 150 || TWO_PLAYER) {
                    CONTROL_Apply_Player_Controls_To_Vehicle(&vehicle[0], pad0);
                }
                if (TWO_PLAYER) {
                    CONTROL_Apply_Player_Controls_To_Vehicle(&vehicle[1], pad1);
                }
                if (TWO_PLAYER) {
                    MULTI_Running();
                }

                // the cars drive by themselves while the camera makes its way to the start
                if (camera_clock < 150) {
                    if (TWO_PLAYER) {
                        vehicle[0].car_thrust = vehicle[0].ctemplate->CONSTANT_CAR_THRUST * 0.75f;
                        vehicle[0].steering_amount = 0.0f;
                        vehicle[1].car_thrust = vehicle[1].ctemplate->CONSTANT_CAR_THRUST * 0.75f;
                        vehicle[1].steering_amount = 0.0f;
                    } else {
                        if (vehicle[0].speed < script_initial_speed[SNDMAN_Mission_Level]) {
                            vehicle[0].car_thrust = (script_initial_speed[SNDMAN_Mission_Level] - vehicle[0].speed)
                                    * vehicle[0].ctemplate->CONSTANT_CAR_THRUST;
                        }
                        vehicle[0].steering_amount = 0.0f;
                    }
                }

                vehicle[0].terrain_risk = 20;
                if (no_player_movement == 0) {
                    CAR_Calculate_Car_Forces_And_Position_Wheels(&vehicle[0]);
                }

                if (vehicle[0].ctemplate == &car_template[DRIVER] || TWO_PLAYER) {
                    CAR_Calculate_Car_Forces_And_Position_Wheels(&vehicle[1]);
                }

                if (nodraw == 0) {
                    if (new_camera_view != BONNET_CAM && SS_game_state == INGAME_NORMAL) {
                        CAR_Draw_Car(&vehicle[0], &DebugLightDirection);
                        CAR_Draw_Car(&vehicle[1], &DebugLightDirection);
                    }

                    if (SS_game_state == INGAME_REPLAY) {
                        u_char dont_draw_car;

                        dont_draw_car = 0;
                        if (replay_camera_view == REPLAY_INGAME_CAMERA && new_camera_view == BONNET_CAM) {
                            dont_draw_car = 1;
                        }
                        if (replay_camera_view != REPLAY_BONNET_CAM) {
                            if (dont_draw_car == 0) {
                                CAR_Draw_Car(&vehicle[0], &DebugLightDirection);
                                CAR_Draw_Car(&vehicle[1], &DebugLightDirection);
                            }
                        }
                    }
                }
            }
        }

        if (moveallowed) {
            if (debug_menu[DM_VEHICLES].value && paused == 0) {
                VEH_proc_visible_cars();
            }
        }
        if (debug_menu[DM_VEHICLES].value) {
            VEH_draw_visible_cars(&DebugLightDirection);
        }

        // On foot, and with two players, vehicle[1] is there too. Otherwise a box collides with the player's car only
        if (debug_menu[DM_CAR_COLLISIONS].value) {
            if (vehicle[0].ctemplate == &car_template[DRIVER] || TWO_PLAYER) {
                for (i = 0; i < 54; i++) {
                    if (i == 0 || i == 1 || vehicle[i].box_nums[0]) {
                        for (j = i + 1; j < 54; j++) {
                            if (j == 1 || vehicle[j].box_nums[0]) {
                                CAR_Generate_Collisions_Forces_Between_Two_Cars(&vehicle[i], &vehicle[j]);
                            }
                        }
                    }
                }
            } else {
                if (vehicle[1].box_nums[0]) {
                    VEH_destroy_box_link(1);
                }
                for (i = 0; i < 54; i++) {
                    if (i == 0 || vehicle[i].box_nums[0]) {
                        if (vehicle[i].ctemplate != &car_template[BOX_CAR]) {
                            for (j = i + 1; j < 54; j++) {
                                if (vehicle[j].ctemplate == &car_template[BOX_CAR]) {
                                    if (vehicle[j].box_nums[0]) {
                                        if (i == 0) {
                                            CAR_Generate_Collisions_Forces_Between_Two_Cars(&vehicle[i], &vehicle[j]);
                                            vehicle[0].have_we_collided = 0;
                                        }
                                    }
                                } else if (vehicle[j].box_nums[0]) {
                                    CAR_Generate_Collisions_Forces_Between_Two_Cars(&vehicle[i], &vehicle[j]);
                                }
                            }
                        }
                    }
                }
            }
        }

        for (i = 0; i < 54; i++) {
            damage = 0;
            if (vehicle[i].have_we_collided == 0) {
                vehicle[i].didnt_col++;
            }
            if (vehicle[i].frames_before_next_damage_allowed) {
                vehicle[i].frames_before_next_damage_allowed--;
                if (vehicle[i].frames_before_next_damage_allowed < 0) {
                    vehicle[i].frames_before_next_damage_allowed = 0;
                }
            }
            if (vehicle[i].have_we_collided) {
                vehicle[i].damage_frames_hit++;
                vehicle[i].damage_accumulated += vehicle[i].collision_damage;
                if (vehicle[i].didnt_col >= 4) {
                    int Volume_Mod;

                    Volume_Mod = MIN(7, damage + 4);
                    if (i == 0) {
                        Wreckless_Sound.Car.Fire_And_Forget.play_car_bash = i + (CAR_global_id << 16);
                        Wreckless_Sound.Car.Volume.volume_bash = (0x3FFF - SNDMAN_SFXVolume) / 7 * Volume_Mod;
                        vehicle[0].global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                        vehicle[0].didnt_col = 0;
                    } else {
                        int returned_id;
                        int car2_id;
                        int car3_id;
                        unsigned int *ptr_to_snd_var;
                        unsigned int *ptr_to_snd_var_volume;

                        // Two bashes sound at once, besides the player's. If both are taken, the farthest of the three
                        // cars stays silent
                        ptr_to_snd_var = NULL;
                        ptr_to_snd_var_volume = NULL;

                        if (Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash == 0) {
                            ptr_to_snd_var = &Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash;
                            ptr_to_snd_var_volume = &Wreckless_Sound.Car2.Volume.volume_bash;
                        } else if (Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash == 0) {
                            ptr_to_snd_var = &Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash;
                            ptr_to_snd_var_volume = &Wreckless_Sound.Car3.Volume.volume_bash;
                        }
                        if (!ptr_to_snd_var) {
                            car2_id = Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash & 0xFFFF;
                            car3_id = Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash & 0xFFFF;
                            if (i != car2_id && i != car3_id) {
                                returned_id = SNDMAN_DetermineClosestVehicle(i, car2_id);
                                if (returned_id == car2_id) {
                                    returned_id = SNDMAN_DetermineClosestVehicle(i, car3_id);
                                    if (returned_id == car3_id) {
                                        continue;
                                    } else {
                                        ptr_to_snd_var = &Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash;
                                        ptr_to_snd_var_volume = &Wreckless_Sound.Car3.Volume.volume_bash;
                                        returned_id = SNDMAN_DetermineClosestVehicle(car2_id, car3_id);
                                        if (returned_id == car3_id) {
                                            Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash =
                                                    Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash;
                                            Wreckless_Sound.Car2.Volume.volume_bash =
                                                    Wreckless_Sound.Car3.Volume.volume_bash;
                                        }
                                    }
                                } else {
                                    ptr_to_snd_var = &Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash;
                                    ptr_to_snd_var_volume = &Wreckless_Sound.Car2.Volume.volume_bash;
                                    returned_id = SNDMAN_DetermineClosestVehicle(car2_id, car3_id);
                                    if (returned_id == car2_id) {
                                        Wreckless_Sound.Car3.Volume.volume_bash =
                                                Wreckless_Sound.Car2.Volume.volume_bash;
                                        Wreckless_Sound.Car3.Fire_And_Forget.play_car_bash =
                                                Wreckless_Sound.Car2.Fire_And_Forget.play_car_bash;
                                    }
                                }
                            }
                        }
                        if (ptr_to_snd_var) {
                            *ptr_to_snd_var = i + (CAR_global_id << 16);
                            *ptr_to_snd_var_volume = (0x3FFF - SNDMAN_SFXVolume) / 7 * Volume_Mod;
                            vehicle[i].global_id = CAR_global_id++;
                            if (CAR_global_id > 65534) {
                                CAR_global_id = 0;
                            }
                            vehicle[i].didnt_col = 0;
                        }
                    }
                }
                if (vehicle[i].damage_frames_hit >= 4) {
                    damage = vehicle[i].damage_accumulated;
                    vehicle[i].damage_frames_hit = 0;
                    vehicle[i].damage_accumulated = 0.0f;
                }
            } else {
                if (vehicle[i].damage_accumulated > 0.0f) {
                    damage = vehicle[i].damage_accumulated;
                }
                vehicle[i].damage_frames_hit = 0;
                vehicle[i].damage_accumulated = 0.0f;
            }
            if (damage && vehicle[i].frames_before_next_damage_allowed == 0) {
                if (damage >= 5) {
                    vehicle[i].lives -= 2;
                }
                if (damage >= 6 && get_out_timer == 0) {
                    vehicle[i].wall_damage = 1;
                }
                if (damage >= 8) {
                    damage = 7;
                }
                if (damage < 0) {
                    damage = 0;
                }
                vehicle[i].total_damage += damage_table[damage].damage_amount;

                // the harder the bump, the harder the pad shakes
                if (i == 1 && TWO_PLAYER) {
                    if (damage == 0) {
                        big_motor2 = pad_vibration_damping * 0.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 1) {
                        big_motor2 = pad_vibration_damping * 64.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 2) {
                        big_motor2 = pad_vibration_damping * 128.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 3) {
                        big_motor2 = pad_vibration_damping * 192.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 4) {
                        big_motor2 = pad_vibration_damping * 255.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 5) {
                        big_motor2 = pad_vibration_damping * 255.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 6) {
                        big_motor2 = pad_vibration_damping * 255.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    } else if (damage == 7) {
                        big_motor2 = pad_vibration_damping * 255.0f;
                        big_motor_countdown2 = 15;
                        small_motor2 = 7;
                    }
                }

                if (i == 0) {
                    if (damage == 0) {
                        big_motor = pad_vibration_damping * 0.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 1) {
                        big_motor = pad_vibration_damping * 64.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 2) {
                        big_motor = pad_vibration_damping * 128.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 3) {
                        big_motor = pad_vibration_damping * 192.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 4) {
                        big_motor = pad_vibration_damping * 255.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 5) {
                        big_motor = pad_vibration_damping * 255.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 6) {
                        big_motor = pad_vibration_damping * 255.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    } else if (damage == 7) {
                        big_motor = pad_vibration_damping * 255.0f;
                        big_motor_countdown = 15;
                        small_motor = 7;
                    }

                    if ((vehicle[0].major_damage_state + 1) * 100 < vehicle[0].total_damage
                            && vehicle[0].major_damage_state < 4 && damage_table[damage].damage_amount != 0.0f) {
                        vehicle[0].major_damage_state++;

                        temp_effects_pos = vehicle[0].pos;
                        temp_effects_pos.y += (vehicle[0].ctemplate->bounding_box[1].y
                                - vehicle[0].ctemplate->bounding_box[4].y) * 0.5f;
                        // BUG: this is the counter of the loop over the cars. The cars 1 to 50 are left out in this
                        // frame, and vehicle[50] gets the pause until the next damage that is meant for vehicle[0]
                        for (i = 0; i < 50; i++) {
                            EFFECTS_trigger(temp_effects_pos.x, temp_effects_pos.y, temp_effects_pos.z, 1);
                        }

                        Wreckless_Sound.Car.Fire_And_Forget.play_car_crash = vehicle[0].index + (CAR_global_id << 16);
                        vehicle[0].global_id = CAR_global_id++;
                        if (CAR_global_id > 65534) {
                            CAR_global_id = 0;
                        }
                        vehicle[0].col_count = 0;
                    }
                }

                vehicle[i].frames_before_next_damage_allowed = damage_table[damage].frames_before_next_damage_allowed;
            }
        }

        if (debug_menu[DM_PROFILE_CALLS].value) {
            // nothing under this test in the release
        }

        if (moveallowed) {
            if (debug_menu[DM_MAINCAR].value) {
                if (no_player_movement == 0) {
                    CAR_From_Forces_Move_and_Collide_Car(&vehicle[0]);
                }
                if (vehicle[0].ctemplate == &car_template[DRIVER] || TWO_PLAYER) {
                    CAR_From_Forces_Move_and_Collide_Car(&vehicle[1]);
                }
            }

            if (debug_menu[DM_VEHICLES].value || TWO_PLAYER == 0) {
                for (i = 2; i < 54; i++) {
                    if (vehicle[i].box_nums[0] && vehicle[i].ctemplate != &car_template[HELICOPTER]) {
                        CAR_From_Forces_Move_and_Collide_Car(&vehicle[i]);
                    }
                }
            }
        }

        if (debug_menu[DM_SKIDS].value && nodraw == 0) {
            if (current_level == MISSION_A6_EASY || current_level == MISSION_A6_HARD || current_level == MISSION_B6_EASY
                    || current_level == MISSION_B6_HARD) {
                if (vehicle[0].pos.x > 5119.0f && vehicle[0].pos.x < 6354.0f && vehicle[0].pos.z > 3411.0f
                        && vehicle[0].pos.z < 3775.0f) {
                    TYRES_Remove_Skid_Tracks_Near_Elevators();
                }
            }
            TYRES_Draw_Skid_Tracks();
        }

        if (debug_menu[DM_HAZEFLARES].value && nodraw == 0) {
            if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
                HAZE_Update();
            }

            if (frame_rate_really_in_trouble == 0) {
                if (city_level == CITY_A2G || city_level == CITY_I2L) {
                    LENS_DrawLensFlare(&DebugLightDirection);
                }
            }
        }

        // these filters need the finished picture, with the car, as a texture
        if (debug_menu[DM_GET_SCREEN_TEXTURE].value && nodraw == 0) {
            if ((SS_game_state >= INGAME_START || SS_game_state == PAUSE_MENU)
                    && (filter_type == TV_SCROLL || filter_type == FISH_EYE)) {
                NuRndrEndScene();
                ENVIRO_Create_Texture_To_Include_The_Car();
                NuRndrBeginScene(-1);
            }
        }

        if (SS_game_state == INGAME_REPLAY || SS_game_state == INGAME_NORMAL) {
            if (debug_menu[DM_EFFECTS].value && nodraw == 0) {
                FILTERS_ApplyFilters(filter_type);
            }
        }

        if (SS_game_state == INGAME_NORMAL || paused || SS_game_state == INGAME_DEBUG) {
            if (TWO_PLAYER) {
                if ((game_status == GAMESTATUS_RUNNING || game_exit_counter) && paused == 0) {
                    if (nodraw == 0) {
                        OVERLAYS_DrawMap();
                    }
                    if (nodraw == 0) {
                        OVERLAYS_DrawArrow();
                    }
                    if (game_exit_counter) {
                        game_exit_counter--;
                    }
                }
            }

            if (debug_menu[DM_OVERLAYS].value && TWO_PLAYER == 0) {
                if ((game_status == GAMESTATUS_RUNNING || game_exit_counter) && paused == 0) {
                    OVERLAYS_DrawClock();
                    if (nodraw == 0) {
                        OVERLAYS_DrawMap();
                    }
                    if (nodraw == 0) {
                        OVERLAYS_DrawArrow();
                    }
                    if (nodraw == 0) {
                        OVERLAYS_draw();
                    }
                }
            }
        }

        if (framecompensation == 2) {
            SS_NuRndrRectUV2di(gx0 * 16, gy0 * 16, gx1 * 16, gy1 * 16, 0.0f, 0.0f, gu, gv, COLOUR32(gr, gg, gb, ga),
                    materials[gmat]);
        }

        if (paused && nodraw == 0) {
            char temp_text[64];

            pausex = 222;
            pausey = 55;

            pause_clock++;
            j = 5;
            if (SS_game_state == INGAME_REPLAY && TWO_PLAYER == 0) {
                j = 6;
            }
            if (pause_stage >= 100) {
                j = 2;
            }

            NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, 0x80000080, materials[MAT_ENV_SCREEN]);
            NuRndrRect2di(0, 0, 640 * 16, 256 * 16, 0x202A0040, materials[MAT_WHITE_SQUARE]);
            Pause_menu_box(pausey, pausex, 1, 128);

            if (language == 0) {
                ingame_offset = 0;
            } else if (language == 1) {
                ingame_offset = 22;
            } else if (language == 2) {
                ingame_offset = 22;
            }
            OVER_2_put_gfx_text(2, ingame_offset + 379, 41, 114, 91, 42, 128);
            FRONT_A_DrawSelectForPause();

            if (pause_stage < 100) {
                // the volumes, as numbers of up to three digits
                k = pause_sfxvol;
                c1 = k / 100 + '0';
                c2 = k / 10 % 10 + '0';
                c3 = k % 10 + '0';
                if (c1 == '0') {
                    c1 = c2;
                    c2 = c3;
                    c3 = 0;
                    if (c1 == '0') {
                        c1 = c2;
                        c2 = 0;
                    }
                }
                text_ptrs[pause_menu[11].txt].ptr[0] = c1;
                text_ptrs[pause_menu[11].txt].ptr[1] = c2;
                text_ptrs[pause_menu[11].txt].ptr[2] = c3;

                k = pause_musvol;
                c1 = k / 100 + '0';
                c2 = k / 10 % 10 + '0';
                c3 = k % 10 + '0';
                if (c1 == '0') {
                    c1 = c2;
                    c2 = c3;
                    c3 = 0;
                    if (c1 == '0') {
                        c1 = c2;
                        c2 = 0;
                    }
                }
                text_ptrs[pause_menu[12].txt].ptr[0] = c1;
                text_ptrs[pause_menu[12].txt].ptr[1] = c2;
                text_ptrs[pause_menu[12].txt].ptr[2] = c3;

                for (i = 0; i < j; i++) {
                    temp = pause_menu_option == i ? 3 : 0;
                    k = i + 1;
                    if (i == 0 && SS_game_state == INGAME_REPLAY) {
                        k = 13;
                    }
                    if (i == 5 && SS_game_state == INGAME_REPLAY) {
                        k = 14;
                    }

                    if (pause_stage) {
                        r = 0x40;
                        g = 0;
                        b = 0;
                    } else {
                        r = pause_menu[k].col[temp];
                        g = pause_menu[k].col[temp + 1];
                        b = pause_menu[k].col[temp + 2];
                        if (temp) {
                            b = pause_clock * 2 & 0xFF;
                            if (b > 127) {
                                b = 255 - b;
                            }
                            b = pause_menu[k].col[temp + 2] * b / 128;
                        }
                    }
                    a = 0x80;

                    if ((i == 3 && pause_stage != 2) || i == 4) {
                        pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 42) * 16, (i * 16 + pausey + 5) * 16,
                                COLOUR32(r, g, b, a), RIGHT_JUSTIFY);
                    } else if ((pause_stage == 1 && i == 2) || (pause_stage == 2 && i == 3)) {
                        r = 0x80;
                        g = 0x80;
                        b = 0x80;
                        k = 8;
                        pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (i * 16 + pausey + 5) * 16,
                                COLOUR32(r, g, b, a), RIGHT_JUSTIFY);
                    } else {
                        pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (i * 16 + pausey + 5) * 16,
                                COLOUR32(r, g, b, a), RIGHT_JUSTIFY);
                    }
                }

                temp = pause_menu_option == 3 ? 3 : 0;
                if (pause_stage) {
                    r = 0x40;
                    g = 0;
                    b = 0;
                } else {
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                    }
                }
                a = 0x80;

                k = 11;
                if (pause_stage != 2) {
                    pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 53) * 16,
                            COLOUR32(r, g, b, a), RIGHT_JUSTIFY);
                }
                temp = pause_menu_option == 4 ? 3 : 0;
                if (pause_stage) {
                    r = 0x40;
                    g = 0;
                    b = 0;
                } else {
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                    }
                }
                a = 0x80;
                k = 12;
                pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 69) * 16,
                        COLOUR32(r, g, b, a), RIGHT_JUSTIFY);

                if (pause_stage) {
                    temp = pause_menu_option == 0 ? 3 : 0;
                    k = 9;
                    i = pause_stage + 1;
                    NuStrCpy(temp_text, text_ptrs[pause_menu[k].txt].ptr);
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                        pause_caps(temp_text);
                    }
                    pause_text(temp_text, 16, (pausex + 10) * 16, (i * 16 + pausey + 5) * 16, COLOUR32(r, g, b, 0x80),
                            LEFT_JUSTIFY);
                    temp = pause_menu_option == 1 ? 3 : 0;
                    k++;
                    i++;
                    NuStrCpy(temp_text, text_ptrs[pause_menu[k].txt].ptr);
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                        pause_caps(temp_text);
                    }
                    pause_text(temp_text, 16, (pausex + 10) * 16, (i * 16 + pausey + 5) * 16, COLOUR32(r, g, b, 0x80),
                            LEFT_JUSTIFY);
                }
            } else {
                temp = pause_menu_option == 0 ? 3 : 0;
                k = 1;
                if (pause_stage > 100) {
                    r = 0x40;
                    g = 0;
                    b = 0;
                } else {
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                    }
                }
                a = 0x80;
                pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 5) * 16,
                        COLOUR32(r, g, b, a), RIGHT_JUSTIFY);

                temp = pause_menu_option == 1 ? 3 : 0;
                k = 15;
                if (pause_stage > 100) {
                    r = 0x40;
                    g = 0;
                    b = 0;
                } else {
                    r = pause_menu[k].col[temp];
                    g = pause_menu[k].col[temp + 1];
                    b = pause_menu[k].col[temp + 2];
                    if (temp) {
                        b = pause_clock * 2 & 0xFF;
                        if (b > 127) {
                            b = 255 - b;
                        }
                        b = pause_menu[k].col[temp + 2] * b / 128;
                    }
                }
                a = 0x80;
                pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 21) * 16,
                        COLOUR32(r, g, b, a), RIGHT_JUSTIFY);

                // i is still 54 here, from the loops over the cars, so this line stands far below the picture
                if (pause_stage > 100) {
                    r = 0x80;
                    g = 0x80;
                    b = 0x80;
                    k = 8;
                    pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (i * 16 + pausey + 5) * 16,
                            COLOUR32(r, g, b, a), RIGHT_JUSTIFY);
                    temp = pause_menu_option == 0 ? 3 : 0;
                    k = 9;
                    pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 37) * 16,
                            COLOUR32(pause_menu[k].col[temp], pause_menu[k].col[temp + 1], pause_menu[k].col[temp + 2],
                            0x80), RIGHT_JUSTIFY);
                    temp = pause_menu_option == 1 ? 3 : 0;
                    k++;
                    pause_text(text_ptrs[pause_menu[k].txt].ptr, 16, (pausex - 10) * 16, (pausey + 53) * 16,
                            COLOUR32(pause_menu[k].col[temp], pause_menu[k].col[temp + 1], pause_menu[k].col[temp + 2],
                            0x80), RIGHT_JUSTIFY);
                }
            }

            OVERLAYS_drawpause();
        }

        if (SS_game_state == INGAME_NORMAL || paused || SS_game_state == INGAME_DEBUG
                || SS_game_state == INGAME_REPLAY) {
            if (TWO_PLAYER) {
                if ((game_status == GAMESTATUS_RUNNING || game_exit_counter) && paused == 0) {
                    if (game_exit_counter) {
                        game_exit_counter--;
                        if (nodraw == 0) {
                            OVERLAYS_MissionOverScreen();
                        }
                    }
                } else if (nodraw == 0) {
                    OVERLAYS_MissionOverScreen();
                }
            }

            if (debug_menu[DM_OVERLAYS].value && TWO_PLAYER == 0) {
                if ((game_status == GAMESTATUS_RUNNING || game_exit_counter) && paused == 0) {
                    if (game_exit_counter) {
                        game_exit_counter--;
                        if (nodraw == 0) {
                            OVERLAYS_MissionOverScreen();
                        }
                    }
                } else {
                    if (nodraw == 0) {
                        OVERLAYS_MissionOverScreen();
                    }
                    collides_already_loaded = 0;
                }
            }
        }
    }

    if (editor_enabled == 0) {
        if (SS_game_state == INGAME_REPLAY) {
            camera_4 = camera_3;
            if (replay_camera_view == REPLAY_STATIONARY_CAM_FOV_CHANGE) {
                camera_4.nu_camera->fov = dfov * stored_fov + (1.0f - dfov) * camera_3.nu_camera->fov;
                stored_fov = camera_4.nu_camera->fov;
            }

            SS_SetWorldCamera_main(&camera_4);
        } else {
            SS_SetWorldCamera_main(&camera_1);
        }
    }

    if (paused == 0 && game_status == GAMESTATUS_RUNNING) {
        game_time++;
    }
    if (vehicle[0].have_we_collided && last_car_hit != vehicle[0].have_we_collided) {
        last_car_hit = vehicle[0].have_we_collided;
        game_cars_hit++;
    }

    if (SS_game_state >= INGAME_START && SS_game_state != INGAME_REPLAY
            && (pad_not_plugged_in == 1 || (player_count > 1 && pad2_not_plugged_in))) {
        if (able_to_pause) {
            paused = 1;
        }
        pausedby = 0;
        pause_stage = 0;
    }
}

/*
================
INGAME_Reset_Level

Puts everything back to the start of the mission: counters, cameras, cars, pedestrians, the script and things
on the ground. Loads the player's car if another one was chosen. The car, the camera and the pedestrians then
run ahead by some frames, so that all of them have settled.
================
*/
void INGAME_Reset_Level(void)
{
    short i;
    short k;
    short g;
    NUVEC temp_pos;
    NUVEC temp_rot;

    SNDMAN_ClearSound();

    level_exit = 0;
    level_exit_counter = 0;
    stop_main_car = 0;
    collide_dim_sums = 0;
    dimsumhit_1 = 0;
    dimsumhit_2 = 0;
    frames_used = 0;
    nodraw = 0;
    frames_done = 0;
    framecompensation = 1;
    force_rate = 0;
    anim_reset = 1;
    anim_stop_pos = -1.0f;
    anim_spd_for_scene_n = 0.0f;
    anim_pos_for_scene_n = 0.0f;
    if (SS_game_state == INGAME_NORMAL) {
        over2_1stentry = 1;
    }
    moveallowed = 1;
    demo_clock = 0;
    game_time = 0;
    game_collides_hit = 0;
    game_cars_hit = 0;
    replay_cam_time = 6000;
    no_player_control = 0;
    no_player_movement = 0;
    arrow_group = 0;
    disallow_pad = 0;
    get_out_timer = 0;
    on_foot_now = 0;

    y_pos_of_bar = 0;
    y_tv_scroll = 0;
    y_scroll = 0;
    index_to_height = 0;
    small_motor = 0;
    big_motor = 0;
    big_motor_countdown = 0;
    small_motor2 = 0;
    big_motor2 = 0;
    big_motor_countdown2 = 0;
    INGAME_ResetAnalogPadState();

    rand_point = stored_rand;
    switch (city_level) {
    case CITY_I2L:
    default:
        world_base_y = -30.0f;
        break;
    case CITY_A2G:
        world_base_y = -12.0f;
        break;
    }

    CAMERA_Init();
    CAMERA_StartUp();

    pause_musvol = options[3].value;
    pause_sfxvol = options[4].value;
    able_to_pause = 1;

    overlay_gfx = 0;

    OVERLAYS_clearmessages();
    DRAW_setup_collidables_onmap();
    DRIVER_Reset();
    do_we_call_camera_general_fnt = 1;
    filter_type = NO_FILTER;
    if (MULTI_player_1_vehicle != FRONTEND_car_menu_option && TWO_PLAYER == 0) {
        if (FRONTEND_car_menu_option < 17) {
            CAR_cars_to_load[FRONTEND_car_menu_option] = 3;
        }
        if (MULTI_player_1_vehicle < 17 && CAR_Mission_cars_to_preserve[MULTI_player_1_vehicle] == 0) {
            CAR_cars_to_load[MULTI_player_1_vehicle] = 4;
        }
        for (i = 0; i < 17; i++) {
            if (CAR_Mission_cars_to_preserve[i] & 1) {
                CAR_cars_to_load[i] = 7;
            }
        }
        CAR_Release_Player_Cars();
        CAR_Init_Player_Car(2, 13478216);    // the size of multi_scene_buffer
        MULTI_player_1_vehicle = FRONTEND_car_menu_option;
    }

    GLOBAL_GRAVITY = -6.5f;
    if (cheats[CHEAT_HIGH_GRAVITY].activated == 1) {
        GLOBAL_GRAVITY = -15.0f;
    }
    if (cheats[CHEAT_LOW_GRAVITY].activated == 1) {
        GLOBAL_GRAVITY = -4.0f;
    }

    paused = 0;
    pausedby = 0;
    pause_stage = 0;
    SS_cmode = 1;

    SS_clock = 0;
    game_clock = 0;
    timer = 0;
    if (TWO_PLAYER == 0) {
        new_camera_view = FLOAT_CAM_LOW;
    } else {
        new_camera_view = TWO_PLAYER_CAMERA2;
    }
    city_level = backup_city_level;

    for (g = 0; g < 74; g++) {
        if (collide_draw_distance[g]) {
            for (k = 1; k <= control_object[g].end_animating_object; k++) {
                control_object[g].special_obj[k].special->instance->anim->ltime = 0.0f;
            }
        }
    }
    VEH_reset_stuff();

    stop_game_clock = 1;

    YAKUZA_init();
    SCRIPT_restart(1);
    SCRIPT_main();
    PEDEST_init();
    PEDEST_restart();
    CAMERA_RestoreCameraPointers();

    CAR_Init_A_Vehicle_Structure(&vehicle[1], 0, &temp_pos, &temp_rot, 0.0f);

    if (TWO_PLAYER) {
        MULTI_Init();
    }

    Wreckless_Sound.Car.Manual_Upkeep.play_car_screech = 0;
    Wreckless_Sound.Car2.Manual_Upkeep.play_car_screech = 0;
    Wreckless_Sound.Car3.Manual_Upkeep.play_car_screech = 0;

    for (i = 0; i < 100; i++) {
        CAR_From_Forces_Move_and_Collide_Car(&vehicle[0]);
        CAR_Calculate_Car_Forces_And_Position_Wheels(&vehicle[0]);
        vehicle[0].linear_velocity.x = 0.0f;
        vehicle[0].linear_velocity.y = 0.0f;
        vehicle[0].linear_velocity.z = 0.0f;
    }

    vehicle[0].safe_points[1].x = vehicle[0].pos.x;
    vehicle[0].safe_points[1].y = vehicle[0].pos.y;
    vehicle[0].safe_points[1].z = vehicle[0].pos.z;
    vehicle[0].safe_rots[1] = vehicle[0].rot.y;
    vehicle[0].safe_points[0].x = vehicle[0].pos.x;
    vehicle[0].safe_points[0].y = vehicle[0].pos.y;
    vehicle[0].safe_points[0].z = vehicle[0].pos.z;
    vehicle[0].safe_rots[0] = vehicle[0].rot.y;
    vehicle[0].lchk_y = vehicle[0].pos.y;

    camera_1.pos = camera_starting_position;
    camera_1.rot = camera_starting_rotation;
    ideal_camera[0] = camera_1.pos.x;
    ideal_camera[1] = camera_1.pos.y;
    ideal_camera[2] = camera_1.pos.z;
    ideal_camera[3] = camera_1.rot.x;
    ideal_camera[4] = camera_1.rot.y;
    ideal_camera[5] = camera_1.rot.z;
    for (i = 0; i < 20; i++) {
        CAMERA_General(new_camera_view);
    }

    PEDEST_activeinnerrange = 64.0f;
    for (i = 0; i < 250; i++) {
        pedvehicle.x = vehicle[0].pos.x;
        pedvehicle.y = vehicle[0].pos.y;
        pedvehicle.z = vehicle[0].pos.z;
        pedvehicle.xvel = vehicle[0].linear_velocity.x;
        pedvehicle.zvel = vehicle[0].linear_velocity.z;
        PEDEST_main();
    }
    PEDEST_activeinnerrange = 320.0f;

    camera_clock = 0;

    if (collides_already_loaded == 0) {
        load_collidable_datafile();
    }

    if (city_level == CITY_I2L) {
        number_of_terrain_pieces_in_city = 51;
    } else if (city_level == CITY_A2G) {
        number_of_terrain_pieces_in_city = 84;
    } else if (city_level == CITY_S2S) {
        number_of_terrain_pieces_in_city = 1;
    } else if (city_level == CITY_O2O) {
        number_of_terrain_pieces_in_city = 1;
    } else if (city_level == CITY_N2N) {
        number_of_terrain_pieces_in_city = 10;
    } else if (city_level == CITY_P2P) {
        number_of_terrain_pieces_in_city = 1;
    } else if (city_level == CITY_R2U) {
        number_of_terrain_pieces_in_city = 54;
    } else if (city_level == CITY_M2U) {
        number_of_terrain_pieces_in_city = 89;
    }

    camera_2.pos.x = 0.0f;
    camera_2.pos.y = 0.0f;
    camera_2.pos.z = 0.0f;

    if (cheats[CHEAT_UNISUAL_CAMERA].activated == 1) {
        camera_1.nu_camera->fov = 1.5f;
    } else {
        camera_1.nu_camera->fov = 0.75f;
    }
}

/*
================
INGAME_ResetAnalogPadState

Forgets how the left stick and its button stood for the pause menu
================
*/
void INGAME_ResetAnalogPadState(void)
{
    move_up2 = 0;
    old_x_analog_left2 = 0;
    move_down2 = 0;
    old_x_analog_right2 = 0;
    move_left2 = 0;
    old_y_analog_up2 = 0;
    move_right2 = 0;
    old_y_analog_down2 = 0;
    l3_button2 = 0;
    old_l3_button2 = 0;
}
