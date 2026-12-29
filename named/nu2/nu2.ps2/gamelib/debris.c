#include "nu2.h"

extern int freeDmaDebType;
extern PartHeader *DmaDebTypes[];
extern float globaltime;
extern float timeincrement;
extern int debrischunks;
extern int debrischunksglass;
extern int Debris_Init;
extern int render_debris_enabled;
extern int debris_rt;
extern int debris_initialised;
extern NUMTL *debris_copy_mtl;
extern float debrisu1;
extern float debrisv1;
extern NUVEC debris_collide_pt;
extern int debris_render_group;
extern NUVEC *CutoffCameraVec;
extern unsigned char object_switches[];
extern DebChunkControl *debris_chunk_controls;
extern DebChunkControl **freechunkcontrols;
extern int freechunkcontrolsptr;
extern DebChunkControl *debris_chunk_control_stack[];
extern int debris_chunk_control_stack_index;
extern uv1debdata **freedebchunks;
extern uv1debdatag **freedebchunksglass;
extern int freedebchkptr;
extern int freedebchkptrg;
extern short freedebkeys[512];
extern int freedebkeyptr;
extern debkeydatatype debkeydata[512];
extern PARTICLE_CHUNK_TO_RENDER_TYPE *ParticleChunkRenderStack;
extern NUMTL *DebMat[8];
extern debinftype *debtab[];
extern debinftype effecttypes[256];
extern debkeydatatype *debris_emitter_stack[32];
extern int debris_emitter_stack_index;
extern int ps2_video_fmt;
extern int PS2_REZ_W;
extern int PS2_REZ_H;
extern int globalframes;
extern long debrisseed;
extern uv1deb *(*gensorttab[])();
extern void (*gencodetab[])();

float CameraEmitterDistance(NUVEC *pos);
void AddChunkControlToStack(DebChunkControl *ctrl, DebChunkControl **stack);
NUMTL *CreateAlphaBlendTexture(VARIPTR *buffer, char *filename, int a, int b, int c, int d);
uv1debdata *CreateDmaParticleSet(void *buffer, int *size);
uv1debdatag *CreateDmaParticleSetGlass(void *buffer, int *size);
PartHeader *CreateDmaPartEffectList(void *buffer, int *size);
void LinkDmaParticalSets(void *chunks, int count);
debkeydatatype **FindDebrisEffectStack(debkeydatatype *debdata);
void RemoveDebrisEffectFromStack(debkeydatatype *debdata, debkeydatatype **stack);
void DebFreeInstantly(int *key);

/* Solves a*t^2 + b*t + c = 0 into *r1 and *r2; returns 1 if a real root exists.
 * Inlined into GenDebIndexBounceY (out-of-line SolveQuadratic is at 0x0021EE60). */
static inline int SolveQuadratic(float a, float b, float c, float *r1, float *r2)
{
    float b2;
    float ac4;
    float root;

    if (a == 0.0f) {
        if (b == 0.0f) {
            return 0;
        }
        *r1 = -c / b;
        *r2 = *r1;
        return 1;
    }

    b2 = b * b;
    ac4 = 4.0f * a * c;
    if (b2 < ac4) {
        return 0;
    }
    if (ac4 == b2) {
        *r1 = -b / (2.0f * a);
        *r2 = *r1;
        return 1;
    }

    root = NuFsqrt(b2 - ac4);
    *r2 = (-b - root) / (2.0f * a);
    *r1 = (-b + root) / (2.0f * a);
    return 1;
}

/* Builds or refreshes the 64-entry VU1 particle lookup table for a debris type,
 * interpolating size, rotation, jibber and RGBA slots, and sets hexagon vertices for glass. */
void GenericDebinfoDmaTypeUpdate(debinftype *debinfo)
{
    PartHeader *hdr;
    int i, j;

    if (debinfo->DmaDebTypePointer == NULL) {
        debinfo->DmaDebTypePointer = DmaDebTypes[freeDmaDebType++];
    }

    hdr = debinfo->DmaDebTypePointer;
    hdr->grav = debinfo->grav;
    hdr->u0 = hdr->u2 = (int)(debinfo->u1 * 16.0f);
    hdr->u1 = hdr->u3 = (int)(debinfo->u2 * 16.0f);
    hdr->v0 = hdr->v1 = (int)(debinfo->v1 * 16.0f);
    hdr->v2 = hdr->v3 = (int)(debinfo->v2 * 16.0f);

    for (i = 0; i < 64; i++) {
        float t = (float)i / 64.0f;
        float w = 0.0f;
        float h = 0.0f;
        float rot = 0.0f;
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 0.0f;
        float hw, hh, jibx, jiby;
        PartList *entry;

        for (j = 0; j < 7; j++) {
            if (t >= debinfo->wslot[j].t && t <= debinfo->wslot[j + 1].t) {
                float dt = t - debinfo->wslot[j].t;
                float span = debinfo->wslot[j + 1].t - debinfo->wslot[j].t;

                if (dt == 0.0f) {
                    w = debinfo->wslot[j].w;
                } else {
                    w = debinfo->wslot[j].w + (debinfo->wslot[j + 1].w - debinfo->wslot[j].w) * (dt / span);
                }
                break;
            }
        }

        for (j = 0; j < 7; j++) {
            if (t >= debinfo->hslot[j].t && t <= debinfo->hslot[j + 1].t) {
                float dt = t - debinfo->hslot[j].t;
                float span = debinfo->hslot[j + 1].t - debinfo->hslot[j].t;

                if (dt == 0.0f) {
                    h = debinfo->hslot[j].h;
                } else {
                    h = debinfo->hslot[j].h + (debinfo->hslot[j + 1].h - debinfo->hslot[j].h) * (dt / span);
                }
                break;
            }
        }

        for (j = 0; j < 7; j++) {
            if (t >= debinfo->rotslot[j].t && t <= debinfo->rotslot[j + 1].t) {
                float dt = t - debinfo->rotslot[j].t;
                float span = debinfo->rotslot[j + 1].t - debinfo->rotslot[j].t;

                if (dt == 0.0f) {
                    rot = debinfo->rotslot[j].r;
                } else {
                    rot = debinfo->rotslot[j].r + (debinfo->rotslot[j + 1].r - debinfo->rotslot[j].r) * (dt / span);
                }
                break;
            }
        }

        hw = w * 0.5f;
        hh = h * 0.5f;
        jibx = debinfo->jibxamp * SIN16(debinfo->jibxfreq * t * 65536.0f);
        jiby = debinfo->jibyamp * SIN16(debinfo->jibyfreq * t * 65536.0f);

        entry = &debinfo->DmaDebTypePointer->Data[i];
        entry->x0 = (-hw * COS16(rot) - hh * SIN16(rot) + jibx) * 640.0f / 256.0f;
        entry->y0 = hw * SIN16(rot) - hh * COS16(rot) + jiby;
        entry->x1 = (hw * COS16(rot) - hh * SIN16(rot) + jibx) * 640.0f / 256.0f;
        entry->y1 = -hw * SIN16(rot) - hh * COS16(rot) + jiby;
        entry->dx = (h * SIN16(rot)) * 640.0f / 256.0f;
        entry->dy = h * COS16(rot);
        entry->x1 += entry->dx;
        entry->y1 += entry->dy;

        for (j = 0; j < 7; j++) {
            if (t >= debinfo->colslot[j].t && t <= debinfo->colslot[j + 1].t) {
                float dt = t - debinfo->colslot[j].t;
                float span = debinfo->colslot[j + 1].t - debinfo->colslot[j].t;

                if (dt == 0.0f) {
                    r = debinfo->colslot[j].r;
                    g = debinfo->colslot[j].g;
                    b = debinfo->colslot[j].b;
                } else {
                    r = debinfo->colslot[j].r + (debinfo->colslot[j + 1].r - debinfo->colslot[j].r) * (dt / span);
                    g = debinfo->colslot[j].g + (debinfo->colslot[j + 1].g - debinfo->colslot[j].g) * (dt / span);
                    b = debinfo->colslot[j].b + (debinfo->colslot[j + 1].b - debinfo->colslot[j].b) * (dt / span);
                }
                break;
            }
        }

        for (j = 0; j < 7; j++) {
            if (t >= debinfo->alpslot[j].t && t <= debinfo->alpslot[j + 1].t) {
                float dt = t - debinfo->alpslot[j].t;
                float span = debinfo->alpslot[j + 1].t - debinfo->alpslot[j].t;

                if (dt == 0.0f) {
                    a = debinfo->alpslot[j].a;
                } else {
                    a = debinfo->alpslot[j].a + (debinfo->alpslot[j + 1].a - debinfo->alpslot[j].a) * (dt / span);
                }
                break;
            }
        }

        /* VU1 reads RGBA packed into the low byte of each quad float. */
        *(u_char *)&entry->x0 = (int)r;
        *(u_char *)&entry->y0 = (int)g;
        *(u_char *)&entry->dx = (int)b;
        *(u_char *)&entry->dy = (int)a;
    }

    if (debinfo->mat == 7) {
        float *verts = (float *)&hdr->u0;

        verts[0] = COS16(0 * NU_TURN / 6) * 0.5f;
        verts[1] = SIN16(0 * NU_TURN / 6) * 0.5f;
        verts[2] = COS16(1 * NU_TURN / 6) * 0.5f;
        verts[3] = SIN16(1 * NU_TURN / 6) * 0.5f;
        verts[4] = COS16(2 * NU_TURN / 6) * 0.5f;
        verts[5] = SIN16(2 * NU_TURN / 6) * 0.5f;
        verts[6] = COS16(3 * NU_TURN / 6) * 0.5f;
        verts[7] = SIN16(3 * NU_TURN / 6) * 0.5f;
        verts[8] = COS16(4 * NU_TURN / 6) * 0.5f;
        verts[9] = SIN16(4 * NU_TURN / 6) * 0.5f;
        verts[10] = COS16(5 * NU_TURN / 6) * 0.5f;
        verts[11] = SIN16(5 * NU_TURN / 6) * 0.5f;
    }
}

