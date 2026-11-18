/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800B5054-0x800B66AC: hypothetical source file overlay2/triggers_lights.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/triggers_lights.h"
#include "core/mapquery.h"
#include "overlay2/script.h"

// 0x800B5054
/* Map trigger test between two records: looks up the trigger entries (6 bytes in the table at piece + 0x254, index in
 * byte 7 of a3 and a4; the default DefaultTriggerEntry) and, for the entry whose flags match the mask (bits & 0x2AA for the first,
 * & 0x555 for the second; the 0x7000 group must agree) and whose level byte passes, counts its repeat byte down and starts
 * the script of the entry (StartPieceScript). Returns 1 when any entry fired, else 0. */
u32 FireTriggerPair(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *a4, u8 *piece)
{
    u8 *s0;
    u8 *t0;
    u32 i3, i4;
    u16 s1 = 0;
    u16 s2 = 0;
    u32 grp;

    if (piece == NULL) {
        return 0;
    }
    if (a4 == NULL) {
        a4 = DefaultTriggerEntry;
    }
    if (a3 == NULL) {
        a3 = DefaultTriggerEntry;
    }
    i3 = a3[7];
    s0 = (u8 *)FLD32(piece, 0x254) + i3 * 6;
    if ((mask & 0x800) && !(FLD16(s0, 0) & 0x800)) {
        i3 = 0;
    }
    i4 = a4[7];
    t0 = (u8 *)FLD32(piece, 0x254) + i4 * 6;
    if ((mask & 0x800) && !(FLD16(t0, 0) & 0x800)) {
        i4 = 0;
    }
    if (i4 == i3) {
        return 0;
    }
    grp = mask & 0x7000;
    if (i3 != 0 && s0[4] != 0) {
        u32 fl = FLD16(s0, 0);
        u32 a0 = (fl & mask) & 0x2AA;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x80)) {
                s2 = 1;
            } else if ((u8)lvl < s0[3]) {
                s2 = 1;
            }
        }
    }
    if (i4 != 0 && t0[4] != 0) {
        u32 fl = FLD16(t0, 0);
        u32 a0 = (fl & mask) & 0x555;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x40)) {
                s1 = 1;
            } else if (t0[3] < (u8)lvl) {
                s1 = 1;
            }
        }
    }
    if (s1 != 0) {
        if (t0[4] != 0xFF) {
            t0[4]--;
        }
        StartPieceScript(piece, ScriptSlotList, t0[2], 0, 0);
    }
    if (s2 != 0) {
        if (s0[4] != 0xFF) {
            s0[4]--;
        }
        StartPieceScript(piece, ScriptSlotList, s0[2], 0, 0);
    }
    return s1 != 0 || s2 != 0;
}

// 0x800B52C0
/* Single record version of FireTriggerPair: tests the trigger entry of a3 (index in byte 7, entry byte 5 must be non-zero)
 * against the mask (bits 0x40 etc., the 0x7000 group must agree), counts the repeat byte down and starts the entry's script
 * (byte 5). Returns 1 when it fired. */
u32 FireTrigger(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *piece)
{
    u8 *ent;
    u16 s0 = 0;
    u32 grp;

    if (piece == NULL || a3 == NULL) {
        return 0;
    }
    grp = mask & 0x7000;
    if (a3[7] == 0) {
        return 0;
    }
    ent = (u8 *)FLD32(piece, 0x254) + a3[7] * 6;
    if (ent[5] == 0) {
        return 0;
    }
    if (ent[4] != 0) {
        u32 fl = FLD16(ent, 0);
        u32 v1 = fl & mask;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            v1 = 0;
        }
        if (v1 != 0) {
            if (!(v1 & 0x40)) {
                s0 = 1;
            } else if (ent[3] < (u8)lvl) {
                s0 = 1;
            }
        }
    }
    if (s0 != 0) {
        if (ent[4] != 0xFF) {
            ent[4]--;
        }
        StartPieceScript(piece, ScriptSlotList, ent[5], 0, 0);
    }
    return s0;
}

