/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B9D00-0x800BE5E0: hypothetical source file overlay2/actorfx.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/actorfx.h"
#include "core/mapquery.h"
#include "core/prims.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/boss_ai.h"
#include "overlay2/cameras.h"
#include "overlay2/enemies2.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/objhelp.h"
#include "overlay2/particlepool.h"
#include "overlay2/particles.h"
#include "overlay2/pickups.h"
#include "overlay2/player.h"
#include "overlay2/weaponfx.h"

// 0x800B9D00
/* Allocates a particle of the actor particle list (AllocParticle, arguments passed through) and initialises it: colour grey 0x80,
 * position, angles and velocities zero, flags 2. Returns the particle (NULL when none is free). */
u8 *AllocActorParticle(Actor *a, void *list)
{
    u8 *p = (u8 *)AllocParticle(a, list);

    if (p != NULL) {
        p[0x18] = 0x80;
        p[0x19] = 0x80;
        p[0x1A] = 0x80;
        FLD16(p, 0) = 0;
        FLD16(p, 2) = 0;
        FLD16(p, 4) = 0;
        FLD16(p, 8) = 0;
        FLD16(p, 0xA) = 0;
        FLD16(p, 0xC) = 0;
        FLD16(p, 0x1C) = 0;
        FLD16(p, 0x1E) = 0;
        FLD16(p, 0x20) = 0;
        FLD16(p, 0x2A) = 2;
    }
    return p;
}

// 0x800B9D68
/* Draws an actor particle list (probably): without a texture asks for the unknown offset of texture page 6, lets
 * UpdateParticleChain run the particle function of the descriptor behind desc+0x44, draws the particles (DrawParticleChain) and clears
 * the camera movement MoveStepX..A8. */
void DrawActorParticles(Actor *a, void *tex, void *list, u8 *desc)
{
    if (tex == NULL) {
        tex = GetTextureOffset(6);
    }
    UpdateParticleChain(list, *(u32 (**)(Particle *))((u8 *)FLD32(desc, 0x44) + 8));
    DrawParticleChain(a, tex, list);
    MoveStepX = 0;
    MoveStepY = 0;
    MoveStepZ = 0;
}

// 0x800B9DFC
/* State function of a thrown projectile / spark object (probably): states 3 -> 0x1B (flight, timer 0x28), 0x1B counts the timer
 * D_3E down while the velocity halfwords 0x1C / 0x18 settle to zero, then 0x1F (hit result handling through MoveActorOfSlot and
 * ApplyHitRecord; hitting the player's object sets the stun timer 0x90 to 0xC8 unless in the cutscene modes) and finally returns 2
 * from state 0x1F when the particle list is empty. Draws the particle list with DrawActorParticles. Returns 0 (running) or 2 (done). */
u32 ThrownProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s2 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    s32 v;

    if (st == 0x1B) {
        goto timer;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        goto start;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) != 0) {
            goto draw;
        }
        return 2;
    }
    goto draw;

start:
    FLD16(s1, 0x3E) = 0x28;
    FLD16(f, 0x32) = 0x1B;
    ClearParticleList(s4);
timer:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
    }
    v = (s16)FLD16(s0, 0x1C);
    if (v != 0) {
        if (v < 0) {
            FLD16(s0, 0x1C) = v + 1;
            if ((s16)(v + 1) > 0) {
                FLD16(s0, 0x1C) = 0;
            }
        } else {
            FLD16(s0, 0x1C) = v - 1;
            if ((s16)(v - 1) < 0) {
                FLD16(s0, 0x1C) = 0;
            }
        }
    }
    v = (s16)FLD16(s0, 0x18);
    if (v != 0) {
        if (v < 0) {
            FLD16(s0, 0x18) = v + 1;
            if ((s16)(v + 1) > 0) {
                FLD16(s0, 0x18) = 0;
            }
        } else {
            FLD16(s0, 0x18) = v - 1;
            if ((s16)(v - 1) < 0) {
                FLD16(s0, 0x18) = 0;
            }
        }
    }
    if ((s16)FLD16(s1, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    AllocActorParticle((Actor *)s0, s4);
    AllocActorParticle((Actor *)s0, s4);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s0, s2);
        if ((void *)out.f08 == (void *)CurrentScene[0]) {
            s2 = (u8 *)FLD32(out.f08, 0x38);
            if (D_800D2927 == 0 && (EffectModeBits[0] & 3) != 1) {
                if (FLD16(s2, 0x90) == 0) {
                    CreatePlayerGlow();
                }
                FLD16(s2, 0x90) = 0xC8;
            }
        }
        FLD16(f, 0x32) = 0x1F;
    }
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
draw:
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BA058
/* Homing steering for a projectile (probably): finds the target position of the slot s (player object field 0x68 for class
 * 0x100, field 0x38 of the block for class 0x500; position at +0x1178), builds the direction p -> target scaled to length 204
 * (largest component), clamps the correction against the current velocity (halfwords 0x18..0x1C) to +-16 per axis, adds it and
 * clamps the velocity to +-0xCC. p is the position (3 words). */
void SteerHomingProjectile(u8 *p, FileSlot *s)
{
    s32 d[3];
    s32 t[3];
    s32 q[3];
    s32 m, ax, ay, az, k;
    u8 *rec;
    s32 c;

    switch (FLD16(s, 0x36) & 0xFF00) {
    case 0x100:
        rec = (u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x68);
        break;
    case 0x500:
        rec = (u8 *)FLD32((u8 *)FLD32(s, 0x38), 0x38);
        break;
    default:
        return;
    }
    d[0] = (s32)FLD32(rec, 0x1178) - (s32)FLD32(p, 0);
    d[1] = (s32)FLD32(rec, 0x117C) - (s32)FLD32(p, 4);
    d[2] = (s32)FLD32(rec, 0x1180) - (s32)FLD32(p, 8);

    ax = d[0] < 0 ? -d[0] : d[0];
    ay = d[1];
    if (ay < 0 ? -ay >= ax : ay >= ax) {
        m = d[1];
    } else {
        m = d[0];
    }
    if (m < 0) {
        m = -m;
    }
    az = d[2];
    if (az < 0 ? -az >= m : az >= m) {
        m = az;
    } else {
        ax = d[0] < 0 ? -d[0] : d[0];
        ay = d[1];
        if (ay < 0 ? -ay >= ax : ay >= ax) {
            m = d[1];
        } else {
            m = d[0];
        }
    }
    if (m < 0) {
        m = -m;
    }
    if (m == 0) {
        return;
    }
    for (k = 0; k < 3; k++) {
        t[k] = (s32)FLD32(p, k * 4) + d[k] * 204 / m;
    }
    q[0] = (s32)FLD32(p, 0) + (s16)FLD16(p, 0x18);
    q[1] = (s32)FLD32(p, 4) + (s16)FLD16(p, 0x1A);
    q[2] = (s32)FLD32(p, 8) + (s16)FLD16(p, 0x1C);
    for (k = 0; k < 3; k++) {
        c = t[k] - q[k];
        if (c > 16) {
            c = 16;
        } else if (c < -16) {
            c = -16;
        }
        FLD16(p, 0x18 + k * 2) = FLD16(p, 0x18 + k * 2) + c;
    }
    for (k = 0; k < 3; k++) {
        c = (s16)FLD16(p, 0x18 + k * 2);
        if (c < -0xCC) {
            c = -0xCC;
        } else if (c > 0xCC) {
            c = 0xCC;
        }
        FLD16(p, 0x18 + k * 2) = c;
    }
}

// 0x800BA4CC
/* Calls AddStatusEffect (step 1) for the id x with the flag word and the counter byte block (+0x28 / +0x38) of the player record
 * (field 0x64 of the current scene object block). */
void AddPlayerStatusEffect(s16 x)
{
    u8 *rec = (u8 *)FLD32((u8 *)CurrentScene[0]->field38, 0x64);

    AddStatusEffect(1, x, (u32 *)(rec + 0x28), rec + 0x38);
}

