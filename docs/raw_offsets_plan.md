# Raw-offset accesses -> named structs

Inventory: `python tools/raw_offsets.py [--md docs/reports/raw_offsets.md] [--file SUBSTR]` scans `src/` for
`*(T *)(p + 0xN)`, `p[0xNNN]`, `FLD8/16/32/P(p, 0xN)` and `FLD(p, 0xN, T)`. Full list: `docs/reports/raw_offsets.md`
(1630 hits, 2026-11-17). Many types already exist (`Actor`, `Veh`, `TexRect`, `BcState`, `MapObj`...) but the older code
still reaches into them by offset.

How to convert a cluster: add/extend the struct (pad fields keep the offsets, `_Static_assert`-style size comment),
replace the accesses, compare machine code (a struct access must compile to the same bytes: HEAD vs working tree
`objdump -d`, or `difftest` SKIP identical), then run difftest for the touched functions.

## Drafted (not in the headers)
- `SaveSlot`: see `docs/raw_offsets_structs.md`; patch `docs/raw_offsets_saveslot.patch` applies it when the headers are free.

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

## Procedure and tools (2026-11-18)
1. `python3 tools/raw_offsets.py` lists what is left (4371 hits before the first batch, 3773 after it).
2. `python3 tools/raw_to_fields.py FILE --var V --type Struct [--func Fn] [--retype] [--extend] [--index-bytes] [--from-types u8]`
   rewrites `FLD8/16/32/P(V, N)`, `FLD(V, N, T)`, `*(T *)((u8 *)V + N)` and (u8 pointers) `V[0xN]` into `V->field`. It computes the
   layout of the struct from include/**/*.h (anonymous unions and structs are supported, named nested ones are not), keeps the
   value semantics (a `(s16)FLD16(..)` read drops the cast when the field is s16, a u16 read of an s16 field gets `(u16)`),
   `--extend` splits the `padXX` arrays of the struct into new fields named `f<OFF>`, `--retype` changes the declaration and the
   prototypes. Pointer arithmetic on a retyped variable (`p + 0x18`, `p++`) changes meaning: the tool lists "other use" lines,
   fix them by hand (`(u8 *)p + 0x18`).
3. `python3 tools/rewrite_check.py [--show-all] [files]` (WSL, needs the MIPS compiler) compiles HEAD and the working tree at -O1
   without store merging and compares the machine code per function: a rewrite that changed an offset, width or sign shows up
   (it found a wrong union layout and two pointer-arithmetic rescalings). Differences that remain must be read: reordering,
   a dropped `andi 0xffff`, lh+lhu merged into one load are harmless.
4. Build all modules (`make reimpl*`); the -Os output may differ from before for the touched functions (the optimiser sees
   struct member types now). Functions that were verified by difftest need a new difftest run (ReactToHit, HitReactionState: done).

## Done
- `Fsm` is now a typedef of `FileSlot`: the slot memory has two views (file slot / state machine) as anonymous unions, so state
  functions take `Fsm *` and every `FLD16(f, 0x32)` is `f->state`. (Do not give the union a `u8` array: the char member makes GCC
  assume more aliasing and changes two functions.)
- `Particle` (0x2C bytes) covers the particle update / init / pool code of overlay2: particles.c, particlekinds.c, particlepool.c (-Os code
  changed in 32 functions by the store merging of adjacent halfwords; harmless, they are not verified by difftest yet).
