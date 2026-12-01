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

/* The same two steps for the places where the original has the code in line instead of a call. */
BAT_ALWAYS_INLINE FileSlot *RewindListInline(SlotList *list)
{
    list->cur = list->head;
    return list->cur;
}

BAT_ALWAYS_INLINE FileSlot *AdvanceListInline(SlotList *list)
{
    if (list->cur != NULL) {
        list->cur = list->cur->next;
    }
    return list->cur;
}
void InsertSlotAtFront(SlotList *list, void *slot);
void AppendSlot(SlotList *list, void *slot);
void UnlinkSlot(SlotList *list, void *slot);
void RunSlotList(SlotList *list);
void InitSlotPools(void);

/* Size of a slot data block given as its size with four byte pointers. Scaled with the pointer width so that the object
 * structures that hold native pointers fit; the pool reservations and the allocations must both use it. */
#define SLOT_BYTES(n) ((int)((n) * (sizeof(void *) / 4)))

#endif
