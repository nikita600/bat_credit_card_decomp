[Index](README.md)

# Models (`FORM MODL`)

- Where: `MODL`/`MOD1`/`MOD2` sub files of the district archives and `CLUE.MCD`. 74 forms **[disc]**.
  Game code: `Models_Setup` (0x8003B090), `Model_Handler` (0x8003AEC8), `Model_Setup` (0x8003A734).
- Chunks: `M<nnn>` model number nnn (decimal, via `Core_NumStrToInt`); `O<nnn>` same layout, bounds scaled by 14 on
  load (big models); `S<nnn>` skeleton and `W<nnn>` ("WEI", extra per-model data used when drawing [guess]) belong to the model with the same
  number (stored in the 10-slot tables 0x80070CF0 / 0x80070CC0 and linked from the model entry); `N<nnn>` is an
  **animation**, `nnn` is the animation id (0 .. 0x163, table of 0x164 records at 0x80070D20), not a model number. Counts in the scan: M 987, O 148, S 148, W 148, N 1769.
- `M`/`O` chunk **[code]** (equals the C# notes by the author):

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 2 | count | Low 12 bits: vertex count. High 4 bits: flags (`(count >> 10) & 0x1C` goes to the entry flags) |
  | 0x02 | 2 | size | Number of 12-byte primitive records; `size < 0x18` also sets entry flag 0x40 |
  | 0x04 | 1 | texture | Texture set letter (same codes as above); selects the page of the model |
  | 0x06 | 12 | bounds | 6 x s16 bounding values; the game keeps the first three as they are and the last three negated [guess: max/min corners] |
  | 0x12 | 2 | flag | Non-zero: an extra 6-byte-per-vertex array exists (`arr6`) |
  | 0x14 | size x 12 | primitives | 12-byte records (polygons) |
  | next | count x 4 | vertices XY | pairs of s16 |
  | next | count x 2 | vertices Z | s16 |
  | next | count x 6 | extra array | present only if `flag != 0`; the formula in the code is `verts + count*6` |

  When the global flag 0x40 is set and the model is a "small" one (model number 0, texture set 4, or numbers 0x20-0x2F), all
  vertices and bounds are divided by 4 in place.
- Skeleton `S` chunk **[code]** (`func_80029ABC` 0x80029ABC): header describes bone 0: `u16 count` at +4 (index of the
  last bone, below 0x20), `u8 ncmd` at +8, command bytes from +9; bones 1..count follow at `0x50` bytes each:
  `s16 parent`, `u8 ncmd` at +3, `u8 cmds[4]` at +4, two 4x3 matrices (`local` at +8, `after` at +0x28), 8 extra bytes at +0x48.
  Bone commands 0-10 pick how the animation track values (translation along an axis, rotation about X/Y/Z, three
  rotations, a 3-translation, ...) are turned into a matrix. Track format: see below.

## Animation chunk `N<nnn>` **[code][disc]**

Game code: `Actor_N_Handler` (0x80027404) registers the chunk in the animation table; users `func_800279EC`,
`func_80027BE4`, `func_80027F9C`, `func_8002880C`, `func_800286A4`, `func_80029ABC` (all ported).
1769 chunks in the game; in all 1769 the track chain below ends exactly where the chunk ends.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 x u16 **BE** | motion | Stored big endian: the loader swaps the two bytes of each halfword in place. `[0]` and `[1]` are two angles from which the ground speeds of the animation are derived (`func_8002796C`, `func_800279EC`); the word at +4 is cleared by the loader and used as runtime data; `[3]` unknown |
| 0x08 | 2 | frames | Length of the animation in frames (the actor's time is a 24.8 fixed number, `time >> 8` = frame) |
| 0x0A | 2 | keys | Number of key records. **If `keys == frames` there is no key list** |
| 0x0C | 2 | speed | Step length: advance per tick is `(speed / 20) * scale` (seen: 7680, 9984, 11520, 13056, 15360 = multiples of 256, 30.0, 45.0, 60.0 in 8.8 [guess: frames per second]) |
| 0x0E | 2 | tracks | Number of tracks, 67 in 1745 chunks, 84 in 24 (equals the number of bone commands of the skeleton + 1 [guess]) |
| 0x10 | keys x 4 | key list | Absent when `keys == frames`. Record: `u8 frame` (time of the key, ascending), then 3 event bytes |
| next | ... | tracks | Chain of tracks, see below |

- **Event bytes** (`func_8002847C`, 0x8002847C): executed when the animation passes a key; up to three per key, `0` = none.
  `0x9n` sets bit `n` of the actor's event word, `0xBn` clears it; `0x41` / `0x42` set / clear actor flag 0x400; `0x15`, `0x1D`, `0x1E`
  set actor flags (0x08, 0x08 + timer, 0x40); `0xFC` / `0xFD` set a global mode value (1 / 2); `0xFE` calls `func_8009B030` and
  sets flag 0x100; any other byte is stored in one of three event slots of the actor. The letter `'C'` in a key's bytes is
  looked up by `func_800271EC` (the animation "contact" frame) [guess for the name].
- **Track** (one per bone command, consumed in the order of the skeleton's commands, see the skeleton `S` chunk above):

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | s16 | stride | Bytes to the next track (including padding to an even size); **0 in the last track** |
  | 0x02 | u16 | base | Base value |
  | 0x04 | u16 | scale | Scale |
  | 0x06 | keys x u8 | samples | One byte per **key**, not per frame (stride = 6 + keys rounded up to even: 20 for 14 keys, 10 for 3, 22 for 15) |

  Value at key `k` = `base + ((samples[k] * scale) >> 8)`. Rotations use it as `value >> 4`, giving 12-bit angles
  (4096 = full circle, `TRACK_ANGLE` in `mocap_bsf_bmc.c`); translation tracks of some commands instead read plain `s16` values
  starting at offset 2 (`TRACK_MOVE`, `<< 6`). The pose between two keys is a blend of the two key poses
  (`func_8002880C` blends with weights from the time inside the segment).
- Checked: first track of `GR3M` `N000` has stride 20 with 14 keys; the stride chain of every N chunk reaches the end of the chunk.
