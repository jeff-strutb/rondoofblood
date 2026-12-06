#!/usr/bin/env python3
"""stagecmp.py -- the whole ROM against the original, game frame by game frame, in a stage.

    python3 tools/snes/logic/stagecmp/stagecmp.py CONFIG.json [--frames N] [--skip-pce] [--workdir DIR]

Both sides run the same way and are compared at each game frame:

  PCE   measure (tools/snes/measure) runs a script made here with `film on`: the new game (the script of
        tools/snes/scripts/pce/_newgame.txt), the opening's natural length with no pad, Stage 0's first frame; for another
        stage, the stage's zStage and the stage-load mode poked at that point (the original's own StageEnter then loads it);
        then the pad of the config's profile. Every game frame end of the film has the base RAM ($2000-$3FFF) and the pad
        the frame read (BiosPadState, $2228).
  SNES  the ROM (build/snes/rondo.sfc) on sbx (tools/snes/logic/stagecmp/sbx.c: snesbox with `snap` and `poke`): the same
        navigation, the same pokes at the same game frames, snapshots (SA-1 internal RAM, BW-RAM's first 8 KB, the engine's
        kernel block) after every video frame.

A game frame is the engine's SA-1 frame (EngSa1Frames); a state is read where the SA-1 is idle (EngFrameDone) with that many
frames finished. A frame that finishes and is followed by the next within one video frame is not seen idle and is not compared
(the count is reported). The pad of PCE game frame k is the pad of SNES game frame k: the tape gives, in the run whose blank
starts the frame, the pad the PCE frame read (measured by calpad: the tape line of the frame's first run); the run is repeated
until the tape is as the previous run's timing makes it. At the sync (the first idle frame in the stage's play mode and stage) the
free-running counters the two machines reach it with differently (zFrameTick, the random number, zFrameCount) are poked from
the original's. Everything else is compared from then on.

Compared: every byte state.map places (tools/snes/logic/statemap.py), less NOT_COMPARED (the sound driver's, the BIOS's, the video
chip's, the scratch). Reported per differing name: the first game frame, how many frames, an example (both values, and one frame
before); KNOWN names with the reason they are not logic.

CONFIG.json: {"name": "00", "stage": 0, "frames": 3000, "pad": {"profile": "run", "seed": 3401}, "ignore": [], "route": null}
"""
import argparse
import json
import os
import struct
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", ".."))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "logic"))
import film  # noqa: E402
import statemap  # noqa: E402

SNESBOX = os.path.join(TOP, "work", "sbx")          # tools/snes/logic/stagecmp/sbx.c, built by build_sbx()
MEASURE = os.path.join(TOP, "build", "snes", "tools", "measure")
BSNES = os.path.join(TOP, "tools", "toolchains", "bsnes", "bsnes_libretro.dylib")
PCE_CORE = os.path.join(TOP, "tools", "toolchains", "pce", "mednafen_pce_libretro.dylib")
CUE = os.path.join(TOP, "references", "Akumajou Dracula X - Chi no Rondo (Japan)", "Akumajou Dracula X - Chi no Rondo (Japan).cue")
ROM = os.path.join(TOP, "build", "snes", "rondo.sfc")
SNAP = 2048 + 8192 + 256
ENG_SA1_FRAMES = 2048 + 8192 + 6          # EngSa1Frames ($41:0006), a word: the SA-1 frames finished
PCE_TO_SNES = ("B", "Y", "SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT")
# The effects systems' and the scratch bytes are not game logic's; the sound driver's are 'none' in the map.
NOT_COMPARED = ("zTemp", "ListChannel", "ListWord", "ScriptSlot", "SoundDriver", "Sound", "Bios", "zBios", "BlockMove", "RamAt22",
                "zCd", "zVdc", "zSound", "zRamBaseBank", "zDisplayDelay", "zFrameBusy", "zScriptPtr")
