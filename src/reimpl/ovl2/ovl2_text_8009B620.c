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

// 0x8009EC08
/* Finds the entry of the menu whose flags contain all bits of `mask` and whose key (field 0x14) equals `key`; 0 when none. */
HudItem *func_8009EC08(HudMenu *m, u16 mask, s16 key)
{
    HudItem *it = m->items;
    u16 n = m->count;
    u16 i;

    if (n != 0) {
        for (i = 0; i < n; i++, it++) {
            if ((mask & it->flags) == mask && it->f14 == key) {
                return it;
            }
        }
    }
    return 0;
}

// 0x8009EC6C
/* Looks the entry up in menu D_800D041C, then (when not found) in D_800D0238. */
HudItem *func_8009EC6C(u16 mask, s16 key)
{
    HudItem *r = func_8009EC08(&D_800D041C, mask, key);

    if (r == 0) {
        r = func_8009EC08(&D_800D0238, mask, key);
    }
    return r;
}

// 0x8009ECCC
/* Sets the value of an entry from the byte table `tbl[key]` and marks it shown (bit 0) when bit `key` is set in a1 and
 * selected-with-value (bit 1) when it is set in a2. */
void func_8009ECCC(HudItem *it, u32 a1, u32 a2, const u8 *tbl)
{
    if (it != 0) {
        s16 k = it->f14;
        u32 bit;

        it->f16 = tbl[k];
        bit = 1 << k;
        if (a1 & bit) {
            it->flags |= 1;
        }
        if (a2 & bit) {
            it->flags |= 2;
        }
    }
}

// 0x8009ED34
/* Refreshes the HUD item lists from the player's inventory block (scene object + 0x64): 22 entries of kind 0x4000 and 16 of
 * kind 0x2000, flags taken from the bit masks at +0x28 / +0x2C and the values from the tables at +0x38 / +0x4E. */
void func_8009ED34(void)
{
    u8 *p = (u8 *)*(u32 *)((u8 *)D_800D26F8[0]->field38 + 0x64);
    u16 i = 0;
    u32 sel = 1 << p[0x27];

    do {
        func_8009ECCC(func_8009EC6C(0x4000, i), *(u32 *)(p + 0x28), sel, p + 0x38);
        i++;
    } while (i < 0x16);
    if (*(s16 *)(p + 0x24) == 0) {
        sel = *(u32 *)(p + 0x34);
    } else {
        sel = *(u32 *)(p + 0x30);
    }
    i = 0;
    do {
        func_8009ECCC(func_8009EC6C(0x2000, i), *(u32 *)(p + 0x2C), sel, p + 0x4E);
        i++;
    } while (i < 0x10);
}

// 0x8009EE1C
/* Calls func_8003EAAC on the pane, clears D_800D2752 and the halfword at +0x22 of the pane. */
void func_8009EE1C(u8 *a)
{
    func_8003EAAC(a);
    D_800D2752 = 0;
    *(u16 *)(a + 0x22) = 0;
}

// 0x8009EE50
/* Draws the three description lines (texts D_800D0918[sel * 3 + 0..2] at x = 0x26 / 0x7D / 0xD4) with their sprites
 * on the sliding HUD panel (offset D_800D275E * 250 / ONE) unless sel is -1, then the panel frame sprite. */
void func_8009EE50(int sel_)
{
    s16 sel = sel_;
    u8 *tex = Texture_GetUnkOffset(7);
    int ofs = (D_800D275E * 250) / ONE;
    void *o[6];
    s16 *e;

    if (sel != -1) {
        e = D_800D0918 + sel * 3;
        func_8002B3A4(&o[0], 0x16, ofs + 0xD8, (const TexRect *)(tex + 0xD20), D_80069DEC, 0);
        Text_Draw(0xFF, 0x26, ofs + 0xD9, D_80071DB8[e[0]]);
        func_8002B3A4(&o[2], 0x6D, ofs + 0xD8, (const TexRect *)(tex + 0xD40), D_80069DEC, 0);
        Text_Draw(0xFF, 0x7D, ofs + 0xD9, D_80071DB8[e[1]]);
        func_8002B3A4(&o[4], 0xC4, ofs + 0xD8, (const TexRect *)(tex + 0xCE0), D_80069DEC, 0);
        Text_Draw(0xFF, 0xD4, ofs + 0xD9, D_80071DB8[e[2]]);
    }
    D_800D0930.y = (D_800D275E * 250) / ONE + 0xD6;
    func_8002AE54(&o[2], &D_800D0930, (u8 *)Texture_GetUnkOffset(6) + 0x170, D_800D0938, 0x800);
}

// 0x8009F03C
/* Draws the gadget selection screen: three columns of gauges (colours from D_800D093C, values from the inventory block
 * bytes 0x1C..0x21) with their names and values, then the panel frame, the panel text and the right hand sprites;
 * everything slides with the panel phase D_800D275E. */
void func_8009F03C(void)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)D_800D26F8[0]->field38 + 0x64);
    int x = 0x28;
    int y = 0x36;
    u16 i = 0;
    u8 *pics;

    func_8009CD04(D_80071FD8);
    func_8009CDA0();
    pics = Texture_GetUnkOffset(5);
    do {
        u16 a, b;
        HudLine *ln;
        s16 sx;

        if (i == 1) {
            b = inv[0x21];
            a = inv[0x1E];
        } else if (i == 2) {
            b = inv[0x20];
            a = inv[0x1D];
        } else {
            b = inv[0x1F];
            a = inv[0x1C];
        }
        sx = x;
        ln = &D_800D093C[i];
        func_8009D0E8(pics, ln->rgb, a, b, sx, (s16)(y + (D_800D275E * 250) / ONE));
        func_8009D0E8(pics, ln->rgb, a, b, sx, (s16)(y + (D_800D275E * 250) / ONE));
        Text_Draw(0xFF, (s16)(x - ((D_800D275E * 250) / ONE - 0x14)), (s16)(y + 0xD), D_80071DB8[ln->text]);
        func_8003DE98(1, (s16)(x - (D_800D275E * 250) / ONE), (s16)(y + 0x66), 0, D_8008D3DC, b);
        x += 0x3E;
        i++;
        y += 0x10;
    } while (i < 3);
    func_8009CBC0(pics, 0xF9, 0x16 - (D_800D275E * 250) / ONE);
    func_8009EE50(2);
    func_8009D9CC(pics, 0x12, 0x16 - (D_800D275E * 250) / ONE, 0x999);
    func_8009CEC0(Texture_GetUnkOffset(6));
}

