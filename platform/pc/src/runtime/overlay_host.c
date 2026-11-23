/* PC backend: overlays. The game's loader reads each overlay into a host buffer.
 * Import the data used by the linked overlay functions.
 * Kept apart from host.c because game.h and windows.h cannot be included together. */
#include <stdio.h>
#include "game.h"
#include "data_layer.h"
#include "plat_host.h"

extern void EmptyOverlay3Handler(void);
extern void EmptyOverlay3Handler2(void);
extern void RememberFrontEndHeapMark(void);
extern void ReleaseFrontEndHeap(void);
extern void SaveFrameState(void);
extern void EndFrameAndRestore(void);
/* Import the newly resident overlay and install its compiled lifecycle callbacks. */
void Plat_OverlayLoaded(OverlayDesc *d)
{
    const u8 *image = d->address;

    switch (d->id) {
    case 0:
        if (!Data_ImportModule(DATA_OVL1, image, d->request->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY1\n");
            PLAT_TRAP();
        }
        d->init = RememberFrontEndHeapMark;
        d->exit = ReleaseFrontEndHeap;
        Data_BindResident(DATA_OVL1);
        break;
    case 1:
        if (!Data_ImportModule(DATA_OVL2, image, d->request->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY2\n");
            PLAT_TRAP();
        }
        d->init = SaveFrameState;
        d->exit = EndFrameAndRestore;
        Data_BindResident(DATA_OVL2);
        break;
    default:
        d->init = EmptyOverlay3Handler;
        d->exit = EmptyOverlay3Handler2;
        break;
    }
}

int Plat_OverlayAssetLoaded(AssetEntry *entry, void *buf)
{
    const char *name = entry->id;
    int module;

    while (name != NULL && *name != 0 &&
           !(name[0] == 'O' && name[1] == 'V' && name[2] == 'E' && name[3] == 'R' &&
             name[4] == 'L' && name[5] == 'A' && name[6] == 'Y')) {
        name++;
    }
    if (name == NULL || *name == 0 || name[7] < '4' || name[7] > '6') {
        return 1;
    }
    module = DATA_OVL4 + (name[7] - '4');
    if (!Data_ImportModule(module, buf, entry->size)) {
        fprintf(stderr, "[host] invalid data layout for OVERLAY%c\n", name[7]);
        return 0;
    }
    return 1;
}
