/* cflags: -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf -fno-ipa-pure-const */
/* OVL4 0x8001E1C4-0x8001F73C: hypothetical source file overlay4/nostalga.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "sound_types.h"
#include "core/font.h"
#include "core/memory.h"
#include "core/slots.h"
#include "core/textures.h"
#include "core/unpack.h"
#include "core/debug.h"

#include "ovl4.h"

#define PAD_HELD        (*((volatile u16 *)PadButtons - 1))

#define PAD_LEFT_MASK   PadButtons[32]

#define PAD_RIGHT_MASK  PadButtons[33]

#define PAD_NOW         PadButtons[0]

#define PAD_FIRE_MASK   PadButtons[27]

#define SLOT_NEW(cb)            ((NostSlot *)AllocFileSlot((FileCb)(cb), -1))

/* Hooks the primitive into the ordering table slot `n` of the current table. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = (u32 *)(uptr)(u32)CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(uptr)(p) & 0xFFFFFF); \
    } while (0)

/* PsyQ TILE: flat rectangle. */
typedef struct NostTile {
    u8 tagPad[3];
    u8 len;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} NostTile;

/* Pad words (active low) and the button masks of the controls. */
GVAR(u16, PadButtons, []);
GVAR_FAR(u32, NostalgiaHighScore);           /* high score, kept in the EXE */

GVAR(const char, NostalgiaSourceName, []);  /* "source/overlay4/nostalga.c" */

GVAR(const char, OneUpFormat, []);  /* "1UP %ld" */

GVAR(const char, HighScoreFormat, []);  /* "HI %ld" */

GVAR(P32(cchar), StatusMessages, [3]);       /* "READY !!", "GAME OVER", "STAGE CLEAR" (data of the overlay) */

int StarState(NostSlot *slot);

int BulletState(NostSlot *slot);

int ExplosionState(NostSlot *slot);

int EnemyUfoState(NostSlot *slot);

int PlayerShipState(NostSlot *slot);

void DrawNostalgiaSprite(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY);

void *AllocSlotList(void);                  /* allocates an empty slot list */

void FreeSlotList(void *list);             /* gives all slots back and frees the list */

              /* plays a sound flat */

// 0x8001E1C4
/* Two objects hit each other: `a` gets state 0x1F (hit), `b` gets state 5 (spent); the old states are pushed.
 * Objects that are already dying (states 5, 0x1F, 0x20, 0x21) are ignored. */
void ResolveHit(NostSlot *a, NostSlot *b)
{
    u16 s = a->state;

    if (s == 5 || (u32)(s - 0x20) < 2 || s == 0x1F) {
        return;
    }
    s = b->state;
    if (s == 5 || (u32)(s - 0x20) < 2 || s == 0x1F) {
        return;
    }
    a->stack[a->sp++] = a->state;
    a->state = 0x1F;
    b->stack[b->sp++] = b->state;
    b->state = 5;
}

// 0x8001E26C
/* Box test: |a - b| in pixels is below (w, h). */
int IsWithinBox(NostObj *a, NostObj *b, u16 w, u16 h)
{
    int dx = a->x - b->x;
    int dy = a->y - b->y;

    if (dx < 0) {
        dx = -dx;
    }
    if (dy < 0) {
        dy = -dy;
    }
    return (u16)((u32)dx >> 4) < w && (u16)((u32)dy >> 4) < h;
}

