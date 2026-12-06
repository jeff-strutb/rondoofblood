#!/usr/bin/env python3
"""
psgcompare.py: the original's PSG (paltrace, PALTRACE_PSG) against the port's (RONDO_DEV_PSG), tick by tick of the sound driver.

  psgcompare.py ORIGINAL.psg PORT.psg [--show N]

Each file is a snapshot per driver tick, taken as the tick begins: the sound commands taken since the last, the ADPCM voices played
(ad_play's start, length and rate), then the six voices'
level heard, balance, period, noise and waveform, the main balance and the LFO. The two games reach their commands on different
ticks (the original spends ticks on drive time and slowdown), so the commands are paired in order, and from each pair on the
states are compared tick for tick until either side takes its next command. The report gives the commands that do not pair and
each tick whose state differs, with what differs. Voices 0 to 3 (the music's) are compared at the same distance from the music's
start instead, since the music runs on its own while the game's commands come; voices 4 and 5, the main volume and the LFO, which
the music and the effects share, pass when either alignment agrees.
"""
import argparse
import struct
import sys

VOICES = 6
VOICE_BYTES = 5 + 32


def read(path):
    data = open(path, 'rb').read()
    ticks, at = [], 0
    while at + 9 <= len(data):
        if data[at:at + 4] != b'PSGT':
            sys.exit('psgcompare: %s: no PSGT at %d' % (path, at))
        n = struct.unpack_from('<I', data, at + 4)[0]
        count = data[at + 8]
        commands = list(data[at + 9:at + 9 + count])
        at += 9 + count
        plays = []
        for k in range(data[at]):
            v = data[at + 1 + 5 * k:at + 6 + 5 * k]
            plays.append((v[0] | v[1] << 8, v[2] | v[3] << 8, v[4]))
        at += 1 + 5 * len(plays)
        voices = []
        for k in range(VOICES):
            b = data[at:at + VOICE_BYTES]
            voices.append({'level': b[0], 'balance': b[1], 'period': b[2] | b[3] << 8, 'noise': b[4], 'wave': bytes(b[5:])})
            at += VOICE_BYTES
        if at + 3 > len(data):
            break
        main, lfo_f, lfo_c = data[at], data[at + 1], data[at + 2]
        at += 3
        ticks.append({'n': n, 'commands': commands, 'plays': plays, 'voices': voices, 'main': main, 'lfo': (lfo_f, lfo_c)})
    return ticks


def commands(ticks):
    return [(i, c) for i, t in enumerate(ticks) for c in t['commands']]


MUSIC_VOICES = range(0, 4)              # the music's own; the effects play on voices 4 and 5 (channels 6 and 7), which the music
SHARED_VOICES = range(4, 6)             # has when no effect holds them
MUSIC_FIRST, MUSIC_LAST = 0x55, 0x61    # the music commands (driver.c); $FF stops and $FE fades the music too
MUSIC_BOUNDS = set(range(MUSIC_FIRST, MUSIC_LAST + 1)) | {0xFE, 0xFF}


def voice_differences(o, p, voices):
    out = []
    for k in voices:
        a, b = o['voices'][k], p['voices'][k]
        audible = a['level'] or b['level']
        for f in ('level', 'balance', 'period', 'noise', 'wave'):
            if a[f] != b[f]:
                if f != 'level' and not audible:
                    continue                       # a silent voice's other registers are not heard
                if f in ('wave', 'period') and a['noise'] & 0x80 and b['noise'] & 0x80:
                    continue                       # with noise on, the voice plays noise at its rate, not its waveform or period
                if f == 'wave':
                    out.append('voice %d wave %s / %s' % (k, a[f].hex(), b[f].hex()))
                else:
                    out.append('voice %d %s %X / %X' % (k, f, a[f], b[f]))
    return out


def chip_differences(o, p):
    out = []
    if o['main'] != p['main']:
        out.append('main %02X / %02X' % (o['main'], p['main']))
    if o['lfo'] != p['lfo']:
        out.append('lfo %s / %s' % (o['lfo'], p['lfo']))
    return out


