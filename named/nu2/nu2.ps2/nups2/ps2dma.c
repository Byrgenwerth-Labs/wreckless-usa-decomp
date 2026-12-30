#include "ps2dma.h"

#define DMA_FILE "..\\nu2.ps2\\nups2\\ps2dma.c"
#define DMA_DEBUG(line) NuDebugMsgProlog(DMA_FILE, line)
#define DMA_DEPTH 2
#define DMA_HISTORY 32
#define INDENT_STEP 4
#define MARK_COUNT 25
#define ALIGN_UP(addr, align) (((addr) + (align) - 1) & -(align))
#define GIF_FORMAT(tag) (((tag) >> 58) & 3)
#define GIF_NREG_SHIFT 60
#define GIF_NREG(tag) ((tag) >> GIF_NREG_SHIFT)

static int debug_gs_list = 0;
static int debug_dma_list = 0;
static u_int ps2_scratch_free = SPR_BASE;
int debug_dma_level = 0;
static int decode_error = 0;
static char *tagnames[] = { "REFE", "CNT ", "NEXT", "REF ", "REFS", "CALL", "RET ", "END " };
static char *marknames[MARK_COUNT] = {
    "unknown", "MTL", "TXTRSET", "TXTRLOAD", "GEOMCALL", "GOBJDATA", "SKINDATA",
    "SKINHDR", "SKINMTX", "BEGINSCENE FB", "BEGINSCENE FBT", "BEGINSCENE ZB",
    "BEGINSCENE ZBS", "STREAMFLUSHLNK", "TEXTPRINT", "CLEARSCREEN", "GRADCLEARSCREEN",
    "CLIPTRI3D", "CLIPQUAD3D", "CLIPTRISTRIP3D", "MTXLOAD", "LIGHTLOAD", "FXMTXLOAD",
    "SPECLOAD", "FREE"
};
static int mark_suppressed[MARK_COUNT] = {
    0,0,0,1,1,1,1,1,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0
};
static int find_mark = -1;
static VARIPTR vt_curr;
static VARIPTR gt_curr;

/* Print the name and words of a packed or register-list GS write. */
void GSRegDecode(char *indent, int reg, u_int *data, int packed)
{
    char *name;

    switch (reg) {
    case GSREG_PRIM:       name = "PRIM      "; break;
    case GSREG_RGBAQ:      name = "RGBAQ     "; break;
    case GSREG_ST:         name = "ST        "; break;
    case GSREG_UV:         name = "UV        "; break;
    case GSREG_XYZF2:      name = "XYZF2     "; break;
    case GSREG_XYZ2:       name = "XYZ2      "; break;
    case GSREG_FOG:        name = "FOG       "; break;
    case GSREG_XYZF3:      name = "XYZF3     "; break;
    case GSREG_XYZ3:       name = "XYZ3      "; break;
    case GSREG_XYOFFSET_1: name = "XYOFFSET_1"; break;
    case GSREG_XYOFFSET_2: name = "XYOFFSET_2"; break;
    case GSREG_PRMODECONT: name = "PRMODECONT"; break;
    case GSREG_PRMODE:     name = "PRMODE    "; break;
    case GSREG_TEX0_1:     name = "TEX0_1    "; break;
    case GSREG_TEX0_2:     name = "TEX0_2    "; break;
    case GSREG_TEX1_1:     name = "TEX1_1    "; break;
    case GSREG_TEX1_2:     name = "TEX1_2    "; break;
    case GSREG_TEX2_1:     name = "TEX2_1    "; break;
    case GSREG_TEX2_2:     name = "TEX2_2    "; break;
    case GSREG_TEXCLUT:    name = "TEXCLUT   "; break;
    case GSREG_SCANMSK:    name = "SCANMSK   "; break;
    case GSREG_MIPTBP1_1:  name = "MIPTBP1_1 "; break;
    case GSREG_MIPTBP1_2:  name = "MIPTBP1_2 "; break;
    case GSREG_MIPTBP2_1:  name = "MIPTBP2_1 "; break;
    case GSREG_MIPTBP2_2:  name = "MIPTBP2_2 "; break;
    case GSREG_CLAMP_1:    name = "CLAMP_1   "; break;
    case GSREG_CLAMP_2:    name = "CLAMP_2   "; break;
    case GSREG_TEXA:       name = "TEXA      "; break;
    case GSREG_FOGCOL:     name = "FOGCOL    "; break;
    case GSREG_TEXFLUSH:   name = "TEXFLUSH  "; break;
    case GSREG_SCISSOR_1:  name = "SCISSOR_1 "; break;
    case GSREG_SCISSOR_2:  name = "SCISSOR_2 "; break;
    case GSREG_ALPHA_1:    name = "ALPHA_1   "; break;
    case GSREG_ALPHA_2:    name = "ALPHA_2   "; break;
    case GSREG_DIMX:       name = "DIMX      "; break;
    case GSREG_DTHE:       name = "DTHE      "; break;
    case GSREG_COLCLAMP:   name = "COLCLAMP  "; break;
    case GSREG_TEST_1:     name = "TEST_1    "; break;
    case GSREG_TEST_2:     name = "TEST_2    "; break;
    case GSREG_PABE:       name = "PABE      "; break;
    case GSREG_FBA_1:      name = "FBA_1     "; break;
    case GSREG_FBA_2:      name = "FBA_2     "; break;
    case GSREG_FRAME_1:    name = "FRAME_1   "; break;
    case GSREG_FRAME_2:    name = "FRAME_2   "; break;
    case GSREG_ZBUF_1:     name = "ZBUF_1    "; break;
    case GSREG_ZBUF_2:     name = "ZBUF_2    "; break;
    case GSREG_BITBLTBUF:  name = "BITBLTBUF "; break;
    case GSREG_TRXPOS:     name = "TRXPOS    "; break;
    case GSREG_TRXREG:     name = "TRXREG    "; break;
    case GSREG_TRXDIR:     name = "TRXDIR    "; break;
    case GSREG_HWREG:      name = "HWREG     "; break;
    case GSREG_SIGNAL:     name = "SIGNAL    "; break;
    case GSREG_FINISH:     name = "FINISH    "; break;
    case GSREG_LABEL:      name = "LABEL     "; break;
    case GSREG_NOP:        name = "NOP       "; break;
    default:                name = "**UNKNOWN**"; break;
    }
    if (packed)
        DMA_DEBUG(263)("%s[p]GS %s %08x %08x %08x %08x", indent, name, data[3], data[2], data[1], data[0]);
    else
        DMA_DEBUG(266)("%s[r]GS %s %08x %08x", indent, name, data[1], data[0]);
}

