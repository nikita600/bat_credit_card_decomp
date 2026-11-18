/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C8E50-0x800CA5D8: hypothetical source file overlay2/damage.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/damage.h"
#include "core/mapquery.h"
#include "core/unpack.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/pickups.h"
#include "overlay2/player.h"

// 0x800C8E50
/* Applies a hit of `amount` to the slot `target` from the slot `src` (probably): the target must be in a state of at least 0x14.
 * Depending on the source class (0x100 player: by his flag 0x2000000 the type 1 or 3; 0x400 / 0x1200 / 0x1000 shots: type 2 and the
 * shot's own damage index GetShotDamageIndex) it calls the reaction of the target class (0x100: SetHitReactionSpeeds unless HasZeroKindLimit
 * refuses; 0x500: unless IsEnemyDeadOrMissing, with the damage scaled by ScaleDamageByLevelRecord, EnemyHitReaction). If the target is in a state 5..14
 * the amount is added to the damage on its state stack, else the old state and the amount are pushed and the state `newst` is set. */
void ApplyHit(FileSlot *target, FileSlot *src, int amount_, int newst_)
{
    u32 s4 = amount_;
    u32 s6 = newst_;
    u32 s3 = 3;
    s32 s5 = -1;
    u8 *s2 = NULL;
    u32 cls;
    u32 st;
    u32 sp;

    if (target == NULL) {
        return;
    }
    if (FLD16(target, 0x32) < 0x14) {
        return;
    }
    if (src != NULL) {
        cls = FLD16(src, 0x36) & 0xFF00;
        switch (cls) {
        case 0x500:
        case 0x300:
        case 0x1900:
        case 0x1A00:
            s2 = (u8 *)FLD32(src, 0x38);
            break;
        case 0x100:
            s2 = (u8 *)FLD32(src, 0x38);
            s3 = (FLD32(s2, 0x58) >> 25) & 1;
            break;
        case 0x400:
        case 0x1200:
        case 0x1000:
            s5 = GetShotDamageIndex(FLD16(src, 0x36) & 0xFF);
            s3 = 2;
            s2 = (u8 *)FLD32(src, 0x38);
            break;
        default:
            break;
        }
    }
    cls = FLD16(target, 0x36) & 0xFF00;
    if (cls == 0x100) {
        if ((u16)HasZeroKindLimit(target) != 0) {
            return;
        }
        SetHitReactionSpeeds((Actor *)s2, target, src, (s16)s5, s4 & 0xFFFF, s6 & 0xFFFF);
    } else if (cls == 0x500) {
        if ((u16)IsEnemyDeadOrMissing(target) != 0) {
            return;
        }
        if ((s3 & 0xFF) != 3) {
            s4 = ScaleDamageByLevelRecord(target, s3 & 0xFF, s4 & 0xFFFF);
        }
        EnemyHitReaction((Actor *)s2, target, src, (s16)s5, s4 & 0xFFFF);
    }
    st = FLD16(target, 0x32);
    if (st - 5 < 0xA) {
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp - 1;
        FLD32(target, 0xC + ((sp - 1) & 0xFFFF) * 4) = (FLD32(target, 0xC + ((sp - 1) & 0xFFFF) * 4) + s4) & 0xFFFF;
        FLD16(target, 0x30) = sp;
    } else {
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp + 1;
        FLD32(target, 0xC + sp * 4) = FLD16(target, 0x32);
        sp = FLD16(target, 0x30);
        FLD16(target, 0x30) = sp + 1;
        FLD32(target, 0xC + sp * 4) = s4 & 0xFFFF;
        FLD16(target, 0x32) = s6;
    }
}

// 0x800C90DC
/* Damage falloff: amount * (1 - dist / (2 * radius)), at least 1. dist and radius in world units (distance is 12 bit fixed point
 * of radius * 2). Returns the damage (16 bit). */
u32 ComputeDamageFalloff(u32 amount, u32 radius, u32 dist)
{
    u32 q = (dist << 12) / (radius << 1);
    u32 r = ((0x1000 - q) * amount) >> 12;

    if (r == 0) {
        r = 1;
    }
    return r & 0xFFFF;
}

