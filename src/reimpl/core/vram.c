/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004D958-0x8004E7B4: hypothetical source file core/vram.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

/* ---- debug console state ---- */
typedef u32 (*ConCharFn)(u32 col, u32 ch);              /* puts a character into the current line */

typedef void (*ConOutFn)(int cmd, u32 arg, void *line); /* output hook: 8 = write a line, args follow */

typedef void (*HaltHookFn)(void);

typedef void (*PauseHookFn)(void);

extern ConCharFn PrintCharHook;

extern ConOutFn D_8006A12C;

extern HaltHookFn D_8006A130;

extern PauseHookFn D_8006A134;

extern u32 D_8006A138;

extern s16 *TextureSlotTable;          /* table of texture slots (-1 = free), allocated by CreateVramSlotTable */

extern u16 D_8006A13C, D_8006A144;

extern u8 VramCellMap[64][32];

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

/* ---- VRAM allocation map: 64 x 32 cells of 16 x 16 pixels (1024 x 512), one byte per cell: 0 = free, bit 7 = used
 * and the low 7 bits the owner number. ---- */
extern char D_80069F9C[], D_80069FA0[], D_80069FA4[];

int GetTPage(int tp, int abr, int x, int y);

int FindVramPlace(int x, int y, VramEntry *entry, u32 mode, u32 w, u32 h, u32 alignX, u32 alignY);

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

// 0x8004DB24
void MarkVramRecord(Rect *rect)
{
    *(u32 *)((u8 *)rect + 0x20) = 6;
}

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

/* Frees the cells of an entry in the map (marks them 0). */
// 0x8004E0D4
void FreeVramCells(VramEntry *entry)
{
    MarkVramCells((Rect *)entry, 0);
}

/* Post-increment counter. */
// 0x8004E0F4
u32 NextVramSerial(void)
{
    return D_8006A138++;
}

// 0x8004E10C
void SetVramOption(u32 a)
{
    D_8006A138 = a;
}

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
