#!/usr/bin/env python3
"""scenepic_build.py -- the picture packages of every full-screen scene outside stage play, read from the disc and written as ca65 data.

    python3 tools/snes/engine/scenepic_build.py [--out DIR] [--src DIR] [--report]

What a scene picture is in the original: the scene's overlay holds a table of VRAM lists (disc scene pairs: the overlay's table at $9802, the
numbers below $80; tools/snes/assets/video.py runs them); a list draws a picture by writing the background table (BAT, VRAM $0000-$0FFF) and the
pattern memory ($1100 up). The scene's own load list (the disc op $82/$83) puts the base patterns in. This tool takes every list that writes background
cells as one UNIT (a picture or the part of one a list draws) and converts it, with the patterns its cells name, to SNES data:

  - cells: the PC Engine BAT is 64 x 64 cells (MWR $50: 64 wide, 64 tall) in every scene but the title's first list (list 0 of the front end, MWR $30: 128 x 32).
    A 64 x 64 table is the SNES's 64 x 64 map (four 32 x 32 screens, TL TR BL BR); the 128 x 32 title list is folded onto 64 columns (cell column c on column
    c & 63, a cell that is not blank winning; the logo's columns 6-24 and the ground strip's 64-97 are on different rows: no cell is lost).
  - patterns: a PC Engine 4bpp tile and a SNES 4bpp tile are the same 32 bytes (the VDC's word r holds planes 0 and 1 of row r, word 8 + r planes 2 and 3; bit 7
    leftmost), so a tile is copied as it is. Re-indexing is the choice of tile NUMBERS: each distinct tile content of a set gets one number from 1 (0 is the blank
    tile; a tile whose pixels are all 0 is blank), at most 1023 a set. Pixel 0 stays pixel 0: the SNES's colour 0 of every palette is transparent and shows the
    backdrop (CGRAM 0), as the PC Engine's index 0 of every background palette shows colour 0 of palette 0 (background.py, room.py).
  - palettes: the PC Engine palette P (0-15) of a cell is the SNES palette the set's table says (P < 8: P itself; P >= 8: a free SNES palette, or one whose used
    indices are disjoint), the colour positions stay as they are (position j of the SNES palette is the PC Engine's entry P * 16 + j): bg_pal's palette-to-palette
    map (BgPalMapPalettes). Every colour write of the original (fades, cycles, effect lists) reaches the right CGRAM entry through it with no table of colours here.
  - sets: units that agree on every tile number they share (same tile number, same content) and together name at most 1023 contents (703 beside the file menu's
    320 tiles of text regions) and 8 SNES palettes are one SET: loaded once, with the screen off, when its first unit is drawn. A tile number the PC Engine game
    redefines between two pictures gives two sets.
  - a list that names more tiles than a set holds (the front end's list $0A and scene $0A's list 6) is cut into bands of rows, each a unit (band k is unit
    256 * k + list).

Writes, into SRC (default snes/engine): scenepic_dNNN.s (data, one bank each, every item self-contained or importing its tile blobs), scenepic_idx.s (the tables
and MenuSceneLoad_NN); into OUT (default build/snes/engine/scenepic): the tile blobs (.bin, included by the data files) and report.txt.
"""
import argparse
import collections
import os
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import disc  # noqa: E402
import video  # noqa: E402
import background  # noqa: E402
import pack  # noqa: E402

CAP = 1023                      # tile numbers 1..1023 of a set (0 blank)
REGION_TILES = 320              # the file menu's five text regions of 64 tiles
REGION_SLOT = 704               # their first tile number
BANK_MAX = 30000                # bytes of one data file
BLOB_MAX = 28000
STAGE_UNIT_MAX = 16640          # bytes a unit may have: the run-time staging area $42:6300-$A3FF (scenepic_defs.inc SPS_UNIT); the loader fetches a unit's bytes from rondo.msu into it
STAGE_LUT_MAX = 4096            # SPS_LUT: a set's tile-number table
STAGE_PAL_MAX = 1024            # SPS_PAL: a set's palette table or map blob
SMALL = 192                     # cells a unit may have and be drawn with the screen on
REGION_KEYS = (0x1400, 0x45C0, 0x4C00, 0x49C0, 0x7000)
GROUPS = {"front": [(0x196, 0x1A5)]}        # tiles a runtime write names beside the ones the lists' cells name (TitleTileRows: $96 + 0/4/8/12, 16 tiles)
FRONT_MENU_FROM = 0x0C                      # front-end lists from here on are the file menu's, name entry's and their pages: they draw text through the regions

