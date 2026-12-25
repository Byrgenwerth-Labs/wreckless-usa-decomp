// ai_cars.c -- cars driven by the computer; all its functions are empty in this release, and nothing calls them. The
// cars of the game are in veh.c and yakuza.c

#include "common.h"

float distance_to_next_point[20] = { 6.0f };
NUVEC vector_temp;
int ideal_rot_y;
int rot_y;
int ideal_rot_x;
int rot_x;

/*
================
AI_CARS_ResetCars

Does nothing in this release.
================
*/
void AI_CARS_ResetCars(short car_no)
{
}

/*
================
AI_CARS_DrawAICars

Does nothing in this release.
================
*/
void AI_CARS_DrawAICars(void)
{
}

/*
================
AI_CARS_DrawCarViewingCone

Does nothing in this release.
================
*/
void AI_CARS_DrawCarViewingCone(int i)
{
}

/*
================
DRAW_AI_CheckIfOnOneSideOfLine

Always returns 0 in this release.
================
*/
short DRAW_AI_CheckIfOnOneSideOfLine(short x1, short x2, short z1, short z2, short xa, short za)
{
    return 0;
}
