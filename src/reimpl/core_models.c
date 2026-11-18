/* source/core/models.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MODEL_FAIL(line) CORE_FAIL(ModelsSourceName, line)
/* The entry of model number `n`. */
#define MODEL(n) (ModelEntryTable[0][ModelList[0].slots[(u16)(n)]])

/* Counts up the generation number of new entries and returns it. */
// 0x8003ABC4
int NextModelGeneration(void)
{
    return ++ModelGeneration;
}

/* Registers (or updates) model `num`: scales the vertex data down by 4 when the small-model flag is set,
 * finds or makes the entry, fills it from the header and links it into the model list. */
// 0x8003A734
void SetupModel(u32 num, u32 flag, void *data, s16 *verts, s16 *arrB, void *arr6, void *unk, ModelHeader *hdr)
{
    ModelEntry *slot = NULL;
    ModelEntry *entry = MODEL(num);
    int isNew = entry == NULL;
    int reuse;
    int scale = 0;
    int k;

    if ((u16)num == 0 || GetTexturePageIndex(hdr->texture) == 4 || (u16)(num - 0x20) < 0x10) {
        scale = 1;
    }

    if ((GameFlags & 0x40) && scale) {
        hdr->b[0] >>= 2;
        hdr->b[2] >>= 2;
        hdr->b[1] >>= 2;
        hdr->b[4] >>= 2;
        hdr->b[3] >>= 2;
        hdr->b[5] >>= 2;
        if ((hdr->count & 0xFFF) != 0) {
            for (k = 0; (u16)k < (hdr->count & 0xFFF); k++) {
                verts[2 * k] /= 4;
                verts[2 * k + 1] /= 4;
                arrB[k] /= 4;
            }
        }
    }

    reuse = 0;
    if (!isNew && entry->data == NULL && entry->verts == NULL) {
        slot = entry;
        reuse = 1;
    }

    if (slot == NULL) {
        if (ModelEntryPool != NULL) {
            slot = ModelEntryPool;
            ModelEntryPool = slot + 1;
            slot->flags = 0;
        } else {
            slot = AllocMemory(0x28);
            if (slot == NULL) {
                MODEL_FAIL(0x6C3);
            }
            slot->flags = 2;
        }
        slot->level = (u8)ModelGeneration;
    }

    slot->data = data;
    slot->verts = verts;
    slot->arr5 = arrB;
    slot->unk = unk;
    slot->link = 0xFFFF;
    slot->flags |= (hdr->count >> 10) & 0x1C;
    if (hdr->size < 0x18 && hdr->size >= 0) {
        slot->flags |= 0x40;
    }
    slot->bound[0] = hdr->b[0];
    slot->bound[1] = hdr->b[1];
    slot->bound[2] = hdr->b[2];
    slot->bound[3] = -hdr->b[3];
    slot->bound[4] = -hdr->b[4];
    slot->bound[5] = -hdr->b[5];
    slot->arr6 = arr6;
    slot->tag = (u8)flag;
    slot->f6 = 0xFF;
    slot->f7 = 0xFF;

    if (!reuse) {
        if (isNew) {
            AddModelEntry(ModelList, (u16)num, (int)&slot, AddModelListEntry);
        } else {
            MODEL_FAIL(0x706);
        }
    }
}

/* Releases model `num`: tells the renderer, frees the entry if it was allocated and clears its list slot. */
// 0x8003AB28
void ReleaseModel(u32 num)
{
    ModelEntry *entry = MODEL(num);

    if (entry != NULL) {
        ReleaseModelSelectorSlots(entry);
        if (entry->flags & 2) {
            FreeMemory(entry);
        }
    }
    ReleaseIdListEntry(ModelList, (u16)num, ClearModelListEntry);
}

/* Releases every model that is at least as new as `level` and makes `level` the current generation. */
// 0x8003ABDC
void ReleaseModelsFromGeneration(u32 level)
{
    u16 i;

    for (i = 0; i < 0x260; i++) {
        if (!(MODEL(i)->level < (u8)level)) {
            ReleaseModel(i);
        }
    }
    ModelGeneration = level;
}

