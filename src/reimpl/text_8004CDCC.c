/* Unattributed code 0x8004CDCC-0x8004CE78 (segment text_8004CDCC): screen blank/flush before a mode change.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Waits until the frame counters agree (D_80061C88 >> 4 reaches D_80061C86), clears them, blanks the display, draws
 * three frames while it is off and turns it on again. */
// 0x8004CDCC
void func_8004CDCC(void)
{
    int i;

    while ((D_80061C88[0] >> 4) < D_80061C86[0]) {
        VSync(0);
    }
    D_80061C88[0] = 0;
    D_80061C86[0] = 0;

    VSync(0);
    SetDispMask(0);
    for (i = 0; i < 3; i++) {
        Core_Render_2();
        DrawSync(0);
    }
    VSync(0);
    SetDispMask(1);
}
