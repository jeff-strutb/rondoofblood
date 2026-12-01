#!/usr/bin/env python3
"""costs.py -- what the S-CPU's frame housekeeping costs, measured on bsnes.

Builds nothing: run `python3 tools/snes/build.py --costs` first. Runs build/snes/costs.sfc
(snes/test/costs.s) on snesbox for 90 frames, takes its marks (snesbox's `marks` command:
"clock value V H" a line, from the core's patch 0002) and prints, for each measurement, its
clocks on every frame it ran, and lines at 1,364 clocks a line.

    python3 tools/snes/costs.py

Its files go to build/snes/runs/costs/. What each number is:

  - raw: master clocks from the write of the mark before to the write of the mark after.
  - mark: the price of a mark itself, measured ($02: two marks with nothing between): the next
    mark's LDA and STA. Every other measurement is given less one mark.
  - refresh: the S-CPU's DRAM refresh, 40 clocks once a line, at H = 538 less the line's DMA
    clock phase (bsnes sfc/cpu/timing.cpp, CPU::step and CPU::scanline). Each interval's
    refreshes are counted from the marks' V and H and the clock at each line's start (the
    mark's clock less its H), and given apart: "clocks" counts them, "less refresh" does not.
  - HDMA: the busy loop's clocks with n channels less its clocks with none (both less refresh),
    divided by the HDMA transfers inside the loop (one a visible line, at H = 1104,
    timing.cpp), is the cost per visible line.

Prints each measurement's lowest and highest over its frames, so a measurement that varies
shows it. Exit 1 if snesbox fails or a measurement is missing.
"""
import os
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(TOP, "build", "snes", "runs", "costs")
LINE = 1364
FRAME_LINES = 262
VISIBLE = 225
REFRESH = 40
HDMA_AT = 1104                  # the visible line's HDMA trigger (timing.cpp, CPU::scanline)
SIZES = (64, 128, 512, 2048, 4096)
CHANNELS = (0, 1, 2, 4, 8)

# The earlier, unverified figures this measurement tests (docs/rondo/SNES_PLAN.md section 11.1).
PREDICTED = {
    "vblank": "about 50,400 (37 lines)",
    "per byte": "about 8.25",
    "start, all registers": "about 420",
    "start, size and start only": "about 190",
    1: "35", 2: "49", 4: "86", 8: "150",
}


def run():
    os.makedirs(OUT, exist_ok=True)
    script = os.path.join(OUT, "costs.txt")
    with open(script, "w") as f:
        f.write("wait 90\nmarks costs\n")
    r = subprocess.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"),
                        "--core", os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                        "--rom", os.path.join(TOP, "build", "snes", "costs.sfc"),
                        "--script", script, "--out", OUT], capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        sys.exit("costs: snesbox failed\n" + r.stdout + r.stderr)
    marks = []
    for line in open(os.path.join(OUT, "costs.marks")):
        c, v, vc, hc = (int(x) for x in line.split())
        marks.append((c, v, vc, hc))
    return marks


def refresh_point(clock, h):
    """Where the refresh falls on the mark's line: 530 + 8 - the DMA clock phase at the line's
    start (version 2 of the S-CPU, CPU::scanline), the line starting at clock - h."""
    return 538 - ((clock - h) & 7)


def lines_between(a, b):
    """Line starts between mark a and mark b."""
    return round(((b[0] - b[3]) - (a[0] - a[3])) / LINE)


def refreshes(a, b):
    """DRAM refreshes between mark a and mark b. A refresh runs at the first step end at or past
    its point, so a mark at H >= the point comes after that line's refresh."""
    pa, pb, n = refresh_point(a[0], a[3]), refresh_point(b[0], b[3]), lines_between(a, b)
    if n == 0:
        return int(a[3] < pa <= b[3])
    return int(a[3] < pa) + (n - 1) + int(b[3] >= pb)


def hdma_runs(a, b):
    """Visible-line HDMA transfers between mark a and mark b. Line v's runs at the first CPU access
    after H = 1104; a mark written at H >= 1110 comes after it (had the trigger fallen inside the
    mark's own 6-clock write, the transfer comes after the mark, and the mark's H is below 1110)."""
    n = lines_between(a, b)
    v, done = a[2], 0
    for k in range(n + 1):
        line = (v + k) % FRAME_LINES
        lo = a[3] if k == 0 else -1
        hi = b[3] if k == n else LINE
        if line < VISIBLE and lo < HDMA_AT + 6 <= hi:
            done += 1
    return done


def pairs(marks):
    """Each measurement's samples: (raw clocks, refreshes, HDMA runs, the two marks)."""
    out, open_, nmi = {}, {}, None
    for m in marks:
        v = m[1]
        if v == 0:
            nmi = m
            continue
        if v == 0x81:
            start = nmi
        elif v < 0x80:
            open_[v] = m
            continue
        else:
            start = open_.pop(v & 0x7F, None)
        if start is None:
            sys.exit(f"costs: mark {v:02X} at clock {m[0]} has no start")
        out.setdefault(v & 0x7F, []).append((m[0] - start[0], refreshes(start, m), hdma_runs(start, m), start, m))
    return out


