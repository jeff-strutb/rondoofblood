#!/usr/bin/env python3
"""playcheck.py -- the play test cartridge (snes/test/playshow.s) on bsnes: Richter under the pad, run by the game's
converted logic, checked against the original.

    python3 tools/snes/playcheck.py [--start 12813] [--frames 600] [--reuse] [--no-free]

The film is build/snes/measure/film_00 (tools/snes/scripts/pce/film_00.txt); START is the core frame whose frame
end gives the state the cartridge starts from (tools/snes/assets/playdata.py). Files go to
build/snes/playshow/start_START/, the video to build/snes/playshow/playshow.mp4. In order:

0. playdata.py and tools/snes/build.py --playshow (--reuse skips both). The original's game frame ends are read
   from the film once (ends.bin beside it). Original game frame j (from 1) is the j-th frame end after the start's;
   its pad is BiosPadState ($2228) in that frame end's base RAM: the pad its game frame read (ex_joysns runs in the
   vertical blank interrupt before the frame's logic).

1. The pad's alignment, measured: the cartridge run 12 frames with no pad (`state`), and R0 the first snesbox
   frame after which the SA-1 has run a game frame (GameFrames 1). The cartridge's start does not read the pad,
   so R0 is the same in every run of the same cartridge. A pad given before frame R0 + j - 1 is run is the pad the
   vertical blank that asks for game frame j reads (snesbox: a frame ends at the vertical blank's first line,
   before its NMI, so the blank's pad read and the SA-1's frame both fall in the next frame run).

2. Lockstep (check 2) and late frames (check 1) on the original's pad: a tape (snesbox `tape`) of R0 - 1 empty
   pads and then each original frame's pad as the SNES's buttons (I B, II Y, Select, Run Start, the directions as
   they are: the inverse of playshow.s's PadMap), run with `state` (the SA-1's internal RAM and BW-RAM's first
   8 KB after every frame) and `marks`. After frame R0 + j - 1 the SA-1 has run game frame j; checked first: its
   GameFrames is j, no stub stopped it (StubHit 0) and no blank was late (LateCount 0). Then compared, through
   snes/game/state.map, with the original's base RAM at frame end j: slot 0 of every object array, and every
   other byte the map places but the scratch bytes (zTemp00-12), the list channels and script slots (the effects
   systems, which the cartridge does not run: list channel 7's one list for the player is run by the S-CPU as the
   original's channel would, but not compared), and the stage's bytes the cartridge only reads (map.d/stage.map:
   zFrameTick, zSubStep, zPaused, zField8E). PadFromCpu is BiosPadState: the pad's alignment and form are
   compared with the rest. K is the first game frame that differs. For frame K, the original's writes in that game
   frame are recorded with the trace facility (tools/snes/logic/writelog.py: the writing instruction and the calls
   it was made inside, each named as its filed routine), and each differing byte is put to the routine that last
   wrote it in frame K. Pass: every differing byte was last written in frame K by a routine not converted
   (snes/game/'s `@original` names), the cartridge's byte being its value at frame K - 1 (the cartridge did not
   write it). Fail: a byte last written by a converted routine, or one the original did not write in frame K.

   Late frames, from the marks ($00 the blank routine's first instruction, $81 its last write after asking for the
   frame, $82 the SA-1's interrupt when its frame is done, $83 the sprite table built), for the blanks that ask for
   game frames 1 to N: each blank's routine ends inside the blank (line 225 to 261) and within 50,350 clocks of
   its start; between its $81 and the next blank's $00, a $82 and then a $83. Reported: the worst blank routine and
   the worst SA-1 frame ($81 to $82), and $81 to $83.

3. Picture (check 3), when K is 11 or more: 10 game frames before K, spread evenly. Game frame j's sprites are in
   the picture of snesbox frame R0 + j (its blank sent the table built from frame j) and in the original's
   display after frame end j: the film's record of the next core frame but one after that frame end's (checked:
   its sprite table is that frame end's). Richter is isolated by the sprite table on each side: in the original's,
   the entries EmitObjectSprites wrote for slot 0 (the frame end's emit list), each pixel where one of them is not
   transparent and no entry before it (in front) is, in the cells as the display starts (the record's memory and
   the writes before scanline 16's fetch, objplan.py's rule; a frame whose slot-0 cells are written during its
   display is reported and not used); on the SNES's, every OBJ (the cartridge draws only Richter), from a `dump`
   at the same frame (OAM and VRAM). Pass: the two sets of pixels are the same, less the original's pixels of
   entries in front, and every one of the original's has the same colour in both pictures (3-bit levels,
   piccmp.py's rule; the original's rows 3-226 against the SNES's 0-223).

--picture-at J,J,... compares the picture as 3 does at those game frames too, when slot 0's drawing state (the
bytes BuildOam reads: OBJ_X, OBJ_Y, OBJ_FRAME, OBJ_FACING_LEFT, OBJ_SPRITE_SET, OBJ_SPRITE_ATTR, OBJ_SPRITE_FLIP) is
the original's there; it is not check 3 (which is the 10 frames before K) and is reported apart.

4. A run of the pad chosen here (FREE_PAD: walking both ways on the carriage's lower deck, a jump in place, a
   jump left up to its higher deck and one right back down, walking there, crouching, the whip standing, crouching
   and jumping; 749 frames, kept on the decks: in the film's play he stands on the lower deck (Y $8A) at X $43 to
   $66 and on the higher (Y $82) at X $10 to $3B, and walking off the right end falls, RichterToFall, not
   converted), with `state` and `marks`: no stub, no late blank (as 2's checks), and the pictures to
   build/snes/playshow/playshow.mp4 (256 x 224 doubled, 60 frames a second, H.264 by /opt/homebrew/bin/ffmpeg).

Writes result.json in the run's directory and prints the results. Exit 1 when a check fails.
"""
import argparse
import json
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
import film  # noqa: E402
import objplan  # noqa: E402
import piccmp  # noqa: E402
import statemap  # noqa: E402
import writelog  # noqa: E402

