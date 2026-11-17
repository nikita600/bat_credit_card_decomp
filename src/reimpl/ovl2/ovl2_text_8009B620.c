/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables */
/* OVERLAY2.OVL 0x8009B620-0x800A4600: screen flashes, minimap, HUD and misc game helpers. */
#include "ovl2.h"

// 0x8009B620
/* Tests whether the id in halfword 1 of the actor's flag block is listed in the 0xFFFF terminated table D_800CF280. */
u16 func_8009B620(Actor *a)
{
    u16 id = a->f68[1];
    u8 i = 0;

    if (D_800CF280[0].id == 0xFFFF) {
        return 0;
    }
    do {
        if (D_800CF280[i].id == id) {
            return 1;
        }
        i++;
    } while (D_800CF280[i].id != 0xFFFF);
    return 0;
}

// 0x8009B694
/* Stores the value in D_800D08E8 (near clip distance?). */
void GsSetNearClip_ovl2(u32 v)
{
    D_800D08E8 = v;
}

// 0x8009B6A4
/* When the value equals D_800D08E8, clears D_800D08E8 and sets D_800D0724 to -1. */
void func_8009B6A4(int v)
{
    if (v == D_800D08E8) {
        D_800D08E8 = 0;
        D_800D0724 = -1;
    }
}

// 0x8009B6D0
/* Stores the halfword in D_800D0718. */
void func_8009B6D0(int v)
{
    D_800D0718 = v;
}

// 0x8009B6E0
/* Random byte in the range lo..hi (inclusive). */
u8 func_8009B6E0(u8 lo, u8 hi)
{
    u16 n = (u8)hi - (u8)lo + 1;
    u16 r = func_8004F924();

    return lo + (unsigned)r % (unsigned)n;
}

// 0x8009B74C
/* Starts flash record `idx`: lasts `timer` frames (3 when negative), 4 fills, random colour ranges per channel. */
void func_8009B74C(int idx_, int timer_, int rLo, int rHi, int gLo, int gHi, int bLo, int bHi)
{
    FlashRec *r;
    u8 idx = idx_;
    s16 timer = timer_;

    if (timer < 0) {
        timer = 3;
    }
    r = &D_800D080C[idx];
    r->timer = timer;
    r->rLo = rLo;
    r->rHi = rHi;
    r->gLo = gLo;
    r->gHi = gHi;
    r->bLo = bLo;
    r->bHi = bHi;
    r->count = 4;
}

// 0x8009B7B4
/* Updates flash record `idx`: picks a random colour (grey 0x80 when the timer is 0) and, for record 0, fills the
 * screen with it through func_8002B258 while fills are left; counts the timer down. */
void func_8009B7B4(u8 idx)
{
    FlashRec *r = &D_800D080C[idx];
    s16 *timer = &r->timer;

    if (*timer >= 0) {
        if (*timer == 0) {
            r->r = 0x80;
            r->g = 0x80;
            r->b = 0x80;
        } else {
            u8 col[4];
            Rect rect;
            void *out[2];

            r->r = func_8009B6E0(r->rLo, r->rHi);
            r->g = func_8009B6E0(r->gLo, r->gHi);
            r->b = func_8009B6E0(r->bLo, r->bHi);
            if (idx == 0 && r->count > 0) {
                rect.x = 0;
                rect.y = 0;
                rect.w = 0x140;
                rect.h = 0xF0;
                col[0] = r->r;
                col[1] = r->g;
                col[2] = r->b;
                func_8002B258(out, &rect, col, 0x800);
                r->count--;
            }
        }
        (*timer)--;
    }
}

// 0x8009B8D0
/* Writes the 4 bit value `val` into nibble (x & 3) of the halfword at cell x / 4 of row y in the minimap buffer
 * (level data + 0x9800, 8 halfwords per row). */
void func_8009B8D0(s16 x, s16 y, s16 val)
{
    u16 sh = 0;
    u16 *p = (u16 *)((u8 *)D_80069E18 + 0x9800) + x / 4 + y * 8;

    switch (x & 3) {
    case 1: sh = 4; break;
    case 2: sh = 8; break;
    case 3: sh = 12; break;
    }
    *p = (*p & ~(0xF << sh)) | (val << sh);
}

// 0x8009B978
/* Builds the 32 x 32 cell minimap around the player (2 bits per cell, 4 cells per halfword) in the buffer at level data
 * + 0x9800, centres the view (D_800D2758 / D_800D275A) and uploads the buffer to VRAM. Always returns 2. */
