/* cflags: -fno-inline -fno-ipa-pure-const -fno-ipa-icf -fno-optimize-sibling-calls -fno-tree-switch-conversion -fno-jump-tables -fno-ipa-cp -fno-ipa-sra */
/* OVL2 0x800A2714-0x800A3E10: hypothetical source file overlay2/mission.c (guess; extent and name are ours) - name is a guess */

#include "ovl2.h"
#include "overlay2/mission.h"
#include "core/font.h"
#include "core/unpack.h"
#include "overlay2/events.h"
#include "overlay2/script.h"

// 0x800A2714
/* Marks the current level record as done (bit 0x1000 of its first halfword), moves to the next record (4 bytes on),
 * ends the mission (MissionProgress = 0), counts the missions done in MissionsDone and sets the next mission's time (StoreClockInLevelRecord). */
void FinishCurrentMission(void)
{
    u8 *p = P32_GET(CurrentLevelRecord);

    *(u16 *)p |= 0x1000;
    P32_SET(CurrentLevelRecord, p + 4);
    MissionProgress = 0;
    MissionsDone++;
    StoreClockInLevelRecord();
}

// 0x800A2778
/* Starts a mission for the current level record (unless it is the 0xFF terminator): MissionProgress = 1, the mission time
 * variable Var(0x56) = 40 + random % 30, gets the level state; when both bits 0x44 are set (current level, mission running)
 * it starts script 2 in the world objects; for a level record of kind 6 the time is 30 + 5 * Var(0x8F); ends with ShuffleEventOrder. */
void StartMission(void)
{
    u16 r;

    if (P32_GET(CurrentLevelRecord)[0] != 0xFF) {
        r = GetRandomNumber();
        MissionProgress = 1;
        GlobalByteTable[0x56] = r % 30 + 0x28;
        if ((GetLevelMissionState(CurrentLevelNumber[0]) & 0x44) == 0x44) {
            StartScriptInAllPieces(2);
        }
        if (P32_GET(CurrentLevelRecord)[0] == 6) {
            GlobalByteTable[0x56] = GlobalByteTable[0x8F] * 5 + 0x1E;
        }
        ShuffleEventOrder();
    }
}

// 0x800A286C
/* Level number of the current mission: byte 4 of the level record while a mission runs, otherwise byte 0. */
u16 GetCurrentMissionLevel(void)
{
    if (MissionProgress != 0) {
        return P32_GET(CurrentLevelRecord)[4];
    }
    return P32_GET(CurrentLevelRecord)[0];
}

// 0x800A28B0
/* Maps the mission level (GetCurrentMissionLevel) to a table byte MissionTableBytes[level]; 0xFF stays 0xFF. */
u8 GetMissionLevelTableByte(void)
{
    u16 lv = GetCurrentMissionLevel();

    if (lv == 0xFF) {
        return 0xFF;
    }
    return MissionTableBytes[lv];
}

// 0x800A28EC
/* Table byte MissionTableBytes[level] of the current record when a mission runs (MissionProgress != 0) and the record is not the 0xFF
 * terminator, otherwise 0xFF. */
u8 GetMissionTableByte(void)
{
    u8 lv;

    if (MissionProgress == 0) {
        return 0xFF;
    }
    lv = P32_GET(CurrentLevelRecord)[0];
    if (lv == 0xFF) {
        return 0xFF;
    }
    return MissionTableBytes[lv];
}

// 0x800A2930
/* Looks the level up in the 24 entry table MissionLevelTableRound0 (4 bytes per entry, byte 0 = level); on a hit with a valid pair
 * (byte 2 not -1) stores the signed bytes 2 and 3 in *a and *b and returns 1, otherwise returns 0 (*a = *b = 0). */
u16 LookupLevelPair(u32 level, u16 *a, u16 *b)
{
    int i = 0;
    int found = -1;
    u8 *t = (u8 *)MissionLevelTableRound0;
    u8 *e;

    level &= 0xFFFF;
    *a = 0;
    *b = 0;
    do {
        if (level == t[(u16)i * 4]) {
            found = i;
            break;
        }
        i++;
    } while ((u16)i < 0x18);
    if ((s16)found == -1) {
        return 0;
    }
    e = t + (s16)found * 4;
    if ((s8)e[2] == -1) {
        return 0;
    }
    *a = (s8)e[2];
    *b = (s8)e[3];
    return 1;
}

