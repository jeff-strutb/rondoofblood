#!/usr/bin/env python3
"""settled.py -- where each routine whose C ends with registers unlike its assembly's (REGISTERS) stands.

Two runs say whether anything reads those registers:

  equiv.py --mixed-frames   whole frames of a recorded play, the routine's C in place of its assembly, to the frame's
                            RTI (mixed_frames_RUN.tsv, one for each recording): SAME there settles it for the play,
                            where no recording has it DIFFERENT;
  equiv.py --mixed          each caller's assembly with the routine's C (mixed_callees.tsv): UNREAD settles it for the
                            callers' states, UNREAD OR PASSED ON when a difference is passed up past twelve callers.

Each routine gets one standing, the first that holds:

  DIFFERENT         some run has the C change what the game does: the C is wrong;
  SETTLED BOTH      its different registers are read by nothing in any frame of the play that ran it, nor by any
                    of its callers (on the callers' states);
  SETTLED IN PLAY   by nothing in the play's frames (its callers' own states leave it open);
  SETTLED BY CALLERS  by none of its callers (it never ran in the play, or the play's runs were inconclusive);
  PASSED ON         by its callers, past twelve levels up;
  NOT SETTLED       none of these (not reached, no caller found, or each run inconclusive).

Writes build/rondo/equiv/settled.tsv and prints the counts.

    python3 tools/rondo/settled.py
"""
import collections
import csv
import glob
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import equiv  # noqa: E402


def rows(name):
    path = os.path.join(equiv.OUT, name)
    if not os.path.exists(path):
        return []
    return [r for r in csv.reader(open(path), delimiter="\t") if r and r[0] != "verdict"]


def main():
    regs = [r[1] for r in csv.reader(open(os.path.join(equiv.OUT, "report.tsv")), delimiter="\t")
            if r and r[0] == "REGISTERS"]
    frames = {}                                    # routine -> its verdict over every recording's frames
    for path in sorted(glob.glob(os.path.join(equiv.OUT, "mixed_frames_*.tsv"))):
        for r in rows(os.path.basename(path)):
            old = frames.get(r[1])
            rank = ("DIFFERENT", "NO RESULT", "PASSED_ON", "SAME", "INCONCLUSIVE", "UNREACHED")   # the worst wins
            if old is None or rank.index(r[0]) < rank.index(old[0]):
                frames[r[1]] = r
    callers = {r[1]: r for r in rows("mixed_callees.tsv")}
    out, counts = [], collections.Counter()
    for name in regs:
        f, c = frames.get(name), callers.get(name)
        fv, cv = f[0] if f else "", c[0] if c else ""
        if fv == "DIFFERENT" or cv == "DIFFERENT":
            standing = "DIFFERENT"
        elif fv == "SAME" and cv == "UNREAD":
            standing = "SETTLED BOTH"
        elif fv == "SAME":
            standing = "SETTLED IN PLAY"
        elif cv == "UNREAD":
            standing = "SETTLED BY CALLERS"
        elif cv == "UNREAD OR PASSED ON":
            standing = "PASSED ON"
        else:
            standing = "NOT SETTLED"
        counts[standing] += 1
        out.append((standing, name, fv or "not in the play", cv or "-"))
    path = os.path.join(equiv.OUT, "settled.tsv")
    with open(path, "w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t")
        w.writerow(["standing", "routine", "whole frames of the play", "callers"])
        w.writerows(sorted(out))
    print(f"{len(regs)} routines whose C ends with other registers: {path}")
    for k in ("DIFFERENT", "SETTLED BOTH", "SETTLED IN PLAY", "SETTLED BY CALLERS", "PASSED ON", "NOT SETTLED"):
        print(f"  {k:18} {counts[k]}")


if __name__ == "__main__":
    main()
