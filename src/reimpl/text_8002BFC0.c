/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-reorder-functions */
/* Unattributed code 0x8002BFC0-0x8002CA7C (segment text_8002BFC0): program entry (main), the loading screen
 * hooks, the frame timer event and the message text slots.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u16 PadButtons[];         /* pad state: [0] = buttons now, [0x3C / 2] / [0x46 / 2] = button masks */
extern u16 FrameTimerDisableCount[];         /* [0]: how many times the frame timer event is switched off */
extern u32 FrameTimerEventSlot[];         /* [0]: the frame timer event */
extern u32 TextStrings[];         /* [0..0xAF]: message strings (addresses) of the debug texts, cleared by ResetMessageSlots */
extern u8 *MessageFileNames[];         /* [7]: sub-file selectors (3 bytes each) of the message text files */

/* Loading screen progress bar: a gouraud quad in the data, its right edge follows the counter LoadingBarCounter. */
extern PolyG4 LoadingBarPrim;

/* Never returns: draws and shows frames forever (the screen hook of SetHaltFunc). */
// 0x8002BFC0
void FrameLoopForever(void)
{
    for (;;) {
        UpdatePadPorts();
        DrawDebugMenuPage(1);
        VSync(0);
        EndFrame();
    }
}

/* Waits until the buttons PadButtons & [0x3C] are pressed, then (while the buttons & [0x46] are held) keeps
 * drawing frames. */
// 0x8002C000
void WaitForButtons(void)
{
    u16 *pad = PadButtons;

    if ((pad[0] & pad[0x3C / 2]) == 0) {
        do {
            VSync(0);
            UpdatePadPorts();
        } while ((pad[0] & pad[0x3C / 2]) == 0);
    }
    if ((pad[0] & pad[0x46 / 2]) != 0) {
        do {
            UpdatePadPorts();
            DrawDebugMenuPage(1);
            VSync(0);
            EndFrame();
        } while ((pad[0] & pad[0x46 / 2]) != 0);
    }
}

/* Draws the text `str` at x, in the line `line` (8 pixels each, from y 0x18). */
// 0x8002C0CC
void DrawTextLine(int x, int line, const void *str)
{
    DrawText(0xFF, (s16)x, (s16)(((u16)line << 3) + 0x18), str);
}

/* Program entry: initialises the libraries, the memory pools and the game's tables, then runs the main loop. */
// 0x8002C13C
void main(void)
{
    __main();
    SetDispMask(0);
    SetupOverlays();
    SizeOverlayAreas();
    SetMemoryFlags(0x48);
    ResetVramMap();
    InitGraphicsSystem();
    StartFrameTimerEvent();
    SetMemoryLimits(-1, -1, 0xFAC0);
    ResetDebugConsole();
    SetDebugOutputFunc(0);
    SetDebugFlagWord((u32)DrawTextLine);
    SetHaltFunc((u32)FrameLoopForever);
    SetPauseFunc((u32)WaitForButtons);
    EmptyMenuFunc();
    PollPadPorts();
    ShowMemoryInfo();
    InitCdLoader();
    SetAssetTraceFlag(4);
    LoadDebugConfig();
    SetDebugOutputFunc((u32)DebugPutChar);
    InitSlotPools();
    SetDefaultSlotBlockSizeRounded(0x5C);
    ReserveSlotPool(0x28);
    ReserveSlotPool(0x128);
    ReserveSlotPool(0xC0);
    ReserveSlotPool(0x8C);
    ReserveSlotPool(0x38);
    ResetCdAudio();
    StartSoundSystem();
    InitEffectTable();
    EmptyRayConeFunc();
    ResetAllTextureSets();
    ResetFontWindows();
    SetDefaultHeapParams();
    ResetMessageSlots();
    ResetAllActors();
    OpenMemoryCardEvents();
    SavedSelection = 0;
    ShowMemoryInfo();
    SetDispMask(1);
    MainLoop();
}

/* Moves the loading bar: draws it (x of the right edge = counter / 4 + 0x78) and advances the counter LoadingBarCounter
 * towards 16 * LoadingTarget by 1..3 per call depending on the distance (4 when the target is 0x64). */
