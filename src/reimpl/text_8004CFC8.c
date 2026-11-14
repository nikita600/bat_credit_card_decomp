/* cflags: -fno-inline -fno-ipa-pure-const -fno-strict-aliasing */
/* Unattributed code 0x8004CFC8-0x8004E8F0 (segment text_8004CFC8): the debug console (a ring of 64 text lines with
 * hooks for the output), the exception/assert message formatters and VRAM rectangle helpers.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* ---- debug console state ---- */
typedef u32 (*ConCharFn)(u32 col, u32 ch);              /* puts a character into the current line */
typedef void (*ConOutFn)(int cmd, u32 arg, void *line); /* output hook: 8 = write a line, args follow */
typedef void (*HaltHookFn)(void);
typedef void (*PauseHookFn)(void);

#define CON_LINES 64
#define CON_LINE_SIZE 60
extern u8 D_800830C8[CON_LINES][CON_LINE_SIZE];     /* the text lines */
extern u16 D_80069F94;           /* line being written */
extern u16 D_8006A128;           /* line written last */
extern u16 D_80069F96;           /* number of console flushes */
extern u32 D_80069F80;           /* bit 0 = console on, bit 1 = hook output on */
extern ConCharFn D_8006A120;
extern ConOutFn D_8006A12C;
extern HaltHookFn D_8006A130;
extern PauseHookFn D_8006A134;
extern u32 D_8006A138;
extern u32 D_8006A140;
extern u16 D_8006A13C, D_8006A144;
extern u32 D_8006A124;           /* font stream id */
extern u8 D_80069F98;
extern s16 D_800830A0[];         /* [0], [1]: position of the font in VRAM */
extern u8 D_80084080[64][32];
extern Rect D_80084058[];
extern char D_80024AEC[], D_80024B0C[];

u32 Asset_Loading_Func(u32 col, u32 ch);

/* Clears the console: no hooks, empty lines, character output function installed. */
// 0x8004CFC8
void func_8004CFC8(void)
{
    s16 i;

    D_8006A130 = 0;
    D_8006A134 = 0;
    D_8006A12C = 0;
    for (i = 0; i < CON_LINES; i++) {
        D_800830C8[i][0] = 0;
    }
    D_80069F94 = 0;
    D_8006A128 = 0;
    D_80069F80 = 0;
    D_8006A120 = (ConCharFn)Asset_Loading_Func;
}

/* Loads the debug font into VRAM (if the rectangle can be reserved) and opens a text stream for the console.
 * Returns 1 on success. */
// 0x8004D064
int func_8004D064(void)
{
    if ((func_8004E494(D_800830A0, 0x100, 0x80) & 0xFFFF) == 0) {
        return 0;
    }
    FntLoad(D_800830A0[0], D_800830A0[1]);
    D_8006A124 = FntOpen(0x10, 0x10, 0x280, 0x100, 0, 0x80);
    SetDumpFnt(D_8006A124);
    DrawSync(0);
    return 1;
}

/* Sends the last `count` console lines to the output hook, newest first. */
// 0x8004D0F8
void func_8004D0F8(u32 count)
{
    u16 line = D_8006A128;
    u32 n = count;               /* only the low 16 bits are tested, but all of them are counted down */

    D_80069F96++;
    while ((s16)n > 0) {
        D_8006A12C(8, (u16)(n - 1), D_800830C8[(s16)line]);
        line = (line - 1) & 0x3F;
        n--;
    }
}

/* Passes `arg` to the output hook (command 0x18) when hook output is on. */
// 0x8004D40C
void func_8004D40C(u32 arg)
{
    if (D_80069F80 & 2) {
        D_8006A12C(8, 0x18, (void *)arg);
    }
}

/* Prints the halt message and calls the halt hook for ever (if there is one). */
// 0x8004D44C
void Core_HaltProgram(void)
{
    Debug_Info((u32)D_80024AEC);
    if (D_8006A130) {
        for (;;) {
            D_8006A130();
        }
    }
}

