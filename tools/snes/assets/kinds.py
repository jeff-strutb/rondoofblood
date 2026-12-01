#!/usr/bin/env python3
"""kinds.py -- which of the game's graphics are background tiles and which are sprite cells.

A pattern word in VRAM is a background tile's when a tilemap word names it, and a sprite
cell's when a sprite frame does; its address alone does not say. For each stage, from the
disc:

  background tiles   the tiles of the blocks of the stage's screens (maps.py, blocks.py):
                     every screen the stage's level maps name (sections.py); a map's 0
                     is an empty place
  sprite cells       the cells of every part of every frame of the stage's sprite sets
                     (sprites.py), for the character given

and each entry of each VRAM list the stage can run (video.py: its load lists and the two
tables of its overlay) is then sprite data, background data, both or neither, by what names
the words it writes past the tilemap and the sprite table ($1100 up).

    python3 tools/snes/assets/kinds.py [CHARACTER]
    python3 tools/snes/assets/kinds.py sections [CHARACTER]

The second form goes section by section, where the question has an answer: a word the
section's own map names is background there, whatever else names it.
"""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import blocks  # noqa: E402
import disc  # noqa: E402
import maps  # noqa: E402
import sections  # noqa: E402
import sprites  # noqa: E402
import video  # noqa: E402

STAGES = (0x00, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x10)
# Maps whose sections bring their own block tables, loaded in the middle of the stage: forced in
# the emulator without that load, the game builds no map for them (stage 0's second and third).
OWN_LOAD = {(0x00, 1), (0x00, 2)}


def background_words(memory, stage):
    """The VRAM words of every tile the stage's screens use, and the blocks they use. The screens
    are the ones the stage's level maps name (sections.py)."""
    mp = maps.Maps(memory)
    known = blocks.blocks(memory)
    used, words = set(), set()
    all_maps = sections.Sections(memory).maps()
    held = {n: one for n, one in all_maps.items() if (stage, n) not in OWN_LOAD}
    screens = sorted(set(b for one in held.values() for b in one) - {0})        # 0 is a map's empty place
    for s in screens:
        for row in mp.screen(s):
            used.update(row)
    for key in used:
        for w in known[key]:
            words.update(range((w & 0xFFF) * 16, (w & 0xFFF) * 16 + 16))
    return {a for a in words if a < 0x8000}, used, len(screens), sorted(set(all_maps) - set(held))


def sprite_words(memory):
    """The VRAM words of every cell the stage's sprite frames use."""
    cells = set()
    for frames in sprites.Frames(memory).sets().values():
        for frame in frames:
            for flags, _, _, pattern, attr in frame:
                w, h = sprites.size(flags)
                p = ((pattern | ((attr & 0x70) >> 4) << 8) >> 1) & 0x3FF
                if w == 32:
                    p &= ~1
                p &= ~2 if h == 32 else ~6 if h == 64 else ~0
                cells.update((p + cx + 2 * cy) & 0x3FF for cy in range(h // 16) for cx in range(w // 16))
    return {c * 64 + i for c in cells for i in range(64) if c * 64 + i < 0x8000}, len(cells)


def section_background(memory, step):
    """The VRAM words of every tile the screens of one level map use."""
    mp = maps.Maps(memory)
    known = blocks.blocks(memory)
    words = set()
    for screen in set(sections.Sections(memory).map(step)) - {0}:
        for row in mp.screen(screen):
            for key in row:
                for w in known[key]:
                    words.update(range((w & 0xFFF) * 16, (w & 0xFFF) * 16 + 16))
    return {a for a in words if a < 0x8000}


def by_section(character):
    """For each section: of the pattern words its loads and its start list leave in VRAM, how many
    are background by its own map, how many of the rest a sprite frame names, and how many nothing
    names. A word both name is background: the map does draw it, and the frame belongs to an
    object the section does not have."""
    total = collections.Counter()
    for stage in STAGES:
        m = disc.Memory()
        v = video.Video(m, 0)
        m.start()
        m.stage(stage, character)
        sp, _ = sprite_words(m)
        s = sections.Sections(m)
        line = []
        for step in s.maps():
            if (stage, step) in OWN_LOAD:
                continue
            bg = section_background(m, step)
            one = video.Video(m, 0)
            m.on_call = None
            one.vram = list(v.vram)
            video.run_numbered(one, m, s.start_list(step))
            words = [a for a in range(0x1100, 0x8000) if one.vram[a] is not None]
            b = sum(1 for a in words if a in bg)
            both = sum(1 for a in words if a in bg and a in sp)
            sprite = sum(1 for a in words if a not in bg and a in sp)
            total.update(background=b, sprite=sprite, neither=len(words) - b - sprite, both=both)
            line.append(f"{step}: {b}/{sprite}/{len(words) - b - sprite} ({both})")
        print(f"stage {stage:02X}: " + "; ".join(line))
    print("each section: background / sprite / neither words (of the background, also named by a frame)")
    print("all sections: " + ", ".join(f"{k} {c}" for k, c in sorted(total.items())))


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "sections":
        by_section(int(sys.argv[2]) if len(sys.argv) > 2 else 0)
        return
    character = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    total = collections.Counter()
    for stage in STAGES:
        m = disc.Memory()
        v = video.Video(m, 0)
        m.start()
        m.stage(stage, character)
        bg, used, screens, outside = background_words(m, stage)
        sp, cells = sprite_words(m)
        kinds = collections.Counter()
        for one in [v] + list(video.tables(m, 0).values()):
            for _, _, wrote in one.entries:
                words = [a for a in wrote if a >= 0x1100]
                s, b = any(a in sp for a in words), any(a in bg for a in words)
                kinds["tilemap or sprite table" if not words else "both" if s and b else
                      "sprite" if s else "background" if b else "neither"] += 1
        total.update(kinds)
        print(f"stage {stage:02X}: {screens} screens use {len(used)} of 512 blocks and {len(bg) // 16} tiles; "
              f"{cells} sprite cells; {len(bg & sp)} words named as both; list entries: "
              + ", ".join(f"{k} {c}" for k, c in sorted(kinds.items()))
              + (f"; maps left out, whose sections load their own tables: {outside}" if outside else ""))
    print("all stages: " + ", ".join(f"{k} {c}" for k, c in sorted(total.items())))


if __name__ == "__main__":
    main()
