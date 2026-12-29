#ifndef EDBITS_H
#define EDBITS_H

#include "nu2.h"

/* Sound effect table entry used by edbits (0x30 bytes). Struct and field names are ours. */
typedef struct {
    char name[16];          /* 0x00 */
    unsigned short pitch;   /* 0x10 */
    unsigned short vol;     /* 0x12 */
    int pad[7];             /* 0x14 */
} EdSfxInfo;

/* External sound state and 3D playback */
extern int nusound_enabled;
void NuSoundPlay3d(NUVEC *pos, int id, int left, int right, int pitch);

/* Editor utility globals */
extern char edbits_level_filename[256];
extern char edbits_general_save_directory[256];
extern char edbits_general_save_name[256];
extern char edbits_general_save_extension[256];
extern char edbits_level_save_directory[256];
extern char edbits_level_save_name[256];
extern char edbits_level_save_extension[256];
extern int edbits_particle_page;
extern int edqseed;
extern int edbitsSfxVol;
extern unsigned char edbits_what_game;
extern EdSfxInfo *edSfxGlobalTab;
extern EdSfxInfo *edSfxLevelTab;
extern int edSfxAllCount;
extern int edSfxGlobalCount;
extern NUGSCENE *edbits_base_scene;

/* Editor utility functions */
void edbitsRegisterSaveFormat(char *gen_dir, char *gen_name, char *gen_ext,
                              char *lvl_dir, char *lvl_name, char *lvl_ext);
void edbitsDrawCube(float x, float y, float z, float sx, float sy, float sz,
                    int rotz1, int roty1, int rotz2, int roty2, int colour, NUMTL *mtl);
void edbitsSoundPlay(NUVEC *pos, int id);
int edqrand(void);
void edbitsRegisterLevel(char *filename, int what_game);
void edbitsRegisterSfx(EdSfxInfo *global_tab, EdSfxInfo *level_tab, int global_count, int all_count);
void edbitsRegisterBaseScene(NUGSCENE *scene);
void edbitsRegisterParticlePage(int page);
void edbitsDrawDiagonalCross(float x, float y, float z, float size, unsigned int colour, NUMTL *mtl);
void edbitsDrawCross(float x, float y, float z, float size, unsigned int colour, NUMTL *mtl);
int edbitsLookupSoundFX(char *name);
char *edbitsGetSoundName(int id);
void edbitsDrawCircleXY(NUVEC *pos, float radius, int colour, NUMTL *mtl);
void edbitsDrawCircleTilted(NUVEC *pos, float radius, int colour, NUMTL *mtl, int rotz, int roty);
int edbitsLookupInstance(char *name, NUGSCENE *scene);
void edbitsSetSoundFxVolume(int vol);

#endif
