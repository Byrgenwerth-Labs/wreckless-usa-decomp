#include "nu2.h"

#define RNC_FILE "..\\nu2.ps2\\nucore\\rnc.c"
#define RNC_METHOD_2 0x02434e52
#define RNC_HEADER_SIZE 18
#define RNC_SLACK 256
#define RNC_TAG_SIZE 4

/* Convert a big-endian RNC length to host order. */
static inline unsigned int SwapLength(unsigned int n)
{
    unsigned int outer = (n >> 24) | (n << 24);
    unsigned int inner = ((n & 0xff00) << 8) | ((n & 0xff0000) >> 8);

    return outer | inner;
}

/* Read an ordinary file or stage an RNC stream at the end of the output buffer. */
int NuPPLoadBuffer(NUFILE file, void *buffer, int size)
{
    NuPPHeader header;
    unsigned char *packed;
    int result, bytes, ticks;

    do {
        while (NuFileSeek(file, 0, NUFILE_SEEK_START) < 0)
            NuDebugMsgProlog(RNC_FILE, 141)("NuPPLoadBuffer1 - recoverable seek failure, retrying");
        result = NuFileRead(file, &header, sizeof(header));
        if (result < 0)
            NuDebugMsgProlog(RNC_FILE, 145)("NuPPLoadBuffer2 - recoverable read failure, retrying");
    } while (result < 0);

    if (header.magic == RNC_METHOD_2) {
        header.unpacked = SwapLength(header.unpacked);
        header.packed = SwapLength(header.packed);
        header.packed += RNC_HEADER_SIZE;
        packed = (unsigned char *)buffer + (header.unpacked + RNC_SLACK);
        packed -= header.packed;
        timeUserReset();
        do {
            NuDebugMsgProlog(RNC_FILE, 161)("Seeking");
            while (NuFileSeek(file, RNC_TAG_SIZE, NUFILE_SEEK_START) < 0)
                NuDebugMsgProlog(RNC_FILE, 163)("NuPPLoadBuffer3 - recoverable seek failure, retrying");
            NuDebugMsgProlog(RNC_FILE, 166)("Reading");
            result = NuFileRead(file, packed, header.packed - RNC_TAG_SIZE);
            if (result < 0)
                NuDebugMsgProlog(RNC_FILE, 169)("NuPPLoadBuffer4 - recoverable read failure, retrying (err%d)", result);
        } while (result < 0);
        NuPPUnpack(packed - RNC_TAG_SIZE, buffer);
        ticks = timeUserRead();
        NuDebugMsgProlog(RNC_FILE, 177)("Loaded %d bytes and unpacked to %d bytes in %d ticks",
                                       header.packed, header.unpacked, ticks);
        bytes = header.unpacked;
    } else {
        bytes = NuFileOpenSize(file);
        if (bytes > size)
            NuErrorProlog(RNC_FILE, 183)("given buffer (%d) too small for (%d)", size, bytes);
        do {
            while (NuFileSeek(file, 0, NUFILE_SEEK_START) < 0)
                NuDebugMsgProlog(RNC_FILE, 189)("NuPPLoadBuffer5 - recoverable seek failure, retrying");
            result = NuFileRead(file, buffer, bytes);
            if (result < 0)
                NuDebugMsgProlog(RNC_FILE, 193)("NuPPLoadBuffer6 - recoverable read failure, retrying");
        } while (result < 0);
    }
    return bytes;
}

/* Shift one bit from the control byte, refilling when the sentinel shifts out. */
#define RNC_NEXT_BIT(bits, carry, src)          \
    {                                           \
        (bits) <<= 1;                           \
        (carry) = ((bits) >> 8) & 1;            \
        (bits) &= 0xff;                         \
        if (!(bits)) {                          \
            (bits) = (*(src)++ << 1) + (carry); \
            (carry) = ((bits) >> 8) & 1;        \
        }                                       \
    }

#define RNC_LITERAL_RUN 9
#define RNC_EXTENDED_LENGTH 8
#define RNC_SHORT_MATCH 2
#define RNC_OVERLAP_WORDS 64

/* Unpack an RNC method 2 stream into dst (translated from 68000 ProPack,
 * retaining its overlap save stack and tail-restore epilogue; stack layout guess). */
