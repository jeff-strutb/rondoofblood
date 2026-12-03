"""equiv_orig.py -- the original side of tools/snes/logic/equiv.py: the verified disassembly as assembled
(build/rondo/asm/image.bin), its routine blocks, labels and instructions, and the register/flag liveness over the
original code that decides what a call (live-in) and an exit (live-out) are compared on.

Nothing here writes anywhere.
"""
import os
import re
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import asmbuild  # noqa: E402
import huc  # noqa: E402

IMAGE = os.path.join(TOP, "build", "rondo", "asm", "image.bin")
RUN_RE = re.compile(r"@run\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})")
INTERNAL_RE = re.compile(r"_at\d+$")
LIVE_ALL = frozenset("AXYNVZC")

_img = None


def image():
    global _img
    if _img is None:
        _img = open(IMAGE, "rb").read()
    return _img


class Ins:
    __slots__ = ("addr", "len", "name", "mode", "ops", "target", "raw")

    def __init__(self, addr, ln, name, mode, ops, target, raw):
        self.addr, self.len, self.name, self.mode, self.ops, self.target, self.raw = addr, ln, name, mode, ops, target, raw

    def text(self):
        return f"{self.addr:04X}  " + huc.text(self.name, self.mode, self.ops)


class Block:
    def __init__(self, idx, disc, run, text, tag):
        self.idx, self.disc, self.run, self.text, self.tag = idx, disc, run, text, tag
        m = RUN_RE.search(text)
        self.bank = int(m.group(1), 16) if m else None
        img = image()
        self.ins = {}            # address -> Ins
        self.order = []
        self.labels = {}         # address -> [names]
        self.lines = {}          # address -> source text line (the disassembly's own)
        off = 0
        pending = []
        for ln in text.split("\n"):
            if ln.startswith("    "):
                n, name, mode, ops, target = huc.decode(img, disc + off, run + off)
                ins = Ins(run + off, n, name, mode, ops, target, bytes(img[disc + off:disc + off + n]))
                self.ins[run + off] = ins
                self.order.append(run + off)
                self.lines[run + off] = ln.strip()
                for nm in pending:
                    self.labels.setdefault(run + off, []).append(nm)
                pending = []
                off += n
            else:
                m2 = asmbuild.LABEL.match(ln)
                if m2:
                    pending.append(m2.group(1))
                    self.labels.setdefault(run + off, [])
                    if m2.group(1) not in self.labels[run + off]:
                        self.labels[run + off].append(m2.group(1))
        pending = []
        self.end = run + off
        self.size = off


