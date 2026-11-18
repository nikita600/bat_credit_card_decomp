/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const -fschedule-insns -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8003C134-0x8003D4D8: hypothetical source file core/textures.c (anchored by an assert string; extent and name are ours) */

#include "game.h"

#define TEX_FAIL(line) CORE_FAIL(TexturesSourceName, line)

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

/* One font window record (12 bytes). The font is an array of 16 byte glyph records; the glyph's box is
 * stored in its bytes 0, 1, 4 and 9. */
typedef struct FontWin {
    u8 *font;
    u16 unk4;
    u8 first;                    /* first character the font covers */
    u8 range;                    /* width of the first glyph, set together with the font */
    u8 r, g, b;
    u8 pad0B;
} FontWin;

extern FontWin FontWindows[8];

int MapLetterToControlCode(int unused, int ch);

/* Slots 0x80..0x89 all map to slot 3, anything else is unchanged. */
// 0x8003C134
int MapTextureSlot(int a)
{
    if ((u32)(a - 0x80) < 10) {
        return 3;
    }
    return a;
}

/* Empties every texture set: no data, counters cleared, all entries reset, all texture offsets -1 (= none). */
// 0x8003C150
void ResetAllTextureSets(void)
{
    u32 s, j;

    for (s = 0; s < 10; s++) {
        TexSlot *t = &TextureSets[s];

        t->data = 0;
        t->data2 = 0;
        t->mode = 0;
        t->count = 0;
        t->limit = 0;
        for (j = 0; j < 7; j++) {
            MarkVramRecord((Rect *)t->entriesA[j]);
        }
        for (j = 0; j < 10; j++) {
            t->tex[j] = -1;
        }
        for (j = 0; j < 14; j++) {
            MarkVramRecord((Rect *)t->entriesB[j]);
        }
    }
}

/* Sets up texture set `kind` (0..9) for a new level: frees what it held, allocates `limit` * 16 bytes
 * of texture data and walks the list of texture records `recs` (4 or 8 bit), preparing for each the
 * VRAM rectangle (AllocVramPictureAligned / AllocVramPicture), the CLUT rectangle (AllocVramSlot) and, for 4 bit
 * textures, the 16 CLUT ids. Shared sets (0x80..0x89) are not allowed here. */
// 0x8003C23C
void SetupTextureSet(int kind, int limit, TexRecord *recs)
{
    TexSlot *slot;
    TexRecord *rec;
    u16 palette = 0;
    int i;

    if ((u32)(kind - 0x80) < 10) {
        TEX_FAIL(0x129);
    }
    if ((u32)kind >= 10) {
        return;
    }

    slot = &TextureSets[kind];
    slot->limit = limit;
    slot->count = 0;
    if (slot->data != NULL) {
        FreeMemory(slot->data);
        slot->data = NULL;
        slot->data2 = NULL;
        for (i = 0; i < 7; i++) {
            ReleaseVramEntry(slot->entriesA[i]);
        }
        for (i = 9; i >= 0; i--) {
            slot->tex[i] = -1;
        }
        for (i = 0; i < 14; i++) {
            FreeVramEntry(slot->entriesB[i]);
        }
    }
    if (limit == 0) {
        return;
    }

    slot->data = AllocMemory(limit << 4);
    if (slot->data == NULL) {
        TEX_FAIL(0x15C);
    }
    slot->curA = slot->entriesA[0];
    slot->curB = slot->entriesB[0];
    slot->mode = 0;
    slot->data2 = slot->data;
    if (recs == NULL || recs->type == 0) {
        return;
    }

    for (rec = recs; rec->type != 0; rec++) {
        u8 *entryA = slot->curA;
        u8 *entryB = slot->curB;

        slot->curA += 0x24;
        slot->curB += 0x24;
        if (rec->type == 4) {
            slot->mode = 4;
            if ((u16)AllocVramPictureAligned(entryA, (s16)rec->x, (s16)rec->y) == 0) {
                TEX_FAIL(0x18C);
            }
            if ((u16)AllocVramSlot(entryB) == 0) {
                TEX_FAIL(0x191);
            }
            for (i = 0; i < 16; i++) {
                ((u16 *)slot->clut)[(palette << 4) + i] = GetClut(*(s16 *)entryB + (i << 4), *(s16 *)(entryB + 2));
            }
            palette++;
        } else if (rec->type == 8) {
            slot->mode = 0x10;           /* 8 bit textures use mode 0x10, not 8 */
            if ((u16)AllocVramPicture(entryA, (s16)rec->x, (s16)rec->y) == 0) {
                TEX_FAIL(0x1B6);
            }
            if ((u16)AllocVramSlot(entryB) == 0) {
                TEX_FAIL(0x1BB);
            }
            palette++;
        }
    }
}

