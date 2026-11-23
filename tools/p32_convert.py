#!/usr/bin/env python3
"""Step 3b of docs/pc_port/pc_port_plan.md: turn pointers stored in game data into P32 handles (include/types.h).

    python tools/p32_convert.py var Name [Name ...]        a game variable (GVAR with a pointer type), unique name
    python tools/p32_convert.py --check [files]            check the game and generated data on x64 with PTR32_HANDLES

What `var` does for each name:
  1. headers: `GVAR(T *, Name[, dims])` -> `GVAR(P32(T), Name[, dims])`, and `P32_DEFINE(T);` is added before the first use of T
     (kept in a list so that it is emitted once per header chain; see DEFINED below).
  2. every use of the name in src/reimpl and include: a read becomes `P32_GET(Name[idx])`, a plain assignment `Name = e;` becomes
     `P32_SET(Name, e);`. Uses that the textual rules do not understand (`Name += n`, `&Name`, `Name++`) are left alone and show up in --check
     as compile errors of the 64 bit build.
On the PS1 and the 32 bit host P32_GET / P32_SET expand to the plain pointer expression, so the PS1 code does not change (verify: md5 of
build/*_reimpl.* before and after).
"""
import glob, os, re, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
GCC64 = os.environ.get('MINGW64_GCC', 'C:/msys64/mingw64/bin/gcc.exe')
NL = chr(10)
KEYWORDS = {'return', 'case', 'else', 'do', 'if', 'while', 'for', 'switch', 'sizeof', 'goto'}
NOERR = ['-Wno-error=implicit-function-declaration', '-Wno-error=incompatible-pointer-types', '-Wno-error=int-conversion', '-Wno-error=implicit-int', '-Wno-error=return-mismatch']   # as platform/pc/Makefile
BASIC = {'void', 'char', 'u8', 's8', 'u16', 's16', 'u32', 's32'}


PLATFORM_HEADERS = {'include/types.h', 'include/p32_types.h', 'include/reloc.h', 'include/plat_host.h', 'include/data_layer.h', 'include/platform.h'}


def sources():
    return sorted(f for f in (glob.glob('src/reimpl/**/*.c', recursive=True) + glob.glob('include/**/*.h', recursive=True))
                  if f.replace(chr(92), '/') not in PLATFORM_HEADERS)


def read(p):
    return open(p, encoding='utf-8', errors='replace', newline='').read()


def write(p, s):
    open(p, 'w', encoding='utf-8', newline='').write(s)


def match_close(s, i, open_c, close_c):
    d = 0
    while i < len(s):
        if s[i] == open_c:
            d += 1
        elif s[i] == close_c:
            d -= 1
            if d == 0:
                return i
        i += 1
    return -1


def statement_end(s, i):
    """index of the ';' that ends the statement starting at i (depth 0)"""
    d = 0
    while i < len(s):
        c = s[i]
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
            if d < 0:
                return -1
        elif c == ';' and d == 0:
            return i
        i += 1
    return -1


def is_comment_or_string(s, pos):
    ls = s.rfind(NL, 0, pos) + 1
    line = s[ls:pos]
    if '//' in line or line.lstrip().startswith('/*') or re.match(r'\s*\*(\s|/|$)', line):
        return True
    return line.count(chr(34)) % 2 == 1


def convert_var(name):
    decl = re.compile(r'GVAR(_FAR)?\(\s*((?:const\s+)?\w+)\s*\*\s*,\s*' + name + r'\b')
    ftypes = set()
    for f in sources():
        if not f.endswith('.h'):
            continue
        s = read(f)
        m = decl.search(s)
        if m:
            ftypes.add((f, m[2]))
    if not ftypes:
        raise SystemExit('no GVAR pointer declaration of %s found' % name)
    for f, t in ftypes:
        s = read(f)
        s = decl.sub(lambda m: 'GVAR%s(P32(%s), %s' % (m[1] or '', m[2].replace('const ', 'c').replace(' ', ''), name), s, count=1)
        tn = t.replace('const ', 'c').replace(' ', '')
        if tn not in BASIC and not any(('P32_DEFINE(%s)' % tn) in read(g) for g in sources()):
            i = s.index('GVAR', s.index('P32(%s)' % tn) - 40)
            i = s.rfind(NL, 0, i) + 1
            s = s[:i] + 'P32_DEFINE(%s);' % tn + NL + s[i:]
        write(f, s)
        print('declaration: %s (%s *)' % (f, t))
    return {t for _, t in ftypes}


