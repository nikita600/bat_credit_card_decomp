[Index](README.md)

# MCD archive (`*.MCD`)

- Extension / where it appears: `GFX0/`, `SECT0/`, `SECT1/`, `SECT2/` on the disc. Game code: `Mcd_GetSubFileEntry`
  (0x8004ED40), `Mcd_NameToIdx` (0x8004EB68), `Asset_Setup_2` (0x8004EE94), `LoadMdtFile` (0x8004FFD8).
- Layout **[code][disc]**: sector size 0x800. Sector 0 is a **directory of 0x100 slots x 8 bytes**; sub-file data
  follows in whole sectors. An empty slot is all zero.

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 2 | sectors | Length of the sub file in sectors (size = sectors << 11) |
  | 0x02 | 2 | start | First sector of the sub file, counted from the start of the MCD file |
  | 0x04 | 4 | name | 4 ASCII characters, no terminator |

- The directory is a **hash table**, not a list: slot index = `Mcd_NameToIdx(name)`
  (each of the 4 characters selects a 16-bit value from the table at 0x80062BF8 with index `(c - '0') & 0x1F`;
  `idx = (a<<4) + b + (c<<4) + d`, low 8 bits). Lookup probes up to 0x21 slots from that index, wrapping at 0x100,
  and compares the 4 name bytes. A reader that only walks all 256 slots and keeps non-empty ones (as the C#
  toolkit does) gets the same set.
- Sizes are whole sectors; the real size of the content is inside the sub file (IFF/LZNP header), the tail is padding.
- The directory is read first (0x800 bytes, `Mcd_SetupEntry` 0x8004EC00), then a sub file is read from its start sector.
- Sub-file names seen **[disc]** (digits = `9`; complete list, every name below is documented):

  | Names | Type | Where documented |
  |-------|------|------------------|
  | `9999` | `FORM 0000` (maps, tile pages), `FORM ZOOM` | [maps_and_levels.md](maps_and_levels.md), [batcomputer_pictures.md](batcomputer_pictures.md) |
  | `<LANG>9`, `<LANG>E/F/G` | text | [text_and_sound.md](text_and_sound.md) |
  | `<LANG>9`, `<LA>99` in `D?_LOAD`; `LEV9 LE99 LOD0 PAP9`; `WARN`, `SOON` | `LZNP` pictures | [lznp.md](lznp.md) |
  | `MODL`, `MOD9`, `MNME`, `NME9`, `PIKM`, `GR3M GRLM MA3M MANM RO3M ROBM` | `FORM MODL` | [models.md](models.md) |
  | `TPGE`, `TPG9`, `TITG`, `ASCT`, `STRT`, `GR3T GRLT MA3T MANT RO3T ROBT` | `FORM _GFX` | [textures.md](textures.md) |
  | `SFX0`, `GR3X GRLX MA3X MANX RO3X ROBX` | `FORM SFX0` | [text_and_sound.md](text_and_sound.md) |
  | `SML9` | `FORM GFXC` | [batcomputer_pictures.md](batcomputer_pictures.md) |
  | `CMAP` (raw, or `LZNP` in `INGAME`), `TINT` | raw | [world_grid.md](world_grid.md) |
  | `NMES` | raw | [map_records.md](map_records.md) |
  | `CLU9` | raw | [clue_records.md](clue_records.md) |
  | `VCFG` | raw | [misc_forms_and_raw.md](misc_forms_and_raw.md) |

### Which archive holds what **[disc]**
| File pattern | Content |
|---|---|
| `SECT0/I?.MCD` (IB, IC, ID, IG, IJ, IM, IP, IS, IT) | Per-district resources: models (`MODL`), texture pages (`TPGE`), text (`GER0`, `JAP0`, ...), sound (`GR3X`...) |
| `SECT0/I?_CHUNK.MCD` | Map chunks: sub files `0001`, `0002`, ...: each is a `FORM 0000` with one `MAP0` chunk |
| `SECT0/I?_TPAGE.MCD` | Map tile pages: sub files `0000`...: each is a `FORM 0000` with `MTP8`/`MCL8`/`MBX8` (or the 4-bit `MTP4`/`MCL4`/`MBX4`) |
| `GFX0/FRONTEND.MCD`, `INGAME.MCD` | Menu / in-game graphics (`_GFX` forms), sound banks (`SFX0`), `WARN`, `CMAP` |
| `GFX0/D?_LOAD.MCD`, `D?_ZOOM.MCD`, `D1.MCD` | Loading screens (`LZNP`), Batcomputer map pictures (`FORM ZOOM`, see [batcomputer_pictures.md](batcomputer_pictures.md)) |
| `GFX0/CLUE.MCD` | Clue models (`MODL`), clue photos (`FORM GFXC`), clue / event records (`CLU1..3`), clue texts in 7 languages |
