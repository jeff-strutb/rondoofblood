#!/usr/bin/env python3
"""lists.py -- the stage list channels' data in SNES form, against the native rooms (rooms.py): every translation made here, at build time.

Used by rooms.py (not run on its own): `scan(st)` is called while a rooms.Stage is made, before its colour layout and its slots; `programs(st, b)` per room
after the room's slots are made. Format: snes/native_plan/format_lists.md. Engine side: snes/engine/vlist_run.s (OP_LOAD with length 64, OP_MAPN).

The original's lists (asm/rondo/system/list_channels.s, vram_update.s VramListFromIndex): kind 3 copy lists move video-memory words frame by frame (holds, restart, end);
VRAM lists (kind 2, the sequences' entries) write the video memory through the original's command lists. Reading them is vlist_build.py's (Overlay: the overlay's own
tables from its code operands; stage_view: the section's video memory after the stage's loads and the section's start list; video.py runs a VRAM list as the game's
interpreter does). What this file adds is the target:
  tile writes  a background tile a list rewrites (pattern words $1100 up, the tile drawn by a word of the stage's rooms or by a word a list writes to the map) is given its own
               slot in every room, one per (palette, tile) word, no flip sharing (rooms.py: the `listed` class); a write becomes one LOAD of the slot's 64 bytes (8bpp, a pixel the
               CGRAM entry of the stage layout: rooms.pixels / tile8) to VRAM word slot * 32.
  map writes   words below $1000 become MAPN runs: per cell the SNES word (the room's slot and flips) and the original word (TerrainMap, the game's collision form).
  sprite cells an entry that writes pattern words a sprite frame names and no background word draws is the sprite subsystem's (ObjLoadList, keyed by the list number).
Holds, restarts and ends are kept as they are.
"""
import collections
import importlib.util
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "engine"))
import disc  # noqa: E402
import kinds  # noqa: E402
import palettes  # noqa: E402
import writers  # noqa: E402
import sections  # noqa: E402
import video  # noqa: E402
import vlist_build as V  # noqa: E402

_spec = importlib.util.spec_from_file_location("huc_decode", os.path.join(TOP, "tools", "rondo", "huc.py"))
huc = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(huc)

PATTERN = V.PATTERN
MAP_END = V.MAP_END
UNIT = 30000                    # program bytes of one unit (FIXED: the SA-1 reads the ops)
TUNIT = 32768                   # tile bytes of one unit (PAGED: DMA source only)
TILE = 64                       # an 8bpp tile
CONTINUE_LIST = 0x6C            # the continue screen's picture (scenepic's)


# ---------------------------------------------------------------------------------------------------------------------------------------------
# the stage's lists, run once per section on the section's video memory

class StepLists:
    """One room start state (section step and the channels its entry's stream starts): its video memory, the copy lists whose sources it holds, the VRAM
    lists run on it."""

    def __init__(self, sid, c, step, ov, vnums, chans):
        # the original's order (stage_flow.s: StartStageLists, then SetUpStageObjects' full walk, then the frame's FrameRunListChannels): channel 0 the section's
        # list (StageListsByStep), the entry's stream records their channels (the last start on a channel wins), the channels run 7 down to 0
        m = self.m = disc.Memory()
        v = video.Video(m, 0)
        m.start()
        m.stage(sid, c)
        sec = sections.Sections(m)
        m.on_call = None
        for ch in sorted(chans, reverse=True):
            video.run_numbered(v, m, chans[ch])
        self.vram0 = v.vram
        try:
            self.colours = palettes.Palettes(m).played(sec.start_script(step, c))
        except Exception:
            self.colours = [None] * 512
        self.copies = {n: ov.copies[n] for n in sorted(ov.copies) if V.copy_source_ok(ov.copies[n], self.vram0)}
        self.runs = {}
        self._frames = {}
        for n in vnums:
            v = video.Video(self.m, 0)
            self.m.on_call = None
            v.vram = list(self.vram0)
            try:
                v.run_list(ov.vptr[n])
            except ValueError:
                continue
            self.runs[n] = v

    def copy_frames(self, n):
        """The copy list n run once, command by command: [("H", n) | ("R",) | ("E",) | ("C", tiles touched, map cells touched, video memory after)]."""
        if n in self._frames:
            return self._frames[n]
        W = list(self.vram0)
        out = self._frames[n] = []
        for cmd in self.copies[n]:
            if cmd[0] == "H":
                out.append(("H", cmd[1]))
            elif cmd[0] == "RST":
                out.append(("R",))
            elif cmd[0] == "END":
                out.append(("E",))
            else:
                _, src, dst, k = cmd
                touched = set()
                for i in range(k):
                    d = (dst + i) & 0x7FFF
                    W[d] = W[(src + i) & 0x7FFF]
                    touched.add(d)
                out.append(("C", {a >> 4 for a in touched if a >= PATTERN}, {a for a in touched if a < MAP_END}, list(W)))
        return out

    def vlist_writes(self, n, bgwords, spr):
        """VRAM list n: (tiles whose pattern words it changed, map cells it wrote), its sprite entries left out (as vlist_build.make_vlist_program)."""
        v = self.runs[n]
        changed, mapw = set(), set()
        for _first, _n, wrote in v.entries:
            hi = [a for a in wrote if a >= PATTERN]
            if any(a in spr and a not in bgwords for a in hi):
                continue
            for a in wrote:
                if a >= PATTERN and v.vram[a] != self.vram0[a]:
                    changed.add(a >> 4)
                elif a < MAP_END:
                    mapw.add(a)
        return changed, mapw



# ---------------------------------------------------------------------------------------------------------------------------------------------
# the game's own map writes (sites): words the objects' code puts into the map at run time, made SNES words per room at build time

# table ids (snes/engine/bg_map.inc SITE_*): the image's word offsets are indexed by them
SITE_BLOCK, SITE_COLDN_P, SITE_COLDN_D, SITE_COLUP_P, SITE_COLUP_D, SITE_COLDNB_P, SITE_COLDNB_D, SITE_COLUPB_P, SITE_COLUPB_D, SITE_COLTILE, SITE_HIT, SITE_SOUND, SITE_SWING = range(13)
NSITE = 13


def _rb(m, bank, addr, n):
    o = addr & 0x1FFF
    return bytes(m.bank[bank][o:o + n])


_SITE_REF = {}


def _ref(sid):
    """The memory of a stage whose bytes the site routines' @disc lines name (the stage number there is the disc's own: 14 = $0E, 23 = the second route's stage 6)."""
    if sid not in _SITE_REF:
        m = disc.Memory()
        m.start()
        m.stage(sid, 0)
        _SITE_REF[sid] = m
    return _SITE_REF[sid]


