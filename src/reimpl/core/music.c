/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x800444F8-0x80045FE0: hypothetical source file core/music.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "reimpl_common.h"
#include "sound_types.h"
#include "core/music.h"
#include "core/spu.h"

GVAR(s32, CurrentSongOwner);

GVAR(s16, PitchTable, []);         /* pitch table, 0x3C entries */

/* Releases the voice of a note slot and marks the slot free. */
#define NOTE_FREE(n)     do {         StopVoice((n)->handle);         (n)->handle = -1;         ((n)->owner = -1);         (n)->timer = -1;         (n)->chan = 0xFF;     } while (0)

GVAR(u8, SongBasePan);            /* base pan of the song */

GVAR(s16, PitchBendPercent);           /* pitch bend in percent */

GVAR(u16, SoundNumberOffset);           /* sound number offset */

GVAR(u8, SongMasterVolume);            /* master volume of the song */

GVAR(s32, SongTempo);           /* tempo read from a tempo event */

u32 ReadVarLengthNumber(const u8 **pp);

GVAR(const char, TrackChunkId, []);  /* track chunk id */

GVAR(const char, FileHeaderChunkId, []);  /* file header chunk id */

u32 ReadBigEndianWord(const u8 **pp);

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
void SetDefaultNoteRecord(NoteChan *p)
{
    p->volume = 0x7F;
    p->sound = 0;
    p->pan = 0x40;
    p->reverb = 0;
    p->bank = 0;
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
    s32 tick = SongSlots[owner].step;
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
    cfg = &P32_GET(ChannelConfigs)[chan];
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
        (slot->owner = CurrentSongOwner);
        if (len == -1) {
            slot->timer = len;
        } else {
            slot->timer = len * SongSlots[CurrentSongOwner].scale;
        }
    }
}

/* Resets the 16 channel setups of song `song` and frees its notes. */
// 0x80044AE0
void ResetSongChannels(int song)
{
    int i;

    for (i = 0; i < 16; i++) {
        SetDefaultNoteRecord(&SongSlots[song].chans[i]);
    }
    FreeSongNotes(song);
}

/* Sets reverb preset `preset` (0 = off, 1..13), remembering the flag in p->reverb. */
// 0x80044B58
void SetReverbPreset(NoteChan *p, u8 preset)
{
    SpuReverbAttr attr;
    const ReverbPreset *cfg;

    if (preset == 0) {
        p->reverb = 0;
        return;
    }
    p->reverb = 1;
    if (preset < 0xE) {
        cfg = &ReverbPresets[preset];
        if (cfg != P32_GET(CurrentReverbPreset)) {
            attr.mode = cfg->mode;
            attr.depth.left = cfg->left;
            attr.depth.right = cfg->right;
            attr.delay = cfg->delay;
            attr.feedback = cfg->feedback;
            P32_SET(CurrentReverbPreset, cfg);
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
        attr.depth.right = P32_GET(CurrentReverbPreset)->right;
    } else {
        attr.depth.right = v;
        attr.depth.left = P32_GET(CurrentReverbPreset)->left;
    }
    cfg = P32_GET(CurrentReverbPreset);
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
        SetReverbPreset(c, val);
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
        P32_POSTDEC(t->cursor);
        (t->status = t->last);
    }
    chan = t->status & 0xF;
    switch (t->status & 0xF0) {
    case 0x80:
        note = *P32_POSTINC(t->cursor);
        P32_POSTINC(t->cursor);
        ReleaseSongNotes(chan, note - 0x24);
        break;
    case 0x90:
        note = *P32_POSTINC(t->cursor);
        vel = *P32_POSTINC(t->cursor);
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
        P32_ADD(t->cursor, 2);
        break;
    case 0xB0:
        ctrl = *P32_POSTINC(t->cursor);
        val = *P32_POSTINC(t->cursor);
        ApplyChannelController(&P32_GET(ChannelConfigs)[chan], ctrl, val);
        break;
    case 0xC0:
        P32_GET(ChannelConfigs)[chan].sound = *P32_POSTINC(t->cursor);
        break;
    case 0xD0:
        P32_POSTINC(t->cursor);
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
        P32_ADD(t->cursor, 2);
    } else if (t->status == 0xF3) {
        P32_ADD(t->cursor, 1);
    }
}

/* Skips a block of data (variable-length size). */
// 0x80044FE0
void SkipEventData(SongTrack *t)
{
    u32 n = ReadVarLengthNumber(&t->cursor);

    P32_ADD(t->cursor, n);
}

