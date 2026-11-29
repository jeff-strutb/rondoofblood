#!/usr/bin/env python3
"""sounddata.py -- the SPC700 driver's RAM image, built from the disc's own bytes.

    python3 tools/snes/sound/sounddata.py        build/snes/sound/spc.img, spc.json

Reads build/rondo/disc/track02.bin (tools/rondo/disc.py makes it) and the assembled driver,
build/snes/sound/driver.bin (asar, tools/snes/sound/build.sh). Nothing here is game data in the
repository: the image is built into build/.

What goes into SPC RAM (docs/rondo/snes/SOUND.md, "SPC RAM"):
  $0600  the driver's code
  $1E00  WAVESRC, GAINTAB, VOLTAB, ATTNIB, NOISEP: the output stage's tables
  $2000  the S-DSP's sample directory
  $2400  PITCHTAB: by the PSG's 12-bit period, the S-DSP pitch and the waveform's form
  $4400  the waveforms as BRR, four forms each
  $87AC-$B913, $BD10  the game's sound tables and sequences, at the driver block's own addresses
  $BD20  the noise sample: the PSG's noise generator's output as BRR

The driver block is sectors $4D-$56 of the data track at $8000-$CFFF (banks $75-$77): the routine tags
(004D:5F1 is run at 75:85F1) place it.
"""
import cmath
import json
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
TRACK = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
OUT = os.path.join(TOP, "build", "snes", "sound")
DRIVER = os.path.join(OUT, "driver.bin")

SECTOR = 2048
DRIVER_SECTOR, DRIVER_BASE, DRIVER_SIZE = 0x4D, 0x8000, 0x5000

# the game's tables (src/rondo/include/ram.h) and how many bytes the driver reads of each
SoundBalances, SoundOffsetTable, SoundAttackPresets, SoundRatePresets = 0x87AC, 0x88BF, 0x8D31, 0x8D51
SoundPeriods, SoundModulationTable, SoundCommandLengths = 0x8F8E, 0x908E, 0xB7A2
SoundEffectTable, SoundMusicTable, SoundWaves = 0xB7FB, 0xB8FA, 0xBD11
EFFECTS, MUSIC_FIRST, MUSIC_COUNT = 0x55, 0x55, 13
NULL_SEQUENCE = 0xBD10          # an $FF the music lists point their unused channels at
TABLES = [
    (SoundBalances, 32), (SoundOffsetTable, 64), (SoundAttackPresets, 32), (SoundRatePresets, 10),
    (SoundPeriods, 256), (SoundModulationTable, 257), (SoundCommandLengths, 32),
    (SoundEffectTable, 3 * EFFECTS), (SoundMusicTable, 2 * MUSIC_COUNT),
]

# SPC RAM (driver.asm's equates)
CODE, WAVESRC, GAINTAB, VOLTAB, ATTNIB, NOISEP = 0x0600, 0x1E00, 0x1F00, 0x1F20, 0x1F60, 0x1F70
DIR, PITCHTAB, WAVES, NOISE = 0x2000, 0x2400, 0x4400, 0xBD20
NOISESRC = 0xFF
VOICESRC, RING, RING_LEN = 0xFE, 0x4A00, 900 * 9    # the in-game voice's stream (driver.asm)
NOISE_SAMPLES = 28672           # 1792 BRR blocks: the room above the game's data, below the IPL ROM
SPC_END = 0xFFC0

# levels (SOUND.md, "Levels"): a waveform's full swing, +-31 in the PSG's centred units, is +-7168 here;
# VOL 85 and GAIN 127 for a voice at full volume; MVOL 97 in driver.asm.
UNIT = 7168 / 31
GAIN_FULL, VOL_FULL = 127, 85

