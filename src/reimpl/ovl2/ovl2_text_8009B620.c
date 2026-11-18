/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables */
/* OVERLAY2.OVL 0x8009B620-0x800A4600: screen flashes, minimap, HUD and misc game helpers. */
#include "ovl2.h"

// 0x8009B620
/* Tests whether the id in halfword 1 of the actor's flag block is listed in the 0xFFFF terminated table D_800CF280. */
u16 IsActorIdListed(Actor *a)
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
void SetNearClipDistance(u32 v)
{
    D_800D08E8 = v;
}

// 0x8009B6A4
/* When the value equals D_800D08E8, clears D_800D08E8 and sets D_800D0724 to -1. */
void ResetNearClipIfMatches(int v)
{
    if (v == D_800D08E8) {
        D_800D08E8 = 0;
        D_800D0724 = -1;
    }
}

// 0x8009B6D0
/* Stores the halfword in D_800D0718. */
void SetHudBlendValue(int v)
{
    D_800D0718 = v;
}

// 0x8009B6E0
/* Random byte in the range lo..hi (inclusive). */
u8 RandomByteInRange(u8 lo, u8 hi)
{
    u16 n = (u8)hi - (u8)lo + 1;
    u16 r = GetRandomNumber();

    return lo + (unsigned)r % (unsigned)n;
}

// 0x8009B74C
/* Starts flash record `idx`: lasts `timer` frames (3 when negative), 4 fills, random colour ranges per channel. */
void StartScreenFlash(int idx_, int timer_, int rLo, int rHi, int gLo, int gHi, int bLo, int bHi)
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
 * screen with it through QueueFlatQuad while fills are left; counts the timer down. */
void UpdateScreenFlash(u8 idx)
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

            r->r = RandomByteInRange(r->rLo, r->rHi);
            r->g = RandomByteInRange(r->gLo, r->gHi);
            r->b = RandomByteInRange(r->bLo, r->bHi);
            if (idx == 0 && r->count > 0) {
                rect.x = 0;
                rect.y = 0;
                rect.w = 0x140;
                rect.h = 0xF0;
                col[0] = r->r;
                col[1] = r->g;
                col[2] = r->b;
                QueueFlatQuad(out, &rect, col, 0x800);
                r->count--;
            }
        }
        (*timer)--;
    }
}

// 0x8009B8D0
/* Writes the 4 bit value `val` into nibble (x & 3) of the halfword at cell x / 4 of row y in the minimap buffer
 * (level data + 0x9800, 8 halfwords per row). */
void SetMinimapNibble(s16 x, s16 y, s16 val)
{
    u16 sh = 0;
    u16 *p = (u16 *)((u8 *)LevelDataBase + 0x9800) + x / 4 + y * 8;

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
int BuildMinimapBuffer(void)
{
    if (LevelDataBase != 0) {
        Vec3 pos;
        u32 *scene;
        u32 *map = (u32 *)OverlayLoadArea;
        u16 *out;
        u32 cx, cz, px, pz;
        u16 n = 0;
        u32 acc = 0;
        u16 row, col;
        int dx, dz;
        u16 *tex;
        Rect rect;

        RootCounterSamples[0] = GetRCnt(0xF2000001);
        RootCounterSamples[1] = 0;
        scene = (u32 *)CurrentScene[0]->field38;
        GetCurrentLevelStartWorldPos(&pos);
        cx = (u32)pos.x >> 15;
        cz = (u32)pos.z >> 15;
        out = (u16 *)((u8 *)LevelDataBase + 0x9800);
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
        SetMinimapNibble(0xF, 0xF, 0xF);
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
        tex = GetTextureListA(6);
        rect.x = tex[0];
        rect.y = tex[1] + 0x20;
        rect.w = 8;
        rect.h = 0x20;
        LoadImage(&rect, (u8 *)LevelDataBase + 0x9800);
        DrawSync(0);
    }
    return 2;
}

// 0x8009BC20
/* Minimap scroll animation: adds the step D_800D275C to the phase D_800D275E; below 0 both are cleared, above ONE the phase
 * is clamped, the step reversed and the callback D_800D0730 called. */
void UpdateMinimapScroll(void)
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
void StartMinimapScroll(MapScrollCb cb)
{
    D_800D0730 = cb;
    D_800D275C = 0x100;
}

// 0x8009BCD0
/* Draws the rotating minimap disc and its cursor arrow when bit 2 of the actor's flags is set: the disc texture is
 * placed with the screen offset moved by the map scroll (D_800D2758 / D_800D275A) rotated by the angle at p + 0x12,
 * the arrow is drawn twice (coloured, then grey) and its primitive gets bit 1 of byte 7 set. */
void DrawMinimapDisc(Actor *a, int b, u8 *p)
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

        same = (u16)(GetMissionTableByte() ^ GetCurrentLevelId()) == 0;
        ang = *(u16 *)(p + 0x12);
        rot[0] = 0;
        rot[1] = 0;
        rot[2] = 0;
        tex = GetTextureOffset(6);
        QueueTexturedQuad(out, &D_800D08EC, tex + 0x4A0, D_800D08F4, 0x800);
        s = D_800D2758;
        c = SineTable[((s16)ang + 0x400) & 0xFFF];
        t = D_800D275A;
        SetScreenOffset((s16)((((s * c + t * SineTable[ang & 0xFFF]) * 2) >> 12) + 0x10A),
                            (s16)(0xB0 - (((t * c - s * SineTable[ang & 0xFFF]) * 2) >> 12)));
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
            rot[2] = ang + GetVectorAngle(D_800D2758, D_800D275A) + 0x800;
            ofs = 0x4A;
            scale = 0x400;
        }
        DrawRotatedTexturedQuad(out, rot, rgb, tex + (ofs << 4), scale, 0x100);
        SetScreenOffset(0x10A, 0xB0);
        rgb[0] = 0x46;
        rgb[1] = 0x46;
        rgb[2] = 0x46;
        rot[2] = (ang + 0x800) & 0xFFF;
        DrawRotatedTexturedQuad(out, rot, rgb, tex + 0x40, 0x1000, 0x100);
        prim = out[0];
        SetDefaultScreenOffset();
        if (prim != 0) {
            prim[7] |= 2;
        }
    }
}

// 0x8009BFB4
/* Draws `count` texture quads of the HUD in a row (x = 0x5A + 4 * i, y = 0x24), all with the picture `base` of the
 * texture page 2. */
void DrawHudQuadRow(int count, int base)
{
    int i = 0;
    u8 *tex = GetTextureOffset(2);
    void *out[2];
    s16 n = count;

    tex += (s16)base * 16;
    if (n > 0) {
        do {
            QueueTexturedQuadAt(out, (s16)(i * 4 + 0x5A), 0x24, (const TexRect *)tex, D_80069DEC, 0);
            i = (s16)(i + 1);
        } while (i < n);
    }
}

// 0x8009C068
/* Draws a gouraud text box frame piece for the box record `slot` (D_800D080C): takes a 0x28 byte primitive, fills its
 * vertices from the picture record chosen by D_800D0794 and its colour from colA + (colB - colA) * blend / 256, sizes the
 * quad with the width record of D_800D0734 scaled by blend / 256 and links it into the ordering table. */
void DrawHudBoxFrame(int slot, int blend, u8 *pics, u8 *colA, u8 *colB)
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
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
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
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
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
 * (frame = EffectModeBits & 3, +3 on level 2). *out gets the primitive or NULL; returns `out`. */
void **AddHudTexturedQuad(void **out, u8 *base)
{
    u8 *prim = 0;

    if (D_8006A098 + 0xA8 < D_8006A09C) {
        int idx;
        u8 *rec;
        int x0, y0, dw, dh;

        prim = (u8 *)D_8006A098;
        D_8006A098 = (u32)(prim + 0x28);
        D_80069FC8++;
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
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
 * at `box`, each a quad from AddHudTexturedQuad; the colour is yellow-ish green (flag 0) or blue (flag != 0). */
void DrawHudBar(FlashRec *box, int value, u8 *pics, int flag)
{
    int v = (s16)value;
    int full = v / 60;
    int rest = v - full * 60;
    u8 *rec;
    int idx;
    int cell, ht;
    int lit = 0x78;
    u8 *prim;

    idx = EffectModeBits[0] & 3;
    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    rec = pics + D_800D074C[idx] * 16;
    cell = ((int)rec[4] - rec[0] - 10) / 6;
    ht = (int)rec[9] - rec[1] - 1;
    if ((u8)full != 0) {
        void *p;

        AddHudTexturedQuad(&p, pics);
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

        AddHudTexturedQuad(&p, pics);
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
void DrawHudClock(int x, int y)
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
    tex = GetTextureOffset(7);
    for (i = 0; i < 5; i++) {
        if (digit[i] >= 0) {
            int dx = D_800D08F8[i];

            if (digit[i] == 1) {
                dx += 3;
            }
            DrawTexturedSpriteDefaultColour((s16)(x + dx), (s16)(y + 6), (const TexRect *)(tex + digit[i] * 16 + 0xF0));
        }
    }
}

// 0x8009CA20
/* Stores the value in D_800D0720. */
void SetHudLeftPicture(int v)
{
    D_800D0720 = v;
}

// 0x8009CA30
/* Sets D_800D0724 to the value, or to -1 on the levels 2 and 9 (CurrentLevelNumber). */
void SetHudRightPicture(int v)
{
    u8 lvl = CurrentLevelNumber[0];

    if (lvl == 2 || lvl == 9) {
        D_800D0724 = -1;
    } else {
        D_800D0724 = v;
    }
}

// 0x8009CA70
/* Draws the two HUD pictures selected by D_800D0720 (left, at x = 19) and D_800D0724 (right, right aligned to x = 300);
 * -1 = none; the picture block comes from D_800D0800 by the frame number (+3 on level 2). */
void DrawHudPictures(u8 *pics)
{
    void *out[2];
    int idx;

    if (D_800D0720 != -1) {
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        QueueTexturedQuadAt(out, 0x13, 0x14, (const TexRect *)(pics + D_800D0800[idx] * 16 + D_800D0720 * 16), D_80069DEC, 0);
    }
    if (D_800D0724 != -1) {
        u8 *rec;

        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = pics + D_800D0800[idx] * 16 + D_800D0724 * 16;
        QueueTexturedQuadAt(out, 0x12C - (rec[4] - rec[0]), 0x14, (const TexRect *)rec, D_80069DEC, 0);
    }
}

// 0x8009CBC0
/* Draws the HUD clock at x, y and then the two box records 5 and 6 of D_800D080C as texture quads moved by x, y
 * (picture block from D_800D0734 by the frame number, +3 on level 2). */
void DrawHudClockAndBoxes(u8 *pics, int x, int y)
{
    int i;
    void *out[2];

    DrawHudClock((s16)x, (s16)y);
    i = 5;
    do {
        FlashRec *box = &D_800D080C[(s16)i];
        s16 *sel = (s16 *)((u8 *)D_800D0734 + (s16)i * 12);
        int idx = EffectModeBits[0] & 3;

        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        QueueTexturedQuadAt(out, (s16)(box->x + x), (s16)(box->y + y), (const TexRect *)(pics + sel[idx] * 16), (const u8 *)box, box->flags);
        i = (s16)(i + 1);
    } while (i < 7);
}

// 0x8009CD04
/* Draws the string in font 0xFF centred on x = 160 and at y = 26 - D_800D275E * 250 / ONE (a slide-in scroll). */
void DrawSlidingTitle(const void *str)
{
    Rect r;

    MeasureText(0xFF, str, &r);
    DrawText(0xFF, (s16)(0xA0 - r.w / 2), 0x1A - (D_800D275E * 250) / ONE, str);
}

// 0x8009CDA0
/* Slide-in of the HUD frames: three frames in a column (x = 36 + 62 * i, y = 59 + 16 * i - slide) and two more, all
 * moved by the scroll phase D_800D275E * 250 / ONE through DrawModelAsPicture. */
void DrawHudFrameSlideIn(void)
{
    int x = 0x24;
    int y = (D_800D275E * 250) / ONE + 0x3B;
    int i;

    for (i = 0; i < 3; i++) {
        DrawModelAsPicture(0x9B, (s16)x, (s16)y, 5);
        x += 0x3E;
        y += 0x10;
    }
    DrawModelAsPicture(0x9C, (D_800D275E * 250) / ONE + 0x1C, 0x2E, 5);
    DrawModelAsPicture(0x76, 0x64, (D_800D275E * 250) / ONE + 0x16, 5);
}

// 0x8009CEC0
/* Draws the five HUD counters (items of the level state block) below each other: an icon from the picture block
 * and the value printed with "%d"; the whole column slides in with the scroll phase D_800D275E. */
void DrawHudCounters(u8 *pics)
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
            if (AreaVariant[0] == 1) {
                val = AreaVariant[0x54];
                pic = 0x5D;
                rgb = D_800D0900;
                base = 6;
            } else if (AreaVariant[0] == 2) {
                val = AreaVariant[0x65];
                pic = 0x5C;
                base = 4;
            } else {
                val = AreaVariant[0x61];
                pic = 0x5A;
                base = 4;
            }
            break;
        case 4:
            if (AreaVariant[0] == 1) {
                val = AreaVariant[0x62];
                pic = 0x5D;
                rgb = D_800D0904;
                base = 6;
            } else if (AreaVariant[0] == 2) {
                val = AreaVariant[0x6C];
                pic = 0x57;
                base = 4;
            } else {
                val = AreaVariant[0x60];
                pic = 0x5B;
                base = 5;
            }
            break;
        }
        y = (s16)(i * 30 + 0x40);
        QueueSpriteQuad(out, (s16)(slide + base + 0xFA), y, (const TexRect *)(pics + pic * 16), rgb);
        sprintf(buf, D_8008D3DC, val);
        DrawText(1, (s16)(slide + 0x118), y, buf);
    }
}

