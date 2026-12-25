// yakuza.c -- the yakuza: the vehicles of a mission that drive along paths of their own, chase the player or
// flee, and their wrecks. Also the player's place in a race, the messages on the screen, and the dim sum
// contest. A path is a ring of sections; each point of it has two edges and up to six lanes between them

#include "common.h"

// the texts that appear during a mission: a place in onscreen_text, and a message of onscreen_message
enum {
    TEXT_EXTENDTIME, TEXT_PLATEACQUIRED, TEXT_PLATERETRIEVED, TEXT_PLATESTOLEN, TEXT_GETTOGOAL,
    TEXT_PROTECTBUS, TEXT_DESTROYALLYAK, TEXT_LEV10B_INTRO, TEXT_READY, TEXT_GO, TEXT_GOTONEXTWHARF,
    TEXT_RADIATIONPICKEDUP, TEXT_RADIATIONDROPPEDOFF, TEXT_WATCHGEIGERGAUGE, TEXT_COLLECTPLUTONIUM,
    TEXT_THATSOURCOMPETITION, TEXT_2LAPSTOGO, TEXT_LASTLAP, TEXT_HURRYHURRYHURRY, TEXT_DONTSLOWDOWN,
    TEXT_GETCOUNTERFEITPLATES, TEXT_GETTOGOAL2, TEXT_DIMSUMINTRO1, TEXT_DIMSUMINTRO2, TEXT_DIMSUMALMOSTDONE,
    TEXT_DEMOLISHYAKUZA1, TEXT_DEMOLISHYAKUZA2A, TEXT_DEMOLISHYAKUZA2B, TEXT_LEV2A_INTRO1, TEXT_LEV2A_INTRO2,
    TEXT_FENGSHUIRESCUED, TEXT_GETTOTHECHOPPER, TEXT_LEV7B_INTRO1, TEXT_LEV7B_INTRO2, TEXT_MICROFILMRECOVERED,
    TEXT_LEV9B_INTRO, TEXT_COLLECT10000DOLLARS, TEXT_BOMBRUNINTRO, TEXT_BOMBDEACTIVATED, TEXT_HURRYHURRY,
    TEXT_NERVEGASINTRO, TEXT_NERVEGASPICKEDUP, TEXT_NERVEGASDROPPEDOFF, TEXT_WATCHNERVEGASGAUGE,
    TEXT_PICTUREINTRO, TEXT_PICTURETAKEN, TEXT_PICTUREDAMAGED, TEXT_PICTUREDROPOFF, TEXT_RUSHHOURINTRO,
    TEXT_RUSHHOURDROPPEDOFF, TEXT_SECRETITEMINTRO, TEXT_SECRETITEMGOT, TEXT_BRIEFCASEINTRO,
    TEXT_BRIEFCASEFOUND, TEXT_BRIEFCASEGETTOAIRPORT, TEXT_FASTFOODINTRO, TEXT_FASTFOODFOUND,
    TEXT_FASTFOODDROPPEDOFF, TEXT_FASTFOODGETTOSHOP, TEXT_LEV1B_INTRO, TEXT_PASSEDCHECKPOINTB,
    TEXT_CASHRECOVERED, TEXT_HEADTOAIRPORT, TEXT_PLANELEAVING, TEXT_CANNONBALLINTRO,
    TEXT_CANNONBALLCHECKPOINT, TEXT_LEV4B_INTRO1, TEXT_LEV4B_INTRO2, TEXT_JADECANEISINVAULT3,
    TEXT_JADECANEACQUIRED, TEXT_VAULTOPENED, TEXT_LEV7AINTRO1, TEXT_LEV7AINTRO2, TEXT_LEV7AINTRO3,
    TEXT_WEGOTEXPLOSIVES, TEXT_USECARTOPUSH, TEXT_ITEMPICKUPINTRO, TEXT_ITEMRECOVERED, TEXT_ITEMDROPPEDOFF,
    TEXT_ITEMDESTROYED, TEXT_ITEMLASTPIECE, TEXT_ITEMONEMORETOGET, TEXT_GETPLATEINTRO1, TEXT_GETPLATEINTRO2,
    TEXT_ORIGINALPLATESCOLLECTED, TEXT_RUNNINGOUTOFTIME, TEXT_KEYCARDACQUIRED, TEXT_GETKEYCARDS,
    TEXT_SHUTTLEINTRO1, TEXT_SHUTTLEINTRO2, TEXT_OPERATEELEVATOR, TEXT_NEEDKEYCARDSELEVATOR, TEXT_GOTBOX,
    TEXT_BLOODPACKDAMAGED, TEXT_DUMPTRUCKDAMAGED, TEXT_PAPERSACQUIRED, TEXT_GOTYOUNOW, TEXT_WORLDISMINE,
    TEXT_GOINGTOGETYOU, TEXT_YAKUZAISTHELAW, TEXT_CANNOTSTOPYAKUZA, TEXT_WILLNOTRUINMYPLANS, TEXT_EVILLAUGH,
    TEXT_LAUGH1, TEXT_LAUGH2, TEXT_IMFALLINGAHHHH, TEXT_CRANEFALLING, TEXT_BUSDEAD, TEXT_SPLASH,
    TEXT_SECRETITEMINTRO2
};

float outerlowphysicsistance = 1179648.0f;
float outerlowphysicsistance2 = 524288.0f;
float terrainriskdistance = 32768.0f;
float lookdist = 350.0f;
int yakuza_frig = 0;
float brakedist = 75.0f;
float carspeed = 1.0f;
float frigthrust = 0.0f;
float cornerspeeds[16] = {
    3.75f, 3.5f, 2.0f, 1.0f, 0.8f, 0.7f, 0.6f, 0.5f, 0.45f, 0.425f, 0.4f, 0.375f, 0.35f, 0.325f, 0.3f, 0.25f
};
int frigpath = 0;
float frigpnt = 0.0f;
int frigspl = 0;
float frigacc = 0.0f;
int ttimer2 = 24;
float frigsplspd = 0.0f;

localworldcenter_struct localworldcenter;
YAKUZA_startlinepos_struct startlinepos;
int yakuza_header_size;
YAKUZA_positionsplinepoint_struct *YAKUZA_positionsplinepoint;
YAKUZA_positionspline_struct YAKUZA_positionspline[8];
YAKUZA_yakuza_struct yakuza[32];
YAKUZA_wreckedyakuza_struct yakuzawrecked[4];
int current_wreck;
int total_yaksplines;
NUVEC *yakspline_points;
YAKUZA_yakspline_struct *yakspline;
float bestpos_currentpos;
int bestpos_sortedpos;
int bestpos_minlappnt;
int bestpos_maxlappnt;
int bestpos_lap;
int bestpos_pnt;
int bestpos_range;
int collide_dim_sums;
int yakuza_message[1];
int dimsumhit_player;
int dimsumhit_yakuza;
int yakuza_counter;
YAKUZA_temp_yakspline_struct *temp_yakspline_data;
int total_yakpoints;
YAKUZA_outputfile_struct YAKUZA_outputfile;
int bestpnt;
float bestpos_oldcurrentpos;
int bestpos_splinestartpnt;
int total_pospoints;
float oldvehposx;
float oldvehposz;
int first_frame;
YAKUZA_posoutputfile_struct YAKUZA_posoutputfile;
onscreen_text_struct onscreen_text[110];
int yak_rand_point;
int yakload;
int yakuza_firsttime;

/*
================
YAKUZA_get_spline_number

Takes the name of a spline apart: the first number is the path, the letter behind it the piece (a to z are 0
to 25, A to Z go on from 26, anything else is -1). Further letters with numbers are read and ignored.
================
*/
void YAKUZA_get_spline_number(char *name, YAKUZA_temp_yakspline_struct *info)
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
            }
        }
    }
}

float yakdistchecksquared = 4000.0f;
float yakwidth = 9.0f;
int startpnt = 0;
int endpnt = 400;
float pospntacc = 24.0f;
int linerot = 0;
float linedist = 10.0f;

/*
================
YAKUZA_find_splines

Collects all splines of the scene whose names begin with "yak" in temp_yakspline_data, which the caller has to
free, and counts them in total_yaksplines. Capitals don't matter; the scene's table of names is changed to
small letters.
================
*/
void YAKUZA_find_splines(NUGSCENE *scene)
{
    char *bptr;
    char *nptr;
    int lp;
    int numsplines;
    int ln;
    int yakspline;
    char name[256];
    char comp[4];

    yakspline = 0;
    numsplines = scene->numsplines;
    bptr = scene->nametable;

    temp_yakspline_data = NuMemAllocFn(numsplines * sizeof(YAKUZA_temp_yakspline_struct), "code/yakuza.c", 217);

    comp[3] = '\0';

    for (lp = 0; lp < numsplines; lp++) {
        nptr = name;
        ln = 0;
        while (*bptr && ln < 255) {
            *nptr++ = *bptr;
            if (*bptr >= 'A' && *bptr <= 'Z') {
                *bptr += 'a' - 'A';
            }
            if (ln < 3) {
                comp[ln] = *bptr;
            }
            ln++;
            bptr++;
        }
        *nptr++ = '\0';
        bptr++;
        if (!strcmp(comp, "yak")) {
            temp_yakspline_data[yakspline].splineptr = NuSplineFind(scene, name);
            YAKUZA_get_spline_number(name, &temp_yakspline_data[yakspline]);
            yakspline++;
        }
    }
    total_yaksplines = yakspline;
}

/*
================
YAKUZA_convert_splines

Makes the paths out of the splines that YAKUZA_find_splines has collected. total_yaksplines stays the number
of splines, not of paths.
================
*/
void YAKUZA_convert_splines(void)
{
    NUVEC *pnt_ptr;
    NUVEC *spl_ptr[16];
    NUVEC pnts[2];
    NUVEC pos;
    float x[4];
    float z[4];
    float dx;
    float dz;
    float dist;
    int lp2;
    int lp;
    int gap;
    int spl;
    int p;
    int pnt;
    int spline;
    int paths;
    int p1;
    int p2;
    int ang;
    int ang1;
    int ang2;
    int path;
    unsigned int s;
    unsigned short sort[32];

    for (lp = 0; lp < total_yaksplines; lp++) {
        sort[lp] = lp;
    }

    pnt_ptr = yakspline_points;

    // sort by number and piece
    s = 1;
    gap = total_yaksplines / 3;
    while (s) {
        if (gap <= 0) {
            gap = 1;
        }
        if (gap == 1) {
            s = 0;
        }
        lp = total_yaksplines - 1 - gap;
        while (lp >= 0) {
            if (temp_yakspline_data[sort[lp]].number > temp_yakspline_data[sort[lp + gap]].number
                    || (temp_yakspline_data[sort[lp]].number == temp_yakspline_data[sort[lp + gap]].number
                    && temp_yakspline_data[sort[lp]].piece > temp_yakspline_data[sort[lp + gap]].piece)) {
                s = sort[lp];
                sort[lp] = sort[lp + gap];
                sort[lp + gap] = s;
                s = 1;
            }
            lp -= gap;
        }
        gap = gap * 56 / 64;
    }

    // splines with the same number make one path: a and b are its edges, c and the ones behind it the lanes
    spline = 0;

    for (lp = 0; lp < total_yaksplines - 2; lp++) {
        yakspline[spline].numpaths = 0;
        if (temp_yakspline_data[sort[lp]].piece == 0 && temp_yakspline_data[sort[lp + 1]].piece == 1) {
            for (lp2 = 2; lp2 < 8; lp2++) {
                // BUG: < is meant: sort[total_yaksplines] has no value
                if (lp + lp2 <= total_yaksplines) {
                    if (temp_yakspline_data[sort[lp]].number == temp_yakspline_data[sort[lp + lp2]].number) {
                        if (temp_yakspline_data[sort[lp + lp2]].piece == lp2) {
                            yakspline[spline].numpaths++;
                        }
                    }
                }
            }
        }
        if (temp_yakspline_data[sort[lp]].piece == 0 && temp_yakspline_data[sort[lp + 1]].piece == 1
                && temp_yakspline_data[sort[lp + 2]].piece == 2) {
            if (yakspline[spline].numpaths == 0) {
                lp = 1 / 0;    // stops the game: a path without lanes
            }
            p = temp_yakspline_data[sort[lp]].splineptr->len;
            for (lp2 = 0; lp2 < yakspline[spline].numpaths + 2; lp2++) {
                spl_ptr[lp2] = (NUVEC *) temp_yakspline_data[sort[lp + lp2]].splineptr->pts;
            }

            yakspline[spline].mayaspline = sort[lp];

            yakspline[spline].numpoints = p;
            yakspline[spline].pathpts = (YAKUZA_yakpathsplinepoint_struct *) pnt_ptr;
            for (pnt = 0; pnt < p; pnt++) {
                for (path = 0; path < 2; path++) {
                    pnts[path].x = spl_ptr[path]->x;
                    pnts[path].y = spl_ptr[path]->y;
                    pnts[path].z = spl_ptr[path]->z;
                    pnt_ptr->x = spl_ptr[path]->x;
                    pnt_ptr->y = spl_ptr[path]->y;
                    pnt_ptr->z = spl_ptr[path]->z;
                    spl_ptr[path]++;
                    pnt_ptr++;
                }
                for (path = 2; path < yakspline[spline].numpaths + 2; path++) {
                    pos.x = spl_ptr[path]->x;
                    pos.y = spl_ptr[path]->y;
                    pos.z = spl_ptr[path]->z;
                    dz = YAKUZA_calclinepos(pnts[0], pnts[1], pos);
                    if (dz < 0.004f) {
                        dz = 0.004f;
                    }
                    if (dz > 0.996f) {
                        dz = 0.996f;
                    }
                    yakspline[spline].pathpts[pnt].lanepos[path - 2] = (int) (dz * 256.0f);
                    spl_ptr[path]++;
                }
                // behind the two edges, a point has room of the size of two more for the lanes, angles and length
                pnt_ptr++;
                pnt_ptr++;
            }
            spline++;
        }
    }

    // the direction and length of each section
    for (spl = 0; spl < spline; spl++) {
        for (p1 = 0; p1 < yakspline[spl].numpoints; p1++) {
            p2 = p1 + 1;
            if (p2 >= yakspline[spl].numpoints) {
                p2 = 0;
            }
            for (paths = 0; paths < yakspline[spl].numpaths; paths++) {
                x[0] = (yakspline[spl].pathpts[p1].pnt[0].x + yakspline[spl].pathpts[p1].pnt[1].x) / 2.0f;
                z[0] = (yakspline[spl].pathpts[p1].pnt[0].z + yakspline[spl].pathpts[p1].pnt[1].z) / 2.0f;
                x[1] = (yakspline[spl].pathpts[p2].pnt[0].x + yakspline[spl].pathpts[p2].pnt[1].x) / 2.0f;
                z[1] = (yakspline[spl].pathpts[p2].pnt[0].z + yakspline[spl].pathpts[p2].pnt[1].z) / 2.0f;
                dx = x[0] - x[1];
                dz = z[0] - z[1];
                ang = (NuAtan2D(dx, dz) + 0x8000) & 0xFFFF;
                dist = NuFsqrt(dx * dx + dz * dz);
                yakspline[spl].pathpts[p1].angle = ang;
                yakspline[spl].pathpts[p1].length = dist;
            }
        }
    }

    // the direction at each point: halfway between those of the two sections that meet there
    for (spl = 0; spl < spline; spl++) {
        for (p1 = 0; p1 < yakspline[spl].numpoints; p1++) {
            p2 = p1 + 1;
            if (p2 >= yakspline[spl].numpoints) {
                p2 = 0;
            }
            for (paths = 0; paths < yakspline[spl].numpaths; paths++) {
                ang1 = yakspline[spl].pathpts[p1].angle;
                ang2 = yakspline[spl].pathpts[p2].angle;
                ang = (ang1 - ang2) & 0xFFFF;
                if (ang > 0x7FFF) {
                    ang -= 0x10000;
                }
                ang = ang2 + ang / 2;
                ang &= 0xFFFF;
                yakspline[spl].pathpts[p2].avgangle = ang;
            }
        }
    }

    total_yakpoints = ((int) pnt_ptr - (int) yakspline_points) / sizeof(YAKUZA_yakpathsplinepoint_struct);
}

