/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra --param store-merging-max-size=2 */
/* OVL2 0x800CB788-0x800CD3E4: hypothetical source file overlay2/particlekinds.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/particlekinds.h"
#include "core/maths.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/particlepool.h"
#include "overlay2/weaponfx.h"

// 0x800CB788
/* Particle initialiser (grey puff): colour 0x80, position x / y random in -0x80..0x7F, texture 0x19, size 0xC8, life 0x14, no
 * velocity or angle, flags 2; counts the halfword 0x22 up. */
void InitGreyPuff(Particle *p)
{
    u32 ph = p->phase;

    p->r = 0x80;
    p->g = 0x80;
    p->b = 0x80;
    p->x = (GetRandomNumber() & 0xFF) - 0x80;
    p->y = (GetRandomNumber() & 0xFF) - 0x80;
    p->b29 = 0x19;
    p->w = 0xC8;
    p->h = 0xC8;
    p->b28 = 0x14;
    (p->z = 0);
    p->velX = 0;
    p->velY = 0;
    p->velZ = 0;
    p->angX = 0;
    p->angY = 0;
    p->angZ = 0;
    p->flags = 2;
    p->phase = ph + 1;
}

// 0x800CB828
/* Particle update, fire puff: the first frame initialises the puff (InitGreyPuff) at height -0xC8, texture 0xE, upright angle,
 * random spin, orange colour (0x82, 0x6A, 0x64), life 0x28; every frame it grows by 0xB4 and fades (red -5, green -6, blue -6).
 * Returns 0 when the red is used up, else 1. */
u32 ParticleFirePuff(Particle *p)
{
    u32 r;

    if (!(p->flags & 4)) {
        InitGreyPuff(p);
        p->y = -0xC8;
        p->b29 = 0xE;
        p->x = 0;
        (p->z = 0);
        p->angX = 0x400;
        p->flags = (p->flags | 1) & 0xFFFD;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->r = 0x82;
        p->g = 0x6A;
        p->b = 0x64;
        p->b28 = 0x28;
        p->flags = p->flags | 4;
    }
    p->w = (u16)p->w + 0xB4;
    p->h = (u16)p->h + 0xB4;
    r = p->r;
    if (r < 6) {
        return 0;
    }
    p->r = r - 5;
    if (!(p->g < 7)) {
        p->g = p->g - 6;
    }
    if (!(p->b < 7)) {
        p->b = p->b - 6;
    }
    return 1;
}

// 0x800CB938
/* Particle update, smoke puff: the first frame initialises the puff and sets the rise speed 0x5A + rand & 0x1F; every frame it
 * grows (0x78 / 0x96), steps the texture on even life values up to 0x1E (then returns 0) and fades all colours by 4. Returns 1. */
u32 ParticleSmokePuff(Particle *p)
{
    u32 v;

    if (!(p->flags & 4)) {
        InitGreyPuff(p);
        p->velY = (GetRandomNumber() & 0x1F) + 0x5A;
        p->flags = p->flags | 4;
    }
    p->w = (u16)p->w + 0x78;
    p->h = (u16)p->h + 0x96;
    if (!(p->b28 & 1)) {
        v = p->b29;
        if (!(v < 0x1E)) {
            return 0;
        }
        p->b29 = v + 1;
    }
    p->r = p->r - 4;
    p->b = p->b - 4;
    p->g = p->g - 4;
    return 1;
}

// 0x800CBA04
/* Particle update, quick puff: the first frame initialises the puff; every frame the texture steps on, the size grows by 0x55 and
 * the colour fades by 8; at texture 0x20 the particle ends (returns 0). Returns 1. */
u32 ParticleQuickPuff(Particle *p)
{
    if (!(p->flags & 4)) {
        InitGreyPuff(p);
        p->flags = p->flags | 4;
        return 1;
    }
    p->b29 = p->b29 + 1;
    p->w = (u16)p->w + 0x55;
    p->h = (u16)p->h + 0x55;
    if (!(p->b29 < 0x20)) {
        return 0;
    }
    p->r = p->r - 8;
    p->b = p->b - 8;
    p->g = p->g - 8;
    return 1;
}