# (ref stage, bank, address, length) of the data each site's routine reads; a stage has the site when its memory holds the same bytes
_SITE_BYTES = {
    "block":  [(8, 0x6C, 0x938F, 22)],                          # BlockTileAddresses0D53 (bg_map_site.s BlockDrawTiles0D53: the words $01CF and $017E at each cell)
    "column": [(9, 0x74, 0xD5C8, 46), (9, 0x74, 0xD624, 71), (9, 0x74, 0xD5F6, 46), (9, 0x74, 0xD66C, 77),
               (9, 0x74, 0xD7FD, 40), (9, 0x74, 0xD84D, 81), (9, 0x74, 0xD825, 40), (9, 0x74, 0xD89F, 87)],   # Column{Down,Up}{,B}0ECBCells + Data (calls_b45.s)
    "coltile": [(14, 0x71, 0xCDC5, 32)],                        # DrawColumnWhenReady161EFirst/Rows/Tiles (calls_b41.s)
    "hit":    [(14, 0x71, 0xD02C, 14)],                         # HitCountdownTileAddresses
    "sound":  [(23, 0x70, 0xB8A2, 48)],                         # the object of enemies_l8_st18.s (SoundAndTileWriteAtFrame24Vdc writes $518F twice)
    "swing":  [(4, 0x71, 0xD845, 32)],                          # SwingSlotChain07DFTiles
}


def site_spec(m):
    """{table id: ("w", [PC Engine word | None terminator]) or ("p", [pair index])} of the sites the stage memory m holds (None: the stage has no such site)."""
    has = {k: all(_rb(m, b, a, n) == _rb(_ref(s), b, a, n) for s, b, a, n in v) for k, v in _SITE_BYTES.items()}
    out = {}
    if has["block"]:
        out[SITE_BLOCK] = ("w", [0x01CF, 0x017E])
    if has["column"]:
        for pid, did, pa, dc, da, dn in ((SITE_COLDN_P, SITE_COLDN_D, 0xD5C8, 23, 0xD624, 71), (SITE_COLUP_P, SITE_COLUP_D, 0xD5F6, 23, 0xD66C, 77),
                                         (SITE_COLDNB_P, SITE_COLDNB_D, 0xD7FD, 20, 0xD84D, 81), (SITE_COLUPB_P, SITE_COLUPB_D, 0xD825, 20, 0xD89F, 87)):
            ptrs = _rb(m, 0x74, pa, 2 * dc)
            data = _rb(m, 0x74, da, dn)
            words, at, ptr = [], {}, []
            for i in range(dc):
                off = (ptrs[2 * i] | ptrs[2 * i + 1] << 8) - da
                if off not in at:
                    at[off] = len(words)
                    j = off
                    while data[j] != 0xFF:                      # DrawColumnCell0ECB: words until a low byte $FF
                        words.append(data[j] | data[j + 1] << 8)
                        j += 2
                    words.append(None)
                ptr.append(at[off])
            out[pid] = ("p", ptr)
            out[did] = ("w", words)
    if has["coltile"]:
        out[SITE_COLTILE] = ("w", [0xB100 | b for b in _rb(m, 0x71, 0xCDC5 + 12, 20)])
    if has["hit"]:
        out[SITE_HIT] = ("w", [0x0111])
    if has["sound"]:
        out[SITE_SOUND] = ("w", [0x518F])
    if has["swing"]:
        out[SITE_SWING] = ("w", [0x7300 | b for b in _rb(m, 0x71, 0xD845, 32)])
    return out


def site_image(spec, snes, stats):
    """The room's site image (bg_map_site.s): word NT, NT x word offset of the table (0 none), then the tables: word count, count words.
    A "w" table holds (SNES word, original word) per word; a "p" table the pair indices."""
    nt = NSITE
    tabs = {}
    for tid, (kind, vals) in spec.items():
        words = []
        for v in vals:
            if kind == "p":
                words.append(v)
            elif v is None:
                words += [0xFFFF, 0xFFFF]
            else:
                s = snes.get(v)
                if s is None:
                    stats["site_word_without_slot"] += 1
                    s = 0
                words += [s, v]
        tabs[tid] = words
    head = 2 + 2 * nt
    offs, body = [], []
    at = head
    for tid in range(nt):
        if tid in tabs:
            offs.append(at)
            body.append([len(tabs[tid])] + tabs[tid])
            at += 2 * (1 + len(tabs[tid]))
        else:
            offs.append(0)
    words = [nt] + offs + [w for t in body for w in t]
    return struct.pack(f"<{len(words)}H", *words)


class StageLists:
    """Every list of the stage overlay that a section can run: what they write, read once (scan) and used per room (programs)."""

    def __init__(self, st):
        sid, c = st.sid, st.c
        m0 = disc.Memory()
        m0.start()
        m0.stage(sid, c)
        self.ov = ov = V.Overlay(f"{sid:02X}", m0)
        sec = sections.Sections(m0)
        starts = {sec.start_list(s) for s in sec.maps()}
        seqrefs = {x for d in ov.seqs.values() for x in d[1::2][:-1]} | set(ov.seqs)
        shared = ov.second_at == ov.copy_at
        # as vlist_build.build: a section's own start list made the room's start state; a channel runs it again only where a sequence names it
        self.vnums = sorted(n for n in ov.vptr if not (n >= 0x80 and shared and (n - 0x80) in ov.copies) and (n not in starts or n in seqrefs))
        self.spr, _cells = kinds.sprite_words(m0)
        self.smask = V.sprite_mask(m0, ov)
        # the entries' streams (object/stream.s): lists started at a room's entry (handler 2, full walk only) are part of its start state, not of play
        streams = entry_streams(st, m0, sec)
        self.entry_chans, self.entry_copies, stream_v2 = entry_starts(st, m0, sec, streams)
        self.vnums = [n for n in self.vnums if n not in stream_v2 or n in seqrefs]
        # list $6C is the continue screen's picture: scenepic's (ScenePicList, scenepic_core.s: outside the scene profile the only list it draws); the continue
        # screen replaces the room, and the room is loaded again after it (BgRoomValid cleared): no room carries it
        self.vnums = [n for n in self.vnums if n != CONTINUE_LIST]
        # which entries' objects start which lists in play, and which they start inside a room's set-up (ObjectOwners)
        self.owners = ObjectOwners(st, m0, sec, streams, seqrefs)
        self.steps = {}                                         # state key -> StepLists
        self.state_of = {}                                      # (step, entry) -> state key
        key_entries, key_chans = collections.defaultdict(set), {}
        for r in st.rooms:
            step, e = r[0], r[1]
            chans = {0: sec.start_list(step)}
            chans.update(self.entry_chans.get(e, {}))
            chans.update(self.owners.setup.get(e, {}))
            key = (step, tuple(sorted(chans.items())))
            key_entries[key].add(e)
            key_chans[key] = chans
            self.state_of[(step, e)] = key
        for key, chans in key_chans.items():
            vn = [n for n in self.vnums if self.owners.owns(n, key_entries[key])]
            self.steps[key] = StepLists(sid, c, key[0], ov, vn, chans)
        # map words the lists write (every section): they join the rooms' words, so they get slots and colours
        self.map_words = collections.defaultdict(set)          # state key -> PC Engine words written below $1000
        for step, sl in self.steps.items():
            for n in sl.copies:
                for f in sl.copy_frames(n):
                    if f[0] == "C":
                        self.map_words[step] |= {f[3][a] for a in f[2] if f[3][a] is not None}
            for n, v in sl.runs.items():
                for _first, _n, wrote in v.entries:
                    self.map_words[step] |= {v.vram[a] for a in wrote if a < MAP_END and v.vram[a] is not None}
        # the words the stage's objects write to the map themselves (the sites): every room of the stage may need them
        self.site_spec = site_spec(m0)
        self.site_words = {v for _k, vals in self.site_spec.values() for v in vals if v is not None and _k == "w"}
        for step in self.steps:
            self.map_words[step] |= self.site_words
        # background tiles: the tiles of the stage's rooms' words, the soft words', the list map words'
        bgt = {w & 0xFFF for words in st.pce.values() for w in words} | {w & 0xFFF for w in st.soft}
        bgt |= {w & 0xFFF for ws in self.map_words.values() for w in ws}
        self.bgt = bgt
        self.bgwords = {t * 16 + i for t in bgt for i in range(16)}
        # the background tiles a list rewrites, and every colour index their written patterns draw (with the start pattern's)
        self.listed = collections.defaultdict(set)              # tile -> indices drawn in any state
        for step, sl in self.steps.items():
            for n in sl.copies:
                for f in sl.copy_frames(n):
                    if f[0] == "C":
                        for t in f[1] & bgt:
                            self.listed[t] |= set(_idx(f[3], sl.vram0, t))
            for n in sl.runs:
                changed, _mapw = sl.vlist_writes(n, self.bgwords, self.spr)
                for t in changed & bgt:
                    self.listed[t] |= set(_idx(sl.runs[n].vram, sl.vram0, t))
        for t in list(self.listed):
            for sl in self.steps.values():
                self.listed[t] |= set(_idx(sl.vram0, sl.vram0, t))
            self.listed[t].discard(0)


