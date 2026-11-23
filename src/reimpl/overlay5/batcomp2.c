/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* OVL5 0x80010214-0x8001544C: hypothetical source file overlay5/batcomp2.c (likely; extent and name are ours) - name is a guess */

#include "ovl5.h"
#include "overlay5/batcomp2.h"
#include "core/asset.h"
#include "core/font.h"
#include "core/ifffile.h"
#include "core/maths.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/menus.h"
#include "core/models.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/strings.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "core/vram.h"
#include "core/debug.h"

#define BC (P32_GET(BatCompStateBlock))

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

// 0x80010214
/* Sets the word at 0x08 of all 200 entries to `v` and resets the three cursor halfwords. */
void ResetEntryList(u32 v)
{
    BatCompEntry *e = P32_GET(BatcompEntries);
    s16 i;

    for (i = 0; i < 200; i++) {
        e->w08 = v;
        e++;
    }
    SpinAngle0 = 0x800;
    SpinAngle1 = 0x800;
    SpinAngle2 = 0;
}

// 0x80010264
/* Sets the pad button codes of button table entry `which` (only entries 2 and 3 are used): entry 3 asks the two
 * pad functions, entry 2 only the second; the codes are 0x45 / 0x42 when the button is mapped, else 0. */
void SetButtonCodes(int which, int btn)
{
    HintRecord *e;

    if ((u16)which == 3) {
        e = &HintRecords[(u16)which];
        e->lit[1] = CanStartEvent((u16)btn) ? 0x45 : 0;
        e->lit[2] = IsEventReadyToArm((u16)btn) ? 0x42 : 0;
    } else if ((u16)which == 2) {
        e = &HintRecords[(u16)which];
        e->lit[2] = IsEventReadyToArm((u16)btn) ? 0x42 : 0;
    }
}

// 0x80010348
/* Button table entries: sets / clears the two code halfwords at 0x48 / 0x47 (probably "cursor on" markers). */
void SetButtonMarkers(void)
{
    ButtonCodeLeftA = 0x48;
    ButtonCodeLeftB = 0x48;
}

// 0x80010364
void SetCursorMarkersOn(void)
{
    ButtonCodeCursorA = 0x47;
    ButtonCodeCursorB = 0x47;
}

// 0x80010380
void ClearLeftButtonCodes(void)
{
    ButtonCodeLeftA = 0;
    ButtonCodeLeftB = 0;
}

// 0x80010398
void ClearCursorMarkers(void)
{
    ButtonCodeCursorA = 0;
    ButtonCodeCursorB = 0;
}

// 0x800103B0
/* Draws the strip of five command icons with their names at x = 0xEC (the left one lit when the button table says so);
 * the ordering table pointer is moved 0x600 bytes ahead while the strip is drawn, so it goes in front, and restored
 * at the end. `sel` picks the entry of the button table. */
void DrawCommandIconStrip(int sel)
{
    void *out[6];
    TexRect *tex;
    HintRecord *pad;
    TexRect *s1;
    int s2;
    int i;
    int lit;

    if (SavedOrderingTable != 0) {
        CORE_FAIL(Batcomp2SourceName, 0x44A);
    }
    SavedOrderingTable = CurrentOrderingTable;
    tex = (TexRect *)GetTextureOffset(1);
    if (SavedOrderingTable == 0) {
        CORE_FAIL(Batcomp2SourceName, 0x44E);
    }
    i = 0;
    CurrentOrderingTable = SavedOrderingTable + 0x600;
    QueueSpriteWithPageChange(&out[0], 0xEC, 100, tex + 3, WhiteRgb);
    pad = &HintRecords[(u16)sel];
    s2 = 100 + (tex[3].v3 - tex[3].v0);
    do {
        lit = pad->lit[i] != 0;
        s1 = tex + (lit ? 4 : 5);
        QueueSpriteWithPageChange(&out[2], 0xEC, (s16)s2, (TexRect *)s1, WhiteRgb);
        if (lit) {
            if (SavedOrderingTable == 0) {
                CORE_FAIL(Batcomp2SourceName, 0x46B);
            }
            CurrentOrderingTable = SavedOrderingTable + 0x180;
            QueueSpriteWithPageChange(&out[4], 0xEC | 3, (s16)(s2 + 3), tex + pad->icon[i], WhiteRgb);
            SetFontWindowColour(1, 0, 0, 0);
            DrawText(1, 0xEC + 0x18, (s16)(s2 + 6), P32_GET(TextStrings[pad->lit[i]]));
            SetFontWindowColour(1, 0x80, 0x80, 0x80);
            if (SavedOrderingTable == 0) {
                CORE_FAIL(Batcomp2SourceName, 0x483);
            }
            CurrentOrderingTable = SavedOrderingTable + 0x600;
            i++;
        } else {
            i++;
        }
        s2 += s1->v3 - s1->v0;
    } while ((s16)i < 5);
    QueueSpriteWithPageChange(&out[2], 0xEC, (s16)s2, tex + 6, WhiteRgb);
    {
        u32 v = SavedOrderingTable;

        SavedOrderingTable = 0;
        CurrentOrderingTable = v;
    }
}

// 0x80010734
/* Resets the message state: the text counters and the scroll values. */
void ResetMessageState(void)
{
    MessageCopyMode = 0;
    MessageRecordCount = 0;
    MessageScanIndex = 0;
    BC->scroll = 0;
    BC->flags = 0;
    BC->drawFlags = 0;
}

// 0x8001076C
void ClearSelectedRecordsA(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        BC->slotsA[i] = 0xFF;
    }
}

// 0x800107A4
void ClearSelectedRecordsB(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        BC->slotsB[i] = 0xFF;
    }
    BC->groupText = 0;
}

// 0x800107E4
/* Scrolls the message text up (f18 is the offset, negative = scrolled) by the frame step, once the scroll is active. */
void ScrollMessageUp(void)
{
    int step;

    GetCharHeight(0xFF, 0x4D);
    step = GlobalByteTable[VAR_FRAME_DELTA];
    if (step <= 0) {
        step = 1;
    }
    if ((BC->flags & 8) == 0 && BC->scroll >= 0) {
        return;
    }
    if (BC->scroll < -0x63) {
        return;
    }
    BC->scroll = BC->scroll - step;
}

// 0x8001086C
/* Scrolls the message text back down towards 0 by the frame step. */
void ScrollMessageDown(void)
{
    int step;
    s16 v;

    GetCharHeight(0xFF, 0x4D);
    step = GlobalByteTable[VAR_FRAME_DELTA];
    if (step <= 0) {
        step = 1;
    }
    v = BC->scroll;
    if (v >= 0) {
        return;
    }
    BC->scroll = v + step;
    if (BC->scroll > 0) {
        BC->scroll = 0;
    }
}

// 0x800108DC
/* Writes a message into the message box queue: `src` is copied to the text buffer (the marker "$t" followed by an
 * optional "-N" is replaced by the time MM:SS of the screen counters, minus N seconds), then it is word wrapped into
 * the box `r` with font `font` and stored as record MessageRecordCount of MessageRecords (text, x, y, box, font). Messages are
 * only queued while the counter is below 6. Afterwards the box is cleared, and one queued record per call is drawn. */
