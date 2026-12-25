// pedest.c -- the pedestrians: the paths they walk on, how they walk, run, dive and are hit by the player's
// car, and how they are drawn. A path is a ring of sections; each point of it has the edge at the houses, the
// middle and the edge at the road

#include "common.h"

float mindrawpeddistance = 256.0f;
float pedscale = 0.06f;

PEDEST_pedest_gfxobj_struct pedest_gfxobj[16];
PEDEST_pedest_gfx_struct pedest_gfx[96];
float PEDEST_activeinnerrange;
PEDEST_pedvehicle_struct pedvehicle;
pedest_sortedlist_struct pedest_sortedlist[96];
pedest_animlist_struct pedest_animlist[9];
PEDEST_pedestgen_struct pedestgen[256];
PEDEST_pedest_struct pedest[448];
int total_pedsplines;
NUVEC *pedspline_points;
PEDEST_pedspline_struct *pedspline;
int lastpedtype;
int game_pedest_hit;
VARIPTR anim_buffer;
VARIPTR anim_buffer_ptr;
VARIPTR anim_buffer_end;
int firsttime;
int pedest_loadedsplines;
int ped_rand_point;
int pedest_counter;
int pedest_numinsortedlist;
unsigned char pedact_list[96];
unsigned char pedact_free;
unsigned char pedact_next;
int pedactive[96];
int idealminpeds;
int idealmaxpeds;
NUMTX pedest_mtx;
NUMTX pedest_mtx2;
PEDEST_temp_pedspline_struct *temp_pedspline_data;
int total_pedpoints;
int total_pedsplinesize;
float frigvehicleradius1;
float frigvehicleradius2;
float activeouterrange;
float activeinnerrangesquared;
float activeouterrangesquared;
float cameradrawdist;
PEDEST_outputfile_struct PEDEST_outputfile;
int pntmemused;
int peds_hitbycar;
int shadcasts;
VARIPTR pedest_ghgbuffer;

/*
================
insideline

Returns 1 when the point (x, z) lies on the line from (x0, z0) to (x1, z1) or on the left of it, which is the
side of -x for a line towards +z, and 0 when it lies on the right. PEDEST_checksplinebox asks this for the
four sides of a section.
================
*/
int insideline(float x, float z, float x0, float z0, float x1, float z1)
{
    if ((x - x0) * (z1 - z0) + (z - z0) * (x0 - x1) <= 0.0f) {
        return 1;
    } else {
        return 0;
    }
}

/*
================
pedestrand

Returns a number from 0 to 1 out of the table of random numbers. The pedestrians have their own place in that
table.
================
*/
float pedestrand(void)
{
    float val;
    int ival;

    ped_rand_point++;
    ped_rand_point &= 0x7FF;
    ival = ssrand_tbl[ped_rand_point];

    val = ival / 255.0f;
    return val;
}

unsigned short PED_global_id = 0;

SHADOW_Struct pedest_shadow = {
    {
        { -4.0f, 6.0f, 9.0f },
        { 4.0f, 6.0f, 9.0f },
        { 4.0f, 6.0f, -8.0f },
        { -4.0f, 6.0f, -8.0f },
        { -4.0f, 0.0f, -8.0f },
        { -4.0f, 0.0f, 9.0f },
        { 4.0f, 0.0f, 9.0f },
        { 4.0f, 0.0f, -8.0f }
    },
    { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }
};
int pedest_shadowintensity = 16;
int framecount_i = 1;
int framecount_f = 1;
float runawaydist = 10.0f;
int frigstop = 1;
float frigscale = 0.1f;
int frigbox = 1;
float frigradius = 1.0f;
float frigcardist = 576.0f;
float shadowyfrig = 1.0f;
float mincarconedist = 64.0f;
float maxcarconedist = 256.0f;
float carsize = 10.0f;
float mincardist = 64.0f;
float carspeedmult = 64.0f;
int carconefov = 1500;
int camerafov = 9216;

/*
================
PEDEST_save_splines

Writes the converted paths into the mission's .ped file, which PEDEST_load_splines reads. Stops for good when
the file can't be opened.
================
*/
void PEDEST_save_splines(void)
{
    NUFILE file;
    unsigned char *bptr;
    int length;
    int lp;
    char fname[128];

    NuStrCpy(fname, (char *) filenames[2]);
    NuStrCat(fname, ".ped");
    file = NuFileOpen(fname, NUFILE_WRITE);

    if (file == 0) {
        printf("NuFileOpen failed.\n");
        while (1) {
        }
    }
    PEDEST_outputfile.version = 3;
    PEDEST_outputfile.total_pedsplines = total_pedsplines;
    PEDEST_outputfile.total_pedpoints = total_pedpoints;
    PEDEST_outputfile.total_pedsplinesize = total_pedsplinesize;
    bptr = (unsigned char *) &PEDEST_outputfile;
    length = sizeof(PEDEST_outputfile);
    NuFileWrite(file, bptr, length);

    // in the file, pts is an offset from the first point
    for (lp = 0; lp < total_pedsplines; lp++) {
        pedspline[lp].pts = (PEDEST_pedpoint_struct *) ((int) pedspline[lp].pts - (int) pedspline_points);
    }
    bptr = (unsigned char *) pedspline;
    length = total_pedsplines * sizeof(PEDEST_pedspline_struct);
    NuFileWrite(file, bptr, length);

    for (lp = 0; lp < total_pedsplines; lp++) {
        pedspline[lp].pts = (PEDEST_pedpoint_struct *) ((int) pedspline_points + (int) pedspline[lp].pts);
    }
    bptr = (unsigned char *) pedspline_points;
    length = total_pedpoints * sizeof(PEDEST_pedpoint_struct);
    NuFileWrite(file, bptr, length);

    NuFileClose(file);
}

/*
================
PEDEST_get_spline_number

Takes the name of a spline apart: the first number is the path, the letter behind it the piece (a to z are 0
to 25, A to Z go on from 26, anything else is -1). Then p with a number gives the count of pedestrians, and d
with a number the directions they walk in.
================
*/
void PEDEST_get_spline_number(char *name, PEDEST_temp_pedspline_struct *info)
{
    unsigned char *bptr;
    int ln;
    int lp;
    int numfnd;
    int number;
    int piece;
    int b;
    int flg;

    number = 0;
    numfnd = 0;
    ln = strlen(name);
    bptr = (unsigned char *) name;

    b = 0;
    for (lp = 0; lp < ln; lp++) {
        if (bptr[b] >= '0' && bptr[b] <= '9') {
            numfnd = 1;
            number *= 10;
            number += bptr[b] - '0';
        } else if (numfnd) {
            break;
        }
        b++;
    }
    info->number = number;

    if (bptr[b] >= 'a' && bptr[b] <= 'z') {
        piece = bptr[b] - 'a';
    } else if (bptr[b] >= 'A' && bptr[b] <= 'Z') {
        piece = bptr[b] - 'A' + 26;
    } else {
        piece = -1;
    }
    b++;
    info->piece = piece;

    for (lp = b; lp < ln; lp++) {
        flg = bptr[b++];
        if ((flg >= 'a' && flg <= 'z') || (flg >= 'A' && flg <= 'Z')) {
            if (bptr[b] >= '0' && bptr[b] <= '9') {
                number = 0;
                for (lp = b; lp < ln; lp++) {
                    if (bptr[b] >= '0' && bptr[b] <= '9') {
                        number *= 10;
                        number += bptr[b] - '0';
                    } else {
                        break;
                    }
                    b++;
                }
                switch (flg) {
                case 'p':
                    info->pedestrians = number;
                    break;
                case 'd':
                    info->flags = number & 0x3;
                    break;
                }
            }
        }
    }
}

/*
================
PEDEST_find_splines

Collects all splines of the scene whose names begin with "ped" in temp_pedspline_data, which the caller has to
free, and counts them in total_pedsplines.
================
*/
void PEDEST_find_splines(NUGSCENE *scene)
{
    char *bptr;
    char *nptr;
    int lp;
    int numsplines;
    int ln;
    int splines;
    char name[256];
    char comp[4];

    splines = 0;
    numsplines = scene->numsplines;
    bptr = scene->nametable;

    temp_pedspline_data = NuMemAllocFn(numsplines * sizeof(PEDEST_temp_pedspline_struct), "code/pedest.c", 294);

    comp[3] = '\0';

    for (lp = 0; lp < numsplines; lp++) {
        nptr = name;
        ln = 0;
        while (*bptr && ln < 255) {
            *nptr++ = *bptr;
            if (ln < 3) {
                comp[ln] = *bptr;
            }
            ln++;
            bptr++;
        }
        *nptr++ = '\0';
        bptr++;
        if (!strcmp(comp, "ped")) {
            temp_pedspline_data[splines].splineptr = NuSplineFind(scene, name);
            PEDEST_get_spline_number(name, &temp_pedspline_data[splines]);
            splines++;
        }
    }
    total_pedsplines = splines;
}

