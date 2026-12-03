#!/usr/bin/env python3
"""vlist_build.py -- the video list channels' build-time data for the whole game (snes/engine/vlist_*.s).

    python3 tools/snes/engine/vlist_build.py [--stages 00,05,..] [--characters 0,1] [--report FILE] [--no-stubs]

The original's list channels (kind 1: a sequence of VRAM lists with holds; kind 2 and others: one VRAM list; kind 3: a copy list
that moves tiles inside the video memory, frame by frame) write the PC Engine's video memory through command lists on the disc.
This tool walks every list of every overlay a stage can run (tools/snes/assets/video.py runs the VRAM lists as the game's
interpreter does; the overlay's own tables are found from the operands of its code, as sections.py does) and converts them into
SNES-native programs, ROOM BY ROOM, from bg_load's products (build/snes/engine/bg_load/: the tiles, the PCE-word to SNES-word
translation table and the palette map of every room; run tools/snes/engine/bg_load_build.py first):

  tile writes   a list entry or copy that writes PC Engine pattern words of a tile the room's screens use (a key of the room's
                translation table) becomes LOAD records: the SNES VRAM word address of every SNES tile the tile's (palette, tile)
                words map to, and its 32 SNES 4bpp bytes re-indexed to the room's palettes (palette map; where the entry is not in
                the room's SNES palette, the SNES palette position of the same colour);
  map writes    a list entry that writes the 64 x 64 background table (VRAM words below $1000) becomes a MAP record: the table's
                cell number and the PC Engine words; the run time hands them to bg_map (which translates them with the room's table
                and keeps TerrainMap);
  sprite cells  a list that writes pattern words from $1100 up is flagged in the profile's sprite mask: the run time hands its
                number to the sprite subsystem (ObjLoadList), whose own build tool owns the cells;
  control       copy lists keep their holds, restarts and ends; kind-1 sequences are copied as they are.

Writes into build/snes/engine/vlist/: dNNN.bin + dNNN.inc (program units of at most 30,000 bytes, FIXED class: the SA-1 interprets them), tNNN.bin + tNNN.inc
(the tile bytes the unit's programs load, up to 32,768 bytes: PAGED class, only ever a DMA source; a LOAD op names its tile by the unit number and the offset in it,
the run time takes the unit's far address from VlTileTab), iNNN.s (index text with
24-bit addresses), top.inc, gen.inc, report.txt; unless --no-stubs also the stubs snes/engine/vlist_dNNN.s, vlist_iNNN.s and
vlist_top.s. Formats: snes/engine/vlist_NOTES.txt and snes/engine/vlist.inc.
"""
import argparse
import collections
import os
import re
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import disc  # noqa: E402
import video  # noqa: E402
import background  # noqa: E402
import sections  # noqa: E402
import palettes  # noqa: E402
import kinds  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "engine", "vlist")
BGL = os.path.join(TOP, "build", "snes", "engine", "bg_load")
ENGINE = os.path.join(TOP, "snes", "engine")
UNIT = 30000                    # bytes of one program unit (one ca65 segment, one ROM bank with room to spare)
TUNIT = 32768                   # bytes of one tile unit (a PAGED unit: one 32 KB slot of ROM blocks 3-7; the tiles are DMA sources only)
BG_TILES_VRAM = 0               # BgrVramTiles of both VRAM profiles (ENGINE.md section 2)
PATTERN = 0x1100                # PC Engine pattern words start here (kinds.py)
MAP_END = 0x1000                # the 64 x 64 background table
STAGE_IDS = [0, 2, 4, 5, 6, 7, 8, 9, 0xA, 0xB, 0xC, 0xE, 0x10]
SECRET_IDS = [0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8C, 0x8E]
RECORD_UNITS = 92               # a 32-byte VRAM record: 59 + 32 + 1 (engine.inc)
STEP_BUDGET_UNITS = 5193        # what a blank has left after the fixed part (ENGINE.md section 1)
SCENES = (("00C5", 4), ("0111", 7))     # scene overlays whose list tables are handled (the program overlays at scene 4 and 7)

_stage = disc.Memory.stage


def _stage_secret(self, stage, character=0, secret=False):
    if stage & 0x80:
        return _stage(self, stage & 0x7F, character, True)
    return _stage(self, stage, character, secret)


disc.Memory.stage = _stage_secret


