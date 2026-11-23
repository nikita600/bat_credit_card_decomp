/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x8009B620-0x8009E4D8: hypothetical source file overlay2/hud.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/hud.h"
#include "core/font.h"
#include "core/map.h"
#include "core/prims.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "overlay2/gadgetmenu.h"

// 0x8009B620
/* Tests whether the id in halfword 1 of the actor's flag block is listed in the 0xFFFF terminated table ActorIdTable. */
u16 IsActorIdListed(Actor *a)
{
    u16 id = P32_GET(a->f68)[1];
    u8 i = 0;

    if (ActorIdTable[0].id == 0xFFFF) {
        return 0;
    }
    do {
        if (ActorIdTable[i].id == id) {
            return 1;
        }
        i++;
    } while (ActorIdTable[i].id != 0xFFFF);
    return 0;
}

// 0x8009B694
/* Stores the value in NearClipDistance (near clip distance?). */
void SetNearClipDistance(u32 v)
{
    NearClipDistance = v;
}

// 0x8009B6A4
/* When the value equals NearClipDistance, clears NearClipDistance and sets HudRightPicture to -1. */
void ResetNearClipIfMatches(int v)
{
    if (v == NearClipDistance) {
        NearClipDistance = 0;
        HudRightPicture = -1;
    }
}

// 0x8009B6D0
/* Stores the halfword in HudBlendValue. */
void SetHudBlendValue(int v)
{
    HudBlendValue = v;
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
    r = &FlashRecords[idx];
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
    FlashRec *r = &FlashRecords[idx];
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
    u16 *p = ((LevelDataArea *)P32_GET(LevelDataBase))->minimap + x / 4 + y * 8;

    switch (x & 3) {
    case 1: sh = 4; break;
    case 2: sh = 8; break;
    case 3: sh = 12; break;
    }
    *p = (*p & ~(0xF << sh)) | (val << sh);
}

// 0x8009B978
/* Builds the 32 x 32 cell minimap around the player (2 bits per cell, 4 cells per halfword) in the buffer at level data
 * + 0x9800, centres the view (MinimapCenterX / MinimapCenterZ) and uploads the buffer to VRAM. Always returns 2. */
int BuildMinimapBuffer(void)
{
    if (P32_GET(LevelDataBase) != 0) {
        Vec3 pos;
        Actor *scene;
        u32 *map = (u32 *)OverlayLoadArea;
        u16 *out;
        u32 cx;
        u32 cz;
        u32 px;
        u32 pz;
        u16 n = 0;
        u32 acc = 0;
        u16 row;
        u16 col;
        int dx;
        int dz;
        u16 *tex;
        Rect rect;

        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        scene = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
        GetCurrentLevelStartWorldPos(&pos);
        cx = (u32)pos.x >> 15;
        cz = (u32)pos.z >> 15;
        out = ((LevelDataArea *)P32_GET(LevelDataBase))->minimap;
        px = (u32)scene->x >> 15;
        pz = (u32)scene->z >> 15;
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
        MinimapCenterX = 0xF - dx;
        MinimapCenterZ = dz - 0xF;
        tex = GetTextureListA(6);
        rect.x = tex[0];
        rect.y = tex[1] + 0x20;
        rect.w = 8;
        rect.h = 0x20;
        LoadImage(&rect, ((LevelDataArea *)P32_GET(LevelDataBase))->minimap);
        DrawSync(0);
    }
    return 2;
}

// 0x8009BC20
/* Minimap scroll animation: adds the step PanelSlideStep to the phase PanelSlidePhase; below 0 both are cleared, above ONE the phase
 * is clamped, the step reversed and the callback MinimapScrollCallback called. */
void UpdateMinimapScroll(void)
{
    if (PanelSlideStep != 0) {
        PanelSlidePhase += PanelSlideStep;
        if (PanelSlidePhase < 0) {
            PanelSlideStep = 0;
            PanelSlidePhase = 0;
        }
        if (PanelSlidePhase > ONE) {
            PanelSlidePhase = ONE;
            PanelSlideStep = -PanelSlideStep;
            if (P32_GET(MinimapScrollCallback) != 0) {
                P32_GET(MinimapScrollCallback)();
            }
        }
    }
}

// 0x8009BCB4
/* Starts the minimap scroll: stores the callback and a step of 0x100. */
void StartMinimapScroll(MapScrollCb cb)
{
    P32_SET(MinimapScrollCallback, cb);
    PanelSlideStep = 0x100;
}

