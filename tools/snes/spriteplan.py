#!/usr/bin/env python3
"""spriteplan.py -- stage 0's sprite cell uploads planned at build time (Jeff's ruling, 2026-11-29: the prologue
in finer parts, each one's cells uploaded ahead of it a few a vertical blank; PLAN.md 5.1.5, item 2a).

    python3 tools/snes/spriteplan.py [--report]

Input: the measured run of the prologue on Beetle (pcesnap with census, satlog and cellog on:
build/snes/census/ws00c): each frame's SAT, and zFrameTick (the game's frame count, census column frame_tick).
The game's frames are counted from the stage's first (game mode $05, stage 0): g, zFrameTick unwrapped. For each g,
the 16 x 16 cells each window needs, as sprites.s draws them (a 32 x 32 piece as its four cells; window A for a
piece starting above line SPLIT + 2, B for one ending on or below SPLIT - 2).

The plan, per window (128 slots): the cells needed at g are there by g; ahead of that, at each g, up to PER cells
needed within the next LEAD game frames are brought in, each over the resident cell whose next use is furthest
(only if that is later than the new cell's), never one the frame g or g - 1 uses. The result is a list of loads:
(g, window, cell, the cell it replaces or none). Out: build/snes/native/sprplan.bin, 6 bytes a load, in g order:
g (16), cell | window B << 15 (16), the cell replaced ($FFFF none) (16); then $FFFF. sprites.s (PlanStep) makes the
loads whose g is at most its own game frame less PLAN_MARGIN.
"""
import bisect
import collections
import csv
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
RUN = os.path.join(TOP, "build", "snes", "census", "ws00c")
OUT = os.path.join(TOP, "build", "snes", "native")
SPLIT = 160                     # sprites.s SPLIT
CAP = 128                       # slots a window
LEAD = 30                       # game frames looked ahead
PER = 3                         # cells brought in ahead a game frame, a window
HT = (16, 32, 64, 64)
HM = (~0, ~2, ~6, ~6)


def frames():
    """{g: (cells window A needs, cells window B needs)} over the stage's frames of the measured run."""
    rows = list(csv.DictReader(open(os.path.join(RUN, "census.csv"))))
    sat = open(os.path.join(RUN, "sat.bin"), "rb").read()
    st = [k for k, r in enumerate(rows) if r["game_mode"] == "05" and r["stage"] == "00"]
    need = collections.defaultdict(lambda: (set(), set()))
    g, last = 0, int(rows[st[0]]["frame_tick"], 16)
    for k in st:
        t = int(rows[k]["frame_tick"], 16)
        g += (t - last) & 0xFF
        last = t
        a, b = need[g]
        s = struct.unpack_from("<256H", sat, 512 * k)
        for i in range(64):
            y, x, pat, at = s[4 * i] & 0x3FF, s[4 * i + 1] & 0x3FF, s[4 * i + 2], s[4 * i + 3]
            w, cgy = (32 if at & 0x100 else 16), (at >> 12) & 3
            h = HT[cgy]
            sy, sx = y - 64, x - 32
            if sy + h <= 0 or sy >= 224 or sx + w <= 0 or sx >= 256:
                continue
            no = (pat >> 1) & 0x3FF
            if w == 32:
                no &= ~1
            no &= HM[cgy]
            vf = bool(at & 0x8000)
            rws = h // 16
            for dy in range(rws):
                for dx in range(w // 16):
                    top = sy + 16 * ((rws - 1 - dy) if vf else dy)
                    if top + 16 <= 0 or top >= 224:
                        continue
                    c = (no + dx + 2 * dy) & 0x3FF
                    if top < SPLIT + 2:
                        a.add(c)
                    if top + 15 >= SPLIT - 2:
                        b.add(c)
    n = max(need) + 1
    return [need[i] if i in need else (set(), set()) for i in range(n)]


def plan(seq):
    """The loads for one window's sequence of needs: [(g, cell, replaced or None)], and the cells needed but not
    there at their frame (none if the plan holds)."""
    uses = collections.defaultdict(list)
    for f, s in enumerate(seq):
        for c in s:
            uses[c].append(f)

    def nxt(c, f):
        lst = uses[c]
        i = bisect.bisect_left(lst, f)
        return lst[i] if i < len(lst) else 1 << 30
    res, loads, late = set(), [], 0
    for t, s in enumerate(seq):
        for c in s:
            if c not in res:
                late += 1
                if len(res) >= CAP:
                    v = max((x for x in res if x not in s), key=lambda x: nxt(x, t))
                    res.remove(v)
                    loads.append((t, c, v))
                else:
                    loads.append((t, c, None))
                res.add(c)
        want = []
        for g in range(t + 1, min(len(seq), t + LEAD + 1)):
            for c in sorted(seq[g]):
                if c not in res and c not in want:
                    want.append(c)
        k = 0
        for c in want:
            if k >= PER:
                break
            if len(res) < CAP:
                res.add(c)
                loads.append((t, c, None))
                k += 1
                continue
            cand = [x for x in res if x not in s and (t == 0 or x not in seq[t - 1])]
            if not cand:
                break
            v = max(cand, key=lambda x: nxt(x, t + 1))
            if nxt(v, t + 1) <= nxt(c, t + 1):
                break
            res.remove(v)
            res.add(c)
            loads.append((t, c, v))
            k += 1
    return loads, late


def main():
    fr = frames()
    out, report = [], {}
    for w in (0, 1):
        loads, late = plan([f[w] for f in fr])
        report["AB"[w]] = {"loads": len(loads), "needed late in the plan": late,
                           "most in a game frame": max(collections.Counter(g for g, _, _ in loads).values())}
        out += [(g, c | (w << 15), 0xFFFF if v is None else v) for g, c, v in loads]
    out.sort(key=lambda x: x[0])
    blob = b"".join(struct.pack("<3H", *o) for o in out) + b"\xFF\xFF"
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "sprplan.bin"), "wb") as f:
        f.write(blob)
    report["game frames"] = len(fr)
    report["bytes"] = len(blob)
    with open(os.path.join(OUT, "sprplan.json"), "w") as f:
        json.dump(report, f, indent=1)
    print("spriteplan:", json.dumps(report))
    return 0


if __name__ == "__main__":
    sys.exit(main())
