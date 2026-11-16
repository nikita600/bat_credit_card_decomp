/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables */
/* OVERLAY2.OVL 0x800C0530-0x800C190C: hint texts and the cursor of the info screen, the overlay-5 hooks, and the path node graph
 * (node marking, the list of graphs, the walkers over the object list). */
#include "ovl2.h"

#define OBJ_OF(slot) ((u8 *)(slot)->request)

// 0x800C0530
/* Draws the hint record `id`: the two sprite entries, then (when the record has a text) its text at the first entry's position. */
void func_800C0530(u16 id)
{
    HintRec *r;
    int i;

    r = &D_800D1BAC[id];
    for (i = 0; i < 2; i++) {
        if (r->ent[i].id != 0) {
            func_800C007C(r->ent[i].id, r->ent[i].x, r->ent[i].y, r->ent[i].w);
        }
    }
    r = &D_800D1BAC[id];
    if (r->f00 != 0) {
        func_8003D748(1, 0, 0, 0);
        Text_Draw(1, (s16)(r->ent[0].x + 0x10), (s16)(r->ent[0].y + 4), D_80071DB8[r->f00]);
    }
}

// 0x800C0640
/* Puts the cursor on the map position of the player (in half cells, minus 2): for some screen kinds from the saved position
 * D_8007C878 / D_8007C87C or the position of the actor at D_800D26F8[0]->field38, for the others from the scene position. */
void func_800C0640(int unused, MenuCursor *c)
{
    const s32 *obj = (const s32 *)D_800D26F8[0]->field38;
    u32 t = D_800D28C7[0] - 2;

    if (t < 0x1D && (t == 0 || t == 7 || t == 0x18 || t == 0x1B || t == 0x1C)) {
        u32 w = D_8007C878;

        if (w != 0 || D_8007C87C != 0) {
            c->x = (w >> 6) << 1;
            c->y = (D_8007C87C >> 6) << 1;
        } else {
            Vec3 v;

            func_80032238(1, &v);
            c->x = (v.x >> 15) << 1;
            c->y = (v.z >> 15) << 1;
        }
    } else {
        c->x = (obj[0] >> 14) | 1;
        c->y = (obj[2] >> 14) | 1;
    }
    c->x = c->x - 2;
    c->y = c->y - 2;
}

// 0x800C075C
/* Puts the cursor on the scene position (func_80032288) in half cells, minus 2; screen kinds outside the list get 1 more. */
void func_800C075C(int unused, MenuCursor *c)
{
    Vec3 v;
    u32 t;

    func_80032288(&v);
    c->x = (v.x >> 15) << 1;
    c->y = (v.z >> 15) << 1;
    t = D_800D28C7[0] - 2;
    if (!(t < 0x1D && (t == 0 || t == 7 || t == 0x18 || t == 0x1B || t == 0x1C))) {
        c->x = c->x + 1;
        c->y = c->y + 1;
    }
    c->x = c->x - 2;
    c->y = c->y - 2;
}

// 0x800C0814
/* Calls func_800321B0 with the entry picked by the cursor, unless nothing is picked (0xFF). */
void func_800C0814(int unused, MenuCursor *c)
{
    s16 v = c->sel;

    if (v != 0xFF) {
        func_800321B0((u16)v);
    }
}

// 0x800C0844
/* Opens the cursor menu: pushes the menu, sets D_800D1DCC up and, when the cursor was never placed (x == 0), places it. */
void func_800C0844(int a, u32 b)
{
    Menus_Push(a, b);
    func_8003ECA8(&D_800D1DCC);
    if (D_800D1DCC.x == 0) {
        func_800C075C(0, &D_800D1DCC);
    }
}

// 0x800C0894
/* Cursor left: moves x down by one while it is at least 9. */
void func_800C0894(int unused, MenuCursor *c)
{
    if (c->x >= 9) {
        c->x = c->x - 1;
    }
}

// 0x800C08C0
/* Cursor right: moves x up by one while it is below 0xD0. */
void func_800C08C0(int unused, MenuCursor *c)
{
    if (c->x < 0xD0) {
        c->x = c->x + 1;
    }
}

