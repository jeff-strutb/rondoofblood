#!/usr/bin/env python3
"""rooms.py -- the native Mode 3 stage rooms: every translation of the original's data made once, here, at build time.

    python3 tools/snes/native/rooms.py [--stages 02,05,..] [--characters 0,1] [--out DIR] [--summary FILE]

Format and routine contracts: snes/native_plan/format_rooms.md. Engine side: snes/native/rooms.s.

Per room load (the 834 loads bg_load_build / room.py enumerate: stage, character, step, entry whose camera rectangle holds a screen):
  tiles    SNES 8bpp tiles (64 bytes), a pixel = the CGRAM entry of the original entry (stage_cgram), identical grids one tile, X/Y flipped
           duplicates share a tile through the map word's flip bits; slot 0 blank; effect (water, wave, rows) tiles last, each its own slot
  blocks   the 512 blocks of the stage's block set as 16 SNES map words (tile slot, flips; palette bits 0) for blocks whose 16 words are all in the room
  coll     the stage's 512 blocks as the original's 16 words each: the game's own collision form (terrain.s reads bits of the original word)
  cgram    the 256 colours of CGRAM as the section starts
  scripts  the stage's tile scripts as (SNES word, original word) pairs, cursor ops kept
  fx       prepared 8bpp frames of the tile effects + the runs (slot, count, offset) the engine sends, per class
  region   a room over its profile's tiles: tile slots shared by tiles no camera key shows together; the tiles each key holds
`stage_cgram(stage, character)` is the colour layout rule.
"""
import argparse
import collections
import hashlib
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "engine"))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import bg_load_build as B  # noqa: E402  (patches disc.Memory.stage: stage id bit 7 = the second route)
import background  # noqa: E402
import bgfx_data  # noqa: E402
import bgfx_words  # noqa: E402
import blocks  # noqa: E402
import maps  # noqa: E402
import room  # noqa: E402
import room2_regions  # noqa: E402
import sections  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "native", "rooms")
CAP = {"general": 640, "stage0": 384}
RI_UNIT = 30000                 # bytes of one index unit (ri000.s ..)
BLOCKS = 512
CLASS_N = (16, 4, 32, 32)       # states of the four effect classes: water rows by phase, water merge by phase & 3, wave and rows by the original's argument A & $1F


# ---------------------------------------------------------------------------------------------------------------------------------------------
# the colour layout rule