// 0x800A29E4
/* Converts the game clock (ClockHours * 120 + ClockMinutes * 2 + Var(0x56) half seconds) into the time of the current
 * level record: byte 2 = minutes (t / 120), byte 3 = seconds ((t / 2) % 60). */
void StoreClockInLevelRecord(void)
{
    u32 t = ClockMinutes * 2 + ClockHours * 120 + GlobalByteTable[VAR_MISSION_COUNTDOWN];

    P32_GET(CurrentLevelRecord)[2] = t / 120;
    P32_GET(CurrentLevelRecord)[3] = (t >> 1) % 60;
}

// 0x800A2A68
/* Advances the game clock by a (in 1/60 s ticks): ClockTicks ticks, ClockSeconds seconds, ClockMinutes minutes, ClockHours
 * hours (setting bits 0x22 of GameStateFlags after 12 hours). Whenever a second (resp. minute) passes it counts the two byte
 * timers Var(0x20) / Var(0x1E) down; the mission countdown Var(0x56) runs per second, then the mission is started
 * (StartMission) when it reaches 0, while a running mission (MissionProgress) counts up to 0xFE and ends with bit 0x800 of
 * the record set (FinishCurrentMission) when the level state has bit 8. Stores the level state in LevelState and returns 1 when
 * a second boundary was passed at a point that counts, else 0. */
u16 AdvanceGameClock(int a)
{
    u16 s1 = 0;
    u16 min = 0;
    u16 t;
    u8 old;
    u8 c5;
    u8 c2;
    u32 st;

    t = ClockTicks + a;
    ClockTicks = t;
    if ((u16)t >= 0x3C) {
        ClockTicks = t - 0x3C;
        old = ClockSeconds;
        ClockSeconds = old + 1;
        if (old < 0x1E) {
            s1 = !((u8)(old + 1) < 0x1E);
        }
        if ((u8)(old + 1) >= 0x3C) {
            s1 = 1;
            c5 = ClockMinutes;
            ClockSeconds = old - 0x3B;
            ClockMinutes = c5 + 1;
            min = 1;
            if ((u8)(c5 + 1) >= 0x3C) {
                u8 c4 = ClockHours;

                ClockMinutes = c5 - 0x3B;
                ClockHours = c4 + 1;
                if ((u8)(c4 + 1) >= 0xC) {
                    GameStateFlags[0] |= 0x22;
                }
            }
        }
    }
    if (s1 != 0) {
        if (GlobalByteTable[VAR_TIMER_HALF0] != 0) {
            GlobalByteTable[VAR_TIMER_HALF0]--;
        }
        if (GlobalByteTable[VAR_TIMER_HALF1] != 0) {
            GlobalByteTable[VAR_TIMER_HALF1]--;
        }
        if (min != 0) {
            if (GlobalByteTable[VAR_TIMER_MINUTE0] != 0) {
                GlobalByteTable[VAR_TIMER_MINUTE0]--;
            }
            if (GlobalByteTable[VAR_TIMER_MINUTE1] != 0) {
                GlobalByteTable[VAR_TIMER_MINUTE1]--;
            }
        }
        c2 = MissionProgress;
        if (c2 == 0) {
            if (GlobalByteTable[VAR_MISSION_COUNTDOWN] != 0) {
                GlobalByteTable[VAR_MISSION_COUNTDOWN]--;
            }
            if (min != 0) {
                StoreClockInLevelRecord();
            }
            if (P32_GET(CurrentLevelRecord)[0] != 0xFF && GlobalByteTable[VAR_MISSION_COUNTDOWN] == 0) {
                StartMission();
            }
        } else {
            if (c2 < 0xFE) {
                MissionProgress = c2 + 1;
            }
            st = GetLevelMissionState(CurrentLevelNumber[0]);
            if ((st & 0x44) == 0x44) {
                StartScriptInAllPieces(4);
            }
            if (st & 8) {
                *(u16 *)P32_GET(CurrentLevelRecord) |= 0x800;
                FinishCurrentMission();
            }
        }
    }
    LevelState = GetLevelMissionState(CurrentLevelNumber[0]);
    return s1;
}

