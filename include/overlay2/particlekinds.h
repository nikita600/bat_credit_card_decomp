/* Functions defined in src/reimpl/overlay2/particlekinds.c. */
#ifndef OVERLAY2_PARTICLEKINDS_H
#define OVERLAY2_PARTICLEKINDS_H

#include "ovl2.h"

void InitGreyPuff(u8 *p);
u32 ParticleFirePuff(u8 *p);
u32 ParticleSmokePuff(u8 *p);
u32 ParticleQuickPuff(u8 *p);
u32 ParticleRisingDust(u8 *p);
u32 ParticleExpandingRingBase(u8 *p);
u32 ParticleExpandingRingTex13(u8 *p);
u32 ParticleExpandingRingTex15(u8 *p);
u32 ParticleExpandingRingTex14(u8 *p);
u32 ParticleExpandingRingTex18(u8 *p);
u32 ParticleFlicker(u8 *p);
u32 ParticleFallingSpark(u8 *p);
u32 ParticleSmokeRing(u8 *p);
u32 ParticleTumblingDebris(u8 *p);
u32 ParticleRingFlashTex13(u8 *p);
u32 ParticleBigRingFlash(u8 *p);
u32 ParticleBigRingFlashA(u8 *p);
u32 ParticleBigRingFlashB(u8 *p);
u32 ParticleBigRingFlashC(u8 *p);
u32 ParticleBigRingFlashTex43(u8 *p);
u32 ParticleEmber(u8 *p);
u32 ParticleGlowingEmber(u8 *p);
u32 ParticleSpinningChip(u8 *p);
u32 ParticleHotEmber(u8 *p);
u32 SmokeEmitterState(FileSlot *f);
u32 ParticleSparkShower(u8 *p);
u32 ParticleRisingWisp(u8 *p);
u32 ParticleSparkShowerBlue(u8 *p);
u32 ParticleSparkShowerFolded(u8 *p);
u32 DebrisCloudState(FileSlot *f);
u32 CreateDebrisParticle(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs);
void SpawnDebrisCloud(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn);
void BreakObjectIntoDebris(void *a, void *b, int c);

#endif
