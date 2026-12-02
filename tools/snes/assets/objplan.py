#!/usr/bin/env python3
"""objplan.py -- Stage 0's sprite plan for the SNES, made at build time from a film of the original,
and checked against the SNES's limits on every frame.

    python3 tools/snes/assets/objplan.py RUN_DIR [--out DIR]

RUN_DIR is a film of tools/snes/measure (`film on`; tools/snes/scripts/pce/film_00.txt), read by
film.py. DIR is by default build/snes/objplan/NAME (NAME the run's directory name). What is done, in
order, and what is compared:

1. The film's frames. A record is a core frame, which holds one whole display. The film's frames are
   the records whose display is Stage 0's play: the game mode (zGameMode, $2030) and stage (zStage,
   $2081) at the last frame end before the record's core frame are 5 and 0, and the VDC's control
   register as the core frame began has the background and the sprites on (bits 7 and 6). Reported:
   how many, which core frames, whether they are one run, the raster effect and first line in each
   (RasterEffectNow $3F31 and RasterLine $3F32 at the frame end), and the game frames (frame ends) in
   them.

2. The frame relation, checked on every frame, not assumed: the display draws the VDC's own sprite
   table (the record's), which the VDC copies from VRAM $1000 as a display ends (vdc.cpp 556-578).
   The game's tables are the frame ends' (VRAM $1000 as the game asks for the copy). Checked: the
   record's table equals, word for word, the table of the last frame end before its core frame. The
   objects that drew it (which slot drew which entries) are that frame end's (EmitObjectSprites).

3. What each line of the display is drawn from. The record's video memory and colours are as the
   core frame began; the record's writes say what changed during it, each at a master clock. The
   clock is put on the VCE's lines exactly from the band log's records of the same core frame (each
   has the clock and the VCE's scanline and the clocks left in its present part: 1,128 of display,
   then 237 of horizontal blank, pce/vce.cpp 521-600; all of a core frame's records must give one
   line grid, else the frame is refused). The VDC fetches line r's sprite patterns at the end of the
   line before, while the VCE is in scanline r + 16's horizontal blank (bandcheck.py's log rule); so
   a VRAM write before scanline 16's horizontal blank is in every line, and a later one only in the
   lines fetched after it. A colour shows from the pixel after its write; the display is scanlines 17
   to 240 (picture lines 0 to 223). The line count is kept unbroken through the core frame (it ends
   some lines past scanline 254 of the next blank, so a write there is after the display). Each
   frame is converted from the video memory and colours as its display starts: every write before
   it applied, and the words the record before wrote in its last clocks that the VDC committed only
   after this record's snapshot. A word the original writes during the display shows in its
   picture only on the line that draws its row (a word is one plane of one row of a cell), and only
   if written before that line's fetch: those lines are listed per frame; the port, whose loads
   come in the blank, shows the cell as the display began. Listed as torn: a frame with such a
   write in the very blank of its line's fetch (before or after it is not told), or with a colour
   that a converted sprite uses written during the display. Checked first, on every record: its memory and colours with all its writes applied
   are the next record's, word for word (so the write log is whole and its colour model right); a
   VRAM word written in a core frame's last LATE master clocks may be committed by the VDC only
   after the frame ends (the core stops the CPU at the frame's end and the VDC makes a pending
   write at its next access slot), so such a word may be in the next record's memory or the one
   after; the most such lateness seen is reported.

4. The HUD. hud.py: "The HUD is sprites over cells $180-$19F (VRAM $6000-$67FF)", of which $182-$187
   are the player's (player.py CELLS, VRAM $6080-$61FF); docs/rondo/SNES_PLAN.md 8.1: the HUD is the
   objects in slots 87, 86 and 85 (kind 0). An entry is the HUD's when the object that drew it is in
   slot 85, 86 or 87 with kind 0 (base RAM $2750 + slot) and every cell it names is a HUD cell by
   hud.py. Reported: entries that meet one test and not the other (none are left out on one test
   alone). HUD entries are not converted; their boxes are what filmcheck leaves out.

5. Sprites to OBJ, as still.py converts a still frame: each entry in table order (the lower in
   front), each 16 x 16 cell in rows then columns, a cell with any pixel not 0 becomes one 16 x 16
   OBJ where it shows after the flips, carrying them; priority 2 for attribute bit 7, else 1; a cell
   not touching the 256 x 224 picture is left out.

6. The horses' cells. Cells $080-$0FF (VRAM words $2000-$3FFF) are kept by number. Checked:
   every one shown has one content through the film. Each frame's set of them (shown, not blank) is
   collected; the maximal sets are packed by an exact search into three tables of 64 cells so that
   every frame's set lies inside one table (a cell may be stored in more than one). The frame draws
   from the first table holding its set (the one before when the set is empty).
   The disc. sprites.py's Frames, from the disc (stage 0, Richter), is checked to make, from each
   frame end's base RAM, the very table the game wrote (VRAM $1000), word for word, on every frame
   end of the film. Then for each object whose disc frame names a cell of $080-$0FF: its sprite set
   and frame. The horse kinds are the object kinds whose frames name no other cells (the rest use a
   few of these cells beside their own). Reported: for each frame, whether its set lies inside the
   union of the $080-$0FF cells the disc frames of its objects name; the cells the horse kinds'
   frames name, and how many of them are shown (the bound S2 is about); which frames of each sprite
   set name such cells, against the frames the objects were seen with. Then the disc's own bound:
   for the objects of the horse kinds seen, every
   combination of the frames each was seen with (as if each animated on its own), the union of their
   frames' horse cells, and with it the horse cells of the other objects' frames that name any; the
   sets so made are packed the same way, and the result reported.

7. The streamed table: every other converted cell, by content, in a table of 64 slots. When a
   frame shows a content the table does not hold, it is loaded in a vertical blank no earlier than
   the one before the first film frame since which the original's video memory has held it in the
   cell shown (as each display starts; the content held since before the film counts from the
   film's second frame) and no later than the blank before the frame. Each blank's loads are capped
   so that the price below is at most 85% of the vertical blank (CAP). A frame's new contents go
   first to the blank before it, those that cannot go earlier first, each to a free slot (one next
   to a slot loaded in the same blank and row if any, else the next in ring order); what the cap
   leaves over goes, whole cells, to the nearest earlier blank with room and a free slot. A slot
   is free in a blank when its content is neither shown from that blank on nor loaded ahead and
   not yet shown. The first frame's contents are loaded with the screen off (ring0.bin). A content
   that finds no blank fails, as does a frame needing more than 64 slots. Each run of consecutive
   slots in one row of 8 loaded in one blank is two loads (the row's top tiles, then its bottom
   tiles; slot k is tile (k // 8) x 32 + (k % 8) x 2, still.py's layout); each load is one
   `LoadCells` run (snes/test/costs.s) of 64 bytes a cell. Checked: the loads replayed blank by
   blank leave every frame's contents in the slots its sprite table names. Priced by
   tools/snes/costs.py's measurement (docs/rondo/SNES_PLAN.md 12.1): the fixed part 9,912 clocks
   (the most measured), the loader's set-up 292, then 235 + 8.2458 a byte + 469 a run, against
   the vertical blank's 50,350 clocks (the fewest measured).

8. One line, as bsnes draws it (sfc/ppu/object.cpp): an OBJ is in range on a line it covers unless
   it is wholly past the right edge (X 257-511 with its right edge before 512); at most 32 in range
   are kept, lowest first (evaluate); their 8 x 8 tiles are fetched highest OBJ first and at most 34
   are kept, a tile wholly off the screen (X 256-511 and X + 7 < 512, X not 256) not fetched or
   counted (fetch). Past either limit the SNES loses OBJ; the plan leaves them out itself: in table
   order, an OBJ is kept only if on every line it covers the kept OBJ before it leave room for it
   (fewer than 32 in range, and its tiles within 34). So the rearmost whole cells go (docs/rondo/
   SNES_PLAN.md 16: 17 cells of 16 x 16 a line, more where a cell is partly off the screen). The
   original's own limit (vdc.cpp FetchSpriteData): on line r the entries covering it, in table order,
   16 columns of 16 pixels (a 32-wide entry is two), HUD and all, and none past the sixteenth; a line
   needing more is an overflow line of the original.

9. Colours, as still.py: the PC Engine palettes the kept OBJ's pixels use, in ascending number, each
   to the first SNES sprite palette that agrees with it at every index both use, else a new one; at
   most 8.

10. The limits, every frame: OBJ at most 128; the cells drawn from at most two tables (the streamed
    one and the frame's horse table: every horse cell of the frame in that table); at most 8 SNES
    sprite palettes; no line past the SNES's limits after the leaving-out (checked again on the
    result); the loads' cost inside the vertical blank.

Writes into DIR: horses.bin (the three horse tables, 8 KB each, for VRAM words $5000, $6000, $7000),
plan.bin (one record a film frame: core frame u32, OBSEL u8, OAM 544 bytes, sprite colours 256 bytes
for CGRAM 128-255, nloads u8 and nloads x (VRAM word address u16, offset into cells.bin u32, bytes
u16): the loads of the blank before that frame), cells.bin (the loads' bytes, in order), ring0.bin
(the streamed table as the first frame shows it, 8 KB), plan.json (everything reported, and per
frame the counts). Exit 1 when a check or a limit fails, 0 otherwise.
"""
import argparse
import collections
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import background  # noqa: E402
import film  # noqa: E402

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
HEIGHT = (16, 32, 64, 64)
LINE = 1365                     # master clocks a VCE line (pce/vce.cpp 600: 1,128 + 237)
ACTIVE = 1128                   # its display part; then 237 of horizontal blank
FIRST = 254                     # the scanline a core frame's line count starts from (vce.cpp 550)
FETCH = 16                      # line r's sprite patterns are fetched in scanline r + 16's blank
DISPLAY = (17, 240)             # scanlines of picture lines 0 to 223
LAST_FETCH = 223 + FETCH        # the scanline in whose blank line 223's patterns are fetched
PICTURE_W, PICTURE_H = 256, 224
HORSES = range(0x80, 0x100)
HUD_SLOTS = (85, 86, 87)
HUD_CELLS = {0x180, 0x181} | set(range(0x188, 0x1A0))       # hud.py's $180-$19F less player.py's $182-$187
TABLE = 64
LATE = 64                       # a VRAM word written this few master clocks before a core frame's end may be
                                # committed by the VDC only after it (its pending write; measured: at most 45)
