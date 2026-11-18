/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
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
void InitGreyPuff(u8 *p)
{
    u32 ph = FLD16(p, 0x22);

    p[0x18] = 0x80;
    p[0x19] = 0x80;
    p[0x1A] = 0x80;
    FLD16(p, 0) = (GetRandomNumber() & 0xFF) - 0x80;
    FLD16(p, 2) = (GetRandomNumber() & 0xFF) - 0x80;
    p[0x29] = 0x19;
    FLD16(p, 0x10) = 0xC8;
    FLD16(p, 0x12) = 0xC8;
    p[0x28] = 0x14;
    FLD16(p, 4) = 0;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    FLD16(p, 8) = 0;
    FLD16(p, 0xA) = 0;
    FLD16(p, 0xC) = 0;
    FLD16(p, 0x2A) = 2;
    FLD16(p, 0x22) = ph + 1;
}

// 0x800CB828
/* Particle update, fire puff: the first frame initialises the puff (InitGreyPuff) at height -0xC8, texture 0xE, upright angle,
 * random spin, orange colour (0x82, 0x6A, 0x64), life 0x28; every frame it grows by 0xB4 and fades (red -5, green -6, blue -6).
 * Returns 0 when the red is used up, else 1. */
u32 ParticleFirePuff(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 2) = -0xC8;
        p[0x29] = 0xE;
        FLD16(p, 0) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0x400;
        FLD16(p, 0x2A) = (FLD16(p, 0x2A) | 1) & 0xFFFD;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x18] = 0x82;
        p[0x19] = 0x6A;
        p[0x1A] = 0x64;
        p[0x28] = 0x28;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xB4;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xB4;
    r = p[0x18];
    if (r < 6) {
        return 0;
    }
    p[0x18] = r - 5;
    if (!(p[0x19] < 7)) {
        p[0x19] = p[0x19] - 6;
    }
    if (!(p[0x1A] < 7)) {
        p[0x1A] = p[0x1A] - 6;
    }
    return 1;
}

// 0x800CB938
/* Particle update, smoke puff: the first frame initialises the puff and sets the rise speed 0x5A + rand & 0x1F; every frame it
 * grows (0x78 / 0x96), steps the texture on even life values up to 0x1E (then returns 0) and fades all colours by 4. Returns 1. */
u32 ParticleSmokePuff(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x78;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x96;
    if (!(p[0x28] & 1)) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 4;
    p[0x1A] = p[0x1A] - 4;
    p[0x19] = p[0x19] - 4;
    return 1;
}

// 0x800CBA04
/* Particle update, quick puff: the first frame initialises the puff; every frame the texture steps on, the size grows by 0x55 and
 * the colour fades by 8; at texture 0x20 the particle ends (returns 0). Returns 1. */
u32 ParticleQuickPuff(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    p[0x29] = p[0x29] + 1;
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0x55;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0x55;
    if (!(p[0x29] < 0x20)) {
        return 0;
    }
    p[0x18] = p[0x18] - 8;
    p[0x1A] = p[0x1A] - 8;
    p[0x19] = p[0x19] - 8;
    return 1;
}

// 0x800CBAB8
/* Particle update, rising dust: the first frame initialises the puff with rise speed 0x5A + rand & 0x1F, light grey (0xE4) and a
 * random y offset; every frame it grows (0xA0 / 0xC8), steps the texture every fourth life value up to 0x1E (then returns 0) and
 * fades (red -3, green / blue -6). Returns 1. */
u32 ParticleRisingDust(u8 *p)
{
    u32 v;

    if (!(FLD16(p, 0x2A) & 4)) {
        InitGreyPuff(p);
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x1F) + 0x5A;
        p[0x18] = 0xE4;
        p[0x19] = 0xE4;
        p[0x1A] = 0xE4;
        FLD16(p, 2) = FLD16(p, 2) + (GetRandomNumber() & 0xFF) + 0xFF80;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x10) = FLD16(p, 0x10) + 0xA0;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 0xC8;
    if ((p[0x28] & 3) == 0) {
        v = p[0x29];
        if (!(v < 0x1E)) {
            return 0;
        }
        p[0x29] = v + 1;
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] - 6;
    p[0x19] = p[0x19] - 6;
    return 1;
}

// 0x800CBBB4
/* Particle update, expanding ring: the first frame sets colour 0xB4, size 0x24, life 0xC, flags 6 and clears position, angles and
 * velocity; every frame the size grows by 0x19 and the colour fades by 0xE. Returns 1. */
