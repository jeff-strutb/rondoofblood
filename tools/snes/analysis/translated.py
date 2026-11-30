#!/usr/bin/env python3
"""translated.py -- every stage 0 routine the native cart still runs as translated code, from native.py's own model
(the routines codemap reaches in stage00-R, less the ones that go native: FORCE_NATIVE and those touching the PC
Engine's hardware), with what each reads and writes, its calls and callers, its copies and banks, its source
files, and its share of the SA-1's time from profile runs (profile.py's JSON).

    python3 tools/snes/analysis/translated.py [--profile P.json ...] [--out OUT.json]

Per routine:
  name, sector, entry (disc offset and run address), copies (the MPR states it is translated under), windows and
  banks it runs in, bytes (its instructions on the disc), instructions;
  reads/writes of game RAM (zero page and $2000-$3FFF, MPR1 = $F8): the addresses, named from ram.inc;
  hardware (MPR0 = $FF, or a bank of the card's I/O) -- none, if native.py's hardware test is complete;
  data reads from window banks ($4000-$DFFF: the overlays' tables), by bank;
  indirect accesses through zero-page pointers;
  calls (translated callees and native ones) and callers;
  asm file (asm/rondo) and C file (src/rondo in the decomp repository) that define it.
Then the porting sets: routines grouped by their asm file, files joined when their routines call each other in both
directions, so a set calls other sets only one way (through R_ names) and two sets never share a file.
"""
import collections
import glob
import json
import os
import re
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(TOP, "tools", "snes"))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
DECOMP = os.path.join(os.path.dirname(TOP), "rondoofblood", "src", "rondo")

WRITES = {"sta", "stx", "sty", "stz", "inc", "dec", "asl", "lsr", "rol", "ror", "tsb", "trb",
          "smb0", "smb1", "smb2", "smb3", "smb4", "smb5", "smb6", "smb7",
          "rmb0", "rmb1", "rmb2", "rmb3", "rmb4", "rmb5", "rmb6", "rmb7"}
RMW = {"inc", "dec", "asl", "lsr", "rol", "ror", "tsb", "trb"} | {"smb%d" % i for i in range(8)} | \
    {"rmb%d" % i for i in range(8)}
NOMEM = {"jmp", "jsr", "bsr", "bra"}


def ram_names():
    names = {}
    for ln in open(os.path.join(TOP, "asm", "rondo", "include", "ram.inc")):
        m = re.match(r"(\w+) = \$([0-9A-F]{2,4})\b", ln)
        if m:
            a = int(m.group(2), 16)
            if a < 0x100:
                a |= 0x2000
            names.setdefault(a, m.group(1))
    return names


def nm(names, a):
    if a in names:
        return names[a]
    for b in sorted((x for x in names if x <= a), reverse=True)[:1]:
        if names[b].startswith("OBJ_") and a - b < 0x58:
            return "%s+%d" % (names[b], a - b)
    return "$%04X" % a


def files_of():
    """{routine name: asm file} from the filed assembly, {name: C file} from the decompilation's C."""
    asm, c = {}, {}
    for p in glob.glob(os.path.join(TOP, "asm", "rondo", "**", "*.s"), recursive=True):
        for ln in open(p, encoding="ascii", errors="replace"):
            m = re.match(r"([A-Za-z_]\w*):\s*$", ln)
            if m:
                asm.setdefault(m.group(1), os.path.relpath(p, TOP))
    if os.path.isdir(DECOMP):
        for p in glob.glob(os.path.join(DECOMP, "**", "*.c"), recursive=True):
            for ln in open(p, encoding="utf-8", errors="replace"):
                m = re.match(r"\s*\*\s*@routine \w{4}:\w{3} (\w+)", ln)
                if m:
                    c.setdefault(m.group(1), os.path.relpath(p, os.path.dirname(DECOMP)))
    return asm, c


def model():
    import native
    native.patch_codemap()
    disc, mems, m = native.build_map()
    g = native.Graph(disc, m)
    e = native.Emitter(disc, m, g, native.liveness(g))
    return native, disc, g, e


