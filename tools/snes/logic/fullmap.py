#!/usr/bin/env python3
"""fullmap.py -- completes the state map: every name of asm/rondo/include/ram.inc gets exactly one native placement.

    python3 tools/snes/logic/fullmap.py

Reads snes/game/state.map and snes/game/map.d/*.map except its own two outputs, and writes

  snes/game/map.d/full.map      every base RAM byte ($2000-$3FFF) the other fragments leave out:
                                  zero page ($2000-$20FF)  -> the direct page, $3000 + the zero-page address, one byte line a name;
                                  a pair NameLo/NameHi (also Low/High) of two names in base RAM above the zero page whose
                                  extents (the distance to the next name, among the bytes still free) agree -> one word line
                                  "Name", ArrayLo and ArrayHi of N elements being one word[N];
                                  every other free byte -> a byte line under its ram.inc name; a run of bytes before a name
                                  has the name "RamAt<address>". The free runs keep their order and spacing, so Name+k and
                                  an array read past its name behave as in the original.
  snes/game/map.d/outside.map   RAM the game uses outside base RAM (the SNES's BW-RAM banks $42-$43, 24-bit addressed)
  snes/game/WORDS.txt           every word line of every fragment: new name, the two original names, element count

Everything is placed in the free bytes of internal RAM $3100-$36FF and BW-RAM $6100-$7FFF, the largest free run first.
Run it once; re-running regenerates both files from the other fragments. The result is checked by statemap.py.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import statemap as S  # noqa: E402

GAME = os.path.join(S.TOP, "snes", "game")
OWN = ("full.map", "outside.map")
# RAM the game uses outside base RAM: name, bank:address of the original, size, what it is. Found from the disassembly:
# the stores to ram.inc names of $4000 and up (SaveBuffer.., RichterKind8Path, RichterWallPushBits) and the two buffers the
# disc replay found written (docs/rondo/SNES_PLAN.md section 9.1). Every other RAM bank holds loaded code and data.
OUTSIDE = [
    ("SaveWorkArea", 0x6A, 0x7D00, 0x300, "the backup file in RAM and the file menu's variables (ram.inc Save*, Menu*), bank $6A $7D00-$7FFF", True),
    ("StageVramCopy", 0x68, 0x9C00, 0x400, "the stage's VRAM copy buffer written in stages $0C and $10, bank $68 $9C00-$9FFF", False),
    ("RichterKind8Path", 0x6D, 0xD1DE, 0x100, "kind 8's path buffer: four bytes by the count, index width bounds it to 256", False),
    ("Stage08PointBuffer", 0x6D, 0xBB66, 0x100, "the buffer the stage 8 loader writes by Y at ram.inc's RichterWallPushBits+1 (a constant table in Richter's overlay; index width bounds it to 256); OverlayRamBB66 and OverlayRamBBA6 are its first and second 64 bytes (pointerbanks.map)", False),
    # Names the converters made up for overlay work RAM too big for the native window (no original address known to them: bank 0).
    ("StartPieceChainBuffer", 0x00, 0x0000, 192, "stage 6's start-piece chain buffer 1 (enemies_stage06_temp.s)", False),
    ("StartPieceChainBuffer2", 0x00, 0x0000, 192, "stage 6's start-piece chain buffer 2", False),
    ("StartPieceChainBuffer3", 0x00, 0x0000, 192, "stage 6's start-piece chain buffer 3", False),
    ("StartPieceChainBuffer4", 0x00, 0x0000, 192, "stage 6's start-piece chain buffer 4", False),
    ("StageBlockTiles", 0x6F, 0xA9EC, 5652, "the stages' tile block tables, bank $6F $A9EC-$BFFF, built by the stage loader (snes/game/DATA_NEEDED.txt): the second tables at +$0000 (64 bytes a block), the bitmaps at +$00C0 etc.", False),
]
# Arrays the original reads past the named bytes: the line is made this long and the names inside it become aliases (name -> bytes).
EXTEND = {"StageVramBuffer": 256, "LevelFullWalk": 3}
XBASE = 0x420000


def lines_of(paths):
    for p in paths:
        for ln in open(p):
            yield ln


def main():
    paths = [p for p in S.map_files() if os.path.basename(p) not in OWN]
    m = S.Map(paths)
    names = S.ram_names()
    base = {n: a for n, a in names.items() if 0x2000 <= a < 0x4000}
    placed = set(m.native) | m.none
    free_orig = lambda o: o not in placed and o not in S.STACK_PAGE          # noqa: E731
    by_addr = {}
    for n, a in sorted(base.items(), key=lambda kv: (kv[1], kv[0])):
        by_addr.setdefault(a, []).append(n)
    addrs = sorted(by_addr)

    def extent(a):
        """Bytes from a up to the next name or the first placed byte."""
        nxt = next((x for x in addrs if x > a), 0x4000)
        e = 0
        while a + e < nxt and free_orig(a + e - 0x2000):
            e += 1
        return e

    taken = set()           # original offsets given a line here
    out = ["# Made by tools/snes/logic/fullmap.py. Do not edit: re-run it. Every base RAM byte the other fragments leave out.\n"]
    # ---- the direct page: the original's zero page, byte for byte ----
    zp = []
    for a in addrs:
        if a >= 0x2100:
            break
        o = a - 0x2000
        if not free_orig(o):
            continue
        n = by_addr[a][0]
        e = extent(a)
        zp.append((n, a, e))
        taken.update(range(o, o + e))
    out.append("# ---- zero page, on the direct page at $3000 + its address ----\n")
    for n, a, e in zp:
        out.append(f"{n:28} ${0x3000 + a - 0x2000:04X}   {'byte' if e == 1 else f'byte[{e}]':11} {n}\n")
    # unnamed zero page bytes before the first name of a run
    for o in range(0x100):
        if free_orig(o) and o not in taken:
            e = 0
            while o + e < 0x100 and free_orig(o + e) and o + e not in taken:
                e += 1
            out.append(f"{f'RamAt{0x2000 + o:04X}':28} ${0x3000 + o:04X}   {'byte' if e == 1 else f'byte[{e}]':11} ${0x2000 + o:04X}\n")
            taken.update(range(o, o + e))
    # ---- the native free space ----
    used = set(m.original) | set(m.nbytes) | {0x3000 + (a - 0x2000) for a in range(0x2000, 0x2100)}
    runs, cur = [], None
    for a in list(range(0x3100, 0x3700)) + list(range(0x6100, 0x8000)):
        if a in used:
            cur = None
            continue
        if cur is not None and cur[1] == a:
            cur[1] += 1
        else:
            cur = [a, a + 1]
            runs.append(cur)
    # ---- words ----
    words = []
    seen = set()
    for n in sorted(base):
        mm = re.match(r"(\w+?)(Lo|Low)$", n)
        if not mm or base[n] < 0x2100:
            continue
        hi = mm.group(1) + {"Lo": "Hi", "Low": "High"}[mm.group(2)]
        if hi not in base or base[hi] < 0x2100:
            continue
        lo_a, hi_a = base[n], base[hi]
        if not free_orig(lo_a - 0x2000) or not free_orig(hi_a - 0x2000):
            continue
        cnt = min(extent(lo_a), extent(hi_a))
        words.append((mm.group(1), n, hi, cnt))
        seen.update(range(lo_a - 0x2000, lo_a - 0x2000 + cnt))
        seen.update(range(hi_a - 0x2000, hi_a - 0x2000 + cnt))
    taken |= seen
    # ---- the free runs of original bytes (not zero page, not taken) ----
    orig_runs = []
    ext = {base[n] - 0x2000: c for n, c in EXTEND.items() if n in base and free_orig(base[n] - 0x2000)}
    o = 0x100
    while o < 0x2000:
        if o in ext:
            if not all(free_orig(x) and x not in taken for x in range(o, o + ext[o])):
                sys.exit(f"fullmap: {o + 0x2000:04X}: an extended array runs into placed bytes")
            orig_runs.append((o, ext[o]))
            o += ext[o]
        elif free_orig(o) and o not in taken:
            e = o
            while e < 0x2000 and free_orig(e) and e not in taken and (e == o or (e + 0x2000) not in by_addr):
                e += 1
            orig_runs.append((o, e - o))
            o = e
        else:
            o += 1
    # ---- allocate: words, then the byte runs; the largest first into the largest native run ----
    items = [("word", w, 2 * w[3]) for w in words] + [("run", r, r[1]) for r in orig_runs]
    items.sort(key=lambda it: -it[2])
    out.append("\n# ---- words: the low and the high byte of one quantity, one word (snes/game/WORDS.txt lists them) ----\n")
    word_lines, run_lines = [], []
    for kind, it, size in items:
        run = next((r for r in sorted(runs, key=lambda r: r[0] - r[1]) if r[1] - r[0] >= size), None)
        if run is None:
            sys.exit(f"fullmap: no free native run of {size} bytes for {it}")
        at = run[0]
        run[0] += size
        if kind == "word":
            stem, lo, hi, cnt = it
            word_lines.append((at, f"{stem:28} ${at:04X}   {f'word[{cnt}]' if cnt > 1 else 'word':11} {lo} {hi}\n"))
        else:
            o, n = it
            a = 0x2000 + o
            name = by_addr[a][0] if a in by_addr else f"RamAt{a:04X}"
            tok = name if a in by_addr else f"${a:04X}"
            run_lines.append((at, f"{name:28} ${at:04X}   {f'byte[{n}]' if n > 1 else 'byte':11} {tok}\n"))
    out += [l for _, l in sorted(word_lines)]
    out.append("\n# ---- every other free byte, one line a run to the next name; the runs keep their order and spacing ----\n")
    out += [l for _, l in sorted(run_lines)]
    with open(os.path.join(GAME, "map.d", "full.map"), "w") as f:
        f.write("".join(out))
    # ---- outside base RAM ----
    xo = ["# Made by tools/snes/logic/fullmap.py. Do not edit. RAM the game uses outside base RAM, in BW-RAM banks $42-$43\n"
          "# (24-bit addresses: lda f:NAME,x; the window at $6000 does not reach them).\n"
          "#   NAME  ADDRESS  xbyte[N]  BANK:ADDRESS [alias]     BANK:ADDRESS is the PC Engine RAM bank and logical address\n"]
    at = XBASE
    for name, bank, addr, size, what, alias in OUTSIDE:
        xo.append(f"{name:24} ${at:06X} xbyte[{size}]   {bank:02X}:{addr:04X}{' alias' if alias else ''}   # {what}\n")
        at += (size + 0xF) & ~0xF
    with open(os.path.join(GAME, "map.d", "outside.map"), "w") as f:
        f.write("".join(xo))
    # ---- WORDS.txt, from every fragment as the checked map reads it ----
    m2 = S.Map()
    rows = [("# Every merged word: NEW NAME, the original low-byte name, the original high-byte name, element count.\n"
             "# A converter replaces each access to the two originals by one 16-bit access to the new name (rep #$20 ... doubled index).\n"
             "# Made by tools/snes/logic/fullmap.py. Do not edit.\n")]
    for name, addr, kind, count, origs, size in m2.lines:
        if kind == "word":
            rows.append(f"{name} {origs[0]} {origs[1]} {count}\n")
    with open(os.path.join(GAME, "WORDS.txt"), "w") as f:
        f.write("".join(rows))
    nbytes = sum(1 for o in m2.native)
    print(f"fullmap: {len(zp)} zero page names, {len(words)} new words, {len(orig_runs)} byte runs, "
          f"{len(m2.lines)} lines, {nbytes} base RAM bytes placed, {len(rows) - 1} words in WORDS.txt; outside base RAM {len(OUTSIDE)} regions")


if __name__ == "__main__":
    sys.exit(main())
