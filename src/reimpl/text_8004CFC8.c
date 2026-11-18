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
extern u8 ConsoleLines[CON_LINES][CON_LINE_SIZE];     /* the text lines */
extern u16 D_80069F94;           /* line being written */
extern u16 D_8006A128;           /* line written last */
extern u16 D_80069F96;           /* number of console flushes */
extern u32 DebugConsoleFlags;           /* bit 0 = console on, bit 1 = hook output on */
extern ConCharFn PrintCharHook;
extern ConOutFn D_8006A12C;
extern HaltHookFn D_8006A130;
extern PauseHookFn D_8006A134;
extern u32 D_8006A138;
extern s16 *TextureSlotTable;          /* table of texture slots (-1 = free), allocated by CreateVramSlotTable */
extern u16 D_8006A13C, D_8006A144;
extern u32 FontStreamId;           /* font stream id */
extern u8 D_80069F98;
extern s16 FontVramPosition[];         /* [0], [1]: position of the font in VRAM */
extern u8 VramCellMap[64][32];

extern char D_80024AEC[], D_80024B0C[];

/* ---- VRAM texture entries (0x24 bytes, the entries of a TexSlot) ---- */
typedef struct VramEntry {
    s16 x, y, w, h;              /* 0x00: rectangle in VRAM (pixels as the GPU sees them) */
    s16 cellX, cellY;            /* 0x08: position as given to the cell map */
    u16 pixW, pixH;              /* 0x0C: size of the picture in pixels */
    s16 pageX, pageY;            /* 0x10: position inside the texture page (x % 64, y % 256) */
    u16 tpage[4];                /* 0x14: texture page words for the four blend modes */
    u16 clut;                    /* 0x1C */
    u16 slot;                    /* 0x1E: index in the slot table TextureSlotTable */
    u32 state;                   /* 0x20: 0..3 allocated in VRAM, 4/5 slot only, 6 = empty */
} VramEntry;
extern VramEntry VramEmptyEntry[];   /* [0]: the empty template entry */


u32 DebugPutChar(u32 col, u32 ch);

/* Clears the console: no hooks, empty lines, character output function installed. */
// 0x8004CFC8
void ResetDebugConsole(void)
{
    s16 i;

    D_8006A130 = 0;
    D_8006A134 = 0;
    D_8006A12C = 0;
    for (i = 0; i < CON_LINES; i++) {
        ConsoleLines[i][0] = 0;
    }
    D_80069F94 = 0;
    D_8006A128 = 0;
    DebugConsoleFlags = 0;
    PrintCharHook = (ConCharFn)DebugPutChar;
}

/* Loads the debug font into VRAM (if the rectangle can be reserved) and opens a text stream for the console.
 * Returns 1 on success. */
// 0x8004D064
int InitDebugConsole(void)
{
    if ((AllocVramPictureAligned(FontVramPosition, 0x100, 0x80) & 0xFFFF) == 0) {
        return 0;
    }
    FntLoad(FontVramPosition[0], FontVramPosition[1]);
    FontStreamId = FntOpen(0x10, 0x10, 0x280, 0x100, 0, 0x80);
    SetDumpFnt(FontStreamId);
    DrawSync(0);
    return 1;
}

/* Sends the last `count` console lines to the output hook, newest first. */
// 0x8004D0F8
void SendConsoleLinesToHook(u32 count)
{
    u16 line = D_8006A128;
    u32 n = count;               /* only the low 16 bits are tested, but all of them are counted down */

    D_80069F96++;
    while ((s16)n > 0) {
        D_8006A12C(8, (u16)(n - 1), ConsoleLines[(s16)line]);
        line = (line - 1) & 0x3F;
        n--;
    }
}

/* Passes `arg` to the output hook (command 0x18) when hook output is on. */
// 0x8004D40C
void SendHookCommand(u32 arg)
{
    if (DebugConsoleFlags & 2) {
        D_8006A12C(8, 0x18, (void *)arg);
    }
}

/* Prints the halt message and calls the halt hook for ever (if there is one). */
// 0x8004D44C
void HaltProgram(void)
{
    DebugPrintf((u32)D_80024AEC);
    if (D_8006A130) {
        for (;;) {
            D_8006A130();
        }
    }
}

