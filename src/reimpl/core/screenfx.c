/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004A0C8-0x8004B7B4: hypothetical source file core/screenfx.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/screenfx.h"
#include "core/font.h"
#include "core/map.h"
#include "core/music_sm.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/psx.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "core/debug.h"

#define FX_FAIL(line) CORE_ASSERT_FAIL(AssertFormatNl, AssertFormat, ScreenfxSourceName, line)

/* The texture the picture is read from (found by GetTextureOffset(6)): the UV corners are at +0x30. */
typedef struct TransTex {
    u8 pad00[0x30];
    u8 u0;
    u8 v0;
    u16 clut;
    u8 u1;
    u8 v1;
    u8 pad36[2];
    u8 u2;
    u8 v2;
    u16 tpage;
    u8 u3;
    u8 v3;
} TransTex;

/* Colour of one gradient corner: a wave table entry scaled by `scale` (fixed point, 12 bits). */
static inline __attribute__((always_inline)) u8 fx_shade(u32 phase, int scale)
{
    int level = (SineTable[phase & 0xFFF] / 300 + 0x5A) & 0xFF;

    return (u8)(level * scale / 4096);
}

// 0x8004A0C8
/* Draws a black rectangle from (x0, y0) to (x1, y1), both corners included. */
void DrawBlackRect(int x0, int y0, int x1, int y1)
{
    PolyF4 *p;

    PRIM_TAKE(p, PolyF4);
    x1++;
    y1++;
    p->len = 5;
    p->r = 0;
    p->g = 0;
    p->b = 0;
    p->code = 0x28;
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y0;
    p->x2 = x0;
    p->y2 = y1;
    p->x3 = x1;
    p->y3 = y1;
    PRIM_LINK(p);
}

// 0x8004A178
/* One step of the zoom transition. The picture (two mirrored halves of a texture, semi-transparent) is drawn
 * around the screen centre, scaled by ScreenZoom / 512, and four black bars cover the rest of the screen. The
 * primitives go into the second ordering table of the buffer (index 7), the first one (index 4) is restored at the
 * end. The zoom changes faster the further it is from the start. Returns 1 when the transition has finished. */
int StepZoomTransition(void)
{
    TransTex *tex;
    PolyFT4 *p;
    DrawBuf *buf;
    OtBuf *ot;
    int w;
    int h;
    int step;
    u32 half;
    u32 tall;
    int left;
    int top;
    int bottom;
    int centre;

    if (TransitionStarted == 1) {
        return 1;
    }

    SetMasterVolumePercent((u16)(ScreenZoom / 20));

    if (TransitionDelay > 0) {
        TransitionDelay--;
        return 0;
    }

    buf = P32_GET(DrawingBuffer);
    ((OtBuf *)(uptr)(u32)buf->slots[OtBufferSlot])->primCursor = PrimitiveBufferCursor;
    ot = (OtBuf *)(uptr)(u32)buf->slots[7];
    PrimitiveBufferCursor = ot->primCursor;
    PrimitiveBufferEnd = ot->primEnd;
    OtBufferSlot = 7;
    CurrentOrderingTable = (u32)(uptr)P32_GET(ot->ot);

    tex = GetTextureOffset(6);
    w = tex->u1 - tex->u0 + 1;
    h = tex->v2 - tex->v0 + 1;
    half = (u32)(w * ScreenZoom) >> 9;       /* half the width on screen */
    tall = (u32)(h * ScreenZoom) >> 9;       /* the height on screen */
    left = 0xA0 - half;
    top = 0x78 - ((u32)(h * ScreenZoom) >> 10);
    centre = left + half + 1;

    /* left half */
    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex->u0;
    p->v0 = tex->v0;
    p->u1 = tex->u0 + w;
    p->v1 = tex->v0;
    p->u2 = tex->u0;
    p->v2 = tex->v0 + h;
    p->u3 = tex->u0 + w;
    p->v3 = tex->v0 + h;
    p->r = p->g = p->b = 0x80;
    p->x0 = left;
    p->y0 = top;
    p->x1 = centre;
    p->y1 = top;
    p->x2 = left;
    p->y2 = top + tall + 1;
    p->x3 = centre;
    p->y3 = top + tall + 1;
    p->clut = tex->clut;
    p->tpage = tex->tpage;
    SetPolyFT4(p);
    SetSemiTrans(p, 1);
    AddPrim((void *)(uptr)(u32)CurrentOrderingTable, p);

    /* right half: the texture mirrored */
    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex->u1;
    p->v0 = tex->v1;
    p->u1 = tex->u0;
    p->v1 = tex->v0;
    p->u2 = tex->u3;
    p->v2 = tex->v3;
    p->u3 = tex->u2;
    p->v3 = tex->v2;
    bottom = top + tall;
    p->r = p->g = p->b = 0x80;
    p->x0 = 0xA0;
    p->y0 = top;
    p->x1 = half + 0xA0;
    p->y1 = top;
    p->x2 = 0xA0;
    p->y2 = bottom;
    p->x3 = half + 0xA0;
    p->y3 = bottom;
    p->clut = tex->clut;
    p->tpage = tex->tpage;
    SetPolyFT4(p);
    SetSemiTrans(p, 1);
    AddPrim((void *)(uptr)(u32)CurrentOrderingTable, p);

    /* black bars around the picture */
    DrawBlackRect(0, 0, left, 0xF0);
    DrawBlackRect(half + 0xA0, 0, 0x140, 0xF0);
    DrawBlackRect(0, 0, 0x140, top);
    DrawBlackRect(0, bottom, 0x140, 0xF0);

    /* back to the first ordering table */
    buf = P32_GET(DrawingBuffer);
    ((OtBuf *)(uptr)(u32)buf->slots[OtBufferSlot])->primCursor = PrimitiveBufferCursor;
    ot = (OtBuf *)(uptr)(u32)buf->slots[4];
    PrimitiveBufferCursor = ot->primCursor;
    PrimitiveBufferEnd = ot->primEnd;
    OtBufferSlot = 4;
    CurrentOrderingTable = (u32)(uptr)P32_GET(ot->ot);

    step = ScreenZoom / 30;
    if (step < 3) {
        step = 3;
    }
    if (step >= 0x47) {
        step = 0x46;
    }
    ScreenZoom += step * 4 * ZoomDirection;

    if (ZoomDirection < 0 && ScreenZoom <= 0) {
        TransitionRunning = 0;
        SetMasterVolumePercent(0);
        return 1;
    }
    if (ZoomDirection > 0 && ScreenZoom >= 0x7D1) {
        TransitionRunning = 0;
        SetMasterVolumePercent(0x64);
        return 1;
    }
    return 0;
}

