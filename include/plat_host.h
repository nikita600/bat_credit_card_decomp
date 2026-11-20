/* plat_host.h: helpers of the PC backend itself (not used by game code). */
#ifndef PLAT_HOST_H
#define PLAT_HOST_H
#include "types.h"

void Plat_Unimplemented(const char *name);   /* logs the first call of an SDK function that has no host implementation yet */

int Plat_RamInit(void);                      /* reserves the arena (platform/pc/ram.c) */
void *Plat_Ps1ToHost(u32 ps1);               /* PS1 address inside the P32_GET(arena -> host) pointer, else NULL */
void Plat_TranslateOverlayTable(void);       /* OverlayAddressTable words -> arena pointers */
u32 *Plat_ResolveTag(u32 tag);               /* 24 bit packet link -> pointer */
int Plat_InArena(const void *p);

#ifdef PLATFORM_PC
struct OverlayDesc;
struct AssetEntry;
void Plat_OverlayAssetLoaded(struct AssetEntry *e, u32 buf);   /* after OVERLAY4/5/6 was read into buf: variables, address words, function table */
void Plat_OverlayLoaded(struct OverlayDesc *d);   /* after an overlay file was read: variables, address words, init / exit */
#endif

#endif
