/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800A4404-0x800A637C: game play (source/overlay2/gamep1.c-like): scene set-up, loading and the main per-frame handlers. */
#include "ovl2.h"

// 0x800A4404
/* Plays the movie `movie` full screen over the current draw buffer: gets a VRAM area of 320 x 256 (fatal error when none),
 * runs PlayMovieFile with IsNoButtonHeld as the abort callback, frees the area and renders two empty frames. */
void PlayMovieFullScreen(void *movie)
{
    u8 ent[0x28];
    Rect src, dst;
    int buf = GetDrawBufferIndex();

    MarkVramRecord((Rect *)ent);
    if ((u16)AllocVramRegionMode3(ent, 0x140, 0x100) == 0) {
        CORE_FAIL(GamePlaySourceName, 0x523);
    }
    src.x = ((Rect *)ent)->x;
    src.y = ((Rect *)ent)->y;
    src.w = 0x140;
    src.h = 0x100;
    dst.x = DisplayBuffers[(s16)buf].view.x;
    dst.y = DisplayBuffers[(s16)buf].view.y;
    dst.w = 0x140;
    dst.h = 0x100;
    PlayMovieFile((MovieCb)IsNoButtonHeld, (MovieDesc *)movie, &src, &dst, 0);
    ReleaseVramEntry(ent);
    ClearOrderingTables();
    VSync(0);
    EndFrame();
    EndFrame();
}

// 0x800A4538
/* Level intro / outro: with bit 3 of GameStateFlags[0] plays the movie MovieDescB (MovieDescA when AreaVariant is 0) and runs
 * StartNextDifficultyRound; with b == 0xFF outside the states 0x11, 0xC and 0xD plays MovieDescC; in mode 2 of AreaVariant sets the
 * player up for the current scene (CurrentLevelNumber is 0xFF meanwhile). Returns the low 16 bits of a. */
int PlayLevelMovie(u32 a, u32 b)
{
    if (GameStateFlags[0] & 8) {
        PlayMovieFullScreen(AreaVariant[0] == 0 ? MovieDescA : MovieDescB);
        StartNextDifficultyRound();
    }
    if ((u16)b == 0xFF && GameState != 0x11 && (u32)(GameState - 0xC) >= 2) {
        PlayMovieFullScreen(MovieDescC);
    }
    if (AreaVariant[0] == 2) {
        u8 saved = CurrentLevelNumber[0];

        CurrentLevelNumber[0] = 0xFF;
        SetupPlayer(CurrentScene[0], EffectModeBits[0] & 3);
        CurrentLevelNumber[0] = saved;
    }
    return (u16)a;
}

// 0x800A4634
/* Scene shutdown: finishes the CD loading, lets the scene object run its exit handler when its flag bit 2 is set, stops
 * the sound, then releases everything of the level `CurrentSceneId` (map, models, fonts, textures, sprite lists, the eleven
 * slot lists) and the heap marks; the batcomputer / screen helpers are cleared for the levels that have them. */
void ShutdownScene(void)
{
    u8 *obj = (u8 *)CurrentScene[0]->field38;
    u32 cmd;
    u32 flags;

    while (LoadAssetFromCd() != 0) {
    }
    if (*(u32 *)(obj + 0x58) & 4) {
        ReleaseCarriedObject(obj, obj, CurrentScene[0], 0);
    }
    UpdateCdAudioChannels();
    cmd = 8;
    ReleaseSoundChannels(&cmd);
    flags = GameStateFlags[0];
    GameStateFlags[0] = flags & ~0x200;
    if ((flags & 0x1000) == 0) {
        RememberLevelStartPos(CurrentSceneId, CurrentScene[0]);
    }
    GameStateFlags[0] &= ~0x1000;
    StoreLeftLevelState(CurrentSceneId);
    SetVehicleMode(0);
    if (CurrentSceneId == 0x1A || (u32)(CurrentSceneId - 0x1D) < 2) {
        ShutdownOverlay5();
    }
    if (CurrentSceneId == 0 || (u32)(CurrentSceneId - 0x10) < 2) {
        FreeTrailBuffer();
    }
    StartExtraMapLoad();
    EndLevelMap(CurrentSceneId);
    FreeLevelSfxBank();
    ReleaseSceneModels(CurrentSceneId);
    LoadFixedTextureSlots(CurrentSceneId);
    SelectActors(CurrentSceneId);
    FreeMessageSlotsIfLoaded(CurrentSceneId);
    ClearScreenFxCallback();
    ClearSlotList(MapUpdateQueue);
    ClearSlotList(GameSlotList);
    ClearSlotList(D_800D2AB4);
    ClearSlotList(D_800D2AA4);
    ClearSlotList(ObjectQueue);
    ClearSlotList(ScriptSlotList);
    ClearSlotList(EffectSlotList[0]);
    ClearSlotList(StateSlotList);
    ClearSlotList(VisibleObjectList);
    ClearSlotList(D_800D2AB8);
    FreeAllPooledSlots();
    FreeEnemyTable();
    MergeFreeBlocks();
}