/* Walk the GIF packets in a DIRECT transfer, printing the register data. */
u_int *DirectDecode(u_int *data, char *indent, int qwc)
{
    char prefix[256] = "    ";
    char primitive[256];
    u_long *tag, first, regs;
    int loops, nreg, format, pre, end;
    int count, length, words;
    char *eop;
    int size, reg, i;

    NuStrCat(prefix, indent);
    while (qwc) {
        tag = (u_long *)data;
        first = *tag;
        format = GIF_FORMAT(first);
        switch (format) {
        case GIF_PACKED:
            loops = first & GIF_NLOOP;
            nreg = GIF_NREG(first);
            size = loops * nreg + 1;
            regs = tag[1];
            count = loops;
            data += 4;
            pre = (*tag >> GIF_PRE_BIT) & 1;
            if (pre)
                sprintf(primitive, ",PRIM %08x", (int)((*tag >> GIF_PRIM_SHIFT) & 0x7ff));
            else
                primitive[0] = 0;
            end = (*tag >> GIF_EOP_BIT) & 1;
            eop = end ? ",EOP" : "";
            DMA_DEBUG(302)("%sGiftag(PACKED,QWC=%d%s%s)", prefix, size - 1, primitive, eop);
            while (count) {
                count--;
                for (i = 0; i < nreg; i++) {
                    /* The original shifts a 32-bit mask even for the upper descriptors. */
                    int shift = i * GIF_DESCRIPTOR_BITS;
                    reg = (regs & (GIF_DESCRIPTOR_MASK << shift)) >> shift;
                    if (reg == GIF_ADDRESS_DATA)
                        GSRegDecode(prefix, data[2], data, 0);
                    else
                        GSRegDecode(prefix, reg, data, 1);
                    data += 4;
                }
            }
            break;
        case GIF_REGLIST:
            words = (int)(first & GIF_NLOOP) * (int)GIF_NREG(first);
            size = words + 1;
            count = words;
            data += 4;
            DMA_DEBUG(326)("%sGiftag(REGLIST,QWC=%d)", indent, count);
            while (count) {
                count--;
                GSRegDecode(prefix, data[2], data, 0);
                data += 4;
            }
            break;
        default:
            length = first & GIF_NLOOP;
            size = length + 1;
            DMA_DEBUG(338)("%sGiftag(IMAGE,QWC=%d)", prefix, length);
            data += size * 4;
            break;
        }
        qwc -= size;
    }
    return data;
}

