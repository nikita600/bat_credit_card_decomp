#ifndef OVL2_H
#define OVL2_H
/* Data, types and prototypes of OVERLAY2 (the game itself: player, enemies, cameras, vehicle, clues, ...); all of its data
 * lies outside the gp window. */
#include "game.h"

/* Static description of an actor kind (0x60 bytes, table ActorKindTable); only the fields used so far. */
typedef struct ActorDef {
    u16 f00;                     /* 0x00: copied to Actor.f42 */
    u16 pad02;
    u16 f04;                     /* 0x04: flag bits OR-ed into Actor.f3E */
    u8 pad06[0x10 - 0x06];
    const void *f10;             /* 0x10: handed to InitPadPorts */
    u8 pad14[0x1C - 0x14];
    u8 b1C, b1D, b1E;            /* 0x1C: three values (colour?) restored into 0x1F.. at set-up */
    u8 b1F, b20, b21;            /* 0x1F */
    u8 b22, b23;                 /* 0x22: kept over the player set-up */
    s16 f24;                     /* 0x24 */
    u8 b26;                      /* 0x26: at most 100 */
    u8 b27;                      /* 0x27: kind of the character (0xE = ...) */
    u32 f28;                     /* 0x28: flag word (bit 0x80000 = D_800D291B) */
    u32 f2C, f30, f34;           /* 0x2C: flag word of the kind (bit 0x100 ...), 0x30 / 0x34: pair moved by ApplyPlayerDamageOrHeal */
    u8 cnt38[0x16];              /* 0x38: counters of the status effects 0x00..0x15 (AddStatusEffect, flags f28) */
    u8 cnt4E[0x12];              /* 0x4E: counters of the second set (flags f2C) */
} ActorDef;
extern ActorDef ActorKindTable[] FAR_DATA;

/* The object of an effect / projectile state function (Fsm.obj of the functions in overlay2/actorfx.c, weaponfx.c ...).
 * Only the fields used so far. */
typedef struct FxObj {
    u32 f00;          /* 0x00 */
    s32 f04;          /* 0x04 */
    u32 f08;          /* 0x08 */
    u8 pad0C[4];
    union { struct { u16 f10, f12, f14; }; s16 rot[3]; };   /* 0x10 */
    u8 pad16[2];
    union { struct { s16 f18; u16 f1A; s16 f1C; }; s16 vel[3]; };   /* 0x18 */
    u8 pad1E[2];
    union { struct { u16 f20, f22, f24; }; s16 acc[3]; };   u8 pad26[2];
    s16 f28;          /* 0x28 */
    s16 f2A;          /* 0x2A */
    u32 f2C;          /* 0x2C */
    u32 f30;          /* 0x30 */
    u32 f34;          /* 0x34 */
    u32 f38;          /* 0x38 */
    union { struct { u16 f3C; s16 f3E; }; u32 w3C; };   /* 0x3C */
    union { struct { u16 f40; u16 f42; }; u32 w40; };   /* 0x40 */
    union {
        struct Actor *target;    /* 0x44: the actor it homes in on / belongs to */
        u32 w44;                 /* other effect objects keep a table pointer here */
    };
    u32 f48;          /* 0x48 */
    union { u8 b4C[4]; u32 w4C; };   /* 0x4C: colour bytes / slot kind list */
    u16 f50;          /* 0x50 */
    u8 pad52[6];
    u32 f58;          /* 0x58 */
    u8 f5C;           /* 0x5C */
    u8 f5D;           /* 0x5D */
    u8 f5E;           /* 0x5E */
    u8 pad5F[5];
    u32 f64;          /* 0x64 */
    u8 pad68[0x18];
} FxObj;

/* Entry of the pickup table of a map piece (MapObj.pickups, 20 bytes). */
typedef struct PickupEnt {
    struct FileSlot *slot;       /* 0x00: the pickup's state machine, NULL = no object */
    u16 x, z;                    /* 0x04: position inside the map block */
    u8 b08;                      /* 0x08 */
    u8 kind;                     /* 0x09: index into PickupStateFunctions, 2 = created later */
    u8 active;                   /* 0x0A: >= 0x80 = active */
    u8 flags;                    /* 0x0B: bit 6 = hangs below the ceiling */
    u8 script;                   /* 0x0C: script started when it is picked up */
    u8 prog0, prog1;             /* 0x0D: mission progress window (IsInMissionProgressWindow) */
    u8 id;                       /* 0x0F: pickup id for ApplyPickupToPlayer */
    u16 model;                   /* 0x10: model number */
    u16 amount;                  /* 0x12 */
} PickupEnt;

/* Record of the table ProjectileKinds / ShotDamageRecords (40 bytes); only the fields used so far. */
typedef struct ProjKind {
    u16 f00;                     /* 0x00 (ShotDamageRecords: index) */
    u8 pad02[0x0A];
    u16 flags;                   /* 0x0C: 0x20/0x40/0x100 = hit effects, bit 9 = no sound stop */
    u16 dmg;                     /* 0x0E: damage (players) */
    u16 f10;                     /* 0x10: id / icon */
    u8 pad12;
    u8 dmgEnemy;                 /* 0x13: damage against enemies */
    u8 pad14[8];
    u16 f1C;                     /* 0x1C */
    u16 effect;                  /* 0x1E: hit effect emitter */
    u16 sound;                   /* 0x20: hit sound */
    u8 pad22[6];
} ProjKind;

/* Spawn record of an enemy (0x24 bytes, in the table behind the world object; EnemyObj.data points to it). */
typedef struct EnemyRec {
    void * f00;       /* 0x00 */
    u16 f04;          /* 0x04 */
    u16 f06;          /* 0x06 */
    u8 pad08[1];
    u8 f09;           /* 0x09 */
    u8 f0A;           /* 0x0A */
    u8 f0B;           /* 0x0B */
    u8 f0C;                      /* 0x0C */
    u8 f0D;           /* 0x0D */
    u8 pad0E[6];
    u16 f14;                     /* 0x14 */
    u16 f16;          /* 0x16 */
    u16 f18;                     /* 0x18 */
    u16 f1A;                     /* 0x1A */
    u16 f1C;          /* 0x1C */
    u8 pad1E[6];
} EnemyRec;

/* An enemy object (enemies.c): the first 0x30 bytes are laid out like Actor, but 0x34 differs (a pointer to the kind
 * record). Only the fields used so far. */