// 0x8009F348
/* Key repeat step of a pane: counts the delay in f20 down; at 0 the delay is reloaded with 15 and, unless bit 4 of
 * D_800D2A90 is set, func_800A2A68(0x3C) is called until D_800D28C5 changes, then func_800424E8. */
void func_8009F348(void *a0, HudPane *pane)
{
    if (pane->f20 > 0) {
        pane->f20--;
    } else {
        u8 old;

        pane->f20 = 0xF;
        old = D_800D28C5;
        if ((D_800D2A90 & 0x10) == 0) {
            do {
                func_800A2A68(0x3C);
            } while (old == D_800D28C5);
            func_800424E8();
        }
    }
}

// 0x8009F3CC
/* Clears the repeat delay of the pane. */
void func_8009F3CC(void *a0, HudPane *pane)
{
    pane->f20 = 0;
}

// 0x8009F3D4
/* Per frame update of a pane: adds the scroll steps D_800D2750 / D_800D2752 to the sums, moves the scroll position and, when it
 * leaves the +-0x100 range, passes the selection to the previous / next item (func_8003EA20 / func_8003E994) and clears the
 * step; then draws the panel (func_800C007C at the slid position) and the pane contents. */
void func_8009F3D4(HudPane *pane)
{
    Texture_GetUnkOffset(6);
    pane->f1A += D_800D2750;
    pane->f1C += D_800D2752;
    if (D_800D2752 != 0) {
        HudItem *it = pane->items + (pane->selw >> 8);

        pane->f22 += D_800D2752;
        if ((u16)(pane->f22 + 0xFF) >= 0x1FF) {
            pane->f22 = 0;
            if (D_800D2752 < 0) {
                func_8003EA20(it, pane);
            } else {
                func_8003E994(it, pane);
            }
            D_800D2752 = 0;
            pane->items[pane->selw >> 8].f18 = 0;
        }
    }
    D_8006A08C += 0x28;
    func_800C007C(0x9E, 0x55, (D_800D275E * 250) / ONE + 0x16, 0);
    D_8006A08C -= 0x28;
    func_8009E4D8(pane);
}

// 0x8009F548
/* Pane update, panel text 1, then the title string D_80071FDC. */
void func_8009F548(void)
{
    func_8009F3D4(0);
    func_8009EE50(1);
    func_8009CD04(D_80071FDC);
}

// 0x8009F580
/* Pane update, panel text 0, then the title string D_80071FE0. */
void func_8009F580(void)
{
    func_8009F3D4(0);
    func_8009EE50(0);
    func_8009CD04(D_80071FE0);
}

// 0x8009F5B8
/* Asks func_800C0C80 for a scroll step towards the previous item from the pane's position and stores it in D_800D2752. */
void func_8009F5B8(void *a0, HudPane *pane)
{
    D_800D2752 = func_800C0C80(-1, pane->f22);
}

// 0x8009F5E4
/* Same towards the next item. */
void func_8009F5E4(void *a0, HudPane *pane)
{
    D_800D2752 = func_800C0C80(1, pane->f22);
}

// 0x8009F610
/* Drops the "selected" bit (1) from every entry of kind 0x4000 in both lists, marks the given entry selected and stores its key in
 * byte 0x27 of the inventory block. */
void func_8009F610(HudItem *it)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)D_800D26F8[0]->field38 + 0x64);
    HudMenu *m = &D_800D0238;
    u16 k = 0;

    do {
        HudItem *e = m->items;
        u16 i;

        for (i = 0; i < m->count; i++, e++) {
            if (e->flags & 0x4000) {
                e->flags &= 0xFFFD;
            }
        }
        m = &D_800D041C;
        k++;
    } while (k < 2);
    it->flags |= 2;
    inv[0x27] = it->f14;
}

// 0x8009F6A8
/* Toggles the bit `key` of the entry in the selection mask of the inventory block (+0x34, or +0x30 when halfword +0x24 is not 0). */
void func_8009F6A8(HudItem *it)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)D_800D26F8[0]->field38 + 0x64);

    func_8003EC6C();
    if (*(s16 *)(inv + 0x24) == 0) {
        *(u32 *)(inv + 0x34) ^= 1 << it->f14;
    } else {
        *(u32 *)(inv + 0x30) ^= 1 << it->f14;
    }
}

// 0x8009F728
/* Leaves the gadget screen: closes the pane, restores the main loop state from D_8006A074 and calls func_80031D1C. */
void func_8009F728(void)
{
    func_80044460();
    func_8003EC60();
    Core_State = D_8006A074;
    func_80031D1C();
}

// 0x8009F768
/* Starts the panel slide-out with func_8009F728 as the finish callback, except on the levels 0x1A, 0x1D and 0x1E. */
void func_8009F768(void)
{
    u8 lvl = D_800D28C7[0];

    if (lvl != 0x1A && (u8)(lvl - 0x1D) >= 2) {
        func_8009BCB4(func_8009F728);
    }
}