- `EnemyObj` (0xC0 bytes, fields named by offset except x/y/z and `data`) and `EnemyRec` (the 0x24 byte spawn record behind a world object, `EnemyObj.data`) cover enemies.c (353 -> 17 raw accesses). It is NOT an `Actor`: the first 0x30 bytes match, 0x34 is a pointer here. `EnemyRecordTable` records (210 bytes, `rec` in some functions) are a third type, not done. Lesson: a field read as `u16` but declared `s16` changes `lhu` to `lh`; harmless for compares with small positive constants, check the `-O1` diff of `tools/rewrite_check.py` for anything else.
- `FxObj` (0x80, Fsm.obj of the projectile / effect state functions of overlay2/actorfx.c: position, `rot[3]` / `vel[3]` / `acc[3]` as unions with the old f10.. names, timer f3E, `target` at 0x44, colour bytes `b4C[4]`) and `Particle` / `Actor` retyped in actorfx.c (599 -> ~300 raw accesses there). Variables are found by their initialiser (`= f->obj`, `= (u8 *)FLD32(x, 0x44)`, `= AllocParticle(..)`, `= FLD32(CurrentScene[0], 0x38)` -> player Actor).
- `MocapObj` (0x11D0, game.h) now covers mocap.c (209 -> ~25): `u8 *a` is retyped everywhere in the file. difftest found a real bug of the rewrite there (`a + 0x8D0` on a struct pointer scales by sizeof; fixed to `(u8 *)a + 0x8D0`); `tools/rewrite_check.py --norm` also shows it (it ignores register names and branch targets).
- Pass over existing types (`/tmp`-style driver, not kept): every variable already declared as `Actor *`, `ModelEntry *`, `MapObj *`, `SpawnRec *` ... with FLD accesses was converted (about 100 accesses in player.c, effects.c ...).
- `tools/fix_ptr_casts.py FILE` (WSL) adds `(T *)` casts for the "incompatible pointer type" warnings that a retype causes; use it, then give the callee parameters the struct type where it is obvious.
- Danger list of a retype: pointer arithmetic (`a + 0x8D0`, `p++`), `sizeof`, comparisons with `-1` of a field whose signedness was guessed, and `u8 *` helpers that take the object (casts hide that they are really the struct).
- pickups.c and boss_ai.c converted (`FxObj` for Fsm.obj of effect / pickup state functions, `EnemyObj` for the boss AI hub; FxObj.0x44 is a union `target` / `w44`). `raw_to_fields.py --retype` is now atomic: if any access has no field it writes nothing, so a variable is never half converted. Total raw accesses: 4371 -> 2634. Biggest left: vehicle.c 325, actorfx.c 235, weaponfx.c 206, cape.c 167, enemies2.c 163, damage.c 159, triggers_lights.c 126, player.c 118.
- Platforms (2026-11-19): `PlatEnt` (20 byte entry of `MapObj.plats`, 0x250) and `PlatObj` (the object of a PlatformState slot, starts like an Actor, `ent` 0x34, `rec` 0x38, `snd` 0x3E, `target` 0x40) cover the lift code of overlay2/vehicle.c (296 -> 212 raw hits; all 13 platform functions pass difftest -n 600). Lesson: a `u32` field compared with an `s32` is an unsigned compare; typing it `s32` turns `sltu` into `slt`, so keep a `(u32)` cast. Left in vehicle.c: the `Vehicle`/object code (`obj` 0x104-0x124 direction bytes, `FLD` on `o`/`obj`), start position save block (0x12C8).
- Scanner widened (2026-11-19): `tools/raw_offsets.py` now also counts `((u32 *)p)[0x34 / 4]` / `((s16 *)p)[n]`, `p[0x34 / 4]`, `(u8 *)p + 0xN` without a dereference, `*(T **)(..)`, nested `*(T *)(*(u8 **)(..) + N)` chains and two digit `p[0x13]`; matches are de-duplicated by position. `--loose` adds `rec[0xA]` and plain `ptr + 0xNN` (may be real arrays or integers). The total is therefore not comparable with the older numbers: **2399 with the old scanner = 3199 with the new one (strict), 3823 loose**. Biggest now: vehicle.c 245, actorfx.c 244, weaponfx.c 231, pickups.c 188, enemies2.c 181, triggers_lights.c 169, cape.c 167, player.c 153, batcomp2.c 136.
- Map block header (2026-11-19): `MapHeader` (counts at 0x5A pickups / 0x5C actor records / 0x60 platforms) and the table pointers of `MapObj` 0x244-0x258 (`pickups` 0x248, `actors` 0x24C, `plats` 0x250, from ParseMapHeader); `MAP_HEADER(m)` replaces `*(u8 **)(*(u8 **)(obj + 0x228) + 4)` chains (actorrec.c, objreaction.c, pickups.c, vehicle.c). `MapUnit.base` stays `const u8 *` because map.c does byte arithmetic on it. Trap met again: after retyping `host` to `MapObj *`, `host + 2` / `host + 0x670` scaled by sizeof (3408 instead of 2) - rewrite_check showed `lh 3408(r)`; use fields (`host->f02`, `host->req670`). difftest: all actorrec / objreaction / pickups functions pass except SpawnPiecePickups and GetShotDamageIndex, which fail identically at HEAD.

