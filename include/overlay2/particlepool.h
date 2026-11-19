/* Functions defined in src/reimpl/overlay2/particlepool.c. */
#ifndef OVERLAY2_PARTICLEPOOL_H
#define OVERLAY2_PARTICLEPOOL_H

#include "ovl2.h"

void InitParticlePool(void);
void FreeParticleChain(void *list);
void ClearParticleList(void *list);
void *AllocParticle(Actor *a, void *list);
void InitParticleFromEmitter(Particle *p, EmitterDesc *e, TexRect *texTable);
void DrawParticleChain(Actor *a, void *tex, void *list);
void DrawParticleQuads(Actor *a, QuadObj *o, TexRect *tex, void *list);
void DrawFadingParticleSprites(EmitterDesc *d, const s32 *a, TexRect *tex, void *list);
void AgeParticleChain(void *list);
void PlayEffectSoundAt(const s32 *pos, u32 id);
u32 ParticleEmitterState(Fsm *f);
u32 MapParticleEmitterState(Fsm *f);

#endif
