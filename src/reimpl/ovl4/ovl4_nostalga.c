/* source/overlay4/nostalga.c (OVERLAY4.OVL, loaded at 0x8001E000): a Galaxian-style shooter, reimplementation.
 *
 * Layout of the overlay: header table at 0x8001E040 = { init 0x8001F460, exit 0x8001F608, update 0x8001F668 }.
 * All game objects are file slots (see AllocFileSlot) whose state function is one of the functions below; the
 * slot's data block (slot->obj) is a NostObj. The slot's low flag byte tells what the object is:
 *   1 = enemy (UFO), 2 = enemy bullet, 3 = player bullet, 4 = player, 5 = explosion, 0 = star.
 * Positions are in 1/16 pixel units (the screen is 320 x 240).
 *
 * Verified: `make reimpl-ovl4`, `difftest.py -m ovl4 -n 1500` (setups: tools/difftest_setups_ovl4.py) and a mutation check
 * of every function. The base 0x8001E000 of OVERLAY4 is unconfirmed. */
#include "game.h"

typedef struct NostObj {
    s32 x;                       /* 0x00 */
    s32 y;                       /* 0x04 */
    u8 pad08[0x10];
    s16 vx;                      /* 0x18 */
    s16 vy;                      /* 0x1A */
    u8 pad1C[0x20];
    s32 a;                       /* 0x3C: star red / animation frame / countdown, per object */
    s32 b;                       /* 0x40: star green / frame timer / fire counter */
    s32 c;                       /* 0x44: star blue / base x / message index */
} NostObj;

typedef struct NostSlot {
    struct NostSlot *next;       /* 0x00 */
    struct NostSlot *prev;       /* 0x04 */
    int (*callback)(struct NostSlot *);   /* 0x08 */
    u32 stack[9];                /* 0x0C: saved states */
    u16 sp;                      /* 0x30 */
    u16 state;                   /* 0x32 */
    u16 pad34;
    u16 flags;                   /* 0x36: low byte = object type */
    NostObj *obj;                /* 0x38 */
} NostSlot;

typedef struct NostList {        /* same layout as SlotList of text_8005030C.c */
    NostSlot *head;
    NostSlot *tail;
    NostSlot *cursor;            /* 0x08 */
    s32 count;
} NostList;

typedef struct NostGame {
    NostList *objects;           /* 0x00: player, enemies and bullets */
    NostList *stars;             /* 0x04 */
    u32 flags;                   /* 0x08: bit 0 = freeze (messages) */
    u32 frame;                   /* 0x0C */
    u32 spawnLock;               /* 0x10: no enemies are spawned while non-zero */
    u32 score;                   /* 0x14 */
    u32 shownScore;              /* 0x18 */
    s32 lives;                   /* 0x1C */
} NostGame;

/* PsyQ TILE: flat rectangle. */
typedef struct NostTile {
    u8 tagPad[3];
    u8 len;
    u8 r, g, b, code;
    s16 x, y;
    s16 w, h;
} NostTile;

/* Pad words (active low) and the button masks of the controls. */
extern u16 PadButtons[];

#define PAD_HELD        (*((volatile u16 *)PadButtons - 1))
#define PAD_LEFT_MASK   PadButtons[32]
#define PAD_RIGHT_MASK  PadButtons[33]
#define PAD_NOW         PadButtons[0]
#define PAD_FIRE_MASK   PadButtons[27]

#define SLOT_NEW(cb)            ((NostSlot *)AllocFileSlot((FileCb)(cb), -1))

/* Hooks the primitive into the ordering table slot `n` of the current table. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = (u32 *)CurrentOrderingTable + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF); \
    } while (0)

extern u32 NostalgiaHighScore FAR_DATA;           /* high score, kept in the EXE */
extern const char NostalgiaSourceName[];  /* "source/overlay4/nostalga.c" */
extern const char OneUpFormat[];  /* "1UP %ld" */
extern const char HighScoreFormat[];  /* "HI %ld" */

extern NostGame *NostalgiaGame FAR_DATA;
extern const char *StatusMessages[3];       /* "READY !!", "GAME OVER", "STAGE CLEAR" (data of the overlay) */