def differences(o, p, pm):
    """o's tick against p's at the same distance from the last command (p), and its voices 0 to 3 against p's at the same
    distance from the music's start (pm, None when no music is aligned). A shared voice, the main volume and the LFO pass if
    either alignment agrees. The ADPCM plays are the command's."""
    out = []
    music = pm if pm is not None else p
    out += voice_differences(o, music, MUSIC_VOICES)
    for k in SHARED_VOICES:
        d = voice_differences(o, p, [k])
        if d and voice_differences(o, music, [k]):
            out += d
    d = chip_differences(o, p)
    if d and chip_differences(o, music):
        out += d
    if o['plays'] != p['plays']:
        out.append('ADPCM plays (start, length, rate) %s / %s' % (o['plays'], p['plays']))
    return out


def main():
    a = argparse.ArgumentParser()
    a.add_argument('original')
    a.add_argument('port')
    a.add_argument('--show', type=int, default=20)
    a.add_argument('--replay', action='store_true', help='the port ran with RONDO_DEV_PSG_REPLAY=ORIGINAL: compare tick for tick')
    args = a.parse_args()
    o, p = read(args.original), read(args.port)
    oc, pc = commands(o), commands(p)
    print('original %d ticks, %d commands; port %d ticks, %d commands' % (len(o), len(oc), len(p), len(pc)))
    if args.replay:
        o0, p0 = oc[0][0], pc[0][0]
        shown = differing = 0
        n = min(len(o) - o0, len(p) - p0)
        for k in range(n):
            if o[o0 + k]['commands'] != p[p0 + k]['commands']:
                print('tick +%d: commands %s / %s: the replay is not in step' % (k, o[o0 + k]['commands'], p[p0 + k]['commands']))
                break
            d = voice_differences(o[o0 + k], p[p0 + k], range(VOICES)) + chip_differences(o[o0 + k], p[p0 + k])
            if o[o0 + k]['plays'] != p[p0 + k]['plays']:
                d.append('ADPCM plays (start, length, rate) %s / %s' % (o[o0 + k]['plays'], p[p0 + k]['plays']))
            if d:
                differing += 1
                if shown < args.show:
                    shown += 1
                    print('tick +%d (original %d, port %d) %s: %s' % (k, o0 + k, p0 + k, ['%02X' % c for c in o[o0 + k]['commands']],
                                                                     '; '.join(d)))
        print('replay: %d commands; %d ticks compared, %d differ' % (len(oc), n, differing))
        return
    # pair the commands in order from the first the two have alike (the port's boot and menus run before the original's state)
    first = next(((i, j) for j in range(len(pc)) for i in range(min(len(oc), 1)) if oc[0][1] == pc[j][1]
                  and [c for _, c in oc[:8]] == [c for _, c in pc[j:j + 8]]), None)
    if first is None:
        sys.exit('psgcompare: the first commands do not pair: original %s port %s' % ([c for _, c in oc[:8]],
                                                                                     [c for _, c in pc[:8]]))
    pc = pc[first[1]:]
    shown = compared = differing = 0
    count = min(len(oc), len(pc))
    om = pm = None                                  # the ticks the music last started on (or was stopped or faded)
    for i in range(count):
        (ot, ocmd), (pt, pcmd) = oc[i], pc[i]
        if ocmd != pcmd:
            print('command %d: original %02X (tick %d) port %02X (tick %d): the commands part here' % (i, ocmd, ot, pcmd, pt))
            break
        if ocmd in MUSIC_BOUNDS:
            om, pm = ot, pt
            o_next = next((t for t, c in oc[i + 1:] if c in MUSIC_BOUNDS), len(o))
            p_next = next((t for t, c in pc[i + 1:] if c in MUSIC_BOUNDS), len(p))
        o_end = oc[i + 1][0] if i + 1 < len(oc) else len(o)
        p_end = pc[i + 1][0] if i + 1 < len(pc) else len(p)
        span = min(o_end - ot, p_end - pt)
        # the tick a command is taken on holds it; the state from the tick after is the command's first frame, up to the tick
        # before either side takes its next command (that tick's state holds the next command's own writes)
        for k in range(1, span):
            if ot + k >= len(o) or pt + k >= len(p):
                break
            music = None
            if om is not None:
                at = pm + (ot + k - om)
                if ot + k < o_next and at < p_next and 0 <= at < len(p):
                    music = p[at]
            compared += 1
            d = differences(o[ot + k], p[pt + k], music)
            if d:
                differing += 1
                if shown < args.show:
                    shown += 1
                    print('after command %d (%02X), tick +%d (original %d, port %d): %s' % (i, ocmd, k, ot + k, pt + k,
                                                                                            '; '.join(d)))
    print('%d commands paired; %d ticks compared, %d differ' % (count, compared, differing))


if __name__ == '__main__':
    main()
