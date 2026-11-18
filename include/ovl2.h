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
u16 MoveActorSimpleNonRotNonCollide(MoveReq *req, Actor *a, MoveOut *out);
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
u16 CreatePlayerSlot(FileCb cb, u32 arg);
void CreateCameraSlots(void);
void StartNextDifficultyRound(void);
void UpdateGameVariables(u32 tick);
void SetupGame(void);
int IsNoButtonHeld(void);
extern u16 CurrentSceneId FAR_DATA;          /* id of the current level / scene */
void ReleaseCarriedObject(void *a, void *b, void *c, int d);
void StoreLeftLevelState(u32 a);
void SetVehicleMode(int a);
void ShutdownOverlay5(void);
void FreeTrailBuffer(void);
void FreeEnemyTable(void);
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
void ResetGameProgress(void);
void PlayerHandler(void);
void VehicleHandler(void);
/* ---- level loading (ChangeLevel) ---- */
extern u32 MapFlags[] FAR_DATA;        /* map flags */
extern u16 D_80069E22 FAR_DATA;
int GetLevelMissionState(u32 level);
void FreeHelperObject(void);
void SetEffectMode(int a);
void StoreStartPos(u32 a, u32 b, int c);
void SetLoadingProgress(int step);            /* progress marker of the load screen */
void ResetMapContexts(u32 level);
void LoadLevelSoundConfig(int id);
void ResetLevelMissionVars(u32 level);
void ReleaseAllMapObjects(void);
void ReloadClueData(u32 level);
void EmptyActorFunc(u32 level);
void InitParticlePool(void);
void ResetEffectCounters(void);
void LoadEnemyData(u32 level);
void UpdateMapFileSlots(u32 level);
void SetNearClipDistance(u32 a);
void SetHudRightPicture(int a);
void MovePlayersToStart(u32 level, StartPos *pos);
void PlacePlayerForLevel(u32 level);
int BuildMinimapBuffer(void);
void SetCurrentCameraBlock(void *a);
void ResetGlobalLights(void);
void RunOverlay5(u32 level);
void SetupViewAngleTable(u32 level);
void AllocTrailBuffer(void);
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
Actor *GetCameraBlock(void);
void CopyCameraToRender(Actor *a);
void EmptyDebugFunc5(void);
void ArrangeObjectsByNode(void);
void UpdateMapLights(void);
void UpdateGlobalLights(void);
void DrawMapEffects(void);
void DrawTrail(void);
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
void LoadStartPointConfig(void);
void OpenPauseMenu(void);
void DebugPauseLoop(void);
void EmptyDebugFunc3(void);
void RedrawGadgetBackdrop(void);
void BeginGadgetScreenFrame(void);
void TimedRunOverlay5Function(void);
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
int TestMoveCollision(MoveReq *req, const u8 *rec, MoveOut *out);
int ClampFloorHeight(int value);
extern const u8 D_8008D048[] FAR_DATA;
extern u16 D_80082B64 FAR_DATA, D_80082B66 FAR_DATA, D_80082B5E FAR_DATA;
extern u8 D_80082B51 FAR_DATA, StickXByte FAR_DATA;
extern void *D_800CF09C FAR_DATA;
void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);
u32 LookupActorCell(void *unused, Actor *a, const void *unused2);
u8 *LookupCachedObjectRecord(int x, int z);
int TestActorMove(MoveReq *req, const Actor *a, MoveOut *out);
u16 MoveActorSimple(MoveReq *req, Actor *a, MoveOut *out, u32 flag);
void ResetActorMotion(Actor *a);
extern s32 MoveStepX FAR_DATA, MoveStepY FAR_DATA, MoveStepZ FAR_DATA;     /* distance moved by MoveActorOfSlot */
u32 IsSlotObjectFlag1000Clear(FileSlot *s);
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
void ApplyHit(FileSlot *target, FileSlot *src, int a, int b);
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
FileSlot *FindObjectNearPoint(Actor *a, void *list, Vec3 *q);
FileSlot *FindEnemyNearPoint(Actor *a, Vec3 *q, FileSlot *owner);
u32 IsEnemyDeadOrMissing(FileSlot *s);
u32 GetSlotObjectFlag5A(FileSlot *s);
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
extern u8 EventOrder[] FAR_DATA, D_800D1BA0[] FAR_DATA, D_800D1B9F[] FAR_DATA;
extern u8 D_800D1B96 FAR_DATA, D_800D1B97 FAR_DATA, D_800D1B98 FAR_DATA, D_800D1B99 FAR_DATA, D_800D3DB0 FAR_DATA;
extern u8 D_800D291B FAR_DATA;
extern u16 LastLoadedClueLevel FAR_DATA;
extern AssetEntry D_80061CD8 FAR_DATA;
u16 ChangeEventRecordCounter(EventRecord *r, int dir);
extern char ClueSourceName[] FAR_DATA;   /* source file name of the clue loader (assert strings) */
extern char D_8008F510[] FAR_DATA;   /* sprintf format of the clue sub file name */
int CluesHandler(u32 key, const u8 *sub);
u16 MapEventIdToIndex(u32 id);
u16 ChangeEventCounter(u32 id, int a, int b);
u16 GetCurrentMissionLevel(void);
u16 LookupLevelPair(u32 a, u16 *x, u16 *y);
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
void SetCameraField82(void);
int FindExtraLinkTarget(u32 index, PathGraph *g, PathGraph **outGraph, PathNode **outNode);
u32 GetBlockRecordByte1(void *obj);
u16 GetEnemyActivityFlag(FileSlot *s);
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
extern char CameraSourceName[] FAR_DATA;       /* file name for asserts of the camera code */
extern u32 SecondCameraObject FAR_DATA;          /* request of the second camera slot */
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
void DrawGameStateDebugLine(int a);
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
extern s32 ZeroVector[] FAR_DATA;        /* zero vector */
s16 GetDirectionAngleXZ(const void *a, const void *b);
int ApproxDistanceXZ(const void *a, const void *b);
int GetDistanceXZ(const void *a, const void *b);
u8 *FindNearestEnemy(void);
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
FileSlot *CreateVehicleSpawner(void *p);
void StopAllSourceSounds(void *p);
void DecrementObjectHitTimer(void *p);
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
void RegisterActorInCell2(Actor *a, int b) __asm__("RegisterActorInCell");
int VehicleSlotState(FileSlot *slot);
void ComputeVehicleSidePoints(void *a, void *b);
extern u8 VehicleKindRecords[] FAR_DATA;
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
extern u32 CurrentVehicleMode FAR_DATA;
extern u16 D_80010002[] FAR_DATA;        /* cell table words at 0x80010000, this is the upper halfword of word 0 */
extern u8 VehicleTargetTable[] FAR_DATA;