int StarState(NostSlot *slot);
int BulletState(NostSlot *slot);
int ExplosionState(NostSlot *slot);
int EnemyUfoState(NostSlot *slot);
int PlayerShipState(NostSlot *slot);
void DrawNostalgiaSprite(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY);
void *AllocSlotList(void);                  /* allocates an empty slot list */
void FreeSlotList(void *list);             /* gives all slots back and frees the list */
void PlaySoundFlat(int sound);              /* plays a sound flat */

/* Two objects hit each other: `a` gets state 0x1F (hit), `b` gets state 5 (spent); the old states are pushed.
 * Objects that are already dying (states 5, 0x1F, 0x20, 0x21) are ignored. */
// 0x8001E1C4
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

/* Box test: |a - b| in pixels is below (w, h). */
// 0x8001E26C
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

/* Collision of `slot` (its position is `pos`) with every object of the main list. */
// 0x8001E2F0
void CheckSlotCollisions(NostSlot *slot, NostObj *pos)
{
    NostList *list = NostalgiaGame->objects;
    NostSlot *other;

    other = list->head;
    list->cursor = other;
    while (other != NULL) {
        NostObj *o = other->obj;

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
        list = NostalgiaGame->objects;
        if (list->cursor != NULL) {
            list->cursor = list->cursor->next;
        }
        other = NostalgiaGame->objects->cursor;
    }
}

/* Draws `str` centred at y = 120. */
// 0x8001E4A0
void DrawCentredLine(const char *str)
{
    Rect r;

    MeasureText(0xFF, str, &r);
    DrawText(0xFF, 0xA0 - r.w / 2, 0x78, str);
}

