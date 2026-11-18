/* Functions defined in src/reimpl/core/ilist.c. */
#ifndef CORE_ILIST_H
#define CORE_ILIST_H

#include "game.h"

void InitIdList(IList *list, u32 size, u32 count, u8 *slots, void **entries, IListInitFn init);
void ReleaseIdListEntry(IList *list, u32 index, ModelsFreeFn fn);

#endif
