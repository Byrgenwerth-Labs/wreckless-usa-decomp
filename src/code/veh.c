// veh.c -- the traffic: loads the network of roads, moves up to 800 simple cars along its lines, turns those
// near the player into real vehicles, steers and draws them, and switches the traffic lights

#include "common.h"

int VEH_rprim = 0;
int stored_rand = 0;
int rand_point = 0;
int VEH_density = 0;
int VEH_curnumcars = 0;
float VEH_speed = 1.2f;
float VEH_ymod = 5.0f;
// the number of real cars for each density, HEAVY_TRAFFIC to NO_TRAFFIC. With fewer than MIN the radius in which they
// exist grows, with more than MAX it shrinks
int VEH_NCARS_DEFAULT[] = { 18, 21, 21, 21, 0 };
int VEH_NCARS_MIN_DEFAULT[] = { 15, 18, 18, 18, 0 };
int VEH_NCARS_MAX_DEFAULT[] = { 17, 20, 20, 20, 0 };
VEH_roadpaths *VEH_roads;
int VEH_desiredcars;
short VEH_box_array[16384];
int VEH_NCARS[5];
int VEH_NCARS_MIN[5];
int VEH_NCARS_MAX[5];
int VEH_disabled;
int VEH_viewcone_fov;
float VEH_MIN_RANGE;
float VEH_MIN_RANGESQ;
float VEH_RANGE_MIN;
float VEH_RANGE_MAX;
int VEH_nearest_node;
VEH_temp_spline_struct *VEH_temp_spline_data;
VEH_temp_spline_struct *VEH_temp_spline_data_tlights;
VEH_light_struct *tlights;
int VEH_numsplines;
int VEH_tlightsplines;
int VEH_numpoints;
int VEH_numlights;
VEH_car_struct VEH_cars[31];
VEH_primcarstruct VEH_primcars[800];
float VEH_longest_line;
float VEH_range_radius;
float VEH_range_radius_sq;
float VEH_range_radius_sq2;
int VEH_next_free_car;
int VEH_cars_alloced;
NUVEC VEH_base;
NUVEC VEH_cam;
NUVEC VEH_camrot;
VEH_sort_struct VEH_sorted[55];
VEH_outputfile_struct VEH_outputfile;
float rtmp;
char VEH_traffic_cars[128];

/*
================
VEH_rand

Returns the next random number of SSRandFloat, from 0 to 1
================
*/
float VEH_rand(void)
{
    return SSRandFloat();
}

/*
================
VEH_save_data

Writes the network of roads and the traffic lights to the mission's .veh file, so that the next start needn't
work them out from the scene
================
*/
void VEH_save_data(void)
{
    NUFILE file;
    unsigned char *bptr;
    int length;
    char fname[64];

    NuStrCpy(fname, (char *) filenames[1]);
    NuStrCat(fname, ".veh");
    file = NuFileOpen(fname, NUFILE_WRITE);

    if (file == 0) {
        printf("NuFileOpen failed.\n");
    }

    VEH_outputfile.version = 1008;
    VEH_outputfile.veh_numpoints = VEH_numpoints;
    VEH_outputfile.veh_longest_line = VEH_longest_line;
    VEH_outputfile.veh_numlights = VEH_numlights;

    bptr = (unsigned char *) &VEH_outputfile;
    length = sizeof(VEH_outputfile);
    NuFileWrite(file, bptr, length);

    if (VEH_numpoints) {
        bptr = (unsigned char *) VEH_roads;
        length = VEH_numpoints * sizeof(VEH_roadpaths);
        NuFileWrite(file, bptr, length);
    }
    if (VEH_numlights) {
        bptr = (unsigned char *) tlights;
        length = VEH_numlights * sizeof(VEH_light_struct);
        NuFileWrite(file, bptr, length);
    }

    NuFileClose(file);
}

/*
================
VEH_add_to_sort

Puts a vehicle into VEH_sorted, the list of vehicles by distance from the player, and returns its place
================
*/
int VEH_add_to_sort(int id, float dist)
{
    int i;
    int j;
    int nid;
    int rv;
    float tdist;
    float t;

    i = 0;

    // BUG: vehicle[id] is meant. It does no harm as long as the player's vehicle isn't in the list
    if (vehicle[i].sortpos != -1) {
        VEH_update_sort_pos(vehicle[i].sortpos, dist);
        return vehicle[i].sortpos;
    }

    if (VEH_sorted[0].id == -1) {
        VEH_sorted[0].id = id;
        VEH_sorted[0].dist = dist;
        VEH_sorted[1].id = -1;
        return 0;
    }

    while (1) {
        if (dist < VEH_sorted[i].dist) {
            rv = i;
            nid = VEH_sorted[i].id;
            tdist = VEH_sorted[i].dist;
            VEH_sorted[i].id = id;
            VEH_sorted[i].dist = dist;
            i++;
            while (VEH_sorted[i].id != -1) {
                j = VEH_sorted[i].id;
                t = VEH_sorted[i].dist;
                VEH_sorted[i].id = nid;
                VEH_sorted[i].dist = tdist;

                vehicle[nid].sortpos = i;

                nid = j;
                tdist = t;
                i++;
            }
            VEH_sorted[i].id = nid;
            VEH_sorted[i].dist = tdist;
            vehicle[nid].sortpos = i;
            VEH_sorted[i + 1].id = -1;
            return rv;
        } else {
            i++;
            if (VEH_sorted[i].id == -1) {
                VEH_sorted[i].id = id;
                VEH_sorted[i].dist = dist;
                VEH_sorted[i + 1].id = -1;
                return i;
            }
        }
    }
}

/*
================
VEH_remove_from_sort

Takes a vehicle out of the list and closes the gap
================
*/
void VEH_remove_from_sort(int veh_num)
{
    int i;

    i = vehicle[veh_num].sortpos;
    if (i == -1) {
        return;
    }

    if (VEH_sorted[i].id != veh_num) {
        vehicle[veh_num].sortpos = -1;
        return;
    }

    while (VEH_sorted[i].id != -1) {
        VEH_sorted[i].id = VEH_sorted[i + 1].id;
        VEH_sorted[i].dist = VEH_sorted[i + 1].dist;

        if (VEH_sorted[i].id != -1) {
            vehicle[VEH_sorted[i].id].sortpos = i;
        }
        i++;
    }
    vehicle[veh_num].sortpos = -1;
}

/*
================
VEH_update_sort_pos

Gives the entry at sortpos a new distance and moves it up or down in the list to its place
================
*/
void VEH_update_sort_pos(int sortpos, float dist)
{
    int i;
    int j;
    int id;

    i = sortpos;
    j = 0;

    if (i == -1) {
        return;
    }

    if (i) {
        while (VEH_sorted[i - 1].dist > dist && i) {
            vehicle[VEH_sorted[i - 1].id].sortpos = i;

            id = VEH_sorted[i].id;

            VEH_sorted[i].dist = VEH_sorted[i - 1].dist;
            VEH_sorted[i].id = VEH_sorted[i - 1].id;

            VEH_sorted[i - 1].id = id;
            VEH_sorted[i - 1].dist = dist;

            vehicle[id].sortpos = i - 1;
            j = 1;
            i--;
        }

        if (j) {
            return;
        }
    }
    if (VEH_sorted[i + 1].id != -1) {
        while (VEH_sorted[i + 1].dist < dist && VEH_sorted[i + 1].id != -1) {
            vehicle[VEH_sorted[i + 1].id].sortpos = i;

            id = VEH_sorted[i].id;

            VEH_sorted[i].dist = VEH_sorted[i + 1].dist;
            VEH_sorted[i].id = VEH_sorted[i + 1].id;

            VEH_sorted[i + 1].id = id;
            VEH_sorted[i + 1].dist = dist;

            vehicle[id].sortpos = i + 1;
            j = 1;
            i++;
        }

        if (j) {
            return;
        }
    }
    VEH_sorted[i].dist = dist;
}

/*
================
VEH_destroy_box_link

Takes a vehicle out of the lists of the four boxes that its corners are in
================
*/
void VEH_destroy_box_link(int vehnum)
{
    int box;
    int prev;
    int next;
    int i;
    int j;
    int i1;

    for (i = 0; i < 4; i++) {
        box = vehicle[vehnum].box_nums[i];
        if (box) {
            prev = vehicle[vehnum].prev_links[i];
            next = vehicle[vehnum].next_links[i];
            if (prev == 0) {
                VEH_box_array[box - 1] = next;
            } else {
                j = (prev - 1) >> 2;
                i1 = (prev - 1) & 3;
                vehicle[j].next_links[i1] = next;
            }
            if (next) {
                j = (next - 1) >> 2;
                i1 = (next - 1) & 3;
                vehicle[j].prev_links[i1] = prev;
            }
        }

        vehicle[vehnum].prev_links[i] = 0;
        vehicle[vehnum].next_links[i] = 0;
        vehicle[vehnum].box_nums[i] = 0;
    }
}

/*
================
VEH_get_box_cars

Goes through the list of vehicles in the box around a point and does nothing with them
================
*/
void VEH_get_box_cars(int x, int z)
{
    int bn;
    int bx;
    int bz;
    int cn;
    int ind1;

    bx = (x >> 5) & 0x7F;
    bz = (z >> 5) & 0x7F;
    bn = bx + bz * 128;

    if (VEH_box_array[bn] == 0) {
        return;
    }
    bn = VEH_box_array[bn];

    cn = (bn - 1) >> 2;
    ind1 = (bn - 1) & 3;

    while (bn) {
        bn = vehicle[cn].next_links[ind1];
        cn = (bn - 1) >> 2;
        ind1 = (bn - 1) & 3;
    }
}

/*
================
VEH_update_box_links

Notes which boxes a vehicle touches. The city is divided into boxes of 32 by 32 units, which repeat after 128
in each direction.

A vehicle has four links, one for each corner of a square of twice the size around it; 0 stands for a corner
that shares a box with another one. A link is the vehicle's number times 4, plus the corner, plus 1.
================
*/
void VEH_update_box_links(int vehnum, int size)
{
    int x;
    int z;
    int oldbox;
    int prev;
    int next;
    int minx;
    int maxx;
    int minz;
    int maxz;
    int boxes[4];
    int i;
    int i1;
    int j;

    x = vehicle[vehnum].pos.x;
    z = vehicle[vehnum].pos.z;
    minx = ((x - size) >> 5) & 0x7F;
    maxx = ((x + size) >> 5) & 0x7F;
    minz = ((z - size) >> 5) & 0x7F;
    maxz = ((z + size) >> 5) & 0x7F;

    boxes[0] = minx + minz * 128 + 1;
    if (minx != maxx) {
        boxes[1] = maxx + minz * 128 + 1;
        if (minz == maxz) {
            boxes[2] = 0;
            boxes[3] = 0;
        } else {
            boxes[2] = minx + maxz * 128 + 1;
            boxes[3] = maxx + maxz * 128 + 1;
        }
    } else {
        boxes[1] = 0;
        boxes[3] = 0;
        if (minz == maxz) {
            boxes[2] = 0;
        } else {
            boxes[2] = minx + maxz * 128 + 1;
        }
    }

    for (i = 0; i < 4; i++) {
        if (vehicle[vehnum].box_nums[i] != boxes[i]) {
            oldbox = vehicle[vehnum].box_nums[i] - 1;
            prev = vehicle[vehnum].prev_links[i];
            next = vehicle[vehnum].next_links[i];
            if (prev == 0) {
                // BUG: without an old box, this writes a 0 in front of the array. VEH_destroy_box_link tests for that
                VEH_box_array[oldbox] = next;
            } else {
                j = (prev - 1) >> 2;
                i1 = (prev - 1) & 3;
                vehicle[j].next_links[i1] = next;
            }
            if (next) {
                j = (next - 1) >> 2;
                i1 = (next - 1) & 3;
                vehicle[j].prev_links[i1] = prev;
            }

            if (boxes[i]) {
                if (VEH_box_array[boxes[i] - 1]) {
                    prev = VEH_box_array[boxes[i] - 1];
                    j = (prev - 1) >> 2;
                    i1 = (prev - 1) & 3;
                    next = vehicle[j].next_links[i1];
                    vehicle[j].next_links[i1] = vehnum * 4 + i + 1;
                    vehicle[vehnum].prev_links[i] = prev;
                    vehicle[vehnum].next_links[i] = next;
                    if (next) {
                        j = (next - 1) >> 2;
                        i1 = (next - 1) & 3;
                        vehicle[j].prev_links[i1] = vehnum * 4 + i + 1;
                    }
                    vehicle[vehnum].box_nums[i] = boxes[i];
                } else {
                    VEH_box_array[boxes[i] - 1] = vehnum * 4 + i + 1;
                    vehicle[vehnum].box_nums[i] = boxes[i];
                    vehicle[vehnum].prev_links[i] = 0;
                    vehicle[vehnum].next_links[i] = 0;
                }
                continue;
            }

            vehicle[vehnum].box_nums[i] = 0;
            vehicle[vehnum].prev_links[i] = 0;
            vehicle[vehnum].next_links[i] = 0;
        }
    }
}

