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
    u32 active;                  /* 0x00: the command that started it (SndCmd.op), 0 = free */
    u32 pos;                     /* 0x04: position of a 3D sound (SndCmd.pos) */
    s32 handle;                  /* 0x08: voice handle, see text_8003EC60.c; -1 = none */
    u16 vol;                     /* 0x0C */
    s16 pan;                     /* 0x0E */
    s16 pitch;                   /* 0x10 */
    u16 sound;                   /* 0x12 */
    u16 time;                    /* 0x14 */
    u16 flags;                   /* 0x16: 1 = reverb, 2, 4 = 3D, 8 = left alone by func_800401C4 */
} SoundChan;
extern SoundChan D_80080630[];   /* 24 */

/* A sound command (what the game code hands to func_80041220 / func_80041510). */
typedef struct SndCmd {
    u32 op;                      /* 0x00: 1..10, see func_80041220 */
    u32 pos;                     /* 0x04: address of a world position (3 words) for the positioned ops */
    u16 sound;                   /* 0x08 */
    s16 vol;                     /* 0x0A: -1 = the default of the sound */
    s16 pan;                     /* 0x0C */
    s16 pitch;                   /* 0x0E */
    u16 prio;                    /* 0x10 */
    u16 time;                    /* 0x12: bit 0 = reverb, bit 1 = reverb if the option is on */
    s16 chan;                    /* 0x14: out: the channel it got, -1 = none */
    s16 slot16;                  /* 0x16 */
    s16 slot18;                  /* 0x18 */
} SndCmd;

/* State of the music player (D_80080878 points to it); only what func_80040D68 / func_80040E6C touch. */
typedef struct MusicState {
    u8 unk00[8];
    s32 state;                   /* 0x08: 0 = stopped */
    u8 unk0C[8];
    s16 chan14;                  /* 0x14: SoundChan indices of its sounds, -1 = none */
    s16 chan16;
    s16 chan18;
} MusicState;

extern u16 D_80080874[];         /* 1 while the music is being stopped */
extern u16 D_8006A0AA;           /* camera angle */
extern s32 D_800721E8[];         /* listener position (x, y, z) */
extern s16 D_80062C50[];         /* sine table */
extern u16 D_800629A4;           /* minimum volume of a positioned sound */

void func_80041510(SndCmd *cmd);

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

/* Stops the music: releases its sound channels. */
// 0x80040D68
void func_80040D68(void)
{
    MusicState *music;
    SndCmd cmd;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    music = (MusicState *)D_80080878[0];
    if (music == NULL || music->state == 0) {
        return;
    }
    D_80080874[0] = 1;
    if (music->chan14 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan14;
        func_80041510(&cmd);
    }
    if (music->chan16 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan16;
        func_80041510(&cmd);
    }
    if (music->chan18 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan18;
        func_80041510(&cmd);
    }
    music->chan18 = -1;
    music->chan16 = -1;
    music->chan14 = -1;
    music->state = 0;
    D_80080878[0] = 0;
    D_80080874[0] = 0;
}

// 0x80040E6C
void func_80040E6C(void)
{
    MusicState *music;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    music = (MusicState *)D_80080878[0];
    if (music != NULL && music->state != 0) {
        music->state = 6;
    }
}

/* Sine and cosine of a 12-bit angle as a vector (x = sin, y = 0, z = cos). */
// 0x80040EB4
void func_80040EB4(int angle, s16 *out)
{
    out[1] = 0;
    out[0] = D_80062C50[angle & 0xFFF];
    out[2] = D_80062C50[((s16)angle + 0x400) & 0xFFF];
}

/* Distance between two points in the x/z plane (an axis farther than 0x2C00 counts as 0x7900000 squared); writes
 * the direction from `from` to `to` as a vector of length 4096 (x, 0, z). Returns the distance. */
// 0x80040F04
s32 func_80040F04(const s32 *from, const s32 *to, s16 *dir)
{
    s32 dx = to[0] - from[0];
    s32 dz = to[2] - from[2];
    s32 sx = 0x7900000;
    s32 sz = 0x7900000;
    s32 dist;

    if ((dx >= 0 ? dx : -dx) < 0x2C01) {
        sx = dx * dx;
    }
    if ((dz >= 0 ? dz : -dz) < 0x2C01) {
        sz = dz * dz;
    }
    dist = SquareRoot0(sx + sz);
    if (dist <= 0) {
        return dist;
    }
    dir[1] = 0;
    dir[0] = (dx << 12) / dist;
    dir[2] = (dz << 12) / dist;
    return dist;
}

/* Volume (distance falloff over 0x2C00 units, at least D_800629A4) and pan (-4096..4096, from the direction
 * against the camera) of a sound at `pos`. Returns the distance. */
