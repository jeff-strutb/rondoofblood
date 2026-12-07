#!/usr/bin/env python3
"""
lockstep.py: the original and the port given the same pad, frame for frame, from the frame play starts, and compared each
frame: the globals (mode, random bytes, frame tick, health, hearts, item), every object slot's fields (Richter is slot 0),
the sprite list (the SAT) and the sound calls (SoundCommand, CdPlay, AdpcmLoad, AdpcmPlayFromDisc).

  lockstep.py STAGE [--section K] [--play FILE] [--frames N] [--out DIR]

STAGE is hex as compare.py takes it ($80 | n a secret route). The original starts from the 100% save's menu state as compare.py
does (paltrace "record" writes a record as each frame's logic begins, which is the state after the last frame's logic); the port from RONDO_START_STAGE with RONDO_DEV_RECORD, and RONDO_START_RANDOM set
to the random bytes and frame tick the original held at its stage start, so random numbers agree.
The run is compared from the first record of the stage's mode (5) past its set-up (sub-mode not 0: an opening or play). --play gives the pad from
there to the original: lines "N BUTTONS" (N frames, BUTTONS as paltrace's press takes them, - for none); without it a built-in walk, jump and
whip pattern is used. The port is given, update by update, the pad the original's logic read on the paired frame
(BiosPadState), since the original's frame interrupt does not fall at a fixed place in the emulator's frame. The report gives, for each part, the first frame it differs and what differs.
"""
import argparse
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'stagecompare'))
import compare  # noqa: E402

RAM = 0x2000
RECORD_HEAD = 8
VRAM_SLICE = 0x2800                     # video memory $5000-$5FFF and $7C00-$7FFF, after the SAT: the tally's board, the gauge
SLOTS = 0x58
COLUMNS = {                              # the object columns the port's record fills (system/dev_record.c)
    'kind': 0x2750, 'state': 0x27A8, 'substate': 0x2800, 'sprite_set': 0x2A10, 'frame': 0x2A68, 'facing_left': 0x2AC0,
    'sprite_attr': 0x2B18, 'x_hi': 0x2B70, 'x_lo': 0x2BC8, 'x_frac': 0x2C20, 'y_hi': 0x2C78, 'y_lo': 0x2CD0,
    'y_frac': 0x2D28, 'vx_hi': 0x2D80, 'vx_lo': 0x2DD8, 'vy_hi': 0x2E30, 'vy_lo': 0x2E88, 'animation': 0x2EE0,
    'scroll_band': 0x2F38, 'hurt_timer': 0x2F90, 'sprite_flip': 0x2FE8, 'start_arg': 0x3040, 'event_id': 0x3098,
    'loop_flags': 0x30F0, 'pace': 0x3148, 'hit_status': 0x31A0, 'hit_reaction': 0x31F8, 'hitbox_on': 0x3250,
    'health': 0x32A8, 'touch_value': 0x3300, 'touch_hit': 0x3358, 'hit_taken': 0x33B0, 'anim_step': 0x3408,
    'anim_timer': 0x3460, 'hitbox_dx': 0x3930, 'hitbox_half_w': 0x3988, 'hitbox_dy': 0x39E0, 'hitbox_half_h': 0x3A38,
    'invuln_timer': 0x3A90, 'saved_attr': 0x3AE8,
}
GLOBALS = {'random0': 0x2020, 'random1': 0x2021, 'random2': 0x2022, 'random3': 0x2023, 'mode': 0x2030, 'sub_mode': 0x2031,
           'frame_tick': 0x2032, 'item': 0x2093, 'hearts': 0x2094, 'player_health': 0x2098, 'pad_held': 0x20C0,
           'pad_pressed': 0x20C1, 'scroll_x_frac': 0x3E00, 'scroll_x_lo': 0x3E08, 'scroll_x_hi': 0x3E10, 'scroll_y_frac': 0x3E18,
           'scroll_y_lo': 0x3E20, 'scroll_y_hi': 0x3E28, 'speed_x': 0x3E9E, 'sub_step': 0x2038, 'mode_step': 0x2080}
MASK_BUFFER = (0x3B40, 0x3E)            # the stage tally's board cells
OBJECT_MODES = (5, 6, 7)                 # the stage, its cleared walk and the death: the modes whose objects are the object table
                                        # (the title and the screens reuse those addresses for their own work)