// 0x800A4880
/* Level change: shuts the old level down (ShutdownScene), then loads level `id` step by step (the progress markers
 * 0x28 .. 0x64 go to the load screen via SetLoadingProgress): loading screen, level data, textures, models, map cells around
 * the start position (QueueMapBlockSlots / StartLoadingAroundCell depending on the map flags), enemies, camera, the slot lists and
 * the batcomputer overlay for the levels 0x1A / 0x1D / 0x1E; sets GameState for the new level, CurrentSceneId = id and
 * plays the level's music (StartLevelMusic). The three bytes the original writes to its stack (0x1B, 0x1B, 0x26) are
 * never read and are not reproduced. */
void ChangeLevel(int id)
{
    StartPos pos;
    u32 scene;
    u32 s1;
    u32 s0;
    u32 flags;
    FileSlot *slot;

    scene = GetLevelMissionState(CurrentSceneId);
    FreeHelperObject();
    if (CurrentSceneId == 9) {
        ClearPlayerStartPoint();
    }
    ShutdownScene();
    SetEffectMode(1);
    if ((u16)id == 0 || (u16)(id - 0x10) < 2) {
        if (GameFlags & 0x40) {
            StoreStartPos(0xEE0, 0x160, 0);
        }
    }
    s1 = PlayLevelMovie((u16)id, CurrentSceneId);
    MergeFreeBlocks();
    ShowMemoryInfo();
    s0 = (u16)s1;
    D_80069E22 = 0;
    LoadScreenHandler3(scene, s0, CurrentSceneId);
    SetLoadingProgress(0x28);
    FillOverlayArea();
    MAP_LevelDataBND_Setup32(s0);
    while (CurrentScene[0]->progress < 5) {
        RunSlotList(GameSlotQueue[0]);
    }
    s0 = (u16)s1;
    if ((u32)(GameState - 0xC) >= 2) {
        if ((u16)s1 == 0x1A || (u16)(s1 - 0x1D) < 2) {
            GameState = 0xB;
        } else if (GameState != 0x11) {
            GameState = 6;
        }
        s0 = (u16)s1;
    }
    ResetMapContexts(s0);
    SetLoadingProgress(0x40);
    TextureHandler1(s0);
    LoadLevelSoundConfig(s0);
    MergeFreeBlocks();
    ShowMemoryInfo();
    LoadMessageStrings(s0);
    CMAP_func1(s0);
    ResetLevelMissionVars(s0);
    ReleaseAllMapObjects();
    LoadMcdModels(s0);
    SetLoadingProgress(0x46);
    if ((u32)(GameState - 0xC) >= 2) {
        ReloadClueData(s0);
    }
    EmptyActorFunc(s0);
    GetLevelStartPos(s0, &pos);
    InitParticlePool();
    ResetEffectCounters();
    SetLoadingProgress(0x50);
    flags = MapFlags[0];
    if (flags & 1) {
        QueueMapBlockSlots((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)MapUpdateQueue, (flags & 2) ? 8 : 0, 0);
    } else {
        StartLoadingAroundCell((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)MapUpdateQueue);
    }
    SetLoadingProgress(0x58);
    while (*(u32 *)((u8 *)MapUpdateQueue + 0xC) != 0) {
        RunSlotList((u32)MapUpdateQueue);
    }
    SetLoadingProgress(0x5D);
    s0 = (u16)s1;
    LoadEnemyData(s0);
    UpdateMapFileSlots(s0);
    SetNearClipDistance(0);
    SetHudRightPicture(-1);
    SetLoadingProgress(0x5F);
    MovePlayersToStart(s0, &pos);
    PlacePlayerForLevel(s0);
    SetLoadingProgress(0x62);
    slot = AllocFileSlot((FileCb)BuildMinimapBuffer, -1);
    if (slot != NULL) {
        AppendSlot((u32)MapUpdateQueue, slot);
    }
    SetCurrentCameraBlock(CameraObjects[0]);
    ResetGlobalLights();
    if (s0 == 0x1A || (u16)(s1 - 0x1D) < 2) {
        RunOverlay5(CurrentSceneId);
    }
    s0 = (u16)s1;
    CurrentSceneId = s1;
    SetupViewAngleTable(s0);
    if (s0 == 0 || (u16)(s1 - 0x10) < 2) {
        AllocTrailBuffer();
    }
    SetLoadingProgress(0x64);
    ShowMemoryInfo();
    FinishLoadingScreen();
    D_80069E22 = 1;
    GameStateFlags[0] &= ~0x4000;
    StartLevelMusic((u16)s1);
}

