/* Host address words and the data shared by the overlay loader and generated tables. */
#ifndef RELOC_H
#define RELOC_H
#include "types.h"

typedef struct OvlTabEntry {     /* a function word at the head of a loadable overlay (ovl4/5/6): byte offset and the host function (src/data/ovltab.c) */
    u32 offset;
    void *host;
} OvlTabEntry;


typedef struct StateObj {        /* a zero-initialized game object and where it lives */
    u32 size;
    void *host;
} StateObj;

/* Encode a host pointer for a four-byte word in a game image or table. */
static inline u32 Reloc_HostWord(const void *host)
{
#ifdef PTR32_HANDLES
    return Ptr32_Encode(host);
#else
    return (u32)(uptr)host;
#endif
}

#endif
