#!/usr/bin/env python3
"""translate.py -- the filed HuC6280 code of one memory, rewritten as 65816 code for the SA-1.

    python3 tools/snes/translate.py [MEMORY]       (default stage00-R)

Reads what codemap.py finds in the memory (every instruction the map reaches, and the MPRs each is reached
under), names it from the filed assembly (asm/rondo, by @routine), and writes build/snes/proto/game.s (ca65,
.p816) and build/snes/proto/game.json (what the runtime and the cart builder need: the entry table, the
banks the code uses, the counts of every rewrite).

The machine the code runs on (docs/rondo/snes/PLAN.md has the reasons):

  - The SA-1 in native mode with 8-bit A, X and Y throughout (m = x = 1), so every 6502-style instruction
    keeps its 8-bit meaning.
  - The data bank register is $40: BW-RAM bank $40 is laid out as the HuC6280's logical $0000-$FFFF for the
    fixed part of its map: $2000-$3FFF work RAM ($F8), $4000-$7FFF the kernel's banks $69 and $6A. So an
    absolute operand there needs no change.
  - The zero page and the stack are the work RAM's first two pages ($40:2000-$21FF), which the SA-1 sees at
    $00:6000-$61FF through its BW-RAM window (BMAP = 1): D = $6000 and S = $61xx. A zero-page operand needs
    no change, and an absolute operand naming the zero page or the stack ($20xx, $21xx) reaches the same byte.
  - Every physical 8 KB bank the game maps has a fixed home: BW-RAM, or ROM for the banks only the boot
    loads (HOMES below). An operand in a window whose bank the code map knows at that instruction becomes a
    24-bit (long) operand at the bank's home; where the map does not know the bank, or the instruction is
    reached with different banks there, the runtime resolves it (HwFar, through the MPR copy that TAM keeps).
  - Indirect operands ((zp),Y, (zp), (zp,X)) are tested at run time: a pointer below $8000 reads through the
    data bank as written; one into a window goes through HwFar.
  - All of one memory's code fits one 64 KB ROM bank (stage 0's: about 61 KB), so JSR, RTS and JMP stay as
    they are and a call frame is the original's two bytes. Calls into the runtime are JSL. RTS that jumps to a pushed
    address, JMP (abs) and JMP (abs,X) go through the runtime's table of entry points (HwRtsDispatch,
    HwJmpInd), keyed by the bank mapped at the target and its run address.
  - Block moves, BBR/BBS, RMB/SMB, CLA/CLX/CLY, SAX/SAY/SXY, ST0/ST1/ST2, TST, TAM/TMA, CSL/CSH and every
    I/O operand ($0000-$1FFF) become 65816 sequences or calls into the hardware layer (tools/snes/runtime),
    keeping the HuC6280's flags where the original keeps them and a later instruction could read them.
"""
import bisect
import collections
import json
import os
import re
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import codemap  # noqa: E402
import asmbuild  # noqa: E402
import inventory  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "proto")

# The home of each physical bank: (SNES bank, 16-bit base). BW-RAM is $40:0000-$43:FFFF (256 KB).
HOMES = {0x68: (0x40, 0x0000), 0xF8: (0x40, 0x2000), 0x69: (0x40, 0x4000), 0x6A: (0x40, 0x6000)}
for _i, _b in enumerate(range(0x6B, 0x6F)):
    HOMES[_b] = (0x40, 0x8000 + 0x2000 * _i)
for _i, _b in enumerate([0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x78, 0x79]):
    HOMES[_b] = (0x41, 0x2000 * _i)
for _i, _b in enumerate(range(0x7A, 0x82)):
    HOMES[_b] = (0x42, 0x2000 * _i)
for _i, _b in enumerate(range(0x82, 0x88)):
    HOMES[_b] = (0x43, 0x2000 * _i)
ROM_HOMED = {0x75: 0, 0x76: 1, 0x77: 2}          # one content in every memory (the boot's): read from ROM
ROM_HOME_BANK = 0xC8                             # ROM $080000: sectors $4D-$58, the boot's second read
for _b, _k in ROM_HOMED.items():
    HOMES[_b] = (ROM_HOME_BANK, 0x2000 * _k)
DEFAULT = {1: 0xF8, 2: 0x69, 3: 0x6A}            # the windows bank $40 lays out

LONG_OPS = {"lda": 0xAF, "sta": 0x8F, "ora": 0x0F, "and": 0x2F, "eor": 0x4F, "adc": 0x6F, "cmp": 0xCF,
            "sbc": 0xEF}
READS_NZ = {"lda", "ldx", "ldy", "and", "ora", "eor", "adc", "sbc", "cmp", "cpx", "cpy", "inc", "dec", "inx",
            "iny", "dex", "dey", "asl", "lsr", "rol", "ror", "tax", "tay", "txa", "tya", "tsx", "pla", "plx",
            "ply", "plp", "rti", "tst", "bit"}
