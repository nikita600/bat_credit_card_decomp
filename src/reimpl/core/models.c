/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003A734-0x8003BFB4: hypothetical source file core/models.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "core/models.h"
#include "core/asset.h"
#include "core/cdaudio.h"
#include "core/effects.h"
#include "core/fileiocd.h"
#include "core/ifffile.h"
#include "core/ilist.h"
#include "core/mapquery.h"
#include "core/mcdfile.h"
#include "core/memory.h"
#include "core/render.h"
#include "core/textures.h"
#include "mocap/mocap.h"
#include "core/debug.h"

#define MODEL_FAIL(line) CORE_FAIL(ModelsSourceName, line)

/* The entry of model number `n`. */
#define MODEL(n) (ModelEntryTable[0][P32_GET(ModelList[0].slots)[(u16)(n)]])

GVAR(u32, LevelModelGeneration, []); GVAR(u32, ModelFileA, []); GVAR(u32, ModelFileB, []); /* [0]: level number of the models, two model files (outside gp range) */

GVAR(u8, ModelSelectorA, []); GVAR(u8, ModelSelectorB, []); /* sub-file selectors of the two model files */

GVAR(u8, GlobalLightSettings, []);                                  /* [0..2]: three limits, see LoadMcdModels */

GVAR(u16, StartVariantOffsetZ, []);

GVAR(u32, RenderCameraPosition, []); GVAR(u32, RenderCameraPositionY, []); GVAR(u32, RenderCameraPositionZ, []); /* camera position */

GVAR(u8, WhiteRgb, []);

u8 GetStartVariant(void);                                  /* overlay function, TODO: name */

u8 *BlendGlobalLights(const u8 *src, u32 n);                 /* overlay function, TODO: name */

