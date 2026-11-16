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

/* Writes a message into the message box queue: `src` is copied to the text buffer (the marker "$t" followed by an
 * optional "-N" is replaced by the time MM:SS of the screen counters, minus N seconds), then it is word wrapped into
 * the box `r` with font `font` and stored as record D_800159B2 of D_800159B8 (text, x, y, box, font). Messages are
 * only queued while the counter is below 6. Afterwards the box is cleared, and one queued record per call is drawn. */
// 0x800108DC
void func_800108DC(u32 font, Rect *r, const char *src)
{
    char *t0;
    u8 *rec;
    u16 i;

    if (src == NULL) {
        return;
    }
    if (D_800159B2 >= 6) {
        return;
    }
    t0 = BC->text954;
    if (D_800159B0 == 0) {
        while (*src != 0) {
            if (*src == '$' && src[1] == 't') {
                int t, m, sec, n = 0;
                s16 mm, ss, d;

                src += 2;
                t = BC->f14 * 60 + BC->f16 + 0x474;
                if (*src == '-') {
                    src++;
                    while ((u8)(*src - '0') < 10) {
                        n = n * 10 + (*src - '0');
                        src++;
                    }
                    t -= n;
                }
                m = t / 60;
                mm = m;
                sec = t - m * 60;
                ss = sec;
                d = mm / 10;
                *t0++ = '0' + d;
                *t0++ = '0' + (mm - d * 10);
                *t0++ = ':';
                d = ss / 10;
                *t0++ = '0' + d;
                *t0 = '0' + (ss - d * 10);
            } else {
                *t0 = *src;
                src++;
            }
            t0++;
        }
        *t0 = 0;
        r->h <<= 2;
        func_8003E4CC((u16)font, r, BC->text954, (char *)D_800159B8 + D_800159B2 * 0x210);
        r->h /= 4;
        i = D_800159B2;
        rec = D_800159B8 + i * 0x210;
        *(u16 *)(rec + 0x200) = r->x;
        *(u16 *)(rec + 0x202) = r->y;
        *(u32 *)(rec + 0x20C) = font;
        Core_CopyTo(rec + 0x204, (u8 *)r, 8);
        D_800159B2 = i + 1;
    }
    func_8003D730(r->x, (s16)(r->y - 6), (u16)r->w, (u16)(r->h + 0xC));
    i = D_8001661C;
    if (i < 6) {
        rec = D_800159B8 + i * 0x210;
        BC->f1B |= Text_Draw(*(u32 *)(rec + 0x20C), *(s16 *)(rec + 0x204),
                             (s16)(*(u16 *)(rec + 0x206) + BC->f18), rec);
        D_8001661C++;
    }
    func_8003D730(0, 0, 0x140, 0xF0);
}

/* Draws the line `str` in a shaded box at (f0C, f0E): the text is drawn in black, the box (flag != 0) is a grey
 * flat quad drawn at once, otherwise the box is queued through func_8002B258. */
// 0x80010C5C
void func_80010C5C(char *str, u32 flag)
{
    Rect r;
    u8 col[4];
    PolyF4 p;
    void *out[2];
    s16 x, y, w, h;

    func_8003D748(0xFF, 0, 0, 0);
    col[0] = col[1] = col[2] = 0x80;
    func_8003DD44(0xFF, str, &r);
    r.x = BC->f0C;
    r.y = BC->f0E;
    r.w += 4;
    r.h += 4;
    if ((u16)flag) {
        x = r.x;
        y = r.y;
        w = r.w;
        h = r.h;
        p.x0 = x;
        p.y0 = y;
        p.x1 = x + w;
        p.y1 = y;
        p.x2 = x;
        p.y2 = y + h;
        p.x3 = x + w;
        p.y3 = y + h;
        p.len = 5;
        p.code = 0x28;
        p.r = col[0];
        p.g = col[1];
        p.b = col[2];
        DrawPrim(&p);
        DrawSync(0);
    }
    Text_Draw(0xFF, (s16)(r.x + 2), (s16)(r.y + 2), str);
    if (!(u16)flag) {
        func_8002B258(out, &r, col, 0);
    }
    func_8003D748(0xFF, 0x80, 0x80, 0x80);
}

/* Handles the display time of the current line (f0A: -1 = until all four buttons are held, counts down otherwise,
 * 0 = none): ends the line, resets the box position and redraws the text. */
// 0x80010DB4
void func_80010DB4(void)
{
    s16 t = BC->f0A;

    if (t == 0) {
        return;
    }
    if (BC->text_D54[0] == 0) {
        return;
    }
    if (t == -1) {
        u16 pad = D_80082B48[0];

        if (!(D_80082B7C & pad) || !(D_80082B7E & pad) || !(D_80082B84 & pad) || !(D_80082B86 & pad)) {
            BC->f0C = 0x36;
            BC->f0A = 0;
            BC->f0E = 0x12;
        }
    } else {
        BC->f0A = t - 1;
    }
    if (BC->f0A == 0) {
        BC->text_D54[0] = 0;
        BC->f0C = 0x36;
        BC->f0E = 0x12;
    }
    func_80010C5C(BC->text_D54, 0);
}

/* Shows the line `s` (NULL clears it). With `flag` the line is drawn once into both frame buffers at once, otherwise it
 * is copied to the text buffer and displayed for 200 frames. */
// 0x80010EE0
void func_80010EE0(char *s, u32 flag)
{
    if (s == NULL) {
        BC->f0A = 0;
        BC->text_D54[0] = 0;
        return;
    }
    if ((u16)flag) {
        func_8003D724((u32)D_8002AC6C);
        D_8006A090->isbg = 0;
        D_8006A0A0->isbg = 0;
        PutDrawEnv((u8 *)D_8006A090 + 0x14);
        func_80010C5C(s, 1);
        PutDrawEnv((u8 *)D_8006A090->next + 0x14);
        D_8006A090->isbg = 1;
        D_8006A0A0->isbg = 1;
        func_8003D724((u32)D_8002ACA4);
    } else {
        strcpy(BC->text_D54, s);
        BC->f0A = 200;
    }
}

/* Builds the entry list from the data records 0..199 that have bit 12 set in their first halfword (see
 * func_800BED5C); `target` selects the entry whose list position goes into the high byte of D_800158AA. */
// 0x80010FE4
void func_80010FE4(int target)
{
    int s3 = 0, s5 = 0, s4 = 0;
    int i = 0;
    BcEntry *e = D_800158A4;
    s16 t = target;

    do {
        u16 *rec = func_800BED5C(i);

        if (rec != NULL && (*rec & 0x1000)) {
            if ((s16)i == t) {
                s5 = s3;
                s4 = 1;
            }
            e->id = 1;
            e->f02 = 0;
            e->f04 = 0;
            e->w0C = 0;
            e->fn = (int (*)(void))func_80013F1C;
            e->index = i;
            e->f16 = 0;
            e->f18 = 0;
            e++;
            s3++;
        }
        i++;
    } while ((s16)i < 200);
    D_800158A8 = s3;
    if ((u16)s4) {
        D_800158AA = (u16)s5 << 8;
    }
}

/* Initialises the screen: allocates the 200 entry list, resets its cursors and builds it. */
// 0x80011100
void func_80011100(void)
{
    BcEntry *b = Memory_Alloc(0x15E0);
    u16 h1, h2;

    if (b == NULL) {
        CORE_FAIL(D_8001005C, 0x680);
    }
    h1 = D_800D1BFA;
    h2 = D_800D1BFC;
    D_800158A0 = 0;
    D_800158A4 = b;
    D_800158A8 = 0;
    D_800158AA = 0;
    D_800158C0 = 0;
    D_800158C2 = 0;
    D_800158BA = h1 + 8;
    D_800158BC = h2 + 8;
    func_80010FE4(0);
    func_80010214((u32)D_800158C4);
}

/* Loads the sub file named by the 4 digit hex `id` into the screen's buffer (f20) and sets its IFF chunks up;
 * returns 0 (also when it is already loaded or too big for the current disc type). */
