/* source/core/fileiocd.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Starts loading an asset from the CD. Returns 0 when the load was started or the asset is already loaded,
 * 1 when the asset cannot be found. The buffer is allocated (rounded up to whole 2048 byte sectors) if the
 * entry has none; running out of memory is fatal. */
// 0x800500FC
int BeginLoadAsset(AssetEntry *entry)
{
    u32 sectors;

    if (entry->flags & 1) {
        return 0;
    }
    if ((u16)SearchAssetOnCd(entry) == 0) {
        return 1;
    }

    if (entry->buffer == 0) {
        entry->buffer = (u32)AllocMemory(((entry->size + 0x7FF) >> 11) << 11);
        if (entry->buffer == 0) {
            CORE_ASSERT_FAIL(AssertFormatNl2, AssertFormat5, FileioCdSourceName, 0x19D);
        }
    }

    CdLoadPos[0] = entry->pos[0];
    CdLoadPos[1] = entry->pos[1];
    CdLoadPos[2] = entry->pos[2];
    CdLoadPos[3] = entry->pos[3];
    CdLoadState = 0;
    sectors = (entry->size + 0x7FF) >> 11;
    CdLoadSectors = sectors;
    CdLoadDest = entry->buffer;
    LoadAssetFromCd();
    return 0;
}
