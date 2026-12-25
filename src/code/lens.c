// lens.c -- the sun, its lens flare, and the tint of the picture when the sun is in view

#include "common.h"

// the patches of the flare
enum {
    LENS_RING = 0,
    LENS_HEX = 1,
    LENS_DISC = 2,
    LENS_DOT = 3
};

unsigned int lens_alpha = 0;
unsigned int found_last_frame = 0;
unsigned int found = 0;
int LENS_TerrainID;
unsigned int blue;
unsigned int *buffer;
unsigned int r;
unsigned int g;
unsigned int b;
SS_CAMERA_TYPE Lens_Camera;
NUVEC SunPosList[2];
unsigned int not_found;
unsigned int have_found;

/*
================
LENS_Init

Gets a block of memory and starts without a tint. Nothing in this file uses the block.
================
*/
void LENS_Init(void)
{
    buffer = NuMemAllocFn(256, "code/lens.c", 49);
    lens_alpha = 0;
}

/*
================
LENS_Load

Makes the material of the tint and loads the textures of the sun and its flare. The tint takes the texture of
the fog's material, which has to exist already.
================
*/
void LENS_Load(void)
{
    materials[MAT_LENS_SCREEN_FADE] = NuMtlCreate(1);
    materials[MAT_LENS_SCREEN_FADE]->tid = materials[MAT_FOG]->tid;
    materials[MAT_LENS_SCREEN_FADE]->attrib.zmode = PS2_ZMODE_DISABLED;
    materials[MAT_LENS_SCREEN_FADE]->attrib.alpha = 1;
    materials[MAT_LENS_SCREEN_FADE]->attrib.utc = 1;
    materials[MAT_LENS_SCREEN_FADE]->attrib.vtc = 1;
    materials[MAT_LENS_SCREEN_FADE]->diffuse.r = 0.0f;
    materials[MAT_LENS_SCREEN_FADE]->diffuse.g = 0.0f;
    materials[MAT_LENS_SCREEN_FADE]->diffuse.b = 0.0f;
    NuMtlUpdate(materials[MAT_LENS_SCREEN_FADE]);
    materials[MAT_LENS_SUN] = CreateAlphaBlendTextureXY3D(128, 128, "raw\\LENS\\SUN128.raw", 0, 1, 0, PS2_ZMODE_CMPUPD,
            24, 0.5f, 10, 31768);
    materials[MAT_LENS_DOT] = CreateAlphaBlendTextureXY(32, 32, "raw\\LENS\\DOT32.raw", 0, 1, 0, PS2_ZMODE_DISABLED,
            24);
    materials[MAT_LENS_HEX] = CreateAlphaBlendTextureXY(64, 64, "raw\\LENS\\HEX64.raw", 0, 1, 0, PS2_ZMODE_DISABLED,
            24);
    materials[MAT_LENS_RING] = CreateAlphaBlendTextureXY(64, 64, "raw\\LENS\\RING64.raw", 0, 1, 0, PS2_ZMODE_DISABLED,
            24);
    materials[MAT_LENS_DISC] = CreateAlphaBlendTextureXY(64, 64, "raw\\LENS\\DISC64.raw", 0, 1, 0, PS2_ZMODE_DISABLED,
            24);
}

/*
================
LENS_Release

Does nothing
================
*/
void LENS_Release(void)
{
}

/*
================
LENS_MakeSun2D

Returns where a point of the world appears on the screen, seen from Lens_Camera: x from 0 to 640, y from 0 to
224. z is the distance in front of the camera, negative behind it.
================
*/
NUVEC LENS_MakeSun2D(NUVEC *SunPos)
{
    NUVEC TestVec;
    NUVEC TestVec2;
    NUVEC ReturnVec;

    TestVec = *SunPos;
    NuVecInvMtxTransform(&TestVec2, &TestVec, &Lens_Camera.nu_camera->mtx);
    TestVec2.x /= TestVec2.z;
    TestVec2.y /= TestVec2.z;
    ReturnVec.y = -TestVec2.y * 415.0f + 224.0f;
    ReturnVec.x = TestVec2.x * 415.0f + 320.0f;
    ReturnVec.z = TestVec2.z;
    ReturnVec.y /= 2.0f;
    return ReturnVec;
}

