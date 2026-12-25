// script.c -- the missions' scripts: compiles a text (.scr) into commands (.cmp), loads them and carries them
// out, and draws the people and objects that a script puts into the city

#include "common.h"

float frigvehiclelength = -15.5f;
NUVEC zvec = { 0.0f };
NUVEC frontofcar = { 0.0f, 0.0f, -15.75f };
float script_initial_speed[40] = {
    1.5f, 2.0f, 1.1f, 1.5f, 0.7f, 3.0f, 1.0f, 1.5f, 1.5f, 0.0f, 1.5f, 2.0f, 1.0f, 2.0f, 0.0f, 1.0f, 0.5f, 1.8f,
    2.0f, 1.0f, 2.0f, 3.0f, 1.5f, 0.0f, 1.5f, 1.0f, 2.0f, 0.8f, 1.5f, 1.5f, 1.0f, 1.0f, 1.5f, 2.0f, 1.5f, 2.0f,
    2.0f, 1.5f, 3.0f, 2.0f
};
float globals[32];
// the names of the mission's files: 0 the yakuza's paths, 1 the roads, 2 the pedestrians' paths, 3 the neon box, 4 the
// points for YAKUZA_getpossplinepoint, 5 the city, 6 its splines, 7 its ground, 8 the neon line, 9 the rocket, 10 the
// briefcase. 0 to 2 are without an ending
unsigned char filenames[11][32];
int codeenabled[2];    // what the mission has: 0 the yakuza, 1 the pedestrians
SCRIPT_specialworldobjectinit_struct SCRIPT_specialworldobjectinit;
SCRIPT_specialworldobject_struct SCRIPT_specialworldobject[16];
SCRIPT_SPECOBJ_STRUCT script_specobj[12];
SCRIPT_specialpedest_struct SCRIPT_specialpedest[8];
SCRIPT_specialpedestinit_struct SCRIPT_specialpedestinit;
int drawdirectionarrow;
int script_stop_player_control;
int script_stop_player_movement;
NUVEC SCRIPT_camerastartpos;
NUVEC SCRIPT_cameratargetpos;
NUVEC SCRIPT_cameraendpos;
SCRIPT_sortedyakuza_struct SCRIPT_sortedyakuza[17];
float arrayelements[16];
VARIPTR script_ptr;
VARIPTR *script_section[3];
VARIPTR *script_loop[8];
float script_vars[36];
int *script_data;
SCRIPT_outputfile_struct SCRIPT_outputfile;
script_names_struct script_defines[1024];
unsigned char *script_define_strings;
int script_define_string_ptr;
int script_num_defines;
int script_rand_point;
SCRIPT_yakupdate_struct SCRIPT_yakupdate;
SCRIPT_vehupdate_struct SCRIPT_vehupdate;
YAKUZA_yakuza_struct SCRIPT_yakuza_init;
SCRIPT_vehicle_struct SCRIPT_vehicle_init;
int script_wait;

/*
================
SCRIPT_get_line

Copies the next line of a script to ln, without the blanks at its start, and moves pos behind it. From //, #if
or #en(d) on, the rest of the line is left out. Returns the length of the copy.
================
*/
int SCRIPT_get_line(unsigned char *buffer, int *pos, unsigned char *ln)
{
    int length = 0;
    int comment = 0;

    while (buffer[*pos] == ' ') {
        (*pos)++;
    }
    while (buffer[*pos]) {
        if (buffer[*pos] == '#' && buffer[*pos + 1] == 'i' && buffer[*pos + 2] == 'f') {
            comment = 1;
        }
        if (buffer[*pos] == '#' && buffer[*pos + 1] == 'e' && buffer[*pos + 2] == 'n' && buffer[*pos + 3] == 'd') {
            comment = 1;
        }
        if (buffer[*pos] == '/' && buffer[*pos + 1] == '/') {
            comment = 1;
        }
        if (comment == 0) {
            *ln++ = buffer[(*pos)++];
            length++;
        } else {
            (*pos)++;
        }
    }
    (*pos)++;
    *ln = 0;
    return length;
}

/*
================
SCRIPT_get_string

Copies the next word, up to a blank or the end of the line, to cmd and moves pos to its end. A ^ in it stands
for a blank.
================
*/
void SCRIPT_get_string(unsigned char *buffer, int *pos, unsigned char *cmd)
{
    unsigned char chr;

    chr = buffer[*pos];

    while (chr != ' ' && chr) {
        if (chr == '^') {
            chr = ' ';
        }
        *cmd++ = chr;
        (*pos)++;
        chr = buffer[*pos];
    }
    *cmd++ = 0;
}

/*
================
SCRIPT_skip_spaces

Moves pos over blanks and tabs
================
*/
void SCRIPT_skip_spaces(unsigned char *buffer, int *pos)
{
    while (buffer[*pos] == ' ' || buffer[*pos] == '\t') {
        (*pos)++;
    }
}

/*
================
SCRIPT_get_number

Returns the number that the text begins with: an optional minus sign, digits, and digits behind a point. 0 if
it doesn't begin with one.
================
*/
float SCRIPT_get_number(unsigned char *buffer)
{
    int neg;
    int fp;
    float val;
    float num;
    unsigned char chr;
    int pos;

    pos = 0;

    chr = buffer[pos];
    if ((chr < '0' || chr > '9') && chr != '-' && chr != '.') {
        return 0.0f;
    }
    neg = 0;
    num = 0.0f;
    fp = 1;
    if (chr == '-') {
        pos++;
        chr = buffer[pos];
        neg = 1;
    }
    if (chr != '.') {
        while (chr >= '0' && chr <= '9') {
            num *= 10.0f;
            num += chr - '0';
            pos++;
            chr = buffer[pos];
        }
    }
    if (chr == '.') {
        pos++;
        chr = buffer[pos];
        while (chr >= '0' && chr <= '9') {
            num *= 10.0f;
            num += chr - '0';
            pos++;
            chr = buffer[pos];
            fp *= 10;
        }
    }
    val = num / fp;

    if (neg) {
        val = -val;
    }

    return val;
}

/*
================
SCRIPT_add_define

Adds a name with its value to the table of defines. The name is copied to script_define_strings. When the
table's 1024 places are full, a division by zero stops the game.
================
*/
void SCRIPT_add_define(unsigned char *string, float val)
{
    int lp;
    unsigned char chr;

    script_defines[script_num_defines].string = &script_define_strings[script_define_string_ptr];
    script_defines[script_num_defines].value = val;
    lp = 0;
    chr = *string;

    do {
        chr = *string++;
        script_define_strings[script_define_string_ptr++] = chr;
        lp++;
    } while (chr);
    script_num_defines++;
    if (script_num_defines >= 1024) {
        lp = 1 / 0;
    }
}

/*
================
SCRIPT_check_defines

Returns the place of a name in the table of defines, or -1
================
*/
int SCRIPT_check_defines(unsigned char *string)
{
    int lp;
    int cmd;

    cmd = -1;
    for (lp = 0; lp < script_num_defines; lp++) {
        if (!strcmp(string, script_defines[lp].string)) {
            cmd = lp;
            break;
        }
    }

    return cmd;
}

/*
================
SCRIPT_check_string

If string is a text in quotation marks, copies what is between them to str, adds five zeros and returns the
length with the first mark, else returns 0. A text of fewer than two letters doesn't count.
================
*/
int SCRIPT_check_string(unsigned char *string, unsigned char *str)
{
    int lp;
    int stringlen;
    int ln;

    stringlen = 0;
    ln = NuStrLen(string) - 1;
    if (ln >= 3) {
        if (*string == '"' && string[ln] == '"') {
            stringlen = ln;
            for (lp = 1; lp < ln; lp++) {
                *str++ = string[lp];
            }
            *str++ = 0;
            *str++ = 0;
            *str++ = 0;
            *str++ = 0;
            *str++ = 0;
        }
    }
    return stringlen;
}

/*
================
SCRIPT_compile

Compiles the script fname, with the defines of header\scrdefs.h in front, and writes the result to outfname.

A command becomes one word, its number with the count of its parameters in the top byte, and one float for
each parameter; a text in quotation marks takes as many as it needs. The commands 1 to 12 get one more word in
front, which the second pass fills with the place behind the command 13 that belongs to it.
================
*/
void SCRIPT_compile(char *fname, char *outfname)
{
    NUFILE file;
    unsigned int cmdnum;
    int stringlen;
    int cmd;
    int lp;
    int lp2;
    int length;
    int ln;
    int linepos;
    int pos;
    int file_size;
    int command;
    int pars;
    float par;
    float vars[128];
    float params[128];
    int current_var;
    unsigned char *script_text;
    unsigned char *bptr;
    unsigned char *line;
    unsigned char *param;
    unsigned char *number;
    unsigned char *stringname;
    float *cmdptr;
    int currentif;
    VARIPTR scr_ptr;
    float *script_ifcmdptr[36];

    script_data = NuMemAllocFn(0x8000, "code/script.c", 428);
    script_text = NuMemAllocFn(0x20000, "code/script.c", 429);
    script_define_strings = NuMemAllocFn(0x20000, "code/script.c", 430);
    stringname = NuMemAllocFn(1024, "code/script.c", 431);
    line = NuMemAllocFn(1024, "code/script.c", 432);
    param = NuMemAllocFn(1024, "code/script.c", 433);
    number = NuMemAllocFn(1024, "code/script.c", 434);
    script_define_string_ptr = 0;
    script_num_defines = 0;

    file = NuFileOpen("header\\scrdefs.h", NUFILE_READ);
    if (file) {
        file_size = NuFileRead(file, script_text, 0x20000);
        script_text[file_size] = '\n';
        file_size++;
        NuFileClose(file);

        file = NuFileOpen(fname, NUFILE_READ);
        if (file) {
            file_size += NuFileRead(file, &script_text[file_size], 0x20000);
            script_text[file_size] = '\n';
            file_size++;

            for (pos = 0; pos < file_size; pos++) {
                if (script_text[pos] == ';') {
                    script_text[pos] = 0;
                }
                if (script_text[pos] == '\n') {
                    script_text[pos] = 0;
                }
                if (script_text[pos] == ',') {
                    script_text[pos] = ' ';
                }
                if (script_text[pos] && script_text[pos] < ' ') {
                    script_text[pos] = ' ';
                }
                if (script_text[pos] >= 'A' && script_text[pos] <= 'Z') {
                    script_text[pos] += 'a' - 'A';
                }
            }
            script_ptr.voidptr = script_data;
            pos = 0;

            do {
                ln = SCRIPT_get_line(script_text, &pos, line);
                if (ln) {
                    linepos = 0;
                    SCRIPT_skip_spaces(line, &linepos);
                    SCRIPT_get_string(line, &linepos, param);
                    if (!strcmp(param, "#define")) {
                        SCRIPT_skip_spaces(line, &linepos);
                        SCRIPT_get_string(line, &linepos, param);
                        SCRIPT_skip_spaces(line, &linepos);
                        SCRIPT_get_string(line, &linepos, number);
                        par = SCRIPT_get_number(number);
                        SCRIPT_add_define(param, par);
                    } else {
                        cmd = SCRIPT_check_defines(param);
                        if (cmd >= 0) {
                            cmdnum = (unsigned int) script_defines[cmd].value;
                            current_var = 0;
                            stringlen = 0;

                            do {
                                SCRIPT_skip_spaces(line, &linepos);
                                if (linepos < ln) {
                                    SCRIPT_get_string(line, &linepos, param);
                                    stringlen = SCRIPT_check_string(param, stringname);
                                    if (stringlen > 0) {
                                        bptr = (unsigned char *) &vars[current_var];
                                        for (lp = 0; lp < (stringlen + 3) / 4; lp++) {
                                            *bptr++ = stringname[lp * 4];
                                            *bptr++ = stringname[lp * 4 + 1];
                                            *bptr++ = stringname[lp * 4 + 2];
                                            *bptr++ = stringname[lp * 4 + 3];
                                        }
                                        current_var += (stringlen + 3) / 4;
                                    } else {
                                        cmd = SCRIPT_check_defines(param);
                                        if (cmd >= 0) {
                                            par = script_defines[cmd].value;
                                        } else {
                                            par = SCRIPT_get_number(param);
                                        }
                                        vars[current_var] = par;
                                        current_var++;
                                    }
                                }
                            } while (linepos < ln && current_var < 8);
                            switch (cmdnum) {
                            default:
                                cmdnum += current_var << 24;
                                *script_ptr.s32++ = cmdnum;
                                break;
                            case 1:
                            case 2:
                            case 3:
                            case 4:
                            case 5:
                            case 6:
                            case 7:
                            case 8:
                            case 9:
                            case 10:
                            case 11:
                            case 12:
                                cmdnum += (current_var + 1) << 24;
                                *script_ptr.s32++ = cmdnum;
                                *script_ptr.s32++ = 0;
                                break;
                            }
                            bptr = (unsigned char *) vars;
                            for (lp = 0; lp < current_var; lp++) {
                                *script_ptr.s8++ = *bptr++;
                                *script_ptr.s8++ = *bptr++;
                                *script_ptr.s8++ = *bptr++;
                                *script_ptr.s8++ = *bptr++;
                            }
                        }
                    }
                }
            } while (file_size - 1 > pos);

            length = (int) script_ptr.voidptr - (int) script_data;

            scr_ptr.voidptr = script_data;
            currentif = 0;

            do {
                command = *scr_ptr.s32++;
                cmdptr = scr_ptr.voidptr;
                pars = command >> 24;
                command &= 0xFFFFFF;
                for (lp2 = 0; lp2 < pars; lp2++) {
                    params[lp2] = *scr_ptr.f32++;
                }
                pos = (int) scr_ptr.voidptr - (int) script_data;
                switch (command) {
                default:
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                    script_ifcmdptr[currentif] = cmdptr;
                    currentif++;
                    break;
                case 13:
                    currentif--;
                    *script_ifcmdptr[currentif] = pos / 4;
                    break;
                }
            } while (pos < length);

            NuFileClose(file);

            file = NuFileOpen(outfname, NUFILE_WRITE);
            SCRIPT_outputfile.version = 653;
            SCRIPT_outputfile.filesize = length;
            NuFileWrite(file, &SCRIPT_outputfile, sizeof(SCRIPT_outputfile));
            NuFileWrite(file, script_data, length);
            NuFileClose(file);
        }
    }

    NuMemFreeFn(number, "code/script.c", 620);
    NuMemFreeFn(param, "code/script.c", 621);
    NuMemFreeFn(line, "code/script.c", 622);
    NuMemFreeFn(stringname, "code/script.c", 623);
    NuMemFreeFn(script_define_strings, "code/script.c", 624);
    NuMemFreeFn(script_text, "code/script.c", 625);
    NuMemFreeFn(script_data, "code/script.c", 626);
}

