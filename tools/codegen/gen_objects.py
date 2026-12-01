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
# address ranges whose address-like words are never read as pointers by the game code: they get no binding
UNUSED_WORDS = {
    'main': ((0x80061C1C, 0x80061C48),      # file call table of the BIOS (libcard)
             (0x80062744, 0x80062750),      # chunk handlers of the relocatable overlay loader
             (0x80065AD0, 0x80065DA8),      # libcd names
             (0x80067144, 0x80067DA8),      # SDK library tables
             (0x80069D40, 0x80069D58)),     # start-up memory clear table
    'ovl2': ((0x800D0B70, 0x800D0D78),      # script command names
             (0x800D1584, 0x800D15B8),      # cheat names
             (0x800D2418, 0x800D241C)),     # emitter numbers that only look like an address
    'ovl5': ((0x80010000, 0x80010014),),    # entry table of the overlay (the game calls the functions directly)
}
EXTERNAL = {'MapCellFlagsWords': ('OverlayLoadArea', 2)}
VIEWS = {'View3dSpinX': ('ovl5', 0x800159A8, 2), 'View3dSpinY': ('ovl5', 0x800159AA, 2)}
CALLBACK_SIGNATURES = {
    'FileSlotFn': ('int', 'FileSlot *'),
    'GameCmdFn': ('int', 'const ScriptCmd *, Fsm *'),
    'SoundCtlFn': ('int', 'int'),
    'EnemyStateFn': ('u32', 'u8 *'),
    'SubdivFn': ('u32', 'u8 *, u32 *, u32'),
}
NATIVE_TABLE_TYPES = {'ActorDef', 'AssetEntry', 'HudLine', 'LevelRec', 'Ovl1Grad', 'ComboRec', 'EnvParams', 'IffChunkDef', 'OverlayDesc', 'Ovl1Screen',
                      'Menu', 'MenuInput', 'MenuItem', 'ProjKind', 'SmokeDesc', 'PadScript', 'PauseEnt', 'RayCell', 'RenderCommand', 'ScriptFn', 'ScriptRec', *CALLBACK_SIGNATURES}
# record kind -> (file stride, scalar fields, pointer fields as (name, offset, callback signature, target record))
MENU_RECORDS = {
    'ProjKind': (40, (('flags', 0x0C, 2), ('dmg', 0x0E, 2), ('id', 0x10, 2), ('b12', 0x12, 1), ('dmgEnemy', 0x13, 1),
                      ('velX', 0x14, 2), ('velY', 0x16, 2), ('velZ', 0x18, 2), ('areaRadius', 0x1C, 2), ('effect', 0x1E, 2),
                      ('sound', 0x20, 2), ('launchSound', 0x22, 2), ('damageIndex', 0x24, 2)),
                 (('state', 0, ('int', 'FileSlot *'), None), ('nextState', 4, ('int', 'FileSlot *'), None),
                  ('fn', 8, ('u32', 'struct Particle *'), None))),
    'SmokeDesc': (8, (('count', 4, 1), ('interval', 5, 1), ('sound', 6, 2)),
                  (('fn', 0, ('u32', 'struct Particle *'), None),)),
    'MenuInput': (8, (('code', 0, 2), ('pad02', 2, 2)),
                  (('fn', 4, ('void', 'void *, void *'), None),)),
    'MenuItem': (28, (('flags', 0, 2), ('text2', 2, 2), ('text', 4, 2), ('unused06', 6, 2), ('arg', 0x14, 2),
                      ('value', 0x16, 2), ('frame', 0x18, 2), ('pad1A', 0x1A, 2)),
                 (('input', 8, None, ('MenuInput', 8)),
                  ('onEnter', 0x0C, ('void', 'struct MenuItem *, struct Menu *'), None),
                  ('onDraw', 0x10, ('void', 's16 *, s16 *, struct MenuItem *, struct Menu *'), None))),
    'Menu': (36, (('flags', 0, 2), ('pad02', 2, 2), ('count', 8, 2), ('cursor', 0x0A, 2), ('cursorPos', 0x14, 2),
                  ('min', 0x16, 2), ('max', 0x18, 2), ('defX', 0x1A, 2), ('defY', 0x1C, 2), ('fired', 0x1E, 2),
                  ('pageMode', 0x20, 2), ('action', 0x22, 2)),
             (('items', 4, None, ('MenuItem', 28)),
              ('onUpdate', 0x0C, ('void', 'struct Menu *'), None),
              ('onSelect', 0x10, ('void', 'struct Menu *'), None))),
}
NATIVE_STRING_POINTERS = {'CapeColourTables', 'DebugAssertTitle', 'DebugFatalTitle', 'DebugFileLineFormat', 'DebugMessageFormat',
                          'PadLayoutTable', 'CreditsLines', 'DebugMenuLabels', 'LoadMessageFormat', 'MessageFileNames', 'OptionConfirmText'}
