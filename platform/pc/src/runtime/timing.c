/* PC backend: the vertical blank clock. VSync counts frames at the declared video rate and, like the PsyQ
 * call, can wait for them: VSync(0) until the next frame boundary, VSync(n > 1) until n frames passed since the last call,
 * VSync(1) / VSync(-1) only report the counter. Fast forward advances the same clock at three times its normal rate. */
#include <stdio.h>
#include <stdlib.h>
#define EnterCriticalSection Win32EnterCriticalSection
#include <windows.h>
#undef EnterCriticalSection   /* the BIOS function shares the Win32 API name */
#include "plat_host.h"
#undef OpenEvent   /* the PsyQ call has the name of a Win32 macro */

#define FRAME_PROFILE_COUNTER 0xF2000001u
#define VBLANK_COUNTER 0xF2000003u
#define ROOT_COUNTER_INTERRUPT 2
#define PROFILE_POLLING_MODE 0x2000
#define PROFILE_TICKS_PER_SECOND 10000

/* ---- events: the game registers a callback on the vblank root counter (OpenEvent 0xF2000003 ...). The callbacks run on the
 * main thread, from VSync, once per elapsed frame (at most 4 in a row after a long stall). */
#define MAX_EVENTS 32

static LARGE_INTEGER Freq;
static LARGE_INTEGER LastClockSample;
static LONGLONG ElapsedFrameTicks;
static int VideoMode;

void Gpu_VSyncRefresh(void);   /* gpu.c */
void Plat_CdTick(void);        /* cd.c */
void *DrawSyncCallback(void (*cb)(void));
void *CdReadyCallback(void (*cb)(int));
void DecDCToutCallback(void (*cb)(void));
static int FrameHz = 60;
static int FastForward;
static int Inited;
static int LastCall;
static LARGE_INTEGER ProfileEpoch;
static int ProfileConfigured;
static int VBlankEnabled;
static unsigned CriticalDepth;

void EnterCriticalSection(void) PLAT_LABEL("Plat_EnterCriticalSection");
void ExitCriticalSection(void) PLAT_LABEL("Plat_ExitCriticalSection");

/* Frame cap: at most 60 fps (default, 1 vblank per game frame); the game runs as fast as it can below that.
 * BATMAN_FPS=30 gives 2 vblanks per frame, BATMAN_FPS=20 gives 3. */
static int MinFrames(void)
{
    static int fps;
    static int initialized;

    if (!initialized) {
        const char *e = getenv("BATMAN_FPS");

        fps = e ? atoi(e) : 0;
        initialized = 1;
    }
    return fps > 0 && fps < FrameHz ? (FrameHz + fps / 2) / fps : 1;
}

/* BATMAN_VIRTUALTIME=1: deterministic time for tests. The vblank counter advances by exactly the frames a VSync call waits for, nothing sleeps,
 * so a scripted run (BATMAN_PRESS) always gives the same frames (BATMAN_FRAMEHASH compares them). */
static int VirtualCounter;

static int VirtualTime(void)
{
    static int v = -1;

    if (v < 0) {
        v = getenv("BATMAN_VIRTUALTIME") != NULL;
    }
    return v;
}

// 0x80054290
/* Resets the host profiling counter to zero. The vblank count belongs to VSync. */
void ResetRCnt(u32 spec)
{
    if (spec != FRAME_PROFILE_COUNTER || VirtualTime()) {
        return;
    }
    if (Freq.QuadPart == 0) {
        QueryPerformanceFrequency(&Freq);
    }
    QueryPerformanceCounter(&ProfileEpoch);
}

// 0x800541EC
/* Reads the host profiling counter independently of video rate and fast forward. */
int GetRCnt(u32 spec)
{
    LARGE_INTEGER now;

    if (spec != FRAME_PROFILE_COUNTER || !ProfileConfigured || VirtualTime()) {
        return 0;
    }
    QueryPerformanceCounter(&now);
    return (int)((now.QuadPart - ProfileEpoch.QuadPart) * PROFILE_TICKS_PER_SECOND / Freq.QuadPart);
}

// 0x80054150
/* Configures the free-running profiling counter. The vblank rate is set by video mode. */
int SetRCnt(u32 spec, u16 target, int mode)
{
    (void)target;   /* The polling counter runs past the interrupt target. */
    if (spec != FRAME_PROFILE_COUNTER || mode != PROFILE_POLLING_MODE) {
        return 0;
    }
    ResetRCnt(spec);
    ProfileConfigured = 1;
    return 1;
}

// 0x80054224
/* Enables vblank interrupts or acknowledges the configured polling counter. */
int StartRCnt(u32 spec)
{
    if (spec == VBLANK_COUNTER) {
        VBlankEnabled = 1;
        return 0;   /* The BIOS returns zero for this fixed-rate source. */
    }
    return spec == FRAME_PROFILE_COUNTER && ProfileConfigured;
}

static int FramesNow(void)
{
    LARGE_INTEGER t;

    if (VirtualTime()) {
        return VirtualCounter;
    }

    if (!Inited) {
        if (Freq.QuadPart == 0) {
            QueryPerformanceFrequency(&Freq);
        }
        QueryPerformanceCounter(&LastClockSample);
        Inited = 1;
    }
    QueryPerformanceCounter(&t);
    ElapsedFrameTicks += (t.QuadPart - LastClockSample.QuadPart) * FrameHz *
                         (FastForward ? FAST_FORWARD_MULTIPLIER : 1);
    LastClockSample = t;
    return (int)(ElapsedFrameTicks / Freq.QuadPart);
}

