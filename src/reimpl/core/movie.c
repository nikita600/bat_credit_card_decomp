/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x8004B7B4-0x8004C5B0: hypothetical source file core/movie.c (anchored by an assert string; extent and name are ours) */

#include "game.h"
#include "reimpl_common.h"
#include "core/movie.h"
#include "core/cdaudio.h"
#include "core/fileiocd.h"
#include "core/memory.h"
#include "core/music_sm.h"
#include "core/debug.h"
#ifdef PLATFORM_PC
#include "plat_host.h"
#endif

#define MOVIE_READY (*(volatile u16 *)&CurrentMovieState.ready)   /* written by the decoder callback */

// 0x8004B7B4
/* Plays a movie from the disc: loads the work buffer, finds the file, then feeds the MDEC decoder
 * frame by frame until the movie ends, the abort flag is set, the PC player holds Tab or `abortCb` asks to stop.
 * Returns 3 when the file could not be found or started, otherwise the stop code (1 = aborted from
 * outside, 0 = played to the end). `timeout` is the time (in VSync counts) after which `abortCb`
 * starts being asked. */
#ifdef BAT_ORIGINAL_LAYOUT
s16 PlayMovie(const MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout)
#else
s16 PlayMovieFromPath(const MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout, const char *path)
#endif
{
    u8 file[24];                 /* CdlFILE */
    s16 stop = 0;                /* code from the abort callback (sp+0x30 in the original) */
    s16 failures = 0;
    s16 result = 0;
    int start;
    u32 *frame;                  /* stream frame found by GetNextMovieFrame */

    start = VSync(-1);
#ifdef PLATFORM_PC
    if (Plat_FastForwardHeld()) {
        return 1;
    }
#endif
    MovieWorkBuffer = AllocMemory(0x11000);
    if (MovieWorkBuffer == NULL) {
        CORE_FAIL(MovieSourceName, 0xFD);
    }
    DecDCTvlcBuild(MovieWorkBuffer);
#ifdef BAT_ORIGINAL_LAYOUT
    if (CdSearchFile(file, movie->path) == 0) {
#else
    if (CdSearchFile(file, path) == 0) {
#endif
        return 3;
    }
    SetupMoviePlayback(movie, a, b);

    if (StartMovieRead(file) == 0) {
        StopMoviePlayback(a, b);
        return 3;
    }
    /* wait for the first data, at most 5 tries */
    for (;;) {
        frame = GetNextMovieFrame();
        if (frame != 0) {
            break;
        }
        failures++;
        if (failures == 5) {
            StopMoviePlayback(a, b);
            return 3;
        }
    }

    DecodeMovieFrame(frame);
    failures = 0;
    if (CurrentMovieState.abort == 0) {
        for (;;) {
#ifdef PLATFORM_PC
            if (Plat_FastForwardHeld()) {
                result = 1;
                break;
            }
#endif
            int count = GetDisplayDepthMode();             /* may switch the buffers: read the index afterwards */
            int size;

            DecDCTin(CurrentMovieState.inBuf[CurrentMovieState.inIdx], (u16)count);
            size = GetMdecSliceSize();
            DecDCTout(CurrentMovieState.outBuf[CurrentMovieState.outIdx], size);

            frame = GetNextMovieFrame();
            if (frame == 0) {
                failures++;
                if (failures == 5) {
                    result = 3;
                }
            } else {
                failures = 0;
            }
            DecodeMovieFrame(frame);

            if ((s32)(timeout + start) < VSync(-1)) {
                if (stop == 0 && abortCb() != 0) {
                    stop = MovieStopCode[0];
                }
            }
            if (stop != 0) {
                result = ReturnTwoCallback(&stop);
            }
            WaitForMdecPicture();
            DrawSync(0);
            VSync(0);
            PutDispEnv(CurrentMovieState.disp[CurrentMovieState.shown]);

            if (CurrentMovieState.abort != 0 || result != 0) {
                break;
            }
        }
    }

    StopMoviePlayback(a, b);
    if (CurrentMovieState.abort != 0) {
        result = 1;
    }
    FreeMemory(MovieWorkBuffer);
    MovieWorkBuffer = NULL;
    return result;
}

// 0x8004BAE4
/* MDEC output callback: uploads the slice that has just been decoded to VRAM and moves to the next one. While
 * slices remain in the current column the decoder is started again for the next slice, otherwise the column is
 * marked ready. */
void MdecOutputCallback(void)
{
    if (MovieContext.depth != 0 && StCdIntrFlag[0] != 0) {
        StCdInterrupt();
        StCdIntrFlag[0] = 0;
    }

    LoadImage(&MovieContext.cur, CurrentMovieState.outBuf[CurrentMovieState.outIdx]);
    CurrentMovieState.outIdx ^= 1;
    MovieContext.cur.x += MovieContext.cur.w;

    if ((s16)MovieContext.cur.x <
        MovieContext.dest[CurrentMovieState.shown].x + MovieContext.dest[CurrentMovieState.shown].w) {
        DecDCTout(CurrentMovieState.outBuf[CurrentMovieState.outIdx], GetMdecSliceSize());
    } else {
        MOVIE_READY = 1;
    }
}

// 0x8004BC24
/* Sets up the playback state from the movie description: copies the parameters, display environments for both
 * buffers, the slice destinations, the VLC/decoder buffers and the CD stream, then starts the music volume
 * fade. */
void SetupMoviePlayback(const MovieDesc *movie, Rect *a, Rect *b)
{
    u32 bufSize;
    u32 outSize;
    s16 width = movie->width;

    MovieContext.depth = movie->depth;
    MovieContext.width = movie->width;
    MovieContext.areaW = movie->areaW;
    MovieContext.offsetY = movie->offsetY;
    MovieContext.frameW = movie->frameW;
    MovieContext.frameH = movie->frameH;
    MovieContext.lastFrame = movie->lastFrame;
    MovieStopCode[0] = movie->stopCode;
    MovieContext.frame = 0;
    CurrentMovieState.abort = 0;
    CurrentMovieState.ready = 0;
    CurrentMovieState.shown = 0;
    CurrentMovieState.inIdx = 0;
    CurrentMovieState.outIdx = 0;

    SetDefDispEnv(CurrentMovieState.disp[0], a->x, a->y, width, 240);
    SetDefDispEnv(CurrentMovieState.disp[1], b->x, b->y, width, 240);

    /* screen rectangles (offset 8 in a DISPENV): 0, 0, 0, 240 */
    *(s16 *)(CurrentMovieState.disp[0] + 8) = 0;
    *(s16 *)(CurrentMovieState.disp[0] + 10) = 0;
    *(s16 *)(CurrentMovieState.disp[0] + 12) = 0;
    *(s16 *)(CurrentMovieState.disp[0] + 14) = 240;
    *(s16 *)(CurrentMovieState.disp[1] + 8) = 0;
    *(s16 *)(CurrentMovieState.disp[1] + 10) = 0;
    *(s16 *)(CurrentMovieState.disp[1] + 12) = 0;
    *(s16 *)(CurrentMovieState.disp[1] + 14) = 240;

    /* isrgb24 */
    CurrentMovieState.disp[1][0x11] = (movie->depth == 1);
    CurrentMovieState.disp[0][0x11] = (movie->depth == 1);

    if (movie->clearBars != 0 || MovieContext.depth != 0) {
        ClearMovieBuffers(a, b);
    }
    VSync(0);
    PutDispEnv(CurrentMovieState.disp[CurrentMovieState.shown]);

    MovieContext.dest[1].x = a->x + PixelsToVramUnits(movie->areaW);
    MovieContext.dest[1].y = a->y + movie->offsetY;
    MovieContext.dest[1].w = PixelsToVramUnits(movie->frameW);
    MovieContext.dest[1].h = movie->frameH;
    MovieContext.dest[0].x = b->x + PixelsToVramUnits(movie->areaW);
    MovieContext.dest[0].y = b->y + movie->offsetY;
    MovieContext.dest[0].w = PixelsToVramUnits(movie->frameW);
    MovieContext.dest[0].h = movie->frameH;

    MovieContext.cur = MovieContext.dest[CurrentMovieState.shown];
    MovieContext.cur.w = PixelsToVramUnits(16);

    bufSize = movie->inSize ? movie->inSize : 0x20400;
    CurrentMovieState.inBuf[0] = AllocMemory2(bufSize);
    CurrentMovieState.inBuf[1] = AllocMemory2(bufSize);

    if (MovieContext.depth) {
        outSize = (s16)movie->frameH * 3 * 16;
    } else {
        outSize = (s16)movie->frameH * 32;
    }
    CurrentMovieState.outBuf[0] = AllocMemory2(outSize);
    CurrentMovieState.outBuf[1] = AllocMemory2(outSize);

    DecDCTReset(0);
    DecDCTvlcSize2(0);
    DecDCToutCallback(MdecOutputCallback);
    StSetRing(AllocMemory2(0x20000), 0x40);
    StSetStream((s16)MovieContext.depth, 0, -1, 0, 0);
    SetCdVolume(GetMasterVolumeSetting());
    SetSoundVolume(0x1000);
}

// 0x8004BFF8
/* Stops the stream and the CD, removes the decoder callback and (24 bit movies) blacks out both pictures. */
void StopMoviePlayback(Rect *a, Rect *b)
{
    StUnSetRing();
    CdControlB(9, 0, 0);
    DecDCToutCallback(0);
    if (MovieContext.depth != 0) {
        ClearMovieBuffers(a, b);
    }
}

// 0x8004C064
/* Clears the frame buffer areas at `a` and `b` (the width is converted to VRAM units, 240 lines). */
void ClearMovieBuffers(Rect *a, Rect *b)
{
    Rect r;

    r.x = a->x;
    r.y = a->y;
    r.w = PixelsToVramUnits(MovieContext.width);
    r.h = 240;
    ClearImage(&r, 0, 0, 0);

    r.x = b->x;
    r.y = b->y;
    r.w = PixelsToVramUnits(MovieContext.width);
    r.h = 240;
    ClearImage(&r, 0, 0, 0);
}

// 0x8004C114
/* Starts reading the movie at `file`: seek (5 tries), then CdRead2 (6 attempts of the whole sequence).
 * Returns 1 when the read has started, 0 when it did not. */
s16 StartMovieRead(void *file)
{
    s16 seekTries = 0;
    s16 readTries = 0;

    for (;;) {
        if (CdControl(0x15, file, 0) == 0) {
            seekTries++;
            if (seekTries == 5) {
                return 0;
            }
            continue;
        }
        readTries++;
        if (readTries == 6) {
            return 0;
        }
        seekTries = 0;
        if (CdRead2(0x1C0) != 0) {
            return 1;
        }
    }
}

// 0x8004C1C8
/* Fetches the next frame of the stream (tries 0x7FFFFF times). The header is checked against the movie
 * description (frame number range and size); a bad one raises the abort flag. Returns the frame data, or 0 when
 * none arrived. */
u32 *GetNextMovieFrame(void)
{
    u32 *out[2];                 /* stream data, header (kept together: both addresses are passed on) */
    u32 *data;
    u32 *header;
    u32 tries = 0x800000;

    do {
        if (StGetNext(&out[0], &out[1]) == 0) {
            data = out[0];
            header = out[1];
            MovieContext.frame++;
            if (header[2] > MovieContext.lastFrame || header[2] < MovieContext.frame ||
                *(u16 *)((u8 *)header + 0x10) != MovieContext.frameW ||
                *(u16 *)((u8 *)header + 0x12) != MovieContext.frameH) {
                CurrentMovieState.abort = 1;
            }
            return data;
        }
    } while (--tries != 0);
    return 0;
}

// 0x8004C2B0
/* Decodes the bitstream of a stream frame into the next input buffer and releases the frame. */
void DecodeMovieFrame(u32 *stream)
{
    if (stream) {
        CurrentMovieState.inIdx ^= 1;
        DecDCTvlc2(stream, CurrentMovieState.inBuf[CurrentMovieState.inIdx], MovieWorkBuffer);
        StFreeRing(stream);
    }
}

// 0x8004C320
/* Waits (bounded) for the decoder callback to finish the picture, then flips to the other destination area. */
void WaitForMdecPicture(void)
{
    u32 tries;

    if (MOVIE_READY == 0) {
        for (tries = 0x7FFFFF; tries != 0; tries--) {
            if (MOVIE_READY != 0) {
                break;
            }
        }
    }
    MOVIE_READY = 0;
    CurrentMovieState.shown ^= 1;
    MovieContext.cur.x = MovieContext.dest[CurrentMovieState.shown].x;
    MovieContext.cur.y = MovieContext.dest[CurrentMovieState.shown].y;
}

// 0x8004C3D4
int ReturnTwoCallback(s16 *flag)
{
    return 2;
}

// 0x8004C3DC
/* Size in bytes of one decoder output slice: (height / 16 rounded up) * 16 lines of 16 pixels, 3 bytes per pixel
 * for 24 bit pictures, otherwise 2. */
u32 GetMdecSliceSize(void)
{
    int blocks = ((int)MovieContext.frameH - 1) / 16 + 1;

    if (MovieContext.depth) {
        return blocks * 192;
    }
    return blocks * 128;
}

// 0x8004C44C
/* Converts a width from pixels to VRAM units: 24 bit pixels take 1.5 units. */
u32 PixelsToVramUnits(u32 w)
{
    w = (u16)w;
    if (MovieContext.depth == 0) {
        return w;
    }
    return (u16)((w * 3) >> 1);
}

// 0x8004C484
int GetDisplayDepthMode(void)
{
    return MovieContext.depth ? 3 : 2;
}

// 0x8004C4A8
void *AllocMemory2(u32 size)
{
    return AllocMemory(size);
}

// 0x8004C4C8
/* Plays movie `movie` whose file name is built from its id (AssetTable): `a` and `b` default to the two draw
 * buffers. The call is bracketed by NextMemorySerial / FreeAgedBlocks and only made when IsCdAvailable allows it. */
void PlayMovieFile(MovieCb abortCb, const MovieDesc *movie, Rect *a, Rect *b, int timeout)
{
    char name[0x80];
    u16 token;

    if (a == 0) {
        a = &DisplayBuffers[0].view;
    }
    if (b == 0) {
        b = &DisplayBuffers[1].view;
    }

    sprintf(name, MoviePathFormat, AssetTable[movie->fileId].id);
    token = NextMemorySerial();
#ifdef BAT_ORIGINAL_LAYOUT
    ((MovieDesc *)movie)->path = name;
#endif
    if ((u16)IsCdAvailable()) {
#ifdef BAT_ORIGINAL_LAYOUT
        PlayMovie(movie, abortCb, a, b, timeout);
#else
        PlayMovieFromPath(movie, abortCb, a, b, timeout, name);
#endif
    }
    FreeAgedBlocks(token);
}