## Pass over all files (2026-11-19, in progress): method and state
Method (user rule: file by file, finish one before the next): read the file, decide the type of every variable from its initialiser,
convert with `tools/raw_to_fields.py --var V --type T --func F --retype --extend --index-bytes` where the variable is simple and by hand
(script files in the scratchpad: exact `str.replace` with a count assertion) where it is not; then `python3 tools/rewrite_check.py --norm FILE`,
build the module, `python3 tools/difftest.py -m ovl2 -n 600 -j 3 --no-sym --no-cache <all functions of the file>`; compare failures with
HEAD (`git stash`, rebuild, same difftest) - several functions fail at HEAD already and are not regressions.
Done: pickups.c, actorrec.c, vehicle.c, actorfx.c, weaponfx.c, enemies2.c, cape.c (scanner shows 0 or an explained rest).
New shared types: `PickupEnt`, `ProjKind` (40 byte ProjectileKinds / ShotDamageRecords record), `PlatEnt`/`PlatObj`, `VehKind`, `SpawnerRec`/`SpawnerObj`, `CapeObj`/`CapeNode`/`CapeQuad`,
`MapHeader` (+ `MAP_HEADER(m)`), `SaveSlot` (game.h); `FxObj`, `Actor`, `EvScript` moved to game.h so core files can use them;
`FsmParams` is the 28 byte actor record; `Vehicle.pt[9]` and `MocapObj.pt[12]` (at 0x10F8) are 16 byte `Vec3` point arrays;
`Actor.mocap` is `Actor.f68` as `MocapObj *`; `FxObj.proj` is the projectile kind record at 0x44.
Traps met: (1) after a retype `p + N` scales by sizeof (use fields / `(u8 *)p + N`); (2) a `u32` field compared with an `s32` is an unsigned compare - keep
a `(u32)` cast; (3) a union `{u16 f00; u32 w00;}` is 4 bytes, so a following `pad02[2]` shifts the whole struct - difftest found it; (4) GCC store merging
of adjacent field stores faults on the stub's bogus unaligned pointers: `-fno-store-merging` in the file cflags (weaponfx.c); (5) tools/raw_to_fields.py
`--extend` can mis-order fields when two offsets are added in one run: read the struct afterwards.
Known failures at HEAD that are NOT regressions (ovl2): SpawnPiecePickups, GetShotDamageIndex, AllocActorParticle, AddPlayerStatusEffect, GuidedProjectileState,
BouncingThrownObjectState(2), SpawnProjectile, DrawFlareSpiral, MuzzleFlashState, InitEnemyObject, EnemyHitState, CleanupBossHelper, FillObjectVertexCache.
Scanner: now also counts computed offsets `FLD*(p, 0xN + expr)`, ignores comment lines, `--loose` adds `rec[0xA]` and `ptr + 0xNN`.

## Status 2026-11-19 (manual pass over the remaining sources)
Scanner hits 450 -> ~90. Converted by reading every line: core (map, textures, vram/asset, pad, screenfx, fileiocd, music, psx,
loadscr, mapquery, menus/sfx/spu), mocap (mocap, bsf_bmc, skin), overlay1 (frontend, plasma2), overlay2 (player, vehicle, enemies and the
script handlers), overlay4 (nostalga), overlay5 (batcomp2), overlay6 (saveload).

New shared types in `game.h`: `VramEntry` (TexSlot entries, MapCtx.pic/clut), `Menu`/`MenuItem`/`MenuInput` (one definition instead of
three), `AnimKey`/`AnimBody`/`AnimChunk`/`AnimStep` (mocap animations; `MocapObj.anim/list/pose/held/queue/pt`), `EventRecord`/`EventGroup`,
`ActorKindSave`, `ScriptCmd` (4 byte script / message command: op, a, b, c), `TileRec` for every block record pointer (`Actor.tile`,
`Vehicle.f30`, mapquery API), `Vehicle` is the object a player carries (`Actor.f4C`).
In the overlays: `HintRecord`/`MessageRecord`/full `BatCompState` (ovl5.h), `Ovl1Grad`/`Ovl1PalStep` (ovl1.h), `ComboRec`, `HitObj.model`.

Left on purpose:
- Hand-written GTE render core (`core/render.c` PRIM_H/PRIM_W macros, `RayCone.c`, the byte offsets of `skin.c` GTE loads) - cannot be verified,
  planned for a final pass.
- Index constants into data tables, not struct fields: `GlobalByteTable[N]` (script Var numbers), `AreaVariant[0x54..]`, `PadButtons[]` /
  `PadHeldState` byte views (they are one pad state struct spread over several symbols: needs a symbol-file change), `D_800627xx` tables.

Lesson: a pointer whose pointee type changes (`MapObj.table` became `TileRec *`) silently rescales pointer arithmetic written in bytes:
`player.c` / `vehicle.c` kept `table + a * 8 + b * 8` (8x too far). A difftest of work tree vs HEAD cannot see a bug that is already in
HEAD: compare against the original asm (difftest default) or against an older tree. Check a type change with a full `difftest -m <module>`.
