#!/usr/bin/env python3
"""msu_tracks.py -- every audio track the game plays from its disc, as MSU-1 audio tracks.

    python3 tools/snes/sound/msu_tracks.py [--ref DIR] [--out DIR] [--force] [--list] [t0 t5 s2 ...]

Writes OUT/rondo-N.pcm for each track (default OUT build/snes, beside rondo.sfc and rondo.msu) and
OUT/sound/msu_tracks.csv, the table of which original track or stream is which MSU-1 track. Tokens pick tracks
(tN game CD track N, sN speech stream N); none given makes all 27. A file already the expected size is left
alone unless --force.

The disc is the Redump set tools/rondo/disc.py pins (cue sheet and .bin files in --ref, default
references/<the disc>); nothing is written into the repository.

What is made
  The game's 20 CD tracks. The game plays CD audio by its own track numbers: CdTrackTable ($7250 in the
  kernel, from disc sector $43 of data track 2) gives each one's start and end as BCD minutes, seconds and
  frames, and the card's cd_play plays that span, once (mode $42) or repeating from its start (mode $41;
  CdPlayOnce / CdPlayRepeat in asm/rondo/system/disc_load.s). Each span becomes MSU-1 track
  MSU_TRACK_BASE + t. Red Book audio is the MSU-1's format (44.1 kHz, 16-bit, stereo, little-endian), so the
  samples are the disc's, byte for byte. The loop point is sample 0, because the original's repeat starts the
  span again from its start, and every repeating play in the game is mode $41 (no other loop point exists
  in the code or the table).
  The 7 speech streams (AdpcmStreamRecords, $720D): MSU-1 tracks MSU_SPEECH_BASE + n. AdpcmPlayFromDisc streams
  them from the data track with the card's ad_cplay at rate $0E, 32087.5 / (16 - 14) = 16,043.75 Hz, once. The
  decoding is the CD unit's MSM5205: 4-bit OKI ADPCM, the high nibble of each byte first, a 12-bit sample from
  $800 and step 0 at the play's start, the DAC's 10 bits; resampled to 44.1 kHz by a Kaiser-windowed sinc (16
  taps, cut-off 0.45 of the source rate, a table of 2048 phases, each normalised to unit gain), and scaled so
  that at the volume the player gives them (MSU_FULL) they stand to the CD tracks as the CD unit's mix does:
  the ADPCM at 0.42735 of its 12-bit sample, in 16-bit units, against CD audio at 0.5 (Beetle PCE's mix, as the
  earlier attempt's SOUND.md section 6 states it; taken from there, not re-derived here).

The numbering, the volume and the player's constants are read from snes/sound/msu.inc.

Needs only the Python standard library. The speech takes about a minute (7 processes).
"""
import argparse
import array
import csv
import math
import multiprocessing
import operator
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
DISC_NAME = "Akumajou Dracula X - Chi no Rondo (Japan)"
RAW, USER, HEAD = 2352, 2048, 16
SYNC = b"\x00" + b"\xff" * 10 + b"\x00"

KERNEL_SECTOR, KERNEL_BASE = 0x43, 0x4000      # the kernel's overlay: disc sector $43 runs at $4000
CD_TRACK_TABLE = 0x7250                        # CdTrackTable: six bytes a game track
STREAM_RECORDS = 0x720D                        # AdpcmStreamRecords: five bytes a stream
OLD_CARD_SECTOR, OLD_CARD_BASE, OLD_CARD_RECORD = 0x23, 0x4000, 0x4498   # PlayCdTrack's six bytes
STREAM_RATE_CODE = 0x0E                        # AdpcmPlayFromDisc's _DH
SRC_HZ_NUM, SRC_HZ_DEN = 64175, 4              # 32087.5 / (16 - 14) = 16,043.75 Hz
DST_HZ = 44100

STEPS = [16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
         157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
         1060, 1166, 1282, 1411, 1552]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]
PHASES, TAPS = 2048, 16


def constants():
    """The NAME = value lines of snes/sound/msu.inc."""
    out = {}
    for line in open(os.path.join(TOP, "snes", "sound", "msu.inc"), encoding="ascii"):
        m = re.match(r"\s*(MSU_[A-Z_0-9]+)\s*=\s*(\$[0-9A-Fa-f]+|\d+)\b", line)
        if m:
            v = m.group(2)
            out[m.group(1)] = int(v[1:], 16) if v[0] == "$" else int(v)
    for name in ("MSU_GAME_TRACKS", "MSU_TRACK_BASE", "MSU_SPEECH_STREAMS", "MSU_SPEECH_BASE", "MSU_FULL",
                 "MSU_PC_TRACK_OLD_CARD"):
        if name not in out:
            sys.exit(f"msu_tracks: {name} is not in snes/sound/msu.inc")
    return out