// 0x800A2D10
/* Per frame update of the game variables: measures the frames since the last call (VSync(-1), clamped to 1..5) into
 * Var(0x11), steps the counters Var(0x10) (masked copies in Var(0x0A)..AF), fills Var(0..7) with random numbers of
 * 2, 3, 4, 5, 6, 7 and 8 bits (Var(7) only when Var(0x0D) is 0), builds the sine tables Var(0x14)..B7 (sine / 34 - 128) and
 * Var(0x18)..BB (sine / 128 - 128) from the counter, advances the game clock when `tick` is set (AdvanceGameClock) and, when a
 * second passed in the levels 0, 0x10, 0x11, counts the timers Var(0xA7)..Var(0xBA) down; then refreshes the level state,
 * copies the record flags to Var(0x2C) and starts the record's level when it is the 0xFF record that is not done yet. */
void UpdateGameVariables(u32 tick)
{
    int now;
    int d;
    u32 b0;
    u32 a0;
    u16 r;
    u8 *p;
    u16 h;

    RandomTimeStampPrev = RandomTimeStamp;
    now = VSync(-1);
    d = now - RandomTimeStampPrev;
    RandomTimeStamp = now;
    if (d >= 6) {
        d = 5;
    } else if (d <= 0) {
        d = 1;
    }
    GlobalByteTable[0x11] = d;
    b0 = GlobalByteTable[VAR_FRAME_COUNTER] + 1;
    GlobalByteTable[VAR_FRAME_AND_3] = b0 & 3;
    GlobalByteTable[VAR_FRAME_AND_7] = b0 & 7;
    GlobalByteTable[VAR_FRAME_AND_F] = b0 & 0xF;
    GlobalByteTable[VAR_FRAME_AND_1F] = b0 & 0x1F;
    GlobalByteTable[VAR_FRAME_AND_3F] = b0 & 0x3F;
    GlobalByteTable[VAR_FRAME_AND_7F] = b0 & 0x7F;
    GlobalByteTable[VAR_FRAME_COUNTER] = b0;
    GlobalByteTable[0] = GetRandomNumber() & 3;
    GlobalByteTable[1] = GetRandomNumber() & 7;
    GlobalByteTable[2] = GetRandomNumber() & 0xF;
    GlobalByteTable[3] = GetRandomNumber() & 0x1F;
    GlobalByteTable[4] = GetRandomNumber() & 0x3F;
    GlobalByteTable[5] = GetRandomNumber() & 0x7F;
    GlobalByteTable[6] = GetRandomNumber();
    if (GlobalByteTable[VAR_FRAME_AND_1F] == 0) {
        GlobalByteTable[7] = GetRandomNumber();
    }
    a0 = (b0 & 0xFF) << 7;
    GlobalByteTable[VAR_SINE_FINE0] = SineTable[a0 & 0xFFF] / 34 - 0x80;
    GlobalByteTable[VAR_SINE_FINE1] = SineTable[(a0 + 0x400) & 0xFFF] / 34 - 0x80;
    GlobalByteTable[VAR_SINE_FINE2] = SineTable[(a0 + 0x800) & 0xFFF] / 34 - 0x80;
    GlobalByteTable[VAR_SINE_FINE3] = SineTable[(a0 + 0xC00) & 0xFFF] / 34 - 0x80;
    GlobalByteTable[VAR_SINE_WATER0] = SineTable[a0 & 0xFFF] / 128 - 0x80;
    GlobalByteTable[VAR_SINE_WATER1] = SineTable[(a0 + 0x400) & 0xFFF] / 128 - 0x80;
    GlobalByteTable[VAR_SINE_WATER2] = SineTable[(a0 + 0x800) & 0xFFF] / 128 - 0x80;
    GlobalByteTable[VAR_SINE_WATER3] = SineTable[(a0 + 0xC00) & 0xFFF] / 128 - 0x80;
    r = 0;
    if ((u16)tick != 0) {
        r = AdvanceGameClock(GlobalByteTable[0x11]);
    }
    if (r != 0) {
        u8 lv = CurrentLevelNumber[0];

        if (lv == 0 || (u32)(lv - 0x10) < 2) {
            for (p = CurrentLevelNumber + 0x80; p < CurrentLevelNumber + 0x94; p++) {
                if (*p != 0) {
                    *p = *p - 1;
                }
            }
        }
    }
    UpdateLevelState();
    if (LevelState & 0x10) {
        GlobalByteTable[0x2C] = *(u16 *)P32_GET(CurrentLevelRecord);
    } else {
        GlobalByteTable[0x2C] = 0;
    }
    h = *(u16 *)P32_GET(CurrentLevelRecord);
    if ((h & 0xFF) == 0xFF && !(h & 0x1000) && !(GameStateFlags[0] & 0x80)) {
        int type;
        u8 rd = AreaVariant[0];

        if (rd == 1) {
            type = 1;
        } else if (rd == 2) {
            type = 8;
        } else {
            type = 4;
        }
        *(u16 *)P32_GET(CurrentLevelRecord) |= 0x1000;
        ChangeSpawnKindWithFade(type);
    }
}