int func_8009B978(void)
{
    if (D_80069E18 != 0) {
        Vec3 pos;
        u32 *scene;
        u32 *map = (u32 *)D_80010000;
        u16 *out;
        u32 cx, cz, px, pz;
        u16 n = 0;
        u32 acc = 0;
        u16 row, col;
        int dx, dz;
        u16 *tex;
        Rect rect;

        D_80083FC8[0] = GetRCnt(0xF2000001);
        D_80083FC8[1] = 0;
        scene = (u32 *)D_800D26F8[0]->field38;
        func_80032288(&pos);
        cx = (u32)pos.x >> 15;
        cz = (u32)pos.z >> 15;
        out = (u16 *)((u8 *)D_80069E18 + 0x9800);
        px = scene[0] >> 15;
        pz = scene[2] >> 15;
        for (row = 0; row < 0x20; row++) {
            s16 zz = pz + row - 0xF;

            for (col = 0; col < 0x20; col++) {
                s16 xx = px + col - 0xF;
                u32 v;

                if (xx < 0 || zz < 0 || xx >= 0x80 || zz >= 0x80 || (v = map[zz * 0x80 + xx] & 0xFFF0) == 0) {
                    v = 0;
                } else if ((v >> 12) == 5) {
                    v = 2;
                } else {
                    v = 0xC;
                }
                switch (n & 3) {
                case 0: acc |= v; break;
                case 1: acc |= v << 4; break;
                case 2: acc |= v << 8; break;
                case 3:
                    acc |= v << 12;
                    *out++ = acc;
                    acc = 0;
                    break;
                }
                n++;
            }
        }
        func_8009B8D0(0xF, 0xF, 0xF);
        dx = cx - px + 0xF;
        dz = cz - pz + 0xF;
        if ((s16)dx < 0) {
            dx = 0;
        } else if ((s16)dx >= 0x20) {
            dx = 0x1F;
        }
        if ((s16)dz < 0) {
            dz = 0;
        } else if ((s16)dz >= 0x20) {
            dz = 0x1F;
        }
        D_800D2758 = 0xF - dx;
        D_800D275A = dz - 0xF;
        tex = func_8003C940(6);
        rect.x = tex[0];
        rect.y = tex[1] + 0x20;
        rect.w = 8;
        rect.h = 0x20;
        LoadImage(&rect, (u8 *)D_80069E18 + 0x9800);
        DrawSync(0);
    }
    return 2;
}

// 0x8009BC20
/* Minimap scroll animation: adds the step D_800D275C to the phase D_800D275E; below 0 both are cleared, above ONE the phase
 * is clamped, the step reversed and the callback D_800D0730 called. */
void func_8009BC20(void)
{
    if (D_800D275C != 0) {
        D_800D275E += D_800D275C;
        if (D_800D275E < 0) {
            D_800D275C = 0;
            D_800D275E = 0;
        }
        if (D_800D275E > ONE) {
            D_800D275E = ONE;
            D_800D275C = -D_800D275C;
            if (D_800D0730 != 0) {
                D_800D0730();
            }
        }
    }
}

// 0x8009BCB4
/* Starts the minimap scroll: stores the callback and a step of 0x100. */
void func_8009BCB4(MapScrollCb cb)
{
    D_800D0730 = cb;
    D_800D275C = 0x100;
}

// 0x8009BCD0
/* Draws the rotating minimap disc and its cursor arrow when bit 2 of the actor's flags is set: the disc texture is
 * placed with the screen offset moved by the map scroll (D_800D2758 / D_800D275A) rotated by the angle at p + 0x12,
 * the arrow is drawn twice (coloured, then grey) and its primitive gets bit 1 of byte 7 set. */