// 0x800A4CF0
/* Loads two sub files of a game file: `a` with the handler table GameFileHandlers, then `b` with the texture handler table
 * TextureHandlerTable (each only when it exists; fatal error when the setup fails). */
void GamePlayHandler(u32 key, const u8 *a, const u8 *b)
{
    u8 *buf;
    int size = GetSubFileSize(key, a);

    if (size) {
        buf = AllocMemory(size);
        if (LoadSubFile((AssetEntry *)key, buf, a)) {
            CORE_FAIL(GamePlaySourceName, 0x765);
        }
        ParseIffFile(buf, (const IffChunkDef *)GameFileHandlers, 0);
        FreeMemory(buf);
    }
    size = GetSubFileSize(key, b);
    if (size) {
        buf = AllocMemory(size);
        if (LoadSubFile((AssetEntry *)key, buf, b)) {
            CORE_FAIL(GamePlaySourceName, 0x778);
        }
        ParseIffFile(buf, (const IffChunkDef *)TextureHandlerTable, 0);
        FreeMemory(buf);
    }
}

// 0x800A4E44
/* Loads one sub file of a game file with the texture handler table TextureHandlerTable (when it exists). */
void GamePlayHandler2(u32 key, const u8 *sub)
{
    u8 *buf;
    int size = GetSubFileSize(key, sub);

    if (size) {
        buf = AllocMemory(size);
        if (LoadSubFile((AssetEntry *)key, buf, sub)) {
            CORE_FAIL(GamePlaySourceName, 0x796);
        }
        ParseIffFile(buf, (const IffChunkDef *)TextureHandlerTable, 0);
        FreeMemory(buf);
    }
}

// 0x800A4EF8
/* Game set-up: allocates the 0x20 byte slot area (fatal error when it fails), initialises sound, loads file 0x30 of the
 * file table (fatal on failure), runs the module set-ups (player, map, camera, ...), creates the eleven slot lists of the
 * level, loads the texture / model / font data of the game (GamePlayHandler / GamePlayHandler2, texture records of the
 * kinds 7, 6 and 2, the models, the vehicle, two font sets) and sets bit 0x1000 of GameStateFlags[0]. */
