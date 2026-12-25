// haze.c -- hot air above the player's damaged car and above barrels on the street: the picture is drawn over itself
// with waves in it

#include "common.h"

HAZE HAZE_Haze;
float HAZE_X_Sin[8];
float HAZE_Y_Sin;

/*
================
HAZE_Init

Makes the haze's material, which has the picture itself as its texture
================
*/
void HAZE_Init(void)
{
    materials[MAT_HAZE] = NuMtlCreate(1);

    materials[MAT_HAZE]->attrib.zmode = PS2_ZMODE_DISABLED;
    materials[MAT_HAZE]->tid = -1;
    materials[MAT_HAZE]->attrib.alpha = 1;
    materials[MAT_HAZE]->attrib.utc = 1;
    materials[MAT_HAZE]->attrib.vtc = 1;
    NuMtlUpdate(materials[MAT_HAZE]);
}

/*
================
HAZE_Update

Moves the waves on: one value for the height and eight, each a little later than the one before, for the
sides. Both take the sine of the game's clock. Nothing happens while the frame rate is in trouble.
================
*/
void HAZE_Update(void)
{
    float *x_sin_temp_ptr;
    int y;

    if (!frame_rate_really_in_trouble) {
        x_sin_temp_ptr = HAZE_X_Sin;
        HAZE_Y_Sin = -(SIN16(SS_clock * 600) / 300.0f);
        for (y = 0; y < 8; y++) {
            *x_sin_temp_ptr = -(SIN16((SS_clock - y * 25) * 600) / 300.0f);
            x_sin_temp_ptr++;
        }
    }
}

/*
================
HAZE_GetScreenCoord

Replaces the haze's position in the world by its place on the screen, seen from camera_1: x from 0 to 640, y
from 0 to 224, and in z the distance from the camera. screen_y_val counts to 448.
================
*/
void HAZE_GetScreenCoord(void)
{
    NUVEC TestVec;
    NUVEC TestVec2;

    TestVec = HAZE_Haze.Position;
    NuVecInvMtxTransform(&TestVec2, &TestVec, &camera_1.nu_camera->mtx);
    TestVec2.x /= TestVec2.z;
    TestVec2.y /= TestVec2.z;
    HAZE_Haze.screen_y_val = -TestVec2.y * 415.0f + 224.0f;
    HAZE_Haze.screen_x_val = TestVec2.x * 415.0f + 320.0f;

    HAZE_Haze.Position.x = HAZE_Haze.screen_x_val;
    HAZE_Haze.Position.y = HAZE_Haze.screen_y_val;
    HAZE_Haze.Position.y /= 2.0f;
    HAZE_Haze.Position.z = TestVec2.z;
}