// 0x800111DC
int func_800111DC(AssetEntry *entry, u32 id)
{
    char name[8];
    int r;

    if (BC->f4D8 == (u16)id) {
        return 0;
    }
    func_80010EE0((char *)D_80071DF0[0], 1);
    sprintf(name, D_80010078, (u16)id);
    if ((u32)Mcd_GetSubFileSize((u32)entry, (u8 *)name) >= D_80010020[D_800D28C3[0]]) {
        BC->f4D8 = -1;
        return 0;
    }
    r = Asset_Setup_2(entry, BC->buf20, (u8 *)name);
    if (r != 0) {
        CORE_FAIL(D_8001005C, 0x6C5);
    }
    IFF_Setup(BC->buf20, (const IffChunkDef *)D_80015460, 0);
    BC->f540 = 0xDC;
    BC->f4D8 = id;
    BC->f550 = 0;
    BC->f542 = 0xBE;
    return r;
}

// 0x8001133C
void func_8001133C(void)
{
    Menus_Pop();
    func_80010734();
}

// 0x80011364
void func_80011364(u32 a, u32 b)
{
    Menus_Push(a, b);
    func_8003ECA8(&D_800158A0);
    func_8001212C(a, (u8 *)&D_800158A0);
    D_800159A8 = 0;
    D_800159AA = 0;
    D_800159AC = 0;
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
    func_80010734();
    func_80010380();
    func_80010398();
}

/* Opens the data record behind menu item `a` (a->f14 = record index): record kind (bits 6..8 of its first halfword)
 * 6 loads its sub file; any non-zero kind pushes the menu `b` with the entry's menu. */
// 0x80011410
void func_80011410(u8 *a, u32 b)
{
    AssetEntry *e = &D_80061CB0[D_80010014[D_800D28C3[0]]];
    u16 *rec = func_800BED5C(*(u16 *)(a + 0x14));
    u32 kind = (*rec >> 6) & 7;

    if (kind != 0) {
        if (kind == 6) {
            func_800111DC(e, *((u8 *)rec + 8));
        }
        D_80015874 = *(u16 *)(a + 0x14);
        Menus_Push((int)a, b);
        func_80010380();
        func_80010398();
        func_8003ECA8(D_8001587C);
        func_8004209C(0x69);
    }
    func_80010734();
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
}

// 0x8001152C
void func_8001152C(void)
{
    D_800159AA += 8;
    if ((s16)D_800159AA > 0x3C) {
        D_800159AA = 0x3C;
    }
}

// 0x80011568
void func_80011568(void)
{
    D_800159AA -= 8;
    if ((s16)D_800159AA < -0x3C) {
        D_800159AA = -0x3C;
    }
}

// 0x800115A4
void func_800115A4(void)
{
    D_800159A8 += 8;
    if ((s16)D_800159A8 > 0x3C) {
        D_800159A8 = 0x3C;
    }
}

// 0x800115DC
void func_800115DC(void)
{
    D_800159A8 -= 8;
    if ((s16)D_800159A8 < -0x3C) {
        D_800159A8 = -0x3C;
    }
}

/* Per-frame update of the strip screen (a->f14 low bits = frame phase): draws the strip, and every 8th frame polls the
 * two controller slots through the driver table D_8001544C, switching the pad state flags (D_800155B4); a new press
 * clears the message line. */
// 0x80011614
void func_80011614(u8 *a)
{
    func_800C0530(4);
    func_800103B0(4);
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
    if ((u16)func_8004A720() == 0 && (*(u16 *)(a + 0x14) & 7) == 0) {
        u16 old0 = D_8001598C;
        u16 old1 = D_8001598E;

        D_8001598C = D_8001544C->fn1C(0);
        D_8001598E = D_8001544C->fn1C(1);
        if (D_8001598C != 0 || (u16)D_8001598E != 0) {
            D_800155B4 = (D_800155B4 | 1) & 0xFFF7;
        } else {
            D_800155B4 = (D_800155B4 & 0xFFFE) | 8;
        }
        func_8003EAAC(D_80015608);
        if ((old0 == 0 && D_8001598C != 0) || (old1 == 0 && D_8001598E != 0)) {
            func_80010EE0(NULL, 0);
        }
    }
}

/* Scroll step of a view offset: moves `v` (a signed halfword) 6 towards 0, never past it. */
#define SCROLL_DECAY(v) \
    do { \
        s16 t_ = (s16)(v); \
        if (t_ != 0) { \
            if (t_ < 0) { \
                (v) = t_ + 6; \
                if ((s16)(v) > 0) { \
                    (v) = 0; \
                } \
            } else { \
                (v) = t_ - 6; \
                if ((s16)(v) < 0) { \
                    (v) = 0; \
                } \
            } \
        } \
    } while (0)

/* Per-frame update of a page of the viewer (`o`: o->f20 = page mode 0..3, o->fA = scroll position of the text).
 * Updates the scroll arrow markers, scrolls the text by the kick value f54A, then by page mode:
 * 0 and 3 draw the text lines (mode 3: the four record buttons with their names, taken from f4E8 or from the fallback
 * list f4F0), 1 and 2 spin the 3D view by D_800159A8 / D_800159AA with decay; page 0 also clips the screen with two
 * draw areas. Probably the main per-frame function of the record viewer. */
// 0x800117CC
void func_800117CC(u8 *o)
{
    int s4, s2, s6, s7, idx;
    u16 a1;
    u8 *e;
    Rect rect, area;
    s16 *arr;

    if (((BC->f1A & 8) || BC->f18 < 0) && BC->f18 >= -0x63) {
        func_80010348();
    } else {
        func_80010380();
    }
    if (BC->f18 < 0) {
        func_80010364();
    } else {
        func_80010398();
    }
    s6 = 1;
    if (*(s16 *)(o + 0x20) == 3) {
        s6 = 5;
    }
    if (BC->f54A < 0 && *(u16 *)(o + 0xA) <= 0x10) {
        *(u16 *)(o + 0xA) = 0;
        BC->f54A = 0;
    }
    if (BC->f54A > 0 && *(u16 *)(o + 0xA) > 0xFFF0) {
        *(u16 *)(o + 0xA) = 0xFF00;
        BC->f54A = 0;
    }
    *(u16 *)(o + 0xA) = *(u16 *)(o + 0xA) + BC->f54A;
    a1 = *(u16 *)(o + 0xA) & 0xFF;
    if (a1 == 0) {
        BC->f54A = 0;
    }
    switch (*(s16 *)(o + 0x20)) {
    case 1:
        goto scroll1;
    case 2:
        goto scroll2;
    case 3:
        s4 = 0;
        for (s2 = 0; s2 < 4; s2++) {
            if ((s16)BC->f4E8[s2] == 0xFF) {
                s4++;
            }
        }
        if ((u32)(a1 - 0x21) < 0xBE) {
            func_800107A4();
            s4 = 0;
        }
        s7 = 0;
        arr = (s16 *)BC->f4E8;
        if ((s16)s4 == 4) {
            s7 = BC->f4E4;
            arr = (s16 *)BC->f4F0;
        }
        e = D_800D1BAC + (u16)s6 * 54;
        rect.x = *(u16 *)(e + 0x26);
        rect.y = *(u16 *)(e + 0x28);
        rect.w = *(u16 *)(e + 0x2A);
        rect.h = *(u16 *)(e + 0x2C);
        for (s2 = 0; s2 < 4; s2++, arr++) {
            u8 *rec;

            if (*arr == 0xFF) {
                continue;
            }
            rec = (u8 *)func_800BED5C((u16)*arr);
            func_80013050(D_80015990[s2], 0x77, rec, o);
            if ((s16)s4 != 4) {
                idx = ((rec[0xD] << 8) & 0x300) | rec[4];
                func_800108DC(0xFF, &rect, *(char **)((u8 *)BC + 0x8DD4 + idx * 4));
                rect.y = rect.y + 8;
            }
        }
        if ((s16)s4 == 4) {
            func_800108DC(0xFF, &rect, (char *)s7);
        }
        /* fall through */
    case 0: {
        u8 *prim;

        e = D_800D1BAC + (u16)s6 * 54;
        area.x = D_8006A090->clipX + *(u16 *)(e + 0x2E);
        area.y = D_8006A090->clipY + *(u16 *)(e + 0x30);
        area.w = *(u16 *)(e + 0x32);
        area.h = *(u16 *)(e + 0x34);
        func_800C0530((u16)s6);
        func_800103B0((u16)s6);
        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0xC);
        D_80069FC8++;
        SetDrawArea(prim, &area);
        AddPrim((u8 *)D_8006A08C + 0x900, prim);
        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0xC);
        D_80069FC8++;
        SetDrawArea(prim, (Rect *)((u8 *)D_8006A090 + 0x14));
        AddPrim((u8 *)D_8006A08C + 0x700, prim);
        break;
    }
    scroll1:
        D_800D3DBA = (D_800D3DBA + D_800159AA) & 0xFFF;
        D_800D3DB8 = (D_800D3DB8 + D_800159A8) & 0xFFF;
        SCROLL_DECAY(D_800159AA);
        SCROLL_DECAY(D_800159A8);
        func_800C0530(2);
        func_800103B0(2);
        break;
    scroll2:
        D_800D3DBA = (D_800D3DBA + D_800159AA) & 0xFFF;
        D_800D3DB8 = (D_800D3DB8 + D_800159A8) & 0xFFF;
        SCROLL_DECAY(D_800159AA);
        SCROLL_DECAY(D_800159A8);
        func_800C0530(3);
        func_800103B0(3);
        break;
    default:
        break;
    }
}

