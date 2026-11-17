# File formats

Structure only (headers, offsets, fields), never the game data itself.

Sources, in order of trust:
1. **[code]** read from the ported C in `src/reimpl` (function addresses are given);
2. **[disc]** checked by scanning the author's own disc image (`tools/scan_formats.py`; counts below are from the
   NTSC-U disc, `SLUS_003.93`);
3. **[notes]** taken from the author's older notes/C# toolkit (`BatmanAndRobin_PSX`), not re-derived from code;
4. **[guess]** inferred, mark as such until checked.

All multi-byte fields are little endian unless marked **BE**. Chunk sizes in IFF are BE.

## Index

| File | Content |
|------|---------|
| [mcd_archive.md](mcd_archive.md) | MCD archive: hash-table directory, which archive holds what |
| [iff_container.md](iff_container.md) | `FORM`/IFF container and the chunk handler tables |
| [map_records.md](map_records.md) | Records of the map body: enemies, 3D objects, lights, lifts, enemy type file `NMES` |
| [level_data.md](level_data.md) | `LEVDATA.BND`: per-level descriptor (files, start, fog, music) |
| [world_grid.md](world_grid.md) | `CMAP`: the 128 x 128 grid of map pieces, `TINT` colours |
| [memory_card.md](memory_card.md) | Save file on the memory card: header, checksums |
| [save_slot.md](save_slot.md) | One save slot: game variables, flags, per-level state, level order, options |
| [lznp.md](lznp.md) | LZNP compression |
| [textures.md](textures.md) | Texture pages (`_GFX`: `B`/`T`/`C` chunks) |
| [models.md](models.md) | Models, skeletons, animation tracks (`MODL`) |
| [maps_and_levels.md](maps_and_levels.md) | `MAP0`, cells, tile pages |
| [text_and_sound.md](text_and_sound.md) | Localisation text, sound banks (`SFX0`) |
| [batcomputer_pictures.md](batcomputer_pictures.md) | `ZOOM` map tiles, `GFXC` clue photos |
| [misc_forms_and_raw.md](misc_forms_and_raw.md) | demos, STR/XA |
| [executables_and_saves.md](executables_and_saves.md) | EXE, overlays, save data |

Scanner for the disc: `python tools/scan_formats.py [--forms] [--lznp]`.

## Overview

```
CD file system (ISO9660)            what it holds
  SLUS_003.93                       PS-X EXE (main program, see "Executables")
  MISC/OVERLAY1..6.OVL              code overlays, loaded at runtime
  MISC/DEMOn.BIN                    attract-mode recordings (1 KB each)
  GFX0/*.MCD  SECT0/*.MCD ...       MCD archives: named sub files (the main container)
  SECT0/LEVDATA.BND                 one IFF form with per-level records
  STR/*.STR  XA/*.XA                streams (movies / audio), standard PS1 formats
```

Inside an MCD archive every sub file is one of:
`FORM` (IFF container) | `LZNP` (compressed blob, usually raw pixels) | plain text (localisation) | raw data.
The type is detected from the first four bytes (and for text from the sub-file name).

## Open items
- [ ] meaning of the `LD` flag bits 3-6; `W` chunk; meaning of `prio`/`len`/`flags` of sound entries; N chunk word at +0x06 and the exact use of the track count.
- [ ] `MAP0`: the 20-byte table at H+0x28, the 12 and 4-byte tables, unknown bytes of the 3D object record, the meaning of the action numbers of the NMES tables, unknown fields of the enemy record, bytes 6 and 7 of the cell record and the names of the kind values, the 20-byte tables at H+0x28 / H+0x3C, the 12-byte table at H+0x40, the 4-byte table at H+0x44, the `extra` halfword of the texture keys, the block at H+0x20.
- [ ] Verify the DEMO format in the demo playback code of OVL2.
- [ ] Save slot: meaning of the character record bytes, of most `Var` indices and of the level order flags.
