/* PC backend: overlays. The overlay code is compiled into the program; what the overlay file still provides is the starting values
 * of its variables. Kept apart from host.c because game.h and windows.h cannot be included together. */
#include <stdio.h>
#include "game.h"
#include "data_init.h"
#include "reloc.h"
#include "plat_host.h"

extern const DataInit Ovl1DataInit[], Ovl2DataInit[];
extern const int Ovl1DataInitCount, Ovl2DataInitCount;
extern const AddrReg Ovl1AddrReg[], Ovl2AddrReg[];
extern const int Ovl1AddrRegCount, Ovl2AddrRegCount;
extern const RelocEntry Ovl1Reloc[], Ovl1RelocFunc[], Ovl2Reloc[], Ovl2RelocFunc[];
extern const int Ovl1RelocCount, Ovl1RelocFuncCount, Ovl2RelocCount, Ovl2RelocFuncCount;
extern const FuncReg Ovl1FuncReg[], Ovl2FuncReg[];
extern const int Ovl1FuncRegCount, Ovl2FuncRegCount;
extern void EmptyOverlay3Handler(void), EmptyOverlay3Handler2(void);
extern void RememberFrontEndHeapMark(void), ReleaseFrontEndHeap(void), SaveFrameState(void), EndFrameAndRestore(void);

#define OVL_DECLS(N)     extern const DataInit Ovl##N##DataInit[]; extern const int Ovl##N##DataInitCount;     extern const AddrReg Ovl##N##AddrReg[]; extern const int Ovl##N##AddrRegCount;     extern const RelocEntry Ovl##N##Reloc[], Ovl##N##RelocFunc[]; extern const int Ovl##N##RelocCount, Ovl##N##RelocFuncCount;     extern const FuncReg Ovl##N##FuncReg[]; extern const int Ovl##N##FuncRegCount;     extern const OvlTabEntry Ovl##N##Table[]; extern const int Ovl##N##TableCount;
OVL_DECLS(4)
OVL_DECLS(5)
OVL_DECLS(6)

extern RelocSpace ExeSpace;
extern FuncSpace ExeFuncSpace;
void Plat_MakeWritable(const DataInit *table, int count);

/* ---- overlays ----
 * The overlay code is compiled into the program; what the overlay file still provides is the starting values of its variables.
 * LoadOverlay calls this after the file has been read to its load address: fill the module's variables, relocate its address
 * words, and point the descriptor's init / exit at the host functions. */
void Plat_OverlayLoaded(OverlayDesc *d)
{
    const u8 *img = (const u8 *)d->address;
    u32 len = d->request->size;
    int skipped = 0, bad = 0, n;
    const DataInit *di = NULL;
    int dn = 0;
    RelocSpace sp[2];
    FuncSpace fs[2];
    const RelocEntry *rel = NULL, *relf = NULL;
    int reln = 0, relfn = 0;

    sp[1] = ExeSpace;
    fs[1] = ExeFuncSpace;
    sp[0].image = img;
    sp[0].base = d->address;
    sp[0].length = len;
    switch (d->id) {
    case 0:
        d->init = RememberFrontEndHeapMark;
        d->exit = ReleaseFrontEndHeap;
        di = Ovl1DataInit; dn = Ovl1DataInitCount;
        sp[0].objs = Ovl1AddrReg; sp[0].count = Ovl1AddrRegCount;
        rel = Ovl1Reloc; reln = Ovl1RelocCount; relf = Ovl1RelocFunc; relfn = Ovl1RelocFuncCount;
        fs[0].funcs = Ovl1FuncReg; fs[0].count = Ovl1FuncRegCount;
        break;
    case 1:
        d->init = SaveFrameState;
        d->exit = EndFrameAndRestore;
        di = Ovl2DataInit; dn = Ovl2DataInitCount;
        sp[0].objs = Ovl2AddrReg; sp[0].count = Ovl2AddrRegCount;
        rel = Ovl2Reloc; reln = Ovl2RelocCount; relf = Ovl2RelocFunc; relfn = Ovl2RelocFuncCount;
        fs[0].funcs = Ovl2FuncReg; fs[0].count = Ovl2FuncRegCount;
        break;
    default:
        d->init = EmptyOverlay3Handler;
        d->exit = EmptyOverlay3Handler2;
        return;
    }
    Plat_MakeWritable(di, dn);
    n = DataInit_Apply(img, len, di, dn, &skipped);
    fprintf(stderr, "[host] overlay %d data: %d of %d variables filled, %d skipped\n", d->id, n, dn, skipped);
    n = Reloc_Apply(rel, reln, sp, 2, &bad);
    fprintf(stderr, "[host] overlay %d data addresses: %d relocated, %d unresolved\n", d->id, n, bad);
    n = Reloc_ApplyFuncs(relf, relfn, fs, 2, &bad);
    fprintf(stderr, "[host] overlay %d function addresses: %d relocated, %d unresolved\n", d->id, n, bad);
}


