/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800A4404-0x800A637C: game play (source/overlay2/gamep1.c-like): scene set-up, loading and the main per-frame handlers. */
#include "ovl2.h"

// 0x800A4404
/* Plays the movie `movie` full screen over the current draw buffer: gets a VRAM area of 320 x 256 (fatal error when none),
 * runs func_8004C4C8 with func_800A43C8 as the abort callback, frees the area and renders two empty frames. */
void func_800A4404(void *movie)
{
    u8 ent[0x28];
    Rect src, dst;
    int buf = func_8004C5B0();

    func_8004DB24((Rect *)ent);
    if ((u16)func_8004E544(ent, 0x140, 0x100) == 0) {
        CORE_FAIL(D_8008DF64, 0x523);
    }
    src.x = ((Rect *)ent)->x;
    src.y = ((Rect *)ent)->y;
    src.w = 0x140;
    src.h = 0x100;
    dst.x = D_80072078[(s16)buf].view.x;
    dst.y = D_80072078[(s16)buf].view.y;
    dst.w = 0x140;
    dst.h = 0x100;
    func_8004C4C8((MovieCb)func_800A43C8, (MovieDesc *)movie, &src, &dst, 0);
    func_8004E60C(ent);
    func_8002D3E8();
    VSync(0);
    Core_Render_2();
    Core_Render_2();
}

// 0x800A4538
/* Level intro / outro: with bit 3 of D_800D2A94[0] plays the movie D_800D0FAC (D_800D0F88 when D_800D28C3 is 0) and runs
 * func_800A25A8; with b == 0xFF outside the states 0x11, 0xC and 0xD plays D_800D103C; in mode 2 of D_800D28C3 sets the
 * player up for the current scene (D_800D28C7 is 0xFF meanwhile). Returns the low 16 bits of a. */
int func_800A4538(u32 a, u32 b)
{
    if (D_800D2A94[0] & 8) {
        func_800A4404(D_800D28C3[0] == 0 ? D_800D0F88 : D_800D0FAC);
        func_800A25A8();
    }
    if ((u16)b == 0xFF && Core_State != 0x11 && (u32)(Core_State - 0xC) >= 2) {
        func_800A4404(D_800D103C);
    }
    if (D_800D28C3[0] == 2) {
        u8 saved = D_800D28C7[0];

        D_800D28C7[0] = 0xFF;
        Player_Setup(D_800D26F8[0], D_800D28C8[0] & 3);
        D_800D28C7[0] = saved;
    }
    return (u16)a;
}

// 0x800A4634
/* Scene shutdown: finishes the CD loading, lets the scene object run its exit handler when its flag bit 2 is set, stops
 * the sound, then releases everything of the level `D_800D0F84` (map, models, fonts, textures, sprite lists, the eleven
 * slot lists) and the heap marks; the batcomputer / screen helpers are cleared for the levels that have them. */
void func_800A4634(void)
{
    u8 *obj = (u8 *)D_800D26F8[0]->field38;
    u32 cmd;
    u32 flags;

    while (Asset_LoadFromCD() != 0) {
    }
    if (*(u32 *)(obj + 0x58) & 4) {
        func_80098190(obj, obj, D_800D26F8[0], 0);
    }
    func_80042D34();
    cmd = 8;
    func_80041510(&cmd);
    flags = D_800D2A94[0];
    D_800D2A94[0] = flags & ~0x200;
    if ((flags & 0x1000) == 0) {
        func_80032034(D_800D0F84, D_800D26F8[0]);
    }
    D_800D2A94[0] &= ~0x1000;
    func_800A3804(D_800D0F84);
    func_800B1D28(0);
    if (D_800D0F84 == 0x1A || (u32)(D_800D0F84 - 0x1D) < 2) {
        OVERLAY5_Clear();
    }
    if (D_800D0F84 == 0 || (u32)(D_800D0F84 - 0x10) < 2) {
        func_800CE91C();
    }
    func_8002F190();
    func_8003141C(D_800D0F84);
    func_80040100();
    func_8003B2AC(D_800D0F84);
    func_8003D458(D_800D0F84);
    func_800277A8(D_800D0F84);
    func_8002C700(D_800D0F84);
    func_8004B610();
    func_800508AC(D_800D2AB0);
    func_800508AC(D_800D2A9C);
    func_800508AC(D_800D2AB4);
    func_800508AC(D_800D2AA4);
    func_800508AC(D_800D2AAC);
    func_800508AC(D_800D2AA0);
    func_800508AC(D_800D2AC4[0]);
    func_800508AC(D_800D2AC0);
    func_800508AC(D_800D2ABC);
    func_800508AC(D_800D2AB8);
    func_80050558();
    func_800C569C();
    func_8004F558();
}

