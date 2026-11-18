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
    u8 pad38[0x60 - 0x38];
} ActorDef;
extern ActorDef ActorKindTable[] FAR_DATA;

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

extern u32 D_800D2688 FAR_DATA;          /* frame state saved by SaveFrameState (NextMemorySerial) */
extern s32 D_800D2690 FAR_DATA;          /* cache of LookupCachedObjectRecord: block of the last lookup (x, z) */
extern s32 D_800D2694 FAR_DATA;
extern u8 *D_800D2698 FAR_DATA;          /* cached result */
extern u16 PickupDelay FAR_DATA;
extern u16 D_800D26FC FAR_DATA;
extern s16 D_8008D088[] FAR_DATA;        /* initial value of the local offset triple of PushActorFromMapEdge */
extern const u8 D_8008D058[] FAR_DATA;

void FreeDisplayBuffers(void);
void FreeAllPooledSlots(void);
void InitPadPorts(const void *a);
void NormalizeAndClampVector(Vec3 *v);
u16 MoveActorSimpleNonRotNonCollide(MoveReq *req, Actor *a, MoveOut *out);
void RegisterActorInCell(Actor *a);
/* GetMessageOffset ignores its 2nd / 3rd argument, but this overlay passes them (same function, 3 argument prototype). */
int MsgOffset3(const u8 *msg, int x, int z) __asm__("GetMessageOffset");
struct ModelEntry *GetModelEntry(int id);

