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
#include "plat_host.h"

#define EXE_PATH   "disc/file_system/SLUS_003.93"
#define EXE_HEADER 0x800u
#define EXE_BASE   0x80010000u

extern const RelocEntry MainRelocFunc[];
extern const int MainRelocFuncCount;
extern const FuncReg MainFuncReg[];
extern const int MainFuncRegCount;

void GameMain(void);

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

/* ---- PS1 RAM ----
 * The game works with PS1 addresses in places (the memory heap, the overlay load areas, buffers handed to the file loader):
 * the 2 MB of main RAM are mapped at their real addresses 0x80000000.. so that those values are valid host pointers. */
#define PS1_RAM_START 0x80010000u
#define PS1_RAM_END   0x80200000u

static int MapPs1Ram(void)
{
#ifdef _WIN32
    void *p = VirtualAlloc((void *)PS1_RAM_START, PS1_RAM_END - PS1_RAM_START, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

    if (p != (void *)PS1_RAM_START) {
        fprintf(stderr, "cannot map the PS1 RAM at 0x%08X (error %lu); the program must be large address aware\n", PS1_RAM_START,
                (unsigned long)GetLastError());
        return 0;
    }
    return 1;
#else
    return 0;
#endif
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

int main(int argc, char **argv)
{
    long len;
    u8 *exe;
    int bad = 0, n;
    FuncSpace fs;

    (void)argc;
    (void)argv;
    setvbuf(stderr, NULL, _IONBF, 0);
    setvbuf(stdout, NULL, _IONBF, 0);   /* the game's own printf() goes to stdout: show it at once */
    if (!MapPs1Ram()) {
        return 1;
    }
    if (sizeof(void *) != 4) {
        fprintf(stderr, "this build needs a 32-bit target (pointers are stored in u32 fields)\n");
        return 1;
    }
    exe = ReadWholeFile(EXE_PATH, &len);
    if (exe == NULL) {
        fprintf(stderr, "cannot read %s (run from the repository root, with your own game files in disc/)\n", EXE_PATH);
        return 1;
    }
    memcpy((void *)EXE_BASE, exe + EXE_HEADER, (size_t)len - EXE_HEADER);   /* the EXE image at its load address */
    free(exe);
    fs.funcs = MainFuncReg;
    fs.count = MainFuncRegCount;
    ExeFuncSpace = fs;
    n = Reloc_ApplyFuncs(MainRelocFunc, MainRelocFuncCount, &fs, 1, &bad);
    fprintf(stderr, "[host] function addresses: %d relocated, %d unresolved\n", n, bad);
    fprintf(stderr, "[host] starting the game\n");
    GameMain();
    return 0;
}