// 0x800B53CC
/* Script command: sets the repeat counter (byte 4) of the trigger entry command[1] of the map piece of the slot's object to
 * command[2]; returns 3. */
int ScriptSetTriggerRepeat(const u8 *cmd, Fsm *f)
{
    u8 *p = (u8 *)FLD32(FLD32(f, 0x38), 0x10);

    if (p != NULL) {
        *((u8 *)FLD32(p, 0x254) + cmd[1] * 6 + 4) = cmd[2];
    }
    return 3;
}

// 0x800B540C
/* Map light colour animation, switching on: for the light record idx of the map piece (20 byte records at piece + 0x664;
 * colours A at +0 and B at +4, mode in byte 0x10 & 0x7F, state byte 0x11) runs the mode's transition when a change is pending
 * (state non-zero), then copies the colour that belongs to the state (A when it is 1, else B) to the piece's light colour
 * table at piece + 0xC + idx * 4. */
void SwitchOnMapLight(u32 idx, u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664) + (u16)idx * 20;
    u8 *dst;

    if (rec[0x11] == 0) {
        return;
    }
    switch (rec[0x10] & 0x7F) {
    case 0:
        if ((s16)FLD16(rec, 8) == 0) {
            rec[0x11] = 0;
            FLD16(rec, 0xC) = 0;
        } else {
            FLD16(rec, 0xC) = 1;
            FLD16(rec, 0xE) = 0;
            rec[0x11] = 1;
        }
        break;
    case 1:
        FLD16(rec, 0xA) = 1;
        rec[0x11] = 0;
        FLD16(rec, 8) = FLD16(rec, 0xE);
        break;
    case 2:
    case 5:
        rec[0x11] = 0;
        FLD16(rec, 8) = GlobalByteTable[0];
        break;
    case 3:
        rec[0x11] = 0;
        FLD16(rec, 0xC) = FLD16(rec, 0xA);
        break;
    case 6:
        FLD16(rec, 0xA) = 0;
        rec[0x11] = 1;
        break;
    case 7:
        FLD16(rec, 0xA) = 0;
        if ((s16)FLD16(rec, 0xC) == 0) {
            rec[0x11] = 0;
        } else {
            rec[0x11] = 1;
        }
        break;
    default:
        break;
    }
    if (rec[0x11] != 1) {
        rec += 4;
    }
    dst = piece + 0xC + (u16)idx * 4;
    dst[0] = rec[0];
    dst[1] = rec[1];
    dst[2] = rec[2];
}

// 0x800B5540
/* Map light colour animation, switching off: for a record whose state is not 1 mode 0 either sets state 1 (halfword 0xA
 * zero) or starts the fade (0xC = -1, saves 0xA in 0xE), the modes 1..7 set state 1; then copies the colour of the state to
 * the piece's colour table like SwitchOnMapLight. */
void SwitchOffMapLight(u32 idx, u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664) + (u16)idx * 20;
    u8 *dst;
    u32 mode;

    if (rec[0x11] == 1) {
        return;
    }
    mode = rec[0x10] & 0x7F;
    if (mode == 0) {
        if ((s16)FLD16(rec, 0xA) == 0) {
            rec[0x11] = 1;
            FLD16(rec, 0xC) = 0;
        } else {
            u16 v = FLD16(rec, 0xA);

            FLD16(rec, 0xC) = (u16)-1;
            rec[0x11] = 0;
            FLD16(rec, 0xE) = v;
        }
    } else if (mode < 8) {
        rec[0x11] = 1;
    }
    if (rec[0x11] != 1) {
        rec += 4;
    }
    dst = piece + 0xC + (u16)idx * 4;
    dst[0] = rec[0];
    dst[1] = rec[1];
    dst[2] = rec[2];
}

// 0x800B560C
/* Per frame update of the map piece's light records: fades the colours of the records with the state bits 0x80 (colour B)
 * and 0x40 (colour A) towards the piece's ambient colour (word 0x20C, halfway), advances the record's power
 * (ResolveAnimPower) and applies the switch on / off transition for power >= 0x80 or below. */