/* Spawns a box-distributed debris particle (and any trailing ghosts) into the emitter's chunks. */
uv1deb *GenDebIndex(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    NUVEC vec;
    int i;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }

    if (debinfo->mat == 7) {
        deb = debdata->chunk[debdata->pointer / 12].glass->debris;
        deb += debdata->pointer % 12;
    } else {
        deb = debdata->chunk[debdata->pointer / 32].normal->debris;
        deb += debdata->pointer % 32;
    }

    debdata->pointer++;
    deb->time = globaltime + timeincrement;
    deb->etime = 64.0f / debinfo->etime;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_start.x - debinfo->variable_start.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_start.y - debinfo->variable_start.y;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_start.z - debinfo->variable_start.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.y - debinfo->variable_emit.y + debinfo->emitmag;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_emit.z - debinfo->variable_emit.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;

    for (i = 0; i < debinfo->numghosts; i++) {
        uv1deb *ghost;

        if (debdata->pointer >= debdata->debcount) {
            debdata->pointer = 0;
        }
        if (debinfo->mat == 7) {
            ghost = debdata->chunk[debdata->pointer / 12].glass->debris;
            ghost += debdata->pointer % 12;
        } else {
            ghost = debdata->chunk[debdata->pointer / 32].normal->debris;
            ghost += debdata->pointer % 32;
        }
        debdata->pointer++;
        *ghost = *deb;
        ghost->time += (float)(i + 1) * debinfo->ghosttime;
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a radially directed debris particle (and ghosts) using randomised Y/Z angles. */
uv1deb *GenDebIndexRadial(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    NUVEC vec;
    int angy, angz;
    int i;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    deb->time = globaltime + timeincrement;
    debdata->pointer++;
    deb->etime = 64.0f / debinfo->etime;

    angy = (int)(NuRandFloat() * 2.0f * debinfo->variable_emit.y - debinfo->variable_emit.y + debinfo->variable_start.y);
    angz = (int)(NuRandFloat() * 2.0f * debinfo->variable_emit.z - debinfo->variable_emit.z + debinfo->variable_start.z);

    vec.x = vec.z = 0.0f;
    vec.y = debinfo->variable_start.x;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x + debinfo->emitmag;
    vec.z = vec.x = 0.0f;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;

    for (i = 0; i < debinfo->numghosts; i++) {
        uv1deb *ghost;

        if (debdata->pointer >= debdata->debcount) {
            debdata->pointer = 0;
        }
        ghost = debdata->chunk[debdata->pointer / 32].normal->debris;
        ghost += debdata->pointer % 32;
        debdata->pointer++;
        *ghost = *deb;
        ghost->time += (float)(i + 1) * debinfo->ghosttime;
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a radially directed debris particle using the emitter's rotor angles and advances them. */
uv1deb *GenDebIndexRadialRotor(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    NUVEC vec;
    int angz, angy;
    int i;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    deb->time = globaltime + timeincrement;
    debdata->pointer++;
    deb->etime = 64.0f / debinfo->etime;

    angz = (int)(debdata->rotorz + debinfo->variable_start.z);
    angy = (int)(debdata->rotory + debinfo->variable_start.y);

    vec.x = vec.z = 0.0f;
    vec.y = debinfo->variable_start.x;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x + debinfo->emitmag;
    vec.z = vec.x = 0.0f;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;

    for (i = 0; i < debinfo->numghosts; i++) {
        uv1deb *ghost;

        if (debdata->pointer >= debdata->debcount) {
            debdata->pointer = 0;
        }
        ghost = debdata->chunk[debdata->pointer / 32].normal->debris;
        ghost += debdata->pointer % 32;
        debdata->pointer++;
        *ghost = *deb;
        ghost->time += (float)(i + 1) * debinfo->ghosttime;
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    if (debinfo->variable_emit.y == 0.0f) {
        debdata->rotory = 0;
    } else {
        debdata->rotory += debinfo->variable_emit.y;
    }
    if (debinfo->variable_emit.z == 0.0f) {
        debdata->rotorz = 0;
    } else {
        debdata->rotorz += debinfo->variable_emit.z;
    }

    return deb;
}

/* Spawns a radially directed debris particle with uniform spherical elevation distribution (and ghosts). */
uv1deb *GenDebIndexImprovedRadial(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    NUVEC vec;
    int angy, angz;
    float zmax, zmin;
    int i;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    deb->time = globaltime + timeincrement;
    debdata->pointer++;
    deb->etime = 64.0f / debinfo->etime;

    angy = (int)(NuRandFloat() * 65536.0f - 32768.0f);
    zmin = SIN16(debinfo->variable_start.z - debinfo->variable_emit.z);
    zmax = SIN16(debinfo->variable_start.z + debinfo->variable_emit.z);
    angz = NuASin(zmin + NuRandFloat() * (zmax - zmin));
    angy = (int)(angy * debinfo->variable_emit.y / 32768.0f);
    angy += debinfo->variable_start.y;

    vec.x = debinfo->variable_start.x;
    vec.y = vec.z = 0.0f;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x + debinfo->emitmag;
    vec.y = vec.z = 0.0f;
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;

    for (i = 0; i < debinfo->numghosts; i++) {
        uv1deb *ghost;

        if (debdata->pointer >= debdata->debcount) {
            debdata->pointer = 0;
        }
        ghost = debdata->chunk[debdata->pointer / 32].normal->debris;
        ghost += debdata->pointer % 32;
        debdata->pointer++;
        *ghost = *deb;
        ghost->time += (float)(i + 1) * debinfo->ghosttime;
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a debris particle inside an ellipsoid volume scaled by variable_start (and ghosts). */
uv1deb *GenDebIndexSpheroid(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    NUVEC vec;
    NUMTX mtx;
    int angy, angz;
    int i;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    deb->time = globaltime + timeincrement;
    debdata->pointer++;
    deb->etime = 64.0f / debinfo->etime;

    vec.x = NuFsqrt(NuRandFloat());
    vec.y = vec.z = 0.0f;
    angy = (int)(NuRandFloat() * 65536.0f);
    angz = NuASin(NuRandFloat() * 2.0f - 1.0f);
    NuVecRotateZ(&vec, &vec, angz);
    NuVecRotateY(&vec, &vec, angy);
    NuMtxSetIdentity(&mtx);
    mtx._00 = debinfo->variable_start.x;
    mtx._11 = debinfo->variable_start.y;
    mtx._22 = debinfo->variable_start.z;
    NuVecMtxTransform(&vec, &vec, &mtx);
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.y - debinfo->variable_emit.y + debinfo->emitmag;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_emit.z - debinfo->variable_emit.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;

    for (i = 0; i < debinfo->numghosts; i++) {
        uv1deb *ghost;

        if (debdata->pointer >= debdata->debcount) {
            debdata->pointer = 0;
        }
        ghost = debdata->chunk[debdata->pointer / 32].normal->debris;
        ghost += debdata->pointer % 32;
        debdata->pointer++;
        *ghost = *deb;
        ghost->time += (float)(i + 1) * debinfo->ghosttime;
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a box-distributed debris particle and schedules a Y-plane bounce event if it hits refoff. */
uv1deb *GenDebIndexBounceY(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1debdata *chunk;
    uv1deb *deb;
    NUVEC vec;
    float t1, t2;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    chunk = debdata->chunk[debdata->pointer / 32].normal;
    deb = &chunk->debris[debdata->pointer % 32];
    deb->time = globaltime + timeincrement;
    deb->etime = 64.0f / debinfo->etime;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_start.x - debinfo->variable_start.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_start.y - debinfo->variable_start.y;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_start.z - debinfo->variable_start.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.y - debinfo->variable_emit.y + debinfo->emitmag;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_emit.z - debinfo->variable_emit.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    if (SolveQuadratic(debinfo->grav, deb->my, deb->y - debdata->refoff, &t1, &t2)) {
        if ((t1 < t2 ? t2 : t1) > 0.0f && (t1 < t2 ? t2 : t1) < debinfo->etime) {
            if (freechunkcontrolsptr < (debrischunks * 16) / 10) {
                freechunkcontrols[freechunkcontrolsptr]->chunk.normal = chunk;
                freechunkcontrols[freechunkcontrolsptr]->frames = (int)((t1 < t2 ? t2 : t1) * 60.0f);
                freechunkcontrols[freechunkcontrolsptr]->refoff = debdata->refoff;
                freechunkcontrols[freechunkcontrolsptr]->type = 5;
                freechunkcontrols[freechunkcontrolsptr]->debtype = debdata->type;
                freechunkcontrols[freechunkcontrolsptr]->refbounce = debdata->refbounce;
                freechunkcontrols[freechunkcontrolsptr]->debdata = NULL;
                freechunkcontrols[freechunkcontrolsptr]->refroty = 0;
                freechunkcontrols[freechunkcontrolsptr]->refrotz = 0;
                freechunkcontrols[freechunkcontrolsptr]->index = debdata->pointer % 32;
                freechunkcontrols[freechunkcontrolsptr]->time = (t1 < t2 ? t2 : t1);
                AddChunkControlToStack(freechunkcontrols[freechunkcontrolsptr],
                    &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                freechunkcontrolsptr++;
            }
        }
    }

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;
    debdata->pointer++;

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a box-distributed debris particle and schedules an XZ-plane bounce event if it crosses the plane. */
uv1deb *GenDebIndexBounceXZ(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1debdata *chunk;
    uv1deb *deb;
    NUVEC vec;
    NUVEC norm = { 1.0f, 0.0f, 0.0f };
    NUVEC plane_pt;
    NUVEC end_pos;
    NUVEC d1;
    NUVEC d2;
    float dot1, dot2;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }
    if (debinfo->mat == 7) {
        return NULL;
    }

    chunk = debdata->chunk[debdata->pointer / 32].normal;
    deb = &chunk->debris[debdata->pointer % 32];
    deb->time = globaltime + timeincrement;
    deb->etime = 64.0f / debinfo->etime;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_start.x - debinfo->variable_start.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_start.y - debinfo->variable_start.y;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_start.z - debinfo->variable_start.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->x = vec.x;
    deb->y = vec.y;
    deb->z = vec.z;

    vec.x = NuRandFloat() * 2.0f * debinfo->variable_emit.x - debinfo->variable_emit.x;
    vec.y = NuRandFloat() * 2.0f * debinfo->variable_emit.y - debinfo->variable_emit.y + debinfo->emitmag;
    vec.z = NuRandFloat() * 2.0f * debinfo->variable_emit.z - debinfo->variable_emit.z;
    NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
    deb->mx = vec.x;
    deb->my = vec.y;
    deb->mz = vec.z;

    NuVecRotateY(&norm, &norm, debdata->refroty);
    NuVecScale(&plane_pt, &norm, debdata->refoff);
    end_pos.x = deb->x + debinfo->etime * deb->mx;
    end_pos.y = 0.0f;
    end_pos.z = deb->z + debinfo->etime * deb->mz;
    NuVecSub(&d1, &plane_pt, (NUVEC *)deb);
    NuVecSub(&d2, &plane_pt, &end_pos);

    dot1 = d1.x * norm.x + d1.z * norm.z;
    dot2 = d2.x * norm.x + d2.z * norm.z;

    if ((dot1 < 0.0f && dot2 > 0.0f) || (dot1 > 0.0f && dot2 < 0.0f)) {
        float t = debinfo->etime * ((0.0f - dot1) / (dot2 - dot1));

        if (freechunkcontrolsptr < (debrischunks * 16) / 10) {
            freechunkcontrols[freechunkcontrolsptr]->chunk.normal = chunk;
            freechunkcontrols[freechunkcontrolsptr]->frames = (int)(t * 60.0f);
            freechunkcontrols[freechunkcontrolsptr]->debtype = debdata->type;
            freechunkcontrols[freechunkcontrolsptr]->refoff = debdata->refoff;
            freechunkcontrols[freechunkcontrolsptr]->refroty = debdata->refroty;
            freechunkcontrols[freechunkcontrolsptr]->type = 6;
            freechunkcontrols[freechunkcontrolsptr]->refbounce = debdata->refbounce;
            freechunkcontrols[freechunkcontrolsptr]->debdata = NULL;
            freechunkcontrols[freechunkcontrolsptr]->refrotz = 0;
            freechunkcontrols[freechunkcontrolsptr]->index = debdata->pointer % 32;
            freechunkcontrols[freechunkcontrolsptr]->time = t;
            AddChunkControlToStack(freechunkcontrols[freechunkcontrolsptr],
                &debris_chunk_control_stack[debris_chunk_control_stack_index]);
            freechunkcontrolsptr++;
        }
    }

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    deb->x += debdata->toffx;
    deb->y += debdata->toffy;
    deb->z += debdata->toffz;
    deb->mx += debdata->toffmx;
    deb->my += debdata->toffmy;
    deb->mz += debdata->toffmz;
    debdata->pointer++;

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a debris particle using legacy rand-scaled position/velocity ranges and offsets. */
uv1deb *GenDebIndexPos(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    debdata->pointer++;
    deb->time = globaltime;
    deb->etime = 64.0f / debinfo->etime;

    deb->x = rand() * debinfo->rsx + debinfo->osx;
    deb->y = rand() * debinfo->rsy + debinfo->osy;
    deb->z = rand() * debinfo->rsz + debinfo->osz;
    deb->mx = rand() * debinfo->rvx + debinfo->ovx;
    deb->my = rand() * debinfo->rvy + debinfo->ovy;
    deb->mz = rand() * debinfo->rvz + debinfo->ovz;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a debris particle like GenDebIndexPos but randomises its lifetime upward from etime. */
uv1deb *GenDebIndexPosRandTime(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    debdata->pointer++;
    deb->time = globaltime;
    deb->etime = 64.0f / (debinfo->etime + (debinfo->etime * rand()) / (RAND_MAX * 0.7f));

    deb->x = rand() * debinfo->rsx + debinfo->osx;
    deb->y = rand() * debinfo->rsy + debinfo->osy;
    deb->z = rand() * debinfo->rsz + debinfo->osz;
    deb->mx = rand() * debinfo->rvx + debinfo->ovx;
    deb->my = rand() * debinfo->rvy + debinfo->ovy;
    deb->mz = rand() * debinfo->rvz + debinfo->ovz;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a waterfall debris particle along a fixed horizontal line and projects its XZ velocity outward. */
uv1deb *GenDebIndexWaterFall(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;
    float r;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    debdata->pointer++;
    deb->time = globaltime;
    deb->etime = 64.0f / debinfo->etime;

    r = (rand() * 0.6f) / RAND_MAX - 0.3f;
    deb->x = r * SIN16(14000);
    deb->z = r * COS16(14000);

    r = (rand() * 1.5f) / RAND_MAX + 1.0f;
    deb->mx = deb->x * 1.5f + r * SIN16(30000);
    deb->mz = deb->z * 1.5f + r * COS16(30000);

    deb->y = rand() * debinfo->rsy + debinfo->osy;
    deb->my = rand() * debinfo->rvy + debinfo->ovy;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Spawns a waterfall splash debris particle, doubling its existing XZ position into velocity
 * (guess: three unused rand calls remain from removed position/velocity calculations). */
uv1deb *GenDebIndexWaterFallSplash(debkeydatatype *debdata, debinftype *debinfo)
{
    uv1deb *deb;

    if (debdata->pointer >= debdata->debcount) {
        debdata->pointer = 0;
    }

    deb = debdata->chunk[debdata->pointer / 32].normal->debris;
    deb += debdata->pointer % 32;
    debdata->pointer++;
    deb->time = globaltime;
    deb->etime = 64.0f / debinfo->etime;

    rand();
    rand();
    rand();

    deb->mx = deb->x * 2.0f;
    deb->mz = deb->z * 2.0f;

    deb->y = rand() * debinfo->rsy + debinfo->osy;
    deb->my = rand() * debinfo->rvy + debinfo->ovy;

    if (debdata->gencode != NULL) {
        debdata->gencode(debdata, debinfo, deb);
    }

    if (debinfo->DmaDebTypePointer == NULL) {
        GenericDebinfoDmaTypeUpdate(debinfo);
    }

    return deb;
}

/* Creates a particle material variant sharing the texture and sort priority of base (guess: helper name is ours). */
static inline NUMTL *DebCreateMat(NUMTL *base, int zmode, int filter, int alpha, int flat)
{
    NUMTL *mtl;

    mtl = NuMtlCreate(1);
    mtl->attrib.cull = 2;
    mtl->attrib.zmode = zmode;
    if (flat) {
        mtl->attrib.uvmode = 1;
        mtl->attrib.shade = 0;
    }
    mtl->attrib.filter = filter;
    mtl->attrib.alpha = alpha;
    mtl->attrib.utc = 1;
    mtl->attrib.vtc = 1;
    mtl->diffuse.r = 1.0f;
    mtl->diffuse.g = 1.0f;
    mtl->diffuse.b = 1.0f;
    mtl->alpha = 0.999f;
    mtl->tid = base->tid;
    mtl->sort_pri = base->sort_pri;
    mtl->attrib.afail = 1;
    NuMtlUpdate(mtl);
    return mtl;
}

/* Allocates debris pools and DMA buffers from the arena, creates particle materials, and initializes tables. */
void DebrisSetup(VARIPTR *buffer, char *texture, int count)
{
    unsigned char *ptr;
    int remaining;
    int size;
    int i;

    Debris_Init = 1;
    debrischunks = count;

    debris_chunk_controls = buffer->voidptr;
    buffer->intaddr += debrischunks * 2 * sizeof(DebChunkControl);
    memset(debris_chunk_controls, 0, debrischunks * 2 * sizeof(DebChunkControl));

    freechunkcontrols = buffer->voidptr;
    buffer->intaddr += debrischunks * 2 * sizeof(DebChunkControl *);
    memset(freechunkcontrols, 0, debrischunks * 2 * sizeof(DebChunkControl *));

    freedebchunks = buffer->voidptr;
    buffer->intaddr += debrischunks * sizeof(uv1debdata *);
    memset(freedebchunks, 0, debrischunks * sizeof(uv1debdata *));

    freedebchunksglass = buffer->voidptr;
    buffer->intaddr += debrischunksglass * sizeof(uv1debdatag *);
    memset(freedebchunksglass, 0, debrischunksglass * sizeof(uv1debdatag *));

    ParticleChunkRenderStack = buffer->voidptr;
    buffer->intaddr += (debrischunks + debrischunksglass) * sizeof(PARTICLE_CHUNK_TO_RENDER_TYPE);
    memset(ParticleChunkRenderStack, 0, (debrischunks + debrischunksglass) * sizeof(PARTICLE_CHUNK_TO_RENDER_TYPE));

    memset(freedebkeys, 0, sizeof(freedebkeys));
    memset(debkeydata, 0, sizeof(debkeydata));

    if (ps2_video_fmt == 3) {
        timeincrement = 1.0f / 50.0f;
    } else {
        timeincrement = 1.0f / 60.0f;
    }

    DebMat[0] = CreateAlphaBlendTexture(buffer, texture, 1, 2, 256, 0);
    DebMat[1] = DebCreateMat(DebMat[0], 3, 0, 0, 0);
    DebMat[2] = DebCreateMat(DebMat[0], 1, 1, 1, 1);
    DebMat[3] = DebCreateMat(DebMat[0], 1, 1, 3, 1);
    DebMat[4] = DebCreateMat(DebMat[0], 1, 1, 1, 0);
    DebMat[5] = DebCreateMat(DebMat[0], 1, 1, 2, 0);
    DebMat[6] = DebCreateMat(DebMat[0], 0, 1, 0, 0);

    DebMat[7] = NuMtlCreate(1);
    DebMat[7]->diffuse.r = 1.0f;
    DebMat[7]->diffuse.g = 1.0f;
    DebMat[7]->diffuse.b = 1.0f;
    DebMat[7]->attrib.cull = 2;
    DebMat[7]->attrib.zmode = 1;
    DebMat[7]->attrib.filter = 0;
    DebMat[7]->attrib.lighting = 2;
    DebMat[7]->attrib.colour = 1;
    DebMat[7]->attrib.utc = 1;
    DebMat[7]->attrib.vtc = 1;
    DebMat[7]->alpha = 0.999f;
    DebMat[7]->attrib.alpha = 1;
    DebMat[7]->attrib.afail = 1;
    DebMat[7]->tid = -1;
    DebMat[7]->sort_pri = 128;
    NuMtlUpdate(DebMat[7]);

    DebMat[7]->vuattr.f32[0] = (PS2_REZ_W * 0.5f * 16.0f - 32768.0f) / (NuPower2(PS2_REZ_W) * 16.0f);
    DebMat[7]->vuattr.f32[1] = (PS2_REZ_H * 0.5f * 16.0f - 32768.0f) / (NuPower2(PS2_REZ_H) * 16.0f);
    DebMat[7]->vuattr.f32[2] = 1.0f / 131072.0f;
    DebMat[7]->vuattr.f32[3] = 0.0f;
    DebMat[7]->vuattr.f32[4] = 1.0f / (NuPower2(PS2_REZ_W) * 16.0f);
    DebMat[7]->vuattr.f32[5] = 1.0f / (NuPower2(PS2_REZ_H) * 16.0f);
    DebMat[7]->vuattr.f32[6] = (PS2_REZ_W - 1.0f) / NuPower2(PS2_REZ_W);
    DebMat[7]->vuattr.f32[7] = (PS2_REZ_H - 1.0f) / NuPower2(PS2_REZ_H);

    for (i = 0; debtab[i] != NULL; i++) {
        if (debtab[i]->rate == 0) {
            debtab[i]->rate = 1;
        }
        debtab[i]->uvanim = (float)((debtab[i]->uw * 60) / debtab[i]->rate);
        *(int *)&debtab[i]->uvanim = (*(int *)&debtab[i]->uvanim & ~0x7ff) |
            ((debtab[i]->uw * (debtab[i]->frames - 1)) & 0x3ff);
        debtab[i]->alpslot[0].a /= debtab[i]->etime;
        debtab[i]->u1 += 524288.0f;
        debtab[i]->v2 += 524288.0f;
        debtab[i]->u2 += 524288.0f;
        debtab[i]->v1 += 524288.0f;
    }

    for (i = 0; i < 256; i++) {
        effecttypes[i].DmaDebTypePointer = NULL;
    }

    freeDmaDebType = 0;
    ptr = (unsigned char *)NU_ALIGN16(buffer->intaddr);
    remaining = debrischunks * sizeof(uv1debdata);
    for (i = 0; i < debrischunks; i++) {
        size = remaining;
        freedebchunks[i] = CreateDmaParticleSet(ptr, &size);
        ptr += size;
        remaining -= size;
    }

    remaining = debrischunksglass * sizeof(uv1debdatag);
    for (i = 0; i < debrischunksglass; i++) {
        size = remaining;
        freedebchunksglass[i] = CreateDmaParticleSetGlass(ptr, &size);
        ptr += size;
        remaining -= size;
    }

    freedebchkptr = 0;
    freedebchkptrg = 0;
    for (i = 0; i < 512; i++) {
        freedebkeys[i] = i;
    }

    for (i = 0; i < 512; i++) {
        debkeydata[i].active = 0;
        debkeydata[i].pointer = 0;
        debkeydata[i].rotory = 0;
        debkeydata[i].rotorz = 0;
        debkeydata[i].instances = 0;
        debkeydata[i].type = 0;
    }

    for (i = 0; i < 32; i++) {
        debris_emitter_stack[i] = NULL;
    }
    debris_emitter_stack_index = 0;

    for (i = 0; i < 32; i++) {
        debris_chunk_control_stack[i] = NULL;
    }
    debris_chunk_control_stack_index = 0;

    for (i = 0; i < debrischunks * 2; i++) {
        freechunkcontrols[i] = &debris_chunk_controls[i];
    }
    freechunkcontrolsptr = 0;

    for (i = 0; i < 256; i++) {
        size = remaining;
        DmaDebTypes[i] = CreateDmaPartEffectList(ptr, &size);
        ptr += size;
        remaining -= size;
    }

    for (i = 0; i < debrischunks + debrischunksglass; i++) {
        ParticleChunkRenderStack[i].chunk.normal = NULL;
        ParticleChunkRenderStack[i].debinfo = NULL;
        ParticleChunkRenderStack[i].debdata = NULL;
    }

    buffer->voidptr = ptr;
}

/* Allocates a debris emitter key from the free list and resets its chunk, scene, and count fields. */
int DebAlloc(void)
{
    int key;

    if (freedebkeyptr >= 512) {
        return -1;
    }

    key = freedebkeys[freedebkeyptr++];
    debkeydata[key].chunk[0].pointer = NULL;
    debkeydata[key].room_id = -1;
    debkeydata[key].gscene = NULL;
    debkeydata[key].debcount = 0;
    debkeydata[key].reqcount = 0;
    debkeydata[key].reqdebcount = 0;
    debkeydata[key].count = 0;
    return key;
}

/* Grows or shrinks an emitter's allocated particle chunks to match reqcount,
 * registering newly active emitters or scheduling freed chunks for delayed release. */
void DebReAlloc2(debkeydatatype *debdata)
{
    debinftype *debinfo = debtab[debdata->type];
    int diff = debdata->reqcount - debdata->count;
    int i, j;

    if (diff > 0) {
        if (debinfo->mat == 7) {
            if (diff + freedebchkptrg > debrischunksglass) {
                return;
            }
            for (i = 0; i < diff; i++) {
                debdata->chunk[i + debdata->count].glass = freedebchunksglass[i + freedebchkptrg];
                for (j = 0; j < 12; j++) {
                    debdata->chunk[i + debdata->count].glass->debris[j].time = 0.0f;
                    debdata->chunk[i + debdata->count].glass->debris[j].etime = 32768.0f;
                }
            }
            if (debdata->count == 0) {
                for (i = 0; i < debrischunks + debrischunksglass; i++) {
                    if (ParticleChunkRenderStack[i].chunk.pointer == NULL) {
                        ParticleChunkRenderStack[i].chunk.glass = debdata->chunk[0].glass;
                        ParticleChunkRenderStack[i].debinfo = debinfo;
                        ParticleChunkRenderStack[i].debdata = debdata;
                        break;
                    }
                }
            }
            debdata->count = debdata->reqcount;
            debdata->debcount = debdata->reqdebcount;
            freedebchkptrg += diff;
            LinkDmaParticalSets(debdata->chunk, debdata->count);
            return;
        } else {
            if (diff + freedebchkptr > debrischunks) {
                return;
            }
            for (i = 0; i < diff; i++) {
                debdata->chunk[i + debdata->count].normal = freedebchunks[i + freedebchkptr];
                for (j = 0; j < 32; j++) {
                    debdata->chunk[i + debdata->count].normal->debris[j].time = 0.0f;
                    debdata->chunk[i + debdata->count].normal->debris[j].etime = 32768.0f;
                }
            }
            if (debdata->count == 0) {
                for (i = 0; i < debrischunks + debrischunksglass; i++) {
                    if (ParticleChunkRenderStack[i].chunk.pointer == NULL) {
                        ParticleChunkRenderStack[i].chunk.normal = debdata->chunk[0].normal;
                        ParticleChunkRenderStack[i].debinfo = debinfo;
                        ParticleChunkRenderStack[i].debdata = debdata;
                        break;
                    }
                }
            }
            debdata->count = debdata->reqcount;
            debdata->debcount = debdata->reqdebcount;
            freedebchkptr += diff;
            LinkDmaParticalSets(debdata->chunk, debdata->count);
            return;
        }
    } else {
        if (freechunkcontrolsptr - diff > debrischunks * 2) {
            return;
        }
        for (i = diff; i < 0; i++) {
            freechunkcontrols[freechunkcontrolsptr]->chunk.pointer = debdata->chunk[i + debdata->count].pointer;
            freechunkcontrols[freechunkcontrolsptr]->frames =
                (int)((debtab[debdata->type]->etime + debtab[debdata->type]->numghosts * debtab[debdata->type]->ghosttime) * 60.0f);
            if (debinfo->mat == 7) {
                freechunkcontrols[freechunkcontrolsptr]->type = 7;
            } else {
                freechunkcontrols[freechunkcontrolsptr]->type = 0;
            }
            AddChunkControlToStack(freechunkcontrols[freechunkcontrolsptr],
                &debris_chunk_control_stack[debris_chunk_control_stack_index]);
            freechunkcontrolsptr++;
        }

        if (debdata->reqdebcount == 0) {
            for (i = 0; i < debrischunks + debrischunksglass; i++) {
                if (ParticleChunkRenderStack[i].chunk.pointer == debdata->chunk[0].pointer) {
                    ParticleChunkRenderStack[i].debinfo = debtab[debdata->type];
                    ParticleChunkRenderStack[i].debdata = NULL;
                    ParticleChunkRenderStack[i].rotmtx = debdata->rotmtx;
                    ParticleChunkRenderStack[i].x = debdata->x;
                    ParticleChunkRenderStack[i].y = debdata->y;
                    ParticleChunkRenderStack[i].z = debdata->z;
                    break;
                }
            }
        } else {
            LinkDmaParticalSets(&debdata->chunk[diff + debdata->count], -diff);
            for (i = 0; i < debrischunks + debrischunksglass; i++) {
                if (ParticleChunkRenderStack[i].chunk.pointer == NULL) {
                    ParticleChunkRenderStack[i].chunk.pointer = debdata->chunk[diff + debdata->count].pointer;
                    ParticleChunkRenderStack[i].debinfo = debtab[debdata->type];
                    ParticleChunkRenderStack[i].debdata = NULL;
                    ParticleChunkRenderStack[i].rotmtx = debdata->rotmtx;
                    ParticleChunkRenderStack[i].x = debdata->x;
                    ParticleChunkRenderStack[i].y = debdata->y;
                    ParticleChunkRenderStack[i].z = debdata->z;
                    break;
                }
            }
        }

        debdata->debcount = debdata->reqdebcount;
        debdata->count = debdata->reqcount;
        if (debdata->debcount == 0) {
            debdata->chunk[0].pointer = NULL;
        } else {
            LinkDmaParticalSets(debdata->chunk, debdata->count);
            return;
        }
    }
}

/* Computes the required chunk count for a requested particle capacity (clamped to 32 chunks)
 * and reallocates chunks via DebReAlloc2 if the chunk count changed. */
void DebReAlloc(debkeydatatype *debdata, int debcount)
{
    debinftype *debinfo = debtab[debdata->type];

    debdata->reqdebcount = debcount;
    if (debinfo->mat == 7) {
        debdata->reqcount = (debcount + 11) / 12;
    } else {
        debdata->reqcount = (debcount + 31) / 32;
    }

    if (debdata->reqcount > 32) {
        debdata->reqcount = 32;
        if (debinfo->mat == 7) {
            debdata->reqdebcount = 32 * 12;
        } else {
            debdata->reqdebcount = 32 * 32;
        }
    }

    if (debdata->reqcount != debdata->count) {
        DebReAlloc2(debdata);
    } else {
        debdata->debcount = debdata->reqdebcount;
    }
}

/* Releases an emitter key while scheduling its active chunks for delayed cleanup so live
 * particles finish playing out; falls back to DebFreeInstantly if the control pool is full. */
void DebFree(int *key)
{
    debinftype *debinfo = debtab[debkeydata[*key].type];
    debkeydatatype **emitter_stack;
    int i;

    if (*key == -1) {
        return;
    }

    if (freechunkcontrolsptr + debkeydata[*key].count > debrischunks * 2) {
        DebFreeInstantly(key);
        return;
    }

    for (i = 0; i < debkeydata[*key].count; i++) {
        DebChunkControl *ctrl;
        DebChunkControl **stack;

        freechunkcontrols[freechunkcontrolsptr]->chunk.pointer = debkeydata[*key].chunk[i].pointer;
        freechunkcontrols[freechunkcontrolsptr]->frames =
            (int)((debtab[debkeydata[*key].type]->etime + debtab[debkeydata[*key].type]->numghosts * debtab[debkeydata[*key].type]->ghosttime) * 60.0f);
        if (debinfo->mat == 7) {
            freechunkcontrols[freechunkcontrolsptr]->type = 7;
        } else {
            freechunkcontrols[freechunkcontrolsptr]->type = 0;
        }
        ctrl = freechunkcontrols[freechunkcontrolsptr];
        ctrl->debdata = &debkeydata[*key];
        stack = &debris_chunk_control_stack[debris_chunk_control_stack_index];
        while (*stack != NULL) {
            stack = &(*stack)->next;
        }
        *stack = ctrl;
        ctrl->next = NULL;
        freechunkcontrolsptr++;
    }

    for (i = 0; i < debrischunks + debrischunksglass; i++) {
        if (ParticleChunkRenderStack[i].chunk.pointer == debkeydata[*key].chunk[0].pointer) {
            ParticleChunkRenderStack[i].debdata = NULL;
            ParticleChunkRenderStack[i].rotmtx = debkeydata[*key].rotmtx;
            ParticleChunkRenderStack[i].x = debkeydata[*key].x;
            ParticleChunkRenderStack[i].y = debkeydata[*key].y;
            ParticleChunkRenderStack[i].z = debkeydata[*key].z;
            break;
        }
    }

    emitter_stack = FindDebrisEffectStack(&debkeydata[*key]);
    RemoveDebrisEffectFromStack(&debkeydata[*key], emitter_stack);
    debkeydata[*key].type = 0;
    freedebkeyptr--;
    freedebkeys[freedebkeyptr] = *key;
    *key = -1;
}

/* Unlinks a chunk control node from a stack list.
 * Inlined into RemoveAnyChunkControls (out-of-line RemoveChunkControlFromStack is at 0x0021F2C0). */
static inline void RemoveChunkControlFromStack(DebChunkControl *ctrl, DebChunkControl **stack)
{
    DebChunkControl *cur = *stack;

    if (cur == NULL) {
        return;
    }
    if (cur == ctrl) {
        *stack = ctrl->next;
        return;
    }
    while (1) {
        if (cur->next == NULL) {
            return;
        }
        if (cur->next == ctrl) {
            cur->next = ctrl->next;
            return;
        }
        cur = cur->next;
    }
}

/* Removes and recycles every pending chunk control referencing chunk across all 32 control stacks.
 * Inlined into DebFreeInstantly (out-of-line RemoveAnyChunkControls is at 0x0021F308). */
static inline void RemoveAnyChunkControls(void *chunk)
{
    int i;
    DebChunkControl *cur;
    DebChunkControl *found;

    for (i = 0; i < 32; i++) {
        while (1) {
            cur = debris_chunk_control_stack[i];
            found = NULL;
            while (cur != NULL) {
                if (cur->chunk.pointer == chunk) {
                    found = cur;
                    break;
                }
                cur = cur->next;
            }
            if (found == NULL) {
                break;
            }
            RemoveChunkControlFromStack(found, &debris_chunk_control_stack[i]);
            freechunkcontrolsptr--;
            found->next = NULL;
            freechunkcontrols[freechunkcontrolsptr] = found;
            found->chunk.pointer = NULL;
        }
    }
}

/* Immediately returns an emitter's chunks, render stack entries, pending controls, and key to their pools. */
void DebFreeInstantly(int *key)
{
    debinftype *debinfo = debtab[debkeydata[*key].type];
    debkeydatatype **emitter_stack;
    int i, j;

    if (*key == -1) {
        return;
    }

    if (debinfo->mat == 7) {
        freedebchkptrg -= debkeydata[*key].count;
        for (i = 0; i < debkeydata[*key].count; i++) {
            freedebchunksglass[i + freedebchkptrg] = debkeydata[*key].chunk[i].glass;
            for (j = 0; j < 12; j++) {
                debkeydata[*key].chunk[i].glass->debris[j].time = 10000000000.0f;
                debkeydata[*key].chunk[i].glass->debris[j].etime = 128.0f;
            }
            for (j = 0; j < debrischunks + debrischunksglass; j++) {
                if (ParticleChunkRenderStack[j].chunk.glass == debkeydata[*key].chunk[i].glass) {
                    ParticleChunkRenderStack[j].chunk.glass = NULL;
                    ParticleChunkRenderStack[j].debinfo = NULL;
                }
            }
            RemoveAnyChunkControls(debkeydata[*key].chunk[i].pointer);
        }
    } else {
        freedebchkptr -= debkeydata[*key].count;
        for (i = 0; i < debkeydata[*key].count; i++) {
            freedebchunks[i + freedebchkptr] = debkeydata[*key].chunk[i].normal;
            for (j = 0; j < 32; j++) {
                debkeydata[*key].chunk[i].normal->debris[j].time = 10000000000.0f;
                debkeydata[*key].chunk[i].normal->debris[j].etime = 128.0f;
            }
            for (j = 0; j < debrischunks + debrischunksglass; j++) {
                if (ParticleChunkRenderStack[j].chunk.normal == debkeydata[*key].chunk[i].normal) {
                    ParticleChunkRenderStack[j].chunk.normal = NULL;
                    ParticleChunkRenderStack[j].debinfo = NULL;
                }
            }
            RemoveAnyChunkControls(debkeydata[*key].chunk[i].pointer);
        }
    }

    emitter_stack = FindDebrisEffectStack(&debkeydata[*key]);
    RemoveDebrisEffectFromStack(&debkeydata[*key], emitter_stack);
    debkeydata[*key].type = 0;
    freedebkeyptr--;
    freedebkeys[freedebkeyptr] = *key;
    *key = -1;
}

/* Sets a debris effect's world rotation matrix from Z then Y angles. */
void DebrisOrientation(int key, short rotz, short roty)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].rotmtx = numtx_identity;
    NuMtxRotateZ(&debkeydata[key].rotmtx, rotz);
    NuMtxRotateY(&debkeydata[key].rotmtx, roty);
}

/* Sets a debris emitter's local emission rotation matrix from Z then Y angles. */
void DebrisEmitterOrientation(int key, short rotz, short roty)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].emitrotmtx = numtx_identity;
    NuMtxRotateZ(&debkeydata[key].emitrotmtx, rotz);
    NuMtxRotateY(&debkeydata[key].emitrotmtx, roty);
}

/* Initializes an emitter's start delay, rotor angles, and on-count from its effect interval offset. */
void DebrisStartOffset(int key, int offset)
{
    debinftype *debinfo;
    int cycle;
    int diff;

    if (key == -1) {
        return;
    }

    debinfo = debtab[debkeydata[key].type];
    if (debinfo->ival_on_ran != 0 || debinfo->ival_off_ran != 0) {
        debkeydata[key].delay = 0;
        return;
    }

    if (debinfo->gensort == 7) {
        debkeydata[key].delay = 0;
        debkeydata[key].rotory = offset * debinfo->variable_emit.y;
        debkeydata[key].rotorz = offset * debinfo->variable_emit.z;
    }

    cycle = debinfo->ival_on + debinfo->ival_off;
    diff = (globalframes % cycle) - offset;
    if (diff == 0) {
        debkeydata[key].delay = 0;
    } else {
        debkeydata[key].delay = cycle - diff;
    }

    debkeydata[key].oncount = debinfo->ival_on;
}

/* Sets an emitter's world position (guess: helper name is ours; inlined into AddVariableShotDebrisEffectMtx3 and AddDebrisEffect). */
static inline void DebrisPosition(int key, float x, float y, float z)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].x = x;
    debkeydata[key].y = y;
    debkeydata[key].z = z;
}

/* Sets an emitter's emission rotation matrix without translation (guess: helper name is ours; inlined into AddVariableShotDebrisEffectMtx3). */
static inline void DebrisEmitterOrientationMtx(int key, NUMTX *mtx)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].emitrotmtx = *mtx;
    debkeydata[key].emitrotmtx._30 = 0.0f;
    debkeydata[key].emitrotmtx._31 = 0.0f;
    debkeydata[key].emitrotmtx._32 = 0.0f;
}

/* Sets an emitter's bounce reflection plane parameters (guess: helper name is ours; inlined into AddDebrisEffect). */
static inline void DebrisRefPlane(int key, float refoff, float refbounce, short refrotz, short refroty)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].refbounce = refbounce;
    debkeydata[key].refoff = refoff;
    debkeydata[key].refrotz = refrotz;
    debkeydata[key].refroty = refroty;
}

/* Appends an emitter to a debris emitter stack list (guess: helper name is ours; inlined into AddDebrisEffect). */
static inline void AddDebrisEffectToStack(debkeydatatype *debdata, debkeydatatype **stack)
{
    debkeydatatype *cur;

    if (debdata->next != NULL) {
        debdata->next = NULL;
    }
    cur = *stack;
    while (cur != NULL) {
        stack = &cur->next;
        cur = cur->next;
    }
    *stack = debdata;
}

/* Appends a chunk control node to a control stack list (guess: helper name is ours; inlined into AddVariableShotDebrisEffectMtx3). */
static inline void AppendChunkControl(DebChunkControl *ctrl, DebChunkControl **stack)
{
    DebChunkControl *cur;

    cur = *stack;
    while (cur != NULL) {
        stack = &cur->next;
        cur = cur->next;
    }
    *stack = ctrl;
    ctrl->next = NULL;
}

/* Unlinks a chunk control node from a control stack list (guess: helper name is ours; inlined into AddVariableShotDebrisEffectMtx3 and DebrisShift). */
static inline void UnlinkChunkControl(DebChunkControl *ctrl, DebChunkControl **stack)
{
    DebChunkControl *cur = *stack;

    if (cur == NULL) {
        return;
    }
    if (cur == ctrl) {
        *stack = ctrl->next;
        return;
    }
    while (1) {
        if (cur->next == NULL) {
            return;
        }
        if (cur->next != ctrl) {
            cur = cur->next;
            continue;
        }
        cur->next = ctrl->next;
        return;
    }
}

/* Spawns a one-shot burst of debris particles on an effect's shared variable emitter with optional velocity and orientation matrices. */
void AddVariableShotDebrisEffectMtx3(int effect, NUVEC *pos, NUVEC *vel, int count, NUMTX *emitmtx, NUMTX *rotmtx)
{
    debinftype *debinfo;
    debkeydatatype *debdata;
    DebChunkControl *ctrl = NULL;
    int stack_idx = 0;
    float dist;
    int total;
    int new_chunks;
    int extra;
    int i, j;

    if (effect == -1) {
        return;
    }
    if (emitmtx == NULL) {
        emitmtx = &numtx_identity;
    }
    if (rotmtx == NULL) {
        rotmtx = &numtx_identity;
    }

    NuRandSeed(debrisseed);
    debinfo = debtab[effect];
    dist = CameraEmitterDistance(pos);
    if (dist < debinfo->cuton) {
        return;
    }
    if (debinfo->cutoff > 0.0f && dist >= debinfo->cutoff) {
        return;
    }

    total = count + debinfo->numghosts * count;
    if (debinfo->variable_key == -1) {
        if (freedebkeyptr >= 512) {
            return;
        }
        debinfo->variable_key = freedebkeys[freedebkeyptr++];
        debdata = &debkeydata[debinfo->variable_key];
        debdata->type = effect;
        debdata->count = 0;
        debdata->debcount = 0;
        debdata->pointer = 0;
        debdata->genptr = gensorttab[debinfo->gensort];
        debdata->gencode = gencodetab[debinfo->gencode];
        debdata->rotmtx = *rotmtx;
        debdata->rotmtx._30 = 0.0f;
        debdata->rotmtx._31 = 0.0f;
        debdata->rotmtx._32 = 0.0f;
        DebrisPosition(debinfo->variable_key, 0.0f, 0.0f, 0.0f);
    } else {
        debdata = &debkeydata[debinfo->variable_key];
    }

    if (debinfo->mat == 7) {
        if (debdata->debcount + total > debdata->count * 12) {
            if (debdata->count < 0) {
                debdata->count = 0;
            }
            new_chunks = (debdata->debcount + total + 11) / 12;
            extra = new_chunks - debdata->count;
            if (freedebchkptrg + extra >= debrischunksglass) {
                return;
            }
            if (new_chunks > 32) {
                return;
            }
            for (i = 0; i < extra; i++) {
                debdata->chunk[debdata->count++].glass = freedebchunksglass[freedebchkptrg++];
            }
            debdata->count = new_chunks;
            LinkDmaParticalSets(debdata->chunk, new_chunks);
            if (new_chunks == extra) {
                for (i = 0; i < debrischunks + debrischunksglass; i++) {
                    if (ParticleChunkRenderStack[i].chunk.pointer == NULL) {
                        ParticleChunkRenderStack[i].chunk.glass = debdata->chunk[0].glass;
                        ParticleChunkRenderStack[i].debdata = debdata;
                        ParticleChunkRenderStack[i].debinfo = debinfo;
                        break;
                    }
                }
            }
        }
    } else {
        if (debdata->debcount + total > debdata->count * 32) {
            if (debdata->count < 0) {
                debdata->count = 0;
            }
            new_chunks = (debdata->debcount + total + 31) / 32;
            extra = new_chunks - debdata->count;
            if (freedebchkptr + extra >= debrischunks) {
                return;
            }
            if (new_chunks > 32) {
                return;
            }
            for (i = 0; i < extra; i++) {
                debdata->chunk[debdata->count++].normal = freedebchunks[freedebchkptr++];
            }
            debdata->count = new_chunks;
            LinkDmaParticalSets(debdata->chunk, new_chunks);
            if (new_chunks == extra) {
                for (i = 0; i < debrischunks + debrischunksglass; i++) {
                    if (ParticleChunkRenderStack[i].chunk.pointer == NULL) {
                        ParticleChunkRenderStack[i].chunk.normal = debdata->chunk[0].normal;
                        ParticleChunkRenderStack[i].debdata = debdata;
                        ParticleChunkRenderStack[i].debinfo = debinfo;
                        break;
                    }
                }
            }
        }
    }

    debdata->debcount += total;
    debdata->toffx = pos->x;
    debdata->toffy = pos->y;
    debdata->toffz = pos->z;
    if (vel != NULL) {
        debdata->toffmx = vel->x;
        debdata->toffmy = vel->y;
        debdata->toffmz = vel->z;
    } else {
        debdata->toffmx = 0.0f;
        debdata->toffmy = 0.0f;
        debdata->toffmz = 0.0f;
    }

    DebrisEmitterOrientationMtx(debinfo->variable_key, emitmtx);

    for (i = 0; i < count; i++) {
        debdata->genptr(debdata, debinfo);
    }

    for (i = debdata->disposed; i < debdata->count; i++) {
        if (freechunkcontrolsptr < debrischunks * 2) {
            DebChunkControl *new_ctrl;

            freechunkcontrols[freechunkcontrolsptr]->chunk.pointer = debdata->chunk[i].pointer;
            new_ctrl = freechunkcontrols[freechunkcontrolsptr];
            new_ctrl->frames = (int)((debinfo->etime + debinfo->numghosts * debinfo->ghosttime) * 60.0f);
            new_ctrl->type = 1;
            new_ctrl->debdata = debdata;
            AppendChunkControl(new_ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
            debdata->disposed++;
            freechunkcontrolsptr++;
        }
    }

    if (debdata->disposed == debdata->count) {
        for (j = 0; j < 32; j++) {
            DebChunkControl *cur = debris_chunk_control_stack[j];

            while (cur != NULL) {
                if (cur->chunk.pointer == debdata->chunk[debdata->disposed - 1].pointer) {
                    ctrl = cur;
                    stack_idx = j;
                    break;
                }
                cur = cur->next;
            }
            if (ctrl != NULL) {
                break;
            }
        }

        if (ctrl != NULL) {
            ctrl->frames = (int)((debinfo->etime + debinfo->numghosts * debinfo->ghosttime) * 60.0f);
            if (stack_idx != debris_chunk_control_stack_index) {
                UnlinkChunkControl(ctrl, &debris_chunk_control_stack[stack_idx]);
                ctrl->next = NULL;
                AppendChunkControl(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
            }
        }
    }

    debrisseed = NuRandReadSeed();
}

/* Allocates or reinitializes a persistent debris emitter at (x, y, z) and registers it on the active emitter stack. */
void AddDebrisEffect(int *key, int effect, float x, float y, float z)
{
    debinftype *debinfo;
    int i;

    if (effect == -1) {
        return;
    }

    if (*key == -1) {
        *key = DebAlloc();
        if (*key == -1) {
            return;
        }
    }

    debinfo = debtab[effect];
    debkeydata[*key].type = effect;
    debkeydata[*key].active = 1;
    DebrisStartOffset(*key, debinfo->ival_offset);
    debkeydata[*key].oncount = debtab[effect]->ival_on + (int)(NuRandFloat() * debtab[effect]->ival_on_ran);
    debkeydata[*key].genptr = gensorttab[debinfo->gensort];
    debkeydata[*key].gencode = gencodetab[debinfo->gencode];
    debkeydata[*key].rotory = 0;
    debkeydata[*key].rotorz = 0;
    debkeydata[*key].sphere_next = 0;
    debkeydata[*key].sphere_next_emit = 1;

    for (i = 0; i < debtab[effect]->numspheres; i++) {
        debkeydata[*key].spheres[i].t = -1.0f;
    }

    debkeydata[*key].toffx = 0.0f;
    debkeydata[*key].toffy = 0.0f;
    debkeydata[*key].toffz = 0.0f;
    debkeydata[*key].toffmx = 0.0f;
    debkeydata[*key].toffmy = 0.0f;
    debkeydata[*key].toffmz = 0.0f;
    debkeydata[*key].room_id = -1;
    debkeydata[*key].gscene = NULL;

    DebrisPosition(*key, x, y, z);
    DebrisEmitterOrientation(*key, 0, 0);
    DebrisOrientation(*key, 0, 0);
    DebrisRefPlane(*key, 0.0f, 0.9f, 0, 0);
    AddDebrisEffectToStack(&debkeydata[*key], &debris_emitter_stack[debris_emitter_stack_index]);
}

/* Transforms all active debris emitters and detached render-stack chunks by mtx, detaching variable-shot chunks first. */
void DebrisShift(NUMTX *mtx)
{
    int i, j, k;

    for (i = 0; i < 512; i++) {
        debkeydatatype *debdata = &debkeydata[i];

        if (debdata->type != 0) {
            if (i == debtab[debdata->type]->variable_key) {
                if (debdata->disposed != 0) {
                    for (j = 0; j < debdata->disposed; j++) {
                        DebChunkControl *ctrl = NULL;
                        int stack_idx = 0;

                        for (k = 0; k < 32; k++) {
                            DebChunkControl *cur = debris_chunk_control_stack[k];

                            while (cur != NULL) {
                                if (cur->chunk.pointer == debdata->chunk[j].pointer) {
                                    ctrl = cur;
                                    stack_idx = k;
                                    break;
                                }
                                cur = cur->next;
                            }
                            if (ctrl != NULL) {
                                break;
                            }
                        }

                        if (ctrl != NULL) {
                            UnlinkChunkControl(ctrl, &debris_chunk_control_stack[stack_idx]);
                            freechunkcontrolsptr--;
                            ctrl->next = NULL;
                            freechunkcontrols[freechunkcontrolsptr] = ctrl;
                        }
                    }
                    debdata->disposed = 0;
                }
                DebReAlloc(&debkeydata[i], 0);
            } else {
                NuMtxMulR(&debkeydata[i].rotmtx, mtx, &debkeydata[i].rotmtx);
                NuVecMtxTransform((NUVEC *)&debkeydata[i].x, (NUVEC *)&debkeydata[i].x, mtx);
            }
        }
    }

    for (i = 0; i < debrischunks + debrischunksglass; i++) {
        if (ParticleChunkRenderStack[i].chunk.pointer != NULL && ParticleChunkRenderStack[i].debdata == NULL) {
            NuMtxMulR(&ParticleChunkRenderStack[i].rotmtx, mtx, &ParticleChunkRenderStack[i].rotmtx);
            NuVecMtxTransform((NUVEC *)&ParticleChunkRenderStack[i].x, (NUVEC *)&ParticleChunkRenderStack[i].x, mtx);
        }
    }
}

/* Our name for the strict max macro used in DebrisDraw (guess). */
#define DEBRIS_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Draws all active debris particle chunks matching drawflag (or glass when drawflag == 2),
 * performing distance, portal, and camera frustum culling first (guess: unused first parameter). */
void DebrisDraw(int group, int drawflag)
{
    int i;
    NUMTX mtx;
    NUVEC pos;
    NUVEC min;
    NUVEC max;

    if (render_debris_enabled == 0) {
        return;
    }
    if (Debris_Init == 0) {
        return;
    }

    DebMat[7]->tid = debris_rt;

    for (i = 0; i < debrischunks + debrischunksglass; i++) {
        if (ParticleChunkRenderStack[i].chunk.pointer != NULL) {
            debinftype *debinfo = ParticleChunkRenderStack[i].debinfo;
            debkeydatatype *debdata = ParticleChunkRenderStack[i].debdata;
            int skip = 1;

            if (debinfo->DmaDebTypePointer != NULL) {
                if (debinfo->mat == 7) {
                    if (drawflag == 2) {
                        skip = 0;
                    }
                } else {
                    if (debinfo->drawflag == drawflag) {
                        skip = 0;
                    }
                }

                if (skip == 0) {
                    int draw = 1;

                    if (ParticleChunkRenderStack[i].debdata != NULL) {
                        if (debinfo->drawcutoff > 0.0f) {
                            if (CameraEmitterDistance((NUVEC *)&debdata->x) > debinfo->drawcutoff) {
                                draw = 0;
                            }
                        }

                        if (debinfo->gensort == 0 &&
                            (debinfo->variable_key == -1 || &debkeydata[debinfo->variable_key] != debdata)) {
                            float radius;

                            mtx = debdata->rotmtx;
                            NuMtxTranslate(&mtx, (NUVEC *)&debdata->x);

                            max.x = (debinfo->emitmag + debinfo->variable_emit.x) * debinfo->etime + debinfo->variable_start.x;
                            max.y = (debinfo->emitmag + debinfo->variable_emit.y) * debinfo->etime + debinfo->variable_start.y;
                            max.z = (debinfo->emitmag + debinfo->variable_emit.z) * debinfo->etime + debinfo->variable_start.z;
                            NuVecMtxRotate(&max, &max, &debdata->emitrotmtx);

                            if (max.x < 0.0f) {
                                max.x = -max.x;
                            }
                            if (max.y < 0.0f) {
                                max.y = -max.y;
                            }
                            if (max.z < 0.0f) {
                                max.z = -max.z;
                            }

                            max.x += debinfo->maxsize / 10000.0f;
                            max.y += debinfo->maxsize / 10000.0f;
                            max.z += debinfo->maxsize / 10000.0f;

                            max.x += 0.2f;
                            max.y += 0.2f;
                            max.z += 0.2f;

                            min.x = -max.x;
                            min.y = -max.y;
                            min.z = -max.z;

                            if (debinfo->grav > 0.0f) {
                                max.y += debinfo->grav * debinfo->etime * debinfo->etime;
                            } else if (debinfo->grav < 0.0f) {
                                min.y += debinfo->grav * debinfo->etime * debinfo->etime;
                            }

                            radius = DEBRIS_MAX(DEBRIS_MAX(max.x, max.z), DEBRIS_MAX(max.y, -min.y));

                            if (debdata->gscene != NULL && debdata->room_id != -1) {
                                if (NuPortalClipTest(debdata->gscene, (NUVEC *)&debdata->x, debdata->room_id, radius) == 0) {
                                    draw = 0;
                                }
                            }

                            if (NuCameraClipTestExtents(&min, &max, &mtx) == 0) {
                                draw = 0;
                            }
                        }

                        mtx = ParticleChunkRenderStack[i].debdata->rotmtx;
                        pos.x = ParticleChunkRenderStack[i].debdata->x;
                        pos.y = ParticleChunkRenderStack[i].debdata->y;
                        pos.z = ParticleChunkRenderStack[i].debdata->z;
                    } else {
                        if (debinfo->drawcutoff > 0.0f) {
                            if (CameraEmitterDistance((NUVEC *)&ParticleChunkRenderStack[i].x) > debinfo->drawcutoff) {
                                draw = 0;
                            }
                        }

                        mtx = ParticleChunkRenderStack[i].rotmtx;
                        pos.x = ParticleChunkRenderStack[i].x;
                        pos.y = ParticleChunkRenderStack[i].y;
                        pos.z = ParticleChunkRenderStack[i].z;
                    }

                    if (draw != 0) {
                        NuMtxTranslate(&mtx, &pos);
                        if (debinfo->mat == 7) {
                            NuRndrParticleGroup(
                                ParticleChunkRenderStack[i].chunk.glass,
                                ParticleChunkRenderStack[i].debinfo->DmaDebTypePointer,
                                DebMat[ParticleChunkRenderStack[i].debinfo->mat],
                                &mtx,
                                globaltime,
                                debinfo->distortx,
                                debinfo->distorty,
                                debinfo->cutoff,
                                4);
                        } else {
                            NuRndrParticleGroup(
                                ParticleChunkRenderStack[i].chunk.normal,
                                ParticleChunkRenderStack[i].debinfo->DmaDebTypePointer,
                                DebMat[ParticleChunkRenderStack[i].debinfo->mat],
                                &mtx,
                                globaltime,
                                debinfo->distortx,
                                debinfo->distorty,
                                debinfo->cutoff,
                                0);
                        }
                    }
                }
            }
        }
    }
}

/* Finds an emitter's key in debkeydata and frees it via DebFree.
 * Inlined into Debris (out-of-line DebFreeWithoutKey is at 0x0021F3D8). */
static inline void DebFreeWithoutKey(debkeydatatype *debdata)
{
    int i;

    for (i = 0; i < 512; i++) {
        if (&debkeydata[i] == debdata) {
            int key = i;

            DebFree(&key);
            return;
        }
    }
}

/* Unlinks an emitter from an emitter stack list (our name for the inlined
 * RemoveDebrisEffectFromStack, whose out-of-line copy is at 0x0021EDD0). */
static inline void UnlinkDebrisEffect(debkeydatatype *debdata, debkeydatatype **stack)
{
    if (stack == NULL) {
        return;
    }
    if (*stack != NULL) {
        if (*stack == debdata) {
            *stack = debdata->next;
        } else {
            debkeydatatype *cur = *stack;

            while (cur->next != NULL) {
                if (cur->next == debdata) {
                    cur->next = debdata->next;
                    break;
                }
                cur = cur->next;
            }
        }
    }
    debdata->next = NULL;
}

/* Advances the debris simulation by one frame when enabled and unpaused: updates emitter
 * triggers, collision spheres, chunk allocations, particle generation, intervals, sound timers,
 * emitter scheduling buckets, and delayed chunk-control actions (bounces and chunk recycling). */
void Debris(int paused)
{
    debkeydatatype *debdata;
    debkeydatatype *debnext;
    debinftype *debinfo;
    DebChunkControl *ctrl;
    DebChunkControl *ctrlnext;

    if (render_debris_enabled == 0) {
        return;
    }
    if (paused != 0) {
        return;
    }

    globaltime += timeincrement;
    globalframes++;
    NuRandSeed(debrisseed);

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        debnext = debdata->next;
        if (debdata->trigger_type != 0) {
            if (debdata->trigger_type == 1) {
                if (debdata->trigger_id != -1) {
                    debdata->active = object_switches[debdata->trigger_id];
                }
            }
        }
        debdata = debnext;
    }

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        debnext = debdata->next;
        debinfo = debtab[debdata->type];
        if (debinfo->numspheres != 0) {
            int i;

            for (i = 0; i < debinfo->numspheres; i++) {
                if (debdata->spheres[i].t != -1.0f) {
                    debdata->spheres[i].t += timeincrement;
                    if (debdata->spheres[i].t > debinfo->etime) {
                        debdata->spheres[i].t = -1.0f;
                    }
                }
            }
            debdata->sphere_next_emit--;
            if (debdata->delay == 0 && debdata->active != 0 && debdata->sphere_next_emit <= 0) {
                NUVEC vec;

                debdata->spheres[debdata->sphere_next].t = 0.0f;
                vec.x = 0.0f;
                vec.y = debinfo->emitmag;
                vec.z = 0.0f;
                NuVecMtxTransform(&vec, &vec, &debdata->emitrotmtx);
                debdata->spheres[debdata->sphere_next].emit = vec;
                debdata->sphere_next++;
                if (debdata->sphere_next >= debinfo->numspheres) {
                    debdata->sphere_next = 0;
                }
                debdata->sphere_next_emit = (debinfo->etime * 60.0f) / debinfo->numspheres;
            }
        }
        debdata = debnext;
    }

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        debnext = debdata->next;
        if (debdata->reqdebcount != debdata->debcount) {
            DebReAlloc2(debdata);
        }
        debdata = debnext;
    }

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        debnext = debdata->next;
        debinfo = debtab[debdata->type];
        if (debdata->delay == 0) {
            float dist = CameraEmitterDistance((NUVEC *)&debdata->x);

            if (debdata->active != 0) {
                if (dist < debinfo->cuton || (debinfo->cutoff > 0.0f && dist > debinfo->cutoff)) {
                    debdata->active = 0;
                }
                if (debris_render_group != 0 && debdata->group_id != 0 && debdata->group_id != debris_render_group) {
                    debdata->active = 0;
                }
            }

            if (debdata->active != 0) {
                if (debdata->reqcount == 0) {
                    DebReAlloc(debdata, debinfo->debnum);
                }
                if (debdata->count > 0) {
                    if (debinfo->generate > 0) {
                        int i;

                        for (i = 0; i < debinfo->generate; i++) {
                            debdata->genptr(debdata, debinfo);
                        }
                    } else if (debinfo->generate < 0) {
                        if ((globalframes % ABS(debinfo->generate)) == 0) {
                            debdata->genptr(debdata, debinfo);
                        }
                    }
                }
            } else {
                if (dist >= debinfo->cuton && (debinfo->cutoff == 0.0f || dist <= debinfo->cutoff)) {
                    if (debris_render_group == 0 || debdata->group_id == 0 || debdata->group_id == debris_render_group) {
                        debdata->active = 1;
                    }
                }
                if (debdata->active == 0) {
                    if (debdata->reqcount != 0) {
                        DebReAlloc(debdata, 0);
                    }
                }
            }
        }
        debdata = debnext;
    }

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        debnext = debdata->next;
        debinfo = debtab[debdata->type];
        if (debdata->delay == 0) {
            debdata->oncount--;
            if (debdata->active == 0 && (debinfo->ival_off == 0 || debinfo->ival_off_ran != 0)) {
                debdata->delay = (NuRand(NULL) % 8) + 20;
            } else {
                debdata->delay = 1;
            }

            if (debdata->oncount == 0) {
                int i;

                debdata->delay += debinfo->ival_off;
                if (debinfo->ival_off_ran != 0) {
                    debdata->delay += (int)(NuRandFloat() * debinfo->ival_off_ran) + 1;
                }
                debdata->oncount = debinfo->ival_on;
                if (debinfo->ival_on_ran != 0) {
                    debdata->oncount += (int)(NuRandFloat() * debinfo->ival_on_ran) + 1;
                }

                for (i = 0; i < 4; i++) {
                    if (debinfo->sounds[i].id != -1) {
                        if (debinfo->sounds[i].type == DEBRIS_SOUND_ONEDGE) {
                            debdata->sound_next[i] = debdata->delay;
                        } else if (debinfo->sounds[i].type == DEBRIS_SOUND_OFFEDGE) {
                            debdata->sound_next[i] = debdata->delay + debdata->oncount - 1;
                        }
                    }
                }

                if (debdata->instances != 0) {
                    debdata->instances--;
                    if (debdata->instances == 0) {
                        DebFreeWithoutKey(debdata);
                        debdata->delay = 33;
                    }
                }
            }
        }
        debdata = debnext;
    }

    debdata = debris_emitter_stack[debris_emitter_stack_index];
    while (debdata != NULL) {
        int i;

        debnext = debdata->next;
        debinfo = debtab[debdata->type];
        if (debinfo->numspheres != 0) {
            UnlinkDebrisEffect(debdata, &debris_emitter_stack[debris_emitter_stack_index]);
            AddDebrisEffectToStack(debdata, &debris_emitter_stack[(debris_emitter_stack_index + 1) & 31]);
            debdata->delay--;
            for (i = 0; i < 4; i++) {
                debdata->sound_next[i]--;
            }
        } else {
            if (debdata->delay >= 32) {
                debdata->delay -= 32;
                for (i = 0; i < 4; i++) {
                    debdata->sound_next[i] -= 32;
                }
            } else {
                UnlinkDebrisEffect(debdata, &debris_emitter_stack[debris_emitter_stack_index]);
                AddDebrisEffectToStack(debdata, &debris_emitter_stack[(debris_emitter_stack_index + debdata->delay) & 31]);
                for (i = 0; i < 4; i++) {
                    debdata->sound_next[i] -= debdata->delay;
                }
                debdata->delay = 0;
            }
        }
        debdata = debnext;
    }

    debris_emitter_stack_index = (debris_emitter_stack_index + 1) & 31;

    ctrl = debris_chunk_control_stack[debris_chunk_control_stack_index];
    while (ctrl != NULL) {
        ctrlnext = ctrl->next;
        if (ctrl->frames == 0) {
            if (ctrl->type == 5) {
                uv1deb *deb;
                float t1, t2;
                float old_y;
                int keep = 0;

                debinfo = debtab[ctrl->debtype];
                deb = &ctrl->chunk.normal->debris[ctrl->index];
                old_y = deb->my * ctrl->time;
                deb->my = -ctrl->refbounce * (deb->my + ctrl->time * debinfo->grav * 2.0f) - ctrl->time * debinfo->grav * 2.0f;
                deb->y -= deb->my * ctrl->time - old_y;

                if (SolveQuadratic(debinfo->grav, deb->my, deb->y - ctrl->refoff, &t1, &t2)) {
                    if ((t1 < t2 ? t2 : t1) < debinfo->etime) {
                        ctrl->frames = (int)(((t1 < t2 ? t2 : t1) - ctrl->time) * 60.0f);
                        ctrl->time = (t1 < t2 ? t2 : t1);
                        if (ctrl->frames == 0) {
                            if (t2 != t1) {
                                deb->my = 0.0f;
                                deb->y = ctrl->refoff;
                            }
                        } else {
                            if (ctrl->frames >= 32) {
                                ctrl->frames -= 32;
                            } else {
                                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                                ctrl->next = NULL;
                                AppendChunkControl(ctrl, &debris_chunk_control_stack[(debris_chunk_control_stack_index + ctrl->frames) & 31]);
                                ctrl->frames = 0;
                            }
                            keep = 1;
                        }
                    }
                }

                if (keep == 0) {
                    RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                    freechunkcontrolsptr--;
                    ctrl->next = NULL;
                    freechunkcontrols[freechunkcontrolsptr] = ctrl;
                    ctrl->chunk.pointer = NULL;
                }
            } else if (ctrl->type == 6) {
                NUVEC norm = { 1.0f, 0.0f, 0.0f };
                uv1deb *deb = &ctrl->chunk.normal->debris[ctrl->index];
                float old_x, old_z;
                float dot;

                NuVecRotateY(&norm, &norm, ctrl->refroty);
                old_z = deb->mz * ctrl->time;
                old_x = deb->mx * ctrl->time;
                dot = (deb->mx * norm.x + deb->mz * norm.z) * -(ctrl->refbounce + 1.0f);
                deb->mx += dot * norm.x;
                deb->mz += dot * norm.z;
                deb->z -= deb->mz * ctrl->time - old_z;
                deb->x -= deb->mx * ctrl->time - old_x;

                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                freechunkcontrolsptr--;
                ctrl->next = NULL;
                freechunkcontrols[freechunkcontrolsptr] = ctrl;
                ctrl->chunk.pointer = NULL;
            } else if (ctrl->type == 3) {
                int i;

                freedebchkptr--;
                freedebchunks[freedebchkptr] = ctrl->chunk.normal;
                for (i = 0; i < 32; i++) {
                    ctrl->chunk.normal->debris[i].time = 10000000000.0f;
                    ctrl->chunk.normal->debris[i].etime = 128.0f;
                }
                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                freechunkcontrolsptr--;
                ctrl->next = NULL;
                freechunkcontrols[freechunkcontrolsptr] = ctrl;
                ctrl->chunk.pointer = NULL;
            } else if (ctrl->type == 8) {
                int i;

                freedebchkptrg--;
                freedebchunksglass[freedebchkptrg] = ctrl->chunk.glass;
                for (i = 0; i < 12; i++) {
                    ctrl->chunk.glass->debris[i].time = 10000000000.0f;
                    ctrl->chunk.glass->debris[i].etime = 128.0f;
                }
                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                freechunkcontrolsptr--;
                ctrl->next = NULL;
                freechunkcontrols[freechunkcontrolsptr] = ctrl;
                ctrl->chunk.pointer = NULL;
            } else if (ctrl->type == 2) {
                LinkDmaParticalSets(&ctrl->chunk, 1);
                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                ctrl->next = NULL;
                AppendChunkControl(ctrl, &debris_chunk_control_stack[(debris_chunk_control_stack_index + 4) & 31]);
                ctrl->frames = 0;
                if (debtab[ctrl->debdata->type]->mat == 7) {
                    ctrl->type = 8;
                } else {
                    ctrl->type = 3;
                }
            } else if (ctrl->type == 0 || ctrl->type == 7) {
                int i;

                for (i = 0; i < debrischunks + debrischunksglass; i++) {
                    if (ParticleChunkRenderStack[i].chunk.pointer == ctrl->chunk.pointer) {
                        ParticleChunkRenderStack[i].chunk.pointer = NULL;
                        ParticleChunkRenderStack[i].debdata = NULL;
                        ParticleChunkRenderStack[i].debinfo = NULL;
                        break;
                    }
                }
                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                ctrl->next = NULL;
                AppendChunkControl(ctrl, &debris_chunk_control_stack[(debris_chunk_control_stack_index + 4) & 31]);
                ctrl->frames = 0;
                if (ctrl->type == 0) {
                    ctrl->type = 3;
                } else if (ctrl->type == 7) {
                    ctrl->type = 8;
                }
            } else if (ctrl->type == 1) {
                int idx = 0;
                int i;

                for (i = 0; i < ctrl->debdata->count; i++) {
                    if (ctrl->debdata->chunk[i].pointer == ctrl->chunk.pointer) {
                        idx = i;
                        break;
                    }
                }
                for (i = idx; i < ctrl->debdata->count - 1; i++) {
                    ctrl->debdata->chunk[i].pointer = ctrl->debdata->chunk[i + 1].pointer;
                }
                ctrl->debdata->chunk[ctrl->debdata->count - 1].pointer = NULL;

                ctrl->debdata->disposed--;
                ctrl->debdata->count--;
                if (ctrl->debdata->count > 0) {
                    if (debtab[ctrl->debdata->type]->mat == 7) {
                        ctrl->debdata->pointer -= 12;
                        ctrl->debdata->debcount -= 12;
                    } else {
                        ctrl->debdata->pointer -= 32;
                        ctrl->debdata->debcount -= 32;
                    }
                } else {
                    ctrl->debdata->pointer = 0;
                    ctrl->debdata->debcount = 0;
                }

                if (ctrl->debdata->count > 0) {
                    LinkDmaParticalSets(ctrl->debdata->chunk, ctrl->debdata->count);
                } else {
                    ctrl->debdata->chunk[0].pointer = NULL;
                }

                if (idx == 0) {
                    for (i = 0; i < debrischunks + debrischunksglass; i++) {
                        if (ParticleChunkRenderStack[i].chunk.pointer == ctrl->chunk.pointer) {
                            ParticleChunkRenderStack[i].chunk.pointer = ctrl->debdata->chunk[0].pointer;
                            if (ctrl->debdata->count == 0) {
                                ParticleChunkRenderStack[i].debdata = NULL;
                                ParticleChunkRenderStack[i].debinfo = NULL;
                            }
                            break;
                        }
                    }
                }

                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                ctrl->next = NULL;
                AppendChunkControl(ctrl, &debris_chunk_control_stack[(debris_chunk_control_stack_index + 4) & 31]);
                ctrl->type = 2;
                ctrl->frames = 0;
            }
        } else {
            if (ctrl->frames >= 32) {
                ctrl->frames -= 32;
            } else {
                RemoveChunkControlFromStack(ctrl, &debris_chunk_control_stack[debris_chunk_control_stack_index]);
                ctrl->next = NULL;
                AppendChunkControl(ctrl, &debris_chunk_control_stack[(debris_chunk_control_stack_index + ctrl->frames) & 31]);
                ctrl->frames = 0;
            }
        }
        ctrl = ctrlnext;
    }

    debris_chunk_control_stack_index = (debris_chunk_control_stack_index + 1) & 31;
    debrisseed = NuRandReadSeed();
}

