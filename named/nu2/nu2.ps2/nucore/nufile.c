#include "nufile.h"

static int fmode[NUFILE_MODE_CNT] = {
    NU_OPEN_READ, NU_OPEN_WRITE | NU_OPEN_CREATE | NU_OPEN_TRUNC,
    NU_OPEN_RDWR | NU_OPEN_APPEND, NU_OPEN_READ | NU_OPEN_NOWAIT
};
static int forig[NUFILE_SEEK_CNT] = {
    NUFILE_SEEK_START, NUFILE_SEEK_CURRENT, NUFILE_SEEK_END
};
static int blkcnt = 1;
static int wblkcnt = 1;
static int iff_padsize = NUFILE_BLOCK_ALIGN;
static char *filesys_root[] = { NUFILE_HOST, NUFILE_DISC, NUFILE_HOST, NUFILE_DISC };
static NUDATHDR *curr_dat = NULL;
static char working_dir[NUFILE_PATH_SIZE] = "";
static char working_sysdir[NUFILE_PATH_SIZE] = "sys\\";
static char working_dlldir[NUFILE_PATH_SIZE] = "";
static char *iop_image_name = "IOPRP250.IMG";
static int nufile_deviceid = 0;
static int file_time_count = 0;

int nufile_buffering_enabled = 0;
int nufile_try_packed = 1;
int nufile_validate_name = 0;

static NuFileBlock nufile_blkinfo[NUFILE_BLOCK_COUNT];
static NuFileBlock nufile_wblkinfo[NUFILE_BLOCK_COUNT];
static NuMemFile memfiles[NUFILE_MAX_MEMFILES];
static NuDatFile datfiles[NUDAT_MAX_FILES];
static NuFileInfo file_info[NUFILE_MAX_FILES];
static NuFileBuffer file_buff[NUFILE_BUFFERS];

static int NuDatFileFindTree(NUDATHDR *dat, char *name);

/* The private helper names are ours. The early callers inline file dispatch.
 * The public copies appear later, in the order recorded by the executable. */

/* Get the current cursor in memory or in a DAT member. */
static inline int NuTellMemFile(NUFILE file)
{
    if (file >= NUFILE_DAT_BASE)
        return NuDatFilePos(file);
    file -= NUFILE_MEM_BASE;
    return memfiles[file].pos - memfiles[file].start;
}

/* Retry a failed request for the device position. */
static inline int NuDevicePos(int fd)
{
    int pos;

    while ((pos = sceLseek(fd, 0, NUFILE_SEEK_CURRENT)) < 0)
        NuDebugMsgProlog(NUFILE_SOURCE, 1109)("NuFilePos - seek failed %d - retrying", pos);
    return pos;
}

/* Account for buffered reads and retry failed position requests. */
static inline int NuTellFile(NUFILE file)
{
    NuFileInfo *info;

    if (file >= NUFILE_MEM_BASE)
        return NuTellMemFile(file);
    file--;
    info = &file_info[file];
    if (info->buffered)
        return info->pos;
    return NuDevicePos(file);
}

/* Convert the one-based handle to a descriptor before writing. */
static inline int NuWriteFile(NUFILE file, void *buffer, int size)
{
    file--;
    return sceWrite(file, buffer, size);
}

/* Write an integer in native byte order. */
static inline int NuWriteFileInt(NUFILE file, int value)
{
    return NuWriteFile(file, &value, sizeof(value));
}

/* Return the distance from the first to the last accessible byte. */
static inline int NuMemFileLength(NUFILE file)
{
    file -= NUFILE_MEM_BASE;
    return memfiles[file].end - memfiles[file].start;
}

/* Read the size from the appropriate file table. */
static inline int NuOpenFileLength(NUFILE file)
{
    if (file >= NUFILE_DAT_BASE)
        return NuDatFileOpenSize(file);
    if (file >= NUFILE_MEM_BASE)
        return NuMemFileLength(file);
    file--;
    return file_info[file].size;
}

/* Copy an available range and advance the memory file. */
static inline int NuCopyMemRange(int slot, void *buffer, int size)
{
    if (size) {
        memcpy(buffer, memfiles[slot].pos, size);
        memfiles[slot].pos += size;
    }
    return size;
}

/* Bound the read by the inclusive end address before moving the cursor. */
static inline int NuReadMemFile(NUFILE file, void *buffer, int size)
{
    int remaining;

    if (file >= NUFILE_DAT_BASE)
        return NuDatFileRead(file, buffer, size);
    file -= NUFILE_MEM_BASE;
    remaining = memfiles[file].end - memfiles[file].pos + 1;
    if (size > remaining)
        size = remaining;
    return NuCopyMemRange(file, buffer, size);
}

/* Seek relative to the first byte, current byte or last byte. */
static inline int NuSeekMemSlot(int slot, int offset, int origin)
{
    switch (origin) {
    default:
    case NUFILE_SEEK_START:
        memfiles[slot].pos = memfiles[slot].start + offset;
        break;
    case NUFILE_SEEK_CURRENT:
        memfiles[slot].pos += offset;
        break;
    case NUFILE_SEEK_END:
        memfiles[slot].pos = memfiles[slot].end - offset;
        break;
    }
    return memfiles[slot].pos - memfiles[slot].start;
}

/* Find the character following the last delimiter, or use the entire path. */
static inline char *NuPathAfter(char *path, int delimiter)
{
    char *p = strrchr(path, delimiter);

    if (p)
        p++;
    else
        p = path;
    return p;
}

/* Uppercase the path and optionally check separators and the base name length. */
static void UpCase(char *path, int validate)
{
    int i, start = 0, dot = -1;
    unsigned char *name = (unsigned char *)path;

    for (i = 0; name[i]; i++) {
        if (validate) {
            if (name[i] == '/')
                NuErrorProlog(NUFILE_SOURCE, 434)("File names or paths must not contain '/', use '\\' instead (%s)", path);
            if (name[i] == '\\')
                start = i + 1;
            if (name[i] == '.')
                dot = i;
        }
        if (name[i] >= 'a' && name[i] <= 'z')
            name[i] += 'A' - 'a';
    }
    if (validate) {
        if (dot >= 0) {
            if (dot - start > NUFILE_NAME_LIMIT)
                NuErrorProlog(NUFILE_SOURCE, 449)("File name must not be longer than 8.3 characters (%s)", path);
        } else {
            if (i - start > NUFILE_NAME_LIMIT)
                NuErrorProlog(NUFILE_SOURCE, 453)("File name must not be longer than 8.3 characters(%s)", path);
        }
    }
}