// 0x800BA50C
/* State function of a homing missile object (probably): state 3 sets the colour bytes 0x4C..0x4F (0xFE/0xFF by the player's
 * flag 0x40), starts the particle list and pushes the lifetime 0x14; state 0x1B counts the lifetime down (-> 0x1F), steers to the
 * target found by FindTargetForObject (SteerHomingProjectile) or to the player and detonates within a distance of 0x200 of him; it moves with
 * MoveActorOfSlot, leaves a trail particle, and on a hit reacts by the hit object class (0x500 enemy object list, 0x300 / 0x900
 * blocks hit with ApplyHit, otherwise a wall: reflects half of the speed, snaps to the floor / ceiling with GetMessageOffset /
 * GetMessageTargetHeight). State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 HomingMissileState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s2;
    u8 *fp = s2 + 0x48;
    u8 *s6 = (u8 *)FLD32(s2, 0x44);
    u8 *s3 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s4 = s3;
    u16 flagB = (FLD16(s6, 0xC) >> 9) & 1;
    u16 s7 = (FLD16(f, 0x36) & 0xFF00) == 0x1200;
    u8 *s5;
    u16 hit, tmp;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    s32 t, cur, r;
    u32 i;

    if (st == 0x1B) {
        goto life;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        goto start;
    }
    if (st == 0x1F) {
        goto finish;
    }
    goto draw;

start:
    FLD16(f, 0x32) = 0x1B;
    s2[0x4C] = (FLD32(s3, 0x58) & 0x40) ? 0xFE : 0xFF;
    s2[0x4D] = 0xFF;
    s2[0x4E] = 0xFF;
    s2[0x4F] = 0xFF;
    ClearParticleList(fp);
    if (s7) {
        CreateOrbitingSparks(s0);
        FLD16(s2, 0x3E) = 0;
    }
    FLD32(f, 0xC + FLD16(f, 0x30) * 4) = 0x14;
    FLD16(f, 0x30) = FLD16(f, 0x30) + 1;
life:
    tmp = FLD16(f, 0x30);
    FLD16(f, 0x30) = tmp - 1;
    t = (s32)FLD32(f, 0xC + (u16)(tmp - 1) * 4);
    if (t > 0) {
        t = t - 1;
    }
    FLD16(f, 0x30) = tmp;
    FLD32(f, 0xC + (u16)(tmp - 1) * 4) = t;
    if (t <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
    if (s2[0x4C] == 0xFE) {
        s5 = NULL;
    } else {
        s5 = (u8 *)FindTargetForObject(s0, 0, s2 + 0x4C, 0x2800);
    }
    if (s5 != NULL) {
        SteerHomingProjectile(s0, (FileSlot *)s5);
    } else {
        if (FLD16(s2, 0x3E) != 0) {
            SteerHomingProjectile(s0, (FileSlot *)CurrentScene[0]);
            if (ApproxDistanceXZ(s4, s0) < 0x200) {
                AddPlayerStatusEffect((u8)FLD16(f, 0x36));
                FLD16(f, 0x32) = 0x1F;
                FLD16(s3, 0x20) = (s16)FLD16(s0, 0x18) / 5;
                FLD16(s3, 0x24) = (s16)FLD16(s0, 0x1C) / 5;
                goto draw;
            }
        }
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    if (MoveStepX != 0 && MoveStepZ != 0) {
        FLD16(s2, 0x50) = (FLD16(s2, 0x50) + 0x12C) & 0xFFF;
        tmp = FLD16(f, 0x30);
        FLD32(f, 0xC + (u16)(tmp - 1) * 4) = 0x14;
    }
    a = AllocActorParticle((Actor *)s0, fp);
    if (a != NULL) {
        FLD16(a, 8) = 0x3EC;
        FLD16(a, 0xA) = 0;
        a[0x29] = s6[0x12];
        FLD16(a, 0xC) = FLD16(s2, 0x50);
    }
    if (out.h0 != 0) {
        u16 bounce = 0;
        u16 mark = 0;

        FLD16(s2, 0x3E) = 1;
        if (out.f08 != NULL) {
            switch (FLD16(out.f08, 0x36) & 0xFF00) {
            case 0x500:
                if (IsSlotKindListed(s2 + 0x4C, (FileSlot *)out.f08) == 0) {
                    ApplyHitRecord((u32 *)&out, f, s0, s6);
                    mark = 1;
                    if (!s7 || flagB == 0) {
                        FLD16(f, 0x32) = 0x1F;
                    }
                }
                break;
            case 0x300:
            case 0x900:
                ApplyHitRecord((u32 *)&out, f, s0, s6);
                ApplyHit((FileSlot *)out.f08, f, 0xF, 5);
                mark = 1;
                bounce = 1;
                break;
            default:
                break;
            }
        } else if (out.f14 != 0) {
            ApplyHitRecord((u32 *)&out, f, s0, s6);
            mark = 1;
            bounce = 1;
        }
        if (bounce) {
            FLD16(s0, 0x18) = -(s16)FLD16(s0, 0x18) >> 1;
            FLD16(s0, 0x1C) = -(s16)FLD16(s0, 0x1C) >> 1;
        }
        if (mark) {
            for (i = 0; i < 4; i++) {
                if (s2[0x4C + i] == 0xFF) {
                    s2[0x4C + i] = (u8)FLD16(s5, 0x36);
                    break;
                }
            }
        }
        if (out.h0 == 3) {
            cur = (s32)FLD32(s0, 4);
            r = MsgOffset3((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
            if (!(cur < r)) {
                FLD32(s0, 4) = r - 0x20;
                FLD16(s0, 0x1A) = -0x80;
            }
        }
        if (out.h0 == 2) {
            cur = (s32)FLD32(s0, 4);
            r = GetMessageTargetHeight((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
            if (!(r < cur)) {
                FLD32(s0, 4) = r + 0x20;
                FLD16(s0, 0x1A) = 0x80;
            }
        }
    }
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
    goto draw;

finish:
    if (FLD32(s2, 0x48) == 0) {
        if (s7) {
            EndOrbitingSparks(s2);
        }
        StopAllSourceSounds(s2);
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, fp, s2);
    return 0;
}

// 0x800BAA8C
/* State function of a simple projectile object (probably): state 3 starts the particle list (and CreateOrbitingSparks for class
 * 0x1200); the object moves with MoveActorOfSlot and leaves a trail particle; a hit sets state 0x1F; when the descriptor has an
 * effect id (halfword 0x10) the effect is spawned (StartModelEffectThunk). State 0x1F waits for the particle list to run out and
 * returns 2. Returns 0 (running) or 2 (done). */
u32 SimpleProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s4 = (u8 *)FLD32(s1, 0x44);
    u8 *s3 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 id;

    if (st == 0x1B) {
        goto move;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s3);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto move;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            StopAllSourceSounds(s1);
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s1);
            }
            return 2;
        }
    }
    goto draw;

move:
    MoveActorOfSlot(f, (Actor *)s2, &out);
    AllocActorParticle((Actor *)s2, s3);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s2, s4);
        FLD16(f, 0x32) = 0x1F;
    }
    id = FLD16(s4, 0x10);
    if (id != 0) {
        StartModelEffectThunk((u32)s1, s2, id, 0);
        goto draw;
    }
draw:
    DrawActorParticles((Actor *)s2, NULL, s3, s1);
    return 0;
}

// 0x800BAC00
/* State function of a rotating three particle burst (probably): state 3 starts the particle list; every frame the angle (halfword
 * 0x3E) grows by 0x12C and three particles are emitted on a circle (120 degrees apart, radius angle / 16 up to 0x100) with
 * colour (0xC8, 0x50, 0x50); the object moves with MoveActorOfSlot and a hit ends it (state 0x1F, StopAllSourceSounds). State 0x1F waits
 * for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SparkBurstState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s6 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    s32 i, ang, rad;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s4);
        FLD16(s1, 0x3E) = 0;
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s1);
            }
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s1, 0x3E) = FLD16(s1, 0x3E) + 0x12C;
    for (i = 0; i < 3; i++) {
        a = AllocActorParticle((Actor *)s2, s4);
        if (a != NULL) {
            s32 w = (s16)FLD16(s1, 0x3E);

            ang = (((i << 12) / 3) + w) & 0xFFF;
            rad = w < 0x1000 ? w >> 4 : 0x100;
            FLD16(a, 0) = (rad * SineTable[ang]) >> 12;
            a[0x18] = 0xC8;
            a[0x19] = 0x50;
            a[0x1A] = 0x50;
            a[0x29] = 0x45;
            FLD16(a, 0x10) = 0x2A;
            FLD16(a, 0x12) = 0x2A;
            a[0x28] = 0xF;
            FLD16(a, 4) = (rad * SineTable[(ang + 0x400) & 0xFFF]) >> 12;
        }
    }
    MoveActorOfSlot(f, (Actor *)s2, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s2, s6);
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s2);
    }
    FLD16(s2, 0x20) = 0;
    FLD16(s2, 0x22) = 0;
    FLD16(s2, 0x24) = 0;
draw:
    DrawActorParticles((Actor *)s2, NULL, s4, s1);
    return 0;
}

// 0x800BAE50
/* State function of the player's energy aura / charge effect (probably): state 3 starts the particle list, sets the player's
 * flags 0x8200 and calls StartActorAnimation for the player record (id 2); every frame the timer D_40 counts and, while the player
 * flag 0x8000 stays set (cleared on the pad mask), two particle pairs per frame are emitted at the player's hand positions
 * (+0x1118 / +0x1128): a small textured one (texture 0x20 + phase) and a growing glow; the effect follows the player position.
 * When the flag is gone it ends (state 0x1F, StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2.
 * Returns 0 (running) or 2 (done). */
u32 PlayerChargeAuraState(FileSlot *f)
{
    u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s3;
    u8 *s5 = s3 + 0x48;
    u8 *rec = (u8 *)FLD32(pl, 0x68);
    u32 st = FLD16(f, 0x32);
    s16 v[3];
    u8 *a1;
    u8 *p;
    s32 i, d;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s5);
        FLD16(f, 0x32) = 0x1B;
        FLD32(pl, 0x58) = FLD32(pl, 0x58) | 0x8200;
        StartActorAnimation(rec, 2);
        FLD16(s3, 0x20) = 0;
        FLD16(s3, 0x22) = 0;
        FLD16(s3, 0x24) = 0;
        FLD16(s3, 0x3E) = 0x14;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s3, 0x40) = FLD16(s3, 0x40) + 1;
    if ((s16)FLD16(s3, 0x3E) > 0) {
        FLD16(s3, 0x3E) = FLD16(s3, 0x3E) - 1;
    } else if (PadHeldState[0] & D_80082B60) {
        FLD32(pl, 0x58) = FLD32(pl, 0x58) & 0xFFFF7FFF;
    }
    if (!(FLD32(pl, 0x58) & 0x8000)) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s1);
    }
    FLD32(s1, 0) = FLD32(pl, 0);
    FLD32(s1, 4) = FLD32(pl, 4);
    FLD32(s1, 8) = FLD32(pl, 8);
    for (i = 0; i < 2; i++) {
        a1 = i == 0 ? rec + 0x1118 : rec + 0x1128;
        v[0] = FLD32(a1, 0) - FLD32(s1, 0);
        v[1] = FLD32(a1, 4) - FLD32(s1, 4) - 0x100;
        v[2] = FLD32(a1, 8) - FLD32(s1, 8);
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            FLD16(p, 0) = v[0];
            FLD16(p, 2) = v[1];
            FLD16(p, 4) = v[2];
            p[0x28] = 2;
            FLD16(p, 0x10) = 0x40;
            FLD16(p, 0x12) = 0x100;
            FLD16(p, 0xC) = 0x800;
            p[0x29] = ((s3[0x40] + (i << 2)) & 7) + 0x20;
        }
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            FLD16(p, 0) = v[0];
            FLD16(p, 2) = v[1];
            p[0x28] = 0x20;
            d = 0x200;
            FLD16(p, 0x10) = d / p[0x28];
            FLD16(p, 0x12) = d / p[0x28];
            p[0x29] = 2;
            FLD16(p, 4) = v[2];
            FLD16(p, 0xC) = GetRandomNumber() & 0xFFF;
            p[0x18] = 0x50;
            p[0x19] = 0x50;
            p[0x1A] = 0x50;
        }
    }
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, s3);
    return 0;
}