/* Finds a debris effect index by name, preferring pageid, then page 0, then any page. */
int LookupDebrisEffectPage(char *name, char pageid)
{
    int i;

    for (i = 1; i < 256; i++) {
        if (debtab[i] != NULL && debtab[i]->pageid == pageid && strcmp(debtab[i]->id, name) == 0) {
            return i;
        }
    }

    for (i = 1; i < 256; i++) {
        if (debtab[i] != NULL && debtab[i]->pageid == 0 && strcmp(debtab[i]->id, name) == 0) {
            return i;
        }
    }

    for (i = 1; i < 256; i++) {
        if (debtab[i] != NULL && strcmp(debtab[i]->id, name) == 0) {
            return i;
        }
    }

    return -1;
}

/* Tests a sphere at pos with radius against all active debris collision spheres and returns the first hit emitter index or -1. */
int DebrisCollisionCheck(NUVEC *pos, float radius)
{
    int i, j, k;
    float sph_rad = 0.0f;

    for (i = 0; i < 512; i++) {
        if (debkeydata[i].type != 0 && debkeydata[i].type != -1) {
            debinftype *debinfo = debtab[debkeydata[i].type];

            if (debinfo->numspheres != 0) {
                for (j = 0; j < debinfo->numspheres; j++) {
                    float t = debkeydata[i].spheres[j].t;

                    if (t != -1.0f) {
                        float frac;

                        debris_collide_pt.x = debkeydata[i].spheres[j].emit.x * t;
                        debris_collide_pt.y = debkeydata[i].spheres[j].emit.y * t;
                        debris_collide_pt.z = debkeydata[i].spheres[j].emit.z * t;
                        debris_collide_pt.y += debinfo->grav * (t * t);
                        debris_collide_pt.x += debkeydata[i].x;
                        debris_collide_pt.y += debkeydata[i].y;
                        debris_collide_pt.z += debkeydata[i].z;

                        frac = t / debinfo->etime;
                        for (k = 0; k < 7; k++) {
                            if (frac >= debinfo->sphereslot[k].t && frac <= debinfo->sphereslot[k + 1].t) {
                                break;
                            }
                        }

                        sph_rad = debinfo->sphereslot[k].r +
                            ((frac - debinfo->sphereslot[k].t) / (debinfo->sphereslot[k + 1].t - debinfo->sphereslot[k].t)) *
                            (debinfo->sphereslot[k + 1].r - debinfo->sphereslot[k].r);
                    }

                    if (NuVecDistSqr(pos, &debris_collide_pt, NULL) < (radius + sph_rad) * (radius + sph_rad)) {
                        return i;
                    }
                }
            }
        }
    }

    return -1;
}

