# Plan: lay the code out like the original source files

Goal: the C code (and later the asm segments) sit in files that look like what the developers had, so the repository reads as a
reconstruction of `source/core/*.c`, `source/mocap/*.c`, `source/overlayN/*.c` and not as "whatever block the splitter produced".
This is cosmetic for the binary (`make check` and difftest do not care), but it is the shape of the finished project.

## Current problem (numbers from `python tools/layout_map.py --moves`)

* Splat extents are minimal (first to last function that references an assert string), everything else is a `text_<addr>` block.
  That is why `core_fileio.c` holds 1 function and `text_80031BF0.c` holds 149 (35 KB, at least 5 domains).
* `exe_small.c` (98 functions) and `exe_stubs.c` (15) are spread over the whole EXE: they are leftovers of "small leaf
  functions", not a source file. Each function has to go back into the file it came from.
* Only 20 of ~60 EXE files and 10 of ~15 overlay files are known by name (assert strings). The rest are guesses.

## What the original build tells us (evidence to use)

1. **Link order = address order.** GCC 2.8 (PsyQ 4.0) emits functions as it parses them, one `.c` is one contiguous run, and the
   objects are linked one after another. The 20 `source/*.c` strings of the EXE appear in the rodata in the same order as their code.
2. **String pools are per file and contiguous, but not in first-use order**: a file's pool straddles its own assert string
   (map.c: pool 0x800234CC-0x800236C0 around the assert at 0x800236AC; OVL2 vehicle: `CreateLift` / `CreateNewVehicle` before the
   assert string, `SendBatCarToPlayer` after). So the extent of a file = every function that references any string of its pool,
   not only the one that references the assert. This stretches the minimal extents (map.c up to 0x80033454, player.c back to MoveActor).
3. **Jump tables** (`jtbl_*`) sit in the pool of the file that has the `switch`.
4. **Private data**: a global used by 2-8 functions that all lie in one run is a static or file global of that file. Counting such
   spans that cross each gap between two functions gives a boundary score (prototype, see below).
5. **Late out-of-line `static inline`** is emitted at the end of its file (see status_tracker.md): a boundary hint.
6. **Domain**: names from `config/layout/rename_map.tsv` (message slots, VRAM allocator, MIDI player, pad ...) group naturally.
7. **Compiler flags**: functions that need contradicting `cflags` (`-fno-jump-tables` ...) are probably not one file.
8. **Embedded data**: the 16 KB MIDI block at 0x800461E4 is data owned by a source file (right after ilist.c).

## Artefacts (already in the repository)

* `config/layout/source_layout_map.tsv`: the map. One row = address range = one hypothetical file, with confidence
  A anchored / L likely / G guess and the evidence. **This is the file to edit.** 58 rows: 46 for the EXE, rest for overlays.
* `tools/layout_map.py`: validates the map and reports `python tools/layout_map.py` (per file), `--moves` (current C file ->
  hypothetical files), `--asm` (current splat segment -> hypothetical files), `--uncovered`, `--tsv OUT` (per-function table).
* Not committed yet: `tools/analysis/layout_hints.py`, the boundary finder (reference spans of rodata / data / calls across each gap
  between two functions). A throw-away prototype already finds real boundaries (MBX_Handler = start of map.c, Overlay_Load,
  Models_AddEntry) but is noisy in runs of tiny functions, so it only suggests; a person decides.

## Naming and directories

* Directory = the original directory when an assert string tells it: `core/`, `mocap/`, `overlay1/` ... `overlay6/`.
* File name = the assert string when known; otherwise our own descriptive name with a `?` in the map (`core/vram?`).
  A guess never looks like a fact: the map keeps the `?` until evidence appears.
* Repository paths: `src/reimpl/core/*.c`, `src/reimpl/mocap/*.c`, `src/reimpl/overlayN/*.c`
  (today `src/reimpl/*.c` and `src/reimpl/ovlN/*.c`).

## Phases

1. **Map (done as a seed).** Block level for the whole EXE and all overlays. Review the rows with the author, fix guesses.
2. **Boundaries.** For each `G` row run the hints tool, read the asm at the candidate gaps, split the row. Order by size:
   OVL2 `unk_8009B620` (36 KB), `unk_800C604C` (37 KB), `clues.c` (49 KB, nothing ported yet), then EXE `sound?`, `objstate?`.
   Every finished split is a map-only commit.
3. **Move the C code** (DONE 2026-11-18 with `tools/layout_move.py`, see docs/claude/status_layout.md) (cheap and safe, no splat needed): a script moves ported functions between C files following the map.
   The binary does not change: `tools/reimpl_build.py` writes each C function over its own asm slot, `SETUPS` and
   `config/verification/port_verified.txt` are keyed by function name. What must follow the move:
   * the `/* cflags: ... */` comment of the new file (first 400 bytes): union of the flags of its functions;
   * `// 0xADDR` comments and descriptions stay with every function;
   * `@<cfile>` entries of `config/verification/port_verified.txt` must be expanded to function names before the move, otherwise they silently
     stop matching; then `python tools/port_status.py --tracker`;
   * `tools/modules.py` globs (`src_glob`) and the file keys in `port_status.py` when directories change;
   * functions ordered by address inside a file, and a check that addresses ascend and no foreign function sits in a range;
   * dissolve `exe_small.c` / `exe_stubs.c` first: the map says where every function goes.
   After each batch: `make reimpl` for the module, `nice python3 tools/difftest.py --no-sym -n 300 -j 4`, `make check`.
4. **Move the asm segments** (DONE 2026-11-18 with `tools/layout_resegment.py`) (needs splat): segments of `config/*.yaml` follow the map, one `asm` subsegment per hypothetical
   file with its final name; rerun splat from Windows; `make check` must stay byte-identical for every module.
   Until then asm and C layouts may differ: `port_status.py` joins them by function name.
5. **Static helpers.** The rule "no static functions in src/reimpl" (every function is a symbol of `build/main.elf`) cannot say
   "this was a `static inline` at the end of its file". It needs an exception with the order checked separately.
6. **Data.** (rodata DONE 2026-11-18, .data/.sdata/.bss deferred, see docs/claude/status_layout.md) Same idea for `.data/.sdata/.bss` and strings: each file owns the globals only it uses (`D_xxx` becomes a file
   global in that file), shared ones go to headers. Last, after names are applied.

## Decisions needed from the author

1. Are `?` names fine for the many files without an assert string, and do we mirror the original `source/` directory names in `src/reimpl`?
2. Move the C code first (phase 3, no splat) and the asm segments later (phase 4), or both at once per block?
3. Hand-written asm (render core `text_a1/a2`, `func_8002A160`): stays `.c` with inline asm, or is it laid out as `.s`?
