#ifndef NUBLOCKS_H
#define NUBLOCKS_H

#include "nu2.h"

/* Our names for the two private records and their limits. */
#define NUFILE_BLOCK_COUNT 1024
#define NUFILE_BLOCK_ALIGN 16
#define NUFILE_FILL_BYTE 0xfe

typedef struct {
    NUIFFHDR hdr;
    int pos;
} NuFileBlock;

typedef struct {
    void *address;
    int pos;
} NuFileAddress;

/* Decode the four tag bytes in file order for both block diagnostics. */
#define NUFILE_TAG_BYTES(id) (unsigned char)(id), (unsigned char)((id) >> 8), \
                             (unsigned char)((id) >> 16), (unsigned char)((id) >> 24)

#endif
