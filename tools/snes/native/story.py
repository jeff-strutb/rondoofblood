#!/usr/bin/env python3
"""story.py -- scene worlds 1-9 (the opening's world, scenes 7/8/9; the story scenes 02 0A 0C 0E 58 5A 5C; the continue screen's list $6C) as SNES-form data.

    python3 tools/snes/native/story.py [--out DIR]

Nothing PC Engine is left for the run time: every translation is made here, once. The input is the disc alone: tools/snes/assets disc.py (the scene loads),
video.py (the original's VRAM list interpreter), palettes.py (the palette lists), tools/snes/engine/vlist_build.py's copy list parser (read only).
scenepic_build.py and its output are not used. The method is the front end's (tools/snes/native/scenes.py, snes/native_plan/format_scenes.md), with one
addition: the pattern memory is state, so each world's lists are run here IN THE ORDER THE SCENE'S OWN SCRIPT STARTS THEM (the script bytes are read from the
disc: command byte, two time bytes, operands, the overlay's command-length table), each on the video memory the earlier ones left, with the script's other
commands that change that memory applied at their place (the opening's LoadBanks: four ADPCM banks read into RAM banks $78-$7F, which the lists after it read).

SNES form (snes/native/story.s reads it; formats in story_top.inc's comments):
  sets        the units drawn on one screen (between two clears) share one set; units met on several screens join their sets. A set whose cells use at most
              8 PC Engine palettes is MODE 1: one 4bpp tile slot per tile NUMBER (VRAM word slot * 16, the same 32 bytes as the original), map word = slot |
              palette << 10, BG1 map at VRAM word $4000. A set over 8 palettes is MODE 3 (Jeff 2026-12-03): one 8bpp tile slot per (tile number, palette) pair,
              the pixels already CGRAM entries, map word = slot, BG1 map at $5000 (tiles $0000-$4FFF: 640 slots), and a CGRAM image of the set (entries chosen
              here: colours.py's order, 1-127, then 128 + 16p, then whole sprite groups).
  units       one per list number that writes map cells: the cells it leaves as runs of SNES map words (7-byte queue records), plus tile records for the
              tiles it rewrites that some unit of its set shows with other contents (the swap animations: 02's 05/0B/0D, 58's and 5A's cycles).
  bands       a picture over one set's tiles (scene 0A list 6: 1,230 tile numbers) is cut into bands of rows, each its own set.
  copy lists  hold / copy / restart / end step streams (format_scenes.md 3.4) whose copies are queue records of SNES tile frames made here.
  colours     Mode 1 sets: the palette map (original palette P -> SNES palette) as the front end's; Mode 3 sets: the CGRAM image (colours of the palette list
              the script starts with the set's first picture, played once) and the effect lists the scripts start rewritten as CGRAM run lists (colours.py's
              run format) for that set.
"""
import argparse
import collections
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "engine"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
import disc as adisc  # noqa: E402
import video  # noqa: E402
import palettes as apal  # noqa: E402
import vlist_build  # noqa: E402
import colourconv  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "native", "story")
STUBS = os.path.join(TOP, "snes", "engine")

M1_CAP = 1023                   # mode 1: tile slots 1-1023 (VRAM words $0000-$3FFF), slot 0 blank
M3_CAP = 639                    # mode 3: 8bpp slots 1-639 (VRAM words $0000-$4FFF), slot 0 blank
MAP1 = 0x4000                   # BG1 map (mode 1: BG1SC $43)
MAP3 = 0x5000                   # BG1 map (mode 3: BG1SC $53)
SMALL = 192                     # cells a unit may have and still go with the screen on (queue 0), as scenes.py
SMALL_COST = 2400               # queue units a unit may charge and still go with the screen on (a blank's list share is 2,393 + 2,800, engine.inc ENG_UNITS_*): a unit a list channel starts every frame (the credit scroll's lists $18-$1B) must not turn the screen off
SMALL_BYTES = 1024              # bytes of tile records a screen-on unit may carry
FIXED_UNIT = 30000              # a FIXED data unit (one ROM bank)
MSU_UNIT = 0x10000              # an MSU unit (one virtual 64 KB bank)
BULK_MAX = 0x4000               # bytes a bulk record may carry (rooms.s: at most 16 KB a record)
BLANK_TILE = 0x110              # ClearScreenState fills the table with $0110 (asm/rondo/system/video.s:183)
ADPCM_SECTOR = 0x199            # AdpcmLoadFixed: $20 sectors from disc address $0010AB - $0F32 + $20 (asm/rondo/system/disc_load.s:161)
BG_SLOTS = list(range(1, 128)) + [128 + 16 * p for p in range(7, -1, -1)] + [128 + 16 * p + i for p in range(7, -1, -1) for i in range(1, 16)]


def gamefile_picks(fname, label):
    """The handler names of a converted overlay's jump table, from its `@disc code LABEL BANK:ADDR N pick=...` line (snes/game/FILE)."""
    for line in open(os.path.join(TOP, "snes", "game", fname)):
        if ("@disc code %s " % label) in line and "pick=" in line:
            out = {}
            for kv in line.split("pick=")[1].split(","):
                a, nm = kv.strip().split(":")
                out[int(a, 16)] = nm.strip()
            return out
    raise SystemExit("story: no pick line for %s in %s" % (label, fname))


# Worlds (ScenePicLoadWorld's numbers, scenepic_NOTES.txt). Per world: the scenes loaded (after the kernel's 4 and 6), the overlay sector (for the copy lists),
# the script engine (the command table, its length table, the script(s), all in bank $6B; the handler names from the converted file's pick line), and the lists
# objects start (EXTRA: (after time, list, evidence)). A world with two scripts (one a character) is traced once per script from the same loaded state.
WORLDS = collections.OrderedDict()
WORLDS[1] = dict(name="opening", scenes=(7, 8, 9), sector="0111", cmd=(0x806A, 16, 0x8030), scripts=[0x8AA3], picks=("ending.s", "EndingCommands"),
                 extra=[(0x0A01, "LIST", 0x0D, "EndingScrollSteps (ending.s:1184, kind 15 placed at $0A00 over list 02)"),
                        (0x0A51, "COPY", 0x00, "EndingStartList3 (ending.s:1017, a step of EndingScrollByState, kind 16 placed at $0A50 over list 03)"),
                        # palette lists objects start (EndingEffectList on a script slot), each over the picture up when it starts: the times are the original's
                        # (script time = frame - 807 from o4/title.state's attract, where the script starts at frame 807), measured from its script slots
                        (0x028B, "EFF", 0x0D, "EndingLinkAnimationA (ending.s, kind 6 placed at $0240 over list 10): list $0D on slot 1, first at $028B"),
                        (0x0424, "EFF", 0x19, "EndingHoldThenScript19 (ending.s, kind 8 placed at $03C0 over list 11): list $19 on slot 7 at $0424"),
                        (0x093E, "EFF", 0x18, "EndingStartScript18 (ending.s, a scroll step over list 08): list $18 on slot 7 at $093E"),
                        (0x095E, "EFF", 0x17, "EndingScrollSlide (ending.s, a scroll step over list 08): list $17 on slot 7 at $095E"),
                        (0x0D3D, "EFF", 0x1A, "EndingCreditScrollStart (ending.s, kind $1F placed at $0CB1 over list 0E): list $1A on slot 0 at $0D3D"),
                        (0x0D3D, "CYCLE", (0x18, 0x19, 0x1A, 0x1B), "EndingCreditScrollStart (src/rondo/menu/ending.c:1965): every frame starts list $18 + (tick & 3) on channel 7 as kind 2 "
                                                                    "(no clear), over list 0E's picture; the cells it draws replace rows 18-63 of the map")])
WORLDS[2] = dict(name="s02", scenes=(2, 3), sector="224F", cmd=(0x8073, 17, 0x8038), scripts=[0x8383], picks=("scene_02.s", "Scene02Commands"), extra=[])
WORLDS[3] = dict(name="s0a", scenes=(0x0A, 0x0B), sector="23FA", cmd=(0x807D, 17, 0x8042), scripts=[0x8471, 0x85BE], picks=("scene_0e.s", "Scene0ECommands"),
                 extra=[])
WORLDS[4] = dict(name="s0c", scenes=(0x0C, 0x0D), sector="20C0", cmd=(0x8081, 17, 0x8046), scripts=[0x8460, 0x8656], picks=("scene_0c.s", "Scene0CCommands"),
                 extra=[])
WORLDS[5] = dict(name="s0e", scenes=(0x0E, 0x0F), sector="1E65", cmd=(0x807D, 17, 0x8042), scripts=[0x851C, 0x87C2], picks=("scene_0e.s", "Scene0ECommands"),
                 extra=[])
WORLDS[6] = dict(name="s58", scenes=(0x58, 0x59), sector="267F", cmd=(0x8082, 19, 0x8043), scripts=[0x8E8A, 0x9225], picks=("scene_58.s", "Scene58Commands"),
                 extra=[(0x0C00, "CYCLE", (0x0D, 0x0E, 0x0C, 0x0D), "Scene58CycleLists (scene_58.s:535, kind 5 placed at $0C00 and $1470 over list 05)"),
                        (0x1470, "CYCLE", (0x0D, 0x0E, 0x0C, 0x0D), "the same, second placing")])