/* ---- ovl2_gamep1: game play handlers ---- */
extern char D_8008DF64[] FAR_DATA;       /* file name for asserts of the game play code */
extern u8 D_800D0F88[] FAR_DATA;         /* movie descriptors */
extern u8 D_800D0FAC[] FAR_DATA;
extern u8 D_800D103C[] FAR_DATA;
extern u16 D_800D2A98 FAR_DATA;
extern void *GameSlotList FAR_DATA, *D_800D2AA0 FAR_DATA, *D_800D2AA4 FAR_DATA;
extern void *ObjectQueue FAR_DATA, *D_800D2AB0 FAR_DATA, *D_800D2AB4 FAR_DATA, *D_800D2AB8 FAR_DATA;
extern void *VisibleObjectList FAR_DATA, *D_800D2AC0 FAR_DATA;
extern u16 D_80069D8A FAR_DATA;
extern u8 D_800242E0[] FAR_DATA;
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
u16 CreatePlayerSlot(FileCb cb, u32 arg);
void CreateCameraSlots(void);
void func_800A25A8(void);
void func_800A2D10(u32 tick);
void SetupGame(void);
int func_800A43C8(void);
extern u16 CurrentSceneId FAR_DATA;          /* id of the current level / scene */
void ReleaseCarriedObject(void *a, void *b, void *c, int d);
void func_800A3804(u32 a);
void SetVehicleMode(int a);
void ShutdownOverlay5(void);
void func_800CE91C(void);
void FreeEnemyTable(void);
void FreeLevelSfxBank(void);
void LoadFixedTextureSlots(u16 a);
void ClearScreenFxCallback(void);
void ClearSlotList(void *list);
extern u16 D_80082B46[] FAR_DATA;        /* pad state words: [0] = this frame's held buttons, [0x1C] = mask */
extern u16 PadButtons[] FAR_DATA;
extern u16 D_80082B7E FAR_DATA;
extern u16 D_80082B3C FAR_DATA;
extern u16 PauseCountdown FAR_DATA;          /* pause countdown */
void PlaySoundFlat(u32 a);
void InitPadPort(int a);
extern u8 D_8008DF80[] FAR_DATA, D_8008DF88[] FAR_DATA, D_8008DF90[] FAR_DATA, D_8008DF98[] FAR_DATA, D_8008DFA0[] FAR_DATA;
extern TexRecord D_800D10A8[] FAR_DATA, D_800D10C8[] FAR_DATA, D_800D10E8[] FAR_DATA;
int CreateVramSlotTable(u32 size);
void *AllocSlotList(void);
void ClearMapBuffers(void);
void ResetMessageUsage(void);
void func_800A33D4(void);
void PlayerHandler(void);
void VehicleHandler(void);
/* ---- level loading (ChangeLevel) ---- */
extern u32 MapFlags[] FAR_DATA;        /* map flags */
extern u16 D_80069E22 FAR_DATA;
int func_800A23E4(u32 level);
void func_800B3858(void);
void SetEffectMode(int a);
void StoreStartPos(u32 a, u32 b, int c);
void SetLoadingProgress(int step);            /* progress marker of the load screen */
void ResetMapContexts(u32 level);
void LoadLevelSoundConfig(int id);
void func_800A35E4(u32 level);
void ReleaseAllMapObjects(void);
void ReloadClueData(u32 level);
void EmptyActorFunc(u32 level);
void func_800CA5D8(void);
void func_800B8F28(void);
void LoadEnemyData(u32 level);
void UpdateMapFileSlots(u32 level);
void GsSetNearClip_ovl2(u32 a);
void func_8009CA30(int a);
void MovePlayersToStart(u32 level, StartPos *pos);
void PlacePlayerForLevel(u32 level);
int func_8009B978(void);
void SetCurrentCameraBlock(void *a);
void func_800B5EFC(void);
void RunOverlay5(u32 level);
void SetupViewAngleTable(u32 level);
void func_800CE8E4(void);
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
extern u32 D_8006A088 FAR_DATA;          /* the stack pointer saved while a section runs on the scratchpad stack */
extern u16 D_800D2A9A FAR_DATA;
extern u8 D_800D1108 FAR_DATA;
u32 SetSp(u32 sp);
Actor *GetCameraBlock(void);
void CopyCameraToRender(Actor *a);
void EmptyDebugFunc5(void);
void ArrangeObjectsByNode(void);
void func_800B5DAC(void);
void func_800B5E50(void);
void func_800A4334(void);
void func_800CEA8C(void);
void DrawMessageBox(int flag);
void SetupMapView(s16 sel);
/* ---- main loop of the game (GameMainLoop) ---- */
extern u8 D_80061C48[] FAR_DATA;         /* 5 byte records per scene index: start values, byte 3 = file index */
extern u8 D_80069D8C FAR_DATA;           /* scene index 0..11 */
extern u8 D_800D28B1 FAR_DATA;
extern u16 D_800D2136 FAR_DATA;
extern u32 D_800D0F80 FAR_DATA;          /* VSync mode of the main loop */
extern const char *D_80071E28 FAR_DATA;  /* text shown while the demo runs */
extern u16 D_80082B78 FAR_DATA;
extern u16 D_80082B8E FAR_DATA;
extern u32 RenderCommandStats[] FAR_DATA;        /* word 0 of the render core: command counter */
void LoadStartPointConfig(void);
void func_800A014C(void);
void DebugPauseLoop(void);
void EmptyDebugFunc3(void);
void func_800A010C(void);
void func_8009FD84(void);
void TimedRunOverlay5Function(void);
u32 PollControllers(u32 mask, u32 wait);
void WaitForControllers(u32 mask);
void KeepMaxTimeCounters(void);
int func_800502D8_3(AssetEntry *e, void *buf, u32 size) __asm__("ReturnZeroStub");
extern u8 D_800D28A0[] FAR_DATA;
void SetTextOption(u32 a);
void SetFontWindow(int index, u8 *font, u16 a, u8 first);
u32 SetCurrentFontWindowIfAllowed(u32 a);
void UpdateScreenTransition(void);
void StartPadReplay(s16 idx, void *buf, u32 size);
void StartPadRecording(s16 idx, void *buf, u32 size);
void EndPadRecording(s16 idx);
void EndPadReplay(s16 idx);
void *func_800C9730(void *pos, void *list, int a, u32 b);
int TestMoveCollision(MoveReq *req, const u8 *rec, MoveOut *out);
int ClampFloorHeight(int value);
extern const u8 D_8008D048[] FAR_DATA;
extern u16 D_80082B64 FAR_DATA, D_80082B66 FAR_DATA, D_80082B5E FAR_DATA;
extern u8 D_80082B51 FAR_DATA, D_80082B4F FAR_DATA;
extern void *D_800CF09C FAR_DATA;
void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);
u32 LookupActorCell(void *unused, Actor *a, const void *unused2);
u8 *LookupCachedObjectRecord(int x, int z);
int TestActorMove(MoveReq *req, const Actor *a, MoveOut *out);
u16 MoveActorSimple(MoveReq *req, Actor *a, MoveOut *out, u32 flag);
void ResetActorMotion(Actor *a);
extern s32 D_800D26A0 FAR_DATA, D_800D26A4 FAR_DATA, D_800D26A8 FAR_DATA;     /* distance moved by MoveActorOfSlot */
u32 func_800C8834(FileSlot *s);
u32 GetPlayerFlagWord(void);
void FindNearestEncounterObject(Actor *a);
int TestMoveAlongX(MoveReq *req, int x, int z, u32 dir, MoveOut *out);
int TestMoveAlongZ(MoveReq *req, int x, int z, u32 dir, MoveOut *out);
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
u32 TestHalvedDistance(const Vec3 *p, const Vec3 *pos, s32 *o1, s32 *o2, int *lim);
void func_800C8E50(FileSlot *target, FileSlot *src, int a, int b);
void ClearPlayerFlag8000(void);
int TestBallHit(HitObj *a, const Vec3 *b, void *unused, const Vec3 *c, int d, const Vec3 *pos, Vec3 *out);
int IsSlotObjectActive(FileSlot *slot);
void ScaleHorizontalLength(Vec3 *v, int len, int sub);
#define FLD32(p, off) (*(u32 *)((u8 *)(p) + (off)))
#define FLD16(p, off) (*(u16 *)((u8 *)(p) + (off)))
#define FLD8(p, off) (*(u8 *)((u8 *)(p) + (off)))
#define FLDP(p, off) (*(void **)((u8 *)(p) + (off)))
extern const u8 D_8008D03C[] FAR_DATA, D_8008D078[] FAR_DATA, D_8008D090[] FAR_DATA, D_8008D0A0[] FAR_DATA;
u16 MoveActor(MoveReq *req, Actor *a, MoveOut *out, u32 flag);
u16 MovePlayerActor(FileSlot *slot, Actor *a, void *p, MoveOut *out);
int CopyPositionIfBlockChanged(void *unused, const Vec3 *src, Vec3 *dst);
int PushPointOutOfObjects(const Vec3 *c, int d, const Vec3 *pos, Vec3 *out);
u32 MovePointInHalfSteps(MoveReq *req, const Vec3 *from, Vec3 *to, const Vec3 *ref, MoveOut *out);
int ClampToLineHeights(int v, Actor *a);
FileSlot *func_800CA34C(Actor *a, void *list, Vec3 *q);
FileSlot *func_800CA48C(Actor *a, Vec3 *q, FileSlot *owner);
u32 func_800C85B4(FileSlot *s);
u32 func_800C88F8(FileSlot *s);
int GetObjectKindWord(void *p);
int GetDistance3DExact(const Vec3 *a, const void *obj, int c);
void LiftPlatformUnderActor(void *p, Actor *a);
void StartPlayerDeathSequence(void);
void GetObjectVisibility_NoArg(void) __asm__("GetObjectVisibility");
void FreeModelLists(void);
void SetupPlayer(void *scene, int mode);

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
extern u8 D_800D1B9C[] FAR_DATA, D_800D1BA0[] FAR_DATA, D_800D1B9F[] FAR_DATA;
extern u8 D_800D1B96 FAR_DATA, D_800D1B97 FAR_DATA, D_800D1B98 FAR_DATA, D_800D1B99 FAR_DATA, D_800D3DB0 FAR_DATA;
extern u8 D_800D291B FAR_DATA;
extern u16 LastLoadedClueLevel FAR_DATA;
extern AssetEntry D_80061CD8 FAR_DATA;
u16 func_800BE754(EventRecord *r, int dir);
extern char D_8008F4F8[] FAR_DATA;   /* source file name of the clue loader (assert strings) */
extern char D_8008F510[] FAR_DATA;   /* sprintf format of the clue sub file name */
int CluesHandler(u32 key, const u8 *sub);
u16 func_800BE5E0(u32 id);
u16 func_800BE61C(u32 id, int a, int b);
u16 func_800A286C(void);
u16 func_800A2930(u32 a, u16 *x, u16 *y);
void CopyBytes(void *dst, const void *src, u32 n);
EventRecord *GetEventRecord(u16 id);
EventGroup *GetEventGroup(u16 id);
void GetEventMapPosition(u16 id, s16 *x, s16 *y);
u16 GetEventPositionHalfword(u16 id);
void ShuffleEventOrder(void);
u16 FireEvent(u16 id);
void ResetEvent(u16 id);
u16 CanStartEvent(u16 id);
u16 IsEventReadyToArm(u16 id);
u16 ArmEvent(u16 id);
void MarkCompletedGroups(void);
u16 CountGroupMatches(const EventRecord *rec, const u16 *arr, u16 *out);
void CloseEventGroup(const EventRecord *rec);
u16 PickBestMatchingGroup(const u16 *arr, u16 *out);
u16 CollectEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind, u16 mode);
u16 CollectUnfiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 CollectFiredEvents(u16 *list, u16 max, u16 b03, s16 b02, u16 kind);
u16 FireRandomUnfiredEvent(u16 b03, u16 b02, u16 kind);
u16 FireKind1EventForSlot(void);
u16 FireKind1EventMarker(void);
u16 FireFirstUnfiredEvent(u16 kind, s16 b02);
u16 FireNextKind2Event(void);
u16 CheckKind2Kind3Events(void);
u16 CheckKind6Event(u16 id);
u16 FireKind7Event(s16 b02);
u16 FireRandomKind4Event(void);
u16 FireRandomKind5Event(void);
u16 FireRandomKind0Event(void);
u16 FireNextKind0Event(void);
void TestCluePickup(void *unused, u8 *obj);
void ResetKind6Event1B(void);
void SaveEventState(u8 *dst);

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
extern u8 D_800D3DE4 FAR_DATA, D_800D3DE5 FAR_DATA, GraphCount FAR_DATA, D_800D2122 FAR_DATA;
extern void *GraphList[] FAR_DATA;
extern u32 EncounterTable[] FAR_DATA;
extern FileSlot *EncounterSlot FAR_DATA;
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
extern u32 SavedOrderingTable FAR_DATA;       /* saved ordering table pointer while a quad picture is drawn */
extern char D_8008F518[] FAR_DATA;    /* source file name of the picture drawer (assert strings) */
void DrawModelAsPicture(int a, int b, int c, int d);
void SetFontWindowColour(u32 index, u8 r, u8 g, u8 b);
u32 SetCurrentMenu(void *menu);
void PushMenu(int unused, u32 menu);
u32 LoadEntryToBuffer(AssetEntry *entry, u32 buffer);
void SetCurrentLevelId(int a);
void SetCameraField82(void);
int FindExtraLinkTarget(u32 index, PathGraph *g, PathGraph **outGraph, PathNode **outNode);
u32 GetBlockRecordByte1(void *obj);
u16 func_800C8604(FileSlot *s);
void DrawHintRecord(u16 id);
void PlaceCursorOnPlayer(int unused, MenuCursor *c);
void PlaceCursorOnScene(int unused, MenuCursor *c);
void ApplyCursorEntry(int unused, MenuCursor *c);
void OpenCursorMenu(int a, u32 b);
void MoveCursorLeft(int unused, MenuCursor *c);
void MoveCursorRight(int unused, MenuCursor *c);
void MoveCursorUp(int unused, MenuCursor *c);
void MoveCursorDown(int unused, MenuCursor *c);
void DrawInfoCoordinateLines(void);
void FindMapEntryUnderCursor(int a0, int a1, int a2, MenuCursor *c);
int GetCursorStep(int a, u32 b);
void SetOverlay5Byte(u8 v);
int MapCommandCodeToValue(u16 a);
int GetObjectKindByte(void *obj);
void ResetPathGraph(PathGraph *g);
u16 IsKnownGraph(const void *g);
void RegisterGraph(void *g);
void RebuildGraphList(PathGraph *g);
void MarkNodeStep(PathNode *n, u32 mask);
void StepNodeMarking(PathGraph *g, u32 start);
void MarkNeighbourNodes(PathGraph *g);
u32 GetPartnerNodeStep(FileSlot *s);
FileSlot *GetEncounterSlot(void);
FileSlot *GetEncounterSlot2(void);
void SetEncounterSlot(FileSlot *s);
void SetEncounterPointer(void *p);
int CheckEncounterHeight(void);
void MarkNearbyObjects(u32 limit, Actor *a);
void SetupEncounter(Actor *a);
void AppendEncounterEntry(u32 v);