void UpdatePieceLights(u8 *piece)
{
    u8 *rec = (u8 *)FLD32(piece, 0x664);
    int i;

    for (i = 0; i < (int)FLD16(piece, 0x224); i++, rec += 0x14) {
        if (rec[0x11] & 0x80) {
            LoadAverageCol(rec + 4, (u8 *)FLD32(piece, 0x20C), 0x800, 0x800, rec + 4);
        }
        if (rec[0x11] & 0x40) {
            LoadAverageCol(rec, (u8 *)FLD32(piece, 0x20C), 0x800, 0x800, rec);
        }
        FLD16(rec, 0x12) = ResolveAnimPower(FLD16(rec, 0x12));
        if (FLD16(rec, 0x12) >= 0x80) {
            SwitchOnMapLight((u16)i, piece);
        } else {
            SwitchOffMapLight((u16)i, piece);
        }
    }
}

// 0x800B56FC
/* Script command: adds command[2] to the power of light record command[1] of the map piece; when it crosses 0x80 upwards
 * the switch on transition runs (SwitchOnMapLight). Returns 3. */
int ScriptMapLightPowerAdd(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old + cmd[2];
    if (FLD16(rec, 0x12) >= 0x80 && old < 0x80) {
        SwitchOnMapLight(cmd[1], piece);
    }
    return 3;
}

// 0x800B5774
/* Script command: subtracts command[2] from the power of light record command[1]; when it falls below 0x80 the switch off
 * transition runs (SwitchOffMapLight). Returns 3. */
int ScriptMapLightPowerSub(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = old - cmd[2];
    if (FLD16(rec, 0x12) < 0x80 && old >= 0x80) {
        SwitchOffMapLight(cmd[1], piece);
    }
    return 3;
}

// 0x800B57EC
/* Script command: sets the power of light record command[1] to ResolveAnimPower(command[2]) and runs the switch on / off
 * transition when it crosses 0x80. Returns 3. */
int ScriptMapLightPowerSet(const u8 *cmd, Fsm *f)
{
    u8 *piece = (u8 *)FLD32(FLD32(f, 0x38), 0x10);
    u8 *rec = (u8 *)FLD32(piece, 0x664) + cmd[1] * 20;
    u16 old = FLD16(rec, 0x12);

    FLD16(rec, 0x12) = ResolveAnimPower(cmd[2]);
    if (FLD16(rec, 0x12) >= 0x80) {
        if (old < 0x80) {
            SwitchOnMapLight(cmd[1], piece);
        }
    } else if (old >= 0x80) {
        SwitchOffMapLight(cmd[1], piece);
    }
    return 3;
}

// 0x800B58A0
/* Steps n light colour records (20 bytes each: colours A at +0 and B at +4, halfwords 8, 0xA, 0xC, 0xE as timers, mode in
 * byte 0x10, state in byte 0x11, power in halfword 0x12) by one frame and writes the current colour of each into the output
 * table out (4 bytes per record). A record runs when its power is at least 0x80 (mode 0: when halfword 0xC is non-zero).
 * Modes: 0 = fade between the colours by the timer 0xE, 1 = blink a counted number of times, 2 / 5 = alternate with random
 * periods, 3 = alternate with the periods 8 / 0xA, 4 = static, 6 = blend while the timer 0xA is inside the window,
 * 7 = on inside a window of the timer. */
