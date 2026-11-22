#!/usr/bin/env python3
"""Scan the MCD archives of an extracted disc and print what docs/file_formats/ describes.

Usage: python tools/analysis/scan_formats.py [disc/file_system] [--forms] [--lznp]

Prints, for every *.MCD: the sub files of the directory (name, sector range, first four bytes), and with --forms the
subtype and chunk ids of every FORM; --lznp unpacks every LZNP blob and checks the size from its header.
Reads only the user's own disc files; writes nothing.
"""
import glob
import os
import struct
import sys


def be32(b, o):
    return struct.unpack('>I', b[o:o + 4])[0]


def entries(d):
    """Directory of an MCD: 0x100 slots of {u16 sectors, u16 start, char name[4]}."""
    for i in range(0x100):
        sz, st = struct.unpack('<HH', d[i * 8:i * 8 + 4])
        nm = bytes(d[i * 8 + 4:i * 8 + 8])
        if sz and st and nm != b'\0\0\0\0':
            yield nm, st * 0x800, sz * 0x800


def chunks(d, off):
    """Chunks of the FORM at `off`: (id, data offset, size)."""
    end = off + 8 + be32(d, off + 4)
    p = off + 12
    while p + 8 <= end and p + 8 <= len(d):
        size = be32(d, p + 4)
        yield bytes(d[p:p + 4]), p + 8, size
        p += 8 + size + (size & 1)


def lznp_unpack(src):
    """Same algorithm as DecompressData (src without the 8-byte LZNP header)."""
    flags = 0
    i = 0
    out = bytearray()
    while True:
        flags >>= 1
        while True:
            if not flags & 0xFF00:
                flags = src[i] | 0xFF00
                i += 1
            if not flags & 1:
                out.append(src[i])
                i += 1
                break
            b = src[i]
            i += 1
            if b >= 0x60:
                dist, ln = 0x100 - b, 2
            else:
                ln = b >> 4
                dist = ((b & 15) << 8) | src[i]
                i += 1
                if dist == 0:
                    return bytes(out)
                if ln == 5:
                    ln = src[i] + 8
                    i += 1
                else:
                    ln += 3
            if ln == 0:
                break
            for _ in range(ln):
                out.append(out[-dist])
            flags >>= 1


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    root = args[0] if args else 'disc/file_system'
    show_forms = '--forms' in sys.argv
    check_lznp = '--lznp' in sys.argv
    for f in sorted(glob.glob(os.path.join(root, '*', '*.MCD'))):
        d = open(f, 'rb').read()
        print(os.path.relpath(f, root))
        for nm, off, size in entries(d):
            magic = bytes(d[off:off + 4])
            line = '  %-4s sector %5d..%5d  %r' % (nm.decode('latin1'), off // 0x800, (off + size) // 0x800, magic)
            if magic == b'FORM':
                line += ' subtype %s, size %d' % (bytes(d[off + 8:off + 12]).decode('latin1'), be32(d, off + 4))
            print(line)
            if show_forms and magic == b'FORM':
                print('     ' + ' '.join('%s:%d' % (c.decode('latin1'), s) for c, _, s in chunks(d, off)))
            if check_lznp and magic == b'LZNP':
                want = be32(d, off + 4)
                try:
                    got = len(lznp_unpack(d[off + 8:off + size]))
                except IndexError:
                    got = -1
                print('     LZNP header size %d, unpacked %d %s' % (want, got, 'OK' if want == got else 'MISMATCH'))


if __name__ == '__main__':
    main()
