/* PC backend: the vertical blank clock. VSync counts frames of a 60 Hz display from the program start and, like the PsyQ
 * call, can wait for them: VSync(0) until the next frame boundary, VSync(n > 1) until n frames passed since the last call,
 * VSync(1) / VSync(-1) only report the counter. No game headers here (windows.h clashes with them). */
#include <windows.h>

#define FRAME_HZ 60

static LARGE_INTEGER Freq, Start;
static int Inited;
static int LastCall;

static int FramesNow(void)
{
    LARGE_INTEGER t;

    if (!Inited) {
        QueryPerformanceFrequency(&Freq);
        QueryPerformanceCounter(&Start);
        Inited = 1;
    }
    QueryPerformanceCounter(&t);
    return (int)(((t.QuadPart - Start.QuadPart) * FRAME_HZ) / Freq.QuadPart);
}

int VSync(int mode)
{
    int now = FramesNow();
    int target;

    if (mode < 0) {
        return now;
    }
    if (mode == 1) {
        return now - LastCall;
    }
    target = mode == 0 ? now + 1 : LastCall + mode;
    if (target <= now) {
        target = now + 1;
    }
    while (FramesNow() < target) {
        Sleep(1);
    }
    LastCall = FramesNow();
    return 0;
}
