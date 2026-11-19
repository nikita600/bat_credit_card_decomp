#!/bin/sh
# Build and run the EXE relocation test on a 32-bit capable Linux / WSL (gcc -m32, no 32-bit libc needed). Needs your own disc/ files.
cd "$(dirname "$0")/.." || exit 1
D=build/hosttest_main
rm -rf $D; mkdir -p $D
F="-m32 -w -ffreestanding -fno-builtin -fno-stack-protector -DPLATFORM_PC -Iinclude"
grep '^void ' src/data/funcs_main.c | sed 's/(void);/(void) {}/' > $D/stubs.c     # the real functions are not linked here
for f in src/data/defs_main.c src/data/funcs_main.c platform/pc/data_init.c platform/pc/reloc.c tools/test_reloc_main.c $D/stubs.c; do
  gcc $F -c $f -o $D/$(basename $f .c).o || exit 1
done
gcc -m32 -nostdlib -static -Wl,-e,main -o $D/test $D/*.o && $D/test "$@"
