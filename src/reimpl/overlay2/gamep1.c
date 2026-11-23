/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-jump-tables -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800A4404-0x800A7290: hypothetical source file overlay2/gamep1.c (anchored by an assert string; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/gamep1.h"
#include "core/asset.h"
#include "core/cdaudio.h"
#include "core/effects.h"
#include "core/fileiocd.h"
#include "core/font.h"
#include "core/ifffile.h"
#include "core/loadscr.h"
#include "core/map.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/misc.h"
#include "core/models.h"
#include "core/movie.h"
#include "core/music_sm.h"
#include "core/pad.h"
#include "core/prims.h"
#include "core/psx.h"
#include "core/screenfx.h"
#include "core/sfx.h"
#include "core/slots.h"
#include "core/strings.h"
#include "core/textures.h"
#include "core/vram.h"
#include "mocap/mocap.h"
#include "overlay2/batcomp.h"
#include "overlay2/cameras.h"
#include "overlay2/clues.h"
#include "overlay2/enemies.h"
#include "overlay2/gadgetmenu.h"
#include "overlay2/hud.h"
#include "overlay2/mission.h"
#include "overlay2/particlepool.h"
#include "overlay2/particles.h"
#include "overlay2/player.h"
#include "overlay2/progress.h"
#include "overlay2/script.h"
#include "overlay2/triggers_lights.h"
#include "overlay2/vehicle.h"
#include "overlay2/weaponfx.h"
#include "core/debug.h"

/* Frame profiler: a counter pair (last, total) per section; START reads the root counter 2 (GetRCnt 0xF2000001), STOP adds
 * the elapsed time to the total. */
#define RCNT2 0xF2000001

#define PROF_START(s) do { (RootCounterSamples[s].last = GetRCnt(RCNT2)); RootCounterSamples[s].total = 0; } while (0)

#define PROF_STOP(s) \
    do { \
        u32 old_ = RootCounterSamples[s].last; \
        u32 sum_ = RootCounterSamples[s].total; \
        u32 d_ = GetRCnt(RCNT2) - old_; \
        (RootCounterSamples[s].last = d_); \
        RootCounterSamples[s].total = sum_ + d_; \
    } while (0)

// 0x800A4404
/* Plays the movie `movie` full screen over the current draw buffer: gets a VRAM area of 320 x 256 (fatal error when none),
 * runs PlayMovieFile with IsNoButtonHeld as the abort callback, frees the area and renders two empty frames. */
void PlayMovieFullScreen(void *movie)
{
    u8 ent[0x28];
    Rect src;
    Rect dst;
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
        SetupPlayer(P32_GET(CurrentScene[0]), EffectModeBits[0] & 3);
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
    Actor *obj = (Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u32 cmd;
    u32 flags;

    while (LoadAssetFromCd() != 0) {
    }
    if (obj->stateFlags & 4) {
        ReleaseCarriedObject(obj, obj, P32_GET(CurrentScene[0]), 0);
    }
    UpdateCdAudioChannels();
    cmd = 8;
    ReleaseSoundChannels(&cmd);
    flags = GameStateFlags[0];
    GameStateFlags[0] = flags & ~0x200;
    if ((flags & 0x1000) == 0) {
        RememberLevelStartPos(CurrentSceneId, P32_GET(CurrentScene[0]));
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
    ClearSlotList(P32_GET(MapUpdateQueue));
    ClearSlotList(P32_GET(GameSlotList));
    ClearSlotList(P32_GET(ActorSlotList));
    ClearSlotList(P32_GET(PickupSlotList));
    ClearSlotList(P32_GET(ObjectQueue));
    ClearSlotList(P32_GET(ScriptSlotList));
    ClearSlotList(P32_GET(EffectSlotList[0]));
    ClearSlotList(P32_GET(StateSlotList));
    ClearSlotList(P32_GET(VisibleObjectList));
    ClearSlotList(P32_GET(HitTimerSlotList));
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
    LevelLoadedFlag = 0;
    LoadScreenHandler3(scene, s0, CurrentSceneId);
    SetLoadingProgress(0x28);
    FillOverlayArea();
    MAP_LevelDataBND_Setup32(s0);
    while (P32_GET(CurrentScene[0])->progress < 5) {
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
        QueueMapBlockSlots((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)(uptr)P32_GET(MapUpdateQueue), (flags & 2) ? 8 : 0, 0);
    } else {
        StartLoadingAroundCell((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)(uptr)P32_GET(MapUpdateQueue));
    }
    SetLoadingProgress(0x58);
    while (((SlotList *)P32_GET(MapUpdateQueue))->count != 0) {
        RunSlotList((u32)(uptr)P32_GET(MapUpdateQueue));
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
        AppendSlot((u32)(uptr)P32_GET(MapUpdateQueue), slot);
    }
    SetCurrentCameraBlock(P32_GET(CameraObjects[0]));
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
    LevelLoadedFlag = 1;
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
        if (LoadSubFile((AssetEntry *)(uptr)(u32)key, buf, a)) {
            CORE_FAIL(GamePlaySourceName, 0x765);
        }
        ParseIffFile(buf, (const IffChunkDef *)GameFileHandlers, 0);
        FreeMemory(buf);
    }
    size = GetSubFileSize(key, b);
    if (size) {
        buf = AllocMemory(size);
        if (LoadSubFile((AssetEntry *)(uptr)(u32)key, buf, b)) {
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
        if (LoadSubFile((AssetEntry *)(uptr)(u32)key, buf, sub)) {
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
    SetupSfx(0, GameSfxTag, 1);
    GameMessageGeneration = NextMessageSerial();
    if (LoadScreenMessages(0x30, AssetTable, 0x47)) {
        CORE_FAIL(GamePlaySourceName, 0x7E1);
    }
    ResetGameProgress();
    PlayerHandler();
    ResetAllActors();
    ClearMapBuffers();
    ResetMessageUsage();
    P32_SET(StateSlotList, AllocSlotList());
    P32_SET(GameSlotList, AllocSlotList());
    P32_SET(ActorSlotList, AllocSlotList());
    P32_SET(PickupSlotList, AllocSlotList());
    P32_SET(MapUpdateQueue, AllocSlotList());
    GameSlotQueue[0] = (u32)(uptr)AllocSlotList();
    P32_SET(ObjectQueue, AllocSlotList());
    P32_SET(ScriptSlotList, AllocSlotList());
    P32_SET(EffectSlotList[0], AllocSlotList());
    P32_SET(VisibleObjectList, AllocSlotList());
    P32_SET(HitTimerSlotList, AllocSlotList());
    SetupTextureSet(7, 0x1F4, GameTexSetRecords7);
    GamePlayHandler((u32)(uptr)AssetTable, GameAscbName, GameAsctName);
    SetupTextureSet(6, 0x64, GameTexSetRecords6);
    SetupTextureSet(2, 0xF6, GameTexSetRecords2);
    SetTextureSetDepth(2, 0x100);
    SetTextureSetDepth(6, 0x10);
    GamePlayHandler2((u32)(uptr)AssetTable, StartChunkName);
    LoadModelsSubFile(0, PikmChunkName);
    VehicleHandler();
    SetTextOption((u32)(uptr)DrawTexturedSpritePlain);
    tex = GetTextureOffset(7);
    SetFontWindow(0, tex, 0, 0x21);
    SetFontWindow(1, (u8 *)((TexRect *)tex + 0xD6), 0, 0x21);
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
    FreeSlotList(P32_GET(StateSlotList));
    FreeSlotList(P32_GET(GameSlotList));
    FreeSlotList(P32_GET(ActorSlotList));
    FreeSlotList(P32_GET(PickupSlotList));
    FreeSlotList(P32_GET(MapUpdateQueue));
    FreeSlotList((void *)(uptr)(u32)GameSlotQueue[0]);
    FreeSlotList(P32_GET(ObjectQueue));
    FreeSlotList(P32_GET(ScriptSlotList));
    FreeSlotList(P32_GET(EffectSlotList[0]));
    FreeSlotList(P32_GET(VisibleObjectList));
    FreeSlotList(P32_GET(HitTimerSlotList));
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
        while ((PadHeldState[0] & PadPorts[0].maskB[BTN_CROSS]) == 0) {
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

// 0x800A557C
/* One game frame with a per-section profiler: runs the slot lists of the game (GameSlotQueue, ScriptSlotList, ObjectQueue, the
 * three lists of ActiveObjectCount, VisibleObjectList / HitTimerSlotList, EffectSlotList) and the update helpers, each on the scratchpad stack
 * (SetSp 0x1F8003F8, the old sp is kept in SavedStackPointer) and timed with root counter 2 into the counter pairs
 * RootCounterSamples ... RootCounterSamples[PROF_OBJECTS].total. ActiveObjectCount receives the number of objects of the three lists, ProfileFrameIndex is a frame
 * counter 0..5. The last section only runs for scenes 0, 0x10 and 0x11 (DrawTrail). */
void RunGameFrame(void)
{
    Actor *p;

    PROF_START(PROF_UPDATE);
    PLAT_STACK_ENTER();
    UpdateGameVariables(CurrentLevelNumber[0] != 0x20);
    RunSlotList((u32)GameSlotQueue[0]);
    DrawMessageBox(0);
    p = GetCameraBlock();
    CopyCameraToRender(p);
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_UPDATE);
    EmptyDebugFunc5();
    PROF_START(PROF_SCRIPTS);
    PLAT_STACK_ENTER();
    RunSlotList((u32)(uptr)P32_GET(ScriptSlotList));
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_SCRIPTS);
    PROF_START(PROF_MAP_VIEW);
    if (p != NULL && p->cell != -1 && (((u32 *)OverlayLoadArea)[p->cell] & 0xF) != 0xF) {
        SetupMapView(p->cell);
    }
    PROF_STOP(PROF_MAP_VIEW);
    PROF_START(PROF_WORLD);
    PROF_START(PROF_OBJECTS);
    PLAT_STACK_ENTER();
    RunSlotList((u32)(uptr)P32_GET(ObjectQueue));
    ArrangeObjectsByNode();
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_OBJECTS);
    PLAT_STACK_ENTER();
    ActiveObjectCount = SumVisibleObjectBufferSizes();
    RunSlotList((u32)(uptr)P32_GET(GameSlotList));
    ActiveObjectCount += ((SlotList *)P32_GET(GameSlotList))->count;
    RunSlotList((u32)(uptr)P32_GET(ActorSlotList));
    ActiveObjectCount += ((SlotList *)P32_GET(ActorSlotList))->count;
    RunSlotList((u32)(uptr)P32_GET(PickupSlotList));
    ActiveObjectCount += ((SlotList *)P32_GET(PickupSlotList))->count;
    PLAT_STACK_LEAVE();
    PROF_START(PROF_VISIBLE);
    PLAT_STACK_ENTER();
    RunSlotList((u32)(uptr)P32_GET(VisibleObjectList));
    RunSlotList((u32)(uptr)P32_GET(HitTimerSlotList));
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_VISIBLE);
    ProfileFrameIndex++;
    if (ProfileFrameIndex >= 6) {
        ProfileFrameIndex = 0;
    }
    PROF_START(PROF_LIGHTS);
    PLAT_STACK_ENTER();
    UpdateMapLights();
    UpdateGlobalLights();
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_LIGHTS);
    PROF_STOP(PROF_WORLD);
    PROF_START(PROF_EFFECTS_DRAW);
    PLAT_STACK_ENTER();
    DrawEffects();
    PLAT_STACK_LEAVE();
    PROF_STOP(PROF_EFFECTS_DRAW);
    PLAT_STACK_ENTER();
    RunSlotList((u32)(uptr)P32_GET(EffectSlotList[0]));
    DrawMapEffects();
    PLAT_STACK_LEAVE();
    if (CurrentLevelNumber[0] == 0 || (u8)(CurrentLevelNumber[0] - 0x10) < 2) {
        PLAT_STACK_ENTER();
        DrawTrail();
        PLAT_STACK_LEAVE();
        StartRandomXaAmbience();
    }
}

// 0x800A5AE4
/* Returns 3; in state 0xC (GameState) also sets PadRecordActive to 1. */
int ReturnThreeCallback(void)
{
    if (GameState == 0xC) {
        PadRecordActive = 1;
    }
    return 3;
}

// 0x800A5B0C
/* The game's main loop (state 6 = play, 9 / 0xA / 0xB = special modes, 0xC / 0xD = demo / attract): sets up the demo data
 * (a record of SceneRecords selected by the scene index SceneIndex is loaded from the disc in state 0xC, a 0x400 byte pad
 * buffer is filled in state 0xD), then for every level runs ChangeLevel (level change) and loops over the frames: vblank,
 * render, pad, the profiled step (slot list StateSlotList, the state's handler, UpdateSound / UpdateXaVolume, EmptyDebugFunc3,
 * the list MapUpdateQueue and map update), the per-state pad handling and the demo text. Bit 0 of GameStateFlags[0] (set when the scene byte changed) restarts the level, bit 1 ends the loop. A press of the exit button, a timeout
 * of the demo (0x12C1 frames) or a changed scene byte leaves the frame loop; the scene index advances modulo 12, the next
 * GameState is chosen from bits 6 / 5 of GameStateFlags[0] and the demo buffers are released. The original also keeps three
 * peak counters on its stack (the maxima of RootCounterSamples[PROF_SCRIPTS].total, the render command counter and Var(0x11)) that are never read. */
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
            StartPadReplay(0, (void *)(uptr)(u32)file->buffer, file->size);
            PadRecordActive = 1;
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
#ifdef PLATFORM_PC
        /* The save-load state suppresses the intro during level setup. Resume gameplay once the level is ready. */
        if (GameState == 0x11) {
            GameState = 6;
        }
#endif
        run = 1;
        GameStateFlags[0] &= ~1;
        saved = CurrentLevelNumber[0];
        StartScreenTransition(1, 0, 0, 0);
        PauseCountdown = 3;
        do {
            if (GameState < 9 || (GameState >= 0xC && GameState != 0x12)) {
                mode = MainLoopVSyncMode;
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
            PROF_START(PROF_UPDATE);
            RunSlotList((u32)(uptr)P32_GET(StateSlotList));
            PROF_STOP(PROF_UPDATE);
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
            (RootCounterSamples[PROF_MAIN_LOOP].last = GetRCnt(RCNT2));
            EmptyDebugFunc3();
            PROF_STOP(PROF_MAIN_LOOP);
            PROF_START(PROF_MAP_UPDATE);
            if (((SlotList *)P32_GET(MapUpdateQueue))->count != 0) {
                u32 more;

                do {
                    RunSlotList((u32)(uptr)P32_GET(MapUpdateQueue));
                    DrawLevelDebugInfo();
                    if (GameStateFlags[0] & 0x400) {
                        VSync(0);
                        more = ((SlotList *)P32_GET(MapUpdateQueue))->count != 0;
                    } else {
                        more = 0;
                    }
                } while ((u16)more != 0);
            }
            ClearMessage(0xFF);
            DrawLevelDebugInfo();
            LinkUnitContexts();
            PROF_STOP(PROF_MAP_UPDATE);
            if ((PadPorts[0].maskB[BTN_START] & PadButtons[0]) == 0) {
                if (GameState == 0xD && buf != NULL) {
                    EndPadRecording(0);
                    file = &AssetTable[SceneRecords[SceneIndex * 5 + 3]];
                    ReturnZeroStub3(file, buf, 0x400);
                    CORE_FAIL(GamePlaySourceName, 0xD1B);
                } else if (GameState == 0xC) {
                    GameState = 0xE;
                    GameStateFlags[0] |= 2;
                } else if (GameState != 0xA) {
                    if ((PadHeldState[0] & PadPorts[0].maskB[BTN_R1]) && (GameFlags & 8)) {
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
                    MeasureText(0xFF, P32_GET(DemoText), &box);
                    DrawText(0xFF, 0xA0 - (box.w >> 1), 0xD8, P32_GET(DemoText));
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
            if ((s16)peak1 < (s16)RootCounterSamples[PROF_SCRIPTS].total) {
                peak1 = RootCounterSamples[PROF_SCRIPTS].total;
            }
            if (peak3 < RenderCommandStats[0]) {
                peak3 = RenderCommandStats[0];
            }
            if (peak2 < GlobalByteTable[VAR_FRAME_DELTA]) {
                peak2 = GlobalByteTable[VAR_FRAME_DELTA];
            }
        } while ((u16)run != 0);
    }
    PadRecordActive = 0;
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

// 0x800A6388
/* Restores the sound / video settings that SaveSoundVideoSettings saved in the block `a` (volumes at 0x12D8 / 0x12DA, 0x12DE,
 * 0x12DF, 0x12DC): each part is skipped when its bit (4, 8, 1, 2, 0x10) of OptionsChangedBits is set; the last part also
 * calls UnloadAsset on the second file entry. */
void RestoreSoundVideoSettings(void *a)
{
    SaveSlot *p = (SaveSlot *)a;

    if (!(OptionsChangedBits & 4)) {
        SetMusicVolume(p->optSfx);
    }
    if (!(OptionsChangedBits & 8)) {
        SetChannelVolumeScale(p->optMusic);
    }
    if (!(OptionsChangedBits & 1)) {
        SelectPadLayout((u16)p->opt12DE);
    }
    if (!(OptionsChangedBits & 2)) {
        SetColourScale(p->opt12DF);
    }
    if (!(OptionsChangedBits & 0x10)) {
        SetCurrentMessageId(p->opt12DC);
        UnloadAsset(&AssetTable[1]);
    }
}

// 0x800A6474
/* Saves the current sound / video settings into the block `slot` (the counterpart of RestoreSoundVideoSettings). */
void SaveSoundVideoSettings(u8 *slot_)
{
    SaveSlot *slot = (SaveSlot *)slot_;

    slot->optSfx = GetMusicVolume();
    slot->optMusic = GetMasterVolumeSetting();
    slot->opt12DE = SavedSelection;
    slot->opt12DF = GetColourScale();
    slot->opt12DC = GetCurrentMessageId();
}

// 0x800A64C4
/* Draws the string `s` at x = 0x14 on the current menu line (y = MenuLineY) in font 0xFF. */
void DrawMenuText(const char *s)
{
    DrawText(0xFF, 0x14, MenuLineY, s);
}

// 0x800A64F4
/* Draws the menu line "<s>: <DebugMenuLabels[idx]>" at x = 0x14 on the current line. */
void DrawMenuLineWithValue(const char *s, int idx)
{
    char buf[0x40];

    sprintf(buf, DebugLabelValueFormat, s, P32_GET(DebugMenuLabels[idx]));
    DrawText(0xFF, 0x14, MenuLineY, buf);
}

// 0x800A6548
/* Draws the menu line "<s>: None" / "All" / "Polys" for idx 0 / 1 / 2 on the current line (any other idx draws an
 * uninitialised buffer). */
void DrawMenuLineMode(const char *s, int idx)
{
    char buf[0x40];

    switch (idx) {
    case 0:
        sprintf(buf, DebugLabelNoneFormat, s);
        break;
    case 1:
        sprintf(buf, DebugLabelAllFormat, s);
        break;
    case 2:
        sprintf(buf, DebugLabelPolysFormat, s);
        break;
    default:
        break;
    }
    DrawText(0xFF, 0x14, MenuLineY, buf);
}

// 0x800A65E4
/* Menu value getter that returns its argument unchanged. */
int MenuIdentityGetter(int a)
{
    return a;
}

// 0x800A65EC
/* Sets the current level number CurrentLevelNumber to the low byte of the entry `a` of the level table LevelNumberTable. */
void SetLevelFromMenu(int a)
{
    CurrentLevelNumber[0] = LevelNumberTable[a];
}

// 0x800A6610
/* Stores `a` in DebugMenuValue and returns it. */
int StoreMenuValue(int a)
{
    DebugMenuValue = a;
    return a;
}

// 0x800A6624
/* Menu value getter that returns its argument unchanged. */
int MenuIdentityGetter2(int a)
{
    return a;
}

// 0x800A662C
/* Draws one page of the debug menu (counter DebugMenuCounter): sets the text window up (SetDebugLineIndex / SendConsoleLinesToHook) and,
 * when `a` is non-zero, steps DebugMenuCounter down / up (wrapping at 0x40) while the pad buttons of PadPorts[0].maskB[BTN_UP] / PadPorts[0].maskB[BTN_DOWN]
 * are not held. */
void DrawDebugMenuPage(int a)
{
    u16 on = (u16)a;

    SetDebugLineIndex(DebugMenuCounter);
    SendConsoleLinesToHook(0x19);
    if (on) {
        if (!(PadHeldState[0] & PadPorts[0].maskB[BTN_UP])) {
            DebugMenuCounter = (DebugMenuCounter - 1) & 0x3F;
        }
        if (!(PadHeldState[0] & PadPorts[0].maskB[BTN_DOWN])) {
            DebugMenuCounter = (DebugMenuCounter + 1) & 0x3F;
        }
    }
}

// 0x800A66E4
/* Draws the four line menu DebugMenuLines (a cursor "->" in front of the selected line) and handles the pad: up / down
 * move the selection, right / left step the value of the line inside its min / max range; when a line's value
 * changed its init function is called and its result becomes the value. */
void DrawDebugMenu(void)
{
    s16 i;
    PauseEnt *e;

    for (i = 0; i < 4; i++) {
        MenuLineY = i * 8 + 0x18;
        if (i == DebugMenuCursor) {
            DrawText(0xFF, 8, MenuLineY, MenuCursorArrowText);
        }
        e = &DebugMenuLines[i];
        P32_GET(e->draw)(*P32_GET(e->obj), e->cur);
    }
    if (!(PadButtons[0] & PadPorts[0].maskB[BTN_UP])) {
        DebugMenuCursor--;
        if (DebugMenuCursor < 0) {
            DebugMenuCursor = 3;
        }
    }
    if (!(PadButtons[0] & PadPorts[0].maskB[BTN_DOWN])) {
        DebugMenuCursor++;
        if (DebugMenuCursor >= 4) {
            DebugMenuCursor = 0;
        }
    }
    if (!(PadButtons[0] & PadPorts[0].maskB[BTN_RIGHT])) {
        e = &DebugMenuLines[DebugMenuCursor];
        (e->cur)++;
        if (e->max < e->cur) {
            (e->cur = e->min);
        }
    }
    if (!(PadButtons[0] & PadPorts[0].maskB[BTN_LEFT])) {
        e = &DebugMenuLines[DebugMenuCursor];
        (e->cur)--;
        if (e->cur < e->min) {
            (e->cur = e->max);
        }
    }
    e = &DebugMenuLines[DebugMenuCursor];
    if (e->cur != e->prev) {
        s32 r = P32_GET(e->init)();

        (DebugMenuLines[DebugMenuCursor].cur = r);
        (DebugMenuLines[DebugMenuCursor].prev = r);
    }
}

// 0x800A69A0
/* The debug pause loop: runs frames (VSync, render, pad, sound) until the exit button of the pad words is released;
 * a button combination takes a debug screenshot of the frame info, two buttons step the page DebugPage (over the
 * enabled pages of DebugPageEnabled, 0x11 of them) and page 0 / 1 are drawn by DrawDebugMenuPage / DrawDebugMenu + DrawGameStateDebugLine. */
void DebugPauseLoop(void)
{
    DebugEffectModeSaved = EffectModeBits[0] & 3;
    DebugEffectModeCurrent = EffectModeBits[0] & 3;
    for (;;) {
        VSync(0);
        EndFrame();
        UpdatePadPorts();
        UpdateSound();
        UpdateXaVolume();
        if (!(PadButtons[0] & PadButtons[0x23])) {
            break;
        }
        if (!(PadHeldState[0] & PadButtons[0x22]) && !(PadButtons[0] & PadPorts[0].maskB[BTN_L2])) {
            u16 s = SetMemoryFlags(0x58);

            MergeFreeBlocks();
            ShowMemoryInfo();
            PrintVramMapCompact();
            DumpHeap();
            SetMemoryFlags(s);
        }
        if (!(PadButtons[0] & PadButtons[0x1A])) {
            do {
                DebugPage++;
                if (DebugPage >= 0x11) {
                    DebugPage = 0;
                }
            } while (DebugPageEnabled[DebugPage] == 0);
        }
        if (!(PadButtons[0] & PadPorts[0].maskB[BTN_CROSS])) {
            do {
                DebugPage--;
                if (DebugPage < 0) {
                    DebugPage = 0x10;
                }
            } while (DebugPageEnabled[DebugPage] == 0);
        }
        switch (DebugPage) {
        case 0:
            DrawDebugMenuPage(1);
            break;
        case 1:
            DrawDebugMenu();
            DrawGameStateDebugLine(1);
            break;
        default:
            DebugPage = 0;
            break;
        }
    }
}

// 0x800A6BBC
/* Empty function. */
void EmptyDebugFunc3(void)
{
}

// 0x800A6BC4
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void EmptyPlayerFunc(void)
{
}

// 0x800A6BCC
/* Empty function (the symbol name comes from a wrong Ghidra label). */
void EmptyPlayerFunc2(void)
{
}

// 0x800A6BD4
/* Clears DebugMenuFlag. */
void ClearDebugFlag(void)
{
    DebugMenuFlag = 0;
}

// 0x800A6BE4
/* Empty function. */
void EmptyDebugFunc4(void)
{
}

// 0x800A6BEC
/* Empty function. */
void EmptyDebugFunc5(void)
{
}

// 0x800A6BF4
/* Reads the next decimal number of a text: `s` (when not NULL) restarts the cursor NumberReaderCursor, non-digit characters are
 * skipped, then up to 0x1F digits are copied and converted with atol. Returns 0 at the end of the text. */
int ReadNextDecimal(char *s)
{
    char buf[0x28];
    s16 n = 0;

    if (s) {
        P32_SET(NumberReaderCursor, s);
    }
    while (!(CharClassTable[(u8)*P32_GET(NumberReaderCursor)] & 4)) {
        if (*P32_GET(NumberReaderCursor) == 0) {
            return 0;
        }
        P32_POSTINC(NumberReaderCursor);
    }
    do {
        buf[n] = *P32_GET(NumberReaderCursor);
        n++;
        P32_POSTINC(NumberReaderCursor);
    } while (n < 0x1F && (CharClassTable[(u8)*P32_GET(NumberReaderCursor)] & 4));
    buf[n] = 0;
    return atol(buf);
}

// 0x800A6D38
/* Loads the text file "startpt.cfg" with LoadConfigFile; when it is not empty its first two numbers (x, z of a start
 * position) are converted into the fixed point values StartPosX / StartPosZ (<< 6, + 0x20) and bit 0x2000 of
 * GameStateFlags is set. */
void LoadStartPointConfig(void)
{
    char buf[0x800];
    s16 i;
    int x;
    int z;

    for (i = 0; i < 0x800; i++) {
        buf[i] = 0;
    }
    LoadConfigFile(StartPointFileName, buf);
    if (buf[0] != 0) {
        x = ReadNextDecimal(buf);
        z = ReadNextDecimal(0);
        StartPosX = (u32)(((s32)((u32)x << 15) >> 9) + 0x20);
        StartPosZ = (u32)(((s32)((u32)z << 15) >> 9) + 0x20);
        GameStateFlags[0] |= 0x2000;
    }
}

// 0x800A6DF8
/* Draws the debug text line "<mode>: <name>" at (0x14, 0xD2) for the camera mode (the override 0x88 of the camera block,
 * else its mode 0x86): known modes 0, 0x40..0x56 and 0xFF have a fixed name string, other modes below 0x40 show the three
 * flags of the record at 0x38 of the block. */
void DrawCameraModeLine(void)
{
    CameraBlock *c = (CameraBlock *)GetCameraBlock();
    u16 mode;
    const char *name;
    char buf[0x50];
    char buf2[0x50];

    mode = c->override;
    if (mode == 0) {
        mode = c->mode;
    }
    switch ((s16)mode) {
    case 0x00: name = CamNameNone; break;
    case 0x40: name = CamNameFollowPlayer; break;
    case 0x47: name = CamNameOverShoulder; break;
    case 0x51: name = CamNameBehindVehicle; break;
    case 0x53: name = CamNameHelicam; break;
    case 0x52: name = CamNameFollowBike; break;
    case 0x45: name = CamNameFollowVehicle; break;
    case 0x56: name = CamNameJhjVehicle; break;
    case 0x48: name = CamNameFollowFar; break;
    case 0x41: name = CamNameFollowClose; break;
    case 0x42: name = CamNameFollowHigh; break;
    case 0x46: name = CamNameFollowEnemy; break;
    case 0x43: name = CamNameFollowPlayerNS; break;
    case 0x44: name = CamNameFollowPlayerEW; break;
    case 0x4A: name = CamNameLookAtFeet; break;
    case 0x49: name = CamNameWatchSwitch; break;
    case 0x50: name = CamNameSwimming; break;
    case 0x4D: name = CamNameFirstPerson; break;
    case 0x55: name = CamNameJhjFirst; break;
    case 0x4E: name = CamNameCrawl; break;
    case 0x4C: name = CamNameHold; break;
    case 0xFF: name = CamNameSolid; break;
    case 0x4B: name = CamNameLook; break;
    case 0x54: name = CamNameNode; break;
    default:
        if ((s16)mode < 0x40 && P32_GET(c->view) != 0) {
            u8 fl = P32_GET(c->view)->flags;
            const char *a2 = (fl & 0x80) ? CamFreeText : CamFixedText;
            const char *a3 = (fl & 0x40) ? CamJumpToText : CamMoveToText;
            const char *a4 = (fl & 0x20) ? CamClueSuffix : CamUnknownText;

            sprintf(buf2, MappedCamFormat, a2, a3, a4);
            name = buf2;
        } else {
            name = CamUnknownText2;
        }
        break;
    }
    sprintf(buf, CamLineFormat, (s16)mode, name);
    DrawText(0xFF, 0x14, 0xD2, buf);
}

// 0x800A71E4
/* Sets the field 0x82 of the first camera block (CameraObjects[0]) to 10. */
void SetCameraField82(void)
{
    ((CameraBlock *)P32_GET(CameraObjects[0]))->waveStep = 10;
}

// 0x800A71F8
/* Resets the camera block `req` (position, angles, vectors and counters cleared, cell indices -1, mode 0x40, flag bit 1
 * cleared) and sets the priority bits 0x600 of the file slot `slot`. */
void ResetCameraBlock(void *req, FileSlot *slot)
{
    CameraBlock *c = (CameraBlock *)req;

    c->goalX = 0;
    c->goalY = 0;
    c->goalZ = 0;
    c->aimX = 0;
    c->aimY = 0;
    c->aimZ = 0;
    c->x = 0;
    c->y = 0;
    (c->z = 0);
    c->velX = 0;
    c->velY = 0;
    c->velZ = 0;
    c->savedX = 0;
    c->savedY = 0;
    c->savedZ = 0;
    c->shakeX = 0;
    c->shakeY = 0;
    c->shakeZ = 0;
    c->waveStep = 0;
    c->rollWave = 0;
    c->flags &= ~2;
    slot->flags = (u8)slot->flags | 0x600;
    c->cell = -1;
    c->prevCell = -1;
    (c->map = 0);
    (c->tile = 0);
    c->mode = 0x40;
    c->override = 0;
    (c->target = 0);
}
