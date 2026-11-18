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
u16 ApplyPickupToPlayer(FileSlot *slot, u32 id_, u32 amount, s16 *o1, s16 *o2)
{
    u8 *s4 = (u8 *)FLD32(slot, 0x38);
    u8 *s0 = (u8 *)FLD32(s4, 0x64);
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
    restricted = (FLD32(s4, 0x58) & 0x18) != 0;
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
        flags = (u32 *)(s0 + 0x28);
        cnt = s0 + 0x38;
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
        flags = (u32 *)(s0 + 0x28);
        cnt = s0 + 0x38;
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
        flags = (u32 *)(s0 + 0x2C);
        cnt = s0 + 0x4E;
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
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x10), (u32 *)(s0 + 0x28), s0 + 0x38);
        if ((u16)s2 == 0) {
            return 0;
        }
        s1 = *(u16 *)(ProjectileKinds + (id - 0x10) * 40 + 0x10);
        s5 = 1;
        goto set_m2;
    case 48: case 49: case 51: case 52: case 53: case 54: case 55: case 56:
        s2 = AddStatusEffect((s16)amount, (s16)(id - 0x30), (u32 *)(s0 + 0x2C), s0 + 0x4E);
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
            s2 = s0[0x26] < 0x64;
        }
        if ((u16)s2 != 0) {
            if ((amount & 0xFFFF) == 0xA) {
                amount <<= 1;
            }
            s0[0x26] = s0[0x26] + amount;
            if (s0[0x26] > 0x64) {
                s0[0x26] = 0x64;
            }
            FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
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
        s2 = s0[0x1C] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1C] = amount + s0[0x1C];
            if (s0[0x1C] > 0x64) {
                s0[0x1C] = 0x64;
            }
            if (!restricted && s4[0x5C] == 0) {
                s0[0x1F] = s0[0x1C];
            }
            SelectHudMessageColours(1);
        }
        s1 = 0x67;
        goto bar;
    case 2:
        s2 = s0[0x1D] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1D] = amount + s0[0x1D];
            if (s0[0x1D] > 0x64) {
                s0[0x1D] = 0x64;
            }
            if (!restricted && s4[0x5D] == 0) {
                s0[0x20] = s0[0x1D];
            }
            SelectHudMessageColours(2);
        }
        s1 = 0x66;
        goto bar;
    case 3:
        s2 = s0[0x1E] < 0x64;
        if ((u16)s2 != 0) {
            s0[0x1E] = amount + s0[0x1E];
            if (s0[0x1E] > 0x64) {
                s0[0x1E] = 0x64;
            }
            if (!restricted && s4[0x5E] == 0) {
                s0[0x21] = s0[0x1E];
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
            s2 = s0[0x1F] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5C] = 0x3C;
            s0[0x1F] = s0[0x1F] + (s0[0x1C] * (amount & 0xFFFF)) / 100;
            if (s0[0x1F] > 0x96) {
                s0[0x1F] = 0x96;
            }
        }
        s1 = 0x64;
        goto bar2;
    case 5:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x20] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5D] = 0x3C;
            s0[0x20] = s0[0x20] + (s0[0x1D] * (amount & 0xFFFF)) / 100;
            if (s0[0x20] > 0x96) {
                s0[0x20] = 0x96;
            }
        }
        s1 = 0x63;
        goto bar2;
    case 6:
        s2 = 0;
        if (!restricted) {
            s2 = s0[0x21] < 0x96;
        }
        if ((u16)s2 != 0) {
            s4[0x5E] = 0x3C;
            s0[0x21] = s0[0x21] + (s0[0x1E] * (amount & 0xFFFF)) / 100;
            if (s0[0x21] > 0x96) {
                s0[0x21] = 0x96;
            }
        }
        s1 = 0x62;
    bar2:
        s5 = 2;
        *o1 = 0x4B;
        *o2 = 0x10;
        goto end;
    case 7:
        c = (s16)FLD16(s0, 0x24);
        s2 = (s32)c < 0x168;
        s1 = 0x60;
        if ((u16)s2 != 0) {
            if (c == 0) {
                FLD32(s0, 0x30) = FLD32(s0, 0x34);
            }
            FLD16(s0, 0x24) = FLD16(s0, 0x24) + (amount & 0xFFFF) * 60;
            if ((s16)FLD16(s0, 0x24) > 0x168) {
                FLD16(s0, 0x24) = 0x168;
            }
        }
        s5 = 5;
        goto set_m2;
    case 8:
        s2 = s0[0x22] < 6;
        if ((u16)s2 != 0) {
            s0[0x22] = amount + s0[0x22];
            if (s0[0x22] > 6) {
                s0[0x22] = 6;
            }
        }
        s1 = 0x61;
        goto set_m12;
    case 11:
        s2 = s0[0x23] < 6;
        if ((u16)s2 != 0) {
            s0[0x23] = s0[0x23] + 1;
            if (s0[0x23] > 6) {
                s0[0x23] = 6;
            }
        }
        s1 = 0x7C;
    set_m12:
        *o1 = -2;
        *o2 = 0xC;
        goto end;
    case 9:
        if (FLD32(s4, 0x58) & 0x10) {
            return 0;
        }
        FLD32(s4, 0x58) = FLD32(s4, 0x58) | 8;
        s0[0x26] = 0x96;
        s2 = 1;
        s4[0x5E] = 0;
        s4[0x5D] = 0;
        s4[0x5C] = 0;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
        s0[0x1F] = s0[0x1C];
        s0[0x20] = s0[0x1D];
        s0[0x21] = s0[0x1E];
        s1 = 0x6A;
        *o1 = 0x4B;
        *o2 = 0x11;
        goto end;
    case 10:
        s2 = 1;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) | 0x10;
        s1 = 0x6B;
        s0[0x1F] = 0x96;
        s0[0x20] = 0x96;
        s0[0x21] = 0x96;
        s0[0x26] = 0x96;
        s4[0x5E] = 0;
        s4[0x5D] = 0;
        s4[0x5C] = 0;
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & ~8 & 0xFFDFFFFF;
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
        s0[0x26] = s0[0x26] + 5;
        s5 = 4;
        if (s0[0x26] > 0x64) {
            s0[0x26] = 0x64;
        }
        FLD32(s4, 0x58) = FLD32(s4, 0x58) & 0xFFDFFFFF;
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
u32 RemapPickupIdByRound(u8 *p, u32 id)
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
            FLD16(p, 0x12) = 1;
            p[0xF] = a1;
        }
    }
    return (u16)a1;
}

