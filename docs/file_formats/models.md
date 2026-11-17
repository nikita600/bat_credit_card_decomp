[Index](README.md)

# Models (`FORM MODL`)

- Where: `MODL`/`MOD1`/`MOD2` sub files of the district archives and `CLUE.MCD`. 74 forms **[disc]**.
  Game code: `Models_Setup` (0x8003B090), `Model_Handler` (0x8003AEC8), `Model_Setup` (0x8003A734).
- Chunks: `M<nnn>` model number nnn (decimal, via `Core_NumStrToInt`); `O<nnn>` same layout, bounds scaled by 14 on
  load (big models); `S<nnn>` skeleton, `W<nnn>` ("WEI", per-vertex weights [guess]) and `N<nnn>` (animation data
  [guess]) for the same model number. Counts in the scan: M 987, O 148, S 148, W 148, N 1769.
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
- Animation track **[code, partly]**: per frame a list of tracks `s16 stride; u16 base; u16 scale; ...; u8 channel[...]`;
  a value is `base + (channel_byte * scale >> 8)`; angles are `>> 4`, translations `<< 6`. The container (probably the
  `N` chunk) is not documented here yet.