extern char VehicleSourceName[] FAR_DATA;        /* source file name of the vehicle code (assert strings) */
extern u8 D_8008EC94[] FAR_DATA;
extern const s16 RelativePlacementOffset[] FAR_DATA;  /* 8 bytes: an offset vector (3 halfwords) for PlaceActorRelativeTo */
extern u32 SteeringInputMask FAR_DATA;          /* bit mask of the input directions seen by ApplySteeringFeedback */
int VehicleSpawnerState(FileSlot *slot);
int PickVehicleSpawnPoint(s32 *pos, s16 *aux, int mode);
u16 IsCellTypeInDirection(u32 code, s32 *pos, u32 flag);
u8 GetSpawnerByte(u8 idx);
void PickRandomVehicleTarget(Vehicle *o, Vehicle *v);
void SwitchVehicleStateIfIdle(Vehicle *v);
void IncrementObjectHitTimer(void *obj);
int GetGroundDistanceShifted(const void *a, const void *b) __asm__("GetGroundDistanceShifted");
s16 StartObjectLoopSound(void *obj, int kind);
void PlayEffectSound3B(const void *pos);
void PlayEffectSound3A(const void *pos);
void PlayEffectSound3C(const void *pos);
void UpdateObjectLoopSound(void *obj);
void UpdateCapeSimulation(void *obj);
struct AnimRec;
s16 StartPieceScript(void *map, void *queue, int n, const void *pos, struct AnimRec *anim);
extern s16 CrashSceneTimer FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
FileSlot *FindNearestVisibleObject(FileSlot *slot, FileSlot **out);
void VehicleCollisionResponse(FileSlot *slot, FileSlot *b);
s32 NormalizeVectorExact(Vec3 *v);
int IsObjectVisibleInMode2(void *obj);
int SquareRoot0(int a);
void BreakModelIntoDebris(void *a, void *b);
FileSlot *CreateEffectEmitter(void *a, int b);
int PlayerSlotState(FileSlot *slot);
void AddTrailSegment(void *dst, const void *src);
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
void SpawnVehicleDust(Vehicle *v, int a);

/* ---- ovl2_player: the player actor handler and the player slots ---- */
extern FileSlot *PlayerSlots[8] FAR_DATA;     /* player slots (0 = free) */
extern void *PlayerFilesBuffer FAR_DATA;            /* buffer for the player files */
extern u8 D_800CFF44[] FAR_DATA;
extern char PlayerFileNames[] FAR_DATA;           /* 3 x 0x60 byte records, the first bytes of each are a file name */
extern u8 D_800D28C9 FAR_DATA, D_800D28CA FAR_DATA, D_800D28CB FAR_DATA;
extern u32 MarkedBitSet[] FAR_DATA;            /* bit set */
extern const u8 PlayerSourceName[] FAR_DATA, D_8008D1A0[] FAR_DATA;
void AllocSfxSpuMemory(u32 size);
u8 *ReleaseFirstActiveActor(void);
void ResetActor(u8 *a);
u32 CreateHelperObject(Actor *a);
void ForgetCursorMenu(void);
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
void UpdatePlayerStatus(Actor *a, Fsm *f, const s32 *p);
void EmptyPlayerEnergy(Actor *a);
void SetupAllPlayers(int mode);
void RunComboScript(Actor *actor, int a1, int a2, ScriptRec *base);
void UpdateObjectDifficultyFlag(void);
u16 BuildCapeMesh(void *obj);
void SetHudLeftPicture(int a);
void ResetActorsAndRecords(void);
FileSlot *SpawnProjectileForActor(Actor *b, Actor *a, void *pos, int kind) __asm__("SpawnProjectile");
int StartActorAnimation(u8 *a, u32 id);
int StartActorAnimationAtSpeed(u8 *a, u32 id, u32 speed);
int SetActorAnimationMovement(u8 *a, u32 id, u32 speed);
void PlayRandomSoundFromTable(const void *pos);
int TurnObjectTowards(int a, int b, int c);
u32 ScreenColourSweepState(FileSlot *f);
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
extern u8 StickYByte FAR_DATA;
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
void DrawActorHud(Actor *a, FileSlot *slot, Actor *c);
FileSlot *TestWeaponSwingHit(Actor *a, FileSlot *slot, Actor *c);
void PickLockOnTarget(Actor *a, Actor *b);
void PlaceActorRelativeTo(Actor *out, Actor *src);
void VehicleFall(Vehicle *v);
void PlayRandomEnemySound(void);
void ClearMusicState(void);
u32 GetEffectMode(void);
void EndMuzzleFlash(void *obj);
void *AllocParticle(Actor *a, void *list);
void UpdateParticleChain(void *list, u32 (*fn)(Particle *));
void DrawParticleChain(Actor *a, void *tex, void *list);
FileSlot *CreateMuzzleFlash(void *obj, int a);
void SetHudBlendValue(int a);
void StartScreenFlash(int a, int b, int c, int d, int e, int f, int g, int h);
void SetCameraTargetActor3(s32 a, s16 *b, const void *c) __asm__("SetCameraTargetActor");
void StartActorMovement(u8 *a);
void OpenGadgetScreen(void);
u16 IsActorIdListed(Actor *a);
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
extern u16 ComboHistory[] FAR_DATA, ComboStepList[] FAR_DATA, ComboInput[] FAR_DATA;
extern const u32 ComboStepTables[] FAR_DATA;
extern s16 D_80069E82 FAR_DATA;
extern u32 D_800D29B0 FAR_DATA;
extern const u8 D_8008D310[] FAR_DATA, D_8008D384[] FAR_DATA, D_8008D390[] FAR_DATA;
void ChangeSpawnKindWithFade(int type);
void PushActorFromMapEdge(s16 *out, const Vec3 *pos);

#endif

