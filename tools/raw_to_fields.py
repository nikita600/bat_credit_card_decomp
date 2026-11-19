#!/usr/bin/env python3
"""Rewrite raw-offset accesses of one variable into struct field accesses.

  python3 tools/raw_to_fields.py FILE --var s1 --type Actor [--func Name] [--retype] [--extend] [--dry]

Handles  FLD8/16/32/P(var, 0xN),  FLD(var, 0xN, T)  and  *(T *)((u8 *)var + 0xN)  with `var` as the exact base.
The layout of --type is computed from its definition in include/**/*.h (natural alignment, pointers = 4 bytes, the
MIPS target). An access is rewritten only when a field of exactly the same type starts at that offset (FLD16 = u16,
FLD32 = u32 ...), so the generated code stays the same; scalar arrays (s16 pos[3]) are indexed.

  --retype   change the declaration of `var` (parameter or local) inside --func to `Type *var`
  --extend   add the missing fields to the struct by splitting its `padXX` arrays; new fields are named f<OFF>
             (like f10, f18 in Actor), signed types get the type of the access (s16/s32/u8 ...)
  --dry      only report

Everything that is not rewritten is listed so that it can be fixed by hand. After a run, build all modules and
compare the md5 of build/*_reimpl.{bin,ovf,ovf.json} with the build before (see docs/claude/structure.md).
"""
import argparse, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = {'u8': 1, 's8': 1, 'char': 1, 'u16': 2, 's16': 2, 'u32': 4, 's32': 4, 'int': 4}
FLD_T = {'8': 'u8', '16': 'u16', '32': 'u32', 'P': 'void*'}
SAME = {'int': 's32'}


def rd(p):
    return open(p, newline='', encoding='utf-8', errors='replace').read().replace('\r\n', '\n')


def wr(p, t):
    open(p, 'w', newline='', encoding='utf-8').write(t.replace('\n', '\r\n'))


def num(s):
    return int(s, 0)


def norm(t):
    t = t.replace('const ', '').strip()
    t = re.sub(r'\s+', '', t)
    return SAME.get(t, t)


class Field:
    def __init__(self, off, typ, name, count, size, stmt):
        self.off, self.typ, self.name, self.count, self.size, self.stmt = off, typ, name, count, size, stmt


class Struct:
    def __init__(self, name, path, start, end, stmts):
        self.name, self.path, self.start, self.end, self.stmts = name, path, start, end, stmts
        self.fields = []
        self.layout()

    def layout(self):
        self.fields = []
        self.size = self._lay(self.stmts, 0)

    def _lay(self, stmts, off):
        for st in stmts:
            if st.get('anon') == 'union':
                # every member of the union starts at `off`
                off = max([self._lay([it], off) for it in st['items']] + [off])
                continue
            if st.get('anon') == 'struct':
                off = self._lay(st['items'], off)
                continue
            for f in st['decls']:
                a = min(f['elem'], 4) if f['elem'] else 1
                off = (off + a - 1) // a * a
                fld = Field(off, f['typ'], f['name'], f['count'], f['elem'], st)
                self.fields.append(fld)
                off += f['elem'] * f['count']
        return off


_cache = {}


def find_struct(name):
    if name in _cache:
        return _cache[name]
    for p in sorted(glob.glob(os.path.join(ROOT, 'include', '**', '*.h'), recursive=True)):
        t = rd(p)
        m = re.search(r'typedef\s+struct\s+(\w+\s+)?\{', t)
        for m in re.finditer(r'(typedef\s+struct\s*(?:\w+\s*)?\{|struct\s+\w+\s*\{)', t):
            i = m.end()
            depth, j = 1, i
            while depth and j < len(t):
                depth += (t[j] == '{') - (t[j] == '}')
                j += 1
            tail = re.match(r'\s*(\w+)\s*;', t[j:])
            head = re.match(r'struct\s+(\w+)', m.group(0))
            nm = tail.group(1) if tail else None
            if nm == name or (head and head.group(1) == name and not m.group(0).startswith('typedef')):
                s = parse_struct(name, p, t, i, j - 1)
                _cache[name] = s
                return s
    return None


def elem_size(typ):
    typ = norm(typ)
    if typ.endswith('*'):
        return 4
    if typ in SIZES:
        return SIZES[typ]
    s = find_struct(typ)
    if s:
        return s.size
    raise ValueError('unknown type ' + typ)


