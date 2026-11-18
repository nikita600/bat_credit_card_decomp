/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x80026DAC-0x80028B88: hypothetical source file mocap/mocap.c (guess; extent and name are ours) */

#include "game.h"

/* 8 byte records at NChunkTable, the first word is non-zero when the asset exists. */
typedef struct AssetRec8 {
    u32 data;
    u32 unk4;
} AssetRec8;

extern AssetRec8 NChunkTable[];

/* Four pointer hops from an object to a table size, see IsRecordIndexInRange. */
typedef struct SizeTable { u8 pad00[0x5C]; u16 count; } SizeTable;

typedef struct SizeHolder { u32 unk0; SizeTable *table; } SizeHolder;

typedef struct ObjMid { u8 pad00[0x228]; SizeHolder *holder; } ObjMid;

typedef struct HostObj { u8 pad00[0x10]; ObjMid *mid; } HostObj;

/* Singly linked list node and a cursor over it (head at +0, current at +8). */
typedef struct LNode { struct LNode *next; } LNode;

typedef struct LCursor {
    LNode *head;
    u32 unk4;
    LNode *cur;
    u32 unkC;
} LCursor;

/* Scroll position in 1/256 units at 0x10F0; the whole units go to `out`, the rest stays. */
typedef struct ScrollObj { u8 pad00[0x10F0]; s32 pos; } ScrollObj;

typedef struct ScrollOut { u8 pad00[4]; s16 delta; } ScrollOut;

/* Field `off` of the object `o` as type T (the full actor structure is not known yet). */
#define FLD(o, off, T) (*(T *)((u8 *)(o) + (off)))

extern u8 D_800D28AE[];

extern s16 D_8006A048, D_8006A04A;

extern u32 D_8006A040, D_8006A044;

void SwapBytePair(u8 *p);

extern u8 ActorTable[];          /* six actors, 0x11CC bytes each */

/* ---- level setup and actor control ------------------------------------------------------------------------------ */
extern RayObj *MapSelectorObject;       /* the world object of the current map selector */

extern u32 SavedStackPointer;           /* the stack pointer that SetSp returned */

extern u16 AngleTableSize;           /* size of the angle table in bytes */

extern u16 D_8006A030, D_8006A032;

extern u16 D_8007C7F0[], D_8007C7F2[], D_8007C7F4[], D_8007C7F8[];     /* fog / view values and the angle table */

extern u16 D_80061A1C[];         /* nine entries of 0x28 bytes, the first two halfwords are cleared */

extern u32 RenderCameraPosition[], RenderCameraPositionZ[];                                  /* camera position */

u32 SetSp(u32 sp);

void SetFogNearFar(int near, int far, int scr);

int SwitchActorAnimation(MocapObj *obj, u32 id, u32 speed);

int SetActorAnimationMovement(u8 *a, u32 id, u32 speed);

void ResetAndActivateActor(u8 *a);

/* ---- animation lists and the blend step ------------------------------------------------------------------------- */
void LowerComboStep(void);

void BlendMatrices(Matrix *a, Matrix *b, Matrix *out, int weight);

u32 FindAnimationKeySegment(u8 *a, u16 *out1, u16 *out2, u16 *out3, u16 *out4);

int FindCEntryInMocapTable(MocapObj *obj);

void AddGlobalPositionDelta(u8 *a);

extern u8 BlendedPose[];          /* the blended pose: 32 matrices of 32 bytes */

/* GTE access, as in text_a1.c (volatile asm keeps the GTE state in program order). */
#define GTE_LWC2(n, p)   __asm__ volatile("lwc2 $" #n ", 0(%0)" : : "r"(p) : "memory")

#define GTE_SWC2(n, p)   __asm__ volatile("swc2 $" #n ", 0(%0)" : : "r"(p) : "memory")

#define GTE_MTC2(n, v)   __asm__ volatile("mtc2 %0, $" #n : : "r"(v))

#define GTE_MFC2(n)      ({ u32 v_; __asm__ volatile("mfc2 %0, $" #n : "=r"(v_)); v_; })

#define GTE_GPF()        __asm__ volatile("nop\n\tnop\n\t.word 0x4B98003D")   /* gpf sf=1 */

#define GTE_GPL()        __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")   /* gpl sf=1 */

/* Three halfwords at byte offset `off` of out = a * (1 - w) + b * w (gpf, then gpl on top of it). */
#define BLEND_HALVES(off)    do {         GTE_MTC2(8, inv);         GTE_MTC2(9, *(u16 *)((u8 *)a + (off))); GTE_MTC2(10, *(u16 *)((u8 *)a + (off) + 2));         GTE_MTC2(11, *(u16 *)((u8 *)a + (off) + 4));         GTE_GPF();         GTE_MTC2(8, weight);         GTE_MTC2(9, *(u16 *)((u8 *)b + (off))); GTE_MTC2(10, *(u16 *)((u8 *)b + (off) + 2));         GTE_MTC2(11, *(u16 *)((u8 *)b + (off) + 4));         GTE_GPL();         *(u16 *)((u8 *)out + (off)) = GTE_MFC2(9); *(u16 *)((u8 *)out + (off) + 2) = GTE_MFC2(10);         *(u16 *)((u8 *)out + (off) + 4) = GTE_MFC2(11);     } while (0)

#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))

#define WAVE(angle) ((int)SineTable[(angle) & (ANGLE_FULL - 1)])     /* sine of a 12-bit angle, result scaled by ONE */

#define COS(angle) WAVE((angle) + ANGLE_QUARTER)

/* Command byte queues of the units (three bytes at 0x11BC of the state block) and their interpreters. */
extern const u16 CommandSoundIds[], CommandSoundIdsB[];       /* sound ids by command nibble */

extern u32 GameSlotList[];

void PlaySoundWithPitchSpread(const s32 *pos, int sound, int a, int b);

void *SpawnProjectile(const s32 *pos, void *obj, void *queue, int id);       /* overlay function, TODO: name */

void CountDownSpecialCharge(void *obj);                                             /* overlay function, TODO: name */

void PlayerJumpStart(void *obj, const s32 *pos);                             /* overlay function, TODO: name */

void PlaySoundFromSource(void *obj, int sound);

void SetupEncounter(void *obj);                                             /* overlay function, TODO: name */

int GetEnemyRecordValue(void *obj);                                              /* overlay function, TODO: name */

#define QBYTE(state, i) (((u8 *)(state))[0x11BC + (i)])

/* Finds the middle cell of the map from the camera position, picks the world object of map selector `sel` and runs the
 * two view set-up steps on the stack of the scratchpad. */
