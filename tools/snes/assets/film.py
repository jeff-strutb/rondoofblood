#!/usr/bin/env python3
"""film.py -- read a film of tools/snes/measure (`film on`): OUT/film.bin and OUT/film.pic.

The layout is in measure.c's head comment. One record a core frame; a core frame holds one whole
display of the game's picture. This module reads the records in order and keeps the video memory
whole (each record carries only the 64-word cells that changed since the one before):

    import film
    for r in film.records("build/snes/measure/film_00"):
        ...

Each record is a dict:

    index                 its place in the film, from 0
    frame                 `frames` after the core frame ran (a `shot` then would be r's picture)
    clock0, clock1        the core's master clock as the core frame began and ended
    w, h                  the picture's size
    sat                   the VDC's own sprite table as the core frame began, 64 entries of
                          (y, x, pattern, attribute): the table its display draws
    pal                   the 512 colours as the core frame began (9 bits each)
    regs                  the 19 VDC registers of the core's video snapshot then
    vram                  the 65,536 words of video memory then (a list shared with the reader's
                          state: copy it to keep it past the next record)
    changed               the cells (64-word blocks, 0-1023) that differ from the record before
    writes                [(kind, address, value, clock after clock0)]: kind 0 a VRAM word written
                          through the VDC's port, 1 and 2 a colour's low and high byte written through
                          the VCE's port, 3 a start of the VDC's VRAM-to-VRAM DMA, 4 the SATB ask
    bands                 the band log's records of the core frame, each a dict as bands.csv's
                          columns, with "clock" after clock0
    ends                  the game's frame ends in the core frame: [{"frame", "zp" (base RAM
                          $2000-$3FFF, 8,192 bytes), "table" (VRAM $1000-$10FF, the table the game
                          has just written, 64 entries of 4 words), "emit" [(slot, first entry)]}]
    pic_at                where the picture's bytes start in film.pic (w * h * 3 bytes)

picture(run_dir, r) reads a record's picture as bytes.
"""
import os
import struct

MAGIC, PIC_MAGIC = b"RONDOFLM", b"RONDOPIC"
VERSION = 1
BAND_FIELDS = ("run", "scanline", "hblank", "hcount", "vphase", "rcrcount", "hphase", "hphasecount", "reg", "byte", "value")


def records(run_dir):
    """The film's records, in order (see the module's comment)."""
    data = open(os.path.join(run_dir, "film.bin"), "rb").read()
    if data[:8] != MAGIC or struct.unpack_from("<H", data, 8)[0] != VERSION:
        raise ValueError(f"{run_dir}/film.bin is not a film of version {VERSION}")
    at, index, pic_at = 10, 0, len(PIC_MAGIC)
    vram = [0] * 65536
    while at < len(data):
        frame, clock0, clock1, w, h = struct.unpack_from("<IQQHH", data, at)
        at += 24
        sat = struct.unpack_from("<256H", data, at)
        pal = struct.unpack_from("<512H", data, at + 512)
        regs = struct.unpack_from("<19I", data, at + 1536)
        at += 512 + 1024 + 76
        (ncells,) = struct.unpack_from("<H", data, at)
        at += 2
        changed = []
        for _ in range(ncells):
            (cell,) = struct.unpack_from("<H", data, at)
            vram[64 * cell:64 * cell + 64] = struct.unpack_from("<64H", data, at + 2)
            changed.append(cell)
            at += 130
        if index == 0 and ncells != 1024:
            raise ValueError(f"{run_dir}/film.bin: the first record holds {ncells} cells, not the whole memory")
        (nw,) = struct.unpack_from("<I", data, at)
        at += 4
        writes = [struct.unpack_from("<BHHI", data, at + 9 * i) for i in range(nw)]
        at += 9 * nw
        (nb,) = struct.unpack_from("<H", data, at)
        at += 2
        bands = []
        for i in range(nb):
            v = struct.unpack_from("<11iQ", data, at + 52 * i)
            b = dict(zip(BAND_FIELDS, v[:11]))
            b["clock"] = v[11]
            bands.append(b)
        at += 52 * nb
        ends = []
        (ne,) = struct.unpack_from("<B", data, at)
        at += 1
        for _ in range(ne):
            (ef,) = struct.unpack_from("<I", data, at)
            zp = data[at + 4:at + 4 + 8192]
            table = struct.unpack_from("<256H", data, at + 4 + 8192)
            at += 4 + 8192 + 512
            (nemit,) = struct.unpack_from("<B", data, at)
            at += 1
            emit = [struct.unpack_from("<BH", data, at + 3 * i) for i in range(nemit)]
            at += 3 * nemit
            ends.append({"frame": ef, "zp": zp, "table": [tuple(table[4 * i:4 * i + 4]) for i in range(64)], "emit": emit})
        yield {"index": index, "frame": frame, "clock0": clock0, "clock1": clock1, "w": w, "h": h,
               "sat": [tuple(sat[4 * i:4 * i + 4]) for i in range(64)], "pal": pal, "regs": regs,
               "vram": vram, "changed": changed, "writes": writes, "bands": bands, "ends": ends,
               "pic_at": pic_at}
        pic_at += w * h * 3
        index += 1


def picture(run_dir, r, f=None):
    """Record r's picture: (w, h, bytes of w * h * 3)."""
    own = f is None
    f = f or open(os.path.join(run_dir, "film.pic"), "rb")
    try:
        if own:
            if f.read(8) != PIC_MAGIC:
                raise ValueError(f"{run_dir}/film.pic is not a film's pictures")
        f.seek(r["pic_at"])
        body = f.read(r["w"] * r["h"] * 3)
    finally:
        if own:
            f.close()
    if len(body) != r["w"] * r["h"] * 3:
        raise ValueError(f"{run_dir}/film.pic is short at record {r['index']}")
    return r["w"], r["h"], body