// 0x8009F7B4
/* Finish callback of the other panel: pops the menu, restores the state from D_800D2760 and, on the levels 0x1A, 0x1D, 0x1E,
 * calls func_8004209C(0x64), otherwise func_80044460. */
void func_8009F7B4(void)
{
    u8 lvl;

    Menus_Pop(0, 0);
    Core_State = D_800D2760;
    func_80042028();
    func_80042E54();
    lvl = D_800D28C7[0];
    if (lvl == 0x1A || (u8)(lvl - 0x1D) < 2) {
        func_8004209C(0x64);
    } else {
        func_80044460();
    }
}

// 0x8009F834
/* Starts the panel slide with func_8009F7B4 as the callback. */
void func_8009F834(void)
{
    func_8009BCB4(func_8009F7B4);
}

// 0x8009F85C
/* Calls func_8003ECA8 on the menu D_800D0238. */
void func_8009F85C(void)
{
    func_8003ECA8(&D_800D0238);
}

// 0x8009F884
/* Starts the panel slide with func_8009F85C as the callback. */
void func_8009F884(void)
{
    func_8009BCB4(func_8009F85C);
}

// 0x8009F8AC
/* Calls func_8003ECA8 on the menu D_800D041C. */
void func_8009F8AC(void)
{
    func_8003ECA8(&D_800D041C);
}

// 0x8009F8D4
/* Starts the panel slide with func_8009F8AC as the callback. */
void func_8009F8D4(void)
{
    func_8009BCB4(func_8009F8AC);
}

// 0x8009F8FC
/* Calls func_8003ECA8 on the menu D_800D048C. */
void func_8009F8FC(void)
{
    func_8003ECA8(&D_800D048C);
}

// 0x8009F924
/* Starts the panel slide with func_8009F8FC as the callback. */
void func_8009F924(void)
{
    func_8009BCB4(func_8009F8FC);
}

// 0x8009F94C
/* Tiles the screen (320 x 240) with Gouraud textured quads of the sprite `idx` from texture page 2; the brightness of each
 * corner falls off with its distance from the point (cx, cy): (0x80 - distance, at least 0) + 0x40, times scale / ONE.
 * The quads go into the ordering table at an offset of 0x800 bytes from the current one. */
void func_8009F94C(u16 cx, u16 cy, s16 scale, u16 idx)
{
    u32 saved = D_8006A08C;
    u8 *rec;
    int w, h, x, y;

    D_8006A08C = saved + 0x800;
    rec = (u8 *)Texture_GetUnkOffset(2) + (idx << 4);
    w = rec[4] - rec[0];
    h = rec[9] - rec[1];
    x = 0;
    do {
        y = 0;
        do {
            if (D_8006A098 + 0xB4 < D_8006A09C) {
                u8 *p = (u8 *)D_8006A098;
                int dx0 = cx - x;
                int dx1 = cx - (x + w);
                int dy0 = cy - y;
                int dy1 = cy - (y + h);
                int k;

                D_8006A098 = (u32)(p + 0x34);
                D_80069FC8++;
                for (k = 0; k < 4; k++) {
                    int dx = (k & 1) ? dx1 : dx0;
                    int dy = (k < 2) ? dy0 : dy1;
                    int v = 0x80 - SquareRoot0((s16)dx * (s16)dx + (s16)dy * (s16)dy);
                    u8 *c = p + 4 + k * 12;

                    if (v < 0) {
                        v = 0;
                    }
                    v = ((v + 0x40) * scale) / ONE;
                    c[0] = v;
                    c[1] = v;
                    c[2] = v;
                }
                p[0xC] = rec[0];
                p[0xD] = rec[1];
                p[0x18] = rec[0] + w;
                p[0x19] = rec[1];
                p[0x24] = rec[0];
                p[0x25] = rec[1] + h;
                p[0x30] = rec[0] + w;
                p[0x31] = rec[1] + h;
                *(u16 *)(p + 0x8) = x;
                *(u16 *)(p + 0xA) = y;
                *(u16 *)(p + 0x14) = x + w;
                *(u16 *)(p + 0x16) = y;
                *(u16 *)(p + 0x20) = x;
                *(u16 *)(p + 0x22) = y + h;
                *(u16 *)(p + 0x2C) = x + w;
                *(u16 *)(p + 0x2E) = y + h;
                *(u16 *)(p + 0xE) = *(u16 *)(rec + 2);
                p[3] = 0xC;
                p[7] = 0x3C;
                *(u16 *)(p + 0x1A) = *(u16 *)(rec + 6);
                PRIM_LINK(p);
            }
            y += h;
        } while ((s16)y < 0xF0);
        x += w;
    } while ((s16)x < 0x140);
    D_8006A08C = saved;
}

// 0x8009FCB4
/* Moves the background light of the gadget screen on a Lissajous path (two phases advanced by 10 and 12 per call, stored in
 * D_800D0958; position in D_800D0954 / D_800D0956 around the centre 160, 120) and draws the tiled backdrop there, fading
 * with the panel phase D_800D275E. */
void func_8009FCB4(void)
{
    int a, b;

    D_800D0958[0] += 0xA;
    D_800D0958[1] += 0xC;
    a = D_800D0958[0];
    b = (s16)D_800D0958[1];
    D_800D0954 = ((D_80062C50[a & 0xFFF] * 106) >> 12) + 0xA0;
    D_800D0956 = ((D_80062C50[(b + 0x400) & 0xFFF] * 5) >> 8) + 0x78;
    func_8009F94C(D_800D0954, D_800D0956, (s16)(ONE - D_800D275E), 0x90);
}

// 0x8009FD84
/* Sets up a frame of the gadget screen: func_80044470, func_800A2D10(1), func_8003E814, the backdrop, the menu cursor at (160, 120)
 * (func_8003ECF4), remembers the current menu in D_800D0728 and advances the panel animation. */
