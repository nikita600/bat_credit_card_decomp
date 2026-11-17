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
| [map_records.md](map_records.md) | Records of the map body: enemies, pickups, 3D objects, lifts, lights, texture animations, colour quads, enemy type file `NMES` |
| [map_scripts.md](map_scripts.md) | Map scripts: layout, interpreter, the 130 script commands |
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
Everything the code reads is decoded. What is left has no reader in the EXE or in any overlay (asm scanned), or is a name rather than a format:
- [ ] `MAP0` cell record byte 6 (0..63, no reader; probably editor data); the meaning of the cell kind values beyond the collision shapes
  (which kinds are water, ladders, damage ... is behaviour, not layout).
- [ ] Enemy record bytes 0x0E / 0x0F and flag bit 3; pickup byte 8 (follows the kind, probably an editor template).
- [ ] Names of the three abilities and of the gadgets (save slot character record, pickup kinds), and of the 16 `TINT` colours.
