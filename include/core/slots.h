/* Functions defined in src/reimpl/core/slots.c. */
#ifndef CORE_SLOTS_H
#define CORE_SLOTS_H

#include "game.h"

GVAR_FAR(SlotList *, GameSlotList);
GVAR_FAR(SlotList *, ScriptSlotList);
GVAR_FAR(SlotList *, PickupSlotList);
GVAR_FAR(SlotList *, GameSlotQueue, [1]);
GVAR_FAR(SlotList *, ObjectQueue);
GVAR_FAR(SlotList *, MapUpdateQueue);
GVAR_FAR(SlotList *, ActorSlotList);
GVAR_FAR(SlotList *, HitTimerSlotList);
GVAR_FAR(SlotList *, VisibleObjectList);
GVAR_FAR(SlotList *, StateSlotList);
GVAR_FAR(SlotList *, EffectSlotList, [1]);

void ReserveSlotPool(u32 size);
FileSlot *AllocFileSlot(FileCb cb, int arg);
void ReleaseFileSlot(FileSlot *slot);
SlotList *AllocSlotList(void);
void FreeSlotList(SlotList *list);
void ClearSlotList(SlotList *list);
void InitListCursor(SlotList *list);
FileSlot *RewindListCursor(SlotList *list);
FileSlot *AdvanceListCursor(SlotList *list);
void InsertSlotAtFront(SlotList *list, void *slot);
void AppendSlot(SlotList *list, void *slot);
void UnlinkSlot(SlotList *list, void *slot);
void RunSlotList(SlotList *list);
void InitSlotPools(void);

#endif
