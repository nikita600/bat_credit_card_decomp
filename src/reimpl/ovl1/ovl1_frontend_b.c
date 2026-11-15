/* source/overlay1/frontend.c, second part (0x8008EBF0-): menu screens. */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns -fno-jump-tables -fno-tree-switch-conversion */
#include "ovl1.h"

// 0x8008E988
/* Front end shutdown: stop sound and music, close the device table, free the asset files and release the heap back to the saved mark. */
void func_8008E988(void)
{
    func_80044460();
    func_800433EC(0);
    func_8003B2AC(0xFE);
    func_8003ABDC(D_800974C2);
    func_80040100();
    if (D_800965E4 != 0) {
        D_800965E4->close();
        D_80062348 = 0;
        Asset_Setup((AssetEntry *)D_80062340);
    }
    func_8003D49C();
    func_8002DBF0();
    func_80041A7C();
    Asset_Setup(&D_80061CB0[0]);
    Asset_Setup(&D_80061CB0[1]);
    func_8002C6C0(D_80096EE8);
    func_8008E610();
    func_80050558();
    func_8004F86C(D_800974B0);
    func_8004F558();
}

// 0x8008EA78
/* Load the two sub files (a, b) of a front end asset file: allocate a buffer for each, read it, parse its IFF chunks and free the temporary data. */
void func_8008EA78(AssetEntry *entry, const u8 *subA, const u8 *subB)
{
    u32 size;
    void *buf;

    func_8003C87C(8, 0x100);
    size = Mcd_GetSubFileSize((u32)entry, subA);
    if (size != 0) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2(entry, buf, subA) != 0) {
            CORE_FAIL(D_8008CE88, 0x7CB);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_800242E0, 0);
        Asset_Clean_Data(buf);
    }
    size = Mcd_GetSubFileSize((u32)entry, subB);
    if (size != 0) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2(entry, buf, subB) != 0) {
            CORE_FAIL(D_8008CE88, 0x7DD);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_80062954, 0);
        Asset_Clean_Data(buf);
        Asset_Setup(entry);
    }
}

// 0x8008EBF0
/* Front end main loop: update the screen dispatcher and the current screen until a screen sets the exit state (D_80096574 == 0xE); waits 30 vblanks when func_8008EBE8 asks for it. */
void func_8008EBF0(void)
{
    D_80096574 = 0;
    D_80096456 = 0;
    do {
        func_8008EC80();
        if ((u16)func_8008EBE8() != 0) {
            VSync(0x1E);
        }
        D_80096EEC = 0x78;
        func_8008F244();
        func_8004F924();
    } while (D_80096574 != 0xE);
}

// 0x8008EC80
/* Front end screen dispatcher: counts idle frames (after ~900 idle frames it switches to the attract mode screens) and calls the update function of the current screen D_80096574 (0..15), or sets the next game state in D_8006A070. */
void func_8008EC80(void)
{
    func_80043C18();
    D_80096578++;
    if (D_80082B46[0] == 0xFFFF) {
        if ((s16)D_80096578 >= 0x385) {
            D_80096578 = 0;
            D_80069D80++;
            D_80096574 = ((D_80069D80 & 7) == 3 || (D_80069D80 & 7) == 7) ? 1 : 7;
        }
    } else {
        D_80096578 = 0;
    }
    if (D_80096456 == 2) {
        return;
    }
    switch (D_80096574) {
    case 0:
        func_80042C10(0x4000);
        break;
    case 1:
        D_8006A070 = 2;
        break;
    case 2:
        func_8008F7A8();
        break;
    case 3:
        func_8008FE0C();
        break;
    case 4:
        func_80090838();
        break;
    case 5:
        D_8006A070 = 6;
        break;
    case 6:
        D_8006A070 = 0x11;
        break;
    case 7:
        D_8006A070 = 0xC;
        D_80096EE4 = 0;
        D_80069D84 = D_8006A078;
        func_80044484(0);
        break;
    case 8:
        func_8008F87C();
        break;
    case 9:
        func_8008FB54();
        break;
    case 10:
        D_800963E4 = 0;
        func_8008F98C();
        break;
    case 11:
        func_80091810();
        break;
    case 12:
        func_80091794();
        break;
    case 13:
        func_80094734();
        break;
    case 14:
        func_80042D34();
        break;
    case 15:
        D_8006A070 = 0xD;
        break;
    default:
        CORE_FAIL(D_8008CE88, 0x926);
    }
}