/*
================
HAZE_DrawHaze

Draws the haze around a point of the world: four upright strips of the picture, eight points high, whose inner
points are shifted by the waves of HAZE_Update. The strips shrink with the distance, and beyond 30 the waves
do as well. Nothing is drawn while the frame rate is in trouble.
================
*/
void HAZE_DrawHaze(NUVEC *pos)
{
    register int x;
    register int y;
    register float default_x_pos;
    register float default_y_pos;
    NUVTX_TLTC1 vertex_pnt_list[5][8];
    register NUVTX_TLTC1 *vertex_pntr;
    register NUVTX_TLTC1 *vertex_pntr2;
    register int *int_pntr = NULL;
    register float *float_pntr = NULL;
    int int_pnt_list1[40];
    float uv_pnt_list1[40];
    int int_pnt_list2[40];
    float uv_pnt_list2[40];
    int int_pnt_list3[40];
    float uv_pnt_list3[40];
    int int_pnt_list4[40];
    float uv_pnt_list4[40];
    register float get_haze_length_x;
    register float get_haze_length_y;
    float x_sin[8];
    register float y_sin;
    register float *x_sin_pntr;
    register float *x_sin_orig_pntr;
    register float haze_z_multiplier;
    unsigned int rndr_list_offset;

    if (!frame_rate_really_in_trouble) {
        HAZE_Haze.Position = *pos;
        HAZE_GetScreenCoord();

        get_haze_length_x = 800.0f / HAZE_Haze.Position.z;
        get_haze_length_y = 200.0f / HAZE_Haze.Position.z;

        if (HAZE_Haze.Position.z > 0.0f && HAZE_Haze.screen_x_val >= 0.0f && HAZE_Haze.screen_y_val <= 706.0f
                && HAZE_Haze.screen_x_val <= 640.0f && HAZE_Haze.screen_y_val >= 0.0f) {
            default_x_pos = -get_haze_length_x * 2.0f;
            default_y_pos = 0.0f;

            vertex_pntr = vertex_pnt_list[0];

            haze_z_multiplier = HAZE_Haze.Position.z > 30.0f ? 30.0f / HAZE_Haze.Position.z : 1.0f;
            y_sin = HAZE_Y_Sin * haze_z_multiplier;
            x_sin_pntr = x_sin;
            x_sin_orig_pntr = HAZE_X_Sin;
            for (x = 0; x < 8; x++) {
                *x_sin_pntr = *x_sin_orig_pntr * haze_z_multiplier;
                x_sin_pntr++;
                x_sin_orig_pntr++;
            }

            for (y = 0; y < 5; y++) {
                x_sin_pntr = x_sin;
                for (x = 0; x < 8; x++) {
                    vertex_pntr->pnt.x = default_x_pos;
                    vertex_pntr->pnt.y = default_y_pos;
                    vertex_pntr->pnt.x += HAZE_Haze.Position.x;
                    vertex_pntr->pnt.y += HAZE_Haze.Position.y;
                    vertex_pntr->tc[0] = vertex_pntr->pnt.x / 1024.0f;
                    vertex_pntr->tc[1] = vertex_pntr->pnt.y / 256.0f;
                    vertex_pntr->pnt.x *= 16.0f;
                    vertex_pntr->pnt.y *= 16.0f;
                    if (y > 0) {
                        if (y < 4 && x > 0 && x < 7) {
                            vertex_pntr->tc[0] += *x_sin_pntr;
                            vertex_pntr->tc[1] += y_sin;
                        }
                        rndr_list_offset = x * 4;

                        switch (y) {
                        case 1:
                            int_pntr = &int_pnt_list1[rndr_list_offset];
                            float_pntr = &uv_pnt_list1[rndr_list_offset];
                            break;
                        case 2:
                            int_pntr = &int_pnt_list2[rndr_list_offset];
                            float_pntr = &uv_pnt_list2[rndr_list_offset];
                            break;
                        case 3:
                            int_pntr = &int_pnt_list3[rndr_list_offset];
                            float_pntr = &uv_pnt_list3[rndr_list_offset];
                            break;
                        case 4:
                            int_pntr = &int_pnt_list4[rndr_list_offset];
                            float_pntr = &uv_pnt_list4[rndr_list_offset];
                            break;
                        default:
                            break;
                        }
                        vertex_pntr2 = vertex_pntr - 8;
                        *int_pntr = vertex_pntr2->pnt.x;
                        int_pntr++;
                        *int_pntr = vertex_pntr2->pnt.y;
                        int_pntr++;
                        *int_pntr = vertex_pntr->pnt.x;
                        int_pntr++;
                        *int_pntr = vertex_pntr->pnt.y;
                        *float_pntr = vertex_pntr2->tc[0];
                        float_pntr++;
                        *float_pntr = vertex_pntr2->tc[1];
                        float_pntr++;
                        *float_pntr = vertex_pntr->tc[0];
                        float_pntr++;
                        *float_pntr = vertex_pntr->tc[1];
                    }
                    x_sin_pntr++;
                    vertex_pntr++;
                    default_y_pos -= get_haze_length_y;
                }
                default_y_pos = 0.0f;
                default_x_pos += get_haze_length_x;
            }

            NuRndrTriStrip2di(int_pnt_list1, uv_pnt_list1, 16, 0x5C808080, materials[MAT_HAZE]);
            NuRndrTriStrip2di(int_pnt_list2, uv_pnt_list2, 16, 0x5C808080, materials[MAT_HAZE]);
            NuRndrTriStrip2di(int_pnt_list3, uv_pnt_list3, 16, 0x5C808080, materials[MAT_HAZE]);
            NuRndrTriStrip2di(int_pnt_list4, uv_pnt_list4, 16, 0x5C808080, materials[MAT_HAZE]);
        }
    }
}
