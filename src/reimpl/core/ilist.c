/* cflags: -fno-shrink-wrap -fno-reorder-blocks -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x80045FE0-0x800461E4: hypothetical source file core/ilist.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/ilist.h"
#include "core/debug.h"

// 0x80045FE0
/* Looks for an id for which `test` succeeds, starting at the list's cursor and wrapping from `count`
 * back to 1; at most count-1 ids are tried. On success the id is stored in slots[index] and becomes
 * the new cursor. If every try fails the game halts. */
void AddModelEntry(IList *list, int index, uptr arg, ModelsTestFn test)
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
            P32_GET(list->slots)[(u16)index] = (u8)id;
            (list->cursor = (u8)id);
            break;
        }

        id++;
        if (tries <= 0) {
            CORE_FAIL(IlistSourceName, 0x49);
        }
        if (list->count < (id & 0xFF)) {
            id = 1;
        }
    } while (tries > 0);
}

// 0x800460DC
/* Sets up `list`: `size` slot bytes at `slots` are cleared, the ids run from 1 to `count`, the cursor starts at 1.
 * `entries` is the optional entry pointer table (only the model list has one). `init` is then called once for each
 * index 0..count-1, so the owner can prepare its entries. */
void InitIdList(IList *list, u32 size, u32 count, u8 *slots, VoidPtr *entries, IListInitFn init)
{
    u16 i;
    u16 n = (u16)count;          /* the arguments are 16 bit values, the caller's upper bits do not count */
    u16 sz = (u16)size;

    P32_SET(list->slots, slots);
    list->size = sz;
    list->count = (u8)count;
    (list->cursor = 1);
    P32_SET(list->entries, entries);

    for (i = 0; i < sz; i++) {
        P32_GET(list->slots)[i] = 0;
    }

    for (i = 0; i < n; i++) {
        init(list, i);
    }
}

// 0x80046190
/* Releases the id that slot `index` holds: `fn` is called with it, then the slot is cleared. The slot table is read
 * again after the call (`fn` may replace it). */
void ReleaseIdListEntry(IList *list, u32 index, ModelsFreeFn fn)
{
    u16 slot = (u16)index;

    fn(list, P32_GET(list->slots)[slot]);
    P32_GET(list->slots)[slot] = 0;
}