// 0x80026DAC
void SetupMapView(s16 sel)
{
    s16 row, col;

    col = (s32)RenderCameraPosition[0] / 0x8000;
    MiddleCellColumn = col;
    row = (s32)RenderCameraPositionZ[0] / 0x8000;
    MiddleCellRow = row;
    MapBaseIndex = col + (row << 7);
    MapSelectorObject = &WorldObjects[*(u32 *)(OverlayLoadArea + sel * 4) & 0xF];
    SavedStackPointer = SetSp(0x1F8003F8);
    ClearSeenTiles();
    DrawVisibleCells();
    SetSp(SavedStackPointer);
}

/* Reads the table of (angle, scale) pairs at D_8007C7F8: remembers the table, the last angle and its size, derives the
 * view distance from the largest scale and the cosine of the last angle, sets the fog and clears nine slots. */
// 0x80026E80
void SetupViewAngleTable(void)
{
    u16 *p = D_8007C7F8;
    s16 maxScale = 0;
    u16 angle;
    s16 scale;
    s16 i;

    ViewAngleTable = p;
    AngleTableSize = 0;
    do {
        angle = *p++;
        scale = *p++;
        HalfViewAngle = angle;
        if (maxScale < scale) {
            maxScale = scale;
        }
        AngleTableSize += 2;
    } while ((s16)angle > 0);
    angle = -angle;
    ViewDistance = (maxScale << 22) / SineTable[((((s16)angle) >> 1) + 0x400) & 0xFFF];
    D_8006A032 = D_8007C7F0[0];
    D_8006A030 = D_8007C7F2[0];
    HalfViewAngle = angle;
    RayLengthScale = D_8007C7F4[0];
    SetFogNearFar(D_8007C7F0[0], D_8007C7F2[0], 0x100);
    for (i = 0; i < 9; i++) {
        D_80061A1C[i * 0x14 + 1] = 0;
        D_80061A1C[i * 0x14] = 0;
    }
}

// 0x80026FAC
void AllocModelLists(void)
{
    ModelIndexLists = AllocMemory(0x2000);
}

/* Frees the model index lists allocated by AllocModelLists. */
// 0x80026FD0
void FreeModelLists(void)
{
    FreeMemory(ModelIndexLists);
    ModelIndexLists = NULL;
}

// 0x80026FF8
void EmptyActorsFunc(void)
{
}

/* Resets all six actors (movement state, bit 0 kept/set) and empties the three registration tables (NChunkTable with 0x164
 * records, WeiTable and SkeletonTable with 10 slots each). */
// 0x80027000
void ResetAllActors(void)
{
    s16 i, j;

    for (i = 0; i < 6; i++) {
        u8 *a = ActorTable + i * 0x11CC;
        u16 flags = FLD(a, 0, u16);

        FLD(a, 0x11C2, u16) = 0x400;
        FLD(a, 0x8CC, u32) = 0;
        FLD(a, 2, u16) = 0xFFFF;
        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
        FLD(a, 4, u16) = ONE;
        FLD(a, 6, u16) = ONE;
        FLD(a, 0x10D0, u16) = 0xFFFF;
        FLD(a, 0x10D2, u16) = 0xFFFF;
        FLD(a, 0x11C0, u16) = 0;
        FLD(a, 0x11BF, u8) = 0xFF;
        FLD(a, 0xC, u32) = 0;
        FLD(a, 0x10, u32) = 0;
        FLD(a, 0, u16) = flags | 1;
        for (j = 0; j < 3; j++) {
            FLD(a, 0x11BC + j, u8) = 0;
        }
    }
    for (i = 0; i < 0x164; i++) {
        NChunkTable[i].data = 0;
    }
    for (i = 0; i < 10; i++) {
        WeiTable[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        SkeletonTable[i] = 0;
    }
}

/* Keeps the maximum of the two time counters (they are cleared every call; also while D_800D28AE is zero). */
// 0x80027184
void KeepMaxTimeCounters(void)
{
    if (D_800D28AE[0] == 0) {
        D_8006A04A = 0;
        D_8006A048 = 0;
    }
    if (D_8006A04A < (s16)TimeCounterA) {
        D_8006A04A = TimeCounterA;
    }
    if (D_8006A048 < (s16)TimeCounterB) {
        D_8006A048 = TimeCounterB;
    }
    TimeCounterA = 0;
    TimeCounterB = 0;
}

/* Searches the table behind f8CC (u16 count at +2, 4 byte entries from +8) for an entry that has the letter 'C'
 * in one of its last three bytes; returns the first byte of that entry times 256, 0 if there is none. */
// 0x800271EC
int FindCEntryInMocapTable(MocapObj *obj)
{
    u8 *table = (u8 *)obj->f8CC;
    int i;

    if (table != 0) {
        int count = FLD(table, 2, u16);

        for (i = 0; i < count; i++) {
            u8 *e = table + 8 + i * 4;

            if (e[1] == 'C' || e[2] == 'C' || e[3] == 'C') {
                return e[0] << 8;
            }
        }
    }
    return 0;
}

/* Releases the two selector table slots a model entry holds. */
// 0x80027278
void ReleaseModelSelectorSlots(ModelEntry *entry)
{
    if (entry->f6 != 0xFF) {
        SkeletonTable[entry->f6] = 0;
        entry->f6 = 0xFF;
    }
    if (entry->f7 != 0xFF) {
        WeiTable[entry->f7] = 0;
        entry->f7 = 0xFF;
    }
}

/* IFF handler "WEI": stores the data in the first free slot of WeiTable (10 slots) and remembers the slot in the
 * model entry named by the id. Returns 0. */
// 0x800272C8
int WEIChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ModelEntry *entry = GetModelEntry((u16)ParseDecimal(id + 1));
    s16 i;

    if (entry != 0) {
        for (i = 0; i < 10; i++) {
            if (WeiTable[i] == 0) {
                WeiTable[i] = (u32)data;
                entry->f7 = i;
                break;
            }
        }
    }
    return 0;
}

/* IFF handler for skeletons: like WEIChunkHandler, but with SkeletonTable and the model entry's f6. */
// 0x8002735C
int SkeletonChunkHandler(const u8 *data, const char *id, u32 size, u32 arg)
{
    ModelEntry *entry = GetModelEntry((u16)ParseDecimal(id + 1));
    s16 i;

    if (entry != 0) {
        for (i = 0; i < 10; i++) {
            if (SkeletonTable[i] == 0) {
                SkeletonTable[i] = (u32)data;
                entry->f6 = i;
                break;
            }
        }
    }
    return 0;
}

/* Swaps the first two bytes. */
// 0x800273F0
void SwapBytePair(u8 *p)
{
    u8 t = p[0];

    p[0] = p[1];
    p[1] = t;
}

/* IFF handler that byte swaps four halfwords of the data and registers it under the number in the id. Returns 0. */
// 0x80027404
int NChunkHandler(u8 *data, const char *id, u32 size, u32 arg)
{
    u16 num = ParseDecimal(id + 1);

    SwapBytePair(data);
    SwapBytePair(data + 2);
    SwapBytePair(data + 4);
    SwapBytePair(data + 6);
    NChunkTable[num].data = (u32)data;
    FLD(&NChunkTable[num], 4, u16) = 0;
    return 0;
}

