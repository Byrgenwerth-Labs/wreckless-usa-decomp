// enviro.c -- the materials that take their picture from the screen, for reflections on the car

#include "common.h"

float car_alpha1;
float car_alpha2;
NUMTL *Shared_Material_Array[3];

/*
================
ENVIRO_Init

Creates the materials that take their picture from the screen, and puts the one for the car into
Shared_Material_Array. guess: nu2 uses the materials of nurndr_forced_mtl_table in place of a model's own.
================
*/
void ENVIRO_Init(void)
{
    // guess: tid -1 is the picture that is being drawn, -3 the one that is shown
    materials[MAT_ENV_SCREEN] = NuMtlCreate(1);
    materials[MAT_ENV_SCREEN]->tid = -1;
    materials[MAT_ENV_SCREEN]->attrib.zmode = PS2_ZMODE_DISABLED;
    materials[MAT_ENV_SCREEN]->attrib.utc = 1;
    materials[MAT_ENV_SCREEN]->attrib.vtc = 1;
    materials[MAT_ENV_SCREEN]->attrib.filter = 2;
    NuMtlUpdate(materials[MAT_ENV_SCREEN]);

    materials[MAT_ENV_SCREEN_FRONT] = NuMtlCreate(1);
    materials[MAT_ENV_SCREEN_FRONT]->attrib.zmode = PS2_ZMODE_DISABLED;
    materials[MAT_ENV_SCREEN_FRONT]->tid = -3;
    materials[MAT_ENV_SCREEN_FRONT]->attrib.alpha = 1;
    materials[MAT_ENV_SCREEN_FRONT]->attrib.utc = 1;
    materials[MAT_ENV_SCREEN_FRONT]->attrib.vtc = 1;
    NuMtlUpdate(materials[MAT_ENV_SCREEN_FRONT]);

    materials[MAT_ENV_CAR_REPLACEMENT] = SS_CreateTBRMaterial(256, 256);
    materials[MAT_ENV_CAR_REPLACEMENT]->attrib.zmode = PS2_ZMODE_CMPUPD;
    materials[MAT_ENV_CAR_REPLACEMENT]->attrib.utc = 1;
    materials[MAT_ENV_CAR_REPLACEMENT]->attrib.vtc = 1;
    materials[MAT_ENV_CAR_REPLACEMENT]->attrib.alpha = 1;
    NuTexDestroy(materials[MAT_ENV_CAR_REPLACEMENT]->tid);
    materials[MAT_ENV_CAR_REPLACEMENT]->tid = -1;
    NuMtlUpdate(materials[MAT_ENV_CAR_REPLACEMENT]);

    materials[MAT_ENV_FILTER_BACK] = SS_CreateTBRTempMaterial(640, 256);
    materials[MAT_ENV_FILTER_BACK]->attrib.zmode = PS2_ZMODE_DISABLED;
    materials[MAT_ENV_FILTER_BACK]->attrib.utc = 1;
    materials[MAT_ENV_FILTER_BACK]->attrib.vtc = 1;
    NuMtlUpdate(materials[MAT_ENV_FILTER_BACK]);

    Shared_Material_Array[1] = materials[MAT_ENV_CAR_REPLACEMENT];
    Shared_Material_Array[2] = materials[MAT_ENV_CAR_REPLACEMENT];
    nurndr_forced_mtl_table = Shared_Material_Array;
}

/*
================
ENVIRO_Create_Texture_From_Screen

Draws the picture of MAT_ENV_SCREEN over the whole texture of MAT_ENV_FILTER_BACK, which is 640 by 256 pixels.
Nothing in this release calls it.
================
*/
void ENVIRO_Create_Texture_From_Screen(void)
{
    NuRndrBeginScene(materials[MAT_ENV_FILTER_BACK]->tid);
    NuRndrClear(0x100, 0, 1.0f);
    NuRndrRectUV2di(0, 0, 640 * 16, 256 * 16, 0.0f, 0.0f, 0.625f, 1.0f, 0x80808080, materials[MAT_ENV_SCREEN]);
    NuRndrEndScene();
}

/*
================
ENVIRO_Create_Texture_To_Include_The_Car

Does the same as ENVIRO_Create_Texture_From_Screen. INGAME_InGame calls it when the car has been drawn, for the
filters TV_SCROLL and FISH_EYE.
================
*/
void ENVIRO_Create_Texture_To_Include_The_Car(void)
{
    NuRndrBeginScene(materials[MAT_ENV_FILTER_BACK]->tid);
    NuRndrClear(0x100, 0, 1.0f);
    NuRndrRectUV2di(0, 0, 640 * 16, 256 * 16, 0.0f, 0.0f, 0.625f, 1.0f, 0x80808080, materials[MAT_ENV_SCREEN]);
    NuRndrEndScene();
}

/*
================
ENVIRO_Destroy

Does nothing. The materials stay.
================
*/
void ENVIRO_Destroy(void)
{
}
