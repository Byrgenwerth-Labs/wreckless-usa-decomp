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

/* The low sentinel bit signals when to fetch another control byte. */
static inline unsigned int NextBit(unsigned int *bits, unsigned char **src)
{
    unsigned int carry;

    *bits <<= 1;
    carry = (*bits >> 8) & 1;
    *bits &= 0xff;
    if (!*bits) {
        *bits = (*(*src)++ << 1) + carry;
        carry = (*bits >> 8) & 1;
    }
    return carry;
}

#define RNC_LITERAL_RUN 9
#define RNC_RUN_BITS 4
#define RNC_MIN_GROUPS 3
#define RNC_EXTENDED_LENGTH 8
#define RNC_SHORT_MATCH 2

/* Decode method 2 literal runs and overlapping back-references.
 * The original also saves the expanded size on the stack and finishes
 * with a copy whose count stays zero. Neither affects the output. */
void NuPPUnpack(unsigned char *src, unsigned char *dst)
{
    unsigned int bits, offset;
    unsigned char *copy;
    int length, pairs;

    src += RNC_HEADER_SIZE;
    bits = (*src++ << 1) + 1;
    bits <<= 1; /* The first token starts after two flag bits. */
    for (;;) {
        /* A zero bit always denotes a literal. The sentinel is one, so
         * the byte only needs refilling at the end of a literal run. */
        bits <<= 1;
        while (!((bits >> 8) & 1)) {
            *dst++ = *src++;
            bits <<= 1;
        }
        bits &= 0xff;
        if (!bits) {
            bits = (*src++ << 1) + 1;
            if (!((bits >> 8) & 1)) {
                *dst++ = *src++;
                continue;
            }
        }

        length = RNC_SHORT_MATCH;
        offset = 0;
        if (!NextBit(&bits, &src)) {
            length = (length << 1) + NextBit(&bits, &src);
            if (NextBit(&bits, &src)) {
                length--;
                length = (length << 1) + NextBit(&bits, &src);
                if (length == RNC_LITERAL_RUN) {
                    int count = RNC_RUN_BITS;
                    do {
                        offset = (offset << 1) + NextBit(&bits, &src);
                    } while (--count);
                    count = offset + RNC_MIN_GROUPS;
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
                    } while (--count);
                    continue;
                }
            }
        } else if (NextBit(&bits, &src)) {
            length = 3;
            if (NextBit(&bits, &src)) {
                length = *src++;
                /* A zero extension ends a chunk. The next bit selects another. */
                if (!length) {
                    if (NextBit(&bits, &src))
                        continue;
                    break;
                }
                length += RNC_EXTENDED_LENGTH;
            }
        }

        /* Only a two-byte match omits the high distance bits. */
        if (length != RNC_SHORT_MATCH && NextBit(&bits, &src)) {
            offset = NextBit(&bits, &src);
            if (NextBit(&bits, &src)) {
                offset = (offset << 1) + NextBit(&bits, &src);
                offset |= 4;
                if (!NextBit(&bits, &src))
                    offset = (offset << 1) + NextBit(&bits, &src);
            } else if (!offset) {
                offset = 1;
                offset = (offset << 1) + NextBit(&bits, &src);
            }
            offset <<= 8;
        }
        offset |= *src++;
        copy = dst - offset - 1;
        if (length & 1)
            *dst++ = *copy++;
        pairs = length >> 1;
        if (!offset) {
            unsigned char value = *copy;
            do {
                dst[0] = value;
                dst[1] = value;
                dst += 2;
            } while (--pairs);
        } else {
            do {
                unsigned char first = copy[0], second = copy[1];
                dst[0] = first;
                dst[1] = second;
                copy += 2;
                dst += 2;
            } while (--pairs);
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
