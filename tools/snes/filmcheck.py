#!/usr/bin/env python3
"""filmcheck.py -- prove a film of Stage 0 on bsnes, frame by frame, against the original's pictures,
and time every vertical-blank routine.

    python3 tools/snes/filmcheck.py [--run DIR] [--reuse] [--video]

DIR is the film (default build/snes/measure/film_00, tools/snes/scripts/pce/film_00.txt). Its files
go to build/snes/filmcheck/. In order:

1. tools/snes/assets/objplan.py on the film (build/snes/objplan/NAME), then
   tools/snes/assets/filmdata.py (build/snes/filmcheck/data), then tools/snes/build.py --film: the
   cartridge build/snes/filmshow.sfc (snes/test/filmshow.s). --reuse skips these three and takes
   what they last made. Any of them failing stops the check.

2. snesbox runs the cartridge for the film's frames and 20 more, `film` keeping every frame's
   picture and the clock at its end, and `marks` the marks: $00 at each vertical-blank routine's
   first instruction, $81 at its end. The routine started in the frame whose clocks hold its $00
   mark (bsnes ends a frame at the first clock of the vertical blank's line, before that blank's
   NMI: snesbox.c), so that frame's picture shows what it sent; the k-th routine sends the film's
   frame k. Checked: one $81 after each $00, and the frames of the routines one after another.

3. Each port frame k against the original's picture of film frame k (film.pic, the core frame's
   picture), piccmp's rules: the original's rows 3 to 226 against the SNES's 0 to 223, every pixel
   read back to its 3-bit levels, a pixel of the original's that is not a PC Engine colour an
   error; left out are the boxes of the HUD's sprites (objplan.py's HUD rule) only.

   Each frame is put in one of these, from objplan.py's per-frame record:
     - the original overflows its own 16 columns on some line;
     - the plan leaves out a cell (the SNES's line limits);
     - the original writes, during its own display, a cell a sprite shows, on lines after the
       write (the port shows the cell as the display began);
     - a write in the blank of its own line's fetch (before or after it not told);
     - none of these: such a frame must differ in 0 pixels (F1, the pass or fail).
   For frames that differ, the lines differing are given against the lines the frame's category
   names.

4. From the marks: each routine's clocks from its $00 to its $81 mark against the vertical blank
   (50,350 clocks, tools/snes/costs.py) and whether its $81 mark is still in the blank (V 225 to
   261, the line counter the core gives with each mark); the worst; and the clocks against the
   formula objplan.py priced the frame with.

With --video, after the check: build/snes/filmcheck/stage0_side_by_side.mp4, every film frame's
original picture (rows 3 to 226) on the left and the cartridge's picture of the same frame on the
right, each 256 x 224 doubled with nearest neighbour, 60 frames a second, H.264, by
/opt/homebrew/bin/ffmpeg from raw RGB frames on a pipe.

Exit 1 when F1 fails, a routine ends outside the blank, or the marks or frames do not pair; 0
otherwise.
"""
import argparse
import json
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import piccmp  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "filmcheck")
BLANK = 50350
PCE_W, PCE_H, ROWS = 256, 243, 224
PIC = PCE_W * PCE_H * 3
SNES_PIC = 256 * 224 * 3
FFMPEG = "/opt/homebrew/bin/ffmpeg"


def run(cmd, timeout):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    sys.stdout.write(r.stdout)
    if r.returncode not in (0, 1) or (r.returncode and not cmd[1].endswith("objplan.py")):
        sys.exit(f"filmcheck: {' '.join(os.path.relpath(c, TOP) if c.startswith(TOP) else c for c in cmd)} failed\n{r.stderr}")
    return r.returncode


def tables():
    pce = bytearray([0xFF] * 256)
    for v, lv in list(piccmp.RB.items()) + list(piccmp.G.items()):
        pce[v] = lv
    snes = bytearray([0xFE] * 256)
    for v in range(256):
        if v >> 3 in piccmp.SNES5:
            snes[v] = piccmp.SNES5[v >> 3]
    return bytes(pce), bytes(snes)


