#!/usr/bin/env python3
"""palcheck.py -- check room.py's mixed packing: the reading of colour writers, the counts, the picture.

    python3 tools/snes/palcheck.py recordings
    python3 tools/snes/palcheck.py rooms
    python3 tools/snes/palcheck.py views STAGE/STEP/ENTRY...
    python3 tools/snes/palcheck.py sweep entry|mixed [--out DIR]

recordings  For each recording under build/snes/measure/room_*/ and play_*/, its dumps are
            grouped by room (stage $2081, step $2082, entry $2083 and character $209F of the
            dump's RAM); a dump outside stage play (zGameMode $2030 not 5) is left out and listed,
            and one taken during a flash (script slot 3 of kind 5, $3C03) would be too. Every
            background colour (VCE 0-255 of the .video dump) that differs between two dumps of one
            room must be in writers.py's set for the stage and character: each one that is not is
            listed (a writer the reading missed). Also prints what did change, by stage.
rooms       Every room the recordings name (the room_SS_M_EE directories, and the room of every
            stage-play dump under room_*, play_*, section_* and stage_*; stages below $80) is
            converted from the disc by room.py three ways: palettes by colour, by entry and mixed
            (character 0). Prints the rooms where mixed differs from by colour or any count is
            over 7, and every room where mixed is not between the other two.
views       For each room given (hex stage and entry), every window of 2 by 2 screens of its
            rectangle (cells of the step's level map, as room.py takes them) is packed alone by
            colour, mixed and by entry: the palettes the 512 by 512 tilemap needs if palettes are
            given by region as the camera moves.
sweep       roomcheck.py (with --pack mixed for `mixed`) over every room dump with no raster effect
            (zRasterEffect $2045 zero) and the background on, one dump of each distinct content;
            its files go to DIR (default build/snes/palcheck/sweep_PACK/), and DIR/results.json
            holds every result. Prints the dumps at 0 differing pixels from the dump, and those
            from the disc too.
"""
import collections
import glob
import hashlib
import itertools
import json
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
import background  # noqa: E402
import blocks  # noqa: E402
import maps  # noqa: E402
import room  # noqa: E402
import writers  # noqa: E402

MEASURE = os.path.join(TOP, "build", "snes", "measure")
RAM_ZP = 32 * 8192              # bank $F8 in a .ram dump: byte $20xx at RAM_ZP + xx
PALETTE_AT = 131584             # the 512 colours in a .video dump
REGISTERS_AT = 132608           # the VDC's registers in a .video dump, 4 bytes each
STAGE_PLAY = 5                  # zGameMode of stage play (game_mode.s: ModeScreen sets 5 after StageLoad)


def dumps(*patterns):
    """Every dump (DUMPBASE with .video and .ram) under build/snes/measure/PATTERN/."""
    out = []
    for pat in patterns:
        for v in sorted(glob.glob(os.path.join(MEASURE, pat, "*.video"))):
            base = v[:-6]
            if not os.path.exists(base + ".ram"):
                continue
            video = open(v, "rb").read()
            ram = open(base + ".ram", "rb").read()[RAM_ZP:RAM_ZP + 8192]
            cr = struct.unpack_from("<I", video, REGISTERS_AT + 8)[0]
            out.append(dict(base=base, stage=ram[0x81], step=ram[0x82], entry=ram[0x83], character=ram[0x9F],
                            mode=ram[0x30], raster=ram[0x45], background_on=bool(cr & 0x80), slot3=ram[0x1C03],
                            colours=[(video[PALETTE_AT + 2 * i] | video[PALETTE_AT + 2 * i + 1] << 8) & 0x1FF
                                     for i in range(256)]))
    return out