/* Releases the first active actor (bit 0): clears its movement state and flags and the twelve 16 byte records at +0x10F8
 * (three words each). Returns the actor, 0 if none is active. */
// 0x8002747C
u8 *ReleaseFirstActiveActor(void)
{
    s16 i, j;

    for (i = 0; i < 6; i++) {
        u8 *a = ActorTable + i * 0x11CC;

        if (FLD(a, 0, u16) & 1) {
            FLD(a, 4, u16) = ONE;
            FLD(a, 6, u16) = ONE;
            FLD(a, 0, u16) = 0;
            FLD(a, 0x18, u32) = 0;
            FLD(a, 0x1C, u32) = 0;
            FLD(a, 0x8CC, u32) = 0;
            FLD(a, 2, u16) = 0xFFFF;
            FLD(a, 0x14, u32) = 0;
            FLD(a, 8, u16) = 0;
            FLD(a, 0x10D4, u32) = 0;
            FLD(a, 0x10D0, u16) = 0xFFFF;
            FLD(a, 0x10D2, u16) = 0xFFFF;
            FLD(a, 0x11BA, u16) = 0xFFFF;
            FLD(a, 0x11BF, u8) = 0xFF;
            FLD(a, 0x11C0, u16) = 0;
            FLD(a, 0x11C2, u16) = 0x400;
            FLD(a, 0x11B8, u16) = 0;
            FLD(a, 0xA, u8) = 0;
            FLD(a, 0x11C4, u16) = 0xFFFF;
            FLD(a, 0xC, u32) = 0;
            FLD(a, 0x10, u32) = 0;
            FLD(a, 0x11C8, u32) = 0;
            for (j = 0; j < 3; j++) {
                FLD(a, 0x11BC + j, u8) = 0;
            }
            for (j = 0; j < 12; j++) {
                FLD(a, 0x10F8 + j * 16, u32) = 0;
                FLD(a, 0x10FC + j * 16, u32) = 0;
                FLD(a, 0x1100 + j * 16, u32) = 0;
            }
            return a;
        }
    }
    return 0;
}

/* Resets an actor to its initial state. */
// 0x8002760C
void ResetActor(u8 *a)
{
    int i;

    FLD(a, 2, u16) = 0xFFFF;
    FLD(a, 0x10D0, u16) = 0xFFFF;
    FLD(a, 0x10D2, u16) = 0xFFFF;
    FLD(a, 0x11BA, u16) = 0xFFFF;
    FLD(a, 0x11BF, u8) = 0xFF;
    FLD(a, 0x11C2, u16) = 0x400;
    FLD(a, 0x8CC, u32) = 0;
    FLD(a, 0x14, u32) = 0;
    FLD(a, 8, u16) = 0;
    FLD(a, 0x11B8, u16) = 0;
    FLD(a, 6, u16) = ONE;
    FLD(a, 0xC, u32) = 0;
    FLD(a, 0x10, u32) = 0;
    for (i = 0; i < 3; i++) {
        FLD(a, 0x11BC + i, u8) = 0;
    }
    FLD(a, 0, u16) &= 0xFFD5;
}

/* Resets an actor and sets its bit 0 (active). */
// 0x80027688
void ResetAndActivateActor(u8 *a)
{
    ResetActor(a);
    FLD(a, 0, u16) |= 1;
}

/* Resets the six actors of ActorTable. */
// 0x800276C0
void ResetActorSet(void)
{
    s16 i;

    for (i = 0; i < 6; i++) {
        ResetActor(ActorTable + i * 0x11CC);
    }
}

/* Clears `count` records of NChunkTable from `first` on. */
// 0x8002773C
void ClearActorRecords(u16 first, u16 count)
{
    u16 i;

    for (i = 0; i < count; i++) {
        NChunkTable[first + i].data = 0;
    }
}

/* ---- functions that do not fit their slot with this GCC (linked into the overflow area, see reimpl_build.py) ---- */
// 0x80027784
int NChunkExists(int id)
{
    return NChunkTable[(u16)id].data != 0;
}

// 0x800277A0
void EmptyActorFunc(void)
{
}

/* Selects the actors: 0xFE resets the whole set (ResetAllActors), otherwise every actor that is not bit 2 marked is reset
 * and activated and the table records 0x70.. (0xF4 of them) are cleared. */
// 0x800277A8
void SelectActors(u16 which)
{
    s16 i;

    if (which == 0xFE) {
        ResetAllActors();
        return;
    }
    for (i = 0; i < 6; i++) {
        u8 *a = ActorTable + i * 0x11CC;

        if (!(FLD(a, 0, u16) & 4)) {
            ResetAndActivateActor(a);
        }
    }
    ClearActorRecords(0x70, 0xF4);
}

// 0x80027864
void EmptyActorFunc2(void)
{
}

// 0x8002786C
void ResetActorsAndRecords(void)
{
    ResetActorSet();
    ClearActorRecords(0, 0x70);
}

/* Splits the two position accumulators into whole units (/256, toward zero): the whole parts go to out[0] and
 * out[2] and are taken off the accumulators. */
// 0x80027898
void SplitActorPositionAccumulators(u8 *a, s16 *out)
{
    out[0] = FLD(a, 0x10E8, s32) / 256;
    out[2] = FLD(a, 0x10F0, s32) / 256;
    FLD(a, 0x10E8, s32) -= out[0] << 8;
    FLD(a, 0x10F0, s32) -= out[2] << 8;
}

// 0x800278FC
void GetScrollDelta(ScrollObj *obj, ScrollOut *out)
{
    s32 whole = obj->pos / 256;

    out->delta = whole;
    obj->pos = obj->pos - ((s16)whole << 8);
}

/* Second value of the registered record the u16 at +2 points to, 0 if there is none. */
// 0x80027930
int GetNChunkValue(const u16 *p)
{
    u8 *rec = (u8 *)NChunkTable[p[1]].data;

    return rec != 0 ? FLD(rec, 4, u16) : 0;
}

/* Fixed chain of scalings: a * 127 * 1024 / 100 * 90 / 60 * 256 / 10000. */
// 0x8002796C
int ScaleSpeedValue(int a)
{
    int x = (int)((u32)a * 127u << 10);
    int q1 = x / 100;
    int q2 = (int)((u32)q1 * 90u) / 60;

    return (int)((u32)q2 << 8) / 10000;
}

/* Sets the movement data of the animation `id` for an actor: speed `speed` (1/4096 units), sizes from the animation's
 * record: the step length (record +0xC / 10 * actor +4, scaled by the speed) and the two ground speeds from the
 * wave function of the record's angles (or a timing when flag 0x2000 is set). Returns the step length. */
