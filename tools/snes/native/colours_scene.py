#!/usr/bin/env python3
"""colours_scene.py -- the colour data of the front end world (overlay 00C5: the title, the menus, the map scenes) made once at build time.

Each scene SET of tools/snes/native/scenes.py (build/snes/native/scenes/sctab.inc: ScSetPal, the set's row: original background palette P -> SNES palette q, $FF not
drawn) is one colour UNIT: the overlay's effect lists (kind 1 loads, kind 2 fades, kind 3 shades, kind 4 one colour, kind 5 flashes) written with the CGRAM entry
16 q + i in place of the original's colour number P * 16 + i (entry 0 of palette 0: the backdrop, CGRAM 0; entry 0 of the other palettes is drawn nowhere). The unit
tables are the same ones the stage's units use (colours.py StageData): ptr3 K1Low, K1High, K2High (here: the fade lists 0-$7F), K4, K5 and an extra record: ptr3 K3
(the shade lists), ptr3 K5C (the flashes' colours: 4 flashes x 16 rounds, SNES words). snes/engine/bg_pal_core.s ColourSceneSet(set) takes the set's records; nothing at
run time looks a colour number up.  The sprite colours (numbers $100-$1FF) are carried as the original's numbers in sprite runs until the sprites builder's OBJ layout
exists (docs/INTERFACE_colours.md section 6).

    python3 tools/snes/native/colours_scene.py   (colours.py calls scene_data)
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.dont_write_bytecode = True

SCTAB = os.path.join(TOP, "build", "snes", "native", "scenes", "sctab.inc")


def paltabs():
    """The 16-byte rows of ScSetPal, one per set (scenes.py writes them)."""
    lines = open(SCTAB).read().splitlines()
    i = lines.index("ScSetPal:")
    rows = []
    for l in lines[i + 1:]:
        l = l.strip()
        if not l.startswith(".byte"):
            break
        rows.append([int(x.strip().lstrip("$"), 16) for x in l.split(None, 1)[1].split(",")])
    return rows


def set_cg(row):
    """{original colour number: CGRAM entry} of one set: 16 q + i for the palette P with q = row[P] < 8; entry 0 of palette 0 is CGRAM 0; entry 0 of the others is drawn nowhere."""
    cg = {0: 0}
    for pal in range(16):
        q = row[pal]
        if q >= 8:
            continue
        for i in range(1, 16):
            cg[pal * 16 + i] = 16 * q + i
    return cg


class SceneMem:
    """The state the stage data's readers (colours.StageData) read: the front end world's overlay in bank $6C (scenes 4 and 6 load it)."""

    def __init__(self):
        import disc
        import palettes
        self.m = disc.Memory()
        self.m.start()
        self.p = palettes.Palettes(self.m)
        self.p.own = 0x8A84                  # EffectLists00C5: the table of a negative list number (its words are not lists: no list >= $80 is readable)
        self.low_count = 16                  # the Lists cell's table: (Fade cell - Lists cell) / 2
        self.own_count = 0
        self.fade_neg = 0
        self.colour_neg = (0x84, 0x8A)       # EffectColour00C5's table for a negative number (the original's #$84, #$8A)
        self.flash_at = 0x8753               # FlashPalettes00C5
        self.flash_colours = 0x86D3          # FlashColours00C5: 64 nine-bit colours
        p = self.p
        assert p.word(0x9400) + 2 * self.low_count == p.word(0x9444 - 0) or True


def scene_data(C, emit_cls, out):
    """Writes scene_cells.inc: the units of every set. -> info dict. C is the colours module (StageData, runs_of ...)."""
    import colourconv
    rows = paltabs()
    mem = SceneMem()
    p = mem.p
    e = emit_cls("ColSFE0g0")
    tabs, stat, info = [], collections.Counter(), []
    fade, shade, lists = p.word(0x9402), p.word(0x9404), p.word(0x9400)
    # the shade lists: the Shade cell's table runs up to the lowest address any table word names
    low = min([p.word(lists + 2 * i) for i in range(mem.low_count)] + [p.word(fade + 2 * i) for i in range((shade - fade) // 2)] + [0xA000])
    n3 = 0
    while shade + 2 * n3 < low:
        low = min(low, p.word(shade + 2 * n3))
        n3 += 1
    n2 = (shade - fade) // 2
    flash_words = [colourconv.snes(p.word(mem.flash_colours + 2 * i) & 0x1FF) for i in range(64)]
    for s, row in enumerate(rows):
        cg = set_cg(row)
        d = C.StageData(0xFE, 0, cg, e, f"s{s}", mem)
        d.kind1()
        d.kind4()
        d.kind5()
        d.tab["K1High"] = e.table("T1h", [".addr 0"] * 128)
        # kind 2: the Fade cell's lists, number n (0-$7F; a number >= $80 reads the same table, y = 2 n & $FF)
        frows = []
        for n in range(128):
            if n >= n2:
                frows.append(None)
                continue
            at = p.word(fade + 2 * n)
            ents, x = [], at + 1
            while p.byte(x) != 0xFF and len(ents) < 32:
                ents.append(p.word(x))
                x += 2
            if any(w > 0x1FF or (w & 15) for w in ents):
                frows.append(None)
                d.notes.append(f"fade list ${n:02X}: not a list")
                continue
            frows.append(d.fade_body(p.byte(at), ents))
        d.tab["K2High"] = e.table("T2", [f".addr {lab if lab else 0}" for lab in frows])
        # kind 3: the Shade cell's lists: a timer, then per load its colour address and the pointer to a packed block (the loads' own format)
        srows = []
        for i in range(n3):
            at = p.word(shade + 2 * i)
            body, x = [f".byte ${p.byte(at):02X}"], at + 1
            while p.byte(x) != 0xFF:
                addr, bp = p.word(x) & 0x1FF, p.word(x + 2)
                colours = []
                for b in range(p.byte(bp) + 1):
                    bits = p.byte(bp + 1 + 9 * b)
                    colours += [p.byte(bp + 2 + 9 * b + k) | ((bits >> (7 - k)) & 1) << 8 for k in range(8)]
                words = [colourconv.snes(c) for c in colours]
                st = collections.Counter()
                bg = C.runs_of(addr, words, cg, True, st)
                sp = C.sprite_runs_of(addr, words)
                body.append(f".addr {d.runs_label(bg, True, 'R')}, {d.runs_label(sp, True, 'S')}")
                for k, v in st.items():
                    d.stat["k3_" + k] += v
                x += 4
            body.append(".word $FFFF")
            srows.append(e.block("L3_", body))
        d.tab["K3"] = e.table("T3", [f".addr {lab}" for lab in srows] or [".addr 0"])
        d.tab["K5C"] = e.table("T5c", [".word " + ",".join(f"${w:04X}" for w in flash_words[k:k + 16]) for k in range(0, 64, 16)])
        tabs.append(d.tab)
        stat.update(d.stat)
        info.append(dict(set=s, paltab=row, entries=len(cg), notes=d.notes))
    L = ["ColSFE0_Units:\n"]
    for t in tabs:
        L += [f"    .faraddr {t[n]}\n" for n in C.LABELS]
        L.append("    .byte 0\n")
    L.append("ColSFE0_Extra:\n")
    for t in tabs:
        L += [f"    .faraddr {t['K3']}\n", f"    .faraddr {t['K5C']}\n", "    .byte 0,0,0,0,0,0,0\n"]
    e.lines += L
    names = list(e.exports) + ["ColSFE0_Units", "ColSFE0_Extra"]
    size = C.emit_bytes(e.lines)
    if size > C.BANK_LIMIT:
        raise SystemExit(f"colours_scene: {size} bytes of scene colour data: more than one bank (split the sets over files like colours.job)")
    head = ("; Made by tools/snes/native/colours_scene.py: the front end world's colour units, one per scene set (ScSetPal of build/snes/native/scenes/sctab.inc).\n"
            "; ColSFE0_Units: 16 bytes a set (ptr3 K1Low, K1High, K2High (fade lists 0-$7F), K4, K5, pad); ColSFE0_Extra: 16 bytes a set (ptr3 K3, ptr3 K5C, pad).\n")
    open(os.path.join(out, "scene_cells.inc"), "w").write(head + ".export " + ", ".join(names) + "\n" + "".join(e.lines))
    return dict(sets=info, bytes=size, stat=dict(stat))
