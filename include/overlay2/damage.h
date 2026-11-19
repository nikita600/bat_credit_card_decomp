/* Functions defined in src/reimpl/overlay2/damage.c. */
#ifndef OVERLAY2_DAMAGE_H
#define OVERLAY2_DAMAGE_H

#include "ovl2.h"

u32 ComputeDamageFalloff(u32 amount, u32 radius, u32 dist);
void BuildCollisionBox(Actor *obj, ModelEntry *rec, s32 *out, u32 flags);
FileSlot *FindObjectByBodyCapsules(const Vec3 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit);
FileSlot *TestWeaponSwingHit(Actor *a, FileSlot *slot, Actor *c);
FileSlot *TestEnemyAttackOnPlayer(EnemyObj *e, FileSlot *src, u8 *wpn);
FileSlot *TestPlayerAttackOnEnemies(EnemyObj *e, FileSlot *src, u8 *wpn);
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *owner);

#endif
