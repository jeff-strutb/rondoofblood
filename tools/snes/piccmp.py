#!/usr/bin/env python3
"""piccmp.py -- compare a picture of the original with the port's, pixel by pixel.

    python3 tools/snes/piccmp.py PCE.ppm SNES.ppm [--pce-top 3] [--snes-top 0] [--rows 224] [--ignore X0,Y0,X1,Y1]...
    python3 tools/snes/piccmp.py --self-test PCE.ppm

PCE.ppm is a `shot` of tools/snes/measure (the PC Engine core's frame, 256 x 243); SNES.ppm is
a `shot` of snesbox (256 x 224). Both are read back to what the machines hold:

  - The PC Engine's colours are 3 bits a channel. The core draws level L as 36 * L in 5 bits of
    red and blue and 6 of green, which the harness widens to 8; the eight values of each are
    told apart exactly, and a pixel that is none of them is an error in the input.
  - The SNES's are 5 bits a channel. The port shows level L as L << 2 | L >> 1 (0, 4, 9, 13,
    18, 22, 27, 31): the same eight 5-bit values the PC Engine core itself draws. A pixel of
    the port's that is none of them matches no colour the original can show.

The game's 225 picture lines are rows 3 to 227 of the core's frame (measured: rows.csv of
tools/snes/measure). The SNES shows 224 lines, so by default the first 224 are compared
(--pce-top, --snes-top and --rows move the window; the 225th line is docs/rondo/SNES_PLAN.md
open item 6). Each --ignore leaves out the pixels X0 <= x < X1, Y0 <= y < Y1, in the compared
window's own rows (row 0 is its first): parts of the picture a comparison is not about, such
as sprites when only the background is compared.

Exit 0 when every compared pixel is the same colour, 1 when any differs, 2 on bad input.
"""
import argparse
import sys

RB = {0: 0, 33: 1, 74: 2, 107: 3, 148: 4, 181: 5, 222: 6, 255: 7}       # 5-bit 36L >> 3, widened
G = {0: 0, 36: 1, 73: 2, 109: 3, 146: 4, 182: 5, 219: 6, 255: 7}        # 6-bit 36L >> 2, widened
SNES5 = {0: 0, 4: 1, 9: 2, 13: 3, 18: 4, 22: 5, 27: 6, 31: 7}           # L << 2 | L >> 1


def ppm(path):
    d = open(path, "rb").read()
    head, sep, body = d.partition(b"\n255\n")
    f = head.split()
    if not sep or len(f) != 3 or f[0] != b"P6":
        sys.exit(f"piccmp: {path} is not a P6 picture of depth 255")
    w, h = int(f[1]), int(f[2])
    if len(body) != w * h * 3:
        sys.exit(f"piccmp: {path} is short")
    return w, h, body


def pce_levels(path):
    """Rows of (r, g, b) levels 0-7, or None where a pixel is not one of the core's colours."""
    w, h, b = ppm(path)
    rows = []
    for y in range(h):
        o = y * w * 3
        rows.append([(RB.get(b[o + 3 * x]), G.get(b[o + 3 * x + 1]), RB.get(b[o + 3 * x + 2])) for x in range(w)])
    return w, h, rows


def snes_levels(path):
    w, h, b = ppm(path)
    rows = []
    for y in range(h):
        o = y * w * 3
        rows.append([tuple(SNES5.get(b[o + 3 * x + c] >> 3) for c in range(3)) for x in range(w)])
    return w, h, rows


def ignored(ignore, x, y):
    return any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in ignore)


def compare(pce, snes, pce_top, snes_top, nrows, ignore=()):
    """The differing pixels, (x, y, original's levels, port's levels), leaving out every pixel
    inside one of the rectangles `ignore` (x0, y0, x1, y1: x0 <= x < x1, y0 <= y < y1)."""
    pw, ph, p = pce
    sw, sh, s = snes
    if pw != sw:
        sys.exit(f"piccmp: the pictures are {pw} and {sw} wide")
    if pce_top + nrows > ph or snes_top + nrows > sh:
        sys.exit("piccmp: the window runs past a picture's last row")
    bad = []
    for y in range(nrows):
        a, b = p[pce_top + y], s[snes_top + y]
        for x in range(pw):
            if ignore and ignored(ignore, x, y):
                continue
            if None in a[x]:
                sys.exit(f"piccmp: the original's pixel ({x}, {pce_top + y}) is not a PC Engine colour")
            if a[x] != b[x]:
                bad.append((x, y, a[x], b[x]))
    return bad


def report(bad, nrows, width):
    if not bad:
        print(f"piccmp: {nrows} rows of {width}: every pixel the same")
        return 0
    xs = [b[0] for b in bad]
    ys = [b[1] for b in bad]
    print(f"piccmp: {len(bad)} pixels differ, in columns {min(xs)}-{max(xs)}, rows {min(ys)}-{max(ys)}")
    for x, y, a, b in bad[:10]:
        shown = "no PC Engine colour" if None in b else "level %d,%d,%d" % b
        print("  (%d, %d): the original is level %d,%d,%d; the port shows %s" % (x, y, *a, shown))
    return 1


def self_test(path, pce_top, nrows):
    """The comparison judged on a picture made from the original by the port's own colour rule
    and written as snesbox writes one: it must find no difference, and exactly the one pixel
    then changed."""
    import os
    import tempfile
    pw, ph, p = pce_levels(path)
    five = {v: k for k, v in SNES5.items()}

    def write(rows, name):
        body = bytearray()
        for row in rows:
            for px in row:
                body += bytes((five[c] << 3 | five[c] >> 2) for c in px)
        with open(name, "wb") as f:
            f.write(b"P6\n%d %d\n255\n" % (pw, len(rows)) + body)

    made = [list(p[pce_top + y]) for y in range(nrows)]
    if any(None in px for row in made for px in row):
        sys.exit("piccmp: the test picture has a pixel that is not a PC Engine colour")
    with tempfile.TemporaryDirectory() as d:
        write(made, os.path.join(d, "same.ppm"))
        r, g, b = made[100][50]
        made[100][50] = ((r + 1) & 7, g, b)
        write(made, os.path.join(d, "planted.ppm"))
        same = compare((pw, ph, p), snes_levels(os.path.join(d, "same.ppm")), pce_top, 0, nrows)
        one = compare((pw, ph, p), snes_levels(os.path.join(d, "planted.ppm")), pce_top, 0, nrows)
    ok = not same and len(one) == 1 and one[0][:2] == (50, 100)
    print("piccmp self-test: " + ("the same picture compares equal, and one changed pixel is found" if ok else "FAILED"))
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(add_help=False)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--self-test")
    ap.add_argument("--pce-top", type=int, default=3)
    ap.add_argument("--snes-top", type=int, default=0)
    ap.add_argument("--rows", type=int, default=224)
    ap.add_argument("--ignore", action="append", default=[])
    a = ap.parse_args()
    try:
        ignore = [tuple(int(v) for v in r.split(",")) for r in a.ignore]
    except ValueError:
        ignore = [()]
    if any(len(r) != 4 for r in ignore):
        sys.exit("piccmp: --ignore takes X0,Y0,X1,Y1")
    if a.self_test:
        return self_test(a.self_test, a.pce_top, a.rows)
    if len(a.files) != 2:
        sys.exit(__doc__)
    bad = compare(pce_levels(a.files[0]), snes_levels(a.files[1]), a.pce_top, a.snes_top, a.rows, ignore)
    return report(bad, a.rows, 256)


if __name__ == "__main__":
    sys.exit(main())
