#!/usr/bin/env python3
"""Match PsyQ library modules (.LIB, "LNK\\x02" objects) against code in the game EXE.

Usage: psyq_match.py EXE LIBDIR [--lo 0x8005030C --hi 0x800619F4] [--list]

Reads your own PsyQ install (never copied into the repo). For every object module it takes
the .text bytes, masks the words touched by relocations (jal/hi16/lo16/word), and searches
the EXE code range for them. Prints library, first exported symbol, size and matched address.
"""
import argparse, glob, os, struct, sys

BASE, HDR = 0x80010000, 0x800

# expression opcodes: leaf -> operand size; everything else is a binary operator
LEAF = {0x00: 4, 0x02: 2, 0x04: 2, 0x06: 2, 0x08: 2, 0x0A: 2, 0x0C: 2, 0x0E: 2, 0x10: 2, 0x12: 2,
        0x14: 2, 0x16: 2, 0x18: 2}


def parse_expr(d, p):
    op = d[p]; p += 1
    if op in LEAF:
        return p + LEAF[op]
    p = parse_expr(d, p)
    return parse_expr(d, p)


def parse_obj(d, p):
    """Parse one object. Returns dict(names, code, relocs, xdefs, end)."""
    assert d[p:p + 4] == b'LNK\x02'
    p += 4
    sec = None
    lastrec = {}
    o = dict(names={}, code={}, relocs={}, xdefs=[], end=0)
    while True:
        t = d[p]; p += 1
        if t == 0:
            break
        elif t == 2:
            n, = struct.unpack_from('<H', d, p); p += 2
            c = o['code'].setdefault(sec, bytearray())
            lastrec[sec] = len(c)
            c += d[p:p + n]; p += n
        elif t == 6:
            sec, = struct.unpack_from('<H', d, p); p += 2
        elif t == 8:
            p += 4
        elif t == 10:
            ty = d[p]; off, = struct.unpack_from('<H', d, p + 1); p += 3
            o['relocs'].setdefault(sec, []).append((lastrec.get(sec, 0) + off, ty))
            p = parse_expr(d, p)
        elif t == 12:
            n, s, off = struct.unpack_from('<HHI', d, p); p += 8
            l = d[p]; p += 1
            o['xdefs'].append((s, off, d[p:p + l].decode('latin1'))); p += l
        elif t == 14:
            p += 2; l = d[p]; p += 1 + l
        elif t == 16:
            sid, = struct.unpack_from('<H', d, p); p += 2
            p += 3  # group u16, align u8
            l = d[p]; p += 1
            o['names'][sid] = d[p:p + l].decode('latin1'); p += l
        elif t == 18:
            p += 6; l = d[p]; p += 1 + l
        elif t == 28:
            p += 2; l = d[p]; p += 1 + l
        elif t == 46:
            p += 1
        elif t == 48:
            p += 8; l = d[p]; p += 1 + l
        else:
            raise ValueError('unknown tag %d at %x' % (t, p - 1))
    o['end'] = p
    return o


def find(region, code, mask):
    """Offset in region where code matches under mask, or None. Anchors on the longest unmasked run."""
    n = len(code)
    best = cur = bstart = cstart = 0
    for i in range(0, n, 4):
        if mask[i] == 0xff:
            if cur == 0:
                cstart = i
            cur += 4
            if cur > best:
                best, bstart = cur, cstart
        else:
            cur = 0
    if best < 12:
        return None
    anchor = bytes(code[bstart:bstart + best])
    p = region.find(anchor)
    while p >= 0:
        base = p - bstart
        if base >= 0 and base + n <= len(region) and base % 4 == 0:
            if all((region[base + i] & mask[i]) == (code[i] & mask[i]) for i in range(n)):
                return base
        p = region.find(anchor, p + 1)
    return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('exe'); ap.add_argument('libdir')
    ap.add_argument('--lo', type=lambda x: int(x, 0), default=0x8005030C)
    ap.add_argument('--hi', type=lambda x: int(x, 0), default=0x800619F4)
    ap.add_argument('--symbols', action='store_true', help='print lib name addr for every exported function of matched modules')
    ap.add_argument('--list', action='store_true', help='also print modules that did not match')
    a = ap.parse_args()
    exe = open(a.exe, 'rb').read()
    region = exe[a.lo - BASE + HDR:a.hi - BASE + HDR]
    libs = sorted(set(glob.glob(os.path.join(a.libdir, '*.LIB')) + glob.glob(os.path.join(a.libdir, '*.lib'))))
    for lib in libs:
        d = open(lib, 'rb').read()
        p = 0
        found = bad = matched = mbytes = 0
        while True:
            p = d.find(b'LNK\x02', p)
            if p < 0:
                break
            try:
                o = parse_obj(d, p)
            except Exception:
                bad += 1; p += 4; continue
            p = o['end']
            for sid, code in o['code'].items():
                if o['names'].get(sid) != '.text' or len(code) < 16:
                    continue
                mask = bytearray(b'\xff' * len(code))
                for off, ty in o['relocs'].get(sid, []):
                    w = off & ~3
                    mask[w:w + 4] = b'\0\0\0\0'
                names = [n for s_, off, n in o['xdefs'] if s_ == sid]
                found += 1
                hit = find(region, code, mask)
                if hit is not None:
                    matched += 1; mbytes += len(code)
                if hit is not None and a.symbols:
                    for s_, off, n in o['xdefs']:
                        if s_ == sid:
                            print('SYM %s 0x%08X %s' % (n, a.lo + hit + off, os.path.basename(lib)[:-4]))
                    continue
                if hit is not None or a.list:
                    print('%-10s %-26s %5d  %s' % (os.path.basename(lib)[:-4], names[0] if names else '?', len(code),
                          ('0x%08X' % (a.lo + hit)) if hit is not None else '-'))
        print('# %s: %d/%d text modules matched (%d bytes), %d unparsed' % (os.path.basename(lib), matched, found, mbytes, bad), file=sys.stderr)


if __name__ == '__main__':
    main()