def recordings():
    ds = dumps("room_*", "play_*")
    left = [d for d in ds if d["mode"] != STAGE_PLAY]
    print(f"{len(ds)} dumps; outside stage play, left out: "
          + (", ".join(f"{os.path.relpath(d['base'], MEASURE)} (mode {d['mode']})" for d in left) or "none"))
    groups = collections.defaultdict(list)
    for d in ds:
        if d["mode"] == STAGE_PLAY:
            groups[(os.path.dirname(d["base"]), d["stage"], d["step"], d["entry"], d["character"])].append(d)
    keep_by, changed, misses = {}, collections.defaultdict(set), []
    n_groups = n_pairs = 0
    for (rec, stage, step, entry, character), group in sorted(groups.items()):
        if len(group) < 2:
            continue
        n_groups += 1
        flashing = [d for d in group if d["slot3"] == 5]
        if flashing:
            print(f"  {os.path.relpath(rec, MEASURE)}: left out during a flash: {[os.path.basename(d['base']) for d in flashing]}")
        if stage not in writers.STAGES:
            print(f"  {os.path.relpath(rec, MEASURE)}: stage {stage:02X} is not read by writers.py; left out")
            continue
        if (stage, character) not in keep_by:
            keep_by[(stage, character)] = writers.writers(stage, character)[1]
        keep = keep_by[(stage, character)]
        for a, b in itertools.combinations([d for d in group if d["slot3"] != 5], 2):
            n_pairs += 1
            diff = {(i >> 4, i & 15) for i in range(256) if a["colours"][i] != b["colours"][i]}
            changed[stage] |= diff
            for e in sorted(diff - keep):
                misses.append((os.path.relpath(a["base"], MEASURE), os.path.basename(b["base"]), stage, step, entry, e))
    print(f"{n_groups} rooms of one recording with 2 or more dumps, {n_pairs} pairs of dumps compared")
    for stage in sorted(changed):
        pals = collections.Counter(p for p, i in changed[stage])
        print(f"  stage {stage:02X}: {len(changed[stage])} background entries changed"
              + (f", by palette {dict(sorted(pals.items()))}" if pals else ""))
    print(f"changed outside the room's set (missed by the reading): {len(misses)}")
    for m in misses:
        print(f"  {m[0]} / {m[1]}: stage {m[2]:02X} step {m[3]} entry {m[4]:02X}, entry {m[5]}")
    return 1 if misses else 0


def rooms():
    names = set()
    for n in os.listdir(MEASURE):
        if n.startswith("room_"):
            a = n.split("_")
            names.add((int(a[1], 16), int(a[2]), int(a[3], 16)))
    for d in dumps("room_*", "play_*", "section_*", "stage_*"):
        if d["mode"] == STAGE_PLAY and d["stage"] < 0x80:
            names.add((d["stage"], d["step"], d["entry"]))
    bad, n = [], 0
    print(f"{len(names)} rooms; by colour / mixed / by entry:")
    for stage, step, entry in sorted(names):
        name = f"{stage:02X}/{step}/{entry:02X}"
        try:
            meta = room.convert(stage, step, entry)[3]
            mixed = room.convert(stage, step, entry, packing="mixed")[3]
        except Exception as e:      # noqa: BLE001 -- a room the model cannot convert is listed, not hidden
            print(f"  {name}: not converted ({type(e).__name__}: {e})")
            continue
        n += 1
        c, m, e = meta["palettes_by_colour"], mixed["palettes"], meta["palettes"]
        if not c <= m <= e:
            bad.append(name)
        if m != c or e > 7:
            print(f"  {name}: {c} / {m} / {e}; kept apart {len(mixed['changing_used'])} written in play, "
                  f"{len(mixed['kept_unset_colour'])} of unset colour; {mixed['merged_by_colour']} merged by colour"
                  + (" -- OVER 7" if m > 7 else ""))
    print(f"{n} converted; mixed outside [by colour, by entry]: {bad or 'none'}")
    return 1 if bad else 0


