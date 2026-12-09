#!/usr/bin/env python3
"""build.py: builds unit_check, the unit harness (native/checks/unit/README.md).

    NPCE_ROOT=/path/to/nativepce ~/.claude/bin/cpu-run -j 8 -m 4G -- python3 native/checks/unit/build.py [--reuse]

What it links:
  the record     every .c under src/rondo/<area>/, unedited, compiled with the host's C compiler
  the machine    machine.c (the CPU's registers, the bus, the mapper, ports trapped, PSG logged), and the generated
                 tables: routines.gen.c (the routines resident, from the @routine tags), residency.gen.c (where each
                 filed sector runs, from overlay_sectors.csv), fieldmap.gen.c (state_fields.csv as C)
  the traps      traps.gen.c: a function for every System Card entry the record calls and the machine does not define,
                 found from the linked objects' own undefined symbols (gen_traps.py), so none is stubbed by hand
  the native     native/rondo/src/data, math, system/state.c and system/fault.c (never main.c), with npce_shim.c for the three asset calls
  the harness    unit_math.c, unit_proof.c, run.c

It writes build/rondo/unit/unit_check. Every compile and link runs under the jobs `cpu-run` gave this command
($CPU_RUN_JOBS). It fails, saying what, when an object fails to compile, when a symbol is used and neither defined nor a
function with a prototype in the record's headers, or when the link fails.
"""
import glob
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(TOP, "build", "rondo", "unit")
CC = os.environ.get("CC", "cc")
JOBS = int(os.environ.get("CPU_RUN_JOBS", "1"))

RECORD_INC = ["-I", os.path.join(TOP, "src", "rondo", "include"), "-I", os.path.join(TOP, "syscard", "include")]
NATIVE_INC = ["-I", os.path.join(TOP, "native", "rondo", "src")]
# The record is certified with tools/rondo/ccheck.py, which runs `cc` (clang, on the Mac it was written on): gcc rejects
# access.h's ADDR_OF8 in a static initializer (access.h:33). So the record's side is built with clang, RECORD_CC (default
# clang), and the build refuses gcc. The record is never edited and access.h never shadowed.
RECORD_CC = os.environ.get("RECORD_CC", "clang")
RECORD_BASE = ["-std=c11", "-O2", "-w"]
# Two external functions of the same name in the record, with different signatures (richter_state.c:847
# push_hit_exit_shim(PushHit) and calls_b37.c:46 push_hit_exit_shim(bool)): they are different routines (the original keeps
# them in different overlays) that one link cannot hold. The record is not edited: calls_b37.c is compiled with its own
# renamed, so its two callers (calls_b37.c:681, :711) reach push_hit_exit_shim_calls_b37, and richter_state.c's callers
# keep push_hit_exit_shim. build.py refuses any other duplicated global, so no further collision is hidden.
RECORD_RENAMES = {
    os.path.join("src", "rondo", "object", "calls_b37.c"): ["-Dpush_hit_exit_shim=push_hit_exit_shim_calls_b37"],
}
BASE = ["-std=gnu11", "-O1", "-g", "-fno-strict-aliasing", "-w"]


def require_clang():
    try:
        v = subprocess.run([RECORD_CC, "--version"], capture_output=True, text=True).stdout
    except OSError:
        sys.exit(f"build: RECORD_CC={RECORD_CC} is not installed; the record is built with clang (see build.py)")
    if "clang" not in v.lower():
        sys.exit(f"build: RECORD_CC={RECORD_CC} is not clang ({v.splitlines()[0] if v else 'no version'}); gcc rejects "
                 f"access.h:33 and the record is not edited")


def run(cmd, what):
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=1800)
    if r.returncode:
        print(f"build: {what} failed:\n{r.stderr.rstrip()}", file=sys.stderr)
        sys.exit(1)
    return r.stdout


def compile_all(jobs, flags_for, reuse, cc_for=lambda src: CC):
    """jobs: [(source, object)]. All compiled in parallel; the first failure ends the build."""
    def one(job):
        src, obj = job
        if reuse and os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
            return None
        r = subprocess.run([cc_for(src)] + flags_for(src) + ["-c", src, "-o", obj], capture_output=True, text=True, timeout=1800)
        return (src, r.stderr) if r.returncode else None

    with ThreadPoolExecutor(max_workers=max(1, JOBS)) as pool:
        failed = [x for x in pool.map(one, jobs) if x]
    for src, err in failed:
        print(f"build: {os.path.relpath(src, TOP)} failed:\n{err.rstrip()}", file=sys.stderr)
    if failed:
        sys.exit(1)


