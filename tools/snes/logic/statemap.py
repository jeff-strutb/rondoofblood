#!/usr/bin/env python3
"""statemap.py -- the port's state layout (snes/game/state.map), read and checked; and its include for the
assembler.

    python3 tools/snes/logic/statemap.py        checks the map and writes build/snes/logic/gen/state.inc

What is checked: every line parses; every ORIGINAL is a base RAM address ($2000-$3FFF, from
asm/rondo/include/ram.inc or $hex); no original byte is placed twice; no two native ranges overlap; every
native byte is in a state region (STATE_REGIONS). state.inc gets NAME = address for every line and, for
each other ram.inc name whose address is inside a byte or byte[N] line's original bytes, the same name as
an alias at the corresponding native address (OBJ_ANIMATION is OBJ_WORK_A's bytes, so OBJ_ANIMATION =
OBJ_WORK_A). A name inside a word[N] line's bytes gets no alias: its stride is not the original's, and the
code names the word.

As a module: Map().native[o] is the native address of base RAM offset o (o = address - $2000), for every
placed byte; Map().original is the reverse; Map().none the offsets the map says are not state ("NAME - none
ORIGINAL": a mirror of PC Engine hardware, which the port does not have).
"""
import os
import re
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
MAP = os.path.join(TOP, "snes", "game", "state.map")
RAM = os.path.join(TOP, "asm", "rondo", "include", "ram.inc")
GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
STATE_REGIONS = ((0x3000, 0x3700), (0x6100, 0x8000))     # internal RAM below the stack; BW-RAM past its first page
STACK_PAGE = range(0x100, 0x200)                         # the original's stack page, as base RAM offsets


def ram_names():
    """ram.inc's names of base RAM, as addresses: a value below $100 is a zero-page name ($2000 + it), except
    the video chips' ports (VDC_, VCE_), which are not RAM."""
    names = {}
    for ln in open(RAM):
        m = re.match(r"(\w+)\s*=\s*\$([0-9A-Fa-f]+)", ln)
        if m and not m.group(1).startswith(("VDC_", "VCE_")):
            v = int(m.group(2), 16)
            names[m.group(1)] = v + 0x2000 if v < 0x100 else v
    return names


def map_files():
    """snes/game/state.map, then every snes/game/map.d/*.map in name order: one table in fragments."""
    d = os.path.join(TOP, "snes", "game", "map.d")
    return [MAP] + (sorted(os.path.join(d, f) for f in os.listdir(d) if f.endswith(".map")) if os.path.isdir(d) else [])


def pending_files():
    """snes/game/pending.inc, then every snes/game/pending.d/*.inc in name order."""
    d = os.path.join(TOP, "snes", "game", "pending.d")
    return [os.path.join(TOP, "snes", "game", "pending.inc")] + (
        sorted(os.path.join(d, f) for f in os.listdir(d) if f.endswith(".inc")) if os.path.isdir(d) else [])


def pending():
    """Every pending name in order (stub numbers are places from 1) and {alias: name}; a name twice fails."""
    names, alias = [], {}
    for path in pending_files():
        for ln in open(path):
            m = re.match(r'PENDING\s+(\w+)\s*,\s*"[^"]*"\s*((?:,\s*\w+\s*)*)$', ln.strip())
            if m:
                if m.group(1) in names:
                    raise ValueError(f"{os.path.relpath(path, TOP)}: {m.group(1)} is pending twice")
                names.append(m.group(1))
                for a in re.findall(r"\w+", m.group(2)):
                    alias[a] = m.group(1)
    return names, alias


