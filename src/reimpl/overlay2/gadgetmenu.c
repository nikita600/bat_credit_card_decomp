/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x8009E4D8-0x800A0BE0: hypothetical source file overlay2/gadgetmenu.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/gadgetmenu.h"
#include "core/cdaudio.h"
#include "core/font.h"
#include "core/map.h"
#include "core/maths.h"
#include "core/models.h"
#include "core/music_sm.h"
#include "core/prims.h"
#include "core/psx.h"
#include "core/screenfx.h"
#include "core/textures.h"
#include "overlay2/hud.h"
#include "overlay2/mission.h"
#include "overlay2/player.h"
#include "overlay2/vehicle.h"

// 0x8009E4D8
/* Draws the gadget carousel of a HUD pane: first the large model of the selected item (matrix from the spinning angles
 * SpinAngle0, scaled by 0x5DC, drawn with DrawModelAtScreenPos at x = 160 sliding with the panel phase PanelSlidePhase), then every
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
    int s4;
    int s3;
    HudItem *s2;
    s16 fp;
    int v;

    SpinAngle1 = (SpinAngle1 + 0x14) & 0xFFF;
    SpinAngle0 = (SpinAngle0 + 0xA) & 0xFFF;
    SpinAngle2 = (SpinAngle2 + 3) & 0xFFF;
    if (pane->repeatDelay != 0) {
        step = 0x1000 / pane->repeatDelay;
    } else {
        step = 0x1000;
    }
    s4 = (((s16)step * (s16)pane->scrollPos) / 256) & 0xFFF;
    s3 = pane->selw >> 8;
    s2 = P32_GET(pane->items) + s3;
    BuildRotationMatrix(&SpinAngle0, &m);
    m.t[2] = 0x100;
    m.t[0] = 0;
    m.t[1] = 0;
    scale[0] = 0x5DC;
    scale[1] = 0x5DC;
    scale[2] = 0x5DC;
    ScaleMatrixL(&m, scale);
    DrawModelAtScreenPos(0xA0, (PanelSlidePhase * 250) / ONE + 0x5D, s2->f04, &m, colA, 0);
    if (pane->count == 0) {
        return;
    }
    fp = 0;
    s3 &= 0xFFFF;
    do {
        s2 = P32_GET(pane->items) + s3;
        if (s2->flags & 1) {
            int cosv = SineTable[(s4 + 0x400) & 0xFFF];
            int sinv = SineTable[s4];
            int s0 = ONE - (cosv + ONE) / 2;
            int x = (sinv * 120) / ONE;
            int y = (cosv * 50) / ONE;
            int s5;
            int s1;

            if (x != 0) {
                int t = (PanelSlidePhase * 100) / ONE;

                s5 = x > 0 ? x + t : x - t;
            } else {
                s5 = 0;
            }
            s1 = (s16)y;
            if (s1 != 0) {
                int t = (PanelSlidePhase * 100) / ONE;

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
                v = (int)(uptr)GetTextureOffset(6);
                DrawRotatedTexturedQuad(out, &SpinAngle0, colC, (const u8 *)((TexRect *)(uptr)(u32)v + s2->f04), ((int)(scale[0] << 18)) >> 16, (s16)m.t[2]);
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
/* Text line of a selected menu entry: counts the frame in the entry and prints "text, ValueLabelText, f16" with the format
 * MenuItemValueFormat, scrolling in with PanelSlidePhase at x = 96. */
