/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800A0BE0-0x800A2714: hypothetical source file overlay2/script.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/script.h"
#include "core/main.h"
#include "core/slots.h"
#include "core/unpack.h"

#define EV_FLAG(n) ((MarkedBitSet[(n) >> 5] & (1 << ((n) & 0x1F))) != 0)

#define STK(f, i) (*(u32 *)&(f)->stack[i])

/* Puts the slot into the wait state 0x1B for `frames` frames (the old state is pushed below the counter). */
#define EV_WAIT(f, frames) do { PUSHW(f, (f)->state); (f)->state = 0x1B; PUSHW(f, frames); } while (0)

/* Jump to `line` of the running script: 3 (no jump) when the line is past the end of the script, else 0. */
#define EV_GOTO_LINE(s, ln)                                              \
    do {                                                                 \
        if (PIECE_SCRIPT(P32_GET((s)->piece), (s)->num)[0] < (u16)(ln)) {         \
            return 3;                                                    \
        }                                                                \
        (s)->line = (ln);                                                \
        P32_SET((s)->pc, (u8 *)P32_GET((s)->base) + (u16)(ln) * 4 + 4);                   \
        return 0;                                                        \
    } while (0)

/* Stops the loop slot of an animation that lost its power: drops a pending wait and parks the slot in state 0x19. */
#define ANIM_PARK(r)                                                     \
    do {                                                                 \
        Fsm *sl_ = P32_GET((r)->slot);                                            \
        if (sl_->state == 0x1B) {                                        \
            sl_->sp--;                                                   \
            sl_ = P32_GET((r)->slot);                                             \
            sl_->sp--;                                                   \
            sl_->state = STK(sl_, sl_->sp);                              \
        }                                                                \
        P32_GET((r)->slot)->state = 0x19;                                         \
    } while (0)

// 0x800A0BE0
/* Compares two bytes with the script operator op: 0 =, 1 <>, 2 >, 3 <; returns 1 when the relation holds (0 for other
 * operators). */
u16 CompareScriptValues(u32 a, u32 op, u32 b)
{
    switch ((u8)op) {
    case 0:
        return (u8)a == (u8)b;
    case 1:
        return (u8)a != (u8)b;
    case 2:
        return (u8)b < (u8)a;
    case 3:
        return (u8)a < (u8)b;
    }
    return 0;
}

// 0x800A0C5C
/* Script command handler of the illegal opcodes: does nothing, goes on with the next command (3). */
int ScriptIllegalOpcode(const ScriptCmd *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C64
/* Script command "Debug Marker (a)": does nothing, returns 3. */
int ScriptDebugMarker(const ScriptCmd *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C6C
/* Script command "Press a key...": calls WaitForButtons (probably waits for a key), returns 3. */
int ScriptPressKey(const ScriptCmd *cmd, Fsm *f)
{
    WaitForButtons();
    return 3;
}

// 0x800A0C8C
/* Script command "Wait until Var(a) [b] c": 3 (go on) when the relation holds, else 1 (run again next frame). */
int ScriptWaitVarCompare(const ScriptCmd *cmd, Fsm *f)
{
    return CompareScriptValues(GlobalByteTable[cmd->a], cmd->b, cmd->c) ? 3 : 1;
}

// 0x800A0CD8
/* Script command "Terminate if Var(a) [b] c": 2 (terminate) when the relation holds, else 3. */
int ScriptTerminateIfVar(const ScriptCmd *cmd, Fsm *f)
{
    return CompareScriptValues(GlobalByteTable[cmd->a], cmd->b, cmd->c) ? 2 : 3;
}

// 0x800A0D24
/* Script command "Terminate if Var(a) [b] Var(c)": 2 when the relation holds, else 3. */
int ScriptTerminateIfVarVar(const ScriptCmd *cmd, Fsm *f)
{
    return CompareScriptValues(GlobalByteTable[cmd->a], cmd->b, GlobalByteTable[cmd->c]) ? 2 : 3;
}

// 0x800A0D8C
/* Script command "Wait until Flag(a) = b": 3 when flag a has the state b (b = 1: set, else clear), else 1. */
int ScriptWaitFlag(const ScriptCmd *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd->a);

    if (cmd->b == 1) {
        return set ? 3 : 1;
    }
    return set ? 1 : 3;
}

// 0x800A0DF4
/* Script command "Terminate if Flag(a) = b": 2 when flag a has the state b, else 3. */
int ScriptTerminateIfFlag(const ScriptCmd *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd->a);

    if (cmd->b == 1) {
        return set ? 2 : 3;
    }
    return set ? 3 : 2;
}

