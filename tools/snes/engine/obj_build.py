#!/usr/bin/env python3
"""obj_build.py -- the sprite subsystem's build-time data for the whole game (snes/engine/obj_*.s).

    python3 tools/snes/engine/obj_build.py [--horses FILE] [--report]

Reads the disc (tools/snes/assets/disc.py replays every load; sprites.py reads the frame tables the game's own
EmitObjectSprites reads; video.py runs the VRAM lists), converts, and writes

  build/snes/engine/obj/data_NN.bin   the ROM heap (32,000 bytes a file at most; no item straddles two files): SNES cells, sets'
                                      frame records, per-profile tables
  snes/engine/obj_data_NN.s           one tiny file per heap file: a label ObjData_NN and an `.incbin` of it (the build assembles
                                      from the repository root; the engine's files are the only place a bank is given)
  snes/engine/obj_prof.s              the tables the run time reads: the profile headers, the profile of each stage and scene,
                                      the global cell tables, the object lists and the sprite pass's constants

The data, by what the run time asks of it (see snes/engine/obj_NOTES.txt for the formats and the sizes):

  PROFILE   what one load of the game leaves the sprite pass to work with: the sprite sets the frame tables name (EmitObjectSprites'
            SpriteSetTable, read from the memory the disc's loads make), the pattern memory (which cell holds what), and the lists
            that rewrite it. One profile for each stage and character (the stage's load: scenes 5, the character's, the stage's
            two), one for each scene on its own (the boot, then the scene), and the mid-play load of stage $0C's scene $5E.
  SET       a sprite set's frames as the part lists EmitObjectSprites walks, each part resolved: its offsets facing right and left
            (the mirrored one precomputed, as the original computes it per part), its flags, attribute and first PATTERN CELL.
  CELL      a 16 x 16 pattern cell (64 PC Engine words, VRAM word cell * 64) converted to SNES 4bpp: the top two tiles (64 bytes)
            then the bottom two (64 bytes); with the mask of colour indices its pixels use (docs/rondo/SNES_PLAN.md section 10:
            the pixels are kept as they are, the 8 OBJ palettes are assigned at run time).
  DIRECTORY pattern cell number -> the profile's local cell id (0 = blank). Set at a load from the profile's initial pairs and
            by each VRAM list (ObjLoadList) from the list's pairs. Local ids are 1..2047; ids 1..NPIN are the PINNED cells
            (resident in VRAM tables the load fills with the display off; Stage 0's horses, plan section 12.3).
"""
import argparse
import hashlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
ASSETS = os.path.join(TOP, "tools", "snes", "assets")
sys.path.insert(0, ASSETS)
import disc  # noqa: E402
import sprites  # noqa: E402
import video  # noqa: E402
import background  # noqa: E402
import obj2_data  # noqa: E402
sys.path.insert(0, HERE)

OUT = os.path.join(TOP, "build", "snes", "engine", "obj")
ENGINE = os.path.join(TOP, "snes", "engine")
HEAP_FILE = 32000               # bytes of one heap file (a wrapper file must fit one 32 KB bank with its code-free segment)
HEIGHT = (16, 32, 64, 64)
HUD_CELLS_BG2 = set(range(0x180, 0x1A0)) - set(range(0x182, 0x188))     # the HUD's cells (hud.py): with MODE3 0, BG2 draws them, not sprites


def engine_mode3():
    """MODE3 as snes/engine/engine.inc sets it (`MODE3 = n` under `.ifndef MODE3`): with MODE3 1 the HUD is the original's sprites (MODE3_NOTES.txt 5.5)."""
    m = re.search(r"^MODE3\s*=\s*(\d+)", open(os.path.join(TOP, "snes", "engine", "engine.inc")).read(), re.M)
    if not m:
        raise SystemExit("obj_build: engine.inc sets no MODE3")
    return int(m.group(1))


# the cells a stage profile leaves out: the HUD's when BG2 draws it (MODE3 0); none with MODE3 1, where the HUD objects (slots 85-87) are sprites and their
# cells $180-$19F must be in the stage's directory (format_sprites.md 7.3: without them the HUD's art is blank and only what the effects draw shows)
HUD_CELLS = set() if engine_mode3() else HUD_CELLS_BG2
MAX_IDS = 2047
STAGE0_HORSES = os.path.join(TOP, "build", "snes", "objplan", "film_00", "horses.bin")


class Heap:
    """ROM heap: put() returns the assembler expression of the item's far address."""

    def __init__(self):
        self.files = [bytearray()]
        self.by_content = {}

    def put(self, data, align=1, share=True):
        data = bytes(data)
        if len(data) > HEAP_FILE:
            raise ValueError("a heap item larger than a file")
        if share and data in self.by_content:
            return self.by_content[data]
        f = self.files[-1]
        pad = (-len(f)) % align
        if len(f) + pad + len(data) > HEAP_FILE:
            self.files.append(bytearray())
            f, pad = self.files[-1], 0
        f += b"\0" * pad
        ref = (len(self.files) - 1, len(f))
        f += data
        if share:
            self.by_content[data] = ref
        return ref

    @staticmethod
    def expr(ref):
        return f"ObjData_{ref[0]:02d} + {ref[1]}"