// 0x800A3190
/* Recomputes the level state LevelState for the current level (GetLevelMissionState). */
void UpdateLevelState(void)
{
    LevelState = GetLevelMissionState(CurrentLevelNumber[0]);
}

// 0x800A31C0
/* Tests whether the range [a, a + len] lies inside the mission progress window: the window ends at the mission counter
 * MissionProgress (0 when state bit 0 is set, 0xFF when bit 1 is set); returns 1 when a <= end and a + len >= end, else 0. */
u16 IsInMissionProgressWindow(u32 a, u32 len)
{
    u32 st = LevelState;
    u32 end = MissionProgress;

    if (st & 1) {
        end = 0;
    }
    end &= 0xFFFF;
    if (st & 2) {
        end = 0xFF;
        end &= 0xFFFF;
    }
    a &= 0xFFFF;
    if (end < a) {
        return 0;
    }
    return !((int)(a + (len & 0xFFFF)) < (int)end);
}

// 0x800A3218
/* Shuffles the level table MissionLevelTableRound0 (4 byte entries): 24 times picks two entries lo + rand % (hi - lo) that are different,
 * inside the 24 entries, not already swapped as that pair and neither marked with bit 0x2000, and swaps them (halfword 0 and
 * bytes 2, 3). */
void ShuffleLevelTable(u32 lo, u32 hi)
{
    u32 seenA[24];
    u32 seenB[24];
    u8 *t = (u8 *)MissionLevelTableRound0;
    u32 n;
    u32 i;
    u32 j;
    u32 a;
    u32 b;

    hi &= 0xFFFF;
    n = hi - (lo & 0xFFFF);
    for (i = 0; i < 24; i++) {
        seenA[i] = 0;
        seenB[i] = 0;
    }
    for (i = 0; i < 24; i++) {
        u16 r1 = GetRandomNumber();
        u16 r2;

        a = r1 % n + (lo & 0xFFFF);
        r2 = GetRandomNumber();
        b = r2 % n + (lo & 0xFFFF);
        if (a < 0x18 && b < 0x18 && a != b) {
            u16 ok = 1;

            for (j = 0; j < 24; j++) {
                if (a == seenA[j] && b == seenB[j]) {
                    ok = 0;
                }
            }
            if (ok && !(*(u16 *)(t + a * 4) & 0x2000) && !(*(u16 *)(t + b * 4) & 0x2000)) {
                u8 *ea = t + a * 4;
                u8 *eb = t + b * 4;
                u16 h1;
                u16 h2;
                u8 c2;
                u8 c3;

                seenA[i] = a;
                seenB[i] = b;
                h1 = *(u16 *)ea;
                h2 = *(u16 *)eb;
                c2 = eb[2];
                c3 = eb[3];
                *(u16 *)eb = h1;
                eb[2] = ea[2];
                eb[3] = ea[3];
                *(u16 *)ea = h2;
                ea[2] = c2;
                ea[3] = c3;
            }
        }
    }
}

