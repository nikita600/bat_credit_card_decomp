/* Functions defined in src/reimpl/core/render.c. */
#ifndef CORE_RENDER_H
#define CORE_RENDER_H

#include "game.h"

typedef void (*RenderFn)(RenderReq *req, const u32 *colors, u32 flags);

typedef struct RenderCommand {
    RenderFn draw;
    u32 flags;
} RenderCommand;

GVAR(u16, SubdividedFakeCommand, []);               /* the fake command of RenderPolyHandlerSubdivided, followed by its vertex order table */
GVAR(RenderCommand, RenderCommands, [0x71]);
GVAR(u32, SubdividedPrimCount);                 /* debug counter: subdivided primitives */

void RenderPolyCommands(RenderReq *req);
u32 SubdividePolyC(u8 *prim, u32 *ot, u32 level);

#endif
