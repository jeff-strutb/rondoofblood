#!/usr/bin/env python3
"""playdata.py -- the play test cartridge's data (snes/test/playshow.s): Stage 0's background, Richter's sprite
frames and graphics, and the game's state at a frame end of a film of the original, made on the host.

    python3 tools/snes/assets/playdata.py RUN_DIR START --out DIR

RUN_DIR is a film of tools/snes/measure (tools/snes/scripts/pce/film_00.txt). START is a core frame: the state the
cartridge starts from is the original's at the game frame end made in core frame START (the frame end whose
`frames` is START - 1: base RAM as the film's record of it holds it), and the video memory and colours are the
film's record of core frame START as they stand at that frame end (the record's memory as the core frame began,
with every write of the record made before the frame end's SATB ask applied). Writes into DIR:

  play.bin      the data at ROM offset $10000 on (the S-CPU and the SA-1 see it at $C1:0000 on), each piece
                inside one 64 KB bank:
                  the background's tiles and its 64 x 64 map (tools/snes/assets/room.py 00 0 00 --from-dump --bat
                  on the start's video memory, as filmdata.py converts the background), the 512 bytes of colour
                  (the background's 128 by room.py's map of SNES positions to PC Engine entries; sprite palettes
                  0-7 the PC Engine's sprite palettes 0-7, background.snes_colour), the HDMA table of the layer's
                  scroll by line (tools/snes/assets/bands.py's model of the start's base RAM), the sprite cells at
                  the start (the OBJ table's first two rows, 4 KB: see CELLS), every player list's converted
                  cells, the state at the start laid out by snes/game/state.map (internal RAM $3000-$36FF, then
                  BW-RAM $6100-$7FFF; every byte the map places from the original's base RAM, every other byte 0),
                  and the terrain read's two tables (tools/snes/logic/terraindata.py)
  play.inc      the constants the cartridge takes (where each piece is, and its size)
  tables.inc    the tables the S-CPU reads in bank $00: Richter's sprite frames (PlayFrames) and the run lists
                of the player's VRAM lists (PlayLists), in snes/test/playshow.s's form
  playdata.json what was made and checked

Richter's sprites. Slot 0 draws with sprite set 0 (sprites.py: SpriteSetTable's frames, read from the disc as
Richter's stage 0 loads it). Every part of every frame of set 0 names cells $182-$187 (the player's cells, VRAM
$6080-$61FF, which his frame's VRAM list writes: player.py) or $1A0-$1A7 (written by nothing in the film's play:
their contents at the start are kept); checked, as is that each player list writes whole cells of $182-$187 only.
On the SNES (docs/rondo/SNES_PLAN.md 10 and 12, 16 x 16 OBJ): cell $182 + k is OBJ table slot k (k = 0-5) and
$1A0 + k slot 8 + k, slot s being tiles (s / 8) x 32 + (s % 8) x 2 from the OBJ table at VRAM word $4000
(still.py's layout). A player list becomes a run list of costs.s's LoadCells (VRAM word address, source long,
count; $FFFF ends it), two runs (top tiles, bottom tiles) for each stretch of consecutive cells it writes; its
price by tools/snes/costs.py's measured formula (objplan.py's: fixed 9,912 + set-up 292 + 235 + 8.2458 a byte
+ 469 a run, with the sprite table) must be at most 85% of the 50,350-clock vertical blank.

A frame's record in PlayFrames (the address of frame f's at PlayFrames + 2f, 0 for frame 0, which is not drawn):
a count of parts, then per part 10 bytes and its cells: dy, dx facing right, dx facing left (each a 16-bit
signed word: EmitObjectSprites' offsets, the left one MIRROR_WIDTH less dx, sprites.py's emit), the part's flags (its
attribute high byte), its attribute byte, X_MIN for its width, the count of its 16 x 16 cells; then per cell 5
bytes: the OBJ tile, its X offset in the part unflipped and flipped, its Y offset unflipped and flipped.

Exit 1 when a check fails.
"""
import argparse
import json
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
import background  # noqa: E402
import bands  # noqa: E402
import disc  # noqa: E402
import film  # noqa: E402
import objplan  # noqa: E402
import player  # noqa: E402
import sprites  # noqa: E402
import statemap  # noqa: E402
import terraindata  # noqa: E402