/* A loadable overlay (OVERLAY4 / 5 / 6) was read into `buf`: same as Plat_OverlayLoaded for the data, and the function words at the
 * head of the image (the table the game calls through) are replaced by the host functions. */
#define OVL_CASE(N)     di = Ovl##N##DataInit; dn = Ovl##N##DataInitCount;     sp[0].objs = Ovl##N##AddrReg; sp[0].count = Ovl##N##AddrRegCount;     rel = Ovl##N##Reloc; reln = Ovl##N##RelocCount; relf = Ovl##N##RelocFunc; relfn = Ovl##N##RelocFuncCount;     fs[0].funcs = Ovl##N##FuncReg; fs[0].count = Ovl##N##FuncRegCount;     tab = Ovl##N##Table; tabn = Ovl##N##TableCount;

void Plat_OverlayAssetLoaded(AssetEntry *e, u32 buf)
{
    const char *name = (const char *)e->id;
    u8 *img = (u8 *)buf;
    u32 len = e->size;
    int skipped = 0, bad = 0, n, i, num;
    const DataInit *di;
    int dn;
    RelocSpace sp[2];
    FuncSpace fs[2];
    const RelocEntry *rel, *relf;
    int reln, relfn;
    const OvlTabEntry *tab;
    int tabn;
    const char *p = name;

    while (p != NULL && *p != 0 && !(p[0] == 'O' && p[1] == 'V' && p[2] == 'E' && p[3] == 'R' && p[4] == 'L' && p[5] == 'A' && p[6] == 'Y')) {
        p++;
    }

    if (p == NULL || *p == 0 || p[7] < '4' || p[7] > '6') {
        return;
    }
    num = p[7] - '0';
    sp[1] = ExeSpace;
    fs[1] = ExeFuncSpace;
    sp[0].image = img;
    sp[0].base = buf;
    sp[0].length = len;
    switch (num) {
    case 4: OVL_CASE(4) break;
    case 5: OVL_CASE(5) break;
    default: OVL_CASE(6) break;
    }
    Plat_MakeWritable(di, dn);
    n = DataInit_Apply(img, len, di, dn, &skipped);
    fprintf(stderr, "[host] overlay %d data: %d of %d variables filled, %d skipped\n", num, n, dn, skipped);
    n = Reloc_Apply(rel, reln, sp, 2, &bad);
    fprintf(stderr, "[host] overlay %d data addresses: %d relocated, %d unresolved\n", num, n, bad);
    n = Reloc_ApplyFuncs(relf, relfn, fs, 2, &bad);
    fprintf(stderr, "[host] overlay %d function addresses: %d relocated, %d unresolved\n", num, n, bad);
    for (i = 0; i < tabn; i++) {
        *(void **)(img + tab[i].offset) = tab[i].host;
    }
}
