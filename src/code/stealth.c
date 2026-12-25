// stealth.c -- cameras, objects, materials and rectangles: the layer between the game and Traveller's Tales'
// library nu2. Angles are 0x10000 for a whole turn

#include "common.h"

int TRUE_3D = 0;
float translator = 0.34f;
float rotator = -350.0f;
int alpha_fade;
SS_CAMERA_TYPE tc;

NUCOLOUR3 light_cols[3];
NUVEC light_dirs[3];

/*
================
SS_InitCamera

Gives the camera its nu2 camera and makes it the current one. Reports an error if there is none left.
================
*/
void SS_InitCamera(SS_CAMERA_TYPE *ss_camera)
{
    ss_camera->nu_camera = NuCameraCreate();
    if (!ss_camera->nu_camera) {
        NuErrorProlog("code/stealth.c", 22)("unable to allocate nu_camera");
    }
    NuCameraSet(ss_camera->nu_camera);
}

int SS_cmode = 1;
NUVEC light_amb = { 0.5f, 0.5f, 0.5f };

/*
================
SS_SetWorldCamera_int

Turns and moves the nu2 camera as pos and rot say, and makes it the current one. If mode isn't 0,
SS_RestoreWorldCamera will come back to it. With TRUE_3D the camera stands a little to the left and to the
right in turns, one frame each, except camera_2.
================
*/
void SS_SetWorldCamera_int(SS_CAMERA_TYPE *ss_camera, int mode)
{
    NUVEC temp_pos;
    float multiplier;

    ss_camera->nu_camera->mtx = numtx_identity;

    NuMtxRotateZ(&ss_camera->nu_camera->mtx, ss_camera->rot.z);
    NuMtxRotateX(&ss_camera->nu_camera->mtx, ss_camera->rot.x);
    NuMtxRotateY(&ss_camera->nu_camera->mtx, ss_camera->rot.y);

    temp_pos = ss_camera->pos;

    if (TRUE_3D) {
        if (ss_camera != &camera_2) {
            if (Frame_Count % 2) {
                multiplier = -translator;
            } else {
                multiplier = translator;
            }
            temp_pos.x += ss_camera->nu_camera->mtx._00 * multiplier;
            temp_pos.y += ss_camera->nu_camera->mtx._01 * multiplier;
            temp_pos.z += ss_camera->nu_camera->mtx._02 * multiplier;

            if (Frame_Count % 2) {
                multiplier = -rotator;
            } else {
                multiplier = rotator;
            }
            NuMtxRotateY(&ss_camera->nu_camera->mtx, multiplier);
        }
    }

    NuMtxTranslate(&ss_camera->nu_camera->mtx, &temp_pos);

    NuCameraSet(ss_camera->nu_camera);

    if (mode) {
        memcpy(&tc, ss_camera, sizeof(tc));
    }
}

/*
================
SS_SetWorldCamera

Makes a camera the current one. Only the first call after the start of the program or of a mission (SS_cmode)
also remembers it for SS_RestoreWorldCamera.
================
*/
void SS_SetWorldCamera(SS_CAMERA_TYPE *ss_camera)
{
    SS_SetWorldCamera_int(ss_camera, SS_cmode);
    SS_cmode = 0;
}

/*
================
SS_SetWorldCamera_main

Makes a camera the current one and remembers it for SS_RestoreWorldCamera
================
*/
void SS_SetWorldCamera_main(SS_CAMERA_TYPE *ss_camera)
{
    SS_SetWorldCamera_int(ss_camera, 1);
}

/*
================
SS_RestoreWorldCamera

Goes back to the camera that was remembered last, normally by SS_SetWorldCamera_main
================
*/
void SS_RestoreWorldCamera(void)
{
    NuCameraSet(tc.nu_camera);
}

/*
================
SS_InitObject

Loads the model of an object from a file of its own
================
*/
void SS_InitObject(char *file_name, SS_OBJECT_TYPE *ss_object)
{
    ss_object->nu_object = NuHGobjLoad(file_name);
    if (!ss_object->nu_object) {
        NuErrorProlog("code/stealth.c", 96)("unable to load hgo");
    }
}