void func_8009FD84(void)
{
    func_80044470();
    func_800A2D10(1);
    func_8003E814();
    func_8009FCB4();
    func_8003ECF4(0, 0xA0, 0x78);
    D_800D0728 = func_8003EC9C();
    func_8009BC20();
}

// 0x8009FDE4
/* Opens the gadget screen: resets the lists, refreshes them from the inventory, counts the shown entries of both lists
 * (D_800D043C / D_800D0258), activates the current menu, switches the main loop to state 9 (remembering the old one in
 * D_8006A074) and starts the panel slide-in. */
void func_8009FDE4(void)
{
    s32 old;

    func_8004209C(0x15);
    func_8003EC80(&D_800D041C);
    if (D_800D0728 == 0) {
        D_800D0728 = &D_800D041C;
    }
    func_8009EB78(&D_800D041C);
    func_8009EB78(&D_800D0238);
    func_8009ED34();
    D_800D043C = func_8009EBB8(&D_800D041C);
    D_800D0258 = func_8009EBB8(&D_800D0238);
    func_8003ECA8(D_800D0728);
    old = Core_State;
    Core_State = 9;
    D_800D275E = ONE;
    D_800D275C = -0x100;
    D_8006A074 = old;
}

// 0x8009FEC8
/* Draws the info window of the selected gadget: the panel (func_800C007C), the description line, then a text built from the
 * item kind (bits 4..5 of its halfword 4: 0, 1 or 2 pick one of three formats over the HUD values) and a shaded 240 x 120
 * box at x = 40 under it; the whole window slides with the panel phase D_800D275E. */
void func_8009FEC8(HudPane *pane)
{
    char buf[0x40];
    u8 col[3];
    Rect rect;
    void *out[2];

    func_800C007C(0x76, 0x64, (D_800D275E * 250) / ONE + 0x16, 5);
    func_8009EE50(-1);
    if ((pane->selw >> 8) == 1) {
        func_80042E54();
    } else {
        func_80042DB0();
    }
    switch ((pane->items[pane->selw >> 8].f04 >> 4) & 3) {
    case 1:
        sprintf(buf, D_8008D420, D_80071ED4, D_80071ED8, D_80072010);
        break;
    case 0:
        sprintf(buf, D_8008D40C, D_80071ED4, D_80071ED8, D_80071ED0);
        break;
    case 2:
        sprintf(buf, D_8008D438, D_80071DD8, D_80071DDC, D_80071ED0, D_80071EBC);
        break;
    }
    func_8004B3E4((D_800D275E * 250) / ONE + 0xD8, buf);
    func_8009CD04(D_80071E7C);
    col[0] = 0x28;
    col[1] = 0x28;
    col[2] = 0x3C;
    rect.x = 0x28;
    rect.y = (D_800D275E * 250) / ONE + 0x3C;
    rect.w = 0xF0;
    rect.h = 0x78;
    func_8002B258(out, &rect, col, 0x800);
}

// 0x800A0BE0
/* Compares two bytes with the script operator op: 0 =, 1 <>, 2 >, 3 <; returns 1 when the relation holds (0 for other
 * operators). */
u16 func_800A0BE0(u32 a, u32 op, u32 b)
{
    switch ((u8)op) {
    case 0:
        return (u8)a == (u8)b;
    case 1:
        return (u8)a != (u8)b;
    case 2:
        return (u8)b < (u8)a;
    case 3:
        return (u8)a < (u8)b;
    }
    return 0;
}

// 0x800A0C5C
/* Script command handler of the illegal opcodes: does nothing, goes on with the next command (3). */
int func_800A0C5C(const u8 *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C64
/* Script command "Debug Marker (a)": does nothing, returns 3. */
int func_800A0C64(const u8 *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C6C
/* Script command "Press a key...": calls func_8002C000 (probably waits for a key), returns 3. */
int func_800A0C6C(const u8 *cmd, Fsm *f)
{
    func_8002C000();
    return 3;
}

// 0x800A0C8C
/* Script command "Wait until Var(a) [b] c": 3 (go on) when the relation holds, else 1 (run again next frame). */
int func_800A0C8C(const u8 *cmd, Fsm *f)
{
    return func_800A0BE0(D_800D28A0[cmd[1]], cmd[2], cmd[3]) ? 3 : 1;
}

// 0x800A0CD8
/* Script command "Terminate if Var(a) [b] c": 2 (terminate) when the relation holds, else 3. */
int func_800A0CD8(const u8 *cmd, Fsm *f)
{
    return func_800A0BE0(D_800D28A0[cmd[1]], cmd[2], cmd[3]) ? 2 : 3;
}

// 0x800A0D24
/* Script command "Terminate if Var(a) [b] Var(c)": 2 when the relation holds, else 3. */
int func_800A0D24(const u8 *cmd, Fsm *f)
{
    return func_800A0BE0(D_800D28A0[cmd[1]], cmd[2], D_800D28A0[cmd[3]]) ? 2 : 3;
}

#define EV_FLAG(n) ((D_800D29A8[(n) >> 5] & (1 << ((n) & 0x1F))) != 0)
#define STK(f, i) (*(u32 *)&(f)->stack[i])

// 0x800A0D8C
/* Script command "Wait until Flag(a) = b": 3 when flag a has the state b (b = 1: set, else clear), else 1. */
int func_800A0D8C(const u8 *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd[1]);

    if (cmd[2] == 1) {
        return set ? 3 : 1;
    }
    return set ? 1 : 3;
}

// 0x800A0DF4
/* Script command "Terminate if Flag(a) = b": 2 when flag a has the state b, else 3. */
int func_800A0DF4(const u8 *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd[1]);

    if (cmd[2] == 1) {
        return set ? 2 : 3;
    }
    return set ? 3 : 2;
}

