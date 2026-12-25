// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json. What its debug records lack is repaired in tools/statics.h.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none

// The number of $f0 in the debug records of Sony's compilers. SN's have six more special registers in front of it.
#define GAME_FIRST_FLOAT 32

// The function behind the game's assert macro. This game's asserts left nothing that is known so far: the name matches no function.
#define GAME_ASSERT "(none)"

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    (void) type;
    return 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    (void) file;
    (void) type;
    return NULL;
}

// The header that a file includes besides common.h, for a name that is global in one file and static in others: OWN_HEADER of tools/extract.py. Or NULL
static __attribute__((unused)) const char *game_include(const char *file)
{
    (void) file;
    return NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// The type that a `void *` of the game points to in this function, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *function, const char *expression)
{
    (void) file;
    (void) function;
    (void) expression;
    return NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {NULL, NULL}
};

// Bit-fields that the original changes through a pointer to a part of the structure: {the member, the type of the part}. This game has none
static __attribute__((unused)) const char *const game_tag[][2] = {
    {NULL, NULL}
};

// Functions whose body is inline assembly, which a draft can't express: {name, the body}. None is known so far
static __attribute__((unused)) const char *const game_body[][2] = {
    {NULL, NULL}
};

// Expressions of the game that stand for something else: {pattern, what to write, with \\1 for the first group}. A pattern that begins with ! has
// numbers in its groups: \\a is the sum of the first two less 1, \\b the first and 1
// nu2's VARIPTR is a union of pointers: a step of 4 through voidptr was one through the member of that type
static __attribute__((unused)) const char *const game_rewrite[][2] = {
    {"\\*\\(int \\*\\) ([A-Za-z_]+)\\.voidptr\\+\\+", "*\\1.s32++"},
    {"\\*\\(float \\*\\) ([A-Za-z_]+)\\.voidptr\\+\\+", "*\\1.f32++"},
    {"\\*\\(char \\*\\) ([A-Za-z_]+)\\.voidptr\\+\\+", "*\\1.s8++"},
    {NULL, NULL}
};

// Functions of headers that need a stand-in for a caller that left no record. This game has none
static __attribute__((unused)) const char *const game_stand_in[] = {NULL};

// Where a source file of the debug records stands under src/, or NULL when it isn't part of this project: code/ and header/ of the game's own folder,
// C:\\TWL_PS2\\DRIVE. The library nu2 stood next to it, and has no debug info.
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    int whole = src[0] == '/' || src[0] == '\\' || (src[0] && src[1] == ':') || !strncmp(src, "code/", 5) || !strncmp(src, "header/", 7);
    char *p = malloc(strlen(folder) + strlen(src) + 2), *part[64], *out;
    int n = 0, first = 0;
    if (!p) {
        return NULL;
    }
    sprintf(p, "%s%s", whole ? "" : folder, src);
    for (char *q = p; *q; q++) {
        *q = *q == '\\' ? '/' : *q;
    }
    for (char *q = strtok(p, "/"); q && n < 64; q = strtok(NULL, "/")) {
        if (!strcmp(q, "..") && n) {
            n--;
        } else if (strcmp(q, ".")) {
            part[n++] = q;
        }
    }
    first += n && part[0][1] == ':';
    first += n > first + 1 && !strcasecmp(part[first], "TWL_PS2") && !strcasecmp(part[first + 1], "DRIVE") ? 2 : 0;
    if (n - first < 2 || (strcasecmp(part[first], "code") && strcasecmp(part[first], "header")) || !(out = calloc(1, strlen(folder) + strlen(src) + 2))) {
        free(p);
        return NULL;
    }
    for (int i = first; i < n; i++) {
        char *to = out + strlen(out);
        if (i > first) {
            *to++ = '/';
        }
        strcpy(to, part[i]);
        for (char *q = to; i < n - 1 && *q; q++) {
            *q = (char) tolower((unsigned char) *q);
        }
    }
    free(p);
    return out;
}

// How an #include names a file under src/
static __attribute__((unused)) const char *game_include_text(const char *name)
{
    return name;
}

// The same, but a file that isn't the studio's keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
