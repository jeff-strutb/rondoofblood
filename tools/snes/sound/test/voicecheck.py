#!/usr/bin/env python3
"""voicecheck.py -- the test cart's in-game voice on bsnes: what voice 6 plays, and the CD under it.

    python3 tools/snes/sound/test/voicecheck.py RUNDIR

For the schedule in test/main.s: voice $73 (stage 1's image $0A, Richter) at frame 600 over CD track 7.
1. The clip's BRR (voices-test.bin) decoded as the S-DSP decodes it, against the ADPCM it came from.
2. The S-DSP's own output (dsp.wav) against that BRR at the voice's pitch, through GAIN, VOL and MVOL:
   the key-on found by correlation, then each half second to the end, and silence after it.
3. The core's mix (mix.wav) under the voice, fitted as a x the CD track + b x the S-DSP's output: a stays
   the MSU-1's volume (128/255 = 0.502) through the voice if the music goes on.
"""
import array
import math
import os
import struct
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
SOUND = os.path.dirname(HERE)
TOP = os.path.dirname(os.path.dirname(os.path.dirname(SOUND)))
sys.path.insert(0, SOUND)
import adpcm            # noqa: E402
import sounddata as sd  # noqa: E402
import voices           # noqa: E402

B = os.path.join(TOP, "build", "snes", "sound")
CMD, IMAGE, KEYON_TICK = 0x73, 0x0A, 600


def rms(x):
    return (sum(t * t for t in x) / len(x)) ** .5


def load(p):
    w = wave.open(p)
    a = array.array("h")
    a.frombytes(w.readframes(w.getnframes()))
    return w.getframerate(), a[0::2]


def at(arr, x):
    i = int(x)
    f = x - i
    return arr[i] * (1 - f) + arr[i + 1] * f if 0 <= i < len(arr) - 1 else 0.0


