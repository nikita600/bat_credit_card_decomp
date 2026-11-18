/* Functions defined in src/reimpl/overlay2/weaponfx.c. */
#ifndef OVERLAY2_WEAPONFX_H
#define OVERLAY2_WEAPONFX_H

#include "ovl2.h"

void DrawScreenQuad(s32 x, s32 y, const u8 *tex, u32 bright_, u32 scale_, const u8 *col);
void DrawFlareSpiral(s16 *v, int bright);
void DrawFlareAtWorldPos(u8 *p, int a);
u32 ParticleShrinkFade(u8 *p);
u32 MuzzleFlashState(FileSlot *f);
u32 ParticleShrinkFade2(u8 *p);
u32 WeaponGlowState(FileSlot *f);
u32 ParticleBrightFlicker(u8 *p);
u32 OrbitingSparksState(FileSlot *f);
FileSlot *CreateOrbitingSparks(void *p);
void EndOrbitingSparks(void *p);
u32 PlayerGlowState(FileSlot *f);
FileSlot *CreatePlayerGlow(void);
void AllocTrailBuffer(void);
void AllocTrailBuffer(void);
void FreeTrailBuffer(void);
void FreeTrailBuffer(void);
void AddTrailSegment(void *dst, const void *src);
void DrawTrail(void);
void DrawTrail(void);

#endif
