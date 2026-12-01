#!/usr/bin/env python3
"""Keep the layouts of the game object views consistent on 32 and 64 bit hosts.

The data block of a slot is read through several structures (Actor, EnemyObj, Vehicle, CameraBlock, ...), so a field they share must stay at one
offset. Rule: every four byte slot of SLOTS (an offset of the 32 bit layout where at least one view holds a pointer) is eight bytes wide on a
64 bit host in every view. A member at offset x of the 32 bit layout is then at
    x + 4 * (number of slots that end at or before x)
Views that hold no pointer in a slot get OBJ_WIDE(n) padding (include/game.h).

    python tools/obj_layout.py             check every member of every view
    python tools/obj_layout.py --insert    add the missing OBJ_WIDE padding, then check

Needs the 32 and 64 bit MinGW gcc (MINGW32_GCC / MINGW64_GCC).
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
GCC = {32: os.environ.get('MINGW32_GCC', 'C:/msys64/mingw32/bin/gcc.exe'),
       64: os.environ.get('MINGW64_GCC', 'C:/msys64/mingw64/bin/gcc.exe')}

SLOTS = (0x2C, 0x30, 0x34, 0x38, 0x3C, 0x44, 0x48, 0x4C, 0x50, 0x58, 0x60, 0x64, 0x68, 0x6C, 0x88, 0x8C, 0x94, 0x98, 0xD8)
VIEWS = {
    'include/game.h': ('LevelInfo', 'FxObj', 'Actor', 'CapeObj', 'Vehicle', 'MapActor', 'HpObj', 'AngledObj'),
    'include/ovl2.h': ('EnemyObj', 'PropObj', 'MapActorObj', 'HitObj', 'CameraBlock', 'PlatObj', 'ParticleEmitterObj',
                       'MapEmitterObj', 'QuadObj', 'SmokeEmitterObj'),
    'include/sound_types.h': ('SoundThing', 'SoundObj', 'SceneInfo'),
    'src/reimpl/mocap/mocap.c': ('CmdActor',),
}


def wide(x):
    return x + 4 * sum(1 for s in SLOTS if s + 4 <= x)


def read(path):
    return open(path, encoding='utf-8', newline='').read()


def body_of(text, name):
    """(start, end) of the text between the braces of `typedef struct ... { } name;`"""
    end = re.search(r'\}\s*%s;' % name, text).start()
    depth = 0
    for i in range(end, -1, -1):
        if text[i] == '}':
            depth += 1
        elif text[i] == '{':
            depth -= 1
            if depth == 0:
                return i + 1, end
    raise SystemExit('no body for ' + name)


def members(text, name):
    """Top level members as (first field name, end of the declaration in `text`). Padding macros are skipped."""
    begin, end = body_of(text, name)
    masked = re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m.group()), text[begin:end], flags=re.S)
    out, depth, start = [], 0, 0
    for i, c in enumerate(masked):
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        elif c == ';' and depth == 0:
            decl = masked[start:i]
            start = i + 1
            if decl.strip().startswith('OBJ_WIDE'):
                continue
            inner = decl
            if '{' in decl:
                inner = decl[decl.index('{') + 1:]
                inner = re.sub(r'OBJ_WIDE\([^)]*\);', ' ', inner)
                inner = re.sub(r'\b(struct|union)\s*\{', ' ', inner).split(';')[0]
            field = re.search(r'\(\s*\*\s*(\w+)\s*\)', inner) or re.search(r'(\w+)\s*(\[[^\]]*\]\s*)*(,|$)', inner.strip())
            out.append((field.group(1), begin + i + 1))
    return out


# the headers a probe of each file's views needs (ovl2.h and sound_types.h cannot be included together)
HEADERS = {'include/game.h': ('game.h',), 'include/ovl2.h': ('ovl2.h',), 'include/sound_types.h': ('sound_types.h',),
           'src/reimpl/mocap/mocap.c': ('game.h',)}


def probe(bits, tables):
    values = {}
    cc = GCC[bits]
    env = dict(os.environ, LC_ALL='C', PATH=os.path.dirname(cc) + os.pathsep + os.environ.get('PATH', ''))
    os.makedirs('build', exist_ok=True)
    for path, names in VIEWS.items():
        src = ['#include <stddef.h>'] + ['#include "%s"' % h for h in HEADERS[path]]
        if path.endswith('.c'):
            text = read(path)
            for name in names:
                begin, end = body_of(text, name)
                src += ['#pragma pack(push, 4)', 'typedef struct %s {%s} %s;' % (name, text[begin:end], name), '#pragma pack(pop)']
        keys = []
        for name in names:
            for field, _ in tables[name]:
                src.append('const unsigned v%d = offsetof(%s, %s);' % (len(keys), name, field))
                keys.append((name, field))
            src.append('const unsigned v%d = sizeof(%s);' % (len(keys), name))
            keys.append((name, None))
        open('build/obj_probe.c', 'w').write('\n'.join(src) + '\n')
        p = subprocess.run([cc, '-S', '-w', '-std=gnu99', '-DPLATFORM_PC', '-Iinclude', 'build/obj_probe.c', '-o', 'build/obj_probe.s'],
                           capture_output=True, text=True, env=env)
        if p.returncode:
            raise SystemExit(p.stderr[:3000])
        asm = open('build/obj_probe.s').read()
        for i, key in enumerate(keys):
            m = re.search(r'^_?v%d:\s*\n\s+\.(long|space)\s+(\d+)' % i, asm, re.M)
            values[key] = 0 if m.group(1) == 'space' else int(m.group(2))
    return values


def measure():
    tables = {name: members(read(path), name) for path, names in VIEWS.items() for name in names}
    return tables, probe(32, tables), probe(64, tables)


def insert():
    tables, o32, o64 = measure()
    for path, names in VIEWS.items():
        text = read(path)
        edits = []
        for name in names:
            mem = members(text, name)
            for i, (field, end) in enumerate(mem):
                key, nxt = (name, field), (name, mem[i + 1][0] if i + 1 < len(mem) else None)
                need = (wide(o32[nxt]) - wide(o32[key])) - (o64[nxt] - o64[key])
                if need < 0 or need % 4:
                    raise SystemExit('%s.%s at 0x%X: wider than its slots allow (%d bytes); add the offset to SLOTS' % (name, field, o32[key], -need))
                if need:
                    edits.append((end, need // 4))
        for end, n in sorted(edits, reverse=True):
            eol = text.find('\n', end)
            cr = '\r' if text[eol - 1] == '\r' else ''
            indent = '    '
            text = text[:eol + 1] + indent + 'OBJ_WIDE(%d);%s\n' % (n, cr) + text[eol + 1:]
        if edits:
            open(path, 'w', encoding='utf-8', newline='').write(text)
        print('%s: %d paddings added' % (path, len(edits)))


def check():
    tables, o32, o64 = measure()
    bad = 0
    for name, mem in tables.items():
        for field, _ in mem + [(None, 0)]:
            x = o32[(name, field)]
            want, got = wide(x), o64[(name, field)]
            if field is None:
                continue
            if want != got:
                print('%s.%s: offset 0x%X on 32 bit, 0x%X on 64 bit, expected 0x%X' % (name, field, x, got, want))
                bad += 1
    print('%d views, %d members misplaced' % (len(tables), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    if '--insert' in sys.argv[1:]:
        insert()
    sys.exit(check())
