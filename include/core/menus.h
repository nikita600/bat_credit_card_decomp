/* Functions defined in src/reimpl/core/menus.c. */
#ifndef CORE_MENUS_H
#define CORE_MENUS_H

#include "game.h"

GVAR(const u16, ButtonMaskSlotTable, []);   /* button index -> mask slot */

void EmptyMenuFunc(void);
void RunMenuInput(u32 menu);

#endif