WORLDS = [
    # name, scenes loaded in order (the game's), kind
    ("front", [4, 6], "front"),
    ("ending", [7, 8, 9], "plain"),
    ("s02", [0x02, 0x03], "plain"),
    ("s0a", [0x0A, 0x0B], "plain"),
    ("s0c", [0x0C, 0x0D], "plain"),
    ("s0e", [0x0E, 0x0F], "plain"),
    ("s58", [0x58, 0x59], "plain"),
    ("s5a", [0x5A, 0x5B], "plain"),
    ("s5c", [0x5C, 0x5D], "plain"),
    ("cont", None, "stage"),
]
# scene number -> (world, does it initialise the world: the first scene of its group)
SCENE_ROLE = {4: ("front", 1), 6: ("front", 0), 7: ("ending", 1), 8: ("ending", 0), 9: ("ending", 0),
              0x02: ("s02", 1), 0x03: ("s02", 0), 0x0A: ("s0a", 1), 0x0B: ("s0a", 0), 0x0C: ("s0c", 1), 0x0D: ("s0c", 0),
              0x0E: ("s0e", 1), 0x0F: ("s0e", 0), 0x58: ("s58", 1), 0x59: ("s58", 0), 0x5A: ("s5a", 1), 0x5B: ("s5a", 0),
              0x5C: ("s5c", 1), 0x5D: ("s5c", 0)}


def blank_words():
    return (0,) * 16


class World:
    def __init__(self, name, seq, kind):
        self.name, self.kind = name, kind
        m = disc.Memory()
        if kind != "front":
            m.start()
        vb = video.Video(m, 0)
        m.on_call = vb.call
        if kind == "front":
            for n in seq:
                m.scene(n)
        elif kind == "stage":
            m.stage(0, 0)
        else:
            for n in seq:
                m.scene(n)
        m.on_call = None
        self.base = vb.vram
        if kind == "stage":
            first = m.bank[0x6C][0x1802] | m.bank[0x6C][0x1803] << 8
            v = video.Video(m, 0)
            m.on_call = None
            lst = v.byte(first + 2 * 0x6C) | v.byte(first + 2 * 0x6C + 1) << 8
            w = video.Video(m, 0)
            w.run_list(lst)
            self.lists = {0x6C: w}
        else:
            self.lists = video.tables(m, 0)
        self.units = {}


def tile_words(vram, t):
    return [vram[t * 16 + i] for i in range(16)]


def content_of(world, unit_vram, t, carrier=None):
    """The 16 words of tile t as the unit's picture shows it: the unit's own words, the scene's base, else the carrier list's (None if undefined everywhere)."""
    if t >= 0x800:
        return blank_words()
    own = tile_words(unit_vram, t)
    base = tile_words(world.base, t)
    if any(w is not None for w in own):
        return tuple(o if o is not None else (b if b is not None else 0) for o, b in zip(own, base))
    if any(w is not None for w in base):
        return tuple(b if b is not None else 0 for b in base)
    if carrier is not None:
        return carrier
    return None


def used_indices(words):
    mask = 0
    for r in background.indices(list(words)):
        for x in r:
            mask |= 1 << x
    return mask & ~1


class Unit:
    def __init__(self, world, num, v):
        self.world, self.num, self.v = world, num, v
        self.cells = {a: v.vram[a] for a in range(0x1000) if v.vram[a] is not None}
        self.fold = world.name == "front" and num == 0
        self.menu = world.name == "front" and num >= FRONT_MENU_FROM
        self.shadow = world.name in ("front", "cont")
        self.content = {}               # tile number -> content tuple
        self.undefined = 0
        self.carrier_note = ""
        self.sprite_patterns = 0
        self.key = (world.name, num)

    def referenced(self):
        return sorted({w & 0xFFF for w in self.cells.values() if (w & 0xFFF) < 0x800})


