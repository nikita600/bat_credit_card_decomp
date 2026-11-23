/* Functions defined in src/reimpl/overlay2/objhelp.c. */
#ifndef OVERLAY2_OBJHELP_H
#define OVERLAY2_OBJHELP_H

#include "ovl2.h"

void DecrementObjectHitTimer(void *p);
void IncrementObjectHitTimer(void *obj);
FileSlot *FindNearestVisibleObject(Fsm *slot, FileSlot **out);
void UpdateObjectDifficultyFlag(void);
u16 IsCellTypeInDirection(u32 code, s32 *pos, u32 flag);
u32 AppendByteToBuffer(u8 *buf, u8 v, u32 n, u32 max);
int FindByteInBuffer(u32 key, u8 *buf, u32 n);
u32 CollectDoorDirections(u8 *buf, s32 *pos);
void PlaceObjectOnSpawnPoint(Fsm *s1, Fsm *unused);
u32 StartObjectKindSound(Vehicle *o);
void NotifyPlayerOfSlotTarget(const ContactRec *rec, u32 flag);
FileSlot *CreateHelperObject(Actor *a);
void GetPlayerModelTables(const void *object, const u16 **xy, const u16 **z, const PlayerVertIdx **indices);

#endif