def rewrite_uses(name):
    use = re.compile(r'(?<![\w.>])' + name + r'\b')
    total = 0
    for f in sources():
        s = read(f)
        out, i, n = [], 0, 0
        for m in use.finditer(s):
            a = m.start()
            if a < i:
                continue
            if is_comment_or_string(s, a):
                continue
            line_start = s.rfind(NL, 0, a) + 1
            if re.match(r'\s*GVAR', s[line_start:a + 40]) or s[line_start:a].rstrip().endswith(('P32(', 'GET(', 'SET(')):
                continue
            e = m.end()
            while e < len(s) and s[e] == '[':          # subscripts belong to the handle expression
                c = match_close(s, e, '[', ']')
                if c < 0:
                    break
                e = c + 1
            expr = s[a:e]
            tail = s[e:e + 3].lstrip()
            if re.match(r'=(?!=)', s[e:].lstrip()):
                eq = s.index('=', e)
                end = statement_end(s, eq)
                if end > 0:
                    out.append(s[i:a]); out.append('P32_SET(%s, %s)' % (expr, s[eq + 1:end].strip())); i = end; n += 1
                    continue
            if re.match(r'(\+\+|--|\+=|-=)', s[e:].lstrip()) or s[max(0, a - 1)] == '&':
                print('left alone: %s:%d %s' % (f, s.count(NL, 0, a) + 1, s[line_start:s.find(NL, a)].strip()[:80]))
                continue
            out.append(s[i:a]); out.append('P32_GET(%s)' % expr); i = e; n += 1
        if n:
            out.append(s[i:])
            write(f, ''.join(out))
            total += n
    print('uses rewritten: %d' % total)


def expr_start(s, p):
    """start of the postfix expression that ends just before index p (p is at `->` or `.`)"""
    while True:
        while p > 0 and s[p - 1] in ' ' + chr(9):
            p -= 1
        if p > 0 and s[p - 1] in ')]':
            close = s[p - 1]
            opn = '(' if close == ')' else '['
            d, q = 0, p - 1
            while q >= 0:
                if s[q] == close:
                    d += 1
                elif s[q] == opn:
                    d -= 1
                    if d == 0:
                        break
                q -= 1
            p = q
            if close == ']':
                continue
            while p > 0 and s[p - 1] in ' ' + chr(9):
                p -= 1
            w = p
            while w > 0 and (s[w - 1].isalnum() or s[w - 1] == '_'):
                w -= 1
            if w < p and s[w:p] not in KEYWORDS:   # a call: f(...)
                p = w
        elif p > 0 and (s[p - 1].isalnum() or s[p - 1] == '_'):
            w = p
            while w > 0 and (s[w - 1].isalnum() or s[w - 1] == '_'):
                w -= 1
            if s[w:p] in KEYWORDS:
                return p
            p = w
        else:
            return p
        q = p
        while q > 0 and s[q - 1] in ' ' + chr(9):
            q -= 1
        if s[max(0, q - 2):q] == '->':
            p = q - 2
        elif q > 0 and s[q - 1] == '.':
            p = q - 1
        else:
            return p


def struct_tags():
    """names X for which `struct X` and the typedef name X are the same type (typedef struct X {...} X; or typedef struct X X;)"""
    same = set()
    for f in sources():
        if not f.endswith('.h'):
            continue
        t = read(f)
        for m in re.finditer(r'typedef\s+(?:struct|union)\s+(\w+)\s*\{', t):
            c = match_close(t, m.end() - 1, '{', '}')
            n = re.match(r'\s*(\w+)', t[c + 1:c + 60])
            if n and n[1] == m[1]:
                same.add(m[1])
        for m in re.finditer(r'typedef\s+(?:struct|union)\s+(\w+)\s+(\w+)\s*;', t):
            if m[1] == m[2]:
                same.add(m[1])
    return same


