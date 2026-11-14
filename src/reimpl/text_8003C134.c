/* cflags: -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x8003C150-0x8003C23C (segment text_8003C134): reset of the ten texture sets.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Empties every texture set: no data, counters cleared, all entries reset, all texture offsets -1 (= none). */
// 0x8003C150
void func_8003C150(void)
{
    u32 s, j;

    for (s = 0; s < 10; s++) {
        TexSlot *t = &D_8007D498[s];

        t->data = 0;
        t->data2 = 0;
        t->mode = 0;
        t->count = 0;
        t->limit = 0;
        for (j = 0; j < 7; j++) {
            func_8004DB24((Rect *)t->entriesA[j]);
        }
        for (j = 0; j < 10; j++) {
            t->tex[j] = -1;
        }
        for (j = 0; j < 14; j++) {
            func_8004DB24((Rect *)t->entriesB[j]);
        }
    }
}
