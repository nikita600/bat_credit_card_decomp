#!/usr/bin/env python3
"""Symbolic equivalence check of an original MIPS function and its C reimplementation (z3).

Both machine-code bodies are executed symbolically (all registers, memory and the GTE are symbolic, every branch
forks a path). Two functions are reported as equivalent ("proved") when for every pair of paths that can be taken
by the same input
  - the sequence of calls is identical (target, argument registers, stack arguments, memory visible to the callee),
  - the memory written outside the own stack frame is identical,
  - the return value (masked to its type), callee-saved registers and sp are identical.
Calls are uninterpreted: the same arguments and memory give the same results (the same assumption as the stubs of
difftest.py). GTE commands are uninterpreted functions of the whole GTE register file.

Model limits (a "proved" is only as good as these; anything else is "unknown" and goes to the random difftest):
  - loops are unrolled a few times only (a function with a loop that does not finish -> unknown);
  - the own stack frame (offsets below sp0+16) is private: spill slots and saved registers are not compared, but a
    pointer to a local passed to a callee is (so it must be equal, which differs between frame layouts -> unknown);
  - jump tables, lwl/lwr/swl/swr, COP0, tail calls are unsupported -> unknown;
  - division: the divisor is assumed non-zero (the original traps, the C code does not), paths ending in `break`
    are dropped from both sides;
  - stores that may alias are compared in program order (reordered possibly-aliasing stores -> unknown);
  - the exact GTE register side effects (FIFOs, flags) are not modelled.
Usage (WSL, after `make reimpl`):  python3 tools/symeq.py [--orig-vs-orig] function ...
Needs: pip3 install z3-solver
"""
import os, sys, time
import z3
import z3.z3util
from z3 import BitVec, BitVecVal, Extract, Concat, ZeroExt, SignExt, If, Not, And, Or, LShR, UDiv, URem, ULT, UGE, ULE, UGT

MAXPATHS = 96
MAXSTEPS = 4000
BOUNDED = True            # loops are unrolled LOOPMAX times, longer runs are dropped (result 'bounded')
TOTAL = 60                # seconds per function in all
BUDGET = 10               # seconds of exploration per side
LOOPMAX = 4
HAVOC = 16                # bytes behind a pointer to a local that a callee may write (saved-register spill slots are skipped)
LPCMP = 4                 # only the first word behind such a pointer is compared: what lies behind it differs between frame layouts
LPSIZE = 16               # bytes behind a pointer to a local that a callee may write / read
TIMEOUT = 5000            # ms per solver query

M32 = 0xffffffff
GP = 0x80069D58           # the game's constant gp: gp-relative and absolute addressing must meet
V = lambda x: BitVecVal(x & M32, 32)
ZERO = V(0)


class Unsupported(Exception):
    pass


class St:
    __slots__ = ('prot', 'ldaddr', 'regs', 'pc', 'heap', 'epoch', 'priv', 'S', 'cond', 'events', 'visits', 'steps')

    def copy(self):
        n = St()
        n.ldaddr = dict(self.ldaddr)
        n.prot = set(self.prot)
        n.regs, n.pc, n.heap, n.epoch, n.priv, n.S = list(self.regs), self.pc, dict(self.heap), self.epoch, dict(self.priv), self.S
        n.cond, n.events, n.visits, n.steps = list(self.cond), list(self.events), dict(self.visits), self.steps
        return n


CALLER_SAVED = [1, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27]
SORT_M = z3.ArraySort(z3.BitVecSort(32), z3.BitVecSort(8))
SORT_S = z3.ArraySort(z3.BitVecSort(8), z3.BitVecSort(32))
_gte_fns = {}


def _gte_fn(cmd):
    if cmd not in _gte_fns:
        _gte_fns[cmd] = z3.Function('gte_%x' % cmd, SORT_S, SORT_S)
    return _gte_fns[cmd]


def conj(cs):
    return And(*cs) if len(cs) > 1 else cs[0] if cs else z3.BoolVal(True)