/* Entry of the model with number `id` (the lists are outside gp range, hence [0]); NULL when it is not loaded. */
#define MODEL_ENTRY(id) (ModelEntryTable[0][P32_GET(ModelList[0].slots)[(u16)(id)]])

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
    if (!isNew && P32_GET(entry->data) == NULL && P32_GET(entry->verts) == NULL) {
        slot = entry;
        reuse = 1;
    }

    if (slot == NULL) {
        if (P32_GET(ModelEntryPool) != NULL) {
            slot = P32_GET(ModelEntryPool);
            P32_SET(ModelEntryPool, slot + 1);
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

    P32_SET(slot->data, data);
    P32_SET(slot->verts, verts);
    P32_SET(slot->arr5, arrB);
    P32_SET(slot->unk, unk);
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
    P32_SET(slot->arr6, arr6);
    slot->tag = (u8)flag;
    slot->f6 = 0xFF;
    slot->f7 = 0xFF;

    if (!reuse) {
        if (isNew) {
            AddModelEntry(ModelList, (u16)num, (int)(uptr)&slot, AddModelListEntry);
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

/* Counts up the generation number of new entries and returns it. */
// 0x8003ABC4
int NextModelGeneration(void)
{
    return ++ModelGeneration;
}

/* Releases every model that is at least as new as `level` and makes `level` the current generation. */
// 0x8003ABDC
void ReleaseModelsFromGeneration(u32 level)
{
    u16 i;

    for (i = 0; i < 0x260; i++) {
#ifdef PLATFORM_PC
        if (MODEL(i) == NULL) {
            continue;   /* the PS1 reads low RAM (zeros) through a NULL entry; nothing to release */
        }
#endif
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
        P32_SET(entry->data, NULL);
        P32_SET(entry->verts, NULL);
        P32_SET(entry->arr5, NULL);
        P32_SET(entry->unk, NULL);
        entry->f6 = 0xFF;
        entry->f7 = 0xFF;
        entry->link = 0xFFFF;
        if (MODEL(i) != NULL) {
            MODEL_FAIL(0x78C);
        }
        AddModelEntry(ModelList, i, (int)(uptr)&entry, AddModelListEntry);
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
        P32_SET(entry->data, NULL);
        P32_SET(entry->verts, NULL);
        P32_SET(entry->arr6, NULL);
    }
    EmptyActorsFunc();
}

/* IFF chunk handler for a model: header at `hdr`, then the 12 byte vertex records, the second array and the
 * optional third. The chunk id ("M<number>") selects the model number. Returns the model's entry. */
// 0x8003AEC8
ModelEntry *ModelChunkHandler(ModelHeader *hdr, const char *id, u32 size, u32 arg)
{
    int num = ParseDecimal(id + 1);
    u8 *data = (u8 *)(hdr + 1);
    s16 *verts = (s16 *)(data + hdr->size * 12);
    void *arrB = (u8 *)verts + (hdr->count & 0xFFF) * 4;
    void *arr6 = NULL;

    if (hdr->f12 != 0) {
        arr6 = (u8 *)verts + (hdr->count & 0xFFF) * 6;
    }
    SetupModel((u16)num, hdr->f12, data, verts, arrB, arr6,
                GetTextureOffset(GetTexturePageIndex(hdr->texture)), hdr);
    return ModelEntryTable[0][P32_GET(ModelList[0].slots)[(s16)num]];     /* signed index, unlike MODEL() */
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
    u32 size = GetSubFileSize((u32)(uptr)entry, sub);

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

/* Loads the two model files of the scene and sets the three limits (GlobalLightSettings..A) to 0x3C/0x3C/0xC8; only a mode
 * other than 0, 0x10 and 0x11 in the area variant 1 uses 0x1E/0xA0/0xA. Then empties the actor table. */
// 0x8003B1C0
void LoadMcdModels(u32 mode)
{
    LevelModelGeneration[0] = (u16)NextModelGeneration();
    ModelFileA[0] = (u32)(uptr)LoadModelsSubFile(TextureFileId[0], ModelSelectorA);
    ModelFileB[0] = (u32)(uptr)LoadModelsSubFile(TextureFileId[0], ModelSelectorB);
    if ((u16)mode != 0 && (u16)(mode - 0x10) >= 2 && AreaVariant[0] == 1) {
        GlobalLightSettings[0] = 0x1E;
        GlobalLightSettings[1] = 0xA0;
        GlobalLightSettings[2] = 0xA;
    } else {
        GlobalLightSettings[0] = 0x3C;
        GlobalLightSettings[1] = 0x3C;
        GlobalLightSettings[2] = 0xC8;
    }
    EmptyActorsFunc();
}

/* Releases the model files of the scene; mode 0xFE also releases all 0x260 models, any other mode except 0xFF the
 * models of the level LevelModelGeneration. 0xFF does nothing. */
// 0x8003B2AC
void ReleaseSceneModels(u32 mode)
{
    u32 i;

    if ((u16)mode == 0xFF) {
        return;
    }
    if (ModelFileA[0] != 0) {
        FreeMemory((void *)(uptr)(u32)ModelFileA[0]);
        ModelFileA[0] = 0;
    }
    if (ModelFileB[0] != 0) {
        FreeMemory((void *)(uptr)(u32)ModelFileB[0]);
        ModelFileB[0] = 0;
    }
    if ((u16)mode == 0xFE) {
        for (i = 0; i < 0x260; i++) {
            ReleaseModel((u16)i);
        }
    } else {
        ReleaseModelsFromGeneration(*(u16 *)LevelModelGeneration);
    }
    EmptyActorsFunc();
}

/* Field 0xC of the model's record (the pointer set by SetupModelPlacement), 0 when the model is not loaded. */
// 0x8003B36C
void *GetModelData(u32 id)
{
    ModelEntry *e = MODEL_ENTRY(id);

    if (e == NULL) {
        return NULL;
    }
    return P32_GET(e->unk);
}

/* Clears the bits `clear` and sets the bits `set` of the halfword at 2 of the model's record; returns its old
 * value (0 when the model is not loaded). */
// 0x8003B3B4
u16 ModifyModelFlags(u32 id, u32 clear, u32 set)
{
    ModelEntry *e = MODEL_ENTRY(id);
    u32 old = 0;

    if (e != NULL) {
        old = e->link;
        e->link = (old & ~clear) | set;
    }
    return old;
}

/* Starts the effect `kind` for `who`. */
// 0x8003B404
SpawnRec *StartModelEffect(u8 *who, u32 kind, u32 arg)
{
    return StartEffect(who, (u16)kind);
}

/* Sets the offset (halfwords 0x18..0x1C) of the effect: the vector (0, 0, -h / 6), h = halfword 0x20 of the object's
 * record at 0x34, rotated by the object's angles (obj + 0x10). */
// 0x8003B424
void SetEffectOffset(SpawnRec *rec, void *obj_)
{
    Vehicle *obj = (Vehicle *)obj_;
    s16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -P32_GET(obj->sub)->length / 6;
    RotateVectorByAngles(&obj->rotX, v, v);
    rec->sub[0] = v[0];
    rec->sub[1] = v[1];
    rec->sub[2] = v[2];
}

/* Starts the effect `kind` for `who` with the draw function DrawRotatingPartEffect and the object `obj`; kind 5 also adds a
 * second offset taken from a table by a value from the overlay. */
// 0x8003B4AC
void StartRotatingPartEffect(void *who, void *obj_, u32 kind, u32 unused, u32 arg5)
{
    Vehicle *obj = (Vehicle *)obj_;
    SpawnRec *rec = StartEffect(who, (u16)kind);
    s16 v[3];

    if (rec == NULL) {
        return;
    }
    (rec->fn = (u32)(uptr)DrawRotatingPartEffect);
    P32_SET(rec->vehicle, obj);
    SetEffectOffset(rec, obj);
    rec->h24 = arg5;
    if ((u16)kind == 5) {
        v[0] = 0;
        v[1] = 0;
        v[2] = StartVariantOffsetZ[GetStartVariant()];
        RotateVectorByAngles(&obj->rotX, v, v);
        rec->sub[0] += v[0];
        rec->sub[1] += v[1];
        rec->sub[2] += v[2];
    }
}

// 0x8003B598
SpawnRec *StartModelEffectThunk(u32 unused, u8 *who, u32 kind, u32 arg)
{
    return StartModelEffect(who, (u16)kind, (u16)arg);
}

/* Draws the model `id` at the screen position (x, y) with the matrix `matrix`: builds a render request from the
 * model's record (the first parameter word from it, the others from the scene's object when the record has none),
 * `buf` is the data block (0x40 in `flag`: used as it is, otherwise copied by BlendGlobalLights), restores the pool
 * pointer and count and the geometry offset (0xA0, 0x78) afterwards. */
// 0x8003B5C0
void DrawModelAtScreenPos(int x, int y, u32 id, void *matrix, u8 *buf, int flag)
{
    ModelEntry *e = MODEL_ENTRY(id);
    RenderReq req;

    if (e == NULL || P32_GET(e->data) == NULL) {
        return;
    }
    if (P32_GET(e->unk) == NULL) {
        MapObj *obj = P32_GET(((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->map);

        if (obj != NULL) {
            int i;

            for (i = 0; i < 6; i++) {
                req.params[i] = (u32)(uptr)P32_GET(P32_GET(obj->unit)->ctx2[i]);
            }
        }
    }
    req.params[0] = (u32)(uptr)P32_GET(e->unk);
    req.s3C = 0;
    req.s44 = 0x10;
    req.vxy = (u32)(uptr)P32_GET(e->verts);
    P32_SET(req.data, WhiteRgb);
    (req.anims = 0);
    (req.colQuads = 0);
    req.vz = (u32)(uptr)P32_GET(e->arr5);
    P32_SET(req.model, (u8 *)P32_GET(e->data));
    req.mode = 0xFFFF0040;
    if (buf == NULL) {
        buf = WhiteRgb;
    }
    if (flag == 0x40) {
        P32_SET(req.data, buf);
    } else {
        P32_SET(req.data, BlendGlobalLights(buf, 0x800));
    }
    req.v34 = PrimitiveBufferCursor;
    req.v38 = PrimitiveBufferEnd - 0xA00;
    req.s3E = PrimitiveCount;
    PushMatrix();
    SetGeomOffset((s16)x, (s16)y);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    RenderPolyCommands(&req);
    SetGeomOffset(0xA0, 0x78);
    PopMatrix();
    PrimitiveBufferCursor = req.v34;
    PrimitiveCount = req.s3E;
}

/* Starts the effect DrawShapePolygons for `who` when it has the halfword 0x658 set; `arg` goes to the halfword 0x24. */
// 0x8003B7B4
void StartShapeEffect(void *who, u32 arg)
{
    CapeObj *cape = (CapeObj *)who;
    SpawnRec *rec;

    if (cape->attached != 0) {
        rec = StartEffect(who, 6);
        if (rec != NULL) {
            P32_SET(rec->cape, cape);
            (rec->fn = (u32)(uptr)DrawShapePolygons);
            rec->h24 = arg;
        }
    }
}

/* Spawns the effect `kind` with the draw function DrawMovingShapeEffect at the position `pos` (relative to the player
 * the kinds 0x20..0x3F are dropped behind the camera and switch to the kind + 0x20 when they are far away and
 * that model exists). */
// 0x8003B818
void SpawnMovingShapeEffect(MocapObj *mo, s32 *pos, u32 kind, u32 a3, u32 a4, u32 a5)
{
    Vec3 in, out;
    SpawnRec *rec;
    u32 k = kind;
    int far;
    int limit;

    if ((u16)(kind - 0x20) < 0x20) {
        in.x = pos[0] - RenderCameraPosition[0];
        (in.z = pos[2] - RenderCameraPositionZ[0]);
        in.y = pos[1] - RenderCameraPositionY[0];
        PushMatrix();
        ApplyMatrixLV(DefaultCameraMatrix, &in, &out);
        PopMatrix();
        if (out.z <= 0) {
            return;
        }
        far = 0;
        if ((u16)(kind - 0x29) < 2 || (u16)(kind - 0x2C) < 2 || (u16)kind == 0x30) {
            far = 1;
        }
        limit = far ? 0x2A00 : 0x1500;
        if (limit < out.z && MODEL_ENTRY(k) != NULL) {
            k = (u16)k + 0x20;
        }
    }
    rec = StartEffect(pos, (u16)k);
    if (rec == NULL) {
        return;
    }
    DrawMocapCharacter(mo, (const ModelEntry *)P32_GET(rec->model), 0, NULL);
    rec->wC = (u32)(uptr)mo->vxy;
    rec->w10 = (u32)(uptr)mo->vz;
    P32_SET(rec->shape, mo);
    (rec->fn = (u32)(uptr)DrawMovingShapeEffect);
    rec->h24 = a3;
    rec->h26 = a4;
    rec->w20 = a5;
}

/* Starts the effect that belongs to the model of the object `obj` (the byte 0x11 of its record `r`; kinds are
 * shifted by 0x1E0 for the record types 0x5A..0x63, unshifted for 0x58, by 0xA0 otherwise), places it at the three halfwords `pos` and,
 * when the record has the flag 0x10 in its byte 9, sets the size from the object. */
// 0x8003B9F0
void StartObjectModelEffect(Fsm *f, void *obj, void *obj2, s16 *pos)
{
    MapActor *o = (MapActor *)obj;
    FsmParams *r = P32_GET(o->params);
    SpawnRec *rec;
    u32 kind;
    u32 size;

    if (r == NULL || r->b11 == 0xFF) {
        return;
    }
    if ((u32)(r->b8 - 0x5A) < 0xA) {
        kind = r->b11 + 0x1E0;
    } else if (r->b8 == 0x58) {
        kind = r->b11;
    } else {
        kind = r->b11 + 0xA0;
    }
    rec = StartEffect(obj2, kind);
    if (rec == NULL) {
        return;
    }
    if (pos != NULL) {
        rec->sub[0] = pos[0];
        rec->sub[1] = pos[1];
        rec->sub[2] = pos[2];
    }
    if (r->b9 & 0x10) {
        size = ONE;
        if (f->state == 0x10) {
            size = o->timer;
        }
        rec->h24 = size >> 1;
    }
}

/* Rotates the rectangle (halfwords 0x1C/0x20 = size, 0x22/0x26 = offsets of the model record `a`) around the object
 * `obj` by its angle (halfword 0x12, quarter turns of 0x200 in 8 steps) and snaps it to the 0x200 grid: the
 * corner goes to out32[0] and out32[2] (x, z), the extent in cells to out16[0] and out16[2]. */
// 0x8003BAFC
void RotateModelRect(const ModelEntry *a, const Actor *obj, s16 *out16, s32 *out32)
{
    int r = (obj->rotY / 512) & 7;
    s32 x = obj->x, z = obj->z;
    int w = a->bound[0], h = a->bound[2];
    int o1 = a->bound[3], o2 = a->bound[5];
    s32 cx, cz;
    int e0, e1;

    if (r == 0) {
        cx = (x + o1 - w) & -0x200;
        e0 = (w + 0x1FF) & -0x200;
        cz = (z + o2 - h) & -0x200;
        e1 = (h + 0x1FF) & -0x200;
    } else if (r >= 1 && r <= 3) {
        cz = (z - o1) & -0x200;
        cx = (x + o2 - h) & -0x200;
        e0 = (h + 0x1FF) & -0x200;
        e1 = (w + 0x1FF) & -0x200;
    } else if (r >= 5) {
        cz = (z + o1 - w) & -0x200;
        cx = (x - o2) & -0x200;
        e0 = (h + 0x1FF) & -0x200;
        e1 = (w + 0x1FF) & -0x200;
    } else {
        cx = (x - o1) & -0x200;
        cz = (z - o2) & -0x200;
        e0 = (w + 0x1FF) & -0x200;
        e1 = (h + 0x1FF) & -0x200;
    }
    out32[0] = cx;
    out32[2] = cz;
    out16[0] = e0;
    out16[2] = e1;
}

/* Marks the world cells under the model `model` placed at `obj` (cell `cell`): with `a` set only the flag of the
 * cell itself (bit 0 of its byte 2), otherwise every cell of the rotated footprint. */
// 0x8003BC64
void MarkModelCells(int model, TileRec *cell, void *obj, int a)
{
    ModelEntry *e;
    s16 ext[4];
    s32 org[4];
    int n, i, j;
    TileRec *c;

    if (cell == NULL) {
        return;
    }
    e = MODEL_ENTRY(model);
    if (e == NULL) {
        return;
    }
    if ((u16)a != 0) {
        cell->b2 |= 1;
        return;
    }
    RotateModelRect(e, (const Actor *)obj, ext, org);
    n = ext[2] < ext[0] ? ext[0] : ext[2];
    for (i = 0; i < n; i += 0x200) {
        for (j = 0; j < n; j += 0x200) {
            c = (TileRec *)GetObjectRecordAtPos(j + org[0], i + org[2]);
            if (c != NULL) {
                c->b2 |= 1;
            }
        }
    }
}

/* Rewrites the table of halfwords at 8 + 0xA of the record's data into (index << 13 | remainder) pairs: each value
 * is reduced by the sizes in the table of the object's model (halfwords 0x6E, stride 4) until it fits; the walk
 * ends at the entry with bit 7 of its byte set. Marks the record done (bit 0 of its flags). */
// 0x8003BD80
void PackModelHalfwords(ModelEntry *e, MapUnit *unit)
{
    ModelFace *t;
    const MapHeader *hdr;
    u32 v, rest, idx, size;
    int last;

    if (unit == NULL || (e->flags & 1)) {
        return;
    }
    t = (ModelFace *)P32_GET(e->data);
    hdr = (const MapHeader *)P32_GET(unit->base);
    do {
        v = t->uv;
        rest = v;
        idx = 0;
        if (!(rest < hdr->ctx[0].size)) {
            do {
                size = (hdr->ctx + (idx & 0xFFFF))->size;
                idx++;
                rest = v - size;
                v = rest;
            } while (!((u16)rest < (hdr->ctx + (idx & 0xFFFF))->size));
        }
        t->uv = rest | (idx << 13);
        last = t->listFlags >> 7;
        t++;
    } while (!last);
    e->flags |= 1;
}

// 0x8003BE30
void SetupModelPlacement(int model, void *obj_)
{
    Actor *obj = (Actor *)obj_;
    ModelEntry *e = GetModelEntry((u16)model);
    MapObj *w;

    if (e == NULL) {
        return;
    }
    P32_SET(e->unk, GetModelData((u16)model));
    if (P32_GET(e->unk) != NULL) {
        return;
    }
    if ((e->flags & 1) || obj == NULL) {
        return;
    }
    w = P32_GET(obj->map);
    if (w == NULL) {
        return;
    }
    PackModelHalfwords(e, P32_GET(w->unit));
}

/* File slot state function of a model load: state 3 calls the request's callback (result 2 = done at once), starts
 * the read of the sub-file when the request names one and moves to state 5; state 5 waits for the CD, then takes
 * the request's next state function (none: done). Returns 1 while busy, 2 when finished. */
// 0x8003BEC4
int ModelLoadTask(FileSlot *slot)
{
    FileRequest *req = P32_GET(slot->request);

    switch (slot->state) {
    case 3:
        if (req->arg1c != 0) {
            if ((s16)((FileReqFn)(uptr)(u32)req->arg1c)(slot) == 2) {
                return 2;
            }
        }
        if ((s8)req->sub[0] != 0) {
            StopXaForLevelKind();
            LoadWholeSubFile(P32_GET(req->entry), (u8 *)(uptr)(u32)req->buffer, req->sub);
        }
        slot->state = 5;
        /* fall through */
    case 5:
        if ((u16)LoadAssetFromCd() != 0) {
            return 1;
        }
        if (req->arg14 == 0) {
            return 2;
        }
        P32_SET(slot->callback, (int (*)(FileSlot *))(uptr)(u32)req->arg14);
        slot->state = 3;
        return 1;
    default:
        return 1;
    }
}
