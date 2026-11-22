/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004CFC8-0x8004D958: hypothetical source file core/debug.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "core/debug.h"
#include "core/vram.h"

GVAR(u16, ConsoleLastLine); GVAR(u16, ConsoleWriteLine); GVAR(u16, AssetDebugFlags); GVAR(u16, AssetTraceFlags2); GVAR(u16, MemoryDebugFlags); GVAR(u16, MemorySerial);

/* ---- debug console state ---- */
GVAR(u8, ConsoleLines, [CON_LINES][CON_LINE_SIZE]);     /* the text lines */

GVAR(u16, ConsoleWriteLine);           /* line being written */

GVAR(u16, ConsoleLastLine);           /* line written last */

GVAR(u16, ConsoleFlushCount);           /* number of console flushes */

GVAR(u32, DebugConsoleFlags);           /* bit 0 = console on, bit 1 = hook output on */

GVAR(ConCharFn, PrintCharHook);

GVAR(ConOutFn, ConsoleOutputHook);

GVAR(HaltHookFn, ConsoleHaltHook);

GVAR(PauseHookFn, ConsolePauseHook);

GVAR(u32, FontStreamId);           /* font stream id */

GVAR(u8, DebugNullChar);

GVAR(s16, FontVramPosition, []);         /* [0], [1]: position of the font in VRAM */

GVAR(char, InternalErrorText, []); GVAR(char, ProgramPausedText, []);

u32 DebugPutChar(u32 col, u32 ch);

#ifdef PLATFORM_PC
/* Host console mirror (platform/pc/host.c): every console line is also printed to the host's stderr, even when the
 * game's own console is switched off. */
void Plat_ConsoleLine(const char *text);
void Plat_ConsoleChar(u32 ch);
#define PLAT_CONSOLE_LINE(text) Plat_ConsoleLine((const char *)(uptr)(u32)(text))
#define PLAT_CONSOLE_CHAR(ch) Plat_ConsoleChar(ch)
#define CONSOLE_IS_OFF() 0
#else
#define PLAT_CONSOLE_LINE(text) ((void)0)
#define PLAT_CONSOLE_CHAR(ch) ((void)0)
#define CONSOLE_IS_OFF() (!(DebugConsoleFlags & 1))
#endif

/* ---- the printf of the debug console ---- */
GVAR(u8, DigitChars, [][4]);       /* digit characters, one per 4 byte entry (low byte) */

/* Clears the console: no hooks, empty lines, character output function installed. */

// 0x8004CFC8
void ResetDebugConsole(void)
{
    s16 i;

    ConsoleHaltHook = 0;
    ConsolePauseHook = 0;
    ConsoleOutputHook = 0;
    for (i = 0; i < CON_LINES; i++) {
        ConsoleLines[i][0] = 0;
    }
    ConsoleWriteLine = 0;
    ConsoleLastLine = 0;
    DebugConsoleFlags = 0;
    PrintCharHook = (ConCharFn)DebugPutChar;
}

// 0x8004D034
void SetDebugOutputFunc(u32 fn)
{
    PrintCharHook = (ConCharFn)(uptr)(u32)fn;
}

// 0x8004D040
void SetDebugFlagWord(u32 a)
{
    ConsoleOutputHook = (ConOutFn)(uptr)(u32)a;
}

// 0x8004D04C
void SetHaltFunc(u32 a)
{
    ConsoleHaltHook = (HaltHookFn)(uptr)(u32)a;
}

// 0x8004D058
void SetPauseFunc(u32 a)
{
    ConsolePauseHook = (PauseHookFn)(uptr)(u32)a;
}

// 0x8004D064
/* Prepares the debug console and returns 1 on success. The PC console uses
 * the game's draw hook and the host stderr mirror. */
int InitDebugConsole(void)
{
#ifndef PLATFORM_PC
    if ((AllocVramPictureAligned(FontVramPosition, 0x100, 0x80) & 0xFFFF) == 0) {
        return 0;
    }
    FntLoad(FontVramPosition[0], FontVramPosition[1]);
    FontStreamId = FntOpen(0x10, 0x10, 0x280, 0x100, 0, 0x80);
    SetDumpFnt(FontStreamId);
    DrawSync(0);
#endif
    return 1;
}

