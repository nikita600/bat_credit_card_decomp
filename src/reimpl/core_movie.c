/* source/core/movie.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Plays a movie from the disc: loads the work buffer, finds the file, then feeds the MDEC decoder
 * frame by frame until the movie ends, the abort flag is set or `abortCb` asks to stop.
 * Returns 3 when the file could not be found or started, otherwise the stop code (1 = aborted from
 * outside, 0 = played to the end). `timeout` is the time (in VSync counts) after which `abortCb`
 * starts being asked. */
// 0x8004B7B4
s16 PlayMovie(MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout)
{
    u8 file[24];                 /* CdlFILE */
    s16 stop = 0;                /* code from the abort callback (sp+0x30 in the original) */
    s16 failures = 0;
    s16 result = 0;
    int start;
    u32 *frame;                  /* stream frame found by GetNextMovieFrame */

    start = VSync(-1);
    MovieWorkBuffer = AllocMemory(0x11000);
    if (MovieWorkBuffer == NULL) {
        CORE_FAIL(MovieSourceName, 0xFD);
    }
    DecDCTvlcBuild(MovieWorkBuffer);
    if (CdSearchFile(file, movie->path) == 0) {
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
            int count = GetDisplayDepthMode();             /* may switch the buffers: read the index afterwards */
            int size;

            DecDCTin((void *)CurrentMovieState.inBuf[CurrentMovieState.inIdx], (u16)count);
            size = GetMdecSliceSize();
            DecDCTout((void *)CurrentMovieState.outBuf[CurrentMovieState.outIdx], size);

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
