#include "nu2.h"

#define PORTAL_FILE "..\\nu2.ps2\\nu3d\\nuportal.c"

extern int draw_portals;
extern int portals_enabled;
extern int portal_inst;
extern VARIPTR fstack;
extern VARIPTR fstack_top;
extern VARIPTR fstack_limit;
extern unsigned char fstackmem[1024];
extern int *nfrustra;
extern NUFRUSTRUM **frustra;
extern NUVEC world_campos;
extern NUVEC4 cam_plane;
extern NUVEC4 near_clip_plane;
extern NUMTX local_inv_view_mtx;
extern NUMTX *local_view_mtx;
extern short camera_roomid;
extern float first_dot[];

/* Inline copy of NuRoomContainsPoint (emitted out-of-line at the end of nuportal.c):
 * tests whether pos lies on the inside (<= 0) of all bounding planes of room. */
static __inline__ int nuRoomContainsPointInline(NUROOM *room, NUVEC *pos)
{
    short i;
    float dist;

    dist = 0.0f;
    for (i = 0; i < room->nplanes; i++) {
        dist = pos->x * room->plane_eqns[i].x + pos->y * room->plane_eqns[i].y +
               pos->z * room->plane_eqns[i].z + room->plane_eqns[i].w;
        if (dist > 0.0f) {
            break;
        }
    }
    if (dist <= 0.0f) {
        return 1;
    }
    return 0;
}

/* Allocate a frustrum and its plane array from the frustrum stack and record it. */
NUFRUSTRUM *NuFrustrumAllocate(int nplanes)
{
    NUFRUSTRUM *frustrum;

    frustrum = (NUFRUSTRUM *)fstack_top.voidptr;
    fstack_top.u8 += sizeof(NUFRUSTRUM);
    if (fstack_top.u8 >= fstack_limit.u8) {
        NuErrorProlog(PORTAL_FILE, 108)("Portal frustrum stack overflow.");
    }
    frustrum->planes = fstack_top.vec4;
    fstack_top.vec4 += nplanes;
    if (fstack_top.u8 >= fstack_limit.u8) {
        NuErrorProlog(PORTAL_FILE, 114)("Portal frustrum stack overflow.");
    }
    frustrum->nplanes = nplanes;
    frustra[(*nfrustra)++] = frustrum;
    if (*nfrustra >= 16) {
        NuErrorProlog(PORTAL_FILE, 122)("Portal max frustra exceeded.");
    }
    return frustrum;
}

/* Draw debug lines for a portal's outline and projected frustum edges into its room. */
void drawPortal(NUPORTAL *portal, NUROOM *room, NUCOLOUR32 colour)
{
    NUVEC dir;
    NUVEC hit;
    NUVEC best;
    NUVEC *p0;
    NUVEC *p1;
    int i, j;
    float min_dist;
    float dist;

    if (!draw_portals) {
        return;
    }

    for (i = 0; i < portal->npoints; i++) {
        p0 = &portal->points[i];
        p1 = &portal->points[(i + 1) % portal->npoints];
        NuVecSub(&dir, p0, p1);
        NuRndrLine3dDbg(p0->x, p0->y, p0->z, p1->x, p1->y, p1->z, 0xffff00ff);
    }

    for (i = 0; i < portal->npoints; i++) {
        NuVecSub(&dir, &portal->points[i], &world_campos);
        NuVecNorm(&dir, &dir);
        min_dist = 3.40282347e+38f;
        for (j = 0; j < room->nplanes; j++) {
            dist = NuPlnLine3((NUPLANE *)&room->plane_eqns[j], &portal->points[i], &dir, &hit);
            if (dist > 0.0f && dist < min_dist) {
                best = hit;
                min_dist = dist;
            }
        }
        NuRndrLine3dDbg(best.x, best.y, best.z,
                        portal->points[i].x, portal->points[i].y, portal->points[i].z,
                        0xffff00ff);
    }
}