/* Advance one step of the disc swap, returning -1 on failure and 2 on completion. */
int SwapDisk(void)
{
    static int status = NU_SWAP_STOP;
    unsigned int changed = 0;

    if (status == NU_SWAP_STOP) {
        if (!sceCdStop()) {
            status = NU_SWAP_STOP;
            return -1;
        }
        status = NU_SWAP_SYNC;
        return 0;
    } else if (status == NU_SWAP_SYNC) {
        changed = sceCdSync(1);
        if (!changed)
            status++;
    } else if (status == NU_SWAP_OPEN) {
        if (!sceCdTrayReq(NU_TRAY_OPEN, NULL)) {
            status = NU_SWAP_STOP;
            return -1;
        }
        status++;
        return 0;
    } else if (status == NU_SWAP_CHECK) {
        if (!sceCdTrayReq(NU_TRAY_CHECK, &changed)) {
            status = NU_SWAP_STOP;
            return -1;
        }
        if (changed == 1) {
            status++;
            return 1;
        }
    } else if (status == NU_SWAP_WAIT) {
        if (sceCdDiskReady(1) == NU_DISC_READY)
            status++;
        return 1;
    } else if (status == NU_SWAP_DONE) {
        status = NU_SWAP_STOP;
        return 2;
    }
    return 0;
}

/* Select the device, optionally swap the disc and restart the IOP, then clear file slots. */
void NuFileInitEx(int device, int reboot, int swap)
{
    char path[NUFILE_PATH_SIZE];
    int state;

    nufile_deviceid = device;
    if (NUFILE_ON_DISC(nufile_deviceid)) {
        sceSifInitRpc(0);
        sceCdInit(0);
        if (swap) {
            sceFsReset();
            sceCdDiskReady(0);
            do {
                state = SwapDisk();
            } while (state == 0 || state == 1);
        }
        if (reboot) {
            if (nufile_deviceid == NUFILE_CD)
                sceCdMmode(NU_MEDIA_CD);
            else
                sceCdMmode(NU_MEDIA_DVD);
            sceFsReset();
            sceCdDiskReady(0);
            NuStrCpy(path, filesys_root[nufile_deviceid]);
            NuStrCat(path, working_sysdir);
            NuStrCat(path, iop_image_name);
            UpCase(path + strlen(filesys_root[nufile_deviceid]), 0);
            strcat(path, NUFILE_VERSION);
            while (!sceSifRebootIop(path))
                ;
            while (!sceSifSyncIop())
                ;
            sceSifInitRpc(0);
            sceCdInit(0);
        }
        if (nufile_deviceid == NUFILE_CD)
            sceCdMmode(NU_MEDIA_CD);
        else
            sceCdMmode(NU_MEDIA_DVD);
        sceFsReset();
        sceCdDiskReady(0);
    }
    memset(memfiles, 0, sizeof(memfiles));
    memset(datfiles, 0, sizeof(datfiles));
}

/* Initialize the file system with an IOP restart and no disc swap. */
void NuFileInit(int device)
{
    NuFileInitEx(device, 1, 0);
}

/* Try the system directory twice before falling back to the SDK module paths. */
int NuFileSifLoadModule(char *name, int arglen, char *args)
{
    char path[NUFILE_PATH_SIZE];
    int attempt, result;

    for (attempt = 0; attempt < NU_MODULE_TRIES; attempt++) {
        switch (attempt) {
        case 0:
        case 1:
            NuStrCpy(path, filesys_root[nufile_deviceid]);
            NuStrCat(path, working_sysdir);
            NuStrCat(path, name);
            if (NUFILE_ON_DISC(nufile_deviceid)) {
                UpCase(path + strlen(filesys_root[nufile_deviceid]), 0);
                strcat(path, NUFILE_VERSION);
            }
            break;
        case 2:
            NuStrCpy(path, "/usr/local/sce/iop/modules/");
            NuStrCat(path, name);
            break;
        case 3:
            NuStrCpy(path, "host0:/usr/local/sce/iop/modules/");
            NuStrCat(path, name);
            break;
        }
        result = sceSifLoadModule(path, arglen, args);
        if (result >= 0) {
            NuDebugMsgProlog(NUFILE_SOURCE, 651)("Successfully loaded IRX Module: %s", path);
            break;
        }
        NuDebugMsgProlog(NUFILE_SOURCE, 655)("Unable to load SIF module \"%s\" on try %d because;", path, attempt);
        switch (-result) {
        case NU_MODULE_BIND:
            NuDebugMsgProlog(NUFILE_SOURCE, 659)("Binding the IOP module failed");
            break;
        case NU_MODULE_VERSION:
            NuDebugMsgProlog(NUFILE_SOURCE, 663)("The IOP module version does not match");
            break;
        case NU_MODULE_RPC:
            NuDebugMsgProlog(NUFILE_SOURCE, 667)("RPC to the IOP mailed");
            break;
        default:
            NuDebugMsgProlog(NUFILE_SOURCE, 671)("Unknown error code %d", result);
            break;
        }
    }
    return result;
}

/* Build the device-qualified working path. */
void NuFileGetCurrentPath(char *path)
{
    strcpy(path, filesys_root[nufile_deviceid]);
    strcat(path, working_dir);
    UpCase(path + NuStrLen(filesys_root[nufile_deviceid]), nufile_validate_name);
}

/* Set the working directory and append a separator to nonempty names. */
void NuFileSetCurrentDirectory(char *dir)
{
    char *separator = "\\";

    if (*dir) {
        strcpy(working_dir, dir);
        NuStrCat(working_dir, separator);
    } else {
        working_dir[0] = 0;
    }
}

/* Build the device-qualified system path. */
void NuFileGetCurrentSysPath(char *path)
{
    strcpy(path, filesys_root[nufile_deviceid]);
    strcat(path, working_sysdir);
    UpCase(path + NuStrLen(filesys_root[nufile_deviceid]), nufile_validate_name);
}

/* Set the system directory, deriving the default from the IOP image version. */
void NuFileSetCurrentSysDirectory(char *dir)
{
    char *separator = "\\";

    if (*dir) {
        strcpy(working_sysdir, dir);
        NuStrCat(working_sysdir, separator);
    } else {
        char *version = iop_image_name + sizeof(NUFILE_IOP_PREFIX) - 1;
        char *p;

        strcpy(working_sysdir, "sys");
        p = working_sysdir + strlen(working_sysdir);
        while (*version != '.')
            *p++ = *version++;
        *p++ = '\\';
        *p = 0;
    }
    UpCase(working_sysdir, 0);
}

/* Build the device-qualified DLL path. */
void NuFileGetCurrentDllPath(char *path)
{
    strcpy(path, filesys_root[nufile_deviceid]);
    strcat(path, working_dlldir);
    UpCase(path + NuStrLen(filesys_root[nufile_deviceid]), nufile_validate_name);
}

