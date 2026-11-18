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
    u8 b22, b23;                 /* 0x22: kept over the player set-up */
    s16 f24;                     /* 0x24 */
    u8 b26;                      /* 0x26: at most 100 */
    u8 b27;                      /* 0x27: kind of the character (0xE = ...) */
    u32 f28;                     /* 0x28: flag word (bit 0x80000 = D_800D291B) */
    u32 f2C, f30, f34;           /* 0x2C: flag word of the kind (bit 0x100 ...), 0x30 / 0x34: pair moved by func_8009321C */
    u8 pad38[0x60 - 0x38];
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
    u8 pad44[2];
    u16 f46;                     /* 0x46 */
    u8 pad48[4];
    u32 f4C;                     /* 0x4C */
    u8 pad50[0x58 - 0x50];
    u32 f58;                     /* 0x58: flag bits */
    u8 b5C, b5D, b5E, b5F;       /* 0x5C */
    u32 f60;                     /* 0x60 */
    ActorDef *def;               /* 0x64 */
    u16 *f68;                    /* 0x68: halfword of flags, bit 4 is cleared at reset */
    u8 pad6C[0x88 - 0x6C];
    u8 b88, b89;                 /* 0x88: cleared / 0xFF at reset */
    u8 pad8A[2];
    s16 f8C;                     /* 0x8C */
    s16 f8E;                     /* 0x8E: 0x7530 at reset */
    s16 f90;                     /* 0x90 */
    s16 f92;                     /* 0x92 */
    s16 f94;                     /* 0x94 */
} Actor;