class Map:
    def __init__(self, paths=None):
        paths = paths or map_files()
        names = ram_names()

        def orig(tok):
            m = re.match(r"(\$[0-9A-Fa-f]+|\w+)(?:\+(\d+))?$", tok)
            if not m:
                raise ValueError(f"state.map: cannot read {tok}")
            base = int(m.group(1)[1:], 16) if m.group(1).startswith("$") else names[m.group(1)]
            a = base + int(m.group(2) or 0)
            if not 0x2000 <= a < 0x4000:
                raise ValueError(f"state.map: {tok} is ${a:04X}, outside base RAM")
            return a - 0x2000

        self.lines = []
        self.native = {}
        self.original = {}
        self.word_of = {}           # base RAM offset -> (line name, element) for bytes of word lines
        self.none = set()           # base RAM offsets that are the PC Engine's own, not state on the SNES
        self.pointers = []          # (base RAM offset of a word, the table's label) compared as pointers
        seen = set()
        for path, n, ln in [(p, n, ln) for p in paths for n, ln in enumerate(open(p), 1)]:
            ln = ln.split("#")[0].split()
            if not ln:
                continue
            if ln[1] == "-" and ln[2] == "none":         # a byte of the original that is not state on the SNES
                for tok in ln[3:]:
                    self.none.add(orig(tok))
                continue
            if ln[1] == "-" and ln[2] == "pointer":      # a word compared through a table's address translation
                self.pointers.append((orig(ln[0]), ln[3]))
                continue
            name, addr, kind, origs = ln[0], int(ln[1].lstrip("$"), 16), ln[2], ln[3:]
            m = re.match(r"(byte|word)(?:\[(\d+)\])?$", kind)
            if not m or not origs:
                raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: cannot read the line")
            count = int(m.group(2) or 1)
            pairs = []
            if m.group(1) == "byte":
                if len(origs) != 1:
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: a byte line has one original")
                o = orig(origs[0])
                pairs = [(o + k, addr + k) for k in range(count)]
                size = count
            else:
                if len(origs) != 2:
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: a word line has two originals, LO and HI")
                lo, hi = orig(origs[0]), orig(origs[1])
                pairs = [(lo + k, addr + 2 * k) for k in range(count)] + [(hi + k, addr + 2 * k + 1) for k in range(count)]
                for k in range(count):
                    self.word_of[lo + k] = (name, k)
                    self.word_of[hi + k] = (name, k)
                size = 2 * count
            for o, a in pairs:
                if o in self.native:
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: base RAM ${0x2000 + o:04X} is placed twice")
                if a in self.original:
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: ${a:04X} holds two original bytes")
                if not any(lo <= a < hi for lo, hi in STATE_REGIONS):
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: ${a:04X} is outside the state regions")
                if o in STACK_PAGE:
                    raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: the original's stack page is not state")
                self.native[o] = a
                self.original[a] = o
            if name in seen:
                raise ValueError(f"{os.path.relpath(path, TOP)}:{n}: {name} is named twice")
            seen.add(name)
            self.lines.append((name, addr, m.group(1), count, origs, size))

    def include(self):
        names = ram_names()
        out = ["; Made by tools/snes/logic/statemap.py from snes/game/state.map. Do not edit.\n"]
        own = {ln[0] for ln in self.lines}
        for name, addr, kind, count, origs, size in self.lines:
            out.append(f"{name:24} = ${addr:04X}     ; {kind}{f'[{count}]' if count > 1 else ''}: {' '.join(origs)}\n")
        for name, a in sorted(names.items(), key=lambda kv: (kv[1], kv[0])):
            o = a - 0x2000
            if name in own or o not in self.native or o in self.word_of:
                continue
            out.append(f"{name:24} = ${self.native[o]:04X}     ; ram.inc's ${a:04X}, the same bytes\n")
        return "".join(out)


def main():
    m = Map()
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "state.inc"), "w") as f:
        f.write(m.include())
    names, _ = pending()
    with open(os.path.join(GEN, "pending_all.inc"), "w") as f:
        f.write("; Made by tools/snes/logic/statemap.py: pending.inc, then every pending.d/*.inc. Do not edit.\n"
                + "".join(f'.include "{os.path.relpath(p, os.path.join(TOP, "snes", "game"))}"\n' for p in pending_files()))
    print(f"statemap: {len(names)} pending names; {len(m.lines)} lines, {len(m.native)} original bytes placed; {os.path.relpath(GEN, TOP)}/state.inc")


if __name__ == "__main__":
    sys.exit(main())