def entry_streams(st, m, sec):
    """Per entry: (axis, scroll, [records]) of the entry's stream (SetUpStageObjects' record: stream pointer, LevelAxis; the stream from the record the
    walk back (StreamWalkBack: bit 7 of the position's high byte marks the first) finds to the end mark). A record: (position, handler, bytes 3..9)."""
    code = bytes(m.bank[0x6B])
    a, b = writers.SETUP.search(code), writers.BANK_OFFSET.search(code)
    if not a or not b:
        raise ValueError(f"lists: stage {st.sid:02X}: no SetUpStageObjects in bank $6B")
    rec_at = a.group(1)[0] | a.group(1)[1] << 8
    off_at = b.group(1)[0] | b.group(1)[1] << 8
    off = m.bank[0x70][off_at & 0x1FFF]
    banks = (0x68 + off, 0x69 + off)

    def byte(x):
        if 0x8000 <= x < 0xA000:
            return m.bank[0x6B][x & 0x1FFF]
        if 0xA000 <= x < 0xE000:
            return m.bank[banks[(x - 0xA000) >> 13]][x & 0x1FFF]
        raise ValueError(f"a stream reads ${x:04X}")
    out = {}
    for e in range(writers.entry_count(sec)):
        q = rec_at + 4 * e
        ptr = byte(q) | byte(q + 1) << 8
        axis = byte(q + 2)
        if not 0xA000 <= ptr < 0xE000:
            continue
        rec = __import__("room").record(sec, e)
        scroll = rec[1] * 256 + rec[3] if axis == 1 else rec[0] * 256 + rec[2]
        k = ptr
        while not byte(k - 9) & 0x80:
            k -= 10
        recs = []
        while byte(k) & byte(k + 1) != 0xFF:
            recs.append((byte(k) | (byte(k + 1) & 0x7F) << 8, byte(k + 2), tuple(byte(k + i) for i in range(3, 10))))
            k += 10
        out[e] = (axis, scroll, recs)
    return out


def entry_starts(st, m, sec, streams=None):
    """Per entry: {channel: list} the full walk starts (handler 2: StreamStartListKind2, only with LevelFullWalk up), [copy lists] its stream starts (handler 3,
    any walk); and every list a handler 2 record names. The full walk (StreamFullWalk): from the scroll on the level's axis a forward walk of $141 positions
    and a backward walk of $41 (a record runs when its position equals the walk's): records at scroll - $40 .. scroll + $140."""
    chans, copies, v2 = {}, {}, set()
    for e, (axis, scroll, recs) in (streams or entry_streams(st, m, sec)).items():
        ch, cp = {}, []
        for pos, h, a in recs:
            if h == 2:
                v2.add(a[0])
                if scroll - 0x40 <= pos <= scroll + 0x140:
                    ch[a[1]] = a[0]
            elif h == 3:
                cp.append(a[0])
        chans[e], copies[e] = ch, cp
    return chans, copies, v2


# ---------------------------------------------------------------------------------------------------------------------------------------------
# which rooms can start a VRAM list: the starts made by object code, read from the stage's own code (HuC6280, tools/rondo/huc.py)
#
# Every list a stage starts in play is started through one of the kernel's vectors (VecStartListChannel0Kind2 $400C, VecStartListChannelKind2 $400F; the
# kind-3 vector $403C starts copy lists, handled apart): asm/rondo/system/channels.s is the only writer of ListChannelList/Kind, and no object code calls
# VramListRun or VramListFromIndex (grep of asm/rondo/object, system). So the call sites are the whole set of starters. Their code lives in bank $6A (the
# stream's handlers: the entries' start state), $6B (the stage: its start, the doors and gates, the opening sequence), $6D/$6E (the player), $70/$71 (the
# objects: RunObjects' kind table, DispatchByKind, one handler per kind; the kind byte is doubled by ASL, so kinds above $80 take the handler of kind - $80).
# A site's list is read by running the instructions before it on sets of values (`value_set`): an immediate, a door's OBJ_START_ARG (the record's byte 7)
# through AND/LSR/ORA, ... A value the code takes from memory the build cannot bound is `None`.
# Rooms: SetUpStageObjects clears the objects (ClearEnemySlots) and the entry's stream spawns them (handlers 0 and 5: the record's byte 6 is the kind,
# byte 7 OBJ_START_ARG); an object spawns others (StartObjectAtPlace, a store to OBJ_KIND). So a kind can exist in the entries whose stream names it, or a
# kind that something present spawns; its lists are started in those entries only (the entry's rooms: every step).
# Lists below $80 are never pruned: none of them rewrites a stage's background tile in play (measured), they are the HUD's, the player's and the sequence's.