// 0x800A33D4
/* Resets the whole game progress for a new game: clears Var(0..0xFF) and the flag words, seeds the random time stamps
 * RandomTimeStamp / RandomTimeStampPrev with VSync(-1), sets the current level to 0xFF with EffectModeBits = 0x41, clears the game clock and
 * the state flags, clears the three per level tables (halfword LevelStateBits, byte LevelVisitCounts, 5 bytes LevelProgressBytes per level, 33
 * levels), shuffles three groups of the level table (0..6, 8..13, 15..22) and starts at level 2 with the first level record
 * and a random countdown Var(0x56) = 40 + rand % 20 (Var(0x57) = 20). */
void ResetGameProgress(void)
{
    s16 i;
    s16 j;
    int t;
    u16 r;

    for (i = 0; i < 0x100; i++) {
        GlobalByteTable[i] = 0;
    }
    for (i = 0; i < 8; i++) {
        MarkedBitSet[i] = 0;
    }
    t = VSync(-1);
    RandomTimeStamp = t;
    RandomTimeStampPrev = t;
    EffectModeBits[0] = 0x41;
    CurrentLevelNumber[0] = 0xFF;
    ClockTicks = 0;
    ClockSeconds = 0;
    ClockMinutes = 0;
    ClockHours = 0;
    GameStateFlags[0] = 0;
    for (i = 0; i < 0x21; i++) {
        LevelStateBits[i] = 0;
        LevelVisitCounts[i] = 0;
        for (j = 0; j < 5; j++) {
            LevelProgressBytes[i * 5 + j] = 0;
        }
    }
    ShuffleLevelTable(0, 7);
    ShuffleLevelTable(8, 0xE);
    ShuffleLevelTable(0xF, 0x17);
    P32_SET(CurrentLevelRecord, (u8 *)MissionLevelTableRound0);
    MissionProgress = 0;
    r = GetRandomNumber();
    GlobalByteTable[VAR_MISSION_LIMIT] = 0x14;
    CurrentLevelNumber[0] = 2;
    EffectModeBits[0] = 0;
    GlobalByteTable[VAR_MISSION_COUNTDOWN] = r % 20 + 0x28;
    StoreClockInLevelRecord();
}

// 0x800A35E4
/* Resets the mission variables and flags for a level: clears Var(0x3C..0x4F) and Flag(0x3C..0x4F), for level 0 and the
 * levels 0x10 / 0x11 also Var(0xA7..0xBA); for a level other than 0xFF copies 5 bytes of LevelProgressBytes[level * 5] to CurrentLevelProgress
 * and sets or clears Flag(0x50..0x5F) from the bits of the halfword LevelStateBits[level]; finally Var(0x55) =
 * LevelVisitCounts[level]. */
void ResetLevelMissionVars(u32 level)
{
    s16 i;

    for (i = 0x3C; i < 0x50; i++) {
        GlobalByteTable[i] = 0;
    }
    for (i = 0x3C; i < 0x50; i++) {
        MarkedBitSet[i / 32] &= ~(1 << (i & 0x1F));
    }
    if ((u16)level == 0 || (u16)(level - 0x10) < 2) {
        for (i = 0xA7; i < 0xBB; i++) {
            GlobalByteTable[i] = 0;
        }
    }
    if ((u16)level != 0xFF) {
        for (i = 0; i < 5; i++) {
            CurrentLevelProgress[i] = LevelProgressBytes[(u16)level * 5 + i];
        }
        for (i = 0; i < 0x10; i++) {
            if ((LevelStateBits[(u16)level] >> i) & 1) {
                MarkedBitSet[(i + 0x50) / 32] |= 1 << ((i + 0x50) & 0x1F);
            } else {
                MarkedBitSet[(i + 0x50) / 32] &= ~(1 << ((i + 0x50) & 0x1F));
            }
        }
    }
    GlobalByteTable[VAR_LEVEL_VISITS] = LevelVisitCounts[(u16)level];
}