void func_8009BCD0(Actor *a, int b, u8 *p)
{
    if (a->f58 & 4) {
        int same;
        u16 ang;
        s16 rot[3];
        u8 rgb[3];
        u8 *tex;
        void *out[2];
        u8 *prim;
        int r, scale, ofs;
        int s, c, t;

        same = (u16)(func_800A28EC() ^ func_800321CC()) == 0;
        ang = *(u16 *)(p + 0x12);
        rot[0] = 0;
        rot[1] = 0;
        rot[2] = 0;
        tex = Texture_GetUnkOffset(6);
        func_8002AE54(out, &D_800D08EC, tex + 0x4A0, D_800D08F4, 0x800);
        s = D_800D2758;
        c = D_80062C50[((s16)ang + 0x400) & 0xFFF];
        t = D_800D275A;
        Gte_SetScreenOffset((s16)((((s * c + t * D_80062C50[ang & 0xFFF]) * 2) >> 12) + 0x10A),
                            (s16)(0xB0 - (((t * c - s * D_80062C50[ang & 0xFFF]) * 2) >> 12)));
        r = 0xDC;
        rot[2] = (ang + 0x800) & 0xFFF;
        if (D_800D28C2 != 0 && (D_800D28C6 & 2) && same && D_800D28C2 >= 7) {
            r = 0x78;
        }
        rgb[0] = r;
        rgb[1] = 0;
        rgb[2] = 0x50;
        if ((D_800D2758 < 0 ? -D_800D2758 : D_800D2758) < 0xE &&
            (D_800D275A < 0 ? -D_800D275A : D_800D275A) < 0xE) {
            ofs = 0x11;
            scale = 0x384;
        } else {
            rot[2] = ang + func_8002E274(D_800D2758, D_800D275A) + 0x800;
            ofs = 0x4A;
            scale = 0x400;
        }
        func_8002A81C(out, rot, rgb, tex + (ofs << 4), scale, 0x100);
        Gte_SetScreenOffset(0x10A, 0xB0);
        rgb[0] = 0x46;
        rgb[1] = 0x46;
        rgb[2] = 0x46;
        rot[2] = (ang + 0x800) & 0xFFF;
        func_8002A81C(out, rot, rgb, tex + 0x40, 0x1000, 0x100);
        prim = out[0];
        func_8002D67C();
        if (prim != 0) {
            prim[7] |= 2;
        }
    }
}

// 0x8009BFB4
/* Draws `count` texture quads of the HUD in a row (x = 0x5A + 4 * i, y = 0x24), all with the picture `base` of the
 * texture page 2. */
void func_8009BFB4(int count, int base)
{
    int i = 0;
    u8 *tex = Texture_GetUnkOffset(2);
    void *out[2];
    s16 n = count;

    tex += (s16)base * 16;
    if (n > 0) {
        do {
            func_8002B3A4(out, (s16)(i * 4 + 0x5A), 0x24, (const TexRect *)tex, D_80069DEC, 0);
            i = (s16)(i + 1);
        } while (i < n);
    }
}

// 0x8009C068
/* Draws a gouraud text box frame piece for the box record `slot` (D_800D080C): takes a 0x28 byte primitive, fills its
 * vertices from the picture record chosen by D_800D0794 and its colour from colA + (colB - colA) * blend / 256, sizes the
 * quad with the width record of D_800D0734 scaled by blend / 256 and links it into the ordering table. */
void func_8009C068(int slot, int blend, u8 *pics, u8 *colA, u8 *colB)
{
    if (D_8006A098 + 0xA8 < D_8006A09C) {
        u8 *prim;
        int idx;
        u8 *rec;
        int dw, dh;
        FlashRec *box;
        s16 *sel;
        int w, h, x0, y0, bw, off;
        u8 col[3];

        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0x28);
        D_80069FC8++;
        idx = D_800D28C8[0] & 3;
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        rec = pics + D_800D0794[idx] * 16;
        dw = rec[4] - rec[0];
        dh = rec[9] - rec[1];
        prim[0xC] = rec[0];
        prim[0xD] = rec[1];
        prim[0x14] = rec[0] + dw;
        prim[0x15] = rec[1];
        prim[0x1C] = rec[0];
        prim[0x1D] = rec[1] + dh;
        prim[0x24] = rec[0] + dw;
        prim[0x25] = rec[1] + dh;
        *(u16 *)(prim + 0xE) = *(u16 *)(rec + 2);
        *(u16 *)(prim + 0x16) = *(u16 *)(rec + 6);

        box = &D_800D080C[(s16)slot];
        sel = (s16 *)((u8 *)D_800D0734 + (s16)slot * 12);
        idx = D_800D28C8[0] & 3;
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        rec = pics + sel[idx] * 16;
        w = rec[4] - rec[0];
        h = rec[9] - rec[1];
        bw = (((int)(u16)w - 14) * (s16)blend) >> 8;
        if (box->flags & 0x4000) {
            off = w - bw - 6;
        } else {
            off = 7;
        }
        h = (u8)h - 1;
        *(u16 *)(prim + 0x8) = box->x + off;
        *(u16 *)(prim + 0xA) = box->y + 1;
        *(u16 *)(prim + 0x10) = box->x + off + bw;
        *(u16 *)(prim + 0x12) = box->y + 1;
        *(u16 *)(prim + 0x18) = box->x + off;
        *(u16 *)(prim + 0x1A) = box->y + h;
        *(u16 *)(prim + 0x20) = box->x + off + bw;
        *(u16 *)(prim + 0x22) = box->y + h;
        col[0] = colA[0] + (((int)colB[0] - colA[0]) * (s16)blend >> 8);
        col[1] = colA[1] + (((int)colB[1] - colA[1]) * (s16)blend >> 8);
        col[2] = colA[2] + (((int)colB[2] - colA[2]) * (s16)blend >> 8);
        prim[4] = col[0];
        prim[5] = col[1];
        prim[6] = col[2];
        prim[3] = 9;
        prim[7] = 0x2C;
        PRIM_LINK(prim);
    }
}

