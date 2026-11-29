#!/usr/bin/env python3
"""callreaders.py -- in the native cart's program, what the game reads of what its sound, CD and ADPCM calls leave.

    python3 tools/snes/sound/callreaders.py [--detail]

The cart's game code is the stage 0 memory (tools/snes/native.py's graph: every instruction of the translated
program, with its successors as codemap follows them). For each call site of a sound, CD or ADPCM routine (through
its kernel vector, or the card's vectors at $E000 up), this follows each register and flag the call leaves (A, X,
Y, N and Z, C, V) on from the call, along every path, into callees (a callee that leaves it untouched returns it on)
and out through returns to the callers (four levels, or --up N), until it is written again or read. A read is where the
game depends on what the call returned; a path that cannot be followed (a native routine called before the value
is written, an indirect jump, a return past four levels) is reported as not followed. With --detail, each read.
"""
import collections
import os
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(TOP, "tools", "snes"))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))

REGS = ("A", "X", "Y", "NZ", "C", "V")
UP = int(sys.argv[sys.argv.index("--up") + 1]) if "--up" in sys.argv else 4     # levels of return followed
CALLS = {   # the routines asked about, and how the game reaches them
    "SoundCommand": "VecSoundCommand", "SoundStopAll": "VecSoundStopAll", "AdpcmLoad": "VecAdpcmLoad",
    "CdPlayAgain": "VecCdPlayAgain", "CdPlayOnce": "VecCdPlayOnce", "CdPlayRepeat": "VecCdPlayRepeat",
    "CdSearchTrack": None, "AdpcmLoadFixed": None, "AdpcmPlayFromDisc": "VecAdpcmPlayFromDisc",
    "FadeAndStopSound": "VecFadeAndStopSound", "StopSound": "VecStopSound",
    "SoundIfOnFirstScreen": "VecSoundIfOnFirstScreen",
}
BIOS = {0xE018: "cd_pause", 0xE02D: "cd_fade", 0xE033: "ad_stop"}     # the card's vectors the game calls
INDEXED = {"abx": "X", "zpx": "X", "izx": "X", "aby": "Y", "zpy": "Y", "izy": "Y"}


