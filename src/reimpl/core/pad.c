/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800433B0-0x800444F8: hypothetical source file core/pad.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/pad.h"

GVAR(u16, MinChannelVolume); GVAR(u16, ReverbOption); GVAR(u16, StickDpadBits1);

GVAR(u32, PadLayoutTable, []);         /* indexed by a signed halfword */

GVAR(u16, MinChannelVolume);           /* minimum volume of a positioned sound */

u32 GetObjectVisibility(void *obj);             /* overlay: non-zero low byte = the object is visible */

typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;

GVAR(QueueObj *, MapUpdateQueue, []);

GVAR(u8, RawPadBuffers, []);                  /* two raw pad buffers of 0x22 bytes */

GVAR(u32, PadRecordCapacities, []);                 /* [0]: its capacity */

GVAR(u16, DefaultButtonMasks, []);                 /* default button masks */

GVAR(u16, StickDpadDirty); GVAR(u16, StickDpadBits1); GVAR(u16, PadPortsInitialised); GVAR(u16, PadRecordActive);



void ResetPadMarkers(PadPort *p);

GVAR(u16, StickDpadBits);

GVAR(u8, SavedSelection);

GVAR(u16, ButtonLayoutTable, []);                 /* rows of 16 indices into DefaultButtonMasks */

// 0x800433B0
u32 GetPadLayoutEntry(int a)
{
    return PadLayoutTable[(s16)a];
}

// 0x800433CC
int IsKnownPadType(int a)
{
    return a == 4 || a == 7;
}

// 0x800433EC
void InitPadPorts(u32 a)
{
    int i, k;

    for (i = 0; i < 2; i++) {
        (PadPorts[i].script = a);
        PadPorts[i].scriptArg = 0;
        PadPorts[i].timeout = 0;
        for (k = 0; k < 30; k++) {
            PadPorts[i].slots[k].value = 0;
            PadPorts[i].slots[k].state = 7;
        }
    }
}

/* Resets the "none" markers of an object. */
// 0x80043484
void ResetPadMarkers(PadPort *p)
{
    p->pressed = 0xFFFF;
    p->released = 0xFFFF;
    (p->prev = 0xFFFF);
    p->recLast = 0xFFFF;
    p->stick[0] = 0x80;
    p->stick[1] = 0x80;
    p->stick[2] = 0x80;
    p->stick[3] = 0x80;
}

// 0x800434B4
void InitPadPort(u16 idx)
{
    ResetPadMarkers(&PadPorts[idx]);
}

// 0x800434F4
void PollPadPorts(void)
{
    int i, k;
    PadPort *p;
    u8 *raw;

    for (i = 0; i < 2; i++) {
        p = &PadPorts[i];
        for (k = 0; k < 16; k++) {
            p->maskA[k] = DefaultButtonMasks[k];
            p->maskB[k] = DefaultButtonMasks[k];
        }
        p->state = 2;
        p->recLast = 0xFFFF;
        p->repeat = 1;
        p->stick[0] = 0x80;
        p->stick[1] = 0x80;
        p->stick[2] = 0x80;
        p->stick[3] = 0x80;
        p->missing = 0;
        p->recIndex = 0;
        p->held = 0;
        p->flags = 0x40;
    }
    InitPAD(RawPadBuffers, 0x22, RawPadBuffers + 0x22, 0x22);
    StartPAD();
    VSync(0);
    P32_SET(PadRecordBuffers[0], 0);
    PadRecordCapacities[0] = 0;
    for (i = 0; i < 2; i++) {
        raw = RawPadBuffers + 0x22 * i;
        p = &PadPorts[i];
        if (raw[0] != 0xFF) {
            (p->type = raw[1] >> 4);
        } else {
            (p->type = 0xFF);
            p->state = 0;
        }
    }
    InitPadPorts(0);
    PadPortsInitialised = 1;
}

// 0x800436DC
void ResetPadRecording(s16 i)
{
    PadPort *p = &PadPorts[i];

    p->recIndex = 0;
    p->recLast = 0xFFFF;
    p->repeat = 1;
    (p->prev = 0xFFFF);
    p->pressed = 0xFFFF;
    p->released = 0xFFFF;
    p->newPressLow = 0xFFFF;
    p->newReleaseLow = 0xFFFF;
    p->buttons = 0xFFFF;
}

