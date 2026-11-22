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

/* ---- pad input ---- */
/* One controller port (0xE4 bytes, two of them at 0x80082AB0). */
typedef struct PadPort {
    u32 state;                   /* 0x00: 0 = none, 1 = unsupported pad, 2 = after init, 3 = replay, 4 = recording */
    s16 type;                    /* 0x04: pad type (high nibble of the id byte), 0xFF = none */
    u16 flags;                     /* 0x06: 0x40 */
    u16 missing;                 /* 0x08: frames without a pad */
    u16 repeat;                  /* 0x0A: remaining repeats of the current recorded entry */
    u16 recLast;                 /* 0x0C: last recorded buttons, 0xFFFF = none */
    u16 recIndex;                /* 0x0E */
    u32 script;
    struct {
        u16 value;
        u8 state;
        u8 count;
    } slots[30];    /* 0x14: script slots: current command, state, repeat counter */
    u16 scriptArg;
    u16 timeout;
    u16 buttons;                 /* 0x90: raw buttons (active low) */
    u16 newPressLow;
    u16 newReleaseLow;
    u16 prev;                    /* 0x96 */
    u16 pressed;                 /* 0x98 */
    u16 released;                /* 0x9A */
    u16 held;                    /* 0x9C: frames since the last release */
    u8 stick[4];                 /* 0x9E */
    u16 pad0A2;
    u16 maskA[16];               /* 0xA4 */
    u16 maskB[16];               /* 0xC4 */
} PadPort;

typedef char PadPort_size_check[sizeof(PadPort) == 0xE4 ? 1 : -1];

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

GVAR(P32(struct_PadRec), PadRecordBuffers, []);             /* [0]: recorded input */

#endif
