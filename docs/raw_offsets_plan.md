# Raw-offset accesses -> named structs

Inventory: `python tools/raw_offsets.py [--md docs/raw_offsets.md] [--file SUBSTR]` scans `src/` for
`*(T *)(p + 0xN)`, `p[0xNNN]`, `FLD8/16/32/P(p, 0xN)` and `FLD(p, 0xN, T)`. Full list: `docs/raw_offsets.md`
(1630 hits, 2026-11-17). Many types already exist (`Actor`, `Veh`, `TexRect`, `BcState`, `MapObj`...) but the older code
still reaches into them by offset.

How to convert a cluster: add/extend the struct (pad fields keep the offsets, `_Static_assert`-style size comment),
replace the accesses, compare machine code (a struct access must compile to the same bytes: HEAD vs working tree
`objdump -d`, or `difftest` SKIP identical), then run difftest for the touched functions.

## Done
- `SaveSlot` (include/game.h, 0x12E0 bytes): slot of the card buffer / saved game state. Sections: used flag, 3 actor
  kind records (0x04/0x44/0x84), event records 0xC4, groups 0xBB4, counters 0xE0C.., order bytes 0xE14, play time
  0xE3B..0xE3E, words 0x12C8.., options 0x12D8..0x12DF. Used in ovl6_saveload, ovl2 menu, ovl2 events, ovl2 camera save.
  Machine code identical for all four files. Not mapped: 0xC4..0xBB4 inner layout, 0xE18..0xE3B, 0xE3F..0x12C8
  (written by func_800A3E30 / func_8009AEC8; check them next).

## Candidates, by number of hits (file `base` -> what it is -> struct)
| hits | where | base | what | plan |
|---|---|---|---|---|
| 314 | ovl2_enemies.c | `obj` (0x10-0xB8) | enemy object = `Actor` prefix + enemy fields | `Enemy` that starts with the `Actor` fields; fill from the FLD users |
| 158+25 | ovl2_text_800A73C8.c | `o`, `obj` (0..0x250) | objects of the camera/spawner code; 0x104-0x10B are direction bytes, 0x116/0x122 flags | `Actor` + `ObjExt`; the direction bytes (`oldDir`, `newDir`, `turn`) first |
| 185 | text_80026DAC.c | `a` (0..0x11C8) | mocap actor and the scene block behind it (0x10E0, 0x11C8 also appear as `a->f68` in ovl2_player) | `MocapActor` + `SceneBlock` |
| 115+22 | text_80031BF0.c | `obj`, `rec` | map actor with state at 0x50, params at 0x34 (`FsmParams`), pos 0x00/0x04/0x08, velocity 0x20-0x24 | `MapActor`; it shares the first 0x30 bytes with `Actor` but 0x34 differs, so do not alias |
| 64+46 | ovl2_player.c | `a`, `obj` | `Actor` already exists; `obj` at 0x0-0x124 is the player block | use `Actor`, extend the tail |
| 105 | ovl5_batcomp2.c | `e` (0x26-0x34 = RECT x/y/w/h + area), `page` (0x20 state, 0x22), `item` (0x14 index), `rec` (0x14, 0x200-0x20C text record) | Batcomputer element / page / item | `BcElem`, `BcPage`, `BcItem` in ovl5.h |
| 70 | text_a1.c / text_a2.c | `prim` (0x4, 0xE, 0x10, 0x16, 0x1A, 0x1C, 0x28) | GPU packet words of the render core | `RenderPrim` typed by field; keep as is until the GTE code is verified |
| 39 | ovl2_vehicle.c | `b` (0x48-0xA0), `obj` | `Veh` exists; `b` is 4 vectors (pos, speed...) | named `Vec3` array fields |
| 25 | ovl1 / ovl4 / ovl2_batcomp | `tex` (0x2,0x4,0x6,0x8,0xC) | `TexRect`/`TexSlot` already in game.h | just use them |
| 17+14 | text_8003D458.c | `l`, `c` | font window / list cursor | `FontWin`, `ListCursor` |
| 29 | ovl2_text_800A73C8.c | `P` (0..0x4C), `def` | camera parameters / actor def | `CamParams` |

Suggested order: (1) `tex` -> existing types (cheap), (2) Batcomputer structs (self contained, one overlay), (3) `Enemy`
and the 800A73C8 object (biggest gain, many offsets in common with `Actor`), (4) mocap actor / scene block, (5) leave `prim`.
Unverifiable GTE code (text_a1/a2, func_8002A160) is converted last, with the machine-code comparison only.

## Notes
- The scanner does not see pointer arithmetic through `u32 *` indices (`obj[0x4C / 4]`) or `((u32 *)obj)[n]`; grep for
  `\[0x[0-9A-F]+ / 4\]` when a file seems clean.
- A shared build dir (`build/reimpl_ovlN`) is used by every `make reimpl-*` and by `build/mutate*.sh`: do not run two at once.
