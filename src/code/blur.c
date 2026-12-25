// blur.c -- motion blur: the picture is laid over itself, a little transparent and enlarged

#include "common.h"

int BLUR_NUM_SEGMENTS = 1;
int RED = 0x98;
int GRE = 0x88;
int BLU = 0x68;
int BLUR = 48;
BLUR_Block_Struct BLUR_Block[5];
FOG_Block_Struct FOG_Block[10];

/*
================
BLUR_DrawBlur

Draws the squares of BLUR_Block that are enabled in front of camera_2, with the picture as their texture. The
caller's opacity is replaced by BLUR, and fog_colour isn't used.
================
*/
void BLUR_DrawBlur(unsigned int BLUR_Alpha, unsigned int fog_colour)
{
    short i;
    short j;
    BLUR_Block_Struct *BLUR_Ptr;
    NUVTX_TC1 square_vertex[4];
    float total_width;
    float segment_width;

    BLUR_Alpha = BLUR;

    SS_SetWorldCamera(&camera_2);

    BLUR_Ptr = BLUR_Block;
    for (i = 0; i < 5; i++) {
        if (BLUR_Ptr->enabled == 1) {
            total_width = BLUR_Ptr->width * 2.0f;
            segment_width = total_width / BLUR_NUM_SEGMENTS;
            for (j = 1; j <= BLUR_NUM_SEGMENTS; j++) {
                square_vertex[0].pnt.x = -BLUR_Ptr->width + BLUR_Ptr->screen_x + segment_width * (j - 1);
                square_vertex[0].pnt.y = BLUR_Ptr->height + BLUR_Ptr->screen_y;
                square_vertex[0].pnt.z = BLUR_Ptr->z_dist;
                square_vertex[0].tc[0] = BLUR_Ptr->scale_u / BLUR_NUM_SEGMENTS * (j - 1);
                square_vertex[0].tc[1] = 0.0f;
                square_vertex[0].diffuse = COLOUR32(RED, GRE, BLU, BLUR_Alpha);

                square_vertex[1].pnt.x = -BLUR_Ptr->width + BLUR_Ptr->screen_x + segment_width * (j - 1);
                square_vertex[1].pnt.y = -BLUR_Ptr->height + BLUR_Ptr->screen_y;
                square_vertex[1].pnt.z = BLUR_Ptr->z_dist;
                square_vertex[1].tc[0] = BLUR_Ptr->scale_u / BLUR_NUM_SEGMENTS * (j - 1);
                square_vertex[1].tc[1] = BLUR_Ptr->scale_v;
                square_vertex[1].diffuse = COLOUR32(RED, GRE, BLU, BLUR_Alpha);

                square_vertex[2].pnt.x = square_vertex[0].pnt.x + segment_width;
                square_vertex[2].pnt.y = BLUR_Ptr->height + BLUR_Ptr->screen_y;
                square_vertex[2].pnt.z = BLUR_Ptr->z_dist;
                square_vertex[2].tc[0] = BLUR_Ptr->scale_u / BLUR_NUM_SEGMENTS * j;
                square_vertex[2].tc[1] = 0.0f;
                square_vertex[2].diffuse = COLOUR32(RED, GRE, BLU, BLUR_Alpha);

                square_vertex[3].pnt.x = square_vertex[0].pnt.x + segment_width;
                square_vertex[3].pnt.y = -BLUR_Ptr->height + BLUR_Ptr->screen_y;
                square_vertex[3].pnt.z = BLUR_Ptr->z_dist;
                square_vertex[3].tc[0] = BLUR_Ptr->scale_u / BLUR_NUM_SEGMENTS * j;
                square_vertex[3].tc[1] = BLUR_Ptr->scale_v;
                square_vertex[3].diffuse = COLOUR32(RED, GRE, BLU, BLUR_Alpha);

                NuRndrTriStrip3dClip(square_vertex, 4, 0, materials[MAT_BLUR]);
            }
        }
        BLUR_Ptr++;
    }

    SS_RestoreWorldCamera();
}

