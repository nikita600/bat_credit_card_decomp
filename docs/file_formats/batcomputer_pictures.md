[Index](README.md)

# Batcomputer pictures (`FORM ZOOM`, `FORM GFXC`)

Both forms are read only by the Batcomputer overlay (OVERLAY5, `src/reimpl/ovl5/ovl5_batcomp2.c`). They are **not**
used by the screen transition `text_8004A0C8`, which has "zoom" in its name but works on the current frame
(it only zooms a texture of the screen).

Pixel format of both: PS1 15-bit colour (`BGR555`, bit 15 = semi-transparent flag) or 8-bit indices into a CLUT.
Compression of every chunk: the plain LZSS stream of [lznp.md](lznp.md) **without** the `LZNP` header
(`func_8004F99C` is used, which accepts both; the chunks have no header, so they are unpacked as raw streams).

## `FORM ZOOM`: map picture of a clue location **[code][disc]**

- Where: `GFX0/D1_ZOOM.MCD`, `D2_ZOOM.MCD`, `D3_ZOOM.MCD` (file ids 3, 4, 5 in the EXE file table; one file per district
  1..3), plus 3 forms in `D1.MCD`. Counts of forms **[disc]**: 76 (D1), 95 (D2), 104 (D3).
- Sub-file name: the 4-digit lower-case hex of a one-byte id taken from the clue record
  (`sprintf("%4.4x")`, e.g. `0000`, `0001`, ..., see `func_800111DC` 0x800111DC). The loader skips a form whose
  size reaches the per-district limit (0x57800 / 0x43800 / 0x3E800 bytes, table `D_80010020` of OVL5).
- Form: standard IFF (`FORM`, subtype `ZOOM`), exactly **300 chunks** named `0000` .. `0299` (decimal), a few hundred bytes to about 1.4 KB each.
- The chunk handler is the catch-all `????` of table `D_80015460` -> `func_80012A94` (0x80012A94): it parses the chunk id as a
  decimal number `n` (must be < 300) and stores the **pointer to the packed chunk** in a table of 300 slots
  (`BC + 0x24 + n*4`). Nothing is unpacked at load time.
- **Tile layout** (`func_80012C80`, 0x80012C80): the 300 chunks are the tiles of one picture in row-major order,
  **20 tiles per row, 15 rows** (`index = col + row*20`). The picture is therefore 640 x 480 pixels in 32 x 32 tiles.
  The screen shows a 6 x 3 tile window that scrolls over it.
- **One tile** (`func_80012B28`, 0x80012B28): unpacks to exactly **2048 bytes** (checked on all 22800 + 900 chunks of D1)
  = 32 x 32 pixels of 16 bits, uploaded with `LoadImage` into a 32 x 32 VRAM rectangle and drawn as a textured quad
  (tpage/clut from the screen state). No palette in the tile.

## `FORM GFXC`: clue photograph **[code][disc]**

- Where: `GFX0/CLUE.MCD`, sub files `SML1`, `SML2`, `SML3` (name `"SML%c"`; `func_80014114` 0x80014114 passes `district + 0x31`, i.e. the character `'1'`, `'2'`, `'3'`). 3 forms, 76 / 95 / 104 chunks **[disc]**.
  Chunk `Gnnn` is the photo of the clue location whose `ZOOM` form has the same number: the clue records
  ([clue_records.md](clue_records.md)) always show photo n together with map n **[code][disc]**.
- Chunks named `G000`, `G001`, ... : first character `G`, then a decimal number.
- Handler: table `D_80015450` pattern `G???` -> `func_800140CC` (0x800140CC): stores the pointer to the packed chunk in
  a table of 256 slots (`BC + 0x554 + n*4`, `n` = number after the first character). Unpacked when drawn
  (`func_80012DE4`, 0x80012DE4), only when the picture changes.
- **Unpacked chunk = 5316 bytes** (all 275 chunks checked **[disc]**):

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x000 | 4 | count | Number of palettes, `1` in the data (same layout as the `C` chunk of [textures.md](textures.md)) |
  | 0x004 | 512 | CLUT | 256 x u16, `BGR555`, uploaded as a 256 x 1 CLUT row |
  | 0x204 | 4800 | pixels | 80 x 60, 8 bits per pixel (VRAM rectangle 40 x 60 halfwords) |

  It is drawn as a quad of 80 x 60 pixels, scaled and centred on a point.
- The same file `CLUE.MCD` also holds the clue models (`MODL` forms `MOD1`.. `"MOD%c"`, see [models.md](models.md)).

## Tool note
`tools/analysis/scan_formats.py --lznp` unpacks whole sub files with `LZNP` headers. For these chunks (no header) use
`lznp_unpack(chunk_bytes)` from the same file directly.
