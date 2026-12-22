/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x8004CE88-0x8004CFC8: hypothetical source file core/overlay.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/debug.h"
#include "core/fileiocd.h"
#include "core/psx.h"
#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

// 0x8004CE88
/* Makes `desc` the active overlay: the previous one is told to exit and marked unloaded, the new one is
 * loaded from disc, the caches are flushed and its init callback runs. Loading the overlay that is
 * already active does nothing. */
int LoadOverlay(OverlayDesc *desc)
{
    AssetEntry *request = desc->request;
    OverlayDesc *current = CurrentOverlay;

    if (current != NULL) {
        if (current->id == desc->id) {
            return 0;
        }
        current->exit();
        {
            AssetEntry *old = CurrentOverlay->request;
            u16 flags = old->flags;

            CurrentOverlay = NULL;
            old->flags = flags & 0xFFFE;
        }
    }

#ifdef PLATFORM_PC
    /* The overlay code is part of the program: the file only supplies data, so it is read into a temporary buffer. */
    desc->address = Plat_HeapAlloc(PLAT_OVERLAY_FILE_BYTES);
    if (desc->address == NULL) {
        PLAT_TRAP();
    }
    (request->buffer = desc->address);
#else
    (request->buffer = desc->address);
#endif
    if (LoadAsset(request) != 0) {
        AddDebugMessage(DebugAssertTitle);
        AddDebugMessageByKind(DebugFileLineFormat, 1, OverlaySourceName, 0x55, 0);
        printf(DebugLineFormat, DebugAssertTitle);
        printf(AssertFormat2, DebugFileLineFormat, OverlaySourceName, 0x55);
        HaltProgram();
    }

    DrawSync(0);
#ifdef PLATFORM_PC
    if (request->size > PLAT_OVERLAY_FILE_BYTES - 0x800) {
        PLAT_TRAP();
    }
    Plat_OverlayLoaded(desc);
    request->buffer = NULL;
    Plat_HeapFree(desc->address);
    desc->address = NULL;
#else
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();
#endif
    desc->init();
    CurrentOverlay = desc;
    return 0;
}