// 0x8008F520
/* Fetch a text from the device (D_800965E4->info(a, buf)) and word-wrap it into the six 128 character lines of D_80096FB0: a space
 * starts a new line when the current one is already 14 or more characters long, a literal "\n" (backslash + n) or a newline
 * character ends the line. Returns 2 when the device gave nothing, otherwise 0xC. */
int func_8008F520(int a)
{
    char buf[0x88];
    char *src;
    char *line;
    int col, row, i;

    for (row = 0; row < 6; row++) {
        for (i = 0x7F; i >= 0; i--) {
            D_80096FB0[row * 0x80 + i] = 0;
        }
    }
    if ((u16)D_800965E4->info(a, buf) == 0) {
        return 2;
    }
    src = buf;
    col = 0;
    row = 0;
    if (*src != 0) {
        line = D_80096FB0;
        do {
            if (*src == ' ') {
                if (strlen(line) >= 0xE) {
                    line += 0x80;
                    row++;
                    col = 0;
                }
            }
            if (*src == '\\' && src[1] == 'n') {
                line += 0x80;
                row++;
                col = 0;
                src++;
            } else if (*src == '\n') {
                line += 0x80;
                row++;
                col = 0;
            } else {
                line[col] = *src;
                col++;
            }
            if (row >= 6) {
                break;
            }
            src++;
        } while (*src != 0);
    }
    return 0xC;
}

// 0x8008F688
/* Move the menu selection D_80096EEA with the two direction buttons (masks D_80082B84 = previous, D_80082B86 = next) while the screen
 * is in state 0..2: plays sound 0x56 and wraps between `lo` and `hi`. */
void func_8008F688(int lo, int hi)
{
    if (D_80096456 < 2 || (s16)D_80096456 == 2) {
        if ((D_80082B84 & D_80082B48[0]) == 0) {
            func_8004209C(0x56);
            D_80096EEA--;
            if ((s16)D_80096EEA < (s16)lo) {
                D_80096EEA = hi;
            }
        }
        if ((D_80082B86 & D_80082B48[0]) == 0) {
            func_8004209C(0x56);
            D_80096EEA++;
            if ((s16)hi < (s16)D_80096EEA) {
                D_80096EEA = lo;
            }
        }
    }
}

// 0x80090318
/* Debug cursor: a button toggles the cursor on / off (D_800966CC); while on, the d-pad moves it over the 320 x 240 screen
 * (D_800966C8 = x, D_800966CA = y, wrapping at the edges; step 0x10 / 8 / 1 depending on the held modifier buttons) and two more
 * buttons change the value D_800966CE by an accelerating step (D_800966D0 doubles every 16th repeat, reset to 1 on release). */
void func_80090318(void)
{
    int step;

    if ((D_80082C60 & D_80082C2C) == 0) {
        D_800966CC = (D_800966CC == 0);
    }
    if (D_800966CC == 0) {
        return;
    }
    if ((D_80082C64 & D_80082C2A) == 0) {
        step = 0x10;
    } else if ((D_80082C66 & D_80082C2A) != 0) {
        step = 1;
    } else {
        step = 8;
    }
    if ((D_80082C6C & D_80082C2A) == 0) {
        D_800966C8 -= step;
        if ((s16)D_800966C8 < 0) {
            D_800966C8 = 0x13F;
        }
    } else if ((D_80082C6E & D_80082C2A) == 0) {
        D_800966C8 += step;
        if ((s16)D_800966C8 >= 0x140) {
            D_800966C8 = 0;
        }
    }
    if ((D_80082C68 & D_80082C2A) == 0) {
        D_800966CA -= step;
        if ((s16)D_800966CA < 0) {
            D_800966CA = 0xEF;
        }
    } else if ((D_80082C6A & D_80082C2A) == 0) {
        D_800966CA += step;
        if ((s16)D_800966CA >= 0xF0) {
            D_800966CA = 1;
        }
    }
    if ((D_80082C5A & D_80082C2A) == 0) {
        u16 old = D_800966D0;
        D_800966CE += old;
        D_800966D2++;
        if ((D_800966D2 & 0xF) == 0xF) {
            D_800966D0 = old * 2;
        }
    } else if ((D_80082C5E & D_80082C2A) == 0) {
        u16 old = D_800966D0;
        D_800966CE -= old;
        D_800966D2++;
        if ((D_800966D2 & 0xF) == 0xF) {
            D_800966D0 = old * 2;
        }
    } else {
        D_800966D0 = 1;
        D_800966D2 = 0;
    }
}

