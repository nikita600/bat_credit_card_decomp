/* Functions defined in src/reimpl/core/pad.c. */
#ifndef CORE_PAD_H
#define CORE_PAD_H

#include "game.h"

int IsKnownPadType(int a);
void PollPadPorts(void);
void UpdatePadPorts(void);
void ReadPadsAndRunScripts(void);

#endif