/* Record button handler: after a record `a->f14` is activated, selects the entry list item the record points to
 * (record kind 3: byte 0xA of the record, kind 5: plays sound byte 0xA first) and resets the message state.
 * Only records with bit 13 set do anything. */
// 0x80011E14
void func_80011E14(u8 *a)
{
    u8 *rec = (u8 *)func_800BED5C(*(u16 *)(a + 0x14));
    u16 idx = *(u16 *)(a + 0x14);
    u16 v;
    u32 k;

    func_800BF16C(idx);
    v = *(u16 *)rec;
    if (v & 0x2000) {
        k = (v >> 3) & 7;
        if (k == 3) {
            idx = rec[0xA];
        } else if (k == 5) {
            func_8004328C(rec[0xA]);
        }
        func_80010FE4((s16)idx);
        func_80010734();
    }
}

/* Touch test of the record behind `a` (f14): when the pad function accepts it, kind-2 records always count, others
 * count when the cursor (f540 + 0x60, f542 + 0x30) is within 100 pixels of the record's position (func_800BEDC4);
 * a hit sets bit 15 of the record (also when D_80069D7C has bit 2 set, or func_800A2930 accepts it) and resets the
 * message state. */
// 0x80011EB8
void func_80011EB8(u8 *a)
{
    u8 *rec = (u8 *)func_800BED5C(*(u16 *)(a + 0x14));
    s16 pt[4];
    int hit, dx, dy, cx, cy;

    if ((u16)func_800BF044(*(u16 *)(a + 0x14)) == 0) {
        return;
    }
    if ((*(u16 *)rec & 7) == 2) {
        hit = 1;
    } else {
        cx = (s16)BC->f540 + 0x60;
        cy = (s16)BC->f542 + 0x30;
        func_800BEDC4(rec[0xC], &pt[0], &pt[1]);
        dx = pt[0] - cx;
        if (dx < 0) {
            dx = -dx;
        }
        dy = pt[1] - cy;
        if (dy < 0) {
            dy = -dy;
        }
        hit = 0;
        if (dx < 0x64) {
            hit = dy < 0x64;
        }
    }
    if ((u16)hit) {
        if (D_80069D7C & 4) {
            *(u16 *)rec |= 0x8000;
        }
        if ((u16)func_800A2930(rec[3], (u16 *)&pt[2], (u16 *)&pt[3])) {
            *(u16 *)rec |= 0x8000;
        }
        func_80010734();
    }
}

/* Takes the choice made in the strip (byte 0xA of `b` must be 0) and rebuilds the entry list for it. */
// 0x80011FFC
void func_80011FFC(u32 unused, u8 *b)
{
    u16 out[2];
    u16 r;

    if (b[0xA] != 0) {
        return;
    }
    r = func_800BF4B0(BC->f4E8, &out[0]);
    if (r != 0xFF) {
        func_80010FE4(-1);
        func_8001076C();
        if (out[0] != 0xFF) {
            func_80010FE4((s16)out[0]);
        }
    }
    func_80010734();
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
}

/* Page down: when the page counter (fA >> 8) of `b` is below the page count (f8) - 1, starts the scroll kick. */
// 0x8001209C
void func_8001209C(u32 unused, u8 *b)
{
    u16 pos = *(u16 *)(b + 0xA);

    if ((int)(pos >> 8) < (int)*(u16 *)(b + 8) - 1) {
        BC->f54A = func_800C0C80(1, pos);
        func_80010734();
    }
}

/* Page up: starts the scroll kick backwards when the page counter of `b` is not 0. */
// 0x800120E8
void func_800120E8(u32 unused, u8 *b)
{
    u16 pos = *(u16 *)(b + 0xA);

    if ((pos >> 8) != 0) {
        BC->f54A = func_800C0C80(-1, pos);
        func_80010734();
    }
}

/* Leaves the viewer page: selects the list set (page 3 when the viewer flag f4DA was set, else page 0), resets the
 * scroll values and clears the viewer flag. `b->f20` is the page mode. */
// 0x8001212C
void func_8001212C(u32 unused, u8 *b)
{
    u32 list;

    if (BC->f4DA != 0) {
        list = (u32)D_80015954;
        *(s16 *)(b + 0x20) = 3;
    } else {
        *(s16 *)(b + 0x20) = 0;
        list = (u32)D_800158C4;
    }
    func_80010214(list);
    func_80043390();
    func_80010734();
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
    BC->f4DA = 0;
}

/* Enters the viewer page: remembers whether the previous page was 3 (f4DA), sets page mode 1 with the viewer's list
 * and resets the 3D view state and scroll values. */
// 0x800121C4
void func_800121C4(u32 unused, u8 *b)
{
    BC->f4DA = (*(s16 *)(b + 0x20) == 3);
    *(s16 *)(b + 0x20) = 1;
    func_80010214((u32)D_800158F4);
    BC->f1E = 0;
    D_800D3DC8 = 0;
    D_800D3DCC = 0;
    D_800D3DD0 = 0;
    func_8004209C(0x69);
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
    func_80010380();
    func_80010398();
    func_80010734();
}

/* Sets page mode 3 (the strip page) with its list, clears both button lists and the scroll values. */
// 0x80012288
void func_80012288(u32 unused, u8 *b)
{
    *(s16 *)(b + 0x20) = 3;
    func_80010214((u32)D_80015954);
    func_800107A4();
    func_8001076C();
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    D_80015886 = 0;
    D_800158AA &= 0xFF00;
    func_80010734();
}

/* Back button: depending on the kind (bits 6..8 of the first halfword) of the record behind `a`: kind 6 lowers the
 * cursor offset f540 by 0x20 (not below 0) and plays sound 0x68, kind 2 runs func_8001152C. */
// 0x80012300
void func_80012300(u8 *a, u8 *b)
{
    u16 *rec = func_800BED5C(*(u16 *)(a + 0x14));

    switch ((*rec >> 6) & 7) {
    case 6:
        BC->f540 -= 0x20;
        if ((s16)BC->f540 < 0) {
            BC->f540 = 0;
        }
        func_8004209C(0x68);
        break;
    case 2:
        func_8001152C();
        break;
    default:
        break;
    }
}

/* Right button: kind 6 raises the cursor offset f540 by 0x20 (not above the limit f544) and plays sound 0x68,
 * kind 2 runs func_80011568 (view spin). */
// 0x800123B4
void func_800123B4(u8 *a, u8 *b)
{
    u16 *rec = func_800BED5C(*(u16 *)(a + 0x14));

    switch ((*rec >> 6) & 7) {
    case 6:
        BC->f540 += 0x20;
        if (BC->f544 < (s16)BC->f540) {
            BC->f540 = BC->f544;
        }
        func_8004209C(0x68);
        break;
    case 2:
        func_80011568();
        break;
    default:
        break;
    }
}

/* Down button: kind 6 raises the cursor offset f542 by 0x20 (not above the limit f546) and plays sound 0x68,
 * kind 2 runs func_800115A4. */
// 0x80012474
void func_80012474(u8 *a, u8 *b)
{
    u16 *rec = func_800BED5C(*(u16 *)(a + 0x14));

    switch ((*rec >> 6) & 7) {
    case 6:
        BC->f542 += 0x20;
        if (BC->f546 < (s16)BC->f542) {
            BC->f542 = BC->f546;
        }
        func_8004209C(0x68);
        break;
    case 2:
        func_800115A4();
        break;
    default:
        break;
    }
}

/* Up button: kind 6 lowers the cursor offset f542 by 0x20 (not below 0) and plays sound 0x68, kind 2 runs
 * func_800115DC. */
