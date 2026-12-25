// library.h -- the library functions the game calls: the C library, Sony's kernel, and nu2, Traveller's Tales' own library
//
// Written by hand: the debug info has no prototypes for them, and no SDK header was at hand. They are written down from
// knowledge of the libraries' public interfaces, with the types of types.h. What a matching call confirms is the number of
// parameters and which are int, 64-bit, float or pointer; not const, not signedness, not what a pointer points to.
// Add a function here when a new one turns up. The line ends with the semicolon: the draft tool overlooks a prototype with a comment behind it.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

// C library
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
size_t strlen(const char *s);
int rand(void);
void exit(int status);

// Sony kernel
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
extern int _gp;    // set by the linker; its address is a thread's $gp
// the end of an interrupt handler: waits for its writes and allows interrupts again (thread.c has both instructions on one line). The name is that of Sony's eekernel.h
#define ExitHandler() __asm__ volatile("sync.l; ei")
#define BREAKPOINT() __asm__ volatile("break")    // stops the program for a debugger. Our name

// The buttons in paddata (held) and paddata_db (just pressed) of NUPAD. The names are those of Sony's libpad.h, written from memory
#define SCE_PADL2 0x0001
#define SCE_PADR2 0x0002
#define SCE_PADL1 0x0004
#define SCE_PADR1 0x0008
#define SCE_PADRup 0x0010       // triangle
#define SCE_PADRright 0x0020    // circle
#define SCE_PADRdown 0x0040     // cross
#define SCE_PADRleft 0x0080     // square
#define SCE_PADselect 0x0100
#define SCE_PADstart 0x0800
#define SCE_PADLup 0x1000
#define SCE_PADLright 0x2000
#define SCE_PADLdown 0x4000
#define SCE_PADLleft 0x8000

// Macros of ours, for expressions that repeat so exactly that there must have been one. The names aren't recorded. MIN and MAX compare with
// <= and >=: drafts use these forms, and a matching function is what confirms one
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define SIGN(x) ((x) < 0 ? -1 : (x) > 0 ? 1 : 0)
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define DEG2RAD(x) ((x) * 3.1415927f / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / 3.1415927f)
// A colour, each part from 0 to 255; alpha is 0x80 for opaque. Our name. nu2 or the game probably had such a macro: ingame.c has the masks around a
// fixed number, too
#define COLOUR32(r, g, b, a) ((((a) & 0xFF) << 24) | (((b) & 0xFF) << 16) | (((g) & 0xFF) << 8) | ((r) & 0xFF))

// ---------------------------------------------------------------- nu2, Traveller's Tales' own library
//
// The debug info has its types and the names of its functions, but no prototypes. These follow from the calls: which registers each argument
// goes through, and what becomes of the result. The names of the parameters are guesses, and so is what a pointer points to where no type says it.

// Reports an error: NuErrorProlog notes the place and returns the function that prints the message. nu2 had a macro for the first call. Its name isn't
// recorded. The file and the line are numbers and texts of the original's code, so __FILE__ and __LINE__ can't be used.
typedef void NuErrorFn(char *format, ...);
NuErrorFn *NuErrorProlog(char *file, int line);

// memory
void *NuMemAllocFn(int size, char *file, int line);
void NuMemFreeFn(void *p, char *file, int line);
void NuMemDumpFn(int count);

// numbers, vectors and matrices. Angles are ints; a whole circle is 0x10000
extern float NuTrigTable[32768];    // the sine, one entry for every second step of an angle

// The sine and the cosine from that table, for an angle with 0x10000 to the circle. Our names: nu2 probably had such macros
#define SIN16(angle) NuTrigTable[((int) (angle) >> 1) & 0x7FFF]
#define COS16(angle) SIN16((angle) + 0x4000)