# the PSG's clock and the S-DSP's sample rate
PSG_CLOCK = 3579545.4545        # the HuC6280's 21.477 MHz / 6
DSP_RATE = 32000.0
SCALE_TAB = [0x00, 0x03, 0x05, 0x07, 0x09, 0x0B, 0x0D, 0x0F, 0x10, 0x13, 0x15, 0x17, 0x19, 0x1B, 0x1D, 0x1F]
FORMS = (32, 16, 8, 4)          # samples a cycle; the form number is the index
FORM_SAMPLES = (32, 16, 16, 16)
EMPHASIS_LIMIT = 1.0         # off: measured, the emphasis costs the BRR more than it gives (SOUND.md)

# The S-DSP's interpolation table (its gaussian; the hardware's 512 values, as bsnes and blargg's
# SPC_DSP have them), for the emphasis that undoes its loss of treble on the waveforms.
GAUSS = [
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2,
    2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5, 5,
    6, 6, 6, 6, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10,
    11, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 15, 16, 16, 17, 17,
    18, 19, 19, 20, 20, 21, 21, 22, 23, 23, 24, 24, 25, 26, 27, 27,
    28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 36, 36, 37, 38, 39, 40,
    41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56,
    58, 59, 60, 61, 62, 64, 65, 66, 67, 69, 70, 71, 73, 74, 76, 77,
    78, 80, 81, 83, 84, 86, 87, 89, 90, 92, 94, 95, 97, 99, 100, 102,
    104, 106, 107, 109, 111, 113, 115, 117, 118, 120, 122, 124, 126, 128, 130, 132,
    134, 137, 139, 141, 143, 145, 147, 150, 152, 154, 156, 159, 161, 163, 166, 168,
    171, 173, 175, 178, 180, 183, 186, 188, 191, 193, 196, 199, 201, 204, 207, 210,
    212, 215, 218, 221, 224, 227, 230, 233, 236, 239, 242, 245, 248, 251, 254, 257,
    260, 263, 267, 270, 273, 276, 280, 283, 286, 290, 293, 297, 300, 304, 307, 311,
    314, 318, 321, 325, 328, 332, 336, 339, 343, 347, 351, 354, 358, 362, 366, 370,
    374, 378, 381, 385, 389, 393, 397, 401, 405, 410, 414, 418, 422, 426, 430, 434,
    439, 443, 447, 451, 456, 460, 464, 469, 473, 477, 482, 486, 491, 495, 499, 504,
    508, 513, 517, 522, 527, 531, 536, 540, 545, 550, 554, 559, 563, 568, 573, 577,
    582, 587, 592, 596, 601, 606, 611, 615, 620, 625, 630, 635, 640, 644, 649, 654,
    659, 664, 669, 674, 678, 683, 688, 693, 698, 703, 708, 713, 718, 723, 728, 732,
    737, 742, 747, 752, 757, 762, 767, 772, 777, 782, 787, 792, 797, 802, 806, 811,
    816, 821, 826, 831, 836, 841, 846, 851, 855, 860, 865, 870, 875, 880, 884, 889,
    894, 899, 904, 908, 913, 918, 923, 927, 932, 937, 941, 946, 951, 955, 960, 965,
    969, 974, 978, 983, 988, 992, 997, 1001, 1005, 1010, 1014, 1019, 1023, 1027, 1032, 1036,
    1040, 1045, 1049, 1053, 1057, 1061, 1066, 1070, 1074, 1078, 1082, 1086, 1090, 1094, 1098, 1102,
    1106, 1109, 1113, 1117, 1121, 1125, 1128, 1132, 1136, 1139, 1143, 1146, 1150, 1153, 1157, 1160,
    1164, 1167, 1170, 1174, 1177, 1180, 1183, 1186, 1190, 1193, 1196, 1199, 1202, 1205, 1207, 1210,
    1213, 1216, 1219, 1221, 1224, 1227, 1229, 1232, 1234, 1237, 1239, 1241, 1244, 1246, 1248, 1251,
    1253, 1255, 1257, 1259, 1261, 1263, 1265, 1267, 1269, 1270, 1272, 1274, 1275, 1277, 1279, 1280,
    1282, 1283, 1284, 1286, 1287, 1288, 1290, 1291, 1292, 1293, 1294, 1295, 1296, 1297, 1297, 1298,
    1299, 1300, 1300, 1301, 1302, 1302, 1303, 1303, 1303, 1304, 1304, 1304, 1304, 1304, 1305, 1305,
]


