/* cflags: -fno-jump-tables -fschedule-insns -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-reorder-functions -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8002BC98-0x8002C56C: hypothetical source file core/main.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/main.h"
#include "core/RayCone.h"
#include "core/asset.h"
#include "core/cdaudio.h"
#include "core/channels.h"
#include "core/debug.h"
#include "core/effects.h"
#include "core/fileiocd.h"
#include "core/font.h"
#include "core/map.h"
#include "core/memory.h"
#include "core/menus.h"
#include "core/misc.h"
#include "core/music_sm.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/psx.h"
#include "core/slots.h"
#include "core/strings.h"
#include "core/textures.h"
#include "core/vram.h"
#include "mocap/mocap.h"

/* Classes of GameState (bit n set = state n). Everything else (9, 10, 11, 16 and values above 17) is
 * the "default" class. The original uses a jump table; a mask test keeps the code inside the slot. */
#define STATES_IDLE   ((1u << 4) | (1u << 5) | (1u << 15))                       /* nothing to do this pass */

#define STATES_PLAY   ((1u << 6) | (1u << 12) | (1u << 13) | (1u << 17))         /* overlay 1 runs */

#define STATES_LOAD   ((1u << 0) | (1u << 2) | (1u << 3) | (1u << 7) | (1u << 8) | (1u << 14)) /* overlay 0 runs */

/* ---- thin wrappers and a few more small functions ---- */
GVAR(char, ConfigFileName, []);        /* config file name */

GVAR(u16, PadButtons, []);         /* pad state: [0] = buttons now, [0x3C / 2] / [0x46 / 2] = button masks */

GVAR(u16, FrameTimerDisableCount, []);         /* [0]: how many times the frame timer event is switched off */

GVAR(u32, FrameTimerEventSlot, []);         /* [0]: the frame timer event */

/* Loading screen progress bar: a gouraud quad in the data, its right edge follows the counter LoadingBarCounter. */
GVAR(PolyG4, LoadingBarPrim);

/* Initialises the overlay area, waits until the loading progress of the scene object reaches 5
 * (feeding the loader in the meantime) and finishes the scene setup. */

// 0x8002BC98
void FinishSceneSetup(void)
{
    LoadActorKindRecords(OverlayLoadArea);
    LoadGameProgress(OverlayLoadArea);
    LoadStartPositionFromSave(OverlayLoadArea);
    RestoreSoundVideoSettings(OverlayLoadArea);
    LoadEventState(OverlayLoadArea);

    if (P32_GET(CurrentScene[0]) == NULL) {
        CORE_FAIL(MainSourceName, 0x1FE);
    }
    SetActorKind(P32_GET(CurrentScene[0])->field38, EffectModeBits[0] & 3);

    while (P32_GET(CurrentScene[0])->progress < 5) {
        RunSlotList(GameSlotQueue[0]);
    }
    FillOverlayArea();
}

/* The main loop of the game: every pass waits for the vertical blank and then handles the current
 * GameState. The states are not named yet; they select which overlay is loaded and which of its entry
 * points runs. State 1 is the only way out. */
// 0x8002BD90
void MainLoop(void)
{
    u32 flags;
    u32 state;
    u32 bit;

    SetCurrentMessageId(5);
    flags = GameFlags;
    if ((u16)IsCdAvailable() == 0) {
        flags = (flags ^ 0x8) | 0x80;
    } else {
        flags &= ~0x4;
    }
    GameFlags = flags;

    if (LoadScreenMessages(0, &AssetTable[1], 0x46) != 0) {
        CORE_FAIL(MainSourceName, 0x289);
    }
    GameState = 2;
    SetSoundVolume(0x1000);

    for (;;) {
        VSync(0);
        UpdatePadPorts();

        state = GameState;
        if (state == 1) {
            return;
        }
        bit = state < 18 ? 1u << state : 0;

        if (bit & STATES_IDLE) {
            continue;
        }
        if (bit & STATES_PLAY) {
            LoadOverlayByIndex(1);
            GameFrameStep();
            if (GameState == 0x11) {
                FinishSceneSetup();
            }
            GameMainLoop();
            ShutdownLevel();
            if (GameState == 7) {
                if (AreaVariant[0] == 1) {
                    PlayMovieFullScreen(MovieDescState7A);
                } else {
                    PlayMovieFullScreen(MovieDescState7B);
                }
            } else if (GameState == 8) {
                PlayMovieFullScreen(MovieDescState8);
                GameFlags |= 0x2000;
            }
        } else if (bit & STATES_LOAD) {
            LoadOverlayByIndex(0);
            if (state == 2) {
                PlayStandardMovie(StandardMovieDesc, CardStatusScreenDone == 0 ? 0x780 : 0);
                LoadOverlayByIndex(0);
            }
            InitFrontEnd();
            RunFrontEnd();
            ShutdownFrontEnd();
        } else {
            LoadOverlayByIndex(0);
            InitFrontEnd();
            DrawCredits();
            ShutdownFrontEnd();
            GameState = 6;
        }
    }
}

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

// 0x8002C10C
int LoadDebugConfig(void)
{
    char buf[0x800];

    buf[0] = 0;
    LoadConfigFile(ConfigFileName, buf);
    return buf[0] != 0;
}

// 0x8002C13C
/* Program entry: initialises the libraries, the memory pools and the game's tables, then runs the main loop. */
void main(void)
{
#ifndef PLATFORM_PC
    __main();
#endif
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
    SetDebugFlagWord((u32)(uptr)DrawTextLine);
    SetHaltFunc((u32)(uptr)FrameLoopForever);
    SetPauseFunc((u32)(uptr)WaitForButtons);
    EmptyMenuFunc();
    PollPadPorts();
    ShowMemoryInfo();
    InitCdLoader();
    SetAssetTraceFlag(4);
    LoadDebugConfig();
    SetDebugOutputFunc((u32)(uptr)DebugPutChar);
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
