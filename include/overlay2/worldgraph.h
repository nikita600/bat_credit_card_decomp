/* Functions defined in src/reimpl/overlay2/worldgraph.c. */
#ifndef OVERLAY2_WORLDGRAPH_H
#define OVERLAY2_WORLDGRAPH_H

#include "ovl2.h"

u32 AddGraphNeighbour(u32 id, u8 *e);
void MakeNodeGraphSymmetric(MapObj *world);

#endif
