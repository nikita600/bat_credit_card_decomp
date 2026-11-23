/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800C007C-0x800C1914: hypothetical source file overlay2/batcomp.c (anchored by an assert string; extent and name are ours) */

#include "ovl2.h"
#include "overlay2/batcomp.h"
#include "core/asset.h"
#include "core/font.h"
#include "core/map.h"
#include "core/objreact.h"
#include "overlay2/enemies.h"
#include "overlay2/enemyqueries.h"
#include "overlay2/gamep1.h"
#include "overlay2/mission.h"
#include "overlay2/player.h"
#include "core/debug.h"

#define OBJ_OF(slot) ((u8 *)P32_GET((slot)->request))

// 0x800C007C
/* Draws the model `id` as a flat picture at the screen position (x, y): every 12 byte record of the model is one textured
 * quad (4 vertex indices, a texture record index, bit 7 of byte 0xA = last record, bit 0 of byte 0xB = skip, bit 1 = mirror
 * the texture horizontally). Vertices are scaled by 1/16 and offset by the model bounds; the quads are linked into the
 * ordering table by depth. The table pointer CurrentOrderingTable is moved on by `depth` * 32 words while the picture is drawn
 * (the old value is kept in SavedOrderingTable and restored at the end), which also gives the lower bound of the slots. */
void DrawModelAsPicture(int id, int x, int y, int depth)
{
    ModelEntry *e = GetModelEntry((u16)id);
    const ModelFace *rec;
    TexRect *tab;
    s16 sx[4];
    s16 sy[4];
    s16 c[4][3];
    int j;

    if (e == 0) {
        return;
    }
    rec = (const ModelFace *)P32_GET(e->data);
    tab = (TexRect *)P32_GET(e->unk);
    if (tab == 0) {
        return;
    }
    if (SavedOrderingTable != 0) {
        CORE_FAIL(BatcompPictureSourceName, 0x2C6);
    }
    SavedOrderingTable = CurrentOrderingTable;
    CurrentOrderingTable += (u16)depth << 7;
    do {
        int last = rec->listFlags >> 7;

        if (!(rec->shapeFlags & 1)) {
            PolyFT4 *p;
            const TexRect *t;
            u32 *ot;
            int k;

            for (k = 0; k < 4; k++) {
                s16 idx = rec->idx[k];

                c[3 - k][0] = ((u16 *)P32_GET(e->verts))[idx * 2];
                c[3 - k][1] = ((u16 *)P32_GET(e->verts))[idx * 2 + 1];
                c[3 - k][2] = ((u16 *)P32_GET(e->arr5))[idx];
            }
            for (j = 0; j < 4; j++) {
                sx[j] = x + (c[j][0] + e->bound[3]) / 16;
                sy[j] = y + (-(c[j][1] + e->bound[4])) / 16;
            }
            PRIM_TAKE(p, PolyFT4);
            t = tab + rec->uv;
            p->u0 = t->u0;
            p->v0 = t->v0;
            p->clut = t->clut;
            p->u2 = t->u2;
            p->v2 = t->v2;
            p->pad1E = 0;
            p->u1 = t->u1;
            p->v1 = t->v1;
            p->tpage = t->tpage;
            p->u3 = t->u3;
            p->v3 = t->v3;
            p->pad26 = 0;
            if (rec->shapeFlags & 2) {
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
            ot = (u32 *)(uptr)(u32)CurrentOrderingTable - c[0][2] / 8;
            if ((u32)(uptr)ot < SavedOrderingTable) {
                ot = (u32 *)(uptr)(u32)SavedOrderingTable;
            }
            *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*ot & 0xFFFFFF);
            *ot = (*ot & 0xFF000000) | ((u32)(uptr)p & 0xFFFFFF);
        }
        rec++;
        if (last) {
            break;
        }
    } while (1);
    CurrentOrderingTable = SavedOrderingTable;
    SavedOrderingTable = 0;
}