/*
================
YAKUZA_save_splines

Writes the converted paths to basename.yak, which YAKUZA_load_splines reads. Stops for good when the file
can't be opened.
================
*/
void YAKUZA_save_splines(char *basename)
{
    NUFILE file;
    int lp;
    int length;
    char fname[128];
    unsigned char *bptr;

    NuStrCpy(fname, basename);
    NuStrCat(fname, ".yak");
    file = NuFileOpen(fname, NUFILE_WRITE);
    if (file == 0) {
        printf("NuFileOpen failed.\n");
        while (1) {
        }
    }
    YAKUZA_outputfile.version = 1;
    YAKUZA_outputfile.total_yaksplines = total_yaksplines;
    YAKUZA_outputfile.total_yakpoints = total_yakpoints;
    bptr = (unsigned char *) &YAKUZA_outputfile;
    length = sizeof(YAKUZA_outputfile);
    NuFileWrite(file, bptr, length);

    // in the file, pathpts is an offset from the first point
    for (lp = 0; lp < total_yaksplines; lp++) {
        yakspline[lp].pathpts =
                (YAKUZA_yakpathsplinepoint_struct *) ((int) yakspline[lp].pathpts - (int) yakspline_points);
    }
    bptr = (unsigned char *) yakspline;
    length = total_yaksplines * sizeof(YAKUZA_yakspline_struct);
    NuFileWrite(file, bptr, length);

    for (lp = 0; lp < total_yaksplines; lp++) {
        yakspline[lp].pathpts =
                (YAKUZA_yakpathsplinepoint_struct *) ((int) yakspline_points + (int) yakspline[lp].pathpts);
    }
    bptr = (unsigned char *) yakspline_points;
    length = total_yakpoints * sizeof(YAKUZA_yakpathsplinepoint_struct);
    NuFileWrite(file, bptr, length);

    NuFileClose(file);
}

/*
================
YAKUZA_load_splines

Loads the paths of the mission from basename.yak. When there is no such file of version 1, they are made out
of the splines in basename.gsc and saved.
================
*/
void YAKUZA_load_splines(char *basename)
{
    NUGSCENE *scene;
    VARIPTR bufferptr;
    char *buffer;
    unsigned char *bptr;
    char fname[128];
    int length;
    int lp;
    NUFILE file;

    YAKUZA_outputfile.version = 0;

    NuStrCpy(fname, basename);
    NuStrCat(fname, ".yak");
    file = NuFileOpen(fname, NUFILE_READ);
    if (file) {
        bptr = (unsigned char *) &YAKUZA_outputfile;
        length = sizeof(YAKUZA_outputfile);
        NuFileRead(file, bptr, length);
    }

    if (YAKUZA_outputfile.version == 1) {
        total_yaksplines = YAKUZA_outputfile.total_yaksplines;
        total_yakpoints = YAKUZA_outputfile.total_yakpoints;

        length = total_yaksplines * sizeof(YAKUZA_yakspline_struct);
        yakspline = (YAKUZA_yakspline_struct *) ALLOC_mem(length);
        bptr = (unsigned char *) yakspline;
        NuFileRead(file, bptr, length);
        length = total_yakpoints * sizeof(YAKUZA_yakpathsplinepoint_struct);
        yakspline_points = (NUVEC *) ALLOC_mem(length);
        bptr = (unsigned char *) yakspline_points;
        NuFileRead(file, bptr, length);
        NuFileClose(file);

        for (lp = 0; lp < total_yaksplines; lp++) {
            yakspline[lp].pathpts =
                    (YAKUZA_yakpathsplinepoint_struct *) ((int) yakspline_points + (int) yakspline[lp].pathpts);
        }
        return;
    }

    if (file) {
        NuFileClose(file);
    }
    NuStrCpy(fname, basename);
    NuStrCat(fname, ".gsc");
    // No converted paths: make them out of the scene's splines. NuGScnRead's second argument is the end of the buffer,
    // as nu2's union of pointers
    buffer = NuMemAllocFn(1000000, "code/yakuza.c", 511);
    bufferptr.voidptr = buffer;
    scene = NuGScnRead(&bufferptr, (VARIPTR) (void *) (buffer + 1000000), fname);

    if (!scene) {
        printf("YAKUZA: Unable to load scene %s\n", fname);
        NuErrorProlog("code/yakuza.c", 518)("!!!! FILE ERROR !!!!");
    }

    yakspline_points = (NUVEC *) ALLOC_mem(0xC0000);
    yakspline = (YAKUZA_yakspline_struct *) ALLOC_mem(0xA000);

    total_yaksplines = 0;
    total_yakpoints = 0;
    YAKUZA_find_splines(scene);
    YAKUZA_convert_splines();

    NuMemFreeFn(temp_yakspline_data, "code/yakuza.c", 530);
    NuMemFreeFn(buffer, "code/yakuza.c", 531);
    NuGScnRemove(scene);
    YAKUZA_save_splines(basename);
}

/*
================
YAKUZA_calclinepos

Returns where pos lies along the line from pnt1 to pnt2, seen from above: 0 is pnt1, 1 is pnt2.
================
*/
float YAKUZA_calclinepos(NUVEC pnt1, NUVEC pnt2, NUVEC pos)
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
YAKUZA_calcsplinepoints

Works out the two ends of the section that a yakuza drives on, in its lane, and how far its speed brings it in
a frame, as a part of the section.
================
*/
void YAKUZA_calcsplinepoints(YAKUZA_yakuza_struct *yak)
{
    float xd;
    float zd;
    float lane = yakspline[yak->spline].pathpts[yak->srcpnt].lanepos[yak->path] / 256.0f;
    float spd;

    yak->srcpntpos.x = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].x
            + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].x
            - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].x) * lane;
    yak->srcpntpos.y = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].y
            + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].y
            - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].y) * lane;
    yak->srcpntpos.z = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].z
            + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].z
            - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].z) * lane;
    lane = yakspline[yak->spline].pathpts[yak->destpnt].lanepos[yak->path] / 256.0f;
    yak->destpntpos.x = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x
            + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].x
            - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x) * lane;
    yak->destpntpos.y = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y
            + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].y
            - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y) * lane;
    yak->destpntpos.z = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z
            + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].z
            - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z) * lane;

    xd = yak->destpntpos.x - yak->srcpntpos.x;
    zd = yak->destpntpos.z - yak->srcpntpos.z;

    yak->splinelen = NuFsqrt(xd * xd + zd * zd);
    spd = yak->spd;
    if (spd < 0.1f) {
        spd = 0.1f;
    }
    yak->splinespd = spd / yak->splinelen;
    yak->onspline = 1;
}

/*
================
YAKUZA_calcstartlinepos

Puts the start line of a race across a path at point pnt. Its ends go to startlinepos, linedist to each side
of the path.
================
*/
void YAKUZA_calcstartlinepos(int spline, int pnt)
{
    YAKUZA_positionsplinepoint_struct *pos;
    NUVEC pnt1;
    NUVEC pnt2;
    float scale;
    float cx;
    float cz;
    float x1;
    float z1;
    float x2;
    float z2;
    float dx;
    float dz;
    float sn;
    float cs;
    int ang;
    int lp;
    int pnts;

    pos = YAKUZA_positionspline[spline].pnts;
    pnts = YAKUZA_positionspline[spline].numpoints;
    scale = YAKUZA_positionspline[spline].scale;
    cx = YAKUZA_positionspline[spline].cx;
    cz = YAKUZA_positionspline[spline].cz;

    bestpos_splinestartpnt = pnt;
    for (lp = 0; lp < pnts; lp++) {
        if (pos[lp].linepos / 128 == pnt) {
            pnt = lp;
            break;
        }
    }

    x1 = pos[pnt].x * scale + cx;
    z1 = pos[pnt].z * scale + cz;

    x2 = pos[pnt + 1].x * scale + cx;
    z2 = pos[pnt + 1].z * scale + cz;

    dx = x1 - x2;
    dz = z1 - z2;
    ang = NuAtan2D(dx, dz);

    sn = COS16(ang);
    cs = SIN16(ang + 0x8000);

    startlinepos.x1 = x1 + linedist * sn;
    startlinepos.z1 = z1 + linedist * cs;
    startlinepos.x2 = x1 - linedist * sn;
    startlinepos.z2 = z1 - linedist * cs;

    // the same as two points; nothing uses them
    pnt1.x = startlinepos.x1;
    pnt1.y = 0.0f;
    pnt1.z = startlinepos.z1;
    pnt2.x = startlinepos.x2;
    pnt2.y = 0.0f;
    pnt2.z = startlinepos.z2;
}

/*
================
YAKUZA_getpossplinepoint

Works out how far the player has come in a race along a path, counted in points of the path with the laps
before, and returns it. bestpos_sortedpos becomes the number of yakuza ahead, and globals[6] 1 when a new lap
begins.
================
*/
float YAKUZA_getpossplinepoint(int spline)
{
    int lp;
    int best;
    int pnts;
    int p;
    int ang;
    int t;
    int t1;
    int t2;
    float x;
    float z;
    float px;
    float pz;
    float dx;
    float dz;
    float dist;
    float maxdist;
    float tmppos;
    YAKUZA_positionsplinepoint_struct *pos;
    float scale;
    float cx;
    float cz;
    NUVEC pnt1;
    NUVEC pnt2;
    NUVEC ps;

    pos = YAKUZA_positionspline[spline].pnts;
    pnts = YAKUZA_positionspline[spline].numpoints;
    scale = YAKUZA_positionspline[spline].scale;
    cx = YAKUZA_positionspline[spline].cx;
    cz = YAKUZA_positionspline[spline].cz;

    maxdist = 1e20f;

    x = vehicle[0].pos.x;
    z = vehicle[0].pos.z;

    // the nearest of the fine points, searched around the last one
    best = 0;
    p = bestpos_pnt - bestpos_range / 2;
    if (p < 0) {
        p += pnts;
    }
    for (lp = 0; lp < bestpos_range; lp++) {
        px = pos[p].x * scale + cx;
        pz = pos[p].z * scale + cz;
        dx = px - x;
        dz = pz - z;
        dist = dx * dx + dz * dz;
        if (dist < maxdist) {
            maxdist = dist;
            best = p;
        }
        p++;
        if (p >= pnts) {
            p = 0;
        }
    }

    bestpos_pnt = best;

    // the section of the path that belongs to it, or the next one, and the place in that section
    ps.x = vehicle[0].pos.x;
    ps.z = vehicle[0].pos.z;
    t1 = YAKUZA_positionsplinepoint[bestpos_pnt].linepos / 128;

    t2 = t1 + 1;
    if (t2 >= yakspline[spline].numpoints) {
        t2 -= yakspline[spline].numpoints;
    }
    pnt2.x = yakspline[spline].pathpts[t2].pnt[0].x;
    pnt2.z = yakspline[spline].pathpts[t2].pnt[0].z;

    ang = yakspline[spline].pathpts[t2].avgangle + 0x4000;
    pnt1.x = pnt2.x + SIN16(ang) * 8.0f;
    pnt1.z = pnt2.z + COS16(ang) * 8.0f;
    t = insideline(ps.x, ps.z, pnt2.x, pnt2.z, pnt1.x, pnt1.z);
    if (t == 1) {
        t1++;
        if (t1 >= yakspline[spline].numpoints) {
            t1 -= yakspline[spline].numpoints;
        }
    }
    t2 = t1 + 1;
    if (t2 >= yakspline[spline].numpoints) {
        t2 -= yakspline[spline].numpoints;
    }
    pnt1.x = yakspline[spline].pathpts[t1].pnt[0].x;
    pnt1.y = 0.0f;
    pnt1.z = yakspline[spline].pathpts[t1].pnt[0].z;
    pnt2.x = yakspline[spline].pathpts[t2].pnt[0].x;
    pnt2.y = 0.0f;
    pnt2.z = yakspline[spline].pathpts[t2].pnt[0].z;
    z = YAKUZA_calclinepos(pnt1, pnt2, ps);
    if (z < -1.5f) {
        z = -1.5f;
    }
    if (z > 1.5f) {
        z = 1.5f;
    }
    bestpos_currentpos = t1 + z;
    if (first_frame) {
        bestpos_oldcurrentpos = bestpos_currentpos;
    }

    if (bestpos_currentpos < 0.0f) {
        bestpos_currentpos += YAKUZA_positionspline[spline].numpoints;
    }

    x = vehicle[0].pos.x;
    z = vehicle[0].pos.z;

    // a jump by more than 120 points: the player has crossed the start
    if (abs((int) (bestpos_currentpos - bestpos_oldcurrentpos)) > 120) {
        if (bestpos_oldcurrentpos < bestpos_currentpos) {
            bestpos_lap--;
        } else {
            bestpos_lap++;
            globals[6] = 1.0f;
        }
    }
    bestpos_oldcurrentpos = bestpos_currentpos;
    // a lap counts as the number of fine points, more than the path has points. It is the same for the yakuza below
    bestpos_currentpos += bestpos_lap * YAKUZA_positionspline[spline].numpoints;

    oldvehposx = x;
    oldvehposz = z;

    // the yakuza, with the laps they have driven: how many are ahead?
    best = 0;
    for (lp = 0; lp < 32; lp++) {
        if (yakuza[lp].activated) {
            tmppos = yakuza[lp].srcpnt + yakuza[lp].splinepos;
            if (first_frame) {
                yakuza[lp].oldsplinepos = tmppos;
            }
            if (yakuza[lp].lap_check > 0) {
                yakuza[lp].lap_check--;
            } else if (abs((int) (tmppos - yakuza[lp].oldsplinepos)) > 120) {
                // BUG: tmppos is meant; splinepos is only the part of a section, from 0 to 1
                if (!(yakuza[lp].oldsplinepos < yakuza[lp].splinepos)) {
                    yakuza[lp].lap++;
                    yakuza[lp].lap_check = 3600;
                }
            }

            yakuza[lp].oldsplinepos = tmppos;

            tmppos = yakuza[lp].srcpnt + yakuza[lp].splinepos;
            tmppos += yakuza[lp].lap * YAKUZA_positionspline[spline].numpoints;
            if (bestpos_currentpos < tmppos) {
                best++;
            }
        }
    }
    bestpos_sortedpos = best;

    return bestpos_currentpos;
}

