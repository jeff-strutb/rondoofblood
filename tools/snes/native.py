#!/usr/bin/env python3
"""native.py -- stage 0's code as native 65816 for the SA-1: every bank, window and pointer resolved at build time.

    python3 tools/snes/native.py [--stats]

Reads codemap.py's map of one memory (stage00-R: the boot's scenes $04 and $06, Richter's $00 and the stage's
$10 and $12, with scene $12's overlay move of $251-$253 into bank $6C), and writes build/snes/native/game.s
(ca65, .p816) and build/snes/native/game.json. docs/rondo/snes/PLAN.md has the design; in short:

  - No MPRs at run time. codemap follows every path with the banks it has mapped; an instruction is translated
    once for every set of banks it is reached under that matters to it (the windows it, or anything it goes on
    to before they are mapped again, reads: "live" windows). TAM and TMA disappear: a TMA becomes the bank
    number codemap knows, a TAM only changes which translated copy runs next.
  - Every physical bank has a home fixed at build time (HOMES): bank $40 of BW-RAM holds work RAM and the
    kernel at their logical addresses, and the stage's most used window banks at theirs, so most operands need
    no change; other banks live in BW-RAM $41-$43 at the offset of the window they are read through.
  - Zero page and stack in the SA-1's I-RAM (D = $0000, S = $01xx); the data bank is $40.
  - Jumps through tables are rebuilt as tables of translated addresses; a jump through a pointer the code
    loaded from a table is a compare on the build-time list of that table's words.
  - Each routine that touches the PC Engine's hardware is not translated: its callers call a native routine
    of the same name (tools/snes/native/*.s) written from the routine's C.
"""
import collections
import inspect
import json
import os
import re
import sys
import textwrap
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import codemap  # noqa: E402
import asmbuild  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "native")
MEMORY = "stage00-R"
# Scene $12's overlay call moves sectors $251-$253 into bank $6C, which codemap's replay of the disc reads does not
# model; the original's RAM in the prologue (Beetle) has them there (PLAN.md, section 4).
# The copy is LoadSceneScript's op $81 (TII SceneCopyFrom, SceneCopyTo, $1400: $1400 bytes, MPR5 = base+4): bank $6C's
# $0000-$13FF; its $1400 on keeps scene $00's sector $1C3, as the original's RAM in the prologue has it (pcesnap's
# dump d16: every byte of $6C matches with $1400 bytes moved; with three whole sectors, $1400-$17FF did not).
MOVES = {0x6C: [(0, 0x251 * 2048, 0x1400)]}       # (bank offset, disc offset, bytes)
WINDOWS = range(1, 7)            # MPR1-6; MPR0 is I/O and MPR7 the card's ROM


def patch_codemap():
    """Map.body notes the state it follows each instruction with: self.nst[(disc, run, MPRs)] is the join of
    every St seen there (codemap keeps paths with different MPRs apart, so the MPRs are exact), and
    self.rtsd the RTSs that jump to an address the code pushed. codemap.py itself is not changed."""
    src = textwrap.dedent(inspect.getsource(codemap.Map.body))
    a1 = "        seen[k] = st\n"
    a2 = "            if pushed:"
    assert src.count(a1) == 1 and src.count(a2) == 1, "codemap.Map.body changed: an anchor is gone"
    src = src.replace(a1, a1 + "        _o = self.nst.get(k)\n        self.nst[k] = st if _o is None else _o.join(st)\n")
    src = src.replace(a2, "            if pushed:\n                self.rtsd.add((d, pc))", 1)
    a3 = "            if target >> 13 == pc >> 13:\n                self.go(work, target, s, (d0, pc0), d)"
    assert src.count(a3) == 1, "codemap.Map.body changed: the tail jump's anchor is gone"
    src = src.replace(a3, a3.replace("pc >> 13:", "pc >> 13 and (d + target - pc, target) not in SAVE_RESTORE_AT:"))
    ns = {}
    codemap.SAVE_RESTORE_AT = SAVE_RESTORE_AT
    exec(compile(src, codemap.__file__, "exec"), codemap.__dict__, ns)
    codemap.Map.body = ns["body"]
    effect = codemap.Map.effect

    def constant_loads(self, name, mode, ops, st):
        """A load from a bank the game never writes (WRITTEN: the stores the map reaches) reads the byte the
        memory holds: codemap then knows a bank or index the code takes from the stage's own data."""
        s = effect(self, name, mode, ops, st)
        if name in ("lda", "ldx", "ldy") and mode == "abs" and 0x4000 <= ops[0] < 0xE000:
            b = st.mpr[ops[0] >> 13]
            if b is not None and b not in WRITTEN and b != codemap.WORK:
                d, _ = self.place(ops[0], st.mpr)
                if d is not None:
                    setattr(s, name[2], self.disc.buf[d])
        return s
    codemap.Map.effect = constant_loads
    call = codemap.Map.call

    def native_call(self, d, pc, st, how):
        """The sound driver's calls (SAVE_RESTORE) map its banks and put the caller's back; they go native, so
        codemap does not follow them: they return with the caller's MPRs and may write any RAM."""
        if (d, pc) in SAVE_RESTORE_AT:
            key = (d, pc, st.mpr)
            self.entries.setdefault((d, pc), how)
            if self.caller is not None:
                self.graph[self.caller].add(key)
            self.bodies.setdefault(key, {})
            self.fns[key] = (st.mpr, codemap.ALL, ())
            return self.fns[key]
        return call(self, d, pc, st, how)
    codemap.Map.call = native_call
    orig = codemap.Map.__init__

    def init(self, *a, **k):
        orig(self, *a, **k)
        self.nst, self.rtsd = {}, set()
    codemap.Map.__init__ = init


SAVE_RESTORE = {"SoundCommand", "SoundStopAll", "SoundFrameTick"}
SAVE_RESTORE_AT = set()
SAVE_RESTORE_NAME = {}


# The scenes stage 0's memory holds, in the order the game loads them: the boot's $04 and $06 (KernelStart), then
# ModeEnding's stage entry: $05, and StageLoad's $00 (Richter), $10 and $12. codemap's stage00-R memory has the boot's
# and StageLoad's but not $05, which fills banks base+$10 and base+$11 ($78, $79: BlendStageTileRows's colour rows,
# read through MPR5-6 = $78-$79); with it, those two banks match the original's RAM in the prologue byte for byte
# (pcesnap's dump d16, build/snes/census/s0snap), where stage00-R's held 280 and 404 of their 8,192 bytes.
SCENES = [0x04, 0x06, 0x05, 0x00, 0x10, 0x12]


def stage_memory(mems):
    """Stage 0's memory: SCENES loaded in order over the kernel, then MOVES."""
    mem = mems.stack(SCENES)
    for bank, runs in MOVES.items():
        for off, disc, count in runs:
            a = mem.b[bank]
            for i in range(count):
                a[off + i] = disc + i
    return mem


def build_map():
    disc = codemap.Disc()
    for b in asmbuild.filed_pieces(disc.buf):
        if b["name"] in SAVE_RESTORE:
            SAVE_RESTORE_AT.add((b["disc"], b["run"]))
            SAVE_RESTORE_NAME[(b["disc"], b["run"])] = b["name"]
    mems = codemap.Memories(disc)
    mem = stage_memory(mems)
    kmpr = mems.kernel_mpr
    m = codemap.scene_map(disc, mem, MEMORY, kmpr, None)
    consts = {a: next(iter(v)) for a, v in m.gstores.items() if len(v) == 1 and None not in v}
    m = codemap.scene_map(disc, mem, MEMORY, kmpr, consts, m.table_limits())
    m.kept()
    return disc, mems, m


def join_mpr(a, b):
    return tuple(p if p == q else None for p, q in zip(a, b))


class Graph:
    """The translated program's nodes: (disc, run, MPRs) of every instruction in a kept body, with their
    successors as codemap follows them."""

    def __init__(self, disc, m):
        self.disc, self.m = disc, m
        reached = set()
        for k in m.keep:
            reached |= set(m.bodies.get(k, ()))
        self.reached = reached
        self.nodes = {k: st for k, st in m.nst.items() if (k[0], k[1]) in reached}
        self.missing = collections.Counter()
        self.succ = {}
        self.calls = {}             # node -> [callee entry nodes]
        for k in self.nodes:
            self.succ[k], self.calls[k] = self.successors(k)

    def dec(self, d, pc):
        return self.disc.decode(d, pc)

    def node(self, d, pc, mpr, why):
        if (d, pc) in SAVE_RESTORE_AT:
            return ("native", d, pc)
        k = (d, pc, tuple(mpr))
        if k not in self.nodes:
            self.missing[why] += 1
            return None
        return k

    def place(self, pc, mpr):
        return self.m.place(pc & 0xFFFF, mpr)[0]

    def post_mpr(self, k):
        d, pc, mpr = k
        n, name, mode, ops, target = self.dec(d, pc)
        if name != "tam":
            return mpr
        a = self.nodes[k].a
        out = list(mpr)
        for i in range(8):
            if ops[0] >> i & 1:
                out[i] = a if isinstance(a, int) else None
        return tuple(out)

    def successors(self, k):
        """([(kind, node)], [callee nodes]); kind: 'fall', 'branch', 'jump', 'cont' (after a call)."""
        d, pc, mpr = k
        st = self.nodes[k]
        n, name, mode, ops, target = self.dec(d, pc)
        out, calls = [], []
        after = self.post_mpr(k)
        pn = (pc + n) & 0xFFFF
        nd = d + n if pn >> 13 == pc >> 13 else self.place(pn, after)

        def tgt(t, mp):
            return d + t - pc if t >> 13 == pc >> 13 else self.place(t, mp)
        falls = name not in ("rts", "rti", "jmp", "bra", "brk")
        if name == "rts" and (d, pc) in self.m.rtsd:
            for t, how in self.m.rts_targets(st, pc):
                td = self.place(t, mpr)
                if td is not None:
                    c = self.node(td, t, mpr, "pushed return target")
                    if c:
                        calls.append(c)
            return out, calls
        if mode in ("rel", "zrel") and name != "bsr":
            taken = self.m.branch(name, st)
            if taken is not False:
                td = tgt(target, mpr)
                c = self.node(td, target, mpr, "branch target") if td is not None else None
                if c:
                    out.append(("branch", c))
            if taken is True:
                falls = False
        if name == "jmp" and mode == "abs" and target < 0xE000:
            td = tgt(target, mpr)
            if td is not None:
                c = self.node(td, target, mpr, "jump target")
                if c:
                    out.append(("jump", c))
        if name in ("jsr", "bsr") and target < 0xE000:
            td = self.place(target, mpr) if target >> 13 != pc >> 13 else d + target - pc
            if td is None:
                self.missing["call target unplaced"] += 1
                falls = False
            else:
                ck = (td, target, mpr)
                c = self.node(td, target, mpr, "callee")
                if c:
                    calls.append(c)
                if ck in self.m.consumed:
                    falls = False
                ex = self.m.fns.get(ck, (None,))[0]
                after = ex if ex is not None else mpr
                nd = d + n if pn >> 13 == pc >> 13 else self.place(pn, after)
        if name == "jmp" and mode in ("ind", "iax"):
            s = st.copy()
            for t in self.m.table(ops[0], mode, s, d, pc):
                td = self.place(t, mpr)
                if td is not None:
                    c = self.node(td, t, mpr, "table target")
                    if c:
                        calls.append(c)
        if falls:
            if nd is None:
                self.missing["falls into an unplaced window"] += 1
            else:
                c = self.node(nd, pn, after, "fall-through" if name not in ("jsr", "bsr") else "after a call")
                if c:
                    out.append(("fall" if name not in ("jsr", "bsr") else "cont", c))
        return out, calls


# ------------------------------------------------------------------------------------------- windows

def operand_windows(g, k):
    """The windows an instruction's data operand reads or writes through, and the windows a pointer it reads
    through may point into (every window but MPR0 and MPR7, unless the site is in POINTERS)."""
    d, pc, mpr = k
    n, name, mode, ops, target = g.dec(d, pc)
    w = set()
    if mode in ("abs", "abx", "aby") and name not in ("jmp", "jsr"):
        w.add(ops[0] >> 13)
        if mode != "abs":
            w.add(((ops[0] + 0xFF) & 0xFFFF) >> 13)
    if mode in ("ind", "iax"):
        w.add(ops[0] >> 13)
    if mode in ("izp", "izy", "izx"):
        w |= set(WINDOWS)
    if name in ("tst",) and mode in ("tab", "tax"):
        w.add(ops[1] >> 13)
    if name in ("tii", "tdd", "tin", "tia", "tai"):
        w |= {ops[0] >> 13, ops[1] >> 13}
    if name in ("tma",):
        w |= {i for i in range(8) if ops[0] >> i & 1}
    return w & set(WINDOWS)