/*
================
PEDEST_convert_splines

Makes the paths out of the splines that PEDEST_find_splines has collected. Three splines with the same number
and length become one path; the others are left out. Afterwards total_pedsplines is the number of paths.
================
*/
void PEDEST_convert_splines(void)
{
    NUVEC *pnt_ptr;
    NUVEC *spl_ptr[3];
    float cx;
    float cy;
    float cz;
    float x[4];
    float z[4];
    float dx;
    float dz;
    float dist;
    float d;
    int lp;
    int gap;
    int spl;
    int ln;
    int p;
    int pnt;
    int spline;
    int tmp;
    unsigned int s;
    unsigned int sort[256];

    for (lp = 0; lp < total_pedsplines; lp++) {
        sort[lp] = lp;
    }

    // sort by number and piece
    s = 1;
    gap = total_pedsplines / 3;
    while (s) {
        if (gap <= 0) {
            gap = 1;
        }
        if (gap == 1) {
            s = 0;
        }
        lp = total_pedsplines - 1 - gap;
        while (lp >= 0) {
            if (temp_pedspline_data[sort[lp]].number > temp_pedspline_data[sort[lp + gap]].number
                    || (temp_pedspline_data[sort[lp]].number == temp_pedspline_data[sort[lp + gap]].number
                    && temp_pedspline_data[sort[lp]].piece > temp_pedspline_data[sort[lp + gap]].piece)) {
                s = sort[lp];
                sort[lp] = sort[lp + gap];
                sort[lp + gap] = s;
                s = 1;
            }
            lp -= gap;
        }
        gap = gap * 56 / 64;
    }

    // the number of paths, which nothing uses
    spline = 1;
    for (lp = 0; lp < total_pedsplines - 1; lp++) {
        if (temp_pedspline_data[sort[lp]].number != temp_pedspline_data[sort[lp + 1]].number) {
            spline++;
        }
    }

    pnt_ptr = pedspline_points;

    // three splines with the same number are the two edges and the middle of a path
    spline = 0;
    for (lp = 0; lp < total_pedsplines - 2; lp++) {
        spl = temp_pedspline_data[sort[lp]].number;
        if (temp_pedspline_data[sort[lp + 1]].number == spl && temp_pedspline_data[sort[lp + 2]].number == spl) {
            p = temp_pedspline_data[sort[lp]].splineptr->len;
            if (temp_pedspline_data[sort[lp + 1]].splineptr->len == p
                    && temp_pedspline_data[sort[lp + 2]].splineptr->len == p) {
                spl_ptr[0] = (NUVEC *) temp_pedspline_data[sort[lp]].splineptr->pts;
                spl_ptr[1] = (NUVEC *) temp_pedspline_data[sort[lp + 1]].splineptr->pts;
                spl_ptr[2] = (NUVEC *) temp_pedspline_data[sort[lp + 2]].splineptr->pts;
                tmp = temp_pedspline_data[sort[lp + 1]].pedestrians;
                if (tmp > 255) {
                    tmp = 255;
                }
                pedspline[spline].pedestrians = tmp;
                pedspline[spline].flags = temp_pedspline_data[sort[lp + 1]].flags;
                pedspline[spline].mayaspline = spl;
                pedspline[spline].numpoints = p;
                pedspline[spline].pts = (PEDEST_pedpoint_struct *) pnt_ptr;
                cx = 0.0f;
                cy = 0.0f;
                cz = 0.0f;
                for (pnt = 0; pnt < p; pnt++) {
                    for (ln = 0; ln < 3; ln++) {
                        pnt_ptr->x = spl_ptr[ln]->x;
                        pnt_ptr->y = spl_ptr[ln]->y;
                        pnt_ptr->z = spl_ptr[ln]->z;
                        cx += pnt_ptr->x;
                        cy += pnt_ptr->y;
                        cz += pnt_ptr->z;
                        pnt_ptr++;
                        spl_ptr[ln]++;
                    }
                    pnt_ptr++;
                }
                if (p) {
                    cx /= p * 3;
                    cy /= p * 3;
                    cz /= p * 3;
                }
                pedspline[spline].center.x = cx;
                pedspline[spline].center.y = cy;
                pedspline[spline].center.z = cz;
                spline++;
            }
        }
    }

    total_pedsplines = spline;

    // the size of each path, and the size and length of each of its sections
    for (spl = 0; spl < total_pedsplines; spl++) {
        dist = 0.0f;
        for (pnt = 0; pnt < pedspline[spl].numpoints; pnt++) {
            x[0] = pedspline[spl].pts[pnt].pnt[0].x;
            z[0] = pedspline[spl].pts[pnt].pnt[0].z;
            x[1] = pedspline[spl].pts[pnt].pnt[1].x;
            z[1] = pedspline[spl].pts[pnt].pnt[1].z;
            x[2] = pedspline[spl].pts[pnt].pnt[2].x;
            z[2] = pedspline[spl].pts[pnt].pnt[2].z;
            cx = pedspline[spl].center.x;
            cz = pedspline[spl].center.z;
            for (lp = 0; lp < 3; lp++) {
                dx = cx - x[lp];
                dz = cz - z[lp];
                d = NuFsqrt(dx * dx + dz * dz);
                if (d > dist) {
                    dist = d;
                }
            }
        }
        pedspline[spl].radius = (int) dist;

        for (pnt = 0; pnt < pedspline[spl].numpoints; pnt++) {
            p = pnt + 1;
            if (p >= pedspline[spl].numpoints) {
                p = 0;
            }
            x[0] = pedspline[spl].pts[pnt].pnt[0].x;
            z[0] = pedspline[spl].pts[pnt].pnt[0].z;
            x[1] = pedspline[spl].pts[pnt].pnt[2].x;
            z[1] = pedspline[spl].pts[pnt].pnt[2].z;
            x[2] = pedspline[spl].pts[p].pnt[2].x;
            z[2] = pedspline[spl].pts[p].pnt[2].z;
            x[3] = pedspline[spl].pts[p].pnt[0].x;
            z[3] = pedspline[spl].pts[p].pnt[0].z;
            cx = (short) ((x[0] + x[1] + x[2] + x[3]) / 4.0f);
            cz = (short) ((z[0] + z[1] + z[2] + z[3]) / 4.0f);
            dist = 0.0f;
            for (lp = 0; lp < 4; lp++) {
                dx = cx - x[lp];
                dz = cz - z[lp];
                d = NuFsqrt(dx * dx + dz * dz);
                if (d > dist) {
                    dist = d;
                }
            }
            pedspline[spl].pts[pnt].centerx = (int) cx;
            pedspline[spl].pts[pnt].centerz = (int) cz;
            pedspline[spl].pts[pnt].radius = (int) (dist + 1.0f);

            x[0] = pedspline[spl].pts[pnt].pnt[1].x;
            z[0] = pedspline[spl].pts[pnt].pnt[1].z;
            x[1] = pedspline[spl].pts[p].pnt[1].x;
            z[1] = pedspline[spl].pts[p].pnt[1].z;

            dx = x[0] - x[1];
            dz = z[0] - z[1];
            d = NuFsqrt(dx * dx + dz * dz) * 100.0f;
            if (d < 1.0f) {
                d = 1.0f;
            }
            if (d > 65000.0f) {
                d = 65000.0f;
            }
            pedspline[spl].pts[pnt].length = (int) d;
        }
    }

    pntmemused = pnt_ptr - pedspline_points;

    // the sizes for PEDEST_save_splines
    total_pedpoints = ((int) pnt_ptr - (int) pedspline_points) / sizeof(PEDEST_pedpoint_struct);
    total_pedsplinesize = 0;
    for (lp = 0; lp < total_pedsplines; lp++) {
        pnt = pedspline[lp].numpoints;
        total_pedsplinesize += sizeof(PEDEST_pedspline_struct);
        total_pedsplinesize += pnt * sizeof(PEDEST_pedpoint_struct);
    }
}

/*
================
PEDEST_load_splines

Loads the paths. They come from the converted file basename.ped; when there is none of version 3, they are
made out of the splines in basename.gsc, and PEDEST_main completes and saves them.
================
*/
void PEDEST_load_splines(char *basename)
{
    NUGSCENE *scene;
    VARIPTR bufferptr;
    char *buffer;
    NUFILE file;
    unsigned char *bptr;
    int length;
    int lp;
    char fname[128];

    PEDEST_outputfile.version = 2;

    NuStrCpy(fname, basename);
    NuStrCat(fname, ".ped");
    file = NuFileOpen(fname, NUFILE_READ);

    if (file) {
        bptr = (unsigned char *) &PEDEST_outputfile;
        length = sizeof(PEDEST_outputfile);
        NuFileRead(file, bptr, length);
    }

    if (PEDEST_outputfile.version == 3) {
        pedest_loadedsplines = 1;
        total_pedsplines = PEDEST_outputfile.total_pedsplines;
        total_pedpoints = PEDEST_outputfile.total_pedpoints;
        total_pedsplinesize = PEDEST_outputfile.total_pedsplinesize;

        length = total_pedsplines * sizeof(PEDEST_pedspline_struct);
        pedspline = (PEDEST_pedspline_struct *) ALLOC_mem(length);
        bptr = (unsigned char *) pedspline;
        NuFileRead(file, bptr, length);
        length = total_pedpoints * sizeof(PEDEST_pedpoint_struct);
        pedspline_points = (NUVEC *) ALLOC_mem(length);
        bptr = (unsigned char *) pedspline_points;
        NuFileRead(file, bptr, length);
        NuFileClose(file);

        for (lp = 0; lp < total_pedsplines; lp++) {
            pedspline[lp].pts = (PEDEST_pedpoint_struct *) ((int) pedspline_points + (int) pedspline[lp].pts);
        }
        return;
    }

    if (file) {
        NuFileClose(file);
    }
    NuStrCpy(fname, basename);
    NuStrCat(fname, ".gsc");
    pedest_loadedsplines = 0;

    // No converted paths: make them out of the scene's splines, at fixed addresses from 64 MB on. Only a development
    // console has memory there. NuGScnRead's second argument is the end of the buffer, as nu2's union of pointers
    buffer = NuMemAllocFn(0x18000, "code/pedest.c", 582);
    bufferptr.voidptr = buffer;
    // BUG: the end lies far behind the end of the buffer
    scene = NuGScnRead(&bufferptr, (VARIPTR) (void *) (buffer + 1000000), fname);
    if (!scene) {
        printf("PEDEST: Unable to load scene %s\n", fname);
        NuErrorProlog("code/pedest.c", 588)("!!!! FILE ERROR !!!!");
    }
    pedspline_points = (NUVEC *) 0x4000000;
    pedspline = (PEDEST_pedspline_struct *) 0x6000000;
    total_pedsplines = 0;
    PEDEST_find_splines(scene);
    PEDEST_convert_splines();
    NuMemFreeFn(temp_pedspline_data, "code/pedest.c", 595);
    NuMemFreeFn(buffer, "code/pedest.c", 596);
    NuGScnRemove(scene);
}

/*
================
PEDEST_setupgens

Gives each path a generator at its first point, which makes a quarter more pedestrians than the path's name
says. They are created later, when the player comes near.
================
*/
void PEDEST_setupgens(void)
{
    PEDEST_pedestgen_struct *pgen;
    int lp;

    for (lp = 0; lp < total_pedsplines; lp++) {
        pedspline[lp].inrange = 0;
    }

    pgen = pedestgen;
    for (lp = 0; lp < 256; lp++) {
        pgen->status = 0;
        pgen++;
    }

    pgen = pedestgen;
    for (lp = 0; lp < total_pedsplines; lp++) {
        pgen->status |= 0x1;
        pgen->type = 0;
        pgen->spline = lp;
        pgen->start_point = 0;
        pgen->x = pedspline[pgen->spline].pts->pnt[1].x;
        pgen->y = pedspline[pgen->spline].pts->pnt[1].y;
        pgen->z = pedspline[pgen->spline].pts->pnt[1].z;

        pgen->total_peds = pedspline[pgen->spline].pedestrians * 5 / 4;
        pgen->peds_created = 0;
        pgen++;
    }
}

/*
================
PEDEST_create_dynamic_ped

Does nothing in this game.
================
*/
void PEDEST_create_dynamic_ped(NUVEC pos)
{
}

/*
================
PEDEST_calcsplinepoints

Sends a pedestrian from the point just reached to destpnt. The target lies up to 2.5 beside the middle of the
path, always on the same side.
================
*/
void PEDEST_calcsplinepoints(PEDEST_pedest_struct *ped)
{
    float xd;
    float zd;
    float laneoffset;

    ped->srcpntpos.x = ped->destpntpos.x;
    ped->srcpntpos.y = ped->destpntpos.y;
    ped->srcpntpos.z = ped->destpntpos.z;
    ped->destpntpos.x = pedspline[ped->spline].pts[ped->destpnt].pnt[1].x;
    ped->destpntpos.y = pedspline[ped->spline].pts[ped->destpnt].pnt[1].y;
    ped->destpntpos.z = pedspline[ped->spline].pts[ped->destpnt].pnt[1].z;

    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);

    laneoffset = pedestrand() * 2.5f;
    ped->destpntpos.x += laneoffset * COS16(ped->dang);
    ped->destpntpos.z += laneoffset * SIN16(ped->dang + 0x8000);

    if (ped->splinedir > 0) {
        ped->splinelen = pedspline[ped->spline].pts[ped->srcpnt].length / 100.0f;
    } else {
        ped->splinelen = pedspline[ped->spline].pts[ped->destpnt].length / 100.0f;
    }
    ped->splinespd = ped->spd / ped->splinelen;
    ped->onspline = 1;
}

/*
================
PEDEST_reversesplinepoints

Lets a pedestrian turn round where it is and walk back to the point it came from.
================
*/
void PEDEST_reversesplinepoints(PEDEST_pedest_struct *ped)
{
    float xd;
    float zd;
    int tmp;

    tmp = ped->srcpnt;
    ped->srcpnt = ped->destpnt;
    ped->destpnt = tmp;

    ped->srcpntpos.x = ped->x;
    ped->srcpntpos.y = ped->y;
    ped->srcpntpos.z = ped->z;
    ped->destpntpos.x = pedspline[ped->spline].pts[ped->destpnt].pnt[1].x;
    ped->destpntpos.y = pedspline[ped->spline].pts[ped->destpnt].pnt[1].y;
    ped->destpntpos.z = pedspline[ped->spline].pts[ped->destpnt].pnt[1].z;
    ped->splinepos = 0.0f;
    ped->splinedir = -ped->splinedir;

    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);
    ped->destpntpos.x -= COS16(ped->dang) * 2.0f;
    ped->destpntpos.z -= SIN16(ped->dang + 0x8000) * 2.0f;
    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);
    ped->splinelen = NuFsqrt(xd * xd + zd * zd);
    ped->splinespd = ped->spd / ped->splinelen;
    ped->onspline = 1;
}

/*
================
PEDEST_remove_ped

Takes a pedestrian out of the game. Its generator may make a new one afterwards.
================
*/
void PEDEST_remove_ped(PEDEST_pedest_struct *ped)
{
    if (ped->inactivelist == 1) {
        PEDEST_removeactive(ped);
    } else {
        ped->inactivelist = 0;
    }
    ped->type = 0;
    ped->global_id = 0;
    if (ped->info->peds_created) {
        ped->info->peds_created--;
    }
    ped->info = NULL;
}

/*
================
PEDEST_remove_ped_fromgen

Takes all pedestrians of a generator out of the game.
================
*/
void PEDEST_remove_ped_fromgen(PEDEST_pedestgen_struct *pgen)
{
    PEDEST_pedest_struct *ped;
    int lp;

    ped = pedest;
    for (lp = 0; lp < 448; lp++) {
        if (ped->type) {
            if (ped->info == pgen) {
                if (ped->inactivelist == 1) {
                    PEDEST_removeactive(ped);
                } else {
                    ped->inactivelist = 0;
                }
                ped->type = 0;
                ped->info = NULL;
            }
        }
        ped++;
    }
    pgen->peds_created = 0;
}