// 0x80012534
void func_80012534(u8 *a, u8 *b)
{
    u16 *rec = func_800BED5C(*(u16 *)(a + 0x14));

    switch ((*rec >> 6) & 7) {
    case 6:
        BC->f542 -= 0x20;
        if ((s16)BC->f542 < 0) {
            BC->f542 = 0;
        }
        func_8004209C(0x68);
        break;
    case 2:
        func_800115DC();
        break;
    default:
        break;
    }
}

/* Draws a button with the caption `text` at (*x, *y): the button sprite 0x91 (0x92 when bit 2 of *state is set) is
 * drawn at once (flag == 0) or stretched to the text size plus 8 (flag != 0), the text is drawn on top with the
 * ordering table moved ahead; *y then advances by the button height. */
// 0x800125E8
void func_800125E8(u16 *x, u16 *y, u16 *state, u32 unused, const char *text, u32 flag)
{
    u8 col[4];
    Rect r;
    void *out[2];
    u8 *tex;
    int idx;

    col[0] = 0x80;
    col[1] = 0x80;
    col[2] = 0x80;
    tex = Texture_GetUnkOffset(1);
    idx = 0x91;
    if (*state & 4) {
        idx = 0x92;
    }
    if (D_800D1BA4 != 0) {
        CORE_FAIL(D_8001005C, 0xAF2);
    }
    D_800D1BA4 = D_8006A08C;
    if (D_800D1BA4 == 0) {
        CORE_FAIL(D_8001005C, 0xAF4);
    }
    D_8006A08C = D_800D1BA4 + 0x600;
    if ((u16)flag) {
        func_8003DD44(0xFF, text, &r);
        r.x = *x;
        r.y = *y;
        r.w += 8;
        r.h += 8;
        func_8002AE54(out, &r, tex + (idx << 4), col, 0);
    } else {
        func_8002B0A0(out, (s16)*x, (s16)*y, (TexRect *)(tex + (idx << 4)), col);
        r.h = 0x10;
    }
    if (D_800D1BA4 == 0) {
        CORE_FAIL(D_8001005C, 0xB08);
    }
    D_8006A08C = D_800D1BA4 + 0x80;
    Text_Draw(0xFF, (s16)(*x + 4), (s16)(*y + 4), text);
    *y = *y + r.h;
    {
        u32 v = D_800D1BA4;

        D_800D1BA4 = 0;
        D_8006A08C = v;
    }
}

/* Draws the button of the record `c` (f4 = index into the command name table) at (*x, *y) with the plain button. */
// 0x80012874
void func_80012874(u16 *x, u16 *y, u8 *c)
{
    func_800125E8(x, y, (u16 *)c, 0, (const char *)D_80071DB8[*(u16 *)(c + 4)], 0);
}

/* Draws the button of the record `rec` with the caption that the driver table (D_8001544C, slot 2) returns for the
 * record's index (`rec->f14`), plain (no stretching). */
// 0x800128B0
void func_800128B0(u16 *x, u16 *y, u8 *rec, u32 unused)
{
    const char *text = D_8001544C->fn08(*(u16 *)(rec + 0x14));

    func_800125E8(x, y, (u16 *)rec, unused, text, 0);
}

/* Draws the button of the record `rec` stretched, with the caption "<name>   <name>" built from the command names of
 * the record's two indices (f2, and 8 or 9 depending on f14). */
// 0x8001292C
void func_8001292C(u16 *x, u16 *y, u8 *rec, u32 unused)
{
    char buf[0x40];
    int v1 = 8;

    if (*(s16 *)(rec + 0x14) == 0) {
        v1 = 9;
    }
    sprintf(buf, D_80010104, D_80071DB8[*(u16 *)(rec + 2)], D_80071DB8[v1]);
    func_800125E8(x, y, (u16 *)rec, unused, buf, 1);
}

/* Toggles the record `rec` in the list of four selected records (f4E8): removes it when it is in the list, otherwise
 * puts it into the first free (0xFF) slot; resets the message state. */
// 0x800129E0
void func_800129E0(u8 *rec)
{
    int i;
    u16 found = 0;

    for (i = 0; i < 4; i++) {
        if ((s16)BC->f4E8[i] == *(s16 *)(rec + 0x14)) {
            BC->f4E8[i] = 0xFF;
            found = 1;
        }
    }
    if (!found) {
        i = 0;
        do {
            if ((s16)BC->f4E8[i] == 0xFF) {
                BC->f4E8[i] = *(u16 *)(rec + 0x14);
                break;
            }
            i++;
        } while (i < 4);
    }
    func_80010734();
}

/* Stores the picture pointer `data` in the table of 300 picture slots at BC + 0x24, indexed by the number in `name`
 * (text); the index must be below 300. Returns 0. */
// 0x80012A94
int func_80012A94(u32 data, const char *name)
{
    u16 n = Core_NumStrToInt(name);
    int r = 0;

    if (n >= 0x12C) {
        CORE_FAIL(D_8001005C, 0xBAD);
    }
    *(u32 *)((u8 *)BC + 0x24 + n * 4) = data;
    return r;
}

/* Unpacks the 32x32 picture `src` (func_8004F99C) into the buffer at BC + 0xDD4, uploads it to the VRAM block f4F8 /
 * f4FA and draws it as a textured quad with its corner at (x, y). */
// 0x80012B28
void func_80012B28(s16 x, s16 y, void *src)
{
    Rect rc;
    PolyFT4 p;
    u8 u, v;

    func_8004F99C(src, (u8 *)BC + 0xDD4);
    BC->f4D4 = 0;
    rc.x = BC->f4F8;
    rc.y = BC->f4FA;
    rc.w = 0x20;
    rc.h = 0x20;
    LoadImage(&rc, (u8 *)BC + 0xDD4);
    p.r = 0x80;
    p.g = 0x80;
    p.b = 0x80;
    u = (u8)BC->f508;
    v = (u8)BC->f50A;
    p.u0 = u;
    p.v0 = v;
    p.u1 = u + 0x20;
    p.v1 = v;
    p.u2 = u;
    p.v2 = v + 0x20;
    p.u3 = u + 0x20;
    p.v3 = v + 0x20;
    p.x0 = x;
    p.y0 = y;
    p.x1 = x + 0x20;
    p.y1 = y;
    p.x2 = x;
    p.y2 = y + 0x20;
    p.x3 = x + 0x20;
    p.y3 = y + 0x20;
    p.clut = 0;
    p.tpage = BC->f512;
    p.len = 9;
    p.code = 0x2C;
    DrawSync(0);
    DrawPrim(&p);
    DrawSync(0);
}

/* Draws the picture grid: 6 x 3 tiles of 32 pixels starting at (x0, y0) from the picture table (BC + 0x24), the
 * visible part chosen by the scroll position `pos` (x, y in pixels, tile = pixel / 32; the map is 20 x 15 tiles).
 * Does nothing while f4D8 is -1 (no picture set loaded). */
// 0x80012C80
void func_80012C80(int x0, int y0, s16 *pos)
{
    int s2, s0, s1, s3, idx;
    u32 s4, s7;
    int cx, cy;

    if (BC->f4D8 == -1) {
        return;
    }
    cx = pos[0];
    if (cx < 0) {
        cx += 0x1F;
    }
    s4 = (u32)cx >> 5;
    cy = pos[1];
    if (cy < 0) {
        cy += 0x1F;
    }
    s7 = (u32)cy >> 5;
    s2 = 0;
    do {
        s1 = (s16)(s2 + s7);
        s3 = s1 * 20;
        s0 = 0;
        do {
            int v1 = s0 + s4;

            if ((s16)v1 < 0x14 && s1 < 0xF) {
                idx = (s16)(v1 + s3);
                func_80012B28((s16)(x0 + ((s16)s0 << 5)), (s16)(y0 + ((s16)s2 << 5)),
                              *(void **)((u8 *)BC + 0x24 + idx * 4));
            }
            s0 = s0 + 1;
        } while ((s16)s0 < 6);
        s2 = s2 + 1;
    } while ((s16)s2 < 3);
}

/* Draws the large picture number `which` (table at BC + 0x554, it is unpacked once per change) as an 80 x 60
 * texture quad of the given size (w x h in 1/4096 of 80 x 60) centred on (cx, cy). The clut row is uploaded too. */
