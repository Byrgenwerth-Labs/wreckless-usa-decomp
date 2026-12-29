#ifndef NUFILE_H
#define NUFILE_H

#include "nu2.h"
#include "nudat.h"
#include "nublocks.h"

/* Constants and macros named here are ours. */
#define NUFILE_TAG_SIZE 4
#define NUFILE_ON_DISC(device) ((device) == NUFILE_CD || (device) == NUFILE_DVD)
#define NUFILE_SOURCE "..\\nu2.ps2\\nucore\\nufile.c"
#define NUFILE_MEM_BASE 0x400
#define NUFILE_DAT_BASE 0x800
#define NUFILE_SECTOR_SIZE 2048
#define NUFILE_PATH_SIZE 256
#define NU_MODULE_TRIES 4
#define NUFILE_CD 1
#define NUFILE_DVD 3
#define NUFILE_GET_STATUS 1
#define NUFILE_MAX_FILES 16
#define NUFILE_MAX_MEMFILES 20
#define NUFILE_BUFFERS 4
#define NUFILE_BUFFER_SIZE 65536
#define NUFILE_TEXT_SIZE 1024
#define NUFILE_NAME_LIMIT 8
#define NUFILE_HOST "host0:"
#define NUFILE_DISC "cdrom0:\\"
#define NUFILE_VERSION ";1"
#define NUFILE_IOP_PREFIX "IOPRP"

/* Our names for the PS2 file flags, disc operations and module errors. */
enum {
    NU_SWAP_STOP, NU_SWAP_SYNC, NU_SWAP_OPEN, NU_SWAP_CHECK, NU_SWAP_WAIT, NU_SWAP_DONE
};
enum {
    NU_OPEN_READ = 1, NU_OPEN_WRITE = 2, NU_OPEN_RDWR = 3,
    NU_OPEN_APPEND = 0x100, NU_OPEN_CREATE = 0x200,
    NU_OPEN_TRUNC = 0x400, NU_OPEN_NOWAIT = 0x8000,
    NU_TRAY_OPEN = 0, NU_TRAY_CHECK = 2, NU_DISC_READY = 2,
    NU_MEDIA_CD = 1, NU_MEDIA_DVD = 2,
    NU_MODULE_BIND = 0x10000, NU_MODULE_RPC = 0x10001, NU_MODULE_VERSION = 0x10004
};

/* Our names for memory files and the shared disc buffer pool. */
typedef struct {
    char *start, *end, *pos;
    NUFILEMODE mode;
    int used;
} NuMemFile;

typedef struct NuFileInfo {
    int fd, pos, devicePos, size;
    int bufferStart, bufferSize, buffered;
    struct NuFileBuffer *buffer;
} NuFileInfo;

typedef struct NuFileBuffer {
    NuFileInfo *owner;
    int time;
    char data[NUFILE_BUFFER_SIZE];
} NuFileBuffer;

extern int nufile_buffering_enabled, nufile_try_packed, nufile_validate_name;

char *strncpy(char *dst, const char *src, size_t n);
int sceOpen(const char *name, int flags);
int sceClose(int fd);
int sceRead(int fd, void *data, int size);
int sceWrite(int fd, const void *data, int size);
int sceLseek(int fd, int offset, int origin);
int sceIoctl(int fd, int cmd, void *arg);
int sceCdSync(int mode);
int sceCdStop(void);
int sceCdTrayReq(int mode, unsigned int *changed);
int sceCdDiskReady(int mode);
int sceCdMmode(int mode);
int sceCdInit(int mode);
void sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifLoadModule(const char *name, int arglen, const char *args);

/* Query the device only for physical files. */
static inline NUFILESTATUS NuPollFile(NUFILE file)
{
    NUFILESTATUS status;

    if (file < NUFILE_MEM_BASE) {
        sceIoctl(file - 1, NUFILE_GET_STATUS, &status);
        return status;
    }
    return NUFILE_COMPLETED;
}

#endif