// 0x8009BCD0
/* Draws the rotating minimap disc and its cursor arrow when bit 2 of the actor's flags is set: the disc texture is
 * placed with the screen offset moved by the map scroll (MinimapCenterX / MinimapCenterZ) rotated by the angle at p + 0x12,
 * the arrow is drawn twice (coloured, then grey) and its primitive gets bit 1 of byte 7 set. */
void DrawMinimapDisc(Actor *a, int b, Actor *p)
{
    if (a->stateFlags & 4) {
        int same;
        u16 ang;
        s16 rot[3];
        u8 rgb[3];
        TexRect *tex;
        void *out[2];
        PolyFT4 *prim;
        int r;
        int scale;
        int ofs;
        int s;
        int c;
        int t;

        same = (u16)(GetMissionTableByte() ^ GetCurrentLevelId()) == 0;
        ang = (u16)p->rotY;
        rot[0] = 0;
        rot[1] = 0;
        rot[2] = 0;
        tex = (TexRect *)GetTextureOffset(6);
        QueueTexturedQuad(out, &HudQuadRect, &tex[0x4A], HudQuadColour, 0x800);
        s = MinimapCenterX;
        c = SineTable[((s16)ang + 0x400) & 0xFFF];
        t = MinimapCenterZ;
        SetScreenOffset((s16)((((s * c + t * SineTable[ang & 0xFFF]) * 2) >> 12) + 0x10A),
                            (s16)(0xB0 - (((t * c - s * SineTable[ang & 0xFFF]) * 2) >> 12)));
        r = 0xDC;
        rot[2] = (ang + 0x800) & 0xFFF;
        if (MissionProgress != 0 && (ClockSeconds & 2) && same && MissionProgress >= 7) {
            r = 0x78;
        }
        rgb[0] = r;
        rgb[1] = 0;
        rgb[2] = 0x50;
        if ((MinimapCenterX < 0 ? -MinimapCenterX : MinimapCenterX) < 0xE &&
            (MinimapCenterZ < 0 ? -MinimapCenterZ : MinimapCenterZ) < 0xE) {
            ofs = 0x11;
            scale = 0x384;
        } else {
            rot[2] = ang + GetVectorAngle(MinimapCenterX, MinimapCenterZ) + 0x800;
            ofs = 0x4A;
            scale = 0x400;
        }
        DrawRotatedTexturedQuad(out, rot, rgb, (const u8 *)&tex[ofs], scale, 0x100);
        SetScreenOffset(0x10A, 0xB0);
        rgb[0] = 0x46;
        rgb[1] = 0x46;
        rgb[2] = 0x46;
        rot[2] = (ang + 0x800) & 0xFFF;
        DrawRotatedTexturedQuad(out, rot, rgb, (const u8 *)&tex[4], 0x1000, 0x100);
        prim = out[0];
        SetDefaultScreenOffset();
        if (prim != 0) {
            prim->code |= 2;
        }
    }
}

// 0x8009BFB4
/* Draws `count` texture quads of the HUD in a row (x = 0x5A + 4 * i, y = 0x24), all with the picture `base` of the
 * texture page 2. */
void DrawHudQuadRow(int count, int base)
{
    int i = 0;
    TexRect *tex = (TexRect *)GetTextureOffset(2);
    void *out[2];
    s16 n = count;

    tex += (s16)base;
    if (n > 0) {
        do {
            QueueTexturedQuadAt(out, (s16)(i * 4 + 0x5A), 0x24, tex, WhiteRgb, 0);
            i = (s16)(i + 1);
        } while (i < n);
    }
}

// 0x8009C068
/* Draws a gouraud text box frame piece for the box record `slot` (FlashRecords): takes a 0x28 byte primitive, fills its
 * vertices from the picture record chosen by HudPictureIndices and its colour from colA + (colB - colA) * blend / 256, sizes the
 * quad with the width record of HudBoxRows scaled by blend / 256 and links it into the ordering table. */