/* Sends the last `count` console lines to the output hook, newest first. */
// 0x8004D0F8
void SendConsoleLinesToHook(u32 count)
{
    u16 line = ConsoleLastLine;
    u32 n = count;               /* only the low 16 bits are tested, but all of them are counted down */

    ConsoleFlushCount++;
    while ((s16)n > 0) {
        ConsoleOutputHook(8, (u16)(n - 1), ConsoleLines[(s16)line]);
        line = (line - 1) & 0x3F;
        n--;
    }
}

// 0x8004D190
void SetDebugLineIndex(int a)
{
    ConsoleLastLine = a & 0x3F;
}

// 0x8004D1A0
int GetDebugMessageIndex(void)
{
    return ConsoleWriteLine & 0x3F;
}

/* Stores `msg` as the next console line (cut to 59 characters) and advances. Does nothing when the console is
 * off. */
// 0x8004D1AC
void AddDebugMessage(u32 msg)
{
    PLAT_CONSOLE_LINE(msg);
    if (!(DebugConsoleFlags & 1)) {
        return;
    }
    if (strlen((const char *)(uptr)(u32)msg) < 0x3D) {
        strcpy((char *)ConsoleLines[(s16)ConsoleWriteLine], (const char *)(uptr)(u32)msg);
    } else {
        strncpy((char *)ConsoleLines[(s16)ConsoleWriteLine], (const char *)(uptr)(u32)msg, 0x3B);
        ConsoleLines[(s16)ConsoleWriteLine][0x3B] = 0;
    }
    ConsoleLastLine = ConsoleWriteLine;
    ConsoleWriteLine = (ConsoleWriteLine + 1) & 0x3F;
}

/* printf-like message into the console: `kind` is the number of values that follow the format (0..2; the
 * variants differ in the values handed to sprintf), anything else gives a one character line. */
// 0x8004D278
void AddConsoleMessage(u32 fmt, int kind, u32 a, u32 b, u32 c)
{
    char buf[0x40];

    if (CONSOLE_IS_OFF()) {
        return;
    }
    switch ((s16)kind) {
    case 0:
    case 1:
    case 2:
        sprintf(buf, (const char *)(uptr)(u32)fmt, a, b);
        break;
    case 3:
        sprintf(buf, (const char *)(uptr)(u32)fmt, a, b, c);
        break;
    default:
        buf[0] = DebugNullChar;
        break;
    }
    AddDebugMessage((u32)(uptr)buf);
}

// 0x8004D350
void AddDebugMessageByKind(u32 fmt, int kind, const char *a, int b, int c)
{
    char buf[0x40];

    if (CONSOLE_IS_OFF()) {
        return;
    }
    switch ((s16)kind) {
    case 0:
    case 1:
        sprintf(buf, (const char *)(uptr)(u32)fmt, a, b);
        break;
    case 2:
        sprintf(buf, (const char *)(uptr)(u32)fmt, a, b, c);
        break;
    default:
        buf[0] = DebugNullChar;
        break;
    }
    AddDebugMessage((u32)(uptr)buf);
}

/* Passes `arg` to the output hook (command 0x18) when hook output is on. */
// 0x8004D40C
void SendHookCommand(u32 arg)
{
    if (DebugConsoleFlags & 2) {
        ConsoleOutputHook(8, 0x18, (void *)(uptr)(u32)arg);
    }
}

// 0x8004D444
void EmptyDebugFunc2(void)
{
}

/* Prints the halt message and calls the halt hook for ever (if there is one). */
// 0x8004D44C
void HaltProgram(void)
{
    DebugPrintf((u32)(uptr)InternalErrorText);
    if (ConsoleHaltHook) {
        for (;;) {
            ConsoleHaltHook();
        }
    }
}

/* Prints the pause message and calls the pause hook (if there is one). */
// 0x8004D49C
void DebugPause(void)
{
    if (ConsolePauseHook) {
        DebugPrintf((u32)(uptr)ProgramPausedText);
        ConsolePauseHook();
    }
}

/* Character output of the console: stores `ch` at column `col` of the current line; a line feed or a zero byte
 * ends the line. Returns the next column. Does nothing when the console is off. */