# ------------------------------------------------------------------------------------------------------------------------------
# bg_load's products: the rooms' tiles, translation tables and palette maps
# ------------------------------------------------------------------------------------------------------------------------------
class Units:
    def __init__(self):
        self.cache = {}

    def get(self, ui, letter="d"):
        if (letter, ui) not in self.cache:
            self.cache[(letter, ui)] = open(os.path.join(BGL, f"{letter}{ui:03d}.bin"), "rb").read()
        return self.cache[(letter, ui)]

    def ref(self, text, n):
        m = re.match(r"Bg([DM])(\d+)\+(\d+)", text)
        ui, off = int(m.group(2)), int(m.group(3))
        return self.get(ui, m.group(1).lower())[off:off + n]


class Room:
    def __init__(self, units, lines):
        refs = [l.strip().split(None, 1)[1] for l in lines if l.strip().startswith(".faraddr")]
        self.tiles_ref, self.pal_ref, self.xlat_ref, self.sdir, self.pdir, self.map_ref = refs[:6]
        words = [int(l.strip().split()[1], 0) for l in lines if l.strip().startswith(".word")]
        bytes_ = [l.strip().split()[1] for l in lines if l.strip().startswith(".byte")]
        self.tiles_len, self.pairs = words[0], words[1]
        self.npal = int(bytes_[0], 0)
        self.units = units
        self._xlat = self._palmap = self._pal = None

    @property
    def xlat(self):
        if self._xlat is None:
            raw = self.units.ref(self.xlat_ref, self.pairs * 4)
            self._xlat = {a: b for a, b in struct.iter_unpack("<HH", raw)}
        return self._xlat

    @property
    def pal(self):
        """The room's SNES colours, palette k position j at k * 16 + j."""
        if self._pal is None:
            raw = self.units.ref(self.pal_ref, 32 * self.npal)
            self._pal = [x for (x,) in struct.iter_unpack("<H", raw)]
        return self._pal

    @property
    def palmap(self):
        if self._palmap is None:
            m = re.match(r"Bg([DM])(\d+)\+(\d+)", self.map_ref)
            data = self.units.get(int(m.group(2)), m.group(1).lower())[int(m.group(3)):]
            out = {}
            for ent in range(256):
                off = struct.unpack_from("<H", data, 2 * ent)[0]
                if off:
                    n = data[off]
                    out[ent] = [(b >> 4, b & 15) for b in data[off + 1:off + 1 + n]]
            self._palmap = out
        return self._palmap


def read_rooms():
    units = Units()
    rooms = {}
    for fn in sorted(os.listdir(BGL)):
        if not (fn.startswith("i") and fn.endswith(".s")):
            continue
        lines = open(os.path.join(BGL, fn)).read().split("\n")
        i = 0
        while i < len(lines):
            m = re.match(r"BgRoom_([0-9A-F]{2})_(\d)_(\d+)_([0-9A-F]{2}):", lines[i])
            if m:
                key = (int(m.group(1), 16), int(m.group(2)), int(m.group(3)), int(m.group(4), 16))
                rooms[key] = Room(units, lines[i + 1:i + 17])
                i += 17
            else:
                i += 1
    return rooms