void StepLightRecords(u8 *rec, u8 *out, int n)
{
    int i;

    for (i = 0; i < n; i++, rec += 0x14, out += 4) {
        u8 *s1 = NULL;
        u8 *colA = rec;
        u8 *colB = rec + 4;
        u8 mode = rec[0x10] & 0x7F;
        u32 active;

        if (mode == 0) {
            active = (s16)FLD16(rec, 0xC) != 0;
        } else {
            active = !(FLD16(rec, 0x12) < 0x80);
        }
        if (active == 0) {
            goto store;
        }
        switch (mode) {
        case 1:
            if ((s16)FLD16(rec, 8) <= 0) {
                break;
            }
            FLD16(rec, 0xA) = FLD16(rec, 0xA) - 1;
            if (rec[0x11] == 1) {
                if ((s16)FLD16(rec, 0xA) >= 0) {
                    break;
                }
                FLD16(rec, 8) = FLD16(rec, 8) - 1;
                s1 = colB;
                rec[0x11] = 0;
            } else {
                if ((s16)FLD16(rec, 0xA) >= 0) {
                    break;
                }
                s1 = colA;
                rec[0x11] = 1;
            }
            FLD16(rec, 0xA) = GlobalByteTable[0] + 1;
            break;
        case 2:
            FLD16(rec, 8) = FLD16(rec, 8) - 1;
            if ((s16)FLD16(rec, 8) > 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                rec[0x11] = 1;
                FLD16(rec, 8) = D_800D28A1[0];
            } else {
                rec[0x11] = 0;
                s1 = colB;
                FLD16(rec, 8) = GlobalByteTable[0];
            }
            break;
        case 3:
            FLD16(rec, 0xC) = FLD16(rec, 0xC) - 1;
            if ((s16)FLD16(rec, 0xC) >= 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                rec[0x11] = 1;
                FLD16(rec, 0xC) = FLD16(rec, 8);
            } else {
                s1 = colB;
                rec[0x11] = 0;
                FLD16(rec, 0xC) = FLD16(rec, 0xA);
            }
            break;
        case 5: {
            u32 v;

            FLD16(rec, 8) = FLD16(rec, 8) - 1;
            if ((s16)FLD16(rec, 8) > 0) {
                break;
            }
            if (rec[0x11] == 0) {
                s1 = colA;
                v = D_800D28A1[0];
                rec[0x11] = 1;
            } else {
                s1 = colB;
                v = GlobalByteTable[0];
                rec[0x11] = 0;
            }
            FLD16(rec, 8) = (s16)(v - 1) >> 1;
            break;
        }
        case 6: {
            int b, c = (s16)FLD16(rec, 0xC);

            FLD16(rec, 0xA) = FLD16(rec, 0xA) + 1;
            b = (s16)FLD16(rec, 0xA);
            if (!(b < c) && b < c + (s16)FLD16(rec, 0xE)) {
                int d = (s16)FLD16(rec, 0xE);
                int a3 = d / 2;
                int v1, num;

                rec[0x11] = 0;
                if (a3 <= 0) {
                    a3 = 2;
                }
                v1 = (s16)FLD16(rec, 0xA) - (s16)FLD16(rec, 0xC);
                if (v1 <= a3) {
                    num = v1 << 12;
                } else {
                    num = (d - v1) << 12;
                }
                a3 = num / a3;
                LoadAverageCol(colA, colB, ONE - a3, a3, out);
                goto store;
            } else {
                int a1 = (s16)FLD16(rec, 0xA);
                int v1 = (s16)FLD16(rec, 8);

                if (!(a1 < v1)) {
                    FLD16(rec, 0xA) = a1 - v1;
                }
                if (rec[0x11] != 1) {
                    s1 = colA;
                    rec[0x11] = 1;
                }
            }
            break;
        }
        case 7: {
            int a2 = 1;
            u32 a1 = (u16)(FLD16(rec, 0xA) + 1);
            int a0 = (s16)a1;
            int v1 = (s16)FLD16(rec, 0xC);
            u32 s0;

            FLD16(rec, 0xA) = a1;
            if (!(a0 < v1)) {
                a2 = !(a0 < v1 + (s16)FLD16(rec, 0xE));
            }
            s0 = rec[0x11];
            if (s0 != (u32)a2 || s0 == 1) {
                int av = (s16)FLD16(rec, 8);

                if (!(a0 < av)) {
                    FLD16(rec, 0xA) = a1 - av;
                }
            }
            if (s0 != (u32)a2) {
                if (s0 != 0) {
                    rec[0x11] = 0;
                    s1 = colB;
                } else {
                    s1 = colA;
                    rec[0x11] = 1;
                }
            }
            break;
        }
        case 0: {
            int c = (s16)FLD16(rec, 0xC);
            int num, den;

            if (c == 0) {
                break;
            }
            FLD16(rec, 0xE) = FLD16(rec, 0xE) + c;
            if ((s16)FLD16(rec, 0xC) > 0) {
                if (!((s16)FLD16(rec, 0xE) < (s16)FLD16(rec, 8))) {
                    s1 = colB;
                    rec[0x11] = 0;
                    FLD16(rec, 0xC) = 0;
                    FLD16(rec, 0xE) = FLD16(rec, 8);
                }
                num = (s16)FLD16(rec, 0xE) << 12;
                den = (s16)FLD16(rec, 8);
            } else {
                if ((s16)FLD16(rec, 0xE) < 0) {
                    s1 = colA;
                    rec[0x11] = 1;
                    FLD16(rec, 0xC) = 0;
                    FLD16(rec, 0xE) = 0;
                }
                num = (s16)FLD16(rec, 0xE) << 12;
                den = (s16)FLD16(rec, 0xA);
            }
            {
                int a3 = num / den;

                LoadAverageCol(colA, colB, ONE - a3, a3, out);
            }
            goto store;
        }
        default:
            break;
        }
    store:
        if (s1 != NULL) {
            out[0] = s1[0];
            out[1] = s1[1];
            out[2] = s1[2];
        }
    }
}

