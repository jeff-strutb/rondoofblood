#!/usr/bin/env python3
"""msu.py -- the game's CD audio as MSU-1 tracks, from the disc's own audio sectors.

    python3 tools/snes/sound/msu.py [--ref DIR] [--base NAME] [--out DIR] [TRACK...]

The game plays CD audio by its own track numbers: CdTrackTable ($7250 in the kernel, six bytes a track)
gives each one's start and end as minutes, seconds and frames (BCD), and the BIOS plays that span, once
(mode $42) or repeating from its start (mode $41). Each span becomes MSU-1 track (game track + 1):
NAME-N.pcm, "MSU1", a 32-bit loop point (sample 0: a repeat starts over, as the BIOS's does), then the
span's samples. Red Book audio is already the MSU-1's format (44.1 kHz, 16-bit, stereo, little-endian),
so the samples are the disc's, byte for byte.

TRACK numbers the game's tracks (0-19); none given, all twenty. The disc is the Redump set the decomp
pins (tools/rondo/disc.py), its cue sheet and .bin files in --ref (default: references/<the disc>).
Output: --out (default build/snes/sound/msu), never the repository. NAME.msu, the MSU-1's data file, is
written empty if it is not there: the core needs one to enable the MSU-1 (SOUND.md, "MSU-1 files").
"""
import argparse
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
DISC_NAME = "Akumajou Dracula X - Chi no Rondo (Japan)"
TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
KERNEL_SECTOR, KERNEL_BASE = 0x43, 0x4000
CD_TRACK_TABLE, TRACKS = 0x7250, 20
RAW = 2352


def bcd(b):
    return (b >> 4) * 10 + (b & 15)


def msf_lba(m, s, f):
    return (bcd(m) * 60 + bcd(s)) * 75 + bcd(f) - 150


def track_table():
    data = open(TRACK02, "rb").read()
    at = KERNEL_SECTOR * 2048 + CD_TRACK_TABLE - KERNEL_BASE
    out = []
    for t in range(TRACKS):
        e = data[at + 6 * t:at + 6 * t + 6]
        out.append((msf_lba(*e[0:3]), msf_lba(*e[3:6])))
    return out


def cue_files(ref):
    """The disc's .bin files in order, each with the absolute LBA of its first sector."""
    cue = os.path.join(ref, DISC_NAME + ".cue")
    files, lba = [], 0
    for line in open(cue, encoding="latin-1"):
        m = re.match(r'\s*FILE "(.*)" BINARY', line)
        if m:
            path = os.path.join(ref, m.group(1))
            sectors = os.path.getsize(path) // RAW
            files.append((lba, sectors, path))
            lba += sectors
    return files


def msu_track(t):
    """The MSU-1 track the game's CD track t is (the cart asks for it by this number: sndgame.py's table)."""
    return t + 1


def read_span(files, first, end):
    out = bytearray()
    lba = first
    while lba < end:
        for start, count, path in files:
            if start <= lba < start + count:
                take = min(end, start + count) - lba
                with open(path, "rb") as f:
                    f.seek((lba - start) * RAW)
                    out += f.read(take * RAW)
                lba += take
                break
        else:
            sys.exit("msu: LBA %d is on no file of the disc" % lba)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ref", default=os.path.join(TOP, "references", DISC_NAME))
    ap.add_argument("--base", default="rondo")
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "sound", "msu"))
    ap.add_argument("tracks", nargs="*", type=int)
    args = ap.parse_args()
    table = track_table()
    files = cue_files(args.ref)
    os.makedirs(args.out, exist_ok=True)
    for t in args.tracks or range(TRACKS):
        first, end = table[t]
        pcm = read_span(files, first, end)
        path = os.path.join(args.out, "%s-%d.pcm" % (args.base, msu_track(t)))
        with open(path, "wb") as f:
            f.write(b"MSU1" + struct.pack("<I", 0))
            f.write(pcm)
        print("track %2d: LBA %6d-%6d, %7.2f s -> %s" % (t, first, end, (end - first) / 75, path))
    data = os.path.join(args.out, args.base + ".msu")
    if not os.path.exists(data):
        open(data, "wb").close()


if __name__ == "__main__":
    main()
