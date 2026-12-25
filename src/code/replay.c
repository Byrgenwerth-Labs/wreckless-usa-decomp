// replay.c -- records the first player's pad so that a mission can be shown again, plays such a recording
// back, and loads the one of a demo

#include "common.h"

int frame_count_for_pad_recording = 0;
PAD_RECORD_TYPE pad_recording[18000];
unsigned char last_padvals[4];
int replay_rand;
char replay_cheats[NUMBER_OF_CHEATS];
char saved_cheats[NUMBER_OF_CHEATS];

/*
================
REPLAY_Prepare_For_New_Recording

Empties the recording. The left stick's vertical value and the checksum keep what they held.
================
*/
void REPLAY_Prepare_For_New_Recording(void)
{
    int i;

    for (i = 0; i < 18000; i++) {
        pad_recording[i].accelerate = 0;
        pad_recording[i].reverse = 0;
        pad_recording[i].adrenaline = 0;
        pad_recording[i].left_analog = 0;
        pad_recording[i].rocket = 0;
        pad_recording[i].brake = 0;
        pad_recording[i].camera_used = 0;
    }

    last_padvals[0] = 0;
    last_padvals[1] = 0;
    last_padvals[2] = 0;
    last_padvals[3] = 0;

    frame_count_for_pad_recording = 0;
}

// how much a value of the pad may change in a frame: dif_table has, for each difference from -124 to 128 in steps of 4,
// the place of the change in dif_table_adj that comes near it
char dif_table[] = {
    14, 14, 14, 14, 14, 14, 14, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 10, 10, 10, 10, 8, 8, 8, 8, 6, 6, 6, 3, 3,
    2, 0, 1, 3, 3, 5, 5, 7, 7, 9, 9, 9, 11, 11, 11, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 15, 15, 15, 15, 15,
    15, 15, 15
};

char dif_table_adj[] = { 0, 4, -4, 8, -8, 16, -16, 24, -32, 32, -48, 48, -64, 64, -128, 127 };

u_char replay_level = 255;

u_char replay_car = 0;

/*
================
save_cheats

Remembers which cheats are switched on, for restore_cheats
================
*/
void save_cheats(void)
{
    int i;

    for (i = 0; i < NUMBER_OF_CHEATS; i++) {
        saved_cheats[i] = cheats[i].activated;
    }
}

/*
================
restore_cheats

Switches the cheats back to the state that save_cheats remembered
================
*/
void restore_cheats(void)
{
    int i;

    for (i = 0; i < NUMBER_OF_CHEATS; i++) {
        cheats[i].activated = saved_cheats[i];
    }
}

/*
================
REPLAY_record

Writes the pad's values of this frame into the recording, up to 18000 frames; not in a game for two players.
In the first two frames it also notes the level, the car, the random seed and the cheats.

Four of the analogue values may only change by the steps of dif_table_adj from one frame to the next, and the
two shoulder buttons are either off or fully pressed. The result goes back into the pad, so the game itself is
played with the values that a replay will have. The checksum is made from the player's position.
================
*/
void REPLAY_record(void)
{
    int dif;
    int val;
    int chk;

    if (TWO_PLAYER) {
        return;
    }

    if (SS_clock < 2) {
        replay_level = current_level;
        replay_car = FRONTEND_car_menu_option;
        replay_rand = stored_rand;
        for (dif = 0; dif < NUMBER_OF_CHEATS; dif++) {
            replay_cheats[dif] = cheats[dif].activated;
        }
    }

    if (SS_clock < 18000) {
        dif = pad0->r_algpad_d - last_padvals[0];
        if (dif < -124) {
            dif = -124;
        }
        if (dif > 128) {
            dif = 128;
        }
        dif = (dif + 124) / 4;
        val = dif_table_adj[dif_table[dif]];

        val += last_padvals[0];
        if (val < 0) {
            val = 0;
        }
        if (val > 255) {
            val = 255;
        }
        pad0->r_algpad_d = val;
        last_padvals[0] = val;

        dif = pad0->r_algpad_l - last_padvals[1];
        if (dif < -124) {
            dif = -124;
        }
        if (dif > 128) {
            dif = 128;
        }
        dif = (dif + 124) / 4;
        val = dif_table_adj[dif_table[dif]];

        val += last_padvals[1];
        if (val < 0) {
            val = 0;
        }
        if (val > 255) {
            val = 255;
        }
        pad0->r_algpad_l = val;
        last_padvals[1] = val;

        dif = pad0->l_algpad_d - last_padvals[2];
        if (dif < -124) {
            dif = -124;
        }
        if (dif > 128) {
            dif = 128;
        }
        dif = (dif + 124) / 4;
        val = dif_table_adj[dif_table[dif]];

        val += last_padvals[2];
        if (val < 0) {
            val = 0;
        }
        if (val > 255) {
            val = 255;
        }
        pad0->l_algpad_d = val;
        last_padvals[2] = val;

        dif = pad0->l_alg_x - last_padvals[3];
        if (dif < -124) {
            dif = -124;
        }
        if (dif > 128) {
            dif = 128;
        }
        dif = (dif + 124) / 4;
        val = dif_table_adj[dif_table[dif]];

        val += last_padvals[3];
        if (val < 0) {
            val = 0;
        }
        if (val > 255) {
            val = 255;
        }
        pad0->l_alg_x = val;
        last_padvals[3] = val;

        if (pad0->r1_alg >= 24) {
            pad0->r1_alg = 128;
        } else {
            pad0->r1_alg = 0;
        }

        if (pad0->l1_alg >= 24) {
            pad0->l1_alg = 128;
        } else {
            pad0->l1_alg = 0;
        }

        chk = ((int) (vehicle[0].pos.x * 10000.0f) ^ (int) (vehicle[0].pos.z * 10000.0f)) & 0x3F;

        pad_recording[SS_clock].accelerate = pad0->r_algpad_d;
        pad_recording[SS_clock].reverse = pad0->r_algpad_l;
        pad_recording[SS_clock].brake = pad0->r_algpad_u;
        pad_recording[SS_clock].left_analog = pad0->l_alg_x;
        pad_recording[SS_clock].chef = pad0->l_alg_y;
        pad_recording[SS_clock].camera_used = new_camera_view;

        pad_recording[SS_clock].rocket = 0;
        pad_recording[SS_clock].adrenaline = 0;
        if (pad0->l1_alg) {
            pad_recording[SS_clock].rocket = 1;
        }
        if (pad0->r1_alg) {
            pad_recording[SS_clock].adrenaline = 1;
        }
        pad_recording[SS_clock].checksum = chk;

        if (game_status == GAMESTATUS_RUNNING) {
            frame_count_for_pad_recording = SS_clock;
        }
    }
}