/* ---- ovl2_enemies: enemies (list of scene objects, sorting, per kind tables) ---- */
extern char EnemySourceName[] FAR_DATA;       /* source file name of the enemy code (assert strings) */
extern u8 *EnemyRecordTable FAR_DATA;          /* table of 210 byte records (one per level / kind), halfwords at 0x8C */
extern u16 DefaultEnemyValues[] FAR_DATA;        /* default values of the halfwords at 0x8C of a EnemyRecordTable record */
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
int GetDirectionAngleXZ2(const void *a, const void *b) __asm__("GetDirectionAngleXZ");
int GetVehicleModeOf(void *obj) __asm__("GetVehicleMode");
extern PathGraph *LastNumberedGraph FAR_DATA;   /* the path graph whose numbering RebuildNodeNumbering built last */
u32 PickWeightedValue(FileSlot *s, s16 id, u16 mode);
void MoveWalkerToNode(void *obj, s16 cell, u8 node);
void ClearWalkerNodes(void *obj);
extern u32 D_800D29BC FAR_DATA;
extern u8 D_800D15D8[] FAR_DATA;         /* table of 40 byte records (halfword 0 = distance) */
extern u16 GraphNeighbourOffsets[] FAR_DATA;        /* four neighbour cell offsets */
extern u16 D_800D3DD8 FAR_DATA;
extern void *LevelDataBase FAR_DATA;        /* level data base (enemy file goes 0x9800 behind it) */
extern u16 WorldObjectCount FAR_DATA;          /* number of world objects */
extern u8 D_8008F720[] FAR_DATA, D_8008F6CC[] FAR_DATA, D_8008F708[] FAR_DATA;
u32 GetEnemyRecordValue(void *obj);
u32 IsBossType(void *obj);
u32 IsEnemyRecordMark39(void *obj);
u32 IsObjectType37(void *obj);
void FindNearestOtherEnemy(s32 *dist, s16 *ang, void *obj, u16 *flag);
int HasZeroKindLimit(FileSlot *slot);
void PlaySoundFromSource(void *obj, int a);
int StartObjectScript(void *obj, void *p, u32 c);
u16 IsInMissionProgressWindow(u32 a, u32 len);
int EnemyAiHub(FileSlot *s);
void SetBossValue(int a);
void SetBossCounter(int a);
void SetBossObject(int a);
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
u32 IsSlotEnemyType37(FileSlot *s);
u32 IsEnemyType21Or22(FileSlot *s);
u32 IsEnemyRecordMarkNot27(FileSlot *s);
void InitRingEntries(void *rec);
void EnemyHitReaction(Actor *from, FileSlot *slot, FileSlot *src, int anim, u16 power);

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

void ResetNearClipIfMatches(int v);
u8 RandomByteInRange(u8 lo, u8 hi);
void UpdateScreenFlash(u8 idx);
void SetMinimapNibble(s16 x, s16 y, s16 val);
void UpdateMinimapScroll(void);
void StartMinimapScroll(MapScrollCb cb);
extern Rect D_800D08EC FAR_DATA;
extern u8 D_800D08F4[] FAR_DATA;
u8 GetMissionTableByte(void);
u16 GetCurrentLevelId(void);
int GetVectorAngle(int x, int y);
void SetDefaultScreenOffset(void);
void DrawMinimapDisc(Actor *a, int b, u8 *p);
void DrawHudQuadRow(int count, int base);
extern u8 MissionProgress FAR_DATA;
extern u8 WhiteRgb[] FAR_DATA;
void SetScreenOffset(int x, int y);
extern u32 PrimitiveBufferCursor FAR_DATA, PrimitiveBufferEnd FAR_DATA, PrimitiveCount FAR_DATA;
extern u8 AreaVariant[] FAR_DATA, CurrentLevelNumber[] FAR_DATA, EffectModeBits[] FAR_DATA;
extern s16 HudPictureIndices[] FAR_DATA;
extern u8 HudMessageTimer FAR_DATA, HudMessageId FAR_DATA;
extern u8 D_800D0704[] FAR_DATA, D_800D0708[] FAR_DATA, D_800D070C[] FAR_DATA, D_800D0710[] FAR_DATA;
extern u8 *HudMessageColours FAR_DATA;
void SetHudLeftPicture(int v);
void SetHudRightPicture(int v);
void DrawSlidingTitle(const void *str);
void SelectHudMessageColours(u16 id);
void **AddHudTexturedQuad(void **out, u8 *base);
extern s16 HudBoxRows[] FAR_DATA;
extern u32 CurrentOrderingTable FAR_DATA;
void DrawHudBoxFrame(int slot, int blend, u8 *pics, u8 *colA, u8 *colB);
extern s16 D_800D074C[] FAR_DATA;
void DrawHudBar(FlashRec *box, int value, u8 *pics, int flag);
extern s8 D_800D08F8[] FAR_DATA;
extern u8 ClockHours FAR_DATA, ClockMinutes FAR_DATA;
extern s16 HudPictureBlocks[] FAR_DATA;
void DrawHudClock(int x, int y);
void DrawHudPictures(u8 *pics);
extern const char IntFormat[] FAR_DATA;                 /* "%d" */
extern u8 D_800D0900[] FAR_DATA, D_800D0904[] FAR_DATA, D_800D2919 FAR_DATA, D_800D291A FAR_DATA;
void DrawHudClockAndBoxes(u8 *pics, int x, int y);
void DrawHudFrameSlideIn(void);
void DrawHudCounters(u8 *pics);
extern s16 D_800D07A0[] FAR_DATA;
extern u8 D_800D0908[] FAR_DATA;
void DrawHudGauge(u8 *pics, const u8 *rgb, u16 v2, u16 v1, u16 x, u16 y);
extern u16 HudGaugeValue FAR_DATA;
void UpdatePlayerHudGauge(u8 *pics, Actor *a);
extern u16 HudBoxIds[] FAR_DATA;
extern s16 D_800D3E30 FAR_DATA;
void DrawHudBoxFrames(void);
extern s16 D_800D0788[] FAR_DATA;
void DrawHudPictureScaled(u8 *pics, int x, int y, u16 scale);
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
void DrawSelectedEntryText(int a, int b, HudItem *it);
void DrawSelectedEntryValueText(int a, int b, HudItem *it);
void ClearMenuEntryFields(HudMenu *m);
int CountVisibleMenuEntries(HudMenu *m);