// 0x800A0E5C
/* Script command "Loop (a) {": pushes the line after the command and the loop count a on the slot stack; returns 3. */
int func_800A0E5C(const u8 *cmd, Fsm *f)
{
    PUSHW(f, EVS(f)->line + 1);
    PUSHW(f, cmd[1]);
    return 3;
}

// 0x800A0EAC
/* Script command "} EndLoop": pops count and line; a count of 0xFF loops forever, otherwise it is decremented. While it
 * is not 0 the script jumps back to the line (returns 0) and both are pushed again; at 0 the loop ends (3). */
int func_800A0EAC(const u8 *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    u32 cnt, line, n;

    f->sp--;
    cnt = STK(f, f->sp);
    f->sp--;
    line = STK(f, f->sp);
    n = cnt;
    if ((u8)cnt != 0xFF) {
        n = cnt - 1;
    }
    n &= 0xFF;
    if (n == 0) {
        return 3;
    }
    s->line = line;
    s->pc = (u8 *)s->base + (s16)line * 4 + 4;
    PUSHW(f, (s16)line);
    PUSHW(f, n);
    return 0;
}

/* Puts the slot into the wait state 0x1B for `frames` frames (the old state is pushed below the counter). */
#define EV_WAIT(f, frames) do { PUSHW(f, (f)->state); (f)->state = 0x1B; PUSHW(f, frames); } while (0)

// 0x800A0F6C
/* Script command "Wait (a * 1/10 sec)": waits 2 * a frames; returns 4 (next command in the next frame). */
int func_800A0F6C(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    EV_WAIT(f, n * 2);
    return 4;
}

// 0x800A0FB8
/* Script command "Wait (a seconds)": waits 20 * a frames; returns 4. */
int func_800A0FB8(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    EV_WAIT(f, n * 20);
    return 4;
}

// 0x800A100C
/* Script command "Wait (a frames)"; returns 4. */
int func_800A100C(const u8 *cmd, Fsm *f)
{
    EV_WAIT(f, cmd[1]);
    return 4;
}

// 0x800A1058
/* Script command "Var(a) += b"; returns 3. */
int func_800A1058(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] += cmd[2];
    return 3;
}

// 0x800A1084
/* Script command "Var(c) = Var(a) + Var(b)"; returns 3. */
int func_800A1084(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[3]] = D_800D28A0[cmd[1]] + D_800D28A0[cmd[2]];
    return 3;
}

// 0x800A10BC
/* Script command "Var(a) = Random(0 -> b)"; returns 3. */
int func_800A10BC(const u8 *cmd, Fsm *f)
{
    u16 r = func_8004F924();

    D_800D28A0[cmd[1]] = r % (u32)(cmd[2] + 1);
    return 3;
}

// 0x800A1118
/* Script command "Var(a) -= b"; returns 3. */
int func_800A1118(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] -= cmd[2];
    return 3;
}

// 0x800A1144
/* Script command "Var(a) = b"; returns 3. */
int func_800A1144(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] = cmd[2];
    return 3;
}

// 0x800A1160
/* Script command "Var(a) -> Var(b)" (copies Var(a) into Var(b)); returns 3. */
int func_800A1160(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[2]] = D_800D28A0[cmd[1]];
    return 3;
}

// 0x800A1188
/* Script command "Set Flag(a)"; returns 3. */
int func_800A1188(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    D_800D29A8[n >> 5] |= 1 << (n & 0x1F);
    return 3;
}

// 0x800A11C0
/* Script command "Clear Flag(a)"; returns 3. */
int func_800A11C0(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    D_800D29A8[n >> 5] &= ~(1 << (n & 0x1F));
    return 3;
}

// 0x800A11FC
/* Script command "Toggle Flag(a)"; returns 3. */
int func_800A11FC(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];
    u32 bit = 1 << (n & 0x1F);

    if (D_800D29A8[n >> 5] & bit) {
        D_800D29A8[n >> 5] &= ~bit;
    } else {
        D_800D29A8[n >> 5] |= bit;
    }
    return 3;
}

// 0x800A1278
/* Script command "Start event (a)": starts script a of the piece in a new slot of the list D_800D2AA0; returns 3. */
int func_800A1278(const u8 *cmd, Fsm *f)
{
    func_800A1F50(EVS(f)->piece, D_800D2AA0, cmd[1], 0, 0);
    return 3;
}

// 0x800A12B0
/* Script command "Never run event (a)": sets the command count of script a of the piece to 0; returns 3. */
int func_800A12B0(const u8 *cmd, Fsm *f)
{
    PIECE_SCRIPT(EVS(f)->piece, cmd[1])[0] = 0;
    return 3;
}

// 0x800A12D8
/* Script command "Stop event (a)": removes every slot of the list D_800D2AA0 that runs event script a (flags 0x0Caa) of
 * the same map cell. Returns 2 when a is 0xFF or the calling slot itself is one of them, else 3. */
int func_800A12D8(const u8 *cmd, Fsm *f)
{
    SlotQueue *q;
    EvScript *s;
    FileSlot *it;
    int r;

    if (cmd[1] == 0xFF) {
        return 2;
    }
    q = D_800D2AA0;
    s = EVS(f);
    r = 3;
    it = q->head;
    q->cur = it;
    while (it != NULL) {
        u16 fl = it->flags;

        if ((fl & 0xFF00) == 0xC00 && (fl & 0xFF) == cmd[1] && ((EvScript *)it->request)->cell == s->cell) {
            if (it == (FileSlot *)f) {
                r = 2;
            } else {
                func_80050814((u32)D_800D2AA0, it);
            }
        }
        q = D_800D2AA0;
        if (q->cur != NULL) {
            q->cur = q->cur->next;
        }
        it = ((SlotQueue *)D_800D2AA0)->cur;
    }
    return r;
}