/* Set the DLL directory and append a separator to nonempty names. */
void NuFileSetCurrentDllDirectory(char *dir)
{
    char *separator = "\\";

    if (*dir) {
        strcpy(working_dlldir, dir);
        NuStrCat(working_dlldir, separator);
    } else {
        working_dlldir[0] = 0;
    }
}

/* Resolve the directory tag, open the device file and record its size. */
NUFILE NuFileOpen(char *name, NUFILEMODE mode)
{
    char path[NUFILE_PATH_SIZE];
    int fd, size;

    if (curr_dat)
        return NuDatFileOpen(curr_dat, name, mode);

    if (mode != NUFILE_WRITE && mode != NUFILE_APPEND) {
        strcpy(path, filesys_root[nufile_deviceid]);
        if (*name == '@') {
            if (name[1] == 's' && name[2] == 'y' && name[3] == 's') {
                strcat(path, working_sysdir);
                name += NUFILE_TAG_SIZE;
            } else if (name[1] == 'd' && name[2] == 'l' && name[3] == 'l') {
                strcat(path, working_dlldir);
                name += NUFILE_TAG_SIZE;
            } else if (name[1] == 'l' && name[2] == 'o' && name[3] == 'c') {
                name += NUFILE_TAG_SIZE;
            } else {
                NuDebugMsgProlog(NUFILE_SOURCE, 847)("Invalid @path for file open \"%s\"", name);
                return 0;
            }
        } else {
            strcat(path, working_dir);
        }
    } else {
        strcpy(path, NUFILE_HOST);
        strcat(path, working_dir);
    }
    strcat(path, name);
    UpCase(path + strlen(filesys_root[nufile_deviceid]), nufile_validate_name);
    if (NUFILE_ON_DISC(nufile_deviceid) && mode != NUFILE_WRITE && mode != NUFILE_APPEND)
        strcat(path, NUFILE_VERSION);
    fd = sceOpen(path, fmode[mode]);
    if (fd < 0) {
        NuDebugMsgProlog(NUFILE_SOURCE, 870)("!!!!!!!!!!!!!!!!!!! opening file %s failed!!!!!!!!!!!!!!!!!!!!1", path);
        return 0;
    }
    NuDebugMsgProlog(NUFILE_SOURCE, 873)("opening file %s ok!(%d)", path, fd + 1);
    memset(&file_info[fd], 0, sizeof(file_info[fd]));
    file_info[fd].fd = fd;
    if (mode != NUFILE_WRITE) {
        do {
            size = NuFileSeek(fd + 1, 0, NUFILE_SEEK_END);
            if (size < 0)
                NuDebugMsgProlog(NUFILE_SOURCE, 883)("NuFileOpen - size seek failed - retrying");
        } while (size < 0);
        file_info[fd].size = size;
        if (mode == NUFILE_READ_NOWAIT)
            while (NuFileStatus(fd + 1) != NUFILE_COMPLETED)
                ;
        do {
            size = NuFileSeek(fd + 1, 0, NUFILE_SEEK_START);
            if (size < 0)
                NuDebugMsgProlog(NUFILE_SOURCE, 894)("NuFileOpen - size seek restore failed - retrying");
        } while (size < 0);
        if (mode == NUFILE_READ_NOWAIT)
            while (NuFileStatus(fd + 1) != NUFILE_COMPLETED)
                ;
    } else {
        file_info[fd].size = 0;
    }
    if (mode == NUFILE_READ)
        file_info[fd].buffered = nufile_buffering_enabled;
    return fd + 1;
}

/* Close the file and detach its read buffer. Retry failed device closes. */
void NuFileClose(NUFILE file)
{
    NuFileInfo *info;

    NuDebugMsgProlog(NUFILE_SOURCE, 917)("closing file (%d)", file);
    if (file >= NUFILE_MEM_BASE) {
        NuMemFileClose(file);
        return;
    }
    file--;
    while (sceClose(file) < 0) {
        NuDebugMsgProlog(NUFILE_SOURCE, 924)("NuFileClose - close failed, retrying");
        NuErrorProlog(NUFILE_SOURCE, 925)("NuFileClose - close failed, retrying");
    }
    info = &file_info[file];
    if (info->buffer)
        info->buffer->owner = NULL;
    memset(info, 0, sizeof(*info));
}

/* Reassign the oldest buffer, rereading the last window for a displaced file. */
static void AquireFileBuffer(NuFileInfo *info)
{
    int i, oldest = 0, time = file_time_count;
    NuFileBuffer *buffer;

    for (i = 0; i < NUFILE_BUFFERS; i++) {
        if (file_buff[i].time < time) {
            time = file_buff[i].time;
            oldest = i;
        }
    }
    buffer = &file_buff[oldest];
    if (buffer->owner)
        buffer->owner->buffer = NULL;
    buffer->owner = info;
    buffer->time = file_time_count++;
    info->buffer = buffer;
    if (info->bufferSize) {
        sceLseek(info->fd, -info->bufferSize, NUFILE_SEEK_CURRENT);
        sceRead(info->fd, buffer->data, info->bufferSize);
    }
}

/* Release the memory file slot or pass the handle on to the DAT reader. */
void NuMemFileClose(NUFILE file)
{
    if (file >= NUFILE_DAT_BASE)
        NuDatFileClose(file);
    else {
        file -= NUFILE_MEM_BASE;
        memfiles[file].used = 0;
    }
}

/* Move the logical position or seek directly for unbuffered files. */
int NuFileSeek(NUFILE file, int offset, int origin)
{
    NuFileInfo *info;

    if (file >= NUFILE_MEM_BASE) {
        if (file >= NUFILE_DAT_BASE)
            return NuDatFileSeek(file, offset, origin);
        file -= NUFILE_MEM_BASE;
        return NuSeekMemSlot(file, offset, origin);
    }
    file--;
    info = &file_info[file];
    if (info->buffered) {
        switch (origin) {
        default:
        case NUFILE_SEEK_START:
            info->pos = offset;
            break;
        case NUFILE_SEEK_CURRENT:
            info->pos += offset;
            break;
        case NUFILE_SEEK_END:
            info->pos = info->size - offset;
            break;
        }
        return info->pos;
    }
    return sceLseek(file, offset, forig[origin]);
}

/* Query the archive index or seek to the end of an unbuffered file. */
int NuFileSize(char *name)
{
    int oldBuffering = nufile_buffering_enabled;
    int index, size;
    NUFILE file;

    nufile_buffering_enabled = 0;
    if (curr_dat) {
        index = NuDatFileFindTree(curr_dat, name);
        /* The original tests for nonzero and returns before restoring buffering. */
        if (index)
            return curr_dat->finfo[index].uplen;
    }
    size = -1;
    if (name && *name) {
        file = NuFileOpen(name, NUFILE_READ);
        if (file) {
            while (NuFileSeek(file, 0, NUFILE_SEEK_END) < 0)
                ;
            size = NuTellFile(file);
            NuFileClose(file);
        }
    }
    nufile_buffering_enabled = oldBuffering;
    return size;
}

