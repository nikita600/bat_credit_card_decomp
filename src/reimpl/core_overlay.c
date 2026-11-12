/* source/core/overlay.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Makes `desc` the active overlay: the previous one is told to exit and marked unloaded, the new one is
 * loaded from disc, the caches are flushed and its init callback runs. Loading the overlay that is
 * already active does nothing. */
// 0x8004CE88
int Overlay_Load(OverlayDesc *desc)
{
    AssetEntry *request = desc->request;
    OverlayDesc *current = Overlay_Current;

    if (current != NULL) {
        if (current->id == desc->id) {
            return 0;
        }
        current->exit();
        {
            AssetEntry *old = Overlay_Current->request;
            u16 flags = old->flags;

            Overlay_Current = NULL;
            old->flags = flags & 0xFFFE;
        }
    }

    request->buffer = desc->address;
    if (Asset_Load(request) != 0) {
        Debug_Exception(Debug_TitleAssert);
        Debug_Exception_2(Debug_FmtFileLine, 1, D_80024A88, 0x55, 0);
        printf(Debug_FmtLine, Debug_TitleAssert);
        printf(D_80024AA0, Debug_FmtFileLine, D_80024A88, 0x55);
        Core_HaltProgram();
    }

    DrawSync(0);
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();

    desc->init();
    Overlay_Current = desc;
    return 0;
}
