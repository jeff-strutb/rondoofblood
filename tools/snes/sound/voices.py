#!/usr/bin/env python3
"""voices.py -- the in-game ADPCM voices as BRR, by ADPCM image, for the S-CPU to stream into the SPC700.

    python3 tools/snes/sound/voices.py [--refresh] [--only IMAGE:CHAR:SET ...] [--out FILE]

On the PC Engine a voice (sound command $62 up, SoundStartVoice) is a span of the 64 KB ADPCM image that
AdpcmLoad last put in ADPCM memory: SoundVoicesFirst ($62-$E9) or SoundVoicesSecond ($72-$93 on stages
$0C up) give its priority, address, length and rate; for the second character (zCharacter bit 0) every
second-set voice and the first set's above $70 start $3FF6 on (SoundVoiceAddressBack). So a voice's
sound is the image's bytes at that span, decoded from the MSM5205's start ($800, step 0).

Which voices can play with which image comes from the code: the decomp's code map (tools/rondo/codemap.py)
follows every memory the game builds and knows A where the code calls SoundCommand; a call whose A is
not known there (a routine that passes its caller's A on) takes the A of that routine's callers, on up.
A memory's voices go with the image its mode loads: a stage's (StageAdpcm/StageAdpcmSecret + character),
the boss's ($22 + character, ModeStage, with every stage's voices, either set), the menus' ($24).
Voices the code takes from a table (the A read with an index) are not found this way; they are listed
in the manifest ("unresolved") and the S-CPU plays nothing for a voice it has no clip for (MbVoiceMiss).

Output (default build/snes/sound/voices.bin) and voices.json beside it. The file, all offsets from its
start, little-endian:
    +0    "RVOX", version 1
    +5    3: the clip directory's offset; +8 2: clips; +10 2: contexts
    +16   256: the context of a $10 mailbox value (image | second set << 6 | character << 7), $FF none
    +272  each context: 136 entries of 3 bytes for commands $62-$E9: the clip (16-bit, $FFFF none), the
          voice's priority
    dir   each clip: 3 the offset of its BRR, 2 its length in bytes (9 a block), 2 the S-DSP pitch,
          2 the bytes the S-DSP plays a frame (8.8), 2 the frames it plays
    BRR   each clip's blocks, its last block's end flag set, no loop
"""
import argparse
import hashlib
import json
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, HERE)
import adpcm        # noqa: E402
import sounddata    # noqa: E402

TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
OUT = os.path.join(TOP, "build", "snes", "sound")
USE = os.path.join(OUT, "voiceuse.json")
KERNEL_SECTOR, KERNEL_BASE, TRACK_START = 0x43, 0x4000, 0xF32
ADPCM_RECORDS = 0x7135
STAGE_ADPCM, STAGE_ADPCM_SECRET = 0x7230, 0x7241
ADPCM_BOSS, ADPCM_MENU = 0x22, 0x24
DRIVER_SECTOR, DRIVER_BASE = 0x4D, 0x8000
VOICES_FIRST, VOICES_SECOND = 0xB914, 0xBC44
FIRST, LAST, SECOND_FIRST, SECOND_LAST = 0x62, 0xE9, 0x72, 0x93
SOUND_COMMAND, VEC_SOUND_COMMAND = 0x4393, 0x401B
FRAME_HZ = 60.0988               # the NTSC SNES's frame rate
BRRENC = os.path.join(OUT, "brrenc")
DSP_RATE = 32000.0
# levels (SOUND.md, "Levels"): the ADPCM's 12-bit sample against the CD at the same MSU-1 volume, on a
# voice at VOL 127, GAIN 127 under MVOL 97
VOICE_VOL = 127
SCALE = 0.42735 * 65536 / 4096 * (128 / 255) / 0.5 * 128 * 128 / (2032 / 2048 * VOICE_VOL * 97)