// 0x800279EC
int SetActorAnimationMovement(u8 *a, u32 id, u32 speed)
{
    u8 *rec = (u8 *)NChunkTable[(u16)id].data;
    int step, len;
    s32 q;

    FLD(a, 6, u16) = speed;
    step = (s16)(((s16)((s16)FLD(rec, 0xC, u16) / 20) * FLD(a, 4, u16)) / ONE);
    len = (step * (u16)speed) / ONE;
    if (FLD(a, 0, u16) & 0x2000) {
        q = (s16)(((FLD(rec, 8, u16) + 1) << 8) / (s16)len);
        FLD(a, 0x10D8, u32) = 0;
        FLD(a, 0x10E0, u32) = 0;
        FLD(a, 0x10DC, s32) = 0x800 / (q + 1);
    } else {
        len = (s16)len;
        FLD(a, 0x10D8, s32) = ScaleSpeedValue((s16)FLD(rec, 0, u16)) * len / 256;
        FLD(a, 0x10E0, s32) = ScaleSpeedValue((s16)FLD(rec, 2, u16)) * len / 256;
        FLD(a, 0x10DC, u32) = 0;
    }
    if ((FLD(a, 0, u16) & 0x800) && FLD(a, 2, u16) != 1) {
        FLD(a, 0x10E0, s32) += 0x7D0;
    }
    return (s16)len;
}

/* Switches the actor to the animation `id` at `speed`; 0 when it is refused (the current one cannot be interrupted, the
 * id is 0xFFFF / unknown, or the actor is blocked), else 1. */
// 0x80027BE4
int SwitchActorAnimation(MocapObj *obj, u32 id, u32 speed)
{
    u8 *a = (u8 *)obj;
    int i;

    if ((s32)(obj->f10D4 >> 8) < FLD(obj->f8CC, 0, u16) && (FLD(a, 0, u16) & 0x80)) {
        return 0;
    }
    if ((u16)id == 0xFFFF) {
        return 0;
    }
    if (!(u16)NChunkExists((u16)id)) {
        return 0;
    }
    if (FLD(a, 0, u16) & 8) {
        return 0;
    }
    if (FLD(a, 0x11BF, s8) != -1 && FLD(a, 0x11C2, s16) > 0) {
        FLD(a, 0x11C0, u16) = FLD(a, 0x11C2, s16);
        FLD(a, 0x10D0 + FLD(a, 0x11BF, s8) * 2, u16) = 0xFFFE;
        FLD(a, 0x10D0 + (1 - FLD(a, 0x11BF, s8)) * 2, u16) = 0xFFFF;
    } else {
        FLD(a, 0x11C0, u16) = 0;
        FLD(a, 0x10D0, u16) = 0xFFFF;
        FLD(a, 0x10D2, u16) = 0xFFFF;
    }
    FLD(a, 0x10D4, u32) = 0;
    FLD(a, 2, u16) = id;
    obj->f8CC = NChunkTable[(u16)id].data + 8;
    SetActorAnimationMovement(a, (u16)id, (u16)speed);
    FLD(a, 0x10E8, u32) = 0;
    FLD(a, 0x10EC, u32) = 0;
    FLD(a, 0x10F0, u32) = 0;
    FLD(a, 0xC, u32) = 0;
    FLD(a, 0x10, u32) = 0;
    FLD(a, 0x11C8, u32) = 0;
    FLD(a, 0x11B8, u16) = 0;
    FLD(a, 0, u16) = (FLD(a, 0, u16) & 0xDB27) | 0x20;
    for (i = 0; (s16)i < 3; i++) {
        FLD(a, 0x11BC + (s16)i, u8) = 0;
    }
    return 1;
}

/* Starts animation `id` at normal speed unless it is already running. Returns the result of SwitchActorAnimation or 0. */
// 0x80027D7C
int StartActorAnimation(u8 *a, u32 id)
{
    int r = 0;

    if (FLD(a, 2, u16) != (u16)id) {
        r = SwitchActorAnimation((MocapObj *)a, (u16)id, ONE) & 0xFFFF;
        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
    }
    return r;
}

/* Like StartActorAnimation with a speed; when `id` is already running only the speed changes (SetActorAnimationMovement). */
// 0x80027DC4
int StartActorAnimationAtSpeed(u8 *a, u32 id, u32 speed)
{
    if (FLD(a, 2, u16) != (u16)id) {
        int r = SwitchActorAnimation((MocapObj *)a, (u16)id, (u16)speed) & 0xFFFF;

        FLD(a, 0x14, u32) = 0;
        FLD(a, 8, u16) = 0;
        return r;
    }
    SetActorAnimationMovement(a, FLD(a, 2, u16), (u16)speed);
    return 0;
}

/* Stores `value` at offset 0x14 of `obj` (called from the player code in OVL2). */
// 0x80027E24
void SetObjectField14(u32 *obj, u32 value)
{
    obj[5] = value;
}

/* Starts a list of (animation, speed) pairs (4 bytes each, ended by 0xFFFF). When the list begins with the running
 * animation and goes on, the "continue" flag 0x100 replaces 0x200. The position in the list is kept in +8 / +0x14:
 * as far as the new list agrees with the old one up to the old position, the position stays. Returns the result of
 * SwitchActorAnimation for the first entry (0 if refused or empty). */
// 0x80027E2C
int StartActorAnimationList(u8 *a, const u16 *list)
{
    const u16 *cur;
    const u16 *l;
    u16 first;
    int pos, idx, r;

    if (list == 0) {
        return 0;
    }
    first = list[0];
    if (first == 0xFFFF) {
        return 0;
    }
    if (list[2] != 0xFFFF && first == FLD(a, 2, u16)) {
        u16 flags = FLD(a, 0, u16);

        if (flags & 0x200) {
            FLD(a, 0, u16) = (flags & 0xFDFF) | 0x100;
        }
    }
    cur = FLD(a, 0x14, const u16 *);
    pos = 0;
    if (*cur != 0xFFFF && *cur == first) {
        idx = FLD(a, 8, u16);
        l = list;
        while (pos < idx) {
            l += 2;
            cur += 2;
            pos++;
            if (*cur == 0xFFFF || *cur != *l) {
                break;
            }
        }
    }
    FLD(a, 8, u16) = pos;
    FLD(a, 0x14, const u16 *) = list;
    r = SwitchActorAnimation((MocapObj *)a, list[0], list[1]);
    if ((u16)r == 0) {
        return 0;
    }
    FLD(a, 8, u16)++;
    return (u16)r;
}

/* Starts the movement of a stopped actor: clears the flags that were set while it ran. */
// 0x80027F4C
void StartActorMovement(MocapObj *obj)
{
    u8 *a = (u8 *)obj;

    if (obj->f8CC != 0 && (FLD(a, 0, u16) & 0x20)) {
        FLD(a, 0x11C4, u16) = 0;
        FLD(a, 0, u16) &= 0xF727;
        obj->f10D4 = FLD(obj->f8CC, 0, u16) << 8;
    }
}

