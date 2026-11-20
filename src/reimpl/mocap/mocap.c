/* cflags: -fschedule-insns -fno-jump-tables -fno-inline -fno-ipa-pure-const -fno-ipa-cp -fno-ipa-sra -fno-ipa-icf */
/* MAIN 0x80026DAC-0x80028B88: hypothetical source file mocap/mocap.c (guess; extent and name are ours) */

#include "game.h"
#include "gte.h"
#include "reimpl_common.h"
#include "mocap/mocap.h"
#include "core/RayCone.h"
#include "core/asset.h"
#include "core/memory.h"
#include "core/objreaction.h"
#include "core/unpack.h"
#include "mocap/bsf_bmc.h"
#include "mocap/skin.h"
#include "core/debug.h"


GVAR(s16, MaxTimeCounterB); GVAR(s16, MaxTimeCounterA);

GVAR(u32, LastGlobalPosX); GVAR(u32, LastGlobalPosY);

void SwapBytePair(u8 *p);

/* ---- level setup and actor control ------------------------------------------------------------------------------ */
GVAR(RayObj *, MapSelectorObject);       /* the world object of the current map selector */

GVAR(u32, SavedStackPointer);           /* the stack pointer that SetSp returned */

GVAR(u16, AngleTableSize);           /* size of the angle table in bytes */

GVAR(u16, FogFarCurrent); GVAR(u16, FogNearCurrent);

GVAR(u16, FogNear, []); GVAR(u16, FogFar, []); GVAR(u16, DefaultRayLengthScale, []); GVAR(u16, AngleScaleTable, []); /* fog / view values and the angle table */

GVAR(u16, MocapSlotRecords, []);         /* nine entries of 0x28 bytes, the first two halfwords are cleared */

GVAR(u32, RenderCameraPosition, []); GVAR(u32, RenderCameraPositionZ, []); /* camera position */



int SwitchActorAnimation(MocapObj *obj, u32 id, u32 speed);

int SetActorAnimationMovement(MocapObj *a, u32 id, u32 speed);

void ResetAndActivateActor(MocapObj *a);

/* ---- animation lists and the blend step ------------------------------------------------------------------------- */
void LowerComboStep(void);

void BlendMatrices(Matrix *a, Matrix *b, Matrix *out, int weight);

u32 FindAnimationKeySegment(MocapObj *a, u16 *out1, u16 *out2, u16 *out3, u16 *out4);

int FindCEntryInMocapTable(MocapObj *obj);

void AddGlobalPositionDelta(MocapObj *a);

GVAR(Matrix, BlendedPose, [32]);          /* the blended pose: 32 matrices */

/* Three halfwords at byte offset `off` of out = a * (1 - w) + b * w (gpf, then gpl on top of it). */
#define BLEND_HALVES(row)    do {         GTE_MTC2(8, inv);         GTE_MTC2(9, (u16)a->m[row][0]); GTE_MTC2(10, (u16)a->m[row][1]);         GTE_MTC2(11, (u16)a->m[row][2]);         GTE_GPF_PAD();         GTE_MTC2(8, weight);         GTE_MTC2(9, (u16)b->m[row][0]); GTE_MTC2(10, (u16)b->m[row][1]);         GTE_MTC2(11, (u16)b->m[row][2]);         GTE_GPL();         out->m[row][0] = GTE_MFC2(9); out->m[row][1] = GTE_MFC2(10);         out->m[row][2] = GTE_MFC2(11);     } while (0)

#define MUL(a, b) ((s32)((u32)(a) * (u32)(b)))

#define WAVE(angle) ((int)SineTable[(angle) & (ANGLE_FULL - 1)])     /* sine of a 12-bit angle, result scaled by ONE */

#define COS(angle) WAVE((angle) + ANGLE_QUARTER)

/* Command byte queues of the units (three bytes at 0x11BC of the state block) and their interpreters. */
GVAR(const u16, CommandSoundIds, []); GVAR(const u16, CommandSoundIdsB, []); /* sound ids by command nibble */

GVAR(u32, GameSlotList, []);

void PlaySoundWithPitchSpread(const s32 *pos, int sound, int a, int b);

void *SpawnProjectile(const s32 *pos, void *obj, void *queue, int id);       /* overlay function, TODO: name */

void CountDownSpecialCharge(void *obj);                                             /* overlay function, TODO: name */

void PlayerJumpStart(void *obj, const s32 *pos);                             /* overlay function, TODO: name */

void PlaySoundFromSource(void *obj, int sound);

void SetupEncounter(void *obj);                                             /* overlay function, TODO: name */