WORLDS[7] = dict(name="s5a", scenes=(0x5A, 0x5B), sector="2707", cmd=(0x8080, 17, 0x8043), scripts=[0x8D9C], picks=("scene_5a.s", "Scene5ACommands"),
                 extra=[(0x0AA0, "CYCLE", (0x0D, 0x0E, 0x0F, 0x0C, 0x0D), "Scene5ACycleLists (scene_5a.s:392, kind 5 placed at $0AA0 over list 10)")])
WORLDS[8] = dict(name="s5c", scenes=(0x5C, 0x5D), sector="25D7", cmd=(0x806B, 17, 0x8030), scripts=[0x838D], picks=("scene_5c.s", "Scene5CCommands"), extra=[])
WORLDS[9] = dict(name="cont", scenes=None, sector="0251", cmd=None, scripts=[], picks=None,
                 extra=[(0, "LAC", 0x6C, "continue_screen.s:599 (StartListChannel0Kind2 $6C in a stage; stage 0's overlay)")])

# Pictures over one set's tiles: list -> the rows where bands 1.. start (chosen below to fit, inside the window the script's scroll shows).
BAND_LISTS = {(3, 0x06): None}


def is_blank(words):
    return not any(words)


def tile_of(vram, t):
    if not 0x100 <= t < 0x800:
        return (0,) * 16
    return tuple((vram[t * 16 + i] or 0) for i in range(16))


def pixels(words):
    out = []
    for y in range(8):
        p0, p1 = words[y] & 0xFF, words[y] >> 8
        p2, p3 = words[8 + y] & 0xFF, words[8 + y] >> 8
        out.append([((p0 >> (7 - x)) & 1) | ((p1 >> (7 - x)) & 1) << 1 | ((p2 >> (7 - x)) & 1) << 2 | ((p3 >> (7 - x)) & 1) << 3 for x in range(8)])
    return out


def tile8(words, P, entry):
    """An 8bpp SNES tile (64 bytes) of the PC Engine tile `words` drawn in palette P: each pixel the CGRAM entry of (P, index); index 0 stays 0."""
    px = pixels(words)
    out = bytearray(64)
    for y in range(8):
        for k in range(8):
            v = 0
            for x in range(8):
                i = px[y][x]
                e = entry[(P, i)] if i else 0
                v |= ((e >> k) & 1) << (7 - x)
            pair, hi = k >> 1, k & 1
            out[pair * 16 + y * 2 + hi] = v
    return bytes(out)


def map_addr(base, r, c):
    return base + (r >> 5) * 0x800 + (c >> 5) * 0x400 + (r & 31) * 32 + (c & 31)


class Log(video.Video):
    def __init__(self, memory, base):
        super().__init__(memory, 0)
        self.vram = list(base)
        self.log = []

    def put(self, low, high, low_from=None, high_from=None):
        a = self.addr & 0xFFFF
        if a < 0x8000:
            self.log.append((len(self.entries) - 1, a, low | high << 8))
        super().put(low, high, low_from, high_from)


# ---------------------------------------------------------------------------------------------------------------------------------------------------------
# 1. the trace: the scripts' commands, in time order
# ---------------------------------------------------------------------------------------------------------------------------------------------------------

def load_world(wn):
    m = adisc.Memory()
    s0 = video.Video(m, 0)
    m.start()
    W = WORLDS[wn]
    if W["scenes"] is None:
        m.stage(0)
    else:
        for s in W["scenes"]:
            m.scene(s)
    m.on_call = None
    base = [(x or 0) for x in s0.vram]
    return m, base


def decode_script(m, W, start):
    """[(time, kind, arg)] of one script: LAC (start a list and clear), LIST, BANKS, EFF (palette list, script slot kind 1), END."""
    b = m.bank[0x6B]
    rd = lambda a: b[a - 0x8000]
    wd = lambda a: b[a - 0x8000] | b[a - 0x7FFF] << 8
    ct, n, lt = W["cmd"]
    names = gamefile_picks(*W["picks"])
    cmds = [names.get(wd(ct + 2 * i), "?%04X" % wd(ct + 2 * i)) for i in range(n)]
    lens = [rd(lt + i) for i in range(n)]
    out = []
    p = start
    for _ in range(2000):
        c = rd(p)
        if c >= n:
            break
        nm, t = cmds[c], wd(p + 1)
        op = rd(p + 3) if lens[c] > 3 else None
        if nm.endswith("StartListAndClear") or nm == "EndingCommandStartList":
            out.append((t, "LAC", op))
        elif nm.endswith("CommandStartList") or nm.endswith("StartListOnly"):
            out.append((t, "LIST", op))
        elif nm.endswith("LoadBanks"):
            out.append((t, "BANKS", None))
        elif nm.endswith("StartScript1"):
            out.append((t, "EFF", op))
        elif nm.endswith("StartScript2"):
            out.append((t, "FADE", op))
        if nm.endswith("End") or nm.endswith("ModeDoneBack") or lens[c] < 3:
            break
        p += lens[c]
    return out, cmds


def load_banks(m):
    """The opening's LoadBanks (ending.s 6B:81A5 / asm/rondo/menu/ending.s:298): ADPCM $0000-$FFFF (AdpcmLoadFixed's 32 sectors) into RAM banks $78-$7F."""
    data = m.disc[ADPCM_SECTOR * adisc.SECTOR:(ADPCM_SECTOR + 32) * adisc.SECTOR]
    for k in range(8):
        m.bank[0x78 + k][:] = data[k * 8192:(k + 1) * 8192]


class Unit:
    def __init__(self, wn, n, band=None):
        self.wn, self.n, self.band = wn, n, band
        self.name = "w%d_%02X" % (wn, n) + ("" if band is None else "b%d" % band)
        self.cells = None            # (row, col) -> PCE map word
        self.writes = {}             # tile -> content the list writes (background tiles)
        self.named = {}              # tile -> content at its first draw (tiles its cells name that draw)
        self.spr_tiles = set()       # pattern tiles it writes that no map cell of the world names (sprite cells: obj's)
        self.pals = set()
        self.events = 0
        self.conflicts = 0           # named tiles whose content differed at a later draw (not written by the list itself)
        self.set = None
        self.screens = set()


class World:
    def __init__(self, wn):
        self.wn = wn
        self.W = WORLDS[wn]
        self.m, self.base = load_world(wn)
        self.table = self.m.bank[0x6C][0x1802] | self.m.bank[0x6C][0x1803] << 8
        self.traces = []
        self.cmds = None
        for s in self.W["scripts"]:
            tr, self.cmds = decode_script(self.m, self.W, s)
            self.traces.append(tr)
        if not self.traces:
            self.traces.append([])
        for t, kind, arg, why in self.W["extra"]:
            for tr in self.traces:
                if kind == "COPY" or kind == "LAC" or any(e[0] <= t for e in tr):
                    if kind == "CYCLE":
                        for k, n in enumerate(arg):
                            tr.append((t + 1 + k, "LIST", n))
                    else:
                        tr.append((t, kind, arg))
        for tr in self.traces:
            tr.sort(key=lambda e: e[0])         # stable: the script's own order inside a frame, the objects' starts after it
        self.ov = vlist_build.Overlay(self.W["sector"], self.m)
        self.units = collections.OrderedDict()
        self.extra_units = []        # units no list number names directly (quadrant parts 1-3)
        self.quads = {}
        self.events = []             # (trace, screen id, time, unit name or COPY n, the screen's cells after it, vram after it)
        self.effects = collections.defaultdict(set)   # screen -> palette lists started with it
        self.fades = collections.defaultdict(set)     # screen -> fade lists started over it
        self.world_named = set()

    def list_addr(self, n):
        t = self.table
        return self.m.bank[0x6C][(t + 2 * n) & 0x1FFF] | self.m.bank[0x6C][(t + 2 * n + 1) & 0x1FFF] << 8

    def run(self, n, base):
        v = Log(self.m, base)
        v.run_list(self.list_addr(n))
        return v

    def all_lists(self):
        out = []
        for n in range(0x80):
            a = self.list_addr(n)
            if not 0x8000 <= a < 0xA000:
                if self.wn == 9:
                    continue
                break
            out.append(n)
        return out


def play_first(w, vce, n):
    """The colours palette list n has put when the picture it is started with is first drawn (EndingEffectList, ending.s 6C:82E9: the slot's timer starts at 0, so the
    first load is made at once; a list whose timer byte is 0 makes every load in that same frame, any other makes the next one timer + 1 frames later)."""
    try:
        timer, rounds, loads = w.pal.loads(n)
    except (ValueError, AttributeError):
        w.pal_unread.add(n)
        return
    for addr, cols in (loads if timer == 0 else loads[:1]):
        for i, c in enumerate(cols):
            vce[(addr + i) & 0x1FF] = c


