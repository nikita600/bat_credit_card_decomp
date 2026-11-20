/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003FF00-0x80040EB4: hypothetical source file core/music_sm.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/music_sm.h"
#include "core/channels.h"
#include "core/sfx.h"
#include "core/spu.h"

GVAR(u16, SoundVolumeSetting, []); GVAR(u16, MasterVolumeSetting, []);

GVAR(u32, MapFlags, []);         /* game options (bit 7 is passed to SetReverbOption) */

GVAR(u16, SoundVolumeSetting, []);         /* master volume in percent-like units, see SetSoundVolume */

GVAR(u16, MasterVolumeSetting, []);         /* channel volume scale, see SetChannelVolumeScale */

GVAR(u32, CurrentMusicState, []);         /* NOTE: cleared by LoadLevelSoundConfig (state of the music, see RunMusicStateMachine) */

GVAR(char, SoundNameFormatMA, []); GVAR(char, SoundNameFormatRO, []); GVAR(char, SoundNameFormatGR, []); /* "%c..." formats of the sound config names */

GVAR(char, DefaultSoundName, []);        /* default config name (4 characters + NUL) */

GVAR(u16, MusicStopping, []);         /* 1 while the music is being stopped */

#define ENV_ACC(e) (((u32)(e)->level << 16) | (e)->frac)

#define ENV_SET_ACC(e, v) ((e)->frac = (v), (e)->level = (v) >> 16)

void StopMusic(void);

void RunMusicStateMachine(void);

/* forward declarations: the functions are in address order */
void UpdateChannelVoice(SoundChan *chan);

void SetChannelPitch(SoundChan *chan);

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
        sprintf(name, SoundNameFormatMA, a1 == 2 ? 0x33 : 0x4E);
    } else if (mode == 1) {
        sprintf(name, SoundNameFormatGR, a1 == 2 ? 0x33 : 0x4C);
    } else if (mode == 2) {
        sprintf(name, SoundNameFormatRO, a1 == 2 ? 0x33 : 0x42);
    } else {
        name[0] = 0;             /* the original leaves the buffer as it was (never happens) */
    }
    goto done;

fallback:
    name[0] = DefaultSoundName[0];
    name[1] = DefaultSoundName[1];
    name[2] = DefaultSoundName[2];
    name[3] = DefaultSoundName[3];
    name[4] = DefaultSoundName[4];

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

// 0x80040120
u16 GetSoundVolumeSetting(void)
{
    return SoundVolumeSetting[0];
}

// 0x80040130
void SetSoundVolume(int percent)
{
    SoundVolumeSetting[0] = percent;
    SetSpuMasterVolume((u16)percent * 3);
}

// 0x80040160
u16 GetMasterVolumeSetting(void)
{
    return MasterVolumeSetting[0];
}

/* Master volume scaled by `percent`/100. */
// 0x80040170
void SetMasterVolumePercent(int percent)
{
    s32 scaled = (s32)((u32)SoundVolumeSetting[0] * (u16)percent);

    SetSpuMasterVolume((scaled / 100) * 3);
}

/* Sets the channel volume scale and applies it to every active channel. */
// 0x800401C4
void SetChannelVolumeScale(int scale)
{
    SoundChan *chan = &SoundChannels[23];
    int i;

    MasterVolumeSetting[0] = scale;
    for (i = 23; i >= 0; i--, chan--) {
        if (chan->active != 0 && !(chan->flags & 8)) {
            SetVoiceVolumePan(chan->handle, (((u32)chan->vol * MasterVolumeSetting[0]) >> 12) << 2, chan->pan << 2);
        }
    }
}

/* Sets pitch, then volume and pan of one channel on its voice. */
// 0x80040278
void UpdateChannelVoice(SoundChan *chan)
{
    SetVoicePitch(chan->handle, chan->pitch);
    SetVoiceVolumePan(chan->handle, (((u32)chan->vol * MasterVolumeSetting[0]) >> 12) << 2, chan->pan << 2);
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

// 0x80040368
int GetEnvelopeLevelFromRate(int a)
{
    return ((u16)a >> 2) + 0x320;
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
    music = (MusicState *)(uptr)(u32)CurrentMusicState[0];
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
        pitch = P32_GET(params->pitchFn)(music->level);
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
    CurrentMusicState[0] = (u32)(uptr)music;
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
    music = (MusicState *)(uptr)(u32)CurrentMusicState[0];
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
    music = (MusicState *)(uptr)(u32)CurrentMusicState[0];
    if (music != NULL && music->state != 0) {
        music->state = 6;
    }
}
