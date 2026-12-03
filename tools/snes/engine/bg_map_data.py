#!/usr/bin/env python3
"""bg_map_data.py -- the build-time data of the background map subsystem (snes/engine/bg_map_*.s).

    python3 tools/snes/engine/bg_map_data.py [--out DIR]

Writes into build/snes/engine/bg_map/ (or DIR):

  blk_NN.bin   the tile blocks of one stage's block set: 512 blocks of 16 PC Engine tilemap words
               (palette << 12 | tile, low byte first), 32 bytes a block, block n of bank bit b at
               (b * 256 + n) * 32. This is what CopyTileBlockToVram's `A` and carry pick from
               (the original's banks $73 and $74 at $C000, vram_update.s). NN counts the distinct sets.
  bg_map_dir.inc   the directory the code includes: one far pointer a zStage value (bit 7 = secret stage),
               0 where the stage has none.
  bg_map_xlat_probe.txt   what the sets cost, for the notes.

Stage numbers: zStage 0 to $10 are the normal stages (StageScenes, kernel table $74B1), $80 + i the secret
stages (StageScenesSecret, $74C2); tools/snes/assets/disc.py's `stage(s, c, secret)` loads either. Sets that
the disc's tables do not give (the load reads another table's bytes) hold the same bytes as one loaded
without any stage: those are left out.

The PC Engine words are the game's own data (the terrain read needs them as they are). The SNES words for the
same blocks are the room converter's (tools/snes/assets/room.py `extra_words`), made by the bg_load owner's
room conversion with the words of `extra_words()` below passed as `extra`; xlat_encode() writes that table in
the form the run-time lookup (BgMapXlat) reads. See snes/engine/bg_map_NOTES.txt "ROOM TABLE".
"""
import argparse
import hashlib
import os
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import blocks  # noqa: E402
import disc  # noqa: E402

NORMAL = list(range(0, 0x11))
SECRET = list(range(0, 0x20))
JUNK = "8c6ec10e"           # the md5 prefix of what a load leaves with no stage scene in it


def blob_of(memory):
    return b"".join(bytes(memory.bank[b][:8192]) for b in blocks.BANKS)


def stage_sets():
    """{zStage: bytes (16 KB)} for every stage the disc's tables name."""
    out = {}
    for secret, rng in ((False, NORMAL), (True, SECRET)):
        for s in rng:
            try:
                m = disc.Memory()
                m.start()
                m.stage(s, 0, secret=secret)
            except ValueError:
                continue
            b = blob_of(m)
            if hashlib.md5(b).hexdigest()[:8] == JUNK:
                continue
            out[(0x80 if secret else 0) | s] = b
    return out


def extra_words(stage_blob):
    """The PC Engine tilemap words of a stage's block set, for a room conversion's `extra` argument."""
    return sorted({stage_blob[i] | stage_blob[i + 1] << 8 for i in range(0, len(stage_blob), 2)})


def xlat_encode(pce_to_snes):
    """The room table of snes/engine/bg_map_NOTES.txt: {pce word: snes word} -> bytes.

      +0 word  tmin, the lowest PC Engine tile number named
      +2 word  tcount, tiles from tmin on (the table's width)
      +4       tcount words: byte offset (from the end of this index) of the tile's list, $FFFF none
      then     the lists, 3 bytes an entry: palette | $80 when last, SNES word low, high
    A word whose tile is outside the index, or whose palette is not in its tile's list, reads as the SNES word 0."""
    by_tile = {}
    for w, s in pce_to_snes.items():
        by_tile.setdefault(w & 0x7FF, {})[w >> 12] = s
    if not by_tile:
        return struct.pack("<HH", 0, 0)
    tmin, tmax = min(by_tile), max(by_tile)
    index, lists = [], bytearray()
    for t in range(tmin, tmax + 1):
        if t not in by_tile:
            index.append(0xFFFF)
            continue
        index.append(len(lists))
        items = sorted(by_tile[t].items())
        for i, (pal, s) in enumerate(items):
            lists += bytes([pal | (0x80 if i == len(items) - 1 else 0)]) + struct.pack("<H", s)
    return struct.pack("<HH", tmin, tmax - tmin + 1) + b"".join(struct.pack("<H", v) for v in index) + bytes(lists)


