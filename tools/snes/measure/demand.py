#!/usr/bin/env python3
"""demand.py -- read a run's demand.bin: what the original asks of the picture, a game frame at a time.

tools/snes/measure/measure.c writes OUT/demand.bin, one record a game frame, made at the game's own
frame end (when it asks the VDC to copy its sprite table). The layout is in measure.c's head
comment; this module reads it:

    import demand
    for r in demand.records("build/snes/measure/stage_00"):
        ...

Each record is a dict:

    frame, tick, mode     the core's frame, zFrameTick, zGameMode
    cr, dw, dh            the VDC's control register; the picture's width and height
    bat_w, pat_w, vdma_w  VRAM words written since the previous record: into the BAT and elsewhere
                          through the port, and copied by the VDC's VRAM-to-VRAM DMA
    written               the set of cells (64-word blocks, 0-511) written since the previous record
    sat                   the 64 entries of the sprite table just written, each (y, x, pattern, attr)
    hashes                the 64-bit hashes of the cells of the entries whose box meets the picture,
                          in table order (see uses())

Run as a script on a run's directory, it prints a summary:

    python3 tools/snes/measure/demand.py build/snes/measure/stage_00

records; records with the display's sprites on (CR bit 6); the most distinct cells used in one
(by cell number, and by content, blank cells left out); the most cells written in one; and for
c = 0 to 40 the (frame, line) pairs, over each sprites-on record's picture lines, covered by
exactly c 16-pixel sprite columns (a 32-wide sprite counts 2). For that count a sprite is its
box, from the table alone, and only sprites with at least one cell that is not blank are counted
(a blank cell's hash is that of 64 zero words); a sprite reaching past the picture's left or
right edge counts whole.
"""
import os
import struct
import sys

MAGIC = b"RONDODMD"
VERSION = 1
FIXED = struct.Struct("<IBBHHHIII64sBH")


def fnv(words):
    """hash_words in measure.c: 64-bit FNV-1a over 16-bit words."""
    h = 1469598103934665603
    for w in words:
        h = ((h ^ w) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


BLANK = fnv([0] * 64)


def box(entry):
    """An entry's box and cells, as measure.c's picture() reads it: (x, y, w, h, [cell, ...]),
    with x and y as the VDC's (the picture starts at x 32, y 64)."""
    y, x, p, at = entry[0] & 0x3FF, entry[1] & 0x3FF, (entry[2] >> 1) & 0x3FF, entry[3]
    w = 32 if at & 0x100 else 16
    cgy = (at >> 12) & 3
    h = 16 if cgy == 0 else 32 if cgy == 1 else 64
    if w == 32:
        p &= ~1
    if h == 32:
        p &= ~2
    elif h == 64:
        p &= ~6
    cells = [(p + cx + cy * 2) & 0x3FF for cy in range(h // 16) for cx in range(w // 16)]
    return x, y, w, h, cells


def meets(x, y, w, h, dw, dh):
    """The test picture() makes: the box meets the picture."""
    return not (x + w <= 32 or x >= 32 + dw or y + h <= 64 or y >= 64 + dh)


def uses(r):
    """The record's sprites that meet the picture, in table order, each with its cells' hashes:
    [(index, x, y, w, h, [(cell, hash), ...]), ...], the hashes taken from r["hashes"] in order."""
    out, k = [], 0
    for i, e in enumerate(r["sat"]):
        x, y, w, h, cells = box(e)
        if not meets(x, y, w, h, r["dw"], r["dh"]):
            continue
        out.append((i, x, y, w, h, list(zip(cells, r["hashes"][k:k + len(cells)]))))
        k += len(cells)
    if k != len(r["hashes"]):
        raise ValueError(f"frame {r['frame']}: {len(r['hashes'])} hashes for {k} cells")
    return out


def records(run_dir):
    """The records of OUT/demand.bin in run_dir, as dicts, in order."""
    with open(os.path.join(run_dir, "demand.bin"), "rb") as f:
        data = f.read()
    if data[:8] != MAGIC:
        raise ValueError("not a demand.bin")
    version, fixed, n = struct.unpack_from("<HHH", data, 8)
    if version != VERSION or fixed != FIXED.size:
        raise ValueError(f"demand.bin version {version}, record {fixed} bytes; this reader knows {VERSION}, {FIXED.size}")
    at = 14 + n
    while at < len(data):
        (frame, tick, mode, cr, dw, dh, bat_w, pat_w, vdma_w, written, nsat, nhash) = FIXED.unpack_from(data, at)
        at += FIXED.size
        sat = list(struct.unpack_from(f"<{4 * nsat}H", data, at))
        at += 8 * nsat
        hashes = list(struct.unpack_from(f"<{nhash}Q", data, at))
        at += 8 * nhash
        sat += [0] * (256 - len(sat))
        yield {
            "frame": frame, "tick": tick, "mode": mode, "cr": cr, "dw": dw, "dh": dh,
            "bat_w": bat_w, "pat_w": pat_w, "vdma_w": vdma_w,
            "written": {c for c in range(512) if written[c >> 3] >> (c & 7) & 1},
            "sat": [tuple(sat[4 * i:4 * i + 4]) for i in range(64)],
            "hashes": hashes,
        }


def summary(run_dir):
    n = on = 0
    most_cells = most_contents = most_written = 0
    at_cells = at_contents = at_written = None
    vdma = 0
    cover = [0] * 42                # 0..40, then over 40
    for r in records(run_dir):
        n += 1
        vdma += r["vdma_w"]
        if len(r["written"]) > most_written:
            most_written, at_written = len(r["written"]), r["frame"]
        if not r["cr"] & 0x40:
            continue
        on += 1
        used = uses(r)
        cells = {c for *_, cs in used for c, _ in cs}
        contents = {hh for *_, cs in used for _, hh in cs if hh not in (BLANK, 0)}
        if len(cells) > most_cells:
            most_cells, at_cells = len(cells), r["frame"]
        if len(contents) > most_contents:
            most_contents, at_contents = len(contents), r["frame"]
        dh = r["dh"]
        lines = [0] * (dh + 1)
        for _, x, y, w, h, cs in used:
            if all(hh in (BLANK, 0) for _, hh in cs):
                continue
            top, bottom = max(y - 64, 0), min(y - 64 + h, dh)
            lines[top] += w // 16
            lines[bottom] -= w // 16
        c = 0
        for line in range(dh):
            c += lines[line]
            cover[min(c, 41)] += 1
    name = os.path.basename(os.path.normpath(run_dir))
    print(f"{name}: {n} records, {on} with the display's sprites on")
    print(f"{name}: most distinct cells used in a frame: {most_cells} by cell number (frame {at_cells}),"
          f" {most_contents} by content, blank left out (frame {at_contents})")
    print(f"{name}: most cells written in a frame: {most_written} (frame {at_written});"
          f" words copied by the VDC's own DMA in the run: {vdma}")
    print(f"{name}: (frame, line) pairs by the 16-pixel sprite columns covering the line:")
    print(f"{name}: " + " ".join(f"{c}:{cover[c]}" for c in range(41)) + f" over-40:{cover[41]}")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for d in sys.argv[1:]:
        summary(d)
    return 0


if __name__ == "__main__":
    sys.exit(main())
