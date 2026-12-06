#!/usr/bin/env python3
"""sprites.py -- the NATIVE sprite-cell effects' build-time data (snes/native/sprites.s, snes/native_plan/format_sprites.md).

    python3 tools/snes/native/sprites.py

Every run-time pixel edit of a sprite cell that the game does today by PC Engine VRAM word address (obj2_dyn.s ObjVram*, Erode*/Dissolve*/MaskVramWords*,
the HUD digit blend, health bar, boss gauge and flash, the stage/ending fade, Richter's death sweep, stage $84's AndVramWithMask088C, the scene text,
the continue letters) is made here, once, into SNES form:

  * a fixed SNES cell SLOT (a dynamic cell d of obj2's OBJDYN store: 128 bytes, the top two 8 x 8 tiles then the bottom two, 4bpp) for every cell an effect
    edits, per profile;
  * the effect's BYTE OFFSETS on that cell, worked out from the original's word address: PC Engine cell word i = plane i >> 4, row i & 15; its HIGH byte is the
    left 8 pixels (the SNES left tile's byte), its LOW byte the right 8 pixels (the right tile's byte); SNES 4bpp tile: rows 0-7 planes 0/1 at row * 2 + plane,
    planes 2/3 at 16 + row * 2 + plane - 2.  Cell byte offset of the left byte of word i = (row & 8) * 8 + (row & 7) * 2 + (plane & 1) + (plane & 2) * 8, the
    right byte is 32 on.  The engine never decodes a PC Engine address.

Reads (read-only): the disc through tools/snes/assets (disc.py, sprites.py, hud.py) and tools/snes/engine (obj_build.py's functions, obj2_build.py's
discovery helpers, menu_font.py's constants).  Writes only build/snes/native/sprites/ (sprites_tabs.inc, glyphs.bin, letters.bin, text_rows.bin,
slots.txt, summary.txt).
"""
import importlib.util
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ASSETS = os.path.join(TOP, "tools", "snes", "assets")
ENGINE_TOOLS = os.path.join(TOP, "tools", "snes", "engine")
# this file is named sprites.py like tools/snes/assets/sprites.py: the assets directory must come first and this one must not be on the path
sys.path = [p for p in sys.path if p not in ("", HERE)]
sys.path.insert(0, ENGINE_TOOLS)
sys.path.insert(0, ASSETS)
import disc  # noqa: E402
import hud  # noqa: E402
import sprites as assets_sprites  # noqa: E402  (tools/snes/assets/sprites.py)
import obj_build  # noqa: E402
import obj2_build  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "native", "sprites")
OBJ_PROFILES = os.path.join(TOP, "build", "snes", "engine", "obj", "profiles.json")    # tools/snes/engine/obj_build.py: which loads use which obj_ profile
ASM = os.path.join(TOP, "asm", "rondo")
HUD_FIRST = 0x180
OBJDYN_N = 96                       # obj_defs.inc
CELL = 128


# ---- the geometry: PC Engine cell word -> SNES cell byte ------------------------------------------------------------------------------------------------
def woff(i):
    """The offset (0-127) of the LEFT byte of the PC Engine cell word i (the right byte is 32 on): plane = i >> 4, row = i & 15."""
    plane, row = i >> 4, i & 15
    return (row & 8) * 8 + (row & 7) * 2 + (plane & 1) + (plane & 2) * 8


def check_geometry():
    """Proof that woff is the layout obj_build.cell_blob makes: scatter 64 words by woff and compare with cell_blob on a pseudo-random cell and on single words."""
    import random
    rnd = random.Random(7)
    for trial in range(40):
        words = [rnd.getrandbits(16) for _ in range(64)] if trial < 20 else [0] * 64
        if trial >= 20:
            words[(trial - 20) * 3 % 64] = 0xFFFF
        blob, _ = obj_build.cell_blob(words)
        mine = bytearray(CELL)
        for i, w in enumerate(words):
            mine[woff(i)] = w >> 8
            mine[woff(i) + 32] = w & 0xFF
        if bytes(mine) != blob:
            raise SystemExit(f"sprites.py: woff disagrees with obj_build.cell_blob on trial {trial}")
    return 40


def cell_image_from_words(words):
    """A 64-word PC Engine cell -> the 128 bytes (SNES order) by woff."""
    img = bytearray(CELL)
    for i, w in enumerate(words):
        img[woff(i)] = w >> 8
        img[woff(i) + 32] = w & 0xFF
    return bytes(img)


# ---- the memory images ----------------------------------------------------------------------------------------------------------------------------------
def stage_list():
    first = disc.Memory()
    out = []
    for s in range(0x11):
        if first.kernel(0x74B1 + s, 1)[0] or s == 0:
            out.append(s)
    for s in range(15):
        if first.kernel(0x74C2 + s, 1)[0] or s == 0:
            out.append(0x80 | s)
    return out


def stage_image(stage, character=0):
    m = disc.Memory()
    m.start()
    m.stage(stage & 0x7F, character, secret=bool(stage & 0x80))
    return m


def prof_id(stage):
    """This file's own profile id of a stage byte: (stage & $1F) | (stage >> 2 & $20), 0-$10 and $20-$2E. (obj_build.py's slot (stage & $0F) | (stage >> 3 & $10) gives stage $10 the
    slot of stage $00: its profile overwrites stage 00's in ObjStageProfile; reported in format_sprites.md section 7, not copied here.)"""
    return (stage & 0x1F) | ((stage >> 2) & 0x20)


def rd(m, bank, addr, n):
    o = addr & 0x1FFF
    return bytes(m.bank[bank][o:o + n])


def words_le(b):
    return [b[i] | b[i + 1] << 8 for i in range(0, len(b) - 1, 2)]


class Slots:
    """The slot map of one profile: pattern cell -> slot, in the order the cells are asked for; mode per cell (0 ROM copy as it is, 1 ROM copy and the colour mask
    opened (the effect adds pixels), 2 starts zeroed and the mask opened)."""

    def __init__(self):
        self.cells = []
        self.mode = {}

    def add(self, cell, mode=0):
        if cell not in self.mode:
            self.cells.append(cell)
            self.mode[cell] = mode
        else:
            self.mode[cell] = max(self.mode[cell], mode)
        return self.cells.index(cell)

    def slot(self, cell):
        return self.cells.index(cell)

    def rows(self):
        return [(c, self.mode[c]) for c in self.cells]


def cell_of(addr, aligned=True):
    if aligned and addr & 63:
        raise SystemExit(f"sprites.py: address ${addr:04X} is not a cell address")
    return addr >> 6


# ---- the original's tables, read from a stage image -------------------------------------------------------------------------------------------------------
def overlay_tables(m):
    """The stage program's tables (bank $6B), the same bytes in every stage image (checked by the caller)."""
    return {
        "mask_offsets": rd(m, 0x6B, 0x9149, 8),          # StageMaskOffsets (tools/snes/logic/gamedata.py)
        "fade_rows": rd(m, 0x6B, 0x9056, 16),            # StageEndingFadeRows (asm/rondo/object/stage_ending.s StepStageEndingFade)
        "flash_addr": rd(m, 0x6B, 0x8D0D, 16),           # BossFlashAddresses (asm/rondo/object/stage_boss_flash.s)
        "flash_masks": rd(m, 0x6B, 0x8D1D, 8),           # BossFlashMasks
        "clear_lo": rd(m, 0x6B, 0x9327, 16),             # StageClearBitLo (peer_findings.md: Lo and Hi overlap: one 16-entry table each side)
        "clear_hi": rd(m, 0x6B, 0x932F, 16),
    }