// 0x800B754C
/* Applies the pickup record rec (id in byte 0xF, amount in halfword 0x12) to the player slot with ApplyPickupToPlayer; when it takes
 * effect stores the two result halfwords (message sprite and sound) in the object block o at 0x40 and 0x3C. Returns the result. */
u32 GivePickupRecord(FileSlot *player, u8 *unused, u8 *o, u8 *rec)
{
    s16 sound[2];
    u32 r = (u16)ApplyPickupToPlayer(player, rec[0xF], FLD16(rec, 0x12), &sound[0], &sound[1]);

    if (r != 0) {
        FLD16(o, 0x40) = sound[0];
        FLD16(o, 0x3C) = sound[1];
    }
    return r;
}

// 0x800B75A8
/* Keeps the object's height (word 4) at or below the ground: raises it to GetMessageVerticalOffset's floor when it is under it, else
 * lowers it to the ceiling GetMessageOffset - 0x200 when it is above that. */
void ClampObjectHeight(u8 *o)
{
    int h = GetMessageVerticalOffset((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
    int c;

    if ((s32)FLD32(o, 4) < h) {
        FLD32(o, 4) = h;
        return;
    }
    c = MsgOffset3((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8)) - 0x200;
    if (c < (s32)FLD32(o, 4)) {
        FLD32(o, 4) = c;
    }
}

// 0x800B7620
/* State function of a pickup item on the map (slot s). Ends (returns 2) when the item's map cell is marked 0xF. States: 0x19
 * waits for the pickup flag (byte 0xA of the record at 0x34 >= 0x80), 3 / 0x1A / 0x1B lets the player pick it up (when
 * GetPlayerIfInHitBox finds the player inside and GivePickupRecord applies it the script of the record runs and the item turns into
 * state 0x1C), and 0x1C plays the spin-away animation for 21 frames (rises, rotates), then plays the sound, starts the sprite
 * message and finishes. While in a pick-up state the item is drawn (StartModelEffectThunk). */
int PickupLogicState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    u8 *rec = (u8 *)FLD32(o, 0x34);
    u16 drawn = 0;
    u16 st;
    FileSlot *player;

    if ((FLD32(OverlayLoadArea, (s16)FLD16(o, 0x2A) * 4) & 0xF) == 0xF) {
        return 2;
    }
    st = FLD16(s, 0x32);
    switch (st) {
    case 0x19:
        if (rec[0xA] >= 0x80) {
            FLD16(s, 0x32) = 0x1B;
        }
        break;
    case 3:
    case 0x1A:
        FLD16(s, 0x32) = 0x1B;
        /* fall through */
    case 0x1B:
        drawn = 1;
        player = (FileSlot *)GetPlayerIfInHitBox((s32 *)o);
        if (player != NULL) {
            if ((u16)GivePickupRecord(player, o, o, rec) != 0) {
                StartObjectScript(o, ScriptSlotList, rec[0xC]);
                FLD16(o, 0x3E) = 0;
                FLD16(s, 0x32) = 0x1C;
            }
        }
        ClampObjectHeight(o);
        break;
    case 0x1C: {
        s16 v;

        FLD16(o, 0x3E) = FLD16(o, 0x3E) + 1;
        drawn = 1;
        if ((s16)FLD16(o, 0x3E) < 0xC) {
            FLD32(o, 4) = FLD32(o, 4) + 0x40;
        }
        FLD16(o, 0x10) = (FLD16(o, 0x10) + 0x18) & 0xFFF;
        FLD16(o, 0x12) = (FLD16(o, 0x12) + 0x1C) & 0xFFF;
        FLD16(o, 0x14) = (FLD16(o, 0x14) + 0x12) & 0xFFF;
        if ((s16)FLD16(o, 0x3E) >= 0x15) {
            if (FLD16(o, 0x3C) != 0) {
                PlaySoundFlat(FLD16(o, 0x3C));
            }
            v = FLD16(o, 0x40);
            if (v == -2) {
                BreakModelIntoDebris(o, FLD32(o, 0x38));
                FLD32(rec, 0) = 0;
            } else {
                if (v != -1) {
                    CreateEffectEmitter(o, (u16)v);
                }
                FLD32(rec, 0) = 0;
            }
            return 2;
        }
        break;
    }
    default:
        break;
    }
    if (drawn != 0) {
        StartModelEffectThunk((u32)o, o, FLD16(rec, 0x10), 0);
    }
    return 0;
}

// 0x800B784C
/* State function of a hovering pickup: in state 3 remembers the height (halfword 0x40) and resets the phase (0x3E); runs the
 * pickup logic PickupLogicState; while idle spins the item (angles +0xC, +0x18, +0x10) and bobs it on a sine of the phase
 * (sine / 24 around the remembered height + 0x255). Returns the result of PickupLogicState (non-zero ends the item). */
int HoveringPickupState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    int r;
    int a2;
    int sinv, t;

    if (FLD16(s, 0x32) == 3) {
        u32 y = FLD32(o, 4);

        FLD16(o, 0x3E) = 0;
        FLD16(o, 0x40) = y;
    }
    r = PickupLogicState(s);
    if (FLD16(s, 0x32) == 0x1C) {
        return (s16)r;
    }
    a2 = (s16)r;
    if (a2 != 0) {
        return a2;
    }
    FLD16(o, 0x12) = (FLD16(o, 0x12) + 0x18) & 0xFFF;
    FLD16(o, 0x14) = (FLD16(o, 0x14) + 0x10) & 0xFFF;
    FLD16(o, 0x10) = (FLD16(o, 0x10) + 0xC) & 0xFFF;
    sinv = (s16)SineTable[FLD16(o, 0x3E) & 0xFFF];
    FLD16(o, 0x3E) = (FLD16(o, 0x3E) + 0x1E) & 0xFFF;
    t = (s16)(sinv / 24);
    FLD32(o, 4) = (s16)FLD16(o, 0x40) + t + 0x255;
    return a2;
}

