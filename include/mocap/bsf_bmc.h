/* Functions defined in src/reimpl/mocap/bsf_bmc.c. */
#ifndef MOCAP_BSF_BMC_H
#define MOCAP_BSF_BMC_H

#include "game.h"

void BuildBoneMatrices(MocapHeader *hdr, const u8 *track, int chan, Matrix *out, Matrix *bones);

#endif