int GetEnemyRecordValue(void *obj);                                              /* overlay function, TODO: name */

/* The part of an enemy object the command queue uses (the layout of EnemyObj in ovl2.h). */
typedef struct CmdActor {
    u8 pad00[0x38];
    MocapObj *mocap;             /* 0x38 */
    u8 pad3C[0x29];
    u8 f65;                      /* 0x65: set to 0x3C after an attack */
    u8 pad66[0x20];
    u16 f86;                     /* 0x86: ability bit mask */
} CmdActor;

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
    PLAT_STACK_ENTER();
    ClearSeenTiles();
    DrawVisibleCells();
    PLAT_STACK_LEAVE();
}

/* Reads the table of (angle, scale) pairs at AngleScaleTable: remembers the table, the last angle and its size, derives the
 * view distance from the largest scale and the cosine of the last angle, sets the fog and clears nine slots. */
// 0x80026E80
void SetupViewAngleTable(void)
{
    u16 *p = AngleScaleTable;
    s16 maxScale = 0;
    u16 angle;
    s16 scale;
    s16 i;

    P32_SET(ViewAngleTable, p);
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
    FogNearCurrent = FogNear[0];
    FogFarCurrent = FogFar[0];
    HalfViewAngle = angle;
    RayLengthScale = DefaultRayLengthScale[0];
    SetFogNearFar(FogNear[0], FogFar[0], 0x100);
    for (i = 0; i < 9; i++) {
        MocapSlotRecords[i * 0x14 + 1] = 0;
        MocapSlotRecords[i * 0x14] = 0;
    }
}

// 0x80026FAC
void AllocModelLists(void)
{
    P32_SET(ModelIndexLists, AllocMemory(0x2000));
}

/* Frees the model index lists allocated by AllocModelLists. */
// 0x80026FD0
void FreeModelLists(void)
{
    FreeMemory(P32_GET(ModelIndexLists));
    P32_SET(ModelIndexLists, NULL);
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
        MocapObj *a = &ActorTable[i];
        u16 flags = a->flags;

        a->blendLen = 0x400;
        P32_SET(a->anim, 0);
        a->animId = 0xFFFF;
        P32_SET(a->list, 0);
        a->listPos = 0;
        a->speedScale = ONE;
        a->speed = ONE;
        a->f10D0 = 0xFFFF;
        a->f10D2 = 0xFFFF;
        a->blendLeft = 0;
        a->heldIdx = 0xFF;
        a->lastX = 0;
        a->lastY = 0;
        a->flags = flags | 1;
        for (j = 0; j < 3; j++) {
            a->queue[j] = 0;
        }
    }
    for (i = 0; i < 0x164; i++) {
        P32_SET(NChunkTable[i].data, 0);
    }
    for (i = 0; i < 10; i++) {
        WeiTable[i] = 0;
    }
    for (i = 0; i < 10; i++) {
        SkeletonTable[i] = 0;
    }
}

/* Keeps the maximum of the two time counters (they are cleared every call; also while Var(0x0E) is zero). */
// 0x80027184
void KeepMaxTimeCounters(void)
{
    if (GlobalByteTable[VAR_FRAME_AND_3F] == 0) {
        MaxTimeCounterA = 0;
        MaxTimeCounterB = 0;
    }
    if (MaxTimeCounterA < (s16)TimeCounterA) {
        MaxTimeCounterA = TimeCounterA;
    }
    if (MaxTimeCounterB < (s16)TimeCounterB) {
        MaxTimeCounterB = TimeCounterB;
    }
    TimeCounterA = 0;
    TimeCounterB = 0;
}

/* Searches the table behind f8CC (u16 count at +2, 4 byte entries from +8) for an entry that has the letter 'C'
 * in one of its last three bytes; returns the first byte of that entry times 256, 0 if there is none. */
