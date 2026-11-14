/* cflags: -fno-inline -fno-ipa-pure-const */
/* Small functions of the memory/asset block 0x8004ED40-0x80050100: sub file loading, frame timer callback, heap
 * header setup and statistics.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern char D_80024D0C[], D_80024D24[], D_80024D3C[], D_80024D58[];
extern u32 D_80069FC0;
extern s32 D_80069FD0, D_80069FD4;
extern u16 D_8006A154;
extern MemBlk *D_8006A150;
extern u32 D_80084890[];         /* 6 words, see func_8004F8CC */

/* Size in bytes of the sub file `sub` (sectors << 11), 0 if the entry does not exist. */
// 0x8004EE5C
int Mcd_GetSubFileSize(u32 key, const u8 *sub)
{
    s16 *entry = Mcd_GetSubFileEntry(key, sub);

    return entry != 0 ? entry[0] << 11 : 0;
}

/* Loads a sub file (from byte `skip` on; 0 = from the start) with LoadMdtFile. Returns 4 when it is not found. */
// 0x8004F05C
int func_8004F05C(u32 key, u32 buffer, const u8 *sub, int skip)
{
    s16 *entry = Mcd_GetSubFileEntry(key, sub);

    if (entry == 0) {
        return 4;
    }
    if (skip == 0) {
        skip = entry[0];
    }
    D_80069FC0 = entry[0] - skip;
    return LoadMdtFile(key, buffer, entry[1], skip);
}

// 0x8004F0D4
void func_8004F0D4(u32 unused, u32 amount)
{
    if (amount == 0) {
        amount = D_80069FC0;
    }
    D_80069FC0 -= amount;
    func_80050094();
}

/* Draw sync callback: remembers the root counter value and its maximum. */
// 0x8004F10C
void func_8004F10C(void)
{
    D_80069FD0 = GetRCnt(0xF2000001);
    if (D_80069FD4 < D_80069FD0) {
        D_80069FD4 = D_80069FD0;
    }
}

/* Starts the root counter used for frame timing and installs func_8004F10C. */
// 0x8004F148
void func_8004F148(void)
{
    SetRCnt(0xF2000001, 0x2000, 0x2000);
    StartRCnt(0xF2000001);
    DrawSyncCallback(func_8004F10C);
}

/* Fills the heap area with 0xFF and makes it one block with the free bit set behind the sentinel D_80084880. */
// 0x8004F208
void func_8004F208(u8 *area, int size)
{
    MemBlk *blk = (MemBlk *)area;
    int i;

    D_8006A154 = 2;
    for (i = 0; i < size; i++) {
        area[i] = 0xFF;
    }
    size &= ~3;
    D_80084880.flags = 0;
    D_80084880.age = 1;
    D_80084880.next = blk;
    blk->flags = size - 12;
    blk->next = &D_80084880;
    blk->age = 0;
    D_80084880.flags &= ~1;
    D_8006A150 = blk;
    blk->flags |= 1;
}

/* Block size (flags without the in-use bit) times (unk0C + 3), 16 bit. */
// 0x8004F29C
u16 func_8004F29C(MemBlk *blk)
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

/* Largest free / used block and the numbers of free / used blocks of the heap (bit 0 of the flags = free). */
// 0x8004F6FC
void Memory_GetStats(int *freeMax, int *usedMax, int *freeCount, int *usedCount)
{
    MemBlk *blk = &D_80084880;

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
    } while (blk != &D_80084880);
}

// 0x8004F79C
void Debug_ShowDebugInfo(void)
{
    int freeMax, usedMax, freeCount, usedCount;

    Memory_GetStats(&freeMax, &usedMax, &freeCount, &usedCount);
    Debug_Info((u32)D_80024D0C, freeCount, freeMax);
    Debug_Info((u32)D_80024D24, usedCount, usedMax);
}

// 0x8004F7F8
void Debug_PrintMemoryStats(void)
{
    int freeMax, usedMax, freeCount, usedCount;

    Memory_GetStats(&freeMax, &usedMax, &freeCount, &usedCount);
    printf(D_80024D3C, freeCount, freeMax);
    printf(D_80024D58, usedCount, usedMax);
}

/* Sets the free bit (and clears the age) of every block that has not aged below `limit`; remembers the limit. */
// 0x8004F86C
void func_8004F86C(u32 limit)
{
    MemBlk *blk = &D_80084880;
    u16 lim = limit;

    do {
        if (!(blk->flags & 1) && !(blk->age < lim)) {
            blk->flags |= 1;
            blk->age = 0;
            D_8006A150 = blk;
        }
        blk = blk->next;
    } while (blk != &D_80084880);
    D_8006A154 = limit;
}

/* One step of a lagged add-with-carry checksum over D_80084890[0..5]; returns the new low 16 bits. */
// 0x8004F924
int func_8004F924(void)
{
    u32 a = D_80084890[4];
    u32 b = D_80084890[1];
    u32 sum = a + b;
    int i;

    if (sum < a) {
        sum++;
    }
    D_80084890[0] = sum + D_80084890[5] + 1;
    for (i = 0; i < 5; i++) {
        D_80084890[i + 1] = D_80084890[i];
    }
    return (u16)D_80084890[0];
}

// 0x800500A8
int Asset_ReadHeader(AssetEntry *entry, u32 buffer, int a, int b)
{
    int result = LoadMdtFile((u32)entry, buffer, a, b);

    if (result == 0) {
        while ((u16)Asset_LoadFromCD() != 0) {
            VSync(0);
        }
    }
    return result;
}

/* Merges every run of blocks that have the bit set into the first block of the run (size + 12 per header gained)
 * and moves the allocation cursor D_8006A150 back when it pointed into a merged block. */
// 0x8004F558
void func_8004F558(void)
{
    MemBlk *a = &D_80084880;
    MemBlk *b;

    D_8006A150 = a;
    do {
        if (a->flags & 1) {
            b = a->next;
            while (b->flags & 1) {
                u32 f;

                if (D_8006A150 == b) {
                    D_8006A150 = a;
                }
                a->next = b->next;
                f = b->flags;
                b = a->next;
                a->age = 0;
                a->flags = a->flags + 12 + (f & ~1);
            }
        }
        a = a->next;
    } while (a != D_8006A150);
}
