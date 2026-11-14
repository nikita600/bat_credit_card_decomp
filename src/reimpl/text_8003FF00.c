/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf */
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

/* State of the music player (D_80080878 points to it). The first 0x14 bytes are an EnvState. */
typedef struct MusicState {
    u32 flags;                   /* 0x00: envelope phase bits, 2 = started, 8 and 0x20 = special rise/fall */
    u32 index;                   /* 0x04: row of D_800246C0 */
    s32 state;                   /* 0x08: 0 = stopped, see func_8004076C */
    u16 shift;                   /* 0x0C */
    u16 resume;                  /* 0x0E: set when the volumes have to be redone (pause ended) */
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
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
/* Envelope parameters: rows of 0x14 bytes (D_800246C0 for the music). */
typedef int (*MusicPitchFn)(int level);      /* maps the envelope level to a channel pitch */
typedef struct EnvParams {
    u16 unk00;                   /* 0 = a plain rise/fall by func_800405B4 */
    u16 f2, f4, f6, f8, fA, fC;
    u16 unk0E;
    MusicPitchFn pitchFn;        /* 0x10 */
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

void func_80040D68(void);
void func_8004076C(void);

/* Starts the music `mode` (0..2; anything else acts as 0) with the state block `music`: sets it up and runs the state
   machine once. */
// 0x80040CB0
void func_80040CB0(int mode, MusicState *music)
{
    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    func_80040D68();
    music->flags = 8;
    music->chan14 = -1;
    music->chan16 = -1;
    music->chan18 = -1;
    music->index = mode;
    music->resume = 0;
    D_80080874[0] = 1;
    D_80080878[0] = (u32)music;
    if (mode == 1) {
        music->state = 2;
    } else if (mode == 2) {
        music->state = 3;
    } else {
        music->state = 1;
    }
    music->shift = 0;
    func_8004076C();
    D_80080874[0] = 0;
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
int func_800453F0(int step);   /* per frame update of the music scripts */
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

/* ---- sound requests of the game objects ---- */
extern u16 D_800247D8[], D_800247E0[];    /* three sound numbers each (random picks) */
int func_8002DDE8(int dx, int dz);        /* distance in the x/z plane */
u32 func_800B282C(void *obj);             /* overlay: non-zero low byte = the object is visible */

/* The parts of game objects that the sound code reads. */
typedef struct SoundObjType {
    u8 unk00[8];
    u8 kind;                     /* 0x08: 0x5A..0x63 = has object sounds */
} SoundObjType;
typedef struct SoundThing {      /* what func_800423C4 is given */
    u8 unk00[0x34];
    const SoundObjType *type;    /* 0x34 */
    const u8 *info;              /* 0x38: bits 2..5 = sound set (0 = none) */
} SoundThing;
typedef struct SoundObj {        /* what func_80042508 / func_800425C0 are given */
    s32 pos[3];                  /* 0x00 */
    u8 unk0C[0x28];
    const u8 *info;              /* 0x34: bits 2..5 = sound set */
    u8 unk38[0x0E];
    s16 slot;                    /* 0x46: SoundChan index of its looping sound, -1 = none */
    u8 unk48[0xCE];
    u16 flags;                   /* 0x116: bit 6 = special sound set */
    u8 unk118[0x0C];
    s32 f124;                    /* 0x124: pitch offset in 1/4096 */
} SoundObj;
typedef struct SceneInfo {
    u8 unk00[0x4C];
    u32 f4C;
} SceneInfo;

/* Stops the sounds of the source `pos`: either those in channels flagged 4 (3D) that it started (all of them if
 * sound is -1, else only `sound`), when `all` is set, or the single channel kept in *slot. */
// 0x80041CE8
void func_80041CE8(const void *pos, int sound, s16 *slot, int all)
{
    SndCmd cmd;
    int i;

    cmd.op = 6;
    if (slot == NULL) {
        s16 want = sound;

        for (i = 0; i < 24; i++) {
            SoundChan *chan = &D_80080630[i];

            if (chan->active != 0 && chan->pos == (u32)pos && (u16)all != 0 && (chan->flags & 4) &&
                (want == -1 || chan->sound == want)) {
                cmd.chan = i;
                func_80041510(&cmd);
            }
        }
    } else if (*slot != -1) {
        cmd.chan = *slot;
        func_80041510(&cmd);
        *slot = -1;
    }
}

// 0x80041DF8
void func_80041DF8(const void *pos, int sound, s16 *slot)
{
    func_80041CE8(pos, (s16)sound, slot, 0);
}

// 0x80041E20
void func_80041E20(const void *pos, int sound)
{
    func_80041CE8(pos, (s16)sound, NULL, 1);
}

// 0x80041E4C
void func_80041E4C(const void *pos)
{
    func_80041CE8(pos, -1, NULL, 1);
}

/* Plays sound (flags & 0x3FF) at `pos` (bit 0x400: with reverb as set by the option), looping if its record says
 * so (ops 5/4, else 3/2; `plain` picks the pan-less one). The channel goes to *slot (the previous one there is
 * stopped first). */
// 0x80041E74
void func_80041E74(const void *pos, int flags, s16 *slot, int plain)
{
    SndCmd cmd;
    int sound = flags & 0x3FF;

    cmd.pos = (u32)pos;
    cmd.time = (flags & 0x400) ? 1 : 2;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.prio = 2;
    cmd.pan = 0;
    cmd.sound = sound;
    if (slot != NULL && *slot != -1) {
        cmd.op = 6;
        cmd.chan = *slot;
        func_80041510(&cmd);
        *slot = -1;
    }
    if (func_8003FBF8(sound) & 0xFFFF) {
        cmd.op = (u16)plain != 0 ? 5 : 4;
        func_80041220(&cmd);
        if (slot != NULL) {
            *slot = cmd.chan;
        }
    } else {
        cmd.op = (u16)plain != 0 ? 3 : 2;
        func_80041220(&cmd);
        if (slot != NULL) {
            *slot = -1;
        }
    }
}

/* Pauses the sound: silences every active channel and marks it. */
// 0x80041F98
void func_80041F98(void)
{
    int i;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    Sfx_Flags[0] = Sfx_Flags[0] | 2;
    for (i = 0; i < 24; i++) {
        if (D_80080630[i].active != 0) {
            func_8003F450(D_80080630[i].handle, 0, 0);
            D_80080630[i].flags |= 8;
        }
    }
}

/* Ends the pause: clears the marks (func_800401C4 restores the volumes) and tells the music to go on. */
// 0x80042028
void func_80042028(void)
{
    MusicState *music;
    int i;

    if (Sfx_Flags[0] & 2) {
        Sfx_Flags[0] = Sfx_Flags[0] & 0xFFFD;
        for (i = 0; i < 24; i++) {
            if (D_80080630[i].flags & 8) {
                D_80080630[i].flags &= 0xFFF7;
            }
        }
    }
    music = (MusicState *)D_80080878[0];
    if (music != NULL) {
        music->resume = 1;
    }
}

/* Plays sound `sound` flat. */
// 0x8004209C
void func_8004209C(int sound)
{
    SndCmd cmd;

    cmd.op = 1;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.sound = sound;
    cmd.time = 0;
    cmd.pan = 0;
    cmd.prio = 1;
    func_80041220(&cmd);
}

/* Plays sound (sound & 0x3FF) at `pos` (bit 0x400: reverb as set by the option); op 4 if its record says
 * "looping", else 2. */
// 0x800420E4
void func_800420E4(const s32 *pos, int sound)
{
    SndCmd cmd;
    int number;

    cmd.pos = (u32)pos;
    cmd.time = (sound & 0x400) ? 1 : 2;
    number = sound & 0x3FF;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.prio = 1;
    cmd.sound = number;
    cmd.op = (func_8003FBF8(number) & 0xFFFF) ? 4 : 2;
    func_80041220(&cmd);
}

/* Plays sound (sound & 0x3FF) at `pos` with its pitch shifted by `pitch` plus a random +-`spread`. */
// 0x8004215C
void func_8004215C(const void *pos, int sound, int pitch, int spread)
{
    SndCmd cmd;
    int number;
    int jitter;

    if ((u16)spread != 0) {
        int r = (u16)func_8004F924();

        jitter = r % ((u16)spread * 2) - spread;
    } else {
        jitter = 0;
    }
    jitter += pitch;
    cmd.pos = (u32)pos;
    cmd.time = (sound & 0x400) ? 1 : 2;
    number = (u16)(sound & 0x3FF);
    cmd.sound = number;
    cmd.vol = -1;
    cmd.prio = 1;
    cmd.op = (func_8003FBF8(number) & 0xFFFF) ? 4 : 2;
    cmd.pitch = jitter + func_8003FC38(number);
    func_80041220(&cmd);
}

// 0x8004226C
void func_8004226C(const void *pos)
{
    func_8004215C(pos, 0x3B, 0, 0x64);
}

// 0x80042294
void func_80042294(const void *pos)
{
    func_8004215C(pos, 0x3A, 0, 0x64);
}

// 0x800422BC
void func_800422BC(const void *pos)
{
    func_8004215C(pos, 0x3C, 0, 0x64);
}

/* One of three sounds, at random. */
// 0x800422E4
void func_800422E4(const void *pos)
{
    u32 r = (u16)func_8004F924();

    func_8004215C(pos, D_800247D8[r % 3], 0, 0xC8);
}

// 0x80042354
void func_80042354(const void *pos)
{
    u32 r = (u16)func_8004F924();

    func_8004215C(pos, D_800247E0[r % 3], 0, 0xC8);
}

/* Object sound by kind: 0 = once, 1 = looping (into *slot of func_80041E74 with no slot), 2 = stop and play once. */
// 0x800423C4
void func_800423C4(const void *pos, SoundThing *obj, int kind)
{
    int set;
    int sound;

    if ((u32)(obj->type->kind - 0x5A) >= 10) {
        return;
    }
    if (obj->info == NULL) {
        return;
    }
    set = (obj->info[0] >> 2) & 0xF;
    if (set == 0) {
        return;
    }
    sound = kind + (set - 1) * 3 + 0x58;
    switch ((u16)kind) {
    case 1:
        func_80041E74(pos, (s16)sound, NULL, 0);
        break;
    case 2:
        func_80041DF8(pos, -1, NULL);
        /* fall through */
    case 0:
        func_800420E4(pos, (sound | 0x400) & 0xFFFF);
        break;
    default:
        break;
    }
}

// 0x800424BC
void func_800424BC(const void *pos, int pitch)
{
    func_8004215C(pos, 0x13, (s16)pitch, 0);
}

// 0x800424E8
void func_800424E8(void)
{
    func_8004209C(0x14);
}

/* Starts the looping sound of an object (kind 0..3); returns the channel or -1. */
// 0x80042508
s16 func_80042508(SoundObj *obj, int kind)
{
    s16 slot = -1;
    int sound;

    if (!(obj->flags & 0x40)) {
        int set = obj->info != NULL ? (obj->info[0] >> 2) & 0xF : 0;

        sound = (s16)(kind + set * 4 + 0xE0);
    } else {
        sound = (u16)kind;
        if (sound < 3) {
            if (sound != 0) {
                return slot;
            }
            sound = 0x37;
        } else if (sound != 3) {
            return slot;
        } else {
            sound = 0x3D;
        }
    }
    func_80041E74(obj, sound, &slot, 0);
    return slot;
}

/* Per frame sound of an object: starts, retunes and stops its looping sound by the distance to the listener. */
// 0x800425C0
void func_800425C0(SoundObj *obj)
{
    SceneInfo *scene = (SceneInfo *)D_800D26F8[0]->field38;
    int dist = func_8002DDE8(D_800721E8[0] - obj->pos[0], D_800721E8[2] - obj->pos[2]);

    if ((func_800B282C(obj) & 0xFF) == 0) {
        if (scene->f4C == 0) {
            dist = 0x2C01;
        }
    } else if (dist < 0x1C00) {
        if ((func_8004F924() & 0x3F) == 0) {
            func_80042508(obj, 2);
        }
    }

    if (obj->slot == -1) {
        if (dist < 0x2C00) {
            obj->slot = func_80042508(obj, 0);
        }
    } else if (dist > 0x2C00) {
        func_80041E4C(obj);
        obj->slot = -1;
    } else {
        SoundChan *chan = &D_80080630[obj->slot];

        func_8003F4F8(chan->handle, (func_8003FC38((u16)obj->slot) & 0xFFFF) + (obj->f124 >> 12) - 0xC8);
    }
}

/* Per frame: looks after every sound channel. Ops 1..3 end with their voice, 4/5 (positioned) follow the listener
 * (volume, and pan for op 4), 10 is a reservation that is dropped at once; ops 4, 5 and 9 keep the reverb in step
 * with the option when the command asked for that (time bit 1). Channels flagged 8 (paused) are skipped. */
// 0x80041630
void func_80041630(void)
{
    int i;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    for (i = 23; i >= 0; i--) {
        SoundChan *chan = &D_80080630[i];
        u16 distVolume;
        s16 distPan;
        int release = 0;

        if (chan->flags & 8) {
            continue;
        }
        switch (chan->active) {
        case 1:
        case 2:
        case 3:
            release = func_8003F5C0(chan->handle) == 0;
            break;
        case 4:
        case 5:
            func_80041024((const s32 *)chan->pos, &distVolume, &distPan);
            func_8003F450(chan->handle,
                          (((((u32)distVolume * chan->vol) >> 12) * D_80080872[0]) >> 12) << 2,
                          chan->active == 4 ? distPan << 2 : 0);
            /* fall through */
        case 9:
            if (chan->time & 2) {
                u16 reverb = func_80041178();

                if ((chan->flags & 1) ? reverb != 1 : reverb != 0) {
                    func_8003F6C8(chan->handle, reverb);
                    if (reverb != 0) {
                        chan->flags |= 1;
                    } else {
                        chan->flags &= 0xFFFE;
                    }
                }
            }
            break;
        case 10:
            release = 1;
            break;
        default:
            break;
        }
        if (release) {
            chan->active = 0;
            chan->flags = 0;
            chan->handle = -1;
        }
    }
}

/* ---- the music player ---- */
extern EnvParams D_800246C0[];   /* rows of 0x14 bytes, indexed by MusicState.index */

/* Ends one tick for a channel of the music: sets pitch only (nothing changed) or volume and pitch (resume). */
static inline __attribute__((always_inline)) void music_apply(MusicState *music, SoundChan *chan)
{
    if (music->resume == 0) {
        func_800402DC(chan);
    } else {
        func_80040278(chan);
    }
}

/* Volume of a music sound: from the sound record, shifted left by `shift`, for the two kinds of level (2, 9) that use
 * the recorded volume; -1 (the default of the sound) otherwise. */
static inline __attribute__((always_inline)) int music_volume(int sound, int shift)
{
    int kind = D_800D28C7[0];

    if (kind == 2 || kind == 9) {
        return (func_8003FC1C(sound) & 0xFFFF) << shift;
    }
    return -1;
}

/* Starts a music sound as a flat op 9 command; returns the channel it got. */
static inline __attribute__((always_inline)) s16 music_start(int sound, int vol, int prio)
{
    SndCmd cmd;

    cmd.op = 9;
    cmd.sound = sound;
    cmd.time = 2;
    cmd.vol = vol;
    cmd.pan = 0;
    cmd.pitch = -1;
    cmd.prio = prio;
    func_80041220(&cmd);
    return cmd.chan;
}

/* The state machine of the music (D_80080878): 1 = start, 2/3 = start with a changed set of sounds, 5 = playing
 * (the envelope drives the pitch of the channels), 4 = pitch rising, 6 = fading out, 0 = nothing. */
// 0x8004076C
void func_8004076C(void)
{
    MusicState *music;
    EnvParams *params;
    SoundChan *chan;
    SoundChan *chan2;
    SndCmd cmd;
    int pitch;

    if (!(Sfx_Flags[0] & 1)) {
        return;
    }
    music = (MusicState *)D_80080878[0];
    params = &D_800246C0[music->index];

    switch (music->state) {
    case 0:
        break;

    case 1:
        music->frac = 0;
        music->level = 0;
        music->state = 5;
        music->chan18 = -1;
        music->chan16 = music_start(0x38, music_volume(0x38, 1), 5);
        music->chan14 = music_start(0x37, music_volume(0x37, 2), 5);
        cmd.op = 1;
        cmd.sound = 0x39;
        cmd.time = 0;
        cmd.vol = -1;
        cmd.pan = 0;
        cmd.pitch = -1;
        cmd.prio = 5;
        func_80041220(&cmd);
        music->frac = 0;
        music->level = 0x37C;
        music->flags |= 2;
        break;

    case 2:
    case 3:
        if (music->state == 2) {
            s16 slot = music_start(0x38, music_volume(0x38, 2), 5);

            music->state = 5;
            music->chan16 = slot;
        } else {
            music->state = 5;
            music->chan16 = -1;
        }
        music->frac = 0;
        music->level = 0;
        music->chan14 = music_start(0x37, music_volume(0x37, 2), 5);
        music->chan18 = -1;
        break;

    case 5:
        if (params->unk00 == 0) {
            func_800405B4((EnvState *)music, params);
        } else {
            if (music->flags & 8) {
                music->level = params->f2;
                music->shift = 0;
            } else if (music->flags & 0x20) {
                if (music->shift != 0) {
                    music->shift--;
                }
                music->level = music->level >> 1;
            } else {
                func_800406A8((EnvState *)music, params);
            }
            if (music->level < params->f2) {
                music->level = params->f2;
            } else if (params->f8 < music->level) {
                music->level = params->f8;
            }
        }
        chan = &D_80080630[music->chan14];
        pitch = params->pitchFn(music->level);
        chan->pitch = pitch;
        if (Core_Flags & 0x40) {
            chan->pitch = (s16)pitch * 3;
        }
        music_apply(music, chan);
        if (music->chan16 != -1) {
            chan2 = &D_80080630[music->chan16];
            pitch = (s16)(((s16)chan->pitch - 0x400) / 2 + 0x400);
            chan2->pitch = pitch;
            if (Core_Flags & 0x40) {
                chan2->pitch = (s16)pitch * 3;
            }
            music_apply(music, chan2);
        }
        break;

    case 6:
        chan = &D_80080630[music->chan14];
        chan->pitch = chan->pitch - 0x1E;
        chan->vol = chan->vol - 0x1E;
        if (chan->pitch < 0x65 || chan->vol < 0x64) {
            func_80040D68();
        } else {
            func_80040278(chan);
        }
        break;

    default:                     /* 4 and anything unknown: the pitch rises until 0x2000, then plays on */
        if (music->level < 0x2000) {
            chan = &D_80080630[music->chan14];
            music->level = music->level + 0x20;
            chan->pitch = music->level;
            music_apply(music, chan);
        } else {
            music->state = 5;
            music->frac = 0;
            music->level = 0;
        }
        break;
    }
    music->resume = 0;
}

/* ---- CD audio layer (XA / CDDA music and the streaming state around it) ---- */

/* Two CD audio streams: a handle (-1 = none) and the data it was created from. */
typedef struct CdStream {
    s32 handle;
    const void *data;
} CdStream;
extern CdStream D_80082A50[2];
extern u8 D_800461E4[];
extern AssetEntry D_800625FC;            /* the XA file */
extern AssetEntry D_80061CB0[];          /* asset table, 0x14 bytes per entry */
extern struct { u16 index, value; } D_800629A8[13];    /* asset index -> XA channel + 1 */

extern s32 D_80069F20;                   /* CDDA track list for CdPlay */
extern void *D_80069F18;                 /* previous CdReadyCallback */
extern u16 D_80069F1C;                   /* 1 while our callback is installed */
extern s32 D_8006A0F4, D_8006A0F8;       /* current / end sector of the XA stream, -1 = none */
extern s16 D_8006A0FC;                   /* XA channel + 1 */
extern u16 D_8006A0E8, D_8006A0EA, D_8006A0EC;    /* volume set / wanted / current */
extern u16 D_8006A0EE;                   /* what plays: 0x4000 = CDDA, 0x2000 = XA, 0x8000 = streams; low byte = id */

/* Plays CDDA track 0..2 (2 = the first of the game tracks, plus the caller's offset). */
// 0x80042754
void func_80042754(u16 track)
{
    u8 mode;

    if (track < 3 && (u16)func_8004FC48() != 0) {
        mode = CdMode() & 0x7F;
        CdControl(0xE, &mode, 0);
        D_80069F20 = track;
        CdPlay(2, &D_80069F20, 0);
    }
}

// 0x800427CC
void func_800427CC(void)
{
    if ((u16)func_8004FC48() != 0) {
        if ((u16)Asset_LoadFromCD() == 0) {
            CdControl(9, 0, 0);          /* CdlPause */
        }
    }
}

// 0x80042818
void func_80042818(void)
{
    if ((u16)func_8004FC48() != 0) {
        if ((u16)Asset_LoadFromCD() == 0) {
            CdPlay(0, 0, 0);
            func_800427CC();
        }
    }
}

/* Starts the XA file `entry` on channel `a1`, if it is one of the known XA assets. */
// 0x8004286C
void func_8004286C(AssetEntry *entry, int a1)
{
    u8 loc[4], loc2[4], result[8], param[2], param2[2];
    int i, start;

    if ((u16)Asset_Search(entry) == 0) {
        return;
    }
    if ((u16)func_8004FC48() == 0) {
        return;
    }
    D_8006A0FC = -1;
    for (i = 0; i < 13; i++) {
        if (entry == &D_80061CB0[D_800629A8[i].index]) {
            D_8006A0FC = D_800629A8[i].value + 1;
        }
    }
    if (D_8006A0FC == -1) {
        return;
    }
    loc[0] = entry->pos[0];
    loc[1] = entry->pos[1];
    loc[2] = entry->pos[2];
    loc[3] = entry->pos[3];
    start = CdPosToInt(loc);
    D_8006A0F4 = start;
    D_8006A0F8 = start + (entry->size >> 5) / 73;
    CdIntToPos(start, loc2);
    D_80069F18 = CdReadyCallback(func_80042710);
    D_80069F1C = 1;
    param[0] = 0xC8;
    CdControlB(0xE, param, result);      /* CdlSetmode */
    param2[0] = 1;
    param2[1] = a1;
    CdControlB(0xD, param2, result);     /* CdlSetfilter */
    CdControl(0x1B, loc2, result);       /* CdlReadS */
}

/* Stops the XA stream. */
// 0x800429FC
void func_800429FC(void)
{
    if ((u16)func_8004FC48() != 0) {
        func_80042F38(0);
        D_8006A0EA = 0;
        D_8006A0EC = 0;
        if (D_8006A0F4 != -1) {
            if (D_80069F1C != 0) {
                CdReadyCallback((void (*)(int))D_80069F18);
                D_80069F18 = 0;
                D_80069F1C = 0;
            }
            func_800427CC();
        }
    }
    D_8006A0F4 = -1;
    D_8006A0F8 = -1;
}

// 0x80042A80
void func_80042A80(void)
{
    if ((u16)func_8004FC48() != 0 && D_8006A0F4 != -1) {
        func_800429FC();
        D_8006A0EE = 0;
    }
}

/* Per frame: moves the XA volume towards the wanted one and ends the stream at its end sector. */
// 0x80042AC8
void func_80042AC8(void)
{
    if (D_8006A0F4 == -1) {
        return;
    }
    if ((s16)D_8006A0EA < (s16)D_8006A0EC) {
        D_8006A0EC = D_8006A0EC - 0x80;
        if (!((s16)D_8006A0EA < (s16)D_8006A0EC)) {
            D_8006A0EC = D_8006A0EA;
        }
        func_80042F38(D_8006A0EC);
    }
    if ((s16)D_8006A0EC < (s16)D_8006A0EA) {
        D_8006A0EC = D_8006A0EC + 0x80;
        if (!((s16)D_8006A0EC < (s16)D_8006A0EA)) {
            D_8006A0EC = D_8006A0EA;
        }
        func_80042F38(D_8006A0EC);
    }
    if (!(D_8006A0F4 < D_8006A0F8)) {
        func_80042A80();
        func_80043080(D_800D28C7[0]);
    }
}

/* Stops what `flags` says is playing (CDDA / XA) or the stream with that id. */
// 0x80042BA4
void func_80042BA4(u32 flags)
{
    if ((flags & 0x4000) || (flags & 0x2000)) {
        func_80042A80();
        func_80042818();
    } else {
        func_800456D4(D_80082A50[flags & 0xFF].handle);
        func_8004574C();
    }
    D_8006A0EE = 0;
}

/* Starts music: bit 0x4000 = CDDA track (id + 2), 0x2000 = XA, 0x8000 = stream `id`. */
// 0x80042C10
void func_80042C10(u32 flags)
{
    u32 id = flags & 0xFF;
    int vol;
    CdStream *s;

    if (flags & 0x4000) {
        func_80042A80();
        func_80042818();
        if (id == 0) {
            func_80042F38(func_80043030());
            func_80042754(id + 2);
        }
    } else if (flags & 0x2000) {
        func_80042F38(func_80043030());
        func_8004286C(&D_800625FC, id);
    } else if (flags & 0x8000) {
        vol = (func_80043030() * 127) / 4096;
        s = &D_80082A50[id];
        if (func_80045560(s->handle, 1, 1, (u8)vol) != -1) {
            func_8004578C(s->handle, (u8)vol, 0x40);
        }
    }
    D_8006A0EE = flags;
}

// 0x80042D34
void func_80042D34(void)
{
    int i;

    func_80042818();
    func_80042A80();
    for (i = 0; i < 2; i++) {
        if (D_80082A50[i].handle != -1) {
            func_800456D4(D_80082A50[i].handle);
            func_8004574C();
        }
    }
    D_8006A0EE = 0;
}

// 0x80042DB0
void func_80042DB0(void)
{
    int i;

    Sfx_Flags[0] |= 4;
    func_80043240();
    if (D_8006A0EE & 0x6000) {
        func_80042BA4(D_8006A0EE);
    } else {
        for (i = 0; i < 2; i++) {
            if (D_80082A50[i].handle != -1) {
                func_800456D4(D_80082A50[i].handle);
            }
        }
    }
}

// 0x80042E54
void func_80042E54(void)
{
    if (Sfx_Flags[0] & 4) {
        func_80043080(D_800D28C7[0]);
        func_80043144();
        Sfx_Flags[0] &= 0xFFFB;
    }
}

// 0x80042EAC
int func_80042EAC(const u8 *p)
{
    func_80042C10(p[1] | 0x2000);
    return 3;
}

// 0x80042ED0
void func_80042ED0(void)
{
    int i;

    func_80045EF4();
    for (i = 0; i < 2; i++) {
        D_80082A50[i].handle = -1;
        D_80082A50[i].data = 0;
    }
    D_80082A50[0].data = D_800461E4;
    D_80082A50[0].handle = func_80045CC4(D_800461E4, 0xC0);
}

// 0x80042F38
void func_80042F38(u16 volume)
{
    func_8003F420(volume ? volume * 4 - 1 : 0);
}

/* Sets the music volume (also for the streams). */
// 0x80042F70
void func_80042F70(u16 volume)
{
    int i;

    D_8006A0E8 = volume;
    if (D_8006A0EE & 0x6000) {
        func_80042F38(volume);
    }
    for (i = 0; i < 2; i++) {
        if (D_80082A50[i].handle != -1) {
            func_8004578C(D_80082A50[i].handle, volume ? (u8)((volume - 1) / 32) : 0, 0x40);
        }
    }
}

/* ---- music control around the CD layer ---- */

extern u16 D_8007C76A[];                   /* music id (flags word for func_80042C10) of the current level, 0xFFFF = none */
extern s8 D_8006A0F0;
extern struct { u16 index, value; } D_800629DC[];    /* per level kind: XA asset + first channel */
typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;
extern QueueObj *D_800D2AB0[];

/* Resets the CD layer and sets the default volumes. */
// 0x8004303C
void func_8004303C(void)
{
    func_80042738();
    func_80042ED0();
    D_8006A0EE = 0;
    D_8006A0F0 = -1;
    func_80042F38(0);
    func_80042F70(ONE);
}

/* Starts the level's music, unless `a` is 0xFF. */
// 0x80043080
void func_80043080(u16 a)
{
    if (a != 0xFF && D_8007C76A[0] != 0xFFFF) {
        func_80042C10(D_8007C76A[0]);
    }
}

/* Sets the wanted XA volume to a percentage `a` of the music volume, in the levels that use XA. */
// 0x800430C0
void func_800430C0(int a)
{
    u32 kind = D_800D28C7[0];

    if (kind == 0 || kind - 0x10 < 2) {
        if (D_8006A0F4 != -1) {
            D_8006A0EA = (func_80040160() * a) / 100;
        }
    }
}

/* Starts a random XA ambience (one of two channels) when the level is idle and nothing plays. */
// 0x80043144
void func_80043144(void)
{
    LevelInfo *level = (LevelInfo *)D_800D26F8[0]->field38;
    u32 kind = D_800D28C7[0];
    int idx, r;

    if (kind == 0 || kind == 0x10) {
        if (level->f4C == 0 && D_800D2AB0[0]->field0C == 0 && D_8006A0F4 == -1 &&
            (func_8004F924() & 0x3F) == 0) {
            idx = (u8)func_80032CCC(level->f28);
            func_80042F38(0);
            D_8006A0EA = 0;
            D_8006A0EC = 0;
            r = func_8004F924();
            func_8004286C(&D_80061CB0[D_800629DC[idx].index], (u16)(D_800629DC[idx].value + (r & 1)));
        }
    }
}

// 0x80043240
void func_80043240(void)
{
    u32 kind = D_800D28C7[0];

    if (kind == 0 || kind - 0x10 < 2) {
        func_800429FC();
        func_80042F38(func_80043030());
    }
}

/* Plays XA channel `n` (1-based; 1..15 of the first file, then the second) chosen by the current scene. */
// 0x8004328C
void func_8004328C(int n)
{
    u16 first, second, ch;
    int s0 = n - 1;

    u16 scene = func_8002CD74();

    /* if-chain: a switch would make GCC emit lookup tables in .sdata */
    if (scene == 1) {
        first = 0x6F; second = 0x70;
    } else if (scene == 2) {
        first = 0x73; second = 0x74;
    } else if (scene == 3) {
        first = 0x75; second = 0x76;
    } else if (scene == 4) {
        first = 0x71; second = 0x72;
    } else {
        first = 0x6D; second = 0x6E;
    }
    func_80042A80();
    D_8006A0EA = func_80040160();
    D_8006A0EC = D_8006A0EA;
    func_80042F38(D_8006A0EA);
    ch = (u16)s0;
    if (ch < 0xF) {
        func_8004286C(&D_80061CB0[first], ch);
    } else {
        func_8004286C(&D_80061CB0[second], (u16)(s0 - 0xF));
    }
}

// 0x80043390
void func_80043390(void)
{
    func_800429FC();
}

/* ---- pad input ---- */

/* One controller port (0xE4 bytes, two of them at 0x80082AB0). */
typedef struct PadPort {
    u32 state;                   /* 0x00: 0 = none, 1 = unsupported pad, 2 = after init, 3 = replay, 4 = recording */
    s16 type;                    /* 0x04: pad type (high nibble of the id byte), 0xFF = none */
    u16 f06;                     /* 0x06: 0x40 */
    u16 missing;                 /* 0x08: frames without a pad */
    u16 repeat;                  /* 0x0A: remaining repeats of the current recorded entry */
    u16 recLast;                 /* 0x0C: last recorded buttons, 0xFFFF = none */
    u16 recIndex;                /* 0x0E */
    u32 f10;
    struct { u16 value; u8 state; u8 count; } f14[30];    /* 0x14: script slots: current command, state, repeat counter */
    u16 f8C, f8E;
    u16 buttons;                 /* 0x90: raw buttons (active low) */
    u16 f92, f94;
    u16 prev;                    /* 0x96 */
    u16 pressed;                 /* 0x98 */
    u16 released;                /* 0x9A */
    u16 held;                    /* 0x9C: frames since the last release */
    u8 stick[4];                 /* 0x9E */
    u16 pad0A2;
    u16 maskA[16];               /* 0xA4 */
    u16 maskB[16];               /* 0xC4 */
} PadPort;
typedef char PadPort_size_check[sizeof(PadPort) == 0xE4 ? 1 : -1];
typedef struct PadRec { u16 value; u16 count; } PadRec;
typedef struct PadOut { u16 buttons; u8 stick[4]; } PadOut;

extern PadPort D_80082AB0[2];
extern u8 D_80082A68[];                  /* two raw pad buffers of 0x22 bytes */
extern PadRec *D_80082A60[];             /* [0]: recorded input */
extern u32 D_80082A64[];                 /* [0]: its capacity */
extern u16 D_80024804[];                 /* default button masks */
extern u16 D_800629F6, D_800629F8, D_800629FA, D_80069D8A;
void InitPAD(u8 *buf1, int len1, u8 *buf2, int len2);
int StartPAD(void);
void func_80043484(u8 *obj);

// 0x800433EC
void func_800433EC(u32 a)
{
    int i, k;

    for (i = 0; i < 2; i++) {
        D_80082AB0[i].f10 = a;
        D_80082AB0[i].f8C = 0;
        D_80082AB0[i].f8E = 0;
        for (k = 0; k < 30; k++) {
            D_80082AB0[i].f14[k].value = 0;
            D_80082AB0[i].f14[k].state = 7;
        }
    }
}

// 0x800434B4
void func_800434B4(u16 idx)
{
    func_80043484((u8 *)&D_80082AB0[idx]);
}

// 0x800434F4
void func_800434F4(void)
{
    int i, k;
    PadPort *p;
    u8 *raw;

    for (i = 0; i < 2; i++) {
        p = &D_80082AB0[i];
        for (k = 0; k < 16; k++) {
            p->maskA[k] = D_80024804[k];
            p->maskB[k] = D_80024804[k];
        }
        p->state = 2;
        p->recLast = 0xFFFF;
        p->repeat = 1;
        p->stick[0] = 0x80;
        p->stick[1] = 0x80;
        p->stick[2] = 0x80;
        p->stick[3] = 0x80;
        p->missing = 0;
        p->recIndex = 0;
        p->held = 0;
        p->f06 = 0x40;
    }
    InitPAD(D_80082A68, 0x22, D_80082A68 + 0x22, 0x22);
    StartPAD();
    VSync(0);
    D_80082A60[0] = 0;
    D_80082A64[0] = 0;
    for (i = 0; i < 2; i++) {
        raw = D_80082A68 + 0x22 * i;
        p = &D_80082AB0[i];
        if (raw[0] != 0xFF) {
            p->type = raw[1] >> 4;
        } else {
            p->type = 0xFF;
            p->state = 0;
        }
    }
    func_800433EC(0);
    D_800629FA = 1;
}

// 0x800436DC
void func_800436DC(s16 i)
{
    PadPort *p = &D_80082AB0[i];

    p->recIndex = 0;
    p->recLast = 0xFFFF;
    p->repeat = 1;
    p->prev = 0xFFFF;
    p->pressed = 0xFFFF;
    p->released = 0xFFFF;
    p->f92 = 0xFFFF;
    p->f94 = 0xFFFF;
    p->buttons = 0xFFFF;
}

/* Decodes a raw pad buffer (digital pad 4, analog 7) into buttons and sticks. */
// 0x80043738
void func_80043738(PadPort *p, const u8 *raw, PadOut *out)
{
    u32 type = raw[1] >> 4;

    p->type = type;
    if (type == 4) {
        out->buttons = *(const u16 *)(raw + 2);
        out->stick[0] = 0x80;
        out->stick[1] = 0x80;
        out->stick[2] = 0x80;
        out->stick[3] = 0x80;
    } else if (type == 7) {
        out->buttons = *(const u16 *)(raw + 2);
        out->stick[0] = raw[6];
        out->stick[1] = raw[7];
        out->stick[2] = raw[4];
        out->stick[3] = raw[5];
        if (~out->buttons & 2) {
            out->buttons = out->buttons & ~p->maskA[5];
        }
        if (~out->buttons & 4) {
            out->buttons = out->buttons & ~p->maskA[6];
        }
    } else {
        if (p->state != 3) {
            p->state = 1;
        }
        out->buttons = 0xFFFF;
        out->stick[0] = 0x80;
        out->stick[1] = 0x80;
        out->stick[2] = 0x80;
        out->stick[3] = 0x80;
    }
}

/* Per frame update of one port: pad presence, the stick as d-pad (D_800629F8), recording and replay of input. */
// 0x80043848
void func_80043848(s16 idx)
{
    PadPort *p = &D_80082AB0[idx];
    u32 a2;
    PadRec *rec;

    D_800629F6 = 1;
    if (D_80082A68[34 * idx] == 0xFF) {
        p->missing = p->missing + 1;
        if (p->state == 3) {
            p->missing = 0;
        } else if (p->missing >= 6) {
            p->type = 0xFF;
            p->state = 0;
            return;
        }
    }
    if (p->pressed != 0xFFFF) {
        p->held = 0;
    }
    if (p->released == 0xFFFF) {
        p->held = p->held + 1;
    }
    a2 = p->buttons;
    if (D_800629F8 == 1) {
        if (p->stick[0] >= 0xB1) {
            a2 &= 0xFFDF;
        } else if (p->stick[0] < 0x50) {
            a2 &= 0xFF7F;
        }
        if (p->stick[1] < 0x50) {
            a2 &= 0xFFEF;
        } else if (p->stick[1] >= 0xB1) {
            a2 &= 0xFFBF;
        }
    }
    if (idx == 0) {
        if (p->state == 4) {
            if (p->recIndex < D_80082A64[0]) {
                if (p->recLast == a2) {
                    D_80082A60[0][p->recIndex].count++;
                } else {
                    p->recIndex = p->recIndex + 1;
                    D_80082A60[0][p->recIndex].count = 1;
                    D_80082A60[0][p->recIndex].value = a2;
                    p->recLast = a2;
                }
            }
        }
        if (p->state == 3 && D_80069D8A != 0) {
            if (a2 == 0xFFFF) {
                rec = D_80082A60[0];
                if (p->repeat == 0) {
                    if (p->recIndex < D_80082A64[0]) {
                        p->recIndex = p->recIndex + 1;
                        p->repeat = rec[p->recIndex].count;
                        a2 = rec[p->recIndex].value;
                    }
                } else {
                    a2 = rec[p->recIndex].value;
                }
                p->repeat = p->repeat - 1;
            } else {
                a2 = 0xFFF7;
            }
        }
    }
    p->pressed = ~p->prev | a2;
    p->released = ~a2 | p->prev;
    p->prev = a2;
}

/* Reads the raw pad buffer of port `idx` into the port; returns the first byte (0xFF = no pad). */
// 0x80043B30
u8 func_80043B30(s16 idx)
{
    PadPort *p = &D_80082AB0[idx];
    u8 *raw = D_80082A68 + 34 * idx;
    u8 first = raw[0];
    PadOut out;

    if (first != 0xFF) {
        func_80043738(p, raw, &out);
        p->stick[0] = out.stick[0];
        p->stick[1] = out.stick[1];
        p->stick[2] = out.stick[2];
        p->stick[3] = out.stick[3];
        p->f92 = ~p->buttons | out.buttons;
        p->f94 = ~out.buttons | p->buttons;
        p->buttons = out.buttons;
    }
    return first;
}

/* Per frame: updates both ports according to their state. */
// 0x80043C18
void func_80043C18(void)
{
    u16 i;
    PadPort *p;

    for (i = 0; i < 2; i++) {
        p = &D_80082AB0[i];
        if (p->state == 1) {
            if ((u16)func_800433CC((u16)p->type) != 0) {
                p->state = 2;
            }
            func_80043848(i);
            func_80043484((u8 *)p);
        } else if (p->state == 2) {
            func_80043848(i);
        } else if (p->state == 3 || p->state == 4) {
            func_80043848(i);
            D_80082AB0[i].stick[0] = 0x80;
            D_80082AB0[i].stick[1] = 0x80;
            D_80082AB0[i].stick[2] = 0x80;
            D_80082AB0[i].stick[3] = 0x80;
        } else if (p->state == 0) {
            if (D_80082A68[34 * i] == 0xFF) {
                p->missing = 5;
            } else if (p->missing != 0) {
                p->missing = p->missing - 1;
            } else if (p->state != 3) {
                p->state = 2;
            }
            func_80043484((u8 *)p);
        }
    }
}

/* Sets the recording buffer (`size` bytes, 4 per entry, the first entry is spare); returns 0 if unusable. */
// 0x80043DA4
int func_80043DA4(PadRec *buf, u32 size)
{
    u32 cap;

    if (buf == 0) {
        return 0;
    }
    D_80082A60[0] = buf;
    cap = (size >> 2) - 1;
    D_80082A64[0] = cap;
    if (cap == 0) {
        D_80082A64[0] = 0;
        return 0;
    }
    return 1;
}

/* Starts recording the input of port `idx` into `buf`. */
// 0x80043DE0
void func_80043DE0(s16 idx, PadRec *buf, u32 size)
{
    u32 i;

    if ((u16)func_80043DA4(buf, size) != 0) {
        for (i = 0; i < D_80082A64[0]; i++) {
            D_80082A60[0][i].value = 0xFFFF;
            D_80082A60[0][i].count = 0;
        }
        func_800436DC(idx);
        D_80082AB0[idx].state = 4;
    }
}

// 0x80043E9C
void func_80043E9C(s16 idx)
{
    func_800436DC(idx);
    D_80082AB0[idx].state = 2;
}

/* Starts replaying the recording `buf` on port `idx`. */
// 0x80043EF0
void func_80043EF0(s16 idx, PadRec *buf, u32 size)
{
    PadPort *p;

    if ((u16)func_80043DA4(buf, size) != 0) {
        func_800436DC(idx);
        p = &D_80082AB0[idx];
        p->state = 3;
        p->recIndex = 0;
        p->repeat = D_80082A60[0][0].count;
    }
}

// 0x80043F78
void func_80043F78(s16 idx)
{
    func_800436DC(idx);
    D_80082AB0[idx].state = 2;
}

/* ---- pad scripts (button sequences / combos) ---- */

/* A command of a pad script (6 bytes; the commands overlap on purpose: command +1 is read for look-ahead). */
typedef struct PadCmd {
    u8 kind;                     /* state the slot gets */
    u8 count;                    /* repeat count the slot gets */
    u16 value;                   /* buttons that must match... */
    u16 mask;                    /* ...under this mask */
} PadCmd;
/* An entry of a pad script table (8 bytes; the table ends with cmds == NULL). */
typedef struct PadScript {
    PadCmd *cmds;
    u16 f4;
    u16 f6;
} PadScript;

extern u16 D_800629F4;
extern u8 D_8006A078;
extern u16 D_80024880[];                 /* rows of 16 indices into D_80024804 */

/* Runs the script table of port `p` (p->f10) against the current buttons: up to 30 slots, each a small state machine. */
// 0x80043FCC
void func_80043FCC(PadPort *p)
{
    u16 cur = ((u32)(Core_State - 0xC) < 2) ? p->prev : p->buttons;
    PadScript *s = (PadScript *)p->f10;
    PadCmd *rec;
    int k = 0;
    int a, res;
    u16 v;

    if (s == 0 || s->cmds == 0) {
        return;
    }
    while (30 - k > 0) {
        rec = s->cmds + (s16)p->f14[k].value;
        a = 4;
        res = 4;
        switch ((u8)p->f14[k].state < 9 ? p->f14[k].state : 99) {
        case 0:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                res = 0;
            }
            break;
        case 1:
            res = (((cur ^ rec->value) & rec->mask) == 0) ? 4 : 2;
            break;
        case 2:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                goto dec_count;
            }
            res = 2;
            break;
        case 3:
            if (((cur ^ rec->value) & rec->mask) == 0) {
                goto dec_count;
            }
            goto advance;
        case 4:
            if (((cur ^ rec[1].value) & rec[1].mask) == 0) {
                v = p->f14[k].value;
                a = 0;
                goto set_value;
            }
            if (((cur ^ rec->value) & rec->mask) != 0) {
                goto advance;
            }
            goto dec_count;
        case 5:
            if (((cur ^ rec->value) & rec->mask) != 0) {
                goto advance;
            }
            p->f14[k].count = p->f14[k].count - 1;
            res = (p->f14[k].count != 0) ? 4 : 3;
            break;
        case 6:
            res = 2;
            p->f8E = 0x64;
            p->f8C = s->f4;
            break;
        case 7:
            res = 2;
            break;
        case 8:
            if (((cur ^ (u16)~p->maskA[rec->value]) & rec->mask) == 0) {
                goto dec_count;
            }
            goto advance;
        default:
            break;
        }
        goto stage2;

    dec_count:
        p->f14[k].count = p->f14[k].count - 1;
        if (p->f14[k].count != 0) {
            res = a;
            goto stage2;
        }
    advance:
        v = p->f14[k].value;
        a = 1;
    set_value:
        p->f14[k].value = v + 1;
        res = a;

    stage2:
        switch (res) {
        case 0:
            rec = s->cmds + (s16)p->f14[k].value;
            p->f14[k].state = rec->kind;
            p->f14[k].count = rec->count;
            break;
        case 1:
            rec = s->cmds + (s16)p->f14[k].value;
            if (rec->kind == 8) {
                if (((cur ^ (u16)~p->maskA[rec->value]) & rec->mask) != 0) {
                    p->f14[k].state = 0;
                    p->f14[k].value = 0;
                    break;
                }
            } else if (((cur ^ rec->value) & rec->mask) != 0) {
                p->f14[k].state = 0;
                p->f14[k].value = 0;
                break;
            }
            p->f14[k].state = rec->kind;
            p->f14[k].count = rec->count;
            break;
        case 2:
            p->f14[k].state = 0;
            p->f14[k].value = 0;
            break;
        case 3:
            p->f14[k].state = 1;
            break;
        default:
            break;
        }
        k++;
        s++;
        if (s->cmds == 0) {
            return;
        }
    }
}

/* Reads the ports (stick as d-pad bits in D_800629F4 for port 0) and runs the scripts. */
// 0x800442FC
void func_800442FC(void)
{
    int i;
    u8 sx, sy;
    u16 bits;

    if (D_800629FA == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (i == 0 && D_800629F6 != 0) {
            sx = D_80082AB0[0].stick[0];
            sy = D_80082AB0[0].stick[1];
            bits = (sx < 0x50) << 2;
            if (!(sx < 0xB1)) {
                bits |= 8;
            }
            if (sy < 0x50) {
                bits |= 1;
            }
            if (!(sy < 0xB1)) {
                bits |= 2;
            }
            D_800629F4 = bits;
            D_800629F6 = 0;
        }
        if (func_80043B30(i) != 0xFF && i == 0) {
            if (D_80082AB0[0].f8E != 0) {
                D_80082AB0[0].f8E = D_80082AB0[0].f8E - 1;
                if (D_80082AB0[0].f8E == 0) {
                    D_80082AB0[0].f8C = 0;
                }
            }
            if (D_80082AB0[0].f06 & 0x40) {
                func_80043FCC(&D_80082AB0[0]);
            }
        }
    }
}

/* Selects button layout `a` for port 0 (rows of D_80024880). */
// 0x80044484
void func_80044484(u16 a)
{
    int k;

    D_8006A078 = a;
    for (k = 0; k < 16; k++) {
        D_80082AB0[0].maskA[k] = D_80024804[D_80024880[a * 16 + k]];
    }
}

/* Reads a variable-length number (7 bits per byte, high bit = more) and advances *pp. */
// 0x800444F8
u32 func_800444F8(const u8 **pp)
{
    const u8 *q = *pp;
    u32 v = *q & 0x7F;
    u32 b;

    if (*q & 0x80) {
        do {
            v <<= 7;
            *pp = q + 1;
            b = q[1];
            q++;
            v += b & 0x7F;
        } while (b & 0x80);
    }
    *pp = *pp + 1;
    return v;
}

/* Reads a big-endian word and advances *pp by 4. */
// 0x80044588
u32 func_80044588(const u8 **pp)
{
    const u8 *q = *pp;
    u32 v;

    *pp = q + 1;
    v = (u32)q[0] << 24;
    *pp = q + 2;
    v |= (u32)q[1] << 16;
    *pp = q + 3;
    v |= (u32)q[2] << 8;
    *pp = q + 4;
    return v | q[3];
}

/* ---- active notes (voices started by the music scripts) ---- */

/* One of 24 notes at 0x80082EA8 (0x10 bytes). */
typedef struct NoteSlot {
    u8 note;                     /* 0x00: note number */
    u8 chan;                     /* 0x01: script channel, 0xFF = free */
    u8 pad[2];
    s32 handle;                  /* 0x04: voice handle, -1 = none */
    s32 owner;                   /* 0x08: owner id (D_8006A10C of the song), -1 = none */
    s32 timer;                   /* 0x0C: remaining ticks, -1 = until released */
} NoteSlot;
extern NoteSlot D_80082EA8[24];
extern s32 D_8006A10C;
extern u8 D_80082C84[];          /* songs, 560 bytes each, the first word is the tick */
extern s16 D_80062AC8[];         /* pitch table, 0x3C entries */

/* Releases the voice of a note slot and marks the slot free. */
#define NOTE_FREE(n)     do {         func_8003F55C((n)->handle);         (n)->handle = -1;         (n)->owner = -1;         (n)->timer = -1;         (n)->chan = 0xFF;     } while (0)

/* Pitch of table entry `idx`, moved by `percent` towards its next (percent > 0) or previous neighbour. */
// 0x800445FC
int func_800445FC(int idx, int percent)
{
    int pitch = D_80062AC8[idx];
    int other, diff;

    if (percent == 0) {
        return pitch;
    }
    if (percent > 0) {
        other = (idx == 0x3B) ? pitch : D_80062AC8[idx + 1];
    } else {
        other = (idx != 0) ? D_80062AC8[idx - 1] : pitch;
    }
    diff = other - pitch;
    if (diff < 0) {
        diff = -diff;
    }
    pitch += (percent * ((int)((u32)diff << 16) / 100)) >> 16;
    if (pitch < D_80062AC8[0]) {
        pitch = D_80062AC8[0];
    } else if (D_80062AC8[0x3B] < pitch) {
        pitch = D_80062AC8[0x3B];
    }
    return pitch;
}

/* Releases the notes `note` of channel `chan` that belong to the current song. */
// 0x800446CC
void func_800446CC(u8 chan, u8 note)
{
    int i;

    for (i = 0; i < 24; i++) {
        if (D_80082EA8[i].note == note && D_80082EA8[i].chan == chan && D_80082EA8[i].owner == D_8006A10C &&
            D_80082EA8[i].handle != -1) {
            NOTE_FREE(&D_80082EA8[i]);
        }
    }
}

/* Counts the timers of the notes of song `owner` down by its tick (D_80082C84 table) and frees those that ran out. */
// 0x800447A4
void func_800447A4(int owner)
{
    s32 tick = *(s32 *)((u8 *)D_80082C84 + 560 * owner);
    int i;

    for (i = 0; i < 24; i++) {
        NoteSlot *n = &D_80082EA8[i];

        if (n->owner == owner && n->handle != -1 && n->timer != -1) {
            n->timer = n->timer - tick;
            if (n->timer <= 0) {
                NOTE_FREE(n);
            }
        }
    }
}

/* Frees all notes of song `owner`. */
// 0x80044888
void func_80044888(int owner)
{
    int i;

    for (i = 0; i < 24; i++) {
        if (D_80082EA8[i].owner == owner && D_80082EA8[i].handle != -1) {
            NOTE_FREE(&D_80082EA8[i]);
        }
    }
}

/* ---- starting notes, reverb presets ---- */

/* Per channel setup of a song (8 bytes; D_8006A104 points to the channels of the current song). */
typedef struct NoteChan {
    u8 sound;                    /* 0x00: sound offset */
    u8 volume;                   /* 0x01 */
    u8 pan;                      /* 0x02: 0x40 = middle */
    u8 reverb;                   /* 0x03 */
    u8 bank;                     /* 0x04: sound bank (times 0x80) */
    u8 pad[3];
} NoteChan;
/* A reverb preset (12 bytes, 14 of them at D_80062A20). */
typedef struct ReverbPreset {
    s32 mode;
    u16 left, right;
    s16 delay, feedback;
} ReverbPreset;

extern NoteChan *D_8006A104;
extern u8 D_8006A100;            /* base pan of the song */
extern s16 D_8006A110;           /* pitch bend in percent */
extern u16 D_8006A112;           /* sound number offset */
extern u8 D_8006A114;            /* master volume of the song */
extern ReverbPreset D_80062A20[];
extern const ReverbPreset *D_8006A118;   /* preset in use */
extern u8 D_80082E28[];          /* per song: 16 channel setups of 8 bytes at 560 byte stride */
extern s32 D_80082C80[];         /* songs, 560 bytes each, the word before the tick (see D_80082C84): tempo */
void func_800445DC(u8 *p);

/* Starts note `note` on script channel `chan` with velocity `vel` (0 = release it) and a length of `len` ticks (-1 = open). */
// 0x80044928
void func_80044928(u8 chan, u8 note, u8 vel, int len)
{
    NoteChan *cfg;
    NoteSlot *slot;
    VoiceCtx ctx;
    int idx = note - 0x24;
    int pan, pitch, handle;

    if (vel == 0) {
        func_800446CC(chan, (u8)idx);
        return;
    }
    cfg = &D_8006A104[chan];
    pan = (D_8006A100 - 0x40) + cfg->pan;
    if (pan >= 0x80) {
        pan = 0x7F;
    } else if (pan < 0) {
        pan = 0;
    }
    pitch = func_800445FC(idx, D_8006A110);
    ctx.sound = cfg->sound + D_8006A112 + (cfg->bank << 7);
    ctx.vol = (((D_8006A114 * vel) * cfg->volume) / 0x4000) << 4;
    ctx.pan = (pan - 0x40) << 8;
    ctx.pitch = pitch;
    ctx.reverb = cfg->reverb;
    handle = func_8003F33C(&ctx, 2);
    if (handle != -1) {
        slot = &D_80082EA8[(u8)handle];
        slot->handle = handle;
        slot->note = idx;
        slot->chan = chan;
        slot->pad[0] = vel;
        slot->owner = D_8006A10C;
        if (len == -1) {
            slot->timer = len;
        } else {
            slot->timer = len * *(s32 *)((u8 *)D_80082C80 + 560 * D_8006A10C);
        }
    }
}

/* Resets the 16 channel setups of song `song` and frees its notes. */
// 0x80044AE0
void func_80044AE0(int song)
{
    int i;

    for (i = 0; i < 16; i++) {
        func_800445DC(D_80082E28 + 560 * song + 8 * i);
    }
    func_80044888(song);
}

/* Sets reverb preset `preset` (0 = off, 1..13), remembering the flag at p[3]. */
// 0x80044B58
void func_80044B58(u8 *p, u8 preset)
{
    SpuReverbAttr attr;
    const ReverbPreset *cfg;

    if (preset == 0) {
        p[3] = 0;
        return;
    }
    p[3] = 1;
    if (preset < 0xE) {
        cfg = &D_80062A20[preset];
        if (cfg != D_8006A118) {
            attr.mode = cfg->mode;
            attr.depth.left = cfg->left;
            attr.depth.right = cfg->right;
            attr.delay = cfg->delay;
            attr.feedback = cfg->feedback;
            D_8006A118 = cfg;
            func_8003F728(&attr);
        }
    }
}

/* Sets the reverb depth of the current preset: `vol` (0..255) on the left (flag 0) or the right (flag non-zero) side. */
// 0x80044BF4
void func_80044BF4(u8 vol, int right)
{
    SpuReverbAttr attr;
    const ReverbPreset *cfg;
    u16 v = vol << 8;

    if (right == 0) {
        attr.depth.left = v;
        attr.depth.right = D_8006A118->right;
    } else {
        attr.depth.right = v;
        attr.depth.left = D_8006A118->left;
    }
    cfg = D_8006A118;
    attr.mode = cfg->mode;
    attr.delay = cfg->delay;
    attr.feedback = cfg->feedback;
    func_8003F728(&attr);
}

/* ---- the music script interpreter (MIDI-like tracks) ---- */

/* One track of a song (0x14 bytes, 20 per song from offset 0x20; track 0 holds the tempo events). */
typedef struct SongTrack {
    const u8 *start;             /* 0x00: the track data */
    const u8 *cursor;            /* 0x04: next event, NULL = finished */
    u32 len;                     /* 0x08: size of the track data */
    s32 timer;                   /* 0x0C: ticks until the next event */
    u8 status;                   /* 0x10: status byte of the current event */
    u8 last;                     /* 0x11: last status byte of a channel event (running status) */
    u16 flags;                   /* 0x12: 1 = end of track, 2 = muted, 4 = notes have a length */
} SongTrack;

/* Header of a song (560 bytes). */
typedef struct Song {
    const u8 *data;              /* 0x00: the song file, NULL = slot free */
    const u8 *pos;               /* 0x04: read position while the header is parsed */
    s32 scale;                   /* 0x08: ticks per delta unit */
    s32 step;                    /* 0x0C: ticks per update */
    s16 division;                /* 0x10 */
    s16 hdrLen;                  /* 0x12: length of the file header */
    u16 bend;                    /* 0x14: pitch bend in percent */
    u16 soundBase;               /* 0x16 */
    u8 pan;                      /* 0x18 */
    u8 volume;                   /* 0x19 */
    u8 flags;                    /* 0x1A: 1 = stopped, 2 = looping, 4 = all tracks finished */
    u8 numTracks;                /* 0x1B */
    u16 format;                  /* 0x1C: file format, 0x512 = music with timed notes */
    u8 pad1E[2];
    SongTrack tracks[20];        /* 0x20 */
    NoteChan chans[16];          /* 0x1B0 */
} Song;

extern s32 D_8006A108;           /* tempo read from a tempo event */
u32 func_800444F8(const u8 **pp);
void func_800446CC(u8 chan, u8 note);
void func_80044888(int owner);
void func_80044928(u8 chan, u8 note, u8 vel, int len);
void func_80044B58(u8 *p, u8 preset);
void func_80044BF4(u8 vol, int right);

/* Applies controller `ctrl` = `val` to the channel setup `c`. */
// 0x80044C74
void func_80044C74(NoteChan *c, u8 ctrl, u8 val)
{
    switch (ctrl) {
    case 7:
        c->volume = val;
        break;
    case 10:
        c->pan = val;
        break;
    case 11:
        func_80044B58((u8 *)c, val);
        break;
    case 12:
        func_80044BF4(val, 0);
        break;
    case 13:
        func_80044BF4(val, 1);
        break;
    case 14:
        c->bank = val;
        break;
    default:
        if (ctrl >= 0x7B && ctrl < 0x80) {
            func_80044888(D_8006A10C);
        }
        break;
    }
}

/* Executes a channel event of track `t`; returns 0, or -0x3C for an unknown event. */
// 0x80044D78
int func_80044D78(SongTrack *t)
{
    int ret = 0;
    int chan;
    u8 note, vel, ctrl, val;

    if (!(t->status & 0x80)) {
        t->cursor--;
        t->status = t->last;
    }
    chan = t->status & 0xF;
    switch (t->status & 0xF0) {
    case 0x80:
        note = *t->cursor++;
        t->cursor++;
        func_800446CC(chan, note - 0x24);
        break;
    case 0x90:
        note = *t->cursor++;
        vel = *t->cursor++;
        if (!(t->flags & 2)) {
            if (t->flags & 4) {
                u32 len = func_800444F8(&t->cursor);
                func_80044928(chan, note, vel, len);
            } else {
                func_80044928(chan, note, vel, -1);
            }
        }
        break;
    case 0xA0:
    case 0xE0:
        t->cursor += 2;
        break;
    case 0xB0:
        ctrl = *t->cursor++;
        val = *t->cursor++;
        func_80044C74(&D_8006A104[chan], ctrl, val);
        break;
    case 0xC0:
        D_8006A104[chan].sound = *t->cursor++;
        break;
    case 0xD0:
        t->cursor++;
        break;
    default:
        ret = -0x3C;
        break;
    }
    return ret;
}

/* Skips the data of the system event 0xF2 (2 bytes) or 0xF3 (1 byte). */
// 0x80044F98
void func_80044F98(SongTrack *t)
{
    if (t->status == 0xF2) {
        t->cursor += 2;
    } else if (t->status == 0xF3) {
        t->cursor += 1;
    }
}

/* Skips a block of data (variable-length size). */
// 0x80044FE0
void func_80044FE0(SongTrack *t)
{
    u32 n = func_800444F8(&t->cursor);

    t->cursor += n;
}

/* Executes a meta event: tempo (0x51), end of track (0x2F), skips the known text/data ones; returns 0 or -0x3B. */
// 0x8004501C
int func_8004501C(SongTrack *t)
{
    const u8 *c = t->cursor;
    int type = *c;
    int ret = 0;

    t->cursor = c + 1;
    if (type == 0x51) {
        t->cursor = c + 3;
        D_8006A108 = c[2] << 16;
        D_8006A108 += c[3] << 8;
        D_8006A108 += c[4];
        t->cursor = c + 5;
    } else if (type == 0x2F) {
        t->flags |= 1;
    } else if (type < 8 || type == 0x20 || type == 0x54 || type == 0x58 || type == 0x59 || type == 0x7F) {
        u32 n = func_800444F8(&t->cursor);

        t->cursor += n;
    } else {
        ret = -0x3B;
    }
    return ret;
}

/* Reads and executes one event of track `t`; returns 0 or an error code. */
// 0x80045170
int func_80045170(SongTrack *t)
{
    int ret = 0;
    u8 st = *t->cursor;

    t->cursor++;
    t->status = st;
    if (st == 0xFF) {
        ret = func_8004501C(t);
    } else if (st == 0xF0 || st == 0xF7) {
        func_80044FE0(t);
    } else if (st == 0xF2 || st == 0xF3) {
        func_80044F98(t);
    } else {
        func_80044D78(t);
        t->last = st;
    }
    return ret;
}

/* Advances all tracks of song `s` by one update: runs the events that are due; returns 0 or a negative error code. */
// 0x80045228
int func_80045228(Song *s)
{
    int i, a0, a1;

    D_8006A108 = 0;
    D_8006A104 = s->chans;
    D_8006A114 = s->volume;
    D_8006A112 = s->soundBase;
    D_8006A110 = s->bend;
    D_8006A100 = s->pan;
    for (i = 1; i < s->numTracks; i++) {
        SongTrack *t = &s->tracks[i];

        if (t->cursor == 0) {
            continue;
        }
        t->timer -= s->step;
        if (t->timer > 0) {
            continue;
        }
        for (;;) {
            int r = func_80045170(t);

            if (r < 0) {
                return r;
            }
            if (t->flags & 1) {
                t->cursor = 0;
                a0 = 0;
                for (a1 = 0; a1 < s->numTracks; a1++) {
                    if (!(s->tracks[a1].flags & 1)) {
                        break;
                    }
                    a0++;
                }
                if (a0 == s->numTracks) {
                    s->flags |= 4;
                }
                break;
            }
            t->timer += func_800444F8(&t->cursor) * s->scale;
            if (t->timer > 0) {
                break;
            }
        }
    }
    if (D_8006A108 != 0) {
        s->scale = D_8006A108 / s->division;
    }
    return 0;
}

/* ---- song slots: loading, playing, stopping ---- */

extern Song D_80082C78[1];       /* the song slots (only one is used) */
extern const char D_80069F28[];  /* track chunk id */
extern const char D_80069F30[];  /* file header chunk id */
void func_800447A4(int owner);
void func_80044AE0(int song);
u32 func_80044588(const u8 **pp);
s16 func_80044554(const u8 **cursor);
int func_80045560(int song, int mode, int flag, u8 vol);

/* Updates the songs: runs the tracks of every active song (`step` != 0 sets the update step to step * 20000);
   returns 0 or the negative error code of the interpreter. */
// 0x800453F0
int func_800453F0(int step)
{
    D_8006A10C = 0;
    do {
        Song *s = &D_80082C78[D_8006A10C];

        if (s->data != 0 && !(s->flags & 1)) {
            int r;

            if (step != 0) {
                s->step = step * 20000;
            }
            if (D_80082C78[D_8006A10C].format == 0x512) {
                func_800447A4(D_8006A10C);
            }
            r = func_80045228(&D_80082C78[D_8006A10C]);
            if (r < 0) {
                return r;
            }
            s = &D_80082C78[D_8006A10C];
            if ((s->flags & 4) && (s->flags & 2)) {
                func_80045560(D_8006A10C, 1, 1, s->volume);
            }
        }
        D_8006A10C++;
    } while (D_8006A10C <= 0);
    return 0;
}

/* Sets up song `song`: `mode` 1 = restart all tracks from the beginning, `flag` 1 = loop; `vol` < 0x80 sets the volume. */
// 0x80045560
int func_80045560(int song, int mode, int flag, u8 vol)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &D_80082C78[song];
    if (s->data == 0) {
        return -0x3D;
    }
    if (mode == 1) {
        int i;

        func_80044AE0(song);
        for (i = 1; i < s->numTracks; i++) {
            SongTrack *t = &s->tracks[i];

            t->status = 0;
            t->last = 0;
            t->cursor = t->start + 8;
            t->flags &= ~1;
            t->timer = func_800444F8(&t->cursor);
            t->timer = t->timer * s->scale;
        }
    }
    if (flag == 1) {
        s->flags |= 2;
    } else {
        s->flags &= 0xFC;
    }
    if (vol < 0x80) {
        s->volume = vol;
    }
    s->flags &= 0xFA;
    return 0;
}