// 0x800A3804
/* Stores the state of a level that was just left: for a level other than 0xFF, when the level state has both bits 0x50 the
 * record is finished (FinishCurrentMission, SetCurrentLevelId(1)); copies the 5 bytes CurrentLevelProgress to LevelProgressBytes[level * 5], rebuilds
 * the halfword LevelStateBits[level] from Flag(0x50..0x5F) and counts the visits LevelVisitCounts[level] up to 0xFF. */
void StoreLeftLevelState(u32 level)
{
    u16 i;
    u16 s0 = level;

    if (s0 != 0xFF) {
        if ((GetLevelMissionState(s0) & 0x50) == 0x50) {
            FinishCurrentMission();
            SetCurrentLevelId(1);
        }
        for (i = 0; i < 5; i++) {
            LevelProgressBytes[s0 * 5 + i] = CurrentLevelProgress[i];
        }
        LevelStateBits[s0] = 0;
        for (i = 0; i < 0x10; i++) {
            if (MarkedBitSet[(i + 0x50) / 32] & (1 << ((i + 0x50) & 0x1F))) {
                LevelStateBits[s0] |= 1 << i;
            }
        }
        if (LevelVisitCounts[s0] < 0xFF) {
            LevelVisitCounts[s0]++;
        }
    }
}

// 0x800A395C
/* Sets the state flags 0xC0 in GameStateFlags in round 2, otherwise 0x88. */
void SetRoundStateFlags(void)
{
    if (AreaVariant[0] == 2) {
        GameStateFlags[0] |= 0xC0;
    } else {
        GameStateFlags[0] |= 0x88;
    }
}

// 0x800A39A0
/* Script command: sets the round state flags (SetRoundStateFlags), goes on with the next command (3). */
int ScriptSetRoundStateFlags(const ScriptCmd *cmd, Fsm *f)
{
    SetRoundStateFlags();
    return 3;
}

// 0x800A39C0
/* Script command: switches the main loop to state 7, sets the state flags 0x22 in GameStateFlags, returns 3. */
int ScriptEnterState7(const ScriptCmd *cmd, Fsm *f)
{
    GameState = 7;
    GameStateFlags[0] |= 0x22;
    return 3;
}

// 0x800A39E8
/* Script condition: returns 3 (go on) when the level in byte 1 of the command has both state bits 0x41, otherwise 1 (wait). */
int ScriptWaitLevelState(const ScriptCmd *cmd, Fsm *f)
{
    if ((GetLevelMissionState(cmd->a) & 0x41) == 0x41) {
        return 3;
    }
    return 1;
}

// 0x800A3A20
/* Debug status line of the game state: when the flag is set and the pad shows none of the wanted buttons it advances the
 * clock (AdvanceGameClock: 20 ticks, 10 times 60 ticks) and, unless a button of PadPorts[0].maskB[BTN_SQUARE] is held, sets the round state
 * flags; then prints the state bits of the current level and the clock, mission and record values with two sprintf calls and
 * draws the text at (16, 170). */
