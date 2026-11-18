/* Functions defined in src/reimpl/overlay2/particlepool.c. */
#ifndef OVERLAY2_PARTICLEPOOL_H
#define OVERLAY2_PARTICLEPOOL_H

#include "ovl2.h"

void InitParticlePool(void);
void InitParticlePool(void);
void FreeParticleChain(u8 *list);
void ClearParticleList(u8 *list);
void *AllocParticle(Actor *a, void *list);
void InitParticleFromEmitter(u8 *p, u8 *e, u8 *tex_);
void DrawParticleChain(Actor *a, void *tex, void *list);
void DrawParticleQuads(Actor *a_, u8 *o, u8 *tex, void *list);
void DrawFadingParticleSprites(u8 *d, u8 *a, u8 *tex, void *list);
void AgeParticleChain(u8 *list);
void PlayEffectSoundAt(const s32 *pos, u32 id);
u32 ParticleEmitterState(FileSlot *f);
u32 MapParticleEmitterState(FileSlot *f);

#endif
