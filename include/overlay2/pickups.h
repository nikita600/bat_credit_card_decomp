/* Functions defined in src/reimpl/overlay2/pickups.c. */
#ifndef OVERLAY2_PICKUPS_H
#define OVERLAY2_PICKUPS_H

#include "ovl2.h"

u32 AddStatusEffect(s32 step, u32 id, u32 *flags, u8 *cnt);
u16 ApplyPickupToPlayer(FileSlot *slot, u32 id, u32 amount, s16 *o1, s16 *o2);
u32 RemapPickupIdByRound(u8 *p, u32 id);
u32 GivePickupRecord(FileSlot *player, u8 *unused, u8 *o, u8 *rec);
void ClampObjectHeight(u8 *o);
int PickupLogicState(FileSlot *s);
int HoveringPickupState(FileSlot *s);
int FallingPickupState(FileSlot *s);
FileSlot *CreatePickupObject(void *list, u8 *piece, u32 idx);
u32 SpawnDeferredPickup(u8 *piece, s32 *pos);
u32 IsValidPickupIndex(void *unused, u8 *obj, u32 idx, const void *name);
int ScriptPickupActivityAdd(const u8 *cmd, Fsm *f);
int ScriptPickupActivitySub(const u8 *cmd, Fsm *f);
int ScriptPickupActivitySet(const u8 *cmd, Fsm *f);
int ScriptMovePickupNearby(const u8 *cmd, Fsm *f);
u32 TestPickupEntry(u32 mode, u32 value, u8 *e);
int ScriptWaitPickupTest(const u8 *cmd, Fsm *f);
int ScriptBranchPickupTest(const u8 *cmd, Fsm *f);
int ScriptGivePickup(const u8 *cmd, Fsm *f);
int ScriptSetGameFlag(const u8 *cmd, Fsm *f);
s16 GetShotDamageIndex(s16 idx);
void InitSlotObject(FileSlot *s);
void ApplyHitRecord(u32 *rec, FileSlot *vs, u8 *vo, u8 *att);

#endif