// 0x800A13F0
/* Makes the slot run script n of its piece from command `line`. Returns 2 when the line is past the end, else 0. */
int func_800A13F0(const u8 *cmd, Fsm *f, int n, int line)
{
    EvScript *s = EVS(f);
    u16 *scr = PIECE_SCRIPT(s->piece, (u16)n);

    if ((u16)line >= scr[0]) {
        return 2;
    }
    s->base = scr;
    s->pc = (u8 *)scr + (u16)line * 4 + 4;
    s->line = line;
    s->num = n;
    return 0;
}

// 0x800A144C
/* Script command "Goto event (a)": continues with script a from its first command. */
int func_800A144C(const u8 *cmd, Fsm *f)
{
    return func_800A13F0(cmd, f, cmd[1], 0);
}

/* Jump to `line` of the running script: 3 (no jump) when the line is past the end of the script, else 0. */
#define EV_GOTO_LINE(s, ln)                                              \
    do {                                                                 \
        if (PIECE_SCRIPT((s)->piece, (s)->num)[0] < (u16)(ln)) {         \
            return 3;                                                    \
        }                                                                \
        (s)->line = (ln);                                                \
        (s)->pc = (u8 *)(s)->base + (u16)(ln) * 4 + 4;                   \
        return 0;                                                        \
    } while (0)

// 0x800A1470
/* Script command "if Var(a) = b, goto line c". */
int func_800A1470(const u8 *cmd, Fsm *f)
{
    u32 line = cmd[3];
    EvScript *s = EVS(f);

    if (D_800D28A0[cmd[1]] == cmd[2]) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A14E8
/* Script command "if Var(a) <> b, goto line c". */
int func_800A14E8(const u8 *cmd, Fsm *f)
{
    u32 line = cmd[3];
    EvScript *s = EVS(f);

    if (D_800D28A0[cmd[1]] != cmd[2]) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A1568
/* Script command "if Flag(a) = SET, goto line b". */
int func_800A1568(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];
    EvScript *s = EVS(f);
    u32 line = cmd[2];

    if (EV_FLAG(n)) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A15FC
/* Script command "if Flag(a) = CLEAR, goto line b". */
int func_800A15FC(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];
    EvScript *s = EVS(f);
    u32 line = cmd[2];

    if (!EV_FLAG(n)) {
        EV_GOTO_LINE(s, line);
    }
    return 3;
}

// 0x800A1688
/* Script command "Goto if Flag(a) = b, event c": continues with script c when flag a has the state b, else returns 3. */
int func_800A1688(const u8 *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd[1]);
    u16 hit;

    if (cmd[2] == 1) {
        hit = set;
    } else {
        hit = !set;
    }
    if (!hit) {
        return 3;
    }
    return func_800A13F0(cmd, f, cmd[3], 0);
}

// 0x800A1718
/* Script command "Start Anim a": starts the loop script of animation a when it is powered (>= 0x80); returns 3. */
int func_800A1718(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];
    u8 *piece = EVS(f)->piece;

    if (PIECE_ANIMS(piece)[n].power >= 0x80) {
        func_800A20B8(piece, D_800D2AA0, n);
    }
    return 3;
}

// 0x800A1774
/* Script command "Force Anim a": powers animation a (0x80) and starts its loop script; returns 3. */
int func_800A1774(const u8 *cmd, Fsm *f)
{
    EvScript *s = EVS(f);

    PIECE_ANIMS(s->piece)[cmd[1]].power = 0x80;
    func_800A20B8(s->piece, D_800D2AA0, cmd[1]);
    return 3;
}

// 0x800A17D0
/* Script command "Frame L:a, H:b, wait(c)": sets the uv reference of the slot's animation to a | b << 8 and waits c
 * frames; returns 4. */
int func_800A17D0(const u8 *cmd, Fsm *f)
{
    EVS(f)->anim->uv = cmd[1] + (cmd[2] << 8);
    EV_WAIT(f, cmd[3]);
    return 4;
}

/* Stops the loop slot of an animation that lost its power: drops a pending wait and parks the slot in state 0x19. */
#define ANIM_PARK(r)                                                     \
    do {                                                                 \
        Fsm *sl_ = (r)->slot;                                            \
        if (sl_->state == 0x1B) {                                        \
            sl_->sp--;                                                   \
            sl_ = (r)->slot;                                             \
            sl_->sp--;                                                   \
            sl_->state = STK(sl_, sl_->sp);                              \
        }                                                                \
        (r)->slot->state = 0x19;                                         \
    } while (0)

// 0x800A1838
/* Script command "Anim(a).Power += b": when the power crosses 0x80 upwards the loop is resumed (state 0x1A) or
 * started; returns 4. */
int func_800A1838(const u8 *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    AnimRec *r = &PIECE_ANIMS(s->piece)[cmd[1]];
    u16 old = r->power;
    u16 v = old + cmd[2];

    r->power = v;
    if (old < 0x80 && v >= 0x80) {
        if (r->slot != NULL) {
            r->slot->state = 0x1A;
        } else {
            func_800A20B8(s->piece, D_800D2AA0, cmd[1]);
        }
    }
    return 4;
}

// 0x800A18D4
/* Script command "Anim(a).Power -= b": when the power crosses 0x80 downwards the loop slot is parked; returns 4. */
int func_800A18D4(const u8 *cmd, Fsm *f)
{
    AnimRec *r = &PIECE_ANIMS(EVS(f)->piece)[cmd[1]];
    u16 old = r->power;
    u16 v = old - cmd[2];

    r->power = v;
    if (old >= 0x80 && v < 0x80 && r->slot != NULL) {
        ANIM_PARK(r);
    }
    return 4;
}

// 0x800A1994
/* Power value with a chance: a value below 100 is a percentage, it becomes 0x80 (on) with that probability and stays
 * as it is otherwise; values of 100 and more are returned unchanged. */
