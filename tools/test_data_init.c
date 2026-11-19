/* Host test of the data loader (not part of any game build): fills the variables of module ovl6 from the user's own
 * disc/file_system/MISC/OVERLAY6.OVL and prints a few of them. Freestanding i386 Linux (raw system calls), because a
 * 32-bit libc is not always installed. Build and run: tools/test_data_init.sh */
#include "game.h"
#include "ovl6.h"
#include "data_init.h"
#include "reloc.h"

extern const DataInit Ovl6DataInit[];
extern const int Ovl6DataInitCount;
extern const AddrReg Ovl6AddrReg[];
extern const int Ovl6AddrRegCount;
extern const RelocEntry Ovl6Reloc[];
extern const int Ovl6RelocCount;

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
static void hex2(unsigned v)
{
    char b[3] = { "0123456789ABCDEF"[(v >> 4) & 15], "0123456789ABCDEF"[v & 15], 0 };
    out(b);
}

static u8 image[0x10000];

int main(void)   /* entry point without a C runtime: no argc / argv */
{
    int skipped = 0, n;
    long fd, len;

    fd = sys3(5, (long)"disc/file_system/MISC/OVERLAY6.OVL", 0, 0);
    if (fd < 0) { out("cannot open the overlay file\n"); return 1; }
    len = sys3(3, fd, (long)image, sizeof(image));
    n = DataInit_Apply(image, (u32)len, Ovl6DataInit, Ovl6DataInitCount, &skipped);
    out("file bytes "); num(len); out(", loaded "); num(n); out(" of "); num(Ovl6DataInitCount); out(" variables, skipped "); num(skipped); out("\n");
    {
        RelocSpace sp = { Ovl6AddrReg, Ovl6AddrRegCount, image, 0x80017000u, (u32)len };
        int bad = 0;
        int r = Reloc_Apply(Ovl6Reloc, Ovl6RelocCount, &sp, 1, &bad);
        out("relocated "); num(r); out(" address words, unresolved "); num(bad); out("\n");
        out("SaveMessageTexts[0] -> \""); out(SaveMessageTexts[0]); out("\"\n");
        out("SaveMessageTexts[1] -> \""); out(SaveMessageTexts[1]); out("\"\n");
        out("SaveMessageTexts[18] -> \""); out(SaveMessageTexts[18]); out("\"\n");
    }
    out("SaveloadSourceName = \""); out(SaveloadSourceName); out("\"\n");
    out("SaveLabelFormat    = \""); out(SaveLabelFormat); out("\"\n");
    out("CardNameFormat     = \""); out(CardNameFormat); out("\"\n");
    out("WildcardPattern    = \""); out(WildcardPattern); out("\"\n");
    out("CurrentCardIndex   = "); num((s16)CurrentCardIndex); out("\n");
    out("SaveIconPalette[0..3] = "); hex2(SaveIconPalette[0]); out(" "); hex2(SaveIconPalette[1]); out(" "); hex2(SaveIconPalette[2]); out(" "); hex2(SaveIconPalette[3]); out("\n");
    out("sizeof(CardPort) = "); num((long)sizeof(CardPort)); out("\n");
    sys3(1, 0, 0, 0);   /* exit(0): there is no C runtime to return to */
    return 0;
}
