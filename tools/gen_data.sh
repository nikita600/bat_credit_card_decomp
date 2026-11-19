#!/bin/sh
# Regenerate everything under src/data in the right order (run in WSL / Linux with gcc -m32, needs build/<module>.bin images).
#   1. defs   (tools/gen_defs.py)   the definitions of the game variables
#   2. sizes  (nm -S of the compiled defs)   exact object sizes for the next two steps
#   3. init   (tools/gen_init.py)   where the starting values lie in the user's files
#   4. reloc  (tools/gen_reloc.py)  the address words and the registry of the objects
#   5. funcs  (tools/gen_funcs.py)  the registry of the functions that game data points at
# The defs files include init_/reloc_ files, so those are generated first as they are and compiled again at the end.
cd "$(dirname "$0")/.." || exit 1
MODS="ovl4 ovl5 ovl6 ovl1 ovl2 main"
mkdir -p build/reloc
F="-m32 -c -w -fno-builtin -DPLATFORM_PC -Iinclude"
for m in $MODS; do python3 tools/gen_defs.py $m | head -1; done
# the defs files include init_/reloc_ files of the previous run: empty them so that the compile cannot fail on a removed variable
for m in $MODS; do : > src/data/init_$m.inc; : > src/data/reloc_$m.inc; done
for m in $MODS; do
  gcc $F src/data/defs_$m.c -o build/reloc/d_$m.o &&
  nm -S build/reloc/d_$m.o | grep -E " [BDCR] " | awk '{print $4, strtonum("0x"$2)}' > build/reloc/sizes_$m.txt
done
for m in $MODS; do python3 tools/gen_init.py $m; python3 tools/gen_reloc.py $m; done
python3 tools/gen_funcs.py > /dev/null
python3 tools/gen_ovltab.py
for m in $MODS; do
  printf "%s: " $m; gcc $F src/data/defs_$m.c -o build/reloc/d_$m.o 2>&1 | grep -c error
done
nm build/reloc/d_*.o | grep -E " [BDCR] " | awk '{print $3}' | sort | uniq -d | sed 's/^/DUPLICATE SYMBOL: /'
