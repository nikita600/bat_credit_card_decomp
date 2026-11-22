/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B66AC-0x800B88B8: hypothetical source file overlay2/pickups.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/pickups.h"
#include "core/mapquery.h"
#include "core/slots.h"
#include "core/unpack.h"
#include "overlay2/events.h"
#include "overlay2/gadgetmenu.h"
#include "overlay2/hud.h"
#include "overlay2/player.h"
#include "overlay2/triggers_lights.h"

// 0x800B66AC
/* Adds `step` to the counter cnt[id] of a status effect (ids below 0x20; 0x15 only when the difficulty EffectModeBits & 3 is
 * non-zero, 0x14 only when it is 1) and sets the bit in the flag word *flags. The cap is 1 for the ids 0xF and 0x12, else
 * 10. Returns 1 when the counter was raised, else 0 (it is clamped to the cap when it overflows it). */
u32 AddStatusEffect(s32 step, u32 id, u32 *flags, u8 *cnt)
{
    u32 cap;
    int bit;

    if ((u16)id >= 0x20) {
        return 0;
    }
    if ((s16)id == 0x15 && (EffectModeBits[0] & 3) == 0) {
        return 0;
    }
    if ((s16)id == 0x14 && (EffectModeBits[0] & 3) != 1) {
        return 0;
    }
    cap = ((s16)id == 0xF || (s16)id == 0x12) ? 1 : 0xA;
    bit = (s16)id;
    *flags |= 1 << bit;
    if ((int)(u16)cap < (s16)step) {
        cnt[bit] = cap;
        return 0;
    }
    if (cnt[bit] < (u16)cap) {
        u8 n = step + cnt[bit];

        cnt[bit] = n;
        if ((int)(u16)cap < n) {
            cnt[bit] = cap;
        }
        return 1;
    }
    return 0;
}

// 0x800B67AC
/* Applies a pickup / reward `id` (0..0x59) of the amount `amount` to the player of the slot (probably): health and meter bytes of
 * the player record (+0x1C..0x26, +0x22 / +0x23 counters, +0x24 halfword), collectable bits through AddStatusEffect (ids
 * 0x10..0x1F, 0x20 / 0x21 / 0x39 by difficulty, 0x30..0x38) and the mission / gadget reward routines FireKind1EventForSlot..FireNextKind0Event
 * (ids 0x50..0x59, the game mode CurrentLevelNumber chooses the message of the shared reward 0x55 sub cases). Outputs: *o1 receives the
 * pickup icon / sound (-1 none, -2, 0x48..0x4B), *o2 the effect code; on success it plays the sound ShowMessageFor (ids 0x28 volume)
 * and shows the message StartSpinningModel. Returns non-zero when the pickup was used. */