// 0x80041024
s32 func_80041024(const s32 *pos, u16 *volume, s16 *pan)
{
    s16 view[3];
    s16 dir[3];
    s32 dist;
    s32 left;
    s32 p;

    func_80040EB4((s16)(D_8006A0AA - 0x400), view);
    dist = func_80040F04(D_800721E8, pos, dir);

    left = 0x2C00 - dist;
    if (left < 0) {
        *volume = 0;
    } else {
        *volume = (left << 12) / 0x2C00;
    }
    if (*volume < D_800629A4) {
        *volume = D_800629A4;
    }
    if (dist < 0x200) {
        *pan = 0;
    } else {
        p = dir[0] * view[0] + dir[1] * view[1] + dir[2] * view[2];
        p = (p >= 0 ? p : p + 0xFFF) >> 12;
        if (p < -0x1000) {
            p = -0x1000;
        } else if (p > 0x1000) {
            p = 0x1000;
        }
        *pan = p;
    }
    return dist;
}

/* Does the command ask for reverb? Bit 0 = yes, bit 1 = if the reverb option (func_80041178) is on. */
// 0x80041198
u16 func_80041198(SndCmd *cmd)
{
    if (cmd->time & 1) {
        return 1;
    }
    if (!(cmd->time & 2)) {
        return 0;
    }
    return func_80041178();
}

/* The highest free channel, or -1. */
// 0x800411D8
s16 func_800411D8(void)
{
    int i;

    for (i = 23; i >= 0; i--) {
        if (D_80080630[i].active == 0) {
            return i;
        }
    }
    return -1;
}

/* Releases a channel (op 6: the one in cmd->chan) or all channels and the music (op 8). */
// 0x80041510
void func_80041510(SndCmd *cmd)
{
    SoundChan *chan;
    int i;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    if (cmd->op == 6) {
        if (cmd->chan == -1) {
            return;
        }
        chan = &D_80080630[cmd->chan];
        if (chan->handle != -1) {
            func_8003F55C(chan->handle);
        }
        chan->active = 0;
        chan->flags = 0;
        chan->handle = -1;
    } else if (cmd->op == 8) {
        func_80040D68();
        for (i = 23; i >= 0; i--) {
            chan = &D_80080630[i];
            if (chan->active != 0 && chan->handle != -1) {
                func_8003F55C(chan->handle);
                chan->active = 0;
                chan->flags = 0;
                chan->handle = -1;
            }
        }
        func_8003F660();
    }
}

/* Plays a sound command on a free channel; its ops: 1 flat, 2/3 and 4/5 positioned (3 and 5 without pan),
 * 6..9 flat (9 also keeps pan and pitch for the channel), 10 only reserves the channel. */