/* Initializes the glass debris render-target texture, copy UV extents, and copy material once. */
void DebrisGlassInit(void)
{
    int w;
    int h;

    if (debris_initialised != 0) {
        return;
    }

    if (debris_rt == 0) {
        NUTEX tex;

        tex.type = NUTEX_RTT24;
        tex.width = PS2_REZ_W;
        tex.height = PS2_REZ_H;
        debris_rt = NuTexCreate(&tex);
    }

    w = NuPower2(PS2_REZ_W);
    debrisu1 = (PS2_REZ_W - 1.0f) / w;
    h = NuPower2(PS2_REZ_H);
    debrisv1 = (PS2_REZ_H - 1.0f) / h;

    if (debris_copy_mtl == NULL) {
        debris_copy_mtl = NuMtlCreate(1);
        debris_copy_mtl->diffuse.r = 1.0f;
        debris_copy_mtl->diffuse.g = 1.0f;
        debris_copy_mtl->diffuse.b = 1.0f;
        debris_copy_mtl->attrib.cull = 2;
        debris_copy_mtl->attrib.zmode = 3;
        debris_copy_mtl->attrib.filter = 0;
        debris_copy_mtl->attrib.lighting = 2;
        debris_copy_mtl->attrib.colour = 1;
        debris_copy_mtl->alpha = 0.999f;
        debris_copy_mtl->attrib.alpha = 0;
        debris_copy_mtl->tid = -1;
        NuMtlUpdate(debris_copy_mtl);
    }

    debris_initialised = 1;
}

