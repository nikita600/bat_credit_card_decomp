/* Unattributed code 0x8004CDCC-0x8004CE78 (segment text_8004CDCC): screen blank/flush before a mode change.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Waits until the frame counters agree (LoadingBarCounter >> 4 reaches LoadingTarget), clears them, blanks the display, draws
 * three frames while it is off and turns it on again. */
// 0x8004CDCC
void FinishLoadingScreen(void)
{
    int i;

    while ((LoadingBarCounter[0] >> 4) < LoadingTarget[0]) {
        VSync(0);
    }
    LoadingBarCounter[0] = 0;
    LoadingTarget[0] = 0;

    VSync(0);
    SetDispMask(0);
    for (i = 0; i < 3; i++) {
        EndFrame();
        DrawSync(0);
    }
    VSync(0);
    SetDispMask(1);
}
