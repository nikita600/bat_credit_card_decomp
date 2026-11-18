/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004F190-0x8004F924: hypothetical source file core/memory.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u16 D_8006A128, D_80069F94, AssetDebugFlags, D_80069FAC, D_80069FE4, D_8006A154;

extern u32 D_80069FD8, D_80069FDC, D_80069FE0;

extern u32 HeapParams[];         /* 6 words */

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

extern const u32 DefaultHeapParams[];   /* 6 words, see SetDefaultHeapParams */

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

extern char D_80024D0C[], D_80024D24[], D_80024D3C[], D_80024D58[];

extern u16 D_8006A154;

extern MemBlk *HeapCursor;

extern char D_80024C94[], D_80024CB8[], D_80024CD4[], D_80024CE4[], D_80024CF8[], D_80069FE8[];

extern u32 D_80069FEC, D_80069FD8, D_80069FDC, D_80069FE0;

extern u16 D_80069FE4;

extern u16 D_80069FAC;

/* Byte copy, forwards. */
// 0x8004F190
void CopyBytes(u8 *dst, const u8 *src, u32 n)
{
    while (n != 0) {
        *dst++ = *src++;
        n--;
    }
}

/* memset */
// 0x8004F1B8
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
    u16 old = D_80069FE4;

    D_80069FE4 = a;
    return old;
}

/* Fills the heap area with 0xFF and makes it one block with the free bit set behind the sentinel HeapSentinel. */
// 0x8004F208
void InitMemoryHeap(u8 *area, int size)
{
    MemBlk *blk = (MemBlk *)area;
    int i;

    D_8006A154 = 2;
    for (i = 0; i < size; i++) {
        area[i] = 0xFF;
    }
    size &= ~3;
    HeapSentinel.flags = 0;
    HeapSentinel.age = 1;
    HeapSentinel.next = blk;
    blk->flags = size - 12;
    blk->next = &HeapSentinel;
    blk->age = 0;
    HeapSentinel.flags &= ~1;
    HeapCursor = blk;
    blk->flags |= 1;
}

/* Block size (flags without the in-use bit) times (unk0C + 3), 16 bit. */
// 0x8004F29C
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

/* Sets each of the three words unless its argument is -1. */
// 0x8004F2E8
void SetMemoryLimits(int a, int b, int c)
{
    if (a != -1) {
        D_80069FD8 = a;
    }
    if (b != -1) {
        D_80069FDC = b;
    }
    if (c != -1) {
        D_80069FE0 = c;
    }
}

/* Allocates `size` bytes (rounded up to 4) from the heap: first fit starting at the allocation cursor, merging free
 * neighbours on the way and splitting the block when more than 24 bytes remain. The memory is filled with 1.
 * Returns 0 when the size is out of the allowed range (D_80069FD8 .. D_80069FDC, and not D_80069FE0) or when no
 * block is large enough; the debug flags in D_80069FE4 select the messages. */
// 0x8004F318
void *AllocMemory(u32 size)
{
    u32 len = (size + 3) & ~3u;
    MemBlk *blk, *next, *rest;
    u32 left;
    u8 *data, *p;

    if (!(D_80069FD8 < len && len < D_80069FDC) || len == D_80069FE0) {
        if (D_80069FE4 & 0x10) {
            printf(D_80024C94, size, len);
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
                blk->flags = blk->flags + 12 + (f & ~1);
            }
            if ((blk->flags & ~1u) >= len) {
                break;
            }
        }
        blk = blk->next;
        if (blk == HeapCursor) {
            if (D_80069FE4 & 8) {
                if (D_80069FE4 & 0x10) {
                    printf(D_80024CB8, size);
                } else {
                    DebugPrintf((u32)D_80024CB8, size);
                }
                if (D_80069FE4 & 0x20) {
                    DumpHeap();
                }
            }
            return 0;
        }
    }

    left = (blk->flags & ~1u) - len;
    if (left >= 0x19) {
        rest = (MemBlk *)((u8 *)blk + len + 12);
        rest->next = blk->next;
        blk->next = rest;
        rest->flags = left - 12;
        blk->flags = len;
        rest->flags |= 1;
        rest->age = 0;
    }
    blk->flags &= ~1u;
    blk->age = D_8006A154;
    data = (u8 *)blk + 12;
    if (len != 0) {
        for (p = data; p < data + len; p++) {
            *p = 1;
        }
    }
    return data;
}

/* Merges every run of blocks that have the bit set into the first block of the run (size + 12 per header gained)
 * and moves the allocation cursor HeapCursor back when it pointed into a merged block. */
// 0x8004F558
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
                a->flags = a->flags + 12 + (f & ~1);
            }
        }
        a = a->next;
    } while (a != HeapCursor);
}

/* Marks the 12 byte header in front of `data` as cleaned (bit 0 of its first word) and remembers it. */
// 0x8004F5FC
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

/* Debug dump of the heap: one "Free/Used <age>:<address>: <size>" cell per block, three cells per line. */
// 0x8004F620
void DumpHeap(void)
{
    MemBlk *blk;
    s16 col;

    if (!(D_80069FE4 & 0x10)) {
        return;
    }
    printf(D_80024CD4);
    col = 0;
    blk = &HeapSentinel;
    do {
        printf((blk->flags & 1) ? D_80024CE4 : D_80024CF8, blk->age, blk, blk->flags & ~1);
        col++;
        if (col >= 3) {
            col = 0;
            printf(D_80069FE8);
        }
        blk = blk->next;
    } while (blk != &HeapSentinel);
    printf(D_80069FE8);
}

/* Largest free / used block and the numbers of free / used blocks of the heap (bit 0 of the flags = free). */
// 0x8004F6FC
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

// 0x8004F79C
void ShowMemoryInfo(void)
{
    int freeMax, usedMax, freeCount, usedCount;

    GetMemoryStats(&freeMax, &usedMax, &freeCount, &usedCount);
    DebugPrintf((u32)D_80024D0C, freeCount, freeMax);
    DebugPrintf((u32)D_80024D24, usedCount, usedMax);
}

// 0x8004F7F8
void PrintMemoryStats(void)
{
    int freeMax, usedMax, freeCount, usedCount;

    GetMemoryStats(&freeMax, &usedMax, &freeCount, &usedCount);
    printf(D_80024D3C, freeCount, freeMax);
    printf(D_80024D58, usedCount, usedMax);
}

// 0x8004F854
u16 NextMemorySerial(void)
{
    return ++D_8006A154;
}

/* Sets the free bit (and clears the age) of every block that has not aged below `limit`; remembers the limit. */
// 0x8004F86C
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
    D_8006A154 = limit;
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
