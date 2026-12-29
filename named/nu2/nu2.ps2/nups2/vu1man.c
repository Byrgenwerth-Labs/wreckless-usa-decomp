#include "nups2.h"

#define VU_FILE "..\\nu2.ps2\\nups2\\vu1man.c"
#define VU1_FLOAT_REGS 0x400
#define VU1_SPECIAL_REGS 0x420
#define VF_COUNT 32
#define VS_COUNT 16

/* Both entry points load the same pair of programs. */
static inline void LoadDefaultPrograms(void)
{
    FlushCache(WRITEBACK_DCACHE);
    VU1_DmaWrite(vu_load_xform_mpg, 1);
    VU1_DmaWrite(vu_load_tric_mpg, 1);
    NuDebugMsgProlog(VU_FILE, 56)("Loaded default mpg");
}

/* Install the default VU1 microprograms. */
void NuPs2InitVU(void)
{
    LoadDefaultPrograms();
}

/* Dump VU1 vector registers using the original VU0 register window assembly. */
void VU1_DisplayFRegs(void)
{
    sceVu0FVECTOR v __attribute__((aligned(16)));
    int i;

    asm("ctc2 %0,$vi01" : : "r"(VU1_FLOAT_REGS));
    for (i = 0; i < VF_COUNT; i++) {
        asm("vlqi.xyzw $vf02,($vi01++)\n\tsqc2 $vf02,%0" : "=m"(v));
        NuDebugMsgProlog(VU_FILE, 18)("vf%02d:%f %f %f %f", i, v[0], v[1], v[2], v[3]);
    }
}

/* Dump VU1 special registers using the original VU0 register window assembly. */
void VU1_DisplaySRegs(void)
{
    sceVu0IVECTOR v __attribute__((aligned(16)));
    int i;

    asm("ctc2 %0,$vi01" : : "r"(VU1_SPECIAL_REGS));
    for (i = 0; i < VS_COUNT; i++) {
        asm("vlqi.xyzw $vf02,($vi01++)\n\tsqc2 $vf02,%0" : "=m"(v));
        NuDebugMsgProlog(VU_FILE, 37)("vs%02d : %08x %08x %08x %08x", i, v[0], v[1], v[2], v[3]);
    }
}

/* Upload the transform and triangle microprograms. */
void VU1_LoadXD(void)
{
    LoadDefaultPrograms();
}
