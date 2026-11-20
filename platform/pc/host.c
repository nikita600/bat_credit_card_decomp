/* PC backend: program entry, start-up data and the small pieces every host build needs.
 *
 * main() maps the 2 MB of PS1 main RAM at their real addresses, copies the user's own SLUS_003.93 into it (so every game variable,
 * which is an absolute symbol at its PS1 address, has its starting value and every PS1 address stored in game data is a valid
 * pointer), replaces the function addresses in the game data with the host functions, then runs the game's own entry function
 * (GameMain = main of src/reimpl/core/main.c, renamed at compile time). The overlays are loaded by the game itself, later.
 * Needs a 32-bit build for now (game structs hold pointers in u32 fields). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "types.h"
#include "reloc.h"
#include "data_layer.h"
#include "plat_host.h"

#define EXE_PATH   "disc/file_system/SLUS_003.93"
#define EXE_HEADER 0x800u
#define EXE_BASE   0x80010000u

extern const RelocEntry MainRelocFunc[];
extern const int MainRelocFuncCount;
extern const FuncReg MainFuncReg[];
extern const int MainFuncRegCount;

void GameMain(void);
void Lowmem_Init(void);

FuncSpace ExeFuncSpace;

u8 PlatScratch[1024];
void (*IdleHook)(void);

/* ---- diagnostics ---- */
#define MAX_NAMES 512
static struct { const char *name; unsigned long calls; } Seen[MAX_NAMES];
static int SeenCount;

void Plat_Unimplemented(const char *name)
{
    int i;

    for (i = 0; i < SeenCount; i++) {
        if (Seen[i].name == name) {
            if (++Seen[i].calls == 2000000ul) {
                fprintf(stderr, "[plat] %s called 2000000 times: the game is probably waiting for it. Stopping.\n", name);
                exit(2);
            }
            return;
        }
    }
    if (SeenCount < MAX_NAMES) {
        Seen[SeenCount].name = name;
        Seen[SeenCount++].calls = 1;
    }
    fprintf(stderr, "[plat] unimplemented: %s\n", name);
}

void Plat_Trap(void)
{
    fprintf(stderr, "[plat] trap (the original executes BREAK here)\n");
    fflush(stderr);
    abort();
}

/* ---- maths with PsyQ meaning ---- */
int ratan2(int y, int x)   /* angle of (x, y): 4096 = full circle, as the GTE maths of the game expects */
{
    double a = atan2((double)y, (double)x);
    int r = (int)lround(a * (ANGLE_FULL / 2) / 3.14159265358979323846);
    return r;
}

int catan(int v)   /* arctangent of a 20.12 fixed point value, in 12-bit angle units */
{
    double a = atan((double)v / ONE);
    return (int)lround(a * (ANGLE_FULL / 2) / 3.14159265358979323846);
}

/* ---- start-up ---- */
static u8 *ReadWholeFile(const char *path, long *len)
{
    FILE *f = fopen(path, "rb");
    u8 *buf;

    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    *len = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (u8 *)malloc((size_t)*len);
    if (buf == NULL || fread(buf, 1, (size_t)*len, f) != (size_t)*len) {
        fclose(f);
        free(buf);
        return NULL;
    }
    fclose(f);
    return buf;
}

/* ---- game console mirror: the game's debug console lines go to the host's stderr (prefix "[game]") ---- */

/* One complete console line (AddDebugMessage). */
void Plat_ConsoleLine(const char *text)
{
    fprintf(stderr, "[game] %s\n", text);
}

/* One character of DebugPrintf (the character hook of the console): the line is printed at a line feed or a zero
 * byte. */
void Plat_ConsoleChar(unsigned int ch)
{
    static char line[256];
    static unsigned int len;
    unsigned int c = ch & 0xFF;

    if (c == 0 || c == '\n') {
        line[len] = 0;
        if (len != 0) {
            fprintf(stderr, "[game] %s\n", line);
        }
        len = 0;
    } else if (len < sizeof(line) - 1) {
        line[len++] = (char)c;
    }
}

