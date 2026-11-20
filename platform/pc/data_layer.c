/* PC backend: the typed data layer (tools/gen_layout.py). Every module has ONE host object (`Data<module>`, a struct laid out like the PS1
 * image); a game variable is a linker symbol inside it. Loading a module = copying its image (the user's own file, already read by the
 * game's loader into the RAM window, or read by the start-up code for the EXE) into the object, then turning the PS1 address words
 * inside it into host pointers and the function words into host functions. No game content here. No windows.h. */
#include <string.h>
#include "types.h"
#include "reloc.h"
#include "data_layer.h"

#define DECL(M) \
    extern char Data##M[]; extern const unsigned DataBase_##M, DataSize_##M, DataFileSize_##M, DataImageOff_##M;
DECL(main) DECL(ovl1) DECL(ovl2) DECL(ovl4) DECL(ovl5) DECL(ovl6)

#define RDECL(C) extern const RelocEntry C##RelocData[]; extern const int C##RelocDataCount;
RDECL(Main) RDECL(Ovl1) RDECL(Ovl2) RDECL(Ovl4) RDECL(Ovl5) RDECL(Ovl6)

typedef struct ModInfo {
    DataSpace space;
    unsigned fileSize, imageOff;
    const RelocEntry *words;
    const int *wordCount;
} ModInfo;

static ModInfo Mods[DATA_MODULES];

#define SETUP(I, M, C) \
    Mods[I].space.base = DataBase_##M; Mods[I].space.size = DataSize_##M; Mods[I].space.obj = (u8 *)Data##M; \
    Mods[I].fileSize = DataFileSize_##M; Mods[I].imageOff = DataImageOff_##M; Mods[I].words = C##RelocData; Mods[I].wordCount = &C##RelocDataCount;

void Data_Init(void)
{
    SETUP(DATA_MAIN, main, Main)
    SETUP(DATA_OVL1, ovl1, Ovl1)
    SETUP(DATA_OVL2, ovl2, Ovl2)
    SETUP(DATA_OVL4, ovl4, Ovl4)
    SETUP(DATA_OVL5, ovl5, Ovl5)
    SETUP(DATA_OVL6, ovl6, Ovl6)
}

const DataSpace *Data_Space(int mod)
{
    return &Mods[mod].space;
}

int Data_ModuleBase(int mod)   /* PS1 address of byte 0 of the module's file image */
{
    return (int)(Mods[mod].space.base - Mods[mod].imageOff);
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
    int n = 0;

    t[n++] = m->space;
    if (mod != DATA_MAIN) {
        t[n++] = Mods[DATA_MAIN].space;
    }
    return Reloc_Data(m->words, *m->wordCount, &m->space, t, n);
}
