# Workflow

## 0. Requirements
- Python 3 and `splat64` (`pip install splat64[mips]`)
- Your own disc image of the game (not included in the repo)
- A tool for extracting files from the image (e.g. `7z`, `mkpsxiso`/`dumpsxiso`, `jpsxdec`)
- Optional: Ghidra, m2c (mips2c), an emulator with a debugger (DuckStation)

## 1. Setup
1. Put the image into `disc/`.
2. Extract the main executable (name like `SLUS_xxx.xx`) into `disc/` or `build/`.
3. Fill in `config/splat.yaml` with real values (file name, sha1, load address, size, segments). It currently contains placeholders.

## 2. Generating asm
```
splat split config/splat.yaml
```
The output goes into `asm/` and is not committed to git.

## 3. Naming
- Unknown: `func_<address>`, `D_<address>`, `jtbl_<address>`.
- Understood: rename in `config/symbols/symbol_addrs.txt`:
  ```
  Player_Update = 0x80012345; // type:func
  ```
- Put per-function notes in `docs/` or in comments next to the C code.

## 4. From asm to C
1. First draft: m2c / Ghidra.
2. Refine by hand in `src/`.
3. Verify behavior in an emulator.
4. Replace `INCLUDE_ASM` with your own function.

## 5. What not to commit
See `.gitignore`. Before committing: run `git status` and make sure there are no images, EXEs, assets, `.s` files, or SDK files.

## 6. File formats
Write format descriptions (structure, not data) in `docs/file_formats/`.

## Real PsyQ objects (optional)

The SDK part of the main EXE (`psyq_*` segments) was linked from PsyQ 4.0 libraries. If you own them,
copy `PSX/LIB/*.LIB` to `psyq/lib/` (git-ignored, never commit it). `make` then calls
`tools/psyq_objs.py`, which finds each library module in the EXE (relocated words masked), writes an
ELF object per `psyq_*` segment with real relocations (bytes of modules it could not match are taken
from the EXE) and `build/psyq_syms.ld` with the addresses of the data symbols they reference.
`tools/analysis/psyq_match.py` is the read-only report version of the same matching.

## C reimplementation

C code lives in `src/reimpl/*.c` and only has to behave like the original, not match it byte for byte.

* One function per original function, with the original address in a comment (`// 0x8002CA7C`) and the
  name from `config/symbols/symbol_addrs.txt` (rename it there once the purpose is clear).
* Declare what the function uses in `include/game.h` (prototypes of callees, `extern` for game data).
  Data and code that are not understood yet are referred to by their `D_<addr>` / `func_<addr>` names.
* `make reimpl` (WSL) compiles the C files with the MIPS GCC (`-Os`), links each function at the address of
  the asm function with the same name and writes it over that function in `build/main_reimpl.bin`.
  Every other address stays the same, so overlays and pointer tables keep working. A function that is
  bigger than the original is linked into an overflow area (`0x80180000`, written to `build/main_reimpl.ovf`
  with `build/main_reimpl.ovf.json`) and its slot gets `j <overflow>; nop`, so a slot needs at least 8 bytes.
  The build prints `-> overflow` for such functions. New static data is not supported yet: use the existing
  data symbols. Staying in the slot is still nicer (byte-identical output is skipped by difftest as
  "identical"), so a few bytes too much can be tuned away per file with
  `/* cflags: -fno-shrink-wrap -fno-reorder-blocks */` at the top of the C file (see `core_ilist.c`).
* `make check` still builds the pure asm version and compares it with the disc.
* `python3 tools/difftest.py` (needs `pip3 install unicorn`) runs the original and the C version of each
  reimplemented function in an emulator on the same random inputs (arguments, stack, game data). Callees
  are stubbed and their calls compared, together with the return value, memory writes and callee-saved
  registers. A reimplementation is accepted when it passes; then verify in the emulator as usual.

### PS1 disc files

Run `make reimpl-files` from WSL or Linux after splitting your own disc. It builds the MIPS C reimplementation
over the original modules and writes `build/ps1-files/SLUS_003.93` and `build/ps1-files/MISC/OVERLAY1.OVL`
through `OVERLAY6.OVL`. Use the executable and all six overlays from the same build.

The PS-X EXE loads the overflow code for every module above the reduced heap, below the original stack reserve.
The overlay files keep their original sizes and entry offsets. To build a disc image, replace these seven files
in your own disc layout and preserve the XA/STR sector formats and CD audio tracks.
