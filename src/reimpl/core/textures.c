/* cflags: -fno-jump-tables -fno-inline -fno-ipa-pure-const -fschedule-insns -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8003C134-0x8003D4D8: hypothetical source file core/textures.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/textures.h"
#include "core/asset.h"
#include "core/font.h"
#include "core/ifffile.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/vram.h"
#include "core/debug.h"

#define TEX_FAIL(line) CORE_FAIL(TexturesSourceName, line)

/* One font window record (12 bytes). The font is an array of 16 byte glyph records; the glyph's box is
 * stored in its bytes 0, 1, 4 and 9. */

// 0x8003C134
/* Slots 0x80..0x89 all map to slot 3, anything else is unchanged. */
int MapTextureSlot(int a)
{
    if ((u32)(a - 0x80) < 10) {
        return 3;
    }
    return a;
}

// 0x8003C150
/* Empties every texture set: no data, counters cleared, all entries reset, all texture offsets -1 (= none). */
void ResetAllTextureSets(void)
{
    u32 s;
    u32 j;

    for (s = 0; s < 10; s++) {
        TexSlot *t = &TextureSets[s];

        P32_SET(t->data, 0);
        P32_SET(t->data2, 0);
        t->mode = 0;
        t->count = 0;
        t->limit = 0;
        for (j = 0; j < 7; j++) {
            MarkVramRecord(&t->entriesA[j].rect);
        }
        for (j = 0; j < 10; j++) {
            t->tex[j] = -1;
        }
        for (j = 0; j < 14; j++) {
            MarkVramRecord(&t->entriesB[j].rect);
        }
    }
}