def sx16(x):
    x &= 0xffff
    return x - 0x10000 if x & 0x8000 else x


class Machine:
    """One side (side = 'o' or 'c') of the comparison."""

    def __init__(self, side, code, base, nargs_of, word_at=None):
        self.side, self.code, self.base, self.nargs_of, self.word_at = side, code, base, nargs_of, word_at
        self.n = 0
        self.pcache = {}
        self.saved_names = {'r%d_0' % r for r in (16, 17, 18, 19, 20, 21, 22, 23, 30, 31)}
        self.dropped = []
        self.bounded = False
        self.sp0 = BitVec('r29_0', 32)

    # ---- helpers ------------------------------------------------------------------------------------
    def fresh(self, bits=32):
        self.n += 1
        return BitVec('%s_junk%d' % (self.side, self.n), bits)

    def initial(self):
        s = St()
        s.regs = [ZERO] + [BitVec('r%d_0' % i, 32) for i in range(1, 32)] + [BitVec('hi_0', 32), BitVec('lo_0', 32)]
        s.regs[28] = V(GP)
        s.pc = self.base
        s.heap, s.epoch = {}, 0
        s.ldaddr = {}
        s.prot = set()
        s.priv = {}
        s.S = z3.Array('S0', z3.BitVecSort(8), z3.BitVecSort(32))
        s.cond, s.events, s.visits, s.steps = [], [], {}, 0
        return s

    def w(self, off):
        i = (off - self.base) // 4
        if off % 4 or i < 0 or i >= len(self.code) // 4:
            raise Unsupported('pc 0x%08X outside the function' % off)
        return int.from_bytes(self.code[4 * i:4 * i + 4], 'little')

    def private(self, addr):
        d = z3.simplify(addr - self.sp0)
        if z3.is_bv_value(d):
            v = d.as_long()
            v = v - (1 << 32) if v & 0x80000000 else v
            if -0x10000 < v < 16: return v
        return None

    def part(self, addr):
        """Memory partition of an address: constants (globals) and pointers built from different variables are assumed
        not to alias, so a reordering of such accesses is not a difference."""
        a = z3.simplify(addr)
        if z3.is_bv_value(a): return 'g'
        if a.get_id() not in self.pcache:
            names, seen, todo = set(), set(), [a]
            while todo:                                 # variables of the value, not of the conditions of merged states
                e = todo.pop()
                if e.get_id() in seen: continue
                seen.add(e.get_id())
                if z3.is_const(e) and not z3.is_bv_value(e): names.add(e.decl().name())
                elif z3.is_app(e):
                    ch = e.children()
                    todo.extend(ch[1:] if e.decl().kind() == z3.Z3_OP_ITE else ch)
            self.pcache[a.get_id()] = '+'.join(sorted(names))
        return self.pcache[a.get_id()]

    def load(self, s, addr, n):
        off = self.private(addr)
        key = self.part(addr) if off is None else None
        bs = []
        for i in range(n):
            if off is not None:
                b = s.priv.get(off + i)
                if b is None:
                    b = self.fresh(8); s.priv[off + i] = b
            else:
                b = z3.Select(arr(s.heap, s.epoch, key), addr + i)
            bs.append(b)
        return z3.simplify(Concat(*reversed(bs))) if n > 1 else bs[0]

    def store(self, s, addr, val, n):
        off = self.private(addr)
        key = self.part(addr) if off is None else None
        if off is not None and n == 4 and z3.is_const(val) and str(val) in self.saved_names:
            s.prot.update(range(off, off + 4))      # a spilled callee-saved register / ra: a callee does not write there
        for i in range(n):
            b = Extract(8 * i + 7, 8 * i, val)
            if off is not None: s.priv[off + i] = b
            else: s.heap[key] = z3.Store(arr(s.heap, s.epoch, key), addr + i, b)

    def setr(self, s, r, v):
        s.ldaddr.pop(r, None)
        if r: s.regs[r] = v

    def feasible(self, conds):
        sol = z3.Solver(); sol.set('timeout', TIMEOUT)
        sol.add(*conds)
        return sol.check() != z3.unsat

    # ---- straight-line instruction ------------------------------------------------------------------
    def simple(self, s, ins, pc):
        op, rs, rt, rd, sh, fn = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31, (ins >> 11) & 31, (ins >> 6) & 31, ins & 63
        imm = ins & 0xffff
        R = s.regs
        if op == 0:
            a, b = R[rs], R[rt]
            if fn == 0: v = b << sh
            elif fn == 2: v = LShR(b, sh)
            elif fn == 3: v = b >> sh
            elif fn == 4: v = b << (a & 31)
            elif fn == 6: v = LShR(b, a & 31)
            elif fn == 7: v = b >> (a & 31)
            elif fn == 0x10: v = R[32]
            elif fn == 0x12: v = R[33]
            elif fn == 0x11: s.regs[32] = R[rs]; return
            elif fn == 0x13: s.regs[33] = R[rs]; return
            elif fn in (0x18, 0x19):
                ext = SignExt if fn == 0x18 else ZeroExt
                p = ext(32, a) * ext(32, b)
                s.regs[32], s.regs[33] = Extract(63, 32, p), Extract(31, 0, p); return
            elif fn in (0x1a, 0x1b):
                s.cond.append(b != 0)               # divisor assumed non-zero
                if fn == 0x1a: s.regs[33], s.regs[32] = a / b, z3.SRem(a, b)
                else: s.regs[33], s.regs[32] = UDiv(a, b), URem(a, b)
                return
            elif fn in (0x20, 0x21): v = a + b
            elif fn in (0x22, 0x23): v = a - b
            elif fn == 0x24: v = a & b
            elif fn == 0x25: v = a | b
            elif fn == 0x26: v = a ^ b
            elif fn == 0x27: v = ~(a | b)
            elif fn == 0x2a: v = If(a < b, V(1), ZERO)
            elif fn == 0x2b: v = If(ULT(a, b), V(1), ZERO)
            else: raise Unsupported('special fn 0x%x at 0x%08X' % (fn, pc))
            self.setr(s, rd, z3.simplify(v)); return
        if op in (8, 9): self.setr(s, rt, z3.simplify(R[rs] + V(sx16(imm)))); return
        if op == 0xa: self.setr(s, rt, If(R[rs] < V(sx16(imm)), V(1), ZERO)); return
        if op == 0xb: self.setr(s, rt, If(ULT(R[rs], V(sx16(imm))), V(1), ZERO)); return
        if op == 0xc: self.setr(s, rt, R[rs] & V(imm)); return
        if op == 0xd: self.setr(s, rt, z3.simplify(R[rs] | V(imm))); return
        if op == 0xe: self.setr(s, rt, R[rs] ^ V(imm)); return
        if op == 0xf: self.setr(s, rt, V(imm << 16)); return
        if op in (0x20, 0x21, 0x23, 0x24, 0x25):
            addr = z3.simplify(R[rs] + V(sx16(imm)))
            n = {0x20: 1, 0x24: 1, 0x21: 2, 0x25: 2, 0x23: 4}[op]
            v = self.load(s, addr, n)
            if n < 4: v = (SignExt if op in (0x20, 0x21) else ZeroExt)(32 - 8 * n, v)
            self.setr(s, rt, z3.simplify(v))
            if n == 4: s.ldaddr[rt] = addr          # for jump tables
            return
        if op in (0x28, 0x29, 0x2b):
            addr = z3.simplify(R[rs] + V(sx16(imm)))
            self.store(s, addr, R[rt], {0x28: 1, 0x29: 2, 0x2b: 4}[op]); return
        if op == 0x12:                              # COP2 (GTE)
            if ins & (1 << 25):
                s.S = _gte_fn(ins & 0x1ffffff)(s.S); return
            sub = rs
            if sub == 0: self.setr(s, rt, z3.Select(s.S, z3.BitVecVal(rd, 8))); return
            if sub == 2: self.setr(s, rt, z3.Select(s.S, z3.BitVecVal(32 + rd, 8))); return
            if sub == 4: s.S = z3.Store(s.S, z3.BitVecVal(rd, 8), R[rt]); return
            if sub == 6: s.S = z3.Store(s.S, z3.BitVecVal(32 + rd, 8), R[rt]); return
            raise Unsupported('cop2 sub %d' % sub)
        if op == 0x32:                              # lwc2
            addr = z3.simplify(R[rs] + V(sx16(imm)))
            s.S = z3.Store(s.S, z3.BitVecVal(rt, 8), self.load(s, addr, 4)); return
        if op == 0x3a:                              # swc2
            addr = z3.simplify(R[rs] + V(sx16(imm)))
            self.store(s, addr, z3.Select(s.S, z3.BitVecVal(rt, 8)), 4); return
        raise Unsupported('opcode 0x%x at 0x%08X' % (op, pc))

    # ---- call event ---------------------------------------------------------------------------------
    def call(self, s, target):
        t = z3.simplify(target)
        n = self.nargs_of(t.as_long()) if z3.is_bv_value(t) else 4
        args = [s.regs[4 + i] for i in range(min(n, 4))]
        for i in range(4, n):
            args.append(self.load(s, z3.simplify(s.regs[29] + V(16 + 4 * (i - 4))), 4))
        k = len(s.events)
        lps = {}                                    # pointers to own locals: opaque tokens, the pointed-to bytes are compared
        for j, v in enumerate(args):
            off = self.private(v)
            if off is not None and off < 0:
                lps[j] = (off, [s.priv.get(off + i) for i in range(LPSIZE)])
                args[j] = BitVec('lp_%d_%d' % (k, j), 32)
        s.events.append(('call', t, args, (dict(s.heap), s.epoch), {j: c for j, (o_, c) in lps.items()}))
        s.heap, s.epoch = {}, k + 1
        s.S = z3.Array('Sc%d' % k, z3.BitVecSort(8), z3.BitVecSort(32))
        for lo_, hi_ in ((4, HAVOC), (0, 4)):          # the callee may have written the pointed-to locals
            for j, (off, _c) in lps.items():
                for i in range(lo_, hi_):
                    if off + i not in s.prot: s.priv[off + i] = BitVec('lpm_%d_%d_%d' % (k, j, i), 8)
        for r in CALLER_SAVED + [32, 33]: s.regs[r] = BitVec('clob%d_%d' % (k, r), 32)      # garbage after a call: the same on both sides
        s.regs[2], s.regs[3] = BitVec('ret%d_v0' % k, 32), BitVec('ret%d_v1' % k, 32)

    # ---- exploration --------------------------------------------------------------------------------
    def explore(self):
        """States wait in `pending` by pc; the lowest pc runs first, so the arms of an if/else meet again at the join
        and are merged into one state (values become If(path, a, b)) instead of doubling the number of paths."""
        pending, done = {}, []
        t_end = time.time() + BUDGET

        def push(s):
            pending.setdefault(s.pc, []).append(s)

        push(self.initial())
        while pending:
            if time.time() > t_end: raise Unsupported('exploration budget exceeded')
            pc = min(pending)
            group = self.merge_group(pending.pop(pc))
            if sum(len(v) for v in pending.values()) + len(group) + len(done) > MAXPATHS: raise Unsupported('too many paths')
            for s in group: self.step(s, push, done)
        return done

    def step(self, s, push, done):
        s.steps += 1
        if s.steps > MAXSTEPS: raise Unsupported('too many steps')
        pc = s.pc
        ins = self.w(pc)
        op, rs, rt, fn = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31, ins & 63
        R = s.regs
        if op == 0 and fn == 8:                          # jr
            if rs != 31:
                self.jump_table(s, pc, rs, push); return
            ra = R[31]
            self.slot(s, pc)
            done.append((s, ra)); return
        if op == 0 and fn == 9:                          # jalr
            t = R[rs]
            self.slot(s, pc)
            self.call(s, t); s.regs[31] = V(pc + 8); s.pc = pc + 8; push(s); return
        if op == 0 and fn == 0xd:                        # break: dropped (trap)
            self.dropped.append(conj(s.cond)); return
        if op == 3:                                      # jal
            t = V(((pc + 4) & 0xf0000000) | ((ins & 0x3ffffff) << 2))
            self.slot(s, pc)
            self.call(s, t); s.regs[31] = V(pc + 8); s.pc = pc + 8; push(s); return
        if op == 2:                                      # j
            tgt = ((pc + 4) & 0xf0000000) | ((ins & 0x3ffffff) << 2)
            self.slot(s, pc)
            if not self.base <= tgt < self.base + len(self.code):      # tail call: a call whose result is returned
                ra = s.regs[31]
                self.call(s, V(tgt)); s.regs[31] = ra
                done.append((s, ra)); return
            s.pc = tgt; push(s); return
        if op in (4, 5, 6, 7) or (op == 1 and rt in (0, 1)):
            a, b = R[rs], R[rt]
            if op == 4: cond = a == b
            elif op == 5: cond = a != b
            elif op == 6: cond = a <= 0
            elif op == 7: cond = a > 0
            else: cond = a < 0 if rt == 0 else a >= 0
            tgt = pc + 4 + 4 * sx16(ins)
            s.visits[pc] = s.visits.get(pc, 0) + (1 if tgt <= pc else 0)      # only backward branches count as loops
            if s.visits[pc] > LOOPMAX:
                if not BOUNDED: raise Unsupported('loop at 0x%08X' % pc)
                self.bounded = True                      # inputs that iterate more often are not covered
                self.dropped.append(conj(s.cond)); return
            self.slot(s, pc)
            c = z3.simplify(cond)
            if z3.is_true(c): s.pc = tgt; push(s); return
            if z3.is_false(c): s.pc = pc + 8; push(s); return
            t = s.copy(); t.pc = tgt; t.cond.append(c)
            s.cond.append(Not(c)); s.pc = pc + 8
            if self.feasible(t.cond): push(t)
            if self.feasible(s.cond): push(s)
            return
        if op == 1: raise Unsupported('regimm %d at 0x%08X' % (rt, pc))
        self.simple(s, ins, pc)
        s.pc = pc + 4
        push(s)

    # ---- merging of states that meet at the same pc ----------------------------------------------------
    def mergeable(self, a, b):
        if len(a.events) != len(b.events) or a.epoch != b.epoch: return False
        for ea, eb in zip(a.events, b.events):
            if len(ea[2]) != len(eb[2]) or set(ea[4]) != set(eb[4]): return False
        return True

    def merge_group(self, states):
        if len(states) < 2 or os.environ.get("SYMEQ_NOMERGE"): return states
        out = []
        for s in states:
            for i, o in enumerate(out):
                if self.mergeable(o, s):
                    out[i] = self.merge2(o, s); break
            else:
                out.append(s)
        return out

    def merge2(self, a, b):
        k = 0
        while k < len(a.cond) and k < len(b.cond) and a.cond[k].eq(b.cond[k]): k += 1
        ca, cb = conj(a.cond[k:]), conj(b.cond[k:])        # given the common prefix, exactly one of them holds
        ite = lambda x, y: x if x.eq(y) else If(ca, x, y)
        m = St()
        m.pc, m.epoch, m.steps = a.pc, a.epoch, max(a.steps, b.steps)
        m.prot = a.prot | b.prot
        m.cond = a.cond[:k] + [Or(ca, cb)]
        m.regs = [ite(x, y) for x, y in zip(a.regs, b.regs)]
        m.S = ite(a.S, b.S)
        m.ldaddr = {r: v for r, v in a.ldaddr.items() if r in b.ldaddr and v.eq(b.ldaddr[r])}
        m.visits = {p: max(a.visits.get(p, 0), b.visits.get(p, 0)) for p in set(a.visits) | set(b.visits)}
        m.heap = {}
        for key in set(a.heap) | set(b.heap):
            m.heap[key] = ite(arr(a.heap, a.epoch, key), arr(b.heap, b.epoch, key))
        m.priv = {}
        for off in set(a.priv) | set(b.priv):
            x, y = a.priv.get(off), b.priv.get(off)
            m.priv[off] = y if x is None else x if y is None else ite(x, y)
        m.events = []
        for ea, eb in zip(a.events, b.events):
            hk = set(ea[3][0]) | set(eb[3][0])
            heap = {key: ite(arr(ea[3][0], ea[3][1], key), arr(eb[3][0], eb[3][1], key)) for key in hk}
            lps = {}
            for j in ea[4]:
                lps[j] = [y if x is None else x if y is None else ite(x, y) for x, y in zip(ea[4][j], eb[4][j])]
            m.events.append(('call', ite(ea[1], eb[1]), [ite(x, y) for x, y in zip(ea[2], eb[2])], (heap, ea[3][1]), lps))
        return m

    def jump_table(self, s, pc, rs, push):
        """`jr rs` where rs was loaded from a table: every feasible table slot becomes a path (the table is read from the image)."""
        addr = s.ldaddr.get(rs)
        if addr is None or self.word_at is None: raise Unsupported('indirect jump at 0x%08X' % pc)
        self.slot(s, pc)
        sol = z3.Solver(); sol.set('timeout', TIMEOUT)
        sol.add(*s.cond)
        found = []
        while True:
            r = sol.check()
            if r == z3.unsat: break
            if r != z3.sat or len(found) >= 300: raise Unsupported('jump table too large or undecidable at 0x%08X' % pc)
            a = sol.model().eval(addr, model_completion=True).as_long()
            found.append(a)
            sol.add(addr != V(a))
            target = self.word_at(a)
            if target is None or not self.base <= target < self.base + len(self.code):
                raise Unsupported('jump table entry 0x%08X outside the function at 0x%08X' % (a, pc))
            t = s.copy(); t.cond.append(addr == V(a)); t.pc = target
            push(t)

    def slot(self, s, pc):
        ins = self.w(pc + 4)
        op, fn = ins >> 26, ins & 63
        if op in (1, 2, 3, 4, 5, 6, 7) or (op == 0 and fn in (8, 9, 0xd)):
            raise Unsupported('control instruction in a delay slot at 0x%08X' % pc)
        self.simple(s, ins, pc + 4)


