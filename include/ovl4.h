/* ovl4.h: types and data of the Nostalgia mini game (OVERLAY4). */
#ifndef OVL4_H
#define OVL4_H
#include "game.h"

typedef struct NostObj {
    s32 x;                       /* 0x00 */
    s32 y;                       /* 0x04 */
    u8 pad08[0x10];
    s16 vx;                      /* 0x18 */
    s16 vy;                      /* 0x1A */
    u8 pad1C[0x20];
    s32 a;                       /* 0x3C: star red / animation frame / countdown, per object */
    s32 b;                       /* 0x40: star green / frame timer / fire counter */
    s32 c;                       /* 0x44: star blue / base x / message index */
} NostObj;

struct NostSlot;
typedef int (*NostSlotFn)(struct NostSlot *);
P32_DEFINE_F(NostSlotFn);
typedef struct NostSlot {
    P32(struct_NostSlot) next;       /* 0x00 */
    P32(struct_NostSlot) prev;       /* 0x04 */
    P32F(NostSlotFn) callback;   /* 0x08 */
    u32 stack[9];                /* 0x0C: saved states */
    u16 sp;                      /* 0x30 */
    u16 state;                   /* 0x32 */
    u16 pad34;
    u16 flags;                   /* 0x36: low byte = object type */
    P32(struct_NostObj) obj;                /* 0x38 */
} NostSlot;

typedef struct NostList {        /* same layout as SlotList of text_8005030C.c */
    P32(struct_NostSlot) head;
    P32(struct_NostSlot) tail;
    P32(struct_NostSlot) cursor;            /* 0x08 */
    s32 count;
} NostList;

typedef struct NostGame {
    P32(struct_NostList) objects;           /* 0x00: player, enemies and bullets */
    P32(struct_NostList) stars;             /* 0x04 */
    u32 flags;                   /* 0x08: bit 0 = freeze (messages) */
    u32 frame;                   /* 0x0C */
    u32 spawnLock;               /* 0x10: no enemies are spawned while non-zero */
    u32 score;                   /* 0x14 */
    u32 shownScore;              /* 0x18 */
    s32 lives;                   /* 0x1C */
} NostGame;

GVAR_FAR(P32(struct_NostGame), NostalgiaGame);
GVAR(char, NostalgiaSourceName, []);
GVAR(char, OneUpFormat, []);
GVAR(char, HighScoreFormat, []);
GVAR(P32(cchar), StatusMessages, [3]);

#endif
