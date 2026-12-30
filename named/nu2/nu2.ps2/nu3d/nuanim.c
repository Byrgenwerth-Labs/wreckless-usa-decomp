#include "nu3d.h"

#define ANIM_FILE "..\\nu2.ps2\\nu3d\\nuanim.c"
#define LOAD_ERROR "Could not read from <%s>, either file is not there or the buffer may be full"

static unsigned char BitCountTable[256];
static int isBitCountTable = 0;

/* Cache the number of set bits in each possible mask byte. */
static inline void initBitCounts(void)
{
    int value, bit;

    for (value = 0; value < 256; value++) {
        BitCountTable[value] = 0;
        for (bit = 0; bit < 8; bit++)
            if ((value >> bit) & 1)
                BitCountTable[value]++;
    }
    isBitCountTable = 1;
}

#define GET_CHANNEL(dest,s,t,i) { \
    if ((s)->set[i]) (dest) = NuAnimCurveCalcVal2((s)->set[i], t); \
    else (dest) = (s)->constants[i]; \
}
#define PACKED(s,types,t,i) NuAnimCurve2CalcVal(&(s)[i], t, (types)[i])
#define TO_ANGLES(dest,src) { \
    (dest).x = (src).x * NU_ANGLES_PER_RAD; \
    (dest).y = (src).y * NU_ANGLES_PER_RAD; \
    (dest).z = (src).z * NU_ANGLES_PER_RAD; \
}
#define LIMIT_ANGLE(angle,lo,hi) { \
    (angle) &= NU_ANGLE_MASK; \
    if ((angle) >= NU_HALF_TURN) (angle) -= NU_TURN; \
    if ((angle) > (hi)) (angle) = (hi); \
    else if ((angle) < (lo)) (angle) = (lo); \
}
#define JOINT_ANGLES(dest,src,adjust,flags) { \
    if ((flags) & ADD_ROTATION) { \
        (src).x += (adjust)->rx; \
        (src).y += (adjust)->ry; \
        (src).z += (adjust)->rz; \
        TO_ANGLES(dest,src); \
        if ((flags) & LIMIT_X) LIMIT_ANGLE((dest).x, (adjust)->min_rx, (adjust)->max_rx); \
        if ((flags) & LIMIT_Y) LIMIT_ANGLE((dest).y, (adjust)->min_ry, (adjust)->max_ry); \
        if ((flags) & LIMIT_Z) LIMIT_ANGLE((dest).z, (adjust)->min_rz, (adjust)->max_rz); \
    } else { \
        TO_ANGLES(dest,src); \
    } \
}

/* Change handedness on both sides of the transform. */
static inline void flipZ(NUMTX *m)
{
    m->_02 = -m->_02;
    m->_12 = -m->_12;
    m->_20 = -m->_20;
    m->_21 = -m->_21;
    m->_23 = -m->_23;
    m->_32 = -m->_32;
}

/* Read the four floats of a legacy key. */
static inline int readKey(NUFILE file, NUANIMKEY *key)
{
    key->time = NuFileReadFloat(file);
    key->dtime = NuFileReadFloat(file);
    key->c = NuFileReadFloat(file);
    key->d = NuFileReadFloat(file);
    return 1;
}

/* Store each chunk as consecutive key, curve and node arrays. */
void NuAnimDataWrite(NUFILE file, NUANIMDATA *anim)
{
    int i, j, k, size, keys, curves;
    NUANIMDATACHUNK *chunk;
    NUANIMCURVESET *set;
    NUANIMCURVE *curve;

    if (anim->node_name) {
        size = strlen(anim->node_name) + 1;
        NuFileWriteInt(file, size);
        NuFileWrite(file, anim->node_name, size);
    } else {
        NuFileWriteInt(file, 0);
    }
    NuFileWriteFloat(file, anim->time);
    NuFileWriteInt(file, anim->nchunks);
    for (i = 0; i < anim->nchunks; i++) {
        chunk = anim->chunks[i];
        keys = 0;
        curves = 0;
        NuFileWriteInt(file, chunk->numnodes);
        for (j = 0; j < chunk->numnodes; j++) {
            set = chunk->animcurvesets[j];
            if (set) {
                for (k = 0; k < NUANIM_NUMMTXOPERATIONS; k++) {
                    if (set->set[k]) {
                        keys += set->set[k]->numkeys;
                        curves++;
                    }
                }
            }
        }
        NuFileWriteInt(file, keys);
        for (j = 0; j < chunk->numnodes; j++) {
            if (chunk->animcurvesets[j]) {
                for (k = 0; k < NUANIM_NUMMTXOPERATIONS; k++) {
                    curve = chunk->animcurvesets[j]->set[k];
                    if (curve)
                        NuFileWrite(file, curve->animkeys, curve->numkeys * sizeof(NUANIMKEY));
                }
            }
        }
        NuFileWriteInt(file, curves);
        for (j = 0; j < chunk->numnodes; j++) {
            for (k = 0; k < NUANIM_NUMMTXOPERATIONS; k++) {
                if (chunk->animcurvesets[j]) {
                    curve = chunk->animcurvesets[j]->set[k];
                    if (curve)
                        NuFileWrite(file, curve, sizeof(NUANIMCURVE));
                }
            }
        }
        for (j = 0; j < chunk->numnodes; j++) {
            if (chunk->animcurvesets[j]) {
                NuFileWriteChar(file, 1);
                NuFileWriteInt(file, chunk->animcurvesets[j]->flags);
                for (k = 0; k < NUANIM_NUMMTXOPERATIONS; k++)
                    NuFileWriteFloat(file, chunk->animcurvesets[j]->constants[k]);
            } else {
                NuFileWriteChar(file, 0);
            }
        }
    }
}