u16 ApplyPickupToPlayer(Fsm *slot, u32 id_, u32 amount, s16 *o1, s16 *o2)
{
    FxObj *s4 = (FxObj *)P32_GET(slot->obj);
    ActorDef *s0 = (ActorDef *)(uptr)(u32)s4->def;
    u32 id = id_ & 0xFFFF;
    u32 s2 = 0;
    s32 s1 = -1;
    s32 s5 = -1;
    u32 restricted;
    u32 a1;
    u32 diff;
    s32 step;
    u32 *flags;
    u8 *cnt;
    u32 c;

    *o1 = -1;
    *o2 = 0;
    restricted = (s4->flags & 0x18) != 0;
    if (id >= 0x5A) {
        goto end;
    }
    switch (id) {
    case 32:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 0xC;
            *o1 = 0x4A;
            s1 = 0xC;
        } else if (diff == 2) {
            a1 = 0xA;
            *o1 = 0x49;
            s1 = 0xA;
        } else {
            a1 = 8;
            *o1 = 0x48;
            s1 = 0xA;
        }
        flags = &s0->flagsA;
        cnt = s0->cnt38;
        goto collect;
    case 33:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 0xD;
            *o1 = 0x4A;
            s1 = 0xC;
        } else if (diff == 2) {
            a1 = 0xB;
            *o1 = 0x49;
            s1 = 0x19;
        } else {
            a1 = 9;
            *o1 = 0x48;
            s1 = 0xC;
        }
        flags = &s0->flagsA;
        cnt = s0->cnt38;
        goto collect;
    case 57:
        diff = EffectModeBits[0] & 3;
        if (diff == 1) {
            a1 = 7;
            *o1 = 0x4A;
        } else if (diff == 2) {
            a1 = 6;
            *o1 = 0x49;
        } else {
            a1 = 5;
            *o1 = 0x48;
        }
        s1 = 0xB;
        flags = &s0->flagsB;
        cnt = s0->cnt4E;
    collect:
        step = (s16)amount;
        s2 = AddStatusEffect(step, a1, flags, cnt);
        if ((u16)s2 == 0) {
            return 0;
        }
        *o2 = 0xD;
        s5 = 1;
        goto end;
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
    case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31:
    case 34: case 36: case 37:
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x10), &s0->flagsA, s0->cnt38);
        if ((u16)s2 == 0) {
            return 0;
        }
        s1 = ((const ProjKind *)(ProjectileKinds + (id - 0x10) * 40))->id;
        s5 = 1;
        goto set_m2;
    case 48: case 49: case 51: case 52: case 53: case 54: case 55: case 56:
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x30), &s0->flagsB, s0->cnt4E);
        if ((u16)s2 == 0) {
            return 0;
        }
        s5 = 1;
        goto set_m2;
    case 12:
        s2 = 1;
        s5 = 1;
        s1 = 0x7B;
        goto set_m2;
    case 0:
        s2 = 0;
        if (!restricted) {
            s2 = s0->b26 < 0x64;
        }
        if ((u16)s2 != 0) {
            if ((amount & 0xFFFF) == 0xA) {
                amount <<= 1;
            }
            s0->b26 = s0->b26 + amount;
            if (s0->b26 > 0x64) {
                s0->b26 = 0x64;
            }
            s4->flags = s4->flags & 0xFFDFFFFF;
        }
        c = amount & 0xFFFF;
        if (c < 0xA) {
            s1 = 0x7E;
        } else if (c < 0x51) {
            s1 = 0x68;
        } else {
            s1 = 0x69;
        }
        s5 = 4;
        *o1 = -2;
        *o2 = 0xE;
        goto end;
    case 1:
        s2 = s0->b1C < 0x64;
        if ((u16)s2 != 0) {
            s0->b1C = amount + s0->b1C;
            if (s0->b1C > 0x64) {
                s0->b1C = 0x64;
            }
            if (!restricted && s4->cool0 == 0) {
                s0->b1F = s0->b1C;
            }
            SelectHudMessageColours(1);
        }
        s1 = 0x67;
        goto bar;
    case 2:
        s2 = s0->b1D < 0x64;
        if ((u16)s2 != 0) {
            s0->b1D = amount + s0->b1D;
            if (s0->b1D > 0x64) {
                s0->b1D = 0x64;
            }
            if (!restricted && s4->cool1 == 0) {
                s0->b20 = s0->b1D;
            }
            SelectHudMessageColours(2);
        }
        s1 = 0x66;
        goto bar;
    case 3:
        s2 = s0->b1E < 0x64;
        if ((u16)s2 != 0) {
            s0->b1E = amount + s0->b1E;
            if (s0->b1E > 0x64) {
                s0->b1E = 0x64;
            }
            if (!restricted && s4->cool2 == 0) {
                s0->b21 = s0->b1E;
            }
            SelectHudMessageColours(3);
        }
        s1 = 0x65;
    bar:
        s5 = 3;
        *o1 = 0x4B;
        *o2 = 0xF;
        goto end;
    case 4:
        s2 = 0;
        if (!restricted) {
            s2 = s0->b1F < 0x96;
        }
        if ((u16)s2 != 0) {
            s4->cool0 = 0x3C;
            s0->b1F = s0->b1F + (s0->b1C * (amount & 0xFFFF)) / 100;
            if (s0->b1F > 0x96) {
                s0->b1F = 0x96;
            }
        }
        s1 = 0x64;
        goto bar2;
    case 5:
        s2 = 0;
        if (!restricted) {
            s2 = s0->b20 < 0x96;
        }
        if ((u16)s2 != 0) {
            s4->cool1 = 0x3C;
            s0->b20 = s0->b20 + (s0->b1D * (amount & 0xFFFF)) / 100;
            if (s0->b20 > 0x96) {
                s0->b20 = 0x96;
            }
        }
        s1 = 0x63;
        goto bar2;
    case 6:
        s2 = 0;
        if (!restricted) {
            s2 = s0->b21 < 0x96;
        }
        if ((u16)s2 != 0) {
            s4->cool2 = 0x3C;
            s0->b21 = s0->b21 + (s0->b1E * (amount & 0xFFFF)) / 100;
            if (s0->b21 > 0x96) {
                s0->b21 = 0x96;
            }
        }
        s1 = 0x62;
    bar2:
        s5 = 2;
        *o1 = 0x4B;
        *o2 = 0x10;
        goto end;
    case 7:
        c = s0->boostTimer;
        s2 = (s32)c < 0x168;
        s1 = 0x60;
        if ((u16)s2 != 0) {
            if (c == 0) {
                s0->activeMask = s0->storedMask;
            }
            s0->boostTimer = s0->boostTimer + (amount & 0xFFFF) * 60;
            if (s0->boostTimer > 0x168) {
                s0->boostTimer = 0x168;
            }
        }
        s5 = 5;
        goto set_m2;
    case 8:
        s2 = s0->b22 < 6;
        if ((u16)s2 != 0) {
            s0->b22 = amount + s0->b22;
            if (s0->b22 > 6) {
                s0->b22 = 6;
            }
        }
        s1 = 0x61;
        goto set_m12;
    case 11:
        s2 = s0->b23 < 6;
        if ((u16)s2 != 0) {
            s0->b23 = s0->b23 + 1;
            if (s0->b23 > 6) {
                s0->b23 = 6;
            }
        }
        s1 = 0x7C;
    set_m12:
        *o1 = -2;
        *o2 = 0xC;
        goto end;
    case 9:
        if (s4->flags & 0x10) {
            return 0;
        }
        s4->flags = s4->flags | 8;
        s0->b26 = 0x96;
        s2 = 1;
        s4->cool2 = 0;
        s4->cool1 = 0;
        s4->cool0 = 0;
        s4->flags = s4->flags & 0xFFDFFFFF;
        s0->b1F = s0->b1C;
        s0->b20 = s0->b1D;
        s0->b21 = s0->b1E;
        s1 = 0x6A;
        *o1 = 0x4B;
        *o2 = 0x11;
        goto end;
    case 10:
        s2 = 1;
        s4->flags = s4->flags | 0x10;
        s1 = 0x6B;
        s0->b1F = 0x96;
        s0->b20 = 0x96;
        s0->b21 = 0x96;
        s0->b26 = 0x96;
        s4->cool2 = 0;
        s4->cool1 = 0;
        s4->cool0 = 0;
        s4->flags = s4->flags & ~8 & 0xFFDFFFFF;
        *o1 = 0x4B;
        *o2 = 0x12;
        goto end;
    case 80: case 81: case 82: case 83: case 84: case 85: case 86: case 87: case 88: case 89:
        s1 = 0x6C;
        switch (id - 0x50) {
        case 0:
            s2 = CheckKind2Kind3Events();
            goto reward;
        case 1:
            s2 = FireKind1EventForSlot();
            goto reward;
        case 2:
            s2 = FireNextKind2Event();
            goto reward;
        case 3:
            s2 = FireRandomKind4Event();
            goto reward;
        case 4:
            s2 = FireRandomKind5Event();
            goto reward;
        case 5:
            s2 = CheckKind6Event(amount - 0x82);
            if ((u16)s2 == 0) {
                goto fail;
            }
            c = (amount & 0xFFFF) - 0x83;
            if (c >= 0x19) {
                goto reward;
            }
            switch (c) {
            case 0:
                s5 = 7;
                break;
            case 1:
                s5 = 6;
                s1 = 0x7F;
                break;
            case 10:
                c = CurrentLevelNumber[0] - 3;
                if (c < 0x1A) {
                    if (c == 0 || c == 25) {
                        s1 = 0x86;
                    } else if (c == 9 || c == 16 || c == 17 || c == 18) {
                        s1 = 0x72;
                    }
                }
                break;
            case 11:
                c = CurrentLevelNumber[0] - 3;
                if (c < 0x1A) {
                    if (c == 0 || c == 25) {
                        s1 = 0x87;
                    } else if (c == 4 || c == 24) {
                        s1 = 0x88;
                    } else if (c == 1) {
                        s1 = 0x99;
                    }
                }
                break;
            case 24:
                c = CurrentLevelNumber[0];
                if (c == 0xA) {
                    s1 = 0x89;
                } else if (c == 5) {
                    s1 = 0x8F;
                } else if (c == 0xD) {
                    s1 = 0x8B;
                } else if (c == 0x19) {
                    s1 = 0x8D;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 12:
                c = CurrentLevelNumber[0];
                if (c == 0xA) {
                    s1 = 0x8A;
                } else if (c == 5) {
                    s1 = 0x90;
                } else if (c == 0xD) {
                    s1 = 0x8C;
                } else if (c == 0x19) {
                    s1 = 0x8E;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 15:
                c = CurrentLevelNumber[0];
                if (c == 0xF) {
                    s1 = 0x91;
                } else if (c == 6) {
                    s1 = 0x92;
                } else if (c == 0x1B) {
                    s1 = 0x93;
                } else if (c == 0x1C) {
                    s1 = 0x94;
                } else {
                    goto reward_nocheck;
                }
                break;
            case 22:
                c = CurrentLevelNumber[0];
                if (c == 0xE) {
                    s1 = 0x95;
                } else if (c == 5) {
                    s1 = 0x98;
                } else if (c == 0x16) {
                    s1 = 0x96;
                } else if (c == 0x17) {
                    s1 = 0x97;
                } else {
                    goto reward_nocheck;
                }
                break;
            default:
                break;
            }
            goto reward;
        case 6:
            s2 = FireKind7Event(amount);
            goto reward;
        case 7:
            s2 = FireKind1EventMarker();
            goto reward;
        case 8:
            s2 = FireRandomKind0Event();
            goto reward;
        default:
            s2 = FireNextKind0Event();
            if ((u16)s2 == 0) {
                goto fail;
            }
            c = CurrentLevelNumber[0];
            if (c == 2 || c == 9) {
                s1 = 0x81;
            } else {
                goto reward_nocheck;
            }
            goto reward;
        }
    reward:
        if ((u16)s2 == 0) {
            goto fail;
        }
    reward_nocheck:
        if ((u16)s2 == 0) {
            goto fail;
        }
        *o1 = 0x4B;
        *o2 = 0xD;
        if ((s16)s5 == -1) {
            s5 = 0;
        }
        goto done;
    fail:
        if (id == 0x59) {
            goto end;
        }
        *o2 = 0xE;
        s2 = 1;
        s1 = 0x68;
        s0->b26 = s0->b26 + 5;
        s5 = 4;
        if (s0->b26 > 0x64) {
            s0->b26 = 0x64;
        }
        s4->flags = s4->flags & 0xFFDFFFFF;
        goto end;
    set_m2:
        *o1 = -2;
        *o2 = 0xD;
        goto end;
    default:
        break;
    }
end:
done:
    if ((u16)s2 == 0) {
        return 0;
    }
    if ((s16)s5 != -1) {
        ShowMessageFor((u16)s5, 0x28);
    }
    if ((s16)s1 != -1) {
        StartSpinningModel((u16)s1);
    }
    return s2 & 0xFFFF;
}