def resolve(world, units):
    """Fill every unit's tile contents: own words, base, else a carrier list (the list that defines most of the still undefined tiles)."""
    defs = {}                           # list number -> {tile: content} of what the list itself writes
    for num, v in world.lists.items():
        d = {}
        for t in range(0x800):
            w = tile_words(v.vram, t)
            if any(x is not None for x in w):
                d[t] = tuple(x if x is not None else 0 for x in w)
        defs[num] = d
    for u in units:
        undefined = set()
        for t in u.referenced():
            c = content_of(world, u.v.vram, t)
            if c is None:
                undefined.add(t)
            else:
                u.content[t] = c
        notes = []
        while undefined:
            best, cover = None, set()
            for num, d in defs.items():
                if num == u.num:
                    continue
                got = {t for t in undefined if t in d}
                if len(got) > len(cover):
                    best, cover = num, got
            if not cover:
                break
            for t in cover:
                u.content[t] = defs[best][t]
            notes.append(f"{best:02X}:{len(cover)}")
            undefined -= cover
        u.undefined = len(undefined)
        for t in undefined:
            u.content[t] = blank_words()
        u.carrier_note = " ".join(notes)
        for g in GROUPS.get(world.name, ()):
            if any(g[0] <= t <= g[1] for t in u.content):
                for t in range(g[0], g[1] + 1):
                    if t not in u.content:
                        c = content_of(world, u.v.vram, t)
                        u.content[t] = c if c is not None else blank_words()
        own = {t for t in range(0x110, 0x800) if any(x is not None for x in tile_words(u.v.vram, t))}
        u.sprite_patterns = len(own - set(u.content))


def cell_words(u):
    return u.cells


def entries_of(u, cell_word):
    """(PC Engine palette, content) of a cell if it draws anything, else None."""
    t = cell_word & 0xFFF
    c = u.content.get(t) if t < 0x800 else None
    if c is None or not any(c):
        return None
    return (cell_word >> 12, c)


def mode_a(units, force=False):
    """Identity palettes: {PC palette: SNES palette} or None. Contents are shared by number: every tile number must mean one content in the set."""
    pal = {}
    for u in units:
        for w in u.cells.values():
            e = entries_of(u, w)
            if e:
                pal[e[0]] = pal.get(e[0], 0) | used_indices(e[1])
    return assign_palettes(pal, force), pal


def fewest_bins(sets):
    try:
        return [sorted(b) for b in pack.pack(sets, limit=8, size=15)]
    except ValueError:
        return None


class ModeB:
    """Palette entries packed into at most 8 SNES palettes (room.py's by-entry packing): a tile is redrawn with the positions of the bin that holds its entries."""

    def __init__(self, units):
        self.need = {}
        for u in units:
            for w in u.cells.values():
                e = entries_of(u, w)
                if e and e not in self.need:
                    p, c = e
                    self.need[e] = frozenset((p, i) for i in range(1, 16) if used_indices(c) >> i & 1)
        self.bins = fewest_bins(list(self.need.values())) if self.need else []
        self.ok = self.bins is not None
        if not self.ok:
            self.tiles = 0
            return
        self.place, self.tile_of = {}, {}
        self.slots = {}
        for e, ent in self.need.items():
            k = next(k for k, b in enumerate(self.bins) if ent <= set(b))
            pos = {x: self.bins[k].index(x) + 1 for x in ent}
            rows = background.indices(list(e[1]))
            data = background.snes_tile([[pos.get((e[0], i), 0) if i else 0 for i in row] for row in rows])
            if data not in self.slots:
                self.slots[data] = len(self.slots) + 1
            self.place[e] = (k, self.slots[data])
        self.tiles = len(self.slots)

    def pce_to_snes(self):
        out = collections.defaultdict(list)
        for k, b in enumerate(self.bins):
            for j, (p, i) in enumerate(b, 1):
                out[p * 16 + i].append(k * 16 + j)
        return out

    def blob(self):
        """bg_pal.inc's BgPalMap: 256 bytes by entry (0 not drawn, 1-$7F one CGRAM colour, $80 + n a record), the record count, the records' offsets, the records."""
        m = bytearray(1024)
        recs = []
        p2s = self.pce_to_snes()
        for ent in range(256):
            places = p2s.get(ent)
            if not places:
                continue
            if len(places) == 1:
                m[ent] = places[0]
            else:
                m[ent] = 0x80 + len(recs)
                recs.append(places)
        m[256] = len(recs)
        at = 512
        for n, places in enumerate(recs):
            struct.pack_into("<H", m, 257 + 2 * n, at)
            m[at] = len(places)
            m[at + 1:at + 1 + len(places)] = bytes(places)
            at += 1 + len(places)
        if at > 1024 or len(recs) > 127:
            raise SystemExit("palette map blob overflow")
        return bytes(m)