// 0x8004A66C
/* Draws the full screen picture for one frame (a semi-transparent texture quad whose grey level is the zoom
 * value), then lowers the value. Returns 1 when it has reached zero. */
int DrawZoomTransition(void)
{
    Rect rect;
    u8 colour[3];
    PolyFT4 *prim = NULL;
    u8 *tex = GetTextureOffset(6);

    rect.x = 0;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0xF0;
    colour[0] = colour[1] = colour[2] = (u8)ScreenZoom;
    QueueTexturedQuad((void **)&prim, &rect, tex + 0x3E0, colour, 0);
    if (prim != NULL) {
        prim->code |= 2;                 /* semi-transparent */
    }

    ScreenZoom -= 0x32;
    if (ScreenZoom <= 0) {
        TransitionRunning = 0;
        return 1;
    }
    return 0;
}

// 0x8004A720
int IsScreenFxActive(void)
{
    return TransitionStarted >= 2;
}

// 0x8004A734
u16 GetScreenFxState(void)
{
    return TransitionRunning;
}

// 0x8004A740
/* Starts the transition: runs the pending callback (once) and marks it started. */
void StartTransitionCallback(void)
{
    if (P32_GET(TransitionStartCallback) != NULL) {
        P32_GET(TransitionStartCallback)(TransitionArg0, TransitionArg1);
        P32_SET(TransitionStartCallback, NULL);
    }
    TransitionStarted = 1;
}

// 0x8004A784
/* Gradient background effect: while the level allows it (bit 1 of its flags) the four phases of the effect's
 * noise table advance and a full-screen gradient is drawn from the wave table, one colour per corner. Returns
 * 2 when the level does not allow the effect (and clears its flag), otherwise 0 (also when GetVehicleMode says to
 * skip this frame, then nothing is drawn). */