typedef struct EnemyObj {
    s32 x, y, z;                 /* 0x00: position, as Actor */
    u8 pad0C[4];
    u16 f10;          /* 0x10 */
    u16 f12;          /* 0x12 */
    u16 f14;          /* 0x14 */
    u8 pad16[2];
    u16 f18;          /* 0x18 */
    u16 f1A;          /* 0x1A */
    u16 f1C;          /* 0x1C */
    u8 pad1E[2];
    u16 f20;          /* 0x20 */
    u16 f22;          /* 0x22 */
    u16 f24;          /* 0x24 */
    u8 pad26[2];
    u16 f28;          /* 0x28 */
    u16 f2A;          /* 0x2A */
    void * f2C;       /* 0x2C */
    u32 f30;          /* 0x30 */
    EnemyRec *data;             /* 0x34: kind record */
    void * f38;       /* 0x38 */
    void * f3C;       /* 0x3C */
    u8 pad40[0xa];
    s16 f4A;          /* 0x4A */
    s32 f4C;          /* 0x4C */
    s16 f50;          /* 0x50 */
    u8 pad52[2];
    u8 f54;           /* 0x54 */
    u8 f55;           /* 0x55 */
    u8 f56;           /* 0x56 */
    u8 f57;           /* 0x57 */
    u32 f58;          /* 0x58 */
    u8 pad5C[2];
    s16 f5E;          /* 0x5E */
    s16 f60;          /* 0x60 */
    u16 f62;          /* 0x62 */
    u8 f64;           /* 0x64 */
    u8 f65;           /* 0x65 */
    u16 f66;          /* 0x66 */
    u16 f68;          /* 0x68 */
    u8 pad6A[2];
    u32 f6C;          /* 0x6C */
    u32 f70;          /* 0x70 */
    u32 f74;          /* 0x74 */
    u8 pad78[4];
    s16 f7C;          /* 0x7C */
    u16 f7E;          /* 0x7E */
    s16 f80;          /* 0x80 */
    u8 pad82[2];
    s16 f84;          /* 0x84 */
    u16 f86;          /* 0x86 */
    u32 f88;          /* 0x88 */
    u32 f8C;          /* 0x8C */
    u16 f90;          /* 0x90 */
    u8 pad92[0x1a];
    u16 fAC;          /* 0xAC */
    u16 fAE;          /* 0xAE */
    u16 fB0;          /* 0xB0 */
    u16 fB2;          /* 0xB2 */
    u8 padB4[2];
    u16 fB6;          /* 0xB6 */
    u16 fB8;          /* 0xB8 */
    u8 padBA[6];
} EnemyObj;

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
    u16 f40;          /* 0x40 */
    u16 f42;                     /* 0x42 */
    u16 f44;          /* 0x44 */
    u16 f46;                     /* 0x46 */
    u16 f48;          /* 0x48 */
    u16 f4A;          /* 0x4A */
    u32 f4C;                     /* 0x4C */
    u32 f50;          /* 0x50 */
    u16 f54;          /* 0x54 */
    u16 f56;          /* 0x56 */
    u32 f58;                     /* 0x58: flag bits */
    u8 b5C, b5D, b5E, b5F;       /* 0x5C */
    u32 f60;                     /* 0x60 */
    ActorDef *def;               /* 0x64 */
    u16 *f68;                    /* 0x68: halfword of flags, bit 4 is cleared at reset */
    u32 f6C;          /* 0x6C */
    u16 f70;          /* 0x70 */
    u16 f72;          /* 0x72 */
    u16 f74;          /* 0x74 */
    u8 pad76[2];
    u32 f78;          /* 0x78 */
    u32 f7C;          /* 0x7C */
    u32 f80;          /* 0x80 */
    u8 pad84[2];
    u16 f86;          /* 0x86 */
    u8 b88, b89;                 /* 0x88: cleared / 0xFF at reset */
    u8 f8A;           /* 0x8A */
    u8 pad8B[1];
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

extern u32 SavedFrameState FAR_DATA;          /* frame state saved by SaveFrameState (NextMemorySerial) */
extern s32 CachedBlockX FAR_DATA;          /* cache of LookupCachedObjectRecord: block of the last lookup (x, z) */
extern s32 CachedBlockZ FAR_DATA;
extern u8 *CachedObjectRecord FAR_DATA;          /* cached result */
extern u16 PickupDelay FAR_DATA;
extern u16 D_800D26FC FAR_DATA;
extern s16 D_8008D088[] FAR_DATA;        /* initial value of the local offset triple of PushActorFromMapEdge */
extern const u8 D_8008D058[] FAR_DATA;

void FreeDisplayBuffers(void);
void FreeAllPooledSlots(void);
void InitPadPorts(const void *a);
void NormalizeAndClampVector(Vec3 *v);
void RegisterActorInCell(Actor *a);
/* GetMessageOffset ignores its 2nd / 3rd argument, but this overlay passes them (same function, 3 argument prototype). */
int MsgOffset3(const u8 *msg, int x, int z) __asm__("GetMessageOffset");
struct ModelEntry *GetModelEntry(int id);

/* ---- ovl2_gamep1: game play handlers ---- */
extern char GamePlaySourceName[] FAR_DATA;       /* file name for asserts of the game play code */
extern u8 MovieDescA[] FAR_DATA;         /* movie descriptors */
extern u8 MovieDescB[] FAR_DATA;
extern u8 MovieDescC[] FAR_DATA;
extern u16 GameMessageGeneration FAR_DATA;
extern void *GameSlotList FAR_DATA, *ScriptSlotList FAR_DATA, *D_800D2AA4 FAR_DATA;
extern void *ObjectQueue FAR_DATA, *MapUpdateQueue FAR_DATA, *D_800D2AB4 FAR_DATA, *D_800D2AB8 FAR_DATA;
extern void *VisibleObjectList FAR_DATA, *StateSlotList FAR_DATA;
extern u16 D_80069D8A FAR_DATA;
extern u8 GameFileHandlers[] FAR_DATA;
void FreeSlotList(void *list);
int AllocVramRegionMode3(void *entry, int w, int h);
void LoadAllTextureSlots(void);
void ShutdownSoundSystem(void);
void UpdateSound(void);
void AllocModelLists(void);
void ReleaseSoundChannels(void *cmd);
void EndLevelMap(u32 level);
FileSlot *StartExtraMapLoad(void);
void SelectActors(u16 which);
extern u16 CurrentSceneId FAR_DATA;          /* id of the current level / scene */
void SetVehicleMode(int a);
void FreeLevelSfxBank(void);
void LoadFixedTextureSlots(u16 a);
void ClearScreenFxCallback(void);
void ClearSlotList(void *list);
extern u16 PadHeldState[] FAR_DATA;        /* pad state words: [0] = this frame's held buttons, [0x1C] = mask */
extern u16 PadButtons[] FAR_DATA;
extern u16 D_80082B7E FAR_DATA;
extern u16 PendingCommand FAR_DATA;
extern u16 PauseCountdown FAR_DATA;          /* pause countdown */
void PlaySoundFlat(u32 a);
void InitPadPort(int a);
extern u8 D_8008DF80[] FAR_DATA, D_8008DF88[] FAR_DATA, D_8008DF90[] FAR_DATA, D_8008DF98[] FAR_DATA, D_8008DFA0[] FAR_DATA;
extern TexRecord D_800D10A8[] FAR_DATA, D_800D10C8[] FAR_DATA, D_800D10E8[] FAR_DATA;
int CreateVramSlotTable(u32 size);
void *AllocSlotList(void);
void ClearMapBuffers(void);
void ResetMessageUsage(void);
/* ---- level loading (ChangeLevel) ---- */
extern u32 MapFlags[] FAR_DATA;        /* map flags */
extern u16 D_80069E22 FAR_DATA;
void FreeHelperObject(void);
void SetEffectMode(int a);
void StoreStartPos(u32 a, u32 b, int c);
void SetLoadingProgress(int step);            /* progress marker of the load screen */
void ResetMapContexts(u32 level);
void LoadLevelSoundConfig(int id);
void ReleaseAllMapObjects(void);
void EmptyActorFunc(u32 level);
void UpdateMapFileSlots(u32 level);
void SetCurrentCameraBlock(void *a);
void SetupViewAngleTable(u32 level);
void FinishLoadingScreen(void);
/* The callee ignores or takes more arguments than its (older) prototype says; same functions, wider prototypes. */
void LoadScreenHandler3(u32 flags, u32 id, u32 level) __asm__("LoadScreenHandler");
void MAP_LevelDataBND_Setup32(u32 level) __asm__("LoadLevelDataFile");
void CMAP_func1(u32 level) __asm__("LoadCmapFile");
void TextureHandler1(u32 level) __asm__("TextureHandler");
/* ---- frame (RunGameFrame) ---- */
extern u32 RootCounterSamples[] FAR_DATA;        /* profiling counters: pairs (time, total) of the frame sections */
extern u32 D_80083FD0 FAR_DATA, D_80083FD4 FAR_DATA, D_80083FD8 FAR_DATA, D_80083FDC FAR_DATA;
extern u32 D_80083FF0 FAR_DATA, D_80083FF4 FAR_DATA;
extern u32 D_80084000 FAR_DATA, D_80084004 FAR_DATA, D_80084008 FAR_DATA, D_8008400C FAR_DATA;
extern u32 D_80084010 FAR_DATA, D_80084014 FAR_DATA, D_80084018 FAR_DATA, D_8008401C FAR_DATA;
extern u32 SavedStackPointer FAR_DATA;          /* the stack pointer saved while a section runs on the scratchpad stack */
extern u16 D_800D2A9A FAR_DATA;
extern u8 D_800D1108 FAR_DATA;
u32 SetSp(u32 sp);
void DrawMessageBox(int flag);
void SetupMapView(s16 sel);
/* ---- main loop of the game (GameMainLoop) ---- */
extern u8 SceneRecords[] FAR_DATA;         /* 5 byte records per scene index: start values, byte 3 = file index */
extern u8 SceneIndex FAR_DATA;           /* scene index 0..11 */
extern u8 D_800D28B1 FAR_DATA;
extern u16 VisitedEntryCount FAR_DATA;
extern u32 D_800D0F80 FAR_DATA;          /* VSync mode of the main loop */
extern const char *DemoText FAR_DATA;  /* text shown while the demo runs */
extern u16 D_80082B78 FAR_DATA;
extern u16 D_80082B8E FAR_DATA;
extern u32 RenderCommandStats[] FAR_DATA;        /* word 0 of the render core: command counter */
u32 PollControllers(u32 mask, u32 wait);
void WaitForControllers(u32 mask);
void KeepMaxTimeCounters(void);
int ReturnZeroStub3(AssetEntry *e, void *buf, u32 size) __asm__("ReturnZeroStub");
extern u8 GlobalByteTable[] FAR_DATA;
void SetTextOption(u32 a);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
u32 SetCurrentFontWindowIfAllowed(u32 a);
void UpdateScreenTransition(void);
void StartPadReplay(s16 idx, void *buf, u32 size);
void StartPadRecording(s16 idx, void *buf, u32 size);
void EndPadRecording(s16 idx);
void EndPadReplay(s16 idx);
void *FindObjectInBox(void *pos, void *list, int a, u32 b);
extern const u8 D_8008D048[] FAR_DATA;
extern u16 D_80082B64 FAR_DATA, D_80082B66 FAR_DATA, D_80082B5E FAR_DATA;
extern u8 D_80082B51 FAR_DATA, StickXByte FAR_DATA;
extern void *D_800CF09C FAR_DATA;
void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);
u32 LookupActorCell(void *unused, Actor *a, const void *unused2);
extern s32 MoveStepX FAR_DATA, MoveStepY FAR_DATA, MoveStepZ FAR_DATA;     /* distance moved by MoveActorOfSlot */
/* An object with a model pointer and three hit points (enemies, vehicles); only what the hit tests read. */
typedef struct HitObj {
    u8 pad00[0x34];
    const u8 *model;             /* 0x34: model data (halfword 0x1C = width, 0x1E = height) */
    u8 pad38[0x48 - 0x38];
    Vec3 pts[9];                 /* 0x48: nine points (stride 0x10); the last three (0xA8) are the hit points */
} HitObj;
FileSlot *RewindListCursor(void *cursor);
FileSlot *AdvanceListCursor(void *cursor);
int GetGroundDistanceShifted_1(const Vec3 *pos) __asm__("GetGroundDistanceShifted");
int GetGroundDistance(const Vec3 *a, const Vec3 *b, Vec3 *out);
void ApplyHit(Fsm *target, Fsm *src, int a, int b);
#define FLD32(p, off) (*(u32 *)((u8 *)(p) + (off)))
#define FLD16(p, off) (*(u16 *)((u8 *)(p) + (off)))
#define FLD8(p, off) (*(u8 *)((u8 *)(p) + (off)))
#define FLDP(p, off) (*(void **)((u8 *)(p) + (off)))
extern const u8 D_8008D03C[] FAR_DATA, D_8008D078[] FAR_DATA, D_8008D090[] FAR_DATA, D_8008D0A0[] FAR_DATA;
FileSlot *FindObjectNearPoint(Actor *a, void *list, Vec3 *q);
u32 IsEnemyDeadOrMissing(Fsm *s);
void GetObjectVisibility_NoArg(void) __asm__("GetObjectVisibility");
void FreeModelLists(void);