/* Copies the framebuffer into the glass render target when glass chunks are active, then renders glass debris and rain. */
void DebrisDrawGlass(void)
{
    int addr;

    if (debris_initialised == 0) {
        return;
    }

    addr = NuTexReserve(NuTexGetReqSize(debris_rt, 0));
    if (freedebchkptrg > 0) {
        NuTexAssignAddr(debris_rt, addr);
        if (NuRndrBeginScene(debris_rt)) {
            NuRndrRectUV2di(0, 0, PS2_REZ_W * 16, PS2_REZ_H * 16, 0.0f, 0.0f, debrisu1, debrisv1,
                COLOUR32(0x80, 0x80, 0x80, 0x80), debris_copy_mtl);
            NuRndrEndSceneEx(0);
        }
    }

    if (NuRndrBeginSceneEx(-1, -2, 1)) {
        if (freedebchkptrg > 0) {
            DebrisDraw(0, 2);
        }
        NuRainDraw(addr);
        NuRndrEndSceneEx(0);
    }

    NuTexUnReserve();
}

/* Spawns count particles immediately from an active emitter via its generator callback (guess: param type and purpose). */
void AddDebEff(int key, int param, int count)
{
    int i;

    if (debkeydata[key].active == 0) {
        return;
    }

    for (i = 0; i < count; i++) {
        debkeydata[key].genptr(&debkeydata[key], debtab[debkeydata[key].type], param);
    }
}