// 0x800C0530
/* Draws the hint record `id`: the two sprite entries, then (when the record has a text) its text at the first entry's position. */
void DrawHintRecord(u16 id)
{
    HintRec *r;
    int i;

    r = &HintRecords[id];
    for (i = 0; i < 2; i++) {
        if (r->ent[i].id != 0) {
            DrawModelAsPicture(r->ent[i].id, r->ent[i].x, r->ent[i].y, r->ent[i].w);
        }
    }
    r = &HintRecords[id];
    if (r->text != 0) {
        SetFontWindowColour(1, 0, 0, 0);
        DrawText(1, (s16)(r->ent[0].x + 0x10), (s16)(r->ent[0].y + 4), P32_GET(TextStrings[r->text]));
    }
}

// 0x800C0640
/* Puts the cursor on the map position of the player (in half cells, minus 2): for some screen kinds from the saved position
 * StartPosX / StartPosZ or the position of the actor at CurrentScene[0]->field38, for the others from the scene position. */
void PlaceCursorOnPlayer(int unused, MenuCursor *c)
{
    const s32 *obj = (const s32 *)(uptr)(u32)P32_GET(CurrentScene[0])->field38;
    u32 t = CurrentLevelNumber[0] - 2;

    if (t < 0x1D && (t == 0 || t == 7 || t == 0x18 || t == 0x1B || t == 0x1C)) {
        u32 w = StartPosX;

        if (w != 0 || StartPosZ != 0) {
            c->x = (w >> 6) << 1;
            c->y = (StartPosZ >> 6) << 1;
        } else {
            Vec3 v;

            GetLevelStartWorldPos(1, &v);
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
/* Puts the cursor on the scene position (GetCurrentLevelStartWorldPos) in half cells, minus 2; screen kinds outside the list get 1 more. */
void PlaceCursorOnScene(int unused, MenuCursor *c)
{
    Vec3 v;
    u32 t;

    GetCurrentLevelStartWorldPos(&v);
    c->x = (v.x >> 15) << 1;
    c->y = (v.z >> 15) << 1;
    t = CurrentLevelNumber[0] - 2;
    if (!(t < 0x1D && (t == 0 || t == 7 || t == 0x18 || t == 0x1B || t == 0x1C))) {
        c->x = c->x + 1;
        c->y = c->y + 1;
    }
    c->x = c->x - 2;
    c->y = c->y - 2;
}

// 0x800C0814
/* Calls SetCurrentLevelId with the entry picked by the cursor, unless nothing is picked (0xFF). */
void ApplyCursorEntry(int unused, MenuCursor *c)
{
    s16 v = c->sel;

    if (v != 0xFF) {
        SetCurrentLevelId((u16)v);
    }
}

// 0x800C0844
/* Opens the cursor menu: pushes the menu, sets CursorMenu up and, when the cursor was never placed (x == 0), places it. */
void OpenCursorMenu(int a, u32 b)
{
    PushMenu(a, b);
    SetCurrentMenu(&CursorMenu);
    if (CursorMenu.x == 0) {
        PlaceCursorOnScene(0, &CursorMenu);
    }
}

// 0x800C0894
/* Cursor left: moves x down by one while it is at least 9. */
void MoveCursorLeft(int unused, MenuCursor *c)
{
    if (c->x >= 9) {
        c->x = c->x - 1;
    }
}

// 0x800C08C0
/* Cursor right: moves x up by one while it is below 0xD0. */
void MoveCursorRight(int unused, MenuCursor *c)
{
    if (c->x < 0xD0) {
        c->x = c->x + 1;
    }
}

// 0x800C08EC
/* Cursor up: moves y down by one while it is at least 0x61. */
void MoveCursorUp(int unused, MenuCursor *c)
{
    if (c->y >= 0x61) {
        c->y = c->y - 1;
    }
}

// 0x800C0918
/* Cursor down: moves y up by one while it is below 0xF6. */
void MoveCursorDown(int unused, MenuCursor *c)
{
    if (c->y < 0xF6) {
        c->y = c->y + 1;
    }
}

// 0x800C0944
/* Draws the four coordinate lines of the info screen (T / O / S / X texts around the current scene position); for the screen kinds
 * 0x1A, 0x1D and 0x1E it draws hint record 6 and calls the overlay-5 function 4 instead. */
void DrawInfoCoordinateLines(void)
{
    u32 t = CurrentLevelNumber[0];

    if (t == 0x1A || (t - 0x1D) < 2) {
        DrawHintRecord(6);
        P32_GET(P32_GET(Overlay5FunctionTable)->f10)(6);
    } else {
        int s0 = (PanelSlidePhase * 250) / 4096;
        int s1;
        char buf[0x40];

        DrawModelAsPicture(0x9F, 0, s0, 2);
        sprintf(buf, HintTriangleFormat, P32_GET(HintTriangleLabel));
        s1 = s0 + 0xC2;
        DrawText(1, 0xAA, s1, buf);
        sprintf(buf, HintCircleFormat, P32_GET(HintCircleLabel));
        DrawText(1, 0xDC, s1, buf);
        sprintf(buf, HintSquareFormat, P32_GET(HintSquareLabel));
        s0 = s0 + 0xCC;
        DrawText(1, 0xAA, s0, buf);
        sprintf(buf, HintCrossFormat, P32_GET(HintCrossLabel));
        DrawText(1, 0xDC, s0, buf);
    }
}

// 0x800C0AB8
/* Looks up the map entry under the cursor c (hit test DrawOverviewMap against the rectangles of the screen), stores it in c->sel and,
 * when there is one, draws its name (GetLevelDataWord) at the fixed text position of the screen kind. */
void FindMapEntryUnderCursor(int a0, int a1, int a2, MenuCursor *c)
{
    u32 t = CurrentLevelNumber[0];
    u16 id;

    if (t == 0x1A || (t - 0x1D) < 2) {
        u32 *cells = P32_GET(P32_GET(Overlay5FunctionTable)->getCells)();

        id = DrawOverviewMap((s16)(c->x - 0x16), (s16)(c->y - 0xF), (struct MapRect *)PictureMapRect, cells);
        c->sel = id;
        if ((s16)id != 0xFF) {
            u32 w = GetLevelDataWord(id);

            DrawText(0xFF, PictureTextX, PictureTextY, (const void *)(uptr)(u32)w);
        }
    } else {
        s16 rect[4];
        int v = (PanelSlidePhase * 250) / 4096;
        int top = v + 0x28;

        rect[0] = 0x1C;
        rect[1] = top;
        rect[2] = 0x10A;
        rect[3] = (v + 0xBA < 0xF1) ? 0x92 : 0xF0 - top;
        id = DrawOverviewMap((s16)(c->x - 0x20), (s16)(c->y - 0x11), (struct MapRect *)rect, (u32 *)OverlayLoadArea);
        c->sel = id;
        if ((s16)id != 0xFF) {
            u32 w = GetLevelDataWord(id);

            DrawText(1, 0x20, (PanelSlidePhase * 250) / 4096 + 0xC8, (const void *)(uptr)(u32)w);
        }
    }
}

// 0x800C0C80
/* Cursor step (probably): returns 16 * a, or 32 * a / 64 * a when pad buttons PadPorts[0].maskB[BTN_L1] / B78 (/ B76 and B74) are held and the low
 * bits of b are clear; no scaling when b < 0xFF and a < 0, or b > 0xFF00 and a > 0 (wrap-around of a counter). */
int GetCursorStep(int a, u32 b)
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
    pad = PadHeldState[0];
    if ((PadPorts[0].maskB[BTN_L1] & pad) != 0 && (PadPorts[0].maskB[BTN_R1] & pad) != 0) {
        if ((PadPorts[0].maskB[BTN_L2] & pad) != 0 && (PadPorts[0].maskB[BTN_R2] & pad) != 0) {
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
/* Starts the overlay-5 code: loads it (entry Overlay5Asset into the overlay area), keeps its function table in Overlay5FunctionTable and calls function 0
 * with the level. */
void RunOverlay5(u32 level)
{
    EnableStickAsDpad();
    P32_SET(Overlay5FunctionTable, (Ovl5Vtbl *)(uptr)(u32)LoadEntryToBuffer(&Overlay5Asset, (u32)(uptr)OverlayLoadArea));
    if (P32_GET(Overlay5FunctionTable) != 0) {
        P32_GET(P32_GET(Overlay5FunctionTable)->run)(level);
    }
}

// 0x800C0DC8
/* Shuts the overlay-5 code down: releases the entry, calls function 1 and clears bit 9 of GameFlags. */
void ShutdownOverlay5(void)
{
    DisableStickAsDpad();
    (Overlay5Asset.buffer = 0);
    UnloadAsset(&Overlay5Asset);
    P32_GET(P32_GET(Overlay5FunctionTable)->clear)();
    GameFlags &= ~0x200;
}

// 0x800C0E30
/* Runs overlay-5 function 2 once with the root counter timed: RootCounterSamples[PROF_WORLD].last / RootCounterSamples[PROF_WORLD].total accumulate the elapsed counts. */
void TimedRunOverlay5Function(void)
{
    Ovl5Vtbl *t;
    u32 now;

    (RootCounterSamples[PROF_WORLD].last = GetRCnt(0xF2000001));
    RootCounterSamples[PROF_WORLD].total = 0;
    UpdateGameVariables(1);
    t = P32_GET(Overlay5FunctionTable);
    FiredEventCount = 0;
    P32_GET(t->f08)();
    now = GetRCnt(0xF2000001) - RootCounterSamples[PROF_WORLD].last;
    RootCounterSamples[PROF_WORLD].total = RootCounterSamples[PROF_WORLD].total + now;
    (RootCounterSamples[PROF_WORLD].last = now);
}

// 0x800C0EC0
/* Stores the byte v in EnemyAlertMode. */
void SetOverlay5Byte(u8 v)
{
    EnemyAlertMode = v;
}

// 0x800C0ED0
/* Maps the command code a (0x29..0x30) to a small value: 0x29 -> 4, 0x2A / 0x30 -> 6, 0x2C -> 5, 0x2D -> 7, everything else 0. */
int MapCommandCodeToValue(u16 a)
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
int GetObjectKindByte(void *obj)
{
    if (((EnemyObj *)obj)->stateFlags & 0x2000) {
        return 1;
    }
    return MapObjectKindRecords[P32_GET(((EnemyObj *)obj)->data)->b08].b00;
}

// 0x800C0F6C
/* Returns word 4 of the 12 byte kind record of the object's model (byte 8 of the record at +0x34). */
int GetObjectKindWord(void *obj)
{
    return MapObjectKindRecords[P32_GET(((EnemyObj *)obj)->data)->b08].w04;
}

// 0x800C0F9C
/* Resets the graph: GraphMarkByte = 0x20 and the mark byte of every node to 0x20. */
void ResetPathGraph(PathGraph *g)
{
    u8 i;

    GraphMarkByte = 0x20;
    for (i = 0; i < g->count; i++) {
        P32_GET(g->nodes)[i].b0F = 0x20;
    }
}

// 0x800C0FEC
/* Returns 1 when g is the graph of the current scene object (CurrentScene[0]->field38 + 0x2C) or one of the registered graphs. */
u16 IsKnownGraph(const void *g)
{
    u8 i;

    if (g == FLDP((u8 *)(uptr)(u32)P32_GET(CurrentScene[0])->field38, 0x2C)) {
        return 1;
    }
    for (i = 0; i < GraphCount; i++) {
        if (P32_GET(GraphList[i]) == g) {
            return 1;
        }
    }
    return 0;
}

// 0x800C1070
/* Registers the graph g in the list GraphList (count GraphCount) when it is not in it yet. */
void RegisterGraph(void *g)
{
    u8 i;

    for (i = 0; i < GraphCount; i++) {
        if (P32_GET(GraphList[i]) == g) {
            return;
        }
    }
    P32_SET(GraphList[GraphCount], g);
    GraphCount = GraphCount + 1;
}

// 0x800C1110
/* Rebuilds the graph list: nodes in use get their graph registered (FindExtraLinkTarget finds it), unused ones are marked 0xFF for the
 * screen kinds 0 / 0x10 / 0x11; then every registered graph is reset with ResetPathGraph. */
void RebuildGraphList(PathGraph *g)
{
    PathNode *nodes = P32_GET(g->nodes);
    PathGraph *og;
    PathNode *on;
    u8 i;

    GraphCount = 0;
    for (i = 0; i < g->count;) {
        if (nodes[i].b0E < 0xFF) {
            u32 t = CurrentLevelNumber[0];

            if (t == 0 || (t - 0x10) < 2) {
                nodes[i].b0E = 0xFF;
            } else {
                FindExtraLinkTarget(i, g, &og, &on);
                RegisterGraph(og);
                i++;
                continue;
            }
        }
        i++;
    }
    for (i = 0; i < GraphCount; i++) {
        ResetPathGraph(P32_GET(GraphList[i]));
    }
}

// 0x800C1238
/* Marks the node n with the next step number when its side bit (0x80) differs from that of mask. */
void MarkNodeStep(PathNode *n, u32 mask)
{
    if (((n->b0F ^ mask) & 0x80) != 0) {
        n->b0F = GraphMarkByte + 1;
    }
}

// 0x800C126C
/* One step of the node marking: every node carrying the current step number marks its linked nodes; then the step number advances
 * and, when it runs past 0x1F, wraps with the side bit flipped (the node `start` gets that value too). */
void StepNodeMarking(PathGraph *g, u32 start)
{
    u8 i;
    u8 v;

    for (i = 0; i < g->count; i++) {
        PathNode *n = &P32_GET(g->nodes)[i];

        if (n->b0F == GraphMarkByte) {
            if (n->link[0] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[0]], GraphMarkByte);
            }
            if (n->link[1] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[1]], GraphMarkByte);
            }
            if (n->link[2] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[2]], GraphMarkByte);
            }
            if (n->link[3] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[3]], GraphMarkByte);
            }
        }
    }
    v = GraphMarkByte + 1;
    GraphMarkByte = v;
    if ((v & 0x7F) >= 0x20) {
        v = (v & 0x80) ^ 0x80;
        GraphMarkByte = v;
        P32_GET(g->nodes)[(u8)start].b0F = v;
    }
}