/* Throws away texture set `id`: frees its data and resets all its lists (entries, CLUT, placed textures). */
// 0x8003C654
void FreeTextureSet(int id)
{
    TexSlot *slot;
    u16 i;

    if (id == 0xFF) {
        return;
    }
    slot = &TextureSets[id];
    if (slot->data != NULL) {
        FreeMemory(slot->data);
        slot->data = NULL;
    }
    slot->data2 = NULL;
    for (i = 0; i < 7; i++) {
        ReleaseVramEntry(slot->entriesA[i]);
    }
    for (i = 0; i < 10; i++) {
        slot->tex[i] = -1;
    }
    for (i = 0; i < 14; i++) {
        FreeVramEntry(slot->entriesB[i]);
    }
    slot->curA = slot->entriesA[0];
    slot->curB = slot->entriesB[0];
    slot->limit = 0;
    slot->count = 0;
}

/* Resets texture set `id` for reuse: forgets where entries are taken from and that no texture is placed.
 * `data` is kept, `data2` follows it. */
// 0x8003C7EC
void ResetTextureSet(int id)
{
    TexSlot *slot;
    int i;

    if (id == 0xFF) {
        return;
    }
    slot = &TextureSets[id];
    if (slot->data != NULL) {
        slot->data2 = slot->data;
    }
    slot->curA = slot->entriesA[0];
    slot->curB = slot->entriesB[0];
    slot->count = 0;
    for (i = 0; i < 10; i++) {
        slot->tex[i] = -1;
    }
}

/* Sets the colour depth mode of the texture set that belongs to `a`. */
// 0x8003C87C
void SetTextureSetDepth(int a, int mode)
{
    int slot = MapTextureSlot(a);

    TextureSets[slot].mode = mode;
}

/* Address of texture `id` in memory: 0 for none, ids 0x80..0x89 are textures of the shared set 3
 * (NULL base stays when not placed), other ids are the data of their own set. */
// 0x8003C8C4
void *GetTextureOffset(int id)
{
    if (id == 0xFF) {
        return NULL;
    }
    if ((u32)(id - 0x80) < 10) {
        TexSlot *shared = &TextureSets[3];
        void *base = shared->data;
        s16 offset = shared->tex[id & 0x7F];

        if (offset == -1) {
            return base;
        }
        return (u8 *)base + (offset << 4);
    }
    return TextureSets[id].data;
}

/* First entry of list A of the current texture set (NULL when there is none). */
// 0x8003C940
void *GetTextureListA(int a)
{
    int slot = MapTextureSlot(a);

    if (slot == 0xFF) {
        return NULL;
    }
    return TextureSets[slot].entriesA;
}

/* First entry of list B of the current texture set (NULL when there is none). */
// 0x8003C994
void *GetTextureListB(int a)
{
    int slot = MapTextureSlot(a);

    if (slot == 0xFF) {
        return NULL;
    }
    return TextureSets[slot].entriesB;
}

/* Texture set a name letter stands for: digits are the shared textures 0x80..0x89, a few letters
 * (c e f g l o p r v w) are the fixed sets, 0xFF is "none". Anything else is fatal. */
// 0x8003C9E8
int GetTexturePageIndex(int c)
{
    int ch = tolower((s8)c);

    if (ch >= '0' && ch <= '9') {
        return 0x80 + ch - '0';
    }
    switch (ch) {
    case 'o': return 1;
    case 'p': return 2;
    case 'e': return 3;
    case 'v': return 4;
    case 'l': return 5;
    case 'g': return 6;
    case 'f': return 7;
    case 'r': return 8;
    case 'c': return 9;
    case 'w': return 0xFF;
    }
    CORE_FAIL_MSG(BadTextureLetterMsg, TexturesSourceName, 0x2DE);
    CORE_FAIL_MSG(BadTextureLetterMsg2, TexturesSourceName, 0x2E2);
    return 0;
}

