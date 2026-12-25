// filter.c -- effects over the whole picture, such as night vision and a fish-eye lens

#include "common.h"

short y_pos_of_bar = 0;
float y_tv_scroll = 0.0f;
float y_scroll = 0.0f;
short tv_scroll_height[5] = { 240, 200, 300, 200, 220 };
u_char index_to_height = 0;

/*
================
FILTERS_ApplyFilters

Draws the picture again with one of the filters INFRA_RED to FISH_EYE. Infra-red and night vision tint it and
move a bar up the screen; night vision adds the corners and the middle line of a viewfinder. SHAKEY_CAM moves
camera_1 up with the clock as well. TV_SCROLL lets a red picture roll like that of a badly tuned television.
FISH_EYE draws it into an ellipse of 32 columns. MOTION_BLUR does nothing: the blur of blur.c is there with any
filter.
================
*/
void FILTERS_ApplyFilters(short filter_type)
{
    switch (filter_type) {
    case INFRA_RED:
        NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, 0x80000080, materials[MAT_ENV_SCREEN]);

        y_pos_of_bar--;
        if (y_pos_of_bar < -120) {
            y_pos_of_bar = 256;
        }
        SS_NuRndrRect2di(0, y_pos_of_bar * 16, 640 * 16, 120 * 16, 0x5A808080, materials[MAT_FILTER]);
        break;
    case NIGHT_VISION:
        NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, 0x80008020, materials[MAT_ENV_SCREEN]);

        y_pos_of_bar -= 2;
        if (y_pos_of_bar < -120) {
            y_pos_of_bar = 256;
        }
        SS_NuRndrRect2di(0, y_pos_of_bar * 16, 640 * 16, 120 * 16, 0x5A808080, materials[MAT_FILTER]);

        NuRndrRect2di(60 * 16, 30 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(60 * 16, 30 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(500 * 16, 30 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(580 * 16, 30 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);

        NuRndrRect2di(580 * 16, 154 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(500 * 16, 194 * 16, 84 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(60 * 16, 154 * 16, 2 * 16, 40 * 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        NuRndrRect2di(60 * 16, 194 * 16, 80 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);

        NuRndrRect2di(60 * 16, 112 * 16, 520 * 16, 16, 0x5F000000, materials[MAT_WHITE_SQUARE]);
        break;
    case SHAKEY_CAM:
        camera_1.pos.y += SS_clock % 4;

        NuRndrRectUV2di(0, 0, 1024 * 16, 256 * 16, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, materials[MAT_ENV_SCREEN]);
        break;
    case MOTION_BLUR:
        break;
    case TV_SCROLL:
        {
            float tmp1;
            float tmp2;

            tmp1 = 0.875f;
            tmp2 = 224.0f;

            if (SS_clock % tv_scroll_height[index_to_height] == 0) {
                index_to_height++;
                if (index_to_height == 5) {
                    index_to_height = 0;
                }
                y_scroll = 0.0f;
            } else {
                y_scroll -= 0.25f;
            }
            NuRndrRectUV2di(0, y_scroll * 16.0f, 1024 * 16, tmp2 * 16.0f, 0.0f, 0.0f, 1.0f, tmp1, 0x80000080,
                    materials[MAT_ENV_FILTER_BACK]);

            NuRndrRectUV2di(0, (y_scroll + tmp2) * 16.0f, 1024 * 16, tmp2 * 16.0f, 0.0f, 0.0f, 1.0f, tmp1, 0x80000080,
                    materials[MAT_ENV_FILTER_BACK]);
            break;
        }
    case FISH_EYE:
        {
            float increment_x;
            float increment_y;
            float width_of_segment;
            float pos_of_y_end;
            float pos_of_y_start;
            float increment_start;
            float increment_end;
            float y1_start;
            float y2_start;
            float y1_end;
            float y2_end;
            short segments;
            short i;
            short k;
            short y_divisions;
            int pts[4][2];
            float uvs[4][2];
            short tmp1;

            segments = 32;
            y_divisions = 3;

            tmp1 = 112;

            increment_x = 0.625f / segments;

            width_of_segment = 640.0f / segments;

            increment_y = 0.875f / y_divisions;

            SS_NuRndrRect2di(0, 0, 640 * 16, 256 * 16, 0x80000000, materials[MAT_WHITE_SQUARE]);

            for (i = 0; i < segments; i++) {
                float temp;
                float x;

                // where the column's two edges meet the ellipse, whose half axes are 320 and 112 long
                x = width_of_segment * i - 320.0f;
                temp = NuFsqrt((1.0f - x * x / (320.0f * 320.0f)) * (tmp1 * tmp1));
                y1_start = -temp + tmp1;
                y2_start = temp + tmp1;

                x = width_of_segment * (i + 1) - 320.0f;
                temp = NuFsqrt((1.0f - x * x / (320.0f * 320.0f)) * (tmp1 * tmp1));
                y1_end = -temp + tmp1;
                y2_end = temp + tmp1;

                pts[0][0] = width_of_segment * i * 16.0f;
                pts[0][1] = y1_start * 16.0f;
                pts[1][0] = width_of_segment * (i + 1) * 16.0f;
                pts[1][1] = y1_end * 16.0f;
                pts[2][0] = width_of_segment * i * 16.0f;
                pts[2][1] = y2_start * 16.0f;
                pts[3][0] = width_of_segment * (i + 1) * 16.0f;
                pts[3][1] = y2_end * 16.0f;

                pos_of_y_start = pts[0][1];
                pos_of_y_end = pts[1][1];
                increment_start = (pts[2][1] - pts[0][1]) / y_divisions;
                increment_end = (pts[3][1] - pts[1][1]) / y_divisions;

                for (k = 0; k < y_divisions; k++) {
                    pts[0][1] = pos_of_y_start + increment_start * k;
                    pts[1][1] = pos_of_y_end + increment_end * k;
                    pts[2][1] = pos_of_y_start + increment_start * (k + 1);
                    pts[3][1] = pos_of_y_end + increment_end * (k + 1);

                    uvs[0][0] = increment_x * i;
                    uvs[0][1] = increment_y * k;
                    uvs[1][0] = increment_x * (i + 1);
                    uvs[1][1] = increment_y * k;
                    uvs[2][0] = increment_x * i;
                    uvs[2][1] = increment_y * (k + 1);
                    uvs[3][0] = increment_x * (i + 1);
                    uvs[3][1] = increment_y * (k + 1);

                    NuRndrTriStrip2di(pts[0], uvs[0], 4, 0x80808080, materials[MAT_ENV_FILTER_BACK]);
                }
            }

            break;
        }
    default:
        break;
    }
}
