/* PC backend: movie streams (libstr St* calls). A movie is a RIFF/CDXA .STR file: 2352 byte sectors, video sectors carry a 32 byte
 * header (magic, chunk number / count, frame number, ...) and 2016 bytes of frame data, XA audio sectors are interleaved.
 * StGetNext assembles the chunks of the next frame and hands it out when the disc would have delivered its last sector (a
 * double speed drive reads 150 sectors/s), so the movie runs at its own speed; the audio is played by cdstream.c from the same
 * start. After the end of the file StGetNext hands out frames with an impossible frame number, which the game takes as the
 * end of the movie (it checks the number against its frame range).
 * No game headers (windows.h clashes with them). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define SECTOR_RAW   2352
#define PAYLOAD      2016
#define HEADER       32
#define MAX_CHUNKS   64
#define POOL         4
#define SECTORS_PER_SEC 150.0

typedef struct {
    unsigned char hdr[HEADER];
    unsigned char data[MAX_CHUNKS * PAYLOAD];
    unsigned bytes;
    int used;
} Frame;

static Frame Pool[POOL];
static FILE *Fp;
static unsigned Sector;
static unsigned SectorCount;
static LARGE_INTEGER Freq;
static LARGE_INTEGER T0;
static int Active;
static int Eof;
static unsigned long long Stamp;
static unsigned long long Stamps[POOL];
static unsigned StartSector;
static Frame *Building;              /* the frame being assembled */
static int Have;                     /* Building has a frame number */
static unsigned CurFrame;
static unsigned ChunksDone;
static unsigned ChunksTotal;

void Plat_CdTick(void);   /* cd.c: keeps the audio stream fed */

int Strmovie_IsActive(void)
{
    return Active;
}

static double Now(void)
{
    LARGE_INTEGER t;

    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - T0.QuadPart) / (double)Freq.QuadPart;
}

void Strmovie_Stop(void)
{
    if (Fp != NULL) {
        fprintf(stderr, "[str] stopped after %.1f s at sector %u of %u\n", Now(), Sector, SectorCount);
        fclose(Fp);
        Fp = NULL;
    }
    Active = 0;
}

/* Starts the stream of the RIFF/CDXA file `path` at sector `first` (counted from the start of the file data). */
void Strmovie_Start(const char *path, unsigned first)
{
    long size;
    int i;

    Strmovie_Stop();
    Fp = fopen(path, "rb");
    if (Fp == NULL) {
        fprintf(stderr, "[str] cannot open %s\n", path);
        return;
    }
    fseek(Fp, 0, SEEK_END);
    size = ftell(Fp);
    SectorCount = (unsigned)((size - 44) / SECTOR_RAW);
    Sector = StartSector = first;
    Building = NULL;
    Have = 0;
    fseek(Fp, 44 + (long)first * SECTOR_RAW, SEEK_SET);
    QueryPerformanceFrequency(&Freq);
    QueryPerformanceCounter(&T0);
    Eof = 0;
    Active = 1;
    for (i = 0; i < POOL; i++) {
        Pool[i].used = 0;
    }
    fprintf(stderr, "[str] %s from sector %u\n", path, first);
}

unsigned Strmovie_FrameBytes(const void *addr)
{
    int i;

    for (i = 0; i < POOL; i++) {
        if (addr == (const void *)Pool[i].data) {
            return Pool[i].bytes;
        }
    }
    return 0;
}

