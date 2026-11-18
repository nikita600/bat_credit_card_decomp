# Naming

- Unknown functions: `func_<address>` (e.g. `func_80012345`).
- Data: `D_<address>`; jump tables: `jtbl_<address>`; local labels: `.L<address>`.
- Once the purpose is understood, rename **in `symbol_addrs.txt`** (not by editing the asm), e.g. `Player_Update = 0x80012345; // type:func`.
- Original naming style (PascalCase, verb + object, tasks end with `Task`) and name candidates from the game's strings: `docs/names_found.md`. Not applied yet; used in the later renaming pass.
- In C code, keep a comment with the original address next to each function: `// 0x80012345`.
- **Rename applied (2026-11-18):** the original-style names of `docs/rename_map.tsv` are now in `symbol_addrs*.txt`, the C code, `tools/` (setups, difftest) and `docs/port_verified.txt` (`python3 tools/apply_rename.py --apply`, idempotent only on a clean tree; dry run without the flag). Old `func_<addr>` / `D_<addr>` names are found through the map (`old_name`, `aliases` columns); `docs/claude/status_*.md` and `docs/file_formats/` still use the old names in prose. Unnamed rows keep `func_*` / `D_*`. Names of other modules are known to the build through all `symbol_addrs*.txt` (`tools/reimpl_build.py`, `tools/difftest.py`). Where one address had two C declarations (a function and a data alias) the second got a suffix + asm label (`GetObjectVisibility_NoArg`, `GetGroundDistanceShifted_1`, `GameStateU` in ovl1.h).