// 0x800B7960
/* State function of a falling pickup: lowers the item by a speed that depends on its height above the floor (GetMessageVerticalOffset:
 * 0x4C, 0x80, 0x99 or 0xCC per frame), runs the pickup logic, and when the item stopped (height unchanged) switches to the
 * hovering state function HoveringPickupState (state 3). Returns the result of PickupLogicState. */
int FallingPickupState(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);
    s32 y0 = FLD32(o, 4);
    int h = GetMessageVerticalOffset((const u8 *)FLD32(o, 0x30), FLD32(o, 0), FLD32(o, 8));
    int d = FLD32(o, 4) - h;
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
    FLD32(o, 4) = FLD32(o, 4) - a1;
    r = PickupLogicState(s);
    if ((s16)r != 0) {
        return (s16)r;
    }
    if (y0 == (s32)FLD32(o, 4)) {
        FLD16(s, 0x32) = 3;
        FLD32(s, 8) = (u32)HoveringPickupState;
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
    u8 *e;
    FileSlot *slot;
    u8 *o;
    u8 *cell;
    int v1, y;

    if (!((u16)idx < FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A))) {
        return NULL;
    }
    e = (u8 *)FLD32(piece, 0x248) + (u16)idx * 20;
    if (e[0xA] < 0x80) {
        return NULL;
    }
    if ((u16)IsInMissionProgressWindow(e[0xD], e[0xE]) == 0) {
        return NULL;
    }
    RemapPickupIdByRound(e, e[0xF]);
    slot = AllocFileSlot((FileCb)PickupStateFunctions[e[9]], -1);
    if (slot == NULL) {
        return NULL;
    }
    o = (u8 *)FLD32(slot, 0x38);
    FLD32(o, 0x34) = (u32)e;
    FLD32(e, 0) = (u32)slot;
    FLD16(slot, 0x36) = (u16)idx | 0x200;
    FLD32(o, 0x2C) = (u32)piece;
    FLD16(o, 0x2A) = FLD16(piece, 2);
    FLD16(o, 0x28) = FLD16(piece, 2);
    v1 = (s16)FLD16(piece, 2);
    FLD32(o, 0) = ((s16)(v1 - ((v1 / 128) << 7)) << 15) + FLD16(e, 4);
    FLD32(o, 8) = (((s16)FLD16(piece, 2) / 128) << 15) + FLD16(e, 6);
    FLD16(o, 0x10) = 0;
    FLD16(o, 0x12) = 0;
    FLD16(o, 0x14) = 0;
    FLD16(o, 0x3C) = 0;
    cell = GetObjectRecordAtPos(FLD32(o, 0), FLD32(o, 8));
    if (cell == NULL) {
        ReleaseFileSlot(slot);
        return NULL;
    }
    if (e[0xB] & 0x40) {
        y = MsgOffset3(cell, FLD32(o, 0), FLD32(o, 8)) - 0x500;
    } else {
        y = GetMessageVerticalOffset(cell, FLD32(o, 0), FLD32(o, 8));
    }
    FLD32(o, 4) = y;
    FLD32(o, 0x38) = (u32)GetModelEntry(FLD16(e, 0x10));
    SetupModelPlacement(FLD16(e, 0x10), o);
    LookupActorCell(NULL, (Actor *)o, D_8008F320);
    RegisterActorInCell2((Actor *)o, FLD16(o, 0x3C));
    ClampObjectHeight(o);
    FLD16(o, 0x20) = 0;
    FLD16(o, 0x22) = 0;
    FLD16(o, 0x24) = 0;
    FLD16(o, 0x18) = 0;
    FLD16(o, 0x1A) = 0;
    FLD16(o, 0x1C) = 0;
    if (list != NULL) {
        InsertSlotAtFront(list, slot);
    }
    return slot;
}