def symbols(objs):
    undefined, defined = set(), set()
    for o in objs:
        for ln in run(["nm", "-g", "--undefined-only", o], "nm").splitlines():
            f = ln.split()
            if len(f) == 2 and f[0] == "U":
                undefined.add(f[1])
        for ln in run(["nm", "-g", "--defined-only", o], "nm").splitlines():
            f = ln.split()
            if len(f) == 3:
                defined.add(f[2])
    return undefined, defined


def libc_names():
    path = subprocess.run([CC, "-print-file-name=libc.so.6"], capture_output=True, text=True).stdout.strip()
    names = set()
    if os.path.isabs(path) and os.path.exists(path):
        for ln in run(["nm", "-D", "--defined-only", path], "nm libc").splitlines():
            f = ln.split()
            if len(f) == 3:
                names.add(f[2].split("@")[0])
    return names


def main():
    reuse = "--reuse" in sys.argv
    npce = os.environ.get("NPCE_ROOT")
    if not npce or not os.path.isdir(os.path.join(npce, "include", "npce")):
        sys.exit("build: give NPCE_ROOT, the nativepce checkout (its include/npce/npce.h is read for the asset calls)")
    require_clang()
    npce_inc = ["-I", os.path.join(npce, "include")]
    for d in ("rec", "nat", "har"):
        os.makedirs(os.path.join(OUT, d), exist_ok=True)

    run([sys.executable, os.path.join(HERE, "gen_routines.py"), os.path.join(OUT, "routines.gen.c")], "gen_routines")
    run([sys.executable, os.path.join(HERE, "gen_residency.py"), os.path.join(OUT, "residency.gen.c")], "gen_residency")
    run([sys.executable, os.path.join(HERE, "gen_fieldmap.py"), os.path.join(OUT, "fieldmap.gen.c")], "gen_fieldmap")

    record = sorted(glob.glob(os.path.join(TOP, "src", "rondo", "*", "*.c")))
    record = [s for s in record if os.sep + "include" + os.sep not in s]
    native = sorted(glob.glob(os.path.join(TOP, "native", "rondo", "src", "data", "*.c")) +
                    glob.glob(os.path.join(TOP, "native", "rondo", "src", "math", "*.c")) +
                    [os.path.join(TOP, "native", "rondo", "src", "system", f) for f in ("state.c", "fault.c")])
    harness = [os.path.join(HERE, f) for f in ("machine.c", "npce_shim.c", "unit_math.c", "unit_math_native.c", "unit_proof.c", "unit_proof_native.c", "run.c")]
    harness += [os.path.join(OUT, f) for f in ("routines.gen.c", "residency.gen.c", "fieldmap.gen.c")]

    def obj(kind, src):
        return os.path.join(OUT, kind, os.path.relpath(src, TOP if src.startswith(TOP + os.sep) else OUT)
                            .replace(os.sep, "_") + ".o")

    # The stage 4 voice-event check is built when the native driver is in the tree (native/rondo/src/audio, from
    # n-sound's branch): it needs music_tick and the driver's tables.
    audio = sorted(glob.glob(os.path.join(TOP, "native", "rondo", "src", "audio", "*.c")))
    audio = [s for s in audio if os.path.basename(s) != "audio.c"]       # audio.c is the game thread's: not linked here
    sound = bool(audio)
    record_side_extra = []
    if sound:
        harness += [os.path.join(HERE, f) for f in ("sound_check.c", "sound_record.c", "sound_native.c")]
        native += audio
    # Stage 5 unit groups, built when their files are in the tree (each group: record-side file, native-side file, the
    # native sources it tests).
    groups = []
    here_cases = os.path.join(HERE, "cases")
    native_src = os.path.join(TOP, "native", "rondo", "src")
    manifest = os.path.join(here_cases, "object", "sources.txt")
    object_sources = []
    if os.path.exists(manifest):                   # the object group's native sources, named by its writer, one a line
        object_sources = [ln.strip() for ln in open(manifest, encoding="utf-8")
                          if ln.strip() and not ln.lstrip().startswith("#")]
    for name, files in (("system", ["system/mode_state.c", "system/channels.c"]), ("video", ["video/raster_bands.c"]),
                        ("hud", ["hud/demo.c"]),
                        ("object", object_sources),
                        ("player", ["player/player_input.c"]),   # the adapter defines pad_held/pad_pressed: no system/pad.c
                        # menu: menu_unconverted.c stands in for vram_read/vram_write/vram_fill/glyph_object_step, so
                        # it must never be linked with the video/ area or glyph_objects.c: only raster_bands.c is
                        ("menu", ["menu/object.c", "menu/scene_objects.c", "menu/menu_unconverted.c",
                                  "system/channels.c"])):
        rec_c = os.path.join(here_cases, name, f"unit_{name}.c")
        nat_c = os.path.join(here_cases, name, f"unit_{name}_native.c")
        if os.path.exists(rec_c) and os.path.exists(nat_c):
            files = list(files)
            if name == "system":                  # scroll_speeds.c arrived with n-kernel's scroll units: add it when there
                if os.path.exists(os.path.join(native_src, "system", "scroll_speeds.c")):
                    files.append("system/scroll_speeds.c")
            if name == "menu":
                # The object helpers (object_clear, object_apply_velocity, object_step_frames) lived in menu/object.c
                # and moved to object/object.c with the object core: link whichever file holds them, and the object
                # core's weak stand-ins (object/wanted.c) when it is there.
                old = os.path.join(native_src, "menu", "object.c")
                core = os.path.join(native_src, "object", "object.c")
                if not os.path.exists(old):
                    files.remove("menu/object.c")
                # menu/object.c stays whenever it exists (it holds object_frame_list); the object core is added when it is
                # there and menu/object.c no longer defines the helpers too (else the two would collide)
                if os.path.exists(core) and not (os.path.exists(old) and
                                                 "void object_clear(" in open(old, encoding="utf-8").read()):
                    files.append("object/object.c")
                    if os.path.exists(os.path.join(native_src, "object", "wanted.c")):
                        files.append("object/wanted.c")
            extra = os.path.join(here_cases, name, "sources.txt")       # the group's writer adds sources here
            if os.path.exists(extra):
                files += [ln.strip() for ln in open(extra, encoding="utf-8")
                          if ln.strip() and not ln.lstrip().startswith("#") and ln.strip() not in files]
            srcs = [os.path.join(native_src, f) for f in files]
            missing = [s for s in srcs if not os.path.exists(s)]
            if missing:
                sys.exit(f"build: the {name} units are here but {', '.join(missing)} is not")
            harness += [rec_c, nat_c]
            stubs = os.path.join(here_cases, name, f"{name}_stubs.c")      # what the group's native files ask of an
            if os.path.exists(stubs):                                      # area it does not link (native side)
                harness.append(stubs)
            native += [s for s in srcs if s not in native]
            groups.append(name)
            record_side_extra.append(rec_c)
    if "hud" in groups or "player" in groups:      # data_bank over the machine's own banks (scene.c is not linked)
        harness.append(os.path.join(HERE, "native_data_bank.c"))
    jobs = [(s, obj("rec", s)) for s in record] + [(s, obj("nat", s)) for s in native] + \
           [(s, obj("har", s)) for s in harness]

    def flags(src):
        if src in record:
            return RECORD_BASE + RECORD_INC + RECORD_RENAMES.get(os.path.relpath(src, TOP), [])
        if src in native:
            return BASE + NATIVE_INC + npce_inc
        if src.endswith("_native.c") or src.endswith("_stubs.c") or src.endswith("native_data_bank.c") or src.endswith("fieldmap.gen.c"):
            return BASE + ["-I", HERE] + NATIVE_INC + npce_inc       # the native headers only
        if src.endswith("npce_shim.c"):
            return BASE + ["-I", HERE] + npce_inc
        if src.endswith("run.c"):
            defs = (["-DHAVE_SOUND"] if sound else []) + [f"-DHAVE_{g.upper()}" for g in groups]
            return BASE + defs + ["-I", HERE]
        return BASE + ["-I", HERE] + RECORD_INC

    record_side = [os.path.join(HERE, f) for f in ("machine.c", "unit_math.c", "unit_proof.c", "sound_record.c")] + record_side_extra

    def cc_for(src):
        return RECORD_CC if src in record or src in record_side or src.endswith("traps.gen.c") else CC

    if sound:
        print(f"build: the native driver is here ({len(audio)} audio files): the sound check is built (unit_check --sound)")
    print(f"build: compiling {len(record)} record files, {len(native)} native files, {len(harness)} harness files, "
          f"{JOBS} at a time")
    compile_all(jobs, flags, reuse, cc_for)

    # The logged services (services.csv): wrappers for the record's functions, stubs for the native counterparts that no
    # real native source defines. Written after the first compile, because which native symbols a real source defines is
    # read from its objects; a group's own no-op stub of the same function is set aside in favour of the logging one.
    real_defined = set()
    for src, o in jobs:
        if os.sep + "rec" + os.sep in o or src.endswith("_stubs.c"):
            continue
        for ln in run(["nm", "-g", "--defined-only", o], "nm").splitlines():
            f = ln.split()
            if len(f) == 3:
                real_defined.add(f[2])
    defined_file = os.path.join(OUT, "nonstub_defined.txt")
    with open(defined_file, "w") as f:
        f.write("\n".join(sorted(real_defined)) + "\n")
    print(run([sys.executable, os.path.join(HERE, "gen_services.py"), OUT, os.path.join(HERE, "services.csv"),
               defined_file], "gen_services").strip())
    svc_rec = os.path.join(OUT, "services_record.gen.c")
    svc_stub = os.path.join(OUT, "services_stubs.c")
    svc_tab = os.path.join(OUT, "services_table.gen.c")
    svc_log = os.path.join(HERE, "services.c")
    record_side.append(svc_rec)
    more = [(s, obj("har", s)) for s in (svc_rec, svc_stub, svc_tab, svc_log)]
    compile_all(more, flags, False, cc_for)
    jobs += more
    wrap_flags = [f"-Wl,--wrap={s}" for s in open(os.path.join(OUT, "services_wrap.txt")).read().split()]
    objs = [o for _, o in jobs]

    # A group's stub file may define what another group's stubs, or the harness's native_data_bank.c, also define
    # (data_bank, sound_play...). A stub's duplicate is set aside, compiled with the name changed, and said so here;
    # a duplicate between real native sources is not touched and fails the link.
    stub_owners = {}
    for src, o in jobs:
        if os.sep + "rec" + os.sep in o:
            continue
        for ln in run(["nm", "-g", "--defined-only", o], "nm").splitlines():
            f = ln.split()
            if len(f) == 3 and f[1] in "TDBRCSG":
                stub_owners.setdefault(f[2], []).append(src)
    renames = {}
    for sym, srcs in sorted(stub_owners.items()):
        if len(srcs) < 2:
            continue
        stubs = [s for s in srcs if s.endswith("_stubs.c")]
        keep = [s for s in srcs if s not in stubs] or \
               [s for s in stubs if os.path.basename(s).startswith("services_")] or stubs[:1]
        for s in stubs:
            if s not in keep:
                renames.setdefault(s, []).append(sym)
                print(f"build: {sym} in {os.path.relpath(s, TOP)} set aside: {os.path.relpath(keep[0], TOP)} defines it")
    if renames:
        again = [(s, o) for s, o in jobs if s in renames]
        compile_all(again, lambda s: flags(s) + [f"-D{y}={y}__set_aside" for y in renames[s]], False, cc_for)
    owners = {}
    for o in [o for _, o in jobs if os.sep + "rec" + os.sep in o]:
        for ln in run(["nm", "-g", "--defined-only", o], "nm").splitlines():
            f = ln.split()
            if len(f) == 3 and f[1] in "TDBRCSG":
                owners.setdefault(f[2], []).append(os.path.basename(o))
    dup = {k: v for k, v in owners.items() if len(v) > 1}
    if dup:
        sys.exit("build: global defined in two record files (the record is not edited; add a rename to RECORD_RENAMES, "
                 "saying which a case reaches): " + "; ".join(f"{k} in {', '.join(v)}" for k, v in sorted(dup.items())))
    undefined, defined = symbols(objs)
    rest = sorted(undefined - defined - libc_names() - {"_GLOBAL_OFFSET_TABLE_"})
    listing = os.path.join(OUT, "undefined.txt")
    with open(listing, "w") as f:
        f.write("\n".join(rest) + ("\n" if rest else ""))
    traps_c = os.path.join(OUT, "traps.gen.c")
    rc = subprocess.run([sys.executable, os.path.join(HERE, "gen_traps.py"), traps_c, listing]).returncode
    if rc:
        sys.exit("build: the machine's interface is incomplete (above); read each symbol, do not stub it")
    traps_o = obj("har", traps_c)
    compile_all([(traps_c, traps_o)], lambda s: BASE + ["-I", HERE] + RECORD_INC, False, cc_for)
    objs.append(traps_o)

    exe = os.path.join(OUT, "unit_check")
    run([CC, "-o", exe] + objs + wrap_flags, "link")
    print(f"build: {os.path.relpath(exe, TOP)} linked: {len(record)} record files unedited, {len(rest)} traps "
          f"({', '.join(rest[:12])}{' ...' if len(rest) > 12 else ''})")


if __name__ == "__main__":
    main()