/* ---- crash report: an unhandled exception shows a message box and writes build/crash.txt ---- */
#ifdef _WIN32
static void Report(EXCEPTION_RECORD *er, CONTEXT *c, const char *title)
{
    static int Busy;
    char text[6000], cmd[2048], line[256], addrs[1024] = "";
    unsigned base = (unsigned)(size_t)GetModuleHandleA(NULL);
    const unsigned char *pe = (const unsigned char *)(size_t)base;
    unsigned imgSize = *(const unsigned *)(pe + *(const int *)(pe + 0x3C) + 24 + 56);
    unsigned *sp = (unsigned *)(size_t)c->Esp;
    int n = 0, i;
    size_t len = 0;
    FILE *f;

    if (Busy++) {
        return;
    }
    len += (size_t)sprintf(text + len, "%s 0x%08lX at 0x%08lX", title, er->ExceptionCode, (unsigned long)(size_t)er->ExceptionAddress);
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        len += (size_t)sprintf(text + len, " (%s address 0x%08lX)", er->ExceptionInformation[0] == 0 ? "read of" : er->ExceptionInformation[0] == 1 ? "write to" : "execute at",
                               (unsigned long)er->ExceptionInformation[1]);
    }
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2 && Plat_GuardName((const void *)er->ExceptionInformation[1]) != NULL) {
        len += (size_t)sprintf(text + len, "\nOVERRUN: past the end of the state object %s", Plat_GuardName((const void *)er->ExceptionInformation[1]));
    }
    len += (size_t)sprintf(text + len, "\neax=%08lX ebx=%08lX ecx=%08lX edx=%08lX\nesi=%08lX edi=%08lX ebp=%08lX esp=%08lX\n\n",
                           c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    /* the faulting address first, then every stack word that points into the program's code (candidates for the call chain) */
    sprintf(addrs, "0x%lX", (unsigned long)(size_t)er->ExceptionAddress);
    for (i = 0; i < 4096 && n < 14; i++) {
        unsigned w;

        if (IsBadReadPtr(sp + i, 4)) {
            break;
        }
        w = sp[i];
        if (w > base + 0x1000 && w < base + imgSize && strlen(addrs) < sizeof(addrs) - 16) {
            sprintf(addrs + strlen(addrs), " 0x%X", w - 1);
            n++;
        }
    }
    char exe[MAX_PATH];

    GetModuleFileNameA(NULL, exe, sizeof(exe));
    sprintf(cmd, "\"C:/msys64/mingw32/bin/addr2line.exe\" -f -C -p -e %s %s 2>&1", exe, addrs);
    len += (size_t)sprintf(text + len, "Where (first line = crash, the rest are possible callers found on the stack):\n");
    f = _popen(cmd, "r");
    if (f != NULL) {
        while (fgets(line, sizeof(line), f) != NULL && len < sizeof(text) - 300) {
            len += (size_t)sprintf(text + len, "  %s", line);
        }
        _pclose(f);
    } else {
        len += (size_t)sprintf(text + len, "  (addr2line not found: %s)\n", addrs);
    }
    fprintf(stderr, "\n=== CRASH ===\n%s\n", text);
    f = fopen("build/crash.txt", "wb");
    if (f != NULL) {
        fputs(text, f);
        fclose(f);
    }
    strcat(text, "\n(also in build/crash.txt)");
    MessageBoxA(NULL, text, "Batman & Robin PC port: crash", MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
}

static LONG WINAPI CrashFilter(EXCEPTION_POINTERS *ep)
{
    Report(ep->ExceptionRecord, ep->ContextRecord, "Exception");
    return EXCEPTION_EXECUTE_HANDLER;
}

/* Watchdog: neither a frame shown nor a VSync wait for 8 seconds (an endless loop in the game) -> the same report with the place where the main thread is stuck.
 * A game that still waits in VSync is alive (the tutorial hints and the pause screen wait for a button without drawing). */
extern volatile unsigned long HostFrames, HostVSyncs;
static HANDLE MainThread;

static DWORD WINAPI Watchdog(LPVOID arg)
{
    unsigned long last = HostFrames, lastSync = HostVSyncs;
    int still = 0;

    (void)arg;
    for (;;) {
        Sleep(1000);
        if (HostFrames != last || HostVSyncs != lastSync) {
            last = HostFrames;
            lastSync = HostVSyncs;
            still = 0;
            continue;
        }
        if (++still >= 8 && getenv("BATMAN_NOWATCHDOG") == NULL) {
            CONTEXT c;
            EXCEPTION_RECORD er;

            memset(&c, 0, sizeof(c));
            memset(&er, 0, sizeof(er));
            c.ContextFlags = CONTEXT_FULL;
            SuspendThread(MainThread);
            if (GetThreadContext(MainThread, &c)) {
                er.ExceptionCode = 0xDEAD0001u;
                er.ExceptionAddress = (PVOID)(size_t)c.Eip;
                Report(&er, &c, "HANG (no frame for 8 s), main thread stuck: code");
            }
            ExitProcess(3);
        }
    }
    return 0;
}

static DWORD WINAPI Sampler(LPVOID arg) /* TMPDEBUG */
{
    FILE *f = fopen("build/prof.txt", "w");
    (void)arg;
    for (;;) {
        CONTEXT c;
        Sleep(5);
        
        memset(&c, 0, sizeof(c));
        c.ContextFlags = CONTEXT_CONTROL;
        SuspendThread(MainThread);
        if (GetThreadContext(MainThread, &c)) { fprintf(f, "%lx %lu\n", (unsigned long)c.Eip, HostFrames); fflush(f); }
        ResumeThread(MainThread);
    }
    return 0;
}

static void StartWatchdog(void)
{
    if (getenv("BATMAN_PROF")) { DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &MainThread, 0, FALSE, DUPLICATE_SAME_ACCESS); CreateThread(NULL, 0, Sampler, NULL, 0, NULL); return; } /* TMPDEBUG */
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &MainThread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CreateThread(NULL, 0, Watchdog, NULL, 0, NULL);
}
#endif