// 0x800B7C9C
/* Spawns all pickups of a map piece: refreshes the level state (UpdateLevelState), then creates the object of every entry of
 * the piece's pickup table, from the last to the first (CreatePickupObject with the list D_800D2AA4). */
void SpawnPiecePickups(u8 *piece)
{
    s16 i;

    UpdateLevelState();
    i = (s16)FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A);
    if (i <= 0) {
        return;
    }
    i--;
    for (;;) {
        s16 cur = i;

        CreatePickupObject(D_800D2AA4, piece, (u16)cur);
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

    if (piece == NULL || FLD32(piece, 0x228) == 0 || FLD32(FLD32(piece, 0x228), 4) == 0) {
        return 0;
    }
    n = (s16)FLD16(FLD32(FLD32(piece, 0x228), 4), 0x5A);
    if (n <= 0) {
        return 0;
    }
    i = n - 1;
    for (;;) {
        u8 *e = (u8 *)FLD32(piece, 0x248) + i * 20;

        if (e[9] == 2) {
            FileSlot *slot;

            e[9] = 0;
            e[0xA] = 0x80;
            slot = CreatePickupObject(D_800D2AA4, piece, (u16)i);
            if (slot != NULL) {
                u8 *o = (u8 *)FLD32(slot, 0x38);

                FLD32(o, 0) = pos[0];
                FLD32(o, 4) = pos[1];
                FLD32(o, 8) = pos[2];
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
u32 IsValidPickupIndex(void *unused, u8 *obj, u32 idx, const void *name)
{
    return (u16)idx < FLD16(FLD32(FLD32(FLD32(obj, 0x10), 0x228), 4), 0x5A);
}

// 0x800B7E40
/* Script command: adds command[2] to the activity byte (0xA) of pickup entry command[1] of the map piece; when it reaches
 * 0x80 the entry's object is woken (state 0x1A) or created (CreatePickupObject). Returns 3. */
int ScriptPickupActivityAdd(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F330) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    e[0xA] = old + cmd[2];
    slot = FLD32(e, 0);
    if (e[0xA] < 0x80) {
        return 3;
    }
    if (!(old < 0x80)) {
        return 3;
    }
    if (slot != 0) {
        FLD16(slot, 0x32) = 0x1A;
        return 3;
    }
    CreatePickupObject(D_800D2AA4, piece, cmd[1]);
    return 3;
}

// 0x800B7F14
/* Script command: subtracts command[2] from the activity byte of pickup entry command[1]; when it falls below 0x80 the entry's
 * object (if any) goes to state 0x19. Returns 3. */
int ScriptPickupActivitySub(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F33C) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    slot = FLD32(e, 0);
    e[0xA] = old - cmd[2];
    if (slot == 0) {
        return 3;
    }
    if (e[0xA] >= 0x80) {
        return 3;
    }
    if (old < 0x80) {
        return 3;
    }
    FLD16(slot, 0x32) = 0x19;
    return 3;
}

// 0x800B7FC4
/* Script command: sets the activity byte (0xA) of pickup entry command[1] to command[2]; crossing 0x80 upwards wakes the
 * entry's object (state 0x1A) or creates it, crossing downwards sends it to state 0x19. Returns 3. */
int ScriptPickupActivitySet(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;
    u32 old, slot;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F348) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    old = e[0xA];
    e[0xA] = cmd[2];
    slot = FLD32(e, 0);
    if (e[0xA] >= 0x80) {
        if (old < 0x80) {
            if (slot != 0) {
                FLD16(slot, 0x32) = 0x1A;
            } else {
                CreatePickupObject(D_800D2AA4, piece, cmd[1]);
            }
        }
    } else if (old >= 0x80 && slot != 0) {
        FLD16(slot, 0x32) = 0x19;
    }
    return 3;
}

// 0x800B80A0
/* Script command: moves the object of pickup entry command[1] (if it exists) to a random spot near the script's object
 * (x, z within 450 units from -0xDE, y + 0x200) and refreshes it (LookupActorCell, RegisterActorInCell). Returns 3. */
int ScriptMovePickupNearby(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u32 slot;
    u8 *t;
    u16 r1, r2;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F354) == 0) {
        return 3;
    }
    slot = FLD32((u8 *)FLD32(piece, 0x248) + cmd[1] * 20, 0);
    if (slot == 0) {
        return 3;
    }
    t = (u8 *)FLD32(slot, 0x38);
    r1 = GetRandomNumber();
    FLD32(t, 0) = FLD32(obj, 0x14) - 0xDE + (u16)(r1 % 450);
    FLD32(t, 4) = FLD32(obj, 0x18) + 0x200;
    r2 = GetRandomNumber();
    FLD32(t, 8) = FLD32(obj, 0x1C) - 0xDE + (u16)(r2 % 450);
    LookupActorCell(NULL, (Actor *)t, D_8008F364);
    RegisterActorInCell2((Actor *)t, 0);
    return 3;
}

