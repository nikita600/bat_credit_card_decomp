/* data_types.h: small types and sizes of game variables that used to be defined inside single .c files.
 * They are needed wherever the variable is declared or defined (src/data/layout_main.c), so they live in a header. */
#ifndef DATA_TYPES_H
#define DATA_TYPES_H
#include "types.h"

#define CON_LINES 64
#define CON_LINE_SIZE 60

/* ---- debug console ---- */
typedef u32 (*ConCharFn)(u32 col, u32 ch);              /* puts a character into the current line */
P32_DEFINE_F(ConCharFn);

typedef void (*ConOutFn)(int cmd, u32 arg, void *line); /* output hook: 8 = write a line, args follow */
P32_DEFINE_F(ConOutFn);

typedef void (*HaltHookFn)(void);
P32_DEFINE_F(HaltHookFn);

typedef void (*PauseHookFn)(void);
P32_DEFINE_F(PauseHookFn);

/* ---- render ---- */
typedef u32 (*SubdivFn)(u8 *prim, u32 *ot, u32 level);
P32_DEFINE_F(SubdivFn);

/* ---- font windows (font.c, textures.c) ---- */
typedef struct FontWin {
    P32(u8) font;
    u16 unk4;
    u8 first;                    /* first character the font covers */
    u8 range;                    /* width of the first glyph, set together with the font */
    u8 r;
    u8 g;
    u8 b;
    u8 pad0B;
} FontWin;

/* ---- sound voices (menus.c, sfx.c, spu.c) ---- */
typedef struct VoiceSlot {
    u16 timeLeft;                /* 0x00: ticks left, 0 = free, 0xFFFF = endless */
    u16 prio;                    /* 0x02 */
    u16 sound;                   /* 0x04: index into SoundBankEntries */
    u16 gen;                     /* 0x06: generation of the handle */
    u16 vol;                     /* 0x08 */
    u16 pitch;                   /* 0x0A */
} VoiceSlot;

/* ---- file slot pools (slots.c); FileSlot comes from game.h, which includes this header after defining it ---- */
typedef struct SlotPool {
    P32(struct_FileSlot) free;              /* free slots of this size */
    u32 size;                    /* data block size of the slots, 0 = not in use; [0] is always 0, [1] is the default */
} SlotPool;

#endif
