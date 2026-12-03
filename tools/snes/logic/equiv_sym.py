"""equiv_sym.py -- the symbolic core shared by the two CPU models of tools/snes/logic/equiv.py: z3 helpers, the machine
state, the memory model (one array of the original's base RAM bytes; the native layout is translated into it), path
forking, and the arithmetic every 6502-family chip shares (binary and decimal adc/sbc, compare, shifts).
"""
import z3

MAX_STEPS = 6000            # instructions on one path
MAX_PATHS = 3000
LOOP_LIMIT = 64             # a backward branch with a symbolic condition taken more than this on one path


class Unproved(Exception):
    """The model cannot decide it: reason is specific (address, instruction)."""

    def __init__(self, reason, tag=""):
        Exception.__init__(self, reason)
        self.reason, self.tag = reason, tag


class IndexLeave(Unproved):
    def __init__(self, reason):
        Unproved.__init__(self, reason, "index")


class Differs(Exception):
    """A difference that needs no pairing: the converted code does something the conventions forbid on a reachable path."""

    def __init__(self, reason, where=""):
        Exception.__init__(self, reason)
        self.reason, self.where = reason, where


# ---- z3 helpers ---------------------------------------------------------------------------------------------------
def bv(n, w):
    return z3.BitVecVal(n & ((1 << w) - 1), w)


def simp(e):
    return z3.simplify(e)


def cv(e):
    """The integer value of a bit-vector expression if it is a constant after simplification, else None."""
    if z3.is_bv_value(e):
        return e.as_long()
    s = z3.simplify(e)
    return s.as_long() if z3.is_bv_value(s) else None


def bconst(e):
    """True / False if a Bool expression is constant after simplification, else None."""
    if z3.is_true(e):
        return True
    if z3.is_false(e):
        return False
    s = z3.simplify(e)
    if z3.is_true(s):
        return True
    if z3.is_false(s):
        return False
    return None


def bit(e, i):
    return z3.Extract(i, i, e) == 1


def b2bv(b, w=8):
    return z3.If(b, bv(1, w), bv(0, w))


_solver_calls = [0]


def sat(conds, timeout=30000):
    s = z3.Solver()
    s.set("timeout", timeout)
    for c in conds:
        s.add(c)
    _solver_calls[0] += 1
    r = s.check()
    if r == z3.unknown:
        raise Unproved("solver gave up (timeout)")
    return r == z3.sat


def model_of(conds, timeout=60000):
    s = z3.Solver()
    s.set("timeout", timeout)
    for c in conds:
        s.add(c)
    if s.check() == z3.sat:
        return s.model()
    return None


# ---- arithmetic ---------------------------------------------------------------------------------------------------
def adc_bin(a, m, c, w):
    """Binary add with carry: (result, N, V, Z, C)."""
    wide = z3.ZeroExt(1, a) + z3.ZeroExt(1, m) + z3.ZeroExt(1, b2bv(c, w))
    res = z3.Extract(w - 1, 0, wide)
    C = z3.Extract(w, w, wide) == 1
    V = bit((a ^ res) & (m ^ res), w - 1)
    return res, bit(res, w - 1), V, res == 0, C


def sbc_bin(a, m, c, w):
    return adc_bin(a, ~m, c, w)


def adc_dec(a, m, c, w):
    """Decimal add with carry on w/4 digits (the 65C02/65816 behaviour: N and Z from the final BCD result, V from the
    top digit's sum before its decimal adjust)."""
    nd = w // 4
    carry = b2bv(c, w)
    res = bv(0, w)
    inter = bv(0, w)
    for i in range(nd):
        ai = z3.Extract(4 * i + 3, 4 * i, a)
        mi = z3.Extract(4 * i + 3, 4 * i, m)
        d = z3.ZeroExt(1, ai) + z3.ZeroExt(1, mi) + z3.ZeroExt(1, z3.Extract(3, 0, carry))        # 5 bits, 0..19
        adj = z3.UGT(d, bv(9, 5))
        d2 = z3.If(adj, d + bv(6, 5), d)
        digit = z3.Extract(3, 0, d2)
        carry = b2bv(adj, w)
        shift = bv(4 * i, w)
        res = res | (z3.ZeroExt(w - 4, digit) << shift)
        topd = z3.Extract(3, 0, d) if i == nd - 1 else digit
        inter = inter | (z3.ZeroExt(w - 4, topd) << shift)
    C = z3.Extract(0, 0, carry) == 1
    V = bit((a ^ inter) & (m ^ inter), w - 1)
    return res, bit(res, w - 1), V, res == 0, C


