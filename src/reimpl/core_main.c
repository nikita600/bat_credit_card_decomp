/* source/core/main.c: reimplementation (behaviour-equivalent, not byte-matching). */
/* cflags: -fno-jump-tables */
#include "game.h"

/* Initialises the overlay area, waits until the loading progress of the scene object reaches 5
 * (feeding the loader in the meantime) and finishes the scene setup. */
// 0x8002BC98
void func_8002BC98(void)
{
    func_8009AE70(D_80010000);
    func_800A3E10(D_80010000);
    func_800AB118(D_80010000);
    func_800A6388(D_80010000);
    func_800BFFAC(D_80010000);

    if (D_800D26F8[0] == NULL) {
        CORE_FAIL(D_80022B14, 0x1FE);
    }
    func_800926A0(D_800D26F8[0]->field38, D_800D28C8[0] & 3);

    while (D_800D26F8[0]->progress < 5) {
        func_800509EC(D_800D2AA8[0]);
    }
    func_8002EDBC();
}

/* Classes of Core_State (bit n set = state n). Everything else (9, 10, 11, 16 and values above 17) is
 * the "default" class. The original uses a jump table; a mask test keeps the code inside the slot. */
#define STATES_IDLE   ((1u << 4) | (1u << 5) | (1u << 15))                       /* nothing to do this pass */
#define STATES_PLAY   ((1u << 6) | (1u << 12) | (1u << 13) | (1u << 17))         /* overlay 1 runs */
#define STATES_LOAD   ((1u << 0) | (1u << 2) | (1u << 3) | (1u << 7) | (1u << 8) | (1u << 14)) /* overlay 0 runs */

/* The main loop of the game: every pass waits for the vertical blank and then handles the current
 * Core_State. The states are not named yet; they select which overlay is loaded and which of its entry
 * points runs. State 1 is the only way out. */
// 0x8002BD90
void Core_MainLoop(void)
{
    u32 flags;
    u32 state;
    u32 bit;

    func_8002CD80(5);
    flags = Core_Flags;
    if ((u16)func_8004FC48() == 0) {
        flags = (flags ^ 0x8) | 0x80;
    } else {
        flags &= ~0x4;
    }
    Core_Flags = flags;

    if (Asset_Frontend_Load(0, &D_80061CB0[1], 0x46) != 0) {
        CORE_FAIL(D_80022B14, 0x289);
    }
    Core_State = 2;
    func_80040130(0x1000);

    for (;;) {
        VSync(0);
        func_80043C18();

        state = Core_State;
        if (state == 1) {
            return;
        }
        bit = state < 18 ? 1u << state : 0;

        if (bit & STATES_IDLE) {
            continue;
        }
        if (bit & STATES_PLAY) {
            Overlay_LoadByIdx(1);
            func_800A5204();
            if (Core_State == 0x11) {
                func_8002BC98();
            }
            func_800A5B0C();
            func_800A524C();
            if (Core_State == 7) {
                if (D_800D28C3[0] == 1) {
                    func_800A4404(D_800D0FD0);
                } else {
                    func_800A4404(D_800D0FF4);
                }
            } else if (Core_State == 8) {
                func_800A4404(D_800D1018);
                Core_Flags |= 0x2000;
            }
        } else if (bit & STATES_LOAD) {
            Overlay_LoadByIdx(0);
            if (state == 2) {
                func_80094CA8(D_800968B0, D_80069D86 == 0 ? 0x780 : 0);
                Overlay_LoadByIdx(0);
            }
            func_8008E6CC();
            func_8008EBF0();
            func_8008E988();
        } else {
            Overlay_LoadByIdx(0);
            func_8008E6CC();
            func_80094E28();
            func_8008E988();
            Core_State = 6;
        }
    }
}
