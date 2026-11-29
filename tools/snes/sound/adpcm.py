#!/usr/bin/env python3
"""adpcm.py -- the game's ADPCM as PCM: the cutscenes' voice lines as MSU-1 tracks, and measurements.

    python3 tools/snes/sound/adpcm.py streams [--base NAME] [--out DIR] [N...]
    python3 tools/snes/sound/adpcm.py voices

streams: AdpcmPlayFromDisc's records (AdpcmStreamRecords, $720D in the kernel, five bytes: the disc
address, then the sector count), which the scene scripts play with their PlayAdpcm command, each become
MSU-1 track 100 + N: NAME-(100+N).pcm, played once. The BIOS's ad_cplay plays them at rate $0E
(AdpcmPlayFromDisc's _DH), 32087.5 / (16 - 14) = 16043.75 Hz.

voices: the in-game voices (SoundVoicesFirst/Second in the sound driver block) and the ADPCM images
StageLoad loads for them, measured for the ruling SOUND.md asks for. Nothing is written.

The decoding is the CD unit's MSM5205: 4-bit OKI ADPCM, the high nibble of each byte first, a 12-bit
sample from $800 and step 0 at the play's start, its DAC's 10 bits; resampled to 44.1 kHz by a windowed
sinc below the source's Nyquist. The level is the CD unit's mix of ADPCM against CD audio (SOUND.md,
"Levels"): played at the same MSU-1 volume as the CD tracks.
"""
import argparse
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
KERNEL_SECTOR, KERNEL_BASE, TRACK_START = 0x43, 0x4000, 0xF32
STREAM_RECORDS, STREAMS = 0x720D, 7
ADPCM_RECORDS, ADPCM_IMAGES = 0x7135, 54
DRIVER_SECTOR, DRIVER_BASE = 0x4D, 0x8000
VOICES_FIRST, VOICES_SECOND = 0xB914, 0xBC44
STREAM_RATE = 0x0E
STREAM_TRACK = 100
STEPS = [16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
         157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
         1060, 1166, 1282, 1411, 1552]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]
LEVEL = 0.42735 * 65536 / 4096 * 2      # the ADPCM's 12-bit sample against a CD sample at the same volume
OUT_RATE = 44100


def rate_hz(code):
    return 32087.5 / (16 - (code & 0x0F))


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


def resample(xs, src, dst, taps=16):
    """Band-limited resampling: a Kaiser-windowed sinc (beta 6), cut off at 0.45 of the source rate,
    from a table of 1024 steps between source samples."""
    beta, cutoff, fine = 6.0, 0.45 * 2, 1024
    half = taps // 2
    i0b = bessel_i0(beta)
    table = []
    for i in range(2 * half * fine + 2):
        x = i / fine - half
        w = bessel_i0(beta * math.sqrt(max(0.0, 1 - (x / half) ** 2))) / i0b
        table.append(cutoff * sinc(cutoff * x) * w)
    n_out = int(len(xs) * dst / src)
    padded = [0] * half + list(xs) + [0] * (half + 1)
    out = []
    step = src / dst
    for k in range(n_out):
        t = k * step
        c = int(t)
        frac = t - c
        base = int((2 * half - 1 + frac) * fine + 0.5)  # x = t - j for the first tap, j = c - half + 1
        acc = 0.0
        p = c + 1
        for m in range(taps):
            acc += padded[p + m] * table[base - m * fine]
        out.append(acc)
    return out


def sinc(x):
    return 1.0 if x == 0 else math.sin(math.pi * x) / (math.pi * x)


def bessel_i0(x):
    s, term, k = 1.0, 1.0, 1
    while term > 1e-10 * s:
        term *= (x / (2 * k)) ** 2
        s += term
        k += 1
    return s


def kernel(data, a):
    return data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]


def streams(args, data):
    os.makedirs(args.out, exist_ok=True)
    for n in args.which or range(STREAMS):
        r = [kernel(data, STREAM_RECORDS + 5 * n + k) for k in range(5)]
        sector = (r[0] | r[1] << 8 | r[2] << 16) - TRACK_START
        count = r[3] | r[4] << 8
        raw = data[sector * 2048:(sector + count) * 2048]
        src = rate_hz(STREAM_RATE)
        pcm = resample(decode(raw), src, OUT_RATE)
        path = os.path.join(args.out, "%s-%d.pcm" % (args.base, STREAM_TRACK + n))
        with open(path, "wb") as f:
            f.write(b"MSU1" + struct.pack("<I", 0))
            frame = bytearray()
            for v in pcm:
                s = max(-32768, min(32767, round(v * LEVEL)))
                frame += struct.pack("<hh", s, s)
            f.write(frame)
        print("stream %d: sector $%04X, %d sectors, %.1f s at %.2f Hz -> %s"
              % (n, sector, count, count * 4096 / src, src, path))


def voices(data):
    drv = lambda a: data[DRIVER_SECTOR * 2048 + a - DRIVER_BASE]
    for name, base, first, n in (("first", VOICES_FIRST, 0x62, 136), ("second", VOICES_SECOND, 0x72, 34)):
        total = 0
        for i in range(n):
            e = [drv(base + 6 * i + k) for k in range(6)]
            length = e[3] | e[4] << 8
            total += length
        print("voices %s ($%02X-$%02X): %d entries, %d ADPCM bytes in all (%d samples; as BRR %d bytes)"
              % (name, first, first + n - 1, n, total, 2 * total, 2 * total * 9 // 16))
    sizes = set()
    for i in range(ADPCM_IMAGES):
        r = [kernel(data, ADPCM_RECORDS + 4 * i + k) for k in range(4)]
        sizes.add(r[3])
    print("ADPCM images: %d records, sector counts %s (64 KB of ADPCM memory each: 131072 samples, "
          "73728 bytes as BRR)" % (ADPCM_IMAGES, sorted(sizes)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("what", choices=("streams", "voices"))
    ap.add_argument("--base", default="rondo")
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "sound", "msu"))
    ap.add_argument("which", nargs="*", type=int)
    args = ap.parse_args()
    try:
        data = open(TRACK02, "rb").read()
    except OSError:
        sys.exit("adpcm: %s missing: run tools/rondo/disc.py first" % TRACK02)
    if args.what == "streams":
        streams(args, data)
    else:
        voices(data)


if __name__ == "__main__":
    main()