/*
================
YAKUZA_getclosestsplinepoint

Returns the point of a path that is nearest to the player, and keeps it in bestpnt. Height counts four times,
so that a road above or below isn't taken.
================
*/
int YAKUZA_getclosestsplinepoint(int spline)
{
    int lp;
    int best;
    float x;
    float y;
    float z;
    float px;
    float py;
    float pz;
    float dx;
    float dy;
    float dz;
    float dist;
    float maxdist;

    best = 0;
    maxdist = 1e12f;

    x = vehicle[0].pos.x;
    y = vehicle[0].pos.y;
    z = vehicle[0].pos.z;
    for (lp = 0; lp < yakspline[spline].numpoints; lp++) {
        px = yakspline[spline].pathpts[lp].pnt[0].x;
        py = yakspline[spline].pathpts[lp].pnt[0].y;
        pz = yakspline[spline].pathpts[lp].pnt[0].z;
        dx = px - x;
        dy = (py - y) * 4.0f;
        dz = pz - z;
        dist = dx * dx + dy * dy + dz * dz;
        if (dist < maxdist) {
            maxdist = dist;
            best = lp;
        }
    }

    bestpnt = best;

    return best;
}

/*
================
YAKUZA_checkpathblocked

Returns 1 when another vehicle stands near a yakuza's target in the strip that it needs to drive there,
otherwise 0.
================
*/
int YAKUZA_checkpathblocked(YAKUZA_yakuza_struct *yak)
{
    NUVEC pnt;
    NUVEC pnt1;
    NUVEC pnt2;
    NUVEC pnt3;
    NUVEC pnt4;
    float xd;
    float zd;
    float sn;
    float cs;
    int car;
    int hit;
    int ang;

    pnt = yak->target;

    xd = yak->veh->pos.x - pnt.x;
    zd = yak->veh->pos.z - pnt.z;
    ang = (NuAtan2D(xd, zd) + 0x8000) & 0xFFFF;
    sn = COS16(ang) * yakwidth;
    cs = SIN16(ang + 0x8000) * yakwidth;
    pnt1.x = yak->veh->pos.x - sn;
    pnt1.y = yak->veh->pos.y;
    pnt1.z = yak->veh->pos.z - cs;
    pnt2.x = yak->veh->pos.x + sn;
    pnt2.y = yak->veh->pos.y;
    pnt2.z = yak->veh->pos.z + cs;
    pnt3.x = pnt.x + sn;
    pnt3.y = pnt.y;
    pnt3.z = pnt.z + cs;
    pnt4.x = pnt.x - sn;
    pnt4.y = pnt.y;
    pnt4.z = pnt.z - cs;

    hit = 0;
    for (car = 0; car < 54; car++) {
        if (car < 2 || vehicle[car].box_nums[0]) {
            if (car != yak->num) {
                xd = vehicle[car].pos.x - pnt.x;
                zd = vehicle[car].pos.z - pnt.z;

                if (xd * xd + zd * zd < yakdistchecksquared) {
                    if (!insideline(vehicle[car].pos.x, vehicle[car].pos.z, pnt1.x, pnt1.z, pnt4.x, pnt4.z)) {
                        if (insideline(vehicle[car].pos.x, vehicle[car].pos.z, pnt2.x, pnt2.z, pnt3.x, pnt3.z)) {
                            hit = 1;
                            break;
                        }
                    }
                }
            }
        }
    }
    return hit;
}

/*
================
YAKUZA_checktargetpoint

The test of YAKUZA_checkpathblocked for the first six vehicles and the target pnt. Nothing is done with the
result.
================
*/
void YAKUZA_checktargetpoint(YAKUZA_yakuza_struct *yak, NUVEC pnt)
{
    NUVEC pnt1;
    NUVEC pnt2;
    NUVEC pnt3;
    NUVEC pnt4;
    float xd;
    float zd;
    float sn;
    float cs;
    int car;
    int ang;

    xd = yak->veh->pos.x - pnt.x;
    zd = yak->veh->pos.z - pnt.z;
    ang = (NuAtan2D(xd, zd) + 0x8000) & 0xFFFF;
    sn = COS16(ang) * yakwidth;
    cs = SIN16(ang + 0x8000) * yakwidth;
    pnt1.x = yak->veh->pos.x - sn;
    pnt1.y = yak->veh->pos.y;
    pnt1.z = yak->veh->pos.z - cs;
    pnt2.x = yak->veh->pos.x + sn;
    pnt2.y = yak->veh->pos.y;
    pnt2.z = yak->veh->pos.z + cs;
    pnt3.x = pnt.x + sn;
    pnt3.y = pnt.y;
    pnt3.z = pnt.z + cs;
    pnt4.x = pnt.x - sn;
    pnt4.y = pnt.y;
    pnt4.z = pnt.z - cs;

    for (car = 0; car < 6; car++) {
        if (car != yak->num) {
            xd = vehicle[car].pos.x - pnt.x;
            zd = vehicle[car].pos.z - pnt.z;

            if (xd * xd + zd * zd < yakdistchecksquared) {
                if (!insideline(vehicle[car].pos.x, vehicle[car].pos.z, pnt1.x, pnt1.z, pnt4.x, pnt4.z)) {
                    if (insideline(vehicle[car].pos.x, vehicle[car].pos.z, pnt2.x, pnt2.z, pnt3.x, pnt3.z)) {
                        break;
                    }
                }
            }
        }
    }
}

int yaksplinefrig = 0;
float yakfrigsize = 1.0f;

/*
================
YAKUZA_set_closest_node

Puts a yakuza on the road network: at the nearest node that has a way straight on, to the left and to the
right. Its target is the next node.
================
*/
void YAKUZA_set_closest_node(YAKUZA_yakuza_struct *yak)
{
    int lp;
    int best;
    int pnt;
    float dx;
    float dy;
    float dz;
    float bestdist;
    float dist;

    pnt = 0;
    best = 0;
    bestdist = 1e14f;

    for (lp = 0; lp < VEH_numpoints; lp++) {
        if (VEH_roads[lp].next != 0xFFFF && VEH_roads[lp].nextr != 0xFFFF && VEH_roads[lp].nextl != 0xFFFF) {
            dx = yak->veh->pos.x - VEH_roads[lp].sx;
            dy = (yak->veh->pos.y - VEH_roads[lp].sy) * 8.0f;
            dz = yak->veh->pos.z - VEH_roads[lp].sz;
            dist = dx * dx + dy * dy + dz * dz;
            if (dist < bestdist) {
                best = lp;
                bestdist = dist;
            }
        }
    }
    if (VEH_roads[best].next != 0xFFFF) {
        pnt = VEH_roads[best].next;
    } else if (VEH_roads[best].nextr != 0xFFFF) {
        pnt = VEH_roads[best].nextr;
    } else if (VEH_roads[best].nextl != 0xFFFF) {
        pnt = VEH_roads[best].nextl;
    }
    yak->srcpnt = best;
    yak->destpnt = pnt;
    yak->srcpntpos.x = VEH_roads[best].sx;
    yak->srcpntpos.y = VEH_roads[best].sy + 4.0f;
    yak->srcpntpos.z = VEH_roads[best].sz;
    yak->destpntpos.x = VEH_roads[pnt].sx;
    yak->destpntpos.y = VEH_roads[pnt].sy + 4.0f;
    yak->destpntpos.z = VEH_roads[pnt].sz;
}

/*
================
YAKUZA_get_best_node

Chooses the road node after destpnt: the one that leads most directly to yak->target, or the lane beside it
when the target is on that side. Without a way on, the yakuza stops. It is marked as being in trouble when it
is more than 10 below the road.
================
*/
void YAKUZA_get_best_node(YAKUZA_yakuza_struct *yak)
{
    int pnt;
    int curpnt;
    int ang;
    int bestang;
    int targetang;
    int np;
    int cp;
    int lanechange;
    int t1;
    int t2;
    float dx;
    float dz;
    float x0;
    float z0;
    float x1;
    float z1;
    float xa;
    float za;
    float xb;
    float zb;

    curpnt = yak->destpnt;
    bestang = 0;

    dx = VEH_roads[curpnt].sx - yak->target.x;
    dz = VEH_roads[curpnt].sz - yak->target.z;
    targetang = NuAtan2D(dx, dz);
    while (targetang < -0x8000) {
        targetang += 0x10000;
    }
    while (targetang > 0x7FFF) {
        targetang -= 0x10000;
    }
    pnt = -1;
    x0 = VEH_roads[curpnt].sx;
    z0 = VEH_roads[curpnt].sz;
    x1 = VEH_roads[VEH_roads[curpnt].next].sx;
    z1 = VEH_roads[VEH_roads[curpnt].next].sz;

    if (VEH_roads[curpnt].next != 0xFFFF) {
        dx = x0 - x1;
        dz = z0 - z1;
        ang = NuAtan2D(dx, dz) - targetang;
        while (ang < -0x8000) {
            ang += 0x10000;
        }
        while (ang > 0x7FFF) {
            ang -= 0x10000;
        }
        ang = (int) NuFabs(ang);
        bestang = ang;
        pnt = VEH_roads[curpnt].next;
    }
    np = VEH_roads[curpnt].nextr;
    cp = curpnt;
    if (np != 0xFFFF) {
        lanechange = 0;
        if (VEH_roads[np].nextl == curpnt) {
            t1 = np;
            xa = VEH_roads[t1].sx;
            za = VEH_roads[t1].sz;
            xb = VEH_roads[VEH_roads[t1].next].sx;
            zb = VEH_roads[VEH_roads[t1].next].sz;
            t1 = insideline(yak->target.x, yak->target.z, xa, za, xb, zb);
            t2 = insideline(VEH_roads[np].sx, VEH_roads[np].sz, x0, z0, x1, z1);
            cp = np;
            np = VEH_roads[np].next;
            if (t1 == t2) {
                lanechange = 1;
                pnt = np;
            }
        }

        if (lanechange == 0) {
            dx = VEH_roads[cp].sx - VEH_roads[np].sx;
            dz = VEH_roads[cp].sz - VEH_roads[np].sz;
            ang = NuAtan2D(dx, dz) - targetang;
            while (ang < -0x8000) {
                ang += 0x10000;
            }
            while (ang > 0x7FFF) {
                ang -= 0x10000;
            }
            ang = (int) NuFabs(ang);
            if (pnt == -1) {
                bestang = ang;
                pnt = np;
            } else {
                ang += 512;
                if (ang < bestang) {
                    bestang = ang;
                    pnt = np;
                }
            }
        }
    }
    np = VEH_roads[curpnt].nextl;
    cp = curpnt;
    if (np != 0xFFFF) {
        lanechange = 0;
        if (VEH_roads[np].nextr == curpnt) {
            t1 = np;
            xa = VEH_roads[t1].sx;
            za = VEH_roads[t1].sz;
            xb = VEH_roads[VEH_roads[t1].next].sx;
            zb = VEH_roads[VEH_roads[t1].next].sz;
            t1 = insideline(yak->target.x, yak->target.z, xa, za, xb, zb);
            t2 = insideline(VEH_roads[np].sx, VEH_roads[np].sz, x0, z0, x1, z1);
            cp = np;
            np = VEH_roads[np].next;
            if (t1 == t2) {
                lanechange = 1;
                pnt = np;
            }
        }
        if (lanechange == 0) {
            dx = VEH_roads[cp].sx - VEH_roads[np].sx;
            dz = VEH_roads[cp].sz - VEH_roads[np].sz;
            ang = NuAtan2D(dx, dz) - targetang;
            while (ang < -0x8000) {
                ang += 0x10000;
            }
            while (ang > 0x7FFF) {
                ang -= 0x10000;
            }
            ang = (int) NuFabs(ang);
            if (pnt == -1) {
                bestang = ang;
                pnt = np;
            } else {
                ang += 512;
                if (ang < bestang) {
                    bestang = ang;
                    pnt = np;
                }
            }
        }
    }

    if (pnt == -1) {
        yak->maxspeed = 0.0f;
    } else {
        yak->srcpnt = curpnt;
        yak->destpnt = pnt;

        yak->srcpntpos.x = yak->destpntpos.x;
        yak->srcpntpos.y = yak->destpntpos.y;
        yak->srcpntpos.z = yak->destpntpos.z;
        yak->destpntpos.x = VEH_roads[pnt].sx;
        yak->destpntpos.y = VEH_roads[pnt].sy + 4.0f;
        yak->destpntpos.z = VEH_roads[pnt].sz;
    }
    if (yak->veh->pos.y < yak->srcpntpos.y - 10.0f && yak->veh->pos.y < yak->destpntpos.y - 10.0f) {
        yak->introuble = 1;
    }
}

int yakuza_shift = 11;
NUVEC heli_amp = { 320.0f, 192.0f, 512.0f };
NUVEC heli_fre = { 512.0f, 256.0f, 384.0f };
float heliverspeed = 0.03f;
float helimaxyspd = 1.0f;
float helifrict = 0.2f;
float heliyfrict = 0.9f;
int HELIROTSPEED = 8;
float helixspeedangle = -750.0f;
float helizspeedangle = -16000.0f;

/*
================
YAKUZA_fly

Flies a helicopter along its path. It turns to the next point, keeps its height, leans into its movement and
sways a little.
================
*/
void YAKUZA_fly(YAKUZA_yakuza_struct *yak)
{
    float xd;
    float zd;
    float sn;
    float cs;
    float xm;
    float zm;
    int dang;
    int ang;
    float z;
    NUVEC ps;

    ps.x = yak->veh->pos.x;
    ps.z = yak->veh->pos.z;
    z = YAKUZA_calclinepos(yak->srcpntpos, yak->destpntpos, ps);
    if (z > 0.9f) {
        yak->srcpnt = yak->destpnt;
        yak->destpnt += yak->splinedir;
        if (yak->destpnt >= yakspline[yak->spline].numpoints - 1) {
            yak->destpnt = 0;
        }
        if (yak->destpnt < 0) {
            yak->destpnt = yakspline[yak->spline].numpoints - 1;
        }
        YAKUZA_calcsplinepoints(yak);
    }

    xd = yak->veh->pos.x - yak->destpntpos.x;
    zd = yak->veh->pos.z - yak->destpntpos.z;

    ang = (NuAtan2D(xd, zd) + 0x8000) & 0xFFFF;

    dang = (ang - (int) yak->rot.y) & 0xFFFF;
    if (dang > 0x7FFF) {
        dang -= 0x10000;
    }
    dang = (dang * HELIROTSPEED) >> 8;
    if (dang > 0x1000) {
        dang = 0x1000;
    }
    if (dang < -0x1000) {
        dang = -0x1000;
    }
    yak->rot.y = ((int) yak->rot.y + dang) & 0xFFFF;

    xd = SIN16(yak->rot.y) * yak->minspeed;
    zd = COS16((int) yak->rot.y) * yak->minspeed;
    yak->xm += xd;
    yak->zm += zd;
    if (yak->veh->pos.y < yak->destpntpos.y - 4.0f - 1.0f) {
        yak->ym += heliverspeed;
    }
    if (yak->veh->pos.y > yak->destpntpos.y - 4.0f + 1.0f) {
        yak->ym -= heliverspeed;
    }
    if (yak->ym > helimaxyspd) {
        yak->ym = helimaxyspd;
    }
    yak->ym *= heliyfrict;

    sn = SIN16(0x10000 - (int) yak->rot.y);
    cs = COS16(0x10000 - (int) yak->rot.y);
    xm = yak->xm * cs + yak->zm * sn;
    zm = -yak->xm * sn + yak->zm * cs;
    xd = zm * helixspeedangle;
    zd = -xm * helizspeedangle;
    if (xd > 2000.0f) {
        xd = 2000.0f;
    }
    if (xd < -2000.0f) {
        xd = -2000.0f;
    }
    if (zd > 2000.0f) {
        zd = 2000.0f;
    }
    if (zd < -2000.0f) {
        zd = -2000.0f;
    }
    if (xm > yak->maxspeed) {
        xm = yak->maxspeed;
    }
    if (xm < -yak->maxspeed) {
        xm = -yak->maxspeed;
    }
    if (zm > yak->maxspeed) {
        zm = yak->maxspeed;
    }
    if (zm < -yak->maxspeed) {
        zm = -yak->maxspeed;
    }
    sn = SIN16(yak->rot.y);
    cs = COS16(yak->rot.y);
    yak->xm = (xm * cs + zm * sn) * helifrict;
    yak->zm = (-xm * sn + zm * cs) * helifrict;
    yak->veh->pos.x += yak->xm;
    yak->veh->pos.y += yak->ym;
    yak->veh->pos.z += yak->zm;

    z = game_clock;
    NuMtxSetRotationZ(&yak->veh->car_position_matrix,
            (int) (SIN16(z * heli_fre.z) * heli_amp.z + zd));
    NuMtxRotateX(&yak->veh->car_position_matrix,
            (int) (COS16(z * heli_fre.x) * heli_amp.x + xd));
    NuMtxRotateY(&yak->veh->car_position_matrix,
            (int) (yak->rot.y + 0x8000 + SIN16(z * heli_fre.y) * heli_amp.y));
}

