#!/usr/bin/env python3
"""owners.py [RUN...]: who holds the palettes, and what fits the SNES (plan open item 1).

Reads build/snes/measure/RUN/owners.jsonl (every run, or the ones named): for frames over the
SNES's 8 sprite palettes, frames with more than 6 background palettes and every 30th frame,
which object drew which sprites with which palettes, and the background's palettes.

The HUD is the objects in slots 85, 86 and 87 (kind 0): the boss gauge, the item box and the
score, hearts and life gauge. Their boxes are fixed: (216,16)-(248,112), (21,28)-(37,44) and
(8,16)-(104,112).

For each way of counting, how many frames need how many palettes:
  as they are         one SNES palette for each PC Engine palette with a visible pixel
  compatible          palettes merged when they agree at every colour index both use
                      (the palette alone is rearranged; no pixel changes)
  re-indexed          sets of colours packed 15 to a palette (pixels re-indexed at build time);
                      a greedy packing, with an exact search where it gives more than 8
  tile by tile        the background and the HUD packed by the colour set of each 8x8 tile,
                      the finest a build-time re-indexing can go; where the greedy packing
                      gives more than 8, 300 shuffled orders are tried
"""
import collections, glob, json, os, sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
START = {"stage_00": 10186, "attract": 0}


def start(n):
    return START.get(n, 27000 if n[:5] in ("stage", "scene") else 20000)


def bits(m):
    return [i for i in range(1, 16) if m >> i & 1]


def compat_bins(sets):          # sets: list of {index: colour}
    out = []
    for s in sorted(sets, key=lambda d: -len(d)):
        for b in out:
            if all(b.get(i, c) == c for i, c in s.items()):
                b.update(s)
                break
        else:
            out.append(dict(s))
    return len(out)


def free_bins(sets):            # sets: list of sets of colours
    out = []
    for s in sorted(sets, key=lambda d: -len(d)):
        best = None
        for b in out:
            u = b | s
            if len(u) <= 15 and (best is None or len(u) - len(b) < best[0]):
                best = (len(u) - len(b), b)
        if best:
            best[1].update(s)
        else:
            out.append(set(s))
    return len(out)


HUD = {(85, 0), (86, 0), (87, 0)}


def fits(sets, k):
    """Whether the colour sets pack into k palettes of 15, by exhaustive search."""
    sets = sorted(set(frozenset(s) for s in sets), key=lambda s: -len(s))
    bins = []

    def go(i):
        if i == len(sets):
            return True
        s = sets[i]
        tried = set()
        for b in range(len(bins)):
            u = bins[b] | s
            if len(u) <= 15 and frozenset(bins[b]) not in tried:
                tried.add(frozenset(bins[b]))
                old = bins[b]
                bins[b] = u
                if go(i + 1):
                    return True
                bins[b] = old
        if len(bins) < k:
            bins.append(set(s))
            if go(i + 1):
                return True
            bins.pop()
        return False
    return go(0)


def maximal(sets):
    """The sets not contained in another: packing these packs them all."""
    keep = []
    for x in sorted(set(frozenset(x) for x in sets), key=lambda x: -len(x)):
        if not any(x <= k for k in keep):
            keep.append(x)
    return keep


def pack_tiles(sets):
    import random
    sets = maximal(sets)
    best = free_bins(sets)
    rnd = random.Random(1)
    for _ in range(300 if best > 8 else 0):
        order = sorted(sets, key=lambda x: -len(x) + rnd.random() * 3)
        bins = []
        for x in order:
            pick = None
            for b in bins:
                u = b | x
                if len(u) <= 15 and (pick is None or len(u) - len(b) < pick[0]):
                    pick = (len(u) - len(b), b)
            if pick:
                pick[1].update(x)
            else:
                bins.append(set(x))
        best = min(best, len(bins))
    return best


