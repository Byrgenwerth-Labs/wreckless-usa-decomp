#include "edbits.h"

/* Registers the directory, base name, and extension strings for general and level editor saves. */
void edbitsRegisterSaveFormat(char *gen_dir, char *gen_name, char *gen_ext,
                              char *lvl_dir, char *lvl_name, char *lvl_ext)
{
    if (gen_dir != NULL) {
        NuStrCpy(edbits_general_save_directory, gen_dir);
    } else {
        edbits_general_save_directory[0] = 0;
    }
    if (gen_name != NULL) {
        NuStrCpy(edbits_general_save_name, gen_name);
    } else {
        edbits_general_save_name[0] = 0;
    }
    if (gen_ext != NULL) {
        NuStrCpy(edbits_general_save_extension, gen_ext);
    } else {
        edbits_general_save_extension[0] = 0;
    }
    if (lvl_dir != NULL) {
        NuStrCpy(edbits_level_save_directory, lvl_dir);
    } else {
        edbits_level_save_directory[0] = 0;
    }
    if (lvl_name != NULL) {
        NuStrCpy(edbits_level_save_name, lvl_name);
    } else {
        edbits_level_save_name[0] = 0;
    }
    if (lvl_ext != NULL) {
        NuStrCpy(edbits_level_save_extension, lvl_ext);
    } else {
        edbits_level_save_extension[0] = 0;
    }
}

/* Draws a wireframe cube centred at (x, y, z) scaled by (sx, sy, sz) and rotated by two Z/Y pairs. */
void edbitsDrawCube(float x, float y, float z, float sx, float sy, float sz,
                    int rotz1, int roty1, int rotz2, int roty2, int colour, NUMTL *mtl)
{
    NUVTX_TC1 vtx[2];
    NUVEC p1;
    NUVEC p2;
    float pts[60] = {
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };
    int i;
    int j;

    for (i = 0; i < 60; i += 15) {
        for (j = 0; j < 12; j += 3) {
            p1.x = sx * pts[i + j];
            p1.y = sy * pts[i + j + 1];
            p1.z = sz * pts[i + j + 2];
            p2.x = sx * pts[i + j + 3];
            p2.y = sy * pts[i + j + 4];
            p2.z = sz * pts[i + j + 5];

            NuVecRotateZ(&p1, &p1, rotz1);
            NuVecRotateY(&p1, &p1, roty1);
            NuVecRotateZ(&p1, &p1, rotz2);
            NuVecRotateY(&p1, &p1, roty2);

            NuVecRotateZ(&p2, &p2, rotz1);
            NuVecRotateY(&p2, &p2, roty1);
            NuVecRotateZ(&p2, &p2, rotz2);
            NuVecRotateY(&p2, &p2, roty2);

            vtx[0].pnt.x = x + p1.x;
            vtx[0].pnt.y = y + p1.y;
            vtx[0].pnt.z = z + p1.z;
            vtx[1].pnt.x = x + p2.x;
            vtx[1].pnt.y = y + p2.y;
            vtx[1].pnt.z = z + p2.z;
            vtx[0].diffuse = colour;
            vtx[1].diffuse = colour;

            NuRndrLine3d(vtx, mtl, NULL);
        }
    }
}

/* Plays a spatial sound at the editor volume. Both game branches use the same
 * pitch and volume fields in this build. */
void edbitsSoundPlay(NUVEC *pos, int id)
{
    int level_index;

    if (nusound_enabled) {
        if (edbits_what_game == 2 || edbits_what_game == 3) {
            if (id < edSfxGlobalCount) {
                NuSoundPlay3d(pos, id,
                              (edSfxGlobalTab[id].vol * edbitsSfxVol) / 100,
                              (edSfxGlobalTab[id].vol * edbitsSfxVol) / 100,
                              edSfxGlobalTab[id].pitch);
            } else {
                level_index = id - edSfxGlobalCount;
                NuSoundPlay3d(pos, id,
                              (edSfxLevelTab[level_index].vol * edbitsSfxVol) / 100,
                              (edSfxLevelTab[level_index].vol * edbitsSfxVol) / 100,
                              edSfxLevelTab[level_index].pitch);
            }
        } else {
            if (id < edSfxGlobalCount) {
                NuSoundPlay3d(pos, id,
                              (edSfxGlobalTab[id].vol * edbitsSfxVol) / 100,
                              (edSfxGlobalTab[id].vol * edbitsSfxVol) / 100,
                              edSfxGlobalTab[id].pitch);
            } else {
                level_index = id - edSfxGlobalCount;
                NuSoundPlay3d(pos, id,
                              (edSfxLevelTab[level_index].vol * edbitsSfxVol) / 100,
                              (edSfxLevelTab[level_index].vol * edbitsSfxVol) / 100,
                              edSfxLevelTab[level_index].pitch);
            }
        }
    }
}

