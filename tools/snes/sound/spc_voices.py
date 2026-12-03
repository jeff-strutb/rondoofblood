#!/usr/bin/env python3
"""spc_voices.py -- the in-game ADPCM voices as BRR sample sets for the SPC700, held per context.

    python3 tools/snes/sound/spc_voices.py [--refresh] [--only IMAGE:SET:CHAR ...]

On the PC Engine a voice (sound command $62 up, SoundStartVoice) is a span of the 64 KB ADPCM image that
AdpcmLoad last put in ADPCM memory: SoundVoicesFirst ($62-$E9) or SoundVoicesSecond ($72-$93 on stages $0C
up) give its priority, address, length and rate; for the second character (zCharacter bit 0) every second-set
voice and the first set's above $70 start $3FF6 on (SoundVoiceAddressBack). So a voice's sound is the image's
bytes at that span, decoded from the MSM5205's start ($800, step 0), then converted to BRR here.

Which voices can play with which image comes from the code: the decomp's code map (tools/rondo/codemap.py)
follows every memory the game builds and knows A where the code calls SoundCommand (the result is cached in
build/snes/sound/spc_voiceuse.json; --refresh makes it again). A memory's voices go with the image its mode loads:
a stage's (StageAdpcm/StageAdpcmSecret + character), the boss's ($22 + character), the menus' ($24). The A values
the code takes from a table are read from the tables listed below; those it passes through a vector the code map
cannot follow (ex_setvec) are listed in spc_voices.json under "unresolved", and a voice with no clip in the set
loaded plays nothing.

The SPC700 has 64 KB, of which the sample sets get SET_BYTES (spc_core.json). A context's clips that do not fit are
split into several sets, filled in command order (the player's own voices, commands $62-$70, come first), each
loaded as a unit: the context's first set at AdpcmLoad, another when the game's section calls SoundLoadSet.

Outputs (build/snes/sound/): spc_sets.bin (every set, in the loader's block format: spc_data.py), spc_rom.s
(the ROM data the S-CPU side reads: the driver, the core, the set table, the context tables) and
spc_voices.json (the report).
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
import spc_data     # noqa: E402

TRACK02 = os.path.join(TOP, "build", "rondo", "disc", "track02.bin")
OUT = os.path.join(TOP, "build", "snes", "sound")
USE = os.path.join(OUT, "spc_voiceuse.json")
KERNEL_SECTOR, KERNEL_BASE, TRACK_START = 0x43, 0x4000, 0xF32
ADPCM_RECORDS = 0x7135
STAGE_ADPCM, STAGE_ADPCM_SECRET = 0x7230, 0x7241
ADPCM_BOSS, ADPCM_MENU = 0x22, 0x24
DRIVER_SECTOR, DRIVER_BASE = 0x4D, 0x8000
VOICES_FIRST, VOICES_SECOND = 0xB914, 0xBC44
FIRST, LAST, SECOND_FIRST, SECOND_LAST = 0x62, 0xE9, 0x72, 0x93
SOUND_COMMAND, VEC_SOUND_COMMAND = 0x4393, 0x401B
FRAME_HZ = 60.0988               # the NTSC SNES's frame rate
BRRENC = os.path.join(OUT, "spc_brrenc")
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
        # the image AdpcmLoadFixed loads (no record of AdpcmRecords names it) serves the modes outside the stages:
        # the commands the menus' and scenes' code can give, read from that image
        ctx.setdefault((FIXED_IMAGE, 0, ch), set()).update(menu)
    return ctx


STEPS = [16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
         157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
         1060, 1166, 1282, 1411, 1552]
INDEX = [-1, -1, -1, -1, 2, 4, 6, 8]
FIXED_SECTOR, FIXED_COUNT = 0x10AB + 0x20, 0x20     # AdpcmLoadFixed: $20 sectors from $20 past disc address $10AB
FIXED_IMAGE = 0x3E                                  # the number this tool gives it (the records have 0-53)
MAX_SETS = 8                                        # sets a context may have (the S-CPU's table)


def rate_hz(code):
    """The ADPCM unit's rate for a rate byte (the BIOS's ad_play): 32087.5 / (16 - rate)."""
    return 32087.5 / (16 - (code & 0x0F))


def decode(data):
    """MSM5205 4-bit ADPCM to signed samples (the DAC's 10 bits, in 12-bit units), the high nibble first,
    from sample $800 and step 0 at the play's start."""
    sample, step, out = 0x800, 0, []
    for byte in data:
        for nib in (byte >> 4, byte & 15):
            st = STEPS[step]
            d = st >> 3
            if nib & 1:
                d += st >> 2
            if nib & 2:
                d += st >> 1
            if nib & 4:
                d += st
            sample = (sample + (-d if nib & 8 else d)) & 0xFFF
            step = max(0, min(48, step + INDEX[nib & 7]))
            out.append((sample & ~3) - 2048)
    return out


def build_brrenc():
    src = os.path.join(HERE, "spc_brrenc.c")
    if not os.path.exists(BRRENC) or os.path.getmtime(BRRENC) < os.path.getmtime(src):
        os.makedirs(OUT, exist_ok=True)
        subprocess.run(["cc", "-std=c11", "-O2", "-Wall", src, "-o", BRRENC], check=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--refresh", action="store_true")
    ap.add_argument("--only", nargs="*", default=[])
    args = ap.parse_args()
    try:
        data = open(TRACK02, "rb").read()
    except OSError:
        sys.exit("spc_voices: %s missing: run tools/rondo/disc.py first" % TRACK02)
    try:
        core = json.load(open(os.path.join(OUT, "spc_core.json")))
    except OSError:
        sys.exit("spc_voices: build/snes/sound/spc_core.json missing: run spc_data.py first")
    set_base, set_bytes, voice_first = core["set_base"], core["set_bytes"], core["voice_first"]
    build_brrenc()
    ker = lambda a: data[KERNEL_SECTOR * 2048 + a - KERNEL_BASE]
    drv = lambda a: data[DRIVER_SECTOR * 2048 + a - DRIVER_BASE]
    use, unresolved = voice_use(args.refresh)
    ctx = contexts(use, data)
    if args.only:
        want = {tuple(int(x, 16) for x in o.split(":")) for o in args.only}
        ctx = {k: v for k, v in ctx.items() if k in want}

    def record(n):
        r = [ker(ADPCM_RECORDS + 4 * n + k) for k in range(4)]
        return r[0] | r[1] << 8 | r[2] << 16, r[3]

    def image(n):
        if n == FIXED_IMAGE:
            addr, count = FIXED_SECTOR, FIXED_COUNT
        else:
            addr, count = record(n)
        sec = addr - TRACK_START
        return data[sec * 2048:(sec + count) * 2048]

    fixed = [FIXED_IMAGE]

    def entry(cmd, second):
        a = (VOICES_SECOND + 6 * (cmd - SECOND_FIRST)) if second else (VOICES_FIRST + 6 * (cmd - FIRST))
        return [drv(a + k) for k in range(6)]

    brr_cache = {}

    def brr_of(raw, rate):
        h = hashlib.sha1(raw + bytes([rate])).hexdigest()
        if h not in brr_cache:
            xs = [max(-32768, min(32767, round(v * SCALE))) for v in decode(raw)]
            blob = subprocess.run([BRRENC], input=struct.pack("<%dh" % len(xs), *xs), capture_output=True,
                                  check=True).stdout
            brr_cache[h] = (bytes(blob), round(rate_hz(rate) * 4096 / DSP_RATE))
        return h, brr_cache[h]

    sets, set_index, ctx_rows, report_ctx = [], {}, {}, {}
    for key in sorted(ctx):
        img, s2, ch = key
        im = image(img)
        rows = {}                                   # cmd -> (clip hash, priority)
        for cmd in range(FIRST, LAST + 1):
            second = bool(s2) and SECOND_FIRST <= cmd <= SECOND_LAST
            e = entry(cmd, second)
            if cmd not in ctx[key]:
                rows[cmd] = (None, e[0])
                continue
            addr, length, rate = e[1] | e[2] << 8, e[3] | e[4] << 8, e[5]
            if ch and (second or cmd - FIRST > 0x0E):
                addr = (addr + 0x3FF6) & 0xFFFF
            raw = (im + im)[addr:addr + length]         # the unit's address wraps at 64 KB
            h, _ = brr_of(raw, rate)
            rows[cmd] = (h, e[0])
        # the context's clips in command order, split into sets that each fit
        order = []
        for cmd in range(FIRST, LAST + 1):
            h = rows[cmd][0]
            if h is not None and h not in order:
                order.append(h)
        groups, cur, used = [], [], 0
        for h in order:
            n = len(brr_cache[h][0])
            if n > set_bytes:
                sys.exit("spc_voices: a clip of %d bytes is larger than a sample set (%d)" % (n, set_bytes))
            if used + n > set_bytes or len(cur) >= 256 - voice_first:
                groups.append(cur)
                cur, used = [], 0
            cur.append(h)
            used += n
        if cur:
            groups.append(cur)
        if len(groups) > MAX_SETS:
            sys.exit("spc_voices: context %02X:%d:%d needs %d sets" % (img, s2, ch, len(groups)))
        ids, where = [], {}
        for g in groups:
            sid = set_index.get(tuple(g))
            if sid is None:
                sid = set_index[tuple(g)] = len(sets)
                sets.append(list(g))
            ids.append(sid)
            where.update({h: (sid, slot) for slot, h in enumerate(g)})
        table = []
        for cmd in range(FIRST, LAST + 1):
            h, pri = rows[cmd]
            if h is None:
                table.append((0xFFFF, 0, 0, pri))
            else:
                sid, slot = where[h]
                table.append((sid, voice_first + slot, brr_cache[h][1], pri))
        ctx_rows[key] = (ids, table)
        report_ctx["%02X:%d:%d" % key] = {
            "clips": len(order), "sets": len(ids), "brr_bytes": sum(len(brr_cache[h][0]) for h in order),
            # the commands whose clip each set holds (SoundLoadSet n loads the n-th of these)
            "commands_by_set": [["%02X" % c for c in range(FIRST, LAST + 1) if rows[c][0] in g] for g in groups]}

    if len(ctx_rows) >= 0xFF:
        sys.exit("spc_voices: %d contexts" % len(ctx_rows))
    keys = sorted(ctx_rows)
    ctx_of = bytearray([0xFF] * 256)
    for n, (img, s2, ch) in enumerate(keys):
        ctx_of[img | s2 << 6 | ch << 7] = n
    # the clips' BRR, once each, in one pool; a set is its directory entries and the list of its clips
    pool, pool_at, clip_no = bytearray(), {}, {}
    for h in sorted(brr_cache, key=lambda x: min(i for i, g in enumerate(sets) if x in g)):
        clip_no[h] = len(clip_no)
        pool_at[h] = len(pool)
        pool += brr_cache[h][0]
    open(os.path.join(OUT, "spc_clips.bin"), "wb").write(pool)

    # THE SAMPLE SETS ARE MSU-1 DATA (spc_msu.bin, at SpcMsuBase in rondo.msu: tools/snes/logic/gamebuild.py). A set is its directory blob, the clip count and,
    # per clip, (SPC RAM address (2), the clip's offset (3)); a clip is its triplet count (2), its left-over bytes (1) and the BRR. Every offset is relative to the
    # start of spc_msu.bin, 24 bits. The ROM keeps only the driver, the core and SpcSetTable (each set's relative offset).
    set_blobs, rel = [], 0
    for n, g in enumerate(sets):
        at, dirs = set_base, bytearray()
        for slot, h in enumerate(g):
            dirs += struct.pack("<HH", at, at)
            at += len(brr_cache[h][0])
        if at > set_base + set_bytes:
            sys.exit("spc_voices: set %d is %d bytes" % (n, at - set_base))
        set_blobs.append((bytes(spc_data.blocks_blob([(spc_data.DIR + 4 * voice_first, bytes(dirs))])), g))
    set_at, rel = [], 0
    for blob, g in set_blobs:
        set_at.append(rel)
        rel += len(blob) + 1 + 5 * len(g)
    clip_at, rel2 = {}, rel
    for h in sorted(clip_no, key=clip_no.get):
        clip_at[h] = rel2
        rel2 += 3 + len(brr_cache[h][0])
    msu = bytearray()
    for n, (blob, g) in enumerate(set_blobs):
        at = set_base
        msu += blob + bytes([len(g)])
        for h in g:
            msu += struct.pack("<H", at) + struct.pack("<I", clip_at[h])[:3]
            at += len(brr_cache[h][0])
    for h in sorted(clip_no, key=clip_no.get):
        nb = len(brr_cache[h][0])
        msu += struct.pack("<HB", nb // 3, nb % 3) + brr_cache[h][0]
    assert len(msu) == rel2
    open(os.path.join(OUT, "spc_msu.bin"), "wb").write(bytes(msu))

    lines = [
        "; spc_rom.s -- written by tools/snes/sound/spc_voices.py: the SPC700's data in the cartridge, which snes/sound/spc/apu.s",
        "; reads. Place the segment SPCDATA in ROM (a 24-bit address is enough: nothing here is read with a 16-bit pointer). The voices' sample sets are NOT here:",
        "; they are spc_msu.bin, in the MSU-1's data file at SpcMsuBase; SpcSetTable has each set's offset in it.",
        ".p816", ".export SpcDriverImage, SpcDriverCode, SpcCoreBlob, SpcSetTable, SpcCtxOf, SpcCtxSets, SpcCtxCommands",
        ".export SpcContexts, SpcSetCount, SpcFixedImage, SpcVoiceFirst",
        "SpcContexts = %d" % len(keys), "SpcSetCount = %d" % len(sets),
        "SpcFixedImage = %d" % (fixed[0] if fixed else 0xFF), "SpcVoiceFirst = %d" % voice_first,
        ".segment \"SPCDATA\"",
        "; the driver's code: its length (2), then the bytes; it goes in through the IPL to $0600 and starts there",
        "SpcDriverImage:", "    .word SpcDriverEnd - SpcDriverCode", "SpcDriverCode:",
        "    .incbin \"%s\"" % os.path.join(OUT, "spc_driver.bin"), "SpcDriverEnd:",
        "; the core (tables, waveforms, sequences, noise) in the loader's block format",
        "SpcCoreBlob:", "    .incbin \"%s\"" % os.path.join(OUT, "spc_core.bin"),
        "; each set's offset in spc_msu.bin (24 bits)",
        "SpcSetTable:",
    ]
    for n in range(len(sets)):
        lines.append("    .faraddr %d" % set_at[n])
    lines += ["; the context of a load's key (image | second set << 6 | character << 7), $FF none", "SpcCtxOf:"]
    for r in range(0, 256, 16):
        lines.append("    .byte " + ",".join("$%02X" % v for v in ctx_of[r:r + 16]))
    lines += ["; each context's sets (16-bit set numbers, $FFFF none): %d of them" % MAX_SETS, "SpcCtxSets:"]
    for k in keys:
        ids = ctx_rows[k][0] + [0xFFFF] * (MAX_SETS - len(ctx_rows[k][0]))
        lines.append("    .word " + ",".join("$%04X" % v for v in ids))
    lines += ["; each context's commands $62-$E9: set (2, $FFFF none), sample number, pitch (2), priority (1)",
              "SpcCtxCommands:"]
    for k in keys:
        for sid, srcn, pitch, pri in ctx_rows[k][1]:
            lines.append("    .word $%04X\n    .byte $%02X\n    .word $%04X\n    .byte $%02X" % (sid, srcn, pitch, pri))
    open(os.path.join(OUT, "spc_rom.s"), "w").write("\n".join(lines) + "\n")

    info = {
        "contexts": report_ctx, "context_count": len(keys), "sets": len(sets),
        "set_sizes": [{"brr": sum(len(brr_cache[h][0]) for h in g), "clips": len(g)} for g in sets],
        "clips_unique": len(brr_cache), "brr_bytes_unique": len(pool), "set_budget": set_bytes, "fixed_image": fixed,
        "unresolved": {k: v for k, v in unresolved.items() if v},
        "commands_used": {"%02X:%d:%d" % k: ["%02X" % c for c in sorted(v)] for k, v in sorted(ctx.items())},
    }
    json.dump(info, open(os.path.join(OUT, "spc_voices.json"), "w"), indent=1)
    print("spc_voices: %d contexts, %d unique clips (%d bytes of BRR in the ROM), %d sets (budget %d bytes each, the "
          "largest %d); AdpcmLoadFixed loads image %s"
          % (len(keys), len(brr_cache), len(pool), len(sets), set_bytes,
             max(x["brr"] for x in info["set_sizes"]), fixed))


if __name__ == "__main__":
    main()
