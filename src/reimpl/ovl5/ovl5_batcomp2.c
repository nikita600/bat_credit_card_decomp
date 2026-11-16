/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-tree-switch-conversion */
/* source/overlay5/batcomp2.c (OVERLAY5.OVL, loaded at 0x80010000): the Batcomputer screens, reimplementation.
 *
 * Header table at 0x80010000 = { func_80014114, func_8001464C, func_8001474C, func_80015370, func_800103B0 }.
 * D_800159A0 points to the screen state (BcState); the list of 200 data records (BcEntry) is at D_800158A4. */
#include "ovl5.h"

#define BC (D_800159A0)

/* Sets the word at 0x08 of all 200 entries to `v` and resets the three cursor halfwords. */
// 0x80010214
void func_80010214(u32 v)
{
    BcEntry *e = D_800158A4;
    s16 i;

    for (i = 0; i < 200; i++) {
        e->w08 = v;
        e++;
    }
    D_800D3DB8 = 0x800;
    D_800D3DBA = 0x800;
    D_800D3DBC = 0;
}

/* Sets the pad button codes of button table entry `which` (only entries 2 and 3 are used): entry 3 asks the two
 * pad functions, entry 2 only the second; the codes are 0x45 / 0x42 when the button is mapped, else 0. */
// 0x80010264
void func_80010264(int which, int btn)
{
    u8 *e;

    if ((u16)which == 3) {
        e = D_800D1BAC + (u16)which * 54;
        *(u16 *)(e + 4) = func_800BF044((u16)btn) ? 0x45 : 0;
        *(u16 *)(e + 6) = func_800BF0D4((u16)btn) ? 0x42 : 0;
    } else if ((u16)which == 2) {
        e = D_800D1BAC + (u16)which * 54;
        *(u16 *)(e + 6) = func_800BF0D4((u16)btn) ? 0x42 : 0;
    }
}

/* Button table entries: sets / clears the two code halfwords at 0x48 / 0x47 (probably "cursor on" markers). */
// 0x80010348
void func_80010348(void)
{
    D_800D1C56 = 0x48;
    D_800D1C20 = 0x48;
}

// 0x80010364
void func_80010364(void)
{
    D_800D1C58 = 0x47;
    D_800D1C22 = 0x47;
}

// 0x80010380
void func_80010380(void)
{
    D_800D1C56 = 0;
    D_800D1C20 = 0;
}

// 0x80010398
void func_80010398(void)
{
    D_800D1C58 = 0;
    D_800D1C22 = 0;
}

/* Draws the strip of five command icons with their names at x = 0xEC (the left one lit when the button table says so);
 * the ordering table pointer is moved 0x600 bytes ahead while the strip is drawn, so it goes in front, and restored
 * at the end. `sel` picks the entry of the button table. */
// 0x800103B0
void func_800103B0(int sel)
{
    void *out[6];
    u8 *tex;
    u16 *pad;
    u8 *s1;
    int s2, i, lit;

    if (D_800D1BA4 != 0) {
        CORE_FAIL(D_8001005C, 0x44A);
    }
    D_800D1BA4 = D_8006A08C;
    tex = Texture_GetUnkOffset(1);
    if (D_800D1BA4 == 0) {
        CORE_FAIL(D_8001005C, 0x44E);
    }
    i = 0;
    D_8006A08C = D_800D1BA4 + 0x600;
    func_8002B0A0(&out[0], 0xEC, 100, (TexRect *)(tex + 0x30), D_80069DEC);
    pad = (u16 *)(D_800D1BAC + (u16)sel * 54);
    s2 = 100 + (tex[0x3D] - tex[0x31]);
    do {
        lit = pad[i + 1] != 0;
        s1 = tex + (lit ? 0x40 : 0x50);
        func_8002B0A0(&out[2], 0xEC, (s16)s2, (TexRect *)s1, D_80069DEC);
        if (lit) {
            if (D_800D1BA4 == 0) {
                CORE_FAIL(D_8001005C, 0x46B);
            }
            D_8006A08C = D_800D1BA4 + 0x180;
            func_8002B0A0(&out[4], 0xEC | 3, (s16)(s2 + 3), (TexRect *)(tex + (pad[i + 6] << 4)), D_80069DEC);
            func_8003D748(1, 0, 0, 0);
            Text_Draw(1, 0xEC + 0x18, (s16)(s2 + 6), D_80071DB8[pad[i + 1]]);
            func_8003D748(1, 0x80, 0x80, 0x80);
            if (D_800D1BA4 == 0) {
                CORE_FAIL(D_8001005C, 0x483);
            }
            D_8006A08C = D_800D1BA4 + 0x600;
            i++;
        } else {
            i++;
        }
        s2 += s1[0xD] - s1[1];
    } while ((s16)i < 5);
    func_8002B0A0(&out[2], 0xEC, (s16)s2, (TexRect *)(tex + 0x60), D_80069DEC);
    {
        u32 v = D_800D1BA4;

        D_800D1BA4 = 0;
        D_8006A08C = v;
    }
}

/* Resets the message state: the text counters and the scroll values. */
// 0x80010734
void func_80010734(void)
{
    D_800159B0 = 0;
    D_800159B2 = 0;
    D_8001661C = 0;
    BC->f18 = 0;
    BC->f1A = 0;
    BC->f1B = 0;
}

// 0x8001076C
void func_8001076C(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        BC->f4E8[i] = 0xFF;
    }
}

// 0x800107A4
void func_800107A4(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        BC->f4F0[i] = 0xFF;
    }
    BC->f4E4 = 0;
}

/* Scrolls the message text up (f18 is the offset, negative = scrolled) by the frame step, once the scroll is active. */
// 0x800107E4
void func_800107E4(void)
{
    int step;

    func_8003D814(0xFF, 0x4D);
    step = D_800D28B1;
    if (step <= 0) {
        step = 1;
    }
    if ((BC->f1A & 8) == 0 && BC->f18 >= 0) {
        return;
    }
    if (BC->f18 < -0x63) {
        return;
    }
    BC->f18 = BC->f18 - step;
}

/* Scrolls the message text back down towards 0 by the frame step. */
// 0x8001086C
void func_8001086C(void)
{
    int step;
    s16 v;

    func_8003D814(0xFF, 0x4D);
    step = D_800D28B1;
    if (step <= 0) {
        step = 1;
    }
    v = BC->f18;
    if (v >= 0) {
        return;
    }
    BC->f18 = v + step;
    if (BC->f18 > 0) {
        BC->f18 = 0;
    }
}
