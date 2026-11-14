# CLAUDE.md: project context

Read this file first when resuming work.

## What this is
Repository `bat_credit_card_decomp`: an unofficial decompilation and reimplementation of the PS1 game Batman & Robin (1998). Goal: a working reimplementation in C. **Byte-identical output with the original is NOT required.**

The author's repository naming convention: underscores (`snake_case`), not hyphens.

## Hard rules (legal hygiene)
Never break these:
1. **Never commit:** disc images, the original EXE, extracted assets, generated assembly (`asm/*.s`), PsyQ/SDK files, built binaries.
2. All of the above is in `.gitignore`. Before every commit, check `git status` for anything that shouldn't be there.
3. Only original work goes into the repository: C code, `symbol_addrs.txt`, splat configs, linker scripts, build scripts, documentation.
4. Do not use leaked original source code and do not copy from it.
5. Do not add logos, official artwork, or screenshots showing original assets to the README.
6. Always keep the disclaimer in the README and repository description: unofficial project, no assets included, requires your own copy of the game.
7. Tools for viewing/editing assets live in a separate repository, `bat_credit_card_tools`, not here.

## Naming
- Unknown functions: `func_<address>` (e.g. `func_80012345`).
- Data: `D_<address>`; jump tables: `jtbl_<address>`; local labels: `.L<address>`.
- Once the purpose is understood, rename **in `symbol_addrs.txt`** (not by editing the asm), e.g. `Player_Update = 0x80012345; // type:func`.
- In C code, keep a comment with the original address next to each function: `// 0x80012345`.

## Workflow
1. The user's disc image goes into `disc/`.
2. The main executable is extracted from the image (name like `SLUS_xxx.xx`; **the exact name and addresses are not determined yet, check against the image**).
3. splat generates asm locally into `asm/` (never goes into git).
4. Use m2c (mips2c) or Ghidra for a first C draft, then refine by hand.
5. Verify behavior against the original in an emulator (DuckStation etc.) using a debugger.
6. Until a function is rewritten, it is pulled in via `INCLUDE_ASM` from the local `asm/`.
7. A rewritten function replaces its `INCLUDE_ASM`.

## Repository structure
- `src/`: own C code; `src/reimpl/` for code that does not match byte-for-byte.
- `include/`: headers.
- `config/`: splat config, linker script templates.
- `docs/`: notes (`workflow.md`, `formats.md`).
- `tools/`: helper scripts, no proprietary files.
- `symbol_addrs.txt`: address -> name map.

