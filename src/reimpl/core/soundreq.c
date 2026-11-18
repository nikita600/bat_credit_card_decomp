/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80041B14-0x80042710: hypothetical source file core/soundreq.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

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

extern s32 RenderCameraPosition[];         /* listener position (x, y, z) */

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

void ResetPadMarkers(u8 *obj);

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

// 0x80041CDC
void ClearSoundSlot(u16 *p)
{
    *p = 0xFFFF;
}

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
