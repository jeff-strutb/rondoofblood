#!/usr/bin/env python3
"""cover.py -- a schedule for the sound test cart that plays every sound effect and every piece of music in the
game's tables, for check.py to run against the decompilation's driver.

    python3 tools/snes/sound/test/cover.py        build/snes/sound/cover.inc (and cover.json)

From frame 20: each effect $01-$54 alone, until its sequence ends (flagmodel.py's durations, measured with the
decomp's own driver), the two that loop for ever ($2B, $42) for 300 frames, then a stop ($FF); the in-game voices
of the test's image: $65 (priority 0) cut off by $64 (16), and $72 (0) dropped while $73 (15) plays; then each piece
of music $55-$61 for 1,800 frames (30 s), ended by the stop-all ($FF, SoundStopAll's command). Inside the music:
the second balance table ($FD) and the first again ($FC) in $55, a pause in $56, the music's fade ($FE) in $57.
The test cart (test/main.s, assembled with COVER) posts the entries as the SA-1 would, one tick a frame.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOUND = os.path.dirname(HERE)
TOP = os.path.dirname(os.path.dirname(os.path.dirname(SOUND)))
OUT = os.environ.get("SND_OUT") or os.path.join(TOP, "build", "snes", "sound")
sys.path.insert(0, SOUND)
import flagmodel  # noqa: E402

MUSIC_FRAMES = 1800
LOOP_FRAMES = 300


def main():
    t = flagmodel.load_tables()
    items = []          # (frame, kind, value, note)
    f = 12
    items.append((f, "MB_VOICE_SET", 0x80, "the test's voices: image $0A, first set (context 0), a new image"))
    f = 20
    for c in range(1, 0x55):
        d = t["edur"].get(c)
        ticks = [x for x in (d or []) if x is not None and x < 0xFFFF]
        loops = d is None or any(x is None or x >= 0xFFFF for x in d)     # $FFFF: never ends
        items.append((f, "MB_SOUND", c, "effect $%02X" % c))
        if loops or not ticks:
            items.append((f + LOOP_FRAMES, "MB_SOUND", 0xFF, "the stop: $%02X loops" % c))
            f += LOOP_FRAMES + 10
        else:
            f += max(ticks) + 10
    v = f
    items += [(v, "MB_SOUND", 0x65, "voice $65 (priority 0)"),
              (v + 20, "MB_SOUND", 0x64, "voice $64 (16): $65 cut off"),
              (v + 200, "MB_SOUND", 0x73, "voice $73 (15)"),
              (v + 230, "MB_SOUND", 0x72, "voice $72 (0): dropped while $73 plays")]
    f = v + 600
    for m in range(0x55, 0x62):
        items.append((f, "MB_SOUND", m, "music $%02X" % m))
        if m == 0x55:
            items += [(f + 600, "MB_SOUND", 0xFD, "the second balance table"),
                      (f + 1200, "MB_SOUND", 0xFC, "the first again")]
        if m == 0x56:
            items += [(f + 600, "MB_TEST_PAUSE", 1, "paused"), (f + 660, "MB_TEST_PAUSE", 0, "on again")]
        if m == 0x57:
            items.append((f + 900, "MB_SOUND", 0xFE, "the music's fade"))
        items.append((f + MUSIC_FRAMES, "MB_SOUND", 0xFF, "the stop-all"))
        f += MUSIC_FRAMES + 10
    for fr, kind, val, note in list(items):  # the voices: as the SA-1's model posts them after the command
        if kind == "MB_SOUND" and 0x62 <= val <= 0xE9:
            items.append((fr, "MB_VOICE_PLAY", val, "(the model: the driver passes it on)"))
    items.sort(key=lambda x: x[0])
    if f >= 0xFFFF:
        sys.exit("cover: %d frames do not fit the schedule's 16 bits" % f)
    lines = ["; cover.inc -- made by tools/snes/sound/test/cover.py: every effect and piece of music", "SCHEDULE:"]
    for fr, kind, val, note in items:
        lines += ["    .word %d" % fr, "    .byte %s, $%02X      ; %s" % (kind, val, note)]
    lines.append("    .word $FFFF")
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, "cover.inc"), "w").write("\n".join(lines) + "\n")
    json.dump({"frames": f, "items": len(items), "voices_at": v}, open(os.path.join(OUT, "cover.json"), "w"))
    print("cover.inc: %d entries, %d frames (%.1f minutes); the voices from frame %d" % (len(items), f, f / 3606.0, v))


if __name__ == "__main__":
    main()