int UpdateGradientEffect(ScreenFx *fx)
{
    LevelInfo *level = (LevelInfo *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u32 *n = P32_GET(fx->noise);
    Rect rect;
    u8 colours[16];

    if (!(level->flags & 2)) {
        GradientEffectFlags &= 0xFFFE;
        return 2;
    }
    if (GetVehicleMode() != 0) {
        return 0;
    }

    rect.x = 0;
    rect.y = 0;
    rect.w = 0x140;
    rect.h = 0xF0;

    n[0] = (n[0] + 0x21) & 0xFFF;
    n[1] = (n[1] + 0x37) & 0xFFF;
    n[2] = (n[2] + 0x15) & 0xFFF;
    n[3] = (n[3] + 0x25) & 0xFFF;

    colours[0] = 0;
    colours[1] = SineTable[n[0] & 0xFFF] / 256 + 0x1C;
    colours[2] = SineTable[(n[2] + 0x400) & 0xFFF] / 128 + 0x30;
    colours[4] = 0;
    colours[5] = SineTable[(n[1] + 0x400) & 0xFFF] / 256 + 0x1A;
    colours[6] = SineTable[n[3] & 0xFFF] / 128 + 0x30;
    colours[8] = 0;
    colours[9] = SineTable[n[2] & 0xFFF] / 256 + 0x1C;
    colours[10] = SineTable[(n[0] + 0x400) & 0xFFF] / 128 + 0x30;
    colours[12] = 0;
    colours[13] = SineTable[(n[3] + 0x400) & 0xFFF] / 256 + 0x1A;
    colours[14] = SineTable[n[1] & 0xFFF] / 128 + 0x30;
    QueueGouraudQuad(&rect, colours, 0x800);
    return 0;
}

// 0x8004AA24
/* One step of the screen effect: while the state is 0x1B..0x1C the value popped from the stack moves by
 * the delta below it, bounded by the limit of the level; then two gradient bars are drawn from the
 * value and the (animated) random phases, and value and delta are pushed back.
 * Returns 2 when the value ran below zero (effect finished), 0 otherwise. */
int UpdateScreenEffect(ScreenFx *fx)
{
    u32 *noise = P32_GET(fx->noise);
    LevelInfo *level = (LevelInfo *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    int levelIdx = 3;
    int value;
    int delta;
    int mult;
    int i;
    Rect rect;
    u8 colors[16];

    if (CurrentLevelNumber[0] != 0x12) {
        levelIdx = MapCellTypeToByte(level->cell);
    }

    if (fx->state == 3) {
        for (i = 0; i < 4; i++) {
            noise[i] = GetRandomNumber() & 0xFFF;
        }
        fx->state = 0x1B;
        if (fx->sp >= 8) {
            FX_FAIL(0x216);
        }
        fx->stack[fx->sp++] = 0;
        if (fx->sp >= 8) {
            FX_FAIL(0x217);
        }
        fx->stack[fx->sp++] = 0x28;
    }

    fx->sp--;
    delta = fx->stack[fx->sp];
    fx->sp--;
    value = fx->stack[fx->sp];

    if (fx->state >= 0x1B && fx->state < 0x1D) {
        value += delta;
        if (delta < 0) {
            if (value < (int)LevelValueLimits[(u8)levelIdx]) {
                if (value < 0) {
                    GradientEffectFlags &= 0xFFFD;
                    return 2;
                }
                value = LevelValueLimits[(u8)levelIdx];
                fx->state = 0x1D;
            }
        } else if ((int)LevelValueLimits[(u8)levelIdx] < value) {
            value = LevelValueLimits[(u8)levelIdx];
            fx->state = 0x1D;
        }
    }

    delta = 0;
    if (value < (int)LevelValueLimits[(u8)levelIdx]) {
        delta = 0x23;
        fx->state = 0x1B;
    }
    if ((int)LevelValueLimits[(u8)levelIdx] < value) {
        delta = -0x50;
        fx->state = 0x1C;
    }

    for (i = 0, mult = 0x9A; i < 4; i += 2, noise += 2, mult += 0x14) {
        int height = mult * value / 4096;

        height -= GetCameraYawSpeed();
        rect.x = 0;
        rect.y = 0;
        rect.w = 0x140;
        rect.h = height;

        noise[0] = (noise[0] + 0x28 + (GetRandomNumber() & 7)) & 0xFFF;
        noise[1] = (noise[1] + 0x28 + (GetRandomNumber() & 7)) & 0xFFF;
        colors[0] = colors[1] = colors[2] = fx_shade(noise[0], value);
        colors[4] = colors[5] = colors[6] = fx_shade(noise[1], value);
        colors[3] = colors[7] = 0;
        colors[8] = colors[9] = colors[10] = colors[11] = 0;
        colors[12] = colors[13] = colors[14] = colors[15] = 0;
        QueueGouraudQuad(&rect, colors, 0x800);
    }

    if (fx->sp >= 8) {
        FX_FAIL(0x281);
    }
    fx->stack[fx->sp++] = value;
    if (fx->sp >= 8) {
        FX_FAIL(0x282);
    }
    fx->stack[fx->sp++] = delta;
    return 0;
}

// 0x8004B170
/* Runs the zoom transition one step (modes 1, 2 and 5) and starts the callback once it has finished, then makes
 * sure the gradient effects are running while the level allows them: the background gradient (bit 0 of GradientEffectFlags)
 * and the second effect (bit 1), each started once as a file slot task. */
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

    level = (LevelInfo *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;

    if (!(GradientEffectFlags & 1) && (level->flags & 2)) {
        slot = AllocFileSlot((FileCb)UpdateGradientEffect, -1);
        if (slot) {
            GradientEffectFlags |= 1;
            InsertSlotAtFront(P32_GET(EffectSlotList[0]), slot);
        }
    }

    if (!(GradientEffectFlags & 2)) {
        on = 0;
        if (CurrentLevelNumber[0] == 0 || (u8)(CurrentLevelNumber[0] - 0x10) < 2) {
            if ((MapCellTypeToByte(level->cell) & 0xFF) == 3 || (MapCellTypeToByte(level->cell) & 0xFF) == 5) {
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
                InsertSlotAtFront(P32_GET(EffectSlotList[0]), slot);
            }
        }
    }
}

// 0x8004B328
/* Starts transition `mode` (0..5): sets the zoom, direction and delay for it (modes 0 and 3 leave them alone),
 * remembers the callback and its two arguments. */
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
    P32_SET(TransitionStartCallback, cb);
    TransitionArg0 = arg0;
    TransitionArg1 = arg1;
}

// 0x8004B3E4
/* Draws `str` (font 0xFF) horizontally centred on the 320 pixel wide screen, at height `y`. */
void DrawCentredText(int y, const void *str)
{
    Rect size;

    MeasureText(0xFF, str, &size);
    DrawText(0xFF, 0xA0 - size.w / 2, (s16)y, str);
}

// 0x8004B45C
/* Prints the two lines of message set A when `draw` is set; returns whether the first pad word is non-zero. */
int DrawMessageSetA(u32 draw)
{
    if ((u16)draw) {
        DrawCentredText(0x78, (const void *)(uptr)(u32)SystemMessageStrings[1]);
        DrawCentredText(0x80, (const void *)(uptr)(u32)SystemMessageStrings[3]);
    }
    return PadPorts[0].state != 0;
}

// 0x8004B4A4
/* Same with message set B (the second line is a fixed string); returns whether the first pad word is not 1. */
int DrawMessageSetB(u32 draw)
{
    if ((u16)draw) {
        DrawCentredText(0x78, (const void *)(uptr)(u32)SystemMessageStrings[2]);
        DrawCentredText(0x80, InControllerPort1Text);
    }
    return (PadPorts[0].state ^ 1) != 0;
}

// 0x8004B4F4
/* Waits for the frame, renders it and puts a blue gradient quad over the whole screen at the back of the
 * ordering table (its last slot). */
void DrawBlueGradientFrame(void)
{
    PolyG4 *p;
    u32 *ot;
    u32 *tag;

    VSync(0);
    EndFrame();
    UpdatePadPorts();

    p = (PolyG4 *)(uptr)(u32)PrimitiveBufferCursor;
    PrimitiveBufferCursor += 0x24;
    PrimitiveCount++;
    p->b0 = 0x6E;
    p->b1 = 0x82;
    p->b2 = 0x14;
    p->b3 = 0x28;
    p->r0 = p->g0 = 0;
    p->r1 = p->g1 = 0;
    p->r2 = p->g2 = 0;
    p->r3 = p->g3 = 0;
    SetPolyG4(p);
    p->x1 = 0x140;
    p->x3 = 0x140;
    p->x0 = 0;
    p->y0 = 0;
    p->y1 = 0;
    p->x2 = 0;
    p->y2 = 0xF0;
    p->y3 = 0xF0;

    ot = (u32 *)(uptr)(u32)(CurrentOrderingTable + 0x800);
    tag = (u32 *)p;
    *tag = (*tag & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)(uptr)p & 0xFFFFFF);
}

// 0x8004B604
void SetScreenFxCallback(u32 a)
{
    IdleHook = (void (*)(void))(uptr)(u32)a;
}

// 0x8004B610
void ClearScreenFxCallback(void)
{
    GradientEffectFlags = 0;
}

// 0x8004B61C
/* Polls the controllers selected by `mask` (bit n = controller n) with argument 1 until one of them reports
 * non-zero; the idle hook IdleHook runs before each round. */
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
                r = P32_GET(SoundControlFunctions[i])(1);
            }
        }
    } while (r == 0);
}

// 0x8004B6DC
/* Asks the controllers selected by `mask` with argument 0; the ones that answered 0 are returned as a mask. With
 * `wait` set, a non-empty result is waited for with WaitForControllers and then reported as 0. */
u32 PollControllers(u32 mask, u32 wait)
{
    u32 ready = 0;
    u32 i;

    for (i = 0; i < 4; i++) {
        u32 bit = 1 << i;

        if ((mask & bit) && P32_GET(SoundControlFunctions[i])) {
            if ((u16)P32_GET(SoundControlFunctions[i])(0) == 0) {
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