void DrawHudBoxFrame(int slot, int blend, TexRect *pics, u8 *colA, u8 *colB)
{
    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        PolyFT4 *prim;
        int idx;
        const TexRect *rec;
        int dw;
        int dh;
        FlashRec *box;
        s16 *sel;
        int w;
        int h;
        int x0;
        int y0;
        int bw;
        int off;
        u8 col[3];

        PRIM_TAKE(prim, PolyFT4);
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = pics + HudPictureIndices[idx];
        dw = rec->u1 - rec->u0;
        dh = rec->v2 - rec->v0;
        prim->u0 = rec->u0;
        prim->v0 = rec->v0;
        prim->u1 = rec->u0 + dw;
        prim->v1 = rec->v0;
        prim->u2 = rec->u0;
        prim->v2 = rec->v0 + dh;
        prim->u3 = rec->u0 + dw;
        prim->v3 = rec->v0 + dh;
        prim->clut = rec->clut;
        prim->tpage = rec->tpage;

        box = &FlashRecords[(s16)slot];
        sel = HudBoxRows + (s16)slot * 6;
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = pics + sel[idx];
        w = rec->u1 - rec->u0;
        h = rec->v2 - rec->v0;
        bw = (((int)(u16)w - 14) * (s16)blend) >> 8;
        if (box->flags & 0x4000) {
            off = w - bw - 6;
        } else {
            off = 7;
        }
        h = (u8)h - 1;
        prim->x0 = box->x + off;
        prim->y0 = box->y + 1;
        prim->x1 = box->x + off + bw;
        prim->y1 = box->y + 1;
        prim->x2 = box->x + off;
        prim->y2 = box->y + h;
        prim->x3 = box->x + off + bw;
        prim->y3 = box->y + h;
        col[0] = colA[0] + (((int)colB[0] - colA[0]) * (s16)blend >> 8);
        col[1] = colA[1] + (((int)colB[1] - colA[1]) * (s16)blend >> 8);
        col[2] = colA[2] + (((int)colB[2] - colA[2]) * (s16)blend >> 8);
        prim->r = col[0];
        prim->g = col[1];
        prim->b = col[2];
        prim->len = 9;
        prim->code = 0x2C;
        PRIM_LINK(prim);
    }
}

// 0x8009C3DC
/* Takes a 0x28 byte textured quad (4 vertices of 8 bytes) from the primitive buffer if 0xA8 bytes are free and fills
 * its vertex coordinates and the two texture words from the 16 byte picture record base + 16 * HudPictureIndices[frame]
 * (frame = EffectModeBits & 3, +3 on level 2). *out gets the primitive or NULL; returns `out`. */
void **AddHudTexturedQuad(void **out, TexRect *base)
{
    PolyFT4 *prim = 0;

    if (PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd) {
        int idx;
        const TexRect *rec;
        int x0;
        int y0;
        int dw;
        int dh;

        PRIM_TAKE(prim, PolyFT4);
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = base + HudPictureIndices[idx];
        x0 = rec->u0;
        dw = rec->u1 - x0;
        dh = rec->v2 - rec->v0;
        prim->u0 = rec->u0;
        prim->v0 = rec->v0;
        prim->u1 = rec->u0 + dw;
        prim->v1 = rec->v0;
        prim->u2 = rec->u0;
        prim->v2 = rec->v0 + dh;
        prim->u3 = rec->u0 + dw;
        prim->v3 = rec->v0 + dh;
        prim->clut = rec->clut;
        prim->tpage = rec->tpage;
    }
    *out = prim;
    return out;
}

// 0x8009C510
/* Draws a bar made of `value` / 60 full cells and one partial cell (value % 60 brighter step) inside the box record
 * at `box`, each a quad from AddHudTexturedQuad; the colour is yellow-ish green (flag 0) or blue (flag != 0). */
void DrawHudBar(FlashRec *box, int value, TexRect *pics, int flag)
{
    int v = (s16)value;
    int full = v / 60;
    int rest = v - full * 60;
    const TexRect *rec;
    int idx;
    int cell;
    int ht;
    int lit = 0x78;
    PolyFT4 *prim;

    idx = EffectModeBits[0] & 3;
    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    rec = pics + HudPictureOffsetTable[idx];
    cell = ((int)rec->u1 - rec->u0 - 10) / 6;
    ht = (int)rec->v2 - rec->v0 - 1;
    if ((u8)full != 0) {
        void *p;

        AddHudTexturedQuad(&p, pics);
        prim = p;
        if (prim != 0) {
            int bw = cell * (u8)full;

            prim->x0 = box->x + 4;
            prim->y0 = box->y + 1;
            prim->x1 = box->x + (bw + 4);
            prim->y1 = box->y + 1;
            prim->x2 = box->x + 4;
            prim->y2 = box->y + ((u8)ht + 1);
            prim->x3 = box->x + (bw + 4);
            prim->y3 = box->y + ((u8)ht + 1);
            if ((u16)flag) {
                prim->r = lit;
                prim->g = lit;
                prim->b = 0xA;
            } else {
                prim->r = 0xA;
                prim->g = 0xA;
                prim->b = lit;
            }
            prim->len = 9;
            prim->code = 0x2E;
            PRIM_LINK(prim);
        }
    }
    if ((u8)rest != 0) {
        void *p;

        AddHudTexturedQuad(&p, pics);
        prim = p;
        if (prim != 0) {
            int bw = cell * (u8)full;

            prim->x0 = box->x + (bw + 4);
            prim->y0 = box->y + 1;
            prim->x1 = box->x + 4 + bw + cell;
            prim->y1 = box->y + 1;
            prim->x2 = box->x + (bw + 4);
            prim->y2 = box->y + ((u8)ht + 1);
            prim->x3 = box->x + 4 + bw + cell;
            prim->y3 = box->y + ((u8)ht + 1);
            lit = 0x78 - (0x3C - rest) * 2;
            if ((u16)flag) {
                prim->r = lit;
                prim->g = lit;
                prim->b = 0xA;
            } else {
                prim->r = 0xA;
                prim->g = 0xA;
                prim->b = lit;
            }
            prim->len = 9;
            prim->code = 0x2E;
            PRIM_LINK(prim);
        }
    }
}

