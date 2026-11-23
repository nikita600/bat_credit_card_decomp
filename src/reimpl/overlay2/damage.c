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

/* Word view of entry i of the state stack of an Fsm (the entry is 4 bytes: value + padding; the original writes whole words). */
#define STK_W(f, i) (((u32 *)(f)->stack)[i])

// 0x800C8E50
/* Applies a hit of `amount` to the slot `target` from the slot `src` (probably): the target must be in a state of at least 0x14.
 * Depending on the source class (0x100 player: by his flag 0x2000000 the type 1 or 3; 0x400 / 0x1200 / 0x1000 shots: type 2 and the
 * shot's own damage index GetShotDamageIndex) it calls the reaction of the target class (0x100: SetHitReactionSpeeds unless HasZeroKindLimit
 * refuses; 0x500: unless IsEnemyDeadOrMissing, with the damage scaled by ScaleDamageByLevelRecord, EnemyHitReaction). If the target is in a state 5..14
 * the amount is added to the damage on its state stack, else the old state and the amount are pushed and the state `newst` is set. */
void ApplyHit(Fsm *target, Fsm *src, int amount_, int newst_)
{
    u32 s4 = amount_;
    u32 s6 = newst_;
    u32 s3 = 3;
    s32 s5 = -1;
    Actor *s2 = NULL;
    u32 cls;
    u32 st;
    u32 sp;

    if (target == NULL) {
        return;
    }
    if (target->state < 0x14) {
        return;
    }
    if (src != NULL) {
        cls = src->flags & 0xFF00;
        switch (cls) {
        case 0x500:
        case 0x300:
        case 0x1900:
        case 0x1A00:
            s2 = (Actor *)P32_GET(src->obj);
            break;
        case 0x100:
            s2 = (Actor *)P32_GET(src->obj);
            s3 = (s2->stateFlags >> 25) & 1;
            break;
        case 0x400:
        case 0x1200:
        case 0x1000:
            s5 = GetShotDamageIndex(src->flags & 0xFF);
            s3 = 2;
            s2 = (Actor *)P32_GET(src->obj);
            break;
        default:
            break;
        }
    }
    cls = target->flags & 0xFF00;
    if (cls == 0x100) {
        if ((u16)HasZeroKindLimit(target) != 0) {
            return;
        }
        SetHitReactionSpeeds(s2, target, src, (s16)s5, s4 & 0xFFFF, s6 & 0xFFFF);
    } else if (cls == 0x500) {
        if ((u16)IsEnemyDeadOrMissing(target) != 0) {
            return;
        }
        if ((s3 & 0xFF) != 3) {
            s4 = ScaleDamageByLevelRecord(target, s3 & 0xFF, s4 & 0xFFFF);
        }
        EnemyHitReaction(s2, target, src, (s16)s5, s4 & 0xFFFF);
    }
    st = target->state;
    if (st - 5 < 0xA) {
        sp = target->sp;
        target->sp = sp - 1;
        STK_W(target, (sp - 1) & 0xFFFF) = (STK_W(target, (sp - 1) & 0xFFFF) + s4) & 0xFFFF;
        target->sp = sp;
    } else {
        sp = target->sp;
        target->sp = sp + 1;
        STK_W(target, sp) = target->state;
        sp = target->sp;
        target->sp = sp + 1;
        STK_W(target, sp) = s4 & 0xFFFF;
        target->state = s6;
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
int ApplyAreaDamage(FileSlot *vs, u8 *vo_, int radius, u32 dmg, int z)
{
    const Actor *vo = (const Actor *)vo_;
    u32 count = 0;
    u32 w;
    u32 fp;
    u32 s2;
    MapObj *s1;
    FileSlot *s0;
    SlotList *lst;
    u32 cls;
    s32 d;
    u32 dm;
    const Actor *o;
    const EnemyObj *en;
    const PropObj *pr;

    CheckEdgeModelRecords((const s32 *)vo, (s16)radius);
    if (!(z & 1)) {
        if (WorldObjectCount > 0) {
            fp = z & 0x20000000;
            for (w = 0; (w & 0xFFFF) < WorldObjectCount; w++) {
                s1 = MAP_OBJ(w & 0xFFFF);
                s0 = P32_GET(s1->slots.head);
                P32_SET(s1->slots.cur, s0);
                while (s0 != NULL) {
                    cls = s0->flags & 0xFF00;
                    if ((cls == 0x300 || cls == 0x1900 || cls == 0x1A00) && s0->state != 0x19) {
                        o = (const Actor *)P32_GET(s0->obj);
                        d = ApproxDistance2D(o->x - vo->x, o->z - vo->z);
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            if (fp) {
                                ApplyHit(s0, vs, 0, 0xD);
                            } else {
                                ApplyHit(s0, vs, dm & 0xFFFF, 5);
                            }
                            count++;
                        }
                    }
                    if (P32_GET(s1->slots.cur) != NULL) {
                        P32_SET(s1->slots.cur, P32_GET(P32_GET(s1->slots.cur)->next));
                    }
                    s0 = P32_GET(s1->slots.cur);
                }
            }
        }
    }
    if (!(z & 0x10)) {
        lst = (SlotList *)P32_GET(ObjectQueue);
        s0 = P32_GET(lst->head);
        if (s0 != NULL) {
            fp = z & 0x20000000;
            s2 = z & 0x10000000;
            P32_SET(lst->cur, s0);
            while (s0 != NULL) {
                if ((s0->flags & 0xFF00) == 0x500 && s0->state != 0x19) {
                    en = (const EnemyObj *)P32_GET(s0->obj);
                    if (!(fp && (P32_GET(en->data)->flags & 0x81))) {
                        d = ApproxDistance2D(en->x - vo->x, en->z - vo->z);
                        if (!(radius < d)) {
                            dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                            ApplyHit(s0, vs, dm & 0xFFFF, s2 ? 0xC : 0xE);
                            count++;
                        }
                    }
                }
                lst = (SlotList *)P32_GET(ObjectQueue);
                if (P32_GET(lst->cur) != NULL) {
                    P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
                }
                s0 = P32_GET(((SlotList *)P32_GET(ObjectQueue))->cur);
            }
        }
    }
    if (!(z & 0x1000)) {
        lst = (SlotList *)P32_GET(VisibleObjectList);
        s0 = P32_GET(lst->head);
        if (s0 != NULL) {
            P32_SET(lst->cur, s0);
            while (s0 != NULL) {
                if ((s0->flags & 0xFF00) == 0x900 && s0->state != 0x19) {
                    pr = (const PropObj *)P32_GET(s0->obj);
                    d = ApproxDistance2D(pr->x - vo->x, pr->z - vo->z);
                    if (!(radius < d)) {
                        dm = ComputeDamageFalloff(dmg & 0xFFFF, radius, d);
                        ApplyHit(s0, vs, dm & 0xFFFF, 0xE);
                        count++;
                    }
                }
                lst = (SlotList *)P32_GET(VisibleObjectList);
                if (P32_GET(lst->cur) != NULL) {
                    P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
                }
                s0 = P32_GET(((SlotList *)P32_GET(VisibleObjectList))->cur);
            }
        }
    }
    if (!(z & 0x100)) {
        Fsm *pl = (FileSlot *)P32_GET(CurrentScene[0]);

        o = (const Actor *)P32_GET(pl->obj);
        d = ApproxDistance2D(o->x - vo->x, o->z - vo->z);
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
void BuildCollisionBox(Actor *obj, ModelEntry *rec, s32 *out, u32 flags)
{
    s32 ang = obj->rotY;
    s32 t1;
    s32 t2;
    s32 t4;
    s32 t5;
    s32 px;
    s32 pz;
    s32 sector;

    if (ang < 0) {
        ang += 0x1FF;
    }
    sector = (ang >> 9) & 7;
    px = obj->x;
    pz = obj->z;
    switch (sector) {
    case 4:
        t4 = rec->bound[0];
        t5 = rec->bound[2];
        t1 = px - rec->bound[3];
        t2 = pz - rec->bound[5];
        break;
    case 1:
    case 2:
    case 3:
        t5 = rec->bound[0];
        t2 = pz - rec->bound[3];
        t1 = px + rec->bound[5] - rec->bound[2];
        t4 = rec->bound[2];
        break;
    case 0:
        t4 = rec->bound[0];
        t1 = px + rec->bound[3] - t4;
        t5 = rec->bound[2];
        t2 = pz + rec->bound[5] - t5;
        break;
    default:
        t4 = rec->bound[2];
        t5 = rec->bound[0];
        t2 = pz + rec->bound[3] - t5;
        t1 = px - rec->bound[5];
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
    const Vec3 *pos = (const Vec3 *)pos_;
    u32 kind = kind_;
    u32 margin = margin_ & 0xFFFF;
    s32 fp = pos->x;
    s32 s5 = pos->y;
    s32 s6 = pos->z;
    FileSlot *node = P32_GET(((SlotList *)list)->head);
    u32 s7 = 0;
    u32 s3;
    u32 s1;
    Actor *a0;
    ModelEntry *a1;
    u16 *a2;
    PropObj *pr;
    MapActorObj *mo;
    EnemyObj *en;
    s32 box[4];
    s32 y;
    s32 ytop;
    s32 ybot;

    while (node != NULL) {
        VisitedEntryCount = VisitedEntryCount + 1;
        s3 = 0;
        s1 = 0;
        if (node->state != 0x19) {
            switch (node->flags & 0xFF00) {
            case 0x900:
                s3 = (kind >> 12) & 0xF;
                pr = (PropObj *)P32_GET(node->obj);
                a1 = P32_GET(pr->model);
                s1 = a1->bound[1];
                a0 = (Actor *)pr;
                if (kind & 0x40000000) {
                    if (pr->velX > 0 || pr->velZ > 0 || pr->velY > 0) {
                        a0 = NULL;
                    }
                }
                break;
            case 0x300:
            case 0x1900:
            case 0x1A00:
                mo = (MapActorObj *)P32_GET(node->obj);
                a0 = (Actor *)mo;
                a1 = P32_GET(mo->model);
                s1 = a1->bound[1];
                s3 = (P32_GET(mo->params)->b9 & 8) ? (kind & 0xF) : 4;
                break;
            case 0x100:
                a0 = (Actor *)P32_GET(node->obj);
                a1 = GetModelEntry(6);
                a2 = P32_GET(a0->f68);
                if (a2 != NULL) {
                    s3 = (kind >> 8) & 0xF;
                    if (*a2 & 0x400) {
                        s1 = a1->bound[1] / 2;
                    } else {
                        s1 = a1->bound[1];
                    }
                }
                break;
            case 0x500:
                en = (EnemyObj *)P32_GET(node->obj);
                a0 = (Actor *)en;
                a1 = (ModelEntry *)P32_GET(en->model);
                s7 = (en->stateFlags >> 18) & 1;
                if (en->stateFlags & 0x20000) {
                    a0 = NULL;
                } else if (P32_GET(en->block) != NULL) {
                    s3 = (kind >> 4) & 0xF;
                    if (*(u16 *)P32_GET(en->block) & 0x400) {
                        s1 = a1->bound[1] / 2;
                    } else {
                        s1 = a1->bound[1];
                    }
                }
                break;
            default:
                a0 = NULL;
                a1 = NULL;
                break;
            }
            if (a0 != NULL && s3 != 0) {
                y = a0->y;
                ytop = y + (s32)s1;
                ybot = y;
                if ((s7 & 0xFFFF) == 1) {
                    ybot = y - (s32)s1;
                    ytop = ybot + (s32)s1;
                }
                if ((u32)s5 < (u32)ytop && !((s32)(s5 + margin) < ybot)) {
                    BuildCollisionBox(a0, a1, box, s3);
                    if (box[0] < fp && fp < box[0] + box[2] && box[1] < s6 && s6 < box[1] + box[3]) {
                        return node;
                    }
                }
            }
        }
        node = P32_GET(node->next);
    }
    return NULL;
}

// 0x800C9A64
/* Finds the object of class `cls` (0x100 or 0x500) in the list `list` (not `skip`) whose body capsules (six 16 byte sphere records at
 * +0x1158 of its record) are nearest to the point `pos` (GetDistance3D, nearer than 0x100). *outIdx receives the index of the last
 * capsule tested and *outHit 1 when the nearest capsule's bit (1 << (index + 6)) is set in the record halfword 0x11B8, else 0.
 * Returns the object. */
FileSlot *FindObjectByBodyCapsules(const Vec3 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit)
{
    SlotList *lst = (SlotList *)list;
    FileSlot *node = P32_GET(lst->head);
    u32 best = 0x100;
    u32 fp = 0;
    FileSlot *bestn = NULL;
    MocapObj *s1;
    EnemyObj *v;
    s32 vec[4];
    u32 d;
    u32 i;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        if ((node->flags & 0xFF00) == (cls & 0xFFFF) && node != skip) {
            u32 c = node->flags & 0xFF00;

            if (c == 0x100) {
                s1 = P32_GET(((Actor *)P32_GET(node->obj))->mocap);
            } else if (c == 0x500) {
                v = (EnemyObj *)P32_GET(node->obj);
                s1 = (MocapObj *)P32_GET(v->block);
                if (P32_GET(v->data)->power < 0x80) {
                    s1 = NULL;
                }
            } else {
                s1 = NULL;
            }
            if (s1 != NULL) {
                for (i = 0; i < 6; i++) {
                    u32 bit = 1u << (i + 6);

                    d = GetDistance3D((const s32 *)pos, (const s32 *)&s1->pt[6 + i], vec);
                    fp = i;
                    if (d < best) {
                        bestn = node;
                        best = d;
                        if (s1->eventBits & bit) {
                            *outHit = 1;
                        } else {
                            *outHit = 0;
                        }
                    }
                }
            }
        }
        if (P32_GET(lst->cur) != NULL) {
            P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
        }
        node = P32_GET(lst->cur);
    }
    *outIdx = fp;
    return bestn;
}

// 0x800C9C24
/* Weapon swing hit test of the player object `o` (probably): for the six weapon points whose bit is set in the halfword 0x11B8 of the
 * record (+0x68) - first the points as they are, then the midpoints between the points and their positions of the last frame (+0x98) -
 * it looks for an enemy (class 0x500) hit by the point (FindObjectByBodyCapsules); with none and a non-zero swing word (+0x2C of `wpn`) it checks the
 * wall (TestProbeAtPositionSimple) and plays the impact; with one it deals the damage (GetHitStrength, doubled for class 0x300 objects with
 * their word 0x14, none for a "killed" hit 1 which also sets the flag 0x100000 and the reaction 0xC), picks the impact effect
 * (CreateEffectEmitter) and applies the hit (ApplyHit). The hit bit is cleared and the target returned. Returns NULL when nothing was hit. */
FileSlot *TestWeaponSwingHit(Actor *o, FileSlot *slot, Actor *wpn)
{
    MocapObj *rec = P32_GET(o->mocap);
    u32 swing = (u32)(uptr)P32_GET(wpn->map);
    u32 pass;
    u32 s5;
    Vec3 mid;
    Vec3 *s1;
    u16 idx;
    u16 hit;
    u16 code;
    MoveOut mo;
    Fsm *s3;
    EnemyObj *s4 = NULL;
    u32 dmg;
    u32 cls;
    u32 a1;

    for (pass = 0; pass < 2; pass++) {
        for (s5 = 0; s5 < 6; s5++) {
            u32 bit = 1u << s5;

            if (rec->eventBits & bit) {
                if (pass == 0) {
                    s1 = &rec->pt[s5];
                } else {
                    mid.x = (rec->pt[s5].x + o->pt98[s5].x) / 2;
                    mid.y = (rec->pt[s5].y + o->pt98[s5].y) / 2;
                    (mid.z = (rec->pt[s5].z + o->pt98[s5].z) / 2);
                    s1 = &mid;
                }
                s3 = FindObjectByBodyCapsules(s1, P32_GET(ObjectQueue), 0x500, &idx, slot, &hit);
                if (s3 == NULL) {
                    if (swing != 0) {
                        TestProbeAtPositionSimple(&mo, (Actor *)slot, s1, 2);
                        code = mo.h0;
                        if (!(o->stateFlags & 0x100000) && code != 0) {
                            CreateEffectEmitter(s1, 0xB);
                            PlayRandomSoundOfThree((u8 *)wpn);
                            StartActorMovement((MocapObj *)rec);
                        }
                        idx = 6;
                    }
                } else {
                    cls = s3->flags & 0xFF00;
                    if (cls == 0x500 && (u16)IsEnemyDeadOrMissing(s3) == 1) {
                        return NULL;
                    }
                    dmg = GetHitStrength(o);
                    if (cls == 0x300) {
                        if (P32_GET(P32_GET(o->mocap)->list) != 0) {
                            dmg = (dmg & 0xFFFF) << 1;
                        }
                    }
                    if (cls == 0x500) {
                        s4 = (EnemyObj *)P32_GET(s3->obj);
                        if (hit == 1) {
                            dmg = 0;
                            s4->stateFlags = s4->stateFlags | 0x100000;
                            PlaySoundFromSource(s4, 0xC);
                        } else {
                            PlaySoundFromSource(s4, (GetRandomNumber() & 1) ? 9 : 8);
                        }
                    } else {
                        hit = 1;
                    }
                    if (hit != 0) {
                        a1 = 0xB;
                    } else if ((P32_GET(o->def)->activeMask & 0x80) && s5 == 1) {
                        a1 = 0x4F;
                    } else if (P32_GET(s4->data)->flags & 0x80) {
                        a1 = 0x54;
                    } else if (P32_GET(s4->data)->flags & 0x1) {
                        a1 = 0x18;
                    } else {
                        a1 = 0x53;
                    }
                    CreateEffectEmitter(s1, a1);
                    PlayRandomSoundOfThree((u8 *)wpn);
                    if (P32_GET(o->def)->activeMask & 0x20) {
                        CreateEffectEmitter(s1, 0x4E);
                    }
                    ApplyHit(s3, slot, dmg & 0xFFFF, HitReactionTable[idx]);
                    rec->eventBits = rec->eventBits & ~bit;
                    return s3;
                }
            }
            if (pass == 1) {
                o->pt98[s5].x = rec->pt[s5].x;
                o->pt98[s5].y = rec->pt[s5].y;
                (o->pt98[s5].z = rec->pt[s5].z);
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
FileSlot *TestEnemyAttackOnPlayer(EnemyObj *slot, FileSlot *src, u8 *wpn)
{
    MocapObj *s4 = P32_GET(slot->mocap);
    u32 i;
    u32 bit;
    Vec3 *s3;
    Fsm *s2;
    Actor *s0;
    u32 dmg;
    u16 idx;
    u16 hit;

    for (i = 0; i < 6;) {
        bit = 1u << i;
        if (s4->eventBits & bit) {
            s3 = &s4->pt[i];
            s2 = FindObjectByBodyCapsules(s3, (void *)(uptr)(u32)GameSlotQueue[0], 0x100, &idx, NULL, &hit);
            if (s2 != NULL) {
                if ((u16)HasZeroKindLimit(s2) != 0) {
                    i++;
                    continue;
                }
                s0 = (Actor *)P32_GET(s2->obj);
                dmg = GetScaledEnemyHealth(slot);
                if (hit == 1 || (s0->stateFlags & 0x400000)) {
                    dmg = (dmg & 0xFFFF) / 5;
                    s0->stateFlags = s0->stateFlags | 0x80000;
                    PlaySoundWithPitchSpread((const s32 *)s0, 0x20, 0, 0x96);
                } else {
                    PlayRandomSoundOfThree(wpn);
                    CreateEffectEmitter(s3, 0x18);
                }
                if (!(s0->stateFlags & 0x400000)) {
                    ApplyHit(s2, src, dmg & 0xFFFF, HitReactionTable[idx]);
                }
                s4->eventBits = s4->eventBits & ~bit;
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
FileSlot *TestPlayerAttackOnEnemies(EnemyObj *slot, FileSlot *src, u8 *wpn)
{
    MocapObj *o = P32_GET(slot->mocap);
    u32 i;
    u32 bit;
    Fsm *s0;
    u16 idx;
    u16 hit;

    for (i = 0; i < 6; i++) {
        bit = 1u << i;
        if (o->eventBits & bit) {
            s0 = FindObjectByBodyCapsules(&o->pt[i], P32_GET(ObjectQueue), 0x500, &idx, NULL, &hit);
            if (s0 != NULL) {
                if ((s0->flags & 0xFF00) == 0x500 && (u16)IsEnemyDeadOrMissing(s0) == 1) {
                    return NULL;
                }
                PlayRandomSoundOfThree(wpn);
                ApplyHit(s0, src, 0, HitReactionTable[idx]);
                o->eventBits = o->eventBits & ~bit;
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
    FileSlot *node = P32_GET(((SlotList *)list)->head);
    s32 px = a->x;
    s32 pz = a->z;
    s32 py = a->y;
    Actor *b;
    u32 cls;
    s32 dx;
    s32 dz;

    while (node != NULL) {
        if (node->state != 0x19) {
            cls = node->flags & 0xFF00;
            if (cls == 0x900 || cls == 0x300 || cls == 0x100 || cls == 0x500 || cls == 0x1A00 || cls == 0x1900) {
                b = (Actor *)P32_GET(node->obj);
            } else {
                b = NULL;
            }
            if (b != NULL && !(b->y < py) && !(py + q->y < b->y)) {
                dx = px - b->x;
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < q->x) {
                    dz = pz - b->z;
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < q->z) {
                        return node;
                    }
                }
            }
        }
        node = P32_GET(node->next);
    }
    return NULL;
}

// 0x800CA48C
/* Like FindObjectNearPoint but over the enemy list ObjectQueue with its cursor, for every object but `skip` (state 0x19 skipped). */
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *skip)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    FileSlot *node = P32_GET(lst->head);
    s32 px = a->x;
    s32 pz = a->z;
    s32 py = a->y;
    Actor *b;
    s32 dx;
    s32 dz;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        if (node->state != 0x19) {
            b = (Actor *)P32_GET(node->obj);
            if (skip == node) {
                b = NULL;
            }
            if (b != NULL && !(b->y < py) && !(py + q->y < b->y)) {
                dx = px - b->x;
                if (dx < 0) {
                    dx = -dx;
                }
                if (dx < q->x) {
                    dz = pz - b->z;
                    if (dz < 0) {
                        dz = -dz;
                    }
                    if (dz < q->z) {
                        return node;
                    }
                }
            }
        }
        lst = (SlotList *)P32_GET(ObjectQueue);
        if (P32_GET(lst->cur) != NULL) {
            P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
        }
        node = P32_GET(((SlotList *)P32_GET(ObjectQueue))->cur);
    }
    return NULL;
}