// 0x800A0E5C
/* Script command "Loop (a) {": pushes the line after the command and the loop count a on the slot stack; returns 3. */
int ScriptLoopBegin(const ScriptCmd *cmd, Fsm *f)
{
    PUSHW(f, EVS(f)->line + 1);
    PUSHW(f, cmd->a);
    return 3;
}

// 0x800A0EAC
/* Script command "} EndLoop": pops count and line; a count of 0xFF loops forever, otherwise it is decremented. While it
 * is not 0 the script jumps back to the line (returns 0) and both are pushed again; at 0 the loop ends (3). */
int ScriptLoopEnd(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    u32 cnt;
    u32 line;
    u32 n;

    f->sp--;
    cnt = STK(f, f->sp);
    f->sp--;
    line = STK(f, f->sp);
    n = cnt;
    if ((u8)cnt != 0xFF) {
        n = cnt - 1;
    }
    n &= 0xFF;
    if (n == 0) {
        return 3;
    }
    s->line = line;
    P32_SET(s->pc, (u8 *)P32_GET(s->base) + (s16)line * 4 + 4);
    PUSHW(f, (s16)line);
    PUSHW(f, n);
    return 0;
}

// 0x800A0F6C
/* Script command "Wait (a * 1/10 sec)": waits 2 * a frames; returns 4 (next command in the next frame). */
int ScriptWaitTenths(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;

    EV_WAIT(f, n * 2);
    return 4;
}

// 0x800A0FB8
/* Script command "Wait (a seconds)": waits 20 * a frames; returns 4. */
int ScriptWaitSeconds(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;

    EV_WAIT(f, n * 20);
    return 4;
}

// 0x800A100C
/* Script command "Wait (a frames)"; returns 4. */
int ScriptWaitFrames(const ScriptCmd *cmd, Fsm *f)
{
    EV_WAIT(f, cmd->a);
    return 4;
}

// 0x800A1058
/* Script command "Var(a) += b"; returns 3. */
int ScriptVarAdd(const ScriptCmd *cmd, Fsm *f)
{
    GlobalByteTable[cmd->a] += cmd->b;
    return 3;
}

// 0x800A1084
/* Script command "Var(c) = Var(a) + Var(b)"; returns 3. */
int ScriptVarAddVars(const ScriptCmd *cmd, Fsm *f)
{
    GlobalByteTable[cmd->c] = GlobalByteTable[cmd->a] + GlobalByteTable[cmd->b];
    return 3;
}

// 0x800A10BC
/* Script command "Var(a) = Random(0 -> b)"; returns 3. */
int ScriptVarRandom(const ScriptCmd *cmd, Fsm *f)
{
    u16 r = GetRandomNumber();

    GlobalByteTable[cmd->a] = r % (u32)(cmd->b + 1);
    return 3;
}

// 0x800A1118
/* Script command "Var(a) -= b"; returns 3. */
int ScriptVarSub(const ScriptCmd *cmd, Fsm *f)
{
    GlobalByteTable[cmd->a] -= cmd->b;
    return 3;
}

// 0x800A1144
/* Script command "Var(a) = b"; returns 3. */
int ScriptVarSet(const ScriptCmd *cmd, Fsm *f)
{
    GlobalByteTable[cmd->a] = cmd->b;
    return 3;
}

// 0x800A1160
/* Script command "Var(a) -> Var(b)" (copies Var(a) into Var(b)); returns 3. */
int ScriptVarCopy(const ScriptCmd *cmd, Fsm *f)
{
    GlobalByteTable[cmd->b] = GlobalByteTable[cmd->a];
    return 3;
}

// 0x800A1188
/* Script command "Set Flag(a)"; returns 3. */
int ScriptSetFlag(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;

    MarkedBitSet[n >> 5] |= 1 << (n & 0x1F);
    return 3;
}

// 0x800A11C0
/* Script command "Clear Flag(a)"; returns 3. */
int ScriptClearFlag(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;

    MarkedBitSet[n >> 5] &= ~(1 << (n & 0x1F));
    return 3;
}

