/* Functions defined in src/reimpl/core/ilist.c. */
#ifndef CORE_ILIST_H
#define CORE_ILIST_H

#include "game.h"

void AddModelEntry(IList *list, int index, ModelEntry **entry, ModelsTestFn test);
void InitIdList(IList *list, u32 size, u32 count, u8 *slots, ModelEntry **entries, IListInitFn init);
void ReleaseIdListEntry(IList *list, u32 index, ModelsFreeFn fn);

#endif
