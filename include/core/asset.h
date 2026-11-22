/* Functions defined in src/reimpl/core/asset.c. */
#ifndef CORE_ASSET_H
#define CORE_ASSET_H

#include "game.h"

GVAR(u16, AssetTraceFlags2);
GVAR(char, AssetSizeFormat, []);

u16 SetAssetTraceFlag(int a);
void UnloadAsset(AssetEntry *entry);
int ReadLittleEndianU32(void *data);
u32 ReadBigEndianU32(const u8 *p);                   /* reads a big-endian 32-bit value */
void CopyFourBytes(const u8 *src, char *dst);     /* copies 4 bytes and appends a NUL */
int ParseDecimal(const char *s);

#endif