SETS = {"N": READS_NZ - {"trb", "tsb"}, "Z": READS_NZ | {"trb", "tsb"},
        "V": {"adc", "sbc", "clv", "plp", "rti", "tst"},
        "C": {"adc", "sbc", "cmp", "cpx", "cpy", "asl", "lsr", "rol", "ror", "clc", "sec", "plp", "rti"}}
READERS = {"N": {"bmi", "bpl", "php"}, "Z": {"beq", "bne", "php"}, "V": {"bvc", "bvs", "php"},
           "C": {"bcc", "bcs", "adc", "sbc", "rol", "ror", "php"}}
BRANCH = {"bpl": "bmi", "bmi": "bpl", "bvc": "bvs", "bvs": "bvc", "bcc": "bcs", "bcs": "bcc", "bne": "beq",
          "beq": "bne"}
SIZE = {"imp": 1, "acc": 1, "imm": 2, "zp": 2, "zpx": 2, "zpy": 2, "izp": 2, "izx": 2, "izy": 2, "abs": 3,
        "abx": 3, "aby": 3, "long": 4, "lonx": 4, "rel": 2, "brl": 3, "sr": 2}


def lab(d, pc):
    return "P_%06X_%04X" % (d, pc)


class Unit:
    """The instructions of one piece: a filed routine, or a run of reached code no routine holds."""

    def __init__(self, name, key):
        self.name, self.key, self.insns = name, key, []


def build_map(disc, mems, key, mem):
    """codemap's map of one memory, two passes as codemap.follow_all makes them, and the code after a call
    whose callee may pull its caller's return address followed too (on its other paths the callee returns,
    so the code after the call runs; codemap stops there)."""
    kmpr = mems.kernel_mpr
    m = codemap.scene_map(disc, mem, key, kmpr, None)
    consts = {a: next(iter(v)) for a, v in m.gstores.items() if len(v) == 1 and None not in v}
    m = codemap.scene_map(disc, mem, key, kmpr, consts, m.table_limits())
    tried = set()
    while True:
        kept = m.kept()
        reached_now = {(d, pc) for d, pcs in kept.items() for pc in pcs}
        consumed = {(k[0], k[1]) for k in m.consumed}
        new = []
        for (d, pc) in reached_now:
            n, name, mode, ops, target = disc.decode(d, pc)
            if name not in ("jsr", "bsr") or target >= 0xE000:
                continue
            for st in m.at.get((d, pc), ()):
                td = m.place(target, st)[0] if target >> 13 != pc >> 13 else d + target - pc
                if (td, target) in consumed and (d + n, pc + n) not in reached_now and \
                        (d + n, pc + n, st) not in tried:
                    tried.add((d + n, pc + n, st))
                    new.append((d + n, pc + n, st))
        if not new:
            break
        for d, pc, st in new:
            m.caller = None
            m.call(d, pc, codemap.St(st), "after a call whose callee may pull its return address")
        m.drain()
    m.kentries = {(k[0], k[1]) for k in m.keep}
    return m


class Phases:
    """The maps of the memories one run goes through, seen as one: an instruction is reached if any phase
    reaches it, under the MPRs of every phase; an address in a window is one disc byte only where every
    phase that loaded that bank agrees, else None (the runtime picks the code loaded there)."""

    def __init__(self, maps):
        self.maps = maps
        self.at = collections.defaultdict(set)
        for m in maps:
            for k, v in m.at.items():
                self.at[k] |= v
        self.keep = set().union(*(m.keep for m in maps))
        self.rtsd = set().union(*(m.rtsd for m in maps))
        self.consumed = set().union(*(m.consumed for m in maps))

    def place(self, pc, mpr):
        ds = set()
        for m in self.maps:
            d, why = m.place(pc, mpr)
            if d is not None:
                ds.add(d)
        if len(ds) == 1:
            return ds.pop(), None
        return None, "differs by phase" if ds else "not placed"


# The prototype's run: the boot's memory (KernelStart, scenes 4 and 6), then stage 0's. In stage 0's memory
# bank $6C's first three sectors are $251-$253, not the boot's $C5-$C7: scene $12 reads $249-$253 to banks
# $68, $6B and $6F, and its overlay call moves $251-$253 into $6C. codemap does not follow that move (it
# models the disc reads); the original's RAM in the prologue (Beetle, the census run) has $6C = $251, $252,
# and $253 with its variables changed, which the translated game reproduces.
# The boot phase is taken only as far as KernelStart and the scene overlay's entry (which its scene loads
# call) reach in it: its other code (the title, the menus) does not run in the prototype.
PHASES = {"stage00-R": [("boot04-06", None, (0x43 * 2048 + 0xF9, 0x40F9)), ("stage00-R", {0x6C: [(0, 0x251, 3)]}, None)]}