// 0x8009C3DC
/* Takes a 0x28 byte textured quad (4 vertices of 8 bytes) from the primitive buffer if 0xA8 bytes are free and fills
 * its vertex coordinates and the two texture words from the 16 byte picture record base + 16 * D_800D0794[frame]
 * (frame = D_800D28C8 & 3, +3 on level 2). *out gets the primitive or NULL; returns `out`. */
void **func_8009C3DC(void **out, u8 *base)
{
    u8 *prim = 0;

    if (D_8006A098 + 0xA8 < D_8006A09C) {
        int idx;
        u8 *rec;
        int x0, y0, dw, dh;

        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0x28);
        D_80069FC8++;
        idx = D_800D28C8[0] & 3;
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        rec = base + D_800D0794[idx] * 16;
        x0 = rec[0];
        dw = rec[4] - x0;
        dh = rec[9] - rec[1];
        prim[0xC] = rec[0];
        prim[0xD] = rec[1];
        prim[0x14] = rec[0] + dw;
        prim[0x15] = rec[1];
        prim[0x1C] = rec[0];
        prim[0x1D] = rec[1] + dh;
        prim[0x24] = rec[0] + dw;
        prim[0x25] = rec[1] + dh;
        *(u16 *)(prim + 0xE) = *(u16 *)(rec + 2);
        *(u16 *)(prim + 0x16) = *(u16 *)(rec + 6);
    }
    *out = prim;
    return out;
}

// 0x8009C510
/* Draws a bar made of `value` / 60 full cells and one partial cell (value % 60 brighter step) inside the box record
 * at `box`, each a quad from func_8009C3DC; the colour is yellow-ish green (flag 0) or blue (flag != 0). */
void func_8009C510(FlashRec *box, int value, u8 *pics, int flag)
{
    int v = (s16)value;
    int full = v / 60;
    int rest = v - full * 60;
    u8 *rec;
    int idx;
    int cell, ht;
    int lit = 0x78;
    u8 *prim;

    idx = D_800D28C8[0] & 3;
    if (D_800D28C3[0] == 2) {
        idx += 3;
    }
    rec = pics + D_800D074C[idx] * 16;
    cell = ((int)rec[4] - rec[0] - 10) / 6;
    ht = (int)rec[9] - rec[1] - 1;
    if ((u8)full != 0) {
        void *p;

        func_8009C3DC(&p, pics);
        prim = p;
        if (prim != 0) {
            int bw = cell * (u8)full;

            *(u16 *)(prim + 0x8) = box->x + 4;
            *(u16 *)(prim + 0xA) = box->y + 1;
            *(u16 *)(prim + 0x10) = box->x + (bw + 4);
            *(u16 *)(prim + 0x12) = box->y + 1;
            *(u16 *)(prim + 0x18) = box->x + 4;
            *(u16 *)(prim + 0x1A) = box->y + ((u8)ht + 1);
            *(u16 *)(prim + 0x20) = box->x + (bw + 4);
            *(u16 *)(prim + 0x22) = box->y + ((u8)ht + 1);
            if ((u16)flag) {
                prim[4] = lit;
                prim[5] = lit;
                prim[6] = 0xA;
            } else {
                prim[4] = 0xA;
                prim[5] = 0xA;
                prim[6] = lit;
            }
            prim[3] = 9;
            prim[7] = 0x2E;
            PRIM_LINK(prim);
        }
    }
    if ((u8)rest != 0) {
        void *p;

        func_8009C3DC(&p, pics);
        prim = p;
        if (prim != 0) {
            int bw = cell * (u8)full;

            *(u16 *)(prim + 0x8) = box->x + (bw + 4);
            *(u16 *)(prim + 0xA) = box->y + 1;
            *(u16 *)(prim + 0x10) = box->x + 4 + bw + cell;
            *(u16 *)(prim + 0x12) = box->y + 1;
            *(u16 *)(prim + 0x18) = box->x + (bw + 4);
            *(u16 *)(prim + 0x1A) = box->y + ((u8)ht + 1);
            *(u16 *)(prim + 0x20) = box->x + 4 + bw + cell;
            *(u16 *)(prim + 0x22) = box->y + ((u8)ht + 1);
            lit = 0x78 - (0x3C - rest) * 2;
            if ((u16)flag) {
                prim[4] = lit;
                prim[5] = lit;
                prim[6] = 0xA;
            } else {
                prim[4] = 0xA;
                prim[5] = 0xA;
                prim[6] = lit;
            }
            prim[3] = 9;
            prim[7] = 0x2E;
            PRIM_LINK(prim);
        }
    }
}