// 0x8009D0E8
/* Draws a vertical gauge of ten cells at x, growing upwards from y + 90 (9 pixels per cell): first the empty cell
 * row, then v1 as v1 / 15 full cells plus one part cell (v1 % 15) / 3 in the colour `rgb`, then the same for v2
 * on top of it. */
void DrawHudGauge(u8 *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y)
{
    u8 *tex;
    u16 i;
    u16 whole, part;
    int idx = EffectModeBits[0] & 3;
    int pass;
    void *out0[2];
    void *out1[2];

    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    tex = pics + D_800D07A0[idx] * 16;
    for (i = 0; i < 10; i++) {
        QueueTexturedQuadAt(out0, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)tex, D_800D0908, 0x800);
    }
    for (pass = 0; pass < 2; pass++) {
        u16 v = pass == 0 ? v1 : v2;

        whole = v / 15;
        part = (v % 15) / 3;
        i = 0;
        if (whole != 0) {
            for (i = 0; i < whole; i++) {
                QueueTexturedQuadAt(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)(tex + 0x10), rgb, 0x800);
            }
        }
        if (part != 0) {
            QueueTexturedQuadAt(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), (const TexRect *)(tex - ((part << 4) - 0x60)), rgb, 0x800);
        }
    }
}

// 0x8009D3FC
/* Selects the HUD message colour set 1..4 (pointer D_800D0714 -> D_800D0704 / 08 / 0C / 10), stores the id in
 * D_800D071D and the value 0x50 in D_800D071C. */
void SelectHudMessageColours(u16 id)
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
void UpdatePlayerHudGauge(u8 *pics, Actor *a)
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
        DrawHudGauge(pics, D_800D0714, cur, D_800D071A, 0x10, 0x3C);
        D_800D071C--;
    } else {
        D_800D071A = 0;
    }
}

// 0x8009D6F8
/* Draws the four frame pieces of the HUD boxes listed in D_800D090C (the entry 4 only while D_800D3E30 > 0): one black
 * textured quad per box, sized by the picture record of the box and placed at the box position; stops when the
 * primitive buffer is full. */
void DrawHudBoxFrames(void)
{
    u8 *pics = GetTextureOffset(5);
    u8 *icon = (u8 *)GetTextureOffset(6) + 0x170;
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
        idx = EffectModeBits[0] & 3;
        sel = (s16 *)((u8 *)D_800D0734 + D_800D090C[i] * 12);
        if (AreaVariant[0] == 2) {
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
void DrawHudPictureScaled(u8 *pics, int x, int y, u16 scale)
{
    Rect r;
    void *out0[2];
    void *out1[2];
    u8 *tex;
    int idx = EffectModeBits[0] & 3;

    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    tex = pics + D_800D0788[idx] * 16;
    r.x = x;
    r.y = y;
    r.w = tex[4] - tex[0];
    r.h = ((tex[9] - tex[1]) * (u16)scale) >> 12;
    if (D_800D28C2 != 0 && (D_800D28C6 & 2)) {
        QueueTexturedQuad(out0, &r, tex + 0x10, D_80069DEC, 0x800);
        if (D_800D28C2 < 2) {
            PlaySoundFlat(0x16);
        }
    }
    QueueTexturedQuad(out1, &r, tex, D_80069DEC, 0);
}

// 0x8009DAFC
/* Draws the in game HUD of an actor (player 1 or 2 by flag bit 2 of the actor) when bit 4 of D_800D2A94 is set: the five
 * flash / fade boxes (D_800D080C records, each drawn with the sprite of the row D_800D0734 selected by the player and the
 * round), the energy bar group (UpdatePlayerHudGauge, DrawHudPictureScaled), the health / damage bars with the blend values derived from
 * D_800D0718 and the actor values (DrawHudBoxFrame; this counter is moved towards the target by an eighth of the difference
 * per frame), the boss / target bars of D_800D08E8, the gauge DrawHudBar, the picture rows, the spinning model, the info
 * sprites of the levels 0, 0x10, 0x11 (frame of four sprites, DrawMinimapDisc) and the two status icons (blinking for 10
 * frames after a change) in the lower left corner. slot and c are passed on to DrawMinimapDisc. */
void DrawActorHud(Actor *a, FileSlot *slot, Actor *c)
{
    void *o[12];
    u8 *tex6;
    u8 *fp;
    u8 *s4;
    u8 *s6;
    int i, delta;
    int lv;
    int s0;
    u8 *row;
    int idx;
    u8 *col;

    if (!(D_800D2A94[0] & 4)) {
        return;
    }
    UpdateScreenFlash(0);
    UpdateScreenFlash(1);
    tex6 = (u8 *)GetTextureOffset(6);
    fp = tex6 + 0x500;
    s4 = (u8 *)GetTextureOffset(5);
    s6 = (u8 *)a->def;
    if (!(a->f58 & 4)) {
        DrawHudQuadRow(s6[0x22], 0xDA);
    } else {
        DrawHudQuadRow(s6[0x23], 0xDB);
    }
    for (i = 0; i < 4; i++) {
        u8 *rec = (u8 *)&D_800D080C[i];

        row = (u8 *)D_800D0734 + i * 12;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[0], (s16)FLD16(rec, 4), (s16)FLD16(rec, 6), (const TexRect *)(s4 + (((s16 *)row)[idx] << 4)), rec,
                      FLD16(rec, 8));
    }
    if (D_800D3E30 > 0) {
        u8 *rec = (u8 *)&D_800D080C[4];

        row = (u8 *)D_800D0734 + i * 12;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[2], (s16)FLD16(rec, 4), (s16)FLD16(rec, 6), (const TexRect *)(s4 + (((s16 *)row)[idx] << 4)), rec,
                      FLD16(rec, 8));
    }
    UpdatePlayerHudGauge(s4, a);
    DrawHudPictureScaled(s4, 0x84, 0x10, ONE);
    delta = 0;
    if (s6[0x26] != 0xFE) {
        if (!(a->f58 & 4)) {
            u16 cur = D_800D0718;

            if (cur >= 0x65) {
                int v = cur - 0x64;

                if (v >= 0x33) {
                    v = 0x32;
                }
                DrawHudBoxFrame(0, (s16)((v << 8) / 50), s4, D_800D0700, D_800D0700);
            }
            cur = D_800D0718;
            DrawHudBoxFrame(0, (s16)(cur < 0x64 ? (cur << 8) / 100 : 0x100), s4, (a->f58 & 0x200000) ? D_800D06FC : D_800D06F4,
                          (a->f58 & 0x200000) ? D_800D06F8 : D_800D06EC);
            delta = s6[0x26] - D_800D0718;
        } else if (a->f4C != 0) {
            int a0 = a->f94;
            u8 *obj = (u8 *)FLD32(a->f4C, 0x38);
            int a1;

            if (a0 > 0) {
                DrawHudBoxFrame(0, (s16)((a0 << 8) / 200), s4, D_800D0700, D_800D0700);
            }
            {
                u16 cur = D_800D0718;

                a1 = cur < 0xFA ? (cur << 8) / 250 : 0x100;
            }
            delta = FLD16(obj, 0xF6) - D_800D0718;
            if (D_800D0718 >= 0x3D || (D_800D28AA & 2)) {
                DrawHudBoxFrame(0, (s16)a1, s4, D_800D06F4, D_800D06F0);
            }
        }
    }
    if ((s16)delta > 0) {
        D_800D0718 += ((s16)delta >> 3) + 1;
    } else if ((s16)delta < 0) {
        u16 cur = D_800D0718;

        if (cur != 0) {
            D_800D0718 = cur - (((-(s16)delta) >> 3) + 1);
        }
    }
    if (D_800D08E8 != 0) {
        u8 *obj = (u8 *)(u32)D_800D08E8;
        u8 *q;
        int a1;

        obj = (u8 *)FLD32(obj, 0x38);
        q = (u8 *)FLD32(obj, 0x34);
        a1 = (FLD16(q, 0x18) << 8) / (s16)FLD16(obj, 0x5C);
        DrawHudBoxFrame(1, (s16)a1, s4, D_800D06F4, D_800D06F4);
        if (D_800D3E30 > 0) {
            a1 = (D_800D3E30 << 8) / (s16)FLD16(obj, 0x5C);
            DrawHudBoxFrame(4, (s16)a1, s4, D_800D070C, D_800D070C);
        }
    }
    if (a->f8C > 0) {
        DrawHudBar(&D_800D0834, a->f8C, s4, 1);
    } else {
        DrawHudBar(&D_800D0834, (s16)FLD16(s6, 0x24), s4, 0);
    }
    DrawHudClockAndBoxes(s4, 0xF9, D_800D3E30 > 0 ? 0x31 : 0x22);
    DrawHudBoxFrames();
    DrawSpinningModel();
    DrawHudPictures(s4);
    if ((a->f58 & 0x44) == 0x40) {
        QueueTexturedQuadAt(&o[2], 0x98, 0x70, (const TexRect *)fp, (u8 *)D_800D080C, 0x800);
    }
    lv = CurrentLevelNumber[0];
    if (lv == 0 || (u32)(lv - 0x10) < 2) {
        if (a->f58 & 4) {
            u16 s0x = D_800D08D8;
            u16 s7y = D_800D08DA;
            int x0, y0, x1, y1;
            u8 *tile;

            idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
            tile = s4 + (D_800D07AC[idx] << 4);
            x0 = (s16)s0x;
            y0 = (s16)s7y;
            QueueTexturedQuadAt(&o[2], x0, y0, (const TexRect *)tile, D_800D08D4, 0x800);
            x1 = (s16)(s0x + 0x26);
            QueueTexturedQuadAt(&o[4], x1, y0, (const TexRect *)tile, D_800D08D4, 0x4800);
            y1 = (s16)(s7y + 0x26);
            QueueTexturedQuadAt(&o[6], x1, y1, (const TexRect *)tile, D_800D08D4, 0x6800);
            QueueTexturedQuadAt(&o[8], x0, y1, (const TexRect *)tile, D_800D08D4, 0x2800);
        }
        DrawMinimapDisc(a, (int)slot, (u8 *)c);
    }
    if (GameFlags & 1) {
        tex6 = (u8 *)GetTextureOffset(6);
        QueueTexturedQuadAt(&o[2], 0x48, 0x29, (const TexRect *)(tex6 + 0x390), D_80069DEC, 0x800);
    }
    s0 = 0xE;
    if (!(a->f58 & 4)) {
        u32 m = a->f58 & 0x8000400;

        s0 = 0xF;
        if (m == 0x400 || m == 0x8000000) {
            s0 = 0x10;
        }
        if (D_800D274A != s0) {
            D_800D274A = s0;
            D_800D274B = 0xA;
        }
        if (D_800D274B != 0) {
            D_800D274B--;
        }
        col = (D_800D274B & 1) ? D_800D0914 : D_80069DEC;
        row = (u8 *)D_800D0734 + s0 * 12;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[2], 0x30, 0x2B, (const TexRect *)(s4 + (((s16 *)row)[idx] << 4)), col, 0);
        s0 = 0xD;
        if (!(a->f58 & 2)) {
            u32 m2 = a->f58 & 0x2020;

            s0 = 0xC;
            if (m2 == 0x20 || m2 == 0x2000) {
                s0 = 0xB;
            }
        }
    }
    if (D_800D2748 != s0) {
        D_800D2748 = s0;
        D_800D2749 = 0xA;
    }
    if (D_800D2749 != 0) {
        D_800D2749--;
    }
    col = (D_800D2749 & 1) ? D_800D0914 : D_80069DEC;
    row = (u8 *)D_800D0734 + s0 * 12;
    idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
    QueueTexturedQuadAt(&o[2], 0x18, 0x27, (const TexRect *)(s4 + (((s16 *)row)[idx] << 4)), col, 0);
}

// 0x8009E4D8
/* Draws the gadget carousel of a HUD pane: first the large model of the selected item (matrix from the spinning angles
 * D_800D3DB8, scaled by 0x5DC, drawn with DrawModelAtScreenPos at x = 160 sliding with the panel phase D_800D275E), then every
 * shown item (flag bit 0) on an ellipse around it: the position on the ring comes from the angle step 0x1000 / pane delay
 * and the scroll position (pane f22), the size and the colour blend between the two colour sets from the depth (cosine),
 * the selected item (fp == 0) is drawn white (0xE6), items with flag bit 1 red; items with flag 0x1000 are drawn through
 * DrawModelAtScreenPos, the others as a model through DrawRotatedTexturedQuad. */