/*
================
LENS_GetVectorFromSunToScreen

Returns the way from a point of the screen to the middle of the screen
================
*/
NUVEC LENS_GetVectorFromSunToScreen(NUVEC *sun_2d_position)
{
    NUVEC return_vec;

    return_vec.x = 320.0f - sun_2d_position->x;
    return_vec.y = 112.0f - sun_2d_position->y;
    return_vec.z = 0.0f;
    return return_vec;
}

/*
================
LENS_DrawSunHalo

Draws a ring five times as wide as size around a point of the screen. It is more opaque the brighter the first
car is lit.
================
*/
void LENS_DrawSunHalo(NUVEC *pos, short size)
{
    NuRndrRectUV2di((pos->x - size * 5 / 2) * 16.0f, (pos->y - size * 5 / 4) * 16.0f, size * 80, size * 5 / 2 * 16,
            0.0f, 0.0f, 1.0f, 1.0f, COLOUR32(0x80, 0x50, 0x32, vehicle[0].brightness * 16 / 50),
            materials[MAT_LENS_RING]);
}

/*
================
LENS_Rndr3DSun

Draws the sun as a square in the world that faces Lens_Camera. size is half its width.
================
*/
void LENS_Rndr3DSun(NUVEC *pos, short size)
{
    NUVTX_TC1 sun_vertex[4];

    sun_vertex[0].tc[0] = 0.0f;
    sun_vertex[0].tc[1] = 0.0f;
    sun_vertex[1].tc[0] = 1.0f;
    sun_vertex[1].tc[1] = 0.0f;
    sun_vertex[2].tc[0] = 0.0f;
    sun_vertex[2].tc[1] = 1.0f;
    sun_vertex[3].tc[0] = 1.0f;
    sun_vertex[3].tc[1] = 1.0f;
    sun_vertex[0].diffuse = 0x80808080;
    sun_vertex[1].diffuse = 0x80808080;
    sun_vertex[2].diffuse = 0x80808080;
    sun_vertex[3].diffuse = 0x80808080;

    sun_vertex[0].pnt.x = -size;
    sun_vertex[0].pnt.y = size;
    sun_vertex[0].pnt.z = size;
    sun_vertex[1].pnt.x = size;
    sun_vertex[1].pnt.y = size;
    sun_vertex[1].pnt.z = size;
    sun_vertex[2].pnt.x = -size;
    sun_vertex[2].pnt.y = -size;
    sun_vertex[2].pnt.z = size;
    sun_vertex[3].pnt.x = size;
    sun_vertex[3].pnt.y = -size;
    sun_vertex[3].pnt.z = size;
    NuVecMtxRotate(&sun_vertex[0].pnt, &sun_vertex[0].pnt, &Lens_Camera.nu_camera->mtx);
    NuVecMtxRotate(&sun_vertex[1].pnt, &sun_vertex[1].pnt, &Lens_Camera.nu_camera->mtx);
    NuVecMtxRotate(&sun_vertex[2].pnt, &sun_vertex[2].pnt, &Lens_Camera.nu_camera->mtx);
    NuVecMtxRotate(&sun_vertex[3].pnt, &sun_vertex[3].pnt, &Lens_Camera.nu_camera->mtx);

    sun_vertex[0].pnt.x += pos->x;
    sun_vertex[0].pnt.y += pos->y;
    sun_vertex[0].pnt.z += pos->z;
    sun_vertex[1].pnt.x += pos->x;
    sun_vertex[1].pnt.y += pos->y;
    sun_vertex[1].pnt.z += pos->z;
    sun_vertex[2].pnt.x += pos->x;
    sun_vertex[2].pnt.y += pos->y;
    sun_vertex[2].pnt.z += pos->z;
    sun_vertex[3].pnt.x += pos->x;
    sun_vertex[3].pnt.y += pos->y;
    sun_vertex[3].pnt.z += pos->z;

    NuRndrTriStrip3dClip(sun_vertex, 4, 0, materials[MAT_LENS_SUN]);
}