// 0x80012DE4
void func_80012DE4(int cx, int cy, int w, int h, u32 which)
{
    void *src = *(void **)((u8 *)BC + 0x554 + (u16)which * 4);
    Rect rc;
    PolyFT4 p;
    u32 a2, a1;
    s16 v;

    if (src == NULL) {
        return;
    }
    if (BC->f4D4 != (u32)src) {
        func_8004F99C(src, (u8 *)BC + 0xDD4);
        BC->f4D4 = (u32)src;
        BC->f4E0 = 0;
    }
    rc.x = BC->f4F8;
    rc.y = BC->f4FA;
    rc.w = 0x28;
    rc.h = 0x3C;
    LoadImage(&rc, (u8 *)BC + 0xFD8);
    rc.x = BC->f51C;
    rc.y = BC->f51E;
    rc.w = 0x100;
    rc.h = 1;
    LoadImage(&rc, (u8 *)BC + 0xDD8);
    p.r = 0x80;
    p.g = 0x80;
    p.b = 0x80;
    p.u0 = (u8)BC->f508;
    p.v0 = (u8)BC->f50A;
    p.u1 = (u8)BC->f508 + 0x50;
    p.v1 = (u8)BC->f50A;
    p.u2 = (u8)BC->f508;
    p.v2 = (u8)BC->f50A + 0x3C;
    p.u3 = (u8)BC->f508 + 0x50;
    p.v3 = (u8)BC->f50A + 0x3C;
    a2 = (u32)(w * 0x50) >> 12;
    v = a2;
    v = cx - ((v + ((a2 << 16) >> 31)) >> 1);
    p.x0 = v;
    p.x2 = v;
    p.x1 = a2 + v;
    p.x3 = a2 + v;
    a1 = (u32)(h * 0x3C) >> 12;
    v = a1;
    v = cy - ((v + ((a1 << 16) >> 31)) >> 1);
    p.y0 = v;
    p.y1 = v;
    p.y2 = a1 + v;
    p.y3 = a1 + v;
    p.clut = BC->f538;
    p.tpage = GetTPage(1, 0, (s16)BC->f4F8, (s16)BC->f4FA);
    p.len = 9;
    p.code = 0x2C;
    DrawSync(0);
    DrawPrim(&p);
    DrawSync(0);
}

/* Draws the image of a record `rec` of kind (rec->f0 & 7): kinds 5..7 draw a sprite of the texture page 1 (index
 * 0x780 + (byte 0xB & 0x1F) * 16) at (x, y); kind 2 draws the model with id byte 6 + 0xE0 scaled by a fixed matrix
 * turned by D_800D3DB8 (the spinning 3D view), at (x + 0x18, y + 0x18). */
