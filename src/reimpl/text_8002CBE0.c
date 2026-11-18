/* Unattributed code 0x8002CBE0-... (segment text_8002CBE0): reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const */
#include "game.h"

/* 0x8002CBE0 */
int LoadScreenMessages(int a, AssetEntry *entry, int b)
{
    /* The loaders take the asset by address in an int, as the original does (32-bit target). */
    return LoadMessages((u16)a, (int)entry, (s8)b, D_8006A084);
}

/* 0x8002CC0C */
int LoadMessagesByIdKind(int id, int kind, u32 value)
{
    return LoadMessages(0, id, (s8)kind, value);
}

/* Resets the message state and loads the message strings (file TextureFileId) unless `which` is 0xFF. */
// 0x8002CC40
int LoadMessageStrings(int which)
{
    int result = 0;

    MessageFramesLeft = 0;
    CurrentMessageString = 0;
    MessageSerial = NextMessageSerial();

    if ((u16)which != 0xFF) {
        result = LoadMessages(0, (int)&AssetTable[TextureFileId[0]], 0x30, (u32)MessageStringTable);
    }

    MessageFramesLeft = 0;
    CurrentMessageString = 0;
    ActiveMessageId = -1;
    return result;
}

/* Hands every used text slot to LoadMessageSlot until one of them accepts; returns its result or 0. */
// 0x8002CCCC
int LoadMessageIntoFreeSlot(int arg)
{
    StringSlot *slot = (StringSlot *)MessageSlotTable;
    u16 i;

    for (i = 0; i < 4; i++, slot++) {
        if (slot->buffer != 0) {
            int r = LoadMessageSlot((u32 *)slot, (void *)slot->buffer, slot->id, slot->kind,
                                  slot->a, (u16)arg, slot->c);
            if (r != 0) {
                return r;
            }
        }
    }
    return 0;
}

// 0x8002CD74
u16 GetCurrentMessageId(void)
{
    return CurrentMessageId;
}

// 0x8002CD80
void SetCurrentMessageId(int a)
{
    if (LoadMessageIntoFreeSlot((u16)a) == 0) {
        CurrentMessageId = a;
    }
}

/* Selects message `id` (0xFF = the special one) and how long it stays: count * 2 (made even, 16 bits)
 * * 1.25 frames. Messages 0..7 can only be shown as often as their counter allows. */
// 0x8002CDB8
void ShowMessageFor(int id, int count)
{
    u32 id16 = id & 0xFFFF;

    if (id16 == 0xFF) {
        MessageFramesLeft = 0x7D00;
        ActiveMessageId = (s16)id;
        CurrentMessageString = D_80071DF0[0];
        return;
    }

    if (id16 < 8) {
        u8 left = MessageShowCounts[id16];

        if (left == 0) {
            return;
        }
        if (left != 0xFF) {
            MessageShowCounts[id16] = left - 1;
        }
    }

    ActiveMessageId = (s16)id;
    CurrentMessageString = MessageStringTable[id16];
    MessageFramesLeft = (((count * 2) & 0xFFFE) * 125) / 100;
}

/* Clears the current message if it is `id`, or if `id` is 0xFE. */
// 0x8002CE7C
void ClearMessage(int id)
{
    id &= 0xFFFF;                 /* the original masks the argument itself */
    if (id == ActiveMessageId || id == 0xFE) {
        CurrentMessageString = 0;
        MessageFramesLeft = 0;
        ActiveMessageId = -1;
    }
}

extern u8 MessageBoxColour[];          /* [0..2]: colour of the message box */
extern u16 PauseCountdown[];         /* [0]: selects whether the second message line (SecondMessageLine) is shown */
extern u32 SecondMessageLine[];         /* [0]: the second message line */
/* Shows the current message (CurrentMessageString, counted down by MessageFramesLeft): centred horizontally, in the lower part
 * of the screen for `flag` 0 (with an outline box and, for PauseCountdown < 3, the line SecondMessageLine above it), at
 * y 0xAA for `flag` != 0 (on a filled box, drawing the frame into the buffer, not the screen). */