/* One step of an actor's animation: counts down the timers, advances the animation time by the step length and follows
 * the animation list (flags 0x100 / 0x10 / 0x2) at the end of an animation. Returns 1 when the actor has no
 * animation or was released at the end of its list, else 0 (also when the next entry was started and accepted). */
// 0x80027F9C
int StepActorAnimation(MocapObj *obj)
{
    u8 *a = (u8 *)obj;
    int started = 0;
    int step, t;
    u32 flags;

    if (obj->f8CC == 0) {
        return 1;
    }
    if (!(FLD(a, 0, u16) & 0x20)) {
        return 1;
    }
    if (FLD(a, 0x11C4, s16) > 0) {
        FLD(a, 0x11C4, u16) = FLD(a, 0x11C4, s16) - 1;
        if ((s16)FLD(a, 0x11C4, u16) == 0) {
            FLD(a, 0, u16) &= 0xF7B7;
        }
    }
    if ((FLD(a, 0, u32) & 0xFFFF0840) == 0x10840) {
        FLD(a, 0, u16) &= 0xF7FF;
    }
    if (FLD(a, 0, u32) & 0x48) {
        return 0;
    }
    step = (((s16)FLD(obj->f8CC, 4, u16) / 20 * FLD(a, 4, u16)) / ONE * FLD(a, 6, u16)) / ONE;
    if (FLD(a, 0x11C0, s16) > 0) {
        FLD(a, 0x11C0, u16) = FLD(a, 0x11C0, s16) - step;
        if ((s16)FLD(a, 0x11C0, u16) < 0) {
            FLD(a, 0x11C0, u16) = 0;
            if (FLD(a, 0x10D0, u16) == 0xFFFE) {
                FLD(a, 0x10D0, u16) = 0xFFFF;
            }
            if (FLD(a, 0x10D2, u16) == 0xFFFE) {
                FLD(a, 0x10D2, u16) = 0xFFFF;
            }
        }
    } else {
        FLD(a, 0x10D4, s32) += step;
        if (FLD(a, 0, u16) & 0x2000) {
            FLD(FLD(CurrentScene[0], 0x38, u8 *), 0x12, u16) += FLD(a, 0x10DC, s32);
        } else {
            FLD(a, 0x10E8, s32) += FLD(a, 0x10D8, s32);
            FLD(a, 0x10EC, s32) += FLD(a, 0x10DC, s32);
            FLD(a, 0x10F0, s32) += FLD(a, 0x10E0, s32);
        }
        FLD(a, 0x11C8, s32) += FLD(a, 0x10E0, s32);
    }
    t = FLD(a, 0x10D4, u32) >> 8;
    flags = FLD(a, 0, u16);
    if (flags & 0x100) {
        u16 next = FLD(FLD(a, 0x14, u8 *) + FLD(a, 8, u16) * 4, 0, u16);

        if (next != 0xFFFF) {
            t = FLD(obj->f8CC, 0, u16);
            started = 1;
        }
        FLD(a, 0, u16) = flags & 0xFEFF;
    }
    if (t < (s32)FLD(obj->f8CC, 0, u16)) {
        return 0;
    }
    flags = FLD(a, 0, u16);
    if (flags & 2) {
        FLD(a, 0x10D4, u32) = 0;
        return 0;
    }
    if (flags & 0x10) {
        FLD(a, 0, u16) = flags | 8;
        FLD(a, 0x10D4, u32) = (FLD(obj->f8CC, 0, u16) - 1) << 8;
        return 0;
    }
    if (FLD(a, 0x14, u32) != 0) {
        u16 pos = FLD(a, 8, u16);
        u8 *e = FLD(a, 0x14, u8 *) + pos * 4;
        u16 id = FLD(e, 0, u16), speed = FLD(e, 2, u16);

        if (id == 0xFFFF) {
            FLD(a, 8, u16) = 0;
            FLD(a, 0x14, u32) = 0;
            FLD(a, 2, u16) = 0xFFFF;
            FLD(a, 0, u16) = flags & 0xFFDF;
            return 1;
        }
        FLD(a, 8, u16) = pos + 1;
        t = SwitchActorAnimation(obj, id, speed);
        if ((u16)started) {
            FLD(a, 0x10D4, u32) = FindCEntryInMocapTable(obj);
        }
        return (u16)t == 0;
    }
    FLD(a, 2, u16) = 0xFFFF;
    FLD(a, 0, u16) = flags & 0xFFDF;
    return 1;
}

/* Interpolates between the matrices `a` and `b` (weight in 1/4096 for b): the nine rotation halfwords (three at a time)
 * and the three translation words are blended with the GTE's gpf / gpl. */
// UNVERIFIED: not verified by difftest (GTE code, Unicorn has no COP2).
// 0x800282F0
void BlendMatrices(Matrix *a, Matrix *b, Matrix *out, int weight)
{
    int inv = ONE - weight;

    BLEND_HALVES(0);
    BLEND_HALVES(6);
    BLEND_HALVES(0xC);
    GTE_MTC2(8, inv);
    GTE_LWC2(9, (u8 *)a + 0x14);
    GTE_LWC2(10, (u8 *)a + 0x18);
    GTE_LWC2(11, (u8 *)a + 0x1C);
    GTE_GPF();
    GTE_MTC2(8, weight);
    GTE_LWC2(9, (u8 *)b + 0x14);
    GTE_LWC2(10, (u8 *)b + 0x18);
    GTE_LWC2(11, (u8 *)b + 0x1C);
    GTE_GPL();
    GTE_SWC2(9, (u8 *)out + 0x14);
    GTE_SWC2(10, (u8 *)out + 0x18);
    GTE_SWC2(11, (u8 *)out + 0x1C);
}

/* Executes up to three event bytes packed in `cmds` (low byte first): 0x9n / 0xBn set / clear bit n of the actor's
 * mask (+0x11B8; 0xB also sets D_8006A038 = 3), 0xFC / 0xFD set D_8006A038 = 1 / 2, 0xFE calls LowerComboStep and sets
 * flag 0x100, 0x41 / 0x42 set / clear flag 0x400, 0x15 / 0x1D / 0x1E set the flags 0x8 / 0x8 (+ a timer) / 0x40 and any other
 * byte is stored in the actor's three byte event slots (+0x11BC). */