class Index:
    def __init__(self):
        self.blocks = []
        for i, (d, run, text, tag) in enumerate(asmbuild.blocks()):
            self.blocks.append(Block(i, d, run, text, tag))
        self.by_label = {}                 # label -> (block, addr)
        self.by_addr = {}                  # logical address -> [(block, label names)] for labels
        for b in self.blocks:
            for a, names in b.labels.items():
                for n in names:
                    self.by_label.setdefault(n, (b, a))
                    self.by_addr.setdefault(a, []).append((b, n))
        # blocks covering an address, for target resolution
        self.cover = {}
        for b in self.blocks:
            for a in b.ins:
                self.cover.setdefault(a, []).append(b)
        self._callers = None
        self._tabrefs = None

    # ---- names -----------------------------------------------------------------------------------------------
    def find(self, name):
        return self.by_label.get(name)

    def resolve(self, site, target):
        """Entries (block, address) a jump/call from block `site` to logical address `target` may reach."""
        cands = [b for b in self.cover.get(target, []) if target in b.ins]
        if len(cands) > 1 and site is not None and site.bank is not None:
            want = site.bank + (target >> 13) - (site.run >> 13)
            same = [b for b in cands if b.bank == want]
            if same:
                cands = same
        if len(cands) > 1 and site is not None and site in cands:
            cands = [site]
        return [(b, target) for b in cands]

    def entry_name(self, entry):
        b, a = entry
        return (b.labels.get(a) or [f"{b.tag}+${a - b.run:X}"])[0]

    # ---- sites -----------------------------------------------------------------------------------------------
    def successors(self, b, ins):
        """(kind, ...) of an instruction: ('fall', addr), ('br', addr), ('jmp', addr), ('call', addr), ('ret',), ('ind',), ('stop',)."""
        n = ins.name
        nxt = ins.addr + ins.len
        if n is None:
            return [("stop",)]
        if n in ("rts",):
            return [("ret",)]
        if n in ("rti", "brk"):
            return [("stop",)]
        if n == "jmp":
            return [("jmp", ins.target)] if ins.mode == "abs" else [("ind",)]
        if n == "bra":
            return [("jmp", ins.target)]
        if n in ("jsr", "bsr"):
            return [("call", ins.target), ("fall", nxt)]
        if n in ("bpl", "bmi", "bvc", "bvs", "bcc", "bcs", "beq", "bne"):
            return [("br", ins.target), ("fall", nxt)]
        if ins.mode == "zrel":
            return [("br", ins.target), ("fall", nxt)]
        return [("fall", nxt)]

    def table_refs(self):
        """Names that appear as table or vector entries in the converted sources (.addr/.word of NAME or NEAR_NAME) or
        as NEAR_NAME anywhere: reachable from a table or an indirect call."""
        if self._tabrefs is None:
            refs = set()
            roots = [os.path.join(TOP, "snes", "game"), os.path.join(TOP, "build", "snes", "game", "src"),
                     os.path.join(TOP, "build", "snes", "logic", "gen")]
            for d in roots:
                if not os.path.isdir(d):
                    continue
                for f in os.listdir(d):
                    if not f.endswith((".s", ".inc")):
                        continue
                    try:
                        txt = open(os.path.join(d, f), errors="replace").read()
                    except OSError:
                        continue
                    for m in re.finditer(r"\bNEAR_(\w+)", txt):
                        refs.add(m.group(1))
                    for m in re.finditer(r"^\s*(?:[\w@]+:\s*)?\.(?:addr|word|faraddr|dword)\b([^;\n]*)", txt, re.M):
                        for w in re.findall(r"[A-Za-z_]\w*", m.group(1)):
                            refs.add(w)
            self._tabrefs = refs
        return self._tabrefs

    def callers(self):
        """{(block idx, addr): [(site block, site Ins, 'jsr'|'tail')]} over every instruction of the disassembly."""
        if self._callers is None:
            cs = {}
            for b in self.blocks:
                for a in b.order:
                    ins = b.ins[a]
                    for s in self.successors(b, ins):
                        k = s[0]
                        if k in ("call", "jmp", "br", "fall"):
                            tgt = s[1]
                            inside = (k != "call") and b.run <= tgt < b.end
                            if inside:
                                continue
                            kind = "jsr" if k == "call" else "tail"
                            for (tb, ta) in self.resolve(b, tgt):
                                if tb is b and k != "call":
                                    continue
                                cs.setdefault((tb.idx, ta), []).append((b, ins, kind))
            self._callers = cs
        return self._callers