/*
================
VEH_can_create_here

Returns 1 if a car of that type can be put at a point without touching a vehicle of the same box, and 0 if not
or while the player has no control
================
*/
int VEH_can_create_here(NUVEC p, int car_type, float rot)
{
    int xb;
    int zb;
    int box;
    int i;
    int i1;
    float x;
    float z;

    if (no_player_control) {
        return 0;
    }

    x = p.x;
    z = p.z;
    xb = x;
    zb = z;
    xb = (xb >> 5) & 0x7F;
    zb = (zb >> 5) & 0x7F;

    box = xb + zb * 128;

    if (VEH_box_array[box] == 0) {
        return 1;
    }
    i = VEH_box_array[box];
    while (i) {
        i--;
        i1 = i & 3;
        i >>= 2;

        if (CAR_Does_Proposed_New_Car_Intersect_Existing_Car(&vehicle[i], car_type, &p, rot)) {
            return 0;
        }

        i = vehicle[i].next_links[i1];
    }

    return 1;
}

/*
================
VEH_find_along_line

Returns how far a point is along the line from lp1 to lp2, measured from lp1
================
*/
float VEH_find_along_line(NUVEC lp1, NUVEC lp2, NUVEC p)
{
    float dx;
    float dz;
    float sn;
    float cs;
    float z;
    int ang;

    dx = lp1.x - lp2.x;
    dz = lp1.z - lp2.z;

    ang = NuAtan2D(dx, dz);

    dx = lp1.x - p.x;
    dz = lp1.z - p.z;
    sn = SIN16((0x10000 - ang) & 0xFFFF);
    cs = COS16((0x10000 - ang) & 0xFFFF);
    z = -(dx * sn) + dz * cs;

    return z;
}

/*
================
VEH_line_length

Returns the length of a vector
================
*/
float VEH_line_length(float dx, float dy, float dz)
{
    return NuFsqrt(dx * dx + dy * dy + dz * dz);
}

/*
================
VEH_get_spline_number

Takes a road's name apart: the first number in it, the piece (a number behind _ or a letter, a being 0; -1
without one), and the flags behind L or a second _
================
*/
VEH_splinename_struct VEH_get_spline_number(char *name)
{
    unsigned char *bptr;
    int ln;
    int lp;
    int numfnd;
    int number;
    int piece;
    int flags;
    int b;
    int flg;
    VEH_splinename_struct info;

    number = 0;
    numfnd = 0;
    ln = strlen(name);
    bptr = name;

    info.flags = 0;
    flags = 0;

    b = 0;
    for (lp = 0; lp < ln; lp++) {
        if (bptr[b] >= '0' && bptr[b] <= '9') {
            numfnd = 1;
            number *= 10;
            number = number + (bptr[b] - '0');
        } else if (numfnd) {
            break;
        }
        b++;
    }
    info.number = number;

    if (bptr[b] == '_') {
        b++;
        piece = 0;
        while (bptr[b] >= '0' && bptr[b] <= '9') {
            piece *= 10;
            piece = piece + (bptr[b] - '0');
            b++;
        }
    } else {
        if (bptr[b] >= 'a' && bptr[b] <= 'z') {
            piece = bptr[b] - 'a';
        } else if (bptr[b] >= 'A' && bptr[b] <= 'Z') {
            piece = bptr[b] - 'A' + 26;
        } else {
            piece = -1;
        }
        b++;
    }
    info.piece = piece;
    for (lp = b; lp < ln; lp++) {
        flg = bptr[b++];
        if ((flg >= 'a' && flg <= 'z') || (flg >= 'A' && flg <= 'Z') || flg == '_') {
            if (bptr[b] >= '0' && bptr[b] <= '9') {
                number = 0;
                for (lp = b; lp < ln; lp++) {
                    if (bptr[b] >= '0' && bptr[b] <= '9') {
                        number *= 10;
                        number = number + (bptr[b] - '0');
                    } else {
                        break;
                    }
                    b++;
                }
            } else {
                number = 1;
            }
            switch (flg) {
            case 'L':
            case 'l':
                flags = number & 1;
                break;
            case '_':
                flags = number;
                break;
            }
        }
    }
    info.flags = flags;
    return info;
}

/*
================
VEH_find_splines

Collects the roads and the traffic lights of a scene, the splines whose names begin with road and tlig, and
counts the roads' points
================
*/
void VEH_find_splines(NUGSCENE *scene)
{
    VEH_splinename_struct splineinfo;
    char *bptr;
    char *nptr;
    int lp;
    int numsplines;
    int ln;
    int vehspline;
    int numlight_splines;
    char name[256];
    char comp[5];
    int cnt;

    vehspline = 0;
    numlight_splines = 0;
    VEH_numpoints = 0;
    numsplines = scene->numsplines;
    bptr = scene->nametable;

    VEH_temp_spline_data_tlights = NuMemAllocFn(numsplines * sizeof(VEH_temp_spline_struct), "code/veh.c", 790);
    VEH_temp_spline_data = NuMemAllocFn(numsplines * sizeof(VEH_temp_spline_struct), "code/veh.c", 791);

    comp[4] = '\0';

    for (lp = 0; lp < numsplines; lp++) {
        nptr = name;
        ln = 0;
        while (*bptr && ln < 255) {
            *nptr++ = *bptr;
            if (ln < 4) {
                comp[ln] = *bptr;
            }
            ln++;
            bptr++;
        }
        *nptr++ = '\0';
        bptr++;
        if (!strcmp(comp, "road")) {
            VEH_temp_spline_data[vehspline].splineptr = NuSplineFind(scene, name);
            splineinfo = VEH_get_spline_number(name);
            VEH_temp_spline_data[vehspline].number = splineinfo.number;
            VEH_temp_spline_data[vehspline].piece = splineinfo.piece;
            VEH_temp_spline_data[vehspline].flags = splineinfo.flags;
            VEH_temp_spline_data[vehspline].start = VEH_numpoints;

            cnt = VEH_temp_spline_data[vehspline].splineptr->len;

            VEH_numpoints += cnt;

            vehspline++;
        }

        if (!strcmp(comp, "tlig")) {
            VEH_temp_spline_data_tlights[numlight_splines].splineptr = NuSplineFind(scene, name);
            splineinfo = VEH_get_spline_number(name);
            VEH_temp_spline_data_tlights[numlight_splines].number = splineinfo.number;
            VEH_temp_spline_data_tlights[numlight_splines].piece = splineinfo.piece;
            VEH_temp_spline_data_tlights[numlight_splines].flags = splineinfo.flags;
            VEH_temp_spline_data_tlights[numlight_splines].start = VEH_numpoints;

            numlight_splines++;
        }
    }

    VEH_numsplines = vehspline;
    VEH_tlightsplines = numlight_splines;
}

/*
================
VEH_samepoint

Returns 1 if two points are less than 0.01 apart, else 0
================
*/
int VEH_samepoint(NUVEC p1, NUVEC p2)
{
    float l;

    if (p1.x == p2.x && p1.y == p2.y && p1.z == p2.z) {
        return 1;
    }
    l = NuFsqrt((p2.x - p1.x) * (p2.x - p1.x) + (p2.y - p1.y) * (p2.y - p1.y) + (p2.z - p1.z) * (p2.z - p1.z));

    if (l < 0.01f) {
        return 1;
    }

    return 0;
}