void SetupGame(void)
{
    void *tex;
    u8 *files = (u8 *)AssetTable;

    if ((u16)CreateVramSlotTable(0x20) == 0) {
        CORE_FAIL(GamePlaySourceName, 0x7D5);
    }
    InitDoubleBuffer();
    SetupSfx(0, D_8008DF80, 1);
    GameMessageGeneration = NextMessageSerial();
    if (LoadScreenMessages(0x30, AssetTable, 0x47)) {
        CORE_FAIL(GamePlaySourceName, 0x7E1);
    }
    ResetGameProgress();
    PlayerHandler();
    ResetAllActors();
    ClearMapBuffers();
    ResetMessageUsage();
    StateSlotList = AllocSlotList();
    GameSlotList = AllocSlotList();
    D_800D2AB4 = AllocSlotList();
    D_800D2AA4 = AllocSlotList();
    MapUpdateQueue = AllocSlotList();
    GameSlotQueue[0] = (u32)AllocSlotList();
    ObjectQueue = AllocSlotList();
    ScriptSlotList = AllocSlotList();
    EffectSlotList[0] = AllocSlotList();
    VisibleObjectList = AllocSlotList();
    D_800D2AB8 = AllocSlotList();
    SetupTextureSet(7, 0x1F4, D_800D10A8);
    GamePlayHandler((u32)AssetTable, D_8008DF88, D_8008DF90);
    SetupTextureSet(6, 0x64, D_800D10C8);
    SetupTextureSet(2, 0xF6, D_800D10E8);
    SetTextureSetDepth(2, 0x100);
    SetTextureSetDepth(6, 0x10);
    GamePlayHandler2((u32)AssetTable, D_8008DF98);
    LoadModelsSubFile(0, D_8008DFA0);
    VehicleHandler();
    SetTextOption((u32)DrawTexturedSpritePlain);
    tex = GetTextureOffset(7);
    SetFontWindow(0, tex, 0, 0x21);
    SetFontWindow(1, (u8 *)tex + 0xD60, 0, 0x21);
    SearchAssetOnCd((AssetEntry *)(files + 0x94C));
    SearchAssetOnCd((AssetEntry *)(files + 0x960));
    SearchAssetOnCd((AssetEntry *)(files + 0x974));
    if ((u32)(GameState - 0xC) < 2) {
        VSync(0);
        SetDefaultHeapParams();
    }
    SetCurrentFontWindowIfAllowed(0);
    GameStateFlags[0] |= 0x1000;
}
// 0x800A5204
/* Per-frame game step: SetupGame, registers PlayerMainState (mask 0xFFFF), then CreateCameraSlots, AllocModelLists and the debug info. */
void GameFrameStep(void)
{
    SetupGame();
    CreatePlayerSlot((FileCb)PlayerMainState, 0xFFFF);
    CreateCameraSlots();
    AllocModelLists();
    ShowMemoryInfo();
}

// 0x800A524C
/* Level shutdown: stops sound, releases map, models, textures and sprite lists (the eleven lists of the level), frees
 * the heap marks and the model lists. */
void ShutdownLevel(void)
{
    u32 cmd;

    UpdateCdAudioChannels();
    cmd = 8;
    ReleaseSoundChannels(&cmd);
    InitPadPorts(0);
    EndLevelMap(0xFE);
    StartExtraMapLoad();
    ReleaseSceneModels(0xFE);
    LoadAllTextureSlots();
    SelectActors(0xFE);
    ShutdownSoundSystem();
    FreeMessageSlotsFromGeneration(GameMessageGeneration);
    UnloadAsset(AssetTable);
    FreeSlotList(StateSlotList);
    FreeSlotList(GameSlotList);
    FreeSlotList(D_800D2AB4);
    FreeSlotList(D_800D2AA4);
    FreeSlotList(MapUpdateQueue);
    FreeSlotList((void *)GameSlotQueue[0]);
    FreeSlotList(ObjectQueue);
    FreeSlotList(ScriptSlotList);
    FreeSlotList(EffectSlotList[0]);
    FreeSlotList(VisibleObjectList);
    FreeSlotList(D_800D2AB8);
    FreeAllPooledSlots();
    FreeModelLists();
}

// 0x800A5394
/* Waits for vblank, polls the pad and runs the three per-frame helpers (UpdateSound, UpdateXaVolume, UpdateGameVariables(0)). */
void WaitVblankAndPollPad(void)
{
    VSync(0);
    UpdatePadPorts();
    UpdateSound();
    UpdateXaVolume();
    UpdateGameVariables(0);
}

// 0x800A53D4
/* Pause handling: while the pause countdown PauseCountdown is running (state 6 only) it counts down; when it reaches zero
 * waits until the pause button is pressed and released (the frame helper WaitVblankAndPollPad runs meanwhile), plays sound 0x15,
 * waits for one more press, clears the message and bit 0x800 of GameStateFlags[0] and restarts the countdown (3). Any other
 * state, or GetScreenFxState() == 1, just sets the countdown to 3. */
void HandlePause(void)
{
    if ((u16)GetScreenFxState() != 1 && GameState == 6) {
        if (PauseCountdown != 0) {
            PauseCountdown--;
            return;
        }
        while ((PadHeldState[0] & D_80082B7E) == 0) {
            WaitVblankAndPollPad();
        }
        while (PadButtons[0] & PadButtons[0x1B]) {
            WaitVblankAndPollPad();
        }
        PlaySoundFlat(0x15);
        WaitVblankAndPollPad();
        while ((PadHeldState[0] & PadHeldState[0x1C]) == 0) {
            WaitVblankAndPollPad();
        }
        WaitVblankAndPollPad();
        PendingCommand = 0;
        InitPadPort(0);
        ClearMessage(0xFE);
        PauseCountdown = 3;
        GameStateFlags[0] &= ~0x800;
    } else {
        PauseCountdown = 3;
    }
}
/* Frame profiler: a counter pair (last, total) per section; START reads the root counter 2 (GetRCnt 0xF2000001), STOP adds
 * the elapsed time to the total. */
