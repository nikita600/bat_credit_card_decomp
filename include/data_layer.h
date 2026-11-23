/* data_layer.h: the typed per-module data objects of the PC backend (platform/pc/src/runtime/data_layer.c). */
#ifndef DATA_LAYER_H
#define DATA_LAYER_H
#include "types.h"
#include "reloc.h"

enum { DATA_MAIN, DATA_OVL1, DATA_OVL2, DATA_OVL4, DATA_OVL5, DATA_OVL6, DATA_MODULES };
enum { DATA_IMPORT_BYTES, DATA_IMPORT_STRING, DATA_IMPORT_ZERO };

typedef struct DataImportField {
    u32 offset;
    u32 size;
    void *host;
    int kind;
} DataImportField;

typedef struct DataImportRef {
    u32 offset;
    u32 expected;
} DataImportRef;

typedef struct DataBinding {
    void *slot;
    u32 expected;
    const void *target;
} DataBinding;

typedef struct DataBindingTable {
    const DataBinding *entries;
    int count;
} DataBindingTable;

/* Validates every field and reference before copying any objects into host storage. */
int Data_Import(const u8 *image, u32 length, const DataImportField *fields, int fieldCount,
                const DataImportRef *refs, int refCount);
int Data_ImportMain(const u8 *image, u32 length);
int Data_ImportOvl1(const u8 *image, u32 length);
int Data_ImportOvl2(const u8 *image, u32 length);
int Data_ImportOvl4(const u8 *image, u32 length);
int Data_ImportOvl5(const u8 *image, u32 length);
int Data_ImportOvl6(const u8 *image, u32 length);

void Data_Init(void);
/* Imports the registered objects from the module's file contents without its header. */
int Data_ImportModule(int mod, const u8 *image, u32 length);
/* Binds references shared with the active OVERLAY1 or OVERLAY2. */
void Data_BindResident(int mod);

#endif