/*
================
VEH_load_spline_data

Works out the network of roads from a scene. Each point of a road spline becomes a node with the numbers of
the nodes ahead, to the left and to the right; 0xFFFF stands for none.

Nodes at the same place are joined, so that a road goes on in another or branches off. Lines longer than 512
units get a node in the middle. Each traffic light gets the nodes at its points, and for each of its states a
mask of the nodes that have to stop.
================
*/
int VEH_load_spline_data(char *scene_name)
{
    char *TempBuffer;
    VARIPTR Ptr_to_Buffer;
    NUGSCENE *Char_scene;
    NUGSPLINE *SplineData;
    NUVEC *point;
    NUVEC p0;
    NUVEC p1;
    NUVEC p2;
    VEH_roadpaths *road;
    float l;
    int num_points;
    int basept;
    int baseleft;
    int baseright;
    int splnum;
    int splpiece;
    int i;
    int j;
    int k;
    int m;
    int a;
    int b;
    int c;
    int t;
    char looped;
    int *point_matches;

    TempBuffer = NuMemAllocFn(1000000, "code/veh.c", 885);
    Ptr_to_Buffer.voidptr = TempBuffer;
    // the second argument is the end of the buffer, as nu2's union of pointers
    Char_scene = NuGScnRead(&Ptr_to_Buffer, (VARIPTR) (void *) (TempBuffer + 1000000), scene_name);
    if (!Char_scene) {
        printf("GARY: Unable to load scene %s\n", scene_name);
        NuErrorProlog("code/veh.c", 891)("Dan Error 004");
    }

    VEH_find_splines(Char_scene);
    VEH_roads = NuMemAllocFn(VEH_numpoints * sizeof(VEH_roadpaths), "code/veh.c", 895);

    point_matches = NuMemAllocFn(VEH_numpoints * sizeof(int), "code/veh.c", 898);

    road = VEH_roads;

    // the nodes: each leads to the next one of its road, and to those beside it in the lanes to the left and right
    for (j = 0; j < VEH_numsplines; j++) {
        SplineData = VEH_temp_spline_data[j].splineptr;
        point = (NUVEC *) SplineData->pts;
        num_points = SplineData->len;
        looped = VEH_temp_spline_data[j].flags & 1;

        basept = VEH_temp_spline_data[j].start;
        splpiece = VEH_temp_spline_data[j].piece;
        splnum = VEH_temp_spline_data[j].number;

        baseleft = 0xFFFF;
        baseright = 0xFFFF;

        for (k = 0; k < VEH_numsplines; k++) {
            if (k != j) {
                if (VEH_temp_spline_data[k].number == splnum) {
                    if (VEH_temp_spline_data[k].piece == splpiece + 1) {
                        baseright = VEH_temp_spline_data[k].start - 1;
                    }
                    if (VEH_temp_spline_data[k].piece == splpiece - 1) {
                        baseleft = VEH_temp_spline_data[k].start - 1;
                    }
                }
            }
        }

        p1 = *point;
        point++;
        p0 = p1;
        for (i = 1; i < num_points; i++) {
            p2 = *point;
            point++;

            road->lane = splpiece;
            road->sx = p1.x;
            road->sy = p1.y;
            road->sz = p1.z;
            road->flags = 0;
            road->used = 0;
            road->next = 0xFFFF;
            road->nextl = 0xFFFF;
            road->nextr = 0xFFFF;
            if (i <= num_points - 1) {
                road->next = basept + i;
            }
            if (baseleft != 0xFFFF) {
                road->nextl = baseleft + i;
            }
            if (baseright != 0xFFFF) {
                road->nextr = baseright + i;
            }
            road++;

            p1 = p2;
        }
        if (looped && !VEH_samepoint(p0, p1)) {
            road--;
            road->next = basept + i - 1;
            road++;
            road->lane = splpiece;
            road->sx = p1.x;
            road->sy = p1.y;
            road->sz = p1.z;
            road->flags = 0;
            road->used = 0;
            road->nextl = 0xFFFF;
            road->nextr = 0xFFFF;
            road->next = basept;
            road++;
        } else {
            road->lane = splpiece;
            road->sx = p1.x;
            road->sy = p1.y;
            road->sz = p1.z;
            road->used = 255;
            road->flags = 0;
            road->next = 0xFFFF;
            road->nextl = 0xFFFF;
            road->nextr = 0xFFFF;
            road++;
        }
    }

    // the nodes at the same place: point_matches leads from one to the next and back to the first
    road = VEH_roads;
    for (i = 0; i < VEH_numpoints; i++) {
        point_matches[i] = -1;
    }
    for (i = 0; i < VEH_numpoints; i++) {
        p1.x = road[i].sx;
        p1.y = road[i].sy;
        p1.z = road[i].sz;
        for (j = 0; j < VEH_numpoints; j++) {
            if (i != j) {
                p2.x = road[j].sx;
                p2.y = road[j].sy;
                p2.z = road[j].sz;
                if (VEH_samepoint(p1, p2)) {
                    point_matches[i] = j;
                    break;
                }
            }
        }
    }

    for (i = 0; i < VEH_numpoints; i++) {
        if (point_matches[i] > i) {
            k = i;
            for (j = i + 1; j < VEH_numpoints; j++) {
                if (point_matches[j] == i) {
                    point_matches[j] = k;
                    k = j;
                }
            }
            point_matches[i] = k;
        }
    }

    // where a road ends and another goes on, the node before leads to that one
    for (i = 0; i < VEH_numpoints; i++) {
        if (point_matches[i] >= 0) {
            if (road[i].next == 0xFFFF) {
                if (road[i - 1].next == i) {
                    k = point_matches[i];

                    while (k != i) {
                        if (road[k].next != 0xFFFF) {
                            road[i - 1].next = k;
                            road[i].next = road[k].next;
                            k = i;
                        } else {
                            k = point_matches[k];
                        }
                    }

                    continue;
                }
            }
        }
    }

    // where several roads go on, the others become branches to the left and right
    for (i = 0; i < VEH_numpoints; i++) {
        if (point_matches[i] >= 0 && road[i].next != 0xFFFF) {
            k = point_matches[i];
            while (k != i) {
                if (road[i].nextl != 0xFFFF && road[i].nextr != 0xFFFF) {
                    k = i;
                } else {
                    if (road[k].next != 0xFFFF) {
                        if (road[i].nextl != 0xFFFF) {
                            road[i].nextr = road[k].next;
                        } else {
                            if (road[i].nextr != 0xFFFF) {
                                road[i].nextl = road[k].next;
                            } else {
                                p0.x = road[i].sx;
                                p0.y = road[i].sy;
                                p0.z = road[i].sz;

                                j = road[i].next;
                                p1.x = road[j].sx;
                                p1.y = road[j].sy;
                                p1.z = road[j].sz;

                                // BUG: node k is at the same place as i, so this doesn't tell the side. The node
                                // after k is meant
                                p2.x = road[k].sx;
                                p2.y = road[k].sy;
                                p2.z = road[k].sz;
                                if (insideline(p0.x, p0.z, p1.x, p1.z, p2.x, p2.z)) {
                                    road[i].nextl = road[k].next;
                                } else {
                                    road[i].nextr = road[k].next;
                                }
                            }
                        }
                    }
                }
                if (k != i) {
                    k = point_matches[k];
                }
            }
        }
    }

    // drop what leads to the same node twice, and the nodes that nothing leads to. From here on, point_matches is 1
    // for the nodes in use
    for (i = 0; i < VEH_numpoints; i++) {
        point_matches[i] = 0;
        if (road[i].nextl == road[i].next) {
            road[i].nextl = 0xFFFF;
        }
        if (road[i].nextr == road[i].next) {
            road[i].nextr = 0xFFFF;
        }
        if (road[i].nextr == road[i].nextl) {
            road[i].nextr = 0xFFFF;
        }
    }
    for (i = 0; i < VEH_numpoints; i++) {
        if (road[i].next != 0xFFFF) {
            point_matches[road[i].next] = 1;
        }
        if (road[i].nextl != 0xFFFF) {
            point_matches[road[i].nextl] = 1;
        }
        if (road[i].nextr != 0xFFFF) {
            point_matches[road[i].nextr] = 1;
        }
    }
    for (i = 0; i < VEH_numpoints; i++) {
        if (point_matches[i] == 0) {
            road[i].next = 0xFFFF;
            road[i].nextl = 0xFFFF;
            road[i].nextr = 0xFFFF;
        }
    }

    // divide the lines that are too long, with nodes that are free now. l and VEH_longest_line are squares of lengths
    VEH_longest_line = 0.0f;
    for (i = 0; i < VEH_numpoints; i++) {
        road[i].used = 0;
        if (road[i].next != 0xFFFF) {
            j = road[i].next;
            l = (road[j].sx - road[i].sx) * (road[j].sx - road[i].sx);

            l += (road[j].sz - road[i].sz) * (road[j].sz - road[i].sz);

            if (l > 262144.0f) {
                m = 0;
                for (k = 0; m == 0 && k < VEH_numpoints; k++) {
                    if (k != i && point_matches[k] == 0) {
                        road[k].next = j;
                        road[i].next = k;
                        road[k].lane = 0;
                        road[k].sx = road[i].sx + (road[j].sx - road[i].sx) / 2.0f;
                        road[k].sy = road[i].sy + (road[j].sy - road[i].sy) / 2.0f;
                        road[k].sz = road[i].sz + (road[j].sz - road[i].sz) / 2.0f;
                        point_matches[k] = 1;
                        // BUG: l is a square, so half the length makes a quarter of it. The same twice below
                        l /= 2.0f;
                        m = 1;
                    }
                }
            }
            if (l > VEH_longest_line) {
                VEH_longest_line = l;
            }
        }
        if (road[i].nextr != 0xFFFF) {
            j = road[i].nextr;
            l = (road[j].sx - road[i].sx) * (road[j].sx - road[i].sx);

            l += (road[j].sz - road[i].sz) * (road[j].sz - road[i].sz);
            if (l > 262144.0f) {
                m = 0;
                for (k = 0; m == 0 && k < VEH_numpoints; k++) {
                    if (k != i && point_matches[k] == 0) {
                        road[k].nextr = j;
                        road[i].nextr = k;
                        road[k].lane = 0;
                        road[k].sx = road[i].sx + (road[j].sx - road[i].sx) / 2.0f;
                        road[k].sy = road[i].sy + (road[j].sy - road[i].sy) / 2.0f;
                        road[k].sz = road[i].sz + (road[j].sz - road[i].sz) / 2.0f;
                        point_matches[k] = 1;
                        l /= 2.0f;
                        m = 1;
                    }
                }
            }
            if (l > VEH_longest_line) {
                VEH_longest_line = l;
            }
        }
        if (road[i].nextl != 0xFFFF) {
            j = road[i].nextl;
            l = (road[j].sx - road[i].sx) * (road[j].sx - road[i].sx);

            l += (road[j].sz - road[i].sz) * (road[j].sz - road[i].sz);
            if (l > 262144.0f) {
                m = 0;
                for (k = 0; m == 0 && k < VEH_numpoints; k++) {
                    if (k != i && point_matches[k] == 0) {
                        road[k].nextl = j;
                        road[i].nextl = k;
                        road[k].lane = 0;
                        road[k].sx = road[i].sx + (road[j].sx - road[i].sx) / 2.0f;
                        road[k].sy = road[i].sy + (road[j].sy - road[i].sy) / 2.0f;
                        road[k].sz = road[i].sz + (road[j].sz - road[i].sz) / 2.0f;
                        point_matches[k] = 1;
                        l /= 2.0f;
                        m = 1;
                    }
                }
            }
            if (l > VEH_longest_line) {
                VEH_longest_line = l;
            }
        }
    }
    NuMemFreeFn(VEH_temp_spline_data, "code/veh.c", 1421);

    // number the traffic lights from 10000 on, apart from the numbers in the names
    i = 0;
    for (j = 0; j < VEH_tlightsplines; j++) {
        if (VEH_temp_spline_data_tlights[j].piece == 0) {
            splnum = VEH_temp_spline_data_tlights[j].number;
            VEH_temp_spline_data_tlights[j].number = i + 10000;
            i++;

            for (k = 0; k < VEH_tlightsplines; k++) {
                if (VEH_temp_spline_data_tlights[k].number == splnum) {
                    VEH_temp_spline_data_tlights[k].number = i + 9999;
                }
            }
        }
    }
    VEH_numlights = i;
    if (VEH_numlights) {
        tlights = NuMemAllocFn(VEH_numlights * sizeof(VEH_light_struct), "code/veh.c", 1450);

        // piece 0 of a light has the points of all its nodes
        for (j = 0; j < VEH_tlightsplines; j++) {
            if (VEH_temp_spline_data_tlights[j].piece == 0) {
                i = 0;
                t = VEH_temp_spline_data_tlights[j].number - 10000;
                for (k = 0; k < 16; k++) {
                    tlights[t].road_points[k] = 0xFFFF;
                }

                SplineData = VEH_temp_spline_data_tlights[j].splineptr;
                point = (NUVEC *) SplineData->pts;
                num_points = SplineData->len;
                for (k = 0; k < num_points; k++) {
                    p1 = *point++;
                    for (a = 0; a < VEH_numpoints; a++) {
                        if (VEH_roads[a].next != 0xFFFF) {
                            p2.x = VEH_roads[a].sx;
                            p2.y = VEH_roads[a].sy;
                            p2.z = VEH_roads[a].sz;
                            if (VEH_samepoint(p1, p2)) {
                                tlights[t].road_points[i] = a;
                                i++;
                            }
                        }
                    }
                }
                tlights[t].cur_state = 0;
                tlights[t].num_states = 0;
                tlights[t].timer = 1;
                tlights[t].timer2 = 8;
                tlights[t].timers[0] = 20;
            }
        }

        // each other piece is a state, with the points that have to stop in it
        for (j = 0; j < VEH_tlightsplines; j++) {
            c = VEH_temp_spline_data_tlights[j].piece;
            if (c > 0 && c < 8) {
                i = 0;
                t = VEH_temp_spline_data_tlights[j].number - 10000;

                SplineData = VEH_temp_spline_data_tlights[j].splineptr;
                point = (NUVEC *) SplineData->pts;
                num_points = SplineData->len;
                b = 0;
                for (k = 0; k < num_points; k++) {
                    p1 = *point++;
                    for (a = 0; a < 16; a++) {
                        if (tlights[t].road_points[a] != 0xFFFF) {
                            p2.x = VEH_roads[tlights[t].road_points[a]].sx;
                            p2.y = VEH_roads[tlights[t].road_points[a]].sy;
                            p2.z = VEH_roads[tlights[t].road_points[a]].sz;
                            if (VEH_samepoint(p1, p2)) {
                                b |= 1 << a;
                            }
                        }
                    }
                }
                tlights[t].state[c - 1] = b;
                tlights[t].timers[c - 1] = 20;
                if (tlights[t].num_states < c) {
                    tlights[t].num_states = c;
                }
            }
        }
        // behind each state comes one in which all have to stop
        for (j = 0; j < VEH_numlights; j++) {
            tlights[j].num_states *= 2;
        }
    }
    NuMemFreeFn(VEH_temp_spline_data_tlights, "code/veh.c", 1536);
    NuMemFreeFn(point_matches, "code/veh.c", 1537);
    NuMemFreeFn(TempBuffer, "code/veh.c", 1538);
    NuGScnRemove(Char_scene);

    return 0;
}

/*
================
VEH_getright

Returns the node that a car reaches when it changes to the right: the one ahead of the right neighbour, or the
neighbour itself where it doesn't lead back
================
*/
int VEH_getright(int node)
{
    if (node == VEH_roads[VEH_roads[node].nextr].nextl) {
        return VEH_roads[VEH_roads[node].nextr].next;
    }
    return VEH_roads[node].nextr;
}

/*
================
VEH_getleft

The same as VEH_getright for the left side
================
*/
int VEH_getleft(int node)
{
    if (node == VEH_roads[VEH_roads[node].nextl].nextr) {
        return VEH_roads[VEH_roads[node].nextl].next;
    }
    return VEH_roads[node].nextl;
}

/*
================
VEH_drawlines

Does nothing. It was meant for debugging.
================
*/
void VEH_drawlines(void)
{
    NUVEC p1;    // unused in the original as well: the debug info lists it, and the stack frame has room for it
    NUVEC p2;    // unused as well
    NUVEC p3;    // unused as well
    NUVEC p4;    // unused as well
    NUVEC p5;    // unused as well
}

/*
================
VEH_get_free_car

Returns the number of a free place in VEH_cars, or -1 if there are as many cars as allowed
================
*/
int VEH_get_free_car(void)
{
    int i;
    int j;

    if (VEH_cars_alloced >= VEH_curnumcars) {
        return -1;
    }
    i = VEH_next_free_car;
    if (VEH_cars[i].prim_number == 0) {
        VEH_next_free_car = (i + 1) % 31;
        return i;
    }
    for (j = i; j < 31; j++) {
        if (VEH_cars[j].prim_number == 0) {
            VEH_next_free_car = (j + 1) % 31;
            return j;
        }
    }

    for (j = 0; j < i; j++) {
        if (VEH_cars[j].prim_number == 0) {
            VEH_next_free_car = (j + 1) % 31;
            return j;
        }
    }

    return -1;
}