/* ---- text_8009B620 part 2: HUD item lists ---- */
extern HudMenu FirstListMenu FAR_DATA, SecondListMenu FAR_DATA;
extern s16 PanelTextIndices[] FAR_DATA;                         /* 3 text indices per entry */
extern Rect D_800D0930 FAR_DATA;
extern u8 D_800D0938[] FAR_DATA;
extern s16 PaneScrollStep FAR_DATA;
HudItem *FindMenuEntry(HudMenu *m, u16 mask, s16 key);
HudItem *FindHudItem(u16 mask, s16 key);
void SetHudItemValue(HudItem *it, u32 a1, u32 a2, const u8 *tbl);
void RefreshHudItemLists(void);
void ResetPaneSelection(u8 *a);
void DrawPanelDescription(int sel);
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
void DrawGadgetSelectionScreen(void);
void StepPaneKeyRepeat(void *a0, HudPane *pane);
void ClearPaneKeyRepeat(void *a0, HudPane *pane);
void UpdatePane(HudPane *pane);
void UpdatePaneWithText1(void);
void UpdatePaneWithText0(void);
void ScrollPanePrevious(void *a0, HudPane *pane);
void ScrollPaneNext(void *a0, HudPane *pane);
void SelectGadgetItem(HudItem *it);
void DrawGadgetCarousel(HudPane *pane);
void SelectNextListEntry(HudItem *it, HudPane *pane);
void SelectPreviousListEntry(HudItem *it, HudPane *pane);
u16 AdvanceGameClock(int a);
void PlayEffectSound14(void);

/* ---- text_8009B620 part 3: pane callbacks ---- */
extern s32 GadgetSavedState FAR_DATA, PauseSavedState FAR_DATA;
extern HudMenu ThirdMenu FAR_DATA;
void DisableStickAsDpad(void);
void ClearMenuStack(void);
void ToggleMenuFlag(void);
void PopMenu(int a, int b);
void ResumeSound(void);
void ToggleGadgetSelection(HudItem *it);
void CloseGadgetScreen(void);
void StartGadgetPanelSlideOut(void);
void OnOtherPanelClosed(void);
void StartOtherPanelSlide(void);
void ShowSecondListMenu(void);
void StartSecondListSlide(void);
void ShowFirstListMenu(void);
void StartFirstListSlide(void);
void ShowThirdMenu(void);
void StartThirdMenuSlide(void);
void DrawTiledBackdrop(u16 cx, u16 cy, s16 scale, u16 idx);
extern u16 BackdropLightPhases[2] FAR_DATA;
extern s16 BackdropLightX FAR_DATA, BackdropLightY FAR_DATA, FirstListCount FAR_DATA, SecondListCount FAR_DATA;
extern HudMenu *PreviousMenu FAR_DATA;
extern s16 SineTable[];
HudMenu *GetCurrentMenu(void);
void SetOnlyMenu(HudMenu *m);
void DrawMenu(void *menu, int x, int y);
void RunCurrentMenuInput(void);
void MoveBackdropLight(void);
void BeginGadgetScreenFrame(void);
void OpenGadgetScreen(void);
extern u32 D_80071ED0 FAR_DATA, D_80071ED4 FAR_DATA, D_80071ED8 FAR_DATA, D_80072010 FAR_DATA, D_80071DD8 FAR_DATA, D_80071DDC FAR_DATA, D_80071EBC FAR_DATA;
extern const char D_8008D40C[] FAR_DATA, D_8008D420[] FAR_DATA, D_8008D438[] FAR_DATA;
extern const char *D_80071E7C FAR_DATA;
void DrawCentredText(int x, char *s);
void SuspendLevelAudio(void);
void ResumeLevelAudio(void);
void DrawGadgetInfoWindow(HudPane *pane);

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
u16 CompareScriptValues(u32 a, u32 op, u32 b);
int ScriptIllegalOpcode(const u8 *cmd, Fsm *f);
int ScriptDebugMarker(const u8 *cmd, Fsm *f);
int ScriptPressKey(const u8 *cmd, Fsm *f);
int ScriptWaitVarCompare(const u8 *cmd, Fsm *f);
int ScriptTerminateIfVar(const u8 *cmd, Fsm *f);
int ScriptTerminateIfVarVar(const u8 *cmd, Fsm *f);
int ScriptWaitFlag(const u8 *cmd, Fsm *f);
int ScriptTerminateIfFlag(const u8 *cmd, Fsm *f);
int ScriptLoopBegin(const u8 *cmd, Fsm *f);
int ScriptLoopEnd(const u8 *cmd, Fsm *f);
int ScriptWaitTenths(const u8 *cmd, Fsm *f);
int ScriptWaitSeconds(const u8 *cmd, Fsm *f);
int ScriptWaitFrames(const u8 *cmd, Fsm *f);
int ScriptVarAdd(const u8 *cmd, Fsm *f);
int ScriptVarAddVars(const u8 *cmd, Fsm *f);
int ScriptVarRandom(const u8 *cmd, Fsm *f);
int ScriptVarSub(const u8 *cmd, Fsm *f);
int ScriptVarSet(const u8 *cmd, Fsm *f);
int ScriptVarCopy(const u8 *cmd, Fsm *f);
int ScriptSetFlag(const u8 *cmd, Fsm *f);
int ScriptClearFlag(const u8 *cmd, Fsm *f);
int ScriptToggleFlag(const u8 *cmd, Fsm *f);
int ScriptStartEvent(const u8 *cmd, Fsm *f);
int ScriptDisableEvent(const u8 *cmd, Fsm *f);
int ScriptStopEvent(const u8 *cmd, Fsm *f);
int JumpToScriptLine(const u8 *cmd, Fsm *f, int n, int line);
int ScriptGotoEvent(const u8 *cmd, Fsm *f);
int ScriptIfVarEqualGoto(const u8 *cmd, Fsm *f);
int ScriptIfVarNotEqualGoto(const u8 *cmd, Fsm *f);
int ScriptIfFlagSetGoto(const u8 *cmd, Fsm *f);
int ScriptIfFlagClearGoto(const u8 *cmd, Fsm *f);
int ScriptGotoEventIfFlag(const u8 *cmd, Fsm *f);
int ScriptStartAnim(const u8 *cmd, Fsm *f);
int ScriptForceAnim(const u8 *cmd, Fsm *f);
int ScriptSetFrame(const u8 *cmd, Fsm *f);
int ScriptAnimPowerAdd(const u8 *cmd, Fsm *f);
int ScriptAnimPowerSub(const u8 *cmd, Fsm *f);
u16 ResolveAnimPower(u32 v);
int ScriptAnimPowerSet(const u8 *cmd, Fsm *f);
int ScriptSetFrameRandomWait(const u8 *cmd, Fsm *f);
int ScriptResetAnim(const u8 *cmd, Fsm *f);
int ScriptFullDebugging(const u8 *cmd, Fsm *f);
s16 ScriptSlotState(Fsm *f);
int ScriptSlotCallback(Fsm *f);
s16 StartAnimLoopScript(void *piece, void *queue, int idx);
void StartPieceAnimationLoops(void *piece);
void StartPieceScripts(void *piece);
void StartScriptInAllPieces(int n);
void ClearScriptVars(u32 lo, u32 hi);
void ClearScriptFlags(u32 lo, u32 hi);
extern u8 D_800D28F7 FAR_DATA;