/* Draw a 2D debug rectangle in normalised screen coordinates between min and max. */
void drawSquare(NUVEC *min, NUVEC *max, NUCOLOUR32 colour)
{
    NUVTX_TLTC1 vtx[8];

    vtx[0].pnt.x = min->x * 0.5f + 0.5f;
    vtx[0].pnt.y = -min->y * 0.5f + 0.5f;
    vtx[0].pnt.z = 1.0f;
    vtx[0].diffuse = colour;

    vtx[1].pnt.x = min->x * 0.5f + 0.5f;
    vtx[1].pnt.y = -max->y * 0.5f + 0.5f;
    vtx[1].pnt.z = 1.0f;
    vtx[1].diffuse = colour;

    vtx[2].pnt.x = min->x * 0.5f + 0.5f;
    vtx[2].pnt.y = -max->y * 0.5f + 0.5f;
    vtx[2].pnt.z = 1.0f;
    vtx[2].diffuse = colour;

    vtx[3].pnt.x = max->x * 0.5f + 0.5f;
    vtx[3].pnt.y = -max->y * 0.5f + 0.5f;
    vtx[3].pnt.z = 1.0f;
    vtx[3].diffuse = colour;

    vtx[4].pnt.x = max->x * 0.5f + 0.5f;
    vtx[4].pnt.y = -max->y * 0.5f + 0.5f;
    vtx[4].pnt.z = 1.0f;
    vtx[4].diffuse = colour;

    vtx[5].pnt.x = max->x * 0.5f + 0.5f;
    vtx[5].pnt.y = -min->y * 0.5f + 0.5f;
    vtx[5].pnt.z = 1.0f;
    vtx[5].diffuse = colour;

    vtx[6].pnt.x = max->x * 0.5f + 0.5f;
    vtx[6].pnt.y = -min->y * 0.5f + 0.5f;
    vtx[6].pnt.z = 1.0f;
    vtx[6].diffuse = colour;

    vtx[7].pnt.x = min->x * 0.5f + 0.5f;
    vtx[7].pnt.y = -min->y * 0.5f + 0.5f;
    vtx[7].pnt.z = 1.0f;
    vtx[7].diffuse = colour;

    NuRndrLineStrip2d(vtx, NULL, 8);
}

/* Draw debug lines for the camera view frustrum near pyramid. */
void drawViewFrustrum(void)
{
    NUVEC rays[4];
    NUVEC pts[4];
    NUVEC *p0;
    NUVEC *p1;
    int i;

    if (!draw_portals) {
        return;
    }

    NuCameraRayCast(&rays[0], -1.0f, -1.0f);
    NuCameraRayCast(&rays[1], -1.0f, 1.0f);
    NuCameraRayCast(&rays[2], 1.0f, 1.0f);
    NuCameraRayCast(&rays[3], 1.0f, -1.0f);

    for (i = 0; i < 4; i++) {
        NuVecScale(&pts[i], &rays[i], 0.1f);
        NuVecAdd(&pts[i], &pts[i], &world_campos);
    }

    for (i = 0; i < 4; i++) {
        p0 = &pts[i];
        p1 = &pts[(i + 1) % 4];
        NuRndrLine3dDbg(world_campos.x, world_campos.y, world_campos.z,
                        p0->x, p0->y, p0->z, 0xffff0000);
        NuRndrLine3dDbg(p0->x, p0->y, p0->z,
                        p1->x, p1->y, p1->z, 0xffff0000);
    }
}

/* Draw debug lines for a clipped portal window and its projected rays into room. */
void drawClippedPortal(NUPORTAL *portal, NUROOM *room, NUVEC *min, NUVEC *max, NUCOLOUR32 colour)
{
    NUVEC rays[4];
    NUVEC pts[4];
    NUVEC hit;
    NUVEC best;
    NUVEC *p0;
    NUVEC *p1;
    int i, j;
    float min_dist;
    float dist;

    if (!draw_portals) {
        return;
    }

    drawSquare(min, max, 0xff00);

    NuCameraRayCast(&rays[0], min->x, min->y);
    NuCameraRayCast(&rays[1], min->x, max->y);
    NuCameraRayCast(&rays[2], max->x, max->y);
    NuCameraRayCast(&rays[3], max->x, min->y);

    for (i = 0; i < 4; i++) {
        NuPlnLine3((NUPLANE *)&portal->plane_eqn, &world_campos, &rays[i], &pts[i]);
    }

    for (i = 0; i < 4; i++) {
        p0 = &pts[i];
        p1 = &pts[(i + 1) % 4];
        NuRndrLine3dDbg(p0->x, p0->y, p0->z,
                        p1->x, p1->y, p1->z, 0xff0000ff);
    }

    for (i = 0; i < 4; i++) {
        NuVecNorm(&rays[i], &rays[i]);
        min_dist = 3.40282347e+38f;
        for (j = 0; j < room->nplanes; j++) {
            dist = NuPlnLine3((NUPLANE *)&room->plane_eqns[j], &pts[i], &rays[i], &hit);
            if (dist > 0.0f && dist < min_dist) {
                best = hit;
                min_dist = dist;
            }
        }
        NuRndrLine3dDbg(best.x, best.y, best.z,
                        pts[i].x, pts[i].y, pts[i].z, 0xff0000ff);
    }
}