// 0x800C13D4
/* Marks the neighbours of the nodes of the current step like StepNodeMarking; nodes in use of other steps that are registered with a
 * partner node in the same step are marked too. */
void MarkNeighbourNodes(PathGraph *g)
{
    u8 i;

    for (i = 0; i < g->count; i++) {
        PathNode *n = &P32_GET(g->nodes)[i];

        if (n->b0F == GraphMarkByte) {
            if (n->link[0] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[0]], GraphMarkByte);
            }
            if (n->link[1] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[1]], GraphMarkByte);
            }
            if (n->link[2] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[2]], GraphMarkByte);
            }
            if (n->link[3] != 0xFF) {
                MarkNodeStep(&P32_GET(g->nodes)[n->link[3]], GraphMarkByte);
            }
        } else if (n->b0E < 0xFF) {
            PathGraph *og;
            PathNode *on;

            FindExtraLinkTarget(i, g, &og, &on);
            if (IsKnownGraph(og) == 1 && (on->b0F & 0x7F) == (GraphMarkByte & 0x7F)) {
                MarkNodeStep(n, GraphMarkByte);
            }
        }
    }
}

// 0x800C1548
/* Returns the step number (0..0x7F) of the node the scene object's partner stands on, or 0xFF when there is none. */
u32 GetPartnerNodeStep(FileSlot *s)
{
    EnemyObj *obj = (EnemyObj *)OBJ_OF(s);
    PathGraph *g = (PathGraph *)P32_GET(obj->map);

    if (IsKnownGraph(g)) {
        if (obj->alert < 0xC9) {
            u8 i = GetBlockRecordByte1(obj);

            if (i < g->count) {
                return P32_GET(g->nodes)[i].b0F & 0x7F;
            }
        }
    }
    return 0xFF;
}

