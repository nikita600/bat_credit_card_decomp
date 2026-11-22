/* PC backend: the sound processor. 512 KB of SPU RAM, 24 ADPCM voices with the hardware ADSR envelope, a simple reverb send
 * is accepted but not mixed, and an SDL2 audio device at 44100 Hz that mixes the voices and one CD audio source (CDDA / XA,
 * fed by platform/pc/src/io/cd.c through Plat_CdAudioSetSource). The game calls the PsyQ Spu* functions from the main thread, the
 * mixer runs in the SDL audio thread: every entry point locks the device. No game headers (SDL and the game headers do not mix);
 * the PsyQ attribute structs are redeclared here with the same layout (include/game.h: SpuVoiceAttr, SpuCommonAttr). */
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "types.h"

#define SPU_RAM_SIZE 0x80000
#define VOICES       24
#define RATE         44100

/* SpuVoiceAttr.mask bits */
#define M_VOLL   0x1
#define M_VOLR   0x2
#define M_PITCH  0x10
#define M_WDSA   0x80
#define M_AMODE  0x100
#define M_SMODE  0x200
#define M_RMODE  0x400
#define M_AR     0x800
#define M_DR     0x1000
#define M_SR     0x2000
#define M_RR     0x4000
#define M_SL     0x8000
#define M_LSAX   0x10000

/* ---- SPU memory allocator (first fit over a table of blocks) ---- */
#define MAX_BLOCKS 256

typedef struct {
    s16 left;
    s16 right;
} Vol;

typedef struct {
    u32 voice;
    u32 mask;
    Vol volume;
    Vol volmode;
    Vol volumex;
    u16 pitch;
    u16 note;
    u16 sampleNote;
    s16 envx;
    u32 addr;
    u32 loopAddr;
    s32 aMode;
    s32 sMode;
    s32 rMode;
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
} VoiceAttr;

typedef struct {
    u32 mask;
    Vol mvol;
    s32 mvolmode;
    Vol mvolx;
    struct {
        Vol volume;
        s32 reverb;
        s32 mix;
    } cd;
    struct {
        Vol volume;
        s32 reverb;
        s32 mix;
    } ext;
} CommonAttr;

enum { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };

typedef struct {
    int keyed;        /* key on (until key off) */
    int started;      /* at least one sample was produced since the key on */
    int phase;
    int level;        /* envelope 0 .. 0x7FFF */
    int envCount;     /* samples until the next envelope step */
    /* -0x4000 .. 0x3FFF */
    int volL;
    int volR;
    int pitch;        /* 0x1000 = 44100 Hz */
    /* byte addresses in SPU RAM */
    u32 start;
    u32 loop;
    u32 cur;          /* address of the current ADPCM block */
    int pos;          /* position inside the block, 0..27, in 1/0x1000 units: fractional part below */
    u32 frac;
    int old1;
    int old2;
    s16 buf[28 + 3];  /* three samples of the previous block for the interpolation, then the decoded block */
    int decoded;      /* the block in buf is valid */
    int ended;
    /* ADSR parameters (hardware form) */
    int aExp;
    int aShift;
    int aStep;
    int dShift;
    int sLevel;
    int sExp;
    int sDec;
    int sShift;
    int sStep;
    int rExp;
    int rShift;
} Voice;

static u8 Ram[SPU_RAM_SIZE];
static Voice V[VOICES];
static SDL_AudioDeviceID Dev;
static int Inited;
static u32 XferAddr;
static int MasterL = 0x3FFF;
static int MasterR = 0x3FFF;
static int CdVolL;
static int CdVolR;
static int CdMix = 1;
static int Muted;
static int (*CdPull)(s16 *buf, int frames);   /* fills `frames` stereo frames, returns how many it made */

/* ---- ADSR ---- */
static void EnvStepInit(Voice *v, int shift, int step, int dec, int exp, int *wait, int *delta)
{
    int w;
    int d;

    d = dec ? (-8 + step) : (7 - step);
    if (dec) {
        d = -8 + step;
    }
    w = 1 << (shift > 11 ? shift - 11 : 0);
    d = d << (shift < 11 ? 11 - shift : 0);
    if (exp) {
        if (dec) {
            d = d * v->level / 0x8000;
        } else if (v->level > 0x6000) {
            w *= 4;
        }
    }
    *wait = w;
    *delta = d;
}

