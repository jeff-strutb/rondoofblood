#!/usr/bin/env python3
"""pack.py -- colour sets packed into a few palettes, as the SNES's palettes must hold them.

Each SNES tile shows one palette of 15 colours (and transparent), so the converter gives
every tile's colour set a palette that holds all of it. `pack(sets)` finds at most 8 bins
of at most 15 colours such that every set is inside one bin:

  - only the sets inside no other set are packed (a bin that holds a set holds its subsets);
  - best fit decreasing: largest set first, each into the bin it grows least, a new bin
    when none has room;
  - if that needs more than the limit, up to 300 more orders, each the sets by size with a
    random shake from random.Random(1), the first that fits being kept (the packing of
    tools/snes/measure/owners.py, which measured it).

The same input always gives the same bins. ValueError when no order found fits, with the
fewest bins any order needed.

    python3 tools/snes/assets/pack.py

packs a few made-up sets and prints the bins (a check that it runs).
"""
import random


def maximal(sets, size):
    """The distinct non-empty sets inside no other, largest first, in a fixed order."""
    out = []
    for s in sorted({frozenset(x) for x in sets if x}, key=lambda x: (-len(x), sorted(x))):
        if len(s) > size:
            raise ValueError(f"a colour set has {len(s)} colours, more than a bin's {size}")
        if not any(s <= k for k in out):
            out.append(s)
    return out


def fit(order, size):
    """Each set into the bin it grows least (the first such bin on a tie), else a new bin."""
    bins = []
    for x in order:
        pick = None
        for b in bins:
            grow = len(b | x) - len(b)
            if len(b) + grow <= size and (pick is None or grow < pick[0]):
                pick = (grow, b)
        if pick:
            pick[1].update(x)
        else:
            bins.append(set(x))
    return bins


def pack(sets, limit=8, size=15):
    """At most `limit` bins (sets of at most `size` colours) holding every one of `sets`."""
    sets = maximal(sets, size)
    best = fit(sets, size)
    if len(best) > limit:
        rnd = random.Random(1)
        for _ in range(300):
            bins = fit(sorted(sets, key=lambda x: -len(x) + rnd.random() * 3), size)
            if len(bins) < len(best):
                best = bins
            if len(best) <= limit:
                break
    if len(best) > limit:
        raise ValueError(f"the colour sets need {len(best)} bins of {size}, more than {limit}")
    return best


def main():
    sets = [{1, 2, 3}, {2, 3}, {4, 5, 6, 7}, set(range(10, 25)), {1, 4}]
    for i, b in enumerate(pack(sets)):
        print(f"bin {i}: {sorted(b)}")


if __name__ == "__main__":
    main()
