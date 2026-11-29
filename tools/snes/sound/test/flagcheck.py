#!/usr/bin/env python3
"""flagcheck.py -- the native SoundCommand's C and V (sa1/soundcall.s) on bsnes, against the decomp's.

    python3 tools/snes/sound/test/flagcheck.py CORE [SEED] [STEPS]

Makes a random schedule (sound commands: effects, music, the controls, the voices stage 1's image has;
pause on and off; frames), builds test/flagtest.s with it, runs it in soundbox, and compares each
command's logged C and V with what the decomp's own SoundCommand returns (ref/psgref, sound_command_exit_shim)
for the same schedule.
"""
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOUND = os.path.dirname(HERE)
TOP = os.path.dirname(os.path.dirname(os.path.dirname(SOUND)))
OUT = os.path.join(TOP, "build", "snes", "sound")
sys.path.insert(0, SOUND)
import flagmodel   # noqa: E402


def main():
    core = sys.argv[1]
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    steps = int(sys.argv[3]) if len(sys.argv) > 3 else 300
    t = flagmodel.load_tables()
    ctx = t["ctx_of"][0x0A]
    cmds = list(range(1, 0x55)) + list(range(0x55, 0x62)) + [0xFF, 0xFE, 0xFD, 0xFC] + \
        [c for c in range(0x62, 0xEA) if t["frames"][ctx][c - 0x62]]
    rng = random.Random(seed)
    frame, paused, inc, script, ncmd = 2, 0, [], ["run 2"], 0
    for _ in range(steps):
        r = rng.random()
        if r < 0.7:
            c = rng.choice(cmds)
            inc.append("    .word %d\n    .byte 0, $%02X" % (frame, c))
            script.append("cmd %02X" % c)
            ncmd += 1
        elif r < 0.75:
            paused ^= 1
            inc.append("    .word %d\n    .byte 1, %d" % (frame, paused))
            script.append("pause %d" % paused)
        else:
            k = rng.randint(1, 30)
            script.append("run %d" % k)
            frame += k
        # each frame's entries come before its tick, as the cart runs them
    script.append("run 2")
    open(os.path.join(OUT, "flagsched.inc"), "w").write("\n".join(inc) + "\n")
    run = lambda *a: subprocess.run(a, check=True, capture_output=True, text=True)
    run("ca65", "--cpu", "65816", "-I", os.path.join(SOUND, "scpu"), "-D", "SND_MBOX=$0300", "-D", "SND_MODEL=$0280",
        "-D", "SND_ZSTAGE=$0390", "-o", os.path.join(OUT, "soundcall.o"), os.path.join(SOUND, "sa1", "soundcall.s"))
    run("ca65", "--cpu", "65816", "-I", os.path.join(SOUND, "scpu"), "-I", OUT, "--bin-include-dir", OUT,
        "-D", "SND_MBOX=$0300", "-o", os.path.join(OUT, "flagtest.o"), os.path.join(HERE, "flagtest.s"))
    run("ld65", "-C", os.path.join(HERE, "test.cfg"), "-m", os.path.join(OUT, "flagtest.map"), "-o",
        os.path.join(OUT, "flagtest.sfc"), os.path.join(OUT, "flagtest.o"), os.path.join(OUT, "sound.o"),
        os.path.join(OUT, "soundcall.o"))
    # the test's own frames lag the console's when a frame's sound work (the voice's stream, the driver's long
    # ticks) takes more than a frame, so it is run until it has made every command: LogAt (TESTBSS + 6) is checked
    testbss = [int(l.split()[1], 16) for l in open(os.path.join(OUT, "flagtest.map")) if l.startswith("TESTBSS  ")][0]
    rundir = os.path.join(OUT, "flagrun")
    os.makedirs(rundir, exist_ok=True)
    run(os.path.join(OUT, "soundbox"), "--core", core, "--rom", os.path.join(OUT, "flagtest.sfc"),
        "--frames", str(2 * frame + 400), "--out", rundir)
    wram = open(os.path.join(rundir, "wram.bin"), "rb").read()
    made = (wram[testbss + 6] | wram[testbss + 7] << 8) // 8
    if made != ncmd:
        print("the test made %d of its %d commands in the frames run" % (made, ncmd))
        return 1
    log = [wram[0x10000 + 8 * k] for k in range(ncmd)]          # C, V; then the model after it
    want = [l.split() for l in flagmodel.psgref("\n".join(script) + "\n", os.path.join(OUT, "voices.bin"), ctx)
            if l.startswith("X ")]
    bad = 0
    for k, (w, g) in enumerate(zip(want, log)):
        c, v = int(w[2]), int(w[3])
        if (g & 1, g >> 1 & 1) != (c, v):
            if bad < 10:
                print("command %d ($%s): the decomp C %d V %d, native C %d V %d" % (k, w[1], c, v, g & 1, g >> 1 & 1))
            bad += 1
    print("%d commands (seed %d): %d differ" % (min(len(want), len(log)), seed, bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