def arr(heap, epoch, key):
    a = heap.get(key)
    return a if a is not None else z3.Array('M%d|%s' % (epoch, key), z3.BitVecSort(32), z3.BitVecSort(8))


def heap_ne(ha, hb):
    """Formula: the two memories (dict, epoch) differ."""
    out = [arr(ha[0], ha[1], k) != arr(hb[0], hb[1], k) for k in sorted(set(ha[0]) | set(hb[0]))]
    return Or(*out) if out else z3.BoolVal(False)


def _alarm(sig, frm):
    raise Unsupported('time limit')


def prove(name, orig, obase, new, nbase, ret_mask, void, nargs_of, verbose=False, word_at=None):
    import signal
    old = signal.signal(signal.SIGALRM, _alarm)
    signal.alarm(TOTAL)
    try:
        return _prove(name, orig, obase, new, nbase, ret_mask, void, nargs_of, verbose, word_at)
    except Unsupported as e:
        return 'unknown', str(e)
    finally:
        signal.alarm(0); signal.signal(signal.SIGALRM, old)


def _prove(name, orig, obase, new, nbase, ret_mask, void, nargs_of, verbose=False, word_at=None):
    """orig/new: bytes of the two functions (linked at obase / nbase). Returns ('proved', info) or ('unknown', reason)."""
    try:
        mo, mc = Machine('o', orig, obase, nargs_of, word_at), Machine('c', new, nbase, nargs_of, word_at)
        P, Q = mo.explore(), mc.explore()
    except Unsupported as e:
        return 'unknown', str(e)
    sp0 = mo.sp0

    def summary(s, ra, m):
        eqs = {}
        eqs['ra'] = ra == BitVec('r31_0', 32)
        for r in (16, 17, 18, 19, 20, 21, 22, 23, 28, 29, 30):
            eqs['r%d' % r] = s.regs[r] == (V(GP) if r == 28 else BitVec('r%d_0' % r, 32))
        return eqs

    def pc_(s): return And(*s.cond) if s.cond else z3.BoolVal(True)

    def solve(*fs):
        sol = z3.Solver(); sol.set('timeout', TIMEOUT)
        sol.add(*fs)
        return sol.check()

    # coverage: every input that takes a path of one side takes a path of the other (or a dropped trap path)
    drops = mo.dropped + mc.dropped
    for A, B in ((P, Q), (Q, P)):
        covers = [pc_(s) for s, _ in B] + drops
        for s, _ in A:
            r = solve(pc_(s), Not(Or(*covers)))
            if r != z3.unsat: return 'unknown', 'path coverage differs (%s)' % r
    pairs = 0
    for (a, ra) in P:
        for (b, rb) in Q:
            if solve(pc_(a), pc_(b)) == z3.unsat: continue
            pairs += 1
            if len(a.events) != len(b.events):
                return 'unknown', 'different number of calls (%d vs %d)' % (len(a.events), len(b.events))
            bad = {}
            for k, (ea, eb) in enumerate(zip(a.events, b.events)):
                if len(ea[2]) != len(eb[2]): return 'unknown', 'call %d argument count' % k
                bad['call%d.target' % k] = ea[1] != eb[1]
                for j, (x, y) in enumerate(zip(ea[2], eb[2])): bad['call%d.arg%d' % (k, j)] = x != y
                bad['call%d.mem' % k] = heap_ne(ea[3], eb[3])
                for j in set(ea[4]) & set(eb[4]):
                    for i, (x, y) in enumerate(zip(ea[4][j], eb[4][j])):
                        if x is None or y is None:
                            if i >= LPCMP: continue            # beyond the first word only bytes initialised on both sides are compared
                            if (x is None) != (y is None): bad['call%d.local%d+%d' % (k, j, i)] = z3.BoolVal(True)     # initialised on one side only
                            continue
                        if x is not None and y is not None: bad['call%d.local%d+%d' % (k, j, i)] = x != y
                if set(ea[4]) != set(eb[4]): return 'unknown', 'call %d: pointer to a local in different arguments' % k
            if not void: bad['ret'] = (a.regs[2] & V(ret_mask)) != (b.regs[2] & V(ret_mask))
            bad['mem'] = heap_ne((a.heap, a.epoch), (b.heap, b.epoch))
            for side, s, r in (('o', a, ra), ('c', b, rb)):
                for k, e in summary(s, r, None).items(): bad[side + '.' + k] = Not(e)
            r = solve(pc_(a), pc_(b), Or(*bad.values()))
            if r != z3.unsat:
                if verbose:
                    for k, f in bad.items():
                        if solve(pc_(a), pc_(b), f) != z3.unsat:
                            print('   differs: %s (%s)' % (k, r))
                            if k.startswith('call') and '.arg' in k:
                                ci, ai = int(k[4:k.index('.')]), int(k[k.index('.arg') + 4:])
                                print('      o: %s' % ' '.join(str(z3.simplify(a.events[ci][2][ai])).split())[:300])
                                print('      c: %s' % ' '.join(str(z3.simplify(b.events[ci][2][ai])).split())[:300])
                                break
                return 'unknown', 'not proved (%s)' % r
    if pairs == 0: return 'unknown', 'no path pair compared (all paths dropped)'
    return ('bounded' if mo.bounded or mc.bounded else 'proved'), '%d x %d paths, %d pairs' % (len(P), len(Q), pairs)


