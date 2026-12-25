// debug.c -- numbers of the cars and the camera that can be changed with the pad while the game runs

#include "common.h"

// in the order of the enumeration: which one it is, the value, the name, the step, and the least and greatest value
PARAMETER_TYPE car_params[NUMBER_OF_PARAMETERS] = {
    { CAR_CAR_BOUNCE, 24.2f, "CAR CAR BOUNCE", 0.1f, -500.0f, 500.0f },
    { CAR_CAR_2RADIUS, 10.0f, "CAR CAR 2RADIUS", 0.1f, 0.0f, 500.0f },
    { COLL_SPHERE_APART, 5.0f, "COLL SPHERE APART - not used", 0.1f, 0.0f, 500.0f },
    { CAR_AMBIENT_LIGHT, 0.005f, "*AMBIENT LIGHT ON CAR*", 0.011f, 0.0f, 500.0f },
    { CAR_DIRECTIONAL_LIGHT, 0.0005f, "*DIRECTIONAL LIGHT ON CAR*", 0.011f, 0.0f, 500.0f },
    { LOOK_AHEAD, 0.0f, "LOOK_AHEAD", 1.0f, -5000.0f, 5000.0f },
    { FIELD_OF_VIEW, 1.0f, "FIELD OF VIEW", 0.01f, 0.1f, 3.0f }
};
short car_option;    // the chosen entry of car_params

/*
================
DEBUG_ChangeCarSettings

Shows one entry of car_params with its value. Up and down on the pad choose the entry, left and right change
it.
================
*/
void DEBUG_ChangeCarSettings(void)
{
    int i;

    for (i = 0; i < NUMBER_OF_PARAMETERS; i++) {
        if (car_params[i].check != i) {
            printf("parameter error\n");
        }
    }

    if ((pad0->paddata_db & SCE_PADLup) && car_option) {
        car_option--;
    }
    if ((pad0->paddata_db & SCE_PADLdown) && car_option != NUMBER_OF_PARAMETERS - 1) {
        car_option++;
    }

    NuFntScale(32, 32);
    NuFntMoveAbs(30 * 16, 90 * 16);
    NuFntPrint("%s:     %02f\n", car_params[car_option].name, car_params[car_option].value);
    DEBUG_ChangeValues(car_option);
}

/*
================
DEBUG_ChangeValues

Takes one step off the value of entry car_option while left is held, or adds one while right is held. The limits
are tested before the step, so the value can end one step beyond them.
================
*/
void DEBUG_ChangeValues(int car_option)
{
    if ((pad0->paddata & SCE_PADLleft) && car_params[car_option].value >= car_params[car_option].min) {
        car_params[car_option].value -= car_params[car_option].increment;
    }
    if ((pad0->paddata & SCE_PADLright) && car_params[car_option].value <= car_params[car_option].max) {
        car_params[car_option].value += car_params[car_option].increment;
    }
}
