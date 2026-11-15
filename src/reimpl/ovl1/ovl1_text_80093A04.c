/* OVERLAY1.OVL 0x80093A04-0x80094E28: front end helpers (value tables, menu animation, texts). */
/* cflags: -fno-inline -fno-ipa-pure-const -fno-tree-loop-distribute-patterns */
#include "ovl1.h"

// 0x80093878
/* Search the palette cache D_800974C8 for the CLUT id; returns its row index or 0xFF when it is not cached. */
u8 func_80093878(u16 clut)
{
    u8 i;
    for (i = 0; i < D_80096464; i++) {
        if (D_800974C8[i * 257] == clut) {
            return i;
        }
    }
    return 0xFF;
}

// 0x800938E0
/* Return the cache row of a CLUT id; when it is not cached yet, store its id and the 256 colours of `pal` in a new row (fatal error when all 4 rows are used). */
u8 func_800938E0(u16 clut, u16 *pal)
{
    u8 idx = func_80093878(clut);
    u16 i;
    if (idx == 0xFF) {
        if (D_80096464 >= 4) {
            CORE_FAIL(D_8008CE88, 0x143F);
        }
        D_800974C8[D_80096464 * 257] = clut;
        for (i = 0; i < 256; i++) {
            D_800974C8[D_80096464 * 257 + 1 + i] = pal[i];
        }
        idx = D_80096464;
        D_80096464++;
    }
    return idx;
}

// 0x80093A04
/* Re-upload every used palette of texture set `set` to VRAM, passing each colour through func_8003D514 (colour adjustment, e.g. fade / tint). */
void func_80093A04(int set)
{
    TexSlot *ts = &D_8007D498[set];
    u8 n;
    for (n = 0; n < 14; n++) {
        u8 *e = ts->entriesB[n];
        Rect *r = (Rect *)e;
        if (*(s32 *)(e + 0x20) != 6) {
            u16 *row;
            s16 k;
            StoreImage(r, D_800972B0);
            DrawSync(0);
            row = &D_800974C8[(func_800938E0(GetClut(r->x, r->y), D_800972B0) & 0xFF) * 257];
            for (k = 0; k < 256; k++) {
                D_800972B0[k] = row[k + 1];
                func_8003D514(&D_800972B0[k]);
            }
            LoadImage(r, D_800972B0);
            DrawSync(0);
        }
    }
}

// 0x80093B68
/* Reset the item order table D_80096968 (7 entries) and count the enabled items (mask 0x20 -> item 5) into D_80096458. */
void func_80093B68(void)
{
    int i;
    for (i = 6; i >= 0; i--) {
        D_80096968[i] = 1;
    }
    D_80096458 = 0;
    for (i = 0; i < 7; i++) {
        if ((0x20 >> i) & 1) {
            D_80096968[D_80096458++] = i;
        }
    }
}

// 0x80093BEC
/* Return the text pointer (D_80071DB8 table) of menu item i, translated through the local item order table D_8008D024. */
u32 func_80093BEC(u16 i)
{
    u16 tab[7];
    tab[0] = D_8008D024[0];
    tab[1] = D_8008D024[1];
    tab[2] = D_8008D024[2];
    tab[3] = D_8008D024[3];
    tab[4] = D_8008D024[4];
    tab[5] = D_8008D024[5];
    tab[6] = D_8008D024[6];
    return D_80071DB8[tab[i]];
}

// 0x80093C64
/* Return the icon / model id of menu item i from the local table D_8008D034. */
u16 func_80093C64(u16 i)
{
    u16 tab[7];
    tab[0] = D_8008D034[0];
    tab[1] = D_8008D034[1];
    tab[2] = D_8008D034[2];
    tab[3] = D_8008D034[3];
    tab[4] = D_8008D034[4];
    tab[5] = D_8008D034[5];
    tab[6] = D_8008D034[6];
    return tab[i];
}

