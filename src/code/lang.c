// lang.c -- the choice of the language when the game starts

#include "common.h"

NUMTL *Icon_GFX;
NUMTL *Background_GFX;

/*
================
LANG_LanguageSelect

Shows the three languages until one is chosen, and puts it into language: 0 English, 1 French, 2 German.
Nothing in this release calls it: main sets language to 0.
================
*/
void LANG_LanguageSelect(void)
{
    VARIPTR temp_ptr;
    int language_select_option;

    // everything read here is given back at the end
    temp_ptr.voidptr = Perm_Scene_Buffer_Pointer.voidptr;
    language = -1;
    language_select_option = 0;
    Icon_GFX = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\l_icons.pnt", 0, 1, 0,
            PS2_ZMODE_DISABLED);
    Background_GFX = CreateAlphaBlendTexture_STEALTH_PNT(&Perm_Scene_Buffer_Pointer, "frontend\\LOAD\\l_back.pnt", 0, 1,
            0, PS2_ZMODE_DISABLED);

    do {
        // the left stick and its button (0xFD in buttons_hi): a push counts once
        if (pad0->l_alg_y < 20) {
            if (old_y_analog_up == 1) {
                move_up = 0;
            } else {
                move_up = 1;
                old_y_analog_up = 1;
            }
        } else {
            old_y_analog_up = 0;
            move_up = 0;
        }
        if (pad0->l_alg_y > 220) {
            if (old_y_analog_down == 1) {
                move_down = 0;
            } else {
                move_down = 1;
                old_y_analog_down = 1;
            }
        } else {
            old_y_analog_down = 0;
            move_down = 0;
        }
        if (pad0->buttons_hi == 0xFD) {
            if (old_l3_button == 1) {
                l3_button = 0;
            } else {
                l3_button = 1;
                old_l3_button = 1;
            }
        } else {
            old_l3_button = 0;
            l3_button = 0;
        }

        // the three languages, one below the other; the chosen one stands out
        NuRndrBeginScene(-1);
        NuRndrClear(0x100, 0, 1.0f);
        NuPs2ReadPad(pad0);
        FONT_init_stored_letters();
        SS_NuRndrRectUV2di_480(3520, 800, 4096, 2048, 0.0f, 0.0f, 1.0f, 1.0f, 0x80808080, Background_GFX);
        if (language_select_option == 0) {
            SS_NuRndrRectUV2di_480(4000, 1600, 624, 208, 0.0f, 0.5625f, 0.3046875f, 0.765625f, 0x80808080, Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 1600, 1200, 192, 0.0f, 0.0f, 0.5859375f, 0.1875f, 0x802A5B72, Icon_GFX);
        } else {
            SS_NuRndrRectUV2di_480(4000, 1600, 624, 208, 0.0f, 0.765625f, 0.3046875f, 0.96875f, 0x80808080, Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 1600, 1200, 192, 0.0f, 0.0f, 0.5859375f, 0.1875f, 0x80808080, Icon_GFX);
        }

        if (language_select_option == 1) {
            SS_NuRndrRectUV2di_480(4000, 1920, 624, 208, 0.3046875f, 0.5675f, 0.609375f, 0.765625f, 0x80808080,
                    Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 1920, 1376, 192, 0.0f, 0.1875f, 0.7f, 0.375f, 0x802A5B72, Icon_GFX);
        } else {
            SS_NuRndrRectUV2di_480(4000, 1920, 624, 208, 0.3046875f, 0.769625f, 0.609375f, 0.96875f, 0x80808080,
                    Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 1920, 1376, 192, 0.0f, 0.1875f, 0.7f, 0.375f, 0x80808080, Icon_GFX);
        }

        if (language_select_option == 2) {
            SS_NuRndrRectUV2di_480(4000, 2240, 624, 208, 0.609375f, 0.5625f, 0.9140625f, 0.765625f, 0x80808080,
                    Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 2240, 1136, 192, 0.0f, 0.375f, 0.6371875f, 0.5625f, 0x802A5B72, Icon_GFX);
        } else {
            SS_NuRndrRectUV2di_480(4000, 2240, 624, 208, 0.609375f, 0.765625f, 0.9140625f, 0.96875f, 0x80808080,
                    Icon_GFX);
            SS_NuRndrRectUV2di_480(5120, 2240, 1136, 192, 0.0f, 0.375f, 0.6371875f, 0.5625f, 0x80808080, Icon_GFX);
        }

        // up, down, and cross to accept
        if (((pad0->paddata_db & SCE_PADLup) || move_up) && language_select_option > 0) {
            language_select_option--;
        }
        if (((pad0->paddata_db & SCE_PADLdown) || move_down) && language_select_option < 2) {
            language_select_option++;
        }
        if ((pad0->paddata_db & SCE_PADRdown) || l3_button) {
            language = language_select_option;
        }
        FONT_render_stored_letters();
        NuRndrEndScene();
        NuRndrSwapScreen(-1);
    } while (language == -1);

    NuTexDestroy(Icon_GFX->tid);
    NuMtlDestroy(Icon_GFX);
    NuTexDestroy(Background_GFX->tid);
    NuMtlDestroy(Background_GFX);
    Perm_Scene_Buffer_Pointer.voidptr = temp_ptr.voidptr;
}
