#!/usr/bin/env python3
"""bandcheck.py -- prove a raster effect's background bands on bsnes against the original's picture.

    python3 tools/snes/bandcheck.py STAGE STEP ENTRY DUMPBASE [--out DIR]

STAGE and ENTRY are hex; DUMPBASE is a `dump` and its shots of tools/snes/measure taken in that room
with the band log on (tools/snes/scripts/pce/bands_00.txt): DUMPBASE.ram, .video, .frame, .bands,
DUMPBASE.ppm (the picture of the last core frame the dump closes) and DUMPBASE_n.ppm (the next core
frame's). It is roomcheck.py for a dump with a raster effect that tools/snes/assets/bands.py knows.

1. The model. bands.py, from DUMPBASE.ram alone and the disc's tables, gives the scroll writes of
   the picture the dump's bands draw and the (HOFS, VOFS) of each of the 224 lines.

2. The band log, checked first. DUMPBASE.bands holds every byte the game wrote to RCR, BXR and BYR
   and every SATB write, each with the VDC's line counter, vertical and horizontal phase and the
   VCE's scanline at the write (measure.c, band_note), over the core frames around the dump.
     - Which picture: the dump is the machine at its frame end, the SATB write of core frame E + 1
       (DUMPBASE.frame: F core frames run, E the run count at the capture). That frame's work
       began at the vertical blank before it, and its bands draw the first display after that
       blank: the display of core frame E + 1 when the SATB write is in a display (vertical phase
       VDW) or before one (scanline 254 on, or below 17: a core frame starts at scanline 254,
       pce/vce.cpp's FrameDone), the display of core frame E + 2 when it is in the blank after one
       (scanline 242 to 253). The picture is DUMPBASE.ppm when that is core frame F, DUMPBASE_n.ppm
       when it is F + 1; any other is refused.
     - What the VDC latched on each line of that display, replayed from the records as the core
       does it (hw_video/huc6270/vdc.cpp; see bands.py): every record before the display sets the
       registers (BXR & $3FF, BYR & $1FF after each byte, vdc.cpp:1263-1269) and BG_YMoo = BYR on
       a BYR byte; then for line r = 0 to 223, in this order: the display's records with count r
       in horizontal phase HDW_FINAL, HDE, HSW or HDS; the BYR latch (BG_YMoo = BYR on line 0, else
       BG_YMoo + 1; BG_YOffset = BG_YMoo); the records in HDS_PART2; the BXR latch (BG_XOffset =
       BXR); the records in HDS_PART3 or HDW. Line r's scroll is then HOFS = BG_XOffset mod 512,
       VOFS = (BG_YOffset - r - 1) mod 512. Checked as it goes: every record of the display has
       scanline = count + 17 (the core's picture row is scanline - 14, so line r is row r + 3), or
       count + 16 when made past HDW_FINAL while the VCE is still in its horizontal blank (the count
       has turned, the scanline not yet); and no record between scanlines 17 and 241 of that core
       frame is outside the display.
     - The model's 224 lines must equal the log's exactly. When they do not, the lines that differ
       are printed and the proof has failed.
   Without DUMPBASE.bands the log is not checked and the picture is taken as DUMPBASE.ppm; that is
   said, and the proof has failed.

3. The picture. room.py converts the room (STAGE STEP ENTRY) with DUMPBASE's video memory and
   colours (--from-dump) and with --bat: every word of the dump's whole 64 by 64 background table is
   converted with the room's own words (its tile and palette mapping, patterns and colours from the
   dump) and laid as the SNES's 64 by 64 map in the table's own order, so that what is proved is the
   band mechanism, not the room's layout. bands.py's HDMA table goes with it (hdma.bin), the static
   scroll is line 0's, and the background test cartridge (build.py --show, SHOW_HDMA) is run on
   bsnes by snesbox. The picture is compared with the original's chosen picture by piccmp.py, rows
   3 to 226 against the SNES's 0 to 223, leaving out every sprite's box as bgcheck.py does (its
   sprite_boxes, from the dump's sprite table: the VDC's own copy, the one the picture shows when
   the dump's frame work ended inside or before that picture's display).

4. A report only, apart from the proof: how the dump's background table differs from what room.py
   lays for the room from the disc. room.py's screens are the level map's cells inside the entry
   record's rectangle, each laid in quadrant (column & 1, row & 1) of the 64 by 64 table; for each
   quadrant: the room's screen laid there (or none), how many of its 1,024 words differ from the
   dump's, and the screen of the step's level map (any cell) that the dump's quadrant matches best,
   with its count of differing words.

The test cartridge's path is fixed by build.py, so each build runs under the lock on
build/snes/show.lock, as roomcheck.py's do.

Exit 1 when the log check fails or is missing, the picture differs anywhere, the view needs more
palettes than the cartridge's 8, or no pixel was compared; 2 when the dump is refused (the
background off, an effect bands.py does not know, a table that is not 64 by 64, a picture that is
neither shot); 0 otherwise. Its files go to DIR, by default build/snes/bandcheck/STAGE_STEP_ENTRY_NAME/.
"""
import argparse
import csv
import fcntl
import json
import os
import shutil
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "assets"))
import bands  # noqa: E402
import bgcheck  # noqa: E402
import piccmp  # noqa: E402
import room  # noqa: E402