// 0x8002847C
void ExecuteActorEventBytes(u8 *a, u32 cmds)
{
    u16 n;

    D_8006A038 = 0;
    for (n = 0; n < 3; n++) {
        u32 cur = cmds;
        u32 bit = cur & 0xF;
        u32 b = cur & 0xFF;

        cmds >>= 8;
        if ((cur & 0xF0) == 0x90) {
            FLD(a, 0x11B8, u16) |= 1 << bit;
        } else if ((cur & 0xF0) == 0xB0) {
            D_8006A038 = 3;
            FLD(a, 0x11B8, u16) &= ~(1 << bit);
        } else if (b == 0x41) {
            FLD(a, 0, u16) |= 0x400;
        } else if (b == 0x42) {
            FLD(a, 0, u16) &= 0xFBFF;
        } else if (b == 0x1D) {
            if (FLD(a, 2, u16) == 0xE5) {
                FLD(a, 0x11C4, u16) = (u16)GetRandomNumber() % 40 + 0x14;
            } else {
                FLD(a, 0x11C4, u16) = 0x14;
            }
            FLD(a, 0, u16) |= 8;
        } else if (b == 0x15) {
            FLD(a, 0, u16) |= 8;
        } else if (b == 0x1E) {
            FLD(a, 0, u16) |= 0x40;
        } else if (b == 0xFC) {
            D_8006A038 = 1;
        } else if (b == 0xFD) {
            D_8006A038 = 2;
        } else if (b == 0xFE) {
            LowerComboStep();
            FLD(a, 0, u16) |= 0x100;
        } else {
            FLD(a, 0x11BC + n, u8) = b;
        }
    }
}

/* Looks up the keyframe segment for the animation time (+0x10D4 / 256) in the animation record (3 bytes per key from
 * +9, the key times at +8 + 4 * i): *out3 gets the previous key index, *out4 the time of the key found, *out2 and *out1
 * the index of the segment (and index - 1). While the actor blends (+0x11C0 > 0) the outputs are 0, 0, 0 and 0xFFFE; a
 * record without keys (first two halfwords equal) reports the time in all four. Returns the previous key's 3 packed bytes. */
// 0x800286A4
u32 FindAnimationKeySegment(u8 *a, u16 *out1, u16 *out2, u16 *out3, u16 *out4)
{
    u32 time = FLD(a, 0x10D4, u32) >> 8;
    u8 *rec;
    u8 *key, *tm;
    u32 cur, prev = 0, t2 = 0, v;
    u16 n, n1;

    if (FLD(a, 0x11C0, s16) > 0) {
        *out2 = 0;
        *out4 = 0;
        *out1 = 0;
        *out3 = 0xFFFE;
        return 0;
    }
    rec = FLD(a, 0x8CC, u8 *);
    if (FLD(rec, 0, u16) == FLD(rec, 2, u16)) {
        *out2 = time;
        *out1 = time;
        *out4 = time;
        *out3 = time;
        return 0;
    }
    tm = rec + 8;
    key = rec + 0xB;
    cur = rec[9] | (rec[10] << 8) | (rec[0xB] << 16);
    *out1 = 0;
    *out2 = 0;
    *out4 = 0;
    *out3 = 0;
    do {
        *out3 = t2;
        v = key[-2] | (key[-1] << 8) | ((key[0] << 16) & 0xFF0000);
        key += 4;
        t2 = *tm;
        tm += 4;
        prev = cur;
        cur = v;
        *out4 = t2;
        n = *out2;
        n1 = n + 1;
        *out2 = n1;
    } while (!((time & 0xFFFF) < t2));
    if (n1 != 0) {
        *out2 = n;
        *out1 = n - 1;
    }
    return prev;
}

/* While D_80069D76 is 1: adds the change of the two global positions since the last call (/16) to the actor's
 * accumulators and remembers the new positions. */
// 0x800287B4
void AddGlobalPositionDelta(u8 *a)
{
    u32 x, y;

    if (D_80069D76 != 1) {
        return;
    }
    x = D_8006A040;
    y = D_8006A044;
    FLD(a, 0x10E8, s32) += (s32)(x - FLD(a, 0xC, u32)) >> 4;
    FLD(a, 0x10F0, s32) += (s32)(y - FLD(a, 0x10, u32)) >> 4;
    FLD(a, 0xC, u32) = x;
    FLD(a, 0x10, u32) = y;
}

/* Builds the pose of the actor for the current animation time: runs the event bytes when a new key was reached, keeps
 * the two pose caches (+0x8D0 and +0xCD0, 1 KB each, slots named in +0x10D0 / +0x10D2) up to date through
 * BuildBoneMatrices, and blends the two (BlendMatrices per matrix, weights from the time inside the blend span) or
 * returns the single cached pose. `out` is the matrix list handed to BuildBoneMatrices. Returns the pose + 0x20. */
// 0x8002880C
void *BuildActorPose(MocapObj *obj, Matrix *out)
{
    u8 *a = (u8 *)obj;
    u16 r1, r2, r3, r4;
    u32 cmds, time = obj->f10D4 >> 8;
    u16 total = FLD(obj->f8CC, 0, u16);
    int s2, s4, i, a1, d, blend;
    s16 slot;
    u8 *p;

    cmds = FindAnimationKeySegment(a, &r1, &r2, &r3, &r4);
    s4 = -1;
    if (FLD(a, 0x11BA, u16) != r3) {
        FLD(a, 0x11BA, u16) = r3;
        if (cmds != 0) {
            ExecuteActorEventBytes(a, cmds);
        }
    }
    s2 = -1;
    for (i = 0; (u16)i < 2; i++) {
        u16 held = FLD(a, 0x10D0 + (u16)i * 2, u16);

        if (r3 == held) {
            s2 = i;
        }
        if (r4 == held) {
            s4 = i;
        }
    }
    if ((s16)s2 == -1) {
        s2 = ((s16)s4 == (s16)s2) ? 0 : 1 - s4;
        if (r3 != 0xFFFE) {
            BuildBoneMatrices(FLD(a, 0x18, MocapHeader *), FLD(a, 0x8CC, const u8 *), r1, out,
                          (Matrix *)(a + 0x8D0 + ((s16)s2 << 10)));
        }
        FLD(a, 0x10D0 + (s16)s2 * 2, u16) = r3;
    }
    if ((s16)s4 == -1) {
        s4 = 1 - s2;
        if (r4 != 0xFFFE) {
            BuildBoneMatrices(FLD(a, 0x18, MocapHeader *), FLD(a, 0x8CC, const u8 *), r2, out,
                          (Matrix *)(a + 0x8D0 + ((s16)s4 << 10)));
        }
        FLD(a, 0x10D0 + (s16)s4 * 2, u16) = r4;
    }
    slot = FLD(a, 0x11C0, u16);
    if (slot > 0) {
        d = FLD(a, 0x11C2, s16) - slot;
        a1 = (u32)(d >= 0 ? d : d + 0xFF) >> 8;
        r3 = 0;
        d = FLD(a, 0x11C2, s16);
        r4 = (d >= 0 ? d : d + 0xFF) >> 8;
        d = slot >> 8;
    } else {
        if (r4 < r3) {
            r4 = r4 + total;
        }
        a1 = time - r3;
        d = r4 - time;
    }
    if ((u16)d == 0) {
        FLD(a, 0x11BF, u8) = s4;
        p = a + 0x8D0 + ((s16)s4 << 10);
        AddGlobalPositionDelta(a);
        return p + 0x20;
    }
    if ((s16)a1 == 0) {
        FLD(a, 0x11BF, u8) = s2;
        p = a + 0x8D0 + ((s16)s2 << 10);
        AddGlobalPositionDelta(a);
        return p + 0x20;
    }
    blend = (u16)(ONE / (r4 - r3 + 1)) * (s16)a1;
    if ((u16)blend < 0x801) {
        FLD(a, 0x11BF, u8) = s2;
    } else {
        FLD(a, 0x11BF, u8) = s4;
    }
    for (i = 0; (u16)i < 0x20; i++) {
        BlendMatrices((Matrix *)(a + 0x8D0 + ((s16)s2 << 10)) + (u16)i, (Matrix *)(a + 0x8D0 + ((s16)s4 << 10)) + (u16)i,
                      (Matrix *)BlendedPose + (u16)i, (s16)blend);
    }
    AddGlobalPositionDelta(a);
    return BlendedPose + 0x20;
}