/*
================
VEH_choose_path

Returns the node that comes after dst for a car that drives from src to dst, or src if the road ends. Mostly
it is the one ahead; one car in 20 turns off if it can, one in 4 of the simple cars (carnum -1). A simple car
prefers nodes that no other has taken.
================
*/
int VEH_choose_path(int src, int dst, int carnum)
{
    int np;
    int cp;
    int t;
    int dp[3];

    np = dst;
    t = 0;
    dp[t] = VEH_roads[np].next;
    if (carnum != -1 || VEH_roads[dp[t]].used == 0) {
        t++;
    }
    if (VEH_roads[np].nextr != 0xFFFF) {
        dp[t] = VEH_getright(np);
        if (carnum != -1 || VEH_roads[dp[t]].used == 0) {
            t++;
        }
    }
    if (VEH_roads[np].nextl != 0xFFFF) {
        dp[t] = VEH_getleft(np);
        if (carnum != -1 || VEH_roads[dp[t]].used == 0) {
            t++;
        }
    }
    cp = dp[0];
    if (carnum == -1) {
        if (t >= 2 && VEH_rand() > 0.75f) {
            cp = dp[1];
            if (t >= 3 && VEH_rand() > 0.5f) {
                cp = dp[2];
            }
        }
    } else {
        if (t >= 2 && VEH_rand() > 0.95f) {
            cp = dp[1];
            if (t >= 3 && VEH_rand() > 0.5f) {
                cp = dp[2];
            }
        }
    }

    if (cp != 0xFFFF) {
        return cp;
    }
    return src;
}

// the kinds of traffic of each level, MISSION_A1_EASY to MISSION_B10_BONUS: pairs of a car's template, TAXI_R (18) to
// YELLOW_BUS (40), and its share of the 128 places in VEH_traffic_cars. -1 ends a row
char VEH_traffic[60][64] = {
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    },
    {
        18, 12, 19, 8, 20, 4, 21, 4, 22, 4, 23, 8, 24, 4, 26, 4, 27, 4, 28, 4, 29, 12, 30, 4, 31, 4, 32, 4, 33, 4,
        34, 4, 35, 8, 36, 4, 37, 4, 38, 4, 39, 4, 40, 4, 37, 4, 30, 4, 31, 4, -1, -1
    }
};

/*
================
VEH_process_primcars

Moves the simple cars along their lines and makes a real vehicle of one that comes near enough to be seen, as
long as the number of cars allows it. In mission B1, easy and hard, there are fewer cars while the player is
beyond z = -1050.
================
*/
void VEH_process_primcars(void)
{
    int c;
    int cp;
    int used;
    int car_type;
    float spd;
    float l;
    float m;
    float dx;
    float dz;
    NUVEC p1;
    NUVEC temp_pos;
    NUVEC temp_rot;
    int ang;
    float start_spd;

    if (current_level == MISSION_B1_EASY || current_level == MISSION_B1_HARD) {
        VEH_desiredcars = VEH_NCARS[VEH_density];
        if (vehicle[0].pos.z < -1050.0f) {
            VEH_desiredcars = 9;
            if (VEH_density) {
                VEH_desiredcars = 6;
            }
        }
    }

    if (VEH_desiredcars != VEH_curnumcars && !(SS_clock & 0x7F)) {
        if (VEH_curnumcars < VEH_desiredcars) {
            VEH_curnumcars++;
        } else {
            VEH_curnumcars--;
        }
    }

    // so the slow change above has no effect
    VEH_curnumcars = VEH_desiredcars;

    cp = VEH_NCARS[VEH_density];
    if (cheats[CHEAT_NO_TRAFFIC].activated == 1) {
        cp = 0;
    }
    if (VEH_curnumcars > cp) {
        VEH_curnumcars = cp;
    }
    if (VEH_curnumcars < 0) {
        VEH_curnumcars = 0;
    }

    for (c = 0; c < 800; c++) {
        if (VEH_primcars[c].main_vehnum == 255) {
            if (!(SS_clock & 0x3F)) {
                VEH_primcars[c].creation_timer--;
            }

            if (VEH_primcars[c].creation_timer < -29) {
                VEH_primcars[c].creation_timer = -20;
            }

            used = VEH_roads[VEH_primcars[c].dst_node].used;
            if (used == 0 || used == c + 1 || used == 0x8000) {
                spd = VEH_primcars[c].spd;
                VEH_primcars[c].linepos += spd;
                if (VEH_primcars[c].linepos < 1.0f) {
                    if (used == 0) {
                        VEH_roads[VEH_primcars[c].dst_node].used = c + 1;
                    }
                } else {
                    cp = VEH_choose_path(VEH_primcars[c].src_node, VEH_primcars[c].dst_node, -1);

                    if (VEH_roads[cp].used) {
                        VEH_primcars[c].linepos = 1.0f;
                    } else {
                        if (used == c + 1) {
                            VEH_roads[VEH_primcars[c].dst_node].used = 0;
                        }
                        VEH_primcars[c].src_node = VEH_primcars[c].dst_node;
                        VEH_primcars[c].linepos = 0.0f;
                        VEH_primcars[c].dst_node = cp;
                        VEH_roads[VEH_primcars[c].dst_node].used = c + 1;
                    }
                }
            }

            cp = VEH_primcars[c].src_node;

            l = (VEH_base.x - VEH_roads[cp].sx) * (VEH_base.x - VEH_roads[cp].sx);

            l += (VEH_base.z - VEH_roads[cp].sz) * (VEH_base.z - VEH_roads[cp].sz);

            if (l - VEH_longest_line < VEH_range_radius_sq) {
                p1.x = VEH_roads[VEH_primcars[c].dst_node].sx - VEH_roads[VEH_primcars[c].src_node].sx;
                p1.y = VEH_roads[VEH_primcars[c].dst_node].sy - VEH_roads[VEH_primcars[c].src_node].sy;
                p1.z = VEH_roads[VEH_primcars[c].dst_node].sz - VEH_roads[VEH_primcars[c].src_node].sz;

                p1.x = VEH_roads[VEH_primcars[c].src_node].sx + p1.x * VEH_primcars[c].linepos;
                p1.y = VEH_roads[VEH_primcars[c].src_node].sy + p1.y * VEH_primcars[c].linepos;
                p1.z = VEH_roads[VEH_primcars[c].src_node].sz + p1.z * VEH_primcars[c].linepos;

                l = (VEH_base.x - p1.x) * (VEH_base.x - p1.x);

                l += (VEH_base.z - p1.z) * (VEH_base.z - p1.z);

                m = VEH_range_radius_sq;
                if (l < m) {
                    if (l > VEH_MIN_RANGESQ) {
                        dx = p1.x - VEH_cam.x;

                        dz = p1.z - VEH_cam.z;

                        ang = abs((int) ((NuAtan2D(dx, dz) & 0xFFFF) - VEH_camrot.y));
                        if (ang > 0x7FFF) {
                            ang = 0x10000 - ang;
                        }
                        if (ang > VEH_viewcone_fov) {
                            m = VEH_MIN_RANGESQ;
                        }
                    }
                }

                // bit 0 of vis_state: it is within range, and nothing more is tried until it has been out of it. The
                // bits above are its lives
                if (l < m) {
                    if (VEH_primcars[c].creation_timer > 0) {
                        VEH_primcars[c].vis_state |= 1;
                    }
                    if (!(VEH_primcars[c].vis_state & 1)) {
                        VEH_primcars[c].vis_state |= 1;
                        if (VEH_cars_alloced < VEH_curnumcars) {
                            car_type = VEH_traffic_cars[VEH_primcars[c].car_type & 0x7F];

                            dx = VEH_roads[VEH_primcars[c].dst_node].sx - VEH_roads[VEH_primcars[c].src_node].sx;
                            dz = VEH_roads[VEH_primcars[c].dst_node].sz - VEH_roads[VEH_primcars[c].src_node].sz;
                            temp_rot.y = (NuAtan2D(dx, dz) - 0x8000) & 0xFFFF;

                            if (VEH_can_create_here(p1, car_type, temp_rot.y)) {
                                cp = VEH_get_free_car();
                                if (cp >= 0) {
                                    VEH_cars_alloced++;
                                    VEH_primcars[c].creation_timer = 0;
                                    p1.y = VEH_roads[VEH_primcars[c].dst_node].sy
                                            - VEH_roads[VEH_primcars[c].src_node].sy;
                                    p1.y = VEH_roads[VEH_primcars[c].src_node].sy + p1.y * VEH_primcars[c].linepos;
                                    p1.y += 3.0f;
                                    VEH_primcars[c].main_vehnum = cp;
                                    VEH_cars[cp].prim_number = c + 1;
                                    VEH_cars[cp].keep_timer = 60;
                                    VEH_cars[cp].vx = VEH_roads[VEH_primcars[c].dst_node].sx
                                            - VEH_roads[VEH_primcars[c].src_node].sx;
                                    VEH_cars[cp].vy = VEH_roads[VEH_primcars[c].dst_node].sy
                                            - VEH_roads[VEH_primcars[c].src_node].sy;
                                    VEH_cars[cp].vz = VEH_roads[VEH_primcars[c].dst_node].sz
                                            - VEH_roads[VEH_primcars[c].src_node].sz;
                                    VEH_cars[cp].sx = VEH_roads[VEH_primcars[c].src_node].sx;
                                    VEH_cars[cp].sy = VEH_roads[VEH_primcars[c].src_node].sy;
                                    VEH_cars[cp].sz = VEH_roads[VEH_primcars[c].src_node].sz;
                                    VEH_cars[cp].linepos = VEH_primcars[c].linepos;
                                    VEH_cars[cp].line_length =
                                            VEH_line_length(VEH_cars[cp].vx, VEH_cars[cp].vy, VEH_cars[cp].vz);

                                    VEH_cars[cp].carspd = VEH_speed;

                                    if (VEH_roads[VEH_primcars[c].src_node].lane) {
                                        VEH_cars[cp].carspd *= (VEH_roads[VEH_primcars[c].src_node].lane + 4) / 4.0f;
                                    }

                                    if (cheats[CHEAT_ALL_OTHER_CARS_SLOWER].activated == 1) {
                                        VEH_cars[cp].carspd *= 0.8f;
                                    }
                                    if (cheats[CHEAT_ALL_OTHER_CARS_FASTER].activated == 1) {
                                        VEH_cars[cp].carspd *= 1.25f;
                                    }

                                    VEH_cars[cp].last_thrust = 0.0f;
                                    VEH_cars[cp].stopping = 0;

                                    VEH_cars[cp].chosen_point =
                                            VEH_choose_path(VEH_primcars[c].src_node, VEH_primcars[c].dst_node, cp);

                                    // the cars of the traffic are vehicle[18] to vehicle[48]
                                    used = cp + 18;

                                    temp_pos.x = p1.x;

                                    temp_pos.y = p1.y;
                                    temp_pos.z = p1.z;

                                    temp_rot.x = 0.0f;
                                    temp_rot.z = 0.0f;

                                    start_spd = VEH_speed;
                                    if (VEH_roads[VEH_primcars[c].dst_node].flags & 1) {
                                        start_spd = 0.0f;
                                    }

                                    CAR_Init_A_Vehicle_Structure(&vehicle[used], car_type, &temp_pos, &temp_rot,
                                            start_spd);
                                    vehicle[used].lives = VEH_primcars[c].vis_state >> 1;
                                    vehicle[used].damaged = 0;
                                    vehicle[used].all_damage = 0;

                                    vehicle[used].shadow = 0;
                                    vehicle[used].environment_mapping = 0;
                                    vehicle[used].high_poly = 0;
                                    vehicle[used].separate_wheels = 0;

                                    vehicle[used].grade_of_physics = 1;

                                    vehicle[used].flashing = 0;
                                    VEH_update_box_links(used, 12);

                                    m = (VEH_base.x - vehicle[used].pos.x) * (VEH_base.x - vehicle[used].pos.x);

                                    m += (VEH_base.z - vehicle[used].pos.z) * (VEH_base.z - vehicle[used].pos.z);

                                    vehicle[used].sortpos = VEH_add_to_sort(used, m);

                                    used = VEH_roads[VEH_primcars[c].dst_node].used;
                                    if (used == c + 1) {
                                        VEH_roads[VEH_primcars[c].dst_node].used = 0;
                                    }
                                }
                            }
                        }
                    }
                } else {
                    VEH_primcars[c].vis_state &= ~1;
                }
            } else {
                VEH_primcars[c].vis_state &= ~1;
            }
        } else {
            VEH_primcars[c].vis_state &= ~1;
        }
    }
}

