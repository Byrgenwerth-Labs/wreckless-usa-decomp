#ifndef NU3D_H
#define NU3D_H
#include "nu2.h"

/* Local names for the file versions, flags and limits in the library. */
enum { ANIM_V1 = 1, ANIM_V2 = 2, ANIM_STEP = 1, CHUNK_SHIFT = 5 };
#define END_FRAME_EPSILON 0.01f
#define NU_FILE_MAX 0x7fffffff
#define REBASE(p,delta) ((p) ? (void *)((char *)(p) + (delta)) : NULL)
#define ALIGN_BUFFER(p) ((p)->intaddr = NU_ALIGN16((p)->intaddr))

/* Our name for the scale factors at the front of a small key array. */
typedef struct {
    float gradient, value;
    NUANIMKEYSMALL keys[1];
} NuSmallKeyArray;

int NuFileWriteFloat(NUFILE file, float value);
int NuFileWriteInt(NUFILE file, int value);
float NuFileReadFloat(NUFILE file);
int NuFileReadInt(NUFILE file);
void *NuStreamGetOutputBuffer(int size);
NUFILE NuMemFileOpen(void *buffer, int size, NUFILEMODE mode);

#define ANIM_CURVE_MARKER 3.4028234663852886e38f
int NuFileWriteChar(NUFILE file, char value);
int NuFileReadChar(NUFILE file);
void NuMtxSetRotateXYZVU0(NUMTX *mtx, NUIVEC *angles);
void NuMtxSetIdentity(NUMTX *mtx);
void NuMtxPreScaleVU0(NUMTX *mtx, NUVEC *scale);

enum { CURVE_ROTATE = 1, CURVE_SCALE = 8, CURVE_COMPENSATE = 16, CURVE_ORIENT = 32 };
enum { ADD_ROTATION = 1, ADD_POSITION = 2, ADD_SCALE = 4, LIMIT_X = 8, LIMIT_Y = 16, LIMIT_Z = 32 };
#define JOINT_LOCATOR 8
void NuMtxMulRVU0(NUMTX *dst, NUMTX *a, NUMTX *b);
void NuMtxScaleVU0(NUMTX *mtx, NUVEC *scale);

/* Our name for the state passed between the two scene loading stages. */
typedef struct {
    int size;
    void *base;
    VARIPTR *buffer;
    VARIPTR end;
    char *name;
} NuSceneLoad;

#define GSC_FILE_ALIGN 128
#define NU_ALIGN(n,a) (((n) + (a) - 1) & -(a))
#define NU_RAND_MASK 0x7fff
#define NU_INDEX_NONE 0xff
#define NU_TAG(a,b,c,d) ((a) | ((b)<<8) | ((c)<<16) | ((d)<<24))
#define NU_HGO_FILE NU_TAG('H','G','O','F')
#define NU_HGO_SET NU_TAG('H','G','O','0')
enum { HG_DYNAMIC, HG_BUFFER, HG_LOAD_MASK = 3 };
char *strstr(const char *text, const char *fragment);
int strcasecmp(const char *a, const char *b);
char *strlwr(char *s);
void NuMtxSetRotationX(NUMTX *m, int angle);
void NuMtxSetRotationY(NUMTX *m, int angle);
void NuMtxMulVU0(NUMTX *dst, NUMTX *a, NUMTX *b);
void NuMtlDetachMtl(NUMTL *mtl);
void NuTexAnimRemoveList(NUTEXANIM *list);
NUTEXANIMPROG *NuTexAnimProgFind(char *name);
void NuTexAnimEnvReset(NUTEXANIMENV *env);
int NuRndrGScnObj(NUGOBJ *obj, NUMTX *m);
int NuGobjApplyCrossFade(NUGOBJ *obj, short fade, int rate, NUCOLOURREF **ref);
int NuFileBeginBlkRead(NUFILE file, int tag);
int NuFileGetBlkSize(NUFILE file);
void NuFileEndBlkRead(NUFILE file);
void NuCvtSknInstFix(void *data);
void NuCvtSknInstRelocate(void *data, int offset);

