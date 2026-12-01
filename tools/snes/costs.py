#!/usr/bin/env python3
"""costs.py -- what the S-CPU's frame housekeeping costs, measured on bsnes.

Builds nothing: run `python3 tools/snes/build.py --costs` first. Runs build/snes/costs.sfc
(snes/test/costs.s) on snesbox for 170 frames, takes its marks (snesbox's `marks` command:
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
  - the vertical blank's budget: the fixed part ($50), the cell loader's set-up ($51) and the
    loader on each list of runs ($60-$68), each less one mark and with refresh, as a vertical
    blank's clocks include it. The loader's cost is fitted over the nine lists as
    cost = constant + byte x bytes + R x runs (R: a run's cost, the DMA's own start included).
    Each list is then given as fixed part + set-up + list, the highest over its frames, against
    the vertical blank (the NMI's mark to line 0, the lowest), and the largest number of cells
    laid in rows (two runs a row of 8, a part row counting as a row) that leaves 1,000 clocks of
    it, from the fit.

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
SPARE = 1000                    # the vertical blank's clocks left over, for the largest row load
# The cell loader's lists (costs.s, Lists): mark, shape, cells, runs, bytes.
LISTS = (
    (0x60, "fragmented", 8, 16, 1024),
    (0x61, "fragmented", 16, 32, 2048),
    (0x62, "fragmented", 24, 48, 3072),
    (0x63, "rows", 8, 2, 1024),
    (0x64, "rows", 16, 4, 2048),
    (0x65, "rows", 24, 6, 3072),
    (0x66, "rows", 32, 8, 4096),
    (0x67, "worst frame", 30, 10, 3840),
    (0x68, "worst frame", 27, 10, 3456),
)

# The earlier, unverified figures this measurement tests (docs/rondo/SNES_PLAN.md section 11.1).
PREDICTED = {
    "vblank": "about 50,400 (37 lines)",
    "per byte": "about 8.25",
    "start, all registers": "about 420",
    "start, size and start only": "about 190",
    1: "35", 2: "49", 4: "86", 8: "150",
}
# The vertical blank's budget as computed before it was run (docs/rondo/SNES_PLAN.md 12.1).
PREDICTED_BUDGET = {
    "fixed": "about 9,750 (9,300 to 10,200)",
    "byte": "8.24",
    "run": "about 500 (300 to 600)",
    "worst 30": "about 46,400, 92%",
    "rows": "32",
}


def run():
    os.makedirs(OUT, exist_ok=True)
    script = os.path.join(OUT, "costs.txt")
    with open(script, "w") as f:
        f.write("wait 170\nmarks costs\n")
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


def fit2(points):
    """Least squares: cost = a + b * x + c * y, over (x, y, cost)."""
    rows = [(1.0, x, y) for x, y, _ in points]
    m = [[sum(r[i] * r[j] for r in rows) for j in range(3)] for i in range(3)]
    v = [sum(r[i] * p[2] for r, p in zip(rows, points)) for i in range(3)]
    for i in range(3):                      # Gaussian elimination, pivoting on the largest
        k = max(range(i, 3), key=lambda r: abs(m[r][i]))
        m[i], m[k], v[i], v[k] = m[k], m[i], v[k], v[i]
        for r in range(i + 1, 3):
            f = m[r][i] / m[i][i]
            m[r] = [a - f * b for a, b in zip(m[r], m[i])]
            v[r] -= f * v[i]
    out = [0.0] * 3
    for i in (2, 1, 0):
        out[i] = (v[i] - sum(m[i][j] * out[j] for j in range(i + 1, 3))) / m[i][i]
    return out


def main():
    got = pairs(run())
    need = [1, 2] + [b + i for b in (0x10, 0x18, 0x20, 0x28) for i in range(5)] + [0x30, 0x31] + [0x40 + i for i in range(5)]
    need += [0x50, 0x51] + [m for m, *_ in LISTS]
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
    print()

    print("The vertical blank's budget (clocks with refresh, less one mark):")
    fixed, _ = row("fixed part: OAM, CGRAM 256, 2 strips, 12 regs", got[0x50])
    setup, _ = row("cell loader's set-up", got[0x51])
    lists = {}
    for m, shape, cells, runs, size in LISTS:
        lists[m] = row(f"cell loader, {shape}: {cells} cells, {runs} runs", got[m])
    pts_raw = [(size, runs, x) for m, _, _, runs, size in LISTS for x in lists[m][0]]
    pts_less = [(size, runs, x) for m, _, _, runs, size in LISTS for x in lists[m][1]]
    c1, b1, r1 = fit2(pts_raw)
    c2, b2, r2 = fit2(pts_less)
    worst_fit = max(abs(x - (c1 + b1 * size + r1 * runs)) for size, runs, x in pts_raw)
    print()
    vb = min(to_line0)
    fx, su = max(fixed), max(setup)
    print(f"fixed part: {span(fixed)} clocks. Predicted {PREDICTED_BUDGET['fixed']}.")
    print(f"loader set-up: {span(setup)} clocks, once a frame before the first run.")
    print("cell loader fitted over the nine lists (cost = constant + byte x bytes + R x runs):")
    print(f"    with refresh: constant {c1:6.1f}, byte {b1:.4f}, R {r1:6.1f}; farthest sample from the fit {worst_fit:.1f}")
    print(f"    less refresh: constant {c2:6.1f}, byte {b2:.4f}, R {r2:6.1f}")
    print(f"    predicted: byte {PREDICTED_BUDGET['byte']}, R {PREDICTED_BUDGET['run']}")
    print(f"against the vertical blank, {vb:,} clocks (fixed part, set-up and list each at its highest):")
    print(f"    {'list':36} {'list':>7} {'fixed + list':>13} {'%':>6} {'+ set-up':>9} {'%':>6}")
    for m, shape, cells, runs, size in LISTS:
        lst = max(lists[m][0])
        print(f"    {shape + f': {cells} cells, {runs} runs, {size:,} bytes':36} {lst:>7,} {fx + lst:>13,}"
              f" {100 * (fx + lst) / vb:>5.1f}% {fx + su + lst:>9,} {100 * (fx + su + lst) / vb:>5.1f}%")
    print(f"    predicted for 30 cells in 10 runs: fixed + list {PREDICTED_BUDGET['worst 30']}")
    best = {0: 0, su: 0}
    for extra in best:
        for n in range(1, 65):
            if fx + extra + c1 + b1 * 128 * n + r1 * 2 * ((n + 7) // 8) <= vb - SPARE:
                best[extra] = n
    print(f"largest cells in rows with the total at most {vb:,} - {SPARE:,} (from the fit; measured to 32):"
          f" {best[0]} for fixed part + list, {best[su]} with the set-up too. Predicted {PREDICTED_BUDGET['rows']}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