/*
================
LENS_DrawShape

Draws one patch of the flare on the line from the sun through the middle of the screen. distance is its place
as a fraction of total_length: 0 is the middle, negative values lie towards the sun. type is one of LENS_RING
to LENS_DOT, size the width in pixels.
================
*/
void LENS_DrawShape(unsigned int colour, NUVEC *Vec_to_centre, float total_length, float distance, short type,
        short size)
{
    NUVEC temp_vec;
    NUVEC shape_screen_vec;

    temp_vec = *Vec_to_centre;
    NuVecNorm(&shape_screen_vec, &temp_vec);

    total_length *= distance;
    shape_screen_vec.x *= total_length;
    shape_screen_vec.y *= total_length;
    shape_screen_vec.z *= total_length;

    shape_screen_vec.x += 320.0f;
    shape_screen_vec.y += 112.0f;
    switch (type) {
    case LENS_RING:
        NuRndrRectUV2di((shape_screen_vec.x - size / 2) * 16.0f, (shape_screen_vec.y - size / 4) * 16.0f, size * 16,
                size / 2 * 16, 0.0f, 0.0f, 1.0f, 1.0f, colour, materials[MAT_LENS_RING]);
        break;
    case LENS_HEX:
        NuRndrRectUV2di((shape_screen_vec.x - size / 2) * 16.0f, (shape_screen_vec.y - size / 4) * 16.0f, size * 16,
                size / 2 * 16, 0.0f, 0.0f, 1.0f, 1.0f, colour, materials[MAT_LENS_HEX]);
        break;
    case LENS_DISC:
        NuRndrRectUV2di((shape_screen_vec.x - size / 2) * 16.0f, (shape_screen_vec.y - size / 4) * 16.0f, size * 16,
                size / 2 * 16, 0.0f, 0.0f, 1.0f, 1.0f, colour, materials[MAT_LENS_DISC]);
        break;
    case LENS_DOT:
        NuRndrRectUV2di((shape_screen_vec.x - size / 2) * 16.0f, (shape_screen_vec.y - size / 4) * 16.0f, size * 16,
                size / 2 * 16, 0.0f, 0.0f, 1.0f, 1.0f, colour, materials[MAT_LENS_DOT]);
        break;
    }
}

/*
================
LENS_DrawScreenFade

Tints the whole picture while the sun is in view. The tint grows or fades by one step per call and stands
still in the state INGAME_PAUSE, which nothing sets: it goes on in a pause.
================
*/
void LENS_DrawScreenFade(NUVEC *SunPos)
{
    unsigned int lens_ideal_alpha;

    if (SS_game_state != INGAME_PAUSE) {
        if (SunPos->z > 0.0f && SunPos->x < 640.0f && SunPos->x > 0.0f) {
            lens_ideal_alpha = vehicle[0].brightness * 30 / 50;
        } else {
            lens_ideal_alpha = 0;
        }
        if (lens_ideal_alpha > lens_alpha && lens_alpha < 128) {
            lens_alpha++;
        }
        if (lens_ideal_alpha < lens_alpha && lens_alpha) {
            lens_alpha--;
        }
    }
    NuRndrRect2di(0, 0, 640 * 16, 224 * 16, COLOUR32(0x80, 0x80, 0x5A, lens_alpha), materials[MAT_LENS_SCREEN_FADE]);
}

