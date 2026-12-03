#!/usr/bin/env python3
"""gamebuild.py -- tools/snes/build.py --game: the whole cartridge, build/snes/rondo.sfc (+ rondo.msu and the rondo-N.pcm tracks beside it).

The steps (snes/game/CONVENTIONS.md "Build", snes/engine/ENGINE.md sections 2, 6, 7):
  1. prebuild: statemap.py (state.inc), gamedata.py, gamegen.py (each game source's wrapper: its own segment, @disc tables, NEAR_ stubs, long entries name__L);
  2. the engine's and the sound's data tools, in dependency order, each only if its products are older than its inputs (DATA_TOOLS below; `RONDO_DATA=skip`
     skips them all, `RONDO_DATA=force` runs them all);
  3. assemble: boot (ports.s), the kernel (snes/engine/kernel_*.s: S-CPU files raw in bank $00, SA-1 files wrapped like the game), every other engine file
     (SA-1 code wrapped; data units get a segment of their own and no wrapper), the sound (snes/sound: msu.s and spc/apu.s raw, the rest wrapped, spc_rom.s data);
  4. link once with every segment in an area of its own to learn the sizes and what no file defines; each unresolved name gets a placeholder that jumps to the
     halt screen with its number (kernel_halt.s), the link repeats until nothing is unresolved;
  5. pack: bank $00 the kernel; code files first-fit; ROM data in priority order (DATA_TIERS); MSU data (MSU_UNITS) into 64 KB virtual banks of rondo.msu (bank k at file offset MSU_BANKS_OFF + k * $10000); write the
     linker configuration (bank k = ROM file offset k * $8000, banks $00-$3F then $80-$BF: the 4 MB the SA-1 sees; a bank past the 128th is OVERFLOW, listed in
     rom_overflow.txt, its labels alias the first 128 banks); SPCDATA at a HiROM-style linear address ($C0:0000 + its file offset);
  6. link, set the header, checksum, write rondo.msu (symbol section for the halt screen + the bank images), rondo.sym, unresolved.txt.
"""
import collections
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
import time

BANK_ORDER = list(range(0x00, 0x40)) + list(range(0x80, 0xC0))
BANK_SIZE = 0x8000
VISIBLE_BANKS = 128                     # 4 MB: the SA-1's four 1 MB windows at their reset mapping
BANK0_CODE = 0xFFB0 - 0x8000            # bank $00 holds the header at $FFB0
MSU_BANKS_OFF = 0x100000                # engine.inc MSU_BANKS_OFF
MSU_SYM_CAP = 0x100000

# ---- what is data (no wrapper, a segment of its own), what goes to the MSU-1, what is read first ----
DATA_RE = re.compile(r"^(bg_load_[dim]\d+|obj_cell_\d+|bg_load_top|bg_map_blk_\d+|obj_data_\d+|obj_gc_\d+|obj_prof(_\d+)?|vlist_d\d+|vlist_t\d+|vlist_i\d+|vlist_top|native_(?:rod|rom|lsd|lst|ri)\d+|native_top|native_col_[0-9A-F]{2}_[01]|native_sc(?:tab|tile\d+|map\d+)|native_story_top|native_story_rec|native_sty\d+|native_stm\d+)$")        # native_*: tools/snes/native/rooms.py's units (snes/engine/native_*.s stubs)
MSU_RE = re.compile(r"^(bg_load_m\d+|bg_map_blk_\d+|native_rom\d+|native_stm\d+)$")        # bulk data only a load reads (ENGINE.md section 6): bg_load_build.py's MSU pool (tiles, palettes, screens, block tables) and the scene pictures
PAGED_RE = re.compile(r"^(obj_cell_\d+|vlist_t\d+|native_lst\d+|native_sc(?:tile|map)\d+)$")                       # DMA-source-only data (the sprite cells): ROM blocks 3-7, the S-CPU pages window F for the DMA (ENGINE.md section 6)
FIXED_BANKS = 96                                                # ROM blocks 0-2: banks $00-$3F, $80-$9F; the fixed class
PAGED_BANKS = 128                                               # 32 KB units of blocks 3-6 reachable by the linear label scheme ($C0 + ...)
# ROM data placement order (the first tiers are the ones the in-frame code reads most); what does not fit the 4 MB the SA-1 sees is overflow
DATA_TIERS = [r"^(obj_prof(_\d+)?|obj_gc_\d+)$", r"^(bg_load_top|bg_load_i\d+|bg_load_d\d+)$", r"^vlist_", r"^obj_data_"]
SCPU_RAW = ("kernel_boot", "kernel_scpu_", "kernel_halt", "kernel_header")
SCPU_SOUND = ("msu.s", "apu.s")
SCPU_DEFAULTS = ("SpcInit", "SpcService", "MsuInit", "MsuService")
# the -D that move the sound blocks to where ENGINE.md section 2 puts them (engine.inc has the same values)
DEFINES = ["-D", "MSU_BLOCK=%d" % 0x407400, "-D", "SND_BLOCK=%d" % 0x407200, "-D", "SND_DP=%d" % 0x7200]
# RONDO_PROFILE=1 builds the profiled cartridge (snes/engine/kernel_sa1_frame.s PROFILE): build/snes/rondo_prof.sfc, rondo_prof.msu, rondo_prof.sym and the tracks linked beside it;
# the plain build is the same bytes whether or not this has ever been used.
PROFILE = bool(os.environ.get("RONDO_PROFILE"))
ROM_NAME = "rondo_prof" if PROFILE else "rondo"
if PROFILE:
    DEFINES += ["-D", "PROFILE=1", "-D", "LATE_HALT=0"]   # a late frame is counted, not halted, so that the ring shows what follows it
# Edits applied to the staged copy of a file at build time, by file name (none now: every one that was here is made in the file itself).
PENDING_EDITS = {}
# every subsystem's generated include directory under build/snes/engine; a file's own comes first in its include path (bg_load and vlist both have d000.inc)
NATIVE_CODE = ["rooms.s", "colours.s", "scenes.s", "sprites.s", "story.s"]           # snes/native/ files that are part of the game build (their data: the native_* stubs in snes/engine, tools/snes/native/)
NATIVE_UNIT_RE = re.compile(r"^(RoD|RoM|LsD|LsT)(\d{3})\.inc$")
ENG_DIRS = ["bg_load", "vlist", "menu", "hud", "hud2", "bg_pal", "bg_raster", "bgfx", "obj", "obj2", "bg_map", "tally"]


