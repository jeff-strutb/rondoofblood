#!/usr/bin/env python3
"""spc_data.py -- the SPC700 driver's data, built from the disc's own bytes.

    python3 tools/snes/sound/spc_data.py        build/snes/sound/spc_core.bin, spc_layout.asm, spc_core.json

Reads build/rondo/disc/track02.bin (tools/rondo/disc.py makes it) and, for the driver's code,
build/snes/sound/spc_driver.bin (spc_build.py assembles it). Nothing here is game data in the repository: every
output is built into build/.

The original driver's data: its sequences, waveforms, envelope presets, note periods, balances and effect and music
tables are in the driver block, sectors $4D-$56 of the data track at $8000-$CFFF (banks $75-$77). This converts them
for the SPC700 (the design is the earlier attempt's, docs/rondo/SNES_PLAN.md section 11, taken as it stood):
  - the notes become S-DSP pitches and a BRR form each (SPITCH, SSTEP, SFORM), the 32-step waveforms BRR
    instruments of six forms each (WAVESRC), the noise a recorded BRR sample of the PSG's own LFSR, the balances
    VOLs, the volumes GAINs;
  - the sequences, command lengths, envelope presets, effect and music tables are moved as they are, every address
    inside them relocated.
What goes into SPC RAM (spc_layout.asm has the addresses for the driver):
  $0600  the driver's code (spc_driver.bin, brought in through the IPL)
  $1900  SPITCH, SSTEP, SFORM, WAVESRC, GAINTAB, NOISEP, BALVOL
  $1D00  the S-DSP's sample directory: 0 the noise sample, 2 silence, 3 on the waveforms' six forms, then the
         in-game voice's one slot (VOICE_FIRST), whose buffer is SET_BASE
  $2100  the waveforms as BRR, and the silent sample
  $3600  the driver's tables, then from $38B0 every sequence the effects and the music reach, relocated
  NOISE  the noise sample, its LFSR recorded as BRR
  SET_BASE .. $FFBF  the in-game voice's buffer: the clip that plays, streamed in as BRR (spc_voices.py, apu.s)
spc_core.bin is the part that is not code, in the loader's block format (below).

The loader's block format, used for the core and for every sample set (the driver's load mode takes it three bytes
a handshake, ports 1-3; the S-CPU needs no division): each block is address (2), triplets (2), left over 0-2 (1),
then 3 x triplets + left over bytes; the end is a block of 0 triplets and 0 left over.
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
OUT = os.environ.get("SND_OUT") or os.path.join(TOP, "build", "snes", "sound")   # SND_OUT: build elsewhere
DRIVER = os.path.join(OUT, "spc_driver.bin")

SECTOR = 2048
DRIVER_SECTOR, DRIVER_BASE, DRIVER_SIZE = 0x4D, 0x8000, 0x5000

# the game's tables (src/rondo/include/ram.h); SoundBalances and SoundPeriods are converted (BALVOL, SPITCH and
# SSTEP), the others moved as they are
SoundBalances, SoundOffsetTable, SoundAttackPresets, SoundRatePresets = 0x87AC, 0x88BF, 0x8D31, 0x8D51
SoundPeriods, SoundModulationTable, SoundCommandLengths = 0x8F8E, 0x908E, 0xB7A2
SoundEffectTable, SoundMusicTable, SoundWaves = 0xB7FB, 0xB8FA, 0xBD11
EFFECTS, MUSIC_FIRST, MUSIC_COUNT = 0x55, 0x55, 13
NULL_SEQUENCE = 0xBD10          # an $FF the music lists point their unused channels at

# SPC RAM (driver.asm's equates)
CODE, SPITCH, SSTEP, SFORM, WAVESRC = 0x0600, 0x1900, 0x1A00, 0x1B00, 0x1B80
GAINTAB, NOISEP, BALVOL = 0x1C20, 0x1C40, 0x1C80
WAVE_COUNT = 152                # WAVESRC's entries: the waveforms at SoundWaves
DIR, WAVES, NOISE = 0x1D00, 0x2100, 0x5A00
NOISESRC, SILENTSRC, WAVE_FIRST = 0, 2, 3
CODE_END = 0x1900               # the driver's code and the loader lie in $0600-$18FF
# the driver's tables at their SNES addresses (driver.asm), and the sequences after them
RELOCATED = [   # (the original's address, bytes, the SNES address)
    (SoundCommandLengths, 32, 0x3600), (SoundOffsetTable, 64, 0x3620), (SoundAttackPresets, 42, 0x3660),
    (SoundEffectTable, 3 * EFFECTS + 2 * MUSIC_COUNT, 0x3690), (SoundModulationTable, 256, 0x37B0),
]
# The modulation table's last word reads one byte past it (SoundModulate at phase 255), the first byte of the
# sequence that follows it in the driver block: that sequence's run goes first, right after the table.
SEQUENCES = 0x38B0
NOISE_SAMPLES = 12288           # 768 BRR blocks: the LFSR's first 12288 shifts, looping (the original's period is 262143)
SPC_END = 0xFFC0                # the IPL ROM's page, kept clear

# LEVELS. The PC Engine core (Mednafen, hw_sound/pce_psg: dbtable) gives a channel at full volume a full-swing waveform
# (samples 0-31, DAC steps 0-62) a peak of 62/2 x 8/6 x 128 = +-5290 in 16-bit units. Here a waveform's full swing, +-31
# in the PSG's centred units, is +-7168 in the BRR; the S-DSP gives a voice 7168 x (GAIN 127 x 16 / 2048) x (VOL / 128)
# x (MVOL / 128): at VOL 96 and MVOL 127, 5293, the core's within 0.01 dB. Six voices at full swing sum to 31.8 k before the
# main volume, inside the S-DSP's 16-bit sum (a lower VOL with a lower MVOL would measure 3 dB under the core).
UNIT = 7168 / 31
GAIN_FULL, VOL_FULL = 127, 96

# the PSG's clock and the S-DSP's sample rate
PSG_CLOCK = 3579545.4545        # the HuC6280's 21.477 MHz / 6
DSP_RATE = 32000.0
SCALE_TAB = [0x00, 0x03, 0x05, 0x07, 0x09, 0x0B, 0x0D, 0x0F, 0x10, 0x13, 0x15, 0x17, 0x19, 0x1B, 0x1D, 0x1F]
FORMS = (128, 64, 32, 16, 8, 4)     # samples a cycle; the form number is the index
FORM_SAMPLES = (128, 64, 32, 16, 16, 16)
HELD = 32                       # forms longer than the waveform hold each of its samples (2 or 4 times)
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
    pointers = set()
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
                pointers.add(a + 1)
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
    return seen, waves, patches, pointers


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
    """The six forms of a 32-sample waveform (0-31 each): 128 and 64 samples a cycle, each of its samples
    held 4 or 2 times (its own stepped shape, for the low notes, where the pitch register needs the longer
    loop for its precision); 32, 16, 8 and 4, each holding the harmonics below its own Nyquist (the 32's all
    of them), with the interpolation's treble loss undone up to EMPHASIS_LIMIT."""
    c = [2 * w - 31 for w in wave]          # centred: the PSG's 0-31 is 0-62 in its DAC's steps
    mean = sum(c) / len(c)                  # and without its mean: the PC Engine's output is AC-coupled (a high-pass at
    c = [x - mean for x in c]               # 17 Hz, pce.cpp's Integrate), so a steady wave's mean is not heard
    forms = []
    for per in FORMS:
        if per > HELD:
            forms.append([c[m * HELD // per] * UNIT for m in range(per)])
    spec = [sum(c[n] * cmath.exp(-2j * math.pi * k * n / 32) for n in range(32)) / 32 for k in range(32)]
    for f, per in enumerate(FORMS):
        if per > HELD:
            continue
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
def psg_pitch(period):
    """The S-DSP pitch, in the 32-sample form's units, of the tone a 12-bit period of the original gives (0 is
    4096): the waveform's 32 samples a cycle at PSG_CLOCK / 32 / period cycles a second."""
    return PSG_CLOCK / (period or 4096) * 4096 / DSP_RATE


def period_at(blk, n, fine):
    """The original's period for note n (0-127) and a fine part (SoundSetFrequency): the note's period less
    the high byte of the fine part times the step, the step the low bytes' difference."""
    y = 2 * n
    lo, hi, nxt = blk[SoundPeriods + y], blk[SoundPeriods + 1 + y], blk[SoundPeriods + 2 + y]
    sub = ((lo - nxt) & 0xFF) * fine >> 8
    return ((hi << 8 | lo) - sub) & 0xFFF


def note_pitches(blk, report):
    """SPITCH, SSTEP and SFORM by note. The form: the longest whose pitch register, across the note's whole
    step, stays within 4096 (its sample rate within 32 kHz; the longer the loop, the finer the register's
    steps); a note of 16 kHz and up silent ($FF). In that form's units: the pitch of the note's period, and
    what the fine part's whole share adds (the pitch of the period less the original's whole step, its low
    bytes' difference, less the note's). Reported: the native pitch against the original's period before its
    rounding to a whole period (the conversion's own error), and against the rounded period."""
    spitch, sstep, sform, worst = [], [], [], [0.0, 0.0, 0.0]
    for n in range(128):
        y = 2 * n
        lo, hi, nxt = blk[SoundPeriods + y], blk[SoundPeriods + 1 + y], blk[SoundPeriods + 2 + y]
        full, stepq = (hi << 8 | lo) & 0xFFF, (lo - nxt) & 0xFF
        p0 = psg_pitch(full)
        end = full - stepq
        top = psg_pitch(end) if end > 0 else float("inf")
        if p0 * FORMS[-1] / 32 >= 8192:                     # 16 kHz and up
            spitch.append(0)
            sstep.append(0)
            sform.append(0xFF)
            continue
        form, limit = len(FORMS) - 1, 8191                  # the shortest, up to 16 kHz, if none fits
        for f, per in enumerate(FORMS):
            if top * per / 32 <= 4096:
                form, limit = f, 4096
                break
        scale = FORMS[form] / 32
        base = round(p0 * scale)
        step = max(0, min(limit - base, round((top - p0) * scale)))
        spitch.append(base)
        sstep.append(step)
        sform.append(form)
        for f in range(256):
            nat = (base + (f * step >> 8)) / scale
            exact = full - stepq * f / 256
            if exact < 7 or nat * FORMS[-1] / 32 >= 8191:
                continue
            k = 0 if exact >= 28 else 1
            worst[k] = max(worst[k], abs(1200 * math.log2(nat / psg_pitch(exact))))
            if exact >= 28:
                worst[2] = max(worst[2], abs(1200 * math.log2(nat / psg_pitch(period_at(blk, n, f)))))
    report.append("pitch: the native pitch against the original's period before its rounding, worst %.2f cents at "
                  "periods of 28 and up, %.1f below 28; against the rounded period %.1f cents at 28 and up"
                  % tuple(worst))
    return spitch, sstep, sform, worst


def noise_pitch(n):
    shifts = PSG_CLOCK / (32 if n == 31 else (31 - n) * 64)    # LFSR shifts a second
    return min(0x3FFF, round(shifts * 4096 / DSP_RATE))


def balance_vol(byte):
    """BALVOL's entry for a balance byte of SoundBalances: each side's VOL (the nibble's attenuation, 1.5 dB a
    step from SCALE_TAB, at VOL_FULL), and the volume at or below which that side is silent (the original's
    total attenuation of 31 steps and more is silence)."""
    out = []
    for nib in (byte >> 4, byte & 15):
        att = 31 - SCALE_TAB[nib]
        out.append((round(VOL_FULL * 2 ** (-att / 4)) if att < 31 else 0, att))
    return bytes([out[0][0], out[1][0], out[0][1], out[1][1]])


def gain(vol):
    return 0 if vol == 0 else round(GAIN_FULL * 2 ** (-(31 - vol) / 4))


# ------------------------------------------------------------------------------------------ relocation
def relocate(blk, seen, patches, pointers, report):
    """The driver's tables at their SNES addresses, and the sequences from SEQUENCES in runs (seen bytes with
    gaps under 16 taken whole, as the driver block has them); every address in them relocated. Returns the
    blocks of SPC RAM, the runs ([original, SNES, length]) and the relocating function."""
    tables = set()
    for a, n, _ in RELOCATED:
        tables.update(range(a, a + n))
    seq = sorted(a for a in seen if a not in tables)
    runs = []
    start = prev = seq[0]
    for a in seq[1:] + [None]:
        if a is not None and a - prev < 16:
            prev = a
            continue
        runs.append([start, prev + 1 - start])
        if a is not None:
            start = prev = a
    after = SoundModulationTable + 256
    first = [r for r in runs if r[0] == after]
    if len(first) != 1:
        raise SystemExit("sounddata: no sequence starts at $%04X, after the modulation table" % after)
    runs.remove(first[0])
    runs.insert(0, first[0])
    at = SEQUENCES
    for r in runs:
        r.insert(1, at)
        at += r[2]
    placed = [[a, snes, n] for a, n, snes in RELOCATED] + runs

    def moved(a):
        for orig, snes, n in runs:
            if orig <= a < orig + n:
                return snes + a - orig
        raise SystemExit("sounddata: $%04X, an address in the sequences, is not in what was moved" % a)

    mem = {}
    for orig, snes, n in placed:
        for i in range(n):
            mem[snes + i] = blk[orig + i]
    fixed = set()

    def fix(orig_at, target=None):
        snes_at = None
        for o, s_, n in placed:
            if o <= orig_at < o + n - 1:
                snes_at = s_ + orig_at - o
        if snes_at is None:
            raise SystemExit("sounddata: the address at $%04X is not in what was moved" % orig_at)
        t = target if target is not None else blk.word(orig_at)
        t = moved(t)
        mem[snes_at], mem[snes_at + 1] = t & 0xFF, t >> 8
        fixed.add(orig_at)

    for a in pointers:                                      # jumps and calls
        fix(a, patches.get(a))
    for c in range(1, EFFECTS):                             # the effect entries, and the addresses they point at
        e = SoundEffectTable + 3 * c + 1
        fix(e)
        p = blk.word(e)
        fix(p)
        if c >= 0x3D:
            fix(p + 2)
    for i in range(MUSIC_COUNT):                            # the music lists
        e = SoundMusicTable + 2 * i
        fix(e)
        m = blk.word(e)
        for k in range(6):
            fix(m + 2 * k)
    report.append("relocated: %d runs of sequences, %d bytes from $%04X to $%04X; %d addresses" % (
        len(runs), at - SEQUENCES, SEQUENCES, at - 1, len(fixed)))
    lo = min(mem)
    image = bytes(mem.get(x, 0) for x in range(lo, max(mem) + 1))
    return lo, image, placed, moved


def blocks_blob(blocks):
    """The loader's block format (module docstring) for [(address, bytes)]."""
    out = bytearray()
    for a, b in blocks:
        n = len(b)
        out += struct.pack("<HHB", a, n // 3, n % 3) + b
    out += struct.pack("<HHB", 0, 0, 0)
    return bytes(out)


def main():
    report = []
    blk = Block(disc())
    seen, waves, patches, pointers = walk(blk, report)
    if blk[NULL_SEQUENCE] != 0xFF:
        sys.exit("spc_data: $%04X is not the $FF the music lists use" % NULL_SEQUENCE)
    seen.add(NULL_SEQUENCE)
    data_at, data, placed, moved = relocate(blk, seen, patches, pointers, report)
    if data_at + len(data) > NOISE:
        sys.exit("spc_data: the game's data runs into the noise sample at $%04X" % NOISE)

    # the waveforms: six forms each, as BRR instruments; the silent sample after them
    waves = sorted(waves)
    if WAVE_FIRST + len(waves) * len(FORMS) > 0xE0 or max(waves) >= WAVE_COUNT:
        sys.exit("spc_data: %d waveforms do not fit the sample numbers" % len(waves))
    wavesrc = bytearray([0xFF] * WAVE_COUNT)
    entries = WAVE_FIRST + len(FORMS) * len(waves)
    directory = bytearray(4 * 256)
    brr = bytearray()
    errors = {}
    for j, w in enumerate(waves):
        samples = [blk[SoundWaves + 32 * w + i] & 0x1F for i in range(32)]
        wavesrc[w] = WAVE_FIRST + len(FORMS) * j
        worst = 0.0
        for f, xs in enumerate(wave_forms(samples)):
            raw, played = brr_loop(xs)
            at = WAVES + len(brr)
            brr += raw
            struct.pack_into("<HH", directory, 4 * (WAVE_FIRST + len(FORMS) * j + f), at, at)
            worst = max(worst, max(abs(p - x) for p, x in zip(played, xs)) / UNIT / 2)
        errors["%d" % w] = round(worst, 3)
    silent = WAVES + len(brr)
    brr += bytes([0x03]) + bytes(8)                 # one block of silence, looping
    struct.pack_into("<HH", directory, 4 * SILENTSRC, silent, silent)
    if WAVES + len(brr) > data_at:
        sys.exit("spc_data: the waveforms run into the game's data at $%04X" % data_at)

    # the noise, recorded: +-31 exactly (nibble 7 at shift 10, no filter)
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
    set_base = (NOISE + len(noise) + 0xFF) & ~0xFF
    if set_base >= SPC_END:
        sys.exit("spc_data: the noise sample leaves no room")

    spitch, sstep, sform, worst = note_pitches(blk, report)
    pitches = b"".join(struct.pack("<H", p) for p in spitch)
    steps = b"".join(struct.pack("<H", p) for p in sstep)
    balvol = b"".join(balance_vol(blk[SoundBalances + e]) for e in range(32))
    gaintab = bytes(gain(v) for v in range(32))
    noisep = b"".join(struct.pack("<H", noise_pitch(n)) for n in range(32))

    try:
        code = open(DRIVER, "rb").read()        # (the layout is written first, for the driver to include)
    except OSError:
        code = b""
    if CODE + len(code) > CODE_END:
        sys.exit("spc_data: the driver's code overruns $%04X" % CODE_END)

    # the directory's first entries are the core's, then the in-game voice's one slot
    voice_first = entries
    struct.pack_into("<HH", directory, 4 * voice_first, set_base, set_base)     # the in-game voice's one slot: its buffer
    dirbytes = bytes(directory[:4 * (voice_first + 1)])
    blocks = [(SPITCH, pitches), (SSTEP, steps), (SFORM, bytes(sform)), (WAVESRC, bytes(wavesrc)),
              (GAINTAB, gaintab), (NOISEP, noisep), (BALVOL, balvol), (DIR, dirbytes), (WAVES, bytes(brr)),
              (data_at, data), (NOISE, bytes(noise))]
    blocks.sort()
    for (a0, b0), (a1, _) in zip(blocks, blocks[1:]):
        if a0 + len(b0) > a1:
            sys.exit("spc_data: $%04X-$%04X overlaps $%04X" % (a0, a0 + len(b0) - 1, a1))
    if blocks[0][0] < CODE_END or max(a + len(b) for a, b in blocks) > set_base:
        sys.exit("spc_data: the core is out of its place")

    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, "spc_core.bin"), "wb").write(blocks_blob(blocks))
    # the driver's equates (driver.asm incsrc's this)
    asm = ["; spc_layout.asm -- written by tools/snes/sound/spc_data.py: where the data is in SPC RAM.", ""]
    for name, val in (("SPITCH", SPITCH), ("SSTEP", SSTEP), ("SFORM", SFORM), ("WAVESRC", WAVESRC),
                      ("GAINTAB", GAINTAB), ("NOISEP", NOISEP), ("BALVOL", BALVOL),
                      ("NOISE_AT", NOISE), ("SET_BASE", set_base), ("VOICE_FIRST", voice_first),
                      ("SoundCommandLengths", 0x3600), ("SoundOffsetTable", 0x3620),
                      ("SoundAttackPresets", 0x3660), ("SoundRatePresets", 0x3680),
                      ("SoundEffectTable", 0x3690), ("SoundMusicTable", 0x378F),
                      ("SoundModulationTable", 0x37B0)):
        asm.append("%-22s = $%04X" % (name, val))
    open(os.path.join(OUT, "spc_layout.asm"), "w").write("\n".join(asm) + "\n")
    info = {
        "blocks": [["$%04X" % a, len(b)] for a, b in blocks],
        "bytes": sum(len(b) for _, b in blocks),
        "core_bin": os.path.getsize(os.path.join(OUT, "spc_core.bin")),
        "code": len(code),
        "game_data": ["$%04X" % data_at, "$%04X" % (data_at + len(data) - 1), len(data)],
        "set_base": set_base,
        "set_bytes": SPC_END - set_base,
        "voice_first": voice_first,
        "moved": placed,
        "waveforms": waves,
        "wavesrc": {str(w): wavesrc[w] for w in waves},
        "spitch": spitch,
        "sstep": sstep,
        "sform": sform,
        "pitch_worst_cents": worst,
        "brr_worst_error_steps": errors,
        "noise_samples": NOISE_SAMPLES,
        "notes": report,
    }
    json.dump(info, open(os.path.join(OUT, "spc_core.json"), "w"), indent=1)
    print("spc_core.bin: %d blocks, %d bytes; the driver %d; %d waveforms; the game's data $%04X-$%04X (%d bytes); "
          "sample sets from $%04X (%d bytes), voice slots from sample %d"
          % (len(blocks), info["core_bin"], len(code), len(waves), data_at, data_at + len(data) - 1, len(data),
             set_base, SPC_END - set_base, voice_first))
    for line in report:
        print("note:", line)


if __name__ == "__main__":
    main()
