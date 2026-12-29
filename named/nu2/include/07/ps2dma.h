#ifndef PS2DMA_H
#define PS2DMA_H
#include "nups2.h"

/* Our labels for GS register IDs, VIF opcodes and UNPACK formats. */
enum {
    GSREG_PRIM = 0x00,
    GSREG_RGBAQ = 0x01,
    GSREG_ST = 0x02,
    GSREG_UV = 0x03,
    GSREG_XYZF2 = 0x04,
    GSREG_XYZ2 = 0x05,
    GSREG_FOG = 0x0a,
    GSREG_XYZF3 = 0x0c,
    GSREG_XYZ3 = 0x0d,
    GSREG_XYOFFSET_1 = 0x18,
    GSREG_XYOFFSET_2 = 0x19,
    GSREG_PRMODECONT = 0x1a,
    GSREG_PRMODE = 0x1b,
    GSREG_TEX0_1 = 0x06,
    GSREG_TEX0_2 = 0x07,
    GSREG_TEX1_1 = 0x14,
    GSREG_TEX1_2 = 0x15,
    GSREG_TEX2_1 = 0x16,
    GSREG_TEX2_2 = 0x17,
    GSREG_TEXCLUT = 0x1c,
    GSREG_SCANMSK = 0x22,
    GSREG_MIPTBP1_1 = 0x34,
    GSREG_MIPTBP1_2 = 0x35,
    GSREG_MIPTBP2_1 = 0x36,
    GSREG_MIPTBP2_2 = 0x37,
    GSREG_CLAMP_1 = 0x08,
    GSREG_CLAMP_2 = 0x09,
    GSREG_TEXA = 0x3b,
    GSREG_FOGCOL = 0x3d,
    GSREG_TEXFLUSH = 0x3f,
    GSREG_SCISSOR_1 = 0x40,
    GSREG_SCISSOR_2 = 0x41,
    GSREG_ALPHA_1 = 0x42,
    GSREG_ALPHA_2 = 0x43,
    GSREG_DIMX = 0x44,
    GSREG_DTHE = 0x45,
    GSREG_COLCLAMP = 0x46,
    GSREG_TEST_1 = 0x47,
    GSREG_TEST_2 = 0x48,
    GSREG_PABE = 0x49,
    GSREG_FBA_1 = 0x4a,
    GSREG_FBA_2 = 0x4b,
    GSREG_FRAME_1 = 0x4c,
    GSREG_FRAME_2 = 0x4d,
    GSREG_ZBUF_1 = 0x4e,
    GSREG_ZBUF_2 = 0x4f,
    GSREG_BITBLTBUF = 0x50,
    GSREG_TRXPOS = 0x51,
    GSREG_TRXREG = 0x52,
    GSREG_TRXDIR = 0x53,
    GSREG_HWREG = 0x54,
    GSREG_SIGNAL = 0x60,
    GSREG_FINISH = 0x61,
    GSREG_LABEL = 0x62,
    GSREG_NOP = 0x7f
};
enum {
    VT_NOP = 0x00,
    VT_STCYCL = 0x01,
    VT_OFFSET = 0x02,
    VT_BASE = 0x03,
    VT_ITOP = 0x04,
    VT_STMOD = 0x05,
    VT_MSKPATH3 = 0x06,
    VT_MARK = 0x07,
    VT_FLUSHE = 0x10,
    VT_FLUSH = 0x11,
    VT_FLUSHA = 0x13,
    VT_MSCAL = 0x14,
    VT_MSCNT = 0x17,
    VT_MSCALF = 0x15,
    VT_STMASK = 0x20,
    VT_STROW = 0x30,
    VT_STCOL = 0x31,
    VT_MPG = 0x4a,
    VT_DIRECT = 0x50,
    VT_DIRECTHL = 0x51
};
enum {
    UNPACK_S_32 = 0x00,
    UNPACK_S_16 = 0x01,
    UNPACK_S_8 = 0x02,
    UNPACK_V2_32 = 0x04,
    UNPACK_V2_16 = 0x05,
    UNPACK_V2_8 = 0x06,
    UNPACK_V3_32 = 0x08,
    UNPACK_V3_16 = 0x09,
    UNPACK_V3_8 = 0x0a,
    UNPACK_V4_32 = 0x0c,
    UNPACK_V4_16 = 0x0d,
    UNPACK_V4_8 = 0x0e,
    UNPACK_V4_5 = 0x0f
};
#define VT_OP(tag) (((tag) & 0x7f000000) >> 24)
#define VT_UNPACK_FMT(tag) (((tag) & 0x0f000000) >> 24)
#define VT_IMM(tag) ((tag) & 0xffff)
#define VT_NUM(tag) (((tag) >> 16) & 0xff)
#define VT_NUM_MASK 0x00ff0000
#define VT_UNPACK_MASK 0x60000000
#define VT_TOPS 0x8000
#define VT_UNSIGNED 0x4000
#define VT_DEST_MASK 0x3ff
#define VT_MAX_COUNT 256
#define VT_DUMP_LEVEL 5
#define VT_GIF_LEVEL 7
#define VT_DUMP_COUNT 10
#define GIF_ADDRESS_DATA 14
#define GIF_EOP_BIT 15
#define GIF_PRE_BIT 46
#define GIF_PRIM_SHIFT 47
#define GIF_DESCRIPTOR_BITS 4
#define GIF_DESCRIPTOR_MASK 0xf

/* Our name for a DMA tag accessed as a struct or two 64-bit words. */
typedef union {
    sceDmaTag tag;
    u_long qw[2];
} NuDmaTag64;

/* Our macros for EE DMA special-register accesses: form the full register
 * address in a register, keep DMA register operations ordered via sceDmaChan,
 * and omit the memory clobber so epilogue stack restores and address loads
 * schedule across them as in the original. */
#define READ_DMA_REG(addr) ({ int data; \
    asm("lw %0,0(%1)" : "=r"(data) : "r"(addr), "m"(*(sceDmaChan *)(addr))); data; })
#define WRITE_DMA_REG(addr,val) \
    asm("sw %z1,0(%2)" : "=m"(*(sceDmaChan *)(addr)) : "rJ"(val), "r"(addr))

/* Our name for the low 64-bit control word of sceGifTag. */
typedef union {
    struct {
        unsigned long NLOOP : 15;
        unsigned long EOP : 1;
        unsigned long pad16 : 16;
        unsigned long id : 14;
        unsigned long PRE : 1;
        unsigned long PRIM : 11;
        unsigned long FLG : 2;
        unsigned long NREG : 4;
    } fields;
    u_long bits;
} NuGifTagWord;
#endif
