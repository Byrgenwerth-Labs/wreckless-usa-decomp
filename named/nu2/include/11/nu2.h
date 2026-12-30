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
int strcasecmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
size_t strlen(const char *s);
int rand(void);
void exit(int status);
void *malloc(size_t size);
void free(void *ptr);
int memcmp(const void *a, const void *b, size_t n);
int atoi(const char *s);
double atof(const char *s);

/* Kernel and pad input */
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int PollSema(int id);
int CreateThread(struct ThreadParam *param);
int StartThread(int id, void *arg);
int ChangeThreadPriority(int id, int priority);
int GetThreadId(void);
void ExitDeleteThread(void);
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
void NuMemSet128(void *dst, int value, int qwords);
void NuMemCopy128(void *dst, void *src, int qwords);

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
int NuFileGetMediaMode(void);
void NuFileGetCurrentPath(char *path);
int NuFileBeginBlkRead(NUFILE file, int expected);
void NuFileEndBlkRead(NUFILE file);
void NuFileBeginBlkWrite(NUFILE file, int id, int negativeSize);
void NuFileEndBlkWrite(NUFILE file);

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
void NuVec4MtxTransformVU0(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4MtxTransformH(NUVEC4 *d, NUVEC4 *v, NUMTX *m);
void NuVec4ScaleXYZVU0(NUVEC4 *d, NUVEC4 *v, float scale);
void NuLineLineIntersect(NUVEC *a, NUVEC *dirA, NUVEC *b, NUVEC *dirB, float *s, float *t);

/* Matrices */
extern NUMTX numtx_identity;
extern NUMTX numtx_zero;
void NuMtxSetIdentity(NUMTX *m);
float NuMtxDet3(NUMTX *m);
void NuMtxMul(NUMTX *d, NUMTX *a, NUMTX *b);
void NuMtxScale(NUMTX *m, NUVEC *scale);
void NuMtxTranslate(NUMTX *m, NUVEC *t);
void NuMtxRotateX(NUMTX *m, int angle);
void NuMtxRotateY(NUMTX *m, int angle);
void NuMtxRotateZ(NUMTX *m, int angle);
void NuMtxSetTranslation(NUMTX *m, NUVEC *t);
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
int NuPs2ApplyDeadZone(int value, int deadzone);
void NuPs2PadSetMotors(NUPAD *pad, int small, int big);
void NuPs2EnableAutoScreenSwap(void);
void NuPs2DisableAutoScreenSwap(void);
void NuPs2ScreenSwap(int a);
void NuIntAddVBlankS(NUINTHANDLER *handler);
void NuIntAddVBlankE(NUINTHANDLER *handler);
void NuIntRemVBlankE(NUINTHANDLER *handler);
void ResetSkinning(void);
int NuPlayVideo(char *name, nuplayvideohandler *handler, VARIPTR *buffer, VARIPTR *end);
int sceGsSyncV(int mode);
int ResumeThread(int id);
void sceSifInitRpc(unsigned int mode);
int sceSifBindRpc(sceSifClientData *bd, unsigned int request, unsigned int mode);
int sceSifCheckStatRpc(sceSifRpcData *bd);
int sceSifCallRpc(sceSifClientData *bd, unsigned int fno, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end_func, void *end_para);

/* Sony memory card library (libmc / sifdev) */
#define SCE_RDONLY 0x0001
#define SCE_CREAT 0x0200
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buff, int size);
int sceMcWrite(int fd, void *buff, int size);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcChdir(int port, int slot, const char *newdir, char *currentdir);
int sceMcFormat(int port, int slot);
int sceMcUnformat(int port, int slot);
int sceMcDelete(int port, int slot, const char *name);

