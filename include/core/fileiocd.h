/* Functions defined in src/reimpl/core/fileiocd.c. */
#ifndef CORE_FILEIOCD_H
#define CORE_FILEIOCD_H

#include "game.h"

GVAR(char, SearchFailFormat, []);
GVAR(char, SearchOkFormat, []);
GVAR(u32, CdLoadSector);
GVAR(char, CdSeekStartRetryFormat, []);
GVAR(char, CdSeekErrorFormat, []);
GVAR(char, CdLoadStartRetryFormat, []);
GVAR(char, CdLoadedOkText, []);
GVAR(char, CdReadErrorFormat, []);
GVAR(char, CdSeriousErrorText, []);
GVAR(u8, CdRetryCounter);            /* retry counter of the CD loader (gp) */
GVAR(u8, CdSyncResult, []);          /* result byte of CdSync / CdReadSync */

void InitCdLoader(void);
int IsCdAvailable(void);
int SearchAssetOnCd(AssetEntry *entry);
u16 LoadAssetFromCd(void);       /* low 16 bits non-zero = still busy */
int StartAssetRead(AssetEntry *entry, void *buffer, int a, int b);
int AssetNoOp(void);
int ReadAssetHeader(AssetEntry *entry, void *buffer, int a, int b);
int BeginLoadAsset(AssetEntry *entry);
int LoadAsset(AssetEntry *entry);

#endif
