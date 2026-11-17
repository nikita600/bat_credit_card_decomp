/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion */
/* OVERLAY2.OVL 0x800A6388-0x800A7290: option / debug menu of the game (settings saved and restored around the screen,
 * the four line menu with its pad handling, the debug text lines), the start position reader and the camera block reset. */
#include "ovl2.h"

// 0x800A6388
/* Restores the sound / video settings that func_800A6474 saved in the block `a` (volumes at 0x12D8 / 0x12DA, 0x12DE,
 * 0x12DF, 0x12DC): each part is skipped when its bit (4, 8, 1, 2, 0x10) of D_80069D82 is set; the last part also
 * calls Asset_Setup on the second file entry. */
void func_800A6388(void *a)
{
    u8 *p = (u8 *)a;

    if (!(D_80069D82 & 4)) {
        func_80042F70(*(u16 *)(p + 0x12D8));
    }
    if (!(D_80069D82 & 8)) {
        func_800401C4(*(u16 *)(p + 0x12DA));
    }
    if (!(D_80069D82 & 1)) {
        func_80044484((u16)(s8)p[0x12DE]);
    }
    if (!(D_80069D82 & 2)) {
        func_8003D4D8(p[0x12DF]);
    }
    if (!(D_80069D82 & 0x10)) {
        func_8002CD80(*(u16 *)(p + 0x12DC));
        Asset_Setup(&D_80061CB0[1]);
    }
}

// 0x800A6474
/* Saves the current sound / video settings into the block `slot` (the counterpart of func_800A6388). */
void func_800A6474(u8 *slot)
{
    *(u16 *)(slot + 0x12D8) = func_80043030();
    *(u16 *)(slot + 0x12DA) = func_80040160();
    slot[0x12DE] = D_8006A078;
    slot[0x12DF] = func_8003D4F0();
    *(u16 *)(slot + 0x12DC) = func_8002CD74();
}

// 0x800A64C4
/* Draws the string `s` at x = 0x14 on the current menu line (y = D_800D1118) in font 0xFF. */
void func_800A64C4(const char *s)
{
    Text_Draw(0xFF, 0x14, D_800D1118, s);
}

// 0x800A64F4
/* Draws the menu line "<s>: <D_800D1158[idx]>" at x = 0x14 on the current line. */
void func_800A64F4(const char *s, int idx)
{
    char buf[0x40];

    sprintf(buf, D_8008E328, s, D_800D1158[idx]);
    Text_Draw(0xFF, 0x14, D_800D1118, buf);
}

// 0x800A6548
/* Draws the menu line "<s>: None" / "All" / "Polys" for idx 0 / 1 / 2 on the current line (any other idx draws an
 * uninitialised buffer). */
void func_800A6548(const char *s, int idx)
{
    char buf[0x40];

    switch (idx) {
    case 0:
        sprintf(buf, D_8008E330, s);
        break;
    case 1:
        sprintf(buf, D_8008E33C, s);
        break;
    case 2:
        sprintf(buf, D_8008E344, s);
        break;
    default:
        break;
    }
    Text_Draw(0xFF, 0x14, D_800D1118, buf);
}

// 0x800A65E4
/* Menu value getter that returns its argument unchanged. */
int func_800A65E4(int a)
{
    return a;
}

// 0x800A65EC
/* Sets the current level number D_800D28C7 to the low byte of the entry `a` of the level table D_800D111C. */
void func_800A65EC(int a)
{
    D_800D28C7[0] = D_800D111C[a];
}

// 0x800A6610
/* Stores `a` in D_800D2ACC and returns it. */
int func_800A6610(int a)
{
    D_800D2ACC = a;
    return a;
}

// 0x800A6624
/* Menu value getter that returns its argument unchanged. */
int func_800A6624(int a)
{
    return a;
}

// 0x800A662C
/* Draws one page of the debug menu (counter D_800D1290): sets the text window up (func_8004D190 / func_8004D0F8) and,
 * when `a` is non-zero, steps D_800D1290 down / up (wrapping at 0x40) while the pad buttons of D_80082B84 / D_80082B86
 * are not held. */
void func_800A662C(int a)
{
    u16 on = (u16)a;

    func_8004D190(D_800D1290);
    func_8004D0F8(0x19);
    if (on) {
        if (!(D_80082B46[0] & D_80082B84)) {
            D_800D1290 = (D_800D1290 - 1) & 0x3F;
        }
        if (!(D_80082B46[0] & D_80082B86)) {
            D_800D1290 = (D_800D1290 + 1) & 0x3F;
        }
    }
}

// 0x800A66E4
/* Draws the four line menu D_800D1220 (a cursor "->" in front of the selected line) and handles the pad: up / down
 * move the selection, right / left step the value of the line inside its min / max range; when a line's value
 * changed its init function is called and its result becomes the value. */