u32 ParticleExpandingRingBase(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xB4;
        p[0x19] = 0xB4;
        p[0x1A] = 0xB4;
        FLD16(p, 0x10) = 0x24;
        FLD16(p, 0x12) = 0x24;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 6;
    } else {
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x19;
        p[0x18] = p[0x18] - 0xE;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x19;
        p[0x1A] = p[0x1A] - 0xE;
        p[0x19] = p[0x19] - 0xE;
    }
    return 1;
}

// 0x800CBC60
/* Particle update: expanding ring with texture 0x13 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex13(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBC84
/* Particle update: expanding ring with texture 0x15 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex15(u8 *p)
{
    p[0x29] = 0x15;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCA8
/* Particle update: expanding ring with texture 0x14 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex14(u8 *p)
{
    p[0x29] = 0x14;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCCC
/* Particle update: expanding ring with texture 0x18 (ParticleExpandingRingBase). */
u32 ParticleExpandingRingTex18(u8 *p)
{
    p[0x29] = 0x18;
    return ParticleExpandingRingBase(p) & 0xFFFF;
}

// 0x800CBCF0
/* Particle update, flicker: the first frame sets colour 0xC8, size 0x80 x 0x40, life 4, flags 4; every frame position and angles are
 * randomised (position +-0x100) and the texture is 0x46 + rand & 3. Returns 1. */
u32 ParticleFlicker(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xC8;
        p[0x19] = 0xC8;
        p[0x1A] = 0xC8;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 4;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 2) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 4) = 0x100 - (GetRandomNumber() & 0x1FF);
    FLD16(p, 8) = GetRandomNumber() & 0xFFF;
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    p[0x29] = (GetRandomNumber() & 3) + 0x46;
    return 1;
}

// 0x800CBDBC
/* Particle update, falling spark: the first frame clears position and angles and sets random velocities (x, z in -16..15, y
 * 80 - rand & 0x3F), size 0x10 x 0x20, texture 0x33, life 0x10; every frame it spins (angle 0xC +0xC8, 8 +0x12C), the y speed drops
 * by 6 down to -0x3B and the colour is life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingSpark(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x50 - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x10) = 0x10;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x33;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0x12C) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x19] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CBF0C
/* Particle update, expanding smoke ring: the first frame sets size 0x66, grey 0x80, life 6, texture 0x51, flags 4 and clears the
 * position, angles and velocity; later frames (flags |= 2) use texture 0xE, grow by 0x15 / 0x20 and fade by 0xC; the angle 0xC is
 * random every frame. Returns 1. */
u32 ParticleSmokeRing(u8 *p)
{
    u32 f = FLD16(p, 0x2A);

    if (!(f & 4)) {
        FLD16(p, 0x10) = 0x66;
        FLD16(p, 0x12) = 0x66;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        p[0x28] = 6;
        p[0x29] = 0x51;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 4;
    } else {
        FLD16(p, 0x2A) = f | 2;
        p[0x29] = 0xE;
        FLD16(p, 0x10) = FLD16(p, 0x10) + 0x15;
        FLD16(p, 0x12) = FLD16(p, 0x12) + 0x20;
        p[0x18] = p[0x18] - 0xC;
        p[0x19] = p[0x19] - 0xC;
        p[0x1A] = p[0x1A] - 0xC;
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 1;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800CC008
/* Particle update, tumbling debris: the first frame gives it a random position (+-0x7F), random velocities (x, z in -32..31, y up to
 * 127), size 0x20 x 0x40, grey 0x50, life 0x40, texture 0x52 and a random spin speed (halfword 6); every frame it spins by
 * that speed and falls (y speed -10 down to -0x63). Returns 1. */
u32 ParticleTumblingDebris(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 2) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 4) = 0x7F - (GetRandomNumber() & 0xFF);
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0x40;
        p[0x29] = 0x52;
        FLD16(p, 0x2A) = 4;
        FLD16(p, 0x20) = s0;
        p[0x18] = 0x50;
        p[0x19] = 0x50;
        p[0x1A] = 0x50;
        FLD16(p, 6) = GetRandomNumber() & 0xFF;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + (s16)FLD16(p, 6) / 2) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 6) + FLD16(p, 8)) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x63)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    }
    return 1;
}

// 0x800CC158
/* Particle update, ring flash (texture 0x13): the first frame sets grey 0xA0, size 0x40, life 0xC, flags 0x206 and clears position,
 * angles and velocity; every frame the colour fades by 8. Returns 1. */