void DrawGadgetCarousel(HudPane *pane)
{
    s16 rot[3] = {0x200, 0x200, 0x7CE};
    u8 colA[3] = {0x50, 0x50, 0x50};
    s32 vec28[3] = {0x400, 0x400, 0x400};
    u8 colB[3] = {0x14, 0x14, 0x14};
    s32 vec18[3] = {0x249, 0x249, 0x249};
    s32 scale[3];
    u8 colC[3];
    Matrix m;
    void *out[2];
    s16 step;
    int s4, s3;
    HudItem *s2;
    s16 fp;
    int v;

    D_800D3DBA = (D_800D3DBA + 0x14) & 0xFFF;
    D_800D3DB8 = (D_800D3DB8 + 0xA) & 0xFFF;
    D_800D3DBC = (D_800D3DBC + 3) & 0xFFF;
    if (pane->f20 != 0) {
        step = 0x1000 / pane->f20;
    } else {
        step = 0x1000;
    }
    s4 = (((s16)step * (s16)pane->f22) / 256) & 0xFFF;
    s3 = pane->selw >> 8;
    s2 = (HudItem *)((u8 *)pane->items + s3 * 0x1C);
    BuildRotationMatrix(&D_800D3DB8, &m);
    m.t[2] = 0x100;
    m.t[0] = 0;
    m.t[1] = 0;
    scale[0] = 0x5DC;
    scale[1] = 0x5DC;
    scale[2] = 0x5DC;
    ScaleMatrixL(&m, scale);
    DrawModelAtScreenPos(0xA0, (D_800D275E * 250) / ONE + 0x5D, s2->f04, &m, colA, 0);
    if (pane->count == 0) {
        return;
    }
    fp = 0;
    s3 &= 0xFFFF;
    do {
        s2 = (HudItem *)((u8 *)pane->items + s3 * 0x1C);
        if (s2->flags & 1) {
            int cosv = SineTable[(s4 + 0x400) & 0xFFF];
            int sinv = SineTable[s4];
            int s0 = ONE - (cosv + ONE) / 2;
            int x = (sinv * 120) / ONE;
            int y = (cosv * 50) / ONE;
            int s5, s1;

            if (x != 0) {
                int t = (D_800D275E * 100) / ONE;

                s5 = x > 0 ? x + t : x - t;
            } else {
                s5 = 0;
            }
            s1 = (s16)y;
            if (s1 != 0) {
                int t = (D_800D275E * 100) / ONE;

                s1 = s1 > 0 ? s1 + t : s1 - t;
            }
            if (fp == 0) {
                colC[0] = 0xE6;
                colC[1] = 0xE6;
                colC[2] = 0xE6;
            } else {
                LoadAverageCol(colA, colB, ONE - (s16)s0, (s16)s0, colC);
            }
            s0 = (s16)s0;
            LoadAverage12(vec28, vec18, ONE - s0, s0, scale);
            BuildRotationMatrix(rot, &m);
            m.t[0] = 0;
            m.t[1] = 0;
            m.t[2] = s0 / 16 + 0x100;
            ScaleMatrixL(&m, scale);
            if (s2->flags & 2) {
                colC[0] = 0xFF;
                colC[1] = 0;
                colC[2] = 0;
            }
            if (s2->flags & 0x1000) {
                DrawModelAtScreenPos((s16)(s5 + 0xA0), (s16)(s1 + 0x8E), s2->f04, &m, colC, 0);
            } else {
                SetScreenOffset((s16)(s5 + 0xA0), (s16)(s1 + 0x8E));
                v = (int)GetTextureOffset(6);
                DrawRotatedTexturedQuad(out, &D_800D3DB8, colC, (const u8 *)(v + (s2->f04 << 4)), ((int)(scale[0] << 18)) >> 16, (s16)m.t[2]);
                SetDefaultScreenOffset();
            }
            s4 = (s4 + (u16)step) & 0xFFF;
        }
        s3++;
        if ((u16)s3 >= pane->count) {
            s3 = 0;
        }
        fp++;
    } while (fp < (s16)pane->count);
}

// 0x8009EA08
/* Text line of a selected menu entry: counts the frame in the entry and prints "text, D_80071FC4, f16" with the format
 * D_8008D3F8, scrolling in with D_800D275E at x = 96. */
void DrawSelectedEntryText(int a, int b, HudItem *it)
{
    char buf[64];

    if (it->flags & 4) {
        s16 v = it->f16;

        it->f18++;
        sprintf(buf, D_8008D3F8, D_80071DB8[it->text], D_80071FC4, v);
        DrawText(0xFF, 0x60, (D_800D275E * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EAB4
/* Same for the variant with an optional value: prints the text and D_80071FC8 (or an empty string without bit 1). */
void DrawSelectedEntryValueText(int a, int b, HudItem *it)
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
        DrawText(0xFF, 0x60, (D_800D275E * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EB78
/* Clears the field 0x16 of every entry of the menu and drops its two low flag bits. */
void ClearMenuEntryFields(HudMenu *m)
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
int CountVisibleMenuEntries(HudMenu *m)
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
HudItem *FindMenuEntry(HudMenu *m, u16 mask, s16 key)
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
HudItem *FindHudItem(u16 mask, s16 key)
{
    HudItem *r = FindMenuEntry(&D_800D041C, mask, key);

    if (r == 0) {
        r = FindMenuEntry(&D_800D0238, mask, key);
    }
    return r;
}

// 0x8009ECCC
/* Sets the value of an entry from the byte table `tbl[key]` and marks it shown (bit 0) when bit `key` is set in a1 and
 * selected-with-value (bit 1) when it is set in a2. */
void SetHudItemValue(HudItem *it, u32 a1, u32 a2, const u8 *tbl)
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
void RefreshHudItemLists(void)
{
    u8 *p = (u8 *)*(u32 *)((u8 *)CurrentScene[0]->field38 + 0x64);
    u16 i = 0;
    u32 sel = 1 << p[0x27];

    do {
        SetHudItemValue(FindHudItem(0x4000, i), *(u32 *)(p + 0x28), sel, p + 0x38);
        i++;
    } while (i < 0x16);
    if (*(s16 *)(p + 0x24) == 0) {
        sel = *(u32 *)(p + 0x34);
    } else {
        sel = *(u32 *)(p + 0x30);
    }
    i = 0;
    do {
        SetHudItemValue(FindHudItem(0x2000, i), *(u32 *)(p + 0x2C), sel, p + 0x4E);
        i++;
    } while (i < 0x10);
}

// 0x8009EE1C
/* Calls SelectFirstListEntry on the pane, clears D_800D2752 and the halfword at +0x22 of the pane. */
void ResetPaneSelection(u8 *a)
{
    SelectFirstListEntry(a);
    D_800D2752 = 0;
    *(u16 *)(a + 0x22) = 0;
}

// 0x8009EE50
/* Draws the three description lines (texts D_800D0918[sel * 3 + 0..2] at x = 0x26 / 0x7D / 0xD4) with their sprites
 * on the sliding HUD panel (offset D_800D275E * 250 / ONE) unless sel is -1, then the panel frame sprite. */
void DrawPanelDescription(int sel_)
{
    s16 sel = sel_;
    u8 *tex = GetTextureOffset(7);
    int ofs = (D_800D275E * 250) / ONE;
    void *o[6];
    s16 *e;

    if (sel != -1) {
        e = D_800D0918 + sel * 3;
        QueueTexturedQuadAt(&o[0], 0x16, ofs + 0xD8, (const TexRect *)(tex + 0xD20), D_80069DEC, 0);
        DrawText(0xFF, 0x26, ofs + 0xD9, D_80071DB8[e[0]]);
        QueueTexturedQuadAt(&o[2], 0x6D, ofs + 0xD8, (const TexRect *)(tex + 0xD40), D_80069DEC, 0);
        DrawText(0xFF, 0x7D, ofs + 0xD9, D_80071DB8[e[1]]);
        QueueTexturedQuadAt(&o[4], 0xC4, ofs + 0xD8, (const TexRect *)(tex + 0xCE0), D_80069DEC, 0);
        DrawText(0xFF, 0xD4, ofs + 0xD9, D_80071DB8[e[2]]);
    }
    D_800D0930.y = (D_800D275E * 250) / ONE + 0xD6;
    QueueTexturedQuad(&o[2], &D_800D0930, (u8 *)GetTextureOffset(6) + 0x170, D_800D0938, 0x800);
}

// 0x8009F03C
/* Draws the gadget selection screen: three columns of gauges (colours from D_800D093C, values from the inventory block
 * bytes 0x1C..0x21) with their names and values, then the panel frame, the panel text and the right hand sprites;
 * everything slides with the panel phase D_800D275E. */
void DrawGadgetSelectionScreen(void)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)CurrentScene[0]->field38 + 0x64);
    int x = 0x28;
    int y = 0x36;
    u16 i = 0;
    u8 *pics;

    DrawSlidingTitle(D_80071FD8);
    DrawHudFrameSlideIn();
    pics = GetTextureOffset(5);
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
        DrawHudGauge(pics, ln->rgb, a, b, sx, (s16)(y + (D_800D275E * 250) / ONE));
        DrawHudGauge(pics, ln->rgb, a, b, sx, (s16)(y + (D_800D275E * 250) / ONE));
        DrawText(0xFF, (s16)(x - ((D_800D275E * 250) / ONE - 0x14)), (s16)(y + 0xD), D_80071DB8[ln->text]);
        DrawFormattedText(1, (s16)(x - (D_800D275E * 250) / ONE), (s16)(y + 0x66), 0, D_8008D3DC, b);
        x += 0x3E;
        i++;
        y += 0x10;
    } while (i < 3);
    DrawHudClockAndBoxes(pics, 0xF9, 0x16 - (D_800D275E * 250) / ONE);
    DrawPanelDescription(2);
    DrawHudPictureScaled(pics, 0x12, 0x16 - (D_800D275E * 250) / ONE, 0x999);
    DrawHudCounters(GetTextureOffset(6));
}

// 0x8009F348
/* Key repeat step of a pane: counts the delay in f20 down; at 0 the delay is reloaded with 15 and, unless bit 4 of
 * D_800D2A90 is set, AdvanceGameClock(0x3C) is called until D_800D28C5 changes, then PlayEffectSound14. */
void StepPaneKeyRepeat(void *a0, HudPane *pane)
{
    if (pane->f20 > 0) {
        pane->f20--;
    } else {
        u8 old;

        pane->f20 = 0xF;
        old = D_800D28C5;
        if ((D_800D2A90 & 0x10) == 0) {
            do {
                AdvanceGameClock(0x3C);
            } while (old == D_800D28C5);
            PlayEffectSound14();
        }
    }
}

// 0x8009F3CC
/* Clears the repeat delay of the pane. */
void ClearPaneKeyRepeat(void *a0, HudPane *pane)
{
    pane->f20 = 0;
}

// 0x8009F3D4
/* Per frame update of a pane: adds the scroll steps D_800D2750 / D_800D2752 to the sums, moves the scroll position and, when it
 * leaves the +-0x100 range, passes the selection to the previous / next item (SelectNextListEntry / SelectPreviousListEntry) and clears the
 * step; then draws the panel (DrawModelAsPicture at the slid position) and the pane contents. */
void UpdatePane(HudPane *pane)
{
    GetTextureOffset(6);
    pane->f1A += D_800D2750;
    pane->f1C += D_800D2752;
    if (D_800D2752 != 0) {
        HudItem *it = pane->items + (pane->selw >> 8);

        pane->f22 += D_800D2752;
        if ((u16)(pane->f22 + 0xFF) >= 0x1FF) {
            pane->f22 = 0;
            if (D_800D2752 < 0) {
                SelectNextListEntry(it, pane);
            } else {
                SelectPreviousListEntry(it, pane);
            }
            D_800D2752 = 0;
            pane->items[pane->selw >> 8].f18 = 0;
        }
    }
    CurrentOrderingTable += 0x28;
    DrawModelAsPicture(0x9E, 0x55, (D_800D275E * 250) / ONE + 0x16, 0);
    CurrentOrderingTable -= 0x28;
    DrawGadgetCarousel(pane);
}

// 0x8009F548
/* Pane update, panel text 1, then the title string D_80071FDC. */
void UpdatePaneWithText1(void)
{
    UpdatePane(0);
    DrawPanelDescription(1);
    DrawSlidingTitle(D_80071FDC);
}

// 0x8009F580
/* Pane update, panel text 0, then the title string D_80071FE0. */
void UpdatePaneWithText0(void)
{
    UpdatePane(0);
    DrawPanelDescription(0);
    DrawSlidingTitle(D_80071FE0);
}

// 0x8009F5B8
/* Asks GetCursorStep for a scroll step towards the previous item from the pane's position and stores it in D_800D2752. */
void ScrollPanePrevious(void *a0, HudPane *pane)
{
    D_800D2752 = GetCursorStep(-1, pane->f22);
}

// 0x8009F5E4
/* Same towards the next item. */
void ScrollPaneNext(void *a0, HudPane *pane)
{
    D_800D2752 = GetCursorStep(1, pane->f22);
}

// 0x8009F610
/* Drops the "selected" bit (1) from every entry of kind 0x4000 in both lists, marks the given entry selected and stores its key in
 * byte 0x27 of the inventory block. */
void SelectGadgetItem(HudItem *it)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)CurrentScene[0]->field38 + 0x64);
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
void ToggleGadgetSelection(HudItem *it)
{
    u8 *inv = (u8 *)*(u32 *)((u8 *)CurrentScene[0]->field38 + 0x64);

    ToggleMenuFlag();
    if (*(s16 *)(inv + 0x24) == 0) {
        *(u32 *)(inv + 0x34) ^= 1 << it->f14;
    } else {
        *(u32 *)(inv + 0x30) ^= 1 << it->f14;
    }
}

