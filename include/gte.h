/* gte.h: the one place where the game code touches the GTE (PS1 geometry coprocessor, COP2).
 *
 * Game code uses only the GTE_* macros below, never inline asm of its own. On the PS1 backend they expand to the
 * exact instructions (the asm statements are volatile so the GTE state follows program order; command words are
 * the raw COP2 opcodes copied from the original). A PC backend (PLATFORM_PC) maps the same macros to the Gte_*
 * functions of a software GTE (platform/pc, not written yet); the register numbers and the command meaning stay
 * those of the hardware, so the callers do not change.
 *
 * Register numbers: data registers 0..31 (mtc2 / mfc2 / lwc2 / swc2), control registers 0..31 (ctc2).
 */
#ifndef GTE_H
#define GTE_H
#include "types.h"

#ifndef PLATFORM_PC

/* ---- register access ---- */
#define GTE_LWC2(n, p)   __asm__ volatile("lwc2 $" #n ", 0(%0)" : : "r"(p) : "memory")   /* data reg n <- word at p */
#define GTE_SWC2(n, p)   __asm__ volatile("swc2 $" #n ", 0(%0)" : : "r"(p) : "memory")   /* word at p <- data reg n */
#define GTE_MTC2(n, v)   __asm__ volatile("mtc2 %0, $" #n : : "r"(v))                    /* data reg n <- v */
#define GTE_MFC2(n)      ({ u32 v_; __asm__ volatile("mfc2 %0, $" #n : "=r"(v_)); v_; }) /* v <- data reg n */
#define GTE_CTC2(n, v)   __asm__ volatile("ctc2 %0, $" #n : : "r"(v))                    /* control reg n <- v */

/* PsyQ gte_SetRotMatrix(m): loads the rotation matrix (five words at m) into the control registers 0..4. */
#define GTE_SET_ROT(m)   __asm__ volatile("lw $12, 0(%0)\n\tlw $13, 4(%0)\n\tctc2 $12, $0\n\tctc2 $13, $1\n\t" \
                                          "lw $12, 8(%0)\n\tlw $13, 12(%0)\n\tlw $14, 16(%0)\n\tctc2 $12, $2\n\tctc2 $13, $3\n\tctc2 $14, $4" \
                                          : : "r"(m) : "$12", "$13", "$14", "memory")

/* PsyQ gte_SetTransMatrix(m): loads the translation (three words at m + 0x14) into the control registers 5..7. */
#define GTE_SET_TRANS(m) __asm__ volatile("lw $12, 20(%0)\n\tlw $13, 24(%0)\n\tctc2 $12, $5\n\tlw $14, 28(%0)\n\tctc2 $13, $6\n\tctc2 $14, $7" \
                                          : : "r"(m) : "$12", "$13", "$14", "memory")

/* ---- commands ---- */
#define GTE_RTPS()       __asm__ volatile(".word 0x4A180001")   /* perspective transform of V0 */
#define GTE_RTPT()       __asm__ volatile(".word 0x4A280030")   /* perspective transform of V0, V1, V2 */
#define GTE_NCLIP()      __asm__ volatile(".word 0x4B400006")   /* normal clip (winding) of the three screen points */
#define GTE_DPCS()       __asm__ volatile(".word 0x4A780010")   /* depth cue of the colour, single */
#define GTE_DPCT()       __asm__ volatile(".word 0x4AF8002A")   /* depth cue of the colour FIFO, triple */
#define GTE_MVMVA()      __asm__ volatile(".word 0x4A480012")   /* mvmva sf=1, rotation matrix, V0, translation */
#define GTE_GPF()        __asm__ volatile(".word 0x4B98003D")   /* gpf sf=1 */
#define GTE_GPF_PAD()    __asm__ volatile("nop\n\tnop\n\t.word 0x4B98003D")   /* gpf sf=1, after two nops the GTE wants */
#define GTE_GPL()        __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")   /* gpl sf=1, after two nops the GTE wants */

#else /* PLATFORM_PC: software GTE, implemented in platform/pc/src/graphics/gte.c */

void Gte_Lwc2(int n, const void *p);
#define GTE_LWC2(n, p)   Gte_Lwc2(n, p)
#define GTE_SWC2(n, p)   Gte_Swc2(n, p)
#define GTE_MTC2(n, v)   Gte_Mtc2(n, v)
#define GTE_MFC2(n)      Gte_Mfc2(n)
#define GTE_CTC2(n, v)   Gte_Ctc2(n, v)
#define GTE_SET_ROT(m)   Gte_SetRot(m)
#define GTE_SET_TRANS(m) SetTransMatrix(m)        /* the libgte call does the same */

#define GTE_RTPS()       Gte_Command(0x4A180001)
#define GTE_RTPT()       Gte_Command(0x4A280030)
#define GTE_NCLIP()      Gte_Command(0x4B400006)
#define GTE_DPCS()       Gte_Command(0x4A780010)
#define GTE_DPCT()       Gte_Command(0x4AF8002A)
#define GTE_MVMVA()      Gte_Command(0x4A480012)
#define GTE_GPF()        Gte_Command(0x4B98003D)
#define GTE_GPF_PAD()    Gte_Command(0x4B98003D)
#define GTE_GPL()        Gte_Command(0x4BA8003E)

void Gte_Swc2(int n, void *p);
void Gte_Mtc2(int n, u32 v);
u32 Gte_Mfc2(int n);
void Gte_Ctc2(int n, u32 v);
void Gte_SetRot(const void *m);
void Gte_Command(u32 word);   /* the raw COP2 command word, decoded by the software GTE */

#endif /* PLATFORM_PC */

#endif /* GTE_H */