/* ---- text_8009B620 part 5: pause / sound option menu (0x800A010C..0x800A0BC0) ---- */
extern u8 MainPauseMenu[] FAR_DATA, SoundSubMenu[] FAR_DATA, SpinningModelScale[] FAR_DATA;
extern u16 D_800D05E8 FAR_DATA, SpinningModelId FAR_DATA;
extern s16 D_800D0662 FAR_DATA, SoundMenuCursor FAR_DATA, SoundMenuMode FAR_DATA, SpinningModelTimer FAR_DATA;
extern const char D_8008D454[] FAR_DATA;
extern const char *D_80071FFC FAR_DATA, *D_80072008 FAR_DATA, *D_8007200C FAR_DATA, *D_80071FF8 FAR_DATA, *D_80072004 FAR_DATA;
void PauseSound(void);
void DrawSpinningModel(void);
void StartSpinningModel(int v);
void DrawHudItemName(u16 *x, u16 *y, HudItem *it);
void DrawHudSliderRow(u16 *x, u16 *y, HudItem *it);
void ActivateMainPauseMenu(void);
void ActivateSoundSubMenu(HudItem *it);
void DrawSoundOptionHelp(void *a0, void *a1, HudItem *it, HudPane *pane);
void PauseMenuAction(HudItem *it, HudPane *pane);
void ChangeSliderVolume(HudItem *it, void *unused, int delta);
void SliderStepUp(HudItem *it, void *a1);
void SliderStepDown(HudItem *it, void *a1);
extern s16 SpinAngle0 FAR_DATA, SpinAngle1 FAR_DATA, SpinAngle2 FAR_DATA;
extern char *PauseText FAR_DATA;
extern u16 ClockTicks FAR_DATA;
extern u8 MissionsDone FAR_DATA, D_800D287A FAR_DATA, D_800D292F FAR_DATA, D_800D28F6 FAR_DATA, MissionLevelTableRound1[] FAR_DATA, MissionLevelTableRound2[] FAR_DATA, MissionTableBytes[] FAR_DATA, D_800D28C0[] FAR_DATA, D_800D28BE[] FAR_DATA;
void FinishCurrentMission(void);
void StartMission(void);
u8 GetMissionLevelTableByte(void);
void StoreClockInLevelRecord(void);

/* ---- text_8009B620 part 6: mission tables (0x800A3190..) ---- */
extern u8 CurrentLevelProgress[] FAR_DATA, LevelProgressBytes[] FAR_DATA, LevelVisitCounts[] FAR_DATA, D_800D28F5 FAR_DATA;
extern u16 LevelStateBits[] FAR_DATA;
void UpdateLevelState(void);
void ShuffleLevelTable(u32 lo, u32 hi);
void CopyBuffer(void *local, void *buf, int size, u32 mode);
extern u32 RandomTimeStamp FAR_DATA, D_800D276C FAR_DATA, NostalgiaHighScore FAR_DATA;
extern u16 D_800D1BA8 FAR_DATA, D_80082B80 FAR_DATA;
extern s16 WipeBarHeight FAR_DATA, WipeBarPosition FAR_DATA;
extern u8 D_800D1088[] FAR_DATA, D_800D1078[] FAR_DATA, D_800D10A0[] FAR_DATA, D_800D1090[] FAR_DATA;
extern const char D_8008DE80[] FAR_DATA, D_8008DE90[] FAR_DATA, D_8008DE94[] FAR_DATA, D_8008DE98[] FAR_DATA, D_8008DE9C[] FAR_DATA, D_8008DEA0[] FAR_DATA,
    D_8008DEA8[] FAR_DATA, D_8008DEB0[] FAR_DATA, D_8008DF40[] FAR_DATA, D_8008DF4C[] FAR_DATA, D_8008DF54[] FAR_DATA;
