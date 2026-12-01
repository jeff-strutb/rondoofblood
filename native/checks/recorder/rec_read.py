#!/usr/bin/env python3
"""rec_read.py: reads a recording made by recorder.c (README.md has the format). For the state comparison (stage 3)
and for n-verify's checks. Standard library only; run it with `python3 -I`.

As a module:
    rec = Recording("DIR")
    rec.frames            number of frames
    rec.columns           the scalar columns of frames.csv, by name ("CPU/PC", "VDC/CR", ...)
    rec.scalar(n, "CPU/PC")             the value at the end of frame n (1-based), an int (or a hex string)
    for n, mem in rec.walk():           mem[name] is a bytearray with each region as it was at the end of frame n
                                        (the same objects every frame: copy what you keep)

As a program:
    rec_read.py DIR summary             frames, regions, scalar count, events per file
    rec_read.py DIR scalar N NAME       one scalar at frame N
    rec_read.py DIR region N NAME OFF LEN   bytes of a region at frame N, in hex
    rec_read.py DIR digest              SHA-256 over every frame's regions and scalars, for "the same twice"
"""
import csv
import hashlib
import os
import struct
import sys


class Recording:
    def __init__(self, d):
        self.dir = d
        self.regions = []                       # (index, name, size)
        with open(os.path.join(d, "regions.csv"), newline="") as f:
            for row in csv.DictReader(f):
                self.regions.append((int(row["index"]), row["name"], int(row["size"])))
        with open(os.path.join(d, "frames.csv"), newline="") as f:
            r = csv.reader(f)
            self.columns = next(r)
            self.rows = [row for row in r]
        self.frames = len(self.rows)
        self.col = {name: i for i, name in enumerate(self.columns)}
        self.meta = {}
        with open(os.path.join(d, "meta.txt")) as f:
            for line in f:
                if "=" in line:
                    k, v = line.rstrip("\n").split("=", 1)
                    self.meta[k] = v

    def scalar(self, n, name):
        v = self.rows[n - 1][self.col[name]]
        return int(v, 16) if v.startswith("0x") else int(v)

    def walk(self):
        """Yields (frame, {region name: bytearray}), replaying deltas.bin."""
        mem = {name: bytearray(size) for _, name, size in self.regions}
        with open(os.path.join(self.dir, "deltas.bin"), "rb") as f:
            if f.read(4) != b"RRD1":
                raise ValueError("deltas.bin: not an RRD1 file")
            nreg = struct.unpack("<I", f.read(4))[0]
            if nreg != len(self.regions):
                raise ValueError("deltas.bin and regions.csv disagree")
            for expect in range(1, self.frames + 1):
                n = struct.unpack("<I", f.read(4))[0]
                if n != expect:
                    raise ValueError("deltas.bin: frame %d where %d was due" % (n, expect))
                for _, name, _size in self.regions:
                    buf = mem[name]
                    while True:
                        off = struct.unpack("<I", f.read(4))[0]
                        if off == 0xFFFFFFFF:
                            break
                        ln = struct.unpack("<H", f.read(2))[0]
                        buf[off:off + ln] = f.read(ln)
                yield n, mem


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    rec = Recording(argv[1])
    what = argv[2]
    if what == "summary":
        print("frames", rec.frames)
        print("regions", len(rec.regions))
        for i, name, size in rec.regions:
            print("  ", i, name, size)
        print("scalars", len(rec.columns) - 9)
        for fn in ("psg.csv", "calls.csv", "video_writes.csv"):
            p = os.path.join(argv[1], fn)
            if os.path.exists(p):
                with open(p) as f:
                    print(fn, sum(1 for _ in f) - 1, "records")
        for k, v in rec.meta.items():
            print(k + "=" + v)
    elif what == "scalar":
        print(rec.scalar(int(argv[3]), argv[4]))
    elif what == "region":
        n, name, off, ln = int(argv[3]), argv[4], int(argv[5], 0), int(argv[6], 0)
        for m, mem in rec.walk():
            if m == n:
                print(mem[name][off:off + ln].hex())
                break
    elif what == "digest":
        h = hashlib.sha256()
        for n, mem in rec.walk():
            for _, name, _size in rec.regions:
                h.update(mem[name])
            h.update(",".join(rec.rows[n - 1]).encode())
        print(h.hexdigest())
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
