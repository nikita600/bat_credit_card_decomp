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
Particle *AllocActorParticle(Actor *a, void *list)
{
    Particle *p = (Particle *)AllocParticle(a, list);

    if (p != NULL) {
        p->r = 0x80;
        p->g = 0x80;
        p->b = 0x80;
        p->x = 0;
        p->y = 0;
        p->z = 0;
        p->f08 = 0;
        p->f0A = 0;
        p->f0C = 0;
        p->f1C = 0;
        p->f1E = 0;
        p->f20 = 0;
        p->flags = 2;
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
    UpdateParticleChain(list, ((FxObj *)desc)->proj->fn);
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
u32 ThrownProjectileState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s0 = s1;
    ProjKind *s2 = s1->proj;
    u8 *s4 = (u8 *)&s1->f48;
    u32 st = f->state;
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
        if (s1->f48 != 0) {
            goto draw;
        }
        return 2;
    }
    goto draw;

start:
    s1->f3E = 0x28;
    f->state = 0x1B;
    ClearParticleList(s4);
timer:
    if (s1->f3E > 0) {
        s1->f3E = (u16)s1->f3E - 1;
    }
    v = s0->f1C;
    if (v != 0) {
        if (v < 0) {
            s0->f1C = v + 1;
            if ((s16)(v + 1) > 0) {
                s0->f1C = 0;
            }
        } else {
            s0->f1C = v - 1;
            if ((s16)(v - 1) < 0) {
                s0->f1C = 0;
            }
        }
    }
    v = s0->f18;
    if (v != 0) {
        if (v < 0) {
            s0->f18 = v + 1;
            if ((s16)(v + 1) > 0) {
                s0->f18 = 0;
            }
        } else {
            s0->f18 = v - 1;
            if ((s16)(v - 1) < 0) {
                s0->f18 = 0;
            }
        }
    }
    if (s1->f3E <= 0) {
        f->state = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    AllocActorParticle((Actor *)s0, s4);
    AllocActorParticle((Actor *)s0, s4);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, (u8 *)s0, s2);
        if ((void *)out.f08 == (void *)CurrentScene[0]) {
            Actor *pl = (Actor *)((Fsm *)out.f08)->obj;

            if (GlobalByteTable[0x87] == 0 && (EffectModeBits[0] & 3) != 1) {
                if (pl->f90 == 0) {
                    CreatePlayerGlow();
                }
                pl->f90 = 0xC8;
            }
        }
        f->state = 0x1F;
    }
    s0->f20 = 0;
    s0->f22 = 0;
    s0->f24 = 0;
draw:
    DrawActorParticles((Actor *)s0, NULL, s4, (u8 *)s1);
    return 0;
}

// 0x800BA058
/* Homing steering for a projectile (probably): finds the target position of the slot s (player object field 0x68 for class
 * 0x100, field 0x38 of the block for class 0x500; position at +0x1178), builds the direction p -> target scaled to length 204
 * (largest component), clamps the correction against the current velocity (halfwords 0x18..0x1C) to +-16 per axis, adds it and
 * clamps the velocity to +-0xCC. p is the position (3 words). */