// 0x800A4880
/* Level change: shuts the old level down (func_800A4634), then loads level `id` step by step (the progress markers
 * 0x28 .. 0x64 go to the load screen via func_8004CE78): loading screen, level data, textures, models, map cells around
 * the start position (func_80031D64 / func_80033454 depending on the map flags), enemies, camera, the slot lists and
 * the batcomputer overlay for the levels 0x1A / 0x1D / 0x1E; sets Core_State for the new level, D_800D0F84 = id and
 * plays the level's music (func_80043080). The three bytes the original writes to its stack (0x1B, 0x1B, 0x26) are
 * never read and are not reproduced. */
void func_800A4880(int id)
{
    StartPos pos;
    u32 scene;
    u32 s1;
    u32 s0;
    u32 flags;
    FileSlot *slot;

    scene = func_800A23E4(D_800D0F84);
    func_800B3858();
    if (D_800D0F84 == 9) {
        Level_ClearStartPos();
    }
    func_800A4634();
    func_800376C4(1);
    if ((u16)id == 0 || (u16)(id - 0x10) < 2) {
        if (Core_Flags & 0x40) {
            func_80032014(0xEE0, 0x160, 0);
        }
    }
    s1 = func_800A4538((u16)id, D_800D0F84);
    func_8004F558();
    Debug_ShowDebugInfo();
    s0 = (u16)s1;
    D_80069E22 = 0;
    LoadScreenHandler3(scene, s0, D_800D0F84);
    func_8004CE78(0x28);
    func_8002EDBC();
    MAP_LevelDataBND_Setup32(s0);
    while (D_800D26F8[0]->progress < 5) {
        func_800509EC(D_800D2AA8[0]);
    }
    s0 = (u16)s1;
    if ((u32)(Core_State - 0xC) >= 2) {
        if ((u16)s1 == 0x1A || (u16)(s1 - 0x1D) < 2) {
            Core_State = 0xB;
        } else if (Core_State != 0x11) {
            Core_State = 6;
        }
        s0 = (u16)s1;
    }
    func_80031098(s0);
    func_8004CE78(0x40);
    TextureHandler1(s0);
    func_8003FF00(s0);
    func_8004F558();
    Debug_ShowDebugInfo();
    func_8002CC40(s0);
    CMAP_func1(s0);
    func_800A35E4(s0);
    func_80030A10();
    LoadMcdModels(s0);
    func_8004CE78(0x46);
    if ((u32)(Core_State - 0xC) >= 2) {
        func_800BEB7C(s0);
    }
    func_800277A0(s0);
    func_80031F40(s0, &pos);
    func_800CA5D8();
    func_800B8F28();
    func_8004CE78(0x50);
    flags = D_8007C724[0];
    if (flags & 1) {
        func_80031D64((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)D_800D2AB0, (flags & 2) ? 8 : 0, 0);
    } else {
        func_80033454((s16)(((u32)pos.x >> 15) + (((u32)pos.z >> 15) << 7)), (u32)D_800D2AB0);
    }
    func_8004CE78(0x58);
    while (*(u32 *)((u8 *)D_800D2AB0 + 0xC) != 0) {
        func_800509EC((u32)D_800D2AB0);
    }
    func_8004CE78(0x5D);
    s0 = (u16)s1;
    Asset_Load_Enemies(s0);
    func_800316B8(s0);
    GsSetNearClip_ovl2(0);
    func_8009CA30(-1);
    func_8004CE78(0x5F);
    func_80092E4C(s0, &pos);
    func_800AB3D0(s0);
    func_8004CE78(0x62);
    slot = func_80050364((FileCb)func_8009B978, -1);
    if (slot != NULL) {
        func_800507C8((u32)D_800D2AB0, slot);
    }
    func_800A73C8(D_800D2AD4[0]);
    func_800B5EFC();
    if (s0 == 0x1A || (u16)(s1 - 0x1D) < 2) {
        OVERLAY5_Run(D_800D0F84);
    }
    s0 = (u16)s1;
    D_800D0F84 = s1;
    func_80026E80(s0);
    if (s0 == 0 || (u16)(s1 - 0x10) < 2) {
        func_800CE8E4();
    }
    func_8004CE78(0x64);
    Debug_ShowDebugInfo();
    func_8004CDCC();
    D_80069E22 = 1;
    D_800D2A94[0] &= ~0x4000;
    func_80043080((u16)s1);
}