# ---- the effects, as the original does them ---------------------------------------------------------------------------------------------------------------
def routine_tables():
    """obj2_build.py's discovery, without writing anything: for every Erode/Dissolve routine its overlay key and its address table."""
    pick = open(os.path.join(ASM, "object", "pickup_b.s")).read()
    diss = open(os.path.join(ASM, "object", "dissolve_b.s")).read()
    pb, db = obj2_build.blocks(pick), obj2_build.blocks(diss)
    eq_p, eq_d = obj2_build.equates(pick), obj2_build.equates(diss)
    fin = obj2_build.Finder()
    ops = {}
    for name, (run, text) in list(pb.items()) + list(db.items()):
        if name.startswith("ErodeVramWords") or name.startswith("DissolveWords"):
            code = "\n".join(l for l in text.split("\n") if not l.startswith(";"))
            if "and z:zTemp01" in code:
                ops[name] = "And"
            elif "asl a" in code and "lsr a" in code:
                ops[name] = "Shift"
            else:
                raise SystemExit(f"sprites.py: cannot tell what {name} does")
    erode, steps = [], []
    for name, (run, text) in sorted(pb.items()):
        if not re.match(r"ErodePattern[0-9A-F]+$", name):
            continue
        tab = eq_p[name + "Patterns"]
        callee = re.search(r"jsr (ErodeVramWords\w+)", text).group(1)
        fixed = bytes((0x8A, 0x0A, 0xA8, 0xB9, tab & 255, tab >> 8))
        key, m, b = fin.find(run, tab, fixed)
        erode.append(dict(name=name, callee=callee, op=ops[callee], key=key, words=obj2_build.table_words(m.bank[b], tab), src="asm/rondo/object/pickup_b.s"))
    for name, (run, text) in sorted(db.items()):
        if not re.match(r"DissolveStep[0-9A-F]+$", name):
            continue
        tab = eq_d[name + "Patterns"]
        clock = re.search(r"lda a:(OBJ_DISSOLVE_CLOCK_\w+),x\n\s+and #\$(\w+)", text)
        phase = re.search(r"lda a:(OBJ_DISSOLVE_PHASE_\w+),x\n\s+jsr (\w+)", text)
        add = re.search(r"clc\n\s+adc #\$(\w+)\n\s+and #\$(\w+)", text)
        words = re.search(r"jsr (DissolveWords\w+)", text).group(1)
        fixed = bytes((0xB9, tab & 255, tab >> 8))
        hit = None
        for key in fin.list:
            m = fin.memory(key)
            for b, mem in m.bank.items():
                o = run & 0x1FFF
                if mem[o] == 0xBD and fixed in bytes(mem[o:o + 80]):
                    hit = (key, m, b)
                    break
            if hit:
                break
        key, m, b = hit
        steps.append(dict(name=name, callee=words, op=ops[words], key=key, words=obj2_build.table_words(m.bank[b], tab, 64),
                          clock=clock.groups(), phase=phase.groups(), add=add.groups(), src="asm/rondo/object/dissolve_b.s"))
    return erode, steps, fin


def key_stage(key):
    """obj2_build's key ('stage', n) / ('secret', n) -> the stage byte."""
    return key[1] | (0x80 if key[0] == "secret" else 0)


# the address tables the GAME's own routines read (snes/game @disc lines) and hand to the words routines: name, stage byte, bank, address, words, caller, original
EXTRA_TABLES = [
    ("DissolveStepWorkO12DC", 0x0C, 0x71, 0xC01D, 13, "DissolveWords12DA365", "snes/game/calls_b13.s:243-272 (DissolveStepWorkO12DC 70:BFEF)"),
    ("DissolveStripX093F", 0x05, 0x71, 0xD465, 10, "DissolveWords093F", "snes/game/stage05_objects_d.s:105,722 (DissolveStripX093F 71:D454)"),
    ("WipeVramBlock0AA0", 0x06, 0x71, 0xDBDF, 10, "MaskVramWords0AA0", "snes/game/stage06_calls_c.s:134,3863 (WipeVramBlock0AA0 71:DBCE)"),
]


def hud_group_cells(h, tabs, m0):
    """Every cell the HUD effects touch (for the slot map) with its mode, and the tables of the effects themselves (offsets filled in once slots exist)."""
    cells = {}

    def add(c, mode):
        cells[c] = max(cells.get(c, 0), mode)
    # digits: five words from each pair's address, and the odd step's second pair
    for step in range(11):
        for y in range(5):
            a = h.tile_address(step) + y
            add(a >> 6, 1)
            if step & 1:
                add((h.tile_address(step + 1) + y) >> 6, 1)
    for lv in range(1, hud.HEALTH_FULL + 1):
        add(h.bar_address(lv) >> 6, 1)
    for sh in range(1, 0x5F):
        add(gauge_address(sh) >> 6, 1)
    for k in range(8):
        add(words_le(tabs["flash_addr"])[k] >> 6, 0)
    for r in range(4):
        addr, cols, step = tabs["fade_rows"][4 * r] | tabs["fade_rows"][4 * r + 1] << 8, tabs["fade_rows"][4 * r + 2], tabs["fade_rows"][4 * r + 3]
        for c in range(cols):
            add(cell_of(addr + c * step), 0)
    for j in range(6):
        add(0x182 + j, 0)
    # the continue screen's eight letters ($6E00 + $40 each = cells $1B8-$1BF: asm/rondo/menu/continue_screen.s LetterPlace 75:811F): the continue screen runs in the
    # stage's load (ModeDead calls ContinueFrame, overlay bank $75 the kernel's start loaded; no scene is loaded for it), so its cells are slots of every stage
    # profile; they are already the fade's (mode 0); mode 1 opens their colour mask (the letters' pixels are written over them: ClearVramRows clears them first)
    for n in range(8):
        add(0x1B8 + n, 1)
    return cells


def gauge_address(shown):
    """SetGaugeAddress (asm/rondo/object/stage_gauge.s 6B:8CC4): $7D00 + $40 + the low nibble of ($5E - value) + its high nibble * 8, plus $1C0 from value $3F."""
    v = (0x5E - shown) & 0xFF
    return (0x7D00 + 0x40 + (v & 0x0F) + ((v & 0xF0) << 3) + (0x1C0 if shown >= 0x3F else 0)) & 0xFFFF


# ---- the text font -> glyph cell images (the System Card's 12 dot font, expand_12dot_glyph) -------------------------------------------------------------------
def font_glyphs():
    import menu_font
    img = open(menu_font.IMAGE, "rb").read()
    rows = [img[menu_font.ROW_TABLE_AT + 2 * k] | img[menu_font.ROW_TABLE_AT + 2 * k + 1] << 8 for k in range(menu_font.ROWS)]
    total = rows[-1] + 94
    return img, total, menu_font


CARD_16DOT_AT = 0x10000            # ex_getfnt with _DH = 0 (Scene58TextWrite: zBiosDh 0): the glyph at card image offset $10000 + number * 32, 16 rows of (left, right)
TEXT_SCENES = ((48, 0x59, 0x89E2, 0x8A82, 0x88C6, "58"), (49, 0x5B, 0x88F4, 0x8994, 0x87D8, "5A"))   # profile, disc scene, Scene..TextLines, ..TextLineData, ..BlankGlyphBlank
TEXT_LINES = 80                    # `@disc ptrs Scene58TextLines 6B:89E2 80` (scene_text_c.s), Scene5ATextLines 6B:88F4 80 (scene_text_c_b.s)
TEXT_DATA = 1008                   # the line data's bytes (the same @disc lines)
PATTERN_BANK = 0x68 + 0x0A         # Scene58Step 6B:8000: zRamBaseBank + $0A at MPR5 ($A000-$BFFF); the $5A overlay has the same bytes there
STX_UNIT = 30000                   # a FIXED data unit


def sjis_to_font_index(ah, al, rows):
    """The System Card's sjis_to_font_index (build/syscard/image.s, card $F1E3), instruction by instruction: Shift-JIS (ah, al) -> the glyph number, None refused."""
    a = (ah - 0x81) & 0xFF                      # sec / sbc #$81
    if a >= 0x6F:
        return None
    if a >= 0x1F:
        if a < 0x3F:
            return None
        a = (a - 0x40) & 0xFF                   # sbc #$40, C set by the cmp
    c = a >> 7                                  # asl a: C the old bit 7 (the path from cmp #$1F's bcc has C clear and bit 7 clear)
    a = (a << 1) & 0xFF
    cah = (a + 0x21 + c) & 0xFF                 # adc #$21
    a = al - 0x40                               # sec / sbc #$40
    a &= 0xFF
    if a >= 0xBD or a == 0x3F:
        return None
    if a < 0x3F:
        a += 1
    if a >= 0x5F:
        cah = (cah + 1) & 0xFF
        a = (a - 0x3E) & 0xFF
    else:
        a = (a + 0x20) & 0xFF
    cal = a
    if cah == 0x23:
        if cal >= 0x61:
            cal -= 6
        if cal >= 0x41:
            cal -= 7
        cal = (cal - 0x0F) & 0xFF
        row = cah
    elif cah == 0x26:
        if cal >= 0x41:
            cal -= 8
        row = cah
    elif cah == 0x27:
        if cal >= 0x51:
            cal -= 0x0F
        row = cah
    elif cah < 0x28:
        row = cah
    elif cah < 0x30 or cah >= 0x50:
        return None
    else:
        row = cah - 8
    return ((cal - 0x21) & 0xFF) + rows[(row - 0x21) & 0xFF]