# ------------------------------------------------------------------------------------------------------------------------------
# the overlays' tables, from the disc
# ------------------------------------------------------------------------------------------------------------------------------
class Overlay:
    """The list tables of the overlay mapped at $8000 (bank $6C) after a stage's loads or a scene's."""

    def __init__(self, name, m):
        self.name, self.m = name, m
        self.b = bytes(m.bank[0x6C])
        self.seq_at, self.vl_at = self.w(0x9800), self.w(0x9802)
        code = self.b[0x18:0x140]
        found = [x for x in re.finditer(rb"\x0a\xa8\xb9(..)(?!\x85\x14)", code, re.S)]
        self.copy_at = (found[0].group(1)[0] | found[0].group(1)[1] << 8) if found else None
        self.second_at = video.second_table(m)
        self.seqs = self.read_seqs()
        self.vptr = self.read_vptrs()               # list number -> pointer
        self.copies = self.read_copies()            # list number -> parsed commands

    def by(self, a):
        return self.b[a - 0x8000]

    def w(self, a):
        return self.b[a - 0x8000] | self.b[a - 0x8000 + 1] << 8

    def read_seqs(self):
        out = {}
        if not 0x8000 <= self.seq_at < 0xA000:
            return out
        n = (self.w(self.seq_at) - self.seq_at) // 2
        if not 0 < n <= 32:
            return out
        for i in range(n):
            p, data = self.w(self.seq_at + 2 * i), bytearray()
            if not 0x8000 <= p < 0xA000 - 160:
                continue
            for k in range(80):
                h = self.by(p + 2 * k)
                data += bytes((h, self.by(p + 2 * k + 1)))
                if h in (0xFF, 0xFE):
                    break
            out[i] = bytes(data)
        return out

    def read_vptrs(self):
        out = {}
        for base, at in ((0, self.vl_at), (0x80, self.second_at)):
            if not at or not 0x8000 <= at < 0xA000:
                continue
            n = (self.w(at) - at) // 2
            if not 0 < n <= 0x7F:
                continue
            for i in range(n):
                p = self.w(at + 2 * i)
                if 0x8000 <= p < 0xA000:
                    out[base + i] = p
        return out

    def parse_copy(self, a):
        out, p = [], a
        for _ in range(400):
            c0 = self.by(p)
            if c0 & 0x80:
                out.append(("END",))
                return out
            if c0 == 0:
                out.append(("H", self.by(p + 1)))
                p += 2
            elif c0 == 1:
                b1, b2, b3, b4 = (self.by(p + k) for k in (1, 2, 3, 4))
                out.append(("C", b1 << 8 | (b3 & 0xF0), b2 << 8 | (b3 & 15) << 4, b4 or 256))
                p += 5
            elif c0 == 2:
                out.append(("RST",))
                return out
            else:
                src = self.by(p + 2) << 8 | self.by(p + 1)
                dst = self.by(p + 4) << 8 | self.by(p + 3)
                out.append(("C", src, dst, self.by(p + 5) or 256))
                p += 6
        return None

    def read_copies(self):
        out = {}
        if not self.copy_at or not 0x8000 <= self.copy_at < 0xA000:
            return out
        n = (self.w(self.copy_at) - self.copy_at) // 2
        if not 0 < n <= 64:
            return out
        for i in range(n):
            a = self.w(self.copy_at + 2 * i)
            try:
                cmds = self.parse_copy(a) if 0x8000 <= a < 0xA000 else None
            except IndexError:
                cmds = None
            if not cmds:
                continue
            ds = [c for c in cmds if c[0] == "C"]
            if not ds or any(c[1] >= 0x8000 or c[2] >= 0x8000 for c in ds):
                continue
            if cmds[-1][0] == "RST" and not any(c[0] == "H" for c in cmds):
                continue                                    # would never end a frame, in the original either
            out[i] = cmds
        return out


def stage_view(sid, step, character):
    """Memory, the video-memory model after the stage's loads and the section's start list (what room.py converts), the colours."""
    m = disc.Memory()
    v = video.Video(m, 0)
    m.start()
    m.stage(sid, character)
    s = sections.Sections(m)
    m.on_call = None
    video.run_numbered(v, m, s.start_list(step))
    try:
        colours = palettes.Palettes(m).played(s.start_script(step, character))
    except Exception:
        colours = [None] * 512
    return m, v.vram, colours


# ------------------------------------------------------------------------------------------------------------------------------
# tile conversion into a room
# ------------------------------------------------------------------------------------------------------------------------------
class Stats:
    def __init__(self):
        self.c = {}
        self.pre = ""
        self.cur = None
        self.per = {}
        self.sc = None
        self.anim = {}          # (stage, character) -> {PC Engine tile: set of (palette, index) the written patterns use}

    def add(self, k, n=1):
        k = self.pre + k
        self.c[k] = self.c.get(k, 0) + n
        if self.cur is not None:
            d = self.per.setdefault(self.cur, {})
            d[k] = d.get(k, 0) + n


def room_variants(room):
    """PC Engine tile number -> [(pce word, snes tile, snes palette)] over the words of the room's table."""
    out = {}
    for pw, sw in room.xlat.items():
        out.setdefault(pw & 0xFFF, []).append((pw, sw & 0x3FF, (sw >> 10) & 0x3F))
    return out


def convert_tile(room, variant, pattern, colours, stats):
    """The 32 SNES bytes of one (palette, tile) word with the pattern, in the SNES palette of the room's word."""
    pw, s_tile, kk = variant
    pal = pw >> 12
    rows = background.indices(pattern)
    pm = room.palmap
    pos = {}
    for i in {i for row in rows for i in row if i}:
        j = next((j for k, j in pm.get(pal * 16 + i, ()) if k == kk), None)
        if j is None:
            c = colours[pal * 16 + i]
            if c is not None and kk < room.npal:
                want = background.snes_colour(c)
                j = next((jj for jj in range(1, 16) if room.pal[kk * 16 + jj] == want), None)
                if j is not None:
                    stats.add("entry_by_colour")
        if j is None:
            stats.add("entry_not_in_palette")
            j = 0
        pos[i] = j
    return background.snes_tile([[pos.get(i, 0) if i else 0 for i in row] for row in rows])