/* Read pooled curves and reconnect channels marked with the largest float. */
NUANIMDATA *NuAnimDataRead(NUFILE file)
{
    NUANIMDATA *anim;
    NUANIMDATACHUNK *chunk;
    NUANIMKEY *key;
    NUANIMCURVE *curve;
    char *name;
    int size, i, j, k, nodes, count;
    float time;

    if (!isBitCountTable)
        initBitCounts();
    size = NuFileReadInt(file);
    if (size) {
        name = NuMemAllocFn(size, ANIM_FILE, 409);
        NuFileRead(file, name, size);
    } else {
        name = NULL;
    }
    time = NuFileReadFloat(file);
    anim = NuAnimDataCreate(NuFileReadInt(file));
    anim->time = time;
    anim->node_name = name;
    for (i = 0; i < anim->nchunks; i++) {
        nodes = NuFileReadInt(file);
        chunk = NuAnimDataChunkCreate(nodes);
        chunk->numnodes = nodes;
        anim->chunks[i] = chunk;
        count = NuFileReadInt(file);
        if (count) {
            size = count * sizeof(NUANIMKEY);
            chunk->keys = NuMemAllocFn(size, ANIM_FILE, 435);
            NuFileRead(file, chunk->keys, size);
        } else {
            chunk->keys = NULL;
        }
        key = chunk->keys;
        count = NuFileReadInt(file);
        if (count) {
            size = count * sizeof(NUANIMCURVE);
            chunk->curves = NuMemAllocFn(size, ANIM_FILE, 448);
            NuFileRead(file, chunk->curves, size);
        } else {
            chunk->curves = NULL;
        }
        curve = chunk->curves;
        for (j = 0; j < nodes; j++) {
            count = NuFileReadChar(file);
            if (count) {
                chunk->animcurvesets[j] = NuAnimCurveSetCreate(count);
                chunk->animcurvesets[j]->flags = NuFileReadInt(file);
                for (k = 0; k < chunk->animcurvesets[j]->ncurves; k++)
                    chunk->animcurvesets[j]->constants[k] = NuFileReadFloat(file);
            }
        }
        curve = chunk->curves;
        for (j = 0; j < chunk->numnodes; j++) {
            if (chunk->animcurvesets[j]) {
                for (k = 0; k < chunk->animcurvesets[j]->ncurves; k++) {
                    if (chunk->animcurvesets[j]->constants[k] == ANIM_CURVE_MARKER) {
                        chunk->num_valid_animcurvesets++;
                        curve->animkeys = key;
                        chunk->animcurvesets[j]->set[k] = curve;
                        key += curve->numkeys;
                        curve++;
                    }
                }
            }
        }
    }
    return anim;
}

/* Dispose of the chunks and the optional node name. */
void NuAnimDataDestroy(NUANIMDATA *anim)
{
    int i;

    for (i = 0; i < anim->nchunks; i++)
        NuAnimDataChunkDestroy(anim->chunks[i]);
    if (anim->node_name)
        NuMemFreeFn(anim->node_name, ANIM_FILE, 691);
    NuMemFreeFn(anim, ANIM_FILE, 693);
}

/* Free each node, accounting for pooled curves and keys. */
void NuAnimDataChunkDestroy(NUANIMDATACHUNK *chunk)
{
    int separate = chunk->curves == NULL;
    int i;

    for (i = 0; i < chunk->numnodes; i++)
        if (chunk->animcurvesets[i])
            NuAnimCurveSetDestroy(chunk->animcurvesets[i], separate);
    if (chunk->keys)
        NuMemFreeFn(chunk->keys, ANIM_FILE, 720);
    if (chunk->curves)
        NuMemFreeFn(chunk->curves, ANIM_FILE, 722);
    if (chunk->animcurvesets)
        NuMemFreeFn(chunk->animcurvesets, ANIM_FILE, 725);
    NuMemFreeFn(chunk, ANIM_FILE, 727);
}

/* Load a legacy animation through a memory file. */
NUANIMDATA *NuAnimDataLoad(char *name)
{
    NUANIMDATA *anim = NULL;
    void *buffer;
    NUFILE file;
    int size;

    NuErrorProlog(ANIM_FILE, 738)("Obsolete - do not use!!!");
    if (!isBitCountTable)
        initBitCounts();
    buffer = NuStreamGetOutputBuffer(0);
    size = NuFileLoadBuffer(name, buffer, NU_FILE_MAX);
    if (size > 0) {
        file = NuMemFileOpen(buffer, size, NUFILE_READ);
        if (file) {
            anim = NuAnimDataRead(file);
            NuFileClose(file);
        } else {
            NuDebugMsgProlog(ANIM_FILE, 760)("NuAnimLoad : Failed to open animation file %s!", name);
        }
    }
    return anim;
}

/* Rebase all pointers reachable through a legacy animation's node table. */
NUANIMDATA *NuAnimDataFixPtrs(NUANIMDATA *anim, int offset)
{
    int i, j, k;
    NUANIMDATACHUNK *chunk;
    NUANIMCURVESET *set;
    NUANIMCURVE *curve;

    if (!isBitCountTable)
        initBitCounts();
    anim = REBASE(anim, offset);
    anim->node_name = REBASE(anim->node_name, offset);
    anim->chunks = REBASE(anim->chunks, offset);
    if (anim->chunks) {
        for (i = 0; i < anim->nchunks; i++) {
            anim->chunks[i] = REBASE(anim->chunks[i], offset);
            chunk = anim->chunks[i];
            if (!chunk)
                continue;
            chunk->animcurvesets = REBASE(chunk->animcurvesets, offset);
            if (!chunk->animcurvesets)
                continue;
            for (j = 0; j < chunk->numnodes; j++) {
                chunk->animcurvesets[j] = REBASE(chunk->animcurvesets[j], offset);
                set = chunk->animcurvesets[j];
                if (!set)
                    continue;
                set->constants = REBASE(set->constants, offset);
                set->set = REBASE(set->set, offset);
                if (set->set) {
                    for (k = 0; k < set->ncurves; k++) {
                        set->set[k] = REBASE(set->set[k], offset);
                        curve = set->set[k];
                        if (curve)
                            curve->animkeys = REBASE(curve->animkeys, offset);
                    }
                }
            }
        }
    }
    return anim;
}