/* Executes a meta event: tempo (0x51), end of track (0x2F), skips the known text/data ones; returns 0 or -0x3B. */
// 0x8004501C
int ExecuteMetaEvent(SongTrack *t)
{
    const u8 *c = P32_GET(t->cursor);
    int type = *c;
    int ret = 0;

    P32_SET(t->cursor, c + 1);
    if (type == 0x51) {
        P32_SET(t->cursor, c + 3);
        SongTempo = c[2] << 16;
        SongTempo += c[3] << 8;
        SongTempo += c[4];
        P32_SET(t->cursor, c + 5);
    } else if (type == 0x2F) {
        t->flags |= 1;
    } else if (type < 8 || type == 0x20 || type == 0x54 || type == 0x58 || type == 0x59 || type == 0x7F) {
        u32 n = ReadVarLengthNumber(&t->cursor);

        P32_ADD(t->cursor, n);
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
    u8 st = *P32_GET(t->cursor);

    P32_POSTINC(t->cursor);
    (t->status = st);
    if (st == 0xFF) {
        ret = ExecuteMetaEvent(t);
    } else if (st == 0xF0 || st == 0xF7) {
        SkipEventData(t);
    } else if (st == 0xF2 || st == 0xF3) {
        SkipSystemEvent(t);
    } else {
        ExecuteChannelEvent(t);
        (t->last = st);
    }
    return ret;
}

/* Advances all tracks of song `s` by one update: runs the events that are due; returns 0 or a negative error code. */
// 0x80045228
int AdvanceSong(Song *s)
{
    int i, a0, a1;

    SongTempo = 0;
    P32_SET(ChannelConfigs, s->chans);
    SongMasterVolume = s->volume;
    SoundNumberOffset = s->soundBase;
    PitchBendPercent = s->bend;
    SongBasePan = s->pan;
    for (i = 1; i < s->numTracks; i++) {
        SongTrack *t = &s->tracks[i];

        if (P32_GET(t->cursor) == 0) {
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
                P32_SET(t->cursor, 0);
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

        if (P32_GET(s->data) != 0 && !(s->flags & 1)) {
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
    if (P32_GET(s->data) == 0) {
        return -0x3D;
    }
    if (mode == 1) {
        int i;

        ResetSongChannels(song);
        for (i = 1; i < s->numTracks; i++) {
            SongTrack *t = &s->tracks[i];

            (t->status = 0);
            (t->last = 0);
            P32_SET(t->cursor, P32_GET(t->start) + 8);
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
    if (P32_GET(s->data) == 0) {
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
    if (P32_GET(s->data) == 0) {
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
    if (P32_GET(s->data) == 0) {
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
    const u8 *p = P32_GET(s->data) + (s->hdrLen + 8);
    int i = 0;

    if (s->numTracks != 0) {
        do {
            SongTrack *t = &s->tracks[i];
            u32 len;

            if (strncmp((const char *)p, TrackChunkId, 4) != 0) {
                return -0x3A;
            }
            P32_SET(t->start, p);
            p += 4;
            len = ReadBigEndianWord(&p);
            t->len = len;
            (t->last = 0);
            P32_SET(t->cursor, p);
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
        P32_SET(s->tracks[1].start, P32_GET(s->tracks[0].start));
        P32_SET(s->tracks[1].cursor, P32_GET(s->tracks[0].cursor));
        s->tracks[1].len = s->tracks[0].len;
        s->tracks[1].timer = s->tracks[0].timer;
        (s->tracks[1].status = s->tracks[0].status);
        (s->tracks[1].last = s->tracks[0].last);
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

        if (P32_GET(s->data) == 0) {
            int r;
            u8 n;

            P32_SET(s->pos, data);
            if (strncmp(FileHeaderChunkId, (const char *)data, 4) != 0) {
                return -0x40;
            }
            P32_SET(s->pos, P32_GET(s->pos) + 4);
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
            P32_SET(s->data, data);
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
    P32_SET(s->pos, 0);
    P32_SET(s->data, 0);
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
        (NoteSlots[i].owner = -1);
        NoteSlots[i].handle = -1;
    }
    i = 0;
    do {
        Song *s = &SongSlots[i];

        P32_SET(s->data, 0);
        ResetSongChannels(i);
        for (j = 0; j < 20; j++) {
            P32_SET(s->tracks[j].start, 0);
            s->pan = 0x40;
            s->volume = 0x7F;
            s->bend = 0;
            s->soundBase = 0;
        }
        i++;
    } while (i <= 0);
    P32_SET(CurrentReverbPreset, ReverbPresets);
}