// 0x80093CC8
/* Draw one 3D menu item: build the rotation matrix and the shading colours from its position (a0), draw the model, and for the selected item (flag, state 3) remember it and print its name centred at y = 0xC0. */
void func_80093CC8(int a0, u16 a1, int a2, int a3, int unused, u16 ang, u16 flag)
{
    u8 col[3];          /* 0x78 */
    u8 colA[3], colB[3];
    s32 vecA[3], vecB[3], vecC[3];
    u16 rot[4];
    Matrix mat;
    Rect box;
    int pos = (s16)a0;
    int s;

    rot[0] = D_8008D044[0];
    rot[1] = D_8008D044[1];
    rot[2] = D_8008D044[2];
    rot[3] = D_8008D044[3];
    if (flag != 0) {
        col[0] = 0x96;
        col[1] = 0x96;
        col[2] = 0x96;
    } else {
        colA[0] = colA[1] = colA[2] = 0x50;
        colB[0] = colB[1] = colB[2] = 0x14;
        LoadAverageCol(colA, colB, ONE - pos, pos, col);
    }
    vecA[0] = vecA[1] = vecA[2] = 0x2AA;
    vecB[0] = vecB[1] = vecB[2] = 0x200;
    LoadAverage12(vecA, vecB, ONE - pos, pos, vecC);
    rot[1] = ang;
    mat.t[0] = 0;
    mat.t[1] = 0;
    mat.t[2] = pos / 16 + 0x100;
    func_8002E494(rot, &mat);
    ScaleMatrixL(&mat, vecC);
    func_8003B5C0((s16)a2, (s16)a3, func_80093C64(a1), &mat, col, 0x40);
    if (flag != 0 && D_80096460 == 3) {
        u32 str;
        for (s = 0; s < 7; s++) {
            if (D_80096968[s] == a1) {
                D_8009645C = s;
            }
        }
        str = func_80093BEC(a1);
        func_8003DD44(0xFF, (void *)str, &box);
        Text_Draw(0xFF, (s16)(0xA0 - box.w / 2), 0xC0, (void *)str);
    }
}

// 0x80093F18
/* Place menu item `a1` on the rotating carousel: compute its angle from the scroll offset a2 and the item spacing, derive screen x / y with the sine table, then draw it (func_80093CC8). */
void func_80093F18(int unused, u16 a1, int a2, int a3)
{
    int t2, per, t3, ang, sn, cs, x, y;
    s16 p2 = a2;

    D_800966F2 = (D_800966F2 + 6) & 0xFFF;
    t2 = D_800966F2;
    per = ONE / D_80096458;
    t3 = p2 / 256;
    ang = (((per * t3) & 0xFFF) + (per * (a2 & 0xFF)) / 256) & 0xFFF;
    ang = ONE - ang;
    sn = D_80062C50[ang & 0xFFF];
    cs = D_80062C50[((s16)ang + ANGLE_QUARTER) & 0xFFF];
    x = ONE - (cs + ONE) / 2;
    y = (cs * 30) / ONE + (s16)a3;
    func_80093CC8((s16)x, a1, 0xA0 + (sn * 120) / ONE, (s16)y, 0, t2, t3 == 0);
}

// 0x80094080
/* Carousel scrolling: from the current scroll position a0 and the requested step a1 find the item that will be at the front and return the (negated) distance to snap to; stores the new front item in D_8009645C. */
s16 func_80094080(int a0, int a1)
{
    int step = ONE / D_80096458;
    int q0 = (s16)a0 / step;
    int r0 = (s16)a0 % step;
    int ang = (a0 + a1) & 0xFFF;
    int q1 = ang / step;
    int r1 = ang % step;
    int s0, s1, s5, v, pick;

    if (r0 == 0) {
        return -ang;
    }
    if (r1 == 0) {
        pick = ((s16)q1 < D_80096458) ? q1 : 0;
        D_8009645C = pick;
        return ang;
    }
    s0 = (s16)q0;
    if (s0 == (s16)q1) {
        return -ang;
    }
    if (func_8002E3EC(ang, (s16)(s0 * step)) < 0) {
        s5 = -func_8002E3EC(ang, (s16)(s0 * (ONE / D_80096458)));
    } else {
        s5 = func_8002E3EC(ang, (s16)(s0 * (ONE / D_80096458)));
    }
    s1 = (s16)q1;
    if (func_8002E3EC(ang, (s16)(s1 * (ONE / D_80096458))) < 0) {
        v = -func_8002E3EC(ang, (s16)(s1 * (ONE / D_80096458)));
    } else {
        v = func_8002E3EC(ang, (s16)(s1 * (ONE / D_80096458)));
    }
    pick = ((s16)s5 < (s16)v) ? q0 : q1;
    D_8009645C = pick;
    return (s16)pick * (ONE / D_80096458);
}

