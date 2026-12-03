#!/usr/bin/env python3
"""scenes.py -- the native front end world (scenes 4 and 6, overlay 00C5: title, file menu, name entry) as SNES-form data.

    python3 tools/snes/native/scenes.py [--out DIR] [--no-compare]

Nothing PC Engine is left for the run time. Every translation is made here, once. The input is the disc alone: tools/snes/assets (disc.py's replay of the scene
loads, video.py's interpreter of the VRAM lists), tools/snes/engine/vlist_build.py's copy list parser (read only). tools/snes/engine/scenepic_build.py and its
output are NOT used, and no recorded dump is read to build anything (the dump build/snes/runs/pce/file.video is read only by the comparison at the end).

What the world is. Overlay 00C5 holds two tables: the VRAM lists (table $9802, numbers $00-$1C here) and the copy lists ($829F, numbers 0-7). A VRAM list writes
the background table (PC Engine VRAM words $0000-$0FFF: cell = row * 64 + column, the title's list 0 is 128 wide) and pattern words ($1100 and up: tile n =
words n * 16). The PC Engine pattern memory is state: a list defines the tiles of the lists after it. What each picture's tiles hold is therefore resolved here
from the state the game's own order gives it: the list's own writes, else its CARRIER's (the list the game runs first to define the tiles: CARRIER below, with
the evidence), else the scene loads, else blank.

SNES form made here (snes/native_plan/format_scenes.md has the whole format):
  tile slots    one SNES BG1 tile slot (VRAM word slot * 16, the same 32 bytes as the PC Engine's 16 words) for each tile NUMBER a set's pictures name; slot 0 blank;
                a tile whose pixels are all 0 is slot 0. Numbers, not contents, so a later write to one tile (the file screen's waves, the title's font patch) is one slot.
  map words     slot | SNES palette << 10 (the PC Engine map word has no flips), at SNES BG1 map $4000 as four 32 x 32 screens TL TR BL BR.
  palettes      per set: PC Engine palette P -> SNES BG palette q (identity for P < 8, a free q for P >= 8), 16 bytes, $FF = not drawn.
  sets          the lists of one family (same carrier) are one set, loaded once with the screen off (bulk); a set's tile numbers fit 1,023 slots (703 beside the menu's
                five 64-tile text regions at slots 704-1023). List $0A (1,364 tile numbers) is two bands of rows, each its own set.
  records       7 bytes each, the engine's VRAM queue record (VMADD word, source word, source bank byte, length word in bytes): the routines send them as they are.
  waves         copy list 0: 8 frames of 12 tiles (384 bytes) to the wave tiles' slots every hold + 1 = 5 frames; copy list 1: the six 16-cell map states of its steps;
                copy lists 2-7: 7-cell map runs. Steps are command streams the channel step reads (format_scenes.md).
"""
import argparse
import collections
import hashlib
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "engine"))
import disc as adisc  # noqa: E402   tools/snes/assets/disc.py: the scene loads
import video  # noqa: E402
import vlist_build  # noqa: E402     read only: Overlay.parse_copy, the copy list parser (RunListChannel00C5's format)

OUT = os.path.join(TOP, "build", "snes", "native", "scenes")
DUMP = os.path.join(TOP, "build", "snes", "runs", "pce", "file.video")

CAP = 1023                      # tile slots 1..1023 of a set (slot 0 blank)
REGION_TILES = 320              # the five text regions of the menu layer, 64 tiles each, slots 704-1023 (scenepic_NOTES.txt; menu_text_NOTES.txt NEEDS 3)
REGION_SLOT = 704
REGION_TILE = (0x140, 0x45C, 0x4C0, 0x49C, 0x700)   # the five text regions' first tile numbers (RegionPce $1400 $45C0 $4C00 $49C0 $7000 / 16)
MENU_FROM = 0x0C                # lists from here on are the file menu's, name entry's and their pages (they draw text through the regions)
SMALL = 192                     # cells a unit may have and be sent with the screen on (the queue); more: the screen goes off and the bulk queue is used
MAP_BASE = 0x4000               # SNES VRAM word of BG1's map
NLISTS = 0x1D                   # lists $00-$1C of the overlay's table $9802
WAVE_LIST0 = 0                  # copy list 0: the file screen's waves on channel 7
WAVE_TILES = list(range(0x144, 0x150))      # tile numbers $144-$14F (words $1440-$14FF): the copy list 0's destination, BACKGROUND tiles (map word $3144 names them)
TITLE_RUNTIME_TILES = list(range(0x196, 0x1A6))   # tiles the title's runtime write names (TitleTileRows: tile $96 + 0/4/8/12 + attribute $31; title.s:257, scenepic_NOTES GROUPS)

# The state each list's tiles are read in. Evidence (the original's game state, checked against the recorded dumps in build/snes/measure and build/snes/runs/pce,
# never used as input): list 07's 439 tiles are list 04's (attract a11/a12/a15), list 09's 734 are list 08's (a18-a20), the file screen's 44 tiles are list 0D's
# (file.video, 38 of 44 identical and the 6 others are the waves), lists 00/02/03 are the scene loads' (a01, a06, a08); the file menu's code starts list $0D first
# (file_menu.s:208) and then every page list over it. Lists 14-18 and 1C are the menu's captions and highlight boxes (their cells at $0130 and $0564/$0575/$0424 in a
# 64-wide table, in the file menu's columns 32-63), also over $0D.
CARRIER = {0x07: 0x04, 0x09: 0x08}
for _n in (0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x1B, 0x1C):
    CARRIER[_n] = 0x0D
FAMILY_LOADER = {0x04: 0x04, 0x08: 0x08, 0x0D: 0x0D}   # a carrier list is the loader of its family's set (it draws no cells of its own, or its own picture)
# Palettes the file screen's pictures use beyond the lists' cells: the game recolours text runs (RecolorTextRun, file_menu.s) and copy list 1's map words carry 0, 15, 3.
# The recoloured values are the overlay's TextPalettes table ($6F:A91B), not in the scene loads; the original's file screen holds palettes 0 1 2 3 4 6 (file.video).
EXTRA_PALETTES = {0x0D: {0, 1, 2, 3, 4, 5, 6, 15}}      # 5: the record page's cleared entries (DrawRecordList, X $51)
# Tile-only lists that patch a picture's tiles in place: list $01 (the title's font tiles $110-$134) is started by TitleScreenBegin (title_steps.s:226) right after list $00's
# picture (TitleSetUp, title_steps.s:97): it patches the set of list $00. List $0C writes $7000-$77FF, the sprite cell region of the story scenes' text (obj2's): no records.
PATCH_TARGET = {0x01: 0x00}
BANDS = {0x0A: (24,)}           # list $0A: rows 0-23 band 0, rows 24-63 band 1 (NATIVE_PLAN "Settled earlier")
WIDTH = {0x00: 128}             # the title's list 0 is a 128 x 32 table (ex_scrsiz 3); every other list is 64 wide (MWR $50)

# ----------------------------------------------------------------------------------------------------------------------------------------------------------------


class Log(video.Video):
    """video.Video that also keeps every write in order: (entry number, address, word)."""

    def __init__(self, memory, base=None):
        super().__init__(memory, 0)
        if base is not None:
            self.vram = list(base)
        self.log = []

    def put(self, low, high, low_from=None, high_from=None):
        a = self.addr & 0xFFFF
        if a < 0x8000:
            self.log.append((len(self.entries) - 1, a, low | high << 8))
        super().put(low, high, low_from, high_from)


def tile_words(vram, t):
    if not 0 <= t < 0x800:
        return (0,) * 16
    return tuple((vram[t * 16 + i] or 0) for i in range(16))


def blank(words):
    return not any(words)