/* Deactivates a debris emitter if its key handle is valid. */
void DebrisOff(int *key)
{
    if (*key == -1) {
        return;
    }

    debkeydata[*key].active = 0;
}

/* Activates a debris emitter if its key handle is valid. */
void DebrisOn(int *key)
{
    if (*key == -1) {
        return;
    }

    debkeydata[*key].active = 1;
}

/* Creates a debris emitter at pos that runs for a finite number of on/off instances with zero initial delay. */
void AddFiniteShotDebrisEffect(int *key, int effect, NUVEC *pos, int instances)
{
    AddDebrisEffect(key, effect, pos->x, pos->y, pos->z);
    if (*key != -1) {
        debkeydata[*key].instances = instances;
        debkeydata[*key].delay = 0;
    }
}

/* Spawns a variable-shot debris burst at pos with zero initial velocity and Z/Y emission rotation. */
void AddVariableShotDebrisEffect(int effect, NUVEC *pos, int count, short rotz, short roty)
{
    NUMTX mtx;
    NUVEC vel;

    mtx = numtx_identity;
    NuMtxRotateZ(&mtx, rotz);
    NuMtxRotateY(&mtx, roty);
    vel.z = 0.0f;
    vel.y = 0.0f;
    vel.x = 0.0f;
    AddVariableShotDebrisEffectMtx3(effect, pos, &vel, count, &mtx, &numtx_identity);
}

