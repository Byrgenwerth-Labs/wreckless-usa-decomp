#include "nu2.h"

#define MEM_FILE "..\\nu2.ps2\\nucore\\numem.c"
#define MEM_LIMIT (32 * 1024 * 1024)
#define GUARD_SIZE 12
#define BAD_LINK ((NuAllocHeader *)0xfefefefe)
#define BLOCK_SIZE(n, file) ((n) + sizeof(NuAllocHeader) + GUARD_SIZE + strlen(file))

static NuAllocHeader *alloc_list = NULL;
static int totalloc = 0;
static char blk_hdr[] = "MEMBLKHEADER";
static char blk_end[] = "MEMBLKTAIL01";
static NuDiscard *discardbuff = NULL;
static int alloccnt = 0;
static NuExternal *memexternal = NULL;
static NuExternal memext;
int highallocaddr = 0;
static int peakallocaddr = 0;

/* Release a backing allocation with its original source location. */
void NuMemDestroyDiscardable(NuDiscard *buffer)
{
    NuMemFreeFn(buffer, MEM_FILE, 172);
}

/* Allocate from an external buffer, a discardable arena or the heap. */
void *NuMemAlloc(int size)
{
    void *ptr;
    int end;

    if (memexternal) {
        memexternal->cursor->intaddr = NU_ALIGN16(memexternal->cursor->intaddr);
        if (memexternal->end.intaddr - memexternal->cursor->intaddr < size)
            return NULL;
        ptr = memexternal->cursor->voidptr;
        memexternal->cursor->u8 += size;
        return ptr;
    }
    if (discardbuff) {
        size = NU_ALIGN16(size);
        if (size < discardbuff->remaining) {
            ptr = discardbuff->next;
            discardbuff->remaining -= size;
            discardbuff->next += size;
            return ptr;
        }
        NuErrorProlog(MEM_FILE, 224)("NuMemAlloc : Failed to alloc %d bytes!", size);
        return NULL;
    }

    totalloc += size;
    ptr = malloc(size);
    if (!ptr)
        NuErrorProlog(MEM_FILE, 231)("NuMemAlloc : Failed to alloc %d bytes!", size);
    memset(ptr, 0, size);
    end = (int)ptr + size;
    if (end > highallocaddr)
        highallocaddr = end;
    if (end > peakallocaddr)
        peakallocaddr = end;
    if (end > MEM_LIMIT)
        NuDebugMsgProlog(MEM_FILE, 242)("Warning - alloc > 32MB %d @ %d", size, ptr);
    return ptr;
}

/* Release an untracked heap allocation. */
void NuMemFree(void *ptr)
{
    free(ptr);
}

/* Track heap blocks with guards, allocation sequence and the caller's file and line. */
void *NuMemAllocFn(int size, char *file, int line)
{
    NuAllocHeader *block;
    unsigned char *ptr, *tail;
    int end, bytes;

    if (size <= 0)
        NuErrorProlog(MEM_FILE, 309)("Alloc failed %d requested at : %s (%d)", size, file, line);
    if (memexternal) {
        memexternal->cursor->intaddr = NU_ALIGN16(memexternal->cursor->intaddr);
        if (memexternal->end.intaddr - memexternal->cursor->intaddr >= size) {
            ptr = memexternal->cursor->u8;
            memexternal->cursor->u8 += size;
            return ptr;
        }
        return NULL;
    }
    if (discardbuff) {
        size = NU_ALIGN16(size);
        if (size < discardbuff->remaining) {
            unsigned char *data = discardbuff->next;
            discardbuff->remaining -= size;
            discardbuff->next += size;
            return data;
        }
        return NULL;
    }

    bytes = size + 1; /* Allow for the file name terminator. */
    ptr = malloc(BLOCK_SIZE(bytes, file));
    if (!ptr) {
        NuDebugMsgProlog(MEM_FILE, 337)("Alloc failed %d requested at : %s (%d)", size, file, line);
        NuErrorProlog(MEM_FILE, 338)("Alloc failed %d requested at : %s (%d)", size, file, line);
    } else {
        memset(ptr, 0, BLOCK_SIZE(bytes, file));
        totalloc += size;
        block = (NuAllocHeader *)ptr;
        block->size = size;
        memcpy(block->guard, blk_hdr, GUARD_SIZE);
        tail = (unsigned char *)(block + 1);
        tail += size;
        memcpy(tail, blk_end, GUARD_SIZE);
        strcpy((char *)tail + GUARD_SIZE, file);
        block->line = line;
        block->count = alloccnt++;
        block->next = alloc_list;
        if (alloc_list)
            alloc_list->prev = block;
        alloc_list = block;
        block->prev = NULL;
        ptr = (unsigned char *)(block + 1);
    }
    if ((int)ptr & NU_ALIGN_MASK)
        NuDebugMsgProlog(MEM_FILE, 364)("Warning misaligned alloc ***************************************************");
    end = (int)ptr + size;
    if (end > highallocaddr)
        highallocaddr = end;
    if (end > peakallocaddr)
        peakallocaddr = end;
    if (end > MEM_LIMIT)
        NuDebugMsgProlog(MEM_FILE, 373)("Warning - alloc > 32MB %d @ %d", size, ptr);
    return ptr;
}