/* Texture set of the entry whose third byte is its letter. */
// 0x8003CB78
int GetTextureSetFromName(const u8 *p)
{
    return GetTexturePageIndex(p[2]);
}

/* Number in the fourth byte of an entry name. */
// 0x8003CB9C
int GetTextureNumberFromName(const u8 *p)
{
    return p[3] - 0x30;
}

/* Texture chunk handler: turns a list of texture rectangles (6 bytes each: u, v, width, height, CLUT number,
 * unused) into texture coordinate records (16 bytes each) of the texture set the entry `name` belongs
 * to, appending them at the set's write pointer. Records are checked against the limit of the set. */
// 0x8003CBA8
int TextureBoundsHandler(const u8 *list, const u8 *name)
{
    int page = GetTextureSetFromName(name);
    int shared = 0;
    int slotIdx, n, count;
    TexSlot *slot;
    u8 *dst;
    const u8 *src;
    u8 *ent;
    char msg[0x40];

    if ((u32)(page - 0x80) < 10) {
        shared = page & 0x7F;
    }
    slotIdx = MapTextureSlot(page);
    n = GetTextureNumberFromName(name);
    slot = &TextureSets[slotIdx];
    count = *(s16 *)list;
    dst = slot->data2;
    src = list + 2;
    if (dst == NULL) {
        return 0;
    }

    if (slot->tex[shared] == -1) {
        slot->tex[shared] = slot->count;
    }
    slot->count += count;
    if (!(slot->count < slot->limit)) {
        sprintf(msg, TextureOverflowFormat, (s8)name[0], (s8)name[1], (s8)name[2], (s8)name[3], count, slot->count, slot->limit);
        TEX_FAIL(0x349);
    }

    if (count > 0) {
        ent = (u8 *)slot + n * 0x24;
        do {
            dst[0] = src[0] + ent[0x18];
            dst[1] = src[1] + ent[0x1A];
            dst[4] = dst[0] + src[2];
            dst[5] = dst[1];
            dst[8] = dst[0];
            dst[9] = dst[1] + src[3];
            dst[0xC] = dst[4];
            dst[0xD] = dst[9];
            if ((s8)name[1] == 0x38) {
                *(u16 *)(dst + 2) = *(u16 *)(ent + 0x120);
            } else {
                *(u16 *)(dst + 2) = ((u16 *)((u8 *)slot + 0x304))[n * 16 + src[4]];
            }
            count--;
            dst += 0x10;
            *(u16 *)(dst - 0x10 + 6) = *(u16 *)(ent + 0x1E);
            *(u16 *)(dst - 0x10 + 0xA) = *(u16 *)(ent + 0x20);
            *(u16 *)(dst - 0x10 + 0xE) = *(u16 *)(ent + 0x22);
            src += 6;
        } while (count > 0);
    }
    TextureSets[slotIdx].data2 = dst;
    return 0;
}

/* Texture chunk handler: uploads the image `data` to the VRAM rectangle that entry `name` of its set
 * describes, unless that entry is of type 6. Always returns 0. */
// 0x8003CE64
int TextureImageHandler(void *data, const u8 *name)
{
    int slot = MapTextureSlot(GetTextureSetFromName(name));
    int n = GetTextureNumberFromName(name);
    u8 *entry = (u8 *)&TextureSets[slot] + 8 + n * 0x24;

    if (*(u32 *)(entry + 0x20) != 6) {
        LoadImage((Rect *)entry, data);
    }
    return 0;
}

/* Texture chunk handler for a CLUT chunk: copies the palette colours into the VRAM CLUT rows of the set,
 * fixing up the transparency bit (colour 0 stays 0, others get bit 15 set unless they are black beyond the
 * mode's colour count, which become 0x0421). Always returns 0. */
