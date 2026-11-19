/* plat_host.h: helpers of the PC backend itself (not used by game code). */
#ifndef PLAT_HOST_H
#define PLAT_HOST_H
#include "types.h"

void Plat_Unimplemented(const char *name);   /* logs the first call of an SDK function that has no host implementation yet */

#endif
