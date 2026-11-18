/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003971C-0x8003A734: hypothetical source file core/effects.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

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

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

/* Level table at LevelTable: start of the level in 1/512ths and a pointer to its data. */
typedef struct LevelRec {
    u16 x, z;
    u32 *data;
} LevelRec;

extern LevelRec LevelTable[];

/* Object that carries a position record at 0x38. */
typedef struct PosRec {
    s32 x;
    u32 pad4;
    s32 z;
    u8 padC[6];
    u16 rot;                     /* 0x12 */
} PosRec;

typedef struct PosObj {
    u8 pad0[0x38];
    PosRec *rec;
} PosObj;

FileSlot *FindObjectInBox(void *pos, void *list, int a, int b);

int IsEnemyDeadOrMissing(int a);        /* overlay function, TODO: name */

int CreateEffectEmitter(void *pos, int a);                  /* overlay function, TODO: name */

int ApproxDistance3D(const void *obj, void *pos);

void StartObjectScript(void *pos, u32 a, int b);              /* overlay function, TODO: name */

void StartObjectModelEffect(Fsm *f, u32 *obj, u32 *obj2, s16 *offset);

int CountdownState(Fsm *f, u32 *obj, FsmParams *p, u32 *obj2, u32 timer, u32 flag);

int ApproxDistance2D(int dx, int dz);

void PlaySoundAtSource(u32 *obj, int a, s16 *slot, int flag);

void StopSourceSoundInSlot(u32 *obj, int a, s16 *slot);

void BreakModelIntoDebris(u32 *obj, u32 a);                 /* overlay function, TODO: name */

extern u32 RenderCameraPosition[], RenderCameraPositionZ[];               /* position of the player */

void ApplyAreaDamage(Fsm *f, u32 *obj, int a, int b, int c);      /* overlay functions, TODO: names */

void ApplyHit(void *who, Fsm *f, int a, int b);

u32 GetGroundDistanceShifted(u32 *obj, u32 *level);                   /* overlay function, TODO: name */

void StopSourceSound(const void *pos, int sound);

void PlayObjectSoundByKind(const void *pos, void *obj, int kind);

int IsKindInEffectRange(int a);

void MoveActorWithoutCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);           /* overlay function, TODO: name */

int FindObjectNearPoint(u32 *obj, u32 a, s32 *limit);               /* overlay functions, TODO: names */

void MoveActorWithCollision(Fsm *f, u32 *obj, u32 *obj2, u16 *out);

void SetEffectMode(int a);

void ReplaceHelperObject(u32 *obj);                              /* overlay functions, TODO: names */

void CreateMuzzleFlash(u32 *obj, int a);

void EndMuzzleFlash(u32 *obj);

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

void UpdateLevelState(void *obj);                              /* overlay function, TODO: name */

extern u8 D_8007D228[], D_8007CF68[];

extern u16 ModelGeneration, D_8006A0CA;

void ApplyRotMatrix(s16 *v, s32 *out);                  /* PsyQ: rotates the vector by the GTE rotation matrix */

s32 ApproxDistanceXZ(const Vec3 *a, const Vec3 *b);

s32 GetDirectionAngleXZ(const Vec3 *a, const Vec3 *b);

s16 GetAngleDifference(int from, int to);

extern SpawnRec RunningEffects[];

extern u32 RenderCameraPositionY[];                                    /* camera position (x = RenderCameraPosition, y, z = RenderCameraPositionZ) */

u16 GetPlayerWord(void);                                     /* overlay function, TODO: name */

void DrawObjectShadow(u8 *who, u32 *shape);

s16 GetObjectFacingAngle(u8 *shape);                                /* overlay function, TODO: name */

extern s16 D_8006A0AA;

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

extern u8 D_80062938[], LightColourTable[];

void RotateVectorByAngles(const void *rot, const s16 *in, s16 *out);

