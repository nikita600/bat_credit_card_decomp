/* Functions defined in src/reimpl/core/pad.c. */
#ifndef CORE_PAD_H
#define CORE_PAD_H

#include "game.h"

GVAR(u16, StickDpadBits1);
GVAR(u32, PadLayoutTable, []);         /* indexed by a signed halfword */
GVAR(u8, RawPadBuffers, []);                  /* two raw pad buffers of 0x22 bytes */
GVAR(u32, PadRecordCapacities, []);                 /* [0]: its capacity */
GVAR(u16, DefaultButtonMasks, []);                 /* default button masks */
GVAR(u16, StickDpadDirty);
GVAR(u16, PadPortsInitialised);

int IsKnownPadType(int a);
void PollPadPorts(void);
void UpdatePadPorts(void);
void ReadPadsAndRunScripts(void);

#endif
