/* platform_hw.h: machine features of the PS1 that game code needs, behind macros.
 *
 * Game code never writes an inline asm statement, a register binding or a scratchpad address itself: it uses
 * the macros below (and gte.h for the GTE). The PS1 branch expands to exactly what the original does; the
 * PLATFORM_PC branch gives the same meaning with plain C (a normal global, a normal buffer, a function call).
 * Included from platform.h.
 */
#ifndef PLATFORM_HW_H
#define PLATFORM_HW_H
#include "types.h"

#ifndef PLATFORM_PC

/* A global variable that lives in a fixed CPU register (the render core keeps its state in s0..s7 and the handlers
 * the command table calls expect it there). `reg` is the register name as a string, e.g. "$16". */
#define PLAT_GLOBAL_REG(type, name, reg)   register type name __asm__(reg)

/* The 1 KB scratchpad (fast RAM) at 0x1F800000. PLAT_SCRATCH is its start as a pointer. */
#define PLAT_SCRATCH         ((void *)0x1F800000)

/* Code that runs on the scratchpad stack: the old stack pointer is kept in SavedStackPointer between the calls. */
#define PLAT_SCRATCH_STACK   0x1F8003F8
#define PLAT_STACK_ENTER()   (SavedStackPointer = SetSp(PLAT_SCRATCH_STACK))
#define PLAT_STACK_LEAVE()   SetSp(SavedStackPointer)

/* Debugger trap (BREAK 1, 7) that the original assertions execute. */
#define PLAT_TRAP()          __asm__ volatile(".word 0x000101CD")   /* break 1, 7: ASPSX cannot parse that form */
/* The same trap, with 0 in v0 (the original leaves the last call's result there). */
#define PLAT_TRAP_V0_ZERO()  do { register int zero_ __asm__("v0") = 0; __asm__ volatile(".word 0x000101CD" : : "r"(zero_)); } while (0)

#else /* PLATFORM_PC */

/* A plain global; the render core saves and restores them around nested calls itself. */
#define PLAT_GLOBAL_REG(type, name, reg)   type name

#define PLAT_SCRATCH         ((void *)PlatScratch)

/* The scratchpad stack is a PS1 speed trick: nothing to do on a host with a real stack. */
#define PLAT_STACK_ENTER()   ((void)0)
#define PLAT_STACK_LEAVE()   ((void)0)
#define PLAT_TRAP()          Plat_Trap()
#define PLAT_TRAP_V0_ZERO()  Plat_Trap()

/* A buffer of the same size, allocated by the PC backend (platform/pc). */
extern u8 PlatScratch[1024];

void Plat_Trap(void);                    /* debugger break / abort with a message */

#endif /* PLATFORM_PC */

#endif /* PLATFORM_HW_H */