TICK, MODE, STAGE, SUB, PADB = 0x32, 0x30, 0x81, 0x38, 0x228
# Names that differ for a reason that is not the game's logic (checked, see the report's notes).
KNOWN = {
    "RasterStep": "video chip raster shadow (engine)", "RasterEffectNow": "video chip raster shadow (engine)",
    "VdcCrShadow": "video chip shadow", "ScrollBgx": "video chip scroll shadow", "ScrollBgy": "video chip scroll shadow",
    "zFrameCount": "vertical blank count: the original's late frames count too",
    "EventFlags": "sync frame only",
}



def build_sbx():
    out = SNESBOX
    src = os.path.join(TOP, "tools", "snes", "logic", "stagecmp", "sbx.c")
    if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(src):
        os.makedirs(os.path.dirname(out), exist_ok=True)
        r = subprocess.run(["cc", "-O2", "-I", os.path.join(TOP, "tools", "toolchains", "src", "bsnes", "bsnes", "target-libretro"),
                            "-o", out, src], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit("stagecmp: cannot build sbx\n" + r.stderr)


KB = 2048 + 8192                       # the kernel block in a snapshot


def kword(sn, off):
    return sn[KB + off] | sn[KB + off + 1] << 8


def sa1_frames(sn):
    return kword(sn, 6)


def frame_map(sn):
    """From the snapshots: (observed, start_run).
    observed[c] = the first snapshot index whose SA-1 is idle (EngFrameDone) with c SA-1 frames finished: the state the c-th
    frame leaves (a frame finished and followed by the next inside one video frame is never seen idle: not in the map).
    start_run[c] = the run (snapshot index) whose blank started the frame that is the c-th to finish: the tape line of that run
    is the pad the frame reads (measured, tools/snes/logic/stagecmp/calpad.py: the line of the frame's first run, 0 to 2 before its
    last). A blank starts the next frame at the start of the run after the one in which the previous finished; when that frame
    is already running at the snapshot that first shows the previous one finished (it finished in the clocks between the run's
    end and the blank), it started in that run."""
    observed, first_count = {}, {}
    for i, x in enumerate(sn):
        c = sa1_frames(x)
        if x[KB + 1] and c not in observed:
            observed[c] = i
        first_count.setdefault(c, i)
    start_run = {}
    for c in first_count:
        if c - 1 in first_count:
            i = first_count[c - 1]
            start_run[c] = i + 1 if sn[i][KB + 1] else i
    return observed, start_run


def at(snap, addr):
    if 0x3000 <= addr < 0x3800:
        return snap[addr - 0x3000]
    if 0x6000 <= addr < 0x8000:
        return snap[2048 + addr - 0x6000]
    raise ValueError(f"${addr:04X} is not in a snapshot")


def pad_buttons(p):
    names = [PCE_TO_SNES[b] for b in range(8) if p >> b & 1]
    return "+".join(names) if names else "-"


def snesbox(script, out, timeout=3600):
    srm = os.path.join(out, "rondo.srm")          # the save RAM persists between runs: every run starts with none
    if os.path.exists(srm):
        os.remove(srm)
    r = subprocess.run([SNESBOX, "--core", BSNES, "--rom", ROM, "--script", script, "--out", out],
                       capture_output=True, text=True, timeout=timeout)
    if r.returncode:
        raise SystemExit("stagecmp: snesbox failed\n" + r.stdout + r.stderr)


def pce_run(script, out, timeout=1800):
    os.makedirs(out, exist_ok=True)
    pic = os.path.join(out, "film.pic")
    if not os.path.islink(pic):
        if os.path.exists(pic):
            os.remove(pic)
        os.symlink("/dev/null", pic)
    r = subprocess.run([MEASURE, "--core", PCE_CORE, "--cue", CUE, "--system", os.path.join(TOP, "build", "rondo", "system"),
                        "--script", script, "--out", out, "--idle", "D2174-D2176", "--from", "20000"],
                       capture_output=True, text=True, timeout=timeout)
    if r.returncode:
        raise SystemExit("stagecmp: measure failed\n" + r.stdout + r.stderr)


def ends_of(run):
    cache = os.path.join(run, "ends.bin")
    fb = os.path.join(run, "film.bin")
    if os.path.exists(cache) and os.path.getmtime(cache) > os.path.getmtime(fb):
        d = open(cache, "rb").read()
        return [(struct.unpack_from("<I", d, i)[0], d[i + 4:i + 4 + 8192]) for i in range(0, len(d), 8196)]
    out = []
    for r in film.records(run):
        for e in r["ends"]:
            out.append((e["frame"], bytes(e["zp"])))
    with open(cache, "wb") as f:
        for fr, zp in out:
            f.write(struct.pack("<I", fr) + zp)
    return out


def snaps(path):
    d = open(path, "rb").read()
    if len(d) % SNAP:
        raise SystemExit(f"stagecmp: {path} is not whole snapshots")
    return [d[i:i + SNAP] for i in range(0, len(d), SNAP)]


def compared(mp, ignore):
    """(native address, base RAM offset, label) of every byte compared."""
    out = []
    skip = NOT_COMPARED + tuple(ignore)
    for name, addr, kind, count, origs, size in mp.lines:
        if name.startswith(skip):
            continue
        addrs = range(addr, addr + size)
        for a in addrs:
            if a not in mp.original:
                continue
            k = (a - addr) // 2 if kind == "word" else a - addr
            out.append((a, mp.original[a], f"{name}[{k}]" if count > 1 or (kind == "word" and size > 2) else name))
    return out


def sync_index(ends, mode, stage):
    for i, (_, zp) in enumerate(ends):
        if zp[MODE] == mode and (stage is None or zp[STAGE] == stage):
            return i
    raise SystemExit(f"stagecmp: the film has no game frame end in mode {mode:02X} stage {stage}")


def unwrap_ticks(snapshots):
    """Per snapshot (a video frame): the game frame count since the first, zFrameTick unwrapped (a step of 0 or 1)."""
    out, n, prev = [], 0, None
    for sn in snapshots:
        t = sn[TICK]
        if prev is not None:
            d = (t - prev) & 0xFF
            if d > 4:
                n = None
            elif n is not None:
                n += d
        out.append(n)
        prev = t
    return out


NEWGAME = os.path.join(TOP, "tools", "snes", "scripts", "pce", "_newgame.txt")
NAV = os.path.join(TOP, "tools", "snes", "logic", "stagecmp", "nav_newgame.txt")   # the SNES's new game: the same presses as _newgame.txt
FILM_START, STAGE0_CORE = 10186, 12806        # core frame the film starts at (after _newgame and 1,500); the stage-0 play starts ~12,795


def pad_lines(cfg, core_frames):
    """PCE script lines for core_frames frames of the config's pad profile (hold/run pairs; the film records what was read)."""
    import random
    pc = cfg.get("pad", {})
    prof, seed = pc.get("profile", "run"), pc.get("seed", 1)
    if prof == "random":
        return [f"random {seed} {core_frames} 8"]
    rng = random.Random(seed)
    table = pc.get("table") or [(46, "RIGHT"), (12, "RIGHT+II"), (10, "RIGHT+I"), (6, "I"), (5, "II"), (5, "LEFT"), (4, "DOWN"),
                                (4, "UP"), (3, "DOWN+I"), (2, "UP+I"), (3, "II+I")]
    tot = sum(w for w, _ in table)
    out, left = [], core_frames
    while left > 0:
        x = rng.uniform(0, tot)
        for w, b in table:
            x -= w
            if x <= 0:
                break
        n = min(left, rng.randint(3, 30))
        out += [f"hold {b}", f"run {n}"]
        left -= n
    return out


def pce_script_cont(cfg, core_c, enter_wait=None, pad_core=0):
    """Stage 0 played to the continue screen (RIGHT held: the lives run out), then the stage poked and the continue taken."""
    lines = [f"include {NEWGAME}", "wait 1500", "film on", "wait 2620", "hold RIGHT", f"run {core_c - STAGE0_CORE}"]
    if cfg.get("character"):
        lines += [f"poke 209f {cfg['character']:02x}"]
    lines += ["run 600", f"poke 2081 {cfg['stage']:02x}", "press I 6"]
    if enter_wait is None:
        lines += ["wait 1500"]
    else:
        lines += [f"wait {enter_wait}"] + pad_lines(cfg, pad_core) + ["wait 2"]
    lines += ["film off"]
    return "\n".join(lines) + "\n"


def build_snes_script(base, work, name, tape_lines, events, total, loaded):
    """sbx script: the base (nav, or loadstate + snap0), the tape, `snap` segments split at each event (the snapshot index
    after which the poke lines are made)."""
    out = [base.rstrip("\n")]
    pos, seg, files = 0, 0, []
    if loaded:
        out.append(f"snap0 {name}_s")
        files.append(f"{name}_s.snap")
        pos = 1
    if tape_lines is not None:
        with open(os.path.join(work, f"tape_{name}.txt"), "w") as t:
            t.write("".join(l + "\n" for l in tape_lines))
        out.append(f"tape tape_{name}.txt")
    for v, lines in sorted(events):
        n = v + 1 - pos
        if n < 0:
            raise SystemExit("stagecmp: events out of order")
        if n:
            out.append(f"snap {name}_{seg} {n}")
            files.append(f"{name}_{seg}.snap")
            seg += 1
        out += lines
        pos = v + 1
    out.append(f"snap {name}_{seg} {total - pos}")
    files.append(f"{name}_{seg}.snap")
    path = os.path.join(work, f"{name}.txt")
    open(path, "w").write("\n".join(out) + "\n")
    return path, files


def snes_compare(cfg, work, base, loaded, sync_pred, orig, pads, nframes, pokes, total, save=None, iterations=8):
    """Runs the SNES until its tape and event places are those its own timing makes; returns (sn, vf, v_sync).
    pokes: [(k, [sbx poke lines])] made after game frame k (k from the sync) is idle. save: (mode, path): a savestate at the
    first idle snapshot in that mode (made by one more run)."""
    mp_counters = [(addr - 0x3000, bytes(orig[0][1][addr - 0x3000:addr - 0x3000 + n])) for addr, n in ((0x3020, 4), (0x3032, 1), (0x3047, 3))]
    ctr = [f"poke 2 {off:04x} {b.hex()}" for off, b in mp_counters]
    tape_lines, prev_events = None, None
    vs, evpos = (0 if loaded else None), None
    shift = 1 if loaded else 0
    for it in range(iterations):
        events = []
        if vs is not None:
            events.append((vs, ctr))
        if evpos:
            events += evpos
        script, files = build_snes_script(base, work, f"p{it}", tape_lines, events, total, loaded)
        snesbox(script, work)
        sn = []
        for fn in files:
            sn += snaps(os.path.join(work, fn))
        observed, start_run = frame_map(sn)
        if vs is None:
            vs = idle_where(sn, 0, sync_pred)
            if vs is None:
                raise SystemExit("stagecmp: the SNES never reached the sync frame")
            print(f"stagecmp: SNES sync at video frame {vs}")
            continue
        base_c = sa1_frames(sn[vs])
        vf = {k: observed[base_c + k] for k in range(0, nframes + 1) if base_c + k in observed}
        evpos = []
        for k, lines in pokes:
            if k not in vf:
                raise SystemExit(f"stagecmp: SNES game frame {k} is never seen idle: cannot poke there")
            evpos.append((vf[k], lines))
        lines_ = ["-"] * total
        for k in range(1, nframes + 1):
            r = start_run.get(base_c + k)
            if r is not None and 0 <= r - shift < len(lines_) and k < len(pads):
                lines_[r - shift] = pad_buttons(pads[k])
        have = max(vf)
        stable = tape_lines is not None and lines_ == tape_lines and evpos == prev_events
        print(f"stagecmp: run {it}: {have} game frames in {vf[have] - vs} video frames ({nframes - len(vf) + 1} never seen idle); "
              f"{'stable' if stable else 'tape/events changed'}")
        tape_lines, prev_events = lines_, evpos
        if stable:
            break
    else:
        print("stagecmp: warning: still changing after the last run")
    if save:
        vsave = idle_where(sn, vs, lambda x: x[MODE] == save[0])
        base_lines = base.rstrip("\n")
        out = [base_lines]
        if loaded:
            raise SystemExit("stagecmp: save from a loaded state is not supported")
        out.append("tape tape_save.txt")
        with open(os.path.join(work, "tape_save.txt"), "w") as t:
            t.write("".join(l + "\n" for l in tape_lines))
        # the same events up to the save, as the run's own script (poke places are before vsave)
        pos = 0
        for v, lines in sorted(events):
            if v >= vsave:
                break
            out.append(f"run {v + 1 - pos}")
            out += lines
            pos = v + 1
        out.append(f"run {vsave + 1 - pos}")
        out.append(f"savestate {save[1]}")
        path = os.path.join(work, "save.txt")
        open(path, "w").write("\n".join(out) + "\n")
        snesbox(path, work)
        print(f"stagecmp: state saved at video frame {vsave}: {save[1]}")
    return sn, vf, vs


def report(cfg, name, st, sn, vf, orig, cmp_set, last, work):
    K, names, ndiff = None, {}, []
    for k in range(0, last + 1):
        if k not in vf:
            ndiff.append(None)
            continue
        cur = sn[vf[k]]
        d = [(addr, o, lab) for addr, o, lab in cmp_set if at(cur, addr) != orig[k][1][o]
             and not (k == 0 and lab.split("[")[0] in ("zFrameTick", "zFrameCount", "zRandom0"))]
        ndiff.append(len(d))
        seen = set()
        for addr, o, lab in d:
            nm = lab.split("[")[0]
            e = names.setdefault(nm, {"first": k, "frames": 0, "example": None})
            if nm not in seen:
                e["frames"] += 1
                seen.add(nm)
            if e["example"] is None:
                prv = sn[vf[k - 1]] if k - 1 in vf else None
                e["example"] = {"byte": lab, "native": f"${addr:04X}", "original": f"${0x2000 + o:04X}", "snes": at(cur, addr),
                                "pce": orig[k][1][o], "snes_before": at(prv, addr) if prv else None,
                                "pce_before": orig[k - 1][1][o] if prv else None, "mode": orig[k][1][MODE]}
            if nm not in KNOWN and K is None:
                K = k
    rep = sorted(names.items(), key=lambda kv: (kv[1]["first"], kv[0]))
    result = {"name": name, "stage": st, "frames_compared": len([x for x in ndiff if x is not None]), "frames_asked": last + 1,
              "bytes": len(cmp_set), "K_not_known": K, "names": {n: e for n, e in rep}, "differing_counts": ndiff[:600]}
    with open(os.path.join(work, "result.json"), "w") as f:
        json.dump(result, f, indent=1)
    print(f"stagecmp: {name}: stage {st:02X}: {len(cmp_set)} bytes over {result['frames_compared']} of {last + 1} game frames; "
          f"first difference outside the known names at frame K = {K}; {len(rep)} names differ")
    fm = lambda v: "--" if v is None else f"{v:02X}"
    for n, e in rep[:150]:
        x = e["example"]
        print(f"  {'[known: ' + KNOWN[n] + '] ' if n in KNOWN else ''}{n}: first frame {e['first']} (mode {x['mode']:02X}), {e['frames']} frames; "
              f"e.g. {x['byte']} ({x['native']}/{x['original']}): snes {fm(x['snes'])} (was {fm(x['snes_before'])}), pce {fm(x['pce'])} (was {fm(x['pce_before'])})")
    return K


def idle_where(sn, lo, pred):
    return next((i for i in range(lo, len(sn)) if sn[i][KB + 1] and pred(sn[i])), None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("config")
    ap.add_argument("--frames", type=int)
    ap.add_argument("--skip-pce", action="store_true")
    ap.add_argument("--workdir")
    a = ap.parse_args()
    cfg = json.load(open(a.config))
    name, st = cfg["name"], cfg["stage"]
    work = a.workdir or os.path.join(TOP, "work", "cmp_" + name)
    os.makedirs(work, exist_ok=True)
    build_sbx()
    mp = statemap.Map()
    cmp_set = compared(mp, cfg.get("ignore", []))
    cont_state = os.path.join(TOP, "work", "cont.state")
    pce_dir = os.path.join(work, "pce")
    if cfg.get("kind") == "cont":
        # Stage 0 from its first frame to the continue screen (the pad: RIGHT held), the film of tools/snes/logic/stagecmp.
        if not (a.skip_pce and os.path.exists(os.path.join(pce_dir, "film.bin"))):
            sp = os.path.join(work, "pce.txt")
            open(sp, "w").write(f"include {NEWGAME}\nwait 1500\nfilm on\nwait 2620\nhold RIGHT\nrun {cfg['core_frames']}\nfilm off\n")
            pce_run(sp, pce_dir)
        ends = ends_of(pce_dir)
        e1 = sync_index(ends, 5, 0)
        ec = next((i for i in range(e1, len(ends)) if ends[i][1][MODE] == 7), None)
        nframes = min(cfg.get("frames", ec - e1 + 400), len(ends) - e1 - 1)
        orig = ends[e1:e1 + nframes + 1]
        pads = [zp[PADB] for _, zp in orig]
        print(f"stagecmp: PCE stage 0 starts at end {e1}; the continue screen (mode 7) at end {ec} (core frame {ends[ec][0]}): {ec - e1} game frames in")
        total = 4800 + int(nframes * 2.2) + 1500
        sn, vf, vs = snes_compare(cfg, work, open(NAV).read(), False, lambda x: x[MODE] == 5 and x[STAGE] == 0, orig, pads, nframes,
                                  [], total, save=(7, cont_state))
        report(cfg, name, 0, sn, vf, orig, cmp_set, min(max(vf), nframes), work)
        json.dump({"end_c": ec - e1, "core_c": ends[ec][0]}, open(os.path.join(TOP, "work", "cont.json"), "w"))
        return 0
    # a stage entered from the continue screen after stage 0's lives ran out
    cj = json.load(open(os.path.join(TOP, "work", "cont.json")))
    nframes_ask = a.frames or cfg.get("frames", 1000)
    if not (a.skip_pce and os.path.exists(os.path.join(pce_dir, "film.bin"))):
        probe = os.path.join(work, "pce_probe")
        sp = os.path.join(work, "probe.txt")
        open(sp, "w").write(pce_script_cont(cfg, cj["core_c"]))
        pce_run(sp, probe)
        pe = ends_of(probe)
        ec = sync_index(pe, 7, 0)
        e2 = next((i for i in range(ec, len(pe)) if pe[i][1][MODE] == 5 and pe[i][1][STAGE] == st), None)
        if e2 is None:
            raise SystemExit(f"stagecmp: the probe never reached stage {st:02X}'s play")
        enter_wait = pe[e2][0] + 12 - (pe[ec][0] + 600 + 6)
        open(os.path.join(work, "pce.txt"), "w").write(pce_script_cont(cfg, cj["core_c"], enter_wait, int(nframes_ask * 1.12) + 200))
        pce_run(os.path.join(work, "pce.txt"), pce_dir)
    ends = ends_of(pce_dir)
    ec = sync_index(ends, 7, 0)
    ep = next((i for i in range(ec, len(ends)) if ends[i][1][STAGE] == st and ends[i][1][MODE] == 7), None)
    e2 = next((i for i in range(ec, len(ends)) if ends[i][1][MODE] == 5 and ends[i][1][STAGE] == st), None)
    if e2 is None or ep is None:
        raise SystemExit("stagecmp: the film never reaches the stage's play")
    nframes = min((e2 - ec) + nframes_ask, len(ends) - ec - 1)
    orig = ends[ec:ec + nframes + 1]
    pads = [zp[PADB] for _, zp in orig]
    jp = ep - 1 - ec
    print(f"stagecmp: PCE continue screen at end {ec}; stage poked after frame {jp}; stage {st:02X}'s play at end {e2} (frame {e2 - ec}); {nframes} frames")
    stage_poke = [f"poke 2 0081 {st:02x}"] + ([f"poke 2 009f {cfg['character']:02x}"] if cfg.get("character") else [])
    nav_c = f"loadstate {cont_state}\n"
    total = int(nframes * 2.2) + 1500
    sn, vf, vs = snes_compare(cfg, work, nav_c, True, None, orig, pads, nframes, [(jp, stage_poke)], total)
    report(cfg, name, st, sn, vf, orig, cmp_set, min(max(vf), nframes), work)
    return 0


if __name__ == "__main__":
    sys.exit(main())