/* Allocate and read a whole file with buffering temporarily disabled. */
void *NuFileLoad(char *name)
{
    int oldBuffering = nufile_buffering_enabled;
    void *data = NULL;
    NUFILE file;
    int size;

    nufile_buffering_enabled = 0;
    file = NuFileOpen(name, NUFILE_READ);
    if (file) {
        size = NuOpenFileLength(file);
        if (size > 0) {
            data = NuMemAllocFn(size, NUFILE_SOURCE, 1197);
            if (data)
                NuFileRead(file, data, size);
        }
        NuFileClose(file);
    }
    nufile_buffering_enabled = oldBuffering;
    return data;
}

/* Load a DAT member, packed file or raw file into the caller's buffer. */
int NuFileLoadBuffer(char *name, void *buffer, int size)
{
    int length = 0;
    NUFILE file;

    if (curr_dat)
        length = NuDatFileLoadBuffer(curr_dat, name, buffer, size);
    if (!length) {
        file = NuFileOpen(name, NUFILE_READ);
        if (file) {
            if (nufile_try_packed) {
                length = NuPPLoadBuffer(file, buffer, size);
            } else {
                length = NuOpenFileLength(file);
                if (length <= size && length) {
                    while (NuFileRead(file, buffer, length) < 0) {
                        NuDebugMsgProlog(NUFILE_SOURCE, 1248)("NuFileLoadBuffer - recoverable read failure - retrying");
                        while (NuFileSeek(file, 0, NUFILE_SEEK_START) < 0)
                            NuDebugMsgProlog(NUFILE_SOURCE, 1250)("NuFileLoadBuffer - recoverable seek failure - retrying");
                    }
                    /* The raw read path closes the same handle twice. */
                    NuFileClose(file);
                }
            }
            NuFileClose(file);
        }
    }
    if (length)
        NuDebugMsgProlog(NUFILE_SOURCE, 1262)("NuFileLoadBuffer \"%s\" to %08x size %08x", name, buffer, length);
    return length;
}

/* Read through the memory, archive or device backend, refilling a shared buffer as needed. */
int NuFileRead(NUFILE file, void *buffer, int size)
{
    NuFileInfo *info;
    char *dst;
    int offset, count, total;

    if (file >= NUFILE_MEM_BASE)
        return NuReadMemFile(file, buffer, size);
    file--;
    info = &file_info[file];
    if (info->buffered) {
        if (!info->buffer)
            AquireFileBuffer(info);
        dst = buffer;
        total = 0;
        while (size > 0) {
            if (info->pos >= info->size)
                return total;
            if (info->pos < info->bufferStart || info->pos >= info->bufferStart + info->bufferSize) {
                if (info->pos != info->devicePos) {
                    sceLseek(info->fd, info->pos, NUFILE_SEEK_START);
                    info->devicePos = info->pos;
                }
                info->bufferSize = sceRead(info->fd, info->buffer->data, NUFILE_BUFFER_SIZE);
                info->bufferStart = info->devicePos;
                info->devicePos += info->bufferSize;
            }
            offset = info->pos - info->bufferStart;
            count = MIN(size, info->bufferSize - offset);
            if (count)
                memcpy(dst, info->buffer->data + offset, count);
            info->pos += count;
            total += count;
            size -= count;
            dst += count;
        }
        return total;
    }
    return sceRead(file, buffer, size);
}

/* Format text and write the length of the original format string. */
int NuFileWriteStringV(NUFILE file, char *format, ...)
{
    va_list args;
    char text[NUFILE_TEXT_SIZE];

    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    return NuWriteFile(file, text, strlen(format));
}

/* Enter a nested block, returning zero at the enclosing block's end. */
int NuFileBeginBlkRead(NUFILE file, int expected)
{
    int index = blkcnt++;
    int pos = NuTellFile(file);

    if (index > 1 && pos >= nufile_blkinfo[index - 1].pos + nufile_blkinfo[index - 1].hdr.size) {
        blkcnt--;
        return 0;
    }
    nufile_blkinfo[index].pos = NuTellFile(file);
    NuFileRead(file, &nufile_blkinfo[index].hdr, sizeof(NUIFFHDR));
    if (nufile_blkinfo[index].hdr.size < 0)
        nufile_blkinfo[index].hdr.size = -nufile_blkinfo[index].hdr.size;
    if (expected && expected != nufile_blkinfo[index].hdr.blk)
        NuErrorProlog(NUFILE_SOURCE, 1488)("NuFileBeginBlkRead : Block header mismatch!");
    return nufile_blkinfo[index].hdr.blk;
}

/* Pop the read block and seek to its end if the cursor is elsewhere. */
void NuFileEndBlkRead(NUFILE file)
{
    int index = --blkcnt;
    int pos = NuTellFile(file);

    if (pos != nufile_blkinfo[index].pos + nufile_blkinfo[index].hdr.size) {
        if (pos > nufile_blkinfo[index].pos + nufile_blkinfo[index].hdr.size)
            NuDebugMsgProlog(NUFILE_SOURCE, 1517)("NuFileendBlockRead : read past end of block");
        NuFileSeek(file, nufile_blkinfo[index].pos + nufile_blkinfo[index].hdr.size, NUFILE_SEEK_START);
    }
}

/* Save the block start and reserve the size field with a second copy of the ID. */
void NuFileBeginBlkWrite(NUFILE file, int id, int negativeSize)
{
    int index = wblkcnt++;

    nufile_wblkinfo[index].pos = NuTellFile(file);
    nufile_wblkinfo[index].hdr.blk = id;
    if (negativeSize == 1)
        nufile_wblkinfo[index].hdr.size = -1;
    else
        nufile_wblkinfo[index].hdr.size = 1;

    NuWriteFileInt(file, id);
    NuWriteFileInt(file, id);
    NuDebugMsgProlog(NUFILE_SOURCE, 1545)("NuFileBeginBlkWrite : writing block... (id %c%c%c%c)",
                                         NUFILE_TAG_BYTES(nufile_wblkinfo[index].hdr.blk));
}

