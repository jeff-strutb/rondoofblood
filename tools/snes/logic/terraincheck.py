#!/usr/bin/env python3
"""terraincheck.py -- the port's TerrainTileRead (snes/game/terrain.s) against every recorded call of the original's.

    python3 tools/snes/logic/terraincheck.py [RUN]

RUN (default build/snes/logic/all_run) is `trace.py all 6B:967F`: every call of the original's TerrainTileRead
in Stage 0's play window that had no interrupt in it, with every data read and write in order. For each call:

  - the port's state is laid as prove.py lays it (snes/game/state.map; every other byte of the compared memory
    a filler that depends on its address alone), each base RAM byte the call read taking the value it first
    read; the port's terrain copies (TerrainMap, TerrainList: tools/snes/logic/terraindata.py) are laid once;
  - the native routine runs in the proof cartridge (tools/snes/build.py --proof, snesbox `exchange`) with the
    call's A, X, Y and flags;
  - compared: A, X, Y and the N, V, D, Z and C flags at exit; every base RAM byte the call wrote (its last
    value; the stack page and the map's "none" bytes left out) at its native place; and the direct page and
    the scroll words, which the harness rewrites for each call, otherwise as laid. After the last call the
    whole compared memory (internal RAM $3000-$36FF, BW-RAM $6100-$7FFF) is read back once and must still
    hold only the laid bytes and the calls' writes, so a write anywhere else would show.

What it shows: on every recorded call the native read leaves the same registers, flags and base RAM writes.
Not shown: points no call read (the 200 table words it did read are the ones compared through the copy).
Writes build/snes/logic/terraincheck/report.txt; exit 1 on any difference.
"""
import os
import struct
import subprocess
import sys
import time

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cases as tr  # noqa: E402
import prove  # noqa: E402
import statemap  # noqa: E402

WORK = os.path.join(TOP, "build", "snes", "logic", "terraincheck")
GEN = os.path.join(TOP, "build", "snes", "logic", "gen")


