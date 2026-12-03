#!/usr/bin/env python3
"""bg_load_build.py -- the stage data of the whole game as SNES ROM data, for snes/engine/bg_load_*.s.

    python3 tools/snes/engine/bg_load_build.py [--stages 06,0C,..] [--characters 0,1] [--no-stubs] [--report FILE]

From the user's own disc (tools/snes/assets/disc.py replays the loads), for every stage the game can enter
(the thirteen normal ones and the second-route ones, stage id bit 7 set), both characters, every section step
(the level map) and every entry record (the room) whose camera rectangle holds a screen:

  room        tools/snes/assets/room.py's conversion (tiles, screens, palettes packed "mixed" by what a stage's scripts write),
              plus the translation table (PCE tilemap word -> SNES map word) bg_map converts the game's drawing with, and the
              palette map (PCE colour entry -> SNES palette and position) bg_pal writes colours through;
  stage       the block tables (the original's bank $6F $A9EC-$BFFF), the PCE screens (32 x 32 words of palette << 12 | tile,
              what the terrain read is made of), and the object stream image: the two banks the stream walk maps at $A000 and
              $C000 (zRamBaseBank + the overlay's offset byte), laid at a ROM address whose low 16 bits are the ORIGINAL's, so
              LevelStreamLo/Hi stay the original's address and only LevelStreamBank is added.

Writes into build/snes/engine/bg_load/: dNNN.bin + dNNN.inc (data units, one ca65 segment each, at most 32,768 bytes; the stream
image units hold the image at offset $2000 so it sits at $A000), iNNN.s (index units, text with 24-bit addresses),
top.inc, report.txt; and, unless --no-stubs, the stubs snes/engine/bg_load_dNNN.s / bg_load_iNNN.s / bg_load_top.s that include them.
The record formats are in snes/engine/bg_load_NOTES.txt section 1 and snes/engine/bg_load.inc.
"""
import argparse
import hashlib
import json
import os
import struct
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import disc  # noqa: E402
import sections  # noqa: E402
import maps  # noqa: E402
import blocks  # noqa: E402
import room  # noqa: E402
import writers  # noqa: E402
sys.path.insert(0, HERE)
import bgfx_words  # noqa: E402
import bgfx_data  # noqa: E402

OUT = os.path.join(TOP, "build", "snes", "engine", "bg_load")      # --out DIR replaces it
BUDGET = ROOM_BUDGET = 4                 # BG palettes a room may use in stage play: 8 minus the HUD's (hud_ 7, hud2 4 5 6); --budget replaces it
ANIMATED = os.path.join(TOP, "build", "snes", "engine", "vlist", "animated.json")      # vlist_build.py's: the tiles its lists rewrite and the entries their frames use
ENGINE = os.path.join(TOP, "snes", "engine")
UNIT = 0x8000                   # a data unit is one ca65 segment: one ROM bank at most
NORMAL = (0x00, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0E, 0x10)
SECOND = (0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8C, 0x8E)
BASE = 0x68                     # zRamBaseBank: the first RAM bank of the loaded image (disc.py BASE)
SCREENS = 128                   # a level map byte & $7F names the screen
# the SetUpStageObjects code (system/stage_objects.s): `lda Values / clc / adc zRamBaseBank / tam #$20 / inc a / tam #$40`
VALUES_AT = bytes([0xAD])
STREAM_VALUES = None

_stage = disc.Memory.stage


STAGE_ONLY = False              # --stage-only (main)

def _stage_secret(self, stage, character=0, secret=False):
    """disc.Memory.stage with bit 7 of the stage id meaning the second route's table (the game's own convention)."""
    if stage & 0x80:
        return _stage(self, stage & 0x7F, character, True)
    return _stage(self, stage, character, secret)


disc.Memory.stage = _stage_secret


MSU_BASE = 1000                 # a ref whose unit is >= this is in the MSU-1 pool (BgMnnn: rondo.msu), else in ROM (BgDnnn)


