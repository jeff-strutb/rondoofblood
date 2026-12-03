#!/usr/bin/env python3
"""menu_scenes.py -- the scene screens' build-time data for snes/engine/menu_*.s, read from the disc (tools/snes/assets/disc.py).

    python3 tools/snes/engine/menu_scenes.py [--out DIR]

Writes into DIR (default build/snes/engine/menu/):
  menu_scene_data_a.inc   Maria's eight letters' patterns of the continue screen ($80 bytes a letter, the disc's 78:BB54, 1024 bytes)
  menu_scene_data_b.inc   the text overlays of scenes $58 and $5A: the six line places of tile memory (Scene58TextRows, Scene5ATextRows)
                          and the five 128-byte pattern rows each loads (Scene58PatternBlob, Scene5APatternBlob, 640 bytes)
  fronttiles.bin          the pattern words of the front-end scenes (4 and 6) after their load lists (a tile is 16 words, the PC Engine's
                          and the SNES's 4bpp layouts being the same: plane 0/1 bytes of a row in one word, planes 2/3 in the next eight)
                          with fronttiles.txt naming the ranges written; the package writer (package()) turns such a blob, a tile table
                          and a 128 x 32 map into a loader that menu_scene.s's MenuBulkAdd feeds to the bulk queue.
The pattern rows' tables are read where the original's routines read them (asm/rondo/menu/scene_text_c.s, scene_copies.s):
the line places 6B:8E72 (scene $58, loaded as disc scene $59) and 6B:8D84 (scene $5A, disc scene $5B), six words; the rows $B980, $B380, $B200, $B680, $B180 of the bank
mapped at $A000 (RAM bank base + $0A).
"""
import argparse
import os
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import disc  # noqa: E402
import video  # noqa: E402

ROWS = (0xB980, 0xB380, 0xB200, 0xB680, 0xB180)


def window(m, bank, addr, n):
    """n bytes of the RAM bank mapped at the $2000-aligned window that holds addr."""
    off = addr & 0x1FFF
    return bytes(m.bank[bank][off:off + n])


def bytes_lines(label, data, width=16):
    out = [f"{label}:"]
    for i in range(0, len(data), width):
        out.append("    .byte " + ", ".join(f"${b:02X}" for b in data[i:i + width]))
    return out


def scene_data(scene, rows_at):
    m = disc.Memory()
    m.start()
    m.scene(scene)
    rows = window(m, 0x6B, rows_at, 12)
    window_bank = 0x68 + 0x0A           # RAM base bank + $0A: what Scene58StepMapHw maps at $A000
    blob = b"".join(window(m, window_bank, a, 128) for a in ROWS)
    return rows, blob


def package(name, tile_words, lut, map_words, regions, palmap):
    """The assembly of one scene package: its loader (display off, through the bulk queue) and its data. tile_words: [(first VRAM word,
    bytes)] already in the SNES layout; lut: 2048 words; map_words: 128 x 32 entries; regions: [(PCE word, SNES word, length, slot)];
    palmap: 16 bytes. Returned as text for a file in build/snes/engine/menu/ (needs the build to assemble that directory)."""
    L = [f'; scene package {name}: written by tools/snes/engine/menu_scenes.py', '.p816', '.include "menu_defs.inc"',
         f'.export MenuSceneLoad_{name}', '.segment "CODE"', '.a8', '.i8']
    for i, (_, data) in enumerate(tile_words):
        L += bytes_lines(f"{name}_tiles{i}", data)
    L += bytes_lines(f"{name}_lut", b"".join(w.to_bytes(2, "little") for w in lut))
    L += bytes_lines(f"{name}_map", b"".join(w.to_bytes(2, "little") for w in map_words))
    L += bytes_lines(f"{name}_pal", bytes(palmap))
    L += [f"MenuSceneLoad_{name}:"]
    for i, (at, data) in enumerate(tile_words):
        n = len(data)
        for k in range(0, n, 0x800):
            c = min(0x800, n - k)
            L += ["    rep #$20", ".a16", f"    lda #${at + k // 2:04X}", "    sta f:EngVqArg",
                  f"    lda #.loword({name}_tiles{i} + ${k:X})", "    sta f:EngVqArg+2",
                  f"    lda #${c:04X}", "    sta f:EngVqArg+5", "    sep #$20", ".a8",
                  f"    lda #^{name}_tiles{i}", "    sta f:EngVqArg+4", "    jsr MenuBulkAdd"]
    L += ["    jsl BulkSubmit__L", "    rts"]
    return "\n".join(L) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(TOP, "build", "snes", "engine", "menu"))
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)

    m = disc.Memory()
    m.start()
    maria = window(m, 0x78, 0xBB54, 1024)
    with open(os.path.join(a.out, "menu_scene_data_a.inc"), "w") as f:
        f.write("; Maria's letters, 78:BB54: tools/snes/engine/menu_scenes.py\n" + "\n".join(bytes_lines("", maria)[1:]) + "\n")

    r58, b58 = scene_data(0x59, 0x8E72)
    r5a, b5a = scene_data(0x5B, 0x8D84)
    with open(os.path.join(a.out, "menu_scene_data_b.inc"), "w") as f:
        f.write("; tools/snes/engine/menu_scenes.py\n")
        f.write("\n".join(bytes_lines("Scene58TextRows", r58) + bytes_lines("Scene5ATextRows", r5a)
                          + bytes_lines("Scene58PatternBlob", b58) + bytes_lines("Scene5APatternBlob", b5a)) + "\n")

    m = disc.Memory()
    m.start()
    v = video.Video(m, 0)
    m.on_call = v.call
    m.scene(4)
    m.scene(6)
    ranges, start = [], None
    words = bytearray()
    for i in range(0x8000):
        w = v.vram[i]
        if w is not None and start is None:
            start = i
        if w is None and start is not None:
            ranges.append((start, i - 1))
            start = None
        words += (w or 0).to_bytes(2, "little")
    if start is not None:
        ranges.append((start, 0x7FFF))
    open(os.path.join(a.out, "fronttiles.bin"), "wb").write(bytes(words))
    open(os.path.join(a.out, "fronttiles.txt"), "w").write("\n".join(f"${s:04X}-${e:04X}" for s, e in ranges) + "\n")
    print(f"menu_scenes: Maria 1024 bytes; scene $58 rows {r58.hex()} ($5A: {r5a.hex()}); front-end tiles {len(ranges)} ranges")


if __name__ == "__main__":
    main()
