/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B88B8-0x800B9D00: hypothetical source file overlay2/particles.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/particles.h"
#include "core/unpack.h"

// 0x800B88B8
/* Particle update, grey puff: on the first frame (flag 4 of halfword 0x2A) sets colour 0x8C, a random angle (0xC), size 0x49 and
 * life 0xF; every frame turns by 0x12C, moves with the camera (x, y, z minus MoveStepX / A4 / A8) and darkens by 5.
 * Returns 1 (alive). */
u32 ParticleGreyPuff(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x8C;
        p[0x19] = 0x8C;
        p[0x1A] = 0x8C;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x49;
        FLD16(p, 0x12) = 0x49;
        p[0x28] = 0xF;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x12C) & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    p[0x18] = p[0x18] - 5;
    p[0x19] = p[0x19] - 5;
    p[0x1A] = p[0x1A] - 5;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B89B8
/* Particle update, bright spark: on the first frame sets a random yellowish colour (0xC4.. / 0x80.. + rand & 0x1F), size 0x55
 * and life 0x1F; every frame a random angle, moves with the camera and fades (-6, -4, -4). Returns 1. */
u32 ParticleBrightSpark(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = (GetRandomNumber() & 0x1F) + 0xC4;
        p[0x19] = (GetRandomNumber() & 0x1F) + 0x80;
        p[0x1A] = (GetRandomNumber() & 0x1F) + 0x80;
        FLD16(p, 0x10) = 0x55;
        FLD16(p, 0x12) = 0x55;
        p[0x28] = 0x1F;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x29] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    p[0x18] = p[0x18] - 6;
    p[0x19] = p[0x19] - 4;
    p[0x1A] = p[0x1A] - 4;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B8AD0
/* Particle update, flash: the first frame only sets the flags 0xC; later it clears flag 8, darkens (-10, -5, -5) and moves with the
 * camera. Returns 1. */
u32 ParticleFlash(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x2A) = h | 0xC;
    } else {
        FLD16(p, 0x2A) = h & 0xFFF7;
        p[0x18] = p[0x18] - 10;
        p[0x1A] = p[0x1A] - 5;
        p[0x19] = p[0x19] - 5;
    }
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B8B6C
/* Particle update, shrinking smoke: the first frame only sets flag 4; later it darkens by 2, turns by 0x12C, sets the size from
 * the remaining life (0x20 - byte 0x28) * 16 and drifts with the camera plus a random jitter. Returns 1. */
u32 ParticleShrinkingSmoke(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x2A) = h | 4;
    } else {
        u32 v;
        int r;

        p[0x19] = p[0x19] - 2;
        p[0x18] = p[0x18] - 2;
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x12C) & 0xFFF;
        p[0x1A] = p[0x1A] - 2;
        v = (0x20 - p[0x28]) << 4;
        FLD16(p, 0x10) = v;
        FLD16(p, 0x12) = v;
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 0) = FLD16(p, 0) - (MoveStepX - r);
        r = GetRandomNumber() & 0x3F;
        FLD16(p, 2) = FLD16(p, 2) - (MoveStepY + r);
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ - r);
    }
    return 1;
}

// 0x800B8C64
/* Particle update, glow: the first frame sets size 0x80, life 0xF and grey 0xA0, flags 5; later it sets flag 2, moves with the
 * camera and colours it with life * 8 + rand & 0xF per channel. Returns 1. */
u32 ParticleGlow(u8 *p)
{
    u32 h = FLD16(p, 0x2A);

    if (!(h & 4)) {
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0xF;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        p[0x18] = 0xA0;
        p[0x19] = 0xA0;
        p[0x1A] = 0xA0;
        FLD16(p, 0x2A) = (FLD16(p, 0x2A) & 0xFFFD) | 5;
    } else {
        u32 s0;

        FLD16(p, 0x2A) = h | 2;
        FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
        FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
        s0 = p[0x28] << 3;
        FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
        p[0x18] = s0 + (GetRandomNumber() & 0xF);
        p[0x19] = s0 + (GetRandomNumber() & 0xF);
        p[0x1A] = s0 + (GetRandomNumber() & 0xF);
    }
    return 1;
}

// 0x800B8D68
/* Tests the 4 byte list for the byte 0x36 of the slot: returns 1 when it is in the list, else 1 only when no entry of the list
 * is free (0xFF), i.e. 0 when a free entry exists... (returns whether the list holds no free entry). */
