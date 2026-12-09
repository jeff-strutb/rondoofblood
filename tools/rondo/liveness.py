#!/usr/bin/env python3
"""liveness.py -- which registers and flags any caller can read after each routine returns.

A static, whole-program analysis of the assembly, made to be sound: where it cannot tell, it counts a register as
read.  equiv.py uses it to settle a REGISTERS verdict: when every register or flag that differed at a routine's end is
one no caller can read before writing it, the difference cannot be seen, and the routine is proven.

The graph is of instructions, keyed by their disc place (overlays share run addresses, the disc does not).  Code is
decoded from every filed routine's entry and from every place a decoded instruction can go to:

  - a branch, a JMP and the next instruction go on in the same code;
  - a JSR goes to the callee, and the callee's RTS goes back to the instruction after every JSR that reaches it;
  - a target address is resolved to code at that address on the disc: the code that lies at the same distance in the
    same stretch of disc when there is one (the same overlay), else every filed routine there (a call between
    overlays, or into the kernel); no code there at all means anything may run (everything is read);
  - an indirect JMP may go to any routine whose address is written anywhere on the disc as a word (an address the
    game can have stored); every such routine's RTS then also returns where its dispatcher's callers continue;
  - an RTS after the routine has pulled more than it pushed, or after TXS, returns somewhere unknown, and so does an
    RTI or a BRK, and an RTS of a routine nothing in the graph calls: everything is read there.

A JSR's own liveness is the callee's entry: what the callee does not write passes through it to the return, through
its RTS.  This is context-insensitive (a callee's RTS returns to all its callers), which can only add reads.

    python3 tools/rondo/liveness.py NAME...      the registers each routine's callers can read after it

Status: the graph (Program, procedures) is what given.py builds on, and it is sound. The register answer is too coarse to
settle anything yet: one context where everything is read (a routine that drops its return, a reset of the stack) spreads
through the dispatch tables to nearly every routine, so nearly every routine comes out "everything read after it".
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import asmfile  # noqa: E402
import huc  # noqa: E402

A, X, Y, C, Z, N, V = 1, 2, 4, 8, 16, 32, 64
ALL = 127
NAMES = ((A, "A"), (X, "X"), (Y, "Y"), (C, "C"), (Z, "Z"), (N, "N"), (V, "V"))
NZ = N | Z
INDEX = {"zpx": X, "abx": X, "izx": X, "tzx": X, "tax": X, "zpy": Y, "aby": Y, "izy": Y}

# (uses, defines) for each mnemonic, before the addressing mode's own index register is added to the uses.
EFFECT = {
    "lda": (0, A | NZ), "ldx": (0, X | NZ), "ldy": (0, Y | NZ),
    "sta": (A, 0), "stx": (X, 0), "sty": (Y, 0), "stz": (0, 0),
    "adc": (A | C, A | C | NZ | V), "sbc": (A | C, A | C | NZ | V),
    "and": (A, A | NZ), "ora": (A, A | NZ), "eor": (A, A | NZ),
    "cmp": (A, C | NZ), "cpx": (X, C | NZ), "cpy": (Y, C | NZ),
    "bit": (A, NZ | V), "tsb": (A, NZ | V), "trb": (A, NZ | V), "tst": (0, NZ | V),
    "inc": (0, NZ), "dec": (0, NZ), "asl": (0, C | NZ), "lsr": (0, C | NZ), "rol": (C, C | NZ), "ror": (C, C | NZ),
    "inx": (X, X | NZ), "dex": (X, X | NZ), "iny": (Y, Y | NZ), "dey": (Y, Y | NZ),
    "tax": (A, X | NZ), "tay": (A, Y | NZ), "txa": (X, A | NZ), "tya": (Y, A | NZ), "tsx": (0, X | NZ), "txs": (X, 0),
    "sxy": (X | Y, X | Y), "sax": (A | X, A | X), "say": (A | Y, A | Y),
    "cla": (0, A), "clx": (0, X), "cly": (0, Y),
    "pha": (A, 0), "phx": (X, 0), "phy": (Y, 0), "php": (C | NZ | V, 0),
    "pla": (0, A | NZ), "plx": (0, X | NZ), "ply": (0, Y | NZ), "plp": (0, C | NZ | V),
    "clc": (0, C), "sec": (0, C), "clv": (0, V), "cld": (0, 0), "sed": (0, 0), "cli": (0, 0), "sei": (0, 0),
    "set": (X, 0), "nop": (0, 0), "csl": (0, 0), "csh": (0, 0),
    "bcc": (C, 0), "bcs": (C, 0), "beq": (Z, 0), "bne": (Z, 0), "bmi": (N, 0), "bpl": (N, 0), "bvc": (V, 0),
    "bvs": (V, 0), "bra": (0, 0),
    "tam": (A, 0), "tma": (0, A), "st0": (0, 0), "st1": (0, 0), "st2": (0, 0),
    "tii": (0, 0), "tdd": (0, 0), "tin": (0, 0), "tia": (0, 0), "tai": (0, 0),
    "jsr": (0, 0), "bsr": (0, 0), "jmp": (0, 0), "rts": (0, 0), "rti": (0, 0), "brk": (0, 0),
}
for _b in range(8):
    EFFECT[f"bbr{_b}"] = EFFECT[f"bbs{_b}"] = EFFECT[f"rmb{_b}"] = EFFECT[f"smb{_b}"] = (0, 0)


def effect(name, mode):
    uses, defs = EFFECT[name]
    if mode == "acc" and name in ("asl", "lsr", "rol", "ror", "inc", "dec"):
        uses |= A
        defs |= A
    return uses | INDEX.get(mode, 0), defs


def mask_names(m):
    return " ".join(n for b, n in NAMES if m & b) or "-"


class Program:
    def __init__(self, routines, image, known_tables=None):
        self.image = image
        self.known_tables = known_tables or {}      # table disc -> the words the code map took from it
        self.routines = routines
        self.by_run = collections.defaultdict(list)          # run address -> routines with an instruction there
        for r in routines:
            for pc in r.get("starts") or [r["run"]]:
                self.by_run[pc].append(r)
        self.node = {}            # disc -> (pc, length, name, mode, target)
        self.succ = {}            # disc -> [disc], or None for "anything may run next"
        self.calls = {}           # disc of a JSR -> [callee disc]
        self.taken = self.address_taken()
        self.entries = {r["disc"]: r for r in routines}
        self.pc_of = {d: r["run"] for d, r in self.entries.items()}   # disc -> the run address code there has
        self.build()

    def address_taken(self):
        """Run addresses written somewhere on the disc as a little-endian word."""
        seen = set()
        img = self.image
        for i in range(len(img) - 1):
            seen.add(img[i] | (img[i + 1] << 8))
        return seen

    def resolve(self, disc, pc, target):
        """The disc places code at run address target can be, reached from the instruction at disc (run pc)."""
        here = disc + (target - pc)
        if target >> 13 == pc >> 13 and 0 <= here < len(self.image):
            return [here]                         # in its own page: the same overlay's bytes, whatever else runs there
        cands = self.by_run.get(target, [])
        same = [r["disc"] + target - r["run"] for r in cands if r["disc"] + target - r["run"] == here]
        if same:
            return same
        if cands:
            return sorted({r["disc"] + target - r["run"] for r in cands})
        if target >> 13 == pc >> 13 and 0 <= here < len(self.image):     # unfiled code in the same page
            return [here]
        return None

    def build(self):
        self.indirect_targets = sorted(d for d, r in self.entries.items() if r["run"] in self.taken)
        self.build_more(list(self.entries))
        self.resolve_tables()

    def build_more(self, todo):
        while todo:
            d = todo.pop()
            if d in self.node or not (0 <= d < len(self.image)):
                continue
            pc = self.pc_of[d]
            n, name, mode, ops, target = huc.decode(self.image, d, pc)
            self.node[d] = (pc, n, name, mode, target)
            if name is None:
                self.succ[d] = None
                continue
            out = []

            def go(t):
                places = self.resolve(d, pc, t)
                if places is None:
                    return False
                for p in places:
                    self.pc_of.setdefault(p, t)
                    out.append(p)
                    todo.append(p)
                return True

            known = True
            if name in ("rts", "rti", "brk"):
                pass
            elif name == "jmp" and mode == "abs":
                known = go(target)
            elif name == "jmp":
                out = ["INDIRECT"]
            elif name in ("jsr", "bsr"):
                callees = []
                before = len(out)
                if go(target):
                    callees = out[before:]
                    del out[before:]
                    self.calls[d] = callees
                else:
                    self.calls[d] = None
                self.pc_of.setdefault(d + n, pc + n)
                todo.append(d + n)
            else:
                if target is not None:
                    known = go(target)
                if name not in huc.ENDS:
                    self.pc_of.setdefault(d + n, pc + n)
                    out.append(d + n)
                    todo.append(d + n)
            self.succ[d] = out if known else None

    def resolve_tables(self):
        self.tables = {}                                  # disc of an indirect JMP -> its targets' discs, or None
        before = {}                                       # disc -> the decoded instruction that ends there
        for d, (pc, n, name, mode, target) in self.node.items():
            if name is not None and name not in huc.ENDS:
                before[d + n] = d
        self.stored = self.pointer_stores()
        patched = set()                                   # run addresses some STA abs writes (operands patched)
        for d, (pc, n, name, mode, target) in self.node.items():
            if name in ("sta", "stx", "sty", "stz") and mode == "abs":
                patched.add(self.image[d + 1] | (self.image[d + 2] << 8))
        callers = collections.defaultdict(list)           # callee disc -> discs of the JSRs to it
        for d, cs in self.calls.items():
            for c in cs or ():
                callers[c].append(d)
        ipl = next((r for r in self.routines if r["name"] == "IplStart"), None)
        for d, (pc, n, name, mode, target) in list(self.node.items()):
            if name == "jmp" and mode in ("ind", "iax"):
                if ipl and ipl["disc"] <= d < ipl["disc"] + 0x800 and mode == "ind":
                    # The boot loader's last jump: to the run address the disc's information block gives (sector 1,
                    # bytes 6-7), which the card left in zp $07-$08.
                    run = self.image[2048 + 6] | (self.image[2048 + 7] << 8)
                    self.tables[d] = [r["disc"] for r in self.by_run.get(run, ()) if r["run"] == run] or None
                elif mode == "iax" and (pc + 1 in patched or pc + 2 in patched):
                    self.tables[d] = self.inline_tables(d, pc, callers, before)
                else:
                    self.tables[d] = self.table_of(d, pc, mode, before)
        new = [t for ts in self.tables.values() if ts for t in ts if t not in self.node]
        self.build_more(new)                              # a table's targets are code too (all filed entries)

    def word_target(self, d, pc, w):
        """The code a table word w names, seen from code at disc d (run pc): this overlay's routine at w, or its
        unfiled code there; else, below $8000 (the kernel and RAM code, which no overlay replaces), every filed
        routine whose entry is w.  An overlay's table does not name another overlay's code."""
        here = d + (w - pc)
        if here in self.entries and self.entries[here]["run"] == w:
            return [here]
        if w >> 13 == pc >> 13 and here in self.node:
            return [here]
        if w < 0x8000:
            return [r["disc"] for r in self.by_run.get(w, ()) if r["run"] == w]
        return []

    def inline_tables(self, d, pc, callers, before):
        """A JMP (operand,X) whose operand the code writes: the dispatch that pulls its caller's return address into
        the operand (MenuStepDispatch) reads its table from the bytes after the caller's JSR.  The words there, after
        every JSR that reaches this code."""
        entry = d
        for _ in range(64):                               # back to the start of this straight-line code
            b = before.get(entry)
            if b is None:
                break
            entry = b
        out = []
        for e in [x for x in callers if x <= d and x >= entry] or [entry]:
            for s in callers.get(e, ()):
                spc = self.node[s][0]
                for i in range(64):
                    a = s + 3 + 2 * i
                    if a + 1 >= len(self.image):
                        break
                    out += self.word_target(s, spc, self.image[a] | (self.image[a + 1] << 8))
        return sorted(set(out)) or None

    def pointer_stores(self):
        """Words the code puts into a zero-page pointer with immediates (LDA #lo / STA zp ... LDA #hi / STA zp+1 in the
        same few instructions): zp -> [(disc of the store, word)]."""
        out = collections.defaultdict(list)
        img = self.image
        imm = {}                                          # disc of STA zp -> (zp, value) when the LDA before it is #imm
        for d, (pc, n, name, mode, target) in self.node.items():
            if name == "lda" and mode == "imm":
                nxt = self.node.get(d + n)
                if nxt and nxt[2] == "sta" and nxt[3] == "zp":
                    imm[d + n] = (img[d + n + 1], img[d + 1])
        for d, (zp, lo) in imm.items():
            for k in range(1, 16):
                e = imm.get(d + k)
                if e and e[0] == (zp + 1) & 0xFF:
                    out[0x2000 | zp].append((d, lo | (e[1] << 8)))
                    break
        return out

    def table_of(self, d, pc, mode, before):
        """The entries an indirect JMP can reach: the code its table's words name, read from the disc.  None when the
        table cannot be found (the coarse rule applies)."""
        img = self.image
        if mode == "iax":
            lo = img[d + 1] | (img[d + 2] << 8)
            hi, step = lo + 1, 2
        else:
            zp = img[d + 1] | (img[d + 2] << 8)
            loads, x = {}, d
            for _ in range(12):                       # back through the code before it: LDA tbl,Y / STA zp pairs
                x = before.get(x)
                if x is None:
                    break
                xpc, xn, xname, xmode, _t = self.node[x]
                if xname == "sta" and xmode == "zp":
                    y = before.get(x)
                    if y is not None and self.node[y][2] == "lda" and self.node[y][3] in ("aby", "abx"):
                        loads.setdefault(0x2000 | img[x + 1], img[y + 1] | (img[y + 2] << 8))
            if (zp & 0xFF00) != 0x2000:
                return None
            if zp not in loads or zp + 1 not in loads:
                # a pointer the code stores with immediates: those words, in this overlay (or every copy filed)
                words = [w for _, w in self.stored.get(zp, ())]
                out = []
                for w in sorted(set(words)):
                    out += self.word_target(d, pc, w)
                return sorted(set(out)) or None
            lo, hi = loads[zp], loads[zp + 1]
            step = 2 if hi == lo + 1 else 1
        if lo >> 13 != pc >> 13:
            return None                                # a table in another bank: which copy is loaded is not known
        base = d + (lo - pc)
        hbase = d + (hi - pc)
        if step == 2 and base in self.known_tables:    # the code map's own reading of this table, which knows its end
            out = []
            for w in self.known_tables[base]:
                out += self.word_target(d, pc, w)
            return sorted(set(out)) or None
        # The words that are code, up to the second in a row that is not (the table's end).  One that is not code is
        # passed over (an unused entry, as kind 0's often is).  More targets than the game uses only add reads.
        out, misses = [], 0
        for i in range(0, 128 * step, step):
            a, b = base + i, hbase + i
            if not (0 <= a < len(img) and 0 <= b < len(img)):
                break
            got = self.word_target(d, pc, img[a] | (img[b] << 8))
            misses = 0 if got else misses + 1
            if misses == 2:
                break
            out += got
        return sorted(set(out)) or None


def procedures(prog):
    """Each entry's own code: the instructions it reaches by branches, JMPs and the next instruction, a JSR's return
    place included and its callee not.  An indirect JMP, an RTS, an RTI and a BRK end it."""
    body = {}
    starts = set(d for d in prog.entries if d in prog.node)
    for cs in prog.calls.values():
        starts.update(c for c in cs or () if c in prog.node)
    # A JMP to routines' entries is a tail call: their code is theirs, entered with this routine's return.
    prog.tails = {}
    for d, (pc, n, name, mode, target) in prog.node.items():
        succ = prog.succ.get(d)
        if name == "jmp" and mode == "abs" and succ and all(x in starts for x in succ):
            prog.tails[d] = list(succ)
    for e in starts:
        seen, todo = set(), [e]
        while todo:
            d = todo.pop()
            if d in seen or d not in prog.node:
                continue
            seen.add(d)
            if d in prog.tails:
                continue
            succ = prog.succ.get(d)
            for s in succ or ():
                if s != "INDIRECT":
                    todo.append(s)
            if d in prog.calls:
                todo.append(d + prog.node[d][1])
        body[e] = seen
    return body


def drops_in(prog, e, body):
    """Whether entry e's own code can reach an RTS after pulling more than it pushed, or after TXS: an RTS that
    returns to its caller's caller (or anywhere)."""
    best = {}
    todo = [(e, 0)]
    while todo:
        d, depth = todo.pop()
        if d not in body or (d in best and best[d] <= depth):
            continue
        best[d] = depth
        name = prog.node[d][2]
        if name in ("pha", "phx", "phy", "php"):
            depth = min(depth + 1, 8)
        elif name in ("pla", "plx", "ply", "plp"):
            depth -= 1
        elif name == "txs":
            return True
        if name == "rts":
            if depth < 0:
                return True
            continue
        for s in prog.succ.get(d) or ():
            if s != "INDIRECT":
                todo.append((s, depth))
        if d in prog.calls:
            todo.append((d + prog.node[d][1], depth))
    return False