// 0x8009C8B0
/* Draws the in-game clock "hh:mm" (hours = (ClockHours + 19) % 24, minutes = ClockMinutes, colon shown when bit 0 of
 * ClockSeconds is set) as five digit sprites of the texture page 7 at x, y + 6. */
void DrawHudClock(int x, int y)
{
    s8 digit[5];
    int h = (ClockHours + 0x13) % 24;
    int i;
    TexRect *tex;
    u8 m;

    digit[0] = h / 10;
    digit[1] = h - (h / 10) * 10;
    digit[2] = (ClockSeconds & 1) ? 10 : -1;
    m = ClockMinutes;
    digit[3] = m / 10;
    digit[4] = m - (m / 10) * 10;
    tex = (TexRect *)GetTextureOffset(7);
    for (i = 0; i < 5; i++) {
        if (digit[i] >= 0) {
            int dx = HudOffsetTable[i];

            if (digit[i] == 1) {
                dx += 3;
            }
            DrawTexturedSpriteDefaultColour((s16)(x + dx), (s16)(y + 6), &tex[digit[i] + 0xF]);
        }
    }
}

// 0x8009CA20
/* Stores the value in HudLeftPicture. */
void SetHudLeftPicture(int v)
{
    HudLeftPicture = v;
}

// 0x8009CA30
/* Sets HudRightPicture to the value, or to -1 on the levels 2 and 9 (CurrentLevelNumber). */
void SetHudRightPicture(int v)
{
    u8 lvl = CurrentLevelNumber[0];

    if (lvl == 2 || lvl == 9) {
        HudRightPicture = -1;
    } else {
        HudRightPicture = v;
    }
}

// 0x8009CA70
/* Draws the two HUD pictures selected by HudLeftPicture (left, at x = 19) and HudRightPicture (right, right aligned to x = 300);
 * -1 = none; the picture block comes from HudPictureBlocks by the frame number (+3 on level 2). */
void DrawHudPictures(TexRect *pics)
{
    void *out[2];
    int idx;

    if (HudLeftPicture != -1) {
        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        QueueTexturedQuadAt(out, 0x13, 0x14, pics + HudPictureBlocks[idx] + HudLeftPicture, WhiteRgb, 0);
    }
    if (HudRightPicture != -1) {
        TexRect *rec;

        idx = EffectModeBits[0] & 3;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = pics + HudPictureBlocks[idx] + HudRightPicture;
        QueueTexturedQuadAt(out, 0x12C - (rec->u1 - rec->u0), 0x14, rec, WhiteRgb, 0);
    }
}

// 0x8009CBC0
/* Draws the HUD clock at x, y and then the two box records 5 and 6 of FlashRecords as texture quads moved by x, y
 * (picture block from HudBoxRows by the frame number, +3 on level 2). */
void DrawHudClockAndBoxes(TexRect *pics, int x, int y)
{
    int i;
    void *out[2];

    DrawHudClock((s16)x, (s16)y);
    i = 5;
    do {
        FlashRec *box = &FlashRecords[(s16)i];
        s16 *sel = HudBoxRows + (s16)i * 6;
        int idx = EffectModeBits[0] & 3;

        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        QueueTexturedQuadAt(out, (s16)(box->x + x), (s16)(box->y + y), pics + sel[idx], (const u8 *)box, box->flags);
        i = (s16)(i + 1);
    } while (i < 7);
}

// 0x8009CD04
/* Draws the string in font 0xFF centred on x = 160 and at y = 26 - PanelSlidePhase * 250 / ONE (a slide-in scroll). */
void DrawSlidingTitle(const void *str)
{
    Rect r;

    MeasureText(0xFF, str, &r);
    DrawText(0xFF, (s16)(0xA0 - r.w / 2), 0x1A - (PanelSlidePhase * 250) / ONE, str);
}