u32 IsSlotKindListed(u8 *list, FileSlot *s)
{
    u32 key = *((u8 *)s + 0x36);
    u32 free = 0;
    u8 *p;

    for (p = list; p < list + 4; p++) {
        if (*p == key) {
            return 1;
        }
        if (*p == 0xFF) {
            free++;
        }
    }
    return free == 0;
}

// 0x800B8DB4
/* Particle set-up: takes the next angle of the running counter ParticleAngleCounter (+0x100, 12 bit), clears the offsets, life 0xF, flag 4. */
void InitParticleAngle(u8 *p)
{
    ParticleAngleCounter = (ParticleAngleCounter + 0x100) & 0xFFF;
    FLD16(p, 0xC) = ParticleAngleCounter;
    FLD16(p, 0x1C) = 0;
    FLD16(p, 0x1E) = 0;
    FLD16(p, 0x20) = 0;
    p[0x28] = 0xF;
    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
}

// 0x800B8DF8
/* Particle update, expanding ring: moves with half the camera movement and sets the size to 0x200 / (0x10 - life). */
void ParticleExpandingRing(u8 *p)
{
    int a1 = 0x200 / (0x10 - p[0x28]);

    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    FLD16(p, 0x10) = a1;
    FLD16(p, 0x12) = a1;
}

// 0x800B8E88
/* Clears the counter EffectCounter. */
void ResetEffectCounter(void)
{
    EffectCounter = 0;
}

// 0x800B8E98
/* Returns the counter EffectCounter. */
s16 GetEffectCounter(void)
{
    return EffectCounter;
}

// 0x800B8EA8
/* Counts EffectCounter up when it is below 2 and returns 1, else returns 0. */
u32 TryIncrementEffectCounter(void)
{
    if ((s16)GetEffectCounter() < 2) {
        EffectCounter = EffectCounter + 1;
        return 1;
    }
    return 0;
}

// 0x800B8EFC
/* Counts EffectCounter down while it is positive. */
void DecrementEffectCounter(void)
{
    if ((s16)EffectCounter > 0) {
        EffectCounter = EffectCounter - 1;
    }
}

// 0x800B8F28
/* Clears the counter EffectCounter and the word D_800D15B8. */
void ResetEffectCounters(void)
{
    ResetEffectCounter();
    D_800D15B8 = 0;
}

// 0x800B8F50
/* Particle update, ring flash (colour variant 1): expands like ParticleExpandingRing; colours: red = life * 14 + rand & 0x1F, green and
 * blue = (life * 14 & 0xFF) / 4 + rand & 0x1F. Returns 1. */
u32 ParticleRingFlash1(u8 *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    s0 = (u8)s0 >> 2;
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = s0 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B8FD0
/* Particle update, ring flash (colour variant 2): red and green = quarter of life * 14 + rand & 0x1F, blue = life * 14 + rand &
 * 0x1F. Returns 1. */
u32 ParticleRingFlash2(u8 *p)
{
    u32 s1, s0;

    ParticleExpandingRing(p);
    s1 = (p[0x28] * 7) << 1;
    s0 = (u8)s1 >> 2;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = s1 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B905C
/* Particle update, ring flash (colour variant 3): red = half, green = full, blue = quarter of life * 12 plus rand & 0x3F. Returns 1. */
u32 ParticleRingFlash3(u8 *p)
{
    u32 s0, s1;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 3) << 2;
    s1 = (u8)s0;
    p[0x18] = (s1 >> 1) + (GetRandomNumber() & 0x3F);
    p[0x19] = s0 + (GetRandomNumber() & 0x3F);
    p[0x1A] = (s1 >> 2) + (GetRandomNumber() & 0x3F);
    return 1;
}

// 0x800B90EC
/* Particle update, ring flash (colour variant 4): red and green = life * 14 + rand & 0x1F, blue = quarter of it + rand & 0x1F.
 * Returns 1. */
u32 ParticleRingFlash4(u8 *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p[0x28] * 7) << 1;
    p[0x18] = s0 + (GetRandomNumber() & 0x1F);
    p[0x19] = s0 + (GetRandomNumber() & 0x1F);
    p[0x1A] = ((u8)s0 >> 2) + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B916C
/* Sets the particle colour D_800D1B84..86 from the three bytes at rgb. */
void SetParticleColour(const u8 *rgb)
{
    D_800D1B84 = rgb[0];
    D_800D1B85 = rgb[1];
    D_800D1B86 = rgb[2];
}

// 0x800B9198
/* Copies the colour D_800D1B88..8A to the particle colour D_800D1B84..86 (the last store is in the following fragment
 * SetColourBlue of the original, which is a mis-split label). */
void CopyParticleColour(void)
{
    D_800D1B84 = D_800D1B88;
    D_800D1B85 = D_800D1B89;
    D_800D1B86 = D_800D1B8A;
}

// 0x800B91C0
/* Tail of CopyParticleColour (store of the blue byte); the symbol name is a wrong Ghidra label. */
void SetColourBlue(u8 b)
{
    D_800D1B86 = b;
}

// 0x800B91D0
/* Particle update, sparkle: the first frame sets colour (the colour D_800D1B84..86 for flag 0x40, else 0x80, 0xA0, 0xFF), size
 * 0x80, a random angle and life 0xA; every frame turns the angle (by rand with flag 0x40, else 0xC8) and drifts with half the
 * camera movement. Returns 1. */
u32 ParticleSparkle(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = D_800D1B84;
            p[0x19] = D_800D1B85;
            p[0x1A] = D_800D1B86;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x44;
        } else {
            p[0x18] = 0x80;
            p[0x19] = 0xA0;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x43;
        }
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 0xA;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    return 1;
}