def convert_member(name):
    """data pointer members called `name` in struct bodies of the headers -> P32(T); returns the dims count"""
    pat = re.compile(r'^(\s+)((?:const\s+)?)((?:struct\s+)?)(\w+)\s*\*\s*' + name + r'\s*((?:\[[^\]]*\])*)\s*;', re.M)
    ndims, found = 0, 0
    TAGS = struct_tags()
    for f in sources():
        if not f.endswith('.h'):
            continue
        s = read(f)
        def is_tag(m):
            return bool(m[3]) or m[4] in TAGS

        def tname(m):
            return ('c' if m[2] else '') + ('struct_' if is_tag(m) else '') + m[4]

        def rep(m):
            nonlocal ndims, found
            ndims = max(ndims, m[5].count('['))
            found += 1
            return '%sP32(%s) %s%s;' % (m[1], tname(m), name, m[5])
        s2 = pat.sub(rep, s)
        if s2 != s:
            for m in list(pat.finditer(s)):
                tn = tname(m)
                if tn in BASIC or (m[2] and m[4] in BASIC) or any(('P32_%s' % tn) in read(g) and 'P32_DEFINE' in read(g) and re.search(r'P32_DEFINE\w*\(%s\)' % re.escape(m[4]), read(g)) for g in sources() if False):
                    continue
                kind = 'P32_DEFINE' + ('_S' if is_tag(m) else '') + ('C' if m[2] and is_tag(m) else ('_C' if m[2] else ''))
                line = '%s(%s);' % (kind, m[4])
                if any(line in read(g) for g in sources() if g.endswith('.h')) or line in s2:
                    continue
                i = s2.index('P32(%s) %s' % (tn, name))
                j = max(s2.rfind(NL + 'typedef', 0, i), s2.rfind(NL + 'struct', 0, i))
                s2 = s2[:j + 1] + line + NL + s2[j + 1:]
            write(f, s2)
            print('member declaration(s) in %s' % f)
    if not found:
        raise SystemExit('no data pointer member %s found' % name)
    return ndims


SENT = chr(1)


def is_decl_line(s, a):
    ls = s.rfind(NL, 0, a) + 1
    return bool(re.match(r'\s*(GVAR|extern|P32_DEFINE)', s[ls:a + 40]))