// 0x8009C8B0
/* Draws the in-game clock "hh:mm" (hours = (D_800D28C4 + 19) % 24, minutes = D_800D28C5, colon shown when bit 0 of
 * D_800D28C6 is set) as five digit sprites of the texture page 7 at x, y + 6. */
void func_8009C8B0(int x, int y)
{
    s8 digit[5];
    int h = (D_800D28C4 + 0x13) % 24;
    int i;
    u8 *tex;
    u8 m;

    digit[0] = h / 10;
    digit[1] = h - (h / 10) * 10;
    digit[2] = (D_800D28C6 & 1) ? 10 : -1;
    m = D_800D28C5;
    digit[3] = m / 10;
    digit[4] = m - (m / 10) * 10;
    tex = Texture_GetUnkOffset(7);
    for (i = 0; i < 5; i++) {
        if (digit[i] >= 0) {
            int dx = D_800D08F8[i];

            if (digit[i] == 1) {
                dx += 3;
            }
            func_8002ACD8((s16)(x + dx), (s16)(y + 6), (const TexRect *)(tex + digit[i] * 16 + 0xF0));
        }
    }
}

// 0x8009CA20
/* Stores the value in D_800D0720. */
void func_8009CA20(int v)
{
    D_800D0720 = v;
}

// 0x8009CA30
/* Sets D_800D0724 to the value, or to -1 on the levels 2 and 9 (D_800D28C7). */
void func_8009CA30(int v)
{
    u8 lvl = D_800D28C7[0];

    if (lvl == 2 || lvl == 9) {
        D_800D0724 = -1;
    } else {
        D_800D0724 = v;
    }
}

// 0x8009CA70
/* Draws the two HUD pictures selected by D_800D0720 (left, at x = 19) and D_800D0724 (right, right aligned to x = 300);
 * -1 = none; the picture block comes from D_800D0800 by the frame number (+3 on level 2). */
void func_8009CA70(u8 *pics)
{
    void *out[2];
    int idx;

    if (D_800D0720 != -1) {
        idx = D_800D28C8[0] & 3;
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        func_8002B3A4(out, 0x13, 0x14, (const TexRect *)(pics + D_800D0800[idx] * 16 + D_800D0720 * 16), D_80069DEC, 0);
    }
    if (D_800D0724 != -1) {
        u8 *rec;

        idx = D_800D28C8[0] & 3;
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        rec = pics + D_800D0800[idx] * 16 + D_800D0724 * 16;
        func_8002B3A4(out, 0x12C - (rec[4] - rec[0]), 0x14, (const TexRect *)rec, D_80069DEC, 0);
    }
}

// 0x8009CBC0
/* Draws the HUD clock at x, y and then the two box records 5 and 6 of D_800D080C as texture quads moved by x, y
 * (picture block from D_800D0734 by the frame number, +3 on level 2). */