void QueueMessage(u32 font, Rect *r, const char *src)
{
    char *t0;
    MessageRecord *rec;
    u16 i;

    if (src == NULL) {
        return;
    }
    if (MessageRecordCount >= 6) {
        return;
    }
    t0 = BC->text954;
    if (MessageCopyMode == 0) {
        while (*src != 0) {
            if (*src == '$' && src[1] == 't') {
                int t;
                int m;
                int sec;
                int n = 0;
                s16 mm;
                s16 ss;
                s16 d;

                src += 2;
                t = BC->timeMin * 60 + BC->timeSec + 0x474;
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
        WrapText((u16)font, r, BC->text954, MessageRecords[MessageRecordCount].text);
        r->h /= 4;
        i = MessageRecordCount;
        rec = &MessageRecords[i];
        rec->x = r->x;
        rec->y = r->y;
        (rec->font = font);
        CopyBytes((u8 *)&rec->box, (u8 *)r, 8);
        MessageRecordCount = i + 1;
    }
    SetTextArea(r->x, (s16)(r->y - 6), (u16)r->w, (u16)(r->h + 0xC));
    i = MessageScanIndex;
    if (i < 6) {
        rec = &MessageRecords[i];
        BC->drawFlags |= DrawText(rec->font, rec->box.x,
                             (s16)((u16)rec->box.y + BC->scroll), rec->text);
        MessageScanIndex++;
    }
    SetTextArea(0, 0, 0x140, 0xF0);
}

// 0x80010C5C
/* Draws the line `str` in a shaded box at (f0C, f0E): the text is drawn in black, the box (flag != 0) is a grey
 * flat quad drawn at once, otherwise the box is queued through QueueFlatQuad. */
void DrawShadedLine(char *str, u32 flag)
{
    Rect r;
    u8 col[4];
    PolyF4 p;
    void *out[2];
    s16 x;
    s16 y;
    s16 w;
    s16 h;

    SetFontWindowColour(0xFF, 0, 0, 0);
    col[0] = col[1] = col[2] = 0x80;
    MeasureText(0xFF, str, &r);
    r.x = BC->rectX;
    r.y = BC->rectY;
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
    DrawText(0xFF, (s16)(r.x + 2), (s16)(r.y + 2), str);
    if (!(u16)flag) {
        QueueFlatQuad(out, &r, col, 0);
    }
    SetFontWindowColour(0xFF, 0x80, 0x80, 0x80);
}

// 0x80010DB4
/* Handles the display time of the current line (f0A: -1 = until all four buttons are held, counts down otherwise,
 * 0 = none): ends the line, resets the box position and redraws the text. */
void UpdateLineDisplayTime(void)
{
    s16 t = BC->lineTime;

    if (t == 0) {
        return;
    }
    if (BC->text_D54[0] == 0) {
        return;
    }
    if (t == -1) {
        u16 pad = PadButtons[0];

        if (!(PadPorts[0].maskB[BTN_TRIANGLE] & pad) || !(PadPorts[0].maskB[BTN_CROSS] & pad) || !(PadPorts[0].maskB[BTN_UP] & pad) || !(PadPorts[0].maskB[BTN_DOWN] & pad)) {
            BC->rectX = 0x36;
            BC->lineTime = 0;
            BC->rectY = 0x12;
        }
    } else {
        BC->lineTime = t - 1;
    }
    if (BC->lineTime == 0) {
        BC->text_D54[0] = 0;
        BC->rectX = 0x36;
        BC->rectY = 0x12;
    }
    DrawShadedLine(BC->text_D54, 0);
}

// 0x80010EE0
/* Shows the line `s` (NULL clears it). With `flag` the line is drawn once into both frame buffers at once, otherwise it
 * is copied to the text buffer and displayed for 200 frames. */
void ShowLine(char *s, u32 flag)
{
    if (s == NULL) {
        BC->lineTime = 0;
        BC->text_D54[0] = 0;
        return;
    }
    if ((u16)flag) {
        SetTextOption((u32)(uptr)DrawTexturedSpriteFlagged);
        P32_GET(DisplayedBuffer)->isbg = 0;
        P32_GET(DrawingBuffer)->isbg = 0;
        PutDrawEnv(&P32_GET(DisplayedBuffer)->clip);
        DrawShadedLine(s, 1);
        PutDrawEnv(&P32_GET(P32_GET(DisplayedBuffer)->next)->clip);
        P32_GET(DisplayedBuffer)->isbg = 1;
        P32_GET(DrawingBuffer)->isbg = 1;
        SetTextOption((u32)(uptr)DrawTexturedSpritePlain);
    } else {
        strcpy(BC->text_D54, s);
        BC->lineTime = 200;
    }
}

// 0x80010FE4
/* Builds the entry list from the data records 0..199 that have bit 12 set in their first halfword (see
 * GetEventRecord); `target` selects the entry whose list position goes into the high byte of EntryListPosition. */
void BuildEntryList(int target)
{
    int s3 = 0;
    int s5 = 0;
    int s4 = 0;
    int i = 0;
    BatCompEntry *e = P32_GET(BatcompEntries);
    s16 t = target;

    do {
        EventRecord *rec = GetEventRecord(i);

        if (rec != NULL && (rec->flags & 0x1000)) {
            if ((s16)i == t) {
                s5 = s3;
                s4 = 1;
            }
            e->id = 1;
            e->unused02 = 0;
            e->unused04 = 0;
            e->w0C = 0;
            P32_SET(e->fn, (int (*)(void))DrawListItem);
            e->index = i;
            e->unused16 = 0;
            e->unused18 = 0;
            e++;
            s3++;
        }
        i++;
    } while ((s16)i < 200);
    EntryListCount = s3;
    if ((u16)s4) {
        EntryListPosition = (u16)s5 << 8;
    }
}

// 0x80011100
/* Initialises the screen: allocates the 200 entry list, resets its cursors and builds it. */
void InitScreen(void)
{
    BatCompEntry *b = AllocMemory(0x15E0);
    u16 h1;
    u16 h2;

    if (b == NULL) {
        CORE_FAIL(Batcomp2SourceName, 0x680);
    }
    h1 = PanelOriginX;
    h2 = PanelOriginY;
    EntryListMenu = 0;
    P32_SET(BatcompEntries, b);
    EntryListCount = 0;
    EntryListPosition = 0;
    ListScrollX = 0;
    ListScrollY = 0;
    ListOriginX = h1 + 8;
    ListOriginY = h2 + 8;
    BuildEntryList(0);
    ResetEntryList((u32)(uptr)EntryListMain);
}

// 0x800111DC
/* Loads the sub file named by the 4 digit hex `id` into the screen's buffer (f20) and sets its IFF chunks up;
 * returns 0 (also when it is already loaded or too big for the current disc type). */
int LoadScreenSubFile(AssetEntry *entry, u32 id)
{
    char name[8];
    int r;

    if (BC->curId == (u16)id) {
        return 0;
    }
    ShowLine((char *)(uptr)(u32)SystemMessageStrings[0], 1);
    sprintf(name, HexIdFormat, (u16)id);
    if ((u32)GetSubFileSize((u32)(uptr)entry, (u8 *)name) >= MinimumSubFileSizes[AreaVariant[0]]) {
        BC->curId = -1;
        return 0;
    }
    r = LoadSubFile(entry, P32_GET(BC->buf20), (u8 *)name);
    if (r != 0) {
        CORE_FAIL(Batcomp2SourceName, 0x6C5);
    }
    ParseIffFile(P32_GET(BC->buf20), (const IffChunkDef *)BatcompIffHandlersB, 0);
    BC->viewX = 0xDC;
    BC->curId = id;
    BC->menuData = 0;
    BC->viewY = 0xBE;
    return r;
}

// 0x8001133C
void CloseMenuAndResetMessage(void)
{
    PopMenu();
    ResetMessageState();
}

// 0x80011364
void OpenMenu(u32 a, u32 b)
{
    PushMenu(a, b);
    SetCurrentMenu(&EntryListMenu);
    LeaveViewerPage((u32)a, (Menu *)&EntryListMenu);
    View3dSpinX = 0;
    View3dSpinY = 0;
    View3dSpinZ = 0;
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
    ResetMessageState();
    ClearLeftButtonCodes();
    ClearCursorMarkers();
}

// 0x80011410
/* Opens the data record behind menu item `a` (a->f14 = record index): record kind (bits 6..8 of its first halfword)
 * 6 loads its sub file; any non-zero kind pushes the menu `b` with the entry's menu. */
void OpenRecord(MenuItem *a, u32 b)
{
    AssetEntry *e = &AssetTable[BatcompFileIds[AreaVariant[0]]];
    EventRecord *rec = GetEventRecord((u16)a->arg);
    u32 kind = (rec->flags >> 6) & 7;

    if (kind != 0) {
        if (kind == 6) {
            LoadScreenSubFile(e, rec->b08);
        }
        LastSelectedItemId = (u16)a->arg;
        PushMenu((int)(uptr)a, b);
        ClearLeftButtonCodes();
        ClearCursorMarkers();
        SetCurrentMenu(BcMenuEntryList);
        PlaySoundFlat(0x69);
    }
    ResetMessageState();
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
}

// 0x8001152C
void SpinViewRightStep(void)
{
    View3dSpinY += 8;
    if ((s16)View3dSpinY > 0x3C) {
        View3dSpinY = 0x3C;
    }
}

// 0x80011568
void SpinViewLeftStep(void)
{
    View3dSpinY -= 8;
    if ((s16)View3dSpinY < -0x3C) {
        View3dSpinY = -0x3C;
    }
}

// 0x800115A4
void TiltViewUpStep(void)
{
    View3dSpinX += 8;
    if ((s16)View3dSpinX > 0x3C) {
        View3dSpinX = 0x3C;
    }
}

// 0x800115DC
void TiltViewDownStep(void)
{
    View3dSpinX -= 8;
    if ((s16)View3dSpinX < -0x3C) {
        View3dSpinX = -0x3C;
    }
}

// 0x80011614
/* Per-frame update of the strip screen (a->f14 low bits = frame phase): draws the strip, and every 8th frame polls the
 * two controller slots through the driver table ViewerDriverTable, switching the pad state flags (ViewerPadFlags); a new press
 * clears the message line. */
void UpdateStripScreen(Menu *a)
{
    DrawHintRecord(4);
    DrawCommandIconStrip(4);
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
    if ((u16)IsScreenFxActive() == 0 && ((u16)a->cursorPos & 7) == 0) {
        u16 old0 = PadSlot0State;
        u16 old1 = PadSlot1State;

        PadSlot0State = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(0);
        PadSlot1State = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(1);
        if (PadSlot0State != 0 || (u16)PadSlot1State != 0) {
            ViewerPadFlags = (ViewerPadFlags | 1) & 0xFFF7;
        } else {
            ViewerPadFlags = (ViewerPadFlags & 0xFFFE) | 8;
        }
        SelectFirstListEntry(BcMenuTop);
        if ((old0 == 0 && PadSlot0State != 0) || (old1 == 0 && PadSlot1State != 0)) {
            ShowLine(NULL, 0);
        }
    }
}

// 0x800117CC
/* Per-frame update of a page of the viewer (`o`: o->f20 = page mode 0..3, o->fA = scroll position of the text).
 * Updates the scroll arrow markers, scrolls the text by the kick value f54A, then by page mode:
 * 0 and 3 draw the text lines (mode 3: the four record buttons with their names, taken from f4E8 or from the fallback
 * list f4F0), 1 and 2 spin the 3D view by View3dSpinX / View3dSpinY with decay; page 0 also clips the screen with two
 * draw areas. Probably the main per-frame function of the record viewer. */
void UpdateViewerPage(Menu *o)
{
    int s4;
    int s2;
    int s6;
    int s7;
    int idx;
    u16 a1;
    HintRecord *e;
    Rect rect;
    Rect area;
    s16 *arr;

    if (((BC->flags & 8) || BC->scroll < 0) && BC->scroll >= -0x63) {
        SetButtonMarkers();
    } else {
        ClearLeftButtonCodes();
    }
    if (BC->scroll < 0) {
        SetCursorMarkersOn();
    } else {
        ClearCursorMarkers();
    }
    s6 = 1;
    if (o->pageMode == 3) {
        s6 = 5;
    }
    if (BC->cursorStep < 0 && o->cursor <= 0x10) {
        (o->cursor = 0);
        BC->cursorStep = 0;
    }
    if (BC->cursorStep > 0 && o->cursor > 0xFFF0) {
        (o->cursor = 0xFF00);
        BC->cursorStep = 0;
    }
    (o->cursor = o->cursor + BC->cursorStep);
    a1 = o->cursor & 0xFF;
    if (a1 == 0) {
        BC->cursorStep = 0;
    }
    switch (o->pageMode) {
    case 1:
        goto scroll1;
    case 2:
        goto scroll2;
    case 3:
        s4 = 0;
        for (s2 = 0; s2 < 4; s2++) {
            if ((s16)BC->slotsA[s2] == 0xFF) {
                s4++;
            }
        }
        if ((u32)(a1 - 0x21) < 0xBE) {
            ClearSelectedRecordsB();
            s4 = 0;
        }
        s7 = 0;
        arr = (s16 *)BC->slotsA;
        if ((s16)s4 == 4) {
            s7 = BC->groupText;
            arr = (s16 *)BC->slotsB;
        }
        e = &HintRecords[(u16)s6];
        rect.x = (u16)e->text.x;
        rect.y = (u16)e->text.y;
        rect.w = (u16)e->text.w;
        rect.h = (u16)e->text.h;
        for (s2 = 0; s2 < 4; s2++, arr++) {
            EventRecord *rec;

            if (*arr == 0xFF) {
                continue;
            }
            rec = GetEventRecord((u16)*arr);
            DrawRecordImage(RecordImageTable[s2], 0x77, rec, o);
            if ((s16)s4 != 4) {
                idx = ((rec->b0D << 8) & 0x300) | rec->b04;
                QueueMessage(0xFF, &rect, P32_GET(BC->texts[idx]));
                rect.y = rect.y + 8;
            }
        }
        if ((s16)s4 == 4) {
            QueueMessage(0xFF, &rect, (char *)(uptr)(u32)s7);
        }
        /* fall through */
    case 0: {
        u8 *prim;

        e = &HintRecords[(u16)s6];
        area.x = P32_GET(DisplayedBuffer)->clipX + (u16)e->area.x;
        area.y = P32_GET(DisplayedBuffer)->clipY + (u16)e->area.y;
        area.w = (u16)e->area.w;
        area.h = (u16)e->area.h;
        DrawHintRecord((u16)s6);
        DrawCommandIconStrip((u16)s6);
        prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
        PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
        PrimitiveCount++;
        SetDrawArea(prim, &area);
        AddPrim((u8 *)(uptr)(u32)CurrentOrderingTable + 0x900, prim);
        prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
        PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
        PrimitiveCount++;
        SetDrawArea(prim, &P32_GET(DisplayedBuffer)->clip);
        AddPrim((u8 *)(uptr)(u32)CurrentOrderingTable + 0x700, prim);
        break;
    }
    scroll1:
        SpinAngle1 = (SpinAngle1 + View3dSpinY) & 0xFFF;
        SpinAngle0 = (SpinAngle0 + View3dSpinX) & 0xFFF;
        SCROLL_DECAY(View3dSpinY);
        SCROLL_DECAY(View3dSpinX);
        DrawHintRecord(2);
        DrawCommandIconStrip(2);
        break;
    scroll2:
        SpinAngle1 = (SpinAngle1 + View3dSpinY) & 0xFFF;
        SpinAngle0 = (SpinAngle0 + View3dSpinX) & 0xFFF;
        SCROLL_DECAY(View3dSpinY);
        SCROLL_DECAY(View3dSpinX);
        DrawHintRecord(3);
        DrawCommandIconStrip(3);
        break;
    default:
        break;
    }
}

// 0x80011E14
/* Record button handler: after a record `a->f14` is activated, selects the entry list item the record points to
 * (record kind 3: byte 0xA of the record, kind 5: plays sound byte 0xA first) and resets the message state.
 * Only records with bit 13 set do anything. */
void RecordButtonHandler(MenuItem *a)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);
    u16 idx = (u16)a->arg;
    u16 v;
    u32 k;

    ArmEvent(idx);
    v = rec->flags;
    if (v & 0x2000) {
        k = (v >> 3) & 7;
        if (k == 3) {
            idx = rec->b0A;
        } else if (k == 5) {
            PlayXaChannel(rec->b0A);
        }
        BuildEntryList((s16)idx);
        ResetMessageState();
    }
}