// 0x800BB1A0
/* State function of a seeking projectile (probably): runs for 0xFB frames (then state 0x1F, StopAllSourceSounds); the descriptor id
 * (halfword 0x10, 0x77..0x7A) selects a target class for FindTargetForObject (0x78 -> 4, 0x77 -> 3, 0x79 -> 1, 0x7A -> 2, else 0)
 * and a found target steers the object (SteerHomingProjectile); id 0x79 without target slows down by 16 per axis and drops a
 * PlayEffectSound13 effect every 16 frames once stopped. Leaves a trail particle (InitParticleAngle), moves with MoveActorOfSlot, a hit sets
 * state 0x1F, turns the model to the velocity (ratan2) and spawns the effect with the descriptor id. State 0x1F clears
 * D_800D15B8, waits for the list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SeekingProjectileState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s2;
    u8 *s4 = (u8 *)FLD32(s2, 0x44);
    u8 *s5 = s2 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *a;
    u32 kind;
    void *tgt;
    s32 v;
    s32 k;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s5);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s2);
        }
        FLD16(s2, 0x3E) = 0;
        goto run;
    }
    if (st == 0x1F) {
        if (D_800D15B8 == (u32)s2) {
            D_800D15B8 = 0;
        }
        if (FLD32(s2, 0x48) == 0) {
            if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s2);
            }
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s2, 0x3E) = FLD16(s2, 0x3E) + 1;
    if ((s16)FLD16(s2, 0x3E) >= 0xFB) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s1);
    }
    switch (FLD16(s4, 0x10)) {
    case 0x78:
        kind = 4;
        break;
    case 0x77:
        kind = 3;
        break;
    case 0x79:
        kind = 1;
        break;
    case 0x7A:
        kind = 2;
        break;
    default:
        kind = 0;
        break;
    }
    tgt = FindTargetForObject(s1, kind, NULL, 0x2800);
    if (tgt != NULL) {
        SteerHomingProjectile(s1, (FileSlot *)tgt);
    } else if (FLD16(s4, 0x10) == 0x79) {
        for (k = 0; k < 3; k++) {
            v = (s16)FLD16(s1, 0x18 + k * 2);
            if (v < 0) {
                FLD16(s1, 0x18 + k * 2) = -v < 0x11 ? 0 : v + 0x10;
            }
        }
        for (k = 0; k < 3; k++) {
            v = (s16)FLD16(s1, 0x18 + k * 2);
            if (v > 0) {
                FLD16(s1, 0x18 + k * 2) = v < 0x11 ? 0 : v - 0x10;
            }
        }
        if ((FLD16(s2, 0x3E) & 0xF) == 0 && FLD32(s1, 0x18) == 0 && (s16)FLD16(s1, 0x1C) == 0) {
            PlayEffectSound13(s1, 0);
        }
    }
    DrawFlareAtWorldPos(s1, 0x1000);
    a = AllocActorParticle((Actor *)s1, s5);
    if (a != NULL) {
        InitParticleAngle(a);
        a[0x29] = s4[0x12];
    }
    MoveActorOfSlot(f, (Actor *)s1, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s1, s4);
        FLD16(f, 0x32) = 0x1F;
    }
    FLD16(s1, 0x20) = 0;
    FLD16(s1, 0x22) = 0;
    FLD16(s1, 0x24) = 0;
    FLD16(s1, 0x12) = ratan2((s16)FLD16(s1, 0x18), (s16)FLD16(s1, 0x1C)) & 0xFFF;
    FLD16(s1, 0x10) = 0;
    FLD16(s1, 0x14) = 0;
    StartModelEffectThunk((u32)s2, s1, FLD16(s4, 0x10), 0);
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, s2);
    return 0;
}

// 0x800BB554
/* State function of a falling / sinking lightning-like object (probably): runs for 0x51 frames (then state 0x1F); with the
 * descriptor flag 0x80 it is a falling object attached to the helper GetBossObject position (SetBossCounter / SetBossValue raise
 * and lower the global marker; it sinks by its y speed and lands within 0x200 above the ground (GetMessageVerticalOffset) or hits the ceiling
 * GetMessageOffset), otherwise it moves with MoveActorOfSlot and a hit ends it (MarkObjectHitByExplosion for an obstacle). Draws a light
 * (DrawShadowQuad, colour from the height above the ground) and two particles (flag 0x40, 0xC0 on odd frame pairs). State 0x1F
 * stops the object, runs one more move for descriptor byte 0x16 on level 0x11, waits for the list to run out (DecrementEffectCounter /
 * CopyParticleColour) and returns 2. Returns 0 (running) or 2 (done). */
u32 LightningState(FileSlot *f)
{
    u8 *s2 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s2;
    u8 *s3 = (u8 *)FLD32(s2, 0x44);
    u8 *s6 = s2 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    s32 gy, gc, t;
    s32 vec[5];
    u8 col[4];
    u8 *p;
    u8 *v1;
    u16 old;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        FLD16(s2, 0x3E) = 0;
        ClearParticleList(s6);
        goto run;
    }
    if (st == 0x1F) {
        goto finish;
    }
    goto draw;

run:
    FLD16(s2, 0x3E) = FLD16(s2, 0x3E) + 1;
    if ((s16)FLD16(s2, 0x3E) >= 0x51) {
        FLD16(f, 0x32) = 0x1F;
        if (FLD16(s3, 0xC) & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
    }
    if (FLD16(s3, 0xC) & 0x80) {
        FLD32(s0, 4) = FLD32(s0, 4) + (s16)FLD16(s0, 0x1A);
        MoveStepY = (s16)FLD16(s0, 0x1A);
        RegisterActorInCell2((Actor *)s0, 0);
    } else {
        MoveActorOfSlot(f, (Actor *)s0, &out);
    }
    gc = GetMessageVerticalOffset((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
    gy = MsgOffset3((const u8 *)FLD32(s0, 0x30), FLD32(s0, 0), FLD32(s0, 8));
    vec[0] = FLD32(s0, 0);
    vec[2] = FLD32(s0, 8);
    t = (((gy - (s32)FLD32(s0, 4)) * 255) / (gy - gc)) & 0xFF;
    col[0] = (t * 100) / 255;
    col[1] = (t * 100) / 255;
    col[2] = (t * 180) / 255;
    DrawShadowQuad(s0, vec, 0x1E0, col);
    AllocActorParticle((Actor *)s0, s6);
    p = AllocActorParticle((Actor *)s0, s6);
    if (p != NULL) {
        old = FLD16(p, 0x2A);
        FLD16(p, 0x2A) = old | 0x40;
        if (FLD16(s2, 0x3E) & 2) {
            FLD16(p, 0x2A) = old | 0xC0;
        }
    }
    if (FLD16(s3, 0xC) & 0x80) {
        v1 = GetBossObject();
        if (v1 != NULL) {
            FLD32(s0, 0) = FLD32(v1, 0);
            FLD32(s0, 8) = FLD32(v1, 8);
        }
        if ((s32)FLD32(s0, 4) < gc + 0x200) {
            if (v1 == NULL) {
                D_800D29AC = D_800D29AC | 0x80000000;
                FLD16(f, 0x32) = 0x1F;
                goto draw;
            }
            if ((s16)FLD16(s0, 0x1A) >= 0) {
                goto draw;
            }
            FLD16(s0, 0x1A) = -(s16)FLD16(s0, 0x1A);
            SetBossValue((s16)FLD16(s0, 0x1A));
            goto draw;
        }
        if ((s32)FLD32(s0, 4) < gy) {
            goto draw;
        }
        SetBossCounter(1);
        FLD16(f, 0x32) = 0x1F;
        SetBossValue(0);
        goto draw;
    }
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s0, s3);
        FLD16(f, 0x32) = 0x1F;
        if (out.f08 != NULL) {
            MarkObjectHitByExplosion(out.f08);
        }
    }
    goto draw;

finish:
    FLD16(s2, 0x18) = 0;
    FLD16(s2, 0x1A) = 0;
    FLD16(s2, 0x1C) = 0;
    if (CurrentLevelNumber[0] == 0x11 && (s16)FLD16(s3, 0x16) != 0) {
        MoveActorOfSlot(f, (Actor *)s2, &out);
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, s2, s3);
            if (out.f08 != NULL) {
                MarkObjectHitByExplosion(out.f08);
            }
        }
    }
    if (FLD32(s6, 0) == 0) {
        DecrementEffectCounter();
        CopyParticleColour();
        if (FLD16(s3, 0xC) & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, s6, s2);
    return 0;
}

// 0x800BB9E4
/* State function of a short lived projectile (probably): state 3 starts the particle list with one particle; every frame it
 * counts (0x51 frames, then state 0x1F), moves with MoveActorOfSlot and on a hit reacts (ApplyHitRecord; hit type 7 sets the
 * player's flag 0x200000) and ends (state 0x1F); without a hit the first particle's life is reset to 4. State 0x1F waits for the
 * list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 ShortLivedProjectileState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = s1;
    u8 *s4 = (u8 *)FLD32(s1, 0x44);
    u8 *s2 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u8 *pl;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        FLD16(f, 0x32) = 0x1B;
        ClearParticleList(s2);
        AllocActorParticle((Actor *)s1, s2);
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    FLD16(s1, 0x3E) = FLD16(s1, 0x3E) + 1;
    if ((s16)FLD16(s1, 0x3E) >= 0x51) {
        FLD16(f, 0x32) = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s3, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, s3, s4);
        if (out.h0 == 7) {
            pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
            FLD32(pl, 0x58) = FLD32(pl, 0x58) | 0x200000;
        }
        FLD16(f, 0x32) = 0x1F;
    } else {
        (*(u8 **)s2)[0x28] = 4;
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s2, s1);
    return 0;
}

// 0x800BBB64
/* Plays the effect 0x27 for the object p (PlaySoundWithPitchSpread) at most once per game tick: when ThrowSoundTick is below the game tick
 * counter RandomTimeStamp it is set to RandomTimeStamp + 15 first. */