void LookupActorCell(Fsm *f, u8 *obj, const void *table);       /* overlay functions, TODO: names */

void RegisterActorInCell(u8 *obj, int a);

void SetupCameraFromActorAndJump(u32 a, u8 *obj, s16 *rot, s16 *pos);

void SetCurrentCameraBlock(u32 a);

void SetVehicleMode(u8 *obj);                                  /* overlay functions, TODO: names */

void ResetCameraModes(u32 a);

FileSlot *SpawnObjectOfType(u16 a, int x, int z, int angle);     /* overlay functions, TODO: names */

u16 IsInMissionProgressWindow(u8 a, u8 b);

void SetupModelPlacement(int model, u8 *obj);

void MarkModelCells(int model, u8 *cell, u8 *obj, int a);

void InsertSlotAtFront(void *list, void *node);

u32 GetGroundDistance(u8 *obj, u8 *level, s32 *out);

FileSlot *SpawnProjectile(u8 *obj, int a, s32 *pos, int kind);

int AngleToDirectionNumber(int angle);

/* A rectangle of the screen as the minimap functions use it (x, y, w, h). */
typedef struct MapRect { u16 x, y, w, h; } MapRect;

void SetDrawArea(void *p, Rect *r);                           /* PsyQ */

/* Stores `*arg` as entry `id` if that entry is still empty; returns 1 when it did. */
// 0x8003971C
u32 AddModelListEntry(IList *list, int id, int arg)
{
    void **entry = &list->entries[(u16)id];

    if (*entry != NULL) {
        return 0;
    }
    *entry = *(void **)arg;
    return 1;
}

/* Clears entry `id` of the entry pointers of a model list (the free callback of ReleaseIdListEntry). */
// 0x80039750
void ClearModelListEntry(IList *list, int id)
{
    list->entries[(u16)id] = NULL;
}

// 0x80039768
void InitEffectTable(void)
{
    ModelGeneration = 0;
    D_8006A0CA = 0;
    ModelEntryPool = NULL;
    InitIdList(ModelList, 0x260, 0xAF, D_8007D228, (void **)D_8007CF68, (IListInitFn)ClearModelListEntry);
}

// 0x800397C0
void SetModelPool(struct ModelEntry *pool)
{
    ModelEntryPool = pool;
}

/* Starts the effect with the model `kind` for the object `who`: finds the model, checks that it has a record
 * and that the table is not full, takes the cost from the object (a halfword of its word 0x2C in areas 2 and 9,
 * WasTileSeenThunk otherwise; nothing without cost) and fills the next table entry. Returns it, or NULL. */
// 0x800397CC
SpawnRec *StartEffect(u8 *who, int kind)
{
    u32 *model = (u32 *)ModelEntryTable[0][ModelList[0].slots[(u16)kind]];
    u16 cost;
    u16 n;
    SpawnRec *r;

    if (model == NULL) {
        return NULL;
    }
    if (model[8 / 4] == 0) {
        return NULL;
    }
    if (D_8006A0CA >= 0x28) {
        return NULL;
    }
    if (CurrentLevelNumber[0] == 2 || CurrentLevelNumber[0] == 9) {
        u32 w = ((u32 *)who)[0x2C / 4];

        cost = w ? *(u16 *)(w + 8) : 0;
    } else {
        cost = WasTileSeenThunk((Vec3 *)who);
    }
    if (cost == 0) {
        return NULL;
    }
    n = D_8006A0CA;
    r = &RunningEffects[n];
    r->model = model;
    r->who = who;
    r->wC = model[0x10 / 4];
    r->w10 = model[0x14 / 4];
    r->w14 = 0;
    r->sub[0] = 0;
    r->sub[1] = 0;
    r->sub[2] = 0;
    r->fn = *(s16 *)(who + 0x10) ? (u32)DrawEffectModelNoOffset : (u32)DrawEffectModel;
    r->h24 = 0;
    D_8006A0CA = n + 1;
    r->w08 = model[0xC / 4];
    r->h26 = *(u16 *)((u8 *)model + 2);
    return r;
}

