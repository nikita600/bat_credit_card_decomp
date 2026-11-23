/* PC backend: program entry, start-up data and the small pieces every host build needs.
 *
 * Loads initial values from the user's SLUS_003.93 into the typed data objects, relocates address words, then runs GameMain.
 * The game loads the overlays later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <inttypes.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "types.h"
#include "reloc.h"
#include "data_layer.h"
#include "plat_host.h"

#if defined(_WIN64) != defined(PTR32_HANDLES)
#error "Select the PC build architecture that matches the MinGW toolchain"
#endif

#define EXE_PATH   "disc/file_system/SLUS_003.93"
#define EXE_HEADER 0x800u
#define MAX_NAMES 512
#ifdef _WIN64
#define CONTEXT_IP(c) ((c)->Rip)
#define CONTEXT_SP(c) ((c)->Rsp)
#define ADDR2LINE "C:/msys64/mingw64/bin/addr2line.exe"
#else
#define CONTEXT_IP(c) ((c)->Eip)
#define CONTEXT_SP(c) ((c)->Esp)
#define ADDR2LINE "C:/msys64/mingw32/bin/addr2line.exe"
#endif

extern const RelocEntry MainRelocFunc[];
extern const int MainRelocFuncCount;
extern const FuncReg MainFuncReg[];
extern const int MainFuncRegCount;

void GameMain(void);
void Lowmem_Init(void);

int Plat_ReplaceFile(const char *source, const char *target)
{
    return MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

FuncSpace ExeFuncSpace;

u8 PlatScratch[1024];
void (*IdleHook)(void);
static struct {
    const char *name;
    unsigned long calls;
} Seen[MAX_NAMES];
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
    char text[6000];
    char cmd[2048];
    char line[256];
    char addrs[1024] = "";
    uptr base = (uptr)GetModuleHandleA(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    const IMAGE_NT_HEADERS *pe = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    uptr *sp = (uptr *)(uptr)CONTEXT_SP(c);
    int n = 0;
    int i;
    size_t len = 0;
    FILE *f;

    if (Busy++) {
        return;
    }
    len += (size_t)sprintf(text + len, "%s 0x%08lX at 0x%" PRIXPTR, title, er->ExceptionCode, (uptr)er->ExceptionAddress);
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        len += (size_t)sprintf(text + len, " (%s address 0x%" PRIXPTR ")", er->ExceptionInformation[0] == 0 ? "read of" : er->ExceptionInformation[0] == 1 ? "write to" : "execute at",
                               (uptr)er->ExceptionInformation[1]);
    }
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2 && Plat_GuardName((const void *)er->ExceptionInformation[1]) != NULL) {
        len += (size_t)sprintf(text + len, "\nOVERRUN: past the end of the state object %s", Plat_GuardName((const void *)er->ExceptionInformation[1]));
    }
#ifdef _WIN64
    len += (size_t)sprintf(text + len,
                           "\nrax=%016llX rbx=%016llX rcx=%016llX rdx=%016llX"
                           "\nrsi=%016llX rdi=%016llX rbp=%016llX rsp=%016llX"
                           "\nr8 =%016llX r9 =%016llX r10=%016llX r11=%016llX"
                           "\nr12=%016llX r13=%016llX r14=%016llX r15=%016llX\n\n",
                           c->Rax, c->Rbx, c->Rcx, c->Rdx, c->Rsi, c->Rdi, c->Rbp, c->Rsp,
                           c->R8, c->R9, c->R10, c->R11, c->R12, c->R13, c->R14, c->R15);
#else
    len += (size_t)sprintf(text + len, "\neax=%08lX ebx=%08lX ecx=%08lX edx=%08lX\nesi=%08lX edi=%08lX ebp=%08lX esp=%08lX\n\n",
                           c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
#endif
    /* the faulting address first, then every stack word that points into the program's code (candidates for the call chain) */
    sprintf(addrs, "0x%" PRIXPTR, (uptr)er->ExceptionAddress);
    for (i = 0; i < 4096 && n < 14; i++) {
        uptr w;

        if (IsBadReadPtr(sp + i, sizeof(*sp))) {
            break;
        }
        w = sp[i];
        if (w > base + pe->OptionalHeader.BaseOfCode && w < base + pe->OptionalHeader.BaseOfCode + pe->OptionalHeader.SizeOfCode) {
            sprintf(addrs + strlen(addrs), " 0x%" PRIXPTR, w - 1);
            n++;
        }
    }
    char exe[MAX_PATH];

    GetModuleFileNameA(NULL, exe, sizeof(exe));
    sprintf(cmd, ADDR2LINE " -f -C -p -e \"%s\" %s 2>&1", exe, addrs);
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
extern volatile unsigned long HostFrames;
extern volatile unsigned long HostVSyncs;
static HANDLE MainThread;

static DWORD WINAPI Watchdog(LPVOID arg)
{
    unsigned long last = HostFrames;
    unsigned long lastSync = HostVSyncs;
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
                er.ExceptionAddress = (PVOID)(uptr)CONTEXT_IP(&c);
                Report(&er, &c, "HANG (no frame for 8 s), main thread stuck: code");
            }
            ExitProcess(3);
        }
    }
    return 0;
}

static void StartWatchdog(void)
{
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &MainThread, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CreateThread(NULL, 0, Watchdog, NULL, 0, NULL);
}
#endif

int main(int argc, char **argv)
{
    long len;
    u8 *exe;
    int bad = 0;
    int n;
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
