#!/usr/bin/env python3
"""filmdata.py -- the film test cartridge's data (snes/test/filmshow.s), made on the host from a film
of the original (film.py) and its sprite plan (objplan.py).

    python3 tools/snes/assets/filmdata.py RUN_DIR PLAN_DIR --out DIR

RUN_DIR is the film (tools/snes/scripts/pce/film_00.txt); PLAN_DIR is objplan.py's output for it.
Writes into DIR film.bin (the data, placed at ROM offset $10000), film.inc (its constants for the
cartridge), the background's conversion (DIR/bg, room.py's), and filmdata.json. What is done:

1. The background. The film's first frame as a dump (DIR/first.video: its video memory, sprite
   table, colours and registers as the core frame began, the layout measure's `dump` writes) is
   converted by room.py 00 0 00 --from-dump --bat, as bandcheck.py converts a dump: the whole 64 by
   64 table, laid as the SNES's map, at VRAM $1000, tiles at $0000 (at most 256). Checked on every
   frame: the table and the pattern words of the tiles it names are the first frame's (objplan.py
   counts the frames whose background is written during the display; none may be).

2. The colours, every frame. The background's 128: room.py packs by palette entry, so each SNES
   position holds one PC Engine entry (meta.json snes_to_pce); a frame's colours are the film's as
   its display starts (every colour write before scanline 17 applied, objplan.py's rule), put
   through that map by background.snes_colour, the backdrop (SNES colour 0) from entry 0. Checked:
   on the first frame this is room.py's palette.bin. The sprites' 128 are objplan.py's.

3. The scroll by line, every frame: bands.py's model from the base RAM of the frame end whose bands
   draw the frame's display (bandcheck.py's rule: a frame end whose SATB write is in a display or
   before one draws that display; one in the blank after a display draws the next). A core frame
   with no frame end (the original's slow frames) is drawn by the bands of the game frame still
   running through it, whose frame end comes after: that frame end's RAM is taken (the log check
   below is what shows this right), as one HDMA table (bands.hdma). Checked on every frame
   against the band log of the film, replayed as bandcheck.log_lines replays it (records of the
   core frame before and of the frame's own): the 224 lines must be equal.

4. The layout of film.bin, offset b at ROM offset $10000 + b, which the S-CPU sees at $C1:0000 + b:
   the frame table first (16 bytes a frame: OAM source, colour source, HDMA table, each a long
   address; OBSEL; the load list's address and bank), then the tiles, the map, the first frame's
   streamed table (objplan's ring0.bin), the three horse tables, then the distinct sprite tables
   (544 bytes), colour sets (512), HDMA tables and load bytes, none crossing a 64 KB bank (a DMA's
   source stays in its bank). The load lists (costs.s's form: VRAM word address, source long,
   count, 7 bytes a run, then $FFFF) go after the rest and not before ROM offset $200000, from which the S-CPU also sees the ROM at
   $80:8000 on, 32 KB a bank with the ports (LoadCells reads them through the data bank), none
   crossing a 32 KB bank. At most 4 MB in all.

Exit 1 when a check fails.
"""
import argparse
import json
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import background  # noqa: E402
import bands  # noqa: E402
import film  # noqa: E402
import objplan  # noqa: E402

TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ROM_AT = 0x10000                # film.bin's ROM offset
LISTS_AT = 0x200000             # the lists' ROM offsets start here (seen at $80:8000)
ROM_SIZE = 0x400000
ENTRY = 16
SATB = 19


class Rom:
    """film.bin as it is laid: data put at the end, kept inside a bank of `bank` bytes."""

    def __init__(self):
        self.b = bytearray()

    def put(self, data, bank=0x10000):
        at = ROM_AT + len(self.b)
        if bank and at // bank != (at + len(data) - 1) // bank:
            self.b += b"\xff" * (bank - at % bank)
            at = ROM_AT + len(self.b)
        self.b += data
        return at

    def to(self, offset):
        if ROM_AT + len(self.b) > offset:
            raise SystemExit(f"filmdata: the data reach ROM offset ${ROM_AT + len(self.b):06X}, past ${offset:06X}")
        self.b += b"\xff" * (offset - ROM_AT - len(self.b))


def long_hi(offset):
    """The S-CPU's long address of a ROM offset in banks $C0-$FF."""
    return 0xC00000 + offset