// 0x80011EB8
/* Touch test of the record behind `a` (f14): when the pad function accepts it, kind-2 records always count, others
 * count when the cursor (f540 + 0x60, f542 + 0x30) is within 100 pixels of the record's position (GetEventMapPosition);
 * a hit sets bit 15 of the record (also when GameFlags has bit 2 set, or LookupLevelPair accepts it) and resets the
 * message state. */
void RecordTouchTest(MenuItem *a)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);
    s16 pt[4];
    int hit;
    int dx;
    int dy;
    int cx;
    int cy;

    if ((u16)CanStartEvent((u16)a->arg) == 0) {
        return;
    }
    if ((rec->flags & 7) == 2) {
        hit = 1;
    } else {
        cx = (s16)BC->viewX + 0x60;
        cy = (s16)BC->viewY + 0x30;
        GetEventMapPosition(rec->b0C, &pt[0], &pt[1]);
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
        if (GameFlags & 4) {
            rec->flags |= 0x8000;
        }
        if ((u16)LookupLevelPair(rec->b03, (u16 *)&pt[2], (u16 *)&pt[3])) {
            rec->flags |= 0x8000;
        }
        ResetMessageState();
    }
}

// 0x80011FFC
/* Takes the choice made in the strip (byte 0xA of `b` must be 0) and rebuilds the entry list for it. */
void ApplyStripChoice(u32 unused, Menu *b)
{
    u16 out[2];
    u16 r;

    if ((u8)b->cursor != 0) {
        return;
    }
    r = PickBestMatchingGroup(BC->slotsA, &out[0]);
    if (r != 0xFF) {
        BuildEntryList(-1);
        ClearSelectedRecordsA();
        if (out[0] != 0xFF) {
            BuildEntryList((s16)out[0]);
        }
    }
    ResetMessageState();
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
}

// 0x8001209C
/* Page down: when the page counter (fA >> 8) of `b` is below the page count (f8) - 1, starts the scroll kick. */
void PageDown(u32 unused, Menu *b)
{
    u16 pos = b->cursor;

    if ((int)(pos >> 8) < (int)b->count - 1) {
        BC->cursorStep = GetCursorStep(1, pos);
        ResetMessageState();
    }
}

// 0x800120E8
/* Page up: starts the scroll kick backwards when the page counter of `b` is not 0. */
void PageUp(u32 unused, Menu *b)
{
    u16 pos = b->cursor;

    if ((pos >> 8) != 0) {
        BC->cursorStep = GetCursorStep(-1, pos);
        ResetMessageState();
    }
}

// 0x8001212C
/* Leaves the viewer page: selects the list set (page 3 when the viewer flag f4DA was set, else page 0), resets the
 * scroll values and clears the viewer flag. `b->f20` is the page mode. */