/* Places the (up to 12) rotated points of the shape `rec` around the position `pos`: each point is a vertex of
 * the object (x, y at 0x20 + 4*i, z at 0x5E8 + 2*i), rotated into the 16 byte slot i at 0x10F8 and moved by pos. */
// 0x8003998C
void PlaceShapePoints(const s32 *pos, u8 *obj, u8 *rec)
{
    int n = rec[5];
    const u16 *list = *(const u16 **)(rec + 0x18);
    int i;

    if (n >= 0xD) {
        n = 0xC;
    }
    for (i = 0; i < n; i++) {
        s16 v[3];
        s32 *out = (s32 *)(obj + 0x10F8 + 0x10 * i);

        v[0] = *(u16 *)(obj + 0x20 + list[i] * 4);
        v[1] = *(u16 *)(obj + 0x22 + list[i] * 4);
        v[2] = *(u16 *)(obj + 0x5E8 + list[i] * 2);
        ApplyRotMatrix(v, out);
        out[0] += pos[0];
        out[1] += pos[1];
        out[2] += pos[2];
    }
}

/* Draws all running effects (table RunningEffects): for each entry whose object has a world object (word 0x2C) builds
 * the render request on the stack (parameters from the entry or the world object, flags from the entry, the data
 * block from a table or the world object) and calls the entry's draw function; then empties the table and restores
 * the primitive pool pointer and count. */
// 0x80039AB4
void DrawEffects(void)
{
    RenderReq req;
    u32 savedPool = PrimitiveBufferCursor;
    s16 savedCount = PrimitiveCount;
    u16 i;

    req.params[0] = 0x01010101;
    req.params[1] = 0x01010101;
    req.params[2] = 0x01010101;
    req.params[3] = 0x01010101;
    req.params[4] = 0x01010101;
    req.data = LightColourTable;
    req.s44 = 8;
    req.v34 = PrimitiveBufferCursor;
    req.v38 = PrimitiveBufferEnd - 0xA00;
    req.s3E = PrimitiveCount;
    for (i = 0; i < D_8006A0CA; i++) {
        SpawnRec *rec = &RunningEffects[i];
        u8 *obj = (u8 *)((u32 *)rec->who)[0x2C / 4];
        u32 a0;
        u16 h24;
        u8 *a2;

        if (obj == NULL) {
            continue;
        }
        if (rec->w08 != 0) {
            req.params[0] = rec->w08;
        } else {
            u16 k;

            for (k = 0; k < 6; k++) {
                req.params[k] = ((u32 *)*(u32 *)(obj + 0x228))[0x28 / 4 + k];
            }
        }
        h24 = rec->h24;
        a2 = (u8 *)((u32 *)rec->who)[0x30 / 4];
        a0 = (u32)rec->h26 << 16;
        a0 |= (h24 & 0x8000) ? 0xC00 : 0x400;
        req.f48 = a0;
        if (!(*(u8 *)rec->model & 0x40)) {
            req.f48 = a0 | 0x40;
        }
        if ((h24 & 0x7FFF) != 0) {
            req.data = BlendGlobalLights(D_80062938 + ((h24 >> 11) & 0xC), h24 & 0x3FFF);
        } else if (a2 != NULL) {
            req.data = BlendGlobalLights(obj + a2[6] * 4 + 0xC, 0xC00);
        } else {
            req.data = LightColourTable;
        }
        req.s3C = 0;
        *(s16 *)((u8 *)&req + 0x40) = 0;
        req.f660 = ((u32 *)obj)[0x660 / 4];
        req.f668 = ((u32 *)obj)[0x668 / 4];
        req.model = (u8 *)rec->model[8 / 4];
        ((void (*)(RenderReq *, SpawnRec *))rec->fn)(&req, rec);
    }
    D_8006A0CA = 0;
    PrimitiveBufferCursor = savedPool;
    PrimitiveCount = savedCount;
}

