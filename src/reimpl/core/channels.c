/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80040EB4-0x80041B14: hypothetical source file core/channels.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/channels.h"
#include "core/cdaudio.h"
#include "core/music_sm.h"
#include "core/sfx.h"
#include "core/spu.h"

GVAR(u16, MinChannelVolume); GVAR(u16, ReverbOption); GVAR(u16, StickDpadBits1);

GVAR(u16, SoundVolumeSetting, []); GVAR(u16, MasterVolumeSetting, []);

GVAR(u16, SoundVolumeSetting, []);         /* master volume in percent-like units, see SetSoundVolume */

GVAR(u16, MasterVolumeSetting, []);         /* channel volume scale, see SetChannelVolumeScale */

GVAR(u32, CurrentMusicState, []);         /* NOTE: cleared by LoadLevelSoundConfig (state of the music, see RunMusicStateMachine) */

GVAR(u16, MusicStopping, []);         /* 1 while the music is being stopped */

GVAR(u16, CameraAngle);           /* camera angle */

GVAR(s32, RenderCameraPosition, []);         /* listener position (x, y, z) */

GVAR(s16, SineTable, []);         /* sine table */

GVAR(u16, MinChannelVolume);           /* minimum volume of a positioned sound */

void StopMusic(void);

void RunMusicStateMachine(void);

void UpdateChannels(void);        /* per frame update of the channels */


int ApproxDistance2D(int dx, int dz);        /* distance in the x/z plane */

GVAR(u16, StickDpadDirty); GVAR(u16, StickDpadBits1); GVAR(u16, PadPortsInitialised); GVAR(u16, PadRecordActive);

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

/* Volume (distance falloff over 0x2C00 units, at least MinChannelVolume) and pan (-4096..4096, from the direction
 * against the camera) of a sound at `pos`. Returns the distance. */
// 0x80041024
s32 ComputeSoundVolumePan(const s32 *pos, u16 *volume, s16 *pan)
{
    s16 view[3];
    s16 dir[3];
    s32 dist;
    s32 left;
    s32 p;

    AngleToVector((s16)(CameraAngle - 0x400), view);
    dist = GetPlaneDistance(RenderCameraPosition, pos, dir);

    left = 0x2C00 - dist;
    if (left < 0) {
        *volume = 0;
    } else {
        *volume = (left << 12) / 0x2C00;
    }
    if (*volume < MinChannelVolume) {
        *volume = MinChannelVolume;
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

// 0x80041178
u16 GetReverbOption(void)
{
    return ReverbOption;
}

// 0x80041188
void SetReverbOption(int a)
{
    ReverbOption = a;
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
        ComputeSoundVolumePan((const s32 *)(uptr)(u32)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * MasterVolumeSetting[0]) >> 12) << 2;
        ctx.pan = cmd->op == 3 ? 0 : distPan << 2;
        break;
    case 4:
    case 5:
        ComputeSoundVolumePan((const s32 *)(uptr)(u32)cmd->pos, &distVolume, &distPan);
        ctx.vol = (((((u32)distVolume * (s16)vol) >> 12) * MasterVolumeSetting[0]) >> 12) << 2;
        ctx.pan = cmd->op == 5 ? 0 : distPan << 2;
        break;
    case 10:
        /* the original asks for the position but then leaves volume and pan of the request as they were on the
         * stack (unspecified); op 10 is never used with a real sound */
        ComputeSoundVolumePan((const s32 *)(uptr)(u32)cmd->pos, &distVolume, &distPan);
        break;
    default:
        ctx.vol = (((u32)(s16)vol * MasterVolumeSetting[0]) >> 12) << 2;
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
        (chan->pos = cmd->pos);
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
            ComputeSoundVolumePan((const s32 *)(uptr)(u32)chan->pos, &distVolume, &distPan);
            SetVoiceVolumePan(chan->handle,
                          (((((u32)distVolume * chan->vol) >> 12) * MasterVolumeSetting[0]) >> 12) << 2,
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
    music = (MusicState *)(uptr)(u32)CurrentMusicState[0];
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
    VoiceTickCounter[0] += GlobalByteTable[VAR_FRAME_DELTA];
    UpdateVoices();
    if (GetMusicVolume() != 0) {
        UpdateSongs(GlobalByteTable[VAR_FRAME_DELTA]);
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
        (SoundChannels[i].pos = 0);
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
