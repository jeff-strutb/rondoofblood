#!/usr/bin/env python3
"""pointerbanks.py -- places the bank bytes of pointers stored in RAM (snes/game/CONVENTIONS.md, section 2).

    python3 tools/snes/logic/pointerbanks.py

A pointer stored in RAM and dereferenced from another file has a parallel byte array `<PointerName>Bank`. This tool keeps
snes/game/map.d/pointerbanks.map: the pre-placed ones below, then every `MISSING STATE: Name[count]` line of snes/game/hw/*.txt that
state.inc lacks, each put in the first free native bytes ($6100-$7FFF, $3100-$36FF). Lines already in the file never move.
"""
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import statemap as S  # noqa: E402

# Placements decided by hand (integration, snes/game/INTEGRATION.txt): native bytes the converters' notes name as MISSING STATE.
# Names that are the same original bytes are ONE placement with aliases ("NAME - alias SRC" lines, statemap.py).
# (name, bytes): placed natively, first free run, in this order.
NATIVE = [("OverlayRamBA41", 240),            # 70:BA41, overlay 12DC's trail (calls_b13/16/17 call it OverlayRamBA41, calls_b41 AimTrailThenSteer12DCTrail)
          ("OverlayRamC7FC", 240),            # 71:C7FC, overlay 101E's trail (TurnThenTrail101ETrail is 128 of these 240)
          ("OverlayRam7E00", 64),
          ("Stage07AngleTrail", 129),         # $C5F6, ShiftAngleTrail0BFDTrail
          ("Stage08PartAngle", 128), ("Stage08SpeedXHi", 128), ("Stage08SpeedXLo", 128), ("Stage08SpeedYHi", 128), ("Stage08SpeedYLo", 128),
          ("ColumnBumps0ECB", 144),           # 74:D8F7-$D986: six runs of 24 (Bumps, Raised, Timers, then the second ripple's)
          ("OverlayEffectLists", 2), ("OverlayEffectFadeLists", 2), ("OverlayEffectShadeLists", 2), ("OverlayEffectColourLists", 2),
          ("OverlayTileScripts", 2), ("OverlayTileScriptsBank", 1), ("zScriptPtrBank", 1),
          ("OverlayListChannelSeqs", 4), ("OverlayListChannelSeqsBank", 1), ("OverlayWindow8000", 1)]    # $9800/$9802 of the stage overlay: pointers to the list channels' sequence table and VRAM list table
ALIASES = [("AimTrailThenSteer12DCTrail", "OverlayRamBA41"), ("TurnThenTrail101ETrail", "OverlayRamC7FC"),
           ("ColumnRaised0ECB", "ColumnBumps0ECB+24"), ("ColumnTimers0ECB", "ColumnBumps0ECB+48"), ("ColumnBumpsB0ECB", "ColumnBumps0ECB+72"),
           ("ColumnRaisedB0ECB", "ColumnBumps0ECB+96"), ("ColumnTimersB0ECB", "ColumnBumps0ECB+120"),
           ("RunRipple0ECBColumnsB", "ColumnBumps0ECB"), ("RunRipple0ECBColumns", "ColumnBumps0ECB+24"),
           ("RunRippleB0ECBColumnsB", "ColumnBumps0ECB+72"), ("RunRippleB0ECBColumns", "ColumnBumps0ECB+96"),
           ("OverlayRamBB66", "Stage08PointBuffer"), ("OverlayRamBBA6", "Stage08PointBuffer+64"),     # 6D:BB66: the path buffer of overlay 088A is the stage 8 loader's buffer
           ("ObjectPool3F90", "RasterMarks+1"),                       # $3F90, 112 bytes of RasterMarks' 113
           ("ExitDoorFlags26EF", "$26EF"), ("ScrollOffsetSwitch", "$3EBA"),
           ("CardArg221f", "$221F"), ("CardArg2220", "$2220"), ("CardArg2221", "$2221"), ("CardArg2222", "$2222"), ("CardArg2225", "$2225"),
           ("PathLoopWordA0EBB", "StageVramBuffer+189"), ("PathLoopWordB0EBB", "StageVramBuffer+190"),   # $3DBD, $3DBE
           ("MenuBlocked", "SaveWorkArea+219"), ("PadRepeat", "SaveWorkArea+242")]                      # 6A:7DDB, 6A:7DF2 (8 bytes)

PRE = [("ListChannelListBank", 8), ("ScriptSlotScriptBank", 12), ("LevelStreamBank", 1)]
OUT = os.path.join(S.GAME_DIR, "map.d", "pointerbanks.map")


def main():
    have = {}
    if os.path.exists(OUT):
        for ln in open(OUT):
            t = ln.split("#")[0].split()
            if t and t[1] != "-":
                have[t[0]] = (t[1], int(re.search(r"\[(\d+)\]", t[2]).group(1)) if "[" in t[2] else 1)
    want = dict(PRE)
    want.update(dict(NATIVE))
    for f in sorted(glob.glob(os.path.join(S.GAME_DIR, "hw", "*.txt"))):
        for ln in open(f):
            m = re.match(r"\s*MISSING STATE:\s*(\w+)(?:\[(\d+)\])?", ln)
            if m:
                want[m.group(1)] = max(want.get(m.group(1), 1), int(m.group(2) or 1))
    for n, _ in ALIASES:
        want.pop(n, None)
    m = S.Map([p for p in S.map_files() if p != OUT])
    names = {x[0] for x in m.lines} | {x[0] for x in m.outside} | set(S.ram_names())
    used = set(m.original) | {a for a, n in m.nbytes.items() if n in have}
    for n, (a, c) in have.items():
        used |= set(range(int(a.lstrip("$"), 16), int(a.lstrip("$"), 16) + c))
    new = []
    for n, c in want.items():
        if n in have:
            continue
        if n in names and n not in dict(NATIVE):
            continue
        for a in list(range(0x6100, 0x8000)) + list(range(0x3100, 0x3700)):
            if all(a + k not in used and a + k < 0x8000 for k in range(c)) and (a + c <= 0x8000):
                used |= set(range(a, a + c))
                new.append((n, a, c))
                break
        else:
            sys.exit(f"pointerbanks: no free native run of {c} bytes for {n}")
    text = open(OUT).read() if os.path.exists(OUT) else (
        "# Bank bytes of pointers stored in RAM: <PointerName>Bank, one byte per element, native only. Made by\n"
        "# tools/snes/logic/pointerbanks.py (lines already here never move).\n")
    for n, a, c in new:
        text += f"{n:28} ${a:04X}   nbyte[{c}]   -\n"
    done = set(re.findall(r"^(\w+)\s+-\s+alias", text, re.M))
    for n, src in ALIASES:
        if n not in done:
            text += f"{n:28} -       alias       {src}\n"
    S.write_atomic(OUT, text)
    print(f"pointerbanks: {len(new)} placed now, {len(have) + len(new)} in the fragment")


if __name__ == "__main__":
    sys.exit(main())