def views(names):
    for name in names:
        a = name.split("/")
        stage, step, entry = int(a[0], 16), int(a[1]), int(a[2], 16)
        m, s, vram, colours = background.section_view(stage, step, 0)
        f = dict(zip(room.FIELDS, room.record(s, entry)))
        level, screen_of, block = s.map(step), maps.Maps(m), blocks.blocks(m)
        keep = writers.writers(stage, 0)[1]

        def words_of(n):
            return {w for keys in screen_of.screen(n) for key in keys for w in block[key]}

        def need(word):
            pal, tile = word >> 12, word & 0xFFF
            if tile >= room.PAST_VRAM or tile * 16 + 15 >= len(vram):
                return set()
            rows = background.indices([vram[tile * 16 + k] or 0 for k in range(16)])
            return {(pal, i) for r in rows for i in r if i}

        def colour(e):
            return colours[e[0] * 16 + e[1]]
        out = []
        for r0 in range(f["y_min"], max(f["y_min"], min(f["y_max"], 15) - 1) + 1):
            for c0 in range(f["x_min"], max(f["x_min"], min(f["x_max"], 15) - 1) + 1):
                cells = [(c, r) for r in (r0, r0 + 1) for c in (c0, c0 + 1)
                         if c <= min(f["x_max"], 15) and r <= min(f["y_max"], 15)]
                ns = sorted({level[r * 16 + c] for c, r in cells if r * 16 + c < len(level)} - {0})
                sets = [need(w) for w in set().union(*(words_of(n) for n in ns))] if ns else []
                by_colour = len(room.fewest([{colour(e) or 0 for e in x} for x in sets]))
                mixed = len(room.fewest([{("e",) + e if e in keep or colour(e) is None else ("c", colour(e)) for e in x}
                                         for x in sets]))
                by_entry = len(room.fewest(sets))
                out.append(((c0, r0), ns, by_colour, mixed, by_entry))
        print(f"{name}: rectangle columns {f['x_min']}-{f['x_max']}, rows {f['y_min']}-{f['y_max']}; {len(out)} windows "
              f"(column, row, screens: by colour / mixed / by entry)")
        for (c0, r0), ns, a1, a2, a3 in out:
            print(f"  ({c0}, {r0}) screens {ns}: {a1} / {a2} / {a3}" + (" -- OVER 7" if a2 > 7 else ""))
        print(f"  most: {max(t[2] for t in out)} / {max(t[3] for t in out)} / {max(t[4] for t in out)}")
    return 0


def sweep(packing, out):
    seen, todo = set(), []
    for d in dumps("room_*"):
        if d["raster"] or not d["background_on"]:
            continue
        h = hashlib.md5(open(d["base"] + ".video", "rb").read() + open(d["base"] + ".ram", "rb").read()).hexdigest()
        if h not in seen:
            seen.add(h)
            todo.append(d)
    out = out or os.path.join(TOP, "build", "snes", "palcheck", f"sweep_{packing}")
    results = {}
    for d in todo:
        tag = os.path.relpath(d["base"], MEASURE).replace(os.sep, "__")
        od = os.path.join(out, tag)
        cmd = [sys.executable, os.path.join(TOP, "tools", "snes", "roomcheck.py"), f"{d['stage']:02X}", str(d["step"]),
               f"{d['entry']:02X}", d["base"], "--out", od] + (["--pack", packing] if packing != "entry" else [])
        try:
            p = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
            code, text = p.returncode, p.stdout + p.stderr
        except subprocess.TimeoutExpired:
            code, text = "timeout", ""
        rj = os.path.join(od, "result.json")
        res = json.load(open(rj)) if code in (0, 1) and os.path.exists(rj) else None
        results[tag] = dict(code=code, room=[d["stage"], d["step"], d["entry"]], result=res, tail=text[-600:])
    os.makedirs(out, exist_ok=True)
    with open(os.path.join(out, "results.json"), "w") as f:
        json.dump(results, f, indent=1)
        f.write("\n")

    def zero(res, which):
        r = res and res[which]
        return bool(r and r.get("shown") and r.get("compared") and r["differ"] == 0)
    z = sorted(t for t, x in results.items() if zero(x["result"], "dump"))
    zd = [t for t in z if zero(results[t]["result"], "disc")]
    print(f"{len(todo)} dumps with no raster effect and the background on (one of each content); pack {packing}: "
          f"{len(z)} differ in 0 pixels from the dump, {len(zd)} of those also from the disc")
    for t, x in sorted(results.items()):
        if t not in z:
            r = x["result"]
            why = (f"exit {x['code']}" if r is None else
                   "not shown" if not r["dump"]["shown"] else
                   "nothing compared" if not r["dump"]["compared"] else f"{r['dump']['differ']} pixels differ")
            print(f"  {t}: {why}")
    print("zero: " + " ".join(z))
    return 0


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    what = sys.argv[1]
    if what == "recordings":
        return recordings()
    if what == "rooms":
        return rooms()
    if what == "views" and len(sys.argv) > 2:
        return views(sys.argv[2:])
    if what == "sweep" and len(sys.argv) > 2 and sys.argv[2] in ("entry", "mixed"):
        out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else None
        return sweep(sys.argv[2], out)
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
