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
u32 FireTriggerPair(u32 unused, u32 mask, u32 lvl, const TileRec *a3, const TileRec *a4, MapObj *piece)
{
    MapTrigger *s0;
    MapTrigger *t0;
    u32 i3;
    u32 i4;
    u16 s1 = 0;
    u16 s2 = 0;
    u32 grp;

    if (piece == NULL) {
        return 0;
    }
    if (a4 == NULL) {
        a4 = (const TileRec *)DefaultTriggerEntry;
    }
    if (a3 == NULL) {
        a3 = (const TileRec *)DefaultTriggerEntry;
    }
    i3 = a3->trigger;
    s0 = P32_GET(piece->triggers) + i3;
    if ((mask & 0x800) && !(s0->flags & 0x800)) {
        i3 = 0;
    }
    i4 = a4->trigger;
    t0 = P32_GET(piece->triggers) + i4;
    if ((mask & 0x800) && !(t0->flags & 0x800)) {
        i4 = 0;
    }
    if (i4 == i3) {
        return 0;
    }
    grp = mask & 0x7000;
    if (i3 != 0 && s0->repeat != 0) {
        u32 fl = s0->flags;
        u32 a0 = (fl & mask) & 0x2AA;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x80)) {
                s2 = 1;
            } else if ((u8)lvl < s0->level) {
                s2 = 1;
            }
        }
    }
    if (i4 != 0 && t0->repeat != 0) {
        u32 fl = t0->flags;
        u32 a0 = (fl & mask) & 0x555;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            a0 = 0;
        }
        if (a0 != 0) {
            if (!(a0 & 0x40)) {
                s1 = 1;
            } else if (t0->level < (u8)lvl) {
                s1 = 1;
            }
        }
    }
    if (s1 != 0) {
        if (t0->repeat != 0xFF) {
            t0->repeat--;
        }
        StartPieceScript(piece, P32_GET(ScriptSlotList), t0->script, 0, 0);
    }
    if (s2 != 0) {
        if (s0->repeat != 0xFF) {
            s0->repeat--;
        }
        StartPieceScript(piece, P32_GET(ScriptSlotList), s0->script, 0, 0);
    }
    return s1 != 0 || s2 != 0;
}

// 0x800B52C0
/* Single record version of FireTriggerPair: tests the trigger entry of a3 (index in byte 7, entry byte 5 must be non-zero)
 * against the mask (bits 0x40 etc., the 0x7000 group must agree), counts the repeat byte down and starts the entry's script
 * (byte 5). Returns 1 when it fired. */
u32 FireTrigger(u32 unused, u32 mask, u32 lvl, const TileRec *a3, MapObj *piece)
{
    MapTrigger *ent;
    u16 s0 = 0;
    u32 grp;

    if (piece == NULL || a3 == NULL) {
        return 0;
    }
    grp = mask & 0x7000;
    if (a3->trigger == 0) {
        return 0;
    }
    ent = P32_GET(piece->triggers) + a3->trigger;
    if (ent->script2 == 0) {
        return 0;
    }
    if (ent->repeat != 0) {
        u32 fl = ent->flags;
        u32 v1 = fl & mask;

        if (grp != 0 && !(grp & (fl & 0x7000))) {
            v1 = 0;
        }
        if (v1 != 0) {
            if (!(v1 & 0x40)) {
                s0 = 1;
            } else if (ent->level < (u8)lvl) {
                s0 = 1;
            }
        }
    }
    if (s0 != 0) {
        if (ent->repeat != 0xFF) {
            ent->repeat--;
        }
        StartPieceScript(piece, P32_GET(ScriptSlotList), ent->script2, 0, 0);
    }
    return s0;
}

// 0x800B53CC
/* Script command: sets the repeat counter (byte 4) of the trigger entry command[1] of the map piece of the slot's object to
 * command[2]; returns 3. */
int ScriptSetTriggerRepeat(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *p = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);

    if (p != NULL) {
        P32_GET(p->triggers)[cmd->a].repeat = cmd->b;
    }
    return 3;
}

// 0x800B540C
/* Map light colour animation, switching on: for the light record idx of the map piece (20 byte records at piece + 0x664;
 * colours A at +0 and B at +4, mode in byte 0x10 & 0x7F, state byte 0x11) runs the mode's transition when a change is pending
 * (state non-zero), then copies the colour that belongs to the state (A when it is 1, else B) to the piece's light colour
 * table at piece + 0xC + idx * 4. */
