#!/usr/bin/env python3
"""room2_survey.py -- how many BG palettes every room of the game needs: plain colour packing, and by camera region, for a palette budget.

    python3 tools/snes/engine/room2_survey.py [--budget N] [--stages 06,..] [--out FILE]

Runs room.py's conversion (mixed packing, script words and animated tiles included in the packing) over every room bg_load_build.py builds and prints
the counts; --out writes every room's line as JSON.
"""
import argparse
import json
import multiprocessing
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import bg_load_build as B  # noqa: E402


def one(job):
    sid, c, budget = job
    out = []
    B.convert_stage_survey(sid, c, budget, out)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--budget", type=int, default=4)
    ap.add_argument("--stages")
    ap.add_argument("--out")
    a = ap.parse_args()
    stages = [int(x, 16) for x in a.stages.split(",")] if a.stages else list(B.NORMAL) + list(B.SECOND)
    jobs = [(s, c, a.budget) for s in stages for c in (0, 1)]
    with multiprocessing.Pool(12) as p:
        res = [r for rr in p.imap_unordered(one, jobs) for r in rr]
    res.sort(key=lambda r: (r["stage"], r["character"], r["step"], r["entry"]))
    over_plain = [r for r in res if r["plain"] > a.budget]
    unfit = [r for r in res if not r["fits"]]
    print(f"budget {a.budget}: {len(res)} rooms; plain packing over budget {len(over_plain)}; still over after regions {len(unfit)}; "
          f"soft words left blank {sum(r['soft_left'] for r in res)}; most tiles {max(r['tiles'] for r in res)}")
    for r in unfit:
        print(f"  {r['stage']:02X} c{r['character']} step {r['step']} entry {r['entry']:02X}: plain {r['plain']} bins {r['bins']}, regions need {r['slots_used']} slots, "
              f"most bins in a window {r['max_resident']}, floor {r['floor']}")
    if a.out:
        json.dump(res, open(a.out, "w"))


if __name__ == "__main__":
    main()
