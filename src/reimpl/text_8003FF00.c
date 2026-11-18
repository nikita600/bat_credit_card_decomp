/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf */
/* Unattributed code 0x8003FF00-... (segment text_8003FF00): the sound system above the SPU voice layer
 * (text_8003EC60.c): channels, volume and the envelope emulation. First part only.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

extern u32 MapFlags[];         /* game options (bit 7 is passed to SetReverbOption) */
extern u16 D_80080870[];         /* master volume in percent-like units, see SetSoundVolume */
extern u16 D_80080872[];         /* channel volume scale, see SetChannelVolumeScale */
extern u32 CurrentMusicState[];         /* NOTE: cleared by LoadLevelSoundConfig (state of the music, see RunMusicStateMachine) */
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
    u16 flags;                   /* 0x16: 1 = reverb, 2, 4 = 3D, 8 = left alone by SetChannelVolumeScale */
} SoundChan;
extern SoundChan SoundChannels[];   /* 24 */

/* A sound command (what the game code hands to PlaySoundCommand / ReleaseSoundChannels). */
typedef struct SndCmd {
    u32 op;                      /* 0x00: 1..10, see PlaySoundCommand */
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

/* State of the music player (CurrentMusicState points to it). The first 0x14 bytes are an EnvState. */
typedef struct MusicState {
    u32 flags;                   /* 0x00: envelope phase bits, 2 = started, 8 and 0x20 = special rise/fall */
    u32 index;                   /* 0x04: row of MusicEnvelopeParams */
    s32 state;                   /* 0x08: 0 = stopped, see RunMusicStateMachine */
    u16 shift;                   /* 0x0C */
    u16 resume;                  /* 0x0E: set when the volumes have to be redone (pause ended) */
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
    s16 chan14;                  /* 0x14: SoundChan indices of its sounds, -1 = none */
    s16 chan16;
    s16 chan18;
} MusicState;

extern u16 MusicStopping[];         /* 1 while the music is being stopped */
extern u16 D_8006A0AA;           /* camera angle */
extern s32 RenderCameraPosition[];         /* listener position (x, y, z) */
extern s16 SineTable[];         /* sine table */
extern u16 D_800629A4;           /* minimum volume of a positioned sound */

void ReleaseSoundChannels(SndCmd *cmd);

/* Envelope emulation state: the level is the high half of a 16.16 value. */
typedef struct EnvState {
    u32 flags;                   /* 0x00: phase bits (1, 2, 4, 8, 0x40) */
    u8 unk04[8];
    u16 shift;                   /* 0x0C: step shift or phase counter */
    u8 unk0E[2];
    u16 frac;                    /* 0x10 */
    u16 level;                   /* 0x12 */
} EnvState;
/* Envelope parameters: rows of 0x14 bytes (MusicEnvelopeParams for the music). */
typedef int (*MusicPitchFn)(int level);      /* maps the envelope level to a channel pitch */
typedef struct EnvParams {
    u16 unk00;                   /* 0 = a plain rise/fall by StepEnvelopeLevel */
    u16 f2, f4, f6, f8, fA, fC;
    u16 unk0E;
    MusicPitchFn pitchFn;        /* 0x10 */
} EnvParams;

#define ENV_ACC(e) (((u32)(e)->level << 16) | (e)->frac)
#define ENV_SET_ACC(e, v) ((e)->frac = (v), (e)->level = (v) >> 16)

u16 GetEnvelopeLowerBound(EnvState *e, EnvParams *p);
u16 GetEnvelopeUpperBound(EnvState *e, EnvParams *p);
void StepEnvelopeAttack(EnvState *e, EnvParams *p, int limit);
void StepEnvelopeDecay(EnvState *e, EnvParams *p, int limit);
void StepEnvelopeRelease(EnvState *e, EnvParams *p, int limit, u32 step);
void StepEnvelopeReleaseFull(EnvState *e, EnvParams *p, int limit);
void StepEnvelopeReleaseSoft(EnvState *e, EnvParams *p, int limit);

/* Selects the sound config for the level kind `id` (name made from the game state) and loads it. */
// 0x8003FF00
void LoadLevelSoundConfig(int id)
{
    char name[8];
    int a1 = 0;
    u32 mode;

    id = (u16)id;
    CurrentMusicState[0] = 0;

    if (id == 9 || id == 2) {
        a1 = AreaVariant[0];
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
    mode = EffectModeBits[0] & 3;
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
        SetupSfx(TextureFileId[0], (const u8 *)name, 3);
    }
    SetReverbOption((MapFlags[0] >> 7) & 1);
    ExchangeSoundOption(0);
}

/* Releases the SPU memory of sound bank `index` (SfxHandles) if one is loaded. */
// 0x80040098
void FreeSfxBank(int index)
{
    s32 *handle;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    handle = &SfxHandles[(s16)index];
    if (*handle != -1) {
        FreeSpuMemory(*handle);
        *handle = -1;
    }
}

// 0x80040100
void FreeLevelSfxBank(void)
{
    FreeSfxBank(3);
}

// 0x80040130
void SetSoundVolume(int percent)
{
    D_80080870[0] = percent;
    SetSpuMasterVolume((u16)percent * 3);
}

/* Master volume scaled by `percent`/100. */
// 0x80040170
void SetMasterVolumePercent(int percent)
{
    s32 scaled = (s32)((u32)D_80080870[0] * (u16)percent);

    SetSpuMasterVolume((scaled / 100) * 3);
}

/* Sets the channel volume scale and applies it to every active channel. */
// 0x800401C4
void SetChannelVolumeScale(int scale)
{
    SoundChan *chan = &SoundChannels[23];
    int i;

    D_80080872[0] = scale;
    for (i = 23; i >= 0; i--, chan--) {
        if (chan->active != 0 && !(chan->flags & 8)) {
            SetVoiceVolumePan(chan->handle, (((u32)chan->vol * D_80080872[0]) >> 12) << 2, chan->pan << 2);
        }
    }
}

/* Sets pitch, then volume and pan of one channel on its voice. */
// 0x80040278
void UpdateChannelVoice(SoundChan *chan)
{
    SetVoicePitch(chan->handle, chan->pitch);
    SetVoiceVolumePan(chan->handle, (((u32)chan->vol * D_80080872[0]) >> 12) << 2, chan->pan << 2);
}

// 0x800402DC
void SetChannelPitch(SoundChan *chan)
{
    SetVoicePitch(chan->handle, chan->pitch);
}

/* ---- envelope emulation ---- */

/* A rate for the note `a`: 0x4E20 - 0x7EF400 / (0x1A0 + a / 8), divided by 4. */
// 0x80040308
u16 GetNotePitchRate(int a)
{
    s32 r = 0x4E20 - 0x7EF400 / (0x1A0 + ((u16)a >> 3));

    if (r < 0) {
        r += 3;
    }
    return (u32)r >> 2;
}

// 0x80040378
u16 GetEnvelopeUpperBound(EnvState *e, EnvParams *p)
{
    u32 raw = p->f8 - p->f6;
    u32 q = (raw & 0xFFFF) / (e->shift + 1);

    return p->f6 + (raw - q);
}

// 0x800403D0
u16 GetEnvelopeLowerBound(EnvState *e, EnvParams *p)
{
    u32 raw = p->f4 - p->f2;
    u32 q = (raw & 0xFFFF) / (e->shift + 1);

    return p->f2 + (raw - q);
}

// 0x80040428
void StepEnvelopeAttack(EnvState *e, EnvParams *p, int limit)
{
    u32 acc = ENV_ACC(e) + ((u32)p->fA << ((16 - e->shift) & 31));

    ENV_SET_ACC(e, acc);
    if ((u16)limit < e->level) {
        if (e->shift < 3) {
            e->shift = e->shift + 1;
            e->level = GetEnvelopeLowerBound(e, p);
        } else {
            e->level = limit;
        }
    }
}

// 0x800404AC
void StepEnvelopeDecay(EnvState *e, EnvParams *p, int limit)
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
void StepEnvelopeRelease(EnvState *e, EnvParams *p, int limit, u32 step)
{
    u32 acc = ENV_ACC(e) - step;

    ENV_SET_ACC(e, acc);
    if (e->level < (u16)limit) {
        e->level = GetEnvelopeLowerBound(e, p);
        e->shift = 0;
    }
}

// 0x80040540
void StepEnvelopeReleaseFull(EnvState *e, EnvParams *p, int limit)
{
    StepEnvelopeRelease(e, p, (u16)limit, (u32)p->fC << ((16 - e->shift) & 31));
}

// 0x80040574
void StepEnvelopeReleaseSoft(EnvState *e, EnvParams *p, int limit)
{
    u32 step = (u32)p->fC << ((16 - e->shift) & 31);

    StepEnvelopeRelease(e, p, (u16)limit, (step * 3) >> 2);
}

/* One step of the envelope level, by phase: 8 and 1 fall (1.5x / 1/4 of fC), 2 falls by fC, 4 and 0x40 rise by fA
 * (a quarter for 0x40). The level stays between f2 and f6 (a quarter of f6 for 0x40). */
// 0x800405B4
void StepEnvelopeLevel(EnvState *e, EnvParams *p)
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
void UpdateEnvelope(EnvState *e, EnvParams *p)
{
    u16 lowLimit = GetEnvelopeLowerBound(e, p);
    u16 highLimit = GetEnvelopeUpperBound(e, p);
    u32 flags = e->flags;

    if (flags & 4) {
        StepEnvelopeAttack(e, p, highLimit);
    } else if (flags & 2) {
        StepEnvelopeReleaseFull(e, p, lowLimit);
    } else if (flags & 1) {
        StepEnvelopeReleaseSoft(e, p, lowLimit);
    } else if (flags & 0x40) {
        StepEnvelopeDecay(e, p, highLimit);
    }
}

void StopMusic(void);
void RunMusicStateMachine(void);

/* Starts the music `mode` (0..2; anything else acts as 0) with the state block `music`: sets it up and runs the state
   machine once. */
// 0x80040CB0
void StartMusic(int mode, MusicState *music)
{
    if (!(SfxFlags[0] & 1)) {
        return;
    }
    StopMusic();
    music->flags = 8;
    music->chan14 = -1;
    music->chan16 = -1;
    music->chan18 = -1;
    music->index = mode;
    music->resume = 0;
    MusicStopping[0] = 1;
    CurrentMusicState[0] = (u32)music;
    if (mode == 1) {
        music->state = 2;
    } else if (mode == 2) {
        music->state = 3;
    } else {
        music->state = 1;
    }
    music->shift = 0;
    RunMusicStateMachine();
    MusicStopping[0] = 0;
}

/* Stops the music: releases its sound channels. */
// 0x80040D68
void StopMusic(void)
{
    MusicState *music;
    SndCmd cmd;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    music = (MusicState *)CurrentMusicState[0];
    if (music == NULL || music->state == 0) {
        return;
    }
    MusicStopping[0] = 1;
    if (music->chan14 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan14;
        ReleaseSoundChannels(&cmd);
    }
    if (music->chan16 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan16;
        ReleaseSoundChannels(&cmd);
    }
    if (music->chan18 != -1) {
        cmd.op = 6;
        cmd.chan = music->chan18;
        ReleaseSoundChannels(&cmd);
    }
    music->chan18 = -1;
    music->chan16 = -1;
    music->chan14 = -1;
    music->state = 0;
    CurrentMusicState[0] = 0;
    MusicStopping[0] = 0;
}

// 0x80040E6C
void ClearMusicState(void)
{
    MusicState *music;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    music = (MusicState *)CurrentMusicState[0];
    if (music != NULL && music->state != 0) {
        music->state = 6;
    }
}

/* Sine and cosine of a 12-bit angle as a vector (x = sin, y = 0, z = cos). */
// 0x80040EB4
void AngleToVector(int angle, s16 *out)
{
    out[1] = 0;
    out[0] = SineTable[angle & 0xFFF];
    out[2] = SineTable[((s16)angle + 0x400) & 0xFFF];
}

/* Distance between two points in the x/z plane (an axis farther than 0x2C00 counts as 0x7900000 squared); writes
 * the direction from `from` to `to` as a vector of length 4096 (x, 0, z). Returns the distance. */
// 0x80040F04
s32 GetPlaneDistance(const s32 *from, const s32 *to, s16 *dir)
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
s32 ComputeSoundVolumePan(const s32 *pos, u16 *volume, s16 *pan)
{
    s16 view[3];
    s16 dir[3];
    s32 dist;
    s32 left;
    s32 p;

    AngleToVector((s16)(D_8006A0AA - 0x400), view);
    dist = GetPlaneDistance(RenderCameraPosition, pos, dir);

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

/* Does the command ask for reverb? Bit 0 = yes, bit 1 = if the reverb option (GetReverbOption) is on. */
// 0x80041198
u16 SoundWantsReverb(SndCmd *cmd)
{
    if (cmd->time & 1) {
        return 1;
    }
    if (!(cmd->time & 2)) {
        return 0;
    }
    return GetReverbOption();
}

/* The highest free channel, or -1. */
// 0x800411D8
s16 FindFreeChannel(void)
{
    int i;

    for (i = 23; i >= 0; i--) {
        if (SoundChannels[i].active == 0) {
            return i;
        }
    }
    return -1;
}

/* Releases a channel (op 6: the one in cmd->chan) or all channels and the music (op 8). */
// 0x80041510
void ReleaseSoundChannels(SndCmd *cmd)
{
    SoundChan *chan;
    int i;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    if (cmd->op == 6) {
        if (cmd->chan == -1) {
            return;
        }
        chan = &SoundChannels[cmd->chan];
        if (chan->handle != -1) {
            StopVoice(chan->handle);
        }
        chan->active = 0;
        chan->flags = 0;
        chan->handle = -1;
    } else if (cmd->op == 8) {
        StopMusic();
        for (i = 23; i >= 0; i--) {
            chan = &SoundChannels[i];
            if (chan->active != 0 && chan->handle != -1) {
                StopVoice(chan->handle);
                chan->active = 0;
                chan->flags = 0;
                chan->handle = -1;
            }
        }
        StopAllVoices();
    }
}

/* Plays a sound command on a free channel; its ops: 1 flat, 2/3 and 4/5 positioned (3 and 5 without pan),
 * 6..9 flat (9 also keeps pan and pitch for the channel), 10 only reserves the channel. */
// 0x80041220
void PlaySoundCommand(SndCmd *cmd)
{
    SoundChan *chan;
    VoiceCtx ctx;
    u16 distVolume;
    s16 distPan;
    s16 index;
    int vol;
    int handle;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    index = FindFreeChannel();
    cmd->chan = index;
    if (index == -1) {
        return;
    }
    chan = &SoundChannels[index];
    vol = cmd->vol;
    if (vol == -1) {
        vol = GetSoundEntryVolume(cmd->sound);
    }

    switch (cmd->op) {
    case 2:
    case 3:
        ComputeSoundVolumePan((const s32 *)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->op == 3 ? 0 : distPan << 2;
        break;
    case 4:
    case 5:
        ComputeSoundVolumePan((const s32 *)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->op == 5 ? 0 : distPan << 2;
        break;
    case 10:
        /* the original asks for the position but then leaves volume and pan of the request as they were on the
         * stack (unspecified); op 10 is never used with a real sound */
        ComputeSoundVolumePan((const s32 *)cmd->pos, &distVolume, &distPan);
        break;
    default:
        ctx.vol = (((u32)(s16)vol * D_80080872[0]) >> 12) << 2;
        ctx.pan = cmd->pan << 2;
        break;
    }

    ctx.pitch = cmd->pitch;
    ctx.sound = cmd->sound;
    if (SoundWantsReverb(cmd) == 1) {
        ctx.reverb = 1;
        chan->flags = 1;
    } else {
        ctx.reverb = 0;
        chan->flags = 0;
    }
    handle = PlayVoiceSound(&ctx, cmd->prio);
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
void RunMusicStateMachine(void);        /* the music state machine */
void UpdateChannels(void);        /* per frame update of the channels */
int UpdateSongs(int step);   /* per frame update of the music scripts */
void PlaySoundFlat(int sound);
void PlaySoundAtPosition(const s32 *pos, int sound);
extern u8 D_800D28B1[];          /* ticks per frame */

/* Runs the music state machine unless sound is off, the music is being stopped or nothing plays. */
// 0x8004187C
void UpdateMusic(void)
{
    MusicState *music;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    if (MusicStopping[0] == 1) {
        return;
    }
    music = (MusicState *)CurrentMusicState[0];
    if (music != NULL && music->state != 0) {
        RunMusicStateMachine();
    }
}

/* Per frame sound update: ages the voices, runs the music scripts and the channels. */
// 0x800418E4
void UpdateSound(void)
{
    if (!(SfxFlags[0] & 1)) {
        return;
    }
    VoiceTickCounter[0] += D_800D28B1[0];
    UpdateVoices();
    if (GetMusicVolume() != 0) {
        UpdateSongs(D_800D28B1[0]);
    }
    UpdateChannels();
}

/* Frees all sound channels (without stopping their voices) and forgets the music. */
// 0x80041964
void FreeAllChannels(void)
{
    int i;

    for (i = 0; (s16)i < 24; i++) {
        SoundChannels[i].handle = -1;
        SoundChannels[i].pos = 0;
        SoundChannels[i].active = 0;
        SoundChannels[i].flags = 0;
    }
    MusicStopping[0] = 0;
    CurrentMusicState[0] = 0;
}

// 0x800419C0
void ResetSoundVolumes(void)
{
    FreeAllChannels();
    SetSoundVolume(0x1000);
    SetChannelVolumeScale(0x1000);
}

/* Starts the sound system: loads the sound config and, if there is one, the SPU; forgets all sound banks. */
// 0x800419F0
void StartSoundSystem(void)
{
    u32 i;

    SfxFlags[0] = 0;
    if ((u16)LoadSoundConfig() != 0) {
        SfxFlags[0] = SfxFlags[0] | 1;
        StartSpu();
        ResetSoundVolumes();
    }
    i = 0;
    do {
        SfxHandles[(u16)i] = -1;
        i++;
    } while ((u16)i < 24);
}

/* Shuts the sound system down: releases the SPU memory of every sound bank. */
// 0x80041A7C
void ShutdownSoundSystem(void)
{
    u32 i;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    i = 0;
    do {
        s32 *handle = &SfxHandles[(u16)i];

        if (*handle != -1) {
            FreeSpuMemory(*handle);
        }
        i++;
        *handle = -1;
    } while ((u16)i < 24);
    FreeAllVoices();
}

/* Plays a positioned sound for an object: sound 0x80 + a nibble from the object's info byte * 16 + offset. */
typedef struct SoundSource {
    u8 unk00[0x3C];
    const u8 *info;              /* 0x3C */
} SoundSource;

// 0x80041B14
void PlaySoundFromSource(SoundSource *source, int offset)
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
    PlaySoundCommand(&cmd);
}

/* Stops every channel that plays `sound`. */
// 0x80041B94
void StopSound(int sound)
{
    SndCmd cmd;
    int i;

    cmd.op = 6;
    for (i = 0; i < 24; i++) {
        if (SoundChannels[i].active != 0 && SoundChannels[i].sound == (s16)sound) {
            cmd.chan = i;
            ReleaseSoundChannels(&cmd);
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
int HandleSoundRequest(const u8 *request, SoundHolder *holder)
{
    SoundTrigger *trigger = holder->trigger;
    s32 pos[3];

    if (request[2] == 0x45) {
        StopSound(request[1]);
        return 3;
    }
    if (trigger->pos[0] == 0 && trigger->pos[1] == 0 && trigger->pos[2] == 0) {
        PlaySoundFlat(request[1]);
        return 3;
    }
    pos[0] = trigger->pos[0];
    pos[1] = trigger->pos[1];
    pos[2] = trigger->pos[2];
    PlaySoundAtPosition(pos, request[1]);
    return 3;
}

/* ---- sound requests of the game objects ---- */
extern u16 D_800247D8[], D_800247E0[];    /* three sound numbers each (random picks) */
int ApproxDistance2D(int dx, int dz);        /* distance in the x/z plane */
u32 GetObjectVisibility(void *obj);             /* overlay: non-zero low byte = the object is visible */

/* The parts of game objects that the sound code reads. */
typedef struct SoundObjType {
    u8 unk00[8];
    u8 kind;                     /* 0x08: 0x5A..0x63 = has object sounds */
} SoundObjType;
typedef struct SoundThing {      /* what PlayObjectSoundByKind is given */
    u8 unk00[0x34];
    const SoundObjType *type;    /* 0x34 */
    const u8 *info;              /* 0x38: bits 2..5 = sound set (0 = none) */
} SoundThing;
typedef struct SoundObj {        /* what StartObjectLoopSound / UpdateObjectLoopSound are given */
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
void StopSourceSounds(const void *pos, int sound, s16 *slot, int all)
{
    SndCmd cmd;
    int i;

    cmd.op = 6;
    if (slot == NULL) {
        s16 want = sound;

        for (i = 0; i < 24; i++) {
            SoundChan *chan = &SoundChannels[i];

            if (chan->active != 0 && chan->pos == (u32)pos && (u16)all != 0 && (chan->flags & 4) &&
                (want == -1 || chan->sound == want)) {
                cmd.chan = i;
                ReleaseSoundChannels(&cmd);
            }
        }
    } else if (*slot != -1) {
        cmd.chan = *slot;
        ReleaseSoundChannels(&cmd);
        *slot = -1;
    }
}

// 0x80041DF8
void StopSourceSoundInSlot(const void *pos, int sound, s16 *slot)
{
    StopSourceSounds(pos, (s16)sound, slot, 0);
}

// 0x80041E20
void StopSourceSound(const void *pos, int sound)
{
    StopSourceSounds(pos, (s16)sound, NULL, 1);
}

// 0x80041E4C
void StopAllSourceSounds(const void *pos)
{
    StopSourceSounds(pos, -1, NULL, 1);
}

/* Plays sound (flags & 0x3FF) at `pos` (bit 0x400: with reverb as set by the option), looping if its record says
 * so (ops 5/4, else 3/2; `plain` picks the pan-less one). The channel goes to *slot (the previous one there is
 * stopped first). */
// 0x80041E74
void PlaySoundAtSource(const void *pos, int flags, s16 *slot, int plain)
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
        ReleaseSoundChannels(&cmd);
        *slot = -1;
    }
    if (GetSoundEntryFlag2(sound) & 0xFFFF) {
        cmd.op = (u16)plain != 0 ? 5 : 4;
        PlaySoundCommand(&cmd);
        if (slot != NULL) {
            *slot = cmd.chan;
        }
    } else {
        cmd.op = (u16)plain != 0 ? 3 : 2;
        PlaySoundCommand(&cmd);
        if (slot != NULL) {
            *slot = -1;
        }
    }
}

/* Pauses the sound: silences every active channel and marks it. */
// 0x80041F98
void PauseSound(void)
{
    int i;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    SfxFlags[0] = SfxFlags[0] | 2;
    for (i = 0; i < 24; i++) {
        if (SoundChannels[i].active != 0) {
            SetVoiceVolumePan(SoundChannels[i].handle, 0, 0);
            SoundChannels[i].flags |= 8;
        }
    }
}

/* Ends the pause: clears the marks (SetChannelVolumeScale restores the volumes) and tells the music to go on. */
// 0x80042028
void ResumeSound(void)
{
    MusicState *music;
    int i;

    if (SfxFlags[0] & 2) {
        SfxFlags[0] = SfxFlags[0] & 0xFFFD;
        for (i = 0; i < 24; i++) {
            if (SoundChannels[i].flags & 8) {
                SoundChannels[i].flags &= 0xFFF7;
            }
        }
    }
    music = (MusicState *)CurrentMusicState[0];
    if (music != NULL) {
        music->resume = 1;
    }
}

/* Plays sound `sound` flat. */
// 0x8004209C
void PlaySoundFlat(int sound)
{
    SndCmd cmd;

    cmd.op = 1;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.sound = sound;
    cmd.time = 0;
    cmd.pan = 0;
    cmd.prio = 1;
    PlaySoundCommand(&cmd);
}

/* Plays sound (sound & 0x3FF) at `pos` (bit 0x400: reverb as set by the option); op 4 if its record says
 * "looping", else 2. */
// 0x800420E4
void PlaySoundAtPosition(const s32 *pos, int sound)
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
    cmd.op = (GetSoundEntryFlag2(number) & 0xFFFF) ? 4 : 2;
    PlaySoundCommand(&cmd);
}

/* Plays sound (sound & 0x3FF) at `pos` with its pitch shifted by `pitch` plus a random +-`spread`. */
// 0x8004215C
void PlaySoundWithPitchSpread(const void *pos, int sound, int pitch, int spread)
{
    SndCmd cmd;
    int number;
    int jitter;

    if ((u16)spread != 0) {
        int r = (u16)GetRandomNumber();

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
    cmd.op = (GetSoundEntryFlag2(number) & 0xFFFF) ? 4 : 2;
    cmd.pitch = jitter + GetSoundEntryPitch(number);
    PlaySoundCommand(&cmd);
}

// 0x8004226C
void PlayEffectSound3B(const void *pos)
{
    PlaySoundWithPitchSpread(pos, 0x3B, 0, 0x64);
}

// 0x80042294
void PlayEffectSound3A(const void *pos)
{
    PlaySoundWithPitchSpread(pos, 0x3A, 0, 0x64);
}

// 0x800422BC
void PlayEffectSound3C(const void *pos)
{
    PlaySoundWithPitchSpread(pos, 0x3C, 0, 0x64);
}

/* One of three sounds, at random. */
// 0x800422E4
void PlayRandomSoundOfThree(const void *pos)
{
    u32 r = (u16)GetRandomNumber();

    PlaySoundWithPitchSpread(pos, D_800247D8[r % 3], 0, 0xC8);
}

// 0x80042354
void PlayRandomSoundFromTable(const void *pos)
{
    u32 r = (u16)GetRandomNumber();

    PlaySoundWithPitchSpread(pos, D_800247E0[r % 3], 0, 0xC8);
}

/* Object sound by kind: 0 = once, 1 = looping (into *slot of PlaySoundAtSource with no slot), 2 = stop and play once. */
// 0x800423C4
void PlayObjectSoundByKind(const void *pos, SoundThing *obj, int kind)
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
        PlaySoundAtSource(pos, (s16)sound, NULL, 0);
        break;
    case 2:
        StopSourceSoundInSlot(pos, -1, NULL);
        /* fall through */
    case 0:
        PlaySoundAtPosition(pos, (sound | 0x400) & 0xFFFF);
        break;
    default:
        break;
    }
}

// 0x800424BC
void PlayEffectSound13(const void *pos, int pitch)
{
    PlaySoundWithPitchSpread(pos, 0x13, (s16)pitch, 0);
}

// 0x800424E8
void PlayEffectSound14(void)
{
    PlaySoundFlat(0x14);
}

/* Starts the looping sound of an object (kind 0..3); returns the channel or -1. */
// 0x80042508
s16 StartObjectLoopSound(SoundObj *obj, int kind)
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
    PlaySoundAtSource(obj, sound, &slot, 0);
    return slot;
}

/* Per frame sound of an object: starts, retunes and stops its looping sound by the distance to the listener. */
// 0x800425C0
void UpdateObjectLoopSound(SoundObj *obj)
{
    SceneInfo *scene = (SceneInfo *)CurrentScene[0]->field38;
    int dist = ApproxDistance2D(RenderCameraPosition[0] - obj->pos[0], RenderCameraPosition[2] - obj->pos[2]);

    if ((GetObjectVisibility(obj) & 0xFF) == 0) {
        if (scene->f4C == 0) {
            dist = 0x2C01;
        }
    } else if (dist < 0x1C00) {
        if ((GetRandomNumber() & 0x3F) == 0) {
            StartObjectLoopSound(obj, 2);
        }
    }

    if (obj->slot == -1) {
        if (dist < 0x2C00) {
            obj->slot = StartObjectLoopSound(obj, 0);
        }
    } else if (dist > 0x2C00) {
        StopAllSourceSounds(obj);
        obj->slot = -1;
    } else {
        SoundChan *chan = &SoundChannels[obj->slot];

        SetVoicePitch(chan->handle, (GetSoundEntryPitch((u16)obj->slot) & 0xFFFF) + (obj->f124 >> 12) - 0xC8);
    }
}

/* Per frame: looks after every sound channel. Ops 1..3 end with their voice, 4/5 (positioned) follow the listener
 * (volume, and pan for op 4), 10 is a reservation that is dropped at once; ops 4, 5 and 9 keep the reverb in step
 * with the option when the command asked for that (time bit 1). Channels flagged 8 (paused) are skipped. */
// 0x80041630
void UpdateChannels(void)
{
    int i;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    for (i = 23; i >= 0; i--) {
        SoundChan *chan = &SoundChannels[i];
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
            release = IsVoicePlaying(chan->handle) == 0;
            break;
        case 4:
        case 5:
            ComputeSoundVolumePan((const s32 *)chan->pos, &distVolume, &distPan);
            SetVoiceVolumePan(chan->handle,
                          (((((u32)distVolume * chan->vol) >> 12) * D_80080872[0]) >> 12) << 2,
                          chan->active == 4 ? distPan << 2 : 0);
            /* fall through */
        case 9:
            if (chan->time & 2) {
                u16 reverb = GetReverbOption();

                if ((chan->flags & 1) ? reverb != 1 : reverb != 0) {
                    SetVoiceReverb(chan->handle, reverb);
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
extern EnvParams MusicEnvelopeParams[];   /* rows of 0x14 bytes, indexed by MusicState.index */

/* Ends one tick for a channel of the music: sets pitch only (nothing changed) or volume and pitch (resume). */
static inline __attribute__((always_inline)) void music_apply(MusicState *music, SoundChan *chan)
{
    if (music->resume == 0) {
        SetChannelPitch(chan);
    } else {
        UpdateChannelVoice(chan);
    }
}

/* Volume of a music sound: from the sound record, shifted left by `shift`, for the two kinds of level (2, 9) that use
 * the recorded volume; -1 (the default of the sound) otherwise. */
static inline __attribute__((always_inline)) int music_volume(int sound, int shift)
{
    int kind = CurrentLevelNumber[0];

    if (kind == 2 || kind == 9) {
        return (GetSoundEntryVolume(sound) & 0xFFFF) << shift;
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
    PlaySoundCommand(&cmd);
    return cmd.chan;
}

/* The state machine of the music (CurrentMusicState): 1 = start, 2/3 = start with a changed set of sounds, 5 = playing
 * (the envelope drives the pitch of the channels), 4 = pitch rising, 6 = fading out, 0 = nothing. */
// 0x8004076C
void RunMusicStateMachine(void)
{
    MusicState *music;
    EnvParams *params;
    SoundChan *chan;
    SoundChan *chan2;
    SndCmd cmd;
    int pitch;

    if (!(SfxFlags[0] & 1)) {
        return;
    }
    music = (MusicState *)CurrentMusicState[0];
    params = &MusicEnvelopeParams[music->index];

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
        PlaySoundCommand(&cmd);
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
            StepEnvelopeLevel((EnvState *)music, params);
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
                UpdateEnvelope((EnvState *)music, params);
            }
            if (music->level < params->f2) {
                music->level = params->f2;
            } else if (params->f8 < music->level) {
                music->level = params->f8;
            }
        }
        chan = &SoundChannels[music->chan14];
        pitch = params->pitchFn(music->level);
        chan->pitch = pitch;
        if (GameFlags & 0x40) {
            chan->pitch = (s16)pitch * 3;
        }
        music_apply(music, chan);
        if (music->chan16 != -1) {
            chan2 = &SoundChannels[music->chan16];
            pitch = (s16)(((s16)chan->pitch - 0x400) / 2 + 0x400);
            chan2->pitch = pitch;
            if (GameFlags & 0x40) {
                chan2->pitch = (s16)pitch * 3;
            }
            music_apply(music, chan2);
        }
        break;

    case 6:
        chan = &SoundChannels[music->chan14];
        chan->pitch = chan->pitch - 0x1E;
        chan->vol = chan->vol - 0x1E;
        if (chan->pitch < 0x65 || chan->vol < 0x64) {
            StopMusic();
        } else {
            UpdateChannelVoice(chan);
        }
        break;

    default:                     /* 4 and anything unknown: the pitch rises until 0x2000, then plays on */
        if (music->level < 0x2000) {
            chan = &SoundChannels[music->chan14];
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
extern CdStream CdStreams[2];
extern u8 D_800461E4[];
extern AssetEntry XaFileAsset;            /* the XA file */
extern AssetEntry AssetTable[];          /* asset table, 0x14 bytes per entry */
extern struct { u16 index, value; } XaChannelByAsset[13];    /* asset index -> XA channel + 1 */

extern s32 CdTrackList;                   /* CDDA track list for CdPlay */
extern void *PrevCdReadyCallback;                 /* previous CdReadyCallback */
extern u16 CdCallbackInstalled;                   /* 1 while our callback is installed */
extern s32 D_8006A0F4, D_8006A0F8;       /* current / end sector of the XA stream, -1 = none */
extern s16 D_8006A0FC;                   /* XA channel + 1 */
extern u16 D_8006A0E8, D_8006A0EA, D_8006A0EC;    /* volume set / wanted / current */
extern u16 PlayingMusicFlags;                   /* what plays: 0x4000 = CDDA, 0x2000 = XA, 0x8000 = streams; low byte = id */

/* Plays CDDA track 0..2 (2 = the first of the game tracks, plus the caller's offset). */
// 0x80042754
void PlayCddaTrack(u16 track)
{
    u8 mode;

    if (track < 3 && (u16)IsCdAvailable() != 0) {
        mode = CdMode() & 0x7F;
        CdControl(0xE, &mode, 0);
        CdTrackList = track;
        CdPlay(2, &CdTrackList, 0);
    }
}

// 0x800427CC
void PauseCdAudio(void)
{
    if ((u16)IsCdAvailable() != 0) {
        if ((u16)LoadAssetFromCd() == 0) {
            CdControl(9, 0, 0);          /* CdlPause */
        }
    }
}

// 0x80042818
void StartCdPlay(void)
{
    if ((u16)IsCdAvailable() != 0) {
        if ((u16)LoadAssetFromCd() == 0) {
            CdPlay(0, 0, 0);
            PauseCdAudio();
        }
    }
}

/* Starts the XA file `entry` on channel `a1`, if it is one of the known XA assets. */
// 0x8004286C
void StartXaFile(AssetEntry *entry, int a1)
{
    u8 loc[4], loc2[4], result[8], param[2], param2[2];
    int i, start;

    if ((u16)SearchAssetOnCd(entry) == 0) {
        return;
    }
    if ((u16)IsCdAvailable() == 0) {
        return;
    }
    D_8006A0FC = -1;
    for (i = 0; i < 13; i++) {
        if (entry == &AssetTable[XaChannelByAsset[i].index]) {
            D_8006A0FC = XaChannelByAsset[i].value + 1;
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
    PrevCdReadyCallback = CdReadyCallback(AdvanceXaPosition);
    CdCallbackInstalled = 1;
    param[0] = 0xC8;
    CdControlB(0xE, param, result);      /* CdlSetmode */
    param2[0] = 1;
    param2[1] = a1;
    CdControlB(0xD, param2, result);     /* CdlSetfilter */
    CdControl(0x1B, loc2, result);       /* CdlReadS */
}

/* Stops the XA stream. */
// 0x800429FC
void StopXaStream(void)
{
    if ((u16)IsCdAvailable() != 0) {
        SetCdVolume(0);
        D_8006A0EA = 0;
        D_8006A0EC = 0;
        if (D_8006A0F4 != -1) {
            if (CdCallbackInstalled != 0) {
                CdReadyCallback((void (*)(int))PrevCdReadyCallback);
                PrevCdReadyCallback = 0;
                CdCallbackInstalled = 0;
            }
            PauseCdAudio();
        }
    }
    D_8006A0F4 = -1;
    D_8006A0F8 = -1;
}

// 0x80042A80
void StopXaStreamIfActive(void)
{
    if ((u16)IsCdAvailable() != 0 && D_8006A0F4 != -1) {
        StopXaStream();
        PlayingMusicFlags = 0;
    }
}

/* Per frame: moves the XA volume towards the wanted one and ends the stream at its end sector. */
// 0x80042AC8
void UpdateXaVolume(void)
{
    if (D_8006A0F4 == -1) {
        return;
    }
    if ((s16)D_8006A0EA < (s16)D_8006A0EC) {
        D_8006A0EC = D_8006A0EC - 0x80;
        if (!((s16)D_8006A0EA < (s16)D_8006A0EC)) {
            D_8006A0EC = D_8006A0EA;
        }
        SetCdVolume(D_8006A0EC);
    }
    if ((s16)D_8006A0EC < (s16)D_8006A0EA) {
        D_8006A0EC = D_8006A0EC + 0x80;
        if (!((s16)D_8006A0EC < (s16)D_8006A0EA)) {
            D_8006A0EC = D_8006A0EA;
        }
        SetCdVolume(D_8006A0EC);
    }
    if (!(D_8006A0F4 < D_8006A0F8)) {
        StopXaStreamIfActive();
        StartLevelMusic(CurrentLevelNumber[0]);
    }
}

/* Stops what `flags` says is playing (CDDA / XA) or the stream with that id. */
// 0x80042BA4
void StopMusicByFlags(u32 flags)
{
    if ((flags & 0x4000) || (flags & 0x2000)) {
        StopXaStreamIfActive();
        StartCdPlay();
    } else {
        StopSong(CdStreams[flags & 0xFF].handle);
        StopAllSongs();
    }
    PlayingMusicFlags = 0;
}

/* Starts music: bit 0x4000 = CDDA track (id + 2), 0x2000 = XA, 0x8000 = stream `id`. */
// 0x80042C10
void StartMusicByFlags(u32 flags)
{
    u32 id = flags & 0xFF;
    int vol;
    CdStream *s;

    if (flags & 0x4000) {
        StopXaStreamIfActive();
        StartCdPlay();
        if (id == 0) {
            SetCdVolume(GetMusicVolume());
            PlayCddaTrack(id + 2);
        }
    } else if (flags & 0x2000) {
        SetCdVolume(GetMusicVolume());
        StartXaFile(&XaFileAsset, id);
    } else if (flags & 0x8000) {
        vol = (GetMusicVolume() * 127) / 4096;
        s = &CdStreams[id];
        if (SetupSong(s->handle, 1, 1, (u8)vol) != -1) {
            SetSongVolumePan(s->handle, (u8)vol, 0x40);
        }
    }
    PlayingMusicFlags = flags;
}

// 0x80042D34
void UpdateCdAudioChannels(void)
{
    int i;

    StartCdPlay();
    StopXaStreamIfActive();
    for (i = 0; i < 2; i++) {
        if (CdStreams[i].handle != -1) {
            StopSong(CdStreams[i].handle);
            StopAllSongs();
        }
    }
    PlayingMusicFlags = 0;
}

// 0x80042DB0
void SuspendLevelAudio(void)
{
    int i;

    SfxFlags[0] |= 4;
    StopXaForLevelKind();
    if (PlayingMusicFlags & 0x6000) {
        StopMusicByFlags(PlayingMusicFlags);
    } else {
        for (i = 0; i < 2; i++) {
            if (CdStreams[i].handle != -1) {
                StopSong(CdStreams[i].handle);
            }
        }
    }
}

// 0x80042E54
void ResumeLevelAudio(void)
{
    if (SfxFlags[0] & 4) {
        StartLevelMusic(CurrentLevelNumber[0]);
        StartRandomXaAmbience();
        SfxFlags[0] &= 0xFFFB;
    }
}

// 0x80042EAC
int StartXaMusicCommand(const u8 *p)
{
    StartMusicByFlags(p[1] | 0x2000);
    return 3;
}

// 0x80042ED0
void ResetSoundSlots(void)
{
    int i;

    InitSongSlots();
    for (i = 0; i < 2; i++) {
        CdStreams[i].handle = -1;
        CdStreams[i].data = 0;
    }
    CdStreams[0].data = D_800461E4;
    CdStreams[0].handle = LoadSong(D_800461E4, 0xC0);
}

// 0x80042F38
void SetCdVolume(u16 volume)
{
    SetSpuCdVolume(volume ? volume * 4 - 1 : 0);
}

/* Sets the music volume (also for the streams). */
// 0x80042F70
void SetMusicVolume(u16 volume)
{
    int i;

    D_8006A0E8 = volume;
    if (PlayingMusicFlags & 0x6000) {
        SetCdVolume(volume);
    }
    for (i = 0; i < 2; i++) {
        if (CdStreams[i].handle != -1) {
            SetSongVolumePan(CdStreams[i].handle, volume ? (u8)((volume - 1) / 32) : 0, 0x40);
        }
    }
}

/* ---- music control around the CD layer ---- */

extern u16 LevelMusicId[];                   /* music id (flags word for StartMusicByFlags) of the current level, 0xFFFF = none */
extern s8 D_8006A0F0;
extern struct { u16 index, value; } XaLevelTable[];    /* per level kind: XA asset + first channel */
typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;
extern QueueObj *MapUpdateQueue[];

/* Resets the CD layer and sets the default volumes. */
// 0x8004303C
void ResetCdAudio(void)
{
    ResetXaState();
    ResetSoundSlots();
    PlayingMusicFlags = 0;
    D_8006A0F0 = -1;
    SetCdVolume(0);
    SetMusicVolume(ONE);
}

/* Starts the level's music, unless `a` is 0xFF. */
// 0x80043080
void StartLevelMusic(u16 a)
{
    if (a != 0xFF && LevelMusicId[0] != 0xFFFF) {
        StartMusicByFlags(LevelMusicId[0]);
    }
}

/* Sets the wanted XA volume to a percentage `a` of the music volume, in the levels that use XA. */
// 0x800430C0
void SetXaVolumePercent(int a)
{
    u32 kind = CurrentLevelNumber[0];

    if (kind == 0 || kind - 0x10 < 2) {
        if (D_8006A0F4 != -1) {
            D_8006A0EA = (GetMasterVolumeSetting() * a) / 100;
        }
    }
}

/* Starts a random XA ambience (one of two channels) when the level is idle and nothing plays. */
// 0x80043144
void StartRandomXaAmbience(void)
{
    LevelInfo *level = (LevelInfo *)CurrentScene[0]->field38;
    u32 kind = CurrentLevelNumber[0];
    int idx, r;

    if (kind == 0 || kind == 0x10) {
        if (level->f4C == 0 && MapUpdateQueue[0]->field0C == 0 && D_8006A0F4 == -1 &&
            (GetRandomNumber() & 0x3F) == 0) {
            idx = (u8)MapCellTypeToByte(level->f28);
            SetCdVolume(0);
            D_8006A0EA = 0;
            D_8006A0EC = 0;
            r = GetRandomNumber();
            StartXaFile(&AssetTable[XaLevelTable[idx].index], (u16)(XaLevelTable[idx].value + (r & 1)));
        }
    }
}

// 0x80043240
void StopXaForLevelKind(void)
{
    u32 kind = CurrentLevelNumber[0];

    if (kind == 0 || kind - 0x10 < 2) {
        StopXaStream();
        SetCdVolume(GetMusicVolume());
    }
}

/* Plays XA channel `n` (1-based; 1..15 of the first file, then the second) chosen by the current scene. */
// 0x8004328C
void PlayXaChannel(int n)
{
    u16 first, second, ch;
    int s0 = n - 1;

    u16 scene = GetCurrentMessageId();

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
    StopXaStreamIfActive();
    D_8006A0EA = GetMasterVolumeSetting();
    D_8006A0EC = D_8006A0EA;
    SetCdVolume(D_8006A0EA);
    ch = (u16)s0;
    if (ch < 0xF) {
        StartXaFile(&AssetTable[first], ch);
    } else {
        StartXaFile(&AssetTable[second], (u16)(s0 - 0xF));
    }
}

// 0x80043390
void StopXaStreamNow(void)
{
    StopXaStream();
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

extern PadPort PadPorts[2];
extern u8 RawPadBuffers[];                  /* two raw pad buffers of 0x22 bytes */
extern PadRec *PadRecordBuffers[];             /* [0]: recorded input */
extern u32 PadRecordCapacities[];                 /* [0]: its capacity */
extern u16 DefaultButtonMasks[];                 /* default button masks */
extern u16 D_800629F6, StickDpadBits1, D_800629FA, D_80069D8A;
void InitPAD(u8 *buf1, int len1, u8 *buf2, int len2);
int StartPAD(void);
void ResetPadMarkers(u8 *obj);

// 0x800433EC
void InitPadPorts(u32 a)
{
    int i, k;

    for (i = 0; i < 2; i++) {
        PadPorts[i].f10 = a;
        PadPorts[i].f8C = 0;
        PadPorts[i].f8E = 0;
        for (k = 0; k < 30; k++) {
            PadPorts[i].f14[k].value = 0;
            PadPorts[i].f14[k].state = 7;
        }
    }
}

// 0x800434B4
void InitPadPort(u16 idx)
{
    ResetPadMarkers((u8 *)&PadPorts[idx]);
}

// 0x800434F4
void PollPadPorts(void)
{
    int i, k;
    PadPort *p;
    u8 *raw;

    for (i = 0; i < 2; i++) {
        p = &PadPorts[i];
        for (k = 0; k < 16; k++) {
            p->maskA[k] = DefaultButtonMasks[k];
            p->maskB[k] = DefaultButtonMasks[k];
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
    InitPAD(RawPadBuffers, 0x22, RawPadBuffers + 0x22, 0x22);
    StartPAD();
    VSync(0);
    PadRecordBuffers[0] = 0;
    PadRecordCapacities[0] = 0;
    for (i = 0; i < 2; i++) {
        raw = RawPadBuffers + 0x22 * i;
        p = &PadPorts[i];
        if (raw[0] != 0xFF) {
            p->type = raw[1] >> 4;
        } else {
            p->type = 0xFF;
            p->state = 0;
        }
    }
    InitPadPorts(0);
    D_800629FA = 1;
}

// 0x800436DC
void ResetPadRecording(s16 i)
{
    PadPort *p = &PadPorts[i];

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
void DecodePadBuffer(PadPort *p, const u8 *raw, PadOut *out)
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

/* Per frame update of one port: pad presence, the stick as d-pad (StickDpadBits1), recording and replay of input. */
// 0x80043848
void UpdatePadPort(s16 idx)
{
    PadPort *p = &PadPorts[idx];
    u32 a2;
    PadRec *rec;

    D_800629F6 = 1;
    if (RawPadBuffers[34 * idx] == 0xFF) {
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
    if (StickDpadBits1 == 1) {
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
            if (p->recIndex < PadRecordCapacities[0]) {
                if (p->recLast == a2) {
                    PadRecordBuffers[0][p->recIndex].count++;
                } else {
                    p->recIndex = p->recIndex + 1;
                    PadRecordBuffers[0][p->recIndex].count = 1;
                    PadRecordBuffers[0][p->recIndex].value = a2;
                    p->recLast = a2;
                }
            }
        }
        if (p->state == 3 && D_80069D8A != 0) {
            if (a2 == 0xFFFF) {
                rec = PadRecordBuffers[0];
                if (p->repeat == 0) {
                    if (p->recIndex < PadRecordCapacities[0]) {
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
u8 ReadRawPadBuffer(s16 idx)
{
    PadPort *p = &PadPorts[idx];
    u8 *raw = RawPadBuffers + 34 * idx;
    u8 first = raw[0];
    PadOut out;

    if (first != 0xFF) {
        DecodePadBuffer(p, raw, &out);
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
void UpdatePadPorts(void)
{
    u16 i;
    PadPort *p;

    for (i = 0; i < 2; i++) {
        p = &PadPorts[i];
        if (p->state == 1) {
            if ((u16)IsKnownPadType((u16)p->type) != 0) {
                p->state = 2;
            }
            UpdatePadPort(i);
            ResetPadMarkers((u8 *)p);
        } else if (p->state == 2) {
            UpdatePadPort(i);
        } else if (p->state == 3 || p->state == 4) {
            UpdatePadPort(i);
            PadPorts[i].stick[0] = 0x80;
            PadPorts[i].stick[1] = 0x80;
            PadPorts[i].stick[2] = 0x80;
            PadPorts[i].stick[3] = 0x80;
        } else if (p->state == 0) {
            if (RawPadBuffers[34 * i] == 0xFF) {
                p->missing = 5;
            } else if (p->missing != 0) {
                p->missing = p->missing - 1;
            } else if (p->state != 3) {
                p->state = 2;
            }
            ResetPadMarkers((u8 *)p);
        }
    }
}

/* Sets the recording buffer (`size` bytes, 4 per entry, the first entry is spare); returns 0 if unusable. */
// 0x80043DA4
int SetPadRecordBuffer(PadRec *buf, u32 size)
{
    u32 cap;

    if (buf == 0) {
        return 0;
    }
    PadRecordBuffers[0] = buf;
    cap = (size >> 2) - 1;
    PadRecordCapacities[0] = cap;
    if (cap == 0) {
        PadRecordCapacities[0] = 0;
        return 0;
    }
    return 1;
}

/* Starts recording the input of port `idx` into `buf`. */
// 0x80043DE0
void StartPadRecording(s16 idx, PadRec *buf, u32 size)
{
    u32 i;

    if ((u16)SetPadRecordBuffer(buf, size) != 0) {
        for (i = 0; i < PadRecordCapacities[0]; i++) {
            PadRecordBuffers[0][i].value = 0xFFFF;
            PadRecordBuffers[0][i].count = 0;
        }
        ResetPadRecording(idx);
        PadPorts[idx].state = 4;
    }
}

// 0x80043E9C
void EndPadRecording(s16 idx)
{
    ResetPadRecording(idx);
    PadPorts[idx].state = 2;
}

/* Starts replaying the recording `buf` on port `idx`. */
// 0x80043EF0
void StartPadReplay(s16 idx, PadRec *buf, u32 size)
{
    PadPort *p;

    if ((u16)SetPadRecordBuffer(buf, size) != 0) {
        ResetPadRecording(idx);
        p = &PadPorts[idx];
        p->state = 3;
        p->recIndex = 0;
        p->repeat = PadRecordBuffers[0][0].count;
    }
}

// 0x80043F78
void EndPadReplay(s16 idx)
{
    ResetPadRecording(idx);
    PadPorts[idx].state = 2;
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

extern u16 StickDpadBits;
extern u8 SavedSelection;
extern u16 D_80024880[];                 /* rows of 16 indices into DefaultButtonMasks */

/* Runs the script table of port `p` (p->f10) against the current buttons: up to 30 slots, each a small state machine. */
// 0x80043FCC
void RunPadScripts(PadPort *p)
{
    u16 cur = ((u32)(GameState - 0xC) < 2) ? p->prev : p->buttons;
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

/* Reads the ports (stick as d-pad bits in StickDpadBits for port 0) and runs the scripts. */
// 0x800442FC
void ReadPadsAndRunScripts(void)
{
    int i;
    u8 sx, sy;
    u16 bits;

    if (D_800629FA == 0) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (i == 0 && D_800629F6 != 0) {
            sx = PadPorts[0].stick[0];
            sy = PadPorts[0].stick[1];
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
            StickDpadBits = bits;
            D_800629F6 = 0;
        }
        if (ReadRawPadBuffer(i) != 0xFF && i == 0) {
            if (PadPorts[0].f8E != 0) {
                PadPorts[0].f8E = PadPorts[0].f8E - 1;
                if (PadPorts[0].f8E == 0) {
                    PadPorts[0].f8C = 0;
                }
            }
            if (PadPorts[0].f06 & 0x40) {
                RunPadScripts(&PadPorts[0]);
            }
        }
    }
}

/* Selects button layout `a` for port 0 (rows of D_80024880). */
// 0x80044484
void SelectPadLayout(u16 a)
{
    int k;

    SavedSelection = a;
    for (k = 0; k < 16; k++) {
        PadPorts[0].maskA[k] = DefaultButtonMasks[D_80024880[a * 16 + k]];
    }
}

/* Reads a variable-length number (7 bits per byte, high bit = more) and advances *pp. */
// 0x800444F8
u32 ReadVarLengthNumber(const u8 **pp)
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
u32 ReadBigEndianWord(const u8 **pp)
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
    s32 owner;                   /* 0x08: owner id (CurrentSongOwner of the song), -1 = none */
    s32 timer;                   /* 0x0C: remaining ticks, -1 = until released */
} NoteSlot;
extern NoteSlot NoteSlots[24];
extern s32 CurrentSongOwner;
extern u8 SongStates[];          /* songs, 560 bytes each, the first word is the tick */
extern s16 PitchTable[];         /* pitch table, 0x3C entries */

/* Releases the voice of a note slot and marks the slot free. */
#define NOTE_FREE(n)     do {         StopVoice((n)->handle);         (n)->handle = -1;         (n)->owner = -1;         (n)->timer = -1;         (n)->chan = 0xFF;     } while (0)

/* Pitch of table entry `idx`, moved by `percent` towards its next (percent > 0) or previous neighbour. */
// 0x800445FC
int GetPitchTowardsNeighbour(int idx, int percent)
{
    int pitch = PitchTable[idx];
    int other, diff;

    if (percent == 0) {
        return pitch;
    }
    if (percent > 0) {
        other = (idx == 0x3B) ? pitch : PitchTable[idx + 1];
    } else {
        other = (idx != 0) ? PitchTable[idx - 1] : pitch;
    }
    diff = other - pitch;
    if (diff < 0) {
        diff = -diff;
    }
    pitch += (percent * ((int)((u32)diff << 16) / 100)) >> 16;
    if (pitch < PitchTable[0]) {
        pitch = PitchTable[0];
    } else if (PitchTable[0x3B] < pitch) {
        pitch = PitchTable[0x3B];
    }
    return pitch;
}

/* Releases the notes `note` of channel `chan` that belong to the current song. */
// 0x800446CC
void ReleaseSongNotes(u8 chan, u8 note)
{
    int i;

    for (i = 0; i < 24; i++) {
        if (NoteSlots[i].note == note && NoteSlots[i].chan == chan && NoteSlots[i].owner == CurrentSongOwner &&
            NoteSlots[i].handle != -1) {
            NOTE_FREE(&NoteSlots[i]);
        }
    }
}

/* Counts the timers of the notes of song `owner` down by its tick (SongStates table) and frees those that ran out. */
// 0x800447A4
void CountDownSongNotes(int owner)
{
    s32 tick = *(s32 *)((u8 *)SongStates + 560 * owner);
    int i;

    for (i = 0; i < 24; i++) {
        NoteSlot *n = &NoteSlots[i];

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
void FreeSongNotes(int owner)
{
    int i;

    for (i = 0; i < 24; i++) {
        if (NoteSlots[i].owner == owner && NoteSlots[i].handle != -1) {
            NOTE_FREE(&NoteSlots[i]);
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
/* A reverb preset (12 bytes, 14 of them at ReverbPresets). */
typedef struct ReverbPreset {
    s32 mode;
    u16 left, right;
    s16 delay, feedback;
} ReverbPreset;

extern NoteChan *D_8006A104;
extern u8 SongBasePan;            /* base pan of the song */
extern s16 PitchBendPercent;           /* pitch bend in percent */
extern u16 SoundNumberOffset;           /* sound number offset */
extern u8 SongMasterVolume;            /* master volume of the song */
extern ReverbPreset ReverbPresets[];
extern const ReverbPreset *CurrentReverbPreset;   /* preset in use */
extern u8 D_80082E28[];          /* per song: 16 channel setups of 8 bytes at 560 byte stride */
extern s32 D_80082C80[];         /* songs, 560 bytes each, the word before the tick (see SongStates): tempo */
void SetDefaultNoteRecord(u8 *p);

/* Starts note `note` on script channel `chan` with velocity `vel` (0 = release it) and a length of `len` ticks (-1 = open). */
// 0x80044928
void StartSongNote(u8 chan, u8 note, u8 vel, int len)
{
    NoteChan *cfg;
    NoteSlot *slot;
    VoiceCtx ctx;
    int idx = note - 0x24;
    int pan, pitch, handle;

    if (vel == 0) {
        ReleaseSongNotes(chan, (u8)idx);
        return;
    }
    cfg = &D_8006A104[chan];
    pan = (SongBasePan - 0x40) + cfg->pan;
    if (pan >= 0x80) {
        pan = 0x7F;
    } else if (pan < 0) {
        pan = 0;
    }
    pitch = GetPitchTowardsNeighbour(idx, PitchBendPercent);
    ctx.sound = cfg->sound + SoundNumberOffset + (cfg->bank << 7);
    ctx.vol = (((SongMasterVolume * vel) * cfg->volume) / 0x4000) << 4;
    ctx.pan = (pan - 0x40) << 8;
    ctx.pitch = pitch;
    ctx.reverb = cfg->reverb;
    handle = PlayVoiceSound(&ctx, 2);
    if (handle != -1) {
        slot = &NoteSlots[(u8)handle];
        slot->handle = handle;
        slot->note = idx;
        slot->chan = chan;
        slot->pad[0] = vel;
        slot->owner = CurrentSongOwner;
        if (len == -1) {
            slot->timer = len;
        } else {
            slot->timer = len * *(s32 *)((u8 *)D_80082C80 + 560 * CurrentSongOwner);
        }
    }
}

/* Resets the 16 channel setups of song `song` and frees its notes. */
// 0x80044AE0
void ResetSongChannels(int song)
{
    int i;

    for (i = 0; i < 16; i++) {
        SetDefaultNoteRecord(D_80082E28 + 560 * song + 8 * i);
    }
    FreeSongNotes(song);
}

/* Sets reverb preset `preset` (0 = off, 1..13), remembering the flag at p[3]. */
// 0x80044B58
void SetReverbPreset(u8 *p, u8 preset)
{
    SpuReverbAttr attr;
    const ReverbPreset *cfg;

    if (preset == 0) {
        p[3] = 0;
        return;
    }
    p[3] = 1;
    if (preset < 0xE) {
        cfg = &ReverbPresets[preset];
        if (cfg != CurrentReverbPreset) {
            attr.mode = cfg->mode;
            attr.depth.left = cfg->left;
            attr.depth.right = cfg->right;
            attr.delay = cfg->delay;
            attr.feedback = cfg->feedback;
            CurrentReverbPreset = cfg;
            ApplyReverbSettings(&attr);
        }
    }
}

/* Sets the reverb depth of the current preset: `vol` (0..255) on the left (flag 0) or the right (flag non-zero) side. */
// 0x80044BF4
void SetReverbDepth(u8 vol, int right)
{
    SpuReverbAttr attr;
    const ReverbPreset *cfg;
    u16 v = vol << 8;

    if (right == 0) {
        attr.depth.left = v;
        attr.depth.right = CurrentReverbPreset->right;
    } else {
        attr.depth.right = v;
        attr.depth.left = CurrentReverbPreset->left;
    }
    cfg = CurrentReverbPreset;
    attr.mode = cfg->mode;
    attr.delay = cfg->delay;
    attr.feedback = cfg->feedback;
    ApplyReverbSettings(&attr);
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

extern s32 SongTempo;           /* tempo read from a tempo event */
u32 ReadVarLengthNumber(const u8 **pp);
void ReleaseSongNotes(u8 chan, u8 note);
void FreeSongNotes(int owner);
void StartSongNote(u8 chan, u8 note, u8 vel, int len);
void SetReverbPreset(u8 *p, u8 preset);
void SetReverbDepth(u8 vol, int right);

/* Applies controller `ctrl` = `val` to the channel setup `c`. */
// 0x80044C74
void ApplyChannelController(NoteChan *c, u8 ctrl, u8 val)
{
    switch (ctrl) {
    case 7:
        c->volume = val;
        break;
    case 10:
        c->pan = val;
        break;
    case 11:
        SetReverbPreset((u8 *)c, val);
        break;
    case 12:
        SetReverbDepth(val, 0);
        break;
    case 13:
        SetReverbDepth(val, 1);
        break;
    case 14:
        c->bank = val;
        break;
    default:
        if (ctrl >= 0x7B && ctrl < 0x80) {
            FreeSongNotes(CurrentSongOwner);
        }
        break;
    }
}

/* Executes a channel event of track `t`; returns 0, or -0x3C for an unknown event. */
// 0x80044D78
int ExecuteChannelEvent(SongTrack *t)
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
        ReleaseSongNotes(chan, note - 0x24);
        break;
    case 0x90:
        note = *t->cursor++;
        vel = *t->cursor++;
        if (!(t->flags & 2)) {
            if (t->flags & 4) {
                u32 len = ReadVarLengthNumber(&t->cursor);
                StartSongNote(chan, note, vel, len);
            } else {
                StartSongNote(chan, note, vel, -1);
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
        ApplyChannelController(&D_8006A104[chan], ctrl, val);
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
void SkipSystemEvent(SongTrack *t)
{
    if (t->status == 0xF2) {
        t->cursor += 2;
    } else if (t->status == 0xF3) {
        t->cursor += 1;
    }
}

/* Skips a block of data (variable-length size). */
// 0x80044FE0
void SkipEventData(SongTrack *t)
{
    u32 n = ReadVarLengthNumber(&t->cursor);

    t->cursor += n;
}

/* Executes a meta event: tempo (0x51), end of track (0x2F), skips the known text/data ones; returns 0 or -0x3B. */
// 0x8004501C
int ExecuteMetaEvent(SongTrack *t)
{
    const u8 *c = t->cursor;
    int type = *c;
    int ret = 0;

    t->cursor = c + 1;
    if (type == 0x51) {
        t->cursor = c + 3;
        SongTempo = c[2] << 16;
        SongTempo += c[3] << 8;
        SongTempo += c[4];
        t->cursor = c + 5;
    } else if (type == 0x2F) {
        t->flags |= 1;
    } else if (type < 8 || type == 0x20 || type == 0x54 || type == 0x58 || type == 0x59 || type == 0x7F) {
        u32 n = ReadVarLengthNumber(&t->cursor);

        t->cursor += n;
    } else {
        ret = -0x3B;
    }
    return ret;
}

/* Reads and executes one event of track `t`; returns 0 or an error code. */
// 0x80045170
int ExecuteTrackEvent(SongTrack *t)
{
    int ret = 0;
    u8 st = *t->cursor;

    t->cursor++;
    t->status = st;
    if (st == 0xFF) {
        ret = ExecuteMetaEvent(t);
    } else if (st == 0xF0 || st == 0xF7) {
        SkipEventData(t);
    } else if (st == 0xF2 || st == 0xF3) {
        SkipSystemEvent(t);
    } else {
        ExecuteChannelEvent(t);
        t->last = st;
    }
    return ret;
}

/* Advances all tracks of song `s` by one update: runs the events that are due; returns 0 or a negative error code. */
// 0x80045228
int AdvanceSong(Song *s)
{
    int i, a0, a1;

    SongTempo = 0;
    D_8006A104 = s->chans;
    SongMasterVolume = s->volume;
    SoundNumberOffset = s->soundBase;
    PitchBendPercent = s->bend;
    SongBasePan = s->pan;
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
            int r = ExecuteTrackEvent(t);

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
            t->timer += ReadVarLengthNumber(&t->cursor) * s->scale;
            if (t->timer > 0) {
                break;
            }
        }
    }
    if (SongTempo != 0) {
        s->scale = SongTempo / s->division;
    }
    return 0;
}

/* ---- song slots: loading, playing, stopping ---- */

extern Song SongSlots[1];       /* the song slots (only one is used) */
extern const char TrackChunkId[];  /* track chunk id */
extern const char FileHeaderChunkId[];  /* file header chunk id */
void CountDownSongNotes(int owner);
void ResetSongChannels(int song);
u32 ReadBigEndianWord(const u8 **pp);
s16 ReadBigEndianS16(const u8 **cursor);
int SetupSong(int song, int mode, int flag, u8 vol);

/* Updates the songs: runs the tracks of every active song (`step` != 0 sets the update step to step * 20000);
   returns 0 or the negative error code of the interpreter. */
// 0x800453F0
int UpdateSongs(int step)
{
    CurrentSongOwner = 0;
    do {
        Song *s = &SongSlots[CurrentSongOwner];

        if (s->data != 0 && !(s->flags & 1)) {
            int r;

            if (step != 0) {
                s->step = step * 20000;
            }
            if (SongSlots[CurrentSongOwner].format == 0x512) {
                CountDownSongNotes(CurrentSongOwner);
            }
            r = AdvanceSong(&SongSlots[CurrentSongOwner]);
            if (r < 0) {
                return r;
            }
            s = &SongSlots[CurrentSongOwner];
            if ((s->flags & 4) && (s->flags & 2)) {
                SetupSong(CurrentSongOwner, 1, 1, s->volume);
            }
        }
        CurrentSongOwner++;
    } while (CurrentSongOwner <= 0);
    return 0;
}

/* Sets up song `song`: `mode` 1 = restart all tracks from the beginning, `flag` 1 = loop; `vol` < 0x80 sets the volume. */
// 0x80045560
int SetupSong(int song, int mode, int flag, u8 vol)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &SongSlots[song];
    if (s->data == 0) {
        return -0x3D;
    }
    if (mode == 1) {
        int i;

        ResetSongChannels(song);
        for (i = 1; i < s->numTracks; i++) {
            SongTrack *t = &s->tracks[i];

            t->status = 0;
            t->last = 0;
            t->cursor = t->start + 8;
            t->flags &= ~1;
            t->timer = ReadVarLengthNumber(&t->cursor);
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
int StopSong(int song)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &SongSlots[song];
    if (s->data == 0) {
        return -0x3D;
    }
    s->flags |= 1;
    FreeSongNotes(song);
    return 0;
}

/* Stops all songs and the sound output. */
// 0x8004574C
void StopAllSongs(void)
{
    int i = 0;

    do {
        StopSong(i);
        i++;
    } while (i <= 0);
    StopAllVoices();
}

/* Sets volume `vol` (0..0x7F) and pan `pan` of song `song` and applies them to its playing notes. */
// 0x8004578C
int SetSongVolumePan(int song, u8 vol, u8 pan)
{
    Song *s;
    int i;

    if (vol >= 0x80) {
        return -0x3F;
    }
    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &SongSlots[song];
    if (s->data == 0) {
        return -0x3D;
    }
    for (i = 0; i < 24; i++) {
        NoteSlot *n = &NoteSlots[i];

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
            SetVoiceVolumePan(n->handle, v, p << 8);
        }
    }
    s->volume = vol;
    s->pan = pan;
    return 0;
}

/* Sets the pitch bend of song `song` (percent) and applies it to its playing notes. */
// 0x8004593C
int SetSongPitchBend(int song, s16 bend)
{
    Song *s;
    int i;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &SongSlots[song];
    if (s->data == 0) {
        return -0x3D;
    }
    for (i = 0; i < 24; i++) {
        NoteSlot *n = &NoteSlots[i];

        if (n->owner == song && n->handle != -1) {
            SetVoicePitch(n->handle, GetPitchTowardsNeighbour(n->note, bend));
        }
    }
    s->bend = bend;
    return 0;
}

/* Finds the track chunks of the song file of `s`; returns 0 or -0x3A when a chunk id is wrong. */
// 0x80045A4C
int FindSongTracks(Song *s)
{
    const u8 *p = s->data + (s->hdrLen + 8);
    int i = 0;

    if (s->numTracks != 0) {
        do {
            SongTrack *t = &s->tracks[i];
            u32 len;

            if (strncmp((const char *)p, TrackChunkId, 4) != 0) {
                return -0x3A;
            }
            t->start = p;
            p += 4;
            len = ReadBigEndianWord(&p);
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
void PrepareSong(Song *s)
{
    int i;

    SongTempo = 0;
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
        s->tracks[1].timer = ReadVarLengthNumber(&s->tracks[1].cursor);
        s->tracks[1].timer = s->tracks[1].timer * s->scale;
        return;
    }
    if (!(s->tracks[0].flags & 1)) {
        do {
            ReadVarLengthNumber(&s->tracks[0].cursor);
            ExecuteTrackEvent(&s->tracks[0]);
        } while (!(s->tracks[0].flags & 1));
    }
    if (SongTempo != 0) {
        s->scale = SongTempo / s->division;
    }
    for (i = 1; i < s->numTracks; i++) {
        s->tracks[i].timer = ReadVarLengthNumber(&s->tracks[i].cursor);
        s->tracks[i].timer = s->tracks[i].timer * s->scale;
    }
}

/* Loads the song file `data` (id `id` is the base of its sound numbers) into a free slot and prepares it; returns the
   slot, or a negative error code. */
// 0x80045CC4
int LoadSong(const u8 *data, u16 id)
{
    int i = 0;

    do {
        Song *s = &SongSlots[i];

        if (s->data == 0) {
            int r;
            u8 n;

            s->pos = data;
            if (strncmp(FileHeaderChunkId, (const char *)data, 4) != 0) {
                return -0x40;
            }
            s->pos = s->pos + 4;
            s->hdrLen = ReadBigEndianWord(&s->pos);
            if (s->hdrLen != 6) {
                return -0x38;
            }
            s->format = ReadBigEndianS16(&s->pos);
            if (s->format == 0 || s->format == 2) {
                return -0x37;
            }
            n = ReadBigEndianS16(&s->pos);
            s->numTracks = n;
            if (n >= 0x15) {
                return -0x39;
            }
            if (n == 0) {
                return -0x35;
            }
            s->division = ReadBigEndianS16(&s->pos);
            s->data = data;
            s->bend = 0;
            s->soundBase = id;
            s->step = 20000;
            s->volume = 0x7F;
            s->pan = 0x40;
            s->scale = 0x7A120 / s->division;
            ResetSongChannels(i);
            r = FindSongTracks(s);
            if (r < 0) {
                return r;
            }
            s->flags |= 1;
            PrepareSong(s);
            return i;
        }
        i++;
    } while (i <= 0);
    return -0x36;
}

/* Releases song slot `song`. */
// 0x80045E80
int ReleaseSongSlot(int song)
{
    Song *s;

    if (song < 0 || song > 0) {
        return -0x3E;
    }
    s = &SongSlots[song];
    ResetSongChannels(song);
    s->flags = 1;
    s->pos = 0;
    s->data = 0;
    return 0;
}

/* Initializes the song slots and the note slots. */
// 0x80045EF4
void InitSongSlots(void)
{
    int i, j;

    for (i = 0; i < 24; i++) {
        NoteSlots[i].pad[1] = 0;
        NoteSlots[i].timer = -1;
        NoteSlots[i].owner = -1;
        NoteSlots[i].handle = -1;
    }
    i = 0;
    do {
        Song *s = &SongSlots[i];

        s->data = 0;
        ResetSongChannels(i);
        for (j = 0; j < 20; j++) {
            s->tracks[j].start = 0;
            s->pan = 0x40;
            s->volume = 0x7F;
            s->bend = 0;
            s->soundBase = 0;
        }
        i++;
    } while (i <= 0);
    CurrentReverbPreset = ReverbPresets;
}