void PlayThrowSoundOncePerTick(const s32 *p)
{
    if (ThrowSoundTick < RandomTimeStamp) {
        ThrowSoundTick = RandomTimeStamp + 0xF;
        PlaySoundWithPitchSpread(p, 0x27, 0, 0x32);
    }
}

// 0x800BBBB4
/* Bouncing physics step for a thrown object (probably): gravity -16 on the y speed (down to -0xCA), movement with MoveActorOfSlot
 * (out), then the reaction to the hit type out->h0: with the descriptor flag 2 the object just stops; types 2 and 3 bounce on
 * the ceiling / floor (GetMessageTargetHeight / GetMessageOffset, speeds halved), types 1, 4, 8, 9 on a wall (the x / z cell changed: the
 * speed is reversed and divided by 4), types 5, 6, 10 hit an object (type 10 of class 0x1000 and a visible object stops the
 * object) and types 0, 7 do nothing. When all speeds are below 8 and the object is within 8 of the floor it stops. Plays the
 * hit sound (PlayThrowSoundOncePerTick). Returns 0 (still moving), 1 (came to rest) or 2 (stopped by a hit). */
u32 StepBouncingObject(FileSlot *f, u8 *a, u8 *desc, MoveOut *out)
{
    s32 floor_, ceil_;
    u16 wall = 1;
    u16 cx;
    s32 v;

    v = (s16)FLD16(a, 0x1A);
    if (!(v < -0xCB)) {
        FLD16(a, 0x1A) = v - 0x10;
    }
    MoveActorOfSlot(f, (Actor *)a, out);
    floor_ = GetMessageTargetHeight((const u8 *)FLD32(a, 0x30), FLD32(a, 0), FLD32(a, 8));
    ceil_ = MsgOffset3((const u8 *)FLD32(a, 0x30), FLD32(a, 0), FLD32(a, 8));
    FLD16(a, 0x20) = 0;
    FLD16(a, 0x22) = 0;
    FLD16(a, 0x24) = 0;
    if (out->h0 == 0) {
        goto rest;
    }
    if (FLD16(desc, 0xC) & 2) {
        goto stop;
    }
    PlayThrowSoundOncePerTick((const s32 *)a);
    wall = 0;
    switch (out->h0) {
    case 0:
    case 7:
        wall = 0;
        break;
    case 1:
    case 4:
    case 8:
    case 9:
        wall = 1;
        break;
    case 2:
        if ((s32)FLD32(a, 4) < floor_) {
            MoveStepY = MoveStepY + (floor_ - (s32)FLD32(a, 4));
            FLD32(a, 4) = floor_;
            FLD16(a, 0x18) = (s16)FLD16(a, 0x18) / 2;
            FLD16(a, 0x1A) = -((s16)FLD16(a, 0x1A) / 2);
            FLD16(a, 0x1C) = (s16)FLD16(a, 0x1C) / 2;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 3:
        if (ceil_ < (s32)FLD32(a, 4)) {
            FLD16(a, 0x1A) = -0x14;
            FLD32(a, 4) = FLD32(a, 4) - 0x14;
            MoveStepY = MoveStepY - 0x14;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 5:
    case 6:
    case 10:
        if (!(FLD16(desc, 0xC) & 4)) {
            wall = 1;
            break;
        }
        if (out->h0 != 10) {
            goto stop;
        }
        if ((FLD16(f, 0x36) & 0xFF00) != 0x1000) {
            goto stop;
        }
        if ((u8)GetObjectVisibility((void *)FLD32((u8 *)out->f08, 0x38)) == 0) {
            wall = 1;
            break;
        }
        FLD16(a, 0x18) = 0;
        goto stop_keep;
    default:
        wall = 0;
        break;
    }
    if (wall) {
        u16 changed = 0;

        if (((s32)(FLD32(a, 0) << 7) >> 16) != ((s32)(out->f0C << 7) >> 16)) {
            FLD16(a, 0x18) = -((s16)FLD16(a, 0x18) / 4);
            changed = 1;
        }
        if (((s32)(FLD32(a, 8) << 7) >> 16) != ((s32)(out->f14 << 7) >> 16)) {
            FLD16(a, 0x1C) = -((s16)FLD16(a, 0x1C) / 4);
            changed = 1;
        }
        if (!changed) {
            FLD16(a, 0x18) = -((s16)FLD16(a, 0x18) / 4);
            FLD16(a, 0x1C) = -((s16)FLD16(a, 0x1C) / 4);
        }
    }
rest:
    {
        s32 ax = (s16)FLD16(a, 0x18);
        s32 ay = (s16)FLD16(a, 0x1A);
        s32 az = (s16)FLD16(a, 0x1C);
        s32 dy = floor_ - (s32)FLD32(a, 4);

        if ((ax < 0 ? -ax : ax) < 8 && (ay < 0 ? -ay : ay) < 8 && (az < 0 ? -az : az) < 8 &&
            (dy < 0 ? -dy : dy) < 8) {
            FLD16(a, 0x18) = 0;
            FLD16(a, 0x1A) = 0;
            FLD16(a, 0x1C) = 0;
            FLD16(a, 0x10) = 0;
            FLD16(a, 0x12) = 0;
            FLD16(a, 0x14) = 0;
            return 1;
        }
        return 0;
    }
stop:
    FLD16(a, 0x18) = 0;
stop_keep:
    FLD16(a, 0x1A) = 0;
    FLD16(a, 0x1C) = 0;
    FLD16(a, 0x10) = 0;
    FLD16(a, 0x12) = 0;
    FLD16(a, 0x14) = 0;
    return 2;
}

// 0x800BBFD0
/* State function of a timed explosion / area damage object (probably): state 3 lifts it by 0x40, calls CreateEffectEmitter with the
 * descriptor halfword 0x1E and sets a countdown (0x78 and state 0x20 for descriptor id 0x6E, else 0xA and state 0x1E). State 0x1E
 * waits for the countdown and then deals the area damage (ApplyAreaDamage with the descriptor damage, flags 0x10; the damage is
 * descriptor byte 0x13 for class 0x1200, else halfword 0xE), then 0x1F (StopAllSourceSounds). State 0x20 deals the damage every 20
 * frames (flags 0x10001001; 0x10001101 for id 0x6E when bit 1 of the player record word 0x30 is set) until the countdown is over.
 * State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 TimedExplosionState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = s0;
    u8 *s1 = (u8 *)FLD32(s0, 0x44);
    u8 *s4 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    u32 t0 = 0;
    s32 n;
    u32 dmg;

    if (st == 0x1E) {
        goto wait;
    }
    if (st < 0x1F) {
        if (st != 3) {
            goto draw;
        }
        FLD32(s0, 4) = FLD32(s0, 4) + 0x40;
        CreateEffectEmitter(s0, FLD16(s1, 0x1E));
        if (FLD16(s1, 0x10) == 0x6E) {
            FLD16(s0, 0x3E) = 0x78;
            FLD16(f, 0x32) = 0x20;
        } else {
            FLD16(s0, 0x3E) = 0xA;
            FLD16(f, 0x32) = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
        goto draw;
    }
    if (st == 0x20) {
        goto repeat;
    }
    goto draw;

wait:
    if ((s16)FLD16(s0, 0x3E) > 0) {
        FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    }
    if (FLD16(s1, 0x10) == 0x9A) {
        t0 = 0x10;
    }
    if ((s16)FLD16(s0, 0x3E) > 0) {
        goto draw;
    }
    dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s1[0x13] : FLD16(s1, 0xE);
    ApplyAreaDamage(f, s3, FLD16(s1, 0x1C), dmg, t0);
    FLD16(f, 0x32) = 0x1F;
    StopAllSourceSounds(s3);
    goto draw;

repeat:
    n = (s16)(FLD16(s0, 0x3E) - 1);
    FLD16(s0, 0x3E) = FLD16(s0, 0x3E) - 1;
    if ((s16)(n % 20) == 0) {
        t0 = 0x10001001;
        if (FLD16(s1, 0x10) == 0x6E) {
            if (FLD32((u8 *)FLD32((u8 *)FLD32((u8 *)CurrentScene[0], 0x38), 0x64), 0x30) & 1) {
                t0 = 0x10001101;
            }
        }
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s1[0x13] : FLD16(s1, 0xE);
        ApplyAreaDamage(f, s3, FLD16(s1, 0x1C), dmg, t0);
    }
    if ((s16)FLD16(s0, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s3);
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s4, s0);
    return 0;
}

// 0x800BC264
/* State function of a ring of sparks (probably): state 3 starts the particle list (FreeParticleChain), lifts the object by 0x40,
 * sets a countdown of 5 and emits 16 particles on a circle (velocity sin / cos * 51 / 4096 in x and z, flag 0x40), plays the effect
 * of the descriptor halfword 0x20; state 0x1E counts the countdown down and then deals the area damage (ApplyAreaDamage, flags 0x10;
 * damage as in TimedExplosionState), then 0x1F (StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2. The particles are
 * drawn with the function ParticleFadingSpark. Returns 0 (running) or 2 (done). */
u32 SparkRingState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s3 = (u8 *)FLD32(s0, 0x44);
    u8 *s5 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    s32 i;
    u8 *p;
    s32 ang;
    s32 v;
    u32 dmg;

    if (st == 0x1E) {
        v = (s16)FLD16(s0, 0x3E);
        if (v > 0) {
            FLD16(s0, 0x3E) = v - 1;
            if ((s16)(v - 1) > 0) {
                goto draw;
            }
        }
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s3[0x13] : FLD16(s3, 0xE);
        ApplyAreaDamage(f, s0, FLD16(s3, 0x1C), dmg, 0x10);
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s0);
        goto draw;
    }
    if (st < 0x1F) {
        if (st == 3) {
            FreeParticleChain(s5);
            FLD16(s0, 0x3E) = 5;
            FLD32(s0, 4) = FLD32(s0, 4) + 0x40;
            for (i = 0; i < 0x10; i++) {
                p = AllocActorParticle((Actor *)s0, s5);
                if (p != NULL) {
                    ang = (s16)(i << 16 >> 8);
                    FLD16(p, 0x2A) = FLD16(p, 0x2A) | 0x40;
                    FLD16(p, 0x1C) = (SineTable[ang & 0xFFF] * 51) >> 12;
                    FLD16(p, 0x1E) = 0;
                    FLD16(p, 0x20) = (SineTable[(ang + 0x400) & 0xFFF] * 51) >> 12;
                }
            }
            PlaySoundWithPitchSpread((const s32 *)s0, FLD16(s3, 0x20), 0, 0x32);
            FLD16(f, 0x32) = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
    }
draw:
    UpdateParticleChain(s5, (u32 (*)(Particle *))ParticleFadingSpark);
    DrawParticleChain((Actor *)s0, GetTextureOffset(6), s5);
    return 0;
}

// 0x800BC48C
/* Particle update, random coloured speck: the first frame sets size 0x100 and texture 0x3F; every frame the colour is random:
 * red 0xB4 + rand & 0x3F, green and blue rand & 0x3F. Returns 1. */
u32 ParticleRandomSpeck(u8 *p)
{
    if (!(FLD16(p, 0x2A) & 4)) {
        FLD16(p, 0x10) = 0x100;
        FLD16(p, 0x12) = 0x100;
        p[0x29] = 0x3F;
        FLD16(p, 0x2A) = FLD16(p, 0x2A) | 4;
    }
    p[0x18] = (GetRandomNumber() & 0x3F) + 0xB4;
    p[0x19] = GetRandomNumber() & 0x3F;
    p[0x1A] = GetRandomNumber() & 0x3F;
    return 1;
}

// 0x800BC510
/* State function of a spiralling spark emitter (probably): state 3 starts the particle list and sets a countdown of 0x12C; every
 * frame it emits one particle on a double spiral (velocities from the wave table by the countdown, life 0x10), counts down, deals
 * area damage every 10 frames (ApplyAreaDamage, flags 0x30001100; damage as in TimedExplosionState) and ends at state 0x1F. Spawns the
 * effect of the descriptor id (StartModelEffectThunk) and draws the particles with ParticleRandomSpeck. State 0x1F waits for the list to run
 * out and returns 2. Returns 0 (running) or 2 (done). */
u32 SpiralSparkEmitterState(FileSlot *f)
{
    u8 *s0 = (u8 *)FLD32(f, 0x38);
    u8 *s1 = s0;
    u8 *s3 = (u8 *)FLD32(s0, 0x44);
    u8 *s4 = s0 + 0x48;
    u32 st = FLD16(f, 0x32);
    u8 *p;
    s32 n, v;
    u32 dmg;

    if (st == 0x1E) {
        goto run;
    }
    if (st < 0x1F) {
        if (st != 3) {
            goto tail;
        }
        ClearParticleList(s4);
        FLD16(s0, 0x3E) = 0x12C;
        FLD16(f, 0x32) = 0x1E;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s0, 0x48) == 0) {
            return 2;
        }
    }
    goto tail;

