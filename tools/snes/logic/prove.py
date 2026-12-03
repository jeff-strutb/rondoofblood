#!/usr/bin/env python3
"""prove.py -- the per-routine proof: each converted routine run on the SA-1 from every recorded case of the
original, and its exit compared with the original's.

    python3 tools/snes/logic/prove.py [NAME...]       every converted routine, or those named

The cases are the original's (tools/snes/logic/trace.py cases: build/snes/logic/cases_run). The converted
routines are every snes/game/*.s routine headed `@original NAME BB:AAAA`. For each:

  1. The case's base RAM at entry is laid into the port's layout through snes/game/state.map (one table for
     the routines' author and for this check): each placed byte at its native address; every other byte of
     the compared memory (internal RAM $3000-$36FF, BW-RAM $6100-$7FFF) gets a filler that depends on its
     address alone. A word the routine's header names in `@proof pointer W LABEL` is translated when it
     holds one of the addresses the table itself holds (build/snes/logic/gen/pointers.json: a pointer the
     routines took from the table), as LABEL's address in the cartridge plus the offset; any other value as it is.
  2. Every base RAM byte the original wrote in the case (outside its stack page) must be placed by the map,
     unless only a pending call wrote it; a case where one is not fails. (What the native code reads is named
     in it, and the assembler holds every name to the map's include.)
  3. Calls: the case's JSRs are walked in the order made. One to a converted routine runs it for real (the
     proof cartridge holds them all; a routine is proved after its callees, bottom-up); one to a pending
     routine (snes/game/pending.inc) is a stub that replays what the original's call did in this case: its
     writes to base RAM, mapped (a write outside base RAM is the hardware's part, listed, not replayed),
     and its registers at return; what it called itself is part of it. A call a converted routine's header
     names in `@proof replaces` (the hardware part a fresh native routine does not do: the VDC read the terrain
     read replaces) is not made and not replayed, and fails the case if it wrote any byte that is state. A
     JSR to anything else fails the case.
     The port's terrain copies (TerrainMap and TerrainList, snes/game/terrain.s, made by terraindata.py) are
     laid in BW-RAM before the first case; nothing writes them.
  4. The routine runs on bsnes (snesbox `exchange`) in the proof cartridge (snes/test/proof.s,
     tools/snes/build.py --proof) with the case's A, X, Y and flags (8-bit registers, as the converted
     routines' convention).
  5. Compared: every byte of the compared memory with the original's exit laid out the same way (the bytes
     the original changed and the bytes it left; a native byte the map does not place must keep its
     filler); A, X, Y and the N, V, D, Z and C flags, unless the routine's header frees one with its reason
     (`@proof free` always, `@proof free-dropped` when the original dropped its caller's frame, or ended through
     a call that dropped its own: the A there is a return address's high byte, an address of the original's
     code); whether it
     returned to its caller or dropped its caller's frame too, as the original; the stack pointer back as
     it was; M and X set at exit; no stub called out of turn.

Path coverage: the instruction addresses the kept cases ran inside the routine's own bytes (its filed
instructions, from asm/rondo), against all of them; those never run are listed, not proved.

What this shows: for every recorded case, the converted routine leaves the same state and the same compared
registers as the original. What it does not show: anything about a case not recorded (other paths, other
values), or about the instructions listed as never run.

Writes build/snes/logic/proof/report.txt and prints it. Exit 1 if any case of any routine fails.
"""
import csv
import json
import os
import re
import struct
import subprocess
import sys
import time

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cases as tr  # noqa: E402
import scope  # noqa: E402
import statemap  # noqa: E402

RUN = os.path.join(TOP, "build", "snes", "logic", "cases_run")
GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
WORK = os.path.join(TOP, "build", "snes", "logic", "proof")
IRAM_LO, IRAM_HI = 0x3000, 0x3700           # compared internal RAM (native addresses)
BW_LO, BW_HI = 0x6100, 0x8000               # compared BW-RAM window
MAIL = 0x80                                 # the mailbox, as a BW-RAM offset ($6080)
QUEUE = 0x2000                              # the stub queue, as a BW-RAM offset
STACK_TOP = 0x37FF
FLAGS = 0xCB                                # N V D Z C
STACK_PAGE = range(0x100, 0x200)


