#ifndef EDTOOLS_H
#define EDTOOLS_H

#include "nu2.h"

/* Our names for the editor UI records, callback types, and prototypes. */
typedef struct edui_menu_s EdUIMenu;
typedef struct edui_item_s EdUIItem;

typedef void EdUIMenuCancelFn();
typedef void EdUIItemCbFn();
typedef void EdUITextPickCbFn(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
/* Our name for the per-item pad-input pre-callback at offset 0x34. */
typedef int EdUIItemKeyCbFn(EdUIMenu *menu, EdUIItem *item, unsigned int paddata, unsigned int paddata_db);
typedef int EdUIItemProcFn(EdUIMenu *menu, EdUIItem *item, NUPAD *pad, float dt);
typedef int EdUIItemRenderFn();
typedef void EdUIItemDestroyFn(EdUIMenu *menu, EdUIItem *item);

typedef struct edui_colours_s {
    NUCOLOUR32 fg[2];
    NUCOLOUR32 bg[2];
} EdUIColours;

struct edui_menu_s {
    EdUIItem *items;
    EdUIItem *tail;
    EdUIItem *cur;          /* Our name: currently selected item. */
    EdUIItem *sel;          /* First visible item on screen. */
    EdUIItem *pad10;        /* Last visible item rendered on screen. */
    int x;
    int y;
    int w;
    int h;
    NUFNT *font;
    EdUIMenuCancelFn *cancel;
    char *title;
    EdUIMenu *child;
    EdUIMenu *parent;
};

typedef struct edui_item_hdr_s {
    EdUIItem *succ;
    EdUIItem *prev;
    unsigned int type;
    void *data;
    unsigned char flags : 1;
    unsigned char disabled : 1;
    unsigned char pad_bits : 6;
    signed char align : 8;
    int pad14;
    int x;
    int y;
    char *text;
    EdUIColours colours;
    EdUIItemKeyCbFn *keycb; /* Our name. */
    EdUIItemProcFn *process;
    EdUIItemRenderFn *render;
    EdUIItemDestroyFn *destroy;
} EdUIItemHdr;

struct edui_item_s {
    EdUIItem *succ;
    EdUIItem *prev;
    unsigned int type;
    void *data;
    unsigned char flags : 1;
    unsigned char disabled : 1;
    unsigned char pad_bits : 6;
    signed char align : 8;
    int pad14;
    int x;
    int y;
    char *text;
    EdUIColours colours;
    EdUIItemKeyCbFn *keycb; /* Our name. */
    EdUIItemProcFn *process;
    EdUIItemRenderFn *render;
    EdUIItemDestroyFn *destroy;
    float minval;
    float maxval;
    float val;
};

/* Our name for the text-picker item extension (0x154 bytes). */
typedef struct edui_textpick_s {
    EdUIItemHdr hdr;
    char buf[256];
    int cur_x;
    int cur_y;
    short active;
    short max_len;
    EdUITextPickCbFn *cb;
} EdUITextPick;

/* Our name for the selectable item extension (0x48 bytes). */
typedef struct edui_sel_s {
    EdUIItemHdr hdr;
    EdUIItemCbFn *cb;
} EdUISel;

/* Our name for a gradient-picker colour stop (0x20 bytes). */
typedef struct edui_gradstage_s {
    struct edui_gradstage_s *succ;
    struct edui_gradstage_s *prev;
    float pos;
    NUCOLOUR32 col;
    float h;
    float s;
    float v;
    void *data;
} EdUIGradStage;

/* Our name for a gradient-picker stop readout entry (0x24 bytes). */
typedef struct edui_gradentry_s {
    float pos;
    float h;
    float s;
    float v;
    float r;
    float g;
    float b;
    NUCOLOUR32 col;
    void *data;
} EdUIGradEntry;

/* Our name for the gradient-picker item extension (0x68 bytes). */
typedef struct edui_gradpick_s {
    EdUIItemHdr hdr;
    EdUIGradStage *stages;
    EdUIGradStage *cur;
    EdUITextPickCbFn *cb;
    EdUITextPickCbFn *cb_edit;
    EdUITextPickCbFn *cb_add;
    EdUITextPickCbFn *cb_del;
    EdUITextPickCbFn *cb_copy;
    EdUITextPickCbFn *cb_paste;
    int pos_timer;
} EdUIGradPick;

/* Our name for the colour/grey-picker item extension (0x68 bytes). */
typedef struct edui_colourpick_s {
    EdUIItemHdr hdr;
    float cur_x;
    float cur_y;
    float h;
    float s;
    float v;
    float r;
    float g;
    float b;
    EdUIItemCbFn *cb;
} EdUIColourPick;

/* Our name for the texture-picker item extension (0x64 bytes). */
typedef struct edui_texturepick_s {
    EdUIItemHdr hdr;
    float u[2];
    float v[2];
    EdUIItemCbFn *cb;
    NUMTL *mtl;
    int cur;
    float zoom;
} EdUITexturePick;

/* Our name for the slider item extension (0x64 bytes). */
typedef struct edui_slider_s {
    EdUIItemHdr hdr;
    EdUIItemCbFn *cb;
    float pos;
    float val;
    float min;
    float range;
    int val_timer;
    char *fmt;
    float step;
} EdUISlider;

/* Our name for the colour-slider item extension (0x68 bytes). */
typedef struct edui_colourslider_s {
    EdUISlider sl;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char pad;
} EdUIColourSlider;

/* Editor UI (edui.c) */
void eduiInit(void);
void eduiInitMaterials(void);
EdUIMenu *eduiMenuCreate(int x, int y, int w, int h, NUFNT *font, EdUIMenuCancelFn *cancelCb, char *title);
void eduiMenuDestroy(EdUIMenu *menu);
int eduiMenuAttach(EdUIMenu *parent, EdUIMenu *child);
int eduiMenuDetach(EdUIMenu *menu);
EdUIItem *eduiMenuAddItem(EdUIMenu *menu, EdUIItem *item);
void eduiMenuHighlight(EdUIMenu *menu, EdUIItem *item);
void eduiMenuFitWidth(EdUIMenu *menu, int margin);
void eduiMenuRender(EdUIMenu *menu);
int eduiMenuProcess(EdUIMenu *menu, NUPAD *pad, float dt);
int eduiItemRender(EdUIItem *item, int x, int y, int w, int sel);
void eduiCreateMessageMenu(EdUIMenu *menu, char *msg, int type);
void eduicbCancelMessageMenu(EdUIMenu *menu);

void eduiDrawDisabled(EdUIItem *item, int x, int y, int w, int h);
int eduicbRenderSel(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbRenderSelWithClipColour(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbRenderCheck(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
EdUIItem *eduiItemTextPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text);
void tpentOnEnter(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void eduiAddTextPickEnt(EdUIMenu *menu, EdUIItem *item);
int eduicbProcessTextPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderTextPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
void cbgpcfgAdd(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbgpcfgDel(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbgpcfgCopy(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbgpcfgPaste(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbgpcfgCPPress(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void eduicbPickCFGCancel(EdUIMenu *menu);
void eduiAddGradPickCFG(EdUIMenu *menu, EdUIItem *item);
void eduiGradStageSetRGB(EdUIGradStage *stage, float r, float g, float b);
void eduiGradStageSetHSV(EdUIGradStage *stage, float h, float s, float v);
EdUIGradStage *eduiGradStageAdd(EdUIGradPick *gp, float pos, float h, float s, float v);
EdUIGradStage *eduiGradStageAddRGB(EdUIGradPick *gp, float pos, float r, float g, float b);
void eduiGradStageDelete(EdUIGradPick *gp, EdUIGradStage *stage);
int eduiGradPickRead(EdUIGradPick *gp, EdUIGradEntry *entries, int max);
void eduicbItemGradPickDestroy(EdUIMenu *menu, EdUIItem *item);
int eduicbProcessGradPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderGradPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbProcessColourPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderColourPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbProcessGreyPick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderGreyPick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbProcessTexturePick(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderTexturePick(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
void eduiItemSliderSetFmt(EdUIItem *item, char *fmt);
void eduicbItemSliderDestroy(EdUIMenu *menu, EdUIItem *item);
int eduicbProcessSlider(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderSlider(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbRenderSliderInt(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbRenderNumber(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbProcessColourSlider(EdUIMenu *menu, EdUIItem *item, NUPAD *pad);
int eduicbRenderColourSlider(EdUIMenu *menu, EdUIItem *item, int x, int y, int w);
int eduicbProcessSel(EdUIMenu *menu, EdUIItem *item, NUPAD *pad, float dt);
void eduicbItemDestroy(EdUIMenu *menu, EdUIItem *item);
int eduiItemSetText(EdUIItem *item, char *text);

EdUIItem *eduiItemSelCreate(void *data, EdUIColours *colours, int flags, int param, EdUIItemCbFn *cb, char *text);
EdUIItem *eduiItemSelWithClipColourCreate(void *data, EdUIColours *colours, int flags, int param, EdUIItemCbFn *cb, char *text);
EdUIItem *eduiItemCheckCreate(void *data, EdUIColours *colours, int state, int param, EdUIItemCbFn *cb, char *text);
EdUIItem *eduiItemGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text);
EdUIItem *eduiItemGreyGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, char *text);
EdUIItem *eduiItemDataGradPickCreate(void *data, EdUIColours *colours, EdUITextPickCbFn *cb, EdUITextPickCbFn *cb_edit, EdUITextPickCbFn *cb_add, EdUITextPickCbFn *cb_del, EdUITextPickCbFn *cb_copy, EdUITextPickCbFn *cb_paste, char *text);
EdUIItem *eduiItemColourPickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text);
EdUIItem *eduiItemGreyPickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text);
EdUIItem *eduiItemTexturePickCreate(void *data, EdUIColours *colours, EdUIItemCbFn *cb, char *text);
void eduiItemColourPickSetHSV(EdUIItem *item, float h, float s, float v);
void eduiItemColourPickSetRGB(EdUIItem *item, float r, float g, float b);
EdUIItem *eduiItemToggleCreate(void *data, EdUIColours *colours, int state, int param, EdUIItemCbFn *cb, char *text);
void eduiItemSliderSetVal(EdUIItem *item, float val);
void eduiItemSliderSetValEx(EdUIItem *item, float val, int show_val, int call_cb);
void eduiItemSliderSetGranularity(EdUIItem *item, float granularity);
EdUIItem *eduiItemSliderCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb, float min, float range, float val, char *text);
EdUIItem *eduiItemSliderCreateInt(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb, int min, int range, int val, char *text);
EdUIItem *eduiItemNumberCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb, float min, float range, float val, char *text);
EdUIItem *eduiItemColourSliderCreate(void *data, EdUIColours *colours, int param, EdUIItemCbFn *cb, float min, float range, float val, unsigned char r, unsigned char g, unsigned char b, char *text);
void cbSel(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbSubMenu(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void cbGradChange(EdUIMenu *menu, EdUIItem *item, unsigned int buttons);
void CreateTestMenu(NUFNT *font);
void TestMenu(NUPAD *pad);

/* Our name for the editor camera state record. */
typedef struct edcam_s {
    NUVEC pos;
    NUANG ang_x;
    NUANG ang_y;
    float dist;
    NUVEC snap_origin;
    NUVEC snap_step;
    NUANG snap_ang_step_x; /* guess */
    NUANG snap_ang_step_y; /* guess */
    NUVEC snap_pos;
    NUANG snap_ang_x;
    NUANG snap_ang_y;
    float speed_up;
    float speed_xz;
    float speed_down;
    int ang_speed_x;
    int ang_speed_y;
    float dist_speed;
    float min_dist;
    float auto_pos_base;
    float auto_pos_scale;
    float auto_dist_base;
    float auto_dist_scale;
    int adjust_x : 1;
    int adjust_y : 1;
    int adjust_z : 1;
    int adjust_ax : 1;
    int adjust_ay : 1;
    int adjust_dist : 1;
} EdCam;

extern EdCam *ed_cam;

/* Editor camera (edcam.c) */
void edcamMove(NUPAD *pad);
void edcamSetSpeed(float speed_up, float speed_xz, float speed_down, float dist_speed);
void edcamSetAutoSpeed(float pos_base, float pos_scale, float dist_base, float dist_scale);
void edcamSetAdjustFreedom(int x, int y, int z, int ax, int ay, int dist);
void edcamSet(void);
void edcamSetPos(NUVEC *pos);
void edcamSetAng(NUANG ang_x, NUANG ang_y);
void edcamSetDist(float dist);
float edcamGetDist(void);
void edcamSetPosAng(NUVEC *pos, NUANG ang_x, NUANG ang_y);
void edcamGetPosAng(NUVEC *pos, NUANG *ang_x, NUANG *ang_y);
void edcamGetPosAngSnap(NUVEC *pos, NUANG *ang_x, NUANG *ang_y);
NUVEC *edcamGetPosPointer(void);

/* Editor main (edmain.c) */
void edmainRender(void);
void edmainSetCamera(NUMTX *mtx);
void edmainWriteLevelFile(void);
void edmainReadLevelFile(void);
void edmainReadLevelFileChunk(EDREG *reg);
void popmcbCancel(EdUIMenu *menu);
void popmcbOkay(EdUIMenu *menu, EdUIItem *item);
void cbMMEditorConfig(EdUIMenu *menu, EdUIItem *item);
void cbmcfgCancel(EdUIMenu *menu);
void cbmcfgCameraSpeed(EdUIMenu *menu, EdUIItem *item);
void cbSetAutoSpeed(EdUIMenu *menu, EdUIItem *item);
void edmainCreateMainMenu(void);
int edmainMainMenuProc(NUPAD *pad, float dt);
void edmainMainMenuRender(void);
void edmainSetReturn(int ret);
int edmainRegister(EDREG *reg);
int edmainProcess(NUPAD *pad, float dt);
void edmainExtCamera(NUCAMERA *cam);
void edmainInit(NUFNT *font, char *levelfile);
void edmainClose(void);
void edmainRegisterLocVec(NUVEC *loc);
NUVEC *edmainQueryLocVec(void);
void cbMMRegSel(EdUIMenu *menu, EdUIItem *item);
void cbMMCancel(EdUIMenu *menu);
void cbMMReturnToApp(EdUIMenu *menu, EdUIItem *item);

#endif