/* Creates 0x20 empty model entries of a new generation (the first 0x20 list ids). */
// 0x8003AC80
void CreateEmptyModelEntries(void)
{
    int gen = NextModelGeneration();
    u16 i;

    for (i = 0; i < 0x20; i++) {
        ModelEntry *entry = AllocMemory(0x28);

        if (entry == NULL) {
            MODEL_FAIL(0x77E);
        }
        entry->level = gen;
        entry->data = NULL;
        entry->verts = NULL;
        entry->arr5 = NULL;
        entry->unk = NULL;
        entry->f6 = 0xFF;
        entry->f7 = 0xFF;
        entry->link = 0xFFFF;
        if (MODEL(i) != NULL) {
            MODEL_FAIL(0x78C);
        }
        AddModelEntry(ModelList, i, (int)&entry, AddModelListEntry);
    }
}

/* Detaches the data from the first 0x20 entries (they must exist). */
// 0x8003ADEC
void DetachModelEntries(void)
{
    u16 i;

    for (i = 0; i < 0x20; i++) {
        ModelEntry *entry = MODEL(i);

        if (entry == NULL) {
            SetMemoryFlags(0x78);
            DumpHeap();
            MODEL_FAIL(0x7B4);
        }
        ReleaseModelSelectorSlots(entry);
        entry->data = NULL;
        entry->verts = NULL;
        entry->arr6 = NULL;
    }
    EmptyActorsFunc();
}

/* IFF chunk handler for a model: header at `hdr`, then the 12 byte vertex records, the second array and the
 * optional third. The chunk id ("M<number>") selects the model number. Returns the model's entry. */
// 0x8003AEC8
ModelEntry *ModelChunkHandler(ModelHeader *hdr, const char *id, u32 size, u32 arg)
{
    int num = ParseDecimal(id + 1);
    u8 *data = (u8 *)hdr + 0x14;
    s16 *verts = (s16 *)(data + hdr->size * 12);
    void *arrB = (u8 *)verts + (hdr->count & 0xFFF) * 4;
    void *arr6 = NULL;

    if (*(u16 *)((u8 *)hdr + 0x12) != 0) {
        arr6 = (u8 *)verts + (hdr->count & 0xFFF) * 6;
    }
    SetupModel((u16)num, *(u16 *)((u8 *)hdr + 0x12), data, verts, arrB, arr6,
                GetTextureOffset(GetTexturePageIndex(hdr->texture)), hdr);
    return ModelEntryTable[0][ModelList[0].slots[(s16)num]];     /* signed index, unlike MODEL() */
}

// 0x8003AFD4
int ModelChunkHandler2(ModelHeader *hdr, const char *id, u32 size, u32 arg)
{
    ModelChunkHandler(hdr, id, size, arg);
    return 0;
}

/* Handler variant for larger models: after the standard setup the bounds are scaled by 14. */
// 0x8003AFF4
int ModelChunkHandlerLarge(ModelHeader *hdr, const char *id, u32 size, u32 arg)
{
    ModelEntry *entry = ModelChunkHandler(hdr, id, size, arg);
    int i;

    for (i = 0; i < 6; i++) {
        entry->bound[i] = entry->bound[i] * 14;
    }
    return 0;
}

/* Loads the model file `sub` of file `file` into the heap and runs the model chunk handlers on it.
 * Returns the buffer, or NULL when the file has no such sub file. */
// 0x8003B090
void *LoadModelsSubFile(int file, const u8 *sub)
{
    AssetEntry *entry = &AssetTable[file];
    void *buffer = NULL;
    u32 size = GetSubFileSize((u32)entry, sub);

    if (size != 0) {
        buffer = AllocMemory(size);
        if (buffer == NULL) {
            MODEL_FAIL(0x86D);
        }
        if (LoadSubFile(entry, buffer, sub) != 0) {
            MODEL_FAIL(0x872);
        }
        ParseIffFile(buffer, (const IffChunkDef *)LevelIffHandlers2, 0);
        ParseIffFile(buffer, (const IffChunkDef *)LevelIffHandlers, 0);
        EmptyActorsFunc();
    }
    return buffer;
}
