/* cflags: -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x80050244-0x800502D8 (segment text_80050244): blocking asset load that waits for the CD.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Loads `entry` with BeginLoadAsset; on success waits until the CD loader is idle, marks the entry loaded and
 * (debug flag 1) prints its name and id. Returns the loader's error (0 = ok). */
// 0x80050244
int LoadAsset(AssetEntry *entry)
{
    char buf[0x40];
    int result = BeginLoadAsset(entry);

    if (result == 0) {
        while (LoadAssetFromCd() != 0) {
        }
        entry->flags |= 1;
        if (AssetDebugFlags & 1) {
            sprintf(buf, LoadMessageFormat, entry->id);
            DebugPrintf((u32)D_80024E68, buf, entry->size);
        }
    }
    return result;
}
