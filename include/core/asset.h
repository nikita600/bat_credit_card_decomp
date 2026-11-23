/* Functions defined in src/reimpl/core/asset.c. */
#ifndef CORE_ASSET_H
#define CORE_ASSET_H

#include "game.h"

enum {
    ASSET_CLUES = 2,
    ASSET_LEVEL_DATA = 9,
    ASSET_OVERLAY5 = 81,
    ASSET_OVERLAY4 = 83,
    ASSET_OVERLAY6 = 84,
    ASSET_LEVEL_XA = 119,
    ASSET_LEVEL_XA_END = 122,
};

GVAR(u16, AssetTraceFlags2);
GVAR(char, AssetSizeFormat, []);

u16 SetAssetTraceFlag(int a);
void UnloadAsset(AssetEntry *entry);
void *LoadEntryToBuffer(AssetEntry *entry, void *buffer);
int ReadLittleEndianU32(void *data);
u32 ReadBigEndianU32(const u8 *p);                   /* reads a big-endian 32-bit value */
void CopyFourBytes(const u8 *src, char *dst);     /* copies 4 bytes and appends a NUL */
int ParseDecimal(const char *s);

#endif