void DrawSelectedEntryText(int a, int b, HudItem *it)
{
    char buf[64];

    if (it->flags & 4) {
        s16 v = it->value;

        it->frame++;
        sprintf(buf, MenuItemValueFormat, P32_GET(TextStrings[it->text]), ValueLabelText, v);
        DrawText(0xFF, 0x60, (PanelSlidePhase * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EAB4
/* Same for the variant with an optional value: prints the text and OptionalValueText (or an empty string without bit 1). */
void DrawSelectedEntryValueText(int a, int b, HudItem *it)
{
    char empty[1];
    char buf[64];
    u32 arg;

    empty[0] = 0;
    if (it->flags & 4) {
        it->frame++;
        if (it->flags & 2) {
            arg = OptionalValueText;
        } else {
            arg = (u32)(uptr)empty;
        }
        sprintf(buf, MenuItemTextFormat, P32_GET(TextStrings[it->text]), arg);
        DrawText(0xFF, 0x60, (PanelSlidePhase * 250) / ONE + 0x94, buf);
    }
}

// 0x8009EB78
/* Clears the field 0x16 of every entry of the menu and drops its two low flag bits. */
void ClearMenuEntryFields(HudMenu *m)
{
    HudItem *it = P32_GET(m->items);
    u16 i;

    for (i = 0; i < m->count; i++, it++) {
        it->value = 0;
        it->flags &= 0xFFFC;
    }
}

// 0x8009EBB8
/* Number of entries of the menu with bit 0 set. */
int CountVisibleMenuEntries(HudMenu *m)
{
    s16 n = 0;
    u16 i;
    HudItem *it = P32_GET(m->items);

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
    HudItem *it = P32_GET(m->items);
    u16 n = m->count;
    u16 i;

    if (n != 0) {
        for (i = 0; i < n; i++, it++) {
            if ((mask & it->flags) == mask && it->key == key) {
                return it;
            }
        }
    }
    return 0;
}

// 0x8009EC6C
/* Looks the entry up in menu FirstListMenu, then (when not found) in SecondListMenu. */
HudItem *FindHudItem(u16 mask, s16 key)
{
    HudItem *r = FindMenuEntry(&FirstListMenu, mask, key);

    if (r == 0) {
        r = FindMenuEntry(&SecondListMenu, mask, key);
    }
    return r;
}

// 0x8009ECCC
/* Sets the value of an entry from the byte table `tbl[key]` and marks it shown (bit 0) when bit `key` is set in a1 and
 * selected-with-value (bit 1) when it is set in a2. */
void SetHudItemValue(HudItem *it, u32 a1, u32 a2, const u8 *tbl)
{
    if (it != 0) {
        s16 k = it->key;
        u32 bit;

        it->value = tbl[k];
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
    ActorDef *p = P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->def);
    u16 i = 0;
    u32 sel = 1 << p->b27;

    do {
        SetHudItemValue(FindHudItem(0x4000, i), p->flagsA, sel, p->cnt38);
        i++;
    } while (i < 0x16);
    if (p->boostTimer == 0) {
        sel = p->storedMask;
    } else {
        sel = p->activeMask;
    }
    i = 0;
    do {
        SetHudItemValue(FindHudItem(0x2000, i), p->flagsB, sel, p->cnt4E);
        i++;
    } while (i < 0x10);
}

// 0x8009EE1C
/* Calls SelectFirstListEntry on the pane, clears PaneScrollStep and the halfword at +0x22 of the pane. */
void ResetPaneSelection(HudPane *a)
{
    SelectFirstListEntry(a);
    PaneScrollStep = 0;
    a->scrollPos = 0;
}

// 0x8009EE50
/* Draws the three description lines (texts PanelTextIndices[sel * 3 + 0..2] at x = 0x26 / 0x7D / 0xD4) with their sprites
 * on the sliding HUD panel (offset PanelSlidePhase * 250 / ONE) unless sel is -1, then the panel frame sprite. */
void DrawPanelDescription(int sel_)
{
    s16 sel = sel_;
    TexRect *tex = (TexRect *)GetTextureOffset(7);
    int ofs = (PanelSlidePhase * 250) / ONE;
    void *o[6];
    s16 *e;

    if (sel != -1) {
        e = PanelTextIndices + sel * 3;
        QueueTexturedQuadAt(&o[0], 0x16, ofs + 0xD8, &tex[0xD2], WhiteRgb, 0);
        DrawText(0xFF, 0x26, ofs + 0xD9, P32_GET(TextStrings[e[0]]));
        QueueTexturedQuadAt(&o[2], 0x6D, ofs + 0xD8, &tex[0xD4], WhiteRgb, 0);
        DrawText(0xFF, 0x7D, ofs + 0xD9, P32_GET(TextStrings[e[1]]));
        QueueTexturedQuadAt(&o[4], 0xC4, ofs + 0xD8, &tex[0xCE], WhiteRgb, 0);
        DrawText(0xFF, 0xD4, ofs + 0xD9, P32_GET(TextStrings[e[2]]));
    }
    PanelTitleRect.y = (PanelSlidePhase * 250) / ONE + 0xD6;
    QueueTexturedQuad(&o[2], &PanelTitleRect, (TexRect *)GetTextureOffset(6) + 0x17, PanelTitleColour, 0x800);
}

// 0x8009F03C
/* Draws the gadget selection screen: three columns of gauges (colours from GaugeColumnLines, values from the inventory block
 * bytes 0x1C..0x21) with their names and values, then the panel frame, the panel text and the right hand sprites;
 * everything slides with the panel phase PanelSlidePhase. */
void DrawGadgetSelectionScreen(void)
{
    ActorDef *inv = P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->def);
    int x = 0x28;
    int y = 0x36;
    u16 i = 0;
    u8 *pics;

    DrawSlidingTitle(P32_GET(PaneTitleTextA));
    DrawHudFrameSlideIn();
    pics = GetTextureOffset(5);
    do {
        u16 a;
        u16 b;
        HudLine *ln;
        s16 sx;

        if (i == 1) {
            b = inv->b21;
            a = inv->b1E;
        } else if (i == 2) {
            b = inv->b20;
            a = inv->b1D;
        } else {
            b = inv->b1F;
            a = inv->b1C;
        }
        sx = x;
        ln = &GaugeColumnLines[i];
        DrawHudGauge((TexRect *)pics, P32_GET(ln->rgb), a, b, sx, (s16)(y + (PanelSlidePhase * 250) / ONE));
        DrawHudGauge((TexRect *)pics, P32_GET(ln->rgb), a, b, sx, (s16)(y + (PanelSlidePhase * 250) / ONE));
        DrawText(0xFF, (s16)(x - ((PanelSlidePhase * 250) / ONE - 0x14)), (s16)(y + 0xD), P32_GET(TextStrings[ln->text]));
        DrawFormattedText(1, (s16)(x - (PanelSlidePhase * 250) / ONE), (s16)(y + 0x66), 0, IntFormat, b);
        x += 0x3E;
        i++;
        y += 0x10;
    } while (i < 3);
    DrawHudClockAndBoxes((TexRect *)pics, 0xF9, 0x16 - (PanelSlidePhase * 250) / ONE);
    DrawPanelDescription(2);
    DrawHudPictureScaled((TexRect *)pics, 0x12, 0x16 - (PanelSlidePhase * 250) / ONE, 0x999);
    DrawHudCounters((TexRect *)GetTextureOffset(6));
}

// 0x8009F348
/* Key repeat step of a pane: counts the delay in f20 down; at 0 the delay is reloaded with 15 and, unless bit 4 of
 * LevelState is set, AdvanceGameClock(0x3C) is called until ClockMinutes changes, then PlayEffectSound14. */
void StepPaneKeyRepeat(void *a0, HudPane *pane)
{
    if (pane->repeatDelay > 0) {
        pane->repeatDelay--;
    } else {
        u8 old;

        pane->repeatDelay = 0xF;
        old = ClockMinutes;
        if ((LevelState & 0x10) == 0) {
            do {
                AdvanceGameClock(0x3C);
            } while (old == ClockMinutes);
            PlayEffectSound14();
        }
    }
}

// 0x8009F3CC
/* Clears the repeat delay of the pane. */
void ClearPaneKeyRepeat(void *a0, HudPane *pane)
{
    pane->repeatDelay = 0;
}

// 0x8009F3D4
/* Per frame update of a pane: adds the scroll steps PaneScrollStepY / PaneScrollStep to the sums, moves the scroll position and, when it
 * leaves the +-0x100 range, passes the selection to the previous / next item (SelectNextListEntry / SelectPreviousListEntry) and clears the
 * step; then draws the panel (DrawModelAsPicture at the slid position) and the pane contents. */
void UpdatePane(HudPane *pane)
{
    GetTextureOffset(6);
    pane->scrollSumY += PaneScrollStepY;
    pane->scrollSumX += PaneScrollStep;
    if (PaneScrollStep != 0) {
        HudItem *it = P32_GET(pane->items) + (pane->selw >> 8);

        pane->scrollPos += PaneScrollStep;
        if ((u16)(pane->scrollPos + 0xFF) >= 0x1FF) {
            pane->scrollPos = 0;
            if (PaneScrollStep < 0) {
                SelectNextListEntry(it, pane);
            } else {
                SelectPreviousListEntry(it, pane);
            }
            PaneScrollStep = 0;
            P32_GET(pane->items)[pane->selw >> 8].frame = 0;
        }
    }
    CurrentOrderingTable += 0x28;
    DrawModelAsPicture(0x9E, 0x55, (PanelSlidePhase * 250) / ONE + 0x16, 0);
    CurrentOrderingTable -= 0x28;
    DrawGadgetCarousel(pane);
}

// 0x8009F548
/* Pane update (the original passes on its untouched argument, the menu), panel text 1, then the title string PaneTitleText1. */
void UpdatePaneWithText1(HudPane *pane)
{
    UpdatePane(pane);
    DrawPanelDescription(1);
    DrawSlidingTitle(P32_GET(PaneTitleText1));
}

// 0x8009F580
/* Pane update, panel text 0, then the title string PaneTitleText0. */
void UpdatePaneWithText0(HudPane *pane)
{
    UpdatePane(pane);
    DrawPanelDescription(0);
    DrawSlidingTitle(P32_GET(PaneTitleText0));
}

// 0x8009F5B8
/* Asks GetCursorStep for a scroll step towards the previous item from the pane's position and stores it in PaneScrollStep. */
void ScrollPanePrevious(void *a0, HudPane *pane)
{
    PaneScrollStep = GetCursorStep(-1, pane->scrollPos);
}

// 0x8009F5E4
/* Same towards the next item. */
void ScrollPaneNext(void *a0, HudPane *pane)
{
    PaneScrollStep = GetCursorStep(1, pane->scrollPos);
}

// 0x8009F610
/* Drops the "selected" bit (1) from every entry of kind 0x4000 in both lists, marks the given entry selected and stores its key in
 * byte 0x27 of the inventory block. */
void SelectGadgetItem(HudItem *it)
{
    ActorDef *inv = P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->def);
    HudMenu *m = &SecondListMenu;
    u16 k = 0;

    do {
        HudItem *e = P32_GET(m->items);
        u16 i;

        for (i = 0; i < m->count; i++, e++) {
            if (e->flags & 0x4000) {
                e->flags &= 0xFFFD;
            }
        }
        m = &FirstListMenu;
        k++;
    } while (k < 2);
    it->flags |= 2;
    inv->b27 = it->key;
}

// 0x8009F6A8
/* Toggles the bit `key` of the entry in the selection mask of the inventory block (+0x34, or +0x30 when halfword +0x24 is not 0). */
void ToggleGadgetSelection(HudItem *it)
{
    ActorDef *inv = P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->def);

    ToggleMenuFlag();
    if (inv->boostTimer == 0) {
        inv->storedMask ^= 1 << it->key;
    } else {
        inv->activeMask ^= 1 << it->key;
    }
}

// 0x8009F728
/* Leaves the gadget screen: closes the pane, restores the main loop state from GadgetSavedState and calls QueueOverlayCallbackSlot. */
void CloseGadgetScreen(void)
{
    DisableStickAsDpad();
    ClearMenuStack();
    GameState = GadgetSavedState;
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
/* Finish callback of the other panel: pops the menu, restores the state from PauseSavedState and, on the levels 0x1A, 0x1D, 0x1E,
 * calls PlaySoundFlat(0x64), otherwise DisableStickAsDpad. */
void OnOtherPanelClosed(void)
{
    u8 lvl;

    PopMenu(0, 0);
    GameState = PauseSavedState;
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
/* Calls SetCurrentMenu on the menu SecondListMenu. */
void ShowSecondListMenu(void)
{
    SetCurrentMenu(&SecondListMenu);
}

// 0x8009F884
/* Starts the panel slide with ShowSecondListMenu as the callback. */
void StartSecondListSlide(void)
{
    StartMinimapScroll(ShowSecondListMenu);
}

// 0x8009F8AC
/* Calls SetCurrentMenu on the menu FirstListMenu. */
void ShowFirstListMenu(void)
{
    SetCurrentMenu(&FirstListMenu);
}

// 0x8009F8D4
/* Starts the panel slide with ShowFirstListMenu as the callback. */
void StartFirstListSlide(void)
{
    StartMinimapScroll(ShowFirstListMenu);
}

// 0x8009F8FC
/* Calls SetCurrentMenu on the menu ThirdMenu. */
void ShowThirdMenu(void)
{
    SetCurrentMenu(&ThirdMenu);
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
    const TexRect *rec;
    int w;
    int h;
    int x;
    int y;

    CurrentOrderingTable = saved + 0x800;
    rec = (TexRect *)GetTextureOffset(2) + idx;
    w = rec->u1 - rec->u0;
    h = rec->v2 - rec->v0;
    x = 0;
    do {
        y = 0;
        do {
            if (PrimitiveBufferCursor + 0xB4 < PrimitiveBufferEnd) {
                PolyGT4 *p;
                int dx0 = cx - x;
                int dx1 = cx - (x + w);
                int dy0 = cy - y;
                int dy1 = cy - (y + h);
                int k;

                PRIM_TAKE(p, PolyGT4);
                for (k = 0; k < 4; k++) {
                    int dx = (k & 1) ? dx1 : dx0;
                    int dy = (k < 2) ? dy0 : dy1;
                    int v = 0x80 - SquareRoot0((s16)dx * (s16)dx + (s16)dy * (s16)dy);
                    GtVert *c = &p->v[k];

                    if (v < 0) {
                        v = 0;
                    }
                    v = ((v + 0x40) * scale) / ONE;
                    c->r = v;
                    c->g = v;
                    c->b = v;
                }
                p->v[0].u = rec->u0;
                p->v[0].v = rec->v0;
                p->v[1].u = rec->u0 + w;
                p->v[1].v = rec->v0;
                p->v[2].u = rec->u0;
                p->v[2].v = rec->v0 + h;
                p->v[3].u = rec->u0 + w;
                p->v[3].v = rec->v0 + h;
                p->v[0].x = x;
                p->v[0].y = y;
                p->v[1].x = x + w;
                p->v[1].y = y;
                p->v[2].x = x;
                p->v[2].y = y + h;
                p->v[3].x = x + w;
                p->v[3].y = y + h;
                p->v[0].extra = rec->clut;
                p->len = 0xC;
                p->v[0].pad = 0x3C;
                p->v[1].extra = rec->tpage;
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
 * BackdropLightPhases; position in BackdropLightX / BackdropLightY around the centre 160, 120) and draws the tiled backdrop there, fading
 * with the panel phase PanelSlidePhase. */
void MoveBackdropLight(void)
{
    int a;
    int b;

    BackdropLightPhases[0] += 0xA;
    BackdropLightPhases[1] += 0xC;
    a = BackdropLightPhases[0];
    b = (s16)BackdropLightPhases[1];
    BackdropLightX = ((SineTable[a & 0xFFF] * 106) >> 12) + 0xA0;
    BackdropLightY = ((SineTable[(b + 0x400) & 0xFFF] * 5) >> 8) + 0x78;
    DrawTiledBackdrop(BackdropLightX, BackdropLightY, (s16)(ONE - PanelSlidePhase), 0x90);
}

// 0x8009FD84
/* Sets up a frame of the gadget screen: EnableStickAsDpad, UpdateGameVariables(1), RunCurrentMenuInput, the backdrop, the menu cursor at (160, 120)
 * (DrawMenu), remembers the current menu in PreviousMenu and advances the panel animation. */
void BeginGadgetScreenFrame(void)
{
    EnableStickAsDpad();
    UpdateGameVariables(1);
    RunCurrentMenuInput();
    MoveBackdropLight();
    DrawMenu(0, 0xA0, 0x78);
    P32_SET(PreviousMenu, GetCurrentMenu());
    UpdateMinimapScroll();
}

// 0x8009FDE4
/* Opens the gadget screen: resets the lists, refreshes them from the inventory, counts the shown entries of both lists
 * (FirstListCount / SecondListCount), activates the current menu, switches the main loop to state 9 (remembering the old one in
 * GadgetSavedState) and starts the panel slide-in. */
void OpenGadgetScreen(void)
{
    s32 old;

    PlaySoundFlat(0x15);
    SetOnlyMenu(&FirstListMenu);
    if (P32_GET(PreviousMenu) == 0) {
        P32_SET(PreviousMenu, &FirstListMenu);
    }
    ClearMenuEntryFields(&FirstListMenu);
    ClearMenuEntryFields(&SecondListMenu);
    RefreshHudItemLists();
    /* the count lives in the pane field +0x20 of each list (the pane structs extend past HudMenu inside the data object) */
    ((HudPane *)&FirstListMenu)->repeatDelay = CountVisibleMenuEntries(&FirstListMenu);
    ((HudPane *)&SecondListMenu)->repeatDelay = CountVisibleMenuEntries(&SecondListMenu);
    SetCurrentMenu(P32_GET(PreviousMenu));
    old = GameState;
    GameState = 9;
    PanelSlidePhase = ONE;
    PanelSlideStep = -0x100;
    GadgetSavedState = old;
}

// 0x8009FEC8
/* Draws the info window of the selected gadget: the panel (DrawModelAsPicture), the description line, then a text built from the
 * item kind (bits 4..5 of its halfword 4: 0, 1 or 2 pick one of three formats over the HUD values) and a shaded 240 x 120
 * box at x = 40 under it; the whole window slides with the panel phase PanelSlidePhase. */
void DrawGadgetInfoWindow(HudPane *pane)
{
    char buf[0x40];
    u8 col[3];
    Rect rect;
    void *out[2];

    DrawModelAsPicture(0x76, 0x64, (PanelSlidePhase * 250) / ONE + 0x16, 5);
    DrawPanelDescription(-1);
    if ((pane->selw >> 8) == 1) {
        ResumeLevelAudio();
    } else {
        SuspendLevelAudio();
    }
    switch ((P32_GET(pane->items)[pane->selw >> 8].f04 >> 4) & 3) {
    case 1:
        sprintf(buf, HintUpDownLeftRightFormat, HintUpText, HintDownText, HintLeftRightText);
        break;
    case 0:
        sprintf(buf, HintUpDownCrossFormat, HintUpText, HintDownText, HintCrossText);
        break;
    case 2:
        sprintf(buf, HintLeftRightCrossTriangleFormat, HintLeftRightTextA, HintLeftRightTextB, HintCrossText, HintTriangleText);
        break;
    }
    DrawCentredText((PanelSlidePhase * 250) / ONE + 0xD8, buf);
    DrawSlidingTitle(P32_GET(FooterTitleText));
    col[0] = 0x28;
    col[1] = 0x28;
    col[2] = 0x3C;
    rect.x = 0x28;
    rect.y = (PanelSlidePhase * 250) / ONE + 0x3C;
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
/* Opens the pause menu from the game: pushes the current menu, activates MainPauseMenu, switches the main loop to state 10
 * (remembering the old state in PauseSavedState), sets or clears bit 0 of GadgetMenuFlags depending on the level (CurrentLevelNumber) and the
 * value of GetMissionTableByte, resets the panel phase and starts the level specific menu command. */
void OpenPauseMenu(void)
{
    u16 lv;
    s32 old;
    int lvl;

    ClearOrderingTables();
    lv = GetMissionTableByte();
    PushMenu(0, (u32)(uptr)GetCurrentMenu());
    SetCurrentMenu(MainPauseMenu);
    EnableStickAsDpad();
    old = GameState;
    GameState = 10;
    PauseSavedState = old;
    lvl = CurrentLevelNumber[0];
    if ((u16)HasZeroKindLimit((FileSlot *)P32_GET(CurrentScene[0])) != 0 || lvl == 2 || lvl == 9 || lvl == 0x1A || (u32)(CurrentLevelNumber[0] - 0x1D) < 2 ||
        (lvl == 8 && lv == 7) || (lvl == 1 && lv == 0) || lvl == 0x12 || lvl == 0x20 || lvl == 4) {
        GadgetMenuFlags &= 0xFFFE;
    } else {
        GadgetMenuFlags |= 1;
    }
    PanelSlideRange = 0x500;
    PanelSlidePhase = ONE;
    PanelSlideStep = -0x100;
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
/* Forgets the current menu PreviousMenu when it is the cursor menu CursorMenu. */
void ForgetCursorMenu(void)
{
    if ((void *)P32_GET(PreviousMenu) == (void *)&CursorMenu) {
        P32_SET(PreviousMenu, NULL);
    }
}

// 0x800A033C
/* Draws the spinning model (id SpinningModelId) at (32, 192) while its timer SpinningModelTimer runs: advances the three rotation angles
 * (+0x64, +0x32, +5, 12 bit), scales the matrix by SpinningModelScale with its translation (0, 0, 0x100) and draws it. The
 * timer counts down; at 0 the model id is cleared. */
void DrawSpinningModel(void)
{
    Matrix m;

    if (SpinningModelId != 0) {
        SpinAngle1 = (SpinAngle1 + 0x32) & 0xFFF;
        SpinAngle0 = (SpinAngle0 + 0x64) & 0xFFF;
        SpinAngle2 = (SpinAngle2 + 5) & 0xFFF;
        BuildRotationMatrix(&SpinAngle0, &m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = 0x100;
        ScaleMatrixL(&m, SpinningModelScale);
        DrawModelAtScreenPos(0x20, 0xC0, SpinningModelId, &m, WhiteRgb, 0);
        if (SpinningModelTimer < 2) {
            SpinningModelTimer = 0;
        } else {
            SpinningModelTimer = SpinningModelTimer - 1;
        }
        if (SpinningModelTimer <= 0) {
            SpinningModelId = 0;
        }
    }
}

// 0x800A0450
/* Starts the spinning model display: model id v for 60 frames. */
void StartSpinningModel(int v)
{
    SpinningModelId = v;
    SpinningModelTimer = 0x3C;
}

// 0x800A046C
/* Draws the name of a HUD item at (*x, *y) with a shadow: the text TextStrings[item text] in yellow (flag bit 2 = selected) or
 * grey, then advances *y by the text height + 8. The x position slides with the panel phase PanelSlidePhase. */
void DrawHudItemName(u16 *x, u16 *y, HudItem *it)
{
    const char *s = P32_GET(TextStrings[it->text]);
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
    DrawText(0xFF, (s16)(*x + (PanelSlidePhase * 250) / ONE + 4), (s16)(*y + 4), s);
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
    void *o1[2];
    void *o2[2];

    DrawHudItemName(x, y, it);
    if ((it->f04 & 0xF) == 1) {
        vol = GetMusicVolume();
    } else {
        vol = GetMasterVolumeSetting();
    }
    pct = ((vol & 0xFFFF) * 100) / ONE;
    DrawFormattedText(1, (s16)(*x + (PanelSlidePhase * 250) / ONE + 0x9C), (s16)ty, 0, PercentFormat, pct);
    col[0] = 0x5A;
    col[1] = 0x1E;
    col[2] = 0;
    r.x = *x - ((PanelSlidePhase * 250) / ONE - 0x72);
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
    r.x = *x - ((PanelSlidePhase * 250) / ONE - 0x70);
    QueueFlatQuad(o2, &r, col, 0);
}

// 0x800A07AC
/* Activates the menu MainPauseMenu. */
void ActivateMainPauseMenu(void)
{
    SetCurrentMenu(MainPauseMenu);
}

// 0x800A07D4
/* Prepares the sub menu SoundSubMenu: cursor SoundMenuCursor = 0, the mode SoundMenuMode is the mode of the HUD item (low nibble of
 * halfword 4), then activates it. */
void ActivateSoundSubMenu(HudItem *it)
{
    SoundMenuCursor = 0;
    SoundMenuMode = it->f04 & 0xF;
    SetCurrentMenu(SoundSubMenu);
}

// 0x800A0814
/* Draws the help texts of the sound options: with the pane repeat delay 0 three lines (y = 0x5A, 0x78, 0x82), otherwise
 * one; then the common line at y = 0x98 and the item text 8 or 9 (the item key f14 decides) at y = 0xA2. */
void DrawSoundOptionHelp(void *a0, void *a1, HudItem *it, HudPane *pane)
{
    if (pane->repeatDelay == 0) {
        DrawCentredText(0x5A, P32_GET(GadgetMsgA));
        DrawCentredText(0x78, P32_GET(GadgetMsgLine1));
        DrawCentredText(0x82, P32_GET(GadgetMsgLine2));
    } else {
        DrawCentredText(0x5A, P32_GET(GadgetMsgB));
    }
    DrawCentredText(0x98, P32_GET(GadgetMsgFooter));
    DrawCentredText(0xA2, P32_GET(TextStrings[it->key == 0 ? 9 : 8]));
}

// 0x800A08CC
/* Action of an entry of the pause menu (item it, pane pane): item key 0 shows the main menu MainPauseMenu. Otherwise pane
 * delay 1 closes the menus and draws the pause text PauseText twice; any other non-zero delay leaves with
 * ChangeSpawnKindWithFade(0x1A). With delay 0 (restart) it clears the pause flags of GameFlags, resets the player's state block,
 * clears the start position, reloads the level (ChangeSpawnKindWithFade(2)) and, unless GetScreenFxState reports 2, waits five
 * changes of ClockMinutes (AdvanceGameClock(0x3C)). Sets the main loop state to 10 on the last two paths. */
void PauseMenuAction(HudItem *it, HudPane *pane)
{
    FileSlot *scene = (FileSlot *)P32_GET(CurrentScene[0]);
    Actor *obj = (Actor *)(uptr)(u32)((MainScene *)scene)->field38;
    u16 flag = 0;
    int i;
    int c;

    if (it->key == 0) {
        SetCurrentMenu(MainPauseMenu);
        return;
    }
    if (pane->repeatDelay == 1) {
        PopMenu(0, 0);
        SetCurrentMenu(0);
        GameStateFlags[0] |= 2;
        ClearOrderingTables();
        for (i = 0; i < 2;) {
            DrawText(0xFF, 0x80, 0x64, P32_GET(PauseText));
            i++;
            EndFrame();
        }
        return;
    }
    GameState = 10;
    if (pane->repeatDelay != 0) {
        ChangeSpawnKindWithFade(0x1A);
        return;
    }
    GameFlags &= ~0xA70;
    if (obj->stateFlags & 4) {
        FileSlot *p = (FileSlot *)(uptr)(u32)obj->attacker;
        Vehicle *q = (Vehicle *)P32_GET(p->obj);

        q->speed = 0;
        q->pushX = 0;
        q->pushY = 0;
        q->pushZ = 0;
        TestDropCarriedObject(obj, obj, scene);
    }
    GameStateFlags[0] |= 0x1000;
    ClearPlayerStartPoint();
    ClearSavedStartPosition();
    ClearMenuStack();
    if ((u16)GetScreenFxState() == 2) {
        flag = 1;
    }
    ChangeSpawnKindWithFade(2);
    if (flag == 0) {
        for (i = 0; i < 5; i++) {
            c = ClockMinutes;
            do {
                AdvanceGameClock(0x3C);
            } while (c == ClockMinutes);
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