// 0x800C15E8
/* Returns the slot stored in EncounterSlot. */
FileSlot *GetEncounterSlot(void)
{
    return P32_GET(EncounterSlot);
}

// 0x800C15F8
/* Returns the slot stored in EncounterSlot (second copy of GetEncounterSlot). */
FileSlot *GetEncounterSlot2(void)
{
    return P32_GET(EncounterSlot);
}

// 0x800C1608
/* Stores the slot s in EncounterSlot. */
void SetEncounterSlot(FileSlot *s)
{
    P32_SET(EncounterSlot, s);
}

// 0x800C1618
/* Stores p in EncounterPointer. */
void SetEncounterPointer(void *p)
{
    P32_SET(EncounterPointer, p);
}

// 0x800C1628
/* Returns 1 when there is no slot in EncounterSlot, else whether word 0x4C of its object is at least 0x600. */
int CheckEncounterHeight(void)
{
    FileSlot *s = GetEncounterSlot();

    if (s == 0) {
        return 1;
    }
    return ((EnemyObj *)OBJ_OF(s))->dist >= 0x600;
}

// 0x800C166C
/* Walks the object queue ObjectQueue: of every slot of type 5 that passes IsEnemyDeadOrMissing / GetEnemyActivityFlag, the object (other than a)
 * closer than `limit` to a gets flag 0x20000. */