/* Spawns a variable-shot debris burst at pos with zero initial velocity, Z/Y emission rotation, and explicit world orientation matrix. */
void AddVariableShotDebrisEffectMtx(int effect, NUVEC *pos, int count, short rotz, short roty, NUMTX *rotmtx)
{
    NUMTX mtx;
    NUVEC vel;

    mtx = numtx_identity;
    NuMtxRotateZ(&mtx, rotz);
    NuMtxRotateY(&mtx, roty);
    vel.z = 0.0f;
    vel.y = 0.0f;
    vel.x = 0.0f;
    AddVariableShotDebrisEffectMtx3(effect, pos, &vel, count, &mtx, rotmtx);
}

/* Spawns a variable-shot debris burst at pos with zero initial velocity and explicit emission and world orientation matrices. */
void AddVariableShotDebrisEffectMtx2(int effect, NUVEC *pos, int count, NUMTX *emitmtx, NUMTX *rotmtx)
{
    NUVEC vel;

    vel.x = vel.y = vel.z = 0.0f;
    AddVariableShotDebrisEffectMtx3(effect, pos, &vel, count, emitmtx, rotmtx);
}

/* Copies a world orientation matrix to a debris emitter and clears its translation component. */
void DebrisOrientationMtx(int key, NUMTX *mtx)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].rotmtx = *mtx;
    debkeydata[key].rotmtx._30 = 0.0f;
    debkeydata[key].rotmtx._31 = 0.0f;
    debkeydata[key].rotmtx._32 = 0.0f;
}

