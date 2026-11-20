/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-delete-null-pointer-checks -fno-ipa-icf -fno-tree-switch-conversion -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003971C-0x8003A734: hypothetical source file core/effects.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "objstate.h"
#include "core/effects.h"
#include "core/RayCone.h"
#include "core/ilist.h"
#include "core/maths.h"
#include "core/render.h"

int ApproxDistance2D(int dx, int dz);

GVAR(u32, RenderCameraPosition, []); GVAR(u32, RenderCameraPositionZ, []); /* position of the player */

GVAR(u8, ModelListIds, []); GVAR(u8, ModelListSlots, []);

GVAR(u16, ModelGeneration); GVAR(u16, RunningEffectCount);

s16 GetAngleDifference(int from, int to);

GVAR(SpawnRec, RunningEffects, []);

GVAR(u32, RenderCameraPositionY, []);                                    /* camera position (x = RenderCameraPosition, y, z = RenderCameraPositionZ) */

u16 GetPlayerWord(void);                                     /* overlay function, TODO: name */

GVAR(s16, CameraAngle);

u8 *BlendGlobalLights(const u8 *src, u32 n);                     /* overlay function, TODO: name */

GVAR(u8, GlobalLightSettings, []); GVAR(u8, LightColourTable, []);

/* Stores `*arg` as entry `id` if that entry is still empty; returns 1 when it did. */

int IsRecordIndexInRange(void *host, void *obj, int index, const void *table);

int LoadCellNeighbourContexts(void *slot);   /* file slot callback, core_map.c */

int BindUnitWindowContexts(void *slot);   /* file slot callback, core_map.c */

// 0x8003971C
u32 AddModelListEntry(IList *list, int id, int arg)
{
    void **entry = &P32_GET(list->entries)[(u16)id];

    if (*entry != NULL) {
        return 0;
    }
    *entry = *(void **)(uptr)(u32)arg;
    return 1;
}

/* Clears entry `id` of the entry pointers of a model list (the free callback of ReleaseIdListEntry). */
// 0x80039750
void ClearModelListEntry(IList *list, int id)
{
    P32_GET(list->entries)[(u16)id] = NULL;
}

// 0x80039768
void InitEffectTable(void)
{
    ModelGeneration = 0;
    RunningEffectCount = 0;
    P32_SET(ModelEntryPool, NULL);
    InitIdList(ModelList, 0x260, 0xAF, ModelListIds, (void **)ModelListSlots, (IListInitFn)ClearModelListEntry);
}

// 0x800397C0
void SetModelPool(struct ModelEntry *pool)
{
    P32_SET(ModelEntryPool, pool);
}

/* Starts the effect with the model `kind` for the object `who`: finds the model, checks that it has a record
 * and that the table is not full, takes the cost from the object (a halfword of its word 0x2C in areas 2 and 9,
 * WasTileSeenThunk otherwise; nothing without cost) and fills the next table entry. Returns it, or NULL. */
// 0x800397CC
SpawnRec *StartEffect(void *who_, int kind)
{
    Actor *who = (Actor *)who_;
    ModelEntry *model = ModelEntryTable[0][P32_GET(ModelList[0].slots)[(u16)kind]];
    u16 cost;
    u16 n;
    SpawnRec *r;

    if (model == NULL) {
        return NULL;
    }
    if (P32_GET(model->data) == NULL) {
        return NULL;
    }
    if (RunningEffectCount >= 0x28) {
        return NULL;
    }
    if (CurrentLevelNumber[0] == 2 || CurrentLevelNumber[0] == 9) {
        MapObj *w = P32_GET(who->map);

        cost = w ? (u16)w->visible : 0;
    } else {
        cost = WasTileSeenThunk((Vec3 *)who);
    }
    if (cost == 0) {
        return NULL;
    }
    n = RunningEffectCount;
    r = &RunningEffects[n];
    P32_SET(r->model, model);
    P32_SET(r->who, who);
    r->wC = (u32)(uptr)P32_GET(model->verts);
    r->w10 = (u32)(uptr)P32_GET(model->arr5);
    r->w14 = 0;
    r->sub[0] = 0;
    r->sub[1] = 0;
    r->sub[2] = 0;
    (r->fn = who->rotX ? (u32)(uptr)DrawEffectModelNoOffset : (u32)(uptr)DrawEffectModel);
    r->h24 = 0;
    RunningEffectCount = n + 1;
    r->w08 = (u32)(uptr)P32_GET(model->unk);
    r->h26 = model->link;
    return r;
}