def cell_blank(vram, w):
    """A map word draws nothing: its tile is blank, or is not a pattern tile ($100-$7FF: below is the table itself, above is past the video memory)."""
    t = w & 0xFFF
    return not 0x100 <= t < 0x800 or blank(tile_words(vram, t))


class World:
    def __init__(self):
        self.m = adisc.Memory()
        self.s0 = video.Video(self.m, 0)
        self.m.start()
        self.m.on_call = None
        self.s0.vram = list(self.s0.vram)
        table = self.m.bank[0x6C][0x1802] | self.m.bank[0x6C][0x1803] << 8
        self.table = table
        self.ov = vlist_build.Overlay("00C5", self.m)
        self.runs = {}
        self.base = {}

    def run(self, n):
        """List n run on the state its carrier leaves (the scene loads when it has none)."""
        if n in self.runs:
            return self.runs[n]
        base = self.s0.vram
        c = CARRIER.get(n)
        if c is not None:
            base = self.run(c).vram
        v = Log(self.m, base)
        lst = v.byte(self.table + 2 * n) | v.byte(self.table + 2 * n + 1) << 8
        v.run_list(lst)
        self.runs[n] = v
        return v


class Unit:
    """One picture: the cells of a list (or of a band of it) in SNES BG1 map cells."""

    def __init__(self, n, band, world):
        self.n, self.band = n, band
        self.name = "%02X" % n + ("" if band is None else "b%d" % band)
        v = world.run(n)
        self.v = v
        self.width = WIDTH.get(n, 64)
        cells = collections.OrderedDict()        # (row, col) in the SNES map -> (entry, word)
        self.conflicts = 0
        self.dropped = 0
        for entry, a, w in v.log:
            if a >= 0x1000:
                continue
            r, c = a // self.width, a % self.width
            if self.width == 128:
                c &= 63                          # the fold: column c on column c & 63 (scenepic_NOTES.txt: 128 x 32 onto the SNES's 64 columns)
            if band is not None:
                lo = 0 if band == 0 else BANDS[n][band - 1]
                hi = 63 if band == len(BANDS[n]) else BANDS[n][band] - 1
                if not lo <= r <= hi:
                    continue
            old = cells.get((r, c))
            if old is not None and self.width == 128 and old[1] != w:
                # two PCE cells on one SNES cell: a cell that draws something wins; both drawing and different = a cell lost
                if not cell_blank(v.vram, old[1]) and not cell_blank(v.vram, w):
                    self.conflicts += 1
                if not cell_blank(v.vram, old[1]) and cell_blank(v.vram, w):
                    continue
            cells[(r, c)] = (entry, w)
        self.cells = cells
        self.named = {}                          # tile number -> its 16 words, tiles that draw something
        self.pals = set()
        for (r, c), (e, w) in cells.items():
            t = w & 0xFFF
            tw = tile_words(v.vram, t) if 0x100 <= t < 0x800 else (0,) * 16
            if not blank(tw):
                self.named[t] = tw
                self.pals.add(w >> 12)
        self.menu = n >= MENU_FROM
        self.allpals = {wd >> 12 for (e, wd) in cells.values()}   # menu units keep a blank cell's palette (RecolorTextRun reads it back)
        self.root = None                         # the family's root list
        self.set = None
        self.cellcount = len(cells)


class Set:
    def __init__(self, sid, units, extra_numbers=(), extra_pals=(), reserve=0):
        self.id = sid
        self.units = units
        self.reserve = reserve
        self.numbers = {}                        # tile number -> 16 words
        for u in units:
            for t, tw in u.named.items():
                if t in self.numbers and self.numbers[t] != tw:
                    raise SystemExit("set %d: tile $%03X differs between its units" % (sid, t))
                self.numbers[t] = tw
        self.pals = set(extra_pals)
        self.menu = bool(reserve)
        for u in units:
            self.pals |= (u.allpals if self.menu else u.pals)
        self.extra_numbers = list(extra_numbers)
        self.gtiles = []                         # extra glyph regions (tile counts): the glyph strings' tile places that are not the five GlyphPlaces regions
        self.gbase = []
        self.state = None                        # the video memory the set's lists leave (set by main: where unnamed tiles are read)

    def finish(self, content_of):
        # ClearScreenState (asm/rondo/system/video.s:183) fills the whole table with word $0110: tile $110, palette 0. Every set carries tile $110 (blank content: slot 0).
        self.fill_tile = content_of(0x110)
        if not blank(self.fill_tile):
            self.extra_numbers.append(0x110)
            self.pals.add(0)
        for t in self.extra_numbers:
            if t not in self.numbers:
                tw = content_of(t)
                self.numbers[t] = tw
        self.slot = {}
        if self.menu:
            # the text layer: the five regions' 320 tile numbers are fixed slots 704-1023 (a glyph written to a region changes every cell that names its tile number, as
            # in the original), and every tile number $100-$1FF that draws something is a slot (the digits, letters and marks the game's text writes name them)
            for r, base in enumerate(REGION_TILE):
                for i in range(64):
                    t = base + i
                    self.numbers.setdefault(t, content_of(t))
                    self.slot[t] = REGION_SLOT + 64 * r + i
            # the text block: tile numbers $100-$1FF are slots 0-255 in order (the game's characters, digits and marks are its tile number $100 + code: the text routines add the
            # code to slot 0, no table); slot 0 is the blank tile ($100 draws nothing)
            for t in range(0x100, 0x200):
                self.numbers.setdefault(t, content_of(t))
                self.slot[t] = t - 0x100
            if not blank(self.numbers[0x100]):
                raise SystemExit("set %d: tile $100 is not blank" % self.id)
        order = sorted(t for t in self.numbers if t not in self.slot)
        cap = CAP - self.reserve
        if len(order) > cap:
            raise SystemExit("set %d: %d tile numbers over the %d slots" % (self.id, len(order), cap))
        for i, t in enumerate(order):
            self.slot[t] = i + (257 if self.menu else 1)
        self.nslots = (REGION_SLOT + REGION_TILES) if self.menu else len(order) + 1
        total = sum(self.gtiles)
        if total:
            start = (REGION_SLOT - total) if self.menu else self.nslots
            if self.menu and start <= 256 + len(order):
                raise SystemExit("set %d: glyph regions (%d slots) do not fit" % (self.id, total))
            if start + total > CAP + 1:
                raise SystemExit("set %d: glyph regions (%d slots) do not fit 1,024 slots" % (self.id, total))
            at = start
            for n in self.gtiles:
                self.gbase.append(at)
                at += n
            if not self.menu:
                self.nslots = start + total
        if len(self.pals) > 8:
            raise SystemExit("set %d: %d palettes %s" % (self.id, len(self.pals), sorted(self.pals)))
        q, used = {}, set()
        for p in sorted(self.pals):
            if p < 8:
                q[p] = p
                used.add(p)
        free = [x for x in range(8) if x not in used]
        for p in sorted(self.pals):
            if p >= 8:
                q[p] = free.pop(0)
        self.q = q
        self.fill = (self.slot[0x110] | q[0] << 10) if 0x110 in self.slot else 0
        self.paltab = bytes(q.get(p, 0xFF) for p in range(16))
        blob = bytearray(32 * self.nslots)       # slot 0 and unused slots blank
        for t, sl in self.slot.items():
            blob[sl * 32:sl * 32 + 32] = struct.pack("<16H", *self.numbers[t])
        self.blob = bytes(blob)
        self.regions = bytes(self.blob[REGION_SLOT * 32:]) if self.menu else b""
        # text tile table: PC Engine tile number $100-$7FF (what the game's text writes) -> slot (0: draws nothing)

    def snes_word(self, w, vram):
        """The PC Engine map word w, as an SNES BG1 map word of this set (tile contents read from `vram`, the state the cell's list drew in)."""
        t = w & 0xFFF
        if 0x100 <= t < 0x800 and t in self.slot and not blank(tile_words(vram, t)):
            return self.slot[t] | self.q[w >> 12] << 10
        if self.menu and w >> 12 in self.q:
            return self.q[w >> 12] << 10          # draws nothing, keeps its palette (slot 0)
        return 0


