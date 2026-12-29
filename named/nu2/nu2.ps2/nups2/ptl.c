#include "nups2.h"

#define VIF_UNPACK_V4_32(count, addr) (0x6c000000 | ((count) << 16) | (addr))
#define VIF_MSCAL(addr) (0x14000000 | (addr))
#define VIF_MSCNT 0x17000000
#define VIF_FLUSH 0x11000000
#define VIF_TOPS 0x8000
#define VU_PART_PARAMS 59
#define VU_PART_LIST 61
#define NUM_PARTICLES 32
#define NUM_GLASS 12
#define NUM_EFFECTS 64
#define GS_TRISTRIP 4
#define GS_TRIFAN 6
#define PARTICLE_REGS 0x35353513
#define PARTICLE_REGS_ALT 0x35353531
#define PARTICLE_REGS_HI 5
#define SHORT_REGS 0x53513
#define GLASS_REGS 0x52152512
#define GLASS_REGS_HI 0x52521
#define DMA_TAG_BITS 0x70000000
#define DMA_TAG_SHIFT 28
#define DMA_SPR 0x80000000U
#define PART_STREAM rndrstream_ptl->ptr
#define EFFECT_KIND_MASK 0xffe
#define GLASS_KIND 4

int debugpart = 0, debhack = 0;

/* Append the selected GIF descriptor to the particle render stream. */
static inline void ParticleGifTag(u_long tag, u_int low, u_int high)
{
    PART_STREAM.voidptr = vpDmaTag_CntEx(PART_STREAM.voidptr, 0, VIF_UNPACK_V4_32(1, VIF_TOPS));
    *PART_STREAM.u32++ = ((u_int *)&tag)[0];
    *PART_STREAM.u32++ = ((u_int *)&tag)[1];
    *PART_STREAM.u32++ = low;
    *PART_STREAM.u32++ = high;
    vpDmaTag_Close(PART_STREAM.voidptr);
}

/* Choose the particle drawing microprogram and its GIF register sequence. */
void PartDebugHeader(PartHeader *header, int type)
{
    int *command = header->pad;

    switch (type) {
    case 0:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRISTRIP, GIF_PACKED, 9),
                       PARTICLE_REGS, PARTICLE_REGS_HI);
        *command = VIF_MSCAL(0x302);
        break;
    case 1:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRISTRIP, GIF_PACKED, 9),
                       PARTICLE_REGS_ALT, PARTICLE_REGS_HI);
        *command = VIF_MSCAL(0x300);
        break;
    case 2:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRIFAN, GIF_PACKED, 5), SHORT_REGS, 0);
        *command = VIF_MSCAL(0x306);
        break;
    case 3:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRIFAN, GIF_PACKED, 5), SHORT_REGS, 0);
        *command = VIF_MSCAL(0x304);
        break;
    case 4:
        if (debhack) {
            ParticleGifTag(GIF_TAG(NUM_GLASS, 1, 1, GS_TRISTRIP, GIF_PACKED, 9),
                           PARTICLE_REGS, PARTICLE_REGS_HI);
            *command = VIF_MSCAL(0x302);
        } else
            *command = VIF_MSCAL(0x30a);
        break;
    case 5:
        *command = VIF_MSCAL(0x308);
        break;
    case 6:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRISTRIP, GIF_PACKED, 9),
                       PARTICLE_REGS, PARTICLE_REGS_HI);
        *command = VIF_MSCAL(0x30c);
        break;
    case 7:
        ParticleGifTag(GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRIFAN, GIF_PACKED, 5), SHORT_REGS, 0);
        *command = VIF_MSCAL(0x30e);
        break;
    }
    if ((type & EFFECT_KIND_MASK) == GLASS_KIND && debugpart)
        *command = VIF_MSCAL(0x310);
}

/* Build a return packet reserving space for 32 particles. */
uv1debdata *CreateDmaParticleSet(uv1debdata *set, int *size)
{
    u_long tag;
    u_int *out;
    int i;

    out = vpDmaTag_RetEx(set, 0, VIF_UNPACK_V4_32(1 + 2 * NUM_PARTICLES, VIF_TOPS));
    tag = GIF_TAG(NUM_PARTICLES, 1, 1, GS_TRISTRIP, GIF_PACKED, 9);
    *out++ = ((u_int *)&tag)[0];
    *out++ = ((u_int *)&tag)[1];
    *out++ = PARTICLE_REGS;
    *out++ = PARTICLE_REGS_HI;
    for (i = 0; i < NUM_PARTICLES; i++)
        out += sizeof(uv1deb) / sizeof(u_int);
    *out++ = VIF_MSCNT;
    *size = (u_char *)vpDmaTag_Close(out) - (u_char *)set;
    return set;
}

/* Build a return packet reserving space for twelve glass particles. */
uv1debdatag *CreateDmaParticleSetGlass(uv1debdatag *set, int *size)
{
    u_long tag;
    u_int *out;
    int i;

    out = vpDmaTag_RetEx(set, 0, VIF_UNPACK_V4_32(1 + 2 * NUM_GLASS, VIF_TOPS));
    tag = GIF_TAG(2 * NUM_GLASS, 1, 1, GS_TRISTRIP, GIF_PACKED, 13);
    *out++ = ((u_int *)&tag)[0];
    *out++ = ((u_int *)&tag)[1];
    *out++ = GLASS_REGS;
    *out++ = GLASS_REGS_HI;
    for (i = 0; i < NUM_GLASS; i++)
        out += sizeof(uv1deb) / sizeof(u_int);
    *out++ = VIF_MSCNT;
    *size = (u_char *)vpDmaTag_Close(out) - (u_char *)set;
    return set;
}

/* Chain each particle set to its successor and end the last with RET. */
void LinkDmaParticalSets(uv1debdata **sets, int count)
{
    uv1debdata *set;

    set = sets[--count];
    set->dmadata[0] = (set->dmadata[0] & ~DMA_TAG_BITS) + (TAG_RET << DMA_TAG_SHIFT);
    set->dmadata[1] = 0;
    while (--count >= 0) {
        set = sets[count];
        set->dmadata[0] = (set->dmadata[0] & ~DMA_TAG_BITS) + (TAG_NEXT << DMA_TAG_SHIFT);
        set->dmadata[1] = (set->dmadata[1] & DMA_SPR) | ((u_int)sets[count + 1] & ~DMA_SPR);
    }
}

/* Build the two VIF uploads for effect parameters and the particle table. */
PartHeader *CreateDmaPartEffectList(PartHeader *header, int *size)
{
    PartList *entry;
    u_int *out;
    int i;

    vpDmaTag_RetEx(header->DmaHeader, VIF_FLUSH, VIF_UNPACK_V4_32(2, VU_PART_PARAMS));
    vpDmaTag_Close(header->DmaBody);
    vpDmaTag_RetEx(header->DmaBody, VIF_FLUSH, VIF_UNPACK_V4_32(3 + NUM_EFFECTS * 2, VU_PART_LIST));
    entry = header->Data;
    for (i = 0; i < NUM_EFFECTS; i++)
        entry++;
    out = (u_int *)entry;
    *out++ = VIF_MSCAL(0x302);
    *size = (u_char *)vpDmaTag_Close(out) - (u_char *)header;
    return header;
}
