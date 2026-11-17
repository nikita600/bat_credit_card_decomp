[Index](README.md)

# LZNP (compressed blob)

- Where: loading screens and their language banners (`D?_LOAD.MCD`), `WARN` / `SOON` (`FRONTEND.MCD`), the spare `CMAP` of
  `INGAME.MCD`. 386 sub files **[disc]**.
- Header **[code][notes]**: `"LZNP"`, then **u32 BE** unpacked size, then the packed stream. The game's unpacker
  accepts a stream with or without this header (`func_8004F99C` 0x8004F99C skips 8 bytes if the magic is there;
  `func_8004FA00` returns the size). 384 of the 386 sub files unpack to exactly the header size; the other two (`ITA2`, `ITA5`) have header size 0 (empty stubs).
- Algorithm (`func_8004FA94`, 0x8004FA94): LZSS variant with 8-flag control bytes (LSB first, refilled when the
  upper byte of the running mask is empty).
  - flag 0: copy one literal byte.
  - flag 1: back reference, first byte `b`:
    - `b >= 0x60`: length 2, distance `0x100 - b`;
    - else `len = b >> 4`, `dist = ((b & 0xF) << 8) | next`; **`dist == 0` ends the stream**; `len == 5` means
      `len = next + 8`, otherwise `len + 3`.

## Content **[code][disc]**

| Sub files (`D?_LOAD.MCD` unless noted) | Unpacked | Content |
|-----------|----------|---------|
| `LEVn` / `LEnn`, `LOD0`, `PAPn` | 307 200 | Loading screen, raw 15-bit pixels **640 x 240** (`LoadScreenHandler` 0x8004C7BC uploads it as a 0x280 x 0xF0 rectangle into the free draw buffer) |
| `<LANG>n` / `<LA>nn` (`ENG5`, `EN12`, ...; 7 languages) | 128 000 | Language banner, raw pixels **640 x 100**, uploaded at y + 0x45 over the loading screen |
| `WARN`, `SOON` (`FRONTEND.MCD`) | 327 700 / 153 620 | A standard PS1 **TIM** (magic `0x10`, flags 2 = 16 bit direct colour, then the pixel block `{u32 bytes, u16 x, y, w, h}`): `WARN` 640 x 256 at (0, 0), `SOON` 320 x 240 at (0, 0). No loader found: the names occur neither as strings nor as immediates in the EXE or the overlays |
| `CMAP` (`INGAME.MCD`) | 65 536 | Spare copy of the world grid ([world_grid.md](world_grid.md)) |

Names of the loading pictures (`LoadScreenHandler`): the level's own picture is `"LE%c%d"` with `'V'` for numbers below 10 (`LEV5`, `LE12`),
`LOD0` is the default; the pictures chosen by the level descriptor (`LD+0x48` / `+0x4A`, [level_data.md](level_data.md)) are a random `PAPn`
(n = 0..2) with the banner of the current language on top. The banner name is the language name (`D_800626EC`: `"ENG "`, `"GER "`, `"SPA "`,
`"ITA "`, `"FRE "`, `"AME "`, `"JAP "`) with the last character, or the last two for numbers from 10, replaced by the picture number.
`ITA2` and `ITA5` of `D3_LOAD.MCD` are empty (unpacked size 0).
