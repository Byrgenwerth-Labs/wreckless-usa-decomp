// shadow.c -- shadows of simple boxes. The box and the space behind it, away from the light, are drawn twice:
// one side takes brightness away and the other gives it back, so that what lies between them stays dark

#include "common.h"

// the lists that SHADOW_RndrPoly draws
enum {
    SHADOW_REMOVE_SHADOW_LIST = 0,
    SHADOW_RESTORE_SHADOW_LIST = 1,
    SHADOW_REMOVE_SHELL_LIST = 2,
    SHADOW_RESTORE_SHELL_LIST = 3
};

// the box that throws a car's shadow. CAR_Draw_Car puts the corners and the matrix of each car into it
SHADOW_Struct MiniShadow = {
    {
        { -4.0f, 6.0f, 9.0f },
        { 4.0f, 6.0f, 9.0f },
        { 4.0f, 6.0f, -8.0f },
        { -4.0f, 6.0f, -8.0f },
        { -4.0f, 0.0f, -8.0f },
        { -4.0f, 0.0f, 9.0f },
        { 4.0f, 0.0f, 9.0f },
        { 4.0f, 0.0f, -8.0f }
    },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
};
// not used
SHADOW_Struct MastShadow = {
    {
        { -2.0f, 12.0f, 2.0f },
        { 2.0f, 12.0f, 2.0f },
        { 2.0f, 12.0f, -2.0f },
        { -2.0f, 12.0f, -2.0f },
        { -2.0f, 6.0f, -2.0f },
        { -2.0f, 6.0f, 2.0f },
        { 2.0f, 6.0f, 2.0f },
        { 2.0f, 6.0f, -2.0f }
    },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }
};
short restore_shadow_vertex_max = 0;
short remove_shadow_vertex_max = 0;
short restore_shell_vertex_max = 0;
short remove_shell_vertex_max = 0;
NUVEC SHADOW_cube_vertices_in_world[8];
NUVEC LightDirection;
NUVEC SHADOW_DebugLightSourceAngle;
NUVEC SHADOW_DebugLightDirection;
float SHADOW_DebugLightSourceHeight;
NUVEC restore_shadow_vertex_list[24];
NUVEC remove_shadow_vertex_list[24];
NUVEC restore_shell_vertex_list[12];
NUVEC remove_shell_vertex_list[12];
NUVEC SHADOW_Cube_Centre;

/*
================
SHADOW_Init

Does nothing
================
*/
void SHADOW_Init(void)
{
}

/*
================
SHADOW_FindNearestPoint

Returns the number (0 to 7) of the box's corner that is nearest to a point
================
*/
int SHADOW_FindNearestPoint(NUVEC *light_source)
{
    float modulus;
    float nearest;
    int i;
    int current_best;
    NUVEC temp_vec;
    NUVEC temp_geom_vec;
    NUVEC *TempShadowVec;

    current_best = 0;

    TempShadowVec = SHADOW_cube_vertices_in_world;
    temp_geom_vec = *TempShadowVec;
    temp_vec.x = light_source->x - temp_geom_vec.x;
    temp_vec.y = light_source->y - temp_geom_vec.y;
    temp_vec.z = light_source->z - temp_geom_vec.z;
    nearest = temp_vec.x * temp_vec.x + temp_vec.y * temp_vec.y + temp_vec.z * temp_vec.z;

    for (i = 0; i < 8; i++) {
        temp_geom_vec = *TempShadowVec;
        temp_vec.x = light_source->x - temp_geom_vec.x;
        temp_vec.y = light_source->y - temp_geom_vec.y;
        temp_vec.z = light_source->z - temp_geom_vec.z;
        modulus = temp_vec.x * temp_vec.x + temp_vec.y * temp_vec.y + temp_vec.z * temp_vec.z;
        if (modulus < nearest) {
            current_best = i;
            nearest = modulus;
        }
        TempShadowVec++;
    }
    return current_best;
}

