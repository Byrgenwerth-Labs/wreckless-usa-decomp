#ifndef NU2_H
#define NU2_H

#ifndef NULL
#define NULL 0
#endif
#include "types.h"

/* Include this file with the game's types.h on the search path. The game-side
 * library.h has different guesses for NuVecNorm and NuLineLineIntersect.
 * Names for new macros, argument names and private record types are ours. */
#define NU_TURN 0x10000
#define NU_HALF_TURN 0x8000
#define NU_QUARTER_TURN 0x4000
#define NU_ANGLE_MASK (NU_TURN - 1)
#define SIN16(angle) NuTrigTable[((int)(angle) >> 1) & 0x7fff]
#define COS16(angle) SIN16((angle) + NU_QUARTER_TURN)
#define NU_PI 3.1415927f
#define DEG2RAD(x) ((x) * NU_PI / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / NU_PI)
#define MIN(a,b) ((a) <= (b) ? (a) : (b))
#define MAX(a,b) ((a) >= (b) ? (a) : (b))
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define SIGN(x) ((x) < 0 ? -1 : (x) > 0 ? 1 : 0)
#define COLOUR32(r, g, b, a) ((((a) & 0xFF) << 24) | (((b) & 0xFF) << 16) | (((g) & 0xFF) << 8) | ((r) & 0xFF))

/* C runtime */
char *strrchr(const char *s, int c);
int vsprintf(char *dst, const char *format, va_list args);
/* EE GCC homes the unused integer argument registers just below the stack arguments. */
#define NU_ARG_REGS 8
#define va_start(ap, last) ((ap) = (long *)__builtin_next_arg(last) - \
    (__builtin_args_info(1) < NU_ARG_REGS ? NU_ARG_REGS - __builtin_args_info(1) : 0))
#define va_end(ap) ((void)0)
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
char *strlwr(char *s); /* guess: 0x264df0 */
size_t strlen(const char *s);
int rand(void);
void exit(int status);
void *malloc(size_t size);
void free(void *ptr);
int memcmp(const void *a, const void *b, size_t n);

/* Kernel and pad input */
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int PollSema(int id);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int ChangeThreadPriority(int id, int priority);
int RotateThreadReadyQueue(int priority);
int GetThreadId(void);
void ExitDeleteThread(void);
int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
void FlushCache(int mode);
extern int _gp;
#define SCE_PADL2 0x0001
#define SCE_PADR2 0x0002
#define SCE_PADL1 0x0004
#define SCE_PADR1 0x0008
#define SCE_PADRup 0x0010
#define SCE_PADRright 0x0020
#define SCE_PADRdown 0x0040
#define SCE_PADRleft 0x0080
#define SCE_PADselect 0x0100
#define SCE_PADstart 0x0800
#define SCE_PADLup 0x1000
#define SCE_PADLright 0x2000
#define SCE_PADLdown 0x4000
#define SCE_PADLleft 0x8000

/* Our names for the DECI2 terminal records. The transmit and receive
 * buffers each start on a 512-byte boundary within the channel. */
#define NU_TTY_CHANNELS 10
#define NU_TTY_BUFFER_SIZE 1024
#define NU_TTY_PROTOCOL 0x210
#define NU_UNCACHED 0x20000000
typedef struct {
    unsigned short length, reserved, protocol;
    unsigned char source, destination;
    int flags;
} NuTTYHeader;

typedef struct {
    int socket;
    int remaining;
    unsigned char *data;
    unsigned char send[NU_TTY_BUFFER_SIZE] __attribute__((aligned(512)));
    unsigned char receive[NU_TTY_BUFFER_SIZE];
} NuTTYChannel;

typedef void NuTTYHandler(int event, int size, NuTTYChannel *channel);
int sceDeci2Open(unsigned short protocol, NuTTYChannel *channel, NuTTYHandler *handler);
int sceDeci2ExRecv(int socket, void *data, unsigned short length);
int sceDeci2ExSend(int socket, void *data, unsigned short length);
int sceDeci2ReqSend(int socket, char destination);
int scePrintf(const char *format, ...);