/*
================
YAKUZA_movesimple

Drives a yakuza towards destpntpos: sets the steering, and thrust or handbrake by the angle to it.
================
*/
void YAKUZA_movesimple(YAKUZA_yakuza_struct *yak)
{
    float acc;
    float xd;
    float zd;
    float sn;
    float cs;
    int dang;
    int ang;

    ang = (int) yak->veh->rot.y & 0xFFFF;
    sn = SIN16(0x10000 - ang);
    cs = COS16(0x10000 - ang);
    xd = yak->veh->linear_velocity.x;
    zd = yak->veh->linear_velocity.z;
    yak->forwardspd = -(-(xd * sn) + zd * cs);

    xd = yak->destpntpos.x - yak->veh->pos.x;
    zd = yak->destpntpos.z - yak->veh->pos.z;

    dang = (NuAtan2D(xd, zd) + 0x8000) & 0xFFFF;
    ang = (int) yak->veh->rot.y & 0xFFFF;
    ang = dang - ang;
    if (ang > 0x7FFF) {
        ang -= 0x10000;
    }
    if (ang < -0x8000) {
        ang += 0x10000;
    }
    if (ang < -yak->veh->ctemplate->MAX_STEERING * 1.8f) {
        ang = (int) (-yak->veh->ctemplate->MAX_STEERING * 1.8f);
    }
    if (ang > yak->veh->ctemplate->MAX_STEERING * 1.8f) {
        ang = (int) (yak->veh->ctemplate->MAX_STEERING * 1.8f);
    }
    yak->veh->steering_amount = ang;

    ang = abs(ang) >> yakuza_shift;
    if (ang > 15) {
        ang = 15;
    }
    yak->drivespd = cornerspeeds[ang];
    if (yak->drivespd > yak->maxspeed) {
        yak->drivespd = yak->maxspeed;
    }

    acc = 0.0f;
    if (yak->minspeed > 0.0f) {
        if (yak->forwardspd < yak->drivespd) {
            if (yak->forwardspd < yak->maxspeed) {
                acc = (yak->maxspeed - yak->forwardspd) * 32.0f;
            }

            yak->veh->handbrake = 0.0f;
        } else {
            yak->veh->handbrake = 0.125f;
        }
    } else {
        yak->veh->handbrake = 1.0f;
    }
    if (acc > yak->veh->ctemplate->CONSTANT_CAR_THRUST) {
        acc = yak->veh->ctemplate->CONSTANT_CAR_THRUST;
    }
    if (acc < -yak->veh->ctemplate->CONSTANT_CAR_THRUST) {
        acc = -yak->veh->ctemplate->CONSTANT_CAR_THRUST;
    }
    if (yak->slowdowncounter) {
        yak->slowdowncounter--;
        yak->veh->handbrake = 0.33f;
    }
    yak->veh->car_thrust = acc;
}

/*
================
YAKUZA_movenode

Drives a yakuza along the roads towards yak->target. After nine tenths of the way to a node it chooses the
next one.
================
*/
void YAKUZA_movenode(YAKUZA_yakuza_struct *yak)
{
    float z;
    NUVEC ps;

    ps.x = yak->veh->pos.x;
    ps.z = yak->veh->pos.z;
    z = YAKUZA_calclinepos(yak->srcpntpos, yak->destpntpos, ps);
    if (z > 0.9f) {
        YAKUZA_get_best_node(yak);
        yak->foundnodetime = 0;
    }

    YAKUZA_movesimple(yak);
}

/*
================
YAKUZA_moveyak

Drives a yakuza along its path: it follows its lane, brakes before corners, and turns round when
YAKUZA_swapdir has asked for it.
================
*/
void YAKUZA_moveyak(YAKUZA_yakuza_struct *yak)
{
    NUVEC ps;
    NUVEC pnta;
    NUVEC pntb;
    NUVEC pnt1;
    float z;
    float xd;
    float zd;
    float acc;
    float cs;
    float sn;
    float lane;
    float ld;
    int p1;
    int p2;
    int t;
    int dang;
    int ang;
    int tpnt;

    yak->wait = 0;

    yak->drivespd = cornerspeeds[0];
    if (yak->drivespd > yak->maxspeed) {
        yak->drivespd = yak->maxspeed;
    }
    if (yak->wait <= 0 || yak->turnonspot) {
        ang = (int) yak->veh->rot.y & 0xFFFF;
        sn = SIN16(0x10000 - ang);
        cs = COS16(0x10000 - ang);
        xd = yak->veh->linear_velocity.x;
        zd = yak->veh->linear_velocity.z;
        yak->forwardspd = -(-(xd * sn) + zd * cs);
    }

    // turning round: stop, then to and fro with full lock until the direction has changed enough
    if (yak->turnonspot) {
        if (yak->turnstop) {
            if (yak->forwardspd > 0.0f) {
                yak->veh->car_thrust = -yak->veh->ctemplate->CONSTANT_CAR_THRUST * 2.0f;
            } else {
                yak->turnstop = 0;
            }
        } else {
            yak->turntimer--;
            if (yak->turntimer <= 0) {
                yak->turntimer += ttimer2;
                yak->turndir = -yak->turndir;
            }
            if (yak->turndir < 0) {
                yak->veh->car_thrust = -yak->veh->ctemplate->CONSTANT_CAR_THRUST;
                if (yak->turndir & 1) {
                    yak->veh->steering_amount = -yak->veh->ctemplate->MAX_STEERING * 2.5f;
                } else {
                    yak->veh->steering_amount = yak->veh->ctemplate->MAX_STEERING * 2.5f;
                }
            } else {
                yak->veh->car_thrust = yak->veh->ctemplate->CONSTANT_CAR_THRUST;
                if (yak->turndir & 1) {
                    yak->veh->steering_amount = yak->veh->ctemplate->MAX_STEERING * 2.5f;
                } else {
                    yak->veh->steering_amount = -yak->veh->ctemplate->MAX_STEERING * 2.5f;
                }
            }
        }
        ang = (yak->turninitialroty - (int) yak->veh->rot.y) & 0xFFFF;
        if (ang > 0x7FFF) {
            ang -= 0x10000;
        }
        if (abs(ang) > 28000) {
            yak->turnonspot = 0;
            yak->turntimer = 0;
        }
    }

    if (yak->wait <= 0) {
        ps.x = yak->veh->pos.x;
        ps.y = yak->veh->pos.y;
        ps.z = yak->veh->pos.z;

        pnta.x = yak->srcpntpos.x;
        pnta.y = yak->srcpntpos.y;
        pnta.z = yak->srcpntpos.z;
        pntb.x = yak->destpntpos.x;
        pntb.y = yak->destpntpos.y;
        pntb.z = yak->destpntpos.z;

        // past the end of the section: go on to the next one
        p1 = yak->srcpnt;
        p2 = yak->destpnt;
        if (p2 >= yakspline[yak->spline].numpoints) {
            p2 = 0;
        }
        ang = yakspline[yak->spline].pathpts[p2].avgangle + 0x4000;
        pnt1.x = pntb.x + SIN16(ang) * 8.0f;
        pnt1.z = pntb.z + COS16(ang) * 8.0f;

        t = insideline(ps.x, ps.z, pntb.x, pntb.z, pnt1.x, pnt1.z);

        if ((t == 1 && yak->splinedir > 0) || (t != 1 && yak->splinedir < 0)) {
            yak->foundnodetime = 0;
            yak->srcpnt = yak->destpnt;
            yak->destpnt += yak->splinedir;
            if (yak->destpnt >= yakspline[yak->spline].numpoints - 1) {
                yak->destpnt = 0;
            }
            if (yak->destpnt < 0) {
                yak->destpnt = yakspline[yak->spline].numpoints - 1;
            }
            YAKUZA_calcsplinepoints(yak);
        }

        // before its start: go back to the one before
        p1 = yak->srcpnt;
        ang = yakspline[yak->spline].pathpts[p1].avgangle + 0x4000;
        pnt1.x = pnta.x + SIN16(ang) * 8.0f;
        pnt1.z = pnta.z + COS16(ang) * 8.0f;

        t = insideline(ps.x, ps.z, pnta.x, pnta.z, pnt1.x, pnt1.z);
        if ((t != 1 && yak->splinedir > 0) || (t == 1 && yak->splinedir < 0)) {
            p2 = yak->srcpnt - yak->splinedir;
            if (p2 >= yakspline[yak->spline].numpoints) {
                p2 = 0;
            }
            if (p2 < 0) {
                p2 = yakspline[yak->spline].numpoints - 1;
            }
            yak->destpnt = p1;
            yak->srcpnt = p2;
            YAKUZA_calcsplinepoints(yak);
        }
        z = YAKUZA_calclinepos(yak->srcpntpos, yak->destpntpos, ps);
        yak->splinepos = z;

        if (yaksplinefrig == 1) {
            yak->splinepos += yak->splinespd * yakfrigsize;
        }
        if (yaksplinefrig == 2) {
            yak->splinepos -= yak->splinespd * yakfrigsize;
        }

        // the braking distance reaches into the next section: slow down for the corner
        yak->cornersplinepos = yak->splinepos + yak->splinespd * yak->forwardspd * brakedist;
        if (yak->cornersplinepos > 0.9999f) {
            if (yak->splinedir > 0) {
                p1 = yak->srcpnt;
                p2 = yak->destpnt;
            } else {
                p1 = yak->destpnt;
                p2 = yak->srcpnt;
            }

            ang = (yakspline[yak->spline].pathpts[p1].angle - yakspline[yak->spline].pathpts[p2].angle) & 0xFFFF;
            if (ang > 0x7FFF) {
                ang -= 0x10000;
            }
            ang = abs(ang) >> 11;
            if (ang > 15) {
                ang = 15;
            }
            yak->drivespd = cornerspeeds[ang];
            if (yak->drivespd > yak->maxspeed) {
                yak->drivespd = yak->maxspeed;
            }
            yak->cornersplinepos = 0.9999f;
        } else {
            yak->drivespd = cornerspeeds[0];
            if (yak->drivespd > yak->maxspeed) {
                yak->drivespd = yak->maxspeed;
            }
        }

        // the target: a point on the lane, lookdist ahead, in this section or in the next one
        p1 = yak->destpnt;
        tpnt = yak->srcpnt;
        ld = lookdist;

        yak->destsplinepos = yak->splinepos + yak->splinespd * ld;
        if (yak->destsplinepos >= 1.0f) {
            yak->destsplinepos -= 1.0f;

            yak->destsplinepos /= yak->splinespd;

            p1 += yak->splinedir;
            if (p1 >= yakspline[yak->spline].numpoints) {
                p1 = 0;
            }
            if (p1 < 0) {
                p1 = yakspline[yak->spline].numpoints - 1;
            }

            lane = yakspline[yak->spline].pathpts[yak->destpnt].lanepos[yak->path] / 256.0f;
            lane += yak->lane;
            if (lane < 0.01f) {
                lane = 0.01f;
            }
            if (lane > 0.99f) {
                lane = 0.99f;
            }
            pnta.x = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].x
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x) * lane;
            pnta.y = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].y
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y) * lane;
            pnta.z = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].z
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z) * lane;
            lane = yakspline[yak->spline].pathpts[p1].lanepos[yak->path] / 256.0f;
            lane += yak->lane;
            if (lane < 0.01f) {
                lane = 0.01f;
            }
            if (lane > 0.99f) {
                lane = 0.99f;
            }
            pntb.x = yakspline[yak->spline].pathpts[p1].pnt[0].x
                    + (yakspline[yak->spline].pathpts[p1].pnt[1].x - yakspline[yak->spline].pathpts[p1].pnt[0].x)
                    * lane;
            pntb.y = yakspline[yak->spline].pathpts[p1].pnt[0].y
                    + (yakspline[yak->spline].pathpts[p1].pnt[1].y - yakspline[yak->spline].pathpts[p1].pnt[0].y)
                    * lane;
            pntb.z = yakspline[yak->spline].pathpts[p1].pnt[0].z
                    + (yakspline[yak->spline].pathpts[p1].pnt[1].z - yakspline[yak->spline].pathpts[p1].pnt[0].z)
                    * lane;
            xd = pnta.x - pntb.x;
            zd = pnta.z - pntb.z;
            z = NuFsqrt(xd * xd + zd * zd);
            zd = yak->spd / z;
            yak->destsplinepos *= zd;
            if (yak->destsplinepos >= 0.99f) {
                yak->destsplinepos = 0.99f;
            }
            tpnt++;
            if (tpnt >= yakspline[yak->spline].numpoints) {
                tpnt = 0;
            }
        } else {
            lane = yakspline[yak->spline].pathpts[yak->srcpnt].lanepos[yak->path] / 256.0f;
            lane += yak->lane;
            if (lane < 0.01f) {
                lane = 0.01f;
            }
            if (lane > 0.99f) {
                lane = 0.99f;
            }
            pnta.x = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].x
                    + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].x
                    - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].x) * lane;
            pnta.y = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].y
                    + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].y
                    - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].y) * lane;
            pnta.z = yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].z
                    + (yakspline[yak->spline].pathpts[yak->srcpnt].pnt[1].z
                    - yakspline[yak->spline].pathpts[yak->srcpnt].pnt[0].z) * lane;

            lane = yakspline[yak->spline].pathpts[yak->destpnt].lanepos[yak->path] / 256.0f;
            lane += yak->lane;
            if (lane < 0.01f) {
                lane = 0.01f;
            }
            if (lane > 0.99f) {
                lane = 0.99f;
            }
            pntb.x = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].x
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].x) * lane;
            pntb.y = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].y
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].y) * lane;
            pntb.z = yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z
                    + (yakspline[yak->spline].pathpts[yak->destpnt].pnt[1].z
                    - yakspline[yak->spline].pathpts[yak->destpnt].pnt[0].z) * lane;
        }

        z = yak->destsplinepos - (int) yak->destsplinepos;
        yak->target.x = pnta.x + (pntb.x - pnta.x) * z;
        yak->target.y = pnta.y + (pntb.y - pnta.y) * z;
        yak->target.z = pnta.z + (pntb.z - pnta.z) * z;

        if (yak->lane > 0.0f) {
            yak->lane -= 0.0075f;
            if (yak->lane < 0.0f) {
                yak->lane = 0.0f;
            }
        } else if (yak->lane < 0.0f) {
            yak->lane += 0.0075f;
            if (yak->lane > 0.0f) {
                yak->lane = 0.0f;
            }
        }
    }

    // steer to the target
    if (yak->turnonspot == 0) {
        xd = yak->target.x - yak->veh->pos.x;
        zd = yak->target.z - yak->veh->pos.z;
        dang = (NuAtan2D(xd, zd) + 0x8000) & 0xFFFF;
        ang = (int) yak->veh->rot.y & 0xFFFF;
        ang = dang - ang;
        if (ang > 0x7FFF) {
            ang -= 0x10000;
        }
        if (ang < -0x8000) {
            ang += 0x10000;
        }
        if (ang < -yak->veh->ctemplate->MAX_STEERING) {
            ang = (int) -yak->veh->ctemplate->MAX_STEERING;
        }
        if (ang > yak->veh->ctemplate->MAX_STEERING) {
            ang = (int) yak->veh->ctemplate->MAX_STEERING;
        }
        yak->veh->steering_amount = ang;

        acc = 0.0f;
        if (yak->minspeed > 0.0f) {
            if (yak->forwardspd < yak->drivespd) {
                if (yak->forwardspd < yak->maxspeed) {
                    acc = (yak->maxspeed - yak->forwardspd) * 24.0f;
                }

                yak->veh->handbrake = 0.0f;
            } else {
                yak->veh->handbrake = 0.125f;
            }
        } else {
            yak->veh->handbrake = 1.0f;
        }
        if (acc > yak->veh->ctemplate->CONSTANT_CAR_THRUST) {
            acc = yak->veh->ctemplate->CONSTANT_CAR_THRUST;
        }
        if (acc < -yak->veh->ctemplate->CONSTANT_CAR_THRUST) {
            acc = -yak->veh->ctemplate->CONSTANT_CAR_THRUST;
        }
        if (yak->slowdowncounter) {
            yak->slowdowncounter--;

            yak->veh->handbrake = 0.33f;
        }
        yak->veh->car_thrust = acc;
    }

    yak->wait--;
    if (yak->wait < 0) {
        yak->wait++;
    }
}