def map_addr(r, c):
    return MAP_BASE + (r >> 5) * 0x800 + (c >> 5) * 0x400 + (r & 31) * 32 + (c & 31)


class Blobs:
    """The ROM data of one set: named byte strings in segment order, and the records that name them."""

    def __init__(self):
        self.parts = collections.OrderedDict()

    def add(self, name, data):
        self.parts[name] = bytes(data)
        return name


def coalesce(cellwords):
    """[(vmadd, [words])] from {(row, col): word}: contiguous SNES VRAM addresses are one run."""
    items = sorted((map_addr(r, c), w) for (r, c), w in cellwords.items())
    runs = []
    for a, w in items:
        if runs and runs[-1][0] + len(runs[-1][1]) == a:
            runs[-1][1].append(w)
        else:
            runs.append((a, [w]))
    return runs


# The glyph strings (DrawGlyphText: a 4-byte header, the map place and the tile place, then 2-byte glyph codes up to a 0): table, pointer table, count, owner (file)
# (name, data table address, data length, pointer table address, count, which: 'fm' file_menu.s / 'ts' title_steps.s)
GLYPH_TABLES = [("MapNameData", 0xB254, 273, "MapNames", 0xB23A, 13, "fm"), ("MapTextAData", 0xB37F, 377, "MapTextsA", 0xB365, 13, "fm"),
                ("MapTextBData", 0xB512, 377, "MapTextsB", 0xB4F8, 13, "fm"), ("MarkTextData", 0xAAB6, 429, "MarkTexts", 0xAA7B, 13, "fm"),
                ("MenuMessageData", 0xBD75, 138, "MenuMessages", 0xBD6D, 4, "fm"), ("StageSelectTextData", 0x8303, 391, "StageSelectTexts", 0x82D5, 23, "ts")]


def disc_bytes(w, addr, n):
    bank = 0x6B if addr < 0xA000 else 0x6F
    return bytes(w.m.bank[bank][addr & 0x1FFF:(addr & 0x1FFF) + n])