def disc():
    try:
        data = open(TRACK, "rb").read()
    except OSError:
        sys.exit("sounddata: %s missing: run tools/rondo/disc.py first" % TRACK)
    block = data[DRIVER_SECTOR * SECTOR:DRIVER_SECTOR * SECTOR + DRIVER_SIZE]
    if len(block) != DRIVER_SIZE:
        sys.exit("sounddata: the driver block is not in %s" % TRACK)
    return block


class Block:
    def __init__(self, data):
        self.data = data

    def __getitem__(self, a):
        if not DRIVER_BASE <= a < DRIVER_BASE + DRIVER_SIZE:
            raise IndexError("$%04X is outside the driver block" % a)
        return self.data[a - DRIVER_BASE]

    def word(self, a):
        return self[a] | self[a + 1] << 8


# ------------------------------------------------------------------------------------------ sequences
def command_length(lengths, b):
    """Argument bytes after a sequence command, as SoundCommandLength counts them."""
    if (b & 0x7F) < 0x60:
        return 0 if b >= 0x80 else 1
    if b < 0xE0:
        return 0
    return lengths[b - 0xE0]


def walk(blk, report):
    """Every byte of every sequence the effects and the music reach; the waveforms they load; checks."""
    lengths = [blk[SoundCommandLengths + i] for i in range(32)]
    starts = []
    for c in range(1, EFFECTS):
        starts.append(("effect $%02X" % c, blk.word(SoundEffectTable + 3 * c + 1), c >= 0x3D))
    lists = []
    for i in range(MUSIC_COUNT):
        m = blk.word(SoundMusicTable + 2 * i)
        lists.append(m)
        for k in range(6):
            starts.append(("music $%02X ch %d" % (MUSIC_FIRST + i, k), blk.word(m + 2 * k), False))
    seen = set()
    waves = set()
    patches = {}
    odd = []
    todo = []
    for name, a, paired in starts:
        # an effect's entry points at its sequence's address (SoundReadPair), a paired effect's at two
        if paired:
            todo.append((name + " (6)", blk.word(a)))
            todo.append((name + " (7)", blk.word(a + 2)))
            seen.update(range(a, a + 4))
        elif name.startswith("effect"):
            todo.append((name, blk.word(a)))
            seen.update(range(a, a + 2))
        else:
            todo.append((name, a))
    while todo:
        name, a = todo.pop()
        while a not in seen:
            b = blk[a]
            n = command_length(lengths, b)
            args = [blk[a + 1 + k] for k in range(n)]
            seen.update(range(a, a + 1 + n))
            if b == 0xE2 and args[0] != 0xFF:
                waves.add(args[0])
            if b == 0xE3 and args[0] > 15:
                odd.append("%s: pan $%02X at $%04X reads past the 16 balances" % (name, args[0], a))
            if b == 0xF8 and args[1] > 15:
                odd.append("%s: pan slide to $%02X at $%04X" % (name, args[1], a))
            if b == 0xFA and (args[0] > 15 or args[1] > 99):
                odd.append("%s: envelope %s at $%04X reads past its presets" % (name, args, a))
            nxt = a + 1 + n
            if b in (0xFD, 0xFE):
                t = args[0] | args[1] << 8
                if not DRIVER_BASE <= t < DRIVER_BASE + DRIVER_SIZE:
                    patches[a + 1] = NULL_SEQUENCE
                    report.append("%s: $%02X at $%04X goes to $%04X, outside the driver block (work RAM "
                                  "on the PC Engine); sent to the $FF at $%04X" % (name, b, a, t, NULL_SEQUENCE))
                else:
                    todo.append((name, t))
            a = nxt
            if b in (0xFD, 0xFF):
                break
    for m in lists:
        seen.update(range(m, m + 12))
    report.extend(odd)
    return seen, waves, patches