def inventory():
    native, disc, g, e = model()
    names = ram_names()
    asm_file, c_file = files_of()
    R = collections.defaultdict(lambda: {"offsets": set(), "copies": set(), "windows": collections.Counter(),
                                         "reads": collections.Counter(), "writes": collections.Counter(),
                                         "hardware": collections.Counter(), "data": collections.Counter(),
                                         "indirect": collections.Counter(), "calls": set(), "natives": set(),
                                         "callers": set(), "nodes": 0})
    for k in g.nodes:
        name, entry = e.own[k[0]]
        if name in e.hw:
            continue
        r = R[name]
        if k[0] in e.spliced:
            r["natives"].add(next(lab for d0, (d1, run1, lab) in e.splice_at.items() if d0 <= k[0] < d1))
            continue
        r["entry"] = entry
        r["nodes"] += 1
        r["offsets"].add(k[0])
        r["copies"].add(k[2])
        w = k[1] >> 13
        r["windows"]["MPR%d=%s" % (w, "%02X" % k[2][w] if k[2][w] is not None else "?")] += 1
        n, op, mode, ops, target = g.dec(k[0], k[1])
        if op in NOMEM or mode in ("imp", "acc", "imm", "rel"):
            pass
        elif mode in ("zp", "zpx", "zpy", "zrel"):
            a = 0x2000 | (ops[0] & 0xFF)
            if op in WRITES:
                r["writes"][a] += 1
            if op not in WRITES or op in RMW:
                r["reads"][a] += 1
        elif mode in ("zpi", "zpix", "zpiy", "ind", "inx", "iny", "izp", "izx", "izy"):
            r["indirect"]["(%s)" % nm(names, 0x2000 | (ops[0] & 0xFF))] += 1
        elif mode in ("abs", "abx", "aby", "iax") and ops:
            a = ops[0] & 0xFFFF
            bank = k[2][a >> 13]
            if bank == 0xF8 or (a >> 13) == 1 and bank is None:
                (r["writes"] if op in WRITES else r["reads"])[a] += 1
                if op in RMW:
                    r["reads"][a] += 1
            elif bank == 0xFF or (a >> 13) == 0:
                r["hardware"]["$%04X" % a] += 1
            else:
                r["data"]["%s:%04X" % ("%02X" % bank if bank is not None else "??", a)] += 1
        for c in g.calls.get(k, ()):
            if c[0] == "native":
                r["natives"].add(native.SAVE_RESTORE_NAME.get((c[1], c[2]), "native"))
                continue
            cn = e.own[c[0]][0]
            if cn in e.hw:
                r["natives"].add("Native_" + cn)
            elif cn != name:
                r["calls"].add(cn)
        for kind, s in g.succ.get(k, ()):
            if kind == "jump" and s[0] != "native":
                cn = e.own[s[0]][0]
                if cn != name:
                    (r["natives"].add("Native_" + cn) if cn in e.hw else r["calls"].add(cn))
    for name, r in R.items():
        for cn in r["calls"]:
            if cn in R:
                R[cn]["callers"].add(name)
    out = {}
    for name, r in R.items():
        size = sum(disc.decode(d, 0)[0] for d in r["offsets"])
        entry = r["entry"]
        out[name] = {
            "sector": "%04X" % (entry // 2048), "entry": "%04X:%03X" % (entry // 2048, entry % 2048),
            "bytes": size, "instructions": len(r["offsets"]), "copies": len(r["copies"]),
            "windows": dict(r["windows"]),
            "reads": sorted(nm(names, a) for a in r["reads"]), "writes": sorted(nm(names, a) for a in r["writes"]),
            "hardware": sorted(r["hardware"]), "data": sorted(r["data"]), "indirect": sorted(r["indirect"]),
            "calls": sorted(r["calls"]), "natives": sorted(r["natives"]), "callers": sorted(r["callers"]),
            "asm": asm_file.get(name, "(unfiled: sector %04X)" % (entry // 2048)), "c": c_file.get(name, ""),
        }
    return out


# The subsystems the porting sets follow: by the asm file's place in the decompilation. Unfiled stage overlay code
# (loose_SSSS_OOO) joins the subsystem most of its callers and callees are in.
SUBSYSTEMS = [
    ("A Richter (player states, terrain, his objects)",
     r"object/(richter_|player_|terrain|sensing|motion\.s|hitbox_position)"),
    ("B objects and enemies (loop, dispatch, hits, spawns, stage 0's kinds)",
     r"object/|system/stage_objects|system/stage_spawn"),
    ("C stage frame, camera, scroll, layers, raster",
     r"system/(stage_|layers|layer_columns|raster|map_draw|vram_update|tile_script|channels|video)"),
    ("D game modes, kernel, maths, menus", r"."),
]


def subsystem_of(path):
    for name, pat in SUBSYSTEMS:
        if re.search(pat, path):
            return name
    return SUBSYSTEMS[-1][0]


def porting_sets(inv):
    """Routines grouped by subsystem (asm file); unfiled overlay code by its neighbours; the calls between sets."""
    sub = {}
    for n, r in inv.items():
        if not r["asm"].startswith("(unfiled"):
            sub[n] = subsystem_of(r["asm"])
    for _ in range(8):                          # unfiled code: the subsystem most of its neighbours are in
        for n, r in inv.items():
            if n in sub and not r["asm"].startswith("(unfiled"):
                continue
            votes = collections.Counter(sub[c] for c in r["calls"] + r["callers"] if c in sub)
            if votes:
                sub[n] = votes.most_common(1)[0][0]
    for n in inv:
        sub.setdefault(n, SUBSYSTEMS[-1][0])
    sets = []
    for name, _ in SUBSYSTEMS:
        members = sorted(n for n in inv if sub[n] == name)
        out = collections.Counter(sub[c] for n in members for c in inv[n]["calls"] if c in inv and sub[c] != name)
        sets.append({"set": name, "routines": members, "bytes": sum(inv[n]["bytes"] for n in members),
                     "files": sorted({inv[n]["asm"] for n in members}),
                     "calls_out": dict(out)})
    return sets


def main():
    profiles = [sys.argv[i + 1] for i, a in enumerate(sys.argv) if a == "--profile"]
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else None
    res = {}

    def run():
        sys.setrecursionlimit(200000)
        res["inv"] = inventory()
    threading.stack_size(1 << 30)
    t = threading.Thread(target=run)
    t.start()
    t.join()
    inv = res["inv"]
    shares = collections.Counter()
    for p in profiles:
        pr = json.load(open(p))
        tot = sum(pr["units"].values())
        for u, c in pr["units"].items():
            shares[u] += c / tot / len(profiles)
    for n, r in inv.items():
        r["share"] = shares.get(n, 0.0)
    sets = porting_sets(inv)
    for s in sets:
        s["share"] = sum(inv[n]["share"] for n in s["routines"])
    sets.sort(key=lambda s: -s["share"])
    total = sum(r["bytes"] for r in inv.values())
    print("%d translated routines, %d bytes on the disc; %.1f%% of the SA-1's samples (profiles: %d)" % (
        len(inv), total, 100 * sum(r["share"] for r in inv.values()), len(profiles)))
    for s in sets:
        print("  %5.1f%%  %6d B  %3d routines in %2d files  %s;  calls into %s" % (
            100 * s["share"], s["bytes"], len(s["routines"]), len(s["files"]), s["set"],
            {k[:1]: v for k, v in s["calls_out"].items()}))
    top = sorted(inv.items(), key=lambda kv: -kv[1]["share"])[:25]
    print("the translated routines with the most samples:")
    for n, r in top:
        print("  %5.2f%%  %5d B  %-34s %s" % (100 * r["share"], r["bytes"], n, r["asm"]))
    hw = {n: r["hardware"] for n, r in inv.items() if r["hardware"]}
    print("routines with hardware accesses left:", len(hw), sorted(hw)[:10])
    if out:
        json.dump({"routines": inv, "sets": sets}, open(out, "w"), indent=1, sort_keys=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