PRUNE_FROM = 0x80
OBJ_KIND = 0x2750
OBJ_START_ARG = 0x3040
WINDOW = {0x8000: 0x6B, 0xA000: 0x70, 0xC000: 0x71}                # what an object's code sees at $8000, $A000, $C000 (RunObjects, the kind table)
SITE_BANKS = {0x6B: 0x8000, 0x6D: 0xA000, 0x6E: 0xC000, 0x70: 0xA000, 0x71: 0xC000}
VEC_START = {0x400C: "K2", 0x400F: "K2", 0x403C: "K3", 0x409F: "SPAWN"}
KIND_TABLE = re.compile(rb"\xb9(..)\x85\x00\xb9..\x85\x01\x6c\x00\x20", re.S)       # DispatchByKind: lda TABLE,y / sta zTemp00 / lda TABLE+1,y / sta zTemp01 / jmp (zTemp00)
DOOR = re.compile(rb"\xad\x43\x27\x49\x01\x2d..\xf0", re.S)                          # StageDoorTouched: lda StageDoorHeld / eor #1 / and PlayerDoorReady / beq
GATE = re.compile(rb"\xde..\xd0.\xfe..\xbd..\xc9\x04", re.S)                          # StageGateRise: dec OBJ_GATE_WAIT,x / bne / inc OBJ_GATE_STEP,x / lda / cmp #4
SETUP_START_SITES = {0x0A: (0x71, 0x1660, 0x06, 0x88)}              # stage: (bank, site offset, channel, list): ChannelScriptThenClear101F starts list $88 on channel 6 when
                                                                    # zGameSubMode is 0 (calls_b15.s:262-269): its first frame, run inside SetUpStageObjects at a stage's start


def _alu(name, v, k, c):
    if name == "and":
        return v & k
    if name == "ora":
        return v | k
    if name == "eor":
        return v ^ k
    if name == "adc":
        return (v + k + c) & 0xFF
    return (v - k - (1 - c)) & 0xFF                                      # sbc


KEEPS_REGISTERS = {0x405D, 0x4054}                                       # ClearObjectInY, ClearObject: "A, X, Y and flags kept" (lifecycle.s)
ENV_COMMON = {0x3510: {0, 1, 2, 3},
              0x93: set(range(9))}                                       # zField93, the subweapon: 0 to 8 (the pickups' table $A650 names 0, 2 to 8)                                      # OBJ_GATE_STEP: the step of a gate's opening, 0 to 3 (ram.inc)


def value_set(ins, env, mem, site, field=None):
    """The values A can hold at the call at address `site` after the straight run of instructions `ins` ([(address, (length, name, mode, operands, target))],
    ending at the call): a frozenset, or None where the code takes the value from memory this cannot bound. `env`: {address: set of values} for memory the
    caller knows (OBJ_START_ARG); `mem(address)`: a byte of the code's windows (its tables); `field(address)`: the values every writer of an object RAM field
    ($2700-$3AFF) can store (ObjectOwners.field_values), or None. Registers A, X, Y and the carry are sets. A branch in the run is
    taken to have fallen through (its condition false) when it jumps beyond the call, so the run is the only path that reaches the call from it; a branch that
    lands inside the run merges paths: no refinement."""
    known = dict(ENV_COMMON)
    known.update(env)
    R = {"A": None, "X": set(range(0x10, 0x58)), "Y": None}           # an object's code runs with X its own slot, $10 to $57 (RunObjects)
    stack = []
    C, flag = {0, 1}, None
    zp = {}                                                            # zero page the run stored to: the code itself relies on the kernel calls between keeping it


    def idx_values(base, reg):
        iv = R[reg]
        if iv is None or len(iv) > 128:
            return None
        out = set()
        for i in iv:
            b = mem(base + i)
            if b is None:
                return None
            out.add(b)
        return out

    def operand(mode, ops):
        if mode == "imm":
            return {ops[0]}
        if mode == "zp" and ops[0] in zp:
            return None if zp[ops[0]] is None else set(zp[ops[0]])
        if mode in ("abs", "zp") and ops[0] in known:
            return set(known[ops[0]])
        if mode in ("abx", "aby"):
            if ops[0] in known:
                return set(known[ops[0]])
            if ops[0] >= 0x8000:
                return idx_values(ops[0], "X" if mode == "abx" else "Y")           # a table in the code's windows
            if field is not None and 0x2700 <= ops[0] < 0x3B00:
                fv = field(ops[0])                                                   # an object field: what its writers store
                return None if fv is None else set(fv)
        return None
    for _, (_n, name, mode, ops, t) in ins:
        if name == "lda":
            R["A"] = operand(mode, ops)
            flag = ("A",)
        elif name in ("ldx", "ldy"):
            R[name[2].upper()] = operand(mode, ops) if mode in ("imm", "abx", "abs", "zp") else None
        elif name in ("tax", "tay"):
            R[name[2].upper()] = None if R["A"] is None else set(R["A"])
            flag = None
        elif name in ("txa", "tya"):
            R["A"] = None if R[name[1].upper()] is None else set(R[name[1].upper()])
            flag = ("A",)
        elif name in ("and", "ora", "eor"):
            o = operand(mode, ops)
            a_in = R["A"] if R["A"] is not None else set(range(256))      # an unknown byte: every value, then the mask bounds it
            R["A"] = {_alu(name, v, k, 0) for v in a_in for k in o} if o is not None else None
            if R["A"] is not None and len(R["A"]) == 256:
                R["A"] = None
            flag = ("A",)
        elif name in ("adc", "sbc"):
            o = operand(mode, ops)
            R["A"] = {_alu(name, v, k, c) for v in R["A"] for k in o for c in C} if R["A"] is not None and o is not None else None
            C, flag = {0, 1}, ("A",)
        elif name == "clc":
            C = {0}
        elif name == "sec":
            C = {1}
        elif name in ("lsr", "asl") and mode == "acc":
            a_in = R["A"] if R["A"] is not None else set(range(256))
            R["A"] = {(v >> 1) if name == "lsr" else (v << 1) & 0xFF for v in a_in}
            if len(R["A"]) == 256:
                R["A"] = None
            C, flag = {0, 1}, ("A",)
        elif name in ("inc", "dec") and mode == "acc":
            if R["A"] is not None:
                R["A"] = {(v + (1 if name == "inc" else -1)) & 0xFF for v in R["A"]}
            flag = ("A",)
        elif name in ("inx", "dex", "iny", "dey"):
            r = "X" if name[2] == "x" else "Y"
            if R[r] is not None:
                R[r] = {(v + (1 if name[0] == "i" else -1)) & 0xFF for v in R[r]}
        elif name == "cmp":
            flag = ("cmp", ops[0]) if mode == "imm" else None
        elif name in ("beq", "bne"):
            if t is not None and t >= site + 3 and R["A"] is not None and flag is not None:
                k = 0 if flag[0] == "A" else flag[1]
                R["A"] = (R["A"] - {k}) if name == "beq" else (R["A"] & {k})
            flag = None
        elif name in ("jsr", "bsr") and t in KEEPS_REGISTERS:
            pass
        elif name == "sxy":
            R["X"], R["Y"] = R["Y"], R["X"]
        elif name == "pha":
            stack.append(None if R["A"] is None else set(R["A"]))
        elif name == "pla":
            R["A"] = stack.pop() if stack else None
            flag = ("A",)
        elif name in ("ror", "rol", "say", "sax", "cla", "jsr", "bsr"):
            R["A"] = None
            if name in ("jsr", "bsr", "say", "sax"):
                R["X"], R["Y"] = None, None
        elif name in ("phx", "phy"):
            stack.append(R[name[2].upper()])
        elif name in ("plx", "ply"):
            R[name[2].upper()] = stack.pop() if stack else None
        elif name == "sta" and mode == "zp":
            zp[ops[0]] = None if R["A"] is None else set(R["A"])
        elif name == "stz" and mode == "zp":
            zp[ops[0]] = {0}
        elif name not in ("sta", "stx", "sty", "stz", "php", "cpx", "cpy", "bit", "nop", "clv", "cli", "sei", "cld", "sed"):
            flag = None
    return None if R["A"] is None else frozenset(R["A"])