RUN = os.path.join(TOP, "build", "snes", "measure", "film_00")
OUT = os.path.join(TOP, "build", "snes", "playshow")
SNESBOX = os.path.join(TOP, "build", "snes", "tools", "snesbox")
BSNES = os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")
FFMPEG = "/opt/homebrew/bin/ffmpeg"
BLANK = 50350
SNAP = 2048 + 8192
SNES_PIC = 256 * 224 * 3
PCE_W, PCE_H = 256, 243
MAIL = {"FrameGo": 0x80, "Sa1Ready": 0x81, "GameFrames": 0x82, "StubHit": 0x84, "LateCount": 0x85, "NmiCount": 0x87,
        "PadSnes": 0x89, "ChannelOdd": 0x8B, "OamCount": 0x8C}
PCE_TO_SNES = ("B", "Y", "SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT")
NOT_COMPARED = ("zTemp", "ListChannel", "ListWord", "ScriptSlot", "zFrameTick", "zSubStep", "zPaused", "zField8E")
# The pad of check 4, in steps of (frames, SNES buttons or "-").
FREE_PAD = [(30, "-"), (6, "RIGHT"), (20, "-"), (25, "LEFT"), (20, "-"), (2, "Y"), (40, "-"), (24, "B"), (40, "-"),
            (40, "DOWN"), (2, "DOWN+Y"), (40, "DOWN"), (20, "-"), (24, "LEFT+B"), (24, "LEFT"), (30, "-"), (2, "Y"),
            (40, "-"), (8, "LEFT"), (20, "-"), (14, "RIGHT"), (20, "-"), (24, "RIGHT+B"), (24, "RIGHT"), (30, "-"),
            (12, "B"), (2, "B+Y"), (40, "-"), (10, "LEFT"), (20, "-"), (2, "Y"), (30, "-"), (24, "DOWN"), (40, "-")]


def snesbox(rom, script, out, timeout=3600):
    r = subprocess.run([SNESBOX, "--core", BSNES, "--rom", rom, "--script", script, "--out", out],
                       capture_output=True, text=True, timeout=timeout)
    if r.returncode:
        raise SystemExit("playcheck: snesbox failed\n" + r.stdout + r.stderr)


def snaps(path):
    d = open(path, "rb").read()
    if len(d) % SNAP:
        raise SystemExit(f"playcheck: {path} is not whole snapshots")
    return [d[i:i + SNAP] for i in range(0, len(d), SNAP)]