static void EnvTick(Voice *v)
{
    int wait = 1;
    int delta = 0;
    int shift = 0;
    int step = 0;
    int dec = 0;
    int exp = 0;
    int target = -1;

    switch (v->phase) {
    case ENV_ATTACK:
        shift = v->aShift; step = v->aStep; dec = 0; exp = v->aExp;
        break;
    case ENV_DECAY:
        shift = v->dShift; step = 0; dec = 1; exp = 1; target = v->sLevel;
        break;
    case ENV_SUSTAIN:
        shift = v->sShift; step = v->sStep; dec = v->sDec; exp = v->sExp;
        break;
    case ENV_RELEASE:
        shift = v->rShift; step = 0; dec = 1; exp = v->rExp;
        break;
    default:
        return;
    }
    EnvStepInit(v, shift, step, dec, exp, &wait, &delta);
    v->envCount = wait;
    v->level += delta;
    if (v->level > 0x7FFF) {
        v->level = 0x7FFF;
    }
    if (v->level < 0) {
        v->level = 0;
    }
    if (v->phase == ENV_ATTACK && v->level >= 0x7FFF) {
        v->phase = ENV_DECAY;
    } else if (v->phase == ENV_DECAY && v->level <= target) {
        v->phase = ENV_SUSTAIN;
    } else if (v->phase == ENV_RELEASE && v->level == 0) {
        v->phase = ENV_OFF;
    } else if (v->phase == ENV_SUSTAIN && dec && v->level == 0) {
        /* the envelope reached 0 with the key still on: status "on, envelope off" */
    }
}

/* ---- ADPCM ---- */
static const int F0[5] = { 0, 60, 115, 98, 122 };
static const int F1[5] = { 0, 0, -52, -55, -60 };

static void DecodeBlock(Voice *v)
{
    const u8 *b = &Ram[v->cur & (SPU_RAM_SIZE - 1) & ~15u];
    int shift = b[0] & 15;
    int filter = (b[0] >> 4) & 7;
    int i;
    int flags = b[1];

    if (filter > 4) {
        filter = 4;
    }
    if (shift > 12) {
        shift = 9;
    }
    v->buf[0] = v->buf[28];
    v->buf[1] = v->buf[29];
    v->buf[2] = v->buf[30];
    if (flags & 4) {
        v->loop = v->cur;
    }
    for (i = 0; i < 28; i++) {
        int n = (b[2 + i / 2] >> ((i & 1) * 4)) & 15;
        int s = (n << 12);
        int out;

        if (s & 0x8000) {
            s |= ~0xFFFF;
        }
        s >>= shift;
        out = s + ((v->old1 * F0[filter] + v->old2 * F1[filter] + 32) >> 6);
        if (out > 32767) {
            out = 32767;
        } else if (out < -32768) {
            out = -32768;
        }
        v->old2 = v->old1;
        v->old1 = out;
        v->buf[3 + i] = (s16)out;
    }
    v->decoded = 1;
}

/* Called when the position moved past the 28 samples of the block. */
static void NextBlock(Voice *v)
{
    const u8 *b = &Ram[v->cur & (SPU_RAM_SIZE - 1) & ~15u];
    int flags = b[1];

    if (flags & 1) {
        if (flags & 2) {
            v->cur = v->loop;
        } else {
            v->ended = 1;
            v->level = 0;
            v->phase = ENV_OFF;
            return;
        }
    } else {
        v->cur += 16;
    }
    DecodeBlock(v);
}

static int VoiceSample(Voice *v)
{
    int a;
    int b;
    int s;

    if (!v->decoded) {
        DecodeBlock(v);
    }
    /* linear interpolation between the samples at pos and pos + 1 (the history lives in buf[0..2]) */
    a = v->buf[3 + v->pos];
    if (v->pos + 1 < 28) {
        b = v->buf[3 + v->pos + 1];
    } else {
        b = a;
    }
    s = a + (int)(((long long)(b - a) * (int)(v->frac & 0xFFF)) >> 12);
    v->frac += (u32)v->pitch;
    while (v->frac >= 0x1000 && !v->ended) {
        v->frac -= 0x1000;
        if (++v->pos >= 28) {
            v->pos = 0;
            NextBlock(v);
        }
    }
    return s;
}

