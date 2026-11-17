[Index](README.md)

# Texture pages (`FORM _GFX`)

- Where: `FRONTEND.MCD` (`TPGE`, `TITG`), `INGAME.MCD`, per-district `TPGE`. 36 forms **[disc]**. Game code:
  `TextureHandler` (0x8003D198), handlers at 0x8003CBA8 / 0x8003CE64 / 0x8003CF08.
- Chunk ids are `<kind><depth><set><index>`: kind `B` bounds, `T` texture image, `C` CLUT; depth `4` or `8` (bits per
  pixel); `set` is a letter naming the texture set (`o p e v l g f r c` fixed sets, `0`-`9` shared sets, `w` = none;
  `Textures_GetTexPage` 0x8003C9E8); `index` is a digit that selects the VRAM rectangle entry of that set.
  Example: `B8R1`, `T8R1`, `C8R1` belong together (that is how the C# toolkit pairs them: same last two characters).
- `T` chunk **[code][disc]**: raw pixels, uploaded with `LoadImage` into the VRAM rectangle of the set entry. A page is
  256 pixels wide (256 bytes per row at 8 bpp, 128 at 4 bpp, two pixels per byte, low nibble first); the **height follows from the
  chunk size**: 128, 224 or 256 rows on the disc (`T8`: 25 / 19 / 25 chunks, `T4`: 29 / 13 / 29).
- `C` chunk **[code][disc]**: `u32 count` (number of palettes), then `count` blocks of colours:
  8 bpp = 256 x u16 (0x200 bytes, chunk size 516 for one palette), 4 bpp = 16 x u16 (0x20 bytes, `C4G0` 164 = 4 + 5x32).
  Colours are PS1 15-bit (`BGR555`). On load the handler fixes the transparency bit: colour 0 stays 0, other colours get
  bit 15 set, a black colour becomes 0x0421.
- `B` chunk **[code][disc]**: `s16 count`, then `count` records of 6 bytes `{u8 x, u8 y, u8 w, u8 h, u8 palette, u8 unused}`
  (2 + 6n bytes, e.g. 392 = 2 + 65x6), **padded with zero bytes to a multiple of 4** (60 of the 140 `B` chunks carry 2 padding
  bytes) **[disc]**. `Texture_Bounds_Handler` (0x8003CBA8) turns each into a 16-byte sprite record appended to the set's table
  (bounds-checked against the set limit): `{u+x0, v+y0}`, CLUT, `{u+x0+w, v+y0}`, tpage, `{u+x0, v+y0+h}`, `?`, `{u+x0+w, v+y0+h}`, `?`
  with `x0, y0` the position of the set's VRAM rectangle entry `index` and the two `?` halfwords taken from that entry **[code]**.
  **Palette**: for 4 bpp the CLUT id is entry `palette` of the set entry's CLUT table (one per `C4` palette); for **8 bpp the
  `palette` byte is ignored** and the single CLUT of the set entry is used (every `C8` holds one palette; the byte is 0 in 68 `B8`
  chunks and 1 in one) **[code][disc]**. (The C# toolkit reads `palette` as an s16 and ignores the last byte.)
