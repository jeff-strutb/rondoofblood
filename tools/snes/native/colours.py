#!/usr/bin/env python3
"""colours.py -- the native colour layout of a stage and the colour DATA made once at build time (snes/native_plan/format_colours.md).

    python3 tools/snes/native/colours.py [--stages 00,0C,..] [--out DIR]

Rule (Jeff's ruling, measure_colours.md; fixed so the rooms builder computes the same):
  CGRAM entry 0 = the backdrop (the original's palette 0 entry 0).
  The stage's original background entries (palette * 16 + index, index 1-15; the union over all its rooms, decoded as measure_colours.md describes)
  taken in ASCENDING original order get CGRAM entries 1-127, then the eight entries 128 + 16p for p = 7 down to 0, then whole sprite groups
  128 + 16p + 1 .. 15 for p = 7 down.  groups = the sprite groups taken (the OBJ palettes left = 8 - groups: OBJ palettes 0 .. 7 - groups).

  stage_cgram(stage, character)      {original entry: CGRAM entry}  (original 0 -> 0 included)
  stage_obj_groups(stage, character) the number of sprite groups the layout takes

The colour data: every list of the stage's overlay (the formats palettes.py / writers.py read: kind 1 palette loads, kind 2 fades, kind 4 one colour,
kind 5 flash palettes) is written as SNES-form data with the CGRAM entry in place of the original colour number; the colour values are the disc's
colours as the SNES's BGR555 words (colourconv.py).  Nothing at run time looks a colour up.  Output: build/snes/native/colours/.
"""
import argparse
import collections
import functools
import hashlib
import json
import multiprocessing
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.dont_write_bytecode = True
for _p in ("tools/snes/engine", "tools/snes/assets", "tools/rondo", "tools/snes/logic"):
    sys.path.insert(0, os.path.join(TOP, _p))
import bg_load_build as B          # noqa: E402  (also makes disc.Memory.stage take the second route's ids, bit 7)
import room                        # noqa: E402
import background                  # noqa: E402
import maps                        # noqa: E402
import blocks                      # noqa: E402
import sections                    # noqa: E402
import writers                     # noqa: E402
import colourconv                  # noqa: E402
sys.path.insert(0, HERE)
import rooms                       # noqa: E402  (the rooms builder: its union is the one the layout uses)

OUT = os.path.join(TOP, "build", "snes", "native", "colours")
STAGES = tuple(B.NORMAL) + tuple(B.SECOND)
CHARACTERS = (0, 1)

BG_SLOTS = list(range(1, 128)) + [128 + 16 * p for p in range(7, -1, -1)] + [128 + 16 * p + i for p in range(7, -1, -1) for i in range(1, 16)]
FIRST_SPRITE_SLOT = 135                       # slots before the first whole sprite group: 127 + 8


# ---------------------------------------------------------------------------------------------------------------------------------
# 1. the stage's union of background entries (the decode of measure_colours.md "Method": room.py's convert, without packing)
# ---------------------------------------------------------------------------------------------------------------------------------
def union_entries(sid, ch):
    """The stage's union of original background entries (palette * 16 + index, index 1-15): the rooms builder's own (tools/snes/native/rooms.py Stage.entries:
    screens, script words, rows words, all effect frames, animated tiles), so both builders hold the same stage_cgram."""
    return {e for e in rooms.stage_cgram(sid, ch) if e}