// 0x800271EC
int FindCEntryInMocapTable(MocapObj *obj)
{
    const AnimBody *table = P32_GET(obj->anim);
    int i;

    if (table != 0) {
        int count = table->numKeys;

        for (i = 0; i < count; i++) {
            const AnimKey *e = &table->keys[i];

            if (e->cmd[0] == 'C' || e->cmd[1] == 'C' || e->cmd[2] == 'C') {
                return e->time << 8;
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
                WeiTable[i] = (u32)(uptr)data;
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
                SkeletonTable[i] = (u32)(uptr)data;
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
    P32_SET(NChunkTable[num].data, (AnimChunk *)data);
    NChunkTable[num].unused04 = 0;
    return 0;
}

/* Releases the first active actor (bit 0): clears its movement state and flags and the twelve 16 byte records at +0x10F8
 * (three words each). Returns the actor, 0 if none is active. */
// 0x8002747C
MocapObj *ReleaseFirstActiveActor(void)
{
    s16 i, j;

    for (i = 0; i < 6; i++) {
        MocapObj *a = &ActorTable[i];

        if (a->flags & 1) {
            a->speedScale = ONE;
            a->speed = ONE;
            a->flags = 0;
            P32_SET(a->skeleton, 0);
            a->skin = 0;
            P32_SET(a->anim, 0);
            a->animId = 0xFFFF;
            P32_SET(a->list, 0);
            a->listPos = 0;
            a->animPos = 0;
            a->f10D0 = 0xFFFF;
            a->f10D2 = 0xFFFF;
            a->lastKey = 0xFFFF;
            a->heldIdx = 0xFF;
            a->blendLeft = 0;
            a->blendLen = 0x400;
            a->eventBits = 0;
            a->scaleIdx = 0;
            a->eventDelay = 0xFFFF;
            a->lastX = 0;
            a->lastY = 0;
            a->travelZ = 0;
            for (j = 0; j < 3; j++) {
                a->queue[j] = 0;
            }
            for (j = 0; j < 12; j++) {
                a->pt[j].x = 0;
                a->pt[j].y = 0;
                (a->pt[j].z = 0);
            }
            return a;
        }
    }
    return 0;
}

/* Resets an actor to its initial state. */
// 0x8002760C
void ResetActor(MocapObj *a)
{
    int i;

    a->animId = 0xFFFF;
    a->f10D0 = 0xFFFF;
    a->f10D2 = 0xFFFF;
    a->lastKey = 0xFFFF;
    a->heldIdx = 0xFF;
    a->blendLen = 0x400;
    P32_SET(a->anim, 0);
    P32_SET(a->list, 0);
    a->listPos = 0;
    a->eventBits = 0;
    a->speed = ONE;
    a->lastX = 0;
    a->lastY = 0;
    for (i = 0; i < 3; i++) {
        a->queue[i] = 0;
    }
    a->flags &= 0xFFD5;
}

/* Resets an actor and sets its bit 0 (active). */
// 0x80027688
void ResetAndActivateActor(MocapObj *a)
{
    ResetActor(a);
    a->flags |= 1;
}

/* Resets the six actors of ActorTable. */
// 0x800276C0
void ResetActorSet(void)
{
    s16 i;

    for (i = 0; i < 6; i++) {
        ResetActor(&ActorTable[i]);
    }
}

/* Clears `count` records of NChunkTable from `first` on. */
// 0x8002773C
void ClearActorRecords(u16 first, u16 count)
{
    u16 i;

    for (i = 0; i < count; i++) {
        P32_SET(NChunkTable[first + i].data, 0);
    }
}

/* ---- functions that do not fit their slot with this GCC (linked into the overflow area, see reimpl_build.py) ---- */
// 0x80027784
int NChunkExists(int id)
{
    return P32_GET(NChunkTable[(u16)id].data) != 0;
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
        MocapObj *a = &ActorTable[i];

        if (!(a->flags & 4)) {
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
void SplitActorPositionAccumulators(MocapObj *a, s16 *out)
{
    out[0] = a->accX / 256;
    out[2] = a->accZ / 256;
    a->accX -= out[0] << 8;
    a->accZ -= out[2] << 8;
}

// 0x800278FC
void GetScrollDelta(ScrollObj *obj, ScrollOut *out)
{
    s32 whole = obj->pos / 256;

    out->delta = whole;
    (obj->pos = obj->pos - ((s16)whole << 8));
}

/* Second value of the registered record the u16 at +2 points to, 0 if there is none. */
// 0x80027930
int GetNChunkValue(const MocapObj *m)
{
    const AnimChunk *rec = P32_GET(NChunkTable[m->animId].data);

    return rec != 0 ? rec->value : 0;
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
int SetActorAnimationMovement(MocapObj *a, u32 id, u32 speed)
{
    const AnimChunk *rec = P32_GET(NChunkTable[(u16)id].data);
    int step, len;
    s32 q;

    a->speed = speed;
    step = (s16)(((s16)((s16)rec->body.stepLen / 20) * a->speedScale) / ONE);
    len = (step * (u16)speed) / ONE;
    if (a->flags & 0x2000) {
        q = (s16)(((rec->body.length + 1) << 8) / (s16)len);
        a->stepX = 0;
        a->stepZ = 0;
        a->stepRot = 0x800 / (q + 1);
    } else {
        len = (s16)len;
        a->stepX = ScaleSpeedValue(rec->speedA) * len / 256;
        a->stepZ = ScaleSpeedValue(rec->speedB) * len / 256;
        a->stepRot = 0;
    }
    if ((a->flags & 0x800) && a->animId != 1) {
        a->stepZ += 0x7D0;
    }
    return (s16)len;
}

/* Switches the actor to the animation `id` at `speed`; 0 when it is refused (the current one cannot be interrupted, the
 * id is 0xFFFF / unknown, or the actor is blocked), else 1. */
// 0x80027BE4
int SwitchActorAnimation(MocapObj *obj, u32 id, u32 speed)
{
    MocapObj *a = (MocapObj *)obj;
    int i;

#ifdef PLATFORM_PC
    /* no animation yet: the PS1 reads zeros through NULL (condition false), so just carry on */
    if (P32_GET(obj->anim) != NULL && (s32)(obj->animPos >> 8) < P32_GET(obj->anim)->length && (a->flags & 0x80)) {
#else
    if ((s32)(obj->animPos >> 8) < P32_GET(obj->anim)->length && (a->flags & 0x80)) {
#endif
        return 0;
    }
    if ((u16)id == 0xFFFF) {
        return 0;
    }
    if (!(u16)NChunkExists((u16)id)) {
        return 0;
    }
    if (a->flags & 8) {
        return 0;
    }
    if (a->heldIdx != -1 && a->blendLen > 0) {
        a->blendLeft = a->blendLen;
        a->held[a->heldIdx] = 0xFFFE;
        a->held[1 - a->heldIdx] = 0xFFFF;
    } else {
        a->blendLeft = 0;
        a->f10D0 = 0xFFFF;
        a->f10D2 = 0xFFFF;
    }
    a->animPos = 0;
    a->animId = id;
    P32_SET(obj->anim, &P32_GET(NChunkTable[(u16)id].data)->body);
    SetActorAnimationMovement(a, (u16)id, (u16)speed);
    a->accX = 0;
    a->accRot = 0;
    a->accZ = 0;
    a->lastX = 0;
    a->lastY = 0;
    a->travelZ = 0;
    a->eventBits = 0;
    a->flags = (a->flags & 0xDB27) | 0x20;
    for (i = 0; (s16)i < 3; i++) {
        a->queue[(s16)i] = 0;
    }
    return 1;
}

/* Starts animation `id` at normal speed unless it is already running. Returns the result of SwitchActorAnimation or 0. */
// 0x80027D7C
int StartActorAnimation(MocapObj *a, u32 id)
{
    int r = 0;

    if (a->animId != (u16)id) {
        r = SwitchActorAnimation((MocapObj *)a, (u16)id, ONE) & 0xFFFF;
        P32_SET(a->list, 0);
        a->listPos = 0;
    }
    return r;
}

/* Like StartActorAnimation with a speed; when `id` is already running only the speed changes (SetActorAnimationMovement). */
// 0x80027DC4
int StartActorAnimationAtSpeed(MocapObj *a, u32 id, u32 speed)
{
    if (a->animId != (u16)id) {
        int r = SwitchActorAnimation((MocapObj *)a, (u16)id, (u16)speed) & 0xFFFF;

        P32_SET(a->list, 0);
        a->listPos = 0;
        return r;
    }
    SetActorAnimationMovement(a, a->animId, (u16)speed);
    return 0;
}

/* Sets the animation list of `obj` (called from the player code in OVL2). */
// 0x80027E24
void SetObjectField14(MocapObj *obj, const AnimStep *value)
{
    P32_SET(obj->list, value);
}

/* Starts a list of (animation, speed) pairs (4 bytes each, ended by 0xFFFF). When the list begins with the running
 * animation and goes on, the "continue" flag 0x100 replaces 0x200. The position in the list is kept in +8 / +0x14:
 * as far as the new list agrees with the old one up to the old position, the position stays. Returns the result of
 * SwitchActorAnimation for the first entry (0 if refused or empty). */
// 0x80027E2C
int StartActorAnimationList(MocapObj *a, const AnimStep *list)
{
    const AnimStep *cur;
    const AnimStep *l;
    u16 first;
    int pos, idx, r;

    if (list == 0) {
        return 0;
    }
    first = list[0].id;
    if (first == 0xFFFF) {
        return 0;
    }
    if (list[1].id != 0xFFFF && first == a->animId) {
        u16 flags = a->flags;

        if (flags & 0x200) {
            a->flags = (flags & 0xFDFF) | 0x100;
        }
    }
    cur = P32_GET(a->list);
    pos = 0;
    if (cur->id != 0xFFFF && cur->id == first) {
        idx = a->listPos;
        l = list;
        while (pos < idx) {
            l++;
            cur++;
            pos++;
            if (cur->id == 0xFFFF || cur->id != l->id) {
                break;
            }
        }
    }
    a->listPos = pos;
    P32_SET(a->list, list);
    r = SwitchActorAnimation((MocapObj *)a, list[0].id, list[0].speed);
    if ((u16)r == 0) {
        return 0;
    }
    a->listPos++;
    return (u16)r;
}

/* Starts the movement of a stopped actor: clears the flags that were set while it ran. */
// 0x80027F4C
void StartActorMovement(MocapObj *obj)
{
    MocapObj *a = (MocapObj *)obj;

    if (P32_GET(obj->anim) != 0 && (a->flags & 0x20)) {
        a->eventDelay = 0;
        a->flags &= 0xF727;
        obj->animPos = P32_GET(obj->anim)->length << 8;
    }
}

/* One step of an actor's animation: counts down the timers, advances the animation time by the step length and follows
 * the animation list (flags 0x100 / 0x10 / 0x2) at the end of an animation. Returns 1 when the actor has no
 * animation or was released at the end of its list, else 0 (also when the next entry was started and accepted). */
// 0x80027F9C
int StepActorAnimation(MocapObj *obj)
{
    MocapObj *a = (MocapObj *)obj;
    int started = 0;
    int step, t;
    u32 flags;

    if (P32_GET(obj->anim) == 0) {
        return 1;
    }
    if (!(a->flags & 0x20)) {
        return 1;
    }
    if (a->eventDelay > 0) {
        a->eventDelay = a->eventDelay - 1;
        if (a->eventDelay == 0) {
            a->flags &= 0xF7B7;
        }
    }
    if ((*(u32 *)&a->flags & 0xFFFF0840) == 0x10840) {
        a->flags &= 0xF7FF;
    }
    if (*(u32 *)&a->flags & 0x48) {
        return 0;
    }
    step = (((s16)P32_GET(obj->anim)->stepLen / 20 * a->speedScale) / ONE * a->speed) / ONE;
    if (a->blendLeft > 0) {
        a->blendLeft = a->blendLeft - step;
        if (a->blendLeft < 0) {
            a->blendLeft = 0;
            if (a->f10D0 == 0xFFFE) {
                a->f10D0 = 0xFFFF;
            }
            if (a->f10D2 == 0xFFFE) {
                a->f10D2 = 0xFFFF;
            }
        }
    } else {
        a->animPos += step;
        if (a->flags & 0x2000) {
            ((Actor *)(uptr)(u32)P32_GET(CurrentScene[0])->field38)->rotY += a->stepRot;
        } else {
            a->accX += a->stepX;
            a->accRot += a->stepRot;
            a->accZ += a->stepZ;
        }
        a->travelZ += a->stepZ;
    }
    t = a->animPos >> 8;
    flags = a->flags;
    if (flags & 0x100) {
        u16 next = P32_GET(a->list)[a->listPos].id;

        if (next != 0xFFFF) {
            t = P32_GET(obj->anim)->length;
            started = 1;
        }
        a->flags = flags & 0xFEFF;
    }
    if (t < (s32)P32_GET(obj->anim)->length) {
        return 0;
    }
    flags = a->flags;
    if (flags & 2) {
        a->animPos = 0;
        return 0;
    }
    if (flags & 0x10) {
        a->flags = flags | 8;
        a->animPos = (P32_GET(obj->anim)->length - 1) << 8;
        return 0;
    }
    if (P32_GET(a->list) != 0) {
        u16 pos = a->listPos;
        const AnimStep *e = P32_GET(a->list) + pos;
        u16 id = e->id, speed = e->speed;

        if (id == 0xFFFF) {
            a->listPos = 0;
            P32_SET(a->list, 0);
            a->animId = 0xFFFF;
            a->flags = flags & 0xFFDF;
            return 1;
        }
        a->listPos = pos + 1;
        t = SwitchActorAnimation(obj, id, speed);
        if ((u16)started) {
            a->animPos = FindCEntryInMocapTable(obj);
        }
        return (u16)t == 0;
    }
    a->animId = 0xFFFF;
    a->flags = flags & 0xFFDF;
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
    BLEND_HALVES(1);
    BLEND_HALVES(2);
    GTE_MTC2(8, inv);
    GTE_LWC2(9, &a->t[0]);
    GTE_LWC2(10, &a->t[1]);
    GTE_LWC2(11, &a->t[2]);
    GTE_GPF_PAD();
    GTE_MTC2(8, weight);
    GTE_LWC2(9, &b->t[0]);
    GTE_LWC2(10, &b->t[1]);
    GTE_LWC2(11, &b->t[2]);
    GTE_GPL();
    GTE_SWC2(9, &out->t[0]);
    GTE_SWC2(10, &out->t[1]);
    GTE_SWC2(11, &out->t[2]);
}

/* Executes up to three event bytes packed in `cmds` (low byte first): 0x9n / 0xBn set / clear bit n of the actor's
 * mask (+0x11B8; 0xB also sets MocapComboState = 3), 0xFC / 0xFD set MocapComboState = 1 / 2, 0xFE calls LowerComboStep and sets
 * flag 0x100, 0x41 / 0x42 set / clear flag 0x400, 0x15 / 0x1D / 0x1E set the flags 0x8 / 0x8 (+ a timer) / 0x40 and any other
 * byte is stored in the actor's three byte event slots (+0x11BC). */
// 0x8002847C
void ExecuteActorEventBytes(MocapObj *a, u32 cmds)
{
    u16 n;

    MocapComboState = 0;
    for (n = 0; n < 3; n++) {
        u32 cur = cmds;
        u32 bit = cur & 0xF;
        u32 b = cur & 0xFF;

        cmds >>= 8;
        if ((cur & 0xF0) == 0x90) {
            a->eventBits |= 1 << bit;
        } else if ((cur & 0xF0) == 0xB0) {
            MocapComboState = 3;
            a->eventBits &= ~(1 << bit);
        } else if (b == 0x41) {
            a->flags |= 0x400;
        } else if (b == 0x42) {
            a->flags &= 0xFBFF;
        } else if (b == 0x1D) {
            if (a->animId == 0xE5) {
                a->eventDelay = (u16)GetRandomNumber() % 40 + 0x14;
            } else {
                a->eventDelay = 0x14;
            }
            a->flags |= 8;
        } else if (b == 0x15) {
            a->flags |= 8;
        } else if (b == 0x1E) {
            a->flags |= 0x40;
        } else if (b == 0xFC) {
            MocapComboState = 1;
        } else if (b == 0xFD) {
            MocapComboState = 2;
        } else if (b == 0xFE) {
            LowerComboStep();
            a->flags |= 0x100;
        } else {
            a->queue[n] = b;
        }
    }
}

/* Looks up the keyframe segment for the animation time (+0x10D4 / 256) in the animation record (3 bytes per key from
 * +9, the key times at +8 + 4 * i): *out3 gets the previous key index, *out4 the time of the key found, *out2 and *out1
 * the index of the segment (and index - 1). While the actor blends (+0x11C0 > 0) the outputs are 0, 0, 0 and 0xFFFE; a
 * record without keys (first two halfwords equal) reports the time in all four. Returns the previous key's 3 packed bytes. */
// 0x800286A4
u32 FindAnimationKeySegment(MocapObj *a, u16 *out1, u16 *out2, u16 *out3, u16 *out4)
{
    u32 time = a->animPos >> 8;
    const AnimBody *rec;
    const AnimKey *key;
    u32 cur, prev = 0, t2 = 0, v;
    u16 n, n1;

    if (a->blendLeft > 0) {
        *out2 = 0;
        *out4 = 0;
        *out1 = 0;
        *out3 = 0xFFFE;
        return 0;
    }
    rec = P32_GET(a->anim);
    if (rec->length == rec->numKeys) {
        *out2 = time;
        *out1 = time;
        *out4 = time;
        *out3 = time;
        return 0;
    }
    key = rec->keys;
    cur = key->cmd[0] | (key->cmd[1] << 8) | (key->cmd[2] << 16);
    *out1 = 0;
    *out2 = 0;
    *out4 = 0;
    *out3 = 0;
    do {
        *out3 = t2;
        v = key->cmd[0] | (key->cmd[1] << 8) | (key->cmd[2] << 16);
        t2 = key->time;
        key++;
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

/* While FollowGlobalMotion is 1: adds the change of the two global positions since the last call (/16) to the actor's
 * accumulators and remembers the new positions. */
// 0x800287B4
void AddGlobalPositionDelta(MocapObj *a)
{
    u32 x, y;

    if (FollowGlobalMotion != 1) {
        return;
    }
    x = LastGlobalPosX;
    y = LastGlobalPosY;
    a->accX += (s32)(x - a->lastX) >> 4;
    a->accZ += (s32)(y - a->lastY) >> 4;
    a->lastX = x;
    a->lastY = y;
}

/* Builds the pose of the actor for the current animation time: runs the event bytes when a new key was reached, keeps
 * the two pose caches (+0x8D0 and +0xCD0, 1 KB each, slots named in +0x10D0 / +0x10D2) up to date through
 * BuildBoneMatrices, and blends the two (BlendMatrices per matrix, weights from the time inside the blend span) or
 * returns the single cached pose. `out` is the matrix list handed to BuildBoneMatrices. Returns the pose + 0x20. */
// 0x8002880C
void *BuildActorPose(MocapObj *obj, Matrix *out)
{
    MocapObj *a = (MocapObj *)obj;
    u16 r1, r2, r3, r4;
    u32 cmds, time = obj->animPos >> 8;
    u16 total = P32_GET(obj->anim)->length;
    int s2, s4, i, a1, d, blend;
    s16 slot;
    Matrix *p;

    cmds = FindAnimationKeySegment(a, &r1, &r2, &r3, &r4);
    s4 = -1;
    if (a->lastKey != r3) {
        a->lastKey = r3;
        if (cmds != 0) {
            ExecuteActorEventBytes(a, cmds);
        }
    }
    s2 = -1;
    for (i = 0; (u16)i < 2; i++) {
        u16 held = a->held[(u16)i];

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
            BuildBoneMatrices(P32_GET(a->skeleton), P32_GET(a->anim), r1, out, a->pose[(s16)s2]);
        }
        a->held[(s16)s2] = r3;
    }
    if ((s16)s4 == -1) {
        s4 = 1 - s2;
        if (r4 != 0xFFFE) {
            BuildBoneMatrices(P32_GET(a->skeleton), P32_GET(a->anim), r2, out, a->pose[(s16)s4]);
        }
        a->held[(s16)s4] = r4;
    }
    slot = (u16)a->blendLeft;
    if (slot > 0) {
        d = a->blendLen - slot;
        a1 = (u32)(d >= 0 ? d : d + 0xFF) >> 8;
        r3 = 0;
        d = a->blendLen;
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
        a->heldIdx = s4;
        p = a->pose[(s16)s4];
        AddGlobalPositionDelta(a);
        return p + 1;
    }
    if ((s16)a1 == 0) {
        a->heldIdx = s2;
        p = a->pose[(s16)s2];
        AddGlobalPositionDelta(a);
        return p + 1;
    }
    blend = (u16)(ONE / (r4 - r3 + 1)) * (s16)a1;
    if ((u16)blend < 0x801) {
        a->heldIdx = s2;
    } else {
        a->heldIdx = s4;
    }
    for (i = 0; (u16)i < 0x20; i++) {
        BlendMatrices(&a->pose[(s16)s2][(u16)i], &a->pose[(s16)s4][(u16)i], &BlendedPose[(u16)i], (s16)blend);
    }
    AddGlobalPositionDelta(a);
    return &BlendedPose[1];
}

/* Draws one character: picks its two values by the selector bytes of `desc`, sets up the matrix (from the
 * 3x3 pose with a translation behind it, or a plain scale when there is none) and hands it on to the
 * drawing code, adding the elapsed time to two counters. */
// 0x80028B88
void DrawMocapCharacter(MocapObj *obj, const ModelEntry *desc, int unused, const Matrix *pose)
{
    Matrix m;
    void *prims;
    int i, j;

    (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
    RootCounterSamples[PROF_LOAD].total = 0;
    if (desc == 0 || desc->f6 == 0xFF || desc->f7 == 0xFF || P32_GET(obj->anim) == 0) {
        return;
    }
    P32_SET(obj->skeleton, (const MocapHeader *)(uptr)(u32)SkeletonTable[desc->f6]);
    obj->skin = WeiTable[desc->f7];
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
                m.m[i][j] = pose->m[i][j];
            }
        }
        m.t[0] = pose->t[0];
        m.t[1] = pose->t[1];
        m.t[2] = pose->t[2];
    }
    if (obj->animPos == 0xFFFF) {
        CORE_FAIL(MocapSourceName, 2954);
    }
    prims = BuildActorPose(obj, &m);
    if (prims != 0) {
        TimeCounterB += GetRCnt(0xF2000001) - RootCounterSamples[PROF_LOAD].last;
        (RootCounterSamples[PROF_LOAD].last = GetRCnt(0xF2000001));
        RootCounterSamples[PROF_LOAD].total = 0;
        SkinMocapVertices(prims, obj, desc);
        TimeCounterA += GetRCnt(0xF2000001) - RootCounterSamples[PROF_LOAD].last;
    }
    PopMatrix();
}

/* Returns the flag in MocapComboState and clears it. */
// 0x80028E08
u8 ConsumeScriptFlag(void)
{
    u8 v = MocapComboState;

    MocapComboState = 0;
    return v;
}

/* Runs the three queued command bytes of the player's state block (obj + 0x68), clearing each one. */
// 0x80028E18
void RunPlayerCommandQueue(int unused, Actor *obj, Actor *pos)
{
    ActorDef *info = obj->def;
    MocapObj *state = P32_GET(obj->mocap);
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = state->queue[i];
        int low = cmd & 0xF;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xF9) {
                    pos->rotY = ((u16)pos->rotY - ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xF8) {
                    pos->rotY = ((u16)pos->rotY + ANGLE_QUARTER) & (ANGLE_FULL - 1);
                } else if (cmd == 0xFA) {
                    pos->rotY = ((u16)pos->rotY + (ANGLE_FULL / 2)) & (ANGLE_FULL - 1);
                }
            } else if (cmd >= 0xE8) {
                ModelEntry *e = GetModelEntry(6);
                e->link &= ~(1 << (cmd & 7));
            } else if (cmd >= 0xE0) {
                ModelEntry *e = GetModelEntry(6);
                e->link |= 1 << (low & 7);
            } else {
                PlaySoundAtPosition(&pos->x, CommandSoundIds[low]);
            }
        } else if (cmd >= 0xD2) {
            PlaySoundAtPosition(&pos->x, CommandSoundIds[low]);
        } else if (cmd == 0x20 || (cmd >= 0x10 && cmd < 0x13)) {
            if (info->cnt38[info->b27] != 0) {
                Vec3 *q = &state->pt[1];

                if (q->x != 0 || q->y != 0 || q->z != 0) {
                    void *r = SpawnProjectile(&pos->x, obj, q, info->b27);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)(uptr)(u32)GameSlotList[0], r);
                        CountDownSpecialCharge(info);
                    }
                }
            }
        } else if (cmd == 0x1F) {
            SetAllObjectsDeadHitState();
        } else if (cmd == 0x44) {
            PlayerJumpStart(obj, &pos->x);
        } else if (cmd >= 0xD0 && cmd < 0xD2) {
            if (!(obj->stateFlags & 0x200)) {
                state->flags |= 0x1000;
                PlaySoundWithPitchSpread(&pos->x, (obj->stateFlags & 1) ? 0x24 : CommandSoundIds[low], 0, 0x96);
            }
        }
        state->queue[i] = 0;
    }
}