def span(xs, fmt="{:,}"):
    lo, hi = min(xs), max(xs)
    return fmt.format(lo) if lo == hi else fmt.format(lo) + " to " + fmt.format(hi)


def fit(points):
    """Least squares: cost = a + b * n."""
    n = len(points)
    sx = sum(p[0] for p in points)
    sy = sum(p[1] for p in points)
    sxx = sum(p[0] * p[0] for p in points)
    sxy = sum(p[0] * p[1] for p in points)
    b = (n * sxy - sx * sy) / (n * sxx - sx * sx)
    return (sy - b * sx) / n, b


def main():
    got = pairs(run())
    need = [1, 2] + [b + i for b in (0x10, 0x18, 0x20, 0x28) for i in range(5)] + [0x30, 0x31] + [0x40 + i for i in range(5)]
    missing = [f"{x:02X}" for x in need if x not in got]
    if missing:
        sys.exit("costs: no samples for marks " + ", ".join(missing))

    mark = got[2]
    mark_less = [r - REFRESH * f for r, f, *_ in mark]
    if len(set(mark_less)) != 1:
        sys.exit(f"costs: a mark's own price varies: {mark_less}")
    mk = mark_less[0]

    print(f"{'measurement':44} {'frames':>6}  {'clocks':>19}  {'less refresh':>19}  {'lines':>13}")

    def row(name, samples, minus=mk):
        raw = [r - minus for r, *_ in samples]
        less = [r - minus - REFRESH * f for r, f, *_ in samples]
        print(f"{name:44} {len(samples):>6}  {span(raw):>19}  {span(less):>19}  "
              f"{span([x / LINE for x in raw], '{:.2f}'):>13}")
        return raw, less

    v = got[1]
    print(f"{'mark: the next mark LDA + STA':44} {len(mark):>6}  {span([r for r, *_ in mark]):>19}  {mk:>19,}  {mk / LINE:>13.2f}")
    raw, _ = row("vblank: NMI's first instruction to line 0", v, minus=0)
    nmi_h = [s[3][3] for s in v]
    end_h = [s[4][3] for s in v]
    to_line0 = [r - s[4][3] for r, s in zip(raw, v)]
    print(f"    the NMI's mark falls at line {v[0][3][2]}, H {span(nmi_h)}; the line-0 mark at H {span(end_h)};")
    print(f"    so from the NMI's mark to line 0's first clock: {span(to_line0)} clocks"
          f" ({span([x / LINE for x in to_line0], '{:.2f}')} lines). Predicted {PREDICTED['vblank']}.")
    print()

    fits = {}
    for base, src in ((0x10, "ROM"), (0x20, "BW-RAM")):
        for again, how in ((0, "all registers"), (8, "size and start only")):
            pts_raw, pts_less = [], []
            for i, n in enumerate(SIZES):
                raw, less = row(f"DMA {src} to VRAM {n:>4} bytes, {how}", got[base + again + i])
                pts_raw += [(n, x) for x in raw]
                pts_less += [(n, x) for x in less]
            fits[(src, how)] = (fit(pts_raw), fit(pts_less))
        print()
    row("OAM by DMA, 544 bytes, all registers", got[0x30])
    row("CGRAM by DMA, 512 bytes, all registers", got[0x31])
    print()

    loops = {}
    for i, n in enumerate(CHANNELS):
        s = got[0x40 + i]
        loops[n] = s
        row(f"busy loop, {n} HDMA channel{'s' if n != 1 else ''}", s, minus=0)
    base = [r - REFRESH * f for r, f, *_ in loops[0]]
    if len(set(base)) != 1:
        print(f"    note: the loop with no HDMA varies, less refresh: {span(base)}")
    print()

    print("Per byte and per start, fitted over the five sizes (cost = start + byte x size):")
    for (src, how), ((a1, b1), (a2, b2)) in fits.items():
        print(f"    {src:6} {how:20}  with refresh: start {a1:7.1f}, byte {b1:.4f}"
              f"   less refresh: start {a2:7.1f}, byte {b2:.4f}")
    print(f"    predicted: byte {PREDICTED['per byte']}; start {PREDICTED['start, all registers']} with all registers,"
          f" {PREDICTED['start, size and start only']} with size and start only")
    print()
    print("HDMA per visible line: (loop less refresh with n channels - with none) / transfers inside the loop")
    b0 = min(base)
    for n in CHANNELS[1:]:
        per = [(r - REFRESH * f - b0) / h for r, f, h, *_ in loops[n]]
        runs = [h for _, _, h, *_ in loops[n]]
        print(f"    {n} channel{'s' if n != 1 else ' '}: {span(per, '{:.2f}')} clocks a line over {span(runs)} lines;"
              f" 225 lines: {225 * sum(per) / len(per):,.0f} clocks ({225 * sum(per) / len(per) / LINE:.2f} lines)."
              f" Predicted {PREDICTED[n]}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