/* Stops song `song` and silences its notes. */
// 0x800456D4
int func_800456D4(int song)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &D_80082C78[song];
    if (s->data == 0) {
        return -0x3D;
    }
    s->flags |= 1;
    func_80044888(song);
    return 0;
}

/* Stops all songs and the sound output. */
// 0x8004574C
void func_8004574C(void)
{
    int i = 0;

    do {
        func_800456D4(i);
        i++;
    } while (i <= 0);
    func_8003F660();
}

/* Sets volume `vol` (0..0x7F) and pan `pan` of song `song` and applies them to its playing notes. */
// 0x8004578C
int func_8004578C(int song, u8 vol, u8 pan)
{
    Song *s;
    int i;

    if (vol >= 0x80) {
        return -0x3F;
    }
    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &D_80082C78[song];
    if (s->data == 0) {
        return -0x3D;
    }
    for (i = 0; i < 24; i++) {
        NoteSlot *n = &D_80082EA8[i];

        if (n->owner == song && n->handle != -1) {
            NoteChan *c = &s->chans[n->chan];
            int p = (pan - 0x40) + c->pan;
            int v;

            if (p >= 0x80) {
                p = 0x7F;
            } else if (p < 0) {
                p = 0;
            }
            p -= 0x40;
            if (s->volume != 0 && c->volume != 0) {
                v = ((((s->volume * n->pad[0]) * c->volume) / 0x4000) << 3);
            } else {
                v = 0;
            }
            func_8003F450(n->handle, v, p << 8);
        }
    }
    s->volume = vol;
    s->pan = pan;
    return 0;
}