// 0x800A11FC
/* Script command "Toggle Flag(a)"; returns 3. */
int ScriptToggleFlag(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;
    u32 bit = 1 << (n & 0x1F);

    if (MarkedBitSet[n >> 5] & bit) {
        MarkedBitSet[n >> 5] &= ~bit;
    } else {
        MarkedBitSet[n >> 5] |= bit;
    }
    return 3;
}

// 0x800A1278
/* Script command "Start event (a)": starts script a of the piece in a new slot of the list ScriptSlotList; returns 3. */
int ScriptStartEvent(const ScriptCmd *cmd, Fsm *f)
{
    StartPieceScript(P32_GET(EVS(f)->piece), P32_GET(ScriptSlotList), cmd->a, 0, 0);
    return 3;
}

// 0x800A12B0
/* Script command "Never run event (a)": sets the command count of script a of the piece to 0; returns 3. */
int ScriptDisableEvent(const ScriptCmd *cmd, Fsm *f)
{
    PIECE_SCRIPT(P32_GET(EVS(f)->piece), cmd->a)[0] = 0;
    return 3;
}

// 0x800A12D8
/* Script command "Stop event (a)": removes every slot of the list ScriptSlotList that runs event script a (flags 0x0Caa) of
 * the same map cell. Returns 2 when a is 0xFF or the calling slot itself is one of them, else 3. */
int ScriptStopEvent(const ScriptCmd *cmd, Fsm *f)
{
    SlotQueue *q;
    EvScript *s;
    FileSlot *it;
    int r;

    if (cmd->a == 0xFF) {
        return 2;
    }
    q = P32_GET(ScriptSlotList);
    s = EVS(f);
    r = 3;
    it = P32_GET(q->head);
    P32_SET(q->cur, it);
    while (it != NULL) {
        u16 fl = it->flags;

        if ((fl & 0xFF00) == 0xC00 && (fl & 0xFF) == cmd->a && ((EvScript *)P32_GET(it->request))->cell == s->cell) {
            if (it == (FileSlot *)f) {
                r = 2;
            } else {
                UnlinkSlot((u32)(uptr)P32_GET(ScriptSlotList), it);
            }
        }
        q = P32_GET(ScriptSlotList);
        if (P32_GET(q->cur) != NULL) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        it = P32_GET(((SlotQueue *)P32_GET(ScriptSlotList))->cur);
    }
    return r;
}

// 0x800A13F0
/* Makes the slot run script n of its piece from command `line`. Returns 2 when the line is past the end, else 0. */
int JumpToScriptLine(const ScriptCmd *cmd, Fsm *f, int n, int line)
{
    EvScript *s = EVS(f);
    u16 *scr = PIECE_SCRIPT(P32_GET(s->piece), (u16)n);

    if ((u16)line >= scr[0]) {
        return 2;
    }
    P32_SET(s->base, scr);
    P32_SET(s->pc, (u8 *)scr + (u16)line * 4 + 4);
    s->line = line;
    s->num = n;
    return 0;
}

// 0x800A144C
/* Script command "Goto event (a)": continues with script a from its first command. */
int ScriptGotoEvent(const ScriptCmd *cmd, Fsm *f)
{
    return JumpToScriptLine(cmd, f, cmd->a, 0);
}

