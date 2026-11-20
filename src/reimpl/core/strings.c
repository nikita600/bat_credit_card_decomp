/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-reorder-functions -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8002C56C-0x8002D27C: hypothetical source file core/strings.c (likely; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/strings.h"
#include "core/font.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/prims.h"
#include "core/screenfx.h"
#include "core/debug.h"

#define SLOT_COUNT 4

#define SLOT_WORDS 5

GVAR(u32, TextStrings, []);         /* [0..0xAF]: message strings (addresses) of the debug texts, cleared by ResetMessageSlots */

GVAR(u8 *, MessageFileNames, []);         /* [7]: sub-file selectors (3 bytes each) of the message text files */

GVAR(u8, MessageBoxColour, []);          /* [0..2]: colour of the message box */

GVAR(u16, PauseCountdown, []);         /* [0]: selects whether the second message line (SecondMessageLine) is shown */

GVAR(u32, SecondMessageLine, []);         /* [0]: the second message line */

/* Name of the current message, NULL for the 0xFF "none" id. */

// 0x8002C56C
char *GetCurrentMessageName(void)
{
    if (CurrentMessageId == 0xFF) {
        return NULL;
    }
    return (char *)MessageFileNames[CurrentMessageId];
}

// 0x8002C59C
u16 NextMessageSerial(void)
{
    return ++MessageGenSerial;
}

/* Frees the text slots that were loaded with a generation counter >= `gen`: clears their entries in the string
 * table and releases the file buffer. Remembers `gen` in MessageGenSerial. */
// 0x8002C5B4
void FreeMessageSlots(u32 gen)
{
    StringSlot *slot = (StringSlot *)MessageSlotTable;
    u32 i;
    u32 *tab;
    u32 idx;

    for (i = 0; i < 4; i++, slot++) {
        if (slot->buffer == 0 || slot->c < (u16)gen) {
            continue;
        }
        idx = slot->a;
        if (slot->unk10 != 0) {
            tab = (u32 *)(uptr)(u32)slot->unk4;
            do {
                tab[(u16)idx] = 0;
                slot->unk10--;
                idx++;
            } while (slot->unk10 != 0);
        }
        FreeMemory((void *)(uptr)(u32)slot->buffer);
        (slot->buffer = 0);
    }
    MessageGenSerial = gen;
}

// 0x8002C6C0
void FreeMessageSlotsFromGeneration(u32 gen)
{
    FreeMessageSlots((u16)gen);
}

// 0x8002C6E0
void FreeMessageSlotsFromGeneration2(u32 gen)
{
    FreeMessageSlots((u16)gen);
}

// 0x8002C700
void FreeMessageSlotsIfLoaded(u32 which)
{
    if ((u16)which != 0xFF) {
        FreeMessageSlots(MessageSerial);
    }
}

/* Empties the four text slots (kind 0x30), the two string tables and the state of the text system. */
// 0x8002C730
void ResetMessageSlots(void)
{
    StringSlot *slot = (StringSlot *)MessageSlotTable;
    s16 i;

    for (i = 0; i < 4; i++) {
        (slot[i].buffer = 0);
        slot[i].unk4 = 0;
        slot[i].a = 0;
        slot[i].unk10 = 0;
        slot[i].c = 0;
        slot[i].id = 0;
        slot[i].kind = 0x30;
    }
    for (i = 0; i < 0xB0; i++) {
        TextStrings[i] = 0;
    }
    for (i = 0; i < 0x40; i++) {
        MessageStringTable[i] = 0;
    }
    CurrentMessageId = 0xFF;
    MessageGenSerial = 0;
    TextStringTable = (u32)(uptr)TextStrings;
}

/* Sets all 8 message usage counters to 3. */
// 0x8002C81C
void ResetMessageUsage(void)
{
    int i;

    for (i = 7; i >= 0; i--) {
        MessageShowCounts[i] = 3;
    }
}

/* 0x8002C844 */
u32 *FindFreeMessageSlot(void)
{
    u32 *p = MessageSlotTable;
    int i;

    for (i = 0; i < SLOT_COUNT; i++, p += SLOT_WORDS) {
        if (*p == 0) {
            return p;
        }
    }
    return NULL;
}

/* The largest size of the message file `id` over the seven sub-files in the table MessageFileNames (the selector of each
 * is three bytes of the table entry plus `kind`). */
// 0x8002C87C
int GetMessageFileSize(int id, int kind)
{
    u8 sub[4];
    u32 biggest = 0;
    u32 size;
    u16 i;

    sub[3] = kind;
    for (i = 0; i < 7; i++) {
        sub[0] = MessageFileNames[i][0];
        sub[1] = MessageFileNames[i][1];
        sub[2] = MessageFileNames[i][2];
        size = GetSubFileSize(id, sub);
        if (biggest < size) {
            biggest = size;
        }
    }
    return biggest;
}

/* Loads the message file `id` (sub-file number `index` of the table, with `kind`) into `buf` and makes the slot
 * describe it: the zero-terminated strings in `str` (a list ended by an empty string) are entered into the string
 * table TextStringTable from entry `a` on, `count` in the slot. Returns the result of the setup (non-zero = failed). */
// 0x8002C944
int LoadMessageSlot(u32 *s, void *str, int id, int kind, u16 a, u16 index, u16 c)
{
    StringSlot *slot = (StringSlot *)s;
    u8 sub[5];
    u32 *tab;
    s8 *p;
    u32 idx;
    u32 count;
    int r;

    sub[0] = MessageFileNames[index][0];
    sub[1] = MessageFileNames[index][1];
    sub[2] = MessageFileNames[index][2];
    sub[3] = kind;
    sub[4] = 0;
    r = LoadSubFile((AssetEntry *)(uptr)(u32)id, str, sub);
    if (r != 0) {
        return r;
    }
    slot->kind = kind;
    tab = (u32 *)(uptr)(u32)TextStringTable;
    slot->c = c;
    slot->a = a;
    slot->id = id;
    (slot->buffer = (u32)(uptr)str);
    slot->unk4 = (u32)(uptr)tab;
    p = (s8 *)str;
    idx = a;
    count = 0;
    if (*p != 0) {
        do {
            tab[(u16)idx] = (u32)(uptr)p;
            idx++;
            while (*p != 0) {
                p++;
            }
            p++;
            count++;
        } while (*p != 0);
    }
    slot->unk10 = count;
    return 0;
}

/* 0x8002CA7C */
int LoadMessages(int a, int id, int kind_raw, u32 value)
{
    s8 kind = (s8)kind_raw;
    u32 size, saved;
    u32 *slot;
    void *buf;
    int result;

    size = GetMessageFileSize(id, kind);
    if (size == 0) {
        return 0;
    }

    slot = FindFreeMessageSlot();
    if (slot == NULL) {
        CORE_FAIL(StringsSourceName, 0x20F);
    }

    buf = AllocMemory(size);
    if (buf == NULL) {
        CORE_FAIL(StringsSourceName, 0x214);
    }

    saved = TextStringTable;
    TextStringTable = value;
    result = LoadMessageSlot(slot, buf, id, kind, (u16)a, CurrentMessageId, MessageGenSerial);
    TextStringTable = saved;

    if (result == 0) {
        return 0;
    }
    FreeMemory(buf);
    return result;
}

/* 0x8002CBE0 */
int LoadScreenMessages(int a, AssetEntry *entry, int b)
{
    /* The loaders take the asset by address in an int, as the original does (32-bit target). */
    return LoadMessages((u16)a, (int)(uptr)entry, (s8)b, TextStringTable);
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
        result = LoadMessages(0, (int)(uptr)&AssetTable[TextureFileId[0]], 0x30, (u32)(uptr)MessageStringTable);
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
            int r = LoadMessageSlot((u32 *)slot, (void *)(uptr)(u32)slot->buffer, slot->id, slot->kind,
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
        CurrentMessageString = SystemMessageStrings[0];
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
    MeasureText(0xFF, (const void *)(uptr)(u32)CurrentMessageString, &r);
    r.x = 0xA0 - r.w / 2;
    if (f != 0) {
        r.y = 0xAA - r.h;
    } else {
        r.y = 0xD0 - r.h;
    }
    if (f != 0) {
        SetTextOption((u32)(uptr)DrawTexturedSpriteFlagged);
        P32_GET(DisplayedBuffer)->isbg = 0;
        P32_GET(DrawingBuffer)->isbg = 0;
        PutDrawEnv(&P32_GET(DisplayedBuffer)->clipX);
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
    DrawText(0xFF, r.x, r.y, (const void *)(uptr)(u32)CurrentMessageString);
    if (f != 0) {
        PutDrawEnv(&P32_GET(P32_GET(DisplayedBuffer)->next)->clipX);
        P32_GET(DisplayedBuffer)->isbg = 1;
        P32_GET(DrawingBuffer)->isbg = 1;
        SetTextOption((u32)(uptr)DrawTexturedSpritePlain);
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

            MeasureText(1, (const void *)(uptr)(u32)SecondMessageLine[0], &r);
            r.y = y;
            r.x = 0xA0 - r.w / 2;
            SetFontWindowColour(1, 0x8C, 0x8C, 0);
            DrawText(1, r.x, r.y, (const void *)(uptr)(u32)SecondMessageLine[0]);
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