void LeaveViewerPage(u32 unused, Menu *b)
{
    u32 list;

    if (BC->multiSelect != 0) {
        list = (u32)(uptr)EntryListAlt;
        b->pageMode = 3;
    } else {
        b->pageMode = 0;
        list = (u32)(uptr)EntryListMain;
    }
    ResetEntryList(list);
    StopXaStreamNow();
    ResetMessageState();
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
    BC->multiSelect = 0;
}

// 0x800121C4
/* Enters the viewer page: remembers whether the previous page was 3 (f4DA), sets page mode 1 with the viewer's list
 * and resets the 3D view state and scroll values. */
void EnterViewerPage(u32 unused, Menu *b)
{
    BC->multiSelect = (b->pageMode == 3);
    b->pageMode = 1;
    ResetEntryList((u32)(uptr)EntryListSub);
    BC->xaStarted = 0;
    Ovl5HookSlot2 = 0;
    Ovl5HookSlot3 = 0;
    Ovl5HookSlot4 = 0;
    PlaySoundFlat(0x69);
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
    ClearLeftButtonCodes();
    ClearCursorMarkers();
    ResetMessageState();
}

// 0x80012288
/* Sets page mode 3 (the strip page) with its list, clears both button lists and the scroll values. */
void EnterStripPage(u32 unused, Menu *b)
{
    b->pageMode = 3;
    ResetEntryList((u32)(uptr)EntryListAlt);
    ClearSelectedRecordsB();
    ClearSelectedRecordsA();
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    ListScrollPhase = 0;
    EntryListPosition &= 0xFF00;
    ResetMessageState();
}

// 0x80012300
/* Back button: depending on the kind (bits 6..8 of the first halfword) of the record behind `a`: kind 6 lowers the
 * cursor offset f540 by 0x20 (not below 0) and plays sound 0x68, kind 2 runs SpinViewRightStep. */
void BackButtonHandler(MenuItem *a, Menu *b)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);

    switch ((rec->flags >> 6) & 7) {
    case 6:
        BC->viewX -= 0x20;
        if ((s16)BC->viewX < 0) {
            BC->viewX = 0;
        }
        PlaySoundFlat(0x68);
        break;
    case 2:
        SpinViewRightStep();
        break;
    default:
        break;
    }
}

// 0x800123B4
/* Right button: kind 6 raises the cursor offset f540 by 0x20 (not above the limit f544) and plays sound 0x68,
 * kind 2 runs SpinViewLeftStep (view spin). */
void RightButtonHandler(MenuItem *a, Menu *b)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);

    switch ((rec->flags >> 6) & 7) {
    case 6:
        BC->viewX += 0x20;
        if (BC->viewMaxX < (s16)BC->viewX) {
            BC->viewX = BC->viewMaxX;
        }
        PlaySoundFlat(0x68);
        break;
    case 2:
        SpinViewLeftStep();
        break;
    default:
        break;
    }
}

// 0x80012474
/* Down button: kind 6 raises the cursor offset f542 by 0x20 (not above the limit f546) and plays sound 0x68,
 * kind 2 runs TiltViewUpStep. */
void DownButtonHandler(MenuItem *a, Menu *b)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);

    switch ((rec->flags >> 6) & 7) {
    case 6:
        BC->viewY += 0x20;
        if (BC->viewMaxY < (s16)BC->viewY) {
            BC->viewY = BC->viewMaxY;
        }
        PlaySoundFlat(0x68);
        break;
    case 2:
        TiltViewUpStep();
        break;
    default:
        break;
    }
}

// 0x80012534
/* Up button: kind 6 lowers the cursor offset f542 by 0x20 (not below 0) and plays sound 0x68, kind 2 runs
 * TiltViewDownStep. */
void UpButtonHandler(MenuItem *a, Menu *b)
{
    EventRecord *rec = GetEventRecord((u16)a->arg);

    switch ((rec->flags >> 6) & 7) {
    case 6:
        BC->viewY -= 0x20;
        if ((s16)BC->viewY < 0) {
            BC->viewY = 0;
        }
        PlaySoundFlat(0x68);
        break;
    case 2:
        TiltViewDownStep();
        break;
    default:
        break;
    }
}

// 0x800125E8
/* Draws a button with the caption `text` at (*x, *y): the button sprite 0x91 (0x92 when bit 2 of *state is set) is
 * drawn at once (flag == 0) or stretched to the text size plus 8 (flag != 0), the text is drawn on top with the
 * ordering table moved ahead; *y then advances by the button height. */
void DrawButton(u16 *x, u16 *y, u16 *state, u32 unused, const char *text, u32 flag)
{
    u8 col[4];
    Rect r;
    void *out[2];
    u8 *tex;
    int idx;

    col[0] = 0x80;
    col[1] = 0x80;
    col[2] = 0x80;
    tex = GetTextureOffset(1);
    idx = 0x91;
    if (*state & 4) {
        idx = 0x92;
    }
    if (SavedOrderingTable != 0) {
        CORE_FAIL(Batcomp2SourceName, 0xAF2);
    }
    SavedOrderingTable = CurrentOrderingTable;
    if (SavedOrderingTable == 0) {
        CORE_FAIL(Batcomp2SourceName, 0xAF4);
    }
    CurrentOrderingTable = SavedOrderingTable + 0x600;
    if ((u16)flag) {
        MeasureText(0xFF, text, &r);
        r.x = *x;
        r.y = *y;
        r.w += 8;
        r.h += 8;
        QueueTexturedQuad(out, &r, tex + (idx << 4), col, 0);
    } else {
        QueueSpriteWithPageChange(out, (s16)*x, (s16)*y, (TexRect *)(tex + (idx << 4)), col);
        r.h = 0x10;
    }
    if (SavedOrderingTable == 0) {
        CORE_FAIL(Batcomp2SourceName, 0xB08);
    }
    CurrentOrderingTable = SavedOrderingTable + 0x80;
    DrawText(0xFF, (s16)(*x + 4), (s16)(*y + 4), text);
    *y = *y + r.h;
    {
        u32 v = SavedOrderingTable;

        SavedOrderingTable = 0;
        CurrentOrderingTable = v;
    }
}

// 0x80012874
/* Draws the button of the record `c` (f4 = index into the command name table) at (*x, *y) with the plain button. */
void DrawCommandButton(u16 *x, u16 *y, MenuItem *c)
{
    DrawButton(x, y, &c->flags, 0, (const char *)P32_GET(TextStrings[c->text]), 0);
}

// 0x800128B0
/* Draws the button of the record `rec` with the caption that the driver table (ViewerDriverTable, slot 2) returns for the
 * record's index (`rec->f14`), plain (no stretching). */
void DrawCaptionButton(u16 *x, u16 *y, MenuItem *rec, u32 unused)
{
    const char *text = P32_GET(P32_GET(ViewerDriverTable)->fn08)((u16)rec->arg);

    DrawButton(x, y, &rec->flags, unused, text, 0);
}

// 0x8001292C
/* Draws the button of the record `rec` stretched, with the caption "<name>   <name>" built from the command names of
 * the record's two indices (f2, and 8 or 9 depending on f14). */
void DrawStretchedButton(u16 *x, u16 *y, MenuItem *rec, u32 unused)
{
    char buf[0x40];
    int v1 = 8;

    if (rec->arg == 0) {
        v1 = 9;
    }
    sprintf(buf, TwoStringsFormat, P32_GET(TextStrings[rec->text2]), P32_GET(TextStrings[v1]));
    DrawButton(x, y, &rec->flags, unused, buf, 1);
}

// 0x800129E0
/* Toggles the record `rec` in the list of four selected records (f4E8): removes it when it is in the list, otherwise
 * puts it into the first free (0xFF) slot; resets the message state. */
void ToggleSelectedRecord(MenuItem *rec)
{
    int i;
    u16 found = 0;

    for (i = 0; i < 4; i++) {
        if ((s16)BC->slotsA[i] == rec->arg) {
            BC->slotsA[i] = 0xFF;
            found = 1;
        }
    }
    if (!found) {
        i = 0;
        do {
            if ((s16)BC->slotsA[i] == 0xFF) {
                BC->slotsA[i] = (u16)rec->arg;
                break;
            }
            i++;
        } while (i < 4);
    }
    ResetMessageState();
}

// 0x80012A94
/* Stores the picture pointer `data` in the table of 300 picture slots at BC + 0x24, indexed by the number in `name`
 * (text); the index must be below 300. Returns 0. */
int StorePictureSlot(u32 data, const char *name)
{
    u16 n = ParseDecimal(name);
    int r = 0;

    if (n >= 0x12C) {
        CORE_FAIL(Batcomp2SourceName, 0xBAD);
    }
    P32_SET(BC->pics[n], (void *)(uptr)(u32)data);
    return r;
}