// 0x800A1470
/* Script command "if Var(a) = b, goto line c". */
int ScriptIfVarEqualGoto(const ScriptCmd *cmd, Fsm *f)
{
    u32 line = cmd->c;
    EvScript *s = EVS(f);

    if (GlobalByteTable[cmd->a] == cmd->b) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A14E8
/* Script command "if Var(a) <> b, goto line c". */
int ScriptIfVarNotEqualGoto(const ScriptCmd *cmd, Fsm *f)
{
    u32 line = cmd->c;
    EvScript *s = EVS(f);

    if (GlobalByteTable[cmd->a] != cmd->b) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A1568
/* Script command "if Flag(a) = SET, goto line b". */
int ScriptIfFlagSetGoto(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;
    EvScript *s = EVS(f);
    u32 line = cmd->b;

    if (EV_FLAG(n)) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A15FC
/* Script command "if Flag(a) = CLEAR, goto line b". */
int ScriptIfFlagClearGoto(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;
    EvScript *s = EVS(f);
    u32 line = cmd->b;

    if (!EV_FLAG(n)) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A1688
/* Script command "Goto if Flag(a) = b, event c": continues with script c when flag a has the state b, else returns 3. */
int ScriptGotoEventIfFlag(const ScriptCmd *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd->a);
    u16 hit;

    if (cmd->b == 1) {
        hit = set;
    } else {
        hit = !set;
    }
    if (!hit) {
        return 3;
    }
    return JumpToScriptLine(cmd, f, cmd->c, 0);
}

// 0x800A1718
/* Script command "Start Anim a": starts the loop script of animation a when it is powered (>= 0x80); returns 3. */
int ScriptStartAnim(const ScriptCmd *cmd, Fsm *f)
{
    u32 n = cmd->a;
    u8 *piece = P32_GET(EVS(f)->piece);

    if (PIECE_ANIMS(piece)[n].power >= 0x80) {
        StartAnimLoopScript(piece, P32_GET(ScriptSlotList), n);
    }
    return 3;
}

// 0x800A1774
/* Script command "Force Anim a": powers animation a (0x80) and starts its loop script; returns 3. */
int ScriptForceAnim(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *s = EVS(f);

    PIECE_ANIMS(P32_GET(s->piece))[cmd->a].power = 0x80;
    StartAnimLoopScript(P32_GET(s->piece), P32_GET(ScriptSlotList), cmd->a);
    return 3;
}

// 0x800A17D0
/* Script command "Frame L:a, H:b, wait(c)": sets the uv reference of the slot's animation to a | b << 8 and waits c
 * frames; returns 4. */
int ScriptSetFrame(const ScriptCmd *cmd, Fsm *f)
{
    P32_GET(EVS(f)->anim)->uv = cmd->a + (cmd->b << 8);
    EV_WAIT(f, cmd->c);
    return 4;
}

// 0x800A1838
/* Script command "Anim(a).Power += b": when the power crosses 0x80 upwards the loop is resumed (state 0x1A) or
 * started; returns 4. */
int ScriptAnimPowerAdd(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    AnimRec *r = &PIECE_ANIMS(P32_GET(s->piece))[cmd->a];
    u16 old = r->power;
    u16 v = old + cmd->b;

    r->power = v;
    if (old < 0x80 && v >= 0x80) {
        if (P32_GET(r->slot) != NULL) {
            P32_GET(r->slot)->state = 0x1A;
        } else {
            StartAnimLoopScript(P32_GET(s->piece), P32_GET(ScriptSlotList), cmd->a);
        }
    }
    return 4;
}

// 0x800A18D4
/* Script command "Anim(a).Power -= b": when the power crosses 0x80 downwards the loop slot is parked; returns 4. */
int ScriptAnimPowerSub(const ScriptCmd *cmd, Fsm *f)
{
    AnimRec *r = &PIECE_ANIMS(P32_GET(EVS(f)->piece))[cmd->a];
    u16 old = r->power;
    u16 v = old - cmd->b;

    r->power = v;
    if (old >= 0x80 && v < 0x80 && P32_GET(r->slot) != NULL) {
        ANIM_PARK(r);
    }
    return 4;
}

// 0x800A1994
/* Power value with a chance: a value below 100 is a percentage, it becomes 0x80 (on) with that probability and stays
 * as it is otherwise; values of 100 and more are returned unchanged. */
u16 ResolveAnimPower(u32 v)
{
    u16 x = v;

    if (x < 100) {
        if (x < (s16)((u16)GetRandomNumber() % 100 + 1)) {
            return x;
        }
        x = 0x80;
    }
    return x;
}

// 0x800A1A24
/* Script command "Anim(a).Power = b" (a = 0xFF: the slot's own animation; b < 100 is a chance, see ResolveAnimPower):
 * parks the loop when the power drops below 0x80, resumes or starts it when it rises to 0x80; returns 4. */
int ScriptAnimPowerSet(const ScriptCmd *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    AnimRec *r;
    u32 wasOff;
    u16 v;

    if (cmd->a == 0xFF) {
        r = P32_GET(s->anim);
        if (r == NULL) {
            return 4;
        }
    } else {
        r = &PIECE_ANIMS(P32_GET(s->piece))[cmd->a];
    }
    wasOff = r->power < 0x80;
    v = ResolveAnimPower(cmd->b);
    r->power = v;
    if (!wasOff) {
        if (v < 0x80 && P32_GET(r->slot) != NULL) {
            ANIM_PARK(r);
        }
    } else if (v >= 0x80) {
        if (P32_GET(r->slot) != NULL) {
            P32_GET(r->slot)->state = 0x1A;
        } else {
            StartAnimLoopScript(P32_GET(s->piece), P32_GET(ScriptSlotList), cmd->a);
        }
    }
    return 4;
}

// 0x800A1B80
/* Script command "Frame L:a, H:b, wait(Random(c))": sets the uv reference like 0x6A and waits 1 + one of the random
 * bytes Var(0..3) (c = 3, 7, 15, other); returns 4. */
int ScriptSetFrameRandomWait(const ScriptCmd *cmd, Fsm *f)
{
    u32 v;

    P32_GET(EVS(f)->anim)->uv = cmd->a + (cmd->b << 8);
    switch (cmd->c) {
    case 3:
        v = GlobalByteTable[0];
        break;
    case 7:
        v = GlobalByteTable[1];
        break;
    case 15:
        v = GlobalByteTable[2];
        break;
    default:
        v = GlobalByteTable[3];
        break;
    }
    EV_WAIT(f, v + 1);
    return 4;
}

// 0x800A1C64
/* Script command "Reset Animation a": copies the base uv reference of animation a back; returns 4. */
int ScriptResetAnim(const ScriptCmd *cmd, Fsm *f)
{
    AnimRec *r = &PIECE_ANIMS(P32_GET(EVS(f)->piece))[cmd->a];

    r->uv = r->uvBase;
    return 4;
}

// 0x800A1C98
/* Script command "Turn on full debugging": sets the debug word of the script; returns 3. */
int ScriptFullDebugging(const ScriptCmd *cmd, Fsm *f)
{
    EVS(f)->debug = 1;
    return 3;
}

// 0x800A1CAC
/* State function of a script slot. State 0x19: a parked loop waits until its animation is powered again (then 3).
 * State 0x1B: counts down the wait pushed by the wait commands, then pops the old state. States 3 / 0x1A run commands
 * through the handler table ScriptHandlerTable (at most 0x100 per frame) until one waits (1, 4) or ends the script (2).
 * Returns 0 while running, 2 when the slot is done (the animation's slot link is cleared then). */
s16 ScriptSlotState(Fsm *f)
{
    EvScript *s = EVS(f);
    s16 budget = 0x100;
    int r;

    switch (f->state) {
    case 0x19:
        if (P32_GET(s->anim) == NULL || P32_GET(s->anim)->power < 0x80) {
            return 0;
        }
        f->state = 3;
        return 0;
    case 3:
    case 0x1A:
        break;
    case 0x1B: {
        u16 sp = f->sp;
        u16 v;

        f->sp = sp - 1;
        v = STK(f, (u16)(sp - 1)) - 1;
        if (v == 0) {
            f->sp = sp - 2;
            f->state = STK(f, (u16)(sp - 2));
        } else {
            f->sp = sp;
            STK(f, (u16)(sp - 1)) = v;
        }
        return 0;
    }
    default:
        goto done;
    }
    while (s->line < P32_GET(s->base)[0]) {
        u8 *cmd = P32_GET(s->pc);
        u32 op = cmd[0];

        if (op >= 0x82) {
            sprintf(DebugTextBuffer, ScriptDebugFormat, s->num, s->line, op, P32_GET(s->pc)[1], P32_GET(s->pc)[2], P32_GET(s->pc)[3]);
            r = 3;
        } else {
            r = P32_GET(ScriptHandlerTable[op])(cmd, f);
        }
        if (--budget < 0) {
            return 2;
        }
        switch (r & 0xF) {
        case 1:
            return 0;
        case 2:
            goto done;
        case 3:
            P32_ADD(s->pc, 4);
            s->line++;
            break;
        case 4:
            P32_ADD(s->pc, 4);
            s->line++;
            return 0;
        }
    }
done:
    if (P32_GET(s->anim) != NULL) {
        P32_SET(P32_GET(s->anim)->slot, NULL);
    }
    return 2;
}

// 0x800A1EF0
/* Slot callback of a script: returns 2 (done) when the map cell of its piece is gone (low nibble 0xF), else runs the
 * script with ScriptSlotState. */
int ScriptSlotCallback(Fsm *f)
{
    if ((((u32 *)OverlayLoadArea)[EVS(f)->cell] & 0xF) == 0xF) {
        return 2;
    }
    return ScriptSlotState(f);
}

// 0x800A1F50
/* Starts script n of a map piece in a new slot (state 3, flags 0x0Cnn, 0x0Dnn for an animation loop) of the slot list
 * `queue`, with the position `pos` (3 words, NULL = 0) and the animation record `anim` (it gets the slot link).
 * Returns 1 when the piece has no such script (n = 0xFF, NULL or empty), 2 when no slot is free, else 0. */
s16 StartPieceScript(void *map, void *queue, int n, const void *pos, AnimRec *anim)
{
    u8 *p = map;
    s16 k = n;
    FileSlot *slot;
    EvScript *s;
    u16 *scr;

    if (k == 0xFF || PIECE_SCRIPT(p, k) == NULL || PIECE_SCRIPT(p, k)[0] == 0) {
        return 1;
    }
    slot = AllocFileSlot((FileCb)ScriptSlotCallback, -1);
    if (slot == NULL) {
        return 2;
    }
    slot->state = 3;
    if (anim == NULL) {
        slot->flags = k | 0xC00;
    } else {
        slot->flags = k | 0xD00;
    }
    s = (EvScript *)P32_GET(slot->request);
    scr = PIECE_SCRIPT(p, k);
    P32_SET(s->base, scr);
    P32_SET(s->pc, (u8 *)scr + 4);
    s->line = 0;
    s->num = n;
    P32_SET(s->piece, p);
    P32_SET(s->anim, anim);
    s->cell = ((MapObj *)p)->cell;
    if (anim != NULL) {
        P32_SET(anim->slot, (Fsm *)slot);
    }
    if (pos == NULL) {
        s->pos[0] = 0;
        s->pos[1] = 0;
        s->pos[2] = 0;
    } else {
        s->pos[0] = ((const s32 *)pos)[0];
        s->pos[1] = ((const s32 *)pos)[1];
        s->pos[2] = ((const s32 *)pos)[2];
    }
    s->debug = 0;
    AppendSlot((u32)(uptr)queue, slot);
    return 0;
}

// 0x800A20B8
/* Starts the loop script of animation idx of a piece unless it already runs (3); 1 when it has none (>= 0x100). */
s16 StartAnimLoopScript(void *piece, void *queue, int idx)
{
    AnimRec *r = &PIECE_ANIMS(piece)[(s16)idx];

    if (P32_GET(r->slot) != NULL) {
        return 3;
    }
    if (r->script >= 0x100) {
        return 1;
    }
    return StartPieceScript(piece, queue, (s16)r->script, 0, r);
}

// 0x800A2130
/* Starts event script c for an object (enemy, 3D object, ...): the piece is the one of the map cell in halfword 0x2A of
 * the object, the object's first 3 words are the position. Returns 1 for c = 0xFF or no piece, else StartPieceScript's
 * result. */
int StartObjectScript(void *obj, void *p, u32 c)
{
    s16 n = c;
    u32 k;

    if (n == 0xFF) {
        return 1;
    }
    k = ((u32 *)OverlayLoadArea)[((MapActor *)obj)->prevCell] & 0xF;
    if (k == 0xF) {
        return 1;
    }
    return StartPieceScript(MAP_OBJ(k), p, n, obj, 0);
}

// 0x800A21C4
/* Resolves the start power of every animation of a piece (ResolveAnimPower) and starts the loops that are powered. */
void StartPieceAnimationLoops(void *piece)
{
    AnimRec *r = PIECE_ANIMS(piece);
    s16 i;

    for (i = 0; i < PIECE_ANIM_COUNT(piece); i++, r++) {
        u16 v = ResolveAnimPower(r->power);

        r->power = v;
        if (v >= 0x80) {
            StartAnimLoopScript(piece, P32_GET(ScriptSlotList), i);
        }
    }
}

// 0x800A2264
/* Starts the scripts of a newly loaded piece: script 0 always, then 1 / 3 / 5 by the mission state bits 1 / 4 / 2 of
 * the level CurrentLevelNumber. */
void StartPieceScripts(void *piece)
{
    int m;

    StartPieceScript(piece, P32_GET(ScriptSlotList), 0, 0, 0);
    m = GetLevelMissionState(CurrentLevelNumber[0]);
    if (m & 1) {
        StartPieceScript(piece, P32_GET(ScriptSlotList), 1, 0, 0);
    }
    if (m & 4) {
        StartPieceScript(piece, P32_GET(ScriptSlotList), 3, 0, 0);
    }
    if (m & 2) {
        StartPieceScript(piece, P32_GET(ScriptSlotList), 5, 0, 0);
    }
}

// 0x800A2328
/* Starts script n in every loaded world object (word 4 == 0). */
void StartScriptInAllPieces(int n)
{
    u16 i;

    for (i = 0; i < WorldObjectCount; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o != NULL && *(u32 *)&o->free == 0) {
            StartPieceScript(o, P32_GET(ScriptSlotList), (s16)n, 0, 0);
        }
    }
}

// 0x800A23E4
/* Mission state bits of a level: 1 / 2 = not done / done (bit 0x1000 of its entry in MissionLevelTableRound0), 0x20 = no mission
 * running (MissionProgress == 0), 0x10 = a mission runs, 8 instead of 0x10 when it is overdue (Var(0x57) < MissionProgress) and
 * the level is not the current one, 0x40 = current level, 4 instead of 1 / 2 when the current level has a mission.
 * During the attract replay states (GameState 12, 13) always 0x54. */
int GetLevelMissionState(u32 level)
{
    u16 found = 0;
    u32 fl = 0;
    u16 i;
    u32 cur;

    for (i = 0; i < 0x18; i++) {
        u16 e = MissionLevelTableRound0[i * 2];

        if ((u16)level == (e & 0xFF)) {
            found = e;
        }
    }
    cur = (u16)level == P32_GET(CurrentLevelRecord)[0];
    if (MissionProgress == 0) {
        fl |= 0x20;
    } else {
        fl |= 0x10;
        if (GlobalByteTable[VAR_MISSION_LIMIT] < MissionProgress && !cur) {
            fl = (fl & ~0x10) | 8;
        }
    }
    if (found & 0x1000) {
        fl |= 2;
    } else {
        fl |= 1;
    }
    if (cur) {
        fl |= 0x40;
        if (MissionProgress != 0) {
            fl = (fl & ~3) | 4;
        }
    }
    if ((u32)(GameState - 12) < 2) {
        fl = 0x54;
    }
    return fl;
}

// 0x800A2508
/* Clears the script variables Var(lo..hi). */
void ClearScriptVars(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        GlobalByteTable[i] = 0;
    }
}

// 0x800A2548
/* Clears the script flags Flag(lo..hi). */
void ClearScriptFlags(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        MarkedBitSet[i >> 5] &= ~(1 << (i & 0x1F));
    }
}

