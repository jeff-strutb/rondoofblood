#!/usr/bin/env python3
"""bounds.py -- the code's worst case per phase (ANALYSIS-STAGE0.md 1.2): every kind that can be on the picture in
the phase (kinds.py KINDS), each at its most (cells: the smaller of all its frames' cells and its copies x its largest
frame; SNES objects: copies x its largest frame's; slivers on a line: copies x its most a line), summed. A bound: it
puts every kind's worst frame on the picture at once, and on one line for the line columns; the PC Engine shows at most
16 cells (32 slivers) a line, which the port reproduces by culling as the original does.

    python3 tools/snes/analysis/bounds.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kinds as K

PHASES = {"S": "before Death", "D1": "Death's fight, $29/$2A half", "D2": "Death's fight, $2D half",
          "R": "Richter's death", "E": "the ending", "C": "the continue screen"}
IN = {"S": "S", "D1": "D", "D2": "D", "R": "SD", "E": "E", "C": "C"}
ONLY = {"D1": {"$2D", "$2E", "$2F", "$30"}, "D2": {"$29 (Death's first form)", "$29 set 3", "$2A ring of seven (set 8)",
                                                  "$2A (set 3)"}}
TRANSITION_30_2F = 48           # sprshare.py: $30's copies dying out while $2F's build up after $2D is hit


def main():
    print("| phase | input-driven cells | all cells | SNES objects | slivers on a line (asked) |")
    print("|---|---|---|---|---|")
    for ph, name in PHASES.items():
        ic = ac = ob = sl = 0
        both = False
        for nm, kind, st, frs, n, life, phs, src in K.KINDS:
            if not any(p in phs for p in IN[ph]) or nm in ONLY.get(ph, ()):
                continue
            if ph == "R" and nm in ("Death", "scythe"):
                pass
            k = K.kind_stats(st, frs)
            if not k:
                continue
            if nm in ("$2F", "$30") and ph == "D2":
                if not both:
                    c = TRANSITION_30_2F
                    both = True
                else:
                    c = 0
            else:
                c = min(k["union"], n * k["cells"])
            ac += c
            if st not in (5, 6):
                ic += c
            ob += n * k["objs"]
            sl += n * k["line_slivers"]
        print("| %s (%s) | %d | %d | %d | %d |" % (ph, name, ic, ac, ob, sl))


if __name__ == "__main__":
    main()