/* Sets the pitch bend of song `song` (percent) and applies it to its playing notes. */
// 0x8004593C
int func_8004593C(int song, s16 bend)
{
    Song *s;
    int i;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &D_80082C78[song];
    if (s->data == 0) {
        return -0x3D;
    }
    for (i = 0; i < 24; i++) {
        NoteSlot *n = &D_80082EA8[i];

        if (n->owner == song && n->handle != -1) {
            func_8003F4F8(n->handle, func_800445FC(n->note, bend));
        }
    }
    s->bend = bend;
    return 0;
}

/* Finds the track chunks of the song file of `s`; returns 0 or -0x3A when a chunk id is wrong. */
// 0x80045A4C
int func_80045A4C(Song *s)
{
    const u8 *p = s->data + (s->hdrLen + 8);
    int i = 0;

    if (s->numTracks != 0) {
        do {
            SongTrack *t = &s->tracks[i];
            u32 len;

            if (strncmp((const char *)p, D_80069F28, 4) != 0) {
                return -0x3A;
            }
            t->start = p;
            p += 4;
            len = func_80044588(&p);
            t->len = len;
            t->last = 0;
            t->cursor = p;
            if (s->format == 0x512) {
                t->flags = 4;
            } else {
                t->flags = 0;
            }
            p += len;
            i++;
        } while (i != s->numTracks);
    }
    return 0;
}