/* ---- event / trigger records (text_800BED5C) ---- */
/* One event record (14 bytes, 200 in EventRecords). flags: bits 3..5 = mode, bits 9..11 = kind, 0x1000 = fired, 0x2000 = armed,
 * 0x8000 = disabled. */
typedef struct EventRecord {
    u16 flags;                   /* 0x00 */
    u8 b02;                      /* 0x02: sub type / selector */
    u8 b03;                      /* 0x03: selector (matched by the search functions) */
    u8 pad04;
    u8 group;                    /* 0x05: index into EventGroups, 0xFF = none */
    u8 pad06[4];
    u8 b0A;                      /* 0x0A */
    u8 b0B;                      /* 0x0B: bit 7 set when fired */
    u8 b0C;                      /* 0x0C: 0xFF = no condition */
    u8 pad0D;
} EventRecord;
/* A group of up to four events (12 bytes, 50 in EventGroups). The low byte of an entry is the event id (0xFF = empty). */
typedef struct EventGroup {
    u16 f00;
    u16 ent[4];                  /* 0x02 */
    u16 flags;                   /* 0x0A: bits 0..2 = number of matches needed, 0x10 = skip, 0x20 = complete, 0x40 = done */
} EventGroup;
typedef struct EvPos { u8 x, y; u16 w; } EvPos;   /* 4 byte records of EventPositions */
extern EventRecord EventRecords[] FAR_DATA;
extern EventGroup EventGroups[] FAR_DATA;
extern EvPos EventPositions[] FAR_DATA;
extern u8 EventOrder[] FAR_DATA, D_800D1BA0[] FAR_DATA, D_800D1B9F[] FAR_DATA;
extern u8 D_800D1B96 FAR_DATA, D_800D1B97 FAR_DATA, D_800D1B98 FAR_DATA, D_800D1B99 FAR_DATA, D_800D3DB0 FAR_DATA;
extern u8 D_800D291B FAR_DATA;
extern u16 LastLoadedClueLevel FAR_DATA;
extern AssetEntry D_80061CD8 FAR_DATA;
extern char ClueSourceName[] FAR_DATA;   /* source file name of the clue loader (assert strings) */
extern char D_8008F510[] FAR_DATA;   /* sprintf format of the clue sub file name */
u16 MapEventIdToIndex(u32 id);
u16 LookupLevelPair(u32 a, u16 *x, u16 *y);
void CopyBytes(void *dst, const void *src, u32 n);
EventRecord *GetEventRecord(u16 id);
EventGroup *GetEventGroup(u16 id);
void GetEventMapPosition(u16 id, s16 *x, s16 *y);
u16 GetEventPositionHalfword(u16 id);
u16 CanStartEvent(u16 id);
u16 IsEventReadyToArm(u16 id);
u16 ArmEvent(u16 id);
u16 PickBestMatchingGroup(const u16 *arr, u16 *out);
void ResetKind6Event1B(void);
void SaveEventState(u8 *dst);