def effect(name, mode):
    """(reads, writes) of an instruction, in REGS; None for one this cannot follow."""
    r, w = set(), set()
    if mode in INDEXED:
        r.add(INDEXED[mode])
    acc = mode == "acc"
    if name == "lda":
        w |= {"A", "NZ"}
    elif name == "ldx":
        w |= {"X", "NZ"}
    elif name == "ldy":
        w |= {"Y", "NZ"}
    elif name == "sta":
        r.add("A")
    elif name == "stx":
        r.add("X")
    elif name == "sty":
        r.add("Y")
    elif name in ("adc", "sbc"):
        r |= {"A", "C"}
        w |= {"A", "NZ", "C", "V"}
    elif name in ("and", "ora", "eor"):
        r.add("A")
        w |= {"A", "NZ"}
    elif name == "cmp":
        r.add("A")
        w |= {"NZ", "C"}
    elif name == "cpx":
        r.add("X")
        w |= {"NZ", "C"}
    elif name == "cpy":
        r.add("Y")
        w |= {"NZ", "C"}
    elif name == "bit":
        r.add("A")
        w |= {"NZ", "V"}
    elif name in ("asl", "lsr"):
        if acc:
            r.add("A")
            w.add("A")
        w |= {"NZ", "C"}
    elif name in ("rol", "ror"):
        r.add("C")
        if acc:
            r.add("A")
            w.add("A")
        w |= {"NZ", "C"}
    elif name in ("inc", "dec"):
        if acc:
            r.add("A")
            w.add("A")
        w.add("NZ")
    elif name in ("inx", "dex"):
        r.add("X")
        w |= {"X", "NZ"}
    elif name in ("iny", "dey"):
        r.add("Y")
        w |= {"Y", "NZ"}
    elif name == "tax":
        r.add("A")
        w |= {"X", "NZ"}
    elif name == "tay":
        r.add("A")
        w |= {"Y", "NZ"}
    elif name == "txa":
        r.add("X")
        w |= {"A", "NZ"}
    elif name == "tya":
        r.add("Y")
        w |= {"A", "NZ"}
    elif name == "tsx":
        w |= {"X", "NZ"}
    elif name == "txs":
        r.add("X")
    elif name == "pha":
        r.add("A")
    elif name == "phx":
        r.add("X")
    elif name == "phy":
        r.add("Y")
    elif name == "php":
        r |= {"NZ", "C", "V"}
    elif name == "pla":
        w |= {"A", "NZ"}
    elif name == "plx":
        w |= {"X", "NZ"}
    elif name == "ply":
        w |= {"Y", "NZ"}
    elif name == "plp":
        w |= {"NZ", "C", "V"}
    elif name in ("clc", "sec"):
        w.add("C")
    elif name == "clv":
        w.add("V")
    elif name == "cla":
        w.add("A")
    elif name == "clx":
        w.add("X")
    elif name == "cly":
        w.add("Y")
    elif name == "sax":
        r |= {"A", "X"}
        w |= {"A", "X"}
    elif name == "say":
        r |= {"A", "Y"}
        w |= {"A", "Y"}
    elif name == "sxy":
        r |= {"X", "Y"}
        w |= {"X", "Y"}
    elif name in ("tsb", "trb"):
        r.add("A")
        w |= {"NZ", "V"}
    elif name == "tst":
        w |= {"NZ", "V"}
    elif name == "tam":
        r.add("A")
    elif name == "tma":
        w.add("A")
    elif name in ("beq", "bne", "bmi", "bpl"):
        r.add("NZ")
    elif name in ("bcc", "bcs"):
        r.add("C")
    elif name in ("bvc", "bvs"):
        r.add("V")
    elif name in ("tii", "tdd", "tin", "tia", "tai", "bra", "nop", "cli", "sei", "cld", "sed", "csh", "csl",
                  "stz", "jsr", "jmp", "rts", "bsr") or name[:3] in ("bbr", "bbs", "rmb", "smb") or \
            name in ("st0", "st1", "st2"):
        pass
    else:
        return None             # set, brk, rti and anything else: not followed
    return r, w


MEM_READS = {"lda", "ldx", "ldy", "adc", "sbc", "and", "ora", "eor", "cmp", "cpx", "cpy", "bit", "inc", "dec",
             "asl", "lsr", "rol", "ror", "tsb", "trb", "tst"}
MEM_WRITES = {"sta", "stx", "sty", "stz"}
# RAM the calls leave (the zero page at $2000): AdpcmLoad's record pointer, the card's ADPCM busy byte
MEMORY = {"zTemp00": 0x2000, "zTemp01": 0x2001, "BiosAdpcmBusy": 0x25FB}


def mem_effect(name, mode, ops, addr):
    """(reads addr, writes the whole of addr) for an instruction; reads through a pointer count as reads of the
    pointer's two bytes (what they point at is not followed)."""
    if name is None:
        return True, False
    if name[:3] in ("rmb", "smb", "bbr", "bbs"):
        return 0x2000 + ops[0] == addr, False
    if name in ("tii", "tdd", "tin", "tia", "tai"):
        src, dst, n = ops
        return src <= addr < src + max(n, 1), False
    if name == "tst":
        base = ops[1] if mode in ("tab", "tax") else 0x2000 + ops[1]
        return base <= addr <= base + (0xFF if mode in ("tax", "tzx") else 0), False
    if mode in ("izp", "izy", "izx"):
        p = 0x2000 + ops[0]
        hit = addr in (p, p + 1) or (mode == "izx" and 0x2000 <= addr < 0x2100)
        return hit and name not in ("jmp", "jsr"), False
    if mode in ("zp", "zpx", "zpy"):
        base, idx = 0x2000 + ops[0], mode != "zp"
    elif mode in ("abs", "abx", "aby") and name not in ("jmp", "jsr"):
        base, idx = ops[0], mode != "abs"
    else:
        return False, False
    hit = base <= addr <= base + 0xFF if idx else base == addr
    if not hit:
        return False, False
    if name in MEM_WRITES:
        return False, not idx
    return name in MEM_READS or name[:3] in ("rmb", "smb"), False