// 0x800C08EC
/* Cursor up: moves y down by one while it is at least 0x61. */
void func_800C08EC(int unused, MenuCursor *c)
{
    if (c->y >= 0x61) {
        c->y = c->y - 1;
    }
}

// 0x800C0918
/* Cursor down: moves y up by one while it is below 0xF6. */
void func_800C0918(int unused, MenuCursor *c)
{
    if (c->y < 0xF6) {
        c->y = c->y + 1;
    }
}

// 0x800C0944
/* Draws the four coordinate lines of the info screen (T / O / S / X texts around the current scene position); for the screen kinds
 * 0x1A, 0x1D and 0x1E it draws hint record 6 and calls the overlay-5 function 4 instead. */
void func_800C0944(void)
{
    u32 t = D_800D28C7[0];

    if (t == 0x1A || (t - 0x1D) < 2) {
        func_800C0530(6);
        D_800D3DC0->f10(6);
    } else {
        int s0 = (D_800D275E * 250) / 4096;
        int s1;
        char buf[0x40];

        func_800C007C(0x9F, 0, s0, 2);
        sprintf(buf, D_8008F624, D_80071EA8);
        s1 = s0 + 0xC2;
        Text_Draw(1, 0xAA, s1, buf);
        sprintf(buf, D_8008F62C, D_80071EAC);
        Text_Draw(1, 0xDC, s1, buf);
        sprintf(buf, D_8008F634, D_80071EB0);
        s0 = s0 + 0xCC;
        Text_Draw(1, 0xAA, s0, buf);
        sprintf(buf, D_8008F63C, D_80071EB4);
        Text_Draw(1, 0xDC, s0, buf);
    }
}

// 0x800C0AB8
/* Looks up the map entry under the cursor c (hit test func_800328C0 against the rectangles of the screen), stores it in c->sel and,
 * when there is one, draws its name (Level_GetDataWord) at the fixed text position of the screen kind. */
void func_800C0AB8(int a0, int a1, int a2, MenuCursor *c)
{
    u32 t = D_800D28C7[0];
    u16 id;

    if (t == 0x1A || (t - 0x1D) < 2) {
        u32 *cells = D_800D3DC0->f0C();

        id = func_800328C0((s16)(c->x - 0x16), (s16)(c->y - 0xF), (struct MapRect *)D_800D1D1E, cells);
        c->sel = id;
        if ((s16)id != 0xFF) {
            u32 w = Level_GetDataWord(id);

            Text_Draw(0xFF, D_800D1D16, D_800D1D18, (const void *)w);
        }
    } else {
        s16 rect[4];
        int v = (D_800D275E * 250) / 4096;
        int top = v + 0x28;

        rect[0] = 0x1C;
        rect[1] = top;
        rect[2] = 0x10A;
        rect[3] = (v + 0xBA < 0xF1) ? 0x92 : 0xF0 - top;
        id = func_800328C0((s16)(c->x - 0x20), (s16)(c->y - 0x11), (struct MapRect *)rect, (u32 *)D_80010000);
        c->sel = id;
        if ((s16)id != 0xFF) {
            u32 w = Level_GetDataWord(id);

            Text_Draw(1, 0x20, (D_800D275E * 250) / 4096 + 0xC8, (const void *)w);
        }
    }
}

// 0x800C0C80
/* Cursor step (probably): returns 16 * a, or 32 * a / 64 * a when pad buttons D_80082B7A / B78 (/ B76 and B74) are held and the low
 * bits of b are clear; no scaling when b < 0xFF and a < 0, or b > 0xFF00 and a > 0 (wrap-around of a counter). */
int func_800C0C80(int a, u32 b)
{
    int r = a << 4;
    u32 v = b & 0xFFFF;
    u32 neg = 0;
    u32 pos = 0;
    u16 pad;

    if (v < 0xFF) {
        neg = (u32)a >> 31;
    }
    if (v > 0xFF00) {
        pos = a > 0;
    }
    if ((neg & 0xFFFF) != 0 || (pos & 0xFFFF) != 0) {
        return r;
    }
    pad = D_80082B46[0];
    if ((D_80082B7A & pad) != 0 && (D_80082B78 & pad) != 0) {
        if ((D_80082B76 & pad) != 0 && (D_80082B74 & pad) != 0) {
            return r;
        }
        if ((b & 0x3F) == 0) {
            r = a << 6;
        }
    } else {
        if ((b & 0x1F) == 0) {
            r = a << 5;
        }
    }
    return r;
}