def bcd(b):
    hi, lo = b >> 4, b & 15
    if hi > 9 or lo > 9:
        sys.exit(f"msu_tracks: ${b:02X} is not BCD (CdTrackTable)")
    return hi * 10 + lo


def msf_lba(m, s, f):
    return (bcd(m) * 60 + bcd(s)) * 75 + bcd(f) - 150


class Disc:
    """The cue sheet's files in order, each with the absolute LBA of its first sector."""

    def __init__(self, ref):
        self.ref = ref
        cue = os.path.join(ref, DISC_NAME + ".cue")
        if not os.path.exists(cue):
            sys.exit(f"msu_tracks: {cue} is missing")
        self.files = []     # (first LBA, sectors, path, track number, mode, index 01 offset)
        lba, cur = 0, None
        for line in open(cue, encoding="latin-1"):
            line = line.strip()
            m = re.match(r'FILE "(.+)" BINARY', line)
            if m:
                path = os.path.join(ref, m.group(1))
                size = os.path.getsize(path)
                if size % RAW:
                    sys.exit(f"msu_tracks: {path} is not a whole number of sectors")
                cur = {"lba": lba, "sectors": size // RAW, "path": path, "index": {}}
                lba += size // RAW
                self.files.append(cur)
                continue
            m = re.match(r"TRACK (\d+) (\S+)", line)
            if m:
                cur["track"], cur["mode"] = int(m.group(1)), m.group(2)
                continue
            m = re.match(r"INDEX (\d+) (\d+):(\d+):(\d+)", line)
            if m:
                a, b, c, d = (int(x) for x in m.groups())
                cur["index"][a] = (b * 60 + c) * 75 + d
        self.total = lba

    def locate(self, lba):
        for f in self.files:
            if f["lba"] <= lba < f["lba"] + f["sectors"]:
                return f
        sys.exit(f"msu_tracks: LBA {lba} is on no file of the disc")

    def track_of(self, lba):
        f = self.locate(lba)
        return f["track"]

    def copy_span(self, first, end, out):
        """Write the raw sectors first..end-1 (any files) to the open file `out`."""
        lba = first
        while lba < end:
            f = self.locate(lba)
            take = min(end, f["lba"] + f["sectors"]) - lba
            with open(f["path"], "rb") as src:
                src.seek((lba - f["lba"]) * RAW)
                left = take * RAW
                while left:
                    chunk = src.read(min(left, 1 << 22))
                    if not chunk:
                        sys.exit(f"msu_tracks: {f['path']} ends early")
                    out.write(chunk)
                    left -= len(chunk)
            lba += take

    def data_sector(self, lba):
        """The 2,048 user bytes of a MODE1 sector."""
        f = self.locate(lba)
        with open(f["path"], "rb") as src:
            src.seek((lba - f["lba"]) * RAW)
            raw = src.read(RAW)
        if raw[:12] != SYNC or raw[15] != 1:
            sys.exit(f"msu_tracks: LBA {lba} is not a MODE1 sector")
        return raw[HEAD:HEAD + USER]

    def data_sectors(self, lba, count):
        return b"".join(self.data_sector(lba + i) for i in range(count))


def data_track(disc):
    """The first LBA of data track 2's user data (its INDEX 01)."""
    for f in disc.files:
        if f["track"] == 2:
            return f["lba"] + f["index"][1]
    sys.exit("msu_tracks: the cue sheet has no track 2")


def read_tables(disc, k):
    t2 = data_track(disc)
    # the kernel's sector $43 runs at $4000; both tables are at $72xx, 0x3250 bytes (7 sectors) on
    kernel = disc.data_sectors(t2 + KERNEL_SECTOR, 16)
    at = lambda addr, n: kernel[addr - KERNEL_BASE:addr - KERNEL_BASE + n]
    tracks = []
    for t in range(k["MSU_GAME_TRACKS"]):
        e = at(CD_TRACK_TABLE + 6 * t, 6)
        first, end = msf_lba(*e[0:3]), msf_lba(*e[3:6])
        if not 0 <= first < end <= disc.total:
            sys.exit(f"msu_tracks: CdTrackTable entry {t} is {e.hex()}: not a span of the disc")
        tracks.append((first, end))
    streams = []
    for n in range(k["MSU_SPEECH_STREAMS"]):
        r = at(STREAM_RECORDS + 5 * n, 5)
        lba, count = r[0] | r[1] << 8 | r[2] << 16, r[3] | r[4] << 8
        if not (t2 <= lba and count and lba + count <= disc.total):
            sys.exit(f"msu_tracks: AdpcmStreamRecords {n} is {r.hex()}: not data of track 2")
        streams.append((lba, count))
    old = disc.data_sector(t2 + OLD_CARD_SECTOR)[OLD_CARD_RECORD - OLD_CARD_BASE:][:6]
    span = (msf_lba(*old[0:3]), msf_lba(*old[3:6]))
    if span != tracks[k["MSU_PC_TRACK_OLD_CARD"]]:
        sys.exit(f"msu_tracks: PlayCdTrack's record {old.hex()} is not game track {k['MSU_PC_TRACK_OLD_CARD']}'s")
    return tracks, streams


# ---- the speech ----

def decode(data):
    """MSM5205 4-bit ADPCM to signed samples (the DAC's 10 bits, in 12-bit units)."""
    sample, step, out = 0x800, 0, []
    for byte in data:
        for nib in (byte >> 4, byte & 15):
            s = STEPS[step]
            d = s >> 3
            if nib & 1:
                d += s >> 2
            if nib & 2:
                d += s >> 1
            if nib & 4:
                d += s
            sample = (sample + (-d if nib & 8 else d)) & 0xFFF
            step = max(0, min(48, step + INDEX[nib & 7]))
            out.append((sample & ~3) - 2048)
    return out


def bessel_i0(x):
    s, term, k = 1.0, 1.0, 1
    while term > 1e-12 * s:
        term *= (x / (2 * k)) ** 2
        s += term
        k += 1
    return s


def kernel_table(gain):
    """PHASES lists of TAPS coefficients: for a phase p the taps weigh the samples c-7 .. c+8 around the output
    time c + p / PHASES. Kaiser-windowed sinc (beta 6) cut at 0.45 of the source rate, each phase's sum
    set to `gain`."""
    beta, cutoff, half = 6.0, 0.9, TAPS // 2
    i0b = bessel_i0(beta)
    table = []
    for p in range(PHASES):
        frac = p / PHASES
        row = []
        for m in range(TAPS):
            x = frac + (half - 1) - m
            sinc = 1.0 if x == 0 else math.sin(math.pi * cutoff * x) / (math.pi * cutoff * x)
            w = bessel_i0(beta * math.sqrt(max(0.0, 1 - (x / half) ** 2))) / i0b
            row.append(cutoff * sinc * w)
        total = sum(row)
        table.append([v * gain / total for v in row])
    return table


def resample(xs, gain):
    """xs (16,043.75 Hz) to 44,100 Hz; output k is at source time k * 64175 / 176400."""
    table = kernel_table(gain)
    half = TAPS // 2
    padded = [0] * (half - 1) + list(xs) + [0] * (TAPS + 1)
    n_out = len(xs) * 176400 // 64175
    out = array.array("h", bytes(2 * n_out))
    mul = operator.mul
    c, rem = 0, 0
    lo, hi = -32768, 32767
    for k in range(n_out):
        p = (rem * PHASES + 88200) // 176400
        cc = c
        if p == PHASES:
            p, cc = 0, c + 1
        v = round(sum(map(mul, padded[cc:cc + TAPS], table[p])))
        out[k] = lo if v < lo else hi if v > hi else v
        rem += 64175
        if rem >= 176400:
            rem -= 176400
            c += 1
    return out


def speech_size(count):
    return 8 + 4 * (count * 4096 * 176400 // 64175)


def make_speech(job):
    ref, n, lba, count, path, full = job
    disc = Disc(ref)
    pcm = resample(decode(disc.data_sectors(lba, count)), gain(full))
    stereo = array.array("h", bytes(4 * len(pcm)))
    stereo[0::2] = pcm
    stereo[1::2] = pcm
    if sys.byteorder != "little":
        stereo.byteswap()
    with open(path, "wb") as f:
        f.write(b"MSU1" + struct.pack("<I", 0))
        stereo.tofile(f)
    return n, os.path.getsize(path)


def gain(full):
    """The scale from a 12-bit ADPCM sample to a 16-bit MSU-1 sample: the CD unit mixes ADPCM at 0.42735 of its
    12-bit sample in 16-bit units (x 16), and the MSU-1 at volume `full` passes full/255 of what is stored."""
    return 0.42735 * 16 * 255 / full


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--ref", default=os.path.join(TOP, "references", DISC_NAME))
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes"))
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--list", action="store_true", help="print the table; write nothing")
    ap.add_argument("which", nargs="*", help="tN (game CD track N), sN (speech stream N); none: all")
    args = ap.parse_args()
    k = constants()
    disc = Disc(args.ref)
    tracks, streams = read_tables(disc, k)

    want = set(args.which)
    for w in want:
        if not re.fullmatch(r"[ts]\d+", w):
            sys.exit(f"msu_tracks: {w}: not tN or sN")
    pick = lambda tag, i: not want or f"{tag}{i}" in want

    rows = []
    for t, (first, end) in enumerate(tracks):
        rows.append({"kind": "cd", "id": t, "msu": k["MSU_TRACK_BASE"] + t, "first": first, "end": end,
                     "disc_track": disc.track_of(first), "bytes": 8 + (end - first) * RAW,
                     "seconds": (end - first) / 75})
    for n, (lba, count) in enumerate(streams):
        rows.append({"kind": "speech", "id": n, "msu": k["MSU_SPEECH_BASE"] + n, "first": lba, "end": lba + count,
                     "disc_track": 2, "bytes": speech_size(count), "seconds": count * 4096 * 4 / SRC_HZ_NUM})
    seen = {}
    for r in rows:
        if r["msu"] in seen:
            sys.exit(f"msu_tracks: MSU-1 track {r['msu']} is both {seen[r['msu']]} and {r['kind']} {r['id']}")
        seen[r["msu"]] = f"{r['kind']} {r['id']}"

    print(f"{'kind':6} {'id':>2} {'msu':>3} {'disc':>4} {'first LBA':>9} {'end LBA':>9} {'seconds':>8} {'bytes':>11}")
    for r in rows:
        print(f"{r['kind']:6} {r['id']:>2} {r['msu']:>3} {r['disc_track']:>4} {r['first']:>9} {r['end']:>9} "
              f"{r['seconds']:>8.1f} {r['bytes']:>11,}")
    print(f"total {sum(r['bytes'] for r in rows):,} bytes in {len(rows)} tracks")
    if args.list:
        return

    sound = os.path.join(args.out, "sound")
    os.makedirs(sound, exist_ok=True)
    with open(os.path.join(sound, "msu_tracks.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["kind", "original_id", "msu_track", "file", "disc_track", "first_lba", "end_lba",
                    "loop_sample", "bytes"])
        for r in rows:
            w.writerow([r["kind"], r["id"], r["msu"], f"rondo-{r['msu']}.pcm", r["disc_track"], r["first"], r["end"],
                        0, r["bytes"]])

    jobs = []
    for r in rows:
        path = os.path.join(args.out, f"rondo-{r['msu']}.pcm")
        tag = "t" if r["kind"] == "cd" else "s"
        if not pick(tag, r["id"]):
            continue
        if not args.force and os.path.exists(path) and os.path.getsize(path) == r["bytes"]:
            with open(path, "rb") as f:
                if f.read(8) == b"MSU1" + struct.pack("<I", 0):
                    print(f"{os.path.basename(path)}: already made")
                    continue
        if r["kind"] == "cd":
            with open(path, "wb") as f:
                f.write(b"MSU1" + struct.pack("<I", 0))
                disc.copy_span(r["first"], r["end"], f)
            if os.path.getsize(path) != r["bytes"]:
                sys.exit(f"msu_tracks: {path} is {os.path.getsize(path)} bytes, expected {r['bytes']}")
            print(f"{os.path.basename(path)}: game track {r['id']}, {r['seconds']:.1f} s")
        else:
            jobs.append((args.ref, r["id"], r["first"], r["end"] - r["first"], path, k["MSU_FULL"]))
    if jobs:
        with multiprocessing.Pool(min(len(jobs), os.cpu_count() or 1)) as pool:
            for n, size in pool.imap_unordered(make_speech, jobs):
                want_size = speech_size(streams[n][1])
                if size != want_size:
                    sys.exit(f"msu_tracks: speech stream {n} is {size} bytes, expected {want_size}")
                print(f"rondo-{k['MSU_SPEECH_BASE'] + n}.pcm: speech stream {n}, {streams[n][1]} sectors")


if __name__ == "__main__":
    main()
