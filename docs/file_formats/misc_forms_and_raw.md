[Index](README.md)

# Other forms in the archives

- `FORM GFXC` and `FORM ZOOM`: Batcomputer pictures, see [batcomputer_pictures.md](batcomputer_pictures.md).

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
- `STR/*.STR`: standard PS1 MDEC movie streams, played by `core_movie.c`. `XA/*.XA`: CD-XA ADPCM audio.
  Standard formats, nothing game specific documented here.
