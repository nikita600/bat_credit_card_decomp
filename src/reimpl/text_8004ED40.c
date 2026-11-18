/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables */
/* Small functions of the memory/asset block 0x8004ED40-0x80050100: sub file loading, frame timer callback, heap
 * header setup and statistics.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern char D_80024D0C[], D_80024D24[], D_80024D3C[], D_80024D58[];
extern u32 D_80069FC0;
extern s32 D_80069FD0, D_80069FD4;
extern u16 D_8006A154;
extern MemBlk *HeapCursor;
extern u32 HeapParams[];         /* 6 words, see SetHeapParams */

/* Size in bytes of the sub file `sub` (sectors << 11), 0 if the entry does not exist. */
// 0x8004EE5C
int GetSubFileSize(u32 key, const u8 *sub)
{
    s16 *entry = FindSubFileEntry(key, sub);

    return entry != 0 ? entry[0] << 11 : 0;
}

/* Loads a sub file (from byte `skip` on; 0 = from the start) with StartAssetRead. Returns 4 when it is not found. */
// 0x8004F05C
int LoadSubFilePart(u32 key, u32 buffer, const u8 *sub, int skip)
{
    s16 *entry = FindSubFileEntry(key, sub);

    if (entry == 0) {
        return 4;
    }
    if (skip == 0) {
        skip = entry[0];
    }
    D_80069FC0 = entry[0] - skip;
    return StartAssetRead(key, buffer, entry[1], skip);
}

// 0x8004F0D4
void AdvanceLoadTimer(u32 unused, u32 amount)
{
    if (amount == 0) {
        amount = D_80069FC0;
    }
    D_80069FC0 -= amount;
    AssetNoOp();
}

/* Draw sync callback: remembers the root counter value and its maximum. */
// 0x8004F10C
void DrawSyncFrameCallback(void)
{
    D_80069FD0 = GetRCnt(0xF2000001);
    if (D_80069FD4 < D_80069FD0) {
        D_80069FD4 = D_80069FD0;
    }
}