// 0x8009F728
/* Leaves the gadget screen: closes the pane, restores the main loop state from D_8006A074 and calls QueueOverlayCallbackSlot. */
void CloseGadgetScreen(void)
{
    DisableStickAsDpad();
    ClearMenuStack();
    GameState = D_8006A074;
    QueueOverlayCallbackSlot();
}

// 0x8009F768
/* Starts the panel slide-out with CloseGadgetScreen as the finish callback, except on the levels 0x1A, 0x1D and 0x1E. */
void StartGadgetPanelSlideOut(void)
{
    u8 lvl = CurrentLevelNumber[0];

    if (lvl != 0x1A && (u8)(lvl - 0x1D) >= 2) {
        StartMinimapScroll(CloseGadgetScreen);
    }
}

// 0x8009F7B4
/* Finish callback of the other panel: pops the menu, restores the state from D_800D2760 and, on the levels 0x1A, 0x1D, 0x1E,
 * calls PlaySoundFlat(0x64), otherwise DisableStickAsDpad. */
void OnOtherPanelClosed(void)
{
    u8 lvl;

    PopMenu(0, 0);
    GameState = D_800D2760;
    ResumeSound();
    ResumeLevelAudio();
    lvl = CurrentLevelNumber[0];
    if (lvl == 0x1A || (u8)(lvl - 0x1D) < 2) {
        PlaySoundFlat(0x64);
    } else {
        DisableStickAsDpad();
    }
}

// 0x8009F834
/* Starts the panel slide with OnOtherPanelClosed as the callback. */
void StartOtherPanelSlide(void)
{
    StartMinimapScroll(OnOtherPanelClosed);
}

// 0x8009F85C
/* Calls SetCurrentMenu on the menu D_800D0238. */
void ShowSecondListMenu(void)
{
    SetCurrentMenu(&D_800D0238);
}

// 0x8009F884
/* Starts the panel slide with ShowSecondListMenu as the callback. */
void StartSecondListSlide(void)
{
    StartMinimapScroll(ShowSecondListMenu);
}

// 0x8009F8AC
/* Calls SetCurrentMenu on the menu D_800D041C. */
void ShowFirstListMenu(void)
{
    SetCurrentMenu(&D_800D041C);
}

// 0x8009F8D4
/* Starts the panel slide with ShowFirstListMenu as the callback. */
void StartFirstListSlide(void)
{
    StartMinimapScroll(ShowFirstListMenu);
}

// 0x8009F8FC
/* Calls SetCurrentMenu on the menu D_800D048C. */
void ShowThirdMenu(void)
{
    SetCurrentMenu(&D_800D048C);
}

// 0x8009F924
/* Starts the panel slide with ShowThirdMenu as the callback. */
void StartThirdMenuSlide(void)
{
    StartMinimapScroll(ShowThirdMenu);
}

// 0x8009F94C
/* Tiles the screen (320 x 240) with Gouraud textured quads of the sprite `idx` from texture page 2; the brightness of each
 * corner falls off with its distance from the point (cx, cy): (0x80 - distance, at least 0) + 0x40, times scale / ONE.
 * The quads go into the ordering table at an offset of 0x800 bytes from the current one. */
void DrawTiledBackdrop(u16 cx, u16 cy, s16 scale, u16 idx)
{
    u32 saved = CurrentOrderingTable;
    u8 *rec;
    int w, h, x, y;

    CurrentOrderingTable = saved + 0x800;
    rec = (u8 *)GetTextureOffset(2) + (idx << 4);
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
    CurrentOrderingTable = saved;
}

// 0x8009FCB4
/* Moves the background light of the gadget screen on a Lissajous path (two phases advanced by 10 and 12 per call, stored in
 * D_800D0958; position in D_800D0954 / D_800D0956 around the centre 160, 120) and draws the tiled backdrop there, fading
 * with the panel phase D_800D275E. */
void MoveBackdropLight(void)
{
    int a, b;

    D_800D0958[0] += 0xA;
    D_800D0958[1] += 0xC;
    a = D_800D0958[0];
    b = (s16)D_800D0958[1];
    D_800D0954 = ((SineTable[a & 0xFFF] * 106) >> 12) + 0xA0;
    D_800D0956 = ((SineTable[(b + 0x400) & 0xFFF] * 5) >> 8) + 0x78;
    DrawTiledBackdrop(D_800D0954, D_800D0956, (s16)(ONE - D_800D275E), 0x90);
}

// 0x8009FD84
/* Sets up a frame of the gadget screen: EnableStickAsDpad, UpdateGameVariables(1), RunCurrentMenuInput, the backdrop, the menu cursor at (160, 120)
 * (DrawMenu), remembers the current menu in D_800D0728 and advances the panel animation. */
void BeginGadgetScreenFrame(void)
{
    EnableStickAsDpad();
    UpdateGameVariables(1);
    RunCurrentMenuInput();
    MoveBackdropLight();
    DrawMenu(0, 0xA0, 0x78);
    D_800D0728 = GetCurrentMenu();
    UpdateMinimapScroll();
}

// 0x8009FDE4
/* Opens the gadget screen: resets the lists, refreshes them from the inventory, counts the shown entries of both lists
 * (D_800D043C / D_800D0258), activates the current menu, switches the main loop to state 9 (remembering the old one in
 * D_8006A074) and starts the panel slide-in. */
void OpenGadgetScreen(void)
{
    s32 old;

    PlaySoundFlat(0x15);
    SetOnlyMenu(&D_800D041C);
    if (D_800D0728 == 0) {
        D_800D0728 = &D_800D041C;
    }
    ClearMenuEntryFields(&D_800D041C);
    ClearMenuEntryFields(&D_800D0238);
    RefreshHudItemLists();
    D_800D043C = CountVisibleMenuEntries(&D_800D041C);
    D_800D0258 = CountVisibleMenuEntries(&D_800D0238);
    SetCurrentMenu(D_800D0728);
    old = GameState;
    GameState = 9;
    D_800D275E = ONE;
    D_800D275C = -0x100;
    D_8006A074 = old;
}

// 0x8009FEC8
/* Draws the info window of the selected gadget: the panel (DrawModelAsPicture), the description line, then a text built from the
 * item kind (bits 4..5 of its halfword 4: 0, 1 or 2 pick one of three formats over the HUD values) and a shaded 240 x 120
 * box at x = 40 under it; the whole window slides with the panel phase D_800D275E. */