/* Draws the effect of a table entry as a model at the position of its object, shifted by the entry's offsets
 * (halfwords 0x18..0x1C), when it lies within 0x4000 of the camera in x and z and in front of it (or within
 * 0x400 of it); the model is turned like the object (matrix from the object's angles at 0x10). */
// 0x80039D64
void DrawEffectModel(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    s32 view[4];
    s32 pos[3];
    u8 m[0x20];
    u32 ax, az;
    s32 dx = ((s32 *)who)[0] - RenderCameraPosition[0] + *(s16 *)((u8 *)rec + 0x18);
    s32 dz;
    s32 dy;

    ax = dx < 0 ? -dx : dx;
    pos[0] = dx;
    if (!(ax < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0] + *(s16 *)((u8 *)rec + 0x1C);
    az = dz < 0 ? -dz : dz;
    pos[2] = dz;
    if (!(az < 0x4000)) {
        return;
    }
    dy = ((s32 *)who)[1] - RenderCameraPositionY[0] + *(s16 *)((u8 *)rec + 0x1A);
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0 || (az < 0x400 && ax < 0x400)) {
        BuildRotationMatrix(who + 0x10, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* The same without offsets, drawn only in front of the camera, and the turn is built from the angles at 0x12 (around
 * y) and 0x10 (around x) separately. */
// 0x80039ED4
void DrawEffectModelNoOffset(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    s16 r[3];
    s32 dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    s32 dz;
    s32 dy;

    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    dy = ((s32 *)who)[1] - RenderCameraPositionY[0];
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        r[0] = 0;
        r[2] = 0;
        r[1] = *(u16 *)(who + 0x12);
        BuildRotationMatrix(r, m1);
        r[1] = 0;
        r[2] = 0;
        r[0] = *(u16 *)(who + 0x10);
        BuildRotationMatrix(r, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Draws a moving shape of the effect table (a list of points, see PlaceShapePoints): when the object is within 0x4000
 * of the camera in x and z and in front of it, builds the matrix from the object's angles (and the effect's own
 * angles at +0xAE when it has some), renders the shape, places its points and, unless the effect says otherwise,
 * draws its shadow (DrawObjectShadow). */
// 0x8003A088
void DrawMovingShapeEffect(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u32 *shape = (u32 *)rec->w14;
    u32 *model = rec->model;
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    u8 *rot;
    int shadow = 1;
    s32 dx, dz;

    if (rec->w20 == 0) {
        shadow = GetPlayerWord() != 0;
    }
    if (shape == NULL || *(u16 *)((u8 *)shape + 2) == 0xFFFF) {
        return;
    }
    dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = ((s32 *)who)[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        u8 *rotm = m1;

        BuildRotationMatrix(who + 0x10, m1);
        if (rec->w20 != 0) {
            BuildRotationMatrix((u8 *)rec->w20 + 0xAE, m2);
            MulMatrix2(m1, m2);
            rotm = m2;
        }
        SetRotMatrix(rotm);
        PushMatrix();
        MulMatrix2(DefaultCameraMatrix, rotm);
        TransMatrix(m1, view);
        SetRotMatrix(rotm);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = (u32)shape + 0x20;
        ((u32 *)req)[0x2C / 4] = (u32)shape + 0x5E8;
        ((u32 *)req)[0x48 / 4] |= 0x40;
        RenderPolyCommands(req);
        PopMatrix();
        PlaceShapePoints((const s32 *)who, (u8 *)shape, (u8 *)model);
        PrimitiveBufferCursor = req->v34;
        PrimitiveCount = req->s3E;
        if ((u16)shadow == 1) {
            DrawObjectShadow(who, shape);
        }
        req->v34 = PrimitiveBufferCursor;
        req->s3E = PrimitiveCount;
        (void)rot;
    }
    PopMatrix();
}

/* Draws a rotating part of the effect: like DrawEffectModel (position offsets 0x18..0x1C), but the turn is built
 * from the angles at 0x38..0x3C of the shape word 0x20 (the first one negated), and the vertical frame count
 * (halfword 0x40 of the request) comes from the shape's byte 0xDC halved. */
// 0x8003A2E8
void DrawRotatingPartEffect(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u8 *shape = (u8 *)rec->w20;
    s32 p[3];
    s32 pos[3];
    s32 view[4];
    s16 ang[3];
    u8 m1[0x20], m2[0x20];
    s32 dx, dz;

    p[0] = ((s32 *)who)[0];
    p[1] = ((s32 *)who)[1];
    p[2] = ((s32 *)who)[2];
    p[0] += *(s16 *)((u8 *)rec + 0x18);
    p[1] += *(s16 *)((u8 *)rec + 0x1A);
    p[2] += *(s16 *)((u8 *)rec + 0x1C);
    dx = p[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = p[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = p[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    ang[0] = -*(u16 *)(shape + 0x38) & 0xFFF;
    ang[1] = *(u16 *)(shape + 0x3A);
    ang[2] = *(u16 *)(shape + 0x3C);
    if (view[2] > 0) {
        BuildRotationMatrix(who + 0x10, m1);
        BuildRotationMatrix(ang, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        ((u32 *)req)[0x28 / 4] = rec->wC;
        ((u32 *)req)[0x2C / 4] = rec->w10;
        *(s16 *)((u8 *)req + 0x40) = (s8)shape[0xDC] >> 1;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Draws the 0x38 points of a shape as a polygon list: packs the (x, y) and z halfwords of its 8 byte entries at
 * 0x38 into the two arrays at +0x508 and +0x5E8 and hands them to the renderer with a shift (halfword 0x3C of
 * the request) of -0xE8 when the angle to D_8006A0AA is within 0x400, else 0. */
// 0x8003A4F4
void DrawShapePolygons(RenderReq *req, SpawnRec *rec)
{
    u8 *who = rec->who;
    u8 *shape = (u8 *)rec->w20;
    s32 pos[3];
    s32 view[4];
    u8 m[0x20];
    s32 dx, dz;
    int d;

    ((u32 *)req)[0x48 / 4] = 0xFFFF0440;
    req->f18 = (u32)(shape + 0x38);
    ((u32 *)req)[0x30 / 4] = (u32)(shape + 0x1F8);
    dx = ((s32 *)who)[0] - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = ((s32 *)who)[2] - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = ((s32 *)who)[1] - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        u16 *xy;
        u16 *z;
        u8 *src;
        int i;

        BuildRotationMatrix(who + 0x10, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        d = (s16)GetAngleDifference(GetObjectFacingAngle(shape), D_8006A0AA);
        if ((d < 0 ? -d : d) < 0x400) {
            *(s16 *)((u8 *)req + 0x3C) = -0xE8;
        } else {
            *(s16 *)((u8 *)req + 0x3C) = 0;
        }
        xy = (u16 *)(shape + 0x508);
        z = (u16 *)(shape + 0x5E8);
        ((u32 *)req)[0x28 / 4] = (u32)xy;
        ((u32 *)req)[0x2C / 4] = (u32)z;
        src = shape;
        for (i = 0; i < 0x38; i++) {
            *xy++ = *(u16 *)(src + 0x38);
            *xy++ = *(u16 *)(src + 0x3A);
            *z++ = *(u16 *)(src + 0x3C);
            src += 8;
        }
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Entry of model number `id` in the model list. */
// 0x8003A704
struct ModelEntry *GetModelEntry(int id)
{
    return ModelEntryTable[0][ModelList[0].slots[(u16)id]];
}
