#!/usr/bin/env python3
"""runcompare.py -- a port's trace of a recorded run against the original's (tests/rondo/runs/trace/rondo_trace.h).

Both traces are by logic frame. They are taken scene by scene: a scene is the frames in a row with the same game mode
and stage, so a scene that runs longer or shorter in the port is reported and the next one starts in step again.
Within a scene each frame's every field the port traces is compared with the original's, but for the port's
departures (DEPARTURES: a CSV of field, from_frame, to_frame, reason: the field's name or a pattern such as obj_frame[*]
or obj_*, and the original's logic frames it covers, blank for all; # starts a comment).

    python3 tools/rondo/runcompare.py ORIGINAL.trace.gz PORT.trace [--departures CSV] [--show N] [--from F] [--to T]

--from F --to T compare the original's logic frames F to T - 1 only (a port started at a keyframe, its trace from frame F on;
the port's frames past T are left out too).

Prints what was compared, the first frame that differs (each field, original and port), how many frames each field
differs in, and the scenes whose length differs. Exits 0 when nothing differs, 1 when something does, 2 on a bad file.
"""
import collections
import csv
import fnmatch
import gzip
import struct
import sys

MAGIC = b"RONDOTRACE1\n"


class Trace:
    def __init__(self, path):
        raw = open(path, "rb")
        head = raw.read(2)
        raw.seek(0)
        self.f = gzip.open(path, "rb") if head == b"\x1f\x8b" else raw
        if self.f.read(len(MAGIC)) != MAGIC:
            raise SystemExit(f"runcompare: {path} is not a trace")
        self.names = self.f.readline().decode().strip().split(",")
        self.n = len(self.names)
        self.size = 6 + 2 * self.n
        self.index = {name: i for i, name in enumerate(self.names)}
        self.path = path

    def records(self):
        """(logic frame, pad, values as bytes) for each frame."""
        while True:
            rec = self.f.read(self.size)
            if len(rec) < self.size:
                return
            frame, pad = struct.unpack_from("<IH", rec)
            yield frame, pad, rec[6:]

    def value(self, vals, i):
        return vals[2 * i] | vals[2 * i + 1] << 8


def scenes(trace):
    """Each scene: ((game mode, stage), [records])."""
    gm, st = trace.index.get("game_mode"), trace.index.get("stage")
    key, run = None, []
    for rec in trace.records():
        k = (trace.value(rec[2], gm) if gm is not None else 0, trace.value(rec[2], st) if st is not None else 0)
        if k != key and run:
            yield key, run
            run = []
        key = k
        run.append(rec)
    if run:
        yield key, run


def departures(path):
    out = []
    if not path:
        return out
    for row in csv.reader(open(path)):
        if not row or row[0].lstrip().startswith("#") or row[0] == "field":
            continue
        lo = int(row[1]) if len(row) > 1 and row[1].strip() else 0
        hi = int(row[2]) if len(row) > 2 and row[2].strip() else 1 << 40
        out.append((row[0].strip(), lo, hi, row[3].strip() if len(row) > 3 else ""))
    return out


