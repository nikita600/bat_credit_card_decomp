/* Host test (not part of any game build): fills the EXE data from the user's own disc/file_system/SLUS_003.93, relocates the address words
 * (data and functions) and checks them. Freestanding i386 Linux, see tools/test_data_init.sh for why. Run: tools/test_reloc_main.sh */
#include "game.h"
#include "data_init.h"
#include "reloc.h"

extern const DataInit MainDataInit[];
extern const int MainDataInitCount;
extern const AddrReg MainAddrReg[];
extern const int MainAddrRegCount;
extern const RelocEntry MainReloc[];
extern const int MainRelocCount;
extern const RelocEntry MainRelocFunc[];
extern const int MainRelocFuncCount;
extern const FuncReg MainFuncReg[];
extern const int MainFuncRegCount;

static long sys3(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "0"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
static void out(const char *s)
{
    long n = 0;
    while (s[n]) n++;
    sys3(4, 1, (long)s, n);
}
static void num(long v)
{
    char b[16];
    int i = 15;
    int neg = v < 0;
    unsigned long u = neg ? -v : v;
    b[i] = 0;
    do { b[--i] = '0' + u % 10; u /= 10; } while (u);
    if (neg) b[--i] = '-';
    out(b + i);
}

static u8 file[0x5B000 + 0x1000];

int main(void)   /* entry point without a C runtime: no argc / argv */
{
    int skipped = 0, n, bad = 0, i, k, ok = 0, wrong = 0;
    long fd, len;
    RelocSpace sp;
    FuncSpace fs;

    fd = sys3(5, (long)"disc/file_system/SLUS_003.93", 0, 0);
    if (fd < 0) { out("cannot open the EXE\n"); return 1; }
    len = sys3(3, fd, (long)file, sizeof(file));
    n = DataInit_Apply(file, (u32)len, MainDataInit, MainDataInitCount, &skipped);
    out("EXE bytes "); num(len); out(": loaded "); num(n); out(" of "); num(MainDataInitCount); out(" variables, skipped "); num(skipped); out("\n");

    sp.objs = MainAddrReg; sp.count = MainAddrRegCount; sp.image = file + 0x800; sp.base = 0x80010000u; sp.length = (u32)len - 0x800;
    n = Reloc_Apply(MainReloc, MainRelocCount, &sp, 1, &bad);
    out("data words relocated "); num(n); out(", unresolved "); num(bad); out("\n");

    fs.funcs = MainFuncReg; fs.count = MainFuncRegCount;
    n = Reloc_ApplyFuncs(MainRelocFunc, MainRelocFuncCount, &fs, 1, &bad);
    out("function words relocated "); num(n); out(" of "); num(MainRelocFuncCount); out(", unresolved "); num(bad); out("\n");
    for (i = 0; i < MainRelocFuncCount; i++) {
        u32 w = *(u32 *)((u8 *)MainRelocFunc[i].var + MainRelocFunc[i].offset);
        int found = 0;
        for (k = 0; k < MainFuncRegCount; k++) {
            if ((u32)(unsigned long)MainFuncReg[k].host == w) { found = 1; break; }
        }
        if (found) ok++; else wrong++;
    }
    out("function words that now hold a registry function: "); num(ok); out(", not: "); num(wrong); out("\n");
    sys3(1, 0, 0, 0);
    return 0;
}