/*
================
SHADOW_CalcShadow

Adds the wall of the shadow behind the edge from corner a to corner b: it goes to the list that restores
brightness or to the one that removes it, depending on which side of it the camera sees. The camera is
camera_3 in a replay, otherwise camera_1.
================
*/
void SHADOW_CalcShadow(int a, int b)
{
    int i;
    NUVEC block_vertex[4];
    NUVEC centre_of_block;
    NUVEC Normal;
    NUVEC Camera_Vec;
    NUVEC NV1;
    NUVEC NV2;
    float angle;
    NUVEC *TempVec;
    NUVEC *TempVec2;

    block_vertex[0] = SHADOW_cube_vertices_in_world[a];
    block_vertex[1] = SHADOW_cube_vertices_in_world[b];
    block_vertex[2].x = block_vertex[0].x - LightDirection.x;
    block_vertex[2].y = block_vertex[0].y - LightDirection.y;
    block_vertex[2].z = block_vertex[0].z - LightDirection.z;
    block_vertex[3].x = block_vertex[1].x - LightDirection.x;
    block_vertex[3].y = block_vertex[1].y - LightDirection.y;
    block_vertex[3].z = block_vertex[1].z - LightDirection.z;

    NV1.x = block_vertex[1].x - block_vertex[0].x;
    NV1.y = block_vertex[1].y - block_vertex[0].y;
    NV1.z = block_vertex[1].z - block_vertex[0].z;

    NV2.x = block_vertex[2].x - block_vertex[1].x;
    NV2.y = block_vertex[2].y - block_vertex[1].y;
    NV2.z = block_vertex[2].z - block_vertex[1].z;

    NuVecCross(&Normal, &NV1, &NV2);

    centre_of_block.x = (block_vertex[0].x + block_vertex[1].x + block_vertex[2].x + block_vertex[3].x) / 4.0f;
    centre_of_block.y = (block_vertex[0].y + block_vertex[1].y + block_vertex[2].y + block_vertex[3].y) / 4.0f;
    centre_of_block.z = (block_vertex[0].z + block_vertex[1].z + block_vertex[2].z + block_vertex[3].z) / 4.0f;

    if (SS_game_state == INGAME_REPLAY) {
        Camera_Vec.x = centre_of_block.x - camera_3.pos.x;
        Camera_Vec.y = centre_of_block.y - camera_3.pos.y;
        Camera_Vec.z = centre_of_block.z - camera_3.pos.z;
    } else {
        Camera_Vec.x = centre_of_block.x - camera_1.pos.x;
        Camera_Vec.y = centre_of_block.y - camera_1.pos.y;
        Camera_Vec.z = centre_of_block.z - camera_1.pos.z;
    }

    angle = NuVecDot(&Camera_Vec, &Normal);
    if (angle <= 0.0f) {
        TempVec = &restore_shadow_vertex_list[restore_shadow_vertex_max];
        TempVec2 = block_vertex;
        for (i = 0; i < 4; i++) {
            *TempVec = *TempVec2;
            TempVec++;
            TempVec2++;
            restore_shadow_vertex_max++;
        }
        return;
    }

    TempVec = &remove_shadow_vertex_list[remove_shadow_vertex_max];
    TempVec2 = block_vertex;
    for (i = 0; i < 4; i++) {
        *TempVec = *TempVec2;
        TempVec++;
        TempVec2++;
        remove_shadow_vertex_max++;
    }
}

