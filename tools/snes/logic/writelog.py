#!/usr/bin/env python3
"""writelog.py -- which of the original's routines wrote each byte of base RAM, game frame by game frame, during
Stage 0's play: the trace facility's write log (tools/snes/measure, `trace writes`), read and named.

    python3 tools/snes/logic/writelog.py run FROM UNTIL        record core frames FROM + 1 to UNTIL
    python3 tools/snes/logic/writelog.py show FRAME ADDR...    who wrote those base RAM addresses ($hex) in the
                                                              game frame whose end is at FRAME (`frames` then)

`run` plays tools/snes/logic/trace_00.txt (the new game, then film_00's pad: tools/snes/scripts/pce/film_00.txt)
on the measuring harness with `trace writes FROM UNTIL`, into build/snes/logic/writes_run/ (trace/writes.bin;
the routine list is RichterReadPad alone, which `trace` needs to turn its hooks on). Each core frame of the run is
the same as film_00's: the pad is the same and the trace changes nothing the core does.

As a module:
  frames(path)        the log's game frames in order: [{"end": the frame end's `frames`, "writes": [(offset, value,
                      writer phys, writer logical, ((phys, logical), ...) the calls it was inside)]}]; the writes
                      before a frame end are that game frame's (the work its vertical blank ran, its pad read and
                      frame logic included, since the frame end before)
  Names()             .name(phys, logical): the filed routine (asm/rondo, `@routine`) the instruction at that
                      physical address belongs to, as scope.py maps executed code: the stage 0 memory replayed from
                      the disc (tools/snes/assets/disc.py) gives the disc offset, the filed routines (or the code
                      map's copies) the routine; "SystemCard:$XXXX" below bank $40; "BaseRAM:$XXXX" in bank $F8;
                      "interrupt" for an interrupt's entry; "?" with the reason when nothing maps
"""
import bisect
import csv
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import scope  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "logic", "writes_run")
SCRIPT = os.path.join(TOP, "tools", "snes", "logic", "trace_00.txt")
CUE = os.path.join(TOP, "references", "Akumajou Dracula X - Chi no Rondo (Japan)",
                   "Akumajou Dracula X - Chi no Rondo (Japan).cue")


def run(first, until, out=OUT):
    """The harness on trace_00.txt with the write log over core frames first + 1 to until."""
    os.makedirs(out, exist_ok=True)
    lst = os.path.join(out, "list.txt")
    with open(lst, "w") as f:
        f.write("6D:B611 RichterReadPad\n")
    body = open(SCRIPT).read()
    body = body.replace("trace list LIST", f"trace list {lst}\ntrace writes {first} {until}")
    body = body.replace("trace window 12812 17312", f"trace window {first} {until}")
    body = body.replace("random 3401 4600 8", f"random 3401 {until - 12786 + 2} 8")
    body = body.replace("../scripts/pce/", os.path.join(TOP, "tools", "snes", "scripts", "pce") + "/")
    script = os.path.join(out, "script.txt")
    with open(script, "w") as f:
        f.write(body)
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "measure"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "pce", "mednafen_pce_libretro.dylib"),
                        "--cue", CUE, "--system", os.path.join(TOP, "build", "rondo", "system"),
                        "--script", script, "--out", out, "--idle", "D2174-D2176", "--from", "99999999"],
                       capture_output=True, text=True, timeout=3600)
    if r.returncode:
        raise SystemExit("writelog: the harness failed\n" + r.stdout + r.stderr)
    return os.path.join(out, "trace", "writes.bin")


def frames(path):
    d = open(path, "rb").read()
    if d[:8] != b"RONDOWRT" or struct.unpack_from("<H", d, 8)[0] != 1:
        raise ValueError(f"{path} is not a write log of version 1")
    at, out, cur = 10, [], []
    while at < len(d):
        kind = d[at]
        if kind == 1:
            (fr,) = struct.unpack_from("<I", d, at + 1)
            out.append({"end": fr, "writes": cur})
            cur = []
            at += 5
        elif kind == 0:
            fr, off, v, phys, lg, n = struct.unpack_from("<IHBIHB", d, at + 1)
            at += 15
            chain = tuple(struct.unpack_from("<IH", d, at + 6 * i) for i in range(n))
            at += 6 * n
            cur.append((off, v, phys, lg, chain))
        else:
            raise ValueError(f"{path}: a record of kind {kind} at {at}")
    return out


class Names:
    def __init__(self):
        self.mem = scope.disc.Memory()
        self.mem.start()
        self.mem.stage(0, 0)
        self.rts = scope.routines()
        self.keys = [r["disc"] for r in self.rts]
        by_name = {r["name"]: r for r in self.rts}
        self.copies = []
        with open(os.path.join(TOP, "build", "rondo", "codemap", "todo.csv")) as f:
            for row in csv.DictReader(f):
                sec, off = row["place"].split(":")
                d = int(sec, 16) * scope.SECTOR + int(off, 16)
                if row["status"] == "copy" and row["name"] in by_name:
                    self.copies.append((d, d + int(row["bytes"]), int(row["run"], 16), by_name[row["name"]]))
        self.cache = {}

    def name(self, phys, logical):
        if phys == 0xFFFFFFFF:
            return "interrupt"
        key = (phys, logical)
        if key not in self.cache:
            self.cache[key] = self._name(phys, logical)
        return self.cache[key]

    def _name(self, phys, logical):
        bank, off = phys >> 13, phys & 0x1FFF
        if bank < 0x40:
            return f"SystemCard:${logical:04X}"
        if bank == 0xF8:
            return f"BaseRAM:${logical:04X}"
        if not 0x68 <= bank <= 0x87:
            return f"?bank ${bank:02X}"
        o = self.mem.origin[bank][off]
        if o is None:
            return f"?{bank:02X}:{logical:04X} not loaded from the disc by the replay"
        k = bisect.bisect_right(self.keys, o) - 1
        if k >= 0 and self.rts[k]["disc"] <= o < self.rts[k]["end"]:
            r = self.rts[k]
            return f"{r['name']} {r['bank']:02X}:{r['run']:04X}"
        hit = [c for c in self.copies if c[0] <= o < c[1]]
        if hit:
            d0, run0, r = hit[0][0], hit[0][2], hit[0][3]
            return f"{r['name']}@copy {bank:02X}:{run0:04X}"
        cands = scope.byte_copies(self.rts, self.keys, self.mem, {phys: (1, 1 << (logical >> 13))}, self.copies)
        if cands:
            d0, _, run0, r = cands[0]
            return f"{r['name']}@copy {bank:02X}:{run0:04X}"
        return f"?{bank:02X}:{logical:04X} in no filed routine"


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "run":
        p = run(int(sys.argv[2]), int(sys.argv[3]))
        fs = frames(p)
        print(f"writelog: {len(fs)} game frames, {sum(len(f['writes']) for f in fs)} writes; {os.path.relpath(p, TOP)}")
        return 0
    if len(sys.argv) >= 4 and sys.argv[1] == "show":
        fr = int(sys.argv[2])
        want = {int(a.lstrip("$"), 16) - 0x2000 for a in sys.argv[3:]}
        names = Names()
        for f in frames(os.path.join(OUT, "trace", "writes.bin")):
            if f["end"] != fr:
                continue
            for off, v, phys, lg, chain in f["writes"]:
                if off in want:
                    print(f"${0x2000 + off:04X} = ${v:02X} by {names.name(phys, lg)} inside "
                          + " < ".join(names.name(p, l) for p, l in reversed(chain)))
        return 0
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