// 0x800B933C
/* Particle update, burst flash: the first frame sets colour (0xFF, 0x50, 0x50), size 0x200, texture 0x3E, angle 0x400 and life 2;
 * every frame the angle 0xC is randomised. Returns 1. */
u32 ParticleBurstFlash(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0xFF;
        p[0x19] = 0x50;
        p[0x1A] = 0x50;
        FLD16(p, 0x10) = 0x200;
        FLD16(p, 0x12) = 0x200;
        p[0x29] = 0x3E;
        FLD16(p, 8) = 0x400;
        p[0x28] = 2;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800B93C8
/* Particle update, sparkle with slow drift (like ParticleSparkle, flag 0x40 colour (0x80, 0xC8, 0xFF)); every frame turns the
 * angle and drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSparkleDrift(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = 0x80;
            p[0x19] = 0xC8;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x44;
        } else {
            p[0x18] = 0x80;
            p[0x19] = 0xA0;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x43;
        }
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 0xA;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 2);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 2);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 2);
    return 1;
}

// 0x800B9518
/* Particle update, sparkle with a short life: runs ParticleSparkle and on the first frame sets size 0x80 and life 0x20.
 * Returns 1. */
u32 ParticleSparkleShortLife(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0x20;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B957C
/* Particle update, sparkle: ParticleSparkle with size 0x200 and life 0x1C on the first frame. Returns 1. */
u32 ParticleSparkleLarge(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x200;
        FLD16(p, 0x12) = 0x200;
        p[0x28] = 0x1C;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B95E0
/* Particle update, sparkle: ParticleSparkle with size 0x80 and life 0x18 on the first frame. Returns 1. */
u32 ParticleSparkleSmall(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        ParticleSparkle(p);
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x28] = 0x18;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B9644
/* Particle update, shrinking sparkle (life 7): colour and angle like ParticleSparkleDrift; every frame halves the size, adds 1 and drifts
 * with half the camera movement. Returns 1. */
u32 ParticleShrinkingSparkle(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        if (FLD16(p, 0x2A) & 0x40) {
            p[0x18] = 0x80;
            p[0x19] = 0xC8;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x44;
        } else {
            p[0x18] = 0x80;
            p[0x19] = 0xA0;
            p[0x1A] = 0xFF;
            FLD16(p, 0x10) = 0x80;
            FLD16(p, 0x12) = 0x80;
            p[0x29] = 0x43;
        }
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        p[0x28] = 7;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (FLD16(p, 0x2A) & 0x40) {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    } else {
        FLD16(p, 0xC) = (FLD16(p, 0xC) + 0xC8) & 0xFFF;
    }
    FLD16(p, 0x10) = ((s16)FLD16(p, 0x10) >> 1);
    FLD16(p, 0x12) = ((s16)FLD16(p, 0x12) >> 1);
    FLD16(p, 0x10) = FLD16(p, 0x10) + 1;
    FLD16(p, 0x12) = FLD16(p, 0x12) + 1;
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 1);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 1);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 1);
    return 1;
}

// 0x800B97CC
/* Particle update, fading spark: the first frame sets colour (0x80, 0xA0, 0xFF), size 0x80, texture 0x43 and life 0x10; in the
 * last 9 frames the colour fades (red -12, green -16, blue -25); the angle turns by rand. Returns 1. */
