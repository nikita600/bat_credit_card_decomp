/* source/core/movie.c: reimplementation (behaviour-equivalent, not byte-matching). */
#include "game.h"

/* Plays a movie from the disc: loads the work buffer, finds the file, then feeds the MDEC decoder
 * frame by frame until the movie ends, the abort flag is set or `abortCb` asks to stop.
 * Returns 3 when the file could not be found or started, otherwise the stop code (1 = aborted from
 * outside, 0 = played to the end). `timeout` is the time (in VSync counts) after which `abortCb`
 * starts being asked. */
// 0x8004B7B4
s16 func_8004B7B4(MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout)
{
    u8 file[24];                 /* CdlFILE */
    s16 stop = 0;                /* code from the abort callback (sp+0x30 in the original) */
    s16 failures = 0;
    s16 result = 0;
    int start;
    u32 *frame;                  /* stream frame found by func_8004C1C8 */

    start = VSync(-1);
    D_80069F4C = Memory_Alloc(0x11000);
    if (D_80069F4C == NULL) {
        CORE_FAIL(D_80024A5C, 0xFD);
    }
    DecDCTvlcBuild(D_80069F4C);
    if (CdSearchFile(file, movie->path) == 0) {
        return 3;
    }
    func_8004BC24(movie, a, b);

    if (func_8004C114(file) == 0) {
        func_8004BFF8(a, b);
        return 3;
    }
    /* wait for the first data, at most 5 tries */
    for (;;) {
        frame = func_8004C1C8();
        if (frame != 0) {
            break;
        }
        failures++;
        if (failures == 5) {
            func_8004BFF8(a, b);
            return 3;
        }
    }

    func_8004C2B0(frame);
    failures = 0;
    if (D_80083058.abort == 0) {
        for (;;) {
            int count = func_8004C484();             /* may switch the buffers: read the index afterwards */
            int size;

            DecDCTin((void *)D_80083058.inBuf[D_80083058.inIdx], (u16)count);
            size = func_8004C3DC();
            DecDCTout((void *)D_80083058.outBuf[D_80083058.outIdx], size);

            frame = func_8004C1C8();
            if (frame == 0) {
                failures++;
                if (failures == 5) {
                    result = 3;
                }
            } else {
                failures = 0;
            }
            func_8004C2B0(frame);

            if ((s32)(timeout + start) < VSync(-1)) {
                if (stop == 0 && abortCb() != 0) {
                    stop = D_80083038[0];
                }
            }
            if (stop != 0) {
                result = func_8004C3D4(&stop);
            }
            func_8004C320();
            DrawSync(0);
            VSync(0);
            PutDispEnv(D_80083058.disp[D_80083058.shown]);

            if (D_80083058.abort != 0 || result != 0) {
                break;
            }
        }
    }

    func_8004BFF8(a, b);
    if (D_80083058.abort != 0) {
        result = 1;
    }
    Asset_Clean_Data(D_80069F4C);
    D_80069F4C = NULL;
    return result;
}
