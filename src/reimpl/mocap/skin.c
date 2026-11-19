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

/* The skin data of a mocap model (the "WEI" chunk, MocapObj.skin): per bone a run header, then the blended vertices. */
typedef struct SkinBone {
    u16 count;                   /* 0x00: vertices transformed straight into the lists */
    u16 numBlend;                /* 0x02: number of SkinBlend entries that follow */
    u16 pad04;
    u16 first;                   /* 0x06: first vertex of the run */
} SkinBone;

typedef struct SkinBlend {
    u16 vi;                      /* 0x00: vertex index */
    u16 weight;                  /* 0x02: 12 bit weight, shifted left by 4 */
} SkinBlend;

typedef struct SkinData {
    u8 pad00[6];
    u16 numBones;                /* 0x06 */
    SkinBone bones[1];           /* 0x08: runs of numBones bones, each followed by its blends */
} SkinData;

/* Skins the vertices of a mocap model: for every bone the matrix at `mats` (0x20 bytes: rotation, translation) is
 * loaded into the GTE; the bone's vertex run is transformed into the model's x/y (obj + 0x20) and z (obj + 0x5E8)
 * lists, and its blended vertices (index, weight) are mixed with the value already there: out = old * (1 - w) +
 * new * w (weights in 1/4096 after the shift by 4). `desc` holds the vertex source lists (+0x10 x/y, +0x14 z). */
// UNVERIFIED: not verified by difftest (hand-written render core, checked against the asm by reading only).
// 0x80022500
void SkinMocapVertices(void *mats, MocapObj *obj, const ModelEntry *desc)
{
    const SkinData *data = (const SkinData *)obj->skin;
    const SkinBone *bone = data->bones;
    const SkinBlend *blend;
    const u32 *src = (const u32 *)desc->verts;
    const u16 *srcZ = (const u16 *)desc->arr5;
    u16 *outXY = (u16 *)obj->vxy;
    u16 *outZ = (u16 *)obj->vz;
    const Matrix *m = (const Matrix *)mats;
    s32 bones = data->numBones;
    u32 first, n, vi, w, inv, a1, a2, a3, b1, b2, b3;

    do {
        GTE_CTC2(0, ((const u32 *)m->m)[0]);
        GTE_CTC2(1, ((const u32 *)m->m)[1]);
        GTE_CTC2(2, ((const u32 *)m->m)[2]);
        GTE_CTC2(3, ((const u32 *)m->m)[3]);
        GTE_CTC2(4, ((const u32 *)m->m)[4]);
        GTE_CTC2(5, m->t[0] >> 4);
        GTE_CTC2(6, m->t[1] >> 4);
        GTE_CTC2(7, m->t[2] >> 4);
        n = bone->count;
        first = bone->first;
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
        n = bone->numBlend;
        blend = (const SkinBlend *)(bone + 1);
        bones--;
        if (n != 0) {
            do {
                vi = blend->vi;
                w = blend->weight;
                GTE_LWC2(0, src + vi);
                GTE_MTC2(1, srcZ[vi]);
                GTE_MVMVA();
                w >>= 4;
                inv = ONE - w;
                a1 = GTE_MFC2(9);
                a2 = GTE_MFC2(10);
                a3 = GTE_MFC2(11);
                GTE_MTC2(8, inv);
                b1 = outXY[vi * 2];
                b2 = outXY[vi * 2 + 1];
                b3 = outZ[vi];
                GTE_MTC2(9, b1);
                GTE_MTC2(10, b2);
                GTE_MTC2(11, b3);
                n--;
                blend++;
                GTE_GPF();
                GTE_MTC2(8, w);
                GTE_MTC2(9, a1);
                GTE_MTC2(10, a2);
                GTE_MTC2(11, a3);
                GTE_GPL();
                outXY[vi * 2] = GTE_MFC2(9);
                outXY[vi * 2 + 1] = GTE_MFC2(10);
                outZ[vi] = GTE_MFC2(11);
            } while ((s32)n > 0);
        }
        bone = (const SkinBone *)blend;
        m++;
    } while (bones > 0);
}
