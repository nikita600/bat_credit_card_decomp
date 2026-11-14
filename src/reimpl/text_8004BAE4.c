/* cflags: -fno-inline -fno-ipa-pure-const -fno-strict-aliasing */
/* Unattributed code 0x8004BAE4-0x8004C5A0 (segment text_8004BAE4): helpers of the movie player in core_movie.c:
 * the MDEC output callback, setup and teardown of the playback state, CD start, stream frame check and the
 * wrapper that plays a movie by file id.
 * Reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

#define MOVIE_READY (*(volatile u16 *)&D_80083058.ready)   /* written by the decoder callback */

/* MDEC output callback: uploads the slice that has just been decoded to VRAM and moves to the next one. While
 * slices remain in the current column the decoder is started again for the next slice, otherwise the column is
 * marked ready. */
// 0x8004BAE4
void func_8004BAE4(void)
{
    if (D_80083028.depth != 0 && StCdIntrFlag[0] != 0) {
        StCdInterrupt();
        StCdIntrFlag[0] = 0;
    }

    LoadImage(&D_80083028.cur, (void *)D_80083058.outBuf[D_80083058.outIdx]);
    D_80083058.outIdx ^= 1;
    D_80083028.cur.x += D_80083028.cur.w;

    if ((s16)D_80083028.cur.x <
        D_80083028.dest[D_80083058.shown].x + D_80083028.dest[D_80083058.shown].w) {
        DecDCTout((void *)D_80083058.outBuf[D_80083058.outIdx], func_8004C3DC());
    } else {
        MOVIE_READY = 1;
    }
}

/* Stops the stream and the CD, removes the decoder callback and (24 bit movies) blacks out both pictures. */
// 0x8004BFF8
void func_8004BFF8(Rect *a, Rect *b)
{
    StUnSetRing();
    CdControlB(9, 0, 0);
    DecDCToutCallback(0);
    if (D_80083028.depth != 0) {
        func_8004C064(a, b);
    }
}

/* Clears the frame buffer areas at `a` and `b` (the width is converted to VRAM units, 240 lines). */
// 0x8004C064
void func_8004C064(Rect *a, Rect *b)
{
    Rect r;

    r.x = a->x;
    r.y = a->y;
    r.w = func_8004C44C(D_80083028.width);
    r.h = 240;
    ClearImage(&r, 0, 0, 0);

    r.x = b->x;
    r.y = b->y;
    r.w = func_8004C44C(D_80083028.width);
    r.h = 240;
    ClearImage(&r, 0, 0, 0);
}

/* Starts reading the movie at `file`: seek (5 tries), then CdRead2 (6 attempts of the whole sequence).
 * Returns 1 when the read has started, 0 when it did not. */
// 0x8004C114
s16 func_8004C114(void *file)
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

/* Fetches the next frame of the stream (tries 0x7FFFFF times). The header is checked against the movie
 * description (frame number range and size); a bad one raises the abort flag. Returns the frame data, or 0 when
 * none arrived. */
// 0x8004C1C8
u32 *func_8004C1C8(void)
{
    u32 *out[2];                 /* stream data, header (kept together: both addresses are passed on) */
    u32 *data;
    u32 *header;
    u32 tries = 0x800000;

    do {
        if (StGetNext(&out[0], &out[1]) == 0) {
            data = out[0];
            header = out[1];
            D_80083028.frame++;
            if (header[2] > D_80083028.lastFrame || header[2] < D_80083028.frame ||
                *(u16 *)((u8 *)header + 0x10) != D_80083028.frameW ||
                *(u16 *)((u8 *)header + 0x12) != D_80083028.frameH) {
                D_80083058.abort = 1;
            }
            return data;
        }
    } while (--tries != 0);
    return 0;
}

/* Decodes the bitstream of a stream frame into the next input buffer and releases the frame. */
// 0x8004C2B0
void func_8004C2B0(u32 *stream)
{
    if (stream) {
        D_80083058.inIdx ^= 1;
        DecDCTvlc2(stream, (u32 *)D_80083058.inBuf[D_80083058.inIdx], D_80069F4C);
        StFreeRing(stream);
    }
}

/* Waits (bounded) for the decoder callback to finish the picture, then flips to the other destination area. */
// 0x8004C320
void func_8004C320(void)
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
    D_80083058.shown ^= 1;
    D_80083028.cur.x = D_80083028.dest[D_80083058.shown].x;
    D_80083028.cur.y = D_80083028.dest[D_80083058.shown].y;
}

/* Size in bytes of one decoder output slice: (height / 16 rounded up) * 16 lines of 16 pixels, 3 bytes per pixel
 * for 24 bit pictures, otherwise 2. */
// 0x8004C3DC
u32 func_8004C3DC(void)
{
    int blocks = ((int)D_80083028.frameH - 1) / 16 + 1;

    if (D_80083028.depth) {
        return blocks * 192;
    }
    return blocks * 128;
}

