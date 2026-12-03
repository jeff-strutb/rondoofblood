"""equiv_cpu.py -- the two instruction models of tools/snes/logic/equiv.py, over the symbolic state of equiv_sym.

Both sides are executed from their bytes. The memory every access reaches is translated to one key space: the
original's base RAM by its offset from $2000 (an int), the original's outside RAM as ('x', bank, address), and memory
that exists only on the SNES (engine scratch) as ('n', native address), which is never compared. Read-only data comes
back as constants. A pointer the converted side reads from a pointer table is given the ORIGINAL's value (the address
the original's table holds), and every dereference on the converted side translates such a value back through the
file's @disc tables, so both sides carry the same number for the same pointer.

Transfers out of the routine being checked are events, identified by the ORIGINAL logical address they reach.
"""
import z3

import equiv_sym as S
from equiv_sym import Unproved, bv, cv, bconst, bit, b2bv, adc, sbc, concat_le, split_le

NZ = lambda v, w: (bit(v, w - 1), v == 0)


# ================================================================================================================
# shared helpers
# ================================================================================================================
def set_nz(st, v, w):
    st.f["N"], st.f["Z"] = NZ(v, w)


READS = lambda ident: frozenset("AXYNVZC")      # set by the driver: what a callee reads for its own work


def fresh_after_call(st, side, tag, pre_r=None, pre_f=None):
    """The registers and flags after a call: for each register or flag k, the same uninterpreted function of what the
    callee reads and of k itself (which it may pass through), applied on each side to that side's values before the
    call. A value that differs before the call therefore differs after it only where it can reach the result."""
    g = st.gen
    reads = READS(tag)
    pre_r = pre_r or {}
    pre_f = pre_f or {}
    def args(k):
        ks = sorted(set(reads) | {k})
        out = []
        for x in ks:
            if x in "AXY":
                out.append(pre_r.get(x, bv(0, 8)))
            else:
                out.append(z3.If(pre_f.get(x, z3.BoolVal(False)), bv(1, 8), bv(0, 8)))
        return out
    for k in "AXY":
        a = args(k)
        fn = z3.Function(f"c{g}_{k}_" + "".join(sorted(set(reads) | {k})), *([z3.BitVecSort(8)] * len(a)), z3.BitVecSort(8))
        st.r[k] = fn(*a)
    for k in "NVZC":
        a = args(k)
        fn = z3.Function(f"c{g}_{k}_" + "".join(sorted(set(reads) | {k})), *([z3.BitVecSort(8)] * len(a)), z3.BoolSort())
        st.f[k] = fn(*a)
    if side == "conv":
        st.r["B"] = z3.BitVec(f"c{g}_B_conv", 8)
        st.M, st.Xf = True, True