// 0x800B81F8
/* Condition of a script test on a pickup entry: mode 0 = value non-zero, 1 = value zero, 2 = the entry is active (byte 0xA
 * >= 0x80), 3 = it is inactive; any other mode is true. */
u32 TestPickupEntry(u32 mode, u32 value, u8 *e)
{
    switch ((u16)mode) {
    case 0:
        return value != 0;
    case 1:
        return value == 0;
    case 2:
        return e[0xA] >> 7;
    case 3:
        return e[0xA] < 0x80;
    default:
        return 1;
    }
}

// 0x800B8268
/* Script condition: tests pickup entry command[1] with the mode command[2] (TestPickupEntry on the entry's slot pointer);
 * returns 3 (go on) when it holds or the entry does not exist, else 1 (wait). */
int ScriptWaitPickupTest(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F378) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)TestPickupEntry(cmd[2], FLD32(e, 0), e) == 0) {
        return 1;
    }
    return 3;
}

// 0x800B82F4
/* Script condition like ScriptWaitPickupTest but returns 2 (branch) when the test holds, else 3 (go on). */
int ScriptBranchPickupTest(const u8 *cmd, Fsm *f)
{
    u8 *obj = (u8 *)FLD32(f, 0x38);
    u8 *piece = (u8 *)FLD32(obj, 0x10);
    u8 *e;

    if ((u16)IsValidPickupIndex(piece, obj, cmd[1], D_8008F384) == 0) {
        return 3;
    }
    e = (u8 *)FLD32(piece, 0x248) + cmd[1] * 20;
    if ((u16)TestPickupEntry(cmd[2], FLD32(e, 0), e) == 0) {
        return 3;
    }
    return 2;
}

