#ifndef PAD_TYPES_H
#define PAD_TYPES_H

#include "types.h"

/* Logical buttons: the index into PadPort.maskA / maskB (maskB keeps the default, maskA the player's layout, see
 * SelectPadLayout). The values of DefaultButtonMasks at this index are the hardware bits of the PSX pad. */
typedef enum PadBtn {
    BTN_R2 = 0,                  /* 0x0200 */
    BTN_L2,                      /* 0x0100 */
    BTN_R1,                      /* 0x0800 */
    BTN_L1,                      /* 0x0400 */
    BTN_TRIANGLE,                /* 0x1000 */
    BTN_CROSS,                   /* 0x4000 */
    BTN_SQUARE,                  /* 0x8000 */
    BTN_CIRCLE,                  /* 0x2000 */
    BTN_UP,                      /* 0x0010 */
    BTN_DOWN,                    /* 0x0040 */
    BTN_LEFT,                    /* 0x0080 */
    BTN_RIGHT,                   /* 0x0020 */
    BTN_SELECT,                  /* 0x0001 */
    BTN_START,                   /* 0x0008 */
    BTN_L3,                      /* 0x0002 */
    BTN_R3,                      /* 0x0004 */
    BTN_COUNT
} PadBtn;

/* One command in a button sequence. The interpreter can inspect the next command. */
typedef struct PadCmd {
    u8 kind;
    u8 count;
    u16 value;
    u16 mask;
} PadCmd;

/* A button sequence and the action it selects. A null command list ends the table. */
typedef struct PadScript {
    const PadCmd *cmds;
    u16 action;
} PadScript;

/* Controller state, including the progress of each active button sequence. */
typedef struct PadPort {
    u32 state;                   /* 0 = none, 1 = unsupported pad, 2 = ready, 3 = replay, 4 = recording */
    s16 type;                    /* High nibble of the ID byte, 0xFF = none. */
    u16 flags;
    u16 missing;                 /* Frames without a pad. */
    u16 repeat;                  /* Remaining repeats of the current recorded entry. */
    u16 recLast;                 /* Last recorded buttons, 0xFFFF = none. */
    u16 recIndex;
    const PadScript *script;
    struct {
        u16 value;
        u8 state;
        u8 count;
    } slots[30];
    u16 scriptArg;
    u16 timeout;
    u16 buttons;                 /* Raw buttons, active low. */
    u16 newPressLow;
    u16 newReleaseLow;
    u16 heldButtons;             /* Active-low buttons after replay or live input. */
    u16 pressed;
    u16 released;
    u16 held;                    /* Frames since the last release. */
    u8 stick[4];
#ifdef BAT_ORIGINAL_LAYOUT
    u16 pad0A2;
#endif
    u16 maskA[BTN_COUNT];
    u16 maskB[BTN_COUNT];
} PadPort;
ORIG_OFFSET(PadPort, maskA, 0xA4);
ORIG_SIZE(PadPort, 0xE4);

typedef struct PadRec {
    u16 value;
    u16 count;
} PadRec;

typedef struct PadOut {
    u16 buttons;
    u8 stick[4];
} PadOut;

/* The 34 byte buffer of a controller port as the BIOS fills it (buttons are active low). */
typedef struct PadRaw {
    u8 status;                   /* 0x00: 0xFF = no pad */
    u8 id;                       /* 0x01: pad type in the high nibble (4 = digital, 7 = analog) */
    u16 buttons;                 /* 0x02 */
    u8 stick[4];                 /* 0x04: right X, right Y, left X, left Y */
} PadRaw;

GVAR(PadPort, PadPorts, [2]);

GVAR(struct PadRec *, PadRecordBuffers, []);             /* [0]: recorded input */

#endif
