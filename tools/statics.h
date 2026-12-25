// statics.h -- gives the statics of the debug info their addresses, in the copy of the executable that a tool has read into memory.
//
// SN's and Sony's later linkers put the address of a static variable into its debug record. This game's left many as the compiler wrote them: an
// offset into the data of the file (N_STSYM, N_LCSYM). The symbol table has each of them as a local symbol, NAME or NAME.12 for one inside a function.
// Files and symbols come in the same order, so the first record of a name belongs to its first symbol. tools/stabs.py does the same: change both.

#ifndef HH_STATICS_H
#define HH_STATICS_H

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    uint32_t value;                                          // of a record: the offset; of a symbol: the address
    uint8_t *at;                                             // the record's value
    int kind, file;                                          // kind: 0 with an initial value, 1 without
} StaticItem;

static uint32_t st_get(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24;
}

static int st_same(const char *record, const char *symbol)   // "last_pad:V1" and "last_pad" or "last_pad.123"
{
    size_t n = strcspn(record, ":");
    if (strncmp(record, symbol, n)) {
        return 0;
    }
    if (symbol[n] == '.' && isdigit((unsigned char) symbol[n + 1])) {
        for (n++; isdigit((unsigned char) symbol[n]); n++) {
        }
    }
    return !symbol[n];
}

static int st_order(const void *a, const void *b)
{
    const StaticItem *x = a, *y = b;
    return x->value < y->value ? -1 : x->value > y->value;
}

static int st_by_value(const void *a, const void *b)
{
    uint32_t x = st_get(*(const uint8_t *const *) a + 4), y = st_get(*(const uint8_t *const *) b + 4);
    return x < y ? -1 : x > y;
}