/*
================
SS_InitObject_GHG

Loads the model of an object into a buffer and moves the buffer's pointer on
================
*/
void SS_InitObject_GHG(char *file_name, SS_OBJECT_TYPE *ss_object, VARIPTR *buff_ptr)
{
    ss_object->nu_object = NuGHGRead(buff_ptr, file_name);
    if (!ss_object->nu_object) {
        NuErrorProlog("code/stealth.c", 104)("unable to load ghg");
    }
}

/*
================
SS_DrawObject

Draws an object with the lights in light_dirs, light_cols and light_amb. ready_rotation_matrix takes the place
of the object's own rotation and scale; it may be NULL. animdata may be NULL as well; time is the place in the
animation, in keyframes.
================
*/
void SS_DrawObject(SS_OBJECT_TYPE *ss_object, NUMTX *ready_rotation_matrix, NUANIMDATA *animdata, float time)
{
    NUMTX mtx_array[256];
    NUMTX temp_mtx;
    short layerlist[] = { 0 };

    NuRndrSetDirectionalLights(light_dirs, light_cols, &light_dirs[1], &light_cols[1], &light_dirs[2], &light_cols[2]);
    NuRndrSetAmbientLight(&light_amb);

    if (!ready_rotation_matrix) {
        temp_mtx = numtx_identity;
        NuMtxSetScale(&temp_mtx, &ss_object->scale);
        NuMtxRotateZ(&temp_mtx, ss_object->rot.z);
        NuMtxRotateX(&temp_mtx, ss_object->rot.x);
        NuMtxRotateY(&temp_mtx, ss_object->rot.y);
    } else {
        temp_mtx = *ready_rotation_matrix;
    }

    NuMtxTranslate(&temp_mtx, &ss_object->pos);

    if (animdata) {
        NuHGobjEvalAnim(ss_object->nu_object, animdata, time, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    } else {
        NuHGobjEval(ss_object->nu_object, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    }
}

/*
================
SS_DrawObjectLocal

Draws an object whose place, rotation and scale are relative to those of ss_object_car. ready_rotation_matrix
is the car's rotation; if it is NULL, the car's own angles count. The rest is as in SS_DrawObject.
================
*/
void SS_DrawObjectLocal(SS_OBJECT_TYPE *ss_object, SS_OBJECT_TYPE *ss_object_car, NUMTX *ready_rotation_matrix,
        NUANIMDATA *animdata, float time)
{
    NUMTX mtx_array[256];
    NUMTX temp_mtx;
    short layerlist[] = { 0 };

    NuRndrSetDirectionalLights(light_dirs, light_cols, &light_dirs[1], &light_cols[1], &light_dirs[2], &light_cols[2]);
    NuRndrSetAmbientLight(&light_amb);

    temp_mtx = numtx_identity;
    NuMtxSetScale(&temp_mtx, &ss_object->scale);
    NuMtxRotateZ(&temp_mtx, ss_object->rot.z);
    NuMtxRotateX(&temp_mtx, ss_object->rot.x);
    NuMtxRotateY(&temp_mtx, ss_object->rot.y);
    NuMtxTranslate(&temp_mtx, &ss_object->pos);

    if (!ready_rotation_matrix) {
        NuMtxRotateZ(&temp_mtx, ss_object_car->rot.z);
        NuMtxRotateX(&temp_mtx, ss_object_car->rot.x);
        NuMtxRotateY(&temp_mtx, ss_object_car->rot.y);
    } else {
        NuMtxMul(&temp_mtx, &temp_mtx, ready_rotation_matrix);
    }

    NuMtxTranslate(&temp_mtx, &ss_object_car->pos);

    if (animdata) {
        NuHGobjEvalAnim(ss_object->nu_object, animdata, time, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    } else {
        NuHGobjEval(ss_object->nu_object, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    }
}

/*
================
SS_DrawObject_NoLight

Draws an object like SS_DrawObject, with the lights that are set already
================
*/
void SS_DrawObject_NoLight(SS_OBJECT_TYPE *ss_object, NUANIMDATA *animdata, float time)
{
    NUMTX mtx_array[256];
    NUMTX temp_mtx;
    short layerlist[] = { 0 };

    temp_mtx = numtx_identity;
    NuMtxSetScale(&temp_mtx, &ss_object->scale);
    NuMtxRotateZ(&temp_mtx, ss_object->rot.z);
    NuMtxRotateX(&temp_mtx, ss_object->rot.x);
    NuMtxRotateY(&temp_mtx, ss_object->rot.y);
    NuMtxTranslate(&temp_mtx, &ss_object->pos);

    if (animdata) {
        NuHGobjEvalAnim(ss_object->nu_object, animdata, time, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    } else {
        NuHGobjEval(ss_object->nu_object, 0, NULL, mtx_array);
        NuHGobjRndrMtxDwa(ss_object->nu_object, &temp_mtx, 1, layerlist, mtx_array, NULL);
    }
}

/*
================
SS_CreateMaterial

Loads a bitmap and makes a material of it. two_d turns the depth test off, for pictures on the screen. The two
loading pictures aren't filtered.
================
*/
NUMTL *SS_CreateMaterial(char *filename, int two_d)
{
    NUTEX *texture_ptr = NULL;
    int texture_id = 0;
    NUMTL *temp_material;

    texture_ptr = NuTexReadBitmap(filename);
    if (!texture_ptr) {
        NuErrorProlog("code/stealth.c", 263)("Texture not loaded");
    }
    texture_id = NuTexCreate(texture_ptr);
    if (texture_id == 0) {
        NuErrorProlog("code/stealth.c", 266)("Texture id not created");
    }
    temp_material = NuMtlCreate(1);
    if (!temp_material) {
        NuErrorProlog("code/stealth.c", 269)("Material not created");
    }
    temp_material->tid = texture_id;

    if (!strcmp(filename, "bmp\\load_a.bmp")) {
        temp_material->attrib.filter = 0;
    }
    if (!strcmp(filename, "bmp\\load_b.bmp")) {
        temp_material->attrib.filter = 0;
    }

    if (two_d) {
        temp_material->attrib.zmode = PS2_ZMODE_DISABLED;
    }
    temp_material->attrib.utc = 1;
    temp_material->attrib.vtc = 1;

    NuMtlUpdate(temp_material);
    NuMemFreeFn(texture_ptr->bits, "code/stealth.c", 286);
    NuMemFreeFn(texture_ptr, "code/stealth.c", 287);

    return temp_material;
}

/*
================
SS_CreateMaterial3D

The same as SS_CreateMaterial, for textures that repeat
================
*/
NUMTL *SS_CreateMaterial3D(char *filename, int two_d)
{
    NUTEX *texture_ptr = NULL;
    int texture_id = 0;
    NUMTL *temp_material;

    texture_ptr = NuTexReadBitmap(filename);
    if (!texture_ptr) {
        NuErrorProlog("code/stealth.c", 307)("Texture not loaded");
    }
    texture_id = NuTexCreate(texture_ptr);
    if (texture_id == 0) {
        NuErrorProlog("code/stealth.c", 310)("Texture id not created");
    }
    temp_material = NuMtlCreate(1);
    if (!temp_material) {
        NuErrorProlog("code/stealth.c", 313)("Material not created");
    }
    temp_material->tid = texture_id;

    if (!strcmp(filename, "bmp\\load_a.bmp")) {
        temp_material->attrib.filter = 0;
    }
    if (!strcmp(filename, "bmp\\load_b.bmp")) {
        temp_material->attrib.filter = 0;
    }

    if (two_d) {
        temp_material->attrib.zmode = PS2_ZMODE_DISABLED;
    }
    NuMtlUpdate(temp_material);
    NuMemFreeFn(texture_ptr->bits, "code/stealth.c", 327);
    NuMemFreeFn(texture_ptr, "code/stealth.c", 328);

    return temp_material;
}

/*
================
CreateAlphaBlendTextureXYMemPNT

Copies a texture in nu2's own format behind the others at start_of_pnt_buffer and makes a material of it. The
place is rounded up to 256 bytes, and the pointer moves on. alpha is the way of blending, pri the order of
drawing.
================
*/
NUMTL *CreateAlphaBlendTextureXYMemPNT(char *start_of_buffer, int size, VARIPTR *start_of_pnt_buffer, int uvmode,
        int alpha, int pri, int zmode)
{
    NUMTL *mtl;

    start_of_pnt_buffer->intaddr += 255;
    start_of_pnt_buffer->intaddr &= 0xFFFFFF00;
    memcpy(start_of_pnt_buffer->voidptr, start_of_buffer, size);
    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->attrib.cull = PS2_CULLMODE_CCW;
    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreateNative(start_of_pnt_buffer->voidptr);
    mtl->sort_pri = pri;
    NuMtlUpdate(mtl);
    start_of_pnt_buffer->intaddr += size;
    return mtl;
}

/*
================
CreateAlphaBlendTexture_STEALTH_PNT

The same as CreateAlphaBlendTextureXYMemPNT, with the texture read from a file
================
*/
NUMTL *CreateAlphaBlendTexture_STEALTH_PNT(VARIPTR *start_of_pnt_buffer, char *fname, int uvmode, int alpha, int pri,
        int zmode)
{
    NUMTL *mtl;
    NUFILE file;
    int size;

    start_of_pnt_buffer->intaddr += 255;
    start_of_pnt_buffer->intaddr &= 0xFFFFFF00;
    file = NuFileOpen(fname, NUFILE_READ);
    size = NuFileOpenSize(file);
    NuFileRead(file, start_of_pnt_buffer->voidptr, size);
    NuFileClose(file);
    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->attrib.cull = PS2_CULLMODE_CCW;
    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;
    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreateNative(start_of_pnt_buffer->voidptr);
    mtl->sort_pri = pri;
    NuMtlUpdate(mtl);
    start_of_pnt_buffer->intaddr += size;
    return mtl;
}

/*
================
CreateAlphaBlendTextureXYMem

Makes a material of a picture in memory, x by y pixels of four bytes, and turns the order of its bytes round
in place. For bit_depth 24 the texture has 32 bits with alpha.
================
*/
NUMTL *CreateAlphaBlendTextureXYMem(int x, int y, char *start_of_buffer, int uvmode, int alpha, int pri, int zmode,
        int bit_depth)
{
    NUMTL *mtl;
    NUTEX tex;
    char *balls;
    char r;
    char g;
    char b;
    char a;
    int lp;

    balls = start_of_buffer;

    // the picture has the four bytes of each pixel in the opposite order
    for (lp = 0; lp < x * y * 4; lp += 4) {
        r = balls[lp];
        g = balls[lp + 1];
        b = balls[lp + 2];
        a = balls[lp + 3];
        balls[lp] = a;
        balls[lp + 1] = b;
        balls[lp + 2] = g;
        balls[lp + 3] = r;
    }

    if (bit_depth == 24) {
        tex.type = NUTEX_RGBA32;
    }
    if (bit_depth == 8) {
        tex.type = NUTEX_PAL8;
    }
    tex.width = x;
    tex.height = y;
    tex.mmcnt = 1;
    tex.bits = balls;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->attrib.cull = PS2_CULLMODE_CCW;
    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;

    mtl->attrib.utc = 1;
    mtl->attrib.vtc = 1;

    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreate(&tex);
    mtl->sort_pri = pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/*
================
CreateAlphaBlendTextureXY3DMem

The same as CreateAlphaBlendTextureXYMem, for things in the world: with a brightness, a limit for alpha below
which nothing is drawn, and textures that repeat. pri and uvmode aren't used.
================
*/
NUMTL *CreateAlphaBlendTextureXY3DMem(int x, int y, char *start_of_buffer, int uvmode, int alpha, int pri, int zmode,
        int bit_depth, float brightness, int alpha_ref, int sort_pri)
{
    NUMTL *mtl;
    NUTEX tex;
    char *balls;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    int lp;

    balls = start_of_buffer;

    // the picture has the four bytes of each pixel in the opposite order
    for (lp = 0; lp < x * y * 4; lp += 4) {
        r = balls[lp];
        g = balls[lp + 1];
        b = balls[lp + 2];
        a = balls[lp + 3];
        balls[lp] = a;
        balls[lp + 1] = b;
        balls[lp + 2] = g;
        balls[lp + 3] = r;
    }

    if (bit_depth == 24) {
        tex.type = NUTEX_RGBA32;
    }
    if (bit_depth == 16) {
        tex.type = NUTEX_RGBA16;
    }
    tex.width = x;
    tex.height = y;
    tex.mmcnt = 1;
    tex.bits = balls;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;

    mtl->diffuse.r *= brightness;
    mtl->diffuse.g *= brightness;
    mtl->diffuse.b *= brightness;

    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;

    mtl->tid = NuTexCreate(&tex);

    mtl->attrib.aref = alpha_ref;
    mtl->sort_pri = sort_pri;

    NuMtlUpdate(mtl);
    return mtl;
}

/*
================
CreateAlphaBlendTextureXY

The same as CreateAlphaBlendTextureXYMem, with the picture read from a file. The collision buffer is used for
loading; the program stops here if it is taken.
================
*/
NUMTL *CreateAlphaBlendTextureXY(int x, int y, char *fname, int uvmode, int alpha, int pri, int zmode, int bit_depth)
{
    NUMTL *mtl;
    NUTEX tex;
    char *balls;
    char r;
    char g;
    char b;
    char a;
    int lp;

    if (can_use_terrain_buffer_as_load_buffer) {
        balls = (char *) collision_buffer;
    } else {
        while (1) {
        }
    }

    NuFileLoadBuffer(fname, balls, 1887302);    // the size of the buffer in shorts, half of its bytes

    // the picture has the four bytes of each pixel in the opposite order
    for (lp = 0; lp < x * y * 4; lp += 4) {
        r = balls[lp];
        g = balls[lp + 1];
        b = balls[lp + 2];
        a = balls[lp + 3];
        balls[lp] = a;
        balls[lp + 1] = b;
        balls[lp + 2] = g;
        balls[lp + 3] = r;
    }

    if (bit_depth == 24) {
        tex.type = NUTEX_RGBA32;
    }
    if (bit_depth == 8) {
        tex.type = NUTEX_PAL8;
    }
    tex.width = x;
    tex.height = y;
    tex.mmcnt = 1;
    tex.bits = balls;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->attrib.cull = PS2_CULLMODE_CCW;
    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;

    mtl->attrib.utc = 1;
    mtl->attrib.vtc = 1;

    if (!strcmp(fname, "raw\\raw2\\loadps2.raw")) {
        mtl->attrib.filter = 0;
    }

    if (uvmode) {
        mtl->attrib.uvmode = 1;
    }
    mtl->tid = NuTexCreate(&tex);
    mtl->sort_pri = pri;
    NuMtlUpdate(mtl);
    return mtl;
}

/*
================
CreateAlphaBlendTextureXY3D

The same as CreateAlphaBlendTextureXY3DMem, with the picture read from a file. The collision buffer is used
for loading; the program stops here if it is taken.
================
*/
NUMTL *CreateAlphaBlendTextureXY3D(int x, int y, char *fname, int uvmode, int alpha, int pri, int zmode, int bit_depth,
        float brightness, int alpha_ref, int sort_pri)
{
    NUMTL *mtl;
    NUTEX tex;
    char *balls;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    int lp;

    if (can_use_terrain_buffer_as_load_buffer) {
        balls = (char *) collision_buffer;
    } else {
        while (1) {
        }
    }
    NuFileLoadBuffer(fname, balls, 1887302);    // the size of the buffer in shorts, half of its bytes

    // the picture has the four bytes of each pixel in the opposite order
    for (lp = 0; lp < x * y * 4; lp += 4) {
        r = balls[lp];
        g = balls[lp + 1];
        b = balls[lp + 2];
        a = balls[lp + 3];
        balls[lp] = a;
        balls[lp + 1] = b;
        balls[lp + 2] = g;
        balls[lp + 3] = r;
    }

    if (bit_depth == 24) {
        tex.type = NUTEX_RGBA32;
    }
    if (bit_depth == 16) {
        tex.type = NUTEX_RGBA16;
    }
    tex.width = x;
    tex.height = y;
    tex.mmcnt = 1;
    tex.bits = balls;

    mtl = NuMtlCreate(1);
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;

    mtl->diffuse.r *= brightness;
    mtl->diffuse.g *= brightness;
    mtl->diffuse.b *= brightness;

    mtl->attrib.zmode = zmode;
    mtl->alpha = 0.999f;
    mtl->attrib.alpha = alpha;

    mtl->tid = NuTexCreate(&tex);

    mtl->attrib.aref = alpha_ref;
    mtl->sort_pri = sort_pri;

    NuMtlUpdate(mtl);
    return mtl;
}

/*
================
SS_Fade

Moves alpha_fade towards ideal_alpha by 8. Returns 1 when the screen is dark, 2 when it is clear, and 0 in
between. Nothing is drawn here.
================
*/
int SS_Fade(void)
{
    if (alpha_fade < ideal_alpha) {
        alpha_fade += 8;
    }
    if (alpha_fade > ideal_alpha) {
        alpha_fade -= 8;
    }
    if (alpha_fade < 0) {
        alpha_fade = 0;
    }
    if (alpha_fade >= 126) {
        return 1;
    } else if (alpha_fade < 3) {
        return 2;
    } else {
        return 0;
    }
}

/*
================
SS_Fade_Slow

Does the same as SS_Fade in steps of 2, but lets alpha_fade fall below 0
================
*/
int SS_Fade_Slow(void)
{
    if (alpha_fade < ideal_alpha) {
        alpha_fade += 2;
    }
    if (alpha_fade > ideal_alpha) {
        alpha_fade -= 2;
    }

    if (alpha_fade >= 126) {
        return 1;
    } else if (alpha_fade < 3) {
        return 2;
    } else {
        return 0;
    }
}

/*
================
SS_NuRndrRectUV2di

Draws a part of a material on the screen, in sixteenths of a pixel. The part goes from u0, v0 to u1, v1.
================
*/
void SS_NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col, NUMTL *mtl)
{
    NuRndrRectUV2di(x, y, w, h, u0, v0, u1, v1, col, mtl);
}

/*
================
SS_NuRndrRect2di

Draws a whole material on the screen, in sixteenths of a pixel
================
*/
void SS_NuRndrRect2di(int x, int y, int w, int h, NUCOLOUR32 col, NUMTL *mtl)
{
    SS_NuRndrRectUV2di(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, col, mtl);
}

/*
================
SS_NuRndrRectUV2di_480

The same as SS_NuRndrRectUV2di, with heights for a screen of 240 lines instead of 224
================
*/
void SS_NuRndrRectUV2di_480(int x, int y, int w, int h, float u0, float v0, float u1, float v1, NUCOLOUR32 col,
        NUMTL *mtl)
{
    y = y * 224 / 240.0f;
    h = h * 224 / 240.0f;
    NuRndrRectUV2di(x, y, w, h, u0, v0, u1, v1, col, mtl);
}

/*
================
SS_NuRndrRect2di_480

The same as SS_NuRndrRect2di, with heights for a screen of 240 lines instead of 224
================
*/
void SS_NuRndrRect2di_480(int x, int y, int w, int h, NUCOLOUR32 col, NUMTL *mtl)
{
    y = y * 224 / 240.0f;
    h = h * 224 / 240.0f;
    NuRndrRect2di(x, y, w, h, col, mtl);
}

/*
================
SS_CreateTBRMaterial

Makes a material whose texture can be drawn into. The depth test is off.
================
*/
NUMTL *SS_CreateTBRMaterial(short width, short height)
{
    short id;
    NUTEX tb_tex;
    NUMTL *LocalDrawingMaterial;

    tb_tex.type = NUTEX_RT32;
    tb_tex.width = width;
    tb_tex.height = height;
    id = NuTexCreate(&tb_tex);
    LocalDrawingMaterial = NuMtlCreate(1);
    LocalDrawingMaterial->tid = id;

    LocalDrawingMaterial->attrib.zmode = PS2_ZMODE_DISABLED;

    LocalDrawingMaterial->attrib.utc = 1;
    LocalDrawingMaterial->attrib.vtc = 1;

    NuMtlUpdate(LocalDrawingMaterial);
    return LocalDrawingMaterial;
}

/*
================
SS_CreateTBRTempMaterial

The same as SS_CreateTBRMaterial, with a texture of the kind NUTEX_RTT32
================
*/
NUMTL *SS_CreateTBRTempMaterial(short width, short height)
{
    short id;
    NUTEX tb_tex;
    NUMTL *LocalDrawingMaterial;

    tb_tex.type = NUTEX_RTT32;
    tb_tex.width = width;
    tb_tex.height = height;
    id = NuTexCreate(&tb_tex);
    LocalDrawingMaterial = NuMtlCreate(1);
    LocalDrawingMaterial->tid = id;

    LocalDrawingMaterial->attrib.zmode = PS2_ZMODE_DISABLED;

    LocalDrawingMaterial->attrib.utc = 1;
    LocalDrawingMaterial->attrib.vtc = 1;

    NuMtlUpdate(LocalDrawingMaterial);
    return LocalDrawingMaterial;
}

/*
================
SS_CreateTBRWithZBuffer

Makes a material whose texture can be drawn into, for the depth values of such a drawing, and clears it
================
*/
NUMTL *SS_CreateTBRWithZBuffer(short width, short height)
{
    short id;
    NUTEX tb_tex;
    NUMTL *LocalDrawingMaterial;

    tb_tex.type = NUTEX_RT32;
    tb_tex.width = width;
    tb_tex.height = height;
    id = NuTexCreate(&tb_tex);
    LocalDrawingMaterial = NuMtlCreate(1);
    LocalDrawingMaterial->tid = id;

    LocalDrawingMaterial->attrib.utc = 1;
    LocalDrawingMaterial->attrib.vtc = 1;

    NuMtlUpdate(LocalDrawingMaterial);
    NuRndrClear(LocalDrawingMaterial->tid, 0x80000000, 0.0f);
    return LocalDrawingMaterial;
}

/*
================
SS_BeginTBR

Starts drawing into the texture of a material and clears it to black
================
*/
void SS_BeginTBR(NUMTL *LocalDrawingMaterial)
{
    NuRndrBeginSceneEx(LocalDrawingMaterial->tid, -2, 0);
    NuRndrGradClear(0x300, 0x80000000, 0x80000000, 1.0f);
}

/*
================
SS_BeginTBRWithZBuffer

Starts drawing into the texture of a material, with another one for the depth values
================
*/
void SS_BeginTBRWithZBuffer(NUMTL *LocalDrawingMaterial, NUMTL *ZBuffer)
{
    NuRndrBeginSceneEx(LocalDrawingMaterial->tid, ZBuffer->tid, 0);
}

/*
================
SS_EndTBR

Ends the drawing into a texture
================
*/
void SS_EndTBR(void)
{
    NuRndrEndScene();
}

/*
================
SS_Line3dDbg

Draws a white line in the world, for tests
================
*/
void SS_Line3dDbg(float x0, float y0, float z0, float x1, float y1, float z1)
{
    NUVTX_TC1 vtx[2];

    vtx[0].diffuse = 0x40FFFFFF;
    vtx[1].diffuse = 0x40FFFFFF;
    vtx[0].pnt.x = x0;
    vtx[0].pnt.y = y0;
    vtx[0].pnt.z = z0;
    vtx[1].pnt.x = x1;
    vtx[1].pnt.y = y1;
    vtx[1].pnt.z = z1;
    vtx[0].tc[0] = 0.0f;
    vtx[0].tc[1] = 1.0f;
    vtx[1].tc[0] = 0.0f;
    vtx[1].tc[1] = 1.0f;

    NuRndrLine3d(vtx, NULL, NULL);
}

/*
================
SS_Box_Sphere

Draws the edges of the cube around a sphere, for tests
================
*/
void SS_Box_Sphere(NUVEC *c, float r)
{
    SS_Line3dDbg(c->x - r, c->y - r, c->z - r, c->x + r, c->y - r, c->z - r);
    SS_Line3dDbg(c->x + r, c->y - r, c->z - r, c->x + r, c->y - r, c->z + r);
    SS_Line3dDbg(c->x + r, c->y - r, c->z + r, c->x - r, c->y - r, c->z + r);
    SS_Line3dDbg(c->x - r, c->y - r, c->z + r, c->x - r, c->y - r, c->z - r);

    SS_Line3dDbg(c->x - r, c->y - r, c->z - r, c->x - r, c->y + r, c->z - r);
    SS_Line3dDbg(c->x + r, c->y - r, c->z - r, c->x + r, c->y + r, c->z - r);
    SS_Line3dDbg(c->x + r, c->y - r, c->z + r, c->x + r, c->y + r, c->z + r);
    SS_Line3dDbg(c->x - r, c->y - r, c->z + r, c->x - r, c->y + r, c->z + r);

    SS_Line3dDbg(c->x - r, c->y + r, c->z - r, c->x + r, c->y + r, c->z - r);
    SS_Line3dDbg(c->x + r, c->y + r, c->z - r, c->x + r, c->y + r, c->z + r);
    SS_Line3dDbg(c->x + r, c->y + r, c->z + r, c->x - r, c->y + r, c->z + r);
    SS_Line3dDbg(c->x - r, c->y + r, c->z + r, c->x - r, c->y + r, c->z - r);
}

/*
================
SS_Render_Bounding_Box

Draws the edges of a box with a matrix, for tests
================
*/
void SS_Render_Bounding_Box(SHADOW_Struct *info)
{
    NUVEC world[8];
    int i;

    for (i = 0; i < 8; i++) {
        NuVecMtxTransform(&world[i], &info->pnt[i], &info->mtx);
    }

    SS_Line3dDbg(world[0].x, world[0].y, world[0].z, world[1].x, world[1].y, world[1].z);
    SS_Line3dDbg(world[1].x, world[1].y, world[1].z, world[2].x, world[2].y, world[2].z);
    SS_Line3dDbg(world[2].x, world[2].y, world[2].z, world[3].x, world[3].y, world[3].z);
    SS_Line3dDbg(world[3].x, world[3].y, world[3].z, world[0].x, world[0].y, world[0].z);
    SS_Line3dDbg(world[4].x, world[4].y, world[4].z, world[5].x, world[5].y, world[5].z);
    SS_Line3dDbg(world[5].x, world[5].y, world[5].z, world[6].x, world[6].y, world[6].z);
    SS_Line3dDbg(world[6].x, world[6].y, world[6].z, world[7].x, world[7].y, world[7].z);
    SS_Line3dDbg(world[7].x, world[7].y, world[7].z, world[4].x, world[4].y, world[4].z);
    SS_Line3dDbg(world[0].x, world[0].y, world[0].z, world[5].x, world[5].y, world[5].z);
    SS_Line3dDbg(world[1].x, world[1].y, world[1].z, world[6].x, world[6].y, world[6].z);
    SS_Line3dDbg(world[2].x, world[2].y, world[2].z, world[7].x, world[7].y, world[7].z);
    SS_Line3dDbg(world[3].x, world[3].y, world[3].z, world[4].x, world[4].y, world[4].z);
}