def _parse_decl_stmt(name, raw, code, span):
    fp = re.match(r'[\w \*]+\(\s*\*\s*(\w+)\s*\)\s*\(.*\)$', code, re.S)
    if fp:
        return {'raw': raw, 'decls': [{'typ': 'fnptr*', 'name': fp.group(1), 'count': 1, 'elem': 4}], 'span': span}
    mm = re.match(r'((?:const\s+)?(?:struct\s+)?\w+)\s+(.*)$', code, re.S)
    if not mm or '(' in code or '{' in code:
        raise ValueError('%s: cannot parse %r' % (name, code))
    base = mm.group(1)
    decls = []
    for d in mm.group(2).split(','):
        d = d.strip()
        stars = len(re.match(r'\**', d).group(0))
        d = d[stars:].strip()
        am = re.match(r'(\w+)\s*(?:\[(.*?)\])?\s*$', d)
        if not am:
            raise ValueError('%s: cannot parse declarator %r' % (name, d))
        cnt = 1
        if am.group(2) is not None:
            expr = am.group(2)
            if not re.fullmatch(r'[0-9xXa-fA-F\s\+\-\*\(\)]+', expr):
                raise ValueError('%s: array size %r' % (name, expr))
            cnt = eval(expr)
        typ = base + '*' * stars
        decls.append({'typ': typ, 'name': am.group(1), 'count': cnt, 'elem': elem_size(typ)})
    return {'raw': raw, 'decls': decls, 'span': span}


def _parse_items(name, text, i, j):
    """Statements of text[i:j]: plain declarations and anonymous union / struct blocks."""
    stmts = []
    pos = i
    while pos < j:
        m = re.compile(r'\s*(?:/\*.*?\*/\s*)*', re.S).match(text, pos)
        start = m.end() if m else pos
        if start >= j:
            break
        an = re.compile(r'(union|struct)\s*\{').match(text, start)
        if an:
            depth, k = 1, an.end()
            while depth and k < j:
                depth += (text[k] == '{') - (text[k] == '}')
                k += 1
            inner = _parse_items(name, text, an.end(), k - 1)
            semi = text.index(';', k)
            if text[k:semi].strip():
                raise ValueError('%s: named nested %s is not supported' % (name, an.group(1)))
            stmts.append({'raw': text[pos:semi + 1], 'anon': an.group(1), 'items': inner, 'decls': [],
                          'span': (pos, semi + 1)})
            pos = semi + 1
            continue
        semi = text.find(';', start)
        if semi < 0 or semi >= j:
            break
        end = semi + 1
        tail = re.compile(r'[ \t]*(?:/\*.*?\*/)?', re.S).match(text, end)
        end = tail.end() if tail else end
        raw = text[pos:end]
        code = re.sub(r'/\*.*?\*/', '', text[start:semi], flags=re.S).strip()
        if code:
            stmts.append(_parse_decl_stmt(name, raw, code, (pos, end)))
        pos = end
    return stmts


def parse_struct(name, path, text, i, j):
    return Struct(name, path, i, j, _parse_items(name, text, i, j))


def access_type(kind, cast):
    if kind in FLD_T:
        return FLD_T[kind]
    return cast


def lookup(st, off, typ, prefix=''):
    """-> expression suffix (e.g. '->state', '->pos[1]') or None. An exact type match wins over a pointer field (@PTR)."""
    r = _lookup(st, off, typ, prefix)
    if r is not None and r.endswith('@PTR'):
        r2 = _lookup(st, off, typ, prefix, no_ptr=True)
        if r2 is not None:
            return r2
    return r


def _lookup(st, off, typ, prefix='', no_ptr=False):
    typ = norm(typ)
    for f in st.fields:
        total = f.size * f.count
        if not (f.off <= off < f.off + total):
            continue
        if re.match(r"(pad|unk)", f.name):
            continue
        rel = off - f.off
        idx = rel // f.size
        inner = rel % f.size
        ft = norm(f.typ)
        if ft in SIZES or ft.endswith('*'):
            if inner:
                continue
            ok = ft == typ or (not no_ptr and ((typ == 'void*' and ft.endswith('*')) or (typ == 'u32' and ft.endswith('*'))))
            if typ == 'void*' and not ft.endswith('*'):
                ok = False
            if not ok:
                continue
            return prefix + f.name + ('[%d]' % idx if f.count > 1 else '') + ('@PTR' if ft != typ else '')
        sub = find_struct(ft)
        if sub:
            r = _lookup(sub, inner, typ, prefix + f.name + ('[%d]' % idx if f.count > 1 else '') + '.', no_ptr)
            if r is not None:
                return r
    return None


