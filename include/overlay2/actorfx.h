/* Functions defined in src/reimpl/overlay2/actorfx.c. */
#ifndef OVERLAY2_ACTORFX_H
#define OVERLAY2_ACTORFX_H

#include "ovl2.h"

u8 *AllocActorParticle(Actor *a, void *list);
void DrawActorParticles(Actor *a, void *tex, void *list, u8 *desc);
u32 ThrownProjectileState(FileSlot *f);
void SteerHomingProjectile(u8 *p, FileSlot *s);
void AddPlayerStatusEffect(s16 x);
u32 HomingMissileState(FileSlot *f);
u32 SimpleProjectileState(FileSlot *f);
u32 SparkBurstState(FileSlot *f);
u32 PlayerChargeAuraState(FileSlot *f);
u32 SeekingProjectileState(FileSlot *f);
u32 LightningState(FileSlot *f);
u32 ShortLivedProjectileState(FileSlot *f);
void PlayThrowSoundOncePerTick(const s32 *p);
u32 StepBouncingObject(FileSlot *f, u8 *a, u8 *desc, MoveOut *out);
u32 TimedExplosionState(FileSlot *f);
u32 SparkRingState(FileSlot *f);
u32 ParticleRandomSpeck(u8 *p);
u32 SpiralSparkEmitterState(FileSlot *f);
u32 DrainBeamState(FileSlot *f);
u32 FindObjectInViewCone(u8 *a, u16 *ang, u8 **obj);
u32 GuidedProjectileState(FileSlot *f);
u32 BouncingThrownObjectState(FileSlot *f);
void HitOrAlertAllEnemies(u32 mode);
u32 ScreenColourSweepState(FileSlot *f);
u32 BouncingThrownObjectState2(FileSlot *f);
u32 HeldBeamWeaponState(FileSlot *f);
void *FindTargetForObject(u8 *obj, u32 a, u8 *col, u32 range);

#endif
