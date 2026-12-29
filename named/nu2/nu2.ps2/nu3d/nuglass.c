#include "nu3d.h"

#define GLASS_PRI_MASK 0xfff0
#define GLASS_CC 2

static int nuglass_init = 0;
int nuglass_rt = 0;
NUMTL *nuglass_copy_mtl = NULL;
float nuglassu1 = 0.0f, nuglassv1 = 0.0f;
static NUMTLPRICBINFO nuglass_cb_info;

/* Copy the screen before drawing glass. */
static void NuGlassCopyFn(RNDRSTREAM *stream)
{
    NuRndrCopyScreen(stream);
}

/* Remove the glass callback and release the screen copy. */
void NuGlassClose(void)
{
    if (nuglass_init) {
        NuMtlRemovePriCallBack(&nuglass_cb_info);
        NuRndrCopyScreenTerminate();
        nuglass_init = 0;
    }
}

/* Register the screen copy at the pre-glass material priority. */
void NuGlassInit(int mask)
{
    if (!nuglass_init) {
        nuglass_rt = NuRndrCopyScreenInit();
        memset(&nuglass_cb_info, 0, sizeof(nuglass_cb_info));
        nuglass_cb_info.cb = NuGlassCopyFn;
        nuglass_cb_info.pri = numtl_sortpri_pre_glass;
        nuglass_cb_info.primask = GLASS_PRI_MASK;
        nuglass_cb_info.cc = GLASS_CC;
        NuMtlAddPriCallBack(&nuglass_cb_info, mask);
        nuglass_init = 1;
    }
}