# ------------------------------------------------------------------------------------------ BRR
def clamp16(v):
    return max(-32768, min(32767, v))


def to16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def brr_sample(nib, shift, filt, p1, p2):
    """One BRR sample as the S-DSP decodes it (blargg's SPC_DSP, as bsnes runs it). p1, p2: the last two."""
    s = nib if nib < 8 else nib - 16
    s = (s << shift) >> 1
    if shift >= 0xD:
        s = -0x800 if s < 0 else 0
    q2 = p2 >> 1
    if filt >= 2:
        s += p1
        s -= q2
        if filt == 2:
            s += q2 >> 4
            s += (p1 * -3) >> 6
        else:
            s += (p1 * -13) >> 7
            s += (q2 * 3) >> 4
    elif filt == 1:
        s += p1 >> 1
        s += (-p1) >> 5
    s = clamp16(s)
    return to16(s * 2)


def brr_block(target, p1, p2):
    """The block of 16 samples nearest the target, from history p1 (last) and p2; (header, nibbles, out)."""
    best = None
    for filt in range(4):
        for shift in range(13):
            h1, h2, err, nibs, out = p1, p2, 0.0, [], []
            for t in target:
                bn, bs, be = 0, 0, None
                for nib in range(16):
                    s = brr_sample(nib, shift, filt, h1, h2)
                    e = (s - t) ** 2
                    if be is None or e < be:
                        bn, bs, be = nib, s, e
                nibs.append(bn)
                out.append(bs)
                err += be
                h1, h2 = bs, h1
                if best is not None and err >= best[0]:
                    break
            if best is None or err < best[0]:
                best = (err, shift << 4 | filt << 2, nibs, out)
    return best[1], best[2], best[3]


def brr_loop(samples):
    """A looping BRR sample of the samples given (a multiple of 16): its bytes, and what it plays."""
    blocks = len(samples) // 16
    tail = (0, 0)
    for _ in range(6):      # the history at the loop's start is its own end: settle it
        h1, h2 = tail
        coded = []
        out = []
        for b in range(blocks):
            hdr, nibs, dec = brr_block(samples[16 * b:16 * b + 16], h1, h2)
            coded.append((hdr, nibs))
            out.extend(dec)
            h1, h2 = dec[-1], dec[-2]
        if (h1, h2) == tail:
            break
        tail = (h1, h2)
    raw = bytearray()
    for b, (hdr, nibs) in enumerate(coded):
        flags = 0x03 if b == blocks - 1 else 0x00   # the last block: end, loop
        raw.append(hdr | flags)
        for k in range(0, 16, 2):
            raw.append(nibs[k] << 4 | nibs[k + 1])
    return bytes(raw), out


def gauss_response(nu):
    """The S-DSP interpolation's gain for a sinusoid of nu cycles a sample, averaged over its 256 offsets."""
    total = 0.0
    for off in range(256):
        taps = (GAUSS[255 - off], GAUSS[511 - off], GAUSS[256 + off], GAUSS[off])
        z = sum(t / 2048.0 * cmath.exp(-2j * math.pi * nu * j) for j, t in enumerate(taps))
        total += abs(z)
    return total / 256