void SwitchOnMapLight(u32 idx, MapObj *piece)
{
    MapLight *rec = P32_GET(piece->lights) + (u16)idx;
    u8 *dst;

    if (rec->state == 0) {
        return;
    }
    switch (rec->mode & 0x7F) {
    case 0:
        if ((s16)rec->timer == 0) {
            rec->state = 0;
            rec->phase = 0;
        } else {
            rec->phase = 1;
            rec->period = 0;
            rec->state = 1;
        }
        break;
    case 1:
        rec->repeats = 1;
        rec->state = 0;
        rec->timer = rec->period;
        break;
    case 2:
    case 5:
        rec->state = 0;
        rec->timer = GlobalByteTable[0];
        break;
    case 3:
        rec->state = 0;
        rec->phase = rec->repeats;
        break;
    case 6:
        rec->repeats = 0;
        rec->state = 1;
        break;
    case 7:
        rec->repeats = 0;
        if ((s16)rec->phase == 0) {
            rec->state = 0;
        } else {
            rec->state = 1;
        }
        break;
    default:
        break;
    }
    {
        const u8 *col = rec->state != 1 ? rec->colB : rec->colA;

        dst = piece->lightCol[(u16)idx];
        dst[0] = col[0];
        dst[1] = col[1];
        dst[2] = col[2];
    }
}

// 0x800B5540
/* Map light colour animation, switching off: for a record whose state is not 1 mode 0 either sets state 1 (halfword 0xA
 * zero) or starts the fade (0xC = -1, saves 0xA in 0xE), the modes 1..7 set state 1; then copies the colour of the state to
 * the piece's colour table like SwitchOnMapLight. */
void SwitchOffMapLight(u32 idx, MapObj *piece)
{
    MapLight *rec = P32_GET(piece->lights) + (u16)idx;
    u8 *dst;
    u32 mode;

    if (rec->state == 1) {
        return;
    }
    mode = rec->mode & 0x7F;
    if (mode == 0) {
        if ((s16)rec->repeats == 0) {
            rec->state = 1;
            rec->phase = 0;
        } else {
            u16 v = rec->repeats;

            rec->phase = (u16)-1;
            rec->state = 0;
            rec->period = v;
        }
    } else if (mode < 8) {
        rec->state = 1;
    }
    {
        const u8 *col = rec->state != 1 ? rec->colB : rec->colA;

        dst = piece->lightCol[(u16)idx];
        dst[0] = col[0];
        dst[1] = col[1];
        dst[2] = col[2];
    }
}

// 0x800B560C
/* Per frame update of the map piece's light records: fades the colours of the records with the state bits 0x80 (colour B)
 * and 0x40 (colour A) towards the piece's ambient colour (word 0x20C, halfway), advances the record's power
 * (ResolveAnimPower) and applies the switch on / off transition for power >= 0x80 or below. */
void UpdatePieceLights(MapObj *piece)
{
    MapLight *rec = P32_GET(piece->lights);
    int i;

    for (i = 0; i < (int)piece->lightCount; i++, rec++) {
        if (rec->state & 0x80) {
            LoadAverageCol(rec->colB, (u8 *)(uptr)(u32)piece->colourEntry, 0x800, 0x800, rec->colB);
        }
        if (rec->state & 0x40) {
            LoadAverageCol(rec->colA, (u8 *)(uptr)(u32)piece->colourEntry, 0x800, 0x800, rec->colA);
        }
        rec->power = ResolveAnimPower(rec->power);
        if (rec->power >= 0x80) {
            SwitchOnMapLight((u16)i, piece);
        } else {
            SwitchOffMapLight((u16)i, piece);
        }
    }
}

// 0x800B56FC
/* Script command: adds command[2] to the power of light record command[1] of the map piece; when it crosses 0x80 upwards
 * the switch on transition runs (SwitchOnMapLight). Returns 3. */
int ScriptMapLightPowerAdd(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *piece = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);
    MapLight *rec = P32_GET(piece->lights) + cmd->a;
    u16 old = rec->power;

    rec->power = old + cmd->b;
    if (rec->power >= 0x80 && old < 0x80) {
        SwitchOnMapLight(cmd->a, piece);
    }
    return 3;
}

// 0x800B5774
/* Script command: subtracts command[2] from the power of light record command[1]; when it falls below 0x80 the switch off
 * transition runs (SwitchOffMapLight). Returns 3. */
int ScriptMapLightPowerSub(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *piece = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);
    MapLight *rec = P32_GET(piece->lights) + cmd->a;
    u16 old = rec->power;

    rec->power = old - cmd->b;
    if (rec->power < 0x80 && old >= 0x80) {
        SwitchOffMapLight(cmd->a, piece);
    }
    return 3;
}

// 0x800B57EC
/* Script command: sets the power of light record command[1] to ResolveAnimPower(command[2]) and runs the switch on / off
 * transition when it crosses 0x80. Returns 3. */