// 0x800B7448
/* Remaps a pickup id by the round: ids 16 and 19 become 0x20 (when the round is 0 only while MissionsDone < 5), 21, 34, 53..55, 57
 * become 0x20 in rounds 0 and up, 20, 22, 23, 25, 27, 29, 33 become 0x20 from round 1, 9 becomes 7 (round 0 up) and 10 becomes 7
 * (from round 1); when the id was remapped and a slot p is given, ids 7 and 0x20 are stored there (halfword 0x12 = 1, byte 0xF =
 * the id). Returns the (possibly new) id. */
u32 RemapPickupIdByRound(PickupEnt *p, u32 id)
{
    int a2 = -1;
    int v1 = -1;
    u16 changed = 0;
    u32 a1 = id;

    switch ((u16)id < 0x5A ? (u16)id : -1) {
    case 16:
    case 19:
        if (AreaVariant[0] == 0) {
            a2 = MissionsDone < 5;
        } else {
            a2 = 1;
        }
        v1 = 0x20;
        break;
    case 21:
    case 34:
    case 53:
    case 54:
    case 55:
    case 57:
        a2 = 1;
        v1 = 0x20;
        break;
    case 9:
        a2 = 1;
        v1 = 7;
        break;
    case 20:
    case 22:
    case 23:
    case 25:
    case 27:
    case 29:
    case 33:
        a2 = 2;
        v1 = 0x20;
        break;
    case 10:
        a2 = 2;
        v1 = 7;
        break;
    default:
        break;
    }
    if ((s16)v1 != -1) {
        a2 = (s16)a2;
        if (a2 != -1 && AreaVariant[0] < a2) {
            a1 = v1;
            changed = 1;
        }
    }
    if (changed && p != NULL) {
        if ((u16)a1 == 7 || (u16)a1 == 0x20) {
            p->amount = 1;
            p->id = a1;
        }
    }
    return (u16)a1;
}

