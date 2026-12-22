/* PC backend: the memory the game manages itself, as host buffers, no fixed addresses (docs/pc_port/native_plan.md, N4).
 *
 * - OverlayLoadArea: the 64 KB map cell table (the PS1 used the same RAM as load buffers of OVERLAY4/5/6): a plain array.
 * - The game heap is made of ordinary allocations (src/reimpl/core/memory.c), overlay files are read into temporary buffers.
 * - Packet arena: ordering tables link packets with 24 bit tags, so everything a packet can live in must have an unambiguous low 24 bits.
 *   The ordering tables and primitive buffers (AllocOrderingTable) come from this small arena, which is placed where its low 24 bits
 *   lie outside the program image; Plat_ResolveTag turns a tag into a pointer. It goes away with the renderer interface (N5).
 * No game.h here (windows.h). */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "types.h"
#include "plat_host.h"

#define PACKET_ARENA_SIZE 0x100000u   /* two display buffers of two lists each need about 0x2B000 bytes */
#define PACKET_BLOCKS 16
#define ARENA_DEFAULT_TAG_BASE 0xC00000u
#define TAG_SPACE_SIZE 0x1000000u
#define TAG_MASK (TAG_SPACE_SIZE - 1)

#define GDECL(M) extern const StateGuard StateGuards_##M[]; extern const int StateGuardCount_##M;

u8 OverlayLoadArea[0x10000] __attribute__((aligned(16)));

static u8 *Arena;
static u32 ArenaSize;
static u32 ArenaTagBase;
static struct { u32 start; u32 size; } PacketBlocks[PACKET_BLOCKS];   /* used ranges (offsets into the arena), unsorted */

int Plat_RamInit(void)
{
    uptr image = (uptr)GetModuleHandleA(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    const IMAGE_NT_HEADERS *pe = (const IMAGE_NT_HEADERS *)(image + dos->e_lfanew);
    uptr imageEnd = image + pe->OptionalHeader.SizeOfImage;
    SYSTEM_INFO info;
    u32 alignment;
    u32 n;

    GetSystemInfo(&info);
    alignment = info.dwAllocationGranularity;
    ArenaSize = PACKET_ARENA_SIZE;
    ArenaTagBase = ARENA_DEFAULT_TAG_BASE;
    if (imageEnd >= TAG_SPACE_SIZE) {
        fprintf(stderr, "the game image does not fit in the 24-bit ordering table range\n");
        return 0;
    }
    if (imageEnd > ArenaTagBase) {
        ArenaTagBase = ((u32)imageEnd + alignment - 1) & ~(alignment - 1);
    }
    if (ArenaTagBase + ArenaSize >= TAG_SPACE_SIZE) {
        /* Guard pages can fill the range above the image. Keep tag zero out of the arena. */
        if (image < ArenaSize + alignment) {
            fprintf(stderr, "the arena does not fit beside the game image in the 24-bit ordering table range\n");
            return 0;
        }
        ArenaTagBase = ((u32)image - ArenaSize) & ~(alignment - 1);
    }
    for (n = 1; n < 0x7E; n++) {
        uptr hint = (n << 24) | ArenaTagBase;

        Arena = VirtualAlloc((void *)hint, ArenaSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (Arena != NULL) {
            if ((uptr)Arena == hint && hint <= UINT32_MAX - ArenaSize) {
                return 1;
            }
            VirtualFree(Arena, 0, MEM_RELEASE);
            Arena = NULL;
        }
    }
    fprintf(stderr, "cannot reserve the game arena (low 24 bits at 0x%X)\n", ArenaTagBase);
    return 0;
}

/* First fit in the packet arena (16 byte aligned). NULL when it is full. */
void *Plat_PacketAlloc(u32 size)
{
    u32 start = 0;
    int i;
    int again;

    size = (size + 15) & ~15u;
    do {
        again = 0;
        for (i = 0; i < PACKET_BLOCKS; i++) {
            if (PacketBlocks[i].size != 0 && start < PacketBlocks[i].start + PacketBlocks[i].size && PacketBlocks[i].start < start + size) {
                start = PacketBlocks[i].start + PacketBlocks[i].size;
                again = 1;
            }
        }
    } while (again);
    if (start + size > ArenaSize) {
        return NULL;
    }
    for (i = 0; i < PACKET_BLOCKS; i++) {
        if (PacketBlocks[i].size == 0) {
            PacketBlocks[i].start = start;
            PacketBlocks[i].size = size;
            return Arena + start;
        }
    }
    return NULL;
}

void Plat_PacketFree(void *p)
{
    int i;

    for (i = 0; i < PACKET_BLOCKS; i++) {
        if (PacketBlocks[i].size != 0 && Arena + PacketBlocks[i].start == (u8 *)p) {
            PacketBlocks[i].size = 0;
            return;
        }
    }
}

void *Plat_HeapAlloc(unsigned size)
{
    return malloc(size);
}

void Plat_HeapFree(void *p)
{
    free(p);
}

/* A misuse of the game heap (see FreeMemory): the first reports are printed with the code address of the caller. */
void Plat_HeapError(const char *what, const void *data, const void *caller)
{
    static int Reported;

    if (Reported++ < 40) {
        fprintf(stderr, "[heap] %s: %p (called from %p)\n", what, data, caller);
    }
}

/* 24 bit link of an ordering table / packet tag -> pointer. */
u32 *Plat_ResolveTag(u32 tag)
{
    u32 a = tag & TAG_MASK;

    if (a >= ArenaTagBase && a - ArenaTagBase < ArenaSize) {
        return (u32 *)(Arena + (a - ArenaTagBase));
    }
    return (u32 *)(size_t)a;   /* an object of the program image (below 16 MB) */
}

int Plat_InArena(const void *p)
{
    return (const u8 *)p >= Arena && (const u8 *)p < Arena + ArenaSize;
}

int Plat_IsReadable(const void *p)
{
    MEMORY_BASIC_INFORMATION info;

    return VirtualQuery(p, &info, sizeof(info)) != 0 && info.State == MEM_COMMIT &&
           (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) == 0;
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
            fprintf(f, "%s %s 0x%" PRIXPTR "\n", name, er->ExceptionInformation[0] == 0 ? "read" : "write", (uptr)er->ExceptionAddress);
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