// 0x800905BC
/* Draw the debug cursor (see func_80090318) while it is enabled: a red / grey gouraud crosshair of two 8 pixel lines at (D_800966C8,
 * D_800966CA) linked into the first ordering table slot, plus the text with x, y and the value D_800966CE at (16, 16). */
void func_800905BC(void)
{
    char buf[0x40];
    LineG3 *p;
    u16 x, y;

    if (D_800966CC == 0) {
        return;
    }
    y = D_800966CA;
    PRIM_TAKE(p, LineG3);
    x = D_800966C8;
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->y0 = y - 4;
    p->y1 = y;
    p->y2 = y + 4;
    p->x0 = x;
    p->x1 = x;
    p->x2 = x;
    SetLineG3(p);
    OVL1_PRIM_LINK_AT(p, 0);
    PRIM_TAKE(p, LineG3);
    *(u32 *)&p->r0 = 0xAAAAAA;
    *(u32 *)&p->r1 = 0xFF0000;
    *(u32 *)&p->r2 = 0xAAAAAA;
    p->x0 = x - 4;
    p->y0 = y;
    p->x1 = x;
    p->y1 = y;
    p->x2 = x + 4;
    SetLineG3(p);
    p->y2 = y;
    OVL1_PRIM_LINK_AT(p, 0);
    sprintf(buf, D_8008CF90, (s16)x, (s16)y, (s16)D_800966CE);
    Text_Draw(1, 0x10, 0x10, buf);
}

// 0x800907A0
/* Reset the menu cursor state (D_80096EE0 = 1, D_80096EE6 = 0) and remember the saved selection D_8006A078. */
void func_800907A0(void)
{
    D_80096EE6 = 0;
    D_80096EE0 = 1;
    D_80096EE4 = D_8006A078;
}

// 0x800907CC
/* Decode the controller d-pad into a direction: 1 = up, 2 = left, 3 = right, 4 = down, 0 = none. */
int func_800907CC(void)
{
    switch (~D_80082B46[0] & 0xF00) {
    case 0x200:
        return 4;
    case 0x100:
        return 2;
    case 0x400:
        return 1;
    case 0x800:
        return 3;
    default:
        return 0;
    }
}

// 0x800913F4
/* Draw the scroll bar marker: map the position `pos` between D_800966CE and 0xCE4 onto the bar (ONE based fraction) and draw the
 * marker sprite of texture page 8 at x = 0x62 (func_800932D8). */
void func_800913F4(int pos)
{
    int base = (s16)D_800966CE;
    int frac = (s16)((((s16)pos - base) << 12) / (0xCE4 - base));
    int y = ((frac * 39) >> 11) - 0x30;
    PolyFT4 *prim;
    u8 *tex = Texture_GetUnkOffset(8);

    func_800932D8(&prim, 0x62, y, tex + 0x110, D_80069DEC, D_80096454);
}

// 0x80091794
/* Leave the current screen (func_80093054 with state 2) as soon as any of the three 'back' buttons (masks D_80082B8E, D_80082B7C,
 * D_80082B7E) is pressed. */
void func_80091794(void)
{
    u16 pad = D_80082B48[0];
    if ((D_80082B8E & pad) == 0 || (D_80082B7C & D_80082B48[0]) == 0 || (D_80082B7E & D_80082B48[0]) == 0) {
        func_80093054(2);
    }
}

// 0x80091810
/* Input handling of the carousel screen: in states 1..3 the two shoulder-type buttons (masks D_80082B88 / D_80082B8A) start turning
 * the carousel (state 1 / 2, click sound 0x56); in state 3 (idle) the 'back' button (D_80082B7C) leaves with state 5, and the
 * 'select' buttons (D_80082B7E / D_80082B8E) confirm the front item: sound 0x56, state 5, func_8002CD80 with the item number and
 * func_80042C10(0x4000). */
void func_80091810(void)
{
    int state = D_80096460;

    D_80096578 = 0;
    if (state < 4 && state != 0) {
        if ((D_80082B88 & D_80082B48[0]) == 0) {
            D_80096460 = 1;
            func_8004209C(0x56);
        }
        if ((D_80082B8A & D_80082B48[0]) == 0) {
            D_80096460 = 2;
            func_8004209C(0x56);
        }
    }
    if (D_80096460 != 3) {
        return;
    }
    if ((D_80082B7C & D_80082B48[0]) == 0) {
        D_80096460 = 5;
        return;
    }
    if ((D_80082B7E & D_80082B48[0]) != 0 && (D_80082B8E & D_80082B48[0]) != 0) {
        return;
    }
    func_8004209C(0x56);
    D_80096460 = 5;
    func_8002CD80((u16)D_80096968[(s16)D_8009645C]);
    func_80042C10(0x4000);
}