// 0x800B754C
/* Applies the pickup record rec (id in byte 0xF, amount in halfword 0x12) to the player slot with ApplyPickupToPlayer; when it takes
 * effect stores the two result halfwords (message sprite and sound) in the object block o at 0x40 and 0x3C. Returns the result. */
u32 GivePickupRecord(FileSlot *player, u8 *unused, FxObj *o, PickupEnt *rec)
{
    s16 sound[2];
    u32 r = (u16)ApplyPickupToPlayer(player, rec->id, rec->amount, &sound[0], &sound[1]);

    if (r != 0) {
        o->f40 = sound[0];
        o->kind = sound[1];
    }
    return r;
}

// 0x800B75A8
/* Keeps the object's height (word 4) at or below the ground: raises it to GetMessageVerticalOffset's floor when it is under it, else
 * lowers it to the ceiling GetMessageOffset - 0x200 when it is above that. */
void ClampObjectHeight(FxObj *o)
{
    int h = GetMessageVerticalOffset((const u8 *)(uptr)(u32)o->tile, o->x, o->z);
    int c;

    if (o->y < h) {
        o->y = h;
        return;
    }
    c = MsgOffset3((const u8 *)(uptr)(u32)o->tile, o->x, o->z) - 0x200;
    if (c < o->y) {
        o->y = c;
    }
}

// 0x800B7620
/* State function of a pickup item on the map (slot s). Ends (returns 2) when the item's map cell is marked 0xF. States: 0x19
 * waits for the pickup flag (byte 0xA of the record at 0x34 >= 0x80), 3 / 0x1A / 0x1B lets the player pick it up (when
 * GetPlayerIfInHitBox finds the player inside and GivePickupRecord applies it the script of the record runs and the item turns into
 * state 0x1C), and 0x1C plays the spin-away animation for 21 frames (rises, rotates), then plays the sound, starts the sprite
 * message and finishes. While in a pick-up state the item is drawn (StartModelEffectThunk). */