void DrawGameStateDebugLine(int flag)
{
    char buf[0x20];
    char out[0x80];
    u32 st;
    s16 i;
    const char *s1;
    const char *s2;
    const char *s3;
    const char *s4;
    const char *s5;

    if ((u16)flag != 0) {
        if (!(PadHeldState[0] & PadPorts[0].maskB[BTN_L1])) {
            AdvanceGameClock(0x14);
        }
        if (!(PadHeldState[0] & PadPorts[0].maskB[BTN_L2])) {
            for (i = 0; i < 10; i++) {
                AdvanceGameClock(0x3C);
            }
        }
        if (!(PadButtons[0] & PadPorts[0].maskB[BTN_SQUARE])) {
            SetRoundStateFlags();
        }
    }
    st = GetLevelMissionState(CurrentLevelNumber[0]);
    s1 = (st & 1) ? AlarmFlagBText : EmptyText;
    s2 = (st & 2) ? AlarmFlagAText : EmptyText;
    s3 = (st & 4) ? AlarmFlagDText : EmptyText;
    s4 = (st & 0x10) ? AlarmText : EmptyText;
    s5 = (st & 0x40) ? HereText : EmptyText;
    sprintf(buf, AlarmFlagsFormat, s1, s2, s3, s4, s5);
    sprintf(out, AlarmDebugFormat, AreaVariant[0], ClockHours, ClockMinutes, ClockSeconds, (u16)st, buf,
            (GameStateFlags[0] & 0x80) ? CompleteText : FailText, (GameStateFlags[0] & 0x40) ? WinText : EmptyText, GlobalByteTable[VAR_MISSION_COUNTDOWN],
            GlobalByteTable[VAR_MISSION_LIMIT], MissionProgress, (s8)P32_GET(CurrentLevelRecord)[2], (s8)P32_GET(CurrentLevelRecord)[3]);
    DrawText(0xFF, 0x10, 0xAA, out);
}

// 0x800A3CB0
/* Copies the game progress between the variables and a save buffer: Var table (0x100 bytes at +0xE18), flags (+0xF18), the
 * per level tables (+0xF5A, +0xF9C, +0xF38), the level table MissionLevelTableRound0 (+0x11AC), StartPosX (+0x12B8) and with mode 1 (save)
 * also RememberedBatcompId (+0x12C4), the state flags (+0x12AC), the level record index (+0x12B0) and NostalgiaHighScore (+0x12B4); mode 0
 * restores them. */
void CopyGameProgress(u8 *buf, u32 mode)
{
    SaveSlot *s = (SaveSlot *)buf;

    mode &= 0xFFFF;
    CopyBuffer(GlobalByteTable, s->vars, 0x100, mode);
#ifdef PLATFORM_PC
    /* These shared variables live outside the hosted script variable table. */
    CopyBuffer(AreaVariant, &s->playDay, sizeof(s->playDay), mode);
    if (mode != 0) {
        s->vars[VAR_CURRENT_LEVEL] = CurrentLevelNumber[0];
        s->vars[VAR_CHARACTER] = EffectModeBits[0];
        s->pad0E12[0] = 'P';
        s->pad0E12[1] = 'C';
    } else if ((s->pad0E12[0] == 'P' && s->pad0E12[1] == 'C') ||
               s->vars[VAR_CURRENT_LEVEL] != 0 || s->vars[VAR_CHARACTER] != 0) {
        /* Older PC slots left both bytes zero. Keep the startup defaults for those slots. */
        if (s->vars[VAR_CURRENT_LEVEL] < 33) {
            CurrentLevelNumber[0] = s->vars[VAR_CURRENT_LEVEL];
        }
        if ((s->vars[VAR_CHARACTER] & 3) < 3) {
            EffectModeBits[0] = s->vars[VAR_CHARACTER];
        }
    }
#endif
    CopyBuffer(MarkedBitSet, s->markedBits, 0x20, mode);
    CopyBuffer(LevelStateBits, s->levelStateBits, 0x42, mode);
    CopyBuffer(LevelProgressBytes, s->levelProgress, 0xA5, mode);
    CopyBuffer(LevelVisitCounts, s->levelVisits, 0x21, mode);
    CopyBuffer(MissionLevelTableRound0, s->missionLevels, 0x60, mode);
    CopyBuffer(&StartPosX, s->startPos, 0xC, mode);
    if (mode != 0) {
        s->d1BA8 = RememberedBatcompId;
        s->stateFlags = GameStateFlags[0];
        s->levelRecordIndex = ((u8 *)P32_GET(CurrentLevelRecord) - (u8 *)MissionLevelTableRound0) >> 2;
        s->nostalgiaScore = NostalgiaHighScore;
    } else {
        RememberedBatcompId = s->d1BA8;
        GameStateFlags[0] = s->stateFlags;
        P32_SET(CurrentLevelRecord, (u8 *)MissionLevelTableRound0 + (s->levelRecordIndex << 2));
        NostalgiaHighScore = s->nostalgiaScore;
    }
}