// 0x800CBAB8
/* Particle update, rising dust: the first frame initialises the puff with rise speed 0x5A + rand & 0x1F, light grey (0xE4) and a
 * random y offset; every frame it grows (0xA0 / 0xC8), steps the texture every fourth life value up to 0x1E (then returns 0) and
 * fades (red -3, green / blue -6). Returns 1. */
u32 ParticleRisingDust(Particle *p)
{
    u32 v;

    if (!(p->flags & 4)) {
        InitGreyPuff(p);
        p->velY = (GetRandomNumber() & 0x1F) + 0x5A;
        p->r = 0xE4;
        p->g = 0xE4;
        p->b = 0xE4;
        p->y = (u16)p->y + (GetRandomNumber() & 0xFF) + 0xFF80;
        p->flags = p->flags | 4;
        return 1;
    }
    p->w = (u16)p->w + 0xA0;
    p->h = (u16)p->h + 0xC8;
    if ((p->b28 & 3) == 0) {
        v = p->b29;
        if (!(v < 0x1E)) {
            return 0;
        }
        p->b29 = v + 1;
    }
    p->r = p->r - 3;
    p->b = p->b - 6;
    p->g = p->g - 6;
    return 1;
}

// 0x800CBBB4
/* Particle update, expanding ring: the first frame sets colour 0xB4, size 0x24, life 0xC, flags 6 and clears position, angles and
 * velocity; every frame the size grows by 0x19 and the colour fades by 0xE. Returns 1. */
u32 ParticleExpandingRingBase(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0xB4;
        p->g = 0xB4;
        p->b = 0xB4;
        p->w = 0x24;
        p->h = 0x24;
        p->b28 = 0xC;
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = 6;
    } else {
        p->w = (u16)p->w + 0x19;
        p->r = p->r - 0xE;
        p->h = (u16)p->h + 0x19;
        p->b = p->b - 0xE;
        p->g = p->g - 0xE;
    }
    return 1;
}

// 0x800CBC60
/* Particle update: expanding ring with texture 0x13 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex13(Particle *p)
{
    p->b29 = 0x13;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBC84
/* Particle update: expanding ring with texture 0x15 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex15(Particle *p)
{
    p->b29 = 0x15;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCA8
/* Particle update: expanding ring with texture 0x14 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex14(Particle *p)
{
    p->b29 = 0x14;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCCC
/* Particle update: expanding ring with texture 0x18 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex18(Particle *p)
{
    p->b29 = 0x18;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCF0
/* Particle update, flicker: the first frame sets colour 0xC8, size 0x80 x 0x40, life 4, flags 4; every frame position and angles are
 * randomised (position +-0x100) and the texture is 0x46 + rand & 3. Returns 1. */
u32 ParticleFlicker(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0xC8;
        p->g = 0xC8;
        p->b = 0xC8;
        p->w = 0x80;
        p->h = 0x40;
        p->b28 = 4;
        p->flags = 4;
    }
    p->x = 0x100 - (GetRandomNumber() & 0x1FF);
    p->y = 0x100 - (GetRandomNumber() & 0x1FF);
    (p->z = 0x100 - (GetRandomNumber() & 0x1FF));
    p->angX = GetRandomNumber() & 0xFFF;
    p->angZ = GetRandomNumber() & 0xFFF;
    p->b29 = (GetRandomNumber() & 3) + 0x46;
    return 1;
}

