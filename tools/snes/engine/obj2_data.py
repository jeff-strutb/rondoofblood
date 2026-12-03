#!/usr/bin/env python3
"""obj2_data.py -- build-time helpers of the obj2_ work, used by obj_build.py (snes/engine/obj2_NOTES.txt):

  copy_entries(memory)   the VRAM-to-VRAM copy lists of the list channels (kind 3) of an image: [(list, source word, destination word, words)]
  old_card()             the old System Card's mini-game: its two VRAM images, its frame table, its constants
  analyse(...)           the per-profile bound on the cells that must become available in one frame, from the disc's frame and list tables
"""
import glob
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
SECTOR = 2048


# ---- the copy lists (list channel kind 3) --------------------------------------------------------------------------------------------------------
def _tables():
    tabs = set()
    for f in glob.glob(os.path.join(TOP, "asm", "rondo", "*", "*.s")):
        for m in re.finditer(r"ChannelCopyLists\w* = \$([0-9A-F]{4})", open(f).read()):
            tabs.add(int(m.group(1), 16))
    return sorted(tabs)


_TABS = None


def copy_entries(memory):
    """The copy entries of every copy-list table whose runner code is in the image: the runner reads its table with `lda table,y / sta ListWordLo,x`
    (B9 lo hi 9D) in its first bytes. Entries: op 1 = (source hi, destination hi, nibbles, count), op >= 3 = (source lo, hi, destination lo, hi, count)."""
    global _TABS
    if _TABS is None:
        _TABS = _tables()
    found = []
    seen = set()
    for b, mem in memory.bank.items():
        for t in _TABS:
            for off in range(0x18, 0x90):
                if mem[off] == 0xB9 and mem[off + 1] == (t & 255) and mem[off + 2] == (t >> 8) and mem[off + 3] == 0x9D:
                    if (b, t) in seen:
                        continue
                    seen.add((b, t))
                    base = t & 0x1FFF
                    first = mem[base] | mem[base + 1] << 8
                    n = (first - t) // 2
                    if n <= 0 or n > 64:
                        continue
                    for k in range(n):
                        p = (mem[base + 2 * k] | mem[base + 2 * k + 1] << 8) & 0x1FFF
                        count = 0
                        while p < 8186 and count < 60:
                            op = mem[p]
                            count += 1
                            if op & 0x80:
                                break
                            if op == 0:
                                p += 2
                            elif op == 1:
                                nib = mem[p + 3]
                                found.append((k, mem[p + 1] << 8 | (nib & 0xF0), mem[p + 2] << 8 | ((nib & 0x0F) << 4), mem[p + 4]))
                                p += 5
                            elif op == 2:
                                break
                            else:
                                found.append((k, mem[p + 1] | mem[p + 2] << 8, mem[p + 3] | mem[p + 4] << 8, mem[p + 5]))
                                p += 6
    return found


def copy_cells(memory):
    """The copy entries that move whole sprite cells (source, destination, count all multiples of 64 words): (source cell, destination cell, cells)."""
    out = []
    for k, src, dst, n in copy_entries(memory):
        if n and n % 64 == 0 and src % 64 == 0 and dst % 64 == 0:
            out.append((src >> 6, dst >> 6, n >> 6))
    return out


# ---- the old System Card's program -------------------------------------------------------------------------------------------------------------
OLD_FIRST_SECTOR = 0x23
OLD_SECTORS = 20
OLD_BASE = 0x4000
OLD_FRAMES = 0x4C9D
OLD_MIRROR = 0x4453
OLD_IMAGES = (0x7FDF, 0x5FDF)           # the title's and the player screen's tiles: 8 KB each, TIA to the VDC's data port from VRAM word 0


def old_card():
    """(program bytes by logical address, [two VRAM word lists of 4096], frames list (frame 0 = none), (mirror16, mirror32), (xmin16, xmin32))."""
    raw = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    prog = raw[OLD_FIRST_SECTOR * SECTOR:(OLD_FIRST_SECTOR + OLD_SECTORS) * SECTOR]

    def at(a, n=1):
        return prog[a - OLD_BASE:a - OLD_BASE + n]

    images = []
    for src in OLD_IMAGES:
        d = at(src, 8192)
        images.append([d[i] | d[i + 1] << 8 for i in range(0, 8192, 2)])
    ptrs = []
    for f in range(256):
        a = OLD_FRAMES + 2 * f
        ptrs.append(prog[a - OLD_BASE] | prog[a - OLD_BASE + 1] << 8)
    lo = min(p for p in ptrs if p > OLD_FRAMES + 2)
    nframes = (lo - OLD_FRAMES) // 2
    frames = [[]]
    for f in range(1, nframes):
        p = ptrs[f]
        n = prog[p - OLD_BASE]
        parts = []
        for k in range(n):
            q = p + 1 + 5 * k - OLD_BASE
            flags, dy, dx, pat, pattr = prog[q:q + 5]
            parts.append((flags, dy, dx, pat, pattr))
        frames.append(parts)
    m = at(OLD_MIRROR, 4)
    return prog, images, frames, (m[0], m[1]), (m[2], m[3])


# ---- the bound -----------------------------------------------------------------------------------------------------------------------------------
BLANK_CELLS = 3             # cells one blank takes (ENG_UNITS_OBJ 765 units, two records of 125 each a cell: ENGINE.md section 5)
AHEAD_CELLS = 3             # of them the event load-ahead may take (obj2_ahead.inc OA_CAP): the frame's own needs go first, the budget is the bound


def frame_cells(frames, set_cells_of_frame):
    out = []
    for parts in frames:
        out.append(set_cells_of_frame(parts))
    return out


def analyse(rows):
    """rows: list of dicts per profile: name, method inputs. Returns the text of the bounds table and the OPEN lines."""
    lines = []
    openl = []
    for r in rows:
        lines.append(r["name"] + ": " + r["text"])
        openl += r.get("open", [])
    return lines, openl
