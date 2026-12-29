#ifndef EDPTL_H
#define EDPTL_H

#include "nu2.h"

#define EDPP_MAX_PTLS 1024
#define EDPP_MAX_TYPES 256
#define EDPP_MAX_COPY_SOURCES 8
#define EDPP_HANDLE_FREE (-1)
#define EDPP_HANDLE_SHELVED 99999

/* Particle editor instance record (0x4C bytes). Struct and field names are ours. */
typedef struct {
    NUVEC pos;          /* 0x00 */
    int type;           /* 0x0C */
    int handle;         /* 0x10 */
    short rotz;         /* 0x14 */
    short roty;         /* 0x16 */
    short emitrotz;     /* 0x18 */
    short emitroty;     /* 0x1A */
    int offset;         /* 0x1C */
    char name[16];      /* 0x20 */
    int trigger_type;   /* 0x30 */
    int trigger_id;     /* 0x34 */
    float trigger_var;  /* 0x38 */
    short refrotz;      /* 0x3C */
    short refroty;      /* 0x3E */
    float refoff;       /* 0x40 */
    float refbounce;    /* 0x44 */
    short group_id;     /* 0x48 */
    char page_id;       /* 0x4A */
} EdppPtl;

/* Editor UI menu record (partial layout). Struct and field names are ours. */
typedef struct EdMenu_s EdMenu;
typedef struct EdMenuItem_s EdMenuItem;
struct EdMenu_s {
    int pad0[2];                                    /* 0x00 */
    EdMenuItem *cur_item;                           /* 0x08 */
    int pad0b[2];                                   /* 0x0C */
    int x;                                          /* 0x14 */
    int y;                                          /* 0x18 */
    int pad1[3];                                    /* 0x1C */
    void (*cancel_cb)(EdMenu *menu, EdMenu *child); /* 0x28 */
    int pad2[2];                                    /* 0x2C */
    EdMenu *attached;                               /* 0x34 */
};

/* Editor UI menu item record (partial layout). Struct and field names are ours. */
struct EdMenuItem_s {
    int pad0[3];        /* 0x00 */
    unsigned int id;    /* 0x0C */
    int flags;          /* 0x10 */
    int pad1[12];       /* 0x14 */
    char text[256];     /* 0x44 */
    char pad2[10];      /* 0x144 */
    short max_len;      /* 0x14E */
};

/* Editor UI slider item record (partial layout). Struct and field names are ours. */
typedef struct {
    int pad0[3];        /* 0x00 */
    unsigned int id;    /* 0x0C */
    int pad1[13];       /* 0x10 */
    float min;          /* 0x44 */
    float max;          /* 0x48 */
    float value;        /* 0x4C */
} EdSliderItem;

/* Editor UI gradient picker item record (partial layout). Struct and field names are ours. */
typedef struct {
    int pad0[3];        /* 0x00 */
    int id;             /* 0x0C */
    int pad1[13];       /* 0x10 */
    void *stages;       /* 0x44 */
} EdGradItem;

/* Editor UI texture picker item record (partial layout). Struct and field names are ours. */
typedef struct {
    int pad0[3];        /* 0x00 */
    int id;             /* 0x0C */
    int pad1[13];       /* 0x10 */
    float u1;           /* 0x44 */
    float u2;           /* 0x48 */
    float v1;           /* 0x4C */
    float v2;           /* 0x50 */
    int pad2;           /* 0x54 */
    NUMTL *mtl;         /* 0x58 */
} EdTexturePickItem;

/* Editor UI toggle item record (partial layout). Struct and field names are ours. */
typedef struct {
    int pad0[3];            /* 0x00 */
    unsigned int id;        /* 0x0C */
    unsigned int state : 1; /* 0x10 */
} EdToggleItem;

/* Editor UI item creation style/colour block (0x10 bytes, guess). Struct and field names are ours. */
typedef struct {
    unsigned int col[4];
} EdItemStyle;

/* Gradient picker control point (0x24 bytes). Struct and field names are ours. */
typedef struct {
    float t;            /* 0x00 */
    int pad0[3];        /* 0x04 */
    float r;            /* 0x10 */
    float g;            /* 0x14 */
    float b;            /* 0x18 */
    int pad1[2];        /* 0x1C */
} EdGradPoint;