def wave_forms(wave):
    """The four forms of a 32-sample PSG waveform (0-31 each): 32, 16, 8 and 4 samples a cycle, each
    holding the harmonics below its own Nyquist (the 32's all of them), with the interpolation's treble
    loss undone up to EMPHASIS_LIMIT."""
    c = [2 * w - 31 for w in wave]          # centred: the PSG's 0-31 is 0-62 in its DAC's steps
    spec = [sum(c[n] * cmath.exp(-2j * math.pi * k * n / 32) for n in range(32)) / 32 for k in range(32)]
    forms = []
    for f, per in enumerate(FORMS):
        count = FORM_SAMPLES[f]
        keep = []
        for k in range(32):
            kk = k if k <= 16 else k - 32       # signed harmonic
            if per == 32 or abs(kk) < per // 2:
                g = 1.0 if kk == 0 else min(EMPHASIS_LIMIT, 1.0 / gauss_response(abs(kk) / per))
                keep.append((kk, spec[k] * g))
        xs = []
        for m in range(count):
            v = sum(z * cmath.exp(2j * math.pi * kk * m / per) for kk, z in keep)
            xs.append(v.real * UNIT)
        forms.append(xs)
    return forms


def psg_noise(count):
    """The PSG's noise: its 18-bit LFSR (taps 0, 1, 11, 12 and 17) from 1, one output a shift."""
    lfsr, out = 1, []
    for _ in range(count):
        bit = (lfsr ^ lfsr >> 1 ^ lfsr >> 11 ^ lfsr >> 12 ^ lfsr >> 17) & 1
        lfsr = lfsr >> 1 | bit << 17
        out.append(lfsr & 1)
    return out


# ------------------------------------------------------------------------------------------ tables
def pitch_entry(value):
    """PITCHTAB's word for a 12-bit PSG period: form << 14 | S-DSP pitch, 0 when it cannot sound."""
    period = value or 4096
    freq = PSG_CLOCK / (32 * period)
    for f, per in enumerate(FORMS):
        if per * freq <= DSP_RATE:              # the form's sample rate within the S-DSP's: no aliasing
            break
    else:
        f, per = 3, 4
        if freq >= DSP_RATE / 2:                # a tone the S-DSP's output cannot carry
            return 0
    p = round(per * freq * 4096 / DSP_RATE)
    if p > 0x3FFF:
        return 0
    return f << 14 | p


def noise_pitch(n):
    shifts = PSG_CLOCK / (32 if n == 31 else (31 - n) * 64)    # LFSR shifts a second
    return min(0x3FFF, round(shifts * 4096 / DSP_RATE))