def long_lo(offset):
    """The S-CPU's long address of a ROM offset of 2 MB or more in banks $80-$BF ($8000-$FFFF)."""
    o = offset - 0x200000
    return (0x80 + o // 0x8000) << 16 | 0x8000 + o % 0x8000


def read_plan(plan_dir, n):
    """plan.bin's records: (core frame, OBSEL, OAM, sprite colours, loads)."""
    d = open(os.path.join(plan_dir, "plan.bin"), "rb").read()
    at, out = 0, []
    for _ in range(n):
        frame, obsel = struct.unpack_from("<IB", d, at)
        oam = d[at + 5:at + 5 + 544]
        cg = d[at + 549:at + 549 + 256]
        (nl,) = struct.unpack_from("<B", d, at + 805)
        loads = [struct.unpack_from("<HIH", d, at + 806 + 8 * i) for i in range(nl)]
        at += 806 + 8 * nl
        out.append((frame, obsel, oam, cg, loads))
    if at != len(d):
        raise SystemExit("filmdata: plan.bin has more records than plan.json")
    return out


def main():
    ap = argparse.ArgumentParser(description="the film test cartridge's data")
    ap.add_argument("run")
    ap.add_argument("plan")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    plan = json.load(open(os.path.join(a.plan, "plan.json")))
    cols = plan["per_frame_columns"]
    records = [row[cols.index("record")] for row in plan["per_frame"]]
    plan_frames = read_plan(a.plan, len(records))
    want = set(records)
    import bandcheck  # noqa: E402 (tools/snes)
    report = {"frames": len(records)}
    failed = []

    # Walk the film: per frame, its colours as its display starts, its band model and its band log.
    colours, models, log_bad, firstrec = [], [], [], None
    pending, slow = [], []

    def resolve(k, ri, logged, source):
        m = bands.model(bytes(32 * 8192) + source["zp"] + bytes(8))
        models[k] = m
        if logged is not None and logged != m["lines"]:
            log_bad.append([ri, sum(x != y for x, y in zip(logged, m["lines"]))])
    prev = None
    ends_before = []                # (record, end, its SATB record) in order
    for r in film.records(a.run):
        sat_recs = [b for b in r["bands"] if b["reg"] == SATB and b["byte"] == 1]
        if r["index"] in want:
            if firstrec is None:
                firstrec = r
                body = bytearray()
                body += b"".join(w.to_bytes(2, "little") for w in r["vram"])
                body += b"".join(w.to_bytes(2, "little") for e in r["sat"] for w in e)
                body += b"".join(w.to_bytes(2, "little") for w in r["pal"])
                body += b"".join(struct.pack("<I", v) for v in r["regs"])
                open(os.path.join(a.out, "first.video"), "wb").write(body)
            base = objplan.grid(r)
            pal = list(r["pal"])
            for kind, addr, value, clock in r["writes"]:
                if kind in (1, 2):
                    _, _, li = objplan.where(clock, base)
                    if li < objplan.index_of(objplan.DISPLAY[0]):
                        pal[addr] = (pal[addr] & 0x100) | value if kind == 1 else (pal[addr] & 0xFF) | (value & 1) << 8
            colours.append(pal)
            # Which frame end's bands draw this display (bandcheck.picture_frame's rule).
            source = None
            for e, srec in zip(r["ends"], sat_recs):
                if srec["vphase"] == bandcheck.VDW or srec["scanline"] >= bandcheck.FRAME_START or srec["scanline"] < bandcheck.FIRST_ROW_SCANLINE:
                    source = e
            if source is None and ends_before:
                rec, e, srec = ends_before[-1]
                if rec == r["index"] - 1 and srec is not None and bandcheck.BLANK_FROM <= srec["scanline"] < bandcheck.FRAME_START:
                    source = e
            logged = None
            try:
                logged, _ = bandcheck.log_lines(prev["bands"] + r["bands"], r["frame"])
            except ValueError as ex:
                log_bad.append([r["index"], str(ex)])
            models.append(None)
            if source is None:
                pending.append((len(models) - 1, r["index"], logged))      # the next frame end's
            else:
                resolve(len(models) - 1, r["index"], logged, source)
        if r["ends"]:
            for k, ri, logged in pending:
                resolve(k, ri, logged, r["ends"][0])
                slow.append(ri)
            pending.clear()
        for e, srec in zip(r["ends"], sat_recs + [None] * len(r["ends"])):
            ends_before.append((r["index"], e, srec))
        prev = {"bands": r["bands"]}
    if pending or None in models:
        raise SystemExit("filmdata: a frame has no frame end to take its bands from")
    report["band_model_against_the_log"] = {"frames": len(models), "differ": log_bad[:20], "differ_count": len(log_bad),
                                            "frames_with_no_frame_end_drawn_by_the_next": slow}
    if log_bad:
        failed.append("the band model against the log")

    # 1. The background.
    bg = os.path.join(a.out, "bg")
    r = subprocess.run([sys.executable, os.path.join(HERE, "room.py"), "00", "0", "00", "--from-dump",
                        os.path.join(a.out, "first"), "--bat", "--out", bg], capture_output=True, text=True, timeout=600)
    if r.returncode:
        raise SystemExit("filmdata: room.py failed\n" + r.stdout + r.stderr)
    meta = json.load(open(os.path.join(bg, "meta.json")))
    tiles = open(os.path.join(bg, "tiles.bin"), "rb").read()
    bat = open(os.path.join(bg, "bat.bin"), "rb").read()
    if len(tiles) > 8192 or meta["palettes"] > 8 or len(bat) != 8192:
        raise SystemExit(f"filmdata: the background needs {len(tiles) // 32} tiles and {meta['palettes']} palettes")
    report["background"] = {"tiles": len(tiles) // 32, "palettes": meta["palettes"], "room": r.stdout.strip(),
                            "frames_with_background_writes_during_the_display": plan["background"]["frames_with_background_writes_during_the_display"],
                            "distinct_states_with_colours": plan["background"]["distinct_states"]}
    if plan["background"]["frames_with_background_writes_during_the_display"]:
        failed.append("background written during a display")

    def bg_cgram(pal):
        out = [0] * 128
        out[0] = background.snes_colour(pal[0])
        for k, positions in enumerate(meta["snes_to_pce"][:8]):
            for j, e in enumerate(positions):
                if j and e is not None:
                    out[k * 16 + j] = background.snes_colour(pal[e[0] * 16 + e[1]])
        return out
    first_bg = b"".join(w.to_bytes(2, "little") for w in bg_cgram(colours[0]))
    report["first_frame_colours_equal_room_palette"] = first_bg == open(os.path.join(bg, "palette.bin"), "rb").read()[:256]
    if not report["first_frame_colours_equal_room_palette"]:
        failed.append("the first frame's background colours are not room.py's")

    # 4. The layout.
    rom = Rom()
    n = len(records)
    rom.put(bytes(ENTRY * n), bank=None)       # read 16 bytes at a time: no entry crosses a bank
    tiles_at = rom.put(tiles)
    map_at = rom.put(bat)
    ring_at = rom.put(open(os.path.join(a.plan, "ring0.bin"), "rb").read())
    horses_at = rom.put(open(os.path.join(a.plan, "horses.bin"), "rb").read())
    cells = open(os.path.join(a.plan, "cells.bin"), "rb").read()
    oams, cgs, hdmas = {}, {}, {}
    entries, lists = [], []
    for i, (frame, obsel, oam, cg, loads) in enumerate(plan_frames):
        if oam not in oams:
            oams[oam] = rom.put(oam)
        c = b"".join(w.to_bytes(2, "little") for w in bg_cgram(colours[i])) + cg
        if c not in cgs:
            cgs[c] = rom.put(c)
        t = bands.hdma(models[i]["lines"])
        if t not in hdmas:
            hdmas[t] = rom.put(t)
        runs = b""
        for vaddr, off, size in loads:
            src = rom.put(cells[off:off + size])
            runs += struct.pack("<H", vaddr) + long_hi(src).to_bytes(3, "little") + struct.pack("<H", size)
        lists.append(runs + b"\xff\xff")
        entries.append((oams[oam], cgs[c], hdmas[t], obsel))
    if ROM_AT + len(rom.b) < LISTS_AT:
        rom.to(LISTS_AT)
    placed = {}
    table = bytearray()
    for (oam_at, cg_at, hd_at, obsel), lst in zip(entries, lists):
        if lst not in placed:
            placed[lst] = rom.put(lst, bank=0x8000)
        lo = long_lo(placed[lst])
        table += (long_hi(oam_at).to_bytes(3, "little") + long_hi(cg_at).to_bytes(3, "little")
                  + long_hi(hd_at).to_bytes(3, "little") + bytes((obsel,)) + (lo & 0xFFFF).to_bytes(2, "little")
                  + bytes((lo >> 16, 0, 0, 0)))
    rom.b[0:len(table)] = table
    if ROM_AT + len(rom.b) > ROM_SIZE:
        raise SystemExit(f"filmdata: {ROM_AT + len(rom.b)} bytes, more than the 4 MB the SA-1 shows at once")
    open(os.path.join(a.out, "film.bin"), "wb").write(rom.b)
    with open(os.path.join(a.out, "film.inc"), "w") as f:
        f.write(f"; Made by tools/snes/assets/filmdata.py from {os.path.relpath(a.run, TOP)} and {os.path.relpath(a.plan, TOP)}.\n"
                f"FILM_FRAMES = {n}\nFILM_TABLE = ${long_hi(ROM_AT):06X}\n"
                f"FILM_TILES = ${long_hi(tiles_at):06X}\nFILM_TILES_SIZE = ${len(tiles):04X}\n"
                f"FILM_MAP = ${long_hi(map_at):06X}\nFILM_RING0 = ${long_hi(ring_at):06X}\n"
                f"FILM_HORSES = ${long_hi(horses_at):06X}\n")
    report.update(rom_bytes=ROM_AT + len(rom.b), sprite_tables=len(oams), colour_sets=len(cgs), hdma_tables=len(hdmas),
                  lists=len(placed), failed=failed)
    with open(os.path.join(a.out, "filmdata.json"), "w") as f:
        json.dump(report, f, indent=1)
        f.write("\n")
    print(f"filmdata: {n} frames; band model against the log: {len(log_bad)} frames differ; background "
          f"{report['background']['tiles']} tiles, {report['background']['palettes']} palettes, first frame's colours "
          f"room.py's: {report['first_frame_colours_equal_room_palette']}; {len(oams)} sprite tables, {len(cgs)} colour "
          f"sets, {len(hdmas)} HDMA tables, {len(placed)} load lists; {report['rom_bytes']} bytes of ROM; failed: {failed or 'nothing'}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