// 0x8002CEAC
void DrawMessageBox(int flag)
{
    Rect r;
    PolyF4 p;
    u32 f = (u16)flag;

    if (MessageFramesLeft == 0 || CurrentMessageString == 0) {
        return;
    }
    MessageFramesLeft--;
    MeasureText(0xFF, (const void *)CurrentMessageString, &r);
    r.x = 0xA0 - r.w / 2;
    if (f != 0) {
        r.y = 0xAA - r.h;
    } else {
        r.y = 0xD0 - r.h;
    }
    if (f != 0) {
        SetTextOption((u32)DrawTexturedSpriteFlagged);
        DisplayedBuffer->isbg = 0;
        DrawingBuffer->isbg = 0;
        PutDrawEnv(&DisplayedBuffer->clipX);
        p.len = 5;
        p.code = 0x28;
        p.x0 = r.x - 4;
        p.y0 = r.y - 4;
        p.x1 = r.x + r.w + 4;
        p.y1 = r.y - 4;
        p.x2 = r.x - 4;
        p.y2 = r.y + r.h + 4;
        p.x3 = r.x + r.w + 4;
        p.y3 = r.y + r.h + 4;
        p.r = MessageBoxColour[0];
        p.g = MessageBoxColour[1];
        p.b = MessageBoxColour[2];
        DrawPrim(&p);
        DrawSync(0);
    }
    DrawText(0xFF, r.x, r.y, (const void *)CurrentMessageString);
    if (f != 0) {
        PutDrawEnv(&DisplayedBuffer->next->clipX);
        DisplayedBuffer->isbg = 1;
        DrawingBuffer->isbg = 1;
        SetTextOption((u32)DrawTexturedSpritePlain);
        return;
    }
    {
        u8 box1[8], box2[8];

        r.x -= 4;
        r.y -= 3;
        r.h += 6;
        r.w += 8;
        QueueFlatQuad((void **)box1, &r, MessageBoxColour, 0);
        if (PauseCountdown[0] < 3) {
            s16 y = r.y - 0x20;

            MeasureText(1, (const void *)SecondMessageLine[0], &r);
            r.y = y;
            r.x = 0xA0 - r.w / 2;
            SetFontWindowColour(1, 0x8C, 0x8C, 0);
            DrawText(1, r.x, r.y, (const void *)SecondMessageLine[0]);
            SetFontWindowColour(1, 0x80, 0x80, 0x80);
            r.x -= 4;
            r.y -= 2;
            r.h += 4;
            r.w += 8;
            QueueFlatQuad((void **)box2, &r, MessageBoxColour, 0);
        }
    }
}

/* Handles a message request (p[1] = message number - 8, p[2] = how long it stays, 0 = until the player
 * accepts it): returns 1 when it is not taken yet and 3 when it was handled. */
// 0x8002D1A8
int HandleMessageRequest(const u8 *p)
{
    if (p[2] == 0) {
        if ((u16)GetScreenFxState() == 1) {
            return 1;
        }
        if (GameState != 6) {
            return 1;
        }
        if (GameStateFlags[0] & 0x800) {
            return 1;
        }
    }
    if (GameState == 0xC) {
        return 3;
    }
    ShowMessageFor(p[1] + 8, p[2]);
    if (p[2] == 0) {
        MessageFramesLeft = 0x64;
        GameStateFlags[0] |= 0x800;
    }
    return 3;
}

/* Ends the frame: waits for the drawing, shows the buffer that was drawn into, draws its ordering tables, clears
 * the ones of the other buffer, swaps the two and starts the next frame in the new draw buffer (primitive pool
 * of its slot 4); keeps the highest primitive count of a frame in MaxPrimitiveCount and the last one in LastFramePrimCount. */
// 0x8002D27C
void EndFrame(void)
{
    int i;
    OtBuf *b;
    OtBuf *b2;
    DrawBuf *draw, *show;
    u32 count;

    DrawSync(0);
    ResetRCnt(0xF2000001);
    PutDispEnv(DisplayedBuffer);
    PutDrawEnv(&DisplayedBuffer->clipX);
    for (i = 0; i < 8; i++) {
        b = (OtBuf *)DrawingBuffer->slots[i];
        if (b != NULL) {
            DrawOTag(b->ot + b->length - 1);
        }
        b2 = (OtBuf *)DisplayedBuffer->slots[i];
        if (b2 != NULL) {
            ClearOTagR(b2->ot, ((OtBuf *)DrawingBuffer->slots[i])->length);
            b2 = (OtBuf *)DisplayedBuffer->slots[i];
            b2->f0C = b2->f08;
        }
    }
    draw = DrawingBuffer->next;
    show = DisplayedBuffer->next;
    count = PrimitiveCount;
    DisplayedBuffer = show;
    DrawingBuffer = draw;
    b = (OtBuf *)draw->slots[4];
    PrimitiveBufferCursor = b->f0C;
    CurrentOrderingTable = (u32)b->ot;
    D_8006A094 = 4;
    PrimitiveBufferEnd = ((OtBuf *)draw->slots[4])->f10;
    if ((s32)MaxPrimitiveCount < (s32)count) {
        MaxPrimitiveCount = count;
    }
    LastFramePrimCount = count;
    PrimitiveCount = 0;
}