# ---------------------------------------------------------------------------------------------------------------------------------
# the data tools
# ---------------------------------------------------------------------------------------------------------------------------------
def DATA_TOOLS(B):
    T = B.TOP
    e = lambda *p: os.path.join(T, "build", "snes", "engine", *p)
    tl = lambda *p: os.path.join(T, "tools", "snes", *p)
    assets = sorted(glob.glob(tl("assets", "*.py")))
    eng = lambda *n: [tl("engine", x) for x in n]
    snd = sorted(glob.glob(tl("sound", "*.py"))) + glob.glob(os.path.join(T, "snes", "sound", "spc", "driver.asm"))
    nat = lambda *p: os.path.join(T, "build", "snes", "native", *p)
    nt = lambda *n: [tl("native", x) for x in n]
    # (name, command, products that must exist, inputs whose newest mtime the products must not be older than, tools it follows)
    return [
        # MODE3 (native rooms): bg_load_build makes only the stage records (block tables, object stream image), vlist_build only the scene overlays' profiles
        ("bg_load_build", ["tools/snes/engine/bg_load_build.py", "--budget", "4", "--stage-only"], [e("bg_load", "top.inc"), e("bg_load", "d000.inc")],
         assets + eng("bg_load_build.py", "bgfx_words.py", "bgfx_data.py", "bgfx_progread.py", "room2_regions.py"), []),
        ("vlist_build", ["tools/snes/engine/vlist_build.py", "--scenes-only"], [e("vlist", "top.inc")], eng("vlist_build.py"), ["bg_load_build"]),
        ("bg_map_data", ["tools/snes/engine/bg_map_data.py"], [e("bg_map", "blk_23.bin")], eng("bg_map_data.py"), []),
        ("obj2_build", ["tools/snes/engine/obj2_build.py"], [os.path.join(T, "snes", "engine", "obj2_tabs.s")], eng("obj2_build.py", "obj2_data.py"), []),
        ("obj_build", ["tools/snes/engine/obj_build.py"], [e("obj", "bounds.txt"), e("obj", "cell_00.bin")], assets + eng("obj_build.py") + nt("story.py") + [os.path.join(T, "snes", "engine", "obj2_tabs.s"), os.path.join(T, "snes", "engine", "engine.inc")], ["obj2_build"]),
        ("native_sprites", ["tools/snes/native/sprites.py"], [nat("sprites", "sprites_tabs.inc"), nat("sprites", "summary.txt")], assets + nt("sprites.py") + eng("obj_build.py", "obj2_build.py", "menu_font.py", "menu_scenes.py") + [e("obj", "profiles.json")], ["obj_build"]),
        ("hud_build", ["tools/snes/engine/hud_build.py"], [e("hud", "hud_data.inc"), e("hud", "hud.json")], assets + eng("hud_build.py"), []),
        ("hud2_build", ["tools/snes/engine/hud2_build.py"], [e("hud2", "hud2_data.inc")], eng("hud2_build.py"), ["hud_build"]),
        ("bg_pal_build", ["tools/snes/engine/bg_pal_build.py"], [e("bg_pal", "bg_pal_hud.inc")], eng("bg_pal_build.py"), ["hud_build"]),
        ("menu_tables", ["tools/snes/engine/menu_tables.py"], [e("menu", "menu_t_entries.inc")], eng("menu_tables.py"), []),
        ("menu_font", ["tools/snes/engine/menu_font.py"], [e("menu", "menu_font0_data.inc")], eng("menu_font.py"), []),
        ("menu_scenes", ["tools/snes/engine/menu_scenes.py"], [e("menu", "menu_scene_data_a.inc")], eng("menu_scenes.py"), []),
        ("bg_raster_data", ["tools/snes/engine/bg_raster_data.py"], [os.path.join(T, "snes", "engine", "bg_raster_tables.inc")], eng("bg_raster_data.py"), []),
        ("tally_build", ["tools/snes/engine/tally_build.py"], [e("tally", "tally_draw_data.inc")], eng("tally_build.py"), []),
        # the native Mode 3 rooms (format_rooms.md, format_lists.md): RoD/RoM/LsD/LsT units, ri000.s, top.inc; bg_load_build's machinery reads vlist's animated.json (the tiles the lists rewrite)
        ("native_rooms", ["tools/snes/native/rooms.py"], [nat("rooms", "RoD000.inc"), nat("rooms", "RoM000.inc"), nat("rooms", "LsD000.inc"), nat("rooms", "LsT000.inc"),
                                                          nat("rooms", "ri000.s"), nat("rooms", "top.inc"), nat("rooms", "summary.json")],
         assets + eng("bg_load_build.py", "bgfx_words.py", "bgfx_data.py", "bgfx_progread.py", "vlist_build.py") + nt("rooms.py", "lists.py") + [e("vlist", "animated.json")], []),
        # colours imports rooms (its union is the one the layout uses): levels.inc (colours.s includes it), stage_SS_C.inc, layout.json
        ("native_colours", ["tools/snes/native/colours.py"], [nat("colours", "levels.inc"), nat("colours", "layout.json"), nat("colours", "stage_00_0.inc")],
         assets + nt("colours.py", "rooms.py", "lists.py"), ["native_rooms"]),
        ("native_story", ["tools/snes/native/story.py", "--stubs", "--no-compare"], [nat("story", "story_top.inc"), nat("story", "story_rec.inc"), nat("story", "sty000.inc"), nat("story", "stm000.inc")],
         assets + nt("story.py") + eng("vlist_build.py") + [tl("logic", "colourconv.py")], []),
        ("native_scenes", ["tools/snes/native/scenes.py", "--no-compare"], [nat("scenes", "sctab.inc"), nat("scenes", "scmap9.inc"), nat("scenes", "tiles9.bin")],
         assets + nt("scenes.py") + eng("vlist_build.py"), []),
        ("spc_build", ["tools/snes/sound/spc_build.py"], [os.path.join(T, "build", "snes", "sound", "spc_rom.s"), os.path.join(T, "build", "snes", "sound", "spc_msu.bin")], snd, []),
        ("msu_tracks", ["tools/snes/sound/msu_tracks.py"], [os.path.join(T, "build", "snes", "rondo-1.pcm"), os.path.join(T, "build", "snes", "rondo-106.pcm")],
         [tl("sound", "msu_tracks.py"), os.path.join(T, "snes", "sound", "msu.inc")], []),
    ]


def py_closure(B, script):
    """The tool's own file and every python module it imports (transitively) from the repository's tool directories."""
    dirs = [os.path.join(B.TOP, "tools", "snes", d) for d in ("assets", "engine", "logic", "native", "sound", "")] + [os.path.join(B.TOP, "tools", "rondo"), os.path.join(B.TOP, "tools")]
    seen, todo = set(), [os.path.join(B.TOP, script)]
    while todo:
        p = todo.pop()
        if p in seen or not os.path.exists(p):
            continue
        seen.add(p)
        for m in re.finditer(r"^\s*(?:import|from)\s+([\w., ]+?)(?:\s+import\b|\s*$|\s*#)", open(p).read(), re.M):
            for mod in re.split(r"[,\s]+", m.group(1)):
                for d in dirs:
                    q = os.path.join(d, mod + ".py")
                    if mod and os.path.exists(q):
                        todo.append(q)
                        break
    return sorted(seen)


