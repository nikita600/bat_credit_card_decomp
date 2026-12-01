#ifndef CORE_SOUNDREQ_H
#define CORE_SOUNDREQ_H

/* Include after game.h or ovl2.h (ModelEntry). */

/* Plays a sound at an object. The original takes the object (position at its head, model entry at +0x3C); where the
 * objects have native layouts the two parts are passed instead. */
#ifdef BAT_ORIGINAL_LAYOUT
void PlaySoundFromSource(const void *source, int offset);
#define PLAY_SOUND_FROM(obj, offset) PlaySoundFromSource((obj), (offset))
#else
void PlaySoundFromParts(const s32 *pos, const ModelEntry *model, int offset);
#define PLAY_SOUND_FROM(obj, offset) PlaySoundFromParts((const s32 *)(obj), (obj)->model, (offset))
#endif

#endif