/*
================
VEH_proc_trafficlights

Switches a traffic light, each in its turn within 32 frames. Between two states all its roads have to stop for
a while.
================
*/
void VEH_proc_trafficlights(void)
{
    int i;
    int j;
    int k;
    int step;
    int flags;
    unsigned short mask;

    step = (VEH_numlights >> 5) + 1;

    j = (SS_clock & 0x1F) * step;

    if (j >= VEH_numlights) {
        return;
    }
    if (j + step > VEH_numlights) {
        step = VEH_numlights - j;
    }
    // BUG: j doesn't change in the loop. From 32 lights on, the same one is processed several times, and others never
    for (i = 0; i < step; i++) {
        tlights[j].timer--;
        if (tlights[j].timer == 0) {
            tlights[j].cur_state++;
            if (tlights[j].cur_state == tlights[j].num_states) {
                tlights[j].cur_state = 0;
            }

            if (tlights[j].cur_state & 1) {
                tlights[j].timer = tlights[j].timer2;
                mask = 0xFFFF;
            } else {
                tlights[j].timer = tlights[j].timers[tlights[j].cur_state / 2];
                mask = tlights[j].state[tlights[j].cur_state / 2];
            }

            k = 0;
            while (k < 16 && tlights[j].road_points[k] != 0xFFFF) {
                flags = VEH_roads[tlights[j].road_points[k]].flags;
                flags &= 0xFFFFFFFE;
                flags |= mask & 1;
                VEH_roads[tlights[j].road_points[k]].flags = flags;
                mask >>= 1;
                k++;
            }
        }
    }
}

/*
================
VEH_process

Moves the traffic lights and, when the mission has traffic, the simple cars
================
*/
void VEH_process(void)
{
    VEH_proc_trafficlights();

    if (VEH_disabled == 0) {
        VEH_process_primcars();
    }
}

/*
================
VEH_init

Starts the effects and the rockets
================
*/
void VEH_init(void)
{
    EFFECTS_init();

    ROCKET_init();
}

/*
================
VEH_main

Runs the traffic for one frame, with the player and the camera where they are now
================
*/
void VEH_main(void)
{
    VEH_base.x = vehicle[0].pos.x;
    VEH_base.y = vehicle[0].pos.y;
    VEH_base.z = vehicle[0].pos.z;

    VEH_cam.x = camera_1.pos.x;
    VEH_cam.y = camera_1.pos.y;
    VEH_cam.z = camera_1.pos.z;
    VEH_camrot.y = camera_1.rot.y;

    VEH_process();
}

/*
================
VEH_release

Forgets the network of roads and the traffic lights. Their memory is freed elsewhere.
================
*/
void VEH_release(void)
{
    if (VEH_disabled) {
        return;
    }
    if (tlights) {
        tlights = NULL;
        VEH_numlights = 0;
    }
    if (VEH_roads) {
        VEH_roads = NULL;
        VEH_numpoints = 0;
    }
}

/*
================
VEH_reset_primcar

Puts a simple car at the start of a line. The cars are spread evenly over the nodes, and offset moves them on
by some places.
================
*/
void VEH_reset_primcar(int i, int offset)
{
    if (VEH_roads[VEH_primcars[i].dst_node].used == i + 1) {
        VEH_roads[VEH_primcars[i].dst_node].used = 0;
    }

    VEH_primcars[i].spd = 0.01f;
    VEH_primcars[i].linepos = 0.0f;
    VEH_primcars[i].src_node = (i + offset) * VEH_numpoints / 800 % VEH_numpoints;
    VEH_primcars[i].dst_node = VEH_roads[VEH_primcars[i].src_node].next;
    while (VEH_primcars[i].dst_node == 0xFFFF) {
        VEH_primcars[i].src_node = (VEH_primcars[i].src_node + 1) % VEH_numpoints;
        VEH_primcars[i].dst_node = VEH_roads[VEH_primcars[i].src_node].next;
    }
    VEH_roads[VEH_primcars[i].dst_node].used = i + 1;
}

/*
================
VEH_init_prim

Puts all simple cars on the roads, and fills VEH_traffic_cars with the level's types of cars, each as often as
VEH_traffic says, in random order.
================
*/
void VEH_init_prim(void)
{
    int i;
    int j;
    int k;
    int l;
    int m;

    for (i = 0; i < 800; i++) {
        memset(&VEH_primcars[i], 0, sizeof(VEH_primcars[i]));
        VEH_reset_primcar(i, 0);
        VEH_primcars[i].main_vehnum = 255;
        VEH_primcars[i].car_type = i % 256;
        VEH_primcars[i].creation_timer = 0;
        VEH_primcars[i].vis_state = 13;
    }

    j = 0;
    m = 0;
    while (VEH_traffic[current_level][j] != -1 && m < 128) {
        k = VEH_traffic[current_level][j++];
        l = VEH_traffic[current_level][j++];
        while (l && m < 128) {
            VEH_traffic_cars[m++] = k;
            l--;
        }
    }

    for (i = 0; i < 128; i++) {
        j = (int) (SSRandFloat() * 128.0f) & 0x7F;
        k = VEH_traffic_cars[j];
        VEH_traffic_cars[j] = VEH_traffic_cars[i];
        VEH_traffic_cars[i] = k;
    }
}

/*
================
VEH_reset_stuff

Clears the vehicles, the boxes and the lists for a new mission, and sets how far from the player cars appear
and disappear
================
*/
void VEH_reset_stuff(void)
{
    int i;

    EFFECTS_reset();
    ROCKET_reset();

    VEH_rprim = 0;

    VEH_MIN_RANGE = 100.0f;
    VEH_RANGE_MIN = 480.0f;
    VEH_RANGE_MAX = 512.0f;
    switch (VEH_density) {
    case HEAVY_TRAFFIC:
    default:
        VEH_viewcone_fov = 0x2000;
        VEH_MIN_RANGE = 100.0f;
        VEH_RANGE_MIN = 480.0f;
        VEH_RANGE_MAX = 512.0f;
        break;
    case MEDIUM_TRAFFIC:
        VEH_viewcone_fov = 0x2000;
        VEH_MIN_RANGE = 800.0f;
        VEH_RANGE_MIN = 800.0f;
        VEH_RANGE_MAX = 800.0f;
        break;
    case LIGHT_TRAFFIC:
        VEH_viewcone_fov = 0x4000;
        VEH_MIN_RANGE = 800.0f;
        VEH_RANGE_MIN = 800.0f;
        VEH_RANGE_MAX = 800.0f;
        break;
    case VERYLIGHT_TRAFFIC:
        VEH_viewcone_fov = 0x4000;
        VEH_MIN_RANGE = 800.0f;
        VEH_RANGE_MIN = 800.0f;
        VEH_RANGE_MAX = 800.0f;
        break;
    case NO_TRAFFIC:
        VEH_viewcone_fov = 0x4000;
        VEH_MIN_RANGE = 800.0f;
        VEH_RANGE_MIN = 800.0f;
        VEH_RANGE_MAX = 800.0f;
        break;
    }

    VEH_MIN_RANGESQ = VEH_MIN_RANGE * VEH_MIN_RANGE;

    for (i = 0; i < 16384; i++) {
        VEH_box_array[i] = 0;
    }
    VEH_curnumcars = 0;
    VEH_desiredcars = VEH_NCARS[VEH_density];

    VEH_next_free_car = 0;
    VEH_cars_alloced = 0;
    VEH_range_radius = VEH_RANGE_MIN;
    VEH_range_radius_sq = VEH_range_radius * VEH_range_radius;
    VEH_range_radius_sq2 = (VEH_range_radius + 1.0f) * (VEH_range_radius + 1.0f);

    for (i = 0; i < 54; i++) {
        memset(&vehicle[i], 0, sizeof(vehicle[i]));
        vehicle[i].sortpos = -1;

        VEH_sorted[i].dist = 0.0f;
        VEH_sorted[i].id = -1;
    }

    VEH_sorted[54].id = -1;

    if (VEH_disabled) {
        return;
    }

    for (i = 0; i < 31; i++) {
        memset(&VEH_cars[i], 0, sizeof(VEH_cars[i]));
    }

    if (VEH_roads) {
        for (i = 0; i < VEH_numpoints; i++) {
            VEH_roads[i].used = 0;
            VEH_roads[i].flags = 0;
        }

        for (i = 0; i < VEH_numlights; i++) {
            tlights[i].cur_state = 0;
            tlights[i].timer = 1;
        }
        VEH_init_prim();
    }
}

/*
================
VEH_init_defaults

Sets the numbers of cars for each density to those of the game
================
*/
void VEH_init_defaults(void)
{
    memcpy(VEH_NCARS, VEH_NCARS_DEFAULT, sizeof(VEH_NCARS));
    memcpy(VEH_NCARS_MAX, VEH_NCARS_MAX_DEFAULT, sizeof(VEH_NCARS_MAX));
    memcpy(VEH_NCARS_MIN, VEH_NCARS_MIN_DEFAULT, sizeof(VEH_NCARS_MIN));
}

/*
================
VEH_load

Loads the mission's network of roads from its .veh file. If that is missing or of another version than 1008,
it is worked out from the scene and saved. A mission without a name for it has no traffic.
================
*/
void VEH_load(void)
{
    NUFILE file;
    unsigned char *bptr;
    int length;
    char fname[64];
    int i;

    VEH_roads = NULL;
    tlights = NULL;

    if (demo_mode) {
        if (demo_mode == 1) {
            REPLAY_load_data_for_demo();
        }
        stored_rand = replay_rand;
    }

    NuStrCpy(fname, (char *) filenames[1]);
    VEH_disabled = 0;
    if (!strlen(fname)) {
        VEH_disabled = 1;
    }

    VEH_reset_stuff();
    if (VEH_disabled) {
        return;
    }

    NuStrCat(fname, ".veh");
    file = NuFileOpen(fname, NUFILE_READ);

    if (file) {
        bptr = (unsigned char *) &VEH_outputfile;
        length = sizeof(VEH_outputfile);
        NuFileRead(file, bptr, length);
    }

    // BUG: when the file is missing, the version of the level before is still there
    if (VEH_outputfile.version == 1008) {
        VEH_numpoints = VEH_outputfile.veh_numpoints;
        VEH_longest_line = VEH_outputfile.veh_longest_line;
        VEH_numlights = VEH_outputfile.veh_numlights;

        if (VEH_numpoints) {
            VEH_roads = (VEH_roadpaths *) ALLOC_mem(VEH_numpoints * sizeof(VEH_roadpaths));
            bptr = (unsigned char *) VEH_roads;
            length = VEH_numpoints * sizeof(VEH_roadpaths);
            NuFileRead(file, bptr, length);
        }
        if (VEH_numlights) {
            tlights = (VEH_light_struct *) ALLOC_mem(VEH_numlights * sizeof(VEH_light_struct));
            bptr = (unsigned char *) tlights;
            length = VEH_numlights * sizeof(VEH_light_struct);
            NuFileRead(file, bptr, length);
        }
        NuFileClose(file);
    } else {
        if (file) {
            NuFileClose(file);
        }

        NuStrCpy(fname, (char *) filenames[1]);
        NuStrCat(fname, ".gsc");
        VEH_load_spline_data(fname);

        VEH_save_data();
    }

    for (i = 0; i < VEH_numpoints; i++) {
        // nothing in this loop in the release
    }

    VEH_reset_stuff();
}

