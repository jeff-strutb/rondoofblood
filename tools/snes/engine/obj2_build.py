#!/usr/bin/env python3
"""obj2_build.py -- build-time data for the dynamic sprite cells (snes/engine/obj2_NOTES.txt): the run-time-edited sprite patterns.

    python3 tools/snes/engine/obj2_build.py

Writes snes/engine/obj2_tabs.s (never edited by hand). For every original routine that edits sprite pattern memory in place
(asm/rondo/object/pickup_b.s: ErodePattern*, ErodeVramWords*; dissolve_b.s: DissolveStep*, DissolveWords*; stage05_objects_d.s:
DissolveWords093F; stage06_calls_c.s: MaskVramWords0AA0) the file holds

  * the table of PC Engine VRAM word addresses of the patterns the routine works on, read from the overlay's own bytes on the disc
    (the overlay that holds the routine's code is found by replaying every stage's load and looking for the routine's bytes);
  * the routine's entry, which does what the original did FOR THE GAME on the cell's SNES pixels (obj2_dyn.s: Obj2WordsShift /
    Obj2WordsAnd on a dynamic cell) -- ErodePattern* and DissolveStep* are stubs in the original's own structure, the words routines
    are aliases of the two operations.

Which operation a words routine is, and what a step's parameters are, is read from the original source text (the instruction
`and z:zTemp01` makes a routine the AND with the mask, `asl a` / `lsr a` the erosion; a step's clock byte and mask, phase byte and
increment are the operands of its own lines), not written here by hand.

That every address in these tables lies on sprite pattern cells (and not on background tiles) is checked against the stage's sprite
sets and background blocks (tools/snes/assets/sprites.py, kinds.py): the report is printed and kept in
build/snes/engine/obj2/classify.txt.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ASSETS = os.path.join(TOP, "tools", "snes", "assets")
sys.path.insert(0, ASSETS)
import disc  # noqa: E402
import kinds  # noqa: E402
import sprites  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "engine", "obj2")
ENGINE = os.path.join(TOP, "snes", "engine")
ASM = os.path.join(TOP, "asm", "rondo", "object")


def blocks(text):
    """{routine name: (run address, block text)} for every `; @routine` block."""
    out = {}
    parts = re.split(r"(?m)^(?=; @routine )", text)
    for b in parts:
        m = re.match(r"; @routine (\w+):(\w+) (\w+)\n; @run (\w+):(\w+)", b)
        if m:
            out[m.group(3)] = (int(m.group(5), 16), b)
    return out


def equates(text):
    return {m.group(1): int(m.group(2), 16) for m in re.finditer(r"(?m)^(\w+) = \$([0-9A-Fa-f]+)", text)}


def images():
    """Every stage image: (kind, number, Memory)."""
    first = disc.Memory()
    out = []
    for s in range(0x11):
        if first.kernel(0x74B1 + s, 1)[0] or s == 0:
            out.append(("stage", s))
    for s in range(15):
        if first.kernel(0x74C2 + s, 1)[0] or s == 0:
            out.append(("secret", s))
    return out


class Finder:
    def __init__(self):
        self.mems = {}
        self.list = images()

    def memory(self, key):
        if key not in self.mems:
            m = disc.Memory()
            m.start()
            m.stage(key[1], 0, secret=(key[0] == "secret"))
            self.mems[key] = m
        return self.mems[key]

    def find(self, run, table, fixed):
        """The (image key, memory, bank) whose bytes at the routine's run address read the table address (fixed = the bytes that precede)."""
        for key in self.list:
            m = self.memory(key)
            for b, mem in m.bank.items():
                o = run & 0x1FFF
                if bytes(mem[o:o + len(fixed)]) == fixed:
                    return key, m, b
        return None


def table_words(mem, addr, limit=64):
    """The leading entries of a table of pattern addresses: multiples of $40 inside the pattern memory."""
    t = bytes(mem[addr & 0x1FFF:(addr & 0x1FFF) + 2 * limit])
    out = []
    for i in range(0, len(t), 2):
        w = t[i] | t[i + 1] << 8
        if w & 0x3F or w >= 0x8000:
            break
        out.append(w)
    return out


