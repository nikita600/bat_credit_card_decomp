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
- [ ] Determine the exact name and load address of the main EXE from the user's image.
- [ ] Fill `config/splat.yaml` with real values (currently a template with placeholders).
- [ ] Run splat and get the first asm.
- [ ] Choose a build toolchain (gcc mipsel / PsyQ via wine / something else).
- [ ] First named functions in `symbol_addrs.txt`.
- [ ] Create the separate `bat_credit_card_tools` repository.

## Notes for Claude Code
- Do not invent addresses, file names, or values: if unknown, mark them `TODO` and ask the user or check against the image.
- Communicate with the author in Russian; code and code comments in English.
- Commit and push only when the user asks.
