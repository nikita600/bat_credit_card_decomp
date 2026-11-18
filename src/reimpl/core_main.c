/* source/core/main.c: reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-jump-tables */
#include "game.h"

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

    if (CurrentScene[0] == NULL) {
        CORE_FAIL(MainSourceName, 0x1FE);
    }
    SetActorKind(CurrentScene[0]->field38, EffectModeBits[0] & 3);

    while (CurrentScene[0]->progress < 5) {
        RunSlotList(GameSlotQueue[0]);
    }
    FillOverlayArea();
}

/* Classes of GameState (bit n set = state n). Everything else (9, 10, 11, 16 and values above 17) is
 * the "default" class. The original uses a jump table; a mask test keeps the code inside the slot. */
#define STATES_IDLE   ((1u << 4) | (1u << 5) | (1u << 15))                       /* nothing to do this pass */
#define STATES_PLAY   ((1u << 6) | (1u << 12) | (1u << 13) | (1u << 17))         /* overlay 1 runs */
#define STATES_LOAD   ((1u << 0) | (1u << 2) | (1u << 3) | (1u << 7) | (1u << 8) | (1u << 14)) /* overlay 0 runs */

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
                    PlayMovieFullScreen(D_800D0FD0);
                } else {
                    PlayMovieFullScreen(D_800D0FF4);
                }
            } else if (GameState == 8) {
                PlayMovieFullScreen(D_800D1018);
                GameFlags |= 0x2000;
            }
        } else if (bit & STATES_LOAD) {
            LoadOverlayByIndex(0);
            if (state == 2) {
                PlayStandardMovie(D_800968B0, D_80069D86 == 0 ? 0x780 : 0);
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