def code_windows(g, k):
    """The windows a jump, call or fall-through out of the instruction is placed through (its target's bank)."""
    d, pc, mpr = k
    n, name, mode, ops, target = g.dec(d, pc)
    w = set()
    if target is not None and name in ("jsr", "jmp", "bsr") and mode == "abs" and target < 0xE000 and \
            target >> 13 != pc >> 13:
        w.add(target >> 13)
    if ((pc + n) & 0xFFFF) >> 13 != pc >> 13:
        w.add(((pc + n) & 0xFFFF) >> 13)
    return w & set(WINDOWS)


def tam_defs(g, k):
    d, pc, mpr = k
    n, name, mode, ops, target = g.dec(d, pc)
    if name != "tam":
        return set()
    return {i for i in WINDOWS if ops[0] >> i & 1}


def liveness(g):
    """live[node]: the windows whose bank the node's translation, or the code it goes on to, depends on."""
    use = {k: operand_windows(g, k) | code_windows(g, k) for k in g.nodes}
    defs = {k: tam_defs(g, k) for k in g.nodes}
    preds = collections.defaultdict(set)
    for k in g.nodes:
        for _, s in g.succ[k]:
            preds[s].add(k)
        for c in g.calls[k]:
            preds[c].add(k)
    live = {k: set(use[k]) for k in g.nodes}
    live = collections.defaultdict(set, live)        # a native routine's marker: no window of the caller
    work = list(g.nodes)
    while work:
        k = work.pop()
        new = set(use[k])
        for kind, s in g.succ[k]:
            new |= live[s] - defs[k]
        for c in g.calls[k]:
            new |= live[c]
        if new != live[k]:
            live[k] = new
            work += preds[k]
    return live


def nkey(k):
    return (k[0], k[1], tuple(-1 if b is None else b for b in k[2]))


def proj(k, live):
    return tuple(k[2][w] if w in live[k] else "*" for w in range(8))


# ------------------------------------------------------------------------------------------- stats

def stats(disc, m, g, live):
    print(f"{MEMORY}: {len(g.reached)} instructions, {len(g.nodes)} nodes (one per instruction and MPRs)")
    print("  successors codemap did not follow:", dict(g.missing))
    copies = {}
    for k in g.nodes:
        copies.setdefault((k[0], k[1]), set()).add(proj(k, live))
    tot = sum(len(v) for v in copies.values())
    print(f"  translated copies after keeping only the live windows: {tot} "
          f"({tot / len(copies):.2f} per instruction)")
    print("   copies per instruction:", sorted(collections.Counter(len(v) for v in copies.values()).items()))
    unk = collections.Counter()
    for k in g.nodes:
        p = proj(k, live)
        for w in operand_windows(g, k) | code_windows(g, k):
            if p[w] is None:
                unk[w] += 1
    print("  nodes that read a window whose bank codemap does not know:", dict(unk))
    banks = collections.Counter()
    for k in g.nodes:
        d, pc, mpr = k
        n, name, mode, ops, target = g.dec(d, pc)
        if mode in ("abs", "abx", "aby") and name not in ("jmp", "jsr") and 0x8000 <= ops[0] < 0xE000:
            banks[(ops[0] >> 13, mpr[ops[0] >> 13])] += 1
    print("  absolute operands in windows 4-6 by (window, bank):", banks.most_common(30))



# ------------------------------------------------------------------------------------------- homes

# Bank $40 of BW-RAM: work RAM and the kernel at their logical addresses, and the banks of the stage's most used
# window state (Richter's code and the stage overlay: MPR4-6 = $6B, $6D, $6E) at theirs. The game writes only
# work RAM, the kernel's bank $6A and $6E (measured from every store the map reaches: native.py --stores), so
# every other bank is read only and lives in ROM, as often as the windows it is read through need.
BW40 = {0xF8: 0x2000, 0x69: 0x4000, 0x6A: 0x6000, 0x6B: 0x8000, 0x6D: 0xA000, 0x6E: 0xC000}
WRITTEN = {0xF8, 0x6A, 0x6E}
import layout  # noqa: E402
ROM_LAYOUT_FIRST = layout.ROM_LAYOUT_FIRST   # the read-only banks, each at the offset of a window it is read at
LONG_OPS = {"lda", "sta", "ora", "and", "eor", "adc", "cmp", "sbc"}
SETS_NZ = {"lda", "ldx", "ldy", "and", "ora", "eor", "adc", "sbc", "cmp", "cpx", "cpy", "inc", "dec", "asl",
           "lsr", "rol", "ror", "bit"}
STORES = {"sta", "stx", "sty", "stz"}
READS_NZ = {"lda", "ldx", "ldy", "and", "ora", "eor", "adc", "sbc", "cmp", "cpx", "cpy", "inc", "dec", "inx",
            "iny", "dex", "dey", "asl", "lsr", "rol", "ror", "tax", "tay", "txa", "tya", "tsx", "pla", "plx",
            "ply", "plp", "rti", "tst", "bit", "cla", "clx", "cly"}
SETS = {"N": READS_NZ - {"trb", "tsb", "cla", "clx", "cly"}, "Z": (READS_NZ | {"trb", "tsb"}) - {"cla", "clx", "cly"},
        "V": {"adc", "sbc", "clv", "plp", "rti", "tst"},
        "C": {"adc", "sbc", "cmp", "cpx", "cpy", "asl", "lsr", "rol", "ror", "clc", "sec", "plp", "rti"}}
READERS = {"N": {"bmi", "bpl", "php"}, "Z": {"beq", "bne", "php"}, "V": {"bvc", "bvs", "php"},
           "C": {"bcc", "bcs", "adc", "sbc", "rol", "ror", "php"}}
BRANCH = {"bpl": "bmi", "bmi": "bpl", "bvc": "bvs", "bvs": "bvc", "bcc": "bcs", "bcs": "bcc", "bne": "beq",
          "beq": "bne"}


class Homes:
    """Where each physical bank lives, by the window it is read through: (SNES bank, 16-bit base)."""

    def __init__(self):
        self.slots = []              # ROM layout banks: {window: PCE bank}
        self.at = {}                 # (PCE bank, window) -> index into slots
        self.states = {}             # (w4, w5, w6) -> index of a ROM bank holding all three at their windows

    def home(self, bank, w):
        if bank in BW40 and (BW40[bank] == w << 13 or bank in WRITTEN):
            return 0x40, BW40[bank]
        k = (bank, w)
        if k not in self.at:
            for i, sl in enumerate(self.slots):
                if w not in sl:
                    sl[w] = bank
                    self.at[k] = i
                    break
            else:
                self.slots.append({w: bank})
                self.at[k] = len(self.slots) - 1
        return ROM_LAYOUT_FIRST + self.at[k], w << 13

    def state_bank(self, banks, low=None):
        """A ROM bank holding the read-only banks (w4, w5, w6) at $8000, $A000 and $C000 ("*": a window not
        read), and low's {window: bank} (MPR2-3) at theirs; None if one of them is written (its one home is in
        bank $40) or not known."""
        want = {4 + j: b for j, b in enumerate(banks) if b != "*"}
        want.update(low or {})
        if None in want.values() or any(b in WRITTEN for b in want.values()):
            return None
        key = tuple(sorted(want.items()))
        if key not in self.states:
            for i, sl in enumerate(self.slots):
                if all(sl.get(w) in (None, b) for w, b in want.items()):
                    break
            else:
                self.slots.append({})
                i = len(self.slots) - 1
            for w, b in want.items():
                self.slots[i][w] = b
                self.at.setdefault((b, w), i)
            self.states[key] = i
        return ROM_LAYOUT_FIRST + self.states[key]


# What the pointer at an indirect site can point into, by routine and zero page pointer: windows 1-3 (work RAM,
# the kernel) are "near", 4-6 "far". Read from the routine's assembly and header, and the tables the pointer is
# loaded from (codemap: the table, the disc's words in it); sites not listed can point anywhere.
POINTERS = {
    ("LoadStageEntry", 0x00): {4},          # StageEntryRecords ($9BC2 in stage 0) -> records at $9Bxx
    ("ExpandStageLists", 0x00): {4},        # StageListRecords ($9B98) -> $9AF7, $9B1E
    ("ExpandStageLists", 0x02): {3},        # the destination: SaveBuffer, $7D00-$7FFF
    ("ExpandStageVramRuns", 0x00): {4},     # the table at $9BA0 -> $9BA8...
    ("TerrainLookupB", 0x0C): {6},          # TerrainProbeTablesB ($C11F) -> $C13B...
    ("TerrainLookupAltB", 0x0C): {6},
    ("ScreenMapAt", 0x00): {1},             # $3Dxx: the level map in work RAM
    ("StageLoad", 0x0A): {3},               # StageScenes / StageScenesSecret, in the kernel's $74xx
    ("BitmapBitShifted", 0x0C): {5},        # SelectBlockTables: $AAAC + 8 x block
    ("DrawBlockColumn", 0x04): {5, 6},      # SelectBlockTables: $A9EC + 64 x block (past $C000 from block 88)
    ("DrawBlockRow", 0x04): {5, 6},
    # the sprite table writer's object list ($12), sprite set's frame table ($00) and frame description ($10):
    # read through MPR3-5 as the frame interrupt maps them (base+0, base+$0A, base+7; CENSUS.md, spritedefs.py
    # reads every stage's frames through those three), never MPR6 nor below $6000. In stage 0: ObjectListTable
    # ($81B5) holds $81BF-$835F; SpriteSetTable ($81A3) $604E-$AAC4 (set 2 none); every frame pointer of the sets'
    # tables (bounded as spritedefs.py bounds them) $612E-$9F15, and every (set, frame) objects held in 65 dumps
    # of the cart's first 3,000 frames points into $6000-$BFFF
    ("loose_0261_000", 0x12): {3, 4, 5},
    ("loose_0261_000", 0x00): {3, 4, 5},
    ("loose_0261_000", 0x10): {3, 4, 5},
}


# ------------------------------------------------------------------------------------------- data bank runs

_LABEL = re.compile(r"^(\w+):$")
_IDENT = re.compile(r"[A-Za-z_]\w*")
_DB_FREE_OPS = {"lda", "ldx", "ldy", "sta", "stx", "sty", "stz", "adc", "sbc", "and", "ora", "eor", "cmp", "cpx",
                "cpy", "bit", "inc", "dec", "asl", "lsr", "rol", "ror", "tsb", "trb"}
_IMPLIED = {"inx", "iny", "dex", "dey", "tax", "tay", "txa", "tya", "txy", "tyx", "tsx", "txs", "clc", "sec",
            "cld", "clv", "sei", "cli", "pha", "pla", "phx", "plx", "phy", "ply", "php", "plp", "xba", "nop",
            "rep", "sep", "tcd", "tdc", "tcs", "tsc"}


def referenced_labels(lines):
    """Every name an emitted line uses as an operand (branch, jump, call, table word, export): the labels that are
    entered other than by falling into them."""
    refs = set()
    for ln in lines:
        t = ln.split(";", 1)[0].strip()
        if not t or _LABEL.match(t):
            continue
        parts = t.split(None, 1)
        if len(parts) > 1:
            refs.update(_IDENT.findall(parts[1]))
    return refs


def _db_free(text, refs):
    """A line that neither depends on the data bank nor leaves straight-line code: an unreferenced label, an
    implied or immediate instruction, one through the direct page (z:), a long address (f:), the stack (,s)."""
    t = text.split(";", 1)[0].strip()
    if not t:
        return True
    m = _LABEL.match(t)
    if m:
        return m.group(1) not in refs
    if "*" in t:
        return False
    parts = t.split(None, 1)
    op = parts[0]
    if len(parts) == 1 or parts[1] == "a":
        return op in _IMPLIED or op in ("asl", "lsr", "rol", "ror", "inc", "dec")
    arg = parts[1]
    if op in ("rep", "sep"):
        return True
    if op not in _DB_FREE_OPS:
        return False
    return arg.startswith("#") or arg.startswith("z:") or arg.startswith("f:") or arg.endswith(",s")


def _straight(text, refs):
    """A line between a data bank switch and its return: data bank free, or an instruction reading through the
    switched bank (absolute, or a pointer), not a jump, call or branch."""
    if _db_free(text, refs):
        return True
    t = text.split(";", 1)[0].strip()
    if _LABEL.match(t) or "*" in t:
        return False
    parts = t.split(None, 1)
    return len(parts) == 2 and parts[0] in _DB_FREE_OPS and (parts[1].startswith("a:") or parts[1].startswith("("))


