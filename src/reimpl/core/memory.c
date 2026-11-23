/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004F190-0x8004F924: hypothetical source file core/memory.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "core/memory.h"
#include "core/debug.h"
#include "core/unpack.h"
#ifdef PLATFORM_PC
#include <stdint.h>
#endif

GVAR(struct MemBlk *, HeapCursor);

/* Retain the original allocation address when native pointers need stronger alignment. */
void *AllocAlignedMemory(u32 size)
{
#if defined(PLATFORM_PC) && __SIZEOF_POINTER__ > 4
    const uintptr_t mask = _Alignof(void *) - 1;
    const u32 overhead = sizeof(void *) + mask;
    u8 *base;
    void **prefix;

    if (size > UINT32_MAX - overhead - 3) {
        return NULL;
    }
    base = AllocMemory(size + overhead);

    if (base == NULL) {
        return NULL;
    }
    prefix = (void **)(((uintptr_t)base + mask) & ~mask);
    *prefix = base;
    return prefix + 1;
#else
    return AllocMemory(size);
#endif
}

void FreeAlignedMemory(void *storage)
{
#if defined(PLATFORM_PC) && __SIZEOF_POINTER__ > 4
    if (storage != NULL) {
        FreeMemory(((void **)storage)[-1]);
    }
#else
    FreeMemory(storage);
#endif
}

// 0x8004F190
/* Byte copy, forwards. */
void CopyBytes(u8 *dst, const u8 *src, u32 n)
{
    while (n != 0) {
        *dst++ = *src++;
        n--;
    }
}

// 0x8004F1B8
/* memset */
void FillBytes(u8 *dst, u32 n, int value)
{
    while (n != 0) {
        *dst++ = value;
        n--;
    }
}

// 0x8004F1D8
void ClearBytes(u8 *dst, u32 n)
{
    while (n != 0) {
        *dst++ = 0;
        n--;
    }
}

// 0x8004F1F8
u16 SetMemoryFlags(int a)
{
    u16 old = MemoryDebugFlags;

    MemoryDebugFlags = a;
    return old;
}

// 0x8004F208
/* Fills the heap area with 0xFF and makes it one block with the free bit set behind the sentinel HeapSentinel. */
void InitMemoryHeap(u8 *area, int size)
{
    MemBlk *blk = (MemBlk *)area;
    int i;

    MemorySerial = 2;
    for (i = 0; i < size; i++) {
        area[i] = 0xFF;
    }
    size &= ~3;
    HeapSentinel.flags = 0;
    HeapSentinel.age = 1;
    P32_SET(HeapSentinel.next, blk);
    blk->flags = size - 12;
    P32_SET(blk->next, &HeapSentinel);
    blk->age = 0;
    HeapSentinel.flags &= ~1;
    HeapCursor = blk;
    blk->flags |= 1;
}

// 0x8004F29C
/* Block size (flags without the in-use bit) times (unk0C + 3), 16 bit. */
u16 GetBlockSize(MemBlk *blk)
{
    u32 count = blk->flags & ~1;
    u32 sum = 0;
    u32 i;

    if (count != 0) {
        u32 step = blk->unk0C;

        for (i = 0; i < count; i++) {
            sum += step + 3;
        }
    }
    return (u16)sum;
}

// 0x8004F2E8
/* Sets each of the three words unless its argument is -1. */
void SetMemoryLimits(int a, int b, int c)
{
    if (a != -1) {
        MemoryMinSize = a;
    }
    if (b != -1) {
        MemoryMaxSize = b;
    }
    if (c != -1) {
        MemoryExcludedSize = c;
    }
}

// 0x8004F318
/* Allocates `size` bytes (rounded up to 4) from the heap: first fit starting at the allocation cursor, merging free
 * neighbours on the way and splitting the block when more than 24 bytes remain. The memory is filled with 1.
 * Returns 0 when the size is out of the allowed range (MemoryMinSize .. MemoryMaxSize, and not MemoryExcludedSize) or when no
 * block is large enough; the debug flags in MemoryDebugFlags select the messages. */
void *AllocMemory(u32 size)
{
    u32 len = (size + 3) & ~3u;
    MemBlk *blk;
    MemBlk *next;
    MemBlk *rest;
    u32 left;
    u8 *data;
    u8 *p;

    if (!(MemoryMinSize < len && len < MemoryMaxSize) || len == MemoryExcludedSize) {
        if (MemoryDebugFlags & 0x10) {
            printf(TrappedMemorySizeFormat, size, len);
        }
        return 0;
    }

    blk = &HeapSentinel;
    HeapCursor = blk;
    for (;;) {
        if (blk->flags & 1) {
            next = P32_GET(blk->next);
            while (next->flags & 1) {
                u32 f;

                if (HeapCursor == next) {
                    HeapCursor = blk;
                }
                P32_SET(blk->next, P32_GET(next->next));
                f = next->flags;
                next = P32_GET(blk->next);
                blk->age = 0;
                blk->flags = blk->flags + 12 + (f & ~1);
            }
            if ((blk->flags & ~1u) >= len) {
                break;
            }
        }
        blk = P32_GET(blk->next);
        if (blk == HeapCursor) {
            if (MemoryDebugFlags & 8) {
                if (MemoryDebugFlags & 0x10) {
                    printf(NoMemoryForBlockFormat, size);
                } else {
                    DebugPrintf((u32)(uptr)NoMemoryForBlockFormat, size);
                }
                if (MemoryDebugFlags & 0x20) {
                    DumpHeap();
                }
            }
            return 0;
        }
    }

    left = (blk->flags & ~1u) - len;
    if (left >= 0x19) {
        rest = (MemBlk *)((u8 *)blk + len + 12);
        P32_SET(rest->next, P32_GET(blk->next));
        P32_SET(blk->next, rest);
        rest->flags = left - 12;
        blk->flags = len;
        rest->flags |= 1;
        rest->age = 0;
    }
    blk->flags &= ~1u;
    blk->age = MemorySerial;
    data = (u8 *)blk + 12;
    if (len != 0) {
        for (p = data; p < data + len; p++) {
            *p = 1;
        }
    }
    return data;
}

