// tyres.c -- the skid marks that tyres leave on the road

#include "common.h"

int current_skid_to_replace;
SKID_TRACK_TYPE skid_track[32];

/*
================
TYRES_Init_Skid_Tracks

Empties the ring of 32 skid marks and gives each its texture coordinates, a grey colour and its material.
================
*/
void TYRES_Init_Skid_Tracks(void)
{
    int i;
    int j;

    current_skid_to_replace = 0;

    for (i = 0; i < 32; i++) {
        for (j = 0; j < 4; j++) {
            skid_track[i].vertex[j].pnt.x = 0.0f;
            skid_track[i].vertex[j].pnt.y = 0.0f;
            skid_track[i].vertex[j].pnt.z = 0.0f;
            skid_track[i].vertex[j].diffuse = 0x30808080;
        }

        skid_track[i].vertex[0].tc[0] = 0.0f;
        skid_track[i].vertex[0].tc[1] = 0.0f;
        skid_track[i].vertex[1].tc[0] = 0.0f;
        skid_track[i].vertex[1].tc[1] = 1.0f;
        skid_track[i].vertex[2].tc[0] = 1.0f;
        skid_track[i].vertex[2].tc[1] = 0.0f;
        skid_track[i].vertex[3].tc[0] = 1.0f;
        skid_track[i].vertex[3].tc[1] = 1.0f;
        skid_track[i].terrain_material = materials[MAT_SKID_GRASS];
    }
}

/*
================
TYRES_Remove_Skid_Tracks_Near_Elevators

Moves the skid marks that touch one rectangle of the map far below the ground, so that they aren't seen: the
place of the elevators in the missions A6 and B6.
================
*/
void TYRES_Remove_Skid_Tracks_Near_Elevators(void)
{
    SKID_TRACK_TYPE *skid_ptr;
    int remove;
    int lp;

    skid_ptr = skid_track;
    for (lp = 0; lp < 32; lp++) {
        remove = 0;
        if (skid_ptr->vertex[0].pnt.x > 5405.0f && skid_ptr->vertex[0].pnt.x < 6155.0f
                && skid_ptr->vertex[0].pnt.z > 3710.0f && skid_ptr->vertex[0].pnt.z < 3770.0f) {
            remove = 1;
        } else if (skid_ptr->vertex[1].pnt.x > 5405.0f && skid_ptr->vertex[1].pnt.x < 6155.0f
                && skid_ptr->vertex[1].pnt.z > 3710.0f && skid_ptr->vertex[1].pnt.z < 3770.0f) {
            remove = 1;
        } else if (skid_ptr->vertex[2].pnt.x > 5405.0f && skid_ptr->vertex[2].pnt.x < 6155.0f
                && skid_ptr->vertex[2].pnt.z > 3710.0f && skid_ptr->vertex[2].pnt.z < 3770.0f) {
            remove = 1;
        } else if (skid_ptr->vertex[3].pnt.x > 5405.0f && skid_ptr->vertex[3].pnt.x < 6155.0f
                && skid_ptr->vertex[3].pnt.z > 3710.0f && skid_ptr->vertex[3].pnt.z < 3770.0f) {
            remove = 1;
        }

        if (remove) {
            skid_ptr->vertex[0].pnt.y = -1000.0f;
            skid_ptr->vertex[1].pnt.y = -1000.0f;
            skid_ptr->vertex[2].pnt.y = -1000.0f;
            skid_ptr->vertex[3].pnt.y = -1000.0f;
        }
        skid_ptr++;
    }
}

/*
================
TYRES_Draw_Skid_Tracks

Draws all 32 skid marks.
================
*/
void TYRES_Draw_Skid_Tracks(void)
{
    SKID_TRACK_TYPE *ptr_to_skid_track;
    int i;

    ptr_to_skid_track = skid_track;
    for (i = 0; i < 32; i++) {
        NuRndrTriStrip3dClip(ptr_to_skid_track->vertex, 4, 0, ptr_to_skid_track->terrain_material);

        ptr_to_skid_track++;
    }
}

/*
================
TYRES_Add_Skid_Track

Puts a new skid mark between four points on the ground into the ring, in place of the oldest one. It lies 0.3
above the ground, and is drawn fainter when bri is 1.
================
*/
void TYRES_Add_Skid_Track(NUVEC *one, NUVEC *two, NUVEC *three, NUVEC *four, int bri)
{
    SKID_TRACK_TYPE *ptr_to_skid_track;
    int i;

    ptr_to_skid_track = &skid_track[current_skid_to_replace];

    ptr_to_skid_track->vertex[0].pnt = *one;
    ptr_to_skid_track->vertex[1].pnt = *two;
    ptr_to_skid_track->vertex[2].pnt = *three;
    ptr_to_skid_track->vertex[3].pnt = *four;
    ptr_to_skid_track->vertex[0].pnt.y += 0.3f;
    ptr_to_skid_track->vertex[1].pnt.y += 0.3f;
    ptr_to_skid_track->vertex[2].pnt.y += 0.3f;
    ptr_to_skid_track->vertex[3].pnt.y += 0.3f;

    for (i = 0; i < 4; i++) {
        if (bri == 1) {
            ptr_to_skid_track->vertex[i].diffuse = 0x18808080;
        } else {
            ptr_to_skid_track->vertex[i].diffuse = 0x40808080;
        }
    }
    current_skid_to_replace++;
    if (current_skid_to_replace == 32) {
        current_skid_to_replace = 0;
    }
}
