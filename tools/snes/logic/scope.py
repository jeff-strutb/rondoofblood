#!/usr/bin/env python3
"""scope.py -- what the original runs during Stage 0's play, routine by routine, with the overlay resolved.

    python3 tools/snes/logic/scope.py RUN

RUN is a measure run with a `trace` window (tools/snes/scripts/pce/trace_00.txt, made by
tools/snes/logic/trace.py), whose OUT/trace/ holds exec.bin (every physical address an instruction
began at in the window, with its count and the logical pages it ran at) and banks_start.bin and
banks_end.bin (the RAM banks as the window opened and closed).

What is done, and what is compared:
  1. The memory of Stage 0 as Richter is replayed from the disc (tools/snes/assets/disc.py: the
     kernel's start, then stage 0's scenes), giving for each byte of banks $68-$87 the disc offset it
     was loaded from. For every executed address in those banks, each byte of its instruction is
     compared with the window's first and last RAM: the code that ran is the code the replay says
     was loaded (a byte that differs is reported and the address is left unmapped).
  2. Each executed address's disc offset is found in the filed routines (every `@routine` block under
     asm/rondo, decoded instruction by instruction with tools/rondo/huc.py, as asmbuild.py places
     them), and the routine's `@run` address there is compared with the logical address it ran at.
     An address that is not an instruction start of the routine it falls in is reported.
     An address in no filed routine is looked up in the code map's list (build/rondo/codemap/todo.csv,
     tools/rondo/codemap.py --todo): a "copy" there is the same instructions as the filed routine it
     names, loaded at another place (each stage overlay holds its own copies); its instruction is found
     at the same offset in that routine and its opcode byte compared. The copy keeps its own entry
     address and its source's file, name, class and instructions. A place the map lists as "to do"
     (not decompiled) is reported.
  3. Addresses in banks below $40 are the System Card's ROM; in bank $F8, base RAM.
  4. Each routine executed is classed from its own instructions: "sound" (asm/rondo/audio), "hardware"
     (it touches the PC Engine's hardware itself: ST0/ST1/ST2, TAM/TMA, CSL/CSH, a load, store or
     block move at a logical address below $2000, the I/O page, or a JSR or JMP into the System Card at
     $E000 and up), else "logic". "hardware" is the brief's "mixed": what it does besides is converted
     and the hardware part left as a named call.

Writes build/snes/logic/scope.csv (one row a routine), build/snes/logic/scope_files.csv (by file and
class) and build/snes/logic/routines.txt (every routine whose entry ran in the window, logic and
hardware, in measure's `trace list` form), and prints the totals. Exit 1 when any executed address of
banks $68-$87 cannot be mapped to a filed routine.
"""
import bisect
import collections
import csv
import glob
import os
import re
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import huc  # noqa: E402
import disc  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "logic")
SECTOR = 2048
TAG = re.compile(r"@routine\s+([0-9A-Fa-f]{4}):([0-9A-Fa-f]{3})\s+(\w+)")
RUN = re.compile(r"@run\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})")
HW_OPS = {"st0", "st1", "st2", "tam", "tma", "csl", "csh"}
BLOCK = {"tii", "tdd", "tin", "tia", "tai"}
NOT_ACCESS = {"jsr", "jmp", "bsr", "bra", "beq", "bne", "bcc", "bcs", "bpl", "bmi", "bvc", "bvs"}


def routines():
    """Every filed routine: disc offset, length, run bank and address, name, file, instruction starts."""
    track = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    out = []
    for path in sorted(glob.glob(os.path.join(TOP, "asm", "rondo", "**", "*.s"), recursive=True)):
        if os.sep + "raw" + os.sep in path:
            continue
        lines = open(path, encoding="ascii").read().split("\n")
        starts = [i for i, ln in enumerate(lines) if TAG.search(ln)]
        for k, i in enumerate(starts):
            hi = starts[k + 1] if k + 1 < len(starts) else len(lines)
            tag = TAG.search(lines[i])
            run = None
            for ln in lines[i:hi]:
                run = run or RUN.search(ln)
            d = int(tag.group(1), 16) * SECTOR + int(tag.group(2), 16)
            pc = int(run.group(2), 16)
            off, inst = 0, []
            for ln in lines[i:hi]:
                if ln.startswith("    "):
                    n, name, mode, ops, _ = huc.decode(track, d + off, pc + off)
                    inst.append((off, name, mode, ops))
                    off += n
            out.append({"disc": d, "end": d + off, "bank": int(run.group(1), 16), "run": pc, "name": tag.group(3),
                        "file": os.path.relpath(path, os.path.join(TOP, "asm", "rondo")), "inst": inst})
    out.sort(key=lambda r: r["disc"])
    return out