// 0x800CBDBC
/* Particle update, falling spark: the first frame clears position and angles and sets random velocities (x, z in -16..15, y
 * 80 - rand & 0x3F), size 0x10 x 0x20, texture 0x33, life 0x10; every frame it spins (angle 0xC +0xC8, 8 +0x12C), the y speed drops
 * by 6 down to -0x3B and the colour is life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingSpark(Particle *p)
{
    s32 s0;

    if (!(p->flags & 4)) {
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0xF - (GetRandomNumber() & 0x1F);
        p->velY = 0x50 - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        p->w = 0x10;
        p->h = 0x20;
        p->b28 = 0x10;
        p->velZ = s0;
        p->b29 = 0x33;
        p->flags = p->flags | 4;
    }
    p->angZ = (p->angZ + 0xC8) & 0xFFF;
    p->angX = (p->angX + 0x12C) & 0xFFF;
    if (!(p->velY < -0x3B)) {
        p->velY = (u16)p->velY - 6;
    }
    p->r = p->b28 * 3 + (GetRandomNumber() & 0x1F);
    p->g = p->b28 * 3 + (GetRandomNumber() & 0x1F);
    p->b = p->b28 * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CBF0C
/* Particle update, expanding smoke ring: the first frame sets size 0x66, grey 0x80, life 6, texture 0x51, flags 4 and clears the
 * position, angles and velocity; later frames (flags |= 2) use texture 0xE, grow by 0x15 / 0x20 and fade by 0xC; the angle 0xC is
 * random every frame. Returns 1. */
u32 ParticleSmokeRing(Particle *p)
{
    u32 f = p->flags;

    if (!(f & 4)) {
        p->w = 0x66;
        p->h = 0x66;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->b28 = 6;
        p->b29 = 0x51;
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = 4;
    } else {
        p->flags = f | 2;
        p->b29 = 0xE;
        p->w = (u16)p->w + 0x15;
        p->h = (u16)p->h + 0x20;
        p->r = p->r - 0xC;
        p->g = p->g - 0xC;
        p->b = p->b - 0xC;
        p->velY = (u16)p->velY + 1;
    }
    p->angZ = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800CC008
/* Particle update, tumbling debris: the first frame gives it a random position (+-0x7F), random velocities (x, z in -32..31, y up to
 * 127), size 0x20 x 0x40, grey 0x50, life 0x40, texture 0x52 and a random spin speed (halfword 6); every frame it spins by
 * that speed and falls (y speed -10 down to -0x63). Returns 1. */
u32 ParticleTumblingDebris(Particle *p)
{
    s32 s0;

    if (!(p->flags & 4)) {
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->x = 0x7F - (GetRandomNumber() & 0xFF);
        p->y = 0x7F - (GetRandomNumber() & 0xFF);
        (p->z = 0x7F - (GetRandomNumber() & 0xFF));
        p->velX = 0x1F - (GetRandomNumber() & 0x3F);
        p->velY = GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        p->w = 0x20;
        p->h = 0x40;
        p->b28 = 0x40;
        p->b29 = 0x52;
        p->flags = 4;
        p->velZ = s0;
        p->r = 0x50;
        p->g = 0x50;
        p->b = 0x50;
        p->tpage = GetRandomNumber() & 0xFF;
    }
    p->angZ = (p->angZ + (s16)p->tpage / 2) & 0xFFF;
    p->angX = (p->tpage + p->angX) & 0xFFF;
    if (!(p->velY < -0x63)) {
        p->velY = (u16)p->velY - 0xA;
    }
    return 1;
}

// 0x800CC158
/* Particle update, ring flash (texture 0x13): the first frame sets grey 0xA0, size 0x40, life 0xC, flags 0x206 and clears position,
 * angles and velocity; every frame the colour fades by 8. Returns 1. */
u32 ParticleRingFlashTex13(Particle *p)
{
    if (!(p->flags & 4)) {
        p->b29 = 0x13;
        p->r = 0xA0;
        p->g = 0xA0;
        p->b = 0xA0;
        p->w = 0x40;
        p->h = 0x40;
        p->b28 = 0xC;
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = 0x206;
    } else {
        p->r = p->r - 8;
        p->b = p->b - 8;
        p->g = p->g - 8;
    }
    return 1;
}

// 0x800CC1F4
/* Particle update, big ring flash: like ParticleRingFlashTex13 with grey 0x80 and size 0x100 (the texture is left to the caller). Returns 1. */
u32 ParticleBigRingFlash(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->w = 0x100;
        p->h = 0x100;
        p->b28 = 0xC;
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = 0x206;
    } else {
        p->r = p->r - 8;
        p->b = p->b - 8;
        p->g = p->g - 8;
    }
    return 1;
}