int PickupLogicState(Fsm *s)
{
    FxObj *o = (FxObj *)P32_GET(s->obj);
    PickupEnt *rec = (PickupEnt *)(uptr)(u32)o->rec;
    u16 drawn = 0;
    u16 st;
    FileSlot *player;

    if ((FLD32(OverlayLoadArea, o->prevCell * 4) & 0xF) == 0xF) {
        return 2;
    }
    st = s->state;
    switch (st) {
    case 0x19:
        if (rec->active >= 0x80) {
            s->state = 0x1B;
        }
        break;
    case 3:
    case 0x1A:
        s->state = 0x1B;
        /* fall through */
    case 0x1B:
        drawn = 1;
        player = (FileSlot *)GetPlayerIfInHitBox((s32 *)o);
        if (player != NULL) {
            if ((u16)GivePickupRecord(player, (u8 *)o, o, rec) != 0) {
                StartObjectScript(o, P32_GET(ScriptSlotList), rec->script);
                o->timer = 0;
                s->state = 0x1C;
            }
        }
        ClampObjectHeight(o);
        break;
    case 0x1C: {
        s16 v;

        o->timer = (u16)o->timer + 1;
        drawn = 1;
        if (o->timer < 0xC) {
            o->y = (u32)o->y + 0x40;
        }
        o->rotX = (o->rotX + 0x18) & 0xFFF;
        o->rotY = (o->rotY + 0x1C) & 0xFFF;
        o->rotZ = (o->rotZ + 0x12) & 0xFFF;
        if (o->timer >= 0x15) {
            if (o->kind != 0) {
                PlaySoundFlat(o->kind);
            }
            v = o->f40;
            if (v == -2) {
                BreakModelIntoDebris(o, o->model);
                P32_SET(rec->slot, NULL);
            } else {
                if (v != -1) {
                    CreateEffectEmitter(o, (u16)v);
                }
                P32_SET(rec->slot, NULL);
            }
            return 2;
        }
        break;
    }
    default:
        break;
    }
    if (drawn != 0) {
        StartModelEffectThunk((u32)(uptr)o, (u8 *)o, rec->model, 0);
    }
    return 0;
}

// 0x800B784C
/* State function of a hovering pickup: in state 3 remembers the height (halfword 0x40) and resets the phase (0x3E); runs the
 * pickup logic PickupLogicState; while idle spins the item (angles +0xC, +0x18, +0x10) and bobs it on a sine of the phase
 * (sine / 24 around the remembered height + 0x255). Returns the result of PickupLogicState (non-zero ends the item). */
int HoveringPickupState(Fsm *s)
{
    FxObj *o = (FxObj *)P32_GET(s->obj);
    int r;
    int a2;
    int sinv;
    int t;

    if (s->state == 3) {
        u32 y = (u32)o->y;

        o->timer = 0;
        o->f40 = y;
    }
    r = PickupLogicState(s);
    if (s->state == 0x1C) {
        return (s16)r;
    }
    a2 = (s16)r;
    if (a2 != 0) {
        return a2;
    }
    o->rotY = (o->rotY + 0x18) & 0xFFF;
    o->rotZ = (o->rotZ + 0x10) & 0xFFF;
    o->rotX = (o->rotX + 0xC) & 0xFFF;
    sinv = (s16)SineTable[(u16)o->timer & 0xFFF];
    o->timer = ((u16)o->timer + 0x1E) & 0xFFF;
    t = (s16)(sinv / 24);
    o->y = (s16)o->f40 + t + 0x255;
    return a2;
}

// 0x800B7960
/* State function of a falling pickup: lowers the item by a speed that depends on its height above the floor (GetMessageVerticalOffset:
 * 0x4C, 0x80, 0x99 or 0xCC per frame), runs the pickup logic, and when the item stopped (height unchanged) switches to the
 * hovering state function HoveringPickupState (state 3). Returns the result of PickupLogicState. */
int FallingPickupState(Fsm *s)
{
    FxObj *o = (FxObj *)P32_GET(s->obj);
    s32 y0 = (u32)o->y;
    int h = GetMessageVerticalOffset((const u8 *)(uptr)(u32)o->tile, o->x, o->z);
    int d = (u32)o->y - h;
    int a1;
    int r;

    if (d >= 0x1801) {
        a1 = 0xCC;
    } else if (d >= 0x1401) {
        a1 = 0x99;
    } else if (d >= 0x1001) {
        a1 = 0x80;
    } else {
        a1 = 0x4C;
    }
    o->y = (u32)o->y - a1;
    r = PickupLogicState(s);
    if ((s16)r != 0) {
        return (s16)r;
    }
    if (y0 == o->y) {
        s->state = 3;
        s->w08 = (u32)(uptr)HoveringPickupState;
    }
    return (s16)r;
}

// 0x800B7A40
/* Creates the pickup object for entry `idx` of the pickup table of a map piece (20 bytes per entry at piece + 0x248; the
 * entry must be active (byte 0xA >= 0x80) and pass IsInMissionProgressWindow on bytes 0xD / 0xE): allocates a slot with the state function
 * PickupStateFunctions[entry byte 9], links entry and slot, places the object in the map cell from the entry's offsets (halfwords 4 and
 * 6), puts it on the floor (or 0x500 below the ceiling when byte 0xB has bit 0x40), loads the model (halfword 0x10) and
 * puts the slot into the list. Returns the slot or NULL. */