# ================================================================================================================
# the original: HuC6280
# ================================================================================================================
class Orig(S.Machine):
    """Executes one routine of the verified disassembly. `blk` is its block (equiv_orig.Block); `conv` gives the
    file's @disc tables for read-only data outside the block."""

    def __init__(self, ix, blk, entry, conv, assume=False):
        self.ix, self.b, self.entry, self.conv, self.assume = ix, blk, entry, conv, assume
        self.lo, self.hi = blk.run, blk.end

    def where_of(self, pc):
        return f"original ${pc:04X}" if isinstance(pc, int) else str(pc)

    # ---- memory -------------------------------------------------------------------------------------------
    def rom_byte(self, a):
        """A read-only byte at logical address a, or None: this routine's block, a table of the file, or the
        original's loaded memory of the bank the routine runs in."""
        if self.lo <= a < self.hi:
            from equiv_orig import image
            return image()[self.b.disc + (a - self.b.run)]
        t = self.conv.table_at_logical(a)
        if t is not None:
            return self.conv.disc_byte(t, a)
        return self.loaded_byte(a)

    def loaded_byte(self, a):
        if a < 0x4000 or self.b.bank is None:
            return None
        if not hasattr(self, "_img"):
            import gamegen
            spec = self.conv.tables[0].spec if self.conv.tables else ("stage", 0, 0)
            try:
                self._img = gamegen.image(spec)
            except Exception:
                self._img = None
        if self._img is None:
            return None
        bank = self.b.bank + ((a >> 13) - (self.b.run >> 13))
        try:
            return self._img.bank[bank][a & 0x1FFF]
        except Exception:
            return None

    def rom_extent(self, a):
        if self.lo <= a < self.hi:
            return self.lo, self.hi, "this routine's bytes"
        t = self.conv.table_at_logical(a)
        if t is not None:
            return t.addr, t.addr + t.n, t.name
        return None

    def ent(self, a):
        """The entry of one byte at a concrete logical address."""
        a &= 0xFFFF
        if 0x2000 <= a < 0x4000:
            return ("ram", a - 0x2000)
        if a < 0x2000:
            raise Unproved(f"hardware access at ${a:04X}", "hw")
        x = self.conv.xram_orig(a)
        if x is not None and self.b.bank is not None and x[1][0] == self.b.bank + ((a >> 13) - (self.b.run >> 13)):
            return ("ram", ("x",) + x[1])
        v = self.rom_byte(a)
        if v is None:
            raise Unproved(f"read of ${a:04X}: no table of the file covers it", "data")
        return ("rom", v)

    def loc(self, st, base, idx, size, wrap16=True):
        """Location of `size` bytes at base + idx (idx a BV16 expression or None)."""
        if idx is None or cv(idx) is not None:
            a = base + (cv(idx) if idx is not None else 0)
            return S.Loc(entries=[self.ent(a + k) for k in range(size)])
        # symbolic index: the region of the base decides
        if 0x2000 <= base < 0x4000:
            r = self.conv.orig_region(base - 0x2000)
            if r is None:
                raise Unproved(f"indexed access at ${base:04X} outside any mapped array", "index")
            lo, hi = r[0] + 0x2000, r[1] + 0x2000
            name = r[2]
            ext = self.conv.extend_of(name)
            hi = max(hi, lo + ext) if ext else hi
        else:
            lo, hi, name = base, base + 256 + size - 1, f"data at ${base:04X}"
            ea = z3.ZeroExt(16, idx) + bv(base, 32)
            cands = [(n, [self.ent(n + k) for k in range(size)]) for n in range(lo, hi - size + 1)]
            return S.Loc(ea=ea, cands=cands)
        ea = z3.ZeroExt(16, idx) + bv(base, 32)
        self.index_check(st, ea, lo, hi, size, name)
        cands = [(n, [self.ent(n + k) for k in range(size)]) for n in range(lo, hi - size + 1)]
        return S.Loc(ea=ea, cands=cands)

    def zp_ptr(self, st, zp):
        lo = S.read_entry(st, ("ram", zp & 0xFF))
        hi = S.read_entry(st, ("ram", (zp + 1) & 0xFF))
        return z3.Concat(hi, lo)

    def ind_loc(self, st, ptr, y, size):
        """(zp),y / (zp): ptr a BV16 expression."""
        p = cv(ptr)
        if p is not None:
            return self.loc(st, p, y, size)
        raise Unproved(f"read through a pointer that is not a constant at {st.where}", "ptr")

    def operand_loc(self, st, ins, size=1):
        m, o = ins.mode, ins.ops
        X = lambda: z3.ZeroExt(8, st.r["X"])
        Y = lambda: z3.ZeroExt(8, st.r["Y"])
        if m == "zp":
            return self.loc(st, 0x2000 + o[0], None, size)
        if m == "zpx":
            ea = (cv(st.r["X"]))
            if ea is not None:
                return self.loc(st, 0x2000 + ((o[0] + ea) & 0xFF), None, size)
            return self.loc(st, 0x2000 + o[0], X(), size)
        if m == "zpy":
            ea = cv(st.r["Y"])
            if ea is not None:
                return self.loc(st, 0x2000 + ((o[0] + ea) & 0xFF), None, size)
            return self.loc(st, 0x2000 + o[0], Y(), size)
        if m == "abs":
            return self.loc(st, o[0], None, size)
        if m == "abx":
            return self.loc(st, o[0], X(), size)
        if m == "aby":
            return self.loc(st, o[0], Y(), size)
        if m == "izp":
            return self.ind_loc(st, self.zp_ptr(st, o[0]), None, size)
        if m == "izy":
            return self.ind_loc(st, self.zp_ptr(st, o[0]), Y(), size)
        if m == "izx":
            x = cv(st.r["X"])
            if x is None:
                raise Unproved(f"(zp,x) with a symbolic X at {st.where}", "ptr")
            return self.ind_loc(st, self.zp_ptr(st, (o[0] + x) & 0xFF), None, size)
        raise Unproved(f"mode {m} at {st.where}")

    def rd(self, st, ins):
        if ins.mode == "imm":
            return bv(ins.ops[0], 8)
        return S.read_bytes(st, self.operand_loc(st, ins), 1)[0]

    def wr(self, st, ins, v):
        S.write_bytes(st, self.operand_loc(st, ins), [v])

    # ---- one instruction -------------------------------------------------------------------------------------
    def step(self, st):
        pc = st.pc
        b = getattr(st, "blk", None) or self.b
        if pc not in b.ins:
            # leaving the block: a routine's start is a tail transfer (an event); any other address is the middle of
            # another block's code (a shared tail such as CLC/RTS), followed in place
            cands = self.ix.resolve(b, pc)
            if not cands:
                raise Unproved(f"transfer to ${pc:04X}: no code of the disassembly there", "data")
            nb = min(cands, key=lambda e: abs(e[0].disc - self.b.disc))[0]
            if nb.run == pc:
                return self.event_tail(st, pc)
            st.blk = nb
            b = nb
        ins = b.ins[pc]
        st.where = f"original ${pc:04X} {b.lines.get(pc, '')}"
        st.trace.append(pc)
        n, m = ins.name, ins.mode
        nxt = pc + ins.len
        st.pc = nxt
        r, f = st.r, st.f
        dec = st.D
        if n is None:
            raise Unproved(f"undecodable byte at ${pc:04X}", "unsupported")
        if n == "lda":
            r["A"] = self.rd(st, ins); set_nz(st, r["A"], 8)
        elif n == "ldx":
            r["X"] = self.rd(st, ins); set_nz(st, r["X"], 8)
        elif n == "ldy":
            r["Y"] = self.rd(st, ins); set_nz(st, r["Y"], 8)
        elif n == "sta":
            self.wr(st, ins, r["A"])
        elif n == "stx":
            self.wr(st, ins, r["X"])
        elif n == "sty":
            self.wr(st, ins, r["Y"])
        elif n == "stz":
            self.wr(st, ins, bv(0, 8))
        elif n in ("adc", "sbc"):
            v = self.rd(st, ins)
            res, N, V, Z, C = (adc if n == "adc" else sbc)(r["A"], v, f["C"], 8, dec)
            r["A"] = res; f["N"], f["V"], f["Z"], f["C"] = N, V, Z, C
        elif n in ("and", "ora", "eor"):
            v = self.rd(st, ins)
            r["A"] = r["A"] & v if n == "and" else (r["A"] | v if n == "ora" else r["A"] ^ v)
            set_nz(st, r["A"], 8)
        elif n in ("cmp", "cpx", "cpy"):
            reg = {"cmp": "A", "cpx": "X", "cpy": "Y"}[n]
            v = self.rd(st, ins)
            d = r[reg] - v
            f["N"], f["Z"], f["C"] = bit(d, 7), d == 0, z3.UGE(r[reg], v)
        elif n == "bit":
            v = self.rd(st, ins)
            f["Z"] = (r["A"] & v) == 0
            if m != "imm":
                f["N"], f["V"] = bit(v, 7), bit(v, 6)
        elif n in ("asl", "lsr", "rol", "ror"):
            if m == "acc":
                v = r["A"]
            else:
                loc = self.operand_loc(st, ins); v = S.read_bytes(st, loc, 1)[0]
            if n == "asl":
                c, res = bit(v, 7), v << 1
            elif n == "lsr":
                c, res = bit(v, 0), z3.LShR(v, 1)
            elif n == "rol":
                c, res = bit(v, 7), (v << 1) | b2bv(f["C"])
            else:
                c, res = bit(v, 0), z3.LShR(v, 1) | (b2bv(f["C"]) << 7)
            f["C"] = c; set_nz(st, res, 8)
            if m == "acc":
                r["A"] = res
            else:
                S.write_bytes(st, loc, [res])
        elif n in ("inc", "dec"):
            d = bv(1, 8) if n == "inc" else bv(0xFF, 8)
            if m == "acc":
                r["A"] = r["A"] + d; set_nz(st, r["A"], 8)
            else:
                loc = self.operand_loc(st, ins); v = S.read_bytes(st, loc, 1)[0] + d
                S.write_bytes(st, loc, [v]); set_nz(st, v, 8)
        elif n in ("inx", "dex", "iny", "dey"):
            reg = n[2].upper()
            r[reg] = r[reg] + (bv(1, 8) if n[0] == "i" else bv(0xFF, 8)); set_nz(st, r[reg], 8)
        elif n in ("tax", "tay", "txa", "tya"):
            src, dst = n[1].upper(), n[2].upper()
            r[dst] = r[src]; set_nz(st, r[dst], 8)
        elif n in ("pha", "phx", "phy"):
            st.stack.append(r[n[2].upper()])
        elif n in ("pla", "plx", "ply"):
            v = self.pull(st)
            r[n[2].upper()] = v; set_nz(st, v, 8)
        elif n == "php":
            st.stack.append(("P", dict(f), st.D))
        elif n == "plp":
            v = st.stack.pop() if st.stack else None
            if not (isinstance(v, tuple) and v[0] == "P"):
                raise Unproved(f"plp of a value not pushed by php at {st.where}", "stack")
            st.f, st.D = dict(v[1]), v[2]
        elif n in ("clc", "sec"):
            f["C"] = z3.BoolVal(n == "sec")
        elif n == "clv":
            f["V"] = z3.BoolVal(False)
        elif n in ("cld", "sed"):
            st.D = (n == "sed")
        elif n in ("cli", "sei", "nop"):
            pass
        elif n == "cla":
            r["A"] = bv(0, 8)
        elif n == "clx":
            r["X"] = bv(0, 8)
        elif n == "cly":
            r["Y"] = bv(0, 8)
        elif n == "sxy":
            r["X"], r["Y"] = r["Y"], r["X"]
        elif n == "sax":
            r["A"], r["X"] = r["X"], r["A"]
        elif n == "say":
            r["A"], r["Y"] = r["Y"], r["A"]
        elif n in ("tsb", "trb"):
            loc = self.operand_loc(st, ins); v = S.read_bytes(st, loc, 1)[0]
            f["Z"] = (r["A"] & v) == 0
            f["N"], f["V"] = bit(v, 7), bit(v, 6)
            S.write_bytes(st, loc, [v | r["A"] if n == "tsb" else v & ~r["A"]])
        elif n == "tst":
            imm = bv(ins.ops[0], 8)
            sub = huc_sub(ins)
            v = S.read_bytes(st, self.operand_loc(st, sub), 1)[0]
            f["Z"] = (imm & v) == 0
            f["N"], f["V"] = bit(v, 7), bit(v, 6)
        elif n.startswith(("rmb", "smb")):
            k = int(n[3]); loc = self.loc(st, 0x2000 + ins.ops[0], None, 1); v = S.read_bytes(st, loc, 1)[0]
            S.write_bytes(st, loc, [v | bv(1 << k, 8) if n[0] == "s" else v & bv(~(1 << k), 8)])
        elif n.startswith(("bbr", "bbs")):
            k = int(n[3]); v = S.read_bytes(st, self.loc(st, 0x2000 + ins.ops[0], None, 1), 1)[0]
            c = bit(v, k) if n[2] == "s" else z3.Not(bit(v, k))
            return self.branch(st, c, ins.target, nxt)
        elif n in ("bpl", "bmi", "bvc", "bvs", "bcc", "bcs", "bne", "beq"):
            c = {"bpl": z3.Not(f["N"]), "bmi": f["N"], "bvc": z3.Not(f["V"]), "bvs": f["V"],
                 "bcc": z3.Not(f["C"]), "bcs": f["C"], "bne": z3.Not(f["Z"]), "beq": f["Z"]}[n]
            return self.branch(st, c, ins.target, nxt)
        elif n == "bra":
            st.pc = ins.target
        elif n in ("jsr", "bsr"):
            tgt = ins.target
            if b.run <= tgt < b.end and tgt != self.entry:
                st.stack.append(("RET", nxt))
                st.pc = tgt
            else:
                self.event_call(st, tgt)
                st.pc = nxt
        elif n == "jmp":
            if m == "abs":
                if b.run <= ins.ops[0] < b.end and ins.ops[0] != self.entry:
                    st.pc = ins.ops[0]
                else:
                    st.pc = ins.ops[0]          # the next step decides: a routine's start is an event, a shared tail is followed
            elif m in ("iax", "ind"):
                return self.indirect(st, ins)
        elif n == "rts":
            if st.stack:
                v = st.stack.pop()
                if isinstance(v, tuple) and v[0] == "RET":
                    st.pc = v[1]
                    return None
                # an RTS to a pushed address (the dispatch idiom): pull the low byte that is under it
                if st.stack:
                    hi = v
                    lo = st.stack.pop()
                    if isinstance(hi, tuple) or isinstance(lo, tuple):
                        raise Unproved(f"rts to a mixed stack at {st.where}", "stack")
                    a = cv(z3.Concat(hi, lo))
                    if a is None:
                        raise Unproved(f"rts to a computed address at {st.where}", "stack")
                    return self.event_tail(st, (a + 1) & 0xFFFF)
                raise Unproved(f"rts with one byte on the stack at {st.where}", "stack")
            self.exit(st)
        else:
            raise Unproved(f"instruction {n} at ${pc:04X}", "unsupported")
        return None

    def pull(self, st):
        if not st.stack:
            raise Unproved(f"pull below the routine's frame at {st.where}", "stack")
        v = st.stack.pop()
        if isinstance(v, tuple):
            raise Unproved(f"pull of a return address or flags at {st.where}", "stack")
        return v

    def branch(self, st, c, taken, fall):
        st.pc = None
        res = self.fork(st, c, taken, fall)
        return res

    def indirect(self, st, ins):
        """JMP (abs,X) / (abs): one event per table entry the index can select."""
        if ins.mode == "ind":
            loc = self.loc(st, ins.ops[0], None, 2)
            a = cv(concat_le(S.read_bytes(st, loc, 2)))
            if a is None:
                raise Unproved(f"jmp through a pointer that is not a constant at {st.where}", "ptr")
            return self.event_tail(st, a)
        base = ins.ops[0]
        x = cv(st.r["X"])
        if x is not None:
            a = cv(concat_le(S.read_bytes(st, self.loc(st, base + x, None, 2), 2)))
            return self.event_tail(st, a)
        ex = self.rom_extent(base)
        if ex is None:
            raise Unproved(f"jump table at ${base:04X} not covered", "data")
        lo, hi, _ = ex
        outs = []
        for k in range(0, min(256, hi - base - 1), 1):
            c = st.r["X"] == bv(k, 8)
            s2 = st.copy(); s2.cond.append(c)
            a = self.rom_byte(base + k) | (self.rom_byte(base + k + 1) << 8)
            self.event_tail(s2, a)
            outs.append(s2)
        if not outs:
            st.done = True; st.dead = True
            return "dead"
        return outs

    # ---- events -------------------------------------------------------------------------------------------
    def event_call(self, st, tgt):
        pre_r, pre_f = dict(st.r), dict(st.f)
        st.events.append(("call", tgt & 0xFFFF, pre_r, pre_f, dict(st.mem), st.where, st.gen))
        st.gen += 1
        st.mem = {}
        fresh_after_call(st, "orig", tgt & 0xFFFF, pre_r, pre_f)

    def event_tail(self, st, tgt):
        self.event_call(st, tgt)
        self.exit(st, tail=True)
        return None

    def exit(self, st, tail=False):
        if st.stack and not tail:
            raise Unproved(f"rts with {len(st.stack)} value(s) still pushed at {st.where}", "stack")
        st.events.append(("exit", None, dict(st.r), dict(st.f), dict(st.mem), st.where, st.gen))
        st.done = True