def native_runs(lo_name, hi_name):
    """The port's addresses of the original's bytes from the address of lo_name up to (not including) hi_name's, as
    [(address, length)] runs in ascending order (state.map places the original's pieces apart: nothing in between is
    state of that range)."""
    sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
    import statemap
    m = statemap.Map()
    names = statemap.ram_names()
    lo, hi = names[lo_name] - 0x2000, names[hi_name] - 0x2000
    addrs = sorted(m.native[o] for o in range(lo, hi) if o in m.native)
    runs = []
    for a in addrs:
        if runs and runs[-1][0] + runs[-1][1] == a:
            runs[-1][1] += 1
        else:
            runs.append([a, 1])
    return runs


def reset_include():
    """bg_map_reset.inc: the runs ClearScreenState and ResetGameState zero (video.s: ClearScreenState block-fills
    ScrollXFrac to ScrollStateClearEnd; ResetGameState LevelStreamLo to LevelAxis + 1 and GameRamStart to GameRamClearEnd)."""
    out = []
    for label, lo, hi in (("BgmRunsScroll", "ScrollXFrac", "ScrollStateClearEnd"),
                          ("BgmRunsLevel", "LevelStreamLo", "LevelAxis"),
                          ("BgmRunsGame", "GameRamStart", "GameRamClearEnd")):
        runs = native_runs(lo, hi)
        if label == "BgmRunsLevel":              # LevelAxis + 1: the original's block fill is inclusive of the byte after LevelAxis
            sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
            import statemap
            m = statemap.Map()
            o = statemap.ram_names()["LevelAxis"] - 0x2000 + 1
            runs += [[m.native[o], 1]] if o in m.native else []
            runs.sort()
        out.append(f"{label}:                    ; {len(runs)} runs from {lo} up to {hi}")
        out += [f"    .word ${a:04X}, {n}" for a, n in runs]
        out.append("    .word 0, 0")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "bg_map"))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    sets = stage_sets()
    uniq, order = {}, []
    for z in sorted(sets):
        h = hashlib.md5(sets[z]).hexdigest()
        if h not in uniq:
            uniq[h] = len(order)
            order.append(sets[z])
    for n, b in enumerate(order):
        open(os.path.join(a.out, f"blk_{n:02d}.bin"), "wb").write(b)
    lines = [f"; made by tools/snes/engine/bg_map_data.py: {len(order)} block sets of {len(order[0]) if order else 0} bytes",
             "; BgmBlockDir: far pointer of the block set of zStage (bit 7: secret stage), $000000 none"]
    for z in range(256):
        if z in sets:
            n = uniq[hashlib.md5(sets[z]).hexdigest()]
            lines.append(f"    .faraddr BgmBlob{n:02d}")
        else:
            lines.append("    .faraddr 0")
    eng = os.path.join(TOP, "snes", "engine")
    head = ("; Made by tools/snes/engine/bg_map_data.py; see snes/engine/bg_map_NOTES.txt (DATA).\n.p816\n")
    open(os.path.join(eng, "bg_map_dir.s"), "w").write(
        head + ".export BgmBlockDir\n.segment \"CODE\"\nBgmBlockDir:\n" + "\n".join(lines[2:]) + "\n")
    runs = reset_include()
    names = [l.split(":")[0] for l in runs.splitlines() if l.startswith("Bgm")]
    open(os.path.join(eng, "bg_map_runs.s"), "w").write(
        head + ".export " + ", ".join(names) + "\n.segment \"CODE\"\n" + runs)
    # the thin source files the build assembles (one set of 16 KB each, so two share a bank)
    eng = os.path.join(TOP, "snes", "engine")
    for n in range(len(order)):
        p = os.path.join(eng, f"bg_map_blk_{n:02d}.s")
        open(p, "w").write(
            f"; The tile block set {n} of the background map (tools/snes/engine/bg_map_data.py): 512 blocks of 16 PC Engine\n"
            f"; tilemap words, 32 bytes a block (snes/engine/bg_map_NOTES.txt, DATA).\n"
            f".p816\n.export BgmBlob{n:02d}\n.segment \"CODE\"\n"
            f"BgmBlob{n:02d}:\n    .incbin \"build/snes/engine/bg_map/blk_{n:02d}.bin\"\n")
    with open(os.path.join(a.out, "bg_map_xlat_probe.txt"), "w") as f:
        f.write(f"{len(sets)} stages, {len(order)} distinct block sets, {sum(len(b) for b in order)} bytes\n")
        for z in sorted(sets):
            f.write(f"zStage ${z:02X} -> set {uniq[hashlib.md5(sets[z]).hexdigest()]:02d}, "
                    f"{len(extra_words(sets[z]))} distinct tilemap words\n")
    print(open(os.path.join(a.out, "bg_map_xlat_probe.txt")).read())


if __name__ == "__main__":
    main()
