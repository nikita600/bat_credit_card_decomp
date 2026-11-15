/* source/core/fileio.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Takes a free slot, describes the file `id` (sub-file selector `sub`, 4 bytes) in its request and makes
 * sure a buffer exists: the caller's `buffer`, or a fresh allocation of the sub-file size when 0.
 * Returns the slot, or 0 when there is no free slot or the allocation fails (the slot is given back). */
// 0x8003BFB4
FileSlot *FileIoHandler(int id, const u8 *sub, u32 buffer, u32 arg14, u32 arg1c)
{
    FileSlot *slot;
    FileRequest *req;

    slot = func_80050364((FileCb)func_8003BEC4, -1);
    if (slot == NULL) {
        return slot;
    }

    req = slot->request;
    req->id = id;
    req->entry = &D_80061CB0[(s16)id];
    req->sub[0] = sub[0];
    req->sub[1] = sub[1];
    req->sub[2] = sub[2];
    req->sub[3] = sub[3];

    if ((s8)req->sub[0] != 0) {
        req->size = Mcd_GetSubFileSize((u32)req->entry, req->sub);
        if (req->size <= 0) {
            CORE_FAIL(D_800242C8, 0x13E);
        }
        if (buffer == 0) {
            buffer = (u32)Memory_Alloc(req->size);
            if (buffer == 0) {
                func_80050494(slot);
                return NULL;
            }
        }
    }

    req->arg14 = arg14;
    req->buffer = buffer;
    req->arg1c = arg1c;
    return slot;
}