// 0x8001E2F0
/* Collision of `slot` (its position is `pos`) with every object of the main list. */
void CheckSlotCollisions(NostSlot *slot, NostObj *pos)
{
    NostList *list = P32_GET(P32_GET(NostalgiaGame)->objects);
    NostSlot *other;

    other = P32_GET(list->head);
    P32_SET(list->cursor, other);
    while (other != NULL) {
        NostObj *o = P32_GET(other->obj);

        switch ((u16)(slot->flags - 1)) {
        case 0:                                         /* enemy */
            if (other->flags == 3 && IsWithinBox(pos, o, 10, 10)) {
                ResolveHit(slot, other);
                return;
            }
            if (other->flags == 4 && IsWithinBox(pos, o, 0x10, 0x10)) {
                ResolveHit(other, slot);
                return;
            }
            break;
        case 1:                                         /* enemy bullet */
            if (other->flags == 4 && IsWithinBox(pos, o, 10, 8)) {
                ResolveHit(other, slot);
                return;
            }
            break;
        case 2:                                         /* player bullet */
            if (other->flags == 1 && IsWithinBox(pos, o, 10, 10)) {
                ResolveHit(other, slot);
                return;
            }
            break;
        default:
            break;
        }
        list = P32_GET(P32_GET(NostalgiaGame)->objects);
        if (P32_GET(list->cursor) != NULL) {
            P32_SET(list->cursor, P32_GET(P32_GET(list->cursor)->next));
        }
        other = P32_GET(P32_GET(P32_GET(NostalgiaGame)->objects)->cursor);
    }
}

// 0x8001E4A0
/* Draws `str` centred at y = 120. */
void DrawCentredLine(const char *str)
{
    Rect r;

    MeasureText(0xFF, str, &r);
    DrawText(0xFF, 0xA0 - r.w / 2, 0x78, str);
}

// 0x8001E50C
/* Draws sprite `frame` of the texture page 6 centred on `pos`, scaled by scaleX / scaleY (ONE = full size). */
void DrawNostalgiaSprite(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY)
{
    PolyFT4 *p;
    TexRect *tex;
    int cx;
    int cy;
    int w;
    int h;
    int sw;
    int sh;
    int left;
    int top;

    if (PrimitiveBufferCursor + 0x98 >= PrimitiveBufferEnd) {
        return;
    }
    cx = pos->x / 16;
    cy = pos->y / 16;
    PRIM_TAKE(p, PolyFT4);
    tex = (TexRect *)GetTextureOffset(6) + frame;
    w = (u8)(tex->u1 - tex->u0 + 1);
    h = (u8)(tex->v2 - tex->v0 + 1);
    p->u0 = tex->u0;
    p->v0 = tex->v0;
    p->u1 = tex->u0 + w;
    p->v1 = tex->v0;
    p->u2 = tex->u0;
    p->v2 = tex->v0 + h;
    p->u3 = tex->u0 + w;
    p->v3 = tex->v0 + h;
    sw = (u8)(w * scaleX / 4096);
    sh = (u8)(h * scaleY / 4096);
    left = cx - sw / 2;
    top = cy - sh / 2;
    p->clut = tex->clut;
    p->tpage = tex->tpage;
    p->len = 9;
    p->x0 = left;
    p->y0 = top;
    p->x1 = sw + left;
    p->y1 = top;
    p->x2 = left;
    p->y2 = sh + top;
    p->x3 = sw + left;
    p->y3 = sh + top;
    p->r = p->g = p->b = 0x80;
    p->code = 0x2C;
    PRIM_LINK_AT(p, 8);
}

// 0x8001E744
/* Star: falls down at its own speed, coloured, restarts at the top. */
int StarState(NostSlot *slot)
{
    NostObj *o = P32_GET(slot->obj);
    NostTile *t;

    switch (slot->state) {
    case 3:
        slot->flags = (u8)slot->flags;
        o->x = ((u16)GetRandomNumber() % 320) << 4;
        o->y = -((GetRandomNumber() & 0x7F) << 4);
        o->a = (u16)GetRandomNumber() % 200 + 0x32;
        o->b = (u16)GetRandomNumber() % 200 + 0x32;
        o->c = (u16)GetRandomNumber() % 200 + 0x32;
        o->vy = (GetRandomNumber() & 7) + 6;
        slot->state = 0x1E;
        break;
    case 0x1E:
        o->y += o->vy;
        if (o->y / 16 > 0xF0) {
            slot->state = 3;
        }
        break;
    }
    if (o->y < 0) {
        return 0;
    }
    PRIM_TAKE(t, NostTile);
    t->w = 1;
    t->h = 1;
    t->x = o->x / 16;
    t->y = o->y / 16;
    t->r = o->a;
    t->g = o->b;
    t->b = o->c;
    t->len = 3;
    t->code = 0x60;
    PRIM_LINK_AT(t, 0x20);
    return 0;
}