/* Decodes a raw pad buffer (digital pad 4, analog 7) into buttons and sticks. */
// 0x80043738
void DecodePadBuffer(PadPort *p, const PadRaw *raw, PadOut *out)
{
    u32 type = raw->id >> 4;

    (p->type = type);
    if (type == 4) {
        out->buttons = raw->buttons;
        out->stick[0] = 0x80;
        out->stick[1] = 0x80;
        out->stick[2] = 0x80;
        out->stick[3] = 0x80;
    } else if (type == 7) {
        out->buttons = raw->buttons;
        out->stick[0] = raw->stick[2];
        out->stick[1] = raw->stick[3];
        out->stick[2] = raw->stick[0];
        out->stick[3] = raw->stick[1];
        if (~out->buttons & 2) {
            out->buttons = out->buttons & ~p->maskA[5];
        }
        if (~out->buttons & 4) {
            out->buttons = out->buttons & ~p->maskA[6];
        }
    } else {
        if (p->state != 3) {
            p->state = 1;
        }
        out->buttons = 0xFFFF;
        out->stick[0] = 0x80;
        out->stick[1] = 0x80;
        out->stick[2] = 0x80;
        out->stick[3] = 0x80;
    }
}

/* Per frame update of one port: pad presence, the stick as d-pad (StickDpadBits1), recording and replay of input. */
// 0x80043848
void UpdatePadPort(s16 idx)
{
    PadPort *p = &PadPorts[idx];
    u32 a2;
    PadRec *rec;

    StickDpadDirty = 1;
    if (RawPadBuffers[34 * idx] == 0xFF) {
        p->missing = p->missing + 1;
        if (p->state == 3) {
            p->missing = 0;
        } else if (p->missing >= 6) {
            (p->type = 0xFF);
            p->state = 0;
            return;
        }
    }
    if (p->pressed != 0xFFFF) {
        p->held = 0;
    }
    if (p->released == 0xFFFF) {
        p->held = p->held + 1;
    }
    a2 = p->buttons;
    if (StickDpadBits1 == 1) {
        if (p->stick[0] >= 0xB1) {
            a2 &= 0xFFDF;
        } else if (p->stick[0] < 0x50) {
            a2 &= 0xFF7F;
        }
        if (p->stick[1] < 0x50) {
            a2 &= 0xFFEF;
        } else if (p->stick[1] >= 0xB1) {
            a2 &= 0xFFBF;
        }
    }
    if (idx == 0) {
        if (p->state == 4) {
            if (p->recIndex < PadRecordCapacities[0]) {
                if (p->recLast == a2) {
                    P32_GET(PadRecordBuffers[0])[p->recIndex].count++;
                } else {
                    p->recIndex = p->recIndex + 1;
                    P32_GET(PadRecordBuffers[0])[p->recIndex].count = 1;
                    P32_GET(PadRecordBuffers[0])[p->recIndex].value = a2;
                    p->recLast = a2;
                }
            }
        }
        if (p->state == 3 && PadRecordActive != 0) {
            if (a2 == 0xFFFF) {
                rec = P32_GET(PadRecordBuffers[0]);
                if (p->repeat == 0) {
                    if (p->recIndex < PadRecordCapacities[0]) {
                        p->recIndex = p->recIndex + 1;
                        p->repeat = rec[p->recIndex].count;
                        a2 = rec[p->recIndex].value;
                    }
                } else {
                    a2 = rec[p->recIndex].value;
                }
                p->repeat = p->repeat - 1;
            } else {
                a2 = 0xFFF7;
            }
        }
    }
    p->pressed = ~p->prev | a2;
    p->released = ~a2 | p->prev;
    (p->prev = a2);
}

/* Reads the raw pad buffer of port `idx` into the port; returns the first byte (0xFF = no pad). */
// 0x80043B30
u8 ReadRawPadBuffer(s16 idx)
{
    PadPort *p = &PadPorts[idx];
    u8 *raw = RawPadBuffers + 34 * idx;
    u8 first = raw[0];
    PadOut out;

    if (first != 0xFF) {
        DecodePadBuffer(p, (const PadRaw *)raw, &out);
        p->stick[0] = out.stick[0];
        p->stick[1] = out.stick[1];
        p->stick[2] = out.stick[2];
        p->stick[3] = out.stick[3];
        p->newPressLow = ~p->buttons | out.buttons;
        p->newReleaseLow = ~out.buttons | p->buttons;
        p->buttons = out.buttons;
    }
    return first;
}