def assign(entries):
    """{original: CGRAM} and the sprite groups taken, for a set of original entries (index 1-15), by the rule above."""
    order = sorted(entries)
    if len(order) > len(BG_SLOTS):
        raise ValueError(f"{len(order)} entries do not fit CGRAM 1-255")
    mp = {0: 0}
    for e, slot in zip(order, BG_SLOTS):
        mp[e] = slot
    n = len(order)
    groups = 0 if n <= 135 else -(-(n - 135) // 15)
    return mp, groups


_UNION = {}


def _union(stage, character):
    key = (stage, character)
    if key not in _UNION:
        _UNION[key] = union_entries(stage, character)
    return _UNION[key]


def stage_cgram(stage, character):
    """{original entry: CGRAM entry} of the stage's layout (original 0, the backdrop, -> 0)."""
    return assign(_union(stage, character))[0]


def stage_obj_groups(stage, character):
    """The whole sprite groups (128 + 16p + 1..15, p = 7 down) the stage's layout takes; the OBJ palettes left are 8 minus this."""
    return assign(_union(stage, character))[1]


# ---------------------------------------------------------------------------------------------------------------------------------
# 2. the colour data
# ---------------------------------------------------------------------------------------------------------------------------------
class Emit:
    """Runs and lists as ca65 text, identical blocks shared (by content)."""

    def __init__(self, prefix):
        self.prefix, self.lines, self.seen, self.n = prefix, [], {}, 0

    def block(self, kind, body):
        """body: lines of data; -> a label (an equal earlier block's, else a new one)."""
        key = (kind, tuple(body))
        if key not in self.seen:
            self.n += 1
            lab = f"{self.prefix}_{kind}{self.n:03d}"
            self.seen[key] = lab
            self.lines.append(f"{lab}:\n")
            self.lines += [f"    {b}\n" for b in body]
        return self.seen[key]


def runs_of(first, values, cg, with_values, stat):
    """A load or a palette: the original numbers first, first+1 ... (values: SNES words or None) as runs of consecutive CGRAM entries.
    Background originals only (< $100). -> list of (first CGRAM entry, [words or None])"""
    runs = []
    for i in range(len(values)):
        o = (first + i) & 0x1FF
        if o >= 0x100:
            continue
        c = cg.get(o)
        if c is None:
            stat["idx0" if (o & 15) == 0 else "undrawn"] += 1
            continue
        stat["placed"] += 1
        if runs and runs[-1][0] + len(runs[-1][1]) == c and len(runs[-1][1]) < 255:
            runs[-1][1].append(values[i])
        else:
            runs.append((c, [values[i]]))
    return runs


def sprite_runs_of(first, values):
    """The sprite part (originals $100-$1FF) as runs of consecutive original numbers: [(first original, [words])]."""
    runs = []
    for i in range(len(values)):
        o = (first + i) & 0x1FF
        if o < 0x100:
            continue
        if runs and runs[-1][0] + len(runs[-1][1]) == o and len(runs[-1][1]) < 255:
            runs[-1][1].append(values[i])
        else:
            runs.append((o, [values[i]]))
    return runs


def run_text(runs, with_values):
    """A run list: per run `.word count, .word first (a CGRAM entry; for a sprite run the original's number $100-$1FF)` then, when `with_values`, count words;
    `.word 0` ends the list."""
    out = []
    for first, vals in runs:
        out.append(f".word {len(vals)}, ${first:04X}")
        if with_values:
            out.append(".word " + ",".join(f"${v:04X}" for v in vals))
    out.append(".word 0")
    return out


LABELS = ("K1Low", "K1High", "K2High", "K4", "K5")      # the labels of a stage's data the index (index.inc) and snes/engine/bg_pal_core.s use


class StageData:
    def __init__(self, sid, ch, cg):
        self.sid, self.ch, self.cg = sid, ch, cg
        self.prefix = f"ColS{sid:02X}{ch}"
        self.mem = writers.StageMemory(sid, ch)
        self.e = Emit(self.prefix)
        self.stat = collections.Counter()
        self.notes = []

    def runs_label(self, runs, with_values, kind):
        return self.e.block(kind, run_text(runs, with_values))

    # kind 1: palette loads -----------------------------------------------------------------------------------------------
    def kind1(self):
        p = self.mem.p
        low = [(n, "low") for n in range(self.mem.low_count)]
        high = [(0x80 + i, "high") for i in range(self.mem.own_count)]
        tabs = {"low": [], "high": []}
        for n, which in low + high:
            try:
                timer, rounds, loads = p.loads(n)
            except Exception as ex:
                tabs[which].append(None)
                self.notes.append(f"kind 1 list ${n:02X}: not readable ({ex})")
                continue
            st = collections.Counter()
            body = [f".byte ${timer:02X}, ${rounds:02X}"]
            for addr, colours in loads:
                words = [colourconv.snes(c) for c in colours]
                bg = runs_of(addr, words, self.cg, True, st)
                sp = sprite_runs_of(addr, words)
                a = self.runs_label(bg, True, "R")
                b = self.runs_label(sp, True, "S")
                body.append(f".addr {a}, {b}")
            body.append(".word $FFFF")
            lab = self.e.block("L1_", body)
            tabs[which].append(lab)
            for k, v in st.items():
                self.stat["k1_" + k] += v
            self.stat["k1_loads"] += len(loads)
            self.stat["k1_lists"] += 1
        for which, name in (("low", "K1Low"), ("high", "K1High")):
            self.e.lines.append(f"{self.prefix}_{name}:\n")
            for lab in tabs[which]:
                self.e.lines.append(f"    .addr {lab if lab else 0}\n")

    # kind 2: fades ---------------------------------------------------------------------------------------------------------
    def fade_list(self, n):
        """The kind 2 list n >= $80 as EffectFade1A31 reads it, or None when what the table's word points at is not a list."""
        sm, p = self.mem, self.mem.p
        try:
            at = p.word(sm.fade_neg + ((n << 1) & 0xFF))
            if not 0x8000 <= at < 0xA000:
                return None
            timer = p.byte(at)
            ents, x = [], at + 1
            while p.byte(x) != 0xFF:
                w = p.word(x)
                if len(ents) >= 32 or w > 0x1FF or (w & 15):
                    return None
                ents.append(w)
                x += 2
            return timer, ents
        except Exception:
            return None

    def kind2(self):
        rows = []
        for n in range(0x80, 0x100):
            got = self.fade_list(n)
            if got is None or not got[1]:
                rows.append(None)
                continue
            timer, ents = got
            body = [f".byte ${timer:02X}"]
            for w in ents:
                st = collections.Counter()
                bg = runs_of(w, [None] * 16, self.cg, False, st) if w < 0x100 else []
                sp = [(w, [None] * 16)] if w >= 0x100 else []
                body.append(f".addr {self.runs_label(bg, False, 'F')}, {self.runs_label(sp, False, 'G')}")
                for k, v in st.items():
                    self.stat["k2_" + k] += v
            body.append(".word $FFFF")
            rows.append(self.e.block("L2_", body))
            self.stat["k2_lists"] += 1
        self.e.lines.append(f"{self.prefix}_K2High:\n")
        for lab in rows:
            self.e.lines.append(f"    .addr {lab if lab else 0}\n")

    # kind 4: one colour -----------------------------------------------------------------------------------------------------
    def kind4(self):
        sm, p = self.mem, self.mem.p
        self.e.lines.append(f"{self.prefix}_K4:\n")
        for n in range(256):
            a1 = (n << 1) & 0xFF
            a2, c2 = (a1 << 1) & 0xFF, a1 >> 7
            lo, hi = sm.colour_neg if n & 0x80 else (p.byte(0x9406), p.byte(0x9407))
            s = a2 + lo + c2
            at = (s & 0xFF) | ((hi + (s >> 8)) & 0xFF) << 8
            try:
                addr, col = p.word(at) & 0x1FF, p.word(at + 2)
            except Exception:
                self.e.lines.append("    .word $FFFF, $0000\n")
                self.stat["k4_unreadable"] += 1
                continue
            if col > 0x1FF:
                self.e.lines.append("    .word $FFFF, $0000\n")        # not a colour: the row is not a list of this stage
                self.stat["k4_notcolour"] += 1
                continue
            if addr >= 0x100:
                self.e.lines.append(f"    .word ${0x8000 | addr:04X}, ${colourconv.snes(col):04X}\n")
                self.stat["k4_sprite"] += 1
            elif addr in self.cg:
                self.e.lines.append(f"    .word ${self.cg[addr]:04X}, ${colourconv.snes(col):04X}\n")
                self.stat["k4_placed"] += 1
            else:
                self.e.lines.append(f"    .word $FFFF, ${colourconv.snes(col):04X}\n")
                self.stat["k4_idx0" if (addr & 15) == 0 else "k4_undrawn"] += 1

    # kind 5: the flash's palettes ---------------------------------------------------------------------------------------------
    def kind5(self):
        p = self.mem.p
        at, bg, sp = 0x8692, [], []
        try:
            while p.byte(at) != 0xFF:
                w = p.word(at) & 0x1FF
                for i in range(16):
                    o = (w + i) & 0x1FF
                    (bg if o < 0x100 else sp).append(o)
                at += 2
        except Exception as ex:
            self.notes.append(f"flash palettes: not readable ({ex})")
        # runs of CGRAM entries of the palettes named, in the order of the CGRAM entries
        cgs = sorted({self.cg[o] for o in bg if o in self.cg})
        runs = []
        for c in cgs:
            if runs and runs[-1][0] + len(runs[-1][1]) == c and len(runs[-1][1]) < 255:
                runs[-1][1].append(None)
            else:
                runs.append((c, [None]))
        self.stat["k5_placed"] = len(cgs)
        self.stat["k5_undrawn"] = len({o for o in bg if o not in self.cg})
        sruns = []
        for o in sorted(set(sp)):
            if sruns and sruns[-1][0] + len(sruns[-1][1]) == o:
                sruns[-1][1].append(None)
            else:
                sruns.append((o, [None]))
        a = self.runs_label(runs, False, "F")
        b = self.runs_label(sruns, False, "G")
        self.e.lines.append(f"{self.prefix}_K5:                  ; the flash's palettes: background runs, sprite runs\n    .addr {a}, {b}\n")

    def text(self):
        head = (f"; Made by tools/snes/native/colours.py: stage ${self.sid & 0x7F:02X}{' (second route)' if self.sid & 0x80 else ''}, character {self.ch}. Do not edit.\n"
                f"; Colour data with CGRAM entries (snes/native_plan/format_colours.md). Labels: {self.prefix}_K1Low / _K1High (kind 1 list tables), _K2High (kind 2),\n"
                f"; _K4 (kind 4: 256 rows), _K5 (flash palettes).\n")
        exp = ".export " + ", ".join(f"{self.prefix}_{n}" for n in LABELS) + "\n"
        return head + exp + "".join(self.e.lines)


# ---------------------------------------------------------------------------------------------------------------------------------
def job(args):
    sid, ch, out = args
    ent = union_entries(sid, ch)
    cg, groups = assign(ent)
    rc = dict(rooms.stage_cgram(sid, ch))
    rc[0] = 0
    if cg != rc or groups != rooms.groups_taken(len(ent)):
        raise SystemExit(f"stage {sid:02X} character {ch}: colours.py's layout differs from rooms.py's stage_cgram")
    cg = rc                                  # the rooms builder's map is the one used
    d = StageData(sid, ch, cg)
    d.kind1()
    d.kind2()
    d.kind4()
    d.kind5()
    text = d.text()
    open(os.path.join(out, f"stage_{sid:02X}_{ch}.inc"), "w").write(text)
    return dict(stage=sid, ch=ch, entries=len(ent), groups=groups, obj_left=8 - groups, cg={f"{k:03X}": v for k, v in sorted(cg.items())},
                stat=dict(d.stat), bytes=len(text), notes=d.notes, digest=hashlib.md5(text.replace(d.prefix, "P").encode()).hexdigest())


def levels(out):
    lv = [colourconv.level5(v) for v in range(8)]

    def level(c):
        return max(i for i, x in enumerate(lv) if x <= c)
    with open(os.path.join(out, "levels.inc"), "w") as f:
        f.write("; Made by tools/snes/native/colours.py. ShadeTab: row k = the SNES level of each 5-bit channel value after k of the original's 3-bit levels are taken off\n"
                "; (bg_pal_build.py levels(): the same arithmetic on the SNES's levels 0 4 9 13 18 22 27 31 of the original's 0-7). CycleTab: the title's backdrop cycle,\n"
                "; step 0-7 = the original's colour 0 after the step ($000, $049, $092, $0DB, $124, $16D, $1B6, $1FF: one level more in each of the three channels).\n")
        f.write("ShadeTab:\n")
        for k in range(8):
            f.write("    .byte " + ",".join(str(lv[max(level(c) - k, 0)]) for c in range(32)) + "\n")
        f.write("CycleTab:\n")
        f.write("    .word " + ",".join(f"${colourconv.snes(i * 0o111):04X}" for i in range(8)) + "\n")


def index(out, stages):
    """index.inc (snes/native/colours.s includes it): ColStageSlotOf (256 bytes: a stage id's slot, 255 none) and ColStageTab (16 bytes a (slot, character):
    ptr3 of K1Low, K1High, K2High, K4, K5 of that stage's data, one pad byte). Each stage's data file is one unit, in one bank (its tables hold 16-bit addresses)."""
    slot = [255] * 256
    for i, sid in enumerate(stages):
        slot[sid] = i
    L = ["; Made by tools/snes/native/colours.py. The stage colour data of a stage id and character: snes/native_plan/format_colours.md, bg_pal_core.s StageColoursSelect.",
         "ColStageSlotOf:"]
    for i in range(0, 256, 16):
        L.append("    .byte " + ",".join(str(x) for x in slot[i:i + 16]))
    L.append("ColStageTab:")
    for sid in stages:
        for ch in CHARACTERS:
            pre = f"ColS{sid:02X}{ch}"
            L += [f"    .faraddr {pre}_{n}" for n in LABELS]
            L.append("    .byte 0")
    open(os.path.join(out, "index.inc"), "w").write("\n".join(L) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stages", default="")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()
    stages = [int(x, 16) for x in a.stages.split(",")] if a.stages else list(STAGES)
    os.makedirs(a.out, exist_ok=True)
    levels(a.out)
    index(a.out, stages)
    jobs = [(s, c, a.out) for s in stages for c in CHARACTERS]
    with multiprocessing.Pool(8) as pool:
        res = pool.map(job, jobs)
    json.dump(res, open(os.path.join(a.out, "layout.json"), "w"), indent=0)
    lines = ["stage ch  entries  groups  obj left  | k1 lists loads  placed idx0 undrawn | k2 lists | k4 placed sprite idx0 undrawn other | k5 placed | bytes"]
    for r in res:
        s = r["stat"]
        lines.append(f"{r['stage']:02X}    {r['ch']}   {r['entries']:5}  {r['groups']:6}  {r['obj_left']:8}  | "
                     f"{s.get('k1_lists', 0):8} {s.get('k1_loads', 0):5}  {s.get('k1_placed', 0):6} {s.get('k1_idx0', 0):4} {s.get('k1_undrawn', 0):7} | "
                     f"{s.get('k2_lists', 0):8} | {s.get('k4_placed', 0):8} {s.get('k4_sprite', 0):6} {s.get('k4_idx0', 0):4} {s.get('k4_undrawn', 0):7} {s.get('k4_unreadable', 0) + s.get('k4_notcolour', 0):5} | "
                     f"{s.get('k5_placed', 0):8} | {r['bytes']}")
        for n in r["notes"]:
            lines.append(f"      note: {n}")
    open(os.path.join(a.out, "summary.txt"), "w").write("\n".join(lines) + "\n")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
