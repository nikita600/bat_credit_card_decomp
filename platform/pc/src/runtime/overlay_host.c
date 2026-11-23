/* PC backend: overlays. The game's loader reads each overlay into a host buffer.
 * Import its data, then point the entry table at functions compiled into the program.
 * Kept apart from host.c because game.h and windows.h cannot be included together. */
#include <stdio.h>
#include "game.h"
#include "reloc.h"
#include "data_layer.h"
#include "plat_host.h"

#define TABLE_DECL(N) \
    extern const OvlTabEntry Ovl##N##Table[]; \
    extern const int Ovl##N##TableCount;

extern void EmptyOverlay3Handler(void);
extern void EmptyOverlay3Handler2(void);
extern void RememberFrontEndHeapMark(void);
extern void ReleaseFrontEndHeap(void);
extern void SaveFrameState(void);
extern void EndFrameAndRestore(void);
TABLE_DECL(4)
TABLE_DECL(5)
TABLE_DECL(6)
/* Import the newly resident overlay and install its compiled lifecycle callbacks. */
void Plat_OverlayLoaded(OverlayDesc *d)
{
    const u8 *image = (const u8 *)(uptr)d->address;

    switch (d->id) {
    case 0:
        if (!Data_ImportModule(DATA_OVL1, image, P32_GET(d->request)->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY1\n");
            PLAT_TRAP();
        }
        P32_SET(d->init, RememberFrontEndHeapMark);
        P32_SET(d->exit, ReleaseFrontEndHeap);
        Data_BindResident(DATA_OVL1);
        break;
    case 1:
        if (!Data_ImportModule(DATA_OVL2, image, P32_GET(d->request)->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY2\n");
            PLAT_TRAP();
        }
        P32_SET(d->init, SaveFrameState);
        P32_SET(d->exit, EndFrameAndRestore);
        Data_BindResident(DATA_OVL2);
        break;
    default:
        P32_SET(d->init, EmptyOverlay3Handler);
        P32_SET(d->exit, EmptyOverlay3Handler2);
        break;
    }
}

int Plat_OverlayAssetLoaded(AssetEntry *e, u32 buf)
{
    const char *p = (const char *)(uptr)e->id;
    u8 *img = (u8 *)(uptr)buf;
    int i;
    int num;
    int tabn;
    const OvlTabEntry *tab;

    while (p != NULL && *p != 0 && !(p[0] == 'O' && p[1] == 'V' && p[2] == 'E' && p[3] == 'R' && p[4] == 'L' && p[5] == 'A' && p[6] == 'Y')) {
        p++;
    }
    if (p == NULL || *p == 0 || p[7] < '4' || p[7] > '6') {
        return 1;
    }
    num = p[7] - '0';
    switch (num) {
    case 4:
        if (!Data_ImportModule(DATA_OVL4, img, e->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY4\n");
            return 0;
        }
        tab = Ovl4Table;
        tabn = Ovl4TableCount;
        break;
    case 5:
        if (!Data_ImportModule(DATA_OVL5, img, e->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY5\n");
            return 0;
        }
        tab = Ovl5Table;
        tabn = Ovl5TableCount;
        break;
    default:
        if (!Data_ImportModule(DATA_OVL6, img, e->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY6\n");
            return 0;
        }
        tab = Ovl6Table;
        tabn = Ovl6TableCount;
        break;
    }
    for (i = 0; i < tabn; i++) {
        u32 word = Reloc_HostWord(tab[i].host);

        *(u32 *)(img + tab[i].offset) = word;
    }
    return 1;
}