/* Per frame: updates both ports according to their state. */
// 0x80043C18
void UpdatePadPorts(void)
{
    u16 i;
    PadPort *p;

    for (i = 0; i < 2; i++) {
        p = &PadPorts[i];
        if (p->state == 1) {
            if ((u16)IsKnownPadType((u16)p->type) != 0) {
                p->state = 2;
            }
            UpdatePadPort(i);
            ResetPadMarkers(p);
        } else if (p->state == 2) {
            UpdatePadPort(i);
        } else if (p->state == 3 || p->state == 4) {
            UpdatePadPort(i);
            PadPorts[i].stick[0] = 0x80;
            PadPorts[i].stick[1] = 0x80;
            PadPorts[i].stick[2] = 0x80;
            PadPorts[i].stick[3] = 0x80;
        } else if (p->state == 0) {
            if (RawPadBuffers[34 * i] == 0xFF) {
                p->missing = 5;
            } else if (p->missing != 0) {
                p->missing = p->missing - 1;
            } else if (p->state != 3) {
                p->state = 2;
            }
            ResetPadMarkers(p);
        }
    }
}

/* Sets the recording buffer (`size` bytes, 4 per entry, the first entry is spare); returns 0 if unusable. */
// 0x80043DA4
int SetPadRecordBuffer(PadRec *buf, u32 size)
{
    u32 cap;

    if (buf == 0) {
        return 0;
    }
    P32_SET(PadRecordBuffers[0], buf);
    cap = (size >> 2) - 1;
    PadRecordCapacities[0] = cap;
    if (cap == 0) {
        PadRecordCapacities[0] = 0;
        return 0;
    }
    return 1;
}

/* Starts recording the input of port `idx` into `buf`. */
// 0x80043DE0
void StartPadRecording(s16 idx, PadRec *buf, u32 size)
{
    u32 i;

    if ((u16)SetPadRecordBuffer(buf, size) != 0) {
        for (i = 0; i < PadRecordCapacities[0]; i++) {
            P32_GET(PadRecordBuffers[0])[i].value = 0xFFFF;
            P32_GET(PadRecordBuffers[0])[i].count = 0;
        }
        ResetPadRecording(idx);
        PadPorts[idx].state = 4;
    }
}

// 0x80043E9C
void EndPadRecording(s16 idx)
{
    ResetPadRecording(idx);
    PadPorts[idx].state = 2;
}

/* Starts replaying the recording `buf` on port `idx`. */
// 0x80043EF0
void StartPadReplay(s16 idx, PadRec *buf, u32 size)
{
    PadPort *p;

    if ((u16)SetPadRecordBuffer(buf, size) != 0) {
        ResetPadRecording(idx);
        p = &PadPorts[idx];
        p->state = 3;
        p->recIndex = 0;
        p->repeat = P32_GET(PadRecordBuffers[0])[0].count;
    }
}

// 0x80043F78
void EndPadReplay(s16 idx)
{
    ResetPadRecording(idx);
    PadPorts[idx].state = 2;
}