u32 ParticleFadingSpark(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        p[0x18] = 0x80;
        p[0x19] = 0xA0;
        p[0x1A] = 0xFF;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x80;
        p[0x29] = 0x43;
        p[0x28] = 0x10;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    if (p[0x28] < 0xA) {
        p[0x18] = p[0x18] - 0xC;
        p[0x1A] = p[0x1A] - 0x19;
        p[0x19] = p[0x19] - 0x10;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + GetRandomNumber()) & 0xFFF;
    return 1;
}

// 0x800B9898
/* Particle update, falling ember (life 0x10): the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F),
 * a random angle, size 0x1A and texture 6; every frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 4
 * (down to -39) and the colour is life * 3 / life * 4 / life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingEmber(u8 *p)
{
    s32 t;

    if (!(FLD16(p, 0x2A) & 4)) {
        t = 0xF;
        FLD16(p, 0x1C) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = 0x3C - (GetRandomNumber() & 0x3F);
        FLD16(p, 0x20) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x1A;
        FLD16(p, 0x12) = 0x1A;
        p[0x28] = 0x10;
        p[0x29] = 6;
        FLD16(p, 0x2A) = 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if ((s16)FLD16(p, 0x1E) >= -0x27) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 4;
    }
    p[0x18] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    p[0x19] = (p[0x28] << 2) + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B99D0
/* Particle update, large falling ember (life 0x10, size 0x2A, texture 0x33): random velocities in -16..15, random angles; every
 * frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 2 (down to -20), the particle follows the camera
 * and the colour is life * 12 / life * 12 / life * 14 plus rand & 0x1F. Returns 1. */
u32 ParticleLargeFallingEmber(u8 *p)
{
    s32 t;

    if (!(FLD16(p, 0x2A) & 4)) {
        t = 0xF;
        FLD16(p, 0x1C) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x1E) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0x20) = t - (GetRandomNumber() & 0x1F);
        FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
        FLD16(p, 8) = GetRandomNumber() & 0xFFF;
        FLD16(p, 0x10) = 0x2A;
        FLD16(p, 0x12) = 0x2A;
        p[0x28] = 0x10;
        p[0x29] = 0x33;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    FLD16(p, 0xC) = (FLD16(p, 0xC) + 0x190) & 0xFFF;
    FLD16(p, 8) = (FLD16(p, 8) + 0xC8) & 0xFFF;
    if ((s16)FLD16(p, 0x1E) >= -0x13) {
        FLD16(p, 0x1E) = FLD16(p, 0x1E) - 2;
    }
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    p[0x18] = p[0x28] * 12 + (GetRandomNumber() & 0x1F);
    p[0x19] = p[0x28] * 12 + (GetRandomNumber() & 0x1F);
    p[0x1A] = p[0x28] * 14 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B9B68
/* Particle update, animated 4 frame sprite: the first frame sets angles 0x400, size 0x80 x 0x40, life 4, flags 4 and remembers the
 * global frame phase D_800D28AA in the halfword 0x22; every frame the texture is 0x46 + ((D_800D28AA + phase) & 3) and the
 * particle follows the camera movement. Returns 1. */
u32 ParticleAnimatedSprite(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 8) = 0x400;
        FLD16(p, 0xC) = 0x400;
        FLD16(p, 0x10) = 0x80;
        FLD16(p, 0x12) = 0x40;
        p[0x28] = 4;
        FLD16(p, 0x2A) = 0;
        p[0x29] = D_800D28AA + 0x46;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
        FLD16(p, 0x22) = D_800D28AA;
    }
    p[0x29] = ((D_800D28AA + p[0x22]) & 3) + 0x46;
    FLD16(p, 0) = FLD16(p, 0) - MoveStepX;
    FLD16(p, 2) = FLD16(p, 2) - MoveStepY;
    FLD16(p, 4) = FLD16(p, 4) - MoveStepZ;
    return 1;
}

// 0x800B9C3C
/* Particle update: only sets the "initialised" flag 4 on the first frame. Returns 1. */
u32 ParticleInitOnly(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    return 1;
}

// 0x800B9C60
/* Particle update, spinning white sprite: the first frame sets size 0x100, texture 1, white colour and flags 6; every frame the
 * angle turns by 0x80 and the particle drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSpinningSprite(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x29] = 1;
        p[0x18] = 0xFF;
        p[0x19] = 0xFF;
        p[0x1A] = 0xFF;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 6;
    }
    FLD16(p, 0xC) = FLD16(p, 0xC) + 0x80;
    FLD16(p, 0) = FLD16(p, 0) - (MoveStepX >> 2);
    FLD16(p, 2) = FLD16(p, 2) - (MoveStepY >> 2);
    FLD16(p, 4) = FLD16(p, 4) - (MoveStepZ >> 2);
    return 1;
}