def find_func(text, name):
    m = re.search(r'^[A-Za-z_][^\n;]*\b%s\s*\([^;{]*\)\s*\n\{' % re.escape(name), text, re.M)
    if not m:
        sys.exit('function %s not found' % name)
    start = m.start()
    end = text.index('\n}\n', m.end()) + 3
    return start, end


SIGN = {'u8': 's8', 's8': 'u8', 'u16': 's16', 's16': 'u16', 'u32': 's32', 's32': 'u32'}
CASTRX = re.compile(r'\(\s*(s8|u8|s16|u16|s32|u32|int)\s*\)\s*$')
STORE = re.compile(r'\s*(?:[-+|&^*/]|<<|>>)?=(?!=)|\s*(?:\+\+|--)')

PATTERNS = [
    (re.compile(r'FLD(8|16|32|P)\(\s*%s\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)'), lambda m: (access_type(m.group(1), None), num(m.group(2)))),
    (re.compile(r'FLD\(\s*%s\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*,\s*(\w+)\s*\)'), lambda m: (m.group(2), num(m.group(1)))),
    (re.compile(r'\*\s*\(\s*(?:const\s+)?(\w+)\s*\*\s*\)\s*\(\s*\(\s*u8\s*\*\s*\)\s*%s\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)'), lambda m: (m.group(1), num(m.group(2)))),
    (re.compile(r'\*\s*\(\s*(?:const\s+)?(\w+)\s*\*\s*\)\s*\(\s*%s\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*\)'), lambda m: (m.group(1), num(m.group(2)))),
]


def collect(text, var, force_bytes=False):
    out = []
    if force_bytes or re.search(r'(?:u8|const u8)\s*\*\s*%s' % re.escape(var), text):     # u8 *var: var[0xN] is a byte access
        for m in re.finditer(r'(?<![\w>.])%s\[\s*(0x[0-9A-Fa-f]+|\d+)\s*\]' % re.escape(var), text):
            out.append((m.start(), m.end(), 'u8', num(m.group(1))))
    for pat, get in PATTERNS:
        rx = re.compile(pat.pattern % re.escape(var))
        for m in rx.finditer(text):
            typ, off = get(m)
            out.append((m.start(), m.end(), norm(typ), off))
    out.sort()
    res, last = [], -1
    for a in out:
        if a[0] >= last:
            res.append(a)
            last = a[1]
    return res


def extend_struct(st, needs):
    """needs: {(off, typ)}. Split pad arrays. Returns new struct text for the body or None."""
    text = rd(st.path)
    edits = []
    # one field per (offset, size): the signed variant wins; accesses that overlap another field are reported
    chosen = {}
    for off, typ in sorted(needs):
        size = 4 if typ == 'void*' else SIZES.get(typ, 0)
        k = (off, size)
        if k not in chosen or (typ.startswith('s') and not chosen[k].startswith('s')):
            chosen[k] = typ
    taken_end = -1
    final = set()
    for (off, size), typ in sorted(chosen.items()):
        if off < taken_end:
            print('  0x%X %s overlaps the previous new field: left for a union / by hand' % (off, typ))
            continue
        final.add((off, typ))
        taken_end = off + size
    needs = final
    for off, typ in sorted(needs):
        size = 4 if typ == 'void*' else SIZES.get(typ)
        if size is None:
            print('  cannot add field of type', typ)
            continue
        host = None
        for f in st.fields:
            if f.off <= off < f.off + f.size * f.count:
                host = f
        if host is None:
            # past the end: append
            edits.append(('append', off, typ, size))
            continue
        if not (host.typ == 'u8' and host.count > 1 and re.match(r'(pad|unk)', host.name)):
            print('  offset 0x%X inside field %s: not a pad' % (off, host.name))
            continue
        edits.append(('split', host, off, typ, size))
    if not edits:
        return False
    # apply splits one pad at a time, from the last statement to the first
    done = set()
    body_edits = []
    byhost = {}
    for e in edits:
        if e[0] == 'split':
            byhost.setdefault(id(e[1]), (e[1], []))[1].append(e[2:])
    for _, (host, items) in byhost.items():
        items.sort()
        lines, cur = [], host.off
        end = host.off + host.count
        ok = True
        for off, typ, size in items:
            if off < cur or off + size > end:
                print('  overlap at 0x%X' % off)
                ok = False
                continue
            if off > cur:
                lines.append('    u8 pad%02X[%s];' % (cur, hex(off - cur) if off - cur > 9 else off - cur))
            nm = 'f%02X' % off
            if any(f.name == nm for f in st.fields):
                nm = 'g%02X' % off
            ctype = 'void *' if typ == 'void*' else typ
            lines.append('    %s %s;%s/* 0x%02X */' % (ctype, nm, ' ' if len(ctype) + len(nm) > 14 else ' ' * (16 - len(ctype) - len(nm)), off))
            cur = off + size
        if cur < end:
            lines.append('    u8 pad%02X[%s];' % (cur, hex(end - cur) if end - cur > 9 else end - cur))
        if ok:
            raw = host.stmt['raw']
            lead = raw[:len(raw) - len(raw.lstrip())]
            body_edits.append((host.stmt['span'], lead + '\n'.join(lines).lstrip(' ')))
    if not body_edits:
        return False
    for (a, b), new in sorted(body_edits, reverse=True):
        text = text[:a] + new + text[b:]
    wr(st.path, text)
    _cache.pop(st.name, None)
    return True