def run_data_tools(B):
    mode = os.environ.get("RONDO_DATA", "")
    if mode == "list":
        print("build: data tools that would run:")
    if mode == "skip":
        print("build: data tools skipped (RONDO_DATA=skip)")
        return
    ran = set()
    for name, cmd, products, inputs, follows in DATA_TOOLS(B):
        mt = lambda p: os.path.getmtime(p) if os.path.exists(p) else 0
        newest_in = max([mt(p) for p in inputs + py_closure(B, cmd[0])] + [0])
        if name == "bg_load_build":      # animated.json is vlist_first's own product, not an input the tool makes stale by itself
            newest_in = max(mt(p) for p in inputs[:-1] + py_closure(B, cmd[0]))
        oldest_out = min(mt(p) for p in products)
        stale = mode == "force" or oldest_out == 0 or oldest_out < newest_in or any(f in ran for f in follows)
        if not stale:
            continue
        if mode == "list":
            print(f"build: {name} is stale"); ran.add(name)
            continue
        t0 = time.time()
        print(f"build: running {name} ({'forced' if mode == 'force' else 'stale'})", flush=True)
        r = subprocess.run([sys.executable] + cmd, cwd=B.TOP, capture_output=True, text=True)
        log = os.path.join(B.OUT, "game", f"tool_{name}.log")
        open(log, "w").write(r.stdout + r.stderr)
        if r.returncode:
            sys.exit(f"build: {name} failed ({os.path.relpath(log, B.TOP)}):\n" + (r.stdout + r.stderr)[-1500:])
        ran.add(name)
        print(f"build: {name} done in {time.time() - t0:.0f} s", flush=True)


# ---------------------------------------------------------------------------------------------------------------------------------
# small helpers (the linker's messages, the map's segment sizes)
# ---------------------------------------------------------------------------------------------------------------------------------
def unresolved(text):
    """{name: [stems of the files that refer to it]} from ld65's messages."""
    out = collections.defaultdict(list)
    for ln in text.splitlines():
        m = re.search(r"(?:(\S+?)(?:\(\d+\)|:\d+)?: )?(?:Warning|Error): Unresolved external [‘'](\w+)[’']", ln)
        if m:
            stem = os.path.basename(m.group(1) or "").rsplit(".", 1)[0]
            out[m.group(2)].append(stem)
    return out


def sizes(mapfile):
    out = {}
    for ln in open(mapfile):
        m = re.match(r"^(\S+)\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+[0-9A-F]{5}\s*$", ln)
        if m:
            out[m.group(1)] = int(m.group(4), 16)
    return out