VIEW_W, VIEW_H = 256, 224
LOCK = os.path.join(TOP, "build", "snes", "show.lock")
VDW = 1
HDS, HDS_PART2, HDS_PART3, HDW, HDW_FINAL, HDE, HSW = range(7)
FIRST_ROW_SCANLINE = 17         # the display's line 0 is the VCE's scanline 17 (picture row 3)
FRAME_START = 254               # a core frame starts at scanline 254 (14 + 240: vce.cpp FrameDone)
BLANK_FROM = 242                # the first scanline after the 225-line display
SATB, RCR, BXR, BYR = 19, 6, 7, 8


def read_log(path):
    with open(path) as f:
        return [{k: int(v) for k, v in r.items()} for r in csv.DictReader(f)]


def picture_frame(recs, end_frame):
    """The core frame whose display the dump's bands draw, from its frame end's SATB write."""
    satb = [r for r in recs if r["reg"] == SATB and r["run"] == end_frame]
    if len(satb) != 1:
        raise ValueError(f"the log has {len(satb)} SATB writes in core frame {end_frame + 1}, not one")
    s = satb[0]
    if s["vphase"] != VDW and BLANK_FROM <= s["scanline"] < FRAME_START:
        return s["run"] + 2, s
    return s["run"] + 1, s