class Set:
    def __init__(self, world):
        self.world = world
        self.units = []
        self.map = {}                   # tile number (PC Engine) -> content (mode A)
        self.contents = {}              # content -> slot (mode A)
        self.menu = False
        self.mode = "A"
        self.b = None

    def feasible(self, extra):
        units = self.units + [extra]
        menu = self.menu or extra.menu
        cap = CAP - (REGION_TILES if menu else 0)
        keep_a = True
        m = {}
        for u in units:
            for t, c in u.content.items():
                if t in m and m[t] != c:
                    keep_a = False
                m[t] = c
        contents = {c for c in m.values() if any(c)}
        if keep_a and len(contents) <= cap:
            a, _ = mode_a(units)
            if a is not None:
                return "A", None, menu
        if self.world.name in ("front", "cont"):
            return None
        b = ModeB(units)
        if b.ok and b.tiles <= cap:
            return "B", b, menu
        if keep_a and len(contents) <= cap:
            return "F", None, menu
        return None

    def score(self, u):
        mine = {c for c in self.map.values() if any(c)} if self.mode in ("A", "F") else {c for x in self.units for c in x.content.values() if any(c)}
        return len({c for c in u.content.values() if any(c)} & mine)

    def add(self, u, found):
        mode, b, menu = found
        self.mode, self.b, self.menu = mode, b, menu
        self.forced = mode == "F"
        self.units.append(u)
        for t, c in u.content.items():
            self.map[t] = c
        for c in sorted({c for c in u.content.values() if any(c)}):
            if c not in self.contents:
                self.contents[c] = len(self.contents) + 1


def assign_palettes(pal, force=False):
    """PC Engine palette -> SNES palette (0-7) or None: P < 8 itself, P >= 8 a free palette else one whose indices are disjoint; with force, else the one
    whose used indices overlap least (their colours then differ from the original's: the picture is approximate)."""
    out = {}
    taken = {}
    for p in sorted(pal):
        if p < 8:
            out[p] = p
            taken[p] = pal[p]
    for p in sorted(pal):
        if p < 8:
            continue
        free = [k for k in range(8) if k not in taken]
        if free:
            out[p] = free[0]
            taken[free[0]] = pal[p]
            continue
        fit = [k for k in range(8) if taken[k] & pal[p] == 0]
        if not fit:
            if not force:
                return None
            fit = [min(range(8), key=lambda k: bin(taken[k] & pal[p]).count("1"))]
        out[p] = fit[0]
        taken[fit[0]] |= pal[p]
    return out


def palette_table(a):
    tab = []
    for p in range(16):
        if p in a:
            tab.append(a[p])
        elif p < 8:
            tab.append(p)
        else:
            tab.append(0xFF)
    return tab


def split_oversize(world, u, report):
    """A unit over the cap: bands of rows, each as many rows as keep the distinct tiles (and palettes) within one set; band k is unit num + 256 * k."""
    cap = CAP - (REGION_TILES if u.menu else 0)
    bands, cur, seen = [], [], set()
    by_row = collections.defaultdict(dict)
    for a, w in u.cells.items():
        by_row[a >> 6][a] = w
    for r in range(64):
        row_contents = {u.content.get(w & 0xFFF) for w in by_row[r].values() if (w & 0xFFF) < 0x800}
        row_contents = {c for c in row_contents if c is not None and any(c)}
        if len(seen | row_contents) > cap and cur:
            bands.append(cur)
            cur, seen = [], set()
        cur.append(r)
        seen |= row_contents
    if cur:
        bands.append(cur)
    out = []
    for k, rows in enumerate(bands):
        h = Unit(world, u.num + 256 * k, u.v)
        keep = set(rows)
        h.cells = {a: w for a, w in u.cells.items() if (a >> 6) in keep}
        h.menu, h.fold, h.shadow = u.menu, u.fold, u.shadow
        h.content = {t: c for t, c in u.content.items() if t in {w & 0xFFF for w in h.cells.values()}}
        h.sprite_patterns = u.sprite_patterns
        h.carrier_note = u.carrier_note
        h.rows = (rows[0], rows[-1])
        out.append(h)
    return out