/* Starts the root counter used for frame timing and installs DrawSyncFrameCallback. */
// 0x8004F148
void StartFrameTimer(void)
{
    SetRCnt(0xF2000001, 0x2000, 0x2000);
    StartRCnt(0xF2000001);
    DrawSyncCallback(DrawSyncFrameCallback);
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

/* One step of a lagged add-with-carry checksum over HeapParams[0..5]; returns the new low 16 bits. */
// 0x8004F924
int GetRandomNumber(void)
{
    u32 a = HeapParams[4];
    u32 b = HeapParams[1];
    u32 sum = a + b;
    int i;

    if (sum < a) {
        sum++;
    }
    HeapParams[0] = sum + HeapParams[5] + 1;
    for (i = 0; i < 5; i++) {
        HeapParams[i + 1] = HeapParams[i];
    }
    return (u16)HeapParams[0];
}

// 0x800500A8
int ReadAssetHeader(AssetEntry *entry, u32 buffer, int a, int b)
{
    int result = StartAssetRead((u32)entry, buffer, a, b);

    if (result == 0) {
        while ((u16)LoadAssetFromCd() != 0) {
            VSync(0);
        }
    }
    return result;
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

extern char D_80024C64[], D_80024C7C[];

/* Looks up the sub file named `sub` (4 bytes) in the 0x100 slot hash table at the start of the entry's buffer
 * (8 byte slots, name in bytes 4..7, two halfwords in front). Probes at most 0x21 slots from the slot that
 * HashSubFileName gives, wrapping at 0x100. Returns the slot or 0. */
// 0x8004ED40
s16 *FindSubFileEntry(u32 key, const u8 *sub)
{
    AssetEntry *entry = (AssetEntry *)key;
    int idx;
    u32 probes;
    u8 *slot;

    if (!(entry->flags & 1) && OpenMcdEntry(entry) != 0) {
        return 0;
    }

    idx = HashSubFileName(sub);
    slot = (u8 *)entry->buffer + ((s16)idx << 3);
    for (probes = 0; probes < 0x21; probes++) {
        if (slot[4] == sub[0] && slot[5] == sub[1] && slot[6] == sub[2] && slot[7] == sub[3]) {
            return (s16 *)slot;
        }
        idx++;
        slot += 8;
        if ((s16)idx >= 0x100) {
            idx = 0;
            slot = (u8 *)entry->buffer;
        }
    }
    return 0;
}

/* Prints the lookup when the debug flags ask for it (flag 1 = DebugPrintf, flag 2 = also printf). */
#define SUBFILE_TRACE(fmt) \
    do { \
        char buf[0x40]; \
        if (AssetDebugFlags & 1) { \
            sprintf(buf, (fmt), key->id, sub[0], sub[1], sub[2], sub[3]); \
            DebugPrintf((u32)buf); \
            if (AssetDebugFlags & 2) { \
                printf(StringLineFormat, buf); \
            } \
        } \
    } while (0)

/* Reads the header of the sub file `sub` into `buffer` (ReadAssetHeader). Returns 4 when it is not found. */
// 0x8004EE94
int LoadSubFile(AssetEntry *key, void *buffer, const u8 *sub)
{
    s16 *entry;

    SUBFILE_TRACE(D_80024C64);
    entry = FindSubFileEntry((u32)key, sub);
    if (entry == 0) {
        return 4;
    }
    return ReadAssetHeader(key, (u32)buffer, entry[1], entry[0]);
}

/* Loads the whole sub file `sub` into `buffer` (StartAssetRead). Returns 4 when it is not found. */
// 0x8004EF78
int LoadWholeSubFile(AssetEntry *key, u8 *buffer, const u8 *sub)
{
    s16 *entry;

    SUBFILE_TRACE(D_80024C7C);
    entry = FindSubFileEntry((u32)key, sub);
    if (entry == 0) {
        return 4;
    }
    return StartAssetRead((u32)key, (u32)buffer, entry[1], entry[0]);
}

extern char D_80024D74[], D_8006A000[];

/* Data decompressor (LZSS variant). Control bytes come in groups of 8 flags (LSB first, refilled with the next
 * source byte): flag 0 = copy one literal, flag 1 = back reference. A reference starts with byte b: b >= 0x60 ->
 * length 2, distance 0x100 - b; otherwise length b >> 4 (+3, or 8 + next byte when it is 5), distance
 * ((b & 15) << 8) | next byte; distance 0 ends the stream. */
// 0x8004FA94
void DecompressData(const u8 *src, u8 *dst)
{
    u32 flags = 0;
    u32 b, len, dist;
    const u8 *from;

    for (;;) {
        flags >>= 1;
        for (;;) {
            if (!(flags & 0xFF00)) {
                flags = *src++ | 0xFF00;
            }
            if (!(flags & 1)) {
                *dst++ = *src++;
                break;
            }
            b = *src++;
            if (b >= 0x60) {
                dist = 0x100 - b;
                len = 2;
            } else {
                len = b >> 4;
                dist = ((b & 0xF) << 8) | *src;
                src++;
                if (dist == 0) {
                    return;
                }
                if (len == 5) {
                    len = *src++ + 8;
                } else {
                    len += 3;
                }
            }
            if (len == 0) {
                break;
            }
            from = dst - dist;
            do {
                *dst++ = *from++;
            } while (--len != 0);
            flags >>= 1;
        }
    }
}

/* Same walk as DecompressData without writing: returns the size of the unpacked data. */
// 0x8004FB64
u32 GetDecompressedSize(const u8 *src)
{
    u32 flags = 0;
    u32 size = 0;
    u32 b, len, dist;

    for (;;) {
        flags >>= 1;
        for (;;) {
            if (!(flags & 0xFF00)) {
                flags = *src++ | 0xFF00;
            }
            if (!(flags & 1)) {
                src++;
                size++;
                break;
            }
            b = *src++;
            if (b >= 0x60) {
                len = 2;
            } else {
                len = b >> 4;
                dist = ((b & 0xF) << 8) | *src;
                src++;
                if (dist == 0) {
                    return size;
                }
                if (len == 5) {
                    len = *src++ + 8;
                } else {
                    len += 3;
                }
            }
            if (len == 0) {
                break;
            }
            do {
                size++;
            } while (--len != 0);
            flags >>= 1;
        }
    }
}

/* Unpacks `src` to `dst`; a leading "LZNP" header (8 bytes: magic and big endian size) is skipped. */
// 0x8004F99C
void UnpackData(void *src, void *dst)
{
    const u8 *p = src;

    if (p[0] == 'L' && p[1] == 'Z' && p[2] == 'N' && p[3] == 'P') {
        p += 8;
    }
    DecompressData(p, dst);
}

/* Size of the unpacked data: the big endian word of an "LZNP" header, otherwise counted by GetDecompressedSize. */
// 0x8004FA00
int GetUnpackedSize(void *a)
{
    const u8 *p = a;

    if (p[0] == 'L' && p[1] == 'Z' && p[2] == 'N' && p[3] == 'P') {
        return (p[4] << 24) + (p[5] << 16) + (p[6] << 8) + p[7];
    }
    return GetDecompressedSize(p);
}

/* Looks up the entry's file on the disc (up to 3 tries) and stores its position and size. Returns 1 when the
 * position is known. */
// 0x8004FC50
int SearchAssetOnCd(AssetEntry *entry)
{
    u8 name[0x40];
    u8 file[0x20];             /* CdlFILE: position (4), size (4), name */
    int found = 0;
    int tries;

    if (entry->flags & 2) {
        return 1;
    }
    sprintf((char *)name, LoadMessageFormat, entry->id);
    for (tries = 0; tries < 3; tries++) {
        if (CdSearchFile(file, (char *)name) != 0) {
            entry->pos[0] = file[0];
            entry->pos[1] = file[1];
            entry->pos[2] = file[2];
            entry->pos[3] = file[3];
            found = 1;
            entry->flags |= 2;
            entry->size = *(u32 *)(file + 4);
            break;
        }
    }
    if (AssetDebugFlags & 1) {
        DebugPrintf((u32)(found ? D_8006A000 : D_80024D74), (u32)name);
    }
    return found;
}

extern char D_80024C94[], D_80024CB8[], D_80024CD4[], D_80024CE4[], D_80024CF8[], D_80069FE8[];
extern u32 D_80069FEC, D_80069FD8, D_80069FDC, D_80069FE0;
extern u16 D_80069FE4;
extern AssetEntry *D_80069FF0;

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

/* Starts reading `sectors` sectors of the entry's file from sector `start` into `dest`. Returns 3 when the CD loader
 * is busy, 1 when the file is not on the disc, 0 when the transfer was started. */
// 0x8004FFD8
int StartAssetRead(u32 key, u32 dest, int start, int sectors)
{
    AssetEntry *entry = (AssetEntry *)key;

    if (CdLoadState != 4) {
        return 3;
    }
    if ((u16)SearchAssetOnCd(entry) == 0) {
        return 1;
    }
    D_80069FEC = start;
    D_80069FF0 = entry;
    CdIntToPos(CdPosToInt(entry->pos) + start, CdLoadPos);
    CdLoadSectors = sectors;
    CdLoadDest = dest;
    CdLoadState = 0;
    D_80069FEC = D_80069FEC + sectors;
    LoadAssetFromCd();
    return 0;
}

extern char D_80024D84[], D_80024DA4[], D_80024DC4[], D_80024DE8[], D_80024DF4[], D_80024E1C[];
extern u8 CdRetryCounter;            /* retry counter of the CD loader (gp) */
extern u8 CdSyncResult[];          /* result byte of CdSync / CdReadSync */
extern u16 D_80069FAC;

#define CD_RETRY_LIMIT 8

/* CD loader state machine, one step per call: 0 = start seeking to CdLoadPos, 1 = wait for the seek, 2 = start
 * reading, 3 = wait for the read, 4 = idle/finished. Returns 1 while the loader is busy and 0 once the transfer is
 * done (or the loader was idle). Failing steps are retried; too many retries restart the CD library. Does nothing
 * (returns 1) while the checksum byte of GetRandomNumber does not exceed D_80069FAC. */
// 0x8004FD58
u16 LoadAssetFromCd(void)
{
    int busy = 1;
    int status;

    if (!(D_80069FAC < (GetRandomNumber() & 0xFF))) {
        return 1;
    }
    switch (CdLoadState) {
    case 0:
        if (CdControl(0x15, CdLoadPos, 0) != 0) {
            CdLoadState = 1;
            CdRetryCounter = 0;
        } else {
            CdRetryCounter = CdRetryCounter + 1;
            printf(D_80024D84, CdRetryCounter);
        }
        break;
    case 1:
        CdSync(1, CdSyncResult);
        status = CdSyncResult[0];
        if (status == 5) {
            CdLoadState = 0;
            CdRetryCounter = CdRetryCounter + 1;
            printf(D_80024DA4, CdRetryCounter);
        } else if (status == 2) {
            if (CdRead(CdLoadSectors, CdLoadDest, 0x80) > 0) {
                CdLoadState = 3;
            } else {
                CdLoadState = status;
            }
        }
        break;
    case 2:
        if (CdRead(CdLoadSectors, CdLoadDest, 0x80) > 0) {
            CdRetryCounter = 0;
            CdLoadState = 3;
        } else {
            CdRetryCounter = CdRetryCounter + 1;
            if (CdRetryCounter >= 6) {
                CdLoadState = 0;
                printf(D_80024DC4, CdRetryCounter);
            }
        }
        break;
    case 3:
        status = CdReadSync(1, CdSyncResult);
        if (status == 0) {
            CdSync(1, CdSyncResult);
            if (CdSyncResult[0] == 5) {
                status = -1;
            } else if (CdSyncResult[0] == 2) {
                CdLoadState = 4;
                CdRetryCounter = 0;
                busy = 0;
                if (AssetDebugFlags & 1) {
                    DebugPrintf((u32)D_80024DE8);
                }
            }
        }
        if (status == -1) {
            CdLoadState = 0;
            CdRetryCounter = CdRetryCounter + 1;
            printf(D_80024DF4, CdRetryCounter);
        }
        break;
    case 4:
        busy = 0;
        break;
    default:
        break;
    }
    if (CdLoadState != 4 && CdRetryCounter >= CD_RETRY_LIMIT) {
        CdFlush();
        CdLoadState = 0;
        CdRetryCounter = 0;
        printf(D_80024E1C, 0);
    }
    return busy;
}