/* Runs the script table of port `p` (p->f10) against the current buttons: up to 30 slots, each a small state machine. */
// 0x80043FCC
void RunPadScripts(PadPort *p)
{
    u16 cur = ((u32)(GameState - 0xC) < 2) ? p->prev : p->buttons;
    PadScript *s = (PadScript *)(uptr)(u32)p->script;
    PadCmd *rec;
    int k = 0;
    int a, res;
    u16 v;

    if (s == 0 || P32_GET(s->cmds) == 0) {
        return;
    }
    while (30 - k > 0) {
        rec = P32_GET(s->cmds) + (s16)p->slots[k].value;
        a = 4;
        res = 4;
        switch ((u8)p->slots[k].state < 9 ? p->slots[k].state : 99) {
        case 0:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                res = 0;
            }
            break;
        case 1:
            res = (((cur ^ rec->value) & rec->mask) == 0) ? 4 : 2;
            break;
        case 2:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                goto dec_count;
            }
            res = 2;
            break;
        case 3:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                goto dec_count;
            }
            goto advance;
        case 4:
            if (((cur ^ rec[1].value) & rec[1].mask) == 0) {
                v = p->slots[k].value;
                a = 0;
                goto set_value;
            }
            if (((cur ^ rec->value) & rec->mask) != 0) {
                goto advance;
            }
            goto dec_count;
        case 5:
            if (((cur ^ rec->value) & rec->mask) != 0) {
                goto advance;
            }
            p->slots[k].count = p->slots[k].count - 1;
            res = (p->slots[k].count != 0) ? 4 : 3;
            break;
        case 6:
            res = 2;
            p->timeout = 0x64;
            p->scriptArg = s->f4;
            break;
        case 7:
            res = 2;
            break;
        case 8:
            if (((cur ^ (u16)~p->maskA[rec->value]) & rec->mask) == 0) {
                goto dec_count;
            }
            goto advance;
        default:
            break;
        }
        goto stage2;

    dec_count:
        p->slots[k].count = p->slots[k].count - 1;
        if (p->slots[k].count != 0) {
            res = a;
            goto stage2;
        }
    advance:
        v = p->slots[k].value;
        a = 1;
    set_value:
        p->slots[k].value = v + 1;
        res = a;

    stage2:
        switch (res) {
        case 0:
            rec = P32_GET(s->cmds) + (s16)p->slots[k].value;
            p->slots[k].state = rec->kind;
            p->slots[k].count = rec->count;
            break;
        case 1:
            rec = P32_GET(s->cmds) + (s16)p->slots[k].value;
            if (rec->kind == 8) {
                if (((cur ^ (u16)~p->maskA[rec->value]) & rec->mask) != 0) {
                    p->slots[k].state = 0;
                    p->slots[k].value = 0;
                    break;
                }
            } else if (((cur ^ rec->value) & rec->mask) != 0) {
                p->slots[k].state = 0;
                p->slots[k].value = 0;
                break;
            }
            p->slots[k].state = rec->kind;
            p->slots[k].count = rec->count;
            break;
        case 2:
            p->slots[k].state = 0;
            p->slots[k].value = 0;
            break;
        case 3:
            p->slots[k].state = 1;
            break;
        default:
            break;
        }
        k++;
        s++;
        if (P32_GET(s->cmds) == 0) {
            return;
        }
    }
}

/* Reads the ports (stick as d-pad bits in StickDpadBits for port 0) and runs the scripts. */
// 0x800442FC
void ReadPadsAndRunScripts(void)
{
    int i;
    u8 sx, sy;
    u16 bits;

    if (PadPortsInitialised == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (i == 0 && StickDpadDirty != 0) {
            sx = PadPorts[0].stick[0];
            sy = PadPorts[0].stick[1];
            bits = (sx < 0x50) << 2;
            if (!(sx < 0xB1)) {
                bits |= 8;
            }
            if (sy < 0x50) {
                bits |= 1;
            }
            if (!(sy < 0xB1)) {
                bits |= 2;
            }
            StickDpadBits = bits;
            StickDpadDirty = 0;
        }
        if (ReadRawPadBuffer(i) != 0xFF && i == 0) {
            if (PadPorts[0].timeout != 0) {
                PadPorts[0].timeout = PadPorts[0].timeout - 1;
                if (PadPorts[0].timeout == 0) {
                    PadPorts[0].scriptArg = 0;
                }
            }
            if (PadPorts[0].flags & 0x40) {
                RunPadScripts(&PadPorts[0]);
            }
        }
    }
}

// 0x80044460
void DisableStickAsDpad(void)
{
    StickDpadBits1 = 0;
}

// 0x80044470
void EnableStickAsDpad(void)
{
    StickDpadBits1 = 1;
}

/* Selects button layout `a` for port 0 (rows of ButtonLayoutTable). */
// 0x80044484
void SelectPadLayout(u16 a)
{
    int k;

    SavedSelection = a;
    for (k = 0; k < 16; k++) {
        PadPorts[0].maskA[k] = DefaultButtonMasks[ButtonLayoutTable[a * 16 + k]];
    }
}