/* Pad the block, patch its signed size and resume at the padded end. */
void NuFileEndBlkWrite(NUFILE file)
{
    int index = --wblkcnt;
    int pad = 0;
    int pos = NuTellFile(file);
    int size = pos - nufile_wblkinfo[index].pos;
    int extra = iff_padsize - size % iff_padsize;

    if (extra != iff_padsize) {
        size += extra;
        pos += extra;
        /* The original can read beyond this one zero word for larger pads. */
        NuWriteFile(file, &pad, extra);
    }
    if (nufile_wblkinfo[index].hdr.size < 0)
        size = -size;
    NuFileSeek(file, nufile_wblkinfo[index].pos + sizeof(int), NUFILE_SEEK_START);
    NuWriteFile(file, &size, sizeof(size));
    NuFileSeek(file, pos, NUFILE_SEEK_START);
    /* The original omits the final size argument. */
    NuDebugMsgProlog(NUFILE_SOURCE, 1577)("NuFileEndBlkWrite : ...close block (id %c%c%c%c, size %d)",
                                         NUFILE_TAG_BYTES(nufile_wblkinfo[index].hdr.blk));
}

static int MAX_FILE_ADDRESS = 0;
static NuFileAddress *addr_ref = NULL;
static NuFileAddress *addr_pos = NULL;
static int ref_count;
static int pos_count;

/* Reserve a zero offset and remember where to patch a non-null reference. */
void NuFileWriteAddress(NUFILE file, void *address)
{
    static int pad = 0;

    if (address) {
        if (ref_count >= MAX_FILE_ADDRESS)
            NuErrorProlog(NUFILE_SOURCE, 1747)("NuFileWriteAddress:- Need to expand MAX_FILE_ADDRESS");
        addr_ref[ref_count].address = address;
        addr_ref[ref_count].pos = NuTellFile(file);
        ref_count++;
    }
    NuWriteFile(file, &pad, sizeof(pad));
}

/* Add or update the current file position for a target address. */
void NuFileSetAddress(NUFILE file, void *address)
{
    int index;

    if (address) {
        for (index = 0; index < pos_count; index++) {
            if (addr_pos[index].address == address)
                break;
        }
        if (index >= MAX_FILE_ADDRESS)
            NuErrorProlog(NUFILE_SOURCE, 1768)("NuFileSetAddress:- Need to expand MAX_FILE_ADDRESS");
        if (index == pos_count)
            pos_count++;
        addr_pos[index].address = address;
        addr_pos[index].pos = NuTellFile(file);
    }
}

/* Write fill bytes until all the position bits selected by mask are zero. */
int NuFileAlign(NUFILE file, int mask)
{
    unsigned char pad = NUFILE_FILL_BYTE;
    int count = 0;
    int pos = NuTellFile(file);

    while (pos & mask) {
        NuWriteFile(file, &pad, sizeof(pad));
        pos++;
        count++;
    }
    return count;
}

/* Read a member by sector. Return -1 if the rounded transfer would overrun the buffer. */
int NuDatFileLoadBufferLSN(NUDATHDR *dat, char *name, void *buffer, int size)
{
    static sceCdRMode rmode = { NUDAT_READ_RETRIES, 0, 0, 0 }; /* Retry count, spindle, data pattern, pad. */
    int index, offset, packed, length, skip;
    unsigned char *source;

    if (dat->start_lsn && size >= NUFILE_SECTOR_SIZE && !dat->dfhandle) {
        index = NuDatFileFindTree(dat, name);
        if (index >= 0) {
            offset = dat->finfo[index].foffset;
            sceCdSync(0);
            if (dat->finfo[index].ppack) {
                int bytes;

                packed = dat->finfo[index].flen;
                length = dat->finfo[index].uplen;
                bytes = (packed + NUFILE_SECTOR_SIZE - 1) & ~(NUFILE_SECTOR_SIZE - 1U);
                /* Leave room for in-place expansion and align the input to a DMA boundary. */
                skip = packed - NUDAT_PACK_MARGIN;
                skip = length - skip;
                skip += (-((skip + (int)buffer) & NUDAT_DMA_MASK)) & NUDAT_DMA_MASK;
                source = (unsigned char *)buffer + skip;
                if (bytes + skip > size)
                    return -1;
                NuDebugMsgProlog(NUFILE_SOURCE, 1883)("NuDatFileLoadBuffer - LSN Reading Packed file %s (%d->%d)",
                                                      name, packed, length);
                sceCdRead(dat->start_lsn + offset / NUFILE_SECTOR_SIZE,
                          bytes / NUFILE_SECTOR_SIZE, source, &rmode);
                sceCdSync(0);
                NuPPUnpack(source, buffer);
                return length;
            } else {
                int bytes;

                length = dat->finfo[index].flen;
                bytes = (length + NUFILE_SECTOR_SIZE - 1) & ~(NUFILE_SECTOR_SIZE - 1U);
                if (bytes > size)
                    return -1;
                NuDebugMsgProlog(NUFILE_SOURCE, 1901)("NuDatFileLoadBuffer - LSN Reading file %s (%d)",
                                                      name, length);
                if ((int)buffer & NUDAT_DMA_MASK)
                    NuDebugMsgProlog(NUFILE_SOURCE, 1903)("NuDatFileLoadBuffer - not 64 byte aligned");
                sceCdRead(dat->start_lsn + offset / NUFILE_SECTOR_SIZE,
                          bytes / NUFILE_SECTOR_SIZE, buffer, &rmode);
                sceCdSync(0);
                return length;
            }
        }
    }
    return 0;
}

/* Use direct disc reads when possible, otherwise load through the file handle. */
int NuDatFileLoadBuffer(NUDATHDR *dat, char *name, void *buffer, int size)
{
    NUFILE file;
    int length, packed;
    unsigned char *source;

    if (dat->start_lsn) {
        int result = NuDatFileLoadBufferLSN(dat, name, buffer, size);
        if (result >= 0)
            return result;
        NuDebugMsgProlog(NUFILE_SOURCE, 1932)(
            "NuDatFileLoadBuffer \"%s\"- LSN Buffer Overrun - falling back to HFS", name);
    }

    file = NuDatFileOpen(dat, name, NUFILE_READ);
    if (file) {
        if (dat->openmode == NUFILE_READ_NOWAIT)
            while (NuPollFile(dat->fh) != NUFILE_COMPLETED)
                ;

        if (datfiles[file - NUFILE_DAT_BASE].ppack) {
            length = datfiles[file - NUFILE_DAT_BASE].uplen;
            packed = datfiles[file - NUFILE_DAT_BASE].flen;
            source = (unsigned char *)buffer + (length + NUDAT_PACK_MARGIN);
            source -= packed;
            if (length + NUDAT_PACK_MARGIN <= size && length) {
                while (NuDatFileRead(file, source, packed) < 0) {
                    NuDebugMsgProlog(NUFILE_SOURCE, 1949)(
                        "NuDatFileLoadBuffer - recoverable read error, retrying");
                    while (NuDatFileSeek(file, 0, NUFILE_SEEK_START) < 0)
                        NuDebugMsgProlog(NUFILE_SOURCE, 1952)(
                            "NuDatFileLoadBuffer - recoverable seek error, retrying");
                }
                if (dat->openmode == NUFILE_READ_NOWAIT)
                    while (NuPollFile(dat->fh) != NUFILE_COMPLETED)
                        ;
                NuFileClose(file);
                NuPPUnpack(source, buffer);
                return length;
            }
        } else {
            length = datfiles[file - NUFILE_DAT_BASE].flen;
            if (length <= size && length) {
                while (NuDatFileRead(file, buffer, length) < 0) {
                    NuDebugMsgProlog(NUFILE_SOURCE, 1966)(
                        "NuDatFileLoadBuffer - recoverable read error, retrying");
                    while (NuDatFileSeek(file, 0, NUFILE_SEEK_START) < 0)
                        NuDebugMsgProlog(NUFILE_SOURCE, 1969)(
                            "NuDatFileLoadBuffer - recoverable seek error, retrying");
                }
                if (dat->openmode == NUFILE_READ_NOWAIT)
                    while (NuPollFile(dat->fh) != NUFILE_COMPLETED)
                        ;
                NuFileClose(file);
                return length;
            }
        }
        NuFileClose(file);
    }
    return 0;
}