// 0x8002C2D0
void UpdateLoadingBar(void)
{
    u16 counter;
    u32 target;
    u32 step;
    int dist;

    LoadingBarPrim.y0 = 0xD8;
    LoadingBarPrim.y1 = 0xD8;
    LoadingBarPrim.y2 = 0xDB;
    LoadingBarPrim.y3 = 0xDB;
    LoadingBarPrim.x0 = 0x78;
    LoadingBarPrim.x2 = 0x78;
    LoadingBarPrim.len = 8;
    LoadingBarPrim.code = 0x38;
    LoadingBarPrim.x1 = (LoadingBarCounter[0] >> 2) + 0x78;
    LoadingBarPrim.x3 = (LoadingBarCounter[0] >> 2) + 0x78;
    DrawPrim(&LoadingBarPrim);
    counter = LoadingBarCounter[0];
    target = LoadingTarget[0];
    if ((u32)(counter >> 4) < target) {
        if (target == 0x64) {
            step = 4;
        } else {
            dist = target - (counter >> 4);
            if (dist < 0xC) {
                step = 1;
            } else if (dist < 0x24) {
                step = 2;
            } else {
                step = 3;
            }
        }
        LoadingBarCounter[0] = counter + step;
    }
}

/* Frame timer event handler (runs every frame while the event is enabled): updates the sound and the controllers
 * and, while a load target is set, the loading bar. */
// 0x8002C3C4
int FrameTimerEvent(void)
{
    ReadPadsAndRunScripts();
    UpdateMusic();
    if (LoadingTarget[0] != 0) {
        UpdateLoadingBar();
    }
    return 0;
}

/* Creates and starts the root counter event that calls FrameTimerEvent and clears its disable counter. */
// 0x8002C408
void StartFrameTimerEvent(void)
{
    u32 ev;

    EnterCriticalSection();
    FrameTimerDisableCount[0] = 0;
    ev = OpenEvent(0xF2000003, 2, 0x1000, (void *)FrameTimerEvent);
    FrameTimerEventSlot[0] = ev;
    EnableEvent(ev);
    SetRCnt(0xF2000003, 1, 0x1000);
    StartRCnt(0xF2000003);
    ExitCriticalSection();
}

/* Undoes one DisableFrameTimerEvent: the frame timer event is enabled again when the counter reaches 0. */
// 0x8002C490
void EnableFrameTimerEvent(void)
{
    EnterCriticalSection();
    if (FrameTimerDisableCount[0] != 0) {
        FrameTimerDisableCount[0]--;
    }
    if (FrameTimerDisableCount[0] == 0) {
        EnableEvent(FrameTimerEventSlot[0]);
    }
    ExitCriticalSection();
}

/* Switches the frame timer event off (counted: the first call disables it). */
// 0x8002C504
void DisableFrameTimerEvent(void)
{
    EnterCriticalSection();
    FrameTimerDisableCount[0]++;
    if (FrameTimerDisableCount[0] == 1) {
        DisableEvent(FrameTimerEventSlot[0]);
    }
    ExitCriticalSection();
}

/* Frees the text slots that were loaded with a generation counter >= `gen`: clears their entries in the string
 * table and releases the file buffer. Remembers `gen` in D_8006A082. */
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
            tab = (u32 *)slot->unk4;
            do {
                tab[(u16)idx] = 0;
                slot->unk10--;
                idx++;
            } while (slot->unk10 != 0);
        }
        FreeMemory((void *)slot->buffer);
        slot->buffer = 0;
    }
    D_8006A082 = gen;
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
        slot[i].buffer = 0;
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
    D_8006A082 = 0;
    D_8006A084 = (u32)TextStrings;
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
 * table D_8006A084 from entry `a` on, `count` in the slot. Returns the result of the setup (non-zero = failed). */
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
    r = LoadSubFile((AssetEntry *)id, str, sub);
    if (r != 0) {
        return r;
    }
    slot->kind = kind;
    tab = (u32 *)D_8006A084;
    slot->c = c;
    slot->a = a;
    slot->id = id;
    slot->buffer = (u32)str;
    slot->unk4 = (u32)tab;
    p = (s8 *)str;
    idx = a;
    count = 0;
    if (*p != 0) {
        do {
            tab[(u16)idx] = (u32)p;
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
