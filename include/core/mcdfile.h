/* Functions defined in src/reimpl/core/mcdfile.c. */
#ifndef CORE_MCDFILE_H
#define CORE_MCDFILE_H

#include "game.h"

GVAR(u32, SubFileRemaining);
GVAR(s32, SubFileReadTime);
GVAR(s32, SubFileReadTimeMax);
GVAR(char, SubFileLoadTraceFormat, []);
GVAR(char, SubFileAddTraceFormat, []);

int HashSubFileName(const u8 *name);
int OpenMcdEntry(AssetEntry *entry);
s16 *FindSubFileEntry(AssetEntry *entry, const u8 *sub);
int GetSubFileSize(AssetEntry *key, const u8 *sub);
int LoadSubFile(AssetEntry *entry, void *buffer, const u8 *sub);
int LoadWholeSubFile(AssetEntry *entry, u8 *buffer, const u8 *sub);

#endif