def reached_from(m, root):
    """{disc: {run}} of the bodies the code map's call graph reaches from the entry at root (disc, run)."""
    work = [k for k in m.keep if root in m.bodies.get(k, ()) or (k[1] == 0x8006 and k[2][4] == codemap.BASE + 4)]
    seen = set()
    while work:
        k = work.pop()
        if k in seen:
            continue
        seen.add(k)
        work += [c for c in m.graph.get(k, ()) if c in m.keep]
    out = {}
    for k in seen:
        for (d, pc) in m.bodies.get(k, ()):
            out.setdefault(d, set()).add(pc)
    return out


def main():
    key = sys.argv[1] if len(sys.argv) > 1 else "stage00-R"
    patch_body()
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    allm = dict(mems.all())
    maps = []
    keys = set()
    for name, moves, root in PHASES.get(key, [(key, None, None)]):
        mem = codemap.Mem(allm[name])
        for bank, runs in (moves or {}).items():
            for off, sector, count in runs:
                a = mem.b[bank]
                for i in range(count * 2048):
                    a[off + i] = sector * 2048 + i
        mm = build_map(disc, mems, name, mem)
        maps.append(mm)
        kept = mm.kept() if root is None else reached_from(mm, root)
        keys |= {(d, pc) for d, pcs in kept.items() for pc in pcs}
    m = Phases(maps)
    keys = sorted(keys)
    reached = set(keys)
    t = Translator(disc, m, reached, key)
    t.run(keys)
    return 0


def patch_body():
    """Map.body with two notes: the MPRs at every instruction it walks (self.at, as inventory.py takes them) and
    every RTS that jumps to an address the code pushed (self.rtsd). codemap.py itself is not changed."""
    import inspect
    import textwrap
    src = textwrap.dedent(inspect.getsource(codemap.Map.body))
    a1 = "        seen[k] = st\n"
    a2 = "            if pushed:"
    assert src.count(a1) == 1 and src.count(a2) == 1, "codemap.Map.body changed: an anchor is gone"
    src = src.replace(a1, a1 + "        self.at.setdefault((d, pc), set()).add(st.mpr)\n")
    src = src.replace(a2, "            if pushed:\n                self.rtsd.add((d, pc))", 1)
    ns = {}
    exec(compile(src, codemap.__file__, "exec"), codemap.__dict__, ns)
    codemap.Map.body = ns["body"]
    orig = codemap.Map.__init__

    def init(self, *a, **k):
        orig(self, *a, **k)
        self.at, self.rtsd = {}, set()
    codemap.Map.__init__ = init