## Current status
- [x] Repository skeleton, `.gitignore`, README, documentation.
- [x] Main EXE: `SLUS_003.93`, loaded at `0x80010000` (header 0x800), PC `0x80061868`, gp `0x80069D58`.
- [x] splat configs: `config/main.yaml` (EXE) and `config/ovl{1..6}.yaml` (overlays; bases for 1/2/5/6 are from the author's notes, OVL4 = 0x8001E000 is our estimate, OVL3 is a 20-byte stub with a placeholder base). Run `tools/split_all.sh`.
- [x] Toolchain for the matching asm build: `mipsel-linux-gnu-{as,ld,objcopy}` in WSL, `make check`. EXE and OVERLAY1-6 all rebuild byte-for-byte.
- [x] Imported Ghidra function names (`docs/ghidra_exports/*.csv`) via `tools/import_ghidra_funcs.py` into `symbol_addrs*.txt`. Names must be unique across modules (one link namespace).
- [ ] Confirm OVERLAY4 base (0x8001E000, unconfirmed) and OVERLAY3's purpose. The German demo disc (SCED-01739) has an earlier build without OVL3/4/6, so it cannot answer either.
- [x] EXE is split into 49 segments: rodata (strings, jump tables) typed, data holes separated, `psyq_libs` (0x8005030C-0x800619F4, SDK code), and 20 `source/*.c` files located by their assert strings (`tools/find_source_anchors.py`); their extents are minimal, the rest is `text_<addr>`.
- [x] `psyq_libs` matched against PsyQ 4.0 LIB modules with `tools/psyq_match.py EXE <PSX/LIB dir>`: 97% of 0x8005030C-0x800619F4 (69244 of 71400 bytes) is byte-identical (relocations masked), so the game was linked with the same SDK version. Segment is split into 26 per-library runs (`psyq_<lib>_<addr>`; names are approximate where tiny stubs exist in several libs). The first 0x8005030C-0x80050AF4 (2 KB) is not PsyQ, probably game code.
- [x] PsyQ function names from the LIB symbols are in `symbol_addrs.txt`.
- [x] SDK data symbols (~95, e.g. `_spu_RXX`, `CD_status`, `StRingIdx1`) and static SDK functions are named in `symbol_addrs.txt`: `tools/psyq_objs.py` writes `build/psyq_data_syms.txt` and `build/psyq_local_syms.txt`, `tools/merge_psyq_data.py` appends them. `rodata_a` and `data_c` are split by owner: `rodata_game`/`data_game`/`data_sdata` (game) and `psyq_<lib>_rodata`/`psyq_<lib>_data` (SDK, boundaries from the lib module order, see `build/psyq_sections.txt`). Remaining `D_*` in SDK blocks are private tables of modules with no public names; `data_sdata` (237 `D_*`) may still hold SDK `.data` of unmatched modules.
- [x] Real PsyQ objects are linked: copy your PsyQ `PSX/LIB/*.LIB` to `psyq/lib/` (git-ignored); `make` then runs `tools/psyq_objs.py`, which builds `build/asm/main/psyq_*.o` from the library modules (real relocations; unmatched bytes copied from the EXE) and `build/psyq_syms.ld`. Without `psyq/lib` the asm is used. `make check` still passes for all modules.
- [ ] Refine file extents (unattributed `text_<addr>` gaps), split `rodata_a` per file, split `psyq_libs` per PsyQ library and try linking real PsyQ objects.
- [x] Overlays split structurally: head is typed `rodata` (strings, jump tables), code is cut per `source/overlayN/*.c` via `tools/find_overlay_files.py` (OVL1: frontend, logos; OVL2: player, gamep1, cameras, vehicle, clues, batcomp, enemies; OVL4/5/6 have one source file each, whole code range assigned to it; gaps are `text_<addr>`). Extents are minimal, as in the EXE. `make check` passes for all 7 modules.
- [ ] Per-file split of overlay rodata (head) and data (tail).
- [x] C flow for `src/reimpl/`: MIPS GCC `-Os`, `make reimpl` writes each C function over its asm slot (`tools/reimpl_build.py`, output `build/main_reimpl.bin`); `tools/difftest.py` compares original vs C in Unicorn on random inputs. Functions done and verified with difftest: 16 trivial stubs (exe_stubs.c), core_strings, core_ilist, core_menus, core_overlay, core_mcdfile, core_fileiocd, core_fileio, core_ifffile, core_sfx, core_main, core_loadscr, core_movie, core_psx, core_screenfx, core_models, core_textures, core_RayCone (with the ray walker func_80025CCC and its 4 small neighbours from text_80025AD4), mocap_mocap, mocap_bsf_bmc, 8 helpers of text_80028E08 (matrix builders; func_80029830 uses the GTE and waits, as do the two script interpreters func_80028E18 / func_8002914C) (see `python tools/port_status.py`). Full `python3 tools/difftest.py -n 1500` passes for all 62 functions (~2-3 min on 16 cores; `-j N` sets the worker count; Asset_Load_Blocking, IFF_Setup, Mcd_SetupEntry fault in ~10-15% of runs in the original, at the same pc as the C version, probably a BIOS call: the part after the fault is not compared). Sfx_Flags is declared `u16 Sfx_Flags[]` because it lies outside gp range and must not go to sdata. `tools/split_all.sh` does not work from WSL (the venv is Windows): run splat from Windows (`.venv\Scripts\python.exe -m splat split config/main.yaml`), `make` in WSL; re-run splat after renaming symbols, otherwise `make reimpl` does not see them. Core_MainLoop uses bit-mask state classes instead of the original jump table (a switch without a jump table does not fit the slot). difftest now also stubs overlay functions known only by address (declare them in include/game.h). difftest: stubs return values that fit their prototype's return type; `sprintf`/`strcpy`/`strcmp` run natively; stack pointers passed to stubs are compared by content only if listed in `STACK_ARGS` (difftest_setups.py), by default as an 8-byte string; run mutation checks (change a constant in the C, the test must fail) for every new function (`build/mutate.sh` is a local helper, not in git). difftest return values of pointer type are compared (a regex bug used to treat `void *f()` as `void`). Files with many small helpers need `/* cflags: -fno-inline -fno-ipa-pure-const */` or GCC removes/moves the calls the trace compares. A stub that is only partly inside the range where original and C differ must still be re-applied as a whole (fixed once: it hid a corrupted stack). Functions larger than their original slot are linked into an overflow area (0x80180000, `build/main_reimpl.ovf` + `.ovf.json`) and the slot holds `j target; nop` (slot >= 8 bytes); difftest loads the area and stubs overflow addresses too; `SsUtVibrateOn`/`_SsVmDamperOff` are in REAL_FUNCS because the asm of func_80026FD0/func_80031FF4 falls through into them. exe_small.c holds ~90 small leaf functions. The sound system is being ported bottom-up: text_8003EC60.c (SPU voice layer + menu helpers, done), text_8003FF00.c (envelopes, channels, music state machine, CD audio, pad input, music script interpreter and song slots; complete: 126 functions, 0x8003FF00-0x80045FE0; its setups are in tools/difftest_setups_sound.py, which is merged into difftest_setups.py). tools/dump_func.py prints a function's asm without the address columns. New data symbols that the asm only reaches with an offset (e.g. D_80082888, D_80080630) go into symbol_addrs.txt, then re-run splat from Windows. difftest used to print SKIP (identical) when only the first bytes of a function matched the original; it now checks the whole slot (this found a u32/u16 mix-up in func_80040D68). text_8003FF00.c is finished (difftest + mutation checks; setups in tools/difftest_setups_sound*.py, the last part in sound8; stub results that keep a counter must count per machine via attributes of `m`, because original and C share the same `rets`; a struct copy in C becomes a memcpy call, write the fields out); next: text_800460DC and the other unported `text_*` blocks (`python tools/port_status.py --next 10`).
- [x] Porting tracker: `docs/port_tracker.md` (generated by `python tools/port_status.py --tracker`) shows per C file verified / converted-untested / todo. After a file passes difftest + mutation check, add `@<cfile>` (or function names) to `docs/port_verified.txt` and regenerate. Currently untested: core_map (35 funcs), text_8002DBF0 (24).
- [ ] Create the separate `bat_credit_card_tools` repository.
- Decisions: port the EXE first, overlays after (docs/porting_plan.md). A port to another platform may be needed later, so ported C must follow the "Keeping the code portable" rules in that plan (platform boundary = PsyQ SDK calls, exact-width fields, no memory-map assumptions).

## Notes for Claude Code
- Do not invent addresses, file names, or values: if unknown, mark them `TODO` and ask the user or check against the image.
- Communicate with the author in Russian; code and code comments in English.
- Fixed-point values and angles in C are written PsyQ-style (`ONE`, `ONE / 2`, `ANGLE_FULL`, `ANGLE_QUARTER` from `include/types.h`), never as hex like `0x1000`; types stay plain integers (details in docs/porting_plan.md, "Keeping the code portable").
- Commit and push only when the user asks.
- At the end of every work iteration (a finished batch of functions, a tooling change) give the author a suggested commit title in English, 8-10 words, imperative, written as a proper sentence: capital first letter and a full stop at the end, correct punctuation throughout, e.g. `Convert more core modules to C.` Only suggest it; do not run git commit unless asked.
