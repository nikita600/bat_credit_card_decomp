/* PC backend: overlays. The overlay code is compiled into the program; the overlay file only provides its data, which the game's
 * own loader has already read to the overlay's PS1 address (the RAM is mapped there, and the game variables live at their PS1
 * addresses). What is left to do after a load: replace the function addresses in the overlay's data (and in the EXE data that
 * points at the overlay's functions) with the host functions, and point the overlay's entry words at the host functions.
 * Kept apart from host.c because game.h and windows.h cannot be included together. */
#include <stdio.h>
#include "game.h"
#include "reloc.h"
#include "data_layer.h"
#include "plat_host.h"

#define OVL_DECLS(N) \
    extern const RelocEntry Ovl##N##RelocFunc[]; extern const int Ovl##N##RelocFuncCount; \
    extern const FuncReg Ovl##N##FuncReg[]; extern const int Ovl##N##FuncRegCount; \
    extern const OvlTabEntry Ovl##N##Table[]; extern const int Ovl##N##TableCount;

/* LoadEntryToBuffer read OVERLAY4 / 5 / 6 into `buf`: relocate its function words, then overwrite the entry words at the head of
 * the image (the table the game calls through) with the host functions. */
#define OVL_CASE(N) \
    relf = Ovl##N##RelocFunc; relfn = Ovl##N##RelocFuncCount; reg = Ovl##N##FuncReg; regn = Ovl##N##FuncRegCount; \
    tab = Ovl##N##Table; tabn = Ovl##N##TableCount;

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
OVL_DECLS(4)
OVL_DECLS(5)
OVL_DECLS(6)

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
        Data_LoadImage(DATA_OVL1, (const u8 *)d->address, 0x7FFFFFFF);
        d->init = RememberFrontEndHeapMark;
        d->exit = ReleaseFrontEndHeap;
        Resident.funcs = Ovl1FuncReg;
        Resident.count = Ovl1FuncRegCount;
        ApplyFuncs("overlay", 1, DATA_OVL1, Ovl1RelocFunc, Ovl1RelocFuncCount, Ovl1FuncReg, Ovl1FuncRegCount, MainRelocToOvl1Func, MainRelocToOvl1FuncCount);
        Data_TranslateWords(DATA_OVL1);
        break;
    case 1:
        Data_ResetState(DATA_OVL2);
        Data_LoadImage(DATA_OVL2, (const u8 *)d->address, 0x7FFFFFFF);
        d->init = SaveFrameState;
        d->exit = EndFrameAndRestore;
        Resident.funcs = Ovl2FuncReg;
        Resident.count = Ovl2FuncRegCount;
        ApplyFuncs("overlay", 2, DATA_OVL2, Ovl2RelocFunc, Ovl2RelocFuncCount, Ovl2FuncReg, Ovl2FuncRegCount, MainRelocToOvl2Func, MainRelocToOvl2FuncCount);
        Data_TranslateWords(DATA_OVL2);
        break;
    default:
        d->init = EmptyOverlay3Handler;
        d->exit = EmptyOverlay3Handler2;
        break;
    }
}

void Plat_OverlayAssetLoaded(AssetEntry *e, u32 buf)
{
    const char *p = (const char *)e->id;
    u8 *img = (u8 *)buf;
    int i;
    int num;
    int relfn;
    int regn;
    int tabn;
    int dmod;
    const RelocEntry *relf;
    const FuncReg *reg;
    const OvlTabEntry *tab;

    while (p != NULL && *p != 0 && !(p[0] == 'O' && p[1] == 'V' && p[2] == 'E' && p[3] == 'R' && p[4] == 'L' && p[5] == 'A' && p[6] == 'Y')) {
        p++;
    }
    if (p == NULL || *p == 0 || p[7] < '4' || p[7] > '6') {
        return;
    }
    num = p[7] - '0';
    switch (num) {
    case 4: OVL_CASE(4) dmod = DATA_OVL4; break;
    case 5: OVL_CASE(5) dmod = DATA_OVL5; break;
    default: OVL_CASE(6) dmod = DATA_OVL6; break;
    }
    Data_ResetState(dmod);
    Data_LoadImage(dmod, img, 0x7FFFFFFF);
    ApplyFuncs("overlay", num, dmod, relf, relfn, reg, regn, NULL, 0);
    for (i = 0; i < tabn; i++) {
        *(void **)(img + tab[i].offset) = tab[i].host;   /* the game calls through the table in the load buffer ... */
        *(void **)(Data_Space(dmod)->obj + tab[i].offset) = tab[i].host;   /* ... and the data object keeps the same words */
    }
    Data_TranslateWords(dmod);
}