def huc_sub(ins):
    """The memory operand of a TST as an ordinary instruction."""
    class I:
        pass
    i = I()
    i.ops = (ins.ops[1],)
    i.mode = {"tzp": "zp", "tzx": "zpx", "tab": "abs", "tax": "abx"}[ins.mode]
    return i


# ================================================================================================================
# the converted side: 65816
# ================================================================================================================
_ALU = {0x00: "ora", 0x20: "and", 0x40: "eor", 0x60: "adc", 0x80: "sta", 0xA0: "lda", 0xC0: "cmp", 0xE0: "sbc"}
OP65 = {}
for b, nme in _ALU.items():
    OP65.update({b + 0x01: (nme, "dpxi"), b + 0x03: (nme, "sr"), b + 0x05: (nme, "dp"), b + 0x07: (nme, "dpil"),
                 b + 0x09: (nme, "immM"), b + 0x0D: (nme, "abs"), b + 0x0F: (nme, "long"), b + 0x11: (nme, "dpiy"),
                 b + 0x12: (nme, "dpi"), b + 0x13: (nme, "sriy"), b + 0x15: (nme, "dpx"), b + 0x17: (nme, "dpily"),
                 b + 0x19: (nme, "absy"), b + 0x1D: (nme, "absx"), b + 0x1F: (nme, "longx")})
