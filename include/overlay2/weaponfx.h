/* Functions defined in src/reimpl/overlay2/weaponfx.c. */
#ifndef OVERLAY2_WEAPONFX_H
#define OVERLAY2_WEAPONFX_H

#include "ovl2.h"

void DrawScreenQuad(s32 x, s32 y, const TexRect *tex, u32 bright_, u32 scale_, const u8 *col);
void DrawFlareSpiral(s16 *v, int bright);
void DrawFlareAtWorldPos(const s32 *p, int a);
u32 ParticleShrinkFade(Particle *p);
int MuzzleFlashState(Fsm *f);
u32 ParticleShrinkFade2(Particle *p);
int WeaponGlowState(Fsm *f);
u32 ParticleBrightFlicker(Particle *p);
int OrbitingSparksState(Fsm *f);
FileSlot *CreateOrbitingSparks(void *p);
void EndOrbitingSparks(void *p);
int PlayerGlowState(Fsm *f);
FileSlot *CreatePlayerGlow(void);
void AllocTrailBuffer(void);
void AllocTrailBuffer(void);
void FreeTrailBuffer(void);
void FreeTrailBuffer(void);
void AddTrailSegment(void *dst, const void *src);
void DrawTrail(void);
void DrawTrail(void);

#endif