void func_8009CBC0(u8 *pics, int x, int y)
{
    int i;
    void *out[2];

    func_8009C8B0((s16)x, (s16)y);
    i = 5;
    do {
        FlashRec *box = &D_800D080C[(s16)i];
        s16 *sel = (s16 *)((u8 *)D_800D0734 + (s16)i * 12);
        int idx = D_800D28C8[0] & 3;

        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        func_8002B3A4(out, (s16)(box->x + x), (s16)(box->y + y), (const TexRect *)(pics + sel[idx] * 16), (const u8 *)box, box->flags);
        i = (s16)(i + 1);
    } while (i < 7);
}

// 0x8009CD04
/* Draws the string in font 0xFF centred on x = 160 and at y = 26 - D_800D275E * 250 / ONE (a slide-in scroll). */
void func_8009CD04(const void *str)
{
    Rect r;

    func_8003DD44(0xFF, str, &r);
    Text_Draw(0xFF, (s16)(0xA0 - r.w / 2), 0x1A - (D_800D275E * 250) / ONE, str);
}

// 0x8009CDA0
/* Slide-in of the HUD frames: three frames in a column (x = 36 + 62 * i, y = 59 + 16 * i - slide) and two more, all
 * moved by the scroll phase D_800D275E * 250 / ONE through func_800C007C. */
void func_8009CDA0(void)
{
    int x = 0x24;
    int y = (D_800D275E * 250) / ONE + 0x3B;
    int i;

    for (i = 0; i < 3; i++) {
        func_800C007C(0x9B, (s16)x, (s16)y, 5);
        x += 0x3E;
        y += 0x10;
    }
    func_800C007C(0x9C, (D_800D275E * 250) / ONE + 0x1C, 0x2E, 5);
    func_800C007C(0x76, 0x64, (D_800D275E * 250) / ONE + 0x16, 5);
}

// 0x8009CEC0
/* Draws the five HUD counters (items of the level state block) below each other: an icon from the picture block
 * and the value printed with "%d"; the whole column slides in with the scroll phase D_800D275E. */
void func_8009CEC0(u8 *pics)
{
    int slide;
    int i;
    int v = D_800D275E * 250;

    slide = (u32)(v < 0 ? v + 0xFFF : v) >> 13;
    for (i = 0; i < 5; i++) {
        const u8 *rgb = D_80069DEC;
        int base = 0;
        int val, pic;
        char buf[16];
        void *out[2];
        int y;

        switch ((s16)i) {
        default:
        case 0:
            val = D_800D3DB0;
            pic = 0x58;
            base = 5;
            break;
        case 1:
            val = D_800D2919;
            pic = 0x56;
            base = 6;
            break;
        case 2:
            val = D_800D291A;
            pic = 0x55;
            base = 0;
            break;
        case 3:
            if (D_800D28C3[0] == 1) {
                val = D_800D28C3[0x54];
                pic = 0x5D;
                rgb = D_800D0900;
                base = 6;
            } else if (D_800D28C3[0] == 2) {
                val = D_800D28C3[0x65];
                pic = 0x5C;
                base = 4;
            } else {
                val = D_800D28C3[0x61];
                pic = 0x5A;
                base = 4;
            }
            break;
        case 4:
            if (D_800D28C3[0] == 1) {
                val = D_800D28C3[0x62];
                pic = 0x5D;
                rgb = D_800D0904;
                base = 6;
            } else if (D_800D28C3[0] == 2) {
                val = D_800D28C3[0x6C];
                pic = 0x57;
                base = 4;
            } else {
                val = D_800D28C3[0x60];
                pic = 0x5B;
                base = 5;
            }
            break;
        }
        y = (s16)(i * 30 + 0x40);
        func_8002AD14(out, (s16)(slide + base + 0xFA), y, (const TexRect *)(pics + pic * 16), rgb);
        sprintf(buf, D_8008D3DC, val);
        Text_Draw(1, (s16)(slide + 0x118), y, buf);
    }
}

// 0x8009D0E8
/* Draws a vertical gauge of ten cells at x, growing upwards from y + 90 (9 pixels per cell): first the empty cell
 * row, then v1 as v1 / 15 full cells plus one part cell (v1 % 15) / 3 in the colour `rgb`, then the same for v2
 * on top of it. */