// 0x80094440
/* Move the carousel one animation step (direction D_80096460: 1 = right, 2 = left, +-0x10 per frame) and wrap the position; switches to state 3 when an item boundary is reached. */
s16 func_80094440(int a)
{
    int d;
    if (D_80096460 == 1) {
        d = 0x10;
    } else if (D_80096460 == 2) {
        d = -0x10;
    } else {
        d = 0;
    }
    D_800966F0 = d;
    a += d;
    if ((s16)a < 0) {
        a += D_80096458 << 8;
    }
    if ((s16)a >= (D_80096458 << 8)) {
        a -= D_80096458 << 8;
    }
    if ((a & 0xFF) == 0) {
        D_80096460 = 3;
    }
    return a;
}

// 0x800944DC
/* Carousel state machine: state 0 picks the start item, 4 = slide in, 5 = slide out, 1/2 = turning; then draws every item. */
void func_800944DC(void)
{
    u16 i = 0;
    int s0;

    if (D_80096460 == 0) {
        u16 r = func_8002CD74();
        if (D_80096458 > 0) {
            do {
                if (r == D_80096968[i]) {
                    D_800966F4 = (D_80096458 - i) << 8;
                }
                i++;
            } while (i < D_80096458);
        }
        D_800966F6 = -0x32;
        D_80096460 = 4;
    }
    if (D_80096460 == 4) {
        if (D_800966F6 + 0xB < 0xA0) {
            D_800966F6 = D_800966F6 + 0xB;
        } else {
            D_8009645C = 0;
            D_800966F6 = 0xA0;
            D_80096460 = 3;
        }
    } else if (D_80096460 == 5) {
        if (D_800966F6 + 0xB < 0x136) {
            D_800966F6 = D_800966F6 + 0xB;
        } else {
            D_80096574 = 0xD;
            D_80096460 = 0;
        }
    } else if (D_80096460 == 1 || D_80096460 == 2) {
        D_800966F4 = func_80094440(D_800966F4);
    }
    i = 0;
    s0 = D_800966F4;
    if (D_80096458 > 0) {
        do {
            s0 = s0 % (D_80096458 << 8);
            func_80093F18(0, D_80096968[i], (s16)s0, D_800966F6);
            i++;
            s0 += 0x100;
        } while (i < D_80096458);
    }
}

// 0x80094734
/* If no button of the mask is pressed: play sound 0x56, enter the memory card screen and set the 'card screen active' flags. */
void func_80094734(void)
{
    if ((D_80082B8E & D_80082B48[0]) == 0) {
        func_8004209C(0x56);
        func_80093088(2);
        D_80096ED0 = 1;
        D_80069D86 = 1;
    }
}

// 0x80094794
/* Print the status text of one memory card slot at line x (no card, not formatted, ... depending on the result code `a3`). */
void func_80094794(int x, u16 kind, int a2, int a3)
{
    char buf[0x68];
    if (kind == 0) {
        sprintf(buf, D_80071F84, a2, a3);
    } else if (a3 & 0x8000) {
        sprintf(buf, D_80071F8C, a2, a3);
    } else if ((u16)a3 == 0) {
        sprintf(buf, D_80071F80, a2, 0);
    } else if ((u16)a3 == 1) {
        sprintf(buf, D_80071F7C, a2, 1);
    } else {
        sprintf(buf, D_80071F78, a2, (u16)a3);
    }
    func_8004B3E4((s16)x, buf);
}

