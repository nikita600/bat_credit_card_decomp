/* data_layer.h: the typed per-module data objects of the PC backend (platform/pc/src/runtime/data_layer.c). */
#ifndef DATA_LAYER_H
#define DATA_LAYER_H
#include "types.h"
#include "reloc.h"

enum { DATA_MAIN, DATA_OVL1, DATA_OVL2, DATA_OVL4, DATA_OVL5, DATA_OVL6, DATA_MODULES };

typedef struct DataImportField {
    u32 offset;
    u32 size;
    void *host;
    int string;
} DataImportField;

typedef struct DataImportRef {
    u32 offset;
    u32 expected;
} DataImportRef;

/* Validates every field and reference before copying any objects into host storage. */
int Data_Import(const u8 *image, u32 length, const DataImportField *fields, int fieldCount,
                const DataImportRef *refs, int refCount);
int Data_ImportOvl4(const u8 *image, u32 length);
int Data_ImportOvl6(const u8 *image, u32 length);

void Data_Init(void);
const DataSpace *Data_Space(int mod);
/* Copies the file image (byte 0 = the module's file contents without header) into the module's data object. */
void Data_LoadImage(int mod, const u8 *image, u32 length);
/* PS1 address words of the module's data -> host pointers. Returns the number translated. */
int Data_TranslateWords(int mod);
/* Zeroes the state variables (separate C globals) of an overlay module, as loading its file would. */
void Data_ResetState(int mod);

#endif
