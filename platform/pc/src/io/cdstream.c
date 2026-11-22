/* PC backend: CD audio streams. XA-ADPCM (the game's XA music and ambience) and CDDA tracks are decoded here to 44100 Hz
 * stereo and handed to the SPU mixer (spu.c) through a ring buffer.
 *
 * The files of the extracted disc are RIFF/CDXA containers: a 44 byte header, then raw 2352 byte sectors (12 byte sync,
 * 4 byte header, 8 byte subheader, 2324 bytes of data). The game reads an XA file by CdControl(ReadS) with a filter
 * (file, channel) and counts the sectors in its ready callback, one call per sector that passed the filter. We do the same:
 * the main thread (Cdstream_Tick, called from VSync) reads sectors while the ring holds less than a short read-ahead, so the
 * stream runs at the speed of the audio device and the game's sector counter stays in step with what is heard. */
#include <stdio.h>
#include <string.h>
#include "types.h"
#include "plat_host.h"

#define RING_FRAMES  32768           /* power of two */
#define READ_AHEAD   5300            /* frames (120 ms) the main thread keeps queued */
#define SECTOR_RAW   2352
#define MAX_SKIP     600             /* sectors of other channels skipped per tick */
#define OUT_RATE     44100

typedef struct {
    s16 l;
    s16 r;
} Frame;

static Frame Ring[RING_FRAMES];
static volatile unsigned RingW;
static volatile unsigned RingR;   /* frame counters; written by the main thread / the audio thread */

static FILE *Fp;
static int Mode;                  /* 0 = off, 1 = XA, 2 = CDDA */
static long DataOffset;           /* start of sector 0 in the file */
static u32 Sector;
static u32 SectorCount;   /* next sector to read, total */
static int FilterFile;
static int FilterChan;
static int Quiet;                 /* movie audio: the game's ready callback is not called */
static int PosValid;              /* the file position is at Sector */

/* XA decoder state */
static int Old[2][2];             /* per channel: previous two output samples */
static double T;                  /* resampler position inside the current chunk (-1 .. n-1) */
static int PrevL;
static int PrevR;

void Plat_CdAudioSetSource(int (*pull)(s16 *buf, int frames));   /* spu.c */