/* Prints the pause message and calls the pause hook (if there is one). */
// 0x8004D49C
void DebugPause(void)
{
    if (D_8006A134) {
        DebugPrintf((u32)D_80024B0C);
        D_8006A134();
    }
}

/* Character output of the console: stores `ch` at column `col` of the current line; a line feed or a zero byte
 * ends the line. Returns the next column. Does nothing when the console is off. */
// 0x8004D4DC
u32 DebugPutChar(u32 col, u32 ch)
{
    u32 c;

    if (!(DebugConsoleFlags & 1)) {
        return col;
    }
    c = ch & 0xFF;
    if (c != '\n') {
        ConsoleLines[(s16)D_80069F94][col] = ch;
    }
    if (c == 0 || c == '\n') {
        D_80069F94 = (D_80069F94 + 1) & 0x3F;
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

/* Stores `msg` as the next console line (cut to 59 characters) and advances. Does nothing when the console is
 * off. */
// 0x8004D1AC
void AddDebugMessage(u32 msg)
{
    if (!(DebugConsoleFlags & 1)) {
        return;
    }
    if (strlen((const char *)msg) < 0x3D) {
        strcpy((char *)ConsoleLines[(s16)D_80069F94], (const char *)msg);
    } else {
        strncpy((char *)ConsoleLines[(s16)D_80069F94], (const char *)msg, 0x3B);
        ConsoleLines[(s16)D_80069F94][0x3B] = 0;
    }
    D_8006A128 = D_80069F94;
    D_80069F94 = (D_80069F94 + 1) & 0x3F;
}

/* printf-like message into the console: `kind` is the number of values that follow the format (0..2; the
 * variants differ in the values handed to sprintf), anything else gives a one character line. */
// 0x8004D278
void AddConsoleMessage(u32 fmt, int kind, u32 a, u32 b, u32 c)
{
    char buf[0x40];

    if (!(DebugConsoleFlags & 1)) {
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
    AddDebugMessage((u32)buf);
}

// 0x8004D350
void AddDebugMessageByKind(u32 fmt, int kind, const char *a, int b, int c)
{
    char buf[0x40];

    if (!(DebugConsoleFlags & 1)) {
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
    AddDebugMessage((u32)buf);
}

/* Resets the font cache: all 64x32 cells empty, rectangle cleared, no buffer. */
// 0x8004D958
void ResetVramMap(void)
{
    s16 r, c;

    D_8006A138 = 0;
    for (r = 0; r < 32; r++) {
        for (c = 0; c < 64; c++) {
            VramCellMap[c][r] = 0;
        }
    }
    MarkVramRecord(VramEmptyEntry);
    D_8006A144 = 0;
    TextureSlotTable = 0;
    D_8006A13C = 0;
}

/* Decimal digits to int (no sign, no checking). */
// 0x8004E8F0
int ParseDecimal(const char *s)
{
    int v = 0;

    while (*s) {
        v = v * 10 + (u8)*s - '0';
        s++;
    }
    return v;
}

/* ---- VRAM allocation map: 64 x 32 cells of 16 x 16 pixels (1024 x 512), one byte per cell: 0 = free, bit 7 = used
 * and the low 7 bits the owner number. ---- */
extern char D_80069F9C[], D_80069FA0[], D_80069FA4[];

/* Converts a pixel rectangle `in` (x, y, w, h) to cells: `out` gets the first cell in x/y and the cell after the
 * last one in w/h (so the fields hold end positions, not sizes). Sizes are rounded down but at least one cell;
 * the end is clamped to the map. */
// 0x8004DB30
void PixelRectToCells(Rect *in, Rect *out)
{
    int w = in->w / 16;
    int h = in->h / 16;

    if (w == 0) {
        w = 1;
    }
    if (h == 0) {
        h = 1;
    }
    out->x = in->x / 16;
    out->y = in->y / 16;
    out->w = out->x + w;
    out->h = out->y + h;
    if (out->w > 0x40) {
        out->w = 0x40;
    }
    if (out->h > 0x20) {
        out->h = 0x20;
    }
}

/* Prints the map: one text line per row of cells, '.' or letter ('A' + owner) for each cell. */
// 0x8004DBF8
void PrintVramMap(void)
{
    s16 r, c;

    printf(D_80069F9C);
    for (r = 0; r < 32; r++) {
        for (c = 0; c < 64; c++) {
            u8 v = VramCellMap[c][r];

            if (!(v & 0x80)) {
                printf(D_80069FA0);
            } else {
                printf(D_80069FA4, (v & 0x7F) + 0x41);
            }
        }
        printf(D_80069F9C);
    }
}

/* Same as a compact debug print: every second column of each row as one text line (32 characters). */
// 0x8004DCE8
void PrintVramMapCompact(void)
{
    char line[0x40];
    s16 r, c;
    u16 n;

    for (r = 0; r < 32; r++) {
        n = 0;
        for (c = 0; c < 64; c++) {
            if (!(c & 1)) {
                u8 v = VramCellMap[c][r];

                if (v & 0x80) {
                    line[n] = (v & 0x7F) + 0x41;
                } else {
                    line[n] = '.';
                }
                n++;
            }
        }
        line[n] = 0;
        DebugPrintf((u32)line);
    }
}

/* Returns 1 when the pixel rectangle lies inside VRAM (1024 x 512) and all cells it covers are free. */
// 0x8004DDE4
int AreVramCellsFree(Rect *r)
{
    Rect cell;
    s16 x, y;

    if (r->x + r->w > 0x400) {
        return 0;
    }
    if (r->y + r->h > 0x200) {
        return 0;
    }
    PixelRectToCells(r, &cell);
    for (y = cell.y; y < cell.h; y++) {
        for (x = cell.x; x < cell.w; x++) {
            if (VramCellMap[x][y] & 0x80) {
                return 0;
            }
        }
    }
    return 1;
}

/* Alignment test for a rectangle: it must not cross a boundary of `rows` pixels vertically and, when `cols` is below
 * 0x400, its x must be a multiple of `cols`. */
// 0x8004DEE8
int CheckVramAlignment(Rect *r, u32 cols, u32 rows)
{
    s16 d = rows;
    s16 first = r->y;
    s16 last = r->y + r->h - 1;

    if (first / d != last / d) {
        return 0;
    }
    if ((s16)cols >= 0x400) {
        return 1;
    }
    return ((s16)r->x % (s16)cols) == 0;
}

/* Marks all cells covered by the rectangle with `value`. */
// 0x8004DFD8
void MarkVramCells(Rect *r, u32 value)
{
    Rect cell;
    s16 x, y;

    PixelRectToCells(r, &cell);
    for (y = cell.y; y < cell.h; y++) {
        for (x = cell.x; x < cell.w; x++) {
            VramCellMap[x][y] = value;
        }
    }
}

/* Reserves the rectangle for the next owner number (1..127 wrapping to 0) and returns nothing. */
// 0x8004E098
void ReserveVramRect(Rect *r)
{
    MarkVramCells(r, (D_8006A138 | 0x80) & 0xFF);
    D_8006A138 = (D_8006A138 + 1) & 0x7F;
}

int GetTPage(int tp, int abr, int x, int y);
int FindVramPlace(int x, int y, VramEntry *entry, u32 mode, u32 w, u32 h, u32 alignX, u32 alignY);
extern char D_80024BD4[];

/* Looks for a place for a picture of w x h pixels in VRAM and reserves it. `mode` selects the colour depth
 * (0 = 4 bit, 1 = 8 bit, 3 = 24 bit, 2/4/5 = 16 bit; 6 and above fail); the width is converted to VRAM units. The
 * search starts at (x, y), moves right in 16 pixel steps and then down; the rectangle must be inside the 1024 x 512
 * VRAM, pass the alignment tests (alignX / alignY) and cover free cells only. On success the entry is filled in
 * (rectangle, page position, texture page words, CLUT) and 1 is returned, otherwise 0. */
// 0x8004E118
int FindVramPlace(int x, int y, VramEntry *entry, u32 mode, u32 w, u32 h, u32 alignX, u32 alignY)
{
    Rect r;
    u32 cells;
    int depth;
    s16 startX = x;
    s16 col;

    switch (mode) {
    case 0: {
        int t = (s16)w + 3;

        cells = (u32)(t >= 0 ? t : t + 3) >> 2;
        depth = 0;
        break;
    }
    case 1: {
        int t = (s16)w + 1;

        cells = (u32)(t + ((u32)t >> 31)) >> 1;
        depth = 1;
        break;
    }
    case 3: {
        int t = (s16)w * 3;

        cells = (u32)(t + ((u32)t >> 31)) >> 1;
        depth = 2;
        break;
    }
    case 6:
        return 0;
    default:
        cells = (u16)w;
        depth = 2;
        break;
    }

    r.w = cells;
    r.h = (u16)h;
    r.y = y;
    if (0x200 - (s16)h < (s16)y) {
        return 0;
    }
    for (;;) {
        r.x = startX;
        if (0x400 - (s16)r.w >= startX) {
            col = (s16)r.w;
            for (;;) {
                if ((CheckVramAlignment(&r, (s16)alignX, (s16)alignY) & 0xFFFF) != 0 &&
                    (AreVramCellsFree(&r) & 0xFFFF) != 0) {
                    ReserveVramRect(&r);
                    entry->cellX = r.x;
                    entry->pixW = w;
                    entry->pixH = h;
                    entry->cellY = r.y;
                    entry->pageX = r.x % 64;
                    entry->pageY = r.y % 256;
                    entry->x = r.x;
                    entry->y = r.y;
                    entry->w = r.w;
                    entry->h = r.h;
                    entry->tpage[0] = GetTPage(depth, 0, r.x, r.y);
                    entry->tpage[1] = GetTPage(depth, 1, r.x, r.y);
                    entry->tpage[2] = GetTPage(depth, 2, r.x, r.y);
                    entry->tpage[3] = GetTPage(depth, 3, r.x, r.y);
                    entry->clut = GetClut(r.x, r.y);
                    entry->state = mode;
                    return 1;
                }
                r.x += 0x10;
                if (!(0x400 - col < (s16)r.x)) {
                    continue;
                }
                break;
            }
        }
        r.y += 0x10;
        if (0x200 - (s16)h < (s16)r.y) {
            return 0;
        }
    }
}

/* The four VRAM placement functions: same search, starting at the top left; the first two for pictures that
 * must stay in the first 64 x 256 pixels (modes 1 and 0), the others anywhere (modes 2 and 3). The first two
 * return 1 on success. */
// 0x8004E43C
int AllocVramPicture(void *entry, int w, int h)
{
    return FindVramPlace(0, 0, entry, 1, (s16)w, (s16)h, 0x40, 0x100) & 0xFFFF;
}

// 0x8004E494
int AllocVramPictureAligned(void *entry, int w, int h)
{
    return FindVramPlace(0, 0, entry, 0, (s16)w, (s16)h, 0x40, 0x100) & 0xFFFF;
}

// 0x8004E4EC
int AllocVramRegionMode2(Rect *entry, int w, int h)
{
    return FindVramPlace(0, 0, (VramEntry *)entry, 2, (s16)w, (s16)h, 0x400, 0x200) & 0xFFFF;
}

// 0x8004E544
int AllocVramRegionMode3(Rect *entry, int w, int h)
{
    return FindVramPlace(0, 0, (VramEntry *)entry, 3, (s16)w, (s16)h, 0x400, 0x200) & 0xFFFF;
}

/* Frees the cells of an entry in the map (marks them 0). */
// 0x8004E0D4
void FreeVramCells(VramEntry *entry)
{
    MarkVramCells((Rect *)entry, 0);
}

/* Releases an entry: allocated ones (states 0..3) give their cells back; entries that only hold a slot
 * (4, 5) give the slot back. */
// 0x8004E59C
void FreeVramEntry(void *entryPtr)
{
    VramEntry *entry = entryPtr;

    switch (entry->state) {
    case 0:
    case 1:
    case 2:
    case 3:
        ReleaseVramEntry(entry);
        break;
    case 4:
    case 5:
        entry->state = 6;
        TextureSlotTable[entry->slot] = -1;
        break;
    default:
        break;
    }
}

// 0x8004E60C
void ReleaseVramEntry(void *entryPtr)
{
    VramEntry *entry = entryPtr;

    switch (entry->state) {
    case 0:
    case 1:
    case 2:
    case 3:
        FreeVramCells(entry);
        entry->state = 6;
        break;
    case 4:
    case 5:
        FreeVramEntry(entry);
        break;
    default:
        break;
    }
}

/* Takes a free slot from the slot table for `entry` (a copy of the empty template): the slot number is added to the
 * y position, the entry becomes a 1 x 1 pixel picture and gets its CLUT. Returns 1, or 0 when no slot is free. */
// 0x8004E678
int AllocVramSlot(void *entryPtr)
{
    VramEntry *entry = entryPtr;
    s16 found = -1;
    s16 i;
    u32 *dst, *src;
    s16 n = D_8006A144;
    int k;

    if (n == 0) {
        return 0;
    }
    for (i = 0; i < n; i++) {
        if (TextureSlotTable[i] == -1) {
            found = i;
            break;
        }
    }
    if (found == -1) {
        return 0;
    }

    dst = (u32 *)entry;
    src = (u32 *)VramEmptyEntry;
    for (k = 0; k < 9; k++) {
        dst[k] = src[k];
    }
    entry->slot = found;
    entry->cellY += found;
    entry->state = 5;
    entry->y = entry->cellY;
    entry->pixH = 1;
    entry->h = 1;
    entry->clut = GetClut(entry->x, entry->y);
    TextureSlotTable[found] = found;
    return 1;
}

/* Frees an asset entry that is marked loaded: prints a message (debug flag 1), releases its buffer and clears the
 * flag. */
// 0x8004E7D4
void UnloadAsset(AssetEntry *entry)
{
    if (!(entry->flags & 1)) {
        return;
    }
    if (AssetDebugFlags & 1) {
        DebugPrintf((u32)D_80024BD4, entry->id, entry->size);
    }
    if (entry->buffer) {
        FreeMemory((void *)entry->buffer);
        entry->buffer = 0;
    }
    entry->flags &= ~1;
}

/* (Re)creates the slot table with room for about `size` rows: frees the old table and its VRAM, reserves a
 * strip of 256 x size pixels at the bottom of the left half of VRAM and allocates the table (all slots free).
 * Returns 1 on success. */
// 0x8004D9F4
int CreateVramSlotTable(u32 size)
{
    u32 rows = size;
    u32 n;
    s16 *table;
    s16 i;

    if (TextureSlotTable) {
        ReleaseVramEntry(VramEmptyEntry);
        FreeMemory(TextureSlotTable);
        TextureSlotTable = (s16 *)0x01010101;
    }
    if ((u16)size != 0) {
        rows = (((size + 15) & 0xFFFF) >> 4) << 4;
        if (!(FindVramPlace(0, (s16)(0x100 - rows), VramEmptyEntry, 2, 0x100, (s16)rows, 0x400, 0x200) & 0xFFFF)) {
            return 0;
        }
        n = rows & 0xFFFF;
        table = AllocMemory(n << 1);
        TextureSlotTable = table;
        if (!table) {
            return 0;
        }
        for (i = 0; i < (int)n; i++) {
            table[i] = -1;
        }
    }
    D_8006A144 = rows;
    return 1;
}

/* ---- the printf of the debug console ---- */
extern u8 DigitChars[][4];       /* digit characters, one per 4 byte entry (low byte) */

/* printf-like output through the character hook PrintCharHook (col, ch -> new col); the hook gets a final 0 byte.
 * Conversions: %c, %s, %d / %i, %u, %x and the long forms %ld %li %lu %lx (every argument is one 32 bit word). The
 * converter is simple and keeps the quirks of the original: plain %d prints a '-' when bit 15 of the value is set
 * (and then the magnitude of the 32 bit value), long forms never print a sign, the first digit is not taken from
 * the digit table and %x divides with 10000 / 16 steps. Does nothing when no hook is installed. */
// 0x8004D590
void DebugPrintf(u32 fmt, ...)
{
    __builtin_va_list ap;
    const u8 *p = (const u8 *)fmt;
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
            const u8 *s = (const u8 *)__builtin_va_arg(ap, u32);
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
