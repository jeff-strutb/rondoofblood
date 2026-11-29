#!/usr/bin/env python3
"""inventory.py -- what the SNES port has to carry for one memory of the game, from the static code map.

For a memory codemap.py builds (default stage00-R: the boot's scenes $04 and $06, Richter's scene $00 and
stage 0's scenes $10 and $12), every instruction the map reaches, with the MPRs it is reached under. From that:

  - the filed routines (asm/rondo, by @routine) that hold the reached code: what the translator must take;
  - every absolute or zero-page operand classed by the logical region it names (zero page, stack, work RAM,
    kernel, overlay windows MPR4-6, card, I/O) and, for the windows, whether the bank mapped there is known;
  - the TAM sites and the banks they map;
  - the HuC6280-only instructions used.

Nothing is run. The MPRs come from codemap's own follower (Map.body), which this tool asks to note the state
at every instruction it walks (a copy of the method with one line added; codemap.py itself is not changed).

    python3 tools/snes/inventory.py [MEMORY]      writes build/snes/inventory/MEMORY.json and prints a summary
"""
import collections
import inspect
import json
import os
import sys
import textwrap
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import codemap  # noqa: E402
import asmbuild  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "inventory")


def patch_body():
    """Map.body, with the state of every instruction it walks noted in self.at[(disc, run)]: a set of MPR tuples."""
    src = textwrap.dedent(inspect.getsource(codemap.Map.body))
    anchor = "        seen[k] = st\n"
    assert src.count(anchor) == 1, "codemap.Map.body changed: the note's anchor is gone"
    src = src.replace(anchor, anchor + "        self.at.setdefault((d, pc), set()).add(st.mpr)\n")
    ns = {}
    exec(compile(src, codemap.__file__, "exec"), codemap.__dict__, ns)
    codemap.Map.body = ns["body"]
    orig = codemap.Map.__init__

    def init(self, *a, **k):
        orig(self, *a, **k)
        self.at = {}
    codemap.Map.__init__ = init


STORES = {"sta", "stx", "sty", "stz", "inc", "dec", "asl", "lsr", "rol", "ror", "tsb", "trb"} | {
    "rmb%d" % i for i in range(8)} | {"smb%d" % i for i in range(8)}


def region(addr):
    if addr < 0x2000:
        return "io"
    if addr < 0x2100:
        return "zp"
    if addr < 0x2200:
        return "stack"
    if addr < 0x4000:
        return "wram"
    if addr < 0x8000:
        return "kernel"
    if addr < 0xE000:
        return "win%d" % (addr >> 13)
    return "card"


