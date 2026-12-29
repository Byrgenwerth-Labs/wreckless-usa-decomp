#include "nu2.h"

/* Open a file on a memory card, optionally waiting for completion. */
int NuMcOpen(int port, int slot, char *name, int mode, int async)
{
    int cmd;
    int result;

    result = sceMcOpen(port, slot, name, mode);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Read bytes from an open memory card file, optionally waiting for completion. */
int NuMcRead(int fd, void *buff, int size, int async)
{
    int cmd;
    int result;

    result = sceMcRead(fd, buff, size);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Write bytes to an open memory card file, optionally waiting for completion. */
int NuMcWrite(int fd, void *buff, int size, int async)
{
    int cmd;
    int result;

    result = sceMcWrite(fd, buff, size);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Close an open memory card file, optionally waiting for completion. */
int NuMcClose(int fd, int async)
{
    int cmd;
    int result;

    result = sceMcClose(fd);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Delete a file from a memory card, optionally waiting for completion. */
int NuMcDelete(int port, int slot, char *name, int async)
{
    int cmd;
    int result;

    result = sceMcDelete(port, slot, name);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Reposition the offset of an open memory card file, optionally waiting for completion. */
int NuMcSeek(int fd, int offset, NUMCSEEK origin, int async)
{
    int cmd;
    int result;

    result = sceMcSeek(fd, offset, origin);
    if (!async) {
        sceMcSync(0, &cmd, &result);
    }
    return result;
}

/* Write a single float to an open memory card file. */
int NuMcWriteFloat(int fd, float data, int async)
{
    return NuMcWrite(fd, &data, sizeof(float), async);
}

/* Write a single signed 32-bit int to an open memory card file. */
int NuMcWriteInt(int fd, int data, int async)
{
    return NuMcWrite(fd, &data, sizeof(int), async);
}

/* Write a single unsigned 32-bit int to an open memory card file. */
int NuMcWriteUnsignedInt(int fd, unsigned int data, int async)
{
    return NuMcWrite(fd, &data, sizeof(unsigned int), async);
}

/* Write a single 16-bit short to an open memory card file. */
int NuMcWriteShort(int fd, short data, int async)
{
    return NuMcWrite(fd, &data, sizeof(short), async);
}

/* Write a single 8-bit char to an open memory card file. */
int NuMcWriteChar(int fd, char data, int async)
{
    return NuMcWrite(fd, &data, sizeof(char), async);
}

/* Synchronously read a single float from an open memory card file. */
float NuMcReadFloat(int fd)
{
    float data;

    NuMcRead(fd, &data, sizeof(float), 0);
    return data;
}

/* Synchronously read a single signed 32-bit int from an open memory card file. */
int NuMcReadInt(int fd)
{
    int data;

    NuMcRead(fd, &data, sizeof(int), 0);
    return data;
}

/* Synchronously read a single unsigned 32-bit int from an open memory card file. */
unsigned int NuMcReadUnsignedInt(int fd)
{
    unsigned int data;

    NuMcRead(fd, &data, sizeof(unsigned int), 0);
    return data;
}

/* Synchronously read a single 16-bit short from an open memory card file. */
short NuMcReadShort(int fd)
{
    short data;

    NuMcRead(fd, &data, sizeof(short), 0);
    return data;
}

/* Synchronously read a single 8-bit char from an open memory card file. */
char NuMcReadChar(int fd)
{
    char data;

    NuMcRead(fd, &data, sizeof(char), 0);
    return data;
}