// 0x80012B28
/* Unpacks the 32x32 picture `src` (UnpackData) into the buffer at BC + 0xDD4, uploads it to the VRAM block f4F8 /
 * f4FA and draws it as a textured quad with its corner at (x, y). */
void DrawPackedPicture32(s16 x, s16 y, void *src)
{
    Rect rc;
    PolyFT4 p;
    u8 u;
    u8 v;

    UnpackData(src, BC->picBuf);
    BC->curSrc = 0;
    rc.x = BC->vramX;
    rc.y = BC->vramY;
    rc.w = 0x20;
    rc.h = 0x20;
    LoadImage(&rc, BC->picBuf);
    p.r = 0x80;
    p.g = 0x80;
    p.b = 0x80;
    u = (u8)BC->texU;
    v = (u8)BC->texV;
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
    p.tpage = BC->tpage;
    p.len = 9;
    p.code = 0x2C;
    DrawSync(0);
    DrawPrim(&p);
    DrawSync(0);
}

// 0x80012C80
/* Draws the picture grid: 6 x 3 tiles of 32 pixels starting at (x0, y0) from the picture table (BC + 0x24), the
 * visible part chosen by the scroll position `pos` (x, y in pixels, tile = pixel / 32; the map is 20 x 15 tiles).
 * Does nothing while f4D8 is -1 (no picture set loaded). */
void DrawPictureGrid(int x0, int y0, s16 *pos)
{
    int s2;
    int s0;
    int s1;
    int s3;
    int idx;
    u32 s4;
    u32 s7;
    int cx;
    int cy;

    if (BC->curId == -1) {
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
                DrawPackedPicture32((s16)(x0 + ((s16)s0 << 5)), (s16)(y0 + ((s16)s2 << 5)),
                              P32_GET(BC->pics[idx]));
            }
            s0 = s0 + 1;
        } while ((s16)s0 < 6);
        s2 = s2 + 1;
    } while ((s16)s2 < 3);
}

// 0x80012DE4
/* Draws the large picture number `which` (table at BC + 0x554, it is unpacked once per change) as an 80 x 60
 * texture quad of the given size (w x h in 1/4096 of 80 x 60) centred on (cx, cy). The clut row is uploaded too. */
void DrawLargePicture(int cx, int cy, int w, int h, u32 which)
{
    void *src = P32_GET(BC->subPics[(u16)which]);
    Rect rc;
    PolyFT4 p;
    u32 a2;
    u32 a1;
    s16 v;

    if (src == NULL) {
        return;
    }
    if (BC->curSrc != (u32)(uptr)src) {
        UnpackData(src, BC->picBuf);
        BC->curSrc = (u32)(uptr)src;
        BC->menuDataReady = 0;
    }
    rc.x = BC->vramX;
    rc.y = BC->vramY;
    rc.w = 0x28;
    rc.h = 0x3C;
    LoadImage(&rc, BC->picBuf + 0x204);
    rc.x = BC->vram2X;
    rc.y = BC->vram2Y;
    rc.w = 0x100;
    rc.h = 1;
    LoadImage(&rc, BC->picBuf + 4);
    p.r = 0x80;
    p.g = 0x80;
    p.b = 0x80;
    p.u0 = (u8)BC->texU;
    p.v0 = (u8)BC->texV;
    p.u1 = (u8)BC->texU + 0x50;
    p.v1 = (u8)BC->texV;
    p.u2 = (u8)BC->texU;
    p.v2 = (u8)BC->texV + 0x3C;
    p.u3 = (u8)BC->texU + 0x50;
    p.v3 = (u8)BC->texV + 0x3C;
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
    p.clut = BC->clut;
    p.tpage = GetTPage(1, 0, (s16)BC->vramX, (s16)BC->vramY);
    p.len = 9;
    p.code = 0x2C;
    DrawSync(0);
    DrawPrim(&p);
    DrawSync(0);
}

// 0x80013050
/* Draws the image of a record `rec` of kind (rec->f0 & 7): kinds 5..7 draw a sprite of the texture page 1 (index
 * 0x780 + (byte 0xB & 0x1F) * 16) at (x, y); kind 2 draws the model with id byte 6 + 0xE0 scaled by a fixed matrix
 * turned by SpinAngle0 (the spinning 3D view), at (x + 0x18, y + 0x18). */
void DrawRecordImage(int x, int y, EventRecord *rec, Menu *obj)
{
    TexRect *tex;
    void *out[2];
    Matrix m;
    Vec3 scale;

    GetTextureOffset(9);
    tex = (TexRect *)GetTextureOffset(1);
    switch (rec->flags & 7) {
    case 5:
    case 6:
    case 7:
        QueueSpriteWithPageChange(out, (s16)x, (s16)y, tex + (rec->b0B & 0x1F) + 0x78, WhiteRgb);
        break;
    case 2:
        BuildRotationMatrix(&SpinAngle0, &m);
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = ONE / 16;
        scale.x = ONE / 4;
        scale.y = ONE / 4;
        (scale.z = ONE / 4);
        ScaleMatrixL(&m, &scale);
        DrawModelAtScreenPos((s16)(x + 0x18), (s16)(y + 0x18), rec->b06 + 0xE0, &m, WhiteRgb, 0);
        break;
    default:
        break;
    }
}

// 0x80013180
/* Tells whether the record kind `id` is one with a picture (id must be known to MapEventIdToIndex and flagged in
 * GlobalByteTable, and be one of 1..5, 11, 12, 16, 23, 25). */
int RecordKindHasPicture(u32 id)
{
    u16 r;

    id = (u16)id;
    r = MapEventIdToIndex(id);
    if (r < 0x100 && GlobalByteTable[r] != 0 && id < 0x1A) {
        switch (id) {
        case 1: case 2: case 3: case 4: case 5: case 11: case 12: case 16: case 23: case 25:
            return 1;
        default:
            break;
        }
    }
    return 0;
}

// 0x80013200
/* Draws one line of the record list at the vertical position *yp (advanced by 0x40 at the end): the record's picture
 * (DrawRecordImage), the highlight frame (record flag bit 7), and when the item is selected (item->f0 bit 2) its
 * caption (name, plus the "(a b)" values for kind 6 records that have them) in the strip or the list font, plus the
 * strip's slot marker. Items outside the visible window are skipped. `item` is the list entry, `page` the page object
 * (page->f20 == 3 is the strip page, page->fA the scroll position). */
