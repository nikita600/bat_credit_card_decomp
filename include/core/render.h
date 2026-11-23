/* Functions defined in src/reimpl/core/render.c. */
#ifndef CORE_RENDER_H
#define CORE_RENDER_H

#include "game.h"

GVAR(u16, SubdividedFakeCommand, []);               /* the fake command of RenderPolyHandlerSubdivided, followed by its vertex order table */
GVAR(P32(u32), GpAnchor);
GVAR(u32, SubdividedPrimCount);                 /* debug counter: subdivided primitives */

void RenderPolyCommands(RenderReq *req);

#endif
