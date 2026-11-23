/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* MAIN 0x80025AD4-0x80026DAC: hypothetical source file core/RayCone.c (likely; extent and name are ours) */

#include "game.h"
#include "core/RayCone.h"
#include "core/maths.h"
#include "core/render.h"
#include "core/debug.h"

/* 32-bit multiply that wraps like the CPU does. */
#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))

#define WAVE(angle) ((int)SineTable[(angle) & 0xFFF])     /* sine of a 12-bit angle, 12-bit fixed point */

/* The tiles of a cell are 32 x 32 words: bit 31 = already seen, bits 4..16 = model to draw (0x1FFF = none),
 * bits 0..3 = walls (1 = -z, 2 = +x, 4 = +z, 8 = -x). */
#define TILE_SEEN 0x80000000

#define NO_MODEL 0x1FFF

/* Marks a tile as seen and the first time adds its model to the list of the cell. Returns the wall bits. */
static u32 ray_visit(RayCell *cell, u32 *tile)
{
    u32 w = *tile;

    if (!(w & TILE_SEEN)) {
        u32 model;

        w |= TILE_SEEN;
        *tile = w;
        model = (w >> 4) & NO_MODEL;
        if (model != NO_MODEL) {
            *P32_POSTINC(cell->listEnd) = model;
        }
    }
    return w & 0xF;
}

/* 0x80025AD4 */
u32 *ZeroWord(u32 *p)
{
    *p = 0;
    return p;
}

// 0x80025AE0
void EmptyRayConeFunc(void)
{
}

// 0x80025AE8
/* Whether the tile at a point has been seen in the current pass (0 for points outside the 3x3 cells). */
u32 WasTileSeen(Vec3 *p)
{
    s32 x = p->x;
    s32 z = p->z;
    int idx = (s16)((x >> 15) + ((z >> 15) << 7));
    int row = idx / 128;
    u32 rowOff = (u16)(row - MiddleCellRow + 1);     /* 0..2 for the three rows around the middle one */
    u32 colOff;
    RayCell *cell;

    if (rowOff >= 3) {
        return 0;
    }
    colOff = (u16)(idx - (row << 7) - MiddleCellColumn + 1);
    if (colOff >= 3) {
        return 0;
    }
    cell = &MapCells[3 * rowOff + colOff];
    if (cell->visible == 0) {
        return 0;
    }
    return ((u32 *)(uptr)(u32)cell->cellWords)[((x >> 10) & 0x1F) | ((z >> 5) & 0x3E0)] >> 31;
}

/* 0x80025BC8 */
u16 WasTileSeenThunk(Vec3 *p)
{
    return WasTileSeen(p);
}

// 0x80025BE8
/* Clears the "seen" bit of all tiles in the covered part of every visible cell. */
void ClearSeenTiles(void)
{
    int i;

    for (i = 0; i < 9; i++) {
        RayCell *cell = &MapCells[i];
        u32 *row;
        int rows;
        int cols;

        if (cell->present != 1 || cell->visible != 1) {
            continue;
        }
        row = (u32 *)(uptr)(u32)cell->cellWords + (cell->zLo << 5) + cell->xLo;
        rows = (s16)(cell->zHi - cell->zLo + 1);
        cols = (s16)(cell->xHi - cell->xLo + 1);
        if (rows <= 0) {
            continue;
        }
        do {
            if (cols > 0) {
                int c = cols;
                u32 *t = row;

                do {
                    *t++ &= ~TILE_SEEN;
                } while ((s16)--c > 0);
            }
            row += 32;
            rows--;
        } while ((s16)rows > 0);
    }
}

// 0x80025CCC
/* Walks a ray from `pos` in direction `angle` over the 32 x 32 tiles of the cells (1024 units each),
 * `len` units long (scaled by the major axis), and adds the model of every tile it crosses to the list of
 * the cell it is in. Stops at a wall or when the next cell is not present. */
