/* PC backend: load registered objects from the user's game files. */
#include <string.h>
#include "types.h"
#include "data_layer.h"

#define SDECL(M) \
    extern const StateObj StateObjs_##M[]; \
    extern const int StateObjCount_##M;
#define SETUP(I, M, C) \
    Mods[I].state = StateObjs_##M; Mods[I].stateCount = StateObjCount_##M; \
    Mods[I].import = Data_Import##C;

typedef struct ModInfo {
    const StateObj *state;
    int stateCount;
    int (*import)(const u8 *image, u32 length);
} ModInfo;

SDECL(main) SDECL(ovl1) SDECL(ovl2) SDECL(ovl4) SDECL(ovl5) SDECL(ovl6)
static ModInfo Mods[DATA_MODULES];

void Data_Init(void)
{
    SETUP(DATA_MAIN, main, Main)
    SETUP(DATA_OVL1, ovl1, Ovl1)
    SETUP(DATA_OVL2, ovl2, Ovl2)
    SETUP(DATA_OVL4, ovl4, Ovl4)
    SETUP(DATA_OVL5, ovl5, Ovl5)
    SETUP(DATA_OVL6, ovl6, Ovl6)
}

int Data_Import(const u8 *image, u32 length, const DataImportField *fields, int fieldCount,
                const DataImportRef *refs, int refCount)
{
    int i;

    for (i = 0; i < fieldCount; i++) {
        const DataImportField *field = &fields[i];

        if (field->kind == DATA_IMPORT_ZERO) {
            continue;
        }
        if (field->offset > length || field->size > length - field->offset ||
            (field->kind == DATA_IMPORT_STRING && memchr(image + field->offset, 0, field->size) == NULL)) {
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
        const DataImportField *field = &fields[i];

        if (field->kind == DATA_IMPORT_ZERO) {
            memset(field->host, 0, field->size);
        } else {
            memcpy(field->host, image + field->offset, field->size);
        }
    }
    return 1;
}

int Data_ImportModule(int mod, const u8 *image, u32 length)
{
    const ModInfo *m = &Mods[mod];
    int i;

    if (!m->import(image, length)) {
        return 0;
    }
    for (i = 0; i < m->stateCount; i++) {
        memset(m->state[i].host, 0, m->state[i].size);
    }
    return 1;
}
