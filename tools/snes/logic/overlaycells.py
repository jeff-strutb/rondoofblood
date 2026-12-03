#!/usr/bin/env python3
"""overlaycells.py -- the data behind the overlay header cells (snes/game/CONVENTIONS.md section 2, THE POINTER RULE), made from the disc at build time.

In the original a loaded overlay carries words at fixed addresses that the game code reads as pointers (asm/rondo/include/ram.inc):
OverlayEffectLists $9400, OverlayEffectFadeLists $9402, OverlayEffectShadeLists $9404, OverlayEffectColourLists $9406 (the video overlay at
bank $6C, the palette effect programs of snes/game/effect_slots_census.s) and OverlayTileScripts $8014 (the stage program at bank $6B, tables in
the banks $70/$71 at $A000/$C000, tile_script.s).  Loading the overlay set them.  The port keeps them as native RAM words with a `...Bank` byte
(snes/game/map.d/pointerbanks.map); the loader (OverlaySync, kernel_sa1_frame.s) writes them from the tables this module makes:

  ; @cells effects SECTOR ...   in snes/game/effect_slots_census.s and effect_slots_census_b.s (each its own overlays): one row a video overlay sector whose header holds the four cells:
                          OverlayEffectCellTable: .word sector / .addr the four cells' native tables (Lists, Fade, Shade, Colour); $FFFF ends.
  ; @cells tilescripts    in snes/game/tile_script.s: one row a stage scene (scene number, group table's native address, 0 where the scene's program holds none), $FF ends:
                          OverlayTileScriptCellTable.

Everything a cell reaches is copied from the disc into the file that asks (its bank) and every pointer in it is a native address of that bank
(`.addr Label`): the cells' tables, the lists they lead to, the colour blocks the shade lists lead to, the tile script groups, items and
scripts and their jump ops.  The bytes of each overlay's header, the table extents and every pointer come from the disc image (parsed with
the formats the converted routines read: see the Fx / Ts parsers); nothing is typed by hand but the list of overlays the census routines serve.
A pointer that leaves the bytes the parse reached stops the build and names it.
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, HERE)
import colourconv  # noqa: E402

# the video overlays (disc sectors, bank $6C) whose effect programs snes/game/effect_slots_census.s converts (EffectStepXXXX reads the four cells)
EFFECT_SECTORS = [0x0441, 0x0651, 0x1231, 0x1845, 0x1A31, 0x1AA0, 0x1B91, 0x1C2F, 0x1CF1, 0x1DDA, 0x25F7, 0x00C5, 0x0111, 0x14E1, 0x1531, 0x1551]
# the stage programs' windows: the banks $6B, $70, $71 at $8000, $A000, $C000 (tools/snes/engine/bgfx_words.py WINDOW)
STAGE_STAGES = [0x00, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x10]


class Reloc:
    """A set of bytes of an image, some words of which are pointers: written as runs of `.byte` with `.addr Label+off` for the pointers.
    `byte(a)` reads the original's logical address `a`."""

    def __init__(self, prefix, byte, what):
        self.prefix, self.byte, self.what = prefix, byte, what
        self.used = {}                         # address -> kind: 'b' byte, 'p' first byte of a pointer word, 'q' its second byte,
                                               # 'k' first byte of a nine-bit colour word of the disc (written as the SNES's word), 'l' its second byte
        self.blocks = set()                    # the addresses of the packed palette blocks (written in the SNES's form as labels of their own)
        self.fixed = []

    def bytes(self, a, n):
        for i in range(n):
            self.mark(a + i, "b")

    def ptr(self, a):
        self.mark(a, "p")
        self.mark(a + 1, "q")

    def colour(self, a):
        """The nine-bit colour word at a: written as the SNES's BGR555 word (same size)."""
        self.mark(a, "k")
        self.mark(a + 1, "l")

    def block(self, a):
        """The packed palette block at a (LoadPackedPalette's): copied in the SNES's form, its own label."""
        for i in range(colourconv.packed_len(self.byte(a))):
            if self.byte(a + i) is None:
                sys.exit(f"overlaycells: {self.what}: the packed palette at ${a:04X} runs out of the image")
        self.blocks.add(a)

    def mark(self, a, kind):
        if self.byte(a) is None:
            sys.exit(f"overlaycells: {self.what}: the address ${a:04X} is not in the image")
        old = self.used.get(a)
        if old not in (None, kind):
            if old == "b" and kind in ("p", "q", "k", "l") or old in ("p", "q", "k", "l") and kind == "b":
                sys.exit(f"overlaycells: {self.what}: the byte ${a:04X} is both data and a pointer or a colour")
        if old is None or kind != "b":
            self.used[a] = kind

    def word(self, a):
        return self.byte(a) | self.byte(a + 1) << 8

    def runs(self):
        out, cur = [], None
        for a in sorted(self.used):
            if cur and a == cur[1]:
                cur[1] = a + 1
            else:
                cur = [a, a + 1]
                out.append(cur)
        return out

    def label(self, a):
        """`Label+off` of the original address a."""
        if a in self.blocks:
            return f"{self.prefix}_P{a:04X}"
        for s, e in self.runs():
            if s <= a < e:
                return f"{self.prefix}_{s:04X}" + (f"+{a - s}" if a != s else "")
        sys.exit(f"overlaycells: {self.what}: a pointer leads to ${a:04X}, which the parse did not reach")

    def emit(self):
        out = []
        for s, e in self.runs():
            out.append(f"{self.prefix}_{s:04X}:                    ; ${s:04X}-${e - 1:04X}\n")
            a, row = s, []
            while a < e:
                if self.used[a] == "p":
                    if row:
                        out.append("    .byte " + ", ".join(row) + "\n")
                        row = []
                    v = self.word(a)
                    out.append(f"    .addr {self.label(v) if v else '0'}\n")      # a zero word names nothing (the original reads its own page 0 there)
                    a += 2
                elif self.used[a] == "k":
                    if row:
                        out.append("    .byte " + ", ".join(row) + "\n")
                        row = []
                    out.append(f"    .word ${colourconv.snes(self.word(a)):04X}\n")     # a colour of the disc, as the SNES's word
                    a += 2
                else:
                    row.append(f"${self.byte(a):02X}")
                    a += 1
                    if len(row) == 16:
                        out.append("    .byte " + ", ".join(row) + "\n")
                        row = []
            if row:
                out.append("    .byte " + ", ".join(row) + "\n")
        for a in sorted(self.blocks):
            bs = colourconv.packed_block(self.byte, a)
            out.append(f"{self.prefix}_P{a:04X}:                    ; ${a:04X}: a packed palette (the count, then rows of eight SNES colours)\n")
            for k in range(0, len(bs), 16):
                out.append("    .byte " + ", ".join(f"${x:02X}" for x in bs[k:k + 16]) + "\n")
        return "".join(out)


