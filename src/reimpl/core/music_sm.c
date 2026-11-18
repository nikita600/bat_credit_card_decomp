/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x8003FF00-0x80040EB4: hypothetical source file core/music_sm.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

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

void StopMusic(void);

void RunMusicStateMachine(void);

int UpdateSongs(int step);   /* per frame update of the music scripts */

void PlaySoundFlat(int sound);

void PlaySoundAtPosition(const s32 *pos, int sound);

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

// 0x80040120
u16 GetSoundVolumeSetting(void)
{
    return D_80080870[0];
}

// 0x80040130
void SetSoundVolume(int percent)
{
    D_80080870[0] = percent;
    SetSpuMasterVolume((u16)percent * 3);
}

// 0x80040160
u16 GetMasterVolumeSetting(void)
{
    return D_80080872[0];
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