del OP65[0x89]                                      # sta #imm does not exist: $89 is bit #imm
for code, nme, mode in [
    (0x00, "brk", "imm8"), (0x02, "cop", "imm8"), (0x04, "tsb", "dp"), (0x06, "asl", "dp"), (0x08, "php", "imp"),
    (0x0A, "asl", "acc"), (0x0B, "phd", "imp"), (0x0C, "tsb", "abs"), (0x0E, "asl", "abs"), (0x10, "bpl", "rel"),
    (0x14, "trb", "dp"), (0x16, "asl", "dpx"), (0x18, "clc", "imp"), (0x1A, "inc", "acc"), (0x1B, "tcs", "imp"),
    (0x1C, "trb", "abs"), (0x1E, "asl", "absx"), (0x20, "jsr", "abs"), (0x22, "jsl", "long"), (0x24, "bit", "dp"),
    (0x26, "rol", "dp"), (0x28, "plp", "imp"), (0x2A, "rol", "acc"), (0x2B, "pld", "imp"), (0x2C, "bit", "abs"),
    (0x2E, "rol", "abs"), (0x30, "bmi", "rel"), (0x34, "bit", "dpx"), (0x36, "rol", "dpx"), (0x38, "sec", "imp"),
    (0x3A, "dec", "acc"), (0x3B, "tsc", "imp"), (0x3C, "bit", "absx"), (0x3E, "rol", "absx"), (0x40, "rti", "imp"),
    (0x42, "wdm", "imm8"), (0x44, "mvp", "blk"), (0x46, "lsr", "dp"), (0x48, "pha", "imp"), (0x4A, "lsr", "acc"),
    (0x4B, "phk", "imp"), (0x4C, "jmp", "abs"), (0x4E, "lsr", "abs"), (0x50, "bvc", "rel"), (0x54, "mvn", "blk"),
    (0x56, "lsr", "dpx"), (0x58, "cli", "imp"), (0x5A, "phy", "imp"), (0x5B, "tcd", "imp"), (0x5C, "jml", "long"),
    (0x5E, "lsr", "absx"), (0x60, "rts", "imp"), (0x62, "per", "rell"), (0x64, "stz", "dp"), (0x66, "ror", "dp"),
    (0x68, "pla", "imp"), (0x6A, "ror", "acc"), (0x6B, "rtl", "imp"), (0x6C, "jmp", "ind"), (0x6E, "ror", "abs"),
    (0x70, "bvs", "rel"), (0x74, "stz", "dpx"), (0x76, "ror", "dpx"), (0x78, "sei", "imp"), (0x7A, "ply", "imp"),
    (0x7B, "tdc", "imp"), (0x7C, "jmp", "absxi"), (0x7E, "ror", "absx"), (0x80, "bra", "rel"), (0x82, "brl", "rell"),
    (0x84, "sty", "dp"), (0x86, "stx", "dp"), (0x88, "dey", "imp"), (0x89, "bit", "immM"), (0x8A, "txa", "imp"),
    (0x8B, "phb", "imp"), (0x8C, "sty", "abs"), (0x8E, "stx", "abs"), (0x90, "bcc", "rel"), (0x94, "sty", "dpx"),
    (0x96, "stx", "dpy"), (0x98, "tya", "imp"), (0x9A, "txs", "imp"), (0x9B, "txy", "imp"), (0x9C, "stz", "abs"),
    (0x9E, "stz", "absx"), (0xA0, "ldy", "immX"), (0xA2, "ldx", "immX"), (0xA4, "ldy", "dp"), (0xA6, "ldx", "dp"),
    (0xA8, "tay", "imp"), (0xAA, "tax", "imp"), (0xAB, "plb", "imp"), (0xAC, "ldy", "abs"), (0xAE, "ldx", "abs"),
    (0xB0, "bcs", "rel"), (0xB4, "ldy", "dpx"), (0xB6, "ldx", "dpy"), (0xB8, "clv", "imp"), (0xBA, "tsx", "imp"),
    (0xBB, "tyx", "imp"), (0xBC, "ldy", "absx"), (0xBE, "ldx", "absy"), (0xC0, "cpy", "immX"), (0xC2, "rep", "imm8"),
    (0xC4, "cpy", "dp"), (0xC6, "dec", "dp"), (0xC8, "iny", "imp"), (0xCA, "dex", "imp"), (0xCB, "wai", "imp"),
    (0xCC, "cpy", "abs"), (0xCE, "dec", "abs"), (0xD0, "bne", "rel"), (0xD4, "pei", "dp"), (0xD6, "dec", "dpx"),
    (0xD8, "cld", "imp"), (0xDA, "phx", "imp"), (0xDB, "stp", "imp"), (0xDC, "jml", "absil"), (0xDE, "dec", "absx"),
    (0xE0, "cpx", "immX"), (0xE2, "sep", "imm8"), (0xE4, "cpx", "dp"), (0xE6, "inc", "dp"), (0xE8, "inx", "imp"),
    (0xEA, "nop", "imp"), (0xEB, "xba", "imp"), (0xEC, "cpx", "abs"), (0xEE, "inc", "abs"), (0xF0, "beq", "rel"),
    (0xF4, "pea", "abs"), (0xF6, "inc", "dpx"), (0xF8, "sed", "imp"), (0xFA, "plx", "imp"), (0xFB, "xce", "imp"),
    (0xFC, "jsr", "absxi"), (0xFE, "inc", "absx")]:
    OP65[code] = (nme, mode)