// 0x80059E44
/* Selects the NTSC or PAL vblank rate and returns the previous video mode. */
int SetVideoMode(int mode)
{
    int old = VideoMode;

    if (mode != old && (mode == 0 || mode == 1)) {
        FramesNow();   /* Preserve time accrued at the previous rate. */
        VideoMode = mode;
        FrameHz = mode == 0 ? 60 : 50;
    }
    return old;
}

// 0x80059314
/* Initializes the system callback table once during startup. */
void ResetCallback(void)
{
    static int initialized;

    if (initialized) {
        return;
    }
    initialized = 1;
    DrawSyncCallback(NULL);
    CdReadyCallback(NULL);
    DecDCToutCallback(NULL);
}

// 0x800540A0
/* Defers vblank event dispatch until the outermost critical section ends. */
void EnterCriticalSection(void)
{
    CriticalDepth++;
}

// 0x800540B0
/* Re-enables vblank dispatch on the next timing update when the depth reaches zero. */
void ExitCriticalSection(void)
{
    if (CriticalDepth != 0) {
        CriticalDepth--;
    }
}

void Plat_SetFastForward(int held)
{
    /* Movie delivery and its audio are paced by the host clock. */
    int enabled = held && !VirtualTime() && !Strmovie_IsActive();

    if (FastForward != enabled) {
        FramesNow();   /* Account for elapsed time at the old rate before switching. */
        FastForward = enabled;
    }
}

int Plat_FastForwardActive(void)
{
    return FastForward;
}

static struct {
    unsigned desc;
    void (*func)(void);
    int used;
    int enabled;
    int spec;
    int ready;
} Events[MAX_EVENTS];
static int LastDispatch;

unsigned OpenEvent(unsigned desc, int spec, int mode, void *func)
{
    int i;

    (void)mode;
    for (i = 0; i < MAX_EVENTS; i++) {
        if (!Events[i].used) {
            Events[i].used = 1;
            Events[i].enabled = 0;
            Events[i].ready = 0;
            Events[i].spec = spec;
            Events[i].desc = desc;
            Events[i].func = (void (*)(void))func;
            return 0xF1000000u + (unsigned)i;
        }
    }
    return 0;
}

int EnableEvent(unsigned ev)
{
    unsigned i = ev & 0xFFFF;

    if ((ev >> 24) == 0xF1 && i < MAX_EVENTS) {
        Events[i].enabled = 1;
    }
    return 1;
}

int DisableEvent(unsigned ev)
{
    unsigned i = ev & 0xFFFF;

    if ((ev >> 24) == 0xF1 && i < MAX_EVENTS) {
        Events[i].enabled = 0;
    }
    return 1;
}

/* A host layer (the memory card) completes a request: every enabled event with this class and spec becomes ready. */
void Plat_PostEvent(unsigned desc, int spec)
{
    int i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (Events[i].used && Events[i].enabled && Events[i].desc == desc && Events[i].spec == spec) {
            Events[i].ready = 1;
        }
    }
}

/* Returns 1 once when the event was posted (and clears it), as the BIOS does. */
int TestEvent(unsigned ev)
{
    unsigned i = ev & 0xFFFF;

    if ((ev >> 24) == 0xF1 && i < MAX_EVENTS && Events[i].ready) {
        Events[i].ready = 0;
        return 1;
    }
    return 0;
}

void Pad_Update(void);

static void Dispatch(int now)
{
    int i;

    if (now - LastDispatch > 4) {
        LastDispatch = now - 4;
    }
    while (LastDispatch < now && CriticalDepth == 0) {
        LastDispatch++;
        Pad_Update();   /* before the callbacks: they read the pad buffers */
        for (i = 0; VBlankEnabled && i < MAX_EVENTS; i++) {
            if (Events[i].used && Events[i].enabled && Events[i].desc == VBLANK_COUNTER &&
                Events[i].spec == ROOT_COUNTER_INTERRUPT && Events[i].func != NULL) {
                Events[i].func();
            }
        }
    }
}

volatile unsigned long HostVSyncs;   /* VSync waits done (the watchdog: a game that still waits in VSync is alive, e.g. the pause screen) */

int VSync(int mode)
{
    int now = FramesNow();
    int target;

    Dispatch(now);

    if (mode < 0) {
        return now;
    }
    if (mode == 1) {
        return now - LastCall;
    }
    target = mode == 0 ? now + 1 : LastCall + mode;
    if (target < LastCall + MinFrames()) {
        target = LastCall + MinFrames();   /* frame lock: at least MinFrames vblanks between two waits */
    }
    if (target <= now) {
        target = now + 1;
    }
    if (target - now > 120) {
        fprintf(stderr, "[timing] VSync(%d) waits %d frames\n", mode, target - now);
    }
    if (VirtualTime() && VirtualCounter < target) {
        VirtualCounter = target;
    }
    while (FramesNow() < target) {
        Sleep(1);
    }
    LastCall = FramesNow();
    Gpu_VSyncRefresh();   /* keeps the window showing VRAM while the game loads without presenting frames */
    HostVSyncs++;
    Dispatch(LastCall);
    Plat_CdTick();
    return 0;
}