# ---- command line: prove functions of the reimplementation --------------------------------------------------
def main():
    import argparse, glob, json, time
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import difftest as D
    ap = argparse.ArgumentParser()
    ap.add_argument('functions', nargs='*')
    ap.add_argument('--orig-vs-orig', action='store_true', help='self test: compare the original with itself')
    ap.add_argument('-v', action='store_true')
    ap.add_argument('-m', '--module', default='main', help='main (default) or ovl1 ... ovl6')
    ap.add_argument('--mutate', type=int, default=0, help='mutation test: flip a bit in N instructions of each proved function, count survivors')
    a = ap.parse_args()
    mod = D.set_module(a.module)
    protos, syms = D.load_protos(), D.load_symbols()
    byname = {n: ad for ad, (n, sz) in syms.items()}
    orig = open(mod.orig, 'rb').read()
    main_orig = open('build/main.bin', 'rb').read()
    ovf_funcs = {}
    if os.path.exists(mod.out + '.ovf.json'): ovf_funcs = json.load(open(mod.out + '.ovf.json'))['funcs']
    names = a.functions or mod.func_bins()
    def word_at(a):                                  # code and rodata of the original images (jump tables)
        for img, hdr, base in ((orig, D.HDR, D.BASE), (main_orig, D.MAIN_HDR, D.MAIN_BASE)):
            o = (a & 0x1fffffff) + hdr - (base - D.RAM_BASE)
            if 0 <= o <= len(img) - 4 and a & 3 == 0: return int.from_bytes(img[o:o + 4], 'little')
        return None
    res = {}
    for n in names:
        if n not in byname:
            print('%-28s skipped (no symbol: stale %s/%s.bin)' % (n, mod.objdir, n)); continue
        addr = byname[n]
        fsize = max(syms[addr][1], 4)
        o = (addr & 0x1fffffff) + D.HDR - (D.BASE - D.RAM_BASE)
        code_o = orig[o:o + fsize]
        if a.orig_vs_orig: code_c, nbase = code_o, addr
        else:
            code_c = open('%s/%s.bin' % (mod.objdir, n), 'rb').read()
            nbase = ovf_funcs[n]['addr'] if n in ovf_funcs else addr
        proto = protos.get(n, ('int', []))

        def nargs_of(t):
            nm = syms.get(t, (None,))[0]
            return len(protos[nm][1]) if nm in protos else 4
        t0 = time.time()
        r, info = prove(n, code_o, addr, code_c, nbase, D.MASK.get(proto[0], 0xffffffff), proto[0] == 'void', nargs_of, a.v, word_at)
        res[r] = res.get(r, 0) + 1
        if a.mutate and r in ('proved', 'bounded'):
            import random
            rng = random.Random(n)
            idx = [i for i in range(len(code_c) // 4) if (int.from_bytes(code_c[4 * i:4 * i + 4], 'little') >> 26) not in (0, 2, 3) and int.from_bytes(code_c[4 * i:4 * i + 4], 'little')]
            rng.shuffle(idx)
            for i in idx[:a.mutate]:
                w = int.from_bytes(code_c[4 * i:4 * i + 4], 'little')
                bit = rng.choice([0, 1, 2, 3, 4, 5]) if (w >> 26) not in (4, 5, 6, 7, 1) else rng.choice([0, 1, 2])   # immediate bits, branch offsets
                m = bytearray(code_c); m[4 * i:4 * i + 4] = (w ^ (1 << bit)).to_bytes(4, 'little')
                r2, i2 = prove(n, code_o, addr, bytes(m), nbase, D.MASK.get(proto[0], 0xffffffff), proto[0] == 'void', nargs_of, False, word_at)
                if r2 in ('proved', 'bounded'):
                    print('   SURVIVOR %s insn %d (0x%08X -> 0x%08X)' % (n, i, w, w ^ (1 << bit)))
                    res['survivors'] = res.get('survivors', 0) + 1
                res['mutants'] = res.get('mutants', 0) + 1
        print('%-28s %-8s %s (%.1fs)' % (n, r, info, time.time() - t0), flush=True)
    print(res)


if __name__ == '__main__':
    main()
