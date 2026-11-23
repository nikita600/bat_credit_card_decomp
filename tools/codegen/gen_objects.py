#!/usr/bin/env python3
"""Generate separate PC data objects and import tables from gen_layout.py metadata."""
import json
import os
import re
import struct
import sys
from bisect import bisect_right
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / 'tools'))
from modules import Module  # noqa: E402
from analysis.reloc_scan import symbols  # noqa: E402

MODULES = ('main', 'ovl1', 'ovl2', 'ovl5')
EXTERNAL = {'MapCellFlagsWords': ('OverlayLoadArea', 2)}
VIEWS = {'View3dSpinX': ('ovl5', 0x800159A8, 2), 'View3dSpinY': ('ovl5', 0x800159AA, 2)}
CALLBACK_SIGNATURES = {
    'FileSlotFn': ('int', 'FileSlot *'),
    'GameCmdFn': ('int', 'const ScriptCmd *, Fsm *'),
    'ScriptFn': ('void', 'Actor *, int, int'),
    'SoundCtlFn': ('int', 'int'),
    'SubdivFn': ('u32', 'u8 *, u32 *, u32'),
}
NATIVE_TABLE_TYPES = {'IffChunkDef', 'RenderCommand', *CALLBACK_SIGNATURES}


def write(path, lines):
    with open(ROOT / path, 'w', encoding='utf-8', newline='\n') as file:
        file.write('\n'.join(lines) + '\n')


def load(mod):
    module = Module(mod)
    model = json.loads((ROOT / f'build/reloc/layout_{mod}.json').read_text())
    model['base'] = module.base
    model['payload'] = (ROOT / module.orig).read_bytes()[module.hdr:]
    model['regions'] = model['scan']
    return model


def shared_ranges(fields):
    extents = {name: (address, address + size) for address, size, name, _ in fields}
    with open(ROOT / 'src/data/known_objects.txt', encoding='utf-8') as file:
        for line in file:
            words = line.split('#', 1)[0].split()
            if len(words) == 3 and words[0] == 'BLOCK' and words[1] in extents:
                yield extents[words[1]][0], extents[words[2]][1]


def make_objects(model, mod):
    objects = []
    fields = []
    native = native_tables(model)
    for address, size, name, declaration in model['fields']:
        if declaration.split()[0] in NATIVE_TABLE_TYPES:
            continue
        # The four named light flags already have their own state objects. Keep their values
        # independent while allocating all 24 records walked by UpdateGlobalLights.
        if name == 'GlobalLightRecords':
            size = 24 * 20
            declaration = f'u8 {name}[{size}]'
        fields.append((address, size, name, declaration))
    fields += [
        (address, size, name, f'u16 {name}')
        for name, (owner, address, size) in VIEWS.items() if owner == mod
    ]
    shared = dict(shared_ranges(fields))
    shared_end = 0
    for field in sorted(fields, key=lambda item: item[0]):
        start, size, name, _ = field
        previous_end = objects[-1][1] if objects else start
        crosses_native = any(previous_end < address + length and address < start
                             for address, length, _, _ in native)
        if crosses_native and start < shared_end:
            raise SystemExit(f'{mod}: a native table splits shared storage before {name}')
        if objects and not crosses_native and (start < shared_end or start - previous_end <= 16):
            prev_start, prev_end, symbol, members = objects[-1]
            objects[-1] = prev_start, max(prev_end, start + size), symbol, members + [field]
        else:
            objects.append((start, start + size, 'Import_' + name, [field]))
        shared_end = max(shared_end, shared.get(start, 0))
    # There are address words into anonymous tables and strings between the declared objects.
    # Keep each such file-data gap as an object. Code outside the data regions is never copied here.
    occupied = sorted([(a, b) for a, b, _, _ in objects] +
                      [(a, a + size) for _, a, _, size in model['state']] +
                      [(a, a + size) for a, size, _, _ in native])
    for begin, end in model['regions']:
        end = min(end, model['base'] + len(model['payload']))
        cursor = begin
        for start, stop in occupied:
            if start >= end:
                break
            if cursor < start:
                objects.append((cursor, start, f'Import_{mod}_{cursor:08X}', []))
            cursor = max(cursor, stop)
        if cursor < end:
            objects.append((cursor, end, f'Import_{mod}_{cursor:08X}', []))
    return sorted(objects)