// 0x80013050
void func_80013050(int x, int y, u8 *rec, u8 *obj)
{
    u8 *tex;
    void *out[2];
    Matrix m;
    Vec3 scale;

    Texture_GetUnkOffset(9);
    tex = Texture_GetUnkOffset(1);
    switch (*(u16 *)rec & 7) {
    case 5:
    case 6:
    case 7:
        func_8002B0A0(out, (s16)x, (s16)y, (TexRect *)(tex + ((rec[0xB] & 0x1F) << 4) + 0x780), D_80069DEC);
        break;
    case 2:
        func_8002E494(&D_800D3DB8, &m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = ONE / 16;
        scale.x = ONE / 4;
        scale.y = ONE / 4;
        scale.z = ONE / 4;
        ScaleMatrixL(&m, &scale);
        func_8003B5C0((s16)(x + 0x18), (s16)(y + 0x18), rec[6] + 0xE0, &m, D_80069DEC, 0);
        break;
    default:
        break;
    }
}

/* Tells whether the record kind `id` is one with a picture (id must be known to func_800BE5E0 and flagged in
 * D_800D28A0, and be one of 1..5, 11, 12, 16, 23, 25). */
// 0x80013180
int func_80013180(u32 id)
{
    u16 r;

    id = (u16)id;
    r = func_800BE5E0(id);
    if (r < 0x100 && D_800D28A0[r] != 0 && id < 0x1A) {
        switch (id) {
        case 1: case 2: case 3: case 4: case 5: case 11: case 12: case 16: case 23: case 25:
            return 1;
        default:
            break;
        }
    }
    return 0;
}

/* Loads the group of record `rec` (rec->f5 is the id of its group record, func_800BED90): when the group has
 * bit 6 set in its flags, its four member bytes go into the fallback list f4F0, and a group of kind 1 (bits 13..15)
 * gives the description pointer for f4E4 (BC + 0x8DD4 table by the low 10 bits of its first halfword); else f4E4 = 0. */
// 0x8001372C
void func_8001372C(u8 *rec)
{
    u32 s0 = 0;
    u8 *g;

    func_800107A4();
    g = func_800BED90(rec[5]);
    if (g != NULL && (*(u16 *)(g + 0xA) & 0x40)) {
        u16 i;
        u16 first;

        for (i = 0; i < 4; i++) {
            BC->f4F0[i] = g[2 + i * 2];
        }
        first = *(u16 *)g;
        if ((first >> 13) == 1) {
            s0 = *(u32 *)((u8 *)BC + 0x8DD4 + (first & 0x3FF) * 4);
        }
    }
    BC->f4E4 = s0;
}

/* Draws one line of the record list at the vertical position *yp (advanced by 0x40 at the end): the record's picture
 * (func_80013050), the highlight frame (record flag bit 7), and when the item is selected (item->f0 bit 2) its
 * caption (name, plus the "(a b)" values for kind 6 records that have them) in the strip or the list font, plus the
 * strip's slot marker. Items outside the visible window are skipped. `item` is the list entry, `page` the page object
 * (page->f20 == 3 is the strip page, page->fA the scroll position). */
// 0x80013200
void func_80013200(u16 *yp, u32 unused, u8 *item, u8 *page)
{
    u16 fp = (*(s16 *)(page + 0x20) == 3);
    u16 pidx = 1;
    u16 t0 = *(u16 *)(page + 0xA);
    int a2, a1, s2, s4, s5, s0, vis = 1;
    u8 *e, *tex, *rec;
    char buf[0x80];
    const char *s2str = NULL;
    void *out[2];
    Rect rc;
    u8 col[4];

    if (fp) {
        pidx = 5;
    }
    a2 = (0x100 - (t0 & 0xFF)) >> 2;
    e = D_800D1BAC + pidx * 54;
    a1 = *(u16 *)(e + 0x2E) + (s16)*(u16 *)(e + 0x32) / 2 - 0x40;
    s4 = *(u16 *)(e + 0x30) + (s16)*(u16 *)(e + 0x34) / 2;
    s5 = s4 - 0x18;
    s2 = *yp + a2 + a1 - ((t0 >> 8) << 6);
    s0 = s2 - 0x32;
    if ((u16)(s4 + 8) >= 0x119) {
        vis = 0;
    }
    if ((u16)(s2 - 0x12) >= 0x169) {
        vis = 0;
    }
    if (vis) {
        tex = Texture_GetUnkOffset(1);
        rec = (u8 *)func_800BED5C(*(u16 *)(item + 0x14));
        if (D_800D1BA4 != 0) {
            CORE_FAIL(D_8001005C, 0xDB4);
        }
        D_800D1BA4 = D_8006A08C;
        D_8006A08C = D_800D1BA4 + 0x800;
        func_80013050((s16)s0, (s16)s5, rec, page);
        if (rec[0xB] & 0x80) {
            rc.x = s2 - 0x35;
            rc.y = s4 - 0x1B;
            rc.w = 0x35;
            rc.h = 0x35;
            D_8006A08C = D_800D1BA4;
            D_800D1BA4 = D_800D1BA4;
            D_8006A08C = D_800D1BA4 + 0x880;
            func_8002B258(out, &rc, D_80015998, 0x800);
            D_8006A08C = D_800D1BA4;
            D_800D1BA4 = D_800D1BA4;
            D_8006A08C = D_800D1BA4 + 0x800;
        }
        D_8006A08C = D_800D1BA4;
        D_800D1BA4 = D_800D1BA4;
        D_8006A08C = D_800D1BA4 + 0x80;
        if ((*(u16 *)item & 4) && page[0xA] == 0) {
            int idx = ((rec[0xD] << 8) & 0x300) | rec[4];

            s2str = *(char **)((u8 *)BC + 0x8DD4 + idx * 4);
            if (((*(u16 *)rec >> 9) & 7) == 6) {
                u16 r0 = func_800BE5E0(rec[2]);

                if ((u16)func_80013180(rec[2])) {
                    sprintf(buf, D_80010194, s2str, D_80071FC4, D_800D28A0[r0]);
                } else {
                    sprintf(buf, D_800101A0, s2str);
                }
                s2str = buf;
                if (fp) {
                    u32 i;

                    for (i = 0; i < strlen(buf); i++) {
                        if (buf[i] == '\n') {
                            buf[i] = ' ';
                        }
                        if (buf[i] == '\\' && buf[i + 1] == 'n') {
                            buf[i] = ' ';
                            buf[i + 1] = ' ';
                        }
                    }
                }
            }
            func_80010264(2, *(u16 *)(item + 0x14));
            func_80010264(3, *(u16 *)(item + 0x14));
            if (fp) {
                func_8001372C(rec);
                func_8003D748(1, 0, 0, 0);
                Text_Draw(1, 0x54, 0x24, s2str);
                func_8003D748(1, 0x80, 0x80, 0x80);
            } else {
                e = D_800D1BAC + pidx * 54;
                Text_Draw(0xFF, *(s16 *)(e + 0x26), *(s16 *)(e + 0x28), s2str);
            }
            col[0] = *(u16 *)(page + 0x14) << 2;
            col[1] = col[0];
            col[2] = col[0];
            func_8002B0A0(out, (s16)s0, (s16)s5, (TexRect *)(tex + 0x70), col);
        }
        {
            u32 v = D_800D1BA4;

            D_800D1BA4 = 0;
            D_8006A08C = v;
        }
    }
    *yp = *yp + 0x40;
}

/* Draws the detail view of record `rec` on page `pidx` (the layout rectangle of the page is entry pidx of the button
 * table): by `mode` it plays a sound once (5, `arg` = sound), draws the picture grid (6), the large picture `arg` (7)
 * or the spinning 3D model `arg` + 0xE0 (2) between two clipping draw areas. Then the info line of the record
 * (flags bit 15: name of the group, bit 13: text of a kind 1 record) is formatted into BC + 0xB54 as "%s%s%s" with
 * `sel` selecting the title text, and drawn clipped to the page's text box with func_800108DC. */
// 0x800137FC
void func_800137FC(u32 pidx_, u32 unused1, u32 unused2, u8 *rec, u32 mode_, u32 arg_, u32 sel_, u32 extra)
{
    u16 arg = arg_;
    u16 pidx = pidx_;
    u16 mode = mode_;
    u16 sel = sel_;
    u8 *e = D_800D1BAC + pidx * 54;
    char buf[16];
    const char *str1 = buf;
    const char *str2 = NULL;
    u32 s7 = 0;
    u32 kind = (*(u16 *)rec >> 3) & 7;
    u16 r2930;
    int cx, cy;
    Rect area;
    u8 *prim;
    Matrix m;
    Vec3 scale;

    buf[0] = 0;
    cx = *(u16 *)(e + 0x2E) + (s16)*(u16 *)(e + 0x32) / 2;
    cy = *(u16 *)(e + 0x30) + (s16)*(u16 *)(e + 0x34) / 2;
    if (sel != 0xFF) {
        str2 = *(char **)((u8 *)BC + 0x8DD4 + sel * 4);
    }
    if (D_800D1BA4 != 0) {
        CORE_FAIL(D_8001005C, 0xEA7);
    }
    D_800D1BA4 = D_8006A08C;
    D_8006A08C = D_800D1BA4 + 0x800;
    r2930 = func_800A2930(rec[3], &BC->f14, &BC->f16);
    switch (mode) {
    case 5:
        if (BC->f1E == 0) {
            func_8004328C(arg);
            BC->f1E = 1;
        }
        break;
    case 6:
        BC->f544 = 0x1C0;
        BC->f546 = 0x180;
        func_80012C80(*(s16 *)(e + 0x2E), *(s16 *)(e + 0x30), (s16 *)&BC->f540);
        break;
    case 7:
        func_80012DE4((s16)cx, (s16)cy, 0x1666, 0x1666, arg);
        break;
    case 2: {
        int sc;

        func_8002E494(&D_800D3DB8, &m);
        m.t[2] = ONE / 16;
        m.t[0] = 0;
        m.t[1] = 0;
        if (pidx == 2) {
            sc = ONE / 3;
        } else {
            cy -= 0x30;
            sc = 2500;
        }
        scale.x = sc;
        scale.y = sc;
        scale.z = sc;
        ScaleMatrixL(&m, &scale);
        area.x = D_8006A090->clipX + *(u16 *)(e + 0x2E);
        area.y = D_8006A090->clipY + *(u16 *)(e + 0x30);
        area.w = *(u16 *)(e + 0x32);
        area.h = *(u16 *)(e + 0x34);
        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0xC);
        D_80069FC8++;
        SetDrawArea(prim, (Rect *)((u8 *)D_8006A090 + 0x14));
        PRIM_LINK_AT(prim, -0x80);
        func_8003B5C0((s16)cx, (s16)cy, (u16)(arg + 0xE0), &m, D_80069DEC, 0);
        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0xC);
        D_80069FC8++;
        SetDrawArea(prim, &area);
        PRIM_LINK_AT(prim, 0x80);
        break;
    }
    default:
        break;
    }
    {
        u32 v = D_800D1BA4;

        D_800D1BA4 = 0;
        D_8006A08C = v;
    }
    if (*(u16 *)rec & 0x2000) {
        if (kind == 1) {
            s7 = *(u32 *)((u8 *)BC + 0x8DD4 + (rec[0xA] | ((rec[0xD] << 2) & 0x300)) * 4);
        }
    }
    if (*(u16 *)rec & 0x8000) {
        if (r2930 != 0 || (D_80069D7C & 4)) {
            str1 = *(char **)((u8 *)BC + 0x8DD4 + (u16)func_800BEE14(rec[0xC]) * 4);
        }
    }
    if (D_800D1BA4 != 0) {
        CORE_FAIL(D_8001005C, 0xF2A);
    }
    D_800D1BA4 = D_8006A08C;
    D_8006A08C = D_800D1BA4 + 0x80;
    sprintf((char *)BC + 0xB54, D_800101A4, str2, str1, s7);
    area.x = D_8006A090->clipX + *(u16 *)(e + 0x26);
    area.y = D_8006A090->clipY + *(u16 *)(e + 0x28);
    area.w = *(u16 *)(e + 0x2A);
    area.h = *(u16 *)(e + 0x2C);
    prim = (u8 *)D_8006A098;
    D_8006A098 = (u32)(prim + 0xC);
    D_80069FC8++;
    SetDrawArea(prim, (Rect *)((u8 *)D_8006A090 + 0x14));
    PRIM_LINK_AT(prim, 0);
    func_800108DC(1, (Rect *)(e + 0x26), (char *)BC + 0xB54);
    prim = (u8 *)D_8006A098;
    D_8006A098 = (u32)(prim + 0xC);
    D_80069FC8++;
    SetDrawArea(prim, &area);
    PRIM_LINK_AT(prim, 0);
    {
        u32 v = D_800D1BA4;

        D_800D1BA4 = 0;
        D_8006A08C = v;
    }
}

/* Draws list item `item` (x = a0, y = a1 as passed through) of the page `page` by the page mode: modes 0 and 3 are the
 * plain list lines (func_80013200); mode 1 / 2 show the selected record's detail view (func_800137FC) for the left /
 * right page, only when the item is selected (flags bit 2); mode 1 also drops the highlight bit 7 of the record. */
// 0x80013F1C
void func_80013F1C(u32 a0, u32 a1, u8 *item, u8 *page)
{
    u8 *rec = (u8 *)func_800BED5C(*(u16 *)(item + 0x14));

    switch (*(s16 *)(page + 0x20)) {
    case 0:
    case 3:
        func_80013200((u16 *)a0, a1, item, page);
        break;
    case 1:
        if (*(u16 *)item & 4) {
            func_80010264(2, *(u16 *)(item + 0x14));
            func_80010264(3, *(u16 *)(item + 0x14));
            func_800137FC(2, a0, a1, rec, *(u16 *)rec & 7, rec[6], rec[7] | ((rec[0xD] << 6) & 0x300), 0);
            rec[0xB] &= 0x7F;
        }
        break;
    case 2:
        if (*(u16 *)item & 4) {
            func_80010264(2, *(u16 *)(item + 0x14));
            func_80010264(3, *(u16 *)(item + 0x14));
            func_800137FC(3, a0, a1, rec, (*(u16 *)rec >> 6) & 7, rec[8], rec[9] | ((rec[0xD] << 4) & 0x300), 1);
        }
        break;
    default:
        break;
    }
}