/*
================
LENS_DrawLensFlare

Draws the sun, the patches of its lens flare and the tint. original_sun_pos is the direction of the sun, seen
from the camera. There is no sun at night, nor while the first car stands on ground of the kinds 10, 15, 16
and 17 (LENS_TerrainID), as in tunnels.
================
*/
void LENS_DrawLensFlare(NUVEC *original_sun_pos)
{
    NUVEC SunPos;
    NUVEC vec_to_centre;
    float length;

    length = 1000.0f;

    if (SS_game_state != INGAME_REPLAY) {
        Lens_Camera = camera_1;
    } else {
        Lens_Camera = camera_3;
    }
    if (CAR_night_time != NIGHT_TIME && LENS_TerrainID != 10 && LENS_TerrainID != 15 && LENS_TerrainID != 16
            && LENS_TerrainID != 17) {
        SunPos = *original_sun_pos;

        SunPos.x *= 200.0f;
        SunPos.y *= 200.0f;
        SunPos.z *= 200.0f;

        SunPos.x += Lens_Camera.pos.x;
        SunPos.y += Lens_Camera.pos.y;
        SunPos.z += Lens_Camera.pos.z;

        LENS_Rndr3DSun(&SunPos, 180);
        SunPos = LENS_MakeSun2D(&SunPos);

        SunPos.x = (int) SunPos.x;
        SunPos.y = (int) SunPos.y;
        SunPos.z = (int) SunPos.z;

        if (SunPos.z > 0.0f && SunPos.x < 640.0f && SunPos.x > 0.0f) {
            LENS_DrawSunHalo(&SunPos, 80);
            vec_to_centre = LENS_GetVectorFromSunToScreen(&SunPos);
            length = NuFsqrt(vec_to_centre.x * vec_to_centre.x + vec_to_centre.y * vec_to_centre.y);
            LENS_DrawShape(COLOUR32(0x50, 0x1E, 0x3C, vehicle[0].brightness * 40 / 49), &vec_to_centre, length, -0.2f,
                    LENS_HEX, 150);
            LENS_DrawShape(COLOUR32(0x80, 0x50, 0x3C, vehicle[0].brightness * 30 / 49), &vec_to_centre, length, 0.0f,
                    LENS_HEX, 200);
            LENS_DrawShape(COLOUR32(0x01, 0x40, 0x80, vehicle[0].brightness * 30 / 49), &vec_to_centre, length, 0.6f,
                    LENS_RING, 120);
            LENS_DrawShape(COLOUR32(0x0A, 0x14, 0x50, vehicle[0].brightness * 80 / 49), &vec_to_centre, length, 0.6f,
                    LENS_DOT, 120);
            LENS_DrawShape(COLOUR32(0x80, 0x32, 0x08, vehicle[0].brightness * 30 / 49), &vec_to_centre, length, 0.3f,
                    LENS_RING, 140);
            LENS_DrawShape(COLOUR32(0x48, 0x40, 0x48, vehicle[0].brightness * 80 / 49), &vec_to_centre, length, 0.3f,
                    LENS_DISC, 140);
            LENS_DrawShape(COLOUR32(0x01, 0x80, 0x40, vehicle[0].brightness * 60 / 49), &vec_to_centre, length, 0.5f,
                    LENS_HEX, 160);
            LENS_DrawShape(COLOUR32(0x3C, 0x40, 0x80, vehicle[0].brightness * 30 / 49), &vec_to_centre, length, 0.5f,
                    LENS_RING, 180);
            LENS_DrawShape(COLOUR32(0x01, 0x14, 0x5C, vehicle[0].brightness * 80 / 49), &vec_to_centre, length, 0.7f,
                    LENS_DISC, 180);
            LENS_DrawShape(COLOUR32(0x5A, 0x14, 0x14, vehicle[0].brightness * 30 / 49), &vec_to_centre, length, 1.2f,
                    LENS_RING, 200);
            LENS_DrawShape(COLOUR32(0x01, 0x40, 0x40, vehicle[0].brightness * 80 / 49), &vec_to_centre, length, 1.2f,
                    LENS_DOT, 200);
        }
        LENS_DrawScreenFade(&SunPos);
    }
}