def filler(a):
    return (a * 2654435761 >> 13) & 0xFF


replaced = set()                    # hardware calls a native routine does not make (`@proof replaces`)


def converted():
    """{name: {"run": (bank, addr), "file", "free": set, "free_dropped": set, "pointers": [(word, label)]}}"""
    out = {}
    for path in sorted(os.listdir(os.path.join(TOP, "snes", "game"))):
        if not path.endswith(".s"):
            continue
        cur = None
        for ln in open(os.path.join(TOP, "snes", "game", path)):
            m = re.match(r";\s*@original\s+(\w+)\s+([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})", ln)
            if m:
                cur = {"run": (int(m.group(2), 16), int(m.group(3), 16)), "file": path, "free": set(),
                       "free_dropped": set(), "pointers": []}
                out[m.group(1)] = cur
                continue
            m = re.match(r";\s*@proof\s+(pointer|pointer-part|free|free-dropped|replaces)\s+(.*)", ln)
            if m and cur is not None:
                words = m.group(2).split(":")[0].split()
                if m.group(1) == "replaces":
                    replaced.update(words)
                elif m.group(1) in ("pointer", "pointer-part"):
                    cur["pointers"].append((words[0], words[1], m.group(1) == "pointer-part"))
                elif m.group(1) == "free":
                    cur["free"].update(words)
                else:
                    cur["free_dropped"].update(words)
    return out


def pending():
    """The pending names of pending.inc and every pending.d/*.inc (statemap.pending)."""
    return statemap.pending()


def labels():
    out = {}
    for ln in open(os.path.join(TOP, "build", "snes", "proof", "proof.labels")):
        p = ln.split()
        if len(p) == 3 and p[0] == "al":
            out[p[2].lstrip(".")] = int(p[1], 16) & 0xFFFF
    return out


def regs_p(p):
    return (p & FLAGS) | 0x34                # M, X and I set