/* ---- text_800C0530: info screen (cursor, hint text) and the path node graph ---- */
/* A hint record (54 bytes, table HintRecords): a text index and two sprite entries. */
typedef struct HintRec {
    u16 f00;                     /* 0x00: text index into TextStrings, 0 = none */
    u8 pad02[0x16 - 0x02];
    struct HintEnt {
        u16 id;                  /* 0x16: sprite id, 0 = none */
        s16 x, y;                /* 0x18 */
        u16 w;                   /* 0x1C */
    } ent[2];
    u8 pad26[0x36 - 0x26];
} HintRec;
extern HintRec HintRecords[] FAR_DATA;
/* A menu with a cursor (CursorMenu): only the cursor position and the picked entry are known. */
typedef struct MenuCursor {
    u8 pad00[0x1A];
    s16 x, y;                    /* 0x1A */
    u8 pad1E[4];
    s16 sel;                     /* 0x22: id of the entry under the cursor, 0xFF = none */
} MenuCursor;
extern MenuCursor CursorMenu FAR_DATA;
/* The table the loaded overlay-5 code returns (Overlay5FunctionTable). */
typedef void (*Ovl5Fn00)(u16 level);
typedef void (*Ovl5Fn04)(void);
typedef void (*Ovl5Fn08)(void);
typedef u32 *(*Ovl5Fn0C)(void);
typedef void (*Ovl5Fn10)(int a);
typedef struct Ovl5Vtbl {
    Ovl5Fn00 run;                /* 0x00 */
    Ovl5Fn04 clear;              /* 0x04 */
    Ovl5Fn08 f08;                /* 0x08 */
    Ovl5Fn0C f0C;                /* 0x0C: returns the cell table handed to DrawOverviewMap */
    Ovl5Fn10 f10;                /* 0x10 */
} Ovl5Vtbl;
extern Ovl5Vtbl *Overlay5FunctionTable FAR_DATA;
extern AssetEntry Overlay5Asset FAR_DATA;
extern u8 D_800D1D1E[] FAR_DATA;
extern s16 D_800D1D16 FAR_DATA, D_800D1D18 FAR_DATA;
extern s16 PanelSlidePhase FAR_DATA;
extern u32 StartPosX FAR_DATA, StartPosZ FAR_DATA;
extern const char *TextStrings[] FAR_DATA;
extern const char *D_80071EA8 FAR_DATA, *D_80071EAC FAR_DATA, *D_80071EB0 FAR_DATA, *D_80071EB4 FAR_DATA;
extern const char D_8008F624[] FAR_DATA, D_8008F62C[] FAR_DATA, D_8008F634[] FAR_DATA, D_8008F63C[] FAR_DATA;
extern u16 WalkButtonMask FAR_DATA, D_80082B76 FAR_DATA, D_80082B74 FAR_DATA;
extern u32 D_80083FF8 FAR_DATA, D_80083FFC FAR_DATA;
extern u8 EnemyAlertMode FAR_DATA, GraphMarkByte FAR_DATA, GraphCount FAR_DATA, D_800D2122 FAR_DATA;
extern void *GraphList[] FAR_DATA;
extern u32 EncounterTable[] FAR_DATA;
extern FileSlot *EncounterSlot FAR_DATA;
extern void *D_800D210C FAR_DATA;
/* 12 byte record per kind of a map object (MapObjectKindRecords). */
typedef struct KindRec {
    u8 b00;
    u8 pad01[3];
    u32 w04;
    u32 w08;
} KindRec;
extern KindRec MapObjectKindRecords[] FAR_DATA;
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
extern u32 SavedOrderingTable FAR_DATA;       /* saved ordering table pointer while a quad picture is drawn */
extern char D_8008F518[] FAR_DATA;    /* source file name of the picture drawer (assert strings) */
void DrawModelAsPicture(int a, int b, int c, int d);
void SetFontWindowColour(u32 index, u8 r, u8 g, u8 b);
u32 SetCurrentMenu(void *menu);
void PushMenu(int unused, u32 menu);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void SetCurrentLevelId(int a);
void DrawHintRecord(u16 id);
int GetCursorStep(int a, u32 b);
void SetupEncounter(Actor *a);

/* ---- ovl2_cameras ---- */
extern char CameraSourceName[] FAR_DATA;       /* file name for asserts of the camera code */
extern u32 SecondCameraObject FAR_DATA;          /* request of the second camera slot */

/* ---- ovl2_text_800A6388: option / debug menu, saved settings, camera block ---- */
/* Camera block (request of the camera file slots, 0x8C bytes); only the fields used so far. */
typedef struct CameraBlock {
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
} CameraBlock;

typedef void (*PauseDrawFn)(u32 a, s32 b);
typedef s32 (*PauseInitFn)(void);
/* One line of the debug menu (0x1C bytes, table DebugMenuLines, 4 entries). */
typedef struct PauseEnt {
    u32 *obj;                    /* 0x00: pointer to the value shown */
    PauseDrawFn draw;            /* 0x04 */
    PauseInitFn init;            /* 0x08: called when cur differs from prev; returns the new value */
    s32 cur;                     /* 0x0C */
    s32 prev;                    /* 0x10 */
    s32 min, max;                /* 0x14, 0x18 */
} PauseEnt;
extern PauseEnt DebugMenuLines[] FAR_DATA;
extern s16 MenuLineY FAR_DATA;          /* y of the line being drawn */
extern s16 DebugMenuCounter FAR_DATA, D_800D1292 FAR_DATA;
extern s16 DebugPage FAR_DATA;
extern u8 DebugPageEnabled[] FAR_DATA;         /* 0x11 enable flags of the menu pages */
extern const char *DebugMenuLabels[] FAR_DATA;
extern u16 LevelNumberTable[] FAR_DATA;
extern u16 D_800D2ACA FAR_DATA, D_800D2ACC FAR_DATA, D_800D2AC8 FAR_DATA;
extern u32 D_800D12D4 FAR_DATA;
extern char *NumberReaderCursor FAR_DATA;        /* cursor of the number reader ReadNextDecimal */
extern u8 CharClassTable[];                  /* character class table, bit 4 = digit */
extern u16 PadMaskPrevious FAR_DATA, PadMaskNext FAR_DATA, PadMaskDown FAR_DATA, PadMaskUp FAR_DATA;
extern u16 D_80082B7E FAR_DATA;
extern u16 OptionsChangedBits;
extern char D_8008E328[] FAR_DATA, D_8008E330[] FAR_DATA, D_8008E33C[] FAR_DATA, D_8008E344[] FAR_DATA;
extern char D_8008E350[] FAR_DATA, D_8008E354[] FAR_DATA;
extern char D_8008E498[] FAR_DATA, D_8008E4E0[] FAR_DATA;
extern char D_8008E4AC[] FAR_DATA, D_8008E4B4[] FAR_DATA, D_8008E4BC[] FAR_DATA, D_8008E4C4[] FAR_DATA;
extern char D_8008E4CC[] FAR_DATA, D_8008E4D4[] FAR_DATA, D_8008E4D8[] FAR_DATA;
extern char D_8008E360[] FAR_DATA, D_8008E368[] FAR_DATA, D_8008E378[] FAR_DATA, D_8008E388[] FAR_DATA, D_8008E398[] FAR_DATA, D_8008E3A0[] FAR_DATA, D_8008E3AC[] FAR_DATA, D_8008E3BC[] FAR_DATA, D_8008E3C8[] FAR_DATA, D_8008E3D4[] FAR_DATA, D_8008E3E4[] FAR_DATA, D_8008E3F0[] FAR_DATA, D_8008E400[] FAR_DATA, D_8008E414[] FAR_DATA, D_8008E428[] FAR_DATA, D_8008E438[] FAR_DATA, D_8008E448[] FAR_DATA, D_8008E454[] FAR_DATA, D_8008E464[] FAR_DATA, D_8008E470[] FAR_DATA, D_8008E478[] FAR_DATA, D_8008E480[] FAR_DATA, D_8008E488[] FAR_DATA, D_8008E490[] FAR_DATA;
void SetMusicVolume(u16 volume);
void SetChannelVolumeScale(u16 volume);
void SelectPadLayout(u16 a);
void SetColourScale(u8 v);
u8 GetColourScale(void);
void SetDebugLineIndex(int a);
void SendConsoleLinesToHook(u32 count);
void PrintVramMapCompact(void);
int atol(const char *s);
void SaveSoundVideoSettings(u8 *slot);

