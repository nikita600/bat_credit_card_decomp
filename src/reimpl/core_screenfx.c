/* source/core/screenfx.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define FX_FAIL(line) CORE_ASSERT_FAIL(AssertFormatNl, AssertFormat, ScreenfxSourceName, line)

/* Colour of one gradient corner: a wave table entry scaled by `scale` (fixed point, 12 bits). */
static u8 fx_shade(u32 phase, int scale)
{
    int level = (SineTable[phase & 0xFFF] / 300 + 0x5A) & 0xFF;

    return (u8)(level * scale / 4096);
}

/* One step of the screen effect: while the state is 0x1B..0x1C the value popped from the stack moves by
 * the delta below it, bounded by the limit of the level; then two gradient bars are drawn from the
 * value and the (animated) random phases, and value and delta are pushed back.
 * Returns 2 when the value ran below zero (effect finished), 0 otherwise. */
// 0x8004AA24
int UpdateScreenEffect(ScreenFx *fx)
{
    u32 *noise = fx->noise;
    LevelInfo *level = (LevelInfo *)CurrentScene[0]->field38;
    int levelIdx = 3;
    int value, delta, mult, i;
    Rect rect;
    u8 colors[16];

    if (CurrentLevelNumber[0] != 0x12) {
        levelIdx = MapCellTypeToByte(level->f28);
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