class StageCode:
    """The stage's object code as the object loop sees it: bank $6B at $8000, $70 at $A000, $71 at $C000."""

    def __init__(self, m):
        self.m = m

    def b(self, a):
        w = a & 0xE000
        return self.m.bank[WINDOW[w]][a & 0x1FFF] if w in WINDOW and a < 0xE000 else None

    def dec(self, a):
        if self.b(a) is None:
            return None
        buf = bytes((self.b(a + i) or 0) for i in range(8))
        n, name, mode, ops, t = huc.decode(buf, 0, a)
        return None if name is None else (n, name, mode, ops, t)

    def table(self, t):
        """Words from t on that are the start of decodable code, in the windows."""
        out = []
        for k in range(256):
            if self.b(t + 2 * k + 1) is None:
                break
            w = self.b(t + 2 * k) | self.b(t + 2 * k + 1) << 8
            if not 0x8000 <= w < 0xE000 or self.dec(w) is None:
                break
            out.append(w)
        return out

    def kind_handlers(self):
        bb = bytes(self.m.bank[0x70])
        hit = [x for x in KIND_TABLE.finditer(bb) if 0x300 <= x.start() <= 0x330]
        if len(hit) != 1:
            raise ValueError("lists: the kind dispatch (RunObjects' DispatchByKind) is not at $A313 of bank $70")
        return self.table(hit[0].group(1)[0] | hit[0].group(1)[1] << 8)

    def reach(self, seed):
        """Addresses of the code reachable from `seed` over branches, JSR/JMP and the tables of indirect jumps (the words at the table's address and the
        neighbouring bytes either side: the dispatches index from kind or state 1), in the windows; calls into $8000 are not followed from $A000/$C000
        code (the stage's own routines: their starts are reported in `calls`)."""
        seen, calls, work = set(), set(), [seed]
        while work:
            pc = work.pop()
            while pc not in seen and self.b(pc) is not None:
                d = self.dec(pc)
                if d is None:
                    break
                seen.add(pc)
                n, name, mode, ops, t = d
                if t is not None and 0x8000 <= t < 0xE000:
                    if t < 0xA000 and seed >= 0xA000:
                        calls.add(t)
                    else:
                        work.append(t)
                if name == "jmp" and mode in ("iax", "ind"):
                    base = ops[0] if mode == "iax" else self._table_base(pc)
                    if base is not None:
                        for o in range(-3, 4):
                            for w in self.table(base + o):
                                if w < 0xA000 and seed >= 0xA000:
                                    calls.add(w)
                                else:
                                    work.append(w)
                if name in huc.ENDS:
                    break
                pc += n
        return seen, calls

    def _table_base(self, pc):
        """The table of `lda TABLE,y / sta zTemp00 ... jmp (zTemp00)`: the last LDA abs,x/y within 30 bytes before the jump."""
        for back in range(3, 30):
            a = pc - back
            if self.b(a) in (0xB9, 0xBD) and self.b(a + 2) is not None and (self.b(a + 1) | self.b(a + 2) << 8) >= 0x8000:
                return self.b(a + 1) | self.b(a + 2) << 8
        return None


def site_chain(bb, base, p, valid=None):
    """The instructions before the call at offset p of a bank image, decoded from the earliest start within 64 bytes whose decode lands on p; with `valid` (the
    addresses of decoded code) only starts whose every instruction is one of those."""
    for s in range(max(0, p - 64), p):
        a, ins = s, []
        while a < p:
            d = huc.decode(bb, a, base + a)
            if d[1] is None or (valid is not None and base + a not in valid):
                break
            ins.append((base + a, d))
            a += d[0]
        if a == p and ins:
            return ins
    return []


