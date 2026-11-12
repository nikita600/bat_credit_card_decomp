# Porting plan (asm -> C)

Goal: a working reimplementation in C. Behaviour must match the original; bytes do not.
The plan is deliberately cut into small parts ("batches"): we never take a large file at once.

## Where we are

`python tools/port_status.py` prints the live numbers. At the start of the porting work
(game code only, the PsyQ SDK is linked from its own objects and is not ported):

| Module | Functions | Bytes | Notes |
|---|---:|---:|---|
| main (EXE) | 765 | 168 KB | 25 functions over 1 KB (34 KB); 571 functions up to 256 bytes |
| ovl1 (frontend/menus) | 90 | 33 KB | |
| ovl2 (gameplay) | ~940 | ~265 KB | 117 player, 109 enemies, 58 vehicle, the rest unattributed |
| ovl4 (Galaxian clone) | 14 | 5 KB | self-contained |
| ovl5 / ovl6 | 73 / 36 | 21 KB / 6 KB | self-contained |

Whole code base: 1918 functions, ~494 KB. 38 functions are 8-byte stubs (`jr ra; nop`), 91 contain a
`switch` (jump table), 10 use the GTE.

## What a batch is

* up to **8 functions or ~1.5 KB of asm**, whichever comes first, taken from the **same original file / the same
  address neighbourhood** (so they share types and data);
* a function larger than ~1 KB is a batch of its own;
* trivial 8-byte stubs are done together, all in one batch, once.

Order inside a batch: callees first, so that the types of what a function calls are already known.
`python tools/port_status.py --next 8 [--module main] [--file core_map]` suggests the next functions
(fewest not yet understood callees first, then small ones).

### Steps of one batch

1. Pick the batch (`port_status.py --next`), read the asm, write the C (first draft by hand; m2c can be
   added later). Original address in a `// 0xADDR` comment line right above the function.
2. Give names: functions and data in `symbol_addrs.txt` once the purpose is clear, types in `include/`.
3. `make reimpl` — each function must fit into the original slot (tune with the per-file `cflags` comment).
4. `python3 tools/difftest.py -n 3000 <functions>` — zero mismatches, and the interesting paths
   (errors, wrap-around, empty input) must show up in the run. If the tester cannot reach a path, extend the
   tester (pointee generators, stub behaviour), do not skip it.
5. Things the emulator cannot judge (hardware registers, DMA, GTE, timing) are listed in the commit/notes as
   "needs a check in DuckStation".
6. `make check` still passes (asm build untouched), update `CLAUDE.md` status if a milestone is reached.
7. Commit with a short message (about 10 words).

A function is done when it has a name, an address comment, a prototype in `include/`, and passes step 4.

## Tooling that has to exist first (each is its own small commit, done when the first batch needs it)

| # | Gap | Needed by |
|---|---|---|
| T1 | `-fno-jump-tables` (a `switch` must not create new rodata for now) | 91 functions with switches |
| T2 | overlay support in `reimpl_build.py` and `difftest.py` (EXE + overlay images, overlay symbols) | everything in ovl1-ovl6 |
| T3 | own static data in C (tables, strings): for now only existing data symbols can be used | functions with local tables |
| T4 | stub modes in `difftest.py`: "fail N times then succeed", configurable return values, struct generators taken from headers | loops, retry logic, parsers |
| T5 | GTE access from C (inline asm macros) | the 10 GTE functions, last |
| T6 | optional: m2c for first drafts | big functions |

## Phases

**Phase 1. EXE foundation** (~60 KB)
1. All 8-byte stubs of the EXE (19).
2. The files known from their assert strings, one file per batch: `core_fileio`, `core_fileiocd`,
   `core_ifffile`, `core_mcdfile`, `core_overlay`, `core_menus`, `core_sfx`, `core_main`, `core_loadscr`,
   `core_movie`, `core_models` (10), `core_textures` (14), `core_screenfx`, `core_psx`, `core_RayCone`,
   `mocap_*`, and `core_map` (35 functions, split in 5-6 batches).
3. Leaf functions up to 128 bytes in the unattributed EXE code (192 functions, 9 KB): memory, strings,
   lists, math. Batches of 8, in address order.

**Phase 2. EXE mid level** (~100 KB): the remaining `text_<addr>` regions of the EXE, one region after
another in address order (the Ghidra order follows the original file order, so each region becomes one
`src/reimpl/<guess>.c`). Big functions (25 over 1 KB) are single-function batches inside their region.

**Phase 3. Small overlays**, each is a milestone: `ovl4` (Galaxian clone, 14 functions), `ovl6` (save/load,
36), `ovl5` (Bat Cave, 73). Needs T2.

**Phase 4. OVL1** (frontend, logos, plasma): 49 functions in `frontend` first, then the unattributed code.

**Phase 5. OVL2** (gameplay, ~265 KB): `cameras`, `batcomp`, `clues`, `gamep1` (14, 8 KB), then `vehicle` (58),
`enemies` (109), `player` (117), then the unattributed `text_<addr>` regions in address order.

**Phase 6. Stragglers**: GTE functions (T5), functions that do not fit their slot even with compiler tuning,
anything left that was parked with a note.

**Phase 7. Leave the slots**: when whole regions are ported, build the C code with its own layout
(no asm, no slot limit), link the SDK objects, run it in the emulator end to end. This is the point where
"working reimplementation" is judged; platform ports are a separate decision.

## Rules that keep it safe

* One batch = one commit; `make check` (byte-identical asm) must keep passing at every commit.
* No game data in the repository (see `CLAUDE.md`): tests use random inputs, not extracted assets.
* Do not guess meaning: unclear data stays `D_<addr>`, unclear functions stay `func_<addr>`; rename only
  when the behaviour is understood.
* Do not skip a failing difftest case by weakening the tester without understanding the cause: the
  mismatch is either a bug in the C or a missing model of the environment (gp, stub arity, struct layout).