#define NU_NAMES NU_TAG('N','T','B','L')
#define NU_TEXTURES NU_TAG('T','S','T','0')
#define NU_MATERIALS NU_TAG('M','S','0','0')
#define NU_TEXANIMS NU_TAG('T','A','S','0')
#define NU_COLLISIONS NU_TAG('C','O','L','L')
void NuGobjDestroy(NUGOBJ *obj);
void NuCvtSknInstUnFix(void *data);
char *ReadNuIFFNameTable(NUFILE file, int *size);
void ReadNuIFFTextureSet(NUFILE file, NUSCENE *scene);
void ReadNuIFFMaterialSet(NUFILE file, NUSCENE *scene);
void ReadNuIFFUnknown(NUFILE file);

NUGOBJ *ReadNuIFFGeom(NUFILE file, NUMTL **materials);
void NuTexAnimDestroy(NUTEXANIM *anim);
#define NU_TEX_HEADER NU_TAG('T','S','H','0')
#define NU_TEX_IMAGE NU_TAG('T','X','M','0')
#define NU_OBJECTS NU_TAG('O','B','J','0')
#define NU_SPLINES NU_TAG('S','S','T','0')
#define NU_SPECIALS NU_TAG('S','P','E','C')
#define NU_INSTANCES NU_TAG('I','N','S','T')
#define NU_INST_ANIMS NU_TAG('I','A','B','L')
#define NU_INST_IDS NU_TAG('I','N','I','D')
#define NU_PORTALS NU_TAG('P','O','R','T')
#define NU_BOUNDS NU_TAG('B','N','D','S')

#define MAX_NATIVE_TEXTURE 0x120000
extern int nugscn_generate_colourref;
extern int info_texturecount;
extern int info_texturesize;
extern int info_colourrefsize;
extern NUSPLINE *cvt_splines;
extern int cvt_numsplines;
extern NUVEC *cvt_spline_cvs;
extern NUVEC nugscn_gobj_min, nugscn_gobj_max;
extern int splcnt;
extern char *nametable_base, *nametable_free;
void NuFileBeginBlkWrite(NUFILE file, int tag, int alignment);
void NuFileEndBlkWrite(NUFILE file);
int NuFilePos(NUFILE file);
void *NuMemFileAddr(NUFILE file);
int NuMemFileSeek(NUFILE file, int offset, NUFILESEEK origin);
NUMTL *NuMtlRead(NUFILE file);
int NuTexImgSizeMM(NUTEXTYPE type, int width, int height, int mipmaps);
int NuTexPalSize(NUTEXTYPE type);
void NuNormalMapCreate(NUTEX *tex);
void NuTexSwizzelBits(NUTEX *tex);
int NuTexRecoverNativeData(int tid, void *buffer, int capacity);

extern VARIPTR rndrstream_free;
void NuRndrStreamLink(RNDRSTREAM *stream);

#define NU_NO_MATERIAL (-1)
#define NU_NO_TEXTURE (-1)
#define NU_MATERIAL_INDEX_MAX 0xffff
/* Our labels for the two effects with a second material. */
enum { NU_FX_PAIR_A = 0x8a, NU_FX_PAIR_B = 0x8d };
#define FIX_RELATIVE(field) ((field) = (field) ? (void *)((char *)&(field) + (int)(field)) : NULL)
extern int in_protected_bit, nugscn_mtlupdate_enabled;
extern int (*NuMtlReadEvent)(NUMTL *mtl);
void NuDisableVBlank(void);
void NuEnableVBlank(void);
void NuMtlAdd(NUMTL *mtl);
void NuTexAnimAddList(NUTEXANIM *list);
NUTEXANIMENV *NuTexAnimEnvCreate(VARIPTR *ptr, NUMTL *mtl, short *tids, NUTEXANIMPROG *prog);
int NuFileReadShort(NUFILE file);

