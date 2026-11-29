#!/usr/bin/env python3
"""flagreaders.py -- the game's code that reads C or V as SoundCommand leaves them.

    python3 tools/snes/sound/flagreaders.py

Native SoundCommand posts to the mailbox and returns; the C and V the original leaves come from inside its
sound driver (sound_command_exit_shim), which the SA-1 does not run. This finds, in the decomp's assembly
(asm/rondo), every JSR or JMP to SoundCommand or VecSoundCommand and follows each path on from it, through
labels, both ways at each conditional branch (in the same file), until C (and V) is set again (CMP, ADC,
SBC, shifts, CLC/SEC, CLV, BIT, PLP...) or read (BCC/BCS, BVC/BVS, ADC/SBC, ROL/ROR, PHP). It reports
each site whose flag reaches a reader, and each whose flag leaves the routine still unset (RTS, RTI, JMP,
JSR, an indirect jump): its reader, if any, is the caller's or the callee's, which this does not follow.
"""
import bisect
import collections
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
CALL = re.compile(r"^\s*(jsr|jmp)\s+(Vec)?SoundCommand\s*$", re.I)
SETS_C = {"cmp", "cpx", "cpy", "adc", "sbc", "asl", "lsr", "rol", "ror", "clc", "sec", "plp", "rti"}
SETS_V = {"adc", "sbc", "bit", "clv", "plp", "rti"}
READS_C = {"bcc", "bcs", "adc", "sbc", "rol", "ror", "php"}
READS_V = {"bvc", "bvs", "php"}
BRANCH = {"bne", "beq", "bpl", "bmi", "bcc", "bcs", "bvc", "bvs", "bbr0", "bbr1", "bbr2", "bbr3", "bbr4",
          "bbr5", "bbr6", "bbr7", "bbs0", "bbs1", "bbs2", "bbs3", "bbs4", "bbs5", "bbs6", "bbs7"}
LEAVE = {"rts", "rti", "jmp", "jsr", "bsr"}


def parse_all():
    """Every instruction of the game's assembly, one list; every label's place in it; the files."""
    lines, labels, where = [], {}, []
    for path in sorted(glob.glob(os.path.join(TOP, "asm", "rondo", "**", "*.s"), recursive=True)):
        rel = os.path.relpath(path, TOP)
        for n, raw in enumerate(open(path), 1):
            t = raw.split(";")[0].rstrip()
            m = re.match(r"^(\w+):\s*(.*)$", t.strip())
            if m:
                labels.setdefault(m.group(1), len(lines))
                t = m.group(2)
            t = t.strip()
            if t:
                lines.append(None if t.startswith(".") else t)
                where.append((rel, n))
        lines.append(None)          # a file's end ends a path
        where.append((rel, 0))
    return lines, labels, where


def ops(t):
    parts = t.split()
    return parts[0].lower(), (parts[1] if len(parts) > 1 else "")


def callers_index(lines):
    calls = collections.defaultdict(list)
    for i, t in enumerate(lines):
        if t:
            op, arg = ops(t)
            if op in ("jsr", "bsr") and re.match(r"^\w+$", arg):
                calls[arg].append(i)
    return calls


class Flow:
    """Where a flag goes from a place, within its routine: memoized walks. A JSR goes into the callee and,
    if the flag comes back from it untouched, on after the call; an RTS is 'returns'."""

    def __init__(self, lines, labels, calls, starts, flag):
        self.lines, self.labels, self.calls, self.flag = lines, labels, calls, flag
        self.sets, self.reads = (SETS_C, READS_C) if flag == "C" else (SETS_V, READS_V)
        self.starts = starts
        self.memo = {}
        sys.setrecursionlimit(100000)

    def walk(self, start):
        if start in self.memo:
            return self.memo[start]
        self.memo[start] = frozenset()          # a loop back here adds nothing
        out = set()
        todo, seen = [start], set()
        while todo:
            i = todo.pop()
            while True:
                if i in seen or i >= len(self.lines):
                    break
                seen.add(i)
                t = self.lines[i]
                if t is None:
                    out.add(("unknown", i))
                    break
                op, arg = ops(t)
                if op in self.reads:
                    out.add(("read", i))
                    break
                if op in self.sets:
                    break
                if op in ("rts", "rti"):
                    out.add(("returns", None))
                    break
                if op in ("jsr", "bsr"):
                    if arg not in self.labels:
                        out.add(("unknown", i))
                        break
                    inner = self.walk(self.labels[arg])
                    out |= {x for x in inner if x[0] != "returns"}
                    if ("returns", None) in inner:
                        i += 1
                        continue
                    break
                if op == "jmp":
                    if arg in self.labels:
                        i = self.labels[arg]
                        continue
                    out.add(("unknown", i))
                    break
                if op in BRANCH or op == "bra":
                    target = arg.split(",")[-1]
                    if target in self.labels:
                        todo.append(self.labels[target])
                    else:
                        out.add(("unknown", i))
                    if op == "bra":
                        break
                i += 1
        self.memo[start] = frozenset(out)
        return self.memo[start]

    def routine(self, i):
        k = bisect.bisect_right(self.starts, (i, "~")) - 1
        return self.starts[k][1] if k >= 0 else None

    def from_site(self, start, up=4):
        """The flag from a place, on through the returns to the routine's callers, up levels."""
        out, todo, done = set(), [(start, up)], set()
        while todo:
            pos, lv = todo.pop()
            if (pos, lv) in done:
                continue
            done.add((pos, lv))
            for kind, at in self.walk(pos):
                if kind != "returns":
                    out.add((kind, at))
                    continue
                r = self.routine(pos)
                if lv == 0 or r is None:
                    out.add(("unknown", pos))
                    continue
                for c in self.calls.get(r, []):
                    todo.append((c + 1, lv - 1))
        return out


def main():
    lines, labels, where = parse_all()
    calls = callers_index(lines)
    targets = set(calls)
    for t in lines:
        if t:
            op, arg = ops(t)
            if op == "jmp":
                targets.add(arg)
    starts = sorted((at, name) for name, at in labels.items() if name in targets)
    sites = [i for i, t in enumerate(lines) if t and CALL.match(t) and "/audio/" not in where[i][0]]
    found = collections.defaultdict(set)
    unknown = collections.Counter()
    for flag in ("C", "V"):
        fl = Flow(lines, labels, calls, starts, flag)
        for i in sites:
            op, _ = ops(lines[i])
            if op == "jsr":
                outs = fl.from_site(i + 1)
            else:                    # a tail jump: SoundCommand returns to this routine's callers
                outs = set()
                for c in calls.get(fl.routine(i), []):
                    outs |= fl.from_site(c + 1)
            for kind, at in outs:
                if kind == "read":
                    found[flag].add((where[i], where[at], lines[at]))
                else:
                    unknown[flag] += 1
    print("%d calls of SoundCommand outside the sound driver" % len(sites))
    for flag in ("C", "V"):
        print("%s as SoundCommand leaves it, read: %d paths" % (flag, len(found[flag])))
        for (f0, n0), (f1, n1), what in sorted(found[flag]):
            print("   call %s:%d -> %s:%d  %s" % (f0, n0, f1, n1, what))
        print("   paths not followed to the end: %d" % unknown[flag])


if __name__ == "__main__":
    main()