EVENT_NAMES = {1: 'SoundCommand', 2: 'CdPlayOnce', 3: 'CdPlayRepeat', 4: 'AdpcmLoad', 5: 'AdpcmPlayFromDisc'}
PORT_KEYS = {'LEFT': 0x25, 'UP': 0x26, 'RIGHT': 0x27, 'DOWN': 0x28, 'I': 0x58, 'II': 0x5A, 'SELECT': 0x10, 'RUN': 0x0D}
DEFAULT_PLAY = [(60, 'RIGHT'), (20, 'RIGHT+I'), (20, 'RIGHT'), (6, 'II'), (20, '-'), (40, 'RIGHT'), (6, 'II'), (10, '-'),
                (30, 'LEFT'), (12, 'I'), (20, 'RIGHT'), (6, 'DOWN+II'), (14, 'DOWN'), (10, '-')]


def read_record(path):
    data = open(path, 'rb').read()
    frames, at = [], 0
    while at + RECORD_HEAD + 0x2000 + 512 + VRAM_SLICE + 1 <= len(data):
        if data[at:at + 4] != b'FRAM':
            sys.exit('lockstep: %s: a record does not begin FRAM at %d' % (path, at))
        number = struct.unpack_from('<I', data, at + 4)[0]
        ram = data[at + 8:at + 8 + 0x2000]
        sat = struct.unpack_from('<256H', data, at + 8 + 0x2000)
        vram = data[at + 8 + 0x2000 + 512:at + 8 + 0x2000 + 512 + VRAM_SLICE]
        count = data[at + 8 + 0x2000 + 512 + VRAM_SLICE]
        ev_at = at + 8 + 0x2000 + 512 + VRAM_SLICE + 1
        events = [(data[ev_at + 2 * i], data[ev_at + 2 * i + 1]) for i in range(count)]
        at = ev_at + 2 * count
        frame = {'n': number, 'ram': ram, 'sat': sat, 'vram': vram, 'events': events}
        if data[at:at + 4] == b'SATB' and at + 4 + 4 + 512 <= len(data):    # paltrace's trailer (absent from older records and the port's)
            frame['gap'] = struct.unpack_from('<I', data, at + 4)[0]          # clocks from the last $4277 to this interrupt (information only)
            frame['source'] = struct.unpack_from('<256H', data, at + 8)       # video memory words at $1000, the sprite DMA's source
            at += 8 + 512
        frames.append(frame)
    return frames


def byte(f, address):
    return f['ram'][address - RAM]


STAGE_MODE = 5                          # $2030 while a stage runs; sub-mode 0 is its set-up, then 5 (an opening) or 1 (play)


def play_start(frames):
    for i, f in enumerate(frames):
        if byte(f, GLOBALS['mode']) == STAGE_MODE and byte(f, GLOBALS['sub_mode']) != 0:
            return i
    return None


def sprites(sat):
    """The SAT's sprites as compared: Y, X, the cell (pattern without bit 0), and the attribute; the list ends at the first
    entry with Y 0 and X 0 past the ones in use, so trailing empties are dropped."""
    out = []
    for i in range(64):
        y, x, pat, attr = sat[4 * i:4 * i + 4]
        out.append((y & 0x3FF, x & 0x3FF, (pat >> 1) & 0x3FF, attr & 0xB98F))
    while out and out[-1] == (0, 0, 0, 0):
        out.pop()
    return out


def load_play(path):
    if not path:
        return DEFAULT_PLAY
    play = []
    for line in open(path):
        line = line.split('#')[0].split()
        if len(line) == 2:
            play.append((int(line[0]), line[1]))
    return play