FileSlot *CreatePickupObject(void *list, u8 *piece, u32 idx)
{
    PickupEnt *e;
    Fsm *slot;
    FxObj *o;
    u8 *cell;
    int v1;
    int y;

    if (!((u16)idx < MAP_HEADER((MapObj *)piece)->numPickups)) {
        return NULL;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + (u16)idx;
    if (e->active < 0x80) {
        return NULL;
    }
    if ((u16)IsInMissionProgressWindow(e->prog0, e->prog1) == 0) {
        return NULL;
    }
    RemapPickupIdByRound(e, e->id);
    slot = AllocFileSlot((FileCb)(uptr)(u32)PickupStateFunctions[e->kind], -1);
    if (slot == NULL) {
        return NULL;
    }
    o = (FxObj *)P32_GET(slot->obj);
    (o->rec = (u32)(uptr)e);
    P32_SET(e->slot, slot);
    slot->flags = (u16)idx | 0x200;
    (o->map = (u32)(uptr)piece);
    o->prevCell = ((MapObj *)piece)->cell;
    o->cell = ((MapObj *)piece)->cell;
    v1 = ((MapObj *)piece)->cell;
    o->x = ((s16)(v1 - ((v1 / 128) << 7)) << 15) + e->x;
    (o->z = ((((MapObj *)piece)->cell / 128) << 15) + e->z);
    o->rotX = 0;
    o->rotY = 0;
    o->rotZ = 0;
    o->kind = 0;
    cell = GetObjectRecordAtPos(o->x, o->z);
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (e->flags & 0x40) {
        y = MsgOffset3(cell, o->x, o->z) - 0x500;
    } else {
        y = GetMessageVerticalOffset(cell, o->x, o->z);
    }
    o->y = y;
    (o->model = (u32)(uptr)GetModelEntry(e->model));
    SetupModelPlacement(e->model, (u8 *)o);
    LookupActorCell(NULL, (Actor *)o, CreatePickupName);
    RegisterActorInCell2((Actor *)o, o->kind);
    ClampObjectHeight(o);
    o->accX = 0;
    o->accY = 0;
    o->accZ = 0;
    o->velX = 0;
    o->velY = 0;
    o->velZ = 0;
    if (list != NULL) {
        InsertSlotAtFront(list, slot);
    }
    return slot;
}

// 0x800B7C9C
/* Spawns all pickups of a map piece: refreshes the level state (UpdateLevelState), then creates the object of every entry of
 * the piece's pickup table, from the last to the first (CreatePickupObject with the list PickupSlotList). */
void SpawnPiecePickups(u8 *piece)
{
    s16 i;

    UpdateLevelState();
    i = (s16)MAP_HEADER((MapObj *)piece)->numPickups;
    if (i <= 0) {
        return;
    }
    i--;
    for (;;) {
        s16 cur = i;

        CreatePickupObject(P32_GET(PickupSlotList), piece, (u16)cur);
        if (!(cur > 0)) {
            break;
        }
        i = cur - 1;
    }
}

// 0x800B7D14
/* Looks for a pickup entry of kind 2 in the piece's table (from the last to the first), turns it into a normal active entry
 * (kind 0, flags 0x80), spawns its object (CreatePickupObject) and puts it at the position pos. Returns 1 when one was placed. */
u32 SpawnDeferredPickup(u8 *piece, s32 *pos)
{
    s16 n;
    s16 i;

    if (piece == NULL || P32_GET(((MapObj *)piece)->unit) == 0 || P32_GET(P32_GET(((MapObj *)piece)->unit)->base) == 0) {
        return 0;
    }
    n = (s16)MAP_HEADER((MapObj *)piece)->numPickups;
    if (n <= 0) {
        return 0;
    }
    i = n - 1;
    for (;;) {
        PickupEnt *e = P32_GET(((MapObj *)piece)->pickups) + i;

        if (e->kind == 2) {
            Fsm *slot;

            e->kind = 0;
            e->active = 0x80;
            slot = CreatePickupObject(P32_GET(PickupSlotList), piece, (u16)i);
            if (slot != NULL) {
                FxObj *o = (FxObj *)P32_GET(slot->obj);

                o->x = pos[0];
                o->y = pos[1];
                (o->z = pos[2]);
                return 1;
            }
        }
        if (!(i > 0)) {
            break;
        }
        i--;
    }
    return 0;
}

// 0x800B7E18
/* Tests whether idx is a valid index of the pickup table of the object's map piece (idx below the entry count). */
u32 IsValidPickupIndex(void *unused, EvScript *obj, u32 idx, const void *name)
{
    return (u16)idx < MAP_HEADER((MapObj *)P32_GET(obj->piece))->numPickups;
}

// 0x800B7E40
/* Script command: adds command[2] to the activity byte (0xA) of pickup entry command[1] of the map piece; when it reaches
 * 0x80 the entry's object is woken (state 0x1A) or created (CreatePickupObject). Returns 3. */
int ScriptPickupActivityAdd(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    PickupEnt *e;
    u32 old;
    FileSlot *slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, AddPowerPickupName) == 0) {
        return 3;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + cmd->a;
    old = e->active;
    e->active = old + cmd->b;
    slot = P32_GET(e->slot);
    if (e->active < 0x80) {
        return 3;
    }
    if (!(old < 0x80)) {
        return 3;
    }
    if (slot != 0) {
        slot->state = 0x1A;
        return 3;
    }
    CreatePickupObject(P32_GET(PickupSlotList), piece, cmd->a);
    return 3;
}

// 0x800B7F14
/* Script command: subtracts command[2] from the activity byte of pickup entry command[1]; when it falls below 0x80 the entry's
 * object (if any) goes to state 0x19. Returns 3. */