/* Return the index of the portal room containing pos, or -1 if none. */
int NuPortalWhichRoom(NUGSCENE *scene, NUVEC *pos)
{
    short found_rooms[2];
    NUPORTALINFO *portal_info;
    short count;
    short i, j;
    short portal_id;
    NUROOM *room;
    NUPORTAL *portal;

    portal_info = &scene->portal_info;
    count = 0;
    for (i = 0; i < portal_info->nrooms; i++) {
        room = &portal_info->rooms[i];
        if (nuRoomContainsPointInline(room, pos)) {
            found_rooms[count++] = i;
            if (count == 2) {
                break;
            }
        }
    }

    if (count == 1) {
        return found_rooms[0];
    }
    if (count == 0) {
        return -1;
    }

    for (i = 0; i < portal_info->rooms[found_rooms[0]].nportals; i++) {
        portal_id = portal_info->rooms[found_rooms[0]].portals[i];
        for (j = 0; j < portal_info->rooms[found_rooms[1]].nportals; j++) {
            if (portal_id == portal_info->rooms[found_rooms[1]].portals[j]) {
                portal = &portal_info->portals[portal_id];
                if (portal->plane_eqn.x * pos->x + portal->plane_eqn.y * pos->y +
                    portal->plane_eqn.z * pos->z + portal->plane_eqn.w < 0.0f) {
                    return portal->left_room;
                } else {
                    return portal->right_room;
                }
            }
        }
    }

    return -1;
}

/* Clip-test a bounding sphere against a frustrum and the camera plane (0=out, 1=in, 2=intersect). */
int clipTestSphere(NUVEC4 *sphere, NUFRUSTRUM *frustrum)
{
    int i;
    int inside;
    float dist;

    inside = 0;
    for (i = 0; i < frustrum->nplanes; i++) {
        dist = frustrum->planes[i].x * sphere->x + frustrum->planes[i].y * sphere->y +
               frustrum->planes[i].z * sphere->z + frustrum->planes[i].w;
        if (dist < -sphere->w) {
            return 0;
        }
        if (dist > sphere->w) {
            inside++;
        }
    }

    dist = cam_plane.x * sphere->x + cam_plane.y * sphere->y +
           cam_plane.z * sphere->z + cam_plane.w;
    if (dist < -sphere->w) {
        return 0;
    }
    if (dist > sphere->w) {
        inside++;
    }

    if (inside != frustrum->nplanes + 1) {
        return 2;
    }
    return 1;
}

/* Clip-test an axis-aligned box against a set of planes (0=out, 1=in, 2=intersect). */
int clipTestBox(NUVEC *min, NUVEC *max, NUVEC4 *planes, int nplanes)
{
    NUVEC corners[8];
    int i, j;
    int out_count;
    int in_total;
    float dist;

    corners[0].x = min->x;
    corners[0].y = min->y;
    corners[0].z = min->z;

    corners[1].x = max->x;
    corners[1].y = min->y;
    corners[1].z = min->z;

    corners[2].x = min->x;
    corners[2].y = max->y;
    corners[2].z = min->z;

    corners[3].x = max->x;
    corners[3].y = max->y;
    corners[3].z = min->z;

    corners[4].x = min->x;
    corners[4].y = min->y;
    corners[4].z = max->z;

    corners[5].x = max->x;
    corners[5].y = min->y;
    corners[5].z = max->z;

    corners[6].x = min->x;
    corners[6].y = max->y;
    corners[6].z = max->z;

    corners[7].x = max->x;
    corners[7].y = max->y;
    corners[7].z = max->z;

    in_total = 0;
    for (i = 0; i < nplanes; i++) {
        out_count = 0;
        for (j = 0; j < 8; j++) {
            dist = planes[i].x * corners[j].x + planes[i].y * corners[j].y +
                   planes[i].z * corners[j].z + planes[i].w;
            if (dist < 0.0f) {
                out_count++;
            } else {
                in_total++;
            }
        }
        if (out_count == 8) {
            return 0;
        }
    }

    if (in_total == nplanes * 8) {
        return 1;
    }
    return 2;
}