def main():
    pick = open(os.path.join(ASM, "pickup_b.s")).read()
    diss = open(os.path.join(ASM, "dissolve_b.s")).read()
    pb, db = blocks(pick), blocks(diss)
    eq_p, eq_d = equates(pick), equates(diss)
    fin = Finder()
    report = []
    lines = ["; Made by tools/snes/engine/obj2_build.py: the tables and entries of the run-time-edited sprite patterns (snes/engine/obj2_NOTES.txt). Not edited by hand.",
             ".p816", '.include "state.inc"', ""]
    exports = []
    ops = {}            # words routine -> "Shift" | "And"

    # ---- the words routines: the operation is the text's ------------------------------------------------------------
    for name, (run, text) in list(pb.items()) + list(db.items()):
        if name.startswith("ErodeVramWords") or name.startswith("DissolveWords"):
            body = text.split("\n")
            code = "\n".join(l for l in body if not l.startswith(";"))
            if "and z:zTemp01" in code:
                ops[name] = "And"
            elif "asl a" in code and "lsr a" in code:
                ops[name] = "Shift"
            else:
                raise SystemExit(f"obj2_build: cannot tell what {name} does")
    stage5 = open(os.path.join(ASM, "stage05_objects_d.s")).read()
    if "and z:zTemp01" in blocks(stage5)["DissolveWords093F"][1]:
        ops["DissolveWords093F"] = "And"
    ops["MaskVramWords0AA0"] = "And"        # stage06_calls_c.s: the same loop (and z:zTemp01 / and z:zTemp02), checked by reading
    st6 = blocks(open(os.path.join(ASM, "stage06_calls_c.s")).read())["MaskVramWords0AA0"][1]
    if "and z:zTemp01" not in st6:
        raise SystemExit("obj2_build: MaskVramWords0AA0 is not the masking loop")

    for n, op in sorted(ops.items()):
        exports.append(n)
        lines.append(f"{n}:                                          ; {op}")
        lines.append(f"    JUMP Obj2Words{op}")
    lines.append("")

    # ---- ErodePattern*: the stubs and their tables ------------------------------------------------------------------
    patterns = []
    for name, (run, text) in sorted(pb.items()):
        if not re.match(r"ErodePattern[0-9A-F]+$", name):
            continue
        tab = eq_p[name + "Patterns"]
        callee = re.search(r"jsr (ErodeVramWords\w+)", text).group(1)
        fixed = bytes((0x8A, 0x0A, 0xA8, 0xB9, tab & 255, tab >> 8))
        hit = fin.find(run, tab, fixed)
        if not hit:
            raise SystemExit(f"obj2_build: {name}: its code is in no stage image")
        key, m, b = hit
        words = table_words(m.bank[b], tab)
        patterns.append((name, callee, key, words))
        report.append(f"{name}: overlay of {key[0]} {key[1]:02X} (bank {b:02X}), {len(words)} patterns {words[0]:04X}-{words[-1]:04X}, operation {ops[callee]}")
        exports.append(name)
        lines += [f"Obj2T_{name}:",
                  "    .word " + ", ".join(f"${w:04X}" for w in words),
                  f"{name}:                                         ; X the pattern (0 to {len(words) - 1}); {callee} is {ops[callee]}",
                  "    txa", "    asl a", "    tay",
                  f"    lda Obj2T_{name},y", "    sta <zBiosCl",
                  f"    lda Obj2T_{name}+1,y", "    sta <zBiosCh",
                  f"    JUMP Obj2Words{ops[callee]}", ""]

    # ---- DissolveStep*: the stubs ----------------------------------------------------------------------------------
    steps = []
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
                if mem[o] == 0xBD and fixed in bytes(mem[o:o + 80]):     # the step's own code: lda abs,x of the clock byte first
                    hit = (key, m, b)
                    break
            if hit:
                break
        if not hit:
            raise SystemExit(f"obj2_build: {name}: its code is in no stage image")
        key, m, b = hit
        wl = table_words(m.bank[b], tab, 64)
        steps.append((name, key, wl))
        report.append(f"{name}: overlay of {key[0]} {key[1]:02X} (bank {b:02X}), {len(wl)} patterns {wl[0]:04X}-{wl[-1]:04X}, {words} is {ops[words]}, clock {clock.group(1)} & {clock.group(2)}, phase {phase.group(1)} + {add.group(1)}, mask {phase.group(2)}")
        exports.append(name)
        lines += [f"Obj2T_{name}:", "    .word " + ", ".join(f"${w:04X}" for w in wl),
                  f"{name}:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1",
                  f"    lda {clock.group(1)},x", f"    and #${clock.group(2)}", "    beq :+", "    rts", ":",
                  "    phx", f"    lda {phase.group(1)},x", f"    CALL {phase.group(2)}", "    ldx WorkByteA",
                  "@l:", "    txa", "    asl a", "    tay",
                  f"    lda Obj2T_{name},y", "    sta <zBiosCl", f"    lda Obj2T_{name}+1,y", "    sta <zBiosCh",
                  f"    CALL Obj2Words{ops[words]}", "    inx", "    cpx WorkByteB", "    bcc @l", "    plx",
                  f"    lda {phase.group(1)},x", "    clc", f"    adc #${add.group(1)}", f"    and #${add.group(2)}", f"    sta {phase.group(1)},x", "    rts", ""]

    # ---- MaskVramWords0D6C (Stage 08): four words $10 apart (the four planes of one row) ANDed, on the sprite cell(s) at $3F00 -------------------------------------
    st8 = open(os.path.join(ASM, "stage08_calls_c.s")).read()
    eq8 = equates(st8)
    run8 = blocks(st8)["MaskVramWords0D6C"][0]
    hit = fin.find(run8, 0, bytes((0xA5, 0x0F, 0x29, 0x0F, 0xA8)))
    if not hit:
        raise SystemExit("obj2_build: MaskVramWords0D6C: its code is in no stage image")
    key8, m8, b8 = hit
    mlo = bytes(m8.bank[b8][eq8["MaskVramWords0D6CMasksLo"] & 0x1FFF:(eq8["MaskVramWords0D6CMasksLo"] & 0x1FFF) + 8])
    mhi = bytes(m8.bank[b8][eq8["MaskVramWords0D6CMasksHi"] & 0x1FFF:(eq8["MaskVramWords0D6CMasksHi"] & 0x1FFF) + 8])
    report.append(f"MaskVramWords0D6C: overlay of {key8[0]} {key8[1]:02X} (bank {b8:02X}), masks low {mlo.hex()} high {mhi.hex()}")
    exports.append("MaskVramWords0D6C")
    lines += ["Obj2M0D6CLo:", "    .byte " + ", ".join(f"${v:02X}" for v in mlo), "Obj2M0D6CHi:", "    .byte " + ", ".join(f"${v:02X}" for v in mhi),
              "MaskVramWords0D6C:                                ; zTemp08-09 the place, zTemp0F the offset (high nibble) and the mask (low nibble); four words $10 apart",
              "    phx", "    lda <zTemp0F", "    and #$0F", "    tay", "    lda <zTemp0F", "    lsr a", "    lsr a", "    lsr a", "    lsr a",
              "    clc", "    adc <zTemp08", "    sta <zTemp0A", "    lda <zTemp09", "    sta <zTemp0B", "    lda #$04", "    sta <zTemp0E",
              "@l:", "    lda <zTemp0A", "    sta <zBiosCl", "    lda <zTemp0B", "    sta <zBiosCh",
              "    CALL ObjVramReadWord", "    and Obj2M0D6CLo,y", "    pha", "    txa", "    and Obj2M0D6CHi,y", "    tax", "    pla",
              "    CALL ObjVramWriteWord", "    lda <zTemp0A", "    clc", "    adc #$10", "    sta <zTemp0A", "    dec <zTemp0E", "    bne @l", "    plx", "    rts", ""]
    allsets_extra = [("MaskVramWords0D6C", key8, [0x3F00, 0x3F40, 0x3F80, 0x3FC0])]

    # ---- the check: every address is a sprite pattern cell of its stage, not a background tile ------------------------
    cls = ["Every table address checked against the stage's sprite cells (a frame of a sprite set names it) and its background tiles (kinds.py):"]
    allsets = []
    for name, callee, key, words in patterns:
        allsets.append((name, key, words))
    for name, key, wl in steps:
        allsets.append((name, key, wl))
    allsets += allsets_extra
    done = {}
    for name, key, words in allsets:
        m = fin.memory(key)
        stage = key[1] | (0x80 if key[0] == "secret" else 0)
        if key not in done:
            fr = sprites.Frames(m)
            named = set()
            import obj_build  # the cells the stage's sprite sets name
            for k, frames in fr.sets().items():
                named |= obj_build.set_cells(frames)
            try:
                bg = kinds.background_words(m, stage)[0]
            except Exception:
                bg = set()
            done[key] = (named, bg)
        named, bg = done[key]
        spr = sum(1 for w in words if (w >> 6) in named)
        bgn = sum(1 for w in words if any(a in bg for a in range(w, w + 64)))
        cls.append(f"  {name}: {len(words)} patterns, {spr} named by sprite frames, {bgn} overlapping background tiles")
    open(os.path.join(OUT, "classify.txt"), "w").write("\n".join(report + [""] + cls) + "\n")
    print("\n".join(report + [""] + cls))
    lines.insert(2, ".export " + ", ".join(sorted(set(exports))))
    lines.insert(3, ".segment \"CODE\"\n.a8\n.i8\n")
    # every exported routine is entered with M = X = 1 (the game's convention): say so right after its label (register widths are the assembler's state, not the CPU's)
    names, tabs = set(exports), []
    for ln in lines:
        tabs.append(ln)
        m = re.match(r"([A-Za-z_]\w*):", ln)
        if m and m.group(1) in names:
            tabs += [".a8", ".i8"]
    open(os.path.join(ENGINE, "obj2_tabs.s"), "w").write("\n".join(tabs) + "\n")


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    main()
