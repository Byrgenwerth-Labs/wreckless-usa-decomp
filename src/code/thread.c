// thread.c -- counts the vertical blanks, and holds the thread that was to load parts of the city during the
// game. Nothing in this release starts that thread

#include "common.h"

short THREAD_ThreadStatus = THREAD_OFF;
int Frame_Count = 0;    // vertical blanks since the game started
int loading_count = 0;
THREAD_DATA_TYPE THREAD_PositionList[4];    // the points near which another part of the city is needed
THREAD_Struct THREAD_ThreadStruct;
// what is in memory of each part of the city; NULL if it isn't loaded
NUGSCENE *THREAD_LoadedScenaryInfo[MAX_SCENARY_PIECES];
short *THREAD_LoadedCollisionLayer[MAX_SCENARY_PIECES];
short backup_city_level;
THREAD_DATA_TYPE THREAD_current_best;
int main_thread_id;
int read_thread_id;
char read_thread_stack[65536];
int *VBlankStartHandler_id;
NUINTHANDLER VBlankStartHandler_struct;
int ReadEndSema;
int MainSema;
void (*thread_function)();

/*
================
VBlankStartHandler

Runs at the start of every vertical blank: counts it, and swaps the screens when si_nodraw is set.
================
*/
void VBlankStartHandler(void)
{
    Frame_Count++;

    if (si_nodraw) {
        NuPs2ScreenSwap(1);
    }
    ExitHandler();
}

/*
================
THREAD_Load

Fills THREAD_PositionList with the first two points of each of the bridge's two splines. The scene is only
loaded for these points, twice. When it can't be loaded, the function ends without freeing the buffer.
================
*/
void THREAD_Load(void)
{
    char *TempBuffer;
    VARIPTR Ptr_to_Buffer;
    NUGSCENE *spline_scene;
    NUGSPLINE *SplineData;
    NUVEC *point;

    TempBuffer = NuMemAllocFn(1000000, "code/thread.c", 120);
    Ptr_to_Buffer.voidptr = TempBuffer;
    // the second argument is the end of the buffer, as nu2's union of pointers
    spline_scene =
            NuGScnRead(&Ptr_to_Buffer, (VARIPTR) (void *) (TempBuffer + 1000000), "SCENE\\WREK\\WORLD\\BRIDGE1.GSC");

    if (!spline_scene) {
        printf("MULTI_THREAD: Unable to load scene SCENE\\WREK\\WORLD\\BRIDGE1.GSC\n");
        return;
    }

    // the first two points of the spline from the bridge to A2G
    SplineData = NuSplineFind(spline_scene, "Br1_A2G");
    point = (NUVEC *) SplineData->pts;
    THREAD_PositionList[0].Position = *point;
    THREAD_PositionList[0].Major_Scene = A2G;
    THREAD_PositionList[0].Minor_Scene = BRIDGE1;
    THREAD_PositionList[0].Terrain_Layer = A2G;
    point++;
    THREAD_PositionList[1].Position = *point;
    THREAD_PositionList[1].Major_Scene = A2G;
    THREAD_PositionList[1].Minor_Scene = BRIDGE1;
    THREAD_PositionList[1].Terrain_Layer = BRIDGE1;
    NuGScnRemove(spline_scene);

    Ptr_to_Buffer.voidptr = TempBuffer;
    spline_scene =
            NuGScnRead(&Ptr_to_Buffer, (VARIPTR) (void *) (TempBuffer + 1000000), "SCENE\\WREK\\WORLD\\BRIDGE1.GSC");

    if (!spline_scene) {
        printf("MULTI_THREAD: Unable to load scene SCENE\\WREK\\WORLD\\BRIDGE1.GSC");
        return;
    }

    // the first two points of the spline from the bridge to I2L
    SplineData = NuSplineFind(spline_scene, "Br1_I2L");
    point = (NUVEC *) SplineData->pts;
    THREAD_PositionList[2].Position = *point;
    THREAD_PositionList[2].Major_Scene = I2L;
    THREAD_PositionList[2].Minor_Scene = BRIDGE1;
    THREAD_PositionList[2].Terrain_Layer = I2L;
    point++;
    THREAD_PositionList[3].Position = *point;
    THREAD_PositionList[3].Major_Scene = I2L;
    THREAD_PositionList[3].Minor_Scene = BRIDGE1;
    THREAD_PositionList[3].Terrain_Layer = BRIDGE1;
    NuGScnRemove(spline_scene);
    NuMemFreeFn(TempBuffer, "code/thread.c", 166);
    return;
}

/*
================
THREAD_Init

Starts the counting of vertical blanks.
================
*/
void THREAD_Init(void)
{
    THREAD_Start();
}

/*
================
THREAD_Start

Shows one empty picture, then installs VBlankStartHandler.
================
*/
void THREAD_Start(void)
{
    if (NuRndrBeginScene(-1)) {
        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    }
    VBlankStartHandler_struct.func = VBlankStartHandler;
    VBlankStartHandler_struct.pri = 1;
    NuIntAddVBlankS(&VBlankStartHandler_struct);
}

