/* Functions defined in src/reimpl/core/slots.c. */
#ifndef CORE_SLOTS_H
#define CORE_SLOTS_H

#include "game.h"

void ReserveSlotPool(u32 size);
FileSlot *AllocFileSlot(FileCb cb, int arg);
void ReleaseFileSlot(FileSlot *slot);
void UnlinkSlot(u32 queue, void *slot);
void RunSlotList(u32 a);
void InitSlotPools(void);

#endif