/* Clears the ordering tables of both buffers (swapping them twice) and restarts the primitive pool of the draw buffer. */
// 0x8002D3E8
void ClearOrderingTables(void)
{
    int k, i;
    OtBuf *b;

    for (k = 0; k < 2; k++) {
        for (i = 0; i < 8; i++) {
            b = (OtBuf *)DisplayedBuffer->slots[i];
            if (b != NULL) {
                ClearOTagR(b->ot, ((OtBuf *)DrawingBuffer->slots[i])->length);
                b = (OtBuf *)DisplayedBuffer->slots[i];
                b->f0C = b->f08;
            }
        }
        DisplayedBuffer = DisplayedBuffer->next;
        DrawingBuffer = DrawingBuffer->next;
    }
    b = (OtBuf *)DrawingBuffer->slots[4];
    PrimitiveBufferCursor = b->f0C;
    CurrentOrderingTable = (u32)b->ot;
    D_8006A094 = 4;
    PrimitiveBufferEnd = ((OtBuf *)DrawingBuffer->slots[4])->f10;
}

/* The load addresses of the three overlays (start/end pairs, 8 bytes each) lie in data that the splitter shows as
 * the function OverlayAddressTable (TODO: name, it is a table). */
extern u32 OverlayAddressTable[];
extern OverlayDesc OverlayDescriptors[];     /* [3], 20 bytes each */
extern s16 LoadedOverlayNumber;               /* number of the loaded overlay, -1 = none */
extern u32 D_80069DE4, D_80069DE8;

// 0x8002D4E0
void SetupOverlays(void)
{
    u16 i = 0;

    do {
        OverlayDescriptors[i].address = OverlayAddressTable[i * 2];
        i++;
    } while (i < 3);
}

/* Loads overlay `idx`; LoadedOverlayNumber is -1 while it loads and holds the number once it succeeded. */
// 0x8002D534
void LoadOverlayByIndex(int idx)
{
    LoadedOverlayNumber = -1;
    if (LoadOverlay(&OverlayDescriptors[(s16)idx]) == 0) {
        LoadedOverlayNumber = idx;
    }
}

/* Gives all three overlay areas the size of the largest one (rounded up to 0x800) and hands what lies behind the
 * largest area, up to D_80069DE8 - D_80069DE4 (with bit 31), to InitMemoryHeap. */
// 0x8002D590
void SizeOverlayAreas(void)
{
    u32 biggest = 0;
    u32 which = 0;
    u32 i, size;

    for (i = 0; i < 3; i++) {
        size = (OverlayAddressTable[i * 2 + 1] - OverlayAddressTable[i * 2] + 0x7FF) & -0x800;
        if (biggest < size) {
            biggest = size;
            which = i;
        }
    }
    for (i = 0; i < 3; i++) {
        OverlayAddressTable[i * 2 + 1] = OverlayAddressTable[i * 2] + biggest;
    }
    InitMemoryHeap((u8 *)OverlayAddressTable[which * 2 + 1],
                  ((D_80069DE8 - D_80069DE4) | 0x80000000) - OverlayAddressTable[which * 2 + 1]);
}

/* Allocates an ordering table of `count` words and a primitive area of `size` bytes in one block (header 0x18
 * bytes: table, count, area, area cursor, area end, flags 4 = has table, 2 = has area). NULL when out of memory. */
// 0x8002D6A0
OtBuf *AllocOrderingTable(int count, int size)
{
    OtBuf *b = (OtBuf *)AllocMemory(count * 4 + (size + 0x18));

    if (b == NULL) {
        return NULL;
    }
    b->f08 = 0;
    b->ot = NULL;
    b->length = count;
    b->flags = 0;
    if (count != 0) {
        b->ot = (u32 *)((u8 *)b + 0x18);
        b->flags |= 4;
    }
    if (size != 0) {
        b->f08 = (u32)((u8 *)b + count * 4 + 0x18);
        b->flags |= 2;
    }
    b->f0C = b->f08;
    b->f10 = b->f08 + size;
    return b;
}

/* Sets the background colour of both display buffers to the three bytes at `rgb`. */
// 0x8002D760
void SetBackgroundColour(const u8 *rgb)
{
    DisplayBuffers[0].r0 = rgb[0];
    DisplayBuffers[0].g0 = rgb[1];
    DisplayBuffers[0].b0 = rgb[2];
    DisplayBuffers[1].r0 = rgb[0];
    DisplayBuffers[1].g0 = rgb[1];
    DisplayBuffers[1].b0 = rgb[2];
}