SCRIPT_HANDLERS_WITH_SLOT = {
    'ClearActorFlag20', 'LandingPush', 'PlayerActionForward', 'PlayerInFrontOfObjectStep', 'PlayerLandingDecision',
    'PlayerWalkHandler', 'SetActorFlag20', 'StartPlayerAnim34', 'StartPlayerAnim34Back', 'TestDropCarriedObject',
    'ToggleActorFlag20',
}
SCRIPT_HANDLERS_WITH_SOURCE = {
    'BackwardsPush', 'FirePlayerSpecial', 'FirePlayerSpecialThunk', 'PassObjectPositionData',
    'TestGrabLedge', 'ThrowShotAtObject',
}
SCRIPT_HANDLERS_WITH_OBJECT = {'PushCarriedBackward', 'PushCarriedForward', 'TurnCarriedObject'}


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
        if is_native_table((address, size, name, declaration)):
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


def is_native_table(field):
    return (field[2] in ('ComboStepTables', 'LandAnimationList') or field[2] in NATIVE_STRING_POINTERS or
            field[3].split()[0] in NATIVE_TABLE_TYPES)


def native_tables(model):
    return [field for field in model['fields'] if is_native_table(field)]


def emit_native_tables(mod, model, objects, functions):
    """Validate the source words and assign ordinary C pointers to the table fields."""
    declarations = []
    aliases = {}
    refs = []
    assignments = []
    scalar_fields = []
    script_wrappers = {}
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

    def byte_target(value):
        if value == 0:
            return 'NULL'
        obj = find_object(objects, starts, value)
        if obj is None:
            raise SystemExit(f'{mod}: data reference 0x{value:08X} has no backing object')
        begin, _, symbol, _ = obj
        offset = value - begin + begin % 4
        return f'(const char *)&{symbol} + 0x{offset:X}'

    def table_target(value, record_type, record_size):
        for begin, length, symbol, declaration in native:
            if declaration.startswith(record_type + ' ') and begin <= value < begin + length:
                offset = value - begin
                if offset % record_size == 0:
                    return f'&{symbol}[{offset // record_size}]'
        raise SystemExit(f'{mod}: no {record_type} at 0x{value:08X}')

    def import_field(address, size, field):
        source = address - model['base']
        scalar_fields.append(f'    {{ 0x{source:X}u, {size}, &{field}, DATA_IMPORT_BYTES }},')

    def callback(address, result, params):
        value = ref(address)
        return callback_target(address, value, result, params)

    def callback_name(address, value):
        owner = resident.get(address, mod)
        name = functions[owner].get(value) or functions['main'].get(value)
        if name is None and mod == 'ovl5':
            # a handler of the resident overlay (all overlays are linked): usable when only one of them has a function there
            names = {functions[om][value] for om in ('ovl1', 'ovl2') if value in functions[om]}
            name = names.pop() if len(names) == 1 else None
        if name is None:
            raise SystemExit(f'{mod}: unknown callback 0x{value:08X} in table at 0x{address:08X}')
        return name

    def callback_alias(name, result, params):
        key = (name, result, params)
        alias = aliases.get(key)
        if alias is None:
            alias = f'ImportCallback_{len(aliases)}'
            aliases[key] = alias
            declarations.append(f'{result} {alias}({params}) PLAT_LABEL("{name}");')
        return alias

    def callback_target(address, value, result, params):
        return callback_alias(callback_name(address, value), result, params) if value else 'NULL'

    def script_callback(address):
        value = ref(address)
        if not value:
            return 'NULL'
        name = callback_name(address, value)
        if name in SCRIPT_HANDLERS_WITH_SLOT:
            return callback_alias(name, 'void', 'Actor *, Actor *, Fsm *')
        if name == 'RunHandlerTableEntry':
            params, args = 'void', ''
        elif name == 'UsePlayerSpare':
            params, args = 'Actor *, const s32 *', 'actor, (const s32 *)source'
        elif name in SCRIPT_HANDLERS_WITH_SOURCE:
            params, args = 'Actor *, Actor *', 'actor, source'
        elif name in SCRIPT_HANDLERS_WITH_OBJECT:
            params, args = 'Actor *, const void *', 'actor, source'
        else:
            params, args = 'Actor *', 'actor'
        fn = callback_alias(name, 'void', params)
        script_wrappers[name] = f'    {fn}({args});'
        return f'Import_{name}'

    for start, size, name, declaration in native:
        declarations.append(f'{declaration};')
        if name in NATIVE_STRING_POINTERS:
            for index, address in enumerate(range(start, start + size, 4)):
                target = f'{name}[{index}]' if '[' in declaration else name
                assignments.append(f'    {target} = {byte_target(ref(address))};')
        elif name == 'ComboStepTables':
            for index, address in enumerate(range(start, start + size, 4)):
                target = byte_target(ref(address))
                assignments.append(f'    {name}[{index}] = (const AnimStep *)({target});')
        elif name == 'LandAnimationList':
            target = byte_target(ref(start))
            assignments.append(f'    {name} = (const AnimStep *)({target});')
        elif declaration.startswith('ActorDef '):
            for index, address in enumerate(range(start, start + size, 0x60)):
                entry = f'{name}[{index}]'
                for field, offset, width in (
                    ('kind', 0, 2), ('baseFlags', 4, 2), ('fileName', 0x18, 4),
                    *((field, 0x1C + i, 1) for i, field in enumerate(
                        ('b1C', 'b1D', 'b1E', 'b1F', 'b20', 'b21', 'b22', 'b23'))),
                    ('boostTimer', 0x24, 2), ('b26', 0x26, 1), ('b27', 0x27, 1),
                    ('flagsA', 0x28, 4), ('flagsB', 0x2C, 4), ('activeMask', 0x30, 4), ('storedMask', 0x34, 4),
                    ('cnt38', 0x38, 0x16), ('cnt4E', 0x4E, 0x12),
                ):
                    import_field(address + offset, width, f'{entry}.{field}')
                script_base = ref(address + 8)
                script = ref(address + 12)
                if script != script_base + 32:
                    raise SystemExit(f'{mod}: unexpected starting script record at 0x{address:08X}')
                assignments.append(f"    {entry}.script = {table_target(script, 'ScriptRec', 32)};")
                assignments.append(f"    {entry}.padScript = {table_target(ref(address + 16), 'PadScript', 8)};")
                assignments.append(f"    {entry}.combos = {table_target(ref(address + 20), 'ComboRec', 12)};")
        elif declaration.startswith('ComboRec '):
            for index, address in enumerate(range(start, start + size, 12)):
                entry = f'{name}[{index}]'
                for field, offset, width in (('type', 0, 1), ('minB88', 1, 1), ('id', 2, 2),
                                             ('turnSpeed', 4, 2), ('len', 6, 1)):
                    import_field(address + offset, width, f'{entry}.{field}')
                target = byte_target(ref(address + 8))
                assignments.append(f'    {entry}.keys = (const u8 *)({target});')
        elif declaration.startswith(('MenuInput ', 'MenuItem ', 'Menu ', 'ProjKind ', 'SmokeDesc ')):
            stride, scalars, pointers = MENU_RECORDS[declaration.split()[0]]
            for index, address in enumerate(range(start, start + size, stride)):
                entry = f'{name}[{index}]' if '[' in declaration else name
                for field, offset, width in scalars:
                    import_field(address + offset, width, f'{entry}.{field}')
                for field, offset, signature, record in pointers:
                    if record:
                        value = ref(address + offset)
                        target = table_target(value, *record) if value else 'NULL'
                    else:
                        target = callback(address + offset, *signature)
                    assignments.append(f'    {entry}.{field} = {target};')
        elif declaration.startswith('HudLine '):
            for index, address in enumerate(range(start, start + size, 8)):
                entry = f'{name}[{index}]'
                import_field(address, 2, f'{entry}.text')
                import_field(address + 2, 2, f'{entry}.pad')
                assignments.append(f"    {entry}.rgb = (const u8 *)({byte_target(ref(address + 4))});")
        elif declaration.startswith('Ovl1Grad '):
            for index, address in enumerate(range(start, start + size, 20)):
                entry = f'{name}[{index}]'
                for field, offset, width in (('n', 0, 4), ('x', 12, 2), ('y', 14, 2), ('flag', 16, 2)):
                    import_field(address + offset, width, f'{entry}.{field}')
                assignments.append(f"    {entry}.keys = (const u8 *)({byte_target(ref(address + 4))});")
                assignments.append(f"    {entry}.dst = (u16 *)({byte_target(ref(address + 8))});")
        elif declaration.startswith('LevelRec '):
            texts = symbols('main')['TextStrings'][0]
            for index, address in enumerate(range(start, start + size, 8)):
                entry = f'{name}[{index}]'
                import_field(address, 2, f'{entry}.x')
                import_field(address + 2, 2, f'{entry}.z')
                value = ref(address + 4)
                if value == 0:
                    assignments.append(f'    {entry}.name = NULL;')
                    continue
                if not texts <= value < texts + 176 * 4 or (value - texts) % 4:
                    raise SystemExit(f'{mod}: level name outside TextStrings at 0x{address:08X}')
                assignments.append(f"    {entry}.name = &TextStrings[{(value - texts) // 4}];")
        elif declaration.startswith('PadScript '):
            for index, address in enumerate(range(start, start + size, 8)):
                entry = f'{name}[{index}]'
                import_field(address + 4, 2, f'{entry}.action')
                target = byte_target(ref(address))
                assignments.append(f'    {entry}.cmds = (const PadCmd *)({target});')
        elif declaration.startswith('ScriptRec '):
            scalar_fields.append(f'    {{ 0, sizeof({name}), {name}, DATA_IMPORT_ZERO }},')
            for index, address in enumerate(range(start, start + size, 32)):
                import_field(address, 20, f'{name}[{index}].cmd')
                for offset in (20, 24, 28):
                    if ref(address + offset):
                        raise SystemExit(f'{mod}: unexpected initial combo script state at 0x{address:08X}')
        elif declaration.startswith('ScriptFn '):
            for index, address in enumerate(range(start, start + size, 4)):
                assignments.append(f'    {name}[{index}] = {script_callback(address)};')
        elif declaration.startswith('Ovl1Screen '):
            for index, address in enumerate(range(start, start + size, 16)):
                for field, offset in (('id', 0), ('count', 8), ('spacing', 10), ('xbase', 12)):
                    source = address + offset - model['base']
                    scalar_fields.append(f'    {{ 0x{source:X}u, 2, &{name}[{index}].{field}, DATA_IMPORT_BYTES }},')
                items = byte_target(ref(address + 4))
                assignments.append(f'    {name}[{index}].items = (const u16 *)({items});')
        elif declaration.startswith('PauseEnt '):
            for index, address in enumerate(range(start, start + size, 28)):
                label = ref(address)
                for owner, values in ((mod, 'DebugMenuLabels'), ('main', 'TextStrings')):
                    base = symbols(owner)[values][0]
                    count = 50 if owner == mod else 176
                    if base <= label < base + count * 4 and (label - base) % 4 == 0:
                        break
                else:
                    raise SystemExit(f'{mod}: unexpected debug menu label at 0x{address:08X}')
                draw = callback(address + 4, 'void', 'const char *, int')
                init = callback(address + 8, 'int', 'int')
                for field, offset in (('cur', 12), ('prev', 16), ('min', 20), ('max', 24)):
                    source = address + offset - model['base']
                    scalar_fields.append(f'    {{ 0x{source:X}u, 4, &{name}[{index}].{field}, DATA_IMPORT_BYTES }},')
                assignments.append(f'    {name}[{index}].label = &{values}[{(label - base) // 4}];')
                assignments.append(f'    {name}[{index}].draw = {draw};')
                assignments.append(f'    {name}[{index}].init = {init};')
        elif declaration.startswith('AssetEntry '):
            for index, address in enumerate(range(start, start + size, 20)):
                text = byte_target(ref(address))
                if any(ref(address + offset) for offset in (4, 8, 12, 16)):
                    raise SystemExit(f'{mod}: unexpected initial asset state at 0x{address:08X}')
                assignments.append(f'    {name}[{index}] = (AssetEntry){{ .id = {text} }};')
        elif declaration.startswith('OverlayDesc '):
            assets = next(field for field in native if field[2] == 'AssetTable')
            for index, address in enumerate(range(start, start + size, 20)):
                load_address = ref(address)
                request = ref(address + 4)
                ref(address + 8)
                ref(address + 12)
                asset_offset = request - assets[0]
                if load_address or not 0 <= asset_offset < assets[1] or asset_offset % 20:
                    raise SystemExit(f'{mod}: unexpected overlay descriptor at 0x{address:08X}')
                source = address + 16 - model['base']
                scalar_fields.append(f'    {{ 0x{source:X}u, 2, &{name}[{index}].id, DATA_IMPORT_BYTES }},')
                assignments.append(f'    {name}[{index}].address = NULL;')
                assignments.append(f'    {name}[{index}].request = &AssetTable[{asset_offset // 20}];')
                assignments.append(f'    {name}[{index}].init = NULL;')
                assignments.append(f'    {name}[{index}].exit = NULL;')
        elif declaration.startswith('EnvParams '):
            for index, address in enumerate(range(start, start + size, 20)):
                for offset, field in enumerate(('unk00', 'f2', 'f4', 'f6', 'f8', 'fA', 'fC', 'unk0E')):
                    source = address - model['base'] + offset * 2
                    scalar_fields.append(f'    {{ 0x{source:X}u, 2, &{name}[{index}].{field}, DATA_IMPORT_BYTES }},')
                fn = callback(address + 16, 'int', 'int')
                assignments.append(f'    {name}[{index}].pitchFn = {fn};')
        elif declaration.startswith('IffChunkDef '):
            for index, address in enumerate(range(start, start + size, 8)):
                text = byte_target(ref(address))
                fn = callback(address + 4, 'int', 'const u8 *, const char *, u32, void *')
                assignments.append(f'    {name}[{index}] = (IffChunkDef){{ {text}, {fn} }};')
        elif declaration.startswith('RayCell '):
            # Only the cell index and the two coordinates have initial values on disc.
            scalar_fields.append(f'    {{ 0, sizeof({name}), {name}, DATA_IMPORT_ZERO }},')
            for index, address in enumerate(range(start, start + size, 0x28)):
                for field, offset, width in (('mapOffset', 0, 2), ('x', 4, 4), ('z', 8, 4)):
                    source = address - model['base'] + offset
                    scalar_fields.append(f'    {{ 0x{source:X}u, {width}, &{name}[{index}].{field}, DATA_IMPORT_BYTES }},')
                for offset in range(0x0C, 0x28, 4):
                    if ref(address + offset) != 0:
                        raise SystemExit(f'{mod}: unexpected initial ray cell state at 0x{address + offset:08X}')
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
    for name, call in script_wrappers.items():
        declarations += ['', f'static void Import_{name}(Actor *actor, Actor *source, Fsm *slot)', '{', call, '}']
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
    if declarations:
        out += [*declarations, '']
    if refs:
        out += ['static const DataImportRef References[] = {', *refs, '};', '']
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

    ray_cells = {address: name for address, _, name, decl in native_tables(models['main'])
                 if decl.startswith('RayCell ')}

    def data_target(address, scan):
        if address in ray_cells:
            return ray_cells[address], 0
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
        if symbol == 'TextStrings':
            if offset % 4:
                raise SystemExit(f'{mod}: unaligned reference into TextStrings')
            return f'&TextStrings[{offset // 4}]'
        return f'{symbol} + 0x{offset:X}' if offset else symbol

    def add(table, source, target, is_function=False):
        slot = file_target(mod, source, 4)
        if any(lo <= source < hi for lo, hi in UNUSED_WORDS.get(mod, ())):
            return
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
        if not file_target(mod, source, 4):
            continue
        value = word(source)
        for address, size, name, _ in native_targets:
            if address <= value < address + size and value not in ray_cells:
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
           *('extern const char *TextStrings[];' if symbol == 'TextStrings' else f'extern u8 {symbol}[];'
             for symbol in sorted(data_symbols)), '',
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