FIXED, SETUP, LOADER, PER_BYTE, PER_RUN, BLANK = 9912, 292, 235, 8.2458, 469, 50350
CAP = 0.85 * BLANK              # the most a vertical blank's loads may cost, by the formula
OBJ_BASE = 0x4000               # the streamed table's VRAM word address; the horse tables follow
RAM = {"mode": 0x30, "stage": 0x81, "kind": 0x750, "set": 0xA10, "frame": 0xA68, "effect": 0x1F31, "line": 0x1F32}


def scanline_of(index):
    return FIRST + index if FIRST + index <= 262 else index - (263 - FIRST)


def index_of(scanline):
    return scanline - FIRST if scanline >= FIRST else scanline + 263 - FIRST


def grid(r):
    """The clock (after clock0) at which the core frame's line 0 (scanline FIRST) starts, from its
    band records; None when it has none. Raises when they disagree."""
    bases = set()
    for b in r["bands"]:
        pos = ACTIVE - b["hcount"] if not b["hblank"] else ACTIVE + 237 - b["hcount"]
        bases.add(b["clock"] - pos - index_of(b["scanline"]) * LINE)
    if len(bases) > 1:
        raise ValueError(f"record {r['index']}: its band records give {len(bases)} line grids")
    return bases.pop() if bases else None