def text_data(summary):
    """The scene text in SNES form (format_sprites.md 7.7), from the disc: every line of Scene58TextLines / Scene5ATextLines. A font line's code pairs (Shift-JIS, read by
    Scene58TextWrite into zBiosAh / zBiosAl and given to the card's ex_getfnt with _DH 0) become glyph images: the card's 16 x 16 glyph (sjis_to_font_index, the glyph's
    32 bytes at $10000 + number * 32) drawn as Scene58TextDrawGlyph draws it on a cleared cell (glyph_image); code $E0 is the overlay's blank glyph (BlankGlyphBlank,
    32 bytes) drawn the same way; a code the card refuses leaves the buffer as the glyph before it (ex_getfnt returns without writing), so it draws that one again.
    A pattern line's codes (Scene58TextPatterns) are cells of the bank at $A000: $B000 + code * $80, 128 bytes as words -> SNES cell.
    -> (glyph images, per scene {line: [glyph image numbers]}, per scene {code: 128-byte cell}, per scene [the five row cells])."""
    import menu_font
    cimg = open(menu_font.IMAGE, "rb").read()
    rows = [cimg[menu_font.ROW_TABLE_AT + 2 * k] | cimg[menu_font.ROW_TABLE_AT + 2 * k + 1] << 8 for k in range(menu_font.ROWS)]
    images, index = [], {}

    def image_of(key, rows16):
        if key not in index:
            index[key] = len(images)
            images.append(glyph_image(rows16))
        return index[key]
    per_scene, pats, textrows = {}, {}, {}
    for pid, scene, tab, data, blank_at, name in TEXT_SCENES:
        m = disc.Memory()
        m.start()
        m.scene(scene)
        b = m.bank[0x6B]
        r6 = lambda a: b[a - 0x8000]
        blank = [(r6(blank_at + 2 * k), r6(blank_at + 2 * k + 1)) for k in range(16)]
        lines = {}
        pcodes = set()
        nrefused = 0
        for k in range(TEXT_LINES):
            p = r6(tab + 2 * k) | r6(tab + 2 * k + 1) << 8
            if not data <= p < data + TEXT_DATA:
                continue
            if r6(p + 1) & 0x80:                                    # a pattern line (Scene58TextWrite: bit 7 of the attribute)
                g = 0
                while True:
                    c = r6(p + 2 + g)
                    if c != 0x20:
                        pcodes.add(c)
                    g += 1
                    if r6(p + 2 + g) & 0x80:
                        break
                if g > 16:
                    raise SystemExit(f"sprites.py: scene {name} line {k}: {g} codes, more than a line place's 16 cells")
                continue
            out, g, last = [], 0, None
            while True:
                ah = r6(p + 2 + 2 * g)
                if ah == 0:
                    break
                al = r6(p + 3 + 2 * g)
                if ah == 0xE0:
                    last = image_of("blank" + name, blank)
                else:
                    gi = sjis_to_font_index(ah, al, rows)
                    if gi is None:
                        nrefused += 1
                        if last is None:
                            raise SystemExit(f"sprites.py: scene {name} line {k}: a refused first code (the buffer's content is not known here)")
                    else:
                        at = CARD_16DOT_AT + gi * 32
                        last = image_of(gi, [(cimg[at + 2 * j], cimg[at + 2 * j + 1]) for j in range(16)])
                out.append(last)
                g += 1
            if g > 16:
                raise SystemExit(f"sprites.py: scene {name} line {k}: {g} glyphs, more than a line place's 16 cells")
            lines[k] = out
        for c in pcodes:
            if c * 0x80 + 0x80 > 0x1000:
                raise SystemExit(f"sprites.py: scene {name}: pattern code ${c:02X} reads past $BFFF (the bank at $C000 is not known here)")
        pats[pid] = {c: cell_image_from_words(words_le(rd(m, PATTERN_BANK, 0xB000 + c * 0x80, 128))) for c in pcodes}
        textrows[pid] = [cell_image_from_words(words_le(rd(m, PATTERN_BANK, a, 128))) for a in obj2_rows(a_rows=True)]
        per_scene[pid] = lines
        summary.append(f"scene text {name}: {len(lines)} font lines, {sum(len(v) for v in lines.values())} glyphs drawn, {nrefused} codes the card refuses; "
                       f"pattern codes {' '.join('%02X' % c for c in sorted(pcodes))}")
    summary.append(f"scene text: {len(images)} distinct glyph images ({len(images) * 64} bytes) for both scenes")
    return images, per_scene, pats, textrows


def write_text_units(images, per_scene, pats, textrows, letters, summary):
    """The text's ROM data as FIXED data units build/snes/native/sprites/stxNN.inc (stubs snes/engine/native_sty9NN.s: a stem gamebuild.py's DATA_RE already
    takes): SprGlyphImg (64 bytes a glyph image), SprTextLineOfs (per scene 80 words: line -> word index in SprTextGlyphNo, $FFFF none), SprTextGlyphNo (words),
    SprPatImg (per scene 32 cells of 128 bytes: pattern code 0-$1F), SprTextRowImg (per scene five cells), SprLetterImg (Richter's eight letters, then Maria's)."""
    blobs = []
    blobs.append(("SprGlyphImg", b"".join(images)))
    gno, ofs = [], []
    for pid, *_ in TEXT_SCENES:
        for k in range(TEXT_LINES):
            if k in per_scene[pid]:
                ofs.append(len(gno))
                gno += per_scene[pid][k]
            else:
                ofs.append(0xFFFF)
    blobs.append(("SprTextLineOfs", b"".join(v.to_bytes(2, "little") for v in ofs)))
    blobs.append(("SprTextGlyphNo", b"".join(v.to_bytes(2, "little") for v in gno) or bytes(2)))
    pat = bytearray()
    for pid, *_ in TEXT_SCENES:
        for c in range(32):
            pat += pats[pid].get(c, bytes(128))
    blobs.append(("SprPatImg", bytes(pat)))
    blobs.append(("SprTextRowImg", b"".join(textrows[48] + textrows[49])))
    blobs.append(("SprLetterImg", b"".join(letters)))
    units = []
    for lab, data in blobs:
        if len(data) > STX_UNIT:
            raise SystemExit(f"sprites.py: {lab} is {len(data)} bytes, more than a FIXED unit")
        for u in units:
            if u[1] + len(data) <= STX_UNIT:
                u[0].append((lab, data))
                u[1] += len(data)
                break
        else:
            units.append([[(lab, data)], len(data)])
    stub_dir = os.path.join(TOP, "snes", "engine")
    for f in os.listdir(stub_dir):
        if re.match(r"^native_sty9\d\d\.s$", f):
            os.remove(os.path.join(stub_dir, f))
    for k, (items, size) in enumerate(units):
        stem = "stx%02d" % k
        binp = os.path.join(OUT, stem + ".bin")
        open(binp, "wb").write(b"".join(d for lab, d in items))
        L = [f"; Made by tools/snes/native/sprites.py: the scene text's and the continue letters' data, FIXED unit {k} ({size} bytes)", ".p816"]
        L.append(".export " + ", ".join(lab for lab, d in items))
        L.append(f"{stem}_start:")
        L.append(f'    .incbin "build/snes/native/sprites/{stem}.bin"')
        off = 0
        for lab, d in items:
            L.append(f"{lab} = {stem}_start + {off}")
            off += len(d)
        open(os.path.join(OUT, stem + ".inc"), "w").write("\n".join(L) + "\n")
        with open(os.path.join(stub_dir, "native_sty9%02d.s" % k), "w") as f:
            f.write(f"; native sprite text and letters: FIXED data unit {k}: build product of tools/snes/native/sprites.py (build/snes/native/sprites/{stem}.inc)\n"
                    f'.p816\n.segment "CODE"\n.include "build/snes/native/sprites/{stem}.inc"\n')
    summary.append("text data units: " + ", ".join(f"native_sty9{k:02d} ({size} bytes: {' '.join(lab for lab, d in items)})" for k, (items, size) in enumerate(units)))