// 0x800B5DAC
/* Per frame light update of the whole map: steps the light colour records of every loaded map piece (0x6A8 bytes each, table
 * WorldObjects) that is not hidden (halfwords 4 and 6 zero) with StepLightRecords, writing the colours to the piece's colour table at
 * +0xC, then updates the global lights (UpdateLightFlashes). */
void UpdateMapLights(void)
{
    int i;
    u8 *piece = (u8 *)WorldObjects;
    u8 *out = piece + 0xC;

    for (i = 0; i < (int)WorldObjectCount; i++, piece += 0x6A8, out += 0x6A8) {
        if (FLD16(piece, 4) == 0 && FLD16(piece, 6) == 0) {
            StepLightRecords((u8 *)FLD32(piece, 0x664), out, FLD16(piece, 0x224));
        }
    }
    UpdateLightFlashes();
}

// 0x800B5E50
/* Steps the 24 global light records GlobalLightRecords into the colour table LightColourTable, sets LastBlendAmount to 0x4000 and derives the
 * two light state bytes D_800D28FB / D_800D28FA (0 = off, 1, 2) from the record flags D_800D1489 / D_800D14D9 and
 * D_800D149D / D_800D14ED. */
void UpdateGlobalLights(void)
{
    StepLightRecords(GlobalLightRecords, LightColourTable, 0x18);
    LastBlendAmount = 0x4000;
    D_800D28FB = D_800D1489 ? (D_800D14D9 ? 1 : 2) : 0;
    D_800D28FA = D_800D149D ? (D_800D14ED ? 1 : 2) : 0;
}

// 0x800B5EFC
/* Resets the 24 global light records: copies colour A of each into the colour table LightColourTable, sets the state byte to 1 and
 * clears the timer that the mode starts from (0xE for mode 0, 0xA for modes 1, 6, 7, 8 for modes 2, 5, 0xC for mode 3); then
 * runs ClearLightFlashes. */
void ResetGlobalLights(void)
{
    s16 i;

    for (i = 0; i < 0x18; i++) {
        u8 *rec = GlobalLightRecords + i * 20;
        u8 *out = LightColourTable + i * 4;

        out[0] = rec[0];
        out[1] = rec[1];
        out[2] = rec[2];
        rec[0x11] = 1;
        switch (rec[0x10] & 0x7F) {
        case 0:
            FLD16(rec, 0xE) = 0;
            break;
        case 1:
        case 6:
        case 7:
            FLD16(rec, 0xA) = 0;
            break;
        case 2:
        case 5:
            FLD16(rec, 8) = 0;
            break;
        case 3:
            FLD16(rec, 0xC) = 0;
            break;
        default:
            break;
        }
    }
    ClearLightFlashes();
}

