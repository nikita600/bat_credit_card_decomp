/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800444F8-0x80045FE0: hypothetical source file core/music.c (guess; extent and name are ours) - name is a guess */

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

extern s32 CurrentSongOwner;

extern u8 SongStates[];          /* songs, 560 bytes each, the first word is the tick */

extern s16 PitchTable[];         /* pitch table, 0x3C entries */

/* Releases the voice of a note slot and marks the slot free. */
#define NOTE_FREE(n)     do {         StopVoice((n)->handle);         (n)->handle = -1;         (n)->owner = -1;         (n)->timer = -1;         (n)->chan = 0xFF;     } while (0)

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

/* ---- song slots: loading, playing, stopping ---- */
extern Song SongSlots[1];       /* the song slots (only one is used) */

extern const char TrackChunkId[];  /* track chunk id */

extern const char FileHeaderChunkId[];  /* file header chunk id */

void CountDownSongNotes(int owner);

void ResetSongChannels(int song);

u32 ReadBigEndianWord(const u8 **pp);

s16 ReadBigEndianS16(const u8 **cursor);

int SetupSong(int song, int mode, int flag, u8 vol);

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

/* Reads a big-endian signed halfword through a byte cursor and advances it by 2. */
// 0x80044554
s16 ReadBigEndianS16(const u8 **cursor)
{
    const u8 *p = *cursor;

    *cursor = p + 2;
    return (s16)((p[0] << 8) + p[1]);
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

/* Default values of a 5 byte record. */
// 0x800445DC
void SetDefaultNoteRecord(u8 *p)
{
    p[1] = 0x7F;
    p[0] = 0;
    p[2] = 0x40;
    p[3] = 0;
    p[4] = 0;
}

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