def at(snap, addr):
    if 0x3000 <= addr < 0x3800:
        return snap[addr - 0x3000]
    if 0x6000 <= addr < 0x8000:
        return snap[2048 + addr - 0x6000]
    raise ValueError(f"${addr:04X} is not in a snapshot")


def mail(snap, name, size=1):
    o = 2048 + MAIL[name]
    return int.from_bytes(snap[o:o + size], "little")


def pad_buttons(p):
    names = [PCE_TO_SNES[b] for b in range(8) if p >> b & 1]
    return "+".join(names) if names else "-"


def ends_of(run):
    """Every game frame end of the film: [(frames, base RAM)], cached beside the film's output."""
    cache = os.path.join(OUT, "ends.bin")
    if os.path.exists(cache) and os.path.getmtime(cache) > os.path.getmtime(os.path.join(run, "film.bin")):
        d = open(cache, "rb").read()
        return [(struct.unpack_from("<I", d, i)[0], d[i + 4:i + 4 + 8192]) for i in range(0, len(d), 8196)]
    out = []
    for r in film.records(run):
        for e in r["ends"]:
            out.append((e["frame"], bytes(e["zp"])))
    os.makedirs(OUT, exist_ok=True)
    with open(cache, "wb") as f:
        for fr, zp in out:
            f.write(struct.pack("<I", fr) + zp)
    return out


def compared(mp):
    """(native address, base RAM offset, name) of every byte compared."""
    out = []
    for name, addr, kind, count, origs, size in mp.lines:
        if name.startswith(NOT_COMPARED):
            continue
        if name.startswith("OBJ_"):
            addrs = [addr] if kind == "byte" else [addr, addr + 1]
        else:
            addrs = range(addr, addr + size)
        for a in addrs:
            k = (a - addr) // 2 if kind == "word" else a - addr
            out.append((a, mp.original[a], f"{name}[{k}]" if count > 1 or kind == "word" and size > 2 else name))
    return out


def converted_names():
    names = set()
    for f in os.listdir(os.path.join(TOP, "snes", "game")):
        if f.endswith(".s"):
            for ln in open(os.path.join(TOP, "snes", "game", f)):
                if ln.startswith("; @original "):
                    names.add(ln.split()[2])
    return names


def marks_of(path):
    return [tuple(int(x) for x in ln.split()) for ln in open(path)]


def timing(marks, first_nmi, n):
    """Blank routines from the first_nmi-th $00 (from 0) for n game frames: their clocks, and the SA-1's."""
    starts = [i for i, m in enumerate(marks) if m[1] == 0x00]
    rows, bad = [], []
    for k in range(n):
        si = starts[first_nmi + k]
        nxt = starts[first_nmi + k + 1] if first_nmi + k + 1 < len(starts) else len(marks)
        seq = marks[si:nxt]
        vals = [m[1] for m in seq]
        if vals[:4] != [0x00, 0x81, 0x82, 0x83] or len(vals) != 4:
            bad.append({"frame": k + 1, "marks": [f"{v:02X}" for v in vals]})
            continue
        s, e, d, b = seq
        rows.append({"frame": k + 1, "blank_clocks": e[0] - s[0], "end_line": e[2], "sa1_clocks": d[0] - e[0],
                     "to_table_built": b[0] - e[0], "inside": 225 <= e[2] <= 261 and e[0] - s[0] < BLANK})
    return rows, bad


def tape(path, lines):
    with open(path, "w") as f:
        f.write("".join(ln + "\n" for ln in lines))