/* ---- ovl2_cameras ---- */
extern char D_8008E4F0[] FAR_DATA;       /* file name for asserts of the camera code */
extern u32 D_800D2AD0 FAR_DATA;          /* request of the second camera slot */
int PlayerCameraTask(FileSlot *slot);       /* camera state functions (not ported yet) */
int CameraTask(FileSlot *slot);
void ResetCameraBlock(void *req, FileSlot *slot);
void CreateCameraSlots(void);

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
extern s16 D_800D1290 FAR_DATA, D_800D1292 FAR_DATA;
extern s16 D_800D110C FAR_DATA;
extern u8 D_800D1294[] FAR_DATA;         /* 0x11 enable flags of the menu pages */
extern const char *D_800D1158[] FAR_DATA;
extern u16 D_800D111C[] FAR_DATA;
extern u16 D_800D2ACA FAR_DATA, D_800D2ACC FAR_DATA, D_800D2AC8 FAR_DATA;
extern u32 D_800D12D4 FAR_DATA;
extern char *NumberReaderCursor FAR_DATA;        /* cursor of the number reader ReadNextDecimal */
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
void SetMusicVolume(u16 volume);
void SetChannelVolumeScale(u16 volume);
void SelectPadLayout(u16 a);
void SetColourScale(u8 v);
u8 GetColourScale(void);
void SetDebugLineIndex(int a);
void SendConsoleLinesToHook(u32 count);
void PrintVramMapCompact(void);
int atol(const char *s);
void func_800A3A20(int a);
void SaveSoundVideoSettings(u8 *slot);
void DrawMenuText(const char *s);
void DrawMenuLineWithValue(const char *s, int idx);
void DrawMenuLineMode(const char *s, int idx);
void DrawDebugMenu(void);
int ReadNextDecimal(char *s);
void DrawCameraModeLine(void);