/*
================
YAKUZA_drawpositionpointspline

Draws the points startpnt to endpnt that YAKUZA_creatpositionpointspline has made for the first path, for the
developers.
================
*/
void YAKUZA_drawpositionpointspline(void)
{
    NUVEC pos1a;
    NUVEC pos1b;
    YAKUZA_positionsplinepoint_struct *pos;
    float scale;
    float cx;
    float cz;
    int lp;
    int p;
    int pnts;
    int spline;

    spline = 0;

    pos = YAKUZA_positionspline[spline].pnts;
    pnts = YAKUZA_positionspline[spline].numpoints;
    scale = YAKUZA_positionspline[spline].scale;
    cx = YAKUZA_positionspline[spline].cx;
    cz = YAKUZA_positionspline[spline].cz;

    for (lp = startpnt; lp < endpnt; lp++) {
        pos1b.x = pos1a.x;
        pos1b.y = pos1a.y;
        pos1b.z = pos1a.z;
        p = lp;
        if (p >= pnts) {
            p = 0;
        }
        pos1a.x = pos[p].x * scale + cx;
        pos1a.y = 0.0f;
        pos1a.z = pos[p].z * scale + cz;
        EDITOR_drawcross(&pos1a, 1.0f, EDIT_MAGENTA);
    }
}

/*
================
YAKUZA_save_pospointsplines

Writes the points of YAKUZA_creatpositionpointspline to a file. The addresses in YAKUZA_positionspline are
offsets afterwards.
================
*/
void YAKUZA_save_pospointsplines(char *filename)
{
    NUFILE file;
    unsigned char *bptr;
    int length;
    int lp;

    file = NuFileOpen(filename, NUFILE_WRITE);

    YAKUZA_posoutputfile.version = 1;
    YAKUZA_posoutputfile.total_pospoints = total_pospoints;
    bptr = (unsigned char *) &YAKUZA_posoutputfile;
    length = sizeof(YAKUZA_posoutputfile);
    NuFileWrite(file, bptr, length);

    // in the file, pnts is an offset from the first point
    for (lp = 0; lp < 8; lp++) {
        YAKUZA_positionspline[lp].pnts =
                (YAKUZA_positionsplinepoint_struct *) ((int) YAKUZA_positionspline[lp].pnts
                - (int) YAKUZA_positionsplinepoint);
    }
    bptr = (unsigned char *) YAKUZA_positionspline;
    length = sizeof(YAKUZA_positionspline);
    NuFileWrite(file, bptr, length);

    bptr = (unsigned char *) YAKUZA_positionsplinepoint;
    length = total_pospoints * sizeof(YAKUZA_positionsplinepoint_struct);
    NuFileWrite(file, bptr, length);

    NuFileClose(file);
}

/*
================
YAKUZA_load_pospointsplines

Loads the points that YAKUZA_save_pospointsplines has written. Returns 0, or 1 when the file is missing or has
another version; in the second case it stays open.
================
*/
int YAKUZA_load_pospointsplines(char *filename)
{
    NUFILE file;
    unsigned char *bptr;
    int length;
    int lp;

    YAKUZA_posoutputfile.version = -1;

    file = NuFileOpen(filename, NUFILE_READ);
    if (file) {
        bptr = (unsigned char *) &YAKUZA_posoutputfile;
        length = sizeof(YAKUZA_posoutputfile);
        NuFileRead(file, bptr, length);
        if (YAKUZA_posoutputfile.version == 1) {
            total_pospoints = YAKUZA_posoutputfile.total_pospoints;
            bptr = (unsigned char *) YAKUZA_positionspline;
            length = sizeof(YAKUZA_positionspline);
            NuFileRead(file, bptr, length);

            YAKUZA_positionsplinepoint =
                    (YAKUZA_positionsplinepoint_struct *) ALLOC_mem(total_pospoints
                    * sizeof(YAKUZA_positionsplinepoint_struct));

            for (lp = 0; lp < 8; lp++) {
                YAKUZA_positionspline[lp].pnts =
                        (YAKUZA_positionsplinepoint_struct *) ((int) YAKUZA_positionspline[lp].pnts
                        + (int) YAKUZA_positionsplinepoint);
            }
            bptr = (unsigned char *) YAKUZA_positionsplinepoint;
            length = total_pospoints * sizeof(YAKUZA_positionsplinepoint_struct);
            NuFileRead(file, bptr, length);
        } else {
            return 1;
        }
    } else {
        return 1;
    }
    NuFileClose(file);
    return 0;
}

/*
================
YAKUZA_creatpositionpointspline

Divides the first path into points about pospntacc apart, by which YAKUZA_getpossplinepoint finds the player,
and saves them. The memory is freed again: load the file to use them.
================
*/
void YAKUZA_creatpositionpointspline(char *filename)
{
    int lp;
    int p;
    int p2;
    int pnt;
    int pnts;
    int num;
    float dx;
    float dz;
    float x;
    float z;
    float cx;
    float cz;
    float minx;
    float minz;
    float maxx;
    float maxz;
    float x1;
    float z1;
    float x2;
    float z2;
    float ln;
    float sx;
    float sz;
    float size;
    float scale;
    float maxlength;
    int spline;
    YAKUZA_positionsplinepoint_struct *pos;

    YAKUZA_positionsplinepoint = NuMemAllocFn(0x1800, "code/yakuza.c", 2353);

    total_pospoints = 0;

    minx = 1e9f;
    minz = 1e9f;
    maxx = -1e9f;
    maxz = -1e9f;

    spline = 0;

    pnts = yakspline[spline].numpoints;

    for (p = 0; p < pnts; p++) {
        x = (yakspline[spline].pathpts[p].pnt[0].x + yakspline[spline].pathpts[p].pnt[1].x) / 2.0f;
        z = (yakspline[spline].pathpts[p].pnt[0].z + yakspline[spline].pathpts[p].pnt[1].z) / 2.0f;
        if (x < minx) {
            minx = x;
        }
        if (z < minz) {
            minz = z;
        }
        if (x > maxx) {
            maxx = x;
        }
        if (z > maxz) {
            maxz = z;
        }
    }
    cx = (maxx + minx) / 2.0f;
    cz = (maxz + minz) / 2.0f;
    sx = abs((int) (cx - minx));
    sz = abs((int) (cz - minz));
    size = sx;
    if (sz > size) {
        size = sz;
    }
    size *= 1.0125f;
    // guess: size / 32000 is meant. The points are divided by scale and lose most of their precision
    scale = 32000.0f / size;

    pos = YAKUZA_positionsplinepoint;
    pnt = 0;
    maxlength = 0.0f;
    for (p = 0; p < pnts; p++) {
        p2 = p + 1;
        if (p2 >= pnts) {
            p2 = 0;
        }
        x1 = (yakspline[spline].pathpts[p].pnt[0].x + yakspline[spline].pathpts[p].pnt[1].x) / 2.0f;
        z1 = (yakspline[spline].pathpts[p].pnt[0].z + yakspline[spline].pathpts[p].pnt[1].z) / 2.0f;
        x2 = (yakspline[spline].pathpts[p2].pnt[0].x + yakspline[spline].pathpts[p2].pnt[1].x) / 2.0f;
        z2 = (yakspline[spline].pathpts[p2].pnt[0].z + yakspline[spline].pathpts[p2].pnt[1].z) / 2.0f;
        dx = x2 - x1;
        dz = z2 - z1;
        ln = NuFsqrt(dx * dx + dz * dz);
        if (ln > maxlength) {
            maxlength = ln;
        }
        num = (int) (ln / pospntacc);
        if (num <= 0) {
            num = 1;
        }
        dx /= num;
        dz /= num;
        ln = 1.0f / num;
        for (lp = 0; lp < num; lp++) {
            x1 += dx;
            z1 += dz;
            pos[pnt].x = (int) ((x1 - cx) / scale);
            pos[pnt].z = (int) ((z1 - cz) / scale);
            pos[pnt].linepos = (int) ((p + ln * lp) * 128.0f);

            pnt++;
        }
    }

    YAKUZA_positionspline[spline].pnts = YAKUZA_positionsplinepoint;
    YAKUZA_positionspline[spline].numpoints = pnt;
    YAKUZA_positionspline[spline].scale = scale;
    YAKUZA_positionspline[spline].cx = cx;
    YAKUZA_positionspline[spline].cz = cz;

    total_pospoints += pnt;

    YAKUZA_save_pospointsplines(filename);

    NuMemFreeFn(YAKUZA_positionsplinepoint, "code/yakuza.c", 2435);
}

int lanedraw = 0;
int drawpath = -1;

/*
================
YAKUZA_drawspline

Draws the two edges and one lane of a path, for the developers.
================
*/
void YAKUZA_drawspline(int spline)
{
    NUVEC pos1a;
    NUVEC pos1b;
    NUVEC pos2a;
    NUVEC pos2b;
    float lane;
    int lp;
    int p;
    int pth;
    int col;
    int num;

    // the two edges
    for (pth = 0; pth < 2; pth++) {
        switch (pth) {
        case 0:
        default:
            col = EDIT_GREEN;
            break;
        case 1:
            col = EDIT_YELLOW;
            break;
        }
        if (yakspline[spline].flags & 0x1) {
            num = yakspline[spline].numpoints;
        } else {
            num = yakspline[spline].numpoints - 1;
        }
        for (lp = 0; lp <= num; lp++) {
            pos1b.x = pos1a.x;
            pos1b.y = pos1a.y;
            pos1b.z = pos1a.z;
            p = lp;
            if (p >= yakspline[spline].numpoints) {
                p = 0;
            }
            pos1a.x = yakspline[spline].pathpts[p].pnt[pth].x;
            pos1a.y = yakspline[spline].pathpts[p].pnt[pth].y;
            pos1a.z = yakspline[spline].pathpts[p].pnt[pth].z;

            if (lp) {
                EDITOR_drawline(&pos1a, &pos1b, col);
                if (lp == 1) {
                    EDITOR_drawcircle(&pos1a, 2.5f, col);
                }
            } else {
                EDITOR_drawcircle(&pos1a, 5.0f, col);
            }
        }
    }

    // one lane a frame, one after the other, or always the lane drawpath
    pth = lanedraw;
    lanedraw++;
    if (drawpath >= 0) {
        lanedraw = drawpath;
    }
    if (lanedraw >= yakspline[spline].numpaths) {
        lanedraw = 0;
    }

    switch (pth) {
    case 0:
    default:
        col = EDIT_ORANGE;
        break;
    case 1:
        col = EDIT_CYAN;
        break;
    case 2:
        col = EDIT_GREEN;
        break;
    case 3:
        col = EDIT_YELLOW;
        break;
    }
    for (lp = 0; lp <= num; lp++) {
        pos1b.x = pos1a.x;
        pos1b.y = pos1a.y;
        pos1b.z = pos1a.z;
        p = lp;
        if (p >= yakspline[spline].numpoints) {
            p = 0;
        }
        pos2a.x = yakspline[spline].pathpts[p].pnt[0].x;
        pos2a.y = yakspline[spline].pathpts[p].pnt[0].y;
        pos2a.z = yakspline[spline].pathpts[p].pnt[0].z;
        pos2b.x = yakspline[spline].pathpts[p].pnt[1].x;
        pos2b.y = yakspline[spline].pathpts[p].pnt[1].y;
        pos2b.z = yakspline[spline].pathpts[p].pnt[1].z;
        lane = yakspline[spline].pathpts[p].lanepos[pth] / 256.0f;
        pos1a.x = pos2a.x + (pos2b.x - pos2a.x) * lane;
        pos1a.y = pos2a.y + (pos2b.y - pos2a.y) * lane;
        pos1a.z = pos2a.z + (pos2b.z - pos2a.z) * lane;
        if (lp) {
            EDITOR_drawline(&pos1a, &pos1b, col);
        }
    }
}

float yakuza_frigheight = 5.0f;
float followdist = 100352.0f;
float idealdist = 8192.0f;
int outerfollowtime = 300;

