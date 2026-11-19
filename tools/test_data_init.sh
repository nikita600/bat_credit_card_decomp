#!/bin/sh
# Build and run the data loader test on a 32-bit capable Linux / WSL (gcc -m32, no 32-bit libc needed). Needs your own disc/ files.
cd "$(dirname "$0")/.." || exit 1
mkdir -p build/hosttest
F="-m32 -w -ffreestanding -fno-builtin -fno-stack-protector -DPLATFORM_PC -Iinclude"
gcc $F -c src/data/defs_ovl6.c -o build/hosttest/defs_ovl6.o &&
gcc $F -c platform/pc/data_init.c -o build/hosttest/data_init.o &&
gcc $F -c platform/pc/reloc.c -o build/hosttest/reloc.o &&
gcc $F -c tools/test_data_init.c -o build/hosttest/test.o &&
gcc -m32 -nostdlib -static -Wl,-e,main -o build/hosttest/test_data_init build/hosttest/*.o && build/hosttest/test_data_init "$@"