/*
================
SHADOW_CalcShell

Adds one side of the box itself, given by four corners in the order of a triangle strip, to one of the two
lists of sides. The choice is the opposite of the one in SHADOW_CalcShadow.
================
*/
void SHADOW_CalcShell(int pnt1, int pnt2, int pnt3, int pnt4)
{
    NUVEC block_vertex[4];
    NUVEC Camera_Vec;
    NUVEC Normal;
    NUVEC NV1;
    NUVEC NV2;
    NUVEC centre_of_block;
    float angle;
    int i;
    NUVEC *TempVec;
    NUVEC *TempVec2;

    block_vertex[0] = SHADOW_cube_vertices_in_world[pnt1];
    block_vertex[1] = SHADOW_cube_vertices_in_world[pnt2];
    block_vertex[2] = SHADOW_cube_vertices_in_world[pnt3];
    block_vertex[3] = SHADOW_cube_vertices_in_world[pnt4];

    NV1.x = block_vertex[1].x - block_vertex[0].x;
    NV1.y = block_vertex[1].y - block_vertex[0].y;
    NV1.z = block_vertex[1].z - block_vertex[0].z;

    NV2.x = block_vertex[2].x - block_vertex[1].x;
    NV2.y = block_vertex[2].y - block_vertex[1].y;
    NV2.z = block_vertex[2].z - block_vertex[1].z;

    NuVecCross(&Normal, &NV1, &NV2);

    centre_of_block.x = (block_vertex[0].x + block_vertex[1].x + block_vertex[2].x + block_vertex[3].x) / 4.0f;
    centre_of_block.y = (block_vertex[0].y + block_vertex[1].y + block_vertex[2].y + block_vertex[3].y) / 4.0f;
    centre_of_block.z = (block_vertex[0].z + block_vertex[1].z + block_vertex[2].z + block_vertex[3].z) / 4.0f;

    if (SS_game_state == INGAME_REPLAY) {
        Camera_Vec.x = centre_of_block.x - camera_3.pos.x;
        Camera_Vec.y = centre_of_block.y - camera_3.pos.y;
        Camera_Vec.z = centre_of_block.z - camera_3.pos.z;
    } else {
        Camera_Vec.x = centre_of_block.x - camera_1.pos.x;
        Camera_Vec.y = centre_of_block.y - camera_1.pos.y;
        Camera_Vec.z = centre_of_block.z - camera_1.pos.z;
    }

    angle = NuVecDot(&Camera_Vec, &Normal);
    if (angle <= 0.0f) {
        TempVec = &remove_shell_vertex_list[remove_shell_vertex_max];
        TempVec2 = block_vertex;
        for (i = 0; i < 4; i++) {
            *TempVec = *TempVec2;
            TempVec++;
            TempVec2++;
            remove_shell_vertex_max++;
        }
        return;
    }

    TempVec = &restore_shell_vertex_list[restore_shell_vertex_max];
    TempVec2 = block_vertex;
    for (i = 0; i < 4; i++) {
        *TempVec = *TempVec2;
        TempVec++;
        TempVec2++;
        restore_shell_vertex_max++;
    }
}

/*
================
SHADOW_RndrPoly

Draws all four-cornered pieces of one list, one of SHADOW_REMOVE_SHADOW_LIST to SHADOW_RESTORE_SHELL_LIST.
shadow_depth is the opacity.
================
*/
void SHADOW_RndrPoly(short which_vertex_list, int shadow_depth)
{
    NUVTX_TC1 block_vertex[4];
    int i;
    NUVEC *TempVec;

    block_vertex[0].tc[0] = 0.0f;
    block_vertex[0].tc[1] = 0.0f;
    block_vertex[0].diffuse = COLOUR32(0x80, 0x80, 0x80, shadow_depth);
    block_vertex[1].tc[0] = 0.0f;
    block_vertex[1].tc[1] = 0.0f;
    block_vertex[1].diffuse = COLOUR32(0x80, 0x80, 0x80, shadow_depth);
    block_vertex[2].tc[0] = 0.0f;
    block_vertex[2].tc[1] = 0.0f;
    block_vertex[2].diffuse = COLOUR32(0x80, 0x80, 0x80, shadow_depth);
    block_vertex[3].tc[0] = 0.0f;
    block_vertex[3].tc[1] = 0.0f;
    block_vertex[3].diffuse = COLOUR32(0x80, 0x80, 0x80, shadow_depth);
    switch (which_vertex_list) {
    case SHADOW_REMOVE_SHADOW_LIST:
        TempVec = remove_shadow_vertex_list;
        for (i = 0; i < remove_shadow_vertex_max; i += 4) {
            block_vertex[0].pnt = *TempVec;
            TempVec++;
            block_vertex[1].pnt = *TempVec;
            TempVec++;
            block_vertex[2].pnt = *TempVec;
            TempVec++;
            block_vertex[3].pnt = *TempVec;
            TempVec++;
            NuRndrTriStrip3dClip(block_vertex, 4, 0, materials[MAT_REMOVE_BRIGHTNESS]);
        }
        break;
    case SHADOW_RESTORE_SHADOW_LIST:
        TempVec = restore_shadow_vertex_list;
        for (i = 0; i < restore_shadow_vertex_max; i += 4) {
            block_vertex[0].pnt = *TempVec;
            TempVec++;
            block_vertex[1].pnt = *TempVec;
            TempVec++;
            block_vertex[2].pnt = *TempVec;
            TempVec++;
            block_vertex[3].pnt = *TempVec;
            TempVec++;
            NuRndrTriStrip3dClip(block_vertex, 4, 0, materials[MAT_RESTORE_BRIGHTNESS]);
        }
        break;
    case SHADOW_REMOVE_SHELL_LIST:
        TempVec = remove_shell_vertex_list;
        for (i = 0; i < remove_shell_vertex_max; i += 4) {
            block_vertex[0].pnt = *TempVec;
            TempVec++;
            block_vertex[1].pnt = *TempVec;
            TempVec++;
            block_vertex[2].pnt = *TempVec;
            TempVec++;
            block_vertex[3].pnt = *TempVec;
            TempVec++;
            NuRndrTriStrip3dClip(block_vertex, 4, 0, materials[MAT_REMOVE_BRIGHTNESS]);
        }
        break;
    case SHADOW_RESTORE_SHELL_LIST:
        TempVec = restore_shell_vertex_list;
        for (i = 0; i < restore_shell_vertex_max; i += 4) {
            block_vertex[0].pnt = *TempVec;
            TempVec++;
            block_vertex[1].pnt = *TempVec;
            TempVec++;
            block_vertex[2].pnt = *TempVec;
            TempVec++;
            block_vertex[3].pnt = *TempVec;
            TempVec++;
            NuRndrTriStrip3dClip(block_vertex, 4, 0, materials[MAT_RESTORE_BRIGHTNESS]);
        }
        break;
    }
}