def rewrite_member_text(s, name, ndims, where, var=False):
    """returns (new text, number of rewrites). Pass 1: `x->name = rhs;` -> P32_SET(x->name, rhs) (the uses inside rhs and in the prefix x are
    rewritten too; the target itself is marked with SENT so that pass 2 leaves it). Pass 2, right to left: every other use -> P32_GET(expr),
    the prefix of the expression is rewritten first, so a chain a->b->c gives P32_GET(P32_GET(a->b)->c)."""
    use = re.compile(r'(?<![\w.>])' + name + r'\b') if var else re.compile(r'(->|\.)\s*' + name + r'\b')
    cnt = [0]

    def mark(t):
        if var:
            return t[:1] + SENT + t[1:]
        return t.replace('->', '-' + SENT + '>').replace('.', '.' + SENT)

    def span(s, m):
        a = m.start()
        st = a if var else expr_start(s, a)
        while st < a and s[st] in ' ' + chr(9):
            st += 1
        e = m.end()
        for _ in range(ndims):
            if e < len(s) and s[e] == '[':
                c = match_close(s, e, '[', ']')
                if c < 0:
                    break
                e = c + 1
        return a, st, e

    def pass1(s):
        out, i = [], 0
        for m in use.finditer(s):
            a, st, e = span(s, m)
            if a < i or st < i or is_comment_or_string(s, a) or (var and is_decl_line(s, a)):
                continue
            if re.match(r'\s*=(?!=)', s[e:]) and not re.search(r'(^|[^\w)\]])\*\s*$', s[:st]):
                eq = s.index('=', e)
                end = statement_end(s, eq)
                if end > 0:
                    rhs = pass1(s[eq + 1:end].strip())
                    prefix = pass1(s[st:a])
                    tgt = prefix + mark(m.group(0)) + s[m.end():e]
                    out.append(s[i:st]); out.append('P32_SET(%s, %s)' % (tgt, rhs)); i = end; cnt[0] += 1
        out.append(s[i:])
        return ''.join(out)

    def pass2(s):
        ms = list(use.finditer(s))
        for m in reversed(ms):
            a, st, e = span(s, m)
            if is_comment_or_string(s, a) or (var and is_decl_line(s, a)):
                continue
            if re.match(r'\s*(\+\+|--|\+=|-=)', s[e:]) or (st > 0 and s[st - 1] == '&' and not re.match(r'\s*(->|\.|\[)', s[e:])):
                print('left alone: %s:%d' % (where, s.count(NL, 0, a) + 1))
                continue
            prefix = pass2(s[st:a])
            return pass2(s[:st]) + 'P32_GET(' + prefix + s[a:e] + ')' + s[e:]
        return s

    def pass_inc(s):
        """x++ / x-- / ++x / --x / x += n / x -= n on a handle"""
        out, i = [], 0
        for m in use.finditer(s):
            a, st, e = span(s, m)
            if a < i or st < i or is_comment_or_string(s, a) or (var and is_decl_line(s, a)):
                continue
            rest = s[e:]
            op = re.match(r'\s*(\+\+|--)', rest)
            if op:
                prefix = pass_inc(s[st:a])
                tgt = prefix + mark(m.group(0)) + s[m.end():e]
                out.append(s[i:st]); out.append('P32_%s(%s)' % ('POSTINC' if op[1] == '++' else 'POSTDEC', tgt)); i = e + op.end(); cnt[0] += 1
                continue
            pre = re.search(r'(\+\+|--)\s*$', s[:st])
            if pre and not re.match(r'\s*(->|\.|\[)', rest):
                # prefix form: ++x
                prefix = pass_inc(s[st:a])
                tgt = prefix + mark(m.group(0)) + s[m.end():e]
                out.append(s[i:st - len(pre.group(0)) if False else pre.start()]); out.append('P32_%s(%s)' % ('PREINC' if pre[1] == '++' else 'PREDEC', tgt)); i = e; cnt[0] += 1
                continue
            ad = re.match(r'\s*(\+=|-=)', rest)
            if ad:
                end = statement_end(s, e)
                if end > 0:
                    k = s.index('=', e)
                    rhs = pass_inc(s[k + 1:end].strip())
                    prefix = pass_inc(s[st:a])
                    tgt = prefix + mark(m.group(0)) + s[m.end():e]
                    out.append(s[i:st]); out.append('P32_ADD(%s, %s%s)' % (tgt, '' if ad[1] == '+=' else '-', '(' + rhs + ')' if ad[1] == '-=' else rhs)); i = end; cnt[0] += 1
        out.append(s[i:])
        return ''.join(out)

    r = pass2(pass_inc(pass1(s)))
    cnt[0] += r.count('P32_GET(') - s.count('P32_GET(')
    return r.replace(SENT, ''), cnt[0]


def rewrite_member_uses(name, ndims):
    total = 0
    for f in sources():
        s = read(f)
        s2, n = rewrite_member_text(s, name, ndims, f)
        if n:
            write(f, s2)
            total += n
    print('member uses rewritten: %d' % total)