void func_8009D0E8(u8 *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y)
{
    u8 *tex;
    u16 i;
    u16 whole, part;
    int idx = D_800D28C8[0] & 3;
    int pass;
    void *out0[2];
    void *out1[2];

    if (D_800D28C3[0] == 2) {
        idx += 3;
    }
    tex = pics + D_800D07A0[idx] * 16;
    for (i = 0; i < 10; i++) {
        func_8002B3A4(out0, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)tex, D_800D0908, 0x800);
    }
    for (pass = 0; pass < 2; pass++) {
        u16 v = pass == 0 ? v1 : v2;

        whole = v / 15;
        part = (v % 15) / 3;
        i = 0;
        if (whole != 0) {
            for (i = 0; i < whole; i++) {
                func_8002B3A4(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)(tex + 0x10), rgb, 0x800);
            }
        }
        if (part != 0) {
            func_8002B3A4(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)(tex - ((part << 4) - 0x60)), rgb, 0x800);
        }
    }
}

// 0x8009D494
/* Updates and draws the player's HUD gauge: selects the colour set (1..4 by the actor's state) and restarts the display
 * timer D_800D071C (80 frames) when a state is active; while the timer runs the shown value D_800D071A follows the
 * target byte of the actor definition in steps of 2 (from the starting byte) and the gauge is drawn at (16, 60). */
void func_8009D494(u8 *pics, Actor *a)
{
    int set = 0;

    if (a->f58 & 0x10) {
        D_800D0714 = D_800D0710;
        set = 4;
    } else if (a->b5C) {
        D_800D0714 = D_800D0704;
        set = 1;
    } else if (a->b5D) {
        D_800D0714 = D_800D0708;
        set = 2;
    } else if (a->b5E) {
        D_800D0714 = D_800D070C;
        set = 3;
    }
    if (set != 0) {
        D_800D071D = set;
        D_800D071C = 0x50;
    }
    if (D_800D071C != 0) {
        ActorDef *def = a->def;
        int cur = 0;

#define GAUGE_STEP(curf, tgtf)                     cur = def->curf;                     if ((int)D_800D071A < cur) {                         D_800D071A = cur;                     }                     if (def->tgtf < D_800D071A) {                         D_800D071A -= 2;                     }                     if (D_800D071A < def->tgtf) {                         D_800D071A += 2;                     }
        switch (D_800D071D) {
        case 4:
        case 1:
            GAUGE_STEP(b1C, b1F);
            break;
        case 2:
            GAUGE_STEP(b1D, b20);
            break;
        case 3:
            GAUGE_STEP(b1E, b21);
            break;
        }
#undef GAUGE_STEP
        func_8009D0E8(pics, D_800D0714, cur, D_800D071A, 0x10, 0x3C);
        D_800D071C--;
    } else {
        D_800D071A = 0;
    }
}

// 0x8009D6F8
/* Draws the four frame pieces of the HUD boxes listed in D_800D090C (the entry 4 only while D_800D3E30 > 0): one black
 * textured quad per box, sized by the picture record of the box and placed at the box position; stops when the
 * primitive buffer is full. */
void func_8009D6F8(void)
{
    u8 *pics = Texture_GetUnkOffset(5);
    u8 *icon = (u8 *)Texture_GetUnkOffset(6) + 0x170;
    int wd = icon[4] - icon[0];
    int ht = icon[9] - icon[1];
    int i;

    for (i = 0; i < 4; i++) {
        u16 id = D_800D090C[i];
        FlashRec *box;
        u8 *prim, *rec;
        s16 *sel;
        int idx, rw, rh, dy;

        if (id == 4 && D_800D3E30 <= 0) {
            continue;
        }
        box = &D_800D080C[id];
        if (!(D_8006A098 + 0xA8 < D_8006A09C)) {
            return;
        }
        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0x28);
        D_80069FC8++;
        idx = D_800D28C8[0] & 3;
        sel = (s16 *)((u8 *)D_800D0734 + D_800D090C[i] * 12);
        if (D_800D28C3[0] == 2) {
            idx += 3;
        }
        rec = pics + sel[idx] * 16;
        *(u16 *)(prim + 0xE) = *(u16 *)(icon + 2);
        *(u16 *)(prim + 0x16) = *(u16 *)(icon + 6);
        prim[0xC] = icon[0];
        prim[0xD] = icon[1];
        prim[0x14] = icon[0] + wd;
        prim[0x15] = icon[1];
        prim[0x1C] = icon[0];
        prim[0x1D] = icon[1] + ht;
        prim[0x24] = icon[0] + wd;
        prim[0x25] = icon[1] + ht;
        rw = rec[4] - rec[0];
        rh = rec[9] - rec[1];
        *(u16 *)(prim + 0x8) = box->x + 4;
        *(u16 *)(prim + 0xA) = box->y;
        *(u16 *)(prim + 0x10) = box->x + (rw - 5);
        *(u16 *)(prim + 0x12) = box->y;
        *(u16 *)(prim + 0x18) = box->x + 4;
        dy = (s16)box->y;
        if (i != 2) {
            dy -= 2;
        }
        *(u16 *)(prim + 0x1A) = dy + (u16)rh;
        *(u16 *)(prim + 0x20) = box->x + (rw - 5);
        dy = (s16)box->y;
        if (i != 2) {
            dy -= 2;
        }
        *(u16 *)(prim + 0x22) = dy + (u16)rh;
        prim[3] = 9;
        prim[4] = 0;
        prim[5] = 0;
        prim[6] = 0;
        prim[7] = 0x2C;
        PRIM_LINK(prim);
    }
}

