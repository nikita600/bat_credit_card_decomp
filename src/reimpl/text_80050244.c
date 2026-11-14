/* cflags: -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x80050244-0x800502D8 (segment text_80050244): blocking asset load that waits for the CD.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Loads `entry` with Asset_Load_Blocking; on success waits until the CD loader is idle, marks the entry loaded and
 * (debug flag 1) prints its name and id. Returns the loader's error (0 = ok). */
// 0x80050244
int Asset_Load(AssetEntry *entry)
{
    char buf[0x40];
    int result = Asset_Load_Blocking(entry);

    if (result == 0) {
        while (Asset_LoadFromCD() != 0) {
        }
        entry->flags |= 1;
        if (D_80069FAA & 1) {
            sprintf(buf, D_80069FFC, entry->id);
            Debug_Info((u32)D_80024E68, buf, entry->size);
        }
    }
    return result;
}