def db_runs(lines, refs, count):
    """The data bank kept across straight-line code between two reads through the same ROM bank: with_db's
    return to bank $40 after the first ("pea $4040, plb, plb") and its switch before the second ("pea $BBBB, plb,
    plb") dropped when every line between them is data bank free (_db_free). The two dropped PLBs set N and Z only
    where with_db found those flags not live (a live N/Z has PHP/PLP around them, which is not matched)."""
    txt = lambda i: lines[i][0].split(";", 1)[0].strip()
    changed = True
    while changed:
        changed = False
        i = 0
        while i + 2 < len(lines):
            if not (txt(i) == "pea $4040" and txt(i + 1) == "plb" and txt(i + 2) == "plb") or txt(i - 1) == "php":
                i += 1
                continue
            p = i - 1                                   # back to the switch into the bank
            while p >= 2 and _straight(lines[p][0], refs):
                p -= 1
            p -= 2
            if not (p >= 0 and txt(p).startswith("pea $") and txt(p) != "pea $4040" and txt(p + 1) == "plb" and
                    txt(p + 2) == "plb"):
                i += 1
                continue
            bank = txt(p)
            j = i + 3                                   # on to the next switch, into the same bank
            while j < len(lines) and _db_free(lines[j][0], refs) and not txt(j).startswith("pea"):
                j += 1
            if j + 3 < len(lines) and txt(j) == bank and txt(j + 1) == "plb" and txt(j + 2) == "plb" and \
                    txt(j + 3) != "plp":
                del lines[j:j + 3]
                del lines[i:i + 3]
                count["data bank kept between two reads"] += 1
                changed = True
                continue
            i += 1
    return lines


# ------------------------------------------------------------------------------------------- hardware

def hw_insn(name, mode, ops):
    """An instruction that touches the PC Engine's hardware (its I/O page, the VDC's ST0-2, a block move to or
    from a port, a return from interrupt)."""
    if name in ("st0", "st1", "st2", "rti"):
        return True
    if mode in ("abs", "abx", "aby") and name not in ("jmp", "jsr") and ops[0] < 0x2000:
        return True
    if name in ("tii", "tdd", "tin", "tia", "tai") and (ops[0] < 0x2000 or ops[1] < 0x2000):
        return True
    if name == "tst" and mode in ("tab", "tax") and ops[1] < 0x2000:
        return True
    return False