# ---------------------------------------------------------------------------------------------------------------------------------
# effects: the video overlay at bank $6C ($8000-$9FFF), the next 8 KB (bank $6D) behind it
# ---------------------------------------------------------------------------------------------------------------------------------
def raw_image(sector):
    import gamegen
    m = gamegen.image(("raw", sector, 0x6C, 8))

    def byte(a):
        if not 0x8000 <= a < 0xC000:
            return None
        return m.bank[0x6C + ((a - 0x8000) >> 13)][a & 0x1FFF]
    return byte


def fx_parse(sector):
    """-> (Reloc, {cell name: table address}) of the overlay at `sector`, or None when its header does not hold the four cells.
    The formats are the ones EffectList / EffectFade / EffectShade / EffectColour (effect_slots_census.s) read:
      kind 1 list  (cell Lists, a table of words)       timer, rounds, then 4 bytes an entry (a colour address and the pointer to a packed palette block) up to an entry that starts $FF
      kind 2 list  (cell Fade, a table of words)        timer, then 2 bytes (a colour address) an entry up to $FF
      kind 3 list  (cell Shade, a table of words)       timer, then 4 bytes an entry (colour address, the source's address) up to $FF; the source is a block
                                                        of a count byte and 9 bytes (a flag byte and 4 colours) a row, count + 1 rows
      kind 4       (cell Colour, 4 bytes a list number) a colour address and a colour, read in place
    The tables are in the order Lists, Colour, Fade, Shade, the lists after them: each ends where the next begins; the last where the lists begin."""
    byte = raw_image(sector)
    w = lambda a: byte(a) | byte(a + 1) << 8
    H = [w(0x9400 + 2 * i) for i in range(4)]            # Lists, Fade, Shade, Colour
    lists, fade, shade, colour = H
    if not (0x9408 <= lists < colour < fade <= shade < 0xA000 and (colour - lists) % 2 == 0 and (fade - colour) % 4 == 0):
        return None
    rl = Reloc(f"Fx{sector:04X}", byte, f"overlay ${sector:04X}")
    n1, nc, n2 = (colour - lists) // 2, (fade - colour) // 4, (shade - fade) // 2
    t1 = [w(lists + 2 * i) for i in range(n1)]
    t2 = [w(fade + 2 * i) for i in range(n2)]
    # the shade table runs up to the first list: the lowest address any table word names
    low, n3 = min(t1 + t2 + [0xA000]), 0
    while shade + 2 * n3 < low:
        low = min(low, w(shade + 2 * n3))
        n3 += 1
    t3 = [w(shade + 2 * i) for i in range(n3)]
    for a, n in ((lists, n1), (fade, n2), (shade, n3)):
        for i in range(n):
            rl.ptr(a + 2 * i)
    for i in range(nc):                              # kind 4: a colour address (2 bytes) and the colour, as the SNES's word
        rl.bytes(colour + 4 * i, 2)
        rl.colour(colour + 4 * i + 2)
    blocks = set()
    for a in sorted(set(t1)):
        x, n = a + 2, 0
        rl.bytes(a, 2)
        while byte(x + 4 * n) != 0xFF:               # an entry: the colour address, then the pointer to a packed palette (LoadPackedPalette: a count byte, count + 1 rows of 9)
            rl.bytes(x + 4 * n, 2)
            rl.ptr(x + 4 * n + 2)
            if w(x + 4 * n + 2):
                blocks.add(w(x + 4 * n + 2))
            n += 1
        rl.bytes(x + 4 * n, 1)
    for a in sorted(set(t2)):
        x, n = a + 1, 0
        while byte(x + 2 * n) != 0xFF:
            n += 1
        rl.bytes(a, 1 + 2 * n + 1)
    for a in sorted(set(t3)):
        x, n = a + 1, 0
        rl.bytes(a, 1)
        while byte(x + 4 * n) != 0xFF:
            rl.bytes(x + 4 * n, 2)
            rl.ptr(x + 4 * n + 2)
            if w(x + 4 * n + 2):
                blocks.add(w(x + 4 * n + 2))
            n += 1
        rl.bytes(x + 4 * n, 1)
    for b in sorted(blocks):
        rl.block(b)
    return rl, dict(Lists=lists, Fade=fade, Shade=shade, Colour=colour), (n1, n2, n3, nc)