extern int gscn_dbg, gscn_showsplines;
extern float global_windspeed, global_windscale;
unsigned int NuRndrGlobalFrameCount(void);
#define WIND_RANGE 65535.0f
#define WIND_PI 3.142f
#define NU_GEOM_SET NU_TAG('G','S','T','0')
#define NU_NODE_SET NU_TAG('N','S','T','0')
#define NU_ANIMLIB NU_TAG('A','L','I','B')
#define NU_PRELIGHT NU_TAG('P','L','G','T')
#define NU_SCENE NU_TAG('N','U','2','0')
#define NU_GSCENE NU_TAG('G','S','C','0')
#define NU_TEXTURES2 NU_TAG('T','S','T','2')
#define NU_MATERIALS2 NU_TAG('M','S','0','2')

#define GSC_ADDRESS_COUNT 16384
#define GSC_MAX_INSTANCES 4000
#define GSC_SPLINE_BYTES 0x80000
#define GSC_NAME_BYTES 0x4000
#define GSC_DMA_BYTES 0x400000
extern int info_pktcnt, info_tristripcount, info_tricount, info_stripcount;
void NuFileInitAddress(int count);
int NuFileWriteAddress(NUFILE file, void *address);
void NuFileSetAddress(NUFILE file, void *address);
int NuFileAlign(NUFILE file, int mask);
void NuFilePatchAddress(NUFILE file);
void NuFileTidyAddress(void);
void NuMemFileClose(NUFILE file);
void NuRndrSplineSearch(NUGSCENE *scene);

#define GSC_COLOUR_BYTES 0x100000
#define GSC_BATCH_INDICES 6000
#define GSC_EXTREME 3.4028234663852886e38f
#define GSC_DMA_NEXT 0x20
#define GSC_DMA_RETURN 0x60
#define GSC_GEOM_HEADER 16
/* Our name for the byte overlay used in colour conversion. */
typedef union {
    unsigned int value;
    struct { unsigned char r, g, b, a; } component;
} NuVertexColour;
extern int cvtvtx_prelight_nsets;
extern sceDmaTag *nucvtgeo_lasttag;
void NuCvtGeoBeginColourRef(void *data);
char *NuCvtGeoEndColourRef(void);
void NuCvtGeoSetColourRefOffset(int offset);
void NuCvtGeoFixup(NUCOLOURREF *ref, void *base);
void NuCvtCalcFastPoint(NUVEC *min, NUVEC *max, NUMTL *mtl);
sceDmaTag *vpDmaTag_Ret(sceDmaTag *tag);
void NuCvtDmaFaceOn(VARIPTR *dma, NUFACEON *faces, int count, int sets, NUCOLOUR32 *colours, NUMTL *mtl);
void NuCvtDmaFaceY(VARIPTR *dma, NUFACEON *faces, int count, int sets, NUCOLOUR32 *colours, NUMTL *mtl);
int NuCvtTriStreamCFromIdx(VARIPTR *dma, NUVTX_TC1 *vertices, short *indices, int count, NUMTL *mtl);
int NuCvtDmaTriCFromIdx(VARIPTR *dma, NUVTX_TC1 *vertices, int sets, NUCOLOUR32 *colours,
                          short *indices, int count, NUMTL *mtl);
int NuCvtTriStripStreamCFromIdx(VARIPTR *dma, NUVTX_TC1 *vertices, short *indices, int count, NUMTL *mtl);
int NuCvtDmaTriStripCFromIdx(VARIPTR *dma, NUVTX_TC1 *vertices, int sets, NUCOLOUR32 *colours,
                          short *indices, int count, NUMTL *mtl);

/* Our names for packed GHG records. Header offsets are relative to the start
 * of the file. A mesh stops before NUGOBJ.colourref and a part before
 * NUGEOM.tristream. The two formats share their leading fields. */