void DrawGadgetInfoWindow(HudPane *pane)
{
    char buf[0x40];
    u8 col[3];
    Rect rect;
    void *out[2];

    DrawModelAsPicture(0x76, 0x64, (D_800D275E * 250) / ONE + 0x16, 5);
    DrawPanelDescription(-1);
    if ((pane->selw >> 8) == 1) {
        ResumeLevelAudio();
    } else {
        SuspendLevelAudio();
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
    DrawCentredText((D_800D275E * 250) / ONE + 0xD8, buf);
    DrawSlidingTitle(D_80071E7C);
    col[0] = 0x28;
    col[1] = 0x28;
    col[2] = 0x3C;
    rect.x = 0x28;
    rect.y = (D_800D275E * 250) / ONE + 0x3C;
    rect.w = 0xF0;
    rect.h = 0x78;
    QueueFlatQuad(out, &rect, col, 0x800);
}

// 0x800A010C
/* Redraws the gadget screen backdrop: resets the menu (RunCurrentMenuInput), moves the light (MoveBackdropLight), puts the cursor at
 * (-1, -1) and scrolls the minimap pointer. */
void RedrawGadgetBackdrop(void)
{
    RunCurrentMenuInput();
    MoveBackdropLight();
    DrawMenu(0, -1, -1);
    UpdateMinimapScroll();
}

// 0x800A014C
/* Opens the pause menu from the game: pushes the current menu, activates D_800D0658, switches the main loop to state 10
 * (remembering the old state in D_800D2760), sets or clears bit 0 of D_800D05E8 depending on the level (CurrentLevelNumber) and the
 * value of GetMissionTableByte, resets the panel phase and starts the level specific menu command. */
void OpenPauseMenu(void)
{
    u16 lv;
    s32 old;
    int lvl;

    ClearOrderingTables();
    lv = GetMissionTableByte();
    PushMenu(0, (u32)GetCurrentMenu());
    SetCurrentMenu(D_800D0658);
    EnableStickAsDpad();
    old = GameState;
    GameState = 10;
    D_800D2760 = old;
    lvl = CurrentLevelNumber[0];
    if ((u16)HasZeroKindLimit((FileSlot *)CurrentScene[0]) != 0 || lvl == 2 || lvl == 9 || lvl == 0x1A || (u32)(CurrentLevelNumber[0] - 0x1D) < 2 ||
        (lvl == 8 && lv == 7) || (lvl == 1 && lv == 0) || lvl == 0x12 || lvl == 0x20 || lvl == 4) {
        D_800D05E8 &= 0xFFFE;
    } else {
        D_800D05E8 |= 1;
    }
    D_800D0662 = 0x500;
    D_800D275E = ONE;
    D_800D275C = -0x100;
    lvl = CurrentLevelNumber[0];
    if (lvl == 0x1A || (u32)(lvl - 0x1D) < 2) {
        int cmd = 8;

        ReleaseSoundChannels(&cmd);
    } else {
        PauseSound();
    }
    SuspendLevelAudio();
    PlaySoundFlat(0x15);
}

// 0x800A0314
/* Forgets the current menu D_800D0728 when it is the cursor menu CursorMenu. */
void ForgetCursorMenu(void)
{
    if ((void *)D_800D0728 == (void *)&CursorMenu) {
        D_800D0728 = NULL;
    }
}

// 0x800A033C
/* Draws the spinning model (id D_800D072C) at (32, 192) while its timer D_800D072E runs: advances the three rotation angles
 * (+0x64, +0x32, +5, 12 bit), scales the matrix by D_800D095C with its translation (0, 0, 0x100) and draws it. The
 * timer counts down; at 0 the model id is cleared. */
void DrawSpinningModel(void)
{
    Matrix m;

    if (D_800D072C != 0) {
        D_800D3DBA = (D_800D3DBA + 0x32) & 0xFFF;
        D_800D3DB8 = (D_800D3DB8 + 0x64) & 0xFFF;
        D_800D3DBC = (D_800D3DBC + 5) & 0xFFF;
        BuildRotationMatrix(&D_800D3DB8, &m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = 0x100;
        ScaleMatrixL(&m, D_800D095C);
        DrawModelAtScreenPos(0x20, 0xC0, D_800D072C, &m, D_80069DEC, 0);
        if (D_800D072E < 2) {
            D_800D072E = 0;
        } else {
            D_800D072E = D_800D072E - 1;
        }
        if (D_800D072E <= 0) {
            D_800D072C = 0;
        }
    }
}

// 0x800A0450
/* Starts the spinning model display: model id v for 60 frames. */
void StartSpinningModel(int v)
{
    D_800D072C = v;
    D_800D072E = 0x3C;
}

// 0x800A046C
/* Draws the name of a HUD item at (*x, *y) with a shadow: the text D_80071DB8[item text] in yellow (flag bit 2 = selected) or
 * grey, then advances *y by the text height + 8. The x position slides with the panel phase D_800D275E. */
void DrawHudItemName(u16 *x, u16 *y, HudItem *it)
{
    const char *s = D_80071DB8[it->text];
    u8 rgb[3];
    Rect r;

    if (it->flags & 4) {
        rgb[0] = 0x96;
        rgb[1] = 0x96;
        rgb[2] = 0;
    } else {
        rgb[0] = 0x4B;
        rgb[1] = 0x4B;
        rgb[2] = 0x4B;
    }
    MeasureText(0xFF, s, &r);
    r.x = *x;
    SetFontWindowColour(0xFF, rgb[0], rgb[1], rgb[2]);
    r.h += 8;
    r.w += 8;
    r.y = *y;
    DrawText(0xFF, (s16)(*x + (D_800D275E * 250) / ONE + 4), (s16)(*y + 4), s);
    SetFontWindowColour(0xFF, 0x80, 0x80, 0x80);
    *y += r.h;
}

// 0x800A05B8
/* Draws one HUD slider row: the item name (DrawHudItemName), the value (volume 0..0x1000, music or effects by the item
 * mode) as a percentage next to it and a grey bar with a dark frame behind it, all sliding with the panel phase. */
void DrawHudSliderRow(u16 *x, u16 *y, HudItem *it)
{
    int ty = *y + 4;
    int vol;
    int pct;
    u8 col[3];
    Rect r;
    void *o1[2], *o2[2];

    DrawHudItemName(x, y, it);
    if ((it->f04 & 0xF) == 1) {
        vol = GetMusicVolume();
    } else {
        vol = GetMasterVolumeSetting();
    }
    pct = ((vol & 0xFFFF) * 100) / ONE;
    DrawFormattedText(1, (s16)(*x + (D_800D275E * 250) / ONE + 0x9C), (s16)ty, 0, D_8008D454, pct);
    col[0] = 0x5A;
    col[1] = 0x1E;
    col[2] = 0;
    r.x = *x - ((D_800D275E * 250) / ONE - 0x72);
    r.h = 8;
    r.y = ty;
    r.w = pct;
    QueueFlatQuad(o1, &r, col, 0);
    col[0] = 0x1E;
    col[1] = 0x1E;
    col[2] = 0x1E;
    r.y = ty - 2;
    r.w = 0x68;
    r.h = 0xC;
    r.x = *x - ((D_800D275E * 250) / ONE - 0x70);
    QueueFlatQuad(o2, &r, col, 0);
}

// 0x800A07AC
/* Activates the menu D_800D0658. */
void ActivateMainPauseMenu(void)
{
    SetCurrentMenu(D_800D0658);
}

// 0x800A07D4
/* Prepares the sub menu D_800D06C8: cursor D_800D06C0 = 0, the mode D_800D06E8 is the mode of the HUD item (low nibble of
 * halfword 4), then activates it. */
void ActivateSoundSubMenu(HudItem *it)
{
    D_800D06C0 = 0;
    D_800D06E8 = it->f04 & 0xF;
    SetCurrentMenu(D_800D06C8);
}

// 0x800A0814
/* Draws the help texts of the sound options: with the pane repeat delay 0 three lines (y = 0x5A, 0x78, 0x82), otherwise
 * one; then the common line at y = 0x98 and the item text 8 or 9 (the item key f14 decides) at y = 0xA2. */
void DrawSoundOptionHelp(void *a0, void *a1, HudItem *it, HudPane *pane)
{
    if (pane->f20 == 0) {
        DrawCentredText(0x5A, D_80071FFC);
        DrawCentredText(0x78, D_80072008);
        DrawCentredText(0x82, D_8007200C);
    } else {
        DrawCentredText(0x5A, D_80071FF8);
    }
    DrawCentredText(0x98, D_80072004);
    DrawCentredText(0xA2, D_80071DB8[it->f14 == 0 ? 9 : 8]);
}

// 0x800A08CC
/* Action of an entry of the pause menu (item it, pane pane): item key 0 shows the main menu D_800D0658. Otherwise pane
 * delay 1 closes the menus and draws the pause text D_80071E2C twice; any other non-zero delay leaves with
 * ChangeSpawnKindWithFade(0x1A). With delay 0 (restart) it clears the pause flags of GameFlags, resets the player's state block,
 * clears the start position, reloads the level (ChangeSpawnKindWithFade(2)) and, unless GetScreenFxState reports 2, waits five
 * changes of D_800D28C5 (AdvanceGameClock(0x3C)). Sets the main loop state to 10 on the last two paths. */
void PauseMenuAction(HudItem *it, HudPane *pane)
{
    FileSlot *scene = (FileSlot *)CurrentScene[0];
    u8 *obj = (u8 *)((MainScene *)scene)->field38;
    u16 flag = 0;
    int i;
    int c;

    if (it->f14 == 0) {
        SetCurrentMenu(D_800D0658);
        return;
    }
    if (pane->f20 == 1) {
        PopMenu(0, 0);
        SetCurrentMenu(0);
        D_800D2A94[0] |= 2;
        ClearOrderingTables();
        for (i = 0; i < 2;) {
            DrawText(0xFF, 0x80, 0x64, D_80071E2C);
            i++;
            EndFrame();
        }
        return;
    }
    GameState = 10;
    if (pane->f20 != 0) {
        ChangeSpawnKindWithFade(0x1A);
        return;
    }
    GameFlags &= ~0xA70;
    if (FLD32(obj, 0x58) & 4) {
        u8 *p = (u8 *)FLD32(obj, 0x4C);
        u8 *q = (u8 *)FLD32(p, 0x38);

        FLD32(q, 0x124) = 0;
        *(u16 *)(q + 0x20) = 0;
        *(u16 *)(q + 0x22) = 0;
        *(u16 *)(q + 0x24) = 0;
        TestDropCarriedObject((Actor *)obj, (Actor *)obj, scene);
    }
    D_800D2A94[0] |= 0x1000;
    ClearPlayerStartPoint();
    ClearSavedStartPosition();
    ClearMenuStack();
    if ((u16)GetScreenFxState() == 2) {
        flag = 1;
    }
    ChangeSpawnKindWithFade(2);
    if (flag == 0) {
        for (i = 0; i < 5; i++) {
            c = D_800D28C5;
            do {
                AdvanceGameClock(0x3C);
            } while (c == D_800D28C5);
        }
    }
}

// 0x800A0A9C
/* Changes the volume of a HUD slider item by delta (clamped to 0..0x1000): music volume (mode 1: GetMusicVolume /
 * SetMusicVolume) or effects volume (GetMasterVolumeSetting / SetChannelVolumeScale, with a click sound when the value is a multiple of 7). */
void ChangeSliderVolume(HudItem *it, void *unused, int delta)
{
    int s;

    if ((it->f04 & 0xF) == 1) {
        s = GetMusicVolume();
    } else {
        s = GetMasterVolumeSetting();
    }
    s = s + delta;
    if ((s16)s < 0) {
        s = 0;
    }
    if ((s16)s > ONE) {
        s = ONE;
    }
    if ((it->f04 & 0xF) == 1) {
        SetMusicVolume((u16)s);
    } else {
        if ((s16)s % 7 == 0) {
            PlaySoundFlat(0x15);
        }
        SetChannelVolumeScale((u16)s);
    }
}

// 0x800A0BA0
/* Slider step +0x10. */
void SliderStepUp(HudItem *it, void *a1)
{
    ChangeSliderVolume(it, a1, 0x10);
}

// 0x800A0BC0
/* Slider step -0x10. */
void SliderStepDown(HudItem *it, void *a1)
{
    ChangeSliderVolume(it, a1, -0x10);
}

// 0x800A0BE0
/* Compares two bytes with the script operator op: 0 =, 1 <>, 2 >, 3 <; returns 1 when the relation holds (0 for other
 * operators). */
u16 CompareScriptValues(u32 a, u32 op, u32 b)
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
int ScriptIllegalOpcode(const u8 *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C64
/* Script command "Debug Marker (a)": does nothing, returns 3. */
int ScriptDebugMarker(const u8 *cmd, Fsm *f)
{
    return 3;
}

// 0x800A0C6C
/* Script command "Press a key...": calls WaitForButtons (probably waits for a key), returns 3. */
int ScriptPressKey(const u8 *cmd, Fsm *f)
{
    WaitForButtons();
    return 3;
}

// 0x800A0C8C
/* Script command "Wait until Var(a) [b] c": 3 (go on) when the relation holds, else 1 (run again next frame). */
int ScriptWaitVarCompare(const u8 *cmd, Fsm *f)
{
    return CompareScriptValues(D_800D28A0[cmd[1]], cmd[2], cmd[3]) ? 3 : 1;
}

// 0x800A0CD8
/* Script command "Terminate if Var(a) [b] c": 2 (terminate) when the relation holds, else 3. */
int ScriptTerminateIfVar(const u8 *cmd, Fsm *f)
{
    return CompareScriptValues(D_800D28A0[cmd[1]], cmd[2], cmd[3]) ? 2 : 3;
}

// 0x800A0D24
/* Script command "Terminate if Var(a) [b] Var(c)": 2 when the relation holds, else 3. */
int ScriptTerminateIfVarVar(const u8 *cmd, Fsm *f)
{
    return CompareScriptValues(D_800D28A0[cmd[1]], cmd[2], D_800D28A0[cmd[3]]) ? 2 : 3;
}

#define EV_FLAG(n) ((D_800D29A8[(n) >> 5] & (1 << ((n) & 0x1F))) != 0)
#define STK(f, i) (*(u32 *)&(f)->stack[i])

// 0x800A0D8C
/* Script command "Wait until Flag(a) = b": 3 when flag a has the state b (b = 1: set, else clear), else 1. */
int ScriptWaitFlag(const u8 *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd[1]);

    if (cmd[2] == 1) {
        return set ? 3 : 1;
    }
    return set ? 1 : 3;
}

// 0x800A0DF4
/* Script command "Terminate if Flag(a) = b": 2 when flag a has the state b, else 3. */
int ScriptTerminateIfFlag(const u8 *cmd, Fsm *f)
{
    u16 set = EV_FLAG(cmd[1]);

    if (cmd[2] == 1) {
        return set ? 2 : 3;
    }
    return set ? 3 : 2;
}

// 0x800A0E5C
/* Script command "Loop (a) {": pushes the line after the command and the loop count a on the slot stack; returns 3. */
int ScriptLoopBegin(const u8 *cmd, Fsm *f)
{
    PUSHW(f, EVS(f)->line + 1);
    PUSHW(f, cmd[1]);
    return 3;
}

// 0x800A0EAC
/* Script command "} EndLoop": pops count and line; a count of 0xFF loops forever, otherwise it is decremented. While it
 * is not 0 the script jumps back to the line (returns 0) and both are pushed again; at 0 the loop ends (3). */
int ScriptLoopEnd(const u8 *cmd, Fsm *f)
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
int ScriptWaitTenths(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    EV_WAIT(f, n * 2);
    return 4;
}

// 0x800A0FB8
/* Script command "Wait (a seconds)": waits 20 * a frames; returns 4. */
int ScriptWaitSeconds(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    EV_WAIT(f, n * 20);
    return 4;
}

// 0x800A100C
/* Script command "Wait (a frames)"; returns 4. */
int ScriptWaitFrames(const u8 *cmd, Fsm *f)
{
    EV_WAIT(f, cmd[1]);
    return 4;
}

// 0x800A1058
/* Script command "Var(a) += b"; returns 3. */
int ScriptVarAdd(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] += cmd[2];
    return 3;
}

// 0x800A1084
/* Script command "Var(c) = Var(a) + Var(b)"; returns 3. */
int ScriptVarAddVars(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[3]] = D_800D28A0[cmd[1]] + D_800D28A0[cmd[2]];
    return 3;
}

// 0x800A10BC
/* Script command "Var(a) = Random(0 -> b)"; returns 3. */
int ScriptVarRandom(const u8 *cmd, Fsm *f)
{
    u16 r = GetRandomNumber();

    D_800D28A0[cmd[1]] = r % (u32)(cmd[2] + 1);
    return 3;
}

// 0x800A1118
/* Script command "Var(a) -= b"; returns 3. */
int ScriptVarSub(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] -= cmd[2];
    return 3;
}

// 0x800A1144
/* Script command "Var(a) = b"; returns 3. */
int ScriptVarSet(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[1]] = cmd[2];
    return 3;
}

// 0x800A1160
/* Script command "Var(a) -> Var(b)" (copies Var(a) into Var(b)); returns 3. */
int ScriptVarCopy(const u8 *cmd, Fsm *f)
{
    D_800D28A0[cmd[2]] = D_800D28A0[cmd[1]];
    return 3;
}

// 0x800A1188
/* Script command "Set Flag(a)"; returns 3. */
int ScriptSetFlag(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    D_800D29A8[n >> 5] |= 1 << (n & 0x1F);
    return 3;
}

// 0x800A11C0
/* Script command "Clear Flag(a)"; returns 3. */
int ScriptClearFlag(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];

    D_800D29A8[n >> 5] &= ~(1 << (n & 0x1F));
    return 3;
}

// 0x800A11FC
/* Script command "Toggle Flag(a)"; returns 3. */
int ScriptToggleFlag(const u8 *cmd, Fsm *f)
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
int ScriptStartEvent(const u8 *cmd, Fsm *f)
{
    StartPieceScript(EVS(f)->piece, D_800D2AA0, cmd[1], 0, 0);
    return 3;
}

// 0x800A12B0
/* Script command "Never run event (a)": sets the command count of script a of the piece to 0; returns 3. */
int ScriptDisableEvent(const u8 *cmd, Fsm *f)
{
    PIECE_SCRIPT(EVS(f)->piece, cmd[1])[0] = 0;
    return 3;
}

// 0x800A12D8
/* Script command "Stop event (a)": removes every slot of the list D_800D2AA0 that runs event script a (flags 0x0Caa) of
 * the same map cell. Returns 2 when a is 0xFF or the calling slot itself is one of them, else 3. */
int ScriptStopEvent(const u8 *cmd, Fsm *f)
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
                UnlinkSlot((u32)D_800D2AA0, it);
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
int JumpToScriptLine(const u8 *cmd, Fsm *f, int n, int line)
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
int ScriptGotoEvent(const u8 *cmd, Fsm *f)
{
    return JumpToScriptLine(cmd, f, cmd[1], 0);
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
int ScriptIfVarEqualGoto(const u8 *cmd, Fsm *f)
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
int ScriptIfVarNotEqualGoto(const u8 *cmd, Fsm *f)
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
int ScriptIfFlagSetGoto(const u8 *cmd, Fsm *f)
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
int ScriptIfFlagClearGoto(const u8 *cmd, Fsm *f)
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
int ScriptGotoEventIfFlag(const u8 *cmd, Fsm *f)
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
    return JumpToScriptLine(cmd, f, cmd[3], 0);
}

// 0x800A1718
/* Script command "Start Anim a": starts the loop script of animation a when it is powered (>= 0x80); returns 3. */
int ScriptStartAnim(const u8 *cmd, Fsm *f)
{
    u32 n = cmd[1];
    u8 *piece = EVS(f)->piece;

    if (PIECE_ANIMS(piece)[n].power >= 0x80) {
        StartAnimLoopScript(piece, D_800D2AA0, n);
    }
    return 3;
}

// 0x800A1774
/* Script command "Force Anim a": powers animation a (0x80) and starts its loop script; returns 3. */
int ScriptForceAnim(const u8 *cmd, Fsm *f)
{
    EvScript *s = EVS(f);

    PIECE_ANIMS(s->piece)[cmd[1]].power = 0x80;
    StartAnimLoopScript(s->piece, D_800D2AA0, cmd[1]);
    return 3;
}

