/* PC backend: load a module's data from the user's game files.
 * OVERLAY4 and OVERLAY6 import named objects. The other modules still use layouts shaped like their PS1 images. */
#include <string.h>
#include "types.h"
#include "reloc.h"
#include "data_layer.h"

#define DECL(M) \
    extern char Data##M[]; extern const unsigned DataBase_##M, DataSize_##M, DataFileSize_##M, DataImageOff_##M, DataScan_##M[][2]; extern const int DataScanCount_##M;
#define SDECL(M) \
    extern const StateObj StateObjs_##M[]; \
    extern const int StateObjCount_##M;
#define RDECL(C) \
    extern const RelocEntry C##RelocData[]; \
    extern const int C##RelocDataCount;
#define OVERLAY_AREA_START 0x8008CC90u   /* main's own data ends here; above it lie the overlay areas */
#define SETUP_STATE(I, M) \
    Mods[I].space.state = StateObjs_##M; Mods[I].space.nstate = StateObjCount_##M;
#define SETUP(I, M, C) \
    Mods[I].space.base = DataBase_##M; Mods[I].space.size = DataSize_##M; Mods[I].space.obj = (u8 *)Data##M; \
    Mods[I].fileSize = DataFileSize_##M; Mods[I].imageOff = DataImageOff_##M; Mods[I].words = C##RelocData; Mods[I].wordCount = &C##RelocDataCount; Mods[I].scan = DataScan_##M; Mods[I].scanCount = &DataScanCount_##M; \
    Mods[I].space.state = StateObjs_##M; Mods[I].space.nstate = StateObjCount_##M;

typedef struct ModInfo {
    DataSpace space;
    unsigned fileSize;
    unsigned imageOff;
    const RelocEntry *words;
    const int *wordCount;
    const unsigned (*scan)[2];
    const int *scanCount;
} ModInfo;

SDECL(main) SDECL(ovl1) SDECL(ovl2) SDECL(ovl4) SDECL(ovl5) SDECL(ovl6)
DECL(main) DECL(ovl1) DECL(ovl2) DECL(ovl5)
RDECL(Main) RDECL(Ovl1) RDECL(Ovl2) RDECL(Ovl5)

static ModInfo Mods[DATA_MODULES];

void Data_Init(void)
{
    SETUP(DATA_MAIN, main, Main)
    SETUP(DATA_OVL1, ovl1, Ovl1)
    SETUP(DATA_OVL2, ovl2, Ovl2)
    SETUP_STATE(DATA_OVL4, ovl4)
    SETUP(DATA_OVL5, ovl5, Ovl5)
    SETUP_STATE(DATA_OVL6, ovl6)
}

int Data_Import(const u8 *image, u32 length, const DataImportField *fields, int fieldCount,
                const DataImportRef *refs, int refCount)
{
    int i;

    for (i = 0; i < fieldCount; i++) {
        const DataImportField *field = &fields[i];

        if (field->offset > length || field->size > length - field->offset ||
            (field->string && memchr(image + field->offset, 0, field->size) == NULL)) {
            return 0;
        }
    }
    for (i = 0; i < refCount; i++) {
        u32 word;

        if (refs[i].offset > length || sizeof(word) > length - refs[i].offset) {
            return 0;
        }
        memcpy(&word, image + refs[i].offset, sizeof(word));
        if (word != refs[i].expected) {
            return 0;
        }
    }
    for (i = 0; i < fieldCount; i++) {
        memcpy(fields[i].host, image + fields[i].offset, fields[i].size);
    }
    return 1;
}

const DataSpace *Data_Space(int mod)
{
    return &Mods[mod].space;
}

void Data_LoadImage(int mod, const u8 *image, u32 length)
{
    ModInfo *m = &Mods[mod];
    u32 n = m->fileSize < length ? m->fileSize : length;

    if (n > m->imageOff) {
        memcpy(m->space.obj, image + m->imageOff, n - m->imageOff);
    }
}

int Data_TranslateWords(int mod)
{
    ModInfo *m = &Mods[mod];
    DataSpace t[2];
    DataSpace ts[2];
    int n = 0;
    int nts;
    int n2;
    int r;

    t[n++] = m->space;
    if (mod != DATA_MAIN) {
        t[n++] = Mods[DATA_MAIN].space;
    }
    n2 = Reloc_Data(m->words, *m->wordCount, &m->space, t, n);
    /* the scan must not take an address of an overlay for a main variable (main's object overlaps the overlay areas): clip main's space */
    nts = n;
    for (r = 0; r < n; r++) {
        ts[r] = t[r];
        if (ts[r].base == Mods[DATA_MAIN].space.base && ts[r].base + ts[r].size > OVERLAY_AREA_START) {
            ts[r].size = OVERLAY_AREA_START - ts[r].base;
        }
    }
    /* every aligned word of the data regions that is still a PS1 address of a known object (tables without a symbol of their own) */
    for (r = 0; r < *m->scanCount; r++) {
        u32 off;

        for (off = m->scan[r][0] & ~3u; off + 4 <= m->scan[r][1]; off += 4) {
            u32 *w = (u32 *)(m->space.obj + off);
            void *p;

            if (*w < 0x80010000u || *w >= 0x80200000u) {
                continue;
            }
            p = Data_ToHost(*w, ts, nts);
            if (p != NULL) {
                *w = Reloc_HostWord(p);
                n2++;
            }
        }
    }
    return n2;
}

/* An overlay file load overwrites the module's data area, which also resets its state variables (zero in the file): do the same. */
void Data_ResetState(int mod)
{
    const DataSpace *sp = &Mods[mod].space;
    int i;

    for (i = 0; i < sp->nstate; i++) {
        memset(sp->state[i].host, 0, sp->state[i].size);
    }
}