/* Decode one VIF command and advance over its payload to the next word. */
u_int *VTDecode(u_int *code, char *indent)
{
    u_int *address = code;
    u_int tag = *code++;
    u_int count;
    u_char *payload;
    u_int i;
    char name[32];

    switch (VT_OP(tag)) {
    case VT_NOP:
        if (debug_dma_level > 0)
            DMA_DEBUG(364)("%s%08d VT NOP", indent, address);
        break;
    case VT_STCYCL:
        if (debug_dma_level > 0)
            DMA_DEBUG(368)("%s%08d VT STCYCL(%d,%d)", indent, address, (tag >> 8) & 0xff, tag & 0xff);
        break;
    case VT_OFFSET:
        if (debug_dma_level > 0)
            DMA_DEBUG(372)("%s%08d VT OFFSET", indent, address);
        break;
    case VT_BASE:
        if (debug_dma_level > 0)
            DMA_DEBUG(376)("%s%08d VT BASE", indent, address);
        break;
    case VT_ITOP:
        if (debug_dma_level > 0)
            DMA_DEBUG(380)("%s%08d VT ITOP", indent, address);
        break;
    case VT_STMOD:
        if (debug_dma_level > 0)
            DMA_DEBUG(384)("%s%08d VT STMOD", indent, address);
        break;
    case VT_MSKPATH3:
        if (debug_dma_level > 0)
            DMA_DEBUG(388)("%s%08d VT MSKPATH3", indent, address);
        break;
    case VT_MARK:
        if (debug_dma_level > 0)
            DMA_DEBUG(392)("%s%08d VT MARK", indent, address);
        break;
    case VT_FLUSHE:
        if (debug_dma_level > 0)
            DMA_DEBUG(396)("%s%08d VT FLUSHE", indent, address);
        break;
    case VT_FLUSH:
        if (debug_dma_level > 0)
            DMA_DEBUG(400)("%s%08d VT FLUSH", indent, address);
        break;
    case VT_FLUSHA:
        if (debug_dma_level > 0)
            DMA_DEBUG(404)("%s%08d VT FLUSHA", indent, address);
        break;
    case VT_MSCAL:
        if (debug_dma_level > 0)
            DMA_DEBUG(408)("%s%08d VT MSCAL(%08x)", indent, address, VT_IMM(tag));
        break;
    case VT_MSCNT:
        if (debug_dma_level > 0)
            DMA_DEBUG(412)("%s%08d VT MSCNT", indent, address);
        break;
    case VT_MSCALF:
        if (debug_dma_level > 0)
            DMA_DEBUG(416)("%s%08d VT MSCALF(%08x)", indent, address, VT_IMM(tag));
        break;
    case VT_STMASK:
        if (debug_dma_level > 0)
            DMA_DEBUG(420)("%s%08d VT STMASK %08x", indent, address, *code);
        code++;
        break;
    case VT_STROW:
        if (debug_dma_level > 0)
            DMA_DEBUG(425)("%s%08d VT STROW %08x %08x %08x %08x", indent, address,
                           code[0], code[1], code[2], code[3]);
        code += 4;
        break;
    case VT_STCOL:
        if (debug_dma_level > 0)
            DMA_DEBUG(430)("%s%08d VT STCOL %08d %08d %08d %08d", indent, address,
                           code[0], code[1], code[2], code[3]);
        code += 4;
        break;
    case VT_MPG:
        if (debug_dma_level > 0)
            DMA_DEBUG(435)("%s%08d VT MPG(%d,%d)", indent, address, VT_IMM(tag), VT_NUM(tag));
        if (!(tag & VT_NUM_MASK))
            code += VT_MAX_COUNT * 2;
        else
            code += ((tag & VT_NUM_MASK) >> 16) * 2;
        break;
    case VT_DIRECT:
        if (debug_dma_level > 0)
            DMA_DEBUG(443)("%s%08d VT DIRECT %d", indent, address, VT_IMM(tag));
        if (debug_dma_level == VT_DUMP_LEVEL) {
            for (i = 0; i < MIN(VT_IMM(tag), VT_DUMP_COUNT); i++)
                DMA_DEBUG(446)("%s  %d - %08x %08x %08x %08x", indent, i,
                               code[i*4+3], code[i*4+2], code[i*4+1], code[i*4]);
        }
        if (debug_dma_level >= VT_GIF_LEVEL)
            DirectDecode(code, indent, VT_IMM(tag));
        code += VT_IMM(tag) * 4;
        break;
    case VT_DIRECTHL:
        if (debug_dma_level > 0)
            DMA_DEBUG(456)("%s%08d VT DIRECT HL %d", indent, address, VT_IMM(tag));
        code += VT_IMM(tag) * 4;
        break;
    default:
        if ((tag & VT_UNPACK_MASK) == VT_UNPACK_MASK) {
            strcpy(name, "VT UNPACK");
            if (tag & VT_TOPS)
                strcat(name, "R");
            if (tag & VT_UNSIGNED)
                strcat(name, "(U)");
            count = VT_NUM(tag);
            if (!count)
                count = VT_MAX_COUNT;
            switch (VT_UNPACK_FMT(tag)) {
            case UNPACK_S_32:
                if (debug_dma_level > 0)
                    DMA_DEBUG(477)("%s%08d %s S-32 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 4);
                break;
            case UNPACK_S_16:
                if (debug_dma_level > 0)
                    DMA_DEBUG(482)("%s%08d %s S-16 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 2);
                break;
            case UNPACK_S_8:
                if (debug_dma_level > 0)
                    DMA_DEBUG(487)("%s%08d %s S-8 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count);
                break;
            case UNPACK_V2_32:
                if (debug_dma_level > 0)
                    DMA_DEBUG(492)("%s%08d %s V2-32 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 8);
                break;
            case UNPACK_V2_16:
                if (debug_dma_level > 0)
                    DMA_DEBUG(497)("%s%08d %s V2-16 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 4);
                break;
            case UNPACK_V2_8:
                if (debug_dma_level > 0)
                    DMA_DEBUG(502)("%s%08d %s V2-8 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 2);
                break;
            case UNPACK_V3_32:
                if (debug_dma_level > 0)
                    DMA_DEBUG(507)("%s%08d %s V3-32 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 12);
                break;
            case UNPACK_V3_16:
                if (debug_dma_level > 0)
                    DMA_DEBUG(512)("%s%08d %s V3-16 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 6);
                break;
            case UNPACK_V3_8:
                if (debug_dma_level > 0)
                    DMA_DEBUG(517)("%s%08d %s V3-8 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 3);
                break;
            case UNPACK_V4_32:
                if (debug_dma_level > 0)
                    DMA_DEBUG(522)("%s%08d %s V4-32 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 16);
                break;
            case UNPACK_V4_16:
                if (debug_dma_level > 0)
                    DMA_DEBUG(527)("%s%08d %s V4-16 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 8);
                break;
            case UNPACK_V4_8:
                if (debug_dma_level > 0)
                    DMA_DEBUG(532)("%s%08d %s V4-8 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 4);
                break;
            case UNPACK_V4_5:
                if (debug_dma_level > 0)
                    DMA_DEBUG(537)("%s%08d %s V4-5 %d to %d", indent, address, name, count, tag & VT_DEST_MASK);
                code = (u_int *)((u_char *)code + count * 8);
                break;
            }
            if ((u_int)code & 3) {
                payload = (u_char *)(code + 1);
                code = (u_int *)(payload - ((u_int)code & 3));
            }
        } else {
            DMA_DEBUG(546)("%s%08d Unknown Viftag (%08d)- stopping decode", indent, address, tag);
            for (;;) {}
        }
        break;
    }
    return code;
}

/* Follow a DMA list, retaining recent tags and suppressing selected sublists. */
void TagWalk(sceDmaTag *tag, NuTagVisitor *visit)
{
    sceDmaTag *history[DMA_HISTORY];
    char indent[256];
    sceDmaTag *stack[DMA_DEPTH];
    int suppressed[DMA_DEPTH];
    int current = 0, spaces = 0, depth = 0;
    u_int mark;
    int skip;
    char *status;

    if (!tag)
        DMA_DEBUG(692)("Duff frame pointer");
    do {
        if (spaces)
            memset(indent, ' ', spaces);
        indent[spaces] = 0;
        if ((u_int)tag & NU_ALIGN_MASK) {
            DMA_DEBUG(699)("** Misaligned DMATAG **");
            for (;;) {}
        }
        /* Keep the last 32 tags for inspection when the decoder stops (guess). */
        history[current] = tag;
        current = (current + 1) & (DMA_HISTORY - 1);
        mark = tag->mark;
        /* The original accepts mark 25 despite the 25-entry tables. */
        if (mark > MARK_COUNT)
            mark = 0;
        skip = mark_suppressed[mark];
        if (depth)
            skip |= suppressed[depth - 1];
        if (debug_dma_level > 0) {
            status = skip ? "<suppressed>" : "";
            DMA_DEBUG(725)("%s%08d TAG %s: QWC %d NEXT %08d MK %d (%s)%s",
                           indent, tag, tagnames[TAG_ID(tag)], tag->qwc, tag->next,
                           tag->mark, marknames[mark], status);
        }
        if (!skip)
            visit(tag, indent);

        switch (TAG_ID(tag)) {
        case TAG_CNT:
            tag += tag->qwc + 1;
            break;
        case TAG_NEXT:
            tag = tag->next;
            break;
        case TAG_REF:
            if ((u_int)tag->next & NU_ALIGN_MASK)
                DMA_DEBUG(762)("** Misaligned DMATAG reference **");
            tag++;
            break;
        case TAG_REFS:
            if ((u_int)tag->next & NU_ALIGN_MASK)
                DMA_DEBUG(771)("** Misaligned DMATAG reference **");
            tag++;
            break;
        case TAG_REFE:
            tag++;
            break;
        case TAG_CALL:
            if (depth >= DMA_DEPTH) {
                DMA_DEBUG(780)("***** Stack overflow ******");
                return;
            }
            suppressed[depth] = skip;
            stack[depth] = tag + tag->qwc + 1;
            spaces += INDENT_STEP;
            depth++;
            tag = tag->next;
            break;
        case TAG_RET:
            if (depth <= 0) {
                DMA_DEBUG(794)("***** Stack underflow ******");
                return;
            }
            tag = stack[--depth];
            spaces -= INDENT_STEP;
            break;
        case TAG_END:
            return;
        default:
            DMA_DEBUG(810)("Unknown tag id");
            for (;;) {}
        }
    } while (!decode_error);
}

/* Sum both halves of each tag and the inline quadwords along a DMA chain. */
u_long CrcChain(sceDmaTag *tag, int uncached)
{
    sceDmaTag *stack[DMA_DEPTH], *next;
    int depth = 0;
    u_long sum = 0;
    u_long *data;
    int count;

    if (uncached)
        tag = (sceDmaTag *)((u_int)tag | NU_UNCACHED);
    while (tag) {
        sum += ((NuDmaTag64 *)tag)->qw[0];
        switch (TAG_ID(tag)) {
        case TAG_CNT:
            next = tag + tag->qwc + 1;
            break;
        case TAG_CALL:
            stack[depth++] = tag + 1;
            next = tag->next;
            break;
        case TAG_RET:
            next = stack[--depth];
            break;
        case TAG_NEXT:
            next = tag->next;
            break;
        case TAG_REFE:
        case TAG_END:
            next = NULL;
            break;
        default:
            next = tag + 1;
            break;
        }
        sum += ((NuDmaTag64 *)tag)->qw[1];
        data = (u_long *)(tag + 1);
        if (tag->qwc) {
            for (count = 0; count < tag->qwc; count++) {
                sum += *data++;
                sum += *data++;
            }
        }
        tag = next;
    }
    return sum;
}

/* Write the GIF tag and pack its four-bit register descriptors. */
u_long *gsBeginGifPacket(u_long *packet, int loops, int eop, int pre, int prim,
                         int format, int nreg, ...)
{
    va_list args;
    NuGifTagWord tag;
    int i;

    packet[1] = 0;
    va_start(args, nreg);
    for (i = 0; i < nreg; i++)
        packet[1] |= (u_long)va_arg(args, int) << (i * GIF_DESCRIPTOR_BITS);
    va_end(args);
    tag.bits = 0;
    tag.fields.NLOOP = loops;
    tag.fields.EOP = eop;
    tag.fields.PRE = pre;
    tag.fields.PRIM = prim;
    tag.fields.FLG = format;
    packet[0] = tag.bits | ((u_long)nreg << GIF_NREG_SHIFT);
    gt_curr.u64 = packet;
    return packet + 2;
}

/* Calculate the loop count from the packet length and GIF format. */
u_long *gsCloseGifPacket(u_long *end)
{
    switch (gt_curr.giftag->FLG) {
    case GIF_PACKED:
        gt_curr.giftag->NLOOP = (((u_int)end - gt_curr.intaddr - sizeof(sceGifTag)) >> 4) / gt_curr.giftag->NREG;
        break;
    case GIF_REGLIST:
        gt_curr.giftag->NLOOP = (((u_int)end - gt_curr.intaddr - sizeof(sceGifTag)) >> 3) / gt_curr.giftag->NREG;
        break;
    case GIF_IMAGE:
        gt_curr.giftag->NLOOP = ((u_int)end - gt_curr.intaddr - sizeof(sceGifTag)) >> 4;
        break;
    }
    return end;
}

/* Reset the scratchpad allocation stack. */
void NuScratchReset(void)
{
    ps2_scratch_free = SPR_BASE;
}

/* Allocate 32-bit aligned storage and save the previous top after the data. */
void *NuScratchAlloc32(u_int bytes)
{
    u_int old = ps2_scratch_free;
    u_int start = ALIGN_UP(old, 4);
    ps2_scratch_free = start + ALIGN_UP(bytes, sizeof(u_int));
    *(u_int *)ps2_scratch_free = old;
    ps2_scratch_free += sizeof(u_int);
    return (void *)start;
}

/* Allocate 64-bit aligned storage and save the previous top after the data. */
void *NuScratchAlloc64(u_int bytes)
{
    u_int old = ps2_scratch_free;
    u_int start = ALIGN_UP(old, 8);
    ps2_scratch_free = start + ALIGN_UP(bytes, sizeof(u_int));
    *(u_int *)ps2_scratch_free = old;
    ps2_scratch_free += sizeof(u_int);
    return (void *)start;
}

/* Allocate 128-bit aligned storage and save the previous top after the data. */
void *NuScratchAlloc128(u_int bytes)
{
    u_int old = ps2_scratch_free;
    u_int start = ALIGN_UP(old, 16);
    ps2_scratch_free = start + ALIGN_UP(bytes, sizeof(u_int));
    *(u_int *)ps2_scratch_free = old;
    ps2_scratch_free += sizeof(u_int);
    return (void *)start;
}

/* Pop the most recent scratchpad allocation. */
void NuScratchRelease(void)
{
    ps2_scratch_free = ((u_int *)ps2_scratch_free)[-1];
}

/* Set a DMA tag and clear its VIF words. */
sceDmaTag *vpDmaTag_Set(sceDmaTag *tag, int count, int id, sceDmaTag *next)
{
    tag->qwc = count;
    tag->id = id << TAG_ID_SHIFT;
    tag->next = next;
    tag->mark = 0;
    tag->p[0] = 0;
    tag->p[1] = 0;
    return tag + 1;
}

/* Copy both halves of a DMA tag and remember the destination for vpDmaTag_Close. */
static inline sceDmaTag *WriteDmaTag(sceDmaTag *tag, const NuDmaTag64 *src)
{
    NuDmaTag64 *dst = (NuDmaTag64 *)tag;

    vpdmatag_curr.dmatag = tag;
    dst->qw[0] = src->qw[0];
    dst->qw[1] = src->qw[1];
    return tag + 1;
}

/* Begin an inline transfer. */
sceDmaTag *vpDmaTag_Cnt(sceDmaTag *tag)
{
    static NuDmaTag64 dmatag = { { 0, 0, TAG_CNT << TAG_ID_SHIFT } };
    return WriteDmaTag(tag, &dmatag);
}

/* Point the reference tag template at an external buffer. */
static inline NuDmaTag64 *DmaRefTag(sceDmaTag *data)
{
    static NuDmaTag64 dmatag = { { 0, 0, TAG_REF << TAG_ID_SHIFT } };
    dmatag.tag.next = data;
    return &dmatag;
}

/* Begin the last transfer. */
sceDmaTag *vpDmaTag_End(sceDmaTag *tag)
{
    static NuDmaTag64 dmatag = { { 0, 0, TAG_END << TAG_ID_SHIFT } };
    return WriteDmaTag(tag, &dmatag);
}

/* Begin the last transfer with two VIF commands. */
sceDmaTag *vpDmaTag_EndEx(sceDmaTag *tag, u_int vif0, u_int vif1)
{
    static NuDmaTag64 dmatag = { { 0, 0, TAG_END << TAG_ID_SHIFT } };
    dmatag.tag.p[0] = vif0;
    dmatag.tag.p[1] = vif1;
    return WriteDmaTag(tag, &dmatag);
}

/* Begin a transfer from an external buffer. */
sceDmaTag *vpDmaTag_Ref(sceDmaTag *tag, sceDmaTag *data)
{
    return WriteDmaTag(tag, DmaRefTag(data));
}

/* Cleared by the GIF and VIF1 interrupt handlers. */
volatile int gs_dma_status = 0, vu1_dma_status = 0;
int crc_check = 0;
sceDmaTag *gs_termaddr = NULL;
int wait_until_finished = 0, cycle_steal = 0;
sceDmaTag *termaddr = NULL;
VARIPTR vpdmatag_curr = { NULL };
VARIPTR gs_last_write = { NULL }, gs_prev_write = { NULL };
VARIPTR vu1_last_write = { NULL }, vu1_prev_write = { NULL };
u_long old_crc = 0;

/* Start a VIF0 chain when the channel becomes idle. */
void VU0_DmaWrite(sceDmaTag *list)
{
    while (VU0_DmaGetStatus()) {}
    DMA_REG(D_QWC(DMA_VIF0)) = 0;
    DMA_REG(D_TADR(DMA_VIF0)) = (u_int)list;
    DMA_REG(D_STAT) = D_IRQ_VIF0;
    DMA_REG(D_CHCR(DMA_VIF0)) = DMA_BUSY | DMA_TTE | DMA_CHAIN | DMA_SEND;
}

/* Return the VIF0 start bit. */
int VU0_DmaGetStatus(void)
{
    return DMA_REG(DMA_VIF0) & DMA_BUSY;
}

/* Check GIF hardware against the interrupt-maintained status. */
int GS_DmaGetStatus(void)
{
    int status;
    if (debug_gs_list)
        debug_gs_list = 0;
    status = gs_dma_status;
    if (!status && (DMA_REG(DMA_GIF) & DMA_BUSY))
        NuErrorProlog(DMA_FILE, 1414)("bad status");
    return status;
}

/* Terminate any pending list and start a GIF chain. The wait flag appears unused (guess). */
void GS_DmaWrite(sceDmaTag *list, int wait)
{
    while (GS_DmaGetStatus()) {}
    if (gs_termaddr) {
        gs_termaddr->id = TAG_END;
        gs_termaddr->mark = TAG_MARK_END;
        gs_termaddr->qwc = 0;
    }
    gs_dma_status = 1;
    DMA_REG(D_CTRL) |= cycle_steal;
    DMA_REG(D_QWC(DMA_GIF)) = 0;
    DMA_REG(D_TADR(DMA_GIF)) = (u_int)list;
    DMA_REG(D_STAT) = D_IRQ_GIF;
    DMA_REG(D_CHCR(DMA_GIF)) = DMA_BUSY | DMA_TIE | DMA_CHAIN | DMA_SEND;
    gs_prev_write = gs_last_write;
    gs_last_write.dmatag = list;
}

/* Terminate any pending list and start a VIF1 chain. The wait flag appears unused (guess). */
void VU1_DmaWrite(sceDmaTag *list, int wait)
{
    while (VU1_DmaGetStatus()) {}
    if (termaddr) {
        termaddr->id = TAG_END;
        termaddr->mark = TAG_MARK_END;
        termaddr->qwc = 0;
    }
    vu1_dma_status = 1;
    DMA_REG(D_CTRL) |= cycle_steal;
    DMA_REG(D_QWC(DMA_VIF1)) = 0;
    DMA_REG(D_TADR(DMA_VIF1)) = (u_int)list;
    DMA_REG(D_STAT) = D_IRQ_VIF1;
    DMA_REG(D_CHCR(DMA_VIF1)) = DMA_BUSY | DMA_TIE | DMA_TTE | DMA_CHAIN | DMA_SEND;
    vu1_prev_write = vu1_last_write;
    vu1_last_write.dmatag = list;
}

/* Start a fixed-length VIF1 transfer. */
void VU1_DmaWriteN(sceDmaTag *data, int count)
{
    while (VU1_DmaGetStatus()) {}
    DMA_REG(D_QWC(DMA_VIF1)) = count;
    DMA_REG(D_TADR(DMA_VIF1)) = (u_int)data & DMA_ADDRESS;
    DMA_REG(D_STAT) = D_IRQ_VIF1;
    DMA_REG(D_CHCR(DMA_VIF1)) = DMA_BUSY | DMA_TTE | DMA_SEND;
    vu1_last_write.voidptr = data;
}

/* Set up VIF1 with a zero quadword count, optionally waiting for idle. */
void VU1_DmaRead(void *data, int wait)
{
    if (wait)
        while (VU1_DmaGetStatus()) {}
    DMA_REG(D_QWC(DMA_VIF1)) = 0;
    DMA_REG(D_TADR(DMA_VIF1)) = (u_int)data & DMA_ADDRESS;
    DMA_REG(D_STAT) = D_IRQ_VIF1;
    DMA_REG(D_CHCR(DMA_VIF1)) = DMA_BUSY | DMA_TTE | DMA_SEND;
}

/* Optionally decode the last chain and check the VIF1 channel status. */
int VU1_DmaGetStatus(void)
{
    int status;
    if (debug_dma_list) {
        debug_dma_list = 0;
        TagWalk(vu1_last_write.dmatag, VifTagWalk);
    }
    status = vu1_dma_status;
    if (!status && (DMA_REG(DMA_VIF1) & DMA_BUSY))
        NuErrorProlog(DMA_FILE, 1430)("bad status");
    return status;
}

/* Transfer a block to the scratchpad. */
void SPR_DmaWriteN(void *dest, void *src, int count)
{
    while (DMA_REG(DMA_SPR_TO) & DMA_BUSY) {}
    DMA_REG(D_QWC(DMA_SPR_TO)) = count;
    DMA_REG(D_MADR(DMA_SPR_TO)) = (u_int)src & DMA_ADDRESS;
    DMA_REG(D_SADR(DMA_SPR_TO)) = (u_int)dest & DMA_ADDRESS;
    DMA_REG(D_STAT) = D_IRQ_TO;
    DMA_REG(D_CHCR(DMA_SPR_TO)) = DMA_BUSY | DMA_SEND;
}

/* Transfer a block from the scratchpad. */
void SPR_DmaReadN(void *dest, void *src, int count)
{
    while (DMA_REG(DMA_SPR_FROM) & DMA_BUSY) {}
    DMA_REG(D_QWC(DMA_SPR_FROM)) = count;
    DMA_REG(D_MADR(DMA_SPR_FROM)) = (u_int)dest & DMA_ADDRESS;
    DMA_REG(D_SADR(DMA_SPR_FROM)) = (u_int)src & DMA_ADDRESS;
    DMA_REG(D_STAT) = D_IRQ_FROM;
    DMA_REG(D_CHCR(DMA_SPR_FROM)) = DMA_BUSY;
}

/* Test the SPR_TO channel's start bit. */
int SPR_DmaGetWriteStatus(void)
{
    return (EE_REG(DMA_SPR_TO) >> 8) & 1;
}

/* Test the SPR_FROM channel's start bit. */
int SPR_DmaGetReadStatus(void)
{
    return (EE_REG(DMA_SPR_FROM) >> 8) & 1;
}

/* Transfer a block to the GIF. */
void GS_DmaWriteN(void *data, int count)
{
    while (DMA_REG(DMA_GIF) & DMA_BUSY) {}
    DMA_REG(D_QWC(DMA_GIF)) = count;
    DMA_REG(D_MADR(DMA_GIF)) = (u_int)data & DMA_ADDRESS;
    DMA_REG(D_STAT) = D_IRQ_GIF;
    DMA_REG(D_CHCR(DMA_GIF)) = DMA_BUSY | DMA_SEND;
}

/* Test the GIF channel's start bit. */
int GS_DmaGetWriteStatus(void)
{
    return (EE_REG(DMA_GIF) >> 8) & 1;
}

/* Reserve a DIRECT command for a GIF packet. */
u_int *vtBeginDirect(u_int *code, int interrupt)
{
    vt_curr.viftag = code;
    *code++ = VIF_DIRECT | (interrupt << VIF_IRQ_SHIFT);
    return code;
}

/* Fill the DIRECT command's quadword count. */
u_int *vtCloseDirect(u_int *end)
{
    u_int last_word = (u_int)end - sizeof(u_int);
    *vt_curr.viftag |= VT_IMM((last_word - vt_curr.intaddr) >> 4);
    return end;
}

/* Leave the tag cursor unchanged. */
u_int *VifTagDummy(u_int *code)
{
    return code;
}

/* Decode the two VIF words and any inline payload. */
u_int *VifTagWalk(sceDmaTag *tag, char *indent)
{
    u_int *code, *end;

    switch (TAG_ID(tag)) {
    case TAG_REFE:
    case TAG_REF:
    case TAG_REFS:
        VTDecode(&tag->p[0], indent);
        VTDecode(&tag->p[1], indent);
        return (u_int *)(tag + 1);
    default:
        code = tag->p;
        end = (u_int *)(tag->qwc * sizeof(sceDmaTag) + (u_int)code) + 2;
        while (code < end) {
            code = VTDecode(code, indent);
            if (decode_error)
                return code;
        }
        if (code != end) {
            DMA_DEBUG(593)("VIF code decoded length does not match dmatag length");
            for (;;) {}
        }
        return code;
    }
}

/* Read the VIF1 start bit directly. */
int VU1_DmaGetStatusI(void)
{
    return DMA_REG(DMA_VIF1) & DMA_BUSY;
}
