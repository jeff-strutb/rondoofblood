#!/usr/bin/env python3
"""sndcmp.py: the original's sound against the port's, item by item (VERIFICATION, not part of the build).

    python3 tools/snes/sound/sndcmp.py prep            the file menu's save states on both machines (run once)
    python3 tools/snes/sound/sndcmp.py cd NAME TRACKS  game CD tracks (hex list/ranges, 0-13) against MSU-1 tracks
    python3 tools/snes/sound/sndcmp.py run NAME CMDS   the sound commands CMDS (hex, comma separated, ranges A-B)
                                                       played from the same state on the original (PC Engine core) and
                                                       on the port (bsnes), then compared (audiocmp.c)
    options: --secs S (seconds captured an item; default 4 for effects, 20 for music pieces $55-$61)
             --pitch  also the pitch-track comparison

Output in build/snes/sndruns/NAME/: pce/ and snes/ (audio, marks, logs), items.csv, report.txt.
The tools are built from tools/snes/sound/{pce_audio,sndbox,audiocmp}.c into build/snes/sndtools/ on first use.
Both machines start each item from the file menu (its CD music stopped, then sound command $FF), so nothing the game does
itself is heard; the pce side's sound.csv and the port's post counter show whether the game asked for anything.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
TOOLS = os.path.join(TOP, "build", "snes", "sndtools")
RUNS = os.path.join(TOP, "build", "snes", "sndruns")
MK = os.path.join(RUNS, "mk")
CUE = os.path.join(TOP, "build", "rondo", "ours", "Akumajou Dracula X - Chi no Rondo (Japan).cue")
PCE_CORE = os.path.join(TOP, "tools", "toolchains", "pce", "mednafen_pce_libretro.dylib")
SNES_CORE = os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")
INC = os.path.join(TOP, "tools", "toolchains", "src", "pce", "libretro-common", "include")
PCE_FPS, SNES_FPS = 59.82611, 60.09881
PCE_STATE = os.path.join(MK, "pce", "menu.state")
SNES_STATE_NAME = "snes_menu.state"      # written beside the script that makes it


def build_tools():
    os.makedirs(TOOLS, exist_ok=True)
    for src, out, libs in (("pce_audio.c", "pce_audio", ["-ldl"]), ("sndbox.c", "sndbox", ["-ldl"]), ("audiocmp.c", "audiocmp", ["-lm"])):
        o = os.path.join(TOOLS, out)
        s = os.path.join(HERE, src)
        if not os.path.exists(o) or os.path.getmtime(o) < os.path.getmtime(s):
            subprocess.run(["cc", "-O2", "-Wall", "-Wextra", "-I", INC, s, "-o", o] + libs, check=True)


def pce(script, out, timeout=1800):
    os.makedirs(out, exist_ok=True)
    r = subprocess.run([os.path.join(TOOLS, "pce_audio"), "--core", PCE_CORE, "--cue", CUE, "--system", os.path.join(TOP, "build", "rondo", "system"),
                        "--script", script, "--out", out], capture_output=True, text=True, timeout=timeout)
    if r.returncode:
        sys.exit("pce_audio failed: " + r.stdout + r.stderr)


def snes(script, out, rom=None, timeout=3600):
    os.makedirs(out, exist_ok=True)
    r = subprocess.run([os.path.join(TOOLS, "sndbox"), "--core", SNES_CORE, "--rom", rom or os.path.join(TOP, "build", "snes", "rondo.sfc"),
                        "--script", script, "--out", out, "--audio"], capture_output=True, text=True, timeout=timeout)
    if r.returncode:
        sys.exit("sndbox failed: " + r.stdout + r.stderr)
    return r.stdout


def prep():
    build_tools()
    os.makedirs(os.path.join(MK, "pce"), exist_ok=True)
    os.makedirs(os.path.join(MK, "snes"), exist_ok=True)
    with open(os.path.join(MK, "pce_state.txt"), "w") as f:
        f.write("wait 120\npress RUN 6\nwait 7280\npress RUN 6\nwait 300\nshot menu\nsave %s\n" % PCE_STATE)
    pce(os.path.join(MK, "pce_state.txt"), os.path.join(MK, "pce"))
    with open(os.path.join(MK, "snes_state.txt"), "w") as f:
        f.write("wait 8420\nhold START\nrun 20\nwait 400\nshot menu\nsavestate %s\n" % SNES_STATE_NAME)
    snes(os.path.join(MK, "snes_state.txt"), os.path.join(MK, "snes"))


def parse(spec):
    out = []
    for t in spec.split(","):
        if "-" in t:
            a, b = t.split("-")
            out += list(range(int(a, 16), int(b, 16) + 1))
        else:
            out.append(int(t, 16))
    return out


def seconds_for(cmd, secs):
    if secs:
        return secs
    return 20.0 if 0x55 <= cmd <= 0x61 else 4.0


def command_item(c, secs=None):
    """A sound command of the driver ($01-$FF): (label, original's lines, port's lines, seconds)."""
    return ("c%02X" % c, ["call 4393 %02X" % c], ["post 0 %d" % c], seconds_for(c, secs))


def voice_item(image, cmd, secs=6.0, second=0, ch=0):
    """An in-game voice (command $62-$E9) with ADPCM image IMAGE loaded (AdpcmLoad 6A:6E43 on the original; the port is given
    the context key AdpcmLoad would post). The original's load is waited for before the mark."""
    key = image | second << 6 | ch << 7
    return ("v%02X_%02X" % (image, cmd), ["call 4393 %02X" % cmd], ["post 0 %d" % cmd], secs,
            ["call 6E43 %02X" % image, "wait 240"], ["post 1 %d" % key, "wait 240"])