void SteerHomingProjectile(FxObj *p, Fsm *s)
{
    s32 d[3];
    s32 t[3];
    s32 q[3];
    s32 m, ax, ay, az, k;
    MocapObj *rec;
    s32 c;

    switch (s->flags & 0xFF00) {
    case 0x100:
        rec = ((Actor *)s->obj)->mocap;
        break;
    case 0x500:
        rec = (MocapObj *)((FxObj *)s->obj)->f38;
        break;
    default:
        return;
    }
    d[0] = rec->pt[8].x - (s32)p->f00;
    d[1] = rec->pt[8].y - (s32)p->f04;
    d[2] = rec->pt[8].z - (s32)p->f08;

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
        t[k] = ((s32 *)&p->f00)[k] + d[k] * 204 / m;
    }
    q[0] = (s32)p->f00 + p->vel[0];
    q[1] = (s32)p->f04 + p->vel[1];
    q[2] = (s32)p->f08 + p->vel[2];
    for (k = 0; k < 3; k++) {
        c = t[k] - q[k];
        if (c > 16) {
            c = 16;
        } else if (c < -16) {
            c = -16;
        }
        p->vel[k] = p->vel[k] + c;
    }
    for (k = 0; k < 3; k++) {
        c = p->vel[k];
        if (c < -0xCC) {
            c = -0xCC;
        } else if (c > 0xCC) {
            c = 0xCC;
        }
        p->vel[k] = c;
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
u32 HomingMissileState(Fsm *f)
{
    FxObj *s2 = (FxObj *)f->obj;
    FxObj *s0 = s2;
    u8 *fp = (u8 *)&s2->f48;
    ProjKind *s6 = s2->proj;
    Actor *s3 = (Actor *)CurrentScene[0]->field38;
    Actor *s4 = s3;
    u16 flagB = (s6->flags >> 9) & 1;
    u16 s7 = (f->flags & 0xFF00) == 0x1200;
    Fsm *s5;
    u16 hit, tmp;
    u32 st = f->state;
    MoveOut out;
    Particle *a;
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
    f->state = 0x1B;
    s2->b4C[0] = (s3->stateFlags & 0x40) ? 0xFE : 0xFF;
    s2->b4C[1] = 0xFF;
    s2->b4C[2] = 0xFF;
    s2->b4C[3] = 0xFF;
    ClearParticleList(fp);
    if (s7) {
        CreateOrbitingSparks(s0);
        s2->f3E = 0;
    }
    *(u32 *)&f->stack[f->sp] = 0x14;
    f->sp = f->sp + 1;
life:
    tmp = f->sp;
    f->sp = tmp - 1;
    t = *(s32 *)&f->stack[(u16)(tmp - 1)];
    if (t > 0) {
        t = t - 1;
    }
    f->sp = tmp;
    *(u32 *)&f->stack[(u16)(tmp - 1)] = t;
    if (t <= 0) {
        f->state = 0x1F;
    }
    if (s2->b4C[0] == 0xFE) {
        s5 = NULL;
    } else {
        s5 = (Fsm *)FindTargetForObject((u8 *)s0, 0, s2->b4C, 0x2800);
    }
    if (s5 != NULL) {
        SteerHomingProjectile(s0, s5);
    } else {
        if ((u16)s2->f3E != 0) {
            SteerHomingProjectile(s0, (FileSlot *)CurrentScene[0]);
            if (ApproxDistanceXZ(s4, s0) < 0x200) {
                AddPlayerStatusEffect((u8)f->flags);
                f->state = 0x1F;
                s3->pushX = s0->f18 / 5;
                s3->pushZ = s0->f1C / 5;
                goto draw;
            }
        }
    }
    MoveActorOfSlot(f, (Actor *)s0, &out);
    if (MoveStepX != 0 && MoveStepZ != 0) {
        s2->f50 = (s2->f50 + 0x12C) & 0xFFF;
        tmp = f->sp;
        *(u32 *)&f->stack[(u16)(tmp - 1)] = 0x14;
    }
    a = AllocActorParticle((Actor *)s0, fp);
    if (a != NULL) {
        a->f08 = 0x3EC;
        a->f0A = 0;
        a->b29 = s6->b12;
        a->f0C = s2->f50;
    }
    if (out.h0 != 0) {
        u16 bounce = 0;
        u16 mark = 0;

        s2->f3E = 1;
        if (out.f08 != NULL) {
            switch (((Fsm *)out.f08)->flags & 0xFF00) {
            case 0x500:
                if (IsSlotKindListed(s2->b4C, (FileSlot *)out.f08) == 0) {
                    ApplyHitRecord((u32 *)&out, f, (u8 *)s0, s6);
                    mark = 1;
                    if (!s7 || flagB == 0) {
                        f->state = 0x1F;
                    }
                }
                break;
            case 0x300:
            case 0x900:
                ApplyHitRecord((u32 *)&out, f, (u8 *)s0, s6);
                ApplyHit((FileSlot *)out.f08, f, 0xF, 5);
                mark = 1;
                bounce = 1;
                break;
            default:
                break;
            }
        } else if (out.f14 != 0) {
            ApplyHitRecord((u32 *)&out, f, (u8 *)s0, s6);
            mark = 1;
            bounce = 1;
        }
        if (bounce) {
            s0->f18 = -s0->f18 >> 1;
            s0->f1C = -s0->f1C >> 1;
        }
        if (mark) {
            for (i = 0; i < 4; i++) {
                if (s2->b4C[i] == 0xFF) {
                    s2->b4C[i] = (u8)s5->flags;
                    break;
                }
            }
        }
        if (out.h0 == 3) {
            cur = s0->f04;
            r = MsgOffset3((const u8 *)s0->f30, s0->f00, s0->f08);
            if (!(cur < r)) {
                s0->f04 = r - 0x20;
                s0->f1A = -0x80;
            }
        }
        if (out.h0 == 2) {
            cur = s0->f04;
            r = GetMessageTargetHeight((const u8 *)s0->f30, s0->f00, s0->f08);
            if (!(r < cur)) {
                s0->f04 = r + 0x20;
                s0->f1A = 0x80;
            }
        }
    }
    s0->f20 = 0;
    s0->f22 = 0;
    s0->f24 = 0;
    goto draw;

finish:
    if (s2->f48 == 0) {
        if (s7) {
            EndOrbitingSparks(s2);
        }
        StopAllSourceSounds(s2);
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, fp, (u8 *)s2);
    return 0;
}

// 0x800BAA8C
/* State function of a simple projectile object (probably): state 3 starts the particle list (and CreateOrbitingSparks for class
 * 0x1200); the object moves with MoveActorOfSlot and leaves a trail particle; a hit sets state 0x1F; when the descriptor has an
 * effect id (halfword 0x10) the effect is spawned (StartModelEffectThunk). State 0x1F waits for the particle list to run out and
 * returns 2. Returns 0 (running) or 2 (done). */
u32 SimpleProjectileState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s2 = s1;
    ProjKind *s4 = s1->proj;
    u8 *s3 = (u8 *)&s1->f48;
    u32 st = f->state;
    MoveOut out;
    u32 id;

    if (st == 0x1B) {
        goto move;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        f->state = 0x1B;
        ClearParticleList(s3);
        if ((f->flags & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto move;
    }
    if (st == 0x1F) {
        if (s1->f48 == 0) {
            StopAllSourceSounds(s1);
            if ((f->flags & 0xFF00) == 0x1200) {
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
        ApplyHitRecord((u32 *)&out, f, (u8 *)s2, s4);
        f->state = 0x1F;
    }
    id = s4->f10;
    if (id != 0) {
        StartModelEffectThunk((u32)s1, (u8 *)s2, id, 0);
        goto draw;
    }
draw:
    DrawActorParticles((Actor *)s2, NULL, s3, (u8 *)s1);
    return 0;
}

// 0x800BAC00
/* State function of a rotating three particle burst (probably): state 3 starts the particle list; every frame the angle (halfword
 * 0x3E) grows by 0x12C and three particles are emitted on a circle (120 degrees apart, radius angle / 16 up to 0x100) with
 * colour (0xC8, 0x50, 0x50); the object moves with MoveActorOfSlot and a hit ends it (state 0x1F, StopAllSourceSounds). State 0x1F waits
 * for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SparkBurstState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s2 = s1;
    ProjKind *s6 = s1->proj;
    u8 *s4 = (u8 *)&s1->f48;
    u32 st = f->state;
    MoveOut out;
    Particle *a;
    s32 i, ang, rad;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        f->state = 0x1B;
        ClearParticleList(s4);
        s1->f3E = 0;
        if ((f->flags & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        goto run;
    }
    if (st == 0x1F) {
        if (s1->f48 == 0) {
            if ((f->flags & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s1);
            }
            return 2;
        }
    }
    goto draw;

run:
    s1->f3E = (u16)s1->f3E + 0x12C;
    for (i = 0; i < 3; i++) {
        a = AllocActorParticle((Actor *)s2, s4);
        if (a != NULL) {
            s32 w = s1->f3E;

            ang = (((i << 12) / 3) + w) & 0xFFF;
            rad = w < 0x1000 ? w >> 4 : 0x100;
            a->x = (rad * SineTable[ang]) >> 12;
            a->r = 0xC8;
            a->g = 0x50;
            a->b = 0x50;
            a->b29 = 0x45;
            a->f10 = 0x2A;
            a->f12 = 0x2A;
            a->b28 = 0xF;
            a->z = (rad * SineTable[(ang + 0x400) & 0xFFF]) >> 12;
        }
    }
    MoveActorOfSlot(f, (Actor *)s2, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, (u8 *)s2, s6);
        f->state = 0x1F;
        StopAllSourceSounds(s2);
    }
    s2->f20 = 0;
    s2->f22 = 0;
    s2->f24 = 0;
draw:
    DrawActorParticles((Actor *)s2, NULL, s4, (u8 *)s1);
    return 0;
}

// 0x800BAE50
/* State function of the player's energy aura / charge effect (probably): state 3 starts the particle list, sets the player's
 * flags 0x8200 and calls StartActorAnimation for the player record (id 2); every frame the timer D_40 counts and, while the player
 * flag 0x8000 stays set (cleared on the pad mask), two particle pairs per frame are emitted at the player's hand positions
 * (+0x1118 / +0x1128): a small textured one (texture 0x20 + phase) and a growing glow; the effect follows the player position.
 * When the flag is gone it ends (state 0x1F, StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2.
 * Returns 0 (running) or 2 (done). */
u32 PlayerChargeAuraState(Fsm *f)
{
    Actor *pl = (Actor *)CurrentScene[0]->field38;
    FxObj *s3 = (FxObj *)f->obj;
    FxObj *s1 = s3;
    u8 *s5 = (u8 *)&s3->f48;
    MocapObj *rec = pl->mocap;
    u32 st = f->state;
    s16 v[3];
    Vec3 *a1;
    Particle *p;
    s32 i, d;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s5);
        f->state = 0x1B;
        pl->stateFlags = pl->stateFlags | 0x8200;
        StartActorAnimation(rec, 2);
        s3->f20 = 0;
        s3->f22 = 0;
        s3->f24 = 0;
        s3->f3E = 0x14;
        goto run;
    }
    if (st == 0x1F) {
        if (s3->f48 == 0) {
            return 2;
        }
    }
    goto draw;

run:
    s3->f40 = s3->f40 + 1;
    if (s3->f3E > 0) {
        s3->f3E = (u16)s3->f3E - 1;
    } else if (PadHeldState[0] & PadPorts[0].maskA[BTN_SQUARE]) {
        pl->stateFlags = pl->stateFlags & 0xFFFF7FFF;
    }
    if (!(pl->stateFlags & 0x8000)) {
        f->state = 0x1F;
        StopAllSourceSounds(s1);
    }
    s1->f00 = (u32)pl->x;
    s1->f04 = (u32)pl->y;
    s1->f08 = (u32)pl->z;
    for (i = 0; i < 2; i++) {
        a1 = i == 0 ? &rec->pt[2] : &rec->pt[3];
        v[0] = a1->x - s1->f00;
        v[1] = a1->y - (u32)s1->f04 - 0x100;
        v[2] = a1->z - s1->f08;
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            p->x = v[0];
            p->y = v[1];
            p->z = v[2];
            p->b28 = 2;
            p->f10 = 0x40;
            p->f12 = 0x100;
            p->f0C = 0x800;
            p->b29 = (((u8)s3->f40 + (i << 2)) & 7) + 0x20;
        }
        p = AllocActorParticle((Actor *)s1, s5);
        if (p != NULL) {
            p->x = v[0];
            p->y = v[1];
            p->b28 = 0x20;
            d = 0x200;
            p->f10 = d / p->b28;
            p->f12 = d / p->b28;
            p->b29 = 2;
            p->z = v[2];
            p->f0C = GetRandomNumber() & 0xFFF;
            p->r = 0x50;
            p->g = 0x50;
            p->b = 0x50;
        }
    }
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, (u8 *)s3);
    return 0;
}