# ---- instruction effects (reads, writes) on the registers and flags that matter: A X Y N V Z C ------------------
def effects(ins):
    """(uses, defs) of one HuC6280 instruction, as sets of 'A','X','Y','N','V','Z','C'. A call or jump is handled by the caller."""
    n, mode = ins.name, ins.mode
    u, d = set(), set()
    if n is None:
        return set(LIVE_ALL), set()
    if mode in ("zpx", "abx", "izx", "iax", "tzx", "tax"):
        u.add("X")
    if mode in ("zpy", "aby", "izy"):
        u.add("Y")
    NZ = {"N", "Z"}
    NZC = {"N", "Z", "C"}
    if n in ("lda",):
        d |= {"A"} | NZ
    elif n == "ldx":
        d |= {"X"} | NZ
    elif n == "ldy":
        d |= {"Y"} | NZ
    elif n == "sta":
        u.add("A")
    elif n == "stx":
        u.add("X")
    elif n == "sty":
        u.add("Y")
    elif n in ("stz", "nop", "rmb0", "rmb1", "rmb2", "rmb3", "rmb4", "rmb5", "rmb6", "rmb7", "smb0", "smb1", "smb2", "smb3",
              "smb4", "smb5", "smb6", "smb7", "bra", "jmp", "jsr", "bsr", "rts"):
        pass
    elif n in ("adc", "sbc"):
        u |= {"A", "C"}
        d |= {"A", "N", "V", "Z", "C"}
    elif n in ("and", "ora", "eor"):
        u.add("A")
        d |= {"A"} | NZ
    elif n == "cmp":
        u.add("A")
        d |= NZC
    elif n == "cpx":
        u.add("X")
        d |= NZC
    elif n == "cpy":
        u.add("Y")
        d |= NZC
    elif n == "bit":
        u.add("A")
        d |= {"Z"} if mode == "imm" else {"N", "V", "Z"}
    elif n in ("asl", "lsr"):
        if mode == "acc":
            u.add("A")
            d |= {"A"}
        d |= NZC
    elif n in ("rol", "ror"):
        u.add("C")
        if mode == "acc":
            u.add("A")
            d |= {"A"}
        d |= NZC
    elif n in ("inc", "dec"):
        if mode == "acc":
            u.add("A")
            d.add("A")
        d |= NZ
    elif n in ("inx", "dex"):
        u.add("X")
        d |= {"X"} | NZ
    elif n in ("iny", "dey"):
        u.add("Y")
        d |= {"Y"} | NZ
    elif n == "tax":
        u.add("A")
        d |= {"X"} | NZ
    elif n == "tay":
        u.add("A")
        d |= {"Y"} | NZ
    elif n == "txa":
        u.add("X")
        d |= {"A"} | NZ
    elif n == "tya":
        u.add("Y")
        d |= {"A"} | NZ
    elif n == "pha":
        u.add("A")
    elif n == "phx":
        u.add("X")
    elif n == "phy":
        u.add("Y")
    elif n == "pla":
        d |= {"A"} | NZ
    elif n == "plx":
        d |= {"X"} | NZ
    elif n == "ply":
        d |= {"Y"} | NZ
    elif n == "php":
        u |= {"N", "V", "Z", "C"}
    elif n == "plp":
        d |= {"N", "V", "Z", "C"}
    elif n == "clc" or n == "sec":
        d.add("C")
    elif n == "clv":
        d.add("V")
    elif n in ("cld", "sed", "cli", "sei"):
        pass
    elif n in ("bpl", "bmi"):
        u.add("N")
    elif n in ("bvc", "bvs"):
        u.add("V")
    elif n in ("bcc", "bcs"):
        u.add("C")
    elif n in ("beq", "bne"):
        u.add("Z")
    elif n in ("bbr0", "bbr1", "bbr2", "bbr3", "bbr4", "bbr5", "bbr6", "bbr7", "bbs0", "bbs1", "bbs2", "bbs3", "bbs4", "bbs5",
               "bbs6", "bbs7"):
        pass
    elif n in ("tsb", "trb"):
        u.add("A")
        d |= {"N", "V", "Z"}
    elif n == "tst":
        d |= {"N", "V", "Z"}
    elif n == "sxy":
        u |= {"X", "Y"}
        d |= {"X", "Y"}
    elif n == "sax":
        u |= {"A", "X"}
        d |= {"A", "X"}
    elif n == "say":
        u |= {"A", "Y"}
        d |= {"A", "Y"}
    elif n == "cla":
        d.add("A")
    elif n == "clx":
        d.add("X")
    elif n == "cly":
        d.add("Y")
    else:
        # hardware, stack-pointer and block-move instructions: anything may be read
        u |= LIVE_ALL
    return u, d