/*
================
VEH_proc_visible_cars

Drives the real vehicles of the traffic: steers them to the next node, brakes for red lights, bends and
vehicles ahead, and takes away those that are too far off, out of sight or destroyed. The radius in which cars
exist grows and shrinks with their number.

The bits of stopping: 1 a vehicle ahead, 2 a red light at the next node, 4 the car has come to that light.
================
*/
void VEH_proc_visible_cars(void)
{
    int i;
    int j;
    int k;
    int bx;
    int bz;
    int car;
    int exit;
    NUVEC p1;
    NUVEC p2;
    NUVEC p3;
    NUVEC p4;
    NUVEC p6;
    int angle;
    int steering;
    int steering_max;
    int lx1a;
    int lx1b;
    int lz1a;
    int lz1b;
    int lx2a;
    int lx2b;
    int lz2a;
    int lz2b;
    int lc;
    int stopping;
    float old_l;
    float l;
    float ld;
    float m;
    float mm;
    float n;
    float dl;
    float fd;
    float dx;
    float dz;
    float zd;
    int ang;
    float thrust;
    float spd;
    float p1x;
    float p1z;

    lx1a = 0;
    lx1b = 0;
    lz1a = 0;
    lz1b = 0;
    lx2a = 0;
    lx2b = 0;
    lz2a = 0;
    lz2b = 0;

    VEH_update_box_links(0, 12);
    VEH_update_box_links(1, 12);
    if (moveallowed) {
        ROCKET_move();
    }

    if (VEH_disabled) {
        return;
    }

    // one simple car a frame gets a new place if it is out of range
    VEH_rprim = (VEH_rprim + 1) % 800;
    if (VEH_primcars[VEH_rprim].main_vehnum == 255) {
        p1x = VEH_roads[VEH_primcars[VEH_rprim].dst_node].sx - VEH_roads[VEH_primcars[VEH_rprim].src_node].sx;
        p1z = VEH_roads[VEH_primcars[VEH_rprim].dst_node].sz - VEH_roads[VEH_primcars[VEH_rprim].src_node].sz;

        p1x = VEH_roads[VEH_primcars[VEH_rprim].src_node].sx + p1x * VEH_primcars[VEH_rprim].linepos;
        p1z = VEH_roads[VEH_primcars[VEH_rprim].src_node].sz + p1z * VEH_primcars[VEH_rprim].linepos;

        l = (VEH_base.x - p1x) * (VEH_base.x - p1x);
        l += (VEH_base.z - p1z) * (VEH_base.z - p1z);

        if (l > VEH_range_radius_sq) {
            VEH_reset_primcar(VEH_rprim, SS_clock >> 6);
            VEH_primcars[VEH_rprim].vis_state = 15;    // seven lives, though six is the most elsewhere
        }
    }

    if (VEH_cars_alloced < VEH_NCARS_MIN[VEH_density]) {
        VEH_range_radius += 1.0f;
        if (VEH_range_radius > VEH_RANGE_MAX) {
            VEH_range_radius = VEH_RANGE_MAX;
        }
    } else if (VEH_cars_alloced > VEH_NCARS_MAX[VEH_density] || VEH_cars_alloced > VEH_curnumcars) {
        VEH_range_radius -= 1.0f;
        if (VEH_range_radius < VEH_RANGE_MIN) {
            VEH_range_radius = VEH_RANGE_MIN;
        }
    }
    VEH_range_radius_sq = VEH_range_radius * VEH_range_radius;
    VEH_range_radius_sq2 = (VEH_range_radius + 1.0f) * (VEH_range_radius + 1.0f);

    for (i = 18, j = 0; j < 31; i++, j++) {
        if (VEH_cars[j].prim_number) {
            // its line goes from p1 to p2. l is the part of it that lies behind the car, ld the way that is left
            p3.x = vehicle[i].pos.x;
            p3.y = vehicle[i].pos.y;
            p3.z = vehicle[i].pos.z;

            p1.x = VEH_cars[j].sx;
            p1.y = VEH_cars[j].sy;
            p1.z = VEH_cars[j].sz;
            p2.x = p1.x + VEH_cars[j].vx;
            p2.y = p1.y + VEH_cars[j].vy;
            p2.z = p1.z + VEH_cars[j].vz;

            old_l = VEH_cars[j].linepos;
            ld = VEH_find_along_line(p1, p2, p3);
            l = ld / VEH_cars[j].line_length;
            ld = VEH_cars[j].line_length - ld;
            VEH_cars[j].linepos = l;

            m = (VEH_base.x - p3.x) * (VEH_base.x - p3.x);

            m += (VEH_base.z - p3.z) * (VEH_base.z - p3.z);
            mm = m;

            // the damage: without lives it flashes for a while, then it disappears
            if (vehicle[i].flashing == 0) {
                if (vehicle[i].over_water && vehicle[i].pos.y < world_base_y) {
                    vehicle[i].lives = 0;
                }

                if (vehicle[i].all_damage > 20 && vehicle[i].lives) {
                    vehicle[i].all_damage = 0;
                    vehicle[i].lives--;
                }

                if (vehicle[i].lives == 0) {
                    if (current_level % 3 == 1) {
                        vehicle[i].flashing = 60;
                    } else {
                        vehicle[i].flashing = 120;
                    }
                }
            }

            if (vehicle[i].flashing) {
                vehicle[i].flashing--;
                if (vehicle[i].flashing == 0) {
                    m = VEH_range_radius_sq2 + 1.0f;
                    k = VEH_cars[j].prim_number - 1;
                    VEH_primcars[k].vis_state &= 1;
                    VEH_primcars[k].creation_timer = 127;
                }
            }

            // how far away it may be; less when the camera doesn't see it
            n = VEH_range_radius_sq2;
            if (m < n && m > VEH_MIN_RANGESQ) {
                dx = p3.x - VEH_cam.x;

                dz = p3.z - VEH_cam.z;
                ang = abs((int) ((NuAtan2D(dx, dz) & 0xFFFF) - VEH_camrot.y));
                if (ang > 0x7FFF) {
                    ang = 0x10000 - ang;
                }
                if (ang > VEH_viewcone_fov) {
                    n = VEH_MIN_RANGESQ;
                }
            }

            if (VEH_cars[j].keep_timer) {
                VEH_cars[j].keep_timer--;
                m = 0.0f;
            }

            if (no_player_control) {
                m = 0.0f;
            }

            // too far: it becomes a simple car again
            if (m > n) {
                if (l < 0.0f) {
                    l = 0.0f;
                }
                if (l > 1.0f) {
                    l = 1.0f;
                }
                k = VEH_cars[j].prim_number - 1;
                VEH_primcars[k].main_vehnum = 255;
                VEH_primcars[k].linepos = l;
                VEH_cars[j].prim_number = 0;
                VEH_cars_alloced--;

                VEH_destroy_box_link(i);

                VEH_remove_from_sort(i);
                // BUG: this clears only the lowest bit of the old number of lives. VEH_destroy_visible_cars clears all
                VEH_primcars[k].vis_state &= ~2;
                VEH_primcars[k].vis_state |= vehicle[i].lives << 1;
            } else {
                VEH_update_box_links(i, 12);

                VEH_update_sort_pos(vehicle[i].sortpos, mm);

                dl = (l - old_l) * VEH_cars[j].line_length;

                // near the end of the line, the next one begins, unless the light is red
                k = VEH_cars[j].prim_number - 1;
                if (ld < 12.0f && !(VEH_roads[VEH_primcars[k].dst_node].flags & 1)) {
                    VEH_cars[j].sx = p2.x;
                    VEH_cars[j].sy = p2.y;
                    VEH_cars[j].sz = p2.z;

                    VEH_primcars[k].src_node = VEH_primcars[k].dst_node;
                    VEH_primcars[k].dst_node = VEH_cars[j].chosen_point;

                    VEH_cars[j].chosen_point = VEH_choose_path(VEH_primcars[k].src_node, VEH_primcars[k].dst_node, j);
                    VEH_cars[j].vx = VEH_roads[VEH_primcars[k].dst_node].sx - p2.x;
                    VEH_cars[j].vy = VEH_roads[VEH_primcars[k].dst_node].sy - p2.y;
                    VEH_cars[j].vz = VEH_roads[VEH_primcars[k].dst_node].sz - p2.z;
                    VEH_cars[j].line_length = VEH_line_length(VEH_cars[j].vx, VEH_cars[j].vy, VEH_cars[j].vz);
                    VEH_cars[j].linepos = 0.0f;
                    old_l = 0.0f;
                    l = 0.0f;

                    dx = VEH_cars[j].vx;
                    dz = VEH_cars[j].vz;
                    steering = (NuAtan2D(dx, dz) + 0x8000) & 0xFFFF;

                    dx = VEH_roads[VEH_cars[j].chosen_point].sx - (p2.x + VEH_cars[j].vx);
                    dz = VEH_roads[VEH_cars[j].chosen_point].sz - (p2.z + VEH_cars[j].vz);
                    angle = (NuAtan2D(dx, dz) + 0x8000) & 0xFFFF;
                    angle -= steering;

                    if (angle < 0) {
                        angle = -angle;
                    }
                    VEH_cars[j].next_node_angle = angle;

                    // set, then flipped: this clears the bits, here and below
                    VEH_cars[j].stopping |= 6;
                    VEH_cars[j].stopping ^= 6;
                } else if (ld < 12.0f && (VEH_cars[j].stopping & 2)) {
                    VEH_cars[j].stopping |= 4;
                } else {
                    VEH_cars[j].stopping |= 4;
                    VEH_cars[j].stopping ^= 4;
                }

                // every eighth frame: is there a vehicle ahead? It has to be in the box at p4, nearer than fd to p4,
                // and in the strip of 8 to both sides
                if (!((SS_clock + j) & 7)) {
                    lc = 0;
                    steering = ((int) vehicle[i].rot.y + 0x8000) & 0xFFFF;

                    dl = (l - old_l) * VEH_cars[j].line_length;
                    if (dl < 0.0f) {
                        dl = 0.0f;
                    }
                    fd = dl * 20.0f + 12.0f;

                    p4.y = p3.y;
                    p4.x = p3.x + SIN16(steering) * fd;
                    p4.z = p3.z + COS16(steering) * fd;

                    bx = ((int) p4.x >> 5) & 0x7F;
                    bz = ((int) p4.z >> 5) & 0x7F;
                    car = bx + bz * 128;
                    exit = 0;

                    if (VEH_box_array[car]) {
                        car = VEH_box_array[car];
                        while (car && exit == 0) {
                            bx = car - 1;
                            car = bx >> 2;
                            bx &= 3;

                            if (car != i && vehicle[car].ctemplate != &car_template[BOX_CAR]) {
                                dl = (vehicle[car].pos.x - p4.x) * (vehicle[car].pos.x - p4.x);
                                dl += (vehicle[car].pos.z - p4.z) * (vehicle[car].pos.z - p4.z);
                                if (fd * fd > dl) {
                                    if (lc == 0) {
                                        lx1a = p3.x + SIN16((steering + 0x4000) & 0xFFFF) * 8.0f;
                                        lz1a = p3.z + COS16((steering + 0x4000) & 0xFFFF) * 8.0f;
                                        lx1b = p4.x + lx1a - p3.x;
                                        lz1b = p4.z + lz1a - p3.z;

                                        lx2a = p3.x + SIN16((steering - 0x4000) & 0xFFFF) * 8.0f;
                                        lz2a = p3.z + COS16((steering - 0x4000) & 0xFFFF) * 8.0f;
                                        lx2b = p4.x + lx2a - p3.x;
                                        lz2b = p4.z + lz2a - p3.z;
                                        lc = 1;
                                    }

                                    if (insideline(vehicle[car].pos.x, vehicle[car].pos.z, lx1a, lz1a, lx1b, lz1b)) {
                                        if (!insideline(vehicle[car].pos.x, vehicle[car].pos.z, lx2a, lz2a, lx2b,
                                                lz2b)) {
                                            if (abs((int) (p3.y - vehicle[car].pos.y)) < 8.0f) {
                                                VEH_cars[j].stop_pt = &vehicle[car].pos;
                                                exit = 1;
                                            }
                                        }
                                    }
                                }
                            }

                            car = vehicle[car].next_links[bx];
                        }
                    }

                    if (exit) {
                        VEH_cars[j].stopping |= 1;
                    } else {
                        VEH_cars[j].stopping |= 1;
                        VEH_cars[j].stopping ^= 1;
                    }
                }

                // the last 50 before the node: brake for a red light, and drive slower the sharper the bend is
                k = VEH_cars[j].prim_number - 1;
                if (ld > 50.0f) {
                    spd = VEH_cars[j].carspd;
                    if (!(VEH_roads[VEH_primcars[k].dst_node].flags & 1)) {
                        VEH_cars[j].stopping |= 2;
                        VEH_cars[j].stopping ^= 2;
                    }
                } else {
                    spd = VEH_cars[j].carspd;
                    if (VEH_roads[VEH_primcars[k].dst_node].flags & 1) {
                        VEH_cars[j].stopping |= 2;
                        VEH_cars[j].stop_pt = (NUVEC *) &VEH_roads[VEH_primcars[k].dst_node].sx;
                    } else {
                        VEH_cars[j].stopping |= 2;
                        VEH_cars[j].stopping ^= 2;
                    }
                    if (ld < 0.1) {
                        ld = 0.1f;
                    }
                    dx = VEH_cars[j].next_node_angle / ld;

                    if (dx > 400.0f) {
                        dx = 400.0f;
                    }
                    if (dx < 100.0f) {
                        dx = 0.0f;
                    }
                    dx = dx * spd / 1100.0f;
                    spd -= dx;
                }

                stopping = VEH_cars[j].stopping;

                dl = (l - old_l) * VEH_cars[j].line_length;
                thrust = VEH_cars[j].last_thrust;

                if (stopping) {
                    thrust = 0.0f;

                    if (stopping & 4) {
                        // BUG: vehicle[i] is meant
                        vehicle[j].handbrake = 1.0f;
                    } else {
                        p6 = *VEH_cars[j].stop_pt;
                        p6.x -= vehicle[i].pos.x;
                        p6.z -= vehicle[i].pos.z;
                        zd = p6.x * p6.x + p6.z * p6.z;

                        if (zd < 1024.0f) {
                            if (zd < 64.0f) {
                                zd = 0.0f;
                            }
                            zd = (1024.0f - zd) / 1024.0f;

                            vehicle[i].handbrake = zd;
                        } else if (zd < 65536.0f) {
                            if (stopping & 2) {
                                vehicle[i].handbrake = 0.3f;
                            } else {
                                vehicle[i].handbrake = 0.2f;
                            }
                        } else {
                            if (stopping & 2) {
                                vehicle[i].handbrake = 0.15f;
                            } else {
                                vehicle[i].handbrake = 0.1f;
                            }
                        }
                    }
                } else {
                    vehicle[i].handbrake = 0.0f;

                    if (dl > spd) {
                        thrust = 0.0f;
                    } else {
                        thrust = (spd - dl) * 24.0f;
                    }

                    if (thrust > vehicle[i].ctemplate->CONSTANT_CAR_THRUST) {
                        thrust = vehicle[i].ctemplate->CONSTANT_CAR_THRUST;
                    }
                    if (-vehicle[i].ctemplate->CONSTANT_CAR_THRUST > thrust) {
                        thrust = -vehicle[i].ctemplate->CONSTANT_CAR_THRUST;
                    }
                }

                vehicle[i].car_thrust = thrust;
                VEH_cars[j].last_thrust = thrust;

                // steer to the end of the line
                steering_max = vehicle[i].ctemplate->MAX_STEERING * 2.0f;

                dx = p2.x - p3.x;
                dz = p2.z - p3.z;

                angle = (NuAtan2D(dx, dz) + 0x8000) & 0xFFFF;
                steering = (int) vehicle[i].rot.y & 0xFFFF;
                steering = angle - steering;
                if (steering > 0x7FFF) {
                    steering -= 0x10000;
                }
                if (steering < -0x7FFF) {
                    steering += 0x10000;
                }
                if (-steering_max > steering) {
                    steering = -steering_max;
                }
                if (steering > steering_max) {
                    steering = steering_max;
                }
                vehicle[i].steering_amount = steering;

                CAR_Calculate_Car_Forces_And_Position_Wheels(&vehicle[i]);

                CAR_Set_Car_Euler_Rotation_From_Matrix(&vehicle[i]);
            }
        }
    }
}