/* Prepares a loaded song for playing: reads the tempo track and the first delay of the other tracks. */
// 0x80045B38
void func_80045B38(Song *s)
{
    int i;

    D_8006A108 = 0;
    if (s->numTracks < 2) {
        /* a single track: it plays as track 1 */
        s->tracks[1].start = s->tracks[0].start;
        s->tracks[1].cursor = s->tracks[0].cursor;
        s->tracks[1].len = s->tracks[0].len;
        s->tracks[1].timer = s->tracks[0].timer;
        s->tracks[1].status = s->tracks[0].status;
        s->tracks[1].last = s->tracks[0].last;
        s->tracks[1].flags = s->tracks[0].flags;
        s->numTracks = 2;
        s->tracks[1].timer = func_800444F8(&s->tracks[1].cursor);
        s->tracks[1].timer = s->tracks[1].timer * s->scale;
        return;
    }
    if (!(s->tracks[0].flags & 1)) {
        do {
            func_800444F8(&s->tracks[0].cursor);
            func_80045170(&s->tracks[0]);
        } while (!(s->tracks[0].flags & 1));
    }
    if (D_8006A108 != 0) {
        s->scale = D_8006A108 / s->division;
    }
    for (i = 1; i < s->numTracks; i++) {
        s->tracks[i].timer = func_800444F8(&s->tracks[i].cursor);
        s->tracks[i].timer = s->tracks[i].timer * s->scale;
    }
}

