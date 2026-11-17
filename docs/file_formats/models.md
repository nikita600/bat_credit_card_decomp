[Index](README.md)

# Models (`FORM MODL`)

- Where: `MODL`/`MOD1`/`MOD2` sub files of the district archives and `CLUE.MCD`. 74 forms **[disc]**.
  Game code: `Models_Setup` (0x8003B090), `Model_Handler` (0x8003AEC8), `Model_Setup` (0x8003A734).
- Chunks: `M<nnn>` model number nnn (decimal, via `Core_NumStrToInt`); `O<nnn>` same layout, bounds scaled by 14 on
  load (big models); `S<nnn>` skeleton and `W<nnn>` ("WEI", skin weights, see below) belong to the model with the same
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

## Skin chunk `W<nnn>` ("WEI") **[code][disc]**

Handler `Actor_WEI_Handler` (0x800272C8) keeps the pointer in the 10-slot table `D_80070CC0` (slot number in the model entry); it is used when
a mocap model is drawn, `func_80028B88` -> `func_80022500` (skinning, `text_a2.c`). Checked on all 148 chunks: the record chain ends exactly at the
end of the chunk, and the vertex runs partition the vertices of the `M<nnn>` chunk of the same number without gaps or overlaps.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 6 | magic | `"WEI"`, `0x05`, `0x00` (the same in all chunks; not read by the code) |
| 0x06 | u16 | bones | Number of bone records (26 or 27 in the game; one matrix per bone is passed by the animation code) |
| 0x08 | ... | bone records | one per bone, in bone order |

Bone record (8 bytes + 4 bytes per blended vertex):

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u16 | count | Number of vertices that belong rigidly to this bone |
| 0x02 | u16 | blends | Number of blended vertices that follow |
| 0x04 | u16 | index | Bone index 0, 1, 2, ... (not read by the code) |
| 0x06 | u16 | first | Index of the first vertex of the run: vertices `first .. first+count-1` are transformed by this bone's matrix (the runs are not in ascending order of bones) |
| 0x08 | blends x 4 | blended | `{u16 vertex, u16 weight}`: the vertex (already transformed by its own bone) is transformed again by this bone's matrix and mixed: `out = old * (1 - w) + new * w` with `w = weight >> 4` in 1/4096 (`ONE`). 1008 of 1013 weights are `0x8000`, i.e. one half |

Vertex numbers are those of the model's vertex arrays (`M` chunk); the result goes to the XY list at actor + 0x20 and the Z list at actor + 0x5E8.

## Animation chunk `N<nnn>` **[code][disc]**

Game code: `Actor_N_Handler` (0x80027404) registers the chunk in the animation table; users `func_800279EC`,
`func_80027BE4`, `func_80027F9C`, `func_8002880C`, `func_800286A4`, `func_80029ABC` (all ported).
1769 chunks in the game; in all 1769 the track chain below ends exactly where the chunk ends.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 x u16 **BE** | motion | Stored big endian: the loader swaps the two bytes of each halfword in place. `[0]` and `[1]` are two angles from which the ground speeds of the animation are derived (`func_8002796C`, `func_800279EC`); `[2]` (+4) is an attack timing in frames (0 in 1127 of 1769 chunks, otherwise 7..20 and at most the frame count in all but 11): the enemy code `func_800C8250` (OVL2) returns it scaled by a percentage byte of the enemy (`value * pct / 100`, default 100) **[asm]**; `[3]` (+6) is 0 in all 1769 chunks and is never read. (The loader's `nAsset_nEntrySetup` swaps all four halfwords and clears a field of the *table record* (`D_80070D20[n]`, 8 bytes: data pointer, u16 at +4), not of the chunk.) |
| 0x08 | 2 | frames | Length of the animation in frames (the actor's time is a 24.8 fixed number, `time >> 8` = frame) |
| 0x0A | 2 | keys | Number of key records. **If `keys == frames` there is no key list** |
| 0x0C | 2 | speed | Step length: advance per tick is `(speed / 20) * scale` (seen: 7680, 9984, 11520, 13056, 15360 = multiples of 256, 30.0, 45.0, 60.0 in 8.8 [guess: frames per second]) |
| 0x0E | 2 | tracks | Number of tracks in the chain: 67 in 1745 chunks, 84 in 24. It equals the number of tracks the skeleton's commands consume: the commands 7, 8, 9 and 10 (3-translation and the rotation triples) take **three** tracks each, all others one (`func_80029ABC`). On the disc the 142 skeletons of 28 bones / 29 commands consume exactly 67 tracks, the 6 skeletons of 27 bones / 28 commands exactly 84 **[code][disc]** |
| 0x10 | keys x 4 | key list | Absent when `keys == frames`. Record: `u8 frame` (time of the key, ascending), then 3 event bytes |
| next | ... | tracks | Chain of tracks, see below |

- **Event bytes** (`func_8002847C`, 0x8002847C): executed when the animation passes a key; up to three per key, `0` = none.
  `0x9n` sets bit `n` of the actor's event word, `0xBn` clears it; `0x41` / `0x42` set / clear actor flag 0x400; `0x15`, `0x1D`, `0x1E`
  set actor flags (0x08, 0x08 + timer, 0x40); `0xFC` / `0xFD` set a global mode value (1 / 2); `0xFE` calls `func_8009B030` and
  sets flag 0x100; any other byte is stored in one of three event slots of the actor. The letter `'C'` in a key's bytes is
  looked up by `func_800271EC` (the animation "contact" frame) [guess for the name].
- **Track** (consumed in the order of the skeleton's commands, one per command or three for the commands 7-10, see the skeleton `S` chunk above):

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