char VEH_phystab[] = { 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4 };

float veh_mod = 0.005f;

/*
================
VEH_draw_visible_cars

Draws the vehicles in the camera's view, the nearest first. Only the first four get a shadow and the detailed
model, the first two reflections, and the first six wheels of their own and effects.
================
*/
void VEH_draw_visible_cars(NUVEC *lightdir)
{
    int i;
    int j;
    int sh;
    int env;
    int hp;
    int wh;
    int id;
    float dx;
    float dz;
    int ang;
    int display;
    char phys;
    char shad;
    char emap;
    char highp;
    char sepw;

    if (nodraw == 0) {
        EFFECTS_render();
    }
    CAR_Set_Car_Euler_Rotation_From_Matrix(vehicle);
    if (vehicle[0].speed <= 1.75 && nodraw == 0) {
        EFFECTS_exhaust(0);
    }

    if (nodraw == 0) {
        ROCKET_display();
    }

    shad = 1;
    emap = 1;
    highp = 1;
    sepw = 1;
    phys = 1;

    i = 0;
    j = 0;
    sh = 0;
    env = 0;
    hp = 0;
    wh = 0;

    while (VEH_sorted[i].id != -1) {
        id = VEH_sorted[i].id;

        display = 1;

        // always true in this release
        if (display) {
            dx = vehicle[id].pos.x - VEH_cam.x;

            dz = vehicle[id].pos.z - VEH_cam.z;

            if (abs((int) dx) < VEH_range_radius && abs((int) dz) < VEH_range_radius) {
                ang = abs((int) (NuAtan2D(dx, dz) - VEH_camrot.y));
                if (ang > 0x7FFF) {
                    ang = 0x10000 - ang;
                }
                if (ang > VEH_viewcone_fov) {
                    display = 0;
                }
            } else {
                display = 0;
            }
        }

        if (display) {
            if (j < 12) {
                phys = VEH_phystab[j];
            }

            if (id >= 18) {
                vehicle[id].grade_of_physics = phys;
            }
            vehicle[id].shadow = shad;
            vehicle[id].environment_mapping = emap;
            vehicle[id].high_poly = highp;
            vehicle[id].separate_wheels = sepw;

            if (vehicle[id].separate_wheels) {
                EFFECTS_exhaust(id);

                if (vehicle[id].lives != 6) {
                    EFFECTS_car_damage(id);
                }
            }

            if (nodraw == 0) {
                CAR_Draw_Car(&vehicle[id], lightdir);
            }
            sh++;
            if (sh == 4) {
                shad = 0;
            }
            env++;
            if (env == 2) {
                emap = 0;
            }
            hp++;
            if (hp == 4) {
                highp = 0;
            }
            wh++;
            if (wh == 6) {
                sepw = 0;
            }
            j++;
        } else {
            if (id >= 18) {
                vehicle[id].grade_of_physics = 4;
            }
            vehicle[id].shadow = 0;
            vehicle[id].environment_mapping = 0;
            vehicle[id].high_poly = 0;
            vehicle[id].separate_wheels = 0;
        }
        i++;
    }
}

/*
================
VEH_destroy_visible_cars

Turns all real vehicles of the traffic back into simple cars
================
*/
void VEH_destroy_visible_cars(void)
{
    int i;
    int j;
    int k;
    float ld;
    float l;
    NUVEC p1;
    NUVEC p2;
    NUVEC p3;

    if (VEH_disabled) {
        return;
    }
    for (i = 18, j = 0; j < 31; i++, j++) {
        if (VEH_cars[j].prim_number) {
            p3.x = vehicle[i].pos.x;
            p3.y = vehicle[i].pos.y;
            p3.z = vehicle[i].pos.z;

            p1.x = VEH_cars[j].sx;
            p1.y = VEH_cars[j].sy;
            p1.z = VEH_cars[j].sz;
            p2.x = p1.x + VEH_cars[j].vx;
            p2.y = p1.y + VEH_cars[j].vy;
            p2.z = p1.z + VEH_cars[j].vz;

            ld = VEH_find_along_line(p1, p2, p3);
            l = ld / VEH_cars[j].line_length;
            if (l < 0.0f) {
                l = 0.0f;
            }
            if (l > 1.0f) {
                l = 1.0f;
            }
            k = VEH_cars[j].prim_number - 1;
            VEH_primcars[k].main_vehnum = 255;
            VEH_primcars[k].linepos = l;
            VEH_cars[j].prim_number = 0;
            VEH_cars_alloced--;

            VEH_destroy_box_link(i);

            VEH_remove_from_sort(i);
            VEH_primcars[k].vis_state &= 1;
            VEH_primcars[k].vis_state |= vehicle[i].lives << 1;
        }
    }
}