class ObjectOwners:
    """For one stage and character: which entries can start each list of PRUNE_FROM up (`owner[n]`: a set of entries, or None for every room), and the
    lists an object starts inside a room's set-up (`setup[e]`: {channel: list})."""

    def __init__(self, st, m, sec, streams, seqrefs):
        sid = st.sid
        self.notes = []
        code = StageCode(m)
        handlers = code.kind_handlers()
        self.handlers = handlers
        eff = lambda k: ((k - 1) & 0x7F) + 1                             # the kind byte is doubled in an 8 bit ASL
        # every call site of a start vector, its value set where it has no record
        sites = []                                                       # (bank, offset, address, type, chain)
        for bank, base in SITE_BANKS.items():
            bb = bytes(m.bank[bank])
            for mt in re.finditer(rb"[\x20\x4c]([\x0c\x0f\x3c\x9f])\x40", bb):
                p = mt.start()
                sites.append((bank, p, base + p, VEC_START[0x4000 | mt.group(1)[0]], site_chain(bb, base, p)))
            if bank in (0x70, 0x71):
                for mt in re.finditer(rb"[\x9d\x99]\x50\x27", bb):                # sta OBJ_KIND,x / ,y
                    p = mt.start()
                    sites.append((bank, p, base + p, "SPAWN", site_chain(bb, base, p)))
        b6 = bytes(m.bank[0x6B])
        door = [x.start() + 0x8000 for x in DOOR.finditer(b6)]
        gate = [x.start() + 0x8000 for x in GATE.finditer(b6)]
        if len(door) != 1 or len(gate) != 1:
            raise ValueError(f"lists: stage {sid:02X}: the door or gate routine of bank $6B is not found")
        d0, g0 = door[0], gate[0]
        door_site = lambda a: d0 <= a < d0 + 0x60
        gate_site = lambda a: g0 <= a < g0 + 0xA0
        # per kind: the code it reaches, the sites in it
        door_seen, gate_seen = code.reach(d0)[0], code.reach(g0)[0]
        k_sites, k_spawn = {}, {}
        self.unresolved_spawns = collections.defaultdict(set)
        bb_kind_store = lambda m_, bank_, p_: bytes(m_.bank[bank_][p_:p_ + 3]) in (b"\x9d\x50\x27",)    # sta OBJ_KIND,x: a kind changed in place (the jsr StartObjectAtPlace and sta OBJ_KIND,y spawn into a slot of Y)
        for k, w in enumerate(handlers, 1):
            seen, calls = code.reach(w)
            mine, kids = [], []
            for bank, p, a, typ, chain in sites:
                inside = a in seen if bank in (0x70, 0x71) else (bank == 0x6B and (a in seen or (door_site(a) and d0 in seen | calls) or (gate_site(a) and g0 in seen | calls)))
                if not inside:
                    continue
                valid = seen | door_seen if door_site(a) else seen | gate_seen if gate_site(a) else seen
                chain = site_chain(bytes(m.bank[bank]), SITE_BANKS[bank], p, valid) or chain
                if typ == "K2":
                    mine.append((a, chain, "door" if door_site(a) else "gate" if gate_site(a) else None))
                elif typ == "SPAWN":
                    kids.append((a, chain, self._arg_stores(m, bank, p, chain), bool(bb_kind_store(m, bank, p))))
            k_sites[k], k_spawn[k] = mine, kids
        self.k_sites, self.k_spawn = k_sites, k_spawn
        # kinds present per entry: the stream's spawn records (handlers 0 and 5), closed under the spawns of the kinds present. Per kind: the args it can hold
        # (None: not bounded) and the raw kind bytes it can hold (OBJ_KIND keeps the raw byte; the dispatch uses kind - 1 doubled in 8 bits).
        n_kinds = len(handlers)
        present = {}
        in_stream = {eff(a[3]) for _, (_ax, _sc, recs) in streams.items() for pos, h, a in recs if h in (0, 5)}
        lk = {k for k, ss in k_sites.items() if ss}
        self.field_cache = {}
        self.field_code = code
        self.field_mem = m
        field = self.field_values
        wild = set()                                                     # entries whose objects can start a list the build cannot bound
        for e, (axis, scroll, recs) in streams.items():
            pk = {}                                                      # kind -> [args or None, raw kinds]

            def add(c, args, raws):
                """Merge an object kind into the entry's set; True when something grew."""
                if c not in pk:
                    pk[c] = [None if args is None else set(args), set(raws)]
                    return True
                cur = pk[c]
                grew = not raws <= cur[1]
                cur[1] |= raws
                if cur[0] is not None:
                    if args is None:
                        cur[0], grew = None, True
                    elif not set(args) <= cur[0]:
                        cur[0] |= set(args)
                        grew = True
                return grew
            work = []
            for pos, h, a in recs:
                if h in (0, 5) and eff(a[3]) <= n_kinds:
                    if add(eff(a[3]), {a[4]}, {a[3]}):
                        work.append(eff(a[3]))
            # a kind that starts lists and no stream names is spawned by code only: not placed; present in every entry, args and raw kind unbounded
            for k in lk:
                if k not in in_stream and add(k, None, {k, k + 0x80} & set(range(1, 256))):
                    work.append(k)
            while work:
                k = work.pop()
                args, raws = pk[k]
                for a, chain, stores, inplace in k_spawn.get(k, ()):
                    env = {OBJ_KIND: raws}
                    if args is not None:
                        env[OBJ_START_ARG] = args
                    v = value_set(chain, env, code.b, a, field)
                    if v is None:
                        # the kind it starts is not bounded: any kind may exist here, so every list is charged to this entry
                        self.unresolved_spawns[k].add(a)
                        wild.add(e)
                        continue
                    # the child's arg: ClearObject (every slot a spawn takes is empty, so cleared) leaves OBJ_START_ARG 0; a store after the spawn sets it; a kind
                    # changed in place keeps the object's own arg
                    cs = {0}
                    if inplace:
                        cs = None if args is None else cs | set(args)
                    for sc in stores:
                        if cs is None:
                            break
                        sv = value_set(sc, env, code.b, a, field)
                        cs = None if sv is None else cs | set(sv)
                    for x in v:
                        c = eff(x)
                        if x and c <= n_kinds and add(c, cs, {x}):
                            work.append(c)
            present[e] = pk
        self.present = present
        # the lists each entry's objects can start
        owned = collections.defaultdict(set)
        for e, pk in present.items():
            for k, (args, raws) in pk.items():
                for a, chain, what in k_sites.get(k, ()):
                    env = {OBJ_KIND: raws}
                    if args is not None:
                        env[OBJ_START_ARG] = args
                    if what == "door" and args is not None:
                        # A door sets zField8C = (arg & 15) + 1 (StageDoorTouched). StageClearedWalkOut (stage_flow_c.s:380-415): from $0F up it changes the section
                        # (zField83 from zField8C), $0B and $0C start list $66 and go on to the next section; every other value ends the mode (zModeDone): the
                        # stage is left by route and the next stage loads itself. Only the last has no room after the door, so no carry-over is modelled; assert it.
                        for g in args:
                            if g & 0xF0 not in (0, 0xF0) and ((g & 15) + 1 in (0x0B, 0x0C) or (g & 15) + 1 >= 0x0F):
                                raise ValueError(f"lists: stage {sid:02X} entry {e:02X}: a door with list ${(g >> 4) | 0x80:02X} goes on to another room (arg ${g:02X}): its VRAM must be carried over")
                    v = value_set(chain, env, code.b, a, field)
                    if v is None:
                        wild.add(e)
                        self.notes.append(f"entry {e:02X} kind {k}: site ${a:04X} {what or 'unbounded'}")
                    else:
                        for n in v:
                            if n >= PRUNE_FROM:
                                owned[n].add(e)
        # the other starters (the stage's, the player's): every room
        general = set()
        self.general_unbounded = []
        for bank, p, a, typ, chain in sites:
            if typ != "K2" or bank in (0x70, 0x71) or (bank == 0x6B and (door_site(a) or gate_site(a))):
                continue
            v = value_set(chain, {}, code.b, a)
            if v is None:
                v = self._logic_start(m, sec, bank, p, a, chain)
            if v is None:
                self.general_unbounded.append((bank, a))
            else:
                general |= {n for n in v if n >= PRUNE_FROM}
        self.general = general
        self.no_prune = bool(self.general_unbounded)
        if self.no_prune:
            self.notes.append("starts the build cannot bound (no list pruned): " + ", ".join(f"{b:02X}:{a:04X}" for b, a in self.general_unbounded))
        self.owner = {}
        for n in range(PRUNE_FROM, 0x100):
            if n in general or n in seqrefs or sid == 0x0C or self.no_prune:
                self.owner[n] = None
            else:
                self.owner[n] = set(owned.get(n, set())) | wild
        # a list an object starts inside a room's set-up: its first frame runs inside SetUpStageObjects after the stream's walk
        self.setup = {}
        if sid in SETUP_START_SITES:
            bank, off, ch, lst = SETUP_START_SITES[sid]
            site = next((x for x in sites if x[0] == bank and x[1] == off), None)
            if site is None or value_set(site[4], {}, code.b, site[2]) != frozenset({lst}):
                raise ValueError(f"lists: stage {sid:02X}: the set-up start site ${bank:02X}:{off:04X} does not start list ${lst:02X}")
            kinds_here = {k for k, ss in k_sites.items() if any(a == site[2] for a, _, _ in ss)}
            for e, (axis, scroll, recs) in streams.items():
                for pos, h, a in recs:
                    if h in (0, 5) and eff(a[3]) in kinds_here and scroll - 0x40 <= pos <= scroll + 0x140:
                        self.setup.setdefault(e, {})[ch] = lst

    def _arg_stores(self, m, bank, p, chain):
        """The runs of instructions from a spawn site to each `sta OBJ_START_ARG,x/y` after it (straight on, up to 40 instructions or the routine's end): what the
        spawning routine stores into the child's OBJ_START_ARG. Each run is the site's own chain, the site, and the instructions before that store."""
        bb, base = bytes(m.bank[bank]), SITE_BANKS[bank]
        out, run = [], list(chain)
        a = p
        for _ in range(41):
            d = huc.decode(bb, a, base + a)
            if d[1] is None:
                break
            if d[1] == "sta" and d[2] in ("abx", "aby") and d[3][0] == OBJ_START_ARG:
                out.append(list(run))
            run.append((base + a, d))
            a += d[0]
            if d[1] in ("rts", "rti", "jmp", "bra", "brk"):
                break
        return out

    def field_values(self, addr):
        """Every value the stage's code can leave in the object field at `addr` (any slot): 0 (ClearObject, every slot a spawn takes) and what each writer stores.
        Writers are the instructions of banks $68-$6B, $6D, $6E, $70, $71 with that operand: STA (the value read as at a start site), STZ (0), INC/DEC/shifts/
        TSB/TRB (not bounded: None). The record loaders (LoadObjectRecord) write fixed fields none of which is read this way here; block moves and indirect
        stores are not traced. Cached; a field that depends on itself is not bounded."""
        if addr in self.field_cache:
            return self.field_cache[addr]
        self.field_cache[addr] = None
        lo, hi = addr & 0xFF, addr >> 8
        vals, bounded = {0}, True
        m = self.field_mem
        for bank, base in {**SITE_BANKS, 0x69: 0x4000, 0x6A: 0x6000}.items():
            bb = bytes(m.bank[bank])
            for mt in re.finditer(re.escape(bytes([lo, hi])), bb):
                p = mt.start() - 1
                if p < 0:
                    continue
                op = bb[p]
                if op in (0x9D, 0x99):                               # sta abs,x / abs,y (an unindexed access is slot 0, the player's)
                    ch = site_chain(bb, base, p)
                    v = value_set(ch, {}, self.field_code.b, base + p, self.field_values)
                    if v is None:
                        bounded = False
                    else:
                        vals |= set(v)
                elif op == 0x9E:                                     # stz abs,x
                    pass
                elif op in (0xFE, 0xDE, 0x1E, 0x5E, 0x3E, 0x7E):     # inc dec asl lsr rol ror abs,x
                    bounded = False
        self.field_cache[addr] = frozenset(vals) if bounded else None
        return self.field_cache[addr]

    def _logic_start(self, m, sec, bank, p, a, chain):
        """The lists of a start in the stage's or the player's code that takes its list from a table or a sum: a frozenset (possibly empty), or None.
        - bank $6B, StartStageLists (lda LIST,x with LIST = the section table): the section's own start lists, the room's start state (empty here).
        - bank $6B, StepStageSequence (stage_sequence.s:47-57): `lda TABLE,x / beq / bmi / ldx #2 / jmp` the table's 13 values (a negative one takes the second arm), and `lda #$64 / clc /
          adc flag` with the flag 0 or 1 (it is toggled by EOR #1): $64 and $65. The opening sequence's status-bar lists; the table is read.
        - banks $6D, $6E (the player: RichterAnimationSound, MariaAnimationSound, the item crash and hit lists by the subweapon): the lists of the character's
          own table, all below $80 (writers.py: 'the player's item, crash, hit and invincibility scripts, all list numbers below $80'); not read further."""
        if bank in (0x6D, 0x6E):
            self.notes.append(f"player start {bank:02X}:{a:04X}: list below $80 (assumed, writers.py)")
            return frozenset()
        b6 = bytes(m.bank[0x6B])
        last = next((d for _, d in reversed(chain) if d[1] == "lda"), None)
        if bank == 0x6B and last is not None and last[2] == "abx" and last[3][0] == sec.lists_at:
            return frozenset()
        seq_a = re.search(rb"\xbd(..)\xf0.\x30.\xa2\x02\x4c\x0f\x40", b6[max(0, p - 14):p + 3], re.S)
        if bank == 0x6B and seq_a:
            t = seq_a.group(1)[0] | seq_a.group(1)[1] << 8
            return frozenset(v for v in b6[(t & 0x1FFF):(t & 0x1FFF) + 13] if 0 < v < PRUNE_FROM)       # a negative value takes the `$64 + flag` path
        if bank == 0x6B and re.search(rb"\xa9\x64\x18\x6d..\xa2\x02\x4c\x0f\x40", b6[max(0, p - 12):p + 3], re.S):
            return frozenset({0x64, 0x65})
        return None

    def owns(self, n, entries):
        o = self.owner.get(n)
        return True if o is None else bool(o & set(entries))


