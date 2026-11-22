"""difftest setups for src/reimpl/text_8004ED40.c (heap statistics, sub file loading, small timer functions).

Merged into SETUPS / STACK_ARGS by tools/difftest_cases/registry.py.
"""


def _ring(ctx, count=None):
    """Circular list of heap blocks that starts at the sentinel HeapSentinel."""
    rng = ctx.rng
    head = ctx.sym['HeapSentinel']
    n = rng.randrange(0, 8) if count is None else count
    blocks = [ctx.hscratch(0x20) for _ in range(n)]
    chain = [head] + blocks
    for i, b in enumerate(chain):
        nxt = chain[(i + 1) % len(chain)]
        ctx.w32(b, rng.choice([rng.getrandbits(20) & ~1, rng.getrandbits(8) & ~1, 0]) | rng.getrandbits(1))
        ctx.w16(b + 4, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
        ctx.w32(b + 8, nxt)
        ctx.w8(b + 0xC, rng.getrandbits(8))
    return head, blocks


def _outs(ctx):
    for i in range(4):
        ctx.args[i] = ctx.scratch(8)
        ctx.w32(ctx.args[i], ctx.rng.getrandbits(32))


def mem_stats(ctx):
    _ring(ctx)
    _outs(ctx)


def mem_stats_nostack(ctx):
    _ring(ctx)


def age_scan(ctx):
    _ring(ctx)
    ctx.args[0] = ctx.rng.choice([0, 1, 2, 3, 0x10000, 0x10002, ctx.rng.getrandbits(16), ctx.rng.getrandbits(32)])
    ctx.w16(ctx.sym['MemorySerial'], ctx.rng.getrandbits(16))
    ctx.w32(ctx.sym['HeapCursor'], ctx.rng.getrandbits(32))


def heap_init(ctx):
    rng = ctx.rng
    ctx.args[0] = ctx.hscratch(0x400)
    ctx.args[1] = rng.choice([0, 1, 11, 12, 13, 16, 17, 0x20, 0x41, 0x100, 0x1FF, 0x200, 0x7FFFFFFF * 0, rng.randrange(0, 0x300)])
    for sym in ('HeapSentinel', 'HeapCursor'):
        ctx.w32(ctx.sym[sym], rng.getrandbits(32))
    ctx.w16(ctx.sym['MemorySerial'], rng.getrandbits(16))


def block_sum(ctx):
    rng = ctx.rng
    b = ctx.scratch(0x20)
    ctx.w32(b, rng.choice([0, 1, 2, 3, 4, 5, 40, 41, 100, 0x201, rng.randrange(0, 0x400)]))
    ctx.w8(b + 0xC, rng.getrandbits(8))
    ctx.args[0] = b


def checksum(ctx):
    for i in range(6):
        ctx.w32(ctx.sym['HeapParams'] + 4 * i, ctx.rng.choice([0, 0xFFFFFFFF, 0x80000000, ctx.rng.getrandbits(32)]))


def _entry(ctx):
    rng = ctx.rng
    e = ctx.scratch(8)
    ctx.w16(e, rng.choice([0, 1, 2, 0x7FFF, 0xFFFF, 0x8000, rng.getrandbits(16)]))
    ctx.w16(e + 2, rng.choice([0, 1, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['FindSubFileEntry'] = lambda m: m.rng.choice([0, e, e])


def sub_size(ctx):
    _entry(ctx)
    ctx.args[0] = ctx.rng.getrandbits(32)
    ctx.args[1] = ctx.scratch(8)


def sub_load(ctx):
    rng = ctx.rng
    _entry(ctx)
    ctx.rets['StartAssetRead'] = lambda m: m.rng.choice([0, 1, 5, 0x10000])
    ctx.args[0] = rng.getrandbits(32)
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = ctx.scratch(8)
    ctx.args[3] = rng.choice([0, 0, 1, 7, 0x7FFF, 0xFFFF, rng.getrandbits(32)])
    ctx.w32(ctx.sym['SubFileRemaining'], rng.getrandbits(32))


def sub_drop(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['SubFileRemaining'], rng.choice([0, 5, 0x1000, rng.getrandbits(32)]))
    ctx.args[1] = rng.choice([0, 0, 1, 77, rng.getrandbits(32)])


def timer_cb(ctx):
    rng = ctx.rng
    ctx.w32(ctx.sym['SubFileReadTimeMax'], rng.choice([0, 100, 0xFFFFFFFF, rng.getrandbits(32)]))
    ctx.w32(ctx.sym['SubFileReadTime'], rng.getrandbits(32))
    ctx.rets['GetRCnt'] = lambda m: m.rng.choice([0, 100, 0x7FFFFFFF, 0x80000000, m.rng.getrandbits(32)])


def read_header(ctx):
    rng = ctx.rng
    ctx.rets['StartAssetRead'] = lambda m: m.rng.choice([0, 0, 1, 4])

    def busy(m):
        m.nbusy = getattr(m, 'nbusy', 0) + 1
        return 0 if m.nbusy > 3 else m.rng.choice([1, 0x10000, 0x10001])
    ctx.rets['LoadAssetFromCd'] = busy
    for i in range(4):
        ctx.args[i] = rng.getrandbits(32)


def merge_free(ctx):
    _ring(ctx, ctx.rng.randrange(0, 10))
    ctx.w32(ctx.sym['HeapCursor'], ctx.rng.getrandbits(32))


def _hash_entry(ctx, hit=True):
    """AssetEntry whose buffer holds the 0x100 slot sub file table; returns (entry, sub name)."""
    rng = ctx.rng
    sub = ctx.scratch(8)
    name = [rng.choice([0x41, 0x42, 0x30, 0xFF, 0]) for _ in range(4)]
    for i, b in enumerate(name):
        ctx.w8(sub + i, b)
    table = ctx.hscratch(0x800)
    for slot in range(0x100):
        ctx.w16(table + slot * 8, rng.getrandbits(16))
        ctx.w16(table + slot * 8 + 2, rng.getrandbits(16))
        for i in range(4):
            # mostly the right bytes so that partly matching names are probed too
            ctx.w8(table + slot * 8 + 4 + i, name[i] if rng.random() < 0.6 else rng.getrandbits(8))
    if hit:
        where = rng.randrange(0, 0x100)
        for i in range(4):
            ctx.w8(table + where * 8 + 4 + i, name[i])
    entry = ctx.scratch(0x14)
    ctx.w32(entry, rng.getrandbits(32))
    ctx.w32(entry + 4, rng.getrandbits(32))
    ctx.w32(entry + 8, table)
    ctx.w16(entry + 0x10, rng.choice([1, 1, 0, 2, 3, rng.getrandbits(16)]))
    ctx.rets['OpenMcdEntry'] = lambda m: m.rng.choice([0, 0, 1, 4])
    ctx.rets['HashSubFileName'] = lambda m: m.rng.choice(
        [0, 1, 0xFE, 0xFF, 0x100, 0x7FFF, 0xFFFF, m.rng.getrandbits(8), m.rng.getrandbits(8), m.rng.getrandbits(16) & 0xFF])
    return entry, sub


def sub_entry(ctx):
    entry, sub = _hash_entry(ctx, ctx.rng.random() < 0.7)
    ctx.args[0] = entry
    ctx.args[1] = sub


def sub_header(ctx):
    rng = ctx.rng
    entry = ctx.scratch(8)
    ctx.w16(entry, rng.choice([0, 1, 0x7FFF, 0xFFFF, rng.getrandbits(16)]))
    ctx.w16(entry + 2, rng.choice([0, 5, 0xFFFF, rng.getrandbits(16)]))
    ctx.rets['FindSubFileEntry'] = lambda m: m.rng.choice([0, entry, entry])
    ctx.rets['ReadAssetHeader'] = lambda m: m.rng.choice([0, 1, 4, 0x10000])
    ctx.rets['StartAssetRead'] = lambda m: m.rng.choice([0, 1, 4, 0x10000])
    key = ctx.scratch(0x14)
    name = ctx.scratch(0x10)  # `id` is really a pointer to the file name (printed with %s)
    for i in range(8):
        ctx.w8(name + i, rng.choice([0x41, 0x30, 0x5F, 0x2E]))
    ctx.w8(name + 8, 0)
    ctx.w32(key, name)
    ctx.args[0] = key
    ctx.args[1] = rng.getrandbits(32)
    sub = ctx.scratch(8)
    for i in range(4):
        ctx.w8(sub + i, rng.getrandbits(8))
    ctx.args[2] = sub
    ctx.w16(ctx.sym['AssetDebugFlags'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))


def _lz_stream(rng, ntokens):
    """A packed stream: flag groups of 8 tokens (literals and back references), ending with distance 0."""
    out = bytearray()
    produced = 0
    toks = []
    for _ in range(ntokens):
        if produced > 0 and rng.random() < 0.5:
            kind = rng.choice(['short', 'mid', 'long'])
            if kind == 'short':
                b = rng.randrange(0x60, 0x100)
                toks.append(('r', bytes([b])))
                produced += 2
            elif kind == 'mid':
                ln = rng.choice([0, 1, 2, 3, 4])   # >= 6 would read as a short reference (byte >= 0x60)
                dist = rng.randrange(1, min(produced, 0xFFF) + 1)
                toks.append(('r', bytes([(ln << 4) | (dist >> 8), dist & 0xFF])))
                produced += ln + 3
            else:
                dist = rng.randrange(1, min(produced, 0xFFF) + 1)
                ext = rng.choice([0, 1, 7, 200])
                toks.append(('r', bytes([(5 << 4) | (dist >> 8), dist & 0xFF, ext])))
                produced += ext + 8
        else:
            toks.append(('l', bytes([rng.getrandbits(8)])))
            produced += 1
    toks.append(('r', bytes([0, 0])))     # end marker: distance 0
    for g in range(0, len(toks), 8):
        group = toks[g:g + 8]
        flags = 0
        for i, (k, _) in enumerate(group):
            if k == 'r':
                flags |= 1 << i
        out.append(flags)
        for _, d in group:
            out += d
    return bytes(out)


def _lz_partial_head(rng, hdr):
    """A decodable stream that starts with the 4 bytes `hdr` ('L','Z',x,y): flags 'L' = 0x4C (literal, literal,
    match, match, literal, literal, match, literal), so hdr[2] is a literal and hdr[3] starts a match (length
    bits 5 = long match: the next two bytes are the distance and the extra length)."""
    toks_tail = [('r', bytes([rng.randrange(0x60, 0x100)])), ('l', bytes([rng.getrandbits(8)])),
                 ('l', bytes([rng.getrandbits(8)])), ('r', bytes([rng.randrange(0x60, 0x100)])),
                 ('l', bytes([rng.getrandbits(8)]))]
    head = bytes([0x4C, hdr[1], hdr[2], hdr[3], rng.getrandbits(8), rng.getrandbits(8)])
    out = bytearray(head)
    for _, d in toks_tail:
        out += d
    # then a normal packed stream (flag groups) that ends with the distance 0 marker
    out += _lz_stream(rng, rng.randrange(0, 20))
    return bytes(out)


def _put(ctx, addr, data):
    for i, b in enumerate(data):
        ctx.w8(addr + i, b)


def lz_unpack(ctx):
    rng = ctx.rng
    data = _lz_stream(rng, rng.randrange(0, 40))
    src = ctx.hscratch(len(data) + 16)
    # back references with large distances read before the start: keep every distance inside the output
    _put(ctx, src, data)
    dst = ctx.hscratch(0x4000)
    ctx.args[0] = src
    ctx.args[1] = dst


def _lz_with_head(ctx):
    rng = ctx.rng
    hdr = rng.choice([b'LZNP', b'LZNP', b'LZNQ', b'LZXP', b'LZNR'])
    if hdr == b'LZNP':
        body = hdr + bytes([rng.choice([0, 1, 0x80, 0xFF, rng.getrandbits(8)]) for _ in range(4)]) + _lz_stream(rng, rng.randrange(0, 40))
    else:
        body = _lz_partial_head(rng, hdr)
    src = ctx.hscratch(len(body) + 16)
    _put(ctx, src, body)
    return src


def lz_unpack_hdr(ctx):
    ctx.args[0] = _lz_with_head(ctx)
    ctx.args[1] = ctx.hscratch(0x4000)


def lz_size(ctx):
    ctx.args[0] = _lz_with_head(ctx)


def lz_size_raw(ctx):
    rng = ctx.rng
    data = _lz_stream(rng, rng.randrange(0, 40))
    src = ctx.hscratch(len(data) + 16)
    _put(ctx, src, data)
    ctx.args[0] = src


def asset_search(ctx):
    rng = ctx.rng
    key = ctx.scratch(0x14)
    name = ctx.scratch(0x10)
    for i in range(8):
        ctx.w8(name + i, rng.choice([0x41, 0x30, 0x5F, 0x2E]))
    ctx.w8(name + 8, 0)
    ctx.w32(key, name)
    ctx.w32(key + 4, rng.getrandbits(32))
    ctx.w32(key + 0xC, rng.getrandbits(32))
    ctx.w16(key + 0x10, rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.args[0] = key
    ctx.w16(ctx.sym['AssetDebugFlags'], rng.choice([0, 1, 2, 3, rng.getrandbits(16)]))
    ctx.rets['CdSearchFile'] = lambda m: m.rng.choice([0, 0, 1, 0x80100000])


def _heap(ctx):
    """A real heap: blocks laid out one after another in a region, circular list through the sentinel."""
    rng = ctx.rng
    head = ctx.sym['HeapSentinel']
    n = rng.randrange(1, 9)
    sizes = [rng.choice([0, 4, 8, 0x10, 0x18, 0x20, 0x30, 0x40, 0x80, 0x100, rng.randrange(0, 0x100) & ~3]) for _ in range(n)]
    region = ctx.hscratch(sum(s + 12 for s in sizes) + 0x400)
    addrs, off = [], 0
    for sz in sizes:
        addrs.append(region + off)
        off += sz + 12
    chain = [head] + addrs
    ctx.w32(head, 0)                      # the sentinel itself is never usable memory
    ctx.w16(head + 4, rng.getrandbits(16))
    ctx.w32(head + 8, addrs[0])
    for i, (a, sz) in enumerate(zip(addrs, sizes)):
        ctx.w32(a, sz | rng.choice([0, 1, 1]))
        ctx.w16(a + 4, rng.getrandbits(16))
        ctx.w32(a + 8, addrs[i + 1] if i + 1 < n else head)
    ctx.w32(ctx.sym['HeapCursor'], rng.choice([head] + addrs))
    ctx.w16(ctx.sym['MemorySerial'], rng.getrandbits(16))
    return sizes


def mem_alloc(ctx):
    rng = ctx.rng
    _heap(ctx)
    size = rng.choice([0, 1, 2, 3, 4, 5, 8, 0x10, 0x11, 0x20, 0x30, 0x40, 0x7F, 0x100, 0x1000, rng.randrange(0, 0x120), 0xFFFFFFFF, 0xFFFFFFFD])
    lo = rng.choice([0, 0, 1, 3, 4, 0x10])
    hi = rng.choice([0x1000, 0x1000, 0x100000, 0x40, 0xFFFFFFFF])
    ctx.w32(ctx.sym['MemoryMinSize'], lo)
    ctx.w32(ctx.sym['MemoryMaxSize'], hi)
    ctx.w32(ctx.sym['MemoryExcludedSize'], rng.choice([0, 0x20, 0x40, size & ~3, (size + 3) & ~3, rng.getrandbits(8) & ~3]))
    ctx.w16(ctx.sym['MemoryDebugFlags'], rng.choice([0, 8, 0x10, 0x18, 0x28, 0x38, 0x20, rng.getrandbits(16)]))
    ctx.args[0] = size


def heap_dump(ctx):
    rng = ctx.rng
    _ring(ctx)
    ctx.w16(ctx.sym['MemoryDebugFlags'], rng.choice([0, 0x10, 0x10, 0x30, rng.getrandbits(16)]))


def load_mdt(ctx):
    rng = ctx.rng
    entry = ctx.scratch(0x14)
    for i in range(5):
        ctx.w32(entry + 4 * i, rng.getrandbits(32))
    ctx.args[0] = entry
    ctx.args[1] = rng.getrandbits(32)
    ctx.args[2] = rng.choice([0, 1, 7, 0x7FFF, 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.args[3] = rng.choice([0, 1, 7, 0x20, 0xFFFFFFFF, rng.getrandbits(32)])
    ctx.w32(ctx.sym['CdLoadState'], rng.choice([4, 4, 4, 0, 3, rng.getrandbits(32)]))
    for sym in ('CdLoadDest', 'CdLoadSectors', 'CdLoadSector', 'CdLoadEntry'):
        ctx.w32(ctx.sym[sym], rng.getrandbits(32))
    ctx.rets['SearchAssetOnCd'] = lambda m: m.rng.choice([0, 1, 1, 0x10000, 0x10001])
    ctx.rets['CdPosToInt'] = lambda m: m.rng.choice([0, 1, 0x1000, 0xFFFFFFFF, m.rng.getrandbits(32)])


def cd_load(ctx):
    rng = ctx.rng
    w = ctx.w8
    ctx.w32(ctx.sym['CdLoadState'], rng.choice([0, 1, 2, 3, 4, 4, 5, rng.getrandbits(32)]))
    w(ctx.sym['CdRetryCounter'], rng.choice([0, 1, 4, 5, 6, 7, 8, 9, 0xFF, rng.getrandbits(8)]))
    w(ctx.sym['CdSyncResult'], rng.choice([2, 2, 5, 5, 1, 0, rng.getrandbits(8)]))
    ctx.w32(ctx.sym['CdLoadSectors'], rng.getrandbits(32))
    ctx.w32(ctx.sym['CdLoadDest'], rng.getrandbits(32))
    for i in range(4):
        w(ctx.sym['CdLoadPos'] + i, rng.getrandbits(8))
    ctx.w16(ctx.sym['AssetTraceFlags2'], rng.choice([0, 0, 1, 0x80, 0xFF, rng.getrandbits(16)]))
    ctx.w16(ctx.sym['AssetDebugFlags'], rng.choice([0, 1, 3, rng.getrandbits(16)]))
    ctx.rets['GetRandomNumber'] = lambda m: m.rng.choice([0, 1, 0x80, 0xFF, 0x100, 0x1FF, m.rng.getrandbits(32)])
    ctx.rets['CdControl'] = lambda m: m.rng.choice([0, 1, 1])
    ctx.rets['CdRead'] = lambda m: m.rng.choice([0, 1, 1, 0xFFFFFFFF])
    ctx.rets['CdReadSync'] = lambda m: m.rng.choice([0, 0, 0, 1, 0xFFFFFFFF, 5])


SETUPS = {
    'MergeFreeBlocks': merge_free,
    'GetMemoryStats': mem_stats,
    'ShowMemoryInfo': mem_stats_nostack,
    'PrintMemoryStats': mem_stats_nostack,
    'FreeAgedBlocks': age_scan,
    'InitMemoryHeap': heap_init,
    'GetBlockSize': block_sum,
    'GetRandomNumber': checksum,
    'GetSubFileSize': sub_size,
    'LoadSubFilePart': sub_load,
    'AdvanceLoadTimer': sub_drop,
    'DrawSyncFrameCallback': timer_cb,
    'ReadAssetHeader': read_header,
    'FindSubFileEntry': sub_entry,
    'LoadSubFile': sub_header,
    'DecompressData': lz_unpack,
    'UnpackData': lz_unpack_hdr,
    'GetDecompressedSize': lz_size_raw,
    'GetUnpackedSize': lz_size,
    'SearchAssetOnCd': asset_search,
    'AllocMemory': mem_alloc,
    'LoadAssetFromCd': cd_load,
    'DumpHeap': heap_dump,
    'StartAssetRead': load_mdt,
    'LoadWholeSubFile': sub_header,
}

STACK_ARGS = {}