TABLE_WINDOW = 256               # an 8-bit index reaches 256 bytes of a table
# The tables the game reads a sound from just before it sends it (every SoundCommand call's A traced back
# along its routine: an immediate, the routine's own entry A, these tables, zFadeSound, or a PLA of the
# entry's A), and how many entries each has, from the decomp's C and its comments; None: up to the next
# code byte of the memory (within TABLE_WINDOW).
SOUND_TABLES = {
    0xD843: 2,      # RichterKind18Sounds: by bit 7 of the step's sum
    0xD305: 2,      # MariaCrash1Sounds: $39 right, $38 left
    0x849E: 2,      # ContinueVoices: by zCharacter
    0x8268: 2,      # StageSelectVoices: a sound for each character
    0xB941: 4,      # StartAtCountWithSound0CACSounds: four sounds in turn
    0xA5B0: 2,      # CollectHearts' sounds (the table at $A5B2 follows)
    0xA3B6: None,   # MariaCrashSounds: by the crash's kind less $0D
    0xB7AC: None,   # StrikeSoundsByStep13FBSounds: by OBJ_WORK_I
    0xD2D6: None,   # SegmentDies051BSounds: by segment
    0xAF29: None,   # PickNextActionState's records (+1)
    0xBB12: None,   # StartSoundedPiece's records
}
FADE_SOUND = 0x209D             # zFadeSound: StageStartSound stores the sound it sends there
BOSS_EVENT = 0x12DB * 2048 + 0x08D      # ClearUnlessScriptFive12DB: sets zModeEvents bit 0, the boss
BOSS_SCENE = 0x5E               # SCENE_BOSS, which ModeStage loads with ADPCM_BOSS
# The attract and title scene script (attract.c): ScriptSound sends a command's operand. Its scripts, in the
# menus' code block (sector $C1 at $8000): each command a byte, its length from $87F0, its handler from
# $8827; $8852 ScriptSound (the operand at +3), $87DD the closing command.
SCRIPT_SECTOR, SCRIPT_BASE = 0xC1, 0x8000
SCRIPTS = (0x8F98, 0x9192)      # AttractBegin's, AttractRestart's and the title's restart
SCRIPT_LENGTHS, SCRIPT_COMMANDS, SCRIPT_SOUND, SCRIPT_END = 0x87F0, 0x8827, 0x8852, 0x87DD


def script_sounds(data):
    rd = lambda a: data[SCRIPT_SECTOR * 2048 + a - SCRIPT_BASE]
    out = set()
    for a in SCRIPTS:
        for _ in range(1000):
            c = rd(a)
            handler = rd(SCRIPT_COMMANDS + 2 * c) | rd(SCRIPT_COMMANDS + 2 * c + 1) << 8
            if handler == SCRIPT_SOUND:
                out.add(rd(a + 3))
            if handler == SCRIPT_END or rd(SCRIPT_LENGTHS + c) == 0:
                break
            a += rd(SCRIPT_LENGTHS + c)
    return out