/* ---- ovl2_text_800A73C8: camera code ---- */
extern void *CurrentCameraBlock FAR_DATA;        /* the current camera block */
extern s32 RenderCameraPosition[] FAR_DATA;        /* render camera position x, y, z */
extern char D_8008E50C[] FAR_DATA, D_8008E548[] FAR_DATA, D_8008E554[] FAR_DATA, D_8008E570[] FAR_DATA, D_8008E58C[] FAR_DATA;
extern u8 D_800D28B8 FAR_DATA;
void RotateVectorByAnglesAdd(const void *rot, const void *in, const void *pos, void *out);
int PushCameraOutOfWalls(s32 *pos);
void UpdateCameraTowardsTarget(CameraBlock *c);
void CellPositionToCameraPos(s32 *out, CameraBlock *c, Actor *a, const s32 *pos, u32 yawStep, int pitchStep, u16 set);
void DebugViewActorOnMap(CameraBlock *c, Actor *a);
void SetupCameraFromActor(CameraBlock *c, Actor *src, const u16 *rot, const void *m);
void SetupCameraFromActorAndJump(CameraBlock *c, Actor *src, const u16 *rot, const void *m);
int StepCameraAxis(int a, int b);
u16 WalkCameraRay(CameraBlock *c);
s16 GetCameraTransitionFrames(CameraBlock *c);
void CameraFollowStep(CameraBlock *c, CameraBlock *d);
u8 GetBlockKindAtPosition(const u8 *rec, const Vec3 *pos);
u16 CanCameraStayAt(const u8 *rec, const Vec3 *pos);
extern u16 RequestedCameraMode FAR_DATA;          /* the camera mode that the game asked for (0x40 = automatic) */
extern s32 D_8006275C[] FAR_DATA;        /* zero vector */
s16 GetDirectionAngleXZ(const void *a, const void *b);
int ApproxDistanceXZ(const void *a, const void *b);
int GetDistanceXZ(const void *a, const void *b);
u8 *func_800C82C8(void);
void ClearSoundSlot(u8 *p);
void PlaySoundAtSource(const s32 *pos, int a, u8 *b, int c);
void StopSourceSoundInSlot(const s32 *pos, int a, u8 *b);
int MoveCameraBySpeed(s32 *pos, s16 *v);
void FitCameraHeight(s32 *pos, int lo, int hi);
u16 GetCameraModeForActor(Actor *a, CameraBlock *c);
void PlaceCameraBehindActor(Actor *a, s32 *pos, int n, const u16 *dir);
void GetWantedCameraPosition(s32 *pos, Actor *a, const s32 *cur, CameraBlock *c, u16 mode);
void GetCameraModeOffset(s32 *pos, u32 len, Actor *a, void *unused, CameraBlock *c, u16 mode);
void SetCameraTargetActor(s32 a);
int ShouldCameraCut(CameraBlock *c, int from, int to);
void SetCameraOverrideMode(CameraBlock *c, int mode);
void ResetCameraModes(CameraBlock *c);
int HandleSetMapObjectByteEvent(const u8 *rec, void *obj);
s16 GetCameraYawSpeed(void);
void MarkMapCellBlock(int val, u8 *base, int cnt, int rows, int flag);
int GetBlockFloorHeight(const u8 *rec, int x, int z);
int GetBlockCeilingHeight(const u8 *rec, int x, int z);
int PlatformState(FileSlot *slot);
extern char D_8008EA44[] FAR_DATA;
extern s32 D_8008EA04[] FAR_DATA;        /* platform speeds */
extern const u8 D_8008EA50[] FAR_DATA;   /* 7 byte rows of cumulative percentages */
extern const s16 D_8008EAB4[] FAR_DATA;  /* base angles of the direction codes */
extern const s32 D_8008EAC4[] FAR_DATA, D_8008EAD4[] FAR_DATA;
extern u32 SavedStartPositionX FAR_DATA, SavedStartPositionY FAR_DATA, SavedStartPositionZ FAR_DATA;
extern u16 SavedStartYaw FAR_DATA, D_800D12E8 FAR_DATA;
extern s32 PlayerDistance FAR_DATA;
extern s16 PlayerAngle FAR_DATA, PlayerAngleDifference FAR_DATA;
extern u8 D_800D2AE0 FAR_DATA, D_800D2AE1 FAR_DATA, D_800D2AE2 FAR_DATA;
extern const s16 D_800D2B44[] FAR_DATA;
extern u32 D_800D29B4 FAR_DATA;
extern u8 D_800D28FA FAR_DATA;
u32 GetObjectVisibility(void *obj) __asm__("GetObjectVisibility");
u8 AngleToDirectionNumber(int a);
int ApproxDistance2D(int dx, int dz);
FileSlot *CreateVehicleSpawner(void *p);
void StopAllSourceSounds(void *p);
void func_800B2F4C(void *p);
u32 TryGrabObject(void *a, void *b, void *c, int d);
FileSlot *CreateNewVehicle(int kind, void *P, int mode, int x, int z, int yaw);
FileSlot *CreateLift(u8 *L, int idx);
void CreatePlatforms(u8 *L);
int HandleAddPlatformCounterEvent(const u8 *rec, void *obj);
int HandleSubPlatformCounterEvent(const u8 *rec, void *obj);
int HandleSetPlatformCounterEvent(const u8 *rec, void *obj);
int CheckPlatformCounterEvent(const u8 *rec, void *obj);
int CheckPlatformAtRestEvent(const u8 *rec, void *obj);
int StartPlatformMove(int kind, const u8 *ent, FileSlot *plat, u8 *def);
int HandleMovePlatformEvent(const u8 *rec, void *obj);
int HandleMovePlatformFractionEvent(const u8 *rec, void *obj);
int HandleSetPlatformModelEvent(const u8 *rec, void *obj);
void StoreStartPositionToSave(void *a);
int MoveValueTowards(int a, int b, int step);
int MoveValueDownTowards(int a, int b, int step);
void UpdatePlayerRelativeInfo(Actor *a);
int PickRandomResultByRow(int row);
s16 GetObjectRecordHalfword(u8 *obj);
void ClearSavedStartPosition(void);
int PlayerObjectSlotState(FileSlot *slot);
int GetApproxDistanceXZ(const s32 *a, const s32 *b);
void ForwardRotatingPartEffect(u8 *who, u8 *obj, int kind, int unused, int arg5);
int GetTableRowAddress(int i, int base);
s16 GetDirectionBaseAngle(int idx);
int GetTurnStep(int d);
u32 TurnObjectYaw(int kind, s32 *obj);
void StoreGridCellCodes(int a, int b, u8 *obj, int t1, int t2, int unused);
u8 GetLevelVariantByte(void);
void ComputeCellNumbers(int a, int b, u8 *obj, u8 *pos, int w);
void SetObjectDirectionState(int kind, int unused, u8 *obj, u8 *src, int w);
u8 GetStartVariant(void);
void DetachCarriedObject(FileSlot *s);
int TestObjectCollisions(FileSlot *slot, int stop);
int FindFarVisibleObject(void);
void func_80090448_2(Actor *a, int b) __asm__("RegisterActorInCell");
int VehicleSlotState(FileSlot *slot);
void ComputeVehicleSidePoints(void *a, void *b);
extern u8 D_800D2B28[] FAR_DATA;
extern u8 D_800D1300[] FAR_DATA;
extern char D_8008EAE4[] FAR_DATA;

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
extern u32 D_800D12EC FAR_DATA;
extern u16 D_80010002[] FAR_DATA;        /* cell table words at 0x80010000, this is the upper halfword of word 0 */
extern u8 VehicleTargetTable[] FAR_DATA;

