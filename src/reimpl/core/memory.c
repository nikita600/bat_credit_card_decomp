/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004F190-0x8004F924: hypothetical source file core/memory.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "core/memory.h"
#include "core/debug.h"
#include "core/unpack.h"
#ifdef PLATFORM_PC
#include <stdint.h>
#include "plat_host.h"
#endif

GVAR(struct MemBlk *, HeapCursor);

#ifndef BAT_ORIGINAL_LAYOUT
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
#endif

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

/* Bytes in front of a block's data, and the alignment of block sizes. */
#define MEMBLK_HEADER ((u32)__builtin_offsetof(MemBlk, unk0C))
#define MEMBLK_ROUND  ((u32)sizeof(void *) - 1)

#ifdef PLATFORM_PC
/* Host heap (docs/pc_port/native_plan.md, N4): every block is an ordinary allocation (header MemBlk + data), so a bad access
 * to the memory of a block is seen by the sanitizers and the debug allocator; the game's limits are kept by a byte budget.
 * The blocks form the same circular list behind HeapSentinel, in allocation order; a freed block is released at once. */
#define MEMBLK_NATIVE_HEADER (((u32)sizeof(MemBlk) + 15u) & ~15u)
#define MEMBLK_LIVE 0xB10Cu   /* pad06 of a live block */
#define MEMBLK_DEAD 0xDEADu   /* pad06 of a released block that waits in the quarantine */
#define HEAP_QUARANTINE 256   /* released blocks stay allocated (poisoned) for this many releases, so a second release is seen */
static u32 HeapBudget;
static u32 HeapUsed;
static MemBlk *Quarantine[HEAP_QUARANTINE];
static u32 QuarantineNext;

// 0x8004F208
/* Starts an empty heap with a budget of `size` bytes (the area itself is not used). */
void InitMemoryHeap(u8 *area, int size)
{
    (void)area;
    MemorySerial = 2;
    HeapBudget = (u32)size;
    HeapUsed = 0;
    HeapSentinel.flags = 0;
    HeapSentinel.age = 1;
    HeapSentinel.next = &HeapSentinel;
    HeapSentinel.prev = &HeapSentinel;
    HeapCursor = &HeapSentinel;
}
#else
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
    size &= ~(int)MEMBLK_ROUND;
    HeapSentinel.flags = 0;
    HeapSentinel.age = 1;
    HeapSentinel.next = blk;
    blk->flags = size - MEMBLK_HEADER;
    blk->next = &HeapSentinel;
    blk->age = 0;
    HeapSentinel.flags &= ~1;
    HeapCursor = blk;
    blk->flags |= 1;
}
#endif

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

#ifdef PLATFORM_PC
// 0x8004F318
/* Allocates `size` bytes (rounded up to the pointer size) as an own host block; the memory is filled with 1.
 * Returns 0 when the size is out of the allowed range (MemoryMinSize .. MemoryMaxSize, and not MemoryExcludedSize) or when the
 * budget of the heap is used up; the debug flags in MemoryDebugFlags select the messages. */
void *AllocMemory(u32 size)
{
    u32 len = (size + MEMBLK_ROUND) & ~MEMBLK_ROUND;
    MemBlk *blk;
    u8 *data;

    if (!(MemoryMinSize < len && len < MemoryMaxSize) || len == MemoryExcludedSize) {
        if (MemoryDebugFlags & 0x10) {
            printf(TrappedMemorySizeFormat, size, len);
        }
        return 0;
    }
    blk = len <= HeapBudget && HeapUsed <= HeapBudget - len ? (MemBlk *)Plat_HeapAlloc(MEMBLK_NATIVE_HEADER + len) : NULL;
    if (blk == NULL) {
        if (MemoryDebugFlags & 8) {
            if (MemoryDebugFlags & 0x10) {
                printf(NoMemoryForBlockFormat, size);
            } else {
                DebugPrintf(NoMemoryForBlockFormat, size);
            }
            if (MemoryDebugFlags & 0x20) {
                DumpHeap();
            }
        }
        return 0;
    }
    HeapUsed += len + MEMBLK_HEADER;
    blk->flags = len;
    blk->age = MemorySerial;
    blk->pad06 = MEMBLK_LIVE;
    blk->prev = HeapSentinel.prev;
    blk->next = &HeapSentinel;
    HeapSentinel.prev->next = blk;
    HeapSentinel.prev = blk;
    data = (u8 *)blk + MEMBLK_NATIVE_HEADER;
    {
        u32 i;

        for (i = 0; i < len; i++) {
            data[i] = 1;
        }
    }
    return data;
}
#else
// 0x8004F318
/* Allocates `size` bytes (rounded up to 4) from the heap: first fit starting at the allocation cursor, merging free
 * neighbours on the way and splitting the block when more than 24 bytes remain. The memory is filled with 1.
 * Returns 0 when the size is out of the allowed range (MemoryMinSize .. MemoryMaxSize, and not MemoryExcludedSize) or when no
 * block is large enough; the debug flags in MemoryDebugFlags select the messages. */