/* External debris, font and editor data */
extern debinftype *debtab[];
extern debinftype effecttypes[];
extern debkeydatatype debkeydata[];
extern NUMTL *DebMat[];
extern uv1deb *(*gensorttab[])();
extern void (*gencodetab[])();
extern int debris_render_group;
extern int freeDmaDebType;
extern PartHeader *DmaDebTypes[];
extern char edbits_particle_page;
extern char edbits_general_save_directory[];
extern char edbits_general_save_name[];
extern char edbits_general_save_extension[];
extern char edbits_level_save_directory[];
extern char edbits_level_save_name[];
extern char edbits_level_save_extension[];
extern NUFNT *app_fnt;
extern EdItemStyle edblack;
extern EdItemStyle edgrey;
extern EdMenuItem *edui_last_item;
extern NUVEC entry_position;
extern NUCAMERA global_camera;
extern int edSfxAllCount;

/* Particle editor globals */
extern int edpp_types_used;
extern int edpp_create_type;
extern int edpp_instances_used;
extern float edpp_scale_factor;
extern int edpp_copy_mode;
extern float edpp_copy_size;
extern int edpp_copy_enclosed;
extern int edpp_copy_source_count;
extern int edpp_dpad_mode;
extern int edpp_emitrotz;
extern int edpp_emitroty;
extern int edpp_rotz;
extern int edpp_roty;
extern int edpp_offset;
extern int edpp_refrotz;
extern int edpp_refroty;
extern int edpp_copyrotz;
extern int edpp_copyroty;
extern int edptl_count;
extern int edptl_clipboard_entry;
extern EdGradItem *grad_item;
extern EdGradItem *grad_alpha_item;
extern int superscale;
extern EdGradItem *grad_size_w_item;
extern EdGradItem *grad_size_h_item;
extern EdSliderItem *grad_size_min_item;
extern EdSliderItem *grad_size_max_item;
extern EdGradItem *grad_rot_item;
extern EdSliderItem *grad_rot_min_item;
extern EdSliderItem *grad_rot_max_item;
extern EdSliderItem *grad_jib_x_freq_item;
extern EdSliderItem *grad_jib_x_amp_item;
extern EdSliderItem *grad_jib_y_freq_item;
extern EdSliderItem *grad_jib_y_amp_item;
extern EdGradItem *coll_env_item;
extern int edpp_page_used[8];
extern int edpp_page_scene[8];
extern int edpp_copy_source[EDPP_MAX_COPY_SOURCES];
extern EdppPtl edpp_ptls[EDPP_MAX_PTLS];
extern NUVEC edpp_cam_pos;
extern NUANG edpp_cam_ax;
extern NUANG edpp_cam_ay;
extern NUMTL *edpp_mtl;
extern NUMTL *edpp_boxmtl;
extern int edpp_first_time_this_level;
extern int edpp_nearest;
extern int edpp_curr;
extern int edpp_snap_enabled;
extern char edpp_effect_list;
extern NUVEC edpp_copy_source_vec;
extern EdMenu *edpp_active_menu;
extern EdMenu *ptloptmenu;
extern EdMenu *ptlgcodemenu;
extern EdMenu *ptlvaremitmenu;
extern EdMenu *ptlvarstartmenu; /* guess: unnamed symbol at 0x004655e8 */
extern EdMenu *edpp_change_name_menu; /* guess: unnamed symbol at 0x0046560c */
extern EdMenu *namemenu;
extern EdMenu *changegenratemenu;
extern EdMenu *etimemenu;
extern EdMenu *effectlistmenu;
extern EdMenu *edptl_switch_menu;
extern EdMenu *edptl_switchtype_menu;
extern EdMenu *edptl_group_menu;
extern EdMenu *edptl_page_menu;
extern EdMenu *edptl_drawflag_menu;
extern EdMenu *dpadmodemenu;
extern EdMenu *ptltypemenu;
extern EdMenu *ptlcolmenu;
extern EdMenu *ptljibmenu;
extern EdMenu *edptl_bounce_menu;
extern EdMenu *edptl_ghost_menu;
extern EdMenu *edptl_soundid_menu;
extern EdMenu *edptl_soundcontrol_menu;
extern EdMenu *edptl_soundx_menu;
extern EdMenu *edptl_sounds_menu;
extern EdMenu *collmenu;
extern EdMenu *ptlsizemenu;
extern EdMenu *ptlrotmenu;
extern EdMenu *ptlcutoffmenu;
extern EdMenu *edptl_scaleeffect_menu;
extern EdMenu *sscalemenu;
extern EdMenu *textureselectmenu;
extern EdMenu *texturemenu;
extern EdMenu *emittimemenu;
extern EdMenu *ptlemitvelmenu;
extern EdMenu *ptlgravmenu;
extern EdMenu *messagemenu;
extern EdMenu *confirmmenu;
extern EdMenu *filenamemenu;
extern EdMenu *loadeffectsmenu;
extern EdMenu *mergeeffectsmenu;
extern EdMenu *deleteeffectsmenu;
extern EdMenu *memcardmenu;
extern EdMenu *ptlclipmenu;
extern EdMenu *ptldatamenu;
extern EdMenu *ptlemitmenu;
extern EdMenu *ptlgsortmenu;
extern char mcfilename[];
extern sceMcTblGetDir mcdir[];
extern int mctype;
extern int mcfree;
extern int mcformat;
extern int mcresult;