def where(clock, base):
    """(scanline, clocks into it, lines from the core frame's line count's start) of a clock after
    clock0. The count runs on past 262 (a core frame ends a few lines past scanline 254 of the
    next blank), so lines after the display keep their place after it."""
    t = clock - base
    return scanline_of((t // LINE) % 263), t % LINE, t // LINE

def entry_cells(e):
    """An entry's box and its cells as (cell, column, row): (x, y, w, h, cells), x and y on the
    picture."""
    y, x, pattern, attr = e
    w, h = (32 if attr & 0x100 else 16), HEIGHT[(attr >> 12) & 3]
    p = (pattern >> 1) & 0x3FF
    if w == 32:
        p &= ~1
    if h == 32:
        p &= ~2
    if h == 64:
        p &= ~6
    return (x & 0x3FF) - 32, (y & 0x3FF) - 64, w, h, [(p + cx + 2 * cy, cx, cy) for cy in range(h // 16) for cx in range(w // 16)]


def cell_pixels(words):
    return [[sum(((words[k * 16 + r] >> (15 - x)) & 1) << k for k in range(4)) for x in range(16)] for r in range(16)]


def snes_cell(words):
    """A cell as four SNES 4bpp tiles: top-left, top-right, bottom-left, bottom-right."""
    px = cell_pixels(words)
    return [background.snes_tile([row[dx:dx + 8] for row in px[dy:dy + 8]]) for dx, dy in ((0, 0), (8, 0), (0, 8), (8, 8))]


def slot_tile(k):
    return (k // 8) * 32 + (k % 8) * 2


def pack(sets, tables=3, cap=TABLE):
    """An exact search: tables of at most cap cells such that each set lies inside one; the sets in
    descending size, each put in a table it fits (opening an empty one only as the lowest empty).
    Returns the tables (sorted lists) or None."""
    order = sorted(sets, key=lambda s: (-len(s), sorted(s)))
    held = [set() for _ in range(tables)]
    nodes = [0]

    def go(i):
        nodes[0] += 1
        if nodes[0] > NODE_LIMIT:
            raise SearchLimit
        if i == len(order):
            return True
        s = order[i]
        tried_empty = False
        for t in range(tables):
            if s <= held[t]:
                return go(i + 1)
        for t in range(tables):
            if not held[t]:
                if tried_empty:
                    continue
                tried_empty = True
            if len(held[t] | s) <= cap:
                before = set(held[t])
                held[t] |= s
                if go(i + 1):
                    return True
                held[t] = before
        return False

    sys.setrecursionlimit(10000)
    try:
        return [sorted(h) for h in held] if go(0) else None
    except SearchLimit:
        return "search limit"


NODE_LIMIT = 5_000_000


class SearchLimit(Exception):
    pass


def maximal(sets):
    """The sets no other set holds."""
    out = []
    for s in sorted(set(map(frozenset, sets)), key=len, reverse=True):
        if not any(s <= t for t in out):
            out.append(s)
    return out


def line_cost(ox):
    """The 8 x 8 tiles bsnes fetches of a 16-wide OBJ at X ox on a line it covers (fetch)."""
    n = 0
    for tx in range(2):
        sx = (ox + 8 * tx) & 511
        if (ox & 511) != 256 and sx >= 256 and sx + 7 < 512:
            continue
        n += 1
    return n


def in_range(ox):
    x = ox & 511
    return not (x > 256 and x + 15 < 512)


def lines_of(oy):
    return [y for y in range(oy, oy + 16) if 0 <= y < PICTURE_H]


def main():
    ap = argparse.ArgumentParser(description="Stage 0's sprite plan from a film")
    ap.add_argument("run")
    ap.add_argument("--out")
    a = ap.parse_args()
    out = a.out or os.path.join(TOP, "build", "snes", "objplan", os.path.basename(os.path.normpath(a.run)))
    os.makedirs(out, exist_ok=True)
    report = {"run": a.run}
    failed = []

    # 1-3: the frames, the relation, the writes.
    frames = []
    last_end = None
    prev = None
    rebuild_bad = []
    rebuilt = 0
    carried = {}
    late_most = 0
    cell_now = since = None
    prev_pre_cells = set()
    bg_first = None
    for r in film.records(a.run):
        if prev is not None:
            rebuilt += 1
            vram = list(prev["vram_start"])
            pal = list(prev["pal"])
            for addr, value in carried.items():
                vram[addr] = value
            late = {}
            end = prev["clock1"] - prev["clock0"]
            for kind, addr, value, clock in prev["writes"]:
                if kind == 0:
                    if end - clock <= LATE:
                        late[addr] = (value, clock)
                    else:
                        late.pop(addr, None)
                        vram[addr] = value
                elif kind == 1:
                    pal[addr] = (pal[addr] & 0x100) | value
                elif kind == 2:
                    pal[addr] = (pal[addr] & 0xFF) | (value & 1) << 8
            dma = sum(1 for w in prev["writes"] if w[0] == 3)
            # A word written in the last LATE clocks may be in this snapshot or only the next one.
            for addr, (value, clock) in list(late.items()):
                if r["vram"][addr] == value:
                    vram[addr] = value
                    del late[addr]
                else:
                    late_most = max(late_most, end - clock)
            carried = {addr: value for addr, (value, _) in late.items()}
            if vram != r["vram"] or pal != list(r["pal"]) or dma:
                rebuild_bad.append({"record": prev["index"], "vram_words": sum(x != y for x, y in zip(vram, r["vram"])),
                                    "colours": sum(x != y for x, y in zip(pal, r["pal"])), "vram_dma": dma})
        cur = {"index": r["index"], "frame": r["frame"], "vram_start": list(r["vram"]), "pal": list(r["pal"]),
               "writes": r["writes"], "clock0": r["clock0"], "clock1": r["clock1"]}
        zp = last_end["zp"] if last_end else None
        on = (r["regs"][2] & 0xC0) == 0xC0
        if zp is not None and zp[RAM["mode"]] == 5 and zp[RAM["stage"]] == 0 and on:
            base = grid(r)
            if base is None:
                raise SystemExit(f"objplan: record {r['index']} has no band record to put its writes on lines")
            # Words the record before wrote in its last clocks that the VDC committed only after
            # this record's snapshot (the rebuild above found them): in place before the display.
            pre_vram, pre_pal, during = dict(carried), {}, []
            for kind, addr, value, clock in r["writes"]:
                s, p, li = where(clock, base)
                before_fetch = li < index_of(FETCH) or (li == index_of(FETCH) and p < ACTIVE)
                before_show = li < index_of(DISPLAY[0])
                if kind == 0:
                    if before_fetch:
                        pre_vram[addr] = value
                    elif li < index_of(LAST_FETCH) or (li == index_of(LAST_FETCH) and p < ACTIVE):
                        during.append(("vram", addr, s, p, value))
                elif kind in (1, 2):
                    if before_show:
                        old = pre_pal.get(addr, r["pal"][addr])
                        pre_pal[addr] = (old & 0x100) | value if kind == 1 else (old & 0xFF) | (value & 1) << 8
                    elif li <= index_of(DISPLAY[1]):
                        during.append(("colour", addr, s, p, value))
            # Each cell's content as the display starts, and the film frame since which it has held it.
            pos = len(frames)
            pre_cells = {ad // 64 for ad in pre_vram}

            def content(c):
                return tuple(pre_vram.get(a2, r["vram"][a2]) for a2 in range(64 * c, 64 * c + 64))
            if cell_now is None:
                cell_now, since = [content(c) for c in range(1024)], [0] * 1024
            else:
                for c in set(r["changed"]) | pre_cells | prev_pre_cells:
                    w = content(c)
                    if w != cell_now[c]:
                        cell_now[c], since[c] = w, pos
            prev_pre_cells = pre_cells
            # The background as the display starts: its table, the patterns of the tiles it names and
            # its colours; and what of it is written during the display.
            bat = tuple(pre_vram.get(a2, r["vram"][a2]) for a2 in range(0x1000))
            if bg_first is None:
                tiles = sorted({w & 0xFFF for w in bat})
                bg_first = (bat, tiles)
            bg = (bat, tuple(pre_vram.get(a2, r["vram"][a2]) for t in bg_first[1] for a2 in range(16 * t, 16 * t + 16)),
                  tuple(pre_pal.get(i, c) for i, c in enumerate(r["pal"][:256])))
            bg_tile_words = {a2 for t in bg_first[1] for a2 in range(16 * t, 16 * t + 16)}
            bg_during = sum(1 for d in during if (d[0] == "vram" and (d[1] < 0x1000 or d[1] in bg_tile_words))
                            or (d[0] == "colour" and d[1] < 256))
            frames.append({"index": r["index"], "frame": r["frame"], "sat": r["sat"], "end": last_end,
                           "since": since, "bg": hash(bg), "bg_during": bg_during,
                           "vram": r["vram"], "pre_vram": pre_vram, "pal": [pre_pal.get(i, c) for i, c in enumerate(r["pal"])],
                           "during": during, "table_ok": last_end["table"] == r["sat"], "ends": len(r["ends"]),
                           "effect": zp[RAM["effect"]], "line": zp[RAM["line"]]})
            # The cells' contents this frame are needed now: the memory is shared with the reader.
            frames[-1]["words"] = {}
        prev = cur
        for e in r["ends"]:
            last_end = e
        if frames and frames[-1]["index"] == r["index"]:
            f = frames[-1]
            for i, e in enumerate(f["sat"]):
                if e[0] == 0 and e[1] == 0:
                    continue
                for c, _, _ in entry_cells(e)[4]:
                    if c not in f["words"]:
                        f["words"][c] = tuple(f["pre_vram"].get(a2, r["vram"][a2]) for a2 in range(64 * c, 64 * c + 64))
            f["since"] = {c: since[c] for c in f["words"]}
            del f["vram"]
    idx = [f["index"] for f in frames]
    report["frames"] = {"count": len(frames), "first_record": idx[0], "last_record": idx[-1],
                        "first_core_frame": frames[0]["frame"], "last_core_frame": frames[-1]["frame"],
                        "one_run": idx == list(range(idx[0], idx[-1] + 1)),
                        "effects": dict(collections.Counter(f"${f['effect']:02X} line {f['line']}" for f in frames)),
                        "game_frames": sum(f["ends"] for f in frames),
                        "core_frames_without_a_frame_end": [f["index"] for f in frames if f["ends"] == 0]}
    report["rebuild"] = {"records_checked": rebuilt, "bad": rebuild_bad[:20], "bad_count": len(rebuild_bad),
                         "late_window": LATE, "latest_write_carried_to_the_record_after": late_most}
    report["relation"] = {"table_is_last_frame_end": sum(f["table_ok"] for f in frames), "of": len(frames)}
    if rebuild_bad:
        failed.append("the write log does not rebuild the next record")
    if report["relation"]["table_is_last_frame_end"] != len(frames):
        failed.append("a display's table is not the last frame end's")

    # 4-5: HUD and OBJ.
    hud_only_slot, hud_only_cells = collections.Counter(), collections.Counter()
    for f in frames:
        zp, emit = f["end"]["zp"], f["end"]["emit"]
        owner = [None] * 64
        for i, (slot, at) in enumerate(emit):
            hi = emit[i + 1][1] if i + 1 < len(emit) else 64
            for k in range(at, min(hi, 64)):
                owner[k] = slot
        objs, hud_boxes, entries = [], [], []
        own_lines = set()
        by_cell = collections.defaultdict(list)
        for d in f["during"]:
            if d[0] == "vram":
                by_cell[d[1] // 64].append(d)
        for k, e in enumerate(f["sat"]):
            if e[0] == 0 and e[1] == 0:
                continue
            x, y, w, h, cells = entry_cells(e)
            slot = owner[k]
            by_slot = slot in HUD_SLOTS and zp[RAM["kind"] + slot] == 0
            by_cells = all(c in HUD_CELLS for c, _, _ in cells)
            if by_slot != by_cells:
                (hud_only_slot if by_slot else hud_only_cells)[(slot, tuple(c for c, _, _ in cells))] += 1
            hud = by_slot and by_cells
            entries.append((k, x, y, w, h, hud))
            if hud:
                hud_boxes.append((x, y, x + w, y + h))
                continue
            attr = e[3]
            hflip, vflip = bool(attr & 0x800), bool(attr & 0x8000)
            for c, cx, cy in cells:
                ox = x + 16 * ((w // 16) - 1 - cx if hflip else cx)
                oy = y + 16 * ((h // 16) - 1 - cy if vflip else cy)
                # The port shows the content as the display starts. A word the original writes
                # during the display shows there only on the line that draws its row, and only if
                # written before that line's fetch (section 3): those lines are listed.
                words, unsure = f["words"][c], 0
                for _, addr, ws, wp, value in by_cell.get(c, ()):
                    row = (addr - 64 * c) % 16
                    line = oy + (15 - row if vflip else row)
                    if not 0 <= line < PICTURE_H or not -16 < ox < PICTURE_W:
                        continue
                    fetch = line + FETCH
                    if ws == fetch and wp >= ACTIVE:
                        unsure += 1
                    if (index_of(ws) < index_of(fetch) or (ws == fetch and wp < ACTIVE)) and value != words[addr - 64 * c]:
                        own_lines.add(line)
                if not any(words):
                    continue
                if not (-16 < ox < PICTURE_W and -16 < oy < PICTURE_H):
                    continue
                late_rows = 0
                objs.append({"cell": c, "words": words, "ox": ox, "oy": oy, "hflip": hflip, "vflip": vflip,
                             "prio": 2 if attr & 0x80 else 1, "pal": attr & 15, "entry": k, "slot": slot,
                             "mid_display_words": late_rows, "unsure": unsure})
        f["objs"], f["hud_boxes"], f["entries"] = objs, hud_boxes, entries
        f["own_display_lines"] = sorted(own_lines)
    report["hud"] = {"rule": "slot 85, 86 or 87 with kind 0, and every cell in $180-$19F less $182-$187",
                     "entries_by_slot_only": [[s, [f"${c:03X}" for c in cs], n] for (s, cs), n in hud_only_slot.most_common()],
                     "entries_by_cells_only": [[s, [f"${c:03X}" for c in cs], n] for (s, cs), n in hud_only_cells.most_common()],
                     "frames_with_hud": sum(1 for f in frames if f["hud_boxes"]),
                     "hud_entries": sum(len(f["hud_boxes"]) for f in frames)}

    # 8 (first): the SNES's line limits; leave out the rearmost whole cells.
    dropped_frames = {}
    for f in frames:
        items, tiles = [0] * PICTURE_H, [0] * PICTURE_H
        kept = []
        drop = []
        for o in f["objs"]:
            ls = lines_of(o["oy"])
            rng, t = in_range(o["ox"]), line_cost(o["ox"])
            if all((not rng or items[y] < 32) and tiles[y] + (t if rng else 0) <= 34 for y in ls):
                kept.append(o)
                if rng:
                    for y in ls:
                        items[y] += 1
                        tiles[y] += t
            else:
                drop.append(o)
        f["kept"], f["dropped"] = kept, drop
        if drop:
            dropped_frames[f["index"]] = {"cells": len(drop), "lines": sorted({y for o in drop for y in lines_of(o["oy"])})}
        # The original's own limit, HUD and all.
        over = []
        for line in range(PICTURE_H):
            cols = 0
            for k, x, y, w, h, hud in f["entries"]:
                if y <= line < y + h:
                    cols += w // 16
            if cols > 16:
                over.append(line)
        f["over"] = over
        # Torn: writes during the display to what the kept OBJ show.
        shown_cells = {o["cell"] for o in kept}
        used = {(o["pal"], i) for o in kept for row in cell_pixels(o["words"]) for i in row if i}
        f["torn"] = ([("vram unsure", o["cell"], o["unsure"]) for o in kept if o["unsure"]]
                     + [d for d in f["during"] if d[0] == "colour" and d[1] >= 256 and ((d[1] - 256) // 16, d[1] % 16) in used])
        f["mid_display"] = len(f["own_display_lines"])

    # 6: the horses.
    contents = collections.defaultdict(set)
    sets = []
    for f in frames:
        hs = set()
        for o in f["kept"]:
            if o["cell"] in HORSES:
                contents[o["cell"]].add(o["words"])
                hs.add(o["cell"])
        f["horse_set"] = frozenset(hs)
        sets.append(f["horse_set"])
    multi = sorted(c for c in contents if len(contents[c]) > 1)
    mx = maximal(sets)
    tables = pack(mx)
    limited = isinstance(tables, str)
    if limited:
        tables = None
    report["horses"] = {"cells_shown": len(contents), "cells_with_more_than_one_content": [f"${c:03X}" for c in multi],
                        "distinct_sets": len(set(sets)), "maximal_sets": len(mx), "maximal_sizes": sorted(len(s) for s in mx),
                        "largest_set": max(len(s) for s in sets),
                        "tables": ("search limit" if limited else None) if tables is None else [len(t) for t in tables],
                        "cells_stored_twice_or_more": None if tables is None else
                        sum(1 for c in contents if sum(c in t for t in tables) > 1)}
    horse_words = {c: next(iter(v)) for c, v in contents.items()}

    # 6, the disc.
    report["horses"]["disc"] = d = disc_check(frames, tables)
    kind_cells = set(int(c[1:], 16) for c in d["horse_kinds_cells"])
    report["horses"]["horse_objects_cells_shown"] = len(kind_cells & set(contents))
    report["horses"]["other_objects_cells_shown"] = [f"${c:03X}" for c in sorted(set(contents) - kind_cells)]
    if len(kind_cells & set(contents)) > 127 or multi or tables is None:
        failed.append("the horses' cells")

    # 7: the streamed table, loaded ahead (see the docstring's section 7).
    ring = [None] * TABLE           # the content each slot holds, as the frames so far leave it
    busy = [-1] * TABLE             # the last film frame for which the slot's content must stay
    at = {}                         # content -> slot, for the contents held
    blank = [[] for _ in frames]    # blank k (before film frame k): [(slot, content)]
    ptr = 0
    ring_fail, cap_fail = [], []
    leads = []
    spans = []                      # (blank loaded in, frame it is for), each load
    horse_choice = 0

    def runs_of(slots):
        """The loads of a set of slots: (first slot, cells) for each run of consecutive slots in one row."""
        out, ks, i = [], sorted(slots), 0
        while i < len(ks):
            j = i
            while j + 1 < len(ks) and ks[j + 1] == ks[j] + 1 and ks[j + 1] // 8 == ks[i] // 8:
                j += 1
            out.append((ks[i], j - i + 1))
            i = j + 1
        return out

    def price(slots):
        n = len(slots)
        return FIXED + SETUP + LOADER + PER_BYTE * 128 * n + PER_RUN * 2 * len(runs_of(slots))

    def free_slot(k, here, start):
        """A slot free at blank k (its content not needed from k on), one next to a slot already
        loaded in blank k in the same row first, then in ring order from start; one whose load keeps
        blank k within the cap. None if there is none."""
        cands = [s2 for s2 in range(TABLE) if busy[s2] < k]
        nxt = [s2 for s2 in cands if any(abs(s2 - h) == 1 and s2 // 8 == h // 8 for h in here)]
        rest = sorted(cands, key=lambda s2: (s2 - start) % TABLE)
        for s2 in nxt + rest:
            if price(here + [s2]) <= CAP:
                return s2
        return None

    def put(k, s2, w, frame):
        old = ring[s2]
        if old is not None and at.get(old) == s2:
            del at[old]
        ring[s2], busy[s2], at[w] = w, frame, s2
        blank[k].append((s2, w))
        spans.append((k, frame))

    for fi, f in enumerate(frames):
        need, earliest = [], {}
        for o in f["kept"]:
            if o["cell"] in HORSES:
                continue
            e = f["since"][o["cell"]]
            if o["words"] not in earliest:
                need.append(o["words"])
                earliest[o["words"]] = e
            else:
                earliest[o["words"]] = min(earliest[o["words"]], e)
        f["streamed_need"] = len(need)
        if len(need) > TABLE:
            ring_fail.append(f["index"])
            f["slot_of"], f["horse_table"] = {}, horse_choice
            continue
        for w in need:
            if w in at:
                busy[at[w]] = max(busy[at[w]], fi)
        new = [w for w in need if w not in at]
        if fi == 0:
            for w in new:               # loaded with the screen off, with the horse tables
                put(0, ptr, w, 0)
                ptr += 1
        else:
            # The blank before this frame first, the contents that cannot go earlier first.
            order = [w for w in new if max(earliest[w], 1) >= fi] + [w for w in new if max(earliest[w], 1) < fi]
            excess = []
            for w in order:
                here = [s2 for s2, _ in blank[fi]]
                s2 = free_slot(fi, here, ptr)
                if s2 is None:
                    if max(earliest[w], 1) >= fi:
                        cap_fail.append({"record": f["index"], "frame": fi, "core_frame": f["frame"], "new": len(new),
                                         "cannot_go_earlier": sum(1 for x in new if max(earliest[x], 1) >= fi)})
                        break
                    excess.append(w)
                    continue
                put(fi, s2, w, fi)
                ptr = (s2 + 1) % TABLE
                leads.append(0)
            for w in excess:
                done = False
                for k in range(fi - 1, max(earliest[w], 1) - 1, -1):
                    here = [s2 for s2, _ in blank[k]]
                    s2 = free_slot(k, here, ptr)
                    if s2 is not None:
                        put(k, s2, w, fi)
                        leads.append(fi - k)
                        done = True
                        break
                if not done:
                    cap_fail.append({"record": f["index"], "frame": fi, "core_frame": f["frame"], "content_since": earliest[w],
                                     "new": len(new)})
                    break
        if sum(1 for b2 in busy if b2 >= fi) > TABLE:
            ring_fail.append(f["index"])
        f["slot_of"] = {w: at[w] for w in need if w in at}
        if len(f["slot_of"]) != len(need):
            ring_fail.append(f["index"])
        if f["horse_set"] and tables is not None:
            horse_choice = next(t for t, tab in enumerate(tables) if f["horse_set"] <= set(tab))
        f["horse_table"] = horse_choice
        if cap_fail:
            break
    # Checked: the loads, replayed blank by blank, leave every frame's contents in the slots its
    # sprite table names.
    replay, slot_bad = [None] * TABLE, []
    for fi, f in enumerate(frames):
        for s2, w in blank[fi]:
            replay[s2] = w
        if any(replay[s2] != w for w, s2 in f.get("slot_of", {}).items()):
            slot_bad.append(f["index"])
    report["slots_replayed_wrong"] = slot_bad[:50]
    if slot_bad:
        failed.append("the loads do not leave a frame's contents where its sprite table names them")
    if ring_fail:
        failed.append("frames needing more than 64 streamed slots")
    if cap_fail:
        failed.append("a cell that cannot be loaded between the original's write and its showing within the cap")
        report["cap_fail"] = cap_fail
        frames = frames[:max(1, cap_fail[0]["frame"])]

    # The loads of each blank, their bytes and their price.
    cells_bytes, new_counts, costs = bytearray(), [], []
    ring0 = bytearray(8192)
    for k, f in enumerate(frames):
        if k == 0:
            for s2, w in blank[0]:
                q = snes_cell(w)
                n = slot_tile(s2)
                for tile, b2 in zip((n, n + 1, n + 16, n + 17), q):
                    ring0[tile * 32:tile * 32 + 32] = b2
            f["loads"], f["new"], f["cost"] = [], 0, FIXED + SETUP + LOADER
            new_counts.append(0)
            costs.append(f["cost"])
            continue
        content = dict(blank[k])
        loads = []
        for first, n in runs_of(list(content)):
            tl = [snes_cell(content[s2]) for s2 in range(first, first + n)]
            for half, (q0, q1) in enumerate(((0, 1), (2, 3))):
                data = b"".join(t[q0] + t[q1] for t in tl)
                loads.append((OBJ_BASE + (slot_tile(first) + 16 * half) * 16, len(cells_bytes), len(data)))
                cells_bytes += data
        f["loads"], f["new"] = loads, len(content)
        f["cost"] = FIXED + SETUP + LOADER + PER_BYTE * sum(n for _, _, n in loads) + PER_RUN * len(loads)
        new_counts.append(f["new"])
        costs.append(f["cost"])
    open(os.path.join(out, "ring0.bin"), "wb").write(ring0)
    # Slots in use at each frame: its own contents, and those loaded ahead for a later frame.
    ahead = [0] * (len(frames) + 1)
    for k, target in spans:
        if target > k:
            ahead[k] += 1
            ahead[min(target, len(frames))] -= 1
    run_ahead = 0
    for k, f in enumerate(frames):
        run_ahead += ahead[k]
        f["in_use"] = f.get("streamed_need", 0) + run_ahead
    ahead_loads = [(k, t) for k, t in spans if t > k]

    # 9 and 10: palettes, OAM, the limits.
    over8, over128, two_tables_bad, line_bad, late, over_cap = [], [], [], [], [], []
    plan = bytearray()
    for f in frames:
        used = {}
        for o in f["kept"]:
            for row in cell_pixels(o["words"]):
                for i in row:
                    if i:
                        used.setdefault(o["pal"], set()).add(i)
        held, given = [], {}
        for p in sorted(used):
            mine = {i: f["pal"][256 + p * 16 + i] for i in sorted(used[p])}
            k = next((k for k, h in enumerate(held) if all(h[i] == c for i, c in mine.items() if i in h)), None)
            if k is None:
                k = len(held)
                held.append({})
            held[k].update(mine)
            given[p] = k
        f["palettes"] = len(held)
        if len(held) > 8:
            over8.append(f["index"])
        if len(f["kept"]) > 128:
            over128.append(f["index"])
        tab = set(tables[f["horse_table"]]) if tables is not None else set()
        if any(o["cell"] in HORSES and o["cell"] not in tab for o in f["kept"]):
            two_tables_bad.append(f["index"])
        items, tiles = [0] * PICTURE_H, [0] * PICTURE_H
        for o in f["kept"]:
            if in_range(o["ox"]):
                for y in lines_of(o["oy"]):
                    items[y] += 1
                    tiles[y] += line_cost(o["ox"])
        if max(items) > 32 or max(tiles) > 34:
            line_bad.append(f["index"])
        if f.get("cost", 0) > BLANK:
            late.append(f["index"])
        if f.get("cost", 0) > CAP:
            over_cap.append(f["index"])
        oam = bytearray(544)
        for j in range(128):
            if j < len(f["kept"]) and len(held) <= 8:
                o = f["kept"][j]
                if o["cell"] in HORSES:
                    n = 0x100 | slot_tile(tables[f["horse_table"]].index(o["cell"]))
                else:
                    n = slot_tile(f["slot_of"][o["words"]])
                oam[4 * j:4 * j + 4] = bytes((o["ox"] & 0xFF, o["oy"] & 0xFF, n & 0xFF,
                                              o["vflip"] << 7 | o["hflip"] << 6 | o["prio"] << 4 | given[o["pal"]] << 1 | (n >> 8) & 1))
                oam[512 + j // 4] |= (((o["ox"] >> 8) & 1) | 2) << (2 * (j % 4))
            else:
                oam[4 * j:4 * j + 4] = bytes((0, 240, 0, 0))
        cgram = [0] * 128
        for k, h in enumerate(held[:8]):
            for i, c in h.items():
                cgram[k * 16 + i] = background.snes_colour(c)
        plan += struct.pack("<IB", f["frame"], f["horse_table"] << 3 | OBJ_BASE >> 13) + bytes(oam)
        plan += b"".join(w.to_bytes(2, "little") for w in cgram)
        plan += struct.pack("<B", len(f["loads"])) + b"".join(struct.pack("<HIH", *ld) for ld in f["loads"])

    # Horse tables' bytes.
    horses = bytearray(3 * 8192)
    if tables is not None:
        for t, tab in enumerate(tables):
            for k, c in enumerate(tab):
                q = snes_cell(horse_words[c])
                n = slot_tile(k)
                for tile, b in zip((n, n + 1, n + 16, n + 17), q):
                    horses[t * 8192 + tile * 32:t * 8192 + tile * 32 + 32] = b
    open(os.path.join(out, "horses.bin"), "wb").write(horses)
    open(os.path.join(out, "plan.bin"), "wb").write(plan)
    open(os.path.join(out, "cells.bin"), "wb").write(cells_bytes)

    def dist(xs):
        s = sorted(xs)
        return {"median": s[len(s) // 2], "p99": s[min(len(s) - 1, (99 * len(s)) // 100)], "most": s[-1]}

    worst = max(frames, key=lambda f: f.get("cost", 0))
    report["streamed"] = {"frames_over_64": ring_fail, "new_cells": dist(new_counts),
                          "new_cells_histogram": dict(sorted(collections.Counter(new_counts).items())),
                          "blank_share": {k: round(v / BLANK, 4) for k, v in dist(costs).items()},
                          "worst": {"record": worst["index"], "core_frame": worst["frame"], "new_cells": worst["new"],
                                    "runs": len(worst["loads"]), "bytes": sum(n for _, _, n in worst["loads"]),
                                    "clocks": round(worst["cost"]), "share": round(worst["cost"] / BLANK, 4)},
                          "next_worst_new": sorted(new_counts)[-2],
                          "frames_late": late, "frames_over_the_cap": over_cap, "cap": CAP, "cells_bytes": len(cells_bytes),
                          "contents_loaded_ahead": len(ahead_loads),
                          "blanks_loading_ahead": len({k for k, _ in ahead_loads}),
                          "frames_shown_with_cells_loaded_ahead": len({t for _, t in ahead_loads}),
                          "longest_lead_frames": max([t - k for k, t in ahead_loads], default=0),
                          "lead_histogram": dict(sorted(collections.Counter(t - k for k, t in ahead_loads).items())),
                          "most_slots_in_use": max(f["in_use"] for f in frames)}
    report["limits"] = {"obj_over_128": over128, "palettes_over_8": over8,
                        "most_obj": max(len(f["kept"]) for f in frames),
                        "most_palettes": max(f["palettes"] for f in frames),
                        "horse_cell_outside_the_frame_table": two_tables_bad, "line_over_after_leaving_out": line_bad,
                        "most_streamed_resident_plus_new": max(len({o['words'] for o in f['kept'] if o['cell'] not in HORSES}) for f in frames)}
    report["lines"] = {"frames_leaving_out_cells": len(dropped_frames),
                       "share": round(len(dropped_frames) / len(frames), 4),
                       "cells_left_out": sum(v["cells"] for v in dropped_frames.values()),
                       "frames": {str(k): v for k, v in list(dropped_frames.items())[:50]},
                       "original_overflow_frames": sum(1 for f in frames if f["over"]),
                       "original_overflow_share": round(sum(1 for f in frames if f["over"]) / len(frames), 4),
                       "original_overflow_lines": sum(len(f["over"]) for f in frames)}
    torn = [f for f in frames if f["torn"]]
    report["torn"] = {"frames": len(torn),
                      "frames_with_obj_drawn_from_words_written_during_the_display": sum(1 for f in frames if f["mid_display"]), "list": [[f["index"], f["frame"], [list(t) for t in f["torn"][:4]]] for f in torn[:30]],
                      "writes_during_display": sum(len(f["during"]) for f in frames)}
    if any(f["in_use"] > TABLE for f in frames):
        failed.append("more than 64 streamed slots in use")
    for name, bad in (("over the cap", over_cap), ("OBJ over 128", over128), ("palettes over 8", over8), ("a horse cell outside the frame's table", two_tables_bad),
                      ("a line over the SNES's limits", line_bad), ("a late frame", late)):
        if bad:
            failed.append(name)
    report["per_frame"] = [[f["index"], f["frame"], len(f["kept"]), len(f["dropped"]), f["new"], len(f["loads"]),
                            round(f.get("cost", 0)), f["palettes"], f["horse_table"], len(f["horse_set"]), len(f["over"]),
                            len(f["torn"]), [list(b) for b in f["hud_boxes"]],
                            sorted({y for o in f["dropped"] for y in lines_of(o["oy"])}), f["over"],
                            f["own_display_lines"], f["in_use"]] for f in frames]
    report["per_frame_columns"] = ["record", "core_frame", "obj", "left_out", "new_cells", "runs", "clocks", "palettes",
                                   "horse_table", "horse_cells", "original_overflow_lines", "torn_writes", "hud_boxes",
                                   "left_out_lines", "original_overflow_line_list", "lines_the_original_writes_in_its_own_display",
                                   "streamed_slots_in_use"]
    report["background"] = {"distinct_states": len({f["bg"] for f in frames}),
                            "frames_with_background_writes_during_the_display": sum(1 for f in frames if f["bg_during"])}
    report["failed"] = failed
    with open(os.path.join(out, "plan.json"), "w") as fh:
        json.dump(report, fh, indent=1)
        fh.write("\n")
    summary(report)
    return 1 if failed else 0


def disc_check(frames, film_tables):
    """Section 6's disc half (see the docstring)."""
    import disc
    import sprites
    m = disc.Memory()
    m.start()
    m.stage(0, 0)
    fr = sprites.Frames(m)
    ends_checked = ends_bad = 0
    seen = set()
    for f in frames:
        e = f["end"]
        if id(e) in seen:
            continue
        seen.add(id(e))
        zp = e["zp"]
        want = fr.table(zp, zp[0x9E], zp[0x32])
        ends_checked += 1
        if any(w is not None and w != e["table"][i] for i, w in enumerate(want)):
            ends_bad += 1
    sets = fr.sets()

    def cells_of_parts(parts):
        out = set()
        for flags, dy, dx, pattern, pattr in parts:
            w, h = sprites.size(flags)
            p = ((pattern | ((pattr & 0x70) >> 4) << 8) >> 1) & 0x3FF
            if w == 32:
                p &= ~1
            if h == 32:
                p &= ~2
            if h == 64:
                p &= ~6
            out |= {p + cx + 2 * cy for cy in range(h // 16) for cx in range(w // 16)}
        return out

    def horse_cells(s, n):
        return frozenset(c for c in cells_of_parts(sets[s][n]) if c in HORSES) if s in sets and n < len(sets[s]) else frozenset()

    union_ok = union_bad = 0
    by_object = collections.defaultdict(set)        # (kind, set) -> frames seen with horse cells
    others = collections.defaultdict(set)
    for f in frames:
        zp, emit = f["end"]["zp"], f["end"]["emit"]
        u = set()
        for slot, _ in emit:
            s, n, kind = zp[RAM["set"] + slot], zp[RAM["frame"] + slot], zp[RAM["kind"] + slot]
            hc = horse_cells(s, n)
            if hc:
                u |= hc
                by_object[(slot, kind, s)].add(n)
        # The film's set holds only cells shown (on the picture, not blank, kept); the disc's union
        # holds every horse cell the frames name. The film's must be inside the disc's.
        if f["horse_set"] <= u:
            union_ok += 1
        else:
            union_bad += 1
    horse_kinds = {k for (slot, k, s) in by_object if all(c in HORSES for n in by_object[(slot, k, s)] for c in cells_of_parts(sets[s][n]))}
    frames_with_horse_cells = {s: sorted(n for n in range(1, len(sets[s])) if horse_cells(s, n)) for s in {s for (_, _, s) in by_object}}
    seen_frames = collections.defaultdict(set)
    for (slot, k, s), ns in by_object.items():
        seen_frames[s] |= ns
    per_object = {}
    for (slot, k, s), ns in by_object.items():
        if k in horse_kinds:
            per_object[(slot, k, s)] = sorted(ns)
        else:
            others[(slot, k, s)] = ns
    combos = [frozenset()]
    for key, ns in sorted(per_object.items()):
        combos = list({c | horse_cells(key[2], n) for c in combos for n in ns})
    extra = frozenset(c for (slot, k, s), ns in others.items() for n in ns for c in horse_cells(s, n))
    kind_cells = frozenset(c for key, ns in per_object.items() for n in ns for c in horse_cells(key[2], n))
    disc_sets = [c | extra for c in combos]
    mx = maximal(disc_sets)
    t = pack(mx)
    t_without = pack(maximal(combos))
    return {"tables_made_from_ram_equal_the_games": [ends_checked - ends_bad, ends_checked],
            "film_set_inside_the_union_of_its_objects_disc_frames": [union_ok, union_ok + union_bad],
            "horse_kinds": sorted(horse_kinds),
            "horse_kinds_cells": [f"${c:03X}" for c in sorted(kind_cells)],
            "objects": {f"slot {sl} kind {k} set {s}": sorted(ns) for (sl, k, s), ns in sorted(by_object.items())},
            "frames_of_each_set_naming_horse_cells": {str(s): v for s, v in frames_with_horse_cells.items()},
            "frames_seen_naming_horse_cells": {str(s): sorted(v) for s, v in seen_frames.items()},
            "combinations": len(combos), "largest_combination": max(len(c) for c in combos),
            "other_objects_horse_cells": len(extra),
            "packing_with_the_others": t if t is None or isinstance(t, str) else [len(x) for x in t],
            "largest_with_the_others": max(len(c) for c in disc_sets),
            "packing_horse_kinds_alone": t_without if t_without is None or isinstance(t_without, str) else [len(x) for x in t_without]}


def summary(r):
    f = r["frames"]
    print(f"objplan: {f['count']} frames of Stage 0's play (records {f['first_record']}-{f['last_record']}, core frames "
          f"{f['first_core_frame']}-{f['last_core_frame']}, one run: {f['one_run']}); effects {f['effects']}; "
          f"{f['game_frames']} game frames; core frames with no frame end: {f['core_frames_without_a_frame_end']}")
    print(f"objplan: the write log rebuilds the next record: {r['rebuild']['bad_count']} records do not")
    print(f"objplan: the display's table is the last frame end's in {r['relation']['table_is_last_frame_end']} of {r['relation']['of']}")
    h = r["hud"]
    print(f"objplan: HUD ({h['rule']}): {h['hud_entries']} entries in {h['frames_with_hud']} frames; by slot only: "
          f"{h['entries_by_slot_only'][:4]}; by cells only: {h['entries_by_cells_only'][:4]}")
    ho = r["horses"]
    print(f"objplan: horses: {ho['horse_objects_cells_shown']} cells of the horse kinds' frames shown, and of other objects "
          f"{ho['other_objects_cells_shown']}; of $080-$0FF {ho['cells_shown']} cells shown, more than one content: {ho['cells_with_more_than_one_content']}; "
          f"{ho['distinct_sets']} sets, {ho['maximal_sets']} maximal {ho['maximal_sizes']}, the largest {ho['largest_set']}; "
          f"three tables: {ho['tables']} ({ho['cells_stored_twice_or_more']} cells stored more than once)")
    d = ho["disc"]
    print(f"objplan: disc: tables made from RAM equal the game's {d['tables_made_from_ram_equal_the_games']}; film set inside its "
          f"objects' disc frames {d['film_set_inside_the_union_of_its_objects_disc_frames']}; horse kinds {d['horse_kinds']}; "
          f"objects {d['objects']}")
    print(f"objplan: disc: frames naming horse cells {d['frames_of_each_set_naming_horse_cells']}, seen "
          f"{d['frames_seen_naming_horse_cells']}; {d['combinations']} combinations, largest {d['largest_combination']}, "
          f"packed {d['packing_horse_kinds_alone']}; with the other objects' {d['other_objects_horse_cells']} horse cells: "
          f"largest {d['largest_with_the_others']}, packed {d['packing_with_the_others']}")
    s = r["streamed"]
    print(f"objplan: streamed: frames over 64 {s['frames_over_64']}; new cells a frame {s['new_cells']} (next worst "
          f"{s['next_worst_new']}); of the blank {s['blank_share']}; worst {s['worst']}; late {s['frames_late']}")
    print(f"objplan: loading ahead: cap {s['cap']:.0f} clocks, over it {s['frames_over_the_cap']}; {s['contents_loaded_ahead']} "
          f"contents loaded ahead in {s['blanks_loading_ahead']} blanks for {s['frames_shown_with_cells_loaded_ahead']} frames, "
          f"the longest lead {s['longest_lead_frames']} frames; most streamed slots in use {s['most_slots_in_use']}; "
          f"cap failures {r.get('cap_fail')}")
    print(f"objplan: background: {r['background']}")
    print(f"objplan: limits: {r['limits']}")
    ln = r["lines"]
    print(f"objplan: lines: {ln['frames_leaving_out_cells']} frames leave out {ln['cells_left_out']} cells "
          f"({100 * ln['share']:.2f}%); the original overflows in {ln['original_overflow_frames']} frames "
          f"({100 * ln['original_overflow_share']:.2f}%), {ln['original_overflow_lines']} lines")
    print(f"objplan: torn frames (a write during the display to what a converted sprite shows): {r['torn']['frames']}; "
          f"writes during the display {r['torn']['writes_during_display']}")
    print(f"objplan: failed: {r['failed'] or 'nothing'}")


if __name__ == "__main__":
    sys.exit(main())
