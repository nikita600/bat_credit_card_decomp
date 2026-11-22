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
#include <stdlib.h>
#include "types.h"
#include "plat_host.h"

#define RAM_PS1_BASE 0x8008CC90u   /* PS1 address of arena[0]: the first overlay area */
#define RAM_PS1_END  0x80200000u
#define HEAP_PS1_TOP 0x801FC000u   /* = HeapAreaEnd - HeapAreaStart with bit 31 in the EXE's data */
#define ARENA_LOW24  0xC00000u     /* the arena's low 24 bits start here (the program image ends well below) */

#define GDECL(M) extern const StateGuard StateGuards_##M[]; extern const int StateGuardCount_##M;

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

/* ---- debug flavour of the state objects (tools/codegen/gen_layout.py --guard): the page behind each object is unreadable, an overrun faults at once ---- */
typedef struct {
    void *page;
    const char *name;
} StateGuard;
GDECL(main) GDECL(ovl1) GDECL(ovl2) GDECL(ovl4) GDECL(ovl5) GDECL(ovl6)
static const StateGuard *const GuardTabs[] = { StateGuards_main, StateGuards_ovl1, StateGuards_ovl2, StateGuards_ovl4, StateGuards_ovl5, StateGuards_ovl6 };
static const int *const GuardCounts[] = { &StateGuardCount_main, &StateGuardCount_ovl1, &StateGuardCount_ovl2, &StateGuardCount_ovl4, &StateGuardCount_ovl5, &StateGuardCount_ovl6 };

/* A touched guard page is reported once (name, access, code address in build/guard.txt) and opened, so one run lists every overrun. */
static LONG CALLBACK GuardHandler(EXCEPTION_POINTERS *ep)
{
    EXCEPTION_RECORD *er = ep->ExceptionRecord;
    const char *name;

    if (er->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || er->NumberParameters < 2) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    name = Plat_GuardName((const void *)er->ExceptionInformation[1]);
    if (name == NULL) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    {
        DWORD old;
        FILE *f = fopen("build/guard.txt", "a");

        if (f != NULL) {
            fprintf(f, "%s %s 0x%lX\n", name, er->ExceptionInformation[0] == 0 ? "read" : "write", (unsigned long)(size_t)er->ExceptionAddress);
            fclose(f);
        }
        VirtualProtect((void *)((size_t)er->ExceptionInformation[1] & ~(size_t)0xFFF), 4096, PAGE_READWRITE, &old);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

void Plat_ProtectGuards(void)
{
    int m;
    int i;
    int n = 0;
    DWORD old;

    for (m = 0; m < 6; m++) {
        for (i = 0; i < *GuardCounts[m]; i++) {
            VirtualProtect(GuardTabs[m][i].page, 4096, PAGE_NOACCESS, &old);
            n++;
        }
    }
    if (n != 0) {
        if (getenv("BATMAN_GUARDLOG") != NULL) {
            AddVectoredExceptionHandler(1, GuardHandler);
        }
        fprintf(stderr, "[host] %d state objects have a guard page\n", n);
    }
}

/* Name of the state object whose guard page contains `addr` (an access past its end), else NULL. */
const char *Plat_GuardName(const void *addr)
{
    int m;
    int i;

    for (m = 0; m < 6; m++) {
        for (i = 0; i < *GuardCounts[m]; i++) {
            if ((const u8 *)addr >= (const u8 *)GuardTabs[m][i].page && (const u8 *)addr < (const u8 *)GuardTabs[m][i].page + 4096) {
                return GuardTabs[m][i].name;
            }
        }
    }
    return NULL;
}
