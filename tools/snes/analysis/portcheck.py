#!/usr/bin/env python3
"""portcheck.py -- a porting step checked against the cart it replaces: the same input on both, game RAM compared by
game frame, and the late frames and frames finished of each.

    python3 tools/snes/analysis/portcheck.py WORK --files a.s,b.s [--base REV] [--frames N]

WORK is a scratch directory. Two carts are built from the committed tree at REV (default HEAD) with nat2-style
overrides: the base (REV as it is) and the step (REV with the working tree's tools/snes/native.py and the native files named
by --files laid over it: other sessions' uncommitted files are never taken). Each runs
tools/snes/play/stage_clear.txt and no input for N frames (default 3,000) under snesbox with a trace of the zero page
and work RAM and dumps every 50 frames. Reported:
  input: the whip run presses by game frame (snesbox padgame: Y 4 frames in every 20 from g 1,715), so a faster
    cart gets the same input; no input is the other run;
  game RAM: work RAM $2000-$3FFF and the zero page, at the between-frame snapshots (zFrameBusy 0), by game frame
    (zGameMode 5, stepped by zFrameTick), every byte compared but the work bytes listed in IGNORE (scratch the
    original also leaves undefined between frames, and the raster steps' own bytes);
  late frames: frames over 262 lines that are not loads (a load runs with the display off: over 1,000 lines, which
    no game frame comes near; Jeff, 2026-11-29: loads do not count), and frames finished of the vertical blanks.
"""
import glob
import os
import re
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
CORE = os.path.join(os.path.dirname(TOP), "stuntracefx", "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")
R = 0x2100
LINES = 262
LOAD = 1000
# indexes into a snapshot: work RAM $2000-$3FFF at $2000 + i, the zero page in its first $100 (i = the address)
IGNORE = set(range(0x00, 0x20)) | {0x47, 0x4F} | {x - 0x2000 for x in (0x3F33, 0x3E41, 0x3E4A, 0x3E5C, 0x3E65)}


def sh(cmd, **kw):
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True, **kw)
    if r.returncode:
        sys.exit("portcheck: %s\n%s%s" % (cmd, r.stdout[-2000:], r.stderr[-2000:]))
    return r.stdout


def build(work, name, rev, overlay, files=()):
    src = os.path.join(work, name + "_src")
    shutil.rmtree(src, ignore_errors=True)
    os.makedirs(src)
    sh("git archive %s tools/snes/native tools/snes/native.py | tar -x -C %s" % (rev, src), cwd=TOP)
    if overlay:
        for f in files:
            shutil.copy(os.path.join(TOP, "tools", "snes", "native", f), os.path.join(src, "tools", "snes", "native"))
        shutil.copy(os.path.join(TOP, "tools", "snes", "native.py"), os.path.join(src, "tools", "snes"))
    out = os.path.join(work, name)
    nat2 = os.path.join(work, "nat2.py")
    open(nat2, "w").write(NAT2)
    env = dict(os.environ, NATIVE_DIR=os.path.join(src, "tools", "snes", "native"),
               NATIVE_PY=os.path.join(src, "tools", "snes", "native.py"))
    log = sh("python3 %s %s %s" % (nat2, out, os.path.join(TOP, "build", "snes", "sound")), cwd=TOP, env=env)
    m = re.search(r"(\d+) hardware routines go native \((\d+) not written yet\); (\d+) traps; (\d+) errors", log)
    return out, log


NAT2 = r'''
import os, sys, threading, types
TOP = %r
sys.path.insert(0, os.path.join(TOP, "tools", "snes")); sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
os.chdir(TOP)
out, snd = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
native = types.ModuleType("native"); native.__file__ = os.path.join(TOP, "tools", "snes", "native.py")
sys.modules["native"] = native
exec(compile(open(os.environ["NATIVE_PY"]).read(), native.__file__, "exec"), native.__dict__)
import re, ncart
ND = os.environ["NATIVE_DIR"]
def scan_natives():
    have, wanted = set(), set()
    for f in sorted(os.listdir(ND)):
        if f.endswith(".s") or f.endswith(".inc"):
            for ln in open(os.path.join(ND, f)):
                m = re.match(r"(Native_\w+|Bios_\w+):", ln)
                if m: have.add(m.group(1))
                if ln.startswith(".import"): wanted |= set(re.findall(r"(Native_\w+|Bios_\w+)", ln))
    return have, wanted
native.scan_natives = scan_natives
ncart.ND = ND
native.OUT = out
rc = []
def run():
    sys.setrecursionlimit(200000); rc.append(native.main())
threading.stack_size(1 << 30)
t = threading.Thread(target=run); t.start(); t.join()
if rc != [0]: sys.exit("native.py failed: %%s" %% rc)
ncart.OUT = out
ncart.SOUND = snd
sys.argv = [sys.argv[0]]
sys.exit(ncart.main())
''' % TOP