def effect_cells(stem, sectors=None):
    """The assembly of `; @cells effects [SECTOR ...]`: the tables of these overlays (default: every census overlay), then OverlayEffectCellTable."""
    out = ["; ---- the overlay header cells' data (tools/snes/logic/overlaycells.py, from the disc): OverlayEffectLists/FadeLists/ShadeLists/ColourLists ----\n"
           "; Each overlay below holds the four cells in its header at $9400-$9406; the tables and lists they lead to are copied here with every pointer made a\n"
           "; native address of this file's bank; the packed palette blocks the kind 1 entries and the shade entries point to are copied too, and every colour (the blocks', kind 4's) is the SNES's word).\n"]
    rows = []
    for sec in (sectors or EFFECT_SECTORS):
        got = fx_parse(sec)
        if got is None:
            out.append(f"; ${sec:04X}: the header's four cell words are not pointers on the disc (padding): no row, the cells are cleared at its load\n")
            continue
        rl, cells, counts = got
        out.append(f"; ${sec:04X}: cells Lists ${cells['Lists']:04X} ({counts[0]} lists), Fade ${cells['Fade']:04X} ({counts[1]}), Shade ${cells['Shade']:04X} ({counts[2]}), "
                   f"Colour ${cells['Colour']:04X} ({counts[3]})\n")
        out.append(rl.emit())
        rows.append((sec, [rl.label(cells[k]) for k in ("Lists", "Fade", "Shade", "Colour")]))
    out.append("OverlayEffectCellTable:                    ; sector, then the native tables of OverlayEffectLists, FadeLists, ShadeLists, ColourLists\n")
    for sec, labs in rows:
        out.append(f"    .word ${sec:04X}\n    .addr {', '.join(labs)}\n")
    out.append("    .word $FFFF\n")
    return "".join(out)


# ---------------------------------------------------------------------------------------------------------------------------------
# tile scripts: the stage program (bank $6B), its object banks ($70, $71)
# ---------------------------------------------------------------------------------------------------------------------------------
def stage_image(m):
    win = {0x8000: 0x6B, 0xA000: 0x70, 0xC000: 0x71}

    def byte(a):
        b = win.get(a & 0xE000)
        return None if b is None else m.bank[b][a & 0x1FFF]
    return byte