/* External rendering, font, debris, editor UI and sphere functions */
void NuRndrLine2di(int x0, int y0, int x1, int y1, int colour, NUMTL *mtl);
void NuFntSet(NUFNT *fnt);
void NuFntSetPen(int colour);
void NuFntPrintEx(int x, int y, int flags, char *format, ...);
void edmainRegisterLocVec(NUVEC *loc);
NUVEC *edmainQueryLocVec(void);
void AddDebrisEffect(int *key, int type, float x, float y, float z);
int LookupDebrisEffectPage(char *name, char page);
void DebFreeInstantly(int *key);
void DebReAlloc(debkeydatatype *keydata, int count);
void DebUpdateEffect(debinftype *info); /* guess: symbol at 0x00216370 hidden behind gcc2_compiled. */
void DebrisOrientation(int key, short rotz, short roty);
void DebrisEmitterOrientation(int key, short emitrotz, short emitroty);
void DebrisStartOffset(int key, int offset);
void DebrisSetTrigger(int key, int trigger_type, int trigger_id, float trigger_var);
void DebrisReflectionOrientation(int key, short refrotz, short refroty, float refoff, float refbounce);
void DebrisSetGroupID(int key, short group_id);
void DebrisSetRoomID(int key, int room_id);
void DebrisEmiterPos(int key, float x, float y, float z);
void edbitsDrawCube(float x, float y, float z, float sx, float sy, float sz,
                    int rotz1, int roty1, int rotz2, int roty2, int colour, NUMTL *mtl);
void edbitsDrawDiagonalCross(float x, float y, float z, float size, unsigned int colour, NUMTL *mtl);
char *edbitsGetSoundName(int id);
void edcamDoInput(void); /* guess: symbol at 0x00241798 hidden behind gcc2_compiled. */
void edcamSet(void);
void edcamSetPos(NUVEC *pos);
void edcamSetPosAng(NUVEC *pos, NUANG ax, NUANG ay);
void edcamGetPosAng(NUVEC *pos, NUANG *ax, NUANG *ay);
void edcamGetPosAngSnap(NUVEC *pos, NUANG *ax, NUANG *ay);
void eduiMenuRender(EdMenu *menu);
void eduiMenuProcess(EdMenu *menu, NUPAD *pad);
int eduiGradPickRead(EdGradItem *item, EdGradPoint *points, int max_points);
void eduiGradStageDelete(EdGradItem *item, void *stage);
void eduiGradStageAddRGB(EdGradItem *item, float t, float r, float g, float b);
EdMenu *eduiMenuCreate(int x, int y, int w, int h, NUFNT *fnt, void (*cancel_cb)(EdMenu *menu), char *title);
void eduiMenuDestroy(EdMenu *menu);
int eduiMenuAttach(EdMenu *parent, EdMenu *child);
void eduiMenuDetach(EdMenu *menu);
int eduiMenuAddItem(EdMenu *menu, EdMenuItem *item);
EdMenuItem *eduiItemSelCreate(int id, void *colour, int flags, int arg3,
                              void (*cb)(), char *title);