class CellHeap(Heap):
    """The PAGED heap: sprite cells only (128 bytes each), nothing the SA-1 reads; units obj_cell_NN.s with the label ObjCell_NN. The build puts them in ROM blocks 3-7,
    where the S-CPU's NMI pages them in for the DMA (snes/engine/ENGINE.md section 6)."""

    @staticmethod
    def expr(ref):
        return f"ObjCell_{ref[0]:02d} + {ref[1]}"


def dynamic_pattern_cells():
    """Pattern cell numbers whose ROM bytes the SA-1 reads (obj2's dynamic cells bind by copying them): every address of obj2_tabs.s's tables (the Erode/Dissolve/Mask routines'
    patterns), the scene text and letters cells ($1B8-$1EF), the banner's ($30-$3F) and the tally board's ($5000, $5400, $5D80 words). Their cells stay in the fixed heap."""
    out = set(range(0x1B8, 0x1F0)) | set(range(0x30, 0x40)) | set(range(0x140, 0x14E)) | set(range(0x150, 0x15C)) | set(range(0x176, 0x180))
    path = os.path.join(ENGINE, "obj2_tabs.s")
    if os.path.exists(path):
        for ln in open(path):
            m = re.match(r"\s*\.word\s+(\$[0-9A-Fa-f]{4}(?:\s*,\s*\$[0-9A-Fa-f]{4})*)\s*$", ln)
            if m:
                out |= {int(x.strip()[1:], 16) >> 6 for x in m.group(1).split(",")}
    return out


def cell_blob(words):
    """A 64-word PC Engine cell -> (128 bytes: top two tiles then bottom two, mask of colour indices 1-15 drawn)."""
    pixels = [[sum(((words[k * 16 + r] >> (15 - x)) & 1) << k for k in range(4)) for x in range(16)] for r in range(16)]
    mask = 0
    for row in pixels:
        for v in row:
            mask |= 1 << v
    mask &= 0xFFFE
    out = b""
    for dy in (0, 8):
        for dx in (0, 8):
            out += background.snes_tile([row[dx:dx + 8] for row in pixels[dy:dy + 8]])
    return out, mask


def part_cells(flags, p):
    """The pattern cells a part names: (columns, rows, first cell after the pattern number's alignment rules)."""
    w = 32 if flags & 1 else 16
    h = HEIGHT[(flags >> 4) & 3]
    if w == 32:
        p &= ~1
    if h == 32:
        p &= ~2
    if h == 64:
        p &= ~6
    return w // 16, h // 16, p


def set_cells(frames):
    out = set()
    for parts in frames:
        for flags, dy, dx, pat, pattr in parts:
            p = ((pat | ((pattr & 0x70) >> 4) << 8) >> 1) & 0x1FF
            cols, rows, p = part_cells(flags, p)
            for cy in range(rows):
                for cx in range(cols):
                    out.add((p + cx + 2 * cy) & 0x1FF)
    return out


def set_data(frames, mirror):
    """SetData: word nframes (frames 1-n), word offset per frame 0-n (0 for frame 0), then each frame: count, 7-byte parts
    (flags, dy, dx facing right, dx facing left, attribute, cell low, cell high)."""
    n = len(frames) - 1
    body = bytearray()
    offs = [0]
    base = 2 + 2 * (n + 1)
    for parts in frames[1:]:
        offs.append(base + len(body))
        body.append(len(parts))
        for flags, dy, dx, pat, pattr in parts:
            wide = flags & 1
            p = ((pat | ((pattr & 0x70) >> 4) << 8) >> 1) & 0x1FF
            _, _, p = part_cells(flags, p)
            body += bytes((flags, dy, dx, (mirror[wide] - dx) & 0xFF, pattr, p & 0xFF, p >> 8))
    head = n.to_bytes(2, "little") + b"".join(o.to_bytes(2, "little") for o in offs)
    return bytes(head + body)


class Profile:
    def __init__(self, key):
        self.key = key
        self.sets = {}          # set number -> (file, offset) of its SetData
        self.init = []          # (pattern cell, gid)
        self.lists = {}         # list number -> [(pattern cell, gid)]
        self.hud_cut = False


class _Base:
    def __init__(self, vram):
        self.vram = vram


def world_image(wn):
    """A story world (tools/snes/native/story.py: worlds 1-8, the opening's scenes 7/8/9 and the story scenes): the memory after the boot and all the world's scenes,
    the video memory as they leave it, and the world's script trace (story.trace_world: every list the scripts start, run in their order on the state before it)."""
    sys.path.insert(0, os.path.join(TOP, "tools", "snes", "native"))
    import story
    w = story.World(wn)
    story.trace_world(w)
    return w.m, _Base(w.base), w