/* Draws one character: picks its two values by the selector bytes of `desc`, sets up the matrix (from the
 * 3x3 pose with a translation behind it, or a plain scale when there is none) and hands it on to the
 * drawing code, adding the elapsed time to two counters. */
// 0x80028B88
void DrawMocapCharacter(MocapObj *obj, const u8 *desc, int unused, const u16 *pose)
{
    Matrix m;
    void *prims;
    int i, j;

    RootCounterSamples[0] = GetRCnt(0xF2000001);
    RootCounterSamples[1] = 0;
    if (desc == 0 || desc[6] == 0xFF || desc[7] == 0xFF || obj->f8CC == 0) {
        return;
    }
    obj->f18 = SkeletonTable[desc[6]];
    obj->f1C = WeiTable[desc[7]];
    PushMatrix();
    if (pose == 0) {
        SetIdentityMatrix(&m);
        m.m[0][0] = 0x100;
        m.m[1][1] = 0x100;
        m.m[2][2] = 0x100;
        ScaleMatrixL(&m, &ScaleVectors[obj->scaleIdx * 3]);
    } else {
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                m.m[i][j] = pose[i * 3 + j];
            }
        }
        m.t[0] = ((s32 *)pose)[5];
        m.t[1] = ((s32 *)pose)[6];
        m.t[2] = ((s32 *)pose)[7];
    }
    if (obj->f10D4 == 0xFFFF) {
        CORE_FAIL(MocapSourceName, 2954);
    }
    prims = BuildActorPose(obj, &m);
    if (prims != 0) {
        TimeCounterB += GetRCnt(0xF2000001) - RootCounterSamples[0];
        RootCounterSamples[0] = GetRCnt(0xF2000001);
        RootCounterSamples[1] = 0;
        SkinMocapVertices(prims, obj, desc);
        TimeCounterA += GetRCnt(0xF2000001) - RootCounterSamples[0];
    }
    PopMatrix();
}

/* Returns the flag in D_8006A038 and clears it. */
// 0x80028E08
u8 ConsumeScriptFlag(void)
{
    u8 v = D_8006A038;

    D_8006A038 = 0;
    return v;
}

/* Runs the three queued command bytes of the player's state block (obj + 0x68), clearing each one. */
// 0x80028E18
void RunPlayerCommandQueue(int unused, u8 *obj, s32 *pos)
{
    u8 *info = *(u8 **)(obj + 0x64);
    u8 *state = *(u8 **)(obj + 0x68);
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = QBYTE(state, i);
        int low = cmd & 0xF;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xF9) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] - ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xF8) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] + ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xFA) {
                    ((s16 *)pos)[9] = (((u16 *)pos)[9] + (ANGLE_FULL / 2)) & (ANGLE_FULL - 1);
                }
            } else if (cmd >= 0xE8) {
                ModelEntry *e = GetModelEntry(6);
                e->link &= ~(1 << (cmd & 7));
            } else if (cmd >= 0xE0) {
                ModelEntry *e = GetModelEntry(6);
                e->link |= 1 << (low & 7);
            } else {
                PlaySoundAtPosition(pos, CommandSoundIds[low]);
            }
        } else if (cmd >= 0xD2) {
            PlaySoundAtPosition(pos, CommandSoundIds[low]);
        } else if (cmd == 0x20 || (cmd >= 0x10 && cmd < 0x13)) {
            if (info[0x38 + info[0x27]] != 0) {
                u32 *q = (u32 *)(state + 0x1108);

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = SpawnProjectile(pos, obj, q, info[0x27]);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)GameSlotList[0], r);
                        CountDownSpecialCharge(info);
                    }
                }
            }
        } else if (cmd == 0x1F) {
            SetAllObjectsDeadHitState();
        } else if (cmd == 0x44) {
            PlayerJumpStart(obj, pos);
        } else if (cmd >= 0xD0 && cmd < 0xD2) {
            if (!(*(u32 *)(obj + 0x58) & 0x200)) {
                *(u16 *)state |= 0x1000;
                PlaySoundWithPitchSpread(pos, (*(u32 *)(obj + 0x58) & 1) ? 0x24 : CommandSoundIds[low], 0, 0x96);
            }
        }
        QBYTE(state, i) = 0;
    }
}

/* Same for an enemy/actor: the queue is at obj + 0x38, results go to the flags u16 at 0x86. */
// 0x8002914C
void RunActorCommandQueue(int unused, u8 *obj, s32 *pos)
{
    u8 *state = *(u8 **)(obj + 0x38);
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = QBYTE(state, i);
        int low = cmd & 0xF;
        int attack = 0;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xFB) {
                    SetupEncounter(obj);
                }
            } else if (cmd >= 0xE8) {
                *(u16 *)(obj + 0x86) &= ~(1 << (low - 8));
            } else if (cmd >= 0xE0) {
                *(u16 *)(obj + 0x86) |= 1 << low;
            } else {
                PlaySoundFromSource(obj, CommandSoundIdsB[low]);
            }
        } else if (cmd >= 0xD0) {
            PlaySoundAtPosition(pos, CommandSoundIds[low]);
        } else if (cmd == 0x14 || cmd == 0x40 || (cmd >= 0x10 && cmd < 0x13)) {
            attack = 1;
        } else if (cmd == 0x18) {
            *(u16 *)(obj + 0x86) = 0xFFFF;
        } else if (cmd == 0x17) {
            *(u16 *)(obj + 0x86) = 0;
        }
        if (attack) {
            u16 id = 0x19;

            if (QBYTE(state, i) != 0x14) {
                id = GetEnemyRecordValue(obj);
            }
            if (id != 0xFF) {
                u32 *q = (u32 *)(state + (QBYTE(state, i) == 0x40 ? 0x1148 : 0x1108));

                if (q[0] != 0 || q[1] != 0 || q[2] != 0) {
                    void *r = SpawnProjectile(pos, NULL, q, id);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)GameSlotList[0], r);
                    }
                }
                obj[0x65] = 0x3C;
            }
        }
        QBYTE(state, i) = 0;
    }
}