/* Reads sectors until one frame is complete. Returns the pool entry, or NULL at the end of the file. */
static Frame *ReadFrame(void)
{
    static unsigned char sec[SECTOR_RAW];
    int i;

    if (Building == NULL) {
        Frame *best = &Pool[0];
        unsigned long long oldest = ~0ull;

        for (i = 0; i < POOL; i++) {   /* a free entry, else the oldest */
            if (!Pool[i].used) {
                best = &Pool[i];
                break;
            }
            if (Stamps[i] < oldest) {
                oldest = Stamps[i];
                best = &Pool[i];
            }
        }
        Stamps[best - Pool] = ++Stamp;
        Building = best;
        Building->bytes = 0;
        Have = 0;
    }
    while (Sector < SectorCount) {
        unsigned num;
        unsigned count;
        unsigned frame;

        if (fread(sec, 1, SECTOR_RAW, Fp) != SECTOR_RAW) {
            break;
        }
        Sector++;
        if ((sec[18] & 4) || sec[24] != 0x60 || sec[25] != 0x01 || sec[26] != 0x01 || sec[27] != 0x80) {
            continue;   /* audio or something else */
        }
        num = sec[28] | (sec[29] << 8);
        count = sec[30] | (sec[31] << 8);
        frame = sec[32] | (sec[33] << 8) | (sec[34] << 16) | ((unsigned)sec[35] << 24);
        if (count == 0 || count > MAX_CHUNKS || num >= count) {
            continue;
        }
        if (Have && frame != CurFrame) {   /* the frame was cut short: start over with the new one */
            Have = 0;
        }
        if (!Have) {
            Have = 1;
            CurFrame = frame;
            ChunksDone = 0;
            ChunksTotal = count;
        }
        if (num == 0) {
            memcpy(Building->hdr, sec + 24, HEADER);
        }
        memcpy(Building->data + num * PAYLOAD, sec + 24 + HEADER, PAYLOAD);
        if (++ChunksDone == ChunksTotal) {
            Frame *r = Building;

            r->bytes = ChunksTotal * PAYLOAD;
            r->used = 1;
            Building = NULL;
            return r;
        }
    }
    return NULL;
}

/* Returns 0 when a frame is available: *addr = frame data, *header = the 32 byte header of its first sector. */
int StGetNext(unsigned **addr, unsigned **header)
{
    static Frame Dummy;
    Frame *f;

    if (!Active) {
        return 1;
    }
    if (Eof) {
        f = NULL;
    } else {
        f = ReadFrame();
        if (f == NULL) {
            Eof = 1;
        }
    }
    if (f == NULL) {
        memset(&Dummy, 0, sizeof(Dummy));
        Dummy.hdr[8] = Dummy.hdr[9] = Dummy.hdr[10] = Dummy.hdr[11] = 0xFF;   /* frame number 0xFFFFFFFF */
        *addr = (unsigned *)Dummy.data;
        *header = (unsigned *)Dummy.hdr;
        return 0;
    }
    {   /* wait until the drive would have delivered the last sector of the frame */
        double due = (double)(Sector - StartSector) / SECTORS_PER_SEC;

        while (Now() < due) {
            Plat_CdTick();
            Sleep(2);
        }
    }
    {   /* diagnostics: a frame number that does not follow the previous one (the game aborts on that) */
        static unsigned prev;
        unsigned fr = f->hdr[8] | (f->hdr[9] << 8) | (f->hdr[10] << 16) | ((unsigned)f->hdr[11] << 24);

        if (fr != prev + 1) {
            fprintf(stderr, "[str] frame %u after %u (sector %u, %u bytes)\n", fr, prev, Sector, f->bytes);
        }
        prev = fr;
    }
    *addr = (unsigned *)f->data;
    *header = (unsigned *)f->hdr;
    return 0;
}

void StFreeRing(unsigned *addr)
{
    int i;

    for (i = 0; i < POOL; i++) {
        if ((void *)addr == (void *)Pool[i].data) {
            Pool[i].used = 0;
        }
    }
}

void StSetRing(void *ring, int size)
{
    (void)ring;
    (void)size;
}

void StSetStream(int is24, unsigned start, unsigned end, void *f1, void *f2)
{
    (void)is24; (void)start; (void)end; (void)f1; (void)f2;
}

void StUnSetRing(void)
{
    Strmovie_Stop();
}