def segment_ranges(mapfile):
    """{segment: (start, end)} from the map's Segment list."""
    out = {}
    for ln in open(mapfile):
        m = re.match(r"^(\S+)\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+[0-9A-F]{5}\s*$", ln)
        if m and int(m.group(4), 16):
            out[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return out


def hw_missing():
    """{name: count} from the `MISSING STATE: Name[count]` lines of snes/game/hw/*.txt that state.inc does not define."""
    import statemap
    inc = open(os.path.join(statemap.GEN, "state.inc")).read()
    have = set(re.findall(r"^(\w+)\s*=", inc, re.M))
    out = {}
    d = os.path.join(statemap.GAME_DIR, "hw")
    for f in sorted(glob.glob(os.path.join(d, "*.txt"))):
        for ln in open(f):
            m = re.match(r"\s*MISSING STATE:\s*(\w+)(?:\[(\d+)\])?", ln)
            if m and m.group(1) not in have:
                out[m.group(1)] = max(out.get(m.group(1), 1), int(m.group(2) or 1))
    return out


def one(B, path):
    """tools/snes/build.py --game-one snes/game/NAME.s: assemble one file into build/snes/game/one/NAME/, nothing shared written
    (state.inc only if missing or stale, atomically)."""
    import statemap
    import gamegen
    stem = os.path.basename(path)[:-2]
    if not os.path.exists(os.path.join(gamegen.GAME, stem + ".s")):
        sys.exit(f"build: no snes/game/{stem}.s")
    if statemap.state_stale():
        try:
            statemap.make_state()
        except ValueError as e:
            sys.exit(f"build: {e}")
    d = os.path.join(B.OUT, "game", "one", stem)
    os.makedirs(d, exist_ok=True)
    gamegen.generate_one(stem, d)
    gen = os.path.join(B.OUT, "logic", "gen")
    r = subprocess.run([B.CA65, "--cpu", "65816", "-U", "-g", "-I", os.path.join(B.SRC, "include"), "-I", os.path.join(B.SRC, "game"),
                        "-I", gen, "-o", os.path.join(d, stem + ".o"), os.path.join(d, stem + ".s")], capture_output=True, text=True)
    print((r.stdout + r.stderr).strip() or f"{stem}.s assembles")
    return r.returncode


# ---------------------------------------------------------------------------------------------------------------------------------
# the engine and the sound
# ---------------------------------------------------------------------------------------------------------------------------------
WORD_RE = re.compile(r"^(\s*(?:[A-Za-z_@][\w@]*:\s*)?)\.word(\s+)([^;]*)(;.*)?$")
IDENT_RE = re.compile(r"(?<![\w$%.@])[A-Za-z_]\w*")


def fix_words(text):
    """A `.word` of a label is a range error as soon as the label is not in bank $00 (the 24-bit value does not fit); `.addr` of it is the 16-bit address the
    converted code means (the game's own tables use it). Every .word line whose operands name a symbol becomes .addr."""
    out = []
    for ln in text.split("\n"):
        m = WORD_RE.match(ln)
        if m and "loword" not in m.group(3) and IDENT_RE.search(re.sub(r"\.\w+", "", m.group(3))):
            ln = m.group(1) + ".addr" + m.group(2) + m.group(3) + (m.group(4) or "")
        out.append(ln)
    return "\n".join(out)


def prepare_incs(B):
    """Copies of the generated includes (build/snes/engine/*/*.inc, i*.s) with fix_words applied, in build/snes/game/inc_fix/<dir>/ (first in the include path)."""
    root = os.path.join(B.OUT, "game", "inc_fix")
    shutil.rmtree(root, ignore_errors=True)
    for d in ENG_DIRS:
        sd = os.path.join(B.OUT, "engine", d)
        if not os.path.isdir(sd):
            continue
        os.makedirs(os.path.join(root, d))
        for f in os.listdir(sd):
            p = os.path.join(sd, f)
            if os.path.isfile(p) and (f.endswith(".inc") or re.match(r"^i\d+\.s$", f)) and os.path.getsize(p) < 8000000:
                open(os.path.join(root, d, f), "w").write(fix_words(open(p).read()))


SPC_BASE_S = """; Made by tools/snes/logic/gamebuild.py: where spc_msu.bin (the voices' sample sets) starts in rondo.msu (a 24-bit file offset).\n.p816\n.export SpcMsuBase\n.segment \"SPCBASE\"\nSpcMsuBase:\n    .faraddr %d\n"""


def includes(B, gen, stem):
    inc = ["-I", os.path.join(B.SRC, "include"), "-I", os.path.join(B.SRC, "game"), "-I", gen, "-I", os.path.join(B.SRC, "engine"),
           "-I", os.path.join(B.SRC, "sound"), "-I", os.path.join(B.SRC, "sound", "spc"), "-I", os.path.join(B.OUT, "sound"),
           "-I", B.TOP]                         # the repo root: the native_* stubs include build/snes/native/rooms/NAME.inc (ca65 does not search the working directory)
    first = [d for d in ENG_DIRS if stem.startswith(d + "_") or stem == d]
    for d in first + [d for d in ENG_DIRS if d not in first]:
        p = os.path.join(B.OUT, "engine", d)
        inc += ["-I", os.path.join(B.OUT, "game", "inc_fix", d), "-I", p, "--bin-include-dir", p]
    return inc


def asm(B, path, obj, inc, extra=()):
    """ca65 from the repository root (the data stubs .incbin by paths relative to it); returns (ok, message)."""
    r = subprocess.run([B.CA65, "--cpu", "65816", "-U", "-g"] + DEFINES + list(extra) + inc + ["-o", obj, path], capture_output=True, text=True, cwd=B.TOP)
    return r.returncode == 0, (r.stdout + r.stderr).strip()


def engine_sources(B, gamegen, game_stems, gen):
    """-> (raw objects of the S-CPU's side, [(stem, object, kind)] the rest: kind 'code' (wrapped), 'data' (own segment D_stem), 'spc' (SPCDATA)).
    Files that do not assemble stop the build (they are listed with their first error)."""
    src = B.SRC
    work = os.path.join(B.OUT, "game")
    stage = os.path.join(work, "engsrc")
    out = os.path.join(work, "src_eng")
    objd = os.path.join(work, "obj")
    for d in (stage, out):
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
    cand = [os.path.join(src, "engine", f) for f in sorted(os.listdir(os.path.join(src, "engine"))) if f.endswith(".s")]
    for sd in ("sound", os.path.join("sound", "spc")):
        cand += sorted(glob.glob(os.path.join(src, sd, "*.s")))
    cand += [os.path.join(src, "native", f) for f in NATIVE_CODE]               # the native engine files (snes/native/*.s): SA-1 code, wrapped like the engine's
    cand.append(os.path.join(B.OUT, "sound", "spc_rom.s"))
    raw, wrapped, data, spc = [], [], [], None
    for p in cand:
        name = os.path.basename(p)
        stem = name[:-2]
        mine = os.path.dirname(p).endswith("engine")
        text = open(p).read()
        if name == "spc_rom.s":
            spc = p
        elif (mine and name.startswith(SCPU_RAW)) or (not mine and (name in SCPU_SOUND or re.search(r"^;\s*@cpu\s+scpu", text, re.M))):
            raw.append(p)
        elif mine and DATA_RE.match(stem):
            data.append((p, stem))
        else:
            if stem in game_stems:
                sys.exit(f"build: {os.path.relpath(p, B.TOP)}: the game has a file of that name")
            q = os.path.join(stage, name)
            if name in PENDING_EDITS:
                text = PENDING_EDITS[name](text)
                print(f"build: {name}: edited in the staged copy (PENDING_EDITS: the source's owner has not applied the edit yet)")
            open(q, "w").write(fix_words(text))
            wrapped.append((p, stem))
    old = (gamegen.GAME, gamegen.SRC_OUT)
    gamegen.GAME, gamegen.SRC_OUT = stage, out
    try:
        gamegen.generate()
    finally:
        gamegen.GAME, gamegen.SRC_OUT = old
    bad = []
    raw_objs = []
    for p in raw:
        o = os.path.join(objd, "raw_" + os.path.relpath(p, src).replace(os.sep, "_")[:-2] + ".o")
        ok, msg = asm(B, p, o, includes(B, gen, os.path.basename(p)[:-2]))
        (raw_objs if ok else bad).append(o if ok else (p, msg))
    objs = []
    for p, stem in wrapped:
        o = os.path.join(objd, "game_" + stem + ".o")
        ok, msg = asm(B, os.path.join(out, stem + ".s"), o, includes(B, gen, stem))
        if ok:
            objs.append((stem, o, "code"))
        else:
            bad.append((p, msg))
    dstage = os.path.join(work, "src_data")
    shutil.rmtree(dstage, ignore_errors=True)
    os.makedirs(dstage)
    for p, stem in data:
        text = open(p).read()
        body = text.replace('.segment "CODE"', f'.segment "D_{stem}"')
        if f'.segment "D_{stem}"' not in body:
            body = f'.segment "D_{stem}"\n' + body
        q = os.path.join(dstage, stem + ".s")
        open(q, "w").write(fix_words(body))
        o = os.path.join(objd, "data_" + stem + ".o")
        ok, msg = asm(B, q, o, includes(B, gen, stem))
        if ok:
            objs.append((stem, o, "data"))
        else:
            bad.append((p, msg))
    if spc:
        o = os.path.join(objd, "data_spc_rom.o")
        ok, msg = asm(B, spc, o, includes(B, gen, "spc_rom"))
        if ok:
            objs.append(("spc_rom", o, "spc"))
        else:
            bad.append((spc, msg))
    if bad:
        sys.exit("build: these do not assemble:\n" + "\n".join(f"  {os.path.relpath(p, B.TOP)}: {m.splitlines()[0] if m else ''}" for p, m in bad[:30])
                 + (f"\n  ... and {len(bad) - 30} more" if len(bad) > 30 else ""))
    return raw_objs, objs


def stream_units(B):
    """The bg_load data units that hold an object stream image: read in every frame of a stage (LevelStreamBank), so they stay in ROM. Found in the index
    units' StageRec blocks: `BgStage_...:`, the block tables' `.faraddr`, a word, the image's `.faraddr BgDnnn+offset`."""
    out = set()
    d = os.path.join(B.OUT, "engine", "bg_load")
    for f in sorted(glob.glob(os.path.join(d, "i*.s"))):
        lines = open(f).read().splitlines()
        for i, ln in enumerate(lines):
            if ln.startswith("BgStage_") and ln.endswith(":") and i + 3 < len(lines):
                m = re.match(r"\s*\.faraddr\s+BgD(\d+)", lines[i + 3])
                if m:
                    out.add("bg_load_d%03d" % int(m.group(1)))
    return out


def classify(name, hwnames, hwhalves):
    base = name[:-3] if name.endswith("__L") else name
    if base in hwnames:
        return "engine-hardware (HWROUTINES.txt)"
    if base in hwhalves:
        return "hardware half (snes/game/hw/*.txt)"
    if re.match(r"^(Bios|Psg|Adpcm|Cd)", base):
        return "System Card BIOS"
    if re.match(r"^(Spc|Msu)", base):
        return "sound"
    return "logic/data (overlay table, window, other)"


def native_units_check(B):
    """Every native unit rooms.py made (build/snes/native/rooms/{RoD,RoM,LsD,LsT}NNN.inc) has its stub snes/engine/native_<name>.s, and every stub has its unit: a count that
    changed with the data stops the build here instead of dropping data (or linking a stale unit) silently."""
    if os.environ.get("RONDO_DATA") == "list":
        return
    d = os.path.join(B.OUT, "native", "rooms")
    made = {f[:-4].lower() for f in os.listdir(d) if NATIVE_UNIT_RE.match(f)} if os.path.isdir(d) else set()
    made |= {f[:-2] for f in os.listdir(d) if re.match(r"^ri\d{3}\.s$", f)} if os.path.isdir(d) else set()
    stubs = {f[len("native_"):-2] for f in os.listdir(os.path.join(B.SRC, "engine")) if re.match(r"^native_(rod|rom|lsd|lst|ri)\d{3}\.s$", f)}
    if made != stubs:
        sys.exit("build: native units and snes/engine/native_*.s stubs differ (rooms.py's unit count changed; add or remove the stubs): "
                 f"no stub for {sorted(made - stubs)[:8]}{'...' if len(made - stubs) > 8 else ''}; no unit for {sorted(stubs - made)[:8]}{'...' if len(stubs - made) > 8 else ''}")


def build(B):
    import statemap
    import gamedata
    import gamegen
    top, src, outd = B.TOP, B.SRC, B.OUT
    work = os.path.join(outd, "game")
    objd = os.path.join(work, "obj")
    os.makedirs(objd, exist_ok=True)
    gen = os.path.join(outd, "logic", "gen")
    try:
        statemap.main()
    except ValueError as e:
        sys.exit(f"build: {e}")
    if gamedata.main():
        sys.exit("build: gamedata.py failed")
    miss = hw_missing()
    if miss:
        sys.exit("build: MISSING STATE named in snes/game/hw/*.txt; run tools/snes/logic/pointerbanks.py to place them:\n"
                 + "".join(f"  {n}[{c}]\n" for n, c in sorted(miss.items())))
    run_data_tools(B)
    native_units_check(B)
    prepare_incs(B)
    files = gamegen.generate()
    inc0 = includes(B, gen, "")

    def asm1(path, name, stem=""):
        o = os.path.join(objd, name + ".o")
        ok, msg = asm(B, path, o, includes(B, gen, stem))
        if not ok:
            sys.exit(f"build: {os.path.relpath(path, top)}:\n{msg}")
        return o

    boot = [asm1(os.path.join(src, "boot", "ports.s"), "boot_ports")]      # header.s, reset.s and sa1.s are the kernel's (snes/engine/kernel_header.s, kernel_boot.s)
    game = {stem: asm1(os.path.join(gamegen.SRC_OUT, stem + ".s"), "game_" + stem, stem) for stem, _ in files}
    raw_objs, objs = engine_sources(B, gamegen, set(game), gen)
    boot += raw_objs
    kind = {}
    for stem, o, k in objs:
        game[stem] = o
        kind[stem] = k
        if k == "code":
            files.append((stem, None))
    pin = dict(files)

    def link(objects, cfg, extra):
        r = subprocess.run([B.LD65, "-C", cfg] + extra + objects, capture_output=True, text=True)
        return r.returncode, r.stdout + r.stderr

    def seg_of(stem):
        k = kind.get(stem)
        return "SPCDATA" if k == "spc" else (f"D_{stem}" if k == "data" else f"C_{stem}")

    # ---- the placeholders ----
    phs = {}                                  # name -> stem whose PH segment holds it
    ph_objs = []
    ids = {}
    msg = ""
    for attempt in range(6):
        names = sorted(phs)
        ids = {n: i for i, n in enumerate(names)}
        by = collections.defaultdict(list)
        for n, stem in sorted(phs.items()):
            by[stem].append(n)
        lines = [".p816\n.import Sa1HaltPlaceholder\n"]
        for stem, ns in sorted(by.items()):
            lines.append(f'.segment "PH_{stem}"\n' + "".join(
                f".export {n}\n{n}:\n    rep #$30\n    lda #{ids[n]}\n    jml Sa1HaltPlaceholder\n" for n in ns if n not in SCPU_DEFAULTS))
        lines.append('.segment "CODE"\n' + "".join(f".export {n}\n{n}:\n    rts\n" for n in names if n in SCPU_DEFAULTS))
        p = os.path.join(work, "placeholders.s")
        open(p, "w").write("; Made by tools/snes/logic/gamebuild.py: the names no file defines yet, each a jump to the halt screen with its number.\n" + "".join(lines))
        hn = ["; Made by tools/snes/logic/gamebuild.py: the placeholders' names, by number (kernel_halt.s prints them).\n.p816\n.export HaltNameTable, HaltNameCount\n"
              ".segment \"HALTNAMES\"\n", "HaltNameCount:\n    .word %d\n" % len(names), "HaltNameTable:\n"]
        hn += [f"    .faraddr HN{i}\n" for i in range(len(names))] or ["    .faraddr 0\n"]
        for i, n in enumerate(names):
            base = n[:-3] if n.endswith("__L") else n
            hn.append(f'HN{i}: .asciiz "{base}"\n')
        hp = os.path.join(work, "halt_names.s")
        open(hp, "w").write("".join(hn))
        open(os.path.join(work, "spc_msu_base.s"), "w").write(SPC_BASE_S % 0)
        ph_objs = [asm1(p, "placeholders"), asm1(hp, "halt_names"), asm1(os.path.join(work, "spc_msu_base.s"), "spc_msu_base")]
        allobjs = boot + list(game.values()) + ph_objs
        segnames = ["CODE", "HEADER", "VECTORS", "HALTNAMES", "SPCBASE"] + [seg_of(s) for s in game] + [f"PH_{s}" for s in sorted(set(phs.values()))]
        cfg0 = os.path.join(work, "size.cfg")
        with open(cfg0, "w") as f:
            f.write("MEMORY {\n" + "".join(f'    A{i}: start = $008000, size = $400000, file = "{work}/size_{i}.bin";\n' for i in range(len(segnames))) + "}\nSEGMENTS {\n"
                    + "".join(f"    {n}: load = A{i}, type = ro, optional = yes;\n" for i, n in enumerate(segnames)) + "}\n")
        rc, msg = link(allobjs, cfg0, ["-m", os.path.join(work, "size.map")])
        un = unresolved(msg)
        if rc == 0:
            break
        if not un:
            sys.exit("build: ld65 (sizes):\n" + msg[:3000])
        for n, stems in un.items():
            phs[n] = next((s for s in stems if s in game), sorted(game)[0])
    else:
        sys.exit("build: placeholders did not settle:\n" + msg[:3000])
    for f in glob.glob(os.path.join(work, "size_*.bin")):
        os.remove(f)
    sz = sizes(os.path.join(work, "size.map"))

    # ---- pack ----
    banks = collections.OrderedDict()                     # ROM bank index -> [segment names]
    used = collections.defaultdict(int)
    msu_banks = collections.OrderedDict()                 # MSU virtual bank -> [segment names]
    msu_used = collections.defaultdict(int)

    def put(i, names, size):
        banks.setdefault(i, []).extend(names)
        used[i] += size

    def cap(i):
        return BANK0_CODE if i == 0 else BANK_SIZE

    def total(stem):
        names = [seg_of(stem)] + ([f"PH_{stem}"] if f"PH_{stem}" in sz else [])
        return names, sum(sz.get(n, 0) for n in names)

    put(0, ["CODE"], sz.get("CODE", 0))
    code_pins = collections.defaultdict(list)
    loose = []
    for stem, p in files:
        if kind.get(stem) in ("data",):
            continue
        (code_pins[p] if p else loose).append(stem)
    for stem in code_pins.pop("core", []):
        names, size = total(stem)
        put(0, names, size)
    nxt = 1
    for p, stems in sorted(code_pins.items()):
        idx = nxt
        nxt += 1
        for stem in stems:
            names, size = total(stem)
            put(idx, names, size)
    for i, u in used.items():
        if u > cap(i):
            sys.exit(f"build: bank index {i} holds {u} bytes: the pinned files do not fit (bank $00 takes {BANK0_CODE})")

    def first_fit(items, start=1):
        for stem, names, size in items:
            if size > BANK_SIZE:
                sys.exit(f"build: {stem} is {size} bytes, more than a bank; split the file")
            for i in range(start, 4096):
                if used[i] + size <= cap(i):
                    put(i, names, size)
                    break
    # data: the classes. FIXED (ROM blocks 0-2): code and everything the SA-1 reads by address; PAGED (blocks 3-7): DMA-source-only units (PAGED_RE); MSU: MSU_RE
    data_stems = [s for s in kind if kind[s] == "data"]
    msu_stems = [s for s in data_stems if MSU_RE.match(s)]
    paged_stems = [s for s in data_stems if PAGED_RE.match(s)]
    rom_stems = [s for s in data_stems if s not in msu_stems and s not in paged_stems]
    ordered = []
    for pat in DATA_TIERS:
        ordered += sorted([s for s in rom_stems if re.match(pat, s) and s not in ordered])
    ordered += sorted(s for s in rom_stems if s not in ordered)

    def best_fit(items, limit):
        """Best fit, largest first: each unit goes into the bank (1 .. limit - 1) whose free space it fills most tightly; one that fits none opens the next bank (past the limit it
        is a fixed-class overflow, reported). The first fit in tier order leaves the gaps of 32,000-byte units in every bank; this one fills them with the small units."""
        for stem, names, size in sorted(items, key=lambda it: -it[2]):
            if size > BANK_SIZE:
                sys.exit(f"build: {stem} is {size} bytes, more than a bank; split the file")
            best = None
            for i in range(0, max(limit, max(used) + 1)):
                room = cap(i) - used[i]
                if room >= size and (best is None or room < cap(best) - used[best]):
                    best = i
            if best is None:
                best = max(max(used) + 1, 1)
                while used[best] + size > cap(best):
                    best += 1
            put(best, names, size)
    # SPCDATA (the SPC driver, core and tables) follows the last bank on a 64 KB boundary and must end inside block 2: the data banks stop short of it
    spc_banks = -(-sz.get("SPCDATA", 0) // BANK_SIZE)
    # the loose code files, the small tables and the data units are packed together: the small ones fill what the 30,000-byte units leave in every bank
    best_fit([(s, total(s)[0], total(s)[1]) for s in loose] + [("halt_names", ["HALTNAMES"], sz.get("HALTNAMES", 0)), ("spc_msu_base", ["SPCBASE"], sz.get("SPCBASE", 0))]
             + [(s, total(s)[0], total(s)[1]) for s in ordered], FIXED_BANKS - spc_banks - 1)
    errors = []
    mi = 0
    for stem in sorted(msu_stems, key=lambda s: -total(s)[1]):
        names, size = total(stem)
        if size > 0x10000:
            sys.exit(f"build: {stem} is {size} bytes, more than a 64 KB MSU bank")
        for i in range(1, 256):                           # virtual bank 0 is never used: an all-zero pointer means none
            if msu_used[i] + size <= 0x10000:
                msu_banks.setdefault(i, []).extend(names)
                msu_used[i] += size
                break
        else:
            errors.append("the MSU data does not fit 256 virtual banks of 64 KB")
            break
    nmsu = (max(msu_banks) + 1) if msu_banks else 0
    spc_msu_off = MSU_BANKS_OFF + nmsu * 0x10000
    spc_msu_file = os.path.join(outd, "sound", "spc_msu.bin")
    spc_msu = open(spc_msu_file, "rb").read() if os.path.exists(spc_msu_file) else b""
    if spc_msu_off + len(spc_msu) > 0x1000000:
        errors.append("the MSU data file passes 16 MB (24-bit offsets)")
    open(os.path.join(work, "spc_msu_base.s"), "w").write(SPC_BASE_S % spc_msu_off)
    asm1(os.path.join(work, "spc_msu_base.s"), "spc_msu_base")        # the size link had 0; the real offset is in the object the final link takes
    last = max(banks)
    nfixed = min(last + 1, FIXED_BANKS)
    viol = [i for i in sorted(banks) if i >= FIXED_BANKS]            # fixed-class groups that did not fit blocks 0-2
    pad_bank = nfixed % 2                                  # SPCDATA starts on a 64 KB boundary (HiROM-style linear addresses)
    spc_off = (nfixed + pad_bank) * BANK_SIZE
    spc_size = sz.get("SPCDATA", 0)
    if spc_off + spc_size > FIXED_BANKS * BANK_SIZE:
        errors.append(f"SPCDATA ends at ${spc_off + spc_size:06X}, past the fixed blocks ($300000)")
    paged_units = sorted(paged_stems)
    paged_at = {}
    npg = 0
    for stem in paged_units:
        paged_at[stem] = npg
        npg += 1
    if npg > PAGED_BANKS:
        errors.append(f"{npg} paged units of 32 KB, more than the {PAGED_BANKS} the label scheme reaches")
    paged_labels = {}
    for stem in paged_units:
        utext = open(os.path.join(src, "engine", stem + ".s")).read()
        for inc in re.findall(r'\.include\s+"([^"]+)"', utext):                  # a stub that includes the tool's product (vlist_tNNN.s -> tNNN.inc): its labels count too
            for d in ENG_DIRS:
                q = os.path.join(outd, "engine", d, inc)
                if os.path.exists(q):
                    utext += open(q).read()
            q = os.path.join(top, inc)                                          # a repo-relative include (the native_* stubs: build/snes/native/rooms/LsT000.inc)
            if os.path.isfile(q):
                utext += open(q).read()
        paged_labels[stem] = set(re.findall(r"\.(?:global|export)\s+(\w+)", utext))
    # THE RULE: nothing the SA-1 runs refers to a paged unit's labels (only data tables, which store the address, may)
    for stem, k in kind.items():
        if k == "data" or not paged_labels:
            continue
    for stem, _ in files:
        p = os.path.join(gamegen.SRC_OUT, stem + ".s")
        if not os.path.exists(p):
            p = os.path.join(work, "src_eng", stem + ".s")
        if kind.get(stem) == "code" or stem in game and kind.get(stem) is None:
            t = open(p).read() if os.path.exists(p) else ""
            for unit, labs in paged_labels.items():
                for lab in labs:
                    if re.search(r"(?<![\w@])" + re.escape(lab) + r"(?!\w)", t):
                        errors.append(f"SA-1 code {stem}.s refers to the paged label {lab} ({unit})")
    # ---- the configuration ----
    cfg = os.path.join(work, "rondo_game.cfg")
    msu_file = os.path.join(outd, "rondo_msu_banks.bin")
    paged_start = FIXED_BANKS * BANK_SIZE                 # file offset $300000
    with open(cfg, "w") as f:
        f.write("# Made by tools/snes/logic/gamebuild.py. Do not edit. Fixed ROM bank k is file offset k*$8000 (blocks 0-2); SPCDATA after them at $C0:0000 + its offset; paged units from\n"
                "# file offset $300000 with labels $C0:0000 + (offset - $300000) (kernel_scpu_nmi.s pages window F for them); MSU units in virtual 64 KB banks.\nMEMORY {\n")
        for k in range(nfixed + pad_bank):
            b = BANK_ORDER[k]
            f.write(f"    B{k:03X}: start = ${b:02X}8000, size = $8000, file = %O, fill = yes, fillval = $FF;\n")
        end = (nfixed + pad_bank) * BANK_SIZE
        if spc_size:
            f.write(f"    SPC: start = ${0xC00000 + spc_off:06X}, size = ${spc_size:X}, file = %O, fill = yes, fillval = $FF;\n")
            end += spc_size
        if paged_units or viol:
            f.write(f"    PAD: start = $000000, size = ${max(paged_start - end, 0):X}, file = %O, fill = yes, fillval = $FF;\n")
        for stem in paged_units:
            j = paged_at[stem]
            f.write(f"    P{j:03X}: start = ${0xC00000 + j * BANK_SIZE:06X}, size = $8000, file = %O, fill = yes, fillval = $FF;\n")
        for k in viol:                                    # fixed-class groups past block 2: reported as errors; placed after the paged units so the link still works
            f.write(f"    V{k:03X}: start = ${BANK_ORDER[k % 128]:02X}8000, size = $8000, file = %O, fill = yes, fillval = $FF;\n")
        for k in sorted(msu_banks):
            f.write(f'    M{k:03X}: start = ${k:02X}0000, size = $10000, file = "{msu_file}", fill = yes, fillval = $FF;\n')
        f.write("}\nSEGMENTS {\n")
        for k, names in banks.items():
            for n in names:
                f.write(f"    {n}: load = {'B' if k < FIXED_BANKS else 'V'}{k:03X}, type = ro;\n")
        for stem in paged_units:
            for n in total(stem)[0]:
                f.write(f"    {n}: load = P{paged_at[stem]:03X}, type = ro;\n")
        for k, names in msu_banks.items():
            for n in names:
                f.write(f"    {n}: load = M{k:03X}, type = ro;\n")
        if spc_size:
            f.write("    SPCDATA: load = SPC, type = ro;\n")
        f.write("    HEADER:  load = B000, type = ro, start = $00FFB0;\n    VECTORS: load = B000, type = ro, start = $00FFE0;\n")
        f.write("}\n")
    image = os.path.join(outd, "rondo_game.bin")
    labels = os.path.join(work, "rondo_game.labels")
    mapf = os.path.join(work, "rondo_game.map")
    dbg = os.path.join(work, "rondo_game.dbg")
    if os.path.exists(msu_file):
        os.remove(msu_file)
    rc, msg = link(boot + list(game.values()) + ph_objs, cfg, ["-m", mapf, "-Ln", labels, "--dbgfile", dbg, "-o", image])
    if rc:
        sys.exit("build: ld65:\n" + msg[:4000])
    rom = bytearray(open(image, "rb").read())
    kb = len(rom) // 1024
    rom[B.HEADER + 0x17] = max(8, (kb - 1).bit_length())       # ROM size byte: 1024 << n bytes
    open(image, "wb").write(rom)
    rom, c = B.finish(image, os.path.join(outd, ROM_NAME + ".sfc"))

    # ---- the symbols: rondo.sym, and the MSU-1's data file ----
    segs = {}
    syms = []
    for ln in open(dbg):
        if ln.startswith("seg\t"):
            kv = dict(x.split("=", 1) for x in ln.rstrip("\n").split("\t", 1)[1].split(",") if "=" in x)
            segs[kv["id"]] = kv["name"].strip('"')
        elif ln.startswith("sym\t"):
            kv = dict(x.split("=", 1) for x in ln.rstrip("\n").split("\t", 1)[1].split(",") if "=" in x)
            n = kv.get("name", "").strip('"')
            sg = segs.get(kv.get("seg", ""), "")
            if kv.get("type") == "lab" and "val" in kv and (sg == "CODE" or sg.startswith(("C_", "PH_"))) \
                    and not n.startswith(("@", "NEAR_")) and not n.endswith("__L") and ":" not in n:
                syms.append((int(kv["val"], 16), n))
    syms = sorted(set(syms))
    with open(os.path.join(outd, ROM_NAME + ".sym"), "w") as f:
        f.write("; address name, sorted: made by tools/snes/logic/gamebuild.py from the link of rondo.sfc (bank:address as the CPUs see it)\n")
        f.write("".join(f"{a >> 16:02X}:{a & 0xFFFF:04X} {n}\n" for a, n in syms))
    names_blob = b"".join(n.encode() + b"\0" for _, n in syms)
    entries = bytearray()
    off = 0
    for a, n in syms:
        entries += struct.pack("<BBB", a & 0xFF, (a >> 8) & 0xFF, a >> 16) + struct.pack("<I", off)[:3]
        off += len(n) + 1
    names_off = 12 + len(entries)
    sym = b"RNDO" + struct.pack("<HH", len(syms), 0) + struct.pack("<I", names_off) + bytes(entries) + names_blob
    if len(sym) > MSU_SYM_CAP:
        sys.exit(f"build: the symbol section is {len(sym)} bytes, more than {MSU_SYM_CAP}")
    msu = bytearray(sym) + bytearray(MSU_BANKS_OFF - len(sym))
    if os.path.exists(msu_file):
        msu += bytearray(min(msu_banks) * 0x10000)         # the link's file holds its first area first (bank 1: bank 0 is never used): bank k is at MSU_BANKS_OFF + k * $10000
        msu += open(msu_file, "rb").read()
        os.remove(msu_file)
    if len(msu) < spc_msu_off:
        msu += bytearray(spc_msu_off - len(msu))
    msu += spc_msu                                         # the voices' sample sets (SpcMsuBase = spc_msu_off)
    open(os.path.join(outd, ROM_NAME + ".msu"), "wb").write(msu)
    if PROFILE:                                            # the MSU-1's tracks are found by the ROM's name
        for f in glob.glob(os.path.join(outd, "rondo-*.pcm")):
            ln = os.path.join(outd, ROM_NAME + f[len(os.path.join(outd, "rondo")):])
            if not os.path.lexists(ln):
                os.symlink(os.path.basename(f), ln)

    # ---- the lists ----
    hw = set(re.findall(r"^(\w+)", open(os.path.join(src, "engine", "HWROUTINES.txt")).read(), re.M))
    halves = set()
    for f in glob.glob(os.path.join(src, "game", "hw", "*.txt")):
        halves.update(re.findall(r"\b([A-Z]\w+)\b", open(f).read()))
    classes = collections.Counter()
    with open(os.path.join(outd, "unresolved.txt"), "w") as f:
        f.write("; Made by tools/snes/logic/gamebuild.py: every name no file defines. Each is a placeholder that stops on the halt screen with its number.\n"
                "; name  [class]  (first referenced by FILE.s)  halt number\n")
        for n in sorted(phs):
            cl = classify(n, hw, halves)
            classes[cl] += 1 if not n.endswith("__L") else 0
            f.write(f"{n}  [{cl}]  (first referenced by {phs[n]}.s)  #{ids[n]}\n")
    # ---- the placement table (rom_overflow.txt) ----
    engine_stems = {st for st, _, k in objs}

    def group(n):
        st = re.sub(r"^(D_|C_|PH_)", "", n)
        if n in ("CODE", "HALTNAMES", "SPCBASE"):
            return "kernel/sound (bank 0)"
        if n.startswith(("C_", "PH_")) and st not in engine_stems:
            return "game logic"
        return re.sub(r"_?[dDmMi]?\d+$", "", st).split("_")[0] + (" (" + st.split("_")[1] + ")" if st.startswith("bg_") else "")

    tot = {"fixed": collections.Counter(), "paged": collections.Counter(), "msu": collections.Counter()}
    for i, names in banks.items():
        for n in names:
            tot["fixed" if i < FIXED_BANKS else "fixed"][group(n)] += sz.get(n, 0)
    for stem in paged_units:
        for n in total(stem)[0]:
            tot["paged"][group(n)] += sz.get(n, 0)
    for k, names in msu_banks.items():
        for n in names:
            tot["msu"][group(n)] += sz.get(n, 0)
    if spc_size:
        tot["fixed"]["sound (SPC driver, core, tables)"] += spc_size
    tot["msu"]["sound (voice sample sets)"] += len(spc_msu)
    fixed_bytes = sum(tot["fixed"].values())
    if viol:
        errors.append(f"{len(viol)} fixed-class banks ({sum(used[i] for i in viol)} bytes of groups: "
                      + ", ".join(sorted({group(n) for i in viol for n in banks[i]})) + f") do not fit blocks 0-2 (capacity {FIXED_BANKS * BANK_SIZE} bytes, need about {fixed_bytes})")
    with open(os.path.join(outd, "rom_overflow.txt"), "w") as f:
        f.write("; THE FINAL PLACEMENT TABLE (tools/snes/logic/gamebuild.py). Classes: FIXED = ROM blocks 0-2 (3 MB: banks $00-$3F and $80-$9F, SA-1 and S-CPU, always mapped);\n"
                "; PAGED = ROM blocks 3-7, a DMA source only, the S-CPU's NMI pages window F for it (SA-1 never reads it); MSU = rondo.msu (read with the screen off).\n")
        capc = {"fixed": FIXED_BANKS * BANK_SIZE, "paged": PAGED_BANKS * BANK_SIZE, "msu": 0x1000000 - MSU_BANKS_OFF}
        capnote = {"fixed": "blocks 0-2", "paged": f"{PAGED_BANKS} units of 32 KB: the 4 MB the label scheme reaches", "msu": "rondo.msu from its first bank to the 24-bit limit"}
        for cl in ("fixed", "paged", "msu"):
            used_cl = sum(tot[cl].values()) if cl != "paged" else npg * BANK_SIZE
            f.write(f"\n[{cl.upper()}] {sum(tot[cl].values())} bytes of data; capacity {capc[cl]} ({capnote[cl]}); "
                    + (f"{npg} slots of 32 KB used, " if cl == "paged" else "") + f"FREE {capc[cl] - used_cl} bytes\n")
            for g, v in sorted(tot[cl].items()):
                f.write(f"  {g:44s} {v:10d}\n")
        gaps = sorted(((cap(i) - used[i]), i) for i in range(min(nfixed, FIXED_BANKS)) if cap(i) - used[i] > 0)
        f.write("\nFIXED banks used: %d of %d (SPCDATA at $%06X, %d bytes); unused space inside the used banks: %d bytes in %d banks (largest %s); paged units: %d; MSU virtual banks: %d; SpcMsuBase = $%06X (%d bytes)\n"
                % (nfixed, FIXED_BANKS, spc_off, spc_size, sum(g for g, _ in gaps), len(gaps), gaps[-1][0] if gaps else 0, npg, nmsu, spc_msu_off, len(spc_msu)))
        f.write("\nERRORS (the build fails):\n" + ("".join("  " + e + "\n" for e in errors) if errors else "  none\n"))
        if viol:
            f.write("\nFixed-class groups past block 2 (file offsets after the paged units; their labels alias banks $00-$3F/$80-$BF):\n")
            for i in viol:
                f.write(f"  bank index {i}: {' '.join(banks[i])}\n")
    print(f"build: FREE fixed {FIXED_BANKS * BANK_SIZE - sum(tot['fixed'].values())} of {FIXED_BANKS * BANK_SIZE}, paged {PAGED_BANKS * BANK_SIZE - npg * BANK_SIZE} of {PAGED_BANKS * BANK_SIZE}, "
          f"msu {0x1000000 - MSU_BANKS_OFF - sum(tot['msu'].values())} of {0x1000000 - MSU_BANKS_OFF}")
    print(f"build: rondo.sfc {len(rom)} bytes (fixed {sum(tot['fixed'].values())}, paged {sum(tot['paged'].values())}), rondo.msu {len(msu)} bytes (MSU class {sum(tot['msu'].values())}), checksum {c:04X}")
    print(f"build: {len(game)} files; {len(phs)} names go to the halt screen ({sum(classes.values())} base names): {dict(classes)}; list: build/snes/unresolved.txt; symbols: build/snes/rondo.sym ({len(syms)}); table: build/snes/rom_overflow.txt")
    if errors and os.environ.get("RONDO_PLACE") != "allow":
        sys.exit("build: PLACEMENT ERRORS (the files above were written; RONDO_PLACE=allow lets the build pass):\n  " + "\n  ".join(errors))