// 0x8003C23C
/* Sets up texture set `kind` (0..9) for a new level: frees what it held, allocates `limit` * 16 bytes
 * of texture data and walks the list of texture records `recs` (4 or 8 bit), preparing for each the
 * VRAM rectangle (AllocVramPictureAligned / AllocVramPicture), the CLUT rectangle (AllocVramSlot) and, for 4 bit
 * textures, the 16 CLUT ids. Shared sets (0x80..0x89) are not allowed here. */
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
    if (P32_GET(slot->data) != NULL) {
        FreeMemory(P32_GET(slot->data));
        P32_SET(slot->data, NULL);
        P32_SET(slot->data2, NULL);
        for (i = 0; i < 7; i++) {
            ReleaseVramEntry(&slot->entriesA[i]);
        }
        for (i = 9; i >= 0; i--) {
            slot->tex[i] = -1;
        }
        for (i = 0; i < 14; i++) {
            FreeVramEntry(&slot->entriesB[i]);
        }
    }
    if (limit == 0) {
        return;
    }

    P32_SET(slot->data, AllocMemory(limit << 4));
    if (P32_GET(slot->data) == NULL) {
        TEX_FAIL(0x15C);
    }
    P32_SET(slot->curA, &slot->entriesA[0]);
    P32_SET(slot->curB, &slot->entriesB[0]);
    slot->mode = 0;
    P32_SET(slot->data2, P32_GET(slot->data));
    if (recs == NULL || recs->type == 0) {
        return;
    }

    for (rec = recs; rec->type != 0; rec++) {
        VramEntry *entryA = P32_GET(slot->curA);
        VramEntry *entryB = P32_GET(slot->curB);

        P32_POSTINC(slot->curA);
        P32_POSTINC(slot->curB);
        if (rec->type == 4) {
            slot->mode = 4;
            if ((u16)AllocVramPictureAligned(entryA, (s16)rec->x, (s16)rec->y) == 0) {
                TEX_FAIL(0x18C);
            }
            if ((u16)AllocVramSlot(entryB) == 0) {
                TEX_FAIL(0x191);
            }
            for (i = 0; i < 16; i++) {
                ((u16 *)slot->clut)[(palette << 4) + i] = GetClut(entryB->x + (i << 4), entryB->y);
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

// 0x8003C654
/* Throws away texture set `id`: frees its data and resets all its lists (entries, CLUT, placed textures). */
void FreeTextureSet(int id)
{
    TexSlot *slot;
    u16 i;

    if (id == 0xFF) {
        return;
    }
    slot = &TextureSets[id];
    if (P32_GET(slot->data) != NULL) {
        FreeMemory(P32_GET(slot->data));
        P32_SET(slot->data, NULL);
    }
    P32_SET(slot->data2, NULL);
    for (i = 0; i < 7; i++) {
        ReleaseVramEntry(&slot->entriesA[i]);
    }
    for (i = 0; i < 10; i++) {
        slot->tex[i] = -1;
    }
    for (i = 0; i < 14; i++) {
        FreeVramEntry(&slot->entriesB[i]);
    }
    P32_SET(slot->curA, &slot->entriesA[0]);
    P32_SET(slot->curB, &slot->entriesB[0]);
    slot->limit = 0;
    slot->count = 0;
}

// 0x8003C7EC
/* Resets texture set `id` for reuse: forgets where entries are taken from and that no texture is placed.
 * `data` is kept, `data2` follows it. */
void ResetTextureSet(int id)
{
    TexSlot *slot;
    int i;

    if (id == 0xFF) {
        return;
    }
    slot = &TextureSets[id];
    if (P32_GET(slot->data) != NULL) {
        P32_SET(slot->data2, P32_GET(slot->data));
    }
    P32_SET(slot->curA, &slot->entriesA[0]);
    P32_SET(slot->curB, &slot->entriesB[0]);
    slot->count = 0;
    for (i = 0; i < 10; i++) {
        slot->tex[i] = -1;
    }
}

// 0x8003C87C
/* Sets the colour depth mode of the texture set that belongs to `a`. */
void SetTextureSetDepth(int a, int mode)
{
    int slot = MapTextureSlot(a);

    TextureSets[slot].mode = mode;
}

// 0x8003C8C4
/* Address of texture `id` in memory: 0 for none, ids 0x80..0x89 are textures of the shared set 3
 * (NULL base stays when not placed), other ids are the data of their own set. */
void *GetTextureOffset(int id)
{
    if (id == 0xFF) {
        return NULL;
    }
    if ((u32)(id - 0x80) < 10) {
        TexSlot *shared = &TextureSets[3];
        void *base = P32_GET(shared->data);
        s16 offset = shared->tex[id & 0x7F];

        if (offset == -1) {
            return base;
        }
        return (u8 *)base + (offset << 4);
    }
    return P32_GET(TextureSets[id].data);
}

// 0x8003C940
/* First entry of list A of the current texture set (NULL when there is none). */
void *GetTextureListA(int a)
{
    int slot = MapTextureSlot(a);

    if (slot == 0xFF) {
        return NULL;
    }
    return TextureSets[slot].entriesA;
}

// 0x8003C994
/* First entry of list B of the current texture set (NULL when there is none). */
void *GetTextureListB(int a)
{
    int slot = MapTextureSlot(a);

    if (slot == 0xFF) {
        return NULL;
    }
    return TextureSets[slot].entriesB;
}

// 0x8003C9E8
/* Texture set a name letter stands for: digits are the shared textures 0x80..0x89, a few letters
 * (c e f g l o p r v w) are the fixed sets, 0xFF is "none". Anything else is fatal. */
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

// 0x8003CB78
/* Texture set of the entry whose third byte is its letter. */
int GetTextureSetFromName(const u8 *p)
{
    return GetTexturePageIndex(p[2]);
}

// 0x8003CB9C
/* Number in the fourth byte of an entry name. */
int GetTextureNumberFromName(const u8 *p)
{
    return p[3] - 0x30;
}

/* One texture rectangle of the list TextureBoundsHandler reads (6 bytes). */
typedef struct TexBound {
    u8 u;
    u8 v;
    u8 w;
    u8 h;
    u8 clut;                     /* palette number inside the set */
    u8 pad;
} TexBound;

// 0x8003CBA8
/* Texture chunk handler: turns a list of texture rectangles (6 bytes each: u, v, width, height, CLUT number,
 * unused) into texture coordinate records (16 bytes each) of the texture set the entry `name` belongs
 * to, appending them at the set's write pointer. Records are checked against the limit of the set. */
int TextureBoundsHandler(const u8 *list, const char *name, u32 size, void *arg)
{
    int page = GetTextureSetFromName((const u8 *)name);
    int shared = 0;
    int slotIdx;
    int n;
    int count;
    TexSlot *slot;
    TexRect *dst;
    const TexBound *src;
    char msg[0x40];

    if ((u32)(page - 0x80) < 10) {
        shared = page & 0x7F;
    }
    slotIdx = MapTextureSlot(page);
    n = GetTextureNumberFromName((const u8 *)name);
    slot = &TextureSets[slotIdx];
    count = *(s16 *)list;
    dst = P32_GET(slot->data2);
    src = (const TexBound *)(list + 2);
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
        const VramEntry *ent = slot->entriesA + n;

        do {
            dst->u0 = src->u + ent->pageX;
            dst->v0 = src->v + ent->pageY;
            dst->u1 = dst->u0 + src->w;
            dst->v1 = dst->v0;
            dst->u2 = dst->u0;
            dst->v2 = dst->v0 + src->h;
            dst->u3 = dst->u1;
            dst->v3 = dst->v2;
            if ((s8)name[1] == 0x38) {
                dst->clut = slot->entriesB[n].clut;
            } else {
                dst->clut = ((u16 *)slot->clut)[n * 16 + src->clut];
            }
            count--;
            dst++;
            dst[-1].tpage = ent->tpage[1];
            dst[-1].tpage2 = ent->tpage[2];
            dst[-1].tpage3 = ent->tpage[3];
            src++;
        } while (count > 0);
    }
    P32_SET(TextureSets[slotIdx].data2, dst);
    return 0;
}

// 0x8003CE64
/* Texture chunk handler: uploads the image `data` to the VRAM rectangle that entry `name` of its set
 * describes, unless that entry is of type 6. Always returns 0. */
int TextureImageHandler(const u8 *data, const char *name, u32 size, void *arg)
{
    int slot = MapTextureSlot(GetTextureSetFromName((const u8 *)name));
    int n = GetTextureNumberFromName((const u8 *)name);
    VramEntry *entry = &TextureSets[slot].entriesA[n];

    if (entry->state != 6) {
        LoadImage(&entry->rect, (void *)data);
    }
    return 0;
}

// 0x8003CF08
/* Texture chunk handler for a CLUT chunk: copies the palette colours into the VRAM CLUT rows of the set,
 * fixing up the transparency bit (colour 0 stays 0, others get bit 15 set unless they are black beyond the
 * mode's colour count, which become 0x0421). Always returns 0. */
int TextureClutHandler(const u8 *data, const char *name, u32 size, void *arg)
{
    int slotIdx = MapTextureSlot(GetTextureSetFromName((const u8 *)name));
    int n = GetTextureNumberFromName((const u8 *)name);
    int colours = ReadLittleEndianU32(data);
    u8 *cursor = (u8 *)data + 4;
    int block = 0;
    int blocks = 2;
    TexSlot *ts = &TextureSets[slotIdx];
    Rect rect;

    if (ts->entriesB[n].state == 6) {
        return 0;
    }
    while (colours > 0 && blocks != 0) {
        VramEntry *entry = &ts->entriesB[n + block];
        int width;
        int index;
        int mask;
        int k;
        u8 *p;

        rect.x = entry->x;
        rect.y = entry->y;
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
                } else if (ts->mode >= (u32)index) {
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

// 0x8003D198
/* Loads all textures of the current level: collects, per kind, the entries of the table at TextureRecords16 that
 * belong to it and places them (SetupTextureSet); then loads the texture file "TPG<n>" (or the default
 * page) and runs its chunk handlers. */
void TextureHandler(void)
{
    TexRecord recs[17];        /* one more for the terminator */
    u32 name[2];                 /* 5 character sub file name */
    u16 kind;
    u16 count;
    int total = 0;
    u16 k;
    u16 i;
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
                (recs[count].type = entry[2]);
                recs[count].kind = entry[3];
                count++;
            }
        }
        if (count != 0) {
            int placed;

            switch (kind) {
            case 1: placed = TexturesPlacedKind1[0]; break;
            case 4: placed = TexturesPlacedKind4[0]; break;
            case 3: placed = TexturesPlacedKind3[0]; break;
            case 9: placed = TexturesPlacedKind9[0]; break;
            default: placed = 0; break;
            }
            if (placed != 0) {
                recs[count].kind = 0;
                (recs[count].type = 0);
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
    size = GetSubFileSize(file, (const u8 *)name);
    if (size == 0) {
        name[0] = *(u32 *)DefaultTexturePageName;
        ((char *)name)[4] = DefaultTexturePageNameLast;
        size = GetSubFileSize(file, (const u8 *)name);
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
    ParseIffFile(buffer, TextureHandlerTable, 0);
    FreeMemory(buffer);
}

// 0x8003D458
/* Calls FreeTextureSet for four fixed ids unless `a` is 0xFF. */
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