def code_map_tables():
    """The jump tables the code map read, in every memory it follows: table disc -> the words it took."""
    import codemap
    disc = codemap.Disc()
    maps = codemap.follow_all(disc, codemap.Memories(disc))
    out = collections.defaultdict(set)
    for m in maps.values():
        for d0, taken in m.tables.items():
            if d0 is not None:
                out[d0].update(w for w, _ in taken.values())
    return out


def analyse(routines, image, known_tables=None):
    prog = Program(routines, image, known_tables)
    body = procedures(prog)
    ents = sorted(body)
    coarse = [t for t in prog.indirect_targets if t in prog.node and t in body]

    def targets_of(d):
        if d in prog.tails:
            return prog.tails[d]
        ts = prog.tables.get(d)
        return [t for t in ts if t in body] if ts else coarse

    def lost_end(d):
        """An end that leaves to somewhere unknown: BRK, undecodable bytes or a jump that resolves to nothing.  (RTI
        is not: it hands A, X and Y to the interrupted code and takes the flags from the stack; see rti_live.)"""
        name = prog.node[d][2]
        return name in ("brk", None) or (prog.succ.get(d) is None and d not in prog.calls and name not in ("rts", "rti"))

    dropper = {e for e in ents if drops_in(prog, e, body[e])}

    # Summaries: use[e], what e may read before writing it (its ends reading nothing); kill[e], what it writes on
    # every path to an RTS.  An end to somewhere unknown, or a call to a routine that drops its return, reads all.
    use = {e: 0 for e in ents}
    kill = {e: ALL for e in ents}
    order = {e: sorted(body[e], reverse=True) for e in ents}

    def solve(e, rts_live, ind_live_of):
        """Backward liveness over e's code; rts_live at its RTSes; returns live at each node."""
        live = {}
        changed = True
        while changed:
            changed = False
            for d in order[e]:
                pc, n, name, mode, target = prog.node[d]
                if lost_end(d):
                    new = ALL
                elif name == "rti":
                    new = A | X | Y                     # what the interrupted code gets back; the flags come off the stack
                else:
                    uses, defs = effect(name, mode)
                    if name == "rts":
                        out = rts_live
                    elif d in prog.calls:
                        cs = prog.calls[d]
                        after = live.get(d + n, 0)
                        if cs is None or any(c in dropper for c in cs):
                            out = ALL
                        else:
                            out = 0
                            for c in cs:
                                out |= use[c] | (after & ~kill[c])
                    elif d in prog.tails:
                        out = ind_live_of(d)
                    else:
                        out = 0
                        for x in prog.succ.get(d) or ():
                            out |= ind_live_of(d) if x == "INDIRECT" else live.get(x, 0)
                    new = uses | (out & ~defs & ALL)
                if live.get(d) != new:
                    live[d] = new
                    changed = True
        return live

    def through(d, after_p):
        """Live at an indirect JMP: each target's reads, and what it leaves unwritten of what is live after."""
        out = 0
        for t in targets_of(d):
            out |= use[t] | (after_p & ~kill[t])
        return out

    def ind_kill(d):
        k = ALL
        for t in targets_of(d):
            k &= kill[t]
        return k

    for rnd in range(40):
        changed = False
        for e in ents:
            live = solve(e, 0, lambda d: through(d, 0))
            u = live.get(e, ALL)
            # must-write: forward over e's code, intersecting at joins
            k = must_write(prog, e, body[e], kill, dropper, ind_kill)
            if u != use[e] or k != kill[e]:
                use[e], kill[e] = u, k
                changed = True
        if not changed:
            break

    # What is live after each entry returns: the union, over the places it returns to, of what is live there.
    after = {e: 0 for e in ents}
    has_caller = {c for cs in prog.calls.values() if cs for c in cs}
    jumped = set()
    for d, succ in prog.succ.items():
        for x in succ or ():
            if x != "INDIRECT" and x in body:
                jumped.add(x)
    why = {}                                    # entry -> how its after first became everything (for explaining)
    for e in ents:
        if e not in has_caller and e not in jumped and prog.pc_of[e] not in prog.taken:
            after[e] = ALL                      # entered from nowhere the graph knows
            why[e] = ("root",)
    for e in ents:
        if e in dropper:
            after[e] = ALL
            why.setdefault(e, ("drops its return",))
        else:
            lost = [d for d in body[e] if lost_end(d)]
            if lost:
                after[e] = ALL
                why.setdefault(e, ("ends somewhere unknown", lost[0]))
    prog_live = {}
    for rnd in range(60):
        changed = False
        for p in ents:
            live = solve(p, after[p], lambda d: through(d, after[p]))
            prog_live[p] = live
            for d in body[p]:
                cs = prog.calls.get(d)
                if cs:
                    ret = live.get(d + prog.node[d][1], ALL)
                    for c in cs:
                        if after[c] | ret != after[c]:
                            after[c] |= ret
                            changed = True
                            if after[c] == ALL:
                                why.setdefault(c, ("returns to", d, p) if after[p] == ALL else ("read after its call", d, p))
                succ = prog.succ.get(d) or ()
                for x in (succ if d not in prog.tails else ()):   # code it branches or runs into that is another
                    if x != "INDIRECT" and x in body and x != p:   # entry's: that entry's RTSes return where p does
                        if after[x] | after[p] != after[x]:
                            after[x] |= after[p]
                            changed = True
                            if after[x] == ALL:
                                why.setdefault(x, ("run into from", p))
                if "INDIRECT" in succ or d in prog.tails:    # the table's (or tail call's) routines return where p does
                    for t in targets_of(d):
                        if after[t] | after[p] != after[t]:
                            after[t] |= after[p]
                            changed = True
                            if after[t] == ALL:
                                why.setdefault(t, ("dispatched by", p))
        if not changed:
            break
    prog.after = after
    prog.why = why
    prog.live = prog_live
    prog.body = body
    prog.dropper = dropper
    prog.use = use
    prog.kill = kill
    return prog