// 0x8009196C
/* Frame end of the front end: draw the sprite layer (func_8008EEDC), wait for the GPU and the vblank, show the finished buffer
 * (PutDispEnv / PutDrawEnv), swap the two display buffers, send the ordering tables of the buffer that was just finished to the GPU
 * and clear the tables of the new drawing buffer, then point the primitive allocator (D_8006A08C / 98 / 9C) at its main table. */
void func_8009196C(void)
{
    int i;
    OtBuf *ob;

    func_8008EEDC();
    DrawSync(0);
    VSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(D_8006A090);
    PutDrawEnv(&D_8006A090->clipX);
    D_8006A090 = D_8006A090->next;
    D_8006A0A0 = D_8006A0A0->next;
    for (i = 0; i < 8; i++) {
        ob = (OtBuf *)D_8006A090->slots[i];
        if (ob != 0) {
            DrawOTag(ob->ot + ob->length - 1);
        }
        ob = (OtBuf *)D_8006A0A0->slots[i];
        if (ob != 0) {
            ClearOTagR(ob->ot, ob->length);
            ob->f0C = ob->f08;
        }
    }
    ob = (OtBuf *)D_8006A0A0->slots[4];
    D_8006A098 = ob->f0C;
    D_8006A08C = (u32)ob->ot;
    D_8006A094 = 4;
    D_8006A09C = ob->f10;
}

// 0x8009235C
/* Move menu entry i one step towards its resting place: slide f06 to 0 in steps of 10, grow f0A by a quarter of the spacing until it
 * reaches the spacing, then spin f10 away (+-0x100 depending on the entry parity, with a click sound when it wraps). Returns 1 when
 * the entry is at rest, 0 while it still moves. */
int func_8009235C(int i)
{
    Ovl1Cursor *cur = &D_80096EF0[i];
    int rest = 1;

    if (cur->f06 > 0) {
        cur->f06 = cur->f06 - 10;
        rest = 0;
    } else if (cur->f06 < 0) {
        cur->f06 = cur->f06 + 10;
        rest = 0;
    }
    cur = &D_80096EF0[i];
    if (cur->f0A < D_80096454) {
        cur->f0A = cur->f0A + D_80096454 / 4;
        return 0;
    }
    if ((u16)(cur->f10 - 1) < 0xFF || (s16)cur->f10 >= 0xF01) {
        cur->f10 = 0;
        func_8004209C(0x58);
    }
    cur = &D_80096EF0[i];
    if (cur->f10 != 0) {
        cur->f10 = (i & 1) ? cur->f10 + 0x100 : cur->f10 - 0x100;
        rest = 0;
    }
    return rest;
}

// 0x80092710
/* Advance the rotation angle of menu entry i by 1/16 turn; returns non-zero while it is in the upper half-turn window (0xB01..0xCFF). */
int func_80092710(int i)
{
    D_80096EF0[i].angle += ONE / 16;
    return (u32)((D_80096EF0[i].angle & 0xFFF) - 0xB01) < 0x1FF;
}

// 0x80092748
/* Step the rotation of menu entry i: when it reaches the 0x701..0x8FF window snap it to 0x800, play sound 0x58 and return 1; otherwise advance by 1/16 turn and return 0. */
int func_80092748(int i)
{
    u16 a = D_80096EF0[i].angle;
    if ((u32)((a & 0xFFF) - 0x701) < 0x1FF) {
        D_80096EF0[i].angle = 0x800;
        func_8004209C(0x58);
        return 1;
    }
    D_80096EF0[i].angle = a + ONE / 16;
    return 0;
}

// 0x800927C4
/* Advance the frame tick counter by 2, flush the sound queue and update the screen timer. */
void func_800927C4(void)
{
    D_8008289C[0] += 2;
    func_8003EE5C();
    func_80041630();
}

// 0x80092CF0
/* Attach the pending text D_800974BC to the current menu entry (D_80096EEA): store the pointer and its length, set the entry angle
 * to 0x400, clear the pending text and play sound 0x58. Fatal error when no text is pending. */
void func_80092CF0(void)
{
    char *text;
    int len = 0;

    D_80096EF0[D_80096EEA].angle = 0x400;
    if (D_800974BC == 0) {
        CORE_FAIL(D_8008CE88, 0x1272);
    }
    text = D_800974BC;
    D_80096EF0[D_80096EEA].text = text;
    if (*text != 0) {
        while (*++text != 0) {
            len++;
        }
        len++;
    }
    D_80096EF0[D_80096EEA].len = len;
    D_800974BC = 0;
    func_8004209C(0x58);
}