void DrawRecordListLine(u16 *yp, u32 unused, MenuItem *item, Menu *page)
{
    u16 fp = (page->pageMode == 3);
    u16 pidx = 1;
    u16 t0 = page->cursor;
    int a2;
    int a1;
    int s2;
    int s4;
    int s5;
    int s0;
    int vis = 1;
    HintRecord *e;
    TexRect *tex;
    EventRecord *rec;
    char buf[0x80];
    const char *s2str = NULL;
    void *out[2];
    Rect rc;
    u8 col[4];

    if (fp) {
        pidx = 5;
    }
    a2 = (0x100 - (t0 & 0xFF)) >> 2;
    e = &HintRecords[pidx];
    a1 = (u16)e->area.x + e->area.w / 2 - 0x40;
    s4 = (u16)e->area.y + e->area.h / 2;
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
        tex = (TexRect *)GetTextureOffset(1);
        rec = GetEventRecord((u16)item->arg);
        if (SavedOrderingTable != 0) {
            CORE_FAIL(Batcomp2SourceName, 0xDB4);
        }
        SavedOrderingTable = CurrentOrderingTable;
        CurrentOrderingTable = SavedOrderingTable + 0x800;
        DrawRecordImage((s16)s0, (s16)s5, rec, page);
        if (rec->b0B & 0x80) {
            rc.x = s2 - 0x35;
            rc.y = s4 - 0x1B;
            rc.w = 0x35;
            rc.h = 0x35;
            CurrentOrderingTable = SavedOrderingTable;
            SavedOrderingTable = SavedOrderingTable;
            CurrentOrderingTable = SavedOrderingTable + 0x880;
            QueueFlatQuad(out, &rc, FlatQuadColour, 0x800);
            CurrentOrderingTable = SavedOrderingTable;
            SavedOrderingTable = SavedOrderingTable;
            CurrentOrderingTable = SavedOrderingTable + 0x800;
        }
        CurrentOrderingTable = SavedOrderingTable;
        SavedOrderingTable = SavedOrderingTable;
        CurrentOrderingTable = SavedOrderingTable + 0x80;
        if ((item->flags & 4) && (u8)page->cursor == 0) {
            int idx = ((rec->b0D << 8) & 0x300) | rec->b04;

            s2str = P32_GET(BC->texts[idx]);
            if (((rec->flags >> 9) & 7) == 6) {
                u16 r0 = MapEventIdToIndex(rec->b02);

                if ((u16)RecordKindHasPicture(rec->b02)) {
                    sprintf(buf, ItemCountFormat, s2str, ValueLabelText, GlobalByteTable[r0]);
                } else {
                    sprintf(buf, StringFormat, s2str);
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
            SetButtonCodes(2, (u16)item->arg);
            SetButtonCodes(3, (u16)item->arg);
            if (fp) {
                LoadRecordGroup(rec);
                SetFontWindowColour(1, 0, 0, 0);
                DrawText(1, 0x54, 0x24, s2str);
                SetFontWindowColour(1, 0x80, 0x80, 0x80);
            } else {
                e = &HintRecords[pidx];
                DrawText(0xFF, e->text.x, e->text.y, s2str);
            }
            col[0] = (u16)page->cursorPos << 2;
            col[1] = col[0];
            col[2] = col[0];
            QueueSpriteWithPageChange(out, (s16)s0, (s16)s5, tex + 7, col);
        }
        {
            u32 v = SavedOrderingTable;

            SavedOrderingTable = 0;
            CurrentOrderingTable = v;
        }
    }
    *yp = *yp + 0x40;
}

// 0x8001372C
/* Loads the group of record `rec` (rec->f5 is the id of its group record, GetEventGroup): when the group has
 * bit 6 set in its flags, its four member bytes go into the fallback list f4F0, and a group of kind 1 (bits 13..15)
 * gives the description pointer for f4E4 (BC + 0x8DD4 table by the low 10 bits of its first halfword); else f4E4 = 0. */
void LoadRecordGroup(EventRecord *rec)
{
    u32 s0 = 0;
    EventGroup *g;

    ClearSelectedRecordsB();
    g = GetEventGroup(rec->group);
    if (g != NULL && (g->flags & 0x40)) {
        u16 i;
        u16 first;

        for (i = 0; i < 4; i++) {
            BC->slotsB[i] = (u8)g->ent[i];
        }
        first = g->first;
        if ((first >> 13) == 1) {
            s0 = (u32)(uptr)P32_GET(BC->texts[first & 0x3FF]);
        }
    }
    BC->groupText = s0;
}

// 0x800137FC
/* Draws the detail view of record `rec` on page `pidx` (the layout rectangle of the page is entry pidx of the button
 * table): by `mode` it plays a sound once (5, `arg` = sound), draws the picture grid (6), the large picture `arg` (7)
 * or the spinning 3D model `arg` + 0xE0 (2) between two clipping draw areas. Then the info line of the record
 * (flags bit 15: name of the group, bit 13: text of a kind 1 record) is formatted into BC + 0xB54 as "%s%s%s" with
 * `sel` selecting the title text, and drawn clipped to the page's text box with QueueMessage. */
void DrawRecordDetail(u32 pidx_, u32 unused1, u32 unused2, EventRecord *rec, u32 mode_, u32 arg_, u32 sel_, u32 extra)
{
    u16 arg = arg_;
    u16 pidx = pidx_;
    u16 mode = mode_;
    u16 sel = sel_;
    HintRecord *e = &HintRecords[pidx];
    char buf[16];
    const char *str1 = buf;
    const char *str2 = NULL;
    u32 s7 = 0;
    u32 kind = (rec->flags >> 3) & 7;
    u16 r2930;
    int cx;
    int cy;
    Rect area;
    u8 *prim;
    Matrix m;
    Vec3 scale;

    buf[0] = 0;
    cx = (u16)e->area.x + e->area.w / 2;
    cy = (u16)e->area.y + e->area.h / 2;
    if (sel != 0xFF) {
        str2 = P32_GET(BC->texts[sel]);
    }
    if (SavedOrderingTable != 0) {
        CORE_FAIL(Batcomp2SourceName, 0xEA7);
    }
    SavedOrderingTable = CurrentOrderingTable;
    CurrentOrderingTable = SavedOrderingTable + 0x800;
    r2930 = LookupLevelPair(rec->b03, &BC->timeMin, &BC->timeSec);
    switch (mode) {
    case 5:
        if (BC->xaStarted == 0) {
            PlayXaChannel(arg);
            BC->xaStarted = 1;
        }
        break;
    case 6:
        BC->viewMaxX = 0x1C0;
        BC->viewMaxY = 0x180;
        DrawPictureGrid(e->area.x, e->area.y, (s16 *)&BC->viewX);
        break;
    case 7:
        DrawLargePicture((s16)cx, (s16)cy, 0x1666, 0x1666, arg);
        break;
    case 2: {
        int sc;

        BuildRotationMatrix(&SpinAngle0, &m);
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
        (scale.z = sc);
        ScaleMatrixL(&m, &scale);
        area.x = P32_GET(DisplayedBuffer)->clipX + (u16)e->area.x;
        area.y = P32_GET(DisplayedBuffer)->clipY + (u16)e->area.y;
        area.w = e->area.w;
        area.h = e->area.h;
        prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
        PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
        PrimitiveCount++;
        SetDrawArea(prim, &P32_GET(DisplayedBuffer)->clip);
        PRIM_LINK_AT(prim, -0x80);
        DrawModelAtScreenPos((s16)cx, (s16)cy, (u16)(arg + 0xE0), &m, WhiteRgb, 0);
        prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
        PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
        PrimitiveCount++;
        SetDrawArea(prim, &area);
        PRIM_LINK_AT(prim, 0x80);
        break;
    }
    default:
        break;
    }
    {
        u32 v = SavedOrderingTable;

        SavedOrderingTable = 0;
        CurrentOrderingTable = v;
    }
    if (rec->flags & 0x2000) {
        if (kind == 1) {
            s7 = (u32)(uptr)P32_GET(BC->texts[rec->b0A | ((rec->b0D << 2) & 0x300)]);
        }
    }
    if (rec->flags & 0x8000) {
        if (r2930 != 0 || (GameFlags & 4)) {
            str1 = P32_GET(BC->texts[(u16)GetEventPositionHalfword(rec->b0C)]);
        }
    }
    if (SavedOrderingTable != 0) {
        CORE_FAIL(Batcomp2SourceName, 0xF2A);
    }
    SavedOrderingTable = CurrentOrderingTable;
    CurrentOrderingTable = SavedOrderingTable + 0x80;
    sprintf(BC->line, ThreeStringsFormat, str2, str1, s7);
    area.x = P32_GET(DisplayedBuffer)->clipX + (u16)e->text.x;
    area.y = P32_GET(DisplayedBuffer)->clipY + (u16)e->text.y;
    area.w = e->text.w;
    area.h = e->text.h;
    prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
    PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
    PrimitiveCount++;
    SetDrawArea(prim, &P32_GET(DisplayedBuffer)->clip);
    PRIM_LINK_AT(prim, 0);
    QueueMessage(1, &e->text, BC->line);
    prim = (u8 *)(uptr)(u32)PrimitiveBufferCursor;
    PrimitiveBufferCursor = (u32)(uptr)(prim + 0xC);
    PrimitiveCount++;
    SetDrawArea(prim, &area);
    PRIM_LINK_AT(prim, 0);
    {
        u32 v = SavedOrderingTable;

        SavedOrderingTable = 0;
        CurrentOrderingTable = v;
    }
}

// 0x80013F1C
/* Draws list item `item` (x = a0, y = a1 as passed through) of the page `page` by the page mode: modes 0 and 3 are the
 * plain list lines (DrawRecordListLine); mode 1 / 2 show the selected record's detail view (DrawRecordDetail) for the left /
 * right page, only when the item is selected (flags bit 2); mode 1 also drops the highlight bit 7 of the record. */
void DrawListItem(u32 a0, u32 a1, MenuItem *item, Menu *page)
{
    EventRecord *rec = GetEventRecord((u16)item->arg);

    switch (page->pageMode) {
    case 0:
    case 3:
        DrawRecordListLine((u16 *)(uptr)(u32)a0, a1, item, page);
        break;
    case 1:
        if (item->flags & 4) {
            SetButtonCodes(2, (u16)item->arg);
            SetButtonCodes(3, (u16)item->arg);
            DrawRecordDetail(2, a0, a1, rec, rec->flags & 7, rec->b06, rec->b07 | ((rec->b0D << 6) & 0x300), 0);
            rec->b0B &= 0x7F;
        }
        break;
    case 2:
        if (item->flags & 4) {
            SetButtonCodes(2, (u16)item->arg);
            SetButtonCodes(3, (u16)item->arg);
            DrawRecordDetail(3, a0, a1, rec, (rec->flags >> 6) & 7, rec->b08, rec->b09 | ((rec->b0D << 4) & 0x300), 1);
        }
        break;
    default:
        break;
    }
}

// 0x800140CC
/* Stores the data block `data` in the table of 256 sub picture slots at BC + 0x554, indexed by the number that follows
 * the first character of `name`. Returns 0. */
int StoreSubPictureSlot(u32 data, const char *name)
{
    u16 n = ParseDecimal(name + 1);

    P32_SET(BC->subPics[n], (void *)(uptr)(u32)data);
    return 0;
}

// 0x80014114
/* Entry point 0 of the overlay: allocates the screen state (0x9418 bytes), loads the data of the disc version
 * (AreaVariant) - the viewer overlay table, the picture tables (sub file "%d" of file 2), the models - and sets the
 * screen up: cursor limits, scroll values, texts, then draws the first state. `a0` is the id remembered in RememberedBatcompId
 * when none was set. */
void InitBatComputer(u32 a0)
{
    u32 s2;
    u32 s3;
    AssetEntry *s4;
    u32 size;
    u8 *buf;
    int r;
    int i;
    u32 tbl;

    P32_SET(BatCompStateBlock, AllocMemory(0x9418));
    if (P32_GET(BatCompStateBlock) == NULL) {
        CORE_FAIL(Batcomp2SourceName, 0xFD3);
    }
    BC->serialMsg = NextMessageSerial();
    BC->serialMem = NextMemorySerial();
    BC->modelGen = NextModelGeneration();
    s2 = AreaVariant[0];
    MarkVramRecord((Rect *)&BC->vramX);
    s4 = &AssetTable[2];
    if ((u16)AllocVramRegionMode2((Rect *)&BC->vramX, 0x40, 0x40) == 0) {
        CORE_FAIL(Batcomp2SourceName, 0xFE9);
    }
    MarkVramRecord((Rect *)&BC->vram2X);
    if ((u16)AllocVramSlot(&BC->vram2X) == 0) {
        CORE_FAIL(Batcomp2SourceName, 0xFF0);
    }
    tbl = LoadEntryToBuffer(&AssetTable[84], OVERLAY_AREA_6);
    P32_SET(ViewerDriverTable, (BatCompVtbl *)(uptr)(u32)tbl);
    P32_GET(P32_GET(ViewerDriverTable)->fn00)();
    BC->curSrc = 0;
    for (i = 0; (u16)i < 0x100; i++) {
        P32_SET(BC->subPics[(u16)i], 0);
    }
    if (LoadMessagesByIdKind((int)(u32)(uptr)s4, (s8)(s2 + 0x31), (u32)(uptr)BC->texts) != 0) {
        CORE_FAIL(Batcomp2SourceName, 0x1009);
    }
    s3 = (u16)s2;
    s2 = s3 + 0x31;
    sprintf(BC->text954, SmallModelNameFormat, s2);
    size = GetSubFileSize((u32)(uptr)s4, (u8 *)BC->text954);
    if (size == 0) {
        CORE_FAIL(Batcomp2SourceName, 0x1013);
    }
    buf = AllocMemory(size);
    if (buf == NULL) {
        CORE_FAIL(Batcomp2SourceName, 0x1016);
    }
    if (LoadSubFile(s4, buf, (u8 *)BC->text954) != 0) {
        CORE_FAIL(Batcomp2SourceName, 0x101B);
    }
    ParseIffFile(buf, (const IffChunkDef *)BatcompIffHandlersA, 0);
    sprintf(BC->text954, ModelNameFormat, s2);
    LoadModelsSubFile(2, (u8 *)BC->text954);
    if (!(GameFlags & 0x200)) {
        P32_SET(BC->buf20, AllocMemory(MinimumSubFileSizes[s3]));
        if (P32_GET(BC->buf20) == NULL) {
            CORE_FAIL(Batcomp2SourceName, 0x102F);
        }
        ViewerFlags &= 0xFFFE;
    } else {
        P32_SET(BC->buf20, NULL);
        ViewerBufferAddr = (u32)(uptr)ViewerDefaultBuffer;
        ViewerBufferMode = 2;
    }
    InitScreen();
    SetOnlyMenu((u32)(uptr)BcMenuTop);
    BC->viewMaxX = 0x140;
    BC->viewMaxY = 0xF0;
    BC->unused548 = 0;
    BC->cursorStep = 0;
    BC->unused54C = 0;
    BC->viewX = 0;
    BC->viewY = 0;
    BC->curId = -1;
    BC->text_D54[0] = 0;
    BC->rectX = 0x36;
    BC->rectY = 0x12;
    BC->lineTime = 0;
    BC->multiSelect = 0;
    BC->idleFrames = 0;
    BC->heldFrames = 0;
    BC->xaStarted = 0;
    BC->slotFlag = 0;
    BC->menuData = 0;
    BC->menuDataReady = 0;
    BC->lastPad = PadHeldState;
    ResetMessageState();
    if (RememberedBatcompId == 0xFF) {
        RememberedBatcompId = a0;
    }
    ClearSelectedRecordsB();
    ClearSelectedRecordsA();
    UnloadAsset(s4);
    PlaySoundFlat(0x64);
}

// 0x8001464C
/* Entry point 1 of the overlay (exit): releases everything that InitBatComputer set up (the picture / model entries,
 * the two VRAM blocks, the state memory) and restores the previous module state `gen`. */
void ExitBatComputer(void)
{
    u32 s2;

    ResetKind6Event1B();
    SetFontWindowColour(1, 0x80, 0x80, 0x80);
    s2 = BC->serialMem;
    FreeMessageSlotsFromGeneration2(BC->serialMsg);
    ReleaseModelsFromGeneration(BC->modelGen);
    P32_GET(P32_GET(ViewerDriverTable)->fn04)();
    (ViewerAssetEntries[0].buffer = 0);
    UnloadAsset(&ViewerAssetEntries[0]);
    (ViewerAssetEntries[1].buffer = 0);
    UnloadAsset(&ViewerAssetEntries[1]);
    UnloadAsset(&AssetTable[3]);
    UnloadAsset(&AssetTable[4]);
    UnloadAsset(&AssetTable[5]);
    ReleaseVramEntry(&BC->vramX);
    ReleaseVramEntry(&BC->vram2X);
    FreeMemory(BC);
    FreeAgedBlocks(s2);
}

// 0x8001474C
/* Entry point 2 of the overlay (per frame update of the main screen): draws the menu, the clock (the in game time
 * as hours and minutes with a blinking colon) and the message line, handles the controller history counters
 * (f10: frames the same pad value was held, f12: frames without a press) and queues the pending message. */
void UpdateBatComputer(void)
{
    BC->drawFlags = 0;
    if (BC->slotFlag != 0) {
        RunMenuInput((u32)(uptr)BcMenuMain);
        DrawMenu(BcMenuMain, -1, -1);
    } else {
        RunCurrentMenuInput();
    }
    DrawMenu(NULL, -1, -1);
    if (GetCurrentMenu() != (u32)(uptr)BcMenuAlt) {
        int t;
        int colon = 0x3A;

        DrawHintRecord(0);
        SetFontWindowColour(1, 0, 0, 0);
        t = ClockHours + 0x13;
        if (!(ClockSeconds & 1)) {
            colon = 0x20;
        }
        sprintf(BC->line, ClockFormat, t - t / 24 * 24, colon, ClockMinutes);
        DrawText(1, 0x110, 0x14, BC->line);
        SetFontWindowColour(1, 0x80, 0x80, 0x80);
        UpdateLineDisplayTime();
        DrawModelAsPicture((MissionProgress == 0 || GlobalByteTable[VAR_FRAME_AND_3F] < 0x21) ? 0x1F9 : 0x1FA, 0xF4, 0x34, 2);
        if (PadHeldState != 0xFFFF) {
            BC->idleFrames = 0;
            if (PadHeldState == BC->lastPad) {
                BC->heldFrames = BC->heldFrames + 1;
            } else {
                BC->heldFrames = 0;
            }
        } else {
            BC->idleFrames = BC->idleFrames + 1;
        }
        BC->lastPad = PadHeldState;
    }
    if ((s8)BC->drawFlags != (s8)BC->flags) {
        BC->flags = BC->drawFlags;
    }
    if (MessageRecordCount != 0) {
        MessageCopyMode = 1;
        MessageScanIndex = 0;
    }
}

// 0x800149DC
void ApplyPendingSpawnKind(void)
{
    ChangeSpawnKindWithFade(RememberedBatcompId);
    RememberedBatcompId = 0xFF;
}

// 0x80014A18
/* Starts the OVERLAY4 minigame table (loaded at 0x8001E000 through its own file entry ViewerAssetEntries), keeps its
 * function table in the screen state (BC + 0x9414), pushes the menu and runs the table's entry 0x40. */
void StartMinigame(u32 a, u32 b)
{
    u32 tbl = LoadEntryToBuffer(&ViewerAssetEntries[0], OVERLAY_AREA_4);

    P32_SET(BC->ovl4Table, (u32 *)(uptr)tbl);
    if (tbl != 0) {
        PushMenu(a, b);
        SetCurrentMenu(BcMenuAlt);
        ((Ovl4Fn)(uptr)P32_GET(BC->ovl4Table)[0x40 / 4])();
    }
}

// 0x80014AAC
/* Calls the update entry in the loaded OVERLAY4 table. */
void CallMinigameUpdate(void)
{
    ((Ovl4Fn)(uptr)P32_GET(BC->ovl4Table)[0x48 / 4])();
}

// 0x80014AEC
/* Calls the OVERLAY4 exit entry and restores the previous menu. */
void CallMinigameExit(u32 a, u32 b)
{
    ((Ovl4Fn)(uptr)P32_GET(BC->ovl4Table)[0x44 / 4])();
    PopMenu();
}

// 0x80014B48
/* Shows the "line N" message for the current game slot f4DE (when it is set) at the message position. */
void ShowSlotLineMessage(void)
{
    char buf[0x40];
    s16 n = BC->curItem;

    if (n != -1) {
        BC->rectX = 0x36;
        BC->rectY = 0x12;
        sprintf(buf, P32_GET(CardSlotLabelFormat), n + 1);
        ShowLine(buf, 1);
    }
}

// 0x80014BA4
/* Asks the driver (slot 0x28) for the message of result `a`: shows it as a timed line, and stops the pad history;
 * without a message it clears the line. */
void ShowDriverMessage(int a)
{
    char buf[0x80];

    if ((u16)P32_GET(P32_GET(ViewerDriverTable)->fn28)(a, (u8 *)buf)) {
        BC->rectX = 0x36;
        BC->rectY = 0x22;
        ShowLine(buf, 0);
        PadHeldState = 0xFFFF;
        BC->lineTime = -1;
    } else {
        BC->rectX = 0x36;
        BC->rectY = 0x12;
        ShowLine(NULL, 0);
    }
}

// 0x80014C4C
void ClearSlotFlag(void)
{
    BC->slotFlag = 0;
}

// 0x80014C5C
/* Runs the driver's action `a` (slot 0xC, with the work buffer f20) for the selected game slot; result 0x11 opens the
 * main menu; then shows its message. */
void RunDriverAction(u32 a)
{
    int r;

    ShowSlotLineMessage();
    BC->menuDataReady = 1;
    BC->curId = -1;
    BC->menuData = 0;
    r = P32_GET(P32_GET(ViewerDriverTable)->fn0C)((u16)a, P32_GET(BC->buf20));
    if (r == 0x11) {
        SetCurrentMenu(BcMenuTop);
    }
    InitPadPort(0);
    ShowDriverMessage(r);
}

// 0x80014CE8
/* Per-frame handler of the confirm / choice page `page` (page->f20 = state: 1 = waiting for the first choice, 2 =
 * second choice, page->f22 = remembered record): draws the strip, finishes the choice (DriverMessageDone == 1 means it was
 * taken), and every 32nd frame polls the two controller slots (driver slot 0x1C) and updates the pad state flags
 * MinigamePadFlagsA / MinigamePadFlagsB; with no controller it shows the message NoControllerText and returns to the main menu. */
void ConfirmPageHandler(Menu *page)
{
    u16 s1;
    u16 p0;
    u16 p1;

    DrawHintRecord(7);
    DrawCommandIconStrip(7);
    if (BC->slotFlag == 0) {
        switch (page->pageMode) {
        case 1:
            if (DriverMessageDone == 1) {
                ShowDriverMessage(P32_GET(P32_GET(ViewerDriverTable)->fn18)((u16)BC->curItem));
                RunDriverAction(page->action);
                page->pageMode = 0;
            } else {
                SetCurrentMenu(BcMenuTop);
                page->pageMode = 0;
            }
            break;
        case 2:
            if (DriverMessageDone == 1) {
                RunDriverAction(page->action);
            }
            page->pageMode = 0;
            break;
        default:
            break;
        }
    }
    s1 = 0;
    if (((u16)page->cursorPos & 0x1F) == 0) {
        if ((u8 *)page != BcMenuChoice) {
            s1 = (u16)P32_GET(P32_GET(ViewerDriverTable)->fn1C)(BC->curItem) == 0;
        } else {
            p0 = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(0);
            p1 = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(1);
            if (p0 == 0 && p1 == 0) {
                BC->rectX = 0x36;
                BC->rectY = 0x22;
                ShowLine((char *)(uptr)(u32)NoControllerText, 0);
                PadHeldState = 0xFFFF;
                BC->lineTime = -1;
                SetCurrentMenu(BcMenuTop);
                BC->slotFlag = 0;
            } else {
                if (p0 != 0) {
                    MinigamePadFlagsA = (MinigamePadFlagsA | 1) & 0xFFF7;
                } else {
                    MinigamePadFlagsA = (MinigamePadFlagsA & 0xFFFE) | 8;
                }
                if (p1 != 0) {
                    MinigamePadFlagsB = (MinigamePadFlagsB | 1) & 0xFFF7;
                } else {
                    MinigamePadFlagsB = (MinigamePadFlagsB & 0xFFFE) | 8;
                }
            }
        }
        if (s1) {
            ShowDriverMessage(1);
            SetCurrentMenu(BcMenuTop);
            BC->slotFlag = 0;
        }
    }
    SelectFirstListEntry(BcMenuChoice);
}

// 0x80014FBC
/* The item `item` of the page `page` was chosen: remembers it (page->f22), asks the driver (slots 0x20 / 0x24) whether
 * the slot is empty or full and enters the matching wait state (page->f20 = 1 / 2) with the controller released, else
 * runs the action directly. */
void ConfirmItemChosen(MenuItem *item, Menu *page)
{
    page->action = (u16)item->arg;
    if ((u16)P32_GET(P32_GET(ViewerDriverTable)->fn20)((u16)BC->curItem) != 0) {
        if ((u16)P32_GET(P32_GET(ViewerDriverTable)->fn24)((u16)item->arg) != 0) {
            page->pageMode = 2;
            BC->slotFlag = 1;
            DriverMessageId = 0x4A;
            DriverMessageDone = 0;
            while (PadHeldState != 0xFFFF) {
                VSync(0);
                UpdatePadPorts();
            }
        } else {
            RunDriverAction(page->action);
        }
    } else {
        page->pageMode = 1;
        BC->slotFlag = 1;
        DriverMessageId = 0x4B;
        DriverMessageDone = 0;
        while (PadHeldState != 0xFFFF) {
            VSync(0);
            UpdatePadPorts();
        }
        ShowDriverMessage(0x10);
    }
}

// 0x80015148
/* A game slot item was selected: stores it (f4DE), shows its info line, and lets the driver (slots 0x1C / 0x14) check
 * and prepare it: failure clears the line, success opens the next menu (BcMenuResult) or shows the result. */
void GameSlotSelected(MenuItem *item)
{
    int r;

    BC->curItem = (u16)item->arg;
    ShowSlotLineMessage();
    if ((u16)P32_GET(P32_GET(ViewerDriverTable)->fn1C)(item->arg) == 0) {
        ShowLine(NULL, 0);
        return;
    }
    BC->menuDataReady = 1;
    BC->curId = -1;
    r = P32_GET(P32_GET(ViewerDriverTable)->fn14)((u16)item->arg, P32_GET(BC->buf20));
    if (r == 0 || r == 5) {
        SetCurrentMenu(BcMenuResult);
    } else {
        ShowDriverMessage(r);
        SetCurrentMenu(BcMenuTop);
        InitPadPort(0);
    }
}

// 0x80015250
/* Polls the two controller slots through the driver table and, when one is connected, flags it in the pad state
 * words and opens the controller menu; without any it shows the message and goes back. */
void PollControllersForMenu(void)
{
    u16 p0 = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(0);
    u16 p1 = P32_GET(P32_GET(ViewerDriverTable)->fn1C)(1);

    if (p0 != 0 || p1 != 0) {
        u16 v = MinigamePadFlagsA;

        if (p0 != 0) {
            v |= 1;
        }
        MinigamePadFlagsA = v;
        v = MinigamePadFlagsB;
        if (p1 != 0) {
            v |= 1;
        }
        MinigamePadFlagsB = v;
        BC->curItem = (p0 == 0);
        ShowLine(NULL, 0);
        SetCurrentMenu(BcMenuChoice);
    } else {
        InitPadPort(0);
        ShowDriverMessage(1);
    }
}

// 0x80015348
void OpenControllerMenu(void)
{
    SetCurrentMenu(BcMenuTop);
}

// 0x80015370
/* Loads the menu data file CmapChunkName into the work buffer once (f550 remembers it) and returns the buffer. */
u32 LoadMenuDataFile(void)
{
    if (BC->menuData == 0) {
        int r;

        BC->menuDataReady = 0;
        r = LoadSubFile(&AssetTable[48], P32_GET(BC->buf20), (u8 *)CmapChunkName);
        if (r != 0) {
            CORE_FAIL(Batcomp2SourceName, 0x131E);
        }
        BC->menuDataReady = 1;
        BC->curId = -1;
        BC->menuData = (u32)(uptr)P32_GET(BC->buf20);
        UnloadAsset(&AssetTable[48]);
    }
    return BC->menuData;
}
