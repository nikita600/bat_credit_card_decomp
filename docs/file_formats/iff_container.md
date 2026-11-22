[Index](README.md)

# IFF container (`FORM`)

- Where: most sub files of the MCDs, and `LEVDATA.BND`. Game code: `IFF_Setup` (0x8004E930).
- **[code][disc]** Layout:

  | Offset | Size | Field | Description |
  |--------|------|-------|-------------|
  | 0x00 | 4 | magic | `FORM` (otherwise the game asserts "Not an iff form") |
  | 0x04 | 4 | size (**BE**) | Bytes after this field, includes the 4-byte subtype |
  | 0x08 | 4 | subtype | `0000` `MODL` `_GFX` `GFXC` `ZOOM` `SFX0` `LEVL` |
  | 0x0C | ... | chunks | Repeated until `size` is used up |

  Chunk: `char id[4]; u32 size (BE); u8 data[size]; pad to even`. `size` does not include the 8-byte chunk header.
- The reader is table driven: `IFF_Setup(form, table, arg)` walks the chunks and calls
  `handler(data, id, size, arg)` for the first table entry whose 4-char pattern matches (`?` matches any
  character). A non-zero 16-bit handler result stops the walk. Chunks with no matching entry are skipped. The same
  form is often walked several times with different tables (e.g. models: once for `M/O`, once for `S/W/N`).
- Chunk handler tables (found in the EXE data, names from `config/symbols/symbol_addrs.txt`) **[code]**:

  | Table | Used for | Pattern -> handler |
  |-------|----------|--------------------|
  | 0x8006276C | level data (`LEVL`) | `LD??` LevelData_Setup; `????` ignored |
  | 0x80062794 | map tile page | `MTP4/8` MTP_Handler; `MCL4/8` MCL_Handler; `MBX4/8` MBX_Handler |
  | 0x80062784 | map chunk | `MAP?` Map_Handler |
  | 0x80062920 | models | `M???` Model_Handler_2; `O???` func_8003AFF4 (bounds x14) |
  | 0x80061BDC | model extras | `S???` Actor_SkeletonHandler; `W???` Actor_WEI_Handler; `N???` Actor_N_Handler |
  | 0x80062954 | textures | `B4??/B8??` Texture_Bounds_Handler; `T4??/T8??` Texture_Image_Handler; `C4??/C8??` Texture_CLUT_Handler |
  | 0x80062994 | sound bank | `X???` SFX_Handler |
  | 0x800242E0 | front end / game overlay textures | `B4??/B8??` bounds only (sprite tables) |