onscreen_message_struct onscreen_message[] = {
    { { TEXT_EXTENDTIME, -1, -1, -1 } },
    { { TEXT_EXTENDTIME, TEXT_PLATEACQUIRED, -1, -1 } },
    { { TEXT_PLATERETRIEVED, -1, -1, -1 } },
    { { TEXT_PLATESTOLEN, -1, -1, -1 } },
    { { TEXT_GETTOGOAL, -1, -1, -1 } },
    { { TEXT_PROTECTBUS, -1, -1, -1 } },
    { { TEXT_DESTROYALLYAK, -1, -1, -1 } },
    { { TEXT_LEV10B_INTRO, -1, -1, -1 } },
    { { TEXT_READY, -1, -1, -1 } },
    { { TEXT_GO, -1, -1, -1 } },
    { { TEXT_GOTONEXTWHARF, -1, -1, -1 } },
    { { TEXT_RADIATIONPICKEDUP, -1, -1, -1 } },
    { { TEXT_RADIATIONDROPPEDOFF, -1, -1, -1 } },
    { { TEXT_WATCHGEIGERGAUGE, -1, -1, -1 } },
    { { TEXT_COLLECTPLUTONIUM, -1, -1, -1 } },
    { { TEXT_THATSOURCOMPETITION, -1, -1, -1 } },
    { { TEXT_2LAPSTOGO, -1, -1, -1 } },
    { { TEXT_LASTLAP, -1, -1, -1 } },
    { { TEXT_HURRYHURRYHURRY, -1, -1, -1 } },
    { { TEXT_DONTSLOWDOWN, -1, -1, -1 } },
    { { TEXT_GETCOUNTERFEITPLATES, -1, -1, -1 } },
    { { TEXT_GETTOGOAL2, -1, -1, -1 } },
    { { TEXT_DIMSUMINTRO1, -1, -1, -1 } },
    { { TEXT_DIMSUMINTRO2, -1, -1, -1 } },
    { { TEXT_DIMSUMALMOSTDONE, -1, -1, -1 } },
    { { TEXT_DEMOLISHYAKUZA1, -1, -1, -1 } },
    { { TEXT_DEMOLISHYAKUZA2A, -1, -1, -1 } },
    { { TEXT_DEMOLISHYAKUZA2B, -1, -1, -1 } },
    { { TEXT_LEV2A_INTRO1, -1, -1, -1 } },
    { { TEXT_LEV2A_INTRO2, -1, -1, -1 } },
    { { TEXT_FENGSHUIRESCUED, -1, -1, -1 } },
    { { TEXT_GETTOTHECHOPPER, -1, -1, -1 } },
    { { TEXT_LEV7B_INTRO1, -1, -1, -1 } },
    { { TEXT_LEV7B_INTRO2, -1, -1, -1 } },
    { { TEXT_MICROFILMRECOVERED, -1, -1, -1 } },
    { { TEXT_LEV9B_INTRO, -1, -1, -1 } },
    { { TEXT_COLLECT10000DOLLARS, -1, -1, -1 } },
    { { TEXT_BOMBRUNINTRO, -1, -1, -1 } },
    { { TEXT_BOMBDEACTIVATED, -1, -1, -1 } },
    { { TEXT_HURRYHURRY, -1, -1, -1 } },
    { { TEXT_NERVEGASINTRO, -1, -1, -1 } },
    { { TEXT_NERVEGASPICKEDUP, -1, -1, -1 } },
    { { TEXT_NERVEGASDROPPEDOFF, -1, -1, -1 } },
    { { TEXT_WATCHNERVEGASGAUGE, -1, -1, -1 } },
    { { TEXT_PICTUREINTRO, -1, -1, -1 } },
    { { TEXT_PICTURETAKEN, -1, -1, -1 } },
    { { TEXT_PICTUREDAMAGED, -1, -1, -1 } },
    { { TEXT_PICTUREDROPOFF, -1, -1, -1 } },
    { { TEXT_RUSHHOURINTRO, -1, -1, -1 } },
    { { TEXT_RUSHHOURDROPPEDOFF, -1, -1, -1 } },
    { { TEXT_SECRETITEMINTRO, -1, -1, -1 } },
    { { TEXT_SECRETITEMGOT, -1, -1, -1 } },
    { { TEXT_BRIEFCASEINTRO, -1, -1, -1 } },
    { { TEXT_BRIEFCASEFOUND, -1, -1, -1 } },
    { { TEXT_BRIEFCASEGETTOAIRPORT, -1, -1, -1 } },
    { { TEXT_FASTFOODINTRO, -1, -1, -1 } },
    { { TEXT_FASTFOODFOUND, -1, -1, -1 } },
    { { TEXT_FASTFOODDROPPEDOFF, -1, -1, -1 } },
    { { TEXT_FASTFOODGETTOSHOP, -1, -1, -1 } },
    { { TEXT_LEV1B_INTRO, -1, -1, -1 } },
    { { TEXT_PASSEDCHECKPOINTB, -1, -1, -1 } },
    { { TEXT_CASHRECOVERED, -1, -1, -1 } },
    { { TEXT_HEADTOAIRPORT, -1, -1, -1 } },
    { { TEXT_PLANELEAVING, -1, -1, -1 } },
    { { TEXT_CANNONBALLINTRO, -1, -1, -1 } },
    { { TEXT_CANNONBALLCHECKPOINT, -1, -1, -1 } },
    { { TEXT_LEV4B_INTRO1, -1, -1, -1 } },
    { { TEXT_LEV4B_INTRO2, -1, -1, -1 } },
    { { TEXT_JADECANEISINVAULT3, -1, -1, -1 } },
    { { TEXT_JADECANEACQUIRED, -1, -1, -1 } },
    { { TEXT_VAULTOPENED, -1, -1, -1 } },
    { { TEXT_LEV7AINTRO1, -1, -1, -1 } },
    { { TEXT_LEV7AINTRO2, -1, -1, -1 } },
    { { TEXT_LEV7AINTRO3, -1, -1, -1 } },
    { { TEXT_WEGOTEXPLOSIVES, -1, -1, -1 } },
    { { TEXT_USECARTOPUSH, -1, -1, -1 } },
    { { TEXT_ITEMPICKUPINTRO, -1, -1, -1 } },
    { { TEXT_ITEMRECOVERED, -1, -1, -1 } },
    { { TEXT_ITEMDROPPEDOFF, -1, -1, -1 } },
    { { TEXT_ITEMDESTROYED, -1, -1, -1 } },
    { { TEXT_ITEMLASTPIECE, -1, -1, -1 } },
    { { TEXT_ITEMONEMORETOGET, -1, -1, -1 } },
    { { TEXT_GETPLATEINTRO1, -1, -1, -1 } },
    { { TEXT_GETPLATEINTRO2, -1, -1, -1 } },
    { { TEXT_ORIGINALPLATESCOLLECTED, -1, -1, -1 } },
    { { TEXT_RUNNINGOUTOFTIME, -1, -1, -1 } },
    { { TEXT_KEYCARDACQUIRED, -1, -1, -1 } },
    { { TEXT_GETKEYCARDS, -1, -1, -1 } },
    { { TEXT_SHUTTLEINTRO1, -1, -1, -1 } },
    { { TEXT_SHUTTLEINTRO2, -1, -1, -1 } },
    { { TEXT_OPERATEELEVATOR, -1, -1, -1 } },
    { { TEXT_NEEDKEYCARDSELEVATOR, -1, -1, -1 } },
    { { TEXT_GOTBOX, -1, -1, -1 } },
    { { TEXT_BLOODPACKDAMAGED, -1, -1, -1 } },
    { { TEXT_DUMPTRUCKDAMAGED, -1, -1, -1 } },
    { { TEXT_PAPERSACQUIRED, -1, -1, -1 } },
    { { TEXT_GOTYOUNOW, -1, -1, -1 } },
    { { TEXT_WORLDISMINE, -1, -1, -1 } },
    { { TEXT_GOINGTOGETYOU, -1, -1, -1 } },
    { { TEXT_YAKUZAISTHELAW, -1, -1, -1 } },
    { { TEXT_CANNOTSTOPYAKUZA, -1, -1, -1 } },
    { { TEXT_WILLNOTRUINMYPLANS, -1, -1, -1 } },
    { { TEXT_EVILLAUGH, -1, -1, -1 } },
    { { TEXT_LAUGH1, -1, -1, -1 } },
    { { TEXT_LAUGH2, -1, -1, -1 } },
    { { TEXT_IMFALLINGAHHHH, -1, -1, -1 } },
    { { TEXT_CRANEFALLING, -1, -1, -1 } },
    { { TEXT_BUSDEAD, -1, -1, -1 } },
    { { TEXT_SPLASH, -1, -1, -1 } },
    { { TEXT_SECRETITEMINTRO2, -1, -1, -1 } }
};

// one row for each TEXT_ constant. YAKUZA_init puts in the text of the chosen language; the other numbers are the
// width of the box, the place, the size, the justification and shadow (0x42 is CENTRE with a shadow) and the sound
onscreen_text_struct base_english_onscreen_text[110] = {
    { "", 475, 320, 72, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 1 },
    { "", 475, 320, 72, 32, 0x42, 1 },
    { "", 475, 320, 72, 32, 0x42, 97 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 320, 104, 32, 0x42, 71 },
    { "", 475, 320, 104, 32, 0x42, 3 },
    { "", 475, 88, 192, 14, 0, 3 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 15, 0x42, 90 },
    { "", 475, 320, 104, 32, 0x42, 96 },
    { "", 475, 88, 192, 14, 0, 92 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 5 },
    { "", 475, 320, 104, 32, 0x42, 83 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 88, 192, 14, 0, 83 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 15 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 17 },
    { "", 475, 320, 104, 32, 0x42, 16 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 104 },
    { "", 350, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 30, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 120 },
    { "", 475, 320, 104, 32, 0x42, 119 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 15, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 85 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 14, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 19, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 30, 0x42, 124 },
    { "", 475, 320, 104, 30, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 4 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 26, 0x42, 80 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 121 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 88 },
    { "", 475, 320, 104, 32, 0x42, 89 },
    { "", 475, 320, 104, 32, 0x42, 88 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 42 },
    { "", 475, 88, 192, 14, 0, 43 },
    { "", 475, 88, 192, 14, 0, 46 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 28, 0x42, 1 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 68 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 21 },
    { "", 475, 320, 104, 16, 0x42, 58 },
    { "", 475, 320, 104, 16, 0x42, 57 },
    { "", 475, 320, 104, 16, 0x42, 59 },
    { "", 475, 320, 104, 16, 0x42, 60 },
    { "", 475, 320, 104, 16, 0x42, 61 },
    { "", 475, 320, 104, 16, 0x42, 62 },
    { "", 475, 320, 104, 16, 0x42, 63 },
    { "", 475, 320, 104, 16, 0x42, 64 },
    { "", 475, 320, 104, 16, 0x42, 65 },
    { "", 475, 320, 104, 16, 0x42, 66 },
    { "", 475, 320, 104, 16, 0x42, 54 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 320, 104, 16, 0x42, 123 },
    { "", 475, 88, 192, 14, 0, 0 }
};

onscreen_text_struct base_french_onscreen_text[110] = {
    { "", 475, 320, 72, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 1 },
    { "", 475, 320, 72, 32, 0x42, 1 },
    { "", 475, 320, 72, 32, 0x42, 97 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 320, 104, 32, 0x42, 71 },
    { "", 475, 320, 104, 32, 0x42, 3 },
    { "", 475, 88, 192, 14, 0, 3 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 15, 0x42, 90 },
    { "", 475, 320, 104, 32, 0x42, 96 },
    { "", 475, 88, 192, 14, 0, 92 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 5 },
    { "", 475, 320, 104, 32, 0x42, 83 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 88, 192, 14, 0, 83 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 380, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 15 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 17 },
    { "", 475, 320, 104, 32, 0x42, 16 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 104 },
    { "", 320, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 30, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 120 },
    { "", 475, 320, 104, 32, 0x42, 119 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 15, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 85 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 14, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 19, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 380, 320, 104, 32, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 330, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 30, 0x42, 124 },
    { "", 475, 320, 104, 30, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 4 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 26, 0x42, 80 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 121 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 88 },
    { "", 475, 320, 104, 32, 0x42, 89 },
    { "", 475, 320, 104, 32, 0x42, 88 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 42 },
    { "", 475, 88, 192, 14, 0, 43 },
    { "", 475, 88, 192, 14, 0, 46 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 28, 0x42, 1 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 68 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 21 },
    { "", 475, 320, 104, 16, 0x42, 58 },
    { "", 475, 320, 104, 16, 0x42, 57 },
    { "", 475, 320, 104, 16, 0x42, 59 },
    { "", 475, 320, 104, 16, 0x42, 60 },
    { "", 475, 320, 104, 16, 0x42, 61 },
    { "", 475, 320, 104, 16, 0x42, 62 },
    { "", 475, 320, 104, 16, 0x42, 63 },
    { "", 475, 320, 104, 16, 0x42, 64 },
    { "", 475, 320, 104, 16, 0x42, 65 },
    { "", 475, 320, 104, 16, 0x42, 66 },
    { "", 475, 320, 104, 16, 0x42, 54 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 320, 104, 16, 0x42, 123 },
    { "", 475, 88, 192, 14, 0, 0 }
};

onscreen_text_struct base_german_onscreen_text[110] = {
    { "", 475, 320, 72, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 1 },
    { "", 475, 320, 72, 32, 0x42, 1 },
    { "", 475, 320, 72, 32, 0x42, 97 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 320, 104, 32, 0x42, 71 },
    { "", 475, 320, 104, 32, 0x42, 3 },
    { "", 475, 88, 192, 14, 0, 3 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 72, 40, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 15, 0x42, 90 },
    { "", 475, 320, 104, 32, 0x42, 96 },
    { "", 475, 88, 192, 14, 0, 92 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 5 },
    { "", 475, 320, 104, 32, 0x42, 83 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 88, 192, 14, 0, 83 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 400, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 15 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 400, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 24, 0x42, 17 },
    { "", 475, 320, 104, 32, 0x42, 16 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 104 },
    { "", 330, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 30, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 120 },
    { "", 475, 320, 104, 32, 0x42, 119 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 15, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 85 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 14, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 19, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 380, 320, 104, 32, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 2 },
    { "", 330, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 30, 0x42, 124 },
    { "", 475, 320, 104, 30, 0x42, 6 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 4 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 26, 0x42, 80 },
    { "", 475, 320, 104, 24, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 121 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 88 },
    { "", 475, 320, 104, 32, 0x42, 89 },
    { "", 475, 320, 104, 32, 0x42, 88 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 42 },
    { "", 475, 88, 192, 14, 0, 43 },
    { "", 475, 88, 192, 14, 0, 46 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 28, 0x42, 1 },
    { "", 475, 88, 192, 14, 0, 5 },
    { "", 475, 320, 104, 32, 0x42, 6 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 88, 192, 14, 0, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 0 },
    { "", 475, 320, 104, 20, 0x42, 6 },
    { "", 475, 320, 104, 32, 0x42, 68 },
    { "", 475, 320, 104, 32, 0x42, 0 },
    { "", 475, 320, 104, 32, 0x42, 21 },
    { "", 475, 320, 104, 16, 0x42, 58 },
    { "", 475, 320, 104, 16, 0x42, 57 },
    { "", 475, 320, 104, 16, 0x42, 59 },
    { "", 475, 320, 104, 16, 0x42, 60 },
    { "", 475, 320, 104, 16, 0x42, 61 },
    { "", 475, 320, 104, 16, 0x42, 62 },
    { "", 475, 320, 104, 16, 0x42, 63 },
    { "", 475, 320, 104, 16, 0x42, 64 },
    { "", 475, 320, 104, 16, 0x42, 65 },
    { "", 475, 320, 104, 16, 0x42, 66 },
    { "", 475, 320, 104, 16, 0x42, 54 },
    { "", 475, 320, 104, 16, 0x42, 0 },
    { "", 475, 320, 104, 16, 0x42, 123 },
    { "", 475, 88, 192, 14, 0, 0 }
};

/*
================
YAKUZA_addmessage

Shows the texts of a message for the given number of frames; a negative message is none. The number of its
sound goes to globals[8]. just_shad is the justification, plus 0x40 for a text with a shadow.
================
*/
void YAKUZA_addmessage(int message, int time)
{
    onscreen_text_struct *txt;
    int lp;
    int t;

    if (message < 0) {
        return;
    }
    for (lp = 0; lp < 4; lp++) {
        t = onscreen_message[message].text[lp];
        if (t >= 0) {
            txt = &onscreen_text[t];
            globals[8] = txt->snd;

            OVERLAYS_addmessage(txt->text, txt->box_width, txt->size, txt->x, txt->y, txt->just_shad > 6, time,
                    0x8020C0C0, txt->just_shad & 0x3F);
        }
    }
}

/*
================
YAKUZA_clearmessage

Takes the texts of a message off the screen.
================
*/
void YAKUZA_clearmessage(int message)
{
    onscreen_text_struct *txt;
    int lp;
    int t;

    for (lp = 0; lp < 4; lp++) {
        t = onscreen_message[message].text[lp];
        if (t >= 0) {
            txt = &onscreen_text[t];
            OVERLAYS_clearmessage(txt->text);
        }
    }
}