// 0x800BB1A0
/* State function of a seeking projectile (probably): runs for 0xFB frames (then state 0x1F, StopAllSourceSounds); the descriptor id
 * (halfword 0x10, 0x77..0x7A) selects a target class for FindTargetForObject (0x78 -> 4, 0x77 -> 3, 0x79 -> 1, 0x7A -> 2, else 0)
 * and a found target steers the object (SteerHomingProjectile); id 0x79 without target slows down by 16 per axis and drops a
 * PlayEffectSound13 effect every 16 frames once stopped. Leaves a trail particle (InitParticleAngle), moves with MoveActorOfSlot, a hit sets
 * state 0x1F, turns the model to the velocity (ratan2) and spawns the effect with the descriptor id. State 0x1F clears
 * FocusActor, waits for the list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 SeekingProjectileState(Fsm *f)
{
    FxObj *s2 = (FxObj *)f->obj;
    FxObj *s1 = s2;
    ProjKind *s4 = s2->proj;
    u8 *s5 = (u8 *)&s2->f48;
    u32 st = f->state;
    MoveOut out;
    Particle *a;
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
        f->state = 0x1B;
        ClearParticleList(s5);
        if ((f->flags & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s2);
        }
        s2->f3E = 0;
        goto run;
    }
    if (st == 0x1F) {
        if (FocusActor == (u32)s2) {
            FocusActor = 0;
        }
        if (s2->f48 == 0) {
            if ((f->flags & 0xFF00) == 0x1200) {
                EndOrbitingSparks(s2);
            }
            return 2;
        }
    }
    goto draw;

run:
    s2->f3E = (u16)s2->f3E + 1;
    if (s2->f3E >= 0xFB) {
        f->state = 0x1F;
        StopAllSourceSounds(s1);
    }
    switch (s4->f10) {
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
    tgt = FindTargetForObject((u8 *)s1, kind, NULL, 0x2800);
    if (tgt != NULL) {
        SteerHomingProjectile(s1, (FileSlot *)tgt);
    } else if (s4->f10 == 0x79) {
        for (k = 0; k < 3; k++) {
            v = (s16)s1->vel[k];
            if (v < 0) {
                s1->vel[k] = -v < 0x11 ? 0 : v + 0x10;
            }
        }
        for (k = 0; k < 3; k++) {
            v = (s16)s1->vel[k];
            if (v > 0) {
                s1->vel[k] = v < 0x11 ? 0 : v - 0x10;
            }
        }
        if (((u16)s2->f3E & 0xF) == 0 && *(u32 *)&s1->vel[0] == 0 && s1->f1C == 0) {
            PlayEffectSound13((u8 *)s1, 0);
        }
    }
    DrawFlareAtWorldPos((const s32 *)s1, 0x1000);
    a = AllocActorParticle((Actor *)s1, s5);
    if (a != NULL) {
        InitParticleAngle((Particle *)a);
        a->b29 = s4->b12;
    }
    MoveActorOfSlot(f, (Actor *)s1, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, (u8 *)s1, s4);
        f->state = 0x1F;
    }
    s1->f20 = 0;
    s1->f22 = 0;
    s1->f24 = 0;
    s1->f12 = ratan2(s1->f18, s1->f1C) & 0xFFF;
    s1->f10 = 0;
    s1->f14 = 0;
    StartModelEffectThunk((u32)s2, (u8 *)s1, s4->f10, 0);
draw:
    DrawActorParticles((Actor *)s1, NULL, s5, (u8 *)s2);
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
u32 LightningState(Fsm *f)
{
    FxObj *s2 = (FxObj *)f->obj;
    FxObj *s0 = s2;
    ProjKind *s3 = s2->proj;
    u8 *s6 = (u8 *)&s2->f48;
    u32 st = f->state;
    MoveOut out;
    s32 gy, gc, t;
    s32 vec[5];
    u8 col[4];
    Particle *p;
    u8 *v1;
    u16 old;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        f->state = 0x1B;
        s2->f3E = 0;
        ClearParticleList(s6);
        goto run;
    }
    if (st == 0x1F) {
        goto finish;
    }
    goto draw;

run:
    s2->f3E = (u16)s2->f3E + 1;
    if (s2->f3E >= 0x51) {
        f->state = 0x1F;
        if (s3->flags & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
    }
    if (s3->flags & 0x80) {
        s0->f04 = (u32)s0->f04 + (s16)s0->f1A;
        MoveStepY = (s16)s0->f1A;
        RegisterActorInCell2((Actor *)s0, 0);
    } else {
        MoveActorOfSlot(f, (Actor *)s0, &out);
    }
    gc = GetMessageVerticalOffset((const u8 *)s0->f30, s0->f00, s0->f08);
    gy = MsgOffset3((const u8 *)s0->f30, s0->f00, s0->f08);
    vec[0] = s0->f00;
    vec[2] = s0->f08;
    t = (((gy - s0->f04) * 255) / (gy - gc)) & 0xFF;
    col[0] = (t * 100) / 255;
    col[1] = (t * 100) / 255;
    col[2] = (t * 180) / 255;
    DrawShadowQuad((Actor *)s0, vec, 0x1E0, col);
    AllocActorParticle((Actor *)s0, s6);
    p = AllocActorParticle((Actor *)s0, s6);
    if (p != NULL) {
        old = p->flags;
        p->flags = old | 0x40;
        if ((u16)s2->f3E & 2) {
            p->flags = old | 0xC0;
        }
    }
    if (s3->flags & 0x80) {
        v1 = GetBossObject();
        if (v1 != NULL) {
            s0->f00 = ((Actor *)v1)->x;
            s0->f08 = ((Actor *)v1)->z;
        }
        if (s0->f04 < gc + 0x200) {
            if (v1 == NULL) {
                MarkedBitSet[1] = MarkedBitSet[1] | 0x80000000;
                f->state = 0x1F;
                goto draw;
            }
            if ((s16)s0->f1A >= 0) {
                goto draw;
            }
            s0->f1A = -(s16)s0->f1A;
            SetBossValue((s16)s0->f1A);
            goto draw;
        }
        if (s0->f04 < gy) {
            goto draw;
        }
        SetBossCounter(1);
        f->state = 0x1F;
        SetBossValue(0);
        goto draw;
    }
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, (u8 *)s0, s3);
        f->state = 0x1F;
        if (out.f08 != NULL) {
            MarkObjectHitByExplosion(out.f08);
        }
    }
    goto draw;

finish:
    s2->f18 = 0;
    s2->f1A = 0;
    s2->f1C = 0;
    if (CurrentLevelNumber[0] == 0x11 && s3->f16 != 0) {
        MoveActorOfSlot(f, (Actor *)s2, &out);
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, (u8 *)s2, s3);
            if (out.f08 != NULL) {
                MarkObjectHitByExplosion(out.f08);
            }
        }
    }
    if (s2->f48 == 0) {
        DecrementEffectCounter();
        CopyParticleColour();
        if (s3->flags & 0x80) {
            SetBossCounter(1);
            SetBossValue(0);
        }
        return 2;
    }
draw:
    DrawActorParticles((Actor *)s0, NULL, s6, (u8 *)s2);
    return 0;
}

// 0x800BB9E4
/* State function of a short lived projectile (probably): state 3 starts the particle list with one particle; every frame it
 * counts (0x51 frames, then state 0x1F), moves with MoveActorOfSlot and on a hit reacts (ApplyHitRecord; hit type 7 sets the
 * player's flag 0x200000) and ends (state 0x1F); without a hit the first particle's life is reset to 4. State 0x1F waits for the
 * list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 ShortLivedProjectileState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s3 = s1;
    ProjKind *s4 = s1->proj;
    u8 *s2 = (u8 *)&s1->f48;
    u32 st = f->state;
    MoveOut out;
    Actor *pl;

    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        f->state = 0x1B;
        ClearParticleList(s2);
        AllocActorParticle((Actor *)s1, s2);
        goto run;
    }
    if (st == 0x1F) {
        if (s1->f48 == 0) {
            return 2;
        }
    }
    goto draw;

run:
    s1->f3E = (u16)s1->f3E + 1;
    if (s1->f3E >= 0x51) {
        f->state = 0x1F;
    }
    MoveActorOfSlot(f, (Actor *)s3, &out);
    if (out.h0 != 0) {
        ApplyHitRecord((u32 *)&out, f, (u8 *)s3, s4);
        if (out.h0 == 7) {
            pl = (Actor *)(u8 *)CurrentScene[0]->field38;
            pl->stateFlags = pl->stateFlags | 0x200000;
        }
        f->state = 0x1F;
    } else {
        (*(u8 **)s2)[0x28] = 4;
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s2, (u8 *)s1);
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
u32 StepBouncingObject(Fsm *f, FxObj *a, ProjKind *desc, MoveOut *out)
{
    s32 floor_, ceil_;
    u16 wall = 1;
    u16 cx;
    s32 v;

    v = a->vel[1];
    if (!(v < -0xCB)) {
        a->f1A = v - 0x10;
    }
    MoveActorOfSlot(f, (Actor *)a, out);
    floor_ = GetMessageTargetHeight((const u8 *)a->f30, a->f00, a->f08);
    ceil_ = MsgOffset3((const u8 *)a->f30, a->f00, a->f08);
    a->f20 = 0;
    a->f22 = 0;
    a->f24 = 0;
    if (out->h0 == 0) {
        goto rest;
    }
    if (desc->flags & 2) {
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
        if (a->f04 < floor_) {
            MoveStepY = MoveStepY + (floor_ - a->f04);
            a->f04 = floor_;
            a->f18 = a->f18 / 2;
            a->f1A = -(a->vel[1] / 2);
            a->f1C = a->f1C / 2;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 3:
        if (ceil_ < a->f04) {
            a->f1A = -0x14;
            a->f04 = (u32)a->f04 - 0x14;
            MoveStepY = MoveStepY - 0x14;
            wall = 0;
        } else {
            wall = 1;
        }
        break;
    case 5:
    case 6:
    case 10:
        if (!(desc->flags & 4)) {
            wall = 1;
            break;
        }
        if (out->h0 != 10) {
            goto stop;
        }
        if ((f->flags & 0xFF00) != 0x1000) {
            goto stop;
        }
        if ((u8)GetObjectVisibility((void *)FLD32((u8 *)out->f08, 0x38)) == 0) {
            wall = 1;
            break;
        }
        a->f18 = 0;
        goto stop_keep;
    default:
        wall = 0;
        break;
    }
    if (wall) {
        u16 changed = 0;

        if (((s32)(a->f00 << 7) >> 16) != ((s32)(out->f0C << 7) >> 16)) {
            a->f18 = -(a->f18 / 4);
            changed = 1;
        }
        if (((s32)(a->f08 << 7) >> 16) != ((s32)(out->f14 << 7) >> 16)) {
            a->f1C = -(a->f1C / 4);
            changed = 1;
        }
        if (!changed) {
            a->f18 = -(a->f18 / 4);
            a->f1C = -(a->f1C / 4);
        }
    }
rest:
    {
        s32 ax = a->f18;
        s32 ay = a->vel[1];
        s32 az = a->f1C;
        s32 dy = floor_ - a->f04;

        if ((ax < 0 ? -ax : ax) < 8 && (ay < 0 ? -ay : ay) < 8 && (az < 0 ? -az : az) < 8 &&
            (dy < 0 ? -dy : dy) < 8) {
            a->f18 = 0;
            a->f1A = 0;
            a->f1C = 0;
            a->f10 = 0;
            a->f12 = 0;
            a->f14 = 0;
            return 1;
        }
        return 0;
    }
stop:
    a->f18 = 0;
stop_keep:
    a->f1A = 0;
    a->f1C = 0;
    a->f10 = 0;
    a->f12 = 0;
    a->f14 = 0;
    return 2;
}

// 0x800BBFD0
/* State function of a timed explosion / area damage object (probably): state 3 lifts it by 0x40, calls CreateEffectEmitter with the
 * descriptor halfword 0x1E and sets a countdown (0x78 and state 0x20 for descriptor id 0x6E, else 0xA and state 0x1E). State 0x1E
 * waits for the countdown and then deals the area damage (ApplyAreaDamage with the descriptor damage, flags 0x10; the damage is
 * descriptor byte 0x13 for class 0x1200, else halfword 0xE), then 0x1F (StopAllSourceSounds). State 0x20 deals the damage every 20
 * frames (flags 0x10001001; 0x10001101 for id 0x6E when bit 1 of the player record word 0x30 is set) until the countdown is over.
 * State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 TimedExplosionState(Fsm *f)
{
    FxObj *s0 = (FxObj *)f->obj;
    FxObj *s3 = s0;
    ProjKind *s1 = s0->proj;
    u8 *s4 = (u8 *)&s0->f48;
    u32 st = f->state;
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
        s0->f04 = (u32)s0->f04 + 0x40;
        CreateEffectEmitter(s0, s1->effect);
        if (s1->f10 == 0x6E) {
            s0->f3E = 0x78;
            f->state = 0x20;
        } else {
            s0->f3E = 0xA;
            f->state = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (s0->f48 == 0) {
            return 2;
        }
        goto draw;
    }
    if (st == 0x20) {
        goto repeat;
    }
    goto draw;

wait:
    if (s0->f3E > 0) {
        s0->f3E = (u16)s0->f3E - 1;
    }
    if (s1->f10 == 0x9A) {
        t0 = 0x10;
    }
    if (s0->f3E > 0) {
        goto draw;
    }
    dmg = (f->flags & 0xFF00) == 0x1200 ? s1->dmgEnemy : s1->dmg;
    ApplyAreaDamage(f, (u8 *)s3, s1->f1C, dmg, t0);
    f->state = 0x1F;
    StopAllSourceSounds(s3);
    goto draw;

repeat:
    n = (s16)((u16)s0->f3E - 1);
    s0->f3E = (u16)s0->f3E - 1;
    if ((s16)(n % 20) == 0) {
        t0 = 0x10001001;
        if (s1->f10 == 0x6E) {
            if (FLD32((u8 *)FLD32((u8 *)CurrentScene[0]->field38, 0x64), 0x30) & 1) {
                t0 = 0x10001101;
            }
        }
        dmg = (f->flags & 0xFF00) == 0x1200 ? s1->dmgEnemy : s1->dmg;
        ApplyAreaDamage(f, (u8 *)s3, s1->f1C, dmg, t0);
    }
    if (s0->f3E <= 0) {
        f->state = 0x1F;
        StopAllSourceSounds(s3);
    }
draw:
    DrawActorParticles((Actor *)s3, NULL, s4, (u8 *)s0);
    return 0;
}

// 0x800BC264
/* State function of a ring of sparks (probably): state 3 starts the particle list (FreeParticleChain), lifts the object by 0x40,
 * sets a countdown of 5 and emits 16 particles on a circle (velocity sin / cos * 51 / 4096 in x and z, flag 0x40), plays the effect
 * of the descriptor halfword 0x20; state 0x1E counts the countdown down and then deals the area damage (ApplyAreaDamage, flags 0x10;
 * damage as in TimedExplosionState), then 0x1F (StopAllSourceSounds). State 0x1F waits for the list to run out and returns 2. The particles are
 * drawn with the function ParticleFadingSpark. Returns 0 (running) or 2 (done). */
