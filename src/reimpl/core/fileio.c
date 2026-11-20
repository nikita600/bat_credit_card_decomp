/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x8003BFB4-0x8003C134: hypothetical source file core/fileio.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/models.h"
#include "core/slots.h"
#include "core/debug.h"

/* Takes a free slot, describes the file `id` (sub-file selector `sub`, 4 bytes) in its request and makes
 * sure a buffer exists: the caller's `buffer`, or a fresh allocation of the sub-file size when 0.
 * Returns the slot, or 0 when there is no free slot or the allocation fails (the slot is given back). */
// 0x8003BFB4
FileSlot *FileIoHandler(int id, const u8 *sub, u32 buffer, u32 arg14, u32 arg1c)
{
    FileSlot *slot;
    FileRequest *req;

    slot = AllocFileSlot((FileCb)ModelLoadTask, -1);
    if (slot == NULL) {
        return slot;
    }

    req = P32_GET(slot->request);
    req->id = id;
    P32_SET(req->entry, &AssetTable[(s16)id]);
    req->sub[0] = sub[0];
    req->sub[1] = sub[1];
    req->sub[2] = sub[2];
    req->sub[3] = sub[3];

    if ((s8)req->sub[0] != 0) {
        req->size = GetSubFileSize((u32)(uptr)P32_GET(req->entry), req->sub);
        if (req->size <= 0) {
            CORE_FAIL(FileioSourceName, 0x13E);
        }
        if (buffer == 0) {
            buffer = (u32)(uptr)AllocMemory(req->size);
            if (buffer == 0) {
                ReleaseFileSlot(slot);
                return NULL;
            }
        }
    }

    req->arg14 = arg14;
    (req->buffer = buffer);
    req->arg1c = arg1c;
    return slot;
}