// 0x8004F558
/* Merges every run of blocks that have the bit set into the first block of the run (size + 12 per header gained)
 * and moves the allocation cursor HeapCursor back when it pointed into a merged block. */
void MergeFreeBlocks(void)
{
    MemBlk *a = &HeapSentinel;
    MemBlk *b;

    HeapCursor = a;
    do {
        if (a->flags & 1) {
            b = P32_GET(a->next);
            while (b->flags & 1) {
                u32 f;

                if (HeapCursor == b) {
                    HeapCursor = a;
                }
                P32_SET(a->next, P32_GET(b->next));
                f = b->flags;
                b = P32_GET(a->next);
                a->age = 0;
                a->flags = a->flags + 12 + (f & ~1);
            }
        }
        a = P32_GET(a->next);
    } while (a != HeapCursor);
}

// 0x8004F5FC
/* Marks the 12 byte header in front of `data` as cleaned (bit 0 of its first word) and remembers it. */
void FreeMemory(void *data)
{
    u32 *header;

    if (data == NULL) {
        return;
    }
    header = (u32 *)((u8 *)data - 0xC);
    *(u16 *)((u8 *)data - 8) = 0;
    HeapCursor = header;
    header[0] |= 1;
}

// 0x8004F620
/* Debug dump of the heap: one "Free/Used <age>:<address>: <size>" cell per block, three cells per line. */
void DumpHeap(void)
{
    MemBlk *blk;
    s16 col;

    if (!(MemoryDebugFlags & 0x10)) {
        return;
    }
    printf(HeapDumpSeparator);
    col = 0;
    blk = &HeapSentinel;
    do {
        printf((blk->flags & 1) ? HeapFreeBlockFormat : HeapUsedBlockFormat, blk->age, blk, blk->flags & ~1);
        col++;
        if (col >= 3) {
            col = 0;
            printf(HeapDumpNewline);
        }
        blk = P32_GET(blk->next);
    } while (blk != &HeapSentinel);
    printf(HeapDumpNewline);
}

// 0x8004F6FC
/* Largest free / used block and the numbers of free / used blocks of the heap (bit 0 of the flags = free). */
void GetMemoryStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount)
{
    MemBlk *blk = &HeapSentinel;

    *usedMax = 0;
    *usedCount = 0;
    *freeMax = 0;
    *freeCount = 0;
    do {
        u32 size = blk->flags & ~1;

        if (blk->flags & 1) {
            if (*freeMax < (int)size) {
                *freeMax = size;
            }
            (*freeCount)++;
        } else {
            if (*usedMax < (int)size) {
                *usedMax = size;
            }
            (*usedCount)++;
        }
        blk = P32_GET(blk->next);
    } while (blk != &HeapSentinel);
}

// 0x8004F79C
/* Displays the current allocation statistics. */
void ShowMemoryInfo(void)
{
    int freeMax;
    int usedMax;
    int freeCount;
    int usedCount;

    GetMemoryStats(&freeMax, &usedMax, &freeCount, &usedCount);
    DebugPrintf((u32)(uptr)FreeLargestFormat, freeCount, freeMax);
    DebugPrintf((u32)(uptr)UsedLargestFormat, usedCount, usedMax);
}

// 0x8004F7F8
/* Prints allocation statistics through the debug output. */
void PrintMemoryStats(void)
{
    int freeMax;
    int usedMax;
    int freeCount;
    int usedCount;

    GetMemoryStats(&freeMax, &usedMax, &freeCount, &usedCount);
    printf(FreeLargestLineFormat, freeCount, freeMax);
    printf(UsedLargestLineFormat, usedCount, usedMax);
}

// 0x8004F854
u16 NextMemorySerial(void)
{
    return ++MemorySerial;
}

// 0x8004F86C
/* Sets the free bit (and clears the age) of every block that has not aged below `limit`; remembers the limit. */
void FreeAgedBlocks(u32 limit)
{
    MemBlk *blk = &HeapSentinel;
    u16 lim = limit;

    do {
        if (!(blk->flags & 1) && !(blk->age < lim)) {
            blk->flags |= 1;
            blk->age = 0;
            HeapCursor = blk;
        }
        blk = P32_GET(blk->next);
    } while (blk != &HeapSentinel);
    MemorySerial = limit;
}

// 0x8004F8CC
void SetHeapParams(const u32 *src)
{
    int i;

    for (i = 0; i < 6; i++) {
        HeapParams[i] = src[i];
    }
}

// 0x8004F8FC
void SetDefaultHeapParams(void)
{
    SetHeapParams(DefaultHeapParams);
}