run:
    p = AllocActorParticle((Actor *)s0, s4);
    if (p != NULL) {
        n = (s16)FLD16(s1, 0x3E);
        FLD16(p, 0x1C) = (SineTable[((n * 760) & 0x1FF8) >> 1] * 19) >> 10;
        FLD16(p, 0x1E) = 0x4C;
        p[0x28] = 0x10;
        FLD16(p, 0x2A) = 2;
        n = (s16)FLD16(s1, 0x3E);
        FLD16(p, 0x20) = (SineTable[(n * 380 + 0x400) & 0xFFF] * 19) >> 10;
    }
    v = (s16)FLD16(s1, 0x3E);
    if (v > 0) {
        FLD16(s1, 0x3E) = v - 1;
    }
    n = (s16)FLD16(s1, 0x3E);
    if (n % 10 == 0) {
        dmg = (FLD16(f, 0x36) & 0xFF00) == 0x1200 ? s3[0x13] : FLD16(s3, 0xE);
        ApplyAreaDamage(f, s0, FLD16(s3, 0x1C), dmg, 0x30001100);
    }
    if ((s16)FLD16(s1, 0x3E) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
tail:
    StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    UpdateParticleChain(s4, (u32 (*)(Particle *))ParticleRandomSpeck);
    DrawParticleChain((Actor *)s0, GetTextureOffset(6), s4);
    return 0;
}

// 0x800BC780
/* State function of a draining beam towards the player (probably): state 3 (only while the player flag 4 is set) puts the object
 * at the player's target, a bit in front (3/8 of the wave table at the target angle), costs the target record 10 points
 * (halfword 0x24; at 10 or less it ends at once) and starts the countdown 0x50 + rand & 0x1F, state 0x1B looks for a visible
 * object within 0x200 in the list VisibleObjectList (then countdown 1). Each frame it spins (angles +0x40 / +0x4A / +0x5E), counts down
 * and then deals damage (ApplyAreaDamage, flags 0x100) with the effect CreateEffectEmitter, state 0x1F; it spawns the descriptor effect
 * every frame (StartModelEffectThunk). State 0x1F waits for the list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 DrainBeamState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s2 = s1;
    u8 *s5 = (u8 *)FLD32(s1, 0x44);
    u8 *s6 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    u8 *s3, *s0, *node, *lst, *rec;
    s32 hp, n, ang, sv;
    s32 ang2;

    if (st == 0x1B) {
        goto scan;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto generic;
        }
        goto start;
    }
    if (st == 0x1D) {
        goto generic;
    }
    if (st == 0x1F) {
        if (FLD32(s1, 0x48) == 0) {
            return 2;
        }
    }
    goto generic;

start:
    ClearParticleList(s6);
    s3 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    if (!(FLD32(s3, 0x58) & 4)) {
        return 2;
    }
    s0 = (u8 *)FLD32((u8 *)FLD32(s3, 0x4C), 0x38);
    FLD16(s1, 0x3E) = (GetRandomNumber() & 0x1F) + 0x50;
    ang = FLD16(s0, 0x12);
    FLD16(s1, 0x18) = 0;
    FLD16(s1, 0x1A) = 0;
    FLD16(s1, 0x1C) = 0;
    FLD32(s1, 0) = FLD32(s0, 0);
    FLD32(s1, 4) = FLD32(s0, 4);
    FLD32(s1, 8) = FLD32(s0, 8);
    sv = SineTable[ang & 0xFFF];
    ang2 = (s16)ang + 0x400;
    FLD32(s1, 0) = FLD32(s1, 0) - ((sv * 3) >> 3);
    sv = SineTable[ang2 & 0xFFF];
    FLD32(s1, 8) = FLD32(s1, 8) - ((sv * 3) >> 3);
    rec = (u8 *)FLD32(s3, 0x64);
    hp = (s16)FLD16(rec, 0x24);
    if (hp < 0xB) {
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            EndOrbitingSparks(s1);
        }
        return 2;
    }
    FLD16(rec, 0x24) = hp - 10;
    FLD16(f, 0x32) = 0x1B;

scan:
    lst = (u8 *)VisibleObjectList;
    node = (u8 *)FLD32(lst, 0);
    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        s0 = (u8 *)FLD32(node, 0x38);
        if ((u8)GetObjectVisibility(s0) != 0 && (u32)ApproxDistanceXZ(s2, s0) < 0x200) {
            FLD16(s1, 0x3E) = 1;
            break;
        }
        lst = (u8 *)VisibleObjectList;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
    }
    AllocActorParticle((Actor *)s2, s6);
    FLD16(s2, 0x10) = (FLD16(s2, 0x10) + 0x40) & 0xFFF;
    FLD16(s2, 0x12) = (FLD16(s2, 0x12) + 0x4A) & 0xFFF;
    FLD16(s2, 0x14) = (FLD16(s2, 0x14) + 0x5E) & 0xFFF;

generic:
    if (FLD16(f, 0x32) == 0x1F) {
        goto draw;
    }
    n = (s16)FLD16(s1, 0x3E);
    if (n > 0) {
        FLD16(s1, 0x3E) = n - 1;
        if ((s16)(n - 1) > 0) {
            goto spawn;
        }
    }
    ApplyAreaDamage(f, s2, FLD16(s5, 0x1C), FLD16(s5, 0xE), 0x100);
    CreateEffectEmitter(s2, FLD16(s5, 0x1E));
    FLD16(f, 0x32) = 0x1F;
spawn:
    StartModelEffectThunk((u32)s1, s2, FLD16(s5, 0x10), 0);
draw:
    DrawActorParticles((Actor *)s2, NULL, s6, s1);
    return 0;
}

// 0x800BCADC
/* Finds the nearest visible object (GetObjectVisibility of at least 2) of the list VisibleObjectList to the actor `a` within a distance of 0x3C00
 * and a viewing cone of +-0xAA around the actor's angle (halfword 0x12). Stores the angle to it in *ang and the object in
 * *obj. Returns 1 when one was found, else 0. */