/* Draws sprite `frame` of the texture page 6 centred on `pos`, scaled by scaleX / scaleY (ONE = full size). */
// 0x8001E50C
void DrawNostalgiaSprite(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY)
{
    PolyFT4 *p;
    u8 *tex;
    int cx, cy, w, h, sw, sh, left, top;

    if (PrimitiveBufferCursor + 0x98 >= PrimitiveBufferEnd) {
        return;
    }
    cx = pos->x / 16;
    cy = pos->y / 16;
    PRIM_TAKE(p, PolyFT4);
    tex = (u8 *)GetTextureOffset(6) + frame * 16;
    w = (u8)(tex[4] - tex[0] + 1);
    h = (u8)(tex[9] - tex[1] + 1);
    p->u0 = tex[0];
    p->v0 = tex[1];
    p->u1 = tex[0] + w;
    p->v1 = tex[1];
    p->u2 = tex[0];
    p->v2 = tex[1] + h;
    p->u3 = tex[0] + w;
    p->v3 = tex[1] + h;
    sw = (u8)(w * scaleX / 4096);
    sh = (u8)(h * scaleY / 4096);
    left = cx - sw / 2;
    top = cy - sh / 2;
    p->clut = *(u16 *)(tex + 2);
    p->tpage = *(u16 *)(tex + 6);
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

/* Star: falls down at its own speed, coloured, restarts at the top. */
// 0x8001E744
int StarState(NostSlot *slot)
{
    NostObj *o = slot->obj;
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

/* Bullet (player's flies up, enemy's down): moves, checks collisions, draws a 2 x 3 rectangle. */
// 0x8001E9E0
int BulletState(NostSlot *slot)
{
    NostObj *o = slot->obj;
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

/* Explosion: plays frames 0x19..0x1E, two ticks each; 2 = finished. */
// 0x8001EB54
int ExplosionState(NostSlot *slot)
{
    NostObj *o = slot->obj;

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

/* Enemy UFO: enters from the top, swings sideways along the sine table, sometimes shoots or dives. */
// 0x8001EC34
int EnemyUfoState(NostSlot *slot)
{
    NostObj *o = slot->obj;
    u16 frame = 0x37;
    NostSlot *b;

    switch (slot->state) {
    case 0x1F:
        NostalgiaGame->score += 100;
        /* fall through */
    case 5:
        slot->callback = ExplosionState;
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
        if (NostalgiaGame->flags & 1) {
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
                InsertSlotAtFront(NostalgiaGame->objects, b);
                b->obj->x = o->x;
                b->obj->vy = 0x20;
                b->obj->y = o->y + 0x80;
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

/* Player ship: messages, controls, shooting, explosion and lives. */
// 0x8001EF60
int PlayerShipState(NostSlot *slot)
{
    NostObj *o = slot->obj;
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
                g = NostalgiaGame;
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
            g = NostalgiaGame;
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
            DrawCentredLine(StatusMessages[o->c]);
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
                InsertSlotAtFront(NostalgiaGame->objects, b);
                b->obj->x = o->x;
                b->obj->vy = -0x40;
                b->obj->y = o->y - 0x40;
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

/* HUD: remaining lives, 1UP score and high score. */
// 0x8001F314
void DrawNostalgiaHud(void)
{
    NostObj icon;
    NostGame *g = NostalgiaGame;
    char buf[32];
    Rect r;
    int i;

    icon.x = 0x180;
    icon.y = 0xD80;
    for (i = 0; i < g->lives; i = (u16)(i + 1)) {
        DrawNostalgiaSprite(&icon, 0x39, ONE / 2, ONE * 3 / 4);
        icon.x += 0x90;
        g = NostalgiaGame;
    }
    g = NostalgiaGame;
    if (NostalgiaHighScore < g->score) {
        NostalgiaHighScore = g->score;
    }
    g->shownScore = g->score;
    DrawFormattedText(0xFF, 0x18, 0x18, NULL, OneUpFormat, g->score);
    sprintf(buf, HighScoreFormat, NostalgiaHighScore);
    MeasureText(0xFF, buf, &r);
    DrawText(0xFF, 0xA0 - r.w / 2, 0x18, buf);
}

/* Overlay init: allocates the game state, the two lists, 120 stars and the player. */
// 0x8001F460
void InitNostalgia(void)
{
    NostSlot *s;
    u32 i;

    NostalgiaGame = AllocMemory(sizeof(NostGame));
    if (NostalgiaGame == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x440);
    }
    NostalgiaGame->objects = (NostList *)AllocSlotList();
    if (NostalgiaGame->objects == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x443);
    }
    NostalgiaGame->stars = (NostList *)AllocSlotList();
    if (NostalgiaGame->stars == NULL) {
        CORE_FAIL(NostalgiaSourceName, 0x446);
    }
    for (i = 0; i < 0x78; i++) {
        s = SLOT_NEW(StarState);
        if (s != NULL) {
            InsertSlotAtFront(NostalgiaGame->stars, s);
        }
    }
    s = SLOT_NEW(PlayerShipState);
    if (s != NULL) {
        InsertSlotAtFront(NostalgiaGame->objects, s);
    }
    NostalgiaGame->spawnLock = 0;
    NostalgiaGame->frame = 0;
    NostalgiaGame->flags = 0;
    NostalgiaGame->score = 0;
    NostalgiaGame->shownScore = 0;
    NostalgiaGame->lives = 3;
}

/* Overlay exit. */
// 0x8001F608
void ExitNostalgia(void)
{
    FreeSlotList((void *)NostalgiaGame->objects);
    FreeSlotList((void *)NostalgiaGame->stars);
    FreeMemory(NostalgiaGame);
    NostalgiaGame = NULL;
}

/* Overlay update, once per frame: runs the slots, draws the HUD and spawns an enemy every 20 frames. */
// 0x8001F668
void UpdateNostalgia(void)
{
    NostSlot *s;

    NostalgiaGame->frame++;
    RunSlotList((u32)NostalgiaGame->stars);
    RunSlotList((u32)NostalgiaGame->objects);
    DrawNostalgiaHud();
    if (NostalgiaGame->spawnLock == 0 && NostalgiaGame->frame % 20 == 0) {
        s = SLOT_NEW(EnemyUfoState);
        if (s != NULL) {
            InsertSlotAtFront(NostalgiaGame->objects, s);
        }
    }
}
