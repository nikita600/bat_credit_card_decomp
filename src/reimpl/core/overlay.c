/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x8004CE88-0x8004CFC8: hypothetical source file core/overlay.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/debug.h"
#include "core/fileiocd.h"
#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

// 0x8004CE88
/* Makes `desc` the active overlay: the previous one is told to exit and marked unloaded, the new one is
 * loaded from disc, the caches are flushed and its init callback runs. Loading the overlay that is
 * already active does nothing. */
int LoadOverlay(OverlayDesc *desc)
{
    AssetEntry *request = P32_GET(desc->request);
    OverlayDesc *current = P32_GET(CurrentOverlay);

    if (current != NULL) {
        if (current->id == desc->id) {
            return 0;
        }
        P32_GET(current->exit)();
        {
            AssetEntry *old = P32_GET(P32_GET(CurrentOverlay)->request);
            u16 flags = old->flags;

            P32_SET(CurrentOverlay, NULL);
            old->flags = flags & 0xFFFE;
        }
    }

    (request->buffer = desc->address);
    if (LoadAsset(request) != 0) {
        AddDebugMessage(DebugAssertTitle);
        AddDebugMessageByKind(DebugFileLineFormat, 1, OverlaySourceName, 0x55, 0);
        printf(DebugLineFormat, DebugAssertTitle);
        printf(AssertFormat2, DebugFileLineFormat, OverlaySourceName, 0x55);
        HaltProgram();
    }

    DrawSync(0);
#ifdef PLATFORM_PC
    Plat_OverlayLoaded(desc);   /* the overlay code is part of the program: only its data comes from the file */
#else
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();
#endif
    P32_GET(desc->init)();
    P32_SET(CurrentOverlay, desc);
    return 0;
}