/* Search the path tree by component. A nonpositive child is a negated file index. */
static int NuDatFileFindTree(NUDATHDR *dat, char *name)
{
    char path[NUFILE_PATH_SIZE];
    char *separator;
    int node;

    if (*name == '@')
        name += NUFILE_TAG_SIZE;
    NuStrCpy(path, name);
    node = dat->filetree[0].childix;
    name = path;
    separator = NuStrStr(name, "\\");
    if (separator)
        *separator = '\0';

    do {
        if (!NuStrICmp(dat->filetree[node].txt, name)) {
            if (!separator) {
                if (dat->filetree[node].childix > 0)
                    return -1;
                return -dat->filetree[node].childix;
            }
            node = dat->filetree[node].childix;
            name = separator + 1;
            separator = NuStrStr(name, "\\");
            if (separator)
                *separator = '\0';
        } else {
            node = dat->filetree[node].sibix;
        }
    } while (node);
    return -1;
}

/* Reserve a free slot and move the archive cursor to the requested file. */
NUFILE NuDatFileOpen(NUDATHDR *dat, char *name, NUFILEMODE mode)
{
    int slot, index, pos;
    NUFILE file;

    if (mode != NUFILE_READ || dat->dfhandle)
        return 0;
    for (slot = 0; slot < NUDAT_MAX_FILES; slot++) {
        if (!datfiles[slot].used) {
            index = NuDatFileFindTree(dat, name);
            if (index >= 0) {
                datfiles[slot].dat = dat;
                datfiles[slot].foffset = dat->finfo[index].foffset;
                datfiles[slot].flen = dat->finfo[index].flen;
                if (!dat->finfo[index].flen)
                    return 0;
                datfiles[slot].uplen = dat->finfo[index].uplen;
                datfiles[slot].ppack = dat->finfo[index].ppack;

                do {
                    pos = NuFileSeek(dat->fh, dat->finfo[index].foffset, NUFILE_SEEK_START);
                    if (pos < 0)
                        NuDebugMsgProlog(NUFILE_SOURCE, 2120)(
                            "NuDatFileOpen - recoverable seek error - retrying");
                } while (pos < 0);

                datfiles[slot].used = 1;
                file = slot + NUFILE_DAT_BASE;
                dat->dfhandle = file;
                NuDebugMsgProlog(NUFILE_SOURCE, 2125)("NuDatFileOpen - opened %s", name);
                return file;
            } else {
                NuDebugMsgProlog(NUFILE_SOURCE, 2129)("NuDatFileOpen - File %s not found in datfile", name);
                return 0;
            }
        }
    }
    return 0;
}

/* Release the archive, its active handle and any internally allocated index. */
void NuDatClose(NUDATHDR *dat)
{
    NuFileClose(dat->fh);
    if (dat->dfhandle)
        datfiles[dat->dfhandle - NUFILE_DAT_BASE].used = 0;
    if (dat->intalloc)
        NuMemFreeFn(dat, NUFILE_SOURCE, 2163);
}

/* Load the archive directory, fix up its name offsets and find its first disc sector. */
NUDATHDR *NuDatOpenEx(char *name, VARIPTR *buffer, int *size, short mode)
{
    NuDatIndex index;
    sceCdlFILE cdfile;
    char path[NUFILE_PATH_SIZE];
    NUFILE file;
    NUDATHDR *dat;
    int *cursor;
    int bytes, i;
    int buffering = nufile_buffering_enabled;

    file = NuFileOpen(name, mode);
    if (file) {
        if (mode == NUFILE_READ_NOWAIT)
            while (NuPollFile(file) != NUFILE_COMPLETED)
                ;
        while (NuFileRead(file, &index, sizeof(index)) < 0) {
            NuDebugMsgProlog(NUFILE_SOURCE, 2250)("NuDatOpenEx - recoverable read error, retrying");
            while (NuFileSeek(file, 0, NUFILE_SEEK_START) < 0)
                NuDebugMsgProlog(NUFILE_SOURCE, 2252)("NuDatOpenEx - recoverable seek error, retrying");
        }
        if (mode == NUFILE_READ_NOWAIT)
            while (NuPollFile(file) != NUFILE_COMPLETED)
                ;
        while (NuFileSeek(file, index.offset, NUFILE_SEEK_START) < 0)
            NuDebugMsgProlog(NUFILE_SOURCE, 2258)("NuDatOpenEx - recoverable seek error, retrying");
        if (mode == NUFILE_READ_NOWAIT)
            while (NuPollFile(file) != NUFILE_COMPLETED)
                ;

        bytes = sizeof(NUDATHDR) + index.size;
        if (buffer) {
            dat = buffer->voidptr;
            buffer->u8 += bytes;
            if (size)
                *size = bytes;
            dat->intalloc = 0;
        } else {
            dat = NuMemAllocFn(bytes, NUFILE_SOURCE, 2271);
            dat->intalloc = 1;
        }

        if (dat) {
            cursor = (int *)(dat + 1);
            while (NuFileRead(file, cursor, index.size) < 0) {
                NuDebugMsgProlog(NUFILE_SOURCE, 2277)("NuDatOpenEx - recoverable read error, retrying");
                while (NuFileSeek(file, index.offset, NUFILE_SEEK_START) < 0)
                    NuDebugMsgProlog(NUFILE_SOURCE, 2279)("NuDatOpenEx - recoverable seek error, retrying");
            }
            if (mode == NUFILE_READ_NOWAIT)
                while (NuPollFile(file) != NUFILE_COMPLETED)
                    ;

            dat->ver = cursor[0];
            dat->nfiles = cursor[1];
            cursor += 2;
            dat->finfo = (NUDATFINFO *)cursor;
            cursor = (int *)(dat->finfo + dat->nfiles);
            dat->treecnt = *cursor++;
            dat->filetree = (NUDFNODE *)cursor;
            cursor = (int *)(dat->filetree + dat->treecnt);
            dat->leafnamesize = *cursor++;
            dat->leafnames = (char *)cursor;
            for (i = 0; i < dat->treecnt; i++)
                dat->filetree[i].txt += (int)cursor;
            dat->filetree[0].txt = NULL;

            dat->fh = file;
            dat->openmode = mode;
            dat->dfhandle = 0;
            if (NUFILE_ON_DISC(nufile_deviceid)) {
                strcpy(path, "\\");
                if (name[0] == '@') {
                    if (name[1] == 's' && name[2] == 'y' && name[3] == 's') {
                        strcat(path, working_sysdir);
                        name += NUFILE_TAG_SIZE;
                    } else if (name[1] == 'd' && name[2] == 'l' && name[3] == 'l') {
                        strcat(path, working_dlldir);
                        name += NUFILE_TAG_SIZE;
                    } else if (name[1] == 'l' && name[2] == 'o' && name[3] == 'c') {
                        name += NUFILE_TAG_SIZE;
                    } else {
                        NuDebugMsgProlog(NUFILE_SOURCE, 2325)("Invalid @path for file open \"%s\"", name);
                        return NULL;
                    }
                } else {
                    strcat(path, working_dir);
                }
                strcat(path, name);
                strcat(path, NUFILE_VERSION);
                UpCase(path, nufile_validate_name);
                sceCdSearchFile(&cdfile, path);
                dat->start_lsn = cdfile.lsn;
            } else {
                dat->start_lsn = 0;
            }
            nufile_buffering_enabled = buffering;
            return dat;
        }
        NuFileClose(file);
    }
    nufile_buffering_enabled = buffering;
    return NULL;
}