def regenerate_defines():
    """Remove every scattered P32_DEFINE* line of the headers and write the definitions again: tag types and const basics in
    include/p32_types.h (included by types.h), typedef names of anonymous structs right after their typedef."""
    tags0 = struct_tags()
    for f in sources():                      # P32(X) with `struct X` == X is the tag form
        t = read(f)
        t2 = re.sub(r'\bP32\((c?)(\w+)\)', lambda m: ('P32(%sstruct_%s)' % (m[1], m[2])) if m[2] in tags0 else m[0], t)
        if t2 != t:
            write(f, t2)
    uses = set()
    for f in sources():
        uses |= set(re.findall(r'\bP32\((\w+)\)', read(f)))
    fuses = set()
    for f in sources():
        fuses |= set(re.findall(r'\bP32F\((\w+)\)', read(f)))
    for f in sources():
        if f.endswith('.h') and f not in ('include/types.h', 'include/p32_types.h'):
            s = read(f)
            s2 = re.sub(r'^P32_DEFINE\w*\(\w+\);[ ]*' + chr(13) + '?' + NL, '', s, flags=re.M)
            if s2 != s:
                write(f, s2)
    tags = struct_tags()
    central, later = [], []
    for u in sorted(uses):
        if u in BASIC or u in ('cvoid', 'cchar', 'cu8', 's8', 'cu16', 'cs16', 'cu32', 'cs32', 'cs8'):
            continue
        const = u.startswith('c') and not u.startswith('cstruct_') and u[1:] in tags | BASIC or u.startswith('cstruct_')
        base = u[1:] if (u.startswith('cstruct_') or (const and not u.startswith('struct_'))) else u
        if base.startswith('struct_'):
            base = base[len('struct_'):]
            central.append('P32_DEFINE_S%s(%s);' % ('C' if u.startswith('c') else '', base))
        elif base in tags:
            central.append('P32_DEFINE_S%s(%s);' % ('C' if const else '', base))
        else:
            later.append((base, const))
    # plain pointer macros (PS1, 32 bit host): a typedef'd pointer type changes how GCC folds address arithmetic, so P32(T) must be `T *` itself
    names = set(uses) | BASIC | {'c' + b for b in BASIC}
    macros = []
    for u in sorted(names):
        const = u.startswith('c') and not u.startswith('cstruct_') and (u[1:] in BASIC or u[1:] in tags | {x for x in uses})
        base = u
        pre = ''
        if u.startswith('cstruct_'):
            pre, base = 'const struct ', u[len('cstruct_'):]
        elif u.startswith('struct_'):
            pre, base = 'struct ', u[len('struct_'):]
        elif u.startswith('c') and u[1:] in (BASIC | {x for x in uses}) and u[1:] not in ('',):
            pre, base = 'const ', u[1:]
        else:
            pre = ''
        macros.append('#define P32_%s %s%s *' % (u, pre, base))
    macros += ['#define P32_f%s %s' % (u, u) for u in sorted(fuses)]
    for u in sorted(fuses):
        later.append((u, 'F'))
    out = ['/* GENERATED by tools/p32_convert.py (regenerate_defines): types of pointers stored in game data. Do not edit. */',
           '#ifdef PTR32_HANDLES'] + sorted(set(central)) + ['#else'] + macros + ['#endif']
    write('include/p32_types.h', NL.join(out) + NL)
    for base, const in later:
        placed = False
        for f in sources():
            if not f.endswith('.h') or f == 'include/p32_types.h':
                continue
            s = read(f)
            m = re.search(r'^(\} ' + base + r'(?:\[[^;]*\])?;|typedef [^;{]*\b' + base + r';|typedef [^;{]*\(\s*\*\s*' + base + r'\s*\)[^;{]*;)[^' + NL + ']*' + NL, s, re.M)
            if m:
                line = ('P32_DEFINE_F(%s);' if const == 'F' else ('P32_DEFINE_C(%s);' if const else 'P32_DEFINE(%s);')) % base
                if line not in s:
                    s = s[:m.end()] + line + NL + s[m.end():]
                    write(f, s)
                placed = True
                break
        if not placed:
            print('no typedef found for', base)


def compile_errors(files):
    """[(file, [error lines])] of the 64 bit handle build"""
    from concurrent.futures import ThreadPoolExecutor
    env = dict(os.environ, LC_ALL='C', PATH=os.path.dirname(GCC64) + os.pathsep + os.environ.get('PATH', ''))

    def one(f):
        p = subprocess.run([GCC64, '-fsyntax-only', '-w', '-std=gnu99', '-DPLATFORM_PC', '-DPTR32_HANDLES', '-Iinclude'] + NOERR + [f], capture_output=True, text=True, env=env)
        return f, p.stderr.splitlines()
    with ThreadPoolExecutor(4) as ex:
        return list(ex.map(one, files))


