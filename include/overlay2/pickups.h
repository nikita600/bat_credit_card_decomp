/* Functions defined in src/reimpl/overlay2/pickups.c. */
#ifndef OVERLAY2_PICKUPS_H
#define OVERLAY2_PICKUPS_H

#include "ovl2.h"

u32 AddStatusEffect(s32 step, u32 id, u32 *flags, u8 *cnt);
u16 ApplyPickupToPlayer(Fsm *slot, u32 id, u32 amount, s16 *o1, s16 *o2);
u32 RemapPickupIdByRound(PickupEnt *p, u32 id);
u32 GivePickupRecord(FileSlot *player, u8 *unused, FxObj *o, PickupEnt *rec);
void ClampObjectHeight(FxObj *o);
int PickupLogicState(Fsm *s);
int HoveringPickupState(Fsm *s);
int FallingPickupState(Fsm *s);
FileSlot *CreatePickupObject(void *list, u8 *piece, u32 idx);
u32 SpawnDeferredPickup(u8 *piece, s32 *pos);
u32 IsValidPickupIndex(void *unused, EvScript *obj, u32 idx, const void *name);
int ScriptPickupActivityAdd(const ScriptCmd *cmd, Fsm *f);
int ScriptPickupActivitySub(const ScriptCmd *cmd, Fsm *f);
int ScriptPickupActivitySet(const ScriptCmd *cmd, Fsm *f);
int ScriptMovePickupNearby(const ScriptCmd *cmd, Fsm *f);
u32 TestPickupEntry(u32 mode, const FileSlot *value, PickupEnt *e);
int ScriptWaitPickupTest(const ScriptCmd *cmd, Fsm *f);
int ScriptBranchPickupTest(const ScriptCmd *cmd, Fsm *f);
int ScriptGivePickup(const ScriptCmd *cmd, Fsm *f);
int ScriptSetGameFlag(const ScriptCmd *cmd, Fsm *f);
s16 GetShotDamageIndex(int idx_);
void InitSlotObject(Fsm *s);
void ApplyHitRecord(MoveOut *rec, Fsm *vs, u8 *vo, const ProjKind *att);

#endif