/* Places the (up to 12) rotated points of the shape `rec` around the position `pos`: each point is a vertex of
 * the object (x, y at 0x20 + 4*i, z at 0x5E8 + 2*i), rotated into the 16 byte slot i at 0x10F8 and moved by pos. */
// 0x8003998C
void PlaceShapePoints(const s32 *pos, MocapObj *obj, ModelEntry *rec)
{
    int n = rec->tag;
    const u16 *list = (const u16 *)P32_GET(rec->arr6);
    int i;

    if (n >= 0xD) {
        n = 0xC;
    }
    for (i = 0; i < n; i++) {
        s16 v[3];
        s32 *out = &obj->pt[i].x;

        v[0] = obj->vxy[list[i] * 2];
        v[1] = obj->vxy[list[i] * 2 + 1];
        v[2] = obj->vz[list[i]];
        ApplyRotMatrix(v, out);
        out[0] += pos[0];
        out[1] += pos[1];
        out[2] += pos[2];
    }
}

/* Draws all running effects (table RunningEffects): for each entry whose object has a world object (word 0x2C) builds
 * the render request on the stack (parameters from the entry or the world object, flags from the entry, the data
 * block from a table or the world object) and calls the entry's draw function; then empties the table and takes over
 * the primitive pool pointer and count the draw functions left in the request (req.v34 / req.s3E): the primitives they
 * built stay in the pool. (Restoring the values from before the loop made later primitives overwrite linked ones.) */
// 0x80039AB4
void DrawEffects(void)
{
    RenderReq req;
    u16 i;

    req.params[0] = 0x01010101;
    req.params[1] = 0x01010101;
    req.params[2] = 0x01010101;
    req.params[3] = 0x01010101;
    req.params[4] = 0x01010101;
    P32_SET(req.data, LightColourTable);
    req.s44 = 8;
    req.v34 = PrimitiveBufferCursor;
    req.v38 = PrimitiveBufferEnd - 0xA00;
    req.s3E = PrimitiveCount;
    for (i = 0; i < RunningEffectCount; i++) {
        SpawnRec *rec = &RunningEffects[i];
        MapObj *obj = P32_GET(P32_GET(rec->who)->map);
        u32 a0;
        u16 h24;
        const TileRec *a2;

        if (obj == NULL) {
            continue;
        }
        if (rec->w08 != 0) {
            req.params[0] = rec->w08;
        } else {
            u16 k;

            for (k = 0; k < 6; k++) {
                req.params[k] = (u32)(uptr)P32_GET(P32_GET(obj->unit)->ctx2[k]);
            }
        }
        h24 = rec->h24;
        a2 = (const TileRec *)P32_GET(P32_GET(rec->who)->tile);
        a0 = (u32)rec->h26 << 16;
        a0 |= (h24 & 0x8000) ? 0xC00 : 0x400;
        req.mode = a0;
        if (!(P32_GET(rec->model)->flags & 0x40)) {
            req.mode = a0 | 0x40;
        }
        if ((h24 & 0x7FFF) != 0) {
            P32_SET(req.data, BlendGlobalLights(GlobalLightSettings + ((h24 >> 11) & 0xC), h24 & 0x3FFF));
        } else if (a2 != NULL) {
            P32_SET(req.data, BlendGlobalLights(obj->lightCol[a2->b6], 0xC00));
        } else {
            P32_SET(req.data, LightColourTable);
        }
        req.s3C = 0;
        req.s40 = 0;
        (req.anims = (u32)(uptr)P32_GET(obj->anims));
        (req.colQuads = (u32)(uptr)P32_GET(obj->colQuads));
        P32_SET(req.model, (u8 *)P32_GET(P32_GET(rec->model)->data));
        ((void (*)(RenderReq *, SpawnRec *))(uptr)(u32)rec->fn)(&req, rec);
    }
    RunningEffectCount = 0;
    PrimitiveBufferCursor = req.v34;
    PrimitiveCount = req.s3E;
}