/*
================
PEDEST_setup_ped

Creates the pedestrians that a generator is short of. With type 2 they start at places chosen by chance,
otherwise at equal distances along the path. They look different in turn, ten kinds one after the other.
================
*/
void PEDEST_setup_ped(PEDEST_pedestgen_struct *pgen, int type)
{
    PEDEST_pedest_struct *ped;
    float z;
    int ln;
    int lp;
    int spl;
    int p;
    int gap;
    int lp2;
    int pnt;
    int dir1;
    int dir2;
    int t;
    int num;
    int rpnt;

    ln = pedspline[pgen->spline].numpoints * 8;
    spl = pgen->spline;
    gap = 1;
    pnt = 0;
    dir1 = 0;
    dir2 = 0;
    rpnt = 0;
    switch (type) {
    case 1:
    default:
        if (pgen->total_peds > ln) {
            pgen->total_peds = ln;
        }
        gap = ln * 256 / pgen->total_peds;
        if (gap < 256) {
            gap = 256;
        }
        pnt = (pgen->start_point + 1) * 256;
        break;
    case 2:
        rpnt = (pedspline[pgen->spline].numpoints - 1) * 8;
        if (rpnt < 0) {
            rpnt = 0;
        }
        break;
    }

    t = pedspline[spl].flags & 0x3;
    switch (t) {
    case 0:
        dir1 = 0;
        dir2 = 0;
        break;
    case 1:
        dir1 = 1;
        dir2 = 1;
        break;
    case 2:
        dir1 = -1;
        dir2 = -1;
        break;
    case 3:
        dir1 = 1;
        dir2 = -1;
        break;
    }
    p = 0;
    num = pgen->total_peds - pgen->peds_created;
    for (lp = 0; lp < num; lp++) {
        if (type == 2) {
            pnt = rpnt * (int) (pedestrand() * 256.0f);
        }
        ped = &pedest[p];
        for (lp2 = p; lp2 < 448; lp2++) {
            if (ped->type == 0) {
                memset(ped, 0, sizeof(*ped));
                pgen->peds_created++;

                if (pedestrand() < 0.5f) {
                    ped->splinedir = dir1;
                } else {
                    ped->splinedir = dir2;
                }
                PEDEST_changeanim(ped, PEDANIM_WALK);
                ped->nextanim = PEDANIM_NULL;
                ped->nextanim_enabled = 0;
                ped->cardist = 64000.0f;
                ped->animrate = pedest_animlist[ped->anim].animrate;
                ped->animframe = 0.0f;
                ped->pednum = p;
                ped->type = lastpedtype % 10 + 1;
                lastpedtype++;
                ped->info = pgen;
                // pnt counts 2048 to a section. guess: splinepos should be the whole rest, not only its lowest 8 bits
                ped->srcpnt = pnt / 2048;

                ped->splinepos = (pnt & 0xFF) / 256.0f;
                ped->spline = spl;
                ped->destpnt = ped->srcpnt + ped->splinedir;
                if (ped->destpnt >= pedspline[ped->spline].numpoints) {
                    ped->destpnt = 0;
                }
                if (ped->destpnt < 0) {
                    ped->destpnt = pedspline[ped->spline].numpoints - 1;
                }
                ped->destpntpos.x = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].x;
                ped->destpntpos.y = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].y;
                ped->destpntpos.z = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].z;

                ped->spd = pedestrand() * 0.04f + 0.055f;
                PEDEST_calcsplinepoints(ped);

                z = ped->splinepos - (int) ped->splinepos;
                ped->x = ped->srcpntpos.x + (ped->destpntpos.x - ped->srcpntpos.x) * z;
                ped->y = ped->srcpntpos.y + (ped->destpntpos.y - ped->srcpntpos.y) * z;
                ped->z = ped->srcpntpos.z + (ped->destpntpos.z - ped->srcpntpos.z) * z;

                ped->roty = ped->dang;

                ped->movespeed = lp2 + 32;
                if (ped->movespeed > 512) {
                    ped->movespeed = 512;
                }
                if (firsttime == 0) {
                    ped->inactivelist = 2;
                } else {
                    ped->inactivelist = 0;
                }
                break;
            }
            ped++;
            p++;
        }
        pnt += gap;
        if (pnt > (ln - 1) * 256) {
            pnt -= (ln - 1) * 256;
        }
    }
}

/*
================
PEDEST_procgens

Fills the paths that come near the player's car with pedestrians and clears those that are far away.
================
*/
void PEDEST_procgens(void)
{
    NUVEC splpos;
    NUVEC vehpos;
    float dx;
    float dz;
    float dist;
    float d1;
    float d2;
    PEDEST_pedestgen_struct *pgen;
    int lp;

    vehpos.x = pedvehicle.x;
    vehpos.y = pedvehicle.y;
    vehpos.z = pedvehicle.z;

    d1 = PEDEST_activeinnerrange * activeouterrange * 2.0f;
    d2 = PEDEST_activeinnerrange * activeouterrange * 3.0f;
    pgen = pedestgen;

    for (lp = 0; lp < total_pedsplines; lp++) {
        if (pgen->status & 0x1) {
            splpos.x = pedspline[lp].center.x;
            splpos.y = pedspline[lp].center.y;
            splpos.z = pedspline[lp].center.z;
            dx = vehpos.x - splpos.x;
            dz = vehpos.z - splpos.z;
            dist = dx * dx + dz * dz;
            if (pedspline[lp].radius * pedspline[lp].radius + d1 > dist) {
                if (pedspline[lp].inrange == 0) {
                    pedspline[lp].inrange = 1;
                    if (pgen->peds_created < pgen->total_peds) {
                        PEDEST_setup_ped(pgen, 1);
                    }
                } else if (pgen->peds_created < pgen->total_peds) {
                    PEDEST_setup_ped(pgen, 2);
                }
            } else if (pgen->peds_created) {
                if (pedspline[lp].radius * pedspline[lp].radius + d2 < dist) {
                    pedspline[lp].inrange = 0;
                    PEDEST_remove_ped_fromgen(pgen);
                }
            }
        }

        pgen++;
    }
}

/*
================
PEDEST_checkdestpoint

Looks for a direction in which a pedestrian at pedpos can run without leaving its section of the path. It
begins with ang and turns by 72 degrees up to four times. Returns the angle, the distance to the edge (1 is
runawaydist) and the number of the edge; 0 is the one at the houses.
================
*/
PEDEST_disthit_struct PEDEST_checkdestpoint(PEDEST_pedest_struct *ped, NUVEC *pedpos, int ang)
{
    NUVEC *pos[8];
    NUVEC pedvec;
    NUVEC lnevec;
    NUVEC lnepos;
    PEDEST_disthit_struct hitinfo;
    float dh[4];
    int da[4];
    int dl[4];
    float disthit;
    float int1;
    float int2;
    float dx;
    float dz;
    float cs;
    float sn;
    int mx;
    int lp;
    int a;
    int t;
    int tp;
    int linehit;
    int p[4];

    mx = pedspline[ped->spline].numpoints - 1;
    p[0] = ped->destpnt - ped->splinedir;
    p[1] = ped->destpnt;
    if (p[0] < 0) {
        p[0] = mx;
    }
    if (p[0] > mx) {
        p[0] = 0;
    }
    // the outline of this section of the path
    pos[0] = pedspline[ped->spline].pts[p[1]].pnt;
    pos[1] = pedspline[ped->spline].pts[p[0]].pnt;
    pos[2] = &pedspline[ped->spline].pts[p[0]].pnt[1];
    pos[3] = &pedspline[ped->spline].pts[p[0]].pnt[2];
    pos[4] = &pedspline[ped->spline].pts[p[1]].pnt[2];
    pos[5] = &pedspline[ped->spline].pts[p[1]].pnt[1];

    tp = 0;
    dh[0] = 0.0f;
    da[0] = 0;
    dl[0] = 0;
    linehit = 64000;
    for (a = 0; a < 5; a++) {
        sn = SIN16(ang);
        cs = COS16(ang);
        pedvec.x = runawaydist * sn;
        pedvec.y = 0.0f;
        pedvec.z = runawaydist * cs;

        disthit = 64000.0f;
        for (lp = 0; lp < 6; lp++) {
            lnepos.x = pos[lp]->x;
            lnepos.y = pos[lp]->y;
            lnepos.z = pos[lp]->z;
            t = lp + 1;
            if (t >= 6) {
                t = 0;
            }
            lnevec.x = pos[t]->x - pos[lp]->x;
            lnevec.y = pos[t]->y - pos[lp]->y;
            lnevec.z = pos[t]->z - pos[lp]->z;
            NuLineLineIntersect(pedpos, &pedvec, &lnepos, &lnevec, &int1, &int2);
            if (int2 >= 0.0f && int2 <= 1.0f && int1 >= 0.0f && int1 <= disthit) {
                disthit = int1;
                linehit = lp;
            }
        }
        if (disthit < 64000.0f) {
            dh[tp] = disthit;
            da[tp] = ang;
            dl[tp] = linehit;
            tp++;
            if (tp >= 3) {
                break;
            }
        }
        if (ped->viewcone == 1) {
            ang += 13107;
        } else {
            ang -= 13107;
        }
    }
    // the first direction is too short: take the last long one, or the longest.
    // BUG: dh[1] and dh[2] have no value when fewer than three directions meet an edge
    t = 0;
    if (dh[0] < 2.5f && tp && dl[0]) {
        for (a = 0; a < tp; a++) {
            if (dh[a] > 1.5f) {
                t = a;
            }
        }
        if (t == 0) {
            if (dh[0] > dh[1] && dh[0] > dh[2]) {
                t = 0;
            } else if (dh[1] > dh[0] && dh[1] > dh[2]) {
                t = 1;
            } else {
                t = 2;
            }
        }
    }

    disthit = dh[t];
    ang = da[t];
    linehit = dl[t];
    if (disthit >= 64000.0f) {
        dx = ped->srcpntpos.x - pedpos->x;
        dz = ped->srcpntpos.z - pedpos->z;
        ang = NuAtan2D(dx, dz);
        disthit = NuFsqrt(dx * dx + dz * dz);
    }
    hitinfo.angle = ang;
    hitinfo.distance = disthit;
    hitinfo.linehit = linehit;
    return hitinfo;
}

/*
================
PEDEST_returntooldpoint

Lets a pedestrian that stood at a wall walk back to where it was before it ran away.
================
*/
void PEDEST_returntooldpoint(PEDEST_pedest_struct *ped)
{
    float xd;
    float zd;

    ped->splinepos = 0.0f;
    ped->srcpntpos.x = ped->x;
    ped->srcpntpos.y = ped->y;
    ped->srcpntpos.z = ped->z;

    ped->destpntpos.x = ped->oldx;
    ped->destpntpos.y = ped->oldy;
    ped->destpntpos.z = ped->oldz;
    ped->spd = 0.1f;
    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);
    ped->splinelen = NuFsqrt(xd * xd + zd * zd);
    ped->splinespd = ped->spd / ped->splinelen;
    ped->onspline = 5;

    PEDEST_changeanim(ped, PEDANIM_WALK);
    ped->nextanim = PEDANIM_NULL;
    ped->nextanim_enabled = 0;
}

/*
================
PEDEST_returntospline

Lets a pedestrian walk from where it is to the next point of its path.
================
*/
void PEDEST_returntospline(PEDEST_pedest_struct *ped)
{
    float xd;
    float zd;

    ped->splinepos = 0.0f;
    ped->srcpntpos.x = ped->x;
    ped->srcpntpos.y = ped->y;
    ped->srcpntpos.z = ped->z;

    ped->destpntpos.x = pedspline[ped->spline].pts[ped->destpnt].pnt[1].x;
    ped->destpntpos.y = pedspline[ped->spline].pts[ped->destpnt].pnt[1].y;
    ped->destpntpos.z = pedspline[ped->spline].pts[ped->destpnt].pnt[1].z;
    ped->spd = 0.1f;
    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);
    ped->splinelen = NuFsqrt(xd * xd + zd * zd);
    ped->splinespd = ped->spd / ped->splinelen;
    ped->onspline = 3;

    PEDEST_changeanim(ped, PEDANIM_WALK);
    ped->nextanim = PEDANIM_NULL;
    ped->nextanim_enabled = 0;
}

float divedistance = 24.0f;
float divespeed = 0.6f;