int ScriptPickupActivitySub(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    PickupEnt *e;
    u32 old;
    FileSlot *slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, SubPowerPickupName) == 0) {
        return 3;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + cmd->a;
    old = e->active;
    slot = P32_GET(e->slot);
    e->active = old - cmd->b;
    if (slot == 0) {
        return 3;
    }
    if (e->active >= 0x80) {
        return 3;
    }
    if (old < 0x80) {
        return 3;
    }
    slot->state = 0x19;
    return 3;
}

// 0x800B7FC4
/* Script command: sets the activity byte (0xA) of pickup entry command[1] to command[2]; crossing 0x80 upwards wakes the
 * entry's object (state 0x1A) or creates it, crossing downwards sends it to state 0x19. Returns 3. */
int ScriptPickupActivitySet(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    PickupEnt *e;
    u32 old;
    FileSlot *slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, SetPowerPickupName) == 0) {
        return 3;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + cmd->a;
    old = e->active;
    e->active = cmd->b;
    slot = P32_GET(e->slot);
    if (e->active >= 0x80) {
        if (old < 0x80) {
            if (slot != 0) {
                slot->state = 0x1A;
            } else {
                CreatePickupObject(P32_GET(PickupSlotList), piece, cmd->a);
            }
        }
    } else if (old >= 0x80 && slot != 0) {
        slot->state = 0x19;
    }
    return 3;
}

// 0x800B80A0
/* Script command: moves the object of pickup entry command[1] (if it exists) to a random spot near the script's object
 * (x, z within 450 units from -0xDE, y + 0x200) and refreshes it (LookupActorCell, RegisterActorInCell). Returns 3. */
int ScriptMovePickupNearby(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    FileSlot *slot;
    FxObj *t;
    u16 r1;
    u16 r2;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, GiveWorldPosnName) == 0) {
        return 3;
    }
    slot = P32_GET((P32_GET(((MapObj *)piece)->pickups) + cmd->a)->slot);
    if (slot == 0) {
        return 3;
    }
    t = (FxObj *)P32_GET(slot->obj);
    r1 = GetRandomNumber();
    t->x = obj->pos[0] - 0xDE + (u16)(r1 % 450);
    t->y = obj->pos[1] + 0x200;
    r2 = GetRandomNumber();
    (t->z = obj->pos[2] - 0xDE + (u16)(r2 % 450));
    LookupActorCell(NULL, (Actor *)t, GiveWorldPositionName);
    RegisterActorInCell2((Actor *)t, 0);
    return 3;
}

// 0x800B81F8
/* Condition of a script test on a pickup entry: mode 0 = value non-zero, 1 = value zero, 2 = the entry is active (byte 0xA
 * >= 0x80), 3 = it is inactive; any other mode is true. */
u32 TestPickupEntry(u32 mode, u32 value, PickupEnt *e)
{
    switch ((u16)mode) {
    case 0:
        return value != 0;
    case 1:
        return value == 0;
    case 2:
        return e->active >> 7;
    case 3:
        return e->active < 0x80;
    default:
        return 1;
    }
}

// 0x800B8268
/* Script condition: tests pickup entry command[1] with the mode command[2] (TestPickupEntry on the entry's slot pointer);
 * returns 3 (go on) when it holds or the entry does not exist, else 1 (wait). */
int ScriptWaitPickupTest(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    PickupEnt *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, WaitTillPickupName) == 0) {
        return 3;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + cmd->a;
    if ((u16)TestPickupEntry(cmd->b, (u32)(uptr)P32_GET(e->slot), e) == 0) {
        return 1;
    }
    return 3;
}

// 0x800B82F4
/* Script condition like ScriptWaitPickupTest but returns 2 (branch) when the test holds, else 3 (go on). */
int ScriptBranchPickupTest(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *obj = (EvScript *)P32_GET(f->obj);
    u8 *piece = P32_GET(obj->piece);
    PickupEnt *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd->a, KillIfName) == 0) {
        return 3;
    }
    e = P32_GET(((MapObj *)piece)->pickups) + cmd->a;
    if ((u16)TestPickupEntry(cmd->b, (u32)(uptr)P32_GET(e->slot), e) == 0) {
        return 3;
    }
    return 2;
}

// 0x800B8388
/* Script command: gives the player the pickup with the id command[1] (remapped by the round, RemapPickupIdByRound) and the amount
 * command[2] (ApplyPickupToPlayer), when a player exists. Returns 3. */
int ScriptGivePickup(const ScriptCmd *cmd, Fsm *f)
{
    s16 out[2];

    if (P32_GET(CurrentScene[0]) != NULL) {
        u32 id = RemapPickupIdByRound(NULL, cmd->a);

        ApplyPickupToPlayer((FileSlot *)P32_GET(CurrentScene[0]), (u16)id, cmd->b, &out[0], &out[1]);
    }
    return 3;
}

// 0x800B83F4
/* Script command: switches the game flag bit cmd[1] of GameFlags off (cmd[2] == 0) or on. Flag 0x40 in game mode 9 re-sets
 * the player up (SetupPlayer with the difficulty EffectModeBits & 3); a pending flag 0x1000 runs ResetActorKindRecord for the player object
 * and is cleared. Returns 3. */