// 0x800A17D0
/* Script command "Frame L:a, H:b, wait(c)": sets the uv reference of the slot's animation to a | b << 8 and waits c
 * frames; returns 4. */
int ScriptSetFrame(const u8 *cmd, Fsm *f)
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
int ScriptAnimPowerAdd(const u8 *cmd, Fsm *f)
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
            StartAnimLoopScript(s->piece, D_800D2AA0, cmd[1]);
        }
    }
    return 4;
}

// 0x800A18D4
/* Script command "Anim(a).Power -= b": when the power crosses 0x80 downwards the loop slot is parked; returns 4. */
int ScriptAnimPowerSub(const u8 *cmd, Fsm *f)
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
u16 ResolveAnimPower(u32 v)
{
    u16 x = v;

    if (x < 100) {
        if (x < (s16)((u16)GetRandomNumber() % 100 + 1)) {
            return x;
        }
        x = 0x80;
    }
    return x;
}

// 0x800A1A24
/* Script command "Anim(a).Power = b" (a = 0xFF: the slot's own animation; b < 100 is a chance, see ResolveAnimPower):
 * parks the loop when the power drops below 0x80, resumes or starts it when it rises to 0x80; returns 4. */
int ScriptAnimPowerSet(const u8 *cmd, Fsm *f)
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
    v = ResolveAnimPower(cmd[2]);
    r->power = v;
    if (!wasOff) {
        if (v < 0x80 && r->slot != NULL) {
            ANIM_PARK(r);
        }
    } else if (v >= 0x80) {
        if (r->slot != NULL) {
            r->slot->state = 0x1A;
        } else {
            StartAnimLoopScript(s->piece, D_800D2AA0, cmd[1]);
        }
    }
    return 4;
}

// 0x800A1B80
/* Script command "Frame L:a, H:b, wait(Random(c))": sets the uv reference like 0x6A and waits 1 + one of the random
 * bytes Var(0..3) (c = 3, 7, 15, other); returns 4. */
int ScriptSetFrameRandomWait(const u8 *cmd, Fsm *f)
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
int ScriptResetAnim(const u8 *cmd, Fsm *f)
{
    AnimRec *r = &PIECE_ANIMS(EVS(f)->piece)[cmd[1]];

    r->uv = r->uvBase;
    return 4;
}

// 0x800A1C98
/* Script command "Turn on full debugging": sets the debug word of the script; returns 3. */
int ScriptFullDebugging(const u8 *cmd, Fsm *f)
{
    EVS(f)->debug = 1;
    return 3;
}

// 0x800A1CAC
/* State function of a script slot. State 0x19: a parked loop waits until its animation is powered again (then 3).
 * State 0x1B: counts down the wait pushed by the wait commands, then pops the old state. States 3 / 0x1A run commands
 * through the handler table D_800D0D78 (at most 0x100 per frame) until one waits (1, 4) or ends the script (2).
 * Returns 0 while running, 2 when the slot is done (the animation's slot link is cleared then). */
s16 ScriptSlotState(Fsm *f)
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
 * script with ScriptSlotState. */
int ScriptSlotCallback(Fsm *f)
{
    if ((((u32 *)OverlayLoadArea)[EVS(f)->cell] & 0xF) == 0xF) {
        return 2;
    }
    return ScriptSlotState(f);
}

// 0x800A1F50
/* Starts script n of a map piece in a new slot (state 3, flags 0x0Cnn, 0x0Dnn for an animation loop) of the slot list
 * `queue`, with the position `pos` (3 words, NULL = 0) and the animation record `anim` (it gets the slot link).
 * Returns 1 when the piece has no such script (n = 0xFF, NULL or empty), 2 when no slot is free, else 0. */
s16 StartPieceScript(void *map, void *queue, int n, const void *pos, AnimRec *anim)
{
    u8 *p = map;
    s16 k = n;
    FileSlot *slot;
    EvScript *s;
    u16 *scr;

    if (k == 0xFF || PIECE_SCRIPT(p, k) == NULL || PIECE_SCRIPT(p, k)[0] == 0) {
        return 1;
    }
    slot = AllocFileSlot((FileCb)ScriptSlotCallback, -1);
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
    AppendSlot((u32)queue, slot);
    return 0;
}

// 0x800A20B8
/* Starts the loop script of animation idx of a piece unless it already runs (3); 1 when it has none (>= 0x100). */
s16 StartAnimLoopScript(void *piece, void *queue, int idx)
{
    AnimRec *r = &PIECE_ANIMS(piece)[(s16)idx];

    if (r->slot != NULL) {
        return 3;
    }
    if (r->script >= 0x100) {
        return 1;
    }
    return StartPieceScript(piece, queue, (s16)r->script, 0, r);
}

// 0x800A2130
/* Starts event script c for an object (enemy, 3D object, ...): the piece is the one of the map cell in halfword 0x2A of
 * the object, the object's first 3 words are the position. Returns 1 for c = 0xFF or no piece, else StartPieceScript's
 * result. */
int StartObjectScript(void *obj, void *p, u32 c)
{
    s16 n = c;
    u32 k;

    if (n == 0xFF) {
        return 1;
    }
    k = ((u32 *)OverlayLoadArea)[*(s16 *)((u8 *)obj + 0x2A)] & 0xF;
    if (k == 0xF) {
        return 1;
    }
    return StartPieceScript(MAP_OBJ(k), p, n, obj, 0);
}

// 0x800A21C4
/* Resolves the start power of every animation of a piece (ResolveAnimPower) and starts the loops that are powered. */
void StartPieceAnimationLoops(void *piece)
{
    AnimRec *r = PIECE_ANIMS(piece);
    s16 i;

    for (i = 0; i < PIECE_ANIM_COUNT(piece); i++, r++) {
        u16 v = ResolveAnimPower(r->power);

        r->power = v;
        if (v >= 0x80) {
            StartAnimLoopScript(piece, D_800D2AA0, i);
        }
    }
}

// 0x800A2264
/* Starts the scripts of a newly loaded piece: script 0 always, then 1 / 3 / 5 by the mission state bits 1 / 4 / 2 of
 * the level CurrentLevelNumber. */
void StartPieceScripts(void *piece)
{
    int m;

    StartPieceScript(piece, D_800D2AA0, 0, 0, 0);
    m = GetLevelMissionState(CurrentLevelNumber[0]);
    if (m & 1) {
        StartPieceScript(piece, D_800D2AA0, 1, 0, 0);
    }
    if (m & 4) {
        StartPieceScript(piece, D_800D2AA0, 3, 0, 0);
    }
    if (m & 2) {
        StartPieceScript(piece, D_800D2AA0, 5, 0, 0);
    }
}

// 0x800A2328
/* Starts script n in every loaded world object (word 4 == 0). */
void StartScriptInAllPieces(int n)
{
    u16 i;

    for (i = 0; i < WorldObjectCount; i++) {
        MapObj *o = MAP_OBJ(i);

        if (o != NULL && *(u32 *)&o->f04 == 0) {
            StartPieceScript(o, D_800D2AA0, (s16)n, 0, 0);
        }
    }
}

// 0x800A23E4
/* Mission state bits of a level: 1 / 2 = not done / done (bit 0x1000 of its entry in D_800D0AEC), 0x20 = no mission
 * running (D_800D28C2 == 0), 0x10 = a mission runs, 8 instead of 0x10 when it is overdue (D_800D28F7 < D_800D28C2) and
 * the level is not the current one, 0x40 = current level, 4 instead of 1 / 2 when the current level has a mission.
 * During the attract replay states (GameState 12, 13) always 0x54. */
int GetLevelMissionState(u32 level)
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
    if ((u32)(GameState - 12) < 2) {
        fl = 0x54;
    }
    return fl;
}

// 0x800A2508
/* Clears the script variables Var(lo..hi). */
void ClearScriptVars(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        D_800D28A0[i] = 0;
    }
}

// 0x800A2548
/* Clears the script flags Flag(lo..hi). */
void ClearScriptFlags(u32 lo, u32 hi)
{
    u16 i;

    for (i = lo; i <= (u16)hi; i++) {
        D_800D29A8[i >> 5] &= ~(1 << (i & 0x1F));
    }
}

// 0x800A25A8
/* Starts the next difficulty round of the game: clears the game clock (D_800D2770, seconds / minutes / hours D_800D28C6,
 * D_800D28C5, D_800D28C4), counts the round AreaVariant up and picks the level record table of that round (D_800D0AEC,
 * D_800D0B0C or D_800D0B28 for rounds 0, 1, 2), clears the mission variables 0x58..0x6D, 0x6F..0x78, 0x7C..0xFE and the flags
 * 0..9, 0xB..0x27, 0x5F..0x88, 0x8C..0x96, 0x99..0xA8, 0xAA..0xFF and clears the start position unless bit 0x2000 of D_800D2A94
 * is set. */
void StartNextDifficultyRound(void)
{
    u8 round = AreaVariant[0];

    D_800D2770 = 0;
    D_800D28C6 = 0;
    D_800D28C5 = 0;
    D_800D28C4 = 0;
    round++;
    AreaVariant[0] = round;
    D_800D2A94[0] = (D_800D2A94[0] & ~0x88) | 0x4000;
    if (round == 1) {
        D_800D2768 = (u8 *)D_800D0B0C;
    } else if (round < 2) {
        if (round == 0) {
            D_800D2768 = (u8 *)D_800D0AEC;
        }
    } else if (round == 2) {
        D_800D2768 = (u8 *)D_800D0B28;
    }
    D_800D290E = 0;
    ClearScriptVars(0x58, 0x6D);
    ClearScriptVars(0x6F, 0x78);
    ClearScriptVars(0x7C, 0xFE);
    ClearScriptFlags(0, 9);
    ClearScriptFlags(0xB, 0x27);
    ClearScriptFlags(0x5F, 0x88);
    ClearScriptFlags(0x8C, 0x96);
    ClearScriptFlags(0x99, 0xA8);
    ClearScriptFlags(0xAA, 0xFF);
    D_800D287A = 0;
    if (!(D_800D2A94[0] & 0x2000)) {
        ClearPlayerStartPoint();
    }
}

// 0x800A2714
/* Marks the current level record as done (bit 0x1000 of its first halfword), moves to the next record (4 bytes on),
 * ends the mission (D_800D28C2 = 0), counts the missions done in D_800D290E and sets the next mission's time (StoreClockInLevelRecord). */
void FinishCurrentMission(void)
{
    u8 *p = D_800D2768;

    *(u16 *)p |= 0x1000;
    D_800D2768 = p + 4;
    D_800D28C2 = 0;
    D_800D290E++;
    StoreClockInLevelRecord();
}

// 0x800A2778
/* Starts a mission for the current level record (unless it is the 0xFF terminator): D_800D28C2 = 1, the mission time
 * variable Var(0x56) = 40 + random % 30, gets the level state; when both bits 0x44 are set (current level, mission running)
 * it starts script 2 in the world objects; for a level record of kind 6 the time is 30 + 5 * D_800D292F; ends with ShuffleEventOrder. */
void StartMission(void)
{
    u16 r;

    if (D_800D2768[0] != 0xFF) {
        r = GetRandomNumber();
        D_800D28C2 = 1;
        D_800D28A0[0x56] = r % 30 + 0x28;
        if ((GetLevelMissionState(CurrentLevelNumber[0]) & 0x44) == 0x44) {
            StartScriptInAllPieces(2);
        }
        if (D_800D2768[0] == 6) {
            D_800D28A0[0x56] = D_800D292F * 5 + 0x1E;
        }
        ShuffleEventOrder();
    }
}

// 0x800A286C
/* Level number of the current mission: byte 4 of the level record while a mission runs, otherwise byte 0. */
u16 GetCurrentMissionLevel(void)
{
    if (D_800D28C2 != 0) {
        return D_800D2768[4];
    }
    return D_800D2768[0];
}

// 0x800A28B0
/* Maps the mission level (GetCurrentMissionLevel) to a table byte D_800D0B4C[level]; 0xFF stays 0xFF. */
u8 GetMissionLevelTableByte(void)
{
    u16 lv = GetCurrentMissionLevel();

    if (lv == 0xFF) {
        return 0xFF;
    }
    return D_800D0B4C[lv];
}

// 0x800A28EC
/* Table byte D_800D0B4C[level] of the current record when a mission runs (D_800D28C2 != 0) and the record is not the 0xFF
 * terminator, otherwise 0xFF. */
u8 GetMissionTableByte(void)
{
    u8 lv;

    if (D_800D28C2 == 0) {
        return 0xFF;
    }
    lv = D_800D2768[0];
    if (lv == 0xFF) {
        return 0xFF;
    }
    return D_800D0B4C[lv];
}

// 0x800A2930
/* Looks the level up in the 24 entry table D_800D0AEC (4 bytes per entry, byte 0 = level); on a hit with a valid pair
 * (byte 2 not -1) stores the signed bytes 2 and 3 in *a and *b and returns 1, otherwise returns 0 (*a = *b = 0). */
u16 LookupLevelPair(u32 level, u16 *a, u16 *b)
{
    int i = 0;
    int found = -1;
    u8 *t = (u8 *)D_800D0AEC;
    u8 *e;

    level &= 0xFFFF;
    *a = 0;
    *b = 0;
    do {
        if (level == t[(u16)i * 4]) {
            found = i;
            break;
        }
        i++;
    } while ((u16)i < 0x18);
    if ((s16)found == -1) {
        return 0;
    }
    e = t + (s16)found * 4;
    if ((s8)e[2] == -1) {
        return 0;
    }
    *a = (s8)e[2];
    *b = (s8)e[3];
    return 1;
}