static void KeyOn(int i)
{
    Voice *v = &V[i];

    v->keyed = 1;
    v->started = 0;
    v->ended = 0;
    v->phase = ENV_ATTACK;
    v->level = 0;
    v->envCount = 1;
    v->cur = v->start;
    v->loop = v->start;
    v->pos = 0;
    v->frac = 0;
    v->old1 = v->old2 = 0;
    v->decoded = 0;
    memset(v->buf, 0, sizeof(v->buf));
}

static void KeyOff(int i)
{
    Voice *v = &V[i];

    v->keyed = 0;
    if (v->phase != ENV_OFF) {
        v->phase = ENV_RELEASE;
        v->envCount = 1;
    }
}

/* ---- mixer ---- */
static FILE *WavFile;
static u32 WavFrames;
static void Mix(void *user, Uint8 *stream, int len)
{
    s16 *out = (s16 *)stream;
    int frames = len / 4;
    int i;
    int n;
    static s16 cd[4096 * 2];

    (void)user;
    memset(stream, 0, (size_t)len);
    if (Muted) {
        return;
    }
    if (frames > 4096) {
        frames = 4096;
    }
    n = 0;
    if (CdPull != NULL) {
        n = CdPull(cd, frames);
    }
    for (i = 0; i < frames; i++) {
        int l = 0;
        int r = 0;
        int k;

        for (k = 0; k < VOICES; k++) {
            Voice *v = &V[k];
            int s;

            if (v->phase == ENV_OFF) {
                continue;
            }
            s = VoiceSample(v);
            s = (s * v->level) >> 15;
            l += (s * v->volL) >> 14;
            r += (s * v->volR) >> 14;
            v->started = 1;
            if (--v->envCount <= 0) {
                EnvTick(v);
            }
        }
        if (i < n) {
            l += (cd[i * 2] * CdVolL) >> 15;
            r += (cd[i * 2 + 1] * CdVolR) >> 15;
        }
        l = (l * MasterL) >> 14;
        r = (r * MasterR) >> 14;
        out[i * 2] = (s16)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
        out[i * 2 + 1] = (s16)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
    }
    if (WavFile != NULL) {
        fwrite(out, 4, (size_t)frames, WavFile);
        WavFrames += (u32)frames;
    }
}

/* Debug aid: BATMAN_WAV=file writes the mix as raw 44100 Hz stereo s16 (little endian) PCM; the header is patched at exit. */
static void WavClose(void)
{
    if (WavFile != NULL) {
        u32 data = WavFrames * 4;
        u32 v;
        fseek(WavFile, 0, SEEK_SET);
        fwrite("RIFF", 1, 4, WavFile); v = 36 + data; fwrite(&v, 4, 1, WavFile);
        fwrite("WAVEfmt ", 1, 8, WavFile); v = 16; fwrite(&v, 4, 1, WavFile);
        { u16 h[2] = { 1, 2 }; fwrite(h, 2, 2, WavFile); }
        v = RATE; fwrite(&v, 4, 1, WavFile); v = RATE * 4; fwrite(&v, 4, 1, WavFile);
        { u16 h[2] = { 4, 16 }; fwrite(h, 2, 2, WavFile); }
        fwrite("data", 1, 4, WavFile); fwrite(&data, 4, 1, WavFile);
        fclose(WavFile);
        WavFile = NULL;
    }
}

static void Lock(void)
{
    if (Dev) {
        SDL_LockAudioDevice(Dev);
    }
}

static void Unlock(void)
{
    if (Dev) {
        SDL_UnlockAudioDevice(Dev);
    }
}

/* Called by platform/pc/src/io/cd.c: the CD audio source (NULL = none). */
void Plat_CdAudioSetSource(int (*pull)(s16 *buf, int frames))
{
    Lock();
    CdPull = pull;
    Unlock();
}