typedef struct {
    int size, version;
    int numtid, textures;
    int nummtl, materials;
    int num_joints, joints, T, INV_WT;
    int num_joint_ixs, joint_ixs;
    int string_table, string_table_size;
    int num_poi_ixs, poi_ixs;
    int num_points_of_interest, points_of_interest;
    int num_layers, layers, shadow_data;
    float sphere_radius, sphere_yoff;
    NUVEC min, max;
    float cylinder_yoff, cylinder_height, cylinder_radius;
    int collision_data;
    float tbrdist;
    int numtexanims, texanims;
} NuGHGHeader;

typedef struct {
    NUGOBJ *sysnext, *syslast;
    NUGOBJTYPE type;
    int geom, faceon_geom;
    float r, r2;
    NUVEC min, max, cntr;
    float cntr_r, cntr_r2;
    int flags, next_gobj;
    NUVEC origin;
} NuGHGObject;

typedef struct {
    int next, material, dmastream, skindma;
} NuGHGPart;

void NuAnimDataWrite(NUFILE file, NUANIMDATA *anim);
NUANIMDATA *NuAnimDataRead(NUFILE file);
void NuAnimDataDestroy(NUANIMDATA *anim);
void NuAnimDataChunkDestroy(NUANIMDATACHUNK *chunk);
NUANIMDATA *NuAnimDataLoad(char *name);
NUANIMDATA *NuAnimDataFixPtrs(NUANIMDATA *anim, int offset);
NUANIMDATA2 *NuAnimData2FixPtrs(NUANIMDATA2 *anim, int offset);
void NuAnimKeyWrite(NUFILE file, NUANIMKEY *key);
void NuAnimCurveWrite(NUFILE file, NUANIMCURVE *curve);
void NuAnimCurveDestroy(NUANIMCURVE *curve);
float NuAnimCurveCalcVal2(NUANIMCURVE *curve, NUANIMTIME *time);
float NuAnimCurve2CalcVal(NUANIMCURVE2 *curve, NUANIMTIME *time, NUANIMKEYTYPES type);
void NuAnimCurveSetWrite(NUFILE file, NUANIMCURVESET *set);
void NuAnimCurveSetDestroy(NUANIMCURVESET *set, int free_curves);
void NuAnimCurveSetApplyBlendToJoint2(NUANIMCURVESET *set, NUANIMTIME *time,
        NUANIMCURVESET *set2, NUANIMTIME *time2, float blend,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust);
void NuAnimCurve2SetApplyBlendToJoint2(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time,
        NUANIMCURVE2 *curves2, char *types2, char flags2, NUANIMTIME *time2, float blend,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust);
void NuAnimCurveSetApplyToJoint2(NUANIMCURVESET *set, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust);
void NuAnimCurve2SetApplyToJoint(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust);
void NuAnimCurveSetApplyToJointBasic(NUANIMCURVESET *set, NUANIMTIME *time,
        NUJOINTDATA *joint, NUVEC *scale, NUVEC *parent, NUMTX *m, NUJOINTANIM *adjust);
