/* Functions defined in src/reimpl/core/fileio.c. */
#ifndef CORE_FILEIO_H
#define CORE_FILEIO_H

#include "game.h"

typedef struct FileRequest {
    AssetEntry *entry;
    u8 sub[4];
    void *buffer;
    FileSlotFn onFound;
    FileSlotFn onLoaded;
} FileRequest;

FileSlot *FileIoHandler(int id, const u8 *sub, void *buffer, FileSlotFn onLoaded, FileSlotFn onFound, int requestSize);

#endif
