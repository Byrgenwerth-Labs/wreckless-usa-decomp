#include "nu2.h"
#include "edtools.h"

EdCam *ed_cam;

/* Updates the editor camera distance, angles, position, and snapped grid position from pad input. */
void edcamMove(NUPAD *pad)
{
    NUVEC snap;
    NUVEC move;
    float pos_scale;
    float dist_scale;

    if (pad->valid) {
        if (ed_cam->auto_pos_scale != 0.0f) {
            pos_scale = ed_cam->auto_pos_base + (NuFabs(ed_cam->dist) * ed_cam->auto_pos_scale);
        } else {
            pos_scale = 1.0f;
        }
        if (ed_cam->auto_dist_scale != 0.0f) {
            dist_scale = ed_cam->auto_dist_base + (NuFabs(ed_cam->dist) * ed_cam->auto_dist_scale);
        } else {
            dist_scale = 1.0f;
        }

        if (ed_cam->adjust_dist) {
            ed_cam->dist += (float)pad->r1_alg * ed_cam->dist_speed * dist_scale;
            ed_cam->dist -= (float)pad->r2_alg * ed_cam->dist_speed * dist_scale;
            ed_cam->dist = (ed_cam->dist > -ed_cam->min_dist) ? -ed_cam->min_dist : ed_cam->dist;
        }

        if (ed_cam->adjust_ax) {
            ed_cam->ang_x -= NuPs2ApplyDeadZone(pad->r_alg_y, 0x20) * ed_cam->ang_speed_x;
            ed_cam->ang_x = (ed_cam->ang_x > NU_QUARTER_TURN) ? NU_QUARTER_TURN : ed_cam->ang_x;
        }
        if (ed_cam->adjust_ay) {
            ed_cam->ang_x = (ed_cam->ang_x < -NU_QUARTER_TURN) ? -NU_QUARTER_TURN : ed_cam->ang_x;
            ed_cam->ang_y -= NuPs2ApplyDeadZone(pad->r_alg_x, 0x20) * ed_cam->ang_speed_y;
        }

        move.x = move.y = move.z = 0.0f;
        if (ed_cam->adjust_y) {
            move.y = (float)pad->l1_alg * ed_cam->speed_up * pos_scale;
            move.y -= (float)pad->l2_alg * ed_cam->speed_down * pos_scale;
        }
        if (ed_cam->adjust_z) {
            move.z = -(float)NuPs2ApplyDeadZone(pad->l_alg_y, 0x20) * ed_cam->speed_xz * pos_scale;
        }
        if (ed_cam->adjust_x) {
            move.x = (float)NuPs2ApplyDeadZone(pad->l_alg_x, 0x20) * ed_cam->speed_xz * pos_scale;
        }

        NuVecRotateY(&move, &move, ed_cam->ang_y);
        NuVecAdd(&ed_cam->pos, &ed_cam->pos, &move);

        NuVecSub(&snap, &ed_cam->pos, &ed_cam->snap_origin);
        snap.x /= ed_cam->snap_step.x;
        snap.y /= ed_cam->snap_step.y;
        snap.z /= ed_cam->snap_step.z;
        ed_cam->snap_pos.x = NuFloor(snap.x) * ed_cam->snap_step.x + ed_cam->snap_origin.x;
        ed_cam->snap_pos.y = NuFloor(snap.y) * ed_cam->snap_step.y + ed_cam->snap_origin.y;
        ed_cam->snap_pos.z = NuFloor(snap.z) * ed_cam->snap_step.z + ed_cam->snap_origin.z;
    }
}

/* Sets the editor camera movement and zoom speeds. */
void edcamSetSpeed(float speed_up, float speed_xz, float speed_down, float dist_speed)
{
    ed_cam->speed_up = speed_up;
    ed_cam->speed_xz = speed_xz;
    ed_cam->speed_down = speed_down;
    ed_cam->dist_speed = dist_speed;
}

/* Sets the distance-proportional speed scaling parameters for editor camera translation and zoom. */
void edcamSetAutoSpeed(float pos_base, float pos_scale, float dist_base, float dist_scale)
{
    ed_cam->auto_pos_base = pos_base;
    ed_cam->auto_pos_scale = pos_scale;
    ed_cam->auto_dist_base = dist_base;
    ed_cam->auto_dist_scale = dist_scale;
}

/* Enables or disables editor camera adjustment on each position, angle, and distance axis. */
void edcamSetAdjustFreedom(int x, int y, int z, int ax, int ay, int dist)
{
    ed_cam->adjust_x = x;
    ed_cam->adjust_y = y;
    ed_cam->adjust_z = z;
    ed_cam->adjust_ax = ax;
    ed_cam->adjust_ay = ay;
    ed_cam->adjust_dist = dist;
}

/* Builds the editor camera matrix from its distance, angles, and position and applies it. */
void edcamSet(void)
{
    NUMTX mtx;
    NUVEC vec;

    vec.x = 0.0f;
    vec.y = 0.0f;
    vec.z = ed_cam->dist;
    NuMtxSetTranslation(&mtx, &vec);
    NuMtxRotateX(&mtx, ed_cam->ang_x);
    NuMtxRotateY(&mtx, ed_cam->ang_y);
    NuMtxTranslate(&mtx, &ed_cam->pos);
    edmainSetCamera(&mtx);
}

/* Sets the editor camera target position. */
void edcamSetPos(NUVEC *pos)
{
    ed_cam->pos = *pos;
}

/* Sets the editor camera pitch and yaw angles. */
void edcamSetAng(NUANG ang_x, NUANG ang_y)
{
    ed_cam->ang_x = ang_x;
    ed_cam->ang_y = ang_y;
}

/* Sets the editor camera distance. */
void edcamSetDist(float dist)
{
    ed_cam->dist = dist;
}

/* Returns the current editor camera distance. */
float edcamGetDist(void)
{
    return ed_cam->dist;
}

/* Sets the editor camera target position and pitch/yaw angles. */
void edcamSetPosAng(NUVEC *pos, NUANG ang_x, NUANG ang_y)
{
    ed_cam->pos = *pos;
    ed_cam->ang_x = ang_x;
    ed_cam->ang_y = ang_y;
}

/* Copies the editor camera position and pitch/yaw angles into any non-NULL output pointers. */
void edcamGetPosAng(NUVEC *pos, NUANG *ang_x, NUANG *ang_y)
{
    if (pos != NULL) {
        *pos = ed_cam->pos;
    }
    if (ang_x != NULL) {
        *ang_x = ed_cam->ang_x;
    }
    if (ang_y != NULL) {
        *ang_y = ed_cam->ang_y;
    }
}

/* Copies the snapped editor camera position and pitch/yaw angles into any non-NULL output pointers. */
void edcamGetPosAngSnap(NUVEC *pos, NUANG *ang_x, NUANG *ang_y)
{
    if (pos != NULL) {
        *pos = ed_cam->snap_pos;
    }
    if (ang_x != NULL) {
        *ang_x = ed_cam->snap_ang_x;
    }
    if (ang_y != NULL) {
        *ang_y = ed_cam->snap_ang_y;
    }
}

/* Returns a pointer to the editor camera target position. */
NUVEC *edcamGetPosPointer(void)
{
    return &ed_cam->pos;
}
