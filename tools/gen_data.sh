#!/bin/sh
# Regenerate everything under src/data in the right order (needs build/<module>.bin images and MSYS2 mingw32 gcc for the size probe).
#   1. inventory (tools/data_inventory.py)  every game variable with its address, module and declared type
#   2. layout    (tools/codegen/gen_layout.py)      typed state, simple importers and object metadata
#   3. reloc     (tools/codegen/gen_reloc.py)       source sites of data and function references
#   4. objects   (tools/codegen/gen_objects.py)     per-object imports, linker aliases and named bindings
#   5. ovltab    (tools/codegen/gen_ovltab.py)      the entry tables of the loadable overlays
set -e
cd "$(dirname "$0")/.."
python3 tools/data_inventory.py > /dev/null
python3 tools/codegen/gen_layout.py
for m in ovl5 ovl1 ovl2 main; do python3 tools/codegen/gen_reloc.py "$m"; done
python3 tools/codegen/gen_objects.py
python3 tools/codegen/gen_ovltab.py