extern char D_8008EAF8[] FAR_DATA;        /* source file name of the vehicle code (assert strings) */
extern u8 D_8008EC94[] FAR_DATA;
extern const s16 RelativePlacementOffset[] FAR_DATA;  /* 8 bytes: an offset vector (3 halfwords) for PlaceActorRelativeTo */
extern u32 D_800D2DB0 FAR_DATA;          /* bit mask of the input directions seen by ApplySteeringFeedback */
int VehicleSpawnerState(FileSlot *slot);
int PickVehicleSpawnPoint(s32 *pos, s16 *aux, int mode);
u16 func_800B32D4(u32 code, s32 *pos, u32 flag);
u8 GetSpawnerByte(u8 idx);
void PickRandomVehicleTarget(Vehicle *o, Vehicle *v);
void SwitchVehicleStateIfIdle(Vehicle *v);
void func_800B3018(void *obj);
int GetGroundDistanceShifted(const void *a, const void *b) __asm__("GetGroundDistanceShifted");
s16 StartObjectLoopSound(void *obj, int kind);
void PlayEffectSound3B(const void *pos);
void PlayEffectSound3A(const void *pos);
void PlayEffectSound3C(const void *pos);
void UpdateObjectLoopSound(void *obj);
void func_800B48AC(void *obj);
struct AnimRec;
s16 func_800A1F50(void *map, void *queue, int n, const void *pos, struct AnimRec *anim);
extern s16 D_800D2DA8 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
FileSlot *func_800B3094(FileSlot *slot, FileSlot **out);
void VehicleCollisionResponse(FileSlot *slot, FileSlot *b);
s32 NormalizeVectorExact(Vec3 *v);
int IsObjectVisibleInMode2(void *obj);
int SquareRoot0(int a);
void func_800CD2A8(void *a, void *b);
FileSlot *func_800CC980(void *a, int b);
int PlayerSlotState(FileSlot *slot);
void func_800CE958(void *dst, const void *src);
typedef struct SVec { s16 vx, vy, vz, pad; } SVec;     /* PsyQ SVECTOR */
extern u8 CornerPoints[] FAR_DATA;         /* 4 records of 16 bytes: the corner points of the vehicle */
extern s16 D_800D2DCC FAR_DATA;
void VectorNormalSS(const void *v0, void *v1);
int ratan2(int y, int x);
int ProbeVehicleSide(void *a, void *b, void *c, s16 *d, u16 e);
int StepSideProbe(u16 *flag, u8 *code, s32 *pos, s16 *vec, s16 *o1, s16 *o2);
s16 GetAngleDifference(int a, int b);
int catan(int v);
void GetVehicleSidePoint(int mode, s32 *out, Vehicle *v, const s32 *base, int yaw);
int TestCellDirectionBit(int cell, int dir);
u8 FindOpenDirectionCode(int cell, int row);
u8 LookupDirectionByte(u32 index);
FileSlot *func_800BDDD4(Vehicle *v, int a, s32 *pos, int type);
void OuterProduct0(Vec3 *v0, Vec3 *v1, Vec3 *v2);
void VectorNormal(Vec3 *v0, Vec3 *v1);
extern Vec3 D_800D134C FAR_DATA;         /* a constant direction vector (up?) */
typedef struct VehicleSpawn {                /* rows of D_800D1320 (4 bytes) */
    u16 kind;
    u8 mode;
    u8 pad3;
} VehicleSpawn;
extern VehicleSpawn D_800D1320[] FAR_DATA;
void SpawnVehicleDust(Vehicle *v, int a);

