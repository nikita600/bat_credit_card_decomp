/* Functions defined in src/reimpl/overlay2/particles.c. */
#ifndef OVERLAY2_PARTICLES_H
#define OVERLAY2_PARTICLES_H

#include "ovl2.h"

u32 ParticleGreyPuff(Particle *p);
u32 ParticleBrightSpark(Particle *p);
u32 ParticleFlash(Particle *p);
u32 ParticleShrinkingSmoke(Particle *p);
u32 ParticleGlow(Particle *p);
u32 IsSlotKindListed(u8 *list, FileSlot *s);
void InitParticleAngle(Particle *p);
void ParticleExpandingRing(Particle *p);
void ResetEffectCounter(void);
s16 GetEffectCounter(void);
void DecrementEffectCounter(void);
void ResetEffectCounters(void);
void ResetEffectCounters(void);
u32 ParticleRingFlash1(Particle *p);
u32 ParticleRingFlash2(Particle *p);
u32 ParticleRingFlash3(Particle *p);
u32 ParticleRingFlash4(Particle *p);
void SetParticleColour(const u8 *rgb);
void CopyParticleColour(void);
void SetColourBlue(u8 b);
u32 ParticleSparkle(Particle *p);
u32 ParticleBurstFlash(Particle *p);
u32 ParticleSparkleDrift(Particle *p);
u32 ParticleSparkleShortLife(Particle *p);
u32 ParticleSparkleLarge(Particle *p);
u32 ParticleSparkleSmall(Particle *p);
u32 ParticleShrinkingSparkle(Particle *p);
u32 ParticleFadingSpark(Particle *p);
u32 ParticleFallingEmber(Particle *p);
u32 ParticleLargeFallingEmber(Particle *p);
u32 ParticleAnimatedSprite(Particle *p);
u32 ParticleInitOnly(Particle *p);
u32 ParticleSpinningSprite(Particle *p);

#endif
