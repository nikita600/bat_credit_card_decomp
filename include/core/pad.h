/* Functions defined in src/reimpl/core/pad.c. */
#ifndef CORE_PAD_H
#define CORE_PAD_H

#include "game.h"

GVAR(u16, StickDpadBits1);
GVAR(const char *, PadLayoutTable, [9]);         /* indexed by a signed halfword */
GVAR(u8, RawPadBuffers, []);                  /* two raw pad buffers of 0x22 bytes */
GVAR(u32, PadRecordCapacities, []);                 /* [0]: its capacity */
GVAR(u16, DefaultButtonMasks, []);                 /* default button masks */
GVAR(u16, StickDpadDirty);
GVAR(u16, PadPortsInitialised);

/* The original key tables index the selected layout followed by the default layout. */
static inline u16 PadMaskBySlot(const PadPort *port, unsigned slot)
{
    return slot < BTN_COUNT ? port->maskA[slot] : port->maskB[slot - BTN_COUNT];
}

int IsKnownPadType(int a);
void InitPadPorts(const PadScript *script);
void PollPadPorts(void);
void UpdatePadPorts(void);
void ReadPadsAndRunScripts(void);

#endif
