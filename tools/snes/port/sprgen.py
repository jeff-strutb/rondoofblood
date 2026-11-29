#!/usr/bin/env python3
"""sprgen.py -- stage 0's sprite data in SNES form, made at build time from the layout (PLAN.md 4c; sprlayout.py,
plan4c/tables.py). ncart.py calls build(blob, blob_base, base) and places the result at `base` (SPRDATA).

What the cart reads (sprdata.inc names each table; 24-bit pointers, little-endian):
  SdLists     5 x 88: the object order of each raster stage value ($81B5's lists); SdListPtr 5 x 2: their addresses
              (the C leaves them in zTemp12/$13)
  SdSets      9 x 3: each set's frame table (sets 5, 6: 0, from the state)
  frame table 256 x 3: each frame's record (0: none)
  record      parts (1), the frame description's address (2: the C's zTemp10/11), then per part: dy, dx right,
              dx left (each signed), wide (bit 0), the part's attribute byte (b4: bit 7 priority, low nibble palette,
              bits 4-6 the pattern's: an add carries into bit 7 as on the PC Engine), objects right, objects left,
              then 4 bytes an object: dy, dx (signed, from the part's place), tile (low 8), flags (bit 0 tile bit 8,
              bit 1 32 x 32, bit 2 its cell has no place in the state: not drawn (sets 5, 6), bit 6 flipped across, bit 7 flipped down)
  SdSlotOf    88: each object slot's sprite slot (0-5) or $FF
  SdSlot      6 x 8: base tile (2), VRAM word (2), width in cells (1), rows (1), unused (2)
  SdSlotGfx   per slot set (1, 3, 4, 8: 4 x 3) a table 256 x 5 parts x 4: graphics (3), rows (1); 0: none
  SdHome      512 x 8: each cell's fixed places (up to 4 VRAM words; 0 none): Richter's cells in T2, the streamed
              and edited cells and those shared by both bands in T3-T6
  SdParts     5 x 2: the game frames where the cells' graphics change (parts)
  SdPal       5 x 16: by part, each PC Engine sprite palette's SNES palette ($FF none)
  SdStateG    (LOOP0 + LOOP) x 2: by game frame, the state (index) of sets 5 and 6; SdStatePh LOOP x 2 the steady loop's
  SdState     n x 8: set 5's frame table (3), set 6's (3), the lower band's table (0-2), unused
  SdLoads     the cell loads by game frame: g (2), VRAM word (2), source (3), frames ahead (1: its due
              frame less g), sorted by g, ending $FFFF; SdLoadsPh the steady loop's by phase
"""
import collections
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "plan4c"))
import sprlayout as S  # noqa: E402

CUT = 120
TABLES = [0x3000, 0x4000, 0x5000, 0x6000]       # T3 (the top band), T4-T6 (the lower band's three)
OLD_BLOB = 0xCD0000                             # where the measured cart's VRAM lists blob was (CellSrc's addresses)


class Out:
    def __init__(self, base):
        self.base, self.b, self.sym = base, bytearray(), {}

    def addr(self, off):
        a = self.base + off
        return ((0xC0 + (a >> 16)) << 16) | (a & 0xFFFF)

    def put(self, data, name=None, whole=False, align=1):
        while len(self.b) % align:
            self.b.append(0)
        if whole and (len(self.b) & 0xFFFF) + len(data) > 0x10000:
            self.b += bytes(0x10000 - (len(self.b) & 0xFFFF))
        off = len(self.b)
        self.b += data
        if name:
            self.sym[name] = self.addr(off)
        return self.addr(off)


def p24(a):
    return struct.pack("<I", a)[:3]


