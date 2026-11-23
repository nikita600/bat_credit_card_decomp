/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x8004E930-0x8004EB68: hypothetical source file core/ifffile.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/ifffile.h"
#include "core/asset.h"
#include "core/debug.h"

// 0x8004E930
/* Walks the chunks of an IFF "FORM" in memory. For every chunk whose 4-character id matches an entry of
 * `table` (null-terminated list, '?' in a name matches any character) the entry's handler is called with
 * the chunk data, id, size and `arg`; a non-zero (16 bit) result stops the walk and the function returns 0.
 * Returns 1 when all chunks were visited. Chunk data is padded to an even size. */
int ParseIffFile(const u8 *data, const IffChunkDef *table, uptr arg)
{
    char id[8];
    char buf[8];
    int remaining;
    u32 size;

    if (strncmp((const char *)data, FormId, 4) != 0) {
        CORE_ASSERT_MSG_FAIL(AssertFormatMsg, AssertFormat3, NotIffFormMsg, IffFileSourceName, 0x83);
    }

    data += 4;
    remaining = ReadBigEndianU32(data) - 4;
    data += 8;
    if (remaining <= 0) {
        return 1;
    }

    do {
        const IffChunkDef *def;
        int index = 0;
        int found = -1;

        CopyFourBytes(data, id);
        data += 4;

        def = table;
        if (P32_GET(def->name) != NULL) {
            for (;;) {
                int i;

                strcpy(buf, id);
                for (i = 0; i < 4; i++) {
                    if (P32_GET(def->name)[i] == '?') {
                        buf[i] = '?';
                    }
                }
                if (strcmp(P32_GET(def->name), buf) == 0) {
                    found = index;
                    break;
                }
                def++;
                if (P32_GET(def->name) == NULL) {
                    break;
                }
                index++;
            }
        }

        size = ReadBigEndianU32(data);
        data += 4;
        remaining = remaining - 8 - (int)(size & 1) - (int)size;

        if (found != -1) {
            if ((s16)P32_GET(table[found].handler)(data, id, size, arg) != 0) {
                return 0;
            }
        }
        data += size + (size & 1);
    } while (remaining > 0);

    return 1;
}