/* Loads the song file `data` (id `id` is the base of its sound numbers) into a free slot and prepares it; returns the
   slot, or a negative error code. */
// 0x80045CC4
int func_80045CC4(const u8 *data, u16 id)
{
    int i = 0;

    do {
        Song *s = &D_80082C78[i];

        if (s->data == 0) {
            int r;
            u8 n;

            s->pos = data;
            if (strncmp(D_80069F30, (const char *)data, 4) != 0) {
                return -0x40;
            }
            s->pos = s->pos + 4;
            s->hdrLen = func_80044588(&s->pos);
            if (s->hdrLen != 6) {
                return -0x38;
            }
            s->format = func_80044554(&s->pos);
            if (s->format == 0 || s->format == 2) {
                return -0x37;
            }
            n = func_80044554(&s->pos);
            s->numTracks = n;
            if (n >= 0x15) {
                return -0x39;
            }
            if (n == 0) {
                return -0x35;
            }
            s->division = func_80044554(&s->pos);
            s->data = data;
            s->bend = 0;
            s->soundBase = id;
            s->step = 20000;
            s->volume = 0x7F;
            s->pan = 0x40;
            s->scale = 0x7A120 / s->division;
            func_80044AE0(i);
            r = func_80045A4C(s);
            if (r < 0) {
                return r;
            }
            s->flags |= 1;
            func_80045B38(s);
            return i;
        }
        i++;
    } while (i <= 0);
    return -0x36;
}

/* Releases song slot `song`. */
// 0x80045E80
int func_80045E80(int song)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &D_80082C78[song];
    func_80044AE0(song);
    s->flags = 1;
    s->pos = 0;
    s->data = 0;
    return 0;
}

/* Initializes the song slots and the note slots. */
// 0x80045EF4
void func_80045EF4(void)
{
    int i, j;

    for (i = 0; i < 24; i++) {
        D_80082EA8[i].pad[1] = 0;
        D_80082EA8[i].timer = -1;
        D_80082EA8[i].owner = -1;
        D_80082EA8[i].handle = -1;
    }
    i = 0;
    do {
        Song *s = &D_80082C78[i];

        s->data = 0;
        func_80044AE0(i);
        for (j = 0; j < 20; j++) {
            s->tracks[j].start = 0;
            s->pan = 0x40;
            s->volume = 0x7F;
            s->bend = 0;
            s->soundBase = 0;
        }
        i++;
    } while (i <= 0);
    D_8006A118 = D_80062A20;
}
