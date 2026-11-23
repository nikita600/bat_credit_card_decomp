/* Functions defined in src/reimpl/core/ifffile.c. */
#ifndef CORE_IFFFILE_H
#define CORE_IFFFILE_H

#include "game.h"

int ParseIffFile(const u8 *data, const IffChunkDef *table, void *arg);

#endif
