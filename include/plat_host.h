/* plat_host.h: helpers of the PC backend itself (not used by game code). */
#ifndef PLAT_HOST_H
#define PLAT_HOST_H
#include "types.h"

void Plat_PostEvent(unsigned desc, int spec);   /* a host layer completed a request: the matching enabled events become ready (TestEvent) */
void Plat_Unimplemented(const char *name);   /* logs the first call of an SDK function that has no host implementation yet */

int Plat_RamInit(void);                      /* reserves the arena (platform/pc/src/runtime/ram.c) */
void *Plat_PacketAlloc(unsigned size);       /* memory whose address a 24 bit ordering table tag can hold (N5 removes this) */
void Plat_PacketFree(void *p);
#define PLAT_OVERLAY_FILE_BYTES 0x80000u            /* the largest overlay file (OVERLAY2.OVL) is 0x48800 bytes */
void *Plat_HeapAlloc(unsigned size);         /* a block of the game heap / a temporary file buffer (ordinary host memory) */
void Plat_HeapFree(void *p);
void Plat_HeapError(const char *what, const void *data, const void *caller);   /* logs a heap misuse of the game */
u32 *Plat_ResolveTag(u32 tag);               /* 24 bit packet link -> pointer */
int Plat_InArena(const void *p);
int Plat_IsReadable(const void *p);
void Plat_ProtectGuards(void);                /* debug flavour of the state objects: unreadable page behind each */
const char *Plat_GuardName(const void *addr); /* the state object whose guard page contains addr */

#ifdef PLATFORM_PC
enum { FAST_FORWARD_MULTIPLIER = 3 };

struct OverlayDesc;

struct AssetEntry;

int Plat_BufferCombosEnabled(void);
int Plat_RhythmControlsEnabled(void);
void Plat_SetFastForward(int held);
int Plat_FastForwardActive(void);
int Plat_FastForwardHeld(void);
int Strmovie_IsActive(void);
int Plat_ReplaceFile(const char *source, const char *target);
int Plat_WriteCardSave(const char *path, const void *header, const void *info, const void *data, int size);
int Plat_OverlayAssetLoaded(struct AssetEntry *e, void *buf); /* Imports OVERLAY4/5/6, returns 0 on failure. */
void Plat_OverlayLoaded(struct OverlayDesc *d);   /* after an overlay file was read: variables, address words, init / exit */
#endif

#endif
