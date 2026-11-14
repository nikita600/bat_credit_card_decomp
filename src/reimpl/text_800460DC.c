/* cflags: -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x800460DC-0x80046234 (segment text_800460DC): setup and release of an IList (see
 * source/core/ilist.c, Models_AddEntry).
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Sets up `list`: `size` slot bytes at `slots` are cleared, the ids run from 1 to `count`, the cursor starts at 1.
 * `entries` is the optional entry pointer table (only the model list has one). `init` is then called once for each
 * index 0..count-1, so the owner can prepare its entries. */
// 0x800460DC
void func_800460DC(IList *list, u32 size, u32 count, u8 *slots, void **entries, IListInitFn init)
{
    u16 i;
    u16 n = (u16)count;          /* the arguments are 16 bit values, the caller's upper bits do not count */
    u16 sz = (u16)size;

    list->slots = slots;
    list->size = sz;
    list->count = (u8)count;
    list->cursor = 1;
    list->entries = entries;

    for (i = 0; i < sz; i++) {
        list->slots[i] = 0;
    }

    for (i = 0; i < n; i++) {
        init(list, i);
    }
}

/* Releases the id that slot `index` holds: `fn` is called with it, then the slot is cleared. The slot table is read
 * again after the call (`fn` may replace it). */
// 0x80046190
void func_80046190(IList *list, u32 index, ModelsFreeFn fn)
{
    u16 slot = (u16)index;

    fn(list, list->slots[slot]);
    list->slots[slot] = 0;
}
