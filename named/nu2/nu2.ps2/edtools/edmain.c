#include "nu2.h"
#include "edtools.h"

int ed_init = 0;
EDREG *ed_list = NULL;
EDREG *ed_curr = NULL;
int ed_module_active = 0;
EdUIMenu *ed_main_menu = NULL;
EdUIMenu *ed_cfg_menu = NULL;
NUFNT *ed_fnt = NULL;
NUCAMERA *edmaincam = NULL;
NUVEC *ed_loc = NULL;
int edmain_auto_speed = 0;
int editor_return;
char ed_levelfile[256];

/* Renders the active editor module if one is running, otherwise renders the editor main menu. */
void edmainRender(void)
{
    if (ed_module_active && ed_curr != NULL) {
        if (ed_curr->Render != NULL) {
            ed_curr->Render();
        } else {
            ed_module_active = 0;
        }
    } else {
        edmainMainMenuRender();
    }
}

/* Copies a camera transform matrix into the editor camera and activates it. */
void edmainSetCamera(NUMTX *mtx)
{
    edmaincam->mtx = *mtx;
    NuCameraSet(edmaincam);
}

/* Writes the editor level file by serializing each registered module that provides a Write callback. */
void edmainWriteLevelFile(void)
{
    NUFILE fh;
    EDREG *reg;

    fh = NuFileOpen(ed_levelfile, NUFILE_WRITE);
    if (fh != 0) {
        NuFileBeginBlkWrite(fh, 0x3032554e, 1); /* "NU20" */
        for (reg = ed_list; reg != NULL; reg = reg->succ) {
            if (reg->Write != NULL) {
                NuFileBeginBlkWrite(fh, reg->ckid, 0);
                reg->Write(fh);
                NuFileEndBlkWrite(fh);
            }
        }
        NuFileEndBlkWrite(fh);
        NuFileClose(fh);
    }
}

/* Reads the editor level file and dispatches each chunk to the registered module with a matching chunk ID. */
void edmainReadLevelFile(void)
{
    NUFILE fh;
    int ckid;
    EDREG *reg;

    if (ed_levelfile[0] != '\0') {
        fh = NuFileOpen(ed_levelfile, NUFILE_READ);
        if (fh != 0) {
            NuFileBeginBlkRead(fh, 0x3032554e); /* "NU20" */
            while ((ckid = NuFileBeginBlkRead(fh, 0)) != 0) {
                for (reg = ed_list; reg != NULL; reg = reg->succ) {
                    if (reg->ckid == ckid) {
                        if (reg->Read != NULL) {
                            reg->Read(fh);
                        }
                        break;
                    }
                }
                NuFileEndBlkRead(fh);
            }
            NuFileEndBlkRead(fh);
            NuFileClose(fh);
        }
    }
}

/* Reads the editor level file and invokes a single registered module's Read callback for any matching chunk. */
void edmainReadLevelFileChunk(EDREG *reg)
{
    NUFILE fh;
    int ckid;

    fh = NuFileOpen(ed_levelfile, NUFILE_READ);
    if (fh != 0) {
        NuFileBeginBlkRead(fh, 0x3032554e); /* "NU20" */
        while ((ckid = NuFileBeginBlkRead(fh, 0)) != 0) {
            if (reg->ckid == ckid && reg->Read != NULL) {
                reg->Read(fh);
            }
            NuFileEndBlkRead(fh);
        }
        NuFileEndBlkRead(fh);
        NuFileClose(fh);
    }
}

/* Popup menu cancel callback that destroys the popup menu. */
void popmcbCancel(EdUIMenu *menu)
{
    eduiMenuDestroy(menu);
}

/* Popup menu confirmation callback that detaches and destroys the popup menu. */
void popmcbOkay(EdUIMenu *menu, EdUIItem *item)
{
    eduiMenuDetach(menu);
    eduiMenuDestroy(menu);
}