/* Return the selected device index. */
int NuFileGetMediaMode(void)
{
    return nufile_deviceid;
}

/* Copy the working directory without the final separator. */
void NuFileGetCurrentDirectory(char *dir)
{
    strcpy(dir, working_dir);
    if (*dir)
        dir[NuStrLen(dir) - 1] = 0;
}

/* Return the stored size for an open file. */
int NuFileOpenSize(NUFILE file)
{
    if (file >= NUFILE_DAT_BASE)
        return NuDatFileOpenSize(file);
    if (file >= NUFILE_MEM_BASE)
        return NuMemFileLength(file);
    file--;
    return file_info[file].size;
}

/* Query completion of a nonblocking operation. */
NUFILESTATUS NuFileStatus(NUFILE file)
{
    return NuPollFile(file);
}

/* Report the logical position of any file handle. */
int NuFilePos(NUFILE file)
{
    NuFileInfo *info;

    if (file >= NUFILE_MEM_BASE)
        return NuTellMemFile(file);
    file--;
    info = &file_info[file];
    if (info->buffered)
        return info->pos;
    return NuDevicePos(file);
}

/* Read one float in native byte order. */
float NuFileReadFloat(NUFILE file)
{
    float value;

    NuFileRead(file, &value, sizeof(value));
    return value;
}

/* Read one int in native byte order. */
int NuFileReadInt(NUFILE file)
{
    int value;

    NuFileRead(file, &value, sizeof(value));
    return value;
}

/* Read one unsigned int in native byte order. */
unsigned int NuFileReadUnsignedInt(NUFILE file)
{
    unsigned int value;

    NuFileRead(file, &value, sizeof(value));
    return value;
}

/* Read one short in native byte order. */
short NuFileReadShort(NUFILE file)
{
    short value;

    NuFileRead(file, &value, sizeof(value));
    return value;
}

/* Read one char in native byte order. */
char NuFileReadChar(NUFILE file)
{
    char value;

    NuFileRead(file, &value, sizeof(value));
    return value;
}

/* Write a byte range through the device descriptor. */
int NuFileWrite(NUFILE file, void *buffer, int size)
{
    return NuWriteFile(file, buffer, size);
}

/* Write one float in native byte order. */
int NuFileWriteFloat(NUFILE file, float value)
{
    return NuWriteFile(file, &value, sizeof(value));
}

/* Write one int in native byte order. */
int NuFileWriteInt(NUFILE file, int value)
{
    return NuWriteFileInt(file, value);
}

/* Write one unsigned int in native byte order. */
int NuFileWriteUnsignedInt(NUFILE file, unsigned int value)
{
    return NuWriteFile(file, &value, sizeof(value));
}

/* Write one short in native byte order. */
int NuFileWriteShort(NUFILE file, short value)
{
    return NuWriteFile(file, &value, sizeof(value));
}

/* Write one char in native byte order. */
int NuFileWriteChar(NUFILE file, char value)
{
    return NuWriteFile(file, &value, sizeof(value));
}

/* Write a string excluding its terminator. */
int NuFileWriteString(NUFILE file, char *text)
{
    return NuWriteFile(file, text, strlen(text));
}

/* Return the size recorded in the current block header. */
int NuFileGetBlkSize(void)
{
    return nufile_blkinfo[blkcnt - 1].hdr.size;
}

/* Append a filename. The original advances past the terminator before copying. */
int NuFileAppendPath(char *dst, char *path, char *name)
{
    char *p;

    strcpy(dst, path);
    p = dst + strlen(dst);
    if (*p++ != '\\')
        *p++ = '\\';
    strcpy(p, name);
    return strlen(dst);
}

/* Copy the directory prefix including its final separator. */
int NuFileExtractPath(char *dst, char *path)
{
    char *name = NuPathAfter(path, '\\');
    int length = name - path;

    strncpy(dst, path, length);
    dst[length] = 0;
    return length;
}

/* Copy the filename including its extension. */
int NuFileExtractFilename(char *dst, char *path)
{
    strcpy(dst, NuPathAfter(path, '\\'));
    return strlen(dst);
}

/* Copy the filename up to the final period. */
int NuFileExtractFile(char *dst, char *path)
{
    char *name = NuPathAfter(path, '\\');
    char *end = strrchr(path, '.');
    int length;

    if (!end)
        end = path + strlen(path);
    length = end - name;
    strncpy(dst, name, length);
    dst[length] = 0;
    return length;
}

/* Copy the extension or the whole input when no period is present. */
int NuFileExtractExt(char *dst, char *path)
{
    strcpy(dst, NuPathAfter(path, '.'));
    return strlen(dst);
}

