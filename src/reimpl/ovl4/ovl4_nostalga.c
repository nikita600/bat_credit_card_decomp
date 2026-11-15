/* source/overlay4/nostalga.c (OVERLAY4.OVL, loaded at 0x8001E000): a Galaxian-style shooter, reimplementation.
 *
 * Layout of the overlay: header table at 0x8001E040 = { init 0x8001F460, exit 0x8001F608, update 0x8001F668 }.
 * All game objects are file slots (see func_80050364) whose state function is one of the functions below; the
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
extern u16 D_80082B48[];

#define PAD_HELD        (*((volatile u16 *)D_80082B48 - 1))
#define PAD_LEFT_MASK   D_80082B48[32]
#define PAD_RIGHT_MASK  D_80082B48[33]
#define PAD_NOW         D_80082B48[0]
#define PAD_FIRE_MASK   D_80082B48[27]

#define SLOT_NEW(cb)            ((NostSlot *)func_80050364((FileCb)(cb), -1))

/* Hooks the primitive into the ordering table slot `n` of the current table. */
#define PRIM_LINK_AT(p, n) \
    do { \
        u32 *ot_ = (u32 *)D_8006A08C + (n); \
        u32 *tag_ = (u32 *)(p); \
        *tag_ = (*tag_ & 0xFF000000) | (*ot_ & 0xFFFFFF); \
        *ot_ = (*ot_ & 0xFF000000) | ((u32)(p) & 0xFFFFFF); \
    } while (0)

extern u32 D_800D1D5C FAR_DATA;           /* high score, kept in the EXE */
extern const char D_8001E1A8[];  /* "source/overlay4/nostalga.c" */
extern const char D_8001E198[];  /* "1UP %ld" */
extern const char D_8001E1A0[];  /* "HI %ld" */

extern NostGame *D_8001F73C FAR_DATA;
extern const char *D_8001F740[3];       /* "READY !!", "GAME OVER", "STAGE CLEAR" (data of the overlay) */

int func_8001E744(NostSlot *slot);
int func_8001E9E0(NostSlot *slot);
int func_8001EB54(NostSlot *slot);
int func_8001EC34(NostSlot *slot);
int func_8001EF60(NostSlot *slot);
void func_8001E50C(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY);
void *func_80050690(void);                  /* allocates an empty slot list */
void func_800506E4(void *list);             /* gives all slots back and frees the list */
void func_8004209C(int sound);              /* plays a sound flat */

/* Two objects hit each other: `a` gets state 0x1F (hit), `b` gets state 5 (spent); the old states are pushed.
 * Objects that are already dying (states 5, 0x1F, 0x20, 0x21) are ignored. */
// 0x8001E1C4
void func_8001E1C4(NostSlot *a, NostSlot *b)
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
int func_8001E26C(NostObj *a, NostObj *b, u16 w, u16 h)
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
void func_8001E2F0(NostSlot *slot, NostObj *pos)
{
    NostList *list = D_8001F73C->objects;
    NostSlot *other;

    other = list->head;
    list->cursor = other;
    while (other != NULL) {
        NostObj *o = other->obj;

        switch ((u16)(slot->flags - 1)) {
        case 0:                                         /* enemy */
            if (other->flags == 3 && func_8001E26C(pos, o, 10, 10)) {
                func_8001E1C4(slot, other);
                return;
            }
            if (other->flags == 4 && func_8001E26C(pos, o, 0x10, 0x10)) {
                func_8001E1C4(other, slot);
                return;
            }
            break;
        case 1:                                         /* enemy bullet */
            if (other->flags == 4 && func_8001E26C(pos, o, 10, 8)) {
                func_8001E1C4(other, slot);
                return;
            }
            break;
        case 2:                                         /* player bullet */
            if (other->flags == 1 && func_8001E26C(pos, o, 10, 10)) {
                func_8001E1C4(other, slot);
                return;
            }
            break;
        default:
            break;
        }
        list = D_8001F73C->objects;
        if (list->cursor != NULL) {
            list->cursor = list->cursor->next;
        }
        other = D_8001F73C->objects->cursor;
    }
}

/* Draws `str` centred at y = 120. */
// 0x8001E4A0
void func_8001E4A0(const char *str)
{
    Rect r;

    func_8003DD44(0xFF, str, &r);
    Text_Draw(0xFF, 0xA0 - r.w / 2, 0x78, str);
}