/* Sets a debris emitter's orientation matrix and world position from mtx, clearing the matrix translation. */
void DebrisPosOrientationMtx(int key, NUMTX *mtx)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].rotmtx = *mtx;
    debkeydata[key].x = mtx->_30;
    debkeydata[key].y = mtx->_31;
    debkeydata[key].z = mtx->_32;
    debkeydata[key].rotmtx._30 = 0.0f;
    debkeydata[key].rotmtx._31 = 0.0f;
    debkeydata[key].rotmtx._32 = 0.0f;
}

/* Sets the world position of a debris emitter. */
void DebrisEmiterPos(int key, float x, float y, float z)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].x = x;
    debkeydata[key].y = y;
    debkeydata[key].z = z;
}

/* Sets a debris emitter's bounce reflection plane angles, offset, and restitution (guess: parameter order between floats and shorts). */
void DebrisReflectionOrientation(int key, short rotz, short roty, float refoff, float refbounce)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].refoff = refoff;
    debkeydata[key].refbounce = refbounce;
    debkeydata[key].refroty = roty;
    debkeydata[key].refrotz = rotz;
}

/* Sets a debris emitter's trigger type, trigger ID, and trigger parameter (guess: parameter order of var relative to type/id). */
void DebrisSetTrigger(int key, int type, int id, float var)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].trigger_type = type;
    debkeydata[key].trigger_var = var;
    debkeydata[key].trigger_id = id;
}

/* Sets the render group ID of a debris emitter. */
void DebrisSetGroupID(int key, short group_id)
{
    if (key == -1) {
        return;
    }

    debkeydata[key].group_id = group_id;
}

/* Associates a debris emitter with the portal room containing its position in gscene, or clears its scene/room if gscene is NULL. */
void DebrisSetRoomID(int key, NUGSCENE *gscene)
{
    if (gscene != NULL) {
        debkeydata[key].room_id = NuPortalWhichRoom(gscene, (NUVEC *)&debkeydata[key].x);
        if (debkeydata[key].room_id == -1) {
            debkeydata[key].gscene = NULL;
        } else {
            debkeydata[key].gscene = gscene;
        }
    } else {
        debkeydata[key].gscene = NULL;
        debkeydata[key].room_id = -1;
    }
}

/* Sets the active debris render group filter. */
void DebrisSetRenderGroup(int group)
{
    debris_render_group = group;
}

/* Destroys the glass debris copy material and render-target texture and marks glass debris uninitialized. */
void DebrisGlassClose(void)
{
    if (debris_initialised == 0) {
        return;
    }

    if (debris_copy_mtl != NULL) {
        NuMtlDestroy(debris_copy_mtl);
        debris_copy_mtl = NULL;
    }

    if (debris_rt != 0) {
        NuTexDestroy(debris_rt);
        debris_rt = 0;
    }

    debris_initialised = 0;
}

/* Finds a debris effect index by name, preferring page 1. */
int LookupDebrisEffect(char *name)
{
    return LookupDebrisEffectPage(name, 1);
}

/* Registers the camera position vector pointer used for debris emitter distance cutoffs. */
void DebrisRegisterCutoffCameraVec(NUVEC *vec)
{
    CutoffCameraVec = vec;
}

/* Returns the distance from pos to the registered cutoff camera vector, or 0 if none is registered. */
float CameraEmitterDistance(NUVEC *pos)
{
    if (CutoffCameraVec == NULL) {
        return 0.0f;
    }

    return NuVecDist(pos, CutoffCameraVec, NULL);
}

/* Finds emitters of the given debris type (optionally requiring allocated chunks), skipping the first skip matches
 * and storing up to max_count position pointers and keys; returns matches found minus skip (guess: parameter names). */
int DebrisFindAllOfType(int type, NUVEC **positions, int *keys, int max_count, int skip, int only_allocated)
{
    int count = -skip;
    int i;

    for (i = 0; i < 512; i++) {
        if (debkeydata[i].type == type) {
            if (only_allocated == 0 || debkeydata[i].count != 0) {
                if (count >= 0 && count < max_count) {
                    if (positions != NULL) {
                        positions[count] = (NUVEC *)&debkeydata[i].x;
                    }
                    if (keys != NULL) {
                        keys[count] = i;
                    }
                }
                count++;
                if (count >= max_count) {
                    break;
                }
            }
        }
    }

    return count;
}
