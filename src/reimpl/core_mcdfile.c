/* source/core/mcdfile.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Makes sure the entry has a 0x800 byte buffer and reads its header into it. Returns 0 when the entry is
 * ready (or already was), otherwise the error of Asset_ReadHeader. Running out of memory is fatal. */
// 0x8004EC00
int Mcd_SetupEntry(AssetEntry *entry)
{
    int result;

    if (entry->flags & 1) {
        return 0;
    }

    if (entry->buffer == 0) {
        entry->buffer = (u32)Memory_Alloc(0x800);
        if (entry->buffer == 0) {
            if (D_80069FAA & 2) {
                printf(D_80024C1C, entry->id);
                Debug_PrintMemoryStats();
            }
            if (entry->buffer == 0) {
                CORE_ASSERT_FAIL(D_80069FC4, D_80024C54, D_80024C3C, 0x6A);
            }
        }
    }

    result = Asset_ReadHeader(entry, entry->buffer, 0, 1);
    if (result != 0) {
        return result;
    }
    entry->flags |= 1;
    return 0;
}