/*
================
PEDEST_dive

Lets a pedestrian dive out of the way of a car and cry out. It jumps towards the first point that is far
enough away: its target, a point in the middle of the path or one at the edge that isn't at the houses.
Nothing happens for 180 of its moves after a dive.
================
*/
void PEDEST_dive(PEDEST_pedest_struct *ped)
{
    float xd;
    float zd;
    float x;
    float z;
    float divedistsquared;

    if (ped->divecounter) {
        return;
    }
    ped->divecounter = 180;

    divedistsquared = divedistance * divedistance;

    x = ped->destpntpos.x;
    z = ped->destpntpos.z;
    xd = ped->x - x;
    zd = ped->z - z;
    if (!(ped->anim == PEDANIM_RUN && xd * xd + zd * zd > divedistsquared)) {
        if (xd * xd + zd * zd < divedistsquared) {
            x = pedspline[ped->spline].pts[ped->destpnt].pnt[1].x;
            z = pedspline[ped->spline].pts[ped->destpnt].pnt[1].z;
            xd = ped->x - x;
            zd = ped->z - z;
            if (xd * xd + zd * zd < divedistsquared) {
                x = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].x;
                z = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].z;
                xd = ped->x - x;
                zd = ped->z - z;
                if (xd * xd + zd * zd < divedistsquared) {
                    x = pedspline[ped->spline].pts[ped->destpnt].pnt[2].x;
                    z = pedspline[ped->spline].pts[ped->destpnt].pnt[2].z;
                    xd = ped->x - x;
                    zd = ped->z - z;
                    if (xd * xd + zd * zd < divedistsquared) {
                        x = pedspline[ped->spline].pts[ped->srcpnt].pnt[2].x;
                        z = pedspline[ped->spline].pts[ped->srcpnt].pnt[2].z;
                        xd = ped->x - x;
                        zd = ped->z - z;
                        if (xd * xd + zd * zd < divedistsquared) {
                            xd = ped->x - pedspline[ped->spline].pts[ped->srcpnt].centerx;
                            zd = ped->z - pedspline[ped->spline].pts[ped->srcpnt].centerz;
                        }
                    }
                }
            }
        }
    }

    ped->dang = (NuAtan2D(xd, zd) - 0x8000) & 0xFFFF;
    ped->roty = ped->dang;

    ped->splinepos = 0.0f;
    ped->srcpntpos.x = ped->x;
    ped->srcpntpos.y = ped->y;
    ped->srcpntpos.z = ped->z;

    xd = SIN16(ped->dang) * divedistance;
    zd = COS16(ped->dang) * divedistance;
    ped->destpntpos.x = ped->x + xd;
    ped->destpntpos.y = ped->y;
    ped->destpntpos.z = ped->z + zd;
    ped->spd = divespeed;
    xd = ped->destpntpos.x - ped->srcpntpos.x;
    zd = ped->destpntpos.z - ped->srcpntpos.z;
    ped->dang = NuAtan2D(xd, zd);
    ped->splinelen = NuFsqrt(xd * xd + zd * zd);
    ped->splinespd = ped->spd / ped->splinelen;
    ped->onspline = 4;

    PEDEST_changeanim(ped, PEDANIM_DIVE);
    ped->nextanim = PEDANIM_NULL;
    ped->nextanim_enabled = 0;
    if (ped->type == 1) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_dress_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        // the original stores the counter a second time here, though an unsigned short needs no mask
        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 2) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_hat_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 3) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_police_jump_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 4) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 5) {
        Wreckless_Sound.Dim_Sum.Fire_And_Forget.play_dimsum_stand_run_over =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 6) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 7) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_shirt_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 8) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 9) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shirt_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 10) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_suit_hop_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    }
}

/*
================
PEDEST_calclinepos

Returns where pos lies along the line from pnt1 to pnt2, seen from above: 0 is pnt1, 1 is pnt2.
================
*/
float PEDEST_calclinepos(NUVEC pnt1, NUVEC pnt2, NUVEC pos)
{
    float dx;
    float dz;
    float ln;
    float sn;
    float cs;
    float z;
    int ang;

    dx = pnt1.x - pnt2.x;
    dz = pnt1.z - pnt2.z;
    ln = NuFsqrt(dx * dx + dz * dz);
    if (ln < 0.001f) {
        ln = 0.001f;
    }
    ang = NuAtan2D(dx, dz);
    dx = pnt1.x - pos.x;
    dz = pnt1.z - pos.z;
    sn = SIN16((0x10000 - ang) & 0xFFFF);
    cs = COS16((0x10000 - ang) & 0xFFFF);
    z = -(dx * sn) + dz * cs;
    z /= ln;
    return z;
}

/*
================
PEDEST_avoidcar

Lets a pedestrian that a car is heading for run away and cry out. Where a wall stands at the edge of the path
it runs there and presses itself against it. When there is no room it stays.
================
*/
void PEDEST_avoidcar(PEDEST_pedest_struct *ped)
{
    NUVEC ps;
    NUVEC pedpos;
    NUVEC pedvec;
    NUVEC pnt1;
    NUVEC pnt2;
    NUVEC dirvec;
    NUVEC p1;
    NUVEC p2;
    PEDEST_disthit_struct hitinfo;
    float sn;
    float cs;
    float cx;
    float cz;
    float dx;
    float dy;
    float dz;
    float disthit;
    float linepos;
    float lnp;
    float frac;
    int ang;
    int pnt;
    int p;
    int bits;
    int wd;
    int wn;
    int t;

    cx = pedvehicle.x;
    cz = pedvehicle.z;
    dx = cx - ped->x;
    dz = cz - ped->z;
    ang = NuAtan2D(dx, dz);
    if (ped->viewcone == 1) {
        ang += 0x4000;
    } else {
        ang -= 0x4000;
    }
    pedpos.x = ped->x;
    pedpos.y = ped->y;
    pedpos.z = ped->z;

    hitinfo = PEDEST_checkdestpoint(ped, &pedpos, ang);
    disthit = hitinfo.distance;
    ang = hitinfo.angle;
    if (disthit > runawaydist) {
        disthit = runawaydist;
        hitinfo.linehit = 1;
    }

    if (disthit >= 2.0f || hitinfo.linehit == 0) {
        sn = SIN16(ang);
        cs = COS16(ang);
        pedvec.x = runawaydist * sn;
        pedvec.y = 0.0f;
        pedvec.z = runawaydist * cs;

        dx = ped->x + pedvec.x * disthit;
        dy = ped->y + pedvec.y * disthit;
        dz = ped->z + pedvec.z * disthit;

        if (hitinfo.linehit == 0) {
            ps.x = dx;
            ps.z = dz;
            if (ped->splinedir > 0) {
                pnt = ped->srcpnt;
                p = ped->destpnt;
            } else {
                p = ped->srcpnt;
                pnt = ped->destpnt;
            }
            pnt1.x = pedspline[ped->spline].pts[pnt].pnt[0].x;
            pnt1.z = pedspline[ped->spline].pts[pnt].pnt[0].z;
            pnt2.x = pedspline[ped->spline].pts[p].pnt[0].x;
            pnt2.z = pedspline[ped->spline].pts[p].pnt[0].z;
            linepos = PEDEST_calclinepos(pnt1, pnt2, ps);
            bits = (int) (linepos * 5.0f);
            if (bits < 0) {
                bits = 0;
            }
            bits *= 6;
            wd = ((pedspline[ped->spline].pts[pnt].walldist >> bits) & 0x3F) - 32;
            if (bits < 18) {
                // BUG: the next distance is 6 bits further on, not 4 (see PEDEST_drawwallsplinelimits)
                wn = ((pedspline[ped->spline].pts[pnt].walldist >> (bits + 4)) & 0x3F) - 32;
            } else {
                t = pnt + 1;
                if (pedspline[ped->spline].numpoints <= t) {
                    t = 0;
                }
                wn = (pedspline[ped->spline].pts[t].walldist & 0x3F) - 32;
            }

            if ((wd < 0 && wn < 0) || (wd > 0 && wn > 0)) {
                dirvec.x = pnt2.x - pnt1.x;
                dirvec.z = pnt2.z - pnt1.z;
                dx = pnt1.x - pnt2.x;
                dz = pnt1.z - pnt2.z;
                ang = NuAtan2D(dx, dz);
                ang -= 0x4000;
                sn = SIN16(ang);
                cs = COS16(ang);

                p = (int) (linepos * 5.0f);
                lnp = p * 0.2f;
                p1.x = pnt1.x + dirvec.x * lnp;
                p1.z = pnt1.z + dirvec.z * lnp;
                lnp = (p + 1) * 0.2f;
                p2.x = pnt1.x + dirvec.x * lnp;
                p2.z = pnt1.z + dirvec.z * lnp;
                p1.x += sn * wd;
                p1.z += cs * wd;
                p2.x += sn * wn;
                p2.z += cs * wn;

                frac = linepos * 5.0f - p;
                dx = p1.x + (p2.x - p1.x) * frac;
                dz = p1.z + (p2.z - p1.z) * frac;

                ped->oldx = ped->x;
                ped->oldy = ped->y;
                ped->oldz = ped->z;
            } else {
                hitinfo.linehit = 1;
            }
        }

        ped->splinepos = 0.0f;
        ped->srcpntpos.x = ped->x;
        ped->srcpntpos.y = ped->y;
        ped->srcpntpos.z = ped->z;
        ped->destpntpos.x = dx;
        ped->destpntpos.y = dy;
        ped->destpntpos.z = dz;

        dx = ped->destpntpos.x - ped->srcpntpos.x;
        dz = ped->destpntpos.z - ped->srcpntpos.z;
        ped->dang = NuAtan2D(dx, dz);
        ped->splinelen = NuFsqrt(dx * dx + dz * dz);
        ped->nextanim_enabled = 0;
        ped->nextanim = PEDANIM_IDLE;
        ped->splinespd = ped->spd * 8.0f / ped->splinelen;
        PEDEST_changeanim(ped, PEDANIM_RUN);
        if (hitinfo.linehit == 0) {
            ped->nextanim = PEDANIM_IDLE_WALL;
        } else {
            ped->nextanim = PEDANIM_IDLE;
        }
        ped->onspline = 2;
        ped->pause = 0;
        ped->avoid = (int) (pedestrand() * 60.0f) + 120;
        if (ped->type == 1) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_dress_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            // the original stores the counter a second time here, though an unsigned short needs no mask
            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 2) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_hat_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 3) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_police_jump_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 4) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 5) {
            Wreckless_Sound.Dim_Sum.Fire_And_Forget.play_dimsum_stand_run_over =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 6) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 7) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_shirt_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 8) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 9) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shirt_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        } else if (ped->type == 10) {
            Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_suit_hop_out_of_the_way =
                    ped->pednum + (PED_global_id << 16);
            ped->global_id = PED_global_id++;

            PED_global_id &= 0xFFFF;
            if (PED_global_id > 65534) {
                PED_global_id = 0;
            }
        }
        return;
    }

    ped->nextanim_enabled = 0;
    ped->nextanim = PEDANIM_NULL;
}

/*
================
testPEDEST_checksplinebox

Fetches the corners of a section of the pedestrian's path and does nothing with them. guess: the beginning of
a test.
================
*/
int testPEDEST_checksplinebox(PEDEST_pedest_struct *ped, int pnt1, int splinedir)
{
    NUVEC pos0;
    NUVEC pos1;
    NUVEC pos2;
    NUVEC pos3;
    int pnt2;

    pnt2 = pnt1 + splinedir;
    if (pnt2 >= pedspline[ped->spline].numpoints) {
        pnt2 = 0;
    }
    if (pnt2 < 0) {
        pnt2 = pedspline[ped->spline].numpoints - 1;
    }
    pos0.x = pedspline[ped->spline].pts[pnt1].pnt[0].x;
    pos0.y = pedspline[ped->spline].pts[pnt1].pnt[0].y;
    pos0.z = pedspline[ped->spline].pts[pnt1].pnt[0].z;
    pos1.x = pedspline[ped->spline].pts[pnt1].pnt[2].x;
    pos1.y = pedspline[ped->spline].pts[pnt1].pnt[2].y;
    pos1.z = pedspline[ped->spline].pts[pnt1].pnt[2].z;
    pos2.x = pedspline[ped->spline].pts[pnt2].pnt[2].x;
    pos2.y = pedspline[ped->spline].pts[pnt2].pnt[2].y;
    pos2.z = pedspline[ped->spline].pts[pnt2].pnt[2].z;
    pos3.x = pedspline[ped->spline].pts[pnt2].pnt[0].x;
    pos3.y = pedspline[ped->spline].pts[pnt2].pnt[0].y;
    pos3.z = pedspline[ped->spline].pts[pnt2].pnt[0].z;

    return 0;
}