def patch_prototypes(region, func, var, typ):
    """After a parameter was retyped: change the same parameter in the prototypes of `func` in include/."""
    sig = re.search(r'\b%s\s*\(([^)]*)\)' % re.escape(func), region)
    params = [x.strip() for x in sig.group(1).split(',')] if sig else []
    idx = [k for k, x in enumerate(params) if re.search(r'\*\s*%s$' % re.escape(var), x)]
    if not idx:
        return
    rx = re.compile(r'(^[A-Za-z_][^\n;(]*\b%s\s*\()([^)]*)\)(?=[^;\n]*;)' % re.escape(func), re.M)

    def fix(m):
        ps = m.group(2).split(',')
        if idx[0] < len(ps):
            ps[idx[0]] = re.sub(r'(?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?\s*\*', typ + ' *', ps[idx[0]], count=1)
        return m.group(1) + ','.join(ps) + ')'
    for hp in glob.glob(os.path.join(ROOT, 'include', '**', '*.h'), recursive=True):
        ht = rd(hp)
        nt = rx.sub(fix, ht)
        if nt != ht:
            wr(hp, nt)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('file')
    ap.add_argument('--var', required=True)
    ap.add_argument('--type', required=True)
    ap.add_argument('--func')
    ap.add_argument('--retype', action='store_true')
    ap.add_argument('--extend', action='store_true')
    ap.add_argument('--dry', action='store_true')
    ap.add_argument('--from-types', default='', help='whole-file mode: retype every `<T> *var` declaration of these types (comma list)')
    ap.add_argument('--index-bytes', action='store_true', help='treat var[0xN] as a byte offset whatever the declared type')
    a = ap.parse_args()
    path = a.file if os.path.isabs(a.file) else os.path.join(ROOT, a.file)
    text = rd(path)
    lo, hi = (find_func(text, a.func) if a.func else (0, len(text)))
    region = text[lo:hi]
    st = find_struct(a.type)
    if st is None:
        sys.exit('struct %s not found' % a.type)
    hits = collect(region, a.var, a.index_bytes)

    def classify(s, e, typ):
        """-> (start, want, cast, store): `want` = the type a field should have for this access."""
        m = CASTRX.search(region[:s])
        cast = norm(m.group(1)) if m else None
        if cast and SIZES.get(cast) == SIZES.get(typ) and cast != typ:
            return m.start(), cast, cast, STORE.match(region[e:e + 4]) is not None
        return s, typ, None, STORE.match(region[e:e + 4]) is not None

    def resolve(s, e, typ, st):
        """-> (start, replacement-suffix, castprefix) or None."""
        start, want, cast, store = classify(s, e, typ)
        r = lookup(st, off_of[(s, e)], want)
        if r is not None:
            return start, r, ''
        if cast:                                  # (s16)FLD16(p, N) with a u16 field: keep the cast
            r = lookup(st, off_of[(s, e)], typ)
            if r is not None:
                return s, r, ''
        r = lookup(st, off_of[(s, e)], typ)
        if r is not None:
            return s, r, ''
        alt = SIGN.get(typ)
        if alt:
            r = lookup(st, off_of[(s, e)], alt)
            if r is not None:
                return s, r, '' if store else '(%s)' % typ
        return None

    off_of = {(s, e): off for s, e, typ, off in hits}
    miss = {}
    for s, e, typ, off in hits:
        if resolve(s, e, typ, st) is None:
            want = classify(s, e, typ)[1]
            miss[(off, want)] = miss.get((off, want), 0) + 1
    if miss and a.extend and not a.dry:
        if extend_struct(st, set(miss)):
            st = find_struct(a.type)
            miss = {}
            for s, e, typ, off in hits:
                if resolve(s, e, typ, st) is None:
                    want = classify(s, e, typ)[1]
                    miss[(off, want)] = miss.get((off, want), 0) + 1
    new, last = [], 0
    n = 0
    for s, e, typ, off in hits:
        r = resolve(s, e, typ, st)
        if r is None:
            continue
        start, sfx, pre = r
        if start < last:
            continue
        new.append(region[last:start])
        if sfx.endswith('@PTR'):
            if STORE.match(region[e:e + 4]):
                new.append('*(%s *)&%s->%s' % (typ, a.var, sfx[:-4]))     # store of a 32 bit value into a pointer field
            else:
                new.append('((%s)%s->%s)' % (typ, a.var, sfx[:-4]))
        else:
            new.append('%s%s->%s' % (pre, a.var, sfx))
        last = e
        n += 1
    new.append(region[last:])
    region2 = ''.join(new)
    # (T *)((u32)v->p)  ->  v->p   (when the field already has type T *) / (T *)v->p
    def _unwrap(m):
        fld = None
        for f in st.fields:
            if f.name == m.group(3).split('->')[-1].split('.')[0]:
                fld = f
        want = re.sub(r'\s+', '', m.group(1))
        if fld is not None and norm(fld.typ) == want:
            return m.group(2)
        return '(%s)%s' % (m.group(1), m.group(2))
    region2 = re.sub(r'\(\s*((?:const\s+)?\w+(?:\s+\w+)?\s*\*)\s*\)\s*\(\(u32\)(%s->(\w+))\)' % re.escape(a.var),
                     lambda m: _unwrap(re.match(r'(.*)', m.group(0)) and type('M', (), {'group': lambda self, i: [None, m.group(1), m.group(2), m.group(3)][i]})()),
                     region2)
    if a.retype and n and not miss:
        pat = re.compile(r'(?<![\w>.])((?:const\s+)?[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)?)\s*\*\s*%s\b(?=\s*[,;)=\[])' % re.escape(a.var))
        ms = list(pat.finditer(region2))
        if len(ms) != 1:
            print('retype: %d declarations of %s found, not changed' % (len(ms), a.var))
        else:
            m = ms[0]
            const = 'const ' if m.group(1).startswith('const ') else ''
            region2 = region2[:m.start()] + '%s%s *%s' % (const, a.type, a.var) + region2[m.end():]
    if a.retype and miss and not a.dry:
        print('%s %s: %d offsets have no field -> nothing written (atomic with --retype)' % (a.file, a.var, sum(miss.values())))
        for (off, typ), c in sorted(miss.items()):
            print('   missing 0x%X %s x%d' % (off, typ, c))
        return
    if a.retype and n and not miss and a.func and not a.dry:
        patch_prototypes(region2, a.func, a.var, a.type)
    if a.from_types and not a.func and not a.dry and not miss:
        frm = '|'.join(re.escape(x) for x in a.from_types.split(','))
        region2 = re.sub(r'(?<![\w>.])(const\s+)?(?:%s)\s*\*\s*%s\b(?=\s*[,;)=\[])' % (frm, re.escape(a.var)),
                         lambda m: '%s%s *%s' % (m.group(1) or '', a.type, a.var), region2)
        sigrx = r'^[A-Za-z_][^\n;]*?\b(\w+)\s*\(([^;{]*\b%s\s*\*\s*%s\b[^;{]*)\)\s*\n\{' % (re.escape(a.type), re.escape(a.var))
        for fm in re.finditer(sigrx, region2, re.M):
            patch_prototypes(fm.group(0), fm.group(1), a.var, a.type)
    print('%s %s (%s): %d rewritten, %d offsets without a field' % (a.file, a.var, a.type, n, sum(miss.values())))
    for (off, typ), c in sorted(miss.items()):
        print('   missing 0x%X %s x%d' % (off, typ, c))
    # other uses of var
    rest = [m.start() for m in re.finditer(r'(?<![\w>.])%s\b(?!->)' % re.escape(a.var), region2)]
    for p in rest[:30]:
        ln = region2.count('\n', 0, p)
        line = region2.split('\n')[ln]
        print('   other use: %s' % line.strip()[:110])
    if not a.dry:
        wr(path, text[:lo] + region2 + text[hi:])


if __name__ == '__main__':
    main()
