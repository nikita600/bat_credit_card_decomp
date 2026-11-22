#!/usr/bin/env python3
"""Build ELF objects for the psyq_* runs of the main EXE out of the real PsyQ library modules.

For every `psyq_<lib>_<addr>` asm subsegment of config/main.yaml this writes
build/asm/main/<name>.o (the path splat's linker script expects), containing only .text:
  * modules found in the user's PsyQ LIB files (matched like tools/analysis/psyq_match.py) are taken from
    the library, with their relocations kept as real ELF relocations;
  * everything else in the run (unmatched modules, padding) is copied from the game EXE.
Symbols the modules refer to but do not define are given the addresses found in the EXE and are
written to build/psyq_syms.ld. Names already known from the splat asm are added as aliases, so the
rest of the build keeps resolving them.

Usage: psyq_objs.py EXE LIBDIR   (run from the repo root, after splat)
Nothing from the SDK or the EXE is written outside build/.
"""
import glob, os, re, struct, sys, collections

BASE, HDR = 0x80010000, 0x800
LEAF = {0x00: 4, 0x02: 2, 0x04: 2, 0x06: 2, 0x08: 2, 0x0A: 2, 0x0C: 2, 0x0E: 2, 0x10: 2, 0x12: 2,
        0x14: 2, 0x16: 2, 0x18: 2}


def expr(d, p):
    op = d[p]; p += 1
    if op == 0x00: return ('c', struct.unpack_from('<i', d, p)[0]), p + 4
    if op == 0x02: return ('sym', struct.unpack_from('<H', d, p)[0]), p + 2
    if op == 0x04: return ('sec', struct.unpack_from('<H', d, p)[0]), p + 2
    if op in LEAF: return ('bad', op), p + LEAF[op]
    a, p = expr(d, p); b, p = expr(d, p)
    return (op, a, b), p


def linear(e):
    """Expression -> (term, addend) with term = ('sym'|'sec', id), or None if unsupported."""
    if e[0] == 'c': return None, e[1]
    if e[0] in ('sym', 'sec'): return e, 0
    if e[0] in (44, 46):
        (ta, ca) = linear(e[1]) if e[1][0] != 'bad' else (False, 0)
        (tb, cb) = linear(e[2]) if e[2][0] != 'bad' else (False, 0)
        if ta is False or tb is False: return False, 0
        if e[0] == 44:
            if ta and tb: return False, 0
            return (ta or tb), ca + cb
        if tb: return False, 0
        return ta, ca - cb
    return False, 0


def parse_obj(d, p):
    assert d[p:p + 4] == b'LNK\x02'
    p += 4
    sec = None; lastrec = {}
    o = dict(names={}, code={}, relocs=collections.defaultdict(list), syms={}, locals=[], end=0)
    while True:
        t = d[p]; p += 1
        if t == 0: break
        elif t == 2:
            n, = struct.unpack_from('<H', d, p); p += 2
            c = o['code'].setdefault(sec, bytearray()); lastrec[sec] = len(c)
            c += d[p:p + n]; p += n
        elif t == 6: sec, = struct.unpack_from('<H', d, p); p += 2
        elif t == 8: p += 4
        elif t == 10:
            ty = d[p]; off, = struct.unpack_from('<H', d, p + 1); p += 3
            e, p = expr(d, p)
            o['relocs'][sec].append((lastrec.get(sec, 0) + off, ty, e))
        elif t == 12:
            n, s, off = struct.unpack_from('<HHI', d, p); p += 8
            l = d[p]; p += 1
            o['syms'][n] = ('def', s, off, d[p:p + l].decode('latin1')); p += l
        elif t == 14:
            n, = struct.unpack_from('<H', d, p); p += 2
            l = d[p]; p += 1
            o['syms'][n] = ('ref', None, 0, d[p:p + l].decode('latin1')); p += l
        elif t == 16:
            sid, = struct.unpack_from('<H', d, p); p += 2
            p += 3
            l = d[p]; p += 1
            o['names'][sid] = d[p:p + l].decode('latin1'); p += l
        elif t == 18:
            s_, off = struct.unpack_from('<HI', d, p); p += 6
            l = d[p]; p += 1
            o['locals'].append((s_, off, d[p:p + l].decode('latin1'))); p += l
        elif t == 28: p += 2; l = d[p]; p += 1 + l
        elif t == 46: p += 1
        elif t == 48:
            n, s = struct.unpack_from('<HH', d, p); p += 8
            l = d[p]; p += 1
            o['syms'][n] = ('def', s, -1, d[p:p + l].decode('latin1')); p += l
        else: raise ValueError('tag %d' % t)
    o['end'] = p
    return o


