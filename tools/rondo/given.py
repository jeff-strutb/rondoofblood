#!/usr/bin/env python3
"""given.py -- whether every caller passes the register value a GIVEN routine's C takes as given.

equiv.py reports GIVEN when a routine's C matches its assembly only once one register (A, X or Y) has one value on
entry. That is safe only if every way into the routine gives it that value. For each such routine, every place that
reaches its entry (a JSR, a JMP, a dispatch through a table) is found in the assembly, and the register's value there is
worked out by following the caller's code forward from its entry: loads of a constant, transfers, INC and DEC of a
known value; anything else (a load from memory, a pull, a call, paths that disagree) leaves it unknown. When the value
there is the caller's own entry value, the caller's callers are asked in turn (to a depth of 6).

  proven    every place gives the value;
  refuted   some place gives another value (the C is wrong for it);
  unknown   some place's value cannot be worked out this way.

Reads build/rondo/equiv/report.tsv (or the file named), writes build/rondo/equiv/given.csv, prints the counts.

    python3 tools/rondo/given.py [report.tsv]
"""
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import equiv  # noqa: E402
import liveness  # noqa: E402

REG = {"A": 0, "X": 1, "Y": 2}
UNKNOWN, ENTRY = "?", "entry"


def step(vals, name, mode, img, d):
    """The registers after one instruction: a tuple of (value, ENTRY or UNKNOWN) for A, X, Y."""
    a, x, y = vals

    def inc(v, k):
        return (v + k) & 0xFF if isinstance(v, int) else UNKNOWN
    imm = img[d + 1] if mode == "imm" else None
    if name == "lda":
        a = imm if imm is not None else UNKNOWN
    elif name == "ldx":
        x = imm if imm is not None else UNKNOWN
    elif name == "ldy":
        y = imm if imm is not None else UNKNOWN
    elif name == "cla":
        a = 0
    elif name == "clx":
        x = 0
    elif name == "cly":
        y = 0
    elif name == "tax":
        x = a
    elif name == "tay":
        y = a
    elif name == "txa":
        a = x
    elif name == "tya":
        a = y
    elif name == "sxy":
        x, y = y, x
    elif name == "sax":
        a, x = x, a
    elif name == "say":
        a, y = y, a
    elif name == "inx":
        x = inc(x, 1)
    elif name == "dex":
        x = inc(x, -1)
    elif name == "iny":
        y = inc(y, 1)
    elif name == "dey":
        y = inc(y, -1)
    elif name in ("pla", "tsx", "tma") or (name in ("adc", "sbc", "and", "ora", "eor", "asl", "lsr", "rol", "ror",
                                                    "inc", "dec") and mode in ("imm", "acc", "zp", "zpx", "abs", "abx",
                                                                               "aby", "izp", "izx", "izy")):
        if name in ("inc", "dec", "asl", "lsr", "rol", "ror") and mode != "acc":
            pass                                     # memory only
        else:
            a = UNKNOWN
    elif name == "plx":
        x = UNKNOWN
    elif name == "ply":
        y = UNKNOWN
    elif name in ("tii", "tdd", "tin", "tia", "tai"):
        pass                                         # block moves keep A, X and Y
    return (a, x, y)


def values_at(prog, entry, body, want):
    """The register values at each of the places `want` (instruction discs) in the code from entry: {disc: vals}."""
    img = prog.image
    state = {entry: (ENTRY, ENTRY, ENTRY)}
    todo = [entry]
    seen = 0
    while todo and seen < 200000:
        seen += 1
        d = todo.pop()
        vals = state[d]
        node = prog.node.get(d)
        if node is None:
            continue
        pc, n, name, mode, target = node
        if name is None:
            continue
        nxt = []
        if d in prog.calls:
            nxt.append((d + n, (UNKNOWN, UNKNOWN, UNKNOWN)))     # a callee may change any of them
        elif d not in getattr(prog, "tails", {}):
            after = step(vals, name, mode, img, d)
            for s in prog.succ.get(d) or ():
                if s != "INDIRECT" and s in body:
                    nxt.append((s, after))
        for s, v in nxt:
            old = state.get(s)
            new = v if old is None else tuple(o if o == w else UNKNOWN for o, w in zip(old, v))
            if new != old:
                state[s] = new
                todo.append(s)
    return {w: state.get(w) for w in want}


def main():
    report = sys.argv[1] if len(sys.argv) > 1 else os.path.join(equiv.OUT, "report.tsv")
    given = []
    for row in csv.reader(open(report), delimiter="\t"):
        if row and row[0] == "GIVEN":
            m = re.search(r"when ([AXY]) is ([0-9A-F]{2}) on entry", row[7])
            if m:
                given.append((row[1], m.group(1), int(m.group(2), 16)))
    routines, image = equiv.load_routines()
    prog = liveness.Program(routines, image)
    body = liveness.procedures(prog)
    by_name = {r["name"]: r for r in routines}

    # every place that reaches an entry: (the place's disc, how)
    reach = {}
    for d, cs in prog.calls.items():
        for c in cs or ():
            reach.setdefault(c, []).append((d, "call"))
    for d, ts in prog.tables.items():
        for t in ts or ():
            reach.setdefault(t, []).append((d, "table"))
    for d, succ in prog.succ.items():
        node = prog.node.get(d)
        if node and node[2] == "jmp" and node[3] == "abs":
            for s in succ or ():
                reach.setdefault(s, []).append((d, "jump"))
    owners = {}
    for e, b in body.items():
        for d in b:
            owners.setdefault(d, []).append(e)
    cache = {}

    def value_into(entry, reg, depth, seen):
        """The set of values reg has at every place that reaches entry; UNKNOWN in it when one cannot be told."""
        key = (entry, reg)
        if key in cache:
            return cache[key]
        if depth > 6 or entry in seen:
            return {UNKNOWN}
        seen = seen | {entry}
        places = reach.get(entry, [])
        if not places:
            return {UNKNOWN}                             # entered from nowhere the graph knows
        out = set()
        for d, how in places:
            for p in owners.get(d, []):
                v = values_at(prog, p, body[p], [d])[d]
                if v is None:
                    continue
                v = v[REG[reg]]
                if v == ENTRY:
                    out |= value_into(p, reg, depth + 1, seen)
                else:
                    out.add(v)
            if not owners.get(d):
                out.add(UNKNOWN)
        cache[key] = out
        return out

    rows, counts = [], {}
    for name, reg, want in given:
        r = by_name[name]
        got = value_into(r["disc"], reg, 0, frozenset())
        if got == {want}:
            verdict = "proven"
        elif any(isinstance(v, int) and v != want for v in got):
            verdict = "refuted"
        else:
            verdict = "unknown"
        counts[verdict] = counts.get(verdict, 0) + 1
        rows.append((verdict, name, f"{reg}={want:02X}", " ".join(sorted(f"{v:02X}" if isinstance(v, int) else v for v in got))))
    out = os.path.join(equiv.OUT, "given.csv")
    with open(out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["verdict", "routine", "taken as given", "values its callers give"])
        w.writerows(sorted(rows))
    print(f"{len(rows)} GIVEN routines: {out}")
    for k in ("proven", "refuted", "unknown"):
        print(f"  {k:8} {counts.get(k, 0)}")


if __name__ == "__main__":
    main()