// 0x80093020
/* Mark the screen as entered (D_80096ECC = 1), run func_8009196C and advance the tick counter (func_800927C4). */
void func_80093020(void)
{
    D_80096ECC = 1;
    func_8009196C();
    func_800927C4();
}

// 0x80093054
/* Open a sub menu: store the selection a, play sound 0x59 and switch the screen state D_80096456 to 2. */
void func_80093054(int a)
{
    D_800974B8 = a;
    func_8004209C(0x59);
    D_80096456 = 2;
}

// 0x80093088
/* Build the menu of screen `screen`: find its entry in the screen table D_80096404 (an unknown id just clears D_80096456 and returns), then
 * for every item create the cursor record D_80096EF0[i] (text pointer, text length, start position and angle), the text coming from the
 * language table D_80071DB8, from D_80096BB0 or, for ids 0..6 with bit 15 set, from the device (D_800965E4->getText). */
void func_80093088(int screen)
{
    int idx, i;
    Ovl1Screen *e;
    Ovl1Cursor *cur;

    for (idx = 0; idx < 5; idx++) {
        if (D_80096404[idx].id == screen) {
            break;
        }
    }
    D_80096574 = screen;
    if (idx >= 5) {
        D_80096456 = 0;
        return;
    }
    e = &D_80096404[idx];
    D_80096456 = 1;
    D_80096EEA = 0;
    D_80096454 = e->spacing;
    for (i = 0; i < (s16)e->count; i++) {
        u16 id = D_80096404[idx].items[i];
        char *text;
        int len = 0;

        cur = &D_80096EF0[i];
        if (id & 0x8000) {
            id &= 0x7FFF;
            if (id < 7) {
                cur->text = D_800965E4->getText(id);
            } else {
                cur->text = (char *)D_80096BB0 + id * 0x80;
            }
        } else {
            cur->text = (char *)D_80071DB8[id];
        }
        text = cur->text;
        if (*text != 0) {
            while (*++text != 0) {
                len++;
            }
            len++;
        }
        cur->len = len;
        cur->f16 = 0;
        cur->f06 = 0x50 + 0x28 * i;
        if ((i & 1) == 0) {
            cur->f06 = -(0x50 + 0x28 * i);
        }
        cur->angle = 0x800;
        cur->f08 = D_80096404[idx].xbase + 0x3C * i;
        cur->f0A = -(D_80096454 * (i + 1));
        cur->f10 = (i & 1) ? 0xC20 : 0x3E0;
        cur->f12 = 0;
    }
}

// 0x800932D8
/* Draw a flat textured sprite (POLY_FT4, code 0x2C): take a primitive from the buffer, fill the quad at (x, y) with the size of the texture
 * rectangle `tex` (u0, v0 at 0/1, u1 at 4, v1 at 9, clut at 2, tpage at 6), tint `rgb`, link it into the ordering table at depth / 32
 * (no bounds check on the low side) and store the primitive pointer in *out. Returns `out`. */
PolyFT4 **func_800932D8(PolyFT4 **out, int x, int y, const u8 *tex, const u8 *rgb, int depth)
{
    PolyFT4 *p;
    int w = (u8)(tex[4] - tex[0] + 1);
    int h = (u8)(tex[9] - tex[1] + 1);
    int slot;

    PRIM_TAKE(p, PolyFT4);
    p->u0 = tex[0];
    p->v0 = tex[1];
    p->u1 = tex[0] + (tex[4] - tex[0] + 1);
    p->v1 = tex[1];
    p->u2 = tex[0];
    p->v2 = tex[1] + (tex[9] - tex[1] + 1);
    p->u3 = tex[0] + (tex[4] - tex[0] + 1);
    p->v3 = tex[1] + (tex[9] - tex[1] + 1);
    p->clut = *(u16 *)(tex + 2);
    p->x0 = x;
    p->y0 = y;
    p->x1 = x + w;
    p->y1 = y;
    p->tpage = *(u16 *)(tex + 6);
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->r = rgb[0];
    p->g = rgb[1];
    p->b = rgb[2];
    p->len = 9;
    p->code = 0x2C;
    slot = (s16)depth / 32;
    if (slot >= 0x400) {
        slot = 0x3FF;
    }
    OVL1_PRIM_LINK_AT(p, slot);
    *out = p;
    return out;
}