// 0x800A25A8
/* Starts the next difficulty round of the game: clears the game clock (ClockTicks, seconds / minutes / hours ClockSeconds,
 * ClockMinutes, ClockHours), counts the round AreaVariant up and picks the level record table of that round (MissionLevelTableRound0,
 * MissionLevelTableRound1 or MissionLevelTableRound2 for rounds 0, 1, 2), clears the mission variables 0x58..0x6D, 0x6F..0x78, 0x7C..0xFE and the flags
 * 0..9, 0xB..0x27, 0x5F..0x88, 0x8C..0x96, 0x99..0xA8, 0xAA..0xFF and clears the start position unless bit 0x2000 of GameStateFlags
 * is set. */
void StartNextDifficultyRound(void)
{
    u8 round = AreaVariant[0];

    ClockTicks = 0;
    ClockSeconds = 0;
    ClockMinutes = 0;
    ClockHours = 0;
    round++;
    AreaVariant[0] = round;
    GameStateFlags[0] = (GameStateFlags[0] & ~0x88) | 0x4000;
    if (round == 1) {
        P32_SET(CurrentLevelRecord, (u8 *)MissionLevelTableRound1);
    } else if (round < 2) {
        if (round == 0) {
            P32_SET(CurrentLevelRecord, (u8 *)MissionLevelTableRound0);
        }
    } else if (round == 2) {
        P32_SET(CurrentLevelRecord, (u8 *)MissionLevelTableRound2);
    }
    MissionsDone = 0;
    ClearScriptVars(0x58, 0x6D);
    ClearScriptVars(0x6F, 0x78);
    ClearScriptVars(0x7C, 0xFE);
    ClearScriptFlags(0, 9);
    ClearScriptFlags(0xB, 0x27);
    ClearScriptFlags(0x5F, 0x88);
    ClearScriptFlags(0x8C, 0x96);
    ClearScriptFlags(0x99, 0xA8);
    ClearScriptFlags(0xAA, 0xFF);
    MissionStartFlag = 0;
    if (!(GameStateFlags[0] & 0x2000)) {
        ClearPlayerStartPoint();
    }
}