// 0x8001E9E0
/* Bullet (player's flies up, enemy's down): moves, checks collisions, draws a 2 x 3 rectangle. */
int BulletState(NostSlot *slot)
{
    NostObj *o = P32_GET(slot->obj);
    NostTile *t;

    switch (slot->state) {
    case 5:
    case 0x1F:
        return 2;
    case 3:
        slot->state = 0x1C;
        /* fall through */
    case 0x1C:
        o->y += o->vy;
        if (o->y < 0 || o->y / 16 > 0xF0) {
            return 2;
        }
        CheckSlotCollisions(slot, o);
        break;
    }
    PRIM_TAKE(t, NostTile);
    t->w = 2;
    t->h = 3;
    t->x = o->x / 16;
    t->y = o->y / 16;
    t->len = 3;
    t->r = t->g = t->b = 0xC8;
    t->code = 0x60;
    PRIM_LINK_AT(t, 4);
    return 0;
}

// 0x8001EB54
/* Explosion: plays frames 0x19..0x1E, two ticks each; 2 = finished. */
int ExplosionState(NostSlot *slot)
{
    NostObj *o = P32_GET(slot->obj);

    switch (slot->state) {
    case 3:
        slot->flags = (u8)slot->flags | 5;
        o->b = 2;
        o->a = 0;
        slot->state = 0x20;
        PlaySoundFlat(0x6C);
        /* fall through */
    case 0x20:
        o->b--;
        if (o->b <= 0) {
            o->a++;
            o->b = 2;
            if (o->a >= 6) {
                return 2;
            }
        }
        DrawNostalgiaSprite(o, (u16)(o->a + 0x19), ONE, ONE);
        return 0;
    }
    return 0;
}

// 0x8001EC34
/* Enemy UFO: enters from the top, swings sideways along the sine table, sometimes shoots or dives. */
int EnemyUfoState(NostSlot *slot)
{
    NostObj *o = P32_GET(slot->obj);
    u16 frame = 0x37;
    NostSlot *b;

    switch (slot->state) {
    case 0x1F:
        P32_GET(NostalgiaGame)->score += 100;
        /* fall through */
    case 5:
        P32_SET(slot->callback, ExplosionState);
        slot->state = 3;
        return 0;
    case 3:
        slot->flags = (u8)slot->flags | 1;
        o->y = (GetRandomNumber() & 0x3F) + 0x200;
        o->vx = (GetRandomNumber() & 7) + 2;
        o->vy = (GetRandomNumber() & 7) + 8;
        o->a = 0;
        o->b = 0;
        o->c = ((u16)GetRandomNumber() % 160 + 0x50) << 4;
        slot->state = 0x1D;
        /* fall through */
    case 0x1D:
        o->x = o->c + SineTable[o->a & 0xFFF] / 4;
        o->y += o->vy;
        o->a += 0x20;
        if ((o->b & 0xF) == 0) {
            o->vy = (GetRandomNumber() & 7) - 3;
        }
        frame = ((o->b / 8) & 1) + 0x37;
        if (P32_GET(NostalgiaGame)->flags & 1) {
            break;
        }
        if ((GetRandomNumber() & 0x7F) == 0 && o->b > 0x28) {
            slot->state = 0x22;
            o->vx = ((GetRandomNumber() >> 2) & 0x3F) - 0x20;
            PlaySoundFlat(0x6F);
        }
        if ((GetRandomNumber() & 0x3F) == 0) {
            b = SLOT_NEW(BulletState);
            if (b != NULL) {
                b->flags = (u8)b->flags | 2;
                InsertSlotAtFront(P32_GET(P32_GET(NostalgiaGame)->objects), b);
                P32_GET(b->obj)->x = o->x;
                P32_GET(b->obj)->vy = 0x20;
                P32_GET(b->obj)->y = o->y + 0x80;
            }
        }
        break;
    case 0x22:
        o->y += o->vy;
        o->vy = (u16)o->vy + 1;
        o->x += o->vx;
        if (o->y / 16 > 0xF0) {
            return 2;
        }
        CheckSlotCollisions(slot, o);
        frame = 0x38;
        break;
    }
    DrawNostalgiaSprite(o, frame, ONE * 2 / 3, ONE * 2 / 3);
    o->b++;
    return 0;
}

