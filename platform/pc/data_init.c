/* PC backend: fills the game variables with their starting values taken from the user's own game files.
 * No libc here on purpose (the test builds it for a bare 32-bit host); the file reading is in data_init_file.c. */
#include "data_init.h"

int DataInit_Apply(const u8 *image, u32 length, const DataInit *table, int count, int *skipped)
{
    int i, done = 0, bad = 0;
    u32 k;

    for (i = 0; i < count; i++) {
        u8 *dst = (u8 *)table[i].var;

        if (table[i].offset > length || table[i].size > length - table[i].offset) {
            bad++;
            continue;
        }
        for (k = 0; k < table[i].size; k++) {
            dst[k] = image[table[i].offset + k];
        }
        done++;
    }
    if (skipped != NULL) {
        *skipped = bad;
    }
    return done;
}
