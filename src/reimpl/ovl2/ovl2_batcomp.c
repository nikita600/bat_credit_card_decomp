/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls */
/* OVERLAY2.OVL 0x800C007C-0x800C0530: drawing of a 2D picture made of textured quads (used by the info screens). */
#include "ovl2.h"

// 0x800C007C
/* Draws the model `id` as a flat picture at the screen position (x, y): every 12 byte record of the model is one textured
 * quad (4 vertex indices, a texture record index, bit 7 of byte 0xA = last record, bit 0 of byte 0xB = skip, bit 1 = mirror
 * the texture horizontally). Vertices are scaled by 1/16 and offset by the model bounds; the quads are linked into the
 * ordering table by depth. The table pointer CurrentOrderingTable is moved on by `depth` * 32 words while the picture is drawn
 * (the old value is kept in SavedOrderingTable and restored at the end), which also gives the lower bound of the slots. */
void DrawModelAsPicture(int id, int x, int y, int depth)
{
    ModelEntry *e = GetModelEntry((u16)id);
    u8 *rec;
    u8 *tab;
    s16 sx[4];
    s16 sy[4];
    s16 c[4][3];
    int j;

    if (e == 0) {
        return;
    }
    rec = (u8 *)e->data;
    tab = (u8 *)e->unk;
    if (tab == 0) {
        return;
    }
    if (SavedOrderingTable != 0) {
        CORE_FAIL(D_8008F518, 0x2C6);
    }
    SavedOrderingTable = CurrentOrderingTable;
    CurrentOrderingTable += (u16)depth << 7;
    do {
        int last = rec[0xA] >> 7;

        if (!(rec[0xB] & 1)) {
            PolyFT4 *p;
            u8 *t;
            u32 *ot;
            int k;

            for (k = 0; k < 4; k++) {
                s16 idx = *(s16 *)(rec + k * 2);

                c[3 - k][0] = ((u16 *)e->verts)[idx * 2];
                c[3 - k][1] = ((u16 *)e->verts)[idx * 2 + 1];
                c[3 - k][2] = ((u16 *)e->arr5)[idx];
            }
            for (j = 0; j < 4; j++) {
                sx[j] = x + (c[j][0] + e->bound[3]) / 16;
                sy[j] = y + (-(c[j][1] + e->bound[4])) / 16;
            }
            PRIM_TAKE(p, PolyFT4);
            t = tab + *(u16 *)(rec + 8) * 16;
            *(u32 *)&p->u0 = *(u32 *)(t + 0);
            *(u32 *)&p->u2 = *(u16 *)(t + 8);
            *(u32 *)&p->u1 = *(u32 *)(t + 4);
            *(u32 *)&p->u3 = *(u16 *)(t + 0xC);
            if (rec[0xB] & 2) {
                u8 a = p->u1;
                u8 b = p->u0;

                p->u0 = a;
                p->u1 = b;
                if (b != 0) {
                    p->u1 = b - 1;
                }
                a = p->u3;
                b = p->u2;
                p->u2 = a;
                p->u3 = b;
                if (b != 0) {
                    p->u3 = b - 1;
                }
            }
            p->x0 = sx[0];
            p->y0 = sy[0];
            p->x1 = sx[1];
            p->y1 = sy[1];
            p->x2 = sx[3];
            p->y2 = sy[3];
            p->x3 = sx[2];
            p->y3 = sy[2];
            p->r = 0x80;
            p->g = 0x80;
            p->b = 0x80;
            p->len = 9;
            p->code = 0x2C;
            ot = (u32 *)CurrentOrderingTable - c[0][2] / 8;
            if ((u32)ot < SavedOrderingTable) {
                ot = (u32 *)SavedOrderingTable;
            }
            *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);
            *ot = (*ot & 0xFF000000) | ((u32)p & 0xFFFFFF);
        }
        rec += 0xC;
        if (last) {
            break;
        }
    } while (1);
    CurrentOrderingTable = SavedOrderingTable;
    SavedOrderingTable = 0;
}