def find_object(objects, starts, address):
    index = bisect_right(starts, address) - 1
    if index >= 0:
        begin, end, symbol, members = objects[index]
        if address < end:
            return begin, end, symbol, members
    return None


def native_tables(model):
    return [field for field in model['fields'] if field[3].split()[0] in NATIVE_TABLE_TYPES]


def emit_native_tables(mod, model, objects, functions):
    """Validate the source words and assign ordinary C pointers to the table fields."""
    declarations = []
    aliases = {}
    refs = []
    assignments = []
    scalar_fields = []
    native = native_tables(model)
    if not native:
        return declarations, refs, assignments, scalar_fields
    starts = [obj[0] for obj in objects]
    links = json.loads((ROOT / f'build/reloc/links_{mod}.json').read_text())
    resident = {addr: owner for owner, sites in links['cross'].items() for addr in sites}

    def ref(address):
        offset = address - model['base']
        value, = struct.unpack_from('<I', model['payload'], offset)
        refs.append(f'    {{ 0x{offset:X}u, 0x{value:08X}u }},')
        return value

    def name_target(value):
        if value == 0:
            return 'NULL'
        obj = find_object(objects, starts, value)
        if obj is None:
            raise SystemExit(f'{mod}: IFF name 0x{value:08X} has no backing object')
        begin, _, symbol, _ = obj
        offset = value - begin + begin % 4
        return f'(const char *)&{symbol} + 0x{offset:X}'

    def callback(address, result, params):
        value = ref(address)
        return callback_target(address, value, result, params)

    def callback_target(address, value, result, params):
        if value == 0:
            return 'NULL'
        owner = resident.get(address, mod)
        name = functions[owner].get(value) or functions['main'].get(value)
        if name is None:
            raise SystemExit(f'{mod}: unknown callback 0x{value:08X} in table at 0x{address:08X}')
        key = (name, result, params)
        alias = aliases.get(key)
        if alias is None:
            alias = f'ImportCallback_{len(aliases)}'
            aliases[key] = alias
            declarations.append(f'{result} {alias}({params}) PLAT_LABEL("{name}");')
        return alias

    for start, size, name, declaration in native:
        declarations.append(f'{declaration};')
        if declaration.startswith('IffChunkDef '):
            for index, address in enumerate(range(start, start + size, 8)):
                text = name_target(ref(address))
                fn = callback(address + 4, 'int', 'const u8 *, const char *, u32, void *')
                assignments.append(f'    {name}[{index}] = (IffChunkDef){{ {text}, {fn} }};')
        elif declaration.startswith('RenderCommand '):
            anchor = symbols(mod)['GpAnchor'][0]
            if ref(anchor) != start:
                raise SystemExit(f'{mod}: render command table does not match GpAnchor')
            for index, address in enumerate(range(start, start + size, 8)):
                value = ref(address)
                flags_offset = address + 4 - model['base']
                flags, = struct.unpack_from('<I', model['payload'], flags_offset)
                # Command 0x1A writes to unused renderer scratch instead of drawing.
                draws = flags != 0 and (index, value) != (0x1A, 0x80025AC8)
                fn = callback_target(address, value, 'void', 'RenderReq *, const u32 *, u32') if draws else 'NULL'
                assignments.append(f'    {name}[{index}].draw = {fn};')
                scalar_fields.append(f'    {{ 0x{flags_offset:X}u, 4, &{name}[{index}].flags, DATA_IMPORT_BYTES }},')
        else:
            for index, address in enumerate(range(start, start + size, 4)):
                fn = callback(address, *CALLBACK_SIGNATURES[declaration.split()[0]])
                assignments.append(f'    {name}[{index}] = {fn};')
    return declarations, refs, assignments, scalar_fields