// 0x800A29E4
/* Converts the game clock (D_800D28C4 * 120 + D_800D28C5 * 2 + D_800D28F6 half seconds) into the time of the current
 * level record: byte 2 = minutes (t / 120), byte 3 = seconds ((t / 2) % 60). */
void StoreClockInLevelRecord(void)
{
    u32 t = D_800D28C5 * 2 + D_800D28C4 * 120 + D_800D28F6;

    D_800D2768[2] = t / 120;
    D_800D2768[3] = (t >> 1) % 60;
}

// 0x800A2A68
/* Advances the game clock by a (in 1/60 s ticks): D_800D2770 ticks, D_800D28C6 seconds, D_800D28C5 minutes, D_800D28C4
 * hours (setting bits 0x22 of D_800D2A94 after 12 hours). Whenever a second (resp. minute) passes it counts the two byte
 * timers D_800D28C0 / D_800D28BE down; the mission countdown D_800D28F6 runs per second, then the mission is started
 * (StartMission) when it reaches 0, while a running mission (D_800D28C2) counts up to 0xFE and ends with bit 0x800 of
 * the record set (FinishCurrentMission) when the level state has bit 8. Stores the level state in D_800D2A90 and returns 1 when
 * a second boundary was passed at a point that counts, else 0. */
u16 AdvanceGameClock(int a)
{
    u16 s1 = 0;
    u16 min = 0;
    u16 t;
    u8 old;
    u8 c5;
    u8 c2;
    u32 st;

    t = D_800D2770 + a;
    D_800D2770 = t;
    if ((u16)t >= 0x3C) {
        D_800D2770 = t - 0x3C;
        old = D_800D28C6;
        D_800D28C6 = old + 1;
        if (old < 0x1E) {
            s1 = !((u8)(old + 1) < 0x1E);
        }
        if ((u8)(old + 1) >= 0x3C) {
            s1 = 1;
            c5 = D_800D28C5;
            D_800D28C6 = old - 0x3B;
            D_800D28C5 = c5 + 1;
            min = 1;
            if ((u8)(c5 + 1) >= 0x3C) {
                u8 c4 = D_800D28C4;

                D_800D28C5 = c5 - 0x3B;
                D_800D28C4 = c4 + 1;
                if ((u8)(c4 + 1) >= 0xC) {
                    D_800D2A94[0] |= 0x22;
                }
            }
        }
    }
    if (s1 != 0) {
        if (D_800D28C0[0] != 0) {
            D_800D28C0[0]--;
        }
        if (D_800D28C0[1] != 0) {
            D_800D28C0[1]--;
        }
        if (min != 0) {
            if (D_800D28BE[0] != 0) {
                D_800D28BE[0]--;
            }
            if (D_800D28BE[1] != 0) {
                D_800D28BE[1]--;
            }
        }
        c2 = D_800D28C2;
        if (c2 == 0) {
            if (D_800D28F6 != 0) {
                D_800D28F6--;
            }
            if (min != 0) {
                StoreClockInLevelRecord();
            }
            if (D_800D2768[0] != 0xFF && D_800D28F6 == 0) {
                StartMission();
            }
        } else {
            if (c2 < 0xFE) {
                D_800D28C2 = c2 + 1;
            }
            st = GetLevelMissionState(CurrentLevelNumber[0]);
            if ((st & 0x44) == 0x44) {
                StartScriptInAllPieces(4);
            }
            if (st & 8) {
                *(u16 *)D_800D2768 |= 0x800;
                FinishCurrentMission();
            }
        }
    }
    D_800D2A90 = GetLevelMissionState(CurrentLevelNumber[0]);
    return s1;
}

// 0x800A2D10
/* Per frame update of the game variables: measures the frames since the last call (VSync(-1), clamped to 1..5) into
 * Var(0x11), steps the counters D_800D28B0 (masked copies in D_800D28AA..AF), fills Var(0..7) with random numbers of
 * 2, 3, 4, 5, 6, 7 and 8 bits (Var(7) only when D_800D28AD is 0), builds the sine tables D_800D28B4..B7 (sine / 34 - 128) and
 * D_800D28B8..BB (sine / 128 - 128) from the counter, advances the game clock when `tick` is set (AdvanceGameClock) and, when a
 * second passed in the levels 0, 0x10, 0x11, counts the timers D_800D2947..D_800D295A down; then refreshes the level state,
 * copies the record flags to D_800D28CC and starts the record's level when it is the 0xFF record that is not done yet. */
void UpdateGameVariables(u32 tick)
{
    int now, d;
    u32 b0;
    u32 a0;
    u16 r;
    u8 *p;
    u16 h;

    D_800D276C = D_800D29A0;
    now = VSync(-1);
    d = now - D_800D276C;
    D_800D29A0 = now;
    if (d >= 6) {
        d = 5;
    } else if (d <= 0) {
        d = 1;
    }
    D_800D28A0[0x11] = d;
    b0 = D_800D28B0 + 1;
    D_800D28AA = b0 & 3;
    D_800D28AB = b0 & 7;
    D_800D28AC = b0 & 0xF;
    D_800D28AD = b0 & 0x1F;
    D_800D28AE = b0 & 0x3F;
    D_800D28AF = b0 & 0x7F;
    D_800D28B0 = b0;
    D_800D28A0[0] = GetRandomNumber() & 3;
    D_800D28A0[1] = GetRandomNumber() & 7;
    D_800D28A0[2] = GetRandomNumber() & 0xF;
    D_800D28A0[3] = GetRandomNumber() & 0x1F;
    D_800D28A0[4] = GetRandomNumber() & 0x3F;
    D_800D28A0[5] = GetRandomNumber() & 0x7F;
    D_800D28A0[6] = GetRandomNumber();
    if (D_800D28AD == 0) {
        D_800D28A0[7] = GetRandomNumber();
    }
    a0 = (b0 & 0xFF) << 7;
    D_800D28B4 = SineTable[a0 & 0xFFF] / 34 - 0x80;
    D_800D28B5 = SineTable[(a0 + 0x400) & 0xFFF] / 34 - 0x80;
    D_800D28B6 = SineTable[(a0 + 0x800) & 0xFFF] / 34 - 0x80;
    D_800D28B7 = SineTable[(a0 + 0xC00) & 0xFFF] / 34 - 0x80;
    D_800D28B8 = SineTable[a0 & 0xFFF] / 128 - 0x80;
    D_800D28B9 = SineTable[(a0 + 0x400) & 0xFFF] / 128 - 0x80;
    D_800D28BA = SineTable[(a0 + 0x800) & 0xFFF] / 128 - 0x80;
    D_800D28BB = SineTable[(a0 + 0xC00) & 0xFFF] / 128 - 0x80;
    r = 0;
    if ((u16)tick != 0) {
        r = AdvanceGameClock(D_800D28A0[0x11]);
    }
    if (r != 0) {
        u8 lv = CurrentLevelNumber[0];

        if (lv == 0 || (u32)(lv - 0x10) < 2) {
            for (p = CurrentLevelNumber + 0x80; p < CurrentLevelNumber + 0x94; p++) {
                if (*p != 0) {
                    *p = *p - 1;
                }
            }
        }
    }
    UpdateLevelState();
    if (D_800D2A90 & 0x10) {
        D_800D28CC = *(u16 *)D_800D2768;
    } else {
        D_800D28CC = 0;
    }
    h = *(u16 *)D_800D2768;
    if ((h & 0xFF) == 0xFF && !(h & 0x1000) && !(D_800D2A94[0] & 0x80)) {
        int type;
        u8 rd = AreaVariant[0];

        if (rd == 1) {
            type = 1;
        } else if (rd == 2) {
            type = 8;
        } else {
            type = 4;
        }
        *(u16 *)D_800D2768 |= 0x1000;
        ChangeSpawnKindWithFade(type);
    }
}

// 0x800A3190
/* Recomputes the level state D_800D2A90 for the current level (GetLevelMissionState). */
void UpdateLevelState(void)
{
    D_800D2A90 = GetLevelMissionState(CurrentLevelNumber[0]);
}

// 0x800A31C0
/* Tests whether the range [a, a + len] lies inside the mission progress window: the window ends at the mission counter
 * D_800D28C2 (0 when state bit 0 is set, 0xFF when bit 1 is set); returns 1 when a <= end and a + len >= end, else 0. */
u16 IsInMissionProgressWindow(u32 a, u32 len)
{
    u32 st = D_800D2A90;
    u32 end = D_800D28C2;

    if (st & 1) {
        end = 0;
    }
    end &= 0xFFFF;
    if (st & 2) {
        end = 0xFF;
        end &= 0xFFFF;
    }
    a &= 0xFFFF;
    if (end < a) {
        return 0;
    }
    return !((int)(a + (len & 0xFFFF)) < (int)end);
}

// 0x800A3218
/* Shuffles the level table D_800D0AEC (4 byte entries): 24 times picks two entries lo + rand % (hi - lo) that are different,
 * inside the 24 entries, not already swapped as that pair and neither marked with bit 0x2000, and swaps them (halfword 0 and
 * bytes 2, 3). */