/* Allocate and build a 4-plane world-space view frustrum for the screen window [min, max]. */
NUFRUSTRUM *buildFrustrum(NUVEC *min, NUVEC *max, short roomid)
{
    NUVEC campos;
    NUFRUSTRUM *frustrum;
    NUVEC4 *planes;
    NUCAMERA *cam;
    int ang;
    float tany;
    float tanx;
    float k;
    float invlen;

    frustrum = NuFrustrumAllocate(4);
    planes = frustrum->planes;
    frustrum->min = *min;
    frustrum->max = *max;
    frustrum->roomid = roomid;

    cam = NuCameraGetCam();
    ang = (int)(cam->fov * 0.5f * NU_ANGLES_PER_RAD);
    tany = SIN16(ang) / COS16(ang);
    tanx = tany / cam->aspect;

    k = tany * min->y;
    invlen = 1.0f / NuFsqrt(k * k + 1.0f);
    planes[2].x = 0.0f;
    planes[2].y = invlen;
    planes[2].z = -k * invlen;
    planes[2].w = 0.0f;

    k = tany * max->y;
    invlen = 1.0f / NuFsqrt(k * k + 1.0f);
    planes[3].x = 0.0f;
    planes[3].y = -invlen;
    planes[3].z = k * invlen;
    planes[3].w = 0.0f;

    k = tanx * max->x;
    invlen = 1.0f / NuFsqrt(k * k + 1.0f);
    planes[0].x = -invlen;
    planes[0].y = 0.0f;
    planes[0].z = k * invlen;
    planes[0].w = 0.0f;

    k = tanx * min->x;
    invlen = 1.0f / NuFsqrt(k * k + 1.0f);
    planes[1].x = invlen;
    planes[1].y = 0.0f;
    planes[1].z = -k * invlen;
    planes[1].w = 0.0f;

    campos.x = local_inv_view_mtx._30;
    campos.y = local_inv_view_mtx._31;
    campos.z = local_inv_view_mtx._32;

    NuVec4MtxTransformH(&planes[0], &planes[0], &local_inv_view_mtx);
    planes[0].w = -(campos.x * planes[0].x + campos.y * planes[0].y + campos.z * planes[0].z);

    NuVec4MtxTransformH(&planes[1], &planes[1], &local_inv_view_mtx);
    planes[1].w = -(campos.x * planes[1].x + campos.y * planes[1].y + campos.z * planes[1].z);

    NuVec4MtxTransformH(&planes[2], &planes[2], &local_inv_view_mtx);
    planes[2].w = -(campos.x * planes[2].x + campos.y * planes[2].y + campos.z * planes[2].z);

    NuVec4MtxTransformH(&planes[3], &planes[3], &local_inv_view_mtx);
    planes[3].w = -(campos.x * planes[3].x + campos.y * planes[3].y + campos.z * planes[3].z);

    return frustrum;
}

/* Draw the debug bounding sphere of a scene instance if inst_id is in range. */
void drawInstanceBounds(NUGSCENE *scene, int inst_id)
{
    if (inst_id != -1 && inst_id < scene->bounds.nspheres) {
        NuRndrSphere((NUVEC *)&scene->bounds.spheres[inst_id],
                     scene->bounds.spheres[inst_id].w, 1.0f, 0x00400000);
    }
}

/* Clip-test a portal polygon against a frustrum (0=out, 1=in, 2=intersect). */
int checkPortalVisibility(NUPORTAL *portal, NUFRUSTRUM *frustrum)
{
    int i, j;
    int out_count;
    int in_total;
    float dist;

    in_total = 0;
    for (i = 0; i < frustrum->nplanes; i++) {
        out_count = 0;
        for (j = 0; j < portal->npoints; j++) {
            dist = frustrum->planes[i].x * portal->points[j].x +
                   frustrum->planes[i].y * portal->points[j].y +
                   frustrum->planes[i].z * portal->points[j].z +
                   frustrum->planes[i].w;
            if (dist >= 0.0f) {
                in_total++;
            } else {
                out_count++;
            }
        }
        if (out_count == portal->npoints) {
            return 0;
        }
    }

    if (in_total == frustrum->nplanes * portal->npoints) {
        return 1;
    }
    return 2;
}