def emit(mod, model, objects, functions):
    cap = mod.capitalize()
    base = model['base']
    payload = model['payload']
    starts = [obj[0] for obj in objects]
    out = [f'/* Generated by tools/codegen/gen_objects.py {mod}. Do not edit. */',
           '#include <stddef.h>', '#include "data_layer.h"']
    out += ['#include "%s"' % header.removeprefix('include/') for header in model['heads']]
    aliases = [f'/* Generated by tools/codegen/gen_objects.py {mod}. Do not edit. */']
    offsets = {}
    native_names = {field[2] for field in native_tables(model)}
    fields = []
    out.append('')
    reset_bytes = 0
    import_bytes = 0
    for begin, end, symbol, members in objects:
        prefix = begin % 4
        if members:
            out.append('struct __attribute__((packed, aligned(4))) {')
            cursor = begin - prefix
            for start, size, name, declaration in members:
                if start < cursor:
                    raise SystemExit(f'{mod}: overlapping storage for {name}')
                if start > cursor:
                    out.append(f'    u8 pad_{cursor:08X}[{start - cursor}];')
                out.append(f'    {declaration.removeprefix("const ")};')
                offsets[name] = (symbol, start - begin + prefix)
                cursor = start + size
            out.append(f'}} {symbol};')
            for start, size, name, _ in members:
                out.append(f'_Static_assert(offsetof(__typeof__({symbol}), {name}) == {start - begin + prefix}'
                           f' && sizeof({symbol}.{name}) == {size}, "{name} layout");')
        else:
            out.append(f'u8 {symbol}[{end - begin + prefix}] __attribute__((aligned(4)));')
        # Preserve each member's initial value, including zero-initialized members of
        # a shared block. Combine adjacent byte runs with the same initialization.
        edges = {begin, end}
        edges.update(p for start, size, _, _ in members for p in (start, start + size))
        file_end = base + len(payload)
        if begin < file_end < end:
            edges.add(file_end)
        spans = []
        boundaries = sorted(edges)
        for start, stop in zip(boundaries, boundaries[1:]):
            is_zero = start >= file_end or not any(payload[start - base:stop - base])
            if spans and spans[-1][2] == is_zero:
                spans[-1] = spans[-1][0], stop, is_zero
            else:
                spans.append((start, stop, is_zero))
        for start, stop, is_zero in spans:
            offset = start - begin + prefix
            host = f'(u8 *)&{symbol}' + (f' + {offset}' if offset else '')
            if is_zero:
                fields.append(f'    {{ 0, {stop - start}, {host}, DATA_IMPORT_ZERO }},')
                reset_bytes += stop - start
            else:
                fields.append(f'    {{ 0x{start - base:X}u, {stop - start}, {host}, DATA_IMPORT_BYTES }},')
                import_bytes += stop - start
        out.append('')
    for line in model['aliases']:
        name, rhs = line.split(' = ', 1)
        name = name[1:]
        if name in offsets or name in native_names:
            continue
        if name in EXTERNAL:
            offsets[name] = EXTERNAL[name]
            continue
        if name in VIEWS:
            continue
        match = re.match(r'_Data\w+ \+ (0x[\dA-F]+);', rhs)
        if not match:
            aliases.append(line)
            continue
        address = model['lo'] + int(match[1], 16)
        obj = find_object(objects, starts, address)
        if not obj:
            raise SystemExit(f'{mod}: no backing object for {name} at 0x{address:X}')
        begin, _, symbol, _ = obj
        offsets[name] = symbol, address - begin + begin % 4
    for name, (symbol, offset) in sorted(offsets.items()):
        aliases.append(f'_{name} = _{symbol} + 0x{offset:X};')
    declarations, refs, assignments, scalar_fields = emit_native_tables(mod, model, objects, functions)
    if refs:
        out += [*declarations, '', 'static const DataImportRef References[] = {', *refs, '};', '']
    out += ['static const DataImportField Fields[] = {', *fields, *scalar_fields, '};', '',
            f'int Data_Import{cap}(const u8 *image, u32 length)', '{']
    validation = 'References, sizeof(References) / sizeof(References[0])' if refs else 'NULL, 0'
    call = f'Data_Import(image, length, Fields, sizeof(Fields) / sizeof(Fields[0]), {validation})'
    if assignments:
        out += [f'    if (!{call}) {{', '        return 0;', '    }', '', *assignments, '    return 1;']
    else:
        out.append(f'    return {call};')
    out.append('}')
    write(f'src/data/import_{mod}.c', out)
    write(f'src/data/objects_{mod}.ld', aliases)
    print(f'{mod}: {len(objects)} objects, {import_bytes} bytes loaded, {reset_bytes} bytes zeroed separately')