extern NUMTX numtx_identity;
void NuTrigInit(void);
int NuAtan2D(float dy, float dx);
float NuFabs(float x);
float NuFsqrt(float x);
float NuFrsqrt(float x, float y);
void NuRandSeed(int seed);
float NuRandFloat(void);
void NuVecAdd(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecSub(NUVEC *d, NUVEC *a, NUVEC *b);
void NuVecCross(NUVEC *d, NUVEC *a, NUVEC *b);
float NuVecDot(NUVEC *a, NUVEC *b);
float NuVecMag(NUVEC *v);
float NuVecMagSqr(NUVEC *v);
void NuVecNorm(NUVEC *d, NUVEC *v);
void NuVecRotateY(NUVEC *d, NUVEC *v, int angle);
void NuVecRotateZ(NUVEC *d, NUVEC *v, int angle);
void NuVecMtxRotate(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m);
void NuVecInvMtxTransform(NUVEC *d, NUVEC *v, NUMTX *m);
int NuLineLineIntersect(NUVEC *a, NUVEC *b, NUVEC *c, NUVEC *d, float *s, float *t);
void NuMtxMul(NUMTX *d, NUMTX *a, NUMTX *b);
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

// texts and files
void NuStrCpy(char *dst, char *src);
void NuStrCat(char *dst, char *src);
int NuStrLen(char *s);
void NuFileInit(int device);
NUFILE NuFileOpen(char *name, NUFILEMODE mode);
int NuFileOpenSize(NUFILE file);
int NuFileRead(NUFILE file, void *buffer, int size);
int NuFileWrite(NUFILE file, void *buffer, int size);
void NuFileClose(NUFILE file);
int NuFileSize(char *name);
int NuFileLoadBuffer(char *name, void *buffer, int size);
NUDATHDR *NuDatOpen(char *name, VARIPTR *buffer, int *size);
void NuDatSet(NUDATHDR *dat);

// the machine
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
void NuIntRemVBlankE(NUINTHANDLER *handler);
void ResetSkinning(void);
int NuPlayVideo(char *name, nuplayvideohandler *handler, VARIPTR *buffer, VARIPTR *end);
int sceGsSyncV(int mode);
int ResumeThread(int id);

// textures, materials, cameras and lights
void NuTexInit(void);
int NuTexCreate(NUTEX *tex);
int NuTexCreateNative(void *tex);
NUTEX *NuTexReadBitmap(char *name);
void NuTexDestroy(int tid);
void NuMtlInit(void);
NUMTL *NuMtlCreate(int count);
void NuMtlUpdate(NUMTL *mtl);
void NuMtlDestroy(NUMTL *mtl);
void NuMtlAnimate(float time, int paused);
void NuVpInit(void);
NUCAMERA *NuCameraCreate(void);
void NuCameraSet(NUCAMERA *camera);
void NuCameraTransformScreen(NUVEC *d, NUVEC *v, int n, NUMTX *m);
void NuLightInit(void);
void NuLightMatInit(void);

// objects, scenes and animations
void NuGobjInit(void);
NUGSCENE *NuGScnRead(VARIPTR *buffer, VARIPTR end, char *name);
void NuGScnRemove(NUGSCENE *scene);
void NuGScnUpdate(NUGSCENE *scene, float time);
void NuGScnRndr(NUGSCENE *scene);
void NuGScnRndr2(NUGSCENE *scene, float alpha);
int NuSpecialFind(NUGSCENE *scene, NUHSPECIAL *special, char *name);
void NuSpecialGetMtx(NUHSPECIAL *special, NUMTX *m);
int NuSpecialDrawAt(NUHSPECIAL *special, NUMTX *m);
// attributes (NUSPECIALATTR) with their values, NUSP_END at the end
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

// drawing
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
void NuRndrTriStrip2di(int *points, float *uvs, int count, int colour, NUMTL *mtl);
int NuRndrTriStrip3dClip(NUVTX_TC1 *vertices, int count, int flags, NUMTL *mtl);
void NuRndrRect2di(int x, int y, int w, int h, int colour, NUMTL *mtl);
void NuRndrRectUV2di(int x, int y, int w, int h, float u0, float v0, float u1, float v1, int colour, NUMTL *mtl);
void NuFntScale(int w, int h);
void NuFntMoveAbs(int x, int y);
void NuFntPrint(char *format, ...);

// sound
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
// the original called it without a prototype
int SOUND_FindFreeSPUChannel(int first, int last);
void SOUND_StopSound(int channel);
void SOUND_SetChannelVolume(int channel, int left, int right);
void SOUND_SetChannelPitch(int channel, int pitch);
void SOUND_Pause(void);
void SOUND_Resume(void);

// nu2's gamelib: the ground, particles and saved games
extern NUVEC ShadNorm;    // the normal of the ground that NewShadow and NewRayCast found last
short *terraininit(int situation, VARIPTR *buffer, int a, int b, char *name, NUGSCENE *scene, int flags);
void TerrainSetCur(void *terrain);
void TerrainPlatformNewUpdate(void);
void TerrainPlatformOldUpdate(void);
int NewRayCast(NUVEC *start, NUVEC *ray, float radius, int flags);
// the height of the ground; 2000000 if there is none
float NewShadow(NUVEC *pos, float size, float a, int flags);
// the kind of ground that NewShadow found: 11 is water, 15 to 20 are kinds in tunnels
int ShadowInfo(void);
void DebrisSetup(VARIPTR *buffer, char *texture, int count);
int LookupDebrisEffect(char *name);
void AddVariableShotDebrisEffectMtx3(int effect, NUVEC *pos, NUVEC *a, int count, NUMTX *m, NUMTX *n);
void Debris(int paused);
void DebrisDraw(int a, int b);
void ParticleReset(void);
// the original called it without a prototype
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
