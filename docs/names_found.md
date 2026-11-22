# Original names found in the ASCII strings

Findings from a scan of all ASCII strings in `SLUS_003.93` and `OVERLAY1-6.OVL`. Nothing here is applied
to `config/symbols/symbol_addrs*.txt` yet: the renaming pass comes after the whole code base is understood. Then use this file
as the starting list. The addresses below are file offsets of the string (EXE offsets include the 0x800 header),
not code addresses; to bind a name to a function, find the `lui/addiu` references to the string
(as `tools/analysis/find_source_anchors.py` does for the `source/*.c` strings).

A string is only a function name when it is used as a task/debug label inside that function. Labels such as
`Add power` are script-command texts, not function names.

## Naming style of the developers

- Functions: **PascalCase, no module prefix**, verb + object: `CreateLift`, `MoveActor`, `SetPlayerStartPoint`,
  `CheckExitWater`, `SendBatCarToPlayer`. Long descriptive names, almost no abbreviations.
- Tasks end with `Task`: `CameraTask`, `PlayerCameraTask`, `RemoteCameraTask`, `EnemyTask`.
- A comma suffix after a task name is probably a stage or state label inside that task:
  `PlayerCameraTask, Initial / SetTarget / follow`, `RemoteCameraTask,display / end`, `MovePlayerActor, Reset`.
- Factories from level data: `Create<Thing>FromChunk` (`CreateObjectFromChunk`, `CreateEnemyFromChunk`).
- Source file names: lower-case or mixed (`RayCone.c`, `bsf_bmc.c`, `nostalga.c`), directory per module
  (`source/core/`, `source/mocap/`, `source/overlayN/`).
- Variable names are almost not visible in strings. Debug field labels only: `StartMinY`, `WX,WZ`, `Power`,
  `Alarm Flags`.

## Function / task name candidates

| Module | Strings |
|---|---|
| EXE, `core/map.c` area | `RemoteCameraTask,display`, `RemoteCameraTask,end`, `CreateObjectFromChunk,camera`, `CreateObjectFromChunk,smoke`, `CreateObjectFromChunk,default` |
| OVL2 `player.c` | `MoveActor`, `MoveActorSimple`, `MoveActorSimpleNonRotNonCollide`, `MovePlayerActor`, `MoveEnemyActor`, `MovePlayerActor, Reset`, `SetPlayerStartPoint`, `CheckExitWater`, `PlayerInVehicle`, `Teleport`, `ForceDuct` |
| OVL2 `cameras.c` | `CameraTask`, `PlayerCameraTask, Initial`, `PlayerCameraTask, SetTarget`, `PlayerCameraTask, follow` |
| OVL2 `vehicle.c` | `CreateLift`, `CreateNewVehicle`, `SendBatCarToPlayer` |
| OVL2 `clues.c` | `CreatePickup`, `GiveWorldPosition` |
| OVL2 `enemies.c` | `CreateEnemyFromChunk`, `EnemyTask 1` |

String offsets in `OVERLAY2.OVL`: MoveActor 0x3ac, SetPlayerStartPoint 0x510, CheckExitWater 0x5f8,
PlayerInVehicle 0x680, Teleport 0x6f4, ForceDuct 0x700, CameraTask 0x18b8, CreateLift 0x1db4,
CreateNewVehicle 0x1e54, SendBatCarToPlayer 0x2080, CreatePickup 0x2690, CreateEnemyFromChunk 0x2a78.

## Level script command texts (debug disassembly of the script interpreter)

Strings the script debugger prints per opcode; a ready list of opcodes and their parameters.
Groups in OVL2 (offsets 0x7e4-0x11b0):
- Player: `Player out of duct, direction %d`, `Player into duct, direction %d`, `Player in car`,
  `Give pickup, collection behav %d, Data1 %d`, `Change level to %d`, `Change player to character %d`,
  `Reset Animation %d`, `Force Anim %d`, `Start Anim %d`, `Frame L:%d, H:%d, wait(...)`, `Loose game`.
- Flow/events: `Never run event`, `Stop event`, `Start event`, `Goto event`, `Wait (%d seconds)`, `Wait (%d frames)`,
  `Wait For mocap slot to be free`, `Use load buffer, type %d, flags %d`, `Set trigger %d timer to %d`,
  `Kill if not chunk (X:%d, Y:%d in chunkmap)`.
- UI/audio: `Display hint message %d for %d 1/10ths of a sec.`, `--End of day--`, `SFX %d, Vol %d`,
  `Play CDDA track %d, Vol`, `Set user defined camera attribute %d to be camera type %d`.
- Debug: `Turn on full debugging`, `Press a key...`, `Debug Marker (%d)`, `Clear/Set/Toggle Flag(%d)`.
- Lifts: `Change lift model to %d`, `Wait until Lift(%d) stops`, `Lift(%d) goes to hgt(%d), spd(%d)`,
  `Kill if lift(%d) not powered`, `Force Lift(%d) to %d, spd(%d)`.