/* ---- ovl2_player: the player actor handler and the player slots ---- */
extern FileSlot *PlayerSlots[8] FAR_DATA;     /* player slots (0 = free) */
extern void *PlayerFilesBuffer FAR_DATA;            /* buffer for the player files */
extern u8 D_800CFF44[] FAR_DATA;
extern char D_800CF500[] FAR_DATA;           /* 3 x 0x60 byte records, the first bytes of each are a file name */
extern u8 D_800D28C9 FAR_DATA, D_800D28CA FAR_DATA, D_800D28CB FAR_DATA;
extern u32 D_800D29A8[] FAR_DATA;            /* bit set */
extern const u8 D_8008D184[] FAR_DATA, D_8008D1A0[] FAR_DATA;
void AllocSfxSpuMemory(u32 size);
u8 *ReleaseFirstActiveActor(void);
void ResetActor(u8 *a);
u32 func_800B38FC(Actor *a);
void func_800A0314(void);
int RebuildNodeNumbering(void);
void InitActor(Actor *a);
void SetPlayerStartPoint(Actor *a, StartPos *pos);
u16 CountPlayerSlots(void);
void UpdatePlayerHeightInfo(Actor *player, int unused, Actor *a);
void CountDownActorTimer(Actor *a);
void ApplyPlayerDamageOrHeal(int amount);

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
extern ScriptFn ScriptCommandHandlers[] FAR_DATA;   /* handlers of the script command 0x500 */
extern s32 D_800CFF04 FAR_DATA, D_800CFF08 FAR_DATA;
extern s16 D_800CFF00 FAR_DATA;
extern u16 D_80082B7A FAR_DATA;
void PlaySoundWithPitchSpread(const s32 *p, int b, int c, int d);
void StopSourceSound(const s32 *p, int b);
void UpdatePlayerStatus(Actor *a, Fsm *f, const s32 *p);
void EmptyPlayerEnergy(Actor *a);
void SetupAllPlayers(int mode);
void RunComboScript(Actor *actor, int a1, int a2, ScriptRec *base);
void func_800B31FC(void);
u16 func_800B3FA8(void *obj);
void func_8009CA20(int a);
void ResetActorsAndRecords(void);
FileSlot *func_800BDDD4_actor(Actor *b, Actor *a, void *pos, int kind) __asm__("func_800BDDD4");
int StartActorAnimation(u8 *a, u32 id);
int StartActorAnimationAtSpeed(u8 *a, u32 id, u32 speed);
int SetActorAnimationMovement(u8 *a, u32 id, u32 speed);
void PlayRandomSoundFromTable(const void *pos);
int TurnObjectTowards(int a, int b, int c);
u32 func_800BD4EC(FileSlot *f);
u32 GetStickAxis(Actor *a);
void TurnRampLeft(Actor *a);
void TurnRampRight(Actor *a);
void FirePlayerSpecial(Actor *a, Actor *b);
void StartPlayerShot(Actor *a, Actor *b);
void CountDownSpecialCharge(ActorDef *def);
void StartPlayerAnim34(Actor *a, s16 *b, int c);
void StartPlayerAnim34Back(Actor *a, s16 *b, int c);
void PlayerWalkHandler(Actor *a, s16 *b, int c);
void PlayerActionForward(Actor *a, s16 *b, int c);
void EmptyActorFunc2(void);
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
extern u16 CameraPanOffsets[] FAR_DATA;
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
void TurnWithStick(Actor *a, Actor *b);
void StartPlayerAnim46IfLow(Actor *a);
void ClearTurnRamp(Actor *a);
void SetPlayerH54Positive(Actor *a);
void SetPlayerH54Negative(Actor *a);
void SetPlayerH54H56FromStick(Actor *a);
void SetPlayerH56Plus100(Actor *a);
void SetPlayerH56Minus100(Actor *a);
void SetPlayerH56Minus101(Actor *a);
void CheckExitWater(Actor *a, Actor *b);
void PlayerJumpStart(Actor *a, Actor *b);
void PlayerLandingDecision(Actor *a, Actor *b, int c);
void ClearAnimWord10E0(Actor *a);
void ClearActorFlag40AndResetCamera(Actor *a);
void SetActorFlag40AndResetCamera(Actor *a);
void AddCameraPanX(Actor *a);
void SubCameraPanX(Actor *a);
void AddCameraPanY(Actor *a);
void SubCameraPanY(Actor *a);
void SetActorFlag40(Actor *a);
void RunHandlerTableEntry(void);
void DecayCameraPan(void *unused1, void *unused2, Actor *a);
void PlayerCameraControl(FileSlot *slot, Actor *a, Actor *c);
void UpdatePlayerPhysics(Fsm *slot, Actor *a);
u32 UpdateParticle(Particle *p);
void PlayerSlideFrame(Fsm *slot, Actor *a);
void TestDropCarriedObject(Actor *a, Actor *b, FileSlot *c);
void ResetActorKindRecord(Actor *a);
u32 ReactToPadCommand(Actor *a, int mode);
u32 TakePendingCommand(Actor *a, const s32 *b);
void StartIdleAnimation(Actor *a, Actor *b);
u8 *FindSpecialModelObject(void);
void UpdateActorFlag800000(Actor *a);
void StartPlayerDeathSequence(void);
int PlayerMainState(FileSlot *slot);
void ResetComboCounters(void);
void ClearPlayerFlagWord(void);
void func_8009DAFC(Actor *a, FileSlot *slot, Actor *c);
FileSlot *func_800C9C24(Actor *a, FileSlot *slot, Actor *c);
void func_800C8644(Actor *a, Actor *b);
void PlaceActorRelativeTo(Actor *out, Actor *src);
void VehicleFall(Vehicle *v);
void func_800C8A88(void);
void ClearMusicState(void);
u32 GetEffectMode(void);
void func_800CDFCC(void *obj);
void *func_800CA710(Actor *a, void *list);
void func_800CB164(void *list, u32 (*fn)(Particle *));
void func_800CAAA8(Actor *a, void *tex, void *list);
FileSlot *func_800CDF24(void *obj, int a);
void func_8009B6D0(int a);
void func_8009B74C(int a, int b, int c, int d, int e, int f, int g, int h);
void func_800A9D98_3(s32 a, s16 *b, const void *c) __asm__("SetCameraTargetActor");
void StartActorMovement(u8 *a);
void func_8009FDE4(void);
u16 func_8009B620(Actor *a);
void AddComboInput(int a);
int StepActorAnimation(u8 *a);
int StartActorAnimationList(u8 *a, const u16 *list);
void SplitActorPositionAccumulators(u8 *a, s16 *out);
void RunPlayerCommandQueue(Fsm *f, Actor *a, Actor *b);
extern const u8 D_8008FDB4[] FAR_DATA;
int TestProbeAtPosition(MoveOut *out, Actor *a, const Vec3 *ref, const Vec3 *pos);
int PlayerInVehicle(FileSlot *slot);
u32 Teleport(const u8 *cmd);
u32 ScriptRunPlayerFunction(const u8 *cmd);
u32 ScriptPushPlayer(const u8 *cmd);
void ForceDuct(Actor *a, Actor *b, int dir);
u32 ScriptStepForward(const u8 *cmd);
u32 ScriptStepBack(const u8 *cmd);
u32 ScriptChangeSpawnKind(const u8 *cmd);
u32 ScriptSetSceneState(const u8 *cmd);
u32 ScriptPlayerGrab(const u8 *cmd);
u32 ScriptCheckPlayerCell(const u8 *cmd);
u32 StartPlayerCombo(const u8 *cmd);
u32 ScriptCheckTileByte(const u8 *cmd);
u16 GetHitStrength(Actor *a);
void SetHitReactionSpeeds(Actor *p, FileSlot *e, FileSlot *c, int unused, u16 x, u16 mode);
void ScaleKnockBack(Actor *a);
u32 HitReactionHandler(Fsm *slot, Actor *a, u32 kind);
void LoadActorKindRecord(ActorDef *def, const u8 *src);
void SaveActorKindRecord(const ActorDef *def, u8 *dst);
void SaveActorKindRecords(u8 *base);
void ClearPlayerFlag8000(void);
void PlayerGrabAction(Actor *a);
u32 GetPlayerFlagWord(void);
u32 GetPlayerWord(void);
void SetPlayerWord(u32 v);
void ResetComboCounters(void);
void LowerComboStep(void);
u32 StartComboStep(u16 *anim, u32 id, u32 rate, u32 mode);
void AppendComboHistory(u32 id);
int CountRepeatedMoves(void);
void StartComboCommand(int cmd);
void AddComboInput(int cmd);
void SetObjectField14(u8 *a, const u16 *tab);
extern u16 PlayerWord FAR_DATA, PlayerFlagWord FAR_DATA, ComboStepCounter FAR_DATA, ComboRepeatCounter FAR_DATA;
extern u8 ComboHistoryPosition FAR_DATA;
extern u16 D_800D2700[] FAR_DATA, D_800D2710[] FAR_DATA, D_800D26E0[] FAR_DATA;
extern const u32 D_800CF28C[] FAR_DATA;
extern s16 D_80069E82 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
extern const u8 D_8008D310[] FAR_DATA, D_8008D384[] FAR_DATA, D_8008D390[] FAR_DATA;
void ChangeSpawnKindWithFade(int type);
void PushActorFromMapEdge(s16 *out, const Vec3 *pos);