class Reader:
    def __init__(self, g, own):
        self.g, self.own = g, own
        self.callers = collections.defaultdict(list)     # callee entry -> call sites
        for k in g.nodes:
            for c in g.calls[k]:
                self.callers[c].append(k)
        self.memo = {}
        self.reach = {}

    def name(self, k):
        return self.own.get(k[1] if k[0] == "native" else k[0], ("?", 0))[0]

    def walk(self, start, reg):
        """From a node, the value of reg as the code before it left it: {("read", node), ("returns", rts node),
        ("unfollowed", node, why)}. Into callees; on after a call whose callee returns it untouched."""
        key = (start, reg)
        if key in self.memo:
            return self.memo[key]
        self.memo[key] = frozenset()
        out, todo, seen = set(), [start], set()
        g = self.g
        while todo:
            k = todo.pop()
            if k in seen:
                continue
            seen.add(k)
            if k not in g.nodes:
                out.add(("unfollowed", k, "a native routine"))
                continue
            n, name, mode, ops, target = g.dec(k[0], k[1])
            if reg in MEMORY:
                mr, mw = mem_effect(name, mode, ops, MEMORY[reg])
                e = ({reg} if mr else set(), {reg} if mw else set())
                if name in ("rti", "brk", "set"):
                    e = None
            else:
                e = effect(name, mode)
            if e is None:
                out.add(("unfollowed", k, name))
                continue
            r, w = e
            if reg in r:
                out.add(("read", k))
                continue
            if reg in w:
                continue
            if name == "rts":
                out.add(("returns", k))
                continue
            succ = g.succ[k]
            if name in ("jsr", "bsr"):
                callees = g.calls[k]
                if not callees and target is not None and target < 0xE000:
                    out.add(("unfollowed", k, "a call not placed"))
                    continue
                back = not callees          # the card's vectors: their registers are the native routine's
                if target is not None and target >= 0xE000:
                    out.add(("unfollowed", k, "the card's $%04X" % target))
                    continue
                for c in callees:
                    if c not in g.nodes:
                        out.add(("unfollowed", k, "a native routine"))
                        continue
                    inner = self.walk(c, reg)
                    out |= {x for x in inner if x[0] != "returns"}
                    if any(x[0] == "returns" for x in inner):
                        back = True
                if back:
                    todo += [s for kind, s in succ if kind == "cont"]
                continue
            nxt = [s for kind, s in succ if kind != "cont"]
            if name == "jmp" and mode == "abs" and not nxt:
                out.add(("unfollowed", k, "a jump to a native routine"))
                continue
            todo += nxt
            if name == "jmp" and mode in ("ind", "iax"):
                todo += list(g.calls[k])
        self.memo[key] = frozenset(out)
        return self.memo[key]

    def entries_reaching(self, node):
        """The callee entries whose own code (calls stepped over) reaches node."""
        out = []
        for c in self.callers:
            if c not in self.reach:
                seen, todo = set(), [c]
                while todo:
                    k = todo.pop()
                    if k in seen or k not in self.g.nodes:
                        continue
                    seen.add(k)
                    n, name, mode, ops, target = self.g.dec(k[0], k[1])
                    if name in ("rts", "rti"):
                        continue
                    todo += [s for kind, s in self.g.succ[k]]
                self.reach[c] = seen
            if node in self.reach[c]:
                out.append(c)
        return out

    def from_site(self, site, reg, up=4):
        """What the call at site left in reg: on after the call, and out through returns to callers."""
        out = set()
        todo, done = [(site, up, True)], set()
        while todo:
            k, lv, after = todo.pop()
            if (k, lv, after) in done:
                continue
            done.add((k, lv, after))
            starts = [s for kind, s in self.g.succ.get(k, []) if kind == "cont"] if after else [k]
            if after and not starts:
                starts = []
                outs = {("returns", k)}         # a tail jump: the call returns to this routine's callers
            else:
                outs = set()
                for s in starts:
                    outs |= self.walk(s, reg)
            for x in outs:
                if x[0] != "returns":
                    out.add(x)
                    continue
                if lv == 0:
                    out.add(("unfollowed", x[1], "returns past the levels followed"))
                    continue
                es = self.entries_reaching(x[1])
                if not es:
                    out.add(("unfollowed", x[1], "a return to no known caller"))
                for c in es:
                    for caller in self.callers[c]:
                        todo.append((caller, lv - 1, True))
        return out