/* Intersect two 2D screen-space boxes [min1, max1] and [min2, max2] into [out_min, out_max]; helper name is ours. */
static __inline__ int clip2dBox(NUVEC *out_min, NUVEC *out_max,
                                NUVEC *min1, NUVEC *max1,
                                NUVEC *min2, NUVEC *max2)
{
    if (max1->x <= min2->x || max1->y <= min2->y ||
        min1->x >= max2->x || min1->y >= max2->y) {
        return 0;
    }
    if (min1->x > min2->x) {
        out_min->x = min1->x;
    } else {
        out_min->x = min2->x;
    }
    if (min1->y > min2->y) {
        out_min->y = min1->y;
    } else {
        out_min->y = min2->y;
    }
    if (max1->x < max2->x) {
        out_max->x = max1->x;
    } else {
        out_max->x = max2->x;
    }
    if (max1->y < max2->y) {
        out_max->y = max1->y;
    } else {
        out_max->y = max2->y;
    }
    return 1;
}

/* Project portal vertices into clip space and compute their clamped 2D bounds [min, max]; helper name is ours. */
static __inline__ void projectPortal(NUPORTAL *portal, NUVEC *max, NUVEC *min)
{
    NUVEC pt;
    NUMTX clip_mtx;
    NUMTX inv_clip_mtx;
    int i;

    NuCameraGetClipMtx(&clip_mtx, NULL);
    NuMtxInvH(&inv_clip_mtx, &clip_mtx);
    NuVecMtxTransformH(max, &portal->points[0], &clip_mtx);
    *min = *max;

    for (i = 1; i < portal->npoints; i++) {
        NuVecMtxTransformH(&pt, &portal->points[i], &clip_mtx);
        NuVecMax(max, max, &pt);
        NuVecMin(min, min, &pt);
    }

    NuVecMin(max, max, &nuvec_one);
    NuVecMax(max, max, &nuvec_minus_one);
    NuVecMin(min, min, &nuvec_one);
    NuVecMax(min, min, &nuvec_minus_one);
}

/* Clip a portal against the camera plane and parent frustrum window, building a sub-frustrum if visible (0=out, 1=clipped, 4=crosses camera plane). */
int clipPortal(NUPORTAL *portal, NUROOM *room, int roomid, NUFRUSTRUM *frustrum, NUFRUSTRUM **new_frustrum)
{
    NUVEC max;
    NUVEC min;
    int i;
    int in_count;
    float dot;

    in_count = 0;
    for (i = 0; i < portal->npoints; i++) {
        dot = cam_plane.x * portal->points[i].x +
              cam_plane.y * portal->points[i].y +
              cam_plane.z * portal->points[i].z +
              cam_plane.w;
        first_dot[i] = dot;
        if (dot > 0.0f) {
            in_count++;
        }
    }

    if (in_count == 0) {
        return 0;
    }
    if (in_count != portal->npoints) {
        return 4;
    }

    projectPortal(portal, &max, &min);

    if (!clip2dBox(&min, &max, &min, &max, &frustrum->min, &frustrum->max)) {
        return 0;
    }

    drawClippedPortal(portal, room, &min, &max, 0xff00);
    *new_frustrum = buildFrustrum(&min, &max, roomid);
    return 1;
}