/*
================
PEDEST_checksplinebox

Returns 1 when the pedestrian is inside the section of its path that goes from pnt1 to the next point in the
direction splinedir, otherwise 0.
================
*/
int PEDEST_checksplinebox(PEDEST_pedest_struct *ped, int pnt1, int splinedir)
{
    NUVEC *pos[4];
    int pnt2;

    pnt2 = pnt1 + splinedir;
    if (pnt2 >= pedspline[ped->spline].numpoints) {
        pnt2 = 0;
    }
    if (pnt2 < 0) {
        pnt2 = pedspline[ped->spline].numpoints - 1;
    }

    pos[0] = pedspline[ped->spline].pts[pnt2].pnt;
    pos[1] = &pedspline[ped->spline].pts[pnt2].pnt[2];
    pos[2] = &pedspline[ped->spline].pts[pnt1].pnt[2];
    pos[3] = pedspline[ped->spline].pts[pnt1].pnt;

    if (insideline(ped->x, ped->z, pos[0]->x, pos[0]->z, pos[1]->x, pos[1]->z) == 1) {
        if (insideline(ped->x, ped->z, pos[1]->x, pos[1]->z, pos[2]->x, pos[2]->z) == 1) {
            if (insideline(ped->x, ped->z, pos[2]->x, pos[2]->z, pos[3]->x, pos[3]->z) == 1) {
                if (insideline(ped->x, ped->z, pos[3]->x, pos[3]->z, pos[0]->x, pos[0]->z) == 1) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

/*
================
PEDEST_findclosestsplinepoint

Returns the point of its path in whose section the pedestrian is, or -1. The search starts at its two points
and goes both ways.
================
*/
int PEDEST_findclosestsplinepoint(PEDEST_pedest_struct *ped)
{
    int lp;
    int point;
    int pnt1;
    int pnt2;
    int mx;

    mx = pedspline[ped->spline].numpoints;
    pnt1 = ped->srcpnt;
    pnt2 = ped->destpnt;

    point = -1;
    lp = 0;
    while (point == -1 && lp < mx) {
        if (PEDEST_checksplinebox(ped, pnt1, 1)) {
            point = pnt1;
            break;
        } else if (PEDEST_checksplinebox(ped, pnt2, 1)) {
            point = pnt2;
            break;
        } else {
            pnt1 -= ped->splinedir;
            if (pnt1 >= mx) {
                pnt1 = 0;
            }
            if (pnt1 < 0) {
                pnt1 = mx - 1;
            }
            pnt2 += ped->splinedir;
            if (pnt2 >= mx) {
                pnt2 = 0;
            }
            if (pnt2 < 0) {
                pnt2 = mx - 1;
            }
        }
        lp += 2;
    }
    return point;
}

/*
================
PEDEST_rotatetowall

Turns a pedestrian so that it stands with its back to the houses, at a right angle to its section of the path.
================
*/
void PEDEST_rotatetowall(PEDEST_pedest_struct *ped)
{
    float dx;
    float dz;
    float x1 = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].x;
    float z1 = pedspline[ped->spline].pts[ped->srcpnt].pnt[1].z;
    float x2 = pedspline[ped->spline].pts[ped->destpnt].pnt[1].x;
    float z2 = pedspline[ped->spline].pts[ped->destpnt].pnt[1].z;

    if (ped->splinedir > 0) {
        dx = x1 - x2;
        dz = z1 - z2;
    } else {
        dx = x2 - x1;
        dz = z2 - z1;
    }
    ped->dang = (NuAtan2D(dx, dz) + 0x4000) & 0xFFFF;
}

/*
================
PEDEST_viewwall

Draws lines and circles that show where a pedestrian would meet the wall, for the developers. It still reads
the distances as eight values of four bits; PEDEST_checkwallspline writes five of six bits.
================
*/
void PEDEST_viewwall(PEDEST_pedest_struct *ped, NUVEC linevec)
{
    NUVEC ps;
    NUVEC pedpos;
    NUVEC pnt1;
    NUVEC pnt2;
    NUVEC dirvec;
    NUVEC p1;
    NUVEC p2;
    float sn;
    float cs;
    float dx;
    float dz;
    float linepos;
    float lnp;
    float frac;
    int ang;
    int pnt;
    int p;
    int bits;
    int wd;
    int wn;

    ps.x = ped->x;
    ps.z = ped->z;
    if (ped->splinedir > 0) {
        pnt = ped->srcpnt;
        p = ped->destpnt;
    } else {
        p = ped->srcpnt;
        pnt = ped->destpnt;
    }
    pnt1.x = pedspline[ped->spline].pts[pnt].pnt[0].x;
    pnt1.z = pedspline[ped->spline].pts[pnt].pnt[0].z;
    pnt2.x = pedspline[ped->spline].pts[p].pnt[0].x;
    pnt2.z = pedspline[ped->spline].pts[p].pnt[0].z;
    linepos = PEDEST_calclinepos(pnt1, pnt2, ps);
    bits = (int) (linepos * 7.0f);
    if (bits < 0) {
        bits = 0;
    }
    if (bits > 7) {
        bits = 7;
    }
    bits *= 4;
    wd = (pedspline[ped->spline].pts[pnt].walldist >> bits) & 0xF;
    wn = (pedspline[ped->spline].pts[pnt].walldist >> (bits + 4)) & 0xF;
    if (wd == 15 || wn == 15) {
        return;
    }

    dirvec.x = pnt2.x - pnt1.x;
    dirvec.z = pnt2.z - pnt1.z;
    dx = pnt1.x - pnt2.x;
    dz = pnt1.z - pnt2.z;
    ang = NuAtan2D(dx, dz);
    ang -= 0x4000;
    sn = SIN16(ang);
    cs = COS16(ang);

    p = (int) (linepos * 7.0f);
    lnp = p * (1.0f / 7.0f);
    p1.x = pnt1.x + dirvec.x * lnp;
    p1.y = linevec.y;
    p1.z = pnt1.z + dirvec.z * lnp;
    lnp = (p + 1) * (1.0f / 7.0f);
    p2.x = pnt1.x + dirvec.x * lnp;
    p2.y = linevec.y;
    p2.z = pnt1.z + dirvec.z * lnp;
    EDITOR_drawcircle(&p1, 0.5f, EDIT_ORANGE);
    EDITOR_drawcircle(&p2, 0.5f, EDIT_PURPLE);
    p1.x += sn * wd;
    p1.z += cs * wd;
    p2.x += sn * wn;
    p2.z += cs * wn;
    EDITOR_drawcircle(&p1, 0.5f, EDIT_ORANGE);
    EDITOR_drawcircle(&p2, 0.5f, EDIT_PURPLE);
    frac = linepos * 7.0f - p;
    dx = p1.x + (p2.x - p1.x) * frac;
    dz = p1.z + (p2.z - p1.z) * frac;

    pedpos.x = dx;
    pedpos.y = linevec.y;
    pedpos.z = dz;
    EDITOR_drawline(&linevec, &pedpos, EDIT_YELLOW);
    EDITOR_drawcircle(&pedpos, 1.0f, EDIT_MAGENTA);
}

float pedyvel = 0.75f;
float ped_gravity = -0.03f;
float pedfrict = 0.925f;
float pedycheck = 4.0f;
float pedfrigcolspd = 0.5f;

/*
================
PEDEST_carhit

Throws a pedestrian away from the player's car, in the direction and with the speed of the car, and lets it
cry out. Gravity and removal follow in PEDEST_carmoveped.
================
*/
void PEDEST_carhit(PEDEST_pedest_struct *ped)
{
    float spd;
    float carspd;
    float xd;
    float zd;
    int ang;

    carspd = NuFsqrt(pedvehicle.xvel * pedvehicle.xvel + pedvehicle.zvel * pedvehicle.zvel);
    spd = carspd * pedfrigcolspd;

    xd = ped->x - pedvehicle.x;
    zd = ped->z - pedvehicle.z;
    ang = NuAtan2D(xd, zd);

    ped->xm = pedvehicle.xvel + SIN16(ang) * carspd * 0.2f;
    ped->zm = pedvehicle.zvel + COS16(ang) * carspd * 0.2f;

    ped->carhit = 720;
    ped->ym = pedyvel * spd;
    ped->oldx = ped->x;
    ped->oldy = ped->y;
    ped->oldz = ped->z;
    ped->carhitid = peds_hitbycar;
    peds_hitbycar++;
    ped->yfloor = 65000.0f;
    if (ped->anim != PEDANIM_DIVE) {
        PEDEST_changeanim(ped, PEDANIM_CARHIT);
    }

    if (ped->type == 1) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_dress_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        // the original stores the counter a second time here, though an unsigned short needs no mask
        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 2) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_hat_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 3) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_police_jump_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 4) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 5) {
        Wreckless_Sound.Dim_Sum.Fire_And_Forget.play_dimsum_stand_run_over =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 6) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 7) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_woman_in_shirt_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 8) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shorts_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 9) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_shirt_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    } else if (ped->type == 10) {
        Wreckless_Sound.Pedest.Fire_And_Forget.play_pedest_man_in_suit_dive_out_of_the_way =
                ped->pednum + (PED_global_id << 16);
        ped->global_id = PED_global_id++;

        PED_global_id &= 0xFFFF;
        if (PED_global_id > 65534) {
            PED_global_id = 0;
        }
    }
}

float pedsphere = 8.0f;

/*
================
PEDEST_carmoveped

Moves a pedestrian that a car has hit: it flies, falls and slides to a stop. After its time has run out it is
removed. The height of the ground is measured every third frame.
================
*/
void PEDEST_carmoveped(PEDEST_pedest_struct *ped)
{
    NUVEC ps;
    float y;

    if (ped->carhit > 1) {
        ped->carhit--;
        if (ped->carhit < 2) {
            ped->carhit = 1;
            if (ped->dying == 0) {
                ped->dying = 60;
            }
        }
    }
    if (ped->dying) {
        ped->dying--;
        if (ped->dying <= 0) {
            ped->dying = 0;
            PEDEST_remove_ped(ped);
            if (ped->carhitid != 255) {
                peds_hitbycar--;
            }
            ped->carhitid = 255;
        }
    }

    if (ped->yfloor >= 65000.0f || (pedest_counter + ped->carhitid) % 3 == 0) {
        ps.x = ped->x;
        ps.y = ped->y + 12.0f;
        ps.z = ped->z;
        y = NewShadow(&ps, 0.0f, 0.0f, 0);
        ped->yfloor = y;
    } else {
        y = ped->yfloor;
    }

    ped->oldx = ped->x;
    ped->oldy = ped->y;
    ped->oldz = ped->z;
    ped->x += ped->xm;
    ped->z += ped->zm;
    ped->y += ped->ym;
    if (ped->y > y) {
        ped->ym += ped_gravity;
    } else {
        ped->xm *= pedfrict;
        ped->zm *= pedfrict;
        if (NuFabs(ped->xm) + NuFabs(ped->zm) < 0.01f) {
            ped->xm = 0.0f;
            ped->zm = 0.0f;
            if (ped->carhitid != 255) {
                peds_hitbycar--;
            }
            ped->carhitid = 255;
        }
    }
    if (ped->y < y) {
        ped->y = y;
    }
}

int frigsort = 1;
int frigshadow = 1;