def seq_item(cmds, gap=18, secs=5.0):
    """Sound commands (hex ints) given one after another, GAP frames apart (the same count of frames on both machines)."""
    pc, sc = [], []
    for i, c in enumerate(cmds):
        if i:
            pc.append("wait %d" % gap)
            sc.append("wait %d" % gap)
        pc.append("call 4393 %02X" % c)
        sc.append("post 0 %d" % c)
    return ("s" + "_".join("%02X" % c for c in cmds) + "g%d" % gap, pc, sc, secs)


def fade_item(t, typ, play=2.0, secs=4.0):
    """Game CD track t played once, then cd_fade TYP (0C: 2.5 s, 08: 6 s; BiosCdFade, snes/sound/cd_calls.s) after PLAY seconds."""
    frames = {0x0C: 150, 0x08: 361}[typ]
    return ("f%02d_%02X" % (t, typ), ["call 6F43 %02X" % t, "wait %d" % int(play * PCE_FPS), "call E02D %02X" % typ],
            ["msupost 1 %d 0" % (t + 1), "msupost 8 128 0", "wait %d" % int(play * SNES_FPS), "msupost 10 %d %d" % (frames & 255, frames >> 8)], secs)


def cd_item(t, secs=10.0, repeat=False):
    """Game CD track t played once (CdPlayOnce 6A:6F43) or repeating (CdPlayRepeat 6A:6F4D), then at full volume."""
    return ("t%02d" % t, ["call %s %02X" % ("6F4D" if repeat else "6F43", t)],
            ["msupost %d %d 0" % (2 if repeat else 1, t + 1), "msupost 8 128 0"], secs)