/* Textures, materials, cameras and scene data */
void NuTexInit(void);
int NuTexCreate(NUTEX *tex);
int NuTexCreateNative(void *tex);
NUTEX *NuTexReadBitmap(char *name);
void NuTexDestroy(int tid);
void NuTexAssignAddr(int tid, int addr);
void NuMtlInit(void);
NUMTL *NuMtlCreate(int count);
void NuMtlUpdate(NUMTL *mtl);
void NuMtlDestroy(NUMTL *mtl);
void NuMtlAnimate(float time, int paused);
void NuVpInit(void);
NUCAMERA *NuCameraCreate(void);
void NuCameraDestroy(NUCAMERA *camera);
void NuCameraSet(NUCAMERA *camera);
void NuCameraTransformScreen(NUVEC *d, NUVEC *v, int n, NUMTX *m);
NUMTX *NuCameraGetVPCMtx(void);
NUMTX *NuCameraGetVPCSMtx(void);
extern NUCAMERA global_camera;
extern int NuLgtHSurf[];
extern NUMTL *NuLgtSurf[];
extern NUMTL *NuLgtGreyNZMat;
void NuLightInit(void);
void NuLightMatInit(void);
void NuGobjInit(void);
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
#define SCE_GS_FRAME_1 0x4c
extern NUMTL **nurndr_forced_mtl_table;
extern RNDRSTREAM *rndrstream_ptl;
extern VARIPTR rndrstream_free;
extern sceGsFrame cur_rt;
extern int nurndr_pixel_width;
extern int nurndr_pixel_height;
extern int PS2_VCNTR_X;
extern int PS2_VCNTR_Y;
void *NuScratchAlloc32(int size);
void NuScratchRelease(void);
void *vpDmaTag_CntEx(void *ptr, unsigned int vif0, unsigned int vif1);
void *vpDmaTag_Close(void *ptr);
void *vpDmaTag_Next(void *ptr, void *next);
void *vtBeginDirect(void *ptr, int flg);
void *vtCloseDirect(void *ptr);
void *gsBeginGifPacket(void *ptr, int nloop, int eop, int pre, int prim, int flg, int nreg, ...);
void *gsCloseGifPacket(void *ptr);
void NuRndrStreamLink(RNDRSTREAM *stream);
void NuRndrStreamSetMisc(RNDRSTREAM *stream);
void NuRndrSetRTarget(RNDRSTREAM *stream, int target);
int NuRndrStreamAddMtl(RNDRSTREAM *stream, NUMTL *mtl);
void NuRndrSetHalfPixel(RNDRSTREAM *stream, int enable);
void NuRndrRectUVStream(RNDRSTREAM *stream, int x, int y, int w, int h, float u0, float v0, float u1, float v1, int z, int colour);
void NuRndrParticleGroup(uv1debdata *chunk, PartHeader *header, NUMTL *mtl, NUMTX *mtx, int flags, float time, float sx, float sy, float grav);
void NuRndrInitEx(int size);
int NuRndrBeginScene(int target);
int NuRndrBeginSceneEx(int tid, int a, int b);
void NuRndrEndScene(void);
int NuRndrSwapScreen(int wait);
void NuRndrSwapStreamBuffers(void);
void *NuStreamGetOutputBuffer(int index); /* Parameter name is ours. */
void NuRndrClear(int flags, int colour, float depth);
void NuRndrGradClear(int flags, unsigned int top, unsigned int bottom, float depth);
void NuRndrSetAmbientLight(NUVEC *colour);
int NuRndrSetDirectionalLights(NUVEC *dir0, NUCOLOUR3 *colour0, NUVEC *dir1, NUCOLOUR3 *colour1, NUVEC *dir2, NUCOLOUR3 *colour2);
void NuRndrLine3d(NUVTX_TC1 *vertices, NUMTL *mtl, NUMTX *m);
void NuRndrLine2di(int x0, int y0, int x1, int y1, NUCOLOUR32 colour, NUMTL *mtl);
void NuRndrLineStrip2di(int *points, float *uvs, int count, NUCOLOUR32 colour, NUMTL *mtl);
void NuRndrTriStrip2di(int *points, float *uvs, int count, int colour, NUMTL *mtl);
int NuRndrTriStrip3dClip(NUVTX_TC1 *vertices, int count, int flags, NUMTL *mtl);
void NuRndrRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl);
void NuRndrLineRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl);
void NuRndrGradRect2di(int x, int y, int w, int h, NUCOLOUR32 *colours, NUMTL *mtl);
void NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, NUMTL *mtl);
enum { FNT_LEFT, FNT_RIGHT, FNT_CENTRE };
extern int NuFntHeight, NuFntBase;
void NuFntSet(NUFNT *font);
void NuFntSetPen(NUCOLOUR32 colour);
void NuFntScale(int w, int h);
void NuFntMoveAbs(int x, int y);
void NuFntPrint(char *format, ...);
void NuFntPrintEx(int x, int y, int align, char *format, ...);
int NuFntPrintLen(char *format, ...);

/* Sound */
/* Our name and field names for the 3D looping sound slot table NuSndLoopInfo. */
typedef struct {
    NUVEC *pos;
    short active;
    short chan;
    short timer;
    short pitch;
    short vol_l;
    short vol_r;
} NuSoundLoopInfo;
/* Our names for the limits of the sound driver and its RPC buffers. */
#define NU_SPU_CHANNELS 48
#define NU_SOUND_LOOPS 8
#define NU_SOUND_WORDS 1024

extern int nusound_irx_loaded;
extern float nusound_fade_start;
extern float nusound_fade_end;
extern int nusound_dpl_enabled;
extern int nusound_enabled;
extern int IOP_Cnt;
extern int SOUND_STEREO_READY_FLAG;
extern int SOUND_CD_STATUS;
extern int SOUND_SPU_ADDR;
extern int SOUND_STREAM_CD_ACCESS;
extern int SOUND_IOP_REQUEST_LOAD;
extern int SOUND_STREAM_STATUS;
extern int SOUND_SFX_TRANSFER_STATUS;
extern int SOUND_SFX_TRANSFER_END;
extern int SOUND_SHUTOFF_STATUS;
extern volatile unsigned char SOUND_SPUKeyStatus[NU_SPU_CHANNELS];
extern int SChan;
extern int Attack;
extern int Release;
extern int SOUND_STREAM_SPU_CHAN[4];
extern int SOUND_STREAM_ID[4];
extern int SOUND_STREAM_SPU_ADDR[4];
extern int SOUND_STREAM_PLAY_HALF[4];
extern int SOUND_STREAM_ENV[4];
extern NuSoundLoopInfo NuSndLoopInfo[NU_SOUND_LOOPS];
extern unsigned short senddata[NU_SOUND_WORDS];
extern short IOPCommandData[NU_SOUND_WORDS];
extern volatile int sbuff2[128];
extern NUVEC *NuSoundListenPos;
extern int NuSndSteroPitch;

