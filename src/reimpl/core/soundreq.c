/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80041B14-0x80042710: hypothetical source file core/soundreq.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/spu.h"
#include "core/unpack.h"
#include "core/music_sm.h"
#include "core/soundreq.h"

GVAR(s32, RenderCameraPosition, []);         /* listener position (x, y, z) */

/* ---- sound requests of the game objects ---- */
GVAR(u16, RandomSoundListA, []);
GVAR(u16, RandomSoundListB, []); /* three sound numbers each (random picks) */

int ApproxDistance2D(int dx, int dz);        /* distance in the x/z plane */

u32 GetObjectVisibility(void *obj);             // 0x80041B14
/* overlay: non-zero low byte = the object is visible */
#ifdef BAT_ORIGINAL_LAYOUT
void PlaySoundFromSource(const void *source, int offset)
{
    const s32 *pos = source;
    const ModelEntry *model = *(const ModelEntry *const *)((const u8 *)source + 0x3C);
#else
void PlaySoundFromParts(const s32 *pos, const ModelEntry *model, int offset)
{
#endif
    SndCmd cmd;
    int kind = 0;

    if (model != NULL) {
        kind = (model->flags >> 2) & 0xF;
    }
    cmd.sound = (kind << 4) + 0x80 + offset;
    cmd.time = 2;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.pos = pos;
    cmd.op = 2;
    cmd.prio = 1;
    PlaySoundCommand(&cmd);
}

// 0x80041B94
/* Stops every channel that plays `sound`. */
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

// 0x80041C1C
/* Handles a sound request (byte 2 = 0x45: stop sound byte 1; else play it, positioned if the holder has a position).
 * Always returns 3. */
int HandleSoundRequest(const u8 *request, const FileSlot *holder)
{
    const EvScript *script = (const EvScript *)holder->obj;
    s32 pos[3];

    if (request[2] == 0x45) {
        StopSound(request[1]);
        return 3;
    }
    if (script->pos[0] == 0 && script->pos[1] == 0 && script->pos[2] == 0) {
        PlaySoundFlat(request[1]);
        return 3;
    }
    pos[0] = script->pos[0];
    pos[1] = script->pos[1];
    pos[2] = script->pos[2];
    PlaySoundAtPosition(pos, request[1]);
    return 3;
}

// 0x80041CDC
void ClearSoundSlot(u16 *p)
{
    *p = 0xFFFF;
}

// 0x80041CE8
/* Stops the sounds of the source `pos`: either those in channels flagged 4 (3D) that it started (all of them if
 * sound is -1, else only `sound`), when `all` is set, or the single channel kept in *slot. */
void StopSourceSounds(const void *pos, int sound, s16 *slot, int all)
{
    SndCmd cmd;
    int i;

    cmd.op = 6;
    if (slot == NULL) {
        s16 want = sound;

        for (i = 0; i < 24; i++) {
            SoundChan *chan = &SoundChannels[i];

            if (chan->active != 0 && chan->pos == pos && (u16)all != 0 && (chan->flags & 4) &&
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

// 0x80041E74
/* Plays sound (flags & 0x3FF) at `pos` (bit 0x400: with reverb as set by the option), looping if its record says
 * so (ops 5/4, else 3/2; `plain` picks the pan-less one). The channel goes to *slot (the previous one there is
 * stopped first). */
void PlaySoundAtSource(const void *pos, int flags, s16 *slot, int plain)
{
    SndCmd cmd;
    int sound = flags & 0x3FF;

    cmd.pos = pos;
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

// 0x80041F98
/* Pauses the sound: silences every active channel and marks it. */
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

// 0x80042028
/* Ends the pause: clears the marks (SetChannelVolumeScale restores the volumes) and tells the music to go on. */
void ResumeSound(void)
{
    MusicState *music;
    int i;

    if (SfxFlags[0] & 2) {
        SfxFlags[0] = SfxFlags[0] & 0xFFFD;
        for (i = 0; i < 24; i++) {
            SoundChan *chan = &SoundChannels[i];

            if (chan->flags & 8) {
                chan->flags &= 0xFFF7;
            }
        }
    }
    music = CurrentMusicState;
    if (music != NULL) {
        music->resume = 1;
    }
}

// 0x8004209C
/* Plays sound `sound` flat. */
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

// 0x800420E4
/* Plays sound (sound & 0x3FF) at `pos` (bit 0x400: reverb as set by the option); op 4 if its record says
 * "looping", else 2. */
void PlaySoundAtPosition(const s32 *pos, int sound)
{
    SndCmd cmd;
    int number;

    cmd.pos = pos;
    cmd.time = (sound & 0x400) ? 1 : 2;
    number = sound & 0x3FF;
    cmd.vol = -1;
    cmd.pitch = -1;
    cmd.prio = 1;
    cmd.sound = number;
    cmd.op = (GetSoundEntryFlag2(number) & 0xFFFF) ? 4 : 2;
    PlaySoundCommand(&cmd);
}

// 0x8004215C
/* Plays sound (sound & 0x3FF) at `pos` with its pitch shifted by `pitch` plus a random +-`spread`. */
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
    cmd.pos = pos;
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

// 0x800422E4
/* One of three sounds, at random. */
void PlayRandomSoundOfThree(const void *pos)
{
    u32 r = (u16)GetRandomNumber();

    PlaySoundWithPitchSpread(pos, RandomSoundListA[r % 3], 0, 0xC8);
}

// 0x80042354
void PlayRandomSoundFromTable(const void *pos)
{
    u32 r = (u16)GetRandomNumber();

    PlaySoundWithPitchSpread(pos, RandomSoundListB[r % 3], 0, 0xC8);
}

// 0x800423C4
/* Object sound by kind: 0 = once, 1 = looping (into *slot of PlaySoundAtSource with no slot), 2 = stop and play once. */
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

// 0x80042508
/* Starts the looping sound of an object (kind 0..3); returns the channel or -1. */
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

// 0x800425C0
/* Per frame sound of an object: starts, retunes and stops its looping sound by the distance to the listener. */
void UpdateObjectLoopSound(SoundObj *obj)
{
    SceneInfo *scene = (SceneInfo *)CurrentScene[0]->obj;
    int dist = ApproxDistance2D(RenderCameraPosition[0] - obj->pos[0], RenderCameraPosition[2] - obj->pos[2]);

    if ((GetObjectVisibility(obj) & 0xFF) == 0) {
        if (scene->paused == 0) {
            dist = 0x2C01;
        }
    } else if (dist < 0x1C00) {
        if ((GetRandomNumber() & 0x3F) == 0) {
            StartObjectLoopSound(obj, 2);
        }
    }

    if (obj->slot == -1) {
        if (dist < 0x2C00) {
            (obj->slot = StartObjectLoopSound(obj, 0));
        }
    } else if (dist > 0x2C00) {
        StopAllSourceSounds(obj);
        (obj->slot = -1);
    } else {
        SoundChan *chan = &SoundChannels[obj->slot];

        SetVoicePitch(chan->handle, (GetSoundEntryPitch((u16)obj->slot) & 0xFFFF) + (obj->pitchOffset >> 12) - 0xC8);
    }
}