def run_original(stage, section, entry, start_frame, play, frames, out, poke=None):
    script = os.path.join(out, 'original.txt')
    pad = os.path.join(out, 'original_pad.txt')
    rec = os.path.join(out, 'original.rec')
    pad_after = os.path.join(out, 'original_pad_after.txt')
    first, after = play, []
    if poke:                                           # the play split where the sub-step is asked for
        first, after, left = [], [], poke[0]
        for n, b in play:
            if left >= n:
                first.append((n, b))
                left -= n
            elif left > 0:
                first.append((left, b))
                after.append((n - left, b))
                left = 0
            else:
                after.append((n, b))
    with open(pad, 'w') as f:
        for n, b in first:
            f.write('%d %s\n' % (n, b))
    with open(pad_after, 'w') as f:
        for n, b in after:
            f.write('%d %s\n' % (n, b))
    with open(script, 'w') as f:
        f.write('load %s\nrecord %s\npress I 6\nwait 24\npoke 2081 %02X\n%s' % (os.path.join(compare.STATES, 's1menu.state'), rec,
                                                                               0x40 | stage, compare.clear_event_flags()))
        f.write('poke 2071 00\n')                         # the driver's second balance set: the port's start has the driver cleared
        if os.environ.get('RONDO_START_CHARACTER') == '1':     # Maria: the port takes the same variable (system/dev_start.c)
            f.write('poke 209F 01\n')
        used = 30
        if section or entry:
            f.write('wait 71\npoke 2082 %02X\npoke 2083 %02X\n' % (section, entry))
            used += 71
        if start_frame is not None:
            f.write('wait %d\ninput %s\n' % (max(0, start_frame - used), pad))
            if poke:
                f.write('poke 2038 %02X\ninput %s\n' % (poke[1], pad_after))
    subprocess.run([compare.PALTRACE, '--core', compare.CORE, '--cue', compare.CUE, '--system', compare.SYSTEM, '--script', script,
                    '--frames', str(frames)], capture_output=True, text=True, cwd=compare.ORIGINAL, timeout=1800)
    return read_record(rec)


PAD_BITS = [(0x01, 'I'), (0x02, 'II'), (0x04, 'SELECT'), (0x08, 'RUN'), (0x10, 'UP'), (0x20, 'RIGHT'), (0x40, 'DOWN'),
            (0x80, 'LEFT')]
BIOS_PAD = 0x2228                       # BiosPadState: the pad as the card read it for the frame's logic


def play_from_original(orig, o_start):
    """The pad the original's logic read, record by record from the paired start: each record's state is after a frame's logic,
    which read BiosPadState then, so the port's update that makes the paired record is given the same buttons."""
    play = []
    for f in orig[o_start + 1:]:
        held = byte(f, BIOS_PAD)
        name = '+'.join(n for bit, n in PAD_BITS if held & bit) or '-'
        if play and play[-1][1] == name:
            play[-1] = (play[-1][0] + 1, name)
        else:
            play.append((1, name))
    return play


def random_state(fp):
    """The 32-bit random state from the four bytes $2020..$2023 (low byte first) of a fingerprint (random0, random1, random2, random3, tick)."""
    return fp[0] | fp[1] << 8 | fp[2] << 16 | fp[3] << 24


def run_port(stage, section, entry, seed, start_update, play, updates, out, name='port', extra_env=None):
    rec = os.path.join(out, name + '.rec')
    pad = os.path.join(out, 'port_pad.txt')
    env = dict(os.environ, RONDO_START_STAGE='0x%02X' % stage, RONDO_DEV_RECORD=rec, RONDO_LOG_FILE=os.path.join(out, name + '.log'),
               RONDO_START_SECTION=str(section), RONDO_START_ENTRY=str(entry))
    env.update(extra_env or {})
    if seed:
        # the port's RONDO_START_RANDOM is "RANDOM,TICK" (system/dev_start.c, sscanf "%li,%u"): RANDOM the 32-bit state g.random, whose bytes
        # $2020..$2023 are its low byte first (system/dev_start.c's old line: v0 | v1 << 8 | v2 << 16 | v3 << 24; system/dev_record.c writes
        # g.random >> (8 * i) to $2020 + i)
        env['RONDO_START_RANDOM'] = '%d,%d' % (random_state(seed), seed[4])
    args = [compare.PORT, '--headless', '--updates', str(updates)]
    if start_update is not None:
        with open(pad, 'w') as f:
            at = start_update
            for n, b in play:
                keys = [] if b == '-' else ['key=%X' % PORT_KEYS[k] for k in b.split('+')]
                f.write('%d %s\n' % (at, ' '.join(keys)))
                at += n
            f.write('%d\n' % at)
        args += ['--input', pad]
    subprocess.run(args, env=env, capture_output=True, timeout=1800)
    return read_record(rec)


def seed_of(frames):
    """The random bytes and frame tick to give the port: the original's at its first record in the stage's mode, which is taken
    as that frame's logic begins (the stage's set-up, whose objects draw random numbers). The port applies them as its own first
    frame in that mode begins, before the frame's step (system/frame.c, dev_start_random)."""
    for f in frames:
        if byte(f, GLOBALS['mode']) == STAGE_MODE:
            return [byte(f, GLOBALS['random%d' % k]) for k in range(4)] + [byte(f, GLOBALS['frame_tick'])]
    return None