/*
================
THREAD_AfterRndrLoop

Lets the reading thread run once and waits until it gives the main thread back. Returns 1 then, 2 when that
thread has ended, and 0 when threads aren't in use.
================
*/
int THREAD_AfterRndrLoop(void)
{
    struct SemaParam sp;    // filled in, but not used

    sp.initCount = 0;
    sp.maxCount = 1;
    sp.currentCount = 0;

    if (THREAD_ThreadStatus == THREAD_ON) {
        if (PollSema(ReadEndSema) != ReadEndSema) {
            ResumeThread(read_thread_id);
            WaitSema(MainSema);
            return 1;
        } else {
            return 2;
        }
    }

    return 0;
}

/*
================
THREAD_Destroy

Deletes both semaphores and takes the interrupt handler out with NuIntRemVBlankE, though THREAD_Start put it
in with NuIntAddVBlankS.
================
*/
void THREAD_Destroy(void)
{
    DeleteSema(MainSema);
    DeleteSema(ReadEndSema);
    NuIntRemVBlankE(&VBlankStartHandler_struct);
    printf("THREAD DESTROYED\n");
}

/*
================
CreateStartThread

Creates a thread with this program's $gp and starts it with arg. Returns its number, which read_thread_id
keeps as well.
================
*/
int CreateStartThread(void (*entry)(), void *stack, int stacksize, int prio, void *arg)
{
    struct ThreadParam tp;

    tp.entry = entry;
    tp.stack = stack;
    tp.stackSize = stacksize;
    tp.initPriority = prio;
    tp.gpReg = &_gp;
    read_thread_id = CreateThread(&tp);
    StartThread(read_thread_id, arg);
    return read_thread_id;
}