def tile_records(room, variants, vram_after, vram_before, tiles, colours, stats):
    """For each PC Engine tile in `tiles` the room uses: [(snes vram word, 32 bytes)]."""
    out = []
    for t in sorted(tiles):
        vs = variants.get(t)
        if not vs:
            stats.add("tile_not_in_room")
            continue
        words = []
        for k in range(16):
            x = vram_after[t * 16 + k]
            if x is None:
                x = vram_before[t * 16 + k]
            if x is None:
                stats.add("pattern_word_not_set")
                x = 0
            words.append(x)
        seen = {}
        rows_ = background.indices(words)
        used = stats.anim.setdefault(stats.sc, {}).setdefault(t, set())
        for v in vs:
            used.update((v[0] >> 12, i) for row in rows_ for i in row if i)
        for v in vs:
            data = convert_tile(room, v, words, colours, stats)
            if v[1] in seen and seen[v[1]] != data:
                stats.add("snes_tile_shared_by_different_content")
            seen[v[1]] = data
        for s_tile, data in seen.items():
            out.append((BG_TILES_VRAM + s_tile * 16, data))
    return out


# ------------------------------------------------------------------------------------------------------------------------------
# the programs: ops ("H", n) ("L", vram, blob index) ("R",) ("M", cell, words) ("E",); loads = the blobs
# ------------------------------------------------------------------------------------------------------------------------------
def runs_of(addrs, words):
    runs = []
    for a in sorted(addrs):
        if words[a] is None:
            continue
        if runs and runs[-1][0] + len(runs[-1][1]) == a:
            runs[-1][1].append(words[a])
        else:
            runs.append([a, [words[a]]])
    return runs


def copy_source_ok(cmds, vram0):
    W = list(vram0)
    for c in cmds:
        if c[0] == "C":
            _, src, dst, n = c
            for i in range(n):
                x = W[(src + i) & 0x7FFF]
                if x is None:
                    return False
                W[(dst + i) & 0x7FFF] = x
    return True


def make_copy_program(room, variants, cmds, vram0, colours, stats):
    W = list(vram0)
    ops, loads, seen = [], [], {}
    for c in cmds:
        if c[0] == "H":
            ops.append(("H", c[1]))
        elif c[0] == "RST":
            ops.append(("R",))
        elif c[0] == "END":
            ops.append(("E",))
        else:
            _, src, dst, n = c
            touched = set()
            for i in range(n):
                d = (dst + i) & 0x7FFF
                W[d] = W[(src + i) & 0x7FFF]
                touched.add(d)
            for a, ws in runs_of({a for a in touched if a < MAP_END}, W):
                for k in range(0, len(ws), 120):
                    ops.append(("M", a + k, tuple(ws[k:k + 120])))
            for vaddr, data in tile_records(room, variants, W, vram0, {a >> 4 for a in touched if a >= PATTERN}, colours, stats):
                if data not in seen:
                    seen[data] = len(loads)
                    loads.append(data)
                ops.append(("L", vaddr, seen[data]))
    return ops, loads


def make_vlist_program(room, variants, v_after, v_before, bgwords, spr, colours, stats):
    """The bg part of one VRAM list in one room. An entry that writes pattern words no screen of the room draws and a sprite
    frame names is the sprite subsystem's (sprite entry); an entry on the room's own tiles is background."""
    ops, loads, seen = [], [], {}
    changed, mapw = set(), set()
    for _first, _n, wrote in v_after.entries:
        hi = [a for a in wrote if a >= PATTERN]
        if any(a in spr and a not in bgwords for a in hi):
            stats.add("sprite_entry_left_to_obj")
            continue
        for a in wrote:
            if a >= PATTERN and v_after.vram[a] != v_before[a]:
                changed.add(a >> 4)
            elif a < MAP_END:
                mapw.add(a)
    for vaddr, data in tile_records(room, variants, v_after.vram, v_before, changed, colours, stats):
        if data not in seen:
            seen[data] = len(loads)
            loads.append(data)
        ops.append(("L", vaddr, seen[data]))
    for a, ws in runs_of(mapw, v_after.vram):
        for k in range(0, len(ws), 120):
            ops.append(("M", a + k, tuple(ws[k:k + 120])))
    if not ops:
        return None
    ops.append(("E",))
    return ops, loads


