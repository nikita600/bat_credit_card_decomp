/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800433B0-0x800444F8: hypothetical source file core/pad.c (guess; extent and name are ours) - name is a guess */

#include "game.h"

extern u16 D_800629A4, D_800629A6, StickDpadBits1;

extern u32 D_800629FC[];         /* indexed by a signed halfword */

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

typedef struct QueueObj { u8 pad0[0xC]; u32 field0C; } QueueObj;

extern QueueObj *MapUpdateQueue[];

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

// 0x800433B0
u32 GetPadLayoutEntry(int a)
{
    return D_800629FC[(s16)a];
}

// 0x800433CC
int IsKnownPadType(int a)
{
    return a == 4 || a == 7;
}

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

/* Resets the "none" markers of an object. */
// 0x80043484
void ResetPadMarkers(u8 *obj)
{
    *(u16 *)(obj + 0x98) = 0xFFFF;
    *(u16 *)(obj + 0x9A) = 0xFFFF;
    *(u16 *)(obj + 0x96) = 0xFFFF;
    *(u16 *)(obj + 0x0C) = 0xFFFF;
    obj[0x9E] = 0x80;
    obj[0x9F] = 0x80;
    obj[0xA0] = 0x80;
    obj[0xA1] = 0x80;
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

// 0x80044460
void DisableStickAsDpad(void)
{
    StickDpadBits1 = 0;
}

// 0x80044470
void EnableStickAsDpad(void)
{
    StickDpadBits1 = 1;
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