def main():
    run = sys.argv[1] if len(sys.argv) > 1 else os.path.join(TOP, "build", "snes", "logic", "all_run")
    for tool in (["tools/snes/logic/statemap.py"], ["tools/snes/logic/gamedata.py"], ["tools/snes/logic/terraindata.py"]):
        r = subprocess.run([sys.executable, os.path.join(TOP, tool[0])] + tool[1:], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"terraincheck: {tool[0]} failed\n{r.stdout}{r.stderr}")
    names = sorted(prove.converted())
    with open(os.path.join(GEN, "proof_routines.inc"), "w") as f:
        f.write("; Made by tools/snes/logic/terraincheck.py: every converted routine, in its order. Do not edit.\n")
        f.write("".join(f".import {n}\n" for n in names))
        f.write("ProofRoutines:\n" + "".join(f"    .addr {n}\n" for n in names))
    r = subprocess.run([sys.executable, os.path.join(TOP, "tools", "snes", "build.py"), "--proof"], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"terraincheck: build failed\n{r.stdout}{r.stderr}")
    smap = statemap.Map()
    index = names.index("TerrainTileRead")
    native = smap.native
    filler = prove.filler
    # the bytes rewritten for every call: the direct page and the scroll words' native bytes
    scroll = sorted(native[o] for o in range(0x1E08 - 0x0000, 0x1E30) if o in native)   # $3E08-$3E2F (ScrollX/Y lo, hi)
    lo_s, hi_s = min(scroll), max(scroll) + 1
    rewritten = list(range(0x3000, 0x3100)) + list(range(lo_s, hi_s))
    base_img = {a: filler(a) for a in list(range(prove.IRAM_LO, prove.IRAM_HI)) + list(range(prove.BW_LO, prove.BW_HI))}
    records, meta = [], []
    tmap = open(os.path.join(GEN, "terrain_map.bin"), "rb").read()
    tlist = open(os.path.join(GEN, "terrain_list.bin"), "rb").read()
    first = True
    for c in tr.all_calls(os.path.join(run, "trace", "all.bin")):
        entry = dict(base_img)
        seen = set()
        for phys, v in c["reads"]:
            if phys >> 13 == 0xF8:
                o = phys & 0x1FFF
                if o not in seen and o in native:
                    entry[native[o]] = v
                seen.add(o)
        expect = {a: entry[a] for a in rewritten}
        final = {}
        for phys, v in c["writes"]:
            if phys >> 13 == 0xF8:
                final[phys & 0x1FFF] = v
        fail = []
        for o, v in final.items():
            if o in statemap.STACK_PAGE or o in smap.none:
                continue
            if o not in native:
                fail.append(f"writes ${0x2000 + o:04X}, which the map does not place")
                continue
            expect[native[o]] = v
            base_img_after = None
        blocks = []
        if first:
            blocks += [(2, 0, bytes(base_img[a] for a in range(prove.IRAM_LO, prove.IRAM_HI))),
                       (1, prove.BW_LO - 0x6000, bytes(base_img[a] for a in range(prove.BW_LO, prove.BW_HI))),
                       (1, 0x10000, tmap), (1, 0x12000, tlist)]
            first = False
        blocks.append((2, 0, bytes(entry[a] for a in range(0x3000, 0x3100))))
        blocks.append((1, lo_s - 0x6000, bytes(entry[a] for a in range(lo_s, hi_s))))
        mail = bytearray(16)
        mail[0] = 1
        mail[1] = index
        mail[2], mail[3], mail[4], mail[5] = c["in"]["a"], c["in"]["x"], c["in"]["y"], prove.regs_p(c["in"]["p"])
        blocks += [(1, prove.QUEUE, b"\x00"), (1, prove.MAIL, bytes(mail))]
        rec = struct.pack("<H", len(blocks))
        for mem, off, data in blocks:
            rec += struct.pack("<BIH", mem, off, len(data)) + data
        rec += struct.pack("<BIB", 1, prove.MAIL, 3)
        rec += struct.pack("<BIH", 2, 0, 0x100) + struct.pack("<BIH", 1, lo_s - 0x6000, hi_s - lo_s)
        rec += struct.pack("<BIH", 1, prove.MAIL, 0x20)
        records.append(rec)
        meta.append((c, expect, fail, final))
    # one last record: nothing run (the flag is already 0), everything read back
    tail = struct.pack("<H", 0) + struct.pack("<BIB", 1, prove.MAIL, 2)
    tail += struct.pack("<BIH", 2, 0, prove.IRAM_HI - prove.IRAM_LO) + struct.pack("<BIH", 1, prove.BW_LO - 0x6000, prove.BW_HI - prove.BW_LO)
    os.makedirs(WORK, exist_ok=True)
    for stale in os.listdir(WORK):
        if stale.endswith(".srm"):
            os.remove(os.path.join(WORK, stale))
    inp, outp = os.path.join(WORK, "calls.in"), os.path.join(WORK, "calls.out")
    with open(inp, "wb") as f:
        f.write(b"RONDOXCH" + b"".join(records) + tail)
    with open(os.path.join(WORK, "script.txt"), "w") as f:
        f.write(f"wait 2\nexchange {os.path.relpath(inp, TOP)} {os.path.relpath(outp, TOP)} 4\n")
    t = time.time()
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                        "--rom", os.path.join(TOP, "build", "snes", "proof.sfc"),
                        "--script", os.path.join(WORK, "script.txt"), "--out", WORK],
                       capture_output=True, text=True, cwd=TOP, timeout=3600)
    if r.returncode:
        sys.exit(f"terraincheck: snesbox failed\n{r.stdout}{r.stderr}")
    out = open(outp, "rb").read()
    size = 4 + 0x100 + (hi_s - lo_s) + 0x20
    bad, first_bad = 0, None
    for k, (c, expect, fail, final) in enumerate(meta):
        blob = out[k * size:(k + 1) * size]
        got = {0x3000 + i: v for i, v in enumerate(blob[4:0x104])}
        got.update({lo_s + i: v for i, v in enumerate(blob[0x104:0x104 + hi_s - lo_s])})
        mail = blob[-0x20:]
        diffs = [a for a in expect if got[a] != expect[a]]
        fail = list(fail) + [f"${a:04X} is ${got[a]:02X}, the original's ${expect[a]:02X}" for a in diffs[:4]]
        for reg, mine, theirs in (("A", mail[8], c["out"]["a"]), ("X", mail[9], c["out"]["x"]), ("Y", mail[10], c["out"]["y"])):
            if mine != theirs:
                fail.append(f"{reg} ${mine:02X}, the original's ${theirs:02X}")
        if (mail[11] ^ c["out"]["p"]) & prove.FLAGS:
            fail.append(f"flags ${mail[11] & prove.FLAGS:02X}, the original's ${c['out']['p'] & prove.FLAGS:02X}")
        if mail[12] != 1 or (mail[14] | mail[15] << 8) != prove.STACK_TOP or mail[0x12]:
            fail.append("did not return as it should")
        if fail:
            bad += 1
            first_bad = first_bad or f"frame {c['frame']}: " + "; ".join(fail)
    # the last read-back: everything not rewritten per call holds what was laid, or a call's write
    end = out[len(meta) * size:]
    allowed = {}
    for c, expect, fail, final in meta:
        for o, v in final.items():
            if o in native:
                allowed.setdefault(native[o], set()).add(v)
    stray = []
    for i, v in enumerate(end[4:4 + prove.IRAM_HI - prove.IRAM_LO]):
        a = prove.IRAM_LO + i
        if a not in rewritten and v != base_img[a] and v not in allowed.get(a, ()):
            stray.append(a)
    for i, v in enumerate(end[4 + prove.IRAM_HI - prove.IRAM_LO:]):
        a = prove.BW_LO + i
        if a not in rewritten and v != base_img[a] and v not in allowed.get(a, ()):
            stray.append(a)
    text = (f"terraincheck: {len(meta)} calls run on bsnes in {time.time() - t:.0f} s; {len(meta) - bad} equal, {bad} differ"
            + (f"\n    first: {first_bad}" if first_bad else "")
            + f"\nterraincheck: {len(stray)} bytes outside the rewritten ones changed"
            + (": " + " ".join(f"${a:04X}" for a in stray[:10]) if stray else "") + "\n")
    open(os.path.join(WORK, "report.txt"), "w").write(text)
    print(text, end="")
    return 1 if bad or stray else 0


if __name__ == "__main__":
    sys.exit(main())
