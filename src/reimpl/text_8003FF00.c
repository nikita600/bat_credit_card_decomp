/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const */
/* Unattributed code 0x8003FF00-... (segment text_8003FF00): the sound system above the SPU voice layer
 * (text_8003EC60.c): channels, volume and the envelope emulation. First part only.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u32 D_8007C724[];         /* game options (bit 7 is passed to func_80041188) */
extern u16 D_80080870[];         /* master volume in percent-like units, see func_80040130 */
extern u16 D_80080872[];         /* channel volume scale, see func_800401C4 */
extern u32 D_80080878[];         /* NOTE: cleared by func_8003FF00 (state of the music, see func_8004076C) */
extern char D_8002471C[], D_80024724[], D_8002472C[];    /* "%c..." formats of the sound config names */
extern char D_80024734[];        /* default config name (4 characters + NUL) */

/* A sound channel (0x18 bytes, 24 of them at 0x80080630). */
typedef struct SoundChan {
    u32 active;                  /* 0x00 */
    u32 unk04;
    s32 handle;                  /* 0x08: voice handle, see text_8003EC60.c */
    u16 vol;                     /* 0x0C */
    s16 pan;                     /* 0x0E */
    s16 pitch;                   /* 0x10 */
    u8 unk12[4];
    u16 flags;                   /* 0x16: bit 3 = left alone by func_800401C4 */
} SoundChan;
extern SoundChan D_80080630[];   /* 24 */

/* Envelope emulation state: the level is the high half of a 16.16 value. */
typedef struct EnvState {
    u32 flags;                   /* 0x00: phase bits (1, 2, 4, 8, 0x40) */
    u8 unk04[8];
    u16 shift;                   /* 0x0C: step shift or phase counter */
    u8 unk0E[2];
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
} EnvState;
/* Envelope parameters (the fields that are read; all u16). */
typedef struct EnvParams {
    u16 unk00;
    u16 f2, f4, f6, f8, fA, fC;
} EnvParams;

#define ENV_ACC(e) (((u32)(e)->level << 16) | (e)->frac)
#define ENV_SET_ACC(e, v) ((e)->frac = (v), (e)->level = (v) >> 16)

u16 func_800403D0(EnvState *e, EnvParams *p);
u16 func_80040378(EnvState *e, EnvParams *p);
void func_80040428(EnvState *e, EnvParams *p, int limit);
void func_800404AC(EnvState *e, EnvParams *p, int limit);
void func_800404E8(EnvState *e, EnvParams *p, int limit, u32 step);
void func_80040540(EnvState *e, EnvParams *p, int limit);
void func_80040574(EnvState *e, EnvParams *p, int limit);

/* Selects the sound config for the level kind `id` (name made from the game state) and loads it. */
// 0x8003FF00
void func_8003FF00(int id)
{
    char name[8];
    int a1 = 0;
    u32 mode;

    id = (u16)id;
    D_80080878[0] = 0;

    if (id == 9 || id == 2) {
        a1 = D_800D28C3[0];
        goto by_mode;
    }
    if (id == 0 || id == 16 || id == 17) {
        goto by_mode;
    }
    if (id == 0xFF) {
        name[0] = 0;
        goto done;
    }
    goto fallback;

by_mode:
    mode = D_800D28C8[0] & 3;
    if (mode == 0) {
        sprintf(name, D_8002471C, a1 == 2 ? 0x33 : 0x4E);
    } else if (mode == 1) {
        sprintf(name, D_8002472C, a1 == 2 ? 0x33 : 0x4C);
    } else if (mode == 2) {
        sprintf(name, D_80024724, a1 == 2 ? 0x33 : 0x42);
    } else {
        name[0] = 0;             /* the original leaves the buffer as it was (never happens) */
    }
    goto done;

fallback:
    name[0] = D_80024734[0];
    name[1] = D_80024734[1];
    name[2] = D_80024734[2];
    name[3] = D_80024734[3];
    name[4] = D_80024734[4];

done:
    if (name[0] != 0) {
        SFX_Setup(D_8007C750[0], (const u8 *)name, 3);
    }
    func_80041188((D_8007C724[0] >> 7) & 1);
    func_8003FBE4(0);
}

/* Releases the SPU memory of sound bank `index` (Sfx_Handles) if one is loaded. */
// 0x80040098
void func_80040098(int index)
{
    s32 *handle;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    handle = &Sfx_Handles[(s16)index];
    if (*handle != -1) {
        func_8003F9F8(*handle);
        *handle = -1;
    }
}

// 0x80040100
void func_80040100(void)
{
    func_80040098(3);
}

// 0x80040130
void func_80040130(int percent)
{
    D_80080870[0] = percent;
    func_8003F3F0((u16)percent * 3);
}

/* Master volume scaled by `percent`/100. */
// 0x80040170
void func_80040170(int percent)
{
    s32 scaled = (s32)((u32)D_80080870[0] * (u16)percent);

    func_8003F3F0((scaled / 100) * 3);
}