// Is there a function symbol of this name at this address? NAME.12 is a static called NAME
static int st_has_function(const uint8_t *d, const uint8_t *symtab, uint32_t text, uint32_t addr, const char *name, uint32_t len)
{
    static const uint8_t **list, *of;
    static uint32_t n;
    if (of != d) {
        of = d;
        n = 0;
        free(list);
        list = malloc((st_get(symtab + 20) / 16 + 1) * sizeof *list);
        for (uint32_t i = 0; list && i < st_get(symtab + 20) / 16; i++) {
            const uint8_t *p = d + st_get(symtab + 16) + 16 * i;
            if ((p[12] & 15) == 2) {
                list[n++] = p;
            }
        }
        qsort(list, n, sizeof *list, st_by_value);
    }
    uint32_t lo = 0, hi = n;
    while (list && lo < hi) {
        uint32_t mid = (lo + hi) / 2;
        if (st_get(list[mid] + 4) < addr) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    for (; list && lo < n && st_get(list[lo] + 4) == addr; lo++) {
        const char *s = (const char *) d + text + st_get(list[lo]);
        if (!strncmp(s, name, len) && (!s[len] || s[len] == '.')) {
            return 1;
        }
    }
    return 0;
}

// What this game's records lack, before anything reads them.
//
// The compiler was given files that the preprocessor had written: the records name C:\\WINDOWS\\TEMP\\ccBaVJQe.i as the source. The real name is in the
// N_SOL records, which say where the lines come from. The first .c there is the file itself. A file that has only data has no name left: it gets one of ours, code/unnamed/unitNNN.c, NNN being its place in the debug
// info, which is the order of the link.
//
// Functions that the linker left out would still have their records, with addresses that belong to others: X in
// place of F or f marks them, and their lines, which stand in front of the function's own record, get the number 0xFFFFF, which means none.
//
// The linker gave the global variables without a value (they were common ones) local symbols without a type. A variable that a G record names is
// global all the same.
static void repair_records(uint8_t *d, uint8_t *h, const uint8_t *symtab, uint32_t text)
{
    uint32_t syms = st_get(h + 32), strs = st_get(h + 56), nfile = st_get(h + 68), files = st_get(h + 72), nsym = st_get(symtab + 20) / 16;
    uint32_t room = st_get(h + 64);                          // the strings of the external symbols: no tool reads them, so there is room for names
    enum { SLOTS = 1 << 16 };
    struct { const char *name; uint8_t *symbol; int n; } *slot = calloc(SLOTS, sizeof *slot);

    for (uint32_t i = 0; slot && i < nsym; i++) {
        uint8_t *p = d + st_get(symtab + 16) + 16 * i;
        const char *s = (const char *) d + text + st_get(p);
        uint32_t k = 5381;
        for (const char *q = s; *q; q++) {
            k = k * 33 + (uint8_t) *q;
        }
        for (k %= SLOTS; slot[k].name && strcmp(slot[k].name, s); k = (k + 1) % SLOTS) {
        }
        slot[k].name = s;
        slot[k].symbol = p;
        slot[k].n++;
    }
    for (uint32_t i = 0; i < nfile; i++) {
        uint32_t line = 0;                                   // the first record behind the last function
        uint8_t *fd = d + files + 72 * i, *temporary = NULL;
        uint32_t base = st_get(fd + 8), first = st_get(fd + 16), count = st_get(fd + 20), own = 0xFFFFFFFF;
        const char *folder = "";
        for (uint32_t j = 0; j < count; j++) {
            uint8_t *r = d + syms + 12 * (first + j);
            uint32_t index = st_get(r + 8) >> 12, code = index & 0xFF;
            if ((index & 0xFFF00) != 0x8F300 || st_get(r) == 0xFFFFFFFF) {
                continue;
            }
            const char *s = (const char *) d + strs + base + st_get(r);
            size_t n = strlen(s);
            if (code == 0x64 && n && s[n - 1] == '/') {
                folder = s;
            } else if (code == 0x64 && n > 2 && !strcmp(s + n - 2, ".i")) {
                temporary = r;
            } else if (code == 0x84 && own == 0xFFFFFFFF && n > 2 && s[n - 2] == '.' && tolower((uint8_t) s[n - 1]) == 'c') {
                own = st_get(r);
            } else if (slot && code == 0x24 && (s[strcspn(s, ":")] && strchr("Ff", s[strcspn(s, ":") + 1]))) {
                uint32_t len = (uint32_t) strcspn(s, ":");
                if (!st_has_function(d, symtab, text, st_get(r + 4), s, len)) {
                    d[strs + base + st_get(r) + len + 1] = 'X';
                    for (uint32_t q = line; q < j; q++) {
                        uint8_t *l = d + syms + 12 * (first + q);
                        if ((st_get(l + 8) & 63) == 5 && st_get(l) != 0xFFFFFFFF && !strncmp((char *) d + strs + base + st_get(l), "$LM", 3)) {
                            l[9] |= 0xF0;
                            l[10] = l[11] = 0xFF;
                        }
                    }
                }
                line = j + 1;
            } else if (slot && code == 0x20 && strstr(s, ":G")) {
                uint32_t k = 5381, len = (uint32_t) strcspn(s, ":");
                for (uint32_t q = 0; q < len; q++) {
                    k = k * 33 + (uint8_t) s[q];
                }
                for (k %= SLOTS; slot[k].name && (strncmp(slot[k].name, s, len) || slot[k].name[len]); k = (k + 1) % SLOTS) {
                }
                if (slot[k].name && slot[k].n == 1 && slot[k].symbol[12] == 0) {
                    slot[k].symbol[12] = 0x11;
                }
            }
        }
        if (temporary && own == 0xFFFFFFFF && strstr(folder, "DRIVE")) {
            own = room - strs - base;
            room += (uint32_t) sprintf((char *) d + room, "code/unnamed/unit%03u.c", (unsigned) i) + 1;
        }
        for (int b = 0; temporary && own != 0xFFFFFFFF && b < 4; b++) {
            temporary[b] = fd[4 + b] = (uint8_t) (own >> 8 * b);
        }
    }
    free(slot);
}

// Statics that no symbol names, because only an optimised function has them: T stands in tRenderMath_ToTexture
static int st_without_address(const char *record)
{
    return !strncmp(record, "T:", 2);
}

// 1 when every record has got its address, or none needed one. Else 0, and nothing is certain.
static __attribute__((unused)) int place_statics(uint8_t *d, size_t size)
{
    if (size < 52 || st_get(d + 16) << 16 != 2u << 16) {     // a program, not an object file
        return 1;
    }
    uint32_t head = st_get(d + 32), num = d[48] | d[49] << 8, strx = d[50] | d[51] << 8, names = st_get(d + head + 40 * strx + 16), lowest = 0xFFFFFFFF;
    const uint8_t *debug = NULL, *symtab = NULL;
    for (uint32_t i = 0; i < num; i++) {
        const uint8_t *s = d + head + 40 * i;
        debug = !strcmp((char *) d + names + st_get(s), ".mdebug") ? s : debug;
        symtab = st_get(s + 4) == 2 ? s : symtab;
        lowest = st_get(s + 8) & 2 && st_get(s + 12) < lowest ? st_get(s + 12) : lowest;
    }
    if (!debug || !symtab || d[st_get(debug + 16)] != 9 || d[st_get(debug + 16) + 1] != 0x70) {
        return 1;
    }
    uint8_t *h = d + st_get(debug + 16) + 4;
    uint32_t syms = st_get(h + 32), strs = st_get(h + 56), nfile = st_get(h + 68), files = st_get(h + 72);
    uint32_t nsym = st_get(symtab + 20) / 16, text = st_get(d + head + 40 * st_get(symtab + 24) + 16);
    repair_records(d, h, symtab, text);
    int n = 0, nlocal = 0, good = 1;
    StaticItem *item = NULL, *local = malloc((nsym + 1) * sizeof *local);
    for (uint32_t i = 0; local && i < nsym; i++) {
        const uint8_t *p = d + st_get(symtab + 16) + 16 * i;
        uint32_t a = st_get(p + 4);
        if (p[12] >> 4 || a < lowest) {
            continue;
        }
        for (uint32_t k = 0; k < num; k++) {
            const uint8_t *s = d + head + 40 * k;
            if ((st_get(s + 8) & 6) == 2 && a >= st_get(s + 12) && a - st_get(s + 12) < st_get(s + 20)) {        // data, constants included
                local[nlocal++] = (StaticItem) {(char *) d + text + st_get(p), a, NULL, st_get(s + 4) == 8, 0};
                break;
            }
        }
    }
    qsort(local, (size_t) nlocal, sizeof *local, st_order);
    for (uint32_t i = 0; local && i < nfile; i++) {
        const uint8_t *fd = d + files + 72 * i;
        uint32_t base = st_get(fd + 8), first = st_get(fd + 16), count = st_get(fd + 20);
        for (uint32_t j = 0; j < count; j++) {
            uint8_t *r = d + syms + 12 * (first + j);
            uint32_t index = st_get(r + 8) >> 12, code = index & 0xFF;
            if ((index & 0xFFF00) == 0x8F300 && (code == 0x26 || code == 0x28) && st_get(r) != 0xFFFFFFFF) {
                if (!(n & (n - 1))) {
                    item = realloc(item, (size_t) (n ? 2 * n : 1) * sizeof *item);
                }
                item[n++] = (StaticItem) {(char *) d + strs + base + st_get(r), st_get(r + 4), r + 4, code == 0x28, (int) i};
            }
        }
    }
    for (int i = 0; i < n; i++) {                            // those with an address have their symbol
        for (int k = 0; item[i].value >= lowest && k < nlocal; k++) {
            if (local[k].value == item[i].value && st_same(item[i].name, local[k].name)) {
                local[k].name = "";
            }
        }
    }
    for (int i = 0; i < n; i++) {
        int k = 0;
        while (item[i].value < lowest && k < nlocal && !(local[k].kind == item[i].kind && st_same(item[i].name, local[k].name))) {
            k++;
        }
        if (item[i].value < lowest && k < nlocal) {
            local[k].name = "";
            for (int b = 0; b < 4; b++) {
                item[i].at[b] = (uint8_t) (local[k].value >> 8 * b);
            }
        }
        good &= item[i].value >= lowest || k < nlocal || st_without_address(item[i].name);
    }
    free(item);
    free(local);
    return good;
}

#endif