void NuSoundInit(NUSOUND_FILENAME_INFO *files);
void NuSoundInitEx(NUSOUND_FILENAME_INFO *files, int count);
void NuSoundLocalSet(NUSOUND_FILENAME_INFO *files, int count, int first);
void NuSoundSetGlobalDat(char *name);
void NuSoundSetLocalDat(char *name);
int NuSoundApply3d(NUVEC *pos, int *left, int *right);
void NuSoundUpdate(void);
void NuSoundFlushLoops(void);
void NuSoundPlay(int id, int left, int right, int pitch);
void NuSoundPlayChan(int id, int left, int right, int pitch, int channel);
void NuSoundPlay3d(NUVEC *pos, int id, int left, int right, int pitch);
void NuSoundPlay3dChan(NUVEC *pos, int id, int left, int right, int pitch, int channel);
void NuSoundPlayStereo(int id_l, int id_r, int left, int right, int pitch);
void NuSoundPlayStereo2(int id_l, int id_r, int left, int right, int pitch);
void NuSoundPlay3dLoopSfx(NUVEC *pos, int id, int left, int right, int pitch);
int NuSoundKeyStatus(int channel);
void NuSoundKillAllAudio(void);
int NuSoundStopStream(int stream);
int NuSoundSetChannelPitch(int channel, int pitch, int stereo);
int NuSoundGetSteroPitch(void);
void NuSoundListener(NUVEC *pos);
void NuSoundSetMaxSamples(int max_samples);
int SOUND_FindFreeSPUChannel(unsigned int first, unsigned int last);
int SOUND_StopSound(int channel);
int SOUND_SetChannelVolume(int channel, int left, int right);
int SOUND_SetChannelPitch(int channel, int pitch);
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
extern debkeydatatype debkeydata[];
extern debinftype *debtab[];
extern NUMTL *DebMat[];
extern float globaltime;
extern float timeincrement;
void DebrisSetup(VARIPTR *buffer, char *texture, int count);
int LookupDebrisEffect(char *name);
int LookupDebrisEffectPage(char *name, int page);
int DebAlloc(void);
void DebReAlloc(debkeydatatype *deb, int count);
void DebReAlloc2(debkeydatatype *deb);
void DebFreeInstantly(int *key);
void GenericDebinfoDmaTypeUpdate(debinftype *info);
void AddVariableShotDebrisEffectMtx3(int effect, NUVEC *pos, NUVEC *a, int count, NUMTX *m, NUMTX *n);
void Debris(int paused);
void DebrisDraw(int a, int b);
extern int NuRainKey, testrain;
extern NUMTX NuRainOld;
extern float NuRainFall;
extern int NuCamAngx, NuCamAngy, NuCamAngxEx;
extern int NuRainTwist, NuRainWob, NuRainInactive;

void NuRainProcess(int paused);
void NuRainDrawDrop(int x, int y, float size, float stretch, int alpha);
void NuRainDrawShape(float pitchCos);
void NuRainDraw(int vramAddr);
void NuRainSetFall(float fall);
void ParticleReset(void);
int edppLoadPage(char *name, int a, int b);
void edppDestroyAllParticles(void);
extern char saveload_prodcode[64];
extern char saveload_directory[64];
extern void *iconbuff;
extern saveload_status_enum saveload_status;
extern int saveload_error;
extern int saveload_cardtype;
extern int saveload_freespace;
extern int saveload_cardformatted;
extern int saveload_cardchanged;
extern int saveload_savepresent;
extern char fname[32];
extern char dname[32];
extern int saveload_slotid;
extern void *saveload_data;
extern int saveload_datasize;
extern char saveload_slotname[32];
extern int saveload_handle;

void saveloadInit(char *product, char *icon, char *title, unsigned short linebreak);
int saveloadGetDirectory(void);
int saveloadLoadIcon(char *filename, void *buffer);
int saveloadCheckCardPresent(void);
int saveloadCheckCardType(void);
int saveloadCheckCardFormatted(void);
int saveloadCheckCardFreeSpace(int size);
int saveloadCheckSlotsUsed(void);
int saveloadFormatCard(void);
int saveloadUnFormatCard(void);
int saveloadLoadSlot(int slot, void *buffer, int size);
int saveloadSaveSlot(int slot, void *buffer, int size);
int saveloadDeleteSlot(int slot);
void saveloadASCallEachFrame(void);
void saveloadASFormat(void);
void saveloadASLoad(int slot, void *buffer, int size);
void saveloadASSave(int slot, void *buffer, int size);
void saveloadASDelete(int slot);
int tbslotLastValue(int a, int b);

#endif