/*
================
ReadThread

The body of the reading thread. It looks again and again for what THREAD_ThreadStruct asks for: the whole
game, the part of the city at the start of a level, or the part nearest to the current position. The loop
never ends, so what stands behind it isn't reached. LOAD_Load_Ingame_Streamed_Scene, which would load the
parts, is empty in this release.
================
*/
void ReadThread(void *p)
{
    int closest_point_index;
    int current_index = 0;
    NUVEC temp_vec;
    float modulus;
    float nearest = 100000.0f;
    THREAD_DATA_TYPE *temp_PositionList;
    THREAD_DATA_TYPE *old_best = THREAD_PositionList;    // not used

    do {
        // in each of these requests 1 is asked for, 2 is under way and 3 is done
        if (THREAD_ThreadStruct.Load_FE == 1) {
            THREAD_ThreadStruct.Load_FE = 2;
            THREAD_ThreadStruct.Load_FE = 3;
        }

        if (THREAD_ThreadStruct.Load_Main_Game == 1) {
            printf("Started to load main game!\n");
            THREAD_ThreadStruct.Load_Main_Game = 2;
            LOAD_Release_Frontend_Specific();
            LOAD_Load_Ingame_Specific();
            THREAD_ThreadStruct.Load_Main_Game = 3;
            printf("Finished loading main game!\n");
        }

        // back to the start of the level: load the part of the city around it
        if (THREAD_ThreadStruct.Re_Load == 1) {
            int i;

            switch (city_level) {
            case CITY_A2G:
                THREAD_ThreadStruct.old_index = 0;
                THREAD_current_best = THREAD_PositionList[THREAD_ThreadStruct.old_index];
                break;
            case CITY_I2L:
                THREAD_ThreadStruct.old_index = 2;
                THREAD_current_best = THREAD_PositionList[THREAD_ThreadStruct.old_index];
                break;
            }

            THREAD_ThreadStruct.Re_Load = 2;

            if (!THREAD_LoadedCollisionLayer[THREAD_current_best.Terrain_Layer]) {
                printf("loading new terrain layer %d!\n", THREAD_current_best.Terrain_Layer);
                for (i = 0; i < MAX_SCENARY_PIECES; i++) {
                    THREAD_LoadedCollisionLayer[i] = NULL;
                }
                LOAD_Load_Ingame_Streamed_Scene(TERRAIN_LAYER, THREAD_current_best.Terrain_Layer);
            }
            if (!THREAD_LoadedScenaryInfo[THREAD_current_best.Major_Scene]) {
                for (i = 0; i < MAX_SCENARY_PIECES; i++) {
                    THREAD_LoadedScenaryInfo[i] = NULL;
                }
                THREAD_ThreadStruct.Dont_show_major_scene = 1;
                printf("TIME TO LOAD IN THE NEXT MAJOR SCENE\n");
                LOAD_Load_Ingame_Streamed_Scene(MAJOR_SCENE, THREAD_current_best.Major_Scene);
                printf("NEXT MAJOR SCENE LOADED\n");
                THREAD_ThreadStruct.Dont_show_major_scene = 0;
            }
            THREAD_ThreadStruct.Re_Load = 3;
        }

        // during the game: find the nearest point and load what belongs to it
        if (THREAD_ThreadStruct.Load_Always_Load == 1) {
            if (debug_menu[DM_DEBUG_LOAD_SCENE].value == 1) {
                NUGSCENE *load_scene_ptr;
                char *load_temp_buffer;
                VARIPTR load_pointer_to_scene;

                THREAD_ThreadStruct.Debug_Frame_Count = 0;
                load_temp_buffer = NuMemAllocFn(12000000, "code/thread.c", 391);
                load_pointer_to_scene.voidptr = load_temp_buffer;
                load_scene_ptr =
                        NuGScnRead(&load_pointer_to_scene, (VARIPTR) (void *) (load_temp_buffer + 12000000),
                        "SCENE\\WREK\\WORLD\\4WED500.gsc");

                printf("\n\n**********\n**\n** THREAD: SCENE TOOK: %d FRAMES TO LOAD\n**\n**********\n\n",
                        THREAD_ThreadStruct.Debug_Frame_Count);
                NuGScnRemove(load_scene_ptr);
                NuMemFreeFn(load_temp_buffer, "code/thread.c", 398);
            }

            temp_PositionList = THREAD_PositionList;
            nearest = 10000000.0f;
            current_index = -1;
            for (closest_point_index = 0; closest_point_index < 4; closest_point_index++) {
                // only points that share the scene or the terrain with the last one, and that one itself
                if ((temp_PositionList->Terrain_Layer
                                == THREAD_PositionList[THREAD_ThreadStruct.old_index].Terrain_Layer
                        && temp_PositionList->Major_Scene
                                != THREAD_PositionList[THREAD_ThreadStruct.old_index].Major_Scene)
                        || (temp_PositionList->Major_Scene
                                == THREAD_PositionList[THREAD_ThreadStruct.old_index].Major_Scene
                        && temp_PositionList->Terrain_Layer
                                != THREAD_PositionList[THREAD_ThreadStruct.old_index].Terrain_Layer)
                        || temp_PositionList == &THREAD_PositionList[THREAD_ThreadStruct.old_index]) {
                    temp_vec.x = temp_PositionList->Position.x - THREAD_ThreadStruct.Current_Position->x;
                    temp_vec.y = temp_PositionList->Position.y - THREAD_ThreadStruct.Current_Position->y;
                    temp_vec.z = temp_PositionList->Position.z - THREAD_ThreadStruct.Current_Position->z;
                    modulus = NuFsqrt(temp_vec.x * temp_vec.x + temp_vec.y * temp_vec.y + temp_vec.z * temp_vec.z);
                    if (modulus < nearest) {
                        THREAD_current_best = *temp_PositionList;
                        nearest = modulus;
                        current_index = closest_point_index;
                    }
                }
                temp_PositionList++;
            }

            if (current_index != -1) {
                THREAD_ThreadStruct.Load_Always_Load = 2;
                THREAD_ThreadStruct.old_index = current_index;
                THREAD_ThreadStruct.Closest_Point = THREAD_current_best.Position;

                if (nearest < 1500.0f && THREAD_current_best.Terrain_Layer < BRIDGE1) {
                    THREAD_ThreadStruct.Dont_show_minor_scene = 0;
                } else if (nearest > 1500.0f && THREAD_current_best.Terrain_Layer < BRIDGE1) {
                    THREAD_ThreadStruct.Dont_show_minor_scene = 1;
                } else if (THREAD_current_best.Terrain_Layer >= BRIDGE1) {
                    THREAD_ThreadStruct.Dont_show_minor_scene = 0;
                }
                if (!THREAD_LoadedCollisionLayer[THREAD_current_best.Terrain_Layer]) {
                    int i;

                    printf("loading new terrain layer %d!\n", THREAD_current_best.Terrain_Layer);
                    for (i = 0; i < MAX_SCENARY_PIECES; i++) {
                        THREAD_LoadedCollisionLayer[i] = NULL;
                    }
                    LOAD_Load_Ingame_Streamed_Scene(TERRAIN_LAYER, THREAD_current_best.Terrain_Layer);
                } else {
                    // nothing under this test in the release
                }

                if (!THREAD_LoadedScenaryInfo[THREAD_current_best.Major_Scene]) {
                    int i;

                    for (i = 0; i < MAX_SCENARY_PIECES; i++) {
                        THREAD_LoadedScenaryInfo[i] = NULL;
                    }
                    THREAD_ThreadStruct.Dont_show_major_scene = 1;
                    printf("TIME TO LOAD IN THE NEXT MAJOR SCENE\n");
                    LOAD_Load_Ingame_Streamed_Scene(MAJOR_SCENE, THREAD_current_best.Major_Scene);
                    printf("NEXT MAJOR SCENE LOADED\n");
                    THREAD_ThreadStruct.Dont_show_major_scene = 0;
                } else {
                    // nothing under this test in the release
                }

                if (!THREAD_LoadedScenaryInfo[THREAD_current_best.Minor_Scene] && nearest < 2000.0f) {
                    // nothing under this test in the release
                } else {
                    // nothing under this test in the release
                }
            }

            THREAD_ThreadStruct.Load_Always_Load = 3;
        }
    } while (1);
    SignalSema(ReadEndSema);
    ExitDeleteThread();
}