def glyph_strings(w):
    """-> {table: (data bytearray, [string offsets], [(offset, pairs, map place, tile place)])}"""
    out = {}
    for dn, da, dl, pn, pa, pc, which in GLYPH_TABLES:
        data = bytearray(disc_bytes(w, da, dl))
        pt = disc_bytes(w, pa, 2 * pc)
        ptrs = [pt[i] | pt[i + 1] << 8 for i in range(0, 2 * pc, 2)]
        strs = {}
        for p in ptrs:
            o = p - da
            assert 0 <= o < dl, (dn, hex(p))
            i, n = o + 4, 0
            while data[i] != 0:
                i += 2
                n += 1
            strs[o] = ((n + 1) // 2, data[o] | data[o + 1] << 8, data[o + 2] | data[o + 3] << 8)
        out[dn] = (data, ptrs, strs, pn, da, which)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--no-compare", action="store_true")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    rep = []

    def say(s=""):
        print(s)
        rep.append(s)

    w = World()
    ov = w.ov
    lists = list(range(NLISTS))
    for n in lists:
        w.run(n)
    # ---- 1. units: every list that writes cells, bands cut ----------------------------------------------------------------------------------------
    units = collections.OrderedDict()
    tileonly = []
    for n in lists:
        v = w.run(n)
        has_cells = any(a < 0x1000 for _, a, _ in v.log)
        tiles = {a >> 4 for _, a, _ in v.log if a >= 0x1000}
        if not has_cells:
            tileonly.append(n)
            continue
        if n in BANDS:
            for b in range(len(BANDS[n]) + 1):
                units[(n, b)] = Unit(n, b, w)
        else:
            units[(n, None)] = Unit(n, None, w)
    # ---- 2. families and sets ---------------------------------------------------------------------------------------------------------------------
    def root(n):
        c = CARRIER.get(n)
        return c if c is not None else (n if n in FAMILY_LOADER else None)

    sets = []
    fam = collections.OrderedDict()
    s0_units = []
    for key, u in units.items():
        r = root(u.n)
        u.root = r
        if key[1] is not None:
            fam[("band", key)] = [u]
        elif r is None and not u.menu:
            s0_units.append(u)
        elif r is None:
            fam[("menu", key)] = [u]            # a menu list that carries its own tiles (list $19): its own set
        else:
            fam.setdefault(("fam", r), []).append(u)
    # the family of 0D has no unit of its own for 0D (it draws no cells): 0D is the loader; members above. 04 and 08 draw their own picture and carry 07 and 09.
    for r in (0x04, 0x08):
        pass
    s0_units.sort(key=lambda u: -len(u.named))
    s0_sets = []
    for u in s0_units:
        for s in s0_sets:
            tot = dict(s[1])
            ok = True
            for t, tw in u.named.items():
                if t in tot and tot[t] != tw:
                    ok = False
                    break
                tot[t] = tw
            extra = len(set(TITLE_RUNTIME_TILES) - set(tot)) if any(x.n == 0 for x in s[0] + [u]) else 0
            if ok and len(tot) + extra <= CAP and len(s[2] | u.pals) <= 8:
                s[0].append(u)
                s[1].clear()
                s[1].update(tot)
                s[2] |= u.pals
                break
        else:
            s0_sets.append([[u], dict(u.named), set(u.pals)])
    groups = []
    for s in s0_sets:
        groups.append(("s0", s[0]))
    for key, us in fam.items():
        groups.append((key[0], us))
    for gi, (kind, us) in enumerate(groups):
        menu = us[0].menu
        extra_n = TITLE_RUNTIME_TILES if any(x.n == 0 for x in us) else []
        r = us[0].root
        ep = EXTRA_PALETTES.get(r, ())
        if menu and r is None:
            ep = {0, 1, 3, 4, 6}         # list $19's own set: the text palettes of the text layer (SNES palette = the original's number, asserted below)
        if menu and r == 0x0D:
            extra_n = extra_n + WAVE_TILES
        s = Set(gi, us, extra_n, ep, REGION_TILES if menu else 0)
        sets.append(s)
        for u in us:
            u.set = s

    def content_of(set_):
        def f(t):
            if any(u.root == 0x0D for u in set_.units):
                base = w.run(0x0D).vram
            elif set_.menu:
                base = w.run(set_.units[0].n).vram        # a menu list that carries its own tiles (list $19): the state it leaves
            else:
                base = w.s0.vram
            return tile_words(base, t)
        return f

    # copy list 1's map words name tiles: they join the file menu set (tile $7F8 is the one that can draw; the others are above the VRAM or in the BAT)
    cp = ov.copies
    fset = None
    for u in units.values():
        if u.root == 0x0D:
            fset = u.set
    f_state = w.run(0x0D).vram
    cl1_words = set()
    for c in cp[1]:
        if c[0] == "C":
            for i in range(c[3]):
                cl1_words.add(f_state[c[1] + i] or 0)
    for wd in cl1_words:
        t = wd & 0xFFF
        if 0x100 <= t < 0x800 and not blank(tile_words(f_state, t)):
            fset.extra_numbers.append(t)
        fset.pals.add(wd >> 12)
    # list 0A's cut: the same tile content must hold on both bands; and the cap
    gs = glyph_strings(w)
    ext = collections.defaultdict(int)             # (family, tile place) -> tiles
    for dn, (data, ptrs, strs, pn, da, which) in gs.items():
        for o, (pairs, mp, tp) in strs.items():
            ext[(which, tp)] = max(ext[(which, tp)], pairs * 6)
    region_places = (0x1400, 0x45C0, 0x4C00, 0x49C0, 0x7000)       # GlyphPlaces: the five regions every menu set has (64 tiles each)
    fm_extra = sorted(tp for (wh, tp) in ext if wh == "fm" and tp not in region_places)
    ts_extra = sorted(tp for (wh, tp) in ext if wh == "ts" and tp not in region_places)
    for tp in region_places:
        if ("fm", tp) in ext and ext[("fm", tp)] > 64:
            raise SystemExit("glyph string at $%04X longer than its region" % tp)
    fset.gtiles = [ext[("fm", tp)] for tp in fm_extra]
    tset0 = units[(0, None)].set
    tset0.gtiles = [ext[("ts", tp)] for tp in ts_extra]
    tset0.pals.add(15)                       # the stage select's glyph pairs' map words are palette 15
    for s in sets:
        s.finish(content_of(s))

    # ---- 3. the records ---------------------------------------------------------------------------------------------------------------------------
    blobs = {}                                   # name -> bytes (every blob a record may name)
    seg = {}                                     # blob name -> segment name
    labels = {}

    class Rec:
        def __init__(self, vmadd, blob, off, nbytes):
            self.vmadd, self.blob, self.off, self.nbytes = vmadd, blob, off, nbytes

    def new_blob(name, data, segment):
        blobs[name] = bytes(data)
        seg[name] = segment
        return name

    unit_recs = {}                               # (n, band) -> [Rec]
    for key, u in units.items():
        s = u.set
        # per entry, in the original's order: the cells it leaves (a later entry's write to the same cell wins)
        final = {}
        for rc, (e, wd) in u.cells.items():
            final[rc] = (e, wd)
        byentry = collections.OrderedDict()
        for rc, (e, wd) in final.items():
            byentry.setdefault(e, {})[rc] = s.snes_word(wd, u.v.vram)
        words = bytearray()
        recs = []
        for e in sorted(byentry):
            for vm, ws in coalesce(byentry[e]):
                recs.append(Rec(vm, "map%d_%s" % (s.id, u.name), len(words), len(ws) * 2))
                words += struct.pack("<%dH" % len(ws), *ws)
        new_blob("map%d_%s" % (s.id, u.name), words, "SCMAP%d" % s.id)
        unit_recs[key] = recs
    # tile-only lists: the loader of a family's set, or a patch of the set it overlaps most
    set_of_loader = {}
    for s in sets:
        r = s.units[0].root
        if r is not None:
            set_of_loader[r] = s
        for u in s.units:
            if u.n in FAMILY_LOADER and u.root == u.n:
                set_of_loader[u.n] = s
    patches = {}
    list_entries = {}
    for n in lists:
        v = w.run(n)
        if (n, None) in units or (n, 0) in units:
            continue
        tiles = sorted({a >> 4 for _, a, _ in v.log if a >= 0x1000})
        if n in set_of_loader:
            list_entries[n] = ("loader", set_of_loader[n], [])
            continue
        best, bs = 0, None
        tgt = PATCH_TARGET.get(n)
        for s in sets:
            if tgt is not None and any(u.n == tgt for u in s.units):
                bs = s
                best = sum(1 for t in tiles if t in s.slot and not blank(tile_words(v.vram, t)))
        recs = []
        if bs is not None:
            blob = bytearray()
            slots = sorted((bs.slot[t], t) for t in tiles if t in bs.slot)
            runs = []
            for sl, t in slots:
                if runs and runs[-1][0] + len(runs[-1][1]) == sl:
                    runs[-1][1].append(t)
                else:
                    runs.append((sl, [t]))
            name = "patch_%02X" % n
            for sl, ts in runs:
                recs.append(Rec(sl * 16, name, len(blob), len(ts) * 32))
                for t in ts:
                    blob += struct.pack("<16H", *tile_words(v.vram, t))
            new_blob(name, blob, "SCMAP%d" % bs.id)
        list_entries[n] = ("patch", bs, recs, len(tiles), best)
    # the map fill blobs (1,024 words, four screens of them: ScClearMap and a set load send them)
    for s in sets:
        nm = "fill_%04X" % s.fill
        if nm not in blobs:
            new_blob(nm, struct.pack("<1024H", *([s.fill] * 1024)), "SCMAP%d" % s.id)
    # set loads
    set_recs = {}
    for s in sets:
        name = new_blob("tiles%d" % s.id, s.blob, "SCTILE%d" % s.id)
        set_recs[s.id] = [Rec(0, name, 0, len(s.blob))]

    # ---- 4. copy lists ----------------------------------------------------------------------------------------------------------------------------
    steps = bytearray()
    copy_off = []
    step_refs = []                               # (offset in steps, Rec) records inside the step stream
    cl_info = []
    slot144 = fset.slot[WAVE_TILES[0]]
    assert [fset.slot[t] for t in WAVE_TILES] == list(range(slot144, slot144 + 12)), "the wave tiles are not consecutive slots"
    frame_blob = bytearray()
    frames = []

    for ci in range(8):
        cmds = cp[ci]
        copy_off.append(len(steps))
        kinds = []
        for c in cmds:
            if c[0] == "H":
                steps += bytes((0x00, c[1]))
            elif c[0] == "RST":
                steps += bytes((0x02,))
            elif c[0] == "END":
                steps += bytes((0x80,))
            else:
                _, src, dst, cnt = c
                if dst >= 0x1000:
                    # pattern -> pattern: tiles of the wave. Both sides class by their own address: dst below is a background tile (wave tiles $144-$14F)
                    if dst != WAVE_TILES[0] * 16 or cnt != 192:
                        raise SystemExit("copy list %d: unexpected pattern destination $%04X x %d" % (ci, dst, cnt))
                    fb = struct.pack("<%dH" % cnt, *[(f_state[src + i] or 0) for i in range(cnt)])
                    fi = len(frames)
                    frames.append(fb)
                    off = len(frame_blob)
                    frame_blob += fb
                    steps += bytes((0x01,))
                    step_refs.append((len(steps), Rec(slot144 * 16, "wave", off, len(fb))))
                    steps += bytes(7)
                    kinds.append("tile")
                else:
                    # map destination: the source words are map words (tile | palette << 12) as the owner ruled (peer finding: classed by each address)
                    ws = [f_state[src + i] or 0 for i in range(cnt)] if src >= 0x1000 else None
                    if src < 0x1000:
                        # map -> map (copy lists 2-7): the source cells of list $0E (the page whose text the highlight copies)
                        ws = [w.run(0x0E).vram[src + i] or 0 for i in range(cnt)]
                        sv = w.run(0x0E).vram
                    else:
                        sv = f_state
                    out = []
                    for wd in ws:
                        out.append(fset.snes_word(wd, sv))
                    r0, c0 = dst // 64, dst % 64
                    cellw = {(r0 + (c0 + i) // 64, (c0 + i) % 64): out[i] for i in range(cnt)}
                    runs = coalesce(cellw)
                    for vm, wsx in runs:
                        nm = "cw%d_%d" % (ci, len(steps))
                        new_blob(nm, struct.pack("<%dH" % len(wsx), *wsx), "SCMAP%d" % fset.id)
                        steps += bytes((0x01,))
                        step_refs.append((len(steps), Rec(vm, nm, 0, len(wsx) * 2)))
                        steps += bytes(7)
                    kinds.append("map")
        cl_info.append((ci, kinds))
    new_blob("wave", frame_blob, "SCMAP%d" % fset.id)

    # ---- 4b. the title's cycling tiles (TitleTileRows, title.s:257): four phases of two rows of two cells at row 0/1, column 96 = SNES column 32 (the fold), as queue records ----
    tset = units[(0, None)].set
    title_recs = []
    cyc = bytearray()
    for ph in range(4):
        for row in range(2):
            first = 0x96 + 4 * ph + 2 * row
            ws = [tset.snes_word(0x3100 | (first + k), w.s0.vram) for k in range(2)]
            title_recs.append(Rec(map_addr(row, 32), "titlecyc", len(cyc), 4))
            cyc += struct.pack("<2H", *ws)
    new_blob("titlecyc", cyc, "SCMAP%d" % tset.id)

    # ---- 4c. the text layer's constants, SNES form (scenes_text.inc, included by menu_text.s): the routines write SNES map words; nothing is looked up at run time ----------------------
    s9 = [x for x in sets if x.menu and x is not fset][0]
    for x in (fset, s9):
        for P in (0, 1):
            assert x.q.get(P) == P, "set %d: palette %d is not SNES palette %d" % (x.id, P, P)
    assert tset0.q.get(15) == fset.q[15], "palette 15 is SNES palette %s in the title set, %s in the file menu set" % (tset0.q.get(15), fset.q[15])
    for P in (3, 4, 5, 6):
        assert fset.q.get(P) == P, "palette %d" % P
    tp = bytes(w.m.bank[0x6F][0x091B:0x091B + 12])         # TextPalettes 6F:A91B (menu_tables.py): the palette byte RecolorTextRun puts on a run, per index
    tpq = [fset.q.get(b >> 4, 0xFF) for b in tp]
    txt = ["; scenes_text.inc -- GENERATED by tools/snes/native/scenes.py: the text layer's SNES constants (map word = slot | palette << 10)",
           "; the text block: the game's character / digit / mark code c is the tile $100 + c = slot c in both menu sets (slot 0 blank)",
           "SC_TXT0 = 0",
           "; SNES BG palette numbers of the original's palettes the text uses (the same in both menu sets: asserted)",
           "SC_Q_STAY = %d        ; original palette 0: a cell RecolorTextRun leaves as it is" % fset.q[0],
           "SC_Q_NORMAL = %d      ; palette 1: the text, the digits" % fset.q[1],
           "SC_Q_END = %d         ; palette 3: ends a recolour run" % fset.q[3],
           "SC_Q_HILITE = %d      ; palette 4: highlight" % fset.q[4],
           "SC_Q_DIM = %d         ; palette 6: dim digits" % fset.q[6],
           "SC_Q_CLEARED = %d     ; palette 5: a cleared record entry's name" % fset.q[5],
           "SC_Q_GLYPH = %d       ; palette 15: the glyph pairs' map entries" % fset.q.get(15, 0),
           "SC_HI_NORMAL = SC_Q_NORMAL << 2   ; the high byte of a word of that palette with slot < 256",
           "SC_HI_DIM = SC_Q_DIM << 2",
           "SC_HI_HILITE = SC_Q_HILITE << 2",
           "SC_HI_CLEARED = SC_Q_CLEARED << 2", ""]
    dat = ["; scenes_textdata.inc -- GENERATED by tools/snes/native/scenes.py: the text layer's SNES tables",
           "; the SNES palette RecolorTextRun puts on a run, by its palette index (TextPalettes: 12 entries, $FF the set has no such palette)",
           "TextPalettesSnes:",
           "    .byte " + ",".join("$%02X" % b for b in tpq),
           ""]
    with open(os.path.join(args.out, "scenes_text.inc"), "w") as f:
        f.write("\n".join(txt))
    # the glyph strings converted: header = map row, map column (the table's own, 64 wide; the title's 128-wide table folded as its picture is), the tile place's SNES region word
    pl_snes = {"fm": {tp: REGION_SLOT * 16 + 1024 * i for i, tp in enumerate(region_places)}, "ts": {}}
    for tp, base in zip(fm_extra, fset.gbase):
        pl_snes["fm"][tp] = base * 16
    for tp, base in zip(ts_extra, tset0.gbase):
        pl_snes["ts"][tp] = base * 16
    inc = {"fm": ["; scenes_glyph_fm.inc -- GENERATED by tools/snes/native/scenes.py: file_menu.s' glyph strings with their headers in SNES form (map row, map column, tile place = SNES VRAM word)"],
           "ts": ["; scenes_glyph_ts.inc -- GENERATED by tools/snes/native/scenes.py: title_steps.s' glyph strings with their headers in SNES form"]}
    for dn, (data, ptrs, strs, pn, da, which) in gs.items():
        for o, (pairs, mp, tp) in strs.items():
            row, col = mp >> 6, mp & 63            # both screens are 64 x 64 tables (the stage select is mode 1: ModeBoot's ex_scrsiz 5 has set it; MWR $50)
            tw = pl_snes[which][tp]
            data[o:o + 4] = bytes((row, col, tw & 255, tw >> 8))
        L = inc[which]
        L.append("%s:" % dn)
        for k in range(0, len(data), 16):
            L.append("    .byte " + ",".join("$%02X" % b for b in data[k:k + 16]))
        L.append("%s:" % pn)
        L.append("    .addr " + ", ".join("%s+%d" % (dn, p - da) for p in ptrs))
    for which in ("fm", "ts"):
        with open(os.path.join(args.out, "scenes_glyph_%s.inc" % which), "w") as f:
            f.write("\n".join(inc[which]) + "\n")
    with open(os.path.join(args.out, "scenes_textdata.inc"), "w") as f:
        f.write("\n".join(dat))

    # ---- 5. write the ca65 data ------------------------------------------------------------------------------------------------------------------
    cells_total = sum(u.cellcount for u in units.values())
    seglines = collections.OrderedDict()
    cur = ["SCTAB"]

    def A(line):
        seglines.setdefault(cur[0], []).append(line)

    def SEG(name):
        cur[0] = name
        seglines.setdefault(name, [])
    relout = os.path.relpath(args.out, TOP)
    def lab(blob):
        return "sc_" + blob

    def rec_bytes(r):
        return "    .word $%04X, .loword(%s + %d)\n    .byte .bankbyte(%s)\n    .word %d" % (r.vmadd, lab(r.blob), r.off, lab(r.blob), r.nbytes)

    # tables in SCTAB (fixed bank)
    SEG("SCTAB")
    A("; ScUnitTab: one 8-byte entry per list number $00-$%02X, then the band units: set (byte, $FF none), flags (bit 0 bulk: the screen goes off, bit 1 the list draws no cells"
      % (NLISTS - 1))
    A(";   (a patch of tiles or a set loader), bit 2 band 0 of a banded list, bit 3 loader: loads its set's tiles whenever it is started), record count (word), records (ptr3), pad")
    entries = []
    for n in lists:
        if (n, None) in units or (n, 0) in units:
            key = (n, None) if (n, None) in units else (n, 0)
            u = units[key]
            fl = (1 if (u.cellcount > SMALL) else 0) | (4 if key[1] is not None else 0) | (0x10 if u.set.menu else 0)   # bit 4: the unit's cells are mirrored in the text layer's shadow
            entries.append((n, u.set.id, fl, "rec_" + u.name, len(unit_recs[key]), u.cellcount))
        else:
            e = list_entries[n]
            if e[0] == "loader":
                entries.append((n, e[1].id, 3 | 8, None, 0, 0))
            else:
                bs = e[1]
                rn = "patchrec_%02X" % n
                entries.append((n, bs.id if bs is not None else 0xFF, 2, rn if e[2] else None, len(e[2]), 0))
    bandunits = []
    for n in sorted(BANDS):
        for b in range(1, len(BANDS[n]) + 1):
            u = units[(n, b)]
            bandunits.append((n, b, u))
    A("ScUnitTab:")
    for n, sid, fl, rn, nr, cells in entries:
        A("    .byte %d, %d\n    .word %d\n    .faraddr %s" % (sid, fl, nr, rn if rn else "0"))
        A("    .byte 0    ; list $%02X, %d cells" % (n, cells))
    for n, b, u in bandunits:
        fl = (1 if u.cellcount > SMALL else 0)
        A("    .byte %d, %d\n    .word %d\n    .faraddr rec_%s\n    .byte 0    ; band %d of list $%02X, %d cells" % (u.set.id, fl, len(unit_recs[(n, b)]), u.name, b, n, u.cellcount))
    A("")
    A("; ScBandTab: per banded list, 8 bytes: list number, first band-unit number (band k >= 1 is unit first + k - 1; band 0 is the list's own unit), bands, the first map row of band 1, 2, 3, pad; ends with $FF")
    A("ScBandTab:")
    unitno = NLISTS
    for n in sorted(BANDS):
        rows = list(BANDS[n]) + [0] * (3 - len(BANDS[n]))
        A("    .byte $%02X, %d, %d, %d, %d, %d, 0, 0" % (n, unitno, len(BANDS[n]) + 1, rows[0], rows[1], rows[2]))
        unitno += len(BANDS[n])
    A("    .byte $FF")
    A("")
    A("; ScSetTab: per set, 16 bytes: tile load records (ptr3), record count (word), tile slots (word), pad, fill word (the map's blank cell, ClearScreenState's $0110), fill blob (ptr3: 1,024 fill words), pad x3")
    A("ScSetTab:")
    for s in sets:
        A("    .faraddr setrec_%d\n    .word 1, %d\n    .byte 0\n    .word $%04X\n    .faraddr %s\n    .byte 0,0,0    ; set %d: lists %s" % (
            s.id, s.nslots, s.fill, lab("fill_%04X" % s.fill), s.id, " ".join("$" + u.name for u in s.units)))
    A("; ScSetPal: per set, 16 bytes: PC Engine palette P -> SNES BG palette q ($FF not drawn): for bg_pal and the menu layer's recolour")
    A("ScSetPal:")
    for s in sets:
        A("    .byte " + ",".join("$%02X" % b for b in s.paltab))
    A("")
    A("; ScCopyTab: the copy lists' step streams, a word offset into ScSteps each (copy lists 0-7)")
    A("ScCopyTab:")
    for o in copy_off:
        A("    .word %d" % o)
    A("")
    # step streams with their records patched in
    st = bytearray(steps)
    A("ScSteps:")
    refs = dict(step_refs)
    i = 0
    while i < len(st):
        if i in refs:
            A(rec_bytes(refs[i]))
            i += 7
        else:
            A("    .byte $%02X" % st[i])
            i += 1
    A("")
    # the records of each set, unit and patch
    for s in sets:
        A("setrec_%d:" % s.id)
        for r in set_recs[s.id]:
            A(rec_bytes(r))
    for key, u in units.items():
        A("rec_%s:" % u.name)
        for r in unit_recs[key]:
            A(rec_bytes(r))
    for n, e in list_entries.items():
        if e[0] == "patch" and e[2]:
            A("patchrec_%02X:" % n)
            for r in e[2]:
                A(rec_bytes(r))
    # the text layer's tables (fixed: the SA-1 reads them)
    A("; ScSetX: per set, 8 bytes: glyph region descriptor (ptr3: count byte, then per region the SNES VRAM word, the length in words, the shadow offset from MenuSlotRam), region images (ptr3: 5 x 2,048 bytes, the five GlyphPlaces regions' tiles as the lists leave them; menu sets), flags (bit 0 menu set), pad")
    A("ScSetX:")
    descs = {}
    for s_ in sets:
        regs = []
        if s_.menu:
            regs += [(REGION_SLOT * 16 + 1024 * r, 1024, 0x800 * r) for r in range(5)]
        off = 0x3200
        for base, n in zip(s_.gbase, s_.gtiles):
            regs.append((base * 16, n * 16, off))
            off += n * 32
        descs[s_.id] = regs
        A("    .faraddr scdesc_%d\n    .faraddr %s\n    .byte %d, 0" % (s_.id, ("scregs_%d" % s_.id) if s_.menu else "0", 1 if s_.menu else 0))
    # scene -> picture world (scenepic_core.s MenuSceneLoad): the scenes the game loads together are one world; bit 7 marks the first scene of a group (it sets the world up).
    # World numbers are the story worker's too (StoryLoadWorld): 0 front end, 1 ending, 2 scene 02, 3 scene 0A, 4 scene 0C, 5 scene 0E, 6 scene 58, 7 scene 5A, 8 scene 5C, 9 continue.
    groups = [(0, (4, 6)), (1, (7, 8, 9)), (2, (0x02, 0x03)), (3, (0x0A, 0x0B)), (4, (0x0C, 0x0D)), (5, (0x0E, 0x0F)), (6, (0x58, 0x59)), (7, (0x5A, 0x5B)), (8, (0x5C, 0x5D))]
    scene_world = [0xFF] * 256
    for wi, scs in groups:
        for k, sc in enumerate(scs):
            scene_world[sc] = wi | (0x80 if k == 0 else 0)
    A("; ScenePicSceneWorld: by scene number, the picture world ($FF none; bit 7: the first scene of its group)")
    A("ScenePicSceneWorld:")
    for k in range(0, 256, 16):
        A("    .byte " + ", ".join("$%02X" % x for x in scene_world[k:k + 16]))
    A("; ScenePicZero: 2,048 zero bytes, a blank 1,024-word map screen (the VRAM clear's source)")
    A("ScenePicZero:")
    A("    .res 2048, 0")
    A("; ScZero32: one blank tile (FileMenuBlankFirstRow's sixteen zero words)")
    A("ScZero32:")
    A("    .res 32, 0")
    A("; ScTitleRecs: the title's cycling cells, 8 queue records: phase * 2 + row")
    A("ScTitleRecs:")
    for r in title_recs:
        A(rec_bytes(r))
    for s_ in sets:
        A("scdesc_%d:" % s_.id)
        A("    .byte %d" % len(descs[s_.id]))
        for base, n, off in descs[s_.id]:
            A("    .word $%04X, %d, $%04X" % (base, n, off))
        # the glyph objects' tile places for this screen (GlyphPlaces by start argument): a menu set's regions are SNES VRAM words; any other set shows the glyph text as sprite
        # cells (the attract's narration, the story scenes' text lines) whose key is the sprite subsystem's own place
        gp = [REGION_SLOT * 16 + 1024 * i for i in range(5)] if s_.menu else list(region_places)
        A("    .word " + ", ".join("$%04X" % x for x in gp))
        if s_.menu:
            data = s_.regions
            A("scregs_%d:" % s_.id)
            for k in range(0, len(data), 16):
                A("    .byte " + ",".join("$%02X" % b for b in data[k:k + 16]))
    # data segments
    for s in sets:
        SEG("SCTILE%d" % s.id)
        A(".export %s" % lab("tiles%d" % s.id))
        A('%s: .incbin "%s/tiles%d.bin"' % (lab("tiles%d" % s.id), relout, s.id))
        SEG("SCMAP%d" % s.id)
        for name, data in blobs.items():
            if seg[name] != "SCMAP%d" % s.id:
                continue
            A(".export %s" % lab(name))
            A("%s:" % lab(name))
            for k in range(0, len(data), 16):
                A("    .byte " + ",".join("$%02X" % b for b in data[k:k + 16]))
    # tile blobs (the set's tiles are the SCTILE segments' .incbin)
    for s in sets:
        with open(os.path.join(args.out, "tiles%d.bin" % s.id), "wb") as f:
            f.write(s.blob)
    # one include per segment: the stubs snes/engine/native_sc*.s each include one (gamebuild's data units are one segment each)
    allblobs = sorted(lab(b) for b in blobs)
    for segname, lines in seglines.items():
        head = ["; %s.inc -- GENERATED by tools/snes/native/scenes.py (do not edit): segment %s of the native front end world" % (segname.lower(), segname)]
        if segname == "SCTAB":
            head += [".export ScUnitTab, ScSetTab, ScSetPal, ScSetX, ScTitleRecs, ScZero32, ScenePicSceneWorld, ScenePicZero, ScCopyTab, ScSteps, ScBandTab"]
            head += [".import %s" % b for b in allblobs] + [".import %s" % lab("tiles%d" % s.id) for s in sets]
        with open(os.path.join(args.out, segname.lower() + ".inc"), "w") as f:
            f.write("\n".join(head + lines) + "\n")
    tab = [
        "; scenes_tab.inc -- GENERATED by tools/snes/native/scenes.py",
        "SC_NLISTS = %d" % NLISTS,
        "SC_NUNITS = %d" % (NLISTS + len(bandunits)),
        "SC_NSETS = %d" % len(sets),
        "SC_WAVE_SLOT = %d" % slot144,
        "SC_WAVE_LIST = %d" % WAVE_LIST0,
    ]
    for r in (0x0D,):
        pass
    with open(os.path.join(args.out, "scenes_tab.inc"), "w") as f:
        f.write("\n".join(tab) + "\n")

    # ---- 6. summary -------------------------------------------------------------------------------------------------------------------------------
    say("front end world (scenes 4 and 6, overlay 00C5)")
    say("lists %d ($00-$%02X): %d draw cells (units %d with the bands), %d tile-only or empty (%s)" % (
        NLISTS, NLISTS - 1, len({n for n, _ in units}), len(units), len(tileonly), " ".join("$%02X" % n for n in tileonly)))
    say("copy lists 8: waves on channel 7 (list 0), map states on channel 6 (list 1), map highlight runs (2-7)")
    say("")
    say("%-4s %-6s %-5s %-6s %-5s %-7s %-6s %s" % ("set", "slots", "pals", "units", "recs", "cells", "bytes", "lists"))
    tot_tiles = 0
    for s in sets:
        nrec = sum(len(unit_recs[k]) for k, u in units.items() if u.set is s)
        cells = sum(u.cellcount for u in units.values() if u.set is s)
        by = sum(len(blobs[b]) for b in blobs if seg[b] == "SCMAP%d" % s.id) + len(s.blob)
        say("%-4d %-6d %-5d %-6d %-5d %-7d %-6d %s%s" % (s.id, s.nslots, len(s.pals), len(s.units), nrec, cells, by, " ".join("$" + u.name for u in s.units),
                                                    "  (+%d text slots reserved at 704)" % s.reserve if s.reserve else ""))
        tot_tiles += s.nslots
    nrecs = sum(len(r) for r in unit_recs.values())
    say("")
    say("tile slots in all sets: %d; unit records: %d (7 bytes each, queue form); cells in all units: %d" % (tot_tiles, nrecs, cells_total))
    for key, u in units.items():
        if u.conflicts:
            say("list $%s: %d cells lost in the fold (128-wide columns 64-127 on columns 0-63, both drawing and different)" % (u.name, u.conflicts))
    say("fold of the title's list $00 (128 x 32 onto 64 columns): %d distinct cells kept, %d cells lost" % (units[(0, None)].cellcount, units[(0, None)].conflicts))
    for n in sorted(list_entries):
        e = list_entries[n]
        if e[0] == "patch":
            say("tile-only list $%02X: a patch of set %s: %d tiles written, %d in the set (records %d)" % (n, e[1].id if e[1] else "-", e[3], e[4], len(e[2])))
        else:
            say("tile-only list $%02X: loads set %d (%d slots)" % (n, e[1].id, e[1].nslots))
    say("")
    say("waves: copy list 0 = %d frames x 12 tiles (%d bytes each) to slots %d-%d (tile $144 = slot %d), hold %s each, loops; sent every %d frames" % (
        len(frames), len(frames[0]), slot144, slot144 + 11, slot144, "4", 5))
    n0 = sum(1 for o, r in step_refs if o < copy_off[1])
    n1 = sum(1 for o, r in step_refs if copy_off[1] <= o < copy_off[2])
    n27 = sum(1 for o, r in step_refs if o >= copy_off[2])
    say("copy list 0: %d tile-frame records (one 384-byte record a step)" % n0)
    say("copy list 1: %d map-word records over its 6 hold steps (%d distinct source words decoded as tile | palette << 12), hold 2 (period 3 frames), loops" % (n1, len(cl1_words)))
    say("copy lists 2-7: %d map-word records of 7 cells each, once each" % n27)
    say("step streams: %d bytes; ScCopyTab offsets %s" % (len(steps), copy_off))
    # bands
    for n in sorted(BANDS):
        u0, u1 = units[(n, 0)], units[(n, 1)]
        say("")
        say("band list $%02X: %d tile numbers over rows 0-%d (set %d, %d slots), %d over rows %d-63 (set %d, %d slots); both fit %d" % (
            n, len(u0.named), BANDS[n][0] - 1, u0.set.id, u0.set.nslots, len(u1.named), BANDS[n][0], u1.set.id, u1.set.nslots, CAP))
        # scroll positions whose 28-row window is served by the band chosen by the switch rule
        rows = collections.defaultdict(set)
        for (r, c), (e, wd) in w.run(n).log and [((a // 64, a % 64), (e, wd)) for e, a, wd in w.run(n).log if a < 0x1000]:
            t = wd & 0xFFF
            if 0x100 <= t < 0x800 and not blank(tile_words(w.run(n).vram, t)):
                rows[r].add(t)
        served = 0
        total = 64 - 27
        for top in range(total):
            need = set().union(*[rows[r] for r in range(top, top + 28)])
            band = u0 if top < BANDS[n][0] else u1
            if need <= set(band.named):
                served += 1
        say("scroll tops 0-%d: %d of %d served wholly by the band the switch rule picks (the rest straddle two bands: not streamed, as settled)" % (total - 1, served, total))
        # for the owner: what overlapping bands would give (NOT used: the settled cut is rows 0-23 / 24-63)
        acc, r0max = set(), -1
        for r in range(64):
            acc |= rows[r]
            if len(acc) <= CAP:
                r0max = r
        acc, r1min = set(), 64
        for r in range(63, -1, -1):
            acc |= rows[r]
            if len(acc) <= CAP:
                r1min = r
        say("  (for the owner, not used) the widest sets: rows 0-%d from the top (%d tile numbers at most) and rows %d-63 from the bottom; they overlap on %d rows, "
            "a 28-row window needs 28: %s" % (r0max, CAP, r1min, max(0, r0max - r1min + 1),
                                               "overlapping bands cannot serve a window straddling the cut" if r0max - r1min + 1 < 28 else "overlapping bands would serve scroll tops %d-%d from either" % (r1min, r0max - 27)))
    say("")
    if not args.no_compare:
        compare(w, sets, units, unit_recs, set_recs, blobs, fset, frames, cp, steps, copy_off, step_refs, say)
    with open(os.path.join(args.out, "report.txt"), "w") as f:
        f.write("\n".join(rep) + "\n")


# ----------------------------------------------------------------------------------------------------------------------------------------------------------------
# the comparison: the file screen, native form against the original's recorded video memory
# ----------------------------------------------------------------------------------------------------------------------------------------------------------------

def decode_tile(words, flip=False):
    """16 PC Engine words -> 8 x 8 colour indices."""
    px = []
    for y in range(8):
        p0, p1 = words[y] & 0xFF, words[y] >> 8
        p2, p3 = words[8 + y] & 0xFF, words[8 + y] >> 8
        px.append([((p0 >> (7 - x)) & 1) | ((p1 >> (7 - x)) & 1) << 1 | ((p2 >> (7 - x)) & 1) << 2 | ((p3 >> (7 - x)) & 1) << 3 for x in range(8)])
    return px


def compare(w, sets, units, unit_recs, set_recs, blobs, fset, frames, cp, steps, copy_off, step_refs, say):
    if not os.path.exists(DUMP):
        say("comparison skipped: %s is not there" % DUMP)
        return
    d = open(DUMP, "rb").read()
    vr = struct.unpack("<65536H", d[:131072])
    vce = struct.unpack("<512H", d[131584:131584 + 1024])
    regs = struct.unpack("<19I", d[132608:132608 + 76])
    say("file screen: native form against %s" % os.path.relpath(DUMP, TOP))
    say("  dump registers: BXR %d BYR %d MWR $%02X (64 x 64 map)" % (regs[4], regs[5], regs[6]))
    # the SNES VRAM, built only by what the data says: set load, the page list $0F's records, then wave frame k and copy list 1's state j
    recs_by = {}
    for key, u in units.items():
        recs_by[u.n] = (u, unit_recs[key])

    def blobbytes(r):
        return blobs[r.blob][r.off:r.off + r.nbytes]

    def apply(vram, r):
        b = blobbytes(r)
        for i in range(0, len(b), 2):
            vram[(r.vmadd + i // 2) & 0x7FFF] = b[i] | b[i + 1] << 8

    def screen(frame, state):
        vram = [0] * 0x8000
        for r in set_recs[fset.id]:
            apply(vram, r)
        for k in range(4):
            apply(vram, type("R", (), {"vmadd": MAP_BASE + k * 0x400, "blob": "fill_%04X" % fset.fill, "off": 0, "nbytes": 2048})())
        for r in recs_by[0x0F][1]:
            apply(vram, r)
        # list $0D started the waves: frame 0 is the tiles the load puts (the original's $1440 words after list $0D); frame k is copy step k
        if frame is not None:
            base = fset.slot[WAVE_TILES[0]] * 16
            fb = frames[frame]
            for i in range(192):
                vram[base + i] = fb[2 * i] | fb[2 * i + 1] << 8
        if state is not None:
            for off, r in state:
                apply(vram, r)
        return vram

    # copy list 1's step stream, decoded from the bytes the data holds (ScSteps): holds and records in order
    p = copy_off[1]
    refs = dict(step_refs)
    seq = []
    while True:
        c = steps[p]
        if c == 0x00:
            seq.append(("H", steps[p + 1]))
            p += 2
        elif c == 0x01:
            seq.append(("R", refs[p + 1]))
            p += 8
        else:
            break

    def upto(holds):
        """The records of copy list 1 that have run once `holds` holds have passed."""
        out, h = [], 0
        for kind, x in seq:
            if kind == "H":
                h += 1
                if h > holds:
                    break
            else:
                out.append(x)
        return out

    pal_inv = {q: p for p, q in fset.q.items()}

    def cgram(q, i):
        if i == 0:
            return vce[0]
        return vce[pal_inv[q] * 16 + i] if q in pal_inv else 0

    def cell_pce(vram, r, c):
        wd = vram[r * 64 + c]
        t = wd & 0xFFF
        tw = tuple(vram[t * 16 + k] for k in range(16)) if t < 0x800 else (0,) * 16
        px = decode_tile(tw)
        P = wd >> 12
        return tuple(vce[0] if v == 0 else vce[P * 16 + v] for row in px for v in row)

    def cell_snes(vram, r, c):
        wd = vram[map_addr(r, c) & 0x7FFF]
        slot, q = wd & 0x3FF, (wd >> 10) & 7
        tw = tuple(vram[slot * 16 + k] for k in range(16))
        px = decode_tile(tw)
        return tuple(cgram(q, v) for row in px for v in row)

    # which wave frame does the dump hold: tiles $144-$14F against the frames
    dumpw = tuple(vr[0x1440:0x1440 + 192])
    fmatch = [k for k, fb in enumerate(frames) if tuple(struct.unpack("<192H", fb)) == dumpw]
    f0 = tuple((w.run(0x0D).vram[0x1440 + i] or 0) for i in range(192))
    say("  wave tiles in the dump: %s" % ("copy step %s" % fmatch if fmatch else ("the load's own tiles (before the first step)" if dumpw == f0 else "not one of the 8 frames")))
    frame = fmatch[0] if fmatch else None
    sv = screen(frame, None)
    sv0 = sv
    # the row 63 tail of the original: words $0FF0-$0FFF
    orig_tail = [vr[0xFF0 + k] for k in range(16)]
    n_ok = n_bad = 0
    bad = collections.Counter()
    badcells = []
    for r in range(64):
        for c in range(64):
            a, b = cell_pce(vr, r, c), cell_snes(sv, r, c)
            if a == b:
                n_ok += 1
            else:
                n_bad += 1
                badcells.append((r, c))
                t = vr[r * 64 + c] & 0xFFF
                bad["tile $%03X" % t] += 1
    say("  cells compared: 4096 (64 x 64, 8 x 8 pixels each, colour = the dump's colour of the pixel)")
    say("  cells that match: %d; differ: %d" % (n_ok, n_bad))
    vis = [(r, c) for r in range(28) for c in range(32)]
    vbad = [x for x in badcells if x[0] < 28 and x[1] < 32]
    say("  the visible window (BXR 0, BYR 0: columns 0-31, rows 0-27, 896 cells): %d match, %d differ" % (len(vis) - len(vbad), len(vbad)))
    # classify the differing cells: the original's recolour of text runs (same tile, another palette) is game code's (RecolorTextRun), not a list's
    palonly = other = 0
    for r, c in badcells:
        wo = vr[r * 64 + c]
        ws = sv[map_addr(r, c) & 0x7FFF]
        same_tile = False
        if wo & 0xFFF in fset.slot and fset.slot[wo & 0xFFF] == ws & 0x3FF:
            same_tile = True
        if same_tile and (wo >> 12) != pal_inv.get((ws >> 10) & 7):
            palonly += 1
        else:
            other += 1
    pairs = collections.Counter()
    for r, c in badcells:
        wo = vr[r * 64 + c]
        ws = sv[map_addr(r, c) & 0x7FFF]
        if r < 63:
            pairs[(pal_inv.get((ws >> 10) & 7), wo >> 12)] += 1
    say("  palette (list $0F's, the dump's) of those cells: %s" % ", ".join("%s->%s x%d" % (a, b, n) for (a, b), n in sorted(pairs.items(), key=lambda kv: -kv[1])))
    say("  of the %d differing cells: %d have the right tile and another palette (the text runs the game recolours: RecolorTextRun, game code), %d other (row 63 columns 48-63: %d; the rest are the game's own text writes)" % (
        n_bad, palonly, other, sum(1 for r, c in badcells if r == 63)))
    rows = collections.Counter(r for r, c in badcells)
    say("  differing cells by row: %s" % ", ".join("%d:%d" % kv for kv in sorted(rows.items())))
    # the wave row: copy list 1's map words, row 63 columns 48-63, native form against the dump (the dump holds the state after one of the list's holds)
    say("  map row 63, columns 48-63 in the dump: %s" % " ".join("%04X" % x for x in [vr[0xFF0 + k] for k in range(16)]))
    best = None
    for j in range(0, 6):
        v2 = list(sv0)
        for r in upto(j):
            apply(v2, r)
        ok = sum(1 for c in range(48, 64) if cell_pce(vr, 63, c) == cell_snes(v2, 63, c))
        say("  copy list 1 after %d holds: %d of 16 cells of row 63 columns 48-63 match" % (j, ok))
        if best is None or ok > best[0]:
            best = (ok, j)
    say("  best: %d of 16 after %d holds" % best)
    # the whole screen again with that state
    v2 = list(sv0)
    for r in upto(best[1]):
        apply(v2, r)
    n_ok2 = sum(1 for r in range(64) for c in range(64) if cell_pce(vr, r, c) == cell_snes(v2, r, c))
    vis_ok2 = sum(1 for r in range(28) for c in range(32) if cell_pce(vr, r, c) == cell_snes(v2, r, c))
    say("  with copy list 1's state: %d of 4096 cells match; visible window %d of 896" % (n_ok2, vis_ok2))
    return


if __name__ == "__main__":
    main()
