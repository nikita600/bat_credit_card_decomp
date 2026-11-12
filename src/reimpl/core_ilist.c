/* source/core/ilist.c: reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-shrink-wrap -fno-reorder-blocks */
#include "game.h"

/* 0x80045FE0
 * Looks for an id for which `test` succeeds, starting at the list's cursor and wrapping from `count`
 * back to 1; at most count-1 ids are tried. On success the id is stored in slots[index] and becomes
 * the new cursor. If every try fails the game halts. */
void Models_AddEntry(IList *list, int index, int arg, ModelsTestFn test)
{
    int tries = list->count - 1;
    u32 id = list->cursor;       /* not kept to 8 bits: it may reach 256 before the wrap check */

    if (tries <= 0) {
        return;
    }

    do {
        u32 ok = test(list, id & 0xFF, arg) & 0xFFFF;

        tries--;
        if (ok) {
            list->slots[(u16)index] = (u8)id;
            list->cursor = (u8)id;
            break;
        }

        id++;
        if (tries <= 0) {
            CORE_FAIL(D_800249D8, 0x49);
        }
        if (list->count < (id & 0xFF)) {
            id = 1;
        }
    } while (tries > 0);
}