u32 FindObjectInViewCone(u8 *a, u16 *ang, u8 **obj)
{
    u32 best = (u32)-1;
    u32 found = 0;
    u8 *lst = (u8 *)VisibleObjectList;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *o;
    u32 d;
    s32 an, df;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        o = (u8 *)FLD32(node, 0x38);
        if ((u8)GetObjectVisibility(o) >= 2) {
            d = ApproxDistanceXZ(a, o);
            if (d < 0x3C00 && d < best) {
                an = GetDirectionAngleXZ(a, o);
                df = GetAngleDifference((s16)an, (s16)FLD16(a, 0x12));
                if ((df < 0 ? -df : df) < 0xAA) {
                    best = d;
                    found = 1;
                    *ang = an;
                    *obj = o;
                }
            }
        }
        lst = (u8 *)VisibleObjectList;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
    }
    return found;
}

// 0x800BCC48
/* State function of the player's guided projectile / "smart" throw (probably): the object follows the player's target
 * (pl+0x4C) record: state 3 starts the particle list and the heading GuidedHeading (zero), state 0x1B copies the target block
 * (0x34 bytes) onto itself each frame, moves 13/32 of the sine table in front of the target, looks for the nearest visible object
 * in its viewing cone (FindObjectInViewCone) and turns the steering heading GuidedHeading towards it by 16 per frame (or back to zero), then
 * flies 32 steps of MoveActorOfSlot per frame at the speed of the heading (homing speed 512 towards the object), leaving a particle
 * every 8th step (D_800D1B90), and reacts to a hit (ApplyHitRecord; hit class 0x900 starts NotifyPlayerOfSlotTarget). The player pays one
 * point of the record halfword 0x24 each time the countdown 2 ends; it ends when the pad mask in D_80082B60 is pressed or the
 * points are used up (state 0x1F). Returns 0 (running) or 2 (done, or the player has no target). */
u32 GuidedProjectileState(FileSlot *f)
{
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s3;
    u8 *s7 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    u8 *tslot = (u8 *)FLD32(s7, 0x4C);
    u8 *fp = (u8 *)FLD32(s3, 0x44);
    u8 *s1;
    u8 *s6 = s3 + 0x48;
    s32 pos[3];
    s16 heading;
    u8 *near_obj;
    u32 st;
    s32 i, cur, dx, dz, dist, d, mask;
    MoveOut out;
    u8 *p;
    s32 sv;

    if (tslot == NULL) {
        return 2;
    }
    st = FLD16(f, 0x32);
    s1 = (u8 *)FLD32(tslot, 0x38);
    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s6);
        FLD16(s3, 0x3E) = 1;
        GuidedHeading = 0;
        if ((s16)FLD16((u8 *)FLD32(s7, 0x64), 0x24) <= 0) {
            return 2;
        }
        FLD16(f, 0x32) = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    CopyBytes(s0, s1, 0x34);
    FLD16(s0, 0x20) = 0;
    FLD16(s0, 0x22) = 0;
    FLD16(s0, 0x24) = 0;
    D_800D1B91 = D_800D1B91 + 1;
    if ((D_800D1B91 & 3) == 0) {
        PlaySoundAtPosition((const s32 *)s0, 0x52);
    }
    {
        u16 a3 = FLD16(s0, 0x12);

        sv = SineTable[a3 & 0xFFF];
        FLD32(s0, 0) = FLD32(s0, 0) + ((sv * 13) >> 5);
        FLD32(s0, 4) = FLD32(s0, 4) + 0x100;
        sv = SineTable[((s16)a3 + 0x400) & 0xFFF];
        FLD32(s0, 8) = FLD32(s0, 8) + ((sv * 13) >> 5);
        pos[0] = FLD32(s0, 0);
        pos[1] = FLD32(s0, 4);
        pos[2] = FLD32(s0, 8);
        heading = a3;
    }
    near_obj = NULL;
    if ((u16)FindObjectInViewCone(s0, (u16 *)&heading, &near_obj) != 0) {
        d = GetAngleDifference(heading, (s16)FLD16(s0, 0x12));
        cur = GuidedHeading;
        heading = d;
        if (cur < (s16)d - 0x10) {
            GuidedHeading = cur + 0x10;
        } else if ((s16)d + 0x10 < cur) {
            GuidedHeading = cur - 0x10;
        } else {
            GuidedHeading = d;
        }
    } else {
        u16 v = (u16)GuidedHeading;

        if ((u16)(v - 0x801) < 0x7FF) {
            GuidedHeading = v + 0x10;
        } else if ((u16)(v - 1) < 0x7FF) {
            GuidedHeading = v - 0x10;
        }
    }
    if (heading == GuidedHeading && near_obj != NULL) {
        dx = (s32)FLD32(near_obj, 0) - (s32)FLD32(s0, 0);
        dz = (s32)FLD32(near_obj, 8) - (s32)FLD32(s0, 8);
        dist = SquareRoot0(dx * dx + dz * dz);
        if (dist == 0) {
            dist = 1;
        }
        FLD16(s0, 0x1C) = (dz << 9) / dist;
        FLD16(s0, 0x1A) = 0;
        FLD16(s0, 0x18) = (dx << 9) / dist;
        heading = FLD16(s0, 0x12) - (u16)GuidedHeading;
    } else {
        u16 v1 = FLD16(s0, 0x12) - (u16)GuidedHeading;

        FLD16(s0, 0x18) = SineTable[v1 & 0xFFF] >> 3;
        heading = v1;
        FLD16(s0, 0x1A) = 0;
        FLD16(s0, 0x1C) = SineTable[((s16)v1 + 0x400) & 0xFFF] >> 3;
    }
    for (i = 0; i < 0x20; i++) {
        MoveActorOfSlot(f, (Actor *)s0, &out);
        if (D_800D1B90 == 7) {
            p = AllocActorParticle((Actor *)s0, s6);
            if (p != NULL) {
                p[0x28] = 2;
                p[0x29] = 0x54;
                FLD16(p, 0) = FLD32(s0, 0) - pos[0];
                FLD16(p, 2) = 0;
                FLD16(p, 8) = 0x400;
                FLD16(p, 0xA) = 0;
                FLD16(p, 0xC) = 0x1800 - (u16)heading;
                FLD16(p, 0x10) = 0x40;
                FLD16(p, 0x12) = 0x200;
                FLD16(p, 0x2A) = 0xD;
                FLD16(p, 4) = FLD32(s0, 8) - pos[2];
            }
            D_800D1B90 = 0;
        }
        D_800D1B90 = D_800D1B90 + 1;
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, s0, fp);
            if (out.f08 != NULL && (FLD16(out.f08, 0x36) & 0xFF00) == 0x900) {
                NotifyPlayerOfSlotTarget((FileSlot *)&out, 0);
            }
            break;
        }
    }
    if ((s16)FLD16(s3, 0x3E) > 0) {
        FLD16(s3, 0x3E) = FLD16(s3, 0x3E) - 1;
    }
    if ((s16)FLD16(s3, 0x3E) == 0) {
        u8 *rec = (u8 *)FLD32(s7, 0x64);

        FLD16(rec, 0x24) = FLD16(rec, 0x24) - 1;
        FLD16(s3, 0x3E) = 2;
    }
    mask = PadHeldState[0] & D_80082B60;
    if (mask != 0 || (s16)FLD16((u8 *)FLD32(s7, 0x64), 0x24) <= 0) {
        FLD16(f, 0x32) = 0x1F;
    }
draw:
    AgeParticleChain(s6);
    DrawParticleChain((Actor *)pos, GetTextureOffset(6), s6);
    return 0;
}

// 0x800BD238
/* State function of a bouncing thrown object (probably): state 3 starts the particle list (CreateOrbitingSparks for class 0x1200) and a
 * countdown of 0x50 + rand & 0x1F; state 0x1B moves it with the bounce physics StepBouncingObject (result 1 or 2: it came to rest
 * or stopped, result 2 also resets the countdown to 1, state 0x1D) and leaves a trail particle while the angles spin; state 0x1D
 * only emits particles when the descriptor id is 0. When the countdown ends it restarts (state 3, pending argument = descriptor
 * word 4). Spawns the descriptor effect (StartModelEffectThunk) when the id is set. Returns 0. */
u32 BouncingThrownObjectState(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s3 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 r;

    if (st == 0x1B) {
        goto move;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto count;
        }
        ClearParticleList(s4);
        if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        FLD16(s1, 0x3E) = (GetRandomNumber() & 0x1F) + 0x50;
        FLD16(f, 0x32) = 0x1B;
        goto move;
    }
    if (st == 0x1D) {
        if (FLD16(s3, 0x10) == 0) {
            AllocActorParticle((Actor *)s1, s4);
        }
    }
    goto count;

move:
    r = StepBouncingObject(f, s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        FLD16(f, 0x32) = 0x1D;
    } else if (r == 2) {
        FLD16(s1, 0x3E) = 1;
        FLD16(f, 0x32) = 0x1D;
    }
    AllocActorParticle((Actor *)s0, s4);
    FLD16(s0, 0x10) = (FLD16(s0, 0x10) + 0x40) & 0xFFF;
    FLD16(s0, 0x12) = (FLD16(s0, 0x12) + 0x4A) & 0xFFF;
    FLD16(s0, 0x14) = (FLD16(s0, 0x14) + 0x5E) & 0xFFF;
count:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
        if ((s16)FLD16(s1, 0x3E) > 0) {
            goto spawn;
        }
    }
    if ((FLD16(f, 0x36) & 0xFF00) == 0x1200) {
        EndOrbitingSparks(s0);
    }
    FLD16(f, 0x32) = 3;
    FLD32(f, 8) = FLD32(s3, 4);
spawn:
    if (FLD16(s3, 0x10) != 0) {
        StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    }
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BD428
/* Goes through the list ObjectQueue and for every entry of class 0x500 that is not in state 0x19 and has a block record (object
 * +0x38): mode 1 hits it with ApplyHit (0x200, 0xC), any other mode sets the byte 0xA of that record to 8. */