ROM_AT = 0x10000                # play.bin's ROM offset, $C1:0000 to both processors
OBJ_AT = 0x4000                 # the OBJ table's VRAM word address
CELLS = {0x182 + k: k for k in range(6)} | {0x1A0 + k: 8 + k for k in range(8)}
FIXED, SETUP, LOADER, PER_BYTE, PER_RUN, BLANK = 9912, 292, 235, 8.2458, 469, 50350
CAP = 0.85 * BLANK
IRAM = (0x3000, 0x3700)
BWRAM = (0x6100, 0x8000)


def slot_tile(s):
    return (s // 8) * 32 + (s % 8) * 2


class Rom:
    def __init__(self):
        self.b = bytearray()

    def put(self, data):
        at = ROM_AT + len(self.b)
        if at // 0x10000 != (at + len(data) - 1) // 0x10000:
            self.b += b"\xff" * (0x10000 - at % 0x10000)
            at = ROM_AT + len(self.b)
        self.b += data
        return 0xC00000 + at


def start_record(run, start):
    """The film's record of core frame START, its frame end's base RAM, and its video memory and colours as they
    stand at that frame end."""
    for r in film.records(run):
        if r["frame"] != start:
            continue
        ends = [e for e in r["ends"] if e["frame"] == start - 1]
        asks = [w for w in r["writes"] if w[0] == 4]
        if len(ends) != 1 or len(r["ends"]) != 1 or len(asks) != 1:
            raise SystemExit(f"playdata: core frame {start} holds {len(r['ends'])} frame ends and {len(asks)} SATB asks, not one")
        vram, pal = list(r["vram"]), list(r["pal"])
        for kind, addr, value, clock in r["writes"]:
            if clock >= asks[0][3]:
                break
            if kind == 0:
                vram[addr] = value
            elif kind == 1:
                pal[addr] = (pal[addr] & 0x100) | value
            elif kind == 2:
                pal[addr] = (pal[addr] & 0xFF) | (value & 1) << 8
        return r, ends[0]["zp"], vram, pal
    raise SystemExit(f"playdata: the film has no record of core frame {start}")


def main():
    ap = argparse.ArgumentParser(description="the play test cartridge's data")
    ap.add_argument("run")
    ap.add_argument("start", type=int)
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    failed, report = [], {"start_core_frame": a.start}
    r, zp, vram, pal = start_record(a.run, a.start)

    # The background, as filmdata.py converts it, from the start's memory.
    body = b"".join(w.to_bytes(2, "little") for w in vram) + b"".join(w.to_bytes(2, "little") for e in r["sat"] for w in e)
    body += b"".join(w.to_bytes(2, "little") for w in pal) + b"".join(struct.pack("<I", v) for v in r["regs"])
    open(os.path.join(a.out, "start.video"), "wb").write(body)
    bg = os.path.join(a.out, "bg")
    p = subprocess.run([sys.executable, os.path.join(HERE, "room.py"), "00", "0", "00", "--from-dump",
                        os.path.join(a.out, "start"), "--bat", "--out", bg], capture_output=True, text=True, timeout=600)
    if p.returncode:
        raise SystemExit("playdata: room.py failed\n" + p.stdout + p.stderr)
    meta = json.load(open(os.path.join(bg, "meta.json")))
    tiles = open(os.path.join(bg, "tiles.bin"), "rb").read()
    bat = open(os.path.join(bg, "bat.bin"), "rb").read()
    if len(tiles) > 0x8000 or meta["palettes"] > 8 or len(bat) != 8192:
        raise SystemExit(f"playdata: the background needs {len(tiles) // 32} tiles and {meta['palettes']} palettes")
    cg = [0] * 256
    cg[0] = background.snes_colour(pal[0])
    for k, positions in enumerate(meta["snes_to_pce"][:8]):
        for j, e in enumerate(positions):
            if j and e is not None:
                cg[k * 16 + j] = background.snes_colour(pal[e[0] * 16 + e[1]])
    for n in range(8):
        for i in range(16):
            cg[128 + 16 * n + i] = background.snes_colour(pal[256 + 16 * n + i])
    report["background"] = {"tiles": len(tiles) // 32, "palettes": meta["palettes"], "room": p.stdout.strip()}
    model = bands.model(bytes(32 * 8192) + zp + bytes(8))
    hdma = bands.hdma(model["lines"])
    report["bands"] = {"effect": model["effect"], "line": model["line"], "hdma_bytes": len(hdma)}

    # Richter's frames, lists and cells, from the disc as stage 0 loads it for him.
    m = disc.Memory()
    m.start()
    m.stage(0, 0)
    m.on_call = None
    fr = sprites.Frames(m)
    frames = fr.sets()[0]
    mirror = [fr.byte(sprites.MIRROR_WIDTH + w) for w in (0, 1)]
    xmin = [fr.byte(sprites.X_MIN + w) for w in (0, 1)]
    pl = player.Player(m)
    lists = player.player_lists(m, zp[0x2F])
    used_lists = set()
    frame_recs = []
    for f in range(len(frames)):
        if f == 0:
            frame_recs.append(None)
            continue
        L = pl.list_for(f)
        if L not in lists:
            failed.append(f"frame {f} names VRAM list {L:02X}, which is not a player list")
        used_lists.add(L)
        rec = bytearray((len(frames[f]),))
        for flags, dy, dx, pattern, pattr in frames[f]:
            wide = flags & 1
            w, h = (32 if wide else 16), (16, 32, 64, 64)[(flags >> 4) & 3]
            pn = pattern | ((pattr & 0x70) >> 4) << 8
            p0 = (pn >> 1) & 0x3FF
            if w == 32:
                p0 &= ~1
            if h == 32:
                p0 &= ~2
            if h == 64:
                p0 &= ~6
            cols, rows = w // 16, h // 16
            sext = lambda v: v - 256 if v & 0x80 else v  # noqa: E731
            left = (mirror[wide] - dx) & 0xFF
            rec += struct.pack("<hhhBBBB", sext(dy), sext(dx), sext(left), flags, pattr, xmin[wide], cols * rows)
            for cy in range(rows):
                for cx in range(cols):
                    c = (p0 + cx + 2 * cy) & 0x3FF
                    if c not in CELLS:
                        failed.append(f"frame {f} names cell ${c:03X}, outside the player's")
                        continue
                    rec += bytes((slot_tile(CELLS[c]), 16 * cx, 16 * (cols - 1 - cx), 16 * cy, 16 * (rows - 1 - cy)))
        frame_recs.append(bytes(rec))

    rom = Rom()
    tiles_at = rom.put(tiles)
    map_at = rom.put(bat)
    cg_at = rom.put(b"".join(w.to_bytes(2, "little") for w in cg))
    hdma_at = rom.put(hdma)
    # The OBJ table's first two rows at the start: slots 0-5 and 8-15 from the start's cells.
    objimg = bytearray(2 * 32 * 32 * 2)     # 2 rows of cells = 4 rows of 16 tiles, 32 bytes a tile
    for c, s in CELLS.items():
        q = objplan.snes_cell(tuple(vram[64 * c:64 * c + 64]))
        t = slot_tile(s)
        for i, (dt) in enumerate((0, 1, 16, 17)):
            objimg[32 * (t + dt):32 * (t + dt) + 32] = q[i]
    obj_at = rom.put(bytes(objimg))
    # Each player list as runs.
    list_runs, prices = {}, {}
    for L in sorted(used_lists):
        if L not in lists:
            continue
        words = lists[L]
        cells = sorted({ad // 64 for ad in words})
        for c in cells:
            if c not in range(0x182, 0x188) or any(64 * c + i not in words for i in range(64)):
                failed.append(f"list {L:02X} writes part of cell ${c:03X} or a cell outside $182-$187")
        stretches, cur = [], []
        for c in cells:
            if cur and c == cur[-1] + 1:
                cur.append(c)
            else:
                if cur:
                    stretches.append(cur)
                cur = [c]
        if cur:
            stretches.append(cur)
        runs = []
        for st in stretches:
            conv = [objplan.snes_cell(tuple(words[64 * c + i] for i in range(64))) for c in st]
            top = b"".join(q[0] + q[1] for q in conv)
            bottom = b"".join(q[2] + q[3] for q in conv)
            t = slot_tile(CELLS[st[0]])
            runs.append((OBJ_AT + 16 * t, rom.put(top), len(top)))
            runs.append((OBJ_AT + 16 * (t + 16), rom.put(bottom), len(bottom)))
        list_runs[L] = runs
        nbytes = sum(n for _, _, n in runs)
        prices[L] = FIXED + SETUP + LOADER + PER_BYTE * nbytes + PER_RUN * len(runs)
    worst = max(prices.items(), key=lambda kv: kv[1])
    report["lists"] = {"used": len(used_lists), "worst_price_clocks": round(worst[1]), "worst_list": f"{worst[0]:02X}",
                       "worst_share_of_blank": round(worst[1] / BLANK, 4), "cap": CAP}
    if worst[1] > CAP:
        failed.append(f"list {worst[0]:02X} prices at {worst[1]:.0f} clocks, over the cap")

    # The state at the start, through the map.
    mp = statemap.Map()
    iram = bytearray(IRAM[1] - IRAM[0])
    bw = bytearray(BWRAM[1] - BWRAM[0])
    for o, addr in mp.native.items():
        if IRAM[0] <= addr < IRAM[1]:
            iram[addr - IRAM[0]] = zp[o]
        elif BWRAM[0] <= addr < BWRAM[1]:
            bw[addr - BWRAM[0]] = zp[o]
    iram_at = rom.put(bytes(iram))
    bw_at = rom.put(bytes(bw))
    tmap, tlist = terraindata.make()
    tmap_at = rom.put(b"".join(struct.pack("<H", w) for w in tmap))
    tlist_at = rom.put(tlist)
    report["state"] = {"bytes_placed": len(mp.native), "slot0": {
        "x": zp[0x2B70 - 0x2000] << 8 | zp[0x2BC8 - 0x2000], "y": zp[0x2C78 - 0x2000] << 8 | zp[0x2CD0 - 0x2000],
        "state": zp[0x27A8 - 0x2000], "frame": zp[0x2A68 - 0x2000], "set": zp[0x2A10 - 0x2000]}}
    if ROM_AT + len(rom.b) > 0x100000:
        raise SystemExit(f"playdata: {ROM_AT + len(rom.b)} bytes, more than the 1 MB the header names")
    open(os.path.join(a.out, "play.bin"), "wb").write(rom.b)

    with open(os.path.join(a.out, "play.inc"), "w") as f:
        f.write(f"; Made by tools/snes/assets/playdata.py from {os.path.relpath(a.run, TOP)}, core frame {a.start}. Do not edit.\n"
                f"PLAY_TILES = ${tiles_at:06X}\nPLAY_TILES_SIZE = ${len(tiles):04X}\nPLAY_MAP = ${map_at:06X}\n"
                f"PLAY_COLOURS = ${cg_at:06X}\nPLAY_HDMA = ${hdma_at:06X}\nPLAY_OBJ = ${obj_at:06X}\n"
                f"PLAY_OBJ_SIZE = ${len(objimg):04X}\nPLAY_IRAM = ${iram_at:06X}\nPLAY_IRAM_SIZE = ${len(iram):04X}\n"
                f"PLAY_BWRAM = ${bw_at:06X}\nPLAY_BWRAM_SIZE = ${len(bw):04X}\nPLAY_TERRAIN_MAP = ${tmap_at:06X}\n"
                f"PLAY_TERRAIN_LIST = ${tlist_at:06X}\nPLAY_TERRAIN_LIST_SIZE = ${len(tlist):04X}\n"
                f"PLAY_FRAMES = {len(frames)}\nPLAY_LISTS = {max(used_lists) + 1}\n")
    with open(os.path.join(a.out, "tables.inc"), "w") as f:
        f.write(f"; Made by tools/snes/assets/playdata.py. Do not edit.\n; Richter's sprite frames (set 0).\nPlayFrames:\n")
        for k, rec in enumerate(frame_recs):
            f.write(f"    .addr {'PlayFrame%d' % k if rec else '0'}\n")
        for k, rec in enumerate(frame_recs):
            if rec:
                f.write(f"PlayFrame{k}:\n    .byte {', '.join(f'${b:02X}' for b in rec)}\n")
        f.write("; The player's VRAM lists as run lists of LoadCells, by list number (0: not a list a frame names).\nPlayLists:\n")
        for L in range(max(used_lists) + 1):
            f.write(f"    .addr {'PlayList%02X' % L if L in list_runs else '0'}\n")
        for L, runs in sorted(list_runs.items()):
            f.write(f"PlayList{L:02X}:\n")
            for vaddr, src, n in runs:
                f.write(f"    .word ${vaddr:04X}\n    .faraddr ${src:06X}\n    .word ${n:04X}\n")
            f.write("    .word $FFFF\n")
    report["frames"] = len(frames)
    report["failed"] = failed
    with open(os.path.join(a.out, "playdata.json"), "w") as f:
        json.dump(report, f, indent=1)
        f.write("\n")
    print(f"playdata: core frame {a.start}; background {report['background']['tiles']} tiles, "
          f"{report['background']['palettes']} palettes; {len(frames) - 1} frames of Richter, {len(list_runs)} lists "
          f"(worst {report['lists']['worst_list']}: {report['lists']['worst_price_clocks']} clocks, "
          f"{100 * report['lists']['worst_share_of_blank']:.1f}% of the blank); slot 0 {report['state']['slot0']}; "
          f"{ROM_AT + len(rom.b)} bytes of ROM; failed: {failed or 'nothing'}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
