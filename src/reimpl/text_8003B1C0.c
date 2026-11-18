/* cflags: -fno-inline -fno-ipa-pure-const -fno-jump-tables -fno-ipa-icf */
/* Unattributed code 0x8003B1C0-0x8003BFB4 (segment text_8003B1C0): model loading for the memory card scenes,
 * model records and the effect spawn helpers that overlays call.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u32 D_8007C718[], ModelFileA[], ModelFileB[];     /* [0]: level number of the models, two model files (outside gp range) */
extern u8 ModelSelectorA[], ModelSelectorB[];                    /* sub-file selectors of the two model files */
extern u8 D_80062938[];                                  /* [0..2]: three limits, see LoadMcdModels */
extern u16 D_80062948[];
extern u32 RenderCameraPosition[], RenderCameraPositionY[], RenderCameraPositionZ[];     /* camera position */
extern u8 WhiteRgb[];
u8 GetStartVariant(void);                                  /* overlay function, TODO: name */
u8 *BlendGlobalLights(const u8 *src, u32 n);                 /* overlay function, TODO: name */

/* Entry of the model with number `id` (the lists are outside gp range, hence [0]); NULL when it is not loaded. */
#define MODEL_ENTRY(id) (ModelEntryTable[0][ModelList[0].slots[(u16)(id)]])

/* Loads the two model files of the scene and sets the three limits (D_80062938..A) to 0x3C/0x3C/0xC8; only a mode
 * other than 0, 0x10 and 0x11 in the area variant 1 uses 0x1E/0xA0/0xA. Then empties the actor table. */
// 0x8003B1C0
void LoadMcdModels(u32 mode)
{
    D_8007C718[0] = (u16)NextModelGeneration();
    ModelFileA[0] = (u32)LoadModelsSubFile(TextureFileId[0], ModelSelectorA);
    ModelFileB[0] = (u32)LoadModelsSubFile(TextureFileId[0], ModelSelectorB);
    if ((u16)mode != 0 && (u16)(mode - 0x10) >= 2 && AreaVariant[0] == 1) {
        D_80062938[0] = 0x1E;
        D_80062938[1] = 0xA0;
        D_80062938[2] = 0xA;
    } else {
        D_80062938[0] = 0x3C;
        D_80062938[1] = 0x3C;
        D_80062938[2] = 0xC8;
    }
    EmptyActorsFunc();
}

/* Releases the model files of the scene; mode 0xFE also releases all 0x260 models, any other mode except 0xFF the
 * models of the level D_8007C718. 0xFF does nothing. */