// 0x80041220
void func_80041220(SndCmd *cmd)
{
    SoundChan *chan;
    VoiceCtx ctx;
    u16 distVolume;
    s16 distPan;
    s16 index;
    int vol;
    int handle;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    index = func_800411D8();
    cmd->chan = index;
    if (index == -1) {
        return;
    }
    chan = &D_80080630[index];
    vol = cmd->vol;
    if (vol == -1) {
        vol = func_8003FC1C(cmd->sound);
    }

    switch (cmd->op) {
    case 2:
    case 3:
        func_80041024((const s32 *)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->op == 3 ? 0 : distPan << 2;
        break;
    case 4:
    case 5:
        func_80041024((const s32 *)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->op == 5 ? 0 : distPan << 2;
        break;
    case 10:
        /* the original asks for the position but then leaves volume and pan of the request as they were on the
         * stack (unspecified); op 10 is never used with a real sound */
        func_80041024((const s32 *)cmd->pos, &distVolume, &distPan);
        break;
    default:
        ctx.vol = (((u32)(s16)vol * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->pan << 2;
        break;
    }

    ctx.pitch = cmd->pitch;
    ctx.sound = cmd->sound;
    if (func_80041198(cmd) == 1) {
        ctx.reverb = 1;
        chan->flags = 1;
    } else {
        ctx.reverb = 0;
        chan->flags = 0;
    }
    handle = func_8003F33C(&ctx, cmd->prio);
    chan->handle = handle;
    if (handle == -1) {
        cmd->chan = -1;
        return;
    }
    chan->sound = cmd->sound;
    chan->active = cmd->op;
    chan->time = cmd->time;

    switch (cmd->op) {
    case 4:
    case 5:
        chan->vol = vol;
        chan->pos = cmd->pos;
        chan->flags |= 6;
        break;
    case 9:
        chan->vol = vol;
        chan->pan = cmd->pan;
        chan->flags |= 2;
        chan->pitch = cmd->pitch;
        break;
    case 10:
        chan->active = 10;
        chan->time = 0;
        chan->flags = 0;
        break;
    default:
        chan->flags |= 2;
        break;
    }
}

/* ---- calls into code that is not ported yet ---- */
void func_8004076C(void);        /* the music state machine */
void func_80041630(void);        /* per frame update of the channels */
void func_800453F0(int ticks);   /* per frame update of the music scripts */
void func_8004209C(int sound);
void func_800420E4(const s32 *pos, int sound);
extern u8 D_800D28B1[];          /* ticks per frame */

/* Runs the music state machine unless sound is off, the music is being stopped or nothing plays. */
// 0x8004187C
void func_8004187C(void)
{
    MusicState *music;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    if (D_80080874[0] == 1) {
        return;
    }
    music = (MusicState *)D_80080878[0];
    if (music != NULL && music->state != 0) {
        func_8004076C();
    }
}

/* Per frame sound update: ages the voices, runs the music scripts and the channels. */
// 0x800418E4
void func_800418E4(void)
{
    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    D_8008289C[0] += D_800D28B1[0];
    func_8003EE5C();
    if (func_80043030() != 0) {
        func_800453F0(D_800D28B1[0]);
    }
    func_80041630();
}

/* Frees all sound channels (without stopping their voices) and forgets the music. */
// 0x80041964
void func_80041964(void)
{
    int i;

    for (i = 0; (s16)i < 24; i++) {
        D_80080630[i].handle = -1;
        D_80080630[i].pos = 0;
        D_80080630[i].active = 0;
        D_80080630[i].flags = 0;
    }
    D_80080874[0] = 0;
    D_80080878[0] = 0;
}

// 0x800419C0
void func_800419C0(void)
{
    func_80041964();
    func_80040130(0x1000);
    func_800401C4(0x1000);
}

/* Starts the sound system: loads the sound config and, if there is one, the SPU; forgets all sound banks. */
// 0x800419F0
void func_800419F0(void)
{
    u32 i;

    Sfx_Flags[0] = 0;
    if ((u16)Debug_Load_SoundCfg() != 0) {
        Sfx_Flags[0] = Sfx_Flags[0] | 1;
        func_8003FA64();
        func_800419C0();
    }
    i = 0;
    do {
        Sfx_Handles[(u16)i] = -1;
        i++;
    } while ((u16)i < 24);
}

/* Shuts the sound system down: releases the SPU memory of every sound bank. */
// 0x80041A7C
void func_80041A7C(void)
{
    u32 i;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    i = 0;
    do {
        s32 *handle = &Sfx_Handles[(u16)i];

        if (*handle != -1) {
            func_8003F9F8(*handle);
        }
        i++;
        *handle = -1;
    } while ((u16)i < 24);
    func_8003FA18();
}

/* Plays a positioned sound for an object: sound 0x80 + a nibble from the object's info byte * 16 + offset. */
typedef struct SoundSource {
    u8 unk00[0x3C];
    const u8 *info;              /* 0x3C */
} SoundSource;

// 0x80041B14
void func_80041B14(SoundSource *source, int offset)
{
    SndCmd cmd;
    int kind = 0;

    if (source->info != NULL) {
        kind = (source->info[0] >> 2) & 0xF;
    }
    cmd.sound = (kind << 4) + 0x80 + offset;
    cmd.time = 2;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.pos = (u32)source;
    cmd.op = 2;
    cmd.prio = 1;
    func_80041220(&cmd);
}

/* Stops every channel that plays `sound`. */
// 0x80041B94
void func_80041B94(int sound)
{
    SndCmd cmd;
    int i;

    cmd.op = 6;
    for (i = 0; i < 24; i++) {
        if (D_80080630[i].active != 0 && D_80080630[i].sound == (s16)sound) {
            cmd.chan = i;
            func_80041510(&cmd);
        }
    }
}

typedef struct SoundTrigger {
    u8 unk00[0x14];
    s32 pos[3];                  /* 0x14: position of the sound */
} SoundTrigger;
typedef struct SoundHolder {
    u8 unk00[0x38];
    SoundTrigger *trigger;       /* 0x38 */
} SoundHolder;

/* Handles a sound request (byte 2 = 0x45: stop sound byte 1; else play it, positioned if the holder has a position).
 * Always returns 3. */
// 0x80041C1C
int func_80041C1C(const u8 *request, SoundHolder *holder)
{
    SoundTrigger *trigger = holder->trigger;
    s32 pos[3];

    if (request[2] == 0x45) {
        func_80041B94(request[1]);
        return 3;
    }
    if (trigger->pos[0] == 0 && trigger->pos[1] == 0 && trigger->pos[2] == 0) {
        func_8004209C(request[1]);
        return 3;
    }
    pos[0] = trigger->pos[0];
    pos[1] = trigger->pos[1];
    pos[2] = trigger->pos[2];
    func_800420E4(pos, request[1]);
    return 3;
}