def op_size(o):
    return {"H": 2, "L": 8, "R": 1, "E": 1}.get(o[0]) or 4 + 2 * len(o[2])


def group_loads(ops):
    """The most records between two holds (what one frame's step sends)."""
    best = cur = 0
    for o in ops:
        if o[0] in ("H", "E", "R"):
            best, cur = max(best, cur), 0
        elif o[0] == "L":
            cur += 1
    return max(best, cur)


class Pool:
    """Program units (data) and their tile units (tdata): a program with the tile bytes it loads, first fit; the programs go to dNNN, the tiles to tNNN (paged)."""

    def __init__(self):
        self.units = []

    def new(self):
        self.units.append(dict(data=bytearray(), tdata=bytearray(), tiles={}, desc={}))
        return len(self.units) - 1

    def place(self, prog):
        ops, loads = prog
        tiles = set(loads)
        total = sum(op_size(o) for o in ops)
        if total > UNIT or 32 * len(tiles) > TUNIT:
            raise ValueError(f"one program needs {32 * len(tiles)} tile bytes and {total} program bytes, more than a unit")
        desc = (tuple(ops), tuple(loads))
        for ui, u in enumerate(self.units):
            if desc in u["desc"]:
                return ui, u["desc"][desc]
        for ui, u in enumerate(self.units):
            fresh = sum(1 for t in tiles if t not in u["tiles"])
            if len(u["data"]) + total <= UNIT and len(u["tdata"]) + 32 * fresh <= TUNIT:
                break
        else:
            ui = self.new()
        u = self.units[ui]
        for t in loads:
            if t not in u["tiles"]:
                u["tiles"][t] = len(u["tdata"])
                u["tdata"] += t
        at = len(u["data"])
        out = bytearray()
        for o in ops:
            k = o[0]
            if k == "H":
                out += bytes((0, o[1]))
            elif k == "L":
                out += bytes((1,)) + struct.pack("<HHHB", o[1], u["tiles"][loads[o[2]]], 32, ui)       # VRAM word, offset in the tile unit, length, tile unit number
            elif k == "R":
                out += bytes((2,))
            elif k == "M":
                out += bytes((3,)) + struct.pack("<HB", o[1], len(o[2])) + b"".join(struct.pack("<H", x) for x in o[2])
            elif k == "E":
                out += bytes((0x80,))
        u["desc"][desc] = at
        u["data"] += out
        return ui, at


# ------------------------------------------------------------------------------------------------------------------------------
# the build
# ------------------------------------------------------------------------------------------------------------------------------
def addr(ref):
    return "0" if ref is None else f"VlD{ref[0]:03d}+{ref[1]}"


def fa(ref):
    return f"    .faraddr {addr(ref)}"


def sprite_mask(m, ov):
    sm = bytearray(32)
    for n in sorted(ov.vptr):
        v = video.Video(m, 0)
        m.on_call = None
        try:
            v.run_list(ov.vptr[n])
        except ValueError:
            continue
        if any(a >= PATTERN for _f, _i, wr in v.entries for a in wr):
            sm[n >> 3] |= 1 << (n & 7)
    return bytes(sm)