/* Allocate and build a frustrum whose planes pass through the camera and each edge of portal. */
NUFRUSTRUM *createPortalFrustrum(NUPORTAL *portal, int roomid)
{
    NUVEC campos;
    NUVEC v0;
    NUVEC v1;
    NUFRUSTRUM *frustrum;
    int i;
    float side;

    frustrum = NuFrustrumAllocate(portal->npoints);
    frustrum->roomid = roomid;

    campos.x = local_inv_view_mtx._30;
    campos.y = local_inv_view_mtx._31;
    campos.z = local_inv_view_mtx._32;

    side = portal->plane_eqn.x * campos.x + portal->plane_eqn.y * campos.y +
           portal->plane_eqn.z * campos.z + portal->plane_eqn.w;

    for (i = 0; i < portal->npoints; i++) {
        NuVecSub(&v0, &campos, &portal->points[i]);
        NuVecSub(&v1, &campos, &portal->points[(i + 1) % portal->npoints]);
        NuVecCross(&v0, &v0, &v1);
        NuVecNorm(&v0, &v0);
        if (side < 0.0f) {
            frustrum->planes[i].x = v0.x;
            frustrum->planes[i].y = v0.y;
            frustrum->planes[i].z = v0.z;
            frustrum->planes[i].w = -(v0.x * campos.x + v0.y * campos.y + v0.z * campos.z);
        } else {
            frustrum->planes[i].x = -v0.x;
            frustrum->planes[i].y = -v0.y;
            frustrum->planes[i].z = -v0.z;
            frustrum->planes[i].w = v0.x * campos.x + v0.y * campos.y + v0.z * campos.z;
        }
    }

    projectPortal(portal, &frustrum->max, &frustrum->min);

    return frustrum;
}

/* Recursively mark visible instances in roomid against frustrum and traverse visible portals. */
void roomRecursive(NUGSCENE *scene, NUFRUSTRUM *frustrum, short roomid, short prev_roomid)
{
    NUFRUSTRUM *new_frustrum;
    NUROOM *room;
    NUINSTANCE *inst;
    NUPORTAL *portal;
    NUVEC4 *box;
    unsigned int i;
    unsigned int portal_vis;
    short inst_id;
    short next_room;

    room = &scene->portal_info.rooms[roomid];
    if (roomid == camera_roomid) {
        for (i = 0; i < room->ninstances; i++) {
            scene->instances[room->instances[i]].flags.visitest = 1;
        }
    } else {
        for (i = 0; i < room->ninstances; i++) {
            inst_id = room->instances[i];
            inst = &scene->instances[inst_id];
            if (inst->anim != NULL) {
                inst->flags.visitest = 1;
            } else if (!inst->flags.visitest) {
                switch (clipTestSphere(&scene->bounds.spheres[inst_id], frustrum)) {
                case 0:
                    break;
                case 1:
                    inst->flags.visitest = 1;
                    break;
                case 2:
                    box = &scene->bounds.boxes[inst_id * 2];
                    if (clipTestBox((NUVEC *)box, (NUVEC *)(box + 1),
                                    frustrum->planes, frustrum->nplanes) != 0) {
                        inst->flags.visitest = 1;
                    }
                    break;
                }
            }
        }
    }

    for (i = 0; i < room->nportals; i++) {
        portal = &scene->portal_info.portals[room->portals[i]];
        if (portal->left_room == roomid) {
            next_room = portal->right_room;
        } else {
            next_room = portal->left_room;
        }
        if (next_room != prev_roomid) {
            portal_vis = checkPortalVisibility(portal, frustrum);
            switch (portal_vis) {
            default:
                roomRecursive(scene, frustrum, next_room, roomid);
                break;
            case 1:
                drawPortal(portal, &scene->portal_info.rooms[next_room], 0xffff00ff);
                new_frustrum = createPortalFrustrum(portal, next_room);
                roomRecursive(scene, new_frustrum, next_room, roomid);
                break;
            case 2:
                switch (clipPortal(portal, &scene->portal_info.rooms[next_room], next_room, frustrum, &new_frustrum)) {
                case 0:
                    break;
                case 1:
                    roomRecursive(scene, new_frustrum, next_room, roomid);
                    break;
                case 4:
                    frustrum->roomid = next_room;
                    roomRecursive(scene, frustrum, next_room, roomid);
                    break;
                }
                break;
            case 0:
                break;
            }
        }
    }
}