def expand_12dot(g18):
    """build/syscard/image.s expand_12dot_glyph (card $F2CC): 18 bytes = twelve rows of twelve dots -> sixteen rows of (left byte, right byte); the last four rows clear."""
    out = []
    for k in range(0, 18, 3):
        b0, b1, b2 = g18[k], g18[k + 1], g18[k + 2]
        out.append((b0, b1 & 0xF0))
        out.append((((b1 << 4) | (b2 >> 4)) & 0xFF, (b2 << 4) & 0xF0))
    out += [(0, 0)] * 4
    return out


def glyph_image(rows16):
    """Scene58TextDrawGlyph (asm/rondo/menu/scene_text_c.s 267C:0E6) on a cleared cell: W[r] = (left, right) row r of the 16 x 16 glyph; plane 0 row r |= W[r];
    plane 1 row r+1 |= W[r]; then S = W >> 1 (16 bits: lsr left, ror right) and plane 1 row r |= S[r], plane 1 row r+1 |= S[r].  Returned as the 64 bytes of planes 0/1:
    tile t = (row >> 3) * 2 + side (0 left, 1 right), byte t * 16 + (row & 7) * 2 + plane."""
    W = [(l << 8) | r for l, r in rows16]
    S = [w >> 1 for w in W]
    p0 = list(W)
    p1 = [0] * 16
    for r in range(16):
        p1[r] |= S[r]
        if r >= 1:
            p1[r] |= W[r - 1] | S[r - 1]
    out = bytearray(64)
    for r in range(16):
        for plane, word in ((0, p0[r]), (1, p1[r])):
            for side, byte in ((0, word >> 8), (1, word & 0xFF)):
                t = (r >> 3) * 2 + side
                out[t * 16 + (r & 7) * 2 + plane] = byte
    return bytes(out)