def cgram_of_entries(entries):
    """entry 0 the backdrop; the entries (palette * 16 + index, index 1-15) in ascending order: CGRAM 1-127, then 128 + 16p for p = 7 down to 0, then
    128 + 16p + 1..15 for p = 7 down (a whole sprite group at a time). Returns {entry: CGRAM entry}."""
    out = {}
    for i, e in enumerate(sorted(entries)):
        if i < 127:
            out[e] = 1 + i
        elif i < 135:
            out[e] = 128 + 16 * (7 - (i - 127))
        else:
            j = i - 135
            if j >= 120:
                raise ValueError("more than 255 background entries")
            out[e] = 128 + 16 * (7 - j // 15) + 1 + j % 15
    return out


def groups_taken(n):
    """sprite groups (whole OBJ palettes) the layout takes for n entries."""
    return 0 if n <= 135 else -(-(n - 135) // 15)


_stages = {}


def stage_obj(stage, character):
    k = (stage, character)
    if k not in _stages:
        _stages[k] = Stage(stage, character)
    return _stages[k]


def stage_cgram(stage, character):
    """{original background entry (palette * 16 + index, index 1-15): CGRAM entry} of the stage and character: the union of the entries over all the stage's rooms
    (the words of the screens, the stage's tile-script words, the tiles' effect frames and rows words, the animated tiles' frames: Stage.entries)."""
    return stage_obj(stage, character).cg


# ---------------------------------------------------------------------------------------------------------------------------------------------
# pixels and tiles

def flip_h(g):
    return tuple(g[r * 8 + 7 - x] for r in range(8) for x in range(8))


def flip_v(g):
    return tuple(g[(7 - r) * 8 + x] for r in range(8) for x in range(8))


def canon(g):
    """(canonical grid, flip bits of the map word that show the canonical tile as g): the smallest of the four flips; bit 14 X, bit 15 Y."""
    h = flip_h(g)
    v = flip_v(g)
    hv = flip_v(h)
    best = min(g, h, v, hv)
    if best == g:
        return g, 0
    if best == h:
        return h, 0x4000
    if best == v:
        return v, 0x8000
    return hv, 0xC000


def tile8(g):
    """64 bytes: words r (planes 0 low byte, 1 high), 8 + r (2, 3), 16 + r (4, 5), 24 + r (6, 7); bit 7 the left pixel."""
    out = bytearray(64)
    for r in range(8):
        for x in range(8):
            v = g[r * 8 + x]
            if v:
                bit = 0x80 >> x
                for p in range(8):
                    if v >> p & 1:
                        out[(p >> 1) * 16 + 2 * r + (p & 1)] |= bit
    return bytes(out)


class View:
    """The section's video memory and colours, with the decoded grids of words."""

    def __init__(self, vram, colours):
        self.vram, self.colours, self.cache = vram, colours, {}

    def pattern(self, tile):
        if tile >= 0x800 or tile * 16 + 15 >= len(self.vram):
            return (0,) * 16
        return tuple((self.vram[tile * 16 + k] or 0) for k in range(16))

    def idx(self, word):
        """64 colour indices (row by row) of a PC Engine map word's tile."""
        g = self.cache.get(word)
        if g is None:
            g = self.cache[word] = idx_of(self.pattern(word & 0xFFF))
        return g


def idx_of(pattern):
    return tuple(i for row in background.indices(list(pattern)) for i in row)


def pixels(idx, pal, cg):
    return tuple(cg[pal * 16 + i] if i else 0 for i in idx)


# ---------------------------------------------------------------------------------------------------------------------------------------------
# a stage (one character): rooms, words, effect frames, the colour layout

class Stage:
    def __init__(self, sid, c):
        self.sid, self.c = sid, c
        m = self.m = B.stage_memory(sid, c)
        s = self.s = sections.Sections(m)
        levels = s.maps()
        first = s.byte(s.entries_at) | s.byte(s.entries_at + 1) << 8
        n_entries = (first - s.entries_at) // 2
        screen_of, self.block = maps.Maps(m), blocks.blocks(m)
        self.screen_of = screen_of
        used = sorted({b & 0x7F for mp in levels.values() for b in mp if b & 0x7F})
        self.pce = {}
        for n in used:
            words = [0] * 1024
            try:
                for row, keys in enumerate(screen_of.screen(n)):
                    for col, key in enumerate(keys):
                        for i, word in enumerate(self.block[key]):
                            words[(row * 4 + i // 4) * 32 + col * 4 + i % 4] = word
            except ValueError:
                continue
            self.pce[n] = words
        self.soft = set(bgfx_words.stage_words(m, sid))
        self.views = {}
        self.rooms = []                         # (step, entry, screens, cells {screen: [[col, row]]}, record)
        for step in range(len(levels)):
            level = s.map(step)
            for e in range(n_entries):
                rec = room.record(s, e)
                x0, x1, y0, y1 = rec[6], rec[7], rec[8], rec[9]
                if rec[4] in room.BEYOND_RECORD:
                    x0, x1, y0, y1 = max(0, x0 - 1), min(15, x1 + 1), max(0, y0 - 1), min(15, y1 + 1)
                cells = {}
                for row in range(y0, min(y1, 15) + 1):
                    for col in range(x0, min(x1, 15) + 1):
                        n = level[row * 16 + col] if row * 16 + col < len(level) else 0
                        if n:
                            cells.setdefault(n, []).append([col, row])
                nums = sorted(cells)
                if not nums or any(n >= 128 for n in nums) or any(n not in self.pce for n in nums):
                    continue
                self.rooms.append((step, e, nums, cells, rec))
        import lists                            # the stage's list channels (lists.py): the tiles they rewrite get slots of their own, their map words join the rooms'
        self.lists = lists.scan(self)
        self.fx = {}                            # (class, key) -> per state index grids
        self.prep()

    def view(self, step, entry):
        """The room's start state (lists.py StepLists: the section's list and the lists its entry's stream starts)."""
        key = self.lists.state_of[(step, entry)]
        if key not in self.views:
            sl = self.lists.steps[key]
            self.views[key] = View(sl.vram0, sl.colours)
        return self.views[key]

    def dyn(self, word):
        t = word & 0xFFF
        return bgfx_data.tile_class(self.sid, t) if t < 0x800 else None

    def rows_words(self, step_view):
        """Stage 07's rows effect: the 8 words written to the map at $0FF0 (row 63, columns 48-55) for each argument A & $1F: the first 8 words of the source tile of the
        last of the two runs that write there (destination index 7). Returns [8 words] * 32."""
        src = bgfx_data.sources()["copy8"]
        out = []
        for a in range(32):
            lst, turn = a & 7, (a >> 3) & 3
            r = 4 | ((7 - turn) & 3)
            at = (lst * 8 + r) * 16
            out.append([src[at + 2 * k] | src[at + 2 * k + 1] << 8 for k in range(8)])
        return out

    def room_words(self, r):
        step, e, nums, cells, rec = r
        W = {w for n in nums for w in self.pce[n]} | self.soft | self.lists.map_words.get(self.lists.state_of[(step, e)], set())
        extra = set()
        if self.sid == 7 and any((self.dyn(w) or (0,))[0] == 3 for w in W):
            for ws in self.rows_words(None):
                extra |= set(ws)
        return W, extra

    def init_of(self, view, tile):
        return view.pattern(tile)

    def frame_idx(self, cls, d, init, a):
        """index grid of effect class tile d after the effect in state a (a: the phase, phase & 3, or the original's argument A & $1F)."""
        if cls == 0 or cls == 1:
            st = a
        else:
            st = (a & 7) * 4 + ((a >> 3) & 3)
        return idx_of(bgfx_data.state_words(cls, d, st, list(init)))

    def prep(self):
        """Phase 1: every word of every room decoded (indices only), the entries gathered, the effect keys listed."""
        ent = set()
        core = set()
        keys = collections.defaultdict(set)
        self.room_info = {}
        for r in self.rooms:
            step = r[0]
            view = self.view(step, r[1])
            W, extra = self.room_words(r)
            self.room_info[(r[0], r[1])] = (W, extra)
            for w in W | extra:
                tc = self.dyn(w)
                idx = view.idx(w)
                ent |= {(w >> 12) * 16 + i for i in idx if i}
                if w in W:
                    core |= {(w >> 12) * 16 + i for i in idx if i}
                if tc:
                    cls, d = tc
                    key = (w >> 12, d, view.pattern(w & 0xFFF))
                    keys[cls].add(key)
        for cls in keys:
            for key in sorted(keys[cls]):
                pal, d, init = key
                grids = [self.frame_idx(cls, d, init, a) for a in range(CLASS_N[cls])]
                self.fx[(cls, key)] = grids
                for g in grids:
                    ent |= {pal * 16 + i for i in g if i}
        self.entries_core = set(core)
        ent |= self.anim_entries()
        self.entries = ent
        self.cg = cgram_of_entries(ent)
        self.keys = {cls: sorted(keys[cls]) for cls in keys}

    def listed(self, word):
        """The word's tile is one a list rewrites (lists.py): the word gets a slot of its own, no flip sharing."""
        return (word & 0xFFF) in self.lists.listed and not self.dyn(word)

    def anim_entries(self):
        """The entries the lists' written patterns draw (lists.py StageLists.listed): every palette the stage's words use the tile with, with every index drawn."""
        out = set()
        pals = collections.defaultdict(set)
        for r in self.rooms:
            W, _ = self.room_info[(r[0], r[1])]
            for w in W:
                pals[w & 0xFFF].add(w >> 12)
        for t, idxs in self.lists.listed.items():
            for p in pals.get(t, ()):
                out |= {p * 16 + i for i in idxs if i}
        return out


# ---------------------------------------------------------------------------------------------------------------------------------------------
# one room

def foot_of(st, r):
    """{word: set of 64 x 64 pixel blocks (bx, by) of the level the word is drawn in}."""
    step, e, nums, cells, rec = r
    foot = {}
    for n in nums:
        for col, row in cells[n]:
            for i, w in enumerate(st.pce[n]):
                foot.setdefault(w, set()).add(((col * 32 + i % 32) // 8, (row * 32 + i // 32) // 8))
    return foot


def build_room(st, r):
    step, e, nums, cells, rec = r
    view = st.view(step, e)
    W, extra = st.room_info[(step, e)]
    cg = st.cg
    cap = CAP["stage0" if st.sid == 0 else "general"]
    allw = sorted(W | extra)
    static = [w for w in allw if not st.dyn(w) and not st.listed(w)]
    dynw = [w for w in allw if st.dyn(w)]
    listw = [w for w in allw if st.listed(w)]
    slots = {(0,) * 64: 0}
    images = [bytes(64)]
    grid_of = {}
    snes = {}
    flips_used = 0
    for w in static:
        g = pixels(view.idx(w), w >> 12, cg)
        c, f = canon(g)
        grid_of[w] = c
        if c not in slots:
            slots[c] = len(slots)
            images.append(tile8(c))
        snes[w] = slots[c] | f
        flips_used += 1 if f else 0
    nstatic = len(slots)
    # dynamic: in the stage's key order (class, key), each its own slot after the static ones; the image is the section's start pattern
    dyn_sorted = sorted(dynw, key=lambda w: (st.dyn(w)[0], st.keys[st.dyn(w)[0]].index((w >> 12, st.dyn(w)[1], view.pattern(w & 0xFFF)))))
    for w in dyn_sorted:
        snes[w] = len(images)
        images.append(tile8(pixels(view.idx(w), w >> 12, cg)))
    # the tiles a list rewrites (lists.py): each word its own slot after the effect tiles, the image the section's start pattern
    by_tile = {}
    for w in listw:
        snes[w] = len(images)
        images.append(tile8(pixels(view.idx(w), w >> 12, cg)))
        by_tile.setdefault(w & 0xFFF, []).append(w)
    ntiles = len(images)
    out = dict(step=step, entry=e, nums=nums, words=len(allw), static=nstatic, dyn=len(dynw) + len(listw), ntiles=ntiles, flips=flips_used, snes=snes,
               images=images, split=None, cap=cap, rec=rec, cells=cells, dyn_sorted=dyn_sorted, grid_of=grid_of, static_slots=slots, by_tile=by_tile,
               listed=len(listw))
    if ntiles > cap:
        out["split"] = split_room(st, r, out, view)
    return out


def split_room(st, r, b, view):
    """Tile slots shared over camera keys. A tile (canonical grid) is in a key when one of its 64 x 64 blocks is in the key's window (room2_regions); tiles
    that no key shows together share a slot (colouring); effect tiles and the stage's script words are in every key."""
    step, e, nums, cells, rec = r
    margin = 256 if rec[12] else 0
    foot = foot_of(st, r)
    tfoot = {}
    for w, c in b["grid_of"].items():
        if c == (0,) * 64:
            continue
        if w in st.soft:
            tfoot[c] = None
        elif c not in tfoot or tfoot[c] is not None:
            tfoot[c] = (tfoot.get(c) or set()) | foot.get(w, set())
    tiles = sorted(tfoot, key=lambda c: b["static_slots"][c])
    allcells = sorted({tuple(x) for n in cells for x in cells[n]})
    keys = room2_regions.all_keys(allcells, margin)
    wins = room2_regions.word_windows({t: tfoot[t] for t in tiles}, keys, margin)
    nd = b["dyn"]
    room_for = b["cap"] - 1 - nd
    # every tile its own slot; only as many pairs of tiles with disjoint windows share a slot as the profile needs (the pairs with the smallest windows first,
    # so that a camera key's crossing moves the fewest tiles)
    merges = max(0, len(tiles) - room_for)
    order = sorted(tiles, key=lambda t: (len(wins[t]), b["static_slots"][t]))
    free = list(order)
    pairs = []
    while len(pairs) < merges and free:
        t = free.pop(0)
        for u in free:
            if wins[t].isdisjoint(wins[u]):
                free.remove(u)
                pairs.append((t, u))
                break
    kx0, ky0, nkx, nky = room2_regions.key_range(allcells, margin)
    sk = (min(max((rec[0] * 256 + rec[2]) // 64, kx0), kx0 + nkx - 1), min(max((rec[1] * 256 + rec[3]) // 64, ky0), ky0 + nky - 1))
    return dict(tiles=tiles, wins=wins, pairs=pairs, merges=merges, need=len(tiles) - len(pairs), room_for=room_for, keys=keys, window=(kx0, ky0, nkx, nky),
                start=sk, margin=margin)


def finish_split(st, b):
    """Renumber a split room: the static tiles get slots 1.. in their old order, the two tiles of a pair the same slot; effect tiles follow. Builds the region data:
    shared slots (the pairs), the pool (tile A, tile B of each, 64 bytes each), the table by key (2 bits a shared slot: 0 neither shown, 1 A, 2 B)."""
    sp = b["split"]
    sp["fits"] = sp["need"] <= sp["room_for"]
    if not sp["fits"]:
        return
    tiles = sp["tiles"]
    partner = {}
    for t, u in sp["pairs"]:
        partner[u] = t
    newslot = {}
    n = 0
    for t in tiles:
        if t in partner:
            continue
        n += 1
        newslot[t] = n
    for t, u in sp["pairs"]:
        newslot[u] = newslot[t]
    first_dyn = 1 + n
    snes = {}
    for w, old in b["snes"].items():
        if w in b["grid_of"]:
            c = b["grid_of"][w]
            snes[w] = (0 if c == (0,) * 64 else newslot[c]) | (old & 0xC000)
        else:
            snes[w] = first_dyn + (old - b["static"])
    b["snes"] = snes
    kx0, ky0, nkx, nky = sp["window"]
    sk = sp["start"]
    imgs = [bytes(64)] * first_dyn
    for t in tiles:
        if t not in partner:
            imgs[newslot[t]] = tile8(t)
    shared, pool = [], []
    for t, u in sorted(sp["pairs"], key=lambda p: newslot[p[0]]):
        shared.append((newslot[t], t, u))
        pool += [tile8(t), tile8(u)]
        if sk in sp["wins"][u] and sk not in sp["wins"][t]:
            imgs[newslot[t]] = tile8(u)
    rows = []
    for ky in range(nky):
        row = bytearray()
        for kx in range(nkx):
            k = (kx0 + kx, ky0 + ky)
            bits = 0
            for i, (_, t, u) in enumerate(shared):
                v = 1 if k in sp["wins"][t] else 2 if k in sp["wins"][u] else 0
                bits |= v << (2 * (i % 4))
                if i % 4 == 3 or i == len(shared) - 1:
                    row.append(bits)
                    bits = 0
        rows.append(bytes(row))
    b["images"] = imgs + b["images"][b["static"]:]
    b["ntiles"] = len(b["images"])
    sp.update(shared=[x[0] for x in shared], pool=pool, rows=rows, nshared=len(shared), keybytes=(len(shared) + 3) // 4)


# ---------------------------------------------------------------------------------------------------------------------------------------------
# the stage's block tables, collision form, scripts, effects

def block_table(st, b):
    """512 blocks x 16 SNES words, dense; a block with a word not in the room (no slot) is all 0. Returns (bytes, blocks own to the room, blocks available)."""
    snes = b["snes"]
    own = set()
    for n in b["nums"]:
        for rr in st.screen_of.screen(n):
            own.update(rr)
    out = bytearray()
    avail = 0
    ownok = 0
    for bit in range(2):
        for n in range(256):
            words = st.block[(bit, n)]
            if all(w in snes for w in words):
                out += b"".join(struct.pack("<H", snes[w]) for w in words)
                avail += 1
                ownok += (bit, n) in own
            else:
                out += bytes(32)
    return bytes(out), len(own), ownok, avail


def coll_table(st):
    return b"".join(struct.pack("<H", w) for bit in range(2) for n in range(256) for w in st.block[(bit, n)])


def scripts_blob(st, b):
    """The stage's tile scripts [group][index], each a stream: word map cell, then ops: $01-$7F n pairs (SNES word, original word); $80 next line (cursor =
    the line's start + $40); $81 + word: new cell; $00 end. Directory: word groups; group offsets; item offsets (all from the blob's start)."""
    m, snes = st.m, b["snes"]
    W = bgfx_words
    p = W._word(m, W.SCRIPTS_PTR)
    groups = []
    if p is not None and 0x8000 <= p < 0xE000:
        g0 = W._word(m, p)
        if g0 is not None and p < g0 < p + 64:
            for g in range((g0 - p) // 2):
                table = W._word(m, p + 2 * g)
                first = W._word(m, table)
                items = []
                if first is not None and table < first < table + 512:
                    for i in range((first - table) // 2):
                        s = W._word(m, table + 2 * i)
                        items.append(s if s is not None and 0x8000 <= s < 0xE000 else None)
                groups.append(items)
    streams = []
    rows = []
    for items in groups:
        row = []
        for s0 in items:
            row.append(len(streams) if s0 is not None else None)
            streams.append(flatten(m, s0, snes) if s0 is not None else b"")
        rows.append(row)
    groups = rows
    # layout
    head = 2 + 2 * len(groups)
    tabs = []
    at = head
    for row in groups:
        tabs.append(at)
        at += 2 * len(row)
    sat = at
    soff = []
    for s in streams:
        soff.append(sat)
        sat += len(s)
    blob = struct.pack("<H", len(groups)) + b"".join(struct.pack("<H", t) for t in tabs)
    for row in groups:
        blob += b"".join(struct.pack("<H", soff[i] if i is not None else 0) for i in row)
    blob += b"".join(streams)
    return blob


def flatten(m, start, snes):
    W = bgfx_words
    by, wd = W._byte, W._word
    cell = wd(m, start)
    out = bytearray(struct.pack("<H", cell or 0))
    pend = []
    attr = 0
    a = start + 2
    seen = 0

    def put(words):
        for w in words:
            pend.append(w)

    def flush():
        while pend:
            n = min(len(pend), 0x7F)
            out.append(n)
            for w in pend[:n]:
                out.extend(struct.pack("<HH", snes.get(w, 0), w))
            del pend[:n]

    while seen < 4096:
        seen += 1
        op = by(m, a)
        if op is None:
            break
        a += 1
        if op == 0xFF:
            break
        if op == 0xFE:
            flush()
            out += bytes((0x81,)) + struct.pack("<H", wd(m, a))
            a += 2
        elif op == 0xF0:
            flush()
            out.append(0x80)
        elif op == 0xE0:
            t = wd(m, a)
            if t is None or t == a - 1:
                break
            a = t
        elif op >= 0xD0:
            attr = (attr & 0xF0) | (op & 0x0F)
        elif op >= 0xC0:
            attr = (attr & 0x0F) | (op & 0x0F) << 4
        elif op == 0x00:
            put([by(m, a) | by(m, a + 1) << 8])
            a += 2
        elif op < 0x20:
            t = by(m, a)
            a += 1
            put([attr << 8 | t] * op)
        elif op < 0x40:
            t = by(m, a)
            a += 1
            for i in range(op & 0x1F):
                put([attr << 8 | (t + i) & 0xFF])
        elif op < 0x80:
            t = by(m, a)
            a += 1
            up = op < 0x60
            for _ in range(op & 0x1F):
                put([attr << 8 | t & 0xFF])
                t = (t + 1 if up else t - 1) & 0xFF
                up = not up
        else:
            for i in range(op & 0x3F):
                put([attr << 8 | by(m, a + i)])
            a += op & 0x3F
    flush()
    out.append(0)
    return bytes(out)


def fx_for(st, b, view, pool):
    """The room's effect descriptor: per class the runs (slot, count, byte offset in a state's block) and the far pointers of the stage's frame blobs per state.
    Returns a text list or None; the blobs go to the ROM pool once per stage."""
    cls_present = collections.defaultdict(list)
    for w in b["dyn_sorted"]:
        cls_present[st.dyn(w)[0]].append(w)
    if not cls_present:
        return None
    rec = {}
    for cls in range(4):
        ws = cls_present.get(cls)
        if not ws:
            rec[cls] = None
            continue
        keys = st.keys[cls]
        idxs = [keys.index((w >> 12, st.dyn(w)[1], view.pattern(w & 0xFFF))) for w in ws]
        runs = []
        for w, i in zip(ws, idxs):
            s = b["snes"][w]
            if runs and runs[-1][0] + runs[-1][1] == s and runs[-1][2] // 64 + runs[-1][1] == i:
                runs[-1][1] += 1
            else:
                runs.append([s, 1, i * 64])
        rec[cls] = runs
    return rec


def frame_blobs(st):
    """Per class, per state: the stage's keys in order, 64 bytes each (pixels by the stage's colour layout). A state's block is one ROM blob."""
    out = {}
    for cls, keys in st.keys.items():
        out[cls] = [b"".join(tile8(pixels(st.fx[(cls, key)][a], key[0], st.cg)) for key in keys) for a in range(CLASS_N[cls])]
    return out


def rows_map(st, b):
    """32 states x (8 SNES words, 8 original words) for the rows effect's map words, or None."""
    snes = b["snes"]
    out = bytearray()
    for ws in st.rows_words(None):
        out += b"".join(struct.pack("<H", snes.get(w, 0)) for w in ws)
        out += b"".join(struct.pack("<H", w) for w in ws)
    return bytes(out)


def cgram_image(st, view):
    img = [0] * 256
    img[0] = background.snes_colour(view.colours[0] or 0)
    for e, c in st.cg.items():
        v = view.colours[e] if e < len(view.colours) else None
        img[c] = background.snes_colour(v) if v is not None else 0
    return b"".join(struct.pack("<H", x) for x in img)


# ---------------------------------------------------------------------------------------------------------------------------------------------
# pools and output

class Pool:
    def __init__(self, prefix, unit):
        self.prefix, self.unit = prefix, unit
        self.units, self.where = [], {}

    def put(self, data, align=1):
        key = hashlib.md5(data).digest()
        if key in self.where:
            return self.where[key]
        if len(data) > self.unit:
            raise ValueError(f"a blob of {len(data)} bytes does not fit a unit of {self.unit}")
        for ui, u in enumerate(self.units):
            at = -(-u[0] // align) * align
            if at + len(data) <= self.unit:
                u[1].append((at, data))
                u[0] = at + len(data)
                self.where[key] = (ui, at)
                return ui, at
        self.units.append([len(data), [(0, data)]])
        self.where[key] = (len(self.units) - 1, 0)
        return len(self.units) - 1, 0

    def ref(self, r):
        return f"{self.prefix}{r[0]:03d}+{r[1]}" if r else "0"

    def write(self, out):
        total = 0
        for ui, (end, chunks) in enumerate(self.units):
            buf = bytearray(end)
            for at, d in chunks:
                buf[at:at + len(d)] = d
            open(os.path.join(out, f"{self.prefix}{ui:03d}.bin"), "wb").write(bytes(buf))
            with open(os.path.join(out, f"{self.prefix}{ui:03d}.inc"), "w") as f:
                f.write(f".export {self.prefix}{ui:03d}\n{self.prefix}{ui:03d}:\n    .incbin \"{os.path.join(out, f'{self.prefix}{ui:03d}.bin')}\"\n")
            total += len(buf)
        return total


def fa(pool, r):
    return f"    .faraddr {pool.ref(r)}" if r else "    .faraddr 0"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stages")
    ap.add_argument("--characters", default="0,1")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--summary")
    a = ap.parse_args()
    stages = [int(x, 16) for x in a.stages.split(",")] if a.stages else list(B.NORMAL) + list(B.SECOND)
    chars = [int(x) for x in a.characters.split(",")]
    os.makedirs(a.out, exist_ok=True)
    for fn in os.listdir(a.out):
        if fn.startswith(("RoD", "RoM", "ri0")) or fn in ("report.txt", "summary.json", "top.inc"):
            os.remove(os.path.join(a.out, fn))
    import lists
    rom, msu = Pool("RoD", 0x8000), Pool("RoM", 0x10000)
    lpool = lists.Pool()
    lstats = collections.Counter()
    stage_items = {}
    index = []                      # (label, size, lines)
    loads = []
    report = []
    idx_cells = {}
    for sid in stages:
        for c in chars:
            st = stage_obj(sid, c)
            u, g = len(st.entries), groups_taken(len(st.entries))
            coll_ref = msu.put(coll_table(st))
            fb = {cls: [rom.put(x) for x in bl] for cls, bl in frame_blobs(st).items()}
            tag = f"{sid:02X}_{c}"
            cells = []
            nsteps = 1 + max((r[0] for r in st.rooms), default=-1)
            nent = 1 + max((r[1] for r in st.rooms), default=-1)
            table = {}
            for r in st.rooms:
                b = build_room(st, r)
                view = st.view(r[0], r[1])
                if b["split"]:
                    finish_split(st, b)
                    if not b["split"]["fits"]:
                        report.append(f"OVER stage {sid:02X} c{c} step {r[0]} entry {r[1]:02X}: {b['ntiles']} tiles, {b['split']['need']} colours over {b['split']['room_for']}")
                progs = lists.programs(st.lists, st, b, lstats)
                lslab = f"RoLs_{tag}_{r[0]}_{r[1]:02X}"
                index.append((lslab, 1, lists.room_record(lslab, progs, lpool)))
                tiles = b"".join(b["images"])
                blk, nown, nownok, navail = block_table(st, b)
                scr = scripts_blob(st, b)
                rec = fx_for(st, b, view, rom)
                lab = f"RoRoom_{tag}_{r[0]}_{r[1]:02X}"
                fxlab = reglab = None
                if rec is not None:
                    fxlab = f"RoFx_{tag}_{r[0]}_{r[1]:02X}"
                    lines = [f"{fxlab}:"]
                    sub = []
                    for cls in range(4):
                        if rec[cls]:
                            sl = f"{fxlab}_{cls}"
                            lines.append(f"    .faraddr {sl}")
                            sub.append((sl, rec[cls], cls))
                        else:
                            lines.append("    .faraddr 0")
                    if st.sid == 7 and rec[3]:
                        lines.append(fa(rom, rom.put(rows_map(st, b))))
                    else:
                        lines.append("    .faraddr 0")
                    for sl, runs, cls in sub:
                        n = CLASS_N[cls]
                        keys = st.keys[cls]
                        lines += [f"{sl}:", f"    .word {len(runs)}, {n}"]
                        lines += [f"    .word {s}, {k}, {o}" for s, k, o in runs]
                        for s in range(n):
                            lines.append(fa(rom, fb[cls][s]))
                    index.append((fxlab, 1, lines))
                if b["split"] and b["split"]["fits"]:
                    sp = b["split"]
                    reglab = f"RoReg_{tag}_{r[0]}_{r[1]:02X}"
                    kx0, ky0, nkx, nky = sp["window"]
                    index.append((reglab, 1, [f"{reglab}:", f"    .word {kx0 & 0xFFFF}, {ky0 & 0xFFFF}", f"    .byte {nkx}, {nky}", f"    .word {sp['nshared']}",
                                              f"    .byte {sp['keybytes']}", f"    .word {sp['start'][0] - kx0}, {sp['start'][1] - ky0}",
                                              fa(rom, rom.put(b"".join(struct.pack('<H', x) for x in sp["shared"]))),
                                              f"    .faraddr {reglab}_pool", f"    .faraddr {reglab}_rows"]
                                             + [f"{reglab}_pool:"]
                                             + [fa(rom, rom.put(b"".join(sp["pool"][i:i + 256]))) for i in range(0, len(sp["pool"]), 256)]
                                             + [f"{reglab}_rows:"] + [fa(rom, rom.put(row)) for row in sp["rows"]]))
                tref = msu.put(tiles)
                cref = msu.put(cgram_image(st, view))
                bref = msu.put(blk)
                sref = rom.put(scr)
                index.append((lab, 1, [f"{lab}:", fa(msu, tref), f"    .word {len(tiles)}", f"    .word {b['ntiles']}", fa(msu, cref), f"    .byte {g}",
                                       f"    .byte {1 if reglab else 0}", fa(msu, bref), fa(msu, coll_ref), f"    .faraddr {fxlab or 0}",
                                       fa(rom, sref), f"    .faraddr {reglab or 0}", f"    .faraddr {lslab}"]))
                table[(r[0], r[1])] = lab
                loads.append(dict(stage=sid, c=c, step=r[0], entry=r[1], tiles=b["ntiles"], words=b["words"], static=b["static"], dyn=b["dyn"], flips=b["flips"],
                                  split=bool(b["split"]), fits=(b["split"]["fits"] if b["split"] else True), blocks_own=nown, blocks_own_ok=nownok,
                                  blocks_avail=navail, tiles_bytes=len(tiles), blocks_bytes=len(blk), script_bytes=len(scr),
                                  fx_classes=[k for k in range(4) if rec and rec[k]], entries=len(st.entries), groups=g,
                                  swap=(None if not b["split"] or not b["split"].get("fits") else b["split"]["nshared"])))
            cl = []
            for step in range(nsteps):
                for e in range(nent):
                    cl.append(f"    .faraddr {table[(step, e)]}" if (step, e) in table else "    .faraddr 0")
            for lines in lists.stage_items(tag, st.lists):
                index.append((lines[0].rstrip(":"), 1, lines))
            stage_items[(sid, c)] = tag
            index.append((f"RoIdx_{tag}", 1, [f"RoIdx_{tag}:", f"    .byte {nsteps}", f"    .byte {nent}"] + cl))
            idx_cells[(sid, c)] = tag
            print(f"stage {sid:02X} character {c}: {len(st.rooms)} rooms, {len(st.entries)} entries", flush=True)
    slots = sorted({s for s, _ in idx_cells})
    top = ["RoomStageSlotOf:"]
    so = [255] * 256
    for i, s in enumerate(slots):
        so[s] = i
    for i in range(0, 256, 16):
        top.append("    .byte " + ",".join(str(x) for x in so[i:i + 16]))
    top.append("RoomStageIndex:")
    for s in slots:
        for c in (0, 1):
            top.append(f"    .faraddr RoIdx_{s:02X}_{c}" if (s, c) in idx_cells else "    .faraddr 0")
    top.append("ListStageProf:                  ; by (slot, character) as RoomStageIndex: ptr3 sequences, ptr3 handles, ptr3 sprite mask (lists.py)")
    for s_ in slots:
        for c2 in (0, 1):
            t2 = stage_items.get((s_, c2))
            top += [f"    .faraddr LsSeq_{t2}", f"    .faraddr LsHnd_{t2}", f"    .faraddr LsSpr_{t2}"] if t2 else ["    .faraddr 0, 0, 0"]
    for fn in os.listdir(a.out):
        if fn.startswith("Ls"):
            os.remove(os.path.join(a.out, fn))
    ltotal, ltab = lpool.write(a.out)
    top += ltab
    total = rom.write(a.out) + msu.write(a.out) + ltotal
    # the index text in units of at most RI_UNIT bytes (one ROM bank each, gamebuild's FIXED class); every label exported (the units refer to each other's: ca65 -U)
    def bytes_of(lines):
        n = 0
        for ln in lines:
            t = ln.split(";")[0].strip()
            for d, w in ((".faraddr", 3), (".word", 2), (".byte", 1), (".addr", 2)):
                if t.startswith(d + " "):
                    n += w * len(t[len(d):].split(","))
        return n
    units, cur, size = [], [], 0
    for lab, _, lines in index:
        b = bytes_of(lines)
        if cur and size + b > RI_UNIT:
            units.append(cur)
            cur, size = [], 0
        cur.append(lines)
        size += b
    if cur:
        units.append(cur)
    for i, u in enumerate(units):
        with open(os.path.join(a.out, f"ri{i:03d}.s"), "w") as f:
            labels = [ln[:-1] for lines in u for ln in lines if ln.endswith(":") and not ln.startswith((" ", "\t"))]
            for lab in labels:
                f.write(f".export {lab}\n")
            for lines in u:
                f.write("\n".join(lines) + "\n")
    with open(os.path.join(a.out, "top.inc"), "w") as f:
        f.write(".export RoomStageSlotOf, RoomStageIndex, ListStageProf, LsTileTab\n" + "\n".join(top) + "\n")
    summ = summarize(loads, rom, msu, total)
    print(summ)
    report.append(f"lists: {len(lpool.units)} units, {ltotal} bytes; " + ", ".join(f"{k} {v}" for k, v in sorted(lstats.items())))
    open(a.summary or os.path.join(a.out, "report.txt"), "w").write(summ + "\n" + "\n".join(report) + "\n")
    json.dump(loads, open(os.path.join(a.out, "summary.json"), "w"))
    if os.path.abspath(a.out) == os.path.abspath(OUT):
        sync_stubs(a.out)


STUBS = (("RoD", r"^RoD\d{3}\.inc$", "native ROM data, FIXED class (the SA-1 reads it by address)", True),
         ("RoM", r"^RoM\d{3}\.inc$", "native MSU data, read only by loads (MSU class)", True),
         ("LsD", r"^LsD\d{3}\.inc$", "native list programs, FIXED class (the SA-1 reads them)", True),
         ("LsT", r"^LsT\d{3}\.inc$", "native list tiles, a DMA source only (PAGED class)", True),
         ("ri", r"^ri\d{3}\.s$", "native the room records, index text (FIXED class)", False))


def sync_stubs(out):
    """snes/engine/native_<unit>.s for every unit this run made (the build's native_units_check wants exactly these): written when missing or different, and the
    stubs of units this run did not make removed, so the unit count and the stubs cannot drift apart."""
    import re
    eng = os.path.join(TOP, "snes", "engine")
    want = {}
    for prefix, pat, what, two in STUBS:
        for fn in sorted(os.listdir(out)):
            if re.match(pat, fn):
                name = fn.rsplit(".", 1)[0]
                files = f"{name}.inc, {name}.bin" if two else fn
                want[f"native_{name.lower()}.s"] = (f"; {what}: build product of tools/snes/native/rooms.py (build/snes/native/rooms/{files})\n"
                                                    f".p816\n.segment \"CODE\"\n.include \"build/snes/native/rooms/{fn}\"\n")
    have = {fn for fn in os.listdir(eng) if re.match(r"^native_(rod|rom|lsd|lst|ri)\d{3}\.s$", fn)}
    for fn in sorted(have - set(want)):
        os.remove(os.path.join(eng, fn))
        print(f"stub removed: snes/engine/{fn}")
    for fn, text in want.items():
        path = os.path.join(eng, fn)
        if not os.path.exists(path) or open(path).read() != text:
            open(path, "w").write(text)
            print(f"stub written: snes/engine/{fn}")


def summarize(loads, rom, msu, total):
    n = len(loads)
    t = [l["tiles"] for l in loads]
    lines = [f"loads {n}; tiles per load: max {max(t)}, mean {sum(t) / n:.1f}; over 640 (before the split): {sum(1 for l in loads if l['split'])}",
             "split rooms: " + "; ".join(f"{l['stage']:02X} c{l['c']} step {l['step']} entry {l['entry']:02X}: {l['tiles']} tiles, shared slots {l['swap']}, fits {l['fits']}"
                                         for l in loads if l["split"]),
             f"loads with flips shared: {sum(1 for l in loads if l['flips'])}; tiles over 384: {sum(1 for l in loads if l['tiles'] > 384)}; stage 00 max "
             f"{max((l['tiles'] for l in loads if l['stage'] == 0), default=0)}",
             f"blocks of a room's screens available: {sum(l['blocks_own_ok'] for l in loads)} of {sum(l['blocks_own'] for l in loads)}; "
             f"blocks of the stage available per load: min {min(l['blocks_avail'] for l in loads)}, max {max(l['blocks_avail'] for l in loads)}",
             f"rom units {len(rom.units)}, msu units {len(msu.units)}, {total} bytes in all (deduplicated)"]
    for s in sorted({l["stage"] for l in loads}):
        ls = [l for l in loads if l["stage"] == s]
        lines.append(f"  stage {s:02X}: loads {len(ls)}, tiles max {max(l['tiles'] for l in ls)}, entries {ls[0]['entries']}, groups {ls[0]['groups']}")
    return "\n".join(lines)


if __name__ == "__main__":
    main()