/*
================
SHADOW_Draw

Draws the shadow of a box. Local_LightDirection leads towards the light; the shadow is 37 long. The corner
nearest to the light decides which three sides lie in the dark and which six edges throw the shadow.
================
*/
void SHADOW_Draw(SHADOW_Struct *MyShadowStruct, NUVEC *Local_LightDirection, int shadow_depth)
{
    int i;
    int nearest_point;
    NUVEC Local_LightSource;
    NUVEC *TempVec;
    NUVEC *TempVec2;

    TempVec = SHADOW_cube_vertices_in_world;
    TempVec2 = MyShadowStruct->pnt;
    for (i = 0; i < 8; i++) {
        *TempVec = *TempVec2;
        NuVecMtxTransform(TempVec, TempVec, &MyShadowStruct->mtx);
        TempVec++;
        TempVec2++;
    }

    SHADOW_Cube_Centre.x = 0.0f;
    SHADOW_Cube_Centre.y = 0.0f;
    SHADOW_Cube_Centre.z = 0.0f;

    TempVec = SHADOW_cube_vertices_in_world;
    for (i = 0; i < 8; i++) {
        SHADOW_Cube_Centre.x += TempVec->x;
        SHADOW_Cube_Centre.y += TempVec->y;
        SHADOW_Cube_Centre.z += TempVec->z;
        TempVec++;
    }

    SHADOW_Cube_Centre.x /= 8.0f;
    SHADOW_Cube_Centre.y /= 8.0f;
    SHADOW_Cube_Centre.z /= 8.0f;

    LightDirection = *Local_LightDirection;

    NuVecNorm(&LightDirection, &LightDirection);

    LightDirection.x *= 37.0f;
    LightDirection.y *= 37.0f;
    LightDirection.z *= 37.0f;

    Local_LightSource.x = SHADOW_Cube_Centre.x + LightDirection.x;
    Local_LightSource.y = SHADOW_Cube_Centre.y + LightDirection.y;
    Local_LightSource.z = SHADOW_Cube_Centre.z + LightDirection.z;
    nearest_point = SHADOW_FindNearestPoint(&Local_LightSource);

    switch (nearest_point) {
    case 0:
        SHADOW_CalcShell(1, 2, 6, 7);
        SHADOW_CalcShell(6, 7, 5, 4);
        SHADOW_CalcShell(2, 3, 7, 4);
        SHADOW_CalcShadow(4, 5);
        SHADOW_CalcShadow(5, 6);
        SHADOW_CalcShadow(3, 4);
        SHADOW_CalcShadow(6, 1);
        SHADOW_CalcShadow(1, 2);
        SHADOW_CalcShadow(2, 3);
        break;
    case 1:
        SHADOW_CalcShell(2, 3, 7, 4);
        SHADOW_CalcShell(3, 0, 4, 5);
        SHADOW_CalcShell(7, 4, 6, 5);
        SHADOW_CalcShadow(2, 3);
        SHADOW_CalcShadow(3, 0);
        SHADOW_CalcShadow(7, 2);
        SHADOW_CalcShadow(0, 5);
        SHADOW_CalcShadow(6, 7);
        SHADOW_CalcShadow(5, 6);
        break;
    case 2:
        SHADOW_CalcShell(3, 0, 4, 5);
        SHADOW_CalcShell(0, 1, 5, 6);
        SHADOW_CalcShell(4, 5, 7, 6);
        SHADOW_CalcShadow(3, 0);
        SHADOW_CalcShadow(0, 1);
        SHADOW_CalcShadow(4, 3);
        SHADOW_CalcShadow(1, 6);
        SHADOW_CalcShadow(7, 4);
        SHADOW_CalcShadow(6, 7);
        break;
    case 3:
        SHADOW_CalcShell(0, 1, 5, 6);
        SHADOW_CalcShell(1, 2, 6, 7);
        SHADOW_CalcShell(5, 6, 4, 7);
        SHADOW_CalcShadow(0, 1);
        SHADOW_CalcShadow(1, 2);
        SHADOW_CalcShadow(5, 0);
        SHADOW_CalcShadow(2, 7);
        SHADOW_CalcShadow(4, 5);
        SHADOW_CalcShadow(7, 4);
        break;
    case 4:
        SHADOW_CalcShell(7, 6, 2, 1);
        SHADOW_CalcShell(6, 5, 1, 0);
        SHADOW_CalcShell(2, 1, 3, 0);
        SHADOW_CalcShadow(7, 6);
        SHADOW_CalcShadow(6, 5);
        SHADOW_CalcShadow(2, 7);
        SHADOW_CalcShadow(5, 0);
        SHADOW_CalcShadow(3, 2);
        SHADOW_CalcShadow(0, 3);
        break;
    case 5:
        SHADOW_CalcShell(4, 7, 3, 2);
        SHADOW_CalcShell(7, 6, 2, 1);
        SHADOW_CalcShell(3, 2, 0, 1);
        SHADOW_CalcShadow(4, 7);
        SHADOW_CalcShadow(7, 6);
        SHADOW_CalcShadow(3, 4);
        SHADOW_CalcShadow(6, 1);
        SHADOW_CalcShadow(0, 3);
        SHADOW_CalcShadow(1, 0);
        break;
    case 6:
        SHADOW_CalcShell(5, 4, 0, 3);
        SHADOW_CalcShell(4, 7, 3, 2);
        SHADOW_CalcShell(3, 2, 0, 1);
        SHADOW_CalcShadow(5, 4);
        SHADOW_CalcShadow(4, 7);
        SHADOW_CalcShadow(0, 5);
        SHADOW_CalcShadow(7, 2);
        SHADOW_CalcShadow(1, 0);
        SHADOW_CalcShadow(2, 1);
        break;
    case 7:
        SHADOW_CalcShell(6, 5, 1, 0);
        SHADOW_CalcShell(5, 4, 0, 3);
        SHADOW_CalcShell(1, 0, 2, 3);
        SHADOW_CalcShadow(6, 5);
        SHADOW_CalcShadow(5, 4);
        SHADOW_CalcShadow(1, 6);
        SHADOW_CalcShadow(4, 3);
        SHADOW_CalcShadow(2, 1);
        SHADOW_CalcShadow(3, 2);
        break;
    }
    SHADOW_RndrPoly(SHADOW_REMOVE_SHADOW_LIST, shadow_depth);
    SHADOW_RndrPoly(SHADOW_RESTORE_SHELL_LIST, shadow_depth);
    SHADOW_RndrPoly(SHADOW_REMOVE_SHELL_LIST, shadow_depth);
    SHADOW_RndrPoly(SHADOW_RESTORE_SHADOW_LIST, shadow_depth);

    remove_shadow_vertex_max = 0;
    restore_shadow_vertex_max = 0;
    remove_shell_vertex_max = 0;
    restore_shell_vertex_max = 0;
}