/* Compute portal visibility for scene from the current camera, returning 1 if performed or 0 if skipped. */
int NuPortalVisibility(NUGSCENE *scene)
{
    NUVEC near_pt;
    NUCAMERA *cam;
    NUFRUSTRUM *frustrum;
    unsigned int i;
    float nearclip;

    if (scene->portal_info.nportals == 0 || scene->portal_info.nrooms == 0) {
        return 0;
    }
    if (scene->bounds.nbounds == 0 || !portals_enabled) {
        return 0;
    }

    nfrustra = &scene->portal_info.nfrustra;
    frustra = scene->portal_info.frustra;
    scene->portal_info.nfrustra = 0;

    for (i = 0; i < scene->numinstance; i++) {
        scene->instances[i].flags.visitest = 0;
    }

    cam = NuCameraGetCam();
    local_view_mtx = NuCameraGetViewMtx();
    NuMtxInv(&local_inv_view_mtx, local_view_mtx);

    world_campos.x = local_inv_view_mtx._30;
    world_campos.y = local_inv_view_mtx._31;
    world_campos.z = local_inv_view_mtx._32;

    nearclip = cam->nearclip;
    camera_roomid = NuPortalWhichRoom(scene, &world_campos);
    scene->portal_info.camera_roomid = camera_roomid;
    if (camera_roomid == -1) {
        return 0;
    }

    near_pt.x = world_campos.x + local_inv_view_mtx._20 * nearclip;
    near_pt.y = world_campos.y + local_inv_view_mtx._21 * nearclip;
    near_pt.z = world_campos.z + local_inv_view_mtx._22 * nearclip;

    near_clip_plane.x = local_inv_view_mtx._20;
    near_clip_plane.y = local_inv_view_mtx._21;
    near_clip_plane.z = local_inv_view_mtx._22;

    cam_plane.x = local_inv_view_mtx._20;
    cam_plane.y = local_inv_view_mtx._21;
    cam_plane.z = local_inv_view_mtx._22;
    cam_plane.w = -(world_campos.x * cam_plane.x + world_campos.y * cam_plane.y +
                    world_campos.z * cam_plane.z);

    near_clip_plane.w = -(near_pt.x * near_clip_plane.x + near_pt.y * near_clip_plane.y +
                          near_pt.z * near_clip_plane.z);

    frustrum = buildFrustrum(&nuvec_minus_one, &nuvec_one, -2);
    drawViewFrustrum();
    roomRecursive(scene, frustrum, camera_roomid, -1);
    drawInstanceBounds(scene, portal_inst);
    return 1;
}

/* Initialise the portal frustrum stack pointers from fstackmem. */
void NuPortalInit(void)
{
    fstack.u8 = fstackmem;
    fstack_top.u8 = fstackmem;
    fstack_limit.u8 = fstackmem + 1024;
}

/* Clip-test a sphere in roomid against the active portal frustra for that room (0=out, 1=in, 2=intersect). */
int NuPortalClipTest(NUGSCENE *scene, NUVEC *pos, short roomid, float radius)
{
    NUVEC4 sphere;
    NUPORTALINFO *portal_info;
    int i;
    int res;

    portal_info = &scene->portal_info;
    if (portal_info->nportals == 0) {
        return 1;
    }
    if (roomid == portal_info->camera_roomid) {
        return 1;
    }

    for (i = 0; i < portal_info->nfrustra; i++) {
        if (portal_info->frustra[i]->roomid == roomid) {
            sphere.x = pos->x;
            sphere.y = pos->y;
            sphere.z = pos->z;
            sphere.w = radius;
            res = clipTestSphere(&sphere, portal_info->frustra[i]);
            if (res != 0) {
                return res;
            }
        }
    }

    return 0;
}

/* Return 1 if roomid is visible in any active portal frustrum (or portals are absent), else 0. */
int NuPortalRoomClipTest(NUGSCENE *scene, short roomid)
{
    int i;

    if (scene == NULL || scene->portal_info.nportals == 0) {
        return 1;
    }

    for (i = 0; i < scene->portal_info.nfrustra; i++) {
        if (scene->portal_info.frustra[i]->roomid == roomid) {
            return 1;
        }
    }

    return 0;
}

/* Verify that all allocated frustrum stack memory has been freed. */
void NuFrustrumEnd(void)
{
    if (fstack.u8 != fstack_top.u8) {
        NuErrorProlog(PORTAL_FILE, 92)("Error freeing frustrum memory.");
    }
}

/* Return 1 if pos lies on the inside (<= 0) of all bounding planes of room, else 0. */
int NuRoomContainsPoint(NUROOM *room, NUVEC *pos)
{
    short i;
    float dist;

    dist = 0.0f;
    for (i = 0; i < room->nplanes; i++) {
        dist = pos->x * room->plane_eqns[i].x + pos->y * room->plane_eqns[i].y +
               pos->z * room->plane_eqns[i].z + room->plane_eqns[i].w;
        if (dist > 0.0f) {
            break;
        }
    }
    if (dist <= 0.0f) {
        return 1;
    }
    return 0;
}