def build(stages, chars, report):
    t0 = time.time()
    rooms_all = read_rooms()
    report.append(f"bg_load rooms read: {len(rooms_all)}")
    pool, st = Pool(), Stats()
    profiles = []
    heavy = []              # (stage, kind, list, records in one frame group)
    for sid in stages:
        mem = disc.Memory()
        mem.start()
        mem.stage(sid, 0)
        ov = Overlay(f"{sid:02X}", mem)
        sec = sections.Sections(mem)
        starts = {sec.start_list(s) for s in sec.maps()}
        seqrefs = {x for d in ov.seqs.values() for x in d[1::2][:-1]} | set(ov.seqs)
        # the section starts' own loads run once at the section's start; a channel runs them again only where a sequence names them
        shared = ov.second_at == ov.copy_at
        vnums = sorted(n for n in ov.vptr if not (n >= 0x80 and shared and (n - 0x80) in ov.copies)
                       and (n not in starts or n in seqrefs))
        prof = dict(sid=sid, ov=ov, smask={}, rooms={}, copies=sorted(ov.copies))
        for c in chars:
            m2 = disc.Memory()
            m2.start()
            m2.stage(sid, c)
            spr, _cells = kinds.sprite_words(m2)
            st.sc = (sid, c)
            prof["smask"][c] = sprite_mask(m2, ov)
            keys = sorted(k for k in rooms_all if k[0] == sid and k[1] == c)
            by_step = collections.defaultdict(list)
            for k in keys:
                by_step[k[2]].append(k)
            for step, ks in sorted(by_step.items()):
                m, vram0, colours = stage_view(sid, step, c)
                okcopy = [n for n in sorted(ov.copies) if copy_source_ok(ov.copies[n], vram0)]
                runs = {}
                for n in vnums:
                    v = video.Video(m, 0)
                    m.on_call = None
                    v.vram = list(vram0)
                    try:
                        v.run_list(ov.vptr[n])
                    except ValueError:
                        continue
                    runs[n] = v
                for key in ks:
                    room = rooms_all[key]
                    variants = room_variants(room)
                    bgwords = {t * 16 + i for t in variants for i in range(16)}
                    made = []
                    st.pre = "copy:"
                    for n in okcopy:
                        st.cur = (sid, "c", n)
                        made.append(("c", n, make_copy_program(room, variants, ov.copies[n], vram0, colours, st)))
                    st.pre = "vlist:"
                    for n, v in runs.items():
                        st.cur = (sid, "v", n)
                        prog = make_vlist_program(room, variants, v, vram0, bgwords, spr, colours, st)
                        if prog is not None:
                            made.append(("v", n, prog))
                    st.cur = None
                    prof["rooms"][key] = []
                    for kind, n, prog in made:
                        g = group_loads(prog[0])
                        if g * RECORD_UNITS > STEP_BUDGET_UNITS:
                            heavy.append((sid, kind, n, g))
                        prof["rooms"][key].append((kind, n, pool.place(prog), prog[0]))
                print(f"stage {sid:02X} character {c} step {step}: {len(ks)} rooms ({time.time() - t0:.0f}s)", flush=True)
        profiles.append(prof)
    # scene overlays: sequences, sprite masks and handles only (a scene has no room)
    scenes = []
    for name, scene in SCENES:
        mem = disc.Memory()
        mem.start()
        mem.scene(scene)
        ov = Overlay(name, mem)
        scenes.append(dict(name=name, ov=ov, smask=sprite_mask(mem, ov)))
    return profiles, scenes, pool, st, heavy


def seq_items(tag, ov):
    n = max(ov.seqs) + 1 if ov.seqs else 0
    lines = [f"VlSeq_{tag}:", f"    .byte {n}"]
    for i in range(n):
        lines.append(f"    .faraddr VlSeq_{tag}_{i}" if i in ov.seqs else "    .faraddr 0")
    out = [(f"VlSeq_{tag}", 1 + 3 * n, lines)]
    for i, d in sorted(ov.seqs.items()):
        out.append((f"VlSeq_{tag}_{i}", len(d), [f"VlSeq_{tag}_{i}:", "    .byte " + ",".join(str(b) for b in d)]))
    return out


def hnd_items(tag, ov):
    ents = sorted((p, n) for n, p in ov.vptr.items())
    lines = [f"VlHnd_{tag}:", f"    .word {len(ents)}"]
    for p, n in ents:
        lines += [f"    .word ${p:04X}", f"    .byte {n}"]
    return [(f"VlHnd_{tag}", 2 + 3 * len(ents), lines)]


def spr_items(tag, sm):
    return [(f"VlSpr_{tag}", 32, [f"VlSpr_{tag}:", "    .byte " + ",".join(str(b) for b in sm)])]


def profile_record(seq, rooms, spr, hnd, sid):
    def p(label):
        return f"    .faraddr {label}" if label else "    .faraddr 0"
    return [p(seq), p(rooms.get(0)), p(rooms.get(1)), p(spr.get(0)), p(spr.get(1)), p(hnd),
            f"    .word ${sid:04X}", "    .byte 0,0,0,0"]