/* ---- ovl2_text_800A73C8: camera code ---- */
extern void *CurrentCameraBlock FAR_DATA;        /* the current camera block */
extern s32 RenderCameraPosition[] FAR_DATA;        /* render camera position x, y, z */
extern char D_8008E50C[] FAR_DATA, D_8008E548[] FAR_DATA, D_8008E554[] FAR_DATA, D_8008E570[] FAR_DATA, D_8008E58C[] FAR_DATA;
extern u8 D_800D28B8 FAR_DATA;
void RotateVectorByAnglesAdd(const void *rot, const void *in, const void *pos, void *out);
void SetupCameraFromActorAndJump(CameraBlock *c, Actor *src, const u16 *rot, const void *m);
extern u16 RequestedCameraMode FAR_DATA;          /* the camera mode that the game asked for (0x40 = automatic) */
extern s32 ZeroVector[] FAR_DATA;        /* zero vector */
s16 GetDirectionAngleXZ(const void *a, const void *b);
int ApproxDistanceXZ(const void *a, const void *b);
int GetDistanceXZ(const void *a, const void *b);
void ClearSoundSlot(u8 *p);
void PlaySoundAtSource(const s32 *pos, int a, u8 *b, int c);
void StopSourceSoundInSlot(const s32 *pos, int a, u8 *b);
void ResetCameraModes(CameraBlock *c);
s16 GetCameraYawSpeed(void);
int GetBlockFloorHeight(const u8 *rec, int x, int z);
int GetBlockCeilingHeight(const u8 *rec, int x, int z);
extern char D_8008EA44[] FAR_DATA;
extern s32 PlatformSpeeds[] FAR_DATA;        /* platform speeds */
extern const u8 CumulativeChanceRows[] FAR_DATA;   /* 7 byte rows of cumulative percentages */
extern const s16 DirectionBaseAngles[] FAR_DATA;  /* base angles of the direction codes */
extern const s32 D_8008EAC4[] FAR_DATA, D_8008EAD4[] FAR_DATA;
extern u32 SavedStartPositionX FAR_DATA, SavedStartPositionY FAR_DATA, SavedStartPositionZ FAR_DATA;
extern u16 SavedStartYaw FAR_DATA, D_800D12E8 FAR_DATA;
extern s32 PlayerDistance FAR_DATA;
extern s16 PlayerAngle FAR_DATA, PlayerAngleDifference FAR_DATA;
extern u8 PlayerAngleDirection FAR_DATA, ObjectYawDirection FAR_DATA, ActorYawDirection FAR_DATA;
extern const s16 D_800D2B44[] FAR_DATA;
extern u32 D_800D29B4 FAR_DATA;
extern u8 D_800D28FA FAR_DATA;
u32 GetObjectVisibility(void *obj) __asm__("GetObjectVisibility");
u8 AngleToDirectionNumber(int a);
int ApproxDistance2D(int dx, int dz);
void StopAllSourceSounds(void *p);
void CreatePlatforms(MapObj *L);
void StoreStartPositionToSave(void *a);
u8 GetStartVariant(void);
void RegisterActorInCell2(Actor *a, int b) __asm__("RegisterActorInCell");
extern u8 VehicleKindRecords[] FAR_DATA;
extern u8 D_800D1300[] FAR_DATA;
extern char D_8008EAE4[] FAR_DATA;

/* ---- moving platforms / lifts (overlay2/vehicle.c) ---- */
/* Entry of the platform table of a map object (MapObj.plats, 20 bytes). */
typedef struct PlatEnt {
    struct FileSlot *slot;       /* 0x00: the PlatformState slot, NULL until CreateLift made one */
    u16 x, z;                    /* 0x04: start position inside the map block (low bits of the world position) */
    u16 lo, hi;                  /* 0x08: lower and upper height */
    u8 bx, bz;                   /* 0x0C: block size in cells (x, z) */
    u8 dmg;                      /* 0x0E: damage argument of ApplyHit */
    u8 flags;                    /* 0x0F: 1 = hits, 0x40 = carries the player, bit 5 = argument of MarkMapCellBlock */
    u8 counter;                  /* 0x10: event counter */
    u8 model;                    /* 0x11: model number - 0x160, 0xFF = none */
    u8 speedIdx;                 /* 0x12: index into PlatformSpeeds for speed kind 0 */
    u8 height;                   /* 0x13: start height in units of 32 */
} PlatEnt;
/* The object of a platform (FileSlot.obj / request of the PlatformState slot). It starts like an Actor. */
typedef struct PlatObj {
    s32 x, y, z;                 /* 0x00 */
    u8 pad0C[4];
    s16 f10, f12, f14;           /* 0x10 */
    u16 pad16;
    s16 f18;                     /* 0x18 */
    s16 speed;                   /* 0x1A: vertical speed */
    s16 f1C;                     /* 0x1C */
    u16 pad1E;
    s16 f20, f22, f24;           /* 0x20 */
    u16 pad26;
    s16 f28, f2A;                /* 0x28 */
    MapObj *map;                 /* 0x2C: the map object the platform belongs to */
    u8 pad30[4];
    PlatEnt *ent;                /* 0x34 */
    u8 *rec;                     /* 0x38: map block record under the platform */
    u8 pad3C[2];
    u8 snd[2];                   /* 0x3E: sound slot (ClearSoundSlot / PlaySoundAtSource) */
    s32 target;                  /* 0x40: target height */
} PlatObj;

/* ---- ovl2_vehicle: the vehicle (Batmobile / bike) state block; only the fields used so far ---- */
typedef struct VehicleSub {          /* the block behind Vehicle.f34 (dimensions of the vehicle?) */
    u8 pad00[0x1C];
    s16 f1C;                     /* 0x1C */
    u16 pad1E;
    s16 f20;                     /* 0x20 */
} VehicleSub;
typedef struct Vehicle {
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
    VehicleSub *f34;                 /* 0x34 */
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
    u8 bDD;                      /* 0xDD: kind (GetObjectVisibility, speed tables) */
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
} Vehicle;
#define VEH_F114(v) (*(u32 *)&(v)->f114lo)
extern u32 CurrentVehicleMode FAR_DATA;
extern u16 D_80010002[] FAR_DATA;        /* cell table words at 0x80010000, this is the upper halfword of word 0 */
extern u8 VehicleTargetTable[] FAR_DATA;

extern char VehicleSourceName[] FAR_DATA;        /* source file name of the vehicle code (assert strings) */
extern u8 D_8008EC94[] FAR_DATA;
extern const s16 RelativePlacementOffset[] FAR_DATA;  /* 8 bytes: an offset vector (3 halfwords) for PlaceActorRelativeTo */
extern u32 SteeringInputMask FAR_DATA;          /* bit mask of the input directions seen by ApplySteeringFeedback */
int GetGroundDistanceShifted(const void *a, const void *b) __asm__("GetGroundDistanceShifted");
s16 StartObjectLoopSound(void *obj, int kind);
void PlayEffectSound3B(const void *pos);
void PlayEffectSound3A(const void *pos);
void PlayEffectSound3C(const void *pos);
void UpdateObjectLoopSound(void *obj);
struct AnimRec;
extern s16 CrashSceneTimer FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
s32 NormalizeVectorExact(Vec3 *v);
int SquareRoot0(int a);
void BreakModelIntoDebris(void *a, void *b);
FileSlot *CreateEffectEmitter(void *a, int b);
typedef struct SVec { s16 vx, vy, vz, pad; } SVec;     /* PsyQ SVECTOR */
extern u8 CornerPoints[] FAR_DATA;         /* 4 records of 16 bytes: the corner points of the vehicle */
extern s16 D_800D2DCC FAR_DATA;
void VectorNormalSS(const void *v0, void *v1);
int ratan2(int y, int x);
s16 GetAngleDifference(int a, int b);
int catan(int v);
u8 LookupDirectionByte(u32 index);
FileSlot *SpawnProjectile(Vehicle *v, int a, s32 *pos, int type);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void VectorNormal(Vec3 *v0, Vec3 *v1);
extern Vec3 UpDirection FAR_DATA;         /* a constant direction vector (up?) */
typedef struct VehicleSpawn {                /* rows of VehicleSpawnRows (4 bytes) */
    u16 kind;
    u8 mode;
    u8 pad3;
} VehicleSpawn;
extern VehicleSpawn VehicleSpawnRows[] FAR_DATA;

