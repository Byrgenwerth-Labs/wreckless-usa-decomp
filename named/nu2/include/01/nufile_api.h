#ifndef NUFILE_API_H
#define NUFILE_API_H

#include "types.h"

int SwapDisk(void);
void NuFileInitEx(int device, int reboot, int swap);
void NuFileInit(int device);
int NuFileSifLoadModule(char *name, int arglen, char *args);
void NuFileGetCurrentPath(char *path);
void NuFileSetCurrentDirectory(char *dir);
void NuFileGetCurrentSysPath(char *path);
void NuFileSetCurrentSysDirectory(char *dir);
void NuFileGetCurrentDllPath(char *path);
void NuFileSetCurrentDllDirectory(char *dir);
NUFILE NuFileOpen(char *name, NUFILEMODE mode);
void NuFileClose(NUFILE file);
void NuMemFileClose(NUFILE file);
int NuFileSeek(NUFILE file, int offset, int origin);
int NuFileSize(char *name);
void *NuFileLoad(char *name);
int NuFileLoadBuffer(char *name, void *buffer, int size);
int NuFileRead(NUFILE file, void *buffer, int size);
int NuFileWriteStringV(NUFILE file, char *format, ...);

int NuFileBeginBlkRead(NUFILE file, int expected);
void NuFileEndBlkRead(NUFILE file);
void NuFileBeginBlkWrite(NUFILE file, int id, int negativeSize);
void NuFileEndBlkWrite(NUFILE file);
void NuFileWriteAddress(NUFILE file, void *address);
void NuFileSetAddress(NUFILE file, void *address);
int NuFileAlign(NUFILE file, int mask);

int NuDatFileLoadBufferLSN(NUDATHDR *dat, char *name, void *buffer, int size);
int NuDatFileLoadBuffer(NUDATHDR *dat, char *name, void *buffer, int size);
NUFILE NuDatFileOpen(NUDATHDR *dat, char *name, NUFILEMODE mode);
void NuDatClose(NUDATHDR *dat);
NUDATHDR *NuDatOpenEx(char *name, VARIPTR *buffer, int *size, short mode);

int NuFileGetMediaMode(void);
void NuFileGetCurrentDirectory(char *dir);
int NuFileOpenSize(NUFILE file);
NUFILESTATUS NuFileStatus(NUFILE file);
int NuFilePos(NUFILE file);

float NuFileReadFloat(NUFILE file);
int NuFileReadInt(NUFILE file);
unsigned int NuFileReadUnsignedInt(NUFILE file);
short NuFileReadShort(NUFILE file);
char NuFileReadChar(NUFILE file);
int NuFileWrite(NUFILE file, void *buffer, int size);
int NuFileWriteFloat(NUFILE file, float value);
int NuFileWriteInt(NUFILE file, int value);
int NuFileWriteUnsignedInt(NUFILE file, unsigned int value);
int NuFileWriteShort(NUFILE file, short value);
int NuFileWriteChar(NUFILE file, char value);
int NuFileWriteString(NUFILE file, char *text);
int NuFileGetBlkSize(void);

int NuFileAppendPath(char *dst, char *path, char *name);
int NuFileExtractPath(char *dst, char *path);
int NuFileExtractFilename(char *dst, char *path);
int NuFileExtractFile(char *dst, char *path);
int NuFileExtractExt(char *dst, char *path);
void NuFileInitAddress(int capacity);
void NuFileTidyAddress(void);
void NuFilePatchAddress(NUFILE file);

NUFILE NuMemFileOpen(void *data, int size, NUFILEMODE mode);
int NuMemFilePos(NUFILE file);
void *NuMemFileAddr(NUFILE file);
int NuMemFileRead(NUFILE file, void *buffer, int size);
int NuMemFileSeek(NUFILE file, int offset, int origin);

int NuDatFilePos(NUFILE file);
int NuDatFileRead(NUFILE file, void *buffer, int size);
int NuDatFileSeek(NUFILE file, int offset, int origin);
int NuDatFileOpenSize(NUFILE file);
void NuDatFileClose(NUFILE file);
NUDATHDR *NuDatOpen(char *name, VARIPTR *buffer, int *size);
NUDATHDR *NuDatSet(NUDATHDR *dat);
int NuMemFileOpenSize(NUFILE file);
int NuDatGetFileInfo(NUDATHDR *dat, char *name, int *offset, int *size);

#endif
