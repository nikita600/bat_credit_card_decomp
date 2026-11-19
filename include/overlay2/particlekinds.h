/* Functions defined in src/reimpl/overlay2/particlekinds.c. */
#ifndef OVERLAY2_PARTICLEKINDS_H
#define OVERLAY2_PARTICLEKINDS_H

#include "ovl2.h"

void InitGreyPuff(Particle *p);
u32 ParticleFirePuff(Particle *p);
u32 ParticleSmokePuff(Particle *p);
u32 ParticleQuickPuff(Particle *p);
u32 ParticleRisingDust(Particle *p);
u32 ParticleExpandingRingBase(Particle *p);
u32 ParticleExpandingRingTex13(Particle *p);
u32 ParticleExpandingRingTex15(Particle *p);
u32 ParticleExpandingRingTex14(Particle *p);
u32 ParticleExpandingRingTex18(Particle *p);
u32 ParticleFlicker(Particle *p);
u32 ParticleFallingSpark(Particle *p);
u32 ParticleSmokeRing(Particle *p);
u32 ParticleTumblingDebris(Particle *p);
u32 ParticleRingFlashTex13(Particle *p);
u32 ParticleBigRingFlash(Particle *p);
u32 ParticleBigRingFlashA(Particle *p);
u32 ParticleBigRingFlashB(Particle *p);
u32 ParticleBigRingFlashC(Particle *p);
u32 ParticleBigRingFlashTex43(Particle *p);
u32 ParticleEmber(Particle *p);
u32 ParticleGlowingEmber(Particle *p);
u32 ParticleSpinningChip(Particle *p);
u32 ParticleHotEmber(Particle *p);
u32 SmokeEmitterState(Fsm *f);
u32 ParticleSparkShower(Particle *p);
u32 ParticleRisingWisp(Particle *p);
u32 ParticleSparkShowerBlue(Particle *p);
u32 ParticleSparkShowerFolded(Particle *p);
u32 DebrisCloudState(Fsm *f);
u32 CreateDebrisParticle(Actor *a, void *list, const ModelFace *face, s16 *xy, u16 *zs);
void SpawnDebrisCloud(Actor *a, ModelEntry *m, s16 *xy, u16 *zs, void *fn);
void BreakObjectIntoDebris(void *a, void *b, int c);

#endif