def log_lines(recs, frame):
    """The 224 lines' (HOFS, VOFS) as the VDC latched them in core frame `frame`'s display, replayed
    from the records; and the display's scroll writes as (count, phase, register, byte, value)."""
    run = frame - 1

    def before(r):
        return r["run"] < run or (r["run"] == run and (r["scanline"] >= FRAME_START or r["scanline"] < FIRST_ROW_SCANLINE))

    if not recs or recs[0]["run"] > run - 1:
        raise ValueError(f"the log starts in core frame {recs[0]['run'] + 1 if recs else '-'}, after the blank "
                         f"before core frame {frame}'s display")
    disp = [r for r in recs if r["run"] == run and r["vphase"] == VDW]
    for r in recs:
        if r["run"] == run and FIRST_ROW_SCANLINE <= r["scanline"] < BLANK_FROM and r["vphase"] != VDW:
            raise ValueError(f"a record at scanline {r['scanline']} of core frame {frame} is outside the display")
    for r in disp:
        # Past HDW_FINAL the count is already the next line's while the VCE's scanline turns only as
        # its horizontal blank ends (pce/vce.cpp:540-548), which also restarts the VDC's HSW.
        ahead = r["hphase"] in (HDW_FINAL, HDE, HSW) and r["hblank"]
        if r["scanline"] - r["rcrcount"] != FIRST_ROW_SCANLINE - ahead:
            raise ValueError(f"a display record at scanline {r['scanline']} (horizontal phase {r['hphase']}, "
                             f"blank {r['hblank']}) has line count {r['rcrcount']}")
    reg = {BXR: [None, None], BYR: [None, None]}
    moo = [None]

    def apply(r):
        if r["reg"] in reg:
            reg[r["reg"]][r["byte"]] = r["value"]
            if r["reg"] == BYR and None not in reg[BYR]:
                moo[0] = (reg[BYR][0] | reg[BYR][1] << 8) & 0x1FF

    for r in recs:
        if before(r):
            apply(r)
    if None in reg[BXR] or None in reg[BYR]:
        raise ValueError("the log does not hold every byte of BXR and BYR before the display")
    out = []
    for y in range(VIEW_H):
        line = [r for r in disp if r["rcrcount"] == y]
        for r in line:
            if r["hphase"] in (HDW_FINAL, HDE, HSW, HDS):
                apply(r)
        moo[0] = (reg[BYR][0] | reg[BYR][1] << 8) & 0x1FF if y == 0 else moo[0] + 1
        yoff = moo[0]
        for r in line:
            if r["hphase"] == HDS_PART2:
                apply(r)
        xoff = (reg[BXR][0] | reg[BXR][1] << 8) & 0x3FF
        for r in line:
            if r["hphase"] in (HDS_PART3, HDW):
                apply(r)
        out.append([xoff % 512, (yoff - y - 1) % 512])
    writes = [(r["rcrcount"], r["hphase"], r["reg"], r["byte"], r["value"]) for r in disp if r["reg"] in (BXR, BYR)]
    return out, writes