/* Allocate or reuse the reference and target tables and clear both counts. */
void NuFileInitAddress(int capacity)
{
    if (capacity != MAX_FILE_ADDRESS) {
        if (addr_ref)
            NuMemFreeFn(addr_ref, NUFILE_SOURCE, 1714);
        if (addr_pos)
            NuMemFreeFn(addr_pos, NUFILE_SOURCE, 1715);

        MAX_FILE_ADDRESS = capacity;
        addr_ref = NuMemAllocFn(MAX_FILE_ADDRESS * sizeof(NuFileAddress), NUFILE_SOURCE, 1719);
        addr_pos = NuMemAllocFn(MAX_FILE_ADDRESS * sizeof(NuFileAddress), NUFILE_SOURCE, 1720);
    }
    ref_count = 0;
    pos_count = 0;
}

/* Release the file address tables and reset their capacity. */
void NuFileTidyAddress(void)
{
    if (addr_ref) {
        NuMemFreeFn(addr_ref, NUFILE_SOURCE, 1730);
        addr_ref = NULL;
    }
    if (addr_pos) {
        NuMemFreeFn(addr_pos, NUFILE_SOURCE, 1735);
        addr_pos = NULL;
    }
    MAX_FILE_ADDRESS = 0;
}

/* Patch matching references with relative offsets and return to end of file. */
void NuFilePatchAddress(NUFILE file)
{
    int ref, target, offset;

    for (ref = 0; ref < ref_count; ref++) {
        for (target = 0; target < pos_count; target++) {
            if (addr_ref[ref].address == addr_pos[target].address) {
                offset = addr_pos[target].pos - addr_ref[ref].pos;
                NuFileSeek(file, addr_ref[ref].pos, NUFILE_SEEK_START);
                NuWriteFile(file, &offset, sizeof(offset));
            }
        }
    }
    NuFileSeek(file, 0, NUFILE_SEEK_END);
}

/* Open a nonempty byte array as a read-only file. */
NUFILE NuMemFileOpen(void *data, int size, NUFILEMODE mode)
{
    int i;
    NuMemFile *slot;

    if (size > 0 && mode == NUFILE_READ) {
        slot = memfiles;
        for (i = 0; i < NUFILE_MAX_MEMFILES; i++, slot++) {
            if (!slot->used) {
                slot->start = data;
                slot->end = (char *)data + size - 1;
                slot->pos = data;
                slot->mode = mode;
                slot->used = 1;
                return NUFILE_MEM_BASE + i;
            }
        }
    }
    return 0;
}

/* Return the offset within the memory file or DAT member. */
int NuMemFilePos(NUFILE file)
{
    if (file >= NUFILE_DAT_BASE)
        return NuDatFilePos(file);
    file -= NUFILE_MEM_BASE;
    return memfiles[file].pos - memfiles[file].start;
}

/* Get the current byte address of a memory file. */
void *NuMemFileAddr(NUFILE file)
{
    return memfiles[file - NUFILE_MEM_BASE].pos;
}

/* Read from a memory file or DAT member. */
int NuMemFileRead(NUFILE file, void *buffer, int size)
{
    int remaining;

    if (file >= NUFILE_DAT_BASE)
        return NuDatFileRead(file, buffer, size);
    file -= NUFILE_MEM_BASE;
    remaining = memfiles[file].end - memfiles[file].pos + 1;
    if (size > remaining)
        size = remaining;
    return NuCopyMemRange(file, buffer, size);
}

/* Reposition a memory file or DAT member and return its offset. */
int NuMemFileSeek(NUFILE file, int offset, int origin)
{
    if (file >= NUFILE_DAT_BASE)
        return NuDatFileSeek(file, offset, origin);
    file -= NUFILE_MEM_BASE;
    return NuSeekMemSlot(file, offset, origin);
}

/* Return the archive cursor relative to the beginning of the open member. */
int NuDatFilePos(NUFILE file)
{
    int slot = file - NUFILE_DAT_BASE;
    NuDatFile *member = &datfiles[slot];

    return NuFileSeek(member->dat->fh, 0, NUFILE_SEEK_CURRENT) - member->foffset;
}

/* Read at the archive's current position. */
int NuDatFileRead(NUFILE file, void *buffer, int size)
{
    return NuFileRead(datfiles[file - NUFILE_DAT_BASE].dat->fh, buffer, size);
}

/* Seek in the member. The CURRENT case also passes an absolute archive offset. */
int NuDatFileSeek(NUFILE file, int offset, int origin)
{
    int slot = file - NUFILE_DAT_BASE;
    NuDatFile *member = &datfiles[slot];

    switch (origin) {
    default:
    case NUFILE_SEEK_START:
        return NuFileSeek(member->dat->fh, offset + member->foffset,
                          NUFILE_SEEK_START) - member->foffset;
    case NUFILE_SEEK_CURRENT:
        return NuFileSeek(member->dat->fh, offset, NUFILE_SEEK_START) - member->foffset;
    case NUFILE_SEEK_END:
        return NuFileSeek(member->dat->fh,
                          member->foffset + member->flen - offset,
                          NUFILE_SEEK_START) - member->foffset;
    }
}

/* Return the stored byte count of the open member. */
int NuDatFileOpenSize(NUFILE file)
{
    int slot = file - NUFILE_DAT_BASE;
    NuDatFile *member = &datfiles[slot];

    return member->flen;
}

/* Make both the archive and its handle available for another member. */
void NuDatFileClose(NUFILE file)
{
    int slot = file - NUFILE_DAT_BASE;

    datfiles[slot].dat->dfhandle = 0;
    datfiles[slot].used = 0;
}

/* Open an archive for synchronous reads. */
NUDATHDR *NuDatOpen(char *name, VARIPTR *buffer, int *size)
{
    return NuDatOpenEx(name, buffer, size, NUFILE_READ);
}

/* Select the archive for file operations and return the previous one. */
NUDATHDR *NuDatSet(NUDATHDR *dat)
{
    NUDATHDR *old = curr_dat;

    curr_dat = dat;
    return old;
}

/* Return the offset of the last byte of a memory file. */
int NuMemFileOpenSize(NUFILE file)
{
    return NuMemFileLength(file);
}

/* Look up the member's index, location (disc sector or byte offset) and size. */
int NuDatGetFileInfo(NUDATHDR *dat, char *name, int *offset, int *size)
{
    int index;

    if (!dat)
        return -1;
    index = NuDatFileFindTree(dat, name);
    if (index >= 0) {
        if (dat->start_lsn) {
            if (offset)
                *offset = dat->start_lsn + dat->finfo[index].foffset / NUFILE_SECTOR_SIZE;
        } else {
            if (offset)
                *offset = dat->finfo[index].foffset;
        }
        if (size)
            *size = dat->finfo[index].flen;
        return index;
    }
    return -1;
}