u16 func_800A1994(u32 v)
{
    u16 x = v;

    if (x < 100) {
        if (x < (s16)((u16)func_8004F924() % 100 + 1)) {
            return x;
        }
        x = 0x80;
    }
    return x;
}

// 0x800A1A24
/* Script command "Anim(a).Power = b" (a = 0xFF: the slot's own animation; b < 100 is a chance, see func_800A1994):
 * parks the loop when the power drops below 0x80, resumes or starts it when it rises to 0x80; returns 4. */
int func_800A1A24(const u8 *cmd, Fsm *f)
{
    EvScript *s = EVS(f);
    AnimRec *r;
    u32 wasOff;
    u16 v;

    if (cmd[1] == 0xFF) {
        r = s->anim;
        if (r == NULL) {
            return 4;
        }
    } else {
        r = &PIECE_ANIMS(s->piece)[cmd[1]];
    }
    wasOff = r->power < 0x80;
    v = func_800A1994(cmd[2]);
    r->power = v;
    if (!wasOff) {
        if (v < 0x80 && r->slot != NULL) {
            ANIM_PARK(r);
        }
    } else if (v >= 0x80) {
        if (r->slot != NULL) {
            r->slot->state = 0x1A;
        } else {
            func_800A20B8(s->piece, D_800D2AA0, cmd[1]);
        }
    }
    return 4;
}

// 0x800A1B80
/* Script command "Frame L:a, H:b, wait(Random(c))": sets the uv reference like 0x6A and waits 1 + one of the random
 * bytes Var(0..3) (c = 3, 7, 15, other); returns 4. */
int func_800A1B80(const u8 *cmd, Fsm *f)
{
    u32 v;

    EVS(f)->anim->uv = cmd[1] + (cmd[2] << 8);
    switch (cmd[3]) {
    case 3:
        v = D_800D28A0[0];
        break;
    case 7:
        v = D_800D28A0[1];
        break;
    case 15:
        v = D_800D28A0[2];
        break;
    default:
        v = D_800D28A0[3];
        break;
    }
    EV_WAIT(f, v + 1);
    return 4;
}

// 0x800A1C64
/* Script command "Reset Animation a": copies the base uv reference of animation a back; returns 4. */
int func_800A1C64(const u8 *cmd, Fsm *f)
{
    AnimRec *r = &PIECE_ANIMS(EVS(f)->piece)[cmd[1]];

    r->uv = r->uvBase;
    return 4;
}

// 0x800A1C98
/* Script command "Turn on full debugging": sets the debug word of the script; returns 3. */
int func_800A1C98(const u8 *cmd, Fsm *f)
{
    EVS(f)->debug = 1;
    return 3;
}

// 0x800A1CAC
/* State function of a script slot. State 0x19: a parked loop waits until its animation is powered again (then 3).
 * State 0x1B: counts down the wait pushed by the wait commands, then pops the old state. States 3 / 0x1A run commands
 * through the handler table D_800D0D78 (at most 0x100 per frame) until one waits (1, 4) or ends the script (2).
 * Returns 0 while running, 2 when the slot is done (the animation's slot link is cleared then). */
s16 HandleGameCommands(Fsm *f)
{
    EvScript *s = EVS(f);
    s16 budget = 0x100;
    int r;

    switch (f->state) {
    case 0x19:
        if (s->anim == NULL || s->anim->power < 0x80) {
            return 0;
        }
        f->state = 3;
        return 0;
    case 3:
    case 0x1A:
        break;
    case 0x1B: {
        u16 sp = f->sp;
        u16 v;

        f->sp = sp - 1;
        v = STK(f, (u16)(sp - 1)) - 1;
        if (v == 0) {
            f->sp = sp - 2;
            f->state = STK(f, (u16)(sp - 2));
        } else {
            f->sp = sp;
            STK(f, (u16)(sp - 1)) = v;
        }
        return 0;
    }
    default:
        goto done;
    }
    while (s->line < s->base[0]) {
        u8 *cmd = s->pc;
        u32 op = cmd[0];

        if (op >= 0x82) {
            sprintf(D_800D29C8, D_8008DE58, s->num, s->line, op, s->pc[1], s->pc[2], s->pc[3]);
            r = 3;
        } else {
            r = D_800D0D78[op](cmd, f);
        }
        if (--budget < 0) {
            return 2;
        }
        switch (r & 0xF) {
        case 1:
            return 0;
        case 2:
            goto done;
        case 3:
            s->pc += 4;
            s->line++;
            break;
        case 4:
            s->pc += 4;
            s->line++;
            return 0;
        }
    }
done:
    if (s->anim != NULL) {
        s->anim->slot = NULL;
    }
    return 2;
}

// 0x800A1EF0
/* Slot callback of a script: returns 2 (done) when the map cell of its piece is gone (low nibble 0xF), else runs the
 * script with HandleGameCommands. */
int func_800A1EF0(Fsm *f)
{
    if ((((u32 *)D_80010000)[EVS(f)->cell] & 0xF) == 0xF) {
        return 2;
    }
    return HandleGameCommands(f);
}

// 0x800A1F50
/* Starts script n of a map piece in a new slot (state 3, flags 0x0Cnn, 0x0Dnn for an animation loop) of the slot list
 * `queue`, with the position `pos` (3 words, NULL = 0) and the animation record `anim` (it gets the slot link).
 * Returns 1 when the piece has no such script (n = 0xFF, NULL or empty), 2 when no slot is free, else 0. */