void HitOrAlertAllEnemies(u32 mode)
{
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u8 *next, *rec;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        next = (u8 *)FLD32(node, 0);
        if ((FLD16(node, 0x36) & 0xFF00) == 0x500 && FLD16(node, 0x32) != 0x19) {
            rec = (u8 *)FLD32((u8 *)FLD32(node, 0x38), 0x38);
            if (rec != NULL) {
                if ((mode & 0xFFFF) == 1) {
                    ApplyHit((FileSlot *)node, NULL, 0x200, 0xC);
                } else {
                    rec[0xA] = 8;
                }
            }
        }
        node = next;
    }
}

// 0x800BD4EC
/* State function of the screen colour sweep (probably): state 3 sets the flag 0x200 in GameStateFlags, a timer of 0x1E, applies
 * HitOrAlertAllEnemies(0), copies the three words ScaleVectors..78 into ScaleVectors[24]..D8 and goes to state 0x1C; state 0x1C counts the timer
 * down and adds 0xFA / 0x50 / 0xFA to the three words every frame; when the timer is over it applies HitOrAlertAllEnemies(1), clears
 * the flag again and returns 2. Returns 0 (running) or 2 (done). */
u32 ScreenColourSweepState(FileSlot *f)
{
    u8 *o = (u8 *)FLD32(f, 0x38);
    u32 st = FLD16(f, 0x32);

    if (st == 0x1C) {
        if ((s16)FLD16(o, 0x3E) > 0) {
            FLD16(o, 0x3E) = FLD16(o, 0x3E) - 1;
        }
        ScaleVectors[24] = ScaleVectors[24] + 0xFA;
        ScaleVectors[26] = ScaleVectors[26] + 0xFA;
        ScaleVectors[25] = ScaleVectors[25] + 0x50;
        if ((s16)FLD16(o, 0x3E) > 0) {
            return 0;
        }
        HitOrAlertAllEnemies(1);
        GameStateFlags[0] = GameStateFlags[0] & ~0x200;
        return 2;
    }
    if (st == 3) {
        GameStateFlags[0] = GameStateFlags[0] | 0x200;
        FLD16(o, 0x3E) = 0x1E;
        HitOrAlertAllEnemies(0);
        ScaleVectors[24] = ScaleVectors[0];
        ScaleVectors[25] = ScaleVectors[1];
        ScaleVectors[26] = ScaleVectors[2];
        FLD16(f, 0x32) = 0x1C;
    }
    return 0;
}

// 0x800BD624
/* State function of a bouncing thrown object, variant of BouncingThrownObjectState without the class hook and the id check: state 3 sets a
 * countdown of 0x14 (state 0x1B), the bounce physics StepBouncingObject (result 1 / 2 -> state 0x1D, result 2 also countdown 1), a trail
 * particle and the spinning angles; when the countdown ends it restarts (state 3, pending argument = descriptor word 4). Spawns
 * the descriptor effect (StartModelEffectThunk) every frame. Returns 0. */
u32 BouncingThrownObjectState2(FileSlot *f)
{
    u8 *s1 = (u8 *)FLD32(f, 0x38);
    u8 *s0 = s1;
    u8 *s3 = (u8 *)FLD32(s1, 0x44);
    u8 *s4 = s1 + 0x48;
    u32 st = FLD16(f, 0x32);
    MoveOut out;
    u32 r;

    if (st == 3) {
        FLD16(s1, 0x3E) = 0x14;
        FLD16(f, 0x32) = 0x1B;
        goto move;
    }
    if (st == 0x1B) {
        goto move;
    }
    goto count;

move:
    r = StepBouncingObject(f, s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        FLD16(f, 0x32) = 0x1D;
    } else if (r == 2) {
        FLD16(s1, 0x3E) = 1;
        FLD16(f, 0x32) = 0x1D;
    }
    FLD16(s0, 0x10) = (FLD16(s0, 0x10) + 0x40) & 0xFFF;
    FLD16(s0, 0x12) = (FLD16(s0, 0x12) + 0x4A) & 0xFFF;
    FLD16(s0, 0x14) = (FLD16(s0, 0x14) + 0x5E) & 0xFFF;
    AllocActorParticle((Actor *)s0, s4);
count:
    if ((s16)FLD16(s1, 0x3E) > 0) {
        FLD16(s1, 0x3E) = FLD16(s1, 0x3E) - 1;
        if ((s16)FLD16(s1, 0x3E) > 0) {
            goto spawn;
        }
    }
    FLD16(f, 0x32) = 3;
    FLD32(f, 8) = FLD32(s3, 4);
spawn:
    StartModelEffectThunk((u32)s1, s0, FLD16(s3, 0x10), 0);
    DrawActorParticles((Actor *)s0, NULL, s4, s1);
    return 0;
}

// 0x800BD78C
/* State function of the player's held beam weapon (probably): every frame the object is put at the player's hand
 * (player record +0x1108) with the player's angles, a direction is built (in the special camera mode 0x4B a point 0x3C0 in front of
 * the camera, otherwise 0x1E in front of the player's view) and the beam is traced in 33 steps of MoveActorOfSlot from the start
 * position, leaving one particle per free step (green with descriptor id 0x73, red otherwise). A hit object gets ApplyHit
 * (every 160 frames for hit type 6, or - depending on the game mode CurrentLevelNumber / AreaVariant - with kind 0xD), then the start
 * position is restored. The beam ends when the pad mask D_80082B60 was held for 0x3C frames or the player's state flags 0x20 /
 * 0x2000 are set or his halfword 0x46 is below 2 (clears the flags 0x88 of the record halfword 0, state 0x1F); every 6th frame it calls
 * ApplyPlayerDamageOrHeal(1). State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 HeldBeamWeaponState(FileSlot *f)
{
    u8 *s3 = (u8 *)FLD32(f, 0x38);
    u8 *fp = s3;
    u8 *list = s3 + 0x48;
    u8 *s7 = (u8 *)FLD32(s3, 0x44);
    u32 st = FLD16(f, 0x32);
    u8 *s4, *rec, *cam;
    s16 ang[4], vb[4];
    s32 tgt[3], start[3];
    MoveOut out;
    u16 i;
    u8 *p, *hit;
    s32 n, c, a2;
    void *tex;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(list);
        FLD16(s3, 0x3E) = 0;
        FLD16(f, 0x32) = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (FLD32(s3, 0x48) == 0) {
            return 2;
        }
    }
    goto draw;

run:
    s4 = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);
    rec = (u8 *)FLD32(s4, 0x68);
    FLD32(s3, 0) = FLD32(rec, 0x1108);
    FLD32(s3, 4) = FLD32(rec, 0x110C);
    FLD32(s3, 8) = FLD32(rec, 0x1110);
    FLD16(s3, 0x10) = FLD16(s4, 0x10);
    FLD16(s3, 0x12) = FLD16(s4, 0x12);
    FLD16(s3, 0x14) = FLD16(s4, 0x14);
    cam = (u8 *)GetCameraBlock();
    if (FLD16(cam, 0x86) == 0x4B) {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x3C0;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = FLD16(cam, 0x10) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[1] = FLD16(cam, 0x12) & 0xFFF;
        ang[2] = FLD16(cam, 0x14) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        tgt[0] = FLD32(cam, 0) + vb[0];
        tgt[1] = FLD32(cam, 4) + vb[1];
        tgt[2] = FLD32(cam, 8) + vb[2];
        vb[0] = (tgt[0] - (s32)FLD32(s3, 0)) >> 5;
        vb[1] = (tgt[1] - (s32)FLD32(s3, 4)) >> 5;
        vb[2] = (tgt[2] - (s32)FLD32(s3, 8)) >> 5;
        FLD16(s3, 0x18) = vb[0];
        FLD16(s3, 0x1A) = vb[1];
        FLD16(s3, 0x1C) = vb[2];
    } else {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x1E;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = (FLD16(s4, 0x34) + FLD16(s4, 0x10) - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[2] = 0;
        ang[1] = (FLD16(s4, 0x36) + FLD16(s4, 0x12) - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
    }
    start[0] = FLD32(s3, 0);
    start[1] = FLD32(s3, 4);
    start[2] = FLD32(s3, 8);
    for (i = 0; i < 0x21; i++) {
        MoveActorOfSlot(f, (Actor *)s3, &out);
        if (out.h0 == 0) {
            p = AllocActorParticle((Actor *)s3, list);
            if (p != NULL) {
                FLD16(p, 0) = FLD32(s3, 0) - start[0];
                FLD16(p, 2) = FLD32(s3, 4) - start[1];
                FLD16(p, 0x10) = 0x20;
                FLD16(p, 0x12) = 0x20;
                FLD16(p, 4) = FLD32(s3, 8) - start[2];
                if (FLD16(s7, 0x10) == 0x73) {
                    p[0x18] = 0;
                    p[0x19] = (GetRandomNumber() & 0x7F) + 0x64;
                } else {
                    p[0x18] = (GetRandomNumber() & 0x7F) + 0x64;
                    p[0x19] = 0;
                }
                p[0x1A] = 0;
            }
            continue;
        }
        hit = (u8 *)out.f08;
        if (hit == NULL) {
            break;
        }
        n = (s16)FLD16(fp, 0x3E);
        if (out.h0 == 6 && n % 160 == 0) {
            u8 *hrec = (u8 *)FLD32(hit, 0x38);

            if (FLD16(s7, 0x10) == 0x73) {
                a2 = 1;
                if (FLD16((u8 *)FLD32(hrec, 0x34), 0x16) & 0x80) {
                    a2 = 2;
                }
            } else {
                a2 = 2;
            }
            ApplyHit((FileSlot *)hit, f, a2, 5);
            break;
        }
        c = CurrentLevelNumber[0];
        if (FLD16(s7, 0x10) == 0x73) {
            if (c == 0 || (u32)(c - 0x10) < 2 || AreaVariant[0] != 1) {
                break;
            }
        } else {
            if (c != 0 && !((u32)(c - 0x10) < 2) && AreaVariant[0] == 1) {
                break;
            }
        }
        ApplyHit((FileSlot *)hit, f, 0, 0xD);
        break;
    }
    FLD32(s3, 0) = start[0];
    FLD32(s3, 4) = start[1];
    FLD32(s3, 8) = start[2];
    n = FLD16(fp, 0x3E) + 1;
    FLD16(fp, 0x3E) = n;
    if ((D_80082B60 & PadHeldState[0]) == 0 || (s16)n < 0x3C) {
        c = FLD32(s4, 0x58) & 0x2020;
        if (!(c == 0x20 || c == 0x2000 || FLD16(s4, 0x46) < 2)) {
            goto tick;
        }
    }
    {
        u8 *r2 = (u8 *)FLD32(s4, 0x68);

        FLD16(r2, 0) = FLD16(r2, 0) & 0xFF77;
        FLD16(f, 0x32) = 0x1F;
        StopAllSourceSounds(s3);
    }
tick:
    if ((s16)FLD16(fp, 0x3E) % 6 == 0) {
        ApplyPlayerDamageOrHeal(1);
    }
draw:
    tex = GetTextureOffset(6);
    UpdateParticleChain(list, *(u32 (**)(Particle *))(s7 + 8));
    DrawParticleChain((Actor *)s3, tex, list);
    return 0;
}

// 0x800BDDD4
/* Spawns a projectile of the kind `kind` (kinds from 0x18 on are shifted by 2) for the owner actor `owner` at position `pos`: takes
 * the kind record of the table ProjectileKinds (40 bytes each: state function at +0, flags +0xC, velocity +0x14..0x18, speed +0x18,
 * sound +0x22), creates the slot (class 0x1000 | kind, 0x1200 for an owner with halfword 0x8C > 0, or 0x400 without a target),
 * copies position, angles and the owner's words 0x28..0x30 and builds the start velocity: towards the target slot's object
 * (target +0x60) or along the owner's view (rotated by the camera in mode 0x4B), towards the player (flags 8 / 0x100 / 0x200) or
 * along the owner's yaw with the record velocity. A velocity of 1000 or more in x / z frees the slot again and returns NULL. Returns
 * the new slot, or NULL. */