/* Advances the 16-bit linear congruential editor PRNG and returns the new seed. */
int edqrand(void)
{
    edqseed = (edqseed * 0x24cd + 1) & 0xffff;
    return edqseed;
}

/* Registers the current level filename and game identifier for editor utilities. */
void edbitsRegisterLevel(char *filename, int what_game)
{
    if (filename != NULL) {
        NuStrCpy(edbits_level_filename, filename);
    } else {
        edbits_level_filename[0] = 0;
    }
    edbits_what_game = what_game;
}

/* Registers the global and level sound effect tables and counts. */
void edbitsRegisterSfx(EdSfxInfo *global_tab, EdSfxInfo *level_tab, int global_count, int all_count)
{
    edSfxGlobalTab = global_tab;
    edSfxLevelTab = level_tab;
    edSfxGlobalCount = global_count;
    edSfxAllCount = all_count;
}

/* Registers the base scene pointer used by editor utilities. */
void edbitsRegisterBaseScene(NUGSCENE *scene)
{
    edbits_base_scene = scene;
}

/* Registers the active particle page index used by editor utilities. */
void edbitsRegisterParticlePage(int page)
{
    edbits_particle_page = page;
}

/* Draws a 3D diagonal cross of four corner-to-corner lines centred at (x, y, z). */
void edbitsDrawDiagonalCross(float x, float y, float z, float size, unsigned int colour, NUMTL *mtl)
{
    NUVTX_TC1 vtx[2];
    float axes[12] = {
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f
    };
    int i;

    for (i = 0; i < 12; i += 3) {
        vtx[0].diffuse = colour;
        vtx[1].diffuse = colour;
        vtx[0].pnt.x = x + size * axes[i];
        vtx[0].pnt.y = y + size * axes[i + 1];
        vtx[0].pnt.z = z + size * axes[i + 2];
        vtx[1].pnt.x = x - size * axes[i];
        vtx[1].pnt.y = y - size * axes[i + 1];
        vtx[1].pnt.z = z - size * axes[i + 2];
        NuRndrLine3d(vtx, mtl, NULL);
    }
}

/* Draws an axis-aligned 3D cross of three lines centred at (x, y, z). */
void edbitsDrawCross(float x, float y, float z, float size, unsigned int colour, NUMTL *mtl)
{
    NUVTX_TC1 vtx[2];
    float axes[9] = {
        1.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 1.0f
    };
    int i;

    for (i = 0; i < 9; i += 3) {
        vtx[0].diffuse = colour;
        vtx[1].diffuse = colour;
        vtx[0].pnt.x = x + size * axes[i];
        vtx[0].pnt.y = y + size * axes[i + 1];
        vtx[0].pnt.z = z + size * axes[i + 2];
        vtx[1].pnt.x = x - size * axes[i];
        vtx[1].pnt.y = y - size * axes[i + 1];
        vtx[1].pnt.z = z - size * axes[i + 2];
        NuRndrLine3d(vtx, mtl, NULL);
    }
}

/* Looks up a sound effect index by its 15-character name prefix in the level table then global table, returning -1 if not found. */
int edbitsLookupSoundFX(char *name)
{
    int i;

    if (edSfxLevelTab != NULL) {
        for (i = 0; i < edSfxAllCount - edSfxGlobalCount; i++) {
            if (strncmp(edSfxLevelTab[i].name, name, 15) == 0) {
                return i + edSfxGlobalCount;
            }
        }
    }
    if (edSfxGlobalTab != NULL) {
        for (i = 0; i < edSfxGlobalCount; i++) {
            if (strncmp(edSfxGlobalTab[i].name, name, 15) == 0) {
                return i;
            }
        }
    }
    return -1;
}