u32 ParticleRingFlashTex13(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x29] = 0x13;
        p[0x18] = 0xA0;
        p[0x19] = 0xA0;
        p[0x1A] = 0xA0;
        FLD16(p, 0x10) = 0x40;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC1F4
/* Particle update, big ring flash: like ParticleRingFlashTex13 with grey 0x80 and size 0x100 (the texture is left to the caller). Returns 1. */
u32 ParticleBigRingFlash(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x28] = 0xC;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 0x206;
    } else {
        p[0x18] = p[0x18] - 8;
        p[0x1A] = p[0x1A] - 8;
        p[0x19] = p[0x19] - 8;
    }
    return 1;
}

// 0x800CC288
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashA(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2AC
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), second entry. */
u32 ParticleBigRingFlashB(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2D0
/* Particle update: big ring flash with texture 0x13 (ParticleBigRingFlash), third entry. */
u32 ParticleBigRingFlashC(u8 *p)
{
    p[0x29] = 0x13;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC2F4
/* Particle update: big ring flash with texture 0x43 (ParticleBigRingFlash). */
u32 ParticleBigRingFlashTex43(u8 *p)
{
    p[0x29] = 0x43;
    return ParticleBigRingFlash(p) & 0xFFFF;
}

// 0x800CC318
/* Particle update, ember: the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F), a random orange-yellow colour
 * (0xF + rand & 0xF, blue 0xA), a random angle, size 0x2A, texture 9, life 0x23; every frame it spins and the y speed drops by 3
 * down to -0x3B. Returns 1. */
u32 ParticleEmber(u8 *p)
{
    s32 s0;
    u32 c;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x3C - (GetRandomNumber() & 0x3F);
        s0 = 0xF - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x20) = s0;
        c = (GetRandomNumber() & 0xF) + 0xF;
        p[0x18] = c;
        p[0x19] = c;
        p[0x1A] = 0xA;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 0x23;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    return 1;
}

// 0x800CC428
/* Particle update, glowing ember: like ParticleEmber but with velocities x, z in -32..31, y up to 127, life 8; every frame it spins
 * and the y speed drops by 3 down to -0x3B; the colour is orange scaled by the remaining life (red 85 / 16, green 45 / 8, blue 15 / 8 of
 * it). Returns 1. */
u32 ParticleGlowingEmber(u8 *p)
{
    s32 s0;
    s32 l;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = ~GetRandomNumber() & 0x7F;
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x20) = s0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x29] = 9;
        p[0x28] = 8;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 3;
    }
    l = p[0x28];
    p[0x18] = (l * 85) >> 4;
    p[0x19] = (l * 45) >> 3;
    p[0x1A] = (l * 15) >> 3;
    return 1;
}

// 0x800CC564
/* Particle update, spinning chip: the first frame clears position and angles and sets random velocities (x, z in -32..31, y up to
 * 100), size 0x20, texture 0x59, life 0x10; every frame it spins (0xC +0x64, 8 +0xC8), the y speed drops by 6 down to -0x3B and
 * the colour is life * 4 plus a random 0..15 / 0..31. Returns 1. */
u32 ParticleSpinningChip(u8 *p)
{
    s32 s0;

    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x1E) = 0x64 - (GetRandomNumber() & 0x7F);
        s0 = 0x1F - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x10) = 0x20;
        FLD16(p, 0x12) = 0x20;
        p[0x28] = 0x10;
        FLD16(p, 0x20) = s0;
        p[0x29] = 0x59;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x64) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if (!((s16)FLD16(p, 0x1E) < -0x3B)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 6;
    }
    p[0x18] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x19] = p[0x28] * 4 + (GetRandomNumber() & 0xF);
    p[0x1A] = p[0x28] * 4 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800CC6A4
/* Particle update, hot ember: the first frame runs ParticleEmber, adds 0x1E to the y speed and picks a red-orange colour (0x64 + rand
 * & 0x3F, blue 0); then it behaves like ParticleEmber. Returns 1. */