// 0x800C9120
/* Area damage around the object `vo` (source slot `vs`) with the radius `radius` and the damage `dmg`: first the visual
 * CheckEdgeModelRecords, then every target within the radius gets ApplyHit with the falloff ComputeDamageFalloff: the class 0x300 / 0x1900 /
 * 0x1A00 objects of the world lists WorldObjects (unless flag 1; with flag 0x20000000 they get kind 0xD, else 5), the enemies of
 * ObjectQueue (unless flag 0x10; with flag 0x20000000 those whose record word 0x14 has bits 0x810000 are skipped; kind 0xC with
 * 0x10000000, else 0xE), the class 0x900 objects of VisibleObjectList (unless flag 0x1000; kind 0xE) and the player (unless flag 0x100; kind
 * 0xC / 0xE, plus SetHitReactionSpeeds). Returns the number of targets hit. */
int ApplyAreaDamage(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z)
{
    u32 count = 0;
    u32 w;
    u32 fp;
    u32 s2;
    u8 *s1;
    u8 *s0;
    u8 *lst;
    u32 cls;
    s32 d;
    u32 dm;
    u8 *o;

    CheckEdgeModelRecords((const s32 *)vo, (s16)radius);
    if (!(z & 1)) {
        if (WorldObjectCount > 0) {
            fp = z & 0x20000000;
            for (w = 0; (w & 0xFFFF) < WorldObjectCount; w++) {
                s1 = (u8 *)WorldObjects + (w & 0xFFFF) * 1704;
                s0 = (u8 *)FLD32(s1, 0x670);
                FLD32(s1, 0x678) = (u32)s0;
                while (s0 != NULL) {
                    cls = FLD16(s0, 0x36) & 0xFF00;
                    if ((cls == 0x300 || cls == 0x1900 || cls == 0x1A00) && FLD16(s0, 0x32) != 0x19) {
                        o = (u8 *)FLD32(s0, 0x38);
                        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            if (fp) {
                                ApplyHit((FileSlot *)s0, vs, 0, 0xD);
                            } else {
                                ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, 5);
                            }
                            count++;
                        }
                    }
                    if (FLD32(s1, 0x678) != 0) {
                        FLD32(s1, 0x678) = FLD32((u8 *)FLD32(s1, 0x678), 0);
                    }
                    s0 = (u8 *)FLD32(s1, 0x678);
                }
            }
        }
    }
    if (!(z & 0x10)) {
        lst = (u8 *)ObjectQueue;
        s0 = (u8 *)FLD32(lst, 0);
        if (s0 != NULL) {
            fp = z & 0x20000000;
            s2 = z & 0x10000000;
            FLD32(lst, 8) = (u32)s0;
            while (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x500 && FLD16(s0, 0x32) != 0x19) {
                    o = (u8 *)FLD32(s0, 0x38);
                    if (!(fp && (FLD32((u8 *)FLD32(o, 0x34), 0x14) & 0x810000))) {
                        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, s2 ? 0xC : 0xE);
                            count++;
                        }
                    }
                }
                lst = (u8 *)ObjectQueue;
                if (FLD32(lst, 8) != 0) {
                    FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
                }
                s0 = (u8 *)FLD32((u8 *)ObjectQueue, 8);
            }
        }
    }
    if (!(z & 0x1000)) {
        lst = (u8 *)VisibleObjectList;
        s0 = (u8 *)FLD32(lst, 0);
        if (s0 != NULL) {
            FLD32(lst, 8) = (u32)s0;
            while (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x900 && FLD16(s0, 0x32) != 0x19) {
                    o = (u8 *)FLD32(s0, 0x38);
                    d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
                    if (!(radius < d)) {
                        dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                        ApplyHit((FileSlot *)s0, vs, dm & 0xFFFF, 0xE);
                        count++;
                    }
                }
                lst = (u8 *)VisibleObjectList;
                if (FLD32(lst, 8) != 0) {
                    FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
                }
                s0 = (u8 *)FLD32((u8 *)VisibleObjectList, 8);
            }
        }
    }
    if (!(z & 0x100)) {
        FileSlot *pl = (FileSlot *)CurrentScene[0];

        o = (u8 *)FLD32(pl, 0x38);
        d = ApproxDistance2D(FLD32(o, 0) - FLD32(vo, 0), FLD32(o, 8) - FLD32(vo, 8));
        if (!(radius < d)) {
            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d) & 0xFFFF;
            ApplyHit(pl, NULL, dm, (z & 0x10000000) ? 0xC : 0xE);
            count++;
            SetHitReactionSpeeds((Actor *)vo, pl, NULL, -1, 0, 0xE);
        }
    }
    return (s16)count;
}

