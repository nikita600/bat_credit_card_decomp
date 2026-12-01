/* Functions defined in src/reimpl/core/fileio.c. */
#ifndef CORE_FILEIO_H
#define CORE_FILEIO_H

#include "game.h"

typedef struct FileRequest {
#ifdef BAT_ORIGINAL_LAYOUT
    u16 id;
    u16 unk2;
    AssetEntry *entry;
    u8 sub[4];
    u8 unkC[4];
    s32 size;
    FileSlotFn onLoaded;
    void *buffer;
    FileSlotFn onFound;
#else
    AssetEntry *entry;
    u8 sub[4];
    void *buffer;
    FileSlotFn onFound;
    FileSlotFn onLoaded;
#endif
} FileRequest;
ORIG_OFFSET(FileRequest, onLoaded, 0x14);
ORIG_SIZE(FileRequest, 0x20);

FileSlot *FileIoHandler(int id, const u8 *sub, void *buffer, FileSlotFn onLoaded, FileSlotFn onFound, int requestSize);

#endif