/*
================
PEDEST_moveped

Moves a pedestrian that hasn't been hit: it reacts to the cars of the players and goes on along its path. The
longer the camera hasn't seen it, the fewer frames it is moved in, with longer steps. While the player is on
foot nobody runs away.
================
*/
void PEDEST_moveped(PEDEST_pedest_struct *ped)
{
    int ad;
    int spd;
    int checkcar;
    float dx;
    float dz;
    float dist;
    float z;

    checkcar = 0;

    ad = ped->movespeed >> 5;
    if (ad <= 0) {
        ad = 1;
    }
    if ((pedest_counter + ped->pednum) % ad != 0) {
        return;
    }
    if (ped->divecounter) {
        ped->divecounter--;
    }

    if (on_foot_now == 0) {
        if (ped->anim == PEDANIM_DIVE && ped->divecounter == 0) {
            if (ped->cardist > 2304.0f) {
                PEDEST_returntospline(ped);
                ped->pause = 0;
            }
            if (ped->pause) {
                ped->pause = 60;
            }
        }
        if (ped->anim == PEDANIM_IDLE_WALL) {
            if (ped->cardist < 81.0f) {
                checkcar = 1;
            }
            if (ped->cardist < 1024.0f) {
                ped->pause = 240;
            }
        } else if (ped->cardist < 1024.0f) {
            if (ped->cardist < 256.0f) {
                checkcar = 1;
            } else if (ped->onspline == 1) {
                if (ped->reversedcount == 0) {
                    ped->reversedcount = 30;
                    PEDEST_reversesplinepoints(ped);
                    PEDEST_changeanim(ped, PEDANIM_WALK);
                }
            }
        } else if (ped->reversedcount) {
            ped->reversedcount--;
        }
        if (checkcar) {
            if (ped->anim != PEDANIM_DIVE && ped->cardist < 81.0f
                    && NuFabs(pedvehicle.xvel) + NuFabs(pedvehicle.zvel) > 0.15f) {
                game_pedest_hit++;
            }
            if (peds_hitbycar < 6 && ped->cardist < 81.0f
                    && NuFabs(pedvehicle.xvel) + NuFabs(pedvehicle.zvel) > 0.15f) {
                PEDEST_carhit(ped);
                return;
            }
            if (ped->anim != PEDANIM_DIVE && ped->anim != PEDANIM_CARHIT) {
                PEDEST_dive(ped);
            }
        }

        if (TWO_PLAYER) {
            if (ped->anim != PEDANIM_DIVE && ped->anim != PEDANIM_CARHIT) {
                dx = ped->x - vehicle[1].pos.x;
                dz = ped->z - vehicle[1].pos.z;
                dist = dx * dx + dz * dz;
                if (dist < 256.0f) {
                    if (peds_hitbycar < 6 && dist < 81.0f
                            && NuFabs(vehicle[1].linear_velocity.x) + NuFabs(vehicle[1].linear_velocity.z) > 0.15f) {
                        pedvehicle.x = vehicle[1].pos.x;
                        pedvehicle.z = vehicle[1].pos.z;
                        pedvehicle.xvel = vehicle[1].linear_velocity.x;
                        pedvehicle.zvel = vehicle[1].linear_velocity.z;
                        PEDEST_carhit(ped);
                        pedvehicle.x = vehicle[0].pos.x;
                        pedvehicle.z = vehicle[0].pos.z;
                        pedvehicle.xvel = vehicle[0].linear_velocity.x;
                        pedvehicle.zvel = vehicle[0].linear_velocity.z;
                        return;
                    }
                    if (ped->anim != PEDANIM_DIVE && ped->anim != PEDANIM_CARHIT) {
                        PEDEST_dive(ped);
                    }
                }
            }
        }
    }

    if (ped->dying) {
        ped->dying--;
        if (ped->dying <= 0) {
            ped->dying = 0;
            PEDEST_remove_ped(ped);
        }
    }
    if (ped->collisioncounter > 180) {
        if (ped->dying == 0) {
            ped->dying = 60;
        }
        return;
    }
    if (ped->pause) {
        ped->lifecounter++;
        if (ped->lifecounter > 960) {
            if (ped->dying == 0) {
                ped->dying = 60;
            }
            return;
        }
        ped->pause--;
        if (ped->pause <= 0) {
            ped->pause = 0;
        }
    } else {
        if (ped->viewcone && ped->avoid == 0 && on_foot_now == 0) {
            PEDEST_avoidcar(ped);
        }
        if (ped->onspline == 2) {
            if (ped->avoid) {
                ped->avoid--;
                if (ped->avoid <= 0) {
                    ped->avoid = 0;
                    if (ped->anim == PEDANIM_IDLE_WALL) {
                        PEDEST_returntooldpoint(ped);
                    } else {
                        PEDEST_returntospline(ped);
                    }
                }
            }
        }

        ped->splinepos += ped->splinespd * ad;
        if (ped->splinepos >= 1.0f) {
            switch (ped->onspline) {
            // it follows its path, or has come back to it
            case 1:
            case 3:
            default:
                ped->splinepos -= 1.0f;
                ped->srcpnt = ped->destpnt;
                ped->destpnt += ped->splinedir;
                if (ped->destpnt >= pedspline[ped->spline].numpoints) {
                    ped->destpnt = 0;
                }
                if (ped->destpnt < 0) {
                    ped->destpnt = pedspline[ped->spline].numpoints - 1;
                }
                PEDEST_calcsplinepoints(ped);
                PEDEST_changeanim(ped, PEDANIM_WALK);
                break;
            // it is back where it was before it ran to a wall
            case 5:
                PEDEST_returntospline(ped);
                break;
            // it has run away from a car, and waits there
            case 2:
                if (ped->nextanim) {
                    ped->animframe = 0.0f;
                    ped->anim = ped->nextanim;
                    ped->nextanim_enabled = 0;
                    ped->nextanim = PEDANIM_NULL;
                    ped->animrate = pedest_animlist[ped->anim].animrate;
                    if (ped->anim == PEDANIM_IDLE_WALL) {
                        PEDEST_rotatetowall(ped);
                    }
                }
                ped->splinepos = 0.99999f;
                ped->splinespd = 0.0f;
                break;
            // it has dived
            case 4:
                ped->splinepos = 0.99999f;
                ped->splinespd = 0.0f;
                ped->pause = 240;
                break;
            }
        }
    }

    z = ped->splinepos - (int) ped->splinepos;
    ped->x = ped->srcpntpos.x + (ped->destpntpos.x - ped->srcpntpos.x) * z;
    ped->z = ped->srcpntpos.z + (ped->destpntpos.z - ped->srcpntpos.z) * z;
    if (ped->cameraviewcone) {
        if (ped->roty != ped->dang) {
            ad = (ped->dang - ped->roty) & 0xFFFF;
            if (ad > 0x7FFF) {
                ad -= 0x10000;
            }
            spd = (ad * 16) >> 8;
            if (spd > 0x1000) {
                spd = 0x1000;
            }
            if (spd < -0x1000) {
                spd = -0x1000;
            }
            ped->roty += spd;
        }
        return;
    }

    ped->y = ped->srcpntpos.y + (ped->destpntpos.y - ped->srcpntpos.y) * z;
    ped->roty = ped->dang;
}

/*
================
PEDEST_drawobj

Draws a pedestrian with the detailed or the simple model. Its joints are worked out again only with animate,
for a new pedestrian, or when the model changes.
================
*/
void PEDEST_drawobj(PEDEST_pedest_struct *ped, int animate, int lowres)
{
    NUMTX mtx;
    PEDEST_pedest_gfx_struct *gfxptr;
    short layerlist[] = { 0 };

    gfxptr = &pedest_gfx[ped->listnum];
    gfxptr->pos.x = ped->x;
    gfxptr->pos.y = ped->y;
    gfxptr->pos.z = ped->z;

    gfxptr->rot.y = ped->roty;

    memset(&mtx, 0, sizeof(mtx));
    mtx._00 = -pedscale * SIN16(ped->roty + 0xC000);
    mtx._02 = pedscale * SIN16(ped->roty + 0x8000);
    mtx._11 = pedscale;
    mtx._20 = -mtx._02;
    mtx._22 = mtx._00;
    mtx._30 = ped->x;
    mtx._31 = ped->y;
    mtx._32 = ped->z;
    mtx._33 = 1.0f;
    if (gfxptr->initanim || animate || gfxptr->model != lowres) {
        if (lowres || gfxptr->initanim) {
            NuHGobjEvalAnim2(gfxptr->nu_loobject, pedest_animlist[ped->anim].loanimptr, ped->animframe, 0, NULL,
                    gfxptr->mtxarray);
        } else {
            NuHGobjEvalAnim2(gfxptr->nu_object, pedest_animlist[ped->anim].animptr, ped->animframe, 0, NULL,
                    gfxptr->mtxarray);
        }
        gfxptr->initanim = 0;
        gfxptr->model = lowres;
    }
    if (lowres) {
        NuHGobjRndrMtx(gfxptr->nu_loobject, &mtx, 1, layerlist, gfxptr->mtxarray);
    } else {
        NuHGobjRndrMtx(gfxptr->nu_object, &mtx, 1, layerlist, gfxptr->mtxarray);
    }
}

int friglo = 0;
float PED_FLOORMOVE = 0.1f;
float PED_MAXFLOORMOVE = 1.5f;

/*
================
PEDEST_drawpeds

Draws the 32 visible pedestrians nearest to the camera, the first two with the detailed model, and keeps their
feet on the ground. One closer than 16 isn't drawn. The further one is down the list, the less often its
ground and its joints are worked out.
================
*/
void PEDEST_drawpeds(void)
{
    PEDEST_pedest_struct *ped;
    float y;
    int lp;
    int ad;
    int mx;
    int animate;
    int t;
    int lo;
    NUVEC ps;

    if (codeenabled[1] == 0) {
        return;
    }
    mx = pedest_numinsortedlist;
    if (mx > 32) {
        mx = 32;
    }
    pedest_counter++;
    shadcasts = 0;
    for (lp = 0; lp < mx; lp++) {
        ped = &pedest[pedest_sortedlist[lp].id];
        if (ped->type) {
            if (ped->carhit == 0) {
                ad = lp;
                if (ad < 4) {
                    ad = 4;
                }
                if (ad > 16) {
                    ad = 16;
                }
                if ((pedest_counter + ped->pednum) % ad == 0 || ped->justadded) {
                    ped->justadded = 0;
                    ps.x = ped->x;
                    ps.y = ped->y + 12.0f;
                    ps.z = ped->z;
                    y = NewShadow(&ps, 0.0f, 0.0f, 0);
                    shadcasts++;
                    ped->yfloor = y;
                } else if (ped->y != ped->yfloor) {
                    y = ped->y - ped->yfloor;
                    if (y < 0.0f) {
                        if (y < -PED_MAXFLOORMOVE) {
                            ped->y = ped->yfloor;
                        } else {
                            ped->y += PED_FLOORMOVE;
                            if (ped->y > ped->yfloor) {
                                ped->y = ped->yfloor;
                            }
                        }
                    } else if (y > 0.0f) {
                        if (y > PED_MAXFLOORMOVE) {
                            ped->y = ped->yfloor;
                        } else {
                            ped->y -= PED_FLOORMOVE;
                            if (ped->y < ped->yfloor) {
                                ped->y = ped->yfloor;
                            }
                        }
                    }
                }
            }

            if (ped->dying == 0 || !(pedest_counter & 1)) {
                t = (lp - 4) * 4;
                if (t < 2) {
                    t = 2;
                }
                if (t > 60) {
                    t = 60;
                }
                if ((pedest_counter + ped->pednum) % t == 0) {
                    animate = 1;
                } else {
                    animate = 0;
                }
                if (lp < 2) {
                    lo = 0;
                } else {
                    lo = 1;
                }
                if (ped->camdist > mindrawpeddistance) {
                    PEDEST_drawobj(ped, animate, lo);
                }
            }
        }
    }

    pedest_counter &= 0x7FFFFFFF;
}

/*
================
PEDEST_changeanim

Starts an animation from its beginning, unless it is running already.
================
*/
void PEDEST_changeanim(PEDEST_pedest_struct *ped, int id)
{
    if (ped->anim != id) {
        ped->anim = id;
        ped->animrate = pedest_animlist[ped->anim].animrate;
        ped->animframe = 0.0f;
    }
}

/*
================
PEDEST_animate

Moves a pedestrian's animation on by a frame. At its end the next one follows if that is allowed; otherwise it
starts again, stops or goes over to another one, as the table of animations says.
================
*/
void PEDEST_animate(PEDEST_pedest_struct *ped)
{
    ped->animframe += ped->animrate;
    if (ped->animframe >= pedest_animlist[ped->anim].numframes) {
        if (ped->nextanim_enabled && ped->nextanim) {
            ped->animframe = 0.0f;
            ped->anim = ped->nextanim;
            ped->animrate = pedest_animlist[ped->anim].animrate;
            ped->nextanim = PEDANIM_NULL;
            ped->nextanim_enabled = 0;
        } else {
            switch (pedest_animlist[ped->anim].animloop) {
            case PEDANIMFLAG_LOOP:
                ped->animframe -= pedest_animlist[ped->anim].numframes;
                break;
            case PEDANIMFLAG_STOP:
                ped->animframe = pedest_animlist[ped->anim].numframes;
                ped->animrate = 0.0f;
                break;
            case PEDANIMFLAG_CHANGE:
                ped->animframe = 0.0f;
                ped->anim = pedest_animlist[ped->anim].linkanim;
                ped->animrate = pedest_animlist[ped->anim].animrate;
                break;
            }
        }
    }
}

/*
================
PEDEST_drawshadows

Does nothing in this game.
================
*/
void PEDEST_drawshadows(void)
{
}

