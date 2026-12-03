#!/usr/bin/env python3
"""hud2_build.py -- the rest of the in-game HUD on BG2 as run-time data (snes/engine/hud2_frame.s reads it).

    python3 tools/snes/engine/hud2_build.py [--out build/snes/engine/hud2] [--check-stages]

The core HUD (hud_build.py: the frame, the digits, the player's health bar) is built from stage 6's measure dump. This tool uses
the same machinery (tools/snes/assets/hudbg.py, hud.py: the game's own drawing model and the sprite tables) for the two other HUD
objects, which the game draws as sprites over pattern memory:

  slot 86  the item box: one sprite per sub-weapon, set 3, frame by the sub-weapon (the frame table at $8C19 of every stage overlay,
           Maria's two replacements $71 and $72, the character's art), at (28, 36) or (28, 40). It is in front of the frame (slot 87).
  slot 85  the boss gauge: set 5 frame 21, three sprites (216, 16), spawned at X 255, sliding left a pixel a frame to X 216; its
           fill is BossGaugeShown (0-92) steps, each a nibble of one pattern word (SetGaugeAddress, OrVramData $F0/$00).

Everything is laid as pixels and cut into 8 x 8 BG2 tiles exactly as hud_build.py does, with these decisions (hud2_NOTES.txt):

  - an icon is the core's tiles of its cells replaced by the pixel image of frame + icon; the pixels a digit or the health bar can still
    draw (their footprints) are left to the core's patches (a mask per tile row);
  - the colours the core's patches write, and the colours the game's colour scripts change (hud.json), keep their palette-7 positions in
    every HUD2 palette, so the core's patches and bg_pal's writes stay valid in a tile that uses palette 5 or 6;
  - a cell with colours beyond palette 7's goes to palette A (6) or B (5); B also holds the boss gauge's colours at reserved positions.
"""
import argparse
import itertools
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import background  # noqa: E402
import hud  # noqa: E402
import hud_build  # noqa: E402
import hudbg  # noqa: E402
import sprites  # noqa: E402

DUMP = os.path.join(TOP, "build", "snes", "measure", "play_06_1", "entered")
PAL_A, PAL_B, PAL_BOSS = 6, 5, 4
PRIORITY = 0x2000
BOSS_COLOURS_MAX = 15
PAIRS_MAX = 30                          # colour pairs of one item record (two palettes of 15)
EXTRA_TILE0 = 64                        # the first HUD tile number past the core's 48 cells + blank (VRAM: base + tile * 16 words)
BOSS_SET, BOSS_FRAME, BOSS_X0, BOSS_X, BOSS_Y = 5, 21, 255, 216, 16
BOSS_LEVELS = 92
ITEM_SET = 3
# (character, frame, x, y): Richter's frames are StepStageFrameTables[zField93] (the overlays' table 00 00 0E 11 0F 0D 10 13 12);
# Maria's are the same table with $0D -> $72 and $11 -> $71 (at Y $28).
ITEM_STATES = [(0, f, 28, 36) for f in (13, 14, 15, 16, 17, 18, 19)] + \
              [(1, f, 28, 36) for f in (14, 15, 16, 18, 19, 114)] + [(1, 113, 28, 40)]


def entries_of(parts, ox, oy):
    """The sprite-table entries (y, x, pattern word, attribute word) of a frame's parts at object position (ox, oy), as
    sprites.Frames.emit writes them (facing 0, attribute 0, flip 0)."""
    out = []
    for flags, dy, dx, pat, pattr in parts:
        dy, dx = (dy ^ 128) - 128, (dx ^ 128) - 128
        out.append(((oy + dy + 64) & 0x3FF, (ox + dx + 32) & 0x3FF, pat | ((pattr & 0x70) >> 4) << 8, (pattr & 0x8F) | flags << 8))
    return out


