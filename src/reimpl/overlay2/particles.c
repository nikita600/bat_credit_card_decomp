/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra --param store-merging-max-size=2 */
/* OVL2 0x800B88B8-0x800B9D00: hypothetical source file overlay2/particles.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/particles.h"
#include "core/unpack.h"

// 0x800B88B8
/* Particle update, grey puff: on the first frame (flag 4 of halfword 0x2A) sets colour 0x8C, a random angle (0xC), size 0x49 and
 * life 0xF; every frame turns by 0x12C, moves with the camera (x, y, z minus MoveStepX / A4 / A8) and darkens by 5.
 * Returns 1 (alive). */
u32 ParticleGreyPuff(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0x8C;
        p->g = 0x8C;
        p->b = 0x8C;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->w = 0x49;
        p->h = 0x49;
        p->b28 = 0xF;
        p->b29 = 7;
        p->flags = p->flags | 4;
    }
    p->angZ = (p->angZ + 0x12C) & 0xFFF;
    p->x = (u16)p->x - MoveStepX;
    p->y = (u16)p->y - MoveStepY;
    p->r = p->r - 5;
    p->g = p->g - 5;
    p->b = p->b - 5;
    (p->z = (u16)p->z - MoveStepZ);
    return 1;
}

// 0x800B89B8
/* Particle update, bright spark: on the first frame sets a random yellowish colour (0xC4.. / 0x80.. + rand & 0x1F), size 0x55
 * and life 0x1F; every frame a random angle, moves with the camera and fades (-6, -4, -4). Returns 1. */
u32 ParticleBrightSpark(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = (GetRandomNumber() & 0x1F) + 0xC4;
        p->g = (GetRandomNumber() & 0x1F) + 0x80;
        p->b = (GetRandomNumber() & 0x1F) + 0x80;
        p->w = 0x55;
        p->h = 0x55;
        p->b28 = 0x1F;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->b29 = 7;
        p->flags = p->flags | 4;
    }
    p->angZ = GetRandomNumber() & 0xFFF;
    p->x = (u16)p->x - MoveStepX;
    p->y = (u16)p->y - MoveStepY;
    p->r = p->r - 6;
    p->g = p->g - 4;
    p->b = p->b - 4;
    (p->z = (u16)p->z - MoveStepZ);
    return 1;
}

// 0x800B8AD0
/* Particle update, flash: the first frame only sets the flags 0xC; later it clears flag 8, darkens (-10, -5, -5) and moves with the
 * camera. Returns 1. */
u32 ParticleFlash(Particle *p)
{
    u32 h = p->flags;

    if (!(h & 4)) {
        p->flags = h | 0xC;
    } else {
        p->flags = h & 0xFFF7;
        p->r = p->r - 10;
        p->b = p->b - 5;
        p->g = p->g - 5;
    }
    p->x = (u16)p->x - MoveStepX;
    p->y = (u16)p->y - MoveStepY;
    (p->z = (u16)p->z - MoveStepZ);
    return 1;
}

// 0x800B8B6C
/* Particle update, shrinking smoke: the first frame only sets flag 4; later it darkens by 2, turns by 0x12C, sets the size from
 * the remaining life (0x20 - byte 0x28) * 16 and drifts with the camera plus a random jitter. Returns 1. */
u32 ParticleShrinkingSmoke(Particle *p)
{
    u32 h = p->flags;

    if (!(h & 4)) {
        p->flags = h | 4;
    } else {
        u32 v;
        int r;

        p->g = p->g - 2;
        p->r = p->r - 2;
        p->angZ = (p->angZ + 0x12C) & 0xFFF;
        p->b = p->b - 2;
        v = (0x20 - p->b28) << 4;
        p->w = v;
        p->h = v;
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        p->x = (u16)p->x - (MoveStepX - r);
        r = GetRandomNumber() & 0x3F;
        p->y = (u16)p->y - (MoveStepY + r);
        r = (GetRandomNumber() & 0x3F) - 0x1F;
        (p->z = (u16)p->z - (MoveStepZ - r));
    }
    return 1;
}

// 0x800B8C64
/* Particle update, glow: the first frame sets size 0x80, life 0xF and grey 0xA0, flags 5; later it sets flag 2, moves with the
 * camera and colours it with life * 8 + rand & 0xF per channel. Returns 1. */
