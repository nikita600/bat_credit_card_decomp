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

extern const RelocEntry Ovl1RelocFunc[];
extern const RelocEntry Ovl2RelocFunc[];
extern const int Ovl1RelocFuncCount;
extern const int Ovl2RelocFuncCount;
extern const FuncReg Ovl1FuncReg[];
extern const FuncReg Ovl2FuncReg[];
extern const int Ovl1FuncRegCount;
extern const int Ovl2FuncRegCount;
extern const RelocEntry MainRelocToOvl1Func[];
extern const RelocEntry MainRelocToOvl2Func[];
extern const int MainRelocToOvl1FuncCount;
extern const int MainRelocToOvl2FuncCount;

extern void EmptyOverlay3Handler(void);
extern void EmptyOverlay3Handler2(void);
extern void RememberFrontEndHeapMark(void);
extern void ReleaseFrontEndHeap(void);
extern void SaveFrameState(void);
extern void EndFrameAndRestore(void);
TABLE_DECL(4)
TABLE_DECL(5)
TABLE_DECL(6)
extern const RelocEntry Ovl5RelocFunc[];
extern const int Ovl5RelocFuncCount;
extern const FuncReg Ovl5FuncReg[];
extern const int Ovl5FuncRegCount;

extern FuncSpace ExeFuncSpace;

static FuncSpace Resident;   /* the registry of the resident overlay (OVERLAY1 in the front end, OVERLAY2 in the game): ovl4/5/6 data points at its functions */

static void ApplyFuncs(const char *what, int num, int dmod, const RelocEntry *own, int ownn, const FuncReg *reg, int regn, const RelocEntry *cross, int crossn)
{
    FuncSpace fs[3];
    int bad = 0;
    int n;
    int n2 = 0;

    fs[0].funcs = reg;
    fs[0].count = regn;
    fs[1] = ExeFuncSpace;
    fs[2] = Resident;
    n = Reloc_Funcs(own, ownn, Data_Space(dmod), fs, cross == NULL && Resident.funcs != NULL ? 3 : 2, &bad);
    if (cross != NULL) {
        n2 = Reloc_Funcs(cross, crossn, Data_Space(DATA_MAIN), fs, 1, &bad);   /* EXE data that points at functions of this overlay */
    }
    fprintf(stderr, "[host] %s %d: %d function addresses relocated, %d from the EXE data\n", what, num, n, n2);
}

/* LoadOverlay (OVERLAY1/2/3) read the file to d->address: relocate its function words and set the descriptor's init / exit. */
void Plat_OverlayLoaded(OverlayDesc *d)
{
    switch (d->id) {
    case 0:
        Data_ResetState(DATA_OVL1);
        Data_LoadImage(DATA_OVL1, (const u8 *)(uptr)d->address, 0x7FFFFFFF);
        P32_SET(d->init, RememberFrontEndHeapMark);
        P32_SET(d->exit, ReleaseFrontEndHeap);
        Resident.funcs = Ovl1FuncReg;
        Resident.count = Ovl1FuncRegCount;
        ApplyFuncs("overlay", 1, DATA_OVL1, Ovl1RelocFunc, Ovl1RelocFuncCount, Ovl1FuncReg, Ovl1FuncRegCount, MainRelocToOvl1Func, MainRelocToOvl1FuncCount);
        Data_TranslateWords(DATA_OVL1);
        break;
    case 1:
        Data_ResetState(DATA_OVL2);
        Data_LoadImage(DATA_OVL2, (const u8 *)(uptr)d->address, 0x7FFFFFFF);
        P32_SET(d->init, SaveFrameState);
        P32_SET(d->exit, EndFrameAndRestore);
        Resident.funcs = Ovl2FuncReg;
        Resident.count = Ovl2FuncRegCount;
        ApplyFuncs("overlay", 2, DATA_OVL2, Ovl2RelocFunc, Ovl2RelocFuncCount, Ovl2FuncReg, Ovl2FuncRegCount, MainRelocToOvl2Func, MainRelocToOvl2FuncCount);
        Data_TranslateWords(DATA_OVL2);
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
    u8 *layout = NULL;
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
        if (!Data_ImportOvl4(img, e->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY4\n");
            return 0;
        }
        Data_ResetState(DATA_OVL4);
        tab = Ovl4Table;
        tabn = Ovl4TableCount;
        break;
    case 5:
        Data_ResetState(DATA_OVL5);
        Data_LoadImage(DATA_OVL5, img, 0x7FFFFFFF);
        ApplyFuncs("overlay", num, DATA_OVL5, Ovl5RelocFunc, Ovl5RelocFuncCount, Ovl5FuncReg, Ovl5FuncRegCount, NULL, 0);
        layout = Data_Space(DATA_OVL5)->obj;
        tab = Ovl5Table;
        tabn = Ovl5TableCount;
        break;
    default:
        if (!Data_ImportOvl6(img, e->size)) {
            fprintf(stderr, "[host] invalid data layout for OVERLAY6\n");
            return 0;
        }
        Data_ResetState(DATA_OVL6);
        tab = Ovl6Table;
        tabn = Ovl6TableCount;
        break;
    }
    for (i = 0; i < tabn; i++) {
        u32 word = Reloc_HostWord(tab[i].host);

        *(u32 *)(img + tab[i].offset) = word;
        if (layout != NULL) {
            *(u32 *)(layout + tab[i].offset) = word;
        }
    }
    if (layout != NULL) {
        Data_TranslateWords(DATA_OVL5);
    }
    return 1;
}