class Tool:
    def __init__(self, dump):
        self.dump = dump
        self.h, self.vram, self.colours, self.entries, self.inc, self.ram = hud_build.model(dump)
        self.core = hud_build.convert(dump)
        (self.core_tiles, self.core_map, self.core_cgram, self.digit_patches, self.bar_set, self.bar_clear, self.meta) = self.core
        self.cells = [tuple(c) for c in self.meta["cells"]]
        self.core_index = {c: i for i, c in enumerate(self.cells)}
        self.pos7 = {}
        for j, e in enumerate(self.meta["snes_to_pce"][0]):
            v = int(e, 16) - 256
            self.pos7[(v // 16, v % 16)] = j + 1
        base_vram = hud_build.blank_state(self.h, self.vram, self.inc)
        self.base = hud_build.pixels(self.entries, base_vram)
        self.base_vram = base_vram
        self.foot = self.footprints()
        self.fixed = self.fixed_entries()
        self.fixed_pos = {self.pos7[e] for e in self.fixed}
        m = self.h.m
        self.frames = sprites.Frames(m)
        self.sets = self.frames.sets()

    def val(self, e, colours=None):
        c = (colours or self.colours)[256 + e[0] * 16 + e[1]]
        return background.snes_colour(c or 0)

    def footprints(self):
        """The pixels the core's patches can write: digits (every place x value) and the health bar's levels, and the entries
        those patches put there (the digit's colour, the frame's fill under it)."""
        pix, ents = set(), set()
        h, inc = self.h, self.inc
        for p in range(hud_build.PLACES):
            for val in range(hud_build.VALUES):
                v = list(self.base_vram)
                try:
                    h.draw(hud.Vdc(v, inc), p, val)
                except ValueError:
                    continue
                c = hud_build.pixels(self.entries, v)
                for k in set(self.base) | set(c):
                    if self.base.get(k) != c.get(k):
                        pix.add(k)
        for level in range(1, hud_build.LEVELS + 1):
            v = list(self.base_vram)
            vdc = hud.Vdc(v, inc)
            vdc.set_addresses(h.bar_address(level))
            lo, hi = vdc.read()
            vdc.set_addresses(h.bar_address(level))
            vdc.write(lo, hi | 0x0F)
            c = hud_build.pixels(self.entries, v)
            for k in set(self.base) | set(c):
                if self.base.get(k) != c.get(k):
                    pix.add(k)
        # entries at those pixels in the base and in every drawn state
        for p in range(hud_build.PLACES):
            for val in range(hud_build.VALUES):
                v = list(self.base_vram)
                try:
                    h.draw(hud.Vdc(v, inc), p, val)
                except ValueError:
                    continue
                c = hud_build.pixels(self.entries, v)
                for k in pix:
                    if c.get(k):
                        ents.add(c[k])
        for k in pix:
            if self.base.get(k):
                ents.add(self.base[k])
        for level in range(1, hud_build.LEVELS + 1):
            v = list(self.base_vram)
            vdc = hud.Vdc(v, inc)
            vdc.set_addresses(h.bar_address(level))
            lo, hi = vdc.read()
            vdc.set_addresses(h.bar_address(level))
            vdc.write(lo, hi | 0x0F)
            c = hud_build.pixels(self.entries, v)
            for k in pix:
                if c.get(k):
                    ents.add(c[k])
        self.foot_entries = ents
        return pix

    def fixed_entries(self):
        """Entries whose palette-7 position every HUD2 palette keeps: the colour scripts' entries (bg_pal writes them at those positions
        into palettes 7, 6 and 5)."""
        v = list(self.vram)
        cols = list(self.colours)
        notes = hud.Hud(self.h.m).apply(v, cols, self.ram)
        script = set()
        for a in notes["colours"]:
            n = int(a, 16) - 256
            if n >= 0:
                script.add((n // 16, n % 16))
        self.script_entries = script
        self.cell_fixed = {}

        def note(canvas):
            for k in self.foot:
                e = canvas.get(k)
                if e:
                    self.cell_fixed.setdefault((k[0] // 8, k[1] // 8), set()).add(e)
        note(self.base)
        for p in range(hud_build.PLACES):
            for val in range(hud_build.VALUES):
                v = list(self.base_vram)
                try:
                    self.h.draw(hud.Vdc(v, self.inc), p, val)
                except ValueError:
                    continue
                note(hud_build.pixels(self.entries, v))
        for level in range(1, hud_build.LEVELS + 1):
            v = list(self.base_vram)
            vdc = hud.Vdc(v, self.inc)
            vdc.set_addresses(self.h.bar_address(level))
            lo, hi = vdc.read()
            vdc.set_addresses(self.h.bar_address(level))
            vdc.write(lo, hi | 0x0F)
            note(hud_build.pixels(self.entries, v))
        return {e for e in script if e in self.pos7}

    # -- tile building --------------------------------------------------------------------------------------------
    def tile_rows(self, canvas, cell, posof):
        rows = []
        for y in range(8):
            row = []
            for x in range(8):
                e = canvas.get((cell[0] * 8 + x, cell[1] * 8 + y))
                row.append(posof(e) if e else 0)
            rows.append(row)
        return background.snes_tile(rows)

    def mask_rows(self, cell):
        out = []
        for y in range(8):
            m = 0
            for x in range(8):
                if (cell[0] * 8 + x, cell[1] * 8 + y) in self.foot:
                    m |= 0x80 >> x
            out.append(m)
        return out

    # -- item states ----------------------------------------------------------------------------------------------
    def item_canvas(self, character, frame, ox, oy):
        if character not in self._section:
            self._section[character] = background.section_view(6, 1, character)
        m, _, vram, colours = self._section[character]
        sets = sprites.Frames(m).sets()
        ents = entries_of(sets[ITEM_SET][frame], ox, oy)
        icon, places, unset = hudbg.lay(ents, vram, hud_only=False)
        if unset:
            raise ValueError(f"item frame {frame} character {character}: {len(unset)} pattern words unset")
        return icon, colours

    def build_states(self):
        self._section = {}
        region = set()
        icons = []
        for st in ITEM_STATES:
            icon, colours = self.item_canvas(*st)
            icons.append((st, icon, colours))
            region |= {(x // 8, y // 8) for x, y in icon}
        region = sorted(region, key=lambda c: (c[1], c[0]))
        self.region = region
        states = []
        for st, icon, colours in icons:
            canvas = dict(self.base)
            overlap = 0
            for k, e in icon.items():
                if k in self.foot:
                    overlap += 1
                canvas[k] = e
            iconset = set(icon.values())

            def value(e, colours=colours, iconset=iconset):
                c = (colours if e in iconset else self.colours)[256 + e[0] * 16 + e[1]]
                return background.snes_colour(c or 0)
            icon_cells = sorted({(x // 8, y // 8) for x, y in icon})
            nonfixed, fixed, cell_ents = {}, {}, {}
            for c in icon_cells:
                fx = set(self.cell_fixed.get(c, set())) | self.fixed
                cell_entries = {canvas[(c[0] * 8 + x, c[1] * 8 + y)] for x in range(8) for y in range(8)
                                if canvas.get((c[0] * 8 + x, c[1] * 8 + y))}
                fixed[c] = {e for e in fx if e in self.pos7} & (cell_entries | self.cell_fixed.get(c, set()))
                cell_ents[c] = cell_entries
                nonfixed[c] = {value(e) for e in cell_entries if e not in fixed[c] and e not in self.fixed}

            def palette_colours(cs, f, cell_ents=cell_ents, value=value):
                # the colours a palette needs a free position for: a tile of the palette draws every entry of f at its palette-7 position
                # (fixed for the whole palette, not only in the cell where the core's patches or a script made it fixed), so only the
                # other entries take free positions; the same set rep and the tile rows below use
                return {value(e) for c in cs for e in cell_ents[c] if e not in f and e not in self.fixed}
            best = None
            for k in (1, 2):
                for assign in itertools.product(range(k), repeat=len(icon_cells)):
                    ok = True
                    for pi in range(k):
                        cs = [c for c, a in zip(icon_cells, assign) if a == pi]
                        f = set().union(*[fixed[c] for c in cs]) if cs else set()
                        n = palette_colours(cs, f)
                        if len(n) + len({self.pos7[e] for e in f}) > 15:
                            ok = False
                            break
                    if ok:
                        best = (k, assign)
                        break
                if best:
                    break
            if best is None:
                states.append((st, None, f"{len(icon_cells)} cells, {len(set().union(*nonfixed.values()))} colours: more than two palettes"))
                continue
            k, assign = best
            pal_ids = (PAL_A, PAL_B)
            pals = {}
            pal_of = {}
            for pi in range(k):
                cs = [c for c, a in zip(icon_cells, assign) if a == pi]
                f = set().union(*[fixed[c] for c in cs])
                fpos = {self.pos7[e] for e in f}
                free_pos = [x for x in range(1, 16) if x not in fpos]
                n = sorted(palette_colours(cs, f))
                slots = {v: free_pos[i] for i, v in enumerate(n)}
                words = [0] * 16
                for e in f:
                    words[self.pos7[e]] = background.snes_colour(self.colours[256 + e[0] * 16 + e[1]] or 0)
                for v, x in slots.items():
                    words[x] = v
                # the game's sprite colour behind each position: bg_pal keeps the position on that colour (fades, flashes, colour scripts)
                rep = {}
                for c in cs:
                    for e in cell_ents[c]:
                        if e not in f and e not in self.fixed:
                            rep.setdefault(value(e), e)
                pairs = [(self.pos7[e], e[0] * 16 + e[1]) for e in sorted(f)]
                pairs += [(slots[v], rep[v][0] * 16 + rep[v][1]) for v in n]
                pals[pi] = (slots, f, words, sorted(pairs))
                for c in cs:
                    pal_of[c] = pi
            cells = []
            for c in region:
                if c not in pal_of:
                    cells.append((c, 7, self.tile_rows(canvas, c, lambda e: self.pos7[e])))
                    continue
                slots, f, words, _pairs = pals[pal_of[c]]
                cells.append((c, pal_ids[pal_of[c]], self.tile_rows(
                    canvas, c, lambda e, slots=slots, f=f, value=value: self.pos7[e] if e in f else slots[value(e)])))
            pairs = [(PAL_A * 16 + pos, sc) for pos, sc in pals[0][3]]
            if k > 1:
                pairs += [(PAL_B * 16 + pos, sc) for pos, sc in pals[1][3]]
            ab = [pals[i][2] if i < k else [0] * 16 for i in (0, 1)]
            masks = [sum(1 << self.pos7[e] for e in pals[i][1]) if i < k else 0 for i in (0, 1)]
            states.append((st, (cells, pairs, overlap, ab, masks), None))
        self.states = states
        return states

    # -- the boss gauge ---------------------------------------------------------------------------------------------
    def gauge_address(self, level):
        """SetGaugeAddress: the VRAM word of the gauge's cell for BossGaugeShown = level."""
        lo8, hi8 = 0, 0
        if level >= 0x3F:
            lo8, hi8 = 0xC0, 1
        v = (0x5E - level) & 0xFF
        t = (v & 0x0F) + 0x40 + (((v & 0xF0) << 3) & 0xFFFF)
        return (0x7D00 + t + lo8 + (hi8 << 8)) & 0xFFFF

    def build_boss(self):
        m, _, vram, colours = background.section_view(6, 1, 0)
        sets = sprites.Frames(m).sets()
        parts = sets[BOSS_SET][BOSS_FRAME]
        ents = entries_of(parts, BOSS_X, BOSS_Y)

        def clear_all(v):
            vdc = hud.Vdc(v, 1)
            for level in range(1, BOSS_LEVELS + 1):
                vdc.set_addresses(self.gauge_address(level))
                lo, hi = vdc.read()
                vdc.set_addresses(self.gauge_address(level))
                vdc.write(lo & 0x0F, hi)
        empty = list(vram)
        clear_all(empty)
        canvas0, places, unset = hudbg.lay(ents, empty, hud_only=True)
        if unset:
            raise ValueError(f"boss gauge: {len(unset)} pattern words unset")
        per_level = {}
        for level in range(1, BOSS_LEVELS + 1):
            v = list(empty)
            vdc = hud.Vdc(v, 1)
            a = self.gauge_address(level)
            vdc.set_addresses(a)
            lo, hi = vdc.read()
            vdc.set_addresses(a)
            vdc.write(lo | 0xF0, hi)
            c, _, _ = hudbg.lay(ents, v, hud_only=True)
            per_level[level] = c
        foot = {}
        for level, c in per_level.items():
            foot[level] = {k for k in set(canvas0) | set(c) if canvas0.get(k) != c.get(k)}
        owners = {}
        for level, f in foot.items():
            for k in f:
                if k in owners:
                    raise ValueError(f"boss gauge levels {owners[k]} and {level} share pixel {k}")
                owners[k] = level
        cells = sorted({(x // 8, y // 8) for x, y in canvas0} | {(x // 8, y // 8) for f in foot.values() for x, y in f})
        cell_need = {}
        for cv in [canvas0] + list(per_level.values()):
            for (x, y), e in cv.items():
                cell_need.setdefault((x // 8, y // 8), set()).add(self.val(e, colours))
        vals = sorted({self.val(e, colours) for e in set(canvas0.values()) | {c.get(k) for c in per_level.values() for k in c if c.get(k)}})
        if len(vals) > BOSS_COLOURS_MAX:
            raise ValueError(f"the boss gauge has {len(vals)} colours, more than {BOSS_COLOURS_MAX}")
        slot = {v: i + 1 for i, v in enumerate(vals)}

        def posof(e):
            return slot[self.val(e, colours)]
        index = {c: i for i, c in enumerate(cells)}
        tiles = [self.tile_rows(canvas0, c, posof) for c in cells]

        def patch(canvas, fp):
            grouped = {}
            for (x, y) in fp:
                grouped.setdefault(((x // 8, y // 8), y % 8), []).append(x % 8)
            out = []
            for (c, row), xs in sorted(grouped.items(), key=lambda t: (index[t[0][0]], t[0][1])):
                msk, planes = 0, [0, 0, 0, 0]
                for x in xs:
                    bit = 0x80 >> x
                    msk |= bit
                    e = canvas.get((c[0] * 8 + x, c[1] * 8 + row))
                    i = posof(e) if e else 0
                    for pl in range(4):
                        if i >> pl & 1:
                            planes[pl] |= bit
                out.append((index[c], row, msk, *planes))
            return out
        setp = {l: patch(per_level[l], foot[l]) for l in per_level}
        clrp = {l: patch(canvas0, foot[l]) for l in per_level}
        pal = [0] * 16
        for v, p in slot.items():
            pal[p] = v
        rep = {}
        for cv in [canvas0] + list(per_level.values()):
            for e in cv.values():
                if e:
                    rep.setdefault(self.val(e, colours), e)
        pairs = sorted((PAL_BOSS * 16 + p, rep[v][0] * 16 + rep[v][1]) for v, p in slot.items())
        # the 16x16 pattern cells (the flash masks 64 words of one) -> their four tiles: sprite cell k (VRAM $7E00 + 64 * k) covers
        # the part's 16 x 16 block; hudbg.lay's rule: cell = p + cx + 2 * cy for each part.
        cellmap = []
        for flags, dy, dx, pat, pattr in parts:
            dy, dx = (dy ^ 128) - 128, (dx ^ 128) - 128
            w, hgt = 16 * (1 + (flags & 1)), (16, 32, 64, 64)[(flags >> 4) & 3]
            p = ((pat | ((pattr & 0x70) >> 4) << 8) >> 1) & 0x3FF
            if w == 32:
                p &= ~1
            if hgt == 32:
                p &= ~2
            if hgt == 64:
                p &= ~6
            for cy in range(hgt // 16):
                for cx in range(w // 16):
                    cell = p + cx + 2 * cy
                    px, py = BOSS_X + dx + 16 * cx, BOSS_Y + dy + 16 * cy
                    tl = [index.get((px // 8 + i, py // 8 + j), -1) for j in (0, 1) for i in (0, 1)]
                    cellmap.append((cell, tl))
        self.boss = dict(cells=cells, tiles=tiles, setp=setp, clrp=clrp, pal=pal, cellmap=cellmap, slot=slot, canvas0=canvas0, pairs=pairs,
                         foot=foot, cell_need=cell_need)
        return self.boss


def word_list(ws):
    return ",".join(f"${w & 0xFFFF:04X}" for w in ws)


def byte_list(bs):
    return ",".join(f"${b:02X}" for b in bs)


def emit(tool, out):
    os.makedirs(out, exist_ok=True)
    boss = tool.boss
    lines = ["; generated by tools/snes/engine/hud2_build.py: do not edit", ""]
    ncore = len(tool.cells)
    lines.append(f"HUD2_CORE_CELLS = {ncore}")
    lines.append(f"HUD2_PAL_A = {PAL_A}")
    lines.append(f"HUD2_PAL_B = {PAL_B}")
    lines.append(f"HUD2_PAL_BOSS = {PAL_BOSS}")
    lines.append(f"HUD2_EXTRA0 = {EXTRA_TILE0}")
    # extra tiles: the boss gauge's cells first, then the icon region cells outside the core's
    extra = {}
    n = 0
    for c in boss["cells"]:
        extra[("boss", c)] = EXTRA_TILE0 + n
        n += 1
    region_extra = {}
    for c in tool.region:
        if c not in tool.core_index:
            region_extra[c] = EXTRA_TILE0 + n
            n += 1
    lines.append(f"HUD2_EXTRA_TILES = {n}")
    lines.append(f"HUD2_BOSS_CELLS = {len(boss['cells'])}")
    lines.append(f"HUD2_BOSS_LEVELS = {BOSS_LEVELS}")
    lines.append(f"HUD2_BOSS_X0 = {BOSS_X0}")
    lines.append(f"HUD2_BOSS_X = {BOSS_X}")
    lines.append(f"HUD2_BOSS_Y = {BOSS_Y}")
    bc = boss["cells"]
    minx = min(c[0] for c in bc)
    miny = min(c[1] for c in bc)
    lines.append(f"HUD2_BOSS_COL0 = {minx}")
    lines.append(f"HUD2_BOSS_ROW0 = {miny}")
    lines.append(f"HUD2_BOSS_W = {max(c[0] for c in bc) - minx + 1}")
    lines.append(f"HUD2_BOSS_H = {max(c[1] for c in bc) - miny + 1}")

    # boss: per cell (col - col0, row - row0, tile)
    lines += ["", "Hud2BossCellPos:"]
    for c in bc:
        lines.append(f"    .byte {c[0] - minx},{c[1] - miny},{extra[('boss', c)]}")
    lines += ["Hud2BossTiles:"]
    for t in boss["tiles"]:
        lines.append("    .byte " + byte_list(t))
    lines += ["Hud2BossPalette:", "    .word " + word_list(boss["pal"])]
    lines += ["Hud2BossPairs:                ; the gauge's colours: a count, then words (CGRAM colour number << 8 | the game's sprite colour number), padded to 15",
              f"    .word {len(boss['pairs'])}",
              "    .word " + word_list([(cg << 8) | sc for cg, sc in boss["pairs"]] + [0] * (BOSS_COLOURS_MAX - len(boss["pairs"])))]
    # patches
    pool, ptr = [], {}

    def add(key, patches):
        ptr[key] = len(pool)
        pool.append(len(patches))
        for p in patches:
            pool.extend(p)
    for level in range(1, BOSS_LEVELS + 1):
        add(("s", level), boss["setp"][level])
        add(("c", level), boss["clrp"][level])
    lines += ["Hud2BossSetPtr:", "    .word 0"]
    for level in range(1, BOSS_LEVELS + 1):
        lines.append(f"    .word Hud2BossPatches+{ptr[('s', level)]}")
    lines += ["Hud2BossClearPtr:", "    .word 0"]
    for level in range(1, BOSS_LEVELS + 1):
        lines.append(f"    .word Hud2BossPatches+{ptr[('c', level)]}")
    lines += ["Hud2BossPatches:"]
    for i in range(0, len(pool), 32):
        lines.append("    .byte " + byte_list(pool[i:i + 32]))
    # sprite cell -> four tiles (tl, tr, bl, br; $FF none), cell index = pattern cell - $1F8 (the flash's cells are VRAM $7E00 up)
    lines += ["Hud2BossCellMap:        ; pattern cell, then the tiles' boss-cell indices (top-left, top-right, bottom-left, bottom-right; $FF none)"]
    for cell, tl in boss["cellmap"]:
        lines.append(f"    .word ${cell:03X}")
        lines.append("    .byte " + byte_list([t & 0xFF for t in tl]))
    lines.append(f"HUD2_BOSS_CELLMAP_N = {len(boss['cellmap'])}")

    # item states
    good = [(st, d) for st, d, why in tool.states if d is not None]
    bad = [(st, why) for st, d, why in tool.states if d is None]
    lines += ["", f"HUD2_STATES = {len(good)}", "; Hud2StateKey: character, frame, then the state's record"]
    lines += ["Hud2StateKey:"]
    for st, d in good:
        lines.append(f"    .byte {st[0]},{st[1]}")
    lines += ["Hud2StatePtr:"]
    for i in range(len(good)):
        lines.append(f"    .word Hud2State{i}")
    # static per region cell: ref
    reg_info = []
    for c in tool.region:
        if c in tool.core_index:
            reg_info.append((c, tool.core_index[c] + 1, True))
        else:
            reg_info.append((c, region_extra[c], False))
    lines += ["; region cell: tile, col, row, core(1)/extra(0), eight row masks of the pixels the core's patches own", "Hud2RegionCells:"]
    for c, tile, core in reg_info:
        lines.append(f"    .byte {tile},{c[0]},{c[1]},{1 if core else 0}," + byte_list(tool.mask_rows(c) if core else [0] * 8))
    lines.append(f"HUD2_REGION_N = {len(reg_info)}")
    lines += ["; the 'no item' picture of the region: the base art in palette 7 (its tile the core's base for core cells)", "Hud2NoneImages:"]
    pos7 = lambda e: tool.pos7[e]
    for c, tile, core in reg_info:
        lines.append("    .byte " + byte_list(tool.tile_rows(tool.base, c, pos7)))
    for i, (st, (cells, pairs, overlap, ab, masks)) in enumerate(good):
        lines.append(f"Hud2State{i}:                ; character {st[0]} frame {st[1]} at ({st[2]},{st[3]}); pixels shared with the core's patches: {overlap}")
        lines.append("    .word " + word_list(ab[0]))
        lines.append("    .word " + word_list(ab[1]))
        lines.append("    .word " + word_list(masks) + "                 ; positions of the colour scripts' entries held in palette A, B")
        lines.append("    .byte " + byte_list([pal for (c, pal, img) in cells]))
        for (c, pal, img) in cells:
            lines.append("    .byte " + byte_list(img))
    lines += ["", "; the colours of each state's palettes A and B as pairs, for the fades: a count, then words (CGRAM colour number << 8 | the game's sprite colour number),",
              f"; padded to {PAIRS_MAX} (nothing reads them yet: bg_pal's HudCopies uses the masks in the records)", "Hud2StatePairs:"]
    for i, (st, d) in enumerate(good):
        lines.append(f"    .word {len(d[1])}")
        lines.append("    .word " + word_list([(cg << 8) | sc for cg, sc in d[1]] + [0] * (PAIRS_MAX - len(d[1]))))
    lines += ["", "HUD2_SLOT_Y = 0"]
    open(os.path.join(out, "hud2_data.inc"), "w").write("\n".join(lines) + "\n")
    info = {
        "dump": tool.dump, "region_cells": [list(c) for c in tool.region], "fixed_entries": sorted(f"{256 + p * 16 + i:03X}" for p, i in tool.fixed),
        "fixed_positions": sorted(tool.fixed_pos), "script_entries": sorted(f"{256 + p * 16 + i:03X}" for p, i in tool.script_entries),
        "states": [{"character": st[0], "frame": st[1], "x": st[2], "y": st[3], "shared_with_core_patches": d[2]} for st, d in good],
        "states_not_fitting": [{"state": list(st), "why": why} for st, why in bad],
        "boss": {"cells": [list(c) for c in bc], "colours": len(boss["slot"]), "levels_with_pixels": sum(1 for l in boss["foot"] if boss["foot"][l])},
        "snes_to_pce_pal7": tool.meta["snes_to_pce"][0],
        "bytes": {"pool": len(pool), "boss_tiles": 32 * len(boss["tiles"]), "states": sum(32 * len(d[0]) + 64 + 4 + len(d[0]) for st, d in good)},
        "extra_tiles": n,
    }
    json.dump(info, open(os.path.join(out, "hud2.json"), "w"), indent=1)
    return info


def relaxed_hud_entries(dumpbase, _strict=hudbg.hud_entries):
    """hudbg.hud_entries, and for a dump whose other objects (stage 0's horses in slots 84 and 85) moved between the table
    the game wrote and the picture shown: the run of slot 87's entries, which must be the same in both."""
    try:
        return _strict(dumpbase)
    except ValueError:
        pass
    import struct
    import disc
    import still
    ram = hudbg.base_ram(dumpbase)
    stage, _, _, character = hudbg.dump_state(ram)
    m = disc.Memory()
    m.start()
    m.stage(stage, character)
    made = hudbg.made_table(sprites.Frames(m), ram)
    video = open(dumpbase + ".video", "rb").read()
    written = [struct.unpack_from("<4H", video, 2 * (hudbg.TABLE_AT + 4 * i)) for i in range(64)]
    shown = [struct.unpack_from("<4H", video, still.SPRITES_AT + 8 * i) for i in range(64)]
    idx = [i for i, (slot, _) in enumerate(made) if slot == 87 and ram[hudbg.KIND - 0x2000 + slot] == 0]
    if not idx or idx != list(range(idx[0], idx[-1] + 1)):
        raise ValueError("no run of slot 87 entries")
    first, end = idx[0], idx[-1] + 1
    if any(made[i][1] != written[i] or written[i] != shown[i] for i in range(first, end)):
        raise ValueError("slot 87's entries differ between the objects, VRAM $1000 and the picture")
    return first, end, [87] * (end - first)


def check_stages(tool, out):
    """The core's layout (base picture, map, every digit place and bar level patch, cells, places) for every stage's dump against
    stage 6's: the HUD sprite parts come from each stage's own sprite banks and the drawing tables from its overlay (hud.py reads them
    by the bytes of the routines). Colours (cgram) are not compared: the model leaves a section's unset colours 0."""
    import glob
    hud_build.hudbg.hud_entries = relaxed_hud_entries
    digest = lambda r: (r[0], r[1], r[3], r[4], r[5], r[6]["cells"], r[6]["places"], r[6]["bar_cells"], r[6]["snes_to_pce"])
    want = digest(tool.core)
    rows = []
    for f in sorted(glob.glob(os.path.join(TOP, "build", "snes", "measure", "play_*", "entered.ram"))):
        base = f[:-4]
        stage = os.path.basename(os.path.dirname(base))
        try:
            r = hud_build.convert(base)
            rows.append((stage, "same" if digest(r) == want else "DIFFERENT"))
        except ValueError as e:
            rows.append((stage, "refused: " + str(e)[:90]))
    open(os.path.join(out, "stages.txt"), "w").write("\n".join(f"{a}: {b}" for a, b in rows) + "\n")
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "hud2"))
    ap.add_argument("--check-stages", action="store_true")
    ap.add_argument("--dump", default=DUMP)
    a = ap.parse_args()
    tool = Tool(a.dump)
    tool.build_states()
    tool.build_boss()
    info = emit(tool, a.out)
    print("hud2:", json.dumps({k: info[k] for k in ("states", "states_not_fitting", "boss", "bytes", "extra_tiles", "fixed_positions")}))
    if a.check_stages:
        rows = check_stages(tool, a.out)
        print("stages:", rows)


if __name__ == "__main__":
    main()