def main():
    key = sys.argv[1] if len(sys.argv) > 1 else "stage00-R"
    patch_body()
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    mem = dict(mems.all())[key]
    kmpr = mems.kernel_mpr
    m = codemap.scene_map(disc, mem, key, kmpr, None)
    consts = {a: next(iter(v)) for a, v in m.gstores.items() if len(v) == 1 and None not in v}
    m = codemap.scene_map(disc, mem, key, kmpr, consts, m.table_limits())
    kept = m.kept()
    m.kentries = {(k[0], k[1]) for k in m.keep}                                     # {disc offset: {run}}
    keys = {(d, pc) for d, pcs in kept.items() for pc in pcs}

    blocks = asmbuild.filed_pieces(disc.buf)
    spans = sorted((b["disc"], b["disc"] + b["end"], b) for b in blocks)
    import bisect
    starts = [s[0] for s in spans]

    def owner(d):
        i = bisect.bisect_right(starts, d) - 1
        if i >= 0 and spans[i][0] <= d < spans[i][1]:
            return spans[i][2]
        return None

    routines = {}
    unfiled = 0
    ops = collections.Counter()
    reg = collections.Counter()
    win = collections.Counter()
    tams = []
    io = collections.Counter()
    stores = collections.Counter()
    absz = collections.Counter()
    ind = collections.Counter()
    for d, pc in sorted(keys):
        n, name, mode, operands, target = disc.decode(d, pc)
        b = owner(d)
        if b is None:
            unfiled += n
        else:
            r = routines.setdefault(b["name"], {"place": "%04X:%03X" % (b["disc"] // 2048, b["disc"] % 2048),
                                                "run": "%04X" % b["run"], "bytes": b["end"], "mprs": set()})
            r["mprs"] |= {tuple(x) for x in m.at.get((d, pc), ())}
        ops[name] += 1
        if mode in ("abs", "abx", "aby", "zp", "zpx", "zpy", "izp", "izx", "izy", "tzp", "tzx", "tab", "tax"):
            a = operands[0]
            if mode in ("zp", "zpx", "zpy", "izp", "izx", "izy", "tzp", "tzx"):
                a = 0x2000 | (a & 0xFF) if mode not in ("tzp", "tzx") else 0x2000 | (operands[1] & 0xFF)
            elif mode in ("tab", "tax"):
                a = operands[1]
            if name in ("jsr", "jmp"):
                continue
            rg = region(a)
            reg[rg] += 1
            if rg in ("zp", "stack") and mode in ("abs", "abx", "aby", "tab", "tax"):
                absz["%s %s $%04X" % (name, mode, a)] += 1
            if rg == "io":
                io["%s $%04X" % (name, a)] += 1
            if name in STORES and rg in ("kernel", "win4", "win5", "win6"):
                banks = sorted({mp[a >> 13] for mp in m.at.get((d, pc), ())}, key=lambda v: -1 if v is None else v)
                stores["%s %s" % (rg, " ".join("--" if v is None else "%02X" % v for v in banks))] += 1
            if mode in ("izy", "izp", "izx"):
                ind["%s %s" % ("store" if name in STORES else "read", mode)] += 1
            if rg.startswith("win"):
                w = a >> 13
                banks = {mp[w] for mp in m.at.get((d, pc), ())}
                win[(rg, "known" if None not in banks and banks else "unknown")] += 1
        if name in ("tam", "tma"):
            mp = m.at.get((d, pc), set())
            tams.append({"at": "%04X:%03X" % (d // 2048, d % 2048), "run": "%04X" % pc, "op": name,
                         "mask": operands[0], "routine": b["name"] if b else None,
                         "a": None})
    os.makedirs(OUT, exist_ok=True)
    res = {"memory": key, "instructions": len(keys), "unfiled_bytes": unfiled,
           "routines": {k: dict(v, mprs=sorted(["".join("--" if x is None else "%02X" % x for x in t)
                                                for t in v["mprs"]])) for k, v in routines.items()},
           "ops": dict(ops), "regions": dict(reg),
           "windows": {"%s %s" % k: v for k, v in win.items()}, "io": dict(io), "tam": tams,
           "fixed_stores": dict(stores), "indirect": dict(ind), "abs_zp": dict(absz),
           "consumed": sorted("%04X:%03X %04X" % (k[0] // 2048, k[0] % 2048, k[1]) for k in m.consumed if k in m.keep),
           "inline": sorted("%04X:%03X %04X" % (k[0] // 2048, k[0] % 2048, k[1]) for k in m.inline if k in m.keep),
           "entries_by_how": dict(collections.Counter(h for (d, pc), h in m.entries.items() if (d, pc) in m.kentries))}
    with open(os.path.join(OUT, key + ".json"), "w") as f:
        json.dump(res, f, indent=1, sort_keys=True)
    print(f"{key}: {len(keys)} instructions, {len(routines)} filed routines "
          f"({sum(r['bytes'] for r in routines.values()):,} B), {unfiled} B reached outside a filed routine")
    print("operand regions:", dict(reg))
    print("window accesses:", res["windows"])
    print("TAM/TMA sites:", len(tams), collections.Counter((t["op"], t["mask"]) for t in tams))
    hu = [o for o in ops if o in ("tii", "tdd", "tin", "tia", "tai", "sax", "say", "sxy", "cla", "clx", "cly",
                                  "set", "csl", "csh", "st0", "st1", "st2", "tam", "tma") or o[:3] in (
                                      "bbr", "bbs", "rmb", "smb", "tst")]
    print("HuC6280-only:", {o: ops[o] for o in sorted(hu)})
    print("I/O operands:", dict(io))
    print("absolute stores into the kernel and the windows, by bank:", dict(stores))
    print("absolute operands naming the zero page or stack:", dict(absz))
    print("callees that pull their return address:", res["consumed"])
    print("callees with an inline table:", res["inline"])
    print("entries by how they are reached:", res["entries_by_how"])
    print("indirect accesses (zp),y (zp) (zp,x):", dict(ind))
    return 0


if __name__ == "__main__":
    sys.setrecursionlimit(200000)
    threading.stack_size(1 << 30)
    rc = []
    t = threading.Thread(target=lambda: rc.append(main()))
    t.start()
    t.join()
    sys.exit(rc[0] if rc else 1)
