#!/usr/bin/env python3
"""colours_check.py -- a stage's kind 1 colour list played by the built ROM (bsnes), compared with the loads the disc's list names.

    python3 tools/snes/native/colours_check.py --stage 2 --character 0 --room 0,0 --lists 0x82,0x84 [--rom build/snes/rondo.sfc]

For each list: the loads (tools/snes/assets/writers.py: the disc's own list, colours as the SNES words colourconv.snes makes) are applied in order to the CGRAM entries the room's
colour unit (build/snes/native/colours/layout.json) gives each original background entry; the ROM runs the list (colours_probe.py) and every CGRAM entry the loads wrote is
compared with the last colour written to it. A list with rounds is played once through (the check stops after the last load's step). Prints per list: loads, entries compared,
entries equal, and the first differences."""
import argparse, os, sys, json
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.dont_write_bytecode = True
for _p in ("tools/snes/engine", "tools/snes/assets", "tools/rondo", "tools/snes/logic"):
    sys.path.insert(0, os.path.join(TOP, _p))
sys.path.insert(0, HERE)
import bg_load_build as B  # noqa
import writers  # noqa
import colourconv  # noqa
import colours_probe as probe  # noqa


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--rom", default=os.path.join(TOP, "build/snes/rondo.sfc"))
    ap.add_argument("--stage", type=lambda x: int(x, 0), required=True)
    ap.add_argument("--character", type=int, default=0)
    ap.add_argument("--room", default="0,0", help="step,entry of the room the colour unit is chosen for")
    ap.add_argument("--lists", required=True)
    ap.add_argument("--slot", type=int, default=5)
    ap.add_argument("--wait", type=int, default=8500)
    a = ap.parse_args()
    step, ent = (int(x) for x in a.room.split(","))
    lay = json.load(open(os.path.join(TOP, "build/snes/native/colours/layout.json")))
    rec = next(r for r in lay if r["stage"] == a.stage and r["ch"] == a.character)
    unit = next((u for u, i in rec["units"].items() if [step, ent] in i["rooms"]), None)
    if unit is None:
        sys.exit(f"room {step},{ent} is in no unit of stage {a.stage:02X}")
    cg = {int(k, 16): v for k, v in rec["units"][unit]["cg"].items()}
    print(f"stage {a.stage:02X} character {a.character} room {step},{ent}: unit {unit} of {len(rec['units'])} ({rec['mode']} layout)")
    mem = writers.StageMemory(a.stage, a.character)
    bad = 0
    for n in (int(x, 0) for x in a.lists.split(",")):
        timer, rounds, loads = mem.p.loads(n)
        want = {}
        for addr, colours in loads:
            for i, c in enumerate(colours):
                o = (addr + i) & 0x1FF
                if o < 0x100 and o in cg:
                    want[cg[o]] = colourconv.snes(c)
        frames = len(loads) * (timer + 1) + 16
        res = probe.run(a.rom, a.stage, a.character, step, ent, 1, n, a.slot, frames, a.wait, os.path.join(TOP, "build/snes/crun/check_%d" % os.getpid()))
        last = res[-1]
        diff = [(e, w, last[e]) for e, w in sorted(want.items()) if last[e] != w]
        print(f"list ${n:02X}: timer {timer} rounds ${rounds:02X} loads {len(loads)}: {len(want)} CGRAM entries written by the disc's loads, {len(want) - len(diff)} equal in the ROM after {frames} frames"
              + ("" if not diff else "; first differences " + ", ".join(f"[{e}] want ${w:04X} got ${g:04X}" for e, w, g in diff[:6])))
        bad += bool(diff)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
