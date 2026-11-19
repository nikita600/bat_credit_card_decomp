#ifndef VARS_H
#define VARS_H

#include "types.h"

/* Indices into GlobalByteTable = the script variables Var(n) (256 bytes, part of the save slot at 0xE18). The engine
 * keeps its own state at fixed indices, so scripts can see it (see docs/file_formats/save_slot.md). */
typedef enum VarIndex {
    VAR_RANDOM0 = 0x00,
    VAR_RANDOM1 = 0x01,
    VAR_RANDOM2 = 0x02,
    VAR_RANDOM3 = 0x03,
    VAR_RANDOM4 = 0x04,
    VAR_RANDOM5 = 0x05,
    VAR_RANDOM6 = 0x06,
    VAR_RANDOM_SLOW = 0x07,
    VAR_FRAME_AND_3 = 0x0A,
    VAR_FRAME_AND_7 = 0x0B,
    VAR_FRAME_AND_F = 0x0C,
    VAR_FRAME_AND_1F = 0x0D,
    VAR_FRAME_AND_3F = 0x0E,
    VAR_FRAME_AND_7F = 0x0F,
    VAR_FRAME_COUNTER = 0x10,
    VAR_FRAME_DELTA = 0x11,
    VAR_SINE_FINE0 = 0x14,
    VAR_SINE_FINE1 = 0x15,
    VAR_SINE_FINE2 = 0x16,
    VAR_SINE_FINE3 = 0x17,
    VAR_SINE_WATER0 = 0x18,
    VAR_SINE_WATER1 = 0x19,
    VAR_SINE_WATER2 = 0x1A,
    VAR_SINE_WATER3 = 0x1B,
    VAR_TIMER_MINUTE0 = 0x1E,
    VAR_TIMER_MINUTE1 = 0x1F,
    VAR_TIMER_HALF0 = 0x20,
    VAR_TIMER_HALF1 = 0x21,
    VAR_MISSION_TIME = 0x22,
    VAR_DAY = 0x23,
    VAR_CLOCK_HOUR = 0x24,
    VAR_CLOCK_MINUTE = 0x25,
    VAR_CLOCK_SECOND = 0x26,
    VAR_CURRENT_LEVEL = 0x27,
    VAR_CHARACTER = 0x28,
    VAR_LEVEL_VAR0 = 0x50,
    VAR_LEVEL_VAR1 = 0x51,
    VAR_LEVEL_VAR2 = 0x52,
    VAR_LEVEL_VAR3 = 0x53,
    VAR_LEVEL_VAR4 = 0x54,
    VAR_LEVEL_VISITS = 0x55,
    VAR_MISSION_COUNTDOWN = 0x56,
    VAR_MISSION_LIMIT = 0x57,
    VAR_MISSIONS_FINISHED = 0x6E,
    VAR_SCANNER_USES = 0x7B,
} VarIndex;

extern u8 GlobalByteTable[] FAR_DATA;

#endif