// 0x800B8388
/* Script command: gives the player the pickup with the id command[1] (remapped by the round, RemapPickupIdByRound) and the amount
 * command[2] (ApplyPickupToPlayer), when a player exists. Returns 3. */
int ScriptGivePickup(const u8 *cmd, Fsm *f)
{
    s16 out[2];

    if (CurrentScene[0] != NULL) {
        u32 id = RemapPickupIdByRound(NULL, cmd[1]);

        ApplyPickupToPlayer((FileSlot *)CurrentScene[0], (u16)id, cmd[2], &out[0], &out[1]);
    }
    return 3;
}

// 0x800B83F4
/* Script command: switches the game flag bit cmd[1] of GameFlags off (cmd[2] == 0) or on. Flag 0x40 in game mode 9 re-sets
 * the player up (SetupPlayer with the difficulty EffectModeBits & 3); a pending flag 0x1000 runs ResetActorKindRecord for the player object
 * and is cleared. Returns 3. */
int ScriptSetGameFlag(const u8 *cmd, Fsm *f)
{
    if (cmd[2] == 0) {
        GameFlags = GameFlags & ~(1 << cmd[1]);
    } else {
        GameFlags = GameFlags | (1 << cmd[1]);
    }
    if ((1 << cmd[1]) == 0x40 && CurrentLevelNumber[0] == 9) {
        SetupPlayer(CurrentScene[0], EffectModeBits[0] & 3);
    }
    if (GameFlags & 0x1000) {
        ResetActorKindRecord((Actor *)FLD32((u8 *)CurrentScene[0], 0x38));
        GameFlags = GameFlags & ~0x1000;
    }
    return 3;
}

// 0x800B84F8
/* Halfword 0 of the 40 byte record idx of the table ShotDamageRecords. */
s16 GetShotDamageIndex(s16 idx)
{
    return *(s16 *)((u8 *)ShotDamageRecords + idx * 40);
}

// 0x800B8520
/* Initialises a slot's object: clears the words 0x48 and the halfwords 0x3C / 0x3E and points word 0x44 at the 40 byte record
 * ProjectileKinds[slot byte 0x36]. */