/* Converts a width from pixels to VRAM units: 24 bit pixels take 1.5 units. */
// 0x8004C44C
u32 func_8004C44C(u32 w)
{
    w = (u16)w;
    if (D_80083028.depth == 0) {
        return w;
    }
    return (u16)((w * 3) >> 1);
}

/* Plays movie `movie` whose file name is built from its id (D_80061CB0): `a` and `b` default to the two draw
 * buffers. The call is bracketed by func_8004F854 / func_8004F86C and only made when func_8004FC48 allows it. */
// 0x8004C4C8
void func_8004C4C8(MovieCb abortCb, MovieDesc *movie, Rect *a, Rect *b, int timeout)
{
    char name[0x80];
    u16 token;

    if (a == 0) {
        a = D_800720E8;
    }
    if (b == 0) {
        b = D_800721A0;
    }

    sprintf(name, D_80069F50, D_80061CB0[movie->fileId].id);
    token = func_8004F854();
    movie->path = name;
    if ((u16)func_8004FC48()) {
        func_8004B7B4(movie, abortCb, a, b, timeout);
    }
    func_8004F86C(token);
}

/* Sets up the playback state from the movie description: copies the parameters, display environments for both
 * buffers, the slice destinations, the VLC/decoder buffers and the CD stream, then starts the music volume
 * fade. */
// 0x8004BC24
void func_8004BC24(MovieDesc *movie, Rect *a, Rect *b)
{
    u32 bufSize;
    u32 outSize;
    s16 width = movie->width;

    D_80083028.depth = movie->depth;
    D_80083028.width = movie->width;
    D_80083028.areaW = movie->areaW;
    D_80083028.offsetY = movie->offsetY;
    D_80083028.frameW = movie->frameW;
    D_80083028.frameH = movie->frameH;
    D_80083028.lastFrame = movie->lastFrame;
    D_80083038[0] = movie->stopCode;
    D_80083028.frame = 0;
    D_80083058.abort = 0;
    D_80083058.ready = 0;
    D_80083058.shown = 0;
    D_80083058.inIdx = 0;
    D_80083058.outIdx = 0;

    SetDefDispEnv(D_80083058.disp[0], a->x, a->y, width, 240);
    SetDefDispEnv(D_80083058.disp[1], b->x, b->y, width, 240);

    /* screen rectangles (offset 8 in a DISPENV): 0, 0, 0, 240 */
    *(s16 *)(D_80083058.disp[0] + 8) = 0;
    *(s16 *)(D_80083058.disp[0] + 10) = 0;
    *(s16 *)(D_80083058.disp[0] + 12) = 0;
    *(s16 *)(D_80083058.disp[0] + 14) = 240;
    *(s16 *)(D_80083058.disp[1] + 8) = 0;
    *(s16 *)(D_80083058.disp[1] + 10) = 0;
    *(s16 *)(D_80083058.disp[1] + 12) = 0;
    *(s16 *)(D_80083058.disp[1] + 14) = 240;

    /* isrgb24 */
    D_80083058.disp[1][0x11] = (movie->depth == 1);
    D_80083058.disp[0][0x11] = (movie->depth == 1);

    if (movie->clearBars != 0 || D_80083028.depth != 0) {
        func_8004C064(a, b);
    }
    VSync(0);
    PutDispEnv(D_80083058.disp[D_80083058.shown]);

    D_80083028.dest[1].x = a->x + func_8004C44C(movie->areaW);
    D_80083028.dest[1].y = a->y + movie->offsetY;
    D_80083028.dest[1].w = func_8004C44C(movie->frameW);
    D_80083028.dest[1].h = movie->frameH;
    D_80083028.dest[0].x = b->x + func_8004C44C(movie->areaW);
    D_80083028.dest[0].y = b->y + movie->offsetY;
    D_80083028.dest[0].w = func_8004C44C(movie->frameW);
    D_80083028.dest[0].h = movie->frameH;

    D_80083028.cur = D_80083028.dest[D_80083058.shown];
    D_80083028.cur.w = func_8004C44C(16);

    bufSize = movie->inSize ? movie->inSize : 0x20400;
    D_80083058.inBuf[0] = (u32)func_8004C4A8(bufSize);
    D_80083058.inBuf[1] = (u32)func_8004C4A8(bufSize);

    if (D_80083028.depth) {
        outSize = (s16)movie->frameH * 3 * 16;
    } else {
        outSize = (s16)movie->frameH * 32;
    }
    D_80083058.outBuf[0] = (u32)func_8004C4A8(outSize);
    D_80083058.outBuf[1] = (u32)func_8004C4A8(outSize);

    DecDCTReset(0);
    DecDCTvlcSize2(0);
    DecDCToutCallback(func_8004BAE4);
    StSetRing(func_8004C4A8(0x20000), 0x40);
    StSetStream((s16)D_80083028.depth, 0, -1, 0, 0);
    func_80042F38(func_80040160());
    func_80040130(0x1000);
}
