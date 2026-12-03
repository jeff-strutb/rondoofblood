#!/usr/bin/env python3
"""room2_regions.py -- a room's palettes by camera region (docs/rondo/SNES_PLAN.md sections 17 and 18, snes/engine/room2_NOTES.txt).

The SNES has 8 background palettes, the HUD takes some of them, and a room may need more than the rest holds. What the camera shows is at most two
screens across and two down (a screen is 256 x 256 pixels, the level map's cell). So the palettes a camera position needs are those of the words of
the (at most 2 x 2) screens it can see: a WINDOW. This module packs a room's words (each with the set of colour tokens its pixels need) into bins of 15
tokens, and gives each bin a SLOT (a SNES palette number) so that two bins that some window shows together never share a slot. A slot then holds
different bins at different camera places; the loader switches them (the palette map of the window, room2_region.s) when the camera key changes.

Everything is exact: no colour is approximated. A room that cannot be coloured with the slots given is reported by the caller, not clamped silently.

Keys. The camera's window key is (ScrollX >> 6, ScrollY >> 6) (the camera's position in 64-pixel steps; ScrollX and ScrollY are the level's pixel
positions, the high byte the level map's cell). A key's window is every pixel a camera at any position of its 64 x 64 step can show: 256 x 224 pixels
from the camera's corner, widened by margin_px each way for a room with a raster effect (bands scroll apart). A word is "in" a key when one of its
8 x 8-tile blocks of the room (64 pixels) is in the window. The keys are those a camera can have in the room's pixel box.
"""
import itertools

BIN = 15


G = 64                          # camera key granularity in pixels: the key is (ScrollX >> 6, ScrollY >> 6)
VIEW_W, VIEW_H = 256, 224


def key_range(cells, margin_px=0):
    """(kx0, ky0, nkx, nky): the first camera key and the number of keys each way for a room of level map cells [(col, row)] (screens of 256 x 256)."""
    xs = [c * 256 for c, _ in cells]
    ys = [r * 256 for _, r in cells]
    xmin, xmax = min(xs), max(xs) + 255
    ymin, ymax = min(ys), max(ys) + 255
    kx0 = (xmin - (VIEW_W - 1) - margin_px) // G
    kx1 = (xmax + margin_px) // G
    ky0 = (ymin - (VIEW_H - 1) - margin_px) // G
    ky1 = (ymax + margin_px) // G
    return kx0, ky0, kx1 - kx0 + 1, ky1 - ky0 + 1


def all_keys(cells, margin_px=0):
    kx0, ky0, nx, ny = key_range(cells, margin_px)
    return [(kx0 + i, ky0 + j) for j in range(ny) for i in range(nx)]