def trace_world(w):
    """Runs every trace: fills w.units (first draw of each list) and w.events (the screen after each list, for the comparison)."""
    # every map word of every list of the world, to class pattern writes (a tile a map cell names is a background tile)
    lists = [0x6C] if w.wn == 9 else w.all_lists()
    w.vce_at = {}
    w.pal_unread = set()
    try:
        w.pal = apal.Palettes(w.m)
    except Exception:
        w.pal = None
    probe = {}
    for n in lists:
        try:
            v = w.run(n, w.base)
        except ValueError:
            continue
        probe[n] = v
        for e, a, wd in v.log:
            if a < 0x1000:
                w.world_named.add(wd & 0xFFF)
    w.probe = probe
    screen_id = 0
    for ti, tr in enumerate(w.traces):
        m_saved = {b: bytes(w.m.bank[b]) for b in range(0x78, 0x80)}
        vram = list(w.base)
        vce = [None] * 512                       # the colours the palette lists have put (None: no list read here has put it)
        cells = {(a >> 6, a & 63): vram[a] for a in range(0x1000)}
        bytime = collections.OrderedDict()
        for e in tr:
            bytime.setdefault(e[0], []).append(e)
        for t, es in bytime.items():
            pending = None
            copies = []
            for _, kind, arg in es:
                if kind == "LAC":
                    screen_id += 1
                    for a in range(0x1000):
                        vram[a] = 0x0110
                    cells = {(a >> 6, a & 63): 0x0110 for a in range(0x1000)}
                    pending = arg
                elif kind == "LIST":
                    pending = arg
                elif kind == "BANKS":
                    load_banks(w.m)
                elif kind == "FADE":
                    w.fades[screen_id].add(arg)         # a fade list (script slot kind 2: EndingEffectFade) over the screen up now
                elif kind == "EFF":
                    w.effects[screen_id].add(arg)       # the script starts a picture's palette list right after its LAC
                    play_first(w, vce, arg)
                elif kind == "COPY":
                    copies.append(arg)
            if pending is not None:
                v = w.run(pending, vram)
                u = w.units.get(pending)
                mine = {}
                for e, a, wd in v.log:
                    if a < 0x1000:
                        mine[(a >> 6, a & 63)] = wd
                if not mine:
                    vram = v.vram
                    continue
                written = {}
                for e, a, wd in v.log:
                    if a >= 0x1000:
                        written.setdefault(a >> 4, None)
                vram = [(x or 0) for x in v.vram]
                if u is None:
                    u = Unit(w.wn, pending)
                    u.cells = mine
                    for tl in written:
                        if tl in w.world_named:
                            u.writes[tl] = tile_of(vram, tl)
                        else:
                            u.spr_tiles.add(tl)
                    for (r, c), wd in mine.items():
                        tw = tile_of(vram, wd & 0xFFF)
                        if not is_blank(tw):
                            u.named[wd & 0xFFF] = tw
                            u.pals.add(wd >> 12)
                    w.units[pending] = u
                else:
                    for tl, tw in u.named.items():
                        if tile_of(vram, tl) != tw and tl not in u.writes:
                            u.conflicts += 1
                u.events += 1
                u.screens.add(screen_id)
                w.vce_at.setdefault(screen_id, list(vce))
                cells.update(mine)
                w.events.append((ti, screen_id, t, pending, dict(cells), list(vram)))
            for c in copies:
                w.events.append((ti, screen_id, t, ("COPY", c), dict(cells), list(vram)))
        for b, data in m_saved.items():
            w.m.bank[b][:] = data
    # lists of the world that draw cells but no trace started (their unit is made alone, in the loaded state: an own screen each)
    for n, v in probe.items():
        if n in w.units:
            continue
        mine = {(a >> 6, a & 63): wd for e, a, wd in v.log if a < 0x1000}
        if not mine:
            continue
        vram = [(x or 0) for x in v.vram]
        u = Unit(w.wn, n)
        u.cells = mine
        for e, a, wd in v.log:
            if a >= 0x1000:
                tl = a >> 4
                if tl in w.world_named:
                    u.writes[tl] = tile_of(vram, tl)
                else:
                    u.spr_tiles.add(tl)
        for (r, c), wd in mine.items():
            tw = tile_of(vram, wd & 0xFFF)
            if not is_blank(tw):
                u.named[wd & 0xFFF] = tw
                u.pals.add(wd >> 12)
        screen_id += 1
        u.screens.add(screen_id)
        u.untraced = True
        vce = [None] * 512
        if w.wn == 1:
            w.effects[screen_id].add(n)     # the opening's script starts palette list n with every list n it draws (every LAC n of 6B:8AA3 is followed by StartScript1 n)
            play_first(w, vce, n)
        w.vce_at[screen_id] = vce
        w.units[n] = u


# ---------------------------------------------------------------------------------------------------------------------------------------------------------
# 2. bands, sets
# ---------------------------------------------------------------------------------------------------------------------------------------------------------

def cut_bands(w, say):
    for (wn, n), _ in list(BAND_LISTS.items()):
        if wn != w.wn or n not in w.units:
            continue
        u = w.units[n]
        rows = collections.defaultdict(set)
        for (r, c), wd in u.cells.items():
            if (wd & 0xFFF) in u.named:
                rows[r].add(wd & 0xFFF)
        best = None
        for cut in range(1, 64):
            a = set().union(*[rows[r] for r in range(0, cut)])
            b = set().union(*[rows[r] for r in range(cut, 64)])
            if len(a) <= M1_CAP and len(b) <= M1_CAP:
                # prefer a cut that serves the two windows the script's scroll shows whole (rows 0-27 at Y high byte 0, rows 32-59 at 1)
                score = (28 <= cut <= 32, -abs(cut - 30))
                if best is None or score > best[0]:
                    best = (score, cut, len(a), len(b))
        if best is None:
            raise SystemExit("story: list $%02X of world %d does not cut into two bands" % (n, w.wn))
        cut = best[1]
        BAND_LISTS[(wn, n)] = (cut,)
        bands = []
        for bi, (lo, hi) in enumerate(((0, cut - 1), (cut, 63))):
            b = Unit(w.wn, n, bi)
            b.cells = {rc: wd for rc, wd in u.cells.items() if lo <= rc[0] <= hi}
            b.named = {tl: tw for tl, tw in u.named.items() if any((wd & 0xFFF) == tl for rc, wd in b.cells.items())}
            b.writes = {tl: tw for tl, tw in u.writes.items() if tl in b.named}
            b.spr_tiles = set(u.spr_tiles) if bi == 0 else set()
            b.pals = {wd >> 12 for rc, wd in b.cells.items() if (wd & 0xFFF) in b.named}
            b.events, b.screens = u.events, set(u.screens) if bi == 0 else {("band", n, bi)}
            bands.append(b)
        w.units[n] = bands[0]
        w.bands = getattr(w, "bands", {})
        w.bands[n] = (cut, bands)
        say("world %d list $%02X: %d tile numbers, cut at row %d: band 0 rows 0-%d %d tiles, band 1 rows %d-63 %d tiles" % (
            w.wn, n, len(u.named), cut, cut - 1, best[2], cut, best[3]))


# Pictures whose tiles on the map at once are more than one set holds, shown one 32 x 32 quadrant at a time by the script's scroll (the settled rule for
# pictures over 1,024 tiles: sets switched with the scroll, as the bands): (world, the picture's list) -> its lists in draw order (the picture first, then the
# lists the script draws over it without a clear). Scene 0E's list $0D (LAC at $06A8 of script 6B:87C2) with $12 and $13 over its top half: 1,194 tiles on the
# map at once; the script's SetScroll commands ($06AE-$06E4: operands 10 11 01 00 ...) show one quadrant at a time; each quadrant's union is at most 650 tiles.
QUAD_LISTS = {(5, 0x0D): (0x0D, 0x12, 0x13)}


def cut_quads(w, say):
    """Each member list of a quadrant picture becomes four units (its cells in quadrant q = column bit 5 + 2 * row bit 5), each in quadrant q's set."""
    w.quads = {}
    for (wn, base), members in QUAD_LISTS.items():
        if wn != w.wn or base not in w.units:
            continue
        table = []
        for m in members:
            u = w.units[m]
            qs = []
            for q in range(4):
                x = Unit(w.wn, m)
                x.name = u.name + "q%d" % q
                x.quad = q
                x.cells = {rc: wd for rc, wd in u.cells.items() if (rc[1] >> 5) + 2 * (rc[0] >> 5) == q}
                x.named = {tl: tw for tl, tw in u.named.items() if any((wd & 0xFFF) == tl for wd in x.cells.values())}
                x.writes = {tl: tw for tl, tw in u.writes.items() if tl in x.named}
                x.spr_tiles = set(u.spr_tiles) if q == 0 else set()
                x.pals = {wd >> 12 for wd in x.cells.values() if (wd & 0xFFF) in x.named}
                x.events = u.events
                x.screens = {("quad", base, q)}
                qs.append(x)
            w.units[m] = qs[0]
            w.extra_units += qs[1:]
            table.append((m, qs))
        w.quads[base] = table
        say("world %d list $%02X: a quadrant picture (%s): per quadrant %s tiles" % (w.wn, base, " ".join("$%02X" % m for m in members),
            ", ".join(str(len(set().union(*[set(qs[q].named) for m, qs in table]))) for q in range(4))))


