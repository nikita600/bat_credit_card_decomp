# Code cleanup: from decompiled shapes to hand-written C

Review of `src/reimpl` and `include` (about 67k lines), 2026-12-01. Follows `docs/pc_port/native_plan.md`: the PS1 build is not a constraint,
the reference is the replay comparison (`tools/replay_compare.py`). The counts are from text searches: use them for scale, not as exact numbers.

## 1. Bugs found (hard coded offsets)

A "view" is a struct with leading padding laid over another struct. When the real struct changes, the view silently keeps the old offset.

| view | meant to be | offset in the view | real offset x86 / x64 | effect |
|---|---|---|---|---|
| `ScrollObj.pos` (`reimpl_common.h`) | `MocapObj.accZ` | 0x10F0 | 0x10F0 / 0x1108 | x64: `GetScrollDelta` (boss movement) reads and writes another field |
| `QuadTexOwner.sets` (`ovl2.h`) | `MapUnit.ctx2` | 40 | 40 / 72 | x64: debris clouds take their textures from `MapUnit.ctx` |
| `SoundSource.info` (`sound_types.h`) | `EnemyObj.model` | 64 on x64 | 60 / 76 | x64: enemy and actor command sounds pick the sound set from a wrong field |

All three are fixed (2026-12-01): the code names the real fields and the views are gone. `PlaySoundFromSource` now takes the position and the
model entry; its difftest setup (`tools/difftest_cases/sound3.py`) still describes the old signature. Both replays are identical on x86 and
x64.

Offsets were measured with the 32 and 64 bit compilers. None of the three was reproduced in the running game. `SoundSource` was checked against
`EnemyObj` only; it is also given `CmdActor`.

Already fixed (not committed yet): `MapRefObj` (the crash of script command 0x4D) and `SoundTrigger`. Both were wrong on x86 too.

Why the checks missed them: `tools/obj_layout.py` only checks the views in its hand-written list, and `tools/ptr_audit.py` only looks for pointer
width problems. Both report zero.

Not checked against data: `HandleSetMapObjectByteEvent` writes at `(u8 *)map + 0x624 + k` for `k < 0x4C`, a PS1 offset.

## 2. What still looks machine made

| class | scale | example |
|---|---|---|
| Several structs over one slot data block | 32 types cast from `slot->obj` / `request` | `FxObj`, `Actor`, `EnemyObj`, `MapActor`, `Vehicle` |
| Machinery that only exists to keep those aligned | 93 `OBJ_WIDE`, 24 `pragma pack`, 11 literal `SLOT_BYTES` | `include/game.h` |
| Padding and unknown fields | ~227 `pad` / `unk` fields, ~160 fields named by offset | `f86`, `b13`, `h16` |
| Untyped parameters | ~210 definitions with `void *`, 47 `void *unused` | `IsValidPickupIndex(void *unused, ...)` |
| Indexing into typed data by hand | 60 cast-then-index, ~55 dereferences of `pointer + offset` (35 in `render.c`) | `((u32 *)OverlayLoadArea)[cell]` |
| Literal sizes | 16 allocations | `AllocMemory(0x2000)`, `count * 210` |
| One address, two names or signatures | ~18 asm label aliases | `IsRecordIndexInRange4`, `MsgOffset3` |
| Magic numbers | ~360 state values, ~700 flag masks, ~340 hex `case` labels | `f->state = 0x1A`, `stateFlags & 0xFFDFFFFF` |
| Control flow and widths as the compiler left them | ~300 `goto`, ~2200 `(u16)` / `(s16)` casts | `actorfx.c` has 92 `goto` |
| Decompilation leftovers | 81 `cflags:` comments, ~1900 address comments, 1215 `GVAR` | |

## 3. Order of work

Each step is done one module or object family at a time, on x86 and x64, and ends with both replay comparisons identical. The replays do not
cover the whole game (the crash of command 0x4D is an example), so each batch also needs a play test of what it touched.

1. [x] **Fix the three bugs** of section 1 by naming the real fields.
2. **Remove all views.** Replace the remaining padded structs with the real types. After this no struct depends on another struct's offsets by number.
3. **One type per game object.** For each slot object family: one struct (a shared header struct as the first member where families really share
   fields), allocated with `sizeof`. Then delete `OBJ_WIDE`, `pragma pack`, `SLOT_BYTES`, `tools/obj_layout.py`. This is the largest and most
   valuable step: it removes the cause of this bug class. Fields that several families read through one pointer must be found first.
4. **Real signatures:** typed parameters, no unused parameters, no asm label aliases, one declaration per function.
5. **Named constants:** enums for slot states, script results (1 wait, 2 end, 3 next, 4 next frame) and flag bits. Only where the meaning is
   known; an invented name is worse than a number.
6. **Readability:** `goto` into loops and `switch`, drop casts that do nothing, name the `pad` / `f..` fields, delete the `cflags:` comments.
   Casts that truncate are behaviour: each one needs a reason before it goes.
7. **Globals:** `GVAR` becomes ordinary declarations owned by one file.

Not part of this: the render core and GTE shapes (`render.c`, `skin.c`), which `native_plan.md` N5 replaces.

## Open questions

- Step 3 and later end the difftest / `make reimpl*` comparison with the original for the touched code. `native_plan.md` already allows this.
- Address comments (`// 0x80031BF0`) are the link to the original asm and are required by the current rules. Keep them, or move them to
  `config/layout/rename_map.tsv` and drop them from the code?