/* 3 when any of the six objects has bit 0 of its flags set, otherwise 1. */
// 0x800293C0
int GetActorsActiveMode(void)
{
    int i, n = 0;

    for (i = 0; i < 6; i++) {
        if (*(u16 *)(ActorTable + 0x11CC * i) & 1) {
            n++;
        }
    }
    return n > 0 ? 3 : 1;
}

/* Identity matrix (1.0 = ONE), no translation. */
// 0x8002940C
void SetIdentityMatrix(Matrix *m)
{
    m->m[0][0] = ONE;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = ONE;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = ONE;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

/* Rotation about the X axis. */
// 0x80029448
void BuildRotationMatrixX(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][0] = ONE;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[2][0] = 0;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[1][1] = c;
    m->m[1][2] = -s;
    m->m[2][1] = s;
    m->m[2][2] = c;
}

/* Rotation about the Y axis. */
// 0x800294C0
void BuildRotationMatrixY(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][1] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = ONE;
    m->m[1][2] = 0;
    m->m[2][1] = 0;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[0][2] = s;
    m->m[2][0] = -s;
    m->m[0][0] = c;
    m->m[2][2] = c;
}

/* Rotation about the Z axis. */
// 0x80029538
void BuildRotationMatrixZ(int angle, Matrix *m)
{
    int c = COS(angle);
    int s = WAVE(angle);

    m->m[0][2] = 0;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = ONE;
    m->pad = 0;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
    m->m[0][1] = -s;
    m->m[0][0] = c;
    m->m[1][0] = s;
    m->m[1][1] = c;
}

/* Rotation from three angles (a: first, b: middle, c: last); the translation is cleared. */
// 0x800295B0
void BuildRotationMatrixXYZ(int a, int b, int c, Matrix *m)
{
    int cA = COS(a), cB = COS(b), cC = COS(c);
    int sA = WAVE(a), sB = WAVE(b), sC = WAVE(c);
    int acc = MUL(cA, cC);       /* cos a * cos c */
    int acs = MUL(cA, sC);
    int asc = MUL(sA, cC);
    int ass = MUL(sA, sC);
    int bc = MUL(cB, cC);
    int bs = MUL(cB, sC);
    int asb = MUL(asc >> 12, sB);
    int ssb = MUL(ass >> 12, sB);
    int sab = MUL(sA, cB);
    int ccb = MUL(acc >> 12, sB);
    int csb = MUL(acs >> 12, sB);
    int cab = MUL(cA, cB);

    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[2][0] = -sB;
    m->m[0][0] = bc >> 12;
    m->m[1][0] = bs >> 12;
    m->m[2][1] = sab >> 12;
    m->m[1][1] = (acc + ssb) >> 12;
    m->m[0][1] = (asb - acs) >> 12;
    m->m[0][2] = (ass + ccb) >> 12;
    m->m[2][2] = cab >> 12;
    m->m[1][2] = (csb - asc) >> 12;
}

/* Symmetric matrix 1 + k * p * p^T for a vector p of three 16-bit values, scaled by value - ONE. */
// 0x80029750
void BuildSymmetricMatrix(int value, void *extra, Matrix *m)
{
    const s16 *p = (const s16 *)extra;
    int k = value - ONE;
    int e0 = MUL(p[0], k) >> 12;
    int e1 = MUL(p[1], k) >> 12;
    int e2 = MUL(p[2], k) >> 12;
    int p00 = MUL(p[0], e0);
    int p11 = MUL(p[1], e1);
    int p01 = MUL(p[0], e1);
    int p02 = MUL(p[0], e2);
    int p12 = MUL(p[1], e2);
    int p22 = MUL(p[2], e2);

    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
    m->m[1][0] = (u32)p01 >> 12;
    m->m[0][1] = (u32)p01 >> 12;
    m->m[2][0] = (u32)p02 >> 12;
    m->m[0][2] = (u32)p02 >> 12;
    m->m[0][0] = (p00 >> 12) + ONE;
    m->m[1][1] = (p11 >> 12) + ONE;
    m->m[2][1] = (u32)p12 >> 12;
    m->m[1][2] = (u32)p12 >> 12;
    m->m[2][2] = (p22 >> 12) + ONE;
}

/* UNVERIFIED: not verified by difftest (the original runs on the GTE and Unicorn has no COP2; this is plain integer
 * arithmetic with the same rounding and saturation, written from the asm).
 * out = a * b for two rotation + translation matrices: the rotation is a.rot * b.rot (every column goes through the
 * GTE as IR = (a.rot * v) >> 12, saturated to 16 bits); the translation is a.rot * b.t + a.t. The 32 bit translation
 * of b is split into a 15 bit low part and a high part (both with the sign of b.t) because a GTE vector holds only
 * 16 bits: a.rot * hi * 8 + (a.rot * lo >> 12). `out` may be `a` or `b`. */
// 0x80029830
void MultiplyMatricesGte(const Matrix *a, const Matrix *b, Matrix *out)
{
    s16 r[3][3];
    s32 at[3], hi[3], lo[3], col[3];
    int i, j, k;

    for (i = 0; i < 3; i++) {
        at[i] = a->t[i];
        for (j = 0; j < 3; j++) {
            r[i][j] = a->m[i][j];
        }
    }
    for (j = 0; j < 3; j++) {
        for (k = 0; k < 3; k++) {
            col[k] = b->m[k][j];
        }
        for (i = 0; i < 3; i++) {
            long long sum = 0;

            for (k = 0; k < 3; k++) {
                sum += (long long)r[i][k] * col[k];
            }
            sum >>= 12;
            out->m[i][j] = sum > 32767 ? 32767 : (sum < -32768 ? -32768 : (s16)sum);
        }
    }
    for (k = 0; k < 3; k++) {
        s32 v = b->t[k];
        u32 mag = v < 0 ? -(u32)v : (u32)v;

        hi[k] = (s16)(v < 0 ? -(s32)(mag >> 15) : (s32)(mag >> 15));
        lo[k] = v < 0 ? -(s32)(mag & 0x7FFF) : (s32)(mag & 0x7FFF);
    }
    for (i = 0; i < 3; i++) {
        long long h = 0, l = 0;

        for (k = 0; k < 3; k++) {
            h += (long long)r[i][k] * hi[k];
            l += (long long)r[i][k] * lo[k];
        }
        out->t[i] = (s32)(l >> 12) + (s32)h * 8 + at[i];
    }
}
