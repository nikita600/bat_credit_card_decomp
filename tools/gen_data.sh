#!/bin/sh
# Regenerate everything under src/data in the right order (needs build/<module>.bin images and MSYS2 mingw32 gcc for the size probe).
#   1. inventory (tools/data_inventory.py)  every game variable with its address, module and declared type
#   2. layout    (tools/codegen/gen_layout.py)      typed per-module data objects: layout_<module>.c / .ld, build/reloc/objects_<module>.tsv
#   3. reloc     (tools/codegen/gen_reloc.py)       the function words and address words of every module: relocfunc_<module>.c
#   4. funcs     (tools/codegen/gen_funcs.py)       the registry of the functions that game data points at
#   5. ovltab    (tools/codegen/gen_ovltab.py)      the entry tables of the loadable overlays
cd "$(dirname "$0")/.." || exit 1
python3 tools/data_inventory.py > /dev/null
python3 tools/codegen/gen_layout.py
for m in ovl4 ovl5 ovl6 ovl1 ovl2 main; do python3 tools/codegen/gen_reloc.py $m; done
python3 tools/codegen/gen_funcs.py > /dev/null
python3 tools/codegen/gen_ovltab.py
