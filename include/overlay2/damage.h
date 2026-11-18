/* Functions defined in src/reimpl/overlay2/damage.c. */
#ifndef OVERLAY2_DAMAGE_H
#define OVERLAY2_DAMAGE_H

#include "ovl2.h"

u32 ComputeDamageFalloff(u32 amount, u32 radius, u32 dist);
void BuildCollisionBox(u8 *obj, s16 *rec_, s32 *out, u32 flags);
FileSlot *FindObjectByBodyCapsules(const s32 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit);
FileSlot *TestWeaponSwingHit(Actor *a, FileSlot *slot, Actor *c);
FileSlot *TestEnemyAttackOnPlayer(FileSlot *slot, FileSlot *src, u8 *wpn);
FileSlot *TestPlayerAttackOnEnemies(FileSlot *slot, FileSlot *src, u8 *wpn);
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *owner);

#endif