/*
================
BLUR_BlurInit

Makes the materials of the blur and of the adrenaline effect, and sets the squares of the blur. The third and
the fifth are enabled. FOG_Block gets values as well, but nothing draws it.
================
*/
void BLUR_BlurInit(void)
{
    materials[MAT_BLUR] = NuMtlCreate(1);

    materials[MAT_BLUR]->attrib.zmode = PS2_ZMODE_CMPUPD;
    materials[MAT_BLUR]->tid = -1;
    materials[MAT_BLUR]->attrib.alpha = 1;

    materials[MAT_BLUR]->attrib.utc = 1;
    materials[MAT_BLUR]->attrib.vtc = 1;
    NuMtlUpdate(materials[MAT_BLUR]);

    materials[MAT_ADREN] = SS_CreateTBRMaterial(640, 256);

    materials[MAT_ADREN]->attrib.zmode = PS2_ZMODE_DISABLED;

    materials[MAT_ADREN]->attrib.alpha = 1;
    materials[MAT_ADREN]->attrib.utc = 1;
    materials[MAT_ADREN]->attrib.vtc = 1;
    NuMtlUpdate(materials[MAT_ADREN]);

    BLUR_Block[0].width = 53.0f;
    BLUR_Block[0].height = 39.75f;
    BLUR_Block[0].screen_x = 0.5f;
    BLUR_Block[0].screen_y = 0.0f;
    BLUR_Block[0].z_dist = 101.0f;
    BLUR_Block[0].scale_u = 0.625f;
    BLUR_Block[0].scale_v = 0.875f;
    BLUR_Block[0].enabled = 0;

    BLUR_Block[1].width = 90.5f;
    BLUR_Block[1].height = 67.841f;
    BLUR_Block[1].screen_x = 0.5f;
    BLUR_Block[1].screen_y = 0.0f;
    BLUR_Block[1].z_dist = 172.0f;
    BLUR_Block[1].scale_u = 0.625f;
    BLUR_Block[1].scale_v = 0.875f;
    BLUR_Block[1].enabled = 0;

    BLUR_Block[2].width = 134.69f;
    BLUR_Block[2].height = 100.86f;
    BLUR_Block[2].screen_x = 0.5f;
    BLUR_Block[2].screen_y = 0.0f;
    BLUR_Block[2].z_dist = 255.8f;
    BLUR_Block[2].scale_u = 0.625f;
    BLUR_Block[2].scale_v = 0.875f;
    BLUR_Block[2].enabled = 1;

    BLUR_Block[3].width = 183.5f;
    BLUR_Block[3].height = 137.99002f;
    BLUR_Block[3].screen_x = 0.5f;
    BLUR_Block[3].screen_y = 0.0f;
    BLUR_Block[3].z_dist = 350.0f;
    BLUR_Block[3].scale_u = 0.625f;
    BLUR_Block[3].scale_v = 0.875f;
    BLUR_Block[3].enabled = 0;

    BLUR_Block[4].width = 290.0f;
    BLUR_Block[4].height = 217.0f;
    BLUR_Block[4].screen_x = 0.5f;
    BLUR_Block[4].screen_y = 0.0f;
    BLUR_Block[4].z_dist = 550.0f;
    BLUR_Block[4].scale_u = 0.625f;
    BLUR_Block[4].scale_v = 0.875f;
    BLUR_Block[4].enabled = 1;

    FOG_Block[0].width = 160.0f;
    FOG_Block[0].height = 115.0f;
    FOG_Block[0].z_dist = 300.0f;
    FOG_Block[0].enabled = 1;
    FOG_Block[1].width = 185.0f;
    FOG_Block[1].height = 135.0f;
    FOG_Block[1].z_dist = 350.0f;
    FOG_Block[1].enabled = 1;
    FOG_Block[2].width = 210.0f;
    FOG_Block[2].height = 155.0f;
    FOG_Block[2].z_dist = 400.0f;
    FOG_Block[2].enabled = 1;
    FOG_Block[3].width = 235.0f;
    FOG_Block[3].height = 175.0f;
    FOG_Block[3].z_dist = 450.0f;
    FOG_Block[3].enabled = 1;
    FOG_Block[4].width = 265.0f;
    FOG_Block[4].height = 195.0f;
    FOG_Block[4].z_dist = 500.0f;
    FOG_Block[4].enabled = 1;
    FOG_Block[5].width = 290.0f;
    FOG_Block[5].height = 220.0f;
    FOG_Block[5].z_dist = 550.0f;
    FOG_Block[5].enabled = 1;
    FOG_Block[6].width = 320.0f;
    FOG_Block[6].height = 235.0f;
    FOG_Block[6].z_dist = 600.0f;
    FOG_Block[6].enabled = 1;
    FOG_Block[7].width = 340.0f;
    FOG_Block[7].height = 255.0f;
    FOG_Block[7].z_dist = 650.0f;
    FOG_Block[7].enabled = 1;
    FOG_Block[8].width = 370.0f;
    FOG_Block[8].height = 275.0f;
    FOG_Block[8].z_dist = 700.0f;
    FOG_Block[8].enabled = 1;
    FOG_Block[9].width = 390.0f;
    FOG_Block[9].height = 300.0f;
    FOG_Block[9].z_dist = 750.0f;
    FOG_Block[9].enabled = 1;
}