// 0x8009D9CC
/* Draws a HUD picture of the block `pics` (picture chosen by the frame number via D_800D0788) as a sprite at x, y whose
 * height is scaled by scale / ONE; with the effect state set the lit version (picture + 0x10) is drawn first. */
void func_8009D9CC(u8 *pics, int x, int y, u16 scale)
{
    Rect r;
    void *out0[2];
    void *out1[2];
    u8 *tex;
    int idx = D_800D28C8[0] & 3;

    if (D_800D28C3[0] == 2) {
        idx += 3;
    }
    tex = pics + D_800D0788[idx] * 16;
    r.x = x;
    r.y = y;
    r.w = tex[4] - tex[0];
    r.h = ((tex[9] - tex[1]) * (u16)scale) >> 12;
    if (D_800D28C2 != 0 && (D_800D28C6 & 2)) {
        func_8002AE54(out0, &r, tex + 0x10, D_80069DEC, 0x800);
        if (D_800D28C2 < 2) {
            func_8004209C(0x16);
        }
    }
    func_8002AE54(out1, &r, tex, D_80069DEC, 0);
}

// 0x8009D3FC
/* Selects the HUD message colour set 1..4 (pointer D_800D0714 -> D_800D0704 / 08 / 0C / 10), stores the id in
 * D_800D071D and the value 0x50 in D_800D071C. */
void func_8009D3FC(u16 id)
{
    D_800D071D = id;
    D_800D071C = 0x50;
    switch (id) {
    case 1: D_800D0714 = D_800D0704; break;
    case 2: D_800D0714 = D_800D0708; break;
    case 3: D_800D0714 = D_800D070C; break;
    case 4: D_800D0714 = D_800D0710; break;
    }
}

// 0x8009EA08
/* Text line of a selected menu entry: counts the frame in the entry and prints "text, D_80071FC4, f16" with the format
 * D_8008D3F8, scrolling in with D_800D275E at x = 96. */
void func_8009EA08(int a, int b, HudItem *it)
{
    char buf[64];

    if (it->flags & 4) {
        s16 v = it->f16;

        it->f18++;
        sprintf(buf, D_8008D3F8, D_80071DB8[it->text], D_80071FC4, v);
        Text_Draw(0xFF, 0x60, (D_800D275E * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EAB4
/* Same for the variant with an optional value: prints the text and D_80071FC8 (or an empty string without bit 1). */
void func_8009EAB4(int a, int b, HudItem *it)
{
    char empty[1];
    char buf[64];
    u32 arg;

    empty[0] = 0;
    if (it->flags & 4) {
        it->f18++;
        if (it->flags & 2) {
            arg = D_80071FC8;
        } else {
            arg = (u32)empty;
        }
        sprintf(buf, D_8008D404, D_80071DB8[it->text], arg);
        Text_Draw(0xFF, 0x60, (D_800D275E * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EB78
/* Clears the field 0x16 of every entry of the menu and drops its two low flag bits. */
void func_8009EB78(HudMenu *m)
{
    HudItem *it = m->items;
    u16 i;

    for (i = 0; i < m->count; i++, it++) {
        it->f16 = 0;
        it->flags &= 0xFFFC;
    }
}

// 0x8009EBB8
/* Number of entries of the menu with bit 0 set. */
int func_8009EBB8(HudMenu *m)
{
    s16 n = 0;
    u16 i;
    HudItem *it = m->items;

    for (i = 0; i < m->count; i++, it++) {
        if (it->flags & 1) {
            n++;
        }
    }
    return n;
}