class Liveness:
    """Interprocedural live-in / must-define / live-out sets over the original code, to a fixed point."""

    def __init__(self, ix):
        self.ix = ix
        self.live_in = {}       # entry key -> frozenset
        self.must = {}          # entry key -> frozenset
        self.live_out = {}
        self.lb = {}
        self.after = {}

    @staticmethod
    def key(entry):
        return (entry[0].idx, entry[1])

    def entry_of(self, key):
        return (self.ix.blocks[key[0]], key[1])

    # ---- one routine's instruction graph ------------------------------------------------------------------------
    def graph(self, entry):
        b, a0 = entry
        seen, order, succ = set(), [], {}
        todo = [a0]
        while todo:
            a = todo.pop()
            if a in seen or a not in b.ins:
                continue
            seen.add(a)
            order.append(a)
            outs = []
            for s in self.ix.successors(b, b.ins[a]):
                outs.append(s)
                if s[0] in ("br", "jmp", "fall") and b.run <= s[1] < b.end:
                    todo.append(s[1])
            succ[a] = outs
        return order, succ

    def callee_keys(self, b, tgt):
        return [self.key(e) for e in self.ix.resolve(b, tgt)]

    def summary_in(self, keys):
        """(live_in union, must intersection) for a set of candidate entries; unknown -> all / none."""
        if not keys:
            return LIVE_ALL, frozenset()
        li = frozenset().union(*[self.live_in.get(k, frozenset()) for k in keys])
        mu = None
        for k in keys:
            m = self.must.get(k, LIVE_ALL)
            mu = m if mu is None else mu & m
        return li, mu

    def analyze(self, key):
        """Recompute live_in and must for an entry from the current estimates; returns True if either changed.
        Also stores per-instruction live-before sets in self.lb[key]."""
        entry = self.entry_of(key)
        b, a0 = entry
        order, succ = self.graph(entry)
        out_live = self.live_out.get(key, frozenset())
        lb = {a: frozenset() for a in order}
        md = {a: LIVE_ALL for a in order}
        changed = True
        while changed:
            changed = False
            for a in reversed(order):
                ins = b.ins[a]
                u, d = effects(ins)
                live_after = set()
                must_after = None
                nlive = None
                nmust = None
                kinds = succ[a]
                outs_live, outs_must = [], []
                for s in kinds:
                    k = s[0]
                    if k == "ret":
                        outs_live.append(out_live)
                        outs_must.append(frozenset())
                    elif k == "stop":
                        outs_live.append(LIVE_ALL)
                        outs_must.append(frozenset())
                    elif k == "ind":
                        outs_live.append(LIVE_ALL)
                        outs_must.append(frozenset())
                    elif k in ("br", "jmp", "fall"):
                        t = s[1]
                        if b.run <= t < b.end:
                            if t in lb:
                                outs_live.append(lb[t])
                                outs_must.append(md[t])
                            else:
                                outs_live.append(LIVE_ALL)
                                outs_must.append(frozenset())
                        else:
                            li, mu = self.summary_in(self.callee_keys(b, t))
                            outs_live.append(li)
                            outs_must.append(mu)
                    # 'call' handled below
                call = [s for s in kinds if s[0] == "call"]
                if call:
                    li, mu = self.summary_in(self.callee_keys(b, call[0][1]))
                    u = set(u) | set(li)
                    d = set(d) | set(mu)
                    fall = [s for s in kinds if s[0] == "fall"][0]
                    t = fall[1]
                    if b.run <= t < b.end and t in lb:
                        outs_live, outs_must = [lb[t]], [md[t]]
                    else:
                        li2, mu2 = self.summary_in(self.callee_keys(b, t))
                        outs_live, outs_must = [li2], [mu2]
                    # a call's own uses are the callee's live-in; what flows past it is what is live after
                la = frozenset().union(*outs_live) if outs_live else frozenset()
                ma = None
                for m in outs_must:
                    ma = m if ma is None else ma & m
                if ma is None:
                    ma = frozenset()
                if call:
                    nlive = frozenset(set(li) | (set(la) - set(mu)))
                    nmust = frozenset(set(mu) | set(ma))
                elif kinds and kinds[0][0] in ("br", "jmp", "fall", "ret", "stop", "ind"):
                    nlive = frozenset(u | (set(la) - d))
                    nmust = frozenset(d | set(ma))
                if nlive != lb[a] or nmust != md[a]:
                    lb[a], md[a] = nlive, nmust
                    changed = True
        self.lb[key] = lb
        self.after[key] = {}
        # live-after of every call instruction (what a caller keeps live across it)
        for a in order:
            for s in succ[a]:
                if s[0] == "call":
                    fall = [x for x in succ[a] if x[0] == "fall"][0][1]
                    if fall in lb:
                        self.after[key][a] = lb[fall]
                    else:
                        li2, _ = self.summary_in(self.callee_keys(b, fall))
                        self.after[key][a] = li2
        new_in, new_must = lb.get(a0, frozenset()), md.get(a0, frozenset())
        ch = self.live_in.get(key) != new_in or self.must.get(key) != new_must
        self.live_in[key], self.must[key] = new_in, new_must
        return ch

    # ---- callers' side ------------------------------------------------------------------------------------------
    def out_for(self, key, table_names):
        """live_out of an entry from the call sites that reach it."""
        ix = self.ix
        entry = self.entry_of(key)
        b, a = entry
        for n in b.labels.get(a, []):
            if n in table_names:
                return LIVE_ALL
        sites = ix.callers().get(key, [])
        if not sites:
            return LIVE_ALL
        res = set()
        for sb, sins, kind in sites:
            if kind == "jsr":
                found = False
                for ck in self.containing(sb, sins.addr):
                    af = self.after.get(ck, {}).get(sins.addr)
                    if af is not None:
                        res |= af
                        found = True
                if not found:
                    return LIVE_ALL
            else:
                cont = self.containing(sb, sins.addr)
                if not cont:
                    return LIVE_ALL
                for ck in cont:
                    res |= self.live_out.get(ck, frozenset())
        return frozenset(res)

    def containing(self, sb, addr):
        """Entry keys (analyzed or analyzable) whose graph contains the instruction at addr of block sb."""
        out = []
        for k, ents in self.reach_index(sb).items():
            if addr in ents:
                out.append(k)
        return out

    def reach_index(self, sb):
        if not hasattr(self, "_reach"):
            self._reach = {}
        if sb.idx not in self._reach:
            idx = {}
            for a, names in sb.labels.items():
                if any(not INTERNAL_RE.search(n) for n in names) or a == sb.run:
                    k = (sb.idx, a)
                    idx[k] = set(self.graph((sb, a))[0])
            if (sb.idx, sb.run) not in idx and sb.run in sb.ins:
                idx[(sb.idx, sb.run)] = set(self.graph((sb, sb.run))[0])
            self._reach[sb.idx] = idx
        return self._reach[sb.idx]

    def solve(self, key):
        """Fixed point over the closure of entries needed for `key`'s live-in, must-define and live-out."""
        table = self.ix.table_refs()
        universe = {key}
        grown = True
        rounds = 0
        while grown and rounds < 60:
            rounds += 1
            grown = False
            # callee closure
            for k in list(universe):
                b, a0 = self.entry_of(k)
                order, succ = self.graph((b, a0))
                for a in order:
                    for s in succ[a]:
                        if s[0] in ("call", "jmp", "br", "fall") and not (s[0] != "call" and b.run <= s[1] < b.end):
                            for ck in self.callee_keys(b, s[1]):
                                if ck not in universe:
                                    universe.add(ck)
                                    grown = True
                # caller closure for live_out: the entries containing the call sites
                if k not in self.live_out or self.live_out[k] != LIVE_ALL:
                    for sb, sins, kind in self.ix.callers().get(k, []):
                        for ck in self.containing(sb, sins.addr):
                            if ck not in universe:
                                universe.add(ck)
                                grown = True
            if len(universe) > 4000:
                break
        for k in universe:
            self.live_in.setdefault(k, frozenset())
            self.must.setdefault(k, LIVE_ALL)
            self.live_out.setdefault(k, frozenset())
        for _ in range(40):
            ch = False
            for k in list(universe):
                if self.analyze(k):
                    ch = True
            for k in list(universe):
                o = self.out_for(k, table)
                if o != self.live_out[k]:
                    self.live_out[k] = o
                    ch = True
            if not ch:
                break
        return self.live_in[key], self.must[key], self.live_out[key]