/*
================
SCRIPT_loadscript

Loads the compiled script fname.cmp into script_data. When there is none, or its version isn't 653, fname.scr
is compiled first. If that fails, a division by zero stops the game.
================
*/
void SCRIPT_loadscript(char *fname)
{
    NUFILE file;
    int tmp;
    int length;
    char cmpname[256];
    char scriptname[256];

    NuStrCpy(cmpname, fname);
    NuStrCat(cmpname, ".cmp");
    NuStrCpy(scriptname, fname);
    NuStrCat(scriptname, ".scr");

    file = NuFileOpen(cmpname, NUFILE_READ);
    if (file) {
        NuFileRead(file, &SCRIPT_outputfile, sizeof(SCRIPT_outputfile));
        if (SCRIPT_outputfile.version == 653) {
            length = SCRIPT_outputfile.filesize;
            script_data = (int *) ALLOC_mem(length);
            NuFileRead(file, script_data, length);
            NuFileClose(file);
        } else {
            NuFileClose(file);

            SCRIPT_compile(scriptname, cmpname);
            file = NuFileOpen(cmpname, NUFILE_READ);
            if (file) {
                NuFileRead(file, &SCRIPT_outputfile, sizeof(SCRIPT_outputfile));
                length = SCRIPT_outputfile.filesize;
                script_data = (int *) ALLOC_mem(length);
                NuFileRead(file, script_data, length);
                NuFileClose(file);
            } else {
                tmp = 1 / 0;
            }
        }
    } else {
        SCRIPT_compile(scriptname, cmpname);
        file = NuFileOpen(cmpname, NUFILE_READ);
        if (file) {
            NuFileRead(file, &SCRIPT_outputfile, sizeof(SCRIPT_outputfile));
            length = SCRIPT_outputfile.filesize;
            script_data = (int *) ALLOC_mem(length);
            NuFileRead(file, script_data, length);
            NuFileClose(file);
        } else {
            tmp = 1 / 0;
        }
    }
}

unsigned short worldroty = 0;

int worldrotspd = 320;

/*
================
scriptrand

Returns a random number from 0 to 1, out of a table. The scripts have their own place in it, so that a replay
gets the same numbers.
================
*/
float scriptrand(void)
{
    float val;
    int ival;

    script_rand_point++;
    script_rand_point &= 0x7FF;
    ival = ssrand_tbl[script_rand_point];

    val = ival / 255.0f;
    return val;
}

/*
================
SCRIPT_restart

Starts a section of the script from its beginning, with all variables at 0. globals[1] tells the script
whether the mission is the easy one (0), or the hard one or the bonus (1).
================
*/
void SCRIPT_restart(int section)
{
    int lp;

    script_ptr.voidptr = script_section[section];

    for (lp = 0; lp < 36; lp++) {
        script_vars[lp] = 0.0f;
    }
    for (lp = 0; lp < 32; lp++) {
        globals[lp] = 0.0f;
    }

    globals[0] = 0.0f;
    switch (current_level % 3) {
    case 0:
        globals[1] = 0.0f;
        break;
    case 1:
        globals[1] = 1.0f;
        break;
    case 2:
        globals[1] = 1.0f;
        break;
    }
    globals[2] = 0.0f;
    script_stop_player_control = 0;
    script_stop_player_movement = 0;
    script_rand_point = 0;
    worldroty = 0;
}

/*
================
SCRIPT_init

Does nothing
================
*/
void SCRIPT_init(void)
{
}

/*
================
SCRIPT_release

Does nothing
================
*/
void SCRIPT_release(void)
{
}

/*
================
SCRIPT_load

Loads the mission's script and clears what the last one has left: file names, people and objects
================
*/
void SCRIPT_load(void)
{
    int lp;

    for (lp = 0; lp < 11; lp++) {
        NuStrCpy((char *) filenames[lp], "");
    }

    SCRIPT_loadscript(script_filename);

    script_ptr.voidptr = script_data;
    for (lp = 0; lp < 3; lp++) {
        script_section[lp] = script_ptr.voidptr;
    }
    for (lp = 0; lp < 2; lp++) {
        codeenabled[lp] = 0;
    }

    for (lp = 0; lp < 16; lp++) {
        SCRIPT_specialworldobject[lp].id = -1;
    }
    for (lp = 0; lp < 8; lp++) {
        SCRIPT_specialpedest[lp].id = 0;
    }

    drawdirectionarrow = 1;
}

/*
================
SCRIPT_drawpedestrians

Moves the people of the script along their lines, unless the game is paused, and draws those near the player
================
*/
void SCRIPT_drawpedestrians(void)
{
    NUMTX mtx;
    SCRIPT_pedest_gfx_struct *gfxptr;
    float dx;
    float dy;
    float dz;
    float dist;
    int lp;
    short layerlist[] = { 0 };
    SCRIPT_specialpedest_struct *ped;

    ped = SCRIPT_specialpedest;

    for (lp = 0; lp < 8; lp++) {
        if (ped->id) {
            if (paused == 0) {
                ped->animframe += ped->animrate;
                if (ped->animframe >= pedest_animlist[ped->anim].numframes) {
                    ped->animframe -= pedest_animlist[ped->anim].numframes;
                }
                ped->splinepos += ped->splinespd;
                if (ped->splinepos > 1.0f) {
                    ped->splinepos = 1.0f;
                }
            }
            gfxptr = &ped->gfxobj;

            gfxptr->pos.x = ped->srcpos.x + (ped->destpos.x - ped->srcpos.x) * ped->splinepos;
            gfxptr->pos.y = ped->srcpos.y + (ped->destpos.y - ped->srcpos.y) * ped->splinepos;
            gfxptr->pos.z = ped->srcpos.z + (ped->destpos.z - ped->srcpos.z) * ped->splinepos;
            dx = vehicle[0].pos.x - gfxptr->pos.x;
            dy = vehicle[0].pos.y - gfxptr->pos.y;
            dz = vehicle[0].pos.z - gfxptr->pos.z;
            dist = dx * dx + dy * dy + dz * dz;
            if (dist < ped->drawdist) {
                memset(&mtx, 0, sizeof(mtx));
                if (ped->noshadow) {
                    ped->floor = gfxptr->pos.y;
                } else {
                    gfxptr->pos.y += 8.0f;
                    ped->floor = NewShadow(&gfxptr->pos, 0.0f, 0.0f, 0);
                }

                mtx._00 = -pedscale * COS16(gfxptr->rot.y);
                mtx._02 = pedscale * SIN16(gfxptr->rot.y);
                mtx._11 = pedscale;
                mtx._20 = -mtx._02;
                mtx._22 = mtx._00;
                mtx._30 = gfxptr->pos.x;
                mtx._31 = ped->floor + ped->yoffset;
                mtx._32 = gfxptr->pos.z;
                mtx._33 = 1.0f;
                if (ped->gfxobj.initanim || !((SS_clock + lp) & 1)) {
                    NuHGobjEvalAnim2(gfxptr->nu_object, pedest_animlist[ped->anim].animptr, ped->animframe, 0, NULL,
                            gfxptr->mtxarray);
                    ped->gfxobj.initanim = 0;
                }
                NuHGobjRndrMtx(gfxptr->nu_object, &mtx, 1, layerlist, gfxptr->mtxarray);
            }
        }
        ped++;
    }
}

float specialworldobjectheightadjustment = -4.0f;

