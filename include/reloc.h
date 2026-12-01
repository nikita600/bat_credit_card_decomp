/* The zero initialized game objects of a module (src/state, generated). */
#ifndef RELOC_H
#define RELOC_H
#include "types.h"

typedef struct StateObj {        /* a zero-initialized game object and where it lives */
    u32 size;
    void *host;
} StateObj;

#endif