def emit_bindings(mod, models, objects, functions):
    model = models[mod]
    base = model['base']
    payload = model['payload']
    metadata = json.loads((ROOT / f'build/reloc/links_{mod}.json').read_text())
    starts = {name: [obj[0] for obj in items] for name, items in objects.items()}
    data_symbols = set()
    function_symbols = set()
    tables = {}

    def word(address):
        return struct.unpack_from('<I', payload, address - base)[0]

    def file_target(name, address, width):
        obj = find_object(objects[name], starts[name], address)
        if obj:
            begin, end, symbol, _ = obj
            if address + width <= end:
                return symbol, address - begin + begin % 4
        return None

    def data_target(address, scan):
        for name in dict.fromkeys((mod, 'main')):
            target = models[name]
            end = target['lo'] + target['size']
            if scan and name == 'main':
                end = min(end, 0x8008CC90)
            if target['lo'] <= address < end:
                for symbol, start, _, size in target['state']:
                    if start <= address < start + size:
                        return symbol, address - start
                return file_target(name, address, 1)
        return None

    def data_expr(target):
        symbol, offset = target
        data_symbols.add(symbol)
        return f'{symbol} + 0x{offset:X}' if offset else symbol

    def add(table, source, target, is_function=False):
        slot = file_target(mod, source, 4)
        if not slot or not target:
            return
        if is_function:
            function_symbols.add(target)
            expr = f'(const void *)&{target}'
        else:
            expr = data_expr(target)
        tables.setdefault(table, {})[source] = (data_expr(slot), word(source), expr)

    cap = mod.capitalize()
    ordinary = f'{cap}Bindings'
    tables[ordinary] = {}
    for source in sorted(set(metadata['funcs'])):
        value = word(source)
        target = functions[mod].get(value) or functions['main'].get(value)
        if target:
            add(ordinary, source, target, True)
        elif mod == 'ovl5':
            for resident in ('ovl1', 'ovl2'):
                table = f'{cap}{resident.capitalize()}Bindings'
                tables.setdefault(table, {})
                add(table, source, functions[resident].get(value), True)

    excluded = set(metadata['funcs'])
    for resident, sources in metadata['cross'].items():
        table = f'{cap}{resident.capitalize()}Bindings'
        tables[table] = {}
        for source in sorted(set(sources)):
            add(table, source, functions[resident].get(word(source)), True)
        excluded.update(sources)
    native_targets = [field for owner in dict.fromkeys((mod, 'main')) for field in native_tables(models[owner])]
    for source in sorted(set(metadata['data']) - excluded):
        value = word(source)
        for address, size, name, _ in native_targets:
            if address <= value < address + size:
                raise SystemExit(f'{mod}: reference at 0x{source:08X} into native table {name}')
        add(ordinary, source, data_target(value, False))
    excluded.update(tables[ordinary])
    for begin, end in model['regions']:
        for source in range(begin & ~3, min(end, base + len(payload)) - 3, 4):
            if source not in excluded:
                add(ordinary, source, data_target(word(source), True))
    if mod == 'ovl5':
        for resident in ('Ovl1', 'Ovl2'):
            tables.setdefault(f'Ovl5{resident}Bindings', {})

    out = [f'/* Generated by tools/codegen/gen_objects.py {mod}. Do not edit. */',
           '#include "data_layer.h"', '',
           *(f'extern u8 {symbol}[];' for symbol in sorted(data_symbols)), '',
           *(f'void {symbol}(void);' for symbol in sorted(function_symbols)), '']
    for name, entries in tables.items():
        if entries:
            out.extend([f'static const DataBinding {name}Entries[] = {{',
                        *(f'    {{ {slot}, 0x{old:08X}u, {target} }},'
                          for _, (slot, old, target) in sorted(entries.items())),
                        '};'])
        out.append(f'const DataBindingTable {name} = {{ {name}Entries, {len(entries)} }};'
                   if entries else f'const DataBindingTable {name} = {{ NULL, 0 }};')
        out.append('')
    write(f'src/data/bind_{mod}.c', out)


def main():
    models = {mod: load(mod) for mod in MODULES}
    objects = {mod: make_objects(model, mod) for mod, model in models.items()}
    functions = {mod: {address: name for name, (address, kind, _) in symbols(mod).items()
                       if kind == 'func'} for mod in MODULES}
    for mod in MODULES:
        emit(mod, models[mod], objects[mod], functions)
        emit_bindings(mod, models, objects, functions)


if __name__ == '__main__':
    main()