// 0x8009CDA0
/* Slide-in of the HUD frames: three frames in a column (x = 36 + 62 * i, y = 59 + 16 * i - slide) and two more, all
 * moved by the scroll phase PanelSlidePhase * 250 / ONE through DrawModelAsPicture. */
void DrawHudFrameSlideIn(void)
{
    int x = 0x24;
    int y = (PanelSlidePhase * 250) / ONE + 0x3B;
    int i;

    for (i = 0; i < 3; i++) {
        DrawModelAsPicture(0x9B, (s16)x, (s16)y, 5);
        x += 0x3E;
        y += 0x10;
    }
    DrawModelAsPicture(0x9C, (PanelSlidePhase * 250) / ONE + 0x1C, 0x2E, 5);
    DrawModelAsPicture(0x76, 0x64, (PanelSlidePhase * 250) / ONE + 0x16, 5);
}

// 0x8009CEC0
/* Draws the five HUD counters (items of the level state block) below each other: an icon from the picture block
 * and the value printed with "%d"; the whole column slides in with the scroll phase PanelSlidePhase. */
void DrawHudCounters(TexRect *pics)
{
    int slide;
    int i;
    int v = PanelSlidePhase * 250;

    slide = (u32)(v < 0 ? v + 0xFFF : v) >> 13;
    for (i = 0; i < 5; i++) {
        const u8 *rgb = WhiteRgb;
        int base = 0;
        int val;
        int pic;
        char buf[16];
        void *out[2];
        int y;

        switch ((s16)i) {
        default:
        case 0:
            val = FiredEventCount;
            pic = 0x58;
            base = 5;
            break;
        case 1:
            val = GlobalByteTable[0x79];
            pic = 0x56;
            base = 6;
            break;
        case 2:
            val = GlobalByteTable[0x7A];
            pic = 0x55;
            base = 0;
            break;
        case 3:
            if (AreaVariant[0] == 1) {
                val = AreaVariant[0x54];
                pic = 0x5D;
                rgb = HudRgbA;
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
                rgb = HudRgbB;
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
        QueueSpriteQuad(out, (s16)(slide + base + 0xFA), y, &pics[pic], rgb);
        sprintf(buf, IntFormat, val);
        DrawText(1, (s16)(slide + 0x118), y, buf);
    }
}

// 0x8009D0E8
/* Draws a vertical gauge of ten cells at x, growing upwards from y + 90 (9 pixels per cell): first the empty cell
 * row, then v1 as v1 / 15 full cells plus one part cell (v1 % 15) / 3 in the colour `rgb`, then the same for v2
 * on top of it. */
void DrawHudGauge(TexRect *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y)
{
    TexRect *tex;
    u16 i;
    u16 whole;
    u16 part;
    int idx = EffectModeBits[0] & 3;
    int pass;
    void *out0[2];
    void *out1[2];

    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    tex = pics + HudGadgetPictureTable[idx];
    for (i = 0; i < 10; i++) {
        QueueTexturedQuadAt(out0, (s16)x, (s16)(y - (i * 9 - 0x5A)), tex, HudGadgetColour, 0x800);
    }
    for (pass = 0; pass < 2; pass++) {
        u16 v = pass == 0 ? v1 : v2;

        whole = v / 15;
        part = (v % 15) / 3;
        i = 0;
        if (whole != 0) {
            for (i = 0; i < whole; i++) {
                QueueTexturedQuadAt(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), tex + 1, rgb, 0x800);
            }
        }
        if (part != 0) {
            QueueTexturedQuadAt(out1, (s16)x, (s16)(y - (i * 9 - 0x5A)), tex + (6 - part), rgb, 0x800);
        }
    }
}

// 0x8009D3FC
/* Selects the HUD message colour set 1..4 (pointer HudMessageColours -> HudMessageColoursSet1 / 08 / 0C / 10), stores the id in
 * HudMessageId and the value 0x50 in HudMessageTimer. */
void SelectHudMessageColours(u16 id)
{
    HudMessageId = id;
    HudMessageTimer = 0x50;
    switch (id) {
    case 1: P32_SET(HudMessageColours, HudMessageColoursSet1); break;
    case 2: P32_SET(HudMessageColours, HudMessageColoursSet2); break;
    case 3: P32_SET(HudMessageColours, HudDefaultColours); break;
    case 4: P32_SET(HudMessageColours, HudMessageColoursSet4); break;
    }
}

// 0x8009D494
/* Updates and draws the player's HUD gauge: selects the colour set (1..4 by the actor's state) and restarts the display
 * timer HudMessageTimer (80 frames) when a state is active; while the timer runs the shown value HudGaugeValue follows the
 * target byte of the actor definition in steps of 2 (from the starting byte) and the gauge is drawn at (16, 60). */
void UpdatePlayerHudGauge(TexRect *pics, Actor *a)
{
    int set = 0;

    if (a->stateFlags & 0x10) {
        P32_SET(HudMessageColours, HudMessageColoursSet4);
        set = 4;
    } else if (a->b5C) {
        P32_SET(HudMessageColours, HudMessageColoursSet1);
        set = 1;
    } else if (a->b5D) {
        P32_SET(HudMessageColours, HudMessageColoursSet2);
        set = 2;
    } else if (a->b5E) {
        P32_SET(HudMessageColours, HudDefaultColours);
        set = 3;
    }
    if (set != 0) {
        HudMessageId = set;
        HudMessageTimer = 0x50;
    }
    if (HudMessageTimer != 0) {
        ActorDef *def = P32_GET(a->def);
        int cur = 0;

#define GAUGE_STEP(curf, tgtf)                     cur = def->curf;                     if ((int)HudGaugeValue < cur) {                         HudGaugeValue = cur;                     }                     if (def->tgtf < HudGaugeValue) {                         HudGaugeValue -= 2;                     }                     if (HudGaugeValue < def->tgtf) {                         HudGaugeValue += 2;                     }
        switch (HudMessageId) {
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
        DrawHudGauge(pics, P32_GET(HudMessageColours), cur, HudGaugeValue, 0x10, 0x3C);
        HudMessageTimer--;
    } else {
        HudGaugeValue = 0;
    }
}

// 0x8009D6F8
/* Draws the four frame pieces of the HUD boxes listed in HudBoxIds (the entry 4 only while SharedBossHitPoints > 0): one black
 * textured quad per box, sized by the picture record of the box and placed at the box position; stops when the
 * primitive buffer is full. */
void DrawHudBoxFrames(void)
{
    TexRect *pics = (TexRect *)GetTextureOffset(5);
    TexRect *icon = (TexRect *)GetTextureOffset(6) + 0x17;
    int wd = icon->u1 - icon->u0;
    int ht = icon->v2 - icon->v0;
    int i;

    for (i = 0; i < 4; i++) {
        u16 id = HudBoxIds[i];
        FlashRec *box;
        PolyFT4 *prim;
        const TexRect *rec;
        s16 *sel;
        int idx;
        int rw;
        int rh;
        int dy;

        if (id == 4 && SharedBossHitPoints <= 0) {
            continue;
        }
        box = &FlashRecords[id];
        if (!(PrimitiveBufferCursor + 0xA8 < PrimitiveBufferEnd)) {
            return;
        }
        PRIM_TAKE(prim, PolyFT4);
        idx = EffectModeBits[0] & 3;
        sel = HudBoxRows + HudBoxIds[i] * 6;
        if (AreaVariant[0] == 2) {
            idx += 3;
        }
        rec = pics + sel[idx];
        prim->clut = icon->clut;
        prim->tpage = icon->tpage;
        prim->u0 = icon->u0;
        prim->v0 = icon->v0;
        prim->u1 = icon->u0 + wd;
        prim->v1 = icon->v0;
        prim->u2 = icon->u0;
        prim->v2 = icon->v0 + ht;
        prim->u3 = icon->u0 + wd;
        prim->v3 = icon->v0 + ht;
        rw = rec->u1 - rec->u0;
        rh = rec->v2 - rec->v0;
        prim->x0 = box->x + 4;
        prim->y0 = box->y;
        prim->x1 = box->x + (rw - 5);
        prim->y1 = box->y;
        prim->x2 = box->x + 4;
        dy = (s16)box->y;
        if (i != 2) {
            dy -= 2;
        }
        prim->y2 = dy + (u16)rh;
        prim->x3 = box->x + (rw - 5);
        dy = (s16)box->y;
        if (i != 2) {
            dy -= 2;
        }
        prim->y3 = dy + (u16)rh;
        prim->len = 9;
        prim->r = 0;
        prim->g = 0;
        prim->b = 0;
        prim->code = 0x2C;
        PRIM_LINK(prim);
    }
}

// 0x8009D9CC
/* Draws a HUD picture of the block `pics` (picture chosen by the frame number via HudFramePictureTable) as a sprite at x, y whose
 * height is scaled by scale / ONE; with the effect state set the lit version (picture + 0x10) is drawn first. */
void DrawHudPictureScaled(TexRect *pics, int x, int y, u16 scale)
{
    Rect r;
    void *out0[2];
    void *out1[2];
    TexRect *tex;
    int idx = EffectModeBits[0] & 3;

    if (AreaVariant[0] == 2) {
        idx += 3;
    }
    tex = pics + HudFramePictureTable[idx];
    r.x = x;
    r.y = y;
    r.w = tex->u1 - tex->u0;
    r.h = ((tex->v2 - tex->v0) * (u16)scale) >> 12;
    if (MissionProgress != 0 && (ClockSeconds & 2)) {
        QueueTexturedQuad(out0, &r, tex + 1, WhiteRgb, 0x800);
        if (MissionProgress < 2) {
            PlaySoundFlat(0x16);
        }
    }
    QueueTexturedQuad(out1, &r, tex, WhiteRgb, 0);
}

// 0x8009DAFC
/* Draws the in game HUD of an actor (player 1 or 2 by flag bit 2 of the actor) when bit 4 of GameStateFlags is set: the five
 * flash / fade boxes (FlashRecords records, each drawn with the sprite of the row HudBoxRows selected by the player and the
 * round), the energy bar group (UpdatePlayerHudGauge, DrawHudPictureScaled), the health / damage bars with the blend values derived from
 * HudBlendValue and the actor values (DrawHudBoxFrame; this counter is moved towards the target by an eighth of the difference
 * per frame), the boss / target bars of NearClipDistance, the gauge DrawHudBar, the picture rows, the spinning model, the info
 * sprites of the levels 0, 0x10, 0x11 (frame of four sprites, DrawMinimapDisc) and the two status icons (blinking for 10
 * frames after a change) in the lower left corner. slot and c are passed on to DrawMinimapDisc. */
void DrawActorHud(Actor *a, FileSlot *slot, Actor *c)
{
    void *o[12];
    TexRect *tex6;
    TexRect *fp;
    TexRect *s4;
    ActorDef *s6;
    int i;
    int delta;
    int lv;
    int s0;
    s16 *row;
    int idx;
    u8 *col;

    if (!(GameStateFlags[0] & 4)) {
        return;
    }
    UpdateScreenFlash(0);
    UpdateScreenFlash(1);
    tex6 = (TexRect *)GetTextureOffset(6);
    fp = tex6 + 0x50;
    s4 = (TexRect *)GetTextureOffset(5);
    s6 = P32_GET(a->def);
    if (!(a->stateFlags & 4)) {
        DrawHudQuadRow(s6->b22, 0xDA);
    } else {
        DrawHudQuadRow(s6->b23, 0xDB);
    }
    for (i = 0; i < 4; i++) {
        FlashRec *rec = &FlashRecords[i];

        row = HudBoxRows + i * 6;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[0], (s16)rec->x, (s16)rec->y, s4 + row[idx], (const u8 *)rec, rec->flags);
    }
    if (SharedBossHitPoints > 0) {
        FlashRec *rec = &FlashRecords[4];

        row = HudBoxRows + i * 6;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[2], (s16)rec->x, (s16)rec->y, s4 + row[idx], (const u8 *)rec, rec->flags);
    }
    UpdatePlayerHudGauge(s4, a);
    DrawHudPictureScaled(s4, 0x84, 0x10, ONE);
    delta = 0;
    if (s6->b26 != 0xFE) {
        if (!(a->stateFlags & 4)) {
            u16 cur = HudBlendValue;

            if (cur >= 0x65) {
                int v = cur - 0x64;

                if (v >= 0x33) {
                    v = 0x32;
                }
                DrawHudBoxFrame(0, (s16)((v << 8) / 50), s4, HudBarSpecialColour, HudBarSpecialColour);
            }
            cur = HudBlendValue;
            DrawHudBoxFrame(0, (s16)(cur < 0x64 ? (cur << 8) / 100 : 0x100), s4, (a->stateFlags & 0x200000) ? HudBarFillColourAlt : HudBarFillColour,
                          (a->stateFlags & 0x200000) ? HudBarBackColourAlt : HudBarBackColour);
            delta = s6->b26 - HudBlendValue;
        } else if (a->attacker != 0) {
            int a0 = a->spareTimer;
            Vehicle *obj = (Vehicle *)P32_GET(((FileSlot *)(uptr)(u32)a->attacker)->obj);
            int a1;

            if (a0 > 0) {
                DrawHudBoxFrame(0, (s16)((a0 << 8) / 200), s4, HudBarSpecialColour, HudBarSpecialColour);
            }
            {
                u16 cur = HudBlendValue;

                a1 = cur < 0xFA ? (cur << 8) / 250 : 0x100;
            }
            delta = (u16)obj->hp - HudBlendValue;
            if (HudBlendValue >= 0x3D || (GlobalByteTable[VAR_FRAME_AND_3] & 2)) {
                DrawHudBoxFrame(0, (s16)a1, s4, HudBarFillColour, HudBarFlashColour);
            }
        }
    }
    if ((s16)delta > 0) {
        HudBlendValue += ((s16)delta >> 3) + 1;
    } else if ((s16)delta < 0) {
        u16 cur = HudBlendValue;

        if (cur != 0) {
            HudBlendValue = cur - (((-(s16)delta) >> 3) + 1);
        }
    }
    if (NearClipDistance != 0) {
        EnemyObj *obj = (EnemyObj *)P32_GET(((FileSlot *)(uptr)(u32)(u32)NearClipDistance)->obj);
        int a1;

        a1 = (P32_GET(obj->data)->hp << 8) / (s16)obj->maxHp;
        DrawHudBoxFrame(1, (s16)a1, s4, HudBarFillColour, HudBarFillColour);
        if (SharedBossHitPoints > 0) {
            a1 = (SharedBossHitPoints << 8) / (s16)obj->maxHp;
            DrawHudBoxFrame(4, (s16)a1, s4, HudDefaultColours, HudDefaultColours);
        }
    }
    if (a->energy > 0) {
        DrawHudBar(&HudBarFlashRec, a->energy, s4, 1);
    } else {
        DrawHudBar(&HudBarFlashRec, s6->boostTimer, s4, 0);
    }
    DrawHudClockAndBoxes(s4, 0xF9, SharedBossHitPoints > 0 ? 0x31 : 0x22);
    DrawHudBoxFrames();
    DrawSpinningModel();
    DrawHudPictures(s4);
    if ((a->stateFlags & 0x44) == 0x40) {
        QueueTexturedQuadAt(&o[2], 0x98, 0x70, fp, (u8 *)FlashRecords, 0x800);
    }
    lv = CurrentLevelNumber[0];
    if (lv == 0 || (u32)(lv - 0x10) < 2) {
        if (a->stateFlags & 4) {
            u16 s0x = HudTileX;
            u16 s7y = HudTileY;
            int x0;
            int y0;
            int x1;
            int y1;
            TexRect *tile;

            idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
            tile = s4 + HudTileOffsetTable[idx];
            x0 = (s16)s0x;
            y0 = (s16)s7y;
            QueueTexturedQuadAt(&o[2], x0, y0, tile, HudTileColour, 0x800);
            x1 = (s16)(s0x + 0x26);
            QueueTexturedQuadAt(&o[4], x1, y0, tile, HudTileColour, 0x4800);
            y1 = (s16)(s7y + 0x26);
            QueueTexturedQuadAt(&o[6], x1, y1, tile, HudTileColour, 0x6800);
            QueueTexturedQuadAt(&o[8], x0, y1, tile, HudTileColour, 0x2800);
        }
        DrawMinimapDisc(a, (int)(uptr)slot, c);
    }
    if (GameFlags & 1) {
        tex6 = (TexRect *)GetTextureOffset(6);
        QueueTexturedQuadAt(&o[2], 0x48, 0x29, tex6 + 0x39, WhiteRgb, 0x800);
    }
    s0 = 0xE;
    if (!(a->stateFlags & 4)) {
        u32 m = a->stateFlags & 0x8000400;

        s0 = 0xF;
        if (m == 0x400 || m == 0x8000000) {
            s0 = 0x10;
        }
        if (HudLastValueA != s0) {
            HudLastValueA = s0;
            HudBlinkTimerA = 0xA;
        }
        if (HudBlinkTimerA != 0) {
            HudBlinkTimerA--;
        }
        col = (HudBlinkTimerA & 1) ? HudBlinkColour : WhiteRgb;
        row = HudBoxRows + s0 * 6;
        idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
        QueueTexturedQuadAt(&o[2], 0x30, 0x2B, s4 + row[idx], col, 0);
        s0 = 0xD;
        if (!(a->stateFlags & 2)) {
            u32 m2 = a->stateFlags & 0x2020;

            s0 = 0xC;
            if (m2 == 0x20 || m2 == 0x2000) {
                s0 = 0xB;
            }
        }
    }
    if (HudLastValueB != s0) {
        HudLastValueB = s0;
        HudBlinkTimerB = 0xA;
    }
    if (HudBlinkTimerB != 0) {
        HudBlinkTimerB--;
    }
    col = (HudBlinkTimerB & 1) ? HudBlinkColour : WhiteRgb;
    row = HudBoxRows + s0 * 6;
    idx = AreaVariant[0] == 2 ? (EffectModeBits[0] & 3) + 3 : (EffectModeBits[0] & 3);
    QueueTexturedQuadAt(&o[2], 0x18, 0x27, s4 + row[idx], col, 0);
}