u32 ParticleHotEmber(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleEmber(p);
        FLD16(p, 0x1E) = FLD16(p, 0x1E) + 0x1E;
        p[0x18] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x19] = (GetRandomNumber() & 0x3F) + 0x64;
        p[0x1A] = 0;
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
u32 SmokeEmitterState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *e = SmokeEmitterDescriptors + (s16)FLD16(s1, 0x34) * 8;
    u8 *s5 = s1 + 0x58;
    u32 st = FLD16(f, 0x32);
    s32 dist, v;
    u32 cnt, i;
    u8 *p;

    if (st == 0x19) {
        if (FLD32(s1, 0x58) == 0) {
            StopSourceSoundInSlot((const s32 *)s1, e[6], NULL);
            return 2;
        }
    } else {
        if (st == 3) {
            FLD32(s1, 0x38) = (u32)GetTextureOffset(6);
            FLD32(s1, 0x4C) = 0;
            FLD32(s1, 0x3C) = e[4];
            FLD32(s1, 0x40) = 1;
            FLD32(s1, 0x58) = 0;
            FLD32(s1, 0x44) = e[5];
            ClearParticleList(s5);
            FLD16(f, 0x32) = 0x1A;
        }
        if (FLD16(e, 6) != 0) {
            dist = ApproxDistance2D(RenderCameraPosition[0] - FLD32(s2, 0), RenderCameraPosition[2] - FLD32(s2, 8));
            if (FLD32(s1, 0x4C) == 0) {
                if (dist < 0x2600) {
                    PlayEffectSoundAt((const s32 *)s2, FLD16(e, 6));
                    FLD32(s1, 0x4C) = (u32)s2;
                }
            } else if (dist > 0x2800) {
                StopSourceSoundInSlot((const s32 *)s2, e[6], NULL);
                FLD32(s1, 0x4C) = 0;
            }
        }
        v = (s32)FLD32(s1, 0x3C) - 1;
        FLD32(s1, 0x3C) = v;
        if (!(v > 0)) {
            StopAllSourceSounds(s2);
            FLD16(f, 0x32) = 0x19;
        }
        v = (s32)FLD32(s1, 0x40) - 1;
        FLD32(s1, 0x40) = v;
        if (!(v > 0)) {
            s32 k = (s16)(FLD16(s1, 0x34) - 0x4C);

            FLD32(s1, 0x40) = FLD32(s1, 0x44);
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
                p = AllocParticle((Actor *)s2, s5);
                if (p != NULL) {
                    FLD16(p, 0x22) = 0;
                }
            }
        }
    }
    UpdateParticleChain(s5, (u32 (*)(Particle *))FLD32(e, 0));
    DrawParticleChain((Actor *)s2, (void *)FLD32(s1, 0x38), s5);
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
    FileSlot *s0 = AllocFileSlot(NULL, -1);
    u32 id = id_;
    u8 *blk;
    u32 t;

    if (s0 == NULL) {
        return NULL;
    }
    if (AreaVariant[0] != 1) {
        if ((id & 0xFFFF) == 0x17) {
            id = 0x19;
        }
    }
    FLD16(s0, 0x36) = id | 0xE00;
    t = id & 0xFFFF;
    if (t == 0x7F) {
        FLD32(s0, 8) = (u32)WeaponGlowState;
    } else if (t < 0x40) {
        FLD32(s0, 8) = (u32)ParticleEmitterState;
    } else {
        FLD32(s0, 8) = (u32)SmokeEmitterState;
    }
    blk = (u8 *)FLD32(s0, 0x38);
    FLD32(blk, 0) = pos[0];
    FLD32(blk, 4) = pos[1];
    FLD16(blk, 0x34) = id;
    FLD32(blk, 8) = pos[2];
    InsertSlotAtFront(EffectSlotList[0], s0);
    return s0;
}

// 0x800CCA98
/* Particle update, spark shower: the first frame sets grey 0x80, flags 1 and 4 and random velocities (x, z in -63..64, y 40..103);
 * later frames lower the y speed by 10 (down to -0x78), fade the colour by 2 and jitter the four corner positions by -15..16 each
 * frame. Returns 1. */
u32 ParticleSparkShower(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 i;
    u8 *q;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x1E) = (GetRandomNumber() & 0x3F) + 0x28;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x7F) - 0x3F;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    FLD16(p, 0x1E) = FLD16(p, 0x1E) - 0xA;
    if ((s16)FLD16(p, 0x1E) < -0x78) {
        FLD16(p, 0x1E) = -0x78;
    }
    p[0x18] = p[0x18] - 2;
    p[0x1A] = p[0x1A] - 2;
    p[0x19] = p[0x19] - 2;
    for (i = 0; (i & 0xFFFF) < 4; i++) {
        q = p + (i & 0xFFFF) * 2;
        FLD16(q, 0) = FLD16(q, 0) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 8) = FLD16(q, 8) + (GetRandomNumber() & 0x1F) + 0xFFF1;
        FLD16(q, 0x10) = FLD16(q, 0x10) + (GetRandomNumber() & 0x1F) + 0xFFF1;
    }
    return 1;
}