/* Draws the effect of a table entry as a model at the position of its object, shifted by the entry's offsets
 * (halfwords 0x18..0x1C), when it lies within 0x4000 of the camera in x and z and in front of it (or within
 * 0x400 of it); the model is turned like the object (matrix from the object's angles at 0x10). */
// 0x80039D64
void DrawEffectModel(RenderReq *req, SpawnRec *rec)
{
    Actor *who = P32_GET(rec->who);
    s32 view[4];
    s32 pos[3];
    u8 m[0x20];
    u32 ax, az;
    s32 dx = who->x - RenderCameraPosition[0] + (s16)rec->sub[0];
    s32 dz;
    s32 dy;

    ax = dx < 0 ? -dx : dx;
    pos[0] = dx;
    if (!(ax < 0x4000)) {
        return;
    }
    dz = who->z - RenderCameraPositionZ[0] + (s16)rec->sub[2];
    az = dz < 0 ? -dz : dz;
    pos[2] = dz;
    if (!(az < 0x4000)) {
        return;
    }
    dy = who->y - RenderCameraPositionY[0] + (s16)rec->sub[1];
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0 || (az < 0x400 && ax < 0x400)) {
        BuildRotationMatrix(&who->rotX, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        req->vxy = rec->wC;
        req->vz = rec->w10;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* The same without offsets, drawn only in front of the camera, and the turn is built from the angles at 0x12 (around
 * y) and 0x10 (around x) separately. */
// 0x80039ED4
void DrawEffectModelNoOffset(RenderReq *req, SpawnRec *rec)
{
    Actor *who = P32_GET(rec->who);
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    s16 r[3];
    s32 dx = who->x - RenderCameraPosition[0];
    s32 dz;
    s32 dy;

    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = who->z - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    dy = who->y - RenderCameraPositionY[0];
    pos[1] = dy;
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        r[0] = 0;
        r[2] = 0;
        r[1] = (u16)who->rotY;
        BuildRotationMatrix(r, m1);
        r[1] = 0;
        r[2] = 0;
        r[0] = (u16)who->rotX;
        BuildRotationMatrix(r, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        req->vxy = rec->wC;
        req->vz = rec->w10;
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
    Actor *who = P32_GET(rec->who);
    MocapObj *shape = P32_GET(rec->shape);
    ModelEntry *model = P32_GET(rec->model);
    s32 view[4];
    s32 pos[3];
    u8 m1[0x20], m2[0x20];
    u8 *rot;
    int shadow = 1;
    s32 dx, dz;

    if (rec->w20 == 0) {
        shadow = GetPlayerWord() != 0;
    }
    if (shape == NULL || shape->animId == 0xFFFF) {
        return;
    }
    dx = who->x - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = who->z - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = who->y - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        u8 *rotm = m1;

        BuildRotationMatrix(&who->rotX, m1);
        if (rec->w20 != 0) {
            BuildRotationMatrix(P32_GET(rec->angled)->rot, m2);
            MulMatrix2(m1, m2);
            rotm = m2;
        }
        SetRotMatrix(rotm);
        PushMatrix();
        MulMatrix2(DefaultCameraMatrix, rotm);
        TransMatrix(m1, view);
        SetRotMatrix(rotm);
        SetTransMatrix(m1);
        req->vxy = (u32)(uptr)shape->vxy;
        req->vz = (u32)(uptr)shape->vz;
        req->mode |= 0x40;
        RenderPolyCommands(req);
        PopMatrix();
        PlaceShapePoints(&who->x, shape, model);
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
    Actor *who = P32_GET(rec->who);
    Vehicle *shape = P32_GET(rec->vehicle);
    s32 p[3];
    s32 pos[3];
    s32 view[4];
    s16 ang[3];
    u8 m1[0x20], m2[0x20];
    s32 dx, dz;

    p[0] = who->x;
    p[1] = who->y;
    p[2] = who->z;
    p[0] += (s16)rec->sub[0];
    p[1] += (s16)rec->sub[1];
    p[2] += (s16)rec->sub[2];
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
    ang[0] = -(u16)shape->pitch & 0xFFF;
    ang[1] = shape->yaw;
    ang[2] = (u16)shape->roll;
    if (view[2] > 0) {
        BuildRotationMatrix(&who->rotX, m1);
        BuildRotationMatrix(ang, m2);
        MulMatrix2(m1, m2);
        MulMatrix2(DefaultCameraMatrix, m2);
        SetRotMatrix(m2);
        TransMatrix(m1, view);
        SetTransMatrix(m1);
        req->vxy = rec->wC;
        req->vz = rec->w10;
        req->s40 = shape->bDC >> 1;
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Draws the 0x38 points of a shape as a polygon list: packs the (x, y) and z halfwords of its 8 byte entries at
 * 0x38 into the two arrays at +0x508 and +0x5E8 and hands them to the renderer with a shift (halfword 0x3C of
 * the request) of -0xE8 when the angle to CameraAngle is within 0x400, else 0. */
// 0x8003A4F4
void DrawShapePolygons(RenderReq *req, SpawnRec *rec)
{
    Actor *who = P32_GET(rec->who);
    CapeObj *shape = P32_GET(rec->cape);
    s32 pos[3];
    s32 view[4];
    u8 m[0x20];
    s32 dx, dz;
    int d;

    req->mode = 0xFFFF0440;
    req->unused18 = (u32)(uptr)shape->node;
    P32_SET(req->model, (u8 *)shape->quad);
    dx = who->x - RenderCameraPosition[0];
    pos[0] = dx;
    if (!((dx < 0 ? -dx : dx) < 0x4000)) {
        return;
    }
    dz = who->z - RenderCameraPositionZ[0];
    pos[2] = dz;
    if (!((dz < 0 ? -dz : dz) < 0x4000)) {
        return;
    }
    pos[1] = who->y - RenderCameraPositionY[0];
    PushMatrix();
    ApplyMatrixLV(DefaultCameraMatrix, (Vec3 *)pos, view);
    if (view[2] > 0) {
        s16 *xy;
        s16 *z;
        CapeNode *src;
        int i;

        BuildRotationMatrix(&who->rotX, m);
        MulMatrix2(DefaultCameraMatrix, m);
        SetRotMatrix(m);
        TransMatrix(m, view);
        SetTransMatrix(m);
        d = (s16)GetAngleDifference(GetObjectFacingAngle(shape), CameraAngle);
        if ((d < 0 ? -d : d) < 0x400) {
            req->s3C = -0xE8;
        } else {
            req->s3C = 0;
        }
        xy = shape->vxy;
        z = shape->vz;
        req->vxy = (u32)(uptr)xy;
        req->vz = (u32)(uptr)z;
        src = shape->node;
        for (i = 0; i < 0x38; i++) {
            *xy++ = src->x;
            *xy++ = src->y;
            *z++ = src->z;
            src++;
        }
        RenderPolyCommands(req);
    }
    PopMatrix();
}

/* Entry of model number `id` in the model list. */
// 0x8003A704
struct ModelEntry *GetModelEntry(int id)
{
    return ModelEntryTable[0][P32_GET(ModelList[0].slots)[(u16)id]];
}