def sbc_dec(a, m, c, w):
    """Decimal subtract with borrow (65C02/65816): N and Z from the BCD result; C and V from the binary subtraction."""
    nd = w // 4
    borrow = b2bv(z3.Not(c), 5)
    res = bv(0, w)
    for i in range(nd):
        ai = z3.ZeroExt(1, z3.Extract(4 * i + 3, 4 * i, a))
        mi = z3.ZeroExt(1, z3.Extract(4 * i + 3, 4 * i, m))
        d = ai - mi - borrow                              # 5 bits, negative when bit 4 set
        neg = bit(d, 4)
        d2 = z3.If(neg, d - bv(6, 5), d)
        digit = z3.Extract(3, 0, d2)
        borrow = b2bv(neg, 5)
        res = res | (z3.ZeroExt(w - 4, digit) << bv(4 * i, w))
    _, _, V, _, C = sbc_bin(a, m, c, w)
    return res, bit(res, w - 1), V, res == 0, C


def adc(a, m, c, w, dec):
    return adc_dec(a, m, c, w) if dec else adc_bin(a, m, c, w)


def sbc(a, m, c, w, dec):
    return sbc_dec(a, m, c, w) if dec else sbc_bin(a, m, c, w)


# ---- the machine state --------------------------------------------------------------------------------------------
def init_mem_sym(gen, key):
    return z3.BitVec(f"m{gen}_{key_str(key)}", 8)


def key_str(key):
    if isinstance(key, int):
        return f"{key:04X}"
    return "_".join(f"{x:X}" if isinstance(x, int) else str(x) for x in key)


class State:
    def __init__(self):
        self.pc = None
        self.r = {}
        self.f = {}
        self.D = False
        self.I = False
        self.M = True
        self.Xf = True
        self.stack = []
        self.mem = {}
        self.scr = {}
        self.gen = 0
        self.cond = []
        self.events = []
        self.ncall = 0
        self.steps = 0
        self.loops = {}
        self.assumed = []
        self.trace = []
        self.branches = []
        self.block = None
        self.DB = 1
        self.DP = 0x3000
        self.where = ""
        self.done = False

    def copy(self):
        s = State.__new__(State)
        s.__dict__.update(self.__dict__)
        s.r = dict(self.r)
        s.f = dict(self.f)
        s.stack = list(self.stack)
        s.mem = dict(self.mem)
        s.scr = dict(self.scr)
        s.cond = list(self.cond)
        s.events = list(self.events)
        s.loops = dict(self.loops)
        s.assumed = list(self.assumed)
        s.trace = list(self.trace)
        s.branches = list(self.branches)
        return s


class Event:
    """One observable: a call (callee, live-in registers and flags, memory) or the exit (live-out, memory)."""

    def __init__(self, kind, names, regs, flags, mem, gen, pc, extra=None):
        self.kind, self.names, self.regs, self.flags, self.mem, self.gen, self.pc = kind, names, regs, flags, mem, gen, pc
        self.extra = extra or {}


# ---- memory locations ---------------------------------------------------------------------------------------------
class Loc:
    """A resolved access: either concrete (keys: a list of ('ram', key) / ('scr', key) / ('rom', value) per byte) or
    symbolic (ea: BV32 expression; cands: [(n, [per byte entries])] for every concrete address n the access can hit)."""

    def __init__(self, entries=None, ea=None, cands=None):
        self.entries, self.ea, self.cands = entries, ea, cands


def read_entry(st, ent):
    kind, v = ent
    if kind == "rom":
        return bv(v, 8)
    if kind == "ram":
        got = st.mem.get(v)
        return got if got is not None else init_mem_sym(st.gen, v)
    if kind == "scr":
        got = st.scr.get(v)
        return got if got is not None else z3.BitVec(f"s{st.gen}_{key_str(v)}", 8)
    raise Unproved(f"unreadable location {ent}")


