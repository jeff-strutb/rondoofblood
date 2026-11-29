#!/usr/bin/env python3
"""sndgame.py -- the tables the SA-1's native sound, CD and voice calls and the hand-ported routines that call
them read (native/snd.s, native/sndgame.s), made at build time from the disc and the converters' numbering.

    python3 tools/snes/sound/sndgame.py        build/snes/sound/sndgame.bin

Layout (all bytes):
    +0    20   the MSU-1 track of each of the game's CD tracks (msu.py's numbering)
    +20    8   the MSU-1 track of each voice line, AdpcmStreamRecords 0-6 (adpcm.py's), then 0
    +28   35   FlyInAndAnnounce025B's tables ($B44E-$B470 in stage 0's object overlay 025B): X low, Y low, X
               high, Y high, X speed, Y speed, frames of flight, five each by its argument
    +63    6   RichterInvincibleScripts ($B792, Richter's overlay 01BB)
    +69    6   RichterInvincibleMarks ($B798)
(The in-game voices' context of an ADPCM image is the SA-1 sound model's own table, soundcall.bin.)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
import adpcm  # noqa: E402
import msu  # noqa: E402

OUT = os.environ.get("SND_OUT") or os.path.join(TOP, "build", "snes", "sound")
TRACK = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")


def overlay(disc, sector, base, a, n):
    """n bytes at run address a of the overlay whose sector runs at base."""
    at = sector * 2048 + a - base
    return disc[at:at + n]


def main():
    disc = open(TRACK, "rb").read()
    out = bytearray()
    out += bytes(msu.msu_track(t) for t in range(msu.TRACKS))
    out += bytes(adpcm.STREAM_TRACK + n for n in range(adpcm.STREAMS)) + bytes(8 - adpcm.STREAMS)
    out += overlay(disc, 0x25B, 0xB000, 0xB44E, 35)
    out += overlay(disc, 0x1BB, 0xB000, 0xB792, 6)
    out += overlay(disc, 0x1BB, 0xB000, 0xB798, 6)
    assert len(out) == 75
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, "sndgame.bin"), "wb").write(out)
    print("sndgame.bin: %d bytes; tracks %s; lines %s; marks %s, scripts %s" % (
        len(out), list(out[:20]), list(out[20:27]), out[69:75].hex(), out[63:69].hex()))


if __name__ == "__main__":
    main()