def emit(profiles, scenes, pool, report, stubs):
    os.makedirs(OUT, exist_ok=True)
    for fn in os.listdir(OUT):
        if re.match(r"([dt]\d+\.(bin|inc)|i\d+\.s|top\.inc|gen\.inc)$", fn):
            os.remove(os.path.join(OUT, fn))
    total = ttotal = 0
    for ui, u in enumerate(pool.units):
        open(os.path.join(OUT, f"d{ui:03d}.bin"), "wb").write(bytes(u["data"]))
        total += len(u["data"])
        ttotal += len(u["tdata"])
        with open(os.path.join(OUT, f"d{ui:03d}.inc"), "w") as f:
            f.write(f".export VlD{ui:03d}\nVlD{ui:03d}:\n    .incbin \"{os.path.join(OUT, f'd{ui:03d}.bin')}\"\n")
        open(os.path.join(OUT, f"t{ui:03d}.bin"), "wb").write(bytes(u["tdata"]))
        with open(os.path.join(OUT, f"t{ui:03d}.inc"), "w") as f:
            f.write(f".export VlT{ui:03d}\nVlT{ui:03d}:\n    .incbin \"{os.path.join(OUT, f't{ui:03d}.bin')}\"\n")
    items, room_labels = [], {}
    prof_lines = ["VlProf:"]
    stage_of = [0] * 256
    for p, prof in enumerate(profiles):
        sid, ov = prof["sid"], prof["ov"]
        stage_of[sid] = p + 1
        tag = f"{sid:02X}"
        items += seq_items(tag, ov) + hnd_items(tag, ov)
        refs = {}
        for c in (0, 1):
            if c in prof["smask"]:
                items += spr_items(f"{tag}_{c}", prof["smask"][c])
                refs[c] = f"VlSpr_{tag}_{c}"
        ncopy = max(prof["copies"]) + 1 if prof["copies"] else 0
        roomrefs = {}
        for c in (0, 1):
            keys = [k for k in prof["rooms"] if k[1] == c]
            if not keys:
                continue
            steps = max(k[2] for k in keys) + 1
            entries = max(k[3] for k in keys) + 1
            lines = [f"VlRooms_{tag}_{c}:", f"    .byte {steps}", f"    .byte {entries}"]
            for step in range(steps):
                for e in range(entries):
                    lst = prof["rooms"].get((sid, c, step, e))
                    if not lst:
                        lines.append("    .faraddr 0")
                        continue
                    cs = {n: ref for kind, n, ref, _ops in lst if kind == "c"}
                    vs = sorted((n, ref) for kind, n, ref, _ops in lst if kind == "v")
                    rl = [f"    .byte {ncopy}", f"    .byte {len(vs)}"]
                    rl += [fa(cs.get(n)) for n in range(ncopy)]
                    for n, ref in vs:
                        rl += [f"    .byte {n}", fa(ref)]
                    key = "\n".join(rl)
                    if key not in room_labels:
                        room_labels[key] = f"VlRoom_{len(room_labels)}"
                        items.append((room_labels[key], 2 + 3 * ncopy + 4 * len(vs), [room_labels[key] + ":"] + rl))
                    lines.append(f"    .faraddr {room_labels[key]}")
            items.append((f"VlRooms_{tag}_{c}", 2 + 3 * steps * entries, lines))
            roomrefs[c] = f"VlRooms_{tag}_{c}"
        prof_lines += profile_record(f"VlSeq_{tag}", roomrefs, refs, f"VlHnd_{tag}", sid)
    for k, sc in enumerate(scenes):
        tag = sc["name"]
        items += seq_items(tag, sc["ov"]) + hnd_items(tag, sc["ov"]) + spr_items(tag, sc["smask"])
        prof_lines += profile_record(f"VlSeq_{tag}", {}, {0: f"VlSpr_{tag}", 1: f"VlSpr_{tag}"}, f"VlHnd_{tag}", 0x100 + k)
    files, cur, size = [], [], 0
    for it in items:
        if size + it[1] > 30000 and cur:
            files.append(cur)
            cur, size = [], 0
        cur.append(it)
        size += it[1]
    if cur:
        files.append(cur)
    for k, fl in enumerate(files):
        with open(os.path.join(OUT, f"i{k:03d}.s"), "w") as f:
            for lab, _s, _l in fl:
                f.write(f".export {lab}\n")
            for lab, _s, lines in fl:
                f.write("\n".join(lines) + "\n")
    with open(os.path.join(OUT, "top.inc"), "w") as f:
        f.write(".export VlProf, VlStageProf, VlTileTab\n")
        f.write("VlTileTab:                            ; the far address of each tile unit (a LOAD op's unit byte x 3): PAGED units\n")
        f.write("".join(f"    .faraddr VlT{ui:03d}\n" for ui in range(len(pool.units))))
        f.write("\n".join(prof_lines) + "\n")
        f.write("VlStageProf:\n")
        for i in range(0, 256, 16):
            f.write("    .byte " + ",".join(str(x) for x in stage_of[i:i + 16]) + "\n")
    with open(os.path.join(OUT, "gen.inc"), "w") as f:
        f.write(f"VL_NPROF_STAGE = {len(profiles)}\n")
        for k, sc in enumerate(scenes):
            f.write(f"VL_PROF_{sc['name']} = {len(profiles) + k}\n")
    summary = (f"units {len(pool.units)} (programs {total} bytes, tiles {ttotal} bytes), index files {len(files)} ({sum(i[1] for fl in files for i in fl)} bytes), "
               f"room records {len(room_labels)}")
    print(summary)
    report.append(summary)
    if stubs:
        for fn in os.listdir(ENGINE):
            if re.match(r"vlist_(d|i|t)\d+\.s$|vlist_top\.s$", fn):
                os.remove(os.path.join(ENGINE, fn))
        with open(os.path.join(ENGINE, "vlist_top.s"), "w") as f:
            f.write("; vlist top tables: build product of tools/snes/engine/vlist_build.py\n.p816\n.segment \"CODE\"\n.include \"top.inc\"\n")
        for ui in range(len(pool.units)):
            with open(os.path.join(ENGINE, f"vlist_d{ui:03d}.s"), "w") as f:
                f.write(f"; vlist data unit {ui}: build product of tools/snes/engine/vlist_build.py (build/snes/engine/vlist/)\n"
                        f".p816\n.segment \"CODE\"\n.include \"d{ui:03d}.inc\"\n")
            with open(os.path.join(ENGINE, f"vlist_t{ui:03d}.s"), "w") as f:
                f.write(f"; vlist tile unit {ui}: build product of tools/snes/engine/vlist_build.py (build/snes/engine/vlist/): tile bytes, a DMA source only (PAGED class, ENGINE.md section 6)\n"
                        f".p816\n.segment \"CODE\"\n.include \"t{ui:03d}.inc\"\n")
        for k in range(len(files)):
            with open(os.path.join(ENGINE, f"vlist_i{k:03d}.s"), "w") as f:
                f.write(f"; vlist index unit {k}: build product of tools/snes/engine/vlist_build.py\n"
                        f".p816\n.segment \"CODE\"\n.include \"i{k:03d}.s\"\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stages")
    ap.add_argument("--characters", default="0,1")
    ap.add_argument("--report")
    ap.add_argument("--no-stubs", action="store_true")
    ap.add_argument("--scenes-only", action="store_true", help="only the scene overlays' profiles: MODE3's native lists (tools/snes/native/lists.py) replace the stages'")
    a = ap.parse_args()
    stages = [] if a.scenes_only else [int(x, 16) for x in a.stages.split(",")] if a.stages else STAGE_IDS + SECRET_IDS
    chars = [int(x) for x in a.characters.split(",")]
    report = []
    profiles, scenes, pool, st, heavy = build(stages, chars, report)
    emit(profiles, scenes, pool, report, not a.no_stubs)
    nl = nm = 0
    agg = collections.defaultdict(lambda: [0, 0, 0, 0])
    for p in profiles:
        report.append(f"stage {p['sid']:02X}: seq lists {sorted(p['ov'].seqs)}, vram lists {len(p['ov'].vptr)}, copy lists {p['copies']}")
        for key, lst in p["rooms"].items():
            for kind, n, ref, ops in lst:
                a_ = agg[(p["sid"], kind, n)]
                a_[0] += 1
                a_[1] += sum(1 for o in ops if o[0] == "L")
                a_[2] += sum(1 for o in ops if o[0] == "M")
                a_[3] = max(a_[3], group_loads(ops))
                nl += sum(1 for o in ops if o[0] == "L")
                nm += sum(1 for o in ops if o[0] == "M")
    for (sid, kind, n), a_ in sorted(agg.items()):
        report.append(f"  stage {sid:02X} {kind}{n:3d}: {a_[0]} rooms, {a_[1]} loads, {a_[2]} map ops, most records in one step {a_[3]}")
    report.append("steps over the blank's budget (records of 92 units; over 56): " + str(sorted(set(heavy))))
    report.append("per-list stats:")
    for k, d in sorted(st.per.items()):
        report.append(f"  {k}: {d}")
    report.append(f"stats {st.c}")
    report.append(f"loads {nl}, map ops {nm}")
    import json
    anim = {f"{sid:02X}_{c}": {f"{t:03X}": sorted(f"{p},{i}" for p, i in e) for t, e in sorted(d.items())} for (sid, c), d in st.anim.items()}
    json.dump(anim, open(os.path.join(OUT, "animated.json"), "w"), indent=0)
    os.makedirs(OUT, exist_ok=True)
    open(a.report or os.path.join(OUT, "report.txt"), "w").write("\n".join(str(x) for x in report) + "\n")
    print(f"loads {nl}, map ops {nm}; stats {st.c}")


if __name__ == "__main__":
    main()