void *AllocMemory(u32 size)
{
    u32 len = (size + MEMBLK_ROUND) & ~MEMBLK_ROUND;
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
            next = blk->next;
            while (next->flags & 1) {
                u32 f;

                if (HeapCursor == next) {
                    HeapCursor = blk;
                }
                blk->next = next->next;
                f = next->flags;
                next = blk->next;
                blk->age = 0;
                blk->flags = blk->flags + MEMBLK_HEADER + (f & ~1);
            }
            if ((blk->flags & ~1u) >= len) {
                break;
            }
        }
        blk = blk->next;
        if (blk == HeapCursor) {
            if (MemoryDebugFlags & 8) {
                if (MemoryDebugFlags & 0x10) {
                    printf(NoMemoryForBlockFormat, size);
                } else {
                    DebugPrintf(NoMemoryForBlockFormat, size);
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
        rest = (MemBlk *)((u8 *)blk + len + MEMBLK_HEADER);
        rest->next = blk->next;
        blk->next = rest;
        rest->flags = left - MEMBLK_HEADER;
        blk->flags = len;
        rest->flags |= 1;
        rest->age = 0;
    }
    blk->flags &= ~1u;
    blk->age = MemorySerial;
    data = (u8 *)blk + MEMBLK_HEADER;
    if (len != 0) {
        for (p = data; p < data + len; p++) {
            *p = 1;
        }
    }
    return data;
}
#endif

#ifdef PLATFORM_PC
// 0x8004F558
/* Nothing to merge: freed blocks are released at once. */
void MergeFreeBlocks(void)
{
}
#else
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
            b = a->next;
            while (b->flags & 1) {
                u32 f;

                if (HeapCursor == b) {
                    HeapCursor = a;
                }
                a->next = b->next;
                f = b->flags;
                b = a->next;
                a->age = 0;
                a->flags = a->flags + MEMBLK_HEADER + (f & ~1);
            }
        }
        a = a->next;
    } while (a != HeapCursor);
}
#endif

#ifdef PLATFORM_PC
// 0x8004F5FC
/* Releases the block that holds `data`. A pointer that is not a live block of the heap (a second release, a pointer into another
 * buffer) is reported and ignored: the original only set a flag in the bytes in front of it. */
void FreeMemory(void *data)
{
    MemBlk *blk;
    MemBlk *old;
    u32 len;

    if (data == NULL) {
        return;
    }
    blk = (MemBlk *)((u8 *)data - MEMBLK_NATIVE_HEADER);
    if (blk->pad06 != MEMBLK_LIVE) {
        Plat_HeapError(blk->pad06 == MEMBLK_DEAD ? "second release of a block" : "release of a pointer that is not a heap block", data,
                       __builtin_return_address(0));
        return;
    }
    blk->prev->next = blk->next;
    blk->next->prev = blk->prev;
    len = blk->flags & ~1u;
    HeapUsed -= len + MEMBLK_HEADER;
    blk->pad06 = MEMBLK_DEAD;
    {
        u32 i;

        for (i = 0; i < len; i++) {
            ((u8 *)data)[i] = 0xDD;
        }
    }
    old = Quarantine[QuarantineNext];
    Quarantine[QuarantineNext] = blk;
    QuarantineNext = (QuarantineNext + 1) % HEAP_QUARANTINE;
    if (old != NULL) {
        Plat_HeapFree(old);
    }
}
#else
// 0x8004F5FC
/* Marks the block header in front of `data` as cleaned (bit 0 of its first word) and remembers it. */
void FreeMemory(void *data)
{
    MemBlk *header;

    if (data == NULL) {
        return;
    }
    header = (MemBlk *)((u8 *)data - MEMBLK_HEADER);
    header->age = 0;
    HeapCursor = header;
    header->flags |= 1;
}
#endif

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
        blk = blk->next;
    } while (blk != &HeapSentinel);
    printf(HeapDumpNewline);
}

#ifdef PLATFORM_PC
// 0x8004F6FC
/* Largest free / used block and the numbers of free / used blocks: the free memory is one block (the rest of the budget). */
void GetMemoryStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount)
{
    MemBlk *blk;

    *usedMax = 0;
    *usedCount = 0;
    for (blk = HeapSentinel.next; blk != &HeapSentinel; blk = blk->next) {
        if (*usedMax < (int)blk->flags) {
            *usedMax = blk->flags;
        }
        (*usedCount)++;
    }
    *freeMax = HeapBudget > HeapUsed + MEMBLK_HEADER ? (int)(HeapBudget - HeapUsed - MEMBLK_HEADER) : 0;
    *freeCount = *freeMax != 0;
}
#else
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
        blk = blk->next;
    } while (blk != &HeapSentinel);
}
#endif

// 0x8004F79C
/* Displays the current allocation statistics. */
void ShowMemoryInfo(void)
{
    int freeMax;
    int usedMax;
    int freeCount;
    int usedCount;

    GetMemoryStats(&freeMax, &usedMax, &freeCount, &usedCount);
    DebugPrintf(FreeLargestFormat, freeCount, freeMax);
    DebugPrintf(UsedLargestFormat, usedCount, usedMax);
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

#ifdef PLATFORM_PC
// 0x8004F86C
/* Releases every block that has not aged below `limit`; remembers the limit. */
void FreeAgedBlocks(u32 limit)
{
    MemBlk *blk = HeapSentinel.next;
    u16 lim = limit;

    while (blk != &HeapSentinel) {
        MemBlk *next = blk->next;

        if (!(blk->age < lim)) {
            FreeMemory((u8 *)blk + MEMBLK_NATIVE_HEADER);
        }
        blk = next;
    }
    MemorySerial = limit;
}
#else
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
        blk = blk->next;
    } while (blk != &HeapSentinel);
    MemorySerial = limit;
}
#endif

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