// 0x800B6040
/* Blends the 24 global light colours towards the colour col by t / 0x1000 into the table BlendedLightColours (records with bit 0x80
 * of the mode byte are copied unchanged); remembers col and t in LastBlendColour / LastBlendAmount and skips the work when they are the
 * same as last time. Returns the table BlendedLightColours. */
u8 *BlendGlobalLights(u8 *col, u32 t)
{
    u32 same = 0;
    s16 i;

    if (col[0] == LastBlendColour[0] && col[1] == LastBlendColour[1]) {
        same = col[2] == LastBlendColour[2];
    }
    if (same) {
        same = LastBlendAmount == (u16)t;
    }
    if (!same) {
        u32 s2 = (u16)t;

        LastBlendColour[0] = col[0];
        LastBlendColour[1] = col[1];
        LastBlendAmount = t;
        LastBlendColour[2] = col[2];
        for (i = 0; i < 0x18; i++) {
            u8 *rec = GlobalLightRecords + i * 20;
            u8 *a = LightColourTable + i * 4;
            u8 *o = BlendedLightColours + i * 4;

            if (!(rec[0x10] & 0x80)) {
                LoadAverageCol(a, col, ONE - s2, s2, o);
            } else {
                o[0] = a[0];
                o[1] = a[1];
                o[2] = a[2];
            }
        }
    }
    return BlendedLightColours;
}

// 0x800B61EC
/* Finds a free entry (timer byte 3 zero) in the 64 entry light table LightFlashTable, searching on from the last used index
 * LightFlashCursor, and initialises it (colour 0xFF, 0x7F, 0x7F, timer 0x7F); returns its index or -1 when all are busy. */
int AllocLightFlash(void)
{
    u32 start = LightFlashCursor;

    for (;;) {
        LightFlashCursor = LightFlashCursor + 1;
        if (!(LightFlashCursor < 0x41)) {
            LightFlashCursor = 0;
        }
        if (LightFlashTable[LightFlashCursor * 4 + 3] == 0) {
            break;
        }
        if (start == LightFlashCursor) {
            return -1;
        }
    }
    LightFlashTable[LightFlashCursor * 4 + 3] = 0x7F;
    LightFlashTable[LightFlashCursor * 4] = 0xFF;
    LightFlashTable[LightFlashCursor * 4 + 1] = 0x7F;
    LightFlashTable[LightFlashCursor * 4 + 2] = 0x7F;
    return (s16)LightFlashCursor;
}

// 0x800B62D0
/* Per frame update of the 64 light flash entries LightFlashTable: an entry with a timer (byte 3) of 3..0x7F counts it down and
 * fades its colour by one per frame; when the timer reaches 1 it is replaced by the saved value of LightFlashSaved with bit 0x80. */
void UpdateLightFlashes(void)
{
    int i;
    u8 *e = LightFlashTable;

    for (i = 0; i < 0x40; i++, e += 4) {
        u8 t = e[3];

        if ((u32)(t - 3) < 0x7D) {
            e[3] = t - 1;
            if ((u8)(t - 1) == 1) {
                e[3] = LightFlashSaved[i] | 0x80;
            } else {
                if (e[0] != 0) {
                    e[0]--;
                }
                if (e[1] != 0) {
                    e[1]--;
                }
                if (e[2] != 0) {
                    e[2]--;
                }
            }
        }
    }
}

// 0x800B637C
/* Clears the 64 light flash entries: colour 0x80, 0x80, 0x80 and timer 0. */
void ClearLightFlashes(void)
{
    int i;
    u8 *e = LightFlashTable;

    for (i = 0; i < 0x40; i++, e += 4) {
        e[0] = 0x80;
        e[1] = 0x80;
        e[2] = 0x80;
        e[3] = 0;
    }
}

