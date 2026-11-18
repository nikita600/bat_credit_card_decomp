/* Functions defined in src/reimpl/overlay2/clues.c. */
#ifndef OVERLAY2_CLUES_H
#define OVERLAY2_CLUES_H

#include "ovl2.h"

void EmptyOvl2Function(void);
u16 ChangeEventCounter(u32 id, int a, int b);
u16 ChangeEventRecordCounter(EventRecord *r, int dir);
int CluesHandler(u32 key, const u8 *sub);
void ReloadClueData(u32 level);

#endif