extern NuTTYChannel opt[NU_TTY_CHANNELS];
extern int errmsg_to_file;

typedef void NuErrorFn(char *format, ...);
typedef void NuTTYFn(int channel, char *format, ...); /* Our name. */
void EventHandler(int event, int size, NuTTYChannel *channel);
void ttyPrintf(int channel, char *format, ...);
void NuErrorCheck(char *message);
NuErrorFn *NuErrorProlog(char *file, int line);
NuErrorFn *NuWarningProlog(char *file, int line);
NuErrorFn *NuDebugMsgProlog(char *file, int line);
NuTTYFn *NuDebugMsgPrologTTY(char *file, int line);
void NuAssertMsg(char *file, int line, char *expression);
void ttyInit(void);

/* Our names for the allocator's private records and 16-byte arena header. */
typedef struct NuAllocHeader {
    struct NuAllocHeader *next, *prev;
    int line, count, size;
    char guard[12];
} NuAllocHeader;

typedef struct {
    int size, remaining;
    unsigned char *next;
} __attribute__((aligned(16))) NuDiscard;

typedef struct {
    VARIPTR *cursor;
    VARIPTR end;
} NuExternal;

#define NU_ALIGN_MASK 15U
#define NU_ALIGN16(n) (((n) + NU_ALIGN_MASK) & ~NU_ALIGN_MASK)
extern int highallocaddr;
void NuMemDestroyDiscardable(NuDiscard *buffer);
void *NuMemAlloc(int size);
void NuMemFree(void *ptr);
void *NuMemAllocFn(int size, char *file, int line);
void NuMemFreeFn(void *p, char *file, int line);
void NuMemDumpFn(int minSize);
void *NuMemValidateFn(void);
void NuMemFlushFn(void);
int NuMemGetPeakAllocAddr(void);
NuDiscard *NuMemSetDiscardable(NuDiscard *buffer);
void NuMemFlushDiscardable(NuDiscard *buffer);
NuDiscard *NuMemCreateDiscardable(int size);
void NuMemSetExternal(VARIPTR *buffer, VARIPTR *end);

/* Strings */
void NuStrCat(char *dst, char *src);
void NuStrCpy(char *dst, char *src);
int NuStrLen(char *s);
char *NuStrStr(char *text, char *pattern);
char *NuStrIStr(char *text, char *pattern);
int NuStrICmp(char *a, char *b);

/* Files */
void NuFileInit(int device);
NUFILE NuFileOpen(char *name, NUFILEMODE mode);
int NuFileSeek(NUFILE file, int offset, NUFILESEEK origin);
int NuFileOpenSize(NUFILE file);
int NuFileRead(NUFILE file, void *buffer, int size);
int NuFileWrite(NUFILE file, void *buffer, int size);
void NuFileClose(NUFILE file);
int NuFileSize(char *name);
int NuFileLoadBuffer(char *name, void *buffer, int size);
int NuFileBeginBlkRead(NUFILE file, int expected);
void NuFileEndBlkRead(NUFILE file);
float NuFileReadFloat(NUFILE file);
int NuFileReadInt(NUFILE file);
char NuFileReadChar(NUFILE file);

/* Our name for the prefix read before deciding whether a file is packed. */
typedef struct {
    unsigned int magic;
    unsigned int unpacked;
    unsigned int packed;
} NuPPHeader;
int NuPPLoadBuffer(NUFILE file, void *buffer, int size);
void NuPPUnpack(unsigned char *src, unsigned char *dst);
int NuPPGetSize(NUFILE file);

/* Our names for the float overlay and bit masks. */
typedef union {
    float f;
    unsigned int bits;
} NuFloatBits;
#define NU_SIGN_BIT 0x80000000U
#define NU_MAG_BITS 0x7fffffffU
float NuFabs(float x);
float NuFnabs(float x);
float NuFneg(float x);
float NuFsign(float x);
int NuEquiv(float a, float b);
void NuEquivTollerance(float tolerance);
float NuFloor(float x);
float NuFsqrt(float x);
float NuFrsqrt(float x, float y);