void WalkRay(int angle, Vec3 *pos, int len)
{
    int sinA = WAVE(angle);
    int cosA = WAVE((s16)angle + 0x400);
    int zMajor = (sinA < 0 ? -sinA : sinA) < (cosA < 0 ? -cosA : cosA);
    int mj;
    int mn;
    int a;
    int b;
    int absA;
    int steps;
    int dist;
    int step;
    int slope;
    int majFlag;
    int minFlag;
    int majCell;
    int minCell;
    int majI;
    int minI;
    int prev;
    int x;
    int z;
    RayCell *cell;
    u32 *tiles;
    u32 w;
    u32 model;

    if (zMajor) {
        mj = pos->z;
        mn = pos->x;
        a = cosA;
        b = sinA;
    } else {
        mj = pos->x;
        mn = pos->z;
        a = sinA;
        b = cosA;
    }
    absA = a < 0 ? -a : a;
    steps = (s16)((MUL(len, absA) >> 12) - 1);

    if (a >= 0) {
        dist = ~mj & 0x3FF;
        step = 1;
        mj |= 0x3FF;
        majFlag = zMajor ? 4 : 2;
        majCell = zMajor ? 3 : 1;
        slope = a == 0 ? 0 : (b << 10) / a;
    } else {
        dist = mj & 0x3FF;
        step = -1;
        mj &= ~0x3FF;
        majFlag = zMajor ? 1 : 8;
        majCell = zMajor ? -3 : -1;
        slope = -(b << 10) / a;
    }
    mn += MUL(slope, dist) >> 10;
    if (slope >= 0) {
        minFlag = zMajor ? 2 : 4;
        minCell = zMajor ? 1 : 3;
    } else {
        minFlag = zMajor ? 8 : 1;
        minCell = zMajor ? -1 : -3;
    }

    x = zMajor ? mn : mj;
    z = zMajor ? mj : mn;
    cell = &MapCells[4 + (x >> 15) + 3 * (z >> 15)];
    if (cell->present == 0) {
        return;
    }
    tiles = (u32 *)(uptr)(u32)cell->cellWords;
    majI = ((zMajor ? z : x) >> 10) & 0x1F;
    minI = ((zMajor ? x : z) >> 10) & 0x1F;

#define TILE_AT() (zMajor ? (majI << 5) + minI : (minI << 5) + majI)
    if (steps > 0) {
        do {
            if (ray_visit(cell, &tiles[TILE_AT()]) & majFlag) {
                return;
            }
            majI += step;
            prev = mn;
            if (majI & 0x20) {
                RayCell *next = cell + majCell;

                if (next->present == 0) {
                    return;
                }
                cell = next;
                tiles = (u32 *)(uptr)(u32)cell->cellWords;
                majI &= 0x1F;
            }
            mn += slope;
            if ((mn ^ prev) & 0x400) {
                if (ray_visit(cell, &tiles[TILE_AT()]) & minFlag) {
                    return;
                }
                if ((mn ^ prev) & 0x8000) {
                    RayCell *next = cell + minCell;

                    if (next->present == 0) {
                        return;
                    }
                    cell = next;
                    tiles = (u32 *)(uptr)(u32)cell->cellWords;
                }
                minI = (mn >> 10) & 0x1F;
            }
        } while (--steps > 0);
    }

    /* the tile where the ray ends: only marked, walls do not matter */
    w = tiles[TILE_AT()];
    if ((s32)w < 0) {
        return;
    }
    tiles[TILE_AT()] = w | TILE_SEEN;
    model = (w >> 4) & NO_MODEL;
    if (model != NO_MODEL) {
        *P32_POSTINC(cell->listEnd) = model;
    }
#undef TILE_AT
}

// 0x8002634C
/* Works out which of the 3x3 map cells around the camera can be seen and draws their objects.
 * The view cone (the camera's angle +- half of the view angle, out to a distance) gives 7 points; their
 * bounding box tells which cells the four corners fall into and which part (in 1/32ths) of each cell is
 * covered. Rays along the angle table (WalkRay) fill the cells' model lists, then every visible cell
 * is transformed and its models are handed to the renderer. */