def fingerprint(f):
    return tuple(byte(f, GLOBALS[k]) for k in ('random0', 'random1', 'random2', 'random3', 'frame_tick'))


def align(orig, port, o_start, p_start, run=12):
    """The first frame of play from which both sides step the random bytes and frame tick together: the original's frame and
    the port's update with the same fingerprint, followed by `run` more frames that also agree (the original loses frames to
    its waits on the drive as play begins; the port does not, so sub-mode 1 alone does not pair the frames)."""
    where = {}
    for i in range(p_start, len(port)):
        where.setdefault(fingerprint(port[i]), i)
    for i in range(o_start + 1, len(orig) - run):
        if fingerprint(orig[i]) == fingerprint(orig[i - 1]):
            continue
        j = where.get(fingerprint(orig[i]))
        if j is not None and j + run < len(port) and all(fingerprint(orig[i + k]) == fingerprint(port[j + k]) for k in range(run)):
            return i, j
    return None, None


def first_differences(orig, port, o0, p0, count):
    found = {}
    detail = {}
    for k in range(count):
        if o0 + k >= len(orig) or p0 + k >= len(port):
            break
        o, p = orig[o0 + k], port[p0 + k]
        for name, at in GLOBALS.items():
            if name.startswith('pad'):
                continue
            key = 'global ' + name
            o_value = byte(o, at)
            if name == 'hearts':          # the original holds the hearts as a packed decimal byte, the port as the number (system/dev_record.c)
                o_value = (o_value >> 4) * 10 + (o_value & 0x0F)
            if key not in found and o_value != byte(p, at):
                found[key] = k
                detail[key] = 'original %02X port %02X' % (o_value, byte(p, at))
        stage_mode = byte(o, GLOBALS['mode']) in OBJECT_MODES and byte(p, GLOBALS['mode']) in OBJECT_MODES
        for s in (range(SLOTS) if stage_mode else ()):
            for name, at in COLUMNS.items():
                key = ('richter ' if s == 0 else 'slot %02X ' % s) + name
                if key not in found and o['ram'][at - RAM + s] != p['ram'][at - RAM + s]:
                    found[key] = k
                    detail[key] = 'original %02X port %02X (kind %02X/%02X)' % (o['ram'][at - RAM + s], p['ram'][at - RAM + s],
                                                                             o['ram'][COLUMNS['kind'] - RAM + s],
                                                                             p['ram'][COLUMNS['kind'] - RAM + s])
        if 'board cells' not in found and o['ram'][MASK_BUFFER[0] - RAM:MASK_BUFFER[0] - RAM + MASK_BUFFER[1]] != \
                p['ram'][MASK_BUFFER[0] - RAM:MASK_BUFFER[0] - RAM + MASK_BUFFER[1]]:
            found['board cells'] = k
            detail['board cells'] = 'original %s port %s' % (o['ram'][MASK_BUFFER[0] - RAM:MASK_BUFFER[0] - RAM + MASK_BUFFER[1]].hex(),
                                                            p['ram'][MASK_BUFFER[0] - RAM:MASK_BUFFER[0] - RAM + MASK_BUFFER[1]].hex())
        if 'video $5000-$5FFF, $7C00-$7FFF' not in found and o['vram'] != p['vram']:
            found['video $5000-$5FFF, $7C00-$7FFF'] = k
            diff = [i for i in range(0, len(o['vram']), 2) if o['vram'][i:i + 2] != p['vram'][i:i + 2]]
            at = diff[0] // 2
            word = 0x5000 + at if at < 0x1000 else 0x7C00 + at - 0x1000
            detail['video $5000-$5FFF, $7C00-$7FFF'] = '%d words differ, first at $%04X: original %s port %s' % (
                len(diff), word, o['vram'][diff[0]:diff[0] + 2][::-1].hex(), p['vram'][diff[0]:diff[0] + 2][::-1].hex())
        so, sp = sprites(o['sat']), sprites(p['sat'])
        if 'sprites' not in found and so != sp:
            found['sprites'] = k
            diff = [i for i in range(max(len(so), len(sp))) if (so[i] if i < len(so) else None) != (sp[i] if i < len(sp) else None)]
            i = diff[0]
            detail['sprites'] = '%d vs %d sprites; first differing entry %d: original %s port %s' % (
                len(so), len(sp), i, so[i] if i < len(so) else None, sp[i] if i < len(sp) else None)
        if 'sound' not in found and o['events'] != p['events']:
            found['sound'] = k
            detail['sound'] = 'original %s port %s' % ([(EVENT_NAMES[a], '%02X' % b) for a, b in o['events']],
                                                     [(EVENT_NAMES[a], '%02X' % b) for a, b in p['events']])
    return found, detail