float slowdowncounter = 0.1f;
float damage_min = 1.0f;

damage_table_struct damage_table[] = {
    { 0.0f, 0 },
    { 1.0f, 8 },
    { 2.0f, 10 },
    { 3.0f, 12 },
    { 4.0f, 14 },
    { 5.0f, 16 },
    { 6.0f, 18 },
    { 7.0f, 20 }
};

/*
================
YAKUZA_procyaks

Does a frame's work for all yakuza and their wrecks: damage, the way they move at the moment (movetype),
physics, and their end.
================
*/
void YAKUZA_procyaks(void)
{
    YAKUZA_yakuza_struct *yak;
    YAKUZA_wreckedyakuza_struct *yakwreck;
    int lp;
    int ang;
    int damage;
    int t;
    int destroy_yak;
    int create_wreck;
    int normal_physics;
    float dx;
    float dy;
    float dz;
    float dist;
    float sn;
    float cs;
    float vehicledist;

    // the wrecks: they lie about for a while, or until a rocket hits them
    yakwreck = yakuzawrecked;
    for (lp = 0; lp < 4; lp++) {
        if (yakwreck->health > 0) {
            if (yakwreck->veh->hit_by_rocket > 0) {
                yakwreck->health = 0;
                EFFECTS_coll_debris(25, yakwreck->veh->pos.x - 6.0f, yakwreck->veh->pos.y,
                        yakwreck->veh->pos.z - 6.0f);
                EFFECTS_coll_debris(25, yakwreck->veh->pos.x + 6.0f, yakwreck->veh->pos.y,
                        yakwreck->veh->pos.z - 6.0f);
                EFFECTS_coll_debris(25, yakwreck->veh->pos.x - 6.0f, yakwreck->veh->pos.y,
                        yakwreck->veh->pos.z + 6.0f);
                EFFECTS_coll_debris(25, yakwreck->veh->pos.x + 6.0f, yakwreck->veh->pos.y,
                        yakwreck->veh->pos.z + 6.0f);
            } else {
                yakwreck->health--;
            }
            if (yakwreck->health <= 0) {
                if (vehicle[yakwreck->num].box_nums[0]) {
                    VEH_destroy_box_link(yakwreck->num);
                    VEH_remove_from_sort(yakwreck->num);
                }
            } else {
                EFFECTS_car_damage(yakwreck->num);
                dx = yakwreck->veh->pos.x - vehicle[0].pos.x;
                dz = yakwreck->veh->pos.z - vehicle[0].pos.z;
                dist = dx * dx + dz * dz;
                if (vehicle[yakwreck->num].box_nums[0] == 0) {
                    yakwreck->veh->sortpos = VEH_add_to_sort(yakwreck->num, dist);
                }
                VEH_update_sort_pos(yakwreck->veh->sortpos, dist);
                yakwreck->veh->handbrake = 0.25f;
                yakwreck->veh->grade_of_physics = 3;

                if (yakwreck->veh->flashing > 0) {
                    yakwreck->veh->flashing--;
                }

                CAR_Calculate_Car_Forces_And_Position_Wheels(yakwreck->veh);
                VEH_update_box_links(yakwreck->num, 12);
            }
        }
        yakwreck++;
    }

    yak = yakuza;
    for (lp = 0; lp < 32; lp++) {
        if (yak->activated) {
            // a car with a damage meter above it (see OVERLAYS_Draw2DTargetsOverVehicles) gets six lives or less, by
            // its damage
            switch (yak->draw2dgfx) {
            case 2:
            case 5:
            case 7:
                if (yak->total_damage > 0.0f) {
                    dx = 1.0f - yak->total_damage / yak->maxdamage;
                } else {
                    dx = 1.0f;
                }
                yak->veh->lives = (int) (dx * 6.0f);
                break;
            }
            CAR_Set_Car_Euler_Rotation_From_Matrix(yak->veh);
            ang = (int) yak->veh->rot.y & 0xFFFF;
            sn = SIN16(0x10000 - ang);
            cs = COS16(0x10000 - ang);
            dx = yak->veh->linear_velocity.x;
            dz = yak->veh->linear_velocity.z;
            // BUG: the first product needs dx, as in YAKUZA_movesimple
            yak->forwardspd = -(-(dz * sn) + dz * cs);

            // the damage: collisions are added up over four frames, and a rocket counts at once
            if (yak->frames_before_next_damage_allowed) {
                yak->frames_before_next_damage_allowed--;
                if (yak->frames_before_next_damage_allowed < 0) {
                    yak->frames_before_next_damage_allowed = 0;
                }
            }

            damage = 0;
            if (yak->veh->have_we_collided) {
                yak->damage_frames_hit++;
                yak->damage_accumulated += yak->veh->collision_damage;
                if (yak->damage_frames_hit > 3) {
                    damage = (int) yak->damage_accumulated;
                    yak->damage_frames_hit = 0;
                    yak->damage_accumulated = 0.0f;
                }
            } else {
                if (yak->damage_accumulated > 0.0f) {
                    damage = (int) yak->damage_accumulated;
                }
                yak->damage_accumulated = 0.0f;
                yak->damage_frames_hit = 0;
            }

            if (yak->veh->hit_by_rocket > 0) {
                yak->veh->hit_by_rocket--;
                if (yak->veh->hit_by_rocket == 0) {
                    damage = 6;
                    yak->frames_before_next_damage_allowed = 0;
                    yak->damage_frames_hit = 0;
                    yak->damage_accumulated = 0.0f;
                }
            }

            if (damage && yak->frames_before_next_damage_allowed == 0) {
                if (damage > 7) {
                    damage = 7;
                }
                if (damage < 0) {
                    damage = 0;
                }
                yak->total_damage += damage_table[damage].damage_amount;
                if (yak->veh->have_we_collided == 1) {
                    yak->frames_before_next_damage_allowed = damage_table[damage].frames_before_next_damage_allowed;
                }
            }

            create_wreck = 0;
            destroy_yak = 0;
            dx = yak->veh->pos.x - vehicle[0].pos.x;
            dz = yak->veh->pos.z - vehicle[0].pos.z;
            dist = dx * dx + dz * dz;
            vehicledist = dist;
            yak->vehdist = vehicledist;
            if (yak->type == Y_DUMP_TRUCK) {
                yak->veh->terrain_risk = 0;
            } else if (vehicledist < terrainriskdistance) {
                yak->veh->terrain_risk = 60;
            }

            // near the player it moves, further away it is taken out of the lists
            if (dist < yak->processdistance) {
                if (vehicle[yak->num].box_nums[0] == 0) {
                    yak->veh->sortpos = VEH_add_to_sort(yak->num, dist);
                }
                VEH_update_sort_pos(yak->veh->sortpos, dist);
                if (yak->veh->flashing) {
                    yak->activated = 0x40;
                    yak->movetype = 1;
                    if (yak->timebonus) {
                        game_clock += yak->timebonus * 60;
                        yak->timebonus = 0;
                    }
                }
                if (yak->maxspeed > 0.0f) {
                    switch (yak->movetype) {
                    // follows its path; when the player rams it, it may start to chase
                    case 0:
                    default:
                        YAKUZA_moveyak(yak);
                        if (yak->activated & 0x8) {
                            if (yak->veh->have_we_collided == 1) {
                                yak->followplayeraftertimer = 180;
                                yak->slowdowncounter = 180;
                                yak->movetype = 2;
                            }
                        }
                        break;
                    // doesn't drive any more
                    case 1:
                        yak->foundnodetime = 0;
                        break;
                    // drives to destpntpos once it is within followradius of it
                    case 9:
                        if (yak->veh->have_we_collided == 1) {
                            yak->slowdowncounter = (int) (slowdowncounter * 60.0f);
                        }
                        dx = yak->veh->pos.x - yak->destpntpos.x;
                        dy = yak->veh->pos.y - yak->destpntpos.y;
                        dz = yak->veh->pos.z - yak->destpntpos.z;
                        dist = dx * dx + dy * dy + dz * dz;
                        if (dist < yak->followradius) {
                            YAKUZA_movesimple(yak);
                        }
                        yak->foundnodetime = 0;
                        break;
                    // drives towards destpntpos until it is further than followradius away, then stops
                    case 6:
                        YAKUZA_movesimple(yak);
                        yak->foundnodetime = 0;
                        if (yak->veh->have_we_collided == yakuza[0].num + 1) {
                            yak->slowdowncounter = (int) (slowdowncounter * 60.0f);
                        }
                        dx = yak->veh->pos.x - yak->destpntpos.x;
                        dy = yak->veh->pos.y - yak->destpntpos.y;
                        dz = yak->veh->pos.z - yak->destpntpos.z;
                        dist = dx * dx + dy * dy + dz * dz;
                        if (dist > yak->followradius) {
                            yak->movetype = 7;
                        }
                        break;
                    case 7:
                        yak->movetype = 8;
                        break;
                    case 8:
                        yak->foundnodetime = 0;
                        break;
                    // starts to chase the player
                    case 2:
                        globals[2] = 1.0f;

                        if (yak->maxdamage && yak->total_damage > yak->maxdamage) {
                            SNDMAN_ExplosionPos = yak->veh->pos;
                            Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
                            EFFECTS_coll_debris(1, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);
                            EFFECTS_coll_debris(25, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);

                            yak->veh->flashing = 8;
                            yak->movetype = 1;
                            yak->maxspeed = 0.0f;
                        } else {
                            yak->following = 0;
                            yak->findbestnode = 1;
                            yak->movetype = 3;
                        }
                        yak->activated &= ~0x4;
                        break;
                    // chases the player: straight at them when near, otherwise along the roads
                    case 3:
                        yak->maxspeed = 2.75f;
                        if (yak->followplayeraftertimer) {
                            yak->followplayeraftertimer--;
                        } else {
                            if (yak->veh->have_we_collided == 1) {
                                yak->avoidplayeraftertimer = 180;
                                yak->movetype = 4;
                            }

                            dx = vehicle[0].pos.x - yak->veh->pos.x;
                            dy = (vehicle[0].pos.y - yak->veh->pos.y) * 8.0f;
                            dz = vehicle[0].pos.z - yak->veh->pos.z;
                            dist = dx * dx + dy * dy + dz * dz;
                            if (dist < idealdist) {
                                yak->following = 1;
                            }
                            if (dist < followdist && yak->following < outerfollowtime) {
                                yak->findbestnode = 1;
                                yak->srcpntpos.x = yak->destpntpos.x;
                                yak->srcpntpos.y = yak->destpntpos.y;
                                yak->srcpntpos.z = yak->destpntpos.z;
                                yak->destpntpos.x = vehicle[0].pos.x;
                                yak->destpntpos.y = vehicle[0].pos.y;
                                yak->destpntpos.z = vehicle[0].pos.z;
                                if (dist > idealdist) {
                                    yak->following++;
                                }
                                yak->foundnodetime = 0;
                                YAKUZA_movesimple(yak);
                            } else {
                                if (yak->findbestnode) {
                                    YAKUZA_set_closest_node(yak);
                                    yak->foundnodetime = 0;
                                    yak->findbestnode = 0;
                                }
                                yak->target.x = vehicle[0].pos.x;
                                yak->target.y = vehicle[0].pos.y;
                                yak->target.z = vehicle[0].pos.z;
                                YAKUZA_movenode(yak);
                            }
                        }

                        break;
                    // starts to flee
                    case 13:
                        YAKUZA_set_closest_node(yak);
                        yak->foundnodetime = 0;
                        yak->movetype = 5;
                        break;
                    // the same after it has rammed the player: slower, and with another mark on the map
                    case 4:
                        globals[2] = 2.0f;
                        yak->activated |= 0x4;
                        yak->maxspeed = 1.25f;
                        YAKUZA_set_closest_node(yak);
                        yak->foundnodetime = 0;
                        yak->movetype = 5;
                        break;
                    // flees: always to the other side of the town, seen from the player
                    case 5:
                        if (yak->avoidplayeraftertimer) {
                            yak->avoidplayeraftertimer--;
                        } else if (yak->veh->have_we_collided == 1) {
                            yak->followplayeraftertimer = 180;
                            yak->slowdowncounter = 60;
                            yak->movetype = 2;
                        }
                        dx = localworldcenter.x - vehicle[0].pos.x;
                        dz = localworldcenter.z - vehicle[0].pos.z;
                        ang = NuAtan2D(dx, dz) + yak->num * 8096;
                        sn = SIN16(ang);
                        cs = COS16(ang);
                        yak->target.x = localworldcenter.x + localworldcenter.size * sn;
                        yak->target.y = localworldcenter.y;
                        yak->target.z = localworldcenter.z + localworldcenter.size * cs;
                        EDITOR_drawcircle(&yak->target, 20.0f, EDIT_RED);
                        YAKUZA_movenode(yak);
                        break;
                    // the same without chasing the player after a collision
                    case 12:
                        YAKUZA_set_closest_node(yak);
                        yak->foundnodetime = 0;
                        yak->movetype = 11;
                        break;
                    case 11:
                        dx = localworldcenter.x - vehicle[0].pos.x;
                        dz = localworldcenter.z - vehicle[0].pos.z;
                        ang = NuAtan2D(dx, dz) + yak->num * 8096;
                        sn = SIN16(ang);
                        cs = COS16(ang);
                        yak->target.x = localworldcenter.x + localworldcenter.size * sn;
                        yak->target.y = localworldcenter.y;
                        yak->target.z = localworldcenter.z + localworldcenter.size * cs;
                        EDITOR_drawcircle(&yak->target, 20.0f, EDIT_RED);
                        YAKUZA_movenode(yak);
                        break;
                    // chases the player as in 2 and 3, but never changes over to flight
                    case 14:
                        yak->following = 0;
                        yak->findbestnode = 1;
                        yak->movetype = 15;
                        yak->following = 0;
                        break;
                    case 15:
                        dx = vehicle[0].pos.x - yak->veh->pos.x;
                        dy = (vehicle[0].pos.y - yak->veh->pos.y) * 8.0f;
                        dz = vehicle[0].pos.z - yak->veh->pos.z;
                        dist = dx * dx + dy * dy + dz * dz;
                        if (dist < idealdist) {
                            yak->following = 1;
                        }
                        if (dist < followdist && yak->following < 120) {
                            yak->findbestnode = 1;
                            yak->foundnodetime = 0;
                            yak->srcpntpos.x = yak->destpntpos.x;
                            yak->srcpntpos.y = yak->destpntpos.y;
                            yak->srcpntpos.z = yak->destpntpos.z;
                            yak->destpntpos.x = vehicle[0].pos.x;
                            yak->destpntpos.y = vehicle[0].pos.y;
                            yak->destpntpos.z = vehicle[0].pos.z;
                            if (dist > idealdist) {
                                yak->following++;
                            }
                            yak->foundnodetime = 0;
                            YAKUZA_movesimple(yak);
                        } else {
                            if (yak->findbestnode) {
                                YAKUZA_set_closest_node(yak);
                                yak->foundnodetime = 0;
                                yak->findbestnode = 0;
                            }
                            yak->target.x = vehicle[0].pos.x;
                            yak->target.y = vehicle[0].pos.y;
                            yak->target.z = vehicle[0].pos.z;
                            YAKUZA_movenode(yak);
                        }
                        break;
                    // a helicopter
                    case 10:
                        yak->foundnodetime = 0;
                        YAKUZA_fly(yak);
                        break;
                    }

                    // it is stuck: it reverses, or appears at destpntpos when the player is far from both places
                    if ((yak->foundnodetime > 240 && yak->forwardspd < yak->maxspeed / 2.0f) || yak->introuble) {
                        yak->foundnodetime = 240;
                        dx = vehicle[0].pos.x - yak->veh->pos.x;
                        dy = vehicle[0].pos.y - yak->veh->pos.y;
                        dz = vehicle[0].pos.z - yak->veh->pos.z;
                        if (yak->reversenturn == 0 && NuFabs(yak->forwardspd) < 0.2f) {
                            yak->reversenturn = 60;
                            yak->reverseangle = 1 - yak->reverseangle;
                        }

                        if (dx * dx + dy * dy + dz * dz > 20000.0f) {
                            dx = vehicle[0].pos.x - yak->destpntpos.x;
                            dy = vehicle[0].pos.y - yak->destpntpos.y;
                            dz = vehicle[0].pos.z - yak->destpntpos.z;

                            if (dx * dx + dy * dy + dz * dz > 20000.0f) {
                                yak->introuble = 0;
                                yak->pos.x = yak->destpntpos.x;
                                yak->pos.y = yak->destpntpos.y;
                                yak->pos.z = yak->destpntpos.z;
                                yak->rot.x = 0.0f;
                                yak->rot.y =
                                        NuAtan2D(yak->srcpntpos.x - yak->destpntpos.x,
                                        yak->srcpntpos.z - yak->destpntpos.z);
                                yak->rot.z = 0.0f;
                                car_init_frig = 0;
                                if (vehicle[yak->num].box_nums[0]) {
                                    VEH_destroy_box_link(yak->num);
                                }
                                CAR_Init_A_Vehicle_Structure(yak->veh, yak->type, &yak->pos, &yak->rot, 0.0f);
                                VEH_update_box_links(yak->num, 12);
                                car_init_frig = 1;
                                yak->foundnodetime = 0;
                                yak->reversenturn = 0;
                            }
                        }
                    }
                } else {
                    yak->veh->handbrake = yak->handbrake;
                }

                if (yak->type == HELICOPTER) {
                    VEH_update_box_links(yak->num, 12);
                } else {
                    if (yak->reversenturn < 0) {
                        yak->reversenturn++;
                    }
                    if (yak->reversenturn > 0) {
                        yak->reversenturn--;
                        if (yak->reversenturn == 0) {
                            yak->reversenturn = -180;
                        }

                        yak->veh->car_thrust = -yak->veh->ctemplate->CONSTANT_CAR_THRUST / 2.0f;
                        if (yak->reverseangle) {
                            yak->veh->steering_amount = yak->veh->ctemplate->MAX_STEERING;
                        } else {
                            yak->veh->steering_amount = -yak->veh->ctemplate->MAX_STEERING;
                        }
                    }

                    if (yak->maxspeed > 0.0f) {
                        yak->foundnodetime++;
                    }

                    if (yak->veh->ctemplate == &car_template[BOX_CAR]) {
                        yak->veh->handbrake = 1.0f;
                        yak->veh->rolling = 100;
                        yak->veh->grade_of_physics = 2;
                        yak->veh->terrain_risk = 100;
                        normal_physics = 2;
                    } else {
                        normal_physics = yak->veh->grade_of_physics;
                        yak->veh->grade_of_physics++;
                        if (vehicledist > outerlowphysicsistance) {
                            yak->veh->grade_of_physics++;
                        }
                        if (vehicledist > outerlowphysicsistance2) {
                            yak->veh->grade_of_physics++;
                        }
                        if (yak->veh->grade_of_physics > 4) {
                            yak->veh->grade_of_physics = 4;
                        }
                        // so the distance makes no difference
                        yak->veh->grade_of_physics = 2;
                    }

                    CAR_Calculate_Car_Forces_And_Position_Wheels(yak->veh);

                    VEH_update_box_links(yak->num, 12);
                    yak->veh->grade_of_physics = normal_physics;
                }
                if (yak->veh->box_nums[0] == 0) {
                    lp = 1 / 0;    // stops the game: the car isn't in the lists of cars nearby
                }
            } else {
                destroy_yak = 1;
            }

            // the end: it flashes, then it disappears and may leave a wreck
            if (yak->veh->flashing) {
                yak->veh->flashing--;
                yak->activated &= ~0x2;
                if (yak->veh->flashing == 0) {
                    yak->activated = 0;
                    destroy_yak = 1;
                    create_wreck = 1;
                }
            } else if (yak->maxdamage) {
                if (!(yak->activated & 0x8)) {
                    if (yak->total_damage > yak->maxdamage) {
                        SNDMAN_ExplosionPos = yak->veh->pos;
                        Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
                        EFFECTS_coll_debris(1, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);
                        EFFECTS_coll_debris(25, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);

                        yak->veh->flashing = 8;
                        if (yak->timebonus) {
                            game_clock += yak->timebonus * 60;
                            yak->timebonus = 0;
                            YAKUZA_addmessage(yakuza_message[0], 120);
                        }
                    }
                }
            }

            if (destroy_yak) {
                if (vehicle[yak->num].box_nums[0]) {
                    VEH_destroy_box_link(yak->num);
                    VEH_remove_from_sort(yak->num);
                }
                if (create_wreck) {
                    // only some kinds of vehicle do
                    create_wreck = 0;
                    if (yak->veh->ctemplate == &car_template[YAKUZA] || yak->veh->ctemplate == &car_template[TIGER]
                            || yak->veh->ctemplate == &car_template[VAULT_SAFE]) {
                        create_wreck++;
                    } else {
                        t = CAR_template_list[Y_YAKUZA];
                        if (t != -1) {
                            if (yak->veh->ctemplate == &y_car_template[t]) {
                                create_wreck++;
                            }
                        }
                        t = CAR_template_list[Y_DUMP_TRUCK];
                        if (t != -1) {
                            if (yak->veh->ctemplate == &y_car_template[t]) {
                                create_wreck++;
                            }
                        }
                        t = CAR_template_list[Y_VAULT_SAFE];
                        if (t != -1) {
                            if (yak->veh->ctemplate == &y_car_template[t]) {
                                create_wreck++;
                            }
                        }
                    }
                    if (create_wreck) {
                        yakwreck = &yakuzawrecked[current_wreck];
                        yakwreck->num = current_wreck + 49;
                        yakwreck->veh = &vehicle[yakwreck->num];
                        if (yakwreck->health > 0) {
                            if (vehicle[yakwreck->num].box_nums[0]) {
                                VEH_destroy_box_link(yakwreck->num);
                                VEH_remove_from_sort(yakwreck->num);
                            }
                        }
                        yakwreck->pos.x = yak->veh->pos.x;
                        yakwreck->pos.y = yak->veh->pos.y;
                        yakwreck->pos.z = yak->veh->pos.z;
                        yakwreck->health = 3600;
                        memcpy(yakwreck->veh, yak->veh, sizeof(*yakwreck->veh));
                        yakwreck->veh->index = yakwreck->num;
                        yakwreck->veh->shunt_ability = 1.0f;
                        yakwreck->veh->shunt_ability_with_player = 1.0f;
                        yakwreck->veh->handbrake = 0.0f;
                        yakwreck->veh->steering_amount = 0.0f;
                        yakwreck->veh->lives = 0;

                        yakwreck->veh->flashing = 1200;

                        current_wreck++;
                        if (current_wreck >= 4) {
                            current_wreck = 0;
                        }
                    }
                }
            }
        }
        yak++;
    }
}