/*
================
PEDEST_checkpeds

Goes through all pedestrians once a frame: it decides which are near enough to be active, which the camera
sees and which are in the way of the car, moves them and sorts the visible ones by distance. The radius in
which they are active grows and shrinks with their number.
================
*/
void PEDEST_checkpeds(void)
{
    PEDEST_pedest_struct *ped;
    NUVEC pos1;
    NUVEC carpos;
    float dx;
    float dy;
    float dz;
    float sn;
    float cs;
    int lp;
    int cone;
    int ang;
    int swp;
    float conedist;
    float conedistsquared;
    int sort;
    int gap;
    pedest_sortedlist_struct tmp;

    ped = pedest;

    carpos.x = pedvehicle.x;
    carpos.z = pedvehicle.z;

    dx = pedvehicle.xvel;
    dz = pedvehicle.zvel;
    conedist = NuFsqrt(dx * dx + dz * dz) * carspeedmult;
    conedistsquared = conedist * conedist;
    cone = 0;
    if (conedist < 6.0f) {
        conedist = 0.0f;
        pos1.x = pedvehicle.x;
        pos1.y = pedvehicle.y;
        pos1.z = pedvehicle.z;
    } else {
        if (conedist < mincarconedist) {
            conedist = mincarconedist;
        }
        if (conedist > maxcarconedist) {
            conedist = maxcarconedist;
        }
        cone = NuAtan2D(pedvehicle.xvel, pedvehicle.zvel);
        sn = SIN16(cone);
        cs = COS16(cone);
        dz = carsize;
        pos1.x = pedvehicle.x - dz * sn;
        pos1.y = pedvehicle.y;
        pos1.z = pedvehicle.z - dz * cs;
    }

    if (96 - pedact_free < idealminpeds) {
        if (PEDEST_activeinnerrange < 320.0f) {
            PEDEST_activeinnerrange += 4.0f;
        }
    } else if (96 - pedact_free > idealmaxpeds) {
        if (PEDEST_activeinnerrange > 192.0f) {
            PEDEST_activeinnerrange -= 8.0f;
        }
    }
    activeouterrange = PEDEST_activeinnerrange + 8.0f;
    cameradrawdist = PEDEST_activeinnerrange - 8.0f;

    activeinnerrangesquared = PEDEST_activeinnerrange * PEDEST_activeinnerrange;
    activeouterrangesquared = activeouterrange * activeouterrange;

    sort = 0;
    for (lp = 0; lp < 448; lp++) {
        if (ped->type) {
            dx = ped->x - pos1.x;
            dz = ped->z - pos1.z;
            if (ped->inactivelist == 0) {
                if (abs((int) dx) < PEDEST_activeinnerrange && abs((int) dz) < PEDEST_activeinnerrange) {
                    if (dx * dx + dz * dz < activeinnerrangesquared) {
                        PEDEST_addactive(ped);
                    }
                }
            } else if (abs((int) dx) > activeouterrange || abs((int) dz) > activeouterrange) {
                if (dx * dx + dz * dz > activeouterrangesquared) {
                    if (ped->inactivelist == 2) {
                        ped->inactivelist = 0;
                    } else {
                        PEDEST_removeactive(ped);
                    }
                }
            } else {
                PEDEST_animate(ped);
            }

            if (ped->inactivelist == 1) {
                ped->viewcone = 0;
                ped->cameraviewcone = 0;
                if (ped->inactivelist == 1) {
                    dx = ped->x - camera_1.pos.x;
                    dy = ped->y - camera_1.pos.y;
                    dz = ped->z - camera_1.pos.z;
                    if (abs((int) dx) < cameradrawdist && abs((int) dz) < cameradrawdist
                            && abs((int) dy) < cameradrawdist) {
                        ped->camdist = dx * dx + dy * dy + dz * dz;
                        if (DRAW_checkviewcone((NUVEC *) &ped->x)) {
                            ped->cameraviewcone = 1;
                        }
                    }
                }

                if (!((pedest_counter + lp) & 0xF)) {
                    dx = ped->x - carpos.x;
                    dz = ped->z - carpos.z;
                    ped->cardist = dx * dx + dz * dz;

                    if (conedist != 0.0f) {
                        dx = ped->x - pos1.x;
                        dz = ped->z - pos1.z;
                        if (abs((int) dx) < conedist && abs((int) dz) < conedist) {
                            if (ped->avoid == 0) {
                                if (ped->cardist < mincardist) {
                                    ped->viewcone = 1;
                                } else {
                                    ang = NuAtan2D(dx, dz);
                                    if (ang < 0) {
                                        ang += 0x10000;
                                    }
                                    ang -= cone;
                                    if (ang < 0 || ang > 0x7FFF) {
                                        swp = 1;
                                    } else {
                                        swp = 2;
                                    }
                                    if (ang > 0x7FFF) {
                                        ang = 0x10000 - ang;
                                    }
                                    if (abs(ang) < carconefov) {
                                        if (dx * dx + dz * dz < conedistsquared) {
                                            ped->viewcone = swp;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                ped->cameraviewcone = 0;
            }
            if (ped->cameraviewcone) {
                pedest_sortedlist[sort].id = lp;
                pedest_sortedlist[sort++].dist = (int) ped->camdist;
                ped->movespeed = 0;
            } else if (ped->movespeed < 512) {
                ped->movespeed++;
            }
            if (ped->carhit) {
                PEDEST_carmoveped(ped);
            } else {
                PEDEST_moveped(ped);
            }
        }
        ped++;
    }

    pedest_numinsortedlist = sort;
    if (frigsort) {
        if (sort) {
            sort = 0;    // counts the exchanges from here on, and nothing reads it
            swp = 1;
            gap = pedest_numinsortedlist / 3;
            while (swp) {
                if (gap <= 0) {
                    gap = 1;
                }
                if (gap == 1) {
                    swp = 0;
                }
                lp = pedest_numinsortedlist - 1 - gap;
                while (lp >= 0) {
                    if (pedest_sortedlist[lp].dist > pedest_sortedlist[lp + gap].dist) {
                        tmp = pedest_sortedlist[lp];
                        pedest_sortedlist[lp] = pedest_sortedlist[lp + gap];
                        pedest_sortedlist[lp + gap] = tmp;
                        swp = 1;
                        sort++;
                    }
                    lp -= gap;
                }
                gap = gap * 56 / 64;
            }
        }
    }
}

/*
================
PEDEST_addactive

Gives a pedestrian one of the 96 places for active ones, with the models of its type. When there is none left,
or there are enough already, it is marked as waiting (2).
================
*/
void PEDEST_addactive(PEDEST_pedest_struct *ped)
{
    int pednum;
    int actlistnum;
    PEDEST_pedest_gfx_struct *gfxptr;

    pednum = ped->pednum;
    if (pedact_free > 1) {
        if (96 - pedact_free < idealmaxpeds) {
            actlistnum = pedact_list[pedact_next];
            pedact_next++;

            if (pedact_next >= 96) {
                pedact_next = 0;
            }
            pedact_free--;
        } else {
            ped->inactivelist = 2;
            return;
        }
    } else {
        ped->inactivelist = 2;
        return;
    }

    pedactive[actlistnum] = pednum;
    ped->inactivelist = 1;
    ped->listnum = actlistnum;
    ped->justadded = 1;

    gfxptr = &pedest_gfx[ped->listnum];
    gfxptr->nu_object = pedest_gfxobj[ped->type - 1].nu_object;
    gfxptr->nu_loobject = pedest_gfxobj[ped->type - 1].nu_loobject;
    gfxptr->initanim = 1;
}

/*
================
PEDEST_removeactive

Gives a pedestrian's place among the active ones back.
================
*/
void PEDEST_removeactive(PEDEST_pedest_struct *ped)
{
    int pednum;

    pednum = ped->listnum;
    ped->inactivelist = 0;

    // BUG: 0 becomes 255, which is outside the table
    pedact_next = (pedact_next - 1) % 96;
    pedact_list[pedact_next] = pednum;
    pedact_free++;
}

/*
================
PEDEST_collidepeds

Counts for how long each visible pedestrian has been too close to another one; PEDEST_moveped removes those
that don't come free. One that walks the same way as the other gets a new speed.
================
*/
void PEDEST_collidepeds(void)
{
    PEDEST_pedest_struct *ped1;
    PEDEST_pedest_struct *ped2;
    int lp1;
    int lp2;
    int collision;
    float x1;
    float y1;
    float z1;
    float x2;
    float y2;
    float z2;
    float dx;
    float dy;
    float dz;

    ped2 = NULL;
    for (lp1 = 0; lp1 < pedest_numinsortedlist - 1; lp1++) {
        ped1 = &pedest[pedest_sortedlist[lp1].id];
        if (ped1->dying == 0) {
            x1 = ped1->x;
            y1 = ped1->y;
            z1 = ped1->z;
            collision = 0;
            for (lp2 = lp1 + 1; lp2 < pedest_numinsortedlist; lp2++) {
                ped2 = &pedest[pedest_sortedlist[lp2].id];
                if (ped2->dying == 0) {
                    x2 = ped2->x;
                    y2 = ped2->y;
                    z2 = ped2->z;
                    dx = x1 - x2;
                    dy = y1 - y2;
                    dz = z1 - z2;
                    if (abs((int) dx) < 2.0f && abs((int) dy) < 2.0f && abs((int) dz) < 2.0f) {
                        collision = 1;
                    }
                }
            }
            if (collision) {
                if (ped1->onspline == 1 && ped1->anim == PEDANIM_WALK && ped1->nextanim == PEDANIM_NULL) {
                    // BUG: ped2 is the last one of the list here, not the one that is too close
                    if (ped1->splinedir == ped2->splinedir) {
                        ped1->spd = pedestrand() * 0.04f + 0.055f;
                    }
                }
                ped1->collisioncounter++;
            } else {
                ped1->collisioncounter = 0;
            }
        }
    }
}

/*
================
PEDEST_drawwallsplinelimits

Draws the walls that PEDEST_checkwallspline has found along a path, for the developers.
================
*/
void PEDEST_drawwallsplinelimits(int spline)
{
    NUVEC pos1;
    NUVEC pos2;
    NUVEC p1;
    NUVEC p2;
    NUVEC dirvec;
    float dx;
    float dz;
    float sn;
    float cs;
    float linepos;
    int lp;
    int pnt;
    int p;
    int bits;
    int walldist;
    int walldist2;
    int wd;
    int wn;
    int ang;
    int mx;

    mx = pedspline[spline].numpoints;
    for (pnt = 0; pnt < mx; pnt++) {
        p = pnt + 1;
        if (pedspline[spline].numpoints <= p) {
            p = 0;
        }
        walldist = pedspline[spline].pts[pnt].walldist;
        walldist2 = pedspline[spline].pts[p].walldist;

        pos1.x = pedspline[spline].pts[pnt].pnt[0].x;
        pos1.y = pedspline[spline].pts[pnt].pnt[0].y;
        pos1.z = pedspline[spline].pts[pnt].pnt[0].z;
        pos2.x = pedspline[spline].pts[p].pnt[0].x;
        pos2.y = pedspline[spline].pts[p].pnt[0].y;
        pos2.z = pedspline[spline].pts[p].pnt[0].z;
        dirvec.x = pos2.x - pos1.x;
        dirvec.y = pos2.y - pos1.y;
        dirvec.z = pos2.z - pos1.z;

        dx = pos1.x - pos2.x;
        dz = pos1.z - pos2.z;
        ang = NuAtan2D(dx, dz);
        ang -= 0x4000;
        sn = SIN16(ang);
        cs = COS16(ang);
        bits = 0;
        for (lp = 0; lp < 5; lp++) {
            linepos = lp * 0.2f;
            p1.x = pos1.x + dirvec.x * linepos;
            p1.y = pos1.y + dirvec.y * linepos + 5.0f;
            p1.z = pos1.z + dirvec.z * linepos;
            linepos = (lp + 1) * 0.2f;
            p2.x = pos1.x + dirvec.x * linepos;
            p2.y = pos1.y + dirvec.y * linepos + 5.0f;
            p2.z = pos1.z + dirvec.z * linepos;
            wd = ((walldist >> bits) & 0x3F) - 32;
            if (lp < 4) {
                wn = ((walldist >> (bits + 6)) & 0x3F) - 32;
            } else {
                wn = (walldist2 & 0x3F) - 32;
            }

            if ((wd < 0 && wn < 0) || (wd > 0 && wn > 0)) {
                p1.x += sn * wd;
                p1.z += cs * wd;
                p2.x += sn * wn;
                p2.z += cs * wn;
                EDITOR_drawline(&p1, &p2, EDIT_BLUE);
            } else {
                EDITOR_drawline(&p1, &p2, EDIT_RED);
            }
            bits += 6;
        }
    }
}

/*
================
PEDEST_checkwallspline

Measures how far the walls are from the edge of a path at the houses. Each section gets five distances of six
bits: 32 is no wall, more is a wall behind the edge, less one that stands on the path.
================
*/
void PEDEST_checkwallspline(int spline)
{
    NUVEC dirvec;
    NUVEC rotvec;
    NUVEC posvec;
    NUVEC pos1;
    NUVEC pos2;
    float linepos;
    float dx;
    float dz;
    float sn;
    float cs;
    float dist;
    float d;
    float dist2;
    int ang;
    int col;
    int pnt;
    int mx;
    int col2;
    int lp;
    int p;
    int bits;
    int lp2;
    int collisions;
    int collisions2;
    int t;
    unsigned int walldist;
    unsigned int wd;

    mx = pedspline[spline].numpoints;
    for (pnt = 0; pnt < mx; pnt++) {
        p = pnt + 1;
        if (pedspline[spline].numpoints <= p) {
            p = 0;
        }
        pos1.x = pedspline[spline].pts[pnt].pnt[0].x;
        pos1.y = pedspline[spline].pts[pnt].pnt[0].y;
        pos1.z = pedspline[spline].pts[pnt].pnt[0].z;
        pos2.x = pedspline[spline].pts[p].pnt[0].x;
        pos2.y = pedspline[spline].pts[p].pnt[0].y;
        pos2.z = pedspline[spline].pts[p].pnt[0].z;
        dx = pos1.x - pos2.x;
        dz = pos1.z - pos2.z;
        ang = NuAtan2D(dx, dz);
        ang -= 0x4000;
        sn = SIN16(ang);
        cs = COS16(ang);
        linepos = 0.0f;
        walldist = 0;
        bits = 0;
        for (lp = 0; lp < 5; lp++) {
            dist = 10000.0f;
            dist2 = 10000.0f;
            collisions = 0;
            collisions2 = 0;
            for (lp2 = 0; lp2 < 10; lp2++) {
                rotvec.x = sn * 31.0f;
                rotvec.y = 0.0f;
                rotvec.z = cs * 31.0f;
                dirvec.x = pos2.x - pos1.x;
                dirvec.y = pos2.y - pos1.y;
                dirvec.z = pos2.z - pos1.z;
                posvec.x = pos1.x + dirvec.x * linepos;
                posvec.y = pos1.y + dirvec.y * linepos + 5.0f;
                posvec.z = pos1.z + dirvec.z * linepos;
                linepos += 0.02f;
                col = NewRayCast(&posvec, &rotvec, 1.5f, 0);
                if (col) {
                    dx = rotvec.x;
                    dz = rotvec.z;
                    d = NuFsqrt(dx * dx + dz * dz);
                    if (d < dist) {
                        dist = d;
                    }
                    collisions++;
                }
                rotvec.x = sn * -31.0f;
                rotvec.y = 0.0f;
                rotvec.z = cs * -31.0f;
                col2 = NewRayCast(&posvec, &rotvec, 1.5f, 0);
                if (col2) {
                    dx = rotvec.x;
                    dz = rotvec.z;
                    d = NuFsqrt(dx * dx + dz * dz);
                    if (d < dist2) {
                        dist2 = d;
                    }
                    collisions2++;
                }
            }
            wd = 32;
            if (collisions == 10) {
                t = (int) dist;
                if (t < 32) {
                    t += 32;
                    wd = t;
                }
            } else if (collisions2 == 10) {
                t = (int) dist2;
                if (t < 32) {
                    t = 32 - t;
                    wd = t;
                }
            }
            walldist += wd << bits;
            bits += 6;
        }

        pedspline[spline].pts[pnt].walldist = walldist;
    }
}

/*
================
PEDEST_init

Prepares the pedestrians for a mission: all places are free, and nobody exists.
================
*/
void PEDEST_init(void)
{
    int lp;
    PEDEST_pedest_struct *ped;

    peds_hitbycar = 0;
    pedest_mtx._00 = 0.175f;
    pedest_mtx._11 = 1.75f;
    pedest_mtx._22 = 0.175f;

    pedest_mtx2._00 = 0.1f;
    pedest_mtx2._11 = 1.65f;
    pedest_mtx2._22 = 0.1f;

    for (lp = 0; lp < 96; lp++) {
        pedact_list[lp] = lp;
        pedactive[lp] = 0;
        pedest_gfx[lp].scale.x = pedscale;
        pedest_gfx[lp].scale.y = pedscale;
        pedest_gfx[lp].scale.z = pedscale;
        pedest_gfx[lp].rot.x = 0.0f;
        pedest_gfx[lp].rot.y = 0.0f;
        pedest_gfx[lp].rot.z = 0.0f;
    }
    pedact_free = 96;
    pedact_next = 0;

    ped_rand_point = 0;

    game_pedest_hit = 0;

    activeouterrange = 160.0f;
    cameradrawdist = 160.0f;

    idealminpeds = 127;
    idealmaxpeds = 128;

    frigvehicleradius1 = 128.0f;
    frigvehicleradius2 = 256.0f;

    for (lp = 0; lp < 448; lp++) {
        ped = &pedest[lp];
        memset(ped, 0, sizeof(*ped));
    }
    pedest_counter = 0;
}

/*
================
PEDEST_main

Does a frame's work for the pedestrians. When the paths were read from a scene, the first frame measures the
walls and saves the paths.
================
*/
void PEDEST_main(void)
{
    int lp;

    if (codeenabled[1] == 0) {
        return;
    }
    if (pedest_loadedsplines == 0) {
        if (firsttime) {
            for (lp = 0; lp < total_pedsplines; lp++) {
                PEDEST_checkwallspline(lp);
            }
            PEDEST_save_splines();
        }
    }

    PEDEST_procgens();
    PEDEST_checkpeds();

    if (pedest_numinsortedlist >= 2) {
        PEDEST_collidepeds();
    }

    firsttime = 0;
}

/*
================
PEDEST_setupanimlistdefaults

Sets an animation's length and speed from its data. It repeats, and nothing follows it.
================
*/
void PEDEST_setupanimlistdefaults(int id)
{
    pedest_animlist[id].numframes = pedest_animlist[id].animptr->endframe;
    pedest_animlist[id].animrate = pedest_animlist[id].numframes / 60.0f;
    pedest_animlist[id].animloop = PEDANIMFLAG_LOOP;
    pedest_animlist[id].linkanim = PEDANIM_NULL;
}

/*
================
PEDEST_loadgfxobj

Loads one of the two models of a kind of pedestrian to *buff_ptr, which moves on. lowres chooses the simple
one.
================
*/
void PEDEST_loadgfxobj(char *file_name, int lowres, PEDEST_pedest_gfxobj_struct *gfxobj, VARIPTR *buff_ptr)
{
    if (lowres) {
        gfxobj->nu_loobject = NuGHGRead(buff_ptr, file_name);
        if (!gfxobj->nu_loobject) {
            NuErrorProlog("code/pedest.c", 3675)("unable to load ghg");
        }
        return;
    }

    gfxobj->nu_object = NuGHGRead(buff_ptr, file_name);
    if (!gfxobj->nu_object) {
        NuErrorProlog("code/pedest.c", 3680)("unable to load ghg");
    }
}

/*
================
PEDEST_restart

Starts the pedestrians again: new generators, and nobody on the streets. A cheat makes them larger.
================
*/
void PEDEST_restart(void)
{
    if (codeenabled[1] == 0) {
        return;
    }
    if (cheats[CHEAT_GIANT_PEDESTRIANS].activated == 1) {
        pedscale = 0.1f;
    } else {
        pedscale = 0.06f;
    }
    firsttime = 1;
    lastpedtype = 0;
    ped_rand_point = 0;

    pedest_numinsortedlist = 0;

    PEDEST_setupgens();
}

/*
================
PEDEST_perm_load

Loads the models of the ten kinds of pedestrians and their animations. They stay in memory for the whole game.
================
*/
void PEDEST_perm_load(void)
{
    int lp;
    VARIPTR ghgptr;

    for (lp = 0; lp < PEDANIM_MAXANIMS; lp++) {
        pedest_animlist[lp].animptr = NULL;
        pedest_animlist[lp].loanimptr = NULL;
    }

    pedest_ghgbuffer.voidptr = PERM_ALLOC_mem(880752);
    ghgptr.voidptr = pedest_ghgbuffer.voidptr;
    PEDEST_loadgfxobj("PEDS\\china.ghg", 0, pedest_gfxobj, &ghgptr);
    PEDEST_loadgfxobj("PEDS\\lchina.ghg", 1, pedest_gfxobj, &ghgptr);

    PEDEST_loadgfxobj("PEDS\\boat.ghg", 0, &pedest_gfxobj[1], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\lboat.ghg", 1, &pedest_gfxobj[1], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\police.ghg", 0, &pedest_gfxobj[2], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\lpolice.ghg", 1, &pedest_gfxobj[2], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\fsui.ghg", 0, &pedest_gfxobj[3], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\lfsui.ghg", 1, &pedest_gfxobj[3], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_chef.ghg", 0, &pedest_gfxobj[4], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_cheflo.ghg", 1, &pedest_gfxobj[4], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_norm.ghg", 0, &pedest_gfxobj[5], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_normlo.ghg", 1, &pedest_gfxobj[5], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_onna.ghg", 0, &pedest_gfxobj[6], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_onnalo.ghg", 1, &pedest_gfxobj[6], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_suit1.ghg", 0, &pedest_gfxobj[7], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_suit1l.ghg", 1, &pedest_gfxobj[7], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_suit2.ghg", 0, &pedest_gfxobj[8], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_suit2l.ghg", 1, &pedest_gfxobj[8], &ghgptr);

    PEDEST_loadgfxobj("PEDS\\4_suit3.ghg", 0, &pedest_gfxobj[9], &ghgptr);
    PEDEST_loadgfxobj("PEDS\\4_suit3l.ghg", 1, &pedest_gfxobj[9], &ghgptr);

    anim_buffer.voidptr = PERM_ALLOC_mem(121096);
    anim_buffer_ptr.voidptr = anim_buffer.voidptr;

    anim_buffer_end.intaddr = anim_buffer_ptr.intaddr + 121096;

    pedest_animlist[PEDANIM_IDLE].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Stand_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_IDLE].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\StndLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    pedest_animlist[PEDANIM_WALK].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Walk_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_WALK].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\WalkLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    pedest_animlist[PEDANIM_RUN].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Run_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_RUN].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\RunLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    pedest_animlist[PEDANIM_DIVE].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Dive_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_DIVE].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\DiveLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    pedest_animlist[PEDANIM_IDLE_WALL].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Wall_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_IDLE_WALL].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\WallLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    pedest_animlist[PEDANIM_CARHIT].animptr =
            NuAnimData2LoadBuff("PEDANIMS\\Dive_4.ani", &anim_buffer_ptr, &anim_buffer_end);
    pedest_animlist[PEDANIM_CARHIT].loanimptr =
            NuAnimData2LoadBuff("PEDANIMS\\DiveLo_4.ani", &anim_buffer_ptr, &anim_buffer_end);

    PEDEST_setupanimlistdefaults(PEDANIM_IDLE);
    PEDEST_setupanimlistdefaults(PEDANIM_WALK);
    PEDEST_setupanimlistdefaults(PEDANIM_RUN);
    PEDEST_setupanimlistdefaults(PEDANIM_DIVE);
    PEDEST_setupanimlistdefaults(PEDANIM_IDLE_WALL);
    PEDEST_setupanimlistdefaults(PEDANIM_CARHIT);

    pedest_animlist[PEDANIM_CARHIT].animrate = pedest_animlist[PEDANIM_IDLE].numframes / 10.0f;

    pedest_animlist[PEDANIM_IDLE].linkanim = PEDANIM_IDLE;
    pedest_animlist[PEDANIM_WALK].linkanim = PEDANIM_WALK;
    pedest_animlist[PEDANIM_DIVE].animloop = PEDANIMFLAG_STOP;
    pedest_animlist[PEDANIM_IDLE_WALL].animloop = PEDANIMFLAG_STOP;
    pedest_animlist[PEDANIM_CARHIT].animloop = PEDANIMFLAG_STOP;
}

/*
================
PEDEST_load

Loads the paths of the mission and starts the pedestrians.
================
*/
void PEDEST_load(void)
{
    char fname[128];

    if (codeenabled[1] == 0) {
        return;
    }
    NuStrCpy(fname, (char *) filenames[2]);
    PEDEST_load_splines(fname);

    PEDEST_restart();
}

/*
================
PEDEST_release

Does nothing in this release.
================
*/
void PEDEST_release(void)
{
}