void func_800A66E4(void)
{
    s16 i;
    PauseEnt *e;

    for (i = 0; i < 4; i++) {
        D_800D1118 = i * 8 + 0x18;
        if (i == D_800D1292) {
            Text_Draw(0xFF, 8, D_800D1118, D_8008E350);
        }
        e = &D_800D1220[i];
        e->draw(*e->obj, e->cur);
    }
    if (!(D_80082B48[0] & D_80082B84)) {
        D_800D1292--;
        if (D_800D1292 < 0) {
            D_800D1292 = 3;
        }
    }
    if (!(D_80082B48[0] & D_80082B86)) {
        D_800D1292++;
        if (D_800D1292 >= 4) {
            D_800D1292 = 0;
        }
    }
    if (!(D_80082B48[0] & D_80082B8A)) {
        e = &D_800D1220[D_800D1292];
        e->cur++;
        if (e->max < e->cur) {
            e->cur = e->min;
        }
    }
    if (!(D_80082B48[0] & D_80082B88)) {
        e = &D_800D1220[D_800D1292];
        e->cur--;
        if (e->cur < e->min) {
            e->cur = e->max;
        }
    }
    e = &D_800D1220[D_800D1292];
    if (e->cur != e->prev) {
        s32 r = e->init();

        D_800D1220[D_800D1292].cur = r;
        D_800D1220[D_800D1292].prev = r;
    }
}

// 0x800A69A0
/* The debug pause loop: runs frames (VSync, render, pad, sound) until the exit button of the pad words is released;
 * a button combination takes a debug screenshot of the frame info, two buttons step the page D_800D110C (over the
 * enabled pages of D_800D1294, 0x11 of them) and page 0 / 1 are drawn by func_800A662C / func_800A66E4 + func_800A3A20. */
void func_800A69A0(void)
{
    D_800D2AC8 = D_800D28C8[0] & 3;
    D_800D12D4 = D_800D28C8[0] & 3;
    for (;;) {
        VSync(0);
        Core_Render_2();
        func_80043C18();
        func_800418E4();
        func_80042AC8();
        if (!(D_80082B48[0] & D_80082B48[0x23])) {
            break;
        }
        if (!(D_80082B46[0] & D_80082B48[0x22]) && !(D_80082B48[0] & D_80082B76)) {
            u16 s = func_8004F1F8(0x58);

            func_8004F558();
            Debug_ShowDebugInfo();
            func_8004DCE8();
            func_8004F620();
            func_8004F1F8(s);
        }
        if (!(D_80082B48[0] & D_80082B48[0x1A])) {
            do {
                D_800D110C++;
                if (D_800D110C >= 0x11) {
                    D_800D110C = 0;
                }
            } while (D_800D1294[D_800D110C] == 0);
        }
        if (!(D_80082B48[0] & D_80082B7E)) {
            do {
                D_800D110C--;
                if (D_800D110C < 0) {
                    D_800D110C = 0x10;
                }
            } while (D_800D1294[D_800D110C] == 0);
        }
        switch (D_800D110C) {
        case 0:
            func_800A662C(1);
            break;
        case 1:
            func_800A66E4();
            func_800A3A20(1);
            break;
        default:
            D_800D110C = 0;
            break;
        }
    }
}

// 0x800A6BBC
/* Empty function. */
void func_800A6BBC(void)
{
}

// 0x800A6BC4
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void SsUtVibrateOn_ovl2(void)
{
}

// 0x800A6BCC
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void SsUtVibrateOff(void)
{
}

// 0x800A6BD4
/* Clears D_800D2ACA. */
void func_800A6BD4(void)
{
    D_800D2ACA = 0;
}

// 0x800A6BE4
/* Empty function. */
void func_800A6BE4(void)
{
}

// 0x800A6BEC
/* Empty function. */
void func_800A6BEC(void)
{
}

// 0x800A6BF4
/* Reads the next decimal number of a text: `s` (when not NULL) restarts the cursor D_800D12DC, non-digit characters are
 * skipped, then up to 0x1F digits are copied and converted with atol. Returns 0 at the end of the text. */
int func_800A6BF4(char *s)
{
    char buf[0x28];
    s16 n = 0;

    if (s) {
        D_800D12DC = s;
    }
    while (!(D_80069C9D[(u8)*D_800D12DC] & 4)) {
        if (*D_800D12DC == 0) {
            return 0;
        }
        D_800D12DC++;
    }
    do {
        buf[n] = *D_800D12DC;
        n++;
        D_800D12DC++;
    } while (n < 0x1F && (D_80069C9D[(u8)*D_800D12DC] & 4));
    buf[n] = 0;
    return atol(buf);
}

