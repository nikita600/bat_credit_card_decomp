/* PC backend: the memory the game manages itself (overlay load areas, heap) as host buffers, no fixed addresses.
 *
 * - OverlayLoadArea: the 64 KB area of the PS1 at 0x80010000 (map cells, load buffers of OVERLAY4/5/6 at +0x7000 / +0xE000): a plain array.
 * - Arena: the rest of the PS1 RAM above the data (overlay areas of OVERLAY1/2/3, then the heap) as ONE host buffer. The words of the
 *   EXE's OverlayAddressTable are PS1 addresses; at start-up they become pointers into the arena, and the heap top comes from here.
 * - Ordering tables link packets with 24 bit tags, so everything a packet can live in must have an unambiguous low 24 bits: the arena is
 *   placed (VirtualAlloc, any free spot) where its low 24 bits lie above the program image; Plat_ResolveTag turns a tag into a pointer.
 * No game.h here (windows.h). */
#include <windows.h>
#include <stdio.h>
#include "types.h"
#include "plat_host.h"

#define RAM_PS1_BASE 0x8008CC90u   /* PS1 address of arena[0]: the first overlay area */
#define RAM_PS1_END  0x80200000u
#define HEAP_PS1_TOP 0x801FC000u   /* = HeapAreaEnd - HeapAreaStart with bit 31 in the EXE's data */
#define ARENA_LOW24  0xC00000u     /* the arena's low 24 bits start here (the program image ends well below) */

u8 OverlayLoadArea[0x10000] __attribute__((aligned(16)));

extern u32 OverlayAddressTable[];

static u8 *Arena;
static u32 ArenaSize;

int Plat_RamInit(void)
{
    u32 n;

    ArenaSize = (RAM_PS1_END - RAM_PS1_BASE + 0xFFFu) & ~0xFFFu;
    for (n = 1; n < 0x7E; n++) {
        void *want = (void *)(size_t)((n << 24) | ARENA_LOW24);

        Arena = (u8 *)VirtualAlloc(want, ArenaSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (Arena != NULL) {
            if (((u32)(size_t)Arena & 0xFFFFFFu) == ARENA_LOW24) {
                return 1;
            }
            VirtualFree(Arena, 0, MEM_RELEASE);
            Arena = NULL;
        }
    }
    fprintf(stderr, "cannot reserve the game arena (low 24 bits at 0x%X)\n", ARENA_LOW24);
    return 0;
}

void *Plat_Ps1ToHost(u32 ps1)
{
    if (ps1 >= RAM_PS1_BASE && ps1 < RAM_PS1_END) {
        return Arena + (ps1 - RAM_PS1_BASE);
    }
    return NULL;
}

u32 Plat_HeapTop(void)
{
    return (u32)(size_t)(Arena + (HEAP_PS1_TOP - RAM_PS1_BASE));
}

/* The overlay areas in the EXE's data are PS1 addresses: make them arena pointers. */
void Plat_TranslateOverlayTable(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        void *p = Plat_Ps1ToHost(OverlayAddressTable[i]);

        if (p != NULL) {
            OverlayAddressTable[i] = (u32)(size_t)p;
        }
    }
}

/* 24 bit link of an ordering table / packet tag -> pointer. */
u32 *Plat_ResolveTag(u32 tag)
{
    u32 a = tag & 0x00FFFFFFu;

    if (a >= ARENA_LOW24 && a < ARENA_LOW24 + ArenaSize) {
        return (u32 *)(Arena + (a - ARENA_LOW24));
    }
    return (u32 *)(size_t)a;   /* an object of the program image (below 16 MB) */
}

int Plat_InArena(const void *p)
{
    return (const u8 *)p >= Arena && (const u8 *)p < Arena + ArenaSize;
}
