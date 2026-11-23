/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C8428-0x800C8E50: hypothetical source file overlay2/enemyqueries.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/enemyqueries.h"
#include "core/unpack.h"
#include "overlay2/boss_ai.h"
#include "overlay2/enemies.h"
#include "overlay2/particles.h"

// 0x800C8428
/* Spawns the boss projectile effect 0x21 at the position `pos` lowered by 0x200 below the ground (GetMessageOffset): with the kind
 * 0x2A / 0x2C / 0x30 first sets the particle colour from the table BossParticleColours; marks the new slot's descriptor flag 0x80, puts it
 * into the list GameSlotList and remembers `pos` as the boss object (SetBossObject). */
void SpawnBossProjectileEffect(Actor *boss, u32 kind_)
{
    u32 kind = kind_ & 0xFFFF;
    u8 col[4];
    s32 vec[3];
    Fsm *r;
    ProjKind *desc;
    const u8 *src = BossParticleColours;

    col[0] = src[0];
    col[1] = src[1];
    col[2] = src[2];
    col[3] = src[3];
    vec[0] = boss->x;
    vec[1] = boss->y;
    vec[2] = boss->z;
    vec[1] = MsgOffset3(P32_GET(boss->tile), boss->x, boss->z) - 0x200;
    if (kind == 0x30 || kind == 0x2A || kind == 0x2C) {
        SetParticleColour(col);
    }
    r = SpawnProjectile((Vehicle *)boss, 0, vec, 0x21);
    if (r != NULL) {
        desc = P32_GET(((FxObj *)P32_GET(r->obj))->proj);
        desc->flags = desc->flags | 0x80;
        InsertSlotAtFront(P32_GET(GameSlotList), r);
    }
    SetBossObject((int)(uptr)boss);
}

// 0x800C8528
/* Tells whether the enemy slot is a valid melee target (probably): needs one of the three words 0x10D8..0x10E0 of the player's
 * block to be set, then the enemy kinds (byte 0x57 minus 3) 0, 2..9, 36, 46 and 47 count. */
u32 IsValidMeleeTarget(Fsm *s)
{
    EnemyObj *o;
    MocapObj *p;
    u32 k;

    if (s == NULL) {
        return 0;
    }
    o = (EnemyObj *)P32_GET(s->obj);
    p = (MocapObj *)P32_GET(o->block);
    if (p->stepX == 0 && p->stepRot == 0 && p->stepZ == 0) {
        return 0;
    }
    k = o->action - 3;
    if (k < 0x30) {
        if (k == 0 || (k >= 2 && k <= 9) || k == 36 || k == 46 || k == 47) {
            return 1;
        }
    }
    return 0;
}

// 0x800C85B4
/* Tells whether the enemy slot is dead or unreachable (probably): NULL slots count, a positive halfword 0x11C4 in the player's block
 * with enemy state byte 0x57 == 0x20 counts; otherwise it is the byte 0x56 being at least 2. */
u32 IsEnemyDeadOrMissing(Fsm *s)
{
    EnemyObj *o;

    if (s == NULL) {
        return 1;
    }
    o = (EnemyObj *)P32_GET(s->obj);
    if (((MocapObj *)P32_GET(o->block))->eventDelay > 0) {
        if (o->action == 0x20) {
            return 1;
        }
    }
    return (o->counter < 2) ^ 1;
}

// 0x800C8604
/* Returns bit 7 of the activity byte 9 of the enemy record of the slot (0 for NULL). */
u16 GetEnemyActivityFlag(Fsm *s)
{
    if (s == NULL) {
        return 0;
    }
    return P32_GET(((EnemyObj *)P32_GET(s->obj))->data)->power >> 7;
}

// 0x800C8630
/* Returns the halfword 0x1E of the enemy record of `obj`. */
u32 GetEnemyRecordValue(void *obj)
{
    return P32_GET(((EnemyObj *)obj)->data)->weapon;
}

// 0x800C8644
/* Picks the player's lock-on target (probably): among the enemies (class 0x500) of the list ObjectQueue that IsEnemyType21Or22 accepts,
 * are in one of the states 0x1B, 0x1C, 0x1E, 0x1F, 0x20, 0x24..0x27, are alive (byte 0x56 below 2, health > 0) and are not the
 * hero kinds 0xE5 / 0xE0, the one with the smallest distance word 0x4C (below 0x601). The current target (+0x60) is only replaced
 * when the new one is at least 0x97 closer; with no candidate the target is cleared. */