/* Prints the pause message and calls the pause hook (if there is one). */
// 0x8004D49C
void Debug_Pause(void)
{
    if (D_8006A134) {
        Debug_Info((u32)D_80024B0C);
        D_8006A134();
    }
}

/* Character output of the console: stores `ch` at column `col` of the current line; a line feed or a zero byte
 * ends the line. Returns the next column. Does nothing when the console is off. */
// 0x8004D4DC
u32 Asset_Loading_Func(u32 col, u32 ch)
{
    u32 c;

    if (!(D_80069F80 & 1)) {
        return col;
    }
    c = ch & 0xFF;
    if (c != '\n') {
        D_800830C8[(s16)D_80069F94][col] = ch;
    }
    if (c == 0 || c == '\n') {
        D_80069F94 = (D_80069F94 + 1) & 0x3F;
        return 0;
    }
    return col + 1;
}

/* Character output through putchar: a zero byte becomes a line feed. Returns the next column. */
// 0x8004D554
u32 func_8004D554(u32 col, u32 ch)
{
    ch &= 0xFF;
    if (ch == 0) {
        ch = '\n';
    }
    putchar(ch);
    return col + 1;
}

/* Stores `msg` as the next console line (cut to 59 characters) and advances. Does nothing when the console is
 * off. */
// 0x8004D1AC
void Debug_Exception(u32 msg)
{
    if (!(D_80069F80 & 1)) {
        return;
    }
    if (strlen((const char *)msg) < 0x3D) {
        strcpy((char *)D_800830C8[(s16)D_80069F94], (const char *)msg);
    } else {
        strncpy((char *)D_800830C8[(s16)D_80069F94], (const char *)msg, 0x3B);
        D_800830C8[(s16)D_80069F94][0x3B] = 0;
    }
    D_8006A128 = D_80069F94;
    D_80069F94 = (D_80069F94 + 1) & 0x3F;
}

/* printf-like message into the console: `kind` is the number of values that follow the format (0..2; the
 * variants differ in the values handed to sprintf), anything else gives a one character line. */
// 0x8004D278
void func_8004D278(u32 fmt, int kind, u32 a, u32 b, u32 c)
{
    char buf[0x40];

    if (!(D_80069F80 & 1)) {
        return;
    }
    switch ((s16)kind) {
    case 0:
    case 1:
    case 2:
        sprintf(buf, (const char *)fmt, a, b);
        break;
    case 3:
        sprintf(buf, (const char *)fmt, a, b, c);
        break;
    default:
        buf[0] = D_80069F98;
        break;
    }
    Debug_Exception((u32)buf);
}

// 0x8004D350
void Debug_Exception_2(u32 fmt, int kind, const char *a, int b, int c)
{
    char buf[0x40];

    if (!(D_80069F80 & 1)) {
        return;
    }
    switch ((s16)kind) {
    case 0:
    case 1:
        sprintf(buf, (const char *)fmt, a, b);
        break;
    case 2:
        sprintf(buf, (const char *)fmt, a, b, c);
        break;
    default:
        buf[0] = D_80069F98;
        break;
    }
    Debug_Exception((u32)buf);
}

/* Resets the font cache: all 64x32 cells empty, rectangle cleared, no buffer. */
// 0x8004D958
void func_8004D958(void)
{
    s16 r, c;

    D_8006A138 = 0;
    for (r = 0; r < 32; r++) {
        for (c = 0; c < 64; c++) {
            D_80084080[c][r] = 0;
        }
    }
    func_8004DB24(D_80084058);
    D_8006A144 = 0;
    D_8006A140 = 0;
    D_8006A13C = 0;
}

/* Decimal digits to int (no sign, no checking). */
// 0x8004E8F0
int Core_NumStrToInt(const char *s)
{
    int v = 0;

    while (*s) {
        v = v * 10 + (u8)*s - '0';
        s++;
    }
    return v;
}
