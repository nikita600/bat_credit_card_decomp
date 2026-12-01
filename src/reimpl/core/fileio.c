/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x8003BFB4-0x8003C134: hypothetical source file core/fileio.c (anchored by an assert string; extent and name are ours) */

#include "core/fileio.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/slots.h"
#include "core/debug.h"

// 0x8003BFB4
/* Takes a free slot, describes the file `id` (sub-file selector `sub`, 4 bytes) in its request and makes
 * sure a buffer exists: the caller's `buffer`, or a fresh allocation of the sub-file size when 0.
 * Returns the slot, or 0 when there is no free slot or the allocation fails (the slot is given back). */
#ifdef BAT_ORIGINAL_LAYOUT
FileSlot *FileIoHandler(int id, const u8 *sub, void *buffer, FileSlotFn onLoaded, FileSlotFn onFound)
#else
FileSlot *FileIoHandlerSized(int id, const u8 *sub, void *buffer, FileSlotFn onLoaded, FileSlotFn onFound, int requestSize)
#endif
{
    FileSlot *slot;
    FileRequest *req;

#ifdef BAT_ORIGINAL_LAYOUT
    slot = AllocFileSlot((FileCb)ModelLoadTask, -1);   /* the default block holds every request */
#else
    slot = AllocFileSlot((FileCb)ModelLoadTask, requestSize);
#endif
    if (slot == NULL) {
        return slot;
    }

    req = slot->request;
#ifdef BAT_ORIGINAL_LAYOUT
    req->id = id;
#endif
    req->entry = &AssetTable[(s16)id];
    req->sub[0] = sub[0];
    req->sub[1] = sub[1];
    req->sub[2] = sub[2];
    req->sub[3] = sub[3];

    if ((s8)req->sub[0] != 0) {
        int size = GetSubFileSize(req->entry, req->sub);

#ifdef BAT_ORIGINAL_LAYOUT
        req->size = size;
#endif
        if (size <= 0) {
            CORE_FAIL(FileioSourceName, 0x13E);
        }
        if (buffer == NULL) {
            buffer = AllocMemory(size);
            if (buffer == NULL) {
                ReleaseFileSlot(slot);
                return NULL;
            }
        }
    }

    req->onLoaded = onLoaded;
    req->buffer = buffer;
    req->onFound = onFound;
    return slot;
}