#endif

/* ---- ovl2_enemies: enemies (list of scene objects, sorting, per kind tables) ---- */
extern char D_8008F664[] FAR_DATA;       /* source file name of the enemy code (assert strings) */
extern u8 *EnemyRecordTable FAR_DATA;          /* table of 210 byte records (one per level / kind), halfwords at 0x8C */
extern u16 D_800D1F70[] FAR_DATA;        /* default values of the halfwords at 0x8C of a EnemyRecordTable record */
void MoveArrayElement(u32 *arr, int from, int to, int count);
typedef s8 (*EnemyCmp)(u32 a, u32 b);
void InsertionSortWords(u32 *arr, u16 count, EnemyCmp cmp);
s8 CompareSceneObjects(FileSlot *a, FileSlot *b);
u32 IsNotInEncounterTable(u32 v);
void ClearObjectHalfwords(void *obj);
s16 GetKindRecordHalfword(u8 a, u8 b);
int ClassifyEdgeColumn(s32 *p);
u8 ChooseNextNode(void *obj, s16 *out, u8 mode);
u8 PickRandomNeighbourNode(void *obj, u16 noBack, s16 *out);
void GetNeighbourCellOffset(s32 *x, s32 *z, s16 a, s16 b);
int GetSquaredDistanceToNode(void *obj, u8 idx, s16 *outA, s16 *outB, void *other);
int IsNearCellEdge(const s32 *p);
int GetFacingCosine(const s32 *a, const s32 *b);
u32 GetAngleToTarget(void *obj, const void *pos);
int IsFacingWithinLimit(const s32 *a, const s32 *b, int limit);
void SetNodeStepNumber(u8 idx, u8 val, PathGraph *g);
u32 HasStepNumber(const PathNode *n);
void NumberGraphNodes(u8 id, u8 depth, PathGraph *g);
void ApplyMatrix(Matrix *m, const s16 *in, Vec3 *out);
int func_8002E3B4_2(const void *a, const void *b) __asm__("GetDirectionAngleXZ");
int func_800B1D18_a(void *obj) __asm__("GetVehicleMode");
extern PathGraph *D_800D2124 FAR_DATA;   /* the path graph whose numbering RebuildNodeNumbering built last */
u32 PickWeightedValue(FileSlot *s, s16 id, u16 mode);
void MoveWalkerToNode(void *obj, s16 cell, u8 node);
void ClearWalkerNodes(void *obj);
extern u32 D_800D29BC FAR_DATA;
extern u8 D_800D15D8[] FAR_DATA;         /* table of 40 byte records (halfword 0 = distance) */
extern u16 D_800D2118[] FAR_DATA;        /* four neighbour cell offsets */
extern u16 D_800D3DD8 FAR_DATA;
extern void *LevelDataBase FAR_DATA;        /* level data base (enemy file goes 0x9800 behind it) */
extern u16 WorldObjectCount FAR_DATA;          /* number of world objects */
extern u8 D_8008F720[] FAR_DATA, D_8008F6CC[] FAR_DATA, D_8008F708[] FAR_DATA;
u32 func_800C8630(void *obj);
u32 func_800C8854(void *obj);
u32 func_800C8B74(void *obj);
u32 func_800C8BB8(void *obj);
void func_800C890C(s32 *dist, s16 *ang, void *obj, u16 *flag);
int HasZeroKindLimit(FileSlot *slot);
void PlaySoundFromSource(void *obj, int a);
int func_800A2130(void *obj, void *p, u32 c);
u16 func_800A31C0(u32 a, u32 len);
int func_800C76C8(FileSlot *s);
void func_800C75A4(int a);
void func_800C7594(int a);
void func_800C75C4(int a);
int WalkAlongPathState(void *obj, u8 dirIn, u8 mode);
int PlayAnimationState(void *obj, u8 anim, u16 unused);
int PlayAnimationOnceState(void *obj, s16 anim, u16 flag);
int PlayAnimationOnceStateAlt(void *obj, s16 anim, u16 flag);
s16 EnemyTurnState(void *obj);
s16 EnemyTurnAnim6State(void *obj);
int AttackAnimationState(void *obj, u8 anim);
s16 WalkToPlayerAnim1State(void *obj);
int WalkToPlayerState(void *obj, u8 anim);
extern u8 D_800D2110 FAR_DATA;
u32 FindGraphNodeAt(u8 col, u8 row, PathGraph *g);
void JoinNodeWithNeighbourGraph(u8 idx, u8 side, PathGraph *g1, PathGraph *g2, u8 col, u8 row);
u32 AddToByteList(u8 v, u8 *list, u8 count);
u32 FindInByteList(u8 v, const u8 *list, u8 count);
u32 func_800C8B50(FileSlot *s);
u32 func_800C8BD4(FileSlot *s);
u32 func_800C88AC(FileSlot *s);
void func_800C67BC(void *rec);
void EnemyHitReaction(Actor *from, FileSlot *slot, FileSlot *src, int anim, u16 power);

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
u16 GetCurrentLevelId(void);
int GetVectorAngle(int x, int y);
void SetDefaultScreenOffset(void);
void func_8009BCD0(Actor *a, int b, u8 *p);
void func_8009BFB4(int count, int base);
extern u8 D_800D28C2 FAR_DATA;
extern u8 D_80069DEC[] FAR_DATA;
void SetScreenOffset(int x, int y);
extern u32 D_8006A098 FAR_DATA, D_8006A09C FAR_DATA, D_80069FC8 FAR_DATA;
extern u8 AreaVariant[] FAR_DATA, CurrentLevelNumber[] FAR_DATA, EffectModeBits[] FAR_DATA;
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
extern u32 CurrentOrderingTable FAR_DATA;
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
void SelectNextListEntry(HudItem *it, HudPane *pane);
void SelectPreviousListEntry(HudItem *it, HudPane *pane);
u16 func_800A2A68(int a);
void PlayEffectSound14(void);

