#include "nu2.h"

unsigned char *randtab_base = NULL;
unsigned char *randtab_ptr = NULL;
int rtsize;
int rtlimit;

/* Frees the random table buffer if allocated and clears randtab_base. */
void CloseRandomTable(void)
{
    if (randtab_base != NULL) {
        NuMemFreeFn(randtab_base, "..\\nu2.ps2\\gamelib\\randtab.c", 35);
    }
    randtab_base = NULL;
}

/* Allocates and loads a random table file, storing its size and wrap limit. */
void InitRandomTable(char *filename, int size, int limit)
{
    if (randtab_base != NULL) {
        CloseRandomTable();
    }
    rtsize = size;
    rtlimit = limit;
    randtab_base = NuMemAllocFn(size, "..\\nu2.ps2\\gamelib\\randtab.c", 48);
    NuFileLoadBuffer(filename, randtab_base, rtsize);
    randtab_ptr = randtab_base;
}

/* Wraps randtab_ptr back by rtlimit when it advances past randtab_base + rtlimit. */
void CheckRandomTable(void)
{
    if (randtab_ptr > randtab_base + rtlimit) {
        randtab_ptr -= rtlimit;
    }
}