/* Rebase the packed animation and each nonconstant channel. */
NUANIMDATA2 *NuAnimData2FixPtrs(NUANIMDATA2 *anim, int offset)
{
    int i, count;

    if (!isBitCountTable)
        initBitCounts();
    anim = REBASE(anim, offset);
    if (anim) {
        count = anim->nnodes * anim->ncurves;
        anim->curves = REBASE(anim->curves, offset);
        anim->curveflags = REBASE(anim->curveflags, offset);
        anim->curvesetflags = REBASE(anim->curvesetflags, offset);
        for (i = 0; i < count; i++) {
            if (anim->curveflags[i]) {
                NUANIMCURVE2 *curve = &anim->curves[i];
                curve->data.curvedata = REBASE(curve->data.curvedata, offset);
                curve->data.curvedata->mask = REBASE(curve->data.curvedata->mask, offset);
                curve->data.curvedata->key_ixs = REBASE(curve->data.curvedata->key_ixs, offset);
                curve->data.curvedata->key_array = REBASE(curve->data.curvedata->key_array, offset);
            }
        }
    }
    return anim;
}

/* Write one key in file order. */
void NuAnimKeyWrite(NUFILE file, NUANIMKEY *key)
{
    if (key) {
        NuFileWriteFloat(file, key->time);
        NuFileWriteFloat(file, key->dtime);
        NuFileWriteFloat(file, key->c);
        NuFileWriteFloat(file, key->d);
    }
}

/* Write a presence flag followed by the curve and its keys. */
void NuAnimCurveWrite(NUFILE file, NUANIMCURVE *curve)
{
    int i;

    if (curve) {
        NuFileWriteInt(file, 1);
        NuFileWriteInt(file, curve->numkeys);
        NuFileWriteInt(file, curve->mask);
        for (i = 0; i < curve->numkeys; i++)
            NuAnimKeyWrite(file, &curve->animkeys[i]);
        NuFileWriteInt(file, curve->flags);
    } else {
        NuFileWriteInt(file, 0);
    }
}

/* Free a separately allocated curve. */
void NuAnimCurveDestroy(NUANIMCURVE *curve)
{
    if (curve->animkeys)
        NuMemFreeFn(curve->animkeys, ANIM_FILE, 1129);
    NuMemFreeFn(curve, ANIM_FILE, 1130);
}

/* Count the keys up to the sample, then step or interpolate between keys. */
float NuAnimCurveCalcVal2(NUANIMCURVE *curve, NUANIMTIME *time)
{
    unsigned char *mask = (unsigned char *)&curve->mask;
    int count = 0;
    NUANIMKEY *left, *right;
    float result, t, span, a, b, delta;

    switch (time->time_byte) {
    case 0:
        count = BitCountTable[mask[0] & time->time_mask];
        break;
    case 1:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1] & time->time_mask];
        break;
    case 2:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1]];
        count += BitCountTable[mask[2] & time->time_mask];
        break;
    case 3:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1]];
        count += BitCountTable[mask[2]];
        count += BitCountTable[mask[3] & time->time_mask];
        break;
    }
    right = &curve->animkeys[count];
    left = right - 1;
    if (curve->flags & ANIM_STEP) {
        result = left->d;
    } else {
        span = right->time - left->time;
        t = (time->time - left->time) * left->dtime;
        a = left->c * span;
        b = right->c * span;
        delta = left->d - right->d;
        result = t * (2.0f * delta + a + b) + (-3.0f * delta) - 2.0f * a - b;
        result = t * (t * result + a) + left->d;
    }
    return result;
}

/* Evaluate a constant, boolean, integer or cubic channel in a packed animation. */
float NuAnimCurve2CalcVal(NUANIMCURVE2 *curve, NUANIMTIME *time, NUANIMKEYTYPES type)
{
    NUANIMCURVEDATA *data;
    unsigned char *mask;
    int count = 0, base;

    if (type == NUANIMKEYTYPE_NONE)
        return curve->data.constant;
    data = curve->data.curvedata;
    mask = (unsigned char *)&data->mask[time->chunk];
    if (type == NUANIMKEYTYPE_BOOLEAN)
        return *(unsigned int *)mask & (1U << ((int)NuFloor(time->time_offset) - 1));
    switch (time->time_byte) {
    case 0:
        count = BitCountTable[mask[0] & time->time_mask];
        break;
    case 1:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1] & time->time_mask];
        break;
    case 2:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1]];
        count += BitCountTable[mask[2] & time->time_mask];
        break;
    case 3:
        count = BitCountTable[mask[0]];
        count += BitCountTable[mask[1]];
        count += BitCountTable[mask[2]];
        count += BitCountTable[mask[3] & time->time_mask];
        break;
    }
    base = data->key_ixs[time->chunk];
    switch (type) {
    case NUANIMKEYTYPE_NONE:
        NuErrorProlog(ANIM_FILE, 1247)("NuAnimCurve2CalcVal: should have already evaluated NUANIMKEYTYPE_NONE");
        break;
    case NUANIMKEYTYPE_BIG: {
        NUANIMKEYBIG *left = (NUANIMKEYBIG *)data->key_array + (base + count - 1);
        NUANIMKEYBIG *right = left + 1;
        float t, span, delta, a, b;
        t = (time->time - left->time) * left->dtime;
        span = right->time - left->time;
        a = left->grad * span;
        b = right->grad * span;
        delta = left->val - right->val;
        return t * (t * (t * (2.0f * delta + a + b) + (-3.0f * delta) - 2.0f * a - b) + a) + left->val;
    }
    case NUANIMKEYTYPE_SMALL: {
        NuSmallKeyArray *packed = data->key_array;
        NUANIMKEYSMALL *left = &packed->keys[base + count - 1];
        NUANIMKEYSMALL *right = left + 1;
        float gradient = packed->gradient;
        float value = packed->value;
        float t0 = left->time;
        float span = right->time - t0;
        float start = left->val * value;
        float t = (time->time - 1.0f - t0) * (1.0f / span);
        float a = left->grad * gradient * span;
        float val1 = right->val * value;
        float delta = start - val1;
        float b = right->grad * gradient * span;

        return t * (t * (t * (2.0f * delta + a + b) - 3.0f * delta - 2.0f * a - b) + a) + start;
    }
    case NUANIMKEYTYPE_INTEGER:
        return ((NUANIMKEYINTEGER *)data->key_array)[base + count - 1].val;
    case NUANIMKEYTYPE_BOOLEAN:
        NuErrorProlog(ANIM_FILE, 1322)("NuAnimCurve2CalcVal: should have already evaluated NUANIMKEYTYPE_BOOLEAN");
        break;
    }
    return 0.0f;
}