void InitSlotObject(FileSlot *s)
{
    u8 *o = (u8 *)FLD32(s, 0x38);

    FLD32(o, 0x48) = 0;
    FLD16(o, 0x3C) = 0;
    FLD16(o, 0x3E) = 0;
    FLD32(o, 0x44) = (u32)ProjectileKinds + *((u8 *)s + 0x36) * 40;
}

// 0x800B8558
/* Applies a hit (record rec: type halfword 0, words 4 and 8 = attacker slot data, offset 0xC = position) with the attack
 * definition `att` to the victim slot `vs` (object vo): the damage is byte 0x13 of the attack for enemies (slot class 0x12xx),
 * else halfword 0xE; against enemies the id 0x77 / 0x79 / 0x78 / 0x7A weapons add a quarter when the attacker's flags
 * match. Tells the attacker (ApplyHit, with a bonus pickup in some cases), spawns hit effects (ApplyAreaDamage,
 * CreateEffectEmitter) for enemies, plays the attack sound / sprite and script triggers (CheckEdgeModelRecords, FireTriggerPair), and
 * starts the victim's hit reaction (StopAllSourceSounds, CreateEffectEmitter, PlaySoundWithPitchSpread). */
void ApplyHitRecord(u32 *rec, FileSlot *vs, u8 *vo, u8 *att)
{
    u16 isEnemy = (FLD16(vs, 0x36) & 0xFF00) == 0x1200;
    u32 dmg;
    u16 flag6 = 0;

    if (isEnemy) {
        dmg = att[0x13];
    } else {
        dmg = FLD16(att, 0xE);
    }
    if (isEnemy) {
        flag6 = (FLD16(att, 0xC) >> 9) & 1;
    }
    if (*(u16 *)rec != 0) {
        FileSlot *attacker;

        if (*(u16 *)rec == 6) {
            u8 *ao = (u8 *)FLD32(rec[2], 0x38);
            u32 id = FLD16(att, 0x10);
            u32 k;
            u8 *cr = (u8 *)FLD32(ao, 0x34);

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
                if (FLD16(cr, 0x16) & 0x80) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 3:
                if (FLD16(cr, 0x16) & 1) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            case 4:
                if (!(FLD16(cr, 0x16) & 0x81)) {
                    dmg = ((u16)dmg * 5) >> 2;
                }
                break;
            default:
                break;
            }
        }
        attacker = (FileSlot *)rec[2];
        if (attacker != NULL) {
            if ((GameFlags & 0x100) && (FLD16(attacker, 0x36) & 0xFF00) == 0x500 && FLD16(att, 0x10) == 4) {
                s16 out[2];

                ApplyPickupToPlayer((FileSlot *)CurrentScene[0], 0x55, 0x84, &out[0], &out[1]);
            }
            ApplyHit(attacker, vs, (u16)dmg, 5);
        }
        if (isEnemy && (FLD16(att, 0xC) & 0x100)) {
            s32 p[3];

            ApplyAreaDamage(vs, vo, 0xA00, (u16)dmg, 0);
            p[0] = FLD32(vo, 0);
            p[1] = FLD32(vo, 4);
            p[2] = FLD32(vo, 8);
            CreateEffectEmitter(p, 0x40);
            p[1] = p[1] + 0x200;
            CreateEffectEmitter(p, 0x42);
            CreateEffectEmitter(p, 0x42);
        }
        if (rec[1] != 0) {
            if (FLD16(att, 0xC) & 0x40) {
                CheckEdgeModelRecords(rec + 3, (s16)FLD16(att, 0x1C));
            }
            if (FLD16(att, 0xC) & 0x20) {
                if (FLD32(vo, 0x2C) != 0) {
                    FireTriggerPair((u32)vs, 0x100, 0, NULL, (u8 *)rec[1], (u8 *)FLD32(vo, 0x2C));
                }
            }
        }
    }
    if (flag6 == 0) {
        StopAllSourceSounds(vo);
    }
    if (FLD16(att, 0x1E) != 0) {
        CreateEffectEmitter(rec + 3, FLD16(att, 0x1E));
    }
    if ((s16)FLD16(att, 0x20) != 0) {
        PlaySoundWithPitchSpread((const s32 *)vo, FLD16(att, 0x20), 0, 0x96);
    }
}
