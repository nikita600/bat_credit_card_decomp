/* cflags: -fno-inline -fno-ipa-pure-const -fno-strict-aliasing */
/* Unattributed code 0x8004B170-0x8004B7B4 (segment text_8004B170): per-frame screen effects (zoom transition and
 * gradient background), start of the transition, centred text for the dialogs, a fade-in backdrop and the polling
 * of the four sound/stream controllers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u32 PadPorts[];         /* [0]: first word of the first pad port */

/* Runs the zoom transition one step (modes 1, 2 and 5) and starts the callback once it has finished, then makes
 * sure the gradient effects are running while the level allows them: the background gradient (bit 0 of GradientEffectFlags)
 * and the second effect (bit 1), each started once as a file slot task. */
// 0x8004B170
void UpdateScreenTransition(void)
{
    LevelInfo *level;
    FileSlot *slot;
    u16 on;

    switch (TransitionRunning) {
    case 1:
    case 2:
        if ((u16)StepZoomTransition()) {
            StartTransitionCallback();
        }
        break;
    case 5:
        if ((u16)DrawZoomTransition()) {
            StartTransitionCallback();
        }
        break;
    default:
        break;
    }

    level = (LevelInfo *)CurrentScene[0]->field38;

    if (!(GradientEffectFlags & 1) && (level->f58 & 2)) {
        slot = AllocFileSlot((FileCb)UpdateGradientEffect, -1);
        if (slot) {
            GradientEffectFlags |= 1;
            InsertSlotAtFront(EffectSlotList[0], slot);
        }
    }

    if (!(GradientEffectFlags & 2)) {
        on = 0;
        if (CurrentLevelNumber[0] == 0 || (u8)(CurrentLevelNumber[0] - 0x10) < 2) {
            if ((MapCellTypeToByte(level->f28) & 0xFF) == 3 || (MapCellTypeToByte(level->f28) & 0xFF) == 5) {
                on = 1;
            }
        }
        if (CurrentLevelNumber[0] == 0x12) {
            on = 1;
        }
        if (on) {
            slot = AllocFileSlot((FileCb)UpdateScreenEffect, -1);
            if (slot) {
                GradientEffectFlags |= 2;
                InsertSlotAtFront(EffectSlotList[0], slot);
            }
        }
    }
}

/* Starts transition `mode` (0..5): sets the zoom, direction and delay for it (modes 0 and 3 leave them alone),
 * remembers the callback and its two arguments. */
// 0x8004B328
void StartScreenTransition(u32 mode, FxCallbackFn cb, u32 arg0, u32 arg1)
{
    switch ((u16)mode) {
    case 1:
        ScreenZoom = 1;
        ZoomDirection = 1;
        TransitionDelay = 0;
        break;
    case 2:
        ScreenZoom = 2000;
        ZoomDirection = -1;
        TransitionDelay = 20;
        break;
    case 4:
        ScreenZoom = 0;
        break;
    case 5:
        ScreenZoom = 255;
        break;
    default:
        break;
    }
    TransitionStarted = 2;
    TransitionRunning = (u16)mode;
    TransitionStartCallback = cb;
    TransitionArg0 = arg0;
    TransitionArg1 = arg1;
}

/* Draws `str` (font 0xFF) horizontally centred on the 320 pixel wide screen, at height `y`. */
// 0x8004B3E4
void DrawCentredText(int y, const void *str)
{
    Rect size;

    MeasureText(0xFF, str, &size);
    DrawText(0xFF, 0xA0 - size.w / 2, (s16)y, str);
}

/* Prints the two lines of message set A when `draw` is set; returns whether the first pad word is non-zero. */
// 0x8004B45C
int DrawMessageSetA(u32 draw)
{
    if ((u16)draw) {
        DrawCentredText(0x78, (const void *)D_80071DF0[1]);
        DrawCentredText(0x80, (const void *)D_80071DF0[3]);
    }
    return PadPorts[0] != 0;
}

/* Same with message set B (the second line is a fixed string); returns whether the first pad word is not 1. */
// 0x8004B4A4
int DrawMessageSetB(u32 draw)
{
    if ((u16)draw) {
        DrawCentredText(0x78, (const void *)D_80071DF0[2]);
        DrawCentredText(0x80, D_80024A14);
    }
    return (PadPorts[0] ^ 1) != 0;
}

/* Waits for the frame, renders it and puts a blue gradient quad over the whole screen at the back of the
 * ordering table (its last slot). */
// 0x8004B4F4
void DrawBlueGradientFrame(void)
{
    u8 *p;
    u32 *ot;
    u32 *tag;

    VSync(0);
    EndFrame();
    UpdatePadPorts();

    p = (u8 *)PrimitiveBufferCursor;
    PrimitiveBufferCursor += 0x24;
    PrimitiveCount++;
    p[0x06] = 0x6E;
    p[0x0E] = 0x82;
    p[0x16] = 0x14;
    p[0x1E] = 0x28;
    p[0x04] = p[0x05] = 0;
    p[0x0C] = p[0x0D] = 0;
    p[0x14] = p[0x15] = 0;
    p[0x1C] = p[0x1D] = 0;
    SetPolyG4(p);
    *(s16 *)(p + 0x10) = 0x140;
    *(s16 *)(p + 0x20) = 0x140;
    *(s16 *)(p + 0x08) = 0;
    *(s16 *)(p + 0x0A) = 0;
    *(s16 *)(p + 0x12) = 0;
    *(s16 *)(p + 0x18) = 0;
    *(s16 *)(p + 0x1A) = 0xF0;
    *(s16 *)(p + 0x22) = 0xF0;

    ot = (u32 *)(CurrentOrderingTable + 0x800);
    tag = (u32 *)p;
    *tag = (*tag & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

/* Polls the controllers selected by `mask` (bit n = controller n) with argument 1 until one of them reports
 * non-zero; the idle hook IdleHook runs before each round. */
// 0x8004B61C
void WaitForControllers(u32 mask)
{
    u16 r;
    u32 i;

    if (mask == 0) {
        return;
    }
    do {
        r = 0;
        if (IdleHook) {
            IdleHook();
        }
        for (i = 0; i < 4; i++) {
            if (r == 0 && (mask & (1 << i))) {
                r = SoundControlFunctions[i](1);
            }
        }
    } while (r == 0);
}

/* Asks the controllers selected by `mask` with argument 0; the ones that answered 0 are returned as a mask. With
 * `wait` set, a non-empty result is waited for with WaitForControllers and then reported as 0. */
// 0x8004B6DC
u32 PollControllers(u32 mask, u32 wait)
{
    u32 ready = 0;
    u32 i;

    for (i = 0; i < 4; i++) {
        u32 bit = 1 << i;

        if ((mask & bit) && SoundControlFunctions[i]) {
            if ((u16)SoundControlFunctions[i](0) == 0) {
                ready |= bit;
            }
        }
    }
    if ((u16)wait && ready) {
        WaitForControllers(ready);
        ready = 0;
    }
    return ready;
}