EdMenuItem *eduiItemCheckCreate(int id, void *colour, int checked, int flags,
                                void (*cb)(), char *title);
EdMenuItem *eduiItemToggleCreate(int id, void *colour, int state, int flags,
                                 void (*cb)(), char *title);
EdMenuItem *eduiItemGradPickCreate(int id, void *colour, void (*cb)(), char *title);
EdMenuItem *eduiItemGreyGradPickCreate(int id, void *colour, void (*cb)(), char *title);
EdMenuItem *eduiItemTexturePickCreate(int id, void *colour, void (*cb)(), char *title);
EdMenuItem *eduiItemTextPickCreate(int id, void *colour, void (*cb)(), char *title);
EdMenuItem *eduiItemSliderCreate(int id, void *colour, int flags,
                                 void (*cb)(),
                                 float min, float max, float val, char *title);
EdMenuItem *eduiItemSliderCreateInt(int id, void *colour, int flags,
                                    void (*cb)(),
                                    int min, int max, int val, char *title);
void eduiItemSliderSetFmt(EdMenuItem *item, char *fmt);
void eduiItemSliderSetGranularity(EdMenuItem *item, float granularity);
void CreateMessageMenu(EdMenu *menu, char *message, int type);
void cbPtlSelGCode(EdMenu *menu, EdMenuItem *item);
void cbPtlCancel(EdMenu *menu);
void cbPtlSnapToggle(EdMenu *menu, EdToggleItem *item);
void cbCancelMessageMenu(EdMenu *menu);
void cbCancelChangeGenRateMenu(EdMenu *menu);
void cbCancelChangeETimeMenu(EdMenu *menu);
void cbSelEffectList(EdMenu *menu, EdMenuItem *item);
void cbCancelEffectListMenu(EdMenu *menu);
void edptlcbSetSwitchType(EdMenu *menu, EdMenuItem *item);
void edptlcbSetSwitchId(EdMenu *menu, EdSliderItem *item);
void edptlcbSetSwitchVar(EdMenu *menu, EdSliderItem *item);
void edptlcbCancelSwitchTypeMenu(EdMenu *menu);
void edptlcbCancelSwitchMenu(EdMenu *menu);
void edptlcbSetMasterGroup(EdMenu *menu, EdSliderItem *item);
void edptlcbSetGroup(EdMenu *menu, EdSliderItem *item);
void edptlcbSetDrawflag(EdMenu *menu, EdMenuItem *item);
void edptlcbCancelDrawflagMenu(EdMenu *menu);
void edptlcbCancelGroupMenu(EdMenu *menu);
void edptlcbCancelPageMenu(EdMenu *menu);
void edptlcbSetDpadMode(EdMenu *menu, EdMenuItem *item);
void edptlcbCancelDpadModeMenu(EdMenu *menu);
void cbPtlSelType(EdMenu *menu, EdMenuItem *item);
void cbPtlCancelTypeMenu(EdMenu *menu);
void edptlcbChangeDistortX(EdMenu *menu, EdSliderItem *item);
void edptlcbChangeDistortY(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelColMenu(EdMenu *menu);
void cbPtlCancelJibMenu(EdMenu *menu);
void edptlcbApplyBounceOffset(EdMenu *menu, EdSliderItem *item);
void edptlcbApplyBounceFactor(EdMenu *menu, EdSliderItem *item);
void edptlcbCancelBounceMenu(EdMenu *menu);
void edptlcbApplyGhostTime(EdMenu *menu, EdSliderItem *item);
void edptlcbCancelGhostMenu(EdMenu *menu);
void edptlcbSetSoundID(EdMenu *menu, EdMenuItem *item);
void edptlcbCancelSoundIDMenu(EdMenu *menu);
void edptlcbSetSoundControl(EdMenu *menu, EdMenuItem *item);
void edptlcbCancelSoundControlMenu(EdMenu *menu);
void edptlcbCancelSoundXMenu(EdMenu *menu);
void edptlcbChangeSoundDelay(EdMenu *menu, EdSliderItem *item);
void edptlcbCancelSoundsMenu(EdMenu *menu);
void edptlcbQuickSetSoundID(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelCollMenu(EdMenu *menu);
void cbChangeNumCollSpheres(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelSizeMenu(EdMenu *menu);
void cbPtlCancelRotMenu(EdMenu *menu);
void cbPtlCancelCutOffMenu(EdMenu *menu);
void cbPtlChangeCutOff(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeCutOn(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeDrawCutOff(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeX(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelVarEmitMenu(EdMenu *menu);
void cbPtlCancelVarStartMenu(EdMenu *menu);
void edptlcbSetScaleFactor(EdMenu *menu, EdSliderItem *item);
void edptlcbCancelScaleEffectMenu(EdMenu *menu);
void cbPtlChangeSScale(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelSScaleMenu(EdMenu *menu);
void cbPtlCancelTextureMenu(EdMenu *menu);
void cbPtlCancelEmitTimeMenu(EdMenu *menu);
void cbPtlCancelEmitVelMenu(EdMenu *menu);
void cbPtlChangeEmitVel(EdMenu *menu, EdSliderItem *item);
void cbPtlCancelGravMenu(EdMenu *menu);
void cbPtlChangeGrav(EdMenu *menu, EdSliderItem *item);
void EdFileSetMedia(int media);
int EdFileOpen(char *filename, NUFILEMODE mode);
int EdFileClose(void);
void EdFileWrite(void *data, int size);
void EdFileWriteFloat(float val);
void EdFileWriteInt(int val);
void EdFileWriteShort(short val);
void EdFileWriteChar(char val);
void EdFileRead(void *data, int size);
float EdFileReadFloat(void);
int EdFileReadInt(void);
short EdFileReadShort(void);
char EdFileReadChar(void);
void edppStartPage(char page);
void edppStopPage(char page);
void edppClearPage(char page);
void edppDetermineNearest(float max_dist);
void SphereDraw(NUVEC *pos, float radius, float alpha);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcFormat(int port, int slot);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcDelete(int port, int slot, const char *name);
int sceMcSync(int mode, int *cmd, int *result);
void cbMemCardCancelLoadEffectsMenu(EdMenu *menu);
void cbMemCardCancelMergeEffectsMenu(EdMenu *menu);
void cbMemCardCancelDeleteEffectsMenu(EdMenu *menu);
void cbCancelMemCardMenu(EdMenu *menu);
void cbChangeFileNameMenu(EdMenu *menu, EdMenuItem *item);
void cbCancelChangeFileNameMenu(EdMenu *menu);
void cbMemCardEraseConfirm(EdMenu *menu, EdMenuItem *item);
void cbMemCardErase(EdMenu *menu, EdMenuItem *item);
void cbCancelConfirmMenu(EdMenu *menu);
void cbConfirmMenuNo(EdMenu *menu, EdMenuItem *item);
void edptlcbCancelClipboardMenu(EdMenu *menu);
void edptlcbPasteClipboard(EdMenu *menu, EdMenuItem *item);
void edptlcbEmptyClipboard(EdMenu *menu, EdMenuItem *item);
void edptlcbCutClipboard(EdMenu *menu, EdMenuItem *item);
void cbPtlCancelDataMenu(EdMenu *menu);
void cbChangeNameMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlCancelEmitMenu(EdMenu *menu);
void cbPtlCancelGSortMenu(EdMenu *menu);

/* Particle editor functions */
void edppRegisterPointerToGameCharLocation(NUVEC *loc);
int edppPtlCreate(NUVEC *pos, int type);
int edppPtlCreateCopy(NUVEC *pos, int src);
int edppPtlPlace(int idx, NUVEC *pos);
int edppPtlChangeType(int idx, int type);
void edppMultipleCopyCopy(void);
void edppMultipleCopyPaste(void);
void edppDoInput(NUPAD *pad);
void edppDrawSpheres(debinftype *info, int key);
void edppDrawCursor(void);
void edppHighlightNearest(void);
void edppRender(void);
void cbPtlApplyGrad(EdMenu *menu, EdMenuItem *item);
void cbChangeName(EdMenu *menu, EdMenuItem *item);
void cbCancelChangeNameMenu(EdMenu *menu);
void cbPtlDeleteEffect(EdMenu *menu);
void cbPtlAddEffect(EdMenu *menu);
void cbPtlCopyEffect(EdMenu *menu);
void edptlcbApplyNumGhosts(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeY(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeZ(EdMenu *menu, EdSliderItem *item);
void UpdateTotalPtls(debinftype *info);
void cbPtlChangeGenRate(EdMenu *menu, EdSliderItem *item);
void cbChangeGenRateMenu(EdMenu *menu);
void cbPtlChangeETime(EdMenu *menu, EdSliderItem *item);
void cbChangeETimeMenu(EdMenu *menu);
void cbPtlApplyJib(EdMenu *menu, EdMenuItem *item);
void cbPtlCopySize(EdMenu *menu, EdMenuItem *item);
void cbPtlApplySize(EdMenu *menu, EdMenuItem *item);
void cbPtlApplyRot(EdMenu *menu, EdMenuItem *item);
void cbPtlSelGSort(EdMenu *menu, EdMenuItem *item);
void cbEffectListMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbSwitchTypeMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbSwitchMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbDrawflagMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbGroupMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbStartPage(EdMenu *menu, EdMenuItem *item);
void edptlcbStopPage(EdMenu *menu, EdMenuItem *item);
void edptlcbClearPage(EdMenu *menu, EdMenuItem *item);
void edptlcbPageMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbDpadModeMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbJumpToGameLocation(EdMenu *menu, EdMenuItem *item);
void cbPtlTypeMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlColMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlJibMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbBounceMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbGhostMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlDefaultCollEnv(EdMenu *menu);
void cbPtlApplyCollEnv(EdMenu *menu, EdMenuItem *item);
void edptlcbSoundIDMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbSoundControlMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbSoundXMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbSoundsMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlCollMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlSizeMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlRotMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlCutOffMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlVarEmitMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlVarStartMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbApplyScaleFactor(EdMenu *menu);
void edptlcbScaleEffectMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlSScaleMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlChangeTextureSelect(EdMenu *menu, EdTexturePickItem *item);
void cbPtlTextureSelectMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlSelTextureType(EdMenu *menu, EdMenuItem *item);
void cbPtlTextureMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlChangeIvalOn(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeIvalOnRan(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeIvalOff(EdMenu *menu, EdSliderItem *item);
void cbPtlChangeIvalOffRan(EdMenu *menu, EdSliderItem *item);
void cbPtlEmitTimeMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlEmitVelMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlGravMenu(EdMenu *menu, EdMenuItem *item);
void cbChangeFileName(EdMenu *menu, EdMenuItem *item);
int edppSaveEffects(char *filename, char list);
void cbFileSaveEffects(EdMenu *menu);
void FileLoadSingleEffectType(debinftype *info, int version, char listid);
void edppRestartAllEffectsInLevel(void);
void cbFileLoadEffects(EdMenu *menu);
int edppMemCardSaveEffects(char *filename, char list);
void cbMemCardSaveEffects(EdMenu *menu);
void cbMemCardSaveEffectTypes(EdMenu *menu);
void MemCardLoadSingleEffectType(debinftype *info, int version, char listid);
int edppMemCardLoadEffects(char *filename, char list);
void cbMemCardLoadEffects(EdMenu *menu, EdMenuItem *item);
void cbMemCardLoadEffectsMenu(EdMenu *menu, EdMenuItem *item);
int edppMemCardMergeEffects(char *filename, char list);
void cbMemCardMergeEffects(EdMenu *menu, EdMenuItem *item);
void cbMemCardMergeEffectsMenu(EdMenu *menu, EdMenuItem *item);
void cbMemCardDeleteEffects(EdMenu *menu, EdMenuItem *item);
void cbMemCardDeleteEffectsMenu(EdMenu *menu, EdMenuItem *item);
void cbMemCardMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbClipboardMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlDataMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlEmitMenu(EdMenu *menu, EdMenuItem *item);
void cbPtlGSortMenu(EdMenu *menu, EdMenuItem *item);
void edptlcbResetParticles(EdMenu *menu, EdMenuItem *item);
void edppInit(void);
void edppClose(void);
void edppDestroyAllEffects(void);
void edppPtlDestroy(int idx);
void edppPtlShelve(int idx);
void edppDestroyAllPages(void);
void edppMultipleCopyClear(void);
int edppProc(NUPAD *pad);
void edppEnter(void);
void edppApply(void);

#endif