// 0x800A4CF0
/* Loads two sub files of a game file: `a` with the handler table D_800242E0, then `b` with the texture handler table
 * D_80062954 (each only when it exists; fatal error when the setup fails). */
void GamePlayHandler(u32 key, const u8 *a, const u8 *b)
{
    u8 *buf;
    int size = Mcd_GetSubFileSize(key, a);

    if (size) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2((AssetEntry *)key, buf, a)) {
            CORE_FAIL(D_8008DF64, 0x765);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_800242E0, 0);
        Asset_Clean_Data(buf);
    }
    size = Mcd_GetSubFileSize(key, b);
    if (size) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2((AssetEntry *)key, buf, b)) {
            CORE_FAIL(D_8008DF64, 0x778);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_80062954, 0);
        Asset_Clean_Data(buf);
    }
}

// 0x800A4E44
/* Loads one sub file of a game file with the texture handler table D_80062954 (when it exists). */
void GamePlayHandler2(u32 key, const u8 *sub)
{
    u8 *buf;
    int size = Mcd_GetSubFileSize(key, sub);

    if (size) {
        buf = Memory_Alloc(size);
        if (Asset_Setup_2((AssetEntry *)key, buf, sub)) {
            CORE_FAIL(D_8008DF64, 0x796);
        }
        IFF_Setup(buf, (const IffChunkDef *)D_80062954, 0);
        Asset_Clean_Data(buf);
    }
}

// 0x800A4EF8
/* Game set-up: allocates the 0x20 byte slot area (fatal error when it fails), initialises sound, loads file 0x30 of the
 * file table (fatal on failure), runs the module set-ups (player, map, camera, ...), creates the eleven slot lists of the
 * level, loads the texture / model / font data of the game (GamePlayHandler / GamePlayHandler2, texture records of the
 * kinds 7, 6 and 2, the models, the vehicle, two font sets) and sets bit 0x1000 of D_800D2A94[0]. */