def script(work, name, frames):
    lines = ["trace ram 3000 100 402000 2000"]
    src = []
    if name == "whip":
        # the whip by game frame (padgame), so both carts get each press on the same game frame however their
        # frames fall: Y 4 frames every 20 from the game frame stage_clear.txt's first press reaches (~1,715)
        lines += ["padgame %d %d Y" % (g, g + 4) for g in range(1715, 1715 + 20 * 400, 20)]
    t, k = 0, 50
    for l in src + ["wait %d" % frames]:
        p = l.split()
        n = int(p[-1])
        while n > 0 and t < frames:
            a = min(n, k - t)
            lines.append(" ".join(p[:-1] + [str(a)]))
            t += a
            n -= a
            if t == k:
                lines += ["bwram b%05d" % k, "iram i%05d" % k]
                k += 50
        if t >= frames:
            break
    path = os.path.join(work, name + ".txt")
    open(path, "w").write("\n".join(lines) + "\n")
    return path


def run(work, cart, name, frames):
    d = os.path.join(work, "%s_%s" % (os.path.basename(cart), name))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    sb = os.path.join(work, "snesbox")
    return subprocess.Popen("perl -e 'alarm 1500; exec @ARGV' %s --core %s --rom %s --script %s --out %s > %s 2>&1" % (
        sb, CORE, os.path.join(cart, "rondo-native.sfc"), script(work, name, frames), d, os.path.join(d, "log.txt")),
        shell=True), d


def game_frames(path):
    d = open(path, "rb").read()
    out, g, tick = {}, -1, 0
    for f in range(len(d) // R):
        z = d[f * R:f * R + 0x100]
        w = bytearray(d[f * R + 0x100:(f + 1) * R])
        w[0:0x100] = z
        if z[0x30] != 5:
            g = -1
            continue
        g = 0 if g < 0 else g + ((z[0x32] - tick) & 0xFF)
        tick = z[0x32]
        if z[0x33] == 0:
            out.setdefault(g, bytes(w))
    return out


def late(d):
    dumps = sorted(int(re.match(r"b(\d+)", os.path.basename(p)).group(1)) for p in glob.glob(os.path.join(d, "b*.bwram")))
    times, prev, first, last = [], None, None, None
    for f in dumps:
        bw = open(os.path.join(d, "b%05d.bwram" % f), "rb").read()
        ir = open(os.path.join(d, "i%05d.iram" % f), "rb").read()
        idx, done = struct.unpack_from("<H", ir, 0x20A)[0], struct.unpack_from("<H", ir, 0x210)[0]
        if prev is not None and f > 150:
            new = (done - prev[1]) & 0xFFFF
            for j in range(min(new, 64)):
                at = (idx - 8 * (new - j)) % 0x200
                sv = struct.unpack_from("<H", bw, 0x800 + at + 2)[0] & 0x1FF
                ev = struct.unpack_from("<H", bw, 0x800 + at + 6)[0] & 0x1FF
                times.append(bw[0xA00 + at // 8] * LINES + (ev - sv) % LINES)
            if first is None:
                first = prev
            last = (f, done)
        prev = (f, done)
    game = [t for t in times if t <= LOAD]
    s = sorted(game)
    return {"late": sum(1 for t in game if t > LINES), "loads": len(times) - len(game),
            "finished": (last[1] - first[1]) & 0xFFFF, "vblanks": last[0] - first[0],
            "median": s[len(s) // 2], "max": s[-1]}


def main():
    work = os.path.abspath(sys.argv[1])
    rev = sys.argv[sys.argv.index("--base") + 1] if "--base" in sys.argv else "HEAD"
    frames = int(sys.argv[sys.argv.index("--frames") + 1]) if "--frames" in sys.argv else 3000
    os.makedirs(work, exist_ok=True)
    sh("cc -std=c11 -O2 -I %s tools/snes/snesbox/snesbox.c -o %s -ldl" % (
        os.path.join(os.path.dirname(TOP), "nativepce", "references", "beetle-pce", "libretro-common", "include"),
        os.path.join(work, "snesbox")), cwd=TOP)
    base, _ = build(work, "base", rev, False)
    files = [f for f in sys.argv[sys.argv.index("--files") + 1].split(",") if f] if "--files" in sys.argv else []
    step, log = build(work, "step", rev, True, files)
    print(log.strip().splitlines()[0])
    procs = [run(work, c, n, frames) for c in (base, step) for n in ("whip", "idle")]
    for p, _ in procs:
        p.wait()
    for n in ("whip", "idle"):
        a = game_frames(os.path.join(work, "base_%s" % n, "ram.trc"))
        b = game_frames(os.path.join(work, "step_%s" % n, "ram.trc"))
        gs = sorted(set(a) & set(b))
        diff = {}
        for g in gs:
            if a[g] != b[g]:
                for i in range(0x2000):
                    if i not in IGNORE and a[g][i] != b[g][i]:
                        diff.setdefault(i, g)
        first = sorted(diff.items(), key=lambda kv: kv[1])[:8]
        print("%s: %d game frames compared; bytes differing: %d %s" % (
            n, len(gs), len(diff), ", ".join("$%04X@g%d" % (0x2000 + i if i >= 0x100 else i, g)
                                             for i, g in first)))
        for c in ("base", "step"):
            L = late(os.path.join(work, "%s_%s" % (c, n)))
            print("  %-4s late frames %3d (loads %d left out), finished %d of %d (%.1f%%), median %d, max %d" % (
                c, L["late"], L["loads"], L["finished"], L["vblanks"], 100 * L["finished"] / L["vblanks"],
                L["median"], L["max"]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