void NuAnimCurveSetApplyToMatrix(NUANIMCURVESET *set, NUANIMTIME *time, NUMTX *m);
void NuAnimCurve2SetApplyToMatrix(NUANIMCURVE2 *curves, char *types, char flags, NUANIMTIME *time, NUMTX *m);
NUANIMDATA *NuAnimDataLoadBuff(char *name, VARIPTR *buffer, VARIPTR *end);
void NuAnimDataCalcTime(NUANIMDATA *anim, float time, NUANIMTIME *sample);
void buildBitCountTable(void);
NUANIMDATA *NuAnimDataCreate(int nchunks);
NUANIMCURVESET *NuAnimCurveSetCreate(int ncurves);
NUANIMCURVE *NuAnimCurveCreate(int numkeys);
NUANIMCURVE *NuAnimCurveRead(NUFILE file);
int NuAnimKeyRead(NUFILE file, NUANIMKEY *key);
int NuAnimDataFindVersion(char *name);
NUANIMDATA2 *NuAnimData2LoadBuffEx(char *name, VARIPTR *buffer, VARIPTR *end, NUANIMDATAHDR **header);
NUANIMDATA2 *NuAnimData2Relocate(NUANIMDATAHDR **header, VARIPTR *buffer);
void NuAnimData2CalcTime(NUANIMDATA2 *anim, float time, NUANIMTIME *sample);
NUANIMDATACHUNK *NuAnimDataChunkCreate(int numnodes);
void NuAnimCurveScale(NUANIMCURVE *curve, float scale, float offset);
int NuGScnConvertScene(char *output, char *input);
NUGSCENE *NuGScnDuplicate(NUGSCENE *scene, VARIPTR *buffer);
void ReadNuIFFTexAnimSet(NUFILE file, NUGSCENE *scene, short *tids);
int NuGScnLoad(VARIPTR *buffer, VARIPTR end, char *name);
void DbgBlkType(int tag);
NUGSCENE *NuGScnLoadFix(void);
void NuGScnRndr3(NUGSCENE *scene);
void NuGScnAddExt(NUGSCENE *scene, int count, NUSPECIAL *specials);
void NuSplineGetRandomPoint(NUGSPLINE *spline, NUVEC *point);
void NuGScnSetTmpWkspc(VARIPTR start, VARIPTR end);
void NuGScnSetCfg(NUGSCFG *cfg);
void NuGScnTranslate(NUGSCENE *scene, NUVEC *offset);
int NuExtSpecialDuplicate(NUHSPECIAL *dst, NUHSPECIAL *src);
void NuExtSpecialDelete(NUHSPECIAL *handle);
void NuGSceneSetCrossFade(NUGSCENE *scene, short fade, short rate);
void NuGSceneProcessCrossFade(NUGSCENE *scene);
void NuGScnMtlUpdate(NUGSCENE *scene);
int NuSpecialFindMulti(NUGSCENE *scene, NUHSPECIAL *handles, char *name);
void NuSpecialGetPos(NUHSPECIAL *handle, NUVEC *pos);
int NuSplineFindAllSub(NUGSCENE *scene, char *name, NUGSPLINE **out, int limit);
void NuSceneReAssignTexAnims(NUTEXANIM *anim, int count);
int FindSplinePtSize(char *name);
void NuHGobjPOIMtx(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out);
void NuHGobjPOIMtxFromIX(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out);
void NuHGobjJointMtx(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out);
char *NuGHGWriteGobj(char *base, char *ptr, NUHGOBJ *owner, NUGOBJ *obj, NUGOBJ **first);
void NuGHGWrite(NUHGOBJ *obj, char *name, int capacity);
NUHGOBJ *NuGHGRelocate(NUHGOBJ *source, VARIPTR *buffer);
int NuHGobjBoundingBoxToLine(NUHGOBJ *obj, NUMTX *world, NUVEC *start, NUVEC *end, float radius);
int NuHGobjPOIMtxWithCheck(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out);
NUPOINTOFINTEREST *NuHGobjGetPOI(NUHGOBJ *obj, unsigned char id);
int NuHGobjJointMtxWithCheck(NUHGOBJ *obj, unsigned char id, NUMTX *world, NUMTX *joints, NUMTX *out);
int NuHGobjBoundingSphereToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius);
int NuHGobjBoundingBoxToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius);
int NuHGobjBoundingCylinderToSphere(NUHGOBJ *obj, NUMTX *m, NUVEC *centre, float radius);
int NuHGobjBoundingSphereToLine(NUHGOBJ *obj, NUMTX *m, NUVEC *start, NUVEC *end, float radius);
int NuHGobjCollideSphere(NUHGOBJ *obj, NUMTX *m, NUMTX *joints, NUVEC *centre, float radius, NUVEC *hit);
NUHGOBJ *NuHGobjReadForCutScene(NUFILE file, NUCUTSCENE *scene);
void NuGHGFixupGobj(char *base, NUGOBJ *obj, NUHGOBJ *owner);
void NuGHGRelocateGobj(char *base, char *old, NUGOBJ *obj);
#endif