void PickLockOnTarget(Actor *a, Actor *unused)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    FileSlot *node = P32_GET(lst->head);
    FileSlot *best = NULL;
    s32 bestd = 0x601;
    FileSlot *cur;
    EnemyObj *o;
    u32 st;
    s32 diff;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x500 && (u16)IsEnemyType21Or22(node) == 0) {
            st = node->state;
            if (st - 0x1B < 0xD && !(st == 0x1D || st == 0x21 || st == 0x22 || st == 0x23)) {
                o = (EnemyObj *)P32_GET(node->obj);
                if ((s32)o->dist < bestd && o->counter < 2 && P32_GET(o->data)->hp != 0 &&
                    (u16)IsEnemyType21Or22(node) == 0 && ((MocapObj *)P32_GET(o->block))->animId != 0xE5 &&
                    ((MocapObj *)P32_GET(o->block))->animId != 0xE0) {
                    best = node;
                    bestd = o->dist;
                }
            }
        }
        lst = (SlotList *)P32_GET(ObjectQueue);
        if (P32_GET(lst->cur) != NULL) {
            P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
        }
        node = P32_GET(((SlotList *)P32_GET(ObjectQueue))->cur);
    }
    cur = (FileSlot *)(uptr)(u32)a->target;
    if (cur == NULL) {
        (a->target = (u32)(uptr)best);
    } else if (best == NULL) {
        (a->target = 0);
    } else {
        diff = ((EnemyObj *)P32_GET(cur->obj))->dist - ((EnemyObj *)P32_GET(best->obj))->dist;
        if (diff > 0 && diff >= 0x97) {
            (a->target = (u32)(uptr)best);
        }
    }
}

// 0x800C8834
/* Returns 1 when the flag 0x1000 of the slot's object flag word is clear. */
u32 IsSlotObjectFlag1000Clear(Fsm *s)
{
    return ((((Actor *)P32_GET(s->obj))->stateFlags >> 12) ^ 1) & 1;
}

// 0x800C8854
/* Tells whether the record type (halfword 0x14) of `obj` is one of the boss types 0x29, 0x2A, 0x2C, 0x30. */
u32 IsBossType(void *obj)
{
    u32 t = P32_GET(((EnemyObj *)obj)->data)->model;

    if (t == 0x2C) {
        return 1;
    }
    if (t < 0x2D) {
        if (t < 0x2B) {
            return t >= 0x29;
        }
        return 0;
    }
    return t == 0x30;
}

// 0x800C88AC
/* Tells whether the level record (EnemyRecordTable + 210 * record byte 0x1A halfword) has a byte 0x30 other than 0x27. */
u32 IsEnemyRecordMarkNot27(Fsm *s)
{
    EnemyRec *rec = P32_GET(((EnemyObj *)P32_GET(s->obj))->data);

    return (ENEMY_LEVEL_REC(rec->type)->mark ^ 0x27) != 0;
}

// 0x800C88F8
/* Returns bit 0 of halfword 0x5A in the slot's object block. */
u32 GetSlotObjectFlag5A(Fsm *s)
{
    return ((Actor *)P32_GET(s->obj))->stateFlagsHi & 1;
}

// 0x800C890C
/* Finds the nearest other enemy (class 0x500) to `obj` by GetDistance3DExact (below 0x7A120). Stores the distance in *dist and the angle in
 * *ang: when the enemy's own distance word 0x4C is not larger (or nothing was found) it uses its own values and sets *flag = 1,
 * else the found distance and GetAngleToTarget towards it with *flag = 0. (The original loops forever on a non-enemy entry.) */
void FindNearestOtherEnemy(s32 *dist, s16 *ang, void *obj_, u16 *flag)
{
    EnemyObj *obj = (EnemyObj *)obj_;
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    FileSlot *node = P32_GET(lst->head);
    EnemyObj *nearest = NULL;
    u32 best = 0x7A120;
    u32 own;
    u32 d;
    u32 f = 0;
    EnemyObj *o;
    u32 a;

    P32_SET(lst->cur, node);
    while (node != NULL) {
        if ((node->flags & 0xFF00) == 0x500) {
            o = (EnemyObj *)P32_GET(node->obj);
            if (obj != o) {
                d = GetDistance3DExact((const Vec3 *)obj, o, 0);
                if (d < best) {
                    best = d;
                    nearest = o;
                }
            }
        }
        lst = (SlotList *)P32_GET(ObjectQueue);
        if (P32_GET(lst->cur) != NULL) {
            P32_SET(lst->cur, P32_GET(P32_GET(lst->cur)->next));
        }
        node = P32_GET(((SlotList *)P32_GET(ObjectQueue))->cur);
    }
    own = obj->dist;
    if (best == 0x7A120 || own < best) {
        *dist = own;
        a = (u16)obj->goalAngle;
        f = 1;
    } else {
        *dist = best;
        a = GetAngleToTarget(obj, nearest);
    }
    *ang = a;
    *flag = f;
}