def touches_hardware(r):
    for _, name, mode, ops in r["inst"]:
        if name in HW_OPS:
            return True
        if name in BLOCK and (ops[0] < 0x2000 or ops[1] < 0x2000):
            return True
        if name in ("jsr", "jmp") and mode == "abs" and ops[0] >= 0xE000:
            return True
        if mode in ("abs", "abx", "aby") and name not in NOT_ACCESS and ops[0] < 0x2000:
            return True
        if mode in ("tab", "tax") and ops[1] < 0x2000:
            return True
    return False


def byte_copies(rts, keys, mem, execs, listed):
    """Copies the code map does not list: for each executed instruction in no filed routine and no listed copy,
    every filed instruction whose 8 bytes equal its own 8 is a candidate (routine, offset), and so a candidate
    copy of that routine starting offset bytes earlier; each address takes the candidate start most addresses
    agree on. A copy is accepted when each of its executed instructions is an instruction start of the source
    with the same opcode byte. [(start, end, run, source)]"""
    track = mem.disc
    idx = collections.defaultdict(list)
    for r in rts:
        for off, *_ in r["inst"]:
            idx[track[r["disc"] + off:r["disc"] + off + 8]].append((r, off))
    cand = {}
    votes = collections.Counter()
    for a, (n, pg) in execs.items():
        bank = a >> 13
        if not 0x68 <= bank <= 0x87:
            continue
        o = mem.origin[bank][a & 0x1FFF]
        if o is None:
            continue
        k = bisect.bisect_right(keys, o) - 1
        if (k >= 0 and rts[k]["disc"] <= o < rts[k]["end"]) or any(c[0] <= o < c[1] for c in listed):
            continue
        logical = [p << 13 | (a & 0x1FFF) for p in range(8) if pg >> p & 1][0]
        cand[a] = [(r["name"], o - off, logical - off, r) for r, off in idx.get(track[o:o + 8], [])]
        for c in {(c[0], c[1]) for c in cand[a]}:
            votes[c] += 1
    out = {}
    for a, cs in cand.items():
        if cs:
            best = max(cs, key=lambda c: (votes[c[0], c[1]], c[0]))
            out[(best[0], best[1])] = (best[1], best[1] + best[3]["end"] - best[3]["disc"], best[2], best[3])
    return list(out.values())


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    tdir = os.path.join(sys.argv[1], "trace")
    raw = open(os.path.join(tdir, "exec.bin"), "rb").read()
    assert raw[:8] == b"RONDOEXE"
    execs = {}
    for i in range(8, len(raw), 9):
        a, n, pg = struct.unpack_from("<IIB", raw, i)
        execs[a] = (n, pg)
    start = open(os.path.join(tdir, "banks_start.bin"), "rb").read()
    end = open(os.path.join(tdir, "banks_end.bin"), "rb").read()

    mem = disc.Memory()
    mem.start()
    mem.stage(0, 0)
    rts = routines()
    keys = [r["disc"] for r in rts]
    by_name = {r["name"]: r for r in rts}
    copies = []                                     # (place, end, run, source routine) from the code map
    todo = []
    with open(os.path.join(TOP, "build", "rondo", "codemap", "todo.csv")) as f:
        for row in csv.DictReader(f):
            sec, off = row["place"].split(":")
            d = int(sec, 16) * SECTOR + int(off, 16)
            if row["status"] == "copy" and row["name"] in by_name:
                copies.append((d, d + int(row["bytes"]), int(row["run"], 16), by_name[row["name"]]))
            elif row["status"] == "to do":
                todo.append((d, d + int(row["bytes"]), row["place"]))
    copies += byte_copies(rts, keys, mem, execs, copies)
    by_routine = collections.defaultdict(lambda: [0, 0, set()])     # executions, addresses, banks its entry ran in
    rts_copy = {}
    card = collections.Counter()
    base_ram = collections.Counter()
    unmapped = []
    for a, (n, pg) in sorted(execs.items()):
        bank, off = a >> 13, a & 0x1FFF
        if bank < 0x40:
            card["instructions"] += 1
            card["executions"] += n
            continue
        if bank == 0xF8:
            base_ram[a] += n
            continue
        if not 0x68 <= bank <= 0x87:
            unmapped.append((a, "bank outside the RAM banks"))
            continue
        i = bank - 0x68
        o = mem.origin[bank][off]
        if o is None:
            unmapped.append((a, "not loaded from the disc by the replay"))
            continue
        k = bisect.bisect_right(keys, o) - 1
        r = rts[k] if k >= 0 else None
        run0 = None
        if not r or not r["disc"] <= o < r["end"]:
            hit = [c for c in copies if c[0] <= o < c[1]]
            if not hit:
                why = [t[2] for t in todo if t[0] <= o < t[1]]
                unmapped.append((a, f"disc {o // SECTOR:04X}:{o % SECTOR:03X} in no filed routine"
                                 + (f" (the code map's 'to do' at {why[0]})" if why else "")))
                continue
            d0, _, run0, r = hit[0]
            k = ("copy", d0)
            rel = o - d0
            rts_copy[k] = (d0, run0, r)
            src = r["disc"] + rel
            if not any(x[0] == rel for x in r["inst"]) or mem.disc[src] != mem.disc[o]:
                unmapped.append((a, f"copy of {r['name']}: no matching instruction at +{rel:X}"))
                continue
        else:
            rel = o - r["disc"]
        inst = [x for x in r["inst"] if x[0] == rel]
        if not inst:
            unmapped.append((a, f"not an instruction start of {r['name']}"))
            continue
        length = huc.length(mem.bank[bank][off])
        if any(start[i * 8192 + ((off + j) & 0x1FFF)] != mem.bank[bank][(off + j) & 0x1FFF]
               or end[i * 8192 + ((off + j) & 0x1FFF)] != mem.bank[bank][(off + j) & 0x1FFF] for j in range(length)):
            unmapped.append((a, f"{r['name']}: the RAM's bytes differ from the replay's"))
            continue
        runat = (run0 if run0 is not None else r["run"]) + rel
        for p in range(8):
            if pg >> p & 1 and (p << 13 | off) != runat:
                unmapped.append((a, f"{r['name']}: ran at ${p << 13 | off:04X}, filed at ${runat:04X}"))
        if run0 is None and r["bank"] != bank:
            unmapped.append((a, f"{r['name']}: ran in bank {bank:02X}, filed as {r['bank']:02X}"))
        e = by_routine[k]
        e[0] += n
        e[1] += 1
        if rel == 0:
            e[2].add(bank)
        e.append(bank)

    os.makedirs(OUT, exist_ok=True)
    rows = []
    for k, e in sorted(by_routine.items(), key=lambda kv: str(kv[0])):
        n, naddr, entered = e[0], e[1], e[2]
        if isinstance(k, tuple):
            d0, run0, r = rts_copy[k]
            name, run, place = r["name"] + "@copy", f"{e[3]:02X}:{run0:04X}", d0
        else:
            r = rts[k]
            name, run, place = r["name"], f"{r['bank']:02X}:{r['run']:04X}", r["disc"]
        cls = "sound" if r["file"].startswith("audio" + os.sep) else "hardware" if touches_hardware(r) else "logic"
        rows.append({"file": r["file"], "routine": name, "run": run,
                     "disc": f"{place // SECTOR:04X}:{place % SECTOR:03X}", "class": cls,
                     "instructions": len(r["inst"]), "executed": naddr, "runs": n, "entered": int(bool(entered))})
    with open(os.path.join(OUT, "scope.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)
    files = collections.OrderedDict()
    for row in sorted(rows, key=lambda x: (x["file"], x["class"])):
        key = (row["file"], row["class"])
        s = files.setdefault(key, [0, 0, 0])
        s[0] += 1
        s[1] += row["instructions"]
        s[2] += row["executed"]
    with open(os.path.join(OUT, "scope_files.csv"), "w") as f:
        f.write("file,class,routines,instructions,executed\n")
        for (fl, cl), s in files.items():
            f.write(f"{fl},{cl},{s[0]},{s[1]},{s[2]}\n")
    with open(os.path.join(OUT, "routines.txt"), "w") as f:
        f.write("# Made by tools/snes/logic/scope.py: every filed routine whose entry ran in Stage 0's play window.\n")
        for row in rows:
            if row["entered"] and row["class"] != "sound":
                f.write(f"{row['run']} {row['routine']}\n")
    tot = collections.Counter()
    for row in rows:
        tot[row["class"], "routines"] += 1
        tot[row["class"], "instructions"] += row["instructions"]
        tot[row["class"], "executed"] += row["executed"]
    print(f"executed addresses in the window: {len(execs)}; System Card ROM: {card['instructions']}; "
          f"base RAM: {len(base_ram)}; unmapped: {len(unmapped)}")
    for cl in ("logic", "hardware", "sound"):
        print(f"  {cl:9} {tot[cl, 'routines']:5} routines, {tot[cl, 'instructions']:6} instructions in them, "
              f"{tot[cl, 'executed']:6} of those executed")
    for a, why in unmapped[:40]:
        print(f"  unmapped {a >> 13:02X}:{a & 0x1FFF:04X}: {why}")
    return 1 if unmapped else 0


if __name__ == "__main__":
    sys.exit(main())
