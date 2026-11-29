#!/usr/bin/env python3
"""placement.py -- stage 0's sprite graphics placed at build time (Jeff's ruling, PLAN.md 4a, 4b): each stage part a
fixed set of resident cells, plus fixed per-object dynamic slots whose current frame's cells are DMA'd when the frame
changes. Chooses which (part, set) are resident and which objects get slots, and checks both budgets.

    python3 tools/snes/port/placement.py TRACE [--room CELLS]

TRACE: snesbox's `trace obj 402A10 630 3000 220` over the cart's run (the objects' tables $2A10-$303F, then I-RAM
$3000-$321F: the zero page, SaFrames); build/snes/port/stage00-R-meta.json (metasprite.py).

The game's frames are the SA-1's (a trace frame whose SaFrames moved), counted g from the first in game mode $05
(zFrameTick unwrapped, as spriteplan.py counts the measured run). The stage parts are where the original loads sprite
graphics (cellog on Beetle: stage frames 11, 912, 1497, 4652; the run's g is the cart's + 1). An object is drawn when
its frame is not 0 and, with OBJ_SPRITE_ATTR bit 4, on the frames its slot's parity matches (WriteObjectSprites);
its pieces at Y = OBJ_Y + dy, X = OBJ_X + dx (EmitObjectSprites: the +$40/+$20 and -64/-32 cancel), those on the
picture counted; a piece needs window A when it starts above line SPLIT + 2, B when it ends on or below SPLIT - 2.

The budgets: a window holds 128 cells (its 512 tiles); a part's resident cells in a window plus the slots reserved
there (each slot the most cells its object's frames need in that window over the part) at most 128. A vertical blank
carries at most ROOM cells of slot uploads (128 bytes each; default 20: 2,560 bytes, ~15 lines of the ~22 the
vertical blank left the cells in the measured cart, PLAN.md 2, 2c); the uploads of a game frame are the cells of the
frames slot objects changed to (all of the new frame, into its slot).

The choice: per part, every subset of its sets made resident is tried; of those whose windows fit, the one with the
fewest game frames over ROOM, then the lowest peak. None fitting is reported as such (no fallback). Prints the assignment and the numbers; writes build/snes/port/stage00-placement.json.
"""
import collections
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(TOP, "build", "snes", "port")
SPLIT = 160
CAP = 128
LOADS = [11, 912, 1497, 4652]          # the run's stage frames where sprite graphics load (cellog)
REC = 0x630 + 0x220
B = 0x402A10