/* Angles */
extern float NuTrigTable[NU_HALF_TURN];
#define NU_RAD_PER_ANGLE (NU_PI / NU_HALF_TURN)
#define NU_ANGLES_PER_RAD (NU_HALF_TURN / NU_PI)
double sin(double radians);
NUANG NuAtani(int y, int x);
float NuAtanf(int y, int x);
int NuAtan2D(float dy, float dx);
void NuTrigInit(void);
float NuAtan2(float y, float x);
NUANG NuAtan2DA(float y, float x);
NUANG NuAngAdd(NUANG a, NUANG b);
NUANG NuAngSub(NUANG a, NUANG b);
int NuPower2(int n);
NUANG NuAngDiff(NUANG a, NUANG b);
short NuASin(float x);
short NuACos(float x);

/* Random numbers */
extern int NuWindQS;
int NuWindRand(void);
void NuRandSetSeed(NURAND *state, int seed);
int NuRand(NURAND *state);
float NuFloatRand(NURAND *state);
float NuRandFloat(void);
int NuRandInt(void);
void NuRandSeed(int seed);
long NuRandReadSeed(void);

/* Vectors */
extern NUVEC nuvec_zero, nuvec_one, nuvec_minus_one;
extern NUVEC nuvec_x, nuvec_y, nuvec_z;
/* The unused third argument is a guess. */
void NuVecRotateAxis(NUVEC *d, NUVEC *v, NUVEC *axis, NUVEC *angles);
int BoundingBoxToLine(NUVEC *min, NUVEC *max, NUMTX *m, NUVEC *start, NUVEC *end, float radius);
void NuVecMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxTransformH(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxTranslate(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxRotate(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxRotateValX(NUVEC *d, float value, NUMTX *m);
void NuVecMtxRotateValY(NUVEC *d, float value, NUMTX *m);
void NuVecMtxRotateValZ(NUVEC *d, float value, NUMTX *m);
void NuVecMtxRotateH(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxScale(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecInvMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecInvMtxTranslate(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecInvMtxRotate(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecInvMtxRotateValX(NUVEC *d, NUMTX *m);
void NuVecInvMtxRotateValY(NUVEC *d, NUMTX *m);
void NuVecInvMtxRotateValZ(NUVEC *d, NUMTX *m);
void NuVecInvMtxScale(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecRotateX(NUVEC *d, NUVEC *v, NUANG angle);
void NuVecRotateY(NUVEC *d, NUVEC *v, int angle);
void NuVecRotateZ(NUVEC *d, NUVEC *v, int angle);
void NuVecAdd(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecSub(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecScale(NUVEC *d, NUVEC *v, float scale);
void NuVecScaleAccum(NUVEC *d, NUVEC *v, float scale);
void NuVecInvScale(NUVEC *d, NUVEC *v, float scale);
void NuVecCross(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecCrossRel(NUVEC *d, NUVEC *origin, NUVEC *a, NUVEC *b);
float NuVecDot(NUVEC *a, NUVEC *b);
void NuVecMax(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecMin(NUVEC *d, NUVEC *a, NUVEC *b);
float NuVecMag(NUVEC *v);
float NuVecMagSqr(NUVEC *v);
float NuVecNorm(NUVEC *d, NUVEC *v);
void NuVecSurfaceNormal(NUVEC *d, NUVEC *a, NUVEC *b, NUVEC *c);
float NuVecDist(NUVEC *a, NUVEC *b, NUVEC *delta);
float NuVecDistSqr(NUVEC *a, NUVEC *b, NUVEC *delta);
float NuVecXZDist(NUVEC *a, NUVEC *b, NUVEC *delta);
float NuVecXZDistSqr(NUVEC *a, NUVEC *b, NUVEC *delta);
void NuVecLerp(NUVEC *d, NUVEC *a, NUVEC *b, float t);
void NuLineLineIntersect(NUVEC *a, NUVEC *dirA, NUVEC *b, NUVEC *dirB, float *s, float *t);
/* VU0 vector helpers (NuVecTestVU0 parameter types are a guess). */
void NuVecTestVU0(NUVEC4 *a, NUVEC4 *b);
void NuVecMtxTransformVU0(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVec4MtxTransformHVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVecInvMtxTransformVU0(NUVEC *d, NUVEC *v, NUMTX *m);
int NuVecClipTestPointVU0(NUVEC *v, NUMTX *m);
void NuVecMtxRotateVU0(NUVEC *d, NUVEC *v, NUMTX *m);
float NuVecMagVU0(NUVEC *v);
float NuVecMagSqrVU0(NUVEC *v);
float NuVecDiffVU0(NUVEC *a, NUVEC *b);
float NuVecDiffSqrVU0(NUVEC *a, NUVEC *b);
void NuVecNormVU0(NUVEC *d, NUVEC *v);
void NuVecLerpVU0(NUVEC *d, NUVEC *a, NUVEC *b, float t);
extern float float_max;
extern float ottri_scale;
void NuVecConvertToIntVU0(NUIVEC *d, NUVEC *v);
void NuVec4MtxTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformVU0x2(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformVU0x3(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformVU0x4(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxInvTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVecMtxTransformVU0NS(NUXFORMCFG *cfg);
void NuVecMtxTransformZVU0NS(NUXFORMCFG *cfg);
float XFormVuTriZ(float *dst, NUVUTRI *tris, NUMTX *mtx, int count);
void NuVecMtxTransformWVU0NS(NUXFORMCFG *cfg);
void NuVec4MtxTransformVU0N(NUVEC4 *d, NUVEC4 *v, NUMTX *m, int n);
void NuVec4MtxRotateVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
float NuVec4MagVU0(NUVEC4 *v);
float NuVec4MagSqrVU0(NUVEC4 *v);
float NuVec4DiffVU0(NUVEC4 *a, NUVEC4 *b);
float NuVec4DiffSqrVU0(NUVEC4 *a, NUVEC4 *b);
void NuVec4NormVU0(NUVEC4 *d, NUVEC4 *v);
void NuVec4AddVU0(NUVEC4 *d, NUVEC4 *a, NUVEC4 *b);
void NuVec4LerpVU0(NUVEC4 *d, NUVEC4 *a, NUVEC4 *b, float *t);
void NuVec4ConvertToIntVU0(NUIVEC4 *d, NUVEC4 *v);
void NuVec4ScaleVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuVec4ScaleXYZVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuVec4PersXYZVU0(NUVEC4 *d, NUVEC4 *v);
void NuVec4MtxTransformH(NUVEC4 *d, NUVEC4 *v, NUMTX *m);

/* Matrices */
extern NUMTX numtx_identity;
extern NUMTX numtx_zero;
float NuMtxDet3(NUMTX *m);
void NuMtxMul(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxInv(NUMTX *d, NUMTX *s);
void NuMtxInvH(NUMTX *d, NUMTX *s);
void NuMtxScale(NUMTX *m, NUVEC *scale);
void NuMtxTranslate(NUMTX *m, NUVEC *t);
void NuMtxRotateX(NUMTX *m, int angle);
void NuMtxRotateY(NUMTX *m, int angle);
void NuMtxRotateZ(NUMTX *m, int angle);
void NuMtxSetScale(NUMTX *m, NUVEC *scale);
void NuMtxSetRotationZ(NUMTX *m, int angle);
void NuMtxPreScale(NUMTX *m, NUVEC *scale);
void NuMtxPreTranslate(NUMTX *m, NUVEC *t);
void NuMtxPreRotateX(NUMTX *m, int angle);
void NuMtxPreRotateY(NUMTX *m, int angle);
void NuMtxPreRotateZ(NUMTX *m, int angle);

/* Our names for the six face bits. */
enum {
    NU_BOX_RIGHT = 1, NU_BOX_TOP = 2, NU_BOX_FRONT = 4,
    NU_BOX_LEFT = 8, NU_BOX_BOTTOM = 16, NU_BOX_BACK = 32
};
int NuPtInPoly(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *normal);
int NuPlnPlnIntersect(NUPLANE *p, NUPLANE *q, NUVEC *point, NUVEC *dir);
void NuPlnEqn(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *c);
void NuPlnEqnPn(NUPLANE *plane, NUVEC *p, NUVEC *normal);
float NuPlnDist(NUPLANE *plane, NUVEC *p);
float NuPlnDist2(NUPLANE *plane, NUVEC *a, NUVEC *b);
int NuPlnLine(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *hit);
int NuPlnLine2(NUPLANE *plane, NUVEC *a, NUVEC *b, NUVEC *c,
               NUVEC *start, NUVEC *end, NUVEC *hit, float *distance, float *fraction);
float NuPlnLine3(NUPLANE *plane, NUVEC *start, NUVEC *dir, NUVEC *hit);
int NuPtInPolyXY(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
int NuPtInPolyYX(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
int NuPtInPolyXZ(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
int NuPtInPolyZX(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
int NuPtInPolyYZ(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
int NuPtInPolyZY(NUVEC *p, NUVEC *a, NUVEC *b, NUVEC *c);
float NuLineToPointDistSqr(NUVEC *a, NUVEC *b, NUVEC *p);
float NuLineToPointDistSqrEx(NUVEC *a, NUVEC *b, NUVEC *p, NUVEC *closest);
int NuPointRelToBoundingBox(NUVEC *p, NUVEC *max, NUVEC *min);
void NuClipXPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane);
void NuClipYPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane);
void NuClipZPlane(NUVEC *d, NUVEC *p, NUVEC *dir, float *plane);

/* Timers and data files */
void timeUserReset(void);
int timeUserRead(void);
NUDATHDR *NuDatOpen(char *name, VARIPTR *buffer, int *size);
void NuDatSet(NUDATHDR *dat);

/* Platform and input */
void NuPs2Init(void);
void NuPs2InitIOP(void);
void NuPs2InitVU(void);
void NuPs2InitVideo(int w, int h, int x, int y, int mode);
void NuPs2VideoSetPos(int x, int y);
NUPAD *NuPs2OpenPad(int port, int slot);
void NuPs2ReadPad(NUPAD *pad);
void NuPs2PadSetMotors(NUPAD *pad, int small, int big);
void NuPs2EnableAutoScreenSwap(void);
void NuPs2DisableAutoScreenSwap(void);
void NuPs2ScreenSwap(int a);
void NuIntAddVBlankS(NUINTHANDLER *handler);
void NuIntAddVBlankE(NUINTHANDLER *handler);
void NuIntRemVBlankS(NUINTHANDLER *handler);
void NuIntRemVBlankE(NUINTHANDLER *handler);
void ResetSkinning(void);
int NuPlayVideo(char *name, nuplayvideohandler *handler, VARIPTR *buffer, VARIPTR *end);
int VU1_DmaGetStatus(void);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, u_short timeout);
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
extern int PS2_REZ_W;
extern int PS2_REZ_H;
int ResumeThread(int id);

/* Memory card */
int sceMcOpen(int port, int slot, char *name, int mode);
int sceMcClose(int fd);
int sceMcSeek(int fd, int offset, int origin);
int sceMcRead(int fd, void *buff, int size);
int sceMcWrite(int fd, void *buff, int size);
int sceMcDelete(int port, int slot, char *name);
int sceMcSync(int mode, int *cmd, int *result);
int NuMcOpen(int port, int slot, char *name, int mode, int async);
int NuMcRead(int fd, void *buff, int size, int async);
int NuMcWrite(int fd, void *buff, int size, int async);
int NuMcClose(int fd, int async);
int NuMcDelete(int port, int slot, char *name, int async);
int NuMcSeek(int fd, int offset, NUMCSEEK origin, int async);
int NuMcWriteFloat(int fd, float data, int async);
int NuMcWriteInt(int fd, int data, int async);
int NuMcWriteUnsignedInt(int fd, unsigned int data, int async);
int NuMcWriteShort(int fd, short data, int async);
int NuMcWriteChar(int fd, char data, int async);
float NuMcReadFloat(int fd);
int NuMcReadInt(int fd);
unsigned int NuMcReadUnsignedInt(int fd);
short NuMcReadShort(int fd);
char NuMcReadChar(int fd);

/* Textures, materials, cameras and scene data */
void NuTexInit(void);
int NuTexCreate(NUTEX *tex);
int NuTexCreateNative(void *tex);
NUTEX *NuTexReadBitmap(char *name);
void NuTexDestroy(int tid);
int NuTexImgSizeMM(NUTEXTYPE type, int width, int height, int mmcnt);
int NuTexPalSize(NUTEXTYPE type);
void NuTexSwizzelBits(NUTEX *tex);
void NuMtlInit(void);
NUMTL *NuMtlCreate(int count);
NUMTL *NuMtlRead(NUFILE file);
void NuMtlUpdate(NUMTL *mtl);
void NuMtlDestroy(NUMTL *mtl);
void NuMtlAnimate(float time, int paused);
extern NUMTLREADEVENTFN *NuMtlReadEvent;
void NuVpInit(void);
NUCAMERA *NuCameraCreate(void);
void NuCameraSet(NUCAMERA *camera);
void NuCameraTransformScreen(NUVEC *d, NUVEC *v, int n, NUMTX *m);
NUCAMERA *NuCameraGetCam(void);
NUMTX *NuCameraGetViewMtx(void);
void NuCameraGetClipMtx(NUMTX *d, NUMTX *m);
void NuCameraRayCast(NUVEC *ray, float sx, float sy);
NUFRUSTRUM *NuFrustrumAllocate(int nplanes);
short NuPortalWhichRoom(NUGSCENE *scene, NUVEC *pos);
int NuPortalVisibility(NUGSCENE *scene);
void NuPortalInit(void);
int NuPortalClipTest(NUGSCENE *scene, NUVEC *pos, short roomid, float radius);
int NuPortalRoomClipTest(NUGSCENE *scene, short roomid);
void NuFrustrumEnd(void);
int NuRoomContainsPoint(NUROOM *room, NUVEC *pos);
void NuLightInit(void);
void NuLightMatInit(void);
void NuGobjInit(void);
NUGOBJ *NuGobjCreate(void);
void NuGobjDestroy(NUGOBJ *gobj);
void NuGobjAddGeom(NUGOBJ *gobj, NUGEOM *geom);
void NuGobjAddFaceOnGeom(NUGOBJ *gobj, NUFACEONGEOM *faceon);
void NuGobjCalcDims(NUGOBJ *gobj);
NUGEOM *NuGeomCreate(void);
void NuGeomAddPrim(NUGEOM *geom, NUPRIM *prim);
void NuGeomAddSkin(NUGEOM *geom, NUSKIN *skin);
NUFACEONGEOM *NuFaceOnGeomCreate(void);
NUPRIM *NuPrimCreate(int count, NUPRIMTYPE type);
void NuPs2CreateRenderStream(NUGOBJ *gobj);
void NuPs2CreateFaceOn(NUGOBJ *gobj);
void NuPs2CreateSkin(NUGOBJ *gobj);
int FindSplinePtSize(char *name);
extern int show_strip;
extern int info_tricount;
extern int info_tristripcount;
void ReadNuIFFTextureSet(NUFILE file, NUSCENE *scene);
void ReadNuIFFMaterialSet(NUFILE file, NUSCENE *scene);
void ReadNuIFFGSplineSet(NUFILE file, NUGSCENE *gscene);
NUGOBJ *ReadNuIFFGeom(NUFILE file, NUMTL **mtls);
void ReadNuIFFGeomVtx(NUFILE file, NUGEOM *geom);
void ReadNuIFFGeomCntrl(NUFILE file, NUGEOM *geom);
void ReadNuIFFFaceOnGeom(NUFILE file, NUFACEONGEOM *faceon);
void ReadNuIFFGeomTri(NUFILE file, NUGEOM *geom, NUPRIMTYPE type);
void ReadNuIFFGeomSkin(NUFILE file, NUGEOM *geom);
void ReadNuIFFBlendShape(NUFILE file, NUGEOM *geom);
void ReadNuIFFGeomBezTri(NUFILE file, NUGEOM *geom);
void ReadNuIFFInstIndexArray(NUFILE file, NUGSCENE *gscene);
void ReadNuIFFGScene(NUFILE file, NUGSCENE *gscene);
NUSCENE *NuSceneLoad(char *filename);
void NuGSceneDestroy(NUGSCENE *gscene);
void NuSceneDestroy(NUSCENE *scene);
void ReadNuIFFUnknown(NUFILE file, int blk);
void NuSceneMtlUpdate(NUSCENE *scene);
char *ReadNuIFFNameTable(NUFILE file, int *size);
void ReadNuIFFGobjSet(NUFILE file, NUSCENE *scene);
int ReadNuIFFInstSet(NUFILE file, NUINSTANCE **instances, NUINSTANIM **instanimblock);
void ReadNuIFFGeomDef(NUFILE file, NUSCENE *scene);
void ReadNuIFFGeomPrim(NUFILE file, NUGEOM *geom);
NUANIMDATA *NuAnimDataRead(NUFILE file);
void ReadNuIFFTexAnimSet(NUFILE file, NUGSCENE *gscene, short *tids);
void NuTexAnimDestroy(NUTEXANIM *texanim);
NUGSCENE *NuGScnRead(VARIPTR *buffer, VARIPTR end, char *name);
void NuGScnRemove(NUGSCENE *scene);
void NuGScnUpdate(NUGSCENE *scene, float time);
void NuGScnRndr(NUGSCENE *scene);
void NuGScnRndr2(NUGSCENE *scene, float alpha);
int NuSpecialFind(NUGSCENE *scene, NUHSPECIAL *special, char *name);
void NuSpecialGetMtx(NUHSPECIAL *special, NUMTX *m);
int NuSpecialDrawAt(NUHSPECIAL *special, NUMTX *m);
void NuSpecialSetAttr(NUHSPECIAL *special, ...);
NUGSPLINE *NuSplineFind(NUGSCENE *scene, char *name);
NUHGOBJ *NuGHGRead(VARIPTR *buffer, char *name);
void NuHGobjRndr(NUHGOBJ *object, NUMTX *place, int n, short *layers);
int NuHGobjRndrMtx(NUHGOBJ *object, NUMTX *place, int n, short *layers, NUMTX *matrices);
NUHGOBJ *NuHGobjLoad(char *name);
void NuHGobjDestroy(NUHGOBJ *object);
int NuHGobjRndrMtxDwa(NUHGOBJ *object, NUMTX *place, int n, short *layers, NUMTX *matrices, float **blend);
void NuHGobjEval(NUHGOBJ *object, int n, void *joints, NUMTX *matrices);
void NuHGobjEvalAnim(NUHGOBJ *object, NUANIMDATA *animation, float time, int n, void *joints, NUMTX *matrices);
void NuHGobjEvalAnim2(NUHGOBJ *object, NUANIMDATA2 *animation, float time, int n, void *joints, NUMTX *matrices);
NUANIMDATA2 *NuAnimData2LoadBuff(char *name, VARIPTR *buffer, VARIPTR *end);

/* Rendering */
extern NUMTL **nurndr_forced_mtl_table;
void NuRndrInitEx(int size);
int NuRndrBeginScene(int target);
int NuRndrBeginSceneEx(int tid, int a, int b);
void NuRndrEndScene(void);
int NuRndrSwapScreen(int wait);
void NuRndrSwapStreamBuffers(void);
void NuRndrClear(int flags, int colour, float depth);
void NuRndrGradClear(int flags, unsigned int top, unsigned int bottom, float depth);
void NuRndrSetAmbientLight(NUVEC *colour);
int NuRndrSetDirectionalLights(NUVEC *dir0, NUCOLOUR3 *colour0, NUVEC *dir1, NUCOLOUR3 *colour1, NUVEC *dir2, NUCOLOUR3 *colour2);
void NuRndrLine3d(NUVTX_TC1 *vertices, NUMTL *mtl, NUMTX *m);
void NuRndrLineStrip2d(NUVTX_TLTC1 *vertices, NUMTL *mtl, int count);
void NuRndrLine3dDbg(float x0, float y0, float z0, float x1, float y1, float z1, NUCOLOUR32 colour);
void NuRndrSphere(NUVEC *pos, float radius, float alpha, NUCOLOUR32 colour); /* alpha is a guess */
void NuRndrTriStrip2di(int *points, float *uvs, int count, int colour, NUMTL *mtl);
int NuRndrTriStrip3dClip(NUVTX_TC1 *vertices, int count, int flags, NUMTL *mtl);
void NuRndrRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl);
void NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, NUMTL *mtl);
void NuFntScale(int w, int h);
void NuFntMoveAbs(int x, int y);
void NuFntPrint(char *format, ...);

/* Sound */
void NuSoundInitEx(NUSOUND_FILENAME_INFO *files, int count);
void NuSoundLocalSet(NUSOUND_FILENAME_INFO *files, int count, int first);
void NuSoundSetGlobalDat(char *name);
void NuSoundSetLocalDat(char *name);
void NuSoundUpdate(void);
void NuSoundPlay(int id, int left, int right, int pitch);
void NuSoundPlayChan(int id, int left, int right, int pitch, int channel);
int NuSoundKeyStatus(int channel);
void NuSoundKillAllAudio(void);
void NuSoundStopStream(int stream);
int SOUND_FindFreeSPUChannel(int first, int last);
void SOUND_StopSound(int channel);
void SOUND_SetChannelVolume(int channel, int left, int right);
void SOUND_SetChannelPitch(int channel, int pitch);
void SOUND_Pause(void);
void SOUND_Resume(void);

/* Game library */
extern NUVEC ShadNorm;
short *terraininit(int situation, VARIPTR *buffer, int a, int b, char *name, NUGSCENE *scene, int flags);
void TerrainSetCur(void *terrain);
void TerrainPlatformNewUpdate(void);
void TerrainPlatformOldUpdate(void);
int NewRayCast(NUVEC *start, NUVEC *ray, float radius, int flags);
float NewShadow(NUVEC *pos, float size, float a, int flags);
int ShadowInfo(void);
void DebrisSetup(VARIPTR *buffer, char *texture, int count);
int LookupDebrisEffect(char *name);
void AddVariableShotDebrisEffectMtx3(int effect, NUVEC *pos, NUVEC *a, int count, NUMTX *m, NUMTX *n);
void Debris(int paused);
void DebrisDraw(int a, int b);
void ParticleReset(void);
int edppLoadPage(char *name, int a, int b);
void edppDestroyAllParticles(void);
void saveloadInit(char *product, char *icon, char *title, int a);
int saveloadCheckCardPresent(void);
int saveloadCheckCardType(void);
int saveloadCheckCardFormatted(void);
int saveloadCheckCardFreeSpace(int size);
int saveloadCheckSlotsUsed(void);
int saveloadFormatCard(void);
int saveloadLoadSlot(int slot, void *buffer, int size);
int saveloadSaveSlot(int slot, void *buffer, int size);
int tbslotLastValue(int a, int b);

#endif
