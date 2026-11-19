/* Functions defined in src/reimpl/mocap/bsf_bmc.c. */
#ifndef MOCAP_BSF_BMC_H
#define MOCAP_BSF_BMC_H

#include "game.h"

void BuildBoneMatrices(const MocapHeader *hdr, const AnimBody *anim, int chan, Matrix *out, Matrix *bones);

#endif