/* ---- PsyQ API ---- */
void SpuInit(void)
{
    SDL_AudioSpec want;
    SDL_AudioSpec have;

    if (Inited) {
        return;
    }
    Inited = 1;
    memset(Ram, 0, sizeof(Ram));
    memset(V, 0, sizeof(V));
    if (getenv("BATMAN_NOSOUND") != NULL) {
        return;
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "[spu] SDL audio init failed: %s\n", SDL_GetError());
        return;
    }
    memset(&want, 0, sizeof(want));
    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    want.callback = Mix;
    Dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (Dev == 0) {
        fprintf(stderr, "[spu] cannot open the audio device: %s\n", SDL_GetError());
        return;
    }
    if (getenv("BATMAN_WAV") != NULL) {
        char hdr[44] = { 0 };

        WavFile = fopen(getenv("BATMAN_WAV"), "wb");
        if (WavFile != NULL) {
            fwrite(hdr, 1, sizeof(hdr), WavFile);
            atexit(WavClose);
        }
    }
    SDL_PauseAudioDevice(Dev, 0);
}

void SpuStart(void)
{
    SpuInit();
}

static struct {
    u32 addr;
    u32 size;
    int used;
} Blocks[MAX_BLOCKS];
static int BlockCount;
static u32 MemEnd = SPU_RAM_SIZE;

void SpuInitMalloc(s32 num, char *top)
{
    (void)num;
    (void)top;
    BlockCount = 1;
    Blocks[0].addr = 0x1000;
    Blocks[0].size = MemEnd - 0x1000;
    Blocks[0].used = 0;
}

s32 SpuMalloc(s32 size)
{
    int i;
    int j;
    u32 sz = ((u32)size + 63) & ~63u;

    if (BlockCount == 0) {
        SpuInitMalloc(1, NULL);
    }
    if (size <= 0) {
        return -1;
    }
    for (i = 0; i < BlockCount; i++) {
        if (!Blocks[i].used && Blocks[i].size >= sz) {
            if (Blocks[i].size > sz && BlockCount < MAX_BLOCKS) {
                for (j = BlockCount; j > i + 1; j--) {
                    Blocks[j] = Blocks[j - 1];
                }
                Blocks[i + 1].addr = Blocks[i].addr + sz;
                Blocks[i + 1].size = Blocks[i].size - sz;
                Blocks[i + 1].used = 0;
                Blocks[i].size = sz;
                BlockCount++;
            }
            Blocks[i].used = 1;
            return (s32)Blocks[i].addr;
        }
    }
    return -1;
}

s32 SpuFree(u32 addr)
{
    int i;

    for (i = 0; i < BlockCount; i++) {
        if (Blocks[i].used && Blocks[i].addr == addr) {
            Blocks[i].used = 0;
            /* merge with free neighbours */
            if (i + 1 < BlockCount && !Blocks[i + 1].used) {
                Blocks[i].size += Blocks[i + 1].size;
                memmove(&Blocks[i + 1], &Blocks[i + 2], (size_t)(BlockCount - i - 2) * sizeof(Blocks[0]));
                BlockCount--;
            }
            if (i > 0 && !Blocks[i - 1].used) {
                Blocks[i - 1].size += Blocks[i].size;
                memmove(&Blocks[i], &Blocks[i + 1], (size_t)(BlockCount - i - 1) * sizeof(Blocks[0]));
                BlockCount--;
            }
            return 0;
        }
    }
    return -1;
}

/* ---- transfers ---- */
void SpuSetTransferMode(s32 mode)
{
    (void)mode;
}

u32 SpuSetTransferStartAddr(u32 addr)
{
    XferAddr = addr;
    return addr;
}

u32 SpuWrite(u8 *data, u32 size)
{
    Lock();
    if (XferAddr < SPU_RAM_SIZE) {
        if (size > SPU_RAM_SIZE - XferAddr) {
            size = SPU_RAM_SIZE - XferAddr;
        }
        memcpy(&Ram[XferAddr], data, size);
        XferAddr += size;
    }
    Unlock();
    return size;
}

s32 SpuIsTransferCompleted(s32 mode)
{
    (void)mode;
    return 1;
}

/* ---- reverb: accepted, not mixed ---- */
static int ReverbOn;

s32 SpuSetReverb(s32 on)
{
    ReverbOn = on;
    return on;
}

s32 SpuReserveReverbWorkArea(s32 on)
{
    return on;
}

void SpuClearReverbWorkArea(s32 mode)
{
    (void)mode;
}

void SpuSetReverbModeParam(void *attr)
{
    (void)attr;
}

void SpuSetReverbVoice(s32 onOff, u32 mask)
{
    (void)onOff;
    (void)mask;
}

