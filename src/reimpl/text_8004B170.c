/* cflags: -fno-inline -fno-ipa-pure-const -fno-strict-aliasing */
/* Unattributed code 0x8004B170-0x8004B7B4 (segment text_8004B170): per-frame screen effects (zoom transition and
 * gradient background), start of the transition, centred text for the dialogs, a fade-in backdrop and the polling
 * of the four sound/stream controllers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u32 D_80082AB0[];         /* [0]: first word of the first pad port */

/* Runs the zoom transition one step (modes 1, 2 and 5) and starts the callback once it has finished, then makes
 * sure the gradient effects are running while the level allows them: the background gradient (bit 0 of D_80069F40)
 * and the second effect (bit 1), each started once as a file slot task. */
// 0x8004B170
void func_8004B170(void)
{
    LevelInfo *level;
    FileSlot *slot;
    u16 on;

    switch (D_80069F3C) {
    case 1:
    case 2:
        if ((u16)func_8004A178()) {
            func_8004A740();
        }
        break;
    case 5:
        if ((u16)func_8004A66C()) {
            func_8004A740();
        }
        break;
    default:
        break;
    }

    level = (LevelInfo *)D_800D26F8[0]->field38;

    if (!(D_80069F40 & 1) && (level->f58 & 2)) {
        slot = func_80050364((FileCb)func_8004A784, -1);
        if (slot) {
            D_80069F40 |= 1;
            func_80050780(D_800D2AC4[0], slot);
        }
    }

    if (!(D_80069F40 & 2)) {
        on = 0;
        if (D_800D28C7[0] == 0 || (u8)(D_800D28C7[0] - 0x10) < 2) {
            if ((func_80032CCC(level->f28) & 0xFF) == 3 || (func_80032CCC(level->f28) & 0xFF) == 5) {
                on = 1;
            }
        }
        if (D_800D28C7[0] == 0x12) {
            on = 1;
        }
        if (on) {
            slot = func_80050364((FileCb)func_8004AA24, -1);
            if (slot) {
                D_80069F40 |= 2;
                func_80050780(D_800D2AC4[0], slot);
            }
        }
    }
}

/* Starts transition `mode` (0..5): sets the zoom, direction and delay for it (modes 0 and 3 leave them alone),
 * remembers the callback and its two arguments. */
// 0x8004B328
void func_8004B328(u32 mode, FxCallbackFn cb, u32 arg0, u32 arg1)
{
    switch ((u16)mode) {
    case 1:
        D_80062B48 = 1;
        D_80062B4C = 1;
        D_80062B50 = 0;
        break;
    case 2:
        D_80062B48 = 2000;
        D_80062B4C = -1;
        D_80062B50 = 20;
        break;
    case 4:
        D_80062B48 = 0;
        break;
    case 5:
        D_80062B48 = 255;
        break;
    default:
        break;
    }
    D_80069F3E = 2;
    D_80069F3C = (u16)mode;
    D_80069F38 = cb;
    D_80062B40 = arg0;
    D_80062B44 = arg1;
}

/* Draws `str` (font 0xFF) horizontally centred on the 320 pixel wide screen, at height `y`. */
// 0x8004B3E4
void func_8004B3E4(int y, const void *str)
{
    Rect size;

    func_8003DD44(0xFF, str, &size);
    Text_Draw(0xFF, 0xA0 - size.w / 2, (s16)y, str);
}

/* Prints the two lines of message set A when `draw` is set; returns whether the first pad word is non-zero. */
// 0x8004B45C
int func_8004B45C(u32 draw)
{
    if ((u16)draw) {
        func_8004B3E4(0x78, (const void *)D_80071DF0[1]);
        func_8004B3E4(0x80, (const void *)D_80071DF0[3]);
    }
    return D_80082AB0[0] != 0;
}

/* Same with message set B (the second line is a fixed string); returns whether the first pad word is not 1. */
// 0x8004B4A4
int func_8004B4A4(u32 draw)
{
    if ((u16)draw) {
        func_8004B3E4(0x78, (const void *)D_80071DF0[2]);
        func_8004B3E4(0x80, D_80024A14);
    }
    return (D_80082AB0[0] ^ 1) != 0;
}

/* Waits for the frame, renders it and puts a blue gradient quad over the whole screen at the back of the
 * ordering table (its last slot). */
// 0x8004B4F4
void func_8004B4F4(void)
{
    u8 *p;
    u32 *ot;
    u32 *tag;

    VSync(0);
    Core_Render_2();
    func_80043C18();

    p = (u8 *)D_8006A098;
    D_8006A098 += 0x24;
    D_80069FC8++;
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

    ot = (u32 *)(D_8006A08C + 0x800);
    tag = (u32 *)p;
    *tag = (*tag & 0xFF000000) | (*ot & 0xFFFFFF);
    *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
}

/* Polls the controllers selected by `mask` (bit n = controller n) with argument 1 until one of them reports
 * non-zero; the idle hook D_80069F48 runs before each round. */
// 0x8004B61C
void func_8004B61C(u32 mask)
{
    u16 r;
    u32 i;

    if (mask == 0) {
        return;
    }
    do {
        r = 0;
        if (D_80069F48) {
            D_80069F48();
        }
        for (i = 0; i < 4; i++) {
            if (r == 0 && (mask & (1 << i))) {
                r = D_80062B64[i](1);
            }
        }
    } while (r == 0);
}

/* Asks the controllers selected by `mask` with argument 0; the ones that answered 0 are returned as a mask. With
 * `wait` set, a non-empty result is waited for with func_8004B61C and then reported as 0. */
// 0x8004B6DC
u32 func_8004B6DC(u32 mask, u32 wait)
{
    u32 ready = 0;
    u32 i;

    for (i = 0; i < 4; i++) {
        u32 bit = 1 << i;

        if ((mask & bit) && D_80062B64[i]) {
            if ((u16)D_80062B64[i](0) == 0) {
                ready |= bit;
            }
        }
    }
    if ((u16)wait && ready) {
        func_8004B61C(ready);
        ready = 0;
    }
    return ready;
}