#define RCNT2 0xF2000001
#define PROF_START(t, tot) \
    do { \
        (t) = GetRCnt(RCNT2); \
        (tot) = 0; \
    } while (0)
#define PROF_STOP(t, tot) \
    do { \
        u32 old_ = (t); \
        u32 sum_ = (tot); \
        u32 d_ = GetRCnt(RCNT2) - old_; \
        (t) = d_; \
        (tot) = sum_ + d_; \
    } while (0)
#define SCRATCH_SP 0x1F8003F8

// 0x800A557C
/* One game frame with a per-section profiler: runs the slot lists of the game (GameSlotQueue, ScriptSlotList, ObjectQueue, the
 * three lists of D_800D2A9A, VisibleObjectList / D_800D2AB8, EffectSlotList) and the update helpers, each on the scratchpad stack
 * (SetSp 0x1F8003F8, the old sp is kept in SavedStackPointer) and timed with root counter 2 into the counter pairs
 * RootCounterSamples ... D_8008401C. D_800D2A9A receives the number of objects of the three lists, D_800D1108 is a frame
 * counter 0..5. The last section only runs for scenes 0, 0x10 and 0x11 (DrawTrail). */
void RunGameFrame(void)
{
    Actor *p;

    PROF_START(D_80083FF0, D_80083FF4);
    SavedStackPointer = SetSp(SCRATCH_SP);
    UpdateGameVariables(CurrentLevelNumber[0] != 0x20);
    RunSlotList((u32)GameSlotQueue[0]);
    DrawMessageBox(0);
    p = GetCameraBlock();
    CopyCameraToRender(p);
    SetSp(SavedStackPointer);
    PROF_STOP(D_80083FF0, D_80083FF4);
    EmptyDebugFunc5();
    PROF_START(D_80084008, D_8008400C);
    SavedStackPointer = SetSp(SCRATCH_SP);
    RunSlotList((u32)ScriptSlotList);
    SetSp(SavedStackPointer);
    PROF_STOP(D_80084008, D_8008400C);
    PROF_START(D_80083FD0, D_80083FD4);
    if (p != NULL && p->cell != -1 && (((u32 *)OverlayLoadArea)[p->cell] & 0xF) != 0xF) {
        SetupMapView(p->cell);
    }
    PROF_STOP(D_80083FD0, D_80083FD4);
    PROF_START(RootCounterSamples[12], RootCounterSamples[13]);
    PROF_START(D_80084018, D_8008401C);
    SavedStackPointer = SetSp(SCRATCH_SP);
    RunSlotList((u32)ObjectQueue);
    ArrangeObjectsByNode();
    SetSp(SavedStackPointer);
    PROF_STOP(D_80084018, D_8008401C);
    SavedStackPointer = SetSp(SCRATCH_SP);
    D_800D2A9A = SumVisibleObjectBufferSizes();
    RunSlotList((u32)GameSlotList);
    D_800D2A9A += *(u32 *)((u8 *)GameSlotList + 0xC);
    RunSlotList((u32)D_800D2AB4);
    D_800D2A9A += *(u32 *)((u8 *)D_800D2AB4 + 0xC);
    RunSlotList((u32)D_800D2AA4);
    D_800D2A9A += *(u32 *)((u8 *)D_800D2AA4 + 0xC);
    SetSp(SavedStackPointer);
    PROF_START(D_80084010, D_80084014);
    SavedStackPointer = SetSp(SCRATCH_SP);
    RunSlotList((u32)VisibleObjectList);
    RunSlotList((u32)D_800D2AB8);
    SetSp(SavedStackPointer);
    PROF_STOP(D_80084010, D_80084014);
    D_800D1108++;
    if (D_800D1108 >= 6) {
        D_800D1108 = 0;
    }
    PROF_START(D_80084000, D_80084004);
    SavedStackPointer = SetSp(SCRATCH_SP);
    UpdateMapLights();
    UpdateGlobalLights();
    SetSp(SavedStackPointer);
    PROF_STOP(D_80084000, D_80084004);
    PROF_STOP(RootCounterSamples[12], RootCounterSamples[13]);
    PROF_START(D_80083FD8, D_80083FDC);
    SavedStackPointer = SetSp(SCRATCH_SP);
    DrawEffects();
    SetSp(SavedStackPointer);
    PROF_STOP(D_80083FD8, D_80083FDC);
    SavedStackPointer = SetSp(SCRATCH_SP);
    RunSlotList((u32)EffectSlotList[0]);
    DrawMapEffects();
    SetSp(SavedStackPointer);
    if (CurrentLevelNumber[0] == 0 || (u8)(CurrentLevelNumber[0] - 0x10) < 2) {
        SavedStackPointer = SetSp(SCRATCH_SP);
        DrawTrail();
        SetSp(SavedStackPointer);
        StartRandomXaAmbience();
    }
}