def check(files):
    if not files:
        files = sorted(glob.glob('src/**/*.c', recursive=True))
    failed = 0
    for _, diagnostics in compile_errors(files):
        if diagnostics:
            print('\n'.join(diagnostics), file=sys.stderr)
            failed += 1
    print(f'{len(files)} files checked, {failed} with errors')
    return int(failed != 0)


def split_args(t):
    d, out, cur = 0, [], ''
    for c in t:
        if c in '([{':
            d += 1
        elif c in ')]}':
            d -= 1
        if c == ',' and d == 0:
            out.append(cur); cur = ''
        else:
            cur += c
    out.append(cur)
    return out


def unwrap_sites(results):
    """macro uses (file, line, col) that the compiler rejects because their argument is not a handle"""
    sites = set()
    for f, lines in results:
        for i, l in enumerate(lines):
            if ' error: ' in l and ((' request for member ' in l and ("'tp'" in l or "'h'" in l)) or "no member named 'tp'" in l or "no member named 'h'" in l or 'is a pointer; did you mean' in l):
                last = None
                for k in range(i + 1, min(i + 20, len(lines))):
                    if ' error: ' in lines[k]:
                        break
                    m = re.match(r"(\S+?):(\d+):(\d+): note: in expansion of macro 'P32_(GET|SET|IS_NULL|POSTINC|POSTDEC|ADD)'", lines[k])
                    if m and not m[1].replace(chr(92), '/').endswith('include/types.h'):
                        last = (m[1].replace(chr(92), '/'), int(m[2]), int(m[3]), m[4])   # the innermost macro of the chain is the last note
                if last:
                    sites.add(last)
    return sites


def unwrap(sites):
    by = {}
    for f, ln, col, kind in sites:
        by.setdefault(f, []).append((ln, col, kind))
    for f, items in by.items():
        s = read(f)
        lines = s.split(NL)
        for ln, col, kind in sorted(items, reverse=True):
            t = lines[ln - 1]
            c = col - 1
            name = 'P32_' + kind
            if t[c:c + len(name)] != name:
                print('cannot unwrap %s:%d:%d' % (f, ln, col)); continue
            o = c + len(name)
            if t[o] != '(':
                continue
            e = match_close(t, o, '(', ')')
            if e < 0:
                print('multi-line macro use %s:%d' % (f, ln)); continue
            inner = t[o + 1:e]
            args = split_args(inner)
            if kind == 'GET':
                rep = inner
            elif kind == 'SET' and len(args) == 2:
                rep = '(%s = %s)' % (args[0].strip(), args[1].strip())
            elif kind == 'IS_NULL':
                rep = '(%s == 0)' % inner
            elif kind in ('POSTINC', 'POSTDEC'):
                rep = '(%s)%s' % (inner, '++' if kind == 'POSTINC' else '--')
            elif kind == 'ADD' and len(args) == 2:
                rep = '(%s += %s)' % (args[0].strip(), args[1].strip())
            else:
                print('cannot unwrap %s %s:%d' % (kind, f, ln)); continue
            lines[ln - 1] = t[:c] + rep + t[e + 1:]
        write(f, NL.join(lines))


def fix_loop():
    files = [f for f in sources() if f.endswith('.c')]
    for rnd in range(8):
        res = compile_errors(files)
        sites = unwrap_sites(res)
        print('round %d: %d wrong wraps' % (rnd, len(sites)))
        if not sites:
            break
        unwrap(sites)