/* ---- ovl2_player: the player actor handler and the player slots ---- */
extern FileSlot *PlayerSlots[8] FAR_DATA;     /* player slots (0 = free) */
extern void *PlayerFilesBuffer FAR_DATA;            /* buffer for the player files */
extern u8 D_800CFF44[] FAR_DATA;
extern char PlayerFileNames[] FAR_DATA;           /* 3 x 0x60 byte records, the first bytes of each are a file name */
extern u8 D_800D28C9 FAR_DATA, D_800D28CA FAR_DATA, D_800D28CB FAR_DATA;
extern u32 MarkedBitSet[] FAR_DATA;            /* bit set */
extern const u8 PlayerSourceName[] FAR_DATA, D_8008D1A0[] FAR_DATA;
void AllocSfxSpuMemory(u32 size);
MocapObj *ReleaseFirstActiveActor(void);
void ResetActor(MocapObj *a);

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
extern u8 ClockSeconds FAR_DATA;
extern const u8 D_800CF0A8[] FAR_DATA;
extern u16 StickDpadBits FAR_DATA;
extern const u16 PadMaskIndexByKey[] FAR_DATA;      /* pad button mask index by script key */
typedef void (*ScriptFn)(Actor *a, int b, int c);
extern ScriptFn ScriptCommandHandlers[] FAR_DATA;   /* handlers of the script command 0x500 */
extern s32 StickMoveScaleX FAR_DATA, StickMoveScaleY FAR_DATA;
extern s16 D_800CFF00 FAR_DATA;
extern u16 WalkButtonMask FAR_DATA;
void PlaySoundWithPitchSpread(const s32 *p, int b, int c, int d);
void StopSourceSound(const s32 *p, int b);
void ResetActorsAndRecords(void);
FileSlot *SpawnProjectileForActor(Actor *b, Actor *a, void *pos, int kind) __asm__("SpawnProjectile");
int StartActorAnimation(MocapObj *a, u32 id);
int StartActorAnimationAtSpeed(MocapObj *a, u32 id, u32 speed);
int SetActorAnimationMovement(MocapObj *a, u32 id, u32 speed);
void PlayRandomSoundFromTable(const void *pos);
void CountDownSpecialCharge(ActorDef *def);
void EmptyActorFunc2(void);
extern u16 D_800D2FDA FAR_DATA, D_80082B4C FAR_DATA, D_80082B58 FAR_DATA, D_800CFF40 FAR_DATA;
extern u8 StickYByte FAR_DATA;
extern s32 D_800CFF38 FAR_DATA;

/* effect particle (0x2C bytes) of the player slide / landing dust */
typedef struct Particle {
    s16 x, y, z;                 /* 0x00: offset from the player */
    u16 f06;                     /* 0x06 */
    u16 f08;                     /* 0x08 */
    u16 f0A;                     /* 0x0A */
    u16 f0C;                     /* 0x0C */
    u16 f0E;                     /* 0x0E */
    s16 f10, f12;                /* 0x10 */
    u16 f14;                     /* 0x14 */
    u16 f16;                     /* 0x16 */
    u8 r, g, b, pad1B;           /* 0x18 */
    s16 f1C, f1E, f20;           /* 0x1C */
    u16 f22;                     /* 0x22 */
    u32 f24;                     /* 0x24 */
    u8 b28, b29;                 /* 0x28 */
    u16 flags;                   /* 0x2A: bit 2 = started */
} Particle;
typedef struct SlotList {
    FileSlot *head;              /* 0x00 */
    FileSlot *last;              /* 0x04 */
    FileSlot *cur;               /* 0x08: cursor of the walkers */
} SlotList;
extern s32 SpeedDecay FAR_DATA, D_800CFEF0 FAR_DATA, D_800CFEF4 FAR_DATA, TurnSpeed FAR_DATA, D_800CFEFC FAR_DATA;
extern s32 CameraPanStepX FAR_DATA, CameraPanStepY FAR_DATA, D_800CFF14 FAR_DATA, D_800CFF18 FAR_DATA, D_800CFF1C FAR_DATA, D_800CFF20 FAR_DATA;
extern s32 D_800CFF24 FAR_DATA, D_800CFF28 FAR_DATA, D_800CFF2C FAR_DATA, D_800CFF30 FAR_DATA, D_800CFF3C FAR_DATA, D_800CFF78 FAR_DATA;
extern u16 CameraPanOffsets[] FAR_DATA;
extern s16 D_800CFF7E FAR_DATA;
extern u8 D_800CFF7C FAR_DATA, D_800D26B3 FAR_DATA;
extern u16 DeathSequenceState FAR_DATA, D_800CFFE4 FAR_DATA, D_800CFFE6 FAR_DATA;
extern const s16 D_800CFFA4[] FAR_DATA, D_800CFFC8[] FAR_DATA, D_800CFF80[] FAR_DATA, D_800CFFD8[] FAR_DATA, D_800CFF94[] FAR_DATA;
extern const s16 D_800CFFE0[] FAR_DATA, D_800CFF88[] FAR_DATA, D_800CFFDC[] FAR_DATA;
extern const u8 D_800CFDCC[] FAR_DATA, D_800CFA4C[] FAR_DATA, D_800CFCEC[] FAR_DATA, D_800CF6CC[] FAR_DATA, D_800CF84C[] FAR_DATA;
extern u32 D_800CF2E0 FAR_DATA;
extern const u8 D_800CFB4C[] FAR_DATA;
extern const u8 D_8008D288[] FAR_DATA;
extern u16 PendingCommand FAR_DATA, D_80082B66 FAR_DATA;
extern const u8 D_800D1110[] FAR_DATA;
extern u32 D_800D15B8 FAR_DATA;
void PlayerJumpStart(Actor *a, Actor *b);
void ClearMusicState(void);
u32 GetEffectMode(void);
void EndMuzzleFlash(void *obj);
void UpdateParticleChain(void *list, u32 (*fn)(Particle *));
FileSlot *CreateMuzzleFlash(void *obj, int a);
void SetCameraTargetActor3(s32 a, s16 *b, const void *c) __asm__("SetCameraTargetActor");
void StartActorMovement(u8 *a);
int StepActorAnimation(u8 *a);
int StartActorAnimationList(MocapObj *a, const u16 *list);
void SplitActorPositionAccumulators(MocapObj *a, s16 *out);
void RunPlayerCommandQueue(Fsm *f, Actor *a, Actor *b);
extern const u8 D_8008FDB4[] FAR_DATA;
void SaveActorKindRecords(u8 *base);
u32 GetPlayerWord(void);
void LowerComboStep(void);
void SetObjectField14(u8 *a, const u16 *tab);
extern u16 PlayerWord FAR_DATA, PlayerFlagWord FAR_DATA, ComboStepCounter FAR_DATA, ComboRepeatCounter FAR_DATA;
extern u8 ComboHistoryPosition FAR_DATA;
extern u16 ComboHistory[] FAR_DATA, ComboStepList[] FAR_DATA, ComboInput[] FAR_DATA;
extern const u32 ComboStepTables[] FAR_DATA;
extern s16 D_80069E82 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
extern const u8 D_8008D310[] FAR_DATA, D_8008D384[] FAR_DATA, D_8008D390[] FAR_DATA;
void ChangeSpawnKindWithFade(int type);

/* ---- ovl2_enemies: enemies (list of scene objects, sorting, per kind tables) ---- */
extern char EnemySourceName[] FAR_DATA;       /* source file name of the enemy code (assert strings) */
extern u8 *EnemyRecordTable FAR_DATA;          /* table of 210 byte records (one per level / kind), halfwords at 0x8C */
extern u16 DefaultEnemyValues[] FAR_DATA;        /* default values of the halfwords at 0x8C of a EnemyRecordTable record */
typedef s8 (*EnemyCmp)(u32 a, u32 b);
void ApplyMatrix(Matrix *m, const s16 *in, Vec3 *out);
int GetDirectionAngleXZ2(const void *a, const void *b) __asm__("GetDirectionAngleXZ");
int GetVehicleModeOf(void *obj) __asm__("GetVehicleMode");
extern PathGraph *LastNumberedGraph FAR_DATA;   /* the path graph whose numbering RebuildNodeNumbering built last */
extern u32 D_800D29BC FAR_DATA;
extern u8 D_800D15D8[] FAR_DATA;         /* table of 40 byte records (halfword 0 = distance) */
extern u16 GraphNeighbourOffsets[] FAR_DATA;        /* four neighbour cell offsets */
extern u16 D_800D3DD8 FAR_DATA;
extern void *LevelDataBase FAR_DATA;        /* level data base (enemy file goes 0x9800 behind it) */
extern u16 WorldObjectCount FAR_DATA;          /* number of world objects */
extern u8 D_8008F720[] FAR_DATA, D_8008F6CC[] FAR_DATA, D_8008F708[] FAR_DATA;
u32 GetEnemyRecordValue(void *obj);
void PlaySoundFromSource(void *obj, int a);
int StartObjectScript(void *obj, void *p, u32 c);
u16 IsInMissionProgressWindow(u32 a, u32 len);
extern u8 D_800D2110 FAR_DATA;

