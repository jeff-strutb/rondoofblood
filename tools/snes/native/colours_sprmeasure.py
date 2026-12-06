#!/usr/bin/env python3
"""colours_sprmeasure.py: sprite palette demand per stage id from the recorded runs (build/snes/measure/*/owners.jsonl).
Conflict(P1,P2) = some recorded frame in which both draw a pixel of colour index i with different colours. Stage-fixed assignment = greedy colouring of the
conflict graph (HUD included: Mode 3 draws it as sprites). Prints per stage: P seen, bins (fixed), most per frame after frame-wise merging."""
import collections, glob, json, os, sys, re
TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
START = {"stage_00": 10186, "attract": 0}


def start(n):
    return START.get(n, 27000 if n[:5] in ("stage", "scene") else 20000)


def bits(m):
    return [i for i in range(1, 16) if m >> i & 1]


def stage_of(name):
    m = re.match(r"(?:stage|section|play|room|attract)_([0-9A-F]{2})", name)
    return m.group(1) if m else None


def main():
    per = collections.defaultdict(lambda: dict(conf=collections.defaultdict(set), seen=set(), frames=0, hist=collections.Counter(), pairs=collections.Counter()))
    for p in sorted(glob.glob(os.path.join(TOP, "build", "snes", "measure", "*", "owners.jsonl"))):
        n = os.path.basename(os.path.dirname(p))
        sid = stage_of(n)
        if not sid:
            continue
        S = per[sid]
        for line in open(p):
            r = json.loads(line)
            if r["f"] <= start(n):
                continue
            pal = r["pal"]
            use = collections.defaultdict(int)
            for o in r["objs"][:-1]:
                if o is None:
                    continue
                for q, m in o[10]:
                    use[q] |= m
            S["frames"] += 1
            Ps = sorted(use)
            S["seen"] |= set(Ps)
            col = {q: {i: pal[q * 16 + i] for i in bits(m)} for q, m in use.items()}
            for a in Ps:
                for b in Ps:
                    if a < b and any(col[a][i] != col[b][i] for i in col[a] if i in col[b]):
                        S["conf"][a].add(b); S["conf"][b].add(a)
            # frame-wise compatible bins
            bins = []
            for q in sorted(Ps, key=lambda q: -len(col[q])):
                for b in bins:
                    if all(b.get(i, c) == c for i, c in col[q].items()):
                        b.update(col[q]); break
                else:
                    bins.append(dict(col[q]))
            S["hist"][len(bins)] += 1
    for sid in sorted(per):
        S = per[sid]
        order = sorted(S["seen"], key=lambda q: -len(S["conf"][q]))
        bin_of = {}
        nb = 0
        for q in order:
            used = {bin_of[x] for x in S["conf"][q] if x in bin_of}
            b = 0
            while b in used:
                b += 1
            bin_of[q] = b
            nb = max(nb, b + 1)
        print(f"{sid}: frames {S['frames']:6} P seen {len(S['seen']):2} stage-fixed bins {nb}  per-frame merged most {max(S['hist'])}  hist " + " ".join(f"{k}:{v}" for k, v in sorted(S["hist"].items())))


main()
