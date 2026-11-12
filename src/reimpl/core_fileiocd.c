/* source/core/fileiocd.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Starts loading an asset from the CD. Returns 0 when the load was started or the asset is already loaded,
 * 1 when the asset cannot be found. The buffer is allocated (rounded up to whole 2048 byte sectors) if the
 * entry has none; running out of memory is fatal. */
// 0x800500FC
int Asset_Load_Blocking(AssetEntry *entry)
{
    u32 sectors;

    if (entry->flags & 1) {
        return 0;
    }
    if ((u16)Asset_Search(entry) == 0) {
        return 1;
    }

    if (entry->buffer == 0) {
        entry->buffer = (u32)Memory_Alloc(((entry->size + 0x7FF) >> 11) << 11);
        if (entry->buffer == 0) {
            CORE_ASSERT_FAIL(D_8006A008, D_80024E58, D_80024E40, 0x19D);
        }
    }

    CdLoad_Pos[0] = entry->pos[0];
    CdLoad_Pos[1] = entry->pos[1];
    CdLoad_Pos[2] = entry->pos[2];
    CdLoad_Pos[3] = entry->pos[3];
    CdLoad_State = 0;
    sectors = (entry->size + 0x7FF) >> 11;
    CdLoad_Sectors = sectors;
    CdLoad_Dest = entry->buffer;
    Asset_LoadFromCD();
    return 0;
}