/* Same for an enemy/actor: the queue is at obj + 0x38, results go to the flags u16 at 0x86. */
// 0x8002914C
void RunActorCommandQueue(int unused, void *obj_, Actor *pos)
{
    CmdActor *obj = (CmdActor *)obj_;
    MocapObj *state = obj->mocap;
    u16 i;

    for (i = 0; i < 3; i++) {
        int cmd = state->queue[i];
        int low = cmd & 0xF;
        int attack = 0;

        if (cmd >= 0xD8) {
            if (cmd >= 0xF0) {
                if (cmd == 0xFB) {
                    SetupEncounter(obj);
                }
            } else if (cmd >= 0xE8) {
                obj->f86 &= ~(1 << (low - 8));
            } else if (cmd >= 0xE0) {
                obj->f86 |= 1 << low;
            } else {
                PlaySoundFromSource(obj, CommandSoundIdsB[low]);
            }
        } else if (cmd >= 0xD0) {
            PlaySoundAtPosition(&pos->x, CommandSoundIds[low]);
        } else if (cmd == 0x14 || cmd == 0x40 || (cmd >= 0x10 && cmd < 0x13)) {
            attack = 1;
        } else if (cmd == 0x18) {
            obj->f86 = 0xFFFF;
        } else if (cmd == 0x17) {
            obj->f86 = 0;
        }
        if (attack) {
            u16 id = 0x19;

            if (state->queue[i] != 0x14) {
                id = GetEnemyRecordValue(obj);
            }
            if (id != 0xFF) {
                Vec3 *q = &state->pt[state->queue[i] == 0x40 ? 5 : 1];

                if (q->x != 0 || q->y != 0 || q->z != 0) {
                    void *r = SpawnProjectile(&pos->x, NULL, q, id);

                    if (r != NULL) {
                        InsertSlotAtFront((void *)(uptr)(u32)GameSlotList[0], r);
                    }
                }
                obj->f65 = 0x3C;
            }
        }
        state->queue[i] = 0;
    }
}

/* 3 when any of the six objects has bit 0 of its flags set, otherwise 1. */
// 0x800293C0
int GetActorsActiveMode(void)
{
    int i, n = 0;

    for (i = 0; i < 6; i++) {
        if (ActorTable[i].flags & 1) {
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
void BuildSymmetricMatrix(int value, const void *extra, Matrix *m)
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