class Set:
    def __init__(self, wn, sid, units):
        self.wn, self.id, self.units = wn, sid, units
        self.pals = set()
        for u in units:
            self.pals |= u.pals
            u.set = self
        self.mode = 3 if len(self.pals) > 8 else 1


def make_sets(w, gid):
    parent = {}

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    allunits = list(w.units.values()) + [b for n, (cut, bs) in getattr(w, "bands", {}).items() for b in bs[1:]] + w.extra_units
    for u in allunits:
        parent[u.name] = u.name
    byscreen = collections.defaultdict(list)
    for u in allunits:
        for s in u.screens:
            byscreen[s].append(u.name)
    for s, names in byscreen.items():
        for x in names[1:]:
            parent[find(x)] = find(names[0])
    groups = collections.OrderedDict()
    for u in allunits:
        groups.setdefault(find(u.name), []).append(u)
    sets = []
    for g in groups.values():
        sets.append(Set(w.wn, gid + len(sets), g))
    return sets


def finish_set(s, w, events_by_unit):
    """Slots, the base contents, the animated tiles, the palette map or the CGRAM entries."""
    # base content of each tile: the content at the first draw of a unit naming it
    base = {}
    for u in s.units:
        for tl, tw in u.named.items():
            base.setdefault(tl, tw)
    # tile $110: ClearScreenState's fill (a set carries it if it draws)
    names0 = {u.name for u in s.units}
    first_ev = next((e for e in w.events if not isinstance(e[3], tuple) and w.units.get(e[3]) is not None and w.units[e[3]].name in names0), None)
    fill_tw = tile_of(first_ev[5] if first_ev is not None else w.base, BLANK_TILE)     # its content when the set's first picture is drawn
    for u in s.units:
        if BLANK_TILE in u.named:
            fill_tw = u.named[BLANK_TILE]
            break
    s.fill_draws = not is_blank(fill_tw)
    if s.fill_draws:
        base.setdefault(BLANK_TILE, fill_tw)
        s.pals.add(0)
        s.mode = 3 if len(s.pals) > 8 else 1
    # animated: a tile that some unit of the set writes with a content other than the base, or that two units write differently
    versions = collections.defaultdict(set)
    for u in s.units:
        for tl, tw in u.writes.items():
            if tl in base:
                versions[tl].add(tw)
    s.animated = {tl for tl, vs in versions.items() if len(vs | {base[tl]}) > 1}
    s.base = base
    # the screens the set shows: the keys (mode 1 tile numbers, mode 3 (tile, palette) pairs) on the map after each draw of one of its units
    names = {u.name for u in s.units}
    states = []
    for e in w.events:
        u = w.units.get(e[3]) if not isinstance(e[3], tuple) else None
        if u is None or u.name not in names:
            continue
        keys = set()
        for (r, c), wd in e[4].items():
            t = wd & 0xFFF
            if t in base and not is_blank(base[t]):
                keys.add(t if s.mode == 1 else (t, wd >> 12))
        states.append(keys)
    order = sorted(base)
    if s.mode == 1:
        s.slot, s.shared = assign_slots(order, states, M1_CAP, "world %d set %d" % (w.wn, s.id))
        order = slot_order(s.slot)
        q, used = {}, set()
        for p in sorted(s.pals):
            if p < 8:
                q[p] = p
                used.add(p)
        free = [x for x in range(8) if x not in used]
        for p in sorted(s.pals):
            if p >= 8:
                q[p] = free.pop(0)
        s.q = q
        s.paltab = bytes(q.get(p, 0xFF) for p in range(16))
        blob = bytearray(32)
        for t in order:
            blob += struct.pack("<16H", *base[t])
        s.blob = bytes(blob)
        s.nslots = len(order) + 1
        s.fill = (s.slot[BLANK_TILE] | q[0] << 10) if (s.fill_draws and BLANK_TILE in s.slot) else 0
        s.objres = 0
    else:
        pairs = set()
        for u in s.units:
            for (r, c), wd in u.cells.items():
                if (wd & 0xFFF) in u.named:
                    pairs.add((wd & 0xFFF, wd >> 12))
        if s.fill_draws:
            pairs.add((BLANK_TILE, 0))
        porder = sorted(pairs)
        s.slot, shared = assign_slots(porder, states, M3_CAP, "world %d set %d" % (w.wn, s.id))
        s.shared = shared
        ents = set()
        for (t, P) in porder:
            contents = {base[t]} | versions.get(t, set())
            for tw in contents:
                for row in pixels(tw):
                    for i in row:
                        if i:
                            ents.add((P, i))
        if len(ents) > 255:
            raise SystemExit("story: world %d set %d: %d colour entries over 255" % (w.wn, s.id, len(ents)))
        eorder = sorted(ents)
        s.entry = {pi: BG_SLOTS[k] for k, pi in enumerate(eorder)}
        s.nentries = len(eorder)
        s.objres = 0 if len(eorder) <= 135 else -(-(len(eorder) - 135) // 15)
        blob = bytearray(64)
        sorder = slot_order(s.slot)
        for pr in sorder:
            blob += tile8(base[pr[0]], pr[1], s.entry)
        s.blob = bytes(blob)
        s.nslots = len(sorder) + 1
        s.fill = s.slot[(BLANK_TILE, 0)] if s.fill_draws else 0
        s.q = None
        s.paltab = None
    s.map_base = MAP1 if s.mode == 1 else MAP3


LOST = {}


def assign_slots(keys, states, cap, what):
    """Slots 1.. for the keys. When they fit `cap`, one each. Else (a set whose pictures name more tiles than VRAM holds, but never all at once: scene 0E's
    list $0D under its halves $12 and $13) keys that are never on the map together share a slot: greedy by first appearance, a key takes the lowest slot no key
    of a state it is in holds. -> (key -> slot, the keys whose slot is shared: their tiles are sent with every unit that shows them)."""
    if len(keys) <= cap:
        return {k: i + 1 for i, k in enumerate(keys)}, set()
    seen = []
    for st in states:
        for k in sorted(st, key=lambda x: (x if isinstance(x, tuple) else (x, 0))):
            if k not in seen:
                seen.append(k)
    seen += [k for k in keys if k not in set(seen)]
    member = collections.defaultdict(list)
    for i, st in enumerate(states):
        for k in st:
            member[k].append(i)
    held = [set() for _ in states]
    slot = {}
    for k in seen:
        busy = set()
        for i in member[k]:
            busy |= held[i]
        sl = 1
        while sl in busy:
            sl += 1
        if sl > cap:
            LOST.setdefault(what, []).append(k)        # more keys on the map at once than the slots: the key draws nothing (slot 0); reported
            slot[k] = 0
            continue
        slot[k] = sl
        for i in member[k]:
            held[i].add(sl)
    count = collections.Counter(sl for sl in slot.values() if sl)
    return slot, {k for k, sl in slot.items() if sl and count[sl] > 1}


def slot_order(slot):
    """The keys in slot order (the first key of a shared slot gives the set load's content)."""
    first = {}
    for k, sl in slot.items():
        if sl:
            first.setdefault(sl, k)
    return [first[sl] for sl in range(1, max(first) + 1)] if first else []


def snes_word(s, wd, named):
    t = wd & 0xFFF
    if t not in named or is_blank(named[t]):
        return 0
    if s.mode == 1:
        return (s.slot[t] | s.q[wd >> 12] << 10) if s.slot.get(t) else 0
    return s.slot.get((t, wd >> 12), 0)


def tile_patch(s, t, tw):
    """[(vmadd, bytes)] rewriting tile t's slots of set s with the content tw."""
    if s.mode == 1:
        return [(s.slot[t] * 16, struct.pack("<16H", *tw))] if s.slot.get(t) else []
    out = []
    for (tt, P), sl in sorted(s.slot.items(), key=lambda kv: kv[1]):
        if tt == t and sl:
            out.append((sl * 32, tile8(tw, P, s.entry)))
    return out


def coalesce_words(items):
    """[(vmadd, word)] sorted -> [(vmadd, [words])] runs of contiguous addresses."""
    runs = []
    for a, wd in sorted(items):
        if runs and runs[-1][0] + len(runs[-1][1]) == a:
            runs[-1][1].append(wd)
        else:
            runs.append((a, [wd]))
    return runs


def coalesce_bytes(items):
    runs = []
    for a, b in sorted(items):
        n = len(b) // 2
        if runs and runs[-1][0] + len(runs[-1][1]) // 2 == a:
            runs[-1][1].extend(b)
        else:
            runs.append((a, bytearray(b)))
    return [(a, bytes(b)) for a, b in runs]


# ---------------------------------------------------------------------------------------------------------------------------------------------------------
# 3. the ROM: blobs in FIXED (queue-0 sources) and MSU (bulk-only sources) units
# ---------------------------------------------------------------------------------------------------------------------------------------------------------

class Store:
    def __init__(self, kind, prefix, cap):
        self.kind, self.prefix, self.cap = kind, prefix, cap
        self.units = []             # [[(label, bytes)], size]
        self.where = {}             # label -> unit index

    def add(self, label, data):
        data = bytes(data)
        if len(data) > self.cap:
            raise SystemExit("story: blob %s is %d bytes, more than a %s unit" % (label, len(data), self.kind))
        for i, (items, size) in enumerate(self.units):
            if size + len(data) <= self.cap:
                items.append((label, data))
                self.units[i][1] += len(data)
                self.where[label] = i
                return label
        self.units.append([[(label, data)], len(data)])
        self.where[label] = len(self.units) - 1
        return label


class Rec:
    def __init__(self, vmadd, label, off, nbytes, msu):
        self.vmadd, self.label, self.off, self.nbytes, self.msu = vmadd, label, off, nbytes, msu

    def text(self):
        return "    .word $%04X, .loword(%s + %d)\n    .byte .bankbyte(%s + %d)\n    .word %d" % (
            self.vmadd | (0x8000 if self.msu else 0), self.label, self.off, self.label, self.off, self.nbytes)


def split_recs(vmadd, label, data, msu, unit_words):
    """Records of at most BULK_MAX bytes (a record's VRAM address advances by its bytes / 2)."""
    out = []
    off = 0
    while off < len(data):
        n = min(BULK_MAX, len(data) - off)
        out.append(Rec(vmadd + off // 2, label, off, n, msu))
        off += n
    return out


# ---------------------------------------------------------------------------------------------------------------------------------------------------------
# 4. the comparison: every screen of every trace, the SNES form against the original's video memory model
# ---------------------------------------------------------------------------------------------------------------------------------------------------------

def cell_ok(s, vr, wd, vram, r, c):
    """The SNES cell (r, c) of the VRAM image vr (set s) draws the original's cell word wd (tiles in vram): each pixel the same original palette and index (0: backdrop)."""
    want = pixels(tile_of(vram, wd & 0xFFF))
    P = wd >> 12
    sw = vr[map_addr(s.map_base, r, c)]
    if s.mode == 1:
        inv_q = {qq: p for p, qq in s.q.items()}
        slot, qq = sw & 0x3FF, (sw >> 10) & 7
        got = pixels(tuple(vr[slot * 16 + k] for k in range(16)))
        return all((want[y][x] == 0 and got[y][x] == 0) or (want[y][x] == got[y][x] and inv_q.get(qq) == P) for y in range(8) for x in range(8)), sw
    inv_e = {e: pi for pi, e in s.entry.items()}
    slot = sw & 0x3FF
    tb = [vr[slot * 32 + k] for k in range(32)]
    for y in range(8):
        for x in range(8):
            e = 0
            for k in range(8):
                word = tb[(k >> 1) * 8 + y]
                e |= (((word >> (8 * (k & 1))) & 0xFF) >> (7 - x) & 1) << k
            i = want[y][x]
            if i == 0 and e == 0:
                continue
            if i == 0 or e == 0 or inv_e.get(e) != (P, i):
                return False, sw
    return True, sw


def load_image(s, recs_of):
    vr = [0] * 0x8000
    for r in recs_of[("set", s.id)]:
        apply_rec(vr, r)
    for k in range(4):
        for i in range(1024):
            vr[s.map_base + k * 0x400 + i] = s.fill
    return vr


def compare_world(w, sets_of, recs_of, say):
    """Simulates the SNES VRAM as story.s fills it (set loads, unit records; a quadrant picture: the visible quadrant's set and its members' quadrant units, for every
    quadrant) through the traces and compares every map cell's pixels (original palette and index per pixel; index 0 is the backdrop) with the original's.
    -> (cells compared, cells that differ, by list)."""
    total = bad = 0
    worst = collections.Counter()
    vr = [0] * 0x8000
    loaded = None
    last_screen = None
    quad = None                                   # (base, [members drawn]) of the quadrant picture on screen
    members = {m: (base, qs) for base, table in w.quads.items() for m, qs in table}
    for ti, sid, t, what, cells, vram in w.events:
        if isinstance(what, tuple):
            continue
        u = w.units.get(what)
        if u is None:
            continue
        if sid != last_screen:
            quad = None
            if loaded is not None:
                for k in range(4):                # ClearScreenState -> StoryClear: the map filled with the loaded set's blank cell
                    for i in range(1024):
                        vr[loaded.map_base + k * 0x400 + i] = loaded.fill
        last_screen = sid
        if what in members and (what in w.quads or quad is not None):
            if what in w.quads:
                quad = (what, [])
            quad[1].append(what)
            table = dict(w.quads[quad[0]])
            for q in range(4):
                sq = table[quad[0]][q].set
                vq = load_image(sq, recs_of)
                for m in quad[1]:
                    for r in recs_of[("unit", table[m][q].name)]:
                        apply_rec(vq, r)
                for (r, c), wd in cells.items():
                    if (c >> 5) + 2 * (r >> 5) != q:
                        continue
                    ok, sw = cell_ok(sq, vq, wd, vram, r, c)
                    total += 1
                    if not ok:
                        bad += 1
                        worst[what] += 1
            loaded = None
            continue
        if what in getattr(w, "bands", {}):
            cut, bs = w.bands[what]                # a banded picture: band b (rows of the band) as StoryBandUpdate draws it for a scroll inside it
            for b in bs:
                vb = load_image(b.set, recs_of)
                for r in recs_of[("unit", b.name)]:
                    apply_rec(vb, r)
                for (r, c), wd in cells.items():
                    if (r >= cut) != (bs.index(b) == 1):
                        continue
                    ok, sw = cell_ok(b.set, vb, wd, vram, r, c)
                    total += 1
                    if not ok:
                        bad += 1
                        worst[what] += 1
            loaded = None
            continue
        s = u.set
        if loaded is not s:
            vr = load_image(s, recs_of)
            loaded = s
        for r in recs_of[("unit", u.name)]:
            apply_rec(vr, r)
        for (r, c), wd in cells.items():
            ok, sw = cell_ok(s, vr, wd, vram, r, c)
            total += 1
            if not ok and os.environ.get("STORY_DEBUG") and bad < 3:
                print("DEBUG w%d ev %s screen %d cell %d,%d pce $%04X snes $%04X set %d mode %d" % (w.wn, what, sid, r, c, wd, sw, s.id, s.mode))
            if not ok:
                bad += 1
                worst[what] += 1
    return total, bad, worst


def apply_rec(vr, r):
    data = r.data
    for i in range(0, len(data), 2):
        vr[(r.vmadd + i // 2) & 0x7FFF] = data[i] | data[i + 1] << 8


# ---------------------------------------------------------------------------------------------------------------------------------------------------------
# 5. main
# ---------------------------------------------------------------------------------------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--no-compare", action="store_true")
    ap.add_argument("--stubs", action="store_true", help="also write the snes/engine/native_story_*.s, native_sty*.s, native_stm*.s stubs (only once gamebuild.py's "
                    "DATA_RE / MSU_RE name them: before that the build takes them for code)")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    rep = []

    def say(s=""):
        print(s)
        rep.append(s)

    fixed = Store("FIXED", "sty", FIXED_UNIT)
    msu = Store("MSU", "stm", MSU_UNIT)
    worlds = collections.OrderedDict()
    allsets = []
    for wn in WORLDS:
        w = World(wn)
        trace_world(w)
        cut_bands(w, say)
        cut_quads(w, say)
        sets = make_sets(w, len(allsets))
        for s in sets:
            finish_set(s, w, None)
        allsets += sets
        worlds[wn] = w
        w.sets = sets

    # ---- records ----
    recs_of = {}
    unit_meta = {}               # unit name -> (global index, flags, spr)
    fill_label = {0: fixed.add("sty_fill_0000", bytes(2048))}      # the blank map (StoryLoadWorld, StoryClear with no set loaded)
    tables = []                  # text lines of story_top.inc
    unit_list = []               # (world, unit) in global order
    for wn, w in worlds.items():
        for n, u in w.units.items():
            unit_list.append((w, u))
        for n, (cut, bs) in getattr(w, "bands", {}).items():
            for b in bs[1:]:
                unit_list.append((w, b))
        for x in w.extra_units:
            unit_list.append((w, x))
    for s in allsets:
        lab = "sty_tiles_%d" % s.id
        msu.add(lab, s.blob)
        rs = split_recs(0, lab, s.blob, True, None)
        for r in rs:
            r.data = s.blob[r.off:r.off + r.nbytes]
        recs_of[("set", s.id)] = rs
        if s.fill not in fill_label:
            fl = "sty_fill_%04X" % s.fill
            fixed.add(fl, struct.pack("<1024H", *([s.fill] * 1024)))
            fill_label[s.fill] = fl
    stats = collections.Counter()
    for w, u in unit_list:
        s = u.set
        cellw = {}
        for (r, c), wd in u.cells.items():
            cellw[map_addr(s.map_base, r, c)] = snes_word(s, wd, u.named)
        runs = coalesce_words(cellw.items())
        patch = []
        shared_tiles = {k if s.mode == 1 else k[0] for k in s.shared}
        for tl in sorted(set(u.writes) | set(u.named)):
            # a shared slot holds the tile only while a unit that shows it is drawn; an animated tile's new content goes with the unit that writes it
            if (tl in u.named and tl in shared_tiles) or (tl in u.writes and tl in s.animated and tl not in shared_tiles):
                patch += tile_patch(s, tl, u.writes.get(tl, u.named.get(tl)))
        pruns = coalesce_bytes(patch)
        mapbytes = sum(len(ws) * 2 for a, ws in runs)
        patchbytes = sum(len(b) for a, b in pruns)
        cost = sum(59 + len(ws) * 2 + len(ws) * 2 // 32 for a, ws in runs)           # the queue's charge for the records (engine.inc: a record costs 59 + length + length / 32 units)
        small = (len(u.cells) <= SMALL or cost <= SMALL_COST) and patchbytes <= SMALL_BYTES
        store = fixed if small else msu
        recs = []
        blob = bytearray()
        lab = "sty_u_%s" % u.name
        for a, b in pruns:
            recs.append((a, len(blob), len(b)))
            blob += b
        for a, ws in runs:
            recs.append((a, len(blob), len(ws) * 2))
            blob += struct.pack("<%dH" % len(ws), *ws)
        store.add(lab, blob)
        rl = []
        for a, off, nb in recs:
            o = 0
            while o < nb:
                k = min(BULK_MAX, nb - o)
                r = Rec(a + o // 2, lab, off + o, k, not small)
                r.data = bytes(blob[off + o:off + o + k])
                rl.append(r)
                o += k
        recs_of[("unit", u.name)] = rl
        flags = (0 if small else 1) | (4 if u.band == 0 else 0)
        # the sprite part: any pattern word the list writes may be in a cell a sprite frame names (obj_build's world profile holds the list's pairs): StoryList
        # returns A nonzero and the caller gives the list to ObjLoadList
        unit_meta[u.name] = (flags, 1 if (u.spr_tiles or u.writes) else 0)
        stats["units"] += 1
        stats["cells"] += len(u.cells)
        stats["mapbytes"] += mapbytes
        stats["patchbytes"] += patchbytes
        stats["small"] += 1 if small else 0

    # ---- copy lists (the opening's copy list 0; the story overlays hold the same list, whose start no script makes: built for every world that has it) ----
    steps = bytearray()
    step_refs = {}
    copy_tab = {}                # world -> {copy list: offset}
    for wn, w in worlds.items():
        copy_tab[wn] = {}
        started = [(e[1], e[0], e[4], e[5]) for e in w.events if isinstance(e[3], tuple)]
        for ci, cmds in sorted(w.ov.copies.items()):
            if wn == 9:
                continue                                  # the stage overlay's copy lists are the stage's (vlist), not the continue screen's
            st = [x for x in started if True]
            # the set it runs on: the screen it is started on (the opening's copy list 0 over list 03); not started: the set of a unit naming its destination
            ev = None
            for e in w.events:
                if isinstance(e[3], tuple) and e[3] == ("COPY", ci):
                    ev = e
                    break
            if ev is not None:
                sid = ev[1]
                us = [u for u in w.units.values() if sid in u.screens]
                s = us[0].set if us else None
                vram = ev[5]
            else:
                dst_tiles = {c[2] >> 4 for c in cmds if c[0] == "C"}
                us = [u for u in w.units.values() if any(t in u.named for t in dst_tiles)]
                s = us[0].set if us else None
                vram = w.base
            if s is None:
                say("world %d copy list %d: no unit names its destination tiles: not built" % (wn, ci))
                continue
            off = len(steps)
            copy_tab[wn][ci] = off
            steps += struct.pack("<H", s.id)
            for c in cmds:
                if c[0] == "H":
                    steps += bytes((0x00, c[1]))
                elif c[0] == "RST":
                    steps += bytes((0x02,))
                elif c[0] == "END":
                    steps += bytes((0x80,))
                else:
                    _, src, dst, cnt = c
                    if dst < 0x1000 or src < 0x1000 or dst & 15 or cnt & 15:
                        raise SystemExit("story: world %d copy list %d: a copy that is not whole background tiles ($%04X -> $%04X x %d)" % (wn, ci, src, dst, cnt))
                    patch = []
                    for k in range(cnt // 16):
                        t = (dst >> 4) + k
                        tw = tuple((vram[src + 16 * k + i] or 0) for i in range(16))
                        if (s.mode == 1 and t in s.slot) or (s.mode == 3 and any(pr[0] == t for pr in s.slot)):
                            patch += tile_patch(s, t, tw)
                    for a, b in coalesce_bytes(patch):
                        lab = fixed.add("sty_cp%d_%d_%d" % (wn, ci, len(steps)), b)
                        steps += bytes((0x01,))
                        r = Rec(a, lab, 0, len(b), False)
                        step_refs[len(steps)] = r
                        steps += bytes(7)
            say("world %d copy list %d: %s on set %d (%s)" % (wn, ci, " ".join(x[0] if x[0] != "C" else "C$%04X>$%04Xx%d" % x[1:] for x in cmds), s.id,
                                                          "started by the script" if ev is not None else "no script starts it: built on the set that names its tiles"))

    # ---- colours: Mode 3 CGRAM images; palette lists rewritten per set (run lists) ----
    eff_recs = {}                # (world, list, set) -> label
    fade_recs = {}               # (world, fade list, set) -> label
    eff_lines = []
    images = {}
    for wn, w in worlds.items():
        try:
            pl = apal.Palettes(w.m)
        except Exception:
            pl = None
        for s in w.sets:
            screens = set()
            for u in s.units:
                screens |= {x for x in u.screens if isinstance(x, int)}
            lists = set()
            for sc in screens:
                lists |= w.effects.get(sc, set())
            s.eff_lists = sorted(x for x in lists if x is not None)
            cg = [0] * 256
            have = 0
            first = min(screens) if screens else None
            vce = w.vce_at.get(first) or [None] * 512
            if s.mode == 3:
                pe = s.entry.items()
            else:
                pe = [((P, i), s.q[P] * 16 + i) for P in s.q for i in range(1, 16)]
            for (P, i), e in pe:
                c = vce[P * 16 + i]
                if c is not None:
                    cg[e] = colourconv.snes(c)
                    have += 1
            if vce[0] is not None:
                cg[0] = colourconv.snes(vce[0])
            s.nimage = len(list(pe)) if s.mode == 1 else s.nentries
            fixed.add("sty_img_%d" % s.id, struct.pack("<%dH" % (128 if s.mode == 1 else 256), *cg[:128 if s.mode == 1 else 256]))
            s.image = cg
            s.image_have = have
        # rewritten palette lists: every list a script starts, for the set of the screen it starts with
        for s in w.sets:
            for n in s.eff_lists:
                if pl is None:
                    continue
                try:
                    timer, rounds, loads = pl.loads(n)
                except Exception:
                    continue
                if s.mode == 1:
                    cgmap = {P * 16 + i: s.q[P] * 16 + i for P in s.q for i in range(1, 16)}
                    cgmap[0] = 0
                else:
                    cgmap = {P * 16 + i: e for (P, i), e in s.entry.items()}
                    cgmap[0] = 0
                lab = "sty_eff_%d_%02X_%d" % (wn, n, s.id)
                body = [".byte %d, %d" % (timer, rounds)]
                for addr, cols in loads:
                    runs = []
                    for i, c in enumerate(cols):
                        o = (addr + i) & 0x1FF
                        if o >= 0x100 or o not in cgmap:
                            continue
                        e = cgmap[o]
                        if runs and runs[-1][0] + len(runs[-1][1]) == e:
                            runs[-1][1].append(colourconv.snes(c))
                        else:
                            runs.append((e, [colourconv.snes(c)]))
                    sub = lab + "_%d" % len(body)
                    eff_lines.append("%s:" % sub)
                    for e0, vals in runs:
                        eff_lines.append("    .word %d, $%04X" % (len(vals), e0))
                        eff_lines.append("    .word " + ",".join("$%04X" % v for v in vals))
                    eff_lines.append("    .word 0")
                    body.append(".addr %s" % sub)
                body.append(".word $FFFF")
                eff_lines.append("%s:" % lab)
                eff_lines += ["    " + b for b in body]
                eff_recs[(wn, n, s.id)] = lab
        # fade lists (EndingEffectFade, ending.s 6C:8371): per set, the background palettes a fade list names as runs of CGRAM entries; its sprite palettes
        # (VCE addresses $100 and up) stay the game's (obj_pal's colours)
        b6c = w.m.bank[0x6C]
        rd = lambda a: b6c[(a - 0x8000) & 0x1FFF]
        wd = lambda a: rd(a) | rd(a + 1) << 8
        ftab = wd(0x9402)
        for s in w.sets:
            screens = set()
            for u in s.units:
                screens |= {x for x in u.screens if isinstance(x, int)}
            for n in sorted(set().union(*[w.fades.get(sc, set()) for sc in screens]) if screens else []):
                if n is None or n >= 0x80:
                    continue
                a = wd(ftab + 2 * n)
                if not 0x8000 <= a < 0xA000:
                    continue
                timer = rd(a)
                addrs = []
                k = a + 1
                while rd(k) != 0xFF and len(addrs) < 32:
                    addrs.append(wd(k) & 0x1FF)
                    k += 2
                if s.mode == 1:
                    cgmap = {P * 16 + i: s.q[P] * 16 + i for P in s.q for i in range(1, 16)}
                else:
                    cgmap = {P * 16 + i: e for (P, i), e in s.entry.items()}
                ents = sorted({cgmap[(x & 0x1F0) + i] for x in addrs if x < 0x100 for i in range(16) if (x & 0x1F0) + i in cgmap})
                runs = []
                for e in ents:
                    if runs and runs[-1][0] + runs[-1][1] == e:
                        runs[-1][1] += 1
                    else:
                        runs.append([e, 1])
                lab = "sty_fade_%d_%02X_%d" % (wn, n, s.id)
                eff_lines.append("%s:" % lab)
                eff_lines.append("    .byte %d" % timer)
                eff_lines.append("    .addr %s_r" % lab)
                eff_lines.append("    .word " + ", ".join(["$%04X" % x for x in addrs if x >= 0x100] + ["$FFFF"]))
                eff_lines.append("%s_r:" % lab)
                for e0, cnt in runs:
                    eff_lines.append("    .word %d, $%04X" % (cnt, e0))
                eff_lines.append("    .word 0")
                fade_recs[(wn, n, s.id)] = lab

    # ---- the comparison ----
    if not args.no_compare:
        say("")
        say("comparison (build time, no run): every screen of every script trace, SNES form as story.s sends it against the original's video memory model, pixel by pixel")
        for wn, w in worlds.items():
            tot, bad, worst = compare_world(w, None, recs_of, say)
            say("  world %d (%s): %d cells over %d screens drawn, %d differ%s" % (wn, w.W["name"], tot, len([e for e in w.events if not isinstance(e[3], tuple)]), bad,
                ("; by list: " + ", ".join("$%02X:%d" % kv for kv in worst.most_common(8))) if bad else ""))

    # ---- write the data ----
    write_data(args.out, worlds, allsets, unit_list, unit_meta, recs_of, fill_label, fixed, msu, steps, step_refs, copy_tab, (eff_recs, fade_recs), eff_lines, say, stats, args.stubs)
    with open(os.path.join(args.out, "report.txt"), "w") as f:
        f.write("\n".join(rep) + "\n")


def write_stubs(d, names):
    with open(os.path.join(d, "native_story_top.s"), "w") as f:
        f.write("; native scene worlds 1-9: the tables (FIXED class): build product of tools/snes/native/story.py (build/snes/native/story/story_top.inc)\n.p816\n"
                ".segment \"CODE\"\n.include \"build/snes/native/story/story_top.inc\"\n")
    with open(os.path.join(d, "native_story_rec.s"), "w") as f:
        f.write("; native scene worlds 1-9: palette lists and queue records (FIXED class): build product of tools/snes/native/story.py (build/snes/native/story/story_rec.inc)\n.p816\n"
                ".segment \"CODE\"\n.include \"build/snes/native/story/story_rec.inc\"\n")
    for store, stem in names:
        with open(os.path.join(d, "native_%s.s" % stem), "w") as f:
            f.write("; native scene worlds 1-9: %s data unit: build product of tools/snes/native/story.py (build/snes/native/story/%s.inc)\n.p816\n"
                    ".segment \"CODE\"\n.include \"build/snes/native/story/%s.inc\"\n" % (store.kind, stem, stem))


def write_data(out, worlds, allsets, unit_list, unit_meta, recs_of, fill_label, fixed, msu, steps, step_refs, copy_tab, recsets, eff_lines, say, stats, stubs):
    eff_recs, fade_recs = recsets
    T = []
    A = T.append
    A("; story_top.inc -- GENERATED by tools/snes/native/story.py (do not edit). Scene worlds 1-9 in SNES form; read by snes/native/story.s.")
    A(".export StWorldTab, StUnitTab, StSetTab, StBandTab, StQuadTab, StSteps, StNoPal, StFadeTab")
    A("")
    A("; StNoPal: the palette map of a mode 3 set for bg_pal (no original palette is drawn: the set's colours are its CGRAM image and its rewritten palette lists)")
    A("StNoPal:")
    A("    .res 16, $FF")
    A("; StFadeTab: an SNES channel level (0-31, the levels colourconv makes: v << 2 | v >> 1 of the original's 0-7) -> the level one original step lower")
    A("StFadeTab:")
    A("    .byte " + ",".join("%d" % colourconv.level5(max((c >> 2) - 1, 0)) for c in range(32)))
    A("")
    A("; StWorldTab: 16 bytes per world 0-9 (world 0 is the front end's: empty): list map (ptr3: 128 words, list number -> global unit, $FFFF none), copy map (ptr3: 8 words,")
    A(";   copy list -> offset in StSteps, $FFFF none), effect map (ptr3: 128 words, palette list -> (same bank) a list of (set word, list ptr3) entries ended by")
    A(";   a set word $FFFF; 0 none), fade map (ptr3: the same for the fade lists: .byte timer, .addr runs (`.word count, first CGRAM entry`, `.word 0` ends),")
    A(";   then the sprite palettes' VCE addresses (words, $FFFF ends: they stay the game's)), pad x4")
    A("StWorldTab:")
    A("    .res 16, 0")
    for wn in range(1, 10):
        A("    .faraddr StListMap%d, StCopyMap%d, StEffMap%d, StFadeMap%d\n    .res 4, 0" % (wn, wn, wn, wn))
    unit_index = {}
    for i, (w, u) in enumerate(unit_list):
        unit_index[u.name] = i
    for wn, w in worlds.items():
        A("StListMap%d:" % wn)
        row = []
        for n in range(128):
            u = w.units.get(n)
            row.append("$%04X" % unit_index[u.name] if u is not None else "$FFFF")
        for k in range(0, 128, 16):
            A("    .word " + ",".join(row[k:k + 16]))
        A("StCopyMap%d:" % wn)
        A("    .word " + ",".join("%d" % copy_tab[wn][c] if c in copy_tab[wn] else "$FFFF" for c in range(8)))
        A("StEffMap%d:" % wn)
        byn = collections.defaultdict(list)
        for (wx, n, sid), lab in eff_recs.items():
            if wx == wn:
                byn[n].append((sid, lab))
        row = []
        for n in range(128):
            row.append("StEff%d_%02X" % (wn, n) if n in byn else "0")
        for k in range(0, 128, 16):
            A("    .addr " + ",".join(row[k:k + 16]))
        for n, pairs in sorted(byn.items()):
            A("StEff%d_%02X:" % (wn, n))
            for sid, lab in pairs:
                A("    .word %d\n    .faraddr %s" % (sid, lab))
            A("    .word $FFFF")
        A("StFadeMap%d:" % wn)
        byf = collections.defaultdict(list)
        for (wx, n, sid), lab in fade_recs.items():
            if wx == wn:
                byf[n].append((sid, lab))
        row = ["StFade%d_%02X" % (wn, n) if n in byf else "0" for n in range(128)]
        for k in range(0, 128, 16):
            A("    .addr " + ",".join(row[k:k + 16]))
        for n, pairs in sorted(byf.items()):
            A("StFade%d_%02X:" % (wn, n))
            for sid, lab in pairs:
                A("    .word %d\n    .faraddr %s" % (sid, lab))
            A("    .word $FFFF")
    A("")
    A("; StUnitTab: 16 bytes per unit: set (word), flags (bit 0 BULK: the screen goes off and the bulk queue sends it, its sources may be MSU; bit 2 band 0 of a")
    A(";   banded picture), sprite (1: the list also writes sprite cells: the caller gives the list to ObjLoadList), record count (word), records (ptr3), pad x7")
    A("StUnitTab:")
    for i, (w, u) in enumerate(unit_list):
        fl, spr = unit_meta[u.name]
        A("    .word %d\n    .byte %d, %d\n    .word %d\n    .faraddr StRec_%s\n    .res 7, 0    ; %d: world %d list $%02X%s, %d cells" % (
            u.set.id, fl, spr, len(recs_of[("unit", u.name)]), u.name, i, w.wn, u.n, "" if u.band is None else " band %d" % u.band, len(u.cells)))
    A("")
    A("; StSetTab: 32 bytes per set: mode (1 or 3), sprite groups the picture takes (mode 3: OBJ palettes 7 down), tile records (word count, ptr3), fill word")
    A(";   (the map's blank cell: ClearScreenState's $0110), fill blob (ptr3: 1,024 fill words), bg_pal's palette map (ptr3: mode 1 the set's 16 bytes, mode 3 the")
    A(";   map that draws nothing, StNoPal), map base (word: VRAM word of BG1's map), BG1SC byte, BGMODE byte, CGRAM image (ptr3: mode 1 entries 0-127, mode 3 0-255:")
    A(";   the colours the palette lists have put when its first picture is drawn), pad x10")
    A("StSetTab:")
    for s in allsets:
        A("    .byte %d, %d\n    .word %d\n    .faraddr StSetRec%d\n    .word $%04X\n    .faraddr %s\n    .faraddr StSetCol%d\n    .word $%04X\n    .byte $%02X, %d\n    .faraddr sty_img_%d\n    .res 10, 0"
          "    ; set %d (world %d): %d slots, %d palettes%s; units %s" % (
              s.mode, s.objres, len(recs_of[("set", s.id)]), s.id, s.fill, fill_label[s.fill], s.id, s.map_base, (s.map_base >> 10) << 2 | 3,
              s.mode, s.id, s.id, s.wn, s.nslots, len(s.pals), (", %d colour entries" % s.nentries) if s.mode == 3 else "",
              " ".join(u.name for u in s.units)))
    for s in allsets:
        if s.mode == 1:
            A("StSetCol%d:" % s.id)
            A("    .byte " + ",".join("$%02X" % b for b in s.paltab))
        else:
            A("StSetCol%d = StNoPal" % s.id)
    A("")
    A("; StBandTab: per banded picture, 8 bytes: world, list, first band-unit (word, global; band k >= 1 is that unit + k - 1), bands, the first row of band 1,")
    A(";   pad x2; a world byte $FF ends")
    A("StBandTab:")
    for wn, w in worlds.items():
        for n, (cut, bs) in getattr(w, "bands", {}).items():
            A("    .byte %d, $%02X\n    .word %d\n    .byte %d, %d, 0, 0" % (wn, n, unit_index[bs[1].name], len(bs), cut))
    A("    .byte $FF")
    A("")
    A("; StQuadTab: per quadrant picture: world, its list, members (the lists in draw order, the picture's first), pad; then per member 10 bytes: list, pad, the")
    A(";   units (words, global) of its quadrants 0-3 (quadrant = map column bit 5 + 2 * row bit 5; quadrant q's units are in quadrant q's set); a world byte $FF ends")
    A("StQuadTab:")
    for wn, w in worlds.items():
        for base, table in w.quads.items():
            A("    .byte %d, $%02X, %d, 0" % (wn, base, len(table)))
            for m, qs in table:
                A("    .byte $%02X, 0\n    .word %s" % (m, ", ".join(str(unit_index[x.name]) for x in qs)))
    A("    .byte $FF")
    A("")
    A("; StSteps: the copy lists' step streams: a set word (the set the stream's records are made for: a channel on another set does nothing), then $00 n hold,")
    A(";   $01 + a 7-byte queue record (sent through queue 0), $02 restart, $80 end (format_scenes.md 3.4)")
    A("StSteps:")
    i = 0
    st = bytes(steps)
    starts = set(o for wn in copy_tab for o in copy_tab[wn].values())
    while i < len(st):
        if i in starts:
            A("    .word %d" % (st[i] | st[i + 1] << 8))
            i += 2
        elif i in step_refs:
            A(step_refs[i].text())
            i += 7
        else:
            A("    .byte $%02X" % st[i])
            i += 1
    A("    .byte $80")
    A("")
    open(os.path.join(out, "story_top.inc"), "w").write("\n".join(T) + "\n")
    T = []
    A = T.append
    A("; story_rec.inc -- GENERATED by tools/snes/native/story.py (do not edit): the palette lists rewritten per set and the queue records of sets and units.")
    A("; StEffTab: the palette lists the scripts start, rewritten per set: .byte timer, rounds (bit 7 for ever), then per load .addr of a run list (`.word count,")
    A(";   first CGRAM entry` + count SNES colours; `.word 0` ends), .word $FFFF ends (the original's list, its colour address and packed block replaced: colours.py's run form)")
    A("StEffTab:")
    T += eff_lines
    A("")
    for s in allsets:
        A("StSetRec%d:" % s.id)
        for r in recs_of[("set", s.id)]:
            A(r.text())
    for w, u in unit_list:
        A("StRec_%s:" % u.name)
        for r in recs_of[("unit", u.name)]:
            A(r.text())
    labs = [ln[:-1] for ln in T if ln.endswith(":") and not ln.startswith(" ") and not ln.startswith(";")]
    T.insert(1, ".export " + ", ".join(labs))          # story_top.inc names them (the units', sets' and palette lists' far pointers)
    open(os.path.join(out, "story_rec.inc"), "w").write("\n".join(T) + "\n")
    # blobs
    names = []
    for store in (fixed, msu):
        for k, (items, size) in enumerate(store.units):
            stem = "%s%03d" % (store.prefix, k)
            names.append((store, stem))
            binp = os.path.join(out, stem + ".bin")
            data = b"".join(d for lab, d in items)
            open(binp, "wb").write(data)
            L = ["; %s.inc -- GENERATED by tools/snes/native/story.py: %s data unit (%d bytes)" % (stem, store.kind, size)]
            L.append(".export %s" % ", ".join(lab for lab, d in items))
            L.append("%s_start:" % stem)
            L.append('    .incbin "%s"' % binp)
            off = 0
            for lab, d in items:
                L.append("%s = %s_start + %d" % (lab, stem, off))
                off += len(d)
            open(os.path.join(out, stem + ".inc"), "w").write("\n".join(L) + "\n")
    # stubs (snes/engine/native_story_top.s, native_story_rec.s, native_sty*.s, native_stm*.s): stale ones removed; written only with --stubs. The same text is
    # always written to build/snes/native/story/stubs/ (for the wiring to copy).
    sdir = os.path.join(out, "stubs")
    os.makedirs(sdir, exist_ok=True)
    for f in os.listdir(sdir):
        os.remove(os.path.join(sdir, f))
    write_stubs(sdir, names)
    for f in os.listdir(STUBS):
        if stubs and (re.match(r"^native_sty0\d\d\.s$", f) or f.startswith("native_stm") or f in ("native_story_top.s", "native_story_rec.s")):   # (native_sty9NN: sprites.py's)
            os.remove(os.path.join(STUBS, f))
    if stubs:
        write_stubs(STUBS, names)
    open(os.path.join(out, "story_tab.inc"), "w").write("; story_tab.inc -- GENERATED by tools/snes/native/story.py\nST_NSETS = %d\nST_NUNITS = %d\n" % (len(allsets), len(unit_list)))
    # ---- the report ----
    say("")
    say("%-4s %-5s %-4s %-6s %-5s %-6s %-8s %s" % ("set", "world", "mode", "slots", "pals", "colrs", "bytes", "units"))
    for s in allsets:
        say("%-4d %-5d %-4d %-6d %-5d %-6s %-8d %s" % (s.id, s.wn, s.mode, s.nslots, len(s.pals), str(s.nentries) + ("+%dgrp" % s.objres if s.objres else "") if s.mode == 3 else "-",
                                                   len(s.blob), " ".join("$%02X%s" % (u.n, "" if u.band is None else "b%d" % u.band) for u in s.units)))
    m3 = [s for s in allsets if s.mode == 3]
    for what, ks in LOST.items():
        say("%s: %d tiles more than the slots on the map at once: they draw nothing (NOT SETTLED: needs a ruling)" % (what, len(ks)))
    say("")
    say("sets %d (mode 3: %d, mode 1: %d); units %d (%d with the screen on); cells %d; map bytes %d; tile-patch bytes %d" % (
        len(allsets), len(m3), len(allsets) - len(m3), stats["units"], stats["small"], stats["cells"], stats["mapbytes"], stats["patchbytes"]))
    for s in m3:
        if s.image_have < s.nimage:
            say("set %d: CGRAM image: %d of %d entries have a colour from the palette lists the trace has started by its first picture (its own: %s); the rest are 0" % (
                s.id, s.image_have, s.nimage, " ".join("$%02X" % x for x in s.eff_lists) or "none"))
    for wn, w in worlds.items():
        for u in w.units.values():
            if getattr(u, "untraced", False):
                say("world %d list $%02X: drawn by no script trace read here (its own set, from the loaded state)" % (wn, u.n))
            if u.conflicts:
                say("world %d list $%02X: %d named tiles held other contents at a later draw" % (wn, u.n, u.conflicts))
            if u.spr_tiles:
                say("world %d list $%02X: writes %d sprite cells' tiles (no map cell of the world names them): obj's (ObjLoadList)" % (wn, u.n, len(u.spr_tiles)))
    say("")
    fx = sum(size for items, size in fixed.units)
    ms = sum(size for items, size in msu.units)
    say("FIXED data: %d units (%s), %d bytes; MSU data: %d units (%s), %d bytes; tables story_top.inc %d bytes of text" % (
        len(fixed.units), ", ".join("sty%03d" % k for k in range(len(fixed.units))), fx, len(msu.units), ", ".join("stm%03d" % k for k in range(len(msu.units))), ms,
        os.path.getsize(os.path.join(out, "story_top.inc"))))
    say("stems: native_story_top, native_story_rec (FIXED), native_sty000..%03d (FIXED), native_stm000..%03d (MSU)" % (len(fixed.units) - 1, len(msu.units) - 1))


if __name__ == "__main__":
    main()