def image(kind, a, b=0):
    m = disc.Memory()
    v = video.Video(m, 0)
    m.start()
    if kind == "stage":
        m.stage(a, b, secret=False)
    elif kind == "secret":
        m.stage(a & 0x7F, b, secret=True)
    elif kind == "scene":
        m.scene(a)
    elif kind == "stage+scene":
        m.stage(a, 0)
        m.scene(b)
    return m, v


def build(horses_path, report):
    heap = Heap()
    gcells = {}                 # blob -> gid
    gtable = []                 # gid-1 -> (ref, mask)
    consts = None
    objlists = None
    sets_seen = {}              # SetData bytes -> ref
    profiles = []
    by_sig = {}
    stage_prof = {}             # (stage byte, character) -> profile index
    scene_prof = {}             # scene -> profile index
    oldcard_prof = {}           # old card screen -> profile index
    notes = []

    # Every cell is PAGED, the dynamic ones too: obj2_dyn.s Obj2DynBind has the S-CPU copy the 128 bytes of a cell it binds to a dynamic cell (kernel_scpu_main.s SCpuIrq); the SA-1 reads no cell.

    def gid_of(words, p=-1):
        blob, mask = cell_blob(words)
        if not mask:
            return 0, blob
        if blob not in gcells:
            gcells[blob] = len(gtable) + 1
            gtable.append((blob, mask))
        return gcells[blob], blob

    def make_profile(kind, a, b=0, label=""):
        nonlocal consts, objlists
        if kind == "oldcard":
            return old_card_profile(a)
        trace = None
        if kind == "world":
            m, v, trace = world_image(a)
        else:
            m, v = image(kind, a, b)
        fr = sprites.Frames(m)
        mirror = (fr.byte(sprites.MIRROR_WIDTH), fr.byte(sprites.MIRROR_WIDTH + 1))
        xmin = (fr.byte(sprites.X_MIN), fr.byte(sprites.X_MIN + 1))
        lists = [[fr.byte(fr.word(sprites.LIST_TABLE + 2 * s) + i) for i in range(88)] for s in range(5)]
        if consts is None:
            consts, objlists = (mirror, xmin), lists
        elif consts != (mirror, xmin) or objlists != lists:
            raise SystemExit(f"obj_build: {label}: the sprite overlay's constants or object lists differ from the first image's")
        try:
            sset = fr.sets()
        except ValueError as e:
            notes.append(f"{label}: no sprite sets ({e})")
            sset = {}
        stage_play = kind in ("stage", "secret", "stage+scene")
        named = set()
        for k, frames in sset.items():
            named |= set_cells(frames)
        if stage_play:
            named -= HUD_CELLS
        # the VRAM-to-VRAM copy lists of the list channels (kind 3) that move whole cells onto cells a sprite frame names: the source cells are named too
        # (their contents are what the directory copies at run time: ObjCopyVram)
        for src, dst, n in obj2_data.copy_cells(m):
            if any(((dst + i) & 0x1FF) in named for i in range(n)):
                named |= {(src + i) & 0x1FF for i in range(n)}
        refs = {}
        for k, frames in sset.items():
            data = set_data(frames, mirror)
            if data not in sets_seen:
                sets_seen[data] = heap.put(data, align=1, share=False)
            refs[k] = sets_seen[data]
        psets = {}
        for k, frames in sset.items():
            for c in set_cells(frames):
                psets[c] = psets.get(c, 0) | (1 << k)
        starts = None
        if stage_play:
            try:
                import sections
                S = sections.Sections(m)
                starts = {S.start_list(n) for n in S.maps()}
            except Exception as e:
                notes.append(f"{label}: section start lists not read ({e})")
        vram = v.vram
        init, ids = [], {}
        for p in sorted(named):
            words = [vram[p * 64 + i] or 0 for i in range(64)]
            g, _ = gid_of(words, p)
            if g:
                init.append((p, g))
        listed = {}
        if stage_play:
            try:
                tabs = video.tables(m, 0)
            except Exception as e:                      # a list the model cannot read: no lists for this profile
                notes.append(f"{label}: lists not read ({e})")
                tabs = {}
            for n, lv in sorted(tabs.items()):
                pairs = []
                for p in sorted(named):
                    if not any(lv.vram[p * 64 + i] is not None for i in range(64)):
                        continue
                    words = [lv.vram[p * 64 + i] if lv.vram[p * 64 + i] is not None else (vram[p * 64 + i] or 0) for i in range(64)]
                    g, _ = gid_of(words, p)
                    pairs.append((p, g))
                if pairs:
                    listed[n] = pairs
        elif kind == "scene" and a in (4, 6):
            # the front end's own lists (scenes 04/06 only: the other scenes are story worlds with their own profiles, or load no picture list; the boot's scenes 04/06 are the memory the opening of mode 2 runs on, the original's RAM dumped during it equals
            # them in all 32 banks; the opening's lists 04 (Dracula's face), 06, 08, 0D, 19 and the title's write the sprite cells its frames draw): each list's
            # written cells a frame names, less those whose tiles the list's own map names (that picture's background), with the contents the list writes over
            # the scene's memory (VramListFromIndex of the overlay's table, StartListChannel0Kind2's one run)
            try:
                tabs = video.tables(m, 0)
            except Exception as e:
                notes.append(f"{label}: lists not read ({e})")
                tabs = {}
            for n, lv in sorted(tabs.items()):
                own = {(lv.vram[a] or 0) & 0xFFF for a in range(0x1000) if lv.vram[a] is not None}
                pairs = []
                for p in sorted(named):
                    if not any(lv.vram[p * 64 + i] is not None for i in range(64)):
                        continue
                    if any(((p << 2) + k) in own for k in range(4)):
                        continue
                    words = [lv.vram[p * 64 + i] if lv.vram[p * 64 + i] is not None else (vram[p * 64 + i] or 0) for i in range(64)]
                    g, _ = gid_of(words, p)
                    pairs.append((p, g))
                if pairs:
                    listed[n] = pairs
        if trace is not None:
            # the scene's list-written sprite cells (ISSUES.md item 7): every list the world's scripts start, its cells that a frame names, with the contents the list
            # leaves at its first draw in the script's order (story.py's trace); ObjLoadList(n) puts them in the directory when story.s draws the list
            for n, probe in sorted(trace.probe.items()):
                ev = next((e for e in trace.events if e[3] == n), None)
                if ev is None:
                    continue
                # on the PC Engine one VRAM cell is a background tile in one picture of the world and a sprite cell in another, so the test is against the map
                # on screen when this list draws (the trace event's cells, ev[4]: the screen's map words then), not the map cells of the whole world (the
                # earlier rule dropped the coffin close-up's face, list 00: 108 of 110 cells)
                written = {x >> 6 for _, x, _ in probe.log if 0x1000 <= x < 0x8000}
                screen_tiles = {wd & 0xFFF for wd in ev[4].values()}
                written = {c for c in written if not any(((c << 2) + k) in screen_tiles for k in range(4))}
                st = ev[5]
                pairs = []
                for p in sorted(named & written):
                    g, _ = gid_of([st[p * 64 + i] or 0 for i in range(64)], p)
                    pairs.append((p, g))
                if pairs:
                    listed[n] = pairs
        prof = Profile((kind, a, b))
        prof.sets, prof.init, prof.lists, prof.named = refs, init, listed, named
        prof.frames, prof.stage_play = sset, stage_play
        prof.psets, prof.starts = psets, starts
        return prof

    old_cache = {}

    def old_card_profile(n):
        """The old System Card mini-game's own sprite tables (its program's frame table at $4C9D), with the VRAM image its tiles load makes (title: n = 0, player screen: n = 1)."""
        if not old_cache:
            old_cache["d"] = obj2_data.old_card()
        prog, images, frames, mirror_, xmin_ = old_cache["d"]
        if (mirror_, xmin_) != (consts[0], consts[1]) if consts else False:
            notes.append(f"old card: its constants {mirror_} {xmin_} differ from the game's {consts}")
        data = set_data(frames, mirror_)
        if data not in sets_seen:
            sets_seen[data] = heap.put(data, align=1, share=False)
        named = set_cells(frames)
        vram = images[n]
        init = []
        for p in sorted(named):
            words = [vram[p * 64 + i] if p * 64 + i < len(vram) else 0 for i in range(64)]
            g, _ = gid_of(words, p)
            if g:
                init.append((p, g))
        prof = Profile(("oldcard", n, 0))
        prof.sets, prof.init, prof.lists, prof.named = {0: sets_seen[data]}, init, {}, named
        prof.frames, prof.stage_play = {0: frames}, False
        prof.psets = {c: 1 for c in named}
        prof.starts = None
        return prof

    # ---- every profile --------------------------------------------------------------------------------------------------
    todo = []
    first = disc.Memory()
    for s in range(0x11):
        if first.kernel(0x74B1 + s, 1)[0] or s == 0:
            for c in (0, 1):
                todo.append(("stage", s, c, f"stage {s:02X} character {c}", (s, c)))
    for s in range(15):
        if first.kernel(0x74C2 + s, 1)[0] or s == 0:
            for c in (0, 1):
                todo.append(("secret", 0x80 | s, c, f"stage {0x80 | s:02X} character {c}", (0x80 | s, c)))
    for n in range(95):
        todo.append(("scene", n, 0, f"scene {n:02X}", ("scene", n)))
    todo.append(("stage+scene", 0x0C, 0x5E, "stage 0C then scene 5E", ("after", 0x0C)))
    for wn in range(1, 9):              # the story worlds: each of their scenes selects the world's profile (it holds the lists the scripts run)
        todo.append(("world", wn, 0, f"story world {wn}", ("world", wn)))
    for n in range(2):
        todo.append(("oldcard", n, 0, f"old card screen {n}", ("oldcard", n)))

    for kind, a, b, label, key in todo:
        try:
            prof = make_profile(kind, a, b, label)
        except (ValueError, KeyError, IndexError) as e:
            notes.append(f"{label}: not made ({e})")
            continue
        sig = (tuple(sorted(prof.sets.items())), tuple(prof.init), tuple(sorted((n, tuple(l)) for n, l in prof.lists.items())))
        if sig not in by_sig:
            by_sig[sig] = len(profiles)
            profiles.append(prof)
        idx = by_sig[sig]
        if kind in ("stage", "secret"):
            stage_prof[key] = idx
        elif kind == "scene":
            scene_prof[a] = idx
        elif kind == "oldcard":
            oldcard_prof[a] = idx
        elif kind == "world":
            import story
            for sc in story.WORLDS[a]["scenes"]:
                scene_prof[sc] = idx
        else:
            scene_prof[0x100 | 0x0C] = idx      # the mid-play scene $5E of stage $0C: obj_ looks it up as scene $5E after stage $0C
        if report:
            print(f"{label}: profile {idx}, {len(prof.sets)} sets, {len(prof.named)} named cells, {len(prof.init)} initial, "
                  f"{len(prof.lists)} lists", flush=True)

    # ---- local ids and pinned cells -------------------------------------------------------------------------------------
    pinned = {}                 # profile index -> dict(gid -> (mask, slots))
    pin_images = {}
    if horses_path and os.path.exists(horses_path):
        raw = open(horses_path, "rb").read()
        blob_to_gid = gcells
        tables = []
        for t in range(3):
            tab = raw[t * 8192:(t + 1) * 8192]
            tables.append(tab)
        found = {}
        for t, tab in enumerate(tables):
            for k in range(64):
                tile = (k // 8) * 32 + (k % 8) * 2
                top = tab[tile * 32:tile * 32 + 64]
                bot = tab[(tile + 16) * 32:(tile + 16) * 32 + 64]
                blob = top + bot
                g = blob_to_gid.get(blob)
                if g:
                    found.setdefault(g, [None, None, None])[t] = k
        for idx, prof in enumerate(profiles):
            if prof.key[0] == "stage" and prof.key[1] == 0:
                horse_gids = {g for p, g in prof.init if 0x80 <= p < 0x100}
                keep = {g: sl for g, sl in found.items() if g in horse_gids}
                if keep:
                    pinned[idx] = keep
                    pin_images[idx] = tables
    else:
        notes.append("Stage 0's horses: no horses.bin; the profile has no pinned cells (every cell streams)")

    # ---- emit -----------------------------------------------------------------------------------------------------------
    pin_data = {}
    prof_ids = []               # per profile: gid list by local id (index = id - 1)
    for idx, prof in enumerate(profiles):
        pins = pinned.get(idx, {})
        order = sorted(pins)                       # pinned gids first: ids 1..NPIN
        used = list(order)
        for p, g in prof.init:
            if g not in used:
                used.append(g)
        for n in sorted(prof.lists):
            for p, g in prof.lists[n]:
                if g and g not in used:
                    used.append(g)
        if len(used) > MAX_IDS:
            raise SystemExit(f"obj_build: profile {idx} {prof.key} needs {len(used)} cell ids, more than {MAX_IDS}")
        prof.used = used
        prof.local = {g: i + 1 for i, g in enumerate(used)}
        prof.npin = len(order)
        prof_ids.append(used)

    head = ["; The sprite subsystem's tables (made by tools/snes/engine/obj_build.py; not edited by hand).", ".p816", '.segment "CODE"', ".a8", ".i8", ""]
    out_files = {}              # file name -> lines

    # the global cell table: 5 bytes by global id (far address of the cell's 128 bytes, colour mask), in chunks of 4,096 (one file each)
    cheap = CellHeap()
    grefs = []
    for gid, (blob, mask) in enumerate(gtable, 1):
        grefs.append((cheap.put(blob, share=False), mask, False))
    CHUNK = 4096
    nchunks = (len(gtable) + 1 + CHUNK - 1) // CHUNK
    for c in range(nchunks):
        ls = list(head)
        ls.append(f"ObjGCells{c}:")
        for gid in range(c * CHUNK, (c + 1) * CHUNK):
            if gid == 0:
                ls.append("    .faraddr 0")
                ls.append("    .word 0")
            elif gid <= len(gtable):
                ref, mask, fixed = grefs[gid - 1]
                ls.append(f"    .faraddr {(Heap if fixed else CellHeap).expr(ref)}")
                ls.append(f"    .word ${mask:04X}")
        ls.append(f".global ObjGCells{c}")
        out_files[f"obj_gc_{c}.s"] = ls

    main = list(head)
    a = main.append
    a("ObjGChunks:                                       ; far address of each 4,096-cell chunk of the global cell table, 4 bytes each")
    for c in range(nchunks):
        a(f"    .faraddr ObjGCells{c}")
        a("    .byte 0")
    a(".global ObjGChunks")
    a("")
    a("ObjConsts:")
    a(f"    .byte {consts[0][0]}, {consts[0][1]}      ; MIRROR_WIDTH 16 and 32 wide")
    a(f"    .byte {consts[1][0]}, {consts[1][1]}      ; X_MIN 16 and 32 wide")
    a(".global ObjConsts")
    a("ObjLists:                                       ; the object lists by zRasterStage (88 slots each)")
    for s_ in range(5):
        a("    .byte " + ", ".join(str(x) for x in objlists[s_]))
    a(".global ObjLists")
    a("")
    a("; profile by stage byte (zStage; bit 7 = second route) and character: slot (stage & $1F) | (stage >> 2 & $20), * 2 + character")
    a("; (main stages $00-$10 in slots 0-$1F, second routes $80-$8E in $20-$3F: the old (stage & $0F) | (stage >> 3 & $10) put stage $10 on stage $00)")
    a("ObjStageProfile:                                  ; 64 stage slots x 2 characters, $FF = none")
    table = [0xFF] * 128
    for (s_, c), idx in stage_prof.items():
        slot = (s_ & 0x1F) | ((s_ >> 2) & 0x20)
        assert table[slot * 2 + c] == 0xFF, f"obj_build: two stages in profile slot {slot}"
        table[slot * 2 + c] = idx
    for r in range(0, 128, 16):
        a("    .byte " + ", ".join(str(x) for x in table[r:r + 16]))
    a(".global ObjStageProfile")
    a("ObjSceneProfile:                                  ; by scene number 0-94, $FF = none; then scene $5E after stage $0C")
    st = [0xFF] * 96
    for n, idx in scene_prof.items():
        if n < 95:
            st[n] = idx
    st[95] = scene_prof.get(0x10C, 0xFF)
    for r in range(0, 96, 16):
        a("    .byte " + ", ".join(str(x) for x in st[r:r + 16]))
    a(".global ObjSceneProfile")
    a("ObjOldCardProfile:                                ; the old System Card's title screen and player screen, $FF = none")
    a("    .byte " + ", ".join(str(oldcard_prof.get(n, 0xFF)) for n in range(2)))
    a(".global ObjOldCardProfile")
    a(f"ObjProfileCount = {len(profiles)}")
    a(".global ObjProfileCount")
    a("ObjProfiles:")
    for idx in range(len(profiles)):
        a(f"    .faraddr ObjProfile_{idx}")
    a(".global ObjProfiles")
    out_files["obj_prof.s"] = main

    # the profile blocks, packed into files of at most 30,000 bytes
    blocks = []
    method = {}
    for idx, prof in enumerate(profiles):
        npin = prof.npin
        n_tables = 4 if (idx in pinned) else 2
        ring = 64 if (idx in pinned) else 128
        lg = b"".join(g.to_bytes(2, "little") for g in prof.used)
        lg_ref = heap.put(lg + b"\0\0", align=2)
        init = b"".join(p.to_bytes(2, "little") + prof.local[g].to_bytes(2, "little") for p, g in prof.init) + b"\xFF\xFF"
        init_ref = heap.put(init)
        maxl = max(prof.lists) + 1 if prof.lists else 0
        list_refs = []
        for n in range(maxl):
            if n in prof.lists:
                d = b"".join(p.to_bytes(2, "little") + (prof.local[g].to_bytes(2, "little") if g else b"\0\0") for p, g in prof.lists[n]) + b"\xFF\xFF"
                list_refs.append(heap.put(d))
            else:
                list_refs.append(None)
        pin_ref = None
        recs = []
        if npin:
            tables = pin_images[idx]
            pin_info = b""
            for g in sorted(pinned[idx]):
                sl = pinned[idx][g]
                mask = sum(1 << t for t in range(3) if sl[t] is not None)
                pin_info += bytes((mask,) + tuple(0xFF if x is None else x for x in sl))
            pin_ref = heap.put(pin_info)
            for t in range(3):
                recs.append((0x5000 + 0x1000 * t, cheap.put(tables[t], share=False)))      # the pinned tables are DMA sources only: PAGED
        ls = [f"ObjProfile_{idx}:                                  ; {prof.key}"]
        for k in range(9):
            ls.append(f"    .faraddr {Heap.expr(prof.sets[k])}" if k in prof.sets else "    .faraddr 0")
        ls.append(f"    .faraddr {Heap.expr(lg_ref)}                ; PH_CELLS: local id - 1 -> global id (words)")
        ls.append(f"    .faraddr {Heap.expr(init_ref)}                ; PH_INIT: pattern cell, local id; $FFFF")
        ls.append(f"    .faraddr ObjLists_{idx}" if maxl else "    .faraddr 0")
        ls.append(f"    .byte {maxl}                               ; PH_NLISTS")
        ls.append(f"    .byte {npin}                               ; PH_NPIN")
        ls.append(f"    .byte {n_tables}                               ; PH_TABLES")
        ls.append(f"    .byte {ring}                              ; PH_RING")
        ls.append(f"    .faraddr {Heap.expr(pin_ref)}                ; PH_PININFO: mask (bit t = table t+1), slots in tables 1-3" if npin else "    .faraddr 0")
        ls.append(f"    .faraddr ObjPinLoad_{idx}" if npin else "    .faraddr 0")
        ls.append(f"    .word {len(prof.used)}                         ; PH_NIDS")
        pblob = b"".join((prof.psets.get(c, 0) & 0xFFFF).to_bytes(2, "little") for c in range(512))
        ls.append(f"    .faraddr {Heap.expr(heap.put(pblob, align=2))}                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)")
        res = 1 if (len(prof.used) <= ring and not npin and prof.used and prof.key[0] in ("scene", "oldcard", "stage+scene")) else 0
        method[idx] = "R" if res else ("P" if npin else "S")
        ls.append(f"    .byte {res}                               ; PH_RES: every cell resident (method R)")
        ls.append(f".global ObjProfile_{idx}")
        size = 52
        if maxl:
            ls.append(f"ObjLists_{idx}:")
            for r in list_refs:
                ls.append(f"    .faraddr {Heap.expr(r) if r else '0'}")
            size += 3 * maxl
        if npin:
            ls.append(f"ObjPinLoad_{idx}:                                  ; count, then (VRAM word address, far address, bytes)")
            ls.append(f"    .byte {len(recs)}")
            for vaddr, ref in recs:
                ls.append(f"    .word ${vaddr:04X}")
                ls.append(f"    .faraddr {CellHeap.expr(ref)}")
                ls.append("    .word 8192")
            size += 1 + 7 * len(recs)
        blocks.append((size, ls))
    n, cur, cursz = 0, list(head), 0
    for size, ls in blocks:
        if cursz + size > 30000:
            out_files[f"obj_prof_{n:02d}.s"] = cur
            n, cur, cursz = n + 1, list(head), 0
        cur += ls + [""]
        cursz += size
    out_files[f"obj_prof_{n:02d}.s"] = cur

    os.makedirs(OUT, exist_ok=True)
    for i, f in enumerate(heap.files):
        open(os.path.join(OUT, f"data_{i:02d}.bin"), "wb").write(f)
        open(os.path.join(ENGINE, f"obj_data_{i:02d}.s"), "w").write(
            f"; Heap file {i} of the sprite subsystem's data (made by tools/snes/engine/obj_build.py).\n"
            f".p816\n.segment \"CODE\"\n.global ObjData_{i:02d}\nObjData_{i:02d}:\n"
            f'    .incbin "build/snes/engine/obj/data_{i:02d}.bin"\n')
    for i, f in enumerate(cheap.files):
        open(os.path.join(OUT, f"cell_{i:02d}.bin"), "wb").write(f)
        open(os.path.join(ENGINE, f"obj_cell_{i:02d}.s"), "w").write(
            f"; Paged cell unit {i} of the sprite subsystem's data (made by tools/snes/engine/obj_build.py): sprite cells only, a DMA source (ENGINE.md section 6).\n"
            f".p816\n.segment \"CODE\"\n.global ObjCell_{i:02d}\nObjCell_{i:02d}:\n"
            f'    .incbin "build/snes/engine/obj/cell_{i:02d}.bin"\n')
    for stale in sorted(os.listdir(ENGINE)):
        if stale.startswith("obj_cell_") and stale.endswith(".s") and int(stale[9:11]) >= len(cheap.files):
            os.remove(os.path.join(ENGINE, stale))
        if stale.startswith("obj_data_") and stale.endswith(".s") and int(stale[9:11]) >= len(heap.files):
            os.remove(os.path.join(ENGINE, stale))
        if (stale.startswith("obj_prof_") or stale.startswith("obj_gc_")) and stale not in out_files:
            os.remove(os.path.join(ENGINE, stale))
    for name, ls in out_files.items():
        open(os.path.join(ENGINE, name), "w").write("\n".join(ls) + "\n")
    # ---- the bound on the cells that must become available in one frame, from the disc's own tables (obj2_NOTES.txt section 1) ----------------------------------
    label_of = {}
    for (s_, c), i in stage_prof.items():
        label_of.setdefault(i, []).append(f"stage {s_:02X}" + ("" if True else "") + f" c{c}")
    for n_, i in scene_prof.items():
        label_of.setdefault(i, []).append(f"scene {n_ & 0xFF:02X}" + (" after 0C" if n_ >= 0x100 else ""))
    for n_, i in oldcard_prof.items():
        label_of.setdefault(i, []).append(f"old card {n_}")
    BLANK, AHEAD = obj2_data.BLANK_CELLS, obj2_data.AHEAD_CELLS
    rep_lines = [
        "Per profile (stage and character, scene): the cells that must become available in one frame, from the disc's frame tables and list tables.",
        f"  F    = most cells one object's frame shows (a set's own frames, distinct 16 x 16 cells); one blank takes {BLANK} new cells, the event load-ahead {AHEAD} of them.",
        "  LP   = most cells one in-play list writes onto cells a frame names (lists the section starts do not run: those load with the display off);",
        "  LS   = the same for the section-start lists (display off). U = distinct cell contents the profile can ever show; ring = cells video memory holds for it.",
        "  Method R: every cell resident, loaded with the display off, no load while it shows (U <= ring); P: pinned tables chosen by OBSEL (Stage 0's horses) + ring;",
        "  S: streamed: the frame's own cells on first sight (<= F new cells at once for an object that appears), the in-play lists' cells ahead (Obj2Ahead).",
        ""]
    open_lines = []
    for idx, prof in enumerate(profiles):
        fmax, fset = 0, {}
        for k, frames in sorted(prof.frames.items()):
            best = 0
            for parts in frames:
                cs = set()
                for flags, dy, dx, pat, pattr in parts:
                    q = ((pat | ((pattr & 0x70) >> 4) << 8) >> 1) & 0x1FF
                    cols, rows, q = part_cells(flags, q)
                    for cy in range(rows):
                        for cx in range(cols):
                            cs.add((q + cx + 2 * cy) & 0x1FF)
                if prof.stage_play:
                    cs -= HUD_CELLS
                best = max(best, len(cs))
            fset[k] = best
            fmax = max(fmax, best)
        starts = prof.starts or set()
        lp = [len(l) for n, l in prof.lists.items() if n not in starts]
        ls_ = [len(l) for n, l in prof.lists.items() if n in starts]
        ring = 64 if idx in pinned else 128
        names = ", ".join(sorted(label_of.get(idx, ["?"])))
        m_ = method.get(idx, "S")
        big_sets = {k: v for k, v in fset.items() if v > BLANK}
        txt = (f"profile {idx} ({names}): method {m_}; U={len(prof.used)} ring={ring}; F={fmax} (by set {dict(sorted(fset.items()))}); "
               f"LP={max(lp) if lp else 0} LS={max(ls_) if ls_ else 0}")
        rep_lines.append(txt)
        if m_ == "S":
            if big_sets:
                open_lines.append(f"profile {idx} ({names}): sets {sorted(big_sets)} have frames of {max(big_sets.values())} cells, over the {BLANK} one blank takes: "
                                  f"an object of such a set that appears with its first frame in view needs {-(-max(big_sets.values()) // BLANK)} blanks of lead; "
                                  f"LP={max(lp) if lp else 0} cells of in-play lists need {-(-(max(lp) if lp else 0) // AHEAD)} blanks at {AHEAD} a frame")
            elif lp and max(lp) > AHEAD:
                open_lines.append(f"profile {idx} ({names}): in-play list of {max(lp)} cells needs {-(-max(lp) // AHEAD)} blanks at {AHEAD} a frame ahead of the first frame that shows them")
    open(os.path.join(OUT, "bounds.txt"), "w").write("\n".join(rep_lines + ["", "OPEN (a frame could ask for more new cells than one blank takes):"] + open_lines) + "\n")
    summary = {"profiles": len(profiles), "heap_files": len(heap.files), "heap_bytes": sum(len(f) for f in heap.files),
               "cells": len(gtable), "sets": len(sets_seen), "notes": notes, "table_files": sorted(out_files),
               "max_ids": max(len(p.used) for p in profiles), "pinned_profiles": sorted(pinned),
               "stage_profiles": len(stage_prof), "scene_profiles": len(scene_prof)}
    json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
    # which stage and scene loads use which profile (the index ObjSelectProfile takes): tools/snes/native/sprites.py makes its per-profile table from it
    json.dump({"profiles": len(profiles), "stage": sorted([s_, c, i] for (s_, c), i in stage_prof.items()),
               "scene": sorted([n, i] for n, i in scene_prof.items())},
              open(os.path.join(OUT, "profiles.json"), "w"), indent=1)
    print(json.dumps(summary, indent=1))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--horses", default=STAGE0_HORSES)
    ap.add_argument("--report", action="store_true")
    a = ap.parse_args()
    build(a.horses, a.report)


if __name__ == "__main__":
    main()
