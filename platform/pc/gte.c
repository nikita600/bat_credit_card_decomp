/* PC backend: software GTE (PS1 geometry coprocessor). First step: the register file and the data moves; the commands
 * are logged as unimplemented until the real maths is written (RTPS/RTPT/NCLIP/MVMVA/GPF/GPL/DPCS/DPCT are the ones the game uses). */
#include <string.h>
#include "gte.h"
#include "plat_host.h"

static u32 GteData[32];
static u32 GteCtrl[32];

void Gte_Lwc2(int n, const void *p) { memcpy(&GteData[n & 31], p, 4); }
void Gte_Swc2(int n, void *p) { memcpy(p, &GteData[n & 31], 4); }
void Gte_Mtc2(int n, u32 v) { GteData[n & 31] = v; }
u32 Gte_Mfc2(int n) { return GteData[n & 31]; }
void Gte_Ctc2(int n, u32 v) { GteCtrl[n & 31] = v; }

void Gte_SetRot(const void *m)
{
    memcpy(&GteCtrl[0], m, 5 * 4);   /* control registers 0..4: the 3x3 rotation matrix */
}

void Gte_Command(u32 word)
{
    (void)word;
    Plat_Unimplemented("Gte_Command");
}