def run_items(name, items, rom=None, pitch=False):
    """items: (label, original's script lines, port's script lines, seconds). Each from the file menu's state, after the
    CD music is stopped and sound command $FF given on both."""
    build_tools()
    d = os.path.join(RUNS, name)
    os.makedirs(d, exist_ok=True)
    pl, sl = [], []
    for it in items:
        label, pc, sc, w = it[:4]
        pre_p, pre_s = (it[4], it[5]) if len(it) > 4 else ([], [])
        pl += ["load %s" % PCE_STATE, "wait 5", "call E018", "call 4393 FF", "wait 20"] + pre_p + ["mark %s" % label] + pc + ["wait %d" % int(w * PCE_FPS + 0.999)]
        sl += ["loadstate ../mk/%s" % SNES_STATE_NAME, "wait 5", "msupost 4 0", "post 0 255", "wait 20"] + pre_s + ["mark %s" % label] + sc + \
              ["wait %d" % int(w * SNES_FPS + 0.999)]
    open(os.path.join(d, "pce.txt"), "w").write("\n".join(pl) + "\n")
    open(os.path.join(d, "snes.txt"), "w").write("\n".join(sl) + "\n")
    pce(os.path.join(d, "pce.txt"), os.path.join(d, "pce"))
    snes(os.path.join(d, "snes.txt"), os.path.join(d, "snes"), rom)

    def marks(p):
        m = {}
        for line in open(p).read().splitlines()[1:]:
            n, fr, au = line.split(",")
            m[n] = int(au)
        return m
    ma, mb = marks(os.path.join(d, "pce", "marks.csv")), marks(os.path.join(d, "snes", "marks.csv"))
    with open(os.path.join(d, "items.csv"), "w") as f:
        for label, _, _, w, *_ in items:
            f.write("%s,%d,%d,%.2f\n" % (label, ma[label], mb[label], w))
    args = [os.path.join(TOOLS, "audiocmp"), os.path.join(d, "pce", "audio.raw"), "44100", os.path.join(d, "snes", "audio.raw"), "48000",
            os.path.join(d, "items.csv")]
    if pitch:
        args.append("--pitch")
    r = subprocess.run(args, capture_output=True, text=True)
    open(os.path.join(d, "report.txt"), "w").write(r.stdout)
    print(r.stdout + r.stderr)


def run(name, cmds, secs=None, pitch=False, rom=None):
    run_items(name, [command_item(c, secs) for c in cmds], rom, pitch)


def main():
    a = sys.argv[1:]
    if not a:
        sys.exit(__doc__)
    if a[0] == "prep":
        prep()
        return
    if a[0] == "run":
        secs = None
        pitch = "--pitch" in a
        if "--secs" in a:
            secs = float(a[a.index("--secs") + 1])
        run(a[1], parse(a[2]), secs, pitch)
        return
    if a[0] == "fade":
        # fade NAME TRACK:TYPE,...  (TRACK decimal, TYPE hex 0C or 08)
        its = []
        for t in a[2].split(","):
            tr, ty = t.split(":")
            its.append(fade_item(int(tr), int(ty, 16), 2.0, 4.0 if int(ty, 16) == 0x0C else 8.5))
        run_items(a[1], its)
        return
    if a[0] == "seq":
        # seq NAME A:B[:C],A:B... [--gap N] [--secs S]   (hex commands; frames apart)
        gap = int(a[a.index("--gap") + 1]) if "--gap" in a else 18
        secs = float(a[a.index("--secs") + 1]) if "--secs" in a else 5.0
        run_items(a[1], [seq_item([int(x, 16) for x in t.split(":")], gap, secs) for t in a[2].split(",")])
        return
    if a[0] == "voice":
        # voice NAME IMAGE:CMD,IMAGE:CMD... [--secs S]   (hex)
        secs = float(a[a.index("--secs") + 1]) if "--secs" in a else 6.0
        its = [voice_item(int(t.split(":")[0], 16), int(t.split(":")[1], 16), secs) for t in a[2].split(",")]
        run_items(a[1], its)
        return
    if a[0] == "cd":
        secs = float(a[a.index("--secs") + 1]) if "--secs" in a else 10.0
        run_items(a[1], [cd_item(t, secs, "--repeat" in a) for t in parse(a[2])])
        return
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