static int Pull(s16 *buf, int frames)
{
    unsigned r = RingR;
    unsigned w = __atomic_load_n(&RingW, __ATOMIC_ACQUIRE);
    int n = (int)(w - r);
    int i;

    if (n > frames) {
        n = frames;
    }
    for (i = 0; i < n; i++) {
        Frame f = Ring[(r + (unsigned)i) & (RING_FRAMES - 1)];

        buf[i * 2] = f.l;
        buf[i * 2 + 1] = f.r;
    }
    if (!__atomic_compare_exchange_n(&RingR, &r, r + (unsigned)n, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
        return 0;   /* the main thread flushed the ring meanwhile */
    }
    return n;
}

static int Queued(void)
{
    return (int)(__atomic_load_n(&RingW, __ATOMIC_RELAXED) - __atomic_load_n(&RingR, __ATOMIC_ACQUIRE));
}

static void Push(int l, int r)
{
    unsigned w = RingW;

    if ((int)(w - __atomic_load_n(&RingR, __ATOMIC_ACQUIRE)) >= RING_FRAMES) {
        return;   /* full: drop */
    }
    Ring[w & (RING_FRAMES - 1)].l = (s16)l;
    Ring[w & (RING_FRAMES - 1)].r = (s16)r;
    __atomic_store_n(&RingW, w + 1, __ATOMIC_RELEASE);
}

static void Close(void)
{
    if (Fp != NULL) {
        fclose(Fp);
        Fp = NULL;
    }
    Mode = 0;
}

void Cdstream_Stop(void)
{
    Close();
    /* drop what is queued: the drive stops at once */
    __atomic_store_n(&RingR, __atomic_load_n(&RingW, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
}

static int Open(const char *path, long dataOffset, long rawSize)
{
    long size;

    Cdstream_Stop();
    Fp = fopen(path, "rb");
    if (Fp == NULL) {
        fprintf(stderr, "[cdstream] cannot open %s\n", path);
        return 0;
    }
    fseek(Fp, 0, SEEK_END);
    size = ftell(Fp);
    DataOffset = dataOffset;
    SectorCount = (u32)((size - dataOffset) / rawSize);
    PosValid = 0;
    memset(Old, 0, sizeof(Old));
    T = 0;
    PrevL = PrevR = 0;
    Plat_CdAudioSetSource(Pull);
    return 1;
}

/* Starts an XA stream of the RIFF/CDXA file `path` at sector `first` (counted from the start of the file data). */
void Cdstream_StartXa(const char *path, u32 first, int file, int chan)
{
    if (!Open(path, 44, SECTOR_RAW)) {
        return;
    }
    fprintf(stderr, "[cdstream] XA %s from sector %u, filter %d/%d\n", path, first, file, chan);
    Sector = first;
    Quiet = 0;
    FilterFile = file;
    FilterChan = chan;
    Mode = 1;
}

/* Starts the audio of a movie (RIFF/CDXA .STR file) at sector `first`: every audio sector is played, whatever its channel. */
void Cdstream_StartMovieAudio(const char *path, u32 first)
{
    Cdstream_StartXa(path, first, -1, -1);
    Quiet = Mode == 1;
}

/* Starts a CDDA track from a raw image file (2352 byte sectors, no header). */
void Cdstream_StartCdda(const char *path)
{
    if (!Open(path, 0, SECTOR_RAW)) {
        return;
    }
    fprintf(stderr, "[cdstream] CDDA %s\n", path);
    Sector = 0;
    Mode = 2;
}

static int ReadSector(u8 *buf)
{
    if (Sector >= SectorCount) {
        return 0;
    }
    if (!PosValid) {
        fseek(Fp, DataOffset + (long)Sector * SECTOR_RAW, SEEK_SET);
        PosValid = 1;
    }
    if (fread(buf, 1, SECTOR_RAW, Fp) != SECTOR_RAW) {
        return 0;
    }
    Sector++;
    return 1;
}

/* ---- XA-ADPCM ---- */
static const int Pos[4] = { 0, 60, 115, 98 };
static const int Neg[4] = { 0, 0, -52, -55 };

/* Decodes the 28 samples of block `b` (0..7) of a sound group into out[0..27] for channel `ch`. */
static void DecodeBlock(const u8 *g, int b, int ch, s16 *out)
{
    int param = g[b < 4 ? b : b + 4];
    int shift = param & 15;
    int filter = (param >> 4) & 3;
    int w;
    int p1 = Old[ch][0];
    int p2 = Old[ch][1];

    if (shift > 12) {
        shift = 9;
    }
    for (w = 0; w < 28; w++) {
        const u8 *q = g + 16 + w * 4;
        u32 word = (u32)q[0] | ((u32)q[1] << 8) | ((u32)q[2] << 16) | ((u32)q[3] << 24);
        int s = (int)((word >> (b * 4)) & 15) << 12;
        int v;

        if (s & 0x8000) {
            s |= ~0xFFFF;
        }
        v = (s >> shift) + ((p1 * Pos[filter] + p2 * Neg[filter] + 32) >> 6);
        if (v > 32767) {
            v = 32767;
        } else if (v < -32768) {
            v = -32768;
        }
        p2 = p1;
        p1 = v;
        out[w] = (s16)v;
    }
    Old[ch][0] = p1;
    Old[ch][1] = p2;
}

/* Linear resampler from `rate` to 44100 Hz; the chunk is appended to the ring. */
static void Resample(const s16 *l, const s16 *r, int n, int rate)
{
    double step = (double)rate / OUT_RATE;

    while (T < n - 1) {
        int i = (int)(T < 0 ? -1 : T);
        double f = T - i;
        int l0 = i < 0 ? PrevL : l[i];
        int r0 = i < 0 ? PrevR : r[i];
        int l1 = l[i + 1];
        int r1 = r[i + 1];

        Push((int)(l0 + (l1 - l0) * f), (int)(r0 + (r1 - r0) * f));
        T += step;
    }
    T -= n;
    PrevL = l[n - 1];
    PrevR = r[n - 1];
}

/* One XA sector that passed the filter. */
static void DecodeXaSector(const u8 *s)
{
    static s16 L[18 * 224];
    static s16 R[18 * 224];
    int coding = s[19];
    int stereo = coding & 1;
    int rate = (coding & 4) ? 18900 : 37800;
    int g;
    int b;
    int n = 0;

    if (coding & 0x10) {
        return;   /* 8 bit XA: not used by this game */
    }
    for (g = 0; g < 18; g++) {
        const u8 *grp = s + 24 + g * 128;

        if (stereo) {
            for (b = 0; b < 8; b += 2) {
                DecodeBlock(grp, b, 0, L + n + (b >> 1) * 28);
                DecodeBlock(grp, b + 1, 1, R + n + (b >> 1) * 28);
            }
            n += 112;
        } else {
            for (b = 0; b < 8; b++) {
                DecodeBlock(grp, b, 0, L + n + b * 28);
            }
            memcpy(R + n, L + n, 224 * sizeof(s16));
            n += 224;
        }
    }
    Resample(L, R, n, rate);
}

/* Main thread, once per frame: keeps the ring filled. `ready` is the game's CdReadyCallback (called once per sector that
 * passed the filter, with CdlDataReady = 1), or NULL. */
void Cdstream_Tick(void (*ready)(int))
{
    static u8 sec[SECTOR_RAW];
    int skipped = 0;

    while (Mode != 0 && Queued() < READ_AHEAD) {
        if (!ReadSector(sec)) {
            Close();   /* end of data */
            break;
        }
        if (Mode == 2) {
            int i;

            for (i = 0; i < SECTOR_RAW; i += 4) {
                Push((s16)(sec[i] | (sec[i + 1] << 8)), (s16)(sec[i + 2] | (sec[i + 3] << 8)));
            }
            continue;
        }
        if (!(sec[18] & 4) || (FilterFile >= 0 && (sec[16] != FilterFile || sec[17] != FilterChan))) {
            if (++skipped > MAX_SKIP) {
                break;
            }
            continue;
        }
        DecodeXaSector(sec);
        if (ready != NULL && !Quiet) {
            ready(1);
        }
    }
}

int Cdstream_Active(void)
{
    return Mode != 0;
}