def voice_use(refresh):
    """By memory, the sound commands its code can give: {memory name: [commands]}, and anything not
    resolved: {memory name: [what]}. A boss memory is the stage's that reaches the boss event with the
    boss scene loaded over it, as ModeStage loads it."""
    if not refresh and os.path.exists(USE):
        u = json.load(open(USE))
        return u["use"], u["unresolved"]
    sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
    import codemap as cm
    calls = {}
    orig = cm.Map.call

    def call(self, d, pc, st, how):
        a = st.a if isinstance(st.a, int) else (st.a if isinstance(st.a, tuple) and st.a[:1] == ("tbl",) else None)
        c = self.caller
        calls.setdefault(self.name, {}).setdefault(pc, set()).add((a, c[1] if c else None, tuple(st.mpr), how))
        return orig(self, d, pc, st, how)

    cm.Map.call = call
    disc = cm.Disc()
    mems = cm.Memories(disc)
    maps = cm.follow_all(disc, mems)
    scenes = dict(mems.layered)
    for name in [n for n in maps if n.startswith(("stage", "secret"))]:
        if BOSS_EVENT in maps[name].starts and name in scenes:
            key = "boss-" + name
            mem = mems.stack(scenes[name] + [BOSS_SCENE])
            m = cm.scene_map(disc, mem, key, mems.kernel_mpr, None)
            consts = {a: next(iter(v)) for a, v in m.gstores.items() if len(v) == 1 and None not in v}
            maps[key] = cm.scene_map(disc, mem, key, mems.kernel_mpr, consts, m.table_limits())
    use, unresolved = {}, {}
    for mem, c in calls.items():
        m = maps.get(mem)
        if m is None:
            continue
        code = set()
        for body in m.bodies.values():
            for (d, _), n in body.items():
                code.update(range(d, d + n))
        vals, todo, done, unk = set(), [SOUND_COMMAND, VEC_SOUND_COMMAND], set(), set()
        while todo:
            pc = todo.pop()
            if pc in done:
                continue
            done.add(pc)
            for a, cpc, mpr, how in c.get(pc, ()):
                if isinstance(a, int):
                    vals.add(a)
                elif isinstance(a, tuple) and a[1] in SOUND_TABLES:
                    # A from a sound table: its entries, or up to the next code byte
                    n = SOUND_TABLES[a[1]] or TABLE_WINDOW
                    for i in range(n):
                        dd, _ = m.place((a[1] + i) & 0xFFFF, mpr)
                        if dd is None or dd in code:
                            break
                        vals.add(disc.buf[dd])
                elif isinstance(a, tuple):
                    pass        # a table read before a call into code that loads its own A
                elif cpc is not None:
                    todo.append(cpc)
                elif how in ("kernel vector",):
                    pass                # a vector entry followed as a root: its callers are followed too
                else:
                    unk.add("A unknown entering %04X (%s)" % (pc, how))
        for v in m.gstores.get(FADE_SOUND, ()):
            if isinstance(v, int):
                vals.add(v)     # (an unknown store is StageStartSound's, whose A goes out by its own call)
        use[mem] = sorted(v for v in vals if FIRST <= v <= LAST)
        unresolved[mem] = sorted(unk)
    os.makedirs(OUT, exist_ok=True)
    json.dump({"use": use, "unresolved": unresolved}, open(USE, "w"), indent=0)
    return use, unresolved