class Translator:
    def __init__(self, disc, m, reached, key):
        self.disc, self.m, self.reached, self.key = disc, m, reached, key
        self.count = collections.Counter()
        self.errors = []
        self.consumed = {(k[0], k[1]) for k in m.consumed if k in m.keep}

    # ------------------------------------------------------------------ analysis helpers
    def dec(self, d, pc):
        return self.disc.decode(d, pc)

    def states(self, d, pc):
        return self.m.at.get((d, pc), set())

    def next_of(self, d, pc, n):
        pn = (pc + n) & 0xFFFF
        if pn >> 13 == pc >> 13:
            return (d + n, pn)
        nds = {self.m.place(pn, s)[0] for s in self.states(d, pc)}
        return (nds.pop(), pn) if len(nds) == 1 and None not in nds else None

    def target_key(self, d, pc, target):
        """(disc, run) of a jump or branch target from this instruction, or None when it differs by MPRs."""
        if target >> 13 == pc >> 13:
            return (d + target - pc, target)
        ds = {self.m.place(target, s)[0] for s in self.states(d, pc)}
        return (ds.pop(), target) if len(ds) == 1 and None not in ds else None

    def live(self, d, pc, flags, depth=0, seen=None):
        """Whether any of flags can be read after the instruction at (d, pc), before every path writes it."""
        seen = set() if seen is None else seen
        n, name, mode, ops, target = self.dec(d, pc)
        cur = self.next_of(d, pc, n)
        return self._live_from(cur, set(flags), depth, seen)

    def _live_from(self, at, flags, depth, seen):
        steps = 0
        while flags:
            if at is None or at not in self.reached or depth > 6 or steps > 40:
                return True
            if at in seen:
                return False
            seen.add(at)
            steps += 1
            d, pc = at
            n, name, mode, ops, target = self.dec(d, pc)
            for f in list(flags):
                if name in READERS[f]:
                    return True
            if name in ("rts", "rti", "jsr", "bsr", "brk") or (name == "jmp" and mode != "abs"):
                return True
            if name in BRANCH or name.startswith("bb"):
                tk = self.target_key(d, pc, target)
                if self._live_from(tk, set(flags), depth + 1, set(seen)):
                    return True
            for f in list(flags):
                if name in SETS[f] and not (name == "bit" and mode == "imm" and f in "NV"):
                    flags.discard(f)
            if name in ("jmp", "bra"):
                at = self.target_key(d, pc, target)
                continue
            at = self.next_of(d, pc, n)
        return False

    # ------------------------------------------------------------------ the pieces
    def pieces(self, keys):
        blocks = asmbuild.filed_pieces(self.disc.buf)
        starts = sorted((b["disc"], b) for b in blocks)
        sd = [s[0] for s in starts]
        bounds = {}
        names = {}
        for b in blocks:
            off = 0
            for ln in b["text"].split("\n"):
                if ln.startswith("    "):
                    bounds[(b["disc"] + off, b["run"] + off)] = b
                    off += self.dec(b["disc"] + off, b["run"] + off)[0]
                else:
                    mm = re.match(r"([A-Za-z_]\w*):", ln)
                    if mm:
                        names[(b["disc"] + off, b["run"] + off)] = mm.group(1)
        units = collections.OrderedDict()
        for k in keys:
            b = bounds.get(k)
            if b is not None:
                uk = ("f", b["disc"], b["run"])
                nm = b["name"]
            else:
                # reached code no routine holds at this boundary: a unit of its own per contiguous run
                prev = getattr(self, "_last_loose", None)
                if prev and prev[1] == k:
                    uk = prev[0]
                else:
                    uk = ("l", k[0], k[1])
                n = self.dec(*k)[0]
                self._last_loose = (uk, (k[0] + n, k[1] + n))
                nm = "loose_%06X_%04X" % (uk[1], uk[2])
            u = units.get(uk)
            if u is None:
                u = units[uk] = Unit(nm, uk)
            u.insns.append(k)
        self.names = names
        return list(units.values())

    # ------------------------------------------------------------------ emission
    def find_pushed_returns(self, units):
        """LDA #hi, PHA, LDA #lo, PHA: a return address the code pushes for a later RTS (the address less one).
        The stack holds the translated code's addresses, so the two immediates become the translated
        instruction's address less one (all of the code is in one bank). {(disc, run): ('>' or '<', label)}."""
        out = {}
        for u in units:
            ins = u.insns
            for i in range(len(ins) - 3):
                dd = [self.dec(*k) for k in ins[i:i + 4]]
                if [x[1] for x in dd] != ["lda", "pha", "lda", "pha"] or dd[0][2] != "imm" or dd[2][2] != "imm":
                    continue
                if any(ins[i + j + 1][0] != ins[i + j][0] + dd[j][0] for j in range(3)):
                    continue                          # not one straight run of instructions
                target = ((dd[0][3][0] << 8) | dd[2][3][0]) + 1
                d0, pc0 = ins[i]
                tk = self.target_key(d0, pc0, target)
                if tk is None or tk not in self.reached:
                    continue
                out[ins[i]] = (">", lab(*tk))
                out[ins[i + 2]] = ("<", lab(*tk))
        return out

    def run(self, keys):
        units = self.pieces(keys)
        self.pushed_return = self.find_pushed_returns(units)
        self.unit_of = {k: u for u in units for k in u.insns}
        out = [".p816", ".a8", ".i8", ".smart -", '.include "runtime.inc"', ""]
        bank_size = 0
        bank = 0
        BANK_LIMIT = 0xFF00          # all of one memory's code in one bank: JSR/RTS keep the original's frames
        sizes = {}
        bodies = []
        for u in units:
            lines = self.unit(u)
            size = sum(s for _, s in lines)
            sizes[u.name] = size
            if bank_size + size > BANK_LIMIT:
                bank += 1
                bank_size = 0
            bank_size += size
            bodies.append((bank, u, lines))
        nbanks = bank + 1
        if nbanks > 1:
            print("units by size:", sorted(((sz, n) for n, sz in sizes.items()), reverse=True)[:5], sum(sizes.values()))
            raise SystemExit("translate: the memory's code needs %d banks; one is all the JSR/RTS model allows" % nbanks)
        for b in range(nbanks):
            out.append('.segment "GAME%02d"' % b)
            for bb, u, lines in bodies:
                if bb != b:
                    continue
                out.append("; ---- %s  (%s)" % (u.name, "%04X:%03X run %04X" % (u.key[1] // 2048, u.key[1] % 2048,
                                                                                   u.key[2])))
                out += [ln for ln, _ in lines]
        out += self.harness()
        entries = self.entries()
        os.makedirs(OUT, exist_ok=True)
        with open(os.path.join(OUT, "game.s"), "w") as f:
            f.write("\n".join(out) + "\n")
            f.write(self.entry_table(entries))
        info = {"memory": self.key, "units": len(units), "instructions": len(keys), "banks": nbanks,
                "bytes": sum(sizes.values()), "counts": dict(self.count), "errors": self.errors[:200],
                "nerrors": len(self.errors), "entries": len(entries)}
        with open(os.path.join(OUT, "game.json"), "w") as f:
            json.dump(info, f, indent=1, sort_keys=True)
        print(f"{self.key}: {len(keys)} instructions in {len(units)} units -> {info['bytes']:,} B of 65816 in "
              f"{nbanks} banks; {len(entries)} entry points; {len(self.errors)} sites the translator refused")
        for k, v in sorted(self.count.items(), key=lambda kv: -kv[1]):
            print(f"  {v:6}  {k}")
        for e in self.errors[:40]:
            print("  refused:", e)

    def label_of(self, name):
        for k, v in self.names.items():
            if v == name and k in self.reached:
                return lab(*k)
        raise SystemExit("translate: no reached routine named " + name)

    def harness(self):
        """The prototype's way into stage 0. KernelStart runs as the original does (RAM cleared, the card's
        set-up, scenes 4 and 6, the interrupt handlers); its last instruction, the jump to KernelIdle, comes
        here instead. A new game reaches the prologue through the opening's screens (mode 10, ModeEnding) with
        zStage $40 (stage 0, bit 6: a new run; the original's RAM at the prologue, read from the Beetle
        harness, shows it), and Richter chosen (zCharacter 0) with no character's scene loaded yet
        (zCharacterLoaded $FF, as ModeBoot leaves it), with the map size ModeBoot gives the card (ex_scrsiz 5,
        64 x 64). The harness sets those and runs what ModeEnding does
        when the screens are done (ModeEnding_at0: ResetGameState, scene 5, StageEnter, ResetScoreCounters,
        mode 5), as inside that frame: zFrameBusy set and interrupts on, so the frame interrupts it waits
        on take the late-frame path (video and sound only). Then zFrameBusy is cleared and the kernel idles;
        from the next frame interrupt the stage's frames run."""
        return ["", "; ---- the prototype's harness (translate.py: harness)", ".export ProtoEntry, ProtoHarness",
                "ProtoEntry := %s" % self.label_of("KernelStart"),
                "ProtoHarness:", "    sei", "    lda #$01", "    sta z:$33 ; zFrameBusy", "    cli",
                "    lda #$05", "    jsl Bios_E069 ; ex_scrsiz: the 64 x 64 map ModeBoot sets",
                "    lda #$40", "    sta z:$81 ; zStage: stage 0, a new run", "    stz z:$9F ; zCharacter",
                "    lda #$FF", "    sta z:$A0 ; zCharacterLoaded", "    lda #$0A", "    sta z:$30 ; zGameMode",
                "    jsr %s ; ModeEnding_at0" % self.label_of("ModeEnding_at0"),
                "    sei", "    stz z:$33 ; zFrameBusy", "    cli", "    jmp %s ; KernelIdle" % self.label_of("KernelIdle")]

    def entries(self):
        """Every entry the code map followed: the runtime's lookup by (bank at the target, run address)."""
        out = {}
        for k in self.m.keep:
            d, pc, mpr = k
            if (d, pc) not in self.reached:
                continue
            bank = mpr[pc >> 13]
            if bank is None:
                continue
            out[(bank, pc, d)] = lab(d, pc)
        # (bank, run) can hold different code in different phases: each entry carries its first two disc
        # bytes, which the runtime compares with what is loaded there (Lookup)
        return sorted(out.items())

    def entry_table(self, entries):
        s = ['', '.segment "ENTRY"', '; the entry points: bank, run address, translated address (in GameBank), the first two disc bytes',
             '.export EntryTable, EntryCount', '; sorted by bank, then run address; the code is all in bank GameBank', 'EntryCount: .word %d' % len(entries), 'EntryTable:']
        buf = self.disc.buf
        for (bank, pc, d), l in entries:
            s.append("    .byte $%02X\n    .word $%04X, .loword(%s)\n    .byte $%02X, $%02X" % (
                bank, pc, l, buf[d], buf[d + 1]))
        return "\n".join(s) + "\n"

    def err(self, d, pc, why):
        self.errors.append("%04X:%03X %04X %s" % (d // 2048, d % 2048, pc, why))
        self.count["refused: " + why.split(":")[0]] += 1

    def unit(self, u):
        lines = []
        add = lambda text, size: lines.append((text, size))
        for i, (d, pc) in enumerate(u.insns):
            nm = self.names.get((d, pc))
            if nm:
                add("; %s" % nm, 0)
            add("%s:" % lab(d, pc), 0)
            n, name, mode, ops, target = self.dec(d, pc)
            if u.name == "KernelStart" and name == "jmp" and self.names.get(self.target_key(d, pc, target)) == \
                    "KernelIdle":
                add("    jmp ProtoHarness ; the prototype's harness, in place of jmp KernelIdle", 3)
                self.count["harness hook"] += 1
                continue
            for text, size in self.insn(u, d, pc, n, name, mode, ops, target):
                add("    " + text, size)
            # fall-through into code the unit does not hold next
            if name not in huc_ends() and not (name == "rts" or name == "rti"):
                nx = self.next_of(d, pc, n)
                following = u.insns[i + 1] if i + 1 < len(u.insns) else None
                if nx != following:
                    if nx is None and (pc + n) & 0x1FFF == 0:
                        add("    jsl HwJmpDyn ; into the next window, whose bank differs by phase", 4)
                        add("    .word $%04X" % ((pc + n) & 0xFFFF), 2)
                        self.count["fall-through into a window found at run time"] += 1
                    elif nx is None or nx not in self.reached:
                        self.err(d, pc, "falls through into code not reached")
                    else:
                        add("    jmp %s" % lab(*nx), 3)
                        self.count["fall-through jml"] += 1
        return self.relax(lines, u)

    def relax(self, lines, u):
        """Short branches where the target is near enough, long (inverted branch over BRL) elsewhere."""
        pos, at = {}, 0
        for text, size in lines:
            if text.endswith(":") and not text.startswith(" "):
                pos[text[:-1]] = at
            at += size
        out = []
        at = 0
        for text, size in lines:
            mm = re.match(r"    @BR (\w+) (\w+)$", text)
            if mm:
                op, tl = mm.groups()
                if tl in pos and -120 < pos[tl] - (at + 2) < 120:
                    out.append(("    %s %s" % (op, tl), 2))
                    at += 2
                    self.count["branch short"] += 1
                else:
                    out.append(("    %s *+5" % BRANCH[op], 2))
                    out.append(("    brl %s" % tl, 3))
                    at += 5
                    self.count["branch long"] += 1
                continue
            out.append((text, size))
            at += size
        # The short forms only shorten the unit, so every distance measured above can only shrink.
        return out

    def branch(self, u, op, tk):
        """A conditional branch to (d, pc): within the unit a relaxable branch, else over a JML."""
        if tk is not None and tk in self.reached and self.unit_of.get(tk) is u:
            return [("@BR %s %s" % (op, lab(*tk)), 5)]
        if tk is None or tk not in self.reached:
            return [("%s *+6" % BRANCH[op], 2), ("jml HwTrapBranch", 4)]
        return [("%s *+5" % BRANCH[op], 2), ("jmp %s" % lab(*tk), 3)]

    def jump(self, u, tk):
        if tk is None or tk not in self.reached:
            return [("jml HwTrapBranch", 4)]
        return [("jmp %s" % lab(*tk), 3)]

    # -------------------------------------------------------------- one instruction
    def insn(self, u, d, pc, n, name, mode, ops, target):
        c = self.count
        st = self.states(d, pc)
        if name in BRANCH:
            c["branch"] += 1
            return self.branch(u, name, self.target_key(d, pc, target))
        if name == "bra":
            return self.jump(u, self.target_key(d, pc, target))
        if name in ("jsr", "bsr"):
            if target >= 0xE000:
                c["bios call"] += 1
                return [("jsl Bios_%04X" % target, 4)]
            tk = self.target_key(d, pc, target)
            if tk is not None and tk in self.reached:
                c["jsr"] += 1
                return [("jsr %s" % lab(*tk), 3)]
            c["call through the entry table"] += 1
            return [("jsl HwCallInd", 4), (".word $%04X" % target, 2)]
        if name == "jmp":
            if mode == "abs":
                if target >= 0xE000:
                    c["bios tail call"] += 1
                    return [("jsl Bios_%04X" % target, 4), ("rts", 1)]
                tk = self.target_key(d, pc, target)
                if tk is not None and tk in self.reached:
                    c["jmp"] += 1
                    return self.jump(u, tk)
                c["jump through the entry table"] += 1
                return [("jsl HwJmpDyn", 4), (".word $%04X" % target, 2)]
            c["jmp indirect"] += 1
            return [("jsl HwJmpInd", 4), (".byte %d" % (1 if mode == "iax" else 0), 1), (".word $%04X" % ops[0], 2)]
        if name == "rts":
            if (d, pc) in self.m.rtsd:
                c["rts to a pushed address"] += 1
                return [("jml HwRtsDispatch", 4)]
            c["rts"] += 1
            return [("rts", 1)]
        if name == "rti":
            return [("rti", 1)]
        if name in ("brk", "set", "txs"):
            self.err(d, pc, "unsupported: " + name)
            return [("jml HwTrapInsn", 4)]
        if name in ("csl", "csh", "nop"):
            c[name] += 1
            return [] if name != "nop" else [("nop", 1)]
        if name in ("cla", "clx", "cly"):
            r = name[2]
            c[name] += 1
            if self.live(d, pc, "NZ"):
                c["flags kept: " + name] += 1
                return [("php", 1), ("ld%s #0" % r, 2), ("plp", 1)]
            return [("ld%s #0" % r, 2)]
        if name in ("sax", "say", "sxy"):
            c[name] += 1
            seq = {"sax": [("pha", 1), ("txa", 1), ("plx", 1)], "say": [("pha", 1), ("tya", 1), ("ply", 1)],
                   "sxy": [("phx", 1), ("tyx", 1), ("ply", 1)]}[name]
            if self.live(d, pc, "NZ"):
                c["flags kept: " + name] += 1
                return [("php", 1)] + seq + [("plp", 1)]
            return seq
        if name in ("st1", "st2"):
            c[name] += 1
            return [("php", 1), ("pha", 1), ("lda #$%02X" % ops[0], 2),
                    ("jsl HwVdc%sA" % ("Lo" if name == "st1" else "Hi"), 4), ("pla", 1), ("plp", 1)]
        if name in ("st0", "st1", "st2"):
            c[name] += 1
            return [("php", 1), ("pha", 1), ("lda #$%02X" % ops[0], 2), ("jsl Hw%s" % name.capitalize(), 4),
                    ("pla", 1), ("plp", 1)]
        if name in ("tam", "tma"):
            c[name] += 1
            return [("jsl Hw%s" % name.capitalize(), 4), (".byte $%02X" % ops[0], 1)]
        if name in ("tii", "tdd", "tin", "tia", "tai"):
            c["block move " + name] += 1
            k = ["tii", "tdd", "tin", "tia", "tai"].index(name)
            return [("jsl HwBlock", 4), (".byte %d" % k, 1), (".word $%04X, $%04X, $%04X" % ops, 6)]
        if name == "tst":
            c["tst"] += 1
            imm, addr = ops[0], ops[1]
            if mode in ("tzp", "tzx"):
                addr = 0x2000 | addr
            return [("jsl HwTst", 4), (".byte $%02X, %d" % (imm, 1 if mode in ("tzx", "tax") else 0), 2),
                    (".word $%04X" % addr, 2)]
        if name[:3] in ("bbr", "bbs"):
            c["bbr/bbs"] += 1
            bit = int(name[3])
            tk = self.target_key(d, pc, target)
            jmp = self.jump(u, tk)
            jsz = sum(s for _, s in jmp)
            cond = "beq" if name[:3] == "bbr" else "bne"
            return [("php", 1), ("pha", 1), ("lda z:$%02X" % ops[0], 2), ("and #$%02X" % (1 << bit), 2),
                    ("%s *+6" % cond, 2), ("pla", 1), ("plp", 1), ("bra *+%d" % (4 + jsz), 2),
                    ("pla", 1), ("plp", 1)] + jmp
        if name[:3] in ("rmb", "smb"):
            c["rmb/smb"] += 1
            bit = int(name[3])
            op = "trb" if name[:3] == "rmb" else "tsb"
            return [("php", 1), ("pha", 1), ("lda #$%02X" % (1 << bit), 2), ("%s z:$%02X" % (op, ops[0]), 2),
                    ("pla", 1), ("plp", 1)]
        # the rest are 65C02 instructions the 65816 has with the same 8-bit meaning; only operands change
        if mode in ("imp", "acc"):
            c["plain"] += 1
            return [(name if mode == "imp" else name + " a", 1)]
        if mode == "imm":
            pushed = self.pushed_return.get((d, pc))
            if pushed:
                c["return address pushed: translated"] += 1
                return [("%s #%s(%s-1)" % (name, pushed[0], pushed[1]), 2)]
            c["plain"] += 1
            return [("%s #$%02X" % (name, ops[0]), 2)]
        if mode in ("zp", "zpx", "zpy"):
            c["zero page"] += 1
            suf = {"zp": "", "zpx": ",x", "zpy": ",y"}[mode]
            return [("%s z:$%02X%s" % (name, ops[0], suf), 2)]
        if mode in ("izp", "izy", "izx"):
            return self.indirect(d, pc, name, mode, ops[0], st)
        if mode in ("abs", "abx", "aby"):
            return self.absolute(d, pc, name, mode, ops[0], st)
        self.err(d, pc, "mode not handled: %s %s" % (name, mode))
        return [("jml HwTrapInsn", 4)]

    def indirect(self, d, pc, name, mode, zp, st):
        c = self.count
        txt = {"izp": "($%02X)", "izy": "($%02X),y", "izx": "($%02X,x)"}[mode] % zp
        kind = {"izy": 0, "izp": 1, "izx": 2}[mode]
        if name not in LONG_OPS:
            self.err(d, pc, "indirect operand on %s" % name)
            return [("jml HwTrapInsn", 4)]
        far = [("jsl HwFar", 4), (".byte $%02X, %d, $%02X, 0" % (LONG_OPS[name], kind, zp), 4)]
        fixed3 = all(s[3] == 0x6A and s[2] == 0x69 for s in st) and st
        if name != "sta" and fixed3 and (name in ("adc", "sbc") or not self.live(d, pc, "V")):
            c["indirect, tested"] += 1
            bt = "bit z:$%02X" % ((zp + 1) & 0xFF) if mode != "izx" else "bit z:$%02X,x" % ((zp + 1) & 0xFF)
            return [(bt, 2), ("bmi *+6", 2), ("%s %s" % (name, txt), 2), ("bra *+10", 2)] + far
        c["indirect, through HwFar"] += 1
        return far

    def absolute(self, d, pc, name, mode, addr, st):
        c = self.count
        w = addr >> 13
        suf = {"abs": "", "abx": ",x", "aby": ",y"}[mode]
        if w == 0:
            return self.io(d, pc, name, mode, addr)
        if w == 7:
            self.err(d, pc, "card ROM operand $%04X" % addr)
            return [("jml HwTrapInsn", 4)]
        banks = {s[w] for s in st}
        if not st:
            banks = {None}
        if w in DEFAULT and banks == {DEFAULT[w]}:
            c["absolute, as written"] += 1
            return [("%s a:$%04X%s" % (name, addr, suf), 3)]
        if len(banks) == 1 and None not in banks:
            b = banks.pop()
            if b not in HOMES:
                self.err(d, pc, "bank $%02X has no home" % b)
                return [("jml HwTrapInsn", 4)]
            hb, base = HOMES[b]
            ea = hb << 16 | base | (addr & 0x1FFF)
            if hb == 0x40:
                c["absolute, moved within the data bank"] += 1
                return [("%s a:$%04X%s" % (name, ea & 0xFFFF, suf), 3)]
            if name in LONG_OPS and mode in ("abs", "abx"):
                c["absolute, long to the bank's home"] += 1
                return [("%s f:$%06X%s" % (name, ea, suf), 4)]
            c["absolute, through the data bank"] += 1
            return [("WITHBANK $%02X, {%s a:$%04X%s}" % (hb, name, ea & 0xFFFF, suf), 28)]
        if name in LONG_OPS:
            c["absolute, bank found at run time"] += 1
            kind = {"abs": 3, "abx": 4, "aby": 5}[mode]
            return [("jsl HwFar", 4), (".byte $%02X, %d, $%02X, $%02X" % (LONG_OPS[name], kind, addr & 0xFF,
                                                                         addr >> 8), 4)]
        self.err(d, pc, "%s %s $%04X: bank unknown and no long form" % (name, mode, addr))
        return [("jml HwTrapInsn", 4)]

    def io(self, d, pc, name, mode, addr):
        c = self.count
        if mode != "abs":
            self.err(d, pc, "indexed I/O %s %s $%04X" % (name, mode, addr))
            return [("jml HwTrapInsn", 4)]
        c["I/O"] += 1
        if name in ("sta", "stx", "sty", "stz") and addr in (0x0002, 0x0003):
            c["VDC data port store"] += 1
            return [("jsl HwVdc%s%s" % ("Lo" if addr == 2 else "Hi", name[2].upper()), 4)]
        if name in ("sta", "stx", "sty", "stz"):
            return [("jsl HwSt%s" % name[2].upper(), 4), (".word $%04X" % addr, 2)]
        if name in ("lda", "ldx", "ldy"):
            return [("jsl HwLd%s" % name[2].upper(), 4), (".word $%04X" % addr, 2)]
        if name in ("tsb", "trb"):
            return [("jsl Hw%s" % name.capitalize(), 4), (".word $%04X" % addr, 2)]
        if name in LONG_OPS:
            return [("jsl HwIoRead", 4), (".word $%04X" % addr, 2), ("%s f:IoTemp" % name, 4)]
        self.err(d, pc, "I/O operand on %s" % name)
        return [("jml HwTrapInsn", 4)]


def huc_ends():
    return {"jmp", "bra", "brk"}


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