def main():
    run = sys.argv[1]
    v = open(os.path.join(B, "voices-test.bin"), "rb").read()
    dir_at = int.from_bytes(v[5:8], "little")
    ctx = v[16 + IMAGE]
    t = 272 + 408 * ctx + 3 * (CMD - 0x62)
    clip = v[t] | v[t + 1] << 8
    e = v[dir_at + 11 * clip:dir_at + 11 * clip + 11]
    off = int.from_bytes(e[0:3], "little")
    ln, pitch, _, _ = struct.unpack("<HHHH", e[3:11])
    brr = v[off:off + ln]
    dec, p1, p2 = [], 0, 0
    for b in range(ln // 9):
        h = brr[9 * b]
        for k in range(16):
            byte = brr[9 * b + 1 + k // 2]
            s = sd.brr_sample(byte >> 4 if k % 2 == 0 else byte & 15, h >> 4, (h >> 2) & 3, p1, p2)
            dec.append(s)
            p2, p1 = p1, s
    d = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
    ker = lambda a: d[0x43 * 2048 + a - 0x4000]
    drv = lambda a: d[0x4D * 2048 + a - 0x8000]
    r = [ker(0x7135 + 4 * IMAGE + k) for k in range(4)]
    sec = (r[0] | r[1] << 8 | r[2] << 16) - 0xF32
    im = d[sec * 2048:(sec + 32) * 2048]
    ent = [drv(0xB914 + 6 * (CMD - 0x62) + k) for k in range(6)]
    a, l = ent[1] | ent[2] << 8, ent[3] | ent[4] << 8
    src = [x * voices.SCALE for x in adpcm.decode(im[a:a + l])]
    err = [dec[i] - src[i] for i in range(len(src))]
    print("1. voice $%02X: %d samples at %.2f Hz (pitch %d); its BRR against the ADPCM: %.1f dB signal to error"
          % (CMD, len(src), adpcm.rate_hz(ent[5]), pitch, 20 * math.log10(rms(src) / rms(err))))

    dr, dL = load(os.path.join(run, "dsp.wav"))
    rate = pitch * 32000 / 4096
    gain = (2032 / 2048) * (voices.VOICE_VOL / 128) * (97 / 128)

    def expect(t):
        x = t * rate
        i = int(x)
        f = x - i
        return 0.0 if i + 1 >= len(dec) else (dec[i] * (1 - f) + dec[i + 1] * f) * gain

    def corr(s0, t0, t1, step):
        num = d1 = d2 = 0.0
        for k in range(int(t0 * 32000), int(t1 * 32000), step):
            y = dL[s0 + k]
            x = expect(k / 32000)
            num += x * y
            d1 += x * x
            d2 += y * y
        return num / ((d1 * d2) ** .5 + 1e-9), num / (d1 + 1e-9)

    first = next(k for k in range(len(dL)) if dL[k] != 0)          # the first effect, tick 20
    approx = first + int((KEYON_TICK - 20) / 60.0988 * 32000)
    best = max(((corr(s, 0.125, 0.625, 16)[0], s) for s in range(approx - 6000, approx + 6000, 8)))
    best = max(((corr(s, 0.125, 0.625, 4)[0], s) for s in range(best[1] - 12, best[1] + 12)))
    s0 = best[1]
    dur = len(dec) / rate
    print("2. voice 6 in the S-DSP output: keyed on at %.3f s; against its BRR, by half seconds:" % (s0 / 32000))
    worst = 1.0
    for w0 in [i * 0.5 for i in range(int(dur / 0.5) + 1)]:
        c, g = corr(s0, w0, min(dur, w0 + 0.5), 2)
        worst = min(worst, c)
        print("     %.1f-%.1f s: correlation %.3f, gain %.3f" % (w0, min(dur, w0 + 0.5), c, g))
    tail = dL[s0 + int(dur * 32000) + 100:s0 + int(dur * 32000) + 4000]
    print("   after its end: S-DSP output rms %.1f" % rms(tail))

    mr, mL = load(os.path.join(run, "mix.wav"))
    ratio = len(dL) / len(mL)
    pcm = open(os.path.join(B, "msu", "soundtest-8.pcm"), "rb").read()
    pa = array.array("h")
    pa.frombytes(pcm[8:])
    pL = pa[0::2]
    q0 = next(k for k in range(int(2.5 * dr), len(dL), 320)
              if all(dL[j] == 0 for j in range(k, k + int(0.3 * dr), 4))) / dr

    def cdcorr(ts, step):
        num = d1 = d2 = 0.0
        for k in range(int((q0 + 0.02) * mr), int((q0 + 0.28) * mr), step):
            y = mL[k]
            x = at(pL, (k / mr - ts) * 44100)
            num += x * y
            d1 += x * x
            d2 += y * y
        return num / ((d1 * d2) ** .5 + 1e-9)

    ts = max((cdcorr(ms / 1000, 24), ms / 1000) for ms in range(1500, 2800, 2))[1]
    ts = max((cdcorr(ts + dd / mr, 4), ts + dd / mr) for dd in range(-60, 61))[1]

    def fit(t0, t1, lag):
        rows = [(at(pL, (k / mr - ts) * 44100), at(dL, (k + lag) * ratio), mL[k])
                for k in range(int(t0 * mr), int(t1 * mr), 3)]
        a11 = sum(x[0] * x[0] for x in rows)
        a12 = sum(x[0] * x[1] for x in rows)
        a22 = sum(x[1] * x[1] for x in rows)
        b1 = sum(x[0] * x[2] for x in rows)
        b2 = sum(x[1] * x[2] for x in rows)
        det = a11 * a22 - a12 * a12
        ca, cb = (b1 * a22 - b2 * a12) / det, (a11 * b2 - a12 * b1) / det
        left = rms([x[2] - ca * x[0] - cb * x[1] for x in rows]) / rms([x[2] for x in rows])
        return left, ca, cb

    v0 = s0 / dr
    lag = min((fit(v0 + 0.5, v0 + 0.8, g)[0], g) for g in range(-300, 300, 4))[1]
    print("3. the mix under the voice (the CD track from %.3f s):" % ts)
    for t0 in (v0 + 0.1, v0 + 1.5, v0 + 3.0, v0 + 4.5):
        left, ca, cb = min((fit(t0, t0 + 1.0, lag + g) for g in range(-60, 61, 3)), key=lambda x: x[0])
        print("     %.1f-%.1f s: mix = %.4f x CD + %.4f x S-DSP; %.1f%% of the mix left over"
              % (t0, t0 + 1, ca, cb, 100 * left))


if __name__ == "__main__":
    main()