def main():
    names = sys.argv[1:] or sorted(os.path.basename(os.path.dirname(p)) for p in
                                   glob.glob(os.path.join(TOP, "build", "snes", "measure", "*", "owners.jsonl")))
    rows = ["sprites with the HUD", "sprites without the HUD", "background", "background and HUD", "HUD alone"]
    tally = {r: {w: collections.Counter() for w in ("as they are", "compatible", "re-indexed")} for r in rows}
    exact = collections.Counter()
    cache = {}
    frames = 0
    hud_sprites = collections.Counter()
    tiles = {"background": collections.Counter(), "background and HUD": collections.Counter()}
    hud_colours = collections.Counter()
    hud_tile = collections.Counter()
    for n in names:
        for line in open(os.path.join(TOP, "build", "snes", "measure", n, "owners.jsonl")):
            r = json.loads(line)
            if r["f"] <= start(n):
                continue
            frames += 1
            pal, bp = r["pal"], r["bgpal"]
            spr, hud = collections.defaultdict(int), collections.defaultdict(int)
            nh = 0
            for o in r["objs"][:-1]:
                d = hud if (o[0], o[1]) in HUD else spr
                nh += o[5] if d is hud else 0
                for q, m in o[10]:
                    d[q] |= m
            hud_sprites[nh] += 1
            bt = [frozenset(t) for t in r["bgtiles"]]
            ht = [frozenset(t) for t in r["hudtiles"]]
            tiles["background"][pack_tiles(bt)] += 1
            tiles["background and HUD"][pack_tiles(bt + ht)] += 1
            if ht:
                hud_colours[len(frozenset().union(*ht))] += 1
                hud_tile[max(len(t) for t in ht)] += 1
            both = collections.defaultdict(int)
            for d in (spr, hud):
                for q, m in d.items():
                    both[q] |= m
            groups = {
                "sprites with the HUD": [(pal, both)],
                "sprites without the HUD": [(pal, spr)],
                "background": [(bp, dict(r["bg"]))],
                "background and HUD": [(bp, dict(r["bg"])), (pal, hud)],
                "HUD alone": [(pal, hud)],
            }
            for name, parts in groups.items():
                byindex = [{i: p[q * 16 + i] for i in bits(m)} for p, d in parts for q, m in d.items()]
                colours = [set(d.values()) for d in byindex]
                tally[name]["as they are"][len(byindex)] += 1
                tally[name]["compatible"][sum(compat_bins([{i: p[q * 16 + i] for i in bits(m)} for q, m in d.items()])
                                              for p, d in parts)] += 1
                f = free_bins(colours)
                tally[name]["re-indexed"][f] += 1
                if f > 8:
                    key = frozenset(frozenset(c) for c in colours)
                    if key not in cache:
                        cache[key] = fits(colours, 8)
                    exact[(name, n, cache[key])] += 1
    print(f"{frames} frames")
    for name in rows:
        print(name)
        for way, c in tally[name].items():
            over = sum(v for k, v in c.items() if k > 8)
            print(f"  {way:12} most {max(c)}; frames over 8: {over};  " + " ".join(f"{k}:{v}" for k, v in sorted(c.items())))
    for name, c in tiles.items():
        print(f"{name}, tile by tile: most {max(c)}; frames over 8: {sum(v for k, v in c.items() if k > 8)};  "
              + " ".join(f"{k}:{v}" for k, v in sorted(c.items())))
    print(f"HUD colours in a frame: {min(hud_colours)} to {max(hud_colours)}; "
          f"most colours in one of its 8x8 tiles: {max(hud_tile)}")
    print("HUD sprites in a frame: " + " ".join(f"{k}:{v}" for k, v in sorted(hud_sprites.items())))
    if exact:
        print("re-indexed over 8 by the greedy packing; whether an exact search fits them in 8:")
        for (name, n, ok), v in sorted(exact.items()):
            print(f"  {name}, {n}: {v} frames, {'fit' if ok else 'do not fit'}")


if __name__ == "__main__":
    main()