// 0x800C95BC
/* Builds the collision box of a block record `rec` (halfwords 0x1C / 0x20 = extents, 0x22 / 0x26 = offsets) placed at the object
 * `obj` (position x at +0, z at +8) and turned by its yaw (halfword 0x12 in 8 sectors of 0x200). out = {x, z, width, depth}:
 * flag 2 snaps the box to the 0x200 grid, flag 1 gives it as it is, otherwise a 0x200 x 0x200 cell around the position. */
void BuildCollisionBox(u8 *obj, s16 *rec_, s32 *out, u32 flags)
{
    u8 *rec = (u8 *)rec_;
    s32 ang = (s16)FLD16(obj, 0x12);
    s32 t1, t2, t4, t5;
    s32 px, pz;
    s32 sector;

    if (ang < 0) {
        ang += 0x1FF;
    }
    sector = (ang >> 9) & 7;
    px = FLD32(obj, 0);
    pz = FLD32(obj, 8);
    switch (sector) {
    case 4:
        t4 = (s16)FLD16(rec, 0x1C);
        t5 = (s16)FLD16(rec, 0x20);
        t1 = px - (s16)FLD16(rec, 0x22);
        t2 = pz - (s16)FLD16(rec, 0x26);
        break;
    case 1:
    case 2:
    case 3:
        t5 = (s16)FLD16(rec, 0x1C);
        t2 = pz - (s16)FLD16(rec, 0x22);
        t1 = px + (s16)FLD16(rec, 0x26) - (s16)FLD16(rec, 0x20);
        t4 = (s16)FLD16(rec, 0x20);
        break;
    case 0:
        t4 = (s16)FLD16(rec, 0x1C);
        t1 = px + (s16)FLD16(rec, 0x22) - t4;
        t5 = (s16)FLD16(rec, 0x20);
        t2 = pz + (s16)FLD16(rec, 0x26) - t5;
        break;
    default:
        t4 = (s16)FLD16(rec, 0x20);
        t5 = (s16)FLD16(rec, 0x1C);
        t2 = pz + (s16)FLD16(rec, 0x22) - t5;
        t1 = px - (s16)FLD16(rec, 0x26);
        break;
    }
    if (flags & 2) {
        out[0] = t1 & ~0x1FF;
        out[1] = t2 & ~0x1FF;
        out[2] = (t4 + 0x1FF) & ~0x1FF;
        out[3] = (t5 + 0x1FF) & ~0x1FF;
    } else if (flags & 1) {
        out[0] = t1;
        out[1] = t2;
        out[2] = t4;
        out[3] = t5;
    } else {
        out[2] = 0x200;
        out[3] = 0x200;
        out[0] = px & ~0x1FF;
        out[1] = pz & ~0x1FF;
    }
}

// 0x800C9730
/* Looks for an object of the list `list` whose collision box (BuildCollisionBox with `kind`) contains the point `pos` (x, y, z)
 * and whose vertical range [y - extent, y + extent] (see the class dependent extent below) reaches within `margin` of the point
 * (the call counts the visited entries in VisitedEntryCount). Objects in state 0x19 are skipped; per class the extent and the footprint
 * kind come from: 0x100 player (model 6 extent, halved with the record flag 0x400), 0x500 enemies (flag 0x20000 skips them; model
 * extent, halved with the block flag 0x400, `kind` >> 4), 0x300 / 0x1900 / 0x1A00 (extent from the model entry, `kind` or 4),
 * 0x900 (`kind` >> 12, with mask bit 0x40000000 only when the object stands still). Returns the object, or NULL. */