/* Stores the data block `data` in the table of 256 sub picture slots at BC + 0x554, indexed by the number that follows
 * the first character of `name`. Returns 0. */
// 0x800140CC
int func_800140CC(u32 data, const char *name)
{
    u16 n = Core_NumStrToInt(name + 1);

    *(u32 *)((u8 *)BC + 0x554 + n * 4) = data;
    return 0;
}

/* Entry point 0 of the overlay: allocates the screen state (0x9418 bytes), loads the data of the disc version
 * (D_800D28C3) - the viewer overlay table, the picture tables (sub file "%d" of file 2), the models - and sets the
 * screen up: cursor limits, scroll values, texts, then draws the first state. `a0` is the id remembered in D_800D1BA8
 * when none was set. */
// 0x80014114
void func_80014114(u32 a0)
{
    u32 s2;
    u32 s3;
    AssetEntry *s4;
    u32 size;
    u8 *buf;
    int r;
    int i;
    u32 tbl;

    D_800159A0 = Memory_Alloc(0x9418);
    if (D_800159A0 == NULL) {
        CORE_FAIL(D_8001005C, 0xFD3);
    }
    BC->f04 = func_8002C59C();
    *(u32 *)BC = func_8004F854();
    BC->f06 = func_8003ABC4();
    s2 = D_800D28C3[0];
    func_8004DB24((Rect *)&BC->f4F8);
    s4 = &D_80061CB0[2];
    if ((u16)func_8004E4EC((Rect *)&BC->f4F8, 0x40, 0x40) == 0) {
        CORE_FAIL(D_8001005C, 0xFE9);
    }
    func_8004DB24((Rect *)&BC->f51C);
    if ((u16)func_8004E678(&BC->f51C) == 0) {
        CORE_FAIL(D_8001005C, 0xFF0);
    }
    tbl = func_8002DDAC(&D_80061CB0[84], 0x80017000);
    D_8001544C = (BcVtbl *)tbl;
    D_8001544C->fn00();
    BC->f4D4 = 0;
    for (i = 0; (u16)i < 0x100; i++) {
        *(u32 *)((u8 *)BC + 0x554 + (u16)i * 4) = 0;
    }
    if (func_8002CC0C((int)(u32)s4, (s8)(s2 + 0x31), (u32)((u8 *)BC + 0x8DD4)) != 0) {
        CORE_FAIL(D_8001005C, 0x1009);
    }
    s3 = (u16)s2;
    s2 = s3 + 0x31;
    sprintf(BC->text954, D_800101EC, s2);
    size = Mcd_GetSubFileSize((u32)s4, (u8 *)BC->text954);
    if (size == 0) {
        CORE_FAIL(D_8001005C, 0x1013);
    }
    buf = Memory_Alloc(size);
    if (buf == NULL) {
        CORE_FAIL(D_8001005C, 0x1016);
    }
    if (Asset_Setup_2(s4, buf, (u8 *)BC->text954) != 0) {
        CORE_FAIL(D_8001005C, 0x101B);
    }
    IFF_Setup(buf, (const IffChunkDef *)D_80015450, 0);
    sprintf(BC->text954, D_800101F4, s2);
    Models_Setup(2, (u8 *)BC->text954);
    if (!(D_80069D7C & 0x200)) {
        BC->buf20 = Memory_Alloc(D_80010020[s3]);
        if (BC->buf20 == NULL) {
            CORE_FAIL(D_8001005C, 0x102F);
        }
        D_800155D0 &= 0xFFFE;
    } else {
        BC->buf20 = NULL;
        D_8001560C = (u32)D_80015528;
        D_80015610 = 2;
    }
    func_80011100();
    func_8003EC80((u32)D_80015608);
    BC->f544 = 0x140;
    BC->f546 = 0xF0;
    BC->f548 = 0;
    BC->f54A = 0;
    BC->f54C = 0;
    BC->f540 = 0;
    BC->f542 = 0;
    BC->f4D8 = -1;
    BC->text_D54[0] = 0;
    BC->f0C = 0x36;
    BC->f0E = 0x12;
    BC->f0A = 0;
    BC->f4DA = 0;
    BC->f12 = 0;
    BC->f10 = 0;
    BC->f1E = 0;
    BC->f4DC = 0;
    BC->f550 = 0;
    BC->f4E0 = 0;
    BC->f1C = D_80082B46;
    func_80010734();
    if (D_800D1BA8 == 0xFF) {
        D_800D1BA8 = a0;
    }
    func_800107A4();
    func_8001076C();
    Asset_Setup(s4);
    func_8004209C(0x64);
}

/* Entry point 1 of the overlay (exit): releases everything that func_80014114 set up (the picture / model entries,
 * the two VRAM blocks, the state memory) and restores the previous module state `gen`. */
// 0x8001464C
void func_8001464C(void)
{
    u32 s2;

    func_800BFEDC();
    func_8003D748(1, 0x80, 0x80, 0x80);
    s2 = *(u32 *)BC;
    func_8002C6E0(BC->f04);
    func_8003ABDC(BC->f06);
    D_8001544C->fn04();
    *(u32 *)(D_8006232C + 8) = 0;
    Asset_Setup((AssetEntry *)D_8006232C);
    *(u32 *)(D_8006232C + 0x1C) = 0;
    Asset_Setup((AssetEntry *)(D_8006232C + 0x14));
    Asset_Setup(&D_80061CB0[3]);
    Asset_Setup(&D_80061CB0[4]);
    Asset_Setup(&D_80061CB0[5]);
    func_8004E60C(&BC->f4F8);
    func_8004E60C(&BC->f51C);
    Asset_Clean_Data(BC);
    func_8004F86C(s2);
}

/* Entry point 2 of the overlay (per frame update of the main screen): draws the menu, the clock (the in game time
 * as hours and minutes with a blinking colon) and the message line, handles the controller history counters
 * (f10: frames the same pad value was held, f12: frames without a press) and queues the pending message. */
// 0x8001474C
void func_8001474C(void)
{
    BC->f1B = 0;
    if (BC->f4DC != 0) {
        func_8003E5C4((u32)D_8001578C);
        func_8003ECF4(D_8001578C, -1, -1);
    } else {
        func_8003E814();
    }
    func_8003ECF4(NULL, -1, -1);
    if (func_8003EC9C() != (u32)D_800157DC) {
        int t;
        int colon = 0x3A;

        func_800C0530(0);
        func_8003D748(1, 0, 0, 0);
        t = D_800D28C4 + 0x13;
        if (!(D_800D28C6 & 1)) {
            colon = 0x20;
        }
        sprintf((char *)BC + 0xB54, D_800101FC, t - t / 24 * 24, colon, D_800D28C5);
        Text_Draw(1, 0x110, 0x14, (char *)BC + 0xB54);
        func_8003D748(1, 0x80, 0x80, 0x80);
        func_80010DB4();
        func_800C007C((D_800D28C2 == 0 || D_800D28AE < 0x21) ? 0x1F9 : 0x1FA, 0xF4, 0x34, 2);
        if (D_80082B46 != 0xFFFF) {
            BC->f12 = 0;
            if (D_80082B46 == BC->f1C) {
                BC->f10 = BC->f10 + 1;
            } else {
                BC->f10 = 0;
            }
        } else {
            BC->f12 = BC->f12 + 1;
        }
        BC->f1C = D_80082B46;
    }
    if ((s8)BC->f1B != (s8)BC->f1A) {
        BC->f1A = BC->f1B;
    }
    if (D_800159B2 != 0) {
        D_800159B0 = 1;
        D_8001661C = 0;
    }
}

// 0x800149DC
void func_800149DC(void)
{
    func_80032DDC(D_800D1BA8);
    D_800D1BA8 = 0xFF;
}

/* Starts the OVERLAY4 minigame table (loaded at 0x8001E000 through its own file entry D_8006232C), keeps its
 * function table in the screen state (BC + 0x9414), pushes the menu and runs the table's entry 0x40. */
// 0x80014A18
void func_80014A18(u32 a, u32 b)
{
    u32 tbl = func_8002DDAC((AssetEntry *)D_8006232C, 0x8001E000);

    *(u32 *)((u8 *)BC + 0x9414) = tbl;
    if (tbl != 0) {
        Menus_Push(a, b);
        func_8003ECA8(D_800157DC);
        ((void (**)(void))tbl)[0x40 / 4]();
    }
}