/* ---- text_8009B620: screen flashes, minimap, HUD (OVERLAY2 0x8009B620-0x800A4600) ---- */
/* One screen flash / colour fade record (20 bytes, table FlashRecords): random colour ranges and a timer. */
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
extern FlashRec FlashRecords[] FAR_DATA;
typedef struct IdEnt { u16 id, pad; } IdEnt;
extern IdEnt ActorIdTable[] FAR_DATA;
extern s32 NearClipDistance FAR_DATA, HudRightPicture FAR_DATA, HudLeftPicture FAR_DATA;
extern s16 HudBlendValue FAR_DATA;
extern s16 MinimapCenterX FAR_DATA, MinimapCenterZ FAR_DATA, PanelSlideStep FAR_DATA, PanelSlidePhase FAR_DATA;
typedef void (*MapScrollCb)(void);
extern MapScrollCb MinimapScrollCallback FAR_DATA;

extern Rect D_800D08EC FAR_DATA;
extern u8 D_800D08F4[] FAR_DATA;
u8 GetMissionTableByte(void);
u16 GetCurrentLevelId(void);
int GetVectorAngle(int x, int y);
void SetDefaultScreenOffset(void);
extern u8 MissionProgress FAR_DATA;
extern u8 WhiteRgb[] FAR_DATA;
void SetScreenOffset(int x, int y);
extern u32 PrimitiveBufferCursor FAR_DATA, PrimitiveBufferEnd FAR_DATA, PrimitiveCount FAR_DATA;
extern u8 AreaVariant[] FAR_DATA, CurrentLevelNumber[] FAR_DATA, EffectModeBits[] FAR_DATA;
extern s16 HudPictureIndices[] FAR_DATA;
extern u8 HudMessageTimer FAR_DATA, HudMessageId FAR_DATA;
extern u8 D_800D0704[] FAR_DATA, D_800D0708[] FAR_DATA, D_800D070C[] FAR_DATA, D_800D0710[] FAR_DATA;
extern u8 *HudMessageColours FAR_DATA;
extern s16 HudBoxRows[] FAR_DATA;
extern u32 CurrentOrderingTable FAR_DATA;
extern s16 D_800D074C[] FAR_DATA;
extern s8 D_800D08F8[] FAR_DATA;
extern u8 ClockHours FAR_DATA, ClockMinutes FAR_DATA;
extern s16 HudPictureBlocks[] FAR_DATA;
extern const char IntFormat[] FAR_DATA;                 /* "%d" */
extern u8 D_800D0900[] FAR_DATA, D_800D0904[] FAR_DATA, D_800D2919 FAR_DATA, D_800D291A FAR_DATA;
extern s16 D_800D07A0[] FAR_DATA;
extern u8 D_800D0908[] FAR_DATA;
extern u16 HudGaugeValue FAR_DATA;
extern u16 HudBoxIds[] FAR_DATA;
extern s16 D_800D3E30 FAR_DATA;
extern s16 D_800D0788[] FAR_DATA;
/* One entry of a HUD list menu (0x1C bytes). */
typedef struct HudItem {
    u16 flags;                   /* 0x00: bit 0 = shown, bit 1 = has value, bit 2 = selected */
    u16 text;                    /* 0x02: index into the text table TextStrings */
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

/* ---- text_8009B620 part 2: HUD item lists ---- */
extern HudMenu FirstListMenu FAR_DATA, SecondListMenu FAR_DATA;
extern s16 PanelTextIndices[] FAR_DATA;                         /* 3 text indices per entry */
extern Rect D_800D0930 FAR_DATA;
extern u8 D_800D0938[] FAR_DATA;
extern s16 PaneScrollStep FAR_DATA;
void SelectFirstListEntry(void *a);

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
extern HudLine GaugeColumnLines[] FAR_DATA;
extern const char *D_80071FD8 FAR_DATA, *D_80071FDC FAR_DATA, *D_80071FE0 FAR_DATA;
extern u16 D_800D2750 FAR_DATA;
extern u32 LevelState FAR_DATA;
void SelectNextListEntry(HudItem *it, HudPane *pane);
void SelectPreviousListEntry(HudItem *it, HudPane *pane);
void PlayEffectSound14(void);

/* ---- text_8009B620 part 3: pane callbacks ---- */
extern s32 GadgetSavedState FAR_DATA, PauseSavedState FAR_DATA;
extern HudMenu ThirdMenu FAR_DATA;
void DisableStickAsDpad(void);
void ClearMenuStack(void);
void ToggleMenuFlag(void);
void PopMenu(int a, int b);
void ResumeSound(void);
extern u16 BackdropLightPhases[2] FAR_DATA;
extern s16 BackdropLightX FAR_DATA, BackdropLightY FAR_DATA, FirstListCount FAR_DATA, SecondListCount FAR_DATA;
extern HudMenu *PreviousMenu FAR_DATA;
extern s16 SineTable[];
HudMenu *GetCurrentMenu(void);
void SetOnlyMenu(HudMenu *m);
void DrawMenu(void *menu, int x, int y);
void RunCurrentMenuInput(void);
extern u32 D_80071ED0 FAR_DATA, D_80071ED4 FAR_DATA, D_80071ED8 FAR_DATA, D_80072010 FAR_DATA, D_80071DD8 FAR_DATA, D_80071DDC FAR_DATA, D_80071EBC FAR_DATA;
extern const char D_8008D40C[] FAR_DATA, D_8008D420[] FAR_DATA, D_8008D438[] FAR_DATA;
extern const char *D_80071E7C FAR_DATA;
void DrawCentredText(int x, char *s);
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);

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
extern GameCmdFn ScriptHandlerTable[] FAR_DATA;  /* handler per opcode 0x00..0x81 */
extern char D_800D29C8[] FAR_DATA;       /* debug text buffer */
extern const char D_8008DE58[] FAR_DATA; /* "%d:%d (%d,%d,%d,%d)..." */
extern u32 MarkedBitSet[] FAR_DATA;
extern u16 MissionLevelTableRound0[] FAR_DATA;        /* 24 level entries of 4 bytes, low byte = level */
extern u8 *CurrentLevelRecord FAR_DATA;          /* current level record, byte 0 = level */
void StartPieceAnimationLoops(void *piece);
void StartPieceScripts(void *piece);
extern u8 D_800D28F7 FAR_DATA;

/* ---- text_8009B620 part 5: pause / sound option menu (0x800A010C..0x800A0BC0) ---- */
extern u8 MainPauseMenu[] FAR_DATA, SoundSubMenu[] FAR_DATA, SpinningModelScale[] FAR_DATA;
extern u16 D_800D05E8 FAR_DATA, SpinningModelId FAR_DATA;
extern s16 D_800D0662 FAR_DATA, SoundMenuCursor FAR_DATA, SoundMenuMode FAR_DATA, SpinningModelTimer FAR_DATA;
extern const char D_8008D454[] FAR_DATA;
extern const char *D_80071FFC FAR_DATA, *D_80072008 FAR_DATA, *D_8007200C FAR_DATA, *D_80071FF8 FAR_DATA, *D_80072004 FAR_DATA;
void PauseSound(void);
extern s16 SpinAngle0 FAR_DATA, SpinAngle1 FAR_DATA, SpinAngle2 FAR_DATA;
extern char *PauseText FAR_DATA;
extern u16 ClockTicks FAR_DATA;
extern u8 MissionsDone FAR_DATA, D_800D287A FAR_DATA, D_800D292F FAR_DATA, D_800D28F6 FAR_DATA, MissionLevelTableRound1[] FAR_DATA, MissionLevelTableRound2[] FAR_DATA, MissionTableBytes[] FAR_DATA, D_800D28C0[] FAR_DATA, D_800D28BE[] FAR_DATA;

