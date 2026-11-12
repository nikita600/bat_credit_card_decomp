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
- Understood: rename in `symbol_addrs.txt`:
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
Write format descriptions (structure, not data) in `docs/formats.md`.

## Real PsyQ objects (optional)

The SDK part of the main EXE (`psyq_*` segments) was linked from PsyQ 4.0 libraries. If you own them,
copy `PSX/LIB/*.LIB` to `psyq/lib/` (git-ignored, never commit it). `make` then calls
`tools/psyq_objs.py`, which finds each library module in the EXE (relocated words masked), writes an
ELF object per `psyq_*` segment with real relocations (bytes of modules it could not match are taken
from the EXE) and `build/psyq_syms.ld` with the addresses of the data symbols they reference.
`tools/psyq_match.py` is the read-only report version of the same matching.