def grid_of(u, ring):
    """The BAT cells as {(row, col): PC Engine word} on the SNES 64 x 64 map: stride 64, the 128-wide list folded."""
    g = {}
    if not u.fold:
        for a, w in u.cells.items():
            g[(a >> 6, a & 63)] = w
        return g, 0
    conflicts = 0
    for a, w in sorted(u.cells.items()):
        r, c = a >> 7, a & 127
        key = (r, c & 63)
        t = w & 0xFFF
        nb = t < 0x800 and any(u.content.get(t, blank_words()))
        old = g.get(key)
        if old is None:
            g[key] = w
        else:
            ot = old & 0xFFF
            ob = ot < 0x800 and any(u.content.get(ot, blank_words()))
            if nb and not ob:
                g[key] = w
            elif nb and ob and old != w:
                conflicts += 1
    return g, conflicts


def clip(w):
    return (w & 0xF000) if (w & 0xFFF) >= 0x800 else w


def make_records(g):
    """VRAM records (mapindex, count, [PC Engine words in the SNES run order]) from the grid: per quadrant, runs of full 32-cell rows merged."""
    recs = []
    for q in range(4):
        r0, c0 = (q >> 1) * 32, (q & 1) * 32
        r = 0
        while r < 32:
            row = [g.get((r0 + r, c0 + c)) for c in range(32)]
            if all(x is not None for x in row):
                rows = [row]
                r2 = r + 1
                while r2 < 32 and len(rows) < 32:
                    nxt = [g.get((r0 + r2, c0 + c)) for c in range(32)]
                    if any(x is None for x in nxt):
                        break
                    rows.append(nxt)
                    r2 += 1
                words = [x for rr in rows for x in rr]
                recs.append((q * 0x400 + r * 32, len(words), words))
                r = r2
                continue
            c = 0
            while c < 32:
                if row[c] is None:
                    c += 1
                    continue
                e = c
                while e < 32 and row[e] is not None:
                    e += 1
                recs.append((q * 0x400 + r * 32 + c, e - c, list(row[c:e])))
                c = e
            r += 1
    return recs


def shadow_off(mapidx):
    q, r, c0 = mapidx >> 10, (mapidx >> 5) & 31, mapidx & 31
    return (r * 256 + ((q & 1) * 32 + (q >> 1) * 64 + c0) * 2) & 0xFFFF


def shadow_image(u):
    """The 128 x 32 shadow of the folded title list in the core's layout: row * 128 + column, PC Engine words, 0 where the list wrote nothing."""
    img = [0] * 4096
    for a, w in u.cells.items():
        img[a] = clip(w)
    return img


class Item:
    def __init__(self, name, lines, size, needs=()):
        self.name, self.lines, self.size, self.needs = name, lines, size, list(needs)


def words_lines(label, words):
    out = [f"{label}:"]
    for i in range(0, len(words), 8):
        out.append("    .word " + ", ".join(f"${w:04X}" for w in words[i:i + 8]))
    return out


def pack_files(items, src, binname):
    """First-fit items into files of at most BANK_MAX bytes; returns {item name: file number}."""
    files = []
    where = {}
    for it in items:
        for i, f in enumerate(files):
            if f[0] + it.size <= BANK_MAX:
                f[0] += it.size
                f[1].append(it)
                where[it.name] = i
                break
        else:
            files.append([it.size, [it]])
            where[it.name] = len(files) - 1
    for i, (size, its) in enumerate(files):
        lines = [f"; scenepic data unit {i}: written by tools/snes/engine/scenepic_build.py", ".p816", '.segment "CODE"', ".a8", ".i8"]
        need = set()
        have = {it.name for it in its}
        for it in its:
            need |= {n for n in it.needs if n not in have}
        for n in sorted(need):
            lines.append(f".import {n}")
        for it in its:
            lines.append(f".export {it.name}")
        for it in its:
            lines += it.lines
        with open(os.path.join(src, f"scenepic_d{i:03d}.s"), "w") as f:
            f.write("\n".join(lines) + "\n")
    return where, files


