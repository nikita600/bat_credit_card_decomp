/* source/core/RayCone.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* 32-bit multiply that wraps like the CPU does. */
#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))
#define WAVE(angle) ((int)D_80062C50[(angle) & 0xFFF])     /* sine of a 12-bit angle, 12-bit fixed point */

/* Works out which of the 3x3 map cells around the camera can be seen and draws their objects.
 * The view cone (the camera's angle +- half of the view angle, out to a distance) gives 7 points; their
 * bounding box tells which cells the four corners fall into and which part (in 1/32ths) of each cell is
 * covered. Rays along the angle table (func_80025CCC) fill the cells' model lists, then every visible cell
 * is transformed and its models are handed to the renderer. */
// 0x8002634C
void func_8002634C(void)
{
    Vec3 pos, v;
    u8 matrix[0x20];
    RenderReq req;
    s32 x[7], z[7];
    s32 minX, maxX, minZ, maxZ;
    int yaw, fov, range, bx, bz, sinP, cosP, sinM, cosM, sinY, cosY, i, j, angA, angB;
    s32 dist;
    const u16 *tab;
    u8 *buf;

    for (i = 7; i >= 0; i--) {
        D_800791D8[i].visible = 0;
    }

    pos.x = D_8006A0B0[0];
    pos.y = D_8006A0B0[1];
    pos.z = D_8006A0B0[2];
    yaw = (u16)D_8006A0A8[1];
    fov = D_8006A028;
    range = D_8006A01C;
    dist = D_8006A02C;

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
    D_8006A1D0[0] = D_8006A1D0[2] = minX;
    D_8006A1D0[1] = D_8006A1D0[3] = maxX;
    D_8006A1E0[0] = D_8006A1E0[1] = minZ;
    D_8006A1E0[2] = D_8006A1E0[3] = maxZ;

    /* the cells and their objects, from the map */
    for (i = 8; i >= 0; i--) {
        RayCell *cell = &D_800619F8[i];
        u32 tile = ((u32 *)D_80010000)[(s16)(D_8006A01E + cell->mapOffset)] & 0xF;

        cell->listStart = 0;
        cell->listEnd = 0;
        if (tile != 0xF) {
            cell->obj = &D_800791D8[tile];
            cell->present = 1;
            cell->f14 = cell->obj->f230;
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
    buf = D_80069D5C;
    for (j = 0; j < 4; j++) {
        s32 cx = D_8006A1D0[j];
        s32 cz = D_8006A1E0[j];
        RayCell *cell = &D_800619F8[(s16)((cx >> 15) + 3 * ((s32)((u32)cz << 1) >> 16) + 4)];
        int fx, fz;

        cell->listStart = (u16 *)buf;
        cell->listEnd = (u16 *)buf;
        buf += 0x800;
        cell->obj->visible = 1;
        cell->visible = 1;
        fx = ((cx + cell->x) >> 10) & 0x1F;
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
    tab = D_8006A018;
    angA = *tab++;
    do {
        int scale = (s16)*tab++;

        func_80025CCC((s16)(yaw + angA), &pos, scale);
        func_80025CCC((s16)(yaw - angA), &pos, scale);
        angA = *tab;
    } while ((s16)*tab++ > 0);
    angA = -angA;
    angB = (s16)(yaw + angA);
    angA = (s16)(yaw - angA);
    i = (s16)*tab;
    func_80025CCC(angB, &pos, i);
    func_80025CCC(angA, &pos, i);

    /* the two outer edges of the near side */
    v.x = pos.x - bx;
    v.z = pos.z - bz;
    func_80025CCC(angB, &v, range);
    v.x = pos.x + bx;
    v.z = pos.z + bz;
    func_80025CCC(angA, &v, range);

    /* camera matrix */
    req.v34 = D_8006A098;
    req.v38 = D_8006A09C - 0xA00;
    req.s3E = D_80069FC8;
    func_8002E494(D_8006A0A8, D_800721F8);
    func_8002E494(D_8006A0B8, matrix);
    MulMatrix2(matrix, D_800721F8);
    ScaleMatrix(D_800721F8, D_80061B60);
    SetRotMatrix(D_800721F8);
    req.s3C = 0;
    req.f48 = 0xFFFF0480;
    i = *(u16 *)(D_800D2AD4[0] + 0x88);
    req.s44 = (i == 0x4E || i == 0x4B) ? 0 : 0x40;

    D_80084020[0] = GetRCnt(0xF2000001);
    D_80084024[0] = 0;
    i = GetRCnt(0xF2000001) - D_80084020[0];
    D_80084024[0] += i;
    D_80084020[0] = i;

    for (j = 0; j < 9; j++) {
        RayCell *cell = &D_800619F8[j];
        RayObj *obj;
        u16 *list, *end;

        if (cell->visible != 1 || cell->present != 1) {
            continue;
        }
        obj = cell->obj;
        if (obj->params == 0) {
            CORE_FAIL(D_80022A70, 3145);
        }
        for (i = 5; i >= 0; i--) {
            req.params[i] = obj->params[10 + i];
        }

        v.x = obj->posX - (pos.x + cell->x);
        v.y = -pos.y;
        v.z = obj->posZ - (pos.z + cell->z);
        ApplyMatrixLV(D_800721F8, &v, D_80072218);
        TransMatrix(D_800721F8, D_80072218);
        SetTransMatrix(D_800721F8);

        req.f23C = obj->f23C;
        req.f240 = obj->f240;
        req.data = obj->data;
        req.f660 = obj->f660;
        req.f668 = obj->f668;
        list = cell->listStart;
        end = cell->listEnd;
        if (list < end) {
            u8 *models = obj->models;

            do {
                req.model = models + 12 * (s16)*list++;
                D_80083FC8[0x16] = GetRCnt(0xF2000001);
                Core_Render(&req);
                i = GetRCnt(0xF2000001) - D_80083FC8[0x16];
                D_80083FC8[0x17] += i;
                D_80083FC8[0x16] = i;
            } while (list < end);
        }
    }

    D_8006A098 = req.v34;
    D_80069FC8 = req.s3E;
}