/* Check the guards and unlink a tracked block before freeing it. */
void NuMemFreeFn(void *ptr, char *file, int line)
{
    NuAllocHeader *block;

    if (memexternal)
        NuErrorProlog(MEM_FILE, 482)("cannot free while memexternal active");
    if (!ptr) {
        NuDebugMsgProlog(MEM_FILE, 485)("Invalid Free attempted at : %s (%d)", file, line);
        return;
    }

    block = (NuAllocHeader *)ptr - 1;
    if (memcmp((char *)ptr + block->size, blk_end, GUARD_SIZE))
        NuDebugMsgProlog(MEM_FILE, 493)("Mem Block tail overwritten %s (%d)", file, line);
    if (memcmp(block->guard, blk_hdr, GUARD_SIZE))
        NuDebugMsgProlog(MEM_FILE, 497)("Mem Block header overwritten %s (%d)", file, line);
    if (!block->next && !block->prev)
        NuDebugMsgProlog(MEM_FILE, 500)("Attempted to free already free memory %s (%d)", file, line);
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev)
        block->prev->next = block->next;
    else
        alloc_list = block->next;
    block->next = NULL;
    block->prev = NULL;
    totalloc -= block->size;
    free(block);
}

/* Report outstanding blocks at or above the requested size and check the links. */
void NuMemDumpFn(int minSize)
{
    NuAllocHeader *block;
    char *file;

    for (block = alloc_list; block; block = block->next) {
        file = (char *)(block + 1) + block->size + GUARD_SIZE;
        if (block->size >= minSize)
            NuDebugMsgProlog(MEM_FILE, 572)("Mem block not released %s(%d)[CNT:%d] ->%d bytes",
                                          file, block->line, block->count, block->size);
        if (block->next == BAD_LINK)
            NuErrorProlog(MEM_FILE, 575)("Next memlist pointer is duff");
        if (block->next && block->next->next == BAD_LINK)
            NuErrorProlog(MEM_FILE, 579)("Next but one memlist pointer is duff");
    }
    NuDebugMsgProlog(MEM_FILE, 583)("Total allocated memory %d", totalloc);
}

/* Check the first block's tail and return its address when present. */
void *NuMemValidateFn(void)
{
    NuAllocHeader *block = alloc_list;
    char *tail, *file;

    if (block) {
        tail = (char *)(block + 1);
        tail += block->size;
        file = tail + GUARD_SIZE;
        if (memcmp(tail, blk_end, GUARD_SIZE)) {
            NuDebugMsgProlog(MEM_FILE, 538)("Mem Block tail overwritten (@%d) [%s(%d)]", tail, file, block->line);
        }
        return tail;
    }
    return NULL;
}

/* Release the entire allocation list. */
void NuMemFlushFn(void)
{
    NuAllocHeader *block = alloc_list;
    NuAllocHeader *next;

    while (block) {
        next = block->next;
        free(block);
        block = next;
    }
}

/* Return the greatest end address observed on the heap. */
int NuMemGetPeakAllocAddr(void)
{
    return peakallocaddr;
}

/* Switch arenas and return the old one. */
NuDiscard *NuMemSetDiscardable(NuDiscard *buffer)
{
    NuDiscard *previous = discardbuff;
    discardbuff = buffer;
    return previous;
}

/* Rewind a discardable arena to just past its header. */
void NuMemFlushDiscardable(NuDiscard *buffer)
{
    if (buffer) {
        buffer->remaining = buffer->size;
        buffer->next = (unsigned char *)(buffer + 1);
    }
}

/* Allocate an arena outside the active discardable buffer. */
NuDiscard *NuMemCreateDiscardable(int size)
{
    NuDiscard *previous = NuMemSetDiscardable(NULL);
    NuDiscard *buffer = NuMemAllocFn(size + sizeof(NuDiscard), MEM_FILE, 157);

    if (buffer) {
        buffer->size = size;
        NuMemFlushDiscardable(buffer);
    }
    NuMemSetDiscardable(previous);
    return buffer;
}

/* Install a caller-owned cursor and optional limit, or resume heap allocation. */
void NuMemSetExternal(VARIPTR *buffer, VARIPTR *end)
{
    if (buffer) {
        memexternal = &memext;
        memext.cursor = buffer;
        if (end)
            memext.end = *end;
    } else {
        memexternal = NULL;
    }
}