def build(blob, blob_base, base):
    import pickle
    import tables as T
    tl = pickle.load(open(os.path.join(S.OUT, "stage00-sprtime.pkl"), "rb"))
    T.tl = tl
    seq, loads, pick = T.plan(CUT)
    L = T.LAST
    parts, loop0, nd = L["parts"], L["loop0"], L["nd"]
    po = lambda g: max(i for i, p in enumerate(parts) if g >= p)
    sets, mirror = S.meta()
    import metasprite as M
    v = M.view("stage00-R")
    out = Out(base)
    rep = collections.Counter()

    # ---- each cell's graphics by part (the measured timeline's CellSrc, as offsets into the lists' blob)
    src_at = {}                                    # (cell, part) -> blob offset of its top half
    cur = None
    ev = sorted(tl["cells"], key=lambda e: (e[0], -1 if e[1] is None else e[1]))
    by_part = {}
    for g, c, s in ev:
        if c is None:
            cur = list(s)
        else:
            cur[c] = s
        by_part[po(g)] = list(cur)               # the last state seen in each part
    for p in range(len(parts)):
        st = by_part.get(p) or by_part[max(k for k in by_part if k < p)]
        for c in range(512):
            if st[c] >> 16 >= 0xC0:
                src_at[c, p] = st[c] - OLD_BLOB
    new = lambda off: blob_base + off              # the blob's offsets in this cart

    def cell_bytes(c, p):
        o = src_at.get((c, p))
        if o is None:
            return bytes(128)
        return bytes(blob[o:o + 64]) + bytes(blob[o + 128:o + 192])

    # ---- the object lists
    lists, lptr = bytearray(), bytearray()
    for st_ in range(5):
        a = v.word(0x81B5 + 2 * st_)
        lists += bytes(v.byte(a + i) for i in range(0x58)) if 0x8000 <= a < 0xA000 else bytes(0x58)
        lptr += struct.pack("<H", a)
    out.put(bytes(lists), "SdLists")
    out.put(bytes(lptr), "SdListPtr")

    # ---- records
    def record(st_, fr, tile_of, unplaced=False):
        """unplaced: an object whose cell tile_of has no place for is kept, flagged not drawn (bit 2): sets 5 and 6,
        whose states place only the cells on the picture at the frames that use them (sprlayout.needs)"""
        desc, parts_ = sets[st_][fr]
        r = bytearray([len(parts_)]) + struct.pack("<H", desc)
        for pt, objs in parts_:
            hi, yo, xo, plo, phi = pt
            w = hi & 1
            xl = (mirror[w] - xo) & 0xFF
            r += bytes([yo, xo, xl, w, phi])
            sides = []
            for left in (0, 1):
                py, px, _, _, _ = M.sat_entry(pt, left, mirror)
                ob = []
                for dy, dx, cell, big, hf, vf in objs[left]:
                    t = tile_of(cell, big)
                    if t is None:
                        if not unplaced:
                            return None
                        t, off = 0, 4
                    else:
                        off = 0
                    ob.append(bytes([(dy - py) & 0xFF, (dx - px) & 0xFF, t & 0xFF, (t >> 8) | off |
                                     (2 if big else 0) | (0x40 if hf else 0) | (0x80 if vf else 0)]))
                sides.append(ob)
            r += bytes([len(sides[0]), len(sides[1])]) + b"".join(sides[0]) + b"".join(sides[1])
        return bytes(r)

    def frame_table(st_, tile_of, frames=None):
        tab = bytearray(256 * 3)
        for fr in sets.get(st_, {}):
            if frames is not None and fr not in frames:
                continue
            rec = record(st_, fr, tile_of)
            if rec is None:
                rep["frames left out: a cell with no place"] += 1
                continue
            tab[3 * fr:3 * fr + 3] = p24(out.put(rec, whole=True))
        return out.put(bytes(tab), whole=True)

    # set 0: Richter's cells in T2; slot sets: tiles from the frame's packing in its slot (added to the slot's base)
    rich = lambda cell, big: (2 * S.RICHTER[cell][0] + 32 * S.RICHTER[cell][1]) if cell in S.RICHTER else None
    settab = [0] * 9
    settab[0] = frame_table(0, rich)
    slot_w = {1: 4, 3: 2, 4: 8, 8: 4}

    for st_ in (1, 3, 4, 8):
        tab = bytearray(256 * 3)
        for fr in sets.get(st_, {}):
            pk = pack_frame(st_, fr, slot_w[st_])
            if pk is None:
                continue
            pos, rows = pk
            rec = record(st_, fr, lambda cell, big: 2 * pos[cell][0] + 32 * pos[cell][1] if cell in pos else None)
            if rec is None:
                continue
            tab[3 * fr:3 * fr + 3] = p24(out.put(rec, whole=True))
        settab[st_] = out.put(bytes(tab), whole=True)
    out.put(b"".join(p24(a) for a in settab), "SdSets")

    # ---- slots
    slot_ids = sorted(S.SLOTS)
    slotof = bytearray([0xFF] * 0x58)
    slot_tab = bytearray()
    for i, obj in enumerate(slot_ids):
        slotof[obj] = i
        cx, cy, w, rows = S.SLOTS[obj]
        tile = 2 * cx + 32 * cy
        slot_tab += struct.pack("<HHBBH", tile, S.T2 + 16 * tile, w, rows, 0)
    out.put(bytes(slotof), "SdSlotOf")
    out.put(bytes(slot_tab), "SdSlot")
    # the frames each slot set may show (the code's: PLAN 4c): their graphics by part, strip order for the slot's width
    reach = {4: set(range(1, 39)), 8: set(range(1, 18)) | set(range(47, 64)) | set(range(106, 111)) |
             set(range(18, 24)), 1: set(range(32, 40)) | {125, 126}, 3: set(range(37, 43))}
    gfx_tabs = bytearray()
    seen = {}
    for st_ in (1, 3, 4, 8):
        tab = bytearray(256 * 5 * 4)
        for fr in sorted(reach[st_]):
            pk = pack_frame(st_, fr, slot_w[st_])
            if pk is None:
                continue
            pos, rows = pk
            W = slot_w[st_]
            for p in range(len(parts)):
                img = bytearray(rows * 2 * W * 64)
                for cell, (x, y) in pos.items():
                    cb = cell_bytes(cell, p)
                    for half in (0, 1):
                        at = ((2 * y + half) * W + x) * 64
                        img[at:at + 64] = cb[64 * half:64 * half + 64]
                key = bytes(img)
                if key not in seen:
                    seen[key] = out.put(key, whole=True)
                rep["slot graphics bytes"] += 0
                tab[(fr * 5 + p) * 4:(fr * 5 + p) * 4 + 4] = p24(seen[key]) + bytes([rows])
        gfx_tabs += p24(out.put(bytes(tab), whole=True))
    out.put(bytes(gfx_tabs), "SdSlotGfx")
    rep["slot graphics bytes"] = sum(len(k) for k in seen)

    # ---- fixed homes: Richter's (T2), the shared (T3-T6), the top band's streamed and edited (T3)
    home = collections.defaultdict(list)
    for cell, (x, y) in S.RICHTER.items():
        home[cell].append(S.T2 + 16 * (2 * x + 32 * y))
    for u, (x, y) in L["shared_at"].items():
        for k in range(4 if u >= 0x1000 else 1):
            c = (u & 0xFFF) + (k & 1) + 2 * (k >> 1)
            xx, yy = x + (k & 1), y + (k >> 1)
            for t in TABLES:
                home[c].append(t + 16 * (2 * xx + 32 * yy))
    # T3: the top band's units; the streamed and edited ones (fixed for the stage) first, then each part's
    top_units = collections.defaultdict(set)
    for g, n in nd.items():
        for u in n[0]:
            top_units[po(g)].add(u)
    used3 = {c for u, p in L["shared_at"].items() for c in S.cover(p, u >= 0x1000)}
    fixed3 = sorted({u for us in top_units.values() for u in us if (u & 0xFFF) in L["streamed"]} -
                    set(L["shared_at"]), key=lambda u: -u)
    t3_at = {}
    free3 = {(x, y) for x in range(8) for y in range(8)} - used3
    for u in fixed3:
        pl = S.positions(free3, u >= 0x1000)[0]
        t3_at[u] = pl
        free3 -= set(S.cover(pl, u >= 0x1000))
        for k in range(4 if u >= 0x1000 else 1):
            c = (u & 0xFFF) + (k & 1) + 2 * (k >> 1)
            home[c].append(TABLES[0] + 16 * (2 * (pl[0] + (k & 1)) + 32 * (pl[1] + (k >> 1))))
    t3_part = {}
    for p in range(len(parts)):
        fr3 = set(free3)
        at = {}
        for u in sorted(top_units[p] - set(fixed3) - set(L["shared_at"]), key=lambda u: -u):
            cand = S.positions(fr3, u >= 0x1000)
            if not cand:
                rep["top band units with no place"] += 1
                continue
            at[u] = cand[0]
            fr3 -= set(S.cover(cand[0], u >= 0x1000))
        t3_part[p] = at
    hometab = bytearray(512 * 8)
    for c, ws in home.items():
        if len(ws) > 4:
            raise SystemExit("sprgen: cell %03X has %d homes" % (c, len(ws)))
        hometab[8 * c:8 * c + 2 * len(ws)] = b"".join(struct.pack("<H", w) for w in ws)
    out.put(bytes(hometab), "SdHome")
    out.put(b"".join(struct.pack("<H", p) for p in parts), "SdParts")

    # ---- palettes by part: the PC Engine palettes drawn, most used first, to SNES 0-7
    # (measured over the no-input and three random-input runs; part 4 draws nine: 3, the companions', and 4, the whip's
    # charge flash, share SNES 7, its colours the one the frame draws: objsprites.s Finish)
    pal_use = {0: [2, 13], 1: [2, 5, 12, 13, 14, 15], 2: [2, 5, 12, 14, 15], 3: [2, 9, 10, 12, 14, 15],
               4: [0, 1, 2, 9, 10, 12, 15, 3, 4]}
    palt = bytearray([0xFF] * 80)
    for p, ps in pal_use.items():
        for i, pal in enumerate(ps):
            palt[16 * p + pal] = min(i, 7)
    out.put(bytes(palt), "SdPal")

    # ---- sets 5 and 6 by state: the places as the loads leave them, per game frame
    rep["units with no place in their frame"] = sum(1 for l in loads if l.get("noplace"))
    loads = [l for l in loads if not l.get("noplace")]
    by = collections.defaultdict(list)
    for l in loads:
        by[l["by"]].append(l)
    place = {}
    states, state_ix, state_of = [], {}, {}
    rec_cache = {}
    for i, g in enumerate(seq):
        for l in by[i]:
            place[l["table"], l["unit"]] = l["place"]
        src = L["src"][g]
        p = po(src)
        t = pick[g]

        def tile56(cell, big, t=t, p=p):
            u = cell | (0x1000 if big else 0)
            if u in L["shared_at"]:
                x, y = L["shared_at"][u]
            elif u in t3_at:
                x, y = t3_at[u]
            elif u in t3_part[p]:
                x, y = t3_part[p][u]
            elif (t, (u, p)) in place:
                x, y = place[t, (u, p)]
            else:
                return None
            return 0x100 + 2 * x + 32 * y
        key = (p, t, tuple(sorted((k, v) for k, v in place.items() if k[0] == t and k[1][1] == p)))
        if key not in state_ix:
            ptrs = []
            for st_ in (5, 6):
                tab = bytearray(256 * 3)
                for fr in sets.get(st_, {}):
                    rk = (st_, fr, key)
                    rec = record(st_, fr, tile56, unplaced=True)
                    if rec not in rec_cache:
                        rec_cache[rec] = out.put(rec, whole=True)
                    tab[3 * fr:3 * fr + 3] = p24(rec_cache[rec])
                ptrs.append(out.put(bytes(tab), whole=True))
            state_ix[key] = len(states)
            states.append(p24(ptrs[0]) + p24(ptrs[1]) + bytes([t, 0]))
        state_of[g] = state_ix[key]
    rep["sets 5 and 6 states"] = len(states)
    rep["sets 5 and 6 records"] = len(rec_cache)
    out.put(b"".join(states), "SdState", whole=True)
    n_abs = loop0 + 2 * S.LOOP
    stg = bytearray()
    last = 0
    for g in range(n_abs):
        last = state_of.get(g, last)
        stg += struct.pack("<H", last)
    out.put(bytes(stg), "SdStateG", whole=True)
    ph = bytearray()
    for k in range(S.LOOP):
        g = loop0 + 2 * S.LOOP + k
        ph += struct.pack("<H", state_of.get(g, state_of[max(x for x in state_of if x <= g)]))
    out.put(bytes(ph), "SdStatePh", whole=True)

    # ---- the loads: each into its table at its place, from the cell's graphics of its part; due by its frame,
    # posted from the vertical blank after the place's last display (latest first under the room)
    room = 7                                        # cells a vertical blank: measured (PLAN 4c), 14-16 halves
    loadv = collections.Counter()
    posted = []
    for l in sorted(loads, key=lambda l: l["by"]):
        sz = 4 if l["unit"][0] >= 0x1000 else 1
        lo = max(l["after"] + 1, l["by"] - 60)
        vb = min(range(l["by"], lo - 1, -1), key=lambda x: (loadv[x] + sz > room, loadv[x]))
        if loadv[vb] + sz > room:
            rep["cells over the room (the schedule's model)"] += sz
        loadv[vb] += sz
        posted.append((seq[vb] if vb < len(seq) else seq[-1], l))
    for p, at in t3_part.items():
        rep["T3 cells loaded at part %d's start" % p] = sum(4 if u >= 0x1000 else 1 for u in at)
        for u, pl in at.items():
            posted.append((parts[p], {"unit": (u, p), "place": pl, "table": -1}))
    ents_abs, ents_ph = bytearray(), bytearray()
    for gv, l in sorted(posted, key=lambda x: x[0]):
        if gv >= loop0 + 3 * S.LOOP:
            continue
        u, p = l["unit"]
        x, y = l["place"]
        base_t = TABLES[1 + l["table"]]
        q = u >= 0x1000
        cells = [u & 0xFFF] if not q else [(u & 0xFFF) + k for k in range(4)]
        for c, (dx, dy) in zip(cells, [(0, 0), (1, 0), (0, 1), (1, 1)][:len(cells)]):
            o = src_at.get((c, p))
            if o is None:
                rep["loads with no graphics"] += 1
                continue
            w = base_t + 16 * (2 * (x + dx) + 32 * (y + dy))
            ahead = max(0, min(255, (seq[l["by"]] if "by" in l else gv) - gv))     # frames before its due frame
            e = struct.pack("<HH", gv if gv < n_abs else (gv - loop0) % S.LOOP, w) + p24(new(o)) + bytes([ahead])
            if gv < n_abs:
                ents_abs += e
            elif gv < loop0 + 3 * S.LOOP:
                ents_ph += e
    ents_abs += b"\xFF\xFF"
    ents_ph += b"\xFF\xFF"
    out.put(bytes(ents_abs), "SdLoads", whole=True)
    out.put(bytes(ents_ph), "SdLoadsPh", whole=True)
    rep["loads (absolute)"] = len(ents_abs) // 8
    rep["loads a loop period"] = len(ents_ph) // 8
    # T3's part contents and the shared units: loaded at each part's start (entries in the absolute list by then)
    out.sym["SdLoop0"] = loop0
    out.sym["SdLoop"] = S.LOOP
    out.sym["SdNAbs"] = n_abs
    rep["bytes"] = len(out.b)
    return bytes(out.b), out.sym, dict(rep)


def pack_frame(st_, fr, W):
    """{cell: (column, row)} of the frame's cells (both facings') in a W-wide slot, quads at even places; rows."""
    sets, _ = S.meta()
    if fr not in sets.get(st_, {}):
        return None
    quads, singles = set(), set()
    for left in (0, 1):
        for dy, dx, cell, big, hf, vf in S.frame_objects(st_, fr, left):
            (quads if big else singles).add(cell)
    qc = {c + k for c in quads for k in range(4)}
    singles -= qc
    used, pos = set(), {}
    for q in sorted(quads):
        x, y = next((x, y) for y in range(0, 64, 2) for x in range(0, W - 1, 2)
                    if all((x + i, y + j) not in used for i in (0, 1) for j in (0, 1)))
        for k in range(4):
            p = (x + (k & 1), y + (k >> 1))
            used.add(p)
            pos[q + k] = p
    for c in sorted(singles):
        x, y = next((x, y) for y in range(64) for x in range(W) if (x, y) not in used)
        used.add((x, y))
        pos[c] = (x, y)
    rows = max((p[1] for p in pos.values()), default=-1) + 1
    return pos, rows