/* Main menu callback that positions the editor config submenu beside the selected item and attaches it. */
void cbMMEditorConfig(EdUIMenu *menu, EdUIItem *item)
{
    ed_cfg_menu->x = item->x + 10;
    ed_cfg_menu->y = item->y + 10;
    eduiMenuAttach(menu, ed_cfg_menu);
}

/* Editor config submenu cancel callback that detaches the submenu. */
void cbmcfgCancel(EdUIMenu *menu)
{
    eduiMenuDetach(menu);
}

/* Editor config slider callback that updates the editor camera movement and rotation speeds. */
void cbmcfgCameraSpeed(EdUIMenu *menu, EdUIItem *item)
{
    float div;
    float speed;

    div = 512.0f / item->val;
    speed = 0.2f / div;
    edcamSetSpeed(speed, speed, speed, 1.0f / div);
}

/* Editor config toggle callback that enables or disables proportional editor camera cursor speed. */
void cbSetAutoSpeed(EdUIMenu *menu, EdUIItem *item)
{
    edmain_auto_speed = item->flags & 1;
    if (edmain_auto_speed) {
        edcamSetAutoSpeed(0.15f, 0.2f, 0.01f, 0.1f);
    } else {
        edcamSetAutoSpeed(0.0f, 0.0f, 0.0f, 0.0f);
    }
}

/* Builds the editor configuration submenu and the main editor options menu from registered modules.
 * guess: the 16-byte stack initializer contents at 0x0047aa30 are not in the listing. */
void edmainCreateMainMenu(void)
{
    EdUIColours colours = { 0x80ffffff, 0x80ffff00, 0x80808080, 0x80404040 }; /* guess */
    EDREG *reg;
    EdUIItem *item;

    ed_cfg_menu = eduiMenuCreate(220, 50, 180, 400, ed_fnt, cbmcfgCancel, "Editor Config");
    if (ed_cfg_menu != NULL) {
        eduiMenuAddItem(ed_cfg_menu,
                        eduiItemSliderCreate(NULL, &colours, 0, cbmcfgCameraSpeed, 1.0f, 9.0f, 1.0f, "Camera Speed"));
        eduiMenuAddItem(ed_cfg_menu,
                        eduiItemToggleCreate(NULL, &colours, edmain_auto_speed, 1, cbSetAutoSpeed, "Proportional Cursor Speed"));
        eduiMenuFitWidth(ed_cfg_menu, 8);
    }

    ed_main_menu = eduiMenuCreate(220, 50, 180, 400, ed_fnt, cbMMCancel, "Editor Options");
    if (ed_main_menu != NULL) {
        for (reg = ed_list; reg != NULL; reg = reg->succ) {
            item = eduiMenuAddItem(ed_main_menu,
                                   eduiItemSelCreate(reg, &colours, 0, 1, cbMMRegSel, reg->name));
            if (reg == ed_curr) {
                eduiMenuHighlight(ed_main_menu, item);
            }
        }
        eduiMenuAddItem(ed_main_menu,
                        eduiItemSelCreate(NULL, &colours, 0, 0, cbMMEditorConfig, "Editor Config"));
        eduiMenuAddItem(ed_main_menu,
                        eduiItemSelCreate(NULL, &colours, 0, 0, cbMMReturnToApp, "Return To App"));
        eduiMenuFitWidth(ed_main_menu, 8);
    }
}

/* Processes input for the editor main menu if it exists and returns the menu process result. */
int edmainMainMenuProc(NUPAD *pad, float dt)
{
    if (ed_main_menu != NULL) {
        return eduiMenuProcess(ed_main_menu, pad, dt);
    }
    return 0;
}

/* Renders the editor main menu if it exists. */
void edmainMainMenuRender(void)
{
    if (ed_main_menu != NULL) {
        eduiMenuRender(ed_main_menu);
    }
}