// 0x80094854
/* Memory card status screen: poll both ports, read their results, leave to the error screen on a card error, otherwise print the status of both slots and the screen labels. */
void func_80094854(void)
{
    char buf[0x90];
    u16 s0, s1;

    if (D_80069D86 == 0) {
        if (D_80096700 != 0) {
            D_8009695C[0] = 0;
            D_8009695C[1] = 0;
            D_800963E0 = 0;
            D_800963E0 = (u16)D_800965E4->status(0) != 0;
            s1 = D_800963E0;
            D_800963E0 = ((u16)D_800965E4->status(1) != 0) ? (s1 | 2) : s1;
            func_8002C504();
            D_800966F8 = (u16)D_800965E4->read(0, D_80071DB8[0]);
            D_800966FC = (u16)D_800965E4->read(1, D_80071DB8[0]);
            func_8002C490();
            if ((D_800963E0 & 1) && (D_800966F8 >= 2 || (D_800966F8 & 0x8000))) {
                D_80069D86 = 1;
                func_80093088(2);
                return;
            }
            if ((D_800963E0 & 2) && (D_800966FC >= 2 || (D_800966FC & 0x8000))) {
                D_80069D86 = 1;
                func_80093088(2);
                return;
            }
            D_80096700 = 0;
        }
        D_80096ED0 = 0;
        D_80096578 = 0;
        s0 = D_800963E0;
        func_8008E0F8(1);
        if (((D_800963E0 ^ s0) & 1) != 0) {
            D_8009695C[0] = 10;
        }
        if (((D_800963E0 ^ s0) & 2) != 0) {
            D_8009695C[1] = 10;
        }
        if (D_8009695C[0] == 1) {
            func_8002C504();
            D_800966F8 = (u16)D_800965E4->read(0, D_80071DB8[0]);
            func_8002C490();
        }
        if (D_8009695C[1] == 1) {
            func_8002C504();
            D_800966FC = (u16)D_800965E4->read(1, D_80071DB8[0]);
            func_8002C490();
        }
        if (D_8009695C[0] > 0) {
            D_8009695C[0]--;
        }
        if (D_8009695C[1] > 0) {
            D_8009695C[1]--;
        }
        if (D_8009695C[0] == 0) {
            func_80094794(0x91, D_800963E0 & 1, (int)D_80071DE4, (u16)D_800966F8);
        } else {
            sprintf(buf, D_80071DEC, 1);
            func_8004B3E4(0x91, buf);
        }
        if (D_8009695C[1] == 0) {
            func_80094794(0x9B, (D_800963E0 >> 1) & 1, (int)D_80071DE8, (u16)D_800966FC);
        } else {
            sprintf(buf, D_80071DEC, 2);
            func_8004B3E4(0x9B, buf);
        }
        func_8004B3E4(0x55, D_80071F64);
        func_8004B3E4(0x64, D_80071F68);
        func_8004B3E4(0x6E, D_80071F6C);
        func_8004B3E4(0x78, D_80071F70);
        func_8004B3E4(0x82, D_80071F74);
        func_8004B3E4(0xC3, D_80071F88);
    } else {
        func_80093088(2);
    }
}

// 0x80094C54
/* Movie abort callback: returns 1 and requests game state 14 as soon as a button of the mask is pressed. */
s16 func_80094C54(void)
{
    func_80043C18();
    if ((D_80082B8E & D_80082B48[0]) == 0) {
        D_8006A070 = 0xE;
        return 1;
    }
    return 0;
}

// 0x80094CA8
/* Play the movie `a` with the standard 480 x 256 target rectangle and abort callback func_80094C54. */
void func_80094CA8(void *movie, int timeout)
{
    Rect r[2];
    r[0].x = 0;
    r[0].y = 0;
    r[0].w = 0x1E0;
    r[0].h = 256;
    r[1].x = 0;
    r[1].y = 256;
    r[1].w = 0x1E0;
    r[1].h = 256;
    func_8004C4C8(func_80094C54, (MovieDesc *)movie, &r[0], &r[0], timeout);
}

// 0x80094D08
/* Play a movie at the top of the screen with a temporary 320 x 256 VRAM area: allocate the area (fatal error when it does not fit),
 * play the movie `movie` with the standard abort callback (func_80094C54), the source rectangle being the allocated area and the
 * target the current display buffer's view, then release the area. `timeout` is passed through. */
void func_80094D08(void *movie, int timeout)
{
    u8 entry[0x28];
    Rect src, dst;
    int buf = func_8004C5B0();

    func_8004DB24((Rect *)entry);
    if ((u16)func_8004E544(entry, 0x140, 0x100) == 0) {
        CORE_FAIL(D_8008D618, 0x183);
    }
    src.x = ((Rect *)entry)->x;
    src.y = ((Rect *)entry)->y;
    src.w = 0x140;
    src.h = 0x100;
    dst.x = D_80072078[(s16)buf].view.x;
    dst.y = D_80072078[(s16)buf].view.y;
    dst.w = 0x140;
    dst.h = 0x100;
    func_8004C4C8(func_80094C54, (MovieDesc *)movie, &src, &dst, timeout);
    func_8004E60C(entry);
}
