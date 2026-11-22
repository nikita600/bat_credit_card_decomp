/* PC backend: the 32 bit handles of P32 (include/types.h) on a 64 bit host (PTR32_HANDLES).
 *
 * A handle is the address of the object, as a 32 bit number: the game memory (the data objects, the arena, the load area) must lie below
 * 4 GB, which the 64 bit build guarantees (image base below 4 GB, platform/pc/src/runtime/ram.c reserves the arena with a low hint) and Ptr32_Encode
 * checks. Pointers that other game code still keeps as raw `(u32)(uptr)p` values are the same numbers, so both forms interoperate. NULL = 0.
 * Not used by the 32 bit build (P32_GET / P32_SET are plain pointer expressions there). */
#ifdef PTR32_HANDLES
#include <stdio.h>
#include <stdlib.h>
#include "types.h"

u32 Ptr32_Encode(const void *p)
{
    uptr v = (uptr)p;

    if (v >> 32) {
        fprintf(stderr, "[ptr32] pointer %p is above 4 GB: game memory must lie below 4 GB\n", p);
        abort();
    }
    return (u32)v;
}

void *Ptr32_Decode(u32 h)
{
    return (void *)(uptr)h;
}
#endif