// 0x8003CF08
int TextureClutHandler(u8 *data, const u8 *name)
{
    int slotIdx = MapTextureSlot(GetTextureSetFromName(name));
    int n = GetTextureNumberFromName(name);
    int colours = ReadLittleEndianU32(data);
    u8 *cursor = data + 4;
    int block = 0;
    int blocks = 2;
    u8 *slot8 = (u8 *)&TextureSets[slotIdx];
    Rect rect;

    if (*(u32 *)(slot8 + 0x124 + n * 0x24) == 6) {
        return 0;
    }
    while (colours > 0 && blocks != 0) {
        u8 *entry = slot8 + 0x104 + (n + block) * 0x24;
        int width, index, mask, k;
        u8 *p;

        rect.x = *(u16 *)(entry + 0);
        rect.y = *(u16 *)(entry + 2);
        width = 0x200;
        if ((s8)name[1] == 0x34 && colours < 0x10) {
            width = colours << 5;
        }
        rect.w = width;
        index = 0;
        mask = (s8)name[1] == 0x34 ? 0xF : 0xFF;
        if (rect.w != 0) {
            p = cursor;
            for (k = 0; (u32)k < (u32)rect.w; k += 2, p += 2) {
                ScaleColour(p);
                if (index == 0) {
                    p[0] = 0;
                    p[1] = 0;
                } else if (((TexSlot *)slot8)->mode >= (u32)index) {
                    p[1] |= 0x80;
                } else if (p[0] == 0 && p[1] == 0) {
                    p[0] = 0x21;
                    p[1] = 4;
                }
                index = mask & (index + 1);
            }
        }
        rect.h = 1;
        rect.w = rect.w / 2;
        LoadImage(&rect, cursor);
        cursor += 0x200;
        blocks--;
        block++;
        colours -= (s8)name[1] == 0x38 ? 1 : 0x10;
    }
    return 0;
}

/* Loads all textures of the current level: collects, per kind, the entries of the table at TextureRecords16 that
 * belong to it and places them (SetupTextureSet); then loads the texture file "TPG<n>" (or the default
 * page) and runs its chunk handlers. */
// 0x8003D198
void TextureHandler(void)
{
    TexRecord recs[17];        /* one more for the terminator */
    u32 name[2];                 /* 5 character sub file name */
    u16 kind, count;
    int total = 0;
    u16 k, i;
    int size;
    AssetEntry *file;
    void *buffer;

    for (k = 0; k < 4; k++) {
        const u16 *entry = TextureRecords16;

        kind = TextureListKinds[k];
        count = 0;
        for (i = 0; i < 16; i++, entry += 4) {
            if (entry[3] == kind) {
                recs[count].x = entry[0];
                recs[count].y = entry[1];
                recs[count].type = entry[2];
                recs[count].kind = entry[3];
                count++;
            }
        }
        if (count != 0) {
            int placed;

            switch (kind) {
            case 1: placed = D_8007C762[0]; break;
            case 4: placed = D_8007C764[0]; break;
            case 3: placed = D_8007C766[0]; break;
            case 9: placed = D_8007C768[0]; break;
            default: placed = 0; break;
            }
            if (placed != 0) {
                recs[count].kind = 0;
                recs[count].type = 0;
                SetupTextureSet(kind, placed, recs);
                total += placed;
            }
        }
    }

    SetTextureSetDepth(3, 0x100);
    if (total == 0) {
        return;
    }

    sprintf((char *)name, TpgFormat, AreaVariant[0]);
    file = &AssetTable[TextureFileId[0]];
    size = GetSubFileSize((u32)file, (const u8 *)name);
    if (size == 0) {
        name[0] = *(u32 *)DefaultTexturePageName;
        ((char *)name)[4] = D_80069F08;
        size = GetSubFileSize((u32)file, (const u8 *)name);
        if (size == 0) {
            return;
        }
    }
    buffer = AllocMemory(size);
    if (buffer == NULL) {
        TEX_FAIL(0x4B5);
    }
    if (LoadSubFile(file, buffer, (const u8 *)name) != 0) {
        TEX_FAIL(0x4B8);
    }
    ParseIffFile(buffer, (const IffChunkDef *)TextureHandlerTable, 0);
    FreeMemory(buffer);
}

/* Calls FreeTextureSet for four fixed ids unless `a` is 0xFF. */
// 0x8003D458
void LoadFixedTextureSlots(u16 a)
{
    if (a != 0xFF) {
        FreeTextureSet(1);
        FreeTextureSet(4);
        FreeTextureSet(3);
        FreeTextureSet(9);
    }
}

// 0x8003D49C
void LoadAllTextureSlots(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        FreeTextureSet(i);
    }
}
