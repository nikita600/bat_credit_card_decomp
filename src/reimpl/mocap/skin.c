/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-jump-tables -fno-reorder-functions -fno-strict-aliasing -fno-ipa-cp -fno-ipa-sra */
/* MAIN 0x80022500-0x800226E8: hypothetical source file mocap/skin.c (guess; extent and name are ours) - name is a guess */

#include "game.h"
#include "render_sub.h"
#include "mocap/skin.h"

#define GTE_LWC2(n, p)   __asm__ volatile("lwc2 $" #n ", 0(%0)" : : "r"(p) : "memory")

#define GTE_MTC2(n, v)   __asm__ volatile("mtc2 %0, $" #n : : "r"(v))

#define GTE_MFC2(n)      ({ u32 v_; __asm__ volatile("mfc2 %0, $" #n : "=r"(v_)); v_; })

#define GTE_CTC2(n, v)   __asm__ volatile("ctc2 %0, $" #n : : "r"(v))

#define GTE_MVMVA()      __asm__ volatile(".word 0x4A480012")   /* mvmva sf=1, rotation matrix, V0, translation */

#define GTE_GPF()        __asm__ volatile(".word 0x4B98003D")   /* gpf sf=1 */

#define GTE_GPL()        __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")   /* gpl sf=1, after the two nops the GTE wants */

/* Skins the vertices of a mocap model: for every bone the matrix at `mats` (0x20 bytes: rotation, translation) is
 * loaded into the GTE; the bone's vertex run is transformed into the model's x/y (obj + 0x20) and z (obj + 0x5E8)
 * lists, and its blended vertices (index, weight) are mixed with the value already there: out = old * (1 - w) +
 * new * w (weights in 1/4096 after the shift by 4). `desc` holds the vertex source lists (+0x10 x/y, +0x14 z). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80022500
void SkinMocapVertices(void *mats, MocapObj *obj, const u8 *desc)
{
    const u8 *data = (const u8 *)obj->f1C;
    const u16 *hdr = (const u16 *)(data + 8);
    const u32 *src = *(const u32 **)(desc + 0x10);
    const u16 *srcZ = *(const u16 **)(desc + 0x14);
    u8 *outXY = (u8 *)obj + 0x20;
    u16 *outZ = (u16 *)((u8 *)obj + 0x5E8);
    const u32 *m = (const u32 *)mats;
    s32 bones = *(const u16 *)(data + 6);
    u32 first, n, vi, w, inv, a1, a2, a3, b1, b2, b3;

    do {
        GTE_CTC2(0, m[0]);
        GTE_CTC2(1, m[1]);
        GTE_CTC2(2, m[2]);
        GTE_CTC2(3, m[3]);
        GTE_CTC2(4, m[4]);
        GTE_CTC2(5, (s32)m[5] >> 4);
        GTE_CTC2(6, (s32)m[6] >> 4);
        GTE_CTC2(7, (s32)m[7] >> 4);
        n = hdr[0];
        first = hdr[3];
        if (n != 0) {
            const u32 *sx = src + first;
            const u16 *sz = srcZ + first;
            u32 *ox = (u32 *)outXY + first;
            u16 *oz = outZ + first;

            do {
                GTE_LWC2(0, sx);
                GTE_MTC2(1, *sz);
                sx++; sz++;
                GTE_MVMVA();
                ox++; oz++;
                n--;
                a1 = GTE_MFC2(9);
                a2 = GTE_MFC2(10);
                a3 = GTE_MFC2(11);
                ((u16 *)ox)[-2] = a1;
                ((u16 *)ox)[-1] = a2;
                oz[-1] = a3;
            } while ((s32)n > 0);
        }
        n = hdr[1];
        hdr += 4;
        bones--;
        if (n != 0) {
            do {
                vi = hdr[0];
                w = hdr[1];
                GTE_LWC2(0, src + vi);
                GTE_MTC2(1, srcZ[vi]);
                GTE_MVMVA();
                w >>= 4;
                inv = ONE - w;
                a1 = GTE_MFC2(9);
                a2 = GTE_MFC2(10);
                a3 = GTE_MFC2(11);
                GTE_MTC2(8, inv);
                b1 = ((u16 *)outXY)[vi * 2];
                b2 = ((u16 *)outXY)[vi * 2 + 1];
                b3 = outZ[vi];
                GTE_MTC2(9, b1);
                GTE_MTC2(10, b2);
                GTE_MTC2(11, b3);
                n--;
                hdr += 2;
                GTE_GPF();
                GTE_MTC2(8, w);
                GTE_MTC2(9, a1);
                GTE_MTC2(10, a2);
                GTE_MTC2(11, a3);
                GTE_GPL();
                ((u16 *)outXY)[vi * 2] = GTE_MFC2(9);
                ((u16 *)outXY)[vi * 2 + 1] = GTE_MFC2(10);
                outZ[vi] = GTE_MFC2(11);
            } while ((s32)n > 0);
        }
        m += 8;
    } while (bones > 0);
}