// 0x800C0D68
/* Starts the overlay-5 code: loads it (entry D_80062304 into the overlay area), keeps its function table in D_800D3DC0 and calls function 0
 * with the level. */
void OVERLAY5_Run(u32 level)
{
    func_80044470();
    D_800D3DC0 = (Ovl5Vtbl *)func_8002DDAC(&D_80062304, (u32)D_80010000);
    if (D_800D3DC0 != 0) {
        D_800D3DC0->run(level);
    }
}

// 0x800C0DC8
/* Shuts the overlay-5 code down: releases the entry, calls function 1 and clears bit 9 of Core_Flags. */
void OVERLAY5_Clear(void)
{
    func_80044460();
    D_80062304.buffer = 0;
    Asset_Setup(&D_80062304);
    D_800D3DC0->clear();
    Core_Flags &= ~0x200;
}

// 0x800C0E30
/* Runs overlay-5 function 2 once with the root counter timed: D_80083FF8 / D_80083FFC accumulate the elapsed counts. */
void func_800C0E30(void)
{
    Ovl5Vtbl *t;
    u32 now;

    D_80083FF8 = GetRCnt(0xF2000001);
    D_80083FFC = 0;
    func_800A2D10(1);
    t = D_800D3DC0;
    D_800D3DB0 = 0;
    t->f08();
    now = GetRCnt(0xF2000001) - D_80083FF8;
    D_80083FFC = D_80083FFC + now;
    D_80083FF8 = now;
}

// 0x800C0EC0
/* Stores the byte v in D_800D3DE4. */
void func_800C0EC0(u8 v)
{
    D_800D3DE4 = v;
}

// 0x800C0ED0
/* Maps the command code a (0x29..0x30) to a small value: 0x29 -> 4, 0x2A / 0x30 -> 6, 0x2C -> 5, 0x2D -> 7, everything else 0. */
int func_800C0ED0(u16 a)
{
    switch (a - 0x29) {
    case 0:
        return 4;
    case 1:
    case 7:
        return 6;
    case 3:
        return 5;
    case 4:
        return 7;
    default:
        return 0;
    }
}

// 0x800C0F28
/* Returns 1 for an object with flag 0x2000, else byte 0 of the 12 byte kind record of its model (byte 8 of the record at +0x34). */
int func_800C0F28(void *obj)
{
    if (FLD32(obj, 0x58) & 0x2000) {
        return 1;
    }
    return D_800D1FB8[FLD8(FLDP(obj, 0x34), 8)].b00;
}

// 0x800C0F6C
/* Returns word 4 of the 12 byte kind record of the object's model (byte 8 of the record at +0x34). */
int func_800C0F6C(void *obj)
{
    return D_800D1FB8[FLD8(FLDP(obj, 0x34), 8)].w04;
}

// 0x800C0F9C
/* Resets the graph: D_800D3DE5 = 0x20 and the mark byte of every node to 0x20. */
void func_800C0F9C(PathGraph *g)
{
    u8 i;

    D_800D3DE5 = 0x20;
    for (i = 0; i < g->count; i++) {
        g->nodes[i].b0F = 0x20;
    }
}

// 0x800C0FEC
/* Returns 1 when g is the graph of the current scene object (D_800D26F8[0]->field38 + 0x2C) or one of the registered graphs. */
u16 func_800C0FEC(const void *g)
{
    u8 i;

    if (g == FLDP((u8 *)D_800D26F8[0]->field38, 0x2C)) {
        return 1;
    }
    for (i = 0; i < D_800D3E04; i++) {
        if (D_800D3DE8[i] == g) {
            return 1;
        }
    }
    return 0;
}

// 0x800C1070
/* Registers the graph g in the list D_800D3DE8 (count D_800D3E04) when it is not in it yet. */
void func_800C1070(void *g)
{
    u8 i;

    for (i = 0; i < D_800D3E04; i++) {
        if (D_800D3DE8[i] == g) {
            return;
        }
    }
    D_800D3DE8[D_800D3E04] = g;
    D_800D3E04 = D_800D3E04 + 1;
}