def quadrants(stage, step, entry, bat):
    """Section 4's report: for each quadrant of the 64 x 64 table, (room's screen or None, words
    differing from it, best-matching level-map screen, its differing words)."""
    m, s, _, _ = room.background.section_view(stage, step, 0)
    f = dict(zip(room.FIELDS, room.record(s, entry)))
    level = s.map(step)
    screen_of = room.maps.Maps(m)
    block = room.blocks.blocks(m)

    def words(n):
        w = [0] * 1024
        for row, keys in enumerate(screen_of.screen(n)):
            for col, key in enumerate(keys):
                for i, v in enumerate(block[key]):
                    w[(row * 4 + i // 4) * 32 + col * 4 + i % 4] = v
        return w

    laid = {}
    for row in range(f["y_min"], min(f["y_max"], 15) + 1):
        for col in range(f["x_min"], min(f["x_max"], 15) + 1):
            n = level[row * 16 + col] if row * 16 + col < len(level) else 0
            if n:
                laid[(col & 1, row & 1)] = (n, (col, row))
    screens = sorted({n for n in level if n})
    cells = {n: [(i % 16, i // 16) for i, v in enumerate(level) if v == n] for n in screens}
    cache = {n: words(n) for n in screens}
    out = []
    for qy in range(2):
        for qx in range(2):
            q = [bat[(qy * 32 + r) * 64 + qx * 32 + c] for r in range(32) for c in range(32)]
            mine = laid.get((qx, qy))
            differ = sum(a != b for a, b in zip(q, cache[mine[0]])) if mine else sum(1 for a in q if a)
            best = min(screens, key=lambda n: sum(a != b for a, b in zip(q, cache[n])))
            out.append({"quadrant": [qx, qy], "room_screen": mine[0] if mine else None,
                        "room_cell": list(mine[1]) if mine else None, "differ": differ,
                        "best_screen": best, "best_cells": cells[best],
                        "best_differ": sum(a != b for a, b in zip(q, cache[best])), "distinct": len(set(q))})
    return f, out


def show(show_dir, data, m, table):
    """Build the cartridge with the dump's table and the HDMA table, run it: the picture's path."""
    os.makedirs(show_dir, exist_ok=True)
    for name in ("tiles.bin", "palette.bin"):
        shutil.copyfile(os.path.join(data, name), os.path.join(show_dir, name))
    shutil.copyfile(os.path.join(data, "bat.bin"), os.path.join(show_dir, "map.bin"))
    open(os.path.join(show_dir, "hdma.bin"), "wb").write(table)
    with open(os.path.join(show_dir, "meta.json"), "w") as f:
        json.dump({"hofs": m["lines"][0][0], "vofs": m["lines"][0][1]}, f)
        f.write("\n")
    rom = os.path.join(show_dir, "bgshow.sfc")
    with open(LOCK, "w") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        bgcheck.run([os.path.join(TOP, "tools", "snes", "build.py"), "--show", show_dir])
        shutil.copyfile(os.path.join(TOP, "build", "snes", "bgshow.sfc"), rom)
    script = os.path.join(show_dir, "show.txt")
    with open(script, "w") as f:
        f.write(f"wait {bgcheck.FRAMES}\nshot show\n")
    bgcheck.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                 "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                 "--rom", rom, "--script", script, "--out", show_dir])
    return os.path.join(show_dir, "show.ppm")


def main():
    ap = argparse.ArgumentParser(description="prove a raster effect's background bands on bsnes")
    ap.add_argument("stage")
    ap.add_argument("step", type=int)
    ap.add_argument("entry")
    ap.add_argument("base")
    ap.add_argument("--out")
    a = ap.parse_args()
    stage, step, entry, base = int(a.stage, 16), a.step, int(a.entry, 16), a.base
    out = a.out or os.path.join(TOP, "build", "snes", "bandcheck",
                                f"{stage:02X}_{step}_{entry:02X}_{os.path.basename(base)}")
    os.makedirs(out, exist_ok=True)
    name = f"bandcheck {stage:02X} step {step} entry {entry:02X} {os.path.basename(base)}"
    video = open(base + ".video", "rb").read()
    cr, mwr = (struct.unpack_from("<I", video, bgcheck.REGISTERS_AT + 4 * r)[0] for r in (2, 6))
    if not cr & 0x80:
        print(f"{name}: the control register is ${cr:04X}, the background is off: refused")
        return 2
    try:
        m = bands.model(open(base + ".ram", "rb").read())
    except bands.Refused as e:
        print(f"{name}: {e}: refused")
        return 2
    table = bands.hdma(m["lines"])
    result = {"stage": stage, "step": step, "entry": entry, "dumpbase": base, "effect": m["effect"],
              "requested": m["requested"], "line": m["line"], "writes": m["writes"],
              "hdma_entries": (len(table) - 1) // 5, "hdma_bytes": len(table)}
    print(f"{name}: raster effect ${m['effect']:02X} (zRasterEffect ${m['requested']:02X}), MWR ${mwr & 0xFF:02X}, "
          f"control ${cr:04X}: {len(m['writes'])} bands from lines "
          + ", ".join(str(w["first"]) for w in m["writes"])
          + f"; HDMA {result['hdma_entries']} entries, {len(table)} bytes")
    failed = False

    # 2. The band log.
    frames, end_frame = struct.unpack("<QQ", open(base + ".frame", "rb").read())
    shot = base + ".ppm"
    if os.path.exists(base + ".bands"):
        recs = read_log(base + ".bands")
        try:
            frame, satb = picture_frame(recs, end_frame)
            if frame not in (frames, frames + 1):
                print(f"{name}: the bands draw core frame {frame}'s picture, neither shot's "
                      f"({frames}, {frames + 1}): refused")
                return 2
            shot = base + (".ppm" if frame == frames else "_n.ppm")
            logged, writes = log_lines(recs, frame)
        except ValueError as e:
            print(f"{name}: band log: {e}: not checked")
            result["log"] = {"error": str(e)}
            failed = True
        else:
            differ = [y for y in range(VIEW_H) if logged[y] != m["lines"][y]]
            result["log"] = {"picture_frame": frame, "satb": [satb["scanline"], satb["vphase"], satb["rcrcount"]],
                             "shot": os.path.basename(shot), "writes": writes, "lines_differing": differ}
            print(f"{name}: band log: the frame end's SATB write at scanline {satb['scanline']} (line count "
                  f"{satb['rcrcount']}, vertical phase {satb['vphase']}): the bands draw core frame {frame}, "
                  f"{os.path.basename(shot)}; {len(writes)} scroll bytes in its display, at line counts "
                  + ", ".join(str(c) for c in sorted({w[0] for w in writes}))
                  + f" (horizontal phases {sorted({w[1] for w in writes})}); "
                  f"the model's 224 lines against the log's: {len(differ)} differ")
            for y in differ[:10]:
                print(f"  line {y}: the model HOFS {m['lines'][y][0]} VOFS {m['lines'][y][1]}, "
                      f"the log HOFS {logged[y][0]} VOFS {logged[y][1]}")
            failed |= bool(differ)
    else:
        print(f"{name}: no band log ({os.path.basename(base)}.bands): not checked, the picture taken as "
              f"{os.path.basename(shot)}")
        result["log"] = None
        failed = True

    # 3. The picture.
    data = os.path.join(out, "dump")
    sys.stdout.write(bgcheck.run([os.path.join(TOP, "tools", "snes", "assets", "room.py"), f"{stage:02X}", str(step),
                                  f"{entry:02X}", "--from-dump", base, "--bat", "--out", data]))
    meta = json.load(open(os.path.join(data, "meta.json")))
    result.update(palettes=meta["palettes"], tiles=meta["tiles"], table_words=len(meta["extra_words"]))
    if meta["palettes"] > 8:
        print(f"{name}: the table needs {meta['palettes']} palettes, more than the cartridge's 8: not compared")
        result["shown"] = False
        failed = True
    else:
        ppm = show(data + "_show", data, m, table)
        boxes = bgcheck.sprite_boxes(video)
        compared = sum(1 for y in range(VIEW_H) for x in range(VIEW_W) if not piccmp.ignored(boxes, x, y))
        bad = piccmp.compare(piccmp.pce_levels(shot), piccmp.snes_levels(ppm), 3, 0, VIEW_H, boxes)
        result.update(shown=True, shot=os.path.basename(shot), compared=compared, differ=len(bad),
                      first=[list(b[:2]) for b in bad[:10]])
        print(f"{name}: {os.path.basename(shot)} against the cartridge: {compared} pixels compared, {len(bad)} differ"
              + (" in columns %d-%d, rows %d-%d" % (min(b[0] for b in bad), max(b[0] for b in bad),
                                                   min(b[1] for b in bad), max(b[1] for b in bad)) if bad else ""))
        failed |= bool(bad) or not compared

    # 4. The report: the dump's table against room.py's layout from the disc.
    d = open(base + ".video", "rb").read()
    bat = [d[2 * i] | d[2 * i + 1] << 8 for i in range(4096)]
    rec, quads = quadrants(stage, step, entry, bat)
    result["table_report"] = quads
    for q in quads:
        laid = (f"room.py lays screen {q['room_screen']} (cell {tuple(q['room_cell'])}) there: {q['differ']} of "
                f"1024 words differ" if q["room_screen"] else f"room.py lays nothing there: {q['differ']} words not 0")
        print(f"{name}: table quadrant {tuple(q['quadrant'])} ({q['distinct']} distinct words): {laid}; "
              f"best match the level map's screen {q['best_screen']} (cells "
              + ", ".join(str(tuple(c)) for c in q["best_cells"]) + f"), {q['best_differ']} differ")
    with open(os.path.join(out, "result.json"), "w") as f:
        json.dump(result, f, indent=1)
        f.write("\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