/* Sets the channel volume scale and applies it to every active channel. */
// 0x800401C4
void func_800401C4(int scale)
{
    SoundChan *chan = &D_80080630[23];
    int i;

    D_80080872[0] = scale;
    for (i = 23; i >= 0; i--, chan--) {
        if (chan->active != 0 && !(chan->flags & 8)) {
            func_8003F450(chan->handle, (((u32)chan->vol * D_80080872[0]) >> 12) << 2, chan->pan << 2);
        }
    }
}

/* Sets pitch, then volume and pan of one channel on its voice. */
// 0x80040278
void func_80040278(SoundChan *chan)
{
    func_8003F4F8(chan->handle, chan->pitch);
    func_8003F450(chan->handle, (((u32)chan->vol * D_80080872[0]) >> 12) << 2, chan->pan << 2);
}

// 0x800402DC
void func_800402DC(SoundChan *chan)
{
    func_8003F4F8(chan->handle, chan->pitch);
}

/* ---- envelope emulation ---- */

/* A rate for the note `a`: 0x4E20 - 0x7EF400 / (0x1A0 + a / 8), divided by 4. */
// 0x80040308
u16 func_80040308(int a)
{
    s32 r = 0x4E20 - 0x7EF400 / (0x1A0 + ((u16)a >> 3));

    if (r < 0) {
        r += 3;
    }
    return (u32)r >> 2;
}

// 0x80040378
u16 func_80040378(EnvState *e, EnvParams *p)
{
    u32 raw = p->f8 - p->f6;
    u32 q = (raw & 0xFFFF) / (e->shift + 1);

    return p->f6 + (raw - q);
}

// 0x800403D0
u16 func_800403D0(EnvState *e, EnvParams *p)
{
    u32 raw = p->f4 - p->f2;
    u32 q = (raw & 0xFFFF) / (e->shift + 1);

    return p->f2 + (raw - q);
}

// 0x80040428
void func_80040428(EnvState *e, EnvParams *p, int limit)
{
    u32 acc = ENV_ACC(e) + ((u32)p->fA << ((16 - e->shift) & 31));

    ENV_SET_ACC(e, acc);
    if ((u16)limit < e->level) {
        if (e->shift < 3) {
            e->shift = e->shift + 1;
            e->level = func_800403D0(e, p);
        } else {
            e->level = limit;
        }
    }
}

// 0x800404AC
void func_800404AC(EnvState *e, EnvParams *p, int limit)
{
    u32 acc = ENV_ACC(e) + ((u32)p->fC << 16);

    ENV_SET_ACC(e, acc);
    limit = (u16)limit >> 1;
    if ((u32)limit < e->level) {
        e->shift = 0;
        e->level = limit;
    }
}

// 0x800404E8
void func_800404E8(EnvState *e, EnvParams *p, int limit, u32 step)
{
    u32 acc = ENV_ACC(e) - step;

    ENV_SET_ACC(e, acc);
    if (e->level < (u16)limit) {
        e->level = func_800403D0(e, p);
        e->shift = 0;
    }
}

// 0x80040540
void func_80040540(EnvState *e, EnvParams *p, int limit)
{
    func_800404E8(e, p, (u16)limit, (u32)p->fC << ((16 - e->shift) & 31));
}

// 0x80040574
void func_80040574(EnvState *e, EnvParams *p, int limit)
{
    u32 step = (u32)p->fC << ((16 - e->shift) & 31);

    func_800404E8(e, p, (u16)limit, (step * 3) >> 2);
}

/* One step of the envelope level, by phase: 8 and 1 fall (1.5x / 1/4 of fC), 2 falls by fC, 4 and 0x40 rise by fA
 * (a quarter for 0x40). The level stays between f2 and f6 (a quarter of f6 for 0x40). */
// 0x800405B4
void func_800405B4(EnvState *e, EnvParams *p)
{
    u32 flags = e->flags;
    u32 v;

    if (flags & 8) {
        v = e->level - ((p->fC * 3) >> 1);
        e->level = v;
        if ((u16)v < p->f2) {
            e->level = p->f2;
        }
    } else if (flags & 4) {
        v = e->level + p->fA;
        e->level = v;
        if (p->f6 < (u16)v) {
            e->level = p->f6;
        }
    } else if (flags & 2) {
        v = e->level - p->fC;
        e->level = v;
        if ((u16)v < p->f2) {
            e->level = p->f2;
        }
    } else if (flags & 1) {
        v = e->level - (p->fC >> 2);
        e->level = v;
        if ((u16)v < p->f2) {
            e->level = p->f2;
        }
    } else if (flags & 0x40) {
        u32 top = p->f6 >> 2;

        v = e->level + (p->fA >> 2);
        e->level = v;
        if (top < (u16)v) {
            e->level = top;
        }
    }
}

// 0x800406A8
void func_800406A8(EnvState *e, EnvParams *p)
{
    u16 lowLimit = func_800403D0(e, p);
    u16 highLimit = func_80040378(e, p);
    u32 flags = e->flags;

    if (flags & 4) {
        func_80040428(e, p, highLimit);
    } else if (flags & 2) {
        func_80040540(e, p, lowLimit);
    } else if (flags & 1) {
        func_80040574(e, p, lowLimit);
    } else if (flags & 0x40) {
        func_800404AC(e, p, highLimit);
    }
}
