#ifndef EDFILE_H
#define EDFILE_H

#include "nu2.h"

/* Sony PS2 libmc interface */
#define SCE_RDONLY 0x0001
#define SCE_CREAT 0x0200
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcSync(int mode, int *cmd, int *result);

/* nu2 memory card I/O (parameter names and 4th parameter meaning are guesses) */
int NuMcRead(NUFILE file, void *buffer, int size, int async);
int NuMcWrite(NUFILE file, void *buffer, int size, int async);

/* Our names for the edfile buffer size and media identifiers. */
#define EDFILE_BUFFER_SIZE 0x1000
enum {
    EDFILE_MEDIA_NONE = 0,
    EDFILE_MEDIA_FILE = 1,
    EDFILE_MEDIA_MEMCARD = 2
};

int EdFileOpen(char *filename, NUFILEMODE mode);
int EdFileClose(void);
void EdFileWrite(void *data, int size);
float EdFileReadFloat(void);
int EdFileReadInt(void);
unsigned int EdFileReadUnsignedInt(void);
short EdFileReadShort(void);
char EdFileReadChar(void);
int EdFileReadMemCard(char *filename, int size, void *buffer);
void EdFileSetMedia(int media);
void EdFileWriteFloat(float value);
void EdFileWriteInt(int value);
void EdFileWriteUnsignedInt(unsigned int value);
void EdFileWriteShort(short value);
void EdFileWriteChar(char value);
void EdFileRead(void *data, int size);
int EdFileWriteMemCard(char *filename, int size, void *buffer);
void EdFileResetBuffers(void);
void EdFileFillBuffer(void);
void EdFileFlushBuffer(void);

#endif