void MarkNearbyObjects(u32 limit, Actor *a)
{
    SlotQueue *q = (SlotQueue *)P32_GET(ObjectQueue);
    FileSlot *s = P32_GET(q->head);

    P32_SET(q->cur, s);
    while (s != 0) {
        if ((s->flags & 0xFF00) == 0x500) {
            if ((u16)IsEnemyDeadOrMissing(s) == 0) {
                if (GetEnemyActivityFlag(s) != 0) {
                    EnemyObj *obj = (EnemyObj *)OBJ_OF(s);

                    if ((EnemyObj *)a != obj) {
                        if ((obj->stateFlags & 0x20000) == 0) {
                            if ((u32)GetDistance3DExact((const Vec3 *)a, obj, 0) < limit) {
                                obj->stateFlags |= 0x20000;
                            }
                        }
                    }
                }
            }
        }
        q = (SlotQueue *)P32_GET(ObjectQueue);
        if (P32_GET(q->cur) != 0) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        s = P32_GET(((SlotQueue *)P32_GET(ObjectQueue))->cur);
    }
}

// 0x800C1798
/* Sets the actor a up for the encounter: SetCameraField82 / ClearPlayerFlag8000, marks the objects near it (MarkNearbyObjects, 0xE00) and
 * calls PlayEffectAtPosition twice with 0x53. */