// 0x800C1110
/* Rebuilds the graph list: nodes in use get their graph registered (func_800C34E4 finds it), unused ones are marked 0xFF for the
 * screen kinds 0 / 0x10 / 0x11; then every registered graph is reset with func_800C0F9C. */
void func_800C1110(PathGraph *g)
{
    PathNode *nodes = g->nodes;
    PathGraph *og;
    PathNode *on;
    u8 i;

    D_800D3E04 = 0;
    for (i = 0; i < g->count;) {
        if (nodes[i].b0E < 0xFF) {
            u32 t = D_800D28C7[0];

            if (t == 0 || (t - 0x10) < 2) {
                nodes[i].b0E = 0xFF;
            } else {
                func_800C34E4(i, g, &og, &on);
                func_800C1070(og);
                i++;
                continue;
            }
        }
        i++;
    }
    for (i = 0; i < D_800D3E04; i++) {
        func_800C0F9C(D_800D3DE8[i]);
    }
}

// 0x800C1238
/* Marks the node n with the next step number when its side bit (0x80) differs from that of mask. */
void func_800C1238(PathNode *n, u32 mask)
{
    if (((n->b0F ^ mask) & 0x80) != 0) {
        n->b0F = D_800D3DE5 + 1;
    }
}

// 0x800C126C
/* One step of the node marking: every node carrying the current step number marks its linked nodes; then the step number advances
 * and, when it runs past 0x1F, wraps with the side bit flipped (the node `start` gets that value too). */
void func_800C126C(PathGraph *g, u32 start)
{
    u8 i;
    u8 v;

    for (i = 0; i < g->count; i++) {
        PathNode *n = &g->nodes[i];

        if (n->b0F == D_800D3DE5) {
            if (n->link[0] != 0xFF) {
                func_800C1238(&g->nodes[n->link[0]], D_800D3DE5);
            }
            if (n->link[1] != 0xFF) {
                func_800C1238(&g->nodes[n->link[1]], D_800D3DE5);
            }
            if (n->link[2] != 0xFF) {
                func_800C1238(&g->nodes[n->link[2]], D_800D3DE5);
            }
            if (n->link[3] != 0xFF) {
                func_800C1238(&g->nodes[n->link[3]], D_800D3DE5);
            }
        }
    }
    v = D_800D3DE5 + 1;
    D_800D3DE5 = v;
    if ((v & 0x7F) >= 0x20) {
        v = (v & 0x80) ^ 0x80;
        D_800D3DE5 = v;
        g->nodes[(u8)start].b0F = v;
    }
}

// 0x800C13D4
/* Marks the neighbours of the nodes of the current step like func_800C126C; nodes in use of other steps that are registered with a
 * partner node in the same step are marked too. */
void func_800C13D4(PathGraph *g)
{
    u8 i;

    for (i = 0; i < g->count; i++) {
        PathNode *n = &g->nodes[i];

        if (n->b0F == D_800D3DE5) {
            if (n->link[0] != 0xFF) {
                func_800C1238(&g->nodes[n->link[0]], D_800D3DE5);
            }
            if (n->link[1] != 0xFF) {
                func_800C1238(&g->nodes[n->link[1]], D_800D3DE5);
            }
            if (n->link[2] != 0xFF) {
                func_800C1238(&g->nodes[n->link[2]], D_800D3DE5);
            }
            if (n->link[3] != 0xFF) {
                func_800C1238(&g->nodes[n->link[3]], D_800D3DE5);
            }
        } else if (n->b0E < 0xFF) {
            PathGraph *og;
            PathNode *on;

            func_800C34E4(i, g, &og, &on);
            if (func_800C0FEC(og) == 1 && (on->b0F & 0x7F) == (D_800D3DE5 & 0x7F)) {
                func_800C1238(n, D_800D3DE5);
            }
        }
    }
}

// 0x800C1548
/* Returns the step number (0..0x7F) of the node the scene object's partner stands on, or 0xFF when there is none. */
u32 func_800C1548(FileSlot *s)
{
    u8 *obj = OBJ_OF(s);
    PathGraph *g = (PathGraph *)FLDP(obj, 0x2C);

    if (func_800C0FEC(g)) {
        if (FLD16(obj, 0xAC) < 0xC9) {
            u8 i = func_800C26F0(obj);

            if (i < g->count) {
                return g->nodes[i].b0F & 0x7F;
            }
        }
    }
    return 0xFF;
}

