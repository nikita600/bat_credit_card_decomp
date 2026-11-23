#!/usr/bin/env python3
"""Generate src/data/relocfunc_<module>.c: the function words and the address words (PS1 address of each word) of a module's data.

    python tools/codegen/gen_reloc.py ovl6

Included at the end of defs_<module>.c (like init_<module>.inc). Needs build/reloc/sizes_<module>.txt for every module (see
tools/analysis/reloc_scan.py: `nm -S` of the compiled defs files) and the module images in build/. See include/reloc.h for the idea.

An address-like word (0x80010000..0x801FFFFF) of an initialised variable is listed when its target is
  - inside a game variable of this module or of the EXE (the host object is found through the registry at run time), or
  - inside the image of this module or of the EXE (the host copy of the image is used).
Words that point to a function, or to nothing known, are listed in a comment and left alone (functions are the next step).
"""
import os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(ROOT)
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from modules import Module  # noqa: E402
from analysis.data_regions import NOSCAN  # noqa: E402
from analysis.reloc_scan import objects, SMALL, LO, HI, symbols  # noqa: E402
from typed_import import STRING_TABLES  # noqa: E402


def image_of(mod):
    m = Module(mod)
    img = open(m.orig, 'rb').read()
    return m, img, m.base, len(img) - m.hdr


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    mod = sys.argv[1]
    if mod in STRING_TABLES:
        return  # The importer binds data references and the overlay entry table is generated separately.
    own = objects(mod)
    mn = objects('main')
    m, img, base, length = image_of(mod)
    spaces = [(own, base, length)]
    if mod != 'main':
        _, _, mbase, mlength = image_of('main')
        spaces.append((mn, mbase, mlength))
    sorted_objs = {id(o): sorted((a, s, n) for n, (a, s, t) in o.items()) for o, _, _ in spaces}
    func_at = {}                                           # PS1 address -> (module, name); the module's own symbols win
    for src in (['main'] if mod == 'main' else ['main', mod]):
        for n_, (a_, k_, sz_) in symbols(src).items():
            if k_ == 'func':
                func_at[a_] = (src, n_)

    # ovl4 / ovl5 / ovl6 are loaded while OVERLAY1 (front end) or OVERLAY2 (game) is resident and their data points at functions of it
    # (menu handlers): known as targets too; the runtime resolves them through the registry of the resident overlay.
    cross_ovl = {}
    if mod in ('ovl4', 'ovl5', 'ovl6'):
        for om in ('ovl2', 'ovl1'):
            cross_ovl[om] = {a_: n_ for n_, (a_, k_, sz_) in symbols(om).items() if k_ == 'func'}
            for a_, n_ in cross_ovl[om].items():
                func_at.setdefault(a_, (om, n_))

    def resolves(v):
        for objs, b, ln in spaces:
            for a, s, n in sorted_objs[id(objs)]:
                if a <= v < a + s:
                    return True
            if b <= v < b + ln:
                return True
        return False

    ovl_funcs = {}                                         # main only: functions of the overlays the EXE data points at (they lie outside the EXE image)
    cross = {}
    if mod == 'main':
        for om in ('ovl1', 'ovl2'):
            ovl_funcs[om] = {a_: n_ for n_, (a_, k_, sz_) in symbols(om).items() if k_ == 'func'}
            cross[om] = []
    entries, skipped_func, skipped_unknown = [], [], []
    end = m.base + length
    for name, (a, size, t) in sorted(own.items(), key=lambda kv: kv[1][0]):
        if a >= end:
            continue
        small = t.replace('const ', '').strip() in SMALL
        if small and size < 8:
            continue
        off = m.offset(a)
        if off < 0 or off + size > len(img):
            continue
        for k in range(0, size - 3, 4):
            if small and (a + k) % 4:
                continue
            if any(lo <= a + k < hi for lo, hi in NOSCAN.get(mod, [])):
                continue                                   # plain u16 ids that only look like an address
            v = struct.unpack_from('<I', img, off + k)[0]
            if not (LO <= v < HI):
                continue
            if small and v not in func_at:
                continue                                   # raw byte / halfword blocks (menus declared as u8[]): only exact function starts count
            if v in func_at:
                skipped_func.append((name, k, v))
            elif resolves(v):
                entries.append((name, k))
            else:
                hit = [om for om in ovl_funcs if v in ovl_funcs[om]]
                for om in hit:
                    cross[om].append((name, k, v))
                if not hit:
                    skipped_unknown.append('%s+0x%X' % (name, k))
    # the render command table: GpAnchor holds its address (0x72 entries of 8 bytes: handler, flags). It lies in EXE data without a
    # symbol of its own, so it gets a pseudo object (name starts with "__": only the PC tables use it)
    pseudo = []
    if mod == 'main' and 'GpAnchor' in own:
        tbl = struct.unpack_from('<I', img, m.offset(own['GpAnchor'][0]))[0]
        own['__RenderCmdTable'] = (tbl, 0x72 * 8, 'u32')
        pseudo.append('__RenderCmdTable')
        for k in range(0, 0x72 * 8, 4):
            v = struct.unpack_from('<I', img, m.offset(tbl) + k)[0]
            if v in func_at:
                skipped_func.append(('__RenderCmdTable', k, v))
    # function words in data that no sized symbol covers (menu / item tables whose symbol is only a few bytes long): scan the
    # whole image outside the functions. All overlays (a Menu struct inside OVL5 data held an unpatched onUpdate pointer).
    loose = []
    if mod != 'main':   # main's data also holds SDK tables of internal callbacks that have no host function
        fr = sorted((a_, a_ + max(sz_, 4)) for src in ('main', mod) for n_, (a_, k_, sz_) in symbols(src).items() if k_ == 'func')
        have = set(own[n][0] + k for n, k, v in skipped_func)
        for off in range(m.hdr, len(img) - 3, 4):
            a = m.base + off - m.hdr
            v = struct.unpack_from('<I', img, off)[0]
            if v in func_at and a not in have and not any(lo <= a < hi for lo, hi in fr) and not any(lo <= a < hi for lo, hi in NOSCAN.get(mod, [])):
                loose.append((a, v))
        own['__LooseFuncWords'] = (0, 0, 'u32')
        pseudo.append('__LooseFuncWords')
        for a, v in loose:
            skipped_func.append(('__LooseFuncWords', a, v))
    cap = mod.capitalize()
    out = ['/* GENERATED by tools/codegen/gen_reloc.py %s: the address words of the starting data of module %s and the registry of its objects.' % (mod, mod),
           ' * Layout only, no game content. Included at the end of defs_%s.c; used by Reloc_Apply (platform/pc/src/runtime/reloc.c). Do not edit by hand. */' % mod, '',
           'const AddrReg %sAddrReg[] = {' % cap]
    for n, (a, s, t) in sorted(own.items(), key=lambda kv: kv[1][0]):
        if n.startswith('__'):
            continue
        out.append('    { 0x%08X, sizeof(%s), (void *)&%s },' % (a, n, n))
    out.append('};')
    out.append('const int %sAddrRegCount = (int)(sizeof(%sAddrReg) / sizeof(%sAddrReg[0]));' % (cap, cap, cap))
    out.append('')
    out.append('const RelocEntry %sReloc[] = {' % cap)
    for n, k in entries:
        out.append('    { (void *)&%s, 0x%X },' % (n, k))
    if not entries:
        out.append('    { (void *)0, 0 },')
    out.append('};')
    out.append('const int %sRelocCount = %d;' % (cap, len(entries)))
    out.append('')
    out.append('/* words that point to the start of a function: patched with the host function through the registry (funcs_<module>.c) */')
    out.append('const RelocEntry %sRelocFunc[] = {' % cap)
    for n, k, v in skipped_func:
        if n.startswith('__'):
            continue
        out.append('    { (void *)&%s, 0x%X },   /* -> %s */' % (n, k, func_at[v][1]))
    if not skipped_func:
        out.append('    { (void *)0, 0 },')
    out.append('};')
    out.append('const int %sRelocFuncCount = %d;' % (cap, len(skipped_func)))
    targets = {}
    for n, k, v in skipped_func:
        targets.setdefault(func_at[v][0], set()).add(v)
    for n, k, v in skipped_func:
        for om, fa in cross_ovl.items():
            if v in fa:
                targets.setdefault(om, set()).add(v)
    for om, lst in cross.items():
        out.append('')
        out.append('/* words of this module that point to a function of overlay %s: patched when that overlay is loaded (platform/pc/src/runtime/overlay_host.c) */' % om)
        out.append('const RelocEntry %sRelocTo%sFunc[] = {' % (cap, om.capitalize()))
        for n, k, v in lst:
            out.append('    { (void *)&%s, 0x%X },   /* -> %s */' % (n, k, ovl_funcs[om][v]))
            targets.setdefault(om, set()).add(v)
        if not lst:
            out.append('    { (void *)0, 0 },')
        out.append('};')
        out.append('const int %sRelocTo%sFuncCount = %d;' % (cap, om.capitalize(), len(lst)))
    import json
    os.makedirs('build/reloc', exist_ok=True)
    json.dump({t: sorted(a) for t, a in targets.items()}, open('build/reloc/functargets_%s.json' % mod, 'w'))
    if skipped_unknown:
        out.append('')
        out.append('/* Words that point to nothing known: %d, e.g. %s */' % (len(skipped_unknown), ', '.join(skipped_unknown[:8])))
    # The hosted tables identify words by their original addresses in the module.
    fo = ['/* GENERATED by tools/codegen/gen_reloc.py %s: addresses of the words in module %s that hold the PS1 address of a function.' % (mod, mod),
          ' * The hosted start-up replaces each with the host function (platform/pc). Layout only, no game content. Do not edit by hand. */',
          '#include "reloc.h"', '']

    def emit(name, lst):
        fo.append('const RelocEntry %s[] = {' % name)
        for n, k, v in lst:
            fo.append('    { 0x%08Xu },' % (own[n][0] + k))
        if not lst:
            fo.append('    { 0 },')
        fo.append('};')
        fo.append('const int %sCount = %d;' % (name, len(lst)))
        fo.append('')
    emit('%sRelocFunc' % cap, skipped_func)
    emit('%sRelocData' % cap, [(n, k, None) for n, k in entries])   # address words to translate (PS1 address -> host pointer)
    for om, lst in cross.items():
        emit('%sRelocTo%sFunc' % (cap, om.capitalize()), lst)
    with open('src/data/relocfunc_%s.c' % mod, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(fo))
    print('%s: %d words, %d to functions (RelocFunc), %d unknown, %d registry objects' % (mod, len(entries), len(skipped_func), len(skipped_unknown), len(own)))


if __name__ == '__main__':
    main()