void func_800A4EF8(void)
{
    void *tex;
    u8 *files = (u8 *)D_80061CB0;

    if ((u16)func_8004D9F4(0x20) == 0) {
        CORE_FAIL(D_8008DF64, 0x7D5);
    }
    func_8002D7B0();
    SFX_Setup(0, D_8008DF80, 1);
    D_800D2A98 = func_8002C59C();
    if (Asset_Frontend_Load(0x30, D_80061CB0, 0x47)) {
        CORE_FAIL(D_8008DF64, 0x7E1);
    }
    func_800A33D4();
    PlayerHandler();
    func_80027000();
    func_80030AA4();
    func_8002C81C();
    D_800D2AC0 = func_80050690();
    D_800D2A9C = func_80050690();
    D_800D2AB4 = func_80050690();
    D_800D2AA4 = func_80050690();
    D_800D2AB0 = func_80050690();
    D_800D2AA8[0] = (u32)func_80050690();
    D_800D2AAC = func_80050690();
    D_800D2AA0 = func_80050690();
    D_800D2AC4[0] = func_80050690();
    D_800D2ABC = func_80050690();
    D_800D2AB8 = func_80050690();
    func_8003C23C(7, 0x1F4, D_800D10A8);
    GamePlayHandler((u32)D_80061CB0, D_8008DF88, D_8008DF90);
    func_8003C23C(6, 0x64, D_800D10C8);
    func_8003C23C(2, 0xF6, D_800D10E8);
    func_8003C87C(2, 0x100);
    func_8003C87C(6, 0x10);
    GamePlayHandler2((u32)D_80061CB0, D_8008DF98);
    Models_Setup(0, D_8008DFA0);
    VehicleHandler();
    func_8003D724((u32)D_8002ACA4);
    tex = Texture_GetUnkOffset(7);
    func_8003D6AC(0, tex, 0, 0x21);
    func_8003D6AC(1, (u8 *)tex + 0xD60, 0, 0x21);
    Asset_Search((AssetEntry *)(files + 0x94C));
    Asset_Search((AssetEntry *)(files + 0x960));
    Asset_Search((AssetEntry *)(files + 0x974));
    if ((u32)(Core_State - 0xC) < 2) {
        VSync(0);
        func_8004F8FC();
    }
    func_8003D780(0);
    D_800D2A94[0] |= 0x1000;
}
// 0x800A5204
/* Per-frame game step: func_800A4EF8, registers func_80098F88 (mask 0xFFFF), then func_800A7290, func_80026FAC and the debug info. */
void func_800A5204(void)
{
    func_800A4EF8();
    func_80092BB8((FileCb)func_80098F88, 0xFFFF);
    func_800A7290();
    func_80026FAC();
    Debug_ShowDebugInfo();
}

// 0x800A524C
/* Level shutdown: stops sound, releases map, models, textures and sprite lists (the eleven lists of the level), frees
 * the heap marks and the model lists. */
void func_800A524C(void)
{
    u32 cmd;

    func_80042D34();
    cmd = 8;
    func_80041510(&cmd);
    func_800433EC(0);
    func_8003141C(0xFE);
    func_8002F190();
    func_8003B2AC(0xFE);
    func_8003D49C();
    func_800277A8(0xFE);
    func_80041A7C();
    func_8002C6C0(D_800D2A98);
    Asset_Setup(D_80061CB0);
    func_800506E4(D_800D2AC0);
    func_800506E4(D_800D2A9C);
    func_800506E4(D_800D2AB4);
    func_800506E4(D_800D2AA4);
    func_800506E4(D_800D2AB0);
    func_800506E4((void *)D_800D2AA8[0]);
    func_800506E4(D_800D2AAC);
    func_800506E4(D_800D2AA0);
    func_800506E4(D_800D2AC4[0]);
    func_800506E4(D_800D2ABC);
    func_800506E4(D_800D2AB8);
    func_80050558();
    ModelLists_Free();
}

// 0x800A5394
/* Waits for vblank, polls the pad and runs the three per-frame helpers (func_800418E4, func_80042AC8, func_800A2D10(0)). */
void func_800A5394(void)
{
    VSync(0);
    func_80043C18();
    func_800418E4();
    func_80042AC8();
    func_800A2D10(0);
}

// 0x800A53D4
/* Pause handling: while the pause countdown D_800D0F86 is running (state 6 only) it counts down; when it reaches zero
 * waits until the pause button is pressed and released (the frame helper func_800A5394 runs meanwhile), plays sound 0x15,
 * waits for one more press, clears the message and bit 0x800 of D_800D2A94[0] and restarts the countdown (3). Any other
 * state, or func_8004A734() == 1, just sets the countdown to 3. */