u32 ParticleGlow(Particle *p)
{
    u32 h = p->flags;

    if (!(h & 4)) {
        p->w = 0x80;
        p->h = 0x80;
        p->b28 = 0xF;
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->r = 0xA0;
        p->g = 0xA0;
        p->b = 0xA0;
        p->flags = (p->flags & 0xFFFD) | 5;
    } else {
        u32 s0;

        p->flags = h | 2;
        p->x = (u16)p->x - MoveStepX;
        p->y = (u16)p->y - MoveStepY;
        s0 = p->b28 << 3;
        (p->z = (u16)p->z - MoveStepZ);
        p->r = s0 + (GetRandomNumber() & 0xF);
        p->g = s0 + (GetRandomNumber() & 0xF);
        p->b = s0 + (GetRandomNumber() & 0xF);
    }
    return 1;
}

// 0x800B8D68
/* Tests the 4 byte list for the byte 0x36 of the slot: returns 1 when it is in the list, else 1 only when no entry of the list
 * is free (0xFF), i.e. 0 when a free entry exists... (returns whether the list holds no free entry). */
u32 IsSlotKindListed(u8 *list, FileSlot *s)
{
    u32 key = (u8)s->flags;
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
void InitParticleAngle(Particle *p)
{
    ParticleAngleCounter = (ParticleAngleCounter + 0x100) & 0xFFF;
    p->angZ = ParticleAngleCounter;
    p->velX = 0;
    p->velY = 0;
    p->velZ = 0;
    p->b28 = 0xF;
    p->flags = p->flags | 4;
}

// 0x800B8DF8
/* Particle update, expanding ring: moves with half the camera movement and sets the size to 0x200 / (0x10 - life). */
void ParticleExpandingRing(Particle *p)
{
    int a1 = 0x200 / (0x10 - p->b28);

    p->x = (u16)p->x - (MoveStepX >> 1);
    p->y = (u16)p->y - (MoveStepY >> 1);
    (p->z = (u16)p->z - (MoveStepZ >> 1));
    p->w = a1;
    p->h = a1;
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
/* Clears the counter EffectCounter and the word FocusActor. */
void ResetEffectCounters(void)
{
    ResetEffectCounter();
    FocusActor = 0;
}

// 0x800B8F50
/* Particle update, ring flash (colour variant 1): expands like ParticleExpandingRing; colours: red = life * 14 + rand & 0x1F, green and
 * blue = (life * 14 & 0xFF) / 4 + rand & 0x1F. Returns 1. */
u32 ParticleRingFlash1(Particle *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p->b28 * 7) << 1;
    p->r = s0 + (GetRandomNumber() & 0x1F);
    s0 = (u8)s0 >> 2;
    p->g = s0 + (GetRandomNumber() & 0x1F);
    p->b = s0 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B8FD0
/* Particle update, ring flash (colour variant 2): red and green = quarter of life * 14 + rand & 0x1F, blue = life * 14 + rand &
 * 0x1F. Returns 1. */
u32 ParticleRingFlash2(Particle *p)
{
    u32 s1;
    u32 s0;

    ParticleExpandingRing(p);
    s1 = (p->b28 * 7) << 1;
    s0 = (u8)s1 >> 2;
    p->r = s0 + (GetRandomNumber() & 0x1F);
    p->g = s0 + (GetRandomNumber() & 0x1F);
    p->b = s1 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B905C
/* Particle update, ring flash (colour variant 3): red = half, green = full, blue = quarter of life * 12 plus rand & 0x3F. Returns 1. */
u32 ParticleRingFlash3(Particle *p)
{
    u32 s0;
    u32 s1;

    ParticleExpandingRing(p);
    s0 = (p->b28 * 3) << 2;
    s1 = (u8)s0;
    p->r = (s1 >> 1) + (GetRandomNumber() & 0x3F);
    p->g = s0 + (GetRandomNumber() & 0x3F);
    p->b = (s1 >> 2) + (GetRandomNumber() & 0x3F);
    return 1;
}

// 0x800B90EC
/* Particle update, ring flash (colour variant 4): red and green = life * 14 + rand & 0x1F, blue = quarter of it + rand & 0x1F.
 * Returns 1. */
u32 ParticleRingFlash4(Particle *p)
{
    u32 s0;

    ParticleExpandingRing(p);
    s0 = (p->b28 * 7) << 1;
    p->r = s0 + (GetRandomNumber() & 0x1F);
    p->g = s0 + (GetRandomNumber() & 0x1F);
    p->b = ((u8)s0 >> 2) + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B916C
/* Sets the particle colour ParticleColourR..86 from the three bytes at rgb. */
void SetParticleColour(const u8 *rgb)
{
    ParticleColourR = rgb[0];
    ParticleColourG = rgb[1];
    ParticleColourB = rgb[2];
}

// 0x800B9198
/* Copies the colour ParticleBaseColourR..8A to the particle colour ParticleColourR..86 (the last store is in the following fragment
 * SetColourBlue of the original, which is a mis-split label). */
void CopyParticleColour(void)
{
    ParticleColourR = ParticleBaseColourR;
    ParticleColourG = ParticleBaseColourG;
    ParticleColourB = ParticleBaseColourB;
}

// 0x800B91C0
/* Tail of CopyParticleColour (store of the blue byte); the symbol name is a wrong Ghidra label. */
void SetColourBlue(u8 b)
{
    ParticleColourB = b;
}

// 0x800B91D0
/* Particle update, sparkle: the first frame sets colour (the colour ParticleColourR..86 for flag 0x40, else 0x80, 0xA0, 0xFF), size
 * 0x80, a random angle and life 0xA; every frame turns the angle (by rand with flag 0x40, else 0xC8) and drifts with half the
 * camera movement. Returns 1. */
u32 ParticleSparkle(Particle *p)
{
    if (!(p->flags & 4)) {
        if (p->flags & 0x40) {
            p->r = ParticleColourR;
            p->g = ParticleColourG;
            p->b = ParticleColourB;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x44;
        } else {
            p->r = 0x80;
            p->g = 0xA0;
            p->b = 0xFF;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x43;
        }
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->b28 = 0xA;
        p->flags = p->flags | 4;
    }
    if (p->flags & 0x40) {
        p->angZ = (p->angZ + GetRandomNumber()) & 0xFFF;
    } else {
        p->angZ = (p->angZ + 0xC8) & 0xFFF;
    }
    p->x = (u16)p->x - (MoveStepX >> 1);
    p->y = (u16)p->y - (MoveStepY >> 1);
    (p->z = (u16)p->z - (MoveStepZ >> 1));
    return 1;
}

// 0x800B933C
/* Particle update, burst flash: the first frame sets colour (0xFF, 0x50, 0x50), size 0x200, texture 0x3E, angle 0x400 and life 2;
 * every frame the angle 0xC is randomised. Returns 1. */
u32 ParticleBurstFlash(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0xFF;
        p->g = 0x50;
        p->b = 0x50;
        p->w = 0x200;
        p->h = 0x200;
        p->b29 = 0x3E;
        p->angX = 0x400;
        p->b28 = 2;
        p->flags = p->flags | 4;
    }
    p->angZ = GetRandomNumber() & 0xFFF;
    return 1;
}

// 0x800B93C8
/* Particle update, sparkle with slow drift (like ParticleSparkle, flag 0x40 colour (0x80, 0xC8, 0xFF)); every frame turns the
 * angle and drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSparkleDrift(Particle *p)
{
    if (!(p->flags & 4)) {
        if (p->flags & 0x40) {
            p->r = 0x80;
            p->g = 0xC8;
            p->b = 0xFF;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x44;
        } else {
            p->r = 0x80;
            p->g = 0xA0;
            p->b = 0xFF;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x43;
        }
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->b28 = 0xA;
        p->flags = p->flags | 4;
    }
    if (p->flags & 0x40) {
        p->angZ = (p->angZ + GetRandomNumber()) & 0xFFF;
    } else {
        p->angZ = (p->angZ + 0xC8) & 0xFFF;
    }
    p->x = (u16)p->x - (MoveStepX >> 2);
    p->y = (u16)p->y - (MoveStepY >> 2);
    (p->z = (u16)p->z - (MoveStepZ >> 2));
    return 1;
}

// 0x800B9518
/* Particle update, sparkle with a short life: runs ParticleSparkle and on the first frame sets size 0x80 and life 0x20.
 * Returns 1. */
u32 ParticleSparkleShortLife(Particle *p)
{
    if (!(p->flags & 4)) {
        ParticleSparkle(p);
        p->w = 0x80;
        p->h = 0x80;
        p->b28 = 0x20;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B957C
/* Particle update, sparkle: ParticleSparkle with size 0x200 and life 0x1C on the first frame. Returns 1. */
u32 ParticleSparkleLarge(Particle *p)
{
    if (!(p->flags & 4)) {
        ParticleSparkle(p);
        p->w = 0x200;
        p->h = 0x200;
        p->b28 = 0x1C;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B95E0
/* Particle update, sparkle: ParticleSparkle with size 0x80 and life 0x18 on the first frame. Returns 1. */
u32 ParticleSparkleSmall(Particle *p)
{
    if (!(p->flags & 4)) {
        ParticleSparkle(p);
        p->w = 0x80;
        p->h = 0x80;
        p->b28 = 0x18;
    } else {
        ParticleSparkle(p);
    }
    return 1;
}

// 0x800B9644
/* Particle update, shrinking sparkle (life 7): colour and angle like ParticleSparkleDrift; every frame halves the size, adds 1 and drifts
 * with half the camera movement. Returns 1. */
u32 ParticleShrinkingSparkle(Particle *p)
{
    if (!(p->flags & 4)) {
        if (p->flags & 0x40) {
            p->r = 0x80;
            p->g = 0xC8;
            p->b = 0xFF;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x44;
        } else {
            p->r = 0x80;
            p->g = 0xA0;
            p->b = 0xFF;
            p->w = 0x80;
            p->h = 0x80;
            p->b29 = 0x43;
        }
        p->velX = 0;
        p->velY = 0;
        p->velZ = 0;
        p->angZ = GetRandomNumber() & 0xFFF;
        p->b28 = 7;
        p->flags = p->flags | 4;
    }
    if (p->flags & 0x40) {
        p->angZ = (p->angZ + GetRandomNumber()) & 0xFFF;
    } else {
        p->angZ = (p->angZ + 0xC8) & 0xFFF;
    }
    p->w = (p->w >> 1);
    p->h = (p->h >> 1);
    p->w = (u16)p->w + 1;
    p->h = (u16)p->h + 1;
    p->x = (u16)p->x - (MoveStepX >> 1);
    p->y = (u16)p->y - (MoveStepY >> 1);
    (p->z = (u16)p->z - (MoveStepZ >> 1));
    return 1;
}

// 0x800B97CC
/* Particle update, fading spark: the first frame sets colour (0x80, 0xA0, 0xFF), size 0x80, texture 0x43 and life 0x10; in the
 * last 9 frames the colour fades (red -12, green -16, blue -25); the angle turns by rand. Returns 1. */
u32 ParticleFadingSpark(Particle *p)
{
    if (!(p->flags & 4)) {
        p->r = 0x80;
        p->g = 0xA0;
        p->b = 0xFF;
        p->w = 0x80;
        p->h = 0x80;
        p->b29 = 0x43;
        p->b28 = 0x10;
        p->flags = p->flags | 4;
    }
    if (p->b28 < 0xA) {
        p->r = p->r - 0xC;
        p->b = p->b - 0x19;
        p->g = p->g - 0x10;
    }
    p->angZ = (p->angZ + GetRandomNumber()) & 0xFFF;
    return 1;
}

// 0x800B9898
/* Particle update, falling ember (life 0x10): the first frame sets random velocities (x, z in -16..15, y 60 - rand & 0x3F),
 * a random angle, size 0x1A and texture 6; every frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 4
 * (down to -39) and the colour is life * 3 / life * 4 / life * 3 plus rand & 0x1F. Returns 1. */
u32 ParticleFallingEmber(Particle *p)
{
    s32 t;

    if (!(p->flags & 4)) {
        t = 0xF;
        p->velX = t - (GetRandomNumber() & 0x1F);
        p->velY = 0x3C - (GetRandomNumber() & 0x3F);
        p->velZ = t - (GetRandomNumber() & 0x1F);
        p->angZ = GetRandomNumber() & 0xFFF;
        p->w = 0x1A;
        p->h = 0x1A;
        p->b28 = 0x10;
        p->b29 = 6;
        p->flags = 4;
    }
    p->angZ = (p->angZ + 0x190) & 0xFFF;
    p->angX = (p->angX + 0xC8) & 0xFFF;
    if (p->velY >= -0x27) {
        p->velY = (u16)p->velY - 4;
    }
    p->r = p->b28 * 3 + (GetRandomNumber() & 0x1F);
    p->g = (p->b28 << 2) + (GetRandomNumber() & 0x1F);
    p->b = p->b28 * 3 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B99D0
/* Particle update, large falling ember (life 0x10, size 0x2A, texture 0x33): random velocities in -16..15, random angles; every
 * frame the angle turns by 0x190, the spin by 0xC8, the y velocity drops by 2 (down to -20), the particle follows the camera
 * and the colour is life * 12 / life * 12 / life * 14 plus rand & 0x1F. Returns 1. */
u32 ParticleLargeFallingEmber(Particle *p)
{
    s32 t;

    if (!(p->flags & 4)) {
        t = 0xF;
        p->velX = t - (GetRandomNumber() & 0x1F);
        p->velY = t - (GetRandomNumber() & 0x1F);
        p->velZ = t - (GetRandomNumber() & 0x1F);
        p->angZ = GetRandomNumber() & 0xFFF;
        p->angX = GetRandomNumber() & 0xFFF;
        p->w = 0x2A;
        p->h = 0x2A;
        p->b28 = 0x10;
        p->b29 = 0x33;
        p->flags = p->flags | 4;
    }
    p->angZ = (p->angZ + 0x190) & 0xFFF;
    p->angX = (p->angX + 0xC8) & 0xFFF;
    if (p->velY >= -0x13) {
        p->velY = (u16)p->velY - 2;
    }
    p->x = (u16)p->x - MoveStepX;
    p->y = (u16)p->y - MoveStepY;
    (p->z = (u16)p->z - MoveStepZ);
    p->r = p->b28 * 12 + (GetRandomNumber() & 0x1F);
    p->g = p->b28 * 12 + (GetRandomNumber() & 0x1F);
    p->b = p->b28 * 14 + (GetRandomNumber() & 0x1F);
    return 1;
}

// 0x800B9B68
/* Particle update, animated 4 frame sprite: the first frame sets angles 0x400, size 0x80 x 0x40, life 4, flags 4 and remembers the
 * global frame phase Var(0x0A) in the halfword 0x22; every frame the texture is 0x46 + ((Var(0x0A) + phase) & 3) and the
 * particle follows the camera movement. Returns 1. */
u32 ParticleAnimatedSprite(Particle *p)
{
    if (!(p->flags & 4)) {
        p->angX = 0x400;
        p->angZ = 0x400;
        p->w = 0x80;
        p->h = 0x40;
        p->b28 = 4;
        p->flags = 0;
        p->b29 = GlobalByteTable[VAR_FRAME_AND_3] + 0x46;
        p->flags = p->flags | 4;
        p->phase = GlobalByteTable[VAR_FRAME_AND_3];
    }
    p->b29 = ((GlobalByteTable[VAR_FRAME_AND_3] + (u8)p->phase) & 3) + 0x46;
    p->x = (u16)p->x - MoveStepX;
    p->y = (u16)p->y - MoveStepY;
    (p->z = (u16)p->z - MoveStepZ);
    return 1;
}

// 0x800B9C3C
/* Particle update: only sets the "initialised" flag 4 on the first frame. Returns 1. */
u32 ParticleInitOnly(Particle *p)
{
    if (!(p->flags & 4)) {
        p->flags = p->flags | 4;
    }
    return 1;
}

// 0x800B9C60
/* Particle update, spinning white sprite: the first frame sets size 0x100, texture 1, white colour and flags 6; every frame the
 * angle turns by 0x80 and the particle drifts with a quarter of the camera movement. Returns 1. */
u32 ParticleSpinningSprite(Particle *p)
{
    if (!(p->flags & 4)) {
        p->w = 0x100;
        p->h = 0x100;
        p->b29 = 1;
        p->r = 0xFF;
        p->g = 0xFF;
        p->b = 0xFF;
        p->flags = p->flags | 6;
    }
    p->angZ = p->angZ + 0x80;
    p->x = (u16)p->x - (MoveStepX >> 2);
    p->y = (u16)p->y - (MoveStepY >> 2);
    (p->z = (u16)p->z - (MoveStepZ >> 2));
    return 1;
}