/*
================
yakuzarand

Returns a number from 0 to 1 out of the table of random numbers. The yakuza have their own place in that
table.
================
*/
float yakuzarand(void)
{
    float val;
    int ival;

    yak_rand_point++;
    yak_rand_point &= 0x7FF;
    ival = ssrand_tbl[yak_rand_point];

    val = ival / 255.0f;
    return val;
}

int ttimer = 40;

/*
================
YAKUZA_swapdir

Makes a yakuza turn round and follow its path the other way. When it is turning already, it stops doing so.
================
*/
void YAKUZA_swapdir(YAKUZA_yakuza_struct *yak)
{
    yak->splinedir = -yak->splinedir;
    yak->turnonspot = 1 - yak->turnonspot;
    yak->turninitialroty = (int) yak->veh->rot.y;
    yak->turnstop = 1;
    if (yakuzarand() < 0.5f) {
        yak->turndir = -1;
    } else {
        yak->turndir = -2;
    }
    yak->turntimer = ttimer;
}

/*
================
YAKUZA_init

Prepares the yakuza for a mission: nobody is active, the race begins, and the messages get the texts of the
chosen language.
================
*/
void YAKUZA_init(void)
{
    int lp;
    YAKUZA_yakuza_struct *yak;
    onscreen_text_struct *onscreen_ptr;

    current_wreck = 0;
    yak_rand_point = 0;

    first_frame = 1;
    dimnum[0].timer = 0;
    dimnum[1].timer = 0;

    dimsumhit_player = 0;
    dimsumhit_yakuza = 0;

    bestpos_minlappnt = 4;
    bestpos_maxlappnt = 10;
    bestpos_lap = 0;
    bestpos_pnt = 0;

    bestpos_range = 64;

    oldvehposx = vehicle[0].pos.x;
    oldvehposz = vehicle[0].pos.z;

    switch (language) {
    case 0:
    default:
        onscreen_ptr = base_english_onscreen_text;
        memcpy(onscreen_text, onscreen_ptr, sizeof(onscreen_text));
        break;
    case 1:
        onscreen_ptr = base_french_onscreen_text;
        memcpy(onscreen_text, onscreen_ptr, sizeof(onscreen_text));
        break;
    case 2:
        onscreen_ptr = base_german_onscreen_text;
        memcpy(onscreen_text, onscreen_ptr, sizeof(onscreen_text));
        break;
    }

    for (lp = 0; lp < sizeof(onscreen_text) / sizeof(onscreen_text[0]); lp++) {
        onscreen_text[lp].text = text_ptrs[TEXT_SCRIPT_TEXT_0 + lp].ptr;
    }

    for (lp = 0; lp < 4; lp++) {
        yakuzawrecked[lp].health = 0;
        // guess: lp is meant; all four get the same vehicle. YAKUZA_procyaks sets it again
        yakuzawrecked[lp].num = current_wreck + 49;
        yakuzawrecked[lp].veh = &vehicle[yakuzawrecked[lp].num];
    }

    for (lp = 0; lp < 32; lp++) {
        if (yakuza[lp].veh) {
            yakuza[lp].oldx = yakuza[lp].veh->pos.x;
            yakuza[lp].oldz = yakuza[lp].veh->pos.z;
        }
    }

    yakuza_header_size = 108;

    yak = yakuza;
    for (lp = 0; lp < 32; lp++) {
        memset(yak, 0, sizeof(*yak));
        yak->num = lp + 2;
        yak->veh = &vehicle[yak->num];
        yak++;
    }
}

int yakuzaswap = 0;
int friggetmaincarsrotation = 0;
int yakdrawspline = -1;
int message_check = -1;
int message_checking = -1;

/*
================
YAKUZA_main

Does a frame's work for the yakuza. Setting message_check, yakuzaswap or yakdrawspline makes it show a
message, turn everybody round or draw a path.
================
*/
void YAKUZA_main(void)
{
    int lp;

    if (message_check != -1) {
        YAKUZA_addmessage(message_check, 120);
        message_checking = message_check;
        message_check = -1;
    }

    if (codeenabled[0] == 0) {
        return;
    }

    if (friggetmaincarsrotation) {
        CAR_Set_Car_Euler_Rotation_From_Matrix(vehicle);
    }

    if (yakload == 0) {
        return;
    }
    if (yakuzaswap) {
        for (lp = 0; lp < 32; lp++) {
            if (yakuza[lp].activated) {
                YAKUZA_swapdir(&yakuza[lp]);
            }
        }
        yakuzaswap = 0;
    }

    if (yakdrawspline != -1) {
        YAKUZA_drawspline(yakdrawspline);
    }
    YAKUZA_procyaks();

    first_frame = 0;
}

/*
================
YAKUZA_rockethitdimsum

The player's rocket has hit a dim sum stand, 0 to 2: gives 3, 7 or 10 points and shows them for 120 frames.
================
*/
void YAKUZA_rockethitdimsum(int dimsum)
{
    int gfx;

    switch (dimsum) {
    case 0:
    default:
        dimsumhit_1 += 3;
        gfx = 1;
        break;
    case 1:
        dimsumhit_1 += 7;
        gfx = 2;
        break;
    case 2:
        dimsumhit_1 += 10;
        gfx = 3;
        break;
    }
    dimnum[0].gfx = gfx;
    dimnum[0].timer = 120;
}

/*
================
YAKUZA_collidedimsums

Gives the player and the first yakuza 3, 7 or 10 points for each dim sum stand that they have run over, and
shows them for 120 frames. Works only in missions with collide_dim_sums.
================
*/
void YAKUZA_collidedimsums(void)
{
    int gfx1;
    int gfx2;

    if (collide_dim_sums == 0) {
        return;
    }
    gfx1 = 0;
    gfx2 = 0;

    if (dimsumhit_yakuza) {
        switch (dimsumhit_yakuza) {
        case 2:
            dimsumhit_2 += 3;
            gfx2 = 1;
            break;
        case 4:
            dimsumhit_2 += 7;
            gfx2 = 2;
            break;
        case 6:
            dimsumhit_2 += 10;
            gfx2 = 3;
            break;
        }
    } else {
        // the object types of the stands for the yakuza: dimsumai1 to dimsumai3 in data.c
        if (COLL_OBJ_DetectCollisionWithObject((short) yakuza[0].num, 33)) {
            dimsumhit_2 += 3;
            gfx2 = 1;
        }
        if (COLL_OBJ_DetectCollisionWithObject((short) yakuza[0].num, 34)) {
            dimsumhit_2 += 7;
            gfx2 = 2;
        }
        if (COLL_OBJ_DetectCollisionWithObject((short) yakuza[0].num, 35)) {
            dimsumhit_2 += 10;
            gfx2 = 3;
        }
    }

    switch (dimsumhit_player) {
    case 2:
        dimsumhit_1 += 3;
        gfx1 = 1;
        break;
    case 4:
        dimsumhit_1 += 7;
        gfx1 = 2;
        break;
    case 6:
        dimsumhit_1 += 10;
        gfx1 = 3;
        break;
    }
    dimsumhit_player = 0;
    dimsumhit_yakuza = 0;
    if (gfx1) {
        dimnum[0].gfx = gfx1;
        dimnum[0].timer = 120;
    }
    if (gfx2) {
        dimnum[1].gfx = gfx2;
        dimnum[1].timer = 120;
    }
}

/*
================
YAKUZA_initpos

Does nothing in this game.
================
*/
void YAKUZA_initpos(void)
{
}

/*
================
YAKUZA_load

Loads the paths of the mission.
================
*/
void YAKUZA_load(void)
{
    char fname[64];

    if (codeenabled[0] == 0) {
        return;
    }

    NuStrCpy(fname, (char *) filenames[0]);

    yakload = 1;
    YAKUZA_load_splines(fname);

    yakuza_firsttime = 3;
}

/*
================
YAKUZA_release

Forgets the paths. The memory itself is freed elsewhere.
================
*/
void YAKUZA_release(void)
{
    if (YAKUZA_positionsplinepoint) {
        YAKUZA_positionsplinepoint = NULL;
    }
    if (yakspline_points) {
        yakspline_points = NULL;
    }
    if (yakspline) {
        yakspline = NULL;
    }
}
