/* PC backend: load registered objects from the user's game files. */
#include <string.h>
#include "types.h"
#include "reloc.h"
#include "data_layer.h"

#define SDECL(M) \
    extern const StateObj StateObjs_##M[]; \
    extern const int StateObjCount_##M;
#define IMPORT_DECL(C) \
    extern const DataImportField C##ImportFields[]; \
    extern const int C##ImportFieldCount; \
    extern const DataBindingTable C##Bindings;
#define SETUP_STATE(I, M) \
    Mods[I].state = StateObjs_##M; Mods[I].stateCount = StateObjCount_##M;
#define SETUP(I, M, C) \
    Mods[I].fields = C##ImportFields; Mods[I].fieldCount = C##ImportFieldCount; \
    Mods[I].bindings = &C##Bindings; \
    Mods[I].state = StateObjs_##M; Mods[I].stateCount = StateObjCount_##M;

typedef struct ModInfo {
    const StateObj *state;
    int stateCount;
    const DataImportField *fields;
    int fieldCount;
    const DataBindingTable *bindings;
} ModInfo;

SDECL(main) SDECL(ovl1) SDECL(ovl2) SDECL(ovl4) SDECL(ovl5) SDECL(ovl6)
IMPORT_DECL(Main) IMPORT_DECL(Ovl1) IMPORT_DECL(Ovl2) IMPORT_DECL(Ovl5)
extern const DataBindingTable MainOvl1Bindings;
extern const DataBindingTable MainOvl2Bindings;
extern const DataBindingTable Ovl5Ovl1Bindings;
extern const DataBindingTable Ovl5Ovl2Bindings;

static ModInfo Mods[DATA_MODULES];
static int Resident;

void Data_Init(void)
{
    Resident = DATA_MAIN;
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

static void ApplyBindings(const DataBindingTable *table)
{
    int i;

    for (i = 0; i < table->count; i++) {
        const DataBinding *binding = &table->entries[i];
        u32 word;

        memcpy(&word, binding->slot, sizeof(word));
        if (word == binding->expected) {
            word = Reloc_HostWord(binding->target);
            memcpy(binding->slot, &word, sizeof(word));
        }
    }
}

int Data_ImportModule(int mod, const u8 *image, u32 length)
{
    const ModInfo *m = &Mods[mod];
    int i;
    int ok;

    switch (mod) {
    case DATA_OVL4: ok = Data_ImportOvl4(image, length); break;
    case DATA_OVL6: ok = Data_ImportOvl6(image, length); break;
    default: ok = Data_Import(image, length, m->fields, m->fieldCount, NULL, 0); break;
    }
    if (!ok) {
        return 0;
    }
    for (i = 0; i < m->stateCount; i++) {
        memset(m->state[i].host, 0, m->state[i].size);
    }
    if (m->bindings != NULL) {
        ApplyBindings(m->bindings);
    }
    if (mod == DATA_OVL5) {
        if (Resident == DATA_OVL1) {
            ApplyBindings(&Ovl5Ovl1Bindings);
        } else if (Resident == DATA_OVL2) {
            ApplyBindings(&Ovl5Ovl2Bindings);
        }
    }
    return 1;
}

void Data_BindResident(int mod)
{
    Resident = mod;
    if (mod == DATA_OVL1) {
        ApplyBindings(&MainOvl1Bindings);
    } else if (mod == DATA_OVL2) {
        ApplyBindings(&MainOvl2Bindings);
    }
}