def main():
    ap = argparse.ArgumentParser(description="prove a film of Stage 0 on bsnes")
    ap.add_argument("--run", default=os.path.join(TOP, "build", "snes", "measure", "film_00"))
    ap.add_argument("--reuse", action="store_true")
    ap.add_argument("--video", action="store_true")
    a = ap.parse_args()
    name = os.path.basename(os.path.normpath(a.run))
    plan_dir = os.path.join(TOP, "build", "snes", "objplan", name)
    data = os.path.join(OUT, "data")
    os.makedirs(OUT, exist_ok=True)
    if not a.reuse:
        if run([sys.executable, os.path.join(TOP, "tools", "snes", "assets", "objplan.py"), a.run], 1800):
            sys.exit("filmcheck: objplan.py found a failure; not built")
        run([sys.executable, os.path.join(TOP, "tools", "snes", "assets", "filmdata.py"), a.run, plan_dir, "--out", data], 1800)
        run([sys.executable, os.path.join(TOP, "tools", "snes", "build.py"), "--film", data], 600)
    plan = json.load(open(os.path.join(plan_dir, "plan.json")))
    cols = plan["per_frame_columns"]
    frames = [dict(zip(cols, row)) for row in plan["per_frame"]]
    n = len(frames)

    # 2. The cartridge on bsnes.
    script = os.path.join(OUT, "film.txt")
    with open(script, "w") as f:
        f.write(f"film port {n + 20}\nmarks port\n")
    subprocess.run([os.path.join(TOP, "build", "snes", "tools", "snesbox"), "--core",
                    os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib"),
                    "--rom", os.path.join(TOP, "build", "snes", "filmshow.sfc"), "--script", script, "--out", OUT],
                   check=True, timeout=3600, capture_output=True)
    c = open(os.path.join(OUT, "port.clocks"), "rb").read()
    clocks = list(struct.unpack(f"<{len(c) // 8}Q", c))
    marks = [tuple(int(x) for x in line.split()) for line in open(os.path.join(OUT, "port.marks"))]
    pairs, bad_marks = [], 0
    for i in range(0, len(marks) - 1, 2):
        s, e = marks[i], marks[i + 1]
        if s[1] != 0 or e[1] != 0x81:
            bad_marks += 1
        pairs.append((s, e))
    pairs = pairs[:n]

    def frame_of(clock):
        lo, hi = 0, len(clocks)
        while lo < hi:
            mid = (lo + hi) // 2
            if clocks[mid] < clock:
                lo = mid + 1
            else:
                hi = mid
        return lo
    pics = [frame_of(s[0]) for s, _ in pairs]
    if bad_marks or len(pairs) != n or any(b != a2 + 1 for a2, b in zip(pics, pics[1:])):
        sys.exit(f"filmcheck: the marks do not pair with the frames: {bad_marks} bad pairs, {len(pairs)} of {n}")

    # 3. The pictures.
    tpce, tsnes = tables()
    pce_f = open(os.path.join(a.run, "film.pic"), "rb")
    if pce_f.read(8) != b"RONDOPIC":
        sys.exit("filmcheck: film.pic is not a film's pictures")
    if os.path.getsize(os.path.join(a.run, "film.pic")) % PIC != 8:
        sys.exit("filmcheck: film.pic's pictures are not all 256 x 243")
    port_f = open(os.path.join(OUT, "port.film"), "rb")
    results = []
    for k, fr in enumerate(frames):
        pce_f.seek(8 + fr["record"] * PIC + 3 * PCE_W * 3)
        orig = bytearray(pce_f.read(ROWS * PCE_W * 3).translate(tpce))
        port_f.seek(pics[k] * SNES_PIC)
        mine = bytearray(port_f.read(SNES_PIC).translate(tsnes))
        for x0, y0, x1, y1 in fr["hud_boxes"]:
            for y in range(max(y0, 0), min(y1, ROWS)):
                lo, hi = y * 768 + 3 * max(x0, 0), y * 768 + 3 * min(x1, 256)
                if hi > lo:
                    orig[lo:hi] = mine[lo:hi] = bytes(hi - lo)
        if 0xFF in orig:
            sys.exit(f"filmcheck: frame {k}: the original's picture has a pixel that is not a PC Engine colour")
        lines, count = {}, 0
        if orig != mine:
            for y in range(ROWS):
                a1, b1 = orig[y * 768:(y + 1) * 768], mine[y * 768:(y + 1) * 768]
                if a1 != b1:
                    d = sum(1 for x in range(256) if a1[3 * x:3 * x + 3] != b1[3 * x:3 * x + 3])
                    lines[y] = d
                    count += d
        cat = ("overflow" if fr["original_overflow_lines"] else "left out" if fr["left_out"] else
               "written in its own display" if fr["lines_the_original_writes_in_its_own_display"] else
               "unsure" if fr["torn_writes"] else "plain")
        named = set(fr["original_overflow_line_list"]) | set(fr["left_out_lines"]) | set(fr["lines_the_original_writes_in_its_own_display"])
        results.append({"frame": k, "record": fr["record"], "core_frame": fr["core_frame"], "category": cat,
                        "differ": count, "lines": sorted(lines), "outside_named_lines": sorted(set(lines) - named)})

    # 4. The marks.
    times = []
    for k, (s, e) in enumerate(pairs):
        times.append({"frame": k, "clocks": e[0] - s[0], "end_v": e[2], "inside": 225 <= e[2] <= 261 and e[0] - s[0] < 357368,
                      "formula": frames[k]["clocks"]})
    over = [t for t in times if not t["inside"]]
    worst = max(times, key=lambda t: t["clocks"])
    by_cat = {}
    for r in results:
        c2 = by_cat.setdefault(r["category"], {"frames": 0, "differ_frames": 0, "pixels": 0, "differ_outside_named_lines": 0})
        c2["frames"] += 1
        c2["differ_frames"] += bool(r["differ"])
        c2["pixels"] += r["differ"]
        c2["differ_outside_named_lines"] += bool(r["outside_named_lines"])
    plain_bad = [r for r in results if r["category"] == "plain" and r["differ"]]
    s_sorted = sorted(t["clocks"] for t in times)
    report = {"frames": n, "compared_pixels_a_frame": "224 x 256 less the HUD boxes", "by_category": by_cat,
              "plain_frames_differing": plain_bad[:50],
              "differing_frames": [r for r in results if r["differ"]][:400],
              "vblank": {"over": [t["frame"] for t in over], "median": s_sorted[n // 2], "p99": s_sorted[(99 * n) // 100],
                         "worst": worst, "worst_share": round(worst["clocks"] / BLANK, 4),
                         "routine_less_formula_most": max(t["clocks"] - t["formula"] for t in times),
                         "routine_less_formula_least": min(t["clocks"] - t["formula"] for t in times),
                         "no_load_frame_routine": min(t["clocks"] for t in times)},
              "pictures": {"first_port_frame": pics[0], "last_port_frame": pics[-1]}}
    with open(os.path.join(OUT, "result.json"), "w") as f:
        json.dump(report, f, indent=1)
        f.write("\n")
    print(f"filmcheck: {n} frames compared (224 x 256 each, the HUD's boxes left out); port frames {pics[0]}-{pics[-1]}")
    for cat, v in by_cat.items():
        print(f"filmcheck: {cat}: {v['frames']} frames, {v['differ_frames']} differ ({v['pixels']} pixels), "
              f"{v['differ_outside_named_lines']} with differing lines outside the lines their category names")
    print(f"filmcheck: F1: plain frames differing: {len(plain_bad)}" + (f", the first {plain_bad[0]}" if plain_bad else ""))
    print(f"filmcheck: vertical blank: over {len(over)}; clocks median {s_sorted[n // 2]}, 99th percentile "
          f"{s_sorted[(99 * n) // 100]}, worst {worst['clocks']} ({100 * worst['clocks'] / BLANK:.1f}%, film frame "
          f"{worst['frame']}, end on line {worst['end_v']}, formula {worst['formula']}); routine less formula "
          f"{report['vblank']['routine_less_formula_least']} to {report['vblank']['routine_less_formula_most']}")
    if a.video:
        video(a.run, frames, pics)
    return 1 if plain_bad or over else 0


def video(run_dir, frames, pics):
    """The side-by-side film (see the docstring)."""
    path = os.path.join(OUT, "stage0_side_by_side.mp4")
    p = subprocess.Popen([FFMPEG, "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "1024x448",
                          "-r", "60", "-i", "-", "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "16", path],
                         stdin=subprocess.PIPE)
    pce_f = open(os.path.join(run_dir, "film.pic"), "rb")
    port_f = open(os.path.join(OUT, "port.film"), "rb")
    for k, fr in enumerate(frames):
        pce_f.seek(8 + fr["record"] * PIC + 3 * PCE_W * 3)
        left = pce_f.read(ROWS * PCE_W * 3)
        port_f.seek(pics[k] * SNES_PIC)
        right = port_f.read(SNES_PIC)
        out = bytearray()
        for y in range(ROWS):
            row = bytearray()
            for src in (left, right):
                r = src[y * 768:(y + 1) * 768]
                d = bytearray(1536)
                d[0::6], d[1::6], d[2::6] = r[0::3], r[1::3], r[2::3]
                d[3::6], d[4::6], d[5::6] = r[0::3], r[1::3], r[2::3]
                row += d
            out += row + row
        p.stdin.write(out)
    p.stdin.close()
    if p.wait(timeout=3600):
        sys.exit("filmcheck: ffmpeg failed")
    print(f"filmcheck: video {path}: {len(frames)} frames, {len(frames) / 60:.1f} s")


if __name__ == "__main__":
    sys.exit(main())
