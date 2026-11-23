/* reloc.h: turning the PS1 addresses inside the game's starting data into host pointers (hosted platforms).
 *
 * The data of a module lives in one host object laid out like its PS1 image (tools/codegen/gen_layout.py). The words of it that hold a PS1 address
 * (string pointers, tables ...) are replaced by the host address of the target, the words that hold a function address by the host
 * function (registry src/data/funcs_<module>.c, word lists src/data/relocfunc_<module>.c by tools/codegen/gen_reloc.py).
 * Patched words hold the low 32 bits of a host address.
 */
#ifndef RELOC_H
#define RELOC_H
#include "types.h"

typedef struct RelocEntry {      /* PS1 address of one word to patch */
    u32 addr;
} RelocEntry;

typedef struct FuncReg {         /* one function: its PS1 address and the host function (generated: src/data/funcs_<module>.c) */
    u32 addr;
    void *host;
} FuncReg;

typedef struct FuncSpace {       /* the registry of one module, sorted by addr */
    const FuncReg *funcs;
    int count;
} FuncSpace;

typedef struct OvlTabEntry {     /* a function word at the head of a loadable overlay (ovl4/5/6): byte offset and the host function (src/data/ovltab.c) */
    u32 offset;
    void *host;
} OvlTabEntry;


/* ---- typed data layer (tools/codegen/gen_layout.py): one host object per module, laid out like the PS1 image ---- */
typedef struct StateObj {        /* a state variable (an ordinary C global, zero in the game file): its PS1 address and where it lives */
    u32 addr;
    u32 size;
    void *host;
} StateObj;

typedef struct DataSpace {       /* module data object: PS1 address `base` is byte 0 of `obj`; state variables are separate objects */
    u32 base;
    u32 size;
    u8 *obj;
    const StateObj *state;       /* sorted by addr, may be NULL */
    int nstate;
} DataSpace;

/* Encode a host pointer for a four-byte word in a game image or table. */
static inline u32 Reloc_HostWord(const void *host)
{
#ifdef PTR32_HANDLES
    return Ptr32_Encode(host);
#else
    return (u32)(uptr)host;
#endif
}

/* Host pointer for a PS1 address if it lies inside one of the spaces, else NULL. */
void *Data_ToHost(u32 ps1, const DataSpace *spaces, int n);
/* Translate the words listed in the table inside `own` through `targets`. Words whose target is
 * in none of the spaces (the RAM window: load areas, heap) stay as they are. Returns the number translated. */
int Reloc_Data(const RelocEntry *table, int count, const DataSpace *own, const DataSpace *targets, int ntargets);
/* Translate function words inside `own`. */
int Reloc_Funcs(const RelocEntry *table, int count, const DataSpace *own, const FuncSpace *spaces, int nspaces, int *unresolved);

#endif
