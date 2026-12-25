// SS_MPEG.c -- plays the movies

#include "common.h"

int Min_TimeOut = 5000;
int MPEG_temp_stack;
int *MPEG_temp_stack_ptr;

/*
================
SS_VideoControlHandler

nu2 calls it while a movie plays. Start ends the movie, but only after as many calls as Min_TimeOut was set
to.
================
*/
int SS_VideoControlHandler(NUPLAYVIDEOINFO *vi)
{
    Min_TimeOut = Min_TimeOut > 0 ? Min_TimeOut - 1 : 0;
    NuPs2ReadPad(pad0);

    if (Min_TimeOut <= 0 && (pad0->paddata_db & SCE_PADstart)) {
        return NUPLAYVIDEO_QUIT;
    }
    return NUPLAYVIDEO_OK;
}

/*
================
SS_PlayMPEG

Plays a movie, then shows the loading picture of the mission for 50 frames if a level or the front end is
loaded next. With two players or in the demo both are left out. The two pointers are for nu2's player and may be
NULL. Always returns 0.
================
*/
int SS_PlayMPEG(char *name, VARIPTR *start_of_buffer, VARIPTR *end_of_buffer)
{
    int j;
    int main_thread_id;

    Min_TimeOut = 3000;
    printf("filename 3 = %s\n", name);
    SNDMAN_ClearSound();

    NuDatSet(NULL);
    NuPs2DisableAutoScreenSwap();

    FONT_render_stored_letters();
    NuRndrEndScene();
    NuRndrSwapScreen(-1);

    if (player_count < 2 && demo_mode == 0) {
        main_thread_id = GetThreadId();
        ChangeThreadPriority(main_thread_id, 1);
        NuPlayVideo(name, SS_VideoControlHandler, start_of_buffer, end_of_buffer);
        ChangeThreadPriority(main_thread_id, 10);
        if (SS_game_state == LOAD_THREAD_LOAD || SS_game_state == FIRST_LOAD_FRONT_END
                || SS_game_state == RETURN_FRONTEND || SS_game_state == RELOAD_FRONTEND) {
            NuRndrBeginScene(-1);
            NuRndrClear(0x300, 0, 1.0f);
            NuRndrEndScene();
            NuRndrSwapScreen(-1);
            NuRndrBeginScene(-1);
            NuRndrClear(0x300, 0, 1.0f);
            NuRndrEndScene();
            NuRndrSwapScreen(-1);

            for (j = 0; j < 50; j++) {
                NuRndrBeginScene(-1);
                if (SS_game_state != FIRST_LOAD_FRONT_END) {
                    if (SNDMAN_Mission_Level < 10 || (SNDMAN_Mission_Level >= 20 && SNDMAN_Mission_Level < 30)) {
                        SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioA_Load);
                    } else {
                        SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioB_Load);
                    }
                } else {
                    SS_NuRndrRect2di(160 * 16, 64 * 16, 512 * 16, 128 * 16, 0xFF808080, ScenarioB_Load);
                }
                NuRndrEndScene();
                NuRndrSwapScreen(-1);
            }
            NuPs2EnableAutoScreenSwap();
        }
    }

    NuRndrBeginScene(-1);
    NuRndrClear(0x300, 0, 1.0f);

    NuDatSet(GameDatFile);

    return 0;
}