def write_entry(st, ent, val):
    kind, v = ent
    if kind == "ram":
        st.mem[v] = val
    elif kind == "scr":
        st.scr[v] = val
    else:
        raise Unproved("write to read-only data")


def read_bytes(st, loc, n):
    """The n bytes of a location as a list of BV8 (low address first)."""
    if loc.entries is not None:
        return [read_entry(st, e) for e in loc.entries]
    out = []
    for k in range(n):
        e = bv(0, 8)
        for (a, ents) in reversed(loc.cands):
            e = z3.If(loc.ea == bv(a, 32), read_entry(st, ents[k]), e)
        out.append(e)
    return out


def write_bytes(st, loc, vals):
    if loc.entries is not None:
        for ent, v in zip(loc.entries, vals):
            write_entry(st, ent, v)
        return
    for k, v in enumerate(vals):
        for (a, ents) in loc.cands:
            ent = ents[k]
            old = read_entry(st, ent)
            write_entry(st, ent, z3.If(loc.ea == bv(a, 32), v, old))


def concat_le(bs):
    """Little-endian byte list to one bit-vector."""
    e = bs[0]
    for b in bs[1:]:
        e = z3.Concat(b, e)
    return e


def split_le(v, n):
    return [z3.Extract(8 * i + 7, 8 * i, v) for i in range(n)]


def rom_array_cache():
    return {}


# ---- the machine base ---------------------------------------------------------------------------------------------
class Machine:
    """Common path exploration. A subclass implements step(st) (one instruction) and supplies `assume` (bool)."""

    assume = False

    def fork(self, st, cond, taken, fall, label=""):
        """A conditional transfer: continue at `taken` when cond holds, at `fall` otherwise; both when both are possible."""
        c = bconst(cond)
        if c is True:
            st.pc = taken
            return None
        if c is False:
            st.pc = fall
            return None
        t_ok = f_ok = True           # no solver call here: infeasible paths are settled by the routine's one query
        if t_ok and f_ok:
            a, b = st, st.copy()
            a.cond.append(cond)
            b.cond.append(z3.Not(cond))
            a.branches.append((st.pc, True))
            b.branches.append((st.pc, False))
            a.pc, b.pc = taken, fall
            backward = taken is not None and st.pc is not None and isinstance(taken, int) and taken <= st.pc
            if backward:
                n = a.loops.get(st.pc, 0) + 1
                a.loops[st.pc] = n
                if n > LOOP_LIMIT:
                    raise Unproved(f"loop with symbolic bound at {self.where_of(st.pc)}", "loop")
            return [a, b]
        if t_ok:
            st.cond.append(cond)
            st.pc = taken
            return None
        if f_ok:
            st.cond.append(z3.Not(cond))
            st.pc = fall
            return None
        st.done = True
        st.dead = True
        return "dead"

    def explore(self, st0):
        work = [st0]
        paths = []
        while work:
            st = work.pop()
            while True:
                st.steps += 1
                if st.steps > MAX_STEPS:
                    raise Unproved(f"more than {MAX_STEPS} instructions on one path (at {self.where_of(st.pc)})", "steps")
                r = self.step(st)
                if r is None:
                    if st.done:
                        paths.append(st)
                        break
                    continue
                if r == "dead":
                    break
                work.extend(r[1:])
                st = r[0]
                if st.done:
                    paths.append(st)
                    break
            if len(paths) + len(work) > MAX_PATHS:
                raise Unproved(f"more than {MAX_PATHS} paths", "paths")
        return paths

    # ---- shared pieces ----------------------------------------------------------------------------------------
    def index_check(self, st, ea, lo, hi, size, name):
        """The access ea..ea+size-1 stays inside [lo, hi)? If it can leave: Unproved (or assume it does not)."""
        inr = z3.And(z3.UGE(ea, bv(lo, 32)), z3.ULE(ea + bv(size - 1, 32), bv(hi - 1, 32)))
        c = bconst(inr)
        if c is True:
            return
        if c is False or True:
            if self.assume and c is None:
                st.cond.append(inr)
                st.assumed.append(f"{st.where}: index into {name} assumed inside [${lo:X},${hi:X})")
                return
            raise IndexLeave(f"index may leave {name} (${lo:X}-${hi - 1:X}) at {st.where}")