// 0x800C15E8
/* Returns the slot stored in D_800D2108. */
FileSlot *func_800C15E8(void)
{
    return D_800D2108;
}

// 0x800C15F8
/* Returns the slot stored in D_800D2108 (second copy of func_800C15E8). */
FileSlot *func_800C15F8(void)
{
    return D_800D2108;
}

// 0x800C1608
/* Stores the slot s in D_800D2108. */
void func_800C1608(FileSlot *s)
{
    D_800D2108 = s;
}

// 0x800C1618
/* Stores p in D_800D210C. */
void func_800C1618(void *p)
{
    D_800D210C = p;
}

// 0x800C1628
/* Returns 1 when there is no slot in D_800D2108, else whether word 0x4C of its object is at least 0x600. */
int func_800C1628(void)
{
    FileSlot *s = func_800C15E8();

    if (s == 0) {
        return 1;
    }
    return *(s32 *)(OBJ_OF(s) + 0x4C) >= 0x600;
}

// 0x800C166C
/* Walks the object queue D_800D2AAC: of every slot of type 5 that passes func_800C85B4 / func_800C8604, the object (other than a)
 * closer than `limit` to a gets flag 0x20000. */
void func_800C166C(u32 limit, Actor *a)
{
    SlotQueue *q = (SlotQueue *)D_800D2AAC;
    FileSlot *s = q->head;

    q->cur = s;
    while (s != 0) {
        if ((s->flags & 0xFF00) == 0x500) {
            if ((u16)func_800C85B4(s) == 0) {
                if (func_800C8604(s) != 0) {
                    u8 *obj = OBJ_OF(s);

                    if ((u8 *)a != obj) {
                        if ((FLD32(obj, 0x58) & 0x20000) == 0) {
                            if ((u32)func_800C2D54((const Vec3 *)a, obj, 0) < limit) {
                                FLD32(obj, 0x58) |= 0x20000;
                            }
                        }
                    }
                }
            }
        }
        q = (SlotQueue *)D_800D2AAC;
        if (q->cur != 0) {
            q->cur = q->cur->next;
        }
        s = ((SlotQueue *)D_800D2AAC)->cur;
    }
}

// 0x800C1798
/* Sets the actor a up for the encounter: func_800A71E4 / func_8009AF20, marks the objects near it (func_800C166C, 0xE00) and
 * calls func_8003513C twice with 0x53. */
void func_800C1798(Actor *a)
{
    func_800A71E4();
    func_8009AF20();
    func_800C166C(0xE00, a);
    func_8003513C((const s32 *)a, 0x53);
    func_8003513C((const s32 *)a, 0x53);
}

// 0x800C17EC
/* Walks the object queue D_800D2AAC: of every slot of type 5 that passes func_800C85B4 / func_800C8604, the object that is less than
 * 0x1400 away from the actor a gets a stored in its field 0x88. */
void func_800C17EC(Actor *a)
{
    SlotQueue *q = (SlotQueue *)D_800D2AAC;
    FileSlot *s = q->head;

    q->cur = s;
    while (s != 0) {
        if ((s->flags & 0xFF00) == 0x500) {
            if ((u16)func_800C85B4(s) == 0) {
                if (func_800C8604(s) != 0) {
                    u8 *obj = OBJ_OF(s);

                    if (func_800C2D54((const Vec3 *)a, obj, 0) < 0x1400) {
                        FLDP(obj, 0x88) = a;
                    }
                }
            }
        }
        q = (SlotQueue *)D_800D2AAC;
        if (q->cur != 0) {
            q->cur = q->cur->next;
        }
        s = ((SlotQueue *)D_800D2AAC)->cur;
    }
}

// 0x800C18D8
/* Appends v to the table D_800D3E08 (at most 10 entries, count in D_800D2122). */
void func_800C18D8(u32 v)
{
    u8 n = D_800D2122;

    if (n < 10) {
        D_800D3E08[n] = v;
        D_800D2122 = n + 1;
    }
}
