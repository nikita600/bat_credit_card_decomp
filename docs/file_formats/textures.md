[Index](README.md)

# Texture pages (`FORM _GFX`)

- Where: `FRONTEND.MCD` (`TPGE`, `TITG`), `INGAME.MCD`, per-district `TPGE`. 36 forms **[disc]**. Game code:
  `TextureHandler` (0x8003D198), handlers at 0x8003CBA8 / 0x8003CE64 / 0x8003CF08.
- Chunk ids are `<kind><depth><set><index>`: kind `B` bounds, `T` texture image, `C` CLUT; depth `4` or `8` (bits per
  pixel); `set` is a letter naming the texture set (`o p e v l g f r c` fixed sets, `0`-`9` shared sets, `w` = none;
  `Textures_GetTexPage` 0x8003C9E8); `index` is a digit that selects the VRAM rectangle entry of that set.
  Example: `B8R1`, `T8R1`, `C8R1` belong together (that is how the C# toolkit pairs them: same last two characters).
- `T` chunk **[code][disc]**: raw pixels, uploaded with `LoadImage` into the VRAM rectangle of the set entry. A page is
  256 pixels wide: `T8` = 65536 bytes (256x256, 8 bpp), `T4` = 32768 bytes (256x256, 4 bpp, two pixels per byte).
- `C` chunk **[code][disc]**: `u32 count` (number of palettes), then `count` blocks of colours:
  8 bpp = 256 x u16 (0x200 bytes, chunk size 516 for one palette), 4 bpp = 16 x u16 (0x20 bytes, `C4G0` 164 = 4 + 5x32).
  Colours are PS1 15-bit (`BGR555`). On load the handler fixes the transparency bit: colour 0 stays 0, other colours get
  bit 15 set, a black colour becomes 0x0421.
- `B` chunk **[code][disc]**: `s16 count`, then `count` records of 6 bytes `{u8 x, u8 y, u8 w, u8 h, u8 palette, u8 unused}`
  (chunk size = 2 + 6n, e.g. 392 = 2 + 65x6). The game turns each into a 16-byte sprite record (4 UV corner pairs,
  CLUT id, tpage) appended to the set's table; entries are bounds-checked against the set limit. (The C# toolkit
  reads `palette` as an s16 and ignores the last byte.)