def contexts(use, data):
    """(image, second set, character) -> the commands that can play with it."""
    ker = lambda a: data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]
    ctx = {}
    every = {0: set(), 1: set()}
    for mem, cmds in use.items():
        parts = mem.split("-")
        if parts[0][:5] in ("stage", "secre") and len(parts) == 2:
            secret = parts[0].startswith("secret")
            k = int(parts[0][-2:], 16)
            ch = "RM".index(parts[1])
            base = ker((STAGE_ADPCM_SECRET if secret else STAGE_ADPCM) + k)
            if base == 0xFF:
                continue
            key = (base + ch, 1 if k >= 0x0C else 0, ch)
            ctx.setdefault(key, set()).update(cmds)
            every[ch].update(cmds)
    for mem, cmds in use.items():
        if mem.startswith("boss-"):
            parts = mem[5:].split("-")
            k = int(parts[0][-2:], 16)
            ch = "RM".index(parts[1])
            ctx.setdefault((ADPCM_BOSS + ch, 1 if k >= 0x0C else 0, ch), set()).update(cmds)
    menu = set(v for v in script_sounds(data) if FIRST <= v <= LAST)
    for mem, cmds in use.items():
        if not mem.startswith(("stage", "secret", "boss-", "unloaded")):
            menu.update(cmds)
    for ch in (0, 1):
        ctx.setdefault((ADPCM_MENU, 0, ch), set()).update(menu)
    return ctx


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh", action="store_true")
    ap.add_argument("--only", nargs="*", default=[])
    ap.add_argument("--out", default=os.path.join(OUT, "voices.bin"))
    args = ap.parse_args()
    try:
        data = open(TRACK02, "rb").read()
    except OSError:
        sys.exit("voices: %s missing: run tools/rondo/disc.py first" % TRACK02)
    ker = lambda a: data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]
    drv = lambda a: data[DRIVER_SECTOR * 2048 + a - DRIVER_BASE]
    use, unresolved = voice_use(args.refresh)
    ctx = contexts(use, data)
    if args.only:
        want = {tuple(int(x, 16) for x in o.split(":")) for o in args.only}
        ctx = {k: v for k, v in ctx.items() if k in want}

    def image(n):
        r = [ker(ADPCM_RECORDS + 4 * n + k) for k in range(4)]
        sec = (r[0] | r[1] << 8 | r[2] << 16) - TRACK_START
        return data[sec * 2048:(sec + r[3]) * 2048]

    def entry(cmd, second):
        if second:
            a = VOICES_SECOND + 6 * (cmd - SECOND_FIRST)
        else:
            a = VOICES_FIRST + 6 * (cmd - FIRST)
        return [drv(a + k) for k in range(6)]

    clips, clip_index, tables, ctx_of = [], {}, [], [0xFF] * 256
    for n, key in enumerate(sorted(ctx)):
        img, s2, ch = key
        ctx_of[img | s2 << 6 | ch << 7] = n
        im = image(img)
        table = []
        for cmd in range(FIRST, LAST + 1):
            second = bool(s2) and SECOND_FIRST <= cmd <= SECOND_LAST
            e = entry(cmd, second)
            if cmd not in ctx[key]:
                table.append((0xFFFF, e[0]))
                continue
            addr, length, rate = e[1] | e[2] << 8, e[3] | e[4] << 8, e[5]
            if ch and (second or cmd - FIRST > 0x0E):
                addr = (addr + 0x3FF6) & 0xFFFF
            raw = (im + im)[addr:addr + length]         # the unit's address wraps at 64 KB
            h = hashlib.sha1(raw + bytes([rate])).hexdigest()
            if h not in clip_index:
                clip_index[h] = len(clips)
                clips.append((raw, rate, "%02X@%02X" % (cmd, img)))
            table.append((clip_index[h], e[0]))
        tables.append(table)

    brr_blobs, directory = [], []
    for raw, rate, name in clips:
        hz = adpcm.rate_hz(rate)
        xs = [max(-32768, min(32767, round(v * SCALE))) for v in adpcm.decode(raw)]
        blob = subprocess.run([BRRENC], input=struct.pack("<%dh" % len(xs), *xs), capture_output=True,
                              check=True).stdout
        samples = len(blob) // 9 * 16
        pitch = round(hz * 4096 / DSP_RATE)
        per_frame = round(hz / 16 * 9 / FRAME_HZ * 256)
        frames = int(samples / hz * FRAME_HZ) + 1
        brr_blobs.append(bytes(blob))
        directory.append((pitch, per_frame, frames))

    if len(tables) >= 0x3F:         # the mailbox's MB_VOICE_SET carries a context in 6 bits, $3F none
        sys.exit("voices: %d contexts do not fit the mailbox's 6 bits" % len(tables))
    head = 16 + 256 + 3 * 136 * len(tables)
    dir_at = head
    brr_at = dir_at + 11 * len(clips)
    out = bytearray(b"RVOX" + bytes([1]))
    out += struct.pack("<I", dir_at)[:3] + struct.pack("<HH", len(clips), len(tables))
    out += bytes(16 - len(out)) + bytes(ctx_of)
    for t in tables:
        for clip, pri in t:
            out += struct.pack("<HB", clip, pri)
    at = brr_at
    for blob, (pitch, per_frame, frames) in zip(brr_blobs, directory):
        out += struct.pack("<I", at)[:3] + struct.pack("<HHHH", len(blob), pitch, per_frame, frames)
        at += len(blob)
    for blob in brr_blobs:
        out += blob
    open(args.out, "wb").write(out)
    info = {
        "contexts": {"%02X:%d:%d" % k: ["%02X" % c for c in sorted(v)] for k, v in sorted(ctx.items())},
        "clips": len(clips),
        "bytes": len(out),
        "unresolved": "voices the code reads from a table before SoundCommand (A not known to the code map)",
    }
    json.dump(info, open(os.path.splitext(args.out)[0] + ".json", "w"), indent=1)
    print("%s: %d contexts, %d clips, %d bytes" % (args.out, len(tables), len(clips), len(out)))


if __name__ == "__main__":
    main()