int main(int argc, char **argv)
{
    long len;
    u8 *exe;
    int bad = 0, n;
    FuncSpace fs;

    (void)argc;
    (void)argv;
#ifdef _WIN32
    SetUnhandledExceptionFilter(CrashFilter);
    StartWatchdog();
#endif
    setvbuf(stderr, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);   /* the game's own printf() goes to stdout: show it at once */
    if (!Plat_RamInit()) {
        return 1;
    }
    Lowmem_Init();
    if (sizeof(void *) != 4) {
        fprintf(stderr, "this build needs a 32-bit target (pointers are stored in u32 fields)\n");
        return 1;
    }
    exe = ReadWholeFile(EXE_PATH, &len);
    if (exe == NULL) {
        fprintf(stderr, "cannot read %s (run from the repository root, with your own game files in disc/)\n", EXE_PATH);
        return 1;
    }
    Data_Init();
    Plat_ProtectGuards();
    Data_LoadImage(DATA_MAIN, exe + EXE_HEADER, (u32)len - EXE_HEADER);   /* the starting data of the EXE into its host object */
    free(exe);
    fs.funcs = MainFuncReg;
    fs.count = MainFuncRegCount;
    ExeFuncSpace = fs;
    Plat_TranslateOverlayTable();
    n = Reloc_Funcs(MainRelocFunc, MainRelocFuncCount, Data_Space(DATA_MAIN), &fs, 1, &bad);
    fprintf(stderr, "[host] function addresses: %d relocated, %d unresolved\n", n, bad);
    n = Data_TranslateWords(DATA_MAIN);   /* after the function words: those are no longer PS1 addresses */
    fprintf(stderr, "[host] data address words: %d translated\n", n);
    fprintf(stderr, "[host] starting the game\n");
    if (getenv("BATMAN_CRASHTEST") != NULL) {
        if (getenv("BATMAN_CRASHTEST")[0] == '2') { *(volatile int *)0x20 = 7; fprintf(stderr, "lowmem test: %d\n", *(volatile int *)0x20); }
        else *(volatile int *)0 = 1;   /* test of the crash window */
    }
    GameMain();
    return 0;
}
