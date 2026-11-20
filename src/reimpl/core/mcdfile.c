/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004EB68-0x8004F190: hypothetical source file core/mcdfile.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/mcdfile.h"
#include "core/debug.h"
#include "core/fileiocd.h"
#include "core/memory.h"

GVAR(u32, SubFileRemaining);

GVAR(s32, SubFileReadTime); GVAR(s32, SubFileReadTimeMax);

GVAR(char, SubFileLoadTraceFormat, []); GVAR(char, SubFileAddTraceFormat, []);

/* Prints the lookup when the debug flags ask for it (flag 1 = DebugPrintf, flag 2 = also printf). */
#define SUBFILE_TRACE(fmt) \
    do { \
        char buf[0x40]; \
        if (AssetDebugFlags & 1) { \
            sprintf(buf, (fmt), key->id, sub[0], sub[1], sub[2], sub[3]); \
            DebugPrintf((u32)(uptr)buf); \
            if (AssetDebugFlags & 2) { \
                printf(StringLineFormat, buf); \
            } \
        } \
    } while (0)

/* Turns the first four characters of `name` into a byte: every character selects a 16 bit value from a table
 * (index = (c - '0') & 0x1F); the first and the third value are scaled by 16, the four are added. */
// 0x8004EB68
int HashSubFileName(const u8 *name)
{
    u32 a = CardNameCharTable[(name[0] - '0') & 0x1F];
    u32 b = CardNameCharTable[(name[1] - '0') & 0x1F];
    u32 c = CardNameCharTable[(name[2] - '0') & 0x1F];
    u32 d = CardNameCharTable[(name[3] - '0') & 0x1F];

    return (u8)(d + (c << 4) + b + (a << 4));
}

/* Makes sure the entry has a 0x800 byte buffer and reads its header into it. Returns 0 when the entry is
 * ready (or already was), otherwise the error of ReadAssetHeader. Running out of memory is fatal. */
// 0x8004EC00
int OpenMcdEntry(AssetEntry *entry)
{
    int result;

    if (entry->flags & 1) {
        return 0;
    }

    if (entry->buffer == 0) {
        (entry->buffer = (u32)(uptr)AllocMemory(0x800));
        if (entry->buffer == 0) {
            if (AssetDebugFlags & 2) {
                printf(McdBufferAllocFailFormat, entry->id);
                PrintMemoryStats();
            }
            if (entry->buffer == 0) {
                CORE_ASSERT_FAIL(StringLineFormat, AssertFormat4, McdFileSourceName, 0x6A);
            }
        }
    }

    result = ReadAssetHeader(entry, entry->buffer, 0, 1);
    if (result != 0) {
        return result;
    }
    entry->flags |= 1;
    return 0;
}

/* Looks up the sub file named `sub` (4 bytes) in the 0x100 slot hash table at the start of the entry's buffer
 * (8 byte slots, name in bytes 4..7, two halfwords in front). Probes at most 0x21 slots from the slot that
 * HashSubFileName gives, wrapping at 0x100. Returns the slot or 0. */
// 0x8004ED40
s16 *FindSubFileEntry(u32 key, const u8 *sub)
{
    AssetEntry *entry = (AssetEntry *)(uptr)(u32)key;
    int idx;
    u32 probes;
    u8 *slot;

    if (!(entry->flags & 1) && OpenMcdEntry(entry) != 0) {
        return 0;
    }

    idx = HashSubFileName(sub);
    slot = (u8 *)(uptr)(u32)entry->buffer + ((s16)idx << 3);
    for (probes = 0; probes < 0x21; probes++) {
        if (slot[4] == sub[0] && slot[5] == sub[1] && slot[6] == sub[2] && slot[7] == sub[3]) {
            return (s16 *)slot;
        }
        idx++;
        slot += 8;
        if ((s16)idx >= 0x100) {
            idx = 0;
            slot = (u8 *)(uptr)(u32)entry->buffer;
        }
    }
    return 0;
}

/* Size in bytes of the sub file `sub` (sectors << 11), 0 if the entry does not exist. */
// 0x8004EE5C
int GetSubFileSize(u32 key, const u8 *sub)
{
    s16 *entry = FindSubFileEntry(key, sub);

    return entry != 0 ? entry[0] << 11 : 0;
}

/* Reads the header of the sub file `sub` into `buffer` (ReadAssetHeader). Returns 4 when it is not found. */
// 0x8004EE94
int LoadSubFile(AssetEntry *key, void *buffer, const u8 *sub)
{
    s16 *entry;

    SUBFILE_TRACE(SubFileLoadTraceFormat);
    entry = FindSubFileEntry((u32)(uptr)key, sub);
    if (entry == 0) {
        return 4;
    }
    return ReadAssetHeader(key, (u32)(uptr)buffer, entry[1], entry[0]);
}

/* Loads the whole sub file `sub` into `buffer` (StartAssetRead). Returns 4 when it is not found. */
// 0x8004EF78
int LoadWholeSubFile(AssetEntry *key, u8 *buffer, const u8 *sub)
{
    s16 *entry;

    SUBFILE_TRACE(SubFileAddTraceFormat);
    entry = FindSubFileEntry((u32)(uptr)key, sub);
    if (entry == 0) {
        return 4;
    }
    return StartAssetRead((u32)(uptr)key, (u32)(uptr)buffer, entry[1], entry[0]);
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
    SubFileRemaining = entry[0] - skip;
    return StartAssetRead(key, buffer, entry[1], skip);
}

// 0x8004F0D4
void AdvanceLoadTimer(u32 unused, u32 amount)
{
    if (amount == 0) {
        amount = SubFileRemaining;
    }
    SubFileRemaining -= amount;
    AssetNoOp();
}

/* Draw sync callback: remembers the root counter value and its maximum. */
// 0x8004F10C
void DrawSyncFrameCallback(void)
{
    SubFileReadTime = GetRCnt(0xF2000001);
    if (SubFileReadTimeMax < SubFileReadTime) {
        SubFileReadTimeMax = SubFileReadTime;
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