/* Returns the name string of the sound effect with the given index from the global or level SFX table. */
char *edbitsGetSoundName(int id)
{
    if (id < edSfxGlobalCount) {
        return edSfxGlobalTab[id].name;
    } else {
        return edSfxLevelTab[id - edSfxGlobalCount].name;
    }
}

#define EDBITS_CIRCLE_SEGMENTS 10

/* Draws a 10-segment horizontal wireframe circle in the XZ plane centred at pos. Float parameter order is a guess. */
void edbitsDrawCircleXY(NUVEC *pos, float radius, int colour, NUMTL *mtl)
{
    NUVTX_TC1 vtx[2];
    int i;

    vtx[1].pnt.x = pos->x;
    vtx[1].pnt.y = pos->y;
    vtx[1].pnt.z = pos->z + radius;
    vtx[0].diffuse = colour;
    vtx[1].diffuse = colour;

    for (i = 1; i <= EDBITS_CIRCLE_SEGMENTS; i++) {
        vtx[0].pnt = vtx[1].pnt;
        vtx[1].pnt.y = pos->y;
        vtx[1].pnt.x = pos->x + SIN16((i * NU_TURN) / EDBITS_CIRCLE_SEGMENTS) * radius;
        vtx[1].pnt.z = pos->z + COS16((i * NU_TURN) / EDBITS_CIRCLE_SEGMENTS) * radius;
        NuRndrLine3d(vtx, mtl, NULL);
    }
}

/* Draws a 10-segment wireframe circle centred at pos and rotated by rotz then roty. Float parameter order is a guess. */
void edbitsDrawCircleTilted(NUVEC *pos, float radius, int colour, NUMTL *mtl, int rotz, int roty)
{
    NUVTX_TC1 vtx[2];
    int i;

    vtx[1].pnt.x = 0.0f;
    vtx[1].pnt.y = 0.0f;
    vtx[1].pnt.z = radius;
    NuVecRotateZ(&vtx[1].pnt, &vtx[1].pnt, rotz);
    NuVecRotateY(&vtx[1].pnt, &vtx[1].pnt, roty);
    vtx[1].pnt.x += pos->x;
    vtx[1].pnt.y += pos->y;
    vtx[1].pnt.z += pos->z;
    vtx[0].diffuse = colour;
    vtx[1].diffuse = colour;

    for (i = 1; i <= EDBITS_CIRCLE_SEGMENTS; i++) {
        vtx[0].pnt = vtx[1].pnt;
        vtx[1].pnt.x = SIN16((i * NU_TURN) / EDBITS_CIRCLE_SEGMENTS) * radius;
        vtx[1].pnt.y = 0.0f;
        vtx[1].pnt.z = COS16((i * NU_TURN) / EDBITS_CIRCLE_SEGMENTS) * radius;
        NuVecRotateZ(&vtx[1].pnt, &vtx[1].pnt, rotz);
        NuVecRotateY(&vtx[1].pnt, &vtx[1].pnt, roty);
        vtx[1].pnt.x += pos->x;
        vtx[1].pnt.y += pos->y;
        vtx[1].pnt.z += pos->z;
        NuRndrLine3d(vtx, mtl, NULL);
    }
}

/* Looks up a special instance index by its 19-character name prefix in a scene, returning -1 if not found. */
int edbitsLookupInstance(char *name, NUGSCENE *scene)
{
    int i;

    if (scene != NULL) {
        for (i = 0; i < scene->numspecial; i++) {
            if (strncmp(scene->specials[i].name, name, 19) == 0) {
                return i;
            }
        }
    }
    return -1;
}

/* Sets the master sound effect volume percentage used by edbitsSoundPlay. */
void edbitsSetSoundFxVolume(int vol)
{
    edbitsSfxVol = vol;
}
