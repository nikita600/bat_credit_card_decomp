#!/usr/bin/env python3
"""Put the PS1 files built from C into a copy of your own disc image.

    python tools/build_ps1_disc.py [--files build/ps1-files] [--disc disc] [--out build/ps1-disc]

Overlays keep their size and are written over the originals. The EXE grows (the overflow code is loaded near the top of
RAM), so it is appended to the end of the data track and its directory record is pointed there; the audio tracks move
back by the same number of sectors, which is fine because the game plays them by track number. The image is only for
your own testing (build/ is not in git).
"""
import argparse
import glob
import os
import shutil
import struct

RAW = 2352
DATA = 2048
POSTGAP = 150

# CD-ROM EDC / ECC tables (ECMA-130)
ECC_F = [((i << 1) ^ (0x11D if i & 0x80 else 0)) & 0xFF for i in range(256)]
ECC_B = [0] * 256
for _i in range(256):
    ECC_B[_i ^ ECC_F[_i]] = _i
EDC = []
for _i in range(256):
    _e = _i
    for _ in range(8):
        _e = (_e >> 1) ^ (0xD8018001 if _e & 1 else 0)
    EDC.append(_e)


def edc(data):
    value = 0
    for byte in data:
        value = (value >> 8) ^ EDC[(value ^ byte) & 0xFF]
    return struct.pack('<I', value)


def ecc_block(src, major_count, minor_count, major_mult, minor_inc):
    size = major_count * minor_count
    out = bytearray(major_count * 2)
    for major in range(major_count):
        index = (major >> 1) * major_mult + (major & 1)
        a = b = 0
        for _ in range(minor_count):
            temp = src[index]
            index += minor_inc
            if index >= size:
                index -= size
            a = ECC_F[a ^ temp]
            b ^= temp
        a = ECC_B[ECC_F[a] ^ b]
        out[major] = a
        out[major + major_count] = a ^ b
    return bytes(out)


def seal(sector):
    """Recompute EDC and ECC of a mode 2 form 1 sector (the header does not take part in the ECC)."""
    sector[2072:2076] = edc(sector[16:2072])
    work = bytearray(4) + sector[16:2076]
    p = ecc_block(work, 86, 24, 2, 86)
    q = ecc_block(work + p, 52, 43, 86, 88)
    sector[2076:2352] = p + q
    return sector


def bcd(n):
    return (n // 10) << 4 | n % 10


def new_sector(lba, payload, submode):
    m, rest = divmod(lba + 150, 75 * 60)
    s, f = divmod(rest, 75)
    sector = bytearray(RAW)
    sector[:12] = b'\0' + b'\xff' * 10 + b'\0'
    sector[12:16] = bytes([bcd(m), bcd(s), bcd(f), 2])
    sector[16:24] = bytes([0, 0, submode, 0]) * 2
    sector[24:24 + DATA] = payload.ljust(DATA, b'\0')
    return seal(sector)


class Track:
    def __init__(self, path):
        self.file = open(path, 'r+b')
        self.sectors = os.path.getsize(path) // RAW

    def sector(self, lba):
        self.file.seek(lba * RAW)
        return bytearray(self.file.read(RAW))

    def put(self, lba, sector):
        self.file.seek(lba * RAW)
        self.file.write(sector)

    def read(self, lba, size):
        return b''.join(bytes(self.sector(lba + i)[24:24 + DATA]) for i in range((size + DATA - 1) // DATA))[:size]

    def patch(self, lba, offset, data):
        """Overwrite user data starting `offset` bytes into the extent at `lba`."""
        while data:
            sec, pos = divmod(offset, DATA)
            count = min(DATA - pos, len(data))
            sector = self.sector(lba + sec)
            sector[24 + pos:24 + pos + count] = data[:count]
            self.put(lba + sec, seal(sector))
            data, offset = data[count:], offset + count

    def find(self, path):
        """(directory extent, offset of the record in it, file extent, file size) of an ISO9660 path."""
        root = self.read(16, DATA)[156:190]
        extent, size = struct.unpack_from('<I', root, 2)[0], struct.unpack_from('<I', root, 10)[0]
        for part in path.split('/'):
            records = self.read(extent, size)
            i = 0
            while i < size:
                length = records[i]
                if length == 0:
                    i = (i // DATA + 1) * DATA
                    continue
                name = records[i + 33:i + 33 + records[i + 32]].split(b';')[0]
                if name == part.encode():
                    parent = extent
                    extent = struct.unpack_from('<I', records, i + 2)[0]
                    size = struct.unpack_from('<I', records, i + 10)[0]
                    found = (parent, i, extent, size)
                    break
                i += length
            else:
                raise SystemExit('%s is not on the disc' % path)
        return found


def both(value):
    return struct.pack('<I', value) + struct.pack('>I', value)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--files', default='build/ps1-files')
    parser.add_argument('--disc', default='disc')
    parser.add_argument('--out', default='build/ps1-disc')
    args = parser.parse_args()

    cues = glob.glob(os.path.join(args.disc, '*.cue'))
    if len(cues) != 1:
        raise SystemExit('expected one .cue in %s' % args.disc)
    names = [line.split('"')[1] for line in open(cues[0], encoding='utf-8') if line.startswith('FILE')]
    os.makedirs(args.out, exist_ok=True)
    for name in names:
        shutil.copyfile(os.path.join(args.disc, name), os.path.join(args.out, name))
    shutil.copyfile(cues[0], os.path.join(args.out, os.path.basename(cues[0])))
    track = Track(os.path.join(args.out, names[0]))

    # the checksum code must reproduce sectors of this very disc before it is allowed to write any
    for lba in (16, track.find('SLUS_003.93')[2]):
        original = track.sector(lba)
        if seal(bytearray(original)) != original:
            raise SystemExit('EDC / ECC self check failed at sector %d' % lba)

    for index in range(1, 7):
        name = 'MISC/OVERLAY%d.OVL' % index
        data = open(os.path.join(args.files, name), 'rb').read()
        _, _, extent, size = track.find(name)
        if len(data) != size:
            raise SystemExit('%s changed its size' % name)
        track.patch(extent, 0, data)

    exe = open(os.path.join(args.files, 'SLUS_003.93'), 'rb').read()
    parent, record, extent, size = track.find('SLUS_003.93')
    if len(exe) <= (size + DATA - 1) // DATA * DATA:
        start = extent
        track.patch(extent, 0, exe)
    else:
        start = track.sectors
        count = (len(exe) + DATA - 1) // DATA
        for i in range(count):
            track.put(start + i, new_sector(start + i, exe[i * DATA:(i + 1) * DATA], 0x89 if i == count - 1 else 0x08))
        for i in range(count, count + POSTGAP):
            track.put(start + i, new_sector(start + i, b'', 0x20))
        volume = struct.unpack_from('<I', track.read(16, DATA), 80)[0]
        track.patch(16, 80, both(volume + count + POSTGAP))
    track.patch(parent, record + 2, both(start))
    track.patch(parent, record + 10, both(len(exe)))
    track.file.close()

    # read back what the game will read
    check = Track(os.path.join(args.out, names[0]))
    _, _, extent, size = check.find('SLUS_003.93')
    if check.read(extent, size) != exe:
        raise SystemExit('the EXE does not read back')
    print('wrote %s (EXE at sector %d, %d bytes)' % (os.path.join(args.out, os.path.basename(cues[0])), extent, size))


if __name__ == '__main__':
    main()