def ts_parse(byte, prefix, what):
    """-> (Reloc, group table address) from the stage program's word at $8014, or None when it is not a group table
    (tools/snes/engine/bgfx_words.py script_starts reads the same tables): the group table (a word a group), each group's table of scripts, the scripts
    (RunTileScript's ops: $FF ends, $FE and $00 take two bytes, $E0 a pointer, $01-$7F one byte, $80-$BF a run, the rest none)."""
    w = lambda a: None if byte(a) is None or byte(a + 1) is None else byte(a) | byte(a + 1) << 8
    p = w(0x8014)
    if p is None or not 0x8000 <= p < 0xE000:
        return None
    g0 = w(p)
    if g0 is None or not p < g0 < p + 64:
        return None
    ng = (g0 - p) // 2
    tabs = []
    for g in range(ng):
        t = w(p + 2 * g)
        f = w(t) if t is not None else None
        if f is None or not t < f < t + 512:
            return None
        tabs.append((t, (f - t) // 2))
    rl = Reloc(prefix, byte, what)
    for g in range(ng):
        rl.ptr(p + 2 * g)
    starts = set()
    for t, n in tabs:
        for i in range(n):
            rl.ptr(t + 2 * i)
            s = w(t + 2 * i)
            if not 0x8000 <= s < 0xE000:
                return None
            starts.add(s)
    for s in sorted(starts):
        a = s
        rl.bytes(a, 2)                               # the script's own cursor address (read by SetVramFromScript)
        a += 2
        for _ in range(4096):
            if byte(a) is None:
                sys.exit(f"overlaycells: {what}: a tile script at ${s:04X} runs out of the image at ${a:04X}")
            op = byte(a)
            rl.bytes(a, 1)
            a += 1
            if op == 0xFF:
                break
            if op == 0xFE or op == 0x00:
                rl.bytes(a, 2)
                a += 2
            elif op == 0xE0:
                rl.ptr(a)
                t = w(a)
                if t == a - 1:
                    return None
                a = t
            elif op < 0x80 and op not in (0xF0,):
                rl.bytes(a, 1)
                a += 1
            elif 0x80 <= op < 0xC0:
                n = op & 0x3F
                rl.bytes(a, n)
                a += n
    return rl, p


def stage_programs():
    """{scene number: (Reloc, group table address)} for every stage scene of the disc (tools/snes/assets/disc.py: the scene a stage's load ends with is
    the table's byte + 2) whose program holds a group table; stages whose scenes hold none are listed in the second result."""
    import disc
    out, none = {}, []
    for route in (False, True):
        for sid in STAGE_STAGES:
            m = disc.Memory()
            m.start()
            table = 0x74C2 if route else 0x74B1
            first = m.kernel(table + sid, 1)[0]
            if first == 0:                              # the disc has no such stage (route 2 of $0B)
                continue
            scene = first + 2
            try:
                m.stage(sid, 0, route)
            except Exception:
                none.append((sid, route, scene))
                continue
            got = ts_parse(stage_image(m), f"Ts{scene:02X}", f"stage ${sid:02X}{' route 2' if route else ''} (scene ${scene:02X})")
            if got is None:
                none.append((sid, route, scene))
            else:
                if scene in out and out[scene][0].emit() != got[0].emit():
                    sys.exit(f"overlaycells: the scene ${scene:02X} serves two stages with different tile scripts")
                out[scene] = got
    return out, none


def tilescript_cells(stem):
    got, none = stage_programs()
    out = ["; ---- the stage programs' tile scripts (tools/snes/logic/overlaycells.py, from the disc): OverlayTileScripts at $8014 ----\n"
           "; Per stage scene: the group table, each group's table of scripts and the scripts, the pointers inside them (groups, items, jump ops) native addresses of this\n"
           "; file's bank. Scenes whose program has no group table on the disc (the original's cell is not a pointer there): no row.\n"]
    for scene, (rl, p) in sorted(got.items()):
        out.append(f"; scene ${scene:02X}: the group table is the original's ${p:04X}\n")
        out.append(rl.emit())
    for sid, route, scene in none:
        out.append(f"; stage ${sid:02X}{' route 2' if route else ''} (scene ${scene:02X}): no tile script group table on the disc: no row\n")
    out.append("OverlayTileScriptCellTable:                    ; scene, the group table's native address (0: the scene's program holds no group table)\n")
    for scene, (rl, p) in sorted(got.items()):
        out.append(f"    .byte ${scene:02X}\n    .addr {rl.label(p)}\n")
    for scene in sorted({sc for _, _, sc in none} - set(got)):
        out.append(f"    .byte ${scene:02X}\n    .addr 0\n")
    out.append("    .byte $FF\n")
    return "".join(out)


def cells(stem, text):
    import re
    out = ""
    for kind, rest in re.findall(r"^\s*;\s*@cells\s+(\w+)[ \t]*(.*)$", text, re.M):
        if kind == "effects":
            out += effect_cells(stem, [int(x, 16) for x in rest.split()])
        elif kind == "tilescripts":
            out += tilescript_cells(stem)
        else:
            sys.exit(f"overlaycells: {stem}: unknown @cells kind {kind}")
    return out


if __name__ == "__main__":
    which = sys.argv[1] if len(sys.argv) > 1 else "effects"
    print(effect_cells("x") if which == "effects" else tilescript_cells("x"))