void func_800A53D4(void)
{
    if ((u16)func_8004A734() != 1 && Core_State == 6) {
        if (D_800D0F86 != 0) {
            D_800D0F86--;
            return;
        }
        while ((D_80082B46[0] & D_80082B7E) == 0) {
            func_800A5394();
        }
        while (D_80082B48[0] & D_80082B48[0x1B]) {
            func_800A5394();
        }
        func_8004209C(0x15);
        func_800A5394();
        while ((D_80082B46[0] & D_80082B46[0x1C]) == 0) {
            func_800A5394();
        }
        func_800A5394();
        D_80082B3C = 0;
        func_800434B4(0);
        func_8002CE7C(0xFE);
        D_800D0F86 = 3;
        D_800D2A94[0] &= ~0x800;
    } else {
        D_800D0F86 = 3;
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
/* One game frame with a per-section profiler: runs the slot lists of the game (D_800D2AA8, D_800D2AA0, D_800D2AAC, the
 * three lists of D_800D2A9A, D_800D2ABC / D_800D2AB8, D_800D2AC4) and the update helpers, each on the scratchpad stack
 * (SetSp 0x1F8003F8, the old sp is kept in D_8006A088) and timed with root counter 2 into the counter pairs
 * D_80083FC8 ... D_8008401C. D_800D2A9A receives the number of objects of the three lists, D_800D1108 is a frame
 * counter 0..5. The last section only runs for scenes 0, 0x10 and 0x11 (func_800CEA8C). */
void func_800A557C(void)
{
    Actor *p;

    PROF_START(D_80083FF0, D_80083FF4);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800A2D10(D_800D28C7[0] != 0x20);
    func_800509EC((u32)D_800D2AA8[0]);
    func_8002CEAC(0);
    p = GsGetWorkBase_ovl2();
    func_800A73E8(p);
    SetSp(D_8006A088);
    PROF_STOP(D_80083FF0, D_80083FF4);
    func_800A6BEC();
    PROF_START(D_80084008, D_8008400C);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800509EC((u32)D_800D2AA0);
    SetSp(D_8006A088);
    PROF_STOP(D_80084008, D_8008400C);
    PROF_START(D_80083FD0, D_80083FD4);
    if (p != NULL && p->cell != -1 && (((u32 *)D_80010000)[p->cell] & 0xF) != 0xF) {
        func_80026DAC(p->cell);
    }
    PROF_STOP(D_80083FD0, D_80083FD4);
    PROF_START(D_80083FC8[12], D_80083FC8[13]);
    PROF_START(D_80084018, D_8008401C);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800509EC((u32)D_800D2AAC);
    func_800C1C10();
    SetSp(D_8006A088);
    PROF_STOP(D_80084018, D_8008401C);
    D_8006A088 = SetSp(SCRATCH_SP);
    D_800D2A9A = func_800320F4();
    func_800509EC((u32)D_800D2A9C);
    D_800D2A9A += *(u32 *)((u8 *)D_800D2A9C + 0xC);
    func_800509EC((u32)D_800D2AB4);
    D_800D2A9A += *(u32 *)((u8 *)D_800D2AB4 + 0xC);
    func_800509EC((u32)D_800D2AA4);
    D_800D2A9A += *(u32 *)((u8 *)D_800D2AA4 + 0xC);
    SetSp(D_8006A088);
    PROF_START(D_80084010, D_80084014);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800509EC((u32)D_800D2ABC);
    func_800509EC((u32)D_800D2AB8);
    SetSp(D_8006A088);
    PROF_STOP(D_80084010, D_80084014);
    D_800D1108++;
    if (D_800D1108 >= 6) {
        D_800D1108 = 0;
    }
    PROF_START(D_80084000, D_80084004);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800B5DAC();
    func_800B5E50();
    SetSp(D_8006A088);
    PROF_STOP(D_80084000, D_80084004);
    PROF_STOP(D_80083FC8[12], D_80083FC8[13]);
    PROF_START(D_80083FD8, D_80083FDC);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_80039AB4();
    SetSp(D_8006A088);
    PROF_STOP(D_80083FD8, D_80083FDC);
    D_8006A088 = SetSp(SCRATCH_SP);
    func_800509EC((u32)D_800D2AC4[0]);
    func_800A4334();
    SetSp(D_8006A088);
    if (D_800D28C7[0] == 0 || (u8)(D_800D28C7[0] - 0x10) < 2) {
        D_8006A088 = SetSp(SCRATCH_SP);
        func_800CEA8C();
        SetSp(D_8006A088);
        func_80043144();
    }
}

// 0x800A5B0C
/* The game's main loop (state 6 = play, 9 / 0xA / 0xB = special modes, 0xC / 0xD = demo / attract): sets up the demo data
 * (a record of D_80061C48 selected by the scene index D_80069D8C is loaded from the disc in state 0xC, a 0x400 byte pad
 * buffer is filled in state 0xD), then for every level runs func_800A4880 (level change) and loops over the frames: vblank,
 * render, pad, the profiled step (slot list D_800D2AC0, the state's handler, func_800418E4 / func_80042AC8, func_800A6BBC,
 * the list D_800D2AB0 and map update), the per-state pad handling and the demo text. Bit 0 of D_800D2A94[0] (set when the scene byte changed) restarts the level, bit 1 ends the loop. A press of the exit button, a timeout
 * of the demo (0x12C1 frames) or a changed scene byte leaves the frame loop; the scene index advances modulo 12, the next
 * Core_State is chosen from bits 6 / 5 of D_800D2A94[0] and the demo buffers are released. The original also keeps three
 * peak counters on its stack (the maxima of D_8008400C, the render command counter and D_800D28B1) that are never read. */
void func_800A5B0C(void)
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

    func_800A6D38();
    if (Core_State == 0xC) {
        file = &D_80061CB0[D_80061C48[D_80069D8C * 5 + 3]];
        if (Asset_Load(file) == 0) {
            func_80043EF0(0, (void *)file->buffer, file->size);
            D_80069D8A = 1;
        }
    } else if (Core_State == 0xD) {
        buf = Memory_Alloc(0x400);
        if (buf == NULL) {
            CORE_FAIL(D_8008DF64, 0xC00);
        }
        func_80043DE0(0, buf, 0x400);
    }
    Core_Flags &= ~0x1831;
    while (!(D_800D2A94[0] & 2)) {
        u32 arg;

        if ((u32)(Core_State - 0xC) < 2) {
            const u8 *rec = &D_80061C48[D_80069D8C * 5];

            D_800D28A0[0x28] = rec[0];
            D_800D28A0[0x22] = 1;
            D_800D28A0[0x57] = 0xA;
            D_800D28A0[0x23] = rec[1];
            D_800D28A0[0x27] = rec[2];
            arg = rec[2];
        } else {
            arg = D_800D28C7[0];
        }
        func_800A4880(arg);
        run = 1;
        D_800D2A94[0] &= ~1;
        saved = D_800D28C7[0];
        func_8004B328(1, 0, 0, 0);
        D_800D0F86 = 3;
        do {
            if (Core_State < 9 || (Core_State >= 0xC && Core_State != 0x12)) {
                mode = D_800D0F80;
            } else {
                mode = 0;
            }
            VSync(mode);
            Core_Render_2();
            func_80043C18();
            if ((u32)(Core_State - 0xC) >= 2 && (D_800D2A94[0] & 0x800)) {
                func_800A53D4();
            }
            D_800D2136 = 0;
            func_80027184();
            PROF_START(D_80083FC8[10], D_80083FC8[11]);
            func_800509EC((u32)D_800D2AC0);
            PROF_STOP(D_80083FC8[10], D_80083FC8[11]);
            if (Core_State == 6 || Core_State == 0xC || Core_State == 0xD) {
                func_800A557C();
            } else if (Core_State == 9) {
                func_8009FD84();
            } else if (Core_State == 0xA) {
                func_800A010C();
            } else if (Core_State == 0xB) {
                func_800C0E30();
            }
            func_800418E4();
            func_80042AC8();
            r = func_8004B6DC(3, 0);
            if (r != 0 && (u32)(Core_State - 0xC) >= 2) {
                do {
                    func_8004B61C(r);
                    r = func_8004B6DC(3, 0);
                } while (r != 0);
                if (Core_State != 0xA) {
                    func_800A014C();
                }
            }
            D_80083FC8[8] = GetRCnt(RCNT2);
            func_800A6BBC();
            PROF_STOP(D_80083FC8[8], D_80083FC8[9]);
            PROF_START(D_80083FC8[6], D_80083FC8[7]);
            if (*(u32 *)((u8 *)D_800D2AB0 + 0xC) != 0) {
                u32 more;

                do {
                    func_800509EC((u32)D_800D2AB0);
                    func_800331D0();
                    if (D_800D2A94[0] & 0x400) {
                        VSync(0);
                        more = *(u32 *)((u8 *)D_800D2AB0 + 0xC) != 0;
                    } else {
                        more = 0;
                    }
                } while ((u16)more != 0);
            }
            func_8002CE7C(0xFF);
            func_800331D0();
            func_80031E7C();
            PROF_STOP(D_80083FC8[6], D_80083FC8[7]);
            if ((D_80082B8E & D_80082B48[0]) == 0) {
                if (Core_State == 0xD && buf != NULL) {
                    func_80043E9C(0);
                    file = &D_80061CB0[D_80061C48[D_80069D8C * 5 + 3]];
                    func_800502D8_3(file, buf, 0x400);
                    CORE_FAIL(D_8008DF64, 0xD1B);
                } else if (Core_State == 0xC) {
                    Core_State = 0xE;
                    D_800D2A94[0] |= 2;
                } else if (Core_State != 0xA) {
                    if ((D_80082B46[0] & D_80082B78) && (Core_Flags & 8)) {
                        func_800A69A0();
                    } else {
                        func_800A014C();
                    }
                }
            }
            func_8004B170();
            frames++;
            if (Core_State == 0xC) {
                if ((frames & 0x10) == 0) {
                    func_8003DD44(0xFF, D_80071E28, &box);
                    Text_Draw(0xFF, 0xA0 - (box.w >> 1), 0xD8, D_80071E28);
                }
                if ((u16)frames >= 0x12C1) {
                    D_800D2A94[0] |= 2;
                }
            }
            flags = D_800D2A94[0];
            if (flags & 2) {
                run = 0;
            }
            if (D_800D28C7[0] != saved) {
                if (flags & 0x40) {
                    Core_State = 8;
                    D_800D2A94[0] = flags | 2;
                } else {
                    D_800D2A94[0] = flags | 1;
                }
                run = 0;
            }
            if ((s16)peak1 < (s16)D_8008400C) {
                peak1 = D_8008400C;
            }
            if (peak3 < D_80020000[0]) {
                peak3 = D_80020000[0];
            }
            if (peak2 < D_800D28B1) {
                peak2 = D_800D28B1;
            }
        } while ((u16)run != 0);
    }
    D_80069D8A = 0;
    D_80069D8C = (u8)(D_80069D8C + 1) % 12;
    func_800A4634();
    if (D_800D2A94[0] & 0x40) {
        Core_State = 8;
    } else if (D_800D2A94[0] & 0x20) {
        Core_State = 7;
    } else {
        Core_State = 0xE;
    }
    func_80043E9C(0);
    func_80043F78(0);
    if (file != NULL) {
        Asset_Setup(file);
    }
}

// 0x800A5AE4
/* Returns 3; in state 0xC (Core_State) also sets D_80069D8A to 1. */
int func_800A5AE4(void)
{
    if (Core_State == 0xC) {
        D_80069D8A = 1;
    }
    return 3;
}
