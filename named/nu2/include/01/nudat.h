#ifndef NUDAT_H
#define NUDAT_H

#include "nu2.h"

/* Our names for DAT handle records and constants. The member at 0x10 is
 * unused here. Its interpretation as a cursor is a guess. */
typedef struct {
    NUDATHDR *dat;
    int foffset;
    int flen;
    int uplen;
    int pos;
    int used;
    int ppack : 1;
} NuDatFile;

/* Our name for the first two words of a DAT file. */
typedef struct {
    int offset;
    int size;
} NuDatIndex;

#define NUDAT_MAX_FILES 20
#define NUDAT_PACK_MARGIN 256
#define NUDAT_DMA_MASK 63
#define NUDAT_READ_RETRIES 0xff

int sceCdRead(unsigned int lsn, unsigned int sectors, void *buffer, sceCdRMode *mode);
int sceCdSearchFile(sceCdlFILE *file, const char *name);

#endif