/* Sets the return status code reported by edmainProcess. */
void edmainSetReturn(int ret)
{
    editor_return = ret;
}

/* Registers an editor module at the head of the module list, closing any active editor session first. */
int edmainRegister(EDREG *reg)
{
    if (ed_init) {
        edmainClose();
    }
    if (ed_list != NULL) {
        ed_list->prev = reg;
    }
    reg->succ = ed_list;
    reg->prev = NULL;
    ed_list = reg;
    return 1;
}

/* Steps the active editor module or the editor main menu and returns the editor return status. */
int edmainProcess(NUPAD *pad, float dt)
{
    editor_return = 0;
    if (ed_module_active && ed_curr != NULL) {
        if (ed_curr->Proc != NULL) {
            if (ed_curr->Proc(pad)) {
                if (ed_curr->Leave != NULL) {
                    ed_curr->Leave();
                }
                ed_module_active = 0;
            }
        } else {
            ed_module_active = 0;
        }
    } else {
        if (ed_curr == NULL) {
            ed_curr = ed_list;
        }
        edmainMainMenuProc(pad, dt);
    }
    return editor_return;
}

/* Replaces the editor camera pointer with an externally supplied camera. */
void edmainExtCamera(NUCAMERA *cam)
{
    edmaincam = cam;
}

/* Initializes the editor subsystem, registered modules, camera, menus, and level file.
 * guess: return type could be int returning 1 instead of void (both compile identically). */
void edmainInit(NUFNT *font, char *levelfile)
{
    EDREG *reg;

    if (ed_init) {
        edmainClose();
    }
    ed_fnt = font;
    ed_module_active = 0;
    for (reg = ed_list; reg != NULL; reg = reg->succ) {
        if (reg->Init != NULL) {
            reg->Init();
        }
    }
    edmaincam = NuCameraCreate();
    eduiInit();
    edmainCreateMainMenu();
    if (levelfile != NULL) {
        NuStrCpy(ed_levelfile, levelfile);
    } else {
        ed_levelfile[0] = '\0';
    }
    edmainReadLevelFile();
    ed_init = 1;
}

/* Closes the editor subsystem, freeing the camera, closing all registered modules, and destroying menus.
 * guess: the call target at 0x001a10a0 (masked by gcc2_compiled.) is named NuCameraDestroy. */
void edmainClose(void)
{
    if (ed_init) {
        NuCameraDestroy(edmaincam);
        while (ed_list != NULL) {
            if (ed_list->Close != NULL) {
                ed_list->Close();
            }
            ed_list = ed_list->succ;
        }
        if (ed_main_menu != NULL) {
            eduiMenuDestroy(ed_main_menu);
            ed_main_menu = NULL;
        }
        if (ed_cfg_menu != NULL) {
            eduiMenuDestroy(ed_cfg_menu);
            ed_cfg_menu = NULL;
        }
        ed_list = NULL;
        ed_curr = NULL;
        ed_init = 0;
    }
}

/* Registers a pointer to the editor location vector. */
void edmainRegisterLocVec(NUVEC *loc)
{
    ed_loc = loc;
}

/* Returns the registered editor location vector pointer. */
NUVEC *edmainQueryLocVec(void)
{
    return ed_loc;
}

/* Main menu callback that activates the selected editor module and calls its Enter callback. */
void cbMMRegSel(EdUIMenu *menu, EdUIItem *item)
{
    EDREG *reg;

    ed_module_active = 1;
    reg = (EDREG *)item->data;
    ed_curr = reg;
    if (reg->Enter != NULL) {
        reg->Enter();
    }
}

/* Main menu cancel callback that signals the editor to exit. */
void cbMMCancel(EdUIMenu *menu)
{
    edmainSetReturn(1);
}

/* Main menu callback that signals the editor to return to the application. */
void cbMMReturnToApp(EdUIMenu *menu, EdUIItem *item)
{
    edmainSetReturn(1);
}