int ScriptSetGameFlag(const ScriptCmd *cmd, Fsm *f)
{
    if (cmd->b == 0) {
        GameFlags = GameFlags & ~(1 << cmd->a);
    } else {
        GameFlags = GameFlags | (1 << cmd->a);
    }
    if ((1 << cmd->a) == 0x40 && CurrentLevelNumber[0] == 9) {
        SetupPlayer(P32_GET(CurrentScene[0]), EffectModeBits[0] & 3);
    }
    if (GameFlags & 0x1000) {
        ResetActorKindRecord((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38);
        GameFlags = GameFlags & ~0x1000;
    }
    return 3;
}

// 0x800B84F8
/* Halfword 0 of the 40 byte record idx of the table ShotDamageRecords. */
s16 GetShotDamageIndex(s16 idx)
{
    return ((const ProjKind *)(ShotDamageRecords + idx * 40))->f00;
}

// 0x800B8520
/* Initialises a slot's object: clears the words 0x48 and the halfwords 0x3C / 0x3E and points word 0x44 at the 40 byte record
 * ProjectileKinds[slot byte 0x36]. */
void InitSlotObject(Fsm *s)
{
    FxObj *o = (FxObj *)P32_GET(s->obj);

    o->particles = 0;
    o->kind = 0;
    o->timer = 0;
    o->w44 = (u32)(uptr)ProjectileKinds + (u8)s->flags * 40;
}

// 0x800B8558
/* Applies a hit (record rec: type halfword 0, words 4 and 8 = attacker slot data, offset 0xC = position) with the attack
 * definition `att` to the victim slot `vs` (object vo): the damage is byte 0x13 of the attack for enemies (slot class 0x12xx),
 * else halfword 0xE; against enemies the id 0x77 / 0x79 / 0x78 / 0x7A weapons add a quarter when the attacker's flags
 * match. Tells the attacker (ApplyHit, with a bonus pickup in some cases), spawns hit effects (ApplyAreaDamage,
 * CreateEffectEmitter) for enemies, plays the attack sound / sprite and script triggers (CheckEdgeModelRecords, FireTriggerPair), and
 * starts the victim's hit reaction (StopAllSourceSounds, CreateEffectEmitter, PlaySoundWithPitchSpread). */
void ApplyHitRecord(u32 *rec, Fsm *vs, u8 *vo_, const ProjKind *att)
{
    FxObj *vo = (FxObj *)vo_;
    u16 isEnemy = (vs->flags & 0xFF00) == 0x1200;
    u32 dmg;
    u16 flag6 = 0;

    if (isEnemy) {
        dmg = att->dmgEnemy;
    } else {
        dmg = att->dmg;
    }
    if (isEnemy) {
        flag6 = (att->flags >> 9) & 1;
    }
    if (*(u16 *)rec != 0) {
        Fsm *attacker;

        if (*(u16 *)rec == 6) {
            EnemyObj *ao = (EnemyObj *)P32_GET(((FileSlot *)(uptr)(u32)rec[2])->obj);
            u32 id = att->id;
            u32 k;
            EnemyRec *cr = P32_GET(ao->data);

            if (id == 0x78) {
                k = 4;
            } else if (id < 0x79) {
                k = id == 0x77 ? 3 : 0;
            } else if (id == 0x79) {
                k = 1;
            } else {
                k = id == 0x7A ? 2 : 0;
            }
            switch (k) {
            case 2:
                if (cr->flags & 0x80) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 3:
                if (cr->flags & 1) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 4:
                if (!(cr->flags & 0x81)) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            default:
                break;
            }
        }
        attacker = (FileSlot *)(uptr)(u32)rec[2];
        if (attacker != NULL) {
            if ((GameFlags & 0x100) && (attacker->flags & 0xFF00) == 0x500 && att->id == 4) {
                s16 out[2];

                ApplyPickupToPlayer((FileSlot *)P32_GET(CurrentScene[0]), 0x55, 0x84, &out[0], &out[1]);
            }
            ApplyHit(attacker, vs, (u16)dmg, 5);
        }
        if (isEnemy && (att->flags & 0x100)) {
            s32 p[3];

            ApplyAreaDamage(vs, vo_, 0xA00, (u16)dmg, 0);
            p[0] = vo->x;
            p[1] = vo->y;
            p[2] = vo->z;
            CreateEffectEmitter(p, 0x40);
            p[1] = p[1] + 0x200;
            CreateEffectEmitter(p, 0x42);
            CreateEffectEmitter(p, 0x42);
        }
        if (rec[1] != 0) {
            if (att->flags & 0x40) {
                CheckEdgeModelRecords(rec + 3, (s16)att->areaRadius);
            }
            if (att->flags & 0x20) {
                if (vo->map != 0) {
                    FireTriggerPair((u32)(uptr)vs, 0x100, 0, NULL, (u8 *)(uptr)(u32)rec[1], (u8 *)(uptr)(u32)vo->map);
                }
            }
        }
    }
    if (flag6 == 0) {
        StopAllSourceSounds(vo_);
    }
    if (att->effect != 0) {
        CreateEffectEmitter(rec + 3, att->effect);
    }
    if ((s16)att->sound != 0) {
        PlaySoundWithPitchSpread((const s32 *)vo_, att->sound, 0, 0x96);
    }
}