def owners(disc, reached):
    """{disc offset: (routine name, entry disc offset)} for every reached instruction; reached code no filed
    routine holds is named by where its contiguous run starts."""
    out = {}
    for b in asmbuild.filed_pieces(disc.buf):
        off = 0
        for ln in b["text"].split("\n"):
            if ln.startswith("    "):
                out[b["disc"] + off] = (b["name"], b["disc"])
                off += disc.decode(b["disc"] + off, b["run"] + off)[0]
    runs = sorted(reached)
    last = None
    for d, pc in runs:
        if d in out:
            last = None
            continue
        if last is not None and last[1] == d:
            out[d] = last[0]
        else:
            out[d] = ("loose_%04X_%03X" % (d // 2048, d % 2048), d)
        last = (out[d], d + disc.decode(d, pc)[0])
    return out


def scan_natives():
    """Labels the hand-written native routines define (tools/snes/native/*.s), and the native labels they
    import from each other (a stub stands in for one not written yet)."""
    have, wanted = set(), set()
    nd = os.path.join(HERE, "native")
    for f in sorted(os.listdir(nd)) if os.path.isdir(nd) else ():
        if f.endswith(".s") or f.endswith(".inc"):
            for ln in open(os.path.join(nd, f)):
                mm = re.match(r"(Native_\w+|Bios_\w+):", ln)
                if mm:
                    have.add(mm.group(1))
                if ln.startswith(".import"):
                    wanted |= set(re.findall(r"\b(Native_\w+|Bios_\w+)", ln))
    return have, wanted


# ------------------------------------------------------------------------------------------- emission

class Emitter:
    def __init__(self, disc, m, g, live):
        self.disc, self.m, self.g, self.live = disc, m, g, live
        self.own = owners(disc, g.reached)
        self.homes = Homes()
        self.sids = {}
        self.count = collections.Counter()
        self.errors = []
        self.traps = []              # (id, why, where)
        self.natives_used = {}       # native label -> why
        hwr = set()
        self.splice_at = {}
        self.spliced = set()
        for d0, d1, run1, lab in SPLICES:
            self.splice_at[d0] = (d1, run1, lab)
            self.spliced |= set(range(d0, d1))
        for k in g.nodes:
            n, name, mode, ops, target = g.dec(k[0], k[1])
            if hw_insn(name, mode, ops) and k[0] not in self.spliced:
                hwr.add(self.own[k[0]][0])
        self.hw = hwr | FORCE_NATIVE
        self.mpr_saves, self.dropped = self.find_mpr_saves()
        self.have, wanted = scan_natives()
        for lab in wanted:
            self.natives_used.setdefault(lab, "a native routine's call")

    def find_mpr_saves(self):
        """The game's MPR save bytes (the merger's ruling 2: PC Engine hardware state, not game state): RAM bytes a TMA
        is stored into (TMA, then STA abs) and that nothing reads but an LDA straight into a TAM. A TMA whose bank
        codemap does not know, stored into one of them, emits nothing, and so does its store: nothing in the game
        reads the byte, and the TAM that would is no more (a translated copy is chosen at build time)."""
        g = self.g
        stored, reads = collections.defaultdict(set), collections.defaultdict(set)
        for k in g.nodes:
            n, name, mode, ops, target = g.dec(k[0], k[1])
            nxt = [s for kind, s in g.succ[k] if kind == "fall" and s[0] != "native"]
            if name == "tma" and len(nxt) == 1:
                n2, name2, mode2, ops2, _ = g.dec(nxt[0][0], nxt[0][1])
                if name2 == "sta" and mode2 == "abs":
                    stored[ops2[0]].add(nxt[0])
            if mode in ("abs", "abx", "aby") and name not in ("jmp", "jsr") and name not in STORES:
                tam_next = False
                if name == "lda" and mode == "abs" and len(nxt) == 1:
                    tam_next = g.dec(nxt[0][0], nxt[0][1])[1] == "tam"
                reads[ops[0]].add(tam_next)
        saves = {a for a in stored if reads.get(a, set()) <= {True}}
        dropped = set()
        for k in g.nodes:
            n, name, mode, ops, target = g.dec(k[0], k[1])
            if name != "tma":
                continue
            b = k[2][[i for i in range(8) if ops[0] >> i & 1][0]]
            nxt = [s for kind, s in g.succ[k] if kind == "fall" and s[0] != "native"]
            if b is None and len(nxt) == 1:
                n2, name2, mode2, ops2, _ = g.dec(nxt[0][0], nxt[0][1])
                if name2 == "sta" and mode2 == "abs" and ops2[0] in saves:
                    dropped |= {k, nxt[0]}
        return saves, dropped

    # ---- names
    def sid(self, k):
        p = proj(k, self.live)
        if p not in self.sids:
            self.sids[p] = len(self.sids)
        return self.sids[p]

    def label(self, k):
        return "N%06X_%04X_%d" % (k[0], k[1], self.sid(k))

    def native_of(self, k):
        """The native routine a jump or call to node k goes to, if k is in a hardware routine; else None."""
        if k[0] == "native":
            lab = "Native_" + SAVE_RESTORE_NAME[(k[1], k[2])]
            self.natives_used.setdefault(lab, "%04X:%03X run %04X" % (k[1] // 2048, k[1] % 2048, k[2]))
            return lab
        name, entry = self.own[k[0]]
        if name not in self.hw:
            return None
        lab = "Native_" + name if k[0] == entry else "Native_%s_%04X" % (name, k[1])
        self.natives_used.setdefault(lab, "%04X:%03X run %04X" % (k[0] // 2048, k[0] % 2048, k[1]))
        return lab

    def target(self, k):
        nat = self.native_of(k)
        return nat if nat else self.label(k)

    def trap(self, why, k):
        i = len(self.traps) + 1
        self.traps.append((i, why, "%04X:%03X %04X %s" % (k[0] // 2048, k[0] % 2048, k[1], self.own[k[0]][0])))
        self.count["trap: " + why.split(":")[0]] += 1
        return [("jsl NativeTrap", 4), (".word %d" % i, 2)]

    # ---- flags
    def flags_live(self, k, flags):
        """Whether any of flags can be read after node k before every path sets it (calls and returns: yes)."""
        seen = set()
        work = [(s, set(flags), 0) for kind, s in self.g.succ[k] if kind != "cont"]
        n, name, mode, ops, target = self.g.dec(k[0], k[1])
        if name in ("jsr", "bsr", "rts", "rti") or (name == "jmp" and mode != "abs") or not self.g.succ[k]:
            return True
        while work:
            at, fl, depth = work.pop()
            if depth > 40 or at[0] == "native":
                return True
            if (at, frozenset(fl)) in seen:
                continue
            seen.add((at, frozenset(fl)))
            n, name, mode, ops, target = self.g.dec(at[0], at[1])
            if any(name in READERS[f] for f in fl):
                return True
            if name in ("rts", "rti", "jsr", "bsr", "brk") or (name == "jmp" and mode != "abs"):
                return True
            if name[:3] in ("bbr", "bbs") or (name == "jmp" and self.native_of(at)):
                return True
            fl2 = {f for f in fl if not (name in SETS[f] and not (name == "bit" and mode == "imm" and f in "NV"))}
            if not fl2:
                continue
            nxt = [s for kind, s in self.g.succ[at] if kind != "cont"]
            if not nxt:
                return True
            for s in nxt:
                work.append((s, fl2, depth + 1))
        return False

    # ---- a data bank switch around one instruction
    def with_db(self, k, sb, insn, name):
        sw = [("pea $%02X%02X" % (sb, sb), 3), ("plb", 1), ("plb", 1)]
        back = [("pea $4040", 3), ("plb", 1), ("plb", 1)]
        nz = self.flags_live(k, "NZ")
        if name in SETS_NZ and name not in ("bit",):
            return sw + insn + ([("php", 1)] + back + [("plp", 1)] if nz else back)
        if nz or name in ("bit", "tsb", "trb"):
            return [("php", 1)] + sw + [("plp", 1)] + insn + [("php", 1)] + back + [("plp", 1)]
        return sw + insn + back

    # ---- the program
    def run(self):
        g = self.g
        units = collections.OrderedDict()
        rep = {}
        for k in sorted(g.nodes, key=nkey):
            name = self.own[k[0]][0]
            if name in self.hw:
                continue
            lab = self.label(k)
            if lab in rep:
                # the same instruction under banks that differ only in windows it does not depend on: one copy.
                # Its successors must be the same copies too.
                r = rep[lab]
                mine = sorted((kind, self.target(x)) for kind, x in g.succ[k]) + \
                    sorted(self.target(x) for x in g.calls[k])
                theirs = sorted((kind, self.target(x)) for kind, x in g.succ[r]) + \
                    sorted(self.target(x) for x in g.calls[r])
                if mine != theirs:
                    self.errors.append("copies of %s go on to different copies: %s / %s" % (lab, mine, theirs))
                continue
            rep[lab] = k
            units.setdefault(name, []).append(k)
        self.pushed = self.find_pushed_returns()
        out = [".p816", ".a8", ".i8", ".smart -", '.include "native.inc"', '.segment "GAME"']
        sizes = collections.Counter()
        self.tables = []
        made = []
        for name, ks in units.items():
            order = self.layout(name, ks)
            made.append((name, self.unit(order)))
        tail = self.emit_tables() + self.exports()
        refs = referenced_labels([ln for _, lines in made for ln, _ in lines] + tail)
        for name, lines in made:
            lines = db_runs(lines, refs, self.count)
            sizes[name] = sum(s for _, s in lines)
            out.append("; ---- " + name)
            out += [ln for ln, _ in lines]
        out += tail
        stubs = self.stubs()
        homes = ["; homes.inc -- generated by native.py: the ROM homes of the banks the native routines read",
                 "; (Home_<bank>_<window>: the address of the bank's first byte, read through that window)."]
        for b, w in NATIVE_HOMES:
            sb, base = self.homes.home(b, w)
            homes.append("Home_%02X_%d = $%02X%04X" % (b, w, sb, base))
        for nm, banks in NATIVE_STATES.items():
            homes.append("State_%s = $%02X       ; MPR4-6 %s" % (nm, self.homes.state_bank(banks), banks))
        with open(os.path.join(OUT, "homes.inc"), "w") as f:
            f.write("\n".join(homes) + "\n")
        # native SNES addressing (ANALYSIS-NATIVE.md 2b): the overlays' data in OVL; PCE(bank, address) its SNES
        # address for the hand-ported routines, and the map for the checks
        with open(os.path.join(OUT, "ovl.inc"), "w") as f:
            f.write("; ovl.inc -- generated by native.py: the overlays' data at fixed SNES places (layout.OVL)\n"
                    "OVL = $%06X\n.define PCE(bank, addr) (OVL + ((bank) - $%02X) * $2000 + ((addr) & $1FFF))\n"
                    "MAPDATA = $%06X ; the stage's blocks as SNES BG1 entries, PC Engine banks %s (layout.py)\n"
                    "COLOURRECS = $%06X ; the colour records, BGR555: the overlay's, then the kernel's ($104 each)\n" % (
                        layout.OVL, layout.OVL_FIRST, layout.MAPDATA,
                        ", ".join("$%02X" % b for b in layout.MAPDATA_BANKS), layout.COLOURRECS_SNES))
        with open(os.path.join(OUT, "ovl.json"), "w") as f:
            json.dump({"%02X" % b: "%06X" % layout.ovl_address(b, 0) for b in
                       range(layout.OVL_FIRST, layout.OVL_FIRST + layout.OVL_COUNT)}, f, indent=1)
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, "game.s"), "w") as f:
            f.write("\n".join(out) + "\n")
        with open(os.path.join(OUT, "stubs.s"), "w") as f:
            f.write(stubs)
        info = {"memory": MEMORY, "nodes": len(g.nodes), "units": len(units), "bytes": sum(sizes.values()),
                "counts": dict(self.count), "errors": self.errors, "traps": self.traps,
                "hardware_routines": sorted(self.hw), "mpr_saves": ["%04X" % a for a in sorted(self.mpr_saves)], "natives_used": self.natives_used,
                "natives_missing": sorted(set(self.natives_used) - self.have),
                "rom_layout": [{("%d" % w): "%02X" % b for w, b in sorted(sl.items())} for sl in self.homes.slots],
                "states": {" ".join("MPR%d=%02X" % wb for wb in k): "%02X" % (ROM_LAYOUT_FIRST + v) for k, v in
                           self.homes.states.items()},
                "sizes": dict(sizes.most_common())}
        with open(os.path.join(OUT, "game.json"), "w") as f:
            json.dump(info, f, indent=1, sort_keys=True)
        print(f"{MEMORY}: {len(g.nodes)} nodes in {len(units)} units -> {info['bytes']:,} B of 65816; "
              f"{len(self.hw)} hardware routines go native ({len(info['natives_missing'])} not written yet); "
              f"{len(self.traps)} traps; {len(self.errors)} errors")
        for kk, v in sorted(self.count.items(), key=lambda kv: -kv[1]):
            print(f"  {v:6}  {kk}")
        return info

    def layout(self, name, ks):
        """Emission order: chains of fall-throughs from the routine's entries, then the rest."""
        bylab = {self.label(k): k for k in ks}
        fall = {}
        for k in ks:
            for kind, s in self.g.succ[k]:
                if kind in ("fall", "cont") and s[0] != "native" and self.label(s) in bylab:
                    fall[k] = bylab[self.label(s)]
        has_pred = set(fall.values())
        starts = sorted([k for k in ks if k not in has_pred], key=lambda k: (self.sid(k), nkey(k)))
        order, done = [], set()
        for st in starts + sorted(ks, key=lambda k: (self.sid(k), nkey(k))):
            cur = st
            while cur is not None and cur not in done:
                order.append(cur)
                done.add(cur)
                cur = fall.get(cur)
        return order

    def unit(self, order):
        lines = []
        for i, k in enumerate(order):
            d, pc, mpr = k
            n, name, mode, ops, target = self.g.dec(d, pc)
            if d in self.splice_at:
                d1, run1, lab = self.splice_at[d]
                after = (d1, run1, mpr)
                lines.append(("%s:" % self.label(k), 0))
                if lab in SCRIPT_BANK:
                    lines += [("    " + t, sz) for t, sz in self.script_bank(k)]
                lines.append(("    jsr %s ; a hardware act of this routine, native (SPLICES)" % lab, 3))
                if after in self.g.nodes:
                    lines.append(("    jmp %s" % self.target(after), 3))
                else:
                    lines += [("    " + t, sz) for t, sz in self.trap("after a native splice: not followed", k)]
                self.count["splice: native"] += 1
                continue
            if d in self.spliced:
                continue
            lines.append(("%s:" % self.label(k), 0))
            for text, size in self.insn(k, n, name, mode, ops, target):
                lines.append(("    " + text, size))
            nxt = [s for kind, s in self.g.succ[k] if kind in ("fall", "cont")]
            following = order[i + 1] if i + 1 < len(order) else None
            if nxt and (following is None or self.target(nxt[0]) != self.label(following)):
                lines.append(("    jmp %s" % self.target(nxt[0]), 3))
                self.count["fall-through jump"] += 1
            elif not nxt and name not in ("rts", "rti", "jmp", "bra", "brk") and not (
                    name in ("jsr", "bsr") and (d, pc, mpr) and self.consumed_call(k)) and \
                    not any(kind in ("branch",) for kind, _ in self.g.succ[k] if name == "bra"):
                if not self.never_falls(k, name, mode):
                    lines += [("    " + t, s) for t, s in self.trap("falls into code the map does not reach", k)]
        return self.relax(lines)

    def consumed_call(self, k):
        d, pc, mpr = k
        n, name, mode, ops, target = self.g.dec(d, pc)
        if target is None or target >= 0xE000:
            return False
        td = self.g.place(target, mpr) if target >> 13 != pc >> 13 else d + target - pc
        return (td, target, mpr) in self.m.consumed

    def never_falls(self, k, name, mode):
        if mode in ("rel", "zrel") and name != "bsr":
            return self.m.branch(name, self.g.nodes[k]) is True
        return False

    def relax(self, lines):
        pos, at = {}, 0
        for text, size in lines:
            if text.endswith(":") and not text.startswith(" "):
                pos[text[:-1]] = at
            at += size
        # distances measured with every @BR at its long size: shortening one only brings others closer
        out, at = [], 0
        for text, size in lines:
            mm = re.match(r"    @BR (\w+) (\w+)$", text)
            if mm:
                op, tl = mm.groups()
                if tl in pos and -120 < pos[tl] - (at + 2) < 120:
                    out.append(("    %s %s" % (op, tl), 2))
                    self.count["branch short"] += 1
                else:
                    out.append(("    %s *+5" % BRANCH[op], 2))
                    out.append(("    jmp %s" % tl, 3))
                    self.count["branch over a jump"] += 1
                at += size
                continue
            out.append((text, size))
            at += size
        return out

    def find_pushed_returns(self):
        """LDA #hi, PHA, LDA #lo, PHA: a return address the code pushes for a later RTS (the address less one):
        the immediates become the translated target's address less one."""
        out = {}
        for k in self.g.nodes:
            seq = [k]
            for _ in range(3):
                nx = [s for kind, s in self.g.succ[seq[-1]] if kind == "fall"]
                if len(nx) != 1:
                    break
                seq.append(nx[0])
            if len(seq) != 4:
                continue
            dd = [self.g.dec(x[0], x[1]) for x in seq]
            if [x[1] for x in dd] != ["lda", "pha", "lda", "pha"] or dd[0][2] != "imm" or dd[2][2] != "imm":
                continue
            t = ((dd[0][3][0] << 8) | dd[2][3][0]) + 1
            d, pc, mpr = k
            td = d + t - pc if t >> 13 == pc >> 13 else self.g.place(t, mpr)
            tk = (td, t, mpr)
            if tk not in self.g.nodes:
                continue
            out[seq[0]] = (">", tk)
            out[seq[2]] = ("<", tk)
        return out

    def emit_tables(self):
        out = ["", "; ---- jump tables, rebuilt with the translated addresses"]
        for lab, entries in self.tables:
            out.append(lab + ":")
            for e in entries:
                out.append("    .addr %s" % e)
        out += self.native_tables()
        out += self.pointer_tables()
        out += self.terrain_tables()
        return out

    def native_tables(self):
        """NATIVE_TABLES: for a hand-ported routine that jumps through a table of the game's code addresses, the
        table's words in order (NW_<name>, the PC Engine addresses the game stores) and each word's translated
        entry less one (NT_<name>, for a jump by RTS), under the banks the routine runs with; a word codemap
        never reached goes to NativeTrapTable."""
        out = ["", "; ---- tables of the game's code addresses for the hand-ported routines (NATIVE_TABLES)"]
        for name, spec in sorted(NATIVE_TABLES.items()):
            routine, addr, count = spec[:3]
            mprs = {k[2] for k in self.g.nodes if self.own[k[0]][0] == routine}
            if len(spec) > 3:
                # a routine under several bank states whose table every state reads alike: the state named
                mprs = {m for m in mprs if "".join("%02X" % b if b is not None else "xx" for b in m[3:7]) == spec[3]}
            if len(mprs) != 1:
                self.errors.append("NATIVE_TABLES %s: %s runs under %d bank states" % (name, routine, len(mprs)))
                continue
            mpr = mprs.pop()
            if count is None:
                # as many entries as codemap read: up to the last word that is one of the table's code addresses
                # (empty slots, $0000 and $FFFF, within it kept in place)
                reached = set(self.m.words(addr, 0, None, mpr))
                count, i = 0, 0
                while i < 256:
                    w = self.m.word((addr + 2 * i) & 0xFFFF, mpr)
                    if w in reached:
                        count = i + 1
                    elif w not in (0x0000, 0xFFFF):
                        break
                    i += 1
            words, ents = [], []
            for i in range(count):
                t = self.m.word((addr + 2 * i) & 0xFFFF, mpr)
                words.append(t)
                td = self.g.place(t, mpr) if t is not None else None
                tk = (td, t, mpr)
                ents.append(self.target(tk) if td is not None and tk in self.g.nodes else "NativeTrapTable")
                self.count["native table entry"] += 1
            out += [".export NW_%s, NT_%s, NJ_%s" % (name, name, name), "NW_%s:" % name]
            out += ["    .word $%04X" % (w if w is not None else 0) for w in words]
            out.append("NT_%s:" % name)
            out += ["    .addr %s-1" % e for e in ents]
            # NJ_: the entries themselves, in this bank (GAME), for a JMP (NJ_<name>,X) that keeps A and the flags
            # as the original's JMP (table,X) does
            out.append("NJ_%s:" % name)
            out += ["    .addr %s" % e for e in ents]
        return out

    def pointer_tables(self):
        """POINTER_TABLES: for a hand-ported routine that reads a list's address from a table of the game's data
        addresses, the same table with each address at its SNES place (native addressing, ANALYSIS-NATIVE.md 2b):
        NP_<name> the address's low 16 bits, NPB_<name> its SNES bank (a word each, so the original's doubled index
        reads both). Each word's PC Engine bank is the bank its window holds under the banks the routine runs with."""
        out = ["", "; ---- tables of the game's data addresses at their SNES places (POINTER_TABLES)"]
        for name, (routine, addr, count) in sorted(POINTER_TABLES.items()):
            mprs = {k[2] for k in self.g.nodes if self.own[k[0]][0] == routine}
            if len(mprs) != 1:
                self.errors.append("POINTER_TABLES %s: %s runs under %d bank states" % (name, routine, len(mprs)))
                continue
            mpr = mprs.pop()
            snes = []
            for i in range(count):
                w = self.m.word((addr + 2 * i) & 0xFFFF, mpr)
                bank = mpr[w >> 13] if w is not None else None
                if bank is None or not layout.OVL_FIRST <= bank < layout.OVL_FIRST + layout.OVL_COUNT:
                    self.errors.append("POINTER_TABLES %s: entry %d ($%s) is in no overlay bank" % (
                        name, i, "%04X" % w if w is not None else "?"))
                    snes.append(0)
                    continue
                snes.append(layout.ovl_address(bank, w))
            out += [".export NP_%s, NPB_%s" % (name, name), "NP_%s:" % name]
            out += ["    .word $%04X" % (a & 0xFFFF) for a in snes]
            out.append("NPB_%s:" % name)
            out += ["    .word $%02X" % (a >> 16) for a in snes]
        return out

    def terrain_tables(self):
        """The terrain's attributes by SNES tile (step 3): what TerrainTileRead (024F:67F) finds for a map entry, built
        here from the stage section's record as ExpandStageLists (024F:277, stage_lists.c) builds the buffer at $7D00:
        the buffer zeroed, the record's first eight bytes (the page by tile bits 8-10), then its runs. A PC Engine tile
        t's attribute: page = buffer[(t >> 8) AND 7]; bit 7 set, 0; else the byte at ((page + $7D) AND $FF) x 256 +
        (t AND $FF). The SNES tile s is the PC Engine's background cell s + $100 (video.s NativeBatEntry). Stage 0 has section 0 alone (TerrainTileRead stops
        on another); its record must name its first destination, write only the buffer, and use pages below 3 (the
        read's V is then clear on every plain answer)."""
        out = ["", "; ---- the terrain's attributes by SNES tile, stage 0's section 0 (terrain_tables)"]
        mprs = {k[2] for k in self.g.nodes if self.own[k[0]][0] == "ExpandStageLists"}
        if not mprs or any(m[4] != 0x6B for m in mprs):
            self.errors.append("terrain_tables: ExpandStageLists does not read its records from MPR4 $6B")
            return out
        mpr = sorted(mprs, key=str)[0]          # its record table and records are in MPR4 $6B in every state

        def byte(a):
            d, _ = self.m.place(a & 0xFFFF, mpr)
            return self.disc.buf[d]
        rec = byte(0x9B98) | byte(0x9B99) << 8          # section 0's record (ExpandStageLists' table, $9B98)
        buf = bytearray(0x300)
        for i in range(8):
            buf[i] = byte(rec + i)
        q, step, dest = rec, 8, None
        while True:
            q += step
            kind = byte(q)
            if kind == 0:
                dest = byte(q + 1) | byte(q + 2) << 8
                step = 3
                continue
            if kind == 0xFF:
                break
            if dest is None:
                self.errors.append("terrain_tables: section 0's record runs before it names a destination")
                return out
            value = byte(q + 1)
            for i in range(kind):
                if not 0x7D00 <= dest + i < 0x8000:
                    self.errors.append("terrain_tables: section 0's record writes $%04X" % (dest + i))
                    return out
                buf[dest + i - 0x7D00] = value
            dest += kind
            step = 2

        def attribute(t):
            page = buf[(t >> 8) & 7]
            if page & 0x80:
                return 0
            if page >= 3:
                self.errors.append("terrain_tables: page %d (the read's V would be set)" % page)
            ptr = ((page + 0x7D) & 0xFF) * 256 + (t & 0xFF)
            return buf[ptr - 0x7D00]
        # the SNES tile s is the PC Engine's background cell s + $100: the BAT names the background's cells, $100-$4FF,
        # the 1,024 the SNES's BG1 holds (NativeBatEntry); a cell from $500 is a sprite cell, which neither map shows
        table = [attribute(s + 0x100) for s in range(0x400)]
        out += [".export NC_TerrainClass0", "NC_TerrainClass0:"]
        out += ["    .byte " + ", ".join("$%02X" % v for v in table[i:i + 16]) for i in range(0, 0x400, 16)]
        return out

    def exports(self):
        """E_<disc>_<run>__<MPR3-6> for every entry codemap followed (a routine's start, under the banks it was
        entered with): what the native routines call. R_<routine>__<MPR3-6> names the filed ones; for a routine that
        has gone native (FORCE_NATIVE, written) it names the native routine."""
        out = ["", "; ---- entries the native routines call: E_<disc>_<run>__<MPR3-MPR6>, R_<routine>__<MPR3-MPR6>"]
        done = set()
        labels = {}
        for b in asmbuild.filed_pieces(self.disc.buf):
            for off, nm in b["labels"].items():
                labels[b["disc"] + off] = nm
        targets = {c for k in self.g.nodes for c in self.g.calls[k] if c[0] != "native"} | \
            {x for k in self.g.nodes for kind, x in self.g.succ[k] if kind == "jump" and x[0] != "native"} | \
            {x for k in self.g.nodes if k[0] != "native" and self.own[k[0]][0] in self.hw
             for kind, x in self.g.succ[k] if kind in ("branch", "fall", "cont") and x[0] != "native"
             and self.own[x[0]][0] not in self.hw}
        # (the last: where a hand-ported routine's original branches or runs on into a routine still translated,
        # its native copy goes there by the same E_ name)
        keys = sorted(set(self.m.keep) | targets | {k for k in self.g.nodes if k[0] in labels}, key=nkey)
        for key in keys:
            k = (key[0], key[1], key[2])
            if k not in self.g.nodes:
                continue
            st = "".join("%02X" % b if b is not None else "xx" for b in k[2][3:7])
            name, entry = self.own[k[0]]
            if name in self.hw:
                # a routine gone native: its entry's R_ (and L_) names go to the native routine, so the native
                # routines that called its translated copy need no change when it is ported
                nat = "Native_" + name
                if entry == k[0] and name in FORCE_NATIVE and nat in self.have:
                    for alias in ("R_%s__%s" % (name, st), ("L_%s__%s" % (labels[k[0]], st)) if k[0] in labels
                                  else None):
                        if alias and alias not in done:
                            done.add(alias)
                            out += ["%s := %s" % (alias, nat), ".export %s" % alias]
                continue
            lab = self.label(k)
            for alias in ("E_%06X_%04X__%s" % (k[0], k[1], st),
                          ("R_%s__%s" % (self.own[k[0]][0], st)) if self.own[k[0]][1] == k[0] else None,
                          ("L_%s__%s" % (labels[k[0]], st)) if k[0] in labels else None):
                if alias and alias not in done:
                    done.add(alias)
                    out += ["%s := %s" % (alias, lab), ".export %s" % alias]
        return out

    def stubs(self):
        out = ["; stubs.s -- generated by native.py: each native routine the translated code calls that is not",
               "; written yet stops the SA-1 with its number (game.json, natives_missing).",
               ".p816", ".a8", ".i8", '.include "native.inc"', '.segment "GAME"']
        for i, lab in enumerate(sorted(set(self.natives_used) - self.have)):
            out += [".export %s" % lab, "%s:" % lab, "    jsl NativeMissing", "    .word %d" % i]
        return "\n".join(out) + "\n"

    # ---- one instruction
    def insn(self, k, n, name, mode, ops, target):
        c = self.count
        d, pc, mpr = k
        st = self.g.nodes[k]
        succ = dict((kind, s) for kind, s in self.g.succ[k])
        if name in BRANCH:
            c["branch"] += 1
            s = succ.get("branch")
            if s is None:
                if self.m.branch(name, st) is False:
                    return []
                return [("%s *+6" % BRANCH[name], 2)] + self.trap("branch to code not followed", k)
            return self.branch(k, name, s)
        if name == "bra":
            s = succ.get("branch")
            return [("jmp %s" % self.target(s), 3)] if s else self.trap("bra to code not followed", k)
        if name in ("jsr", "bsr"):
            if target >= 0xE000:
                c["System Card call, native"] += 1
                lab = "Bios_%04X" % target
                self.natives_used.setdefault(lab, "BIOS")
                return [("jsr %s" % lab, 3)]
            cs = self.g.calls[k]
            if not cs:
                return self.trap("call to code not followed", k)
            c["jsr"] += 1
            if self.target(cs[0]) in SCRIPT_BANK:
                return self.script_bank(k) + [("jsr %s" % self.target(cs[0]), 3)]
            return [("jsr %s" % self.target(cs[0]), 3)]
        if name == "jmp" and mode == "abs":
            if target >= 0xE000:
                lab = "Bios_%04X" % target
                self.natives_used.setdefault(lab, "BIOS")
                return [("jmp %s" % lab, 3)]
            s = succ.get("jump")
            if s is None:
                return self.trap("jump to code not followed", k)
            c["jmp"] += 1
            return [("jmp %s" % self.target(s), 3)]
        if name == "jmp":
            return self.jump_indirect(k, mode, ops, st)
        if name == "rts":
            if (d, pc) in self.m.rtsd:
                return self.trap("rts to a pushed address", k)
            return [("rts", 1)]
        if name in ("brk", "set", "txs"):
            return self.trap("instruction with no native form: " + name, k)
        if name in ("csl", "csh"):
            c[name + ": nothing"] += 1
            return []
        if name == "nop":
            return [("nop", 1)]
        if name == "tam":
            c["tam: the next translated copy"] += 1
            return []
        if k in self.dropped:
            c["MPR save (ruling 2): nothing"] += 1
            return []
        if name == "tma":
            ws = [i for i in range(8) if ops[0] >> i & 1]
            b = mpr[ws[0]]
            if b is None:
                return self.trap("tma of a window whose bank is not known", k)
            c["tma: the bank, a constant"] += 1
            if self.flags_live(k, "NZ"):
                return [("php", 1), ("lda #$%02X" % b, 2), ("plp", 1)]
            return [("lda #$%02X" % b, 2)]
        if name in ("cla", "clx", "cly"):
            r = name[2]
            if self.flags_live(k, "NZ"):
                return [("php", 1), ("ld%s #0" % r, 2), ("plp", 1)]
            return [("ld%s #0" % r, 2)]
        if name in ("sax", "say", "sxy"):
            seq = {"sax": [("pha", 1), ("txa", 1), ("plx", 1)], "say": [("pha", 1), ("tya", 1), ("ply", 1)],
                   "sxy": [("phx", 1), ("tyx", 1), ("ply", 1)]}[name]
            if self.flags_live(k, "NZ"):
                return [("php", 1)] + seq + [("plp", 1)]
            return seq
        if name in ("tii", "tdd", "tin", "tia", "tai"):
            return self.block(k, name, ops)
        if name == "tst":
            return self.tst(k, mode, ops)
        if name[:3] in ("bbr", "bbs"):
            bit = int(name[3])
            s = succ.get("branch")
            jmp = [("jmp %s" % self.target(s), 3)] if s else self.trap("bbr/bbs to code not followed", k)
            jsz = sum(sz for _, sz in jmp)
            cond = "beq" if name[:3] == "bbr" else "bne"
            c["bbr/bbs"] += 1
            return [("php", 1), ("pha", 1), ("lda z:$%02X" % ops[0], 2), ("and #$%02X" % (1 << bit), 2),
                    ("%s *+6" % cond, 2), ("pla", 1), ("plp", 1), ("bra *+%d" % (4 + jsz), 2),
                    ("pla", 1), ("plp", 1)] + jmp
        if name[:3] in ("rmb", "smb"):
            bit = int(name[3])
            op = "trb" if name[:3] == "rmb" else "tsb"
            c["rmb/smb"] += 1
            return [("php", 1), ("pha", 1), ("lda #$%02X" % (1 << bit), 2), ("%s z:$%02X" % (op, ops[0]), 2),
                    ("pla", 1), ("plp", 1)]
        if mode in ("imp", "acc"):
            c["plain"] += 1
            return [(name if mode == "imp" else name + " a", 1)]
        if mode == "imm":
            pushed = self.pushed.get(k)
            if pushed:
                c["pushed return address: translated"] += 1
                return [("%s #%s(%s-1)" % (name, pushed[0], self.target(pushed[1])), 2)]
            c["plain"] += 1
            return [("%s #$%02X" % (name, ops[0]), 2)]
        if mode in ("zp", "zpx", "zpy"):
            c["zero page"] += 1
            suf = {"zp": "", "zpx": ",x", "zpy": ",y"}[mode]
            return [("%s z:$%02X%s" % (name, ops[0], suf), 2)]
        if mode in ("izp", "izy", "izx"):
            return self.indirect(k, name, mode, ops[0])
        if mode in ("abs", "abx", "aby"):
            return self.absolute(k, name, mode, ops[0])
        return self.trap("mode not handled: %s %s" % (name, mode), k)

    def branch(self, k, op, s):
        nat = self.native_of(s)
        if nat is None and self.own[s[0]] == self.own[k[0]]:
            return [("@BR %s %s" % (op, self.label(s)), 5)]
        return [("%s *+5" % BRANCH[op], 2), ("jmp %s" % self.target(s), 3)]

    def absolute(self, k, name, mode, addr):
        c = self.count
        d, pc, mpr = k
        suf = {"abs": "", "abx": ",x", "aby": ",y"}[mode]
        w = addr >> 13
        if addr < 0x2000 or w == 7:
            return self.trap("operand in the I/O page or the card in logic code: %04X" % addr, k)
        if addr < 0x2200:
            # the zero page and the stack, $2000-$21FF: in I-RAM at $00:0000-$01FF
            if mode == "abs" or (mode == "abx" and name not in ("stx", "ldx", "cpx", "cpy")):
                c["absolute: zero page or stack, direct"] += 1
                return [("%s z:$%02X%s" % (name, addr & 0xFF, suf), 2)] if addr < 0x2100 else \
                    self.long_or_db(k, name, mode, 0x00, addr & 0x1FF, suf)
            return self.long_or_db(k, name, mode, 0x00, addr & 0x1FF, suf)
        b = mpr[w]
        if b is None:
            return self.trap("absolute operand in a window whose bank is not known: %04X" % addr, k)
        sb, base = self.homes.home(b, w)
        ea = base | (addr & 0x1FFF)
        if name in STORES or name in ("inc", "dec", "asl", "lsr", "rol", "ror", "tsb", "trb"):
            if b not in WRITTEN and w > 1:
                self.errors.append("store into bank $%02X, measured read only, at %s" % (b, self.label(k)))
        if sb == 0x40:
            c["absolute: as written" if ea == addr else "absolute: moved within bank $40"] += 1
            return [("%s a:$%04X%s" % (name, ea, suf), 3)]
        return self.long_or_db(k, name, mode, sb, ea, suf)

    def long_or_db(self, k, name, mode, sb, ea, suf):
        if name in LONG_OPS and mode in ("abs", "abx"):
            self.count["absolute: long"] += 1
            return [("%s f:$%02X%04X%s" % (name, sb, ea, suf), 4)]
        self.count["absolute: data bank switched"] += 1
        return self.with_db(k, sb, [("%s a:$%04X%s" % (name, ea, suf), 3)], name)

    def indirect(self, k, name, mode, zp):
        """Through a pointer in the zero page. The 65816's (dp),Y reads the data bank at the pointer: bank $40
        has work RAM and the kernel where the logical map has them, and MPR4-6's banks when they are the
        ones it holds; otherwise the windows the pointer can point into (POINTERS, else all) are read from a
        ROM bank holding this copy's banks at their windows. A pointer that can be either is told by its top
        bit (below $8000: bank $40)."""
        c = self.count
        d, pc, mpr = k
        txt = {"izp": "($%02X)", "izy": "($%02X),y", "izx": "($%02X,x)"}[mode] % zp
        insn = [("%s %s" % (name, txt), 2)]
        W = POINTERS.get((self.own[d][0], zp), set(WINDOWS))
        near = W & {1, 2, 3}
        if 3 in near and mpr[3] != 0x6A:
            return self.indirect_low(k, name, mode, zp, insn, W)
        far = sorted(W & {4, 5, 6})
        need = [w for w in far if not (mpr[w] in BW40 and BW40[mpr[w]] == w << 13)]
        if not need:
            c["indirect: bank $40 as the logical map"] += 1
            return insn
        if name in STORES:
            return self.trap("store through a pointer into a read-only bank's window", k)
        if mode == "izx":
            return self.trap("(zp,x) read through a window outside bank $40", k)

        def path(ws):
            banks = tuple(mpr[w] if w in ws else "*" for w in (4, 5, 6))
            sb = self.homes.state_bank(banks)
            if sb is None:
                return self.trap("pointer into MPR4-6 %s" % "/".join(
                    "%02X" % b if isinstance(b, int) else str(b) for b in banks), k)
            return self.with_db(k, sb, insn, name)
        size = lambda lines: sum(sz for _, sz in lines)
        whole = tuple(mpr[w] if w in far else "*" for w in (4, 5, 6))
        split = 6 in far and len(far) > 1 and self.homes.state_bank(whole) is None
        # BIT of the pointer's high byte: N its bit 7 (MPR4-6 at $8000 on), V its bit 6 (MPR6 at $C000); each
        # path's PLP puts back the flags the instruction comes in with
        if split:
            p6, p45 = path([6]), path([w for w in far if w != 6])
            fpath = [("bvs *+%d" % (2 + 1 + size(p45) + 2), 2), ("plp", 1)] + p45 + \
                [("bra *+%d" % (2 + 1 + size(p6)), 2), ("plp", 1)] + p6
            c["indirect: split at $C000"] += 1
        else:
            fpath = [("plp", 1)] + path(far)
        if not near:
            c["indirect: the windows' ROM bank"] += 1
            return [("php", 1), ("bit z:$%02X" % ((zp + 1) & 0xFF), 2)] + fpath
        c["indirect: by the pointer's top bit"] += 1
        return [("php", 1), ("bit z:$%02X" % ((zp + 1) & 0xFF), 2), ("bmi *+%d" % (2 + 1 + 2 + 2), 2), ("plp", 1)] + \
            insn + [("bra *+%d" % (2 + size(fpath)), 2)] + fpath

    def call_goes_to(self, c):
        """The routine a call to node c reaches: through a kernel vector (a JMP abs) to where it jumps."""
        n, name, mode, ops, target = self.g.dec(c[0], c[1])
        if c[0] != "native" and name == "jmp" and mode == "abs":
            js = [s for kind, s in self.g.succ.get(c, []) if kind == "jump"]
            if js:
                return self.target(js[0])
        return self.target(c)

    def script_bank(self, k):
        """The tile script's bank for the native routines that read it (SCRIPT_BANK), from copy k's banks as
        indirect() reads RunTileScript's pointer zTemp02: below $8000 bank $40 (the native routine tells by the
        pointer's top bit), from $8000 the ROM bank holding MPR4-6's banks, or bank $40 where it holds them."""
        d, pc, mpr = k
        W = POINTERS.get(("RunTileScript", 0x02), set(WINDOWS))
        if 3 in W and mpr[3] != 0x6A:
            return self.trap("tile script with MPR3 not the kernel's", k)
        far = sorted(W & {4, 5, 6})
        need = [w for w in far if not (mpr[w] in BW40 and BW40[mpr[w]] == w << 13)]
        sb = 0x40 if not need else self.homes.state_bank(tuple(mpr[w] if w in far else "*" for w in (4, 5, 6)))
        if sb is None:
            return self.trap("tile script read under MPR4-6 %s" % (mpr[4:7],), k)
        self.count["tile script bank given"] += 1
        return [("php", 1), ("pha", 1), ("lda #$%02X" % sb, 2), ("sta f:$000396", 4), ("pla", 1), ("plp", 1)]

    def indirect_low(self, k, name, mode, zp, insn, W):
        """A pointer read with MPR3 other than the kernel's $6A (the sprite writer maps base+0 there): below $4000
        it is work RAM (bank $40); from $4000 the kernel's $69, MPR3's bank and MPR4-6's, all read only, from
        one ROM bank holding them at their windows. BIT of the high byte: N or V set is $4000 or above."""
        d, pc, mpr = k
        if mpr[3] is None:
            return self.trap("pointer into MPR3, whose bank is not known", k)
        if name in STORES or mode == "izx":
            return self.trap("store or (zp,x) through MPR3 $%02X" % mpr[3], k)
        banks = tuple(mpr[w] if w in W else "*" for w in (4, 5, 6))
        sb = self.homes.state_bank(banks, {2: 0x69, 3: mpr[3]})
        if sb is None:
            return self.trap("pointer into MPR3-6 $%02X %s" % (mpr[3], banks), k)
        if not W & {1, 2}:
            # the pointer is $6000 or above: always the ROM bank, no test of its top bits
            self.count["indirect: MPR3 not the kernel's, $6000 on"] += 1
            return self.with_db(k, sb, insn, name)
        far = [("plp", 1)] + self.with_db(k, sb, insn, name)
        self.count["indirect: MPR3 not the kernel's"] += 1
        fs = sum(sz for _, sz in far)
        # php, bit, bmi far, bvs far, plp, insn, bra done, far
        return [("php", 1), ("bit z:$%02X" % ((zp + 1) & 0xFF), 2), ("bmi *+%d" % (2 + 2 + 1 + 2 + 2), 2),
                ("bvs *+%d" % (2 + 1 + 2 + 2), 2), ("plp", 1)] + insn + [("bra *+%d" % (2 + fs), 2)] + far

    def jump_indirect(self, k, mode, ops, st):
        d, pc, mpr = k
        cs = self.g.calls[k]
        if mode == "iax":
            # JMP (abs,X): the table's words as translated addresses, in the code bank, read with the same X
            words = self.m.words(ops[0], 0, None, mpr)
            if not words:
                return self.trap("jump table with no words found", k)
            ents = []
            for t in words:
                td = d + t - pc if t >> 13 == pc >> 13 else self.g.place(t, mpr)
                tk = (td, t, mpr)
                ents.append(self.target(tk) if tk in self.g.nodes else "NativeTrapTable")
            lab = "T_%s" % self.label(k)
            self.tables.append((lab, ents))
            self.count["jump table rebuilt"] += 1
            return [("jmp (%s,x)" % lab, 3)]
        # JMP (abs): the pointer's possible values are the words of the table it was loaded from (codemap): a
        # compare on each, high byte then low
        lo = st.read(ops[0])
        if not cs:
            return self.trap("jump through a pointer with no known value", k)
        out = [("php", 1), ("pha", 1)]
        if ops[0] < 0x20FF:
            ld = lambda a: ("lda z:$%02X" % (a & 0xFF), 2)
        else:
            ld = lambda a: ("lda a:$%04X" % a, 3)
        for tk in cs:
            t = tk[1] if tk[0] != "native" else tk[2]
            hi, lo = ld((ops[0] + 1) & 0xFFFF), ld(ops[0])
            # lda hi, cmp, bne next; lda lo, cmp, bne next; pla, plp, jmp
            size = hi[1] + 2 + 2 + lo[1] + 2 + 2 + 1 + 1 + 3
            out += [hi, ("cmp #$%02X" % (t >> 8), 2), ("bne *+%d" % (size - hi[1] - 2), 2),
                    lo, ("cmp #$%02X" % (t & 0xFF), 2), ("bne *+%d" % (size - hi[1] - 4 - lo[1] - 2), 2),
                    ("pla", 1), ("plp", 1), ("jmp %s" % self.target(tk), 3)]
        self.count["jump through a pointer: compared"] += 1
        return out + [("pla", 1), ("plp", 1)] + self.trap("jump through a pointer to a value not listed", k)

    def block(self, k, name, ops):
        """A block move in game logic: memory to memory, both ends resolved here; the native helper moves
        the bytes (TAI: the source's two bytes in turn; TIA: the destination's)."""
        d, pc, mpr = k
        src, dst, ln = ops
        ends = []
        for a in (src, dst):
            w = a >> 13
            if a < 0x2200:
                ends.append((0x00, a & 0x1FF))
                continue
            b = mpr[w]
            if b is None:
                return self.trap("block move in a window whose bank is not known", k)
            sb, base = self.homes.home(b, w)
            ends.append((sb, base | (a & 0x1FFF)))
        self.count["block move: native helper"] += 1
        kind = ["tii", "tdd", "tin", "tia", "tai"].index(name)
        return [("jsr NativeBlock", 3), (".byte %d" % kind, 1),
                (".faraddr $%02X%04X, $%02X%04X" % (ends[0] + ends[1]), 6), (".word $%04X" % ln, 2)]

    def tst(self, k, mode, ops):
        """TST #imm, operand: N and V from the byte, Z from imm AND byte; A and C kept. The byte is loaded with
        the flags and A pushed; NativeTst writes the flags TST gives into the pushed P."""
        imm, addr = ops[0], ops[1]
        if mode in ("tzp", "tzx"):
            ld = [("lda z:$%02X%s" % (addr, ",x" if mode == "tzx" else ""), 2)]
        else:
            ld = self.absolute(k, "lda", "abx" if mode == "tax" else "abs", addr)
        self.count["tst"] += 1
        return [("php", 1), ("pha", 1), ("lda #$%02X" % imm, 2), ("pha", 1)] + ld + \
            [("jsr NativeTst", 3), ("pla", 1), ("pla", 1), ("plp", 1)]


def filed_names(*files):
    out = set()
    for f in files:
        for ln in open(os.path.join(TOP, "asm", "rondo", f)):
            if ln.startswith("; @routine "):
                out.add(ln.split()[3])
    return out


# Families that go native whole, whatever their instructions: the PSG sound driver and its calls (an SPC700 driver
# replaces them), ADPCM and CD audio (MSU-1), the backup memory (SRAM) and the disc loading (LoadSceneScript and
# its parts: placing a scene's data is decided at build time).
# A routine whose logic is the game's and which touches the hardware in a few places keeps its logic translated,
# each such place replaced by a native routine: (first disc offset, disc offset after, run address after, label).
# The sprite table writer (WriteObjectSprites/EmitObjectSprites, 00D1:000; in stage 0 its copy at $72:$8000,
# disc $130800): opening the sprite table, writing one entry (its eight bytes at zp $00-$07, written high
# address first), and clearing the room left.
_SPR = 0x261 * 2048 - 0x8000
_K = 0x47 * 2048
SPLICES = [
           # (TerrainTileRead, 024F:67F, is native whole: terrain.s reads the SNES's map)
           # RunTileScript's op 0 (tile_script.s, the kernel's 0047:4CB-4DA), a literal tile word: its two script
           # bytes read and written as one word at the write place (vram.s); WriteTile, SetVramFromScript and
           # NextVramLine go native whole (their VDC stores), each writing a word or setting the write place once
           (_K + 0x4CB, _K + 0x4DB, 0x64DB, "NativeTileOpWord")]

# The native routines that read the tile script (zTemp02-03, as RunTileScript reads it): the caller's copy gives them
# the ROM bank its windows are read from at $8000 on (vram.s NVSb), set just before the call, every register and
# flag kept.
SCRIPT_BANK = {"NativeTileOpWord", "Native_SetVramFromScript"}

# The game's routines that read what the PC Engine's sound, CD and ADPCM calls returned (the MPR4 bank SoundCommand's
# wrapper put back in A, the card's cd_pause answer), and those that gave the card's cd_fade its argument, in the
# stage 0 memory (tools/snes/sound/callreaders.py): hand-ported (native/sndgame.s), so the calls are the SNES's own
# requests (docs/rondo/snes/SOUND.md, section 10).
SOUND_CALLERS = {"RichterInvincibleTick", "EnterStageState", "StagePauseCdThenStock", "FadeAndStopSound", "StopSound",
                 "FlyInAndAnnounce025B", "ModeAttractPlay", "StageFadeTimer", "StageDoorTouched",
                 "StepScrollThenMoveOrFadeOut"}

# The routines that wait on an animation's end (RichterAnimationWait, 01BB:659, and RichterObjectAnimationWait,
# 01C0:240, return past their caller while it runs): hand-ported (native/playerwait.s), so the work after the wait
# runs. codemap counts a routine that pulls its caller's return address as one that never returns, so the code after
# those calls was not translated (the crouch never ended: Richter stayed in state 2, step 3).
ANIMATION_WAITERS = {"RichterStandStep1", "RichterCrouchStep1", "RichterCrouchStep3", "RichterCrouchStep4",
                     "RichterStateFall", "RichterAirStep1", "RichterAirStep2", "RichterStateLandCrouch",
                     "RichterClimbStep1", "RichterHurtThrownLanded", "RichterDeathPieceFly", "RichterCompanionKind1",
                     "RichterKind9Frame", "RichterKind6Hold", "RichterKind6Wait", "RichterKind6Fade",
                     "RichterKind4Splash", "RichterKind18Fly"}

# Mode 6 (ModeStageCleared, which runs on into StageClearedNext) enters the next stage; this cart holds stage 0 only:
# by Jeff's ruling the stage's end restarts stage 0 (native/stageend.s).
STAGE_END = {"ModeStageCleared", "StageClearedNext"}

# Tables of the game's code addresses a hand-ported routine jumps through (Emitter.native_tables): name: (the
# routine, the table's run address, entries).
NATIVE_TABLES = {      # entries None: as many as codemap read
    "KindHandlers0259": ("DispatchByKind0259", 0xAB3A, 49),     # stage 0's handlers by kind, kind 1 first ($70)
    "ByState025AAEFC": ("ByState025AAEFC", 0xAF0E, None),
    "ByState025B545": ("JumpByStateTable025B545", 0xB557, None),
    "ByState025C51C": ("JumpByStateTable025C51C", 0xBD2E, None),
    "ByState025CADE": ("SoundWhenHurtThenByStateBADE", 0xBADE, None),
    "ByPhase025C40D": ("JumpByPhaseTable025C40D", 0xBC1F, None),     # AnimationLists+4
    "ByPhase025C068": ("JumpByPhaseTable025C068", 0xB87A, None),
    "ByState025CECE": ("ScriptByWaveThenByStateBECE", 0xBECE, None),
    "ByState0250BB": ("StageGateByState", 0x99CD, None),
    "ScriptKindSteps": ("RunScriptSlotByKind", 0x82DB, None),        # by kind less one
    "HitTestObjectHandlers": ("HitTestObject", 0x9525, None),     # by OBJ_WORK_N less one (hit_test.s)
    "RasterStartEntries": ("RasterStart", 0x4404, 32),           # the band copy by raster effect (raster.s)
    "GameModeHandlers": ("FrameModeDispatch", 0x510E, 11),           # by zGameMode (kernel.s)
    "StageEntranceKinds": ("StageEntranceByKind", 0x8315, None),         # by zField87 (stage.s)
    "StageClearedKinds": ("StageClearedByKind", 0x8409, None),           # by zClearKind
    "StageClearedFinishSteps": ("StageClearedFinishByStep", 0x85E8, None),   # by zField85
    "TileHandlers": ("loose_024F_67F", 0x971A, 28, "6A6B7071"),    # TerrainTileRead's attributes $80-$9B (terrain.s;
                                                                    # every state reads the table from MPR4 $6B)
    # Richter's (richter_state.s), jumped through by JMP (NJ_<name>,X)
    "PlayerStartHandlers": ("RichterStart", 0xA116, 4),                 # by zField8A
    "PlayerStateHandlers": ("RichterStateFrame", 0xA27E, 13),           # by OBJ_STATE
    "PlayerStandHandlers": ("RichterStateStand", 0xA3DB, 3),            # by OBJ_SUBSTATE
    "HitReactionHandlers": ("RichterToHurtAir", 0xA621, 9),             # by zField93
    "RichterCrouchHandlers": ("RichterStateCrouch", 0xA864, 5),         # by OBJ_SUBSTATE
    "RichterHurtSteps": ("RichterStateHurt", 0xB22D, 12),             # the hit reaction's steps (richter_hurt.s)
    "RichterAirSteps": ("RichterStateAir", 0xABC3, 4),                # the air's steps (richter_fall.s)
    "RichterClimbLowSteps": ("RichterStateClimbLow", 0xAF5A, 6),      # the low climb's steps (richter_climb.s)
    "RichterClimbHighSteps": ("RichterStateClimbHigh", 0xB1BC, 6),    # the high climb's steps
    "RichterHurtByState": ("RichterHurtStart", 0xB2C1, 13),           # the hit's start by his state
    # Richter's objects (richter_objects.s): by state, kind or piece
    "RichterDeathPieceStates": ("RichterDeathPieceFrame", 0xC13D, 4),
    "RichterCompanionKinds": ("RichterCompanionByKind", 0xC340, 5),
    "RichterObjectKinds": ("RichterObjectByKind", 0xC3BE, 23),
    "RichterKind3States": ("RichterKind3Frame", 0xC653, 5),
    "RichterKind5States": ("RichterKind5Frame", 0xC85E, 4),
    "RichterKind6States": ("RichterKind6Frame", 0xC997, 7),
    "RichterKind4States": ("RichterKind4Frame", 0xCB72, 6),
    "RichterKind10States": ("RichterKind10Frame", 0xCE19, 2),
    "RichterKind11States": ("RichterKind11Frame", 0xCF12, 2),
    "RichterKind12States": ("RichterKind12Frame", 0xD065, 4),
    "RichterKind13States": ("RichterKind13Frame", 0xD2E4, 4),
    "RichterKind16States": ("RichterKind16Frame", 0xD5B3, 7),
    "RichterKind18States": ("RichterKind18Frame", 0xD6F2, 7),
    "RichterKind19States": ("RichterKind19Frame", 0xD875, 3),
}
POINTER_TABLES = {     # tables of list addresses read by hand-ported routines: (routine, PC Engine address, entries)
    "ListsB1F5": ("LoadRecordThenStepListByKind", 0xB1F5, 4),          # by OBJ_START_ARG, the second two from $04
    "ListsB250": ("LoadRecordSinkThenStepListByKind", 0xB250, 2),      # by OBJ_START_ARG
    "ListsBE3C": ("FollowObject19ThenStepListByMode", 0xBE3C, 5),      # by the mode's frame byte's low bits
    "ListsA3B9": ("loose_0259_36D", 0xA3B9, 4),                       # by OBJ_KIND less $9B
}
# Set B (ANALYSIS-NATIVE.md: objects and enemies), hand-ported (native/objects.s).
SET_B = {"DispatchByKind0259", "ByState025AAEFC", "JumpByStateTable025B545", "JumpByStateTable025C51C",
         "SoundWhenHurtThenByStateBADE", "JumpByPhaseTable025C40D", "JumpByPhaseTable025C068",
         "ScriptByWaveThenByStateBECE", "StageGateByState", "HitTestAllObjects"}
# Set A (Richter: states, terrain, his objects, input; the hitboxes), hand-ported (native/richter.s).
SET_A = {"ComputeHitboxPositions", "RichterReadColumns", "RichterReadBelow", "RichterFloorCheck",
         "RichterLiftByColumn", "RichterSolidUnderColumn"} | set("""
    RichterVecFrame RichterVecStart RichterVecApplyMove RichterVecC3A7 RichterVecC023 RichterVecC076
    RichterVecAnimationSound RichterVecCE1D RichterVecSetAnimation RichterVecAnimationTick RichterVecApplyVelocity
    RichterVecWall RichterVecFloor RichterApplyMoveAndPushGoTo RichterApplyMoveAndPush RichterHitWhilePushed
    RichterStart RichterClearWork RichterClearKeepPlace RichterStartNew RichterStartHealth RichterStartClear
    RichterStartStand RichterDyingStep RichterDie RichterDeathSound RichterStateFrame RichterOutOfHealth
    RichterStartHitScript RichterTurnOnPress RichterClearWhip RichterStandStep2 RichterStandStep2Timer
    RichterStepIndex RichterStateStand RichterStandStep0 RichterStartWalk RichterCrouch RichterStopMoving RichterStopX
    RichterAttackWithAnimation RichterToFall RichterPadOverridesOff RichterLedgeHurtA RichterLedgeHurtB
    RichterNudgeBJump RichterToHurtAir RichterReactFillD RichterReactFillB RichterItemCrashFive RichterReactE
    RichterReact11 RichterReact10 RichterReact12 RichterReact13 RichterToAir RichterJumpSpeed RichterLiftThree
    RichterStateWalk RichterStand RichterClimbStart RichterStateCrouch RichterCrouchStep0 RichterCrouchAttack
    RichterOnMarkedFloor RichterFallGravity RichterMoveStopped RichterClearOthersKeepWhip""".split()) | set("""
    RichterObjectStopX RichterObjectStop RichterObjectStopY RichterObjectAddXLow RichterObjectAddXHigh
    RichterDeathObjects RichterDeathFrame RichterDeathPointRow RichterDeathPointStep RichterDeathPieceFrame
    RichterDeathPieceMove RichterDeathPieceFall RichterDeathPieceEnd RichterObjectFall RichterObjectSetFall
    RichterObjectFallSlow RichterObjectMarkOn RichterCompanionKind3 RichterCompanions RichterCompanionByKind
    RichterCompanionKind4 RichterObjects RichterObjectByKind RichterObjectMarkOff RichterObjectMarkThenFromPlayer
    RichterObjectFromPlayer RichterObjectTake2FE8 RichterObjectSlot RichterObjectQuicken RichterWhipStrike
    RichterWhipSpark RichterKind22Frame RichterKind2Frame RichterObjectStartAnimation RichterObjectNextState
    RichterKind2Fly RichterObjectFallCapped RichterKind3Frame RichterKind3Start RichterKind3Rise RichterKind3Drop
    RichterKind3Trail RichterKind5Frame RichterKind5Spread RichterKind5Throw RichterKind5Stuck RichterObjectFall38
    RichterKind6Frame RichterKind6Circle RichterKind6Count RichterKind6Gather RichterKind7End RichterKind4Frame
    RichterKind4Start RichterObjectProbeBelow RichterObjectProbe RichterKind4Fall RichterObjectHitAndMove
    RichterKind4LandMarked RichterKind4Landed RichterKind4Drop RichterKind4Spawn RichterKind10Frame
    RichterObjectScrollAndMove RichterObjectApplyVelocity RichterObjectAtPlayer RichterObjectAtPlayerPlace
    RichterObjectToPoint RichterAngleToObject RichterKind11Frame RichterKind11Move RichterKind6CircleStep
    RichterKind12Frame RichterKind13Frame RichterKind13Start RichterKind13Fly RichterKind13Hold RichterKind13Swing
    RichterKind15Shot RichterKind16Frame RichterKind16Aim RichterKind16Fly RichterFindTarget RichterKind18Frame
    RichterKind18Start RichterKind18Pair RichterKind18Hold RichterKind18Mark RichterKind18End RichterKind18Fade
    RichterKind18Points RichterClaimKind3Slot RichterObjectNegateVelocityY RichterKind19Frame RichterKind19Start
    RichterKind19AtPlayer RichterKind19Hold RichterKind20Struck RichterKind20Swing RichterObjectSlotLast
    RichterObjectAnimationWait RichterObjectAnimationRunning RichterObjectAnimationTick RichterObjectHitboxOff
    RichterObjectHitboxOn""".split())      # richter_objects.s (native/richterobj.s)
# The objects' frame lists on native addressing: StepObjectFrames and its stage-0 callers (native/objlists.s).
SET_B |= set("""
    VecStepObjectFrames StepObjectFrames LoadRecordThenStepListByKind LoadRecordSinkThenStepListByKind StateMachineWithSoundAndList SpinOutThenLeave
    StepListThenBurstAtFrame18 HomeOnPointThenRingAndSound StepListThenStartChannel85 StepListThenStopAnimation StepListB995ThenWait StepListThenStartType2D
    StepListThenClearAnimation StepListThenStartType2E StepListThenSoundAndStartChannel86 SpiralOutWhileStepping StepListThenCountdownNextState StepListThenSound43AtZero
    SeekObject19ThenHitAndClear FallAlongListUntilGround StepListCCThenMoveOrClear StepListCBThenMoveOrClear FollowObject19ThenStepListByMode FollowObject19ThenLaunch
    StepListThenSpawnUntilHurt StepListSlowSideways LoadRecordFlashByNumberThenMoveOrClear LoadRecordRandomLiftThenMoveOrClear StepListMarksThenSound74AtC8 SpinThenCountDownToState
    SpinThenCountDownToPhase80 SpinThenCountPhaseDown SpinThenCountWordDown StageDropFly StageFlyerSlow loose_0259_329
    loose_0259_36D loose_0259_72C""".split())
SET_A |= set("""RichterReplaceSlotsOneTwo RichterClearSlotKindFour RichterStateHurt RichterHurtStart RichterHurtFromStand RichterHurtKnockUp RichterHurtDown RichterHurtFromCrouch RichterHurtInAir RichterHurtClimbKindFive RichterHitSoundAndEffects RichterHitEffects RichterHurtKindFour RichterHurtKnocked RichterHurtLandSound RichterHurtLandOnMarked RichterHurtLandOnMarkedFeet RichterKnockSpeedXFromHit RichterHurtSlideStart RichterHurtSlide RichterHurtToCrouch RichterHurtHoldFrame RichterHurtDownStep""".split())    # richter_hurt.s (native/richter.s)
SET_A |= set("""RichterReadUnderFeet RichterReadAbove RichterReadOnScreen RichterReadIfOnPage RichterUpHeld RichterJumpOrClimb RichterJumpPressed RichterHasNoFooting RichterLadderCheck RichterLadderPoint RichterLedgeCheck RichterLedgeLow RichterLedgeHigh RichterLandOnFloor RichterColumnsBlocked RichterFloorOddScreen RichterLowColumnsBlocked RichterWallPushed RichterFloor RichterReadPad RichterClearPadOverrides RichterAnimationWait RichterAnimationRunning RichterAnimationTick RichterFaceByPad RichterNoteItemPress RichterLatchButtons RichterLatchBits RichterUseItemOrUpPress RichterUseItem RichterUseItemSix RichterUseItemSeven RichterFindItemOut RichterUseItemEight""".split())    # player_terrain.s, player_input.s (native/richter.s)
SET_B |= {"MoveXUntilPastLeftEdge", "CountDownThenClearAndAdvanceSlot10", "SoundWhenHurtInStatesOneToThree",
          "LoadRecordAimAtPlayer", "NearObject19", "StartRiseAndSpawnRing", "SpawnRingOfSeven",
          "FallThenTurnAtTimerEnd", "StartScriptByWaveBit", "LoadRecordWithSound1C",
          "SpawnType30EveryFourthFrame"}      # enemies_l8_st13.s (native/enemies.s)
SET_B |= set("""LoadRecordOrCapPlayerX StartAtX120OrApplyVelocity SetBossFixedFields StartBossWhenStageC0OrLoad CountdownThenNextState SetTimerThenNextState SpawnPiece21Mask1F SpawnPiece21UnlessMasked CountdownThenSpawnPieces HoldScrollStepThenNextState CountdownThenStartScript80 LoadRecordAtPlayerPlace LoadRecordThenSinkByF3520 DriftRecordThenMoveWithJitter SwingByCosineFromState0B PushPlayerWhenFlagged HitSoundThenSpawnPieces EnterState0BWhenFlagged StartPieceAtTopLeft CountDownThenStartScripts CountDownWithSound77 SpinOnCircle StartChannel81OnceThenStepScrollTable NextStateThenStepScrollTable StageScrollTableVector StageGateWaitRoom StageGateAdvance StageObjectRemove StageObjectBecomeScore StageFlashStart StagePickupPotion StagePickupExtraLife StageFlashEnd StageDropStart StageDropPickup StageObjectRiseToTop""".split())    # enemies_l8_st11, st12, st24, stage_pickups (native/enemies.s)
SET_A |= set("""RichterAirTurnStill RichterAirTurnFacingLeft RichterAirControl RichterOnMarkedUnderFeet RichterStateAir RichterAirStep0 RichterLandOnColumn RichterLand RichterLandHard RichterLandOnMarkedFeet RichterDebrisOnMarkedColumns RichterStateClimbLow RichterClimbStandTimer RichterStateClimbHigh RichterClimbHighStep0""".split())    # richter_fall.s, richter_climb.s (native/richter.s)
SET_B |= set("""CountDownThenStand RichterStateDoubled RichterFlagsAgainstFour ClearObjectIfOffRange MoveObjectUpBySigned NegateVelocityXIfFacingLeft ClearObjectInYAndCopyPlace EmptyHandler823B""".split())    # player_leaves.s (native/enemies.s)
SET_D = set("""VecKernelStart VecStartScriptSlot0Kind2 VecStartScriptSlot0Kind3 VecStartScriptSlotKind3 VecAngleToPlayer VecClearObjectExceptPlace VecTurnAngleToward VecClearScriptSlot VecAddScoreByte VecDistanceYToPlayer VecSideOfPlayer VecMoveAndLand VecStopOnLandingFrontColumn VecApplyGravity VecPlayerWallLeft VecPlayerWallRight VecCdPlayRepeat VecCdPlayOnce VecBackupFormat VecAdpcmPlayFromDisc VecStopOnLandingNoMove""".split())    # vectors.s's single-state stubs (native/vecs.s)
SET_D |= set("""AngleToPlayer TurnAngleToward StartDebrisBurst RichterStartDebrisBurst SpawnRowsWhenScrollAtZero BossFrameRoutines HitStoreHandler HitReportHandler ObjectTouchesPlayerBox HoldByWorkD025B StageHitReportLow StageHitReportHigh StageHitReportTop StartScriptSlot0Kind2 StartScriptSlot0Kind3 StartScriptSlotKind3 StartScriptSlotKind6 FrameModeDispatch AddScoreByte StageWaitTimerStep StagePausedIdle StagePausedStep RunScriptSlotsByPause RunScriptSlotIfUsed RunScriptSlot3Flash RunAllScriptSlots BlendStageRowChanges BlendStageRowPair""".split())    # native/kernel.s
SET_D |= set("""ScaleByCosine MultiplyBySineWord AngleToPoint AngleToPlayerOffset NextRandom ClearObjectInY ClearObject ClearObjectExceptPlace ClearEnemySlots ApplyVelocity ApplyVelocityY ApplyVelocityX NegateVelocityX NegateVelocityY StartObjectAtPlace CopyObjectPlace CopyObjectPlaceBack FindFreeSlotFrom30 FindFreeSlotFrom20 FindFreeSlotFrom50 AddScoreWord BitOfIndex RecordObjectEvent RecordEvent""".split())    # native/leaves.s: one routine for every bank state
SET_D |= set("""VecResetGameState VecClearScreenState VecSoundCommand VecSoundStopAll VecClearVdcControlHigh VecApplyVelocity VecNextRandom VecClearObject VecClearEnemySlots VecClearObjectInY VecApplyVelocityX VecApplyVelocityY VecScaleByCosine VecRecordObjectEvent VecRecordEvent VecBitOfIndex VecCdPlayAgain VecNegateVelocityX VecNegateVelocityY VecFadeAndStopSound VecStopSound VecAddScoreWord VecAdpcmLoad VecAngleToPlayerOffset VecAngleToPoint VecStartObjectAtPlace VecCopyObjectPlace VecCopyObjectPlaceBack VecFindFreeSlotFrom30 VecFindFreeSlotFrom20 VecFindFreeSlotFrom50 VecBackupRead VecBackupWrite""".split())    # vectors.s's stubs under several states (native/vecs.s)
SET_D |= set("""ClearListChannels StartListChannelKind1 StartListChannel0Kind2 StartListChannelKind2 StartListChannelKind3 StartScriptSlot0Kind1 StartScriptSlotKind1 SetScriptSlotKindAndScript StartScriptSlotKind2 StartScriptSlotKind4 StartSoleScriptSlot StartScriptSlotKind7 ClearScriptSlot SetVelocityFromAngle AngleFromDelta""".split())    # channels.s, trig.s (native/leaves.s)
# The object loop, the hits, and AdvanceScrollX on native addressing (native/objloop.s).
SET_B |= {"RunObjects", "ObjectHit", "HitTestObject", "AdvanceScrollX"}
# Set C (stage frame, camera, scroll, layers), hand-ported (native/stage.s).
TERRAIN = {"loose_024F_67F", "loose_024F_752", "loose_0250_0FD", "loose_0250_170"}   # TerrainTileRead (terrain.s)
RASTER = {"RasterStart", "CopyBands7Down", "CopyBands6Down", "CopyBands4Down", "CopyBands3Down", "CopyBandsYFrom3",
          "CopyBandsWaterDown", "CopyBand1", "CopyNoBands"}      # the raster bands' start (native/raster.s, step 2)
SET_C = {"RunScriptSlotByKind"}
SET_C |= set("""PlayerDistanceSum SoundIfOnFirstScreen StopPlayerX MovePlayerY PlayerNextX CheckPlayerAtLevelEnd PlayerXFromNext MovePlayerRight PlayerAtRightEdge NextPastMiddle PlayerXPastMiddle NextPastMiddleAmount CompareScrollWithRightLimit PlayerXFromNextAlt MovePlayerLeft PlayerAtLeftEdge PlayerStopAtRightEdge PlayerStopAtLeftEdge PlayerYFromNextWord MovePlayerDown PlayerYPastMiddle CompareScrollWithBottomLimit PlayerAtTop PlayerYFromNext MovePlayerUp""".split())    # camera.s (native/camera.s), one routine for every state
SET_C |= {"ScrollYHeldByX", "ScrollYAtTop", "ScrollYSlideDown", "ScrollYAtBottom", "ScrollYSlideBy84",
          "ScrollYSlideBy4"}      # stage_camera.s
SET_C |= set("""StageEntranceByKind StageClearedByKind StageClearedFinishByStep StageDeathLeapStart StageNextDeathStep StageDeathFall StageShowAndStep StageLeaveByRoute StageStockCheck StageStockTake StageStockWait StageWaitThenStepTwo""".split())    # stage_flow_c.s, stage_steps.s
SET_C |= set("""StageStartBossMusic StageStartMusicBoss StageStartMusicKeep StageStartMusicByStage StageStartSound StageStartPlain StageStartDone StageSubStepFadeOut StageSubStepFadeOutLate StageFallRight StageFallLeft StagePauseSet""".split())    # stage_flow.s

# The banks the native routines read, by the window the original reads them through: their homes go to homes.inc.
NATIVE_HOMES = [(0x79, 6)]                  # BlendStageTileRows's colour rows (StageTileRows, $C534): MPR6 $79
# The window states the native routines read pointers under: a ROM bank with those banks at $8000-$DFFF.
NATIVE_STATES = {"Frame": (0x6C, 0x6F, 0x74)}   # the frame interrupt's overlay entries (base+4, +7, +$0C)

# VramListFromTableC (0251:142) is the frame overlay's VramListFromIndex for lists from $80: native with it (vlist.s),
# so each list is taken by its number from the build's tables.
FORCE_NATIVE = filed_names("audio/adpcm.s", "audio/adpcm_read.s", "audio/sound_calls.s", "audio/sound_driver.s",
                           "system/disc_load.s") | {"VramListFromTableC",
                                                    # the sprite writer, hand-ported whole (objsprites.s, PLAN 4c)
                                                    "loose_0261_000"} | SOUND_CALLERS | ANIMATION_WAITERS | STAGE_END | SET_A | SET_B | SET_C | SET_D | RASTER | TERRAIN


def main():
    patch_codemap()
    disc, mems, m = build_map()
    g = Graph(disc, m)
    live = liveness(g)
    if "--stats" in sys.argv:
        stats(disc, m, g, live)
        return 0
    Emitter(disc, m, g, live).run()
    return 0


if __name__ == "__main__":
    sys.setrecursionlimit(200000)
    threading.stack_size(1 << 30)
    rc = []

    def guarded():
        try:
            rc.append(main())
        except SystemExit as e:
            print(e)
            rc.append(1)
    th = threading.Thread(target=guarded)
    th.start()
    th.join()
    sys.exit(rc[0] if rc else 1)