void NuPPUnpack(unsigned char *src, unsigned char *dst)
{
    struct {
        unsigned short saved[RNC_OVERLAP_WORDS];
        unsigned int unpacked_len;
    } stack;
    unsigned short *sp;
    unsigned int bits, carry, offset, length;
    unsigned char *copy;

    src += RNC_TAG_SIZE;
    stack.unpacked_len = (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3];
    sp = &stack.saved[RNC_OVERLAP_WORDS];
    src += RNC_HEADER_SIZE - RNC_TAG_SIZE;
    *--sp = 0;

    bits = (*src++ << 1) + 1;
    /* Skip the second header flag bit and shift the first token bit into bit 8. */
    bits <<= 2;
    goto next_token;

raw_copy:
    {
        int count = 3;
        int groups;

        do {
            RNC_NEXT_BIT(bits, carry, src);
            offset = (offset << 1) + carry;
        } while (--count >= 0);

        groups = offset + 2;
        do {
            unsigned char first = src[0], second = src[1];
            dst[0] = first;
            dst[1] = second;
            first = src[2];
            second = src[3];
            dst[2] = first;
            dst[3] = second;
            src += 4;
            dst += 4;
        } while (--groups >= 0);
    }
    bits <<= 1;
    goto next_token;

big_length:
    RNC_NEXT_BIT(bits, carry, src);
    length = (length << 1) + carry;
    RNC_NEXT_BIT(bits, carry, src);
    if (!carry)
        goto get_offset;
    length--;
    RNC_NEXT_BIT(bits, carry, src);
    length = (length << 1) + carry;
    if (length == RNC_LITERAL_RUN)
        goto raw_copy;

get_offset:
    RNC_NEXT_BIT(bits, carry, src);
    if (!carry)
        goto copy_match;
    RNC_NEXT_BIT(bits, carry, src);
    offset = (offset << 1) + carry;
    RNC_NEXT_BIT(bits, carry, src);
    if (carry)
        goto long_offset;
    if (!offset) {
        offset = 1;
    extra_offset_bit:
        RNC_NEXT_BIT(bits, carry, src);
        offset = (offset << 1) + carry;
    }
swap_offset:
    offset = ((offset << 8) & 0xff00) | (offset >> 8);

copy_match:
    offset = (offset & 0xff00) | *src++;
    carry = length & 1;
    length >>= 1;
    copy = dst - offset - 1;
    if (carry)
        *dst++ = *copy++;
    {
        int pairs = length - 1;

        if (!offset) {
            unsigned char value = *copy;
            do {
                dst[0] = value;
                dst[1] = value;
                dst += 2;
            } while (--pairs >= 0);
        } else {
            do {
                unsigned char first = copy[0], second = copy[1];
                dst[0] = first;
                dst[1] = second;
                copy += 2;
                dst += 2;
            } while (--pairs >= 0);
        }
    }
    bits <<= 1;
    goto next_token;

refill_literal:
    bits = (*src++ << 1) + carry;
    carry = (bits >> 8) & 1;
    if (carry)
        goto decode_match;

copy_literal:
    *dst++ = *src++;
    bits <<= 1;

next_token:
    carry = (bits >> 8) & 1;
    if (!carry) {
        *dst++ = *src++;
        bits <<= 1;
        carry = (bits >> 8) & 1;
        if (!carry)
            goto copy_literal;
    }
    bits &= 0xff;
    if (!bits)
        goto refill_literal;

decode_match:
    length = RNC_SHORT_MATCH;
    offset = 0;
    RNC_NEXT_BIT(bits, carry, src);
    if (!carry)
        goto big_length;
    RNC_NEXT_BIT(bits, carry, src);
    if (!carry)
        goto copy_match;
    length = 3;
    RNC_NEXT_BIT(bits, carry, src);
    if (!carry)
        goto get_offset;
    length = *src++;
    if (length == 0) {
        RNC_NEXT_BIT(bits, carry, src);
        goto check_chunk;
    }
    length += RNC_EXTENDED_LENGTH;
    goto get_offset;

long_offset:
    RNC_NEXT_BIT(bits, carry, src);
    offset = (offset << 1) + carry;
    offset |= 4;
    RNC_NEXT_BIT(bits, carry, src);
    if (carry)
        goto swap_offset;
    goto extra_offset_bit;

check_chunk:
    if (carry) {
        bits <<= 1;
        goto next_token;
    }

    {
        unsigned int count = *sp++;
        if (count != 0) {
            do {
                *dst++ = *sp++;
            } while (--count != 0);
        }
    }
}

/* Report the expanded length, preserving the caller's file position. */
int NuPPGetSize(NUFILE file)
{
    NuPPHeader header;
    int size;
    int position = NuFileSeek(file, 0, NUFILE_SEEK_CURRENT);

    NuFileSeek(file, 0, NUFILE_SEEK_START);
    NuFileRead(file, &header, sizeof(header));
    if (header.magic == RNC_METHOD_2) {
        header.unpacked = SwapLength(header.unpacked);
        header.packed = SwapLength(header.packed);
        header.packed += RNC_HEADER_SIZE - sizeof(header);
        size = header.unpacked;
    } else {
        size = NuFileOpenSize(file);
    }
    NuFileSeek(file, position, NUFILE_SEEK_START);
    return size;
}