def runs(frames, first):
    """The records from `first` as runs of one fingerprint (a frame's logic changes it once; a wait or a load holds it): each run's
    fingerprint and its last record."""
    out = []
    for i in range(first, len(frames)):
        fp = fingerprint(frames[i])
        if out and out[-1][0] == fp:
            out[-1] = (fp, i)
        else:
            out.append((fp, i))
    return out


def write_padmap(orig, first, path):
    """The pad the original's logic read, by the state it began from: each record's BiosPadState (read by the logic that ended at
    it) under the fingerprint of the record before it. A later record of the same state wins: the pad the logic that leaves the
    state read."""
    pads = {}
    for i in range(max(1, first), len(orig)):
        pads[fingerprint(orig[i - 1])] = byte(orig[i], BIOS_PAD)
    with open(path, 'w') as f:
        for fp, pad in pads.items():
            # the port's padmap line is "RANDOM TICK PAD" in hex (system/pad.c padmap_load, fscanf "%x %x %x"; the key is g.random whole)
            f.write('%08X %02X %02X\n' % (random_state(fp), fp[4], pad))


def compare_runs(orig, port, o_first, p_first, limit):
    """Pairs the runs in order and compares the last record of each pair; where the fingerprints part, looks ahead on each side
    for the next run both have (a stretch one side spends waiting can hold other states), and reports the parting."""
    ro, rp = runs(orig, o_first), runs(port, p_first)
    found, detail, notes = {}, {}, []
    late = []                                   # (pair, original record number, gap): the original's late frames
    i = j = 0
    pairs = 0
    o_last, p_last = o_first - 1, p_first - 1     # the sound calls compared are all those made since the last pair
    while i < len(ro) and j < len(rp) and pairs < limit:
        if ro[i][0] != rp[j][0]:
            where_p = {fp: k for k, (fp, _) in reversed(list(enumerate(rp[j:j + 400], j)))}
            hit = next(((a, where_p[ro[a][0]]) for a in range(i, min(len(ro), i + 400)) if ro[a][0] in where_p), None)
            notes.append('pair %d: the random bytes part (original record %d %s, port record %d %s)%s' % (
                pairs, orig[ro[i][1]]['n'], ro[i][0], port[rp[j][1]]['n'], rp[j][0],
                '; in step again at original %d, port %d' % (orig[ro[hit[0]][1]]['n'], port[rp[hit[1]][1]]['n']) if hit else
                '; not in step again'))
            if not hit:
                break
            i, j = hit
        a = dict(orig[ro[i][1]], events=[e for r in orig[o_last + 1:ro[i][1] + 1] for e in r['events']])
        b = dict(port[rp[j][1]], events=[e for r in port[p_last + 1:rp[j][1] + 1] for e in r['events']])
        o_last, p_last = ro[i][1], rp[j][1]
        f, d = first_differences([a], [b], 0, 0, 1)
        if is_late_frame(orig, ro[i][1], a, b, f):
            late.append((pairs, orig[ro[i][1]]['n'], a['gap']))
            f, d = {}, {}
        elif 'sprites' in f and 'gap' in a:
            d['sprites'] += ' [original record carries a source table; clock gap $4277 to interrupt %d]' % a['gap']
        for key in f:
            if key not in found:
                found[key] = pairs
                detail[key] = '%s (original record %d, port record %d)' % (d[key], orig[ro[i][1]]['n'], port[rp[j][1]]['n'])
        i += 1
        j += 1
        pairs += 1
    return pairs, found, detail, notes, late


def is_late_frame(orig, index, a, b, f):
    """A pair is an original late frame only when ALL hold: the original's record has the trailer (the sprite DMA's source table, as at
    the frame interrupt); the pair differs only in the sprite table; the original's shown table equals its own previous record's;
    the source table differs from the shown table; and the port's table equals the source table (normalised as sprites() does): the
    port shows exactly what the original computed and had not yet transferred. Anything else stays a difference."""
    if 'source' not in a or set(f) != {'sprites'} or index < 1:
        return False
    shown = sprites(a['sat'])
    source = sprites(a['source'])
    return a['sat'] == orig[index - 1]['sat'] and source != shown and sprites(b['sat']) == source