def frames_of(trace):
    """[(g, [(slot, set, frame, left, x, y)])] for each game frame of the stage."""
    data = open(trace, "rb").read()
    out, last_sa, on, g, tick = [], None, False, 0, 0
    for k in range(len(data) // REC):
        r = data[k * REC:(k + 1) * REC]
        bw, ir = r[:0x630], r[0x630:]
        sa = ir[0x210] | ir[0x211] << 8
        if sa == last_sa:
            continue
        last_sa = sa
        if ir[0x30] != 0x05:
            on = False
            continue
        t = ir[0x32]
        if not on:
            on, g, tick = True, 0, t
        else:
            g += (t - tick) & 0xFF
            tick = t
        at = lambda a, x: bw[a - 0x2A10 + x]
        objs = []
        for x in range(0x58):
            fr = at(0x2A68, x)
            if not fr:
                continue
            if at(0x2B18, x) & 0x10 and not ((x ^ t) & 1):
                continue
            xs = at(0x2BC8, x) | at(0x2B70, x) << 8
            ys = at(0x2CD0, x) | at(0x2C78, x) << 8
            xs = xs - 0x10000 if xs >= 0x8000 else xs
            ys = ys - 0x10000 if ys >= 0x8000 else ys
            objs.append((x, at(0x2A10, x), fr, at(0x2AC0, x), xs, ys))
        out.append((g, objs))
    return out


def main():
    trace = sys.argv[1]
    room = int(sys.argv[sys.argv.index("--room") + 1]) if "--room" in sys.argv else 20
    meta = json.load(open(os.path.join(OUT, "stage00-R-meta.json")))["sets"]

    def pieces(st, fr, left):
        S = meta.get(str(st))
        if not S or fr - 1 >= len(S["frames"]) or not S["frames"][fr - 1]:
            return []
        return S["frames"][fr - 1]["left" if left else "right"]

    def need(st, fr, left, x0, y0):
        """{window: set of cells} the frame draws on the picture."""
        w = {0: set(), 1: set()}
        for o in pieces(st, fr, left):
            n = 32 if o["big"] else 16
            x, y = x0 + o["dx"], y0 + o["dy"]
            if y + n <= 0 or y >= 224 or x + n <= 0 or x >= 256:
                continue
            cs = [o["cell"] + (k & 1) + 2 * (k >> 1) for k in range(4 if o["big"] else 1)]
            if y < SPLIT + 2:
                w[0].update(cs)
            if y + n - 1 >= SPLIT - 2:
                w[1].update(cs)
        return w
    fr = frames_of(trace)
    part_of = lambda g: sum(1 for b in LOADS if g + 1 >= b)
    # per part: each set's cells by window (resident cost); each object's slot size by window; the uploads per frame
    res = collections.defaultdict(lambda: {0: set(), 1: set()})
    slot = collections.defaultdict(lambda: [0, 0])
    prev = {}
    up = []                                     # (g, part, {(part, set): cells uploaded if that set is in slots})
    for g, objs in fr:
        p = part_of(g)
        this = collections.Counter()
        seen = {}
        for (x, st, f, left, xs, ys) in objs:
            w = need(st, f, left, xs, ys)
            for k in (0, 1):
                res[(p, st)][k] |= w[k]
                slot[(p, x, st)][k] = max(slot[(p, x, st)][k], len(w[k]))
            key = (st, f, left)
            if prev.get(x) != key:
                this[(p, st)] += len(w[0]) + len(w[1])
            seen[x] = key
        prev = seen
        up.append((g, p, this))
    parts = sorted(set(p for p, _ in res))
    assign = {}
    report = {"game frames": len(fr), "room cells a vertical blank": room, "parts": {}}
    for p in parts:
        sets = sorted(st for (pp, st) in res if pp == p)
        volume = collections.Counter()
        for g, pp, this in up:
            if pp == p:
                for (q, st), n in this.items():
                    volume[st] += n
        resident = set()

        def fits(resident):
            for k in (0, 1):
                cells = set()
                for st in resident:
                    cells |= res[(p, st)][k]
                slots = sum(v[k] for (pp, x, st), v in slot.items() if pp == p and st not in resident)
                if len(cells) + slots > CAP:
                    return False
            return True
        best = None                             # every choice of resident sets (a part has at most ~8)
        for mask in range(1 << len(sets)):
            r = {st for i, st in enumerate(sets) if mask >> i & 1}
            if not fits(r):
                continue
            pk = [sum(n for (q, st), n in this.items() if st not in r) for g, pp, this in up if pp == p]
            key = (sum(1 for x in pk if x > room), max(pk) if pk else 0, len(r))
            if best is None or key < best[0]:
                best = (key, r)
        resident = best[1] if best else set()
        ok = fits(resident)
        peaks = [sum(n for (q, st), n in this.items() if st not in resident) for g, pp, this in up if pp == p]
        win = []
        for k in (0, 1):
            cells = set()
            for st in resident:
                cells |= res[(p, st)][k]
            slots = sum(v[k] for (pp, x, st), v in slot.items() if pp == p and st not in resident)
            win.append((len(cells), slots))
        report["parts"][p] = {"resident sets": sorted(resident), "slot sets": sorted(set(sets) - resident),
                              "window A resident/slots": win[0], "window B resident/slots": win[1],
                              "windows fit": ok, "game frames": len(peaks),
                              "uploads a frame: most": max(peaks) if peaks else 0,
                              "median": sorted(peaks)[len(peaks) // 2] if peaks else 0,
                              "frames over room": sum(1 for x in peaks if x > room)}
        assign[p] = sorted(resident)
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, "stage00-placement.json"), "w") as f:
        json.dump({"assign": assign, "report": report}, f, indent=1)
    print(json.dumps(report, indent=1))
    bad = any(not r["windows fit"] or r["frames over room"] for r in report["parts"].values())
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
