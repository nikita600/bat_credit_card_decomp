/* Functions defined in src/reimpl/core/movie.c. */
#ifndef CORE_MOVIE_H
#define CORE_MOVIE_H

#include "game.h"

s16 PlayMovie(const MovieDesc *movie, MovieCb abortCb, Rect *a, Rect *b, int timeout, const char *path);
void MdecOutputCallback(void);
void SetupMoviePlayback(const MovieDesc *movie, Rect *a, Rect *b);
void StopMoviePlayback(Rect *a, Rect *b);
void ClearMovieBuffers(Rect *a, Rect *b);
s16 StartMovieRead(void *file);
u32 *GetNextMovieFrame(void);
void DecodeMovieFrame(u32 *stream);
void WaitForMdecPicture(void);
int ReturnTwoCallback(s16 *flag);
u32 GetMdecSliceSize(void);
u32 PixelsToVramUnits(u32 w);
int GetDisplayDepthMode(void);
void *AllocMemory2(u32 size);
void PlayMovieFile(MovieCb abortCb, const MovieDesc *movie, Rect *a, Rect *b, int timeout);
void PlayStandardMovie(const MovieDesc *movie, int timeout);
void PlayMovieFullScreen(const MovieDesc *movie);

#endif
