# Repository structure

- `src/`: own C code; `src/reimpl/` for code that does not match byte-for-byte. Since 2026-11-18 the files follow `docs/source_layout_map.tsv`: `src/reimpl/core/*.c` and `src/reimpl/mocap/*.c` (main EXE), `src/reimpl/overlayN/*.c` (overlay N), one file per hypothetical original source file, functions in address order, `?` in the map = guessed name (the file's first comment says so). Older status files below still use the old block names (`text_80031BF0`, `core_map`, `ovl2_player` ...): find a function's file through `python tools/layout_map.py --tsv OUT` or grep.
- `include/`: headers.
- `config/`: splat config, linker script templates.
- `docs/`: notes (`workflow.md`, `file_formats/`).
- `tools/`: helper scripts, no proprietary files.
- `symbol_addrs.txt`: address -> name map.