def main():
    # every NAME+n the converted code writes must lie inside NAME's bytes in the map: the assembler takes any
    # offset, so a reach past a name's end is caught here, before anything runs
    sizes = {ln[0]: ln[5] for ln in statemap.Map().lines}
    reach = []
    for path in sorted(os.listdir(os.path.join(TOP, "snes", "game"))):
        if path.endswith(".s"):
            for n, ln in enumerate(open(os.path.join(TOP, "snes", "game", path)), 1):
                code = ln.split(";")[0]
                for m in re.finditer(r"([A-Za-z_]\w*)\s*\+\s*(\$[0-9A-Fa-f]+|\d+)", code):
                    if m.group(1) in sizes:
                        k = int(m.group(2)[1:], 16) if m.group(2).startswith("$") else int(m.group(2))
                        if k >= sizes[m.group(1)]:
                            reach.append(f"{path}:{n}: {m.group(1)}+{k} is past its {sizes[m.group(1)]} bytes")
    if reach:
        sys.exit("prove: " + "\n".join(reach))
    conv = converted()
    want = sys.argv[1:] or sorted(conv)
    for n in want:
        if n not in conv:
            sys.exit(f"prove: {n} is not a converted routine")
    names = sorted(conv)
    os.makedirs(GEN, exist_ok=True)
    with open(os.path.join(GEN, "proof_routines.inc"), "w") as f:
        f.write("; Made by tools/snes/logic/prove.py: every converted routine, in its order. Do not edit.\n")
        f.write("".join(f".import {n}\n" for n in names))
        f.write("ProofRoutines:\n" + "".join(f"    .addr {n}\n" for n in names))
    for tool in (["tools/snes/logic/statemap.py"], ["tools/snes/logic/gamedata.py"], ["tools/snes/logic/batch1data.py"], ["tools/snes/logic/terraindata.py"],
                 ["tools/snes/build.py", "--proof"]):
        r = subprocess.run([sys.executable, os.path.join(TOP, tool[0])] + tool[1:], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"prove: {' '.join(tool)} failed\n{r.stdout}{r.stderr}")
    lab = labels()
    smap = statemap.Map()
    ptr_ranges = {p["label"]: (p["orig_lo"], p["orig_hi"]) for p in json.load(open(os.path.join(GEN, "pointers.json")))}
    ptr_values = {p["label"]: set(p["values"]) for p in json.load(open(os.path.join(GEN, "pointers.json")))}
    pend, alias = pending()
    by_addr = {}
    with open(os.path.join(TOP, "build", "snes", "logic", "scope.csv")) as f:
        for row in csv.DictReader(f):            # what Stage 0 runs at each address, its overlay resolved (scope.py)
            b, a = row["run"].split(":")
            by_addr[(int(b, 16), int(a, 16))] = row["routine"].replace("@copy", "")
    rts = scope.routines()
    for r in rts:                               # then anything filed (other stages' overlays share addresses)
        by_addr.setdefault((r["bank"], r["run"]), r["name"])
    listed = tr.routines(RUN)
    paths = tr.paths(RUN)

    jobs = []                                   # (routine, case, expected native images, notes)
    report = []
    inside = []                                 # converted routines whose entry never ran: only run into
    for name in want:
        info = conv[name]
        idx = [i for i, (e, n) in enumerate(listed) if e == f"{info['run'][0]:02X}:{info['run'][1]:04X}"]
        if not idx:
            inside.append(name)
            continue
        cs = tr.read(RUN, {idx[0]})
        jobs.append((name, idx[0], cs))

    def statemap_name(o):
        return [n for n, a in statemap.ram_names().items() if a - 0x2000 == o][0]

    def native_word(word):
        o = statemap.ram_names()[word] - 0x2000
        a = smap.native[o]
        if smap.native.get(o + 1) != a + 1:
            sys.exit(f"prove: the pointer {word} is not a native word")
        return o, a

    records, meta = [], []
    for name, ridx, cs in jobs:
        info = conv[name]
        ptrs = []
        for word, label, part in info["pointers"] + [(statemap_name(o), lb, False) for o, lb in smap.pointers]:
            o, a = native_word(word)
            lo, hi = ptr_ranges[label]
            if (o, a, lo, hi, lab[label], label, part) not in ptrs:
                ptrs.append((o, a, lo, hi, lab[label], label, part))
        for c in cs:
            fail = []
            # every byte the call wrote must be placed by the map, unless only a pending call wrote it (its writes
            # are replayed through the map, and one not placed fails there); what is read is the native code's own
            # names, which the assembler holds to the map
            stub_written = set()
            if c.flags & 1:
                fail.append("the original's call ended abnormally")

            def image(ram):
                im = {a: filler(a) for a in list(range(IRAM_LO, IRAM_HI)) + list(range(BW_LO, BW_HI))}
                for o, a in smap.native.items():
                    im[a] = ram[o]
                whole = set()
                for o, a, lo, hi, base, label, part in ptrs:
                    v = ram[o] | ram[o + 1] << 8
                    if v in ptr_values[label]:     # a value the table holds: a pointer the routines gave it
                        v = base + v - lo
                        im[a], im[a + 1] = v & 0xFF, v >> 8
                        whole.add(o)
                for o, a, lo, hi, base, label, part in ptrs:
                    if part and o not in whole:    # `@proof pointer-part`: a pointer of which a call left one byte
                        for w in ptr_values[label]:
                            n = base + w - lo
                            if ram[o] == w & 0xFF:
                                im[a] = n & 0xFF
                            if ram[o + 1] == w >> 8:
                                im[a + 1] = n >> 8
                return im
            entry, expect = image(c.ram_in), image(c.ram_out)
            # the stubs, in the order the calls were made; a pending call's own calls are part of it
            queue, skip_depth, hw = bytearray(), None, 0
            for sc in c.subs:
                if skip_depth is not None:
                    if sc["depth"] > skip_depth:
                        continue
                    skip_depth = None
                bank = sc["phys"] >> 13               # the bank the call went to (a call may map banks before it)
                tname = by_addr.get((bank, sc["target"]))
                tname = alias.get(tname, tname)
                if tname in replaced:
                    skip_depth = sc["depth"]    # the hardware's part, written fresh: not made, nothing replayed
                    for phys, v in sc["writes"]:
                        stub_written.add(phys & 0x1FFF) if phys >> 13 == 0xF8 else None
                        if phys >> 13 == 0xF8 and (phys & 0x1FFF) not in smap.none and (phys & 0x1FFF) not in STACK_PAGE:
                            fail.append(f"{tname} (replaced) writes ${0x2000 + (phys & 0x1FFF):04X}, which is state")
                    continue
                if tname in conv:
                    continue
                if sc["kind"] == 1 and tname not in pend:
                    continue                    # a JMP inside the routine, or on into converted code
                if tname in pend:
                    skip_depth = sc["depth"]
                    ws = []
                    for phys, v in sc["writes"]:
                        if phys >> 13 != 0xF8:
                            hw += 1
                            continue
                        o = phys & 0x1FFF
                        stub_written.add(o)
                        if o in STACK_PAGE or (o in smap.none and o not in smap.native):   # a byte the map also places is state
                            continue
                        if o not in smap.native:
                            fail.append(f"{tname} writes ${0x2000 + o:04X}, which the map does not place")
                            continue
                        ws.append((o, v))
                    last = {o: i for i, (o, v) in enumerate(ws)}
                    for o, a, lo, hi, base, label, part in ptrs:     # a pointer word the call left whole, with a value the
                        if o in last and o + 1 in last:              # table holds, is replayed as its native address, as the
                            v = ws[last[o]][1] | ws[last[o + 1]][1] << 8     # expected state holds it
                            if v in ptr_values[label]:
                                v = base + v - lo
                                ws[last[o]], ws[last[o + 1]] = (o, v & 0xFF), (o + 1, v >> 8)
                    ws = [(smap.native[o], v) for o, v in ws]
                    if sc["out"]["pc"] != (sc["in"]["pc"] if False else sc["out"]["pc"]):
                        pass
                    queue += bytes([pend.index(tname) + 1]) + struct.pack("<H", len(ws))
                    for a, v in ws:
                        queue += struct.pack("<HB", a, v)
                    queue += bytes([sc["out"]["a"], sc["out"]["x"], sc["out"]["y"], regs_p(sc["out"]["p"])])
                    continue
                fail.append(f"calls {tname or f'{bank:02X}:{sc['target']:04X}'}, neither converted nor pending")
            queue += b"\x00"
            written = [o for o in tr.bits(c.wr) if o not in STACK_PAGE and o not in stub_written and o not in smap.none]
            missing = sorted({o for o in written if o not in smap.native})
            if missing:
                fail.append("writes state the map does not place: " + " ".join(f"${0x2000 + o:04X}" for o in missing[:8]))
            ret = c.ram_in[0x100 + ((c.entry["s"] + 1) & 0xFF)] | c.ram_in[0x100 + ((c.entry["s"] + 2) & 0xFF)] << 8
            dropped = c.exit["pc"] != (ret + 1) & 0xFFFF
            # a JSR the routine made at its own level that came back with the stack two higher dropped the
            # routine's own return address: the routine has ended through it (RichterAnimationWait)
            dropped_inside = any(sc["depth"] == 1 and sc["kind"] == 0 and (sc["out"]["s"] - sc["in"]["s"]) & 0xFF == 2
                                 for sc in c.subs)
            iram = bytes(entry[a] for a in range(IRAM_LO, IRAM_HI))
            bw = bytes(entry[a] for a in range(BW_LO, BW_HI))
            mail = bytearray(16)
            mail[0] = 1
            mail[6], mail[7] = names.index(name) & 0xFF, names.index(name) >> 8     # a word: more than 255 routines
            mail[2], mail[3], mail[4], mail[5] = c.entry["a"], c.entry["x"], c.entry["y"], regs_p(c.entry["p"])
            blocks = [(2, 0, iram), (1, BW_LO - 0x6000, bw), (1, QUEUE, bytes(queue)), (1, MAIL, bytes(mail))]
            if not records:                     # the port's terrain copies (snes/game/terrain.s), laid once
                blocks += [(1, 0x10000, open(os.path.join(GEN, "terrain_map.bin"), "rb").read()),
                           (1, 0x12000, open(os.path.join(GEN, "terrain_list.bin"), "rb").read())]
            rec = struct.pack("<H", len(blocks))
            for mem, off, data in blocks:
                rec += struct.pack("<BIH", mem, off, len(data)) + data
            rec += struct.pack("<BIB", 1, MAIL, 3)
            rec += struct.pack("<BIH", 2, 0, IRAM_HI - IRAM_LO) + struct.pack("<BIH", 1, BW_LO - 0x6000, BW_HI - BW_LO)
            rec += struct.pack("<BIH", 1, MAIL, 0x20)
            records.append(rec)
            meta.append((name, c, expect, dropped, dropped_inside, fail, hw))

    os.makedirs(WORK, exist_ok=True)
    inp, outp = os.path.join(WORK, "cases.in"), os.path.join(WORK, "cases.out")
    with open(inp, "wb") as f:
        f.write(b"RONDOXCH" + b"".join(records))
    script = os.path.join(WORK, "script.txt")
    with open(script, "w") as f:
        f.write(f"wait 2\nexchange {os.path.relpath(inp, TOP)} {os.path.relpath(outp, TOP)} 4\n")
    for stale in os.listdir(WORK):              # the core keeps BW-RAM as a save file in its out directory and
        if stale.endswith(".srm"):              # loads it at the next start: each run starts from power on
            os.remove(os.path.join(WORK, stale))
    t = time.time()
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                        "--rom", os.path.join(TOP, "build", "snes", "proof.sfc"), "--script", script, "--out", WORK],
                       capture_output=True, text=True, cwd=TOP, timeout=1800)
    if r.returncode:
        sys.exit(f"prove: snesbox failed\n{r.stdout}{r.stderr}")
    run_s = time.time() - t
    out = open(outp, "rb").read()
    size = 4 + (IRAM_HI - IRAM_LO) + (BW_HI - BW_LO) + 0x20
    results = {}
    for k, (name, c, expect, dropped, dropped_inside, fail, hw) in enumerate(meta):
        blob = out[k * size:(k + 1) * size]
        iram = blob[4:4 + IRAM_HI - IRAM_LO]
        bw = blob[4 + IRAM_HI - IRAM_LO:4 + IRAM_HI - IRAM_LO + BW_HI - BW_LO]
        mail = blob[-0x20:]
        got = {}
        for i, v in enumerate(iram):
            got[IRAM_LO + i] = v
        for i, v in enumerate(bw):
            got[BW_LO + i] = v
        diffs = [a for a in expect if got[a] != expect[a]]
        for a in diffs[:6]:
            o = smap.original.get(a)
            fail.append(f"${a:04X} ({f'base RAM ${0x2000 + o:04X}' if o is not None else 'not placed'}) is "
                        f"${got[a]:02X}, the original's ${expect[a]:02X}")
        if len(diffs) > 6:
            fail.append(f"... {len(diffs)} bytes differ in all")
        out_a, out_x, out_y, out_p, returned = mail[8], mail[9], mail[10], mail[11], mail[12]
        out_s = mail[14] | mail[15] << 8
        if mail[0x12]:
            fail.append("a stub was called out of turn")
        if out_p & 0x30 != 0x30:
            fail.append(f"exits with P ${out_p:02X}: M or X clear")
        if bool(returned) == dropped:
            fail.append("dropped its caller's frame" if dropped is False else "returned where the original dropped its caller's frame")
        if out_s != STACK_TOP:
            fail.append(f"the stack is ${out_s:04X} after it, not ${STACK_TOP:04X}")
        info = conv[name]
        free = set(info["free"]) | (info["free_dropped"] if dropped or dropped_inside else set())
        for reg, mine, theirs in (("A", out_a, c.exit["a"]), ("X", out_x, c.exit["x"]), ("Y", out_y, c.exit["y"])):
            if reg not in free and mine != theirs:
                fail.append(f"{reg} ${mine:02X}, the original's ${theirs:02X}")
        mask = FLAGS
        for flag, bit in (("N", 0x80), ("V", 0x40), ("D", 0x08), ("Z", 0x02), ("C", 0x01)):
            if flag in free:
                mask &= ~bit
        if (out_p ^ c.exit["p"]) & mask:
            fail.append(f"flags ${out_p & FLAGS:02X}, the original's ${c.exit['p'] & FLAGS:02X} (compared ${mask:02X})")
        res = results.setdefault(name, {"cases": 0, "failed": 0, "first": None, "hw": 0, "paths": set()})
        res["cases"] += 1
        res["hw"] += hw
        res["paths"].add(c.path)
        if fail:
            res["failed"] += 1
            if res["first"] is None:
                res["first"] = f"frame {c.frame} call {c.call}: " + "; ".join(fail)

    lines = [f"prove: {len(meta)} cases run on bsnes in {run_s:.1f} s"]
    total_bad = 0
    for name in want:
        info = conv[name]
        res = results.get(name)
        if name in inside:
            continue
        if not res:
            lines.append(f"{name:28} NO CASES")
            total_bad += 1
            continue
        bank, run = info["run"]
        r = [x for x in rts if x["name"] == name and x["run"] == run] or [x for x in rts if x["run"] == run and x["bank"] == bank]
        own = {(bank << 13) | ((run + off) & 0x1FFF) for off, *_ in r[0]["inst"]} if r else set()
        idx = [i for i, (e, n) in enumerate(listed) if e == f"{bank:02X}:{run:04X}"][0]
        ran = set()
        all_paths = paths.get(idx, [])
        for p in all_paths:
            if p[1]:
                ran.update(a for a in p[3] if a in own)
        never = sorted(own - ran)
        unkept = sum(1 for p in all_paths if not p[1])
        ok = res["failed"] == 0
        total_bad += not ok
        lines.append(f"{name:28} {'PASS' if ok else 'FAIL'} {res['cases']:4} cases, {res['cases'] - res['failed']:4} equal; "
                     f"paths {len(res['paths'])} kept of {len(all_paths)}; instructions run {len(own & ran)}/{len(own)}"
                     + (f"; never run: {' '.join(f'${run + ((a & 0x1FFF) - (run & 0x1FFF)):04X}' for a in never)}" if never else "")
                     + (f"; {res['hw']} hardware writes in stubs not replayed" if res["hw"] else "")
                     + (f"; {unkept} paths not kept (the cap)" if unkept else ""))
        if not ok:
            lines.append(f"    first failure: {res['first']}")
    for name, why, _ in report:
        lines.append(f"{name:28} {why}")
        total_bad += 1
    for name in inside:
        # never entered at its entry in the window: the instructions of it that ran, ran inside other routines'
        # calls (a routine that runs on into it, or branches into it), and were compared there
        bank, run = conv[name]["run"]
        r = [x for x in rts if x["name"] == name and x["run"] == run]
        own = {(bank << 13) | ((run + off) & 0x1FFF) for off, *_ in r[0]["inst"]} if r else set()
        ran, where = set(), set()
        for i, lst in paths.items():
            for p in lst:
                if p[1] and own & set(p[3]):
                    ran.update(own & set(p[3]))
                    where.add(listed[i][1])
        never = sorted(own - ran)
        lines.append(f"{name:28} not entered in the window; {len(ran)}/{len(own)} of its instructions ran inside the cases of "
                     f"{', '.join(sorted(where)) or 'none'}" + (f"; never run: {' '.join(f'${run + ((a & 0x1FFF) - (run & 0x1FFF)):04X}' for a in never)}" if never else ""))
    text = "\n".join(lines) + "\n"
    with open(os.path.join(WORK, "report.txt"), "w") as f:
        f.write(text)
    print(text, end="")
    return 1 if total_bad else 0


if __name__ == "__main__":
    sys.exit(main())