def sites(g, own):
    """{routine asked about: [(call node, the caller's routine)]}."""
    vec = {v: r for r, v in CALLS.items() if v}
    out = collections.defaultdict(list)
    for k in g.nodes:
        n, name, mode, ops, target = g.dec(k[0], k[1])
        cs = list(g.calls[k]) + [s for kind, s in g.succ[k] if kind == "jump"]
        caller = own.get(k[0], ("?", 0))[0]
        if caller in vec or caller in CALLS:
            continue
        for c in cs:
            cn = own.get(c[1] if c[0] == "native" else c[0], ("?", 0))[0]
            r = vec.get(cn, cn if cn in CALLS else None)
            if r:
                out[r].append((k, caller, name))
        if name in ("jsr", "jmp") and mode == "abs" and target in BIOS:
            out[BIOS[target]].append((k, caller, name))
    return out


def main():
    import native
    native.patch_codemap()
    disc, mems, m = native.build_map()
    g = native.Graph(disc, m)
    own = native.owners(g.disc, g.reached)
    rd = Reader(g, own)
    detail = "--detail" in sys.argv
    for routine, ss in sorted(sites(g, own).items()):
        callers = collections.Counter(c for _, c, _ in ss)
        print("%s: %d call sites in %d routines" % (routine, len(ss), len(callers)))
        regs = REGS + (tuple(MEMORY) if routine in ("AdpcmLoad", "AdpcmLoadFixed") else ())
        for reg in regs:
            reads, unf, nf = collections.defaultdict(set), collections.Counter(), collections.defaultdict(set)
            for k, caller, how in ss:
                for x in rd.from_site(k, reg, up=UP):
                    if x[0] == "read":
                        n, name, mode, ops, target = g.dec(x[1][0], x[1][1])
                        reads[caller].add((rd.name(x[1]), "%X:%04X" % (x[1][0], x[1][1]), name))
                    else:
                        unf[x[2]] += 1
                        if detail:
                            at = x[1][1:] if x[1][0] == "native" else x[1]
                            nf[caller].add((rd.name(at), "%X:%04X" % (at[0], at[1]), x[2]))
            if reads or unf:
                print("   %-2s read after %d of the callers%s" % (
                    reg, len(reads), ("; not followed: " + ", ".join("%s %d" % kv for kv in unf.most_common()))
                    if unf else ""))
                if detail:
                    for caller, rs in sorted(reads.items()):
                        print("      read %s: %s" % (caller, "; ".join("%s %s %s" % r for r in sorted(rs))))
                    for caller, rs in sorted(nf.items()):
                        print("      not followed %s: %s" % (caller, "; ".join("%s %s %s" % r for r in sorted(rs))))
    return 0


if __name__ == "__main__":
    sys.setrecursionlimit(200000)
    threading.stack_size(1 << 30)
    rc = []
    th = threading.Thread(target=lambda: rc.append(main()))
    th.start()
    th.join()
    sys.exit(rc[0] if rc else 1)