s16 func_800A1F50(void *map, void *queue, int n, const void *pos, AnimRec *anim)
{
    u8 *p = map;
    s16 k = n;
    FileSlot *slot;
    EvScript *s;
    u16 *scr;

    if (k == 0xFF || PIECE_SCRIPT(p, k) == NULL || PIECE_SCRIPT(p, k)[0] == 0) {
        return 1;
    }
    slot = func_80050364((FileCb)func_800A1EF0, -1);
    if (slot == NULL) {
        return 2;
    }
    slot->state = 3;
    if (anim == NULL) {
        slot->flags = k | 0xC00;
    } else {
        slot->flags = k | 0xD00;
    }
    s = (EvScript *)slot->request;
    scr = PIECE_SCRIPT(p, k);
    s->base = scr;
    s->pc = (u8 *)scr + 4;
    s->line = 0;
    s->num = n;
    s->piece = p;
    s->anim = anim;
    s->cell = ((MapObj *)p)->f02;
    if (anim != NULL) {
        anim->slot = (Fsm *)slot;
    }
    if (pos == NULL) {
        s->pos[0] = 0;
        s->pos[1] = 0;
        s->pos[2] = 0;
    } else {
        s->pos[0] = ((const s32 *)pos)[0];
        s->pos[1] = ((const s32 *)pos)[1];
        s->pos[2] = ((const s32 *)pos)[2];
    }
    s->debug = 0;
    func_800507C8((u32)queue, slot);
    return 0;
}

// 0x800A20B8
/* Starts the loop script of animation idx of a piece unless it already runs (3); 1 when it has none (>= 0x100). */
s16 func_800A20B8(void *piece, void *queue, int idx)
{
    AnimRec *r = &PIECE_ANIMS(piece)[(s16)idx];

    if (r->slot != NULL) {
        return 3;
    }
    if (r->script >= 0x100) {
        return 1;
    }
    return func_800A1F50(piece, queue, (s16)r->script, 0, r);
}

// 0x800A2130
/* Starts event script c for an object (enemy, 3D object, ...): the piece is the one of the map cell in halfword 0x2A of
 * the object, the object's first 3 words are the position. Returns 1 for c = 0xFF or no piece, else func_800A1F50's
 * result. */
int func_800A2130(void *obj, void *p, u32 c)
{
    s16 n = c;
    u32 k;

    if (n == 0xFF) {
        return 1;
    }
    k = ((u32 *)D_80010000)[*(s16 *)((u8 *)obj + 0x2A)] & 0xF;
    if (k == 0xF) {
        return 1;
    }
    return func_800A1F50(MAP_OBJ(k), p, n, obj, 0);
}

// 0x800A21C4
/* Resolves the start power of every animation of a piece (func_800A1994) and starts the loops that are powered. */
void func_800A21C4(void *piece)
{
    AnimRec *r = PIECE_ANIMS(piece);
    s16 i;

    for (i = 0; i < PIECE_ANIM_COUNT(piece); i++, r++) {
        u16 v = func_800A1994(r->power);

        r->power = v;
        if (v >= 0x80) {
            func_800A20B8(piece, D_800D2AA0, i);
        }
    }
}

// 0x800A2264
/* Starts the scripts of a newly loaded piece: script 0 always, then 1 / 3 / 5 by the mission state bits 1 / 4 / 2 of
 * the level D_800D28C7. */
void func_800A2264(void *piece)
{
    int m;

    func_800A1F50(piece, D_800D2AA0, 0, 0, 0);
    m = func_800A23E4(D_800D28C7[0]);
    if (m & 1) {
        func_800A1F50(piece, D_800D2AA0, 1, 0, 0);
    }
    if (m & 4) {
        func_800A1F50(piece, D_800D2AA0, 3, 0, 0);
    }
    if (m & 2) {
        func_800A1F50(piece, D_800D2AA0, 5, 0, 0);
    }
}

// 0x800A2328
/* Starts script n in every loaded world object (word 4 == 0). */
void func_800A2328(int n)
{
    u16 i;

    for (i = 0; i < D_8007C75C; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o != NULL && *(u32 *)&o->f04 == 0) {
            func_800A1F50(o, D_800D2AA0, (s16)n, 0, 0);
        }
    }
}

// 0x800A23E4
/* Mission state bits of a level: 1 / 2 = not done / done (bit 0x1000 of its entry in D_800D0AEC), 0x20 = no mission
 * running (D_800D28C2 == 0), 0x10 = a mission runs, 8 instead of 0x10 when it is overdue (D_800D28F7 < D_800D28C2) and
 * the level is not the current one, 0x40 = current level, 4 instead of 1 / 2 when the current level has a mission.
 * During the attract replay states (Core_State 12, 13) always 0x54. */
int func_800A23E4(u32 level)
{
    u16 found = 0;
    u32 fl = 0;
    u16 i;
    u32 cur;

    for (i = 0; i < 0x18; i++) {
        u16 e = D_800D0AEC[i * 2];

        if ((u16)level == (e & 0xFF)) {
            found = e;
        }
    }
    cur = (u16)level == D_800D2768[0];
    if (D_800D28C2 == 0) {
        fl |= 0x20;
    } else {
        fl |= 0x10;
        if (D_800D28F7 < D_800D28C2 && !cur) {
            fl = (fl & ~0x10) | 8;
        }
    }
    if (found & 0x1000) {
        fl |= 2;
    } else {
        fl |= 1;
    }
    if (cur) {
        fl |= 0x40;
        if (D_800D28C2 != 0) {
            fl = (fl & ~3) | 4;
        }
    }
    if ((u32)(Core_State - 12) < 2) {
        fl = 0x54;
    }
    return fl;
}

// 0x800A2508
/* Clears the script variables Var(lo..hi). */
void func_800A2508(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        D_800D28A0[i] = 0;
    }
}

// 0x800A2548
/* Clears the script flags Flag(lo..hi). */
void func_800A2548(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        D_800D29A8[i >> 5] &= ~(1 << (i & 0x1F));
    }
}