def find(region, code, mask):
    n = len(code)
    best = cur = bstart = cstart = 0
    for i in range(0, n, 4):
        if mask[i] == 0xff:
            if cur == 0: cstart = i
            cur += 4
            if cur > best: best, bstart = cur, cstart
        else: cur = 0
    if best < 12: return None
    anchor = bytes(code[bstart:bstart + best])
    p = region.find(anchor)
    while p >= 0:
        b = p - bstart
        if b >= 0 and b + n <= len(region) and b % 4 == 0 and \
                all((region[b + i] & mask[i]) == (code[i] & mask[i]) for i in range(n)):
            return b
        p = region.find(anchor, p + 1)
    return None


def elf_object(text, relocs, gsyms, undef):
    """relocs: [(off, type, symname or None, addend)] (None = .text section symbol).
    gsyms: {name: text offset} defined globally; undef: set of names."""
    strtab = bytearray(b'\0')
    def sname(s):
        o = len(strtab); strtab.extend(s.encode() + b'\0'); return o
    syms = [struct.pack('<IIIBBH', 0, 0, 0, 0, 0, 0),
            struct.pack('<IIIBBH', 0, 0, 0, 3, 0, 1)]  # null, .text section symbol
    idx = {}
    for n in sorted(gsyms):
        idx[n] = len(syms)
    nlocal = 2
    syms = syms[:2]
    for n in sorted(gsyms):
        idx[n] = len(syms)
        syms.append(struct.pack('<IIIBBH', sname(n), gsyms[n], 0, (1 << 4) | 2, 0, 1))
    for n in sorted(undef):
        idx[n] = len(syms)
        syms.append(struct.pack('<IIIBBH', sname(n), 0, 0, (1 << 4) | 0, 0, 0))
    rel = bytearray()
    for off, ty, sn, _ in sorted(relocs, key=lambda r: r[0]):
        rel += struct.pack('<II', off, ((1 if sn is None else idx[sn]) << 8) | {16: 2, 74: 4, 82: 5, 84: 6}[ty])
    shstr = bytearray(b'\0')
    def shn(s):
        o = len(shstr); shstr.extend(s.encode() + b'\0'); return o
    names = [shn('.text'), shn('.rel.text'), shn('.symtab'), shn('.strtab'), shn('.shstrtab')]
    blobs = [bytes(text), bytes(rel), b''.join(syms), bytes(strtab), bytes(shstr)]
    off = 52; offs = []
    for b in blobs:
        off = (off + 3) & ~3; offs.append(off); off += len(b)
    shoff = (off + 3) & ~3
    sh = [struct.pack('<10I', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          struct.pack('<10I', names[0], 1, 6, 0, offs[0], len(blobs[0]), 0, 0, 4, 0),
          struct.pack('<10I', names[1], 9, 0x40, 0, offs[1], len(blobs[1]), 3, 1, 4, 8),
          struct.pack('<10I', names[2], 2, 0, 0, offs[2], len(blobs[2]), 4, nlocal, 4, 16),
          struct.pack('<10I', names[3], 3, 0, 0, offs[3], len(blobs[3]), 0, 0, 1, 0),
          struct.pack('<10I', names[4], 3, 0, 0, offs[4], len(blobs[4]), 0, 0, 1, 0)]
    hdr = b'\x7fELF\1\1\1\0' + b'\0' * 8 + struct.pack('<HHIIIIIHHHHHH', 1, 8, 1, 0, 0, shoff, 0x1001, 52, 0, 0, 40, 6, 5)
    out = bytearray(hdr)
    for o_, b in zip(offs, blobs):
        out += b'\0' * (o_ - len(out)); out += b
    out += b'\0' * (shoff - len(out)); out += b''.join(sh)
    return bytes(out)


def main():
    exe = open(sys.argv[1], 'rb').read()
    libdir = sys.argv[2]
    cfg = open('config/main.yaml', encoding='utf8').read()
    blk = cfg[cfg.index('- name: psyq_libs'):]
    nxt = re.search(r'\n  - name: \w+\n    type: code\n    start: (0x[0-9A-Fa-f]+)', blk[10:])
    subs = [(int(m[1], 16), m[2]) for m in re.finditer(r'- \[(0x[0-9A-Fa-f]+), asm, (\w+)\]', blk[:nxt.start() + 10])]
    end_off = int(nxt[1], 16)
    runs = []
    for i, (o, nm) in enumerate(subs):
        e = subs[i + 1][0] if i + 1 < len(subs) else end_off
        if nm.startswith('psyq_'):
            runs.append((nm, o - HDR + BASE, e - HDR + BASE))
    lo, hi = runs[0][1], runs[-1][2]
    region = exe[lo - BASE + HDR:hi - BASE + HDR]

    known = {}
    for l in open('config/symbols/symbol_addrs.txt', encoding='utf8'):
        mm = re.match(r'(\w+)\s*=\s*(0x[0-9A-Fa-f]+)', l)
        if mm: known[mm[1]] = int(mm[2], 16)
    for f in glob.glob('asm/main/*.s'):
        t = open(f, encoding='utf8').read()
        for mm in re.finditer(r'glabel (\w+)\n\s+/\* [0-9A-F]+ ([0-9A-F]{8}) ', t):
            known.setdefault(mm[1], int(mm[2], 16))

    def consistent(o, sid, hit):
        # every jal to a name we already know must land on that name's address
        for off, ty, e in o['relocs'][sid]:
            if ty != 74: continue
            term, add = linear(e)
            if term[0] != 'sym': continue
            sy = o['syms'][term[1]]
            if sy[0] == 'def' and sy[1] == sid and sy[2] >= 0: continue
            n = sy[3]
            if n in known:
                w = struct.unpack_from('<I', region, hit + off)[0]
                if ((((w & 0x3ffffff) << 2) | 0x80000000) - add) != known[n]: return False
        return True

    # 1. find modules
    mods = []
    for lib in sorted(glob.glob(os.path.join(libdir, '*.LIB'))):
        d = open(lib, 'rb').read(); p = 0
        while True:
            p = d.find(b'LNK\x02', p)
            if p < 0: break
            try: o = parse_obj(d, p)
            except Exception: p += 4; continue
            p = o['end']
            for sid, code in o['code'].items():
                if o['names'].get(sid) != '.text' or len(code) < 16: continue
                mask = bytearray(b'\xff' * len(code))
                bad = False
                for off, ty, e in o['relocs'][sid]:
                    mask[off & ~3:(off & ~3) + 4] = b'\0\0\0\0'
                    t, a = linear(e)
                    if t is False or t is None or ty not in (16, 74, 82, 84): bad = True
                if bad: continue
                hit = find(region, code, mask)
                if hit is not None and consistent(o, sid, hit):
                    mods.append(dict(lib=os.path.basename(lib)[:-4], obj=o, sid=sid, code=code, addr=lo + hit,
                                     size=len(code)))
    # 2. drop ambiguous/overlapping modules and duplicate names
    byaddr = collections.defaultdict(list)
    for m in mods: byaddr[m['addr']].append(m)
    keep = []
    for a, ms in byaddr.items():
        uniq = {(m['size'], bytes(m['code'])) for m in ms}
        if len(uniq) == 1: keep.append(ms[0])
    keep.sort(key=lambda m: m['addr'])
    ok = []; last = 0
    for m in keep:
        if m['addr'] >= last: ok.append(m); last = m['addr'] + m['size']
    seen = {}
    final = []
    for m in ok:
        names = [s[3] for s in m['obj']['syms'].values() if s[0] == 'def' and s[1] == m['sid']]
        if any(n in seen for n in names): continue
        for n in names: seen[n] = m['addr']
        final.append(m)
    sys.stderr.write('modules: %d found, %d used\n' % (len(mods), len(final)))

    # known labels from splat asm (aliases)
    labels = {}
    for f in glob.glob('asm/main/psyq_*.s') + glob.glob('asm/main/core_slots.s'):
        t = open(f, encoding='utf8').read()
        for m in re.finditer(r'glabel (\w+)\n\s+/\* [0-9A-F]+ ([0-9A-F]{8}) ', t):
            labels[m[1]] = int(m[2], 16)

    def run_of(m):
        for name, a0, a1 in runs:
            if a0 <= m['addr'] and m['addr'] + m['size'] <= a1: return name
        return None
    for m in final:
        if run_of(m) is None:
            sys.stderr.write('straddles runs: %s %08x +%d\n' % (m['lib'], m['addr'], m['size']))
    final = [m for m in final if run_of(m)]
    ext = {}      # external name -> address
    textdefs = {}  # name -> absolute address
    for m in final:
        for s in m['obj']['syms'].values():
            if s[0] == 'def' and s[1] == m['sid'] and s[2] >= 0: textdefs[s[3]] = m['addr'] + s[2]

    os.makedirs('build/asm/main', exist_ok=True)
    W = lambda a: struct.unpack_from('<I', exe, a - BASE + HDR)[0]
    for name, a0, a1 in runs:
        text = bytearray(exe[a0 - BASE + HDR:a1 - BASE + HDR])
        relocs = []; gsyms = {}; undef = set()
        for m in final:
            if not (a0 <= m['addr'] and m['addr'] + m['size'] <= a1): continue
            o = m['obj']; base = m['addr'] - a0
            text[base:base + m['size']] = m['code']
            for s in o['syms'].values():
                if s[0] == 'def' and s[1] == m['sid'] and s[2] >= 0: gsyms[s[3]] = base + s[2]
            rl = sorted(o['relocs'][m['sid']])
            for i, (off, ty, e) in enumerate(rl):
                term, add = linear(e)
                kind, tid = term
                if kind == 'sec' and o['names'][tid] == '.text':
                    sn = None; A = base + add
                elif kind == 'sym' and o['syms'][tid][0] == 'def' and o['syms'][tid][1] == m['sid'] and o['syms'][tid][2] >= 0:
                    sn = None; A = base + o['syms'][tid][2] + add
                else:
                    if kind == 'sec': sn = '%s_%08X%s' % (m['lib'].lower(), m['addr'], o['names'][tid].replace('.', '_'))
                    else: sn = o['syms'][tid][3]
                    # address of the target in the EXE
                    w = a0 + off
                    if ty == 74: T = ((W(m['addr'] + off) & 0x3ffffff) << 2) | 0x80000000
                    elif ty == 16: T = W(m['addr'] + off)
                    else:
                        ho = None
                        if ty == 82:
                            hw = W(m['addr'] + off)
                            for off2, ty2, e2 in rl[i + 1:]:
                                if ty2 == 84 and e2 == e:
                                    lw = struct.unpack_from('<h', exe, m['addr'] + off2 - BASE + HDR)[0]
                                    ho = ((hw & 0xffff) << 16) + lw; break
                            T = ho
                        else:
                            T = None
                    if T is not None:
                        v = (T - add) & 0xffffffff
                        if sn in textdefs: pass
                        elif sn in ext and ext[sn] != v:
                            sys.stderr.write('conflict %s %08x vs %08x (%s)\n' % (sn, ext[sn], v, m['lib']))
                        else: ext[sn] = v
                    undef.add(sn)
                    A = add
                relocs.append((base + off, ty, sn, A))
                # inline addend
                pos = base + off
                wv = struct.unpack_from('<I', text, pos)[0]
                if ty == 74: wv = (wv & 0xfc000000) | ((A >> 2) & 0x3ffffff)
                elif ty == 16: wv = A & 0xffffffff
                elif ty == 82: wv = (wv & 0xffff0000) | (((A + 0x8000) >> 16) & 0xffff)
                else: wv = (wv & 0xffff0000) | (A & 0xffff)
                struct.pack_into('<I', text, pos, wv)
        # drop xrefs defined in this very object
        undef -= set(gsyms)
        for n, a in labels.items():
            if a0 <= a < a1 and n not in gsyms and n not in textdefs:
                gsyms[n] = a - a0
        undef -= set(gsyms)
        open('build/asm/main/%s.o' % name, 'wb').write(elf_object(text, relocs, gsyms, undef))
    # base address of every non-text section of every used module; unknown ones are inferred from the
    # neighbours (library data sections are laid out back to back in module order)
    secs = []   # [module, sid, name, size, base, inferred]
    for m in final:
        o = m['obj']
        for sid, sname in sorted(o['names'].items()):
            if sname == '.text': continue
            size = len(o['code'].get(sid, b''))
            base = ext.get('%s_%08X%s' % (m['lib'].lower(), m['addr'], sname.replace('.', '_')))
            secs.append([m, sid, sname, size, base, False])
    for sname in ('.data', '.rdata'):
        lst = [x for x in secs if x[2] == sname and x[3] > 0]
        for k in range(len(lst) - 1, -1, -1):
            if lst[k][4] is None and k + 1 < len(lst) and lst[k + 1][4] is not None:
                lst[k][4] = (lst[k + 1][4] - lst[k][3]) & ~3; lst[k][5] = True
    # data symbols: names referenced by relocations, plus data symbols defined in sections with a known base
    data = {}
    for n, a in ext.items():
        if n not in textdefs and not re.fullmatch(r'lib\w+_[0-9A-F]{8}_\w+', n): data[n] = a
    for m, sid, sname, size, base, inf in secs:
        if base is None: continue
        for sy in m['obj']['syms'].values():
            if sy[0] == 'def' and sy[1] == sid and sy[2] >= 0 and sy[3] not in textdefs:
                data.setdefault(sy[3], base + sy[2])
    # local (static) symbols: names for module-private data and functions
    ldata, lfunc = {}, {}
    for m in final:
        for s_, off, n in m['obj']['locals']:
            if s_ == m['sid']: lfunc.setdefault(n, []).append(m['addr'] + off)
    for m, sid, sname, size, base, inf in secs:
        if base is None: continue
        for s_, off, n in m['obj']['locals']:
            if s_ == sid: ldata.setdefault(n, []).append(base + off)
    def uniq(d):
        out = {}
        for n, al in d.items():
            for a in sorted(set(al)):
                out[n if len(set(al)) == 1 else '%s_%08X' % (n, a)] = a
        return out
    with open('build/psyq_local_syms.txt', 'w') as f:
        for n, a in sorted(uniq(lfunc).items(), key=lambda x: x[1]): f.write('%s = 0x%08X; // type:func' % (n, a) + chr(10))
        for n, a in sorted(uniq(ldata).items(), key=lambda x: x[1]): f.write('%s = 0x%08X;' % (n, a) + chr(10))
    with open('build/psyq_sections.txt', 'w') as f:
        for m, sid, sname, size, base, inf in secs:
            f.write('%s %08X %s %s %d %s' % (m['lib'], m['addr'], sname, '%08X' % base if base is not None else '-', size, 'inferred' if inf else '') + chr(10))
    with open('build/psyq_data_syms.txt', 'w') as f:
        for n, a in sorted(data.items(), key=lambda x: x[1]):
            f.write('%s = 0x%08X;\n' % (n, a))
    with open('build/psyq_syms.ld', 'w') as f:
        for n, a in sorted(ext.items()):
            if n not in textdefs and n not in labels and n not in known:
                f.write('%s = 0x%08X;\n' % (n, a))
    sys.stderr.write('wrote %d objects, %d external symbols\n' % (len(runs), len(ext)))


if __name__ == '__main__':
    main()