void CopyGameProgress(u8 *buf, u32 mode);
void LoadGameProgress(void *buf);
void SaveGameProgress(u8 *buf);
void DrawSkyScenery(void);
void DrawScrollingBackground(void);
void UpdateWipeBarHeight(void);
void UpdateWipeBarPosition(void);
int ScriptSetRoundStateFlags(const u8 *cmd, Fsm *f);
int ScriptEnterState7(const u8 *cmd, Fsm *f);
int ScriptWaitLevelState(const u8 *cmd, Fsm *f);
void SetRoundStateFlags(void);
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
u32 AppendByteToBuffer(u8 *buf, u8 v, u32 n, u32 max);
int FindByteInBuffer(u32 key, u8 *buf, u32 n);
u32 CollectDoorDirections(u8 *buf, s32 *pos);
extern u32 HelperObject FAR_DATA, ObjectKindSounds[] FAR_DATA;
extern s16 D_800D2B3A[] FAR_DATA;
extern const u8 D_8008ED10[] FAR_DATA;
void StartMusic(u32 a, void *b);
void PlaceObjectOnSpawnPoint(FileSlot *s1, Fsm *unused);
u32 StartObjectKindSound(u8 *o);
void NotifyPlayerOfSlotTarget(FileSlot *slot, u32 flag);
void ReplaceHelperObject(Actor *a);
void FreeHelperObject(void);
void UpdateHelperObject(void);
void GetPlayerModelTables(u32 id, u32 *a1, u32 *a2, u32 *a3);
u32 GetObjectFacingAngle(u8 *o);
u16 ClearObjectVertexCache(u8 *o);
u32 FillObjectVertexCache(u8 *o);
int ClothHelperState(FileSlot *s);
void ApplyMatrixSV(void *m, void *in, void *out);
extern u32 CapeColourTables[] FAR_DATA;
void CopyParentPlacement(u8 *o);
void AttachToParent(u8 *o);
void DetachFromParent(u8 *o);
u32 FindNearestCacheVertex(u8 *o, s16 *v);
void PullPointTowards(u16 *dst, s16 *src, u32 dist);
u32 StepRopeVertex(u8 *o, s16 *v);
extern u8 DefaultTriggerEntry[] FAR_DATA;
void DragRopeToBodyModel(u8 *o, u8 *player);
void DragRopeToModelEntry0(u8 *o);
u32 FireTriggerPair(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *a4, u8 *piece);
u32 FireTrigger(u32 unused, u32 mask, u32 lvl, u8 *a3, u8 *piece);
int ScriptSetTriggerRepeat(const u8 *cmd, Fsm *f);
void SwitchOnMapLight(u32 idx, u8 *piece);
void SwitchOffMapLight(u32 idx, u8 *piece);
void UpdatePieceLights(u8 *piece);
int ScriptMapLightPowerAdd(const u8 *cmd, Fsm *f);
int ScriptMapLightPowerSub(const u8 *cmd, Fsm *f);
int ScriptMapLightPowerSet(const u8 *cmd, Fsm *f);
extern u8 D_800D28A1[] FAR_DATA;
void StepLightRecords(u8 *rec, u8 *out, int n);
extern u8 GlobalLightRecords[] FAR_DATA, LightColourTable[] FAR_DATA, BlendedLightColours[] FAR_DATA, LastBlendColour[] FAR_DATA;
extern u8 D_800D1489 FAR_DATA, D_800D14D9 FAR_DATA, D_800D149D FAR_DATA, D_800D14ED FAR_DATA, D_800D28FB FAR_DATA, D_800D28FA FAR_DATA;
extern u16 LastBlendAmount FAR_DATA;
void UpdateMapLights(void);
void UpdateGlobalLights(void);
void ResetGlobalLights(void);
u8 *BlendGlobalLights(u8 *col, u32 t);
void UpdateLightFlashes(void);
void ClearLightFlashes(void);
extern u32 LightFlashCursor FAR_DATA;
extern u8 LightFlashTable[] FAR_DATA, LightFlashSaved[] FAR_DATA;
int ApproxDistance3D(const s32 *a, const s32 *b);
int AllocLightFlash(void);
void StartCellLightFlashes(s32 *pos, u32 limit);
u32 IsPointInBox(s32 *a, s32 *b, s16 *box);
void *GetPlayerIfInHitBox(s32 *pos);
u32 AddStatusEffect(s32 step, u32 id, u32 *flags, u8 *cnt);
u16 ApplyPickupToPlayer(FileSlot *slot, u32 id, u32 amount, s16 *o1, s16 *o2);
u32 RemapPickupIdByRound(u8 *p, u32 id);
u32 GivePickupRecord(FileSlot *player, u8 *unused, u8 *o, u8 *rec);
void ClampObjectHeight(u8 *o);
int PickupLogicState(FileSlot *s);
extern u32 PickupStateFunctions[] FAR_DATA;
extern const u8 D_8008F320[] FAR_DATA;
int HoveringPickupState(FileSlot *s);
int FallingPickupState(FileSlot *s);
FileSlot *CreatePickupObject(void *list, u8 *piece, u32 idx);
extern const u8 D_8008F330[] FAR_DATA, D_8008F33C[] FAR_DATA;
void SpawnPiecePickups(u8 *piece);
u32 SpawnDeferredPickup(u8 *piece, s32 *pos);
u32 IsValidPickupIndex(void *unused, u8 *obj, u32 idx, const void *name);
int ScriptPickupActivityAdd(const u8 *cmd, Fsm *f);
int ScriptPickupActivitySub(const u8 *cmd, Fsm *f);
extern const u8 D_8008F348[] FAR_DATA, D_8008F354[] FAR_DATA, D_8008F364[] FAR_DATA, D_8008F378[] FAR_DATA;
int ScriptPickupActivitySet(const u8 *cmd, Fsm *f);
int ScriptMovePickupNearby(const u8 *cmd, Fsm *f);
u32 TestPickupEntry(u32 mode, u32 value, u8 *e);
int ScriptWaitPickupTest(const u8 *cmd, Fsm *f);
extern const u8 D_8008F384[] FAR_DATA;
extern u8 ShotDamageRecords[] FAR_DATA, ProjectileKinds[] FAR_DATA;
int ScriptBranchPickupTest(const u8 *cmd, Fsm *f);
int ScriptGivePickup(const u8 *cmd, Fsm *f);
s16 GetShotDamageIndex(s16 idx);
void InitSlotObject(FileSlot *s);
int ApplyAreaDamage(FileSlot *vs, u8 *vo, int radius, u32 dmg, int z);
void ApplyHitRecord(u32 *rec, FileSlot *vs, u8 *vo, u8 *att);
extern s32 MoveStepX FAR_DATA, MoveStepY FAR_DATA, MoveStepZ FAR_DATA;
u32 ParticleGreyPuff(u8 *p);
u32 ParticleBrightSpark(u8 *p);
u32 ParticleFlash(u8 *p);
u32 ParticleShrinkingSmoke(u8 *p);
extern u16 ParticleAngleCounter FAR_DATA, EffectCounter FAR_DATA;
extern u32 D_800D15B8 FAR_DATA;
u32 ParticleGlow(u8 *p);
u32 IsSlotKindListed(u8 *list, FileSlot *s);
void InitParticleAngle(u8 *p);
void ParticleExpandingRing(u8 *p);
void ResetEffectCounter(void);
s16 GetEffectCounter(void);
u32 TryIncrementEffectCounter(void);
void DecrementEffectCounter(void);
void ResetEffectCounters(void);
extern u8 D_800D1B84 FAR_DATA, D_800D1B85 FAR_DATA, D_800D1B86 FAR_DATA, D_800D1B88 FAR_DATA, D_800D1B89 FAR_DATA, D_800D1B8A FAR_DATA;
u32 ParticleRingFlash1(u8 *p);
u32 ParticleRingFlash2(u8 *p);
u32 ParticleRingFlash3(u8 *p);
u32 ParticleRingFlash4(u8 *p);
void SetParticleColour(const u8 *rgb);
void CopyParticleColour(void);
void SetColourBlue(u8 b);
u32 ParticleSparkle(u8 *p);
extern u32 ThrowSoundTick FAR_DATA;
u32 ParticleBurstFlash(u8 *p);
u32 ParticleSparkleDrift(u8 *p);
u32 ParticleSparkleShortLife(u8 *p);
u32 ParticleSparkleLarge(u8 *p);
u32 ParticleSparkleSmall(u8 *p);
u32 ParticleShrinkingSparkle(u8 *p);
u32 ParticleFadingSpark(u8 *p);
u32 ParticleFallingEmber(u8 *p);
u32 ParticleLargeFallingEmber(u8 *p);
u32 ParticleAnimatedSprite(u8 *p);
u32 ParticleInitOnly(u8 *p);
u32 ParticleSpinningSprite(u8 *p);
u8 *AllocActorParticle(Actor *a, void *list);
void DrawActorParticles(Actor *a, void *tex, void *list, u8 *desc);
void AddPlayerStatusEffect(s16 x);
void PlayThrowSoundOncePerTick(const s32 *p);
u32 ParticleRandomSpeck(u8 *p);
void EmptyOvl2Function(void);
extern u8 D_800D2927 FAR_DATA;
u16 MoveActorOfSlot(FileSlot *slot, Actor *a, MoveOut *out);
void ClearParticleList(u8 *list);
FileSlot *CreateOrbitingSparks(void *p);
void EndOrbitingSparks(void *p);
FileSlot *CreatePlayerGlow(void);
void *FindTargetForObject(u8 *obj, u32 a, u8 *col, u32 range);
u32 ThrownProjectileState(FileSlot *f);
void SteerHomingProjectile(u8 *p, FileSlot *s);
u32 HomingMissileState(FileSlot *f);
u32 SimpleProjectileState(FileSlot *f);
extern u32 D_800D29AC FAR_DATA;
u8 *GetBossObject(void);
void MarkObjectHitByExplosion(void *p);
void PlayEffectSound13(u8 *p, int a);
void DrawFlareAtWorldPos(u8 *p, int a);
u32 SparkBurstState(FileSlot *f);
u32 PlayerChargeAuraState(FileSlot *f);
u32 SeekingProjectileState(FileSlot *f);
u32 LightningState(FileSlot *f);
void FreeParticleChain(u8 *list);
u32 ShortLivedProjectileState(FileSlot *f);
u32 StepBouncingObject(FileSlot *f, u8 *a, u8 *desc, MoveOut *out);
u32 TimedExplosionState(FileSlot *f);
u32 SparkRingState(FileSlot *f);
u32 SpiralSparkEmitterState(FileSlot *f);
u32 DrainBeamState(FileSlot *f);
u32 FindObjectInViewCone(u8 *a, u16 *ang, u8 **obj);
extern u16 D_80082B60 FAR_DATA;
extern s16 GuidedHeading FAR_DATA;
extern u8 D_800D1B91 FAR_DATA, D_800D1B90 FAR_DATA;
void AgeParticleChain(u8 *list);
u32 GuidedProjectileState(FileSlot *f);
u32 BouncingThrownObjectState(FileSlot *f);
void HitOrAlertAllEnemies(u32 mode);
u32 BouncingThrownObjectState2(FileSlot *f);
u32 HeldBeamWeaponState(FileSlot *f);
u32 IsValidMeleeTarget(FileSlot *s);
extern u16 WindPhase FAR_DATA;
int ScriptSetGameFlag(const u8 *cmd, Fsm *f);
FileSlot *CreateEnemyFromChunk(void *list, MapObj *world, u16 idx);
void RemoveEnemySlot(FileSlot *s);
extern s16 EnemyCounter FAR_DATA;
u32 AddGraphNeighbour(u32 id, u8 *e);
void MakeNodeGraphSymmetric(u8 *world);
void InitWorldAfterLoad(MapObj *world);
u32 EnemyRecordExists(u8 *world, void *unused, u32 idx);
int ScriptEnemyActivityAdd(const u8 *cmd, Fsm *f);
int ScriptEnemyActivitySub(const u8 *cmd, Fsm *f);
int ScriptEnemyActivitySet(const u8 *cmd, Fsm *f);
int ScriptMoveEnemyToScriptObject(const u8 *cmd, Fsm *f);
u32 TestEnemyRecord(u32 mode, u32 a1, u8 *p);
int ScriptWaitEnemyTest(const u8 *cmd, Fsm *f);
int ScriptBranchEnemyTest(const u8 *cmd, Fsm *f);
int ScriptRemoveAllEnemies(void);
void InitRingEntry(u8 *p);
extern u8 D_800D2923 FAR_DATA, D_800D1FC0[] FAR_DATA;
void MarkEnemyInRound2(void *arg0, u8 *o);
void ClampEnemyCounter(void);
void InitEnemyObject(void *arg0, u8 *o, u8 *p);
u32 IsOtherObjectFlagged(FileSlot *self);
u32 EnemyHitState(Fsm *f, u8 *m, u8 *o, u8 *rec, u32 kind_);
extern u16 BossCounter FAR_DATA;
extern s16 BossValue FAR_DATA;
extern u8 *BossObject FAR_DATA;
void ResetAndActivateActor(void *p);
void BreakObjectIntoDebris(void *a, void *b, int c);
void UpdateEnemyTimers(FileSlot *f, u8 *o, u8 *tgt, u8 *pos);
u32 IsEnemyModelNotReady(void *unused, s16 *m, u8 *rec);
u32 ReleaseEnemyBlock(FileSlot *slot, u8 *r);
u32 CreateEnemyBlock(FileSlot *slot, u8 *r, u8 *rec);
void TriggerEnemyAlert(FileSlot *f, u8 *o, u32 mode);
u32 EndEnemyAttackReady(FileSlot *f, u8 *o);
u32 CleanupBossHelper(void *unused, u8 *o);
u32 GetBossCounter(void);
void SetBossCounter(int v);
void SetBossValue(int v);
int GetBossValue(void);
void CountPlayerPush(FileSlot *slot);
extern const u8 BossParticleColours[] FAR_DATA;
u32 GetScaledEnemyHealth(FileSlot *slot);
void SpawnBossProjectileEffect(s32 *pos, u32 kind_);
int GetEnemyCounter(void);
void IncrementEnemyCounter(void);
int GetNChunkValue(const u16 *p);
u32 ScaleDamageByLevelRecord(FileSlot *slot, u32 mode_, u32 amount_);
u32 ComputeDamageFalloff(u32 amount, u32 radius, u32 dist);
u32 GetDistance3D(const s32 *pos, const s32 *p, s32 *out);
u16 TestProbeAtPositionSimple(MoveOut *out, Actor *a, const Vec3 *pos, int arg);
void PlayRandomSoundOfThree(u8 *p);
extern u16 D_800D2128[] FAR_DATA;
void BuildCollisionBox(u8 *obj, s16 *rec_, s32 *out, u32 flags);
FileSlot *FindObjectByBodyCapsules(const s32 *pos, void *list, u32 cls, u16 *outIdx, FileSlot *skip, u16 *outHit);
extern u8 ParticlePool[] FAR_DATA;
extern u8 *ParticleFreeList FAR_DATA;
extern u32 D_800D5438 FAR_DATA;
FileSlot *TestEnemyAttackOnPlayer(FileSlot *slot, FileSlot *src, u8 *wpn);
FileSlot *TestPlayerAttackOnEnemies(FileSlot *slot, FileSlot *src, u8 *wpn);
void InitParticlePool(void);
long RotTransPers4(void *v0, void *v1, void *v2, void *v3, s32 *sxy0, s32 *sxy1, s32 *sxy2, s32 *sxy3, s32 *p, s32 *flag);
void InitParticleFromEmitter(u8 *p, u8 *e, u8 *tex_);
void DrawParticleQuads(Actor *a_, u8 *o, u8 *tex, void *list);
extern u8 ViewMatrix[] FAR_DATA;
extern u8 EmitterDescriptors[] FAR_DATA;
void DrawFadingParticleSprites(u8 *d, u8 *a, u8 *tex, void *list);
void PlayEffectSoundAt(const s32 *pos, u32 id);
u32 ParticleEmitterState(FileSlot *f);
u32 MapParticleEmitterState(FileSlot *f);
void InitGreyPuff(u8 *p);
u32 ParticleFirePuff(u8 *p);
u32 ParticleSmokePuff(u8 *p);
u32 ParticleQuickPuff(u8 *p);
u32 ParticleRisingDust(u8 *p);
u32 ParticleExpandingRingBase(u8 *p);
u32 ParticleExpandingRingTex13(u8 *p);
u32 ParticleExpandingRingTex15(u8 *p);
u32 ParticleExpandingRingTex14(u8 *p);
u32 ParticleExpandingRingTex18(u8 *p);
u32 ParticleFlicker(u8 *p);
u32 ParticleFallingSpark(u8 *p);
u32 ParticleSmokeRing(u8 *p);
u32 ParticleTumblingDebris(u8 *p);
u32 ParticleRingFlashTex13(u8 *p);
u32 ParticleBigRingFlash(u8 *p);
u32 ParticleBigRingFlashA(u8 *p);
u32 ParticleBigRingFlashB(u8 *p);
u32 ParticleBigRingFlashC(u8 *p);
u32 ParticleBigRingFlashTex43(u8 *p);
u32 ParticleEmber(u8 *p);
extern u8 SmokeEmitterDescriptors[] FAR_DATA;
u32 WeaponGlowState(FileSlot *f);
u32 ParticleGlowingEmber(u8 *p);
u32 ParticleSpinningChip(u8 *p);
u32 ParticleHotEmber(u8 *p);
u32 SmokeEmitterState(FileSlot *f);
u32 ParticleSparkShower(u8 *p);
void ApplyRotMatrix(s16 *sv, s32 *out);
u32 ParticleRisingWisp(u8 *p);
u32 ParticleSparkShowerBlue(u8 *p);
u32 ParticleSparkShowerFolded(u8 *p);
u32 DebrisCloudState(FileSlot *f);
u32 CreateDebrisParticle(Actor *a, void *list, u16 *face, s16 *xy, u16 *zs);
void SpawnDebrisCloud(Actor *a_, void *m_, s16 *xy, u16 *zs, void *fn);
extern s16 D_800D25AA[] FAR_DATA, D_800D25AC[] FAR_DATA;
long RotTransPers(void *v0, s32 *sxy, s32 *p, s32 *flag);
void DrawScreenQuad(s32 x, s32 y, const u8 *tex, u32 bright_, u32 scale_, const u8 *col);
void DrawFlareSpiral(s16 *v, int bright);
u32 ParticleShrinkFade(u8 *p);
void MulMatrix(void *a, void *b);
extern u8 D_800D25B8[] FAR_DATA, D_800D2618[] FAR_DATA, D_800D25E8[] FAR_DATA, D_800D2648[] FAR_DATA;
u32 MuzzleFlashState(FileSlot *f);
u32 ParticleShrinkFade2(u8 *p);
void ApplyRotMatrixLV(void *v, void *out);
extern void *TrailBuffer FAR_DATA;
extern s16 TrailStart FAR_DATA, D_800D267E FAR_DATA;
extern u32 TrailColour FAR_DATA;
u32 ParticleBrightFlicker(u8 *p);
u32 OrbitingSparksState(FileSlot *f);
u32 PlayerGlowState(FileSlot *f);
void AllocTrailBuffer(void);
void FreeTrailBuffer(void);
void DrawTrail(void);
extern u8 EnemyBehaviourFunctions[] FAR_DATA;
extern const u8 D_8008F788[] FAR_DATA;
void GetScrollDelta(void *obj, void *out);
void RunActorCommandQueue(int unused, u8 *obj, s32 *pos);
int EnemyAiHub(FileSlot *f);
u16 MoveEnemyActor(FileSlot *slot, Actor *a, void *p, MoveOut *out);