def _pattern(after, before, t):
    out = []
    for k in range(16):
        x = after[t * 16 + k]
        if x is None:
            x = before[t * 16 + k]
        out.append(x or 0)
    return out


def _idx(after, before, t):
    import rooms as R
    return R.idx_of(_pattern(after, before, t))


def scan(st):
    return StageLists(st)


# ---------------------------------------------------------------------------------------------------------------------------------------------
# one room's programs

def _loads(st, b, after, before, tiles):
    """[(VRAM word, 64 bytes)] for the room's words of every tile in `tiles` (each such word has its own slot: rooms.py `listed`)."""
    import rooms as R
    out = {}
    for t in sorted(tiles):
        ws = b["by_tile"].get(t)
        if not ws:
            continue
        idx = R.idx_of(_pattern(after, before, t))
        for w in ws:
            s = b["snes"][w]
            if s & 0xC000 or s & 0x3FF < 1:
                raise ValueError(f"lists: stage {st.sid:02X} word {w:04X}: a listed tile without a slot of its own")
            out[(s & 0x3FF) * (TILE // 2)] = R.tile8(R.pixels(idx, w >> 12, st.cg))
    return sorted(out.items())


def _mapn(b, cells, after, stats):
    """MAPN ops: runs of consecutive cells, per cell (SNES word, original word)."""
    ops = []
    for a, ws in V.runs_of(cells, after):
        pairs = []
        for w in ws:
            s = b["snes"].get(w)
            if s is None:
                stats["map_word_without_slot"] += 1
                s = 0
            pairs.append((s, w))
        for k in range(0, len(pairs), 60):
            ops.append(("N", a + k, tuple(pairs[k:k + 60])))
    return ops


def programs(sl, st, b, stats):
    """The room's programs: {("c", n): (ops, loads)} for the copy lists the room's section holds the sources of, {("v", n): ...} for the VRAM lists with a
    background part. ops: ("H", n) ("L", vram, load index) ("R",) ("N", cell, pairs) ("E",)."""
    s = sl.steps.get(sl.state_of.get((b["step"], b["entry"])))
    out = {}
    if sl.site_spec:
        out[("s", 0)] = ([("W", site_image(sl.site_spec, b["snes"], stats))], [])
    if s is None:
        return out
    room_tiles = set(b["by_tile"])
    for n in s.copies:
        ops, loads, seen = [], [], {}
        for f in s.copy_frames(n):
            if f[0] == "H":
                ops.append(("H", f[1]))
            elif f[0] == "R":
                ops.append(("R",))
            elif f[0] == "E":
                ops.append(("E",))
            else:
                _, tiles, cells, W = f
                ops += _mapn(b, cells, W, stats)
                for vaddr, data in _loads(st, b, W, s.vram0, tiles & room_tiles):
                    if data not in seen:
                        seen[data] = len(loads)
                        loads.append(data)
                    ops.append(("L", vaddr, seen[data]))
        out[("c", n)] = (ops, loads)
    roomwords = {t * 16 + i for t in room_tiles for i in range(16)}
    for n in s.runs:
        changed, mapw = s.vlist_writes(n, roomwords, sl.spr)
        v = s.runs[n]
        ops, loads, seen = [], [], {}
        for vaddr, data in _loads(st, b, v.vram, s.vram0, changed & room_tiles):
            if data not in seen:
                seen[data] = len(loads)
                loads.append(data)
            ops.append(("L", vaddr, seen[data]))
        ops += _mapn(b, mapw, v.vram, stats)
        if not ops:
            continue
        ops.append(("E",))
        out[("v", n)] = (ops, loads)
    return out


# ---------------------------------------------------------------------------------------------------------------------------------------------
# packing: program units LsDNNN (FIXED), tile units LsTNNN (PAGED)

def op_size(o):
    if o[0] == "W":
        return 2 + len(o[1])
    return {"H": 2, "L": 8, "R": 1, "E": 1}.get(o[0]) or 4 + 4 * len(o[2])


class Pool:
    """Programs in units LsDNNN (FIXED, at most UNIT bytes, first fit); the tiles they load in units LsTNNN (PAGED, 32 KB, each 64-byte tile once in the whole pool):
    a LOAD names its tile by (unit, offset), so one program's tiles may lie in several units."""

    def __init__(self):
        self.units = []                 # program units: dict(data, desc)
        self.tunits = [bytearray()]     # tile units
        self.tile_at = {}               # 64 bytes -> (tile unit, offset)

    def tile(self, data):
        if data not in self.tile_at:
            if len(self.tunits[-1]) + TILE > TUNIT:
                self.tunits.append(bytearray())
            self.tile_at[data] = (len(self.tunits) - 1, len(self.tunits[-1]))
            self.tunits[-1] += data
        return self.tile_at[data]

    def place(self, prog):
        ops, loads = prog
        total = sum(op_size(o) for o in ops)
        if total > UNIT:
            raise ValueError(f"lists: one program is {total} bytes, more than a unit")
        desc = (tuple(ops), tuple(loads))
        for ui, u in enumerate(self.units):
            if desc in u["desc"]:
                return ui, u["desc"][desc]
        for ui, u in enumerate(self.units):
            if len(u["data"]) + total <= UNIT:
                break
        else:
            self.units.append(dict(data=bytearray(), desc={}))
            ui = len(self.units) - 1
        u = self.units[ui]
        at = len(u["data"])
        out = bytearray()
        for o in ops:
            k = o[0]
            if k == "H":
                out += bytes((0, o[1]))
            elif k == "L":
                tu, off = self.tile(loads[o[2]])
                out += bytes((1,)) + struct.pack("<HHHB", o[1], off, TILE, tu)
            elif k == "R":
                out += bytes((2,))
            elif k == "N":
                out += bytes((4,)) + struct.pack("<HB", o[1], len(o[2])) + b"".join(struct.pack("<HH", sw, ow) for sw, ow in o[2])
            elif k == "E":
                out += bytes((0x80,))
            elif k == "W":                                      # a site image: word length, the image
                out += struct.pack("<H", len(o[1])) + o[1]
        u["desc"][desc] = at
        u["data"] += out
        return ui, at

    def write(self, out):
        total = 0
        files = [(f"LsD{i:03d}", u["data"]) for i, u in enumerate(self.units)] + [(f"LsT{i:03d}", t) for i, t in enumerate(self.tunits)]
        for name, data in files:
            open(os.path.join(out, name + ".bin"), "wb").write(bytes(data))
            open(os.path.join(out, name + ".inc"), "w").write(f".export {name}\n{name}:\n    .incbin \"{os.path.join(out, name + '.bin')}\"\n")
            total += len(data)
        tab = ["LsTileTab:"] + [f"    .faraddr LsT{i:03d}" for i in range(len(self.tunits))]
        return total, tab


def ref(r):
    return "0" if r is None else f"LsD{r[0]:03d}+{r[1]}"


def room_record(lab, progs, pool):
    """byte ncopy, byte nvram, ncopy x ptr3 (copy list n's program, 0 none), nvram x (byte list number, ptr3), ptr3 the site image (0 none)."""
    copies = {n: p for (k, n), p in progs.items() if k == "c"}
    vls = sorted((n, p) for (k, n), p in progs.items() if k == "v")
    site = progs.get(("s", 0))
    nc = max(copies) + 1 if copies else 0
    lines = [f"{lab}:", f"    .byte {nc}, {len(vls)}"]
    for n in range(nc):
        lines.append(f"    .faraddr {ref(pool.place(copies[n])) if n in copies else '0'}")
    for n, p in vls:
        lines += [f"    .byte {n}", f"    .faraddr {ref(pool.place(p))}"]
    lines.append(f"    .faraddr {ref(pool.place(site)) if site else '0'}      ; the site image (bg_map_site.s): word length, word NT, NT word offsets, the tables")
    return lines
