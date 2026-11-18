/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80040EB4-0x80041B14: hypothetical source file core/channels.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u16 D_800629A4, D_800629A6, StickDpadBits1;

extern u16 D_80080870[], D_80080872[];

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

extern u16 D_80080870[];         /* master volume in percent-like units, see SetSoundVolume */

extern u16 D_80080872[];         /* channel volume scale, see SetChannelVolumeScale */

extern u32 CurrentMusicState[];         /* NOTE: cleared by LoadLevelSoundConfig (state of the music, see RunMusicStateMachine) */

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

u16 GetEnvelopeLowerBound(EnvState *e, EnvParams *p);

u16 GetEnvelopeUpperBound(EnvState *e, EnvParams *p);

void StepEnvelopeAttack(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeDecay(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeRelease(EnvState *e, EnvParams *p, int limit, u32 step);

void StepEnvelopeReleaseFull(EnvState *e, EnvParams *p, int limit);

void StepEnvelopeReleaseSoft(EnvState *e, EnvParams *p, int limit);

void StopMusic(void);

void RunMusicStateMachine(void);

void UpdateChannels(void);        /* per frame update of the channels */

int UpdateSongs(int step);   /* per frame update of the music scripts */

void PlaySoundFlat(int sound);

void PlaySoundAtPosition(const s32 *pos, int sound);

extern u8 D_800D28B1[];          /* ticks per frame */

/* Plays a positioned sound for an object: sound 0x80 + a nibble from the object's info byte * 16 + offset. */
typedef struct SoundSource {
    u8 unk00[0x3C];
    const u8 *info;              /* 0x3C */
} SoundSource;

typedef struct SoundTrigger {
    u8 unk00[0x14];
    s32 pos[3];                  /* 0x14: position of the sound */
} SoundTrigger;

typedef struct SoundHolder {
    u8 unk00[0x38];
    SoundTrigger *trigger;       /* 0x38 */
} SoundHolder;

int ApproxDistance2D(int dx, int dz);        /* distance in the x/z plane */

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

/* ---- the music player ---- */
extern EnvParams MusicEnvelopeParams[];   /* rows of 0x14 bytes, indexed by MusicState.index */

/* ---- CD audio layer (XA / CDDA music and the streaming state around it) ---- */
/* Two CD audio streams: a handle (-1 = none) and the data it was created from. */
typedef struct CdStream {
    s32 handle;
    const void *data;
} CdStream;

extern CdStream CdStreams[2];

extern struct { u16 index, value; } XaChannelByAsset[13];    /* asset index -> XA channel + 1 */

extern struct { u16 index, value; } XaLevelTable[];    /* per level kind: XA asset + first channel */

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

extern PadRec *PadRecordBuffers[];             /* [0]: recorded input */

extern u16 D_800629F6, StickDpadBits1, D_800629FA, D_80069D8A;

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

extern ReverbPreset ReverbPresets[];

extern const ReverbPreset *CurrentReverbPreset;   /* preset in use */

void SetDefaultNoteRecord(u8 *p);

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

void ReleaseSongNotes(u8 chan, u8 note);

void FreeSongNotes(int owner);

void StartSongNote(u8 chan, u8 note, u8 vel, int len);

void SetReverbPreset(u8 *p, u8 preset);

void SetReverbDepth(u8 vol, int right);

/* ---- song slots: loading, playing, stopping ---- */
extern Song SongSlots[1];       /* the song slots (only one is used) */

void CountDownSongNotes(int owner);

void ResetSongChannels(int song);

s16 ReadBigEndianS16(const u8 **cursor);

int SetupSong(int song, int mode, int flag, u8 vol);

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

// 0x80041178
u16 GetReverbOption(void)
{
    return D_800629A6;
}

// 0x80041188
void SetReverbOption(int a)
{
    D_800629A6 = a;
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