FileSlot *SpawnProjectile(Vehicle *owner_, int tgt_, s32 *pos, int kind_)
{
    u8 *owner = (u8 *)owner_;
    u8 *tgt_slot = (u8 *)(u32)tgt_;
    u32 kind = kind_;
    u8 *rec;
    FileSlot *slot;
    u8 *obj;
    s16 vel[4];
    s16 ang[4];
    Vec3 d;
    u8 *cam;
    u8 *tobj;
    s32 m;

    if ((kind & 0xFFFF) >= 0x18) {
        kind = kind_ - 2;
    }
    rec = ProjectileKinds + (kind & 0xFFFF) * 40;
    slot = AllocFileSlot((FileCb)FLD32(rec, 0), -1);
    if (slot == NULL) {
        return NULL;
    }
    FLD16(slot, 0x36) = kind | 0x1000;
    if (FLD16(rec, 0xC) & 1) {
        InitSlotObject(slot);
    }
    obj = (u8 *)FLD32(slot, 0x38);
    FLD32(obj, 0) = pos[0];
    FLD32(obj, 4) = pos[1];
    FLD32(obj, 8) = pos[2];
    FLD16(obj, 0x10) = FLD16(owner, 0x10);
    FLD16(obj, 0x12) = FLD16(owner, 0x12);
    FLD16(obj, 0x20) = 0;
    FLD16(obj, 0x22) = 0;
    FLD16(obj, 0x24) = 0;
    FLD16(obj, 0x18) = 0;
    FLD16(obj, 0x1A) = 0;
    FLD16(obj, 0x1C) = 0;
    FLD16(obj, 0x14) = FLD16(owner, 0x14);
    vel[0] = FLD16(rec, 0x14);
    vel[1] = FLD16(rec, 0x16);
    vel[2] = FLD16(rec, 0x18);

    if (tgt_slot != NULL) {
        if ((s16)FLD16(tgt_slot, 0x8C) > 0) {
            FLD16(slot, 0x36) = (u8)FLD16(slot, 0x36) | 0x1200;
            EmptyPlayerEnergy((Actor *)tgt_slot);
        }
        if (FLD16(rec, 0xC) & 0x10) {
            if ((D_80082B60 & PadHeldState[0]) == 0) {
                D_800D2FDA = D_80082B4C;
            }
            m = D_800D2FDA;
            vel[0] = m < 9 ? (u32)(m * vel[0]) >> 3 : vel[0];
            vel[1] = m < 9 ? (u32)(m * vel[1]) >> 3 : vel[1];
            vel[2] = m < 9 ? (u32)(m * vel[2]) >> 3 : vel[2];
        }
        if (FLD32(tgt_slot, 0x60) != 0 && !(FLD32(rec, 0xC) & 0x18)) {
            tobj = (u8 *)FLD32((u8 *)FLD32(tgt_slot, 0x60), 0x38);
            d.x = FLD32(tobj, 0) - FLD32(owner, 0);
            d.y = FLD32(tobj, 4) - FLD32(owner, 4);
            d.z = FLD32(tobj, 8) - FLD32(owner, 8);
            goto aim;
        }
        cam = (u8 *)GetCameraBlock();
        if (FLD16(cam, 0x86) == 0x4B) {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = FLD16(cam, 0x10) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = FLD16(cam, 0x12) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        } else {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = (FLD16(tgt_slot, 0x34) + FLD16(owner, 0x10) - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = (FLD16(tgt_slot, 0x36) + FLD16(owner, 0x12) - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        }
    } else {
        u8 *pl = (u8 *)FLD32((u8 *)CurrentScene[0], 0x38);

        FLD16(slot, 0x36) = (u8)FLD16(slot, 0x36) | 0x400;
        if (!(FLD16(rec, 0xC) & 8)) {
            s32 up = (FLD32(pl, 0x58) & 4) ? 0x100 : 0x200;

            d.x = FLD32(pl, 0) - pos[0];
            d.y = FLD32(pl, 4) - pos[1] + up;
            d.z = FLD32(pl, 8) - pos[2];
            goto aim;
        } else {
            s32 sp_ = (s16)FLD16(rec, 0x18);
            s32 s1 = SineTable[FLD16(owner, 0x12) & 0xFFF];
            s32 c1 = SineTable[((s16)FLD16(owner, 0x12) + 0x400) & 0xFFF];
            s32 w = (s16)FLD16(rec, 0x14);

            vel[0] = ((sp_ * s1) >> 12) + ((w * c1) >> 12);
            vel[2] = ((sp_ * c1) >> 12) + ((w * s1) >> 12);
            vel[1] = FLD16(rec, 0x16);
        }
    }
    goto check;

aim:
    NormalizeAndClampVector(&d);
    vel[0] = (d.x * (s16)FLD16(rec, 0x18)) / 4096;
    vel[1] = (d.y * (s16)FLD16(rec, 0x18)) / 4096;
    vel[2] = (d.z * (s16)FLD16(rec, 0x18)) / 4096;

check:
    if ((vel[0] < 0 ? -vel[0] : vel[0]) >= 0x3E8 || (vel[2] < 0 ? -vel[2] : vel[2]) >= 0x3E8) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    FLD16(obj, 0x18) = vel[0];
    FLD16(obj, 0x1A) = vel[1];
    FLD16(obj, 0x1C) = vel[2];
    FLD16(obj, 0x28) = FLD16(owner, 0x28);
    FLD32(obj, 0x2C) = FLD32(owner, 0x2C);
    FLD32(obj, 0x30) = FLD32(owner, 0x30);
    if ((s16)FLD16(rec, 0x22) != 0) {
        PlaySoundAtPosition((const s32 *)obj, FLD16(rec, 0x22) & 0xFFFF);
    }
    return slot;
}

// 0x800BE3E4
/* Finds the nearest suitable target in the object list ObjectQueue for the object `obj` within the distance `range`: the entry's
 * distance (ApproxDistanceXZ) must be below range and below the best so far, the kind `kind` (0..4) picks a test on the entry (0: any;
 * 1: IsValidMeleeTarget; 2: bit 7 of the type byte 0x16 of its record; 3: bit 0 of the type word; 4: bits 0x81 clear), entries whose
 * halfword 0x52 lies in 0x400..0xC00, that IsEnemyDeadOrMissing rejects, in state 0x19, or that are listed in the exclusion bytes
 * `excl` (IsSlotKindListed, may be NULL) are skipped. Returns the entry, or NULL. */
void *FindTargetForObject(u8 *obj, u32 kind_, u8 *excl, u32 range)
{
    u32 best = (u32)-1;
    u8 *res = NULL;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    u32 kind = kind_ & 0xFFFF;
    u8 *o;
    u32 d;
    u32 ok;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        o = (u8 *)FLD32(node, 0x38);
        d = ApproxDistanceXZ(o, obj);
        if (d < (u16)range && d < best) {
            u8 *rec = (u8 *)FLD32(o, 0x34);

            ok = 1;
            switch (kind) {
            case 0:
                ok = 1;
                break;
            case 1:
                ok = IsValidMeleeTarget((FileSlot *)node);
                break;
            case 2:
                ok = rec[0x16] >> 7;
                break;
            case 3:
                ok = FLD16(rec, 0x16) & 1;
                break;
            case 4:
                ok = (FLD16(rec, 0x16) & 0x81) == 0;
                break;
            default:
                ok = 1;
                break;
            }
            if ((u16)(FLD16(o, 0x52) - 0x400) < 0x801) {
                ok = 0;
            }
            if ((u16)IsEnemyDeadOrMissing((FileSlot *)node) != 0) {
                ok = 0;
            }
            if (FLD16(node, 0x32) == 0x19) {
                ok = 0;
            }
            if (excl != NULL) {
                if ((u16)IsSlotKindListed(excl, (FileSlot *)node) != 0) {
                    ok = 0;
                }
            }
            if ((u16)ok != 0) {
                best = d;
                res = node;
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return res;
}