// 0x80014AAC
void func_80014AAC(void)
{
    ((void (**)(void))*(u32 *)((u8 *)BC + 0x9414))[0x48 / 4]();
}

// 0x80014AEC
void func_80014AEC(u32 a, u32 b)
{
    ((void (**)(void))*(u32 *)((u8 *)BC + 0x9414))[0x44 / 4]();
    Menus_Pop();
}

/* Shows the "line N" message for the current game slot f4DE (when it is set) at the message position. */
// 0x80014B48
void func_80014B48(void)
{
    char buf[0x40];
    s16 n = BC->f4DE;

    if (n != -1) {
        BC->f0C = 0x36;
        BC->f0E = 0x12;
        sprintf(buf, D_80071DEC, n + 1);
        func_80010EE0(buf, 1);
    }
}

/* Asks the driver (slot 0x28) for the message of result `a`: shows it as a timed line, and stops the pad history;
 * without a message it clears the line. */
// 0x80014BA4
void func_80014BA4(int a)
{
    char buf[0x80];

    if ((u16)D_8001544C->fn28(a, (u8 *)buf)) {
        BC->f0C = 0x36;
        BC->f0E = 0x22;
        func_80010EE0(buf, 0);
        D_80082B46 = 0xFFFF;
        BC->f0A = -1;
    } else {
        BC->f0C = 0x36;
        BC->f0E = 0x12;
        func_80010EE0(NULL, 0);
    }
}

// 0x80014C4C
void func_80014C4C(void)
{
    BC->f4DC = 0;
}

/* Runs the driver's action `a` (slot 0xC, with the work buffer f20) for the selected game slot; result 0x11 opens the
 * main menu; then shows its message. */
// 0x80014C5C
void func_80014C5C(u32 a)
{
    int r;

    func_80014B48();
    BC->f4E0 = 1;
    BC->f4D8 = -1;
    BC->f550 = 0;
    r = D_8001544C->fn0C((u16)a, BC->buf20);
    if (r == 0x11) {
        func_8003ECA8(D_80015608);
    }
    func_800434B4(0);
    func_80014BA4(r);
}

/* Per-frame handler of the confirm / choice page `page` (page->f20 = state: 1 = waiting for the first choice, 2 =
 * second choice, page->f22 = remembered record): draws the strip, finishes the choice (D_80015784 == 1 means it was
 * taken), and every 32nd frame polls the two controller slots (driver slot 0x1C) and updates the pad state flags
 * D_80015654 / D_80015670; with no controller it shows the message D_80071E24 and returns to the main menu. */
// 0x80014CE8
void func_80014CE8(u8 *page)
{
    u16 s1;
    u16 p0, p1;

    func_800C0530(7);
    func_800103B0(7);
    if (BC->f4DC == 0) {
        switch (*(s16 *)(page + 0x20)) {
        case 1:
            if (D_80015784 == 1) {
                func_80014BA4(D_8001544C->fn18((u16)BC->f4DE));
                func_80014C5C(*(u16 *)(page + 0x22));
                *(s16 *)(page + 0x20) = 0;
            } else {
                func_8003ECA8(D_80015608);
                *(s16 *)(page + 0x20) = 0;
            }
            break;
        case 2:
            if (D_80015784 == 1) {
                func_80014C5C(*(u16 *)(page + 0x22));
            }
            *(s16 *)(page + 0x20) = 0;
            break;
        default:
            break;
        }
    }
    s1 = 0;
    if ((*(u16 *)(page + 0x14) & 0x1F) == 0) {
        if (page != D_8001568C) {
            s1 = (u16)D_8001544C->fn1C(BC->f4DE) == 0;
        } else {
            p0 = D_8001544C->fn1C(0);
            p1 = D_8001544C->fn1C(1);
            if (p0 == 0 && p1 == 0) {
                BC->f0C = 0x36;
                BC->f0E = 0x22;
                func_80010EE0((char *)D_80071E24, 0);
                D_80082B46 = 0xFFFF;
                BC->f0A = -1;
                func_8003ECA8(D_80015608);
                BC->f4DC = 0;
            } else {
                if (p0 != 0) {
                    D_80015654 = (D_80015654 | 1) & 0xFFF7;
                } else {
                    D_80015654 = (D_80015654 & 0xFFFE) | 8;
                }
                if (p1 != 0) {
                    D_80015670 = (D_80015670 | 1) & 0xFFF7;
                } else {
                    D_80015670 = (D_80015670 & 0xFFFE) | 8;
                }
            }
        }
        if (s1) {
            func_80014BA4(1);
            func_8003ECA8(D_80015608);
            BC->f4DC = 0;
        }
    }
    func_8003EAAC(D_8001568C);
}

/* The item `item` of the page `page` was chosen: remembers it (page->f22), asks the driver (slots 0x20 / 0x24) whether
 * the slot is empty or full and enters the matching wait state (page->f20 = 1 / 2) with the controller released, else
 * runs the action directly. */
// 0x80014FBC
void func_80014FBC(u8 *item, u8 *page)
{
    *(u16 *)(page + 0x22) = *(u16 *)(item + 0x14);
    if ((u16)D_8001544C->fn20((u16)BC->f4DE) != 0) {
        if ((u16)D_8001544C->fn24(*(u16 *)(item + 0x14)) != 0) {
            *(s16 *)(page + 0x20) = 2;
            BC->f4DC = 1;
            D_80015772 = 0x4A;
            D_80015784 = 0;
            while (D_80082B46 != 0xFFFF) {
                VSync(0);
                func_80043C18();
            }
        } else {
            func_80014C5C(*(u16 *)(page + 0x22));
        }
    } else {
        *(s16 *)(page + 0x20) = 1;
        BC->f4DC = 1;
        D_80015772 = 0x4B;
        D_80015784 = 0;
        while (D_80082B46 != 0xFFFF) {
            VSync(0);
            func_80043C18();
        }
        func_80014BA4(0x10);
    }
}

/* A game slot item was selected: stores it (f4DE), shows its info line, and lets the driver (slots 0x1C / 0x14) check
 * and prepare it: failure clears the line, success opens the next menu (D_8001572C) or shows the result. */
// 0x80015148
void func_80015148(u8 *item)
{
    int r;

    BC->f4DE = *(u16 *)(item + 0x14);
    func_80014B48();
    if ((u16)D_8001544C->fn1C(*(s16 *)(item + 0x14)) == 0) {
        func_80010EE0(NULL, 0);
        return;
    }
    BC->f4E0 = 1;
    BC->f4D8 = -1;
    r = D_8001544C->fn14(*(u16 *)(item + 0x14), BC->buf20);
    if (r == 0 || r == 5) {
        func_8003ECA8(D_8001572C);
    } else {
        func_80014BA4(r);
        func_8003ECA8(D_80015608);
        func_800434B4(0);
    }
}

/* Polls the two controller slots through the driver table and, when one is connected, flags it in the pad state
 * words and opens the controller menu; without any it shows the message and goes back. */
// 0x80015250
void func_80015250(void)
{
    u16 p0 = D_8001544C->fn1C(0);
    u16 p1 = D_8001544C->fn1C(1);

    if (p0 != 0 || p1 != 0) {
        u16 v = D_80015654;

        if (p0 != 0) {
            v |= 1;
        }
        D_80015654 = v;
        v = D_80015670;
        if (p1 != 0) {
            v |= 1;
        }
        D_80015670 = v;
        BC->f4DE = (p0 == 0);
        func_80010EE0(NULL, 0);
        func_8003ECA8(D_8001568C);
    } else {
        func_800434B4(0);
        func_80014BA4(1);
    }
}

// 0x80015348
void func_80015348(void)
{
    func_8003ECA8(D_80015608);
}

/* Loads the menu data file D_8001020C into the work buffer once (f550 remembers it) and returns the buffer. */
// 0x80015370
u32 func_80015370(void)
{
    if (BC->f550 == 0) {
        int r;

        BC->f4E0 = 0;
        r = Asset_Setup_2(&D_80061CB0[48], BC->buf20, (u8 *)D_8001020C);
        if (r != 0) {
            CORE_FAIL(D_8001005C, 0x131E);
        }
        BC->f4E0 = 1;
        BC->f4D8 = -1;
        BC->f550 = (u32)BC->buf20;
        Asset_Setup(&D_80061CB0[48]);
    }
    return BC->f550;
}