# ---- the proof: the original's operation on PC Engine words against the build's byte tables on the SNES cell ----------------------------------------------------
def selfcheck(T, h0, hud_cells, hud_slot, tabs, text, glyph_image, expand_12dot, img, mf):
    import random
    rnd = random.Random(11)
    res = []

    def to_snes(words):
        return bytearray(cell_image_from_words(words))

    def rand_cell():
        return [rnd.getrandbits(16) for _ in range(64)]

    # shift (ErodeVramWords05CA43C: low byte << 1, high byte >> 1), on the cell as two bytes sets
    n = 0
    for _ in range(50):
        w = rand_cell()
        want = to_snes([((((x >> 8) >> 1) & 0xFF) << 8) | (((x & 0xFF) << 1) & 0xFF) for x in w])
        got = to_snes(w)
        for b in range(128):
            if (b & 32) == 0:
                got[b] = got[b] >> 1
            else:
                got[b] = (got[b] << 1) & 0xFF
        assert bytes(got) == bytes(want)
        n += 1
    res.append(f"proof shift: {n} random cells: the engine's byte rule (left tile bytes >> 1, right tile bytes << 1) = the original's word rule on every word")
    # dissolve rows: words of rows r & 3 = t in the four planes, hi &= left mask, lo &= right mask
    n = 0
    for t in range(4):
        for _ in range(20):
            w = rand_cell()
            ml, mr = rnd.getrandbits(8), rnd.getrandbits(8)
            w2 = list(w)
            for p in range(4):
                for r in range(16):
                    if r & 3 == t:
                        i = p * 16 + r
                        w2[i] = (((w[i] >> 8) & ml) << 8) | ((w[i] & 0xFF) & mr)
            got = to_snes(w)
            for k in range(16):
                o = T["phase"][t * 16 + k]
                got[o] &= ml
                got[o + 32] &= mr
            assert bytes(got) == bytes(to_snes(w2)), t
            n += 1
    res.append(f"proof dissolve (SprPhaseOff): {n} cells, 4 phases: = Obj2WordsAnd / DissolveWords0E0A260's rows r & 3 = phase in all four planes")
    # four words $10 apart (0D6C, death sweep, 088C)
    n = 0
    for row in range(16):
        w = rand_cell()
        ml, mr = rnd.getrandbits(8), rnd.getrandbits(8)
        w2 = list(w)
        for k in range(4):
            i = row + 16 * k
            w2[i] = (((w[i] >> 8) & ml) << 8) | ((w[i] & 0xFF) & mr)
        got = to_snes(w)
        for p in range(4):
            o = T["rowoff"][row * 4 + p]
            got[o] &= ml
            got[o + 32] &= mr
        assert bytes(got) == bytes(to_snes(w2)), row
        n += 1
    res.append(f"proof four words $10 apart (SprRowOff): {n} rows: = MaskVramWords0D6C / StageClearBitRows / AndVramWithMask088C's four AND-ed words")
    # HUD digits: hud.py's draw (the original's routine as the game's C does it) on a model of the HUD cells against SprHudDest/SprHudGlyph
    class Vram(dict):
        pass
    rows_ok = 0
    for step in range(0, 11):
        for row in range(16):
            vr = {}
            for c in hud_cells:
                for i in range(64):
                    vr[c * 64 + i] = rnd.getrandbits(16)
            snes = {c: to_snes([vr[c * 64 + i] for i in range(64)]) for c in hud_cells}
            vdc = hud.Vdc(dict(vr), 1)
            vdc.vram = {a: v for a, v in vr.items()}
            class Wrap(dict):
                def __getitem__(self, k):
                    return dict.get(self, k, 0)
            vdc.vram = Wrap(vr)
            h0.draw(vdc, step, row)
            # the build's tables
            for y in range(5):
                v = h0.stage_byte(h0.rows + 5 * row + y)
                pa, pb = glyph_part = ((v << 2) & 0xFF, v >> 6)
                assert T["hudglyph"][(row * 5 + y) * 2:(row * 5 + y) * 2 + 2] == [pa, pb]
                rec = T["huddest"][(step * 5 + y) * 6:(step * 5 + y) * 6 + 6]
                for ofs, keep, part in ((rec[0] | rec[1] << 8, rec[2], pa), (rec[3] | rec[4] << 8, rec[5], pb)):
                    sl, off = ofs // CELL, ofs % CELL
                    c = hud_cells[sl]
                    snes[c][off] = (snes[c][off] & keep) | part
            for c in hud_cells:
                want = to_snes([vdc.vram[c * 64 + i] for i in range(64)])
                assert bytes(snes[c]) == bytes(want), (step, row, hex(c))
            rows_ok += 1
    res.append(f"proof HUD digits: {rows_ok} (step, glyph row) draws on random HUD cells: hud.py's BlendStageTileRows model = SprHudDest / SprHudGlyph byte patches, every HUD cell equal")
    # health bar and gauge
    for lv in range(1, hud.HEALTH_FULL + 1):
        a = h0.bar_address(lv)
        c, i = a >> 6, a & 63
        w = rnd.getrandbits(16)
        sn = bytearray(128)
        sn[woff(i)] = w >> 8
        ofs = T["health"][lv]
        assert hud_cells[ofs // CELL] == c and ofs % CELL == woff(i)
    for sh in range(1, 0x5F):
        a = gauge_address(sh)
        c, i = a >> 6, a & 63
        ofs = T["gauge"][sh]
        assert hud_cells[ofs // CELL] == c and ofs % CELL == woff(i) + 32
    res.append(f"proof health bar ({hud.HEALTH_FULL} levels, left byte of word) and boss gauge (94 values, right byte of word): offsets name the cell and byte of the original's address")
    # fade: MaskVramRowsRandom on a cell
    mo = list(tabs["mask_offsets"])
    n = 0
    for rows in range(1, 16):
        for _ in range(8):
            w = rand_cell()
            r2, r3 = rnd.getrandbits(8), rnd.getrandbits(8)
            buf = bytearray(128)
            for k in range(64):                      # the read loop: x = $80, $7E ...: lo -> buf[x-1], hi -> buf[x-2]
                x = 0x80 - 2 * k
                buf[x - 1] = w[k] & 0xFF
                buf[x - 2] = w[k] >> 8
            m1 = (((r2 >> 1) | 0x80) | r2) & 0xFF
            for r in range(rows - 1):
                for k in range(8):
                    y = mo[k] + 2 * r
                    buf[y] = buf[y + 2] & m1
            m2 = r2 | r3
            for r in range(rows):
                for k in range(8):
                    y = mo[k] + 2 * r
                    buf[y] &= m2
            w2 = []
            for k in range(64):
                x = 0x80 - 2 * k
                w2.append(buf[x - 1] | buf[x - 2] << 8)
            got = to_snes(w)
            ops = T["fade"]
            m1w, m2w = m1 * 0x101, m2 * 0x101
            gw = bytearray(got)
            for r in range(rows - 1):
                for j in range(4):
                    d, sidx = ops[(r * 4 + j) * 2], ops[(r * 4 + j) * 2 + 1]
                    v = (gw[sidx] | gw[sidx + 1] << 8) & m1w
                    gw[d], gw[d + 1] = v & 0xFF, v >> 8
            for r in range(rows):
                for j in range(4):
                    d = ops[(r * 4 + j) * 2]
                    v = (gw[d] | gw[d + 1] << 8) & m2w
                    gw[d], gw[d + 1] = v & 0xFF, v >> 8
            got = gw
            assert bytes(got) == bytes(to_snes(w2)), rows
            n += 1
    res.append(f"proof stage/ending fade (SprFadeWordOps, 16-bit lane words): {n} cells x row counts 1-15: MaskVramRowsRandom's buffer algorithm (read, copy rows, in-place rows, write back) = the byte rows on the SNES cell")
    # scene text glyph: Scene58TextDrawGlyph on a cleared cell
    n = 0
    for g in (0, 1, 33, 500, 1000, 2000, 3000, mf_total(img, mf) - 1):
        at = mf.FONT_AT + g * mf.GLYPH
        rows16 = expand_12dot(img[at:at + mf.GLYPH])
        buf = bytearray()
        for l, r in rows16:
            buf += bytes((l, r))
        words = [0] * 64
        def draw(buf, plane, row0, count):
            for k in range(count):
                i = plane * 16 + row0 + k
                words[i] |= (buf[2 * k] << 8) | buf[2 * k + 1]
        draw(buf, 0, 0, 16)                                 # quarter 1: address +0, $10 words
        draw(buf, 1, 1, 15)                                 # quarter 2: +$11, 15 words
        sh = bytearray(buf)
        for x in range(0, 32, 2):                           # Scene58TextShiftGlyph: lsr hi, ror lo
            hi, lo = sh[x], sh[x + 1]
            lo = (lo >> 1) | ((hi & 1) << 7)
            hi >>= 1
            sh[x], sh[x + 1] = hi, lo
        draw(sh, 1, 0, 16)                                  # quarter 3: +$10
        draw(sh, 1, 1, 15)                                  # quarter 4: +$11
        want = cell_image_from_words(words)
        im = glyph_image(rows16)
        got = bytearray(128)
        for t in range(4):
            for j in range(16):
                got[t * 32 + j] |= im[t * 16 + j]
        assert bytes(got) == want, g
        n += 1
    res.append(f"proof scene text glyph (SprGlyphImg): {n} glyphs: Scene58TextDrawGlyph's four ORed quarters and shift on PC Engine words = the 64-byte image ORed on the SNES cell")
    return res


def mf_total(img, mf):
    rows = [img[mf.ROW_TABLE_AT + 2 * k] | img[mf.ROW_TABLE_AT + 2 * k + 1] << 8 for k in range(mf.ROWS)]
    return rows[-1] + 94



# ---- the emitters -------------------------------------------------------------------------------------------------------------------------------------------
class Out:
    def __init__(self):
        self.lines = []

    def __call__(self, s=""):
        self.lines.append(s)

    def bytes(self, label, data, per=16, comment=""):
        self(f"{label}:" + (f"            ; {comment}" if comment else ""))
        for i in range(0, len(data), per):
            self("    .byte " + ", ".join(f"${v:02X}" for v in data[i:i + per]))
        self(f".global {label}")

    def words(self, label, data, per=8, comment=""):
        self(f"{label}:" + (f"            ; {comment}" if comment else ""))
        for i in range(0, len(data), per):
            self("    .word " + ", ".join(f"${v:04X}" for v in data[i:i + per]))
        self(f".global {label}")


def build():
    os.makedirs(OUT, exist_ok=True)
    out = Out()
    summary = []
    notes = []
    ngeo = check_geometry()
    summary.append(f"geometry: woff() agrees with obj_build.cell_blob on {ngeo} cells (20 random, 20 single-word)")

    stages = stage_list()
    imgs = {s: stage_image(s) for s in stages}
    m0 = imgs[0]
    h0 = hud.Hud(m0)
    # ---- the tables every stage must hold alike (the HUD/fade/mask data is the stage program's: checked, not assumed)
    ref = overlay_tables(m0)
    ref_hud = (tuple(h0.tile_address(2 * i) for i in range(6)), tuple(h0.stage_byte(h0.rows + k) for k in range(80)), h0.bar_full, h0.bar_base)
    for s in stages:
        t = overlay_tables(imgs[s])
        if t != ref:
            raise SystemExit(f"sprites.py: stage {s:02X}'s overlay tables differ from stage 00's")
        hh = hud.Hud(imgs[s])
        got = (tuple(hh.tile_address(2 * i) for i in range(6)), tuple(hh.stage_byte(hh.rows + k) for k in range(80)), hh.bar_full, hh.bar_base)
        if got != ref_hud:
            raise SystemExit(f"sprites.py: stage {s:02X}'s HUD tables differ from stage 00's")
    # StageDrawDigit3CD's place table (6B:8D09 of sector 134D's program, hud_digits.s @disc) is the same six words as StageTileVramAddress: the digit draw uses SprHudDest
    raw = m0.disc[0x134D * disc.SECTOR + 0x0D09:0x134D * disc.SECTOR + 0x0D09 + 12]
    if tuple(words_le(raw)) != ref_hud[0]:
        raise SystemExit("sprites.py: StageDigitAddresses3CD (134D 6B:8D09) differs from StageTileVramAddress")
    summary.append(f"overlay tables (StageMaskOffsets, StageEndingFadeRows, BossFlashAddresses/Masks, StageClearBitLo/Hi, HUD digit addresses and StageTileRows, "
                   f"health bar base): identical in all {len(stages)} stage images; StageDigitAddresses3CD (134D 6B:8D09) = StageTileVramAddress")
    tabs = ref

    # the 16-entry column masks: right byte (low) and left byte (high); the three users' tables are the same bytes (checked)
    m8 = imgs[8]
    lo16, hi16 = rd(m8, 0x74, 0xDF6B, 16), rd(m8, 0x74, 0xDF73, 16)                      # MaskVramWords0D6CMasksLo / Hi, read 16 on (asm/rondo/object/stage08_calls_c.s)
    if lo16 != tabs["clear_lo"] or hi16 != tabs["clear_hi"]:
        raise SystemExit("sprites.py: MaskVramWords0D6C's mask tables and StageClearBitLo/Hi differ")
    for k in range(16):
        want_lo = 0xFF if k >= 8 else (0xFF ^ (0x80 >> k))
        want_hi = (0xFF ^ (0x80 >> (k - 8))) if k >= 8 else 0xFF
        assert lo16[k] == want_lo and hi16[k] == want_hi, k
    summary.append("column masks: MaskVramWords0D6C's Lo/Hi (74:DF6B/DF73, 16 entries) = StageClearBitLo/Hi (6B:9327/932F): entry k clears pixel column k "
                   "(right byte for k < 8, left byte from 8)")

    # ---- the HUD group: slots 0.. in every stage profile
    hudc = hud_group_cells(h0, tabs, m0)
    hud_cells = sorted(hudc)
    hud_slot = {c: i for i, c in enumerate(hud_cells)}
    nh = len(hud_cells)
    summary.append(f"HUD group: {nh} cells = slots 0-{nh - 1} in every stage profile: " + " ".join(f"{c:03X}" for c in hud_cells))

    def store(addr_word):
        """(slot * 128 + the LEFT byte offset) of the word at PC Engine address addr_word of a HUD-group cell."""
        c, i = addr_word >> 6, addr_word & 63
        return hud_slot[c] * CELL + woff(i)

    # ---- global offset tables
    out("; Made by tools/snes/native/sprites.py (never edited by hand): the native sprite-cell effects' tables (snes/native_plan/format_sprites.md).")
    out(".p816")
    # no .segment here: the including file (snes/native/sprites.s) owns its segment (the build renames it C_sprites; a CODE here moved the routines after the include to bank 0)
    out("")
    T = {}
    out.bytes("SprWordOff", [woff(i) for i in range(64)], comment="LEFT byte offset of word i of a cell (plane i >> 4, row i & 15); the right byte is +32")
    phase = [woff(p * 16 + (t + 4 * j)) for t in range(4) for j in range(4) for p in range(4)]
    T["phase"] = phase
    out.bytes("SprPhaseOff", phase, comment="phase t (0-3): the 16 left-byte offsets of rows t, t+4, t+8, t+12 in the four planes (rows outer, planes inner)")
    T["rowoff"] = [woff(p * 16 + r) for r in range(16) for p in range(4)]
    out.bytes("SprRowOff", T["rowoff"], comment="row r (0-15): the 4 left-byte offsets of its planes 0-3")
    out.bytes("SprMaskL16", hi16, comment="column mask index 0-15 -> the LEFT byte's AND mask (MaskVramWords0D6C Hi = StageClearBitHi)")
    out.bytes("SprMaskR16", lo16, comment="column mask index 0-15 -> the RIGHT byte's AND mask (MaskVramWords0D6C Lo = StageClearBitLo)")
    out("")

    # HUD digits (BlendStageTileRows 024E:584, StageDrawDigit152D 152E:1E9 / 3CD: the 5-word bit-field patch)
    glyph = []
    for r in range(16):
        for k in range(5):
            v = h0.stage_byte(h0.rows + 5 * r + k)
            glyph += [(v << 2) & 0xFF, v >> 6]
    out.bytes("SprHudGlyph", glyph, per=10, comment="StageTileRows row r (0-15) byte k (0-4) -> (part A = byte << 2, part B = byte >> 6): two bytes each")
    dest = []
    for step in range(11):
        for y in range(5):
            a = h0.tile_address(step) + y
            if step & 1 == 0:        # even: A -> right byte keep $0F; B -> left byte keep $FC (same word)
                oa, ka = store(a) + 32, 0x0F
                ob, kb = store(a), 0xFC
            else:                    # odd: A -> left byte of this pair's word keep $0F; B -> right byte of the NEXT pair's word keep $FC
                oa, ka = store(a), 0x0F
                ob, kb = store(h0.tile_address(step + 1) + y) + 32, 0xFC
            dest += [oa & 255, oa >> 8, ka, ob & 255, ob >> 8, kb]
    T["hudglyph"], T["huddest"] = glyph, dest
    out.bytes("SprHudDest", dest, per=12, comment="step 0-10 x byte y 0-4: (store offset A, keep A, store offset B, keep B); byte = (byte & keep) | part")
    out("")
    health = [0xFFFF] + [store(h0.bar_address(lv)) for lv in range(1, hud.HEALTH_FULL + 1)]
    T["health"] = health
    out.words("SprHealthOfs", health, comment="health level 1-$5C -> store offset of the LEFT byte, plane 0 (set: |= $0F, clear: &= $F0); entry 0 none")
    gauge = [0xFFFF] + [store(gauge_address(sh)) + 32 for sh in range(1, 0x5F)]
    T["gauge"] = gauge
    out.words("SprGaugeOfs", gauge, comment="boss gauge value 1-$5E -> store offset of the RIGHT byte, plane 0 (set: |= $F0, clear: &= $0F); entry 0 none")
    out("")
    flash = [hud_slot[a >> 6] for a in words_le(tabs["flash_addr"])]
    out.bytes("SprFlashSlot", flash, comment="BossFlashAddresses entry 0-7 -> slot")
    out.bytes("SprFlashMasks", list(tabs["flash_masks"]), comment="BossFlashMasks 6B:8D1D, as the disc has them (the game's mask table; byte values not translated)")
    # Maria's item 4 (MariaItem4CopyTiles 6D:B6FA, maria_item4.s): one pixel row, four planes, of cell $6F00 / $6F40 (frames 0-15 / 16-31) copied to $6C00 / $6C40
    for c in (0x6F00 >> 6, 0x6F40 >> 6, 0x6C00 >> 6, 0x6C40 >> 6):
        if c not in hud_slot:
            raise SystemExit(f"sprites.py: Maria's item copy cell {c:03X} is not in the HUD group")
    out.bytes("SprMariaSrc", [hud_slot[0x6F00 >> 6], hud_slot[0x6F40 >> 6]], comment="MariaItem4CopyTiles: frame >> 4 (0, 1) -> the source slot (cells $1BC, $1BD: original $6F00, $6F40)")
    out.bytes("SprMariaDst", [hud_slot[0x6C00 >> 6], hud_slot[0x6C40 >> 6]], comment="MariaItem4CopyTiles: frame >> 4 (0, 1) -> the destination slot (cells $1B0, $1B1: original $6C00, $6C40)")
    out.bytes("SprDeathSlot", [hud_slot[0x182 + j] for j in range(6)], comment="Richter's / Maria's death sweep: point row j (0-5, original $6080 + $40 j) -> slot of cell $182 + j")
    fade_rows = []
    fade_slots = []
    for r in range(4):
        addr = tabs["fade_rows"][4 * r] | tabs["fade_rows"][4 * r + 1] << 8
        cols, step = tabs["fade_rows"][4 * r + 2], tabs["fade_rows"][4 * r + 3]
        fade_rows.append((addr, cols, step))
        fade_slots.append([hud_slot[cell_of(addr + c * step)] for c in range(cols)])
    for r, sl in enumerate(fade_slots):
        out.bytes(f"SprFadeSlots{r}", sl, comment=f"StageEndingFadeRows row {r}: column 0.. -> slot (original ${fade_rows[r][0]:04X}, {fade_rows[r][1]} columns, step ${fade_rows[r][2]:02X})")
    # the same rows flat, for a caller that indexes by row: SprFadeCols[r] columns, SprFadeSlotsRC[r * 8 + c] the slot (StepStageEndingFade's row index r = its table offset / 4)
    out.bytes("SprFadeCols", [len(x) for x in fade_slots], comment="StageEndingFadeRows row 0-3 -> columns")
    flat = []
    for sl in fade_slots:
        assert len(sl) <= 8
        flat += sl + [0xFF] * (8 - len(sl))
    out.bytes("SprFadeSlotsRC", flat, per=8, comment="row r * 8 + column c -> slot ($FF past the row's columns)")
    out("SprFadeRowTab:")
    for r in range(4):
        out(f"    .byte {len(fade_slots[r])}")
        out(f"    .faraddr SprFadeSlots{r}")
    out(".global SprFadeRowTab")
    # the fade's buffer rows: StageMaskBuffer index j (0-127) <-> word w: lo at $7F - 2w, hi at $7E - 2w (MaskVramRowsRandom 024F:0B1's read loop)
    def buf_cell_byte(j):
        w = (0x7F - j) // 2 if j & 1 else (0x7E - j) // 2
        return woff(w) + (32 if j & 1 else 0)
    fr = []
    mo = list(tabs["mask_offsets"])
    for r in range(16):
        for lo_k, hi_k in ((2, 0), (3, 1), (6, 4), (7, 5)):
            # a lane pair is one 16-bit word of the cell: the buffer bytes of k = lo_k, hi_k are the cell's even byte and the next
            dl, dh = buf_cell_byte(mo[lo_k] + 2 * r), buf_cell_byte(mo[hi_k] + 2 * r)
            assert dl % 2 == 0 and dh == dl + 1, (r, lo_k)
            if r < 15:
                sl, sh = buf_cell_byte(mo[lo_k] + 2 * r + 2), buf_cell_byte(mo[hi_k] + 2 * r + 2)
                assert sl % 2 == 0 and sh == sl + 1, (r, lo_k)
            else:
                sl = 0                      # row 15 is never a copy row (the row count is 1-15)
            fr += [dl, sl]
    T["fade"] = fr
    out.words("SprFadeWordOps", fr, per=8, comment="row r (0-15) x 4 lane words: (the cell's word offset of the buffer bytes StageMaskOffsets[k] + 2r, that of + 2); copy rows read the second, in-place rows only the first")
    out("")

    out.bytes("SprLetterSlot", [hud_slot[0x1B8 + n] for n in range(8)], comment="the continue screen's letter n (cell $1B8 + n, $6E00 + $40 n) -> its slot in every stage profile (the HUD group's)")
    out("")
    # ---- per-stage slot maps (HUD group first, then the stage's own cells)
    erode, steps, fin = routine_tables()
    per_stage = {s: Slots() for s in stages}
    for s in stages:
        for c in hud_cells:
            per_stage[s].add(c, hudc[c])
    routine_slots = {}                  # routine name -> (stage, [slots])
    eff = []                            # report lines: effect, original, cells

    def reg(stage, name, words, mode, orig):
        S = per_stage[stage]
        sl = []
        for w in words:
            sl.append(S.add(cell_of(w), mode))
        routine_slots[name] = (stage, sl)
        eff.append((name, stage, len(words), orig))
        return sl

    for e in erode:
        reg(key_stage(e["key"]), e["name"], e["words"], 0, f"{e['src']} {e['name']} -> {e['callee']} ({e['op']})")
    for e in steps:
        reg(key_stage(e["key"]), e["name"], e["words"], 0, f"{e['src']} {e['name']} -> {e['callee']} ({e['op']})")
    for name, stage, bank, addr, n, callee, orig in EXTRA_TABLES:
        w = words_le(rd(imgs[stage], bank, addr, 2 * n))
        reg(stage, name, w, 0, f"{orig} -> {callee}")
    # MaskVramWords0D6C (stage 08): records of five bytes at 74:DF83; base $3F00 | record byte 0, row = f >> 4, column mask f & 15; four words $10 apart
    recs = rd(imgs[8], 0x74, 0xDF83, 125)
    bases = sorted({recs[i * 5] for i in range(18)})
    cells08 = [cell_of(0x3F00 + b) for b in bases]
    for b in bases:
        assert b & 63 == 0, b
    sl08 = [per_stage[8].add(c, 0) for c in cells08]
    routine_slots["MaskVramWords0D6C"] = (8, sl08)
    eff.append(("MaskVramWords0D6C", 8, len(bases), "asm/rondo/object/stage08_calls_c.s MaskVramWords0D6C 74:DF18 / MaskTilesByRecord0D6C 74:DEE6 (records 74:DF83: base $3F00 + byte 0)"))
    # stage $84's AndVramWithMask088C: table DotsRowByA088CColumns 70:BD0B, 24 words
    t88 = words_le(rd(imgs[0x84], 0x70, 0xBD0B, 36))      # 18 words are the table; the bytes after 36 are code (measure_addresses.md 1.1)
    d88 = []
    for w in t88:
        d88.append(per_stage[0x84].add(cell_of(w), 0) if w >> 8 else 0xFF)
    routine_slots["DotsRowByA088C"] = (0x84, d88)
    eff.append(("DotsRowByA088C", 0x84, sum(1 for w in t88 if w >> 8), "snes/game/calls_b44.s:600-686 DotsRowByA088C 70:BC72 / FourMaskedRows088C 70:BCB0 -> AndVramWithMask088C 088C:4DB (table 70:BD0B, 18 words, a word with high byte 0 ends a call)"))
    for s in stages:
        if len(per_stage[s].cells) > OBJDYN_N:
            raise SystemExit(f"sprites.py: stage {s:02X} needs {len(per_stage[s].cells)} slots, OBJDYN_N is {OBJDYN_N}")

    # ---- profiles' slot tables
    profiles = {}                       # profile id -> (label, Slots)
    for s in stages:
        profiles[prof_id(s)] = (f"stage {s:02X}", per_stage[s])
    # scene text: scene $58 (disc scene $59) and $5A (disc scene $5B): six line places x 16 cells (asm/rondo/menu/scene_text_c.s Scene58TextStart / GlyphVramAddress)
    text = {}
    for pid, scene, rows_at, label in ((48, 0x59, 0x8E72, "scene 58"), (49, 0x5B, 0x8D84, "scene 5A")):
        m = disc.Memory()
        m.start()
        m.scene(scene)
        places = words_le(rd(m, 0x6B, rows_at, 12))
        S = Slots()
        for ln, p in enumerate(places):
            for col in range(16):
                S.add(cell_of(p) + col, 2)
        profiles[pid] = (label, S)
        text[pid] = places
        rows = [cell_image_from_words(words_le(rd(m, 0x68 + 0x0A, a, 128))) for a in obj2_rows(a_rows=True)]
        text[(pid, "rows")] = rows
    # continue letters: eight letters at $6E00 + $40 each (asm/rondo/menu/continue_screen.s LetterPlace), patterns 78:B754 (Richter) and 78:BB54 (Maria), $80 bytes each
    S = Slots()
    for n in range(8):
        S.add(cell_of(0x6E00) + n, 2)
    profiles[50] = ("continue screen", S)
    m = disc.Memory()
    m.start()
    rich = [cell_image_from_words(words_le(rd(m, 0x78, 0xB754 + 128 * n, 128))) for n in range(8)]
    mari = [cell_image_from_words(words_le(rd(m, 0x78, 0xBB54 + 128 * n, 128))) for n in range(8)]
    open(os.path.join(OUT, "letters.bin"), "wb").write(b"".join(rich + mari))
    open(os.path.join(OUT, "text_rows.bin"), "wb").write(b"".join(text[(48, "rows")] + text[(49, "rows")]))

    # Maria's buffer: StageMaskBuffer index (MariaLetterReveal 004D:208) -> cell byte
    mb = []
    for x in range(128):
        k = (x & 15) + 16 * ((x >> 5))                       # hi at x' = (k&15) + 32 (k>>4); lo at 16 + that
        hi = (x & 16) == 0
        mb.append(woff(k) + (0 if hi else 32))
    out.bytes("SprLetterBufOff", mb, per=16, comment="MariaLetterReveal's StageMaskBuffer byte index (hi at (k&15)+32(k>>4), lo 16 on, k = word 0-63) -> cell byte offset")
    out("")

    # the profiles
    blob = []
    offs = {}
    for pid in sorted(profiles):
        label, S = profiles[pid]
        offs[pid] = len(blob)
        blob.append(len(S.cells))
        for c, mode in S.rows():
            blob += [c & 255, c >> 8, mode]
    out("SprProfBase:                                       ; per profile: nslots, then (pattern cell word, mode) per slot; mode 0 ROM copy, 1 ROM copy + colours opened, 2 zero + colours opened")
    for i in range(0, len(blob), 12):
        out("    .byte " + ", ".join(f"${v:02X}" for v in blob[i:i + 12]))
    out(".global SprProfBase")
    ofs_tab = [offs.get(p, 0xFFFF) for p in range(51)]
    out.words("SprProfOfs", ofs_tab, comment="profile id (stage: (s & $1F) | (s >> 2 & $20); 48 scene $58, 49 scene $5A, 50 continue screen) -> offset in SprProfBase, $FFFF none")
    # obj_'s profile (the number ObjSelectProfile takes, tools/snes/engine/obj_build.py's profiles.json) -> this file's profile id: the stage loads that use it.
    # Stages that share one obj_ profile (stage 00 and 80, ...) must have the same slot table (checked); a profile only scenes use has none ($FF: the scene text and the
    # continue letters are not wired, format_sprites.md 7.7-7.8).
    pj = json.load(open(OBJ_PROFILES))
    by_obj = {}
    for st, ch, idx in pj["stage"]:
        by_obj.setdefault(idx, set()).add(st)
    # the text scenes: obj_build's profile of disc scenes $58/$59 (story world 6) -> 48, $5A/$5B (world 7) -> 49 (Scene58TextObject / Scene5ATextObject's line places)
    by_scene = {}
    for n, idx in pj["scene"]:
        if n in (0x58, 0x59):
            by_scene.setdefault(idx, set()).add(48)
        elif n in (0x5A, 0x5B):
            by_scene.setdefault(idx, set()).add(49)
    obj_tab = []
    for idx in range(pj["profiles"]):
        sts = sorted(by_obj.get(idx, ()))
        if idx in by_scene:
            if sts or len(by_scene[idx]) != 1:
                raise SystemExit(f"sprites.py: obj_ profile {idx} is a text scene's and also {sts or sorted(by_scene[idx])}")
            obj_tab.append(min(by_scene[idx]))
            continue
        if not sts:
            obj_tab.append(0xFF)
            continue
        for st in sts:
            if st not in per_stage:
                raise SystemExit(f"sprites.py: obj_ profile {idx} is stage {st:02X}'s, which this file has no image of")
            if per_stage[st].rows() != per_stage[sts[0]].rows():
                raise SystemExit(f"sprites.py: obj_ profile {idx} is shared by stages {sts[0]:02X} and {st:02X}, whose slot tables differ")
        obj_tab.append(prof_id(sts[0]))
    out(f"SPR_NOBJPROF = {len(obj_tab)}                                 ; obj_'s profiles (SprObjProf's entries)")
    out.bytes("SprObjProf", obj_tab, comment="obj_'s profile 0-%d (ObjSelectProfile's A) -> this file's profile id, $FF none" % (pj["profiles"] - 1))
    summary.append(f"obj_ profiles: {pj['profiles']}; with a slot table: {sum(1 for v in obj_tab if v != 0xFF)} (the stage loads' profiles; shared ones checked equal)")
    out("")

    # ---- per-routine slot tables and entry stubs
    out("; ---- the original routines' native entries (each takes what the original's caller already passes: the pattern number X, a step's own state) ----")
    for e in erode:
        sl = routine_slots[e["name"]][1]
        out.bytes(f"SprT_{e['name']}", sl, comment=f"slots of the {len(sl)} patterns of {e['name']} (stage {key_stage(e['key']):02X}; original word addresses ${e['words'][0]:04X}...)")
        out(f"Spr{e['name']}:                                  ; X = pattern 0-{len(sl) - 1}; {e['callee']} is {e['op']}")
        out(".a8")
        out(".i8")
        out(f"    lda f:SprT_{e['name']},x")
        out(f"    JUMP Spr{'Shift' if e['op'] == 'Shift' else 'AndPhase'}")
        out(f".global Spr{e['name']}")
    for e in steps:
        sl = routine_slots[e["name"]][1]
        out.bytes(f"SprT_{e['name']}", sl, comment=f"slots of the {len(sl)} patterns of {e['name']} (stage {key_stage(e['key']):02X})")
        ck, cm = e["clock"]
        pn, pm = e["phase"]
        ad, am = e["add"]
        out(f"Spr{e['name']}:                                  ; one step of a dissolve over WorkByteA..WorkByteB-1 (the original's own step; {e['callee']} is And)")
        out(".a8")
        out(".i8")
        out(f"    lda {ck},x")
        out(f"    and #${cm}")
        out("    beq :+")
        out("    rts")
        out(":")
        out("    phx")
        out(f"    lda {pn},x")
        out(f"    CALL {pm}")
        out("    ldx WorkByteA")
        out("@l:")
        out(f"    lda f:SprT_{e['name']},x")
        out("    CALL SprAndPhase")
        out("    inx")
        out("    cpx WorkByteB")
        out("    bcc @l")
        out("    plx")
        out(f"    lda {pn},x")
        out("    clc")
        out(f"    adc #${ad}")
        out(f"    and #${am}")
        out(f"    sta {pn},x")
        out("    rts")
        out(f".global Spr{e['name']}")
    for name, stage, bank, addr, n, callee, orig in EXTRA_TABLES:
        sl = routine_slots[name][1]
        out.bytes(f"SprT_{name}", sl, comment=f"slots of the {n} places of {name}'s table (stage {stage:02X}); the caller passes X = the index, as it does the table")
        out(f".global SprT_{name}")
    out.bytes("SprT_MaskVramWords0D6C", routine_slots["MaskVramWords0D6C"][1], comment=f"stage 08: record base byte 0 (0 -> $3F00) and $80 ($3F80) -> slot: index = byte 0 >> 7; cells {', '.join(f'{c:03X}' for c in cells08)}")
    out("SprMaskVramWords0D6C:                              ; A = record base byte 0 >> 7 (0 or 1), zTemp0F = the original's row << 4 | column index")
    out(".a8")
    out(".i8")
    out("    tax")
    out("    lda f:SprT_MaskVramWords0D6C,x")
    out("    pha")
    out("    lda <zTemp0F")
    out("    lsr a")
    out("    lsr a")
    out("    lsr a")
    out("    lsr a")
    out("    tax                         ; the row")
    out("    lda <zTemp0F")
    out("    and #$0F")
    out("    tay                         ; the column index")
    out("    pla")
    out("    JUMP SprAnd4Col")
    out(".global SprMaskVramWords0D6C")
    out.bytes("SprT_DotsRowByA088C", d88, comment="stage 84: DotsRowByA088CColumns word 0-17 -> slot ($FF = the table's end: its high byte is 0)")

    open(os.path.join(OUT, "sprites_tabs.inc"), "w").write("\n".join(out.lines) + "\n")

    # ---- the scene text and the continue letters' data (FIXED units native_sty9NN): only the glyphs the scenes' lines draw
    img, total, mf = font_glyphs()
    t_images, t_lines, t_pats, t_rows = text_data(summary)
    write_text_units(t_images, t_lines, t_pats, t_rows, rich + mari, summary)
    gl = b"".join(t_images)
    summary += selfcheck(T, h0, hud_cells, hud_slot, tabs, text, glyph_image, expand_12dot, img, mf)

    # ---- reports
    lines = []
    for pid in sorted(profiles):
        label, S = profiles[pid]
        lines.append(f"profile {pid:2d} ({label}): {len(S.cells)} slots: " + " ".join(f"{i}:{c:03X}/{S.mode[c]}" for i, c in enumerate(S.cells)))
    open(os.path.join(OUT, "slots.txt"), "w").write("\n".join(lines) + "\n")

    # named-by-a-frame check (obj_build's rule: a stage profile names the cells its sprite sets' frames name; HUD cells left out when the HUD is BG2's)
    chk = []
    for s in stages:
        m = imgs[s]
        fr_ = assets_sprites.Frames(m)
        named = set()
        for k, frames in fr_.sets().items():
            named |= obj_build.set_cells(frames)
        S = per_stage[s]
        kept = named - obj_build.HUD_CELLS                    # obj_build.py's rule for a stage profile today (HUD cells are BG2's, not sprites')
        gone = [c for c in S.cells if c in named and c not in kept]
        miss = [c for c in S.cells if c not in named]
        chk.append(f"stage {s:02X}: {len(S.cells):2d} slots, {len(S.cells) - len(miss)} named by a frame of the stage's sprite sets, "
                   f"{len(gone)} of those are HUD cells that obj_build.py's stage rule drops from the profile, {len(miss)} not named by any frame"
                   + (": " + " ".join(f"{c:03X}" for c in miss) if miss else ""))
    summary.append("slots per stage profile, checked against the sprite sets' frames (obj_build rule):")
    summary += ["  " + c for c in chk]
    summary.append("scene profiles: 48 scene $58: %d slots, 49 scene $5A: %d slots, 50 continue screen: %d slots" % (len(profiles[48][1].cells), len(profiles[49][1].cells), len(profiles[50][1].cells)))
    summary.append("effects covered (original routine, stage, cells/places):")
    for name, stage, n, orig in eff:
        summary.append(f"  {name:28s} stage {stage:02X}  {n:3d}  {orig}")
    summary.append(f"HUD effects: digits (StageDrawDigit152D/3CD, BlendStageTileRows: 11 steps x 5 bytes, glyph rows 16 x 5), health bar ({hud.HEALTH_FULL} levels: cells "
                   + " ".join(f"{c:03X}" for c in sorted({h0.bar_address(lv) >> 6 for lv in range(1, hud.HEALTH_FULL + 1)}))
                   + "), boss gauge (94 values: cells " + " ".join(f"{c:03X}" for c in sorted({gauge_address(sh) >> 6 for sh in range(1, 0x5F)}))
                   + f"), boss flash (8 cells), stage/ending fade (4 rows, {sum(len(x) for x in fade_slots)} cell passes), death sweep (6 cells $182-$187)")
    summary.append(f"scene text: 6 lines x 16 cells = 96 slots per scene ($58: places " + " ".join(f"{p:04X}" for p in text[48]) + "), glyph images " + f"{len(t_images)} x 64 bytes ({len(gl)} bytes), pattern rows 5 x 128 per scene")
    summary.append("continue letters: 8 cells ($1B8-$1BF), Richter's and Maria's patterns as SNES cells (2 x 8 x 128 bytes)")
    summary.append(f"sprites_tabs.inc: {len(out.lines)} lines; profiles blob {len(blob)} bytes")
    open(os.path.join(OUT, "summary.txt"), "w").write("\n".join(summary + notes) + "\n")
    print("\n".join(summary + notes))


def obj2_rows(a_rows=False):
    import menu_scenes
    return menu_scenes.ROWS


if __name__ == "__main__":
    build()