void SetupEncounter(Actor *a)
{
    SetCameraField82();
    ClearPlayerFlag8000();
    MarkNearbyObjects(0xE00, a);
    PlayEffectAtPosition((const s32 *)a, 0x53);
    PlayEffectAtPosition((const s32 *)a, 0x53);
}

// 0x800C17EC
/* Walks the object queue ObjectQueue: of every slot of type 5 that passes IsEnemyDeadOrMissing / GetEnemyActivityFlag, the object that is less than
 * 0x1400 away from the actor a gets a stored in its field 0x88. */
void FindNearestEncounterObject(Actor *a)
{
    SlotQueue *q = (SlotQueue *)P32_GET(ObjectQueue);
    FileSlot *s = P32_GET(q->head);

    P32_SET(q->cur, s);
    while (s != 0) {
        if ((s->flags & 0xFF00) == 0x500) {
            if ((u16)IsEnemyDeadOrMissing(s) == 0) {
                if (GetEnemyActivityFlag(s) != 0) {
                    EnemyObj *obj = (EnemyObj *)OBJ_OF(s);

                    if (GetDistance3DExact((const Vec3 *)a, obj, 0) < 0x1400) {
                        obj->stateWord = (u32)(uptr)a;
                    }
                }
            }
        }
        q = (SlotQueue *)P32_GET(ObjectQueue);
        if (P32_GET(q->cur) != 0) {
            P32_SET(q->cur, P32_GET(P32_GET(q->cur)->next));
        }
        s = P32_GET(((SlotQueue *)P32_GET(ObjectQueue))->cur);
    }
}

// 0x800C18D8
/* Appends v to the table EncounterTable (at most 10 entries, count in EncounterCount). */
void AppendEncounterEntry(u32 v)
{
    u8 n = EncounterCount;

    if (n < 10) {
        EncounterTable[n] = v;
        EncounterCount = n + 1;
    }
}