// 0x800A5B0C
/* The game's main loop (state 6 = play, 9 / 0xA / 0xB = special modes, 0xC / 0xD = demo / attract): sets up the demo data
 * (a record of SceneRecords selected by the scene index SceneIndex is loaded from the disc in state 0xC, a 0x400 byte pad
 * buffer is filled in state 0xD), then for every level runs ChangeLevel (level change) and loops over the frames: vblank,
 * render, pad, the profiled step (slot list StateSlotList, the state's handler, UpdateSound / UpdateXaVolume, EmptyDebugFunc3,
 * the list MapUpdateQueue and map update), the per-state pad handling and the demo text. Bit 0 of GameStateFlags[0] (set when the scene byte changed) restarts the level, bit 1 ends the loop. A press of the exit button, a timeout
 * of the demo (0x12C1 frames) or a changed scene byte leaves the frame loop; the scene index advances modulo 12, the next
 * GameState is chosen from bits 6 / 5 of GameStateFlags[0] and the demo buffers are released. The original also keeps three
 * peak counters on its stack (the maxima of D_8008400C, the render command counter and D_800D28B1) that are never read. */
void GameMainLoop(void)
{
    AssetEntry *file = NULL;
    void *buf = NULL;
    u32 frames = 0;
    u32 run;
    u32 flags;
    u32 r;
    u16 peak1 = 0;
    u16 peak2 = 0;
    u32 peak3 = 0;
    u16 saved;
    Rect box;
    int mode;

    LoadStartPointConfig();
    if (GameState == 0xC) {
        file = &AssetTable[SceneRecords[SceneIndex * 5 + 3]];
        if (LoadAsset(file) == 0) {
            StartPadReplay(0, (void *)file->buffer, file->size);
            D_80069D8A = 1;
        }
    } else if (GameState == 0xD) {
        buf = AllocMemory(0x400);
        if (buf == NULL) {
            CORE_FAIL(GamePlaySourceName, 0xC00);
        }
        StartPadRecording(0, buf, 0x400);
    }
    GameFlags &= ~0x1831;
    while (!(GameStateFlags[0] & 2)) {
        u32 arg;

        if ((u32)(GameState - 0xC) < 2) {
            const u8 *rec = &SceneRecords[SceneIndex * 5];

            GlobalByteTable[0x28] = rec[0];
            GlobalByteTable[0x22] = 1;
            GlobalByteTable[0x57] = 0xA;
            GlobalByteTable[0x23] = rec[1];
            GlobalByteTable[0x27] = rec[2];
            arg = rec[2];
        } else {
            arg = CurrentLevelNumber[0];
        }
        ChangeLevel(arg);
        run = 1;
        GameStateFlags[0] &= ~1;
        saved = CurrentLevelNumber[0];
        StartScreenTransition(1, 0, 0, 0);
        PauseCountdown = 3;
        do {
            if (GameState < 9 || (GameState >= 0xC && GameState != 0x12)) {
                mode = D_800D0F80;
            } else {
                mode = 0;
            }
            VSync(mode);
            EndFrame();
            UpdatePadPorts();
            if ((u32)(GameState - 0xC) >= 2 && (GameStateFlags[0] & 0x800)) {
                HandlePause();
            }
            VisitedEntryCount = 0;
            KeepMaxTimeCounters();
            PROF_START(RootCounterSamples[10], RootCounterSamples[11]);
            RunSlotList((u32)StateSlotList);
            PROF_STOP(RootCounterSamples[10], RootCounterSamples[11]);
            if (GameState == 6 || GameState == 0xC || GameState == 0xD) {
                RunGameFrame();
            } else if (GameState == 9) {
                BeginGadgetScreenFrame();
            } else if (GameState == 0xA) {
                RedrawGadgetBackdrop();
            } else if (GameState == 0xB) {
                TimedRunOverlay5Function();
            }
            UpdateSound();
            UpdateXaVolume();
            r = PollControllers(3, 0);
            if (r != 0 && (u32)(GameState - 0xC) >= 2) {
                do {
                    WaitForControllers(r);
                    r = PollControllers(3, 0);
                } while (r != 0);
                if (GameState != 0xA) {
                    OpenPauseMenu();
                }
            }
            RootCounterSamples[8] = GetRCnt(RCNT2);
            EmptyDebugFunc3();
            PROF_STOP(RootCounterSamples[8], RootCounterSamples[9]);
            PROF_START(RootCounterSamples[6], RootCounterSamples[7]);
            if (*(u32 *)((u8 *)MapUpdateQueue + 0xC) != 0) {
                u32 more;

                do {
                    RunSlotList((u32)MapUpdateQueue);
                    DrawLevelDebugInfo();
                    if (GameStateFlags[0] & 0x400) {
                        VSync(0);
                        more = *(u32 *)((u8 *)MapUpdateQueue + 0xC) != 0;
                    } else {
                        more = 0;
                    }
                } while ((u16)more != 0);
            }
            ClearMessage(0xFF);
            DrawLevelDebugInfo();
            LinkUnitContexts();
            PROF_STOP(RootCounterSamples[6], RootCounterSamples[7]);
            if ((D_80082B8E & PadButtons[0]) == 0) {
                if (GameState == 0xD && buf != NULL) {
                    EndPadRecording(0);
                    file = &AssetTable[SceneRecords[SceneIndex * 5 + 3]];
                    ReturnZeroStub3(file, buf, 0x400);
                    CORE_FAIL(GamePlaySourceName, 0xD1B);
                } else if (GameState == 0xC) {
                    GameState = 0xE;
                    GameStateFlags[0] |= 2;
                } else if (GameState != 0xA) {
                    if ((PadHeldState[0] & D_80082B78) && (GameFlags & 8)) {
                        DebugPauseLoop();
                    } else {
                        OpenPauseMenu();
                    }
                }
            }
            UpdateScreenTransition();
            frames++;
            if (GameState == 0xC) {
                if ((frames & 0x10) == 0) {
                    MeasureText(0xFF, DemoText, &box);
                    DrawText(0xFF, 0xA0 - (box.w >> 1), 0xD8, DemoText);
                }
                if ((u16)frames >= 0x12C1) {
                    GameStateFlags[0] |= 2;
                }
            }
            flags = GameStateFlags[0];
            if (flags & 2) {
                run = 0;
            }
            if (CurrentLevelNumber[0] != saved) {
                if (flags & 0x40) {
                    GameState = 8;
                    GameStateFlags[0] = flags | 2;
                } else {
                    GameStateFlags[0] = flags | 1;
                }
                run = 0;
            }
            if ((s16)peak1 < (s16)D_8008400C) {
                peak1 = D_8008400C;
            }
            if (peak3 < RenderCommandStats[0]) {
                peak3 = RenderCommandStats[0];
            }
            if (peak2 < D_800D28B1) {
                peak2 = D_800D28B1;
            }
        } while ((u16)run != 0);
    }
    D_80069D8A = 0;
    SceneIndex = (u8)(SceneIndex + 1) % 12;
    ShutdownScene();
    if (GameStateFlags[0] & 0x40) {
        GameState = 8;
    } else if (GameStateFlags[0] & 0x20) {
        GameState = 7;
    } else {
        GameState = 0xE;
    }
    EndPadRecording(0);
    EndPadReplay(0);
    if (file != NULL) {
        UnloadAsset(file);
    }
}

// 0x800A5AE4
/* Returns 3; in state 0xC (GameState) also sets D_80069D8A to 1. */
int ReturnThreeCallback(void)
{
    if (GameState == 0xC) {
        D_80069D8A = 1;
    }
    return 3;
}