def main():
    ap = argparse.ArgumentParser(description="the play test cartridge on bsnes")
    ap.add_argument("--start", type=int, default=12813)
    ap.add_argument("--frames", type=int, default=600)
    ap.add_argument("--reuse", action="store_true")
    ap.add_argument("--no-free", action="store_true")
    ap.add_argument("--picture-at", help="game frames J,J,...: the picture compared there too (see the head)")
    a = ap.parse_args()
    work = os.path.join(OUT, f"start_{a.start}")
    data = os.path.join(work, "data")
    os.makedirs(work, exist_ok=True)
    rom = os.path.join(OUT, f"playshow_{a.start}.sfc")
    if not a.reuse:
        for cmd in ([sys.executable, os.path.join(TOP, "tools", "snes", "assets", "playdata.py"), RUN, str(a.start), "--out", data],
                    [sys.executable, os.path.join(TOP, "tools", "snes", "build.py"), "--playshow", data]):
            r = subprocess.run(cmd, capture_output=True, text=True, timeout=1800)
            sys.stdout.write(r.stdout)
            if r.returncode:
                raise SystemExit("playcheck: " + " ".join(os.path.relpath(c, TOP) if c.startswith(TOP) else c for c in cmd)
                                 + " failed\n" + r.stderr)
        os.replace(os.path.join(TOP, "build", "snes", "playshow.sfc"), rom)
    result = {"start_core_frame": a.start, "frames": a.frames}
    failed = []

    ends = ends_of(RUN)
    s = [i for i, (fr, _) in enumerate(ends) if fr == a.start - 1]
    if len(s) != 1:
        raise SystemExit(f"playcheck: the film has {len(s)} frame ends in core frame {a.start}")
    s = s[0]
    if s + a.frames >= len(ends):
        raise SystemExit("playcheck: the film ends before the frames asked for")
    orig = [ends[s + j] for j in range(a.frames + 1)]          # orig[0] is the start
    pads = [zp[0x228] for _, zp in orig]

    # 1. The alignment.
    script = os.path.join(work, "cal.txt")
    with open(script, "w") as f:
        f.write("state cal 12\n")
    snesbox(rom, script, work, 600)
    cal = snaps(os.path.join(work, "cal.state"))
    r0 = next((k + 1 for k, sn in enumerate(cal) if mail(sn, "GameFrames", 2) >= 1), None)
    if r0 is None or mail(cal[r0 - 1], "GameFrames", 2) != 1:
        raise SystemExit("playcheck: the cartridge ran no game frame, or more than one, in its first 12 frames")
    result["first_game_frame_in_snesbox_frame"] = r0

    # 2. Lockstep and late frames.
    tape(os.path.join(work, "lock.tape"), ["-"] * (r0 - 1) + [pad_buttons(p) for p in pads[1:]])
    with open(os.path.join(work, "lock.txt"), "w") as f:
        f.write(f"tape lock.tape\nstate lock {r0 - 1 + a.frames}\nmarks lock\n")
    snesbox(rom, os.path.join(work, "lock.txt"), work)
    sn = snaps(os.path.join(work, "lock.state"))
    marks = marks_of(os.path.join(work, "lock.marks"))
    last = sn[r0 - 2 + a.frames]
    runs_ok = all(mail(sn[r0 - 2 + j], "GameFrames", 2) == j for j in range(1, a.frames + 1))
    late = mail(last, "LateCount", 2)
    stub = mail(last, "StubHit")
    rows, bad = timing(marks, 0, a.frames)
    over = [t for t in rows if not t["inside"]]
    result["late_frames"] = {"late_blanks": late, "stub_hit": stub, "game_frames_one_a_video_frame": runs_ok,
                             "blanks_with_marks_out_of_order": bad[:10], "blank_routines_outside_the_blank": over[:10],
                             "channel_odd": mail(last, "ChannelOdd")}
    if rows:
        w = max(rows, key=lambda t: t["blank_clocks"])
        ws = max(rows, key=lambda t: t["sa1_clocks"])
        wb = max(rows, key=lambda t: t["to_table_built"])
        result["late_frames"].update(worst_blank={"frame": w["frame"], "clocks": w["blank_clocks"], "share": round(w["blank_clocks"] / BLANK, 4)},
                                     worst_sa1_frame={"frame": ws["frame"], "clocks": ws["sa1_clocks"]},
                                     worst_to_sprite_table={"frame": wb["frame"], "clocks": wb["to_table_built"]})
    late_ok = runs_ok and not late and not stub and not bad and not over
    if not late_ok:
        failed.append("late frames")

    mp = statemap.Map()
    cmp_set = compared(mp)
    result["lockstep_bytes_compared"] = len(cmp_set)
    K, diffs = None, []
    for j in range(1, a.frames + 1):
        cur = sn[r0 - 2 + j]
        d = [(addr, o, name) for addr, o, name in cmp_set if at(cur, addr) != orig[j][1][o]]
        if d:
            K, diffs = j, d
            break
    result["K"] = K
    if K is None:
        result["lockstep"] = f"no difference in {a.frames} frames"
    else:
        fk, fk1 = orig[K][0], orig[K - 1][0]
        result["K_core_frames"] = {"frame_end_frames": fk, "in_core_frame": fk + 1}
        wpath = writelog.run(fk1, fk + 1, os.path.join(work, "writes_run"))
        wf = [f for f in writelog.frames(wpath) if f["end"] == fk]
        if len(wf) != 1:
            raise SystemExit(f"playcheck: the write log has no game frame ending at {fk}")
        names = writelog.Names()
        conv = converted_names()
        prev = sn[r0 - 3 + K] if K > 1 else None
        rows2, bad_k = [], []
        for addr, o, name in diffs:
            ws_ = [(v, names.name(ph, lg), [names.name(p2, l2) for p2, l2 in ch]) for off, v, ph, lg, ch in wf[0]["writes"] if off == o]
            cart_prev = at(prev, addr) if prev is not None else orig[0][1][o]
            row = {"byte": name, "native": f"${addr:04X}", "original": f"${0x2000 + o:04X}",
                   "cartridge_value": at(sn[r0 - 2 + K], addr), "original_value": orig[K][1][o],
                   "cartridge_value_before": cart_prev, "original_value_before": orig[K - 1][1][o],
                   "original_writes_in_frame_K": [{"value": v, "by": n, "inside": " < ".join(reversed(ch))} for v, n, ch in ws_]}
            # The original's writes in frame K in order, less those of routines not converted: what the
            # cartridge's converted routines alone would leave. Explained when that is the cartridge's value.
            expect, missing = orig[K - 1][1][o], []
            for v, n_, ch in ws_:
                if n_.split()[0].split("@")[0] in conv:
                    expect = v
                else:
                    missing.append(n_)
            row["converted_routines_alone_leave"] = expect
            if not ws_:
                row["cause"] = "the original did not write it in frame K: the cartridge changed it"
                bad_k.append(name)
            elif expect != at(sn[r0 - 2 + K], addr):
                row["cause"] = (f"the original's converted routines' writes leave ${expect:02X}, the cartridge "
                                f"${at(sn[r0 - 2 + K], addr):02X}: a converted routine's write differs")
                bad_k.append(name)
            else:
                lastw = [n_ for v, n_, ch in ws_ if n_.split()[0].split("@")[0] not in conv][-1]
                row["cause"] = f"the cartridge lacks the write of {lastw} (not converted)"
                row["unconverted_writers"] = sorted(set(missing))
            rows2.append(row)
        result["lockstep"] = {"differences_at_K": rows2, "not_traced_to_an_unconverted_routine": bad_k}
        if bad_k:
            failed.append("lockstep: a difference at K is not an unconverted routine's write")

    # 3. Pictures, before K.
    if K is not None and K <= 10:
        result["picture"] = f"not made: K is {K}, so there are not 10 game frames before it"
        failed.append("picture: fewer than 10 frames before K")
    else:
        hi = K if K is not None else a.frames + 1
        chosen = sorted({max(1, round((i + 1) * (hi - 1) / 10)) for i in range(10)})
        result["picture"] = picture(rom, work, r0, chosen, orig, pads)
        if result["picture"]["failed"]:
            failed.append("picture")

    # The picture at frames named, besides check 3: only where slot 0's drawing state is the original's.
    if a.picture_at:
        at_frames = [int(x) for x in a.picture_at.split(",")]
        keys = ((0x3208, 0xBC8), (0x3209, 0xB70), (0x32B8, 0xCD0), (0x32B9, 0xC78), (0x3578, 0xA68), (0x35D0, 0xAC0),
                (0x3628, 0xA10), (0x3680, 0xB18), (0x63C0, 0xFE8))
        unequal = [j for j in at_frames if any(at(sn[r0 - 2 + j], na) != orig[j][1][o] for na, o in keys)]
        if unequal:
            result["picture_at"] = f"not made: slot 0's drawing state differs from the original's at frames {unequal}"
            failed.append("picture at the frames named")
        else:
            result["picture_at"] = picture(rom, work, r0, at_frames, orig, pads)
            if result["picture_at"]["failed"]:
                failed.append("picture at the frames named")

    # 4. The chosen pad.
    if not a.no_free:
        result["free"] = free(rom, work, r0)
        if result["free"]["failed"]:
            failed.append("the chosen pad's run")

    result["failed"] = failed
    with open(os.path.join(work, "result.json"), "w") as f:
        json.dump(result, f, indent=1)
        f.write("\n")
    lf = result["late_frames"]
    print(f"playcheck: start core frame {a.start}; first game frame in snesbox frame {r0}")
    print(f"playcheck: 1. late frames over {a.frames} game frames: {lf['late_blanks']} late blanks, stub {lf['stub_hit']}, "
          f"out-of-order {len(lf['blanks_with_marks_out_of_order'])}, outside the blank {len(lf['blank_routines_outside_the_blank'])}; "
          f"worst blank {lf.get('worst_blank')}; worst SA-1 frame {lf.get('worst_sa1_frame')}; "
          f"worst to the sprite table {lf.get('worst_to_sprite_table')}")
    print(f"playcheck: 2. lockstep over {len(cmp_set)} bytes: K = {K}")
    if K is not None:
        for row in result["lockstep"]["differences_at_K"]:
            print(f"  {row['byte']} ({row['native']} / {row['original']}): cartridge {row['cartridge_value']:02X} "
                  f"(was {row['cartridge_value_before']:02X}), original {row['original_value']:02X} "
                  f"(was {row['original_value_before']:02X}); {row['cause']}")
    print(f"playcheck: 3. picture: {result['picture'] if isinstance(result['picture'], str) else result['picture']['summary']}")
    if "picture_at" in result:
        pa = result["picture_at"]
        print(f"playcheck: picture at the frames named: {pa if isinstance(pa, str) else pa['summary']}")
    if "free" in result:
        print(f"playcheck: 4. {result['free']['summary']}")
    print(f"playcheck: failed: {failed or 'nothing'}")
    return 1 if failed else 0