/*
================
REPLAY_playback

Puts the recorded values of this frame into the pad. When the recording is over, or the player's position no
longer has the recorded checksum, a demo leaves the level and a replay ends the game.
================
*/
void REPLAY_playback(void)
{
    int chk;

    if (game_status != GAMESTATUS_RUNNING) {
        return;
    }

    chk = ((int) (vehicle[0].pos.x * 10000.0f) ^ (int) (vehicle[0].pos.z * 10000.0f)) & 0x3F;

    if (frame_count_for_pad_recording < SS_clock || chk != pad_recording[SS_clock].checksum) {
        if (demo_mode) {
            demo_mode = 4;
            INGAME_exit_level();
        } else {
            game_status = GAMESTATUS_FAILED;
            game_exit_counter = 0;
            paused = 0;
            pausedby = 0;
            moveallowed = 0;
            pause_stage = 0;
            disallow_pad = 2;
            norms_lets_goto_replay_mode = 0;
        }
    }

    pad0->r_algpad_d = pad_recording[SS_clock].accelerate;
    pad0->r_algpad_l = pad_recording[SS_clock].reverse;
    pad0->r_algpad_u = pad_recording[SS_clock].brake;
    pad0->l_alg_x = pad_recording[SS_clock].left_analog;
    pad0->l_alg_y = pad_recording[SS_clock].chef;
    pad0->l1_alg = 0;
    pad0->r1_alg = 0;
    if (pad_recording[SS_clock].rocket) {
        pad0->l1_alg = 128;
    }
    if (pad_recording[SS_clock].adrenaline) {
        pad0->r1_alg = 128;
    }

    new_camera_view = pad_recording[SS_clock].camera_used;
}

/*
================
REPLAY_load_data_for_demo

Loads the recording of a demo, the script's name with the ending .dem in the folder DEMODAT, and sets the
level, the car, the random seed and the cheats to those of the recording
================
*/
void REPLAY_load_data_for_demo(void)
{
    int i;
    NUFILE file;
    unsigned char *bptr;
    int length;
    char fname[64];

    last_padvals[0] = 0;
    last_padvals[1] = 0;
    last_padvals[2] = 0;
    last_padvals[3] = 0;

    REPLAY_Prepare_For_New_Recording();
    NuStrCpy(fname, script_filename);
    NuStrCat(fname, ".dem");
    fname[0] = 'D';
    fname[1] = 'E';
    fname[2] = 'M';
    fname[3] = 'O';
    fname[4] = 'D';
    fname[5] = 'A';
    fname[6] = 'T';
    file = NuFileOpen(fname, NUFILE_READ);
    if (file == 0) {
        printf("NuFileOpen failed.\n");
    } else {
        bptr = (unsigned char *) &frame_count_for_pad_recording;
        length = sizeof(frame_count_for_pad_recording);
        NuFileRead(file, bptr, length);
        bptr = (unsigned char *) &replay_rand;
        length = sizeof(replay_rand);
        NuFileRead(file, bptr, length);
        bptr = (unsigned char *) replay_cheats;
        length = sizeof(replay_cheats);
        NuFileRead(file, bptr, length);
        bptr = (unsigned char *) pad_recording;
        length = frame_count_for_pad_recording * sizeof(PAD_RECORD_TYPE);
        NuFileRead(file, bptr, length);

        NuFileClose(file);
    }

    for (i = 0; i < NUMBER_OF_CHEATS; i++) {
        cheats[i].activated = replay_cheats[i];
    }

    replay_level = current_level;
    replay_car = FRONTEND_car_menu_option;
    stored_rand = replay_rand;
}