def main():
    a = argparse.ArgumentParser()
    a.add_argument('stage')
    a.add_argument('--section', type=int, default=0)
    a.add_argument('--play')
    a.add_argument('--frames', type=int, default=1200, help='frames of play the original is given the pad for')
    a.add_argument('--out')
    a.add_argument('--psg-replay', action='store_true', help='after the comparison run the port again with RONDO_DEV_PSG_REPLAY=OUT/original.psg, '
                   'its sound written to OUT/replay.psg (compare with psgcompare.py --replay); needs PALTRACE_PSG=OUT/original.psg for the original run')
    a.add_argument('--sub-step', help='FRAMES,STEP: g.sub_step ($2038) set to STEP on both sides that many frames into play')
    args = a.parse_args()
    poke = tuple(int(v, 0) for v in args.sub_step.split(',')) if args.sub_step else None
    stage = int(args.stage, 16)
    out = args.out or os.path.join(compare.NATIVE, 'build/lockstep/stage_%02X_s%d' % (stage, args.section))
    os.makedirs(out, exist_ok=True)
    compare.build_paltrace()
    entry = compare.section_entry(stage, args.section) if args.section else 0
    play = load_play(args.play)
    play_frames = sum(n for n, _ in play)
    play = play * max(1, (args.frames + play_frames - 1) // play_frames)

    lead = 1500                                        # the first pass: the frame the original's stage begins
    orig = run_original(stage, args.section, entry, None, play, lead, out)
    o_start = play_start(orig)
    if o_start is None:
        sys.exit('lockstep: the original did not reach its stage in %d frames' % lead)
    o_frame = orig[o_start]['n']
    orig = run_original(stage, args.section, entry, o_frame, play, args.frames + 120, out, poke)
    seed = seed_of(orig)
    o_first = next(i for i, f in enumerate(orig) if byte(f, GLOBALS['mode']) == STAGE_MODE)
    padmap = os.path.join(out, 'padmap.txt')
    write_padmap(orig, o_first, padmap)
    os.environ['RONDO_DEV_PADMAP'] = padmap
    if poke:                                           # the port's update paired with the original's frame after the poke
        p_anchor = run_port(stage, args.section, entry, seed, None, play, 900, out)
        p_first0 = next(i for i, f in enumerate(p_anchor) if byte(f, GLOBALS['mode']) == STAGE_MODE)
        o_first0 = next(i for i, f in enumerate(orig) if byte(f, GLOBALS['mode']) == STAGE_MODE)
        o_at, p_at = align(orig, p_anchor, play_start(orig), play_start(p_anchor))
        os.environ['RONDO_DEV_SUB_STEP'] = '%d,%d' % (p_anchor[p_at]['n'] + (o_frame + poke[0] - orig[o_at]['n']), poke[1])
    port = run_port(stage, args.section, entry, seed, None, play, len(orig) + 600, out)
    p_first = next((i for i, f in enumerate(port) if byte(f, GLOBALS['mode']) == STAGE_MODE), None)
    if p_first is None:
        sys.exit('lockstep: the port did not reach its stage')
    pairs, found, detail, notes, late = compare_runs(orig, port, o_first, p_first, 1 << 30)
    print('seed %s; original from record %d, port from record %d; %d logic frames paired' % (seed, orig[o_first]['n'],
                                                                                          port[p_first]['n'], pairs))
    if args.psg_replay:
        if os.path.exists(os.path.join(out, 'original.psg')):
            run_port(stage, args.section, entry, seed, None, play, len(orig) + 600, out, 'replay', {
                'RONDO_DEV_PSG_REPLAY': os.path.join(out, 'original.psg'), 'RONDO_DEV_PSG': os.path.join(out, 'replay.psg')})
        else:
            print('lockstep: --psg-replay: no original.psg in %s (PALTRACE_PSG was not set)' % out)
    for n in notes:
        print(n)
    if any('source' in f for f in orig):         # records that carry the trailer: report the late frames
        print('original late frames: %d%s' % (len(late), ' (pairs %s)' % ', '.join(
            '%d [record %d, gap %d]' % t for t in late) if late else ''))
    if not found:
        print('no differences')
    for key, k in sorted(found.items(), key=lambda kv: kv[1])[:40]:
        print('pair %d: %s: %s' % (k, key, detail[key]))


if __name__ == '__main__':
    main()
