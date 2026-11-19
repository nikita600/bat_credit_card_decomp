/* plat_host.h: helpers of the PC backend itself (not used by game code). */
#ifndef PLAT_HOST_H
#define PLAT_HOST_H
#include "types.h"

void Plat_Unimplemented(const char *name);   /* logs the first call of an SDK function that has no host implementation yet */

#ifdef PLATFORM_PC
struct OverlayDesc;
struct AssetEntry;
void Plat_OverlayAssetLoaded(struct AssetEntry *e, u32 buf);   /* after OVERLAY4/5/6 was read into buf: variables, address words, function table */
void Plat_OverlayLoaded(struct OverlayDesc *d);   /* after an overlay file was read: variables, address words, init / exit */
#endif

#endif
