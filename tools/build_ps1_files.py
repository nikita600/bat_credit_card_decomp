#!/usr/bin/env python3
"""Build the PS-X EXE and overlays for the disc from the C reimplementation."""

import json
import re
import struct
from pathlib import Path
from tempfile import TemporaryDirectory

from modules import Module, NAMES
from reimpl_build import build, overflow_plan, prepare


SECTOR = 0x800
RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
OUTPUT = Path('build/ps1-files')


def round_sector(size):
    return (size + SECTOR - 1) & -SECTOR


def main_symbols(mod):
    text = Path(mod.symbol_files[0]).read_text(encoding='utf-8')
    return {name: int(address, 16) for name, address in
            re.findall(r'^(\w+)\s*=\s*(0x[0-9a-fA-F]+)\s*;', text, re.M)}


def original_memory(mod):
    image = Path(mod.orig).read_bytes()
    names = main_symbols(mod)
    reserve_offset = mod.offset(names['HeapAreaStart'])
    end, = struct.unpack_from('<I', image, mod.offset(names['HeapAreaEnd']))
    reserve, = struct.unpack_from('<I', image, reserve_offset)
    starts_ends = struct.unpack_from('<6I', image, mod.offset(names['OverlayAddressTable']))
    starts, ends = starts_ends[::2], starts_ends[1::2]
    overlay_size = max(round_sector(stop - start) for start, stop in zip(starts, ends))
    if end != RAM_SIZE or reserve >= end or any(start < mod.base for start in starts):
        raise SystemExit('unexpected PS1 heap or overlay layout')
    return RAM_BASE + end - reserve, max(starts) + overlay_size, reserve_offset, reserve


def pack_exe(mod, image, overflow, heap_top, reserve_offset, reserve, old_top):
    load, size = struct.unpack_from('<II', image, 0x18)
    if image[:8] != b'PS-X EXE' or load != mod.base or size != len(image) - mod.hdr:
        raise SystemExit('unexpected PS-X EXE header')
    if not overflow:
        return image
    if load + size > heap_top or heap_top + len(overflow) > old_top:
        raise SystemExit('overflow code does not fit between the program and the original stack reserve')
    exe = bytearray(image)
    exe.extend(bytes(heap_top - load - size))
    exe.extend(overflow)
    exe.extend(bytes(old_top - heap_top - len(overflow)))
    struct.pack_into('<I', exe, 0x1C, len(exe) - mod.hdr)
    struct.pack_into('<I', exe, reserve_offset, reserve + old_top - heap_top)
    return exe


def check_overflow(mod, image, code, overflow_base):
    table = json.loads(Path(mod.out + '.ovf.json').read_text(encoding='utf-8'))
    if table['base'] != overflow_base:
        raise SystemExit(f'{mod.name}: overflow metadata has the wrong load address')
    for name, entry in table['funcs'].items():
        address = entry['addr']
        if not overflow_base <= address < address + entry['size'] <= overflow_base + len(code):
            raise SystemExit(f'{mod.name}: {name} is outside its overflow region')
        jump, nop = struct.unpack_from('<II', image, mod.offset(entry['slot']))
        if jump != 0x08000000 | ((address & 0x0FFFFFFF) >> 2) or nop != 0:
            raise SystemExit(f'{mod.name}: invalid overflow jump for {name}')


def main():
    modules = [Module(name) for name in NAMES]
    first = modules[0]
    old_top, heap_start, reserve_offset, reserve = original_memory(first)
    with TemporaryDirectory(prefix='ps1-work-', dir='build') as work:
        work = Path(work)
        for mod in modules:
            mod.objdir = str(work / mod.name)
            mod.out = str(work / f'{mod.name}_reimpl')
        prepared = [prepare(mod, hardware=True) for mod in modules]
        sizes = [overflow_plan(plan)[1] for plan in prepared]
        heap_top = old_top - round_sector(sum(sizes))
        if heap_top <= heap_start or heap_top % SECTOR:
            raise SystemExit('there is no room for the overflow code above the PS1 heap')

        overflow = bytearray()
        images = {}
        for mod, plan, size in zip(modules, prepared, sizes):
            base = heap_top + len(overflow)
            build(mod, plan, base)
            image = Path(mod.out + '.bin').read_bytes()
            if len(image) != Path(mod.orig).stat().st_size:
                raise SystemExit(f'{mod.name}: patched module changed file size')
            if mod.name == 'ovl3' and image[:4] != Path(mod.orig).read_bytes()[:4]:
                raise SystemExit('OVERLAY3 header was overwritten')
            if size:
                code = Path(mod.out + '.ovf').read_bytes()
                if len(code) != size:
                    raise SystemExit(f'{mod.name}: overflow size does not match the build plan')
                check_overflow(mod, image, code, base)
                overflow.extend(code)
            images[mod.name] = image

        exe = pack_exe(first, images[first.name], overflow, heap_top, reserve_offset, reserve, old_top)
        (OUTPUT / 'MISC').mkdir(parents=True, exist_ok=True)
        (OUTPUT / 'SLUS_003.93').write_bytes(exe)
        for mod in modules[1:]:
            (OUTPUT / 'MISC' / f'OVERLAY{mod.name[3:]}.OVL').write_bytes(images[mod.name])
        print(f'Wrote {OUTPUT}/SLUS_003.93 and six MISC overlays.')
        print(f'Overflow code: {len(overflow)} bytes; heap top: 0x{heap_top:08X}.')


if __name__ == '__main__':
    main()