// 0x800B63B4
/* Starts light flashes on the map cell around the position: looks up the cell's piece (GetMapObjectAtPos), walks the list of
 * light spots of the cell block and for every spot (not yet started: bit 0x8000 of its halfword) whose midpoint is closer than
 * the limit starts a flash entry (AllocLightFlash); the entry number goes into the spot's byte (with bit 0x80 kept) and the
 * spot is marked started, the previous byte is saved in LightFlashSaved. Stops when no entry is free. */
void StartCellLightFlashes(s32 *pos, u32 limit)
{
    u8 *c = (u8 *)GetMapObjectAtPos(pos[0], pos[2]);
    int lim = (s16)limit;
    int bx, bz;
    u8 *s1, *s0;
    s32 p[3];
    u32 term;

    if (c == NULL) {
        return;
    }
    bx = ((pos[0] >> 15) << 15) + 0x4000;
    bz = ((pos[2] >> 15) << 15) + 0x4000;
    s1 = (u8 *)FLD32(c, 0x234) +
         ((FLD32(FLD32(c, 0x230) + ((pos[2] >> 3) & 0xF80), (pos[0] >> 8) & 0x7C) >> 4) & 0x1FFF) * 12;
    s0 = s1 + 0xA;
    do {
        if (!(FLD16(s0, -4) & 0x8000)) {
            u8 *vt = (u8 *)FLD32(c, 0x23C);
            u32 a = FLD16(s1, 0);
            u32 b = FLD16(s0, -6);
            int d, slot;

            p[0] = (((s16)FLD16(vt + a * 4, 0) + (s16)FLD16(vt + b * 4, 0)) >> 1) + bx;
            p[1] = ((s16)FLD16(vt + a * 4, 2) + (s16)FLD16(vt + b * 4, 2)) >> 1;
            p[2] = (s16)FLD16(FLD32(c, 0x240), a * 2) + bz;
            d = ApproxDistance3D(pos, p);
            if (d < lim) {
                slot = AllocLightFlash();
                if ((s16)slot == -1) {
                    return;
                }
                LightFlashSaved[(s16)slot] = s0[0];
                s0[0] = slot | (s0[0] & 0x80);
                FLD16(s0, -4) = FLD16(s0, -4) | 0x8000;
            }
        }
        term = s0[0xC];
        s0 += 0x18;
        s1 += 0x18;
    } while (!(term & 0x80));
}

// 0x800B65A0
/* Box test: returns 1 when the position a is inside the box (half sizes box[0] in x, box[2] in z, box[1] in y) around b,
 * with a raised by 0x200 in y. */
u32 IsPointInBox(s32 *a, s32 *b, s16 *box)
{
    int dx = a[0] - b[0];
    int dz, dy;

    if (dx < 0) {
        dx = b[0] - a[0];
    }
    if (box[0] < dx) {
        return 0;
    }
    dz = a[2] - b[2];
    if (dz < 0) {
        dz = b[2] - a[2];
    }
    if (box[2] < dz) {
        return 0;
    }
    dy = (a[1] - 0x200) - b[1];
    if (dy < 0) {
        dy = b[1] - (a[1] - 0x200);
    }
    return !(box[1] < dy);
}

// 0x800B6634
/* Returns the player's scene object when the position is inside the player's hit box (0x200 or 0x400 half size by the
 * player flag word 0x4C, 0x300 in y), else NULL. */
void *GetPlayerIfInHitBox(s32 *pos)
{
    s16 box[3];
    u8 *p;
    int v1;

    if (CurrentScene[0] == NULL) {
        return NULL;
    }
    p = (u8 *)FLD32(CurrentScene[0], 0x38);
    v1 = FLD32(p, 0x4C) != 0 ? 0x400 : 0x200;
    box[0] = v1;
    box[1] = 0x300;
    box[2] = v1;
    if ((u16)IsPointInBox(pos, (s32 *)p, box) != 0) {
        return CurrentScene[0];
    }
    return NULL;
}