u32 SparkRingState(Fsm *f)
{
    FxObj *s0 = (FxObj *)f->obj;
    ProjKind *s3 = s0->proj;
    u8 *s5 = (u8 *)&s0->f48;
    u32 st = f->state;
    s32 i;
    Particle *p;
    s32 ang;
    s32 v;
    u32 dmg;

    if (st == 0x1E) {
        v = s0->f3E;
        if (v > 0) {
            s0->f3E = v - 1;
            if ((s16)(v - 1) > 0) {
                goto draw;
            }
        }
        dmg = (f->flags & 0xFF00) == 0x1200 ? s3->dmgEnemy : s3->dmg;
        ApplyAreaDamage(f, (u8 *)s0, s3->f1C, dmg, 0x10);
        f->state = 0x1F;
        StopAllSourceSounds(s0);
        goto draw;
    }
    if (st < 0x1F) {
        if (st == 3) {
            FreeParticleChain(s5);
            s0->f3E = 5;
            s0->f04 = (u32)s0->f04 + 0x40;
            for (i = 0; i < 0x10; i++) {
                p = AllocActorParticle((Actor *)s0, s5);
                if (p != NULL) {
                    ang = (s16)(i << 16 >> 8);
                    p->flags = p->flags | 0x40;
                    p->f1C = (SineTable[ang & 0xFFF] * 51) >> 12;
                    p->f1E = 0;
                    p->f20 = (SineTable[(ang + 0x400) & 0xFFF] * 51) >> 12;
                }
            }
            PlaySoundWithPitchSpread((const s32 *)s0, s3->sound, 0, 0x32);
            f->state = 0x1E;
        }
        goto draw;
    }
    if (st == 0x1F) {
        if (s0->f48 == 0) {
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
u32 ParticleRandomSpeck(Particle *p)
{
    if (!(p->flags & 4)) {
        p->f10 = 0x100;
        p->f12 = 0x100;
        p->b29 = 0x3F;
        p->flags = p->flags | 4;
    }
    p->r = (GetRandomNumber() & 0x3F) + 0xB4;
    p->g = GetRandomNumber() & 0x3F;
    p->b = GetRandomNumber() & 0x3F;
    return 1;
}

// 0x800BC510
/* State function of a spiralling spark emitter (probably): state 3 starts the particle list and sets a countdown of 0x12C; every
 * frame it emits one particle on a double spiral (velocities from the wave table by the countdown, life 0x10), counts down, deals
 * area damage every 10 frames (ApplyAreaDamage, flags 0x30001100; damage as in TimedExplosionState) and ends at state 0x1F. Spawns the
 * effect of the descriptor id (StartModelEffectThunk) and draws the particles with ParticleRandomSpeck. State 0x1F waits for the list to run
 * out and returns 2. Returns 0 (running) or 2 (done). */
u32 SpiralSparkEmitterState(Fsm *f)
{
    FxObj *s0 = (FxObj *)f->obj;
    FxObj *s1 = s0;
    ProjKind *s3 = s0->proj;
    u8 *s4 = (u8 *)&s0->f48;
    u32 st = f->state;
    Particle *p;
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
        s0->f3E = 0x12C;
        f->state = 0x1E;
        goto run;
    }
    if (st == 0x1F) {
        if (s0->f48 == 0) {
            return 2;
        }
    }
    goto tail;

run:
    p = AllocActorParticle((Actor *)s0, s4);
    if (p != NULL) {
        n = s1->f3E;
        p->f1C = (SineTable[((n * 760) & 0x1FF8) >> 1] * 19) >> 10;
        p->f1E = 0x4C;
        p->b28 = 0x10;
        p->flags = 2;
        n = s1->f3E;
        p->f20 = (SineTable[(n * 380 + 0x400) & 0xFFF] * 19) >> 10;
    }
    v = s1->f3E;
    if (v > 0) {
        s1->f3E = v - 1;
    }
    n = s1->f3E;
    if (n % 10 == 0) {
        dmg = (f->flags & 0xFF00) == 0x1200 ? s3->dmgEnemy : s3->dmg;
        ApplyAreaDamage(f, (u8 *)s0, s3->f1C, dmg, 0x30001100);
    }
    if (s1->f3E <= 0) {
        f->state = 0x1F;
    }
tail:
    StartModelEffectThunk((u32)s1, (u8 *)s0, s3->f10, 0);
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
u32 DrainBeamState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s2 = s1;
    ProjKind *s5 = s1->proj;
    u8 *s6 = (u8 *)&s1->f48;
    u32 st = f->state;
    Actor *s3, *s0;
    FileSlot *node;
    SlotList *lst;
    ActorDef *rec;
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
        if (s1->f48 == 0) {
            return 2;
        }
    }
    goto generic;

start:
    ClearParticleList(s6);
    s3 = (Actor *)(u8 *)CurrentScene[0]->field38;
    if (!(s3->stateFlags & 4)) {
        return 2;
    }
    s0 = (Actor *)((Fsm *)s3->f4C)->obj;
    s1->f3E = (GetRandomNumber() & 0x1F) + 0x50;
    ang = s0->rotY;
    s1->f18 = 0;
    s1->f1A = 0;
    s1->f1C = 0;
    s1->f00 = s0->x;
    s1->f04 = s0->y;
    s1->f08 = s0->z;
    sv = SineTable[ang & 0xFFF];
    ang2 = (s16)ang + 0x400;
    s1->f00 = s1->f00 - ((sv * 3) >> 3);
    sv = SineTable[ang2 & 0xFFF];
    s1->f08 = s1->f08 - ((sv * 3) >> 3);
    rec = s3->def;
    hp = rec->f24;
    if (hp < 0xB) {
        if ((f->flags & 0xFF00) == 0x1200) {
            EndOrbitingSparks(s1);
        }
        return 2;
    }
    rec->f24 = hp - 10;
    f->state = 0x1B;

scan:
    lst = (SlotList *)VisibleObjectList;
    node = lst->head;
    lst->cur = node;
    while (node != NULL) {
        s0 = (Actor *)node->obj;
        if ((u8)GetObjectVisibility(s0) != 0 && (u32)ApproxDistanceXZ(s2, s0) < 0x200) {
            s1->f3E = 1;
            break;
        }
        lst = (SlotList *)VisibleObjectList;
        if (lst->cur != 0) {
            lst->cur = lst->cur->next;
        }
        node = ((SlotList *)VisibleObjectList)->cur;
    }
    AllocActorParticle((Actor *)s2, s6);
    s2->f10 = (s2->f10 + 0x40) & 0xFFF;
    s2->f12 = (s2->f12 + 0x4A) & 0xFFF;
    s2->f14 = (s2->f14 + 0x5E) & 0xFFF;

generic:
    if (f->state == 0x1F) {
        goto draw;
    }
    n = s1->f3E;
    if (n > 0) {
        s1->f3E = n - 1;
        if ((s16)(n - 1) > 0) {
            goto spawn;
        }
    }
    ApplyAreaDamage(f, (u8 *)s2, s5->f1C, s5->dmg, 0x100);
    CreateEffectEmitter(s2, s5->effect);
    f->state = 0x1F;
spawn:
    StartModelEffectThunk((u32)s1, (u8 *)s2, s5->f10, 0);
draw:
    DrawActorParticles((Actor *)s2, NULL, s6, (u8 *)s1);
    return 0;
}

// 0x800BCADC
/* Finds the nearest visible object (GetObjectVisibility of at least 2) of the list VisibleObjectList to the actor `a` within a distance of 0x3C00
 * and a viewing cone of +-0xAA around the actor's angle (halfword 0x12). Stores the angle to it in *ang and the object in
 * *obj. Returns 1 when one was found, else 0. */
u32 FindObjectInViewCone(Actor *a, u16 *ang, u8 **obj)
{
    u32 best = (u32)-1;
    u32 found = 0;
    SlotList *lst = (SlotList *)VisibleObjectList;
    FileSlot *node = (FileSlot *)lst->head;
    u8 *o;
    u32 d;
    s32 an, df;

    lst->cur = node;
    while (node != NULL) {
        o = node->obj;
        if ((u8)GetObjectVisibility(o) >= 2) {
            d = ApproxDistanceXZ(a, o);
            if (d < 0x3C00 && d < best) {
                an = GetDirectionAngleXZ(a, o);
                df = GetAngleDifference((s16)an, (s16)a->rotY);
                if ((df < 0 ? -df : df) < 0xAA) {
                    best = d;
                    found = 1;
                    *ang = an;
                    *obj = o;
                }
            }
        }
        lst = (SlotList *)(u8 *)VisibleObjectList;
        if (((u32)lst->cur) != 0) {
            lst->cur = lst->cur->next;
        }
        node = ((SlotList *)VisibleObjectList)->cur;
    }
    return found;
}

// 0x800BCC48
/* State function of the player's guided projectile / "smart" throw (probably): the object follows the player's target
 * (pl+0x4C) record: state 3 starts the particle list and the heading GuidedHeading (zero), state 0x1B copies the target block
 * (0x34 bytes) onto itself each frame, moves 13/32 of the sine table in front of the target, looks for the nearest visible object
 * in its viewing cone (FindObjectInViewCone) and turns the steering heading GuidedHeading towards it by 16 per frame (or back to zero), then
 * flies 32 steps of MoveActorOfSlot per frame at the speed of the heading (homing speed 512 towards the object), leaving a particle
 * every 8th step (BeamStepCounter), and reacts to a hit (ApplyHitRecord; hit class 0x900 starts NotifyPlayerOfSlotTarget). The player pays one
 * point of the record halfword 0x24 each time the countdown 2 ends; it ends when the pad mask in PadPorts[0].maskA[BTN_SQUARE] is pressed or the
 * points are used up (state 0x1F). Returns 0 (running) or 2 (done, or the player has no target). */
u32 GuidedProjectileState(Fsm *f)
{
    FxObj *s3 = (FxObj *)f->obj;
    FxObj *s0 = s3;
    Actor *s7 = (Actor *)CurrentScene[0]->field38;
    Fsm *tslot = (Fsm *)s7->f4C;
    ProjKind *fp = s3->proj;
    u8 *s1;
    u8 *s6 = (u8 *)&s3->f48;
    s32 pos[3];
    s16 heading;
    u8 *near_obj;
    u32 st;
    s32 i, cur, dx, dz, dist, d, mask;
    MoveOut out;
    Particle *p;
    s32 sv;

    if (tslot == NULL) {
        return 2;
    }
    st = f->state;
    s1 = tslot->obj;
    if (st == 0x1B) {
        goto run;
    }
    if (st < 0x1C) {
        if (st != 3) {
            goto draw;
        }
        ClearParticleList(s6);
        s3->f3E = 1;
        GuidedHeading = 0;
        if (s7->def->f24 <= 0) {
            return 2;
        }
        f->state = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (s3->f48 == 0) {
            return 2;
        }
    }
    goto draw;

run:
    CopyBytes(s0, s1, 0x34);
    s0->f20 = 0;
    s0->f22 = 0;
    s0->f24 = 0;
    BeamTickCounter = BeamTickCounter + 1;
    if ((BeamTickCounter & 3) == 0) {
        PlaySoundAtPosition((const s32 *)s0, 0x52);
    }
    {
        u16 a3 = s0->f12;

        sv = SineTable[a3 & 0xFFF];
        s0->f00 = s0->f00 + ((sv * 13) >> 5);
        s0->f04 = (u32)s0->f04 + 0x100;
        sv = SineTable[((s16)a3 + 0x400) & 0xFFF];
        s0->f08 = s0->f08 + ((sv * 13) >> 5);
        pos[0] = s0->f00;
        pos[1] = (u32)s0->f04;
        pos[2] = s0->f08;
        heading = a3;
    }
    near_obj = NULL;
    if ((u16)FindObjectInViewCone((u8 *)s0, (u16 *)&heading, &near_obj) != 0) {
        d = GetAngleDifference(heading, (s16)s0->f12);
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
        dx = ((Actor *)near_obj)->x - (s32)s0->f00;
        dz = ((Actor *)near_obj)->z - (s32)s0->f08;
        dist = SquareRoot0(dx * dx + dz * dz);
        if (dist == 0) {
            dist = 1;
        }
        s0->f1C = (dz << 9) / dist;
        s0->f1A = 0;
        s0->f18 = (dx << 9) / dist;
        heading = s0->f12 - (u16)GuidedHeading;
    } else {
        u16 v1 = s0->f12 - (u16)GuidedHeading;

        s0->f18 = SineTable[v1 & 0xFFF] >> 3;
        heading = v1;
        s0->f1A = 0;
        s0->f1C = SineTable[((s16)v1 + 0x400) & 0xFFF] >> 3;
    }
    for (i = 0; i < 0x20; i++) {
        MoveActorOfSlot(f, (Actor *)s0, &out);
        if (BeamStepCounter == 7) {
            p = AllocActorParticle((Actor *)s0, s6);
            if (p != NULL) {
                p->b28 = 2;
                p->b29 = 0x54;
                p->x = s0->f00 - pos[0];
                p->y = 0;
                p->f08 = 0x400;
                p->f0A = 0;
                p->f0C = 0x1800 - (u16)heading;
                p->f10 = 0x40;
                p->f12 = 0x200;
                p->flags = 0xD;
                p->z = s0->f08 - pos[2];
            }
            BeamStepCounter = 0;
        }
        BeamStepCounter = BeamStepCounter + 1;
        if (out.h0 != 0) {
            ApplyHitRecord((u32 *)&out, f, (u8 *)s0, fp);
            if (out.f08 != NULL && (((Fsm *)out.f08)->flags & 0xFF00) == 0x900) {
                NotifyPlayerOfSlotTarget((ContactRec *)&out, 0);
            }
            break;
        }
    }
    if (s3->f3E > 0) {
        s3->f3E = (u16)s3->f3E - 1;
    }
    if (s3->f3E == 0) {
        ActorDef *rec = s7->def;

        rec->f24 = rec->f24 - 1;
        s3->f3E = 2;
    }
    mask = PadHeldState[0] & PadPorts[0].maskA[BTN_SQUARE];
    if (mask != 0 || s7->def->f24 <= 0) {
        f->state = 0x1F;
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
u32 BouncingThrownObjectState(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s0 = s1;
    ProjKind *s3 = s1->proj;
    u8 *s4 = (u8 *)&s1->f48;
    u32 st = f->state;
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
        if ((f->flags & 0xFF00) == 0x1200) {
            CreateOrbitingSparks(s1);
        }
        s1->f3E = (GetRandomNumber() & 0x1F) + 0x50;
        f->state = 0x1B;
        goto move;
    }
    if (st == 0x1D) {
        if (s3->f10 == 0) {
            AllocActorParticle((Actor *)s1, s4);
        }
    }
    goto count;

move:
    r = StepBouncingObject(f, (u8 *)s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        f->state = 0x1D;
    } else if (r == 2) {
        s1->f3E = 1;
        f->state = 0x1D;
    }
    AllocActorParticle((Actor *)s0, s4);
    s0->f10 = (s0->f10 + 0x40) & 0xFFF;
    s0->f12 = (s0->f12 + 0x4A) & 0xFFF;
    s0->f14 = (s0->f14 + 0x5E) & 0xFFF;
count:
    if (s1->f3E > 0) {
        s1->f3E = (u16)s1->f3E - 1;
        if (s1->f3E > 0) {
            goto spawn;
        }
    }
    if ((f->flags & 0xFF00) == 0x1200) {
        EndOrbitingSparks(s0);
    }
    f->state = 3;
    f->w08 = s3->f04;
spawn:
    if (s3->f10 != 0) {
        StartModelEffectThunk((u32)s1, (u8 *)s0, s3->f10, 0);
    }
    DrawActorParticles((Actor *)s0, NULL, s4, (u8 *)s1);
    return 0;
}

// 0x800BD428
/* Goes through the list ObjectQueue and for every entry of class 0x500 that is not in state 0x19 and has a block record (object
 * +0x38): mode 1 hits it with ApplyHit (0x200, 0xC), any other mode sets the byte 0xA of that record to 8. */
void HitOrAlertAllEnemies(u32 mode)
{
    SlotList *lst = (SlotList *)ObjectQueue;
    FileSlot *node = (FileSlot *)lst->head;
    u8 *next;
    EnemyRec *rec;

    lst->cur = node;
    while (node != NULL) {
        next = (u8 *)node->next;
        if ((node->flags & 0xFF00) == 0x500 && node->state != 0x19) {
            rec = (EnemyRec *)((EnemyObj *)node->obj)->f38;
            if (rec != NULL) {
                if ((mode & 0xFFFF) == 1) {
                    ApplyHit((FileSlot *)node, NULL, 0x200, 0xC);
                } else {
                    rec->f0A = 8;
                }
            }
        }
        node = (FileSlot *)next;
    }
}

// 0x800BD4EC
/* State function of the screen colour sweep (probably): state 3 sets the flag 0x200 in GameStateFlags, a timer of 0x1E, applies
 * HitOrAlertAllEnemies(0), copies the three words ScaleVectors..78 into ScaleVectors[24]..D8 and goes to state 0x1C; state 0x1C counts the timer
 * down and adds 0xFA / 0x50 / 0xFA to the three words every frame; when the timer is over it applies HitOrAlertAllEnemies(1), clears
 * the flag again and returns 2. Returns 0 (running) or 2 (done). */
u32 ScreenColourSweepState(Fsm *f)
{
    FxObj *o = (FxObj *)f->obj;
    u32 st = f->state;

    if (st == 0x1C) {
        if (o->f3E > 0) {
            o->f3E = (u16)o->f3E - 1;
        }
        ScaleVectors[24] = ScaleVectors[24] + 0xFA;
        ScaleVectors[26] = ScaleVectors[26] + 0xFA;
        ScaleVectors[25] = ScaleVectors[25] + 0x50;
        if (o->f3E > 0) {
            return 0;
        }
        HitOrAlertAllEnemies(1);
        GameStateFlags[0] = GameStateFlags[0] & ~0x200;
        return 2;
    }
    if (st == 3) {
        GameStateFlags[0] = GameStateFlags[0] | 0x200;
        o->f3E = 0x1E;
        HitOrAlertAllEnemies(0);
        ScaleVectors[24] = ScaleVectors[0];
        ScaleVectors[25] = ScaleVectors[1];
        ScaleVectors[26] = ScaleVectors[2];
        f->state = 0x1C;
    }
    return 0;
}

// 0x800BD624
/* State function of a bouncing thrown object, variant of BouncingThrownObjectState without the class hook and the id check: state 3 sets a
 * countdown of 0x14 (state 0x1B), the bounce physics StepBouncingObject (result 1 / 2 -> state 0x1D, result 2 also countdown 1), a trail
 * particle and the spinning angles; when the countdown ends it restarts (state 3, pending argument = descriptor word 4). Spawns
 * the descriptor effect (StartModelEffectThunk) every frame. Returns 0. */
u32 BouncingThrownObjectState2(Fsm *f)
{
    FxObj *s1 = (FxObj *)f->obj;
    FxObj *s0 = s1;
    ProjKind *s3 = s1->proj;
    u8 *s4 = (u8 *)&s1->f48;
    u32 st = f->state;
    MoveOut out;
    u32 r;

    if (st == 3) {
        s1->f3E = 0x14;
        f->state = 0x1B;
        goto move;
    }
    if (st == 0x1B) {
        goto move;
    }
    goto count;

move:
    r = StepBouncingObject(f, (u8 *)s0, s3, &out) & 0xFFFF;
    if (r == 1) {
        f->state = 0x1D;
    } else if (r == 2) {
        s1->f3E = 1;
        f->state = 0x1D;
    }
    s0->f10 = (s0->f10 + 0x40) & 0xFFF;
    s0->f12 = (s0->f12 + 0x4A) & 0xFFF;
    s0->f14 = (s0->f14 + 0x5E) & 0xFFF;
    AllocActorParticle((Actor *)s0, s4);
count:
    if (s1->f3E > 0) {
        s1->f3E = (u16)s1->f3E - 1;
        if (s1->f3E > 0) {
            goto spawn;
        }
    }
    f->state = 3;
    f->w08 = s3->f04;
spawn:
    StartModelEffectThunk((u32)s1, (u8 *)s0, s3->f10, 0);
    DrawActorParticles((Actor *)s0, NULL, s4, (u8 *)s1);
    return 0;
}

// 0x800BD78C
/* State function of the player's held beam weapon (probably): every frame the object is put at the player's hand
 * (player record +0x1108) with the player's angles, a direction is built (in the special camera mode 0x4B a point 0x3C0 in front of
 * the camera, otherwise 0x1E in front of the player's view) and the beam is traced in 33 steps of MoveActorOfSlot from the start
 * position, leaving one particle per free step (green with descriptor id 0x73, red otherwise). A hit object gets ApplyHit
 * (every 160 frames for hit type 6, or - depending on the game mode CurrentLevelNumber / AreaVariant - with kind 0xD), then the start
 * position is restored. The beam ends when the pad mask PadPorts[0].maskA[BTN_SQUARE] was held for 0x3C frames or the player's state flags 0x20 /
 * 0x2000 are set or his halfword 0x46 is below 2 (clears the flags 0x88 of the record halfword 0, state 0x1F); every 6th frame it calls
 * ApplyPlayerDamageOrHeal(1). State 0x1F waits for the particle list to run out and returns 2. Returns 0 (running) or 2 (done). */
u32 HeldBeamWeaponState(Fsm *f)
{
    FxObj *s3 = (FxObj *)f->obj;
    FxObj *fp = s3;
    u8 *list = (u8 *)&s3->f48;
    ProjKind *s7 = s3->proj;
    u32 st = f->state;
    Actor *s4;
    MocapObj *rec;
    CameraBlock *cam;
    s16 ang[4], vb[4];
    s32 tgt[3], start[3];
    MoveOut out;
    u16 i;
    Particle *p;
    Fsm *hit;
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
        s3->f3E = 0;
        f->state = 0x1B;
        goto run;
    }
    if (st == 0x1F) {
        if (s3->f48 == 0) {
            return 2;
        }
    }
    goto draw;

run:
    s4 = (Actor *)(u8 *)CurrentScene[0]->field38;
    rec = s4->mocap;
    s3->f00 = rec->pt[1].x;
    s3->f04 = rec->pt[1].y;
    s3->f08 = rec->pt[1].z;
    s3->f10 = (u16)s4->rotX;
    s3->f12 = (u16)s4->rotY;
    s3->f14 = (u16)s4->rotZ;
    cam = (CameraBlock *)GetCameraBlock();
    if (cam->f86 == 0x4B) {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x3C0;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = cam->f10 & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[1] = cam->f12 & 0xFFF;
        ang[2] = cam->f14 & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        tgt[0] = cam->x + vb[0];
        tgt[1] = cam->y + vb[1];
        tgt[2] = cam->z + vb[2];
        vb[0] = (tgt[0] - (s32)s3->f00) >> 5;
        vb[1] = (tgt[1] - s3->f04) >> 5;
        vb[2] = (tgt[2] - (s32)s3->f08) >> 5;
        s3->f18 = vb[0];
        s3->f1A = vb[1];
        s3->f1C = vb[2];
    } else {
        vb[0] = 0;
        vb[1] = 0;
        vb[2] = 0x1E;
        ang[1] = 0;
        ang[2] = 0;
        ang[0] = ((u16)s4->moveX + (u16)s4->rotX - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
        ang[0] = 0;
        ang[2] = 0;
        ang[1] = ((u16)s4->moveY + (u16)s4->rotY - 0x800) & 0xFFF;
        RotateVectorByAngles(ang, vb, vb);
    }
    start[0] = s3->f00;
    start[1] = (u32)s3->f04;
    start[2] = s3->f08;
    for (i = 0; i < 0x21; i++) {
        MoveActorOfSlot(f, (Actor *)s3, &out);
        if (out.h0 == 0) {
            p = AllocActorParticle((Actor *)s3, list);
            if (p != NULL) {
                p->x = s3->f00 - start[0];
                p->y = (u32)s3->f04 - start[1];
                p->f10 = 0x20;
                p->f12 = 0x20;
                p->z = s3->f08 - start[2];
                if (s7->f10 == 0x73) {
                    p->r = 0;
                    p->g = (GetRandomNumber() & 0x7F) + 0x64;
                } else {
                    p->r = (GetRandomNumber() & 0x7F) + 0x64;
                    p->g = 0;
                }
                p->b = 0;
            }
            continue;
        }
        hit = (Fsm *)out.f08;
        if (hit == NULL) {
            break;
        }
        n = fp->f3E;
        if (out.h0 == 6 && n % 160 == 0) {
            EnemyObj *hrec = (EnemyObj *)hit->obj;

            if (s7->f10 == 0x73) {
                a2 = 1;
                if (hrec->data->f16 & 0x80) {
                    a2 = 2;
                }
            } else {
                a2 = 2;
            }
            ApplyHit(hit, f, a2, 5);
            break;
        }
        c = CurrentLevelNumber[0];
        if (s7->f10 == 0x73) {
            if (c == 0 || (u32)(c - 0x10) < 2 || AreaVariant[0] != 1) {
                break;
            }
        } else {
            if (c != 0 && !((u32)(c - 0x10) < 2) && AreaVariant[0] == 1) {
                break;
            }
        }
        ApplyHit(hit, f, 0, 0xD);
        break;
    }
    s3->f00 = start[0];
    s3->f04 = start[1];
    s3->f08 = start[2];
    n = (u16)fp->f3E + 1;
    fp->f3E = n;
    if ((PadPorts[0].maskA[BTN_SQUARE] & PadHeldState[0]) == 0 || (s16)n < 0x3C) {
        c = s4->stateFlags & 0x2020;
        if (!(c == 0x20 || c == 0x2000 || s4->f46 < 2)) {
            goto tick;
        }
    }
    {
        u16 *r2 = s4->f68;

        *r2 = *r2 & 0xFF77;
        f->state = 0x1F;
        StopAllSourceSounds(s3);
    }
tick:
    if (fp->f3E % 6 == 0) {
        ApplyPlayerDamageOrHeal(1);
    }
draw:
    tex = GetTextureOffset(6);
    UpdateParticleChain(list, s7->fn);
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
    Vehicle *owner = owner_;
    Actor *tgt_slot = (Actor *)(u32)tgt_;
    u32 kind = kind_;
    ProjKind *rec;
    Fsm *slot;
    FxObj *obj;
    s16 vel[4];
    s16 ang[4];
    Vec3 d;
    CameraBlock *cam;
    Actor *tobj;
    s32 m;

    if ((kind & 0xFFFF) >= 0x18) {
        kind = kind_ - 2;
    }
    rec = (ProjKind *)ProjectileKinds + (kind & 0xFFFF);
    slot = AllocFileSlot((FileCb)rec->w00, -1);
    if (slot == NULL) {
        return NULL;
    }
    slot->flags = kind | 0x1000;
    if (rec->flags & 1) {
        InitSlotObject(slot);
    }
    obj = (FxObj *)slot->obj;
    obj->f00 = pos[0];
    obj->f04 = pos[1];
    obj->f08 = pos[2];
    obj->f10 = owner->f10;
    obj->f12 = (u16)owner->f12;
    obj->f20 = 0;
    obj->f22 = 0;
    obj->f24 = 0;
    obj->f18 = 0;
    obj->f1A = 0;
    obj->f1C = 0;
    obj->f14 = owner->f14;
    vel[0] = rec->f10;
    vel[1] = rec->f16;
    vel[2] = (u16)rec->f18;

    if (tgt_slot != NULL) {
        if (tgt_slot->f8C > 0) {
            slot->flags = (u8)slot->flags | 0x1200;
            EmptyPlayerEnergy((Actor *)tgt_slot);
        }
        if (rec->flags & 0x10) {
            if ((PadPorts[0].maskA[BTN_SQUARE] & PadHeldState[0]) == 0) {
                LastHeldButtons = PadPorts[0].held;
            }
            m = LastHeldButtons;
            vel[0] = m < 9 ? (u32)(m * vel[0]) >> 3 : vel[0];
            vel[1] = m < 9 ? (u32)(m * vel[1]) >> 3 : vel[1];
            vel[2] = m < 9 ? (u32)(m * vel[2]) >> 3 : vel[2];
        }
        if (tgt_slot->target != 0 && !(((u32)rec->fn) & 0x18)) {
            tobj = (Actor *)((Fsm *)tgt_slot->target)->obj;
            d.x = tobj->x - (u32)owner->x;
            d.y = tobj->y - (u32)owner->y;
            d.z = tobj->z - (u32)owner->z;
            goto aim;
        }
        cam = (CameraBlock *)GetCameraBlock();
        if (cam->f86 == 0x4B) {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = cam->f10 & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = cam->f12 & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        } else {
            ang[1] = 0;
            ang[2] = 0;
            ang[0] = ((u16)tgt_slot->moveX + owner->f10 - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
            ang[0] = 0;
            ang[2] = 0;
            ang[1] = ((u16)tgt_slot->moveY + (u16)owner->f12 - 0x800) & 0xFFF;
            RotateVectorByAngles(ang, vel, vel);
        }
    } else {
        Actor *pl = (Actor *)CurrentScene[0]->field38;

        slot->flags = (u8)slot->flags | 0x400;
        if (!(rec->flags & 8)) {
            s32 up = (pl->stateFlags & 4) ? 0x100 : 0x200;

            d.x = (u32)pl->x - pos[0];
            d.y = (u32)pl->y - pos[1] + up;
            d.z = (u32)pl->z - pos[2];
            goto aim;
        } else {
            s32 sp_ = rec->f18;
            s32 s1 = SineTable[(u16)owner->f12 & 0xFFF];
            s32 c1 = SineTable[(owner->f12 + 0x400) & 0xFFF];
            s32 w = (s16)rec->f10;

            vel[0] = ((sp_ * s1) >> 12) + ((w * c1) >> 12);
            vel[2] = ((sp_ * c1) >> 12) + ((w * s1) >> 12);
            vel[1] = rec->f16;
        }
    }
    goto check;

aim:
    NormalizeAndClampVector(&d);
    vel[0] = (d.x * rec->f18) / 4096;
    vel[1] = (d.y * rec->f18) / 4096;
    vel[2] = (d.z * rec->f18) / 4096;

check:
    if ((vel[0] < 0 ? -vel[0] : vel[0]) >= 0x3E8 || (vel[2] < 0 ? -vel[2] : vel[2]) >= 0x3E8) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    obj->f18 = vel[0];
    obj->f1A = vel[1];
    obj->f1C = vel[2];
    obj->f28 = (u16)owner->f28;
    obj->f2C = ((u32)owner->f2C);
    obj->f30 = ((u32)owner->f30);
    if ((s16)rec->effect != 0) {
        PlaySoundAtPosition((const s32 *)obj, rec->effect & 0xFFFF);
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
    SlotList *lst = (SlotList *)ObjectQueue;
    FileSlot *node = (FileSlot *)lst->head;
    u32 kind = kind_ & 0xFFFF;
    EnemyObj *o;
    u32 d;
    u32 ok;

    lst->cur = node;
    while (node != NULL) {
        o = (EnemyObj *)node->obj;
        d = ApproxDistanceXZ(o, obj);
        if (d < (u16)range && d < best) {
            EnemyRec *rec = o->data;

            ok = 1;
            switch (kind) {
            case 0:
                ok = 1;
                break;
            case 1:
                ok = IsValidMeleeTarget((FileSlot *)node);
                break;
            case 2:
                ok = rec->f16 >> 7;
                break;
            case 3:
                ok = rec->f16 & 1;
                break;
            case 4:
                ok = (rec->f16 & 0x81) == 0;
                break;
            default:
                ok = 1;
                break;
            }
            if ((u16)(o->f52 - 0x400) < 0x801) {
                ok = 0;
            }
            if ((u16)IsEnemyDeadOrMissing((FileSlot *)node) != 0) {
                ok = 0;
            }
            if (node->state == 0x19) {
                ok = 0;
            }
            if (excl != NULL) {
                if ((u16)IsSlotKindListed(excl, (FileSlot *)node) != 0) {
                    ok = 0;
                }
            }
            if ((u16)ok != 0) {
                best = d;
                res = (u8 *)node;
            }
        }
        lst = (SlotList *)(u8 *)ObjectQueue;
        if (((u32)lst->cur) != 0) {
            lst->cur = lst->cur->next;
        }
        node = ((SlotList *)ObjectQueue)->cur;
    }
    return res;
}