/* ---- common attributes ---- */
void SpuSetCommonAttr(CommonAttr *a)
{
    Lock();
    if (a->mask & 0x1) {
        MasterL = a->mvol.left;
    }
    if (a->mask & 0x2) {
        MasterR = a->mvol.right;
    }
    if (a->mask & 0x40) {
        CdVolL = a->cd.volume.left;
    }
    if (a->mask & 0x80) {
        CdVolR = a->cd.volume.right;
    }
    if (a->mask & 0x200) {
        CdMix = a->cd.mix;
    }
    Unlock();
}

/* ---- voices ---- */
static int SetVol(int v)
{
    /* direct mode: 15 bit signed value (bit 15 = sweep mode, not supported) */
    if (v & 0x8000) {
        v = v & 0x7FFF;
        if (v & 0x4000) {
            v |= ~0x7FFF;
        }
        return v;
    }
    return v;
}

static void ApplyAdsr(Voice *v, const VoiceAttr *a)
{
    if (a->mask & M_AMODE) {
        v->aExp = a->aMode >= 5;
    }
    if (a->mask & M_AR) {
        v->aShift = (a->ar >> 2) & 31;
        v->aStep = a->ar & 3;
    }
    if (a->mask & M_DR) {
        v->dShift = a->dr & 15;
    }
    if (a->mask & M_SL) {
        v->sLevel = ((a->sl & 15) + 1) * 0x800;
    }
    if (a->mask & M_SMODE) {
        v->sExp = a->sMode >= 5;
        v->sDec = (a->sMode >= 3 && a->sMode <= 4) || a->sMode >= 7;
    }
    if (a->mask & M_SR) {
        v->sShift = (a->sr >> 2) & 31;
        v->sStep = a->sr & 3;
    }
    if (a->mask & M_RMODE) {
        v->rExp = a->rMode >= 5;
    }
    if (a->mask & M_RR) {
        v->rShift = a->rr & 31;
    }
}

static void ApplyVoice(const VoiceAttr *a)
{
    int i;

    for (i = 0; i < VOICES; i++) {
        Voice *v = &V[i];

        if (!(a->voice & (1u << i))) {
            continue;
        }
        if (a->mask & M_VOLL) {
            v->volL = SetVol(a->volume.left);
        }
        if (a->mask & M_VOLR) {
            v->volR = SetVol(a->volume.right);
        }
        if (a->mask & M_PITCH) {
            v->pitch = a->pitch > 0x3FFF ? 0x3FFF : a->pitch;
        }
        if (a->mask & M_WDSA) {
            v->start = a->addr & (SPU_RAM_SIZE - 1);
        }
        if (a->mask & M_LSAX) {
            v->loop = a->loopAddr & (SPU_RAM_SIZE - 1);
        }
        ApplyAdsr(v, a);
    }
}

void SpuSetVoiceAttr(VoiceAttr *a)
{
    Lock();
    ApplyVoice(a);
    Unlock();
}

void SpuSetKey(s32 onOff, u32 mask)
{
    int i;

    Lock();
    for (i = 0; i < VOICES; i++) {
        if (mask & (1u << i)) {
            if (onOff) {
                KeyOn(i);
            } else {
                KeyOff(i);
            }
        }
    }
    Unlock();
}

void SpuSetKeyOnWithAttr(VoiceAttr *a)
{
    int i;

    Lock();
    ApplyVoice(a);
    for (i = 0; i < VOICES; i++) {
        if (a->voice & (1u << i)) {
            KeyOn(i);
        }
    }
    Unlock();
}

void SpuSetVoiceVolume(int voice, s16 left, s16 right)
{
    if (voice < 0 || voice >= VOICES) {
        return;
    }
    Lock();
    V[voice].volL = SetVol(left);
    V[voice].volR = SetVol(right);
    Unlock();
}

/* 0 = off, 1 = on, 2 = key on but the envelope is 0 (ended), 3 = key off, envelope still running (release). */
s32 SpuGetKeyStatus(u32 mask)
{
    int i;
    int st = 0;

    for (i = 0; i < VOICES; i++) {
        if (mask & (1u << i)) {
            Voice *v = &V[i];

            Lock();
            if (v->keyed) {
                st = (v->started && v->level == 0 && v->phase != ENV_ATTACK) ? 2 : 1;
            } else {
                st = v->phase != ENV_OFF ? 3 : 0;
            }
            Unlock();
            break;
        }
    }
    return st;
}