// 0x800CCBF8
/* Particle update, rising wisp: the first frame sets grey 0x80 and clears the velocity; later frames re-randomise the x / z velocity
 * (-31..32) at the life values 0xE and 9, lower the y speed by 2 down to -0x1E while the life is at least 0xF, and shift the colour
 * (red -3, green -3, blue +3). Returns 1. */
u32 ParticleRisingWisp(u8 *p)
{
    u32 f = FLD16(p, 0x2A);
    u32 l;

    if (!(f & 4)) {
        FLD16(p, 0x2A) = f | 1;
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        return 1;
    }
    l = p[0x28];
    if (l == 0xE || l == 9) {
        FLD16(p, 0x1C) = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = (GetRandomNumber() & 0x3F) - 0x1F;
    }
    if (!(p[0x28] < 0xF)) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 2;
        if ((s16)FLD16(p, 0x1E) < -0x1E) {
            FLD16(p, 0x1E) = -0x1E;
        }
    }
    p[0x18] = p[0x18] - 3;
    p[0x1A] = p[0x1A] + 3;
    p[0x19] = p[0x19] - 3;
    return 1;
}

// 0x800CCD08
/* Particle update: ParticleSparkShower (spark shower) with the x velocity cleared and the colour shifted (red -2, green -2, blue +4).
 * Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerBlue(u8 *p)
{
    u32 r = ParticleSparkShower(p) & 0xFFFF;

    if (r != 0) {
        FLD16(p, 0x1C) = 0;
        p[0x18] = p[0x18] - 2;
        p[0x1A] = p[0x1A] + 4;
        p[0x19] = p[0x19] - 2;
    }
    return r;
}

// 0x800CCD68
/* Particle update: ParticleSparkShower (spark shower) with its quad folded on the first frame (corner 3 = corner 1, corner 2 = corner 0)
 * and the colour shifted (green +4, blue -2). Returns the result of ParticleSparkShower. */
u32 ParticleSparkShowerFolded(u8 *p)
{
    u32 r;

    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkShower(p);
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
        FLD16(p, 4) = FLD16(p, 0);
        FLD16(p, 0xC) = FLD16(p, 8);
        FLD16(p, 0x14) = FLD16(p, 0x10);
    }
    r = ParticleSparkShower(p) & 0xFFFF;
    if (r != 0) {
        p[0x19] = p[0x19] + 4;
        p[0x1A] = p[0x1A] - 2;
    }
    return r;
}

// 0x800CCE08
/* State function of a debris cloud object (probably): state 3 goes to state 0x19; every frame the particle list (+0x58) is aged with the
 * function stored in +0x4C (UpdateParticleChain) and drawn as quads (DrawParticleQuads). Returns 0. */
u32 DebrisCloudState(FileSlot *f)
{
    u8 *o = (u8 *)FLD32(f, 0x38);
    u8 *list = o + 0x58;

    if (FLD16(f, 0x32) == 3) {
        FLD16(f, 0x32) = 0x19;
    }
    UpdateParticleChain(list, (u32 (*)(Particle *))FLD32(o, 0x4C));
    DrawParticleQuads((Actor *)o, o, NULL, list);
    return 0;
}

// 0x800CCE9C
/* Creates a debris particle (AllocParticle for the actor/list given) from the model face `face` (four vertex indices in halfwords 0..6,
 * flag bit 0 of byte 0xB = triangle): each corner is the vertex (x, y from `xy`, z from `zs`) rotated by the current GTE matrix
 * (ApplyRotMatrix) and stored in the particle's corner tables (+0, +8, +0x10 halfwords); the particle gets flag 0x20, the face halfword
 * 8 as phase and a life of 0x14 + rand & 7. Returns 1, or 0 when no particle is free. */
u32 CreateDebrisParticle(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs)
{
    u8 *p = (u8 *)AllocParticle(a, list);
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
        FLD16(p, (n) * 2) = out[0];                                                                                 \
        FLD16(p, 8 + (n) * 2) = out[1];                                                                             \
        FLD16(p, 0x10 + (n) * 2) = out[2];                                                                          \
    } while (0)
    CORNER(0, face[1]);
    CORNER(1, face[0]);
    CORNER(2, face[2]);
    if (!(((u8 *)face)[0xB] & 1)) {
        CORNER(3, face[3]);
    } else {
        FLD16(p, 6) = FLD16(p, 2);
        FLD16(p, 0xE) = FLD16(p, 0xA);
        FLD16(p, 0x16) = FLD16(p, 0x12);
    }
