[Index](README.md)

# Other forms in the archives

- `FORM GFXC` and `FORM ZOOM`: Batcomputer pictures, see [batcomputer_pictures.md](batcomputer_pictures.md).
- Raw sub files documented elsewhere: `NMES` ([map_records.md](map_records.md)), `CMAP` / `TINT` ([world_grid.md](world_grid.md)),
  `CLU1..3` ([clue_records.md](clue_records.md)).

## Vehicle table `VCFG` (`INGAME.MCD`) **[code][disc]**

Loaded by `VehicleHandler` (0x800B26A0, `ovl2_vehicle.c`): the sub file `VCFG` of asset entry 0 must hold at least 0x280 bytes, which are
copied to `D_800D2B28`. The file is one sector (2048 bytes); the bytes after 0x280 are zero. **20 records of 32 bytes**, one per vehicle
kind; `func_800AC034` (0x800AC034) creates a vehicle of kind `k` (0 = the default kind of the level) from record `k` and copies the fields
into the vehicle object (offsets in the last column):

| Offset | Size | Field | Use |
|--------|------|-------|-----|
| 0x00 | u32 | f00 | -> obj+0xF8 (records 6-19: 0x12000, 0..5 differ; 16.16 style value) |
| 0x04 | u32 | f04 | -> obj+0xFC (records 6-19: 0xF000) |
| 0x08 | u16 | f08 | -> obj+0x100 |
| 0x0A | u16 | f0A | -> obj+0x102 |
| 0x0C | u16 | f0C | -> obj+0xF4 |
| 0x0E | u16 | model | -> obj+0xE4: **model number** of the vehicle (0x1E..0x2F; 0 in records 0-5, the player's vehicles, where the model is chosen by the character). 0x28, 0x29, 0x2B set object flag 1 |
| 0x10 | s16 | speedA | -> obj+0xE6; also a start speed: `obj+0xE8 = value << 12` plus a constant (`ovl2_vehicle.c`, 0x4C000 / 0x19000 / -0x4C000 by situation) |
| 0x12 | s16 | speedB | **Top speed**: `obj+0xE8 = ((value << 9) / 20) << 12` |
| 0x14 | u16 | f14 | -> obj+0xEC |
| 0x16 | u16 | f16 | -> obj+0xEE |
| 0x18 | u16 | f18 | -> obj+0xF0 |
| 0x1A | u16 | f1A | -> obj+0xF2 |
| 0x1C | u16 | f1C | -> obj+0xF6; also returned by `func_800AB384` for the object's kind |
| 0x1E | u16 | - | 0 in all records |

The meaning of the plain copies (obj+0xEC..0x102) is in the vehicle state code, not traced field by field **TODO**.

## Raw files on the disc

- `MISC/DEMOn.BIN` (n = 1..12, 1024 bytes each): recorded pad input of the attract mode **[code + disc]**
  (`func_80043848`, `func_80043DE0` record, `func_80043EF0` replay in `text_8003FF00.c`; checked on all 12 files).
  The file is an array of 256 entries of 4 bytes:

  | Offset | Type | Field |
  |--------|------|-------|
  | +0 | u16 | `buttons`, active low as the pad reports them (`0xFFFF` = nothing pressed) |
  | +2 | u16 | `count`, number of frames this state is held |

  Entry 0 is the leading run (always `0xFFFF`, e.g. 0x1C frames of no input in DEMO1) and is played like every other entry.
  Unused entries are `{0xFFFF, 0}` (recording starts by filling the buffer with them). Used entries: 25..149 per file, 434..806 frames in total.
  Recording (Core_State 0xD, buffer of 0x400 bytes, port 0 only): when the pad word equals the previous one the count of the current entry
  grows, otherwise a new entry is started. Replay (Core_State 0xC, port 0 only, while `D_80069D8A != 0`): the recorded word replaces the real
  pad word only while the real pad is idle (`0xFFFF`); any real button press is replaced by `0xFFF7` (Start) and ends the demo.
  Each entry is replayed for `count` frames, then the next one is taken. The attract mode stops after 0x12C1 frames at the latest.
  The build also names `DEMO1E..DEMO12E.BIN` (asset table entries 97..108; not on this disc, and the code reads only the first set).
- Demo scene table `D_80061C48` (EXE, 12 records of 5 bytes, indexed by `D_80069D8C`, which advances modulo 12 after each demo):
  `[0]` the character (to `D_800D28C8` = `Var(0x28)`, 0 Batman, 1 Batgirl, 2 Robin), `[1]` day (to `D_800D28C3`), `[2]` level number (to `D_800D28C7`), `[3]` index of `DEMOn.BIN`
  in the asset table `D_80061CB0` (85..96), `[4]` index of the matching `DEMOnE.BIN` entry (unused by the code). Scenes: (type, day, level)
  = (0,0,2) (2,0,7) (0,0,0) (0,0,32) (1,1,1) (2,1,10) (0,1,25) (1,1,5) (0,2,27) (1,2,14) (2,0,15) (0,2,8). The demo also sets `D_800D28A0[0x22] = 1` and
  `[0x57] = 0xA`.
- `STR/*.STR`: standard PS1 MDEC movie streams, played by `core_movie.c` (it finds the file itself with `CdSearchFile`).
- `XA/*.XA`: CD-XA ADPCM audio in Mode 2 Form 2 sectors, **interleaved channels** **[code]**. The player `func_8004286C` (0x8004286C) sets
  `CdlSetmode 0xC8`, `CdlSetfilter {file 1, channel n}` and reads the file from its start to `start + size / 2336` sectors; the table
  `D_800629A8` (13 entries `{asset index, channels - 1}`) gives the interleave: **16 channels** in `XA00`, `XA01` (and the localised
  `XA0nDE/FR/ES/IT`, not on the NTSC-U disc), **8 channels** in `XACDDA`, `XAEXT1`, `XAEXT2`. The ready callback (`func_80042710`) moves the
  read position on by the interleave. Track selection (`text_8003FF00.c`): ids below 15 play channel `id` of the first file of a pair
  (`XA00`), others channel `id - 15` of the second (`XA01`) [the pair is chosen by language, not traced]; the city music (table `D_800629DC`) plays `XAEXT1` / `XAEXT2` channel 0, 2 or 4 plus a random 0 / 1.
  A tool must read the raw 2336-byte sectors from the image (a file copied out by an ordinary ISO tool is not a complete XA file; the
  author's extracted copies carry a 44-byte RIFF header in front).