/* ---- text_8009B620 part 3: pane callbacks ---- */
extern s32 D_8006A074 FAR_DATA, D_800D2760 FAR_DATA;
extern HudMenu D_800D048C FAR_DATA;
void DisableStickAsDpad(void);
void ClearMenuStack(void);
void ToggleMenuFlag(void);
void PopMenu(int a, int b);
void ResumeSound(void);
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
extern s16 SineTable[];
HudMenu *GetCurrentMenu(void);
void SetOnlyMenu(HudMenu *m);
void DrawMenu(void *menu, int x, int y);
void RunCurrentMenuInput(void);
void func_8009FCB4(void);
void func_8009FD84(void);
void func_8009FDE4(void);
extern u32 D_80071ED0 FAR_DATA, D_80071ED4 FAR_DATA, D_80071ED8 FAR_DATA, D_80072010 FAR_DATA, D_80071DD8 FAR_DATA, D_80071DDC FAR_DATA, D_80071EBC FAR_DATA;
extern const char D_8008D40C[] FAR_DATA, D_8008D420[] FAR_DATA, D_8008D438[] FAR_DATA;
extern const char *D_80071E7C FAR_DATA;
void DrawCentredText(int x, char *s);
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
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
void PauseSound(void);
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
void CopyBuffer(void *local, void *buf, int size, u32 mode);
extern u32 D_800D29A0 FAR_DATA, D_800D276C FAR_DATA, NostalgiaHighScore FAR_DATA;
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
void func_8002B6FC_3(const void *r, const void *rgb, int unused) __asm__("QueueGouraudQuadColours");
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
s16 GetSVectorDistance(const s16 *a, const s16 *b, s16 *diff);
u32 func_800B33C8(u8 *buf, u8 v, u32 n, u32 max);
int func_800B33F0(u32 key, u8 *buf, u32 n);
u32 func_800B3448(u8 *buf, s32 *pos);
extern u32 D_800D138C FAR_DATA, D_800D135C[] FAR_DATA;
extern s16 D_800D2B3A[] FAR_DATA;
extern const u8 D_8008ED10[] FAR_DATA;
void StartMusic(u32 a, void *b);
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
int ApproxDistance3D(const s32 *a, const s32 *b);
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
u16 MoveActorOfSlot(FileSlot *slot, Actor *a, MoveOut *out);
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
void PlayEffectSound13(u8 *p, int a);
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
FileSlot *CreateEnemyFromChunk(void *list, MapObj *world, u16 idx);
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
void ResetAndActivateActor(void *p);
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
int GetNChunkValue(const u16 *p);
u32 func_800C8C48(FileSlot *slot, u32 mode_, u32 amount_);
u32 func_800C90DC(u32 amount, u32 radius, u32 dist);
u32 GetDistance3D(const s32 *pos, const s32 *p, s32 *out);
u16 TestProbeAtPositionSimple(MoveOut *out, Actor *a, const Vec3 *pos, int arg);
void PlayRandomSoundOfThree(u8 *p);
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
void GetScrollDelta(void *obj, void *out);
void RunActorCommandQueue(int unused, u8 *obj, s32 *pos);
int func_800C76C8(FileSlot *f);
u16 MoveEnemyActor(FileSlot *slot, Actor *a, void *p, MoveOut *out);