def bake_a(sets_obj, table):
    slot = sets_obj.contents

    def f(u, w):
        t = w & 0xFFF
        c = u.content.get(t) if t < 0x800 else None
        k = table[w >> 12] if table[w >> 12] != 0xFF else 0
        s_ = slot[c] if (c is not None and any(c)) else 0
        return s_ | (k & 7) << 10
    return f


def bake_b(b):
    def f(u, w):
        e = entries_of(u, w)
        if e is None:
            return 0
        k, s_ = b.place[e]
        return s_ | (k & 7) << 10
    return f


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "scenepic"))
    ap.add_argument("--src", default=os.path.join(TOP, "snes", "engine"))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for f in os.listdir(a.src):
        if f.startswith("scenepic_d") and f.endswith(".s"):
            os.remove(os.path.join(a.src, f))
    items = []
    report = []
    world_info = []
    unit_size = {}
    total_tiles = total_cells = total_bandsets = 0
    for wi, (name, seq, kind) in enumerate(WORLDS):
        w = World(name, seq, kind)
        shadow_world = kind in ("front", "stage")
        units = []
        for num in sorted(w.lists):
            if num >= 0x80 and kind != "stage":
                continue
            u = Unit(w, num, w.lists[num])
            if u.cells:
                units.append(u)
        resolve(w, units)
        final = []
        for u in units:
            cap = CAP - (REGION_TILES if u.menu else 0)
            if len({c for c in u.content.values() if any(c)}) > cap:
                bands = split_oversize(w, u, report)
                report.append(f"{name} list {u.num:02X}: {len({c for c in u.content.values() if any(c)})} distinct tiles, cut into bands of rows "
                              + " ".join(f"{h.num:03X}:rows {h.rows[0]}-{h.rows[1]}" for h in bands))
                final += bands
            else:
                final.append(u)
        sets = []
        for u in sorted(final, key=lambda u: -len(u.content)):
            best, bscore, bfound = None, -1, None
            for st in sets:
                found = st.feasible(u)
                if found is None:
                    continue
                sc = st.score(u)
                if sc > bscore:
                    best, bscore, bfound = st, sc, found
            if best is None:
                best = Set(w)
                sets.append(best)
                bfound = best.feasible(u)
                if bfound is None:
                    raise SystemExit(f"{name} unit {u.num:03X} does not fit a set alone ({len({c for c in u.content.values() if any(c)})} tiles)")
            best.add(u, bfound)
        set_names = []
        bakers = {}
        for si, s in enumerate(sets):
            sname = f"sp_{name}_set{si}"
            if s.mode in ("A", "F"):
                a_pal, pal_used = mode_a(s.units, s.mode == "F")
                tab = palette_table(a_pal)
                slots = len(s.contents) + 1
                tiles = bytearray(32 * slots)
                for c, slot in s.contents.items():
                    tiles[slot * 32:slot * 32 + 32] = struct.pack("<16H", *c)
                bakers[si] = bake_a(s, tab)
                palblob = bytes(tab)
            else:
                slots = len(s.b.slots) + 1
                tiles = bytearray(32 * slots)
                for data, slot in s.b.slots.items():
                    tiles[slot * 32:slot * 32 + 32] = data
                bakers[si] = bake_b(s.b)
                palblob = s.b.blob()
            parts = []
            k = 0
            for off in range(0, len(tiles), BLOB_MAX):
                chunk = bytes(tiles[off:off + BLOB_MAX])
                bn = f"{sname}_t{k}"
                open(os.path.join(a.out, bn + ".bin"), "wb").write(chunk)
                items.append(Item(bn, [f"{bn}:", f'    .incbin "{bn}.bin"'], len(chunk)))
                parts.append((off // 2, bn, len(chunk)))
                k += 1
            lut = {}
            if shadow_world:
                for t, c in s.map.items():
                    lut[t] = s.contents[c] if any(c) else 0
            if s.menu:
                regions = {}
                for ri, key in enumerate(REGION_KEYS):
                    rt = bytearray(32 * 64)
                    for j in range(64):
                        t = (key >> 4) + j
                        c = None
                        for u in s.units:
                            c = u.content.get(t)
                            if c is not None:
                                break
                        if c is None:
                            c = content_of(w, [None] * 0x8000, t)
                        rt[j * 32:j * 32 + 32] = struct.pack("<16H", *(c if c is not None else blank_words()))
                        if t not in regions:
                            regions[t] = REGION_SLOT + ri * 64 + j
                    bn = f"{sname}_r{ri}"
                    open(os.path.join(a.out, bn + ".bin"), "wb").write(bytes(rt))
                    items.append(Item(bn, [f"{bn}:", f'    .incbin "{bn}.bin"'], len(rt)))
                    parts.append(((REGION_SLOT + ri * 64) * 16, bn, len(rt)))
                lut.update(regions)
            pairs = sorted(lut.items())
            if 4 * len(pairs) + 2 > STAGE_LUT_MAX or len(palblob) > STAGE_PAL_MAX:
                raise SystemExit(f"{name} set {si}: tile-number table {4 * len(pairs) + 2} bytes or palette table {len(palblob)} bytes over the staging areas")
            lutname = f"{sname}_lut"
            items.append(Item(lutname, words_lines(lutname, [x for t, slot in pairs for x in (t, slot)] or [0]), 4 * len(pairs) + 2))
            palname = f"{sname}_pal"
            items.append(Item(palname, [f"{palname}:"] + ["    .byte " + ", ".join(f"${x:02X}" for x in palblob[i:i + 16]) for i in range(0, len(palblob), 16)], len(palblob)))
            lines = [f"{sname}:", f"    .word {slots}", f"    .byte {len(parts)}, {(1 if s.menu else 0) | (2 if s.mode == 'B' else 0)}", f"    .word {len(pairs)}",
                     f"    .faraddr {lutname}", f"    .faraddr {palname}"]
            needs = [lutname, palname]
            for vr, bn, n in parts:
                lines.append(f"    .word ${vr:04X}")
                lines.append(f"    .faraddr {bn}")
                lines.append(f"    .word {n}")
                needs.append(bn)
            items.append(Item(sname, lines, 12 + 7 * len(parts), needs))
            set_names.append(sname)
            total_tiles += slots
            report.append(f"{name} set {si}: mode {s.mode}{' (APPROXIMATE colours: more palettes than the SNES holds)' if s.mode == 'F' else ''}, units {' '.join('%03X' % u.num for u in s.units)}; {slots} tiles"
                          f"{' (%d tile numbers)' % len(pairs) if pairs else ''}"
                          + (f", palettes {sorted(pal_used)} -> {tab[:8]}" if s.mode in ("A", "F") else f", {len(s.b.bins)} palettes by entry")
                          + (" +regions" if s.menu else ""))
        unit_names = {}
        for u in sorted(final, key=lambda u: u.num):
            si = next(i for i, s in enumerate(sets) if u in s.units)
            g, conflicts = grid_of(u, None)
            recs = make_records(g)
            uname = f"sp_{name}_u{u.num:03X}"
            flags = (1 if u.fold else 0) | (2 if (u.shadow and not u.fold and shadow_world) else 0)
            ncells = sum(c for _, c, _ in recs)
            spr = 1 if u.sprite_patterns else 0
            needs = []
            shn = ""
            if u.fold:
                shn = f"{uname}_sh"
                items.append(Item(shn, words_lines(shn, shadow_image(u)), 8192))
                needs.append(shn)
            lines = [f"{uname}:", f"    .byte {si}", f"    .word {len(recs)}", f"    .byte {flags}", f"    .word {ncells}", f"    .byte {spr}",
                     f"    .faraddr {shn}" if u.fold else "    .faraddr 0"]
            body = []
            bake = bakers[si]
            for i, (mi, cnt, words) in enumerate(recs):
                baked = [bake(u, x) for x in words]
                pce = flags & 2
                lines.append(f"    .word ${mi:04X}, {cnt}, {uname}_w{i}, {uname}_p{i if pce else 0}, ${shadow_off(mi) if pce else 0xFFFF:04X}" if pce else
                             f"    .word ${mi:04X}, {cnt}, {uname}_w{i}, 0, $FFFF")
                body += words_lines(f"{uname}_w{i}", baked)
                if pce:
                    body += words_lines(f"{uname}_p{i}", [clip(x) for x in words])
            lines += body
            usize = 10 + 10 * len(recs) + 2 * ncells * (2 if flags & 2 else 1)
            if usize > STAGE_UNIT_MAX:
                raise SystemExit(f"{name} unit {u.num:03X} is {usize} bytes, more than the staging area ({STAGE_UNIT_MAX})")
            items.append(Item(uname, lines, usize, needs))
            unit_size[uname] = usize
            unit_names[u.num] = uname
            total_cells += ncells
            report.append(f"{name} unit {u.num:03X}: set {si}, {len(recs)} records, {ncells} cells, {len({c for c in u.content.values() if any(c)})} tiles"
                          f"{', FOLD conflicts %d' % conflicts if u.fold else ''}{', carriers ' + u.carrier_note if u.carrier_note else ''}"
                          f"{', %d cell tiles undefined' % u.undefined if u.undefined else ''}{', sprite patterns also' if spr else ''}")
        world_info.append((name, unit_names, set_names, 1 if shadow_world else 0))
    where, files = pack_files(items, a.src, None)
    L = ["; scenepic index: written by tools/snes/engine/scenepic_build.py", ".p816", '.segment "CODE"', ".a8", ".i8"]
    allnames = {n for _, un, sn, _ in world_info for n in list(un.values()) + sn}
    for n in sorted(allnames):
        L.append(f".import {n}")
    L += [".export ScenePicWorldTab, ScenePicSceneWorld, ScenePicZero, ScenePicContWorld"]
    for sc in sorted(SCENE_ROLE):
        L.append(f".export MenuSceneLoad_{sc:02X}")
    L.append("ScenePicWorldTab:")
    for name, un, sn, shadow in world_info:
        L.append(f"    .faraddr sp_{name}_units, sp_{name}_sets")
        L.append(f"    .byte {shadow}, {len(sn)}, {1 + max(un) // 256}")
        L.append(f"    .faraddr sp_{name}_usz")             # +9: a word a unit number, the unit's bytes (the loader's fetch length from rondo.msu)
    for name, un, sn, shadow in world_info:
        L.append(f"sp_{name}_units:")
        for i in range(256 * (1 + max(un) // 256)):
            L.append(f"    .faraddr {un[i]}" if i in un else "    .faraddr 0")
        L.append(f"sp_{name}_usz:")
        for i in range(256 * (1 + max(un) // 256)):
            L.append(f"    .word {unit_size[un[i]]}" if i in un else "    .word 0")
        L.append(f"sp_{name}_sets:")
        for s in sn:
            L.append(f"    .faraddr {s}")
    L.append("ScenePicSceneWorld:")
    row = []
    for sc in range(256):
        if sc in SCENE_ROLE:
            wn, first = SCENE_ROLE[sc]
            wi = [x[0] for x in world_info].index(wn)
            row.append(wi | (0x80 if first else 0))
        else:
            row.append(0xFF)
    for i in range(0, 256, 16):
        L.append("    .byte " + ", ".join(f"${x:02X}" for x in row[i:i + 16]))
    L.append("ScenePicContWorld:")
    L.append(f"    .byte {[x[0] for x in world_info].index('cont')}")
    L.append("ScenePicZero:")
    L.append("    .res 2048, 0")
    for sc in sorted(SCENE_ROLE):
        wn, first = SCENE_ROLE[sc]
        wi = [x[0] for x in world_info].index(wn)
        L.append(f"MenuSceneLoad_{sc:02X}:")
        if first:
            L += [f"    lda #${wi:02X}", "    jsl ScenePicLoadWorld__L", "    rts"]
        else:
            L.append("    rts")
    open(os.path.join(a.src, "scenepic_idx.s"), "w").write("\n".join(L) + "\n")
    rep = os.path.join(a.out, "report.txt")
    size = sum(f[0] for f in files)
    with open(rep, "w") as f:
        f.write("\n".join(report) + "\n")
        f.write(f"data files: {len(files)}, items {len(items)}, tiles {total_tiles}, cells {total_cells}, bytes {size}\n")
    print(f"scenepic: {len(WORLDS)} worlds, {sum(len(un) for _, un, _, _ in world_info)} units, {sum(len(sn) for _, _, sn, _ in world_info)} sets, "
          f"{total_tiles} tiles, {total_cells} cells; {len(files)} data files, {size} bytes of data (report {rep})")


if __name__ == "__main__":
    main()
