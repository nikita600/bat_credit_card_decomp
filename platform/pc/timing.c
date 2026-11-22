/* PC backend: the vertical blank clock. VSync counts frames of a 60 Hz display from the program start and, like the PsyQ
 * call, can wait for them: VSync(0) until the next frame boundary, VSync(n > 1) until n frames passed since the last call,
 * VSync(1) / VSync(-1) only report the counter. Fast forward advances the same clock at three times its normal rate. */
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include "plat_host.h"
#undef OpenEvent   /* the PsyQ call has the name of a Win32 macro */

#define FRAME_HZ 60
#define FRAME_PROFILE_COUNTER 0xF2000001u
#define PROFILE_TICKS_PER_SECOND 10000

void Gpu_VSyncRefresh(void);   /* gpu.c */
void Plat_CdTick(void);        /* cd.c */

static LARGE_INTEGER Freq, LastClockSample;
static LONGLONG ElapsedGameTicks;
static int FastForward;
static int Inited;
static int LastCall;
static LARGE_INTEGER ProfileFrequency, ProfileEpoch;

/* Frame cap: at most 60 fps (default, 1 vblank per game frame); the game runs as fast as it can below that.
 * BATMAN_FPS=30 gives 2 vblanks per frame, BATMAN_FPS=20 gives 3. */
static int MinFrames(void)
{
    static int n;

    if (n == 0) {
        const char *e = getenv("BATMAN_FPS");
        int fps = e ? atoi(e) : FRAME_HZ;

        n = fps > 0 ? (FRAME_HZ + fps / 2) / fps : 1;
        if (n < 1) {
            n = 1;
        }
    }
    return n;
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

/* The port uses this counter for profiling. Keep it independent of the game clock and fast forward. */
void ResetRCnt(u32 spec)
{
    if (spec != FRAME_PROFILE_COUNTER) {
        Plat_Unimplemented("ResetRCnt");
        return;
    }
    if (VirtualTime()) {
        return;
    }
    if (ProfileFrequency.QuadPart == 0) {
        QueryPerformanceFrequency(&ProfileFrequency);
    }
    QueryPerformanceCounter(&ProfileEpoch);
}

int GetRCnt(u32 spec)
{
    LARGE_INTEGER now;

    if (spec != FRAME_PROFILE_COUNTER) {
        Plat_Unimplemented("GetRCnt");
        return 0;
    }
    if (VirtualTime()) {
        return 0;
    }
    if (ProfileFrequency.QuadPart == 0) {
        ResetRCnt(spec);
    }
    QueryPerformanceCounter(&now);
    return (int)((now.QuadPart - ProfileEpoch.QuadPart) * PROFILE_TICKS_PER_SECOND / ProfileFrequency.QuadPart);
}

static int FramesNow(void)
{
    LARGE_INTEGER t;

    if (VirtualTime()) {
        return VirtualCounter;
    }

    if (!Inited) {
        QueryPerformanceFrequency(&Freq);
        QueryPerformanceCounter(&LastClockSample);
        Inited = 1;
    }
    QueryPerformanceCounter(&t);
    ElapsedGameTicks += (t.QuadPart - LastClockSample.QuadPart) * (FastForward ? FAST_FORWARD_MULTIPLIER : 1);
    LastClockSample = t;
    return (int)((ElapsedGameTicks * FRAME_HZ) / Freq.QuadPart);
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

/* ---- events: the game registers a callback on the vblank root counter (OpenEvent 0xF2000003 ...). The callbacks run on the
 * main thread, from VSync, once per elapsed frame (at most 4 in a row after a long stall). */
#define MAX_EVENTS 32
static struct { unsigned desc; void (*func)(void); int used, enabled, spec, ready; } Events[MAX_EVENTS];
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
    int f, i, n = 0;

    if (now - LastDispatch > 4) {
        LastDispatch = now - 4;
    }
    for (f = LastDispatch; f < now; f++) {
        Pad_Update();   /* before the callbacks: they read the pad buffers */
        for (i = 0; i < MAX_EVENTS; i++) {
            if (Events[i].used && Events[i].enabled && Events[i].desc == 0xF2000003u && Events[i].func != 0) {
                Events[i].func();
            }
        }
        n++;
    }
    LastDispatch = now;
    (void)n;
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