def main():
    report = []
    blk = Block(disc())
    seen, waves, patches = walk(blk, report)
    if blk[NULL_SEQUENCE] != 0xFF:
        sys.exit("sounddata: $%04X is not the $FF the music lists use" % NULL_SEQUENCE)

    # the game's data at its own addresses
    data = {}
    for a, n in TABLES:
        for i in range(n):
            data[a + i] = blk[a + i]
    for a in seen:
        data[a] = blk[a]
    for a, t in patches.items():
        data[a], data[a + 1] = t & 0xFF, t >> 8
    data[NULL_SEQUENCE] = 0xFF
    lo, hi = min(data), max(data)

    # waveforms: four forms each
    waves = sorted(waves)
    if len(waves) * 4 > 0xFF:
        sys.exit("sounddata: %d waveforms do not fit the sample numbers" % len(waves))
    wavesrc = bytearray([0xFF] * 256)
    directory = bytearray(1024)
    brr = bytearray()
    errors = {}
    for j, w in enumerate(waves):
        samples = [blk[SoundWaves + 32 * w + i] & 0x1F for i in range(32)]
        wavesrc[w] = 4 * j
        worst = 0.0
        for f, xs in enumerate(wave_forms(samples)):
            raw, played = brr_loop(xs)
            at = WAVES + len(brr)
            brr += raw
            struct.pack_into("<HH", directory, 4 * (4 * j + f), at, at)
            worst = max(worst, max(abs(p - x) for p, x in zip(played, xs)) / UNIT / 2)
        errors["%d" % w] = round(worst, 3)
    if WAVES + len(brr) > lo:
        sys.exit("sounddata: the waveforms run into the game's data at $%04X" % lo)

    # the noise: +-31 exactly (nibble 7 at shift 10, no filter)
    bits = psg_noise(NOISE_SAMPLES)
    noise = bytearray()
    for b in range(NOISE_SAMPLES // 16):
        flags = 0x03 if b == NOISE_SAMPLES // 16 - 1 else 0x00
        noise.append(0xA0 | flags)
        for k in range(0, 16, 2):
            n0 = 0x7 if bits[16 * b + k] else 0x9
            n1 = 0x7 if bits[16 * b + k + 1] else 0x9
            noise.append(n0 << 4 | n1)
    struct.pack_into("<HH", directory, 4 * NOISESRC, NOISE, NOISE)
    struct.pack_into("<HH", directory, 4 * VOICESRC, RING, RING)
    if WAVES + len(brr) > RING or RING + RING_LEN > lo:
        sys.exit("sounddata: the voice ring at $%04X does not fit" % RING)
    if NOISE + len(noise) > SPC_END or NOISE <= hi:
        sys.exit("sounddata: the noise sample does not fit at $%04X" % NOISE)

    gaintab = bytes(round(GAIN_FULL * 2 ** (-a / 4)) for a in range(32))
    voltab = bytes(round(VOL_FULL * 2 ** (-b / 4)) for b in range(64))
    attnib = bytes(31 - s for s in SCALE_TAB)
    noisep = b"".join(struct.pack("<H", noise_pitch(n)) for n in range(32))
    pitchtab = b"".join(struct.pack("<H", pitch_entry(v)) for v in range(4096))

    try:
        code = open(DRIVER, "rb").read()
    except OSError:
        sys.exit("sounddata: %s missing: assemble the driver first (build.sh)" % DRIVER)
    if CODE + len(code) > WAVESRC:
        sys.exit("sounddata: the driver's code overruns $%04X" % WAVESRC)

    blocks = [(CODE, code), (WAVESRC, bytes(wavesrc)), (GAINTAB, gaintab), (VOLTAB, voltab),
              (ATTNIB, attnib), (NOISEP, noisep), (DIR, bytes(directory)), (PITCHTAB, pitchtab),
              (WAVES, bytes(brr)), (NOISE, bytes(noise))]
    # the game's data in runs, gaps under 16 bytes filled with zero
    addrs = sorted(data)
    run = [addrs[0]]
    for a in addrs[1:]:
        if a - run[-1] < 16:
            run.extend(range(run[-1] + 1, a + 1))
        else:
            blocks.append((run[0], bytes(data.get(x, 0) for x in run)))
            run = [a]
    blocks.append((run[0], bytes(data.get(x, 0) for x in run)))
    blocks.sort()
    for (a0, b0), (a1, _) in zip(blocks, blocks[1:]):
        if a0 + len(b0) > a1:
            sys.exit("sounddata: $%04X-$%04X overlaps $%04X" % (a0, a0 + len(b0) - 1, a1))

    os.makedirs(OUT, exist_ok=True)
    img = bytearray()
    for a, b in blocks:
        img += struct.pack("<HH", a, len(b)) + b
    img += struct.pack("<HH", CODE, 0)          # the end, and where the driver starts
    open(os.path.join(OUT, "spc.img"), "wb").write(img)
    info = {
        "blocks": [["$%04X" % a, len(b)] for a, b in blocks],
        "bytes": sum(len(b) for _, b in blocks),
        "game_data": ["$%04X" % lo, "$%04X" % hi, len(data)],
        "waveforms": waves,
        "brr_worst_error_psg_steps": errors,
        "noise_samples": NOISE_SAMPLES,
        "notes": report,
    }
    json.dump(info, open(os.path.join(OUT, "spc.json"), "w"), indent=1)
    print("spc.img: %d blocks, %d bytes; %d waveforms; game data $%04X-$%04X (%d bytes)"
          % (len(blocks), info["bytes"], len(waves), lo, hi, len(data)))
    for line in report:
        print("note:", line)


if __name__ == "__main__":
    main()