- Objects/pickups/enemies: `Wait until object %d has property %d`, `Damage object %d, behaviour %d, -%d Hit pts`,
  `Is Object %d Powered up`, `Give world position To 3DObject/pickup/enemy (%d)`, `Kill if pickup/enemy %d has property %d`,
  `Wait until pickup/enemy %d has property %d`, `Kill all enemies`.
- The per-type sub-command texts `Add power`, `Sub power`, `Set power`, `Is powered`, `Give world pos`, `Wait till`,
  `Kill if` are repeated in the EXE (`core/map.c`, 0x14744), OVL2 `clues.c` (0x26a0) and `enemies.c` (0x2a98).
  So the script command set is shared by objects, pickups and enemies.
- `Illegal damage move (was doing MC %u, script %u, health %u)` (enemies.c, 0x2a3c).

## Other useful strings

- **Locations with 2-letter codes** (OVL2 gamep1.c, 0x134c-0x1578): Wayne Manor IW, Freeze chase EZ, Snowy Cones IK,
  Observatory IO, Police HQ IQ, Axis Chemicals II, BatComputer IU (days 1-3), Arkham IA, Ice Rink IR, Computer store IT,
  Jewellery store IJ, Diamond Mart ID, Westside Stn IP, Museum IM, Botanical Gdns IG, Blossom St IB, Sewage IS,
  Batcave IC. The codes match the file names `SECT*/I?.MCD`, `*_TPAGE.MCD`, `*_CHUNK.MCD` in the EXE string table.
- **Cheat codes** (OVL2 0x26fc-0x2798): `ALL_WEAPONS`, `BATMAN_SAD`, `GIVE_COMBINES`, `NOSTALGA`, `DAY_JOB`,
  `MMM_DONUT`, `MICROMACHINES`, `BATGIRL_STARKERS`, `ROBIN_KINKY`, `LEVEL_SELECT`, `GIVE_CLUES`, `TEST_1`, `INVINCIBLE`.
  `NOSTALGA` matches `source/overlay4/nostalga.c`.
- **Memory card errors** (OVL6 saveload.c): `NoSaveGame`, `NoSpaceOnCard`, `NotFormatted`, `NoMemory`, `SlotUsed`,
  `SlotFree`, `ChecksumError`, `NotWriteDataHeader`, `NotWriteData`, `NotWriteHeader`, `NotReadDataHeader`,
  `NotReadData`, `NotReadHeader`, `FileNotExists`, `FileExists`, `NotOpen`, `NotCreate`, `NoCardPresent`, `NoError`.
  Very likely enum member names in this order.
- **Camera modes** (OVL2 cameras.c, 0x16d8-0x17d4): `Follow player`, `Over Shoulder`, `behind vehicle`, `Helicam`,
  `Follow bike`, `Follow vehicle`, `JHJ Vehicle`, `Follow far/close/High/Enemy`, `Follow player NS/EW`,
  `Look at feet`, `Watch switch`, `Swimming`, `First person`, `JHJ First`. (`JHJ` is probably a developer's initials.)
- **Debug menu / options** (OVL1 frontend.c, OVL2 gamep1.c): `Show Camera`, `Error rate`, `Hints`, `Frame Lock`,
  `Plot Method`, `Game style`, `Player Panel`, `Display Timings`, `Record debugging`, `Change District`, `Change level`;
  config files `startpt.cfg`, `debug.cfg`, `sound.cfg`.
- **Debug field labels** (OVL2, start of file): `Alarm Flags`, `Time till alarm`, `Alarm length`, `Time into alarm`,
  `Next alarm at`, `WX,WZ`, `StartMinY`, `Power`.
- **Developer name candidates:** none besides `JHJ`; copyright string `(c) 1998 Acclaim Entertainment, Inc.` (OVL1 0x27c).

## Known source files (from assert strings)

`core/`: RayCone, main, strings, psx, map, models, fileio, textures, menus, sfx, ilist, screenfx, movie, loadscr,
overlay, ifffile, mcdfile, fileiocd. `mocap/`: mocap, bsf_bmc. `overlay1/`: frontend, logos, plasma2.
`overlay2/`: player, gamep1, cameras, vehicle, clues, batcomp, enemies. `overlay4/`: nostalga. `overlay5/`: batcomp2.
`overlay6/`: saveload.

## Next steps (later, during the renaming pass)

1. Script that finds the `lui/addiu` references to each name string and prints the containing function (like
   `tools/analysis/find_source_anchors.py`).
2. Rename functions in `config/symbols/symbol_addrs*.txt` (PascalCase, names unique across all modules).
3. Turn the script command texts into an opcode table for the script interpreters (`func_80028E18`, `func_8002914C`).
