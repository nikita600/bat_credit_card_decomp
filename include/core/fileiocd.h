/* Functions defined in src/reimpl/core/fileiocd.c. */
#ifndef CORE_FILEIOCD_H
#define CORE_FILEIOCD_H

#include "game.h"

void InitCdLoader(void);
int IsCdAvailable(void);
int SearchAssetOnCd(AssetEntry *entry);
u16 LoadAssetFromCd(void);       /* low 16 bits non-zero = still busy */
int StartAssetRead(u32 key, u32 buffer, int a, int b);
int AssetNoOp(void);
int ReadAssetHeader(AssetEntry *entry, u32 buffer, int a, int b);
int BeginLoadAsset(AssetEntry *entry);
int LoadAsset(AssetEntry *entry);

#endif