LEN = {"imp": 0, "acc": 0, "imm8": 1, "dp": 1, "dpx": 1, "dpy": 1, "dpi": 1, "dpil": 1, "dpxi": 1, "dpiy": 1, "dpily": 1,
       "sr": 1, "sriy": 1, "rel": 1, "abs": 2, "absx": 2, "absy": 2, "ind": 2, "absxi": 2, "absil": 2, "rell": 2,
       "blk": 2, "long": 3, "longx": 3}


class Conv(S.Machine):
    """Executes one converted routine from the linked bytes of its file (equiv_conv.Conv)."""

    def __init__(self, cv_, label, end, orig_addr_of, assume=False):
        self.c = cv_
        self.start = cv_.labels[label]
        self.end = end
        self.starts = set(cv_.labels[r["label"]] for r in cv_.routines if r["kind"] == "original" and r["label"] in cv_.labels)
        self.orig_addr_of = orig_addr_of        # name -> original logical address, or None
        self.assume = assume

    def where_of(self, pc):
        return self.c.src_line(pc) if isinstance(pc, int) else str(pc)

    # ---- memory: native -> keys ----------------------------------------------------------------------------
    def ent_native(self, n):
        """Entry of one byte at a 24-bit native address."""
        bank, a = n >> 16, n & 0xFFFF
        if bank in (0x40, 0x41, 0x42, 0x43):
            if bank == 0x40 and 0x0000 <= a < 0x2000:
                return self.ent_native(0x6000 + a)        # the SA-1's $6000 window shows block 0
            x = self.c.xram_at(n)
            if x is not None:
                return ("ram", ("x", x[1], x[2]))
            return ("scr", ("n", n))
        if bank < 0x40 or 0x80 <= bank < 0xC0:
            if 0x3000 <= a < 0x3800 or 0x6000 <= a < 0x8000:
                r = self.c.native_region(a)
                if r is None:
                    return ("scr", ("n", a))
                lo, hi, name, kind, o1, o2 = r
                if kind == "byte":
                    return ("ram", o1 + (a - lo))
                if kind == "word":
                    k, odd = divmod(a - lo, 2)
                    return ("ram", (o2 if odd else o1) + k)
                return ("scr", ("n", a))
            if a >= 0x8000:
                v = self.c.rom_byte((0x01 << 16) | a) if bank in (0x00, 0x01, 0x80, 0x81) or True else None
                if v is None:
                    raise Unproved(f"read of ${n:06X} outside the file", "data")
                return ("rom", v)
            if 0x2100 <= a < 0x2400 or 0x4200 <= a < 0x4400 or 0x2200 <= a < 0x2400:
                raise Unproved(f"SNES hardware access at ${a:04X}", "hw")
            return ("scr", ("n", a))
        raise Unproved(f"access to bank ${bank:02X}", "data")

    def native_extent(self, n):
        bank, a = n >> 16, n & 0xFFFF
        if a >= 0x8000:
            lo, hi, name = self.c.data_extent((0x01 << 16) | a)
            return (bank << 16) | (lo & 0xFFFF), (bank << 16) | (hi & 0xFFFF), name
        r = self.c.native_region(a)
        if r is None:
            return None
        ext = self.c.extend_of(r[2])
        hi = r[1] + (2 * ext if r[3] == "word" and ext else ext) if ext else r[1]
        return (bank << 16) | r[0], (bank << 16) | max(r[1], hi), r[2]

    def loc(self, st, n, idx, size, read=True):
        """`size` bytes at native n (+ idx, a BV expression of 16 or 24 bits, or None)."""
        if idx is None or cv(idx) is not None:
            base = n + (cv(idx) if idx is not None else 0)
            ents = []
            for k in range(size):
                e = self.ent_native(base + k)
                ents.append(self.pointer_view(base + k, e) if read else e)
            return S.Loc(entries=ents)
        if (n & 0xFFFF) >= 0x8000 and read:
            ea = z3.ZeroExt(32 - idx.size(), idx) + bv(n, 32)
            span = 256 if idx.size() <= 8 or bconst(z3.ULT(idx, bv(256, idx.size()))) else 512
            cands = [(a, [self.pointer_view(a + k, self.ent_native(a + k)) for k in range(size)]) for a in range(n, n + span)]
            return S.Loc(ea=ea, cands=cands)
        ex = self.native_extent(n)
        if ex is None:
            raise Unproved(f"indexed access at ${n:06X} outside any mapped array", "index")
        lo, hi, name = ex
        ea = z3.ZeroExt(32 - idx.size(), idx) + bv(n, 32)
        self.index_check(st, ea, lo, hi, size, name)
        cands = []
        for a in range(lo, hi - size + 1):
            cands.append((a, [self.pointer_view(a + k, self.ent_native(a + k)) if read else self.ent_native(a + k)
                              for k in range(size)]))
        return S.Loc(ea=ea, cands=cands)

    def pointer_view(self, n, e):
        """A byte of a pointer table is read as the ORIGINAL table's byte (the same pointer, in the original's numbers)."""
        if e[0] != "rom":
            return e
        t = self.c.table_at_native((0x01 << 16) | (n & 0xFFFF))
        if t is not None and t.fmt in ("p", "c", "r"):
            off = ((0x01 << 16) | (n & 0xFFFF)) - t.native
            return ("rom", self.c.disc_byte(t, t.addr + off))
        return e

    def deref(self, ptr):
        """A pointer value (in the ORIGINAL's numbers when it came from a table) -> native address of the data."""
        p = cv(ptr)
        if p is None:
            return None
        if 0x2000 <= p < 0x4000:
            return None
        t = self.c.table_at_logical(p)
        if t is not None and t.native is not None:
            return t.native + (p - t.addr)
        return (0x01 << 16) | p if p >= 0x8000 else p

    # ---- operands ---------------------------------------------------------------------------------------------
    def x16(self, st):
        return st.r16("X")

    def oploc(self, st, mode, o, size):
        DB = 0x01
        X = st.r["Xw"] if not st.Xf else z3.ZeroExt(8, st.r["X"])
        Y = st.r["Yw"] if not st.Xf else z3.ZeroExt(8, st.r["Y"])
        if not st.Xf:
            X, Y = st.r["Xw"], st.r["Yw"]
        if mode == "dp":
            return self.loc(st, 0x3000 + o, None, size)
        if mode == "dpx":
            return self.loc(st, 0x3000 + o, X, size)
        if mode == "dpy":
            return self.loc(st, 0x3000 + o, Y, size)
        if mode == "abs":
            return self.loc(st, (DB << 16) | o, None, size)
        if mode == "absx":
            return self.loc(st, (DB << 16) | o, X, size)
        if mode == "absy":
            return self.loc(st, (DB << 16) | o, Y, size)
        if mode == "long":
            return self.loc(st, o, None, size)
        if mode == "longx":
            return self.loc(st, o, X, size)
        if mode in ("dpi", "dpiy"):
            p = concat_le(S.read_bytes(st, self.loc(st, 0x3000 + o, None, 2), 2))
            n = self.deref(p)
            if n is None:
                raise Unproved(f"read through a pointer that is not a constant at {st.where}", "ptr")
            return self.loc(st, n, Y if mode == "dpiy" else None, size)
        raise Unproved(f"addressing mode {mode} at {st.where}", "unsupported")

    # ---- one instruction ---------------------------------------------------------------------------------------
    def step(self, st):
        pc = st.pc
        if pc != self.start and (pc in self.starts or self.c.rom_byte(pc) is None or pc in self.c.stub_names):
            return self.event_tail(st, self.ident(pc))
        st.where = self.c.src_line(pc)
        st.trace.append(pc)
        op = self.c.rom_byte(pc)
        if op is None or op not in OP65:
            raise S.Differs(f"undecodable byte ${op:02X} at {st.where}" if op is not None else f"no code at ${pc:06X}", st.where)
        n, mode = OP65[op]
        wM = 8 if st.M else 16
        wX = 8 if st.Xf else 16
        if mode == "immM":
            ln = 1 + (1 if st.M else 2)
        elif mode == "immX":
            ln = 1 + (1 if st.Xf else 2)
        else:
            ln = 1 + LEN[mode]
        bs = [self.c.rom_byte(pc + k) for k in range(1, ln)]
        if any(b is None for b in bs):
            raise S.Differs(f"instruction runs past the code at {st.where}", st.where)
        o = 0
        for k, b in enumerate(bs):
            o |= b << (8 * k)
        nxt = pc + ln
        st.pc = nxt
        self.check_width(st, pc, n)
        r, f = st.r, st.f

        def A():
            return r["A"] if st.M else z3.Concat(r["B"], r["A"])

        def setA(v):
            if st.M:
                r["A"] = v
            else:
                r["A"], r["B"] = z3.Extract(7, 0, v), z3.Extract(15, 8, v)

        def RX(k):
            return r[k] if st.Xf else r[k + "w"]

        def setRX(k, v):
            if st.Xf:
                r[k] = v
            else:
                r[k + "w"] = v
                r[k] = z3.Extract(7, 0, v)

        def rdM(w):
            if mode in ("immM", "immX"):
                return bv(o, w)
            return concat_le(S.read_bytes(st, self.oploc(st, mode, o, w // 8), w // 8))

        def wrM(v, w):
            S.write_bytes(st, self.oploc_w(st, mode, o, w // 8), split_le(v, w // 8))

        rel = lambda: (pc & 0xFF0000) | ((nxt + (o - 256 if o & 0x80 else o)) & 0xFFFF)
        if n == "lda":
            v = rdM(wM); setA(v); set_nz(st, v, wM)
        elif n in ("ldx", "ldy"):
            v = rdM(wX); setRX(n[2].upper(), v); set_nz(st, v, wX)
        elif n == "sta":
            wrM(A(), wM)
        elif n in ("stx", "sty"):
            wrM(RX(n[2].upper()), wX)
        elif n == "stz":
            wrM(bv(0, wM), wM)
        elif n in ("adc", "sbc"):
            v = rdM(wM)
            res, N, V, Z, C = (adc if n == "adc" else sbc)(A(), v, f["C"], wM, st.D)
            setA(res); f["N"], f["V"], f["Z"], f["C"] = N, V, Z, C
        elif n in ("and", "ora", "eor"):
            v = rdM(wM); a = A()
            res = a & v if n == "and" else (a | v if n == "ora" else a ^ v)
            setA(res); set_nz(st, res, wM)
        elif n in ("cmp", "cpx", "cpy"):
            w = wM if n == "cmp" else wX
            a = A() if n == "cmp" else RX(n[2].upper())
            v = rdM(w); d = a - v
            f["N"], f["Z"], f["C"] = bit(d, w - 1), d == 0, z3.UGE(a, v)
        elif n == "bit":
            v = rdM(wM)
            f["Z"] = (A() & v) == 0
            if mode != "immM":
                f["N"], f["V"] = bit(v, wM - 1), bit(v, wM - 2)
        elif n in ("asl", "lsr", "rol", "ror"):
            if mode == "acc":
                v = A()
            else:
                loc = self.oploc_w(st, mode, o, wM // 8); v = concat_le(S.read_bytes(st, loc, wM // 8))
            w = wM
            if n == "asl":
                c, res = bit(v, w - 1), v << 1
            elif n == "lsr":
                c, res = bit(v, 0), z3.LShR(v, 1)
            elif n == "rol":
                c, res = bit(v, w - 1), (v << 1) | b2bv(f["C"], w)
            else:
                c, res = bit(v, 0), z3.LShR(v, 1) | (b2bv(f["C"], w) << (w - 1))
            f["C"] = c; set_nz(st, res, w)
            if mode == "acc":
                setA(res)
            else:
                S.write_bytes(st, loc, split_le(res, w // 8))
        elif n in ("inc", "dec"):
            d = bv(1, wM) if n == "inc" else bv(-1, wM)
            if mode == "acc":
                v = A() + d; setA(v)
            else:
                loc = self.oploc_w(st, mode, o, wM // 8)
                v = concat_le(S.read_bytes(st, loc, wM // 8)) + d
                S.write_bytes(st, loc, split_le(v, wM // 8))
            set_nz(st, v, wM)
        elif n in ("inx", "dex", "iny", "dey"):
            k = n[2].upper()
            v = RX(k) + (bv(1, wX) if n[0] == "i" else bv(-1, wX)); setRX(k, v); set_nz(st, v, wX)
        elif n in ("tax", "tay"):
            k = n[2].upper()
            v = (z3.Extract(7, 0, A()) if wX == 8 else z3.Concat(r["B"], r["A"])) if True else None
            setRX(k, v); set_nz(st, v, wX)
        elif n in ("txa", "tya"):
            k = n[1].upper()
            v = RX(k)
            if wM == 8:
                v8 = z3.Extract(7, 0, v); r["A"] = v8; set_nz(st, v8, 8)
            else:
                v16 = v if wX == 16 else z3.ZeroExt(8, v); setA(v16); set_nz(st, v16, 16)
        elif n in ("txy", "tyx"):
            s_, d_ = n[1].upper(), n[2].upper()
            v = RX(s_); setRX(d_, v); set_nz(st, v, wX)
        elif n == "xba":
            r["A"], r["B"] = r["B"], r["A"]; set_nz(st, r["A"], 8)
        elif n == "pha":
            for b in reversed(split_le(A(), wM // 8)):
                st.stack.append(b)
        elif n in ("phx", "phy"):
            for b in reversed(split_le(RX(n[2].upper()), wX // 8)):
                st.stack.append(b)
        elif n == "pla":
            v = concat_le([self.pull(st) for _ in range(wM // 8)]); setA(v); set_nz(st, v, wM)
        elif n in ("plx", "ply"):
            v = concat_le([self.pull(st) for _ in range(wX // 8)]); setRX(n[2].upper(), v); set_nz(st, v, wX)
        elif n == "php":
            st.stack.append(("P", dict(f), st.D, st.M, st.Xf))
        elif n == "plp":
            v = st.stack.pop() if st.stack else None
            if not (isinstance(v, tuple) and v[0] == "P"):
                raise Unproved(f"plp of a value not pushed by php at {st.where}", "stack")
            st.f, st.D = dict(v[1]), v[2]
            self.set_widths(st, v[3], v[4])
        elif n == "phb":
            st.stack.append(("DB",))
        elif n == "plb":
            v = st.stack.pop() if st.stack else None
            if v is None:
                raise Unproved(f"plb below the frame at {st.where}", "stack")
            if not (isinstance(v, tuple) and v[0] == "DB"):
                raise Unproved(f"data bank set from a computed value at {st.where}", "bank")
        elif n in ("rep", "sep"):
            on = n == "sep"
            m_ = st.M if not (o & 0x20) else on
            x_ = st.Xf if not (o & 0x10) else on
            if o & 0x01:
                f["C"] = z3.BoolVal(on)
            if o & 0x02:
                f["Z"] = z3.BoolVal(on)
            if o & 0x40:
                f["V"] = z3.BoolVal(on)
            if o & 0x80:
                f["N"] = z3.BoolVal(on)
            if o & 0x08:
                st.D = on
            self.set_widths(st, m_, x_)
        elif n in ("clc", "sec"):
            f["C"] = z3.BoolVal(n == "sec")
        elif n == "clv":
            f["V"] = z3.BoolVal(False)
        elif n in ("cld", "sed"):
            st.D = n == "sed"
        elif n in ("cli", "sei", "nop"):
            pass
        elif n in ("tsb", "trb"):
            loc = self.oploc_w(st, mode, o, wM // 8); v = concat_le(S.read_bytes(st, loc, wM // 8))
            f["Z"] = (A() & v) == 0
            S.write_bytes(st, loc, split_le(v | A() if n == "tsb" else v & ~A(), wM // 8))
        elif n in ("bpl", "bmi", "bvc", "bvs", "bcc", "bcs", "bne", "beq"):
            c = {"bpl": z3.Not(f["N"]), "bmi": f["N"], "bvc": z3.Not(f["V"]), "bvs": f["V"],
                 "bcc": z3.Not(f["C"]), "bcs": f["C"], "bne": z3.Not(f["Z"]), "beq": f["Z"]}[n]
            st.pc = None
            return self.fork(st, c, rel(), nxt)
        elif n == "bra":
            st.pc = rel()
        elif n == "brl":
            st.pc = (pc & 0xFF0000) | ((nxt + (o - 0x10000 if o & 0x8000 else o)) & 0xFFFF)
        elif n == "jsr" and mode == "abs":
            tgt = (pc & 0xFF0000) | o
            if tgt == self.start or not self.is_routine(tgt):
                st.stack.append(("RET", nxt, 2))
                st.pc = tgt
            else:
                self.event_call(st, self.ident(tgt))
                st.pc = nxt
        elif n == "jsl":
            name = self.c.stub_names.get(o)
            if name is None:
                for nm in self.c.names_at.get(o, []):
                    if nm.endswith("__L"):
                        name = nm
            if name is not None:
                nm = name[:-3] if name.endswith("__L") else name
                self.event_call(st, self.ident_name(nm), wrapper=name.endswith("__L"))
                st.pc = nxt
            else:
                if not self.is_routine(o):
                    st.stack.append(("RET", nxt, 3))
                    st.pc = o
                else:
                    self.event_call(st, self.ident(o))
                    st.pc = nxt
        elif n == "jmp" and mode == "abs":
            tgt = (pc & 0xFF0000) | o
            if tgt == self.start or not self.is_routine(tgt):
                st.pc = tgt
            else:
                return self.event_tail(st, self.ident(tgt))
        elif n == "jml" and mode == "long":
            name = self.c.stub_names.get(o)
            return self.event_tail(st, self.ident_name(name[:-3] if name and name.endswith("__L") else name) if name else self.ident(o))
        elif n == "jmp" and mode == "absxi":
            return self.indirect(st, (pc & 0xFF0000) | o)
        elif n in ("rts", "rtl"):
            if st.stack:
                v = st.stack.pop()
                if isinstance(v, tuple) and v[0] == "RET":
                    st.pc = v[1]
                    return None
                hi, lo = v, (st.stack.pop() if st.stack else None)
                if lo is None or isinstance(hi, tuple) or isinstance(lo, tuple):
                    raise Unproved(f"rts to a mixed stack at {st.where}", "stack")
                a = cv(z3.Concat(hi, lo))
                if a is None:
                    raise Unproved(f"rts to a computed address at {st.where}", "stack")
                return self.event_tail(st, self.ident((pc & 0xFF0000) | ((a + 1) & 0xFFFF)))
            if not (st.M and st.Xf):
                raise S.Differs(f"returns with 16-bit registers (M={int(st.M)} X={int(st.Xf)}) at {st.where}", st.where)
            self.exit(st)
        elif n in ("brk", "stp", "cop", "wdm"):
            raise S.Differs(f"{n.upper()} executed at {st.where}", st.where)
        else:
            raise Unproved(f"instruction {n} at {st.where}", "unsupported")
        return None

    def oploc_w(self, st, mode, o, size):
        return self.oploc(st, mode, o, size) if mode not in ("dpi", "dpiy") else self.oploc(st, mode, o, size)

    def set_widths(self, st, m_, x_):
        if x_ and not st.Xf:
            st.r["X"] = z3.Extract(7, 0, st.r["Xw"]); st.r["Y"] = z3.Extract(7, 0, st.r["Yw"])
        if not x_ and st.Xf:
            st.r["Xw"] = z3.ZeroExt(8, st.r["X"]); st.r["Yw"] = z3.ZeroExt(8, st.r["Y"])
        st.M, st.Xf = m_, x_

    def check_width(self, st, pc, n):
        """The assembler's width at this byte must be the CPU's: equiv_conv records the directives per line."""
        want = self.c.width_at(pc)
        if want is None:
            return
        am, ax = want
        if (am is not None and am != st.M) or (ax is not None and ax != st.Xf):
            raise S.Differs(f"assembled for M={int(am) if am is not None else '?'} X={int(ax) if ax is not None else '?'} but the CPU has "
                            f"M={int(st.M)} X={int(st.Xf)} at {st.where}", st.where)

    def pull(self, st):
        if not st.stack:
            raise Unproved(f"pull below the routine's frame at {st.where}", "stack")
        v = st.stack.pop()
        if isinstance(v, tuple):
            raise Unproved(f"pull of a return address or flags at {st.where}", "stack")
        return v

    def end_extra(self, tgt):
        pass

    # ---- identities of transfer targets ----------------------------------------------------------------------
    def is_routine(self, n):
        return n in self.starts

    def ident(self, n):
        nm = self.c.entry_addr.get(n)
        if nm is not None:
            r = self.c.routine_by_name.get(nm)
            return r["addr"] if r else ("name", nm)
        stub = self.c.stub_names.get(n)
        if stub:
            return self.ident_name(stub[:-3] if stub.endswith("__L") else stub)
        names = self.c.names_at.get(n, [])
        for x in names:
            a = self.orig_addr_of(x)
            if a is not None:
                return a
        return ("native", n)

    def ident_name(self, nm):
        if nm.startswith("NEAR_"):
            nm = nm[5:]
        r = self.c.routine_by_name.get(nm)
        if r:
            return r["addr"]
        a = self.orig_addr_of(nm)
        return a if a is not None else ("name", nm)

    def indirect(self, st, base):
        X = z3.ZeroExt(8, st.r["X"]) if st.Xf else st.r["Xw"]
        x = cv(X)
        ex = self.native_extent(base)
        if ex is None:
            raise Unproved(f"jump table at ${base:06X} not covered", "data")
        lo, hi, _ = ex
        ks = [x] if x is not None else range(0, min(512, hi - base - 1))
        outs = []
        for k in ks:
            c = X == bv(k, 16)
            s2 = st.copy()
            if x is None:
                s2.cond.append(c)
            a = self.c.rom_byte(base + k) | (self.c.rom_byte(base + k + 1) << 8)
            self.event_tail(s2, self.ident((base & 0xFF0000) | a))
            outs.append(s2)
        if not outs:
            st.done = True; st.dead = True
            return "dead"
        return outs

    # ---- events --------------------------------------------------------------------------------------------
    def event_call(self, st, ident, wrapper=False):
        f = dict(st.f)
        if wrapper:
            f["N"] = z3.Bool(f"lostN_{st.gen}")
            f["Z"] = z3.Bool(f"lostZ_{st.gen}")
            if not (st.M and st.Xf):
                raise S.Differs(f"CALL with 16-bit registers (M={int(st.M)} X={int(st.Xf)}) at {st.where}", st.where)
        pre_r = dict(st.r)
        st.events.append(("call", ident, pre_r, f, dict(st.mem), st.where, st.gen))
        st.gen += 1
        st.mem = {}
        fresh_after_call(st, "conv", ident, pre_r, f)

    def event_tail(self, st, ident):
        self.event_call(st, ident)
        self.exit(st, tail=True)
        return None

    def exit(self, st, tail=False):
        if st.stack and not tail:
            raise Unproved(f"rts with {len(st.stack)} value(s) still pushed at {st.where}", "stack")
        st.events.append(("exit", None, dict(st.r), dict(st.f), dict(st.mem), st.where, st.gen))
        st.done = True