def block_keys(bx, by, margin_px, keyset):
    """The keys whose camera positions can see the 8 x 8 tile block (bx, by) (64 x 64 pixels at 64 bx, 64 by)."""
    xlo, xhi = 64 * bx, 64 * bx + 63
    ylo, yhi = 64 * by, 64 * by + 63
    kxlo = -((-(xlo - (VIEW_W - 1) - margin_px)) // G)
    kxhi = (xhi + margin_px) // G
    kylo = -((-(ylo - (VIEW_H - 1) - margin_px)) // G)
    kyhi = (yhi + margin_px) // G
    return {(kx, ky) for kx in range(kxlo, kxhi + 1) for ky in range(kylo, kyhi + 1) if (kx, ky) in keyset}


def word_windows(foot, keys, margin_px):
    """{word: frozenset of keys that see one of the word's tile blocks}; foot {word: set of (bx, by) blocks, or None for a word that can be anywhere}."""
    keyset = set(keys)
    memo = {}
    out = {}
    cache = {}
    for w, bl in foot.items():
        sig = None if bl is None else frozenset(bl)
        if sig not in cache:
            if sig is None:
                cache[sig] = frozenset(keys)
            else:
                acc = set()
                for b in sig:
                    if b not in memo:
                        memo[b] = block_keys(b[0], b[1], margin_px, keyset)
                    acc |= memo[b]
                cache[sig] = frozenset(acc)
        out[w] = cache[sig]
    return out


def colour_bins(bin_wins, slots):
    """Slots for bins: bin_wins is a list of sets of keys; two bins that share a key conflict. Returns (slot per bin, slots used), by DSATUR then, if it
    uses more than `slots`, an exact search over the bins in order of degree (a node limit); the slots used may exceed `slots`: the caller says it does not fit."""
    n = len(bin_wins)
    adj = [set() for _ in range(n)]
    for i in range(n):
        for j in range(i + 1, n):
            if bin_wins[i] & bin_wins[j]:
                adj[i].add(j)
                adj[j].add(i)

    def dsatur():
        col = [-1] * n
        for _ in range(n):
            best = max((i for i in range(n) if col[i] < 0), key=lambda i: (len({col[j] for j in adj[i] if col[j] >= 0}), len(adj[i]), -i))
            used = {col[j] for j in adj[best] if col[j] >= 0}
            c = 0
            while c in used:
                c += 1
            col[best] = c
        return col
    col = dsatur()
    need = max(col) + 1 if n else 1
    if need > slots:
        order = sorted(range(n), key=lambda i: -len(adj[i]))
        limit = [200000]
        assign = [-1] * n

        def go(k):
            if k == n:
                return True
            limit[0] -= 1
            if limit[0] < 0:
                return False
            i = order[k]
            used = {assign[j] for j in adj[i] if assign[j] >= 0}
            top = max(assign) + 1 if k else 0
            for c in range(min(slots, top + 1)):
                if c not in used:
                    assign[i] = c
                    if go(k + 1):
                        return True
                    assign[i] = -1
            return False
        if go(0):
            col, need = list(assign), slots
    return col, need


def pack_variant(words, toks, wins, order):
    """Words into bins of at most BIN tokens, each word to the bin that adds the fewest (bin, window) pairs, then the fewest new tokens."""
    bins = []                       # [tokens set, windows set, [words]]
    for w in sorted(words, key=order):
        t, ww = toks[w], wins[w]
        best = None
        for i, b in enumerate(bins):
            if len(b[0] | t) <= BIN:
                cost = len(ww - b[1])
                if cost <= len(ww):
                    key = (cost, len(t - b[0]), i)
                    if best is None or key < best[0]:
                        best = (key, i)
        if best is None:
            bins.append([set(t), set(ww), [w]])
        else:
            b = bins[best[1]]
            b[0] |= t
            b[1] |= ww
            b[2].append(w)
    return bins


def centroid(foot_w, keys_w):
    ks = sorted(keys_w)
    if not ks:
        return (0, 0)
    return (sum(k[0] for k in ks) / len(ks), sum(k[1] for k in ks) / len(ks))


def plan(words, toks, foot, cells, margin_px, slots, seed_bins=None):
    """The best region plan found for the room: dict with bins (list of sorted token lists), word_bin {word: bin}, slot_of_bin, slots_used, resident {key: [bins]},
    max_resident (the most bins one window shows), keys. `seed_bins` (a list of token lists from the plain packing) is tried first.
    Words: iterable of words; toks {word: frozenset tokens}; foot {word: set of (bx, by) 8 x 8 tile blocks | None}."""
    keys = all_keys(cells, margin_px)
    wins = word_windows(foot, keys, margin_px)
    cents = {w: centroid(foot[w], wins[w]) for w in words}
    orders = {
        "wide-first-x": lambda w: (-len(wins[w]), cents[w][0], cents[w][1], w),
        "wide-first-y": lambda w: (-len(wins[w]), cents[w][1], cents[w][0], w),
        "x": lambda w: (cents[w][0], cents[w][1], -len(wins[w]), w),
        "y": lambda w: (cents[w][1], cents[w][0], -len(wins[w]), w),
        "tokens": lambda w: (-len(toks[w]), -len(wins[w]), cents[w][0], w),
        "wide-first-tokens": lambda w: (-len(wins[w]), -len(toks[w]), cents[w][0], w),
    }
    per_key = {k: set() for k in keys}
    for w in words:
        for k in wins[w]:
            per_key[k] |= toks[w]
    floor = max((-(-len(v) // BIN) for v in per_key.values()), default=1)
    best = None
    cand = []
    if seed_bins is not None:
        # the plain packing as a candidate: every word to the first seed bin that holds its tokens
        bins = [[set(b), set(), []] for b in seed_bins]
        for w in sorted(words):
            i = next(i for i, b in enumerate(bins) if toks[w] <= b[0])
            bins[i][1] |= wins[w]
            bins[i][2].append(w)
        cand.append(("plain", bins))
    for name, order in orders.items():
        cand.append((name, pack_variant(words, toks, wins, order)))
    for name, bins in cand:
        bw = [b[1] for b in bins]
        col, need = colour_bins(bw, slots)
        resident = {k: [i for i, b in enumerate(bw) if k in b] for k in keys}
        mx = max((len(v) for v in resident.values()), default=0)
        score = (max(need, 1) > slots, need, len(bins), mx)
        if best is None or score < best[0]:
            best = (score, name, bins, col, need, resident, mx)
    _, name, bins, col, need, resident, mx = best
    word_bin = {}
    for i, b in enumerate(bins):
        for w in b[2]:
            word_bin[w] = i
    return {"packer": name, "bins": [sorted(b[0]) for b in bins], "word_bin": word_bin, "slot_of_bin": col, "slots_used": need,
            "resident": resident, "max_resident": mx, "floor": floor, "keys": keys, "margin_px": margin_px}