/* Draws sprite `frame` of the texture page 6 centred on `pos`, scaled by scaleX / scaleY (ONE = full size). */
// 0x8001E50C
void func_8001E50C(NostObj *pos, u16 frame, u16 scaleX, u16 scaleY)
{
    PolyFT4 *p;
    u8 *tex;
    int cx, cy, w, h, sw, sh, left, top;

    if (D_8006A098 + 0x98 >= D_8006A09C) {
        return;
    }
    cx = pos->x / 16;
    cy = pos->y / 16;
    PRIM_TAKE(p, PolyFT4);
    tex = (u8 *)Texture_GetUnkOffset(6) + frame * 16;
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
int func_8001E744(NostSlot *slot)
{
    NostObj *o = slot->obj;
    NostTile *t;

    switch (slot->state) {
    case 3:
        slot->flags = (u8)slot->flags;
        o->x = ((u16)func_8004F924() % 320) << 4;
        o->y = -((func_8004F924() & 0x7F) << 4);
        o->a = (u16)func_8004F924() % 200 + 0x32;
        o->b = (u16)func_8004F924() % 200 + 0x32;
        o->c = (u16)func_8004F924() % 200 + 0x32;
        o->vy = (func_8004F924() & 7) + 6;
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
int func_8001E9E0(NostSlot *slot)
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
        func_8001E2F0(slot, o);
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
int func_8001EB54(NostSlot *slot)
{
    NostObj *o = slot->obj;

    switch (slot->state) {
    case 3:
        slot->flags = (u8)slot->flags | 5;
        o->b = 2;
        o->a = 0;
        slot->state = 0x20;
        func_8004209C(0x6C);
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
        func_8001E50C(o, (u16)(o->a + 0x19), ONE, ONE);
        return 0;
    }
    return 0;
}

/* Enemy UFO: enters from the top, swings sideways along the sine table, sometimes shoots or dives. */
// 0x8001EC34
int func_8001EC34(NostSlot *slot)
{
    NostObj *o = slot->obj;
    u16 frame = 0x37;
    NostSlot *b;

    switch (slot->state) {
    case 0x1F:
        D_8001F73C->score += 100;
        /* fall through */
    case 5:
        slot->callback = func_8001EB54;
        slot->state = 3;
        return 0;
    case 3:
        slot->flags = (u8)slot->flags | 1;
        o->y = (func_8004F924() & 0x3F) + 0x200;
        o->vx = (func_8004F924() & 7) + 2;
        o->vy = (func_8004F924() & 7) + 8;
        o->a = 0;
        o->b = 0;
        o->c = ((u16)func_8004F924() % 160 + 0x50) << 4;
        slot->state = 0x1D;
        /* fall through */
    case 0x1D:
        o->x = o->c + D_80062C50[o->a & 0xFFF] / 4;
        o->y += o->vy;
        o->a += 0x20;
        if ((o->b & 0xF) == 0) {
            o->vy = (func_8004F924() & 7) - 3;
        }
        frame = ((o->b / 8) & 1) + 0x37;
        if (D_8001F73C->flags & 1) {
            break;
        }
        if ((func_8004F924() & 0x7F) == 0 && o->b > 0x28) {
            slot->state = 0x22;
            o->vx = ((func_8004F924() >> 2) & 0x3F) - 0x20;
            func_8004209C(0x6F);
        }
        if ((func_8004F924() & 0x3F) == 0) {
            b = SLOT_NEW(func_8001E9E0);
            if (b != NULL) {
                b->flags = (u8)b->flags | 2;
                func_80050780(D_8001F73C->objects, b);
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
        func_8001E2F0(slot, o);
        frame = 0x38;
        break;
    }
    func_8001E50C(o, frame, ONE * 2 / 3, ONE * 2 / 3);
    o->b++;
    return 0;
}

/* Player ship: messages, controls, shooting, explosion and lives. */
// 0x8001EF60
int func_8001EF60(NostSlot *slot)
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
        func_8004209C(0x6D);
        break;
    case 0x20:                                          /* exploding */
        o->b--;
        if (o->b <= 0) {
            o->a++;
            o->b = 4;
            if (o->a >= 6) {
                g = D_8001F73C;
                g->lives--;
                if (g->lives >= 0) {
                    slot->state = 3;
                } else {
                    o->a = -1;
                    o->b = 3;
                    o->c = 1;
                    slot->state = 0x21;
                    func_8004209C(0x6E);
                }
                return 0;
            }
        }
        func_8001E50C(o, (u16)(o->a + 0x19), ONE * 3 / 2, ONE * 3 / 2);
        return 0;
    case 0x21:                                          /* message: `a` ticks, then state `b` */
        draw = 0;
        if (o->a != -1) {
            g = D_8001F73C;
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
            func_8001E4A0(D_8001F740[o->c]);
        }
        break;
    case 5:                                             /* hit */
    case 0x1F:
        slot->state = slot->stack[--slot->sp];
        o->b = 4;
        o->a = 0;
        slot->state = 0x20;
        func_8004209C(0x6B);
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
            b = SLOT_NEW(func_8001E9E0);
            if (b != NULL) {
                o->a = 0xC;
                b->flags = (u8)b->flags | 3;
                func_80050780(D_8001F73C->objects, b);
                b->obj->x = o->x;
                b->obj->vy = -0x40;
                b->obj->y = o->y - 0x40;
                func_8004209C(0x6A);
            }
        }
        func_8001E2F0(slot, o);
        break;
    }
    if (draw) {
        func_8001E50C(o, 0x39, ONE, ONE);
    }
    return 0;
}

/* HUD: remaining lives, 1UP score and high score. */
// 0x8001F314
void func_8001F314(void)
{
    NostObj icon;
    NostGame *g = D_8001F73C;
    char buf[32];
    Rect r;
    int i;

    icon.x = 0x180;
    icon.y = 0xD80;
    for (i = 0; i < g->lives; i = (u16)(i + 1)) {
        func_8001E50C(&icon, 0x39, ONE / 2, ONE * 3 / 4);
        icon.x += 0x90;
        g = D_8001F73C;
    }
    g = D_8001F73C;
    if (D_800D1D5C < g->score) {
        D_800D1D5C = g->score;
    }
    g->shownScore = g->score;
    func_8003DE98(0xFF, 0x18, 0x18, NULL, D_8001E198, g->score);
    sprintf(buf, D_8001E1A0, D_800D1D5C);
    func_8003DD44(0xFF, buf, &r);
    Text_Draw(0xFF, 0xA0 - r.w / 2, 0x18, buf);
}

/* Overlay init: allocates the game state, the two lists, 120 stars and the player. */
// 0x8001F460
void func_8001F460(void)
{
    NostSlot *s;
    u32 i;

    D_8001F73C = Memory_Alloc(sizeof(NostGame));
    if (D_8001F73C == NULL) {
        CORE_FAIL(D_8001E1A8, 0x440);
    }
    D_8001F73C->objects = (NostList *)func_80050690();
    if (D_8001F73C->objects == NULL) {
        CORE_FAIL(D_8001E1A8, 0x443);
    }
    D_8001F73C->stars = (NostList *)func_80050690();
    if (D_8001F73C->stars == NULL) {
        CORE_FAIL(D_8001E1A8, 0x446);
    }
    for (i = 0; i < 0x78; i++) {
        s = SLOT_NEW(func_8001E744);
        if (s != NULL) {
            func_80050780(D_8001F73C->stars, s);
        }
    }
    s = SLOT_NEW(func_8001EF60);
    if (s != NULL) {
        func_80050780(D_8001F73C->objects, s);
    }
    D_8001F73C->spawnLock = 0;
    D_8001F73C->frame = 0;
    D_8001F73C->flags = 0;
    D_8001F73C->score = 0;
    D_8001F73C->shownScore = 0;
    D_8001F73C->lives = 3;
}

/* Overlay exit. */
// 0x8001F608
void func_8001F608(void)
{
    func_800506E4((void *)D_8001F73C->objects);
    func_800506E4((void *)D_8001F73C->stars);
    Asset_Clean_Data(D_8001F73C);
    D_8001F73C = NULL;
}

/* Overlay update, once per frame: runs the slots, draws the HUD and spawns an enemy every 20 frames. */
// 0x8001F668
void func_8001F668(void)
{
    NostSlot *s;

    D_8001F73C->frame++;
    func_800509EC((u32)D_8001F73C->stars);
    func_800509EC((u32)D_8001F73C->objects);
    func_8001F314();
    if (D_8001F73C->spawnLock == 0 && D_8001F73C->frame % 20 == 0) {
        s = SLOT_NEW(func_8001EC34);
        if (s != NULL) {
            func_80050780(D_8001F73C->objects, s);
        }
    }
}