def must_write(prog, e, body, kill, dropper, ind_kill):
    """The registers written on every path from e's entry to each of its RTSes (ALL where no path ends)."""
    written = {e: 0}
    todo = [e]
    at_rts = ALL
    while todo:
        d = todo.pop()
        w = written[d]
        pc, n, name, mode, target = prog.node[d]
        if name is None:
            continue
        uses, defs = effect(name, mode)
        w2 = w | defs
        nxt = []
        if name == "rts":
            at_rts &= w
            continue
        if d in prog.calls:
            cs = prog.calls[d]
            k = ALL
            for c in cs or ():
                k &= kill[c]
            if cs is None or any(c in dropper for c in cs):
                k = 0
            nxt.append((d + n, w2 | k))
        if d in prog.tails:
            at_rts &= w2 | ind_kill(d)
            continue
        for x in prog.succ.get(d) or ():
            if x == "INDIRECT":
                at_rts &= w2 | ind_kill(d)
            elif x in body:
                nxt.append((x, w2))
        for x, wx in nxt:
            if x not in prog.node:
                continue
            if x not in written:
                written[x] = wx
                todo.append(x)
            elif written[x] & wx != written[x]:
                written[x] &= wx
                todo.append(x)
    return at_rts


def live_after(prog, r):
    """What a caller can read once routine r has returned."""
    return prog.after.get(r["disc"], ALL)


def main():
    import equiv
    routines, image = equiv.load_routines()
    prog = analyse(routines, image)
    by_name = {r["name"]: r for r in routines}
    for name in sys.argv[1:]:
        r = by_name[name]
        print(name, "read after:", mask_names(live_after(prog, r)), " reads at entry:", mask_names(prog.use[r["disc"]]),
              " always writes:", mask_names(prog.kill[r["disc"]]))


if __name__ == "__main__":
    main()