// 0x8003B2AC
void ReleaseSceneModels(u32 mode)
{
    u32 i;

    if ((u16)mode == 0xFF) {
        return;
    }
    if (ModelFileA[0] != 0) {
        FreeMemory((void *)ModelFileA[0]);
        ModelFileA[0] = 0;
    }
    if (ModelFileB[0] != 0) {
        FreeMemory((void *)ModelFileB[0]);
        ModelFileB[0] = 0;
    }
    if ((u16)mode == 0xFE) {
        for (i = 0; i < 0x260; i++) {
            ReleaseModel((u16)i);
        }
    } else {
        ReleaseModelsFromGeneration(*(u16 *)D_8007C718);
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
    return e->unk;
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
void SetEffectOffset(SpawnRec *rec, u8 *obj)
{
    s16 v[3];

    v[0] = 0;
    v[1] = 0;
    v[2] = -(*(s16 *)(*(u8 **)(obj + 0x34) + 0x20)) / 6;
    RotateVectorByAngles(obj + 0x10, v, v);
    rec->sub[0] = v[0];
    rec->sub[1] = v[1];
    rec->sub[2] = v[2];
}

/* Starts the effect `kind` for `who` with the draw function DrawRotatingPartEffect and the object `obj`; kind 5 also adds a
 * second offset taken from a table by a value from the overlay. */
// 0x8003B4AC
void StartRotatingPartEffect(u8 *who, u8 *obj, u32 kind, u32 unused, u32 arg5)
{
    SpawnRec *rec = StartEffect(who, (u16)kind);
    s16 v[3];

    if (rec == NULL) {
        return;
    }
    rec->fn = (u32)DrawRotatingPartEffect;
    rec->w20 = (u32)obj;
    SetEffectOffset(rec, obj);
    rec->h24 = arg5;
    if ((u16)kind == 5) {
        v[0] = 0;
        v[1] = 0;
        v[2] = D_80062948[GetStartVariant()];
        RotateVectorByAngles(obj + 0x10, v, v);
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

    if (e == NULL || e->data == NULL) {
        return;
    }
    if (e->unk == NULL) {
        u8 *scene = (u8 *)CurrentScene[0]->field38;
        u8 *obj = *(u8 **)(scene + 0x2C);

        if (obj != NULL) {
            u32 *src = *(u32 **)(obj + 0x228) + 0x28 / 4;
            int i;

            for (i = 0; i < 6; i++) {
                req.params[i] = src[i];
            }
        }
    }
    req.params[0] = (u32)e->unk;
    req.s3C = 0;
    req.s44 = 0x10;
    req.f23C = (u32)e->verts;
    req.data = WhiteRgb;
    req.f660 = 0;
    req.f668 = 0;
    req.f240 = (u32)e->arr5;
    req.model = (u8 *)e->data;
    req.f48 = 0xFFFF0040;
    if (buf == NULL) {
        buf = WhiteRgb;
    }
    if (flag == 0x40) {
        req.data = buf;
    } else {
        req.data = BlendGlobalLights(buf, 0x800);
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
void StartShapeEffect(u8 *who, u32 arg)
{
    SpawnRec *rec;

    if (*(u16 *)(who + 0x658) != 0) {
        rec = StartEffect(who, 6);
        if (rec != NULL) {
            rec->w20 = (u32)who;
            rec->fn = (u32)DrawShapePolygons;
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
        in.z = pos[2] - RenderCameraPositionZ[0];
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
    rec = StartEffect((u8 *)pos, (u16)k);
    if (rec == NULL) {
        return;
    }
    DrawMocapCharacter(mo, (const u8 *)rec->model, 0, NULL);
    rec->wC = (u32)mo + 0x20;
    rec->w10 = (u32)mo + 0x5E8;
    rec->w14 = (u32)mo;
    rec->fn = (u32)DrawMovingShapeEffect;
    rec->h24 = a3;
    rec->h26 = a4;
    rec->w20 = a5;
}

/* Starts the effect that belongs to the model of the object `obj` (the byte 0x11 of its record `r`; kinds are
 * shifted by 0x1E0 for the record types 0x5A..0x63, unshifted for 0x58, by 0xA0 otherwise), places it at the three halfwords `pos` and,
 * when the record has the flag 0x10 in its byte 9, sets the size from the object. */
// 0x8003B9F0
void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *pos)
{
    u8 *o = (u8 *)obj;
    u8 *r = *(u8 **)(o + 0x34);
    SpawnRec *rec;
    u32 kind;
    u32 size;

    if (r == NULL || r[0x11] == 0xFF) {
        return;
    }
    if ((u32)(r[8] - 0x5A) < 0xA) {
        kind = r[0x11] + 0x1E0;
    } else if (r[8] == 0x58) {
        kind = r[0x11];
    } else {
        kind = r[0x11] + 0xA0;
    }
    rec = StartEffect((u8 *)obj2, kind);
    if (rec == NULL) {
        return;
    }
    if (pos != NULL) {
        rec->sub[0] = pos[0];
        rec->sub[1] = pos[1];
        rec->sub[2] = pos[2];
    }
    if (r[9] & 0x10) {
        size = ONE;
        if (f->state == 0x10) {
            size = *(u16 *)(o + 0x3E);
        }
        rec->h24 = size >> 1;
    }
}

/* Rotates the rectangle (halfwords 0x1C/0x20 = size, 0x22/0x26 = offsets of the model record `a`) around the object
 * `obj` by its angle (halfword 0x12, quarter turns of 0x200 in 8 steps) and snaps it to the 0x200 grid: the
 * corner goes to out32[0] and out32[2] (x, z), the extent in cells to out16[0] and out16[2]. */
// 0x8003BAFC
void RotateModelRect(const u8 *a, const u8 *obj, s16 *out16, s32 *out32)
{
    int r = (*(s16 *)(obj + 0x12) / 512) & 7;
    s32 x = *(s32 *)obj, z = *(s32 *)(obj + 8);
    int w = *(s16 *)(a + 0x1C), h = *(s16 *)(a + 0x20);
    int o1 = *(s16 *)(a + 0x22), o2 = *(s16 *)(a + 0x26);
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
void MarkModelCells(int model, u8 *cell, u8 *obj, int a)
{
    ModelEntry *e;
    s16 ext[4];
    s32 org[4];
    int n, i, j;
    u8 *c;

    if (cell == NULL) {
        return;
    }
    e = MODEL_ENTRY(model);
    if (e == NULL) {
        return;
    }
    if ((u16)a != 0) {
        cell[2] |= 1;
        return;
    }
    RotateModelRect((const u8 *)e, obj, ext, org);
    n = ext[2] < ext[0] ? ext[0] : ext[2];
    for (i = 0; i < n; i += 0x200) {
        for (j = 0; j < n; j += 0x200) {
            c = GetObjectRecordAtPos(j + org[0], i + org[2]);
            if (c != NULL) {
                c[2] |= 1;
            }
        }
    }
}

/* Rewrites the table of halfwords at 8 + 0xA of the record's data into (index << 13 | remainder) pairs: each value
 * is reduced by the sizes in the table of the object's model (halfwords 0x6E, stride 4) until it fits; the walk
 * ends at the entry with bit 7 of its byte set. Marks the record done (bit 0 of its flags). */
// 0x8003BD80
void PackModelHalfwords(ModelEntry *e, u8 *obj)
{
    u8 *t;
    u8 *tab;
    u32 v, rest, idx, size;
    int last;

    if (obj == NULL || (e->flags & 1)) {
        return;
    }
    t = (u8 *)e->data + 0xA;
    tab = *(u8 **)(obj + 4);
    do {
        v = *(u16 *)(t - 2);
        rest = v;
        idx = 0;
        if (!(rest < *(u16 *)(tab + 0x6E))) {
            do {
                size = *(u16 *)(tab + (idx & 0xFFFF) * 4 + 0x6E);
                idx++;
                rest = v - size;
                v = rest;
            } while (!((u16)rest < *(u16 *)(tab + (idx & 0xFFFF) * 4 + 0x6E)));
        }
        *(u16 *)(t - 2) = rest | (idx << 13);
        last = *t >> 7;
        t += 0xC;
    } while (!last);
    e->flags |= 1;
}

// 0x8003BE30
void SetupModelPlacement(int model, u8 *obj)
{
    ModelEntry *e = GetModelEntry((u16)model);
    u8 *w;

    if (e == NULL) {
        return;
    }
    e->unk = GetModelData((u16)model);
    if (e->unk != NULL) {
        return;
    }
    if ((e->flags & 1) || obj == NULL) {
        return;
    }
    w = *(u8 **)(obj + 0x2C);
    if (w == NULL) {
        return;
    }
    PackModelHalfwords(e, *(u8 **)(w + 0x228));
}

/* File slot state function of a model load: state 3 calls the request's callback (result 2 = done at once), starts
 * the read of the sub-file when the request names one and moves to state 5; state 5 waits for the CD, then takes
 * the request's next state function (none: done). Returns 1 while busy, 2 when finished. */
// 0x8003BEC4
int ModelLoadTask(FileSlot *slot)
{
    FileRequest *req = slot->request;

    switch (slot->state) {
    case 3:
        if (req->arg1c != 0) {
            if ((s16)((FileReqFn)req->arg1c)(slot) == 2) {
                return 2;
            }
        }
        if ((s8)req->sub[0] != 0) {
            StopXaForLevelKind();
            LoadWholeSubFile(req->entry, (u8 *)req->buffer, req->sub);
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
        slot->callback = (int (*)(FileSlot *))req->arg14;
        slot->state = 3;
        return 1;
    default:
        return 1;
    }
}