/* Request / result blocks of MoveActorSimpleNonRotNonCollide (0x24 and 0x18 bytes). */
typedef struct MoveReq {
    s32 f00, f04;
    s32 f08;                     /* 0x200 */
    s32 f0C;                     /* ONE * 16 */
    s16 f10, f12, f14;
    u16 pad16;
    s32 f18;
    void *f1C;                   /* 0x1C: the owner (ignored when an obstacle is the same) */
    const u8 *f20;               /* 0x20: block record the mover itself stands on */
} MoveReq;
typedef struct MoveOut {
    u16 h0;
    u16 pad2;
    const u8 *f04;               /* 0x04: block record that stopped the move */
    void *f08;                   /* 0x08: obstacle (types 5, 6, 7, 10) */
    s32 f0C, f10, f14;           /* 0x0C: new position */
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

/* ---- ovl2_gamep1: game play handlers ---- */
extern char D_8008DF64[] FAR_DATA;       /* file name for asserts of the game play code */
extern u8 D_800D0F88[] FAR_DATA;         /* movie descriptors */
extern u8 D_800D0FAC[] FAR_DATA;
extern u8 D_800D103C[] FAR_DATA;
extern u16 D_800D2A98 FAR_DATA;
extern void *D_800D2A9C FAR_DATA, *D_800D2AA0 FAR_DATA, *D_800D2AA4 FAR_DATA;
extern void *D_800D2AAC FAR_DATA, *D_800D2AB0 FAR_DATA, *D_800D2AB4 FAR_DATA, *D_800D2AB8 FAR_DATA;
extern void *D_800D2ABC FAR_DATA, *D_800D2AC0 FAR_DATA;
extern u16 D_80069D8A FAR_DATA;
extern u8 D_800242E0[] FAR_DATA;
void func_800506E4(void *list);
int func_8004E544(void *entry, int w, int h);
void func_8003D49C(void);
void func_80041A7C(void);
void func_800418E4(void);
void func_80026FAC(void);
void func_80041510(void *cmd);
void func_8003141C(u32 level);
FileSlot *func_8002F190(void);
void func_800277A8(u16 which);
u16 func_80092BB8(FileCb cb, u32 arg);
void func_800A7290(void);
void func_800A25A8(void);
void func_800A2D10(u32 tick);
void func_800A4EF8(void);
int func_800A43C8(void);
extern u16 D_800D0F84 FAR_DATA;          /* id of the current level / scene */
void func_80098190(void *a, void *b, void *c, int d);
void func_800A3804(u32 a);
void func_800B1D28(int a);
void OVERLAY5_Clear(void);
void func_800CE91C(void);
void func_800C569C(void);
void func_80040100(void);
void func_8003D458(u16 a);
void func_8004B610(void);
void func_800508AC(void *list);
extern u16 D_80082B46[] FAR_DATA;        /* pad state words: [0] = this frame's held buttons, [0x1C] = mask */
extern u16 D_80082B48[] FAR_DATA;
extern u16 D_80082B7E FAR_DATA;
extern u16 D_80082B3C FAR_DATA;
extern u16 D_800D0F86 FAR_DATA;          /* pause countdown */
void func_8004209C(u32 a);
void func_800434B4(int a);
extern u8 D_8008DF80[] FAR_DATA, D_8008DF88[] FAR_DATA, D_8008DF90[] FAR_DATA, D_8008DF98[] FAR_DATA, D_8008DFA0[] FAR_DATA;
extern u8 D_8002ACA4[] FAR_DATA;
extern TexRecord D_800D10A8[] FAR_DATA, D_800D10C8[] FAR_DATA, D_800D10E8[] FAR_DATA;
int func_8004D9F4(u32 size);
void *func_80050690(void);
void func_80030AA4(void);
void func_8002C81C(void);
void func_800A33D4(void);
void PlayerHandler(void);
void VehicleHandler(void);
/* ---- level loading (func_800A4880) ---- */
extern u32 D_8007C724[] FAR_DATA;        /* map flags */
extern u16 D_80069E22 FAR_DATA;
int func_800A23E4(u32 level);
void func_800B3858(void);
void func_800376C4(int a);
void func_80032014(u32 a, u32 b, int c);
void func_8004CE78(int step);            /* progress marker of the load screen */
void func_80031098(u32 level);
void func_8003FF00(int id);
void func_800A35E4(u32 level);
void func_80030A10(void);
void func_800BEB7C(u32 level);
void func_800277A0(u32 level);
void func_800CA5D8(void);
void func_800B8F28(void);
void Asset_Load_Enemies(u32 level);
void func_800316B8(u32 level);
void GsSetNearClip_ovl2(u32 a);
void func_8009CA30(int a);
void func_80092E4C(u32 level, StartPos *pos);
void func_800AB3D0(u32 level);
int func_8009B978(void);
void func_800A73C8(void *a);
void func_800B5EFC(void);
void OVERLAY5_Run(u32 level);
void func_80026E80(u32 level);
void func_800CE8E4(void);
void func_8004CDCC(void);
/* The callee ignores or takes more arguments than its (older) prototype says; same functions, wider prototypes. */
void LoadScreenHandler3(u32 flags, u32 id, u32 level) __asm__("LoadScreenHandler");
void MAP_LevelDataBND_Setup32(u32 level) __asm__("MAP_LevelDataBND_Setup");
void CMAP_func1(u32 level) __asm__("CMAP_func");
void TextureHandler1(u32 level) __asm__("TextureHandler");
/* ---- frame (func_800A557C) ---- */
extern u32 D_80083FC8[] FAR_DATA;        /* profiling counters: pairs (time, total) of the frame sections */
extern u32 D_80083FD0 FAR_DATA, D_80083FD4 FAR_DATA, D_80083FD8 FAR_DATA, D_80083FDC FAR_DATA;
extern u32 D_80083FF0 FAR_DATA, D_80083FF4 FAR_DATA;
extern u32 D_80084000 FAR_DATA, D_80084004 FAR_DATA, D_80084008 FAR_DATA, D_8008400C FAR_DATA;
extern u32 D_80084010 FAR_DATA, D_80084014 FAR_DATA, D_80084018 FAR_DATA, D_8008401C FAR_DATA;
extern u32 D_8006A088 FAR_DATA;          /* the stack pointer saved while a section runs on the scratchpad stack */
extern u16 D_800D2A9A FAR_DATA;
extern u8 D_800D1108 FAR_DATA;
u32 SetSp(u32 sp);
Actor *GsGetWorkBase_ovl2(void);
void func_800A73E8(Actor *a);
void func_800A6BEC(void);
void func_800C1C10(void);
void func_800B5DAC(void);
void func_800B5E50(void);
void func_800A4334(void);
void func_800CEA8C(void);
void func_8002CEAC(int flag);
void func_80026DAC(s16 sel);
/* ---- main loop of the game (func_800A5B0C) ---- */
extern u8 D_80061C48[] FAR_DATA;         /* 5 byte records per scene index: start values, byte 3 = file index */
extern u8 D_80069D8C FAR_DATA;           /* scene index 0..11 */
extern u8 D_800D28B1 FAR_DATA;
extern u16 D_800D2136 FAR_DATA;
extern u32 D_800D0F80 FAR_DATA;          /* VSync mode of the main loop */
extern const char *D_80071E28 FAR_DATA;  /* text shown while the demo runs */
extern u16 D_80082B78 FAR_DATA;
extern u16 D_80082B8E FAR_DATA;
extern u32 D_80020000[] FAR_DATA;        /* word 0 of the render core: command counter */
void func_800A6D38(void);
void func_800A014C(void);
void func_800A69A0(void);
void func_800A6BBC(void);
void func_800A010C(void);
void func_8009FD84(void);
void func_800C0E30(void);
u32 func_8004B6DC(u32 mask, u32 wait);
void func_8004B61C(u32 mask);
void func_80027184(void);
int func_800502D8_3(AssetEntry *e, void *buf, u32 size) __asm__("func_800502D8");
extern u8 D_800D28A0[] FAR_DATA;
void func_8003D724(u32 a);
void func_8003D6AC(int index, u8 *font, u16 a, u8 first);
u32 func_8003D780(u32 a);
void func_8004B170(void);
void func_80043EF0(s16 idx, void *buf, u32 size);
void func_80043DE0(s16 idx, void *buf, u32 size);
void func_80043E9C(s16 idx);
void func_80043F78(s16 idx);
void *func_800C9730(void *pos, void *list, int a, u32 b);
int func_8008FF0C(MoveReq *req, const u8 *rec, MoveOut *out);
int func_80090994(int value);
extern const u8 D_8008D048[] FAR_DATA;
extern u16 D_80082B64 FAR_DATA, D_80082B66 FAR_DATA, D_80082B5E FAR_DATA;
extern u8 D_80082B51 FAR_DATA, D_80082B4F FAR_DATA;
extern void *D_800CF09C FAR_DATA;
void func_8002DF6C(const void *rot, const s16 *in, s16 *out);
u32 Debug_Info_ovl2(void *unused, Actor *a, const void *unused2);
u8 *func_8009053C(int x, int z);
int func_8009091C(MoveReq *req, const Actor *a, MoveOut *out);
u16 func_80090DE8(MoveReq *req, Actor *a, MoveOut *out, u32 flag);
void func_800925EC(Actor *a);
extern s32 D_800D26A0 FAR_DATA, D_800D26A4 FAR_DATA, D_800D26A8 FAR_DATA;     /* distance moved by func_800913C8 */
u32 func_800C8834(FileSlot *s);
u32 func_8009AFD8(void);
void func_800C17EC(Actor *a);
int func_800905CC(MoveReq *req, int x, int z, u32 dir, MoveOut *out);
int func_800906C4(MoveReq *req, int x, int z, u32 dir, MoveOut *out);
/* An object with a model pointer and three hit points (enemies, vehicles); only what the hit tests read. */
typedef struct HitObj {
    u8 pad00[0x34];
    const u8 *model;             /* 0x34: model data (halfword 0x1C = width, 0x1E = height) */
    u8 pad38[0x48 - 0x38];
    Vec3 pts[9];                 /* 0x48: nine points (stride 0x10); the last three (0xA8) are the hit points */
} HitObj;
FileSlot *func_80050740(void *cursor);
FileSlot *func_80050758(void *cursor);
int func_800C2E30(const Vec3 *pos);
int func_800C2DD0(const Vec3 *a, const Vec3 *b, Vec3 *out);
u32 func_800ACA60(const Vec3 *p, const Vec3 *pos, s32 *o1, s32 *o2, int *lim);
void func_800C8E50(FileSlot *target, FileSlot *src, int a, int b);
void func_8009AF20(void);
int func_80091500(HitObj *a, const Vec3 *b, void *unused, const Vec3 *c, int d, const Vec3 *pos, Vec3 *out);
int func_800916F8(FileSlot *slot);
void func_80091920(Vec3 *v, int len, int sub);
#define FLD32(p, off) (*(u32 *)((u8 *)(p) + (off)))
#define FLD16(p, off) (*(u16 *)((u8 *)(p) + (off)))
#define FLD8(p, off) (*(u8 *)((u8 *)(p) + (off)))
#define FLDP(p, off) (*(void **)((u8 *)(p) + (off)))
extern const u8 D_8008D03C[] FAR_DATA, D_8008D078[] FAR_DATA, D_8008D090[] FAR_DATA, D_8008D0A0[] FAR_DATA;
u16 Actor_MoveActor(MoveReq *req, Actor *a, MoveOut *out, u32 flag);
u16 Actor_MovePlayerActor(FileSlot *slot, Actor *a, void *p, MoveOut *out);
int func_80091A40(void *unused, const Vec3 *src, Vec3 *dst);
int func_80091AA8(const Vec3 *c, int d, const Vec3 *pos, Vec3 *out);
u32 func_800907BC(MoveReq *req, const Vec3 *from, Vec3 *to, const Vec3 *ref, MoveOut *out);
int func_8009100C(int v, Actor *a);
FileSlot *func_800CA34C(Actor *a, void *list, Vec3 *q);
FileSlot *func_800CA48C(Actor *a, Vec3 *q, FileSlot *owner);
u32 func_800C85B4(FileSlot *s);
u32 func_800C88F8(FileSlot *s);
int func_800C0F6C(void *p);
int func_800C2D54(const Vec3 *a, const void *obj, int c);
void func_800AA86C(void *p, Actor *a);
void func_80098F08(void);
void func_800B282C(void);
void ModelLists_Free(void);
void Player_Setup(void *scene, int mode);

/* ---- event / trigger records (text_800BED5C) ---- */
/* One event record (14 bytes, 200 in D_800D2FE0). flags: bits 3..5 = mode, bits 9..11 = kind, 0x1000 = fired, 0x2000 = armed,
 * 0x8000 = disabled. */
typedef struct EvRec {
    u16 flags;                   /* 0x00 */
    u8 b02;                      /* 0x02: sub type / selector */
    u8 b03;                      /* 0x03: selector (matched by the search functions) */
    u8 pad04;
    u8 group;                    /* 0x05: index into D_800D3AD0, 0xFF = none */
    u8 pad06[4];
    u8 b0A;                      /* 0x0A */
    u8 b0B;                      /* 0x0B: bit 7 set when fired */
    u8 b0C;                      /* 0x0C: 0xFF = no condition */
    u8 pad0D;
} EvRec;
/* A group of up to four events (12 bytes, 50 in D_800D3AD0). The low byte of an entry is the event id (0xFF = empty). */
typedef struct EvGroup {
    u16 f00;
    u16 ent[4];                  /* 0x02 */
    u16 flags;                   /* 0x0A: bits 0..2 = number of matches needed, 0x10 = skip, 0x20 = complete, 0x40 = done */
} EvGroup;
typedef struct EvPos { u8 x, y; u16 w; } EvPos;   /* 4 byte records of D_800D3D30 */
extern EvRec D_800D2FE0[] FAR_DATA;
extern EvGroup D_800D3AD0[] FAR_DATA;
extern EvPos D_800D3D30[] FAR_DATA;
extern u8 D_800D1B9C[] FAR_DATA, D_800D1BA0[] FAR_DATA, D_800D1B9F[] FAR_DATA;
extern u8 D_800D1B96 FAR_DATA, D_800D1B97 FAR_DATA, D_800D1B98 FAR_DATA, D_800D1B99 FAR_DATA, D_800D3DB0 FAR_DATA;
extern u8 D_800D291B FAR_DATA;
extern u16 D_800D1B94 FAR_DATA;
extern AssetEntry D_80061CD8 FAR_DATA;
u16 func_800BE754(EvRec *r, int dir);
extern char D_8008F4F8[] FAR_DATA;   /* source file name of the clue loader (assert strings) */
extern char D_8008F510[] FAR_DATA;   /* sprintf format of the clue sub file name */
int CluesHandler(u32 key, const u8 *sub);
u16 func_800BE5E0(u32 id);
u16 func_800BE61C(u32 id, int a, int b);
u16 func_800A286C(void);
u16 func_800A2930(u32 a, u16 *x, u16 *y);
void Core_CopyTo(void *dst, const void *src, u32 n);
EvRec *func_800BED5C(u16 id);
EvGroup *func_800BED90(u16 id);
void func_800BEDC4(u16 id, s16 *x, s16 *y);
u16 func_800BEE14(u16 id);
void func_800BEE44(void);
u16 func_800BEEF8(u16 id);
void func_800BEF94(u16 id);
u16 func_800BF044(u16 id);
u16 func_800BF0D4(u16 id);
u16 func_800BF16C(u16 id);
void func_800BF208(void);
u16 func_800BF328(const EvRec *rec, const u16 *arr, u16 *out);
void func_800BF410(const EvRec *rec);
u16 func_800BF4B0(const u16 *arr, u16 *out);
u16 func_800BF5FC(u16 *list, u16 max, u16 b03, s16 b02, u16 kind, u16 mode);
u16 func_800BF6F8(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 func_800BF734(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 func_800BF76C(u16 b03, u16 b02, u16 kind);
u16 func_800BF7F4(void);
u16 func_800BF8B8(void);
u16 func_800BF900(u16 kind, s16 b02);
u16 func_800BF954(void);
u16 func_800BF9D8(void);
u16 func_800BFAC8(u16 id);
u16 func_800BFB5C(s16 b02);
u16 func_800BFBB0(void);
u16 func_800BFBDC(void);
u16 func_800BFC08(void);
u16 func_800BFCEC(void);
void func_800BFD78(void *unused, u8 *obj);
void func_800BFEDC(void);
void func_800BFF28(u8 *dst);

/* ---- text_800C0530: info screen (cursor, hint text) and the path node graph ---- */
/* A hint record (54 bytes, table D_800D1BAC): a text index and two sprite entries. */
typedef struct HintRec {
    u16 f00;                     /* 0x00: text index into D_80071DB8, 0 = none */
    u8 pad02[0x16 - 0x02];
    struct HintEnt {
        u16 id;                  /* 0x16: sprite id, 0 = none */
        s16 x, y;                /* 0x18 */
        u16 w;                   /* 0x1C */
    } ent[2];
    u8 pad26[0x36 - 0x26];
} HintRec;
extern HintRec D_800D1BAC[] FAR_DATA;
/* A menu with a cursor (D_800D1DCC): only the cursor position and the picked entry are known. */
typedef struct MenuCursor {
    u8 pad00[0x1A];
    s16 x, y;                    /* 0x1A */
    u8 pad1E[4];
    s16 sel;                     /* 0x22: id of the entry under the cursor, 0xFF = none */
} MenuCursor;
extern MenuCursor D_800D1DCC FAR_DATA;
/* The table the loaded overlay-5 code returns (D_800D3DC0). */
typedef void (*Ovl5Fn00)(u16 level);
typedef void (*Ovl5Fn04)(void);
typedef void (*Ovl5Fn08)(void);
typedef u32 *(*Ovl5Fn0C)(void);
typedef void (*Ovl5Fn10)(int a);
typedef struct Ovl5Vtbl {
    Ovl5Fn00 run;                /* 0x00 */
    Ovl5Fn04 clear;              /* 0x04 */
    Ovl5Fn08 f08;                /* 0x08 */
    Ovl5Fn0C f0C;                /* 0x0C: returns the cell table handed to func_800328C0 */
    Ovl5Fn10 f10;                /* 0x10 */
} Ovl5Vtbl;
extern Ovl5Vtbl *D_800D3DC0 FAR_DATA;
extern AssetEntry D_80062304 FAR_DATA;
extern u8 D_800D1D1E[] FAR_DATA;
extern s16 D_800D1D16 FAR_DATA, D_800D1D18 FAR_DATA;
extern s16 D_800D275E FAR_DATA;
extern u32 D_8007C878 FAR_DATA, D_8007C87C FAR_DATA;
extern const char *D_80071DB8[] FAR_DATA;
extern const char *D_80071EA8 FAR_DATA, *D_80071EAC FAR_DATA, *D_80071EB0 FAR_DATA, *D_80071EB4 FAR_DATA;
extern const char D_8008F624[] FAR_DATA, D_8008F62C[] FAR_DATA, D_8008F634[] FAR_DATA, D_8008F63C[] FAR_DATA;
extern u16 D_80082B7A FAR_DATA, D_80082B76 FAR_DATA, D_80082B74 FAR_DATA;
extern u32 D_80083FF8 FAR_DATA, D_80083FFC FAR_DATA;
extern u8 D_800D3DE4 FAR_DATA, D_800D3DE5 FAR_DATA, D_800D3E04 FAR_DATA, D_800D2122 FAR_DATA;
extern void *D_800D3DE8[] FAR_DATA;
extern u32 D_800D3E08[] FAR_DATA;
extern FileSlot *D_800D2108 FAR_DATA;
extern void *D_800D210C FAR_DATA;
/* 12 byte record per kind of a map object (D_800D1FB8). */
typedef struct KindRec {
    u8 b00;
    u8 pad01[3];
    u32 w04;
    u32 w08;
} KindRec;
extern KindRec D_800D1FB8[] FAR_DATA;
/* A node of a path graph (16 bytes): four links to other nodes (0xFF = none), a mark byte and a visit counter. */
typedef struct PathNode {
    u8 pad00[0x0A];
    u8 link[4];                  /* 0x0A */
    u8 b0E;                      /* 0x0E: 0xFF = unused */
    u8 b0F;                      /* 0x0F: bit 7 = side, low bits = step number */
} PathNode;
typedef struct PathGraph {
    u8 pad00[2];
    s16 cell;             /* 0x02: index of the map cell of the graph (MapObj.f02) */
    u8 pad04[0x210 - 4];
    u16 count;                   /* 0x210: number of nodes */
    u8 pad212[0x244 - 0x212];
    PathNode *nodes;             /* 0x244 */
} PathGraph;
extern u32 D_800D1BA4 FAR_DATA;       /* saved ordering table pointer while a quad picture is drawn */
extern char D_8008F518[] FAR_DATA;    /* source file name of the picture drawer (assert strings) */
void func_800C007C(int a, int b, int c, int d);
void func_8003D748(u32 index, u8 r, u8 g, u8 b);
u32 func_8003ECA8(void *menu);
void Menus_Push(int unused, u32 menu);
u32 func_8002DDAC(AssetEntry *entry, u32 buffer);
void func_800321B0(int a);
void func_800A71E4(void);
int func_800C34E4(u32 index, PathGraph *g, PathGraph **outGraph, PathNode **outNode);
u32 func_800C26F0(void *obj);
u16 func_800C8604(FileSlot *s);
void func_800C0530(u16 id);
void func_800C0640(int unused, MenuCursor *c);
void func_800C075C(int unused, MenuCursor *c);
void func_800C0814(int unused, MenuCursor *c);
void func_800C0844(int a, u32 b);
void func_800C0894(int unused, MenuCursor *c);
void func_800C08C0(int unused, MenuCursor *c);
void func_800C08EC(int unused, MenuCursor *c);
void func_800C0918(int unused, MenuCursor *c);
void func_800C0944(void);
void func_800C0AB8(int a0, int a1, int a2, MenuCursor *c);
int func_800C0C80(int a, u32 b);
void func_800C0EC0(u8 v);
int func_800C0ED0(u16 a);
int func_800C0F28(void *obj);
void func_800C0F9C(PathGraph *g);
u16 func_800C0FEC(const void *g);
void func_800C1070(void *g);
void func_800C1110(PathGraph *g);
void func_800C1238(PathNode *n, u32 mask);
void func_800C126C(PathGraph *g, u32 start);
void func_800C13D4(PathGraph *g);
u32 func_800C1548(FileSlot *s);
FileSlot *func_800C15E8(void);
FileSlot *func_800C15F8(void);
void func_800C1608(FileSlot *s);
void func_800C1618(void *p);
int func_800C1628(void);
void func_800C166C(u32 limit, Actor *a);
void func_800C1798(Actor *a);
void func_800C18D8(u32 v);

/* ---- ovl2_cameras ---- */
extern char D_8008E4F0[] FAR_DATA;       /* file name for asserts of the camera code */
extern u32 D_800D2AD0 FAR_DATA;          /* request of the second camera slot */
int func_800A7FC0(FileSlot *slot);       /* camera state functions (not ported yet) */
int func_800A7918(FileSlot *slot);
void func_800A71F8(void *req, FileSlot *slot);
void func_800A7290(void);

/* ---- ovl2_text_800A6388: option / debug menu, saved settings, camera block ---- */
/* Camera block (request of the camera file slots, 0x8C bytes); only the fields used so far. */
typedef struct CamBlk {
    s32 x, y, z;                 /* 0x00 */
    u8 pad0C[4];
    u16 f10, f12, f14;           /* 0x10: rotation */
    u16 pad16;
    s16 f18, f1A, f1C;           /* 0x18 */
    u8 pad1E[0x28 - 0x1E];
    s16 f28, f2A;                /* 0x28: -1 at reset */
    s32 f2C, f30, f34;           /* 0x2C */
    const u8 *f38;               /* 0x38: record whose byte 4 holds three flags (0x80, 0x40, 0x20) */
    u16 f3C, f3E, f40;           /* 0x3C: second rotation */
    u16 pad42;
    s32 f44, f48, f4C;           /* 0x44 */
    u8 pad50[4];
    s32 f54, f58, f5C;           /* 0x54 */
    u32 f60;                     /* 0x60: flag bits */
    u32 f64;                     /* 0x64 */
    s16 f68, f6A, f6C;           /* 0x68 */
    s16 f6E, f70, f72;           /* 0x6E: rotation speed */
    u8 pad74[6];
    s16 f7A, f7C, f7E;           /* 0x7A */
    s16 f80, f82;                /* 0x80 */
    u16 f84;                     /* 0x84: 0x100 at reset */
    u16 f86, f88;                /* 0x86: current mode (0x40 at reset), 0x88: override (0 = none) */
} CamBlk;

typedef void (*PauseDrawFn)(u32 a, s32 b);
typedef s32 (*PauseInitFn)(void);
/* One line of the debug menu (0x1C bytes, table D_800D1220, 4 entries). */
typedef struct PauseEnt {
    u32 *obj;                    /* 0x00: pointer to the value shown */
    PauseDrawFn draw;            /* 0x04 */
    PauseInitFn init;            /* 0x08: called when cur differs from prev; returns the new value */
    s32 cur;                     /* 0x0C */
    s32 prev;                    /* 0x10 */
    s32 min, max;                /* 0x14, 0x18 */
} PauseEnt;
extern PauseEnt D_800D1220[] FAR_DATA;
extern s16 D_800D1118 FAR_DATA;          /* y of the line being drawn */
extern s16 D_800D1290 FAR_DATA, D_800D1292 FAR_DATA;
extern s16 D_800D110C FAR_DATA;
extern u8 D_800D1294[] FAR_DATA;         /* 0x11 enable flags of the menu pages */
extern const char *D_800D1158[] FAR_DATA;
extern u16 D_800D111C[] FAR_DATA;
extern u16 D_800D2ACA FAR_DATA, D_800D2ACC FAR_DATA, D_800D2AC8 FAR_DATA;
extern u32 D_800D12D4 FAR_DATA;
extern char *D_800D12DC FAR_DATA;        /* cursor of the number reader func_800A6BF4 */
extern u8 D_80069C9D[];                  /* character class table, bit 4 = digit */
extern u16 D_80082B84 FAR_DATA, D_80082B86 FAR_DATA, D_80082B88 FAR_DATA, D_80082B8A FAR_DATA;
extern u16 D_80082B7E FAR_DATA;
extern u16 D_80069D82;
extern char D_8008E328[] FAR_DATA, D_8008E330[] FAR_DATA, D_8008E33C[] FAR_DATA, D_8008E344[] FAR_DATA;
extern char D_8008E350[] FAR_DATA, D_8008E354[] FAR_DATA;
extern char D_8008E498[] FAR_DATA, D_8008E4E0[] FAR_DATA;
extern char D_8008E4AC[] FAR_DATA, D_8008E4B4[] FAR_DATA, D_8008E4BC[] FAR_DATA, D_8008E4C4[] FAR_DATA;
extern char D_8008E4CC[] FAR_DATA, D_8008E4D4[] FAR_DATA, D_8008E4D8[] FAR_DATA;
extern char D_8008E360[] FAR_DATA, D_8008E368[] FAR_DATA, D_8008E378[] FAR_DATA, D_8008E388[] FAR_DATA, D_8008E398[] FAR_DATA, D_8008E3A0[] FAR_DATA, D_8008E3AC[] FAR_DATA, D_8008E3BC[] FAR_DATA, D_8008E3C8[] FAR_DATA, D_8008E3D4[] FAR_DATA, D_8008E3E4[] FAR_DATA, D_8008E3F0[] FAR_DATA, D_8008E400[] FAR_DATA, D_8008E414[] FAR_DATA, D_8008E428[] FAR_DATA, D_8008E438[] FAR_DATA, D_8008E448[] FAR_DATA, D_8008E454[] FAR_DATA, D_8008E464[] FAR_DATA, D_8008E470[] FAR_DATA, D_8008E478[] FAR_DATA, D_8008E480[] FAR_DATA, D_8008E488[] FAR_DATA, D_8008E490[] FAR_DATA;
void func_80042F70(u16 volume);
void func_800401C4(u16 volume);
void func_80044484(u16 a);
void func_8003D4D8(u8 v);
u8 func_8003D4F0(void);
void func_8004D190(int a);
void func_8004D0F8(u32 count);
void func_8004DCE8(void);
int atol(const char *s);
void func_800A3A20(int a);
void func_800A6474(u8 *slot);
void func_800A64C4(const char *s);
void func_800A64F4(const char *s, int idx);
void func_800A6548(const char *s, int idx);
void func_800A66E4(void);
int func_800A6BF4(char *s);
void func_800A6DF8(void);

/* ---- ovl2_text_800A73C8: camera code ---- */
extern void *D_800D12E4 FAR_DATA;        /* the current camera block */
extern s32 D_800721E8[] FAR_DATA;        /* render camera position x, y, z */
extern char D_8008E50C[] FAR_DATA, D_8008E548[] FAR_DATA, D_8008E554[] FAR_DATA, D_8008E570[] FAR_DATA, D_8008E58C[] FAR_DATA;
extern u8 D_800D28B8 FAR_DATA;
void func_8002DFE4(const void *rot, const void *in, const void *pos, void *out);
int func_800A860C(s32 *pos);
void func_800A9E60(CamBlk *c);
void func_800A751C(s32 *out, CamBlk *c, Actor *a, const s32 *pos, u32 yawStep, int pitchStep, u16 set);
void func_800A75D8(CamBlk *c, Actor *a);
void func_800A7740(CamBlk *c, Actor *src, const u16 *rot, const void *m);
void func_800A7834(CamBlk *c, Actor *src, const u16 *rot, const void *m);
int func_800A78C0(int a, int b);
u16 func_800A7A94(CamBlk *c);
s16 func_800A7C84(CamBlk *c);
void func_800A7D5C(CamBlk *c, CamBlk *d);
u8 func_800A82CC(const u8 *rec, const Vec3 *pos);
u16 func_800A8330(const u8 *rec, const Vec3 *pos);
extern u16 D_800D12E0 FAR_DATA;          /* the camera mode that the game asked for (0x40 = automatic) */
extern s32 D_8006275C[] FAR_DATA;        /* zero vector */
s16 func_8002E3B4(const void *a, const void *b);
int func_8002DE2C(const void *a, const void *b);
int func_8002E080(const void *a, const void *b);
u8 *func_800C82C8(void);
void func_80041CDC(u8 *p);
void func_80041E74(const s32 *pos, int a, u8 *b, int c);
void func_80041DF8(const s32 *pos, int a, u8 *b);
int func_800A83B4(s32 *pos, s16 *v);
void func_800A877C(s32 *pos, int lo, int hi);
u16 func_800A886C(Actor *a, CamBlk *c);
void func_800A895C(Actor *a, s32 *pos, int n, const u16 *dir);
void func_800A8A4C(s32 *pos, Actor *a, const s32 *cur, CamBlk *c, u16 mode);
void func_800A9684(s32 *pos, u32 len, Actor *a, void *unused, CamBlk *c, u16 mode);
void func_800A9D98(s32 a);
int func_800A9DA8(CamBlk *c, int from, int to);
void func_800AA250(CamBlk *c, int mode);
void func_800AA2EC(CamBlk *c);
int func_800AA308(const u8 *rec, void *obj);
s16 func_800AA348(void);
void func_800AA3D0(int val, u8 *base, int cnt, int rows, int flag);
int func_800AA468(const u8 *rec, int x, int z);
int func_800AA4FC(const u8 *rec, int x, int z);
int func_800AA59C(FileSlot *slot);
extern char D_8008EA44[] FAR_DATA;
extern s32 D_8008EA04[] FAR_DATA;        /* platform speeds */
extern const u8 D_8008EA50[] FAR_DATA;   /* 7 byte rows of cumulative percentages */
extern const s16 D_8008EAB4[] FAR_DATA;  /* base angles of the direction codes */
extern const s32 D_8008EAC4[] FAR_DATA, D_8008EAD4[] FAR_DATA;
extern u32 D_800D12F0 FAR_DATA, D_800D12F4 FAR_DATA, D_800D12F8 FAR_DATA;
extern u16 D_800D12FC FAR_DATA, D_800D12E8 FAR_DATA;
extern s32 D_800D2AD8 FAR_DATA;
extern s16 D_800D2ADC FAR_DATA, D_800D2ADE FAR_DATA;
extern u8 D_800D2AE0 FAR_DATA, D_800D2AE1 FAR_DATA, D_800D2AE2 FAR_DATA;
extern const s16 D_800D2B44[] FAR_DATA;
extern u32 D_800D29B4 FAR_DATA;
extern u8 D_800D28FA FAR_DATA;
u32 ObjVisible(void *obj) __asm__("func_800B282C");
u8 func_8002E6AC(int a);
int func_8002DDE8(int dx, int dz);
FileSlot *func_800B2898(void *p);
void func_80041E4C(void *p);
void func_800B2F4C(void *p);
u32 func_80097EC8(void *a, void *b, void *c, int d);
FileSlot *func_800AC034(int kind, void *P, int mode, int x, int z, int yaw);
FileSlot *func_800AA9A8(u8 *L, int idx);
void func_800AABA4(u8 *L);
int func_800AAC24(const u8 *rec, void *obj);
int func_800AAC88(const u8 *rec, void *obj);
int func_800AACEC(const u8 *rec, void *obj);
int func_800AAD44(const u8 *rec, void *obj);
int func_800AADAC(const u8 *rec, void *obj);
int func_800AAE2C(int kind, const u8 *ent, FileSlot *plat, u8 *def);
int func_800AAEB4(const u8 *rec, void *obj);
int func_800AAFB8(const u8 *rec, void *obj);
int func_800AB088(const u8 *rec, void *obj);
void func_800AB150(void *a);
int func_800AB18C(int a, int b, int step);
int func_800AB1EC(int a, int b, int step);
void func_800AB214(Actor *a);
int func_800AB2C8(int row);
s16 func_800AB384(u8 *obj);
void func_800AB3A4(void);
int func_800AB75C(FileSlot *slot);
int func_800AB7E0(const s32 *a, const s32 *b);
void func_800AB814(u8 *who, u8 *obj, int kind, int unused, int arg5);
int func_800AB840(int i, int base);
s16 func_800AB850(int idx);
int func_800AB8BC(int d);
u32 func_800AB8FC(int kind, s32 *obj);
void func_800ABA94(int a, int b, u8 *obj, int t1, int t2, int unused);
u8 func_800ABBBC(void);
void func_800ABBCC(int a, int b, u8 *obj, u8 *pos, int w);
void func_800ABC50(int kind, int unused, u8 *obj, u8 *src, int w);
u8 func_800ABD58(void);
void func_800ABDB4(FileSlot *s);
int func_800ABDEC(FileSlot *slot, int stop);
int func_800ABF60(void);
void func_80090448_2(Actor *a, int b) __asm__("func_80090448");
int func_800B1D38(FileSlot *slot);
void func_800AEADC(void *a, void *b);
extern u8 D_800D2B28[] FAR_DATA;
extern u8 D_800D1300[] FAR_DATA;
extern char D_8008EAE4[] FAR_DATA;

/* ---- ovl2_vehicle: the vehicle (Batmobile / bike) state block; only the fields used so far ---- */
typedef struct VehSub {          /* the block behind Veh.f34 (dimensions of the vehicle?) */
    u8 pad00[0x1C];
    s16 f1C;                     /* 0x1C */
    u16 pad1E;
    s16 f20;                     /* 0x20 */
} VehSub;
typedef struct Veh {
    s32 x, y, z;                 /* 0x00: position */
    u8 pad0C[0x12 - 0x0C];
    s16 f12;                     /* 0x12 */
    u8 pad14[0x20 - 0x14];
    s16 f20;                     /* 0x20 */
    s16 f22;                     /* 0x22: vertical speed */
    s16 f24;                     /* 0x24 */
    u8 pad26[0x28 - 0x26];
    s16 f28;                     /* 0x28: map cell index */
    u16 pad2A;
    void *f2C;                   /* 0x2C: world object of the cell */
    const u8 *f30;               /* 0x30: map block record under the vehicle */
    VehSub *f34;                 /* 0x34 */
    s16 f38;                     /* 0x38: pitch */
    u16 pad3A;
    s16 f3C;                     /* 0x3C: roll */
    s16 f3E;                     /* 0x3E */
    u16 f40, f42, f44;           /* 0x40 */
    s16 f46;                     /* 0x46 */
    u8 pad48[0x4C - 0x48];
    u32 f4C;                     /* 0x4C */
    u8 pad50[0x54 - 0x50];
    s16 f54;                     /* 0x54 */
    s16 f56;                     /* 0x56 */
    u8 pad58[0xD8 - 0x58];
    u32 fD8;                     /* 0xD8: the other object last bumped into */
    s8 bDC;                      /* 0xDC: frame counter 0..5 */
    u8 bDD;                      /* 0xDD: kind (ObjVisible, speed tables) */
    s16 fDE;                     /* 0xDE */
    s32 fE0;                     /* 0xE0: lateral speed limit */
    u16 fE4;                     /* 0xE4 */
    s16 fE6;                     /* 0xE6 */
    s32 fE8;                     /* 0xE8 */
    u8 padEC[0xEE - 0xEC];
    s16 fEE;                     /* 0xEE */
    s16 fF0;                     /* 0xF0 */
    s16 fF2;                     /* 0xF2 */
    s16 fF4;                     /* 0xF4 */
    s16 fF6;                     /* 0xF6: hit points? */
    s32 fF8, fFC;                /* 0xF8: the two values for fE0 */
    s16 f100, f102;              /* 0x100: friction factors */
    u8 b104;                     /* 0x104: state */
    u8 b105;                     /* 0x105 */
    s16 f106;                    /* 0x106 */
    u8 b108;                     /* 0x108 */
    u8 b109, b10A;               /* 0x109 */
    u8 b10B;                     /* 0x10B: counter */
    s32 w10C, w110;              /* 0x10C: block coordinates of a target */
    u16 f114lo;                  /* 0x114: also read as a word (f114lo + f116) */
    u16 f116;                    /* 0x116: flag bits */
    u16 f118;                    /* 0x118 */
    s16 f11A;                    /* 0x11A: steering */
    u16 f11C;                    /* 0x11C */
    s16 f11E;                    /* 0x11E */
    u16 f120;                    /* 0x120 */
    u16 f122;                    /* 0x122 */
    s32 f124;                    /* 0x124: speed (ONE = 1.0) */
} Veh;
#define VEH_F114(v) (*(u32 *)&(v)->f114lo)
extern u32 D_800D12EC FAR_DATA;
extern u16 D_80010002[] FAR_DATA;        /* cell table words at 0x80010000, this is the upper halfword of word 0 */
extern u8 D_800D2B38[] FAR_DATA;

extern char D_8008EAF8[] FAR_DATA;        /* source file name of the vehicle code (assert strings) */
extern u8 D_8008EC94[] FAR_DATA;
extern const s16 D_8008EBB8[] FAR_DATA;  /* 8 bytes: an offset vector (3 halfwords) for func_800B1BFC */
extern u32 D_800D2DB0 FAR_DATA;          /* bit mask of the input directions seen by func_800AFFD8 */
int func_800B2C38(FileSlot *slot);
int func_800B292C(s32 *pos, s16 *aux, int mode);
u16 func_800B32D4(u32 code, s32 *pos, u32 flag);
u8 func_800B2EA8(u8 idx);
void func_800AF900(Veh *o, Veh *v);
void func_800B19B0(Veh *v);
void func_800B3018(void *obj);
int func_800C2E30_2(const void *a, const void *b) __asm__("func_800C2E30");
s16 func_80042508(void *obj, int kind);
void func_8004226C(const void *pos);
void func_80042294(const void *pos);
void func_800422BC(const void *pos);
void func_800425C0(void *obj);
void func_800B48AC(void *obj);
struct AnimRec;
s16 func_800A1F50(void *map, void *queue, int n, const void *pos, struct AnimRec *anim);
extern s16 D_800D2DA8 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
FileSlot *func_800B3094(FileSlot *slot, FileSlot **out);
void func_800ACC6C(FileSlot *slot, FileSlot *b);
s32 func_8002E7E0(Vec3 *v);
int func_800B1CD4(void *obj);
int SquareRoot0(int a);
void func_800CD2A8(void *a, void *b);
FileSlot *func_800CC980(void *a, int b);
int func_80098B18(FileSlot *slot);
void func_800CE958(void *dst, const void *src);
typedef struct SVec { s16 vx, vy, vz, pad; } SVec;     /* PsyQ SVECTOR */
extern u8 D_800D2AE8[] FAR_DATA;         /* 4 records of 16 bytes: the corner points of the vehicle */
extern s16 D_800D2DCC FAR_DATA;
void VectorNormalSS(const void *v0, void *v1);
int ratan2(int y, int x);
int func_800AF6BC(void *a, void *b, void *c, s16 *d, u16 e);
int func_800AF06C(u16 *flag, u8 *code, s32 *pos, s16 *vec, s16 *o1, s16 *o2);
s16 func_8002E3EC(int a, int b);
int catan(int v);
void func_800AE894(int mode, s32 *out, Veh *v, const s32 *base, int yaw);
int func_800AD8AC(int cell, int dir);
u8 func_800AD978(int cell, int row);
u8 func_8002E6E8(u32 index);
FileSlot *func_800BDDD4(Veh *v, int a, s32 *pos, int type);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void VectorNormal(Vec3 *v0, Vec3 *v1);
extern Vec3 D_800D134C FAR_DATA;         /* a constant direction vector (up?) */
typedef struct VehSpawn {                /* rows of D_800D1320 (4 bytes) */
    u16 kind;
    u8 mode;
    u8 pad3;
} VehSpawn;
extern VehSpawn D_800D1320[] FAR_DATA;
void func_800B1838(Veh *v, int a);

/* ---- ovl2_player: the player actor handler and the player slots ---- */
extern FileSlot *D_800D26C0[8] FAR_DATA;     /* player slots (0 = free) */
extern void *D_800D26B8 FAR_DATA;            /* buffer for the player files */
extern u8 D_800CFF44[] FAR_DATA;
extern char D_800CF500[] FAR_DATA;           /* 3 x 0x60 byte records, the first bytes of each are a file name */
extern u8 D_800D28C9 FAR_DATA, D_800D28CA FAR_DATA, D_800D28CB FAR_DATA;
extern u32 D_800D29A8[] FAR_DATA;            /* bit set */
extern const u8 D_8008D184[] FAR_DATA, D_8008D1A0[] FAR_DATA;
void SFX_AllocSpuMemory(u32 size);
u8 *func_8002747C(void);
void func_8002760C(u8 *a);
u32 func_800B38FC(Actor *a);
void func_800A0314(void);
int func_800C3688(void);
void func_8009291C(Actor *a);
void func_80092DBC(Actor *a, StartPos *pos);
u16 func_80092D70(void);
void func_80092FA8(Actor *player, int unused, Actor *a);
void func_800931B4(Actor *a);
void func_8009321C(int amount);

#define DEF8(def, off) (*(u8 *)((u8 *)(def) + (off)))
/* Pushes a word on the state stack of an Fsm. */
#define PUSHW(f, v) (*(u32 *)&(f)->stack[(f)->sp++] = (u32)(v))
/* A script record (0x20 bytes) of the player combo interpreter; the commands are the first 10 halfwords. */
typedef struct ScriptRec {
    u16 cmd[10];                 /* 0x00: commands, a first word of 0x600 ends the table */
    u16 *pc;                     /* 0x14: current command, NULL = not started */
    u16 *loop;                   /* 0x18: loop point */
    u16 wait;                    /* 0x1C: frames to wait */
    u16 pad1E;
} ScriptRec;
extern u8 D_800CFF74 FAR_DATA, D_800D26B0 FAR_DATA, D_800D26B1 FAR_DATA, D_800D26B2 FAR_DATA;
extern u8 D_800D291B FAR_DATA, D_800D292E FAR_DATA;
extern u8 D_800D28C6 FAR_DATA;
extern const u8 D_800CF0A8[] FAR_DATA;
extern u16 D_800629F4 FAR_DATA;
extern const u16 D_8008D158[] FAR_DATA;      /* pad button mask index by script key */
typedef void (*ScriptFn)(Actor *a, int b, int c);
extern ScriptFn D_800CF608[] FAR_DATA;   /* handlers of the script command 0x500 */
extern s32 D_800CFF04 FAR_DATA, D_800CFF08 FAR_DATA;
extern s16 D_800CFF00 FAR_DATA;
extern u16 D_80082B7A FAR_DATA;
void func_8004215C(const s32 *p, int b, int c, int d);
void func_80041E20(const s32 *p, int b);
void func_800932E4(Actor *a, Fsm *f, const s32 *p);
void func_800939DC(Actor *a);
void func_80093FF4(int mode);
void func_80094088(Actor *actor, int a1, int a2, ScriptRec *base);
void func_800B31FC(void);
u16 func_800B3FA8(void *obj);
void func_8009CA20(int a);
void func_8002786C(void);
FileSlot *func_800BDDD4_actor(Actor *b, Actor *a, void *pos, int kind) __asm__("func_800BDDD4");
int func_80027D7C(u8 *a, u32 id);
int func_80027DC4(u8 *a, u32 id, u32 speed);
int func_800279EC(u8 *a, u32 id, u32 speed);
void func_80042354(const void *pos);
int func_800C1E74(int a, int b, int c);
u32 func_800BD4EC(FileSlot *f);
u32 func_80092760(Actor *a);
void func_80096048(Actor *a);
void func_80096120(Actor *a);
void __builtin_delete_ovl2(Actor *a, Actor *b);
void func_800951B8(Actor *a, Actor *b);
void func_80094D6C(ActorDef *def);
void func_80095AC8(Actor *a, s16 *b, int c);
void func_80095B4C(Actor *a, s16 *b, int c);
void func_80095BCC(Actor *a, s16 *b, int c);
void func_80095554(Actor *a, s16 *b, int c);
void func_80027864(void);
extern u16 D_800D2FDA FAR_DATA, D_80082B4C FAR_DATA, D_80082B58 FAR_DATA, D_800CFF40 FAR_DATA;
extern u8 D_80082B4E FAR_DATA;
extern s32 D_800CFF38 FAR_DATA;

/* effect particle (0x2C bytes) of the player slide / landing dust */
typedef struct Particle {
    s16 x, y, z;                 /* 0x00: offset from the player */
    u8 pad06[0xA];
    s16 f10, f12;                /* 0x10 */
    u8 pad14[4];
    u8 r, g, b, pad1B;           /* 0x18 */
    s16 f1C, f1E, f20;           /* 0x1C */
    u8 pad22[6];
    u8 b28, b29;                 /* 0x28 */
    u16 flags;                   /* 0x2A: bit 2 = started */
} Particle;
typedef struct SlotList {
    FileSlot *head;              /* 0x00 */
    FileSlot *last;              /* 0x04 */
    FileSlot *cur;               /* 0x08: cursor of the walkers */
} SlotList;
extern s32 D_800CFEEC FAR_DATA, D_800CFEF0 FAR_DATA, D_800CFEF4 FAR_DATA, D_800CFEF8 FAR_DATA, D_800CFEFC FAR_DATA;
extern s32 D_800CFF0C FAR_DATA, D_800CFF10 FAR_DATA, D_800CFF14 FAR_DATA, D_800CFF18 FAR_DATA, D_800CFF1C FAR_DATA, D_800CFF20 FAR_DATA;
extern s32 D_800CFF24 FAR_DATA, D_800CFF28 FAR_DATA, D_800CFF2C FAR_DATA, D_800CFF30 FAR_DATA, D_800CFF3C FAR_DATA, D_800CFF78 FAR_DATA;
extern u16 D_800CF0A4[] FAR_DATA;
extern s16 D_800CFF7E FAR_DATA;
extern u8 D_800CFF7C FAR_DATA, D_800D26B3 FAR_DATA;
extern u16 D_800D26B4 FAR_DATA, D_800CFFE4 FAR_DATA, D_800CFFE6 FAR_DATA;
extern const s16 D_800CFFA4[] FAR_DATA, D_800CFFC8[] FAR_DATA, D_800CFF80[] FAR_DATA, D_800CFFD8[] FAR_DATA, D_800CFF94[] FAR_DATA;
extern const s16 D_800CFFE0[] FAR_DATA, D_800CFF88[] FAR_DATA, D_800CFFDC[] FAR_DATA;
extern const u8 D_800CFDCC[] FAR_DATA, D_800CFA4C[] FAR_DATA, D_800CFCEC[] FAR_DATA, D_800CF6CC[] FAR_DATA, D_800CF84C[] FAR_DATA;
extern u32 D_800CF2E0 FAR_DATA;
extern const u8 D_800CFB4C[] FAR_DATA;
extern const u8 D_8008D288[] FAR_DATA;
extern u16 D_80082B3C FAR_DATA, D_80082B66 FAR_DATA;
extern const u8 D_800D1110[] FAR_DATA;
extern u32 D_800D15B8 FAR_DATA;
void func_80095D44(Actor *a, Actor *b);
void func_80095F98(Actor *a);
void func_80096040(Actor *a);
void func_800961F8(Actor *a);
void func_80096230(Actor *a);
void func_80096268(Actor *a);
void func_800963B4(Actor *a);
void func_800963C0(Actor *a);
void func_800963CC(Actor *a);
void func_800963D8(Actor *a, Actor *b);
void func_800965E8(Actor *a, Actor *b);
void func_800966D8(Actor *a, Actor *b, int c);
void func_80096814(Actor *a);
void func_80096820(Actor *a);
void func_80096858(Actor *a);
void func_8009688C(Actor *a);
void func_800968BC(Actor *a);
void func_800968EC(Actor *a);
void func_8009691C(Actor *a);
void func_8009694C(Actor *a);
void func_80096960(void);
void func_80096980(void *unused1, void *unused2, Actor *a);
void func_80096BA0(FileSlot *slot, Actor *a, Actor *c);
void func_80096DA4(Fsm *slot, Actor *a);
u32 func_80097724(Particle *p);
void func_80097A58(Fsm *slot, Actor *a);
void func_800983C0(Actor *a, Actor *b, FileSlot *c);
void func_80098650(Actor *a);
u32 func_800988AC(Actor *a, int mode);
u32 func_800989A0(Actor *a, const s32 *b);
void func_800989F4(Actor *a, Actor *b);
u8 *func_80098E14(void);
void func_80098EB4(Actor *a);
void func_80098F08(void);
int func_80098F88(FileSlot *slot);
void func_8009B018(void);
void _SsVmDamperOff_ovl2(void);
void func_8009DAFC(Actor *a, FileSlot *slot, Actor *c);
FileSlot *func_800C9C24(Actor *a, FileSlot *slot, Actor *c);
void func_800C8644(Actor *a, Actor *b);
void func_800B1BFC(Actor *out, Actor *src);
void func_800B1B98(Veh *v);
void func_800C8A88(void);
void func_80040E6C(void);
u32 func_800376D0(void);
void func_800CDFCC(void *obj);
void *func_800CA710(Actor *a, void *list);
void func_800CB164(void *list, u32 (*fn)(Particle *));
void func_800CAAA8(Actor *a, void *tex, void *list);
FileSlot *func_800CDF24(void *obj, int a);
void func_8009B6D0(int a);
void func_8009B74C(int a, int b, int c, int d, int e, int f, int g, int h);
void func_800A9D98_3(s32 a, s16 *b, const void *c) __asm__("func_800A9D98");
void func_80027F4C(u8 *a);
void func_8009FDE4(void);
u16 func_8009B620(Actor *a);
void func_8009B460(int a);
int func_80027F9C(u8 *a);
int func_80027E2C(u8 *a, const u16 *list);
void func_80027898(u8 *a, s16 *out);
void func_80028E18(Fsm *f, Actor *a, Actor *b);
extern const u8 D_8008FDB4[] FAR_DATA;
int func_80092480(MoveOut *out, Actor *a, const Vec3 *ref, const Vec3 *pos);
int func_80099968(FileSlot *slot);
u32 func_80099C58(const u8 *cmd);
u32 func_80099E64(const u8 *cmd);
u32 func_80099E88(const u8 *cmd);
void func_80099F48(Actor *a, Actor *b, int dir);
u32 func_8009A034(const u8 *cmd);
u32 func_8009A0A8(const u8 *cmd);
u32 func_8009A120(const u8 *cmd);
u32 func_8009A144(const u8 *cmd);
u32 func_8009A17C(const u8 *cmd);
u32 func_8009A1A8(const u8 *cmd);
u32 Start_player_combo(const u8 *cmd);
u32 func_8009A31C(const u8 *cmd);
u16 func_8009A360(Actor *a);
void func_8009A45C(Actor *p, FileSlot *e, FileSlot *c, int unused, u16 x, u16 mode);
void func_8009A71C(Actor *a);
u32 func_8009A7F0(Fsm *slot, Actor *a, u32 kind);
void func_8009AC88(ActorDef *def, const u8 *src);
void func_8009AD7C(const ActorDef *def, u8 *dst);
void func_8009AEC8(u8 *base);
void func_8009AF20(void);
void func_8009AF68(Actor *a);
u32 func_8009AFD8(void);
u32 func_8009AFF8(void);
void func_8009B008(u32 v);
void func_8009B018(void);
void func_8009B030(void);
u32 func_8009B07C(u16 *anim, u32 id, u32 rate, u32 mode);
void func_8009B1DC(u32 id);
int func_8009B224(void);
void func_8009B2B4(int cmd);
void func_8009B460(int cmd);
void func_80027E24(u8 *a, const u16 *tab);
extern u16 D_800CF0A0 FAR_DATA, D_800CF0A2 FAR_DATA, D_800CF2EA FAR_DATA, D_800CF2EC FAR_DATA;
extern u8 D_800CF2E8 FAR_DATA;
extern u16 D_800D2700[] FAR_DATA, D_800D2710[] FAR_DATA, D_800D26E0[] FAR_DATA;
extern const u32 D_800CF28C[] FAR_DATA;
extern s16 D_80069E82 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
extern const u8 D_8008D310[] FAR_DATA, D_8008D384[] FAR_DATA, D_8008D390[] FAR_DATA;
void func_80032DDC(int type);
void func_80091E60(s16 *out, const Vec3 *pos);

#endif

/* ---- ovl2_enemies: enemies (list of scene objects, sorting, per kind tables) ---- */
extern char D_8008F664[] FAR_DATA;       /* source file name of the enemy code (assert strings) */
extern u8 *D_800D2114 FAR_DATA;          /* table of 210 byte records (one per level / kind), halfwords at 0x8C */
extern u16 D_800D1F70[] FAR_DATA;        /* default values of the halfwords at 0x8C of a D_800D2114 record */
void func_800C1914(u32 *arr, int from, int to, int count);
typedef s8 (*EnemyCmp)(u32 a, u32 b);
void func_800C1A7C(u32 *arr, u16 count, EnemyCmp cmp);
s8 func_800C1B78(FileSlot *a, FileSlot *b);
u32 func_800C1D30(u32 v);
void func_800C1D78(void *obj);
s16 func_800C1D9C(u8 a, u8 b);
int func_800C1E04(s32 *p);
u8 func_800C1F28(void *obj, s16 *out, u8 mode);
u8 func_800C2204(void *obj, u16 noBack, s16 *out);
void func_800C24F8(s32 *x, s32 *z, s16 a, s16 b);
int func_800C256C(void *obj, u8 idx, s16 *outA, s16 *outB, void *other);
int func_800C2E84(const s32 *p);
int func_800C2EDC(const s32 *a, const s32 *b);
u32 func_800C2FD8(void *obj, const void *pos);
int func_800C3010(const s32 *a, const s32 *b, int limit);
void func_800C33A4(u8 idx, u8 val, PathGraph *g);
u32 func_800C33D0(const PathNode *n);
void func_800C33DC(u8 id, u8 depth, PathGraph *g);
void ApplyMatrix(Matrix *m, const s16 *in, Vec3 *out);
int func_8002E3B4_2(const void *a, const void *b) __asm__("func_8002E3B4");
int func_800B1D18_a(void *obj) __asm__("func_800B1D18");
extern PathGraph *D_800D2124 FAR_DATA;   /* the path graph whose numbering func_800C3688 built last */
u32 func_800C303C(FileSlot *s, s16 id, u16 mode);
void func_800C34B4(void *obj, s16 cell, u8 node);
void func_800C34D0(void *obj);
extern u32 D_800D29BC FAR_DATA;
extern u8 D_800D15D8[] FAR_DATA;         /* table of 40 byte records (halfword 0 = distance) */
extern u16 D_800D2118[] FAR_DATA;        /* four neighbour cell offsets */
extern u16 D_800D3DD8 FAR_DATA;
extern void *D_80069E18 FAR_DATA;        /* level data base (enemy file goes 0x9800 behind it) */
extern u16 D_8007C75C FAR_DATA;          /* number of world objects */
extern u8 D_8008F720[] FAR_DATA, D_8008F6CC[] FAR_DATA, D_8008F708[] FAR_DATA;
u32 func_800C8630(void *obj);
u32 func_800C8854(void *obj);
u32 func_800C8B74(void *obj);
u32 func_800C8BB8(void *obj);
void func_800C890C(s32 *dist, s16 *ang, void *obj, u16 *flag);
int func_80092684(FileSlot *slot);
void func_80041B14(void *obj, int a);
int func_800A2130(void *obj, void *p, u32 c);
u16 func_800A31C0(u32 a, u32 len);
int func_800C76C8(FileSlot *s);
void func_800C75A4(int a);
void func_800C7594(int a);
void func_800C75C4(int a);
int func_800C3780(void *obj, u8 dirIn, u8 mode);
int func_800C3A48(void *obj, u8 anim, u16 unused);
int func_800C3AB0(void *obj, s16 anim, u16 flag);
int func_800C3B08(void *obj, s16 anim, u16 flag);
s16 SpuGetNoiseClock_ovl2(void *obj);
s16 func_800C3C40(void *obj);
int func_800C41EC(void *obj, u8 anim);
s16 func_800C4FDC(void *obj);
int func_800C5000(void *obj, u8 anim);
extern u8 D_800D2110 FAR_DATA;
u32 func_800C5C54(u8 col, u8 row, PathGraph *g);
void func_800C5CE0(u8 idx, u8 side, PathGraph *g1, PathGraph *g2, u8 col, u8 row);
u32 func_800C5644(u8 v, u8 *list, u8 count);
u32 func_800C56E0(u8 v, const u8 *list, u8 count);
u32 func_800C8B50(FileSlot *s);
u32 func_800C8BD4(FileSlot *s);
u32 func_800C88AC(FileSlot *s);
void func_800C67BC(void *rec);
void func_800C2720(Actor *from, FileSlot *slot, FileSlot *src, int anim, u16 power);

/* ---- text_8009B620: screen flashes, minimap, HUD (OVERLAY2 0x8009B620-0x800A4600) ---- */
/* One screen flash / colour fade record (20 bytes, table D_800D080C): random colour ranges and a timer. */
typedef struct FlashRec {
    u8 r, g, b;                  /* 0x00: current colour */
    u8 pad03;
    u16 x, y, flags;             /* 0x04: position and flags (0x4000 = ...) when the record is used as a text box */
    s16 timer;                   /* 0x0A: frames left, negative = unused */
    s16 count;                   /* 0x0C: number of fills left */
    u8 rLo, rHi;                 /* 0x0E */
    u8 bLo, bHi;                 /* 0x10 */
    u8 gLo, gHi;                 /* 0x12 */
} FlashRec;
extern FlashRec D_800D080C[] FAR_DATA;
typedef struct IdEnt { u16 id, pad; } IdEnt;
extern IdEnt D_800CF280[] FAR_DATA;
extern s32 D_800D08E8 FAR_DATA, D_800D0724 FAR_DATA, D_800D0720 FAR_DATA;
extern s16 D_800D0718 FAR_DATA;
extern s16 D_800D2758 FAR_DATA, D_800D275A FAR_DATA, D_800D275C FAR_DATA, D_800D275E FAR_DATA;
typedef void (*MapScrollCb)(void);
extern MapScrollCb D_800D0730 FAR_DATA;

void func_8009B6A4(int v);
u8 func_8009B6E0(u8 lo, u8 hi);
void func_8009B7B4(u8 idx);
void func_8009B8D0(s16 x, s16 y, s16 val);
void func_8009BC20(void);
void func_8009BCB4(MapScrollCb cb);
extern Rect D_800D08EC FAR_DATA;
extern u8 D_800D08F4[] FAR_DATA;
u8 func_800A28EC(void);
u16 func_800321CC(void);
int func_8002E274(int x, int y);
void func_8002D67C(void);
void func_8009BCD0(Actor *a, int b, u8 *p);
void func_8009BFB4(int count, int base);
extern u8 D_800D28C2 FAR_DATA;
extern u8 D_80069DEC[] FAR_DATA;
void Gte_SetScreenOffset(int x, int y);
extern u32 D_8006A098 FAR_DATA, D_8006A09C FAR_DATA, D_80069FC8 FAR_DATA;
extern u8 D_800D28C3[] FAR_DATA, D_800D28C7[] FAR_DATA, D_800D28C8[] FAR_DATA;
extern s16 D_800D0794[] FAR_DATA;
extern u8 D_800D071C FAR_DATA, D_800D071D FAR_DATA;
extern u8 D_800D0704[] FAR_DATA, D_800D0708[] FAR_DATA, D_800D070C[] FAR_DATA, D_800D0710[] FAR_DATA;
extern u8 *D_800D0714 FAR_DATA;
void func_8009CA20(int v);
void func_8009CA30(int v);
void func_8009CD04(const void *str);
void func_8009D3FC(u16 id);
void **func_8009C3DC(void **out, u8 *base);
extern s16 D_800D0734[] FAR_DATA;
extern u32 D_8006A08C FAR_DATA;
void func_8009C068(int slot, int blend, u8 *pics, u8 *colA, u8 *colB);
extern s16 D_800D074C[] FAR_DATA;
void func_8009C510(FlashRec *box, int value, u8 *pics, int flag);
extern s8 D_800D08F8[] FAR_DATA;
extern u8 D_800D28C4 FAR_DATA, D_800D28C5 FAR_DATA;
extern s16 D_800D0800[] FAR_DATA;
void func_8009C8B0(int x, int y);
void func_8009CA70(u8 *pics);
extern const char D_8008D3DC[] FAR_DATA;                 /* "%d" */
extern u8 D_800D0900[] FAR_DATA, D_800D0904[] FAR_DATA, D_800D2919 FAR_DATA, D_800D291A FAR_DATA;
void func_8009CBC0(u8 *pics, int x, int y);
void func_8009CDA0(void);
void func_8009CEC0(u8 *pics);
extern s16 D_800D07A0[] FAR_DATA;
extern u8 D_800D0908[] FAR_DATA;
void func_8009D0E8(u8 *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y);
extern u16 D_800D071A FAR_DATA;
void func_8009D494(u8 *pics, Actor *a);
extern u16 D_800D090C[] FAR_DATA;
extern s16 D_800D3E30 FAR_DATA;
void func_8009D6F8(void);
extern s16 D_800D0788[] FAR_DATA;
void func_8009D9CC(u8 *pics, int x, int y, u16 scale);
/* One entry of a HUD list menu (0x1C bytes). */
typedef struct HudItem {
    u16 flags;                   /* 0x00: bit 0 = shown, bit 1 = has value, bit 2 = selected */
    u16 text;                    /* 0x02: index into the text table D_80071DB8 */
    u16 f04;                     /* 0x04: bits 4..5 = kind */
    u8 pad06[0xE];
    s16 f14;                     /* 0x14: key / bit index */
    s16 f16;                     /* 0x16 */
    u16 f18;                     /* 0x18: frame counter */
    u8 pad1A[2];
} HudItem;
typedef struct HudMenu {
    u8 pad00[4];
    HudItem *items;              /* 0x04 */
    u16 count;                   /* 0x08 */
} HudMenu;
extern u32 D_80071FC4 FAR_DATA, D_80071FC8 FAR_DATA;
extern const char D_8008D3F8[] FAR_DATA, D_8008D404[] FAR_DATA;
void func_8009EA08(int a, int b, HudItem *it);
void func_8009EAB4(int a, int b, HudItem *it);
void func_8009EB78(HudMenu *m);
int func_8009EBB8(HudMenu *m);

/* ---- text_8009B620 part 2: HUD item lists ---- */
extern HudMenu D_800D041C FAR_DATA, D_800D0238 FAR_DATA;
extern s16 D_800D0918[] FAR_DATA;                         /* 3 text indices per entry */
extern Rect D_800D0930 FAR_DATA;
extern u8 D_800D0938[] FAR_DATA;
extern s16 D_800D2752 FAR_DATA;
HudItem *func_8009EC08(HudMenu *m, u16 mask, s16 key);
HudItem *func_8009EC6C(u16 mask, s16 key);
void func_8009ECCC(HudItem *it, u32 a1, u32 a2, const u8 *tbl);
void func_8009ED34(void);
void func_8009EE1C(u8 *a);
void func_8009EE50(int sel);
void func_8003EAAC(void *a);

/* HUD pane (inventory / gadget list window): item array at +4, selection in the high byte of halfword 0x0A. */
typedef struct HudPane {
    u8 pad00[4];
    HudItem *items;              /* 0x04 */
    u16 count;                   /* 0x08 */
    u16 selw;                    /* 0x0A: selected item << 8 */
    u8 pad0C[0xE];
    u16 f1A, f1C;                /* 0x1A, 0x1C: running sums of the scroll steps */
    u8 pad1E[2];
    s16 f20;                     /* 0x20: repeat delay */
    u16 f22;                     /* 0x22: scroll position */
} HudPane;
typedef struct HudLine { u16 text; u16 pad; const u8 *rgb; } HudLine;
extern HudLine D_800D093C[] FAR_DATA;
extern const char *D_80071FD8 FAR_DATA, *D_80071FDC FAR_DATA, *D_80071FE0 FAR_DATA;
extern u16 D_800D2750 FAR_DATA;
extern u32 D_800D2A90 FAR_DATA;
void func_8009F03C(void);
void func_8009F348(void *a0, HudPane *pane);
void func_8009F3CC(void *a0, HudPane *pane);
void func_8009F3D4(HudPane *pane);
void func_8009F548(void);
void func_8009F580(void);
void func_8009F5B8(void *a0, HudPane *pane);
void func_8009F5E4(void *a0, HudPane *pane);
void func_8009F610(HudItem *it);
void func_8009E4D8(HudPane *pane);
void func_8003EA20(HudItem *it, HudPane *pane);
void func_8003E994(HudItem *it, HudPane *pane);
u16 func_800A2A68(int a);
void func_800424E8(void);

/* ---- text_8009B620 part 3: pane callbacks ---- */
extern s32 D_8006A074 FAR_DATA, D_800D2760 FAR_DATA;
extern HudMenu D_800D048C FAR_DATA;
void func_80044460(void);
void func_8003EC60(void);
void func_8003EC6C(void);
void Menus_Pop(int a, int b);
void func_80042028(void);
void func_8009F6A8(HudItem *it);
void func_8009F728(void);
void func_8009F768(void);
void func_8009F7B4(void);
void func_8009F834(void);
void func_8009F85C(void);
void func_8009F884(void);
void func_8009F8AC(void);
void func_8009F8D4(void);
void func_8009F8FC(void);
void func_8009F924(void);
void func_8009F94C(u16 cx, u16 cy, s16 scale, u16 idx);
extern u16 D_800D0958[2] FAR_DATA;
extern s16 D_800D0954 FAR_DATA, D_800D0956 FAR_DATA, D_800D043C FAR_DATA, D_800D0258 FAR_DATA;
extern HudMenu *D_800D0728 FAR_DATA;
extern s16 D_80062C50[];
HudMenu *func_8003EC9C(void);
void func_8003EC80(HudMenu *m);
void func_8003ECF4(void *menu, int x, int y);
void func_8003E814(void);
void func_8009FCB4(void);
void func_8009FD84(void);
void func_8009FDE4(void);
extern u32 D_80071ED0 FAR_DATA, D_80071ED4 FAR_DATA, D_80071ED8 FAR_DATA, D_80072010 FAR_DATA, D_80071DD8 FAR_DATA, D_80071DDC FAR_DATA, D_80071EBC FAR_DATA;
extern const char D_8008D40C[] FAR_DATA, D_8008D420[] FAR_DATA, D_8008D438[] FAR_DATA;
extern const char *D_80071E7C FAR_DATA;
void func_8004B3E4(int x, char *s);
void func_80042DB0(void);
void func_80042E54(void);
void func_8009FEC8(HudPane *pane);

/* ---- text_8009B620 part 4: map script interpreter (see docs/file_formats/map_scripts.md) ---- */
/* Texture animation record of a map piece (12 bytes, table at piece + 0x660, count at piece + 0x220). */
typedef struct AnimRec {
    u16 script;                  /* 0x00: script number of its loop (>= 0x100 = none) */
    u16 power;                   /* 0x02: >= 0x80 = running */
    u16 uvBase;                  /* 0x04: base uv reference */
    u16 uv;                      /* 0x06: current uv reference */
    Fsm *slot;                   /* 0x08: slot running the loop script, NULL = none */
} AnimRec;
/* Running script, the parameter block (Fsm.obj) of a script slot. */
typedef struct EvScript {
    u16 *base;                   /* 0x00: script: u16 count, u16 reserved, count x 4 byte commands */
    u8 *pc;                      /* 0x04: current command */
    s16 line;                    /* 0x08: index of the current command */
    s16 cell;                    /* 0x0A: map cell of the piece when started */
    s16 num;                     /* 0x0C: script number */
    u16 pad0E;
    u8 *piece;                   /* 0x10: map piece (MapObj) that owns the script */
    s32 pos[3];                  /* 0x14: position handed to the start call */
    u32 debug;                   /* 0x20: "Turn on full debugging" */
    AnimRec *anim;               /* 0x24: animation record of a loop script */
} EvScript;
#define PIECE_SCRIPT(p, n) (((u16 **)((u8 *)(p) + 0x25C))[n])
#define PIECE_ANIMS(p) (*(AnimRec **)((u8 *)(p) + 0x660))
#define PIECE_ANIM_COUNT(p) (*(u16 *)((u8 *)(p) + 0x220))
#define EVS(f) ((EvScript *)(f)->obj)
typedef int (*GameCmdFn)(const u8 *cmd, Fsm *f);
extern GameCmdFn D_800D0D78[] FAR_DATA;  /* handler per opcode 0x00..0x81 */
extern char D_800D29C8[] FAR_DATA;       /* debug text buffer */
extern const char D_8008DE58[] FAR_DATA; /* "%d:%d (%d,%d,%d,%d)..." */
extern u32 D_800D29A8[] FAR_DATA;
extern u16 D_800D0AEC[] FAR_DATA;        /* 24 level entries of 4 bytes, low byte = level */
extern u8 *D_800D2768 FAR_DATA;          /* current level record, byte 0 = level */
u16 func_800A0BE0(u32 a, u32 op, u32 b);
int func_800A0C5C(const u8 *cmd, Fsm *f);
int func_800A0C64(const u8 *cmd, Fsm *f);
int func_800A0C6C(const u8 *cmd, Fsm *f);
int func_800A0C8C(const u8 *cmd, Fsm *f);
int func_800A0CD8(const u8 *cmd, Fsm *f);
int func_800A0D24(const u8 *cmd, Fsm *f);
int func_800A0D8C(const u8 *cmd, Fsm *f);
int func_800A0DF4(const u8 *cmd, Fsm *f);
int func_800A0E5C(const u8 *cmd, Fsm *f);
int func_800A0EAC(const u8 *cmd, Fsm *f);
int func_800A0F6C(const u8 *cmd, Fsm *f);
int func_800A0FB8(const u8 *cmd, Fsm *f);
int func_800A100C(const u8 *cmd, Fsm *f);
int func_800A1058(const u8 *cmd, Fsm *f);
int func_800A1084(const u8 *cmd, Fsm *f);
int func_800A10BC(const u8 *cmd, Fsm *f);
int func_800A1118(const u8 *cmd, Fsm *f);
int func_800A1144(const u8 *cmd, Fsm *f);
int func_800A1160(const u8 *cmd, Fsm *f);
int func_800A1188(const u8 *cmd, Fsm *f);
int func_800A11C0(const u8 *cmd, Fsm *f);
int func_800A11FC(const u8 *cmd, Fsm *f);
int func_800A1278(const u8 *cmd, Fsm *f);
int func_800A12B0(const u8 *cmd, Fsm *f);
int func_800A12D8(const u8 *cmd, Fsm *f);
int func_800A13F0(const u8 *cmd, Fsm *f, int n, int line);
int func_800A144C(const u8 *cmd, Fsm *f);
int func_800A1470(const u8 *cmd, Fsm *f);
int func_800A14E8(const u8 *cmd, Fsm *f);
int func_800A1568(const u8 *cmd, Fsm *f);
int func_800A15FC(const u8 *cmd, Fsm *f);
int func_800A1688(const u8 *cmd, Fsm *f);
int func_800A1718(const u8 *cmd, Fsm *f);
int func_800A1774(const u8 *cmd, Fsm *f);
int func_800A17D0(const u8 *cmd, Fsm *f);
int func_800A1838(const u8 *cmd, Fsm *f);
int func_800A18D4(const u8 *cmd, Fsm *f);
u16 func_800A1994(u32 v);
int func_800A1A24(const u8 *cmd, Fsm *f);
int func_800A1B80(const u8 *cmd, Fsm *f);
int func_800A1C64(const u8 *cmd, Fsm *f);
int func_800A1C98(const u8 *cmd, Fsm *f);
s16 HandleGameCommands(Fsm *f);
int func_800A1EF0(Fsm *f);
s16 func_800A20B8(void *piece, void *queue, int idx);
void func_800A21C4(void *piece);
void func_800A2264(void *piece);
void func_800A2328(int n);
void func_800A2508(u32 lo, u32 hi);
void func_800A2548(u32 lo, u32 hi);
extern u8 D_800D28F7 FAR_DATA;

/* ---- text_8009B620 part 5: pause / sound option menu (0x800A010C..0x800A0BC0) ---- */
extern u8 D_800D0658[] FAR_DATA, D_800D06C8[] FAR_DATA, D_800D095C[] FAR_DATA;
extern u16 D_800D05E8 FAR_DATA, D_800D072C FAR_DATA;
extern s16 D_800D0662 FAR_DATA, D_800D06C0 FAR_DATA, D_800D06E8 FAR_DATA, D_800D072E FAR_DATA;
extern const char D_8008D454[] FAR_DATA;
extern const char *D_80071FFC FAR_DATA, *D_80072008 FAR_DATA, *D_8007200C FAR_DATA, *D_80071FF8 FAR_DATA, *D_80072004 FAR_DATA;
void func_80041F98(void);
void func_800A033C(void);
void func_800A0450(int v);
void func_800A046C(u16 *x, u16 *y, HudItem *it);
void func_800A05B8(u16 *x, u16 *y, HudItem *it);
void func_800A07AC(void);
void func_800A07D4(HudItem *it);
void func_800A0814(void *a0, void *a1, HudItem *it, HudPane *pane);
void func_800A08CC(HudItem *it, HudPane *pane);
void func_800A0A9C(HudItem *it, void *unused, int delta);
void func_800A0BA0(HudItem *it, void *a1);
void func_800A0BC0(HudItem *it, void *a1);
extern s16 D_800D3DB8 FAR_DATA, D_800D3DBA FAR_DATA, D_800D3DBC FAR_DATA;
extern char *D_80071E2C FAR_DATA;
extern u16 D_800D2770 FAR_DATA;
extern u8 D_800D290E FAR_DATA, D_800D287A FAR_DATA, D_800D292F FAR_DATA, D_800D28F6 FAR_DATA, D_800D0B0C[] FAR_DATA, D_800D0B28[] FAR_DATA, D_800D0B4C[] FAR_DATA, D_800D28C0[] FAR_DATA, D_800D28BE[] FAR_DATA;
void func_800A2714(void);
void func_800A2778(void);
u8 func_800A28B0(void);
void func_800A29E4(void);

/* ---- text_8009B620 part 6: mission tables (0x800A3190..) ---- */
extern u8 D_800D28F0[] FAR_DATA, D_800D27C8[] FAR_DATA, D_800D2878[] FAR_DATA, D_800D28F5 FAR_DATA;
extern u16 D_800D2778[] FAR_DATA;
void func_800A3190(void);
void func_800A3218(u32 lo, u32 hi);
void func_8002DD58(void *local, void *buf, int size, u32 mode);
extern u32 D_800D29A0 FAR_DATA, D_800D276C FAR_DATA, D_800D1D5C FAR_DATA;
extern u16 D_800D1BA8 FAR_DATA, D_80082B80 FAR_DATA;
extern s16 D_800D108E FAR_DATA, D_800D10A2 FAR_DATA;
extern u8 D_800D1088[] FAR_DATA, D_800D1078[] FAR_DATA, D_800D10A0[] FAR_DATA, D_800D1090[] FAR_DATA;
extern const char D_8008DE80[] FAR_DATA, D_8008DE90[] FAR_DATA, D_8008DE94[] FAR_DATA, D_8008DE98[] FAR_DATA, D_8008DE9C[] FAR_DATA, D_8008DEA0[] FAR_DATA,
    D_8008DEA8[] FAR_DATA, D_8008DEB0[] FAR_DATA, D_8008DF40[] FAR_DATA, D_8008DF4C[] FAR_DATA, D_8008DF54[] FAR_DATA;
void func_800A3CB0(u8 *buf, u32 mode);
void func_800A3E10(void *buf);
void func_800A3E30(u8 *buf);
void func_800A3E50(void);
void func_800A40AC(void);
void func_800A4270(void);
void func_800A42B8(void);
int func_800A39A0(const u8 *cmd, Fsm *f);
int func_800A39C0(const u8 *cmd, Fsm *f);
int func_800A39E8(const u8 *cmd, Fsm *f);
void func_800A395C(void);
void func_8002B6FC_3(const void *r, const void *rgb, int unused) __asm__("func_8002B6FC");
extern u8 D_800D28AA FAR_DATA, D_800D28AB FAR_DATA, D_800D28AC FAR_DATA, D_800D28AD FAR_DATA, D_800D28AE FAR_DATA, D_800D28AF FAR_DATA, D_800D28B0 FAR_DATA;
extern u8 D_800D28B4 FAR_DATA, D_800D28B5 FAR_DATA, D_800D28B6 FAR_DATA, D_800D28B7 FAR_DATA, D_800D28B8 FAR_DATA, D_800D28B9 FAR_DATA, D_800D28BA FAR_DATA,
    D_800D28BB FAR_DATA, D_800D28CC FAR_DATA;
extern u8 D_800D1060[] FAR_DATA, D_8008DF58[] FAR_DATA;
void LoadAverageCol(u8 *a, u8 *b, int pa, int pb, u8 *out);
void LoadAverage12(s32 *a, s32 *b, int pa, int pb, s32 *out);
extern u8 D_800D06EC[] FAR_DATA, D_800D06F0[] FAR_DATA, D_800D06F8[] FAR_DATA, D_800D06FC[] FAR_DATA, D_800D0914[] FAR_DATA, D_800D08D4[] FAR_DATA;
extern s16 D_800D07AC[] FAR_DATA;
extern u16 D_800D08D8 FAR_DATA, D_800D08DA FAR_DATA;
extern u8 D_800D274A FAR_DATA, D_800D274B FAR_DATA, D_800D2748 FAR_DATA, D_800D2749 FAR_DATA;
extern u8 D_800D0700[] FAR_DATA, D_800D06F4[] FAR_DATA;
extern FlashRec D_800D0834 FAR_DATA;

/* ---- text_800B2F4C: object helpers, path finding, cheats ---- */
extern u8 D_800D2900 FAR_DATA, D_800D28FF FAR_DATA;
s16 func_8002E420(const s16 *a, const s16 *b, s16 *diff);
u32 func_800B33C8(u8 *buf, u8 v, u32 n, u32 max);
int func_800B33F0(u32 key, u8 *buf, u32 n);
u32 func_800B3448(u8 *buf, s32 *pos);
extern u32 D_800D138C FAR_DATA, D_800D135C[] FAR_DATA;
extern s16 D_800D2B3A[] FAR_DATA;
extern const u8 D_8008ED10[] FAR_DATA;
void func_80040CB0(u32 a, void *b);
void func_800B3560(FileSlot *s1, Fsm *unused);
u32 func_800B36EC(u8 *o);
void func_800B3740(FileSlot *slot, u32 flag);
void func_800B3804(Actor *a);
void func_800B3858(void);
void func_800B38A4(void);
void func_800B39E8(u32 id, u32 *a1, u32 *a2, u32 *a3);
u32 func_800B3E90(u8 *o);
u16 func_800B3F18(u8 *o);
u32 func_800B3ACC(u8 *o);
int func_800B4FD8(FileSlot *s);
void ApplyMatrixSV(void *m, void *in, void *out);
extern u32 D_800D1374[] FAR_DATA;
void func_800B4268(u8 *o);
void func_800B42B8(u8 *o);
void func_800B42E8(u8 *o);
u32 func_800B42F0(u8 *o, s16 *v);
void func_800B4384(u16 *dst, s16 *src, u32 dist);
u32 func_800B44EC(u8 *o, s16 *v);
extern u8 D_800D1390[] FAR_DATA;
void func_800B46F0(u8 *o, u8 *player);
void func_800B47B4(u8 *o);
u32 func_800B5054(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *a4, u8 *piece);
u32 func_800B52C0(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *piece);
int func_800B53CC(const u8 *cmd, Fsm *f);
void func_800B540C(u32 idx, u8 *piece);
void func_800B5540(u32 idx, u8 *piece);
void func_800B560C(u8 *piece);
int func_800B56FC(const u8 *cmd, Fsm *f);
int func_800B5774(const u8 *cmd, Fsm *f);
int func_800B57EC(const u8 *cmd, Fsm *f);
extern u8 D_800D28A1[] FAR_DATA;
void func_800B58A0(u8 *rec, u8 *out, int n);
extern u8 D_800D139C[] FAR_DATA, D_800D2E38[] FAR_DATA, D_800D2DD8[] FAR_DATA, D_800D157C[] FAR_DATA;
extern u8 D_800D1489 FAR_DATA, D_800D14D9 FAR_DATA, D_800D149D FAR_DATA, D_800D14ED FAR_DATA, D_800D28FB FAR_DATA, D_800D28FA FAR_DATA;
extern u16 D_800D1580 FAR_DATA;
void func_800B5DAC(void);
void func_800B5E50(void);
void func_800B5EFC(void);
u8 *func_800B6040(u8 *col, u32 t);
void func_800B62D0(void);
void func_800B637C(void);
extern u32 D_800D1398 FAR_DATA;
extern u8 D_800D2ED8[] FAR_DATA, D_800D2E98[] FAR_DATA;
int func_8002DE88(const s32 *a, const s32 *b);
int func_800B61EC(void);
void func_800B63B4(s32 *pos, u32 limit);
u32 func_800B65A0(s32 *a, s32 *b, s16 *box);
void *func_800B6634(s32 *pos);
u32 func_800B66AC(s32 step, u32 id, u32 *flags, u8 *cnt);
u16 func_800B67AC(FileSlot *slot, u32 id, u32 amount, s16 *o1, s16 *o2);
u32 func_800B7448(u8 *p, u32 id);
u32 func_800B754C(FileSlot *player, u8 *unused, u8 *o, u8 *rec);
void func_800B75A8(u8 *o);
int func_800B7620(FileSlot *s);
extern u32 D_8008EE78[] FAR_DATA;
extern const u8 D_8008F320[] FAR_DATA;
int func_800B784C(FileSlot *s);
int func_800B7960(FileSlot *s);
FileSlot *func_800B7A40(void *list, u8 *piece, u32 idx);
extern const u8 D_8008F330[] FAR_DATA, D_8008F33C[] FAR_DATA;
void func_800B7C9C(u8 *piece);
u32 func_800B7D14(u8 *piece, s32 *pos);
u32 func_800B7E18(void *unused, u8 *obj, u32 idx, const void *name);
int func_800B7E40(const u8 *cmd, Fsm *f);
int func_800B7F14(const u8 *cmd, Fsm *f);
extern const u8 D_8008F348[] FAR_DATA, D_8008F354[] FAR_DATA, D_8008F364[] FAR_DATA, D_8008F378[] FAR_DATA;
int func_800B7FC4(const u8 *cmd, Fsm *f);
int func_800B80A0(const u8 *cmd, Fsm *f);
u32 func_800B81F8(u32 mode, u32 value, u8 *e);
int func_800B8268(const u8 *cmd, Fsm *f);
extern const u8 D_8008F384[] FAR_DATA;
extern u8 D_800D15E0[] FAR_DATA, D_800D15BC[] FAR_DATA;
int func_800B82F4(const u8 *cmd, Fsm *f);
int func_800B8388(const u8 *cmd, Fsm *f);
s16 func_800B84F8(s16 idx);
void func_800B8520(FileSlot *s);
int func_800C9120(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z);
void func_800B8558(u32 *rec, FileSlot *vs, u8 *vo, u8 *att);
extern s32 D_800D26A0 FAR_DATA, D_800D26A4 FAR_DATA, D_800D26A8 FAR_DATA;
u32 func_800B88B8(u8 *p);
u32 func_800B89B8(u8 *p);
u32 func_800B8AD0(u8 *p);
u32 func_800B8B6C(u8 *p);
extern u16 D_800D2FD8 FAR_DATA, D_800D2FDC FAR_DATA;
extern u32 D_800D15B8 FAR_DATA;
u32 func_800B8C64(u8 *p);
u32 func_800B8D68(u8 *list, FileSlot *s);
void func_800B8DB4(u8 *p);
void func_800B8DF8(u8 *p);
void func_800B8E88(void);
s16 func_800B8E98(void);
u32 func_800B8EA8(void);
void func_800B8EFC(void);
void func_800B8F28(void);
extern u8 D_800D1B84 FAR_DATA, D_800D1B85 FAR_DATA, D_800D1B86 FAR_DATA, D_800D1B88 FAR_DATA, D_800D1B89 FAR_DATA, D_800D1B8A FAR_DATA;
u32 func_800B8F50(u8 *p);
u32 func_800B8FD0(u8 *p);
u32 func_800B905C(u8 *p);
u32 func_800B90EC(u8 *p);
void func_800B916C(const u8 *rgb);
void func_800B9198(void);
void SsSetAutoKeyOffMode(u8 b);
u32 func_800B91D0(u8 *p);
extern u32 D_800D1B8C FAR_DATA;
u32 func_800B933C(u8 *p);
u32 func_800B93C8(u8 *p);
u32 func_800B9518(u8 *p);
u32 func_800B957C(u8 *p);
u32 func_800B95E0(u8 *p);
u32 func_800B9644(u8 *p);
u32 func_800B97CC(u8 *p);
u32 func_800B9898(u8 *p);
u32 func_800B99D0(u8 *p);
u32 func_800B9B68(u8 *p);
u32 func_800B9C3C(u8 *p);
u32 func_800B9C60(u8 *p);
u8 *func_800B9D00(Actor *a, void *list);
void func_800B9D68(Actor *a, void *tex, void *list, u8 *desc);
void func_800BA4CC(s16 x);
void func_800BBB64(const s32 *p);
u32 func_800BC48C(u8 *p);
void func_800BE614(void);
extern u8 D_800D2927 FAR_DATA;
u16 func_800913C8(FileSlot *slot, Actor *a, MoveOut *out);
void func_800CA6B0(u8 *list);
FileSlot *func_800CE5FC(void *p);
void func_800CE678(void *p);
FileSlot *func_800CE87C(void);
void *func_800BE3E4(u8 *obj, u32 a, u8 *col, u32 range);
u32 func_800B9DFC(FileSlot *f);
void func_800BA058(u8 *p, FileSlot *s);
u32 func_800BA50C(FileSlot *f);
u32 func_800BAA8C(FileSlot *f);
extern u32 D_800D29AC FAR_DATA;
u8 *func_800C75D4(void);
void func_800C8D64(void *p);
void func_800424BC(u8 *p, int a);
void func_800CD850(u8 *p, int a);
u32 func_800BAC00(FileSlot *f);
u32 func_800BAE50(FileSlot *f);
u32 func_800BB1A0(FileSlot *f);
u32 func_800BB554(FileSlot *f);
void func_800CA640(u8 *list);
u32 func_800BB9E4(FileSlot *f);
u32 func_800BBBB4(FileSlot *f, u8 *a, u8 *desc, MoveOut *out);
u32 func_800BBFD0(FileSlot *f);
u32 func_800BC264(FileSlot *f);
u32 func_800BC510(FileSlot *f);
u32 func_800BC780(FileSlot *f);
u32 func_800BCADC(u8 *a, u16 *ang, u8 **obj);
extern u16 D_80082B60 FAR_DATA;
extern s16 D_800D1B92 FAR_DATA;
extern u8 D_800D1B91 FAR_DATA, D_800D1B90 FAR_DATA;
void func_800CB338(u8 *list);
u32 func_800BCC48(FileSlot *f);
u32 func_800BD238(FileSlot *f);
void func_800BD428(u32 mode);
u32 func_800BD624(FileSlot *f);
u32 func_800BD78C(FileSlot *f);
u32 func_800C8528(FileSlot *s);
extern u16 D_800D2DD0 FAR_DATA;
int Cheat_OnOff(const u8 *cmd, Fsm *f);
FileSlot *func_800C53B4(void *list, MapObj *world, u16 idx);
void func_800C8370(FileSlot *s);
extern s16 D_800D3DDA FAR_DATA;
u32 func_800C604C(u32 id, u8 *e);
void func_800C60D4(u8 *world);
void func_800C61D0(MapObj *world);
u32 func_800C625C(u8 *world, void *unused, u32 idx);
int func_800C626C(const u8 *cmd, Fsm *f);
int func_800C6340(const u8 *cmd, Fsm *f);
int func_800C63F0(const u8 *cmd, Fsm *f);
int func_800C64CC(const u8 *cmd, Fsm *f);
u32 func_800C6588(u32 mode, u32 a1, u8 *p);
int func_800C65FC(const u8 *cmd, Fsm *f);
int func_800C6688(const u8 *cmd, Fsm *f);
int func_800C6714(void);
void func_800C679C(u8 *p);
extern u8 D_800D2923 FAR_DATA, D_800D1FC0[] FAR_DATA;
void func_800C766C(void *arg0, u8 *o);
void func_800C8BF8(void);
void func_800C6800(void *arg0, u8 *o, u8 *p);
u32 func_800C6AA4(FileSlot *self);
u32 func_800C6B58(Fsm *f, u8 *m, u8 *o, u8 *rec, u32 kind_);
extern u16 D_800D3DDE FAR_DATA;
extern s16 D_800D3DDC FAR_DATA;
extern u8 *D_800D3DE0 FAR_DATA;
void func_80027688(void *p);
void func_800CD2DC(void *a, void *b, int c);
void func_800C6FEC(FileSlot *f, u8 *o, u8 *tgt, u8 *pos);
u32 func_800C722C(void *unused, s16 *m, u8 *rec);
u32 func_800C72C0(FileSlot *slot, u8 *r);
u32 func_800C7318(FileSlot *slot, u8 *r, u8 *rec);
void func_800C73B4(FileSlot *f, u8 *o, u32 mode);
u32 func_800C7480(FileSlot *f, u8 *o);
u32 func_800C74F4(void *unused, u8 *o);
u32 func_800C7584(void);
void func_800C7594(int v);
void func_800C75A4(int v);
int func_800C75B4(void);
void func_800C75E4(FileSlot *slot);
extern const u8 D_8008F82C[] FAR_DATA;
u32 func_800C8250(FileSlot *slot);
void func_800C8428(s32 *pos, u32 kind_);
int func_800C8C1C(void);
void func_800C8C2C(void);
int nAsset_GetAsset(const u16 *p);
u32 func_800C8C48(FileSlot *slot, u32 mode_, u32 amount_);
u32 func_800C90DC(u32 amount, u32 radius, u32 dist);
u32 func_8002E134(const s32 *pos, const s32 *p, s32 *out);
u16 func_80092544(MoveOut *out, Actor *a, const Vec3 *pos, int arg);
void func_800422E4(u8 *p);
extern u16 D_800D2128[] FAR_DATA;
void func_800C95BC(u8 *obj, s16 *rec_, s32 *out, u32 flags);
FileSlot *func_800C9A64(const s32 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit);
extern u8 D_800D3E40[] FAR_DATA;
extern u8 *D_800D3E38 FAR_DATA;
extern u32 D_800D5438 FAR_DATA;
FileSlot *func_800CA040(FileSlot *slot, FileSlot *src, u8 *wpn);
FileSlot *func_800CA214(FileSlot *slot, FileSlot *src, u8 *wpn);
void func_800CA5D8(void);
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void func_800CA7D4(u8 *p, u8 *e, u8 *tex_);
void func_800CAC60(Actor *a_, u8 *o, u8 *tex, void *list);
extern u8 D_80061BFC[] FAR_DATA;
extern u8 D_800D21E8[] FAR_DATA;
void func_800CAFD4(u8 *d, u8 *a, u8 *tex, void *list);
void func_800CB358(const s32 *pos, u32 id);
u32 func_800CB3A0(FileSlot *f);
u32 func_800CB540(FileSlot *f);
void func_800CB788(u8 *p);
u32 func_800CB828(u8 *p);
u32 func_800CB938(u8 *p);
u32 func_800CBA04(u8 *p);
u32 func_800CBAB8(u8 *p);
u32 func_800CBBB4(u8 *p);
u32 func_800CBC60(u8 *p);
u32 func_800CBC84(u8 *p);
u32 func_800CBCA8(u8 *p);
u32 func_800CBCCC(u8 *p);
u32 func_800CBCF0(u8 *p);
u32 func_800CBDBC(u8 *p);
u32 func_800CBF0C(u8 *p);
u32 func_800CC008(u8 *p);
u32 func_800CC158(u8 *p);
u32 func_800CC1F4(u8 *p);
u32 func_800CC288(u8 *p);
u32 func_800CC2AC(u8 *p);
u32 func_800CC2D0(u8 *p);
u32 func_800CC2F4(u8 *p);
u32 func_800CC318(u8 *p);
extern u8 D_800D1F38[] FAR_DATA;
u32 func_800CE0D0(FileSlot *f);
u32 func_800CC428(u8 *p);
u32 func_800CC564(u8 *p);
u32 func_800CC6A4(u8 *p);
u32 func_800CC724(FileSlot *f);
u32 func_800CCA98(u8 *p);
void ApplyRotMatrix(s16 *sv, s32 *out);
u32 func_800CCBF8(u8 *p);
u32 func_800CCD08(u8 *p);
u32 func_800CCD68(u8 *p);
u32 func_800CCE08(FileSlot *f);
u32 func_800CCE9C(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs);
void func_800CD128(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn);
extern s16 D_800D25AA[] FAR_DATA, D_800D25AC[] FAR_DATA;
long RotTransPers(void *v0, s32 *sxy, s32 *p, s32 *flag);
void func_800CD3E4(s32 x, s32 y, const u8 *tex, u32 bright_, u32 scale_, const u8 *col);
void func_800CD558(s16 *v, int bright);
u32 func_800CD93C(u8 *p);
void MulMatrix(void *a, void *b);
extern u8 D_800D25B8[] FAR_DATA, D_800D2618[] FAR_DATA, D_800D25E8[] FAR_DATA, D_800D2648[] FAR_DATA;
u32 func_800CD9C0(FileSlot *f);
u32 func_800CE06C(u8 *p);
void ApplyRotMatrixLV(void *v, void *out);
extern void *D_800D2678 FAR_DATA;
extern s16 D_800D267C FAR_DATA, D_800D267E FAR_DATA;
extern u32 D_800D2680 FAR_DATA;
u32 func_800CE304(u8 *p);
u32 func_800CE404(FileSlot *f);
u32 func_800CE718(FileSlot *f);
void func_800CE8E4(void);
void func_800CE91C(void);
void func_800CEA8C(void);
extern u8 D_800D1DF0[] FAR_DATA;
extern const u8 D_8008F788[] FAR_DATA;
void func_800278FC(void *obj, void *out);
void func_8002914C(int unused, u8 *obj, s32 *pos);
int func_800C76C8(FileSlot *f);
u16 func_80092024(FileSlot *slot, Actor *a, void *p, MoveOut *out);