void DrawVisibleCells(void)
{
    Vec3 pos;
    Vec3 v;
    u8 matrix[0x20];
    RenderReq req = {0};
    s32 x[7];
    s32 z[7];
    s32 minX;
    s32 maxX;
    s32 minZ;
    s32 maxZ;
    int yaw;
    int fov;
    int range;
    int bx;
    int bz;
    int sinP;
    int cosP;
    int sinM;
    int cosM;
    int sinY;
    int cosY;
    int i;
    int j;
    int angA;
    int angB;
    s32 dist;
    const u16 *tab;
    u8 *buf;

    for (i = 7; i >= 0; i--) {
        WorldObjects[i].visible = 0;
    }

    pos.x = CameraPosition[0];
    pos.y = CameraPosition[1];
    (pos.z = CameraPosition[2]);
    yaw = (u16)CameraRotation[1];
    fov = HalfViewAngle;
    range = RayLengthScale;
    dist = ViewDistance;

    /* sideways offset of the near edge: 1/6 unit to the left and right of the camera */
    bx = WAVE((s16)yaw - 0x400) * 682 / 4096;
    bz = WAVE(yaw) * 682 / 4096;

    sinP = WAVE((s16)yaw + fov);
    cosP = WAVE((s16)yaw + fov + 0x400);
    sinM = WAVE((s16)yaw - fov);
    cosM = WAVE((s16)yaw - fov + 0x400);
    sinY = WAVE(yaw);
    cosY = WAVE(yaw + 0x400);

    /* the points of the view cone */
    x[0] = pos.x - bx;
    z[0] = pos.z - bz;
    x[1] = x[0] + (MUL(range, sinP << 10) >> 12);
    z[1] = z[0] + (MUL(range, cosP << 10) >> 12);
    x[2] = pos.x + (MUL(dist, sinP) >> 12);
    z[2] = pos.z + (MUL(dist, cosP) >> 12);
    x[3] = pos.x + (MUL(dist, sinY) >> 12);
    z[3] = pos.z + (MUL(dist, cosY) >> 12);
    x[4] = pos.x + (MUL(dist, sinM) >> 12);
    z[4] = pos.z + (MUL(dist, cosM) >> 12);
    x[6] = pos.x + bx;
    z[6] = pos.z + bz;
    x[5] = x[6] + (MUL(range, sinM << 10) >> 12);
    z[5] = z[6] + (MUL(range, cosM << 10) >> 12);

    minX = maxX = x[0];
    minZ = maxZ = z[0];
    for (i = 1; i < 7; i++) {
        if (x[i] < minX) {
            minX = x[i];
        } else if (maxX < x[i]) {
            maxX = x[i];
        }
        if (z[i] < minZ) {
            minZ = z[i];
        } else if (maxZ < z[i]) {
            maxZ = z[i];
        }
    }
    /* corners: 0 = (min, min), 1 = (max, min), 2 = (min, max), 3 = (max, max) */
    ViewBoundsX[0] = ViewBoundsX[2] = minX;
    ViewBoundsX[1] = ViewBoundsX[3] = maxX;
    ViewBoundsZ[0] = ViewBoundsZ[1] = minZ;
    ViewBoundsZ[2] = ViewBoundsZ[3] = maxZ;

    /* the cells and their objects, from the map */
    for (i = 8; i >= 0; i--) {
        RayCell *cell = &MapCells[i];
        u32 tile = ((u32 *)OverlayLoadArea)[(s16)(MapBaseIndex + cell->mapOffset)] & 0xF;

        P32_SET(cell->listStart, 0);
        P32_SET(cell->listEnd, 0);
        if (tile != 0xF) {
            P32_SET(cell->obj, &WorldObjects[tile]);
            cell->present = 1;
            (cell->cellWords = P32_RAW(P32_GET(cell->obj)->cellWords));
        } else {
            cell->present = 0;
        }
        cell->xLo = 0;
        cell->xHi = 0x1F;
        cell->zLo = 0;
        cell->zHi = 0x1F;
        cell->visible = 0;
    }

    /* the cells holding a corner get a model list and the part of them that is covered */
    buf = ModelIndexLists;
    for (j = 0; j < 4; j++) {
        s32 cx = ViewBoundsX[j];
        s32 cz = ViewBoundsZ[j];
        RayCell *cell = &MapCells[(s16)((cx >> 15) + 3 * ((s32)((u32)cz << 1) >> 16) + 4)];
        int fx;
        int fz;

        P32_SET(cell->listStart, (u16 *)buf);
        P32_SET(cell->listEnd, (u16 *)buf);
        buf += 0x800;
#ifdef PLATFORM_PC
        /* host guard: a corner cell outside the map has no object; the PS1 writes through NULL into low RAM, harmlessly */
        if (P32_GET(cell->obj) != NULL)
#endif
        P32_GET(cell->obj)->visible = 1;
        cell->visible = 1;
        fx =((cx + cell->x) >> 10) & 0x1F;
        fz = ((cz + cell->z) >> 10) & 0x1F;
        if (j & 1) {
            cell->xHi = fx;
        } else {
            cell->xLo = fx;
        }
        if (j & 2) {
            cell->zHi = fz;
        } else {
            cell->zLo = fz;
        }
    }

    /* rays along the angle table, mirrored to both sides of the view direction */
    tab = ViewAngleTable;
    angA = *tab++;
    do {
        int scale = (s16)*tab++;

        WalkRay((s16)(yaw + angA), &pos, scale);
        WalkRay((s16)(yaw - angA), &pos, scale);
        angA = *tab;
    } while ((s16)*tab++ > 0);
    angA = -angA;
    angB = (s16)(yaw + angA);
    angA = (s16)(yaw - angA);
    i = (s16)*tab;
    WalkRay(angB, &pos, i);
    WalkRay(angA, &pos, i);

    /* the two outer edges of the near side */
    v.x = pos.x - bx;
    (v.z = pos.z - bz);
    WalkRay(angB, &v, range);
    v.x = pos.x + bx;
    (v.z = pos.z + bz);
    WalkRay(angA, &v, range);

    /* camera matrix */
    req.primitive = (u8 *)(uptr)PrimitiveBufferCursor;
    req.primitiveEnd = (u8 *)(uptr)PrimitiveBufferEnd - 0xA00;
    req.primitiveCount = PrimitiveCount;
    BuildRotationMatrix(CameraRotation, DefaultCameraMatrix);
    BuildRotationMatrix(CameraRotation2, matrix);
    MulMatrix2(matrix, DefaultCameraMatrix);
    ScaleMatrix(DefaultCameraMatrix, CameraScaleVector);
    SetRotMatrix(DefaultCameraMatrix);
    req.zOffset = 0;
    req.mode = 0xFFFF0480;
    i = *(u16 *)(CameraObjects[0] + 0x88);
    req.minDepth = (i == 0x4E || i == 0x4B) ? 0 : 0x40;

    (RootCounterSamples[PROF_RENDER].last = GetRCnt(0xF2000001));
    RootCounterSamples[PROF_RENDER].total = 0;
    i = GetRCnt(0xF2000001) - RootCounterSamples[PROF_RENDER].last;
    RootCounterSamples[PROF_RENDER].total += i;
    (RootCounterSamples[PROF_RENDER].last = i);

    for (j = 0; j < 9; j++) {
        RayCell *cell = &MapCells[j];
        MapObj *obj;
        const MapUnit *unit;
        u16 *list;
        u16 *end;

        if (cell->visible != 1 || cell->present != 1) {
            continue;
        }
        obj = P32_GET(cell->obj);
        unit = P32_GET(obj->unit);
        if (unit == NULL) {
            CORE_FAIL(RayConeSourceName, 3145);
        }
        for (i = 5; i >= 0; i--) {
            req.uvPages[i] = P32_GET(unit->ctx2[i]);
        }

        v.x = obj->width256 - (pos.x + cell->x);
        v.y = -pos.y;
        (v.z = obj->height256 - (pos.z + cell->z));
        ApplyMatrixLV(DefaultCameraMatrix, &v, CameraTranslation);
        TransMatrix(DefaultCameraMatrix, CameraTranslation);
        SetTransMatrix(DefaultCameraMatrix);

        req.vertices = P32_GET(obj->vertices);
        req.heights = P32_GET(obj->heights);
        req.colors = (u8 *)obj->lightCol;
        req.textures = P32_GET(obj->anims);
        req.colorIndices = P32_GET(obj->colQuads);
        list = P32_GET(cell->listStart);
        end = P32_GET(cell->listEnd);
        if (list < end) {
            u8 *models = P32_GET(obj->models);

            do {
                req.commands = models + 12 * (s16)*list++;
                (RootCounterSamples[PROF_RENDER].last = GetRCnt(0xF2000001));
                RenderPolyCommands(&req);
                i = GetRCnt(0xF2000001) - RootCounterSamples[PROF_RENDER].last;
                RootCounterSamples[PROF_RENDER].total += i;
                (RootCounterSamples[PROF_RENDER].last = i);
            } while (list < end);
        }
    }

    PrimitiveBufferCursor = (u32)(uptr)req.primitive;
    PrimitiveCount = req.primitiveCount;
}