class Pool:
    """Data units: blobs deduplicated by content, placed by first fit in units of 32 KB; a unit may be an image unit
    (its 16 KB image at offset $2000, the two 8 KB halves around it for other blobs)."""

    def __init__(self, base=0):
        self.base = base            # 0: the ROM pool (labels BgDnnn); MSU_BASE: the MSU-1 pool (labels BgMnnn, refs carry unit + MSU_BASE)
        self.units = []             # each {"regions": [[start, end, used]], "chunks": [(off, bytes)], "image": bool}
        self.where = {}             # digest -> (unit, offset)

    def add_unit(self, image=None):
        u = {"chunks": [], "image": image is not None}
        if image is None:
            u["regions"] = [[0, UNIT, 0]]
        else:
            u["regions"] = [[0, 0x2000, 0], [0x6000, UNIT, 0x6000]]
            u["chunks"].append((0x2000, image))
        self.units.append(u)
        return len(self.units) - 1

    def put(self, data, align=1):
        key = hashlib.md5(data).digest()
        if key in self.where:
            return self.where[key]
        if len(data) > UNIT:
            raise ValueError(f"a blob of {len(data)} bytes does not fit a unit")
        for ui, u in enumerate(self.units):
            for r in u["regions"]:
                at = -(-r[2] // align) * align if r[2] else r[0]
                at = max(at, r[0])
                at = -(-at // align) * align
                if at + len(data) <= r[1]:
                    u["chunks"].append((at, data))
                    r[2] = at + len(data)
                    self.where[key] = (ui + self.base, at)
                    return ui + self.base, at
        ui = self.add_unit()
        u = self.units[ui]
        u["chunks"].append((0, data))
        u["regions"][0][2] = len(data)
        self.where[key] = (ui + self.base, 0)
        return ui + self.base, 0

    def image(self, data16k):
        key = hashlib.md5(b"IMG" + data16k).digest()
        if key in self.where:
            return self.where[key]
        ui = self.add_unit(image=data16k)
        self.where[key] = (ui + self.base, 0x2000)
        return ui + self.base, 0x2000


MPOOL = Pool(MSU_BASE)           # the blobs only a load reads (tiles, palettes, screens, block tables): the MSU-1's data file; xlat, palette maps, dynamic tables, stream images stay in ROM


def addr(ref):
    """ca65 text for a 24-bit ROM address of a pooled blob."""
    if ref is None:
        return "0"
    ui, off = ref
    if ui >= MSU_BASE:
        return f"BgM{ui - MSU_BASE:03d}+{off}"
    return f"BgD{ui:03d}+{off}"


class Index:
    """Index units: labelled text items (.faraddr tables), packed into files of at most ~30 KB each; every label is exported."""

    def __init__(self):
        self.items = []             # (label, size, text)

    def add(self, label, size, lines):
        self.items.append((label, size, lines))

    def files(self, limit=30000):
        out, cur, size = [], [], 0
        for it in self.items:
            if size + it[1] > limit and cur:
                out.append(cur)
                cur, size = [], 0
            cur.append(it)
            size += it[1]
        if cur:
            out.append(cur)
        return out


def fa(ref):
    return f"    .faraddr {addr(ref)}" if ref else "    .faraddr 0"


def fl(label):
    return f"    .faraddr {label}" if label else "    .faraddr 0"


def word_blob(words):
    return b"".join(struct.pack("<H", w & 0xFFFF) for w in words)


def stage_memory(sid, character):
    m = disc.Memory()
    m.start()
    m.stage(sid, character)
    return m


def stream_bank_offset(m):
    """The stream bank offset byte of SetUpStageObjects in the loaded stage overlay: the code maps the banks zRamBaseBank + 8 and + 9
    at $A000 and $C000, reads the byte at its operand from the first of them, and maps zRamBaseBank + byte and + 1 for the stream walk."""
    code = bytes(m.bank[0x6B])
    import re
    rx = re.compile(rb"\xad(..)\x18\x65\xdb\x53\x20\x1a\x53\x40", re.S)
    found = rx.search(code)
    if not found:
        return None
    at = found.group(1)[0] | found.group(1)[1] << 8
    if at >> 13 != 5:
        return None
    return m.bank[BASE + 8][at & 0x1FFF]       # read through the first pair (zRamBaseBank + 8 at $A000, + 9 at $C000) the code has just mapped


def xlat_pairs(meta_pairs):
    """[(pce word, snes word)] sorted by the PCE word."""
    return sorted(meta_pairs)


def animated_needs(sid, character):
    """{PC Engine tile: set of colour indices its animation frames draw} for the stage, from vlist_build.py's animated.json (none if absent). Both characters'
    lists are taken for either character, so the two characters' rooms stay equal where they were equal (the pool then stores them once)."""
    try:
        a = json.load(open(ANIMATED))
    except (OSError, ValueError):
        return {}
    out = {}
    for c in (0, 1):
        for t, ents in a.get(f"{sid:02X}_{c}", {}).items():
            out.setdefault(int(t, 16), set()).update(int(e.split(",")[1]) for e in ents)
    return out


def room_options(sid, character, m, budget):
    """The keyword arguments of room.convert for a stage: mixed packing by what the stage's scripts write, the script words and the animated tiles in the packing,
    the dynamic tiles, and the palette budget."""
    keep = None
    try:
        _, keep = writers.writers(sid, character)
        packing = "mixed"
    except Exception:                              # the second route's stages: writers.py reads the normal stages' tables only
        packing = "entry"
    soft = bgfx_words.stage_words(m, sid)
    dyn_tiles = bgfx_data.dynamic_tiles(sid)
    anim = animated_needs(sid, character)
    return dict(packing=packing, keep=keep, soft=soft, dynamic=dyn_tiles | set(anim), anim=anim, pack_soft=True, budget=budget), packing


def room_record(s, e, beyond, x_min, x_max, y_min, y_max):
    real = room.record
    if beyond:
        def patched(ss, nn, _real=real, _e=e):
            r = list(_real(ss, nn))
            if nn == _e:
                r[6], r[7], r[8], r[9] = max(0, x_min - 1), min(15, x_max + 1), max(0, y_min - 1), min(15, y_max + 1)
            return r
        room.record = patched
    return real


def convert_stage_survey(sid, character, budget, out):
    """room2_survey.py: one line per room (counts only)."""
    m = stage_memory(sid, character)
    s = sections.Sections(m)
    levels = s.maps()
    first = s.byte(s.entries_at) | s.byte(s.entries_at + 1) << 8
    n_entries = (first - s.entries_at) // 2
    opts, packing = room_options(sid, character, m, budget)
    for step in range(len(levels)):
        for e in range(n_entries):
            rec = room.record(s, e)
            real = room_record(s, e, rec[4] in room.BEYOND_RECORD, rec[6], rec[7], rec[8], rec[9])
            try:
                tiles, screens, cgram, meta = room.convert(sid, step, e, character, **opts)
            except Exception as ex:
                out.append(dict(stage=sid, character=character, step=step, entry=e, error=str(ex), plain=99, bins=99, slots_used=99, max_resident=99,
                                fits=False, soft_left=0, tiles=0, floor=99))
                continue
            finally:
                room.record = real
            if not screens:
                continue
            reg = meta.get("region", {})
            out.append(dict(stage=sid, character=character, step=step, entry=e, plain=meta["plain_palettes"], bins=meta["bins"],
                            slots_used=reg.get("slots_used", meta["plain_palettes"]), max_resident=reg.get("max_resident", meta["plain_palettes"]),
                            fits=meta["fits"], soft_left=meta.get("soft_left", 0), tiles=meta["tiles"], floor=reg.get("floor", meta["plain_palettes"]),
                            camera=meta["camera_mode"], raster=meta["raster_effect"]))


def convert_stage(sid, character, pool, index, report, rooms_out):
    t0 = time.time()
    m = stage_memory(sid, character)
    s = sections.Sections(m)
    levels = s.maps()
    first = s.byte(s.entries_at) | s.byte(s.entries_at + 1) << 8
    n_entries = (first - s.entries_at) // 2
    n_steps = len(levels)
    opts, packing = room_options(sid, character, m, BUDGET)
    if packing == "entry":
        report.append(f"stage {sid:02X} character {character}: packed by entry (writers.py reads the normal stages' tables only)")

    # the stage's data -------------------------------------------------------------------------------------------
    blocktab = bytes(m.bank[0x6F][0x09EC:0x2000])                  # 5,652 bytes: the block tables SelectBlockTables points into
    screen_of = maps.Maps(m)
    block = blocks.blocks(m)
    used = sorted({b & 0x7F for mp in levels.values() for b in mp if b & 0x7F})
    pce = {}
    for n in ([] if STAGE_ONLY else used):              # --stage-only: the native rooms (tools/snes/native/rooms.py) replace the screens and rooms
        words = [0] * 1024
        try:
            for row, keys in enumerate(screen_of.screen(n)):
                for col, key in enumerate(keys):
                    for i, word in enumerate(block[key]):
                        words[(row * 4 + i // 4) * 32 + col * 4 + i % 4] = word
        except ValueError:
            continue                                               # a screen past the loaded tables: dead data (SNES_PLAN 18)
        pce[n] = words
    pce_ref = {n: MPOOL.put(word_blob(w)) for n, w in pce.items()}     # (MPOOL: load-time-only blobs, in rondo.msu)
    v = stream_bank_offset(m)
    stream_ref, stream_bank = None, None
    if v is not None and BASE + v + 1 < 0x88:
        image = bytes(m.bank[BASE + v]) + bytes(m.bank[BASE + v + 1])
        stream_ref = MPOOL.put(image)           # the object stream image: MSU data; the loader copies it to $42:A000 (BW-RAM), where the original's $A000-$DFFF addresses hold
        stream_bank = BASE + v
    tag = f"{sid:02X}_{character}"
    block_ref = MPOOL.put(blocktab)
    pdir_label = f"BgPDir_{tag}"
    index.add(pdir_label, SCREENS * 3,
              [f"{pdir_label}:"] + [fa(pce_ref.get(n)) for n in range(SCREENS)])

    # the rooms --------------------------------------------------------------------------------------------------
    rec_labels = {}
    rooms = 0
    for step in range(0 if STAGE_ONLY else n_steps):
        for e in range(n_entries):
            rec = room.record(s, e)
            x_min, x_max, y_min, y_max = rec[6], rec[7], rec[8], rec[9]
            beyond = rec[4] in room.BEYOND_RECORD
            real = room_record(s, e, beyond, x_min, x_max, y_min, y_max)
            try:
                tiles, screens, cgram, meta = room.convert(sid, step, e, character, **opts)
            except Exception as ex:
                report.append(f"stage {sid:02X} c{character} step {step} entry {e:02X}: {type(ex).__name__}: {ex}")
                continue
            finally:
                room.record = real
            if not screens:
                continue
            nums = [d["screen"] for d in meta["screens"]]
            if any(n >= SCREENS for n in nums):
                report.append(f"stage {sid:02X} c{character} step {step} entry {e:02X}: screen number past {SCREENS - 1}")
                continue
            npal = len(meta["snes_to_pce"])
            reg = meta.get("region")
            if not meta["fits"]:
                report.append(f"OVER stage {sid:02X} c{character} step {step} entry {e:02X}: plain packing {meta['plain_palettes']} palettes, "
                              f"{reg['slots_used'] if reg else meta['plain_palettes']} slots by camera region (budget {BUDGET}), "
                              f"most bins one window shows {reg['max_resident'] if reg else meta['plain_palettes']}, floor by colours in a window "
                              f"{reg['floor'] if reg else meta['plain_palettes']}")
            tref = MPOOL.put(tiles)
            pref = MPOOL.put(word_blob(cgram[:16 * max(npal, 1)]))
            sref = {n: MPOOL.put(word_blob(sc)) for n, sc in zip(nums, screens)}
            # translation table: the PCE words of the room's screens -> the SNES words, sorted
            pairs = {}
            for n, sc in zip(nums, screens):
                if n in pce:
                    for pw, sw in zip(pce[n], sc):
                        pairs[pw] = sw
            for hx, sw in meta.get("soft_words", {}).items():
                pairs.setdefault(int(hx, 16), sw)
            if meta.get("soft_left"):
                report.append(f"stage {sid:02X} c{character} step {step} entry {e:02X}: script words: {len(meta.get('soft_words', {}))} placed, "
                              f"{meta.get('soft_left', 0)} left blank (the room's 1,024 tiles)")
            xl = b"".join(struct.pack("<HH", k, pairs[k]) for k in sorted(pairs))
            xref = pool.put(xl)
            # palette map: PCE entry -> list of (snes palette << 4 | position)
            def place_map(p2s):
                body = bytearray()
                offs = []
                for ent in range(256):
                    pos = p2s.get(f"{ent >> 4},{ent & 15}")
                    if not pos:
                        offs.append(0)
                        continue
                    offs.append(512 + len(body))
                    body.append(len(pos))
                    body += bytes((k << 4 | j) for k, j in pos)
                return b"".join(struct.pack("<H", o) for o in offs) + bytes(body)
            mref = pool.put(place_map(meta["pce_to_snes"]))
            # by camera region (room2_regions.py): one palette map for each camera key; bg_load's BgRegionFrame (room2_region.s) points BgrPceToSnes at the key's
            region_label = None
            reg = meta.get("region")
            if reg and meta["fits"]:
                kx0, ky0, nkx, nky = reg["window"]
                refs = []
                for j in range(nky):
                    for i in range(nkx):
                        res = reg["resident"][f"{kx0 + i},{ky0 + j}"]
                        p2s = {}
                        for k in res:
                            for key, pos in reg["bin_entries"][k].items():
                                p2s.setdefault(key, []).append([reg["slot_of_bin"][k], pos])
                        refs.append(pool.put(place_map(p2s)))
                region_label = f"BgReg_{tag}_{step}_{e:02X}"
                index.add(region_label, 6 + 3 * len(refs),
                          [f"{region_label}:", f"    .word {kx0 & 0xFFFF}", f"    .word {ky0 & 0xFFFF}", f"    .byte {nkx}, {nky}"] + [fa(r) for r in refs])
            label = f"BgSDir_{tag}_{step}_{e:02X}"
            index.add(label, SCREENS * 3, [f"{label}:"] + [fa(sref.get(n)) for n in range(SCREENS)])
            vs, dtabs, dropped = bgfx_data.dyn_tables(sid, meta)
            dlabel = None
            if vs:
                refs = {c: pool.put(t) for c, t in dtabs.items()}
                counts = [sum(1 for v in vs if v[0] == c) for c in range(4)]
                dlabel = f"BgDyn_{tag}_{step}_{e:02X}"
                index.add(dlabel, 18 + 6 * len(vs),
                          [f"{dlabel}:", f"    .word {len(vs)}"] + [fa(refs.get(c)) for c in range(4)]
                          + [f"    .byte {n}" for n in counts]
                          + [f"    .byte {c}, {m}, {di}, 0\n    .word {t}" for c, m, di, t in vs])
            if dropped:
                report.append(f"stage {sid:02X} c{character} step {step} entry {e:02X}: {dropped} dynamic variants over the run time's {bgfx_data.MAX_VARIANTS}")
            rooms += 1
            rec_labels[(step, e)] = dict(dyn=dlabel, 
                tiles=tref, tiles_len=len(tiles), pal=pref, npal=max(npal, 1), nscreens=len(nums), xlat=xref,
                pairs=len(pairs), map=mref, sdir=label, cam=rec[4], raster=rec[12], beyond=1 if beyond else 0, tiles_n=len(tiles) // 32,
                packing=packing, reg=region_label)
    # the stage record, the room records, the stage's index ---------------------------------------------------------
    srl = f"BgStage_{tag}"
    index.add(srl, 16, [f"{srl}:", fa(block_ref), f"    .word {len(blocktab)}", fa(stream_ref),
                         "    .byte $42" if stream_ref is not None else "    .byte 0",       # LevelStreamBank: the BW-RAM bank of the copy
                         f"    .byte ${v:02X}" if v is not None else "    .byte 0", "    .word 0"])
    cells = []
    for step in range(n_steps):
        for e in range(n_entries):
            r = rec_labels.get((step, e))
            if r is None:
                cells.append("    .faraddr 0")
                continue
            rl = f"BgRoom_{tag}_{step}_{e:02X}"
            lines = [f"{rl}:", fa(r["tiles"]), f"    .word {r['tiles_len']}", fa(r["pal"]), f"    .byte {r['npal']}",
                     f"    .byte {r['nscreens']}", fa(r["xlat"]), f"    .word {r['pairs']}", fl(r["sdir"]), fl(pdir_label),
                     fa(r["map"]),
                     f"    .byte ${r['cam']:02X}", f"    .byte ${r['raster']:02X}", f"    .byte {r['beyond']}", fl(srl),
                     f"    .word {r['tiles_n']}", "    .byte 0", fl(r["dyn"]), fl(r["reg"])]
            r["label"] = rl
            r["lines"] = lines
            cells.append(f"    .faraddr {rl}")
    for key, r in rec_labels.items():
        pass
    rooms_out.append((sid, character, n_steps, n_entries, rec_labels, cells, srl, packing, rooms, time.time() - t0))
    return rooms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stages")
    ap.add_argument("--characters", default="0,1")
    ap.add_argument("--no-stubs", action="store_true")
    ap.add_argument("--report")
    ap.add_argument("--stubs-only", action="store_true", help="only write the stubs in snes/engine from the last build's meta.json")
    ap.add_argument("--budget", type=int, default=ROOM_BUDGET, help="BG palettes a room may use (8 minus the HUD's)")
    ap.add_argument("--stage-only", action="store_true", help="only the stage records (block tables, object stream image): MODE3's native rooms replace the rest")
    ap.add_argument("--out", help="write the build products here instead of build/snes/engine/bg_load (with --no-stubs: a private trial)")
    a = ap.parse_args()
    global BUDGET, STAGE_ONLY
    BUDGET = a.budget
    STAGE_ONLY = a.stage_only
    if a.out:
        global OUT
        OUT = os.path.abspath(a.out)
    if a.stubs_only:
        m = json.load(open(os.path.join(OUT, "meta.json")))
        write_stubs(m["units"], m["index_files"], m.get("msu_units", 0))
        return
    stages = [int(x, 16) for x in a.stages.split(",")] if a.stages else list(NORMAL) + list(SECOND)
    chars = [int(x) for x in a.characters.split(",")]
    os.makedirs(OUT, exist_ok=True)
    pool, index, report, rooms_out = Pool(), Index(), [], []
    for sid in stages:
        for c in chars:
            try:
                n = convert_stage(sid, c, pool, index, report, rooms_out)
                print(f"stage {sid:02X} character {c}: {n} rooms ({rooms_out[-1][9]:.0f}s)", flush=True)
            except Exception as ex:
                report.append(f"stage {sid:02X} character {c}: not converted: {type(ex).__name__}: {ex}")
                print(report[-1], flush=True)
    write_all(pool, index, rooms_out, stages, chars, report, a)


def write_all(pool, index, rooms_out, stages, chars, report, a):
    # the room records and stage indexes go into index units after the rest (their texts were prepared above)
    slot_of = [255] * 256
    slots = []
    for (sid, c, n_steps, n_entries, recs, cells, srl, packing, nrooms, secs) in rooms_out:
        if sid not in slots:
            slots.append(sid)
    for i, sid in enumerate(slots):
        slot_of[sid] = i
    top = []
    for (sid, c, n_steps, n_entries, recs, cells, srl, packing, nrooms, secs) in rooms_out:
        tag = f"{sid:02X}_{c}"
        for key, r in sorted(recs.items()):
            if "lines" in r:
                lines = list(r["lines"])
                # PCE to SNES palette map ref placed at lines index 10: find by the pooled blob (stored in r["pm"])
                index.add(r["label"], 39, lines)
        idx = f"BgIdx_{tag}"
        index.add(idx, 2 + 3 * len(cells), [f"{idx}:", f"    .byte {n_steps}", f"    .byte {n_entries}"] + cells)
    top.append("BgStageSlotOf:")
    for i in range(0, 256, 16):
        top.append("    .byte " + ",".join(str(x) for x in slot_of[i:i + 16]))
    top.append("BgStageIndex:")
    for sid in slots:
        for c in (0, 1):
            have = [r for r in rooms_out if r[0] == sid and r[1] == c]
            top.append(f"    .faraddr BgIdx_{sid:02X}_{c}" if have else "    .faraddr 0")
    top.append("BgStageRecord:")
    for sid in slots:
        for c in (0, 1):
            have = [r for r in rooms_out if r[0] == sid and r[1] == c]
            top.append(f"    .faraddr {have[0][6]}" if have else "    .faraddr 0")
    # write units (a previous build's files are removed first: other tools read every file of the directory)
    for fn in os.listdir(OUT):
        if (fn[:1] in ("d", "m", "i") and fn[1:4].isdigit()):
            os.remove(os.path.join(OUT, fn))
    total = 0
    for ui, u in enumerate(pool.units):
        end = max((off + len(d)) for off, d in u["chunks"])
        buf = bytearray(end if not u["image"] else UNIT)
        for off, d in u["chunks"]:
            buf[off:off + len(d)] = d
        if u["image"]:
            buf = buf[:UNIT]
        open(os.path.join(OUT, f"d{ui:03d}.bin"), "wb").write(bytes(buf))
        total += len(buf)
        with open(os.path.join(OUT, f"d{ui:03d}.inc"), "w") as f:
            f.write(f".export BgD{ui:03d}\nBgD{ui:03d}:\n    .incbin \"{os.path.join(OUT, f'd{ui:03d}.bin')}\"\n")
    for ui, u in enumerate(MPOOL.units):
        end = max((off + len(d)) for off, d in u["chunks"])
        buf = bytearray(end)
        for off, d in u["chunks"]:
            buf[off:off + len(d)] = d
        open(os.path.join(OUT, f"m{ui:03d}.bin"), "wb").write(bytes(buf))
        total += len(buf)
        with open(os.path.join(OUT, f"m{ui:03d}.inc"), "w") as f:
            f.write(f".export BgM{ui:03d}\nBgM{ui:03d}:\n    .incbin \"{os.path.join(OUT, f'm{ui:03d}.bin')}\"\n")
    files = index.files()
    for k, items in enumerate(files):
        with open(os.path.join(OUT, f"i{k:03d}.s"), "w") as f:
            for lab, size, lines in items:
                f.write(f".export {lab}\n")
            for lab, size, lines in items:
                f.write("\n".join(lines) + "\n")
    with open(os.path.join(OUT, "top.inc"), "w") as f:
        f.write(".export BgStageSlotOf, BgStageIndex, BgStageRecord\n" + "\n".join(top) + "\n")
    summary = (f"units {len(pool.units)} + {len(MPOOL.units)} for the MSU-1 ({total} bytes), index files {len(files)} "
               f"({sum(it[1] for fl_ in files for it in fl_)} bytes), rooms {sum(r[8] for r in rooms_out)}, slots {len(slots)}")
    print(summary)
    with open(a.report or os.path.join(OUT, "report.txt"), "w") as f:
        f.write(summary + "\n" + "\n".join(report) + "\n")
    meta = {"units": len(pool.units), "msu_units": len(MPOOL.units), "index_files": len(files), "slots": slots}
    json.dump(meta, open(os.path.join(OUT, "meta.json"), "w"))
    if not a.no_stubs:
        write_stubs(len(pool.units), len(files), len(MPOOL.units))


def write_stubs(nunits, nindex, nmsu=0):
    for fn in os.listdir(ENGINE):
        if fn.startswith(("bg_load_d", "bg_load_i", "bg_load_m")) and fn.endswith(".s"):
            os.remove(os.path.join(ENGINE, fn))
    with open(os.path.join(ENGINE, "bg_load_top.s"), "w") as f:
        f.write("; bg_load top tables: build product of tools/snes/engine/bg_load_build.py\n.p816\n.segment \"CODE\"\n.include \"top.inc\"\n")
    for ui in range(nunits):
        with open(os.path.join(ENGINE, f"bg_load_d{ui:03d}.s"), "w") as f:
            f.write(f"; bg_load data unit {ui}: build product of tools/snes/engine/bg_load_build.py (build/snes/engine/bg_load/)\n"
                    f".p816\n.segment \"CODE\"\n.include \"d{ui:03d}.inc\"\n")
    for ui in range(nmsu):
        with open(os.path.join(ENGINE, f"bg_load_m{ui:03d}.s"), "w") as f:
            f.write(f"; bg_load MSU-1 data unit {ui} (rondo.msu): build product of tools/snes/engine/bg_load_build.py (build/snes/engine/bg_load/)\n"
                    f".p816\n.segment \"CODE\"\n.include \"m{ui:03d}.inc\"\n")
    for k in range(nindex):
        with open(os.path.join(ENGINE, f"bg_load_i{k:03d}.s"), "w") as f:
            f.write(f"; bg_load index unit {k}: build product of tools/snes/engine/bg_load_build.py\n"
                    f".p816\n.segment \"CODE\"\n.include \"i{k:03d}.s\"\n")


if __name__ == "__main__":
    main()