// 0x800CC288
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashA(Particle *p)
{
    p->b29 = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2AC
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), second entry. */
u32 ParticleBigRingFlashB(Particle *p)
{
    p->b29 = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2D0
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), third entry. */
u32 ParticleBigRingFlashC(Particle *p)
{
    p->b29 = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2F4
/* Particle update: big ring flash with texture 0x43 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashTex43(Particle *p)
{
    p->b29 = 0x43;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC318
/* Particle update, ember: the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F), a random orange-yellow colour
 * (0xF + rand & 0xF, blue 0xA), a random angle, size 0x2A, texture 9, life 0x23; every frame it spins and the y speed drops by 3
 * down to -0x3B. Returns 1. */
u32 ParticleEmber(Particle *p)
{
    s32 s0;
    u32 c;

    if (!(p->flags & 4)) {
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->velX = 0xF - (GetRandomNumber() & 0x1F);
        p->velY = 0x3C - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        p->velZ = s0;
        c = (GetRandomNumber() & 0xF) + 0xF;
        p->r = c;
        p->g = c;
        p->b = 0xA;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->w = 0x2A;
        p->h = 0x2A;
        p->b29 = 9;
        p->b28 = 0x23;
        p->flags = 4;
    }
    p->angZ = (p->angZ + 0x190) & 0xFFF;
    p->angX = (p->angX + 0xC8) & 0xFFF;
    if (!(p->velY < -0x3B)) {
        p->velY = (u16)p->velY - 3;
    }
    return 1;
}

// 0x800CC428
/* Particle update, glowing ember: like ParticleEmber but with velocities x, z in -32..31, y up to 127, life 8; every frame it spins
 * and the y speed drops by 3 down to -0x3B; the colour is orange scaled by the remaining life (red 85 / 16, green 45 / 8, blue 15 / 8 of
 * it). Returns 1. */
u32 ParticleGlowingEmber(Particle *p)
{
    s32 s0;
    s32 l;

    if (!(p->flags & 4)) {
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->velX = 0x1F - (GetRandomNumber() & 0x3F);
        p->velY = ~GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        p->velZ = s0;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->w = 0x2A;
        p->h = 0x2A;
        p->b29 = 9;
        p->b28 = 8;
        p->flags = 4;
    }
    p->angZ = (p->angZ + 0x190) & 0xFFF;
    p->angX = (p->angX + 0xC8) & 0xFFF;
    if (!(p->velY < -0x3B)) {
        p->velY = (u16)p->velY - 3;
    }
    l = p->b28;
    p->r = (l * 85) >> 4;
    p->g = (l * 45) >> 3;
    p->b = (l * 15) >> 3;
    return 1;
}

// 0x800CC564
/* Particle update, spinning chip: the first frame clears position and angles and sets random velocities (x, z in -32..31, y up to
 * 100), size 0x20, texture 0x59, life 0x10; every frame it spins (0xC +0x64, 8 +0xC8), the y speed drops by 6 down to -0x3B and
 * the colour is life * 4 plus a random 0..15 / 0..31. Returns 1. */
u32 ParticleSpinningChip(Particle *p)
{
    s32 s0;

    if (!(p->flags & 4)) {
        p->x = 0;
        p->y = 0;
        (p->z = 0);
        p->angX = 0;
        p->angY = 0;
        p->angZ = 0;
        p->velX = 0x1F - (GetRandomNumber() & 0x3F);
        p->velY = 0x64 - (GetRandomNumber() & 0x7F);
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        p->w = 0x20;
        p->h = 0x20;
        p->b28 = 0x10;
        p->velZ = s0;
        p->b29 = 0x59;
        p->flags = p->flags | 4;
    }
    p->angZ = (p->angZ + 0x64) & 0xFFF;
    p->angX = (p->angX + 0xC8) & 0xFFF;
    if (!(p->velY < -0x3B)) {
        p->velY = (u16)p->velY - 6;
    }
    p->r = p->b28 * 4 + (GetRandomNumber() & 0xF);
    p->g = p->b28 * 4 + (GetRandomNumber() & 0xF);
    p->b = p->b28 * 4 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CC6A4
/* Particle update, hot ember: the first frame runs ParticleEmber, adds 0x1E to the y speed and picks a red-orange colour (0x64 + rand
 * & 0x3F, blue 0); then it behaves like ParticleEmber. Returns 1. */
u32 ParticleHotEmber(Particle *p)
{
    if (!(p->flags & 4)) {
        ParticleEmber(p);
        p->velY = (u16)p->velY + 0x1E;
        p->r = (GetRandomNumber() & 0x3F) + 0x64;
        p->g = (GetRandomNumber() & 0x3F) + 0x64;
        p->b = 0;
    }
    return ParticleEmber(p) & 0xFFFF;
}

// 0x800CC724
/* State function of a smoke / dust emitter object (probably): descriptor SmokeEmitterDescriptors + 8 * halfword 0x34 (+0 particle function,
 * +4 repeat count, +5 interval, +6 ambient effect id). State 3 loads the texture offset of page 6 and clears the list; the ambient
 * effect (PlayEffectSoundAt / StopSourceSoundInSlot) follows the camera distance (start within 0x2600, stop beyond 0x2800); the repeat count
 * counts down (state 0x19 at the end, StopAllSourceSounds); every interval a burst of 1, 4 or 8 particles (by the descriptor id 0x4C..0x54)
 * is spawned (their halfword 0x22 cleared); the list is aged with the descriptor's function and drawn (DrawParticleChain). State 0x19
 * stops the effect when the list is empty and returns 2. Returns 0 or 2. */
u32 SmokeEmitterState(Fsm *f)
{
    SmokeEmitterObj *o = (SmokeEmitterObj *)P32_GET(f->obj);
    SmokeDesc *e = SmokeEmitterDescriptors + o->desc;
    u32 st = f->state;
    s32 dist;
    s32 v;
    u32 cnt;
    u32 i;
    Particle *p;

    if (st == 0x19) {
        if (P32_GET(o->list) == NULL) {
            StopSourceSoundInSlot(&o->x, e->soundId, NULL);
            return 2;
        }
    } else {
        if (st == 3) {
            P32_SET(o->tex, GetTextureOffset(6));
            o->snd = 0;
            o->count = e->count;
            o->timer = 1;
            P32_SET(o->list, NULL);
            o->interval = e->interval;
            ClearParticleList(&o->list);
            f->state = 0x1A;
        }
        if (e->sound != 0) {
            dist = ApproxDistance2D(RenderCameraPosition[0] - o->x, RenderCameraPosition[2] - o->z);
            if (o->snd == 0) {
                if (dist < 0x2600) {
                    PlayEffectSoundAt(&o->x, e->sound);
                    o->snd = (u32)(uptr)o;
                }
            } else if (dist > 0x2800) {
                StopSourceSoundInSlot(&o->x, e->soundId, NULL);
                o->snd = 0;
            }
        }
        v = o->count - 1;
        o->count = v;
        if (!(v > 0)) {
            StopAllSourceSounds(o);
            f->state = 0x19;
        }
        v = o->timer - 1;
        o->timer = v;
        if (!(v > 0)) {
            s32 k = (s16)(o->desc - 0x4C);

            o->timer = o->interval;
            switch (k) {
            case 0:
            case 6:
            case 8:
                cnt = 4;
                break;
            case 4:
            case 7:
                cnt = 8;
                break;
            default:
                cnt = 1;
                break;
            }
            for (i = 0; i < cnt; i++) {
                p = AllocParticle((Actor *)o, &o->list);
                if (p != NULL) {
                    p->phase = 0;
                }
            }
        }
    }
    UpdateParticleChain(&o->list, P32_GET(e->fn));
    DrawParticleChain((Actor *)o, P32_GET(o->tex), &o->list);
    return 0;
}

// 0x800CC980
/* Creates an effect emitter slot of the effect id `id` at the position `pos` (probably): takes a slot (AllocFileSlot), sets its class
 * 0xE00 | id (id 0x17 becomes 0x19 unless AreaVariant is 1), the state function (id 0x7F: WeaponGlowState, ids below 0x40:
 * ParticleEmitterState, else SmokeEmitterState), the position words and the id into its block (+0x34) and links it into the list EffectSlotList.
 * Returns the slot, or NULL. */
FileSlot *CreateEffectEmitter(void *pos_, int id_)
{
    const s32 *pos = (const s32 *)pos_;
    Fsm *s0 = AllocFileSlot(NULL, -1);
    u32 id = id_;
    ParticleEmitterObj *blk;
    u32 t;

    if (s0 == NULL) {
        return NULL;
    }
    if (AreaVariant[0] != 1) {
        if ((id & 0xFFFF) == 0x17) {
            id = 0x19;
        }
    }
    s0->flags = id | 0xE00;
    t = id & 0xFFFF;
    if (t == 0x7F) {
        s0->w08 = (u32)(uptr)WeaponGlowState;
    } else if (t < 0x40) {
        s0->w08 = (u32)(uptr)ParticleEmitterState;
    } else {
        s0->w08 = (u32)(uptr)SmokeEmitterState;
    }
    blk = (ParticleEmitterObj *)P32_GET(s0->obj);
    blk->x = pos[0];
    blk->y = pos[1];
    blk->desc = id;
    (blk->z = pos[2]);
    InsertSlotAtFront(P32_GET(EffectSlotList[0]), s0);
    return s0;
}

// 0x800CCA98
/* Particle update, spark shower: the first frame sets grey 0x80, flags 1 and 4 and random velocities (x, z in -63..64, y 40..103);
 * later frames lower the y speed by 10 (down to -0x78), fade the colour by 2 and jitter the four corner positions by -15..16 each
 * frame. Returns 1. */
u32 ParticleSparkShower(Particle *p)
{
    u32 f = p->flags;
    u32 i;

    if (!(f & 4)) {
        p->flags = f | 1;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->velX = (GetRandomNumber() & 0x7F) - 0x3F;
        p->velY = (GetRandomNumber() & 0x3F) + 0x28;
        p->velZ = (GetRandomNumber() & 0x7F) - 0x3F;
        p->flags = p->flags | 4;
        return 1;
    }
    p->velY = (u16)p->velY - 0xA;
    if (p->velY < -0x78) {
        p->velY = -0x78;
    }
    p->r = p->r - 2;
    p->b = p->b - 2;
    p->g = p->g - 2;
    for (i = 0; (i & 0xFFFF) < 4; i++) {
        p->vx[i & 0xFFFF] = p->vx[i & 0xFFFF] + (GetRandomNumber() & 0x1F) + 0xFFF1;
        p->vy[i & 0xFFFF] = p->vy[i & 0xFFFF] + (GetRandomNumber() & 0x1F) + 0xFFF1;
        p->vz[i & 0xFFFF] = p->vz[i & 0xFFFF] + (GetRandomNumber() & 0x1F) + 0xFFF1;
    }
    return 1;
}

// 0x800CCBF8
/* Particle update, rising wisp: the first frame sets grey 0x80 and clears the velocity; later frames re-randomise the x / z velocity
 * (-31..32) at the life values 0xE and 9, lower the y speed by 2 down to -0x1E while the life is at least 0xF, and shift the colour
 * (red -3, green -3, blue +3). Returns 1. */
u32 ParticleRisingWisp(Particle *p)
{
    u32 f = p->flags;
    u32 l;

    if (!(f & 4)) {
        p->flags = f | 1;
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->flags = p->flags | 4;
        return 1;
    }
    l = p->b28;
    if (l == 0xE || l == 9) {
        p->velX = (GetRandomNumber() & 0x3F) - 0x1F;
        p->velY = 0;
        p->velZ = (GetRandomNumber() & 0x3F) - 0x1F;
    }
    if (!(p->b28 < 0xF)) {
        p->velY = (u16)p->velY - 2;
        if (p->velY < -0x1E) {
            p->velY = -0x1E;
        }
    }
    p->r = p->r - 3;
    p->b = p->b + 3;
    p->g = p->g - 3;
    return 1;
}

// 0x800CCD08
/* Particle update: ParticleSparkShower (spark shower) with the x velocity cleared and the colour shifted (red -2, green -2, blue +4).
 * Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerBlue(Particle *p)
{
    u32 r = ParticleSparkShower(p) & 0xFFFF;

    if (r != 0) {
        p->velX = 0;
        p->r = p->r - 2;
        p->b = p->b + 4;
        p->g = p->g - 2;
    }
    return r;
}

// 0x800CCD68
/* Particle update: ParticleSparkShower (spark shower) with its quad folded on the first frame (corner 3 = corner 1, corner 2 = corner 0)
 * and the colour shifted (green +4, blue -2). Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerFolded(Particle *p)
{
    u32 r;

    if (!(p->flags & 4)) {
        ParticleSparkShower(p);
        p->tpage = (u16)p->y;
        p->angY2 = p->angY;
        p->h2 = (u16)p->h;
        (p->z = (u16)p->x);
        p->angZ = p->angX;
        p->w2 = (u16)p->w;
    }
    r = ParticleSparkShower(p) & 0xFFFF;
    if (r != 0) {
        p->g = p->g + 4;
        p->b = p->b - 2;
    }
    return r;
}

// 0x800CCE08
/* State function of a debris cloud object (probably): state 3 goes to state 0x19; every frame the particle list (+0x58) is aged with the
 * function stored in +0x4C (UpdateParticleChain) and drawn as quads (DrawParticleQuads). Returns 0. */
u32 DebrisCloudState(Fsm *f)
{
    QuadObj *o = (QuadObj *)P32_GET(f->obj);

    if (f->state == 3) {
        f->state = 0x19;
    }
    UpdateParticleChain(&o->list, P32_GET(o->fn));
    DrawParticleQuads((Actor *)o, o, NULL, &o->list);
    return 0;
}

// 0x800CCE9C
/* Creates a debris particle (AllocParticle for the actor/list given) from the model face `face` (four vertex indices in halfwords 0..6,
 * flag bit 0 of byte 0xB = triangle): each corner is the vertex (x, y from `xy`, z from `zs`) rotated by the current GTE matrix
 * (ApplyRotMatrix) and stored in the particle's corner tables (+0, +8, +0x10 halfwords); the particle gets flag 0x20, the face halfword
 * 8 as phase and a life of 0x14 + rand & 7. Returns 1, or 0 when no particle is free. */
u32 CreateDebrisParticle(Actor *a, void *list, const ModelFace *face, s16 *xy, u16 *zs)
{
    Particle *p = (Particle *)AllocParticle(a, list);
    s16 sv[4];
    s32 out[4];
    u32 idx;
    u32 k;

    if (p == NULL) {
        return 0;
    }
#define CORNER(n, idxexpr)                                                                                          \
    do {                                                                                                            \
        idx = (idxexpr);                                                                                            \
        sv[2] = zs[idx];                                                                                            \
        sv[0] = xy[idx * 2];                                                                                        \
        sv[1] = xy[idx * 2 + 1];                                                                                    \
        ApplyRotMatrix(sv, out);                                                                                    \
        p->vx[n] = out[0];                                                                                          \
        p->vy[n] = out[1];                                                                                          \
        p->vz[n] = out[2];                                                                                          \
    } while (0)
    CORNER(0, face->idx[1]);
    CORNER(1, face->idx[0]);
    CORNER(2, face->idx[2]);
    if (!(face->shapeFlags & 1)) {
        CORNER(3, face->idx[3]);
    } else {
        p->tpage = (u16)p->y;
        p->angY2 = p->angY;
        p->h2 = (u16)p->h;
    }
#undef CORNER
    k = face->uv;
    p->flags = p->flags | 0x20;
    p->phase = k;
    p->b28 = (GetRandomNumber() & 7) + 0x14;
    return 1;
}

// 0x800CD128
/* Breaks the model record `m` of the actor `a` into debris: creates the cloud object (DebrisCloudState), copies the actor position,
 * stores the particle function `fn` in +0x4C and the model data (word 0xC, or the owner record's word 0x228) in the block, then
 * turns every second face of the face list (model +8; ends at the face with bit 0x80 in byte 0xA) into a particle (CreateDebrisParticle with
 * the rotation matrix of the actor angles at +0x10 loaded into the GTE) and links the object into the list GameSlotList. */
void SpawnDebrisCloud(Actor *a, ModelEntry *m, s16 *xy, u16 *zs, void *fn)
{
    Fsm *slot;
    QuadObj *obj;
    const ModelFace *face;
    MapObj *owner;
    u32 i;
    Matrix mat;

    if (m == NULL) {
        return;
    }
    slot = AllocFileSlot((FileCb)DebrisCloudState, -1);
    if (slot == NULL) {
        return;
    }
    obj = (QuadObj *)P32_GET(slot->obj);
    owner = P32_GET(a->map);
    P32_SET(obj->model, NULL);
    P32_SET(obj->rec, P32_GET(m->unk));
    if (P32_GET(m->unk) == NULL && owner != NULL) {
        P32_SET(obj->model, (QuadTexOwner *)P32_GET(owner->unit));
    }
    obj->x = a->x;
    obj->y = a->y;
    (obj->z = a->z);
    ClearParticleList(&obj->list);
    P32_SET(obj->fn, (u32 (*)(Particle *))fn);
    face = (const ModelFace *)P32_GET(m->data);
    PushMatrix();
    BuildRotationMatrix(&a->rotX, &mat);
    SetRotMatrix(&mat);
    if (!(face->listFlags & 0x80)) {
        i = 0;
        do {
            if (!(i & 1)) {
                CreateDebrisParticle((Actor *)obj, &obj->list, face, xy, zs);
            }
            face++;
            i++;
        } while (!(face->listFlags & 0x80));
    }
    PopMatrix();
    InsertSlotAtFront(P32_GET(GameSlotList), slot);
}

// 0x800CD2A8
/* Breaks the model record `m` into debris with the spark shower particle function (SpawnDebrisCloud with ParticleSparkShower and the model's
 * vertex tables at +0x10 / +0x14). */
void BreakModelIntoDebris(void *a, void *m_)
{
    ModelEntry *m = (ModelEntry *)m_;

    SpawnDebrisCloud((Actor *)a, m, (s16 *)P32_GET(m->verts), (u16 *)P32_GET(m->arr5), (void *)ParticleSparkShower);
}

// 0x800CD2DC
/* Breaks an object into debris by the mode (probably a destruction effect): modes 1, 2, 3, 5 call SpawnDebrisCloud for the model record
 * (+0x3C) with the vertex tables of the object block (+0x20 / +0x5E8) and the particle function ParticleSparkShowerBlue, ParticleSparkShowerFolded, ParticleRisingWisp
 * or ParticleSparkShower; modes 2 and 4 also create two effect emitters 0x4C at 0x200 and 0x400 above the actor. Mode 0 and the modes
 * from 6 on do nothing. */
void BreakObjectIntoDebris(void *a_, void *o_, int mode_)
{
    Actor *a = (Actor *)a_;
    EnemyObj *o = (EnemyObj *)o_;
    u32 mode = mode_ & 0xFFFF;
    MocapObj *blk = (MocapObj *)P32_GET(o->block);
    s32 pos[3];
    void *fn = NULL;

    switch (mode) {
    case 1:
        fn = (void *)ParticleSparkShowerBlue;
        break;
    case 2:
        fn = (void *)ParticleSparkShowerFolded;
        break;
    case 3:
        fn = (void *)ParticleRisingWisp;
        break;
    case 5:
        fn = (void *)ParticleSparkShower;
        break;
    case 4:
        break;
    default:
        return;
    }
    if (mode != 4) {
        SpawnDebrisCloud(a, (ModelEntry *)P32_GET(o->model), blk->vxy, (u16 *)blk->vz, fn);
    }
    if (mode == 2 || mode == 4) {
        pos[0] = a->x;
        pos[1] = a->y + 0x200;
        pos[2] = a->z;
        CreateEffectEmitter(pos, 0x4C);
        pos[1] = pos[1] + 0x200;
        CreateEffectEmitter(pos, 0x4C);
    }
}