void ShuffleLevelTable(u32 lo, u32 hi)
{
    u32 seenA[24];
    u32 seenB[24];
    u8 *t = (u8 *)D_800D0AEC;
    u32 n;
    u32 i, j;
    u32 a, b;

    hi &= 0xFFFF;
    n = hi - (lo & 0xFFFF);
    for (i = 0; i < 24; i++) {
        seenA[i] = 0;
        seenB[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        u16 r1 = GetRandomNumber();
        u16 r2;

        a = r1 % n + (lo & 0xFFFF);
        r2 = GetRandomNumber();
        b = r2 % n + (lo & 0xFFFF);
        if (a < 0x18 && b < 0x18 && a != b) {
            u16 ok = 1;

            for (j = 0; j < 24; j++) {
                if (a == seenA[j] && b == seenB[j]) {
                    ok = 0;
                }
            }
            if (ok && !(*(u16 *)(t + a * 4) & 0x2000) && !(*(u16 *)(t + b * 4) & 0x2000)) {
                u8 *ea = t + a * 4;
                u8 *eb = t + b * 4;
                u16 h1, h2;
                u8 c2, c3;

                seenA[i] = a;
                seenB[i] = b;
                h1 = *(u16 *)ea;
                h2 = *(u16 *)eb;
                c2 = eb[2];
                c3 = eb[3];
                *(u16 *)eb = h1;
                eb[2] = ea[2];
                eb[3] = ea[3];
                *(u16 *)ea = h2;
                ea[2] = c2;
                ea[3] = c3;
            }
        }
    }
}

// 0x800A33D4
/* Resets the whole game progress for a new game: clears Var(0..0xFF) and the flag words, seeds the random time stamps
 * D_800D29A0 / D_800D276C with VSync(-1), sets the current level to 0xFF with EffectModeBits = 0x41, clears the game clock and
 * the state flags, clears the three per level tables (halfword D_800D2778, byte D_800D2878, 5 bytes D_800D27C8 per level, 33
 * levels), shuffles three groups of the level table (0..6, 8..13, 15..22) and starts at level 2 with the first level record
 * and a random countdown D_800D28F6 = 40 + rand % 20 (D_800D28F7 = 20). */
void ResetGameProgress(void)
{
    s16 i, j;
    int t;
    u16 r;

    for (i = 0; i < 0x100; i++) {
        D_800D28A0[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        D_800D29A8[i] = 0;
    }
    t = VSync(-1);
    D_800D29A0 = t;
    D_800D276C = t;
    EffectModeBits[0] = 0x41;
    CurrentLevelNumber[0] = 0xFF;
    D_800D2770 = 0;
    D_800D28C6 = 0;
    D_800D28C5 = 0;
    D_800D28C4 = 0;
    D_800D2A94[0] = 0;
    for (i = 0; i < 0x21; i++) {
        D_800D2778[i] = 0;
        D_800D2878[i] = 0;
        for (j = 0; j < 5; j++) {
            D_800D27C8[i * 5 + j] = 0;
        }
    }
    ShuffleLevelTable(0, 7);
    ShuffleLevelTable(8, 0xE);
    ShuffleLevelTable(0xF, 0x17);
    D_800D2768 = (u8 *)D_800D0AEC;
    D_800D28C2 = 0;
    r = GetRandomNumber();
    D_800D28F7 = 0x14;
    CurrentLevelNumber[0] = 2;
    EffectModeBits[0] = 0;
    D_800D28F6 = r % 20 + 0x28;
    StoreClockInLevelRecord();
}

// 0x800A35E4
/* Resets the mission variables and flags for a level: clears Var(0x3C..0x4F) and Flag(0x3C..0x4F), for level 0 and the
 * levels 0x10 / 0x11 also Var(0xA7..0xBA); for a level other than 0xFF copies 5 bytes of D_800D27C8[level * 5] to D_800D28F0
 * and sets or clears Flag(0x50..0x5F) from the bits of the halfword D_800D2778[level]; finally D_800D28F5 =
 * D_800D2878[level]. */
void ResetLevelMissionVars(u32 level)
{
    s16 i;

    for (i = 0x3C; i < 0x50; i++) {
        D_800D28A0[i] = 0;
    }
    for (i = 0x3C; i < 0x50; i++) {
        D_800D29A8[i / 32] &= ~(1 << (i & 0x1F));
    }
    if ((u16)level == 0 || (u16)(level - 0x10) < 2) {
        for (i = 0xA7; i < 0xBB; i++) {
            D_800D28A0[i] = 0;
        }
    }
    if ((u16)level != 0xFF) {
        for (i = 0; i < 5; i++) {
            D_800D28F0[i] = D_800D27C8[(u16)level * 5 + i];
        }
        for (i = 0; i < 0x10; i++) {
            if ((D_800D2778[(u16)level] >> i) & 1) {
                D_800D29A8[(i + 0x50) / 32] |= 1 << ((i + 0x50) & 0x1F);
            } else {
                D_800D29A8[(i + 0x50) / 32] &= ~(1 << ((i + 0x50) & 0x1F));
            }
        }
    }
    D_800D28F5 = D_800D2878[(u16)level];
}

// 0x800A3804
/* Stores the state of a level that was just left: for a level other than 0xFF, when the level state has both bits 0x50 the
 * record is finished (FinishCurrentMission, SetCurrentLevelId(1)); copies the 5 bytes D_800D28F0 to D_800D27C8[level * 5], rebuilds
 * the halfword D_800D2778[level] from Flag(0x50..0x5F) and counts the visits D_800D2878[level] up to 0xFF. */
void StoreLeftLevelState(u32 level)
{
    u16 i;
    u16 s0 = level;

    if (s0 != 0xFF) {
        if ((GetLevelMissionState(s0) & 0x50) == 0x50) {
            FinishCurrentMission();
            SetCurrentLevelId(1);
        }
        for (i = 0; i < 5; i++) {
            D_800D27C8[s0 * 5 + i] = D_800D28F0[i];
        }
        D_800D2778[s0] = 0;
        for (i = 0; i < 0x10; i++) {
            if (D_800D29A8[(i + 0x50) / 32] & (1 << ((i + 0x50) & 0x1F))) {
                D_800D2778[s0] |= 1 << i;
            }
        }
        if (D_800D2878[s0] < 0xFF) {
            D_800D2878[s0]++;
        }
    }
}

// 0x800A395C
/* Sets the state flags 0xC0 in D_800D2A94 in round 2, otherwise 0x88. */
void SetRoundStateFlags(void)
{
    if (AreaVariant[0] == 2) {
        D_800D2A94[0] |= 0xC0;
    } else {
        D_800D2A94[0] |= 0x88;
    }
}

// 0x800A39A0
/* Script command: sets the round state flags (SetRoundStateFlags), goes on with the next command (3). */
int ScriptSetRoundStateFlags(const u8 *cmd, Fsm *f)
{
    SetRoundStateFlags();
    return 3;
}

// 0x800A39C0
/* Script command: switches the main loop to state 7, sets the state flags 0x22 in D_800D2A94, returns 3. */
int ScriptEnterState7(const u8 *cmd, Fsm *f)
{
    GameState = 7;
    D_800D2A94[0] |= 0x22;
    return 3;
}

// 0x800A39E8
/* Script condition: returns 3 (go on) when the level in byte 1 of the command has both state bits 0x41, otherwise 1 (wait). */
int ScriptWaitLevelState(const u8 *cmd, Fsm *f)
{
    if ((GetLevelMissionState(cmd[1]) & 0x41) == 0x41) {
        return 3;
    }
    return 1;
}

// 0x800A3A20
/* Debug status line of the game state: when the flag is set and the pad shows none of the wanted buttons it advances the
 * clock (AdvanceGameClock: 20 ticks, 10 times 60 ticks) and, unless a button of D_80082B80 is held, sets the round state
 * flags; then prints the state bits of the current level and the clock, mission and record values with two sprintf calls and
 * draws the text at (16, 170). */
void DrawGameStateDebugLine(int flag)
{
    char buf[0x20];
    char out[0x80];
    u32 st;
    s16 i;
    const char *s1, *s2, *s3, *s4, *s5;

    if ((u16)flag != 0) {
        if (!(D_80082B46[0] & D_80082B7A)) {
            AdvanceGameClock(0x14);
        }
        if (!(D_80082B46[0] & D_80082B76)) {
            for (i = 0; i < 10; i++) {
                AdvanceGameClock(0x3C);
            }
        }
        if (!(PadButtons[0] & D_80082B80)) {
            SetRoundStateFlags();
        }
    }
    st = GetLevelMissionState(CurrentLevelNumber[0]);
    s1 = (st & 1) ? D_8008DE90 : D_8008DE94;
    s2 = (st & 2) ? D_8008DE98 : D_8008DE94;
    s3 = (st & 4) ? D_8008DE9C : D_8008DE94;
    s4 = (st & 0x10) ? D_8008DEA0 : D_8008DE94;
    s5 = (st & 0x40) ? D_8008DEA8 : D_8008DE94;
    sprintf(buf, D_8008DE80, s1, s2, s3, s4, s5);
    sprintf(out, D_8008DEB0, AreaVariant[0], D_800D28C4, D_800D28C5, D_800D28C6, (u16)st, buf,
            (D_800D2A94[0] & 0x80) ? D_8008DF40 : D_8008DF4C, (D_800D2A94[0] & 0x40) ? D_8008DF54 : D_8008DE94, D_800D28F6,
            D_800D28F7, D_800D28C2, (s8)D_800D2768[2], (s8)D_800D2768[3]);
    DrawText(0xFF, 0x10, 0xAA, out);
}

// 0x800A3CB0
/* Copies the game progress between the variables and a save buffer: Var table (0x100 bytes at +0xE18), flags (+0xF18), the
 * per level tables (+0xF5A, +0xF9C, +0xF38), the level table D_800D0AEC (+0x11AC), D_8007C878 (+0x12B8) and with mode 1 (save)
 * also D_800D1BA8 (+0x12C4), the state flags (+0x12AC), the level record index (+0x12B0) and NostalgiaHighScore (+0x12B4); mode 0
 * restores them. */
void CopyGameProgress(u8 *buf, u32 mode)
{
    mode &= 0xFFFF;
    CopyBuffer(D_800D28A0, buf + 0xE18, 0x100, mode);
    CopyBuffer(D_800D29A8, buf + 0xF18, 0x20, mode);
    CopyBuffer(D_800D2778, buf + 0xF5A, 0x42, mode);
    CopyBuffer(D_800D27C8, buf + 0xF9C, 0xA5, mode);
    CopyBuffer(D_800D2878, buf + 0xF38, 0x21, mode);
    CopyBuffer(D_800D0AEC, buf + 0x11AC, 0x60, mode);
    CopyBuffer(&D_8007C878, buf + 0x12B8, 0xC, mode);
    if (mode != 0) {
        *(u16 *)(buf + 0x12C4) = D_800D1BA8;
        FLD32(buf, 0x12AC) = D_800D2A94[0];
        FLD32(buf, 0x12B0) = ((u8 *)D_800D2768 - (u8 *)D_800D0AEC) >> 2;
        FLD32(buf, 0x12B4) = NostalgiaHighScore;
    } else {
        D_800D1BA8 = *(u16 *)(buf + 0x12C4);
        D_800D2A94[0] = FLD32(buf, 0x12AC);
        D_800D2768 = (u8 *)D_800D0AEC + (FLD32(buf, 0x12B0) << 2);
        NostalgiaHighScore = FLD32(buf, 0x12B4);
    }
}

// 0x800A3E10
/* Restores the game progress from the buffer (CopyGameProgress with mode 0). */
void LoadGameProgress(void *buf)
{
    CopyGameProgress(buf, 0);
}

// 0x800A3E30
/* Saves the game progress into the buffer (CopyGameProgress with mode 1). */
void SaveGameProgress(u8 *buf)
{
    CopyGameProgress(buf, 1);
}

// 0x800A3E50
/* Draws the sky scenery band (7 tiles) when the view angle (rotation y of the work base, normalised to -0x800..0x800) is
 * negative: the tiles sit on a 170 unit grid scrolled by the angle (x from the remainder, tile index from the quotient mod
 * 12). In the levels 0, 0x10, 0x11 the tile at index 0 is the sprite of the scene object chain, else a random decoration
 * (0x40 | rand & 0x3D) from the table D_800D1060. */
void DrawSkyScenery(void)
{
    u8 *wb = (u8 *)GetCameraBlock();
    int ang = (s16)FLD16(wb, 0x10);
    u8 *tex;
    int s5, a2, a1, q1, x, s1, s2, s4, i;

    if (ang > 0x800) {
        ang -= 0x1000;
    }
    if ((s16)ang >= 0) {
        return;
    }
    tex = (u8 *)GetTextureOffset(6);
    s5 = GetCameraYawSpeed();
    a2 = 0x1000 - FLD16(wb, 0x12);
    a1 = (s16)a2;
    q1 = (s16)(a1 / 170);
    x = (s16)(a1 - q1 * 170);
    a1 = -(x << 6);
    s4 = (u16)(a2 - 0x401) < 0x7FF;
    s1 = q1 % 12;
    s2 = a1 / 170;
    for (i = 0; i < 7; i++) {
        u32 shade;
        u8 *s0;
        int lv = CurrentLevelNumber[0];
        int idx;

        if ((lv == 0 || (u32)(lv - 0x10) < 2) && (s16)s1 == 0 && s4) {
            shade = 0x50;
            s0 = (u8 *)FLD32(FLD32(FLD32(FLD32(CurrentScene[0], 0x38), 0x2C), 0x228), 0x2C) + 0x800;
        } else {
            s0 = tex + ((s8)D_800D1060[(s16)s1 * 2] << 4);
            shade = (GetRandomNumber() & 0x3D) | 0x40;
        }
        idx = (s16)s1 * 2;
        QueueScaledTexturedQuad((s16)s2, (s16)(-D_800D1060[idx + 1] - s5), (const TexRect *)s0, shade, ONE);
        a1 = (s16)(s1 + 1);
        s1 = a1 % 12;
        s2 += 0x40;
    }
}

// 0x800A40AC
/* Draws a scrolling background of 4 columns by 3 rows of 55 unit tiles (tile numbers from the byte table D_8008DF58, 4 per
 * row) shifted by the view angle (rotation y of the work base) and the scene height GetCameraYawSpeed(). */
void DrawScrollingBackground(void)
{
    u8 *wb = (u8 *)GetCameraBlock();
    u8 *tex = (u8 *)GetTextureOffset(9);
    int v1 = (s16)(0x1000 - FLD16(wb, 0x12));
    int q = v1 / 256;
    int s3 = q % 8;
    int t;
    u32 s2;
    int s5;
    int s4, s1, s0;

    t = ((s16)(v1 - (q << 8))) << 7;
    t = -t;
    if (t < 0) {
        t += 0xFF;
    }
    s2 = (u32)t >> 8;
    s5 = GetCameraYawSpeed();
    for (s4 = 0; s4 < 4; s4++) {
        s0 = (s16)s3;
        for (s1 = 0; s1 < 3; s1++) {
            int col = s0 % 4;
            int row = s1;

            QueueScaledTexturedQuad((s16)s2, (s16)(row * 55 - (s5 + 0x28)), (const TexRect *)(tex + (D_8008DF58[row * 4 + col] << 4)), 0x46, 0x2000);
        }
        s2 += 0x80;
        s3 = (s16)(s3 + 1) % 8;
    }
}

// 0x800A4270
/* Sets the height of the wipe bar D_800D108E to 60 - GetCameraYawSpeed() and draws it (QueueGouraudQuadColours). */
void UpdateWipeBarHeight(void)
{
    D_800D108E = 0x3C - GetCameraYawSpeed();
    QueueGouraudQuadColours3(D_800D1088, D_800D1078, 0);
}

// 0x800A42B8
/* Computes the wipe bar position from the view angle (rotation y + 0x400, 12 bit): (0x800 - angle) / 8 clamped to
 * 0..0xF0, stored minus 0xF0 in D_800D10A2, then draws the bar (QueueGouraudQuadColours). */
void UpdateWipeBarPosition(void)
{
    int v = (0x800 - (((s16)FLD16(GetCameraBlock(), 0x10) + 0x400) & 0xFFF)) >> 3;
    int a;

    if (v > 0xF0) {
        a = 0xF0;
    } else if (v < 0) {
        a = 0;
    } else {
        a = v;
    }
    D_800D10A2 = a - 0xF0;
    QueueGouraudQuadColours3(D_800D10A0, D_800D1090, 0);
}

// 0x800A4334
/* Draws the map effects selected by the map flags MapFlags: bit 0x10 DrawScrollingBackground, bit 8 DrawSkyScenery, then bit 0x20
 * the wipe bar UpdateWipeBarHeight, otherwise bit 0x40 UpdateWipeBarPosition. */
void DrawMapEffects(void)
{
    if (MapFlags[0] & 0x10) {
        DrawScrollingBackground();
    }
    if (MapFlags[0] & 8) {
        DrawSkyScenery();
    }
    if (MapFlags[0] & 0x20) {
        UpdateWipeBarHeight();
    } else if (MapFlags[0] & 0x40) {
        UpdateWipeBarPosition();
    }
}

// 0x800A43C8
/* Polls the pad (UpdatePadPorts) and returns 1 when none of the buttons of D_80082B8E is held, else 0. */
int IsNoButtonHeld(void)
{
    UpdatePadPorts();
    return (D_80082B8E & PadButtons[0]) == 0;
}
