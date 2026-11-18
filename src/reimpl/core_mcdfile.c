/* source/core/mcdfile.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Makes sure the entry has a 0x800 byte buffer and reads its header into it. Returns 0 when the entry is
 * ready (or already was), otherwise the error of ReadAssetHeader. Running out of memory is fatal. */
// 0x8004EC00
int OpenMcdEntry(AssetEntry *entry)
{
    int result;

    if (entry->flags & 1) {
        return 0;
    }

    if (entry->buffer == 0) {
        entry->buffer = (u32)AllocMemory(0x800);
        if (entry->buffer == 0) {
            if (AssetDebugFlags & 2) {
                printf(D_80024C1C, entry->id);
                PrintMemoryStats();
            }
            if (entry->buffer == 0) {
                CORE_ASSERT_FAIL(StringLineFormat, AssertFormat4, McdFileSourceName, 0x6A);
            }
        }
    }

    result = ReadAssetHeader(entry, entry->buffer, 0, 1);
    if (result != 0) {
        return result;
    }
    entry->flags |= 1;
    return 0;
}
