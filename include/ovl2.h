#ifndef OVL2_H
#define OVL2_H
/* Data, types and prototypes of OVERLAY2 (the game itself: player, enemies, cameras, vehicle, clues, ...); all of its data
 * lies outside the gp window. */
#include "game.h"

/* Static description of an actor kind (0x60 bytes, table D_800CF4E8); only the fields used so far. */
typedef struct ActorDef {
    u16 f00;                     /* 0x00: copied to Actor.f42 */
    u16 pad02;
    u16 f04;                     /* 0x04: flag bits OR-ed into Actor.f3E */
    u8 pad06[0x10 - 0x06];
    const void *f10;             /* 0x10: handed to func_800433EC */
    u8 pad14[0x1C - 0x14];
    u8 b1C, b1D, b1E;            /* 0x1C: three values (colour?) restored into 0x1F.. at set-up */
    u8 b1F, b20, b21;            /* 0x1F */
    u8 pad22[0x26 - 0x22];
    u8 b26;                      /* 0x26: at most 100 */
    u8 pad27[0x60 - 0x27];
} ActorDef;
extern ActorDef D_800CF4E8[] FAR_DATA;

/* An object that moves on the map (the player, enemies, ...). Only the fields used so far. */
typedef struct Actor {
    s32 x, y, z;                 /* 0x00: position (bits 15.. = map cell, bits 9..14 = block inside it) */
    u8 pad0C[4];
    s16 f10, f12, f14;           /* 0x10 */
    u16 pad16;
    s16 f18, f1A, f1C;           /* 0x18 */
    u16 pad1E;
    s16 f20, f22, f24;           /* 0x20 */
    u16 pad26;
    s16 cell;                    /* 0x28: map cell index of `map`, -1 = none */
    u16 pad2A;
    MapObj *map;                 /* 0x2C: world object of the cell the actor stands in, NULL = none */
    u8 *tile;                    /* 0x30: 8 byte record of the map block under the actor */
    s16 f34, f36, f38;           /* 0x34 */
    s16 f3A;
    s16 f3C;                     /* 0x3C */
    u16 f3E;                     /* 0x3E: flags */
    u8 pad40[2];
    u16 f42;                     /* 0x42 */
    u8 pad44[0x58 - 0x44];
    u32 f58;                     /* 0x58: flag bits */
    u8 b5C, b5D, b5E, b5F;       /* 0x5C */
    u32 f60;                     /* 0x60 */
    ActorDef *def;               /* 0x64 */
    u16 *f68;                    /* 0x68: halfword of flags, bit 4 is cleared at reset */
    u8 pad6C[0x8C - 0x6C];
    s16 f8C;                     /* 0x8C */
    s16 f8E;                     /* 0x8E: 0x7530 at reset */
    s16 f90;                     /* 0x90 */
    s16 f92;                     /* 0x92 */
} Actor;

/* Request / result blocks of MoveActorSimpleNonRotNonCollide (0x24 and 0x18 bytes). */
typedef struct MoveReq {
    s32 f00, f04;
    s32 f08;                     /* 0x200 */
    s32 f0C;                     /* ONE * 16 */
    s16 f10, f12, f14;
    u16 pad16;
    s32 f18;
    void *f1C;
    s32 f20;
} MoveReq;
typedef struct MoveOut {
    u16 h0;
    u16 pad2;
    s32 f04, f08, f0C, f10, f14;
} MoveOut;

extern u32 D_800D2688 FAR_DATA;          /* frame state saved by func_8008FEA4 (func_8004F854) */
extern s32 D_800D2690 FAR_DATA;          /* cache of func_8009053C: block of the last lookup (x, z) */
extern s32 D_800D2694 FAR_DATA;
extern u8 *D_800D2698 FAR_DATA;          /* cached result */
extern u16 D_800D26F4 FAR_DATA;
extern u16 D_800D26FC FAR_DATA;
extern s16 D_8008D088[] FAR_DATA;        /* initial value of the local offset triple of func_80091E60 */
extern const u8 D_8008D058[] FAR_DATA;

void func_8002DBF0(void);
void func_80050558(void);
void func_800433EC(const void *a);
void func_8002E73C(Vec3 *v);
u16 MoveActorSimpleNonRotNonCollide(MoveReq *req, Actor *a, MoveOut *out);
void func_80090448(Actor *a);
/* func_80033B94 ignores its 2nd / 3rd argument, but this overlay passes them (same function, 3 argument prototype). */
int MsgOffset3(const u8 *msg, int x, int z) __asm__("func_80033B94");
struct ModelEntry *Models_GetEntry(int id);

#endif