void *FindObjectInBox(void *pos_, void *list, int kind_, u32 margin_)
{
    const s32 *pos = (const s32 *)pos_;
    u32 kind = kind_;
    u32 margin = margin_ & 0xFFFF;
    s32 fp = pos[0];
    s32 s5 = pos[1];
    s32 s6 = pos[2];
    u8 *node = (u8 *)FLD32(list, 0);
    u32 s7 = 0;
    u32 s3, s1;
    u8 *a0, *a1, *o, *a2;
    s32 box[4];
    s32 y, ytop, ybot;

    while (node != NULL) {
        VisitedEntryCount = VisitedEntryCount + 1;
        s3 = 0;
        s1 = 0;
        if (FLD16(node, 0x32) != 0x19) {
            switch (FLD16(node, 0x36) & 0xFF00) {
            case 0x900:
                s3 = (kind >> 12) & 0xF;
                o = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(o, 0x34);
                s1 = (s16)FLD16(a1, 0x1E);
                a0 = o;
                if (kind & 0x40000000) {
                    if ((s16)FLD16(o, 0x18) > 0 || (s16)FLD16(o, 0x1C) > 0 || (s16)FLD16(o, 0x1A) > 0) {
                        a0 = NULL;
                    }
                }
                break;
            case 0x300:
            case 0x1900:
            case 0x1A00:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(a0, 0x38);
                s1 = (s16)FLD16(a1, 0x1E);
                s3 = (((u8 *)FLD32(a0, 0x34))[9] & 8) ? (kind & 0xF) : 4;
                break;
            case 0x100:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)GetModelEntry(6);
                a2 = (u8 *)FLD32(a0, 0x68);
                if (a2 != NULL) {
                    s3 = (kind >> 8) & 0xF;
                    if (FLD16(a2, 0) & 0x400) {
                        s1 = (s16)FLD16(a1, 0x1E) / 2;
                    } else {
                        s1 = (s16)FLD16(a1, 0x1E);
                    }
                }
                break;
            case 0x500:
                a0 = (u8 *)FLD32(node, 0x38);
                a1 = (u8 *)FLD32(a0, 0x3C);
                s7 = (FLD32(a0, 0x58) >> 18) & 1;
                if (FLD32(a0, 0x58) & 0x20000) {
                    a0 = NULL;
                } else if (FLD32(a0, 0x38) != 0) {
                    s3 = (kind >> 4) & 0xF;
                    if (FLD16((u8 *)FLD32(a0, 0x38), 0) & 0x400) {
                        s1 = (s16)FLD16(a1, 0x1E) / 2;
                    } else {
                        s1 = (s16)FLD16(a1, 0x1E);
                    }
                }
                break;
            default:
                a0 = NULL;
                a1 = NULL;
                break;
            }
            if (a0 != NULL && s3 != 0) {
                y = (s32)FLD32(a0, 4);
                ytop = y + (s32)s1;
                ybot = y;
                if ((s7 & 0xFFFF) == 1) {
                    ybot = y - (s32)s1;
                    ytop = ybot + (s32)s1;
                }
                if ((u32)s5 < (u32)ytop && !((s32)(s5 + margin) < ybot)) {
                    BuildCollisionBox(a0, (s16 *)a1, box, s3);
                    if (box[0] < fp && fp < box[0] + box[2] && box[1] < s6 && s6 < box[1] + box[3]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        node = (u8 *)FLD32(node, 0);
    }
    return NULL;
}

// 0x800C9A64
/* Finds the object of class `cls` (0x100 or 0x500) in the list `list` (not `skip`) whose body capsules (six 16 byte sphere records at
 * +0x1158 of its record) are nearest to the point `pos` (GetDistance3D, nearer than 0x100). *outIdx receives the index of the last
 * capsule tested and *outHit 1 when the nearest capsule's bit (1 << (index + 6)) is set in the record halfword 0x11B8, else 0.
 * Returns the object. */
FileSlot *FindObjectByBodyCapsules(const s32 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit)
{
    u8 *lst = (u8 *)list;
    u8 *node = (u8 *)FLD32(lst, 0);
    u32 best = 0x100;
    u32 fp = 0;
    u8 *bestn = NULL;
    u8 *s1;
    u8 *v;
    s32 vec[4];
    u32 d;
    u32 i;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if ((FLD16(node, 0x36) & 0xFF00) == (cls & 0xFFFF) && node != (u8 *)skip) {
            u32 c = FLD16(node, 0x36) & 0xFF00;

            if (c == 0x100) {
                s1 = (u8 *)FLD32((u8 *)FLD32(node, 0x38), 0x68);
            } else if (c == 0x500) {
                v = (u8 *)FLD32(node, 0x38);
                s1 = (u8 *)FLD32(v, 0x38);
                if (((u8 *)FLD32(v, 0x34))[9] < 0x80) {
                    s1 = NULL;
                }
            } else {
                s1 = NULL;
            }
            if (s1 != NULL) {
                for (i = 0; i < 6; i++) {
                    u32 bit = 1u << (i + 6);

                    d = GetDistance3D(pos, (const s32 *)(s1 + 0x1158 + i * 16), vec);
                    fp = i;
                    if (d < best) {
                        bestn = node;
                        best = d;
                        if (FLD16(s1, 0x11B8) & bit) {
                            *outHit = 1;
                        } else {
                            *outHit = 0;
                        }
                    }
                }
            }
        }
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32(lst, 8);
    }
    *outIdx = fp;
    return (FileSlot *)bestn;
}

// 0x800C9C24
/* Weapon swing hit test of the player object `o` (probably): for the six weapon points whose bit is set in the halfword 0x11B8 of the
 * record (+0x68) - first the points as they are, then the midpoints between the points and their positions of the last frame (+0x98) -
 * it looks for an enemy (class 0x500) hit by the point (FindObjectByBodyCapsules); with none and a non-zero swing word (+0x2C of `wpn`) it checks the
 * wall (TestProbeAtPositionSimple) and plays the impact; with one it deals the damage (GetHitStrength, doubled for class 0x300 objects with
 * their word 0x14, none for a "killed" hit 1 which also sets the flag 0x100000 and the reaction 0xC), picks the impact effect
 * (CreateEffectEmitter) and applies the hit (ApplyHit). The hit bit is cleared and the target returned. Returns NULL when nothing was hit. */
FileSlot *TestWeaponSwingHit(Actor *o_, FileSlot *slot, Actor *wpn_)
{
    u8 *o = (u8 *)o_;
    u8 *wpn = (u8 *)wpn_;
    u8 *rec = (u8 *)FLD32(o, 0x68);
    u32 swing = FLD32(wpn, 0x2C);
    u32 pass, s5;
    u8 *s0, *s2;
    u32 fp;
    s32 mid[4];
    s32 *s1;
    u16 idx, hit, code;
    MoveOut mo;
    FileSlot *s3;
    u8 *s4 = NULL;
    u32 dmg;
    u32 cls;
    u32 a1;

    for (pass = 0; pass < 2; pass++) {
        s2 = rec;
        s0 = o;
        fp = 0;
        for (s5 = 0; s5 < 6; s5++, s2 += 0x10, s0 += 0x10, fp += 0x10) {
            u32 bit = 1u << s5;

            if (FLD16(rec, 0x11B8) & bit) {
                if (pass == 0) {
                    s1 = (s32 *)(rec + 0x10F8 + fp);
                } else {
                    mid[0] = ((s32)FLD32(s2, 0x10F8) + (s32)FLD32(s0, 0x98)) / 2;
                    mid[1] = ((s32)FLD32(s2, 0x10FC) + (s32)FLD32(s0, 0x9C)) / 2;
                    mid[2] = ((s32)FLD32(s2, 0x1100) + (s32)FLD32(s0, 0xA0)) / 2;
                    s1 = mid;
                }
                s3 = FindObjectByBodyCapsules(s1, ObjectQueue, 0x500, &idx, slot, &hit);
                if (s3 == NULL) {
                    if (swing != 0) {
                        TestProbeAtPositionSimple(&mo, (Actor *)slot, (const Vec3 *)s1, 2);
                        code = mo.h0;
                        if (!(FLD32(o, 0x58) & 0x100000) && code != 0) {
                            CreateEffectEmitter(s1, 0xB);
                            PlayRandomSoundOfThree(wpn);
                            StartActorMovement(rec);
                        }
                        idx = 6;
                    }
                } else {
                    cls = FLD16(s3, 0x36) & 0xFF00;
                    if (cls == 0x500 && (u16)IsEnemyDeadOrMissing(s3) == 1) {
                        return NULL;
                    }
                    dmg = GetHitStrength((Actor *)o);
                    if (cls == 0x300) {
                        if (FLD32((u8 *)FLD32(o, 0x68), 0x14) != 0) {
                            dmg = (dmg & 0xFFFF) << 1;
                        }
                    }
                    if (cls == 0x500) {
                        s4 = (u8 *)FLD32(s3, 0x38);
                        if (hit == 1) {
                            dmg = 0;
                            FLD32(s4, 0x58) = FLD32(s4, 0x58) | 0x100000;
                            PlaySoundFromSource(s4, 0xC);
                        } else {
                            PlaySoundFromSource(s4, (GetRandomNumber() & 1) ? 9 : 8);
                        }
                    } else {
                        hit = 1;
                    }
                    if (hit != 0) {
                        a1 = 0xB;
                    } else if ((FLD32((u8 *)FLD32(o, 0x64), 0x30) & 0x80) && s5 == 1) {
                        a1 = 0x4F;
                    } else if (FLD16((u8 *)FLD32(s4, 0x34), 0x16) & 0x80) {
                        a1 = 0x54;
                    } else if (FLD16((u8 *)FLD32(s4, 0x34), 0x16) & 0x1) {
                        a1 = 0x18;
                    } else {
                        a1 = 0x53;
                    }
                    CreateEffectEmitter(s1, a1);
                    PlayRandomSoundOfThree(wpn);
                    if (FLD32((u8 *)FLD32(o, 0x64), 0x30) & 0x20) {
                        CreateEffectEmitter(s1, 0x4E);
                    }
                    ApplyHit(s3, slot, dmg & 0xFFFF, D_800D2128[idx]);
                    FLD16(rec, 0x11B8) = FLD16(rec, 0x11B8) & ~bit;
                    return s3;
                }
            }
            if (pass == 1) {
                FLD32(s0, 0x98) = FLD32(s2, 0x10F8);
                FLD32(s0, 0x9C) = FLD32(s2, 0x10FC);
                FLD32(s0, 0xA0) = FLD32(s2, 0x1100);
            }
        }
    }
    return NULL;
}

// 0x800CA040
/* Hit test of an attack made by an enemy against the player (probably): for the six weapon points set in the halfword 0x11B8 of the
 * block of the slot, it looks for a player body capsule hit (FindObjectByBodyCapsules over the list GameSlotQueue with class 0x100). If the
 * player may be hurt (HasZeroKindLimit) the damage GetScaledEnemyHealth is divided by 5 for a "hit 1" or an immune state 0x400000 (flag
 * 0x80000 and effect 0x20), otherwise the impact CreateEffectEmitter(0x18) plays; unless he is immune the hit is applied (ApplyHit
 * with `src`). The point bit is cleared. Returns the player slot hit, or NULL. */
FileSlot *TestEnemyAttackOnPlayer(FileSlot *slot, FileSlot *src, u8 *wpn)
{
    u8 *s4 = (u8 *)FLD32(slot, 0x38);
    u32 i;
    u32 bit;
    u8 *s3;
    FileSlot *s2;
    u8 *s0;
    u32 dmg;
    u16 idx, hit;

    for (i = 0; i < 6;) {
        bit = 1u << i;
        if (FLD16(s4, 0x11B8) & bit) {
            s3 = s4 + 0x10F8 + i * 16;
            s2 = FindObjectByBodyCapsules((const s32 *)s3, (void *)GameSlotQueue[0], 0x100, &idx, NULL, &hit);
            if (s2 != NULL) {
                if ((u16)HasZeroKindLimit(s2) != 0) {
                    i++;
                    continue;
                }
                s0 = (u8 *)FLD32(s2, 0x38);
                dmg = GetScaledEnemyHealth(slot);
                if (hit == 1 || (FLD32(s0, 0x58) & 0x400000)) {
                    dmg = (dmg & 0xFFFF) / 5;
                    FLD32(s0, 0x58) = FLD32(s0, 0x58) | 0x80000;
                    PlaySoundWithPitchSpread((const s32 *)s0, 0x20, 0, 0x96);
                } else {
                    PlayRandomSoundOfThree(wpn);
                    CreateEffectEmitter(s3, 0x18);
                }
                if (!(FLD32(s0, 0x58) & 0x400000)) {
                    ApplyHit(s2, src, dmg & 0xFFFF, D_800D2128[idx]);
                }
                FLD16(s4, 0x11B8) = FLD16(s4, 0x11B8) & ~bit;
                return s2;
            }
        }
        i++;
    }
    return NULL;
}

// 0x800CA214
/* Hit test of a player attack without damage numbers (probably): for the six points set in 0x11B8 it looks for an enemy
 * capsule hit (FindObjectByBodyCapsules, class 0x500); a dead enemy ends the test (returns NULL), otherwise the impact sound PlayRandomSoundOfThree(wpn)
 * is played, the enemy gets ApplyHit with 0 damage from `src`, the point bit is cleared and the enemy is returned. */
FileSlot *TestPlayerAttackOnEnemies(FileSlot *slot, FileSlot *src, u8 *wpn)
{
    u8 *o = (u8 *)FLD32(slot, 0x38);
    u32 i;
    u32 bit;
    FileSlot *s0;
    u16 idx, hit;

    for (i = 0; i < 6; i++) {
        bit = 1u << i;
        if (FLD16(o, 0x11B8) & bit) {
            s0 = FindObjectByBodyCapsules((const s32 *)(o + 0x10F8 + i * 16), ObjectQueue, 0x500, &idx, NULL, &hit);
            if (s0 != NULL) {
                if ((FLD16(s0, 0x36) & 0xFF00) == 0x500 && (u16)IsEnemyDeadOrMissing(s0) == 1) {
                    return NULL;
                }
                PlayRandomSoundOfThree(wpn);
                ApplyHit(s0, src, 0, D_800D2128[idx]);
                FLD16(o, 0x11B8) = FLD16(o, 0x11B8) & ~bit;
                return s0;
            }
        }
    }
    return NULL;
}

// 0x800CA34C
/* Finds an object in the list `list` (first node in its word 0, next in the node's word 0) whose block position lies in a box around
 * `pos`: its y at or above the point's y and at most ext[1] above it, and |dx| < ext[0], |dz| < ext[2]. Objects in state 0x19 are
 * skipped; only the classes 0x100, 0x300, 0x500, 0x900, 0x1900 and 0x1A00 count. Returns the object, or NULL. */
FileSlot *FindObjectNearPoint(Actor *a, void *list, Vec3 *q)
{
    const s32 *pos = (const s32 *)a;
    const s32 *ext = (const s32 *)q;
    u8 *node = (u8 *)FLD32(list, 0);
    s32 px = pos[0];
    s32 pz = pos[2];
    s32 py = pos[1];
    u8 *b;
    u32 cls;
    s32 dx, dz;

    while (node != NULL) {
        if (FLD16(node, 0x32) != 0x19) {
            cls = FLD16(node, 0x36) & 0xFF00;
            if (cls == 0x900 || cls == 0x300 || cls == 0x100 || cls == 0x500 || cls == 0x1A00 || cls == 0x1900) {
                b = (u8 *)FLD32(node, 0x38);
            } else {
                b = NULL;
            }
            if (b != NULL && !((s32)FLD32(b, 4) < py) && !(py + ext[1] < (s32)FLD32(b, 4))) {
                dx = px - (s32)FLD32(b, 0);
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < ext[0]) {
                    dz = pz - (s32)FLD32(b, 8);
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < ext[2]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        node = (u8 *)FLD32(node, 0);
    }
    return NULL;
}

// 0x800CA48C
/* Like FindObjectNearPoint but over the enemy list ObjectQueue with its cursor, for every object but `skip` (state 0x19 skipped). */
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *skip)
{
    const s32 *pos = (const s32 *)a;
    const s32 *ext = (const s32 *)q;
    u8 *lst = (u8 *)ObjectQueue;
    u8 *node = (u8 *)FLD32(lst, 0);
    s32 px = pos[0];
    s32 pz = pos[2];
    s32 py = pos[1];
    u8 *b;
    s32 dx, dz;

    FLD32(lst, 8) = (u32)node;
    while (node != NULL) {
        if (FLD16(node, 0x32) != 0x19) {
            b = (u8 *)FLD32(node, 0x38);
            if ((u8 *)skip == node) {
                b = NULL;
            }
            if (b != NULL && !((s32)FLD32(b, 4) < py) && !(py + ext[1] < (s32)FLD32(b, 4))) {
                dx = px - (s32)FLD32(b, 0);
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < ext[0]) {
                    dz = pz - (s32)FLD32(b, 8);
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < ext[2]) {
                        return (FileSlot *)node;
                    }
                }
            }
        }
        lst = (u8 *)ObjectQueue;
        if (FLD32(lst, 8) != 0) {
            FLD32(lst, 8) = FLD32((u8 *)FLD32(lst, 8), 0);
        }
        node = (u8 *)FLD32((u8 *)ObjectQueue, 8);
    }
    return NULL;
}