/* Write the nine transform channels of a curve set. */
void NuAnimCurveSetWrite(NUFILE file, NUANIMCURVESET *set)
{
    int i;

    if (set) {
        NuFileWriteInt(file, 1);
        NuFileWriteInt(file, set->flags);
        for (i = 0; i < NUANIM_NUMMTXOPERATIONS; i++)
            NuFileWriteFloat(file, set->constants[i]);
        for (i = 0; i < NUANIM_NUMMTXOPERATIONS; i++)
            NuAnimCurveWrite(file, set->set[i]);
    } else {
        NuFileWriteInt(file, 0);
    }
}

/* Release the set, optionally freeing the individual curves. */
void NuAnimCurveSetDestroy(NUANIMCURVESET *set, int free_curves)
{
    int i;

    if (set) {
        if (set->set) {
            if (free_curves) {
                for (i = 0; i < set->ncurves; i++)
                    if (set->set[i])
                        NuAnimCurveDestroy(set->set[i]);
            }
            NuMemFreeFn(set->set, ANIM_FILE, 1420);
        }
        if (set->constants)
            NuMemFreeFn(set->constants, ANIM_FILE, 1424);
        NuMemFreeFn(set, ANIM_FILE, 1426);
    }
}

/* Blend two poses with angle wrapping and joint limits. */
void NuAnimCurveSetApplyBlendToJoint2(NUANIMCURVESET *set, NUANIMTIME *time,
        NUANIMCURVESET *set2, NUANIMTIME *time2, float blend,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust)
{
    NUVEC offset;
    NUIVEC angles;
    NUVEC rotation;
    float rotA[3], rotB[3], scaleA[3], scaleB[3];
    NUVEC pos, inverse;
    float *position;
    int i;
    float weight = 1.0f - blend;
    char extra = adjust ? adjust->flags : 0;

    if ((set->flags & CURVE_ROTATE) || (set2->flags & CURVE_ROTATE) || (extra & ADD_ROTATION)) {
        for (i = NUANIM_X_ROTATION; i <= NUANIM_Z_ROTATION; i++) {
            GET_CHANNEL(rotA[i - NUANIM_X_ROTATION], set, time, i);
            GET_CHANNEL(rotB[i - NUANIM_X_ROTATION], set2, time2, i);
        }
        rotA[0] -= rotA[0] - rotB[0] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[0] -= rotB[0] - rotA[0] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotA[1] -= rotA[1] - rotB[1] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[1] -= rotB[1] - rotA[1] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotA[2] -= rotA[2] - rotB[2] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[2] -= rotB[2] - rotA[2] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotation.x = rotA[0] * weight + rotB[0] * blend;
        rotation.y = rotA[1] * weight + rotB[1] * blend;
        rotation.z = rotA[2] * weight + rotB[2] * blend;
        JOINT_ANGLES(angles, rotation, adjust, extra);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if ((set->flags & CURVE_ORIENT) || (set2->flags & CURVE_ORIENT))
        NuMtxMulRVU0(m, m, &joint->orient);
    if ((set->flags & CURVE_SCALE) || (set2->flags & CURVE_SCALE) || (extra & ADD_SCALE)) {
        for (i = NUANIM_X_SCALE; i <= NUANIM_Z_SCALE; i++) {
            GET_CHANNEL(scaleA[i - NUANIM_X_SCALE], set, time, i);
            GET_CHANNEL(scaleB[i - NUANIM_X_SCALE], set2, time2, i);
        }
        scale->x = scaleA[0] * blend + scaleB[0] * weight;
        scale->y = scaleA[1] * blend + scaleB[1] * weight;
        scale->z = scaleA[2] * blend + scaleB[2] * weight;
        if (extra & ADD_SCALE) {
            scale->x += adjust->sx;
            scale->y += adjust->sy;
            scale->z += adjust->sz;
        }
        NuMtxPreScaleVU0(m, scale);
        scale->x *= parent->x;
        scale->y *= parent->y;
        scale->z *= parent->z;
    } else {
        *scale = *parent;
    }
    if ((set->flags | set2->flags) & CURVE_COMPENSATE) {
        inverse.x = 1.0f / parent->x;
        inverse.y = 1.0f / parent->y;
        inverse.z = 1.0f / parent->z;
        NuMtxScaleVU0(m, &inverse);
        scale->x *= inverse.x;
        scale->y *= inverse.y;
        scale->z *= inverse.z;
    }
    position = &pos.x;
    for (i = 0; i < 3; i++) {
        if (set->set[i])
            position[i] = weight * NuAnimCurveCalcVal2(set->set[i], time);
        else
            position[i] = weight * set->constants[i];
        if (set2->set[i])
            position[i] += blend * NuAnimCurveCalcVal2(set2->set[i], time2);
        else
            position[i] += blend * set2->constants[i];
    }
    if (extra & ADD_POSITION) {
        pos.x += adjust->tx;
        pos.y += adjust->ty;
        pos.z += adjust->tz;
    }
    NuMtxTranslate(m, &pos);
    if (joint->flags & JOINT_LOCATOR) {
        NuMtxPreTranslate(m, &joint->locator_offset);
        offset.x = -joint->locator_offset.x;
        offset.y = -joint->locator_offset.y;
        offset.z = -joint->locator_offset.z;
        NuMtxTranslate(m, &offset);
    }
    m->_02 = -m->_02;
    m->_12 = -m->_12;
    m->_20 = -m->_20;
    m->_21 = -m->_21;
    m->_23 = -m->_23;
    m->_32 = -m->_32;
}

/* Blend two poses with angle wrapping and joint limits. */
void NuAnimCurve2SetApplyBlendToJoint2(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time,
        NUANIMCURVE2 *curves2, char *types2, char flags2, NUANIMTIME *time2, float blend,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust)
{
    NUVEC offset;
    NUIVEC angles;
    NUVEC rotation;
    float rotA[3], rotB[3], scaleA[3], scaleB[3];
    NUVEC pos, inverse;
    float *position;
    int i;
    float weight = 1.0f - blend;
    char extra;

    if (adjust)
        extra = adjust->flags;
    else
        extra = 0;
    if ((flags & CURVE_ROTATE) || (flags2 & CURVE_ROTATE) || (extra & ADD_ROTATION)) {
        for (i = NUANIM_X_ROTATION; i <= NUANIM_Z_ROTATION; i++) {
            rotA[i - NUANIM_X_ROTATION] = PACKED(curves, types, time, i);
            rotB[i - NUANIM_X_ROTATION] = PACKED(curves2, types2, time2, i);
        }
        rotA[0] -= rotA[0] - rotB[0] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[0] -= rotB[0] - rotA[0] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotA[1] -= rotA[1] - rotB[1] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[1] -= rotB[1] - rotA[1] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotA[2] -= rotA[2] - rotB[2] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotB[2] -= rotB[2] - rotA[2] > NU_PI ? 2.0f * NU_PI : 0.0f;
        rotation.x = rotA[0] * weight + rotB[0] * blend;
        rotation.y = rotA[1] * weight + rotB[1] * blend;
        rotation.z = rotA[2] * weight + rotB[2] * blend;
        JOINT_ANGLES(angles, rotation, adjust, extra);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if ((flags & CURVE_ORIENT) || (flags2 & CURVE_ORIENT))
        NuMtxMulRVU0(m, m, &joint->orient);
    if ((flags & CURVE_SCALE) || (flags2 & CURVE_SCALE) || (extra & ADD_SCALE)) {
        for (i = NUANIM_X_SCALE; i <= NUANIM_Z_SCALE; i++) {
            scaleA[i - NUANIM_X_SCALE] = PACKED(curves, types, time, i);
            scaleB[i - NUANIM_X_SCALE] = PACKED(curves2, types2, time2, i);
        }
        scale->x = scaleA[0] * weight + scaleB[0] * blend;
        scale->y = scaleA[1] * weight + scaleB[1] * blend;
        scale->z = scaleA[2] * weight + scaleB[2] * blend;
        if (extra & ADD_SCALE) {
            scale->x += adjust->sx;
            scale->y += adjust->sy;
            scale->z += adjust->sz;
        }
        NuMtxPreScaleVU0(m, scale);
        scale->x *= parent->x;
        scale->y *= parent->y;
        scale->z *= parent->z;
    } else {
        *scale = *parent;
    }
    if ((flags | flags2) & CURVE_COMPENSATE) {
        inverse.x = 1.0f / parent->x;
        inverse.y = 1.0f / parent->y;
        inverse.z = 1.0f / parent->z;
        NuMtxScaleVU0(m, &inverse);
        scale->x *= inverse.x;
        scale->y *= inverse.y;
        scale->z *= inverse.z;
    }
    position = &pos.x;
    for (i = 0; i < 3; i++) {
        position[i] = weight * PACKED(curves, types, time, i);
        position[i] += blend * PACKED(curves2, types2, time2, i);
    }
    if (extra & ADD_POSITION) {
        pos.x += adjust->tx;
        pos.y += adjust->ty;
        pos.z += adjust->tz;
    }
    NuMtxTranslate(m, &pos);
    if (joint->flags & JOINT_LOCATOR) {
        NuMtxPreTranslate(m, &joint->locator_offset);
        offset.x = -joint->locator_offset.x;
        offset.y = -joint->locator_offset.y;
        offset.z = -joint->locator_offset.z;
        NuMtxTranslate(m, &offset);
    }
    flipZ(m);
}

/* Build a joint transform and propagate the accumulated scale. */
void NuAnimCurveSetApplyToJoint2(NUANIMCURVESET *set, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust)
{
    NUVEC pos, rotation, offset;
    NUIVEC angles;
    NUVEC inverse;
    char extra;

    if (adjust)
        extra = adjust->flags;
    else
        extra = 0;
    if ((set->flags & CURVE_ROTATE) || (extra & ADD_ROTATION)) {
        if (set->flags & CURVE_ROTATE) {
            GET_CHANNEL(rotation.x, set, time, NUANIM_X_ROTATION);
            GET_CHANNEL(rotation.y, set, time, NUANIM_Y_ROTATION);
            GET_CHANNEL(rotation.z, set, time, NUANIM_Z_ROTATION);
        } else {
            rotation.x = rotation.y = rotation.z = 0.0f;
        }
        JOINT_ANGLES(angles, rotation, adjust, extra);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if ((set->flags & CURVE_ORIENT))
        NuMtxMulRVU0(m, m, &joint->orient);
    if ((set->flags & CURVE_SCALE) || (extra & ADD_SCALE)) {
        if (set->flags & CURVE_SCALE) {
            GET_CHANNEL(scale->x, set, time, NUANIM_X_SCALE);
            GET_CHANNEL(scale->y, set, time, NUANIM_Y_SCALE);
            GET_CHANNEL(scale->z, set, time, NUANIM_Z_SCALE);
        } else {
            scale->x = scale->y = scale->z = 0.0f;
        }
        if (extra & ADD_SCALE) {
            scale->x += adjust->sx;
            scale->y += adjust->sy;
            scale->z += adjust->sz;
        }
        NuMtxPreScaleVU0(m, scale);
        scale->x *= parent->x;
        scale->y *= parent->y;
        scale->z *= parent->z;
    } else {
        *scale = *parent;
    }
    if (set->flags & CURVE_COMPENSATE) {
        inverse.x = 1.0f / parent->x;
        inverse.y = 1.0f / parent->y;
        inverse.z = 1.0f / parent->z;
        NuMtxScaleVU0(m, &inverse);
        scale->x *= inverse.x;
        scale->y *= inverse.y;
        scale->z *= inverse.z;
    }
    GET_CHANNEL(pos.x, set, time, NUANIM_X_TRANSLATION);
    GET_CHANNEL(pos.y, set, time, NUANIM_Y_TRANSLATION);
    GET_CHANNEL(pos.z, set, time, NUANIM_Z_TRANSLATION);
    if (extra & ADD_POSITION) {
        pos.x += adjust->tx;
        pos.y += adjust->ty;
        pos.z += adjust->tz;
    }
    NuMtxTranslate(m, &pos);
    if (joint->flags & JOINT_LOCATOR) {
        NuMtxPreTranslate(m, &joint->locator_offset);
        offset.x = -joint->locator_offset.x;
        offset.y = -joint->locator_offset.y;
        offset.z = -joint->locator_offset.z;
        NuMtxTranslate(m, &offset);
    }
    flipZ(m);
}

/* Build a joint transform and propagate the accumulated scale. */
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust)
{
    NUVEC pos, rotation, offset;
    NUIVEC angles;
    NUVEC inverse;
    char extra;

    if (adjust)
        extra = adjust->flags;
    else
        extra = 0;
    if ((flags & CURVE_ROTATE) || (extra & ADD_ROTATION)) {
        if (flags & CURVE_ROTATE) {
            rotation.x = PACKED(curves, types, time, NUANIM_X_ROTATION);
            rotation.y = PACKED(curves, types, time, NUANIM_Y_ROTATION);
            rotation.z = PACKED(curves, types, time, NUANIM_Z_ROTATION);
        } else {
            rotation.x = rotation.y = rotation.z = 0.0f;
        }
        JOINT_ANGLES(angles, rotation, adjust, extra);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if ((flags & CURVE_ORIENT))
        NuMtxMulRVU0(m, m, &joint->orient);
    if ((flags & CURVE_SCALE) || (extra & ADD_SCALE)) {
        if (flags & CURVE_SCALE) {
            scale->x = PACKED(curves, types, time, NUANIM_X_SCALE);
            scale->y = PACKED(curves, types, time, NUANIM_Y_SCALE);
            scale->z = PACKED(curves, types, time, NUANIM_Z_SCALE);
        } else {
            scale->x = scale->y = scale->z = 0.0f;
        }
        if (extra & ADD_SCALE) {
            scale->x += adjust->sx;
            scale->y += adjust->sy;
            scale->z += adjust->sz;
        }
        NuMtxPreScaleVU0(m, scale);
        scale->x *= parent->x;
        scale->y *= parent->y;
        scale->z *= parent->z;
    } else {
        *scale = *parent;
    }
    if (flags & CURVE_COMPENSATE) {
        inverse.x = 1.0f / parent->x;
        inverse.y = 1.0f / parent->y;
        inverse.z = 1.0f / parent->z;
        NuMtxScaleVU0(m, &inverse);
        scale->x *= inverse.x;
        scale->y *= inverse.y;
        scale->z *= inverse.z;
    }
    pos.x = PACKED(curves, types, time, NUANIM_X_TRANSLATION);
    pos.y = PACKED(curves, types, time, NUANIM_Y_TRANSLATION);
    pos.z = PACKED(curves, types, time, NUANIM_Z_TRANSLATION);
    if (extra & ADD_POSITION) {
        pos.x += adjust->tx;
        pos.y += adjust->ty;
        pos.z += adjust->tz;
    }
    NuMtxTranslate(m, &pos);
    if (joint->flags & JOINT_LOCATOR) {
        NuMtxPreTranslate(m, &joint->locator_offset);
        offset.x = -joint->locator_offset.x;
        offset.y = -joint->locator_offset.y;
        offset.z = -joint->locator_offset.z;
        NuMtxTranslate(m, &offset);
    }
    flipZ(m);
}

/* Apply joint rotation with constant translation and inherited scale. */
void NuAnimCurveSetApplyToJointBasic(NUANIMCURVESET *set, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust)
{
    NUVEC rotation;
    NUIVEC angles;
    char extra;

    if (adjust)
        extra = adjust->flags;
    else
        extra = 0;
    GET_CHANNEL(rotation.x, set, time, NUANIM_X_ROTATION);
    GET_CHANNEL(rotation.y, set, time, NUANIM_Y_ROTATION);
    GET_CHANNEL(rotation.z, set, time, NUANIM_Z_ROTATION);
    JOINT_ANGLES(angles, rotation, adjust, extra);
    NuMtxSetRotateXYZVU0(m, &angles);
    if (set->flags & CURVE_ORIENT)
        NuMtxMulRVU0(m, m, &joint->orient);
    m->_30 = set->constants[NUANIM_X_TRANSLATION];
    m->_31 = set->constants[NUANIM_Y_TRANSLATION];
    m->_32 = set->constants[NUANIM_Z_TRANSLATION];
    if (extra & ADD_POSITION) {
        m->_30 += adjust->tx;
        m->_31 += adjust->ty;
        m->_32 += adjust->tz;
    }
    *scale = *parent;
    flipZ(m);
}

/* Build a transform from the rotation, scale and translation channels. */
void NuAnimCurveSetApplyToMatrix(NUANIMCURVESET *set, NUANIMTIME *time, NUMTX *m)
{
    NUVEC pos, rotation;
    NUIVEC angles;
    NUVEC scale;

    if (set->flags & CURVE_ROTATE) {
        GET_CHANNEL(rotation.x, set, time, NUANIM_X_ROTATION);
        GET_CHANNEL(rotation.y, set, time, NUANIM_Y_ROTATION);
        GET_CHANNEL(rotation.z, set, time, NUANIM_Z_ROTATION);
        TO_ANGLES(angles, rotation);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if (set->flags & CURVE_SCALE) {
        GET_CHANNEL(scale.x, set, time, NUANIM_X_SCALE);
        GET_CHANNEL(scale.y, set, time, NUANIM_Y_SCALE);
        GET_CHANNEL(scale.z, set, time, NUANIM_Z_SCALE);
        NuMtxPreScaleVU0(m, &scale);
    }
    GET_CHANNEL(pos.x, set, time, NUANIM_X_TRANSLATION);
    GET_CHANNEL(pos.y, set, time, NUANIM_Y_TRANSLATION);
    GET_CHANNEL(pos.z, set, time, NUANIM_Z_TRANSLATION);
    NuMtxTranslate(m, &pos);
    flipZ(m);
}

/* Build a transform from the rotation, scale and translation channels. */
void NuAnimCurve2SetApplyToMatrix(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time, NUMTX *m)
{
    NUVEC pos, rotation;
    NUIVEC angles;
    NUVEC scale;

    if (flags & CURVE_ROTATE) {
        rotation.x = PACKED(curves, types, time, NUANIM_X_ROTATION);
        rotation.y = PACKED(curves, types, time, NUANIM_Y_ROTATION);
        rotation.z = PACKED(curves, types, time, NUANIM_Z_ROTATION);
        TO_ANGLES(angles, rotation);
        NuMtxSetRotateXYZVU0(m, &angles);
    } else {
        NuMtxSetIdentity(m);
    }
    if (flags & CURVE_SCALE) {
        scale.x = PACKED(curves, types, time, NUANIM_X_SCALE);
        scale.y = PACKED(curves, types, time, NUANIM_Y_SCALE);
        scale.z = PACKED(curves, types, time, NUANIM_Z_SCALE);
        NuMtxPreScaleVU0(m, &scale);
    }
    pos.x = PACKED(curves, types, time, NUANIM_X_TRANSLATION);
    pos.y = PACKED(curves, types, time, NUANIM_Y_TRANSLATION);
    pos.z = PACKED(curves, types, time, NUANIM_Z_TRANSLATION);
    NuMtxTranslate(m, &pos);
    flipZ(m);
}

/* Read an aligned version-one animation and adjust its stored pointers. */
NUANIMDATA *NuAnimDataLoadBuff(char *name, VARIPTR *buffer, VARIPTR *end)
{
    NUANIMDATAHDR *header;
    int size;

    ALIGN_BUFFER(buffer);
    size = NuFileLoadBuffer(name, buffer->voidptr, end->intaddr - buffer->intaddr);
    if (!size)
        NuErrorProlog(ANIM_FILE, 774)(LOAD_ERROR, name);
    header = buffer->voidptr;
    buffer->u8 += size;
    if (header->version != ANIM_V1)
        NuErrorProlog(ANIM_FILE, 780)("NuAnimDataLoadBuff: Is in new format, expecting old format.", name);
    header->address_offset = (int)header - header->address_offset;
    header->animdata = NuAnimDataFixPtrs(header->animdata, header->address_offset);
    return header->animdata;
}

/* Clamp the sample time and locate its chunk and partial mask byte. */
void NuAnimDataCalcTime(NUANIMDATA *anim, float time, NUANIMTIME *sample)
{
    int frame, byte;

    if (time >= anim->time) {
        if (anim->time == 1.0f) {
            sample->time = 1.0f;
            sample->chunk = 0;
            sample->time_byte = 0;
            sample->time_mask = 1;
            return;
        }
        sample->time = anim->time - END_FRAME_EPSILON;
    } else if (time < 1.0f) {
        sample->time = 1.0f;
    } else {
        sample->time = time;
    }
    sample->chunk = ((int)sample->time - 1) >> CHUNK_SHIFT;
    if (sample->chunk >= anim->nchunks)
        sample->chunk = anim->nchunks - 1;
    sample->time_offset = sample->time - (sample->chunk << CHUNK_SHIFT);
    frame = (int)NuFloor(sample->time_offset) - 1;
    sample->chunk_frame = frame;
    byte = frame / 8;
    sample->time_byte = (unsigned char)byte;
    sample->time_mask = (unsigned char)((1 << (frame - byte * 8 + 1)) - 1);
}

/* Initialise the mask lookup table explicitly. */
void buildBitCountTable(void)
{
    initBitCounts();
}

/* Allocate the animation and its trailing array of chunk pointers together. */
NUANIMDATA *NuAnimDataCreate(int nchunks)
{
    NUANIMDATA *anim;
    int size = sizeof(*anim) + nchunks * sizeof(*anim->chunks);

    anim = NuMemAllocFn(size, ANIM_FILE, 671);
    memset(anim, 0, size);
    anim->nchunks = nchunks;
    anim->chunks = (NUANIMDATACHUNK **)(anim + 1);
    return anim;
}

/* Allocate parallel curve and constant arrays for a node. */
NUANIMCURVESET *NuAnimCurveSetCreate(int ncurves)
{
    NUANIMCURVESET *set = NULL;

    if (ncurves) {
        set = NuMemAllocFn(sizeof(*set), ANIM_FILE, 1385);
        memset(set, 0, sizeof(*set));
        set->ncurves = ncurves;
        set->set = NuMemAllocFn(ncurves * sizeof(*set->set), ANIM_FILE, 1392);
        memset(set->set, 0, ncurves * sizeof(*set->set));
        set->constants = NuMemAllocFn(ncurves * sizeof(float), ANIM_FILE, 1397);
        memset(set->constants, 0, ncurves * sizeof(float));
    }
    return set;
}

/* Allocate and clear a curve and its keys. */
NUANIMCURVE *NuAnimCurveCreate(int numkeys)
{
    NUANIMCURVE *curve = NuMemAllocFn(sizeof(*curve), ANIM_FILE, 1115);

    memset(curve, 0, sizeof(*curve));
    curve->numkeys = numkeys;
    curve->animkeys = NuMemAllocFn(numkeys * sizeof(*curve->animkeys), ANIM_FILE, 1119);
    memset(curve->animkeys, 0, numkeys * sizeof(*curve->animkeys));
    return curve;
}

/* Read an optional curve including its key mask and flags. */
NUANIMCURVE *NuAnimCurveRead(NUFILE file)
{
    NUANIMCURVE *curve = NULL;
    int i;

    if (NuFileReadInt(file)) {
        curve = NuAnimCurveCreate(NuFileReadInt(file));
        curve->mask = NuFileReadInt(file);
        for (i = 0; i < curve->numkeys; i++)
            readKey(file, &curve->animkeys[i]);
        curve->flags = NuFileReadInt(file);
    }
    return curve;
}

/* Read the four floats of a legacy key. */
int NuAnimKeyRead(NUFILE file, NUANIMKEY *key)
{
    return readKey(file, key);
}

/* Probe the file header, returning -1 if the open fails. */
int NuAnimDataFindVersion(char *name)
{
    NUANIMDATAHDR header;
    NUFILE file;

    memset(&header, 0, sizeof(header));
    file = NuFileOpen(name, NUFILE_READ);
    if (file) {
        NuFileRead(file, &header, sizeof(header));
        NuFileClose(file);
        return header.version;
    }
    return -1;
}

/* Load a version-two animation without retaining its header separately. */
NUANIMDATA2 *NuAnimData2LoadBuff(char *name, VARIPTR *buffer, VARIPTR *end)
{
    NUANIMDATAHDR *header;

    return NuAnimData2LoadBuffEx(name, buffer, end, &header);
}

/* Load a packed animation and retain its block size and address for relocation. */
NUANIMDATA2 *NuAnimData2LoadBuffEx(char *name, VARIPTR *buffer, VARIPTR *end, NUANIMDATAHDR **header)
{
    NUANIMDATA2 *anim;
    int size;

    ALIGN_BUFFER(buffer);
    size = NuFileLoadBuffer(name, buffer->voidptr, end->intaddr - buffer->intaddr);
    if (!size)
        NuErrorProlog(ANIM_FILE, 862)(LOAD_ERROR, name);
    *header = buffer->voidptr;
    buffer->u8 += size;
    if ((*header)->version != ANIM_V2)
        NuErrorProlog(ANIM_FILE, 868)("NuAnimDataLoadBuff: Is in old format, expecting new format.", name);
    (*header)->version = size;
    anim = NuAnimData2FixPtrs((*header)->animdata, (int)*header - (*header)->address_offset);
    (*header)->animdata = anim;
    (*header)->address_offset = (int)*header;
    return anim;
}

/* Copy an already loaded animation to another arena and rebase it. */
NUANIMDATA2 *NuAnimData2Relocate(NUANIMDATAHDR **header, VARIPTR *buffer)
{
    NUANIMDATA2 *anim;

    ALIGN_BUFFER(buffer);
    memcpy(buffer->voidptr, *header, (*header)->version);
    *header = buffer->voidptr;
    buffer->u8 += (*header)->version;
    anim = NuAnimData2FixPtrs((*header)->animdata, (int)*header - (*header)->address_offset);
    (*header)->animdata = anim;
    (*header)->address_offset = (int)*header;
    return anim;
}

/* Clamp the sample time and locate its chunk and partial mask byte. */
void NuAnimData2CalcTime(NUANIMDATA2 *anim, float time, NUANIMTIME *sample)
{
    int frame, byte;

    if (time >= anim->endframe) {
        if (anim->endframe == 1.0f) {
            sample->time = 1.0f;
            sample->chunk = 0;
            sample->time_byte = 0;
            sample->time_mask = 1;
            return;
        }
        sample->time = anim->endframe - END_FRAME_EPSILON;
    } else if (time < 1.0f) {
        sample->time = 1.0f;
    } else {
        sample->time = time;
    }
    sample->chunk = ((int)sample->time - 1) >> CHUNK_SHIFT;
    if (sample->chunk >= anim->nchunks)
        sample->chunk = anim->nchunks - 1;
    sample->time_offset = sample->time - (sample->chunk << CHUNK_SHIFT);
    frame = (int)NuFloor(sample->time_offset) - 1;
    sample->chunk_frame = frame;
    byte = frame / 8;
    sample->time_byte = (unsigned char)byte;
    sample->time_mask = (unsigned char)((1 << (frame - byte * 8 + 1)) - 1);
}

/* Allocate and clear a chunk and its node table. */
NUANIMDATACHUNK *NuAnimDataChunkCreate(int numnodes)
{
    NUANIMDATACHUNK *chunk = NuMemAllocFn(sizeof(*chunk), ANIM_FILE, 651);

    memset(chunk, 0, sizeof(*chunk));
    chunk->numnodes = numnodes;
    chunk->animcurvesets = NuMemAllocFn(numnodes * sizeof(*chunk->animcurvesets), ANIM_FILE, 655);
    memset(chunk->animcurvesets, 0, numnodes * sizeof(*chunk->animcurvesets));
    return chunk;
}

/* Rescale key times and inverse durations, then shift the time origin. */
void NuAnimCurveScale(NUANIMCURVE *curve, float scale, float offset)
{
    int i;

    for (i = 0; i < curve->numkeys; i++) {
        NUANIMKEY *key = &curve->animkeys[i];
        key->time = key->time * scale + offset;
        key->dtime /= scale;
        key->c /= scale;
    }
}
