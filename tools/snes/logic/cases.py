#!/usr/bin/env python3
"""cases.py -- reads the routine trace that tools/snes/measure's `trace` writes (cases.bin, paths.bin,
list.txt; the layout is measure.c's head). Nothing is compared here.

    python3 tools/snes/logic/cases.py RUN NAME      a summary of NAME's cases and paths in RUN's trace
"""
import os
import struct
import sys

REGS = ("a", "x", "y", "s", "p", "pc")


def _regs(b, at):
    a, x, y, s, p, pc = struct.unpack_from("<BBBBBH", b, at)
    return dict(zip(REGS, (a, x, y, s, p, pc))), at + 7


class Case:
    pass


def routines(run):
    """The traced routines, in list order: [(entry 'BB:AAAA', name)]."""
    out = []
    for ln in open(os.path.join(run, "list.txt")):
        ln = ln.split("#")[0].split()
        if len(ln) >= 2:
            out.append((ln[0], ln[1]))
    return out


def read(run, want=None):
    """Every kept case (or those of the routine indices in `want`), in file order."""
    b = open(os.path.join(run, "trace", "cases.bin"), "rb").read()
    assert b[:8] == b"RONDOTRC" and struct.unpack_from("<H", b, 8)[0] == 1
    at = 10
    out = []
    while at < len(b):
        c = Case()
        c.routine, c.frame, c.call, c.path, c.flags = struct.unpack_from("<HIIIB", b, at)
        at += 15
        c.entry, at = _regs(b, at)
        c.mpr = b[at:at + 8]
        at += 8
        c.exit, at = _regs(b, at)
        c.ram_in = b[at:at + 8192]
        at += 8192
        n, = struct.unpack_from("<H", b, at)
        at += 2
        out_ram = bytearray(c.ram_in)
        for _ in range(n):
            o, v = struct.unpack_from("<HB", b, at)
            out_ram[o] = v
            at += 3
        c.ram_out = bytes(out_ram)
        c.rd = b[at:at + 1024]
        c.wr = b[at + 1024:at + 2048]
        at += 2048
        n, = struct.unpack_from("<H", b, at)
        at += 2
        c.xreads = []
        for _ in range(n):
            c.xreads.append(struct.unpack_from("<IHBB", b, at))
            at += 8
        n, = struct.unpack_from("<H", b, at)
        at += 2
        c.xwrites = []
        for _ in range(n):
            c.xwrites.append(struct.unpack_from("<IB", b, at))
            at += 5
        n, = struct.unpack_from("<H", b, at)
        at += 2
        c.subs = []
        for _ in range(n):
            tgt, tphys = struct.unpack_from("<HI", b, at)
            at += 6
            rin, at = _regs(b, at)
            rout, at = _regs(b, at)
            seq, depth, kind, nw = struct.unpack_from("<IHBI", b, at)
            at += 11
            w = [struct.unpack_from("<IB", b, at + 5 * k) for k in range(nw)]
            at += 5 * nw
            c.subs.append({"target": tgt, "phys": tphys, "in": rin, "out": rout, "writes": w, "seq": seq, "depth": depth, "kind": kind})
        c.subs.sort(key=lambda sc: sc["seq"])
        if want is None or c.routine in want:
            out.append(c)
    return out


def paths(run):
    """{routine index: [(calls, kept, first frame, [phys...])]}"""
    b = open(os.path.join(run, "trace", "paths.bin"), "rb").read()
    assert b[:8] == b"RONDOPTH"
    n, = struct.unpack_from("<I", b, 10)
    at = 14
    out = {}
    for _ in range(n):
        r, np_ = struct.unpack_from("<HI", b, at)
        at += 6
        lst = []
        for _ in range(np_):
            h, calls, kept, ff, na = struct.unpack_from("<QIIII", b, at)
            at += 24
            lst.append((calls, kept, ff, list(struct.unpack_from(f"<{na}I", b, at))))
            at += 4 * na
        out[r] = lst
    return out


def all_calls(path):
    """measure's `trace all` file: every call, {"frame", "in", "out", "reads": [(phys, v)], "writes": [(phys, v)]}."""
    b = open(path, "rb").read()
    assert b[:8] == b"RONDOALL"
    at = 8
    while at < len(b):
        frame, = struct.unpack_from("<I", b, at)
        rin, at = _regs(b, at + 4)
        rout, at = _regs(b, at)
        n, = struct.unpack_from("<H", b, at)
        reads = [struct.unpack_from("<IB", b, at + 2 + 5 * i) for i in range(n)]
        at += 2 + 5 * n
        n, = struct.unpack_from("<H", b, at)
        writes = [struct.unpack_from("<IB", b, at + 2 + 5 * i) for i in range(n)]
        at += 2 + 5 * n
        yield {"frame": frame, "in": rin, "out": rout, "reads": reads, "writes": writes}


def bits(bitmap):
    """The base RAM offsets set in a 1,024-byte bitmap."""
    return [i for i in range(8192) if bitmap[i >> 3] >> (i & 7) & 1]


def main():
    run, name = sys.argv[1], sys.argv[2]
    rs = routines(run)
    idx = [i for i, r in enumerate(rs) if r[1] == name][0]
    cs = read(run, {idx})
    print(f"{name}: {len(cs)} cases, paths {sorted(set(c.path for c in cs))}")
    for c in cs[:6]:
        rd = [hex(0x2000 + o) for o in bits(c.rd)]
        wr = [hex(0x2000 + o) for o in bits(c.wr)]
        print(f" frame {c.frame} call {c.call} path {c.path} in {c.entry} out {c.exit} rd {rd} wr {wr} "
              f"xr {[(hex(x[0]), hex(x[1]), x[2]) for x in c.xreads][:8]} subs {[hex(s['target']) for s in c.subs]}")


if __name__ == "__main__":
    main()
