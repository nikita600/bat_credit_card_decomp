/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004E7B4-0x8004E930: hypothetical source file core/asset.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "core/asset.h"
#include "core/debug.h"
#include "core/memory.h"

// 0x8004E7B4
u16 SetAssetTraceFlag(int a)
{
    u16 old = AssetDebugFlags;

    AssetDebugFlags = a;
    return old;
}

// 0x8004E7C4
u16 SetAssetTraceFlag2(int a)
{
    u16 old = AssetTraceFlags2;

    AssetTraceFlags2 = a;
    return old;
}

// 0x8004E7D4
/* Frees an asset entry that is marked loaded: prints a message (debug flag 1), releases its buffer and clears the
 * flag. */
void UnloadAsset(AssetEntry *entry)
{
    if (!(entry->flags & 1)) {
        return;
    }
    if (AssetDebugFlags & 1) {
        DebugPrintf((u32)(uptr)AssetSizeFormat, entry->id, entry->size);
    }
    if (entry->buffer) {
        FreeMemory((void *)(uptr)(u32)entry->buffer);
        (entry->buffer = 0);
    }
    entry->flags &= ~1;
}

// 0x8004E864
/* Little-endian 32-bit value (bytes are read one by one, no alignment needed). */
int ReadLittleEndianU32(void *data)
{
    const u8 *p = (const u8 *)data;

    return p[0] + (p[1] << 8) + (p[2] << 16) + (p[3] << 24);
}

// 0x8004E890
/* Big-endian 32-bit value. */
u32 ReadBigEndianU32(const u8 *p)
{
    return (p[0] << 24) + (p[1] << 16) + (p[2] << 8) + p[3];
}

// 0x8004E8BC
void CopyFourBytes(const u8 *src, char *dst)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[4] = 0;
    dst[3] = src[3];
}

// 0x8004E8F0
/* Decimal digits to int (no sign, no checking). */
int ParseDecimal(const char *s)
{
    int v = 0;

    while (*s) {
        v = v * 10 + (u8)*s - '0';
        s++;
    }
    return v;
}