int ScriptMapLightPowerSet(const ScriptCmd *cmd, Fsm *f)
{
    MapObj *piece = (MapObj *)P32_GET(((EvScript *)P32_GET(f->obj))->piece);
    MapLight *rec = P32_GET(piece->lights) + cmd->a;
    u16 old = rec->power;

    rec->power = ResolveAnimPower(cmd->b);
    if (rec->power >= 0x80) {
        if (old < 0x80) {
            SwitchOnMapLight(cmd->a, piece);
        }
    } else if (old >= 0x80) {
        SwitchOffMapLight(cmd->a, piece);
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
void StepLightRecords(MapLight *rec, u8 *out, int n)
{
    int i;

    for (i = 0; i < n; i++, rec++, out += 4) {
        u8 *s1 = NULL;
        u8 *colA = rec->colA;
        u8 *colB = rec->colB;
        u8 mode = rec->mode & 0x7F;
        u32 active;

        if (mode == 0) {
            active = (s16)rec->phase != 0;
        } else {
            active = !(rec->power < 0x80);
        }
        if (active == 0) {
            goto store;
        }
        switch (mode) {
        case 1:
            if (rec->timer <= 0) {
                break;
            }
            rec->repeats = rec->repeats - 1;
            if (rec->state == 1) {
                if ((s16)rec->repeats >= 0) {
                    break;
                }
                rec->timer = rec->timer - 1;
                s1 = colB;
                rec->state = 0;
            } else {
                if ((s16)rec->repeats >= 0) {
                    break;
                }
                s1 = colA;
                rec->state = 1;
            }
            rec->repeats = GlobalByteTable[0] + 1;
            break;
        case 2:
            rec->timer = rec->timer - 1;
            if (rec->timer > 0) {
                break;
            }
            if (rec->state == 0) {
                s1 = colA;
                rec->state = 1;
                rec->timer = GlobalByteTable[VAR_RANDOM1];
            } else {
                rec->state = 0;
                s1 = colB;
                rec->timer = GlobalByteTable[0];
            }
            break;
        case 3:
            rec->phase = rec->phase - 1;
            if ((s16)rec->phase >= 0) {
                break;
            }
            if (rec->state == 0) {
                s1 = colA;
                rec->state = 1;
                rec->phase = rec->timer;
            } else {
                s1 = colB;
                rec->state = 0;
                rec->phase = rec->repeats;
            }
            break;
        case 5: {
            u32 v;

            rec->timer = rec->timer - 1;
            if (rec->timer > 0) {
                break;
            }
            if (rec->state == 0) {
                s1 = colA;
                v = GlobalByteTable[VAR_RANDOM1];
                rec->state = 1;
            } else {
                s1 = colB;
                v = GlobalByteTable[0];
                rec->state = 0;
            }
            rec->timer = (s16)(v - 1) >> 1;
            break;
        }
        case 6: {
            int b;
            int c = (s16)rec->phase;

            rec->repeats = rec->repeats + 1;
            b = (s16)rec->repeats;
            if (!(b < c) && b < c + (s16)rec->period) {
                int d = (s16)rec->period;
                int a3 = d / 2;
                int v1;
                int num;

                rec->state = 0;
                if (a3 <= 0) {
                    a3 = 2;
                }
                v1 = (s16)rec->repeats - (s16)rec->phase;
                if (v1 <= a3) {
                    num = v1 << 12;
                } else {
                    num = (d - v1) << 12;
                }
                a3 = num / a3;
                LoadAverageCol(colA, colB, ONE - a3, a3, out);
                goto store;
            } else {
                int a1 = (s16)rec->repeats;
                int v1 = rec->timer;

                if (!(a1 < v1)) {
                    rec->repeats = a1 - v1;
                }
                if (rec->state != 1) {
                    s1 = colA;
                    rec->state = 1;
                }
            }
            break;
        }
        case 7: {
            int a2 = 1;
            u32 a1 = (u16)(rec->repeats + 1);
            int a0 = (s16)a1;
            int v1 = (s16)rec->phase;
            u32 s0;

            rec->repeats = a1;
            if (!(a0 < v1)) {
                a2 = !(a0 < v1 + (s16)rec->period);
            }
            s0 = rec->state;
            if (s0 != (u32)a2 || s0 == 1) {
                int av = rec->timer;

                if (!(a0 < av)) {
                    rec->repeats = a1 - av;
                }
            }
            if (s0 != (u32)a2) {
                if (s0 != 0) {
                    rec->state = 0;
                    s1 = colB;
                } else {
                    s1 = colA;
                    rec->state = 1;
                }
            }
            break;
        }
        case 0: {
            int c = (s16)rec->phase;
            int num;
            int den;

            if (c == 0) {
                break;
            }
            rec->period = rec->period + c;
            if ((s16)rec->phase > 0) {
                if (!((s16)rec->period < rec->timer)) {
                    s1 = colB;
                    rec->state = 0;
                    rec->phase = 0;
                    rec->period = rec->timer;
                }
                num = (s16)rec->period << 12;
                den = rec->timer;
            } else {
                if ((s16)rec->period < 0) {
                    s1 = colA;
                    rec->state = 1;
                    rec->phase = 0;
                    rec->period = 0;
                }
                num = (s16)rec->period << 12;
                den = (s16)rec->repeats;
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
    MapObj *piece = (MapObj *)WorldObjects;

    for (i = 0; i < (int)WorldObjectCount; i++, piece++) {
        if (piece->free == 0 && piece->loading == 0) {
            StepLightRecords(P32_GET(piece->lights), piece->lightCol[0], piece->lightCount);
        }
    }
    UpdateLightFlashes();
}

// 0x800B5E50
/* Steps the 24 global light records GlobalLightRecords into the colour table LightColourTable, sets LastBlendAmount to 0x4000 and derives the
 * two light state bytes Var(0x5B) / Var(0x5A) (0 = off, 1, 2) from the record flags LightSlotAEnabled / LightSlotAAlt and
 * LightSlotBEnabled / LightSlotBAlt. */
void UpdateGlobalLights(void)
{
    StepLightRecords(GlobalLightRecords, LightColourTable, 0x18);
    LastBlendAmount = 0x4000;
    GlobalByteTable[0x5B] = LightSlotAEnabled ? (LightSlotAAlt ? 1 : 2) : 0;
    GlobalByteTable[0x5A] = LightSlotBEnabled ? (LightSlotBAlt ? 1 : 2) : 0;
}

// 0x800B5EFC
/* Resets the 24 global light records: copies colour A of each into the colour table LightColourTable, sets the state byte to 1 and
 * clears the timer that the mode starts from (0xE for mode 0, 0xA for modes 1, 6, 7, 8 for modes 2, 5, 0xC for mode 3); then
 * runs ClearLightFlashes. */
void ResetGlobalLights(void)
{
    s16 i;

    for (i = 0; i < 0x18; i++) {
        MapLight *rec = (MapLight *)GlobalLightRecords + i;
        u8 *out = LightColourTable + i * 4;

        out[0] = rec->colA[0];
        out[1] = rec->colA[1];
        out[2] = rec->colA[2];
        rec->state = 1;
        switch (rec->mode & 0x7F) {
        case 0:
            rec->period = 0;
            break;
        case 1:
        case 6:
        case 7:
            rec->repeats = 0;
            break;
        case 2:
        case 5:
            rec->timer = 0;
            break;
        case 3:
            rec->phase = 0;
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
            MapLight *rec = (MapLight *)GlobalLightRecords + i;
            u8 *a = LightColourTable + i * 4;
            u8 *o = BlendedLightColours + i * 4;

            if (!(rec->mode & 0x80)) {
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
    MapObj *c = (MapObj *)GetMapObjectAtPos(pos[0], pos[2]);
    int lim = (s16)limit;
    int bx;
    int bz;
    CellModelRec *s1;
    s32 p[3];
    u32 term;

    if (c == NULL) {
        return;
    }
    bx = ((pos[0] >> 15) << 15) + 0x4000;
    bz = ((pos[2] >> 15) << 15) + 0x4000;
    s1 = MAP_CELL_MODELS(c, pos[0], pos[2]);
    do {
        if (!(s1->flags & 0x8000)) {
            s16 *vt = P32_GET(c->vertices);
            u32 a = s1->v0;
            u32 b = s1->v1;
            int d;
            int slot;

            p[0] = ((vt[a * 2] + vt[b * 2]) >> 1) + bx;
            p[1] = (vt[a * 2 + 1] + vt[b * 2 + 1]) >> 1;
            p[2] = P32_GET(c->heights)[a] + bz;
            d = ApproxDistance3D(pos, p);
            if (d < lim) {
                slot = AllocLightFlash();
                if ((s16)slot == -1) {
                    return;
                }
                LightFlashSaved[(s16)slot] = s1->light;
                s1->light = slot | (s1->light & 0x80);
                s1->flags = s1->flags | 0x8000;
            }
        }
        term = s1->last;
        s1++;
    } while (!(term & 0x80));
}

// 0x800B65A0
/* Box test: returns 1 when the position a is inside the box (half sizes box[0] in x, box[2] in z, box[1] in y) around b,
 * with a raised by 0x200 in y. */
u32 IsPointInBox(s32 *a, s32 *b, s16 *box)
{
    int dx = a[0] - b[0];
    int dz;
    int dy;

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
    Actor *p;
    int v1;

    if (P32_GET(CurrentScene[0]) == NULL) {
        return NULL;
    }
    p = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    v1 = p->attacker != 0 ? 0x400 : 0x200;
    box[0] = v1;
    box[1] = 0x300;
    box[2] = v1;
    if ((u16)IsPointInBox(pos, (s32 *)p, box) != 0) {
        return P32_GET(CurrentScene[0]);
    }
    return NULL;
}