def convert_var2(name):
    """GVAR / GVAR_FAR pointer variable -> P32 type (struct tag aware); returns the number of array dimensions"""
    TAGS = struct_tags()
    decl = re.compile(r'(GVAR(?:_FAR)?)\(\s*((?:const\s+)?)((?:struct\s+)?)(\w+)\s*\*\s*,\s*' + name + r'\b(?:\s*,\s*((?:\[[^\]]*\]\s*)*))?\)')
    nd = 0
    found = False
    for f in sources():
        if not f.endswith('.h'):
            continue
        s = read(f)

        def rep(m):
            nonlocal nd, found
            found = True
            nd = max(nd, (m[5] or '').count('['))
            tag = bool(m[3]) or m[4] in TAGS
            tn = ('c' if m[2] else '') + ('struct_' if tag else '') + m[4]
            return '%s(P32(%s), %s%s)' % (m[1], tn, name, (', ' + m[5].strip()) if m[5] else '')
        s2 = decl.sub(rep, s)
        if s2 != s:
            write(f, s2)
    if not found:
        raise SystemExit('no GVAR pointer %s' % name)
    return nd


def convert_vars(names):
    for n in names:
        try:
            nd = convert_var2(n)
        except SystemExit as e:
            print('skip', n, e)
            continue
        total = 0
        for f in sources():
            s = read(f)
            s2, k = rewrite_member_text(s, n, nd, f, var=True)
            if k:
                write(f, s2)
                total += k
        print('%s: %d uses' % (n, total))


def fn_types():
    t = set()
    for f in sources():
        if f.endswith('.h'):
            t |= set(re.findall(r'typedef[^;{]*\(\s*\*\s*(\w+)\s*\)\s*\(', read(f)))
    return t


def convert_fn(name):
    """members and GVARs of a function pointer typedef type called `name` -> P32F(T); returns the array dimension count"""
    FN = '|'.join(sorted(fn_types()))
    mem = re.compile(r'^(\s+)(' + FN + r')\s+' + name + r'\s*((?:\[[^\]]*\])*)\s*;', re.M)
    var = re.compile(r'(GVAR(?:_FAR)?)\(\s*(' + FN + r')\s*,\s*' + name + r'\b(?:\s*,\s*((?:\[[^\]]*\]\s*)*))?\)')
    nd, found = 0, False
    kinds = set()
    for f in sources():
        if not f.endswith('.h'):
            continue
        s = read(f)

        def rm(m):
            nonlocal nd, found
            found = True
            kinds.add('member')
            nd = max(nd, m[3].count('['))
            return '%sP32F(%s) %s%s;' % (m[1], m[2], name, m[3])

        def rv(m):
            nonlocal nd, found
            found = True
            kinds.add('var')
            nd = max(nd, (m[3] or '').count('['))
            return '%s(P32F(%s), %s%s)' % (m[1], m[2], name, (', ' + m[3].strip()) if m[3] else '')
        s2 = var.sub(rv, mem.sub(rm, s))
        if s2 != s:
            write(f, s2)
    if not found:
        raise SystemExit('no function pointer member or GVAR %s' % name)
    return nd, kinds


def convert_fns(names):
    for n in names:
        try:
            nd, kinds = convert_fn(n)
        except SystemExit as e:
            print('skip', n, e)
            continue
        total = 0
        for f in sources():
            s = read(f)
            s1, k1 = rewrite_member_text(s, n, nd, f, var=False) if 'member' in kinds else (s, 0)
            s2, k2 = rewrite_member_text(s1, n, nd, f, var=True) if 'var' in kinds else (s1, 0)
            if k1 + k2:
                write(f, s2)
                total += k1 + k2
        print('%s: %d uses' % (n, total))


def main():
    a = sys.argv[1:]
    if a and a[0] == '--check':
        raise SystemExit(check(a[1:]))
    elif a and a[0] == 'fns':
        convert_fns(a[1:])
    elif a and a[0] == 'vars':
        convert_vars(a[1:])
    elif a and a[0] == 'defines':
        regenerate_defines()
    elif a and a[0] == 'fix':
        fix_loop()
    elif a and a[0] == 'member':
        for name in a[1:]:
            rewrite_member_uses(name, convert_member(name))
    elif a and a[0] == 'var':
        for name in a[1:]:
            types = convert_var(name)
            rewrite_uses(name)
    else:
        raise SystemExit(__doc__)


if __name__ == '__main__':
    main()