// 0x800C8A88
/* Picks a random enemy of the list ObjectQueue (random number modulo the list count at +0xC) and applies PlaySoundFromSource(block, 2). */
void PlayRandomEnemySound(void)
{
    SlotList *lst = (SlotList *)P32_GET(ObjectQueue);
    u32 cnt = lst->count;
    u32 idx;
    u32 i;
    Fsm *n;

    if (cnt == 0) {
        return;
    }
    idx = (GetRandomNumber() & 0xFFFF) % ((SlotList *)P32_GET(ObjectQueue))->count;
    i = 0;
    n = RewindListCursor(P32_GET(ObjectQueue));
    while (n != NULL) {
        if ((i & 0xFFFF) == (idx & 0xFFFF)) {
            PlaySoundFromSource(P32_GET(n->obj), 2);
            break;
        }
        n = AdvanceListCursor(P32_GET(ObjectQueue));
        i++;
    }
}

// 0x800C8B50
/* Tells whether the enemy record type (halfword 0x14) of the slot's object is 0x37. */
u32 IsSlotEnemyType37(Fsm *s)
{
    return P32_GET(((EnemyObj *)P32_GET(s->obj))->data)->model == 0x37;
}

// 0x800C8B74
/* Tells whether the level record (EnemyRecordTable + 210 * record halfword 0x1A) of `obj` has byte 0x30 equal to 0x39. */
u32 IsEnemyRecordMark39(void *obj)
{
    EnemyRec *rec = P32_GET(((EnemyObj *)obj)->data);

    return ENEMY_LEVEL_REC(rec->type)->mark == 0x39;
}

// 0x800C8BB8
/* Tells whether the record type (halfword 0x14) of `obj` is 0x37. */
u32 IsObjectType37(void *obj)
{
    return P32_GET(((EnemyObj *)obj)->data)->model == 0x37;
}

// 0x800C8BD4
/* Tells whether the enemy record type of the slot's object is 0x21 or 0x22. */
u32 IsEnemyType21Or22(Fsm *s)
{
    return (u32)(P32_GET(((EnemyObj *)P32_GET(s->obj))->data)->model - 0x21) < 2;
}

// 0x800C8BF8
/* Raises EnemyCounter to 0 when it is negative. */
void ClampEnemyCounter(void)
{
    if (EnemyCounter < 0) {
        EnemyCounter = 0;
    }
}

// 0x800C8C1C
/* Returns the global counter EnemyCounter. */
int GetEnemyCounter(void)
{
    return EnemyCounter;
}

// 0x800C8C2C
/* Increments the global counter EnemyCounter. */
void IncrementEnemyCounter(void)
{
    EnemyCounter = EnemyCounter + 1;
}

// 0x800C8C48
/* Scales the damage `amount` for the enemy slot by the level record (EnemyRecordTable + 210 * record halfword 0x1A): the byte 0, 1 or 2
 * (by `mode` 0, 1, 2; other modes 0) is a percentage in 1/128 steps. A non-zero amount never becomes 0 (minimum 2 after
 * scaling). Returns the scaled amount. */
u32 ScaleDamageByLevelRecord(Fsm *slot, u32 mode_, u32 amount_)
{
    u32 mode = mode_ & 0xFF;
    u32 amount = amount_ & 0xFFFF;
    EnemyRec *rec = P32_GET(((EnemyObj *)P32_GET(slot->obj))->data);
    EnemyLevelRec *lvl = ENEMY_LEVEL_REC(rec->type);
    s32 pct;
    s32 prod;
    s32 r;

    if (mode == 0) {
        pct = lvl->dmgPct[0];
    } else if (mode == 1) {
        pct = lvl->dmgPct[1];
    } else if (mode == 2) {
        pct = lvl->dmgPct[2];
    } else {
        pct = 0;
    }
    prod = pct * amount;
    r = prod >> 7;
    if (prod < 0) {
        r = (prod + 0x7F) >> 7;
    }
    if (amount != 0 && (r & 0xFFFF) == 0) {
        r = r + 2;
    }
    return r & 0xFFFF;
}

// 0x800C8D64
/* Marks the object that was hit by an explosion `slot` by its class: classes 0x300 / 0x1900 / 0x1A00 set bit 0x10 of the activity
 * byte 9 of their record; class 0x100 (the player) and 0x900 (the other hero, unless visible) get the flags 0x10080 and the byte 0x8A
 * = 0x10 in the block when the player record word 0x30 has no bit 2 / the object is not visible. */
void MarkObjectHitByExplosion(void *slot_)
{
    Fsm *slot = (FileSlot *)slot_;
    u32 cls = slot->flags & 0xFF00;
    Actor *s0;
    u32 v;

    if (cls == 0x900) {
        s0 = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
        v = GetObjectVisibility(P32_GET(slot->obj));
    } else if (cls == 0x100) {
        s0 = (Actor *)P32_GET(slot->obj);
        v = P32_GET(s0->def)->activeMask & 2;
    } else if (cls == 0x300 || cls == 0x1900 || cls == 0x1A00) {
        FsmParams *rec = P32_GET(((MapActorObj *)P32_GET(slot->obj))->params);

        rec->b9 = rec->b9 | 0x10;
        return;
    } else {
        return;
    }
    if (v == 0) {
        s0->hitTimer = 0x10;
        s0->stateFlags = s0->stateFlags | 0x10080;
    }
}