def main(argv):
    show = 12
    dep_path = None
    window = {}
    paths = []
    i = 0
    while i < len(argv):
        if argv[i] == "--departures":
            dep_path = argv[i + 1]
            i += 2
        elif argv[i] in ("--from", "--to"):
            window[argv[i]] = int(argv[i + 1])
            i += 2
        elif argv[i] == "--show":
            show = int(argv[i + 1])
            i += 2
        else:
            paths.append(argv[i])
            i += 1
    if len(paths) != 2:
        print(__doc__)
        return 2
    orig, port = Trace(paths[0]), Trace(paths[1])
    if window:
        lo, hi = window.get("--from", 0), window.get("--to", 1 << 40)
        for t in (orig, port):
            whole = t.records
            t.records = (lambda whole=whole: (r for r in whole() if lo <= r[0] < hi))
    deps = departures(dep_path)
    shared = [name for name in orig.names if name in port.index]
    missing = [name for name in orig.names if name not in port.index]
    pairs = [(orig.index[n], port.index[n], n) for n in shared]
    skip_always = {n for n in shared if any(fnmatch.fnmatchcase(n, d[0]) and d[1] == 0 and d[2] >= 1 << 40 for d in deps)}
    ranged = [d for d in deps if not (d[1] == 0 and d[2] >= 1 << 40)]
    same_layout = orig.names == port.names and not deps

    frames = equal = 0
    per_field = collections.Counter()
    first = None
    pads_differ = 0
    length_off = []
    order_broken = None
    n_scenes = 0
    os_, ps_ = scenes(orig), scenes(port)
    rest_o = rest_p = 0
    while True:
        o, p = next(os_, None), next(ps_, None)
        if o is None or p is None:
            rest_o = len(o[1]) + sum(len(r) for _, r in os_) if o is not None else 0
            rest_p = len(p[1]) + sum(len(r) for _, r in ps_) if p is not None else 0
            break
        (okey, orun), (pkey, prun) = o, p
        n_scenes += 1
        if okey != pkey:
            order_broken = (orun[0][0], okey, prun[0][0], pkey)
            break
        if len(orun) != len(prun):
            length_off.append((okey, orun[0][0], len(orun), len(prun)))
        for (of, opad, ov), (pf, ppad, pv) in zip(orun, prun):
            frames += 1
            if opad != ppad:
                pads_differ += 1
            if same_layout and ov == pv:
                equal += 1
                continue
            diffs = []
            for oi, pi, name in pairs:
                if name in skip_always:
                    continue
                a, b = orig.value(ov, oi), port.value(pv, pi)
                if a != b and not any(lo <= of <= hi and fnmatch.fnmatchcase(name, pat) for pat, lo, hi, _ in ranged):
                    diffs.append((name, a, b))
            if not diffs:
                equal += 1
                continue
            for name, _, _ in diffs:
                per_field[name] += 1
            if first is None:
                first = (of, pf, okey, diffs)

    print(f"original: {orig.path}\nport:     {port.path}")
    print(f"{n_scenes} scenes; {frames} logic frames compared, {equal} the same"
          f"{f', {frames - equal} differing' if frames - equal else ''}")
    print(f"{len(shared) - len(skip_always)} values a frame compared" + (f"; {len(skip_always)} departures" if skip_always else "")
          + (f"; {len(missing)} the port does not trace (first: {', '.join(missing[:6])})" if missing else ""))
    if rest_o or rest_p:
        print(f"after the last scene compared: {rest_o} frames more in the original, {rest_p} in the port")
    if pads_differ:
        print(f"{pads_differ} frames' pads differ: the port was not fed this run's input (NAME.input)")
    if order_broken:
        of, ok, pf, pk = order_broken
        print(f"the scenes part: original frame {of} enters mode {ok[0]:02X} stage {ok[1]:02X}, "
              f"port frame {pf} mode {pk[0]:02X} stage {pk[1]:02X}; nothing after is compared")
    if first:
        of, pf, key, diffs = first
        print(f"first difference: original logic frame {of} (port's {pf}), mode {key[0]:02X} stage {key[1]:02X}:")
        for name, a, b in diffs[:show]:
            print(f"  {name:24} original {a:5} ({a:04X})  port {b:5} ({b:04X})")
        if len(diffs) > show:
            print(f"  ... {len(diffs) - show} more")
        print("frames each field differs in:")
        for name, n in per_field.most_common(show):
            print(f"  {name:24} {n}")
    if length_off:
        print(f"{len(length_off)} scenes of another length:")
        for key, of, a, b in length_off[:show]:
            print(f"  mode {key[0]:02X} stage {key[1]:02X} from original frame {of}: {a} frames, port {b}")
    bad = first or length_off or order_broken or pads_differ or rest_o or rest_p
    print("SAME" if not bad else "DIFFERENT")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