// 0x800A6D38
/* Loads the text file "startpt.cfg" with Core_Load_Config; when it is not empty its first two numbers (x, z of a start
 * position) are converted into the fixed point values D_8007C878 / D_8007C87C (<< 6, + 0x20) and bit 0x2000 of
 * D_800D2A94 is set. */
void func_800A6D38(void)
{
    char buf[0x800];
    s16 i;
    int x;
    int z;

    for (i = 0; i < 0x800; i++) {
        buf[i] = 0;
    }
    Core_Load_Config(D_8008E354, buf);
    if (buf[0] != 0) {
        x = func_800A6BF4(buf);
        z = func_800A6BF4(0);
        D_8007C878 = (u32)(((s32)((u32)x << 15) >> 9) + 0x20);
        D_8007C87C = (u32)(((s32)((u32)z << 15) >> 9) + 0x20);
        D_800D2A94[0] |= 0x2000;
    }
}

// 0x800A6DF8
/* Draws the debug text line "<mode>: <name>" at (0x14, 0xD2) for the camera mode (the override 0x88 of the camera block,
 * else its mode 0x86): known modes 0, 0x40..0x56 and 0xFF have a fixed name string, other modes below 0x40 show the three
 * flags of the record at 0x38 of the block. */
void func_800A6DF8(void)
{
    CamBlk *c = (CamBlk *)GsGetWorkBase_ovl2();
    u16 mode;
    const char *name;
    char buf[0x50];
    char buf2[0x50];

    mode = c->f88;
    if (mode == 0) {
        mode = c->f86;
    }
    switch ((s16)mode) {
    case 0x00: name = D_8008E360; break;
    case 0x40: name = D_8008E368; break;
    case 0x47: name = D_8008E378; break;
    case 0x51: name = D_8008E388; break;
    case 0x53: name = D_8008E398; break;
    case 0x52: name = D_8008E3A0; break;
    case 0x45: name = D_8008E3AC; break;
    case 0x56: name = D_8008E3BC; break;
    case 0x48: name = D_8008E3C8; break;
    case 0x41: name = D_8008E3D4; break;
    case 0x42: name = D_8008E3E4; break;
    case 0x46: name = D_8008E3F0; break;
    case 0x43: name = D_8008E400; break;
    case 0x44: name = D_8008E414; break;
    case 0x4A: name = D_8008E428; break;
    case 0x49: name = D_8008E438; break;
    case 0x50: name = D_8008E448; break;
    case 0x4D: name = D_8008E454; break;
    case 0x55: name = D_8008E464; break;
    case 0x4E: name = D_8008E470; break;
    case 0x4C: name = D_8008E478; break;
    case 0xFF: name = D_8008E480; break;
    case 0x4B: name = D_8008E488; break;
    case 0x54: name = D_8008E490; break;
    default:
        if ((s16)mode < 0x40 && c->f38 != 0) {
            u8 fl = c->f38[4];
            const char *a2 = (fl & 0x80) ? D_8008E4AC : D_8008E4B4;
            const char *a3 = (fl & 0x40) ? D_8008E4BC : D_8008E4C4;
            const char *a4 = (fl & 0x20) ? D_8008E4CC : D_8008E4D4;

            sprintf(buf2, D_8008E498, a2, a3, a4);
            name = buf2;
        } else {
            name = D_8008E4D8;
        }
        break;
    }
    sprintf(buf, D_8008E4E0, (s16)mode, name);
    Text_Draw(0xFF, 0x14, 0xD2, buf);
}

// 0x800A71E4
/* Sets the field 0x82 of the first camera block (D_800D2AD4[0]) to 10. */
void func_800A71E4(void)
{
    ((CamBlk *)D_800D2AD4[0])->f82 = 10;
}

// 0x800A71F8
/* Resets the camera block `req` (position, angles, vectors and counters cleared, cell indices -1, mode 0x40, flag bit 1
 * cleared) and sets the priority bits 0x600 of the file slot `slot`. */
void func_800A71F8(void *req, FileSlot *slot)
{
    CamBlk *c = (CamBlk *)req;

    c->f44 = 0;
    c->f48 = 0;
    c->f4C = 0;
    c->f68 = 0;
    c->f6A = 0;
    c->f6C = 0;
    c->x = 0;
    c->y = 0;
    c->z = 0;
    c->f18 = 0;
    c->f1A = 0;
    c->f1C = 0;
    c->f54 = 0;
    c->f58 = 0;
    c->f5C = 0;
    c->f7A = 0;
    c->f7C = 0;
    c->f7E = 0;
    c->f82 = 0;
    c->f80 = 0;
    c->f60 &= ~2;
    slot->flags = (u8)slot->flags | 0x600;
    c->f28 = -1;
    c->f2A = -1;
    c->f2C = 0;
    c->f30 = 0;
    c->f86 = 0x40;
    c->f88 = 0;
    c->f34 = 0;
}