// 0x8001EF60
/* Player ship: messages, controls, shooting, explosion and lives. */
int PlayerShipState(NostSlot *slot)
{
    NostObj *o = P32_GET(slot->obj);
    NostGame *g;
    NostSlot *b;
    int draw = 1;

    switch (slot->state) {
    case 3:
        draw = 0;
        slot->flags = (u8)slot->flags | 4;
        o->x = 0xA00;
        o->y = 0xC80;
        o->a = 0x78;
        o->b = 0x1D;
        o->c = 0;
        slot->state = 0x21;
        PlaySoundFlat(0x6D);
        break;
    case 0x20:                                          /* exploding */
        o->b--;
        if (o->b <= 0) {
            o->a++;
            o->b = 4;
            if (o->a >= 6) {
                g = P32_GET(NostalgiaGame);
                g->lives--;
                if (g->lives >= 0) {
                    slot->state = 3;
                } else {
                    o->a = -1;
                    o->b = 3;
                    o->c = 1;
                    slot->state = 0x21;
                    PlaySoundFlat(0x6E);
                }
                return 0;
            }
        }
        DrawNostalgiaSprite(o, (u16)(o->a + 0x19), ONE * 3 / 2, ONE * 3 / 2);
        return 0;
    case 0x21:                                          /* message: `a` ticks, then state `b` */
        draw = 0;
        if (o->a != -1) {
            g = P32_GET(NostalgiaGame);
            g->flags |= 1;
            if (o->a > 0) {
                o->a--;
                if (o->a == 0) {
                    g->flags &= ~1;
                    slot->state = o->b;
                    o->a = 0;
                }
            }
        }
        if (o->c != -1) {
            DrawCentredLine(P32_GET(StatusMessages[o->c]));
        }
        break;
    case 5:                                             /* hit */
    case 0x1F:
        slot->state = slot->stack[--slot->sp];
        o->b = 4;
        o->a = 0;
        slot->state = 0x20;
        PlaySoundFlat(0x6B);
        break;
    case 0x1D:                                          /* playing */
        if (!(PAD_HELD & PAD_LEFT_MASK) && o->x / 16 > 0x20) {
            o->x -= 0x20;
        }
        if (!(PAD_HELD & PAD_RIGHT_MASK) && o->x / 16 < 0x120) {
            o->x += 0x20;
        }
        if (o->a > 0) {
            o->a--;
        } else if (!(PAD_NOW & PAD_FIRE_MASK)) {
            b = SLOT_NEW(BulletState);
            if (b != NULL) {
                o->a = 0xC;
                b->flags = (u8)b->flags | 3;
                InsertSlotAtFront(P32_GET(P32_GET(NostalgiaGame)->objects), b);
                P32_GET(b->obj)->x = o->x;
                P32_GET(b->obj)->vy = -0x40;
                P32_GET(b->obj)->y = o->y - 0x40;
                PlaySoundFlat(0x6A);
            }
        }
        CheckSlotCollisions(slot, o);
        break;
    }
    if (draw) {
        DrawNostalgiaSprite(o, 0x39, ONE, ONE);
    }
    return 0;
}

