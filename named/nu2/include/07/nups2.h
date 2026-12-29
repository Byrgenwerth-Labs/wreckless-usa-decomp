#ifndef NUPS2_H
#define NUPS2_H
#include "nu2.h"

#define WRITEBACK_DCACHE 0
void FlushCache(int operation);
void Exit(int status);
int sceMcInit(void);
int scePadInit(int mode);
int sceSifInitIopHeap(void);
int sceSdRemoteInit(void);
int NuFileSifLoadModule(char *name, int len, char *args);
extern int nusound_irx_loaded;
extern sceDmaTag vu_load_xform_mpg[], vu_load_tric_mpg[];
void VU1_DmaWrite(sceDmaTag *list, int wait);
void GS_DmaWrite(sceDmaTag *list, int wait);
int GS_DmaGetStatus(void);
int VU1_DmaGetStatus(void);
int VU0_DmaGetStatus(void);
extern int gs_dma_status, vu1_dma_status, wait_until_finished;
extern sceDmaTag *termaddr, *gs_termaddr;
extern sceDmaTag *vu1_last_write, *vu1_prev_write, *gs_last_write, *gs_prev_write;
#define DMA_BUSY 0x100
#define DMA_CHAIN 4
#define DMA_SEND 1
#define DMA_TTE 0x40
#define DMA_TIE 0x80
#define DMA_VIF0 0x10008000
#define DMA_VIF1 0x10009000
#define DMA_GIF 0x1000a000
#define DMA_SPR_FROM 0x1000d000
#define DMA_SPR_TO 0x1000d400
#define DMA_ADDRESS 0x0fffffff
#define D_CTRL 0x1000e000
#define D_STAT 0x1000e010
#define D_CHCR(base) (base)
#define D_MADR(base) ((base) + 0x10)
#define D_QWC(base) ((base) + 0x20)
#define D_TADR(base) ((base) + 0x30)
#define D_SADR(base) ((base) + 0x80)

/* EE special-register accesses. The original forms the complete address in a
 * register before the lw/sw, including for addresses with bit 15 set. */
#define READ_REG(addr) ({ int data; \
    asm("lw %0,0(%1)" : "=&r"(data) : "r"(addr), "m"(*(int *)(addr)) : "memory"); data; })
#define WRITE_REG(addr,val) asm("sw %z0,0(%1)" : : "rJ"(val), "r"(addr) : "memory")
/* EE special-register store for timer registers, allowing non-memory loads to schedule across it. */
#define WRITE_TIMER_REG(addr,val) \
    asm("sw %z1,0(%2)" : "=m"(*(int *)(addr)) : "rJ"(val), "r"(addr) : "memory")
#define D_IRQ_VIF0 1
#define D_IRQ_VIF1 2
#define D_IRQ_GIF 4
#define D_IRQ_FROM 0x100
#define D_IRQ_TO 0x200
#define SPR_BASE 0x70000000
enum { TAG_REFE, TAG_CNT, TAG_NEXT, TAG_REF, TAG_REFS, TAG_CALL, TAG_RET, TAG_END };
#define TAG_MARK_END 0x99
#define TAG_ID_SHIFT 4
#define TAG_ID(tag) ((tag)->id >> TAG_ID_SHIFT)
#define VIF_DIRECT 0x50000000
#define VIF_IRQ_SHIFT 31
#define GIF_NLOOP 0x7fff
enum { GIF_PACKED, GIF_REGLIST, GIF_IMAGE };
#define GIF_TAG(n,eop,pre,prim,fmt,nreg) ( ((u_long)(n) & GIF_NLOOP) | \
    (((u_long)(eop) & 1) << 15) | (((u_long)(pre) & 1) << 46) | \
    (((u_long)(prim) & 0x7ff) << 47) | (((u_long)(fmt) & 3) << 58) | ((u_long)(nreg) << 60) )
/* Our name for the tag visitor. */
typedef u_int *NuTagVisitor(sceDmaTag *tag, char *indent);
void TagWalk(sceDmaTag *tag, NuTagVisitor *visit);
u_int *VifTagWalk(sceDmaTag *tag, char *indent);
u_int *VTDecode(u_int *code, char *indent);
void *vpDmaTag_CntEx(void *packet, u_int vif0, u_int vif1);
void *vpDmaTag_RetEx(void *packet, u_int vif0, u_int vif1);
void *vpDmaTag_Close(void *end);
extern RNDRSTREAM *rndrstream_ptl;
sceDmaTag *vpDmaTag_EndEx(sceDmaTag *tag, u_int vif0, u_int vif1);
u_long *gsBeginGifPacket(u_long *packet, int loops, int eop, int pre, int prim, int format, int nreg, ...);
u_long *gsCloseGifPacket(u_long *end);
#endif
