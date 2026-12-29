#ifndef NUDMA_H
#define NUDMA_H

#include "nu2.h"

/* Our names for the DMA tag IDs, VIF commands and packed GIF registers. */
#define NU_DMA_NEXT 0x20
#define NU_DMA_END 0x70
#define NU_DMA_IRQ 0x80
#define NU_VIF_FLUSH 0x11000000
#define NU_VIF_FLUSHA 0x13000000
#define NU_VIF_MSCAL(addr) (0x14000000 | (addr))
#define NU_VIF_MSCNT 0x17000000
#define NU_VIF_DIRECT 0x50000000
#define NU_VIF_V4_32(n, addr) (0x6c000000 | ((n) << 16) | (addr))
#define NU_VIF_V4_16(n, addr) (0x6d000000 | ((n) << 16) | (addr))
#define NU_GIF_AD 0x0e
#define NU_GS_XYOFFSET_1 0x18
#define NU_GS_PRMODECONT 0x1a
#define NU_GS_SCISSOR_1 0x40
#define NU_GS_FRAME_1 0x4c
#define NU_GS_ZBUF_1 0x4e

/* Units and bit positions for the GS frame and depth buffers. */
#define NU_GS_PAGE_SHIFT 5
#define NU_GS_FBW_SHIFT 16
#define NU_GS_PSM_SHIFT 24
#define NU_GS_FBMSK_SHIFT 32
#define NU_GS_ZMSK_SHIFT 32

extern sceGsFrame cur_rt;
extern int nurndr_pixel_width, nurndr_pixel_height;
extern int nurndr_pixel_p2w, nurndr_pixel_p2h;
extern sceGsDBuffDc ps2video_display_cfg;
extern int PS2_REZ_W, PS2_REZ_H;
extern u_char vu_load_xform_mpg[], vu_load_xformuv_mpg[], vu_load_triglass_mpg[];
extern u_char vu_load_tricu_mpg[], vu_load_tric_mpg[], vu_load_trica_mpg[];
extern u_char vu_load_wateruv_mpg[], vu_load_water_mpg[], vu_load_faceon_mpg[];
extern u_char vu_load_fog_mpg[], vu_load_nrmmap_mpg[], vu_load_patchsphere_mpg[];
extern u_char vu_load_fx_mpg[], vu_load_fx2_mpg[], vu_load_fx3_mpg[];
extern u_char vu_load_tri_mpg[], vu_load_ptl_mpg[];

VARIPTR vpDmaTag_Cnt(void *ptr);
VARIPTR vpDmaTag_CntEx(void *ptr, u_int vif0, u_int vif1);
VARIPTR vpDmaTag_RetEx(void *ptr, u_int vif0, u_int vif1);
VARIPTR vpDmaTag_RefEx(void *ptr, void *data, u_int vif0, u_int vif1);
VARIPTR vpDmaTag_Call(void *ptr, void *target);
VARIPTR vpDmaTag_Next(void *ptr, void *target);
VARIPTR vpDmaTag_Close(void *ptr);
VARIPTR vtBeginDirect(void *ptr, int irq);
VARIPTR vtCloseDirect(void *ptr);
VARIPTR gsBeginGifPacket(void *ptr, int loops, int eop, int pre, int prim, int flg, int nreg, ...);
VARIPTR gsCloseGifPacket(void *ptr);
void NuMemCopy128(void *dst, void *src, int qwords);

#endif