def picture(rom, work, r0, chosen, orig, pads):
    """Check 3 (see the head)."""
    # The SNES side: dumps and pictures at the chosen frames, on the same tape.
    lines, at_ = [], 0
    for j in chosen:
        k = r0 + j                      # the snesbox frame whose picture holds game frame j's sprites
        lines.append(f"run {k - at_}")
        lines.append(f"dump pic{j}")
        lines.append(f"shot pic{j}")
        at_ = k
    with open(os.path.join(work, "pic.txt"), "w") as f:
        f.write("tape lock.tape\n" + "\n".join(lines) + "\n")
    snesbox(rom, os.path.join(work, "pic.txt"), work)
    # The original's side: the records of the displays.
    want = {orig[j][0] + 2: j for j in chosen}
    recs = {}
    for r in film.records(RUN):
        if r["frame"] in want:
            j = want[r["frame"]]
            base = objplan.grid(r)
            vram = list(r["vram"])
            during = set()
            for kind, addr, value, clock in r["writes"]:
                if kind != 0:
                    continue
                s_, p_, li = objplan.where(clock, base)
                if li < objplan.index_of(objplan.FETCH) or (li == objplan.index_of(objplan.FETCH) and p_ < objplan.ACTIVE):
                    vram[addr] = value
                elif li <= objplan.index_of(objplan.LAST_FETCH):
                    during.add(addr // 64)
            recs[j] = (r["index"], list(r["sat"]), vram, during, film.picture(RUN, r)[2])
        if len(recs) == len(want):
            break
    pce_lv, _ = tables()
    out, failed_frames = [], []
    for j in chosen:
        idx, sat, vram, during, pic = recs[j]
        zp_end = None
        end_rec = None
        for r_frame, zp in [orig[j]]:
            zp_end = zp
        # slot 0's entries from the frame end's emit list (from the film: read again for that end)
        emit, table = end_emit(orig[j][0])
        if [tuple(e) for e in table] != [tuple(e) for e in sat]:
            failed_frames.append(j)
            out.append({"frame": j, "error": "the display's sprite table is not the frame end's"})
            continue
        slot0 = [k for k in range(64) if owner(emit, k) == 0]
        opaque_front, mask_o = set(), set()
        cells0 = set()
        low_prio = False
        for k, e in enumerate(sat):
            if e[0] == 0 and e[1] == 0:
                continue
            px = entry_pixels(e, vram)
            if k in slot0:
                cells0 |= {c for c, _, _ in objplan.entry_cells(e)[4]}
                if not e[3] & 0x80:
                    low_prio = True
                for p in px:
                    if p not in opaque_front:
                        mask_o.add(p)
            opaque_front |= px if k < (slot0[0] if slot0 else 64) else set()
        front = set()
        for k, e in enumerate(sat):
            if slot0 and k < slot0[0] and not (e[0] == 0 and e[1] == 0):
                front |= entry_pixels(e, vram)
        torn = sorted(c for c in cells0 if c in during)
        # the SNES's
        video = open(os.path.join(work, f"pic{j}.video"), "rb").read()
        mask_s = snes_obj_pixels(video)
        snes = snes_levels(os.path.join(work, f"pic{j}.ppm"))
        differ_px = [p for p in mask_o if snes[p] != pce_level(pic, p, pce_lv)]
        only_s = sorted((mask_s - front) - mask_o)
        only_o = sorted(mask_o - mask_s)
        ok = not differ_px and not only_s and not only_o and not torn and not low_prio
        if not ok:
            failed_frames.append(j)
        out.append({"frame": j, "snesbox_frame": r0 + j, "original_record": idx, "richter_pixels": len(mask_o),
                    "colour_differs": len(differ_px), "snes_only": len(only_s), "original_only": len(only_o),
                    "torn_cells": torn, "low_priority_entry": low_prio, "first_differences": (differ_px + only_s + only_o)[:8]})
    total = sum(x.get("richter_pixels", 0) for x in out)
    return {"frames": out, "failed": failed_frames,
            "summary": f"{len(chosen)} frames ({', '.join(str(j) for j in chosen)}), {total} of Richter's pixels; "
                       f"differing: {sum(x.get('colour_differs', 0) + x.get('snes_only', 0) + x.get('original_only', 0) for x in out)}; "
                       f"frames failing: {failed_frames or 'none'}"}


_ends_full = {}


def end_emit(frame):
    """The emit list and table of the frame end at `frame` (read from the film; cached on first use)."""
    if not _ends_full:
        for r in film.records(RUN):
            for e in r["ends"]:
                _ends_full[e["frame"]] = (e["emit"], e["table"])
    return _ends_full[frame]


def owner(emit, k):
    who = None
    for slot, first in emit:
        if first <= k:
            who = slot
    return who if k < 64 else None


def entry_pixels(e, vram):
    """The picture pixels (x, y) where a sprite table entry is not transparent, in the given memory."""
    x, y, w, h, cells = objplan.entry_cells(e)
    attr = e[3]
    hflip, vflip = bool(attr & 0x800), bool(attr & 0x8000)
    out = set()
    for c, cx, cy in cells:
        px = objplan.cell_pixels(vram[64 * c:64 * c + 64])
        ox = x + 16 * ((w // 16) - 1 - cx if hflip else cx)
        oy = y + 16 * ((h // 16) - 1 - cy if vflip else cy)
        for r in range(16):
            for q in range(16):
                if px[r][q]:
                    X = ox + (15 - q if hflip else q)
                    Y = oy + (15 - r if vflip else r)
                    if 0 <= X < 256 and 0 <= Y < 224:
                        out.add((X, Y))
    return out


def snes_obj_pixels(video):
    """The picture pixels where an OBJ of a `dump`'s OAM is not transparent (16 x 16 large, 8 x 8 small; OBSEL's
    name base $4000 words as the cartridge sets it; the second table not used)."""
    vram, oam = video[:65536], video[65536:65536 + 544]
    out = set()
    for i in range(128):
        x, y, t, at_ = oam[4 * i:4 * i + 4]
        hb = oam[512 + i // 4] >> (2 * (i % 4))
        x |= (hb & 1) << 8
        size = 16 if hb & 2 else 8
        if x >= 256:
            x -= 512
        hflip, vflip = bool(at_ & 0x40), bool(at_ & 0x80)
        tile0 = t | (at_ & 1) << 8
        for r in range(size):
            for q in range(size):
                tx, ty = q // 8, r // 8
                tile = (tile0 + tx + 16 * ty) & 0x1FF
                base = 2 * (0x4000 + 16 * tile)
                row = r % 8
                bit = 7 - q % 8
                v = 0
                for plane in range(4):
                    b = vram[base + (16 if plane >= 2 else 0) + 2 * row + (plane & 1)]
                    v |= (b >> bit & 1) << plane
                if v:
                    X = x + (size - 1 - q if hflip else q)
                    Y = (y + (size - 1 - r if vflip else r)) & 0xFF
                    if 0 <= X < 256 and Y < 224:
                        out.add((X, Y))
    return out


def tables():
    pce = {}
    for v, lv in piccmp.RB.items():
        pce[("rb", v)] = lv
    for v, lv in piccmp.G.items():
        pce[("g", v)] = lv
    return pce, None


def pce_level(pic, p, lv):
    x, y = p
    o = ((y + 3) * PCE_W + x) * 3
    return (lv.get(("rb", pic[o])), lv.get(("g", pic[o + 1])), lv.get(("rb", pic[o + 2])))


def snes_levels(path):
    w, h, b = piccmp.ppm(path)
    if (w, h) != (256, 224):
        raise SystemExit(f"playcheck: {path} is {w} x {h}")
    out = {}
    for y in range(224):
        for x in range(256):
            o = (y * 256 + x) * 3
            out[(x, y)] = tuple(piccmp.SNES5.get(b[o + k] >> 3) for k in range(3))
    return out


def free(rom, work, r0):
    """Check 4 (see the head)."""
    lines = ["-"] * (r0 - 1)
    for n, b in FREE_PAD:
        lines += [b] * n
    n = len(lines) - (r0 - 1)
    tape(os.path.join(work, "free.tape"), lines)
    with open(os.path.join(work, "free.txt"), "w") as f:
        f.write(f"tape free.tape\nstate free {len(lines) + 1}\nmarks free\n")
    snesbox(rom, os.path.join(work, "free.txt"), work)
    sn = snaps(os.path.join(work, "free.state"))
    last = sn[r0 - 2 + n]
    runs_ok = all(mail(sn[r0 - 2 + j], "GameFrames", 2) == j for j in range(1, n + 1))
    rows, bad = timing(marks_of(os.path.join(work, "free.marks")), 0, n)
    over = [t for t in rows if not t["inside"]]
    res = {"frames": n, "late_blanks": mail(last, "LateCount", 2), "stub_hit": mail(last, "StubHit"),
           "game_frames_one_a_video_frame": runs_ok, "blanks_with_marks_out_of_order": bad[:10],
           "blank_routines_outside_the_blank": over[:10], "channel_odd": mail(last, "ChannelOdd")}
    if rows:
        res["worst_blank"] = max(t["blank_clocks"] for t in rows)
        res["worst_sa1_frame"] = max(t["sa1_clocks"] for t in rows)
    frames_shown = sum(1 for j in range(1, n + 1) if sn[r0 - 2 + j][0x3578 - 0x3000])
    res["frames_with_richter_drawn"] = frames_shown
    # the video
    path = os.path.join(OUT, "playshow.mp4")
    p = subprocess.Popen([FFMPEG, "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "512x448",
                          "-r", "60", "-i", "-", "-an", "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "16", path],
                         stdin=subprocess.PIPE)
    fp = open(os.path.join(work, "free.film"), "rb")
    for k in range(len(lines) + 1):
        src = fp.read(SNES_PIC)
        out = bytearray()
        for y in range(224):
            r = src[y * 768:(y + 1) * 768]
            d = bytearray(1536)
            d[0::6], d[1::6], d[2::6] = r[0::3], r[1::3], r[2::3]
            d[3::6], d[4::6], d[5::6] = r[0::3], r[1::3], r[2::3]
            out += d + d
        p.stdin.write(out)
    p.stdin.close()
    if p.wait(timeout=3600):
        raise SystemExit("playcheck: ffmpeg failed")
    res["video"] = os.path.relpath(path, TOP)
    res["video_bytes"] = os.path.getsize(path)
    res["failed"] = not (runs_ok and not res["late_blanks"] and not res["stub_hit"] and not bad and not over
                         and res["video_bytes"] < 30 * 1024 * 1024)
    res["summary"] = (f"chosen pad, {n} game frames: {res['late_blanks']} late blanks, stub {res['stub_hit']}, "
                      f"out-of-order {len(bad)}, outside the blank {len(over)}; worst blank {res.get('worst_blank')}, "
                      f"worst SA-1 frame {res.get('worst_sa1_frame')}; Richter drawn in {frames_shown} frames; video "
                      f"{res['video']} ({res['video_bytes']} bytes)")
    return res


if __name__ == "__main__":
    sys.exit(main())