#undef CORNER
    k = face[4];
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x20;
    FLD16(p, 0x22) = k;
    p[0x28] = (GetRandomNumber() & 7) + 0x14;
    return 1;
}

// 0x800CD128
/* Breaks the model record `m` of the actor `a` into debris: creates the cloud object (DebrisCloudState), copies the actor position,
 * stores the particle function `fn` in +0x4C and the model data (word 0xC, or the owner record's word 0x228) in the block, then
 * turns every second face of the face list (model +8; ends at the face with bit 0x80 in byte 0xA) into a particle (CreateDebrisParticle with
 * the rotation matrix of the actor angles at +0x10 loaded into the GTE) and links the object into the list GameSlotList. */
void SpawnDebrisCloud(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn)
{
    u8 *a = (u8 *)a_;
    u8 *m = (u8 *)m_;
    FileSlot *slot;
    u8 *obj;
    u8 *s3;
    u8 *face;
    u32 owner;
    u32 i;
    u8 mat[32];

    if (m == NULL) {
        return;
    }
    slot = AllocFileSlot((FileCb)DebrisCloudState, -1);
    if (slot == NULL) {
        return;
    }
    obj = (u8 *)FLD32(slot, 0x38);
    owner = FLD32(a, 0x2C);
    FLD32(obj, 0x50) = 0;
    FLD32(obj, 0x38) = FLD32(m, 0xC);
    s3 = obj + 0x58;
    if (FLD32(m, 0xC) == 0 && owner != 0) {
        FLD32(obj, 0x50) = FLD32((u8 *)owner, 0x228);
    }
    FLD32(obj, 0) = FLD32(a, 0);
    FLD32(obj, 4) = FLD32(a, 4);
    FLD32(obj, 8) = FLD32(a, 8);
    ClearParticleList(s3);
    FLD32(obj, 0x4C) = (u32)fn;
    face = (u8 *)FLD32(m, 8);
    PushMatrix();
    BuildRotationMatrix(a + 0x10, mat);
    SetRotMatrix(mat);
    if (!(face[0xA] & 0x80)) {
        i = 0;
        do {
            if (!(i & 1)) {
                CreateDebrisParticle((Actor *)obj, s3, (u16 *)face, xy, zs);
            }
            face += 0xC;
            i++;
        } while (!(face[0xA] & 0x80));
    }
    PopMatrix();
    InsertSlotAtFront(GameSlotList, slot);
}

// 0x800CD2A8
/* Breaks the model record `m` into debris with the spark shower particle function (SpawnDebrisCloud with ParticleSparkShower and the model's
 * vertex tables at +0x10 / +0x14). */
void BreakModelIntoDebris(void *a, void *m_)
{
    u8 *m = (u8 *)m_;

    SpawnDebrisCloud((Actor *)a, m, (s16 *)FLD32(m, 0x10), (u16 *)FLD32(m, 0x14), (void *)ParticleSparkShower);
}

// 0x800CD2DC
/* Breaks an object into debris by the mode (probably a destruction effect): modes 1, 2, 3, 5 call SpawnDebrisCloud for the model record
 * (+0x3C) with the vertex tables of the object block (+0x20 / +0x5E8) and the particle function ParticleSparkShowerBlue, ParticleSparkShowerFolded, ParticleRisingWisp
 * or ParticleSparkShower; modes 2 and 4 also create two effect emitters 0x4C at 0x200 and 0x400 above the actor. Mode 0 and the modes
 * from 6 on do nothing. */
void BreakObjectIntoDebris(void *a_, void *o_, int mode_)
{
    u8 *a = (u8 *)a_;
    u8 *o = (u8 *)o_;
    u32 mode = mode_ & 0xFFFF;
    u8 *blk = (u8 *)FLD32(o, 0x38);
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
        SpawnDebrisCloud((Actor *)a_, (void *)FLD32(o, 0x3C), (s16 *)(blk + 0x20), (u16 *)(blk + 0x5E8), fn);
    }
    if (mode == 2 || mode == 4) {
        pos[0] = FLD32(a, 0);
        pos[1] = FLD32(a, 4) + 0x200;
        pos[2] = FLD32(a, 8);
        CreateEffectEmitter(pos, 0x4C);
        pos[1] = pos[1] + 0x200;
        CreateEffectEmitter(pos, 0x4C);
    }
}