unsigned char ssrand_tbl[2048] = {
    124, 68, 163, 81, 227, 11, 185, 89, 6, 172, 246, 75, 231, 83, 253, 178, 123, 115, 5, 44, 51, 150, 110, 189,
    192, 99, 24, 47, 201, 236, 255, 153, 221, 248, 74, 204, 130, 229, 118, 185, 218, 255, 105, 183, 154, 205, 84,
    100, 71, 214, 94, 14, 104, 151, 63, 54, 58, 73, 174, 136, 28, 0, 53, 158, 138, 112, 171, 183, 165, 45, 63, 210,
    72, 173, 3, 46, 14, 5, 144, 191, 94, 20, 79, 50, 211, 89, 100, 113, 188, 5, 164, 246, 166, 247, 40, 28, 196,
    239, 125, 242, 201, 235, 18, 248, 15, 155, 135, 64, 86, 178, 12, 242, 236, 239, 173, 32, 170, 93, 227, 175,
    201, 26, 222, 154, 220, 25, 197, 90, 159, 233, 76, 185, 37, 102, 154, 212, 110, 117, 177, 107, 113, 42, 240,
    147, 76, 105, 181, 92, 108, 143, 249, 13, 96, 121, 120, 124, 87, 138, 156, 179, 102, 241, 226, 90, 9, 16, 212,
    198, 166, 98, 235, 10, 148, 206, 88, 186, 19, 60, 204, 202, 205, 142, 200, 3, 88, 193, 243, 11, 44, 195, 98,
    133, 78, 64, 107, 156, 178, 198, 101, 184, 210, 45, 224, 136, 149, 237, 8, 84, 108, 73, 210, 244, 101, 107, 16,
    247, 108, 66, 52, 61, 29, 173, 232, 163, 241, 208, 207, 251, 127, 66, 75, 118, 159, 74, 113, 66, 240, 9, 181,
    245, 240, 100, 66, 70, 1, 221, 134, 190, 249, 13, 49, 58, 41, 13, 20, 199, 43, 81, 140, 136, 226, 213, 146, 87,
    224, 4, 243, 205, 143, 5, 167, 182, 24, 165, 149, 139, 173, 106, 143, 245, 177, 73, 173, 65, 10, 7, 98, 185,
    118, 70, 126, 76, 139, 162, 12, 155, 250, 96, 202, 95, 71, 63, 37, 14, 229, 114, 200, 156, 110, 212, 245, 251,
    41, 7, 112, 6, 55, 228, 239, 228, 198, 12, 153, 130, 37, 225, 252, 129, 53, 88, 151, 67, 24, 177, 252, 7, 17,
    229, 30, 111, 176, 203, 101, 164, 243, 19, 20, 38, 9, 166, 240, 186, 59, 160, 21, 243, 239, 135, 148, 73, 183,
    59, 162, 215, 217, 134, 166, 242, 104, 163, 224, 227, 192, 56, 153, 153, 58, 78, 4, 223, 247, 7, 46, 161, 42,
    167, 81, 124, 164, 233, 225, 52, 206, 18, 48, 128, 142, 225, 83, 16, 144, 43, 149, 162, 245, 98, 19, 84, 9,
    246, 152, 197, 3, 104, 35, 249, 33, 183, 95, 2, 35, 227, 5, 36, 214, 99, 167, 214, 62, 187, 219, 1, 38, 84,
    228, 218, 2, 97, 131, 147, 94, 235, 151, 193, 157, 103, 129, 63, 240, 77, 85, 65, 241, 183, 162, 195, 237, 162,
    128, 143, 209, 150, 25, 17, 216, 212, 146, 40, 125, 25, 119, 34, 2, 53, 186, 132, 247, 69, 89, 137, 48, 33, 17,
    45, 253, 158, 145, 187, 98, 8, 75, 109, 60, 241, 154, 170, 71, 216, 27, 17, 150, 248, 185, 21, 228, 141, 182,
    151, 34, 65, 149, 15, 44, 66, 100, 56, 103, 69, 180, 147, 193, 99, 182, 225, 213, 161, 216, 74, 207, 218, 234,
    80, 33, 41, 155, 116, 220, 62, 57, 179, 18, 156, 90, 226, 85, 8, 90, 222, 185, 4, 69, 163, 58, 117, 76, 208,
    130, 171, 52, 70, 78, 214, 174, 251, 120, 133, 23, 21, 189, 200, 52, 251, 69, 149, 145, 165, 230, 87, 38, 96,
    197, 200, 217, 197, 48, 213, 254, 226, 143, 134, 1, 167, 103, 127, 108, 183, 111, 47, 28, 120, 31, 192, 98,
    147, 217, 109, 253, 128, 162, 63, 129, 75, 102, 233, 136, 102, 157, 247, 23, 141, 11, 224, 63, 155, 142, 236,
    50, 185, 131, 135, 44, 7, 140, 227, 31, 194, 195, 126, 230, 97, 97, 228, 242, 82, 182, 202, 93, 90, 110, 89,
    242, 159, 153, 180, 200, 244, 224, 42, 77, 34, 220, 91, 67, 56, 104, 181, 216, 199, 21, 221, 211, 196, 174, 67,
    58, 78, 184, 123, 61, 168, 38, 8, 72, 125, 245, 43, 114, 97, 104, 1, 97, 5, 198, 132, 94, 164, 99, 113, 168,
    23, 12, 171, 233, 177, 81, 16, 24, 228, 119, 103, 252, 64, 225, 34, 91, 192, 3, 99, 176, 160, 244, 132, 80,
    127, 236, 35, 246, 243, 250, 156, 107, 241, 191, 125, 146, 130, 131, 186, 175, 83, 140, 113, 166, 122, 194, 40,
    202, 118, 147, 147, 122, 217, 143, 91, 79, 24, 58, 207, 102, 141, 132, 95, 40, 164, 209, 2, 15, 173, 20, 203,
    244, 137, 49, 150, 219, 186, 208, 47, 22, 229, 8, 196, 155, 45, 49, 78, 76, 33, 19, 57, 35, 191, 71, 51, 234,
    244, 248, 238, 146, 218, 82, 29, 181, 222, 169, 109, 158, 125, 26, 157, 237, 85, 248, 16, 21, 67, 161, 243,
    103, 124, 193, 85, 32, 117, 157, 10, 232, 62, 71, 186, 111, 83, 26, 67, 35, 63, 210, 42, 214, 220, 55, 195,
    205, 69, 101, 39, 89, 212, 18, 149, 27, 198, 193, 184, 36, 147, 95, 14, 204, 194, 143, 169, 174, 92, 172, 157,
    189, 30, 27, 206, 194, 112, 103, 222, 50, 16, 137, 134, 179, 196, 116, 51, 197, 115, 223, 112, 193, 101, 171,
    246, 155, 111, 71, 95, 67, 121, 90, 128, 102, 177, 95, 147, 11, 107, 118, 48, 17, 87, 254, 89, 138, 189, 125,
    205, 71, 238, 82, 180, 199, 33, 219, 88, 174, 8, 115, 210, 5, 191, 32, 163, 146, 0, 55, 51, 183, 34, 161, 198,
    75, 77, 2, 170, 56, 139, 235, 126, 144, 221, 196, 59, 89, 22, 121, 245, 197, 38, 18, 171, 224, 201, 47, 250,
    30, 12, 133, 206, 20, 250, 219, 151, 226, 174, 49, 13, 246, 137, 232, 92, 78, 191, 0, 19, 148, 159, 40, 208,
    132, 50, 126, 85, 80, 171, 56, 79, 5, 231, 237, 64, 250, 61, 39, 217, 87, 31, 6, 18, 210, 60, 161, 37, 10, 53,
    229, 217, 37, 100, 173, 18, 121, 200, 130, 57, 87, 238, 106, 11, 115, 132, 56, 203, 84, 219, 253, 228, 100,
    208, 65, 128, 189, 203, 248, 36, 144, 198, 99, 175, 159, 178, 156, 218, 206, 60, 202, 219, 29, 218, 101, 46,
    242, 70, 187, 91, 201, 90, 108, 189, 77, 158, 48, 148, 245, 164, 139, 22, 202, 142, 233, 134, 31, 81, 50, 159,
    225, 131, 91, 93, 70, 204, 94, 119, 160, 219, 84, 165, 184, 29, 138, 76, 39, 43, 98, 254, 55, 130, 178, 115, 1,
    65, 150, 133, 226, 231, 130, 121, 180, 138, 148, 176, 156, 83, 208, 119, 117, 68, 92, 220, 79, 129, 208, 82,
    188, 190, 21, 108, 102, 179, 169, 55, 152, 34, 199, 146, 175, 140, 128, 79, 114, 77, 100, 26, 237, 48, 127, 22,
    46, 142, 182, 192, 22, 229, 223, 0, 250, 11, 123, 168, 168, 97, 251, 240, 250, 2, 160, 200, 170, 56, 245, 152,
    114, 13, 39, 86, 70, 237, 79, 192, 172, 0, 3, 96, 9, 167, 232, 181, 59, 249, 52, 92, 54, 215, 152, 219, 150,
    148, 95, 184, 211, 175, 237, 6, 65, 49, 188, 234, 22, 254, 239, 154, 57, 30, 89, 75, 250, 93, 234, 105, 91, 42,
    78, 162, 199, 148, 69, 15, 82, 106, 30, 93, 17, 243, 42, 142, 36, 7, 128, 123, 16, 35, 103, 177, 136, 208, 227,
    81, 207, 47, 59, 90, 234, 63, 230, 248, 188, 88, 105, 188, 28, 247, 39, 30, 168, 204, 26, 64, 159, 200, 132,
    175, 149, 39, 22, 84, 212, 227, 1, 203, 214, 210, 195, 25, 232, 139, 116, 209, 135, 196, 66, 9, 217, 233, 211,
    49, 80, 92, 112, 64, 44, 45, 19, 201, 99, 155, 32, 36, 123, 101, 127, 72, 68, 104, 187, 124, 158, 69, 213, 197,
    47, 164, 223, 117, 38, 107, 215, 40, 27, 198, 203, 44, 61, 175, 235, 190, 57, 169, 140, 187, 81, 145, 236, 186,
    146, 40, 137, 53, 120, 64, 4, 58, 152, 11, 88, 9, 55, 98, 247, 105, 145, 178, 160, 236, 154, 96, 236, 101, 125,
    201, 224, 30, 144, 59, 255, 123, 79, 126, 180, 178, 215, 50, 212, 27, 230, 91, 106, 254, 10, 54, 29, 181, 114,
    169, 194, 222, 72, 229, 22, 222, 29, 158, 150, 94, 13, 172, 136, 253, 164, 45, 99, 133, 59, 172, 125, 221, 176,
    233, 141, 233, 64, 74, 47, 247, 15, 135, 52, 141, 118, 153, 111, 82, 46, 69, 158, 157, 163, 54, 241, 74, 48,
    86, 108, 13, 138, 38, 49, 45, 176, 172, 33, 171, 211, 18, 68, 160, 60, 211, 25, 13, 6, 142, 135, 119, 253, 234,
    94, 97, 81, 66, 119, 188, 235, 50, 70, 62, 251, 112, 41, 32, 20, 192, 122, 141, 235, 37, 191, 11, 114, 180,
    213, 169, 185, 203, 126, 255, 31, 188, 255, 14, 88, 118, 193, 31, 55, 26, 83, 232, 191, 4, 19, 3, 95, 199, 36,
    123, 205, 231, 162, 244, 93, 28, 135, 72, 196, 131, 79, 169, 51, 252, 196, 106, 109, 28, 190, 44, 202, 254,
    141, 115, 14, 100, 57, 96, 116, 152, 92, 6, 73, 172, 54, 109, 221, 254, 209, 231, 61, 246, 124, 187, 110, 169,
    124, 73, 74, 41, 130, 129, 105, 107, 61, 116, 21, 157, 51, 78, 207, 180, 41, 134, 58, 252, 110, 131, 85, 138,
    167, 60, 209, 120, 110, 206, 203, 139, 110, 146, 181, 43, 129, 0, 134, 122, 129, 29, 255, 75, 32, 36, 60, 97,
    133, 145, 165, 242, 4, 103, 43, 93, 27, 175, 86, 249, 34, 207, 50, 142, 181, 143, 207, 191, 180, 4, 176, 37, 6,
    0, 154, 195, 160, 167, 15, 190, 246, 129, 113, 94, 223, 68, 225, 187, 209, 190, 6, 25, 215, 20, 184, 241, 121,
    62, 230, 204, 177, 186, 148, 239, 29, 113, 232, 37, 51, 187, 102, 111, 114, 115, 88, 238, 49, 3, 67, 2, 39, 35,
    116, 231, 206, 211, 87, 193, 68, 76, 240, 145, 66, 105, 244, 28, 77, 150, 53, 174, 170, 173, 179, 36, 24, 194,
    1, 117, 24, 8, 120, 213, 25, 249, 199, 109, 165, 72, 144, 23, 235, 217, 253, 68, 86, 182, 220, 109, 221, 171,
    112, 40, 70, 86, 53, 170, 197, 183, 38, 85, 62, 116, 10, 119, 134, 161, 128, 122, 41, 52, 194, 152, 151, 74,
    239, 16, 80, 77, 83, 83, 184, 122, 156, 23, 46, 30, 27, 179, 72, 133, 131, 45, 12, 168, 166, 182, 220, 151,
    137, 232, 82, 216, 144, 41, 204, 24, 252, 205, 35, 112, 220, 119, 73, 168, 0, 96, 121, 121, 65, 33, 190, 43,
    234, 182, 62, 61, 224, 72, 141, 207, 212, 15, 254, 14, 137, 155, 145, 62, 159, 221, 32, 174, 86, 216, 75, 135,
    92, 216, 218, 12, 176, 57, 238, 255, 255, 3, 85, 91, 251, 46, 57, 226, 124, 238, 25, 223, 216, 184, 116, 131,
    106, 157, 73, 139, 238, 204, 104, 19, 132, 170, 137, 222, 7, 54, 53, 84, 105, 118, 117, 43, 248, 113, 215, 140,
    160, 55, 61, 222, 215, 153, 189, 240, 46, 194, 21, 126, 96, 252, 120, 153, 149, 234, 229, 115, 206, 252, 42,
    172, 136, 106, 228, 163, 241, 199, 10, 161, 239, 127, 114, 65, 111, 136, 44, 56, 167, 230, 87, 177, 133, 151,
    52, 154, 8, 223, 210, 108, 139, 251, 23, 230, 166, 168, 230, 195, 138, 218, 26, 170, 80, 236, 122, 244, 127,
    39, 253, 213, 77, 109, 192, 238, 127, 74, 165, 226, 17, 188, 54, 20, 32, 9, 67, 1, 123, 231, 71, 33, 68, 51,
    195, 106, 179, 59, 166, 152, 176, 14, 202, 47, 243, 237, 205, 179, 34, 31, 201, 249, 107, 190, 144, 120, 23,
    223, 4, 209, 145, 178, 140, 76, 231, 211, 31, 86, 111, 242, 165, 80, 60, 163, 93, 122, 227, 140, 23, 215, 54,
    2, 249, 189, 126, 27, 80, 42, 7, 15, 117, 209, 214, 12, 214, 82, 104, 17, 48, 28, 10, 26, 225, 158, 213, 161
};

/*
================
SSRandSeed

Sets the place in the table of random numbers
================
*/
void SSRandSeed(int off)
{
    rand_point = off & 0x7FF;
}

/*
================
SSRandFloat

Returns the next random number from 0 to 1. The numbers come from a table, so that a replay gets the same
ones.
================
*/
float SSRandFloat(void)
{
    float val;
    unsigned int ival;

    rand_point++;
    rand_point &= 0x7FF;
    ival = ssrand_tbl[rand_point];

    val = ival / 255.0f;
    return val;
}

/*
================
GARY_DEBUG_RAND

Does nothing
================
*/
void GARY_DEBUG_RAND(char *text, float value)
{
}

/*
================
VEH_repos_vehicle_after_water

Puts a vehicle that fell into the water back to its last safe place, 4 units above it
================
*/
void VEH_repos_vehicle_after_water(int veh_num)
{
    VEH_destroy_box_link(veh_num);
    car_init_frig = 0;

    vehicle[veh_num].pos.x = vehicle[veh_num].safe_points[1].x;
    vehicle[veh_num].pos.y = vehicle[veh_num].safe_points[1].y + 4.0f;
    vehicle[veh_num].pos.z = vehicle[veh_num].safe_points[1].z;
    vehicle[veh_num].rot.x = 0.0f;
    vehicle[veh_num].rot.y = vehicle[veh_num].safe_rots[1];
    vehicle[veh_num].rot.z = 0.0f;

    CAR_Init_A_Vehicle_Structure(&vehicle[veh_num], vehicle[veh_num].ctemplate - car_template, &vehicle[veh_num].pos,
            &vehicle[veh_num].rot, 0.0f);

    car_init_frig = 1;
    VEH_update_box_links(veh_num, 12);
    vehicle[veh_num].rolling = 0;
}

