/* Functions defined in src/reimpl/overlay2/actorfx.c. */
#ifndef OVERLAY2_ACTORFX_H
#define OVERLAY2_ACTORFX_H

#include "ovl2.h"

Particle *AllocActorParticle(Actor *a, void *list);
void DrawActorParticles(Actor *a, void *tex, void *list, u8 *desc);
u32 ThrownProjectileState(Fsm *f);
void SteerHomingProjectile(FxObj *p, Fsm *s);
void AddPlayerStatusEffect(int x_);
u32 HomingMissileState(Fsm *f);
u32 SimpleProjectileState(Fsm *f);
u32 SparkBurstState(Fsm *f);
u32 PlayerChargeAuraState(Fsm *f);
u32 SeekingProjectileState(Fsm *f);
u32 LightningState(Fsm *f);
u32 ShortLivedProjectileState(Fsm *f);
void PlayThrowSoundOncePerTick(const s32 *p);
u32 StepBouncingObject(Fsm *f, FxObj *a, ProjKind *desc, MoveOut *out);
u32 TimedExplosionState(Fsm *f);
u32 SparkRingState(Fsm *f);
u32 ParticleRandomSpeck(Particle *p);
u32 SpiralSparkEmitterState(Fsm *f);
u32 DrainBeamState(Fsm *f);
u32 FindObjectInViewCone(Actor *a, u16 *ang, u8 **obj);
u32 GuidedProjectileState(Fsm *f);
u32 BouncingThrownObjectState(Fsm *f);
void HitOrAlertAllEnemies(u32 mode);
u32 ScreenColourSweepState(Fsm *f);
u32 BouncingThrownObjectState2(Fsm *f);
u32 HeldBeamWeaponState(Fsm *f);
void *FindTargetForObject(u8 *obj, u32 a, u8 *col, u32 range);

#endif