// 0x8001F314
/* HUD: remaining lives, 1UP score and high score. */
void DrawNostalgiaHud(void)
{
    NostObj icon;
    NostGame *g = P32_GET(NostalgiaGame);
    char buf[32];
    Rect r;
    int i;

    icon.x = 0x180;
    icon.y = 0xD80;
    for (i = 0; i < g->lives; i = (u16)(i + 1)) {
        DrawNostalgiaSprite(&icon, 0x39, ONE / 2, ONE * 3 / 4);
        icon.x += 0x90;
        g = P32_GET(NostalgiaGame);
    }
    g = P32_GET(NostalgiaGame);
    if (NostalgiaHighScore < g->score) {
        NostalgiaHighScore = g->score;
    }
    g->shownScore = g->score;
    DrawFormattedText(0xFF, 0x18, 0x18, NULL, OneUpFormat, g->score);
    sprintf(buf, HighScoreFormat, NostalgiaHighScore);
    MeasureText(0xFF, buf, &r);
    DrawText(0xFF, 0xA0 - r.w / 2, 0x18, buf);
}

// 0x8001F460
/* Overlay init: allocates the game state, the two lists, 120 stars and the player. */
void InitNostalgia(void)
{
    NostSlot *s;
    u32 i;

    P32_SET(NostalgiaGame, AllocMemory(sizeof(NostGame)));
    if (P32_GET(NostalgiaGame) == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x440);
    }
    P32_SET(P32_GET(NostalgiaGame)->objects, (NostList *)AllocSlotList());
    if (P32_GET(P32_GET(NostalgiaGame)->objects) == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x443);
    }
    P32_SET(P32_GET(NostalgiaGame)->stars, (NostList *)AllocSlotList());
    if (P32_GET(P32_GET(NostalgiaGame)->stars) == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x446);
    }
    for (i = 0; i < 0x78; i++) {
        s = SLOT_NEW(StarState);
        if (s != NULL) {
            InsertSlotAtFront(P32_GET(P32_GET(NostalgiaGame)->stars), s);
        }
    }
    s = SLOT_NEW(PlayerShipState);
    if (s != NULL) {
        InsertSlotAtFront(P32_GET(P32_GET(NostalgiaGame)->objects), s);
    }
    P32_GET(NostalgiaGame)->spawnLock = 0;
    P32_GET(NostalgiaGame)->frame = 0;
    P32_GET(NostalgiaGame)->flags = 0;
    P32_GET(NostalgiaGame)->score = 0;
    P32_GET(NostalgiaGame)->shownScore = 0;
    P32_GET(NostalgiaGame)->lives = 3;
}

// 0x8001F608
/* Overlay exit. */
void ExitNostalgia(void)
{
    FreeSlotList((void *)P32_GET(P32_GET(NostalgiaGame)->objects));
    FreeSlotList((void *)P32_GET(P32_GET(NostalgiaGame)->stars));
    FreeMemory(P32_GET(NostalgiaGame));
    P32_SET(NostalgiaGame, NULL);
}

// 0x8001F668
/* Overlay update, once per frame: runs the slots, draws the HUD and spawns an enemy every 20 frames. */
void UpdateNostalgia(void)
{
    NostSlot *s;

    P32_GET(NostalgiaGame)->frame++;
    RunSlotList((u32)(uptr)P32_GET(P32_GET(NostalgiaGame)->stars));
    RunSlotList((u32)(uptr)P32_GET(P32_GET(NostalgiaGame)->objects));
    DrawNostalgiaHud();
    if (P32_GET(NostalgiaGame)->spawnLock == 0 && P32_GET(NostalgiaGame)->frame % 20 == 0) {
        s = SLOT_NEW(EnemyUfoState);
        if (s != NULL) {
            InsertSlotAtFront(P32_GET(P32_GET(NostalgiaGame)->objects), s);
        }
    }
}