/* ---- text_8009B620 part 6: mission tables (0x800A3190..) ---- */
extern u8 CurrentLevelProgress[] FAR_DATA, LevelProgressBytes[] FAR_DATA, LevelVisitCounts[] FAR_DATA, D_800D28F5 FAR_DATA;
extern u16 LevelStateBits[] FAR_DATA;
void UpdateLevelState(void);
void CopyBuffer(void *local, void *buf, int size, u32 mode);
extern u32 RandomTimeStamp FAR_DATA, D_800D276C FAR_DATA, NostalgiaHighScore FAR_DATA;
extern u16 D_800D1BA8 FAR_DATA, D_80082B80 FAR_DATA;
extern s16 WipeBarHeight FAR_DATA, WipeBarPosition FAR_DATA;
extern u8 D_800D1088[] FAR_DATA, D_800D1078[] FAR_DATA, D_800D10A0[] FAR_DATA, D_800D1090[] FAR_DATA;
extern const char D_8008DE80[] FAR_DATA, D_8008DE90[] FAR_DATA, D_8008DE94[] FAR_DATA, D_8008DE98[] FAR_DATA, D_8008DE9C[] FAR_DATA, D_8008DEA0[] FAR_DATA,
    D_8008DEA8[] FAR_DATA, D_8008DEB0[] FAR_DATA, D_8008DF40[] FAR_DATA, D_8008DF4C[] FAR_DATA, D_8008DF54[] FAR_DATA;
void LoadGameProgress(void *buf);
void SaveGameProgress(u8 *buf);
void QueueGouraudQuadColours3(const void *r, const void *rgb, int unused) __asm__("QueueGouraudQuadColours");
extern u8 D_800D28AA FAR_DATA, D_800D28AB FAR_DATA, D_800D28AC FAR_DATA, D_800D28AD FAR_DATA, D_800D28AE FAR_DATA, D_800D28AF FAR_DATA, D_800D28B0 FAR_DATA;
extern u8 D_800D28B4 FAR_DATA, D_800D28B5 FAR_DATA, D_800D28B6 FAR_DATA, D_800D28B7 FAR_DATA, D_800D28B8 FAR_DATA, D_800D28B9 FAR_DATA, D_800D28BA FAR_DATA,
    D_800D28BB FAR_DATA, D_800D28CC FAR_DATA;
extern u8 D_800D1060[] FAR_DATA, BackdropTileNumbers[] FAR_DATA;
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
s16 GetSVectorDistance(const s16 *a, const s16 *b, s16 *diff);
extern u32 HelperObject FAR_DATA, ObjectKindSounds[] FAR_DATA;
extern s16 D_800D2B3A[] FAR_DATA;
extern const u8 D_8008ED10[] FAR_DATA;
void StartMusic(u32 a, void *b);
void ReplaceHelperObject(Actor *a);
void FreeHelperObject(void);
void UpdateHelperObject(void);
u32 GetObjectFacingAngle(u8 *o);
void ApplyMatrixSV(void *m, void *in, void *out);
extern u32 CapeColourTables[] FAR_DATA;
extern u8 DefaultTriggerEntry[] FAR_DATA;
void UpdatePieceLights(u8 *piece);
extern u8 D_800D28A1[] FAR_DATA;
extern u8 GlobalLightRecords[] FAR_DATA, LightColourTable[] FAR_DATA, BlendedLightColours[] FAR_DATA, LastBlendColour[] FAR_DATA;
extern u8 D_800D1489 FAR_DATA, D_800D14D9 FAR_DATA, D_800D149D FAR_DATA, D_800D14ED FAR_DATA, D_800D28FB FAR_DATA, D_800D28FA FAR_DATA;
extern u16 LastBlendAmount FAR_DATA;
u8 *BlendGlobalLights(u8 *col, u32 t);
extern u32 LightFlashCursor FAR_DATA;
extern u8 LightFlashTable[] FAR_DATA, LightFlashSaved[] FAR_DATA;
int ApproxDistance3D(const s32 *a, const s32 *b);
extern u32 PickupStateFunctions[] FAR_DATA;
extern const u8 D_8008F320[] FAR_DATA;
extern const u8 D_8008F330[] FAR_DATA, D_8008F33C[] FAR_DATA;
void SpawnPiecePickups(u8 *piece);
extern const u8 D_8008F348[] FAR_DATA, D_8008F354[] FAR_DATA, D_8008F364[] FAR_DATA, D_8008F378[] FAR_DATA;
extern const u8 D_8008F384[] FAR_DATA;
extern u8 ShotDamageRecords[] FAR_DATA, ProjectileKinds[] FAR_DATA;
int ApplyAreaDamage(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z);
extern s32 MoveStepX FAR_DATA, MoveStepY FAR_DATA, MoveStepZ FAR_DATA;
extern u16 ParticleAngleCounter FAR_DATA, EffectCounter FAR_DATA;
extern u32 D_800D15B8 FAR_DATA;
u32 TryIncrementEffectCounter(void);
extern u8 D_800D1B84 FAR_DATA, D_800D1B85 FAR_DATA, D_800D1B86 FAR_DATA, D_800D1B88 FAR_DATA, D_800D1B89 FAR_DATA, D_800D1B8A FAR_DATA;
extern u32 ThrowSoundTick FAR_DATA;
extern u8 D_800D2927 FAR_DATA;
extern u32 D_800D29AC FAR_DATA;
void PlayEffectSound13(u8 *p, int a);
extern u16 D_80082B60 FAR_DATA;
extern s16 GuidedHeading FAR_DATA;
extern u8 D_800D1B91 FAR_DATA, D_800D1B90 FAR_DATA;
extern u16 WindPhase FAR_DATA;
extern s16 EnemyCounter FAR_DATA;
void InitWorldAfterLoad(MapObj *world);
extern u8 D_800D2923 FAR_DATA, D_800D1FC0[] FAR_DATA;
extern u16 BossCounter FAR_DATA;
extern s16 BossValue FAR_DATA;
extern u8 *BossObject FAR_DATA;
void ResetAndActivateActor(MocapObj *p);
extern const u8 BossParticleColours[] FAR_DATA;
int GetNChunkValue(const u16 *p);
u32 GetDistance3D(const s32 *pos, const s32 *p, s32 *out);
void PlayRandomSoundOfThree(u8 *p);
extern u16 D_800D2128[] FAR_DATA;
extern u8 ParticlePool[] FAR_DATA;
extern u8 *ParticleFreeList FAR_DATA;
extern u32 D_800D5438 FAR_DATA;
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
extern u8 ViewMatrix[] FAR_DATA;
extern u8 EmitterDescriptors[] FAR_DATA;
extern u8 SmokeEmitterDescriptors[] FAR_DATA;
void ApplyRotMatrix(s16 *sv, s32 *out);
extern s16 D_800D25AA[] FAR_DATA, D_800D25AC[] FAR_DATA;
long RotTransPers(void *v0, s32 *sxy, s32 *p, s32 *flag);
void MulMatrix(void *a, void *b);
extern u8 D_800D25B8[] FAR_DATA, D_800D2618[] FAR_DATA, D_800D25E8[] FAR_DATA, D_800D2648[] FAR_DATA;
void ApplyRotMatrixLV(void *v, void *out);
extern void *TrailBuffer FAR_DATA;
extern s16 TrailStart FAR_DATA, D_800D267E FAR_DATA;
extern u32 TrailColour FAR_DATA;
extern u8 EnemyBehaviourFunctions[] FAR_DATA;
extern const u8 D_8008F788[] FAR_DATA;
void GetScrollDelta(void *obj, void *out);
void RunActorCommandQueue(int unused, u8 *obj, s32 *pos);

#endif
