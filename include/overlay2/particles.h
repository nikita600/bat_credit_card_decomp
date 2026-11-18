/* Functions defined in src/reimpl/overlay2/particles.c. */
#ifndef OVERLAY2_PARTICLES_H
#define OVERLAY2_PARTICLES_H

#include "ovl2.h"

u32 ParticleGreyPuff(u8 *p);
u32 ParticleBrightSpark(u8 *p);
u32 ParticleFlash(u8 *p);
u32 ParticleShrinkingSmoke(u8 *p);
u32 ParticleGlow(u8 *p);
u32 IsSlotKindListed(u8 *list, FileSlot *s);
void InitParticleAngle(u8 *p);
void ParticleExpandingRing(u8 *p);
void ResetEffectCounter(void);
s16 GetEffectCounter(void);
void DecrementEffectCounter(void);
void ResetEffectCounters(void);
void ResetEffectCounters(void);
u32 ParticleRingFlash1(u8 *p);
u32 ParticleRingFlash2(u8 *p);
u32 ParticleRingFlash3(u8 *p);
u32 ParticleRingFlash4(u8 *p);
void SetParticleColour(const u8 *rgb);
void CopyParticleColour(void);
void SetColourBlue(u8 b);
u32 ParticleSparkle(u8 *p);
u32 ParticleBurstFlash(u8 *p);
u32 ParticleSparkleDrift(u8 *p);
u32 ParticleSparkleShortLife(u8 *p);
u32 ParticleSparkleLarge(u8 *p);
u32 ParticleSparkleSmall(u8 *p);
u32 ParticleShrinkingSparkle(u8 *p);
u32 ParticleFadingSpark(u8 *p);
u32 ParticleFallingEmber(u8 *p);
u32 ParticleLargeFallingEmber(u8 *p);
u32 ParticleAnimatedSprite(u8 *p);
u32 ParticleInitOnly(u8 *p);
u32 ParticleSpinningSprite(u8 *p);

#endif