/*
================
SCRIPT_drawspecialobjects

Draws the objects of the script that are near the player. One that was hit plays its animation and then shows
the destroyed object. Some of the types turn round, and some are passed on for an arrow over them, which only
the briefcase (58) and the jade cane (62) get.
================
*/
void SCRIPT_drawspecialobjects(void)
{
    NUHSPECIAL *specptr;
    NUVEC pos;
    float dx;
    float dy;
    float dz;
    float dist;
    float numframes;
    float scale;
    int lp;
    int p;
    int numpieces;
    int obj;

    if (paused == 0) {
        worldroty += worldrotspd;
    }

    for (lp = 0; lp < 16; lp++) {
        if (SCRIPT_specialworldobject[lp].id >= 0) {
            dx = vehicle[0].pos.x - SCRIPT_specialworldobject[lp].mtx._30;
            dy = vehicle[0].pos.y - SCRIPT_specialworldobject[lp].mtx._31;
            dz = vehicle[0].pos.z - SCRIPT_specialworldobject[lp].mtx._32;
            dist = dx * dx + dy * dy + dz * dz;
            if (SCRIPT_specialworldobject[lp].framespd > 0.0f) {
                if (SCRIPT_specialworldobject[lp].frame < 128.0f) {
                    SCRIPT_specialworldobject[lp].frame += SCRIPT_specialworldobject[lp].framespd;
                }
            }

            if (dist < SCRIPT_specialworldobject[lp].drawdist) {
                obj = SCRIPT_specialworldobject[lp].id;
                specptr = control_object[obj].special_obj;
                if (SCRIPT_specialworldobject[lp].hit) {
                    numframes = control_object[obj].animations_frames[0][1];
                    if (SCRIPT_specialworldobject[lp].frame < numframes) {
                        numpieces = control_object[obj].end_animating_object;
                        for (p = 1; p <= numpieces; p++) {
                            DRAW_SpecialObjectWithAnimation(&specptr[p], &SCRIPT_specialworldobject[lp].mtx,
                                    SCRIPT_specialworldobject[lp].frame);
                        }
                    } else {
                        p = control_object[obj].destroyed_object[0];
                        DRAW_SpecialObject(&specptr[p], &SCRIPT_specialworldobject[lp].mtx);
                    }
                    continue;
                }

                DRAW_SpecialObject(specptr, &SCRIPT_specialworldobject[lp].mtx);
                scale = 1.0f;
                switch (SCRIPT_specialworldobject[lp].id) {
                case 59:
                case 63:
                case 64:
                case 65:
                case 66:
                case 67:
                case 68:
                case 69:
                case 70:
                case 71:
                    SCRIPT_specialworldobject[lp].mtx._00 = -scale * COS16(worldroty);
                    SCRIPT_specialworldobject[lp].mtx._02 = scale * SIN16(worldroty);
                    SCRIPT_specialworldobject[lp].mtx._11 = scale;
                    SCRIPT_specialworldobject[lp].mtx._20 = -SCRIPT_specialworldobject[lp].mtx._02;
                    SCRIPT_specialworldobject[lp].mtx._22 = SCRIPT_specialworldobject[lp].mtx._00;
                    break;
                }

                switch (SCRIPT_specialworldobject[lp].id) {
                case 58:
                case 60:
                case 61:
                case 62:
                case 63:
                case 64:
                case 65:
                case 66:
                case 67:
                case 68:
                case 69:
                case 70:
                case 71:
                case 72:
                    pos.x = SCRIPT_specialworldobject[lp].mtx._30;
                    pos.y = SCRIPT_specialworldobject[lp].mtx._31 - specialworldobjectheightadjustment;
                    pos.z = SCRIPT_specialworldobject[lp].mtx._32;
                    OVERLAYS_Draw2DTargetsOverCollidableObjects(&pos, SCRIPT_specialworldobject[lp].id);
                    break;
                }
            }
        }
    }
}

/*
================
SCRIPT_updateyak

Copies those values of SCRIPT_yakuza_init to a yakuza that the flags in SCRIPT_yakupdate name
================
*/
void SCRIPT_updateyak(YAKUZA_yakuza_struct *yak)
{
    if (SCRIPT_yakupdate.pos) {
        yak->pos.x = SCRIPT_yakuza_init.pos.x;
        yak->pos.y = SCRIPT_yakuza_init.pos.y;
        yak->pos.z = SCRIPT_yakuza_init.pos.z;
    }
    if (SCRIPT_yakupdate.rot) {
        yak->rot.x = SCRIPT_yakuza_init.rot.x;
        yak->rot.y = SCRIPT_yakuza_init.rot.y;
        yak->rot.z = SCRIPT_yakuza_init.rot.z;
    }
    if (SCRIPT_yakupdate.health) {
        yak->health = SCRIPT_yakuza_init.health;
    }
    if (SCRIPT_yakupdate.initspeed) {
        yak->initspeed = SCRIPT_yakuza_init.initspeed;
    }
    if (SCRIPT_yakupdate.minspeed) {
        yak->minspeed = SCRIPT_yakuza_init.minspeed;
    }
    if (SCRIPT_yakupdate.maxspeed) {
        yak->maxspeed = SCRIPT_yakuza_init.maxspeed;
    }
    if (SCRIPT_yakupdate.srcpnt) {
        yak->srcpnt = SCRIPT_yakuza_init.srcpnt;
        yak->oldsplinepos = SCRIPT_yakuza_init.srcpnt;
    }
    if (SCRIPT_yakupdate.destpnt) {
        yak->destpnt = SCRIPT_yakuza_init.destpnt;
    }
    if (SCRIPT_yakupdate.spline) {
        yak->spline = SCRIPT_yakuza_init.spline;
    }
    if (SCRIPT_yakupdate.path) {
        yak->path = SCRIPT_yakuza_init.path;
    }
    if (SCRIPT_yakupdate.handbrake) {
        yak->handbrake = SCRIPT_yakuza_init.handbrake;
    }
    if (SCRIPT_yakupdate.activated) {
        yak->activated = SCRIPT_yakuza_init.activated;
    }
    if (SCRIPT_yakupdate.physics) {
        yak->physics = SCRIPT_yakuza_init.physics;
    }
    if (SCRIPT_yakupdate.splinedir) {
        yak->splinedir = SCRIPT_yakuza_init.splinedir;
    }
    if (SCRIPT_yakupdate.slowdowncounter) {
        yak->slowdowncounter = SCRIPT_yakuza_init.slowdowncounter;
    }
    if (SCRIPT_yakupdate.processdistance) {
        yak->processdistance = SCRIPT_yakuza_init.processdistance;
    }
    if (SCRIPT_yakupdate.timebonus) {
        yak->timebonus = SCRIPT_yakuza_init.timebonus;
    }
    if (SCRIPT_yakupdate.collisionsallowed) {
        yak->collisionsallowed = SCRIPT_yakuza_init.collisionsallowed;
    }
    if (SCRIPT_yakupdate.drawonmap) {
        yak->drawonmap = SCRIPT_yakuza_init.drawonmap;
    }
    if (SCRIPT_yakupdate.draw2dgfx) {
        yak->draw2dgfx = SCRIPT_yakuza_init.draw2dgfx;
    }
    if (SCRIPT_yakupdate.maxdamage) {
        yak->maxdamage = SCRIPT_yakuza_init.maxdamage;
        yak->veh->damaged = 0;
        yak->total_damage = 0.0f;
    }
}

float explosion_force = 3.0f;

int helisteps = 2;

int helioffset = 0;

float helidist = 562500.0f;

float frigdist3 = 20.0f;