// 0x8004D4DC
u32 DebugPutChar(u32 col, u32 ch)
{
    u32 c;

    PLAT_CONSOLE_CHAR(ch);
    if (!(DebugConsoleFlags & 1)) {
        return col;
    }
    c = ch & 0xFF;
    if (c != '\n') {
        ConsoleLines[(s16)ConsoleWriteLine][col] = ch;
    }
    if (c == 0 || c == '\n') {
        ConsoleWriteLine = (ConsoleWriteLine + 1) & 0x3F;
        return 0;
    }
    return col + 1;
}

/* Character output through putchar: a zero byte becomes a line feed. Returns the next column. */
// 0x8004D554
u32 ConsolePutChar(u32 col, u32 ch)
{
    ch &= 0xFF;
    if (ch == 0) {
        ch = '\n';
    }
    putchar(ch);
    return col + 1;
}

/* printf-like output through the character hook PrintCharHook (col, ch -> new col); the hook gets a final 0 byte.
 * Conversions: %c, %s, %d / %i, %u, %x and the long forms %ld %li %lu %lx (every argument is one 32 bit word). The
 * converter is simple and keeps the quirks of the original: plain %d prints a '-' when bit 15 of the value is set
 * (and then the magnitude of the 32 bit value), long forms never print a sign, the first digit is not taken from
 * the digit table and %x divides with 10000 / 16 steps. Does nothing when no hook is installed. */
// 0x8004D590
void DebugPrintf(u32 fmt, ...)
{
    __builtin_va_list ap;
    const u8 *p = (const u8 *)(uptr)(u32)fmt;
    u32 col = 0;
    u32 digit = 0;

    if (PrintCharHook == 0) {
        return;
    }
    __builtin_va_start(ap, fmt);

    while (*p != 0) {
        if (*p != '%') {
            col = PrintCharHook(col, *p);
            p++;
            continue;
        }
        p++;
        switch (*p) {
        case 'c': {
            u32 a = __builtin_va_arg(ap, u32);

            p++;
            col = PrintCharHook(col, (u8)a);
            break;
        }
        case 's': {
            const u8 *s = (const u8 *)(uptr)(u32)__builtin_va_arg(ap, u32);
            u32 ch;

            p++;
            ch = *s;
            while (ch != 0) {
                col = PrintCharHook(col, ch);
                s++;
                ch = *s;
            }
            break;
        }
        case 'd':
        case 'i':
        case 'l':
        case 'u':
        case 'x': {
            u32 base = 10;
            u32 div;
            u32 arg;
            u32 neg = 0;
            int doAbs = 1;

            if (*p == 'l') {
                u8 n = p[1];

                div = 1000000000;
                arg = __builtin_va_arg(ap, u32);
                if (n == 'i' || n == 'd') {
                    p++;
                } else if (n == 'u') {
                    p++;
                    doAbs = 0;
                } else if (n == 'x') {
                    p++;
                    base = 16;
                    doAbs = 0;
                }
            } else {
                u8 spec = *p;

                div = 10000;
                arg = __builtin_va_arg(ap, u32);
                if (spec == 'u') {
                    doAbs = 0;
                } else if (spec == 'x') {
                    base = 16;
                    doAbs = 0;
                } else {
                    neg = arg & 0x8000;
                }
            }
            if (doAbs) {
                arg = (int)arg < 0 ? -arg : arg;
            }
            p++;

            if (neg) {
                col = PrintCharHook(col, '-');
            }
            /* skip the leading zeros: find the first non-zero digit (a zero value prints one '0') */
            for (;;) {
                digit = arg / div;
                if ((u16)digit != 0) {
                    arg -= (u16)digit * div;
                    div /= base;
                    break;
                }
                div /= base;
                if (div == 0) {
                    break;
                }
            }
            col = PrintCharHook(col, (digit + '0') & 0xFF);
            if (div != 0) {
                do {
                    u32 idx;

                    digit = arg / div;
                    idx = (u16)digit;
                    col = PrintCharHook(col, DigitChars[idx][0]);
                    arg -= idx * div;
                    div /= base;
                } while (div != 0);
            }
            break;
        }
        default:
            col = PrintCharHook(col, '%');
            break;
        }
    }
    __builtin_va_end(ap);
    PrintCharHook(col, 0);
}
