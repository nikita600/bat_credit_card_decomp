/* plat_host.h: helpers of the PC backend itself (not used by game code). */
#ifndef PLAT_HOST_H
#define PLAT_HOST_H
#include "types.h"

void Plat_PostEvent(unsigned desc, int spec);   /* a host layer completed a request: the matching enabled events become ready (TestEvent) */
void Plat_Unimplemented(const char *name);   /* logs the first call of an SDK function that has no host implementation yet */

int Plat_RamInit(void);                      /* reserves the arena (platform/pc/src/runtime/ram.c) */
void *Plat_Ps1ToHost(u32 ps1);               /* PS1 address inside the arena -> host pointer, else NULL */
void Plat_TranslateOverlayTable(void);       /* OverlayAddressTable words -> arena pointers */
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
void Plat_OverlayAssetLoaded(struct AssetEntry *e, u32 buf);   /* after OVERLAY4/5/6 was read into buf: variables, address words, function table */
void Plat_OverlayLoaded(struct OverlayDesc *d);   /* after an overlay file was read: variables, address words, init / exit */
#endif

#endif