/*
================
SCRIPT_calcbarrelpos

Works out where the last remaining barrel on a vehicle is in the world. The two positions 5 units to its left
and right are worked out as well, but nothing uses them.
================
*/
void SCRIPT_calcbarrelpos(VEHICLE_TYPE *ptr_to_vehicle)
{
    int i;
    NUMTX barrel_mtx;
    NUMTX barrel2_mtx;
    NUMTX barrel_orig_mtx;
    NUVEC temp_pos;
    NUVEC temp_pos2;
    NUVEC barrel_orig_pos;

    i = ptr_to_vehicle->number_of_barrels_remaining - 1;
    if (i >= 0 && i < 3) {
        barrel_mtx = barrel2_mtx = barrel_orig_mtx = numtx_identity;
        temp_pos = ptr_to_vehicle->ctemplate->barrel_pos[i];
        temp_pos2 = ptr_to_vehicle->ctemplate->barrel_pos[i];
        barrel_orig_pos = ptr_to_vehicle->ctemplate->barrel_pos[i];
        temp_pos.x -= 5.0f;
        temp_pos2.x += 5.0f;
        NuMtxPreTranslate(&barrel_mtx, &temp_pos);
        NuMtxPreTranslate(&barrel2_mtx, &temp_pos2);
        NuMtxPreTranslate(&barrel_orig_mtx, &barrel_orig_pos);
        NuMtxMul(&barrel_mtx, &barrel_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxMul(&barrel2_mtx, &barrel2_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxMul(&barrel_orig_mtx, &barrel_orig_mtx, &ptr_to_vehicle->car_position_matrix);
        NuMtxTranslate(&barrel_mtx, &ptr_to_vehicle->pos);
        NuMtxTranslate(&barrel2_mtx, &ptr_to_vehicle->pos);
        NuMtxTranslate(&barrel_orig_mtx, &ptr_to_vehicle->pos);
        ptr_to_vehicle->actual_barrel_pos.x = barrel_orig_mtx._30;
        ptr_to_vehicle->actual_barrel_pos.y = barrel_orig_mtx._31;
        ptr_to_vehicle->actual_barrel_pos.z = barrel_orig_mtx._32;
    }
}

/*
================
SCRIPT_main

Carries out the mission's script until a command makes it wait for the next frame, unless the game is paused.
In the first 150 frames it also shows the countdown to the start: message 8 (TEXT_READY in yakuza.c) three
times, and then 9 (TEXT_GO).

A command is its number and the float parameters behind it. Most commands take the number of a script variable
(script_vars), of a yakuza or of an object as a parameter, copy a value of the game into a variable or the
other way round, or fill the structures SCRIPT_..._init, which another command then hands to a yakuza (33, 35,
65), a vehicle (52), a person (154) or an object (140). For the values of movetype see YAKUZA_procyaks.
================
*/
void SCRIPT_main(void)
{
    NUMTX mtx;
    NUVEC pos;
    NUVEC rot;
    YAKUZA_yakuza_struct *yak;
    YAKUZA_wreckedyakuza_struct *yakwreck;
    VEHICLE_TYPE *veh;
    int command;
    int lp;
    int pars;
    int id;
    int t;
    int t1;
    int t2;
    int best;
    int swp;
    float dx;
    float dy;
    float dz;
    float p1;
    float p2;
    float dist;
    float bestdist;
    float sn;
    float cs;
    float *params;

    no_player_control = script_stop_player_control;
    no_player_movement = script_stop_player_movement;

    if (paused) {
        return;
    }
    if (camera_clock < 150) {
        if (camera_clock == 1) {
            YAKUZA_addmessage(8, 35);
        }
        if (camera_clock == 51) {
            YAKUZA_addmessage(8, 35);
        }
        if (camera_clock == 101) {
            YAKUZA_addmessage(8, 35);
        }
        if (camera_clock == 149) {
            YAKUZA_addmessage(9, 75);
        }
    }

    while (script_wait == 0) {
        command = *script_ptr.s32++;
        pars = command >> 24;
        command &= 0xFFFFFF;
        params = script_ptr.voidptr;
        script_ptr.f32 += pars;
        switch (command) {
        default:
            // the end of an if (13) needs no work, and some numbers have no command any more
            break;

        // The beginnings of an if. When the condition isn't true, the script goes on behind the end of the if.
        // 7 to 12 compare two variables, 1 to 6 a variable with a number.
        case 7:
            if (script_vars[(int) params[1]] != script_vars[(int) params[2]]) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 8:
            if (script_vars[(int) params[1]] == script_vars[(int) params[2]]) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 9:
            if (!(script_vars[(int) params[1]] < script_vars[(int) params[2]])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 10:
            if (!(script_vars[(int) params[1]] > script_vars[(int) params[2]])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 11:
            if (!(script_vars[(int) params[1]] <= script_vars[(int) params[2]])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 12:
            if (!(script_vars[(int) params[1]] >= script_vars[(int) params[2]])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 1:
            if (script_vars[(int) params[1]] != params[2]) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 2:
            if (script_vars[(int) params[1]] == params[2]) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 3:
            if (!(script_vars[(int) params[1]] < params[2])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 4:
            if (!(script_vars[(int) params[1]] > params[2])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 5:
            if (!(script_vars[(int) params[1]] <= params[2])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 6:
            if (!(script_vars[(int) params[1]] >= params[2])) {
                script_ptr.s32 = &script_data[(int) params[0]];
            }
            break;
        case 16:
            script_wait = params[0];
            break;
        case 59:
            script_section[(int) params[0]] = script_ptr.voidptr;
            script_wait = 1;
            break;
        case 14:
            script_loop[(int) params[0]] = script_ptr.voidptr;
            break;
        case 15:
            script_ptr.voidptr = script_loop[(int) params[0]];
            break;
        case 56:
            NuStrCpy((char *) filenames[(int) params[0]], (char *) &params[1]);
            break;
        case 43:
            script_vars[(int) params[0]] = yakuza[(int) params[1]].srcpnt;
            break;
        case 91:
            game_clock += (int) (params[0] * 60.0f);
            break;
        case 44:
            script_vars[(int) params[0]] = game_clock;
            break;
        case 48:
            script_vars[(int) params[0]] = globals[(int) params[1]];
            break;
        case 47:
            globals[(int) params[0]] = params[1];
            break;
        case 118:
            globals[(int) params[0]] = script_vars[(int) params[1]];
            break;
        case 67:
            script_vars[(int) params[0]] = script_vars[(int) params[1]];
            break;
        case 46:
            script_vars[(int) params[0]] = params[1];
            break;
        case 37:
            game_status = GAMESTATUS_TIMEOUT;
            if (game_exit_counter == 0) {
                game_exit_counter = 120;
            }
            break;
        case 38:
            game_status = GAMESTATUS_SUCCESS;
            if (game_exit_counter == 0) {
                game_exit_counter = 120;
            }
            break;
        case 54:
            camera_1.pos.x = params[0];
            camera_1.pos.y = params[1];
            camera_1.pos.z = params[2];
            break;
        case 55:
            camera_1.rot.x = params[0];
            camera_1.rot.y = params[1];
            camera_1.rot.z = params[2];
            break;
        case 57:
            yakspline[(int) params[0]].flags |= (int) params[1];
            break;
        case 58:
            yakspline[(int) params[0]].flags &= ~(int) params[1];
            break;
        case 39:
            camera_starting_position.x = params[0];
            camera_starting_position.y = params[1];
            camera_starting_position.z = params[2];
            break;
        case 40:
            camera_starting_rotation.x = params[0];
            camera_starting_rotation.y = params[1];
            camera_starting_rotation.z = params[2];
            break;
        case 24:
            SCRIPT_yakupdate.type = 1;
            SCRIPT_yakuza_init.type = params[0];
            break;
        case 20:
            SCRIPT_yakupdate.health = 1;
            SCRIPT_yakuza_init.health = (int) params[0];
            break;
        case 21:
            SCRIPT_yakupdate.initspeed = 1;
            SCRIPT_yakuza_init.initspeed = params[0];
            break;
        case 22:
            SCRIPT_yakupdate.minspeed = 1;
            SCRIPT_yakuza_init.minspeed = params[0];
            break;
        case 23:
            SCRIPT_yakupdate.maxspeed = 1;
            SCRIPT_yakuza_init.maxspeed = params[0];
            break;
        case 27:
            SCRIPT_yakupdate.srcpnt = 1;
            SCRIPT_yakuza_init.srcpnt = params[0];
            break;
        case 28:
            SCRIPT_yakupdate.destpnt = 1;
            SCRIPT_yakuza_init.destpnt = params[0];
            break;
        case 26:
            SCRIPT_yakupdate.spline = 1;
            SCRIPT_yakuza_init.spline = params[0];
            break;
        case 25:
            SCRIPT_yakupdate.path = 1;
            SCRIPT_yakuza_init.path = params[0];
            break;
        case 29:
            SCRIPT_yakupdate.activated = 1;
            SCRIPT_yakuza_init.activated = params[0];
            break;
        case 77:
            SCRIPT_yakupdate.handbrake = 1;
            SCRIPT_yakuza_init.handbrake = params[0];
            break;
        case 30:
            SCRIPT_yakupdate.physics = 1;
            SCRIPT_yakuza_init.physics = params[0];
            break;
        case 31:
            SCRIPT_yakupdate.splinedir = 1;
            SCRIPT_yakuza_init.splinedir = params[0];
            break;
        case 32:
            SCRIPT_yakupdate.processdistance = 1;
            SCRIPT_yakuza_init.processdistance = params[0];
            break;
        case 71:
            SCRIPT_yakupdate.maxdamage = 1;
            SCRIPT_yakuza_init.maxdamage = params[0];
            break;
        case 72:
            SCRIPT_yakupdate.timebonus = 1;
            SCRIPT_yakuza_init.timebonus = params[0];
            break;
        case 66:
            SCRIPT_yakupdate.slowdowncounter = 1;
            SCRIPT_yakuza_init.slowdowncounter = params[0];
            break;
        case 18:
            SCRIPT_yakupdate.pos = 1;
            SCRIPT_yakuza_init.pos.x = params[0];
            SCRIPT_yakuza_init.pos.y = params[1];
            SCRIPT_yakuza_init.pos.z = params[2];
            break;
        case 174:
            SCRIPT_yakupdate.pos = 1;
            SCRIPT_yakuza_init.pos.x = script_vars[(int) params[0]];
            SCRIPT_yakuza_init.pos.y = script_vars[(int) params[1]];
            SCRIPT_yakuza_init.pos.z = script_vars[(int) params[2]];
            break;
        case 19:
            SCRIPT_yakupdate.rot = 1;
            SCRIPT_yakuza_init.rot.x = params[0];
            SCRIPT_yakuza_init.rot.y = params[1];
            SCRIPT_yakuza_init.rot.z = params[2];
            break;
        case 194:
            SCRIPT_yakupdate.rot = 1;
            SCRIPT_yakuza_init.rot.x = 0.0f;
            SCRIPT_yakuza_init.rot.y = script_vars[(int) params[0]];
            SCRIPT_yakuza_init.rot.z = 0.0f;
            break;
        case 64:
            t = script_vars[(int) params[1]];
            script_vars[(int) params[0]] = yakuza[t].srcpnt + yakuza[t].splinepos + yakuza[t].splinespd * params[2];
            break;
        case 61:
            t = params[1];
            script_vars[(int) params[0]] = yakuza[(int) params[1]].srcpnt + yakuza[t].splinepos + yakuza[t].splinespd
                    * params[2];
            break;
        case 63:
            script_vars[(int) params[0]] += 1.0f;
            break;
        case 119:
            script_vars[(int) params[0]] -= 1.0f;
            break;
        case 62:
            t = script_vars[(int) params[1]];
            script_vars[(int) params[0]] = yakuza[t].activated & (int) params[2];
            break;
        case 68:
            yakuza[(int) params[0]].veh->shunt_ability = params[1];
            break;
        case 209:
            yakuza[(int) params[0]].veh->shunt_ability_with_player = params[1];
            break;
        case 69:
            yakuza[(int) params[0]].veh->extra_grip_multiplier = params[1];
            break;
        case 70:
            yakuza[(int) params[0]].veh->car_collision_rotation_multiplier = params[1];
            break;
        case 113:
            yakuza[(int) params[0]].veh->car_collision_rotation_multiplier_xz = params[1];
            break;
        case 73:
            overlay_gfx = params[0];
            break;
        case 74:
            script_vars[(int) params[0]] = YAKUZA_checkpathblocked(&yakuza[(int) params[1]]);
            break;
        case 80:
            script_vars[(int) params[0]] = yakuza[(int) params[1]].collisionsremaining;
            break;
        case 82:
            SCRIPT_yakupdate.drawonmap = 1;
            SCRIPT_yakuza_init.drawonmap = params[0];
            break;
        case 120:
            SCRIPT_yakupdate.draw2dgfx = 1;
            SCRIPT_yakuza_init.draw2dgfx = params[0];
            break;
        case 81:
            if (yakuza[(int) params[0]].collisionsremaining) {
                yakuza[(int) params[0]].collisionsremaining--;
            }
            break;
        case 79:
            SCRIPT_yakupdate.collisionsallowed = 1;
            SCRIPT_yakuza_init.collisionsremaining = params[0];
            SCRIPT_yakuza_init.collisionsallowed = params[0];
            break;
        case 84:
            t = params[0];
            script_specobj[t].x = params[1];
            script_specobj[t].y = params[2];
            script_specobj[t].z = params[3];
            break;
        case 86:
            t = params[0];
            script_specobj[t].yrot = params[1];
            break;
        case 85:
            t = params[0];
            script_specobj[t].scale = params[1];
            break;
        case 99:
            script_vars[(int) params[0]] = yakuza[(int) params[1]].lap;
            break;
        case 98:
            script_vars[(int) params[0]] = bestpos_lap;
            break;
        case 95:
            YAKUZA_calcstartlinepos((int) params[0], (int) params[1]);
            break;
        case 94:
            // BUG: YAKUZA_getpossplinepoint has added the laps already
            script_vars[(int) params[0]] = YAKUZA_getpossplinepoint((int) params[1]) + bestpos_lap
                    * YAKUZA_positionspline[(int) params[1]].numpoints;
            break;
        case 76:
            script_vars[(int) params[0]] = YAKUZA_getclosestsplinepoint((int) params[1]);
            break;
        case 100:
            script_vars[(int) params[0]] = YAKUZA_positionsplinepoint[bestpos_pnt].linepos / 128;
            break;
        case 101:
            collide_dim_sums = params[0];
            break;
        case 103:
            yakuza_message[(int) params[0]] = params[1];
            break;
        case 106:
            YAKUZA_addmessage((int) params[0], (int) (params[1] * 60.0f));
            break;
        case 107:
            YAKUZA_clearmessage((int) params[0]);
            break;
        case 110:
            yakuza[(int) params[0]].followradius = params[1];
            break;
        case 111:
            yakuza[(int) params[0]].movetype = 6;
            break;
        case 116:
            yakuza[(int) params[0]].movetype = 9;
            break;
        case 197:
            yakuza[(int) params[0]].movetype = 0;
            break;
        case 177:
            yakuza[(int) params[0]].movetype = 10;
            break;
        case 117:
            total_yakuza_vehicles = params[0];
            break;
        case 60:
            codeenabled[(int) params[0]] = params[1];
            break;
        case 133:
            memset(&SCRIPT_specialworldobjectinit, 0, sizeof(SCRIPT_specialworldobjectinit));
            break;
        case 178:
            CAR_cars_to_load[(int) params[0]] = params[1];
            break;
        case 237:
            script_stop_player_control = params[0];
            break;
        case 238:
            script_stop_player_movement = params[0];
            break;
        case 244:
            arrow_group = params[0];
            break;
        case 245:
            dimsumhit_1 = params[0];
            break;
        case 112:
            yakuza[(int) params[0]].veh->have_we_collided = 0;
            yakuza[(int) params[0]].movetype = 1;
            yakuza[(int) params[0]].veh->flashing = (int) (params[1] * 60.0f + 0.5f);
            break;
        case 230:
            yak = &yakuza[(int) params[1]];
            script_vars[(int) params[0]] = yak->veh->number_of_barrels_remaining;
            break;
        case 232:
            yak = &yakuza[(int) params[1]];
            SCRIPT_calcbarrelpos(yak->veh);
            dx = vehicle[0].pos.x - yak->veh->actual_barrel_pos.x;
            dy = vehicle[0].pos.y - yak->veh->actual_barrel_pos.y;
            dz = vehicle[0].pos.z - yak->veh->actual_barrel_pos.z;
            script_vars[(int) params[0]] = dx * dx + dy * dy + dz * dz;
            break;
        case 231:
            yak = &yakuza[(int) params[0]];
            script_vars[(int) params[1]] = yak->veh->actual_barrel_pos.x;
            script_vars[(int) params[2]] = yak->veh->actual_barrel_pos.y;
            script_vars[(int) params[3]] = yak->veh->actual_barrel_pos.z;
            break;
        case 233:
            yak = &yakuza[(int) params[1]];
            if (yak->veh->number_of_barrels_remaining) {
                SNDMAN_ExplosionPos = vehicle[0].pos;
                Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
                yak->veh->number_of_barrels_remaining--;
            }
            break;
        case 226:
            script_vars[(int) params[0]] = pad0->paddata & (int) params[1];
            break;
        case 224:
            Reset_anim(params[0], (int) params[1]);
            break;
        case 225:
            Start_anim(params[0], params[1]);
            break;
        case 239:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].CONSTANT_CAR_THRUST = params[1];
            }
            break;
        case 240:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].COM_FOR_FORCES.y = params[2];
            }
            break;
        case 235:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].HORIZ_ROT_RESPONSIVENESS = params[1];
            }
            break;
        case 236:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].LINEAR_RESPONSIVENESS = params[1];
            }
            break;
        case 223:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].MAX_STEERING = params[1];
            }
            break;
        case 221:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].SPEED_FOR_THRUST_CUTOUT = params[1];
            }
            break;
        case 222:
            t = CAR_template_list[(int) params[0]];
            if (t >= 0) {
                y_car_template[t].FRONT_WHEEL_FRICTION_WEIGHTING = params[1];
            }
            break;
        case 130:
            yak = &yakuza[(int) params[1]];
            if (yak->veh->flashing == 0) {
                script_vars[(int) params[0]] = yak->activated & (int) params[2];
            } else {
                script_vars[(int) params[0]] = 0.0f;
            }
            break;
        case 217:
            script_vars[(int) params[0]] = yakuza[(int) params[1]].veh->have_we_collided;
            break;
        case 216:
            drawdirectionarrow = 0;
            break;
        case 211:
            arrayelements[(int) params[0]] = params[1];
            break;
        case 213:
            script_vars[(int) params[0]] = arrayelements[(int) params[1]];
            break;
        case 214:
            script_vars[(int) params[0]] = arrayelements[(int) script_vars[(int) params[1]]];
            break;
        case 212:
            // shuffles the first t elements. guess: t2 = t - 1 is meant; element t behind them gets into it, too
            t = params[0];
            for (lp = 0; lp < t * 32; lp++) {
                for (t1 = 0, t2 = t; t1 < t - 1; t1++, t2--) {
                    if (SSRandFloat() <= 0.33f) {
                        p1 = arrayelements[t1];
                        p2 = arrayelements[t2];
                        arrayelements[t2] = p1;
                        arrayelements[t1] = p2;
                    } else if (SSRandFloat() <= 0.66f) {
                        p1 = arrayelements[t1];
                        p2 = arrayelements[t1 + 1];
                        arrayelements[t1 + 1] = p1;
                        arrayelements[t1] = p2;
                    }
                }
            }
            break;
        case 205:
            script_vars[(int) params[0]] = NuFabs(script_vars[(int) params[0]]);
            break;
        case 204:
            yak = &yakuza[(int) params[0]];
            script_vars[(int) params[1]] = 1.0f - yak->total_damage / yak->maxdamage;
            break;
        case 200:
            t = script_vars[(int) params[0]];
            t1 = params[1];
            script_vars[(int) params[0]] = t % t1;
            break;
        case 199:
            dy = params[1];
            pos.x = script_vars[(int) params[0]];
            pos.y = script_vars[(int) params[1]];
            pos.z = script_vars[(int) params[2]];
            pos.y = NewShadow(&pos, 0.0f, 0.0f, 0);

            helioffset++;
            if (helioffset > helisteps) {
                helioffset = 0;
                dx = camera_1.pos.x - pos.x;
                dy = camera_1.pos.y - pos.y;
                dz = camera_1.pos.z - pos.z;
                dist = dx * dx + dy * dy + dz * dz;
                if (dist < helidist) {
                    EFFECTS_coll_debris(19, pos.x, pos.y, pos.z);
                }
            }
            break;
        case 195:
            yak = &yakuza[(int) params[0]];
            yak->veh->owner_type = params[1];
            break;
        case 196:
            yak = &yakuza[(int) params[0]];
            yak->veh->collision_bits = params[1];
            break;
        case 229:
            script_vars[(int) params[0]] = vehicle[(int) params[1]].wall_damage;
            vehicle[(int) params[1]].wall_damage = 0;
            break;
        case 193:
            dx = params[3] - params[1];
            dz = params[4] - params[2];
            script_vars[(int) params[0]] = NuAtan2D(dx, dz);
            break;
        case 202:
            dx = script_vars[(int) params[3]] - script_vars[(int) params[1]];
            dz = script_vars[(int) params[4]] - script_vars[(int) params[2]];
            script_vars[(int) params[0]] = NuAtan2D(dx, dz);
            break;
        case 191:
            t = params[0];
            script_specobj[t].x = script_vars[(int) params[1]];
            script_specobj[t].y = script_vars[(int) params[2]];
            script_specobj[t].z = script_vars[(int) params[3]];
            break;
        case 190:
            dx = SCRIPT_camerastartpos.x + (SCRIPT_cameraendpos.x - SCRIPT_camerastartpos.x)
                    * script_vars[(int) params[0]];
            dy = SCRIPT_camerastartpos.y + (SCRIPT_cameraendpos.y - SCRIPT_camerastartpos.y)
                    * script_vars[(int) params[0]];
            dz = SCRIPT_camerastartpos.z + (SCRIPT_cameraendpos.z - SCRIPT_camerastartpos.z)
                    * script_vars[(int) params[0]];
            script_vars[(int) params[1]] = dx;
            script_vars[(int) params[2]] = dy;
            script_vars[(int) params[3]] = dz;
            break;
        case 187:
            localworldcenter.x = params[0];
            localworldcenter.y = params[1];
            localworldcenter.z = params[2];
            localworldcenter.size = params[3];
            break;
        case 206:
            sn = SIN16(script_vars[(int) params[3]]);
            cs = COS16((int) script_vars[(int) params[3]]);
            script_vars[(int) params[4]] = params[0] + sn * params[2];
            script_vars[(int) params[5]] = params[1] + cs * params[2];
            break;
        case 198:
            dx = vehicle[0].pos.x - params[0];
            dy = vehicle[0].pos.y - params[1];
            dz = vehicle[0].pos.z - params[2];
            dist = dx * dx + dy * dy + dz * dz;
            if (dist < params[3]) {
                p1 = NuFsqrt(dist);
                if (p1 == 0.0f) {
                    p1 = 0.01f;
                }
                dx /= p1;
                dy /= p1;
                dz /= p1;
                vehicle[0].linear_velocity.x = dx * explosion_force;
                vehicle[0].linear_velocity.y = dy * explosion_force;
                vehicle[0].linear_velocity.z = dz * explosion_force;
            }
            SNDMAN_ExplosionPos.x = params[0];
            SNDMAN_ExplosionPos.y = params[1];
            SNDMAN_ExplosionPos.z = params[2];
            Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
            EFFECTS_coll_debris(1, params[0], params[1], params[2]);
            EFFECTS_coll_debris(25, params[0], params[1], params[2]);
            break;
        case 210:
            EFFECTS_coll_debris((int) params[0], script_vars[(int) params[1]], script_vars[(int) params[2]],
                    script_vars[(int) params[3]]);
            break;
        case 207:
            dx = vehicle[0].pos.x - script_vars[(int) params[0]];
            dy = vehicle[0].pos.y - script_vars[(int) params[1]];
            dz = vehicle[0].pos.z - script_vars[(int) params[2]];
            dist = dx * dx + dy * dy + dz * dz;
            if (dist < params[3]) {
                p1 = NuFsqrt(dist);
                if (p1 == 0.0f) {
                    p1 = 0.01f;
                }
                dx /= p1;
                dy /= p1;
                dz /= p1;
                vehicle[0].linear_velocity.x = dx * explosion_force;
                vehicle[0].linear_velocity.y = dy * explosion_force;
                vehicle[0].linear_velocity.z = dz * explosion_force;
            }
            SNDMAN_ExplosionPos.x = script_vars[(int) params[0]];
            SNDMAN_ExplosionPos.y = script_vars[(int) params[1]];
            SNDMAN_ExplosionPos.z = script_vars[(int) params[2]];
            Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
            EFFECTS_coll_debris(1, script_vars[(int) params[0]], script_vars[(int) params[1]],
                    script_vars[(int) params[2]]);
            break;
        case 185:
            yak = &yakuza[(int) params[0]];
            EFFECTS_coll_debris(1, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);
            EFFECTS_coll_debris(25, yak->veh->pos.x, yak->veh->pos.y, yak->veh->pos.z);
            SNDMAN_ExplosionPos.x = yak->veh->pos.x;
            SNDMAN_ExplosionPos.y = yak->veh->pos.y;
            SNDMAN_ExplosionPos.z = yak->veh->pos.z;
            Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
            break;
        case 184:
            yak = &yakuza[(int) params[0]];
            yak->followplayeraftertimer = 0;
            yak->slowdowncounter = 120;
            yak->movetype = 2;
            break;
        case 192:
            yak = &yakuza[(int) params[0]];
            yak->movetype = 14;
            break;
        case 188:
            yak = &yakuza[(int) params[0]];
            yak->followplayeraftertimer = 0;
            yak->slowdowncounter = 180;
            YAKUZA_set_closest_node(yak);
            yak->movetype = 13;
            break;
        case 186:
            yak = &yakuza[(int) params[0]];
            yak->followplayeraftertimer = 0;
            yak->slowdowncounter = 180;
            yak->movetype = 12;
            break;
        case 183:
            t = CAMERA_TakePhotos(&SCRIPT_cameratargetpos, &SCRIPT_camerastartpos, script_vars[(int) params[1]]);
            if (t) {
                no_player_control = 1;
            }
            script_vars[(int) params[0]] = t;
            break;
        case 181:
            bestdist = 1e12f;
            best = 0;
            for (lp = 0; lp < 16; lp++) {
                if (SCRIPT_specialworldobject[lp].id >= 0) {
                    if (!SCRIPT_specialworldobject[lp].hit) {
                        dx = vehicle[0].pos.x - SCRIPT_specialworldobject[lp].mtx._30;
                        dy = vehicle[0].pos.y - SCRIPT_specialworldobject[lp].mtx._31;
                        dz = vehicle[0].pos.z - SCRIPT_specialworldobject[lp].mtx._32;
                        dist = dx * dx + dy * dy + dz * dz;
                        if (dist < bestdist) {
                            bestdist = dist;
                            best = lp;
                        }
                    }
                }
            }
            script_vars[(int) params[0]] = best;
            break;
        case 146:
            memset(&SCRIPT_specialpedestinit, 0, sizeof(SCRIPT_specialpedestinit));
            break;
        case 147:
            SCRIPT_specialpedestinit.srcpos.x = params[0];
            SCRIPT_specialpedestinit.srcpos.y = params[1];
            SCRIPT_specialpedestinit.srcpos.z = params[2];
            break;
        case 148:
            SCRIPT_specialpedestinit.destpos.x = params[0];
            SCRIPT_specialpedestinit.destpos.y = params[1];
            SCRIPT_specialpedestinit.destpos.z = params[2];
            break;
        case 172:
            SCRIPT_specialpedestinit.yoffset = params[0];
            break;
        case 149:
            SCRIPT_specialpedestinit.movespeed = params[0];
            break;
        case 152:
            SCRIPT_specialpedestinit.animrate = params[0];
            break;
        case 150:
            SCRIPT_specialpedestinit.drawdist = params[0];
            break;
        case 173:
            SCRIPT_specialpedestinit.noshadow = params[0];
            break;
        case 153:
            SCRIPT_specialpedestinit.anim = params[0];
            break;
        case 151:
            SCRIPT_specialpedestinit.id = params[0];
            break;
        case 154:
            t = params[0];
            SCRIPT_specialpedest[t].srcpos.x = SCRIPT_specialpedestinit.srcpos.x;
            SCRIPT_specialpedest[t].srcpos.y = SCRIPT_specialpedestinit.srcpos.y;
            SCRIPT_specialpedest[t].srcpos.z = SCRIPT_specialpedestinit.srcpos.z;
            SCRIPT_specialpedest[t].destpos.x = SCRIPT_specialpedestinit.destpos.x;
            SCRIPT_specialpedest[t].destpos.y = SCRIPT_specialpedestinit.destpos.y;
            SCRIPT_specialpedest[t].destpos.z = SCRIPT_specialpedestinit.destpos.z;
            SCRIPT_specialpedest[t].yoffset = SCRIPT_specialpedestinit.yoffset;
            SCRIPT_specialpedest[t].movespeed = SCRIPT_specialpedestinit.movespeed;
            SCRIPT_specialpedest[t].animrate = SCRIPT_specialpedestinit.animrate;
            SCRIPT_specialpedest[t].drawdist = SCRIPT_specialpedestinit.drawdist;
            SCRIPT_specialpedest[t].noshadow = SCRIPT_specialpedestinit.noshadow;
            SCRIPT_specialpedest[t].anim = SCRIPT_specialpedestinit.anim;
            SCRIPT_specialpedest[t].id = SCRIPT_specialpedestinit.id;
            SCRIPT_specialpedest[t].animframe = 0.0f;
            SCRIPT_specialpedest[t].splinepos = 0.0f;
            dx = SCRIPT_specialpedest[t].srcpos.x - SCRIPT_specialpedest[t].destpos.x;
            dz = SCRIPT_specialpedest[t].srcpos.z - SCRIPT_specialpedest[t].destpos.z;
            SCRIPT_specialpedest[t].gfxobj.rot.y = NuAtan2D(dx, dz);
            SCRIPT_specialpedest[t].splinelen = NuFsqrt(dx * dx + dz * dz);
            if (SCRIPT_specialpedest[t].movespeed > 0.0f && SCRIPT_specialpedest[t].splinelen > 0.0f) {
                SCRIPT_specialpedest[t].splinespd = SCRIPT_specialpedest[t].movespeed
                        / SCRIPT_specialpedest[t].splinelen;
            } else {
                SCRIPT_specialpedest[t].splinespd = 0.0f;
            }
            if (SCRIPT_specialpedest[t].id > 0) {
                SCRIPT_specialpedest[t].gfxobj.nu_object = pedest_gfxobj[SCRIPT_specialpedest[t].id - 1].nu_object;
                SCRIPT_specialpedest[t].gfxobj.nu_loobject = pedest_gfxobj[SCRIPT_specialpedest[t].id - 1].nu_loobject;
                SCRIPT_specialpedest[t].gfxobj.initanim = 1;
            }
            break;
        case 166:
            t = params[0];
            SCRIPT_specialpedest[t].id = params[1];
            break;
        case 155:
            t = params[0];
            SCRIPT_specialpedest[t].movespeed = params[1];
            SCRIPT_specialpedest[t].splinespd = SCRIPT_specialpedest[t].movespeed / SCRIPT_specialpedest[t].splinelen;
            break;
        case 156:
            t = params[0];
            SCRIPT_specialpedest[t].animrate = params[1];
            break;
        case 157:
            t = params[0];
            script_vars[(int) params[1]] = SCRIPT_specialpedest[t].splinepos;
            break;
        case 161:
            t = params[0];
            script_vars[(int) params[1]] = SCRIPT_specialpedest[t].gfxobj.pos.x;
            break;
        case 162:
            t = params[0];
            script_vars[(int) params[1]] = SCRIPT_specialpedest[t].floor;
            break;
        case 163:
            t = params[0];
            script_vars[(int) params[1]] = SCRIPT_specialpedest[t].gfxobj.pos.z;
            break;
        case 169:
            t = params[0];
            SCRIPT_specialpedest[t].srcpos.x = script_vars[(int) params[1]];
            SCRIPT_specialpedest[t].srcpos.y = script_vars[(int) params[2]];
            SCRIPT_specialpedest[t].srcpos.z = script_vars[(int) params[3]];
            break;
        case 171:
            t = params[0];
            SCRIPT_specialpedest[t].gfxobj.rot.y = script_vars[(int) params[1]];
            break;
        case 170:
            script_vars[(int) params[1]] = yakuza[(int) params[0]].veh->rot.y;
            break;
        case 201:
            t2 = script_vars[(int) params[1]];
            if (t2 >= yakspline[(int) params[0]].numpoints) {
                t2 -= yakspline[(int) params[0]].numpoints;
            }
            dx = (yakspline[(int) params[0]].pathpts[t2].pnt[0].x + yakspline[(int) params[0]].pathpts[t2].pnt[1].x)
                    / 2.0f;
            dy = (yakspline[(int) params[0]].pathpts[t2].pnt[0].y + yakspline[(int) params[0]].pathpts[t2].pnt[1].y)
                    / 2.0f;
            dz = (yakspline[(int) params[0]].pathpts[t2].pnt[0].z + yakspline[(int) params[0]].pathpts[t2].pnt[1].z)
                    / 2.0f;
            script_vars[(int) params[2]] = dx;
            script_vars[(int) params[3]] = dy;
            script_vars[(int) params[4]] = dz;
            break;
        case 168:
            yak = &yakuza[(int) params[0]];
            mtx = numtx_identity;
            NuMtxTranslate(&mtx, &frontofcar);
            NuMtxMul(&mtx, &mtx, &yak->veh->car_position_matrix);
            NuMtxTranslate(&mtx, &yak->veh->pos);
            NuVecMtxTransform(&pos, &zvec, &mtx);
            script_vars[(int) params[1]] = pos.x;
            script_vars[(int) params[2]] = pos.y;
            script_vars[(int) params[3]] = pos.z;
            break;
        case 189:
            yak = &yakuza[(int) params[0]];
            mtx = numtx_identity;
            pos.x = params[4];
            pos.y = params[5];
            pos.z = params[6];
            NuMtxTranslate(&mtx, &pos);
            NuMtxMul(&mtx, &mtx, &yak->veh->car_position_matrix);
            NuMtxTranslate(&mtx, &yak->veh->pos);
            NuVecMtxTransform(&pos, &zvec, &mtx);
            script_vars[(int) params[1]] = pos.x;
            script_vars[(int) params[2]] = pos.y;
            script_vars[(int) params[3]] = pos.z;
            break;
        case 227:
            veh = &vehicle[(int) params[0]];
            mtx = numtx_identity;
            pos.x = params[4];
            pos.y = params[5];
            pos.z = params[6];
            if (pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f) {
                pos.x = veh->pos.x;
                pos.y = veh->pos.y;
                pos.z = veh->pos.z;
            } else {
                NuMtxTranslate(&mtx, &pos);
                NuMtxMul(&mtx, &mtx, &veh->car_position_matrix);
                NuMtxTranslate(&mtx, &veh->pos);
                NuVecMtxTransform(&pos, &zvec, &mtx);
            }
            script_vars[(int) params[1]] = pos.x;
            script_vars[(int) params[2]] = pos.y;
            script_vars[(int) params[3]] = pos.z;
            break;
        case 158:
            SCRIPT_camerastartpos.x = params[0];
            SCRIPT_camerastartpos.y = params[1];
            SCRIPT_camerastartpos.z = params[2];
            break;
        case 159:
            SCRIPT_cameraendpos.x = params[0];
            SCRIPT_cameraendpos.y = params[1];
            SCRIPT_cameraendpos.z = params[2];
            break;
        case 164:
            SCRIPT_cameratargetpos.x = params[0];
            SCRIPT_cameratargetpos.y = params[1];
            SCRIPT_cameratargetpos.z = params[2];
            break;
        case 165:
            SCRIPT_cameratargetpos.x = script_vars[(int) params[0]];
            SCRIPT_cameratargetpos.y = script_vars[(int) params[1]];
            SCRIPT_cameratargetpos.z = script_vars[(int) params[2]];
            break;
        case 160:
            CAMERA_TrackingBetweenTwoSplinesPoints(&SCRIPT_camerastartpos, &SCRIPT_cameraendpos,
                    &SCRIPT_cameratargetpos, params[0]);
            game_clock++;
            timer--;
            no_player_control = 1;
            break;
        case 167:
            CAMERA_TrackingBetweenTwoSplinesPoints(&SCRIPT_camerastartpos, &SCRIPT_cameraendpos,
                    &SCRIPT_cameratargetpos, script_vars[(int) params[0]]);
            game_clock++;
            timer--;
            no_player_control = 1;
            break;
        case 145:
            script_vars[(int) params[0]] = (int) (SSRandFloat() * 1000.0f) % (int) params[1];
            break;
        case 141:
            dx = vehicle[0].pos.x - SCRIPT_specialworldobject[(int) params[0]].mtx._30;
            dy = vehicle[0].pos.y - SCRIPT_specialworldobject[(int) params[0]].mtx._31;
            dz = vehicle[0].pos.z - SCRIPT_specialworldobject[(int) params[0]].mtx._32;
            script_vars[(int) params[1]] = dx * dx + dy * dy + dz * dz;
            break;
        case 215:
            script_vars[(int) params[1]] = SCRIPT_specialworldobject[(int) params[0]].hit_by_rocket;
            break;
        case 142:
            script_vars[(int) params[1]] = SCRIPT_specialworldobject[(int) params[0]].hit;
            break;
        case 134:
            SCRIPT_specialworldobjectinit.pos.x = params[0];
            SCRIPT_specialworldobjectinit.pos.y = params[1];
            SCRIPT_specialworldobjectinit.pos.z = params[2];
            break;
        case 136:
            SCRIPT_specialworldobjectinit.scale.x = params[0];
            SCRIPT_specialworldobjectinit.scale.y = params[1];
            SCRIPT_specialworldobjectinit.scale.z = params[2];
            break;
        case 135:
            SCRIPT_specialworldobjectinit.rot.x = params[0];
            SCRIPT_specialworldobjectinit.rot.y = params[1];
            SCRIPT_specialworldobjectinit.rot.z = params[2];
            break;
        case 137:
            SCRIPT_specialworldobjectinit.drawdist = params[0];
            break;
        case 138:
            SCRIPT_specialworldobjectinit.id = params[0];
            break;
        case 140:
            t = params[0];
            SCRIPT_specialworldobject[t].hit = 0;
            SCRIPT_specialworldobject[t].frame = 0.0f;
            SCRIPT_specialworldobject[t].framespd = 0.0f;
            SCRIPT_specialworldobject[t].id = SCRIPT_specialworldobjectinit.id;
            SCRIPT_specialworldobject[t].drawdist = SCRIPT_specialworldobjectinit.drawdist;
            NuMtxSetScale(&SCRIPT_specialworldobject[t].mtx, &SCRIPT_specialworldobjectinit.scale);
            NuMtxRotateZ(&SCRIPT_specialworldobject[t].mtx, (int) SCRIPT_specialworldobjectinit.rot.z);
            NuMtxRotateX(&SCRIPT_specialworldobject[t].mtx, (int) SCRIPT_specialworldobjectinit.rot.x);
            NuMtxRotateY(&SCRIPT_specialworldobject[t].mtx, (int) SCRIPT_specialworldobjectinit.rot.y);
            NuMtxTranslate(&SCRIPT_specialworldobject[t].mtx, &SCRIPT_specialworldobjectinit.pos);
            break;
        case 144:
            t = params[0];
            EFFECTS_coll_debris(1, SCRIPT_specialworldobject[t].mtx._30, SCRIPT_specialworldobject[t].mtx._31,
                    SCRIPT_specialworldobject[t].mtx._32);
            SNDMAN_ExplosionPos.x = SCRIPT_specialworldobject[t].mtx._30;
            SNDMAN_ExplosionPos.y = SCRIPT_specialworldobject[t].mtx._31;
            SNDMAN_ExplosionPos.z = SCRIPT_specialworldobject[t].mtx._32;
            Wreckless_Sound.Car.Fire_And_Forget.play_car_explosion_3 = 1;
            break;
        case 143:
            t = params[0];
            SCRIPT_specialworldobject[t].framespd = params[1];
            SCRIPT_specialworldobject[t].hit = 1;
            SCRIPT_specialworldobject[t].hit_by_rocket = 0;
            break;
        case 208:
            script_vars[(int) params[0]] += script_vars[(int) params[1]];
            break;
        case 126:
            script_vars[(int) params[0]] += params[1];
            break;
        case 132:
            script_vars[(int) params[0]] = vehicle[(int) params[1]].pos.y;
            break;
        case 123:
            t = params[0];
            t1 = params[1];
            t2 = params[2];
            bestdist = yakuza[t].srcpnt + yakuza[t].splinepos;

            id = 0;
            for (lp = 0; lp < 17; lp++) {
                SCRIPT_sortedyakuza[lp].id = -1;
                SCRIPT_sortedyakuza[lp].distance = 1e9f;
            }
            for (lp = t1; lp <= t2; lp++) {
                if (yakuza[lp].activated & 2) {
                    SCRIPT_sortedyakuza[id].id = lp;
                    dist = bestdist - (yakuza[lp].srcpnt + yakuza[lp].splinepos);
                    SCRIPT_sortedyakuza[id].distance = dist;
                    id++;
                }
            }
            swp = 1;
            while (swp) {
                swp = 0;
                for (lp = 0; lp < t2 - t1; lp++) {
                    if (SCRIPT_sortedyakuza[lp].distance > SCRIPT_sortedyakuza[lp + 1].distance) {
                        id = SCRIPT_sortedyakuza[lp].id;
                        dist = SCRIPT_sortedyakuza[lp].distance;
                        SCRIPT_sortedyakuza[lp].id = SCRIPT_sortedyakuza[lp + 1].id;
                        SCRIPT_sortedyakuza[lp].distance = SCRIPT_sortedyakuza[lp + 1].distance;
                        SCRIPT_sortedyakuza[lp + 1].id = id;
                        SCRIPT_sortedyakuza[lp + 1].distance = dist;
                        swp = 1;
                    }
                }
            }
            break;
        case 124:
            script_vars[(int) params[0]] = SCRIPT_sortedyakuza[(int) params[1]].id;
            break;
        case 125:
            script_vars[(int) params[0]] = SCRIPT_sortedyakuza[(int) params[1]].distance;
            break;
        case 115:
            yak = &yakuza[(int) params[0]];
            yak->srcpntpos.x = yak->destpntpos.x;
            yak->srcpntpos.y = yak->destpntpos.y;
            yak->srcpntpos.z = yak->destpntpos.z;
            yak->destpntpos.x = vehicle[(int) params[1]].pos.x + vehicle[(int) params[1]].linear_velocity.x * params[2];
            yak->destpntpos.y = vehicle[(int) params[1]].pos.y + vehicle[(int) params[1]].linear_velocity.y * params[2];
            yak->destpntpos.z = vehicle[(int) params[1]].pos.z + vehicle[(int) params[1]].linear_velocity.z * params[2];
            break;
        case 203:
            yak = &yakuza[(int) params[0]];
            yak->srcpntpos.x = yak->destpntpos.x;
            yak->srcpntpos.y = yak->destpntpos.y;
            yak->srcpntpos.z = yak->destpntpos.z;
            yak->destpntpos.x = params[1];
            yak->destpntpos.y = params[2];
            yak->destpntpos.z = params[3];
            break;
        case 109:
            yak = &yakuza[(int) params[0]];
            yak->srcpntpos.x = yak->destpntpos.x;
            yak->srcpntpos.y = yak->destpntpos.y;
            yak->srcpntpos.z = yak->destpntpos.z;
            yak->destpntpos.x = yakuza[(int) params[1]].veh->pos.x + yakuza[(int) params[1]].veh->linear_velocity.x
                    * frigdist3;
            yak->destpntpos.y = yakuza[(int) params[1]].veh->pos.y + yakuza[(int) params[1]].veh->linear_velocity.y
                    * frigdist3;
            yak->destpntpos.z = yakuza[(int) params[1]].veh->pos.z + yakuza[(int) params[1]].veh->linear_velocity.z
                    * frigdist3;
            break;
        case 131:
            yak = &yakuza[(int) params[0]];
            yak->srcpntpos.x = yak->destpntpos.x;
            yak->srcpntpos.y = yak->destpntpos.y;
            yak->srcpntpos.z = yak->destpntpos.z;
            yak->destpntpos.x = vehicle[0].pos.x + vehicle[0].linear_velocity.x * params[1];
            yak->destpntpos.y = vehicle[0].pos.y + vehicle[0].linear_velocity.y * params[1];
            yak->destpntpos.z = vehicle[0].pos.z + vehicle[0].linear_velocity.z * params[1];
            break;
        case 114:
            dx = vehicle[(int) params[1]].pos.x - yakuza[(int) params[2]].veh->pos.x;
            dy = vehicle[(int) params[1]].pos.y - yakuza[(int) params[2]].veh->pos.y;
            dz = vehicle[(int) params[1]].pos.z - yakuza[(int) params[2]].veh->pos.z;
            script_vars[(int) params[0]] = dx * dx + dy * dy + dz * dz;
            break;
        case 108:
            dx = yakuza[(int) params[1]].veh->pos.x - yakuza[(int) params[2]].veh->pos.x;
            dy = yakuza[(int) params[1]].veh->pos.y - yakuza[(int) params[2]].veh->pos.y;
            dz = yakuza[(int) params[1]].veh->pos.z - yakuza[(int) params[2]].veh->pos.z;
            script_vars[(int) params[0]] = dx * dx + dy * dy + dz * dz;
            break;
        case 102:
            switch ((int) params[1]) {
            case 0:
            default:
                script_vars[(int) params[0]] = dimsumhit_1;
                break;
            case 1:
                script_vars[(int) params[0]] = dimsumhit_2;
                break;
            }
            break;
        case 97:
            t = script_vars[(int) params[1]];
            script_vars[(int) params[0]] = yakuza[t].srcpnt + yakuza[t].lap
                    * YAKUZA_positionspline[(int) params[2]].numpoints;
            break;
        case 179:
            t = params[0];
            p1 = params[1];
            p2 = 1.0f - p1;
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + SCRIPT_specialworldobject[t].mtx._30 * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + SCRIPT_specialworldobject[t].mtx._31 * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + SCRIPT_specialworldobject[t].mtx._32 * p1;
            break;
        case 182:
            t = script_vars[(int) params[0]];
            p1 = params[1];
            p2 = 1.0f - p1;
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + SCRIPT_specialworldobject[t].mtx._30 * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + SCRIPT_specialworldobject[t].mtx._31 * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + SCRIPT_specialworldobject[t].mtx._32 * p1;
            break;
        case 93:
            t = params[0];
            p1 = params[1];
            p2 = 1.0f - p1;
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + script_specobj[t].x * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + script_specobj[t].y * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + script_specobj[t].z * p1;
            break;
        case 92:
            yak = &yakuza[(int) params[0]];
            p1 = params[1];
            p2 = 1.0f - p1;
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + yak->veh->pos.x * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + yak->veh->pos.y * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + yak->veh->pos.z * p1;
            break;
        case 104:
            t = script_vars[(int) params[0]];
            p1 = params[1];
            p2 = 1.0f - p1;
            yak = &yakuza[t];
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + yak->veh->pos.x * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + yak->veh->pos.y * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + yak->veh->pos.z * p1;
            break;
        case 105:
            bestdist = 1e12f;
            best = 0;
            for (lp = 0; lp < 16; lp++) {
                if (yakuza[lp].activated & (int) params[1]) {
                    dx = vehicle[0].pos.x - yakuza[lp].veh->pos.x;
                    dy = vehicle[0].pos.y - yakuza[lp].veh->pos.y;
                    dz = vehicle[0].pos.z - yakuza[lp].veh->pos.z;
                    dist = dx * dx + dy * dy + dz * dz;
                    if (dist < bestdist) {
                        bestdist = dist;
                        best = lp;
                    }
                }
            }
            script_vars[(int) params[0]] = best;
            break;
        case 96:
            p1 = params[2];
            p2 = 1.0f - p1;
            t = params[0];
            t2 = script_vars[t];
            if (t2 >= yakspline[(int) params[1]].numpoints) {
                t2 -= yakspline[(int) params[1]].numpoints;
            }
            dx = (yakspline[(int) params[1]].pathpts[t2].pnt[0].x + yakspline[(int) params[1]].pathpts[t2].pnt[1].x)
                    / 2.0f;
            dy = (yakspline[(int) params[1]].pathpts[t2].pnt[0].y + yakspline[(int) params[1]].pathpts[t2].pnt[1].y)
                    / 2.0f;
            dz = (yakspline[(int) params[1]].pathpts[t2].pnt[0].z + yakspline[(int) params[1]].pathpts[t2].pnt[1].z)
                    / 2.0f;
            overlay_arrowtarget.x = overlay_arrowtarget.x * p2 + dx * p1;
            overlay_arrowtarget.y = overlay_arrowtarget.y * p2 + dy * p1;
            overlay_arrowtarget.z = overlay_arrowtarget.z * p2 + dz * p1;
            break;
        case 89:
            t = params[0];
            pos.x = script_specobj[t].x;
            pos.y = script_specobj[t].y;
            pos.z = script_specobj[t].z;
            OVERLAYS_AddPositionsOfOtherObjects(&pos, 5, NULL);
            break;
        case 180:
            t = params[0];
            pos.x = SCRIPT_specialworldobject[t].mtx._30;
            pos.y = SCRIPT_specialworldobject[t].mtx._31;
            pos.z = SCRIPT_specialworldobject[t].mtx._32;
            OVERLAYS_AddPositionsOfOtherObjects(&pos, 5, NULL);
            break;
        case 88:
            script_vars[(int) params[0]] = vehicle[0].speed;
            break;
        case 87:
            t = params[0];
            dx = vehicle[0].pos.x - script_specobj[t].x;
            dy = vehicle[0].pos.y - script_specobj[t].y;
            dz = vehicle[0].pos.z - script_specobj[t].z;
            script_vars[(int) params[1]] = dx * dx + dy * dy + dz * dz;
            break;
        case 129:
            t = params[0];
            dx = vehicle[0].pos.x - yakuza[t].veh->pos.x;
            dy = vehicle[0].pos.y - yakuza[t].veh->pos.y;
            dz = vehicle[0].pos.z - yakuza[t].veh->pos.z;
            script_vars[(int) params[1]] = dx * dx + dy * dy + dz * dz;
            break;
        case 83:
            t = params[0];
            memset(&mtx, 0, sizeof(mtx));
            mtx._00 = -script_specobj[t].scale * COS16(script_specobj[t].yrot);
            mtx._02 = script_specobj[t].scale * SIN16(script_specobj[t].yrot);
            mtx._11 = script_specobj[t].scale;
            mtx._20 = -mtx._02;
            mtx._22 = mtx._00;
            mtx._30 = script_specobj[t].x;
            mtx._31 = script_specobj[t].y;
            mtx._32 = script_specobj[t].z;
            mtx._33 = 1.0f;
            NuSpecialDrawAt(&special_obj_objptr[(int) params[1]], &mtx);
            break;
        case 78:
            yak = &yakuza[(int) params[1]];
            if (yak->movetype != 1) {
                script_vars[(int) params[0]] = yak->veh->have_we_collided;
            } else {
                script_vars[(int) params[0]] = 0.0f;
            }
            break;
        case 242:
            yak = &yakuza[(int) params[1]];
            if (yak->movetype != 1) {
                script_vars[(int) params[0]] = yak->veh->have_we_collided - 3;
            } else {
                script_vars[(int) params[0]] = -3.0f;
            }
            break;
        case 122:
            yak = &yakuza[(int) params[0]];
            if (yak->path > (int) params[1]) {
                yak->path--;
            }
            if (yak->path < (int) params[1]) {
                yak->path++;
            }
            if (yak->path >= yakspline[yak->spline].numpaths) {
                yak->path = 0;
            }
            if (yak->path < 0) {
                yak->path = yakspline[yak->spline].numpaths - 1;
            }
            break;
        case 127:
            t = script_vars[(int) params[0]];
            yak = &yakuza[t];
            if (yak->path > (int) params[1]) {
                yak->path--;
            }
            if (yak->path < (int) params[1]) {
                yak->path++;
            }
            if (yak->path >= yakspline[yak->spline].numpaths) {
                yak->path = 0;
            }
            if (yak->path < 0) {
                yak->path = yakspline[yak->spline].numpaths - 1;
            }
            break;
        case 75:
            yak = &yakuza[(int) params[0]];
            t1 = -1;
            t2 = 1;
            if (yak->path == 0) {
                t1 = 1;
            } else if (yak->path == yakspline[yak->spline].numpaths - 1) {
                t2 = -1;
            }
            if (scriptrand() >= 0.5f) {
                yak->path += t1;
            } else {
                yak->path += t2;
            }
            if (yak->path >= yakspline[yak->spline].numpaths) {
                yak->path = 0;
            }
            if (yak->path < 0) {
                yak->path = yakspline[yak->spline].numpaths - 1;
            }
            break;
        case 45:
            t = 0;
            for (lp = 0; lp < 16; lp++) {
                if (yakuza[lp].activated & (int) params[1]) {
                    t++;
                }
            }
            script_vars[(int) params[0]] = t;
            break;
        case 36:
            switch ((int) globals[1]) {
            case 0:
            default:
                game_clock = (int) params[0] * 60;
                break;
            case 1:
                game_clock = (int) params[1] * 60;
                break;
            }
            break;
        case 53:
            memset(&SCRIPT_vehicle_init, 0, sizeof(SCRIPT_vehicle_init));
            memset(&SCRIPT_vehupdate, 0, sizeof(SCRIPT_vehupdate));
            break;
        case 50:
            SCRIPT_vehupdate.pos = 1;
            SCRIPT_vehicle_init.pos.x = params[0];
            SCRIPT_vehicle_init.pos.y = params[1];
            SCRIPT_vehicle_init.pos.z = params[2];
            break;
        case 51:
            SCRIPT_vehupdate.rot = 1;
            SCRIPT_vehicle_init.rot.x = params[0];
            SCRIPT_vehicle_init.rot.y = params[1];
            SCRIPT_vehicle_init.rot.z = params[2];
            break;
        case 243:
            for (lp = 0; lp < 20; lp++) {
                dx = camera_settings[new_camera_view].keenness_to_camera_position;
                camera_settings[new_camera_view].keenness_to_camera_position = 1.0f;
                CAMERA_General(new_camera_view);
                camera_settings[new_camera_view].keenness_to_camera_position = dx;
            }
            break;
        case 52:
            if (SCRIPT_vehupdate.pos) {
                pos.x = SCRIPT_vehicle_init.pos.x;
                pos.y = SCRIPT_vehicle_init.pos.y;
                pos.z = SCRIPT_vehicle_init.pos.z;
            } else {
                pos.x = vehicle[(int) params[0]].pos.x;
                pos.y = vehicle[(int) params[0]].pos.y;
                pos.z = vehicle[(int) params[0]].pos.z;
            }
            if (SCRIPT_vehupdate.rot) {
                rot.x = SCRIPT_vehicle_init.rot.x;
                rot.y = SCRIPT_vehicle_init.rot.y;
                rot.z = SCRIPT_vehicle_init.rot.z;
            } else {
                rot.x = vehicle[(int) params[0]].rot.x;
                rot.y = vehicle[(int) params[0]].rot.y;
                rot.z = vehicle[(int) params[0]].rot.z;
            }
            if (vehicle[(int) params[0]].box_nums[0]) {
                VEH_destroy_box_link((int) params[0]);
            }
            CAR_Init_A_Vehicle_Structure(&vehicle[(int) params[0]], FRONTEND_car_menu_option, &pos, &rot, 0.0f);
            break;
        case 42:
            memset(&SCRIPT_yakuza_init, 0, sizeof(SCRIPT_yakuza_init));
            memset(&SCRIPT_yakupdate, 0, sizeof(SCRIPT_yakupdate));
            break;
        case 234:
            yakwreck = &yakuzawrecked[current_wreck];
            yakwreck->num = current_wreck + 49;
            yakwreck->veh = &vehicle[yakwreck->num];
            if (yakwreck->health > 0) {
                if (vehicle[yakwreck->num].box_nums[0]) {
                    VEH_destroy_box_link(yakwreck->num);
                    VEH_remove_from_sort(yakwreck->num);
                }
            }
            memset(&vehicle[yakwreck->num], 0, sizeof(vehicle[yakwreck->num]));
            t = params[0];
            yakwreck->pos.x = params[2];
            yakwreck->pos.y = params[3];
            yakwreck->pos.z = params[4];
            rot.x = 0.0f;
            rot.y = params[5];
            rot.z = 0.0f;
            CAR_Init_A_Vehicle_Structure(yakwreck->veh, t, &yakwreck->pos, &rot, 0.0f);
            yakwreck->veh->shunt_ability = 1.0f;
            yakwreck->veh->shunt_ability_with_player = 1.0f;
            yakwreck->veh->handbrake = 1.0f;
            yakwreck->veh->steering_amount = 0.0f;
            if ((int) params[1] == 1) {
                yakwreck->veh->damaged = 20;
                yakwreck->veh->lives = 0;
                yakwreck->health = 7200;
                yakwreck->veh->flashing = 3600;
            } else {
                yakwreck->veh->lives = 6;
                yakwreck->health = 21600;
            }
            current_wreck++;
            if (current_wreck >= 4) {
                current_wreck = 0;
            }
            break;
        case 33:
            yak = &yakuza[(int) params[0]];
            memset(yak, 0, sizeof(*yak));
            yak->num = (int) params[0] + 2;
            yak->veh = &vehicle[yak->num];

            if (vehicle[yak->num].box_nums[0]) {
                VEH_destroy_box_link(yak->num);
                VEH_remove_from_sort(yak->num);
            }

            memcpy(yak, &SCRIPT_yakuza_init, yakuza_header_size);
            memset(&vehicle[yak->num], 0, sizeof(vehicle[yak->num]));
            CAR_Init_A_Vehicle_Structure(yak->veh, yak->type, &yak->pos, &yak->rot, 0.0f);

            VEH_update_box_links((int) params[0] + 2, 12);
            vehicle[yak->num].sortpos = VEH_add_to_sort(yak->num, 10000.0f);
            if (SCRIPT_yakupdate.physics) {
                yak->veh->grade_of_physics = SCRIPT_yakuza_init.physics;
            } else {
                yak->veh->grade_of_physics = 1;
            }
            YAKUZA_calcsplinepoints(yak);
            yak->spd = 0.3f;
            break;
        case 175:
            yak = &yakuza[(int) params[0]];
            yak->veh->pos.y = script_vars[(int) params[1]];
            break;
        case 176:
            yak = &yakuza[(int) params[0]];
            t = params[1];
            yak->veh->linear_velocity.x = yakuza[t].veh->linear_velocity.x;
            yak->veh->linear_velocity.y = yakuza[t].veh->linear_velocity.y;
            yak->veh->linear_velocity.z = yakuza[t].veh->linear_velocity.z;
            break;
        case 128:
            switch ((int) params[0]) {
            case 0:
                VEH_NCARS[0] = params[1];
                VEH_NCARS[1] = params[2];
                VEH_NCARS[2] = params[3];
                VEH_NCARS[3] = params[4];
                VEH_NCARS[4] = params[5];
                break;
            case 1:
                VEH_NCARS_MAX[0] = params[1];
                VEH_NCARS_MAX[1] = params[2];
                VEH_NCARS_MAX[2] = params[3];
                VEH_NCARS_MAX[3] = params[4];
                VEH_NCARS_MAX[4] = params[5];
                break;
            case 2:
                VEH_NCARS_MIN[0] = params[1];
                VEH_NCARS_MIN[1] = params[2];
                VEH_NCARS_MIN[2] = params[3];
                VEH_NCARS_MIN[3] = params[4];
                VEH_NCARS_MIN[4] = params[5];
                break;
            }
            break;
        case 65:
            yak = &yakuza[(int) script_vars[(int) params[0]]];
            SCRIPT_updateyak(yak);
            break;
        case 35:
            yak = &yakuza[(int) params[0]];
            SCRIPT_updateyak(yak);
            break;
        }
    }
    if (script_wait) {
        script_wait--;
    }
}
