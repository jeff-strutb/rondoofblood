#!/usr/bin/env python3
"""gamegen.py -- the prebuild of the game's sources (called by tools/snes/build.py --game; see snes/game/CONVENTIONS.md).

For every snes/game/*.s it writes, into build/snes/game/src/, the file the assembler gets:

  - the source with `.segment "CODE"` turned into the file's own segment C_<stem>, the line `.include "call.inc"` put in front of
    its first line (on the same line, so line numbers stay), and, at its end:
  - the tables its `; @disc` directives name, read from the disc (see disc_tables below);
  - the near stubs NEAR_<name> its tables use (jsl name__L / rts);
  - the long entry name__L of every routine it exports (data bank set to this file's bank, JSR, data bank put back).

`; @bank NAME` in a file puts it in the bank of every other file with that NAME (`core` is bank $00, with the boot code);
files without one are packed into banks by build.py.

The directive, one line each, anywhere in the file (the image a line reads is the last `load` line above it):

  ; @disc load stage S [C]            the memory after the stage S load as character C (default: stage 0, character 0)
  ; @disc load scene N [N ...]        the memory after the kernel's start and then these scenes
  ; @disc bytes NAME BB:AAAA LEN [fmt=F] [map=8000:6B,A000:6D,C000:6E] [at=Label:off,...] [pick=AAAA:Routine,...]
  ; @disc words NAME BB:AAAA COUNT    = bytes, LEN 2*COUNT, fmt w      (16-bit values copied as they are)
  ; @disc ptrs  NAME BB:AAAA COUNT    = fmt p: each word a pointer to data, to Region+offset in this file
  ; @disc code  NAME BB:AAAA COUNT    = fmt c: each word the address of a routine, to the routine's name (or its NEAR_ stub)
  ; @disc rets  NAME BB:AAAA COUNT    = fmt r: as code, less one (the RTS dispatch)
  option pal=1 (a `bytes` table of palette effect lists of kind 1: timer, rounds, then 4 bytes an entry, a colour address and a pointer to a packed palette,
               up to an entry that starts $FF): the lists begin where a `ptrs` table of this file's same image points into this table; each entry's pointer is
               written `.addr PalBlk<sector>_<address>` and the packed palette blocks are copied into this file in the SNES's form (tools/snes/logic/colourconv.py:
               a count byte, then count + 1 rows of eight BGR555 words; a pointer that leaves the image stops the build)

BB is the PC Engine RAM bank (the number the original's @run lines use), AAAA the logical address in it. fmt is a string of b (a
byte), w (a word), p, c, r, k (a word, a nine-bit colour of the disc written as the SNES's BGR555 word: tools/snes/logic/colourconv.py), repeated over LEN bytes (default b). map= says which bank a logical window holds when a pointer leaves
the table's own window (default: banks follow the windows: bank + (window difference)). at= names extra labels inside the table.
pick= chooses the routine for an address that more than one overlay's routine begins at.
"""
import collections
import os
import re
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
GAME = os.path.join(TOP, "snes", "game")
WORK = os.path.join(TOP, "build", "snes", "game")
SRC_OUT = os.path.join(WORK, "src")
ASM = os.path.join(TOP, "asm", "rondo")
sys.path.insert(0, os.path.join(TOP, "tools", "snes", "assets"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colourconv  # noqa: E402

_images = {}
_index = {}
_ovl = {}               # routine name -> the overlay (sector) id of its `; @routine OVERLAY:OFFSET Name` header


def image(spec):
    """The disc's memory for a `load` spec, built once."""
    if spec not in _images:
        import disc
        kind, *args = spec
        if kind == "raw":
            _images[spec] = RawMemory(*args)
            return _images[spec]
        m = disc.Memory()
        m.start()
        if kind == "stage":
            m.stage(args[0], args[1] if len(args) > 1 else 0)
        else:
            for n in args:
                m.scene(n)
        _images[spec] = m
    return _images[spec]


class RawMemory:
    """`; @disc load raw SECTOR BANK COUNT`: COUNT disc sectors from SECTOR (hex, track 02's own numbering) as the original's overlay
    sits in memory when it runs: the first 8 KB in RAM bank BANK (logical $8000), the next 8 KB in BANK+1, ... (for sectors no scene
    load builds: the overlays whose bytes the game's own loads never put in memory)."""

    def __init__(self, sector, bank, count):
        import disc
        d = open(os.path.join(TOP, "build", "rondo", "disc", "track02.bin"), "rb").read()
        self.bank = collections.defaultdict(lambda: bytearray(8192))
        data = d[sector * disc.SECTOR:(sector + count) * disc.SECTOR]
        for i in range(0, len(data), 8192):
            self.bank[bank + i // 8192][:len(data[i:i + 8192])] = data[i:i + 8192]


def routine_index():
    """{(bank, address): [names]} from the original's `@routine` / `@run` headers, then from the converted files' `@original` and
    `@entry` lines (a converted name wins)."""
    if _index:
        return _index
    orig = collections.defaultdict(list)
    _ovl.clear()
    for dirpath, _, files in os.walk(ASM):
        for f in files:
            if not f.endswith(".s"):
                continue
            cur = None
            for ln in open(os.path.join(dirpath, f)):
                m = re.match(r"; @routine (\w+):\S+ (\w+)", ln)
                if m:
                    cur = m.group(2)
                    _ovl[cur] = m.group(1)
                m = re.match(r"; @run ([0-9A-Fa-f]+):([0-9A-Fa-f]+)", ln)
                if m and cur:
                    k = (int(m.group(1), 16), int(m.group(2), 16))
                    if cur not in orig[k]:
                        orig[k].append(cur)
    conv = {}
    for f in sorted(os.listdir(GAME)):
        if f.endswith(".s"):
            for ln in open(os.path.join(GAME, f)):
                m = re.match(r"\s*;\s*@(?:original|entry)\s+(\w+)\s+([0-9A-Fa-f]+):([0-9A-Fa-f]+)", ln)
                if m:
                    conv[(int(m.group(2), 16), int(m.group(3), 16))] = [m.group(1)]
    _index.update(orig)
    _index.update(conv)
    return _index


def parse_dirs(text):
    """The @disc directives of a source, in order: ('load', spec) and ('table', kind, fields...)."""
    out = []
    for ln in text.splitlines():
        m = re.match(r"\s*;\s*@disc\s+(.*)", ln)
        if m:
            out.append(m.group(1).split())
    return out


def disc_tables(stem, text):
    """The generated include for the file's @disc lines (a string), or ''."""
    dirs = parse_dirs(text)
    if not dirs:
        return ""
    spec = ("stage", 0, 0)
    tables = []
    for d in dirs:
        if d[0] == "load":
            if d[1] == "raw":                      # load raw SECTOR BANK COUNT: all hex but COUNT
                spec = ("raw", int(d[2], 16), int(d[3], 16), int(d[4], 0))
                continue
            nums = [int(x, 16) if x.startswith("0x") else int(x, 0) for x in d[2:]]
            spec = (d[1],) + tuple(nums)
            continue
        kind, name, at, n, *opts = d
        bank, addr = (int(x, 16) for x in at.split(":"))
        o = dict(x.split("=", 1) for x in opts)
        n = int(n, 0)
        fmt = o.get("fmt", "b")
        if kind == "words":
            fmt, n = "w", 2 * n
        elif kind == "ptrs":
            fmt, n = "p", 2 * n
        elif kind == "code":
            fmt, n = "c", 2 * n
        elif kind == "rets":
            fmt, n = "r", 2 * n
        elif kind != "bytes":
            sys.exit(f"gamegen: {stem}: unknown @disc kind {kind}")
        tables.append(dict(name=name, bank=bank, addr=addr, n=n, fmt=fmt, spec=spec, o=o))
    reg = [(t["name"], t["bank"], t["addr"], t["n"], t["spec"]) for t in tables]

    def table_overlay(t):
        """The overlay id most of the unambiguous routines this code table points to belong to (None for a data table)."""
        if t["fmt"] not in ("c", "r"):
            return None
        m = image(t["spec"])
        votes = collections.Counter()
        mp = {int(k, 16): int(b, 16) for k, b in (x.split(":") for x in t["o"].get("map", "").split(",") if x)}
        pick = {int(k, 16) for k, nm in (x.split(":") for x in t["o"].get("pick", "").split(",") if x)}
        for i in range(0, t["n"], 2):
            a = t["addr"] + i
            v = m.bank[t["bank"] + ((a >> 13) - (t["addr"] >> 13))][a & 0x1FFF] | m.bank[t["bank"] + (((a + 1) >> 13) - (t["addr"] >> 13))][(a + 1) & 0x1FFF] << 8
            tb = mp.get(v & 0xE000, t["bank"] + (v >> 13) - (t["addr"] >> 13))
            c = routine_index().get((tb, v), [])
            if len(c) == 1 and c[0] in _ovl:
                votes[_ovl[c[0]]] += 1
            elif v in pick:
                pass
        return votes.most_common(1)[0][0] if votes else None

    for t in tables:
        t["ovl"] = table_overlay(t)

    def byte(m, t, a):
        """The byte at logical address a of table t's image: t's bank holds t's address, the next window the next bank."""
        return m.bank[t["bank"] + ((a >> 13) - (t["addr"] >> 13))][a & 0x1FFF]

    def target(t, v, how):
        """The label (+offset) a pointer value v of table t names."""
        if v == 0:
            return "0"
        win_to = (v >> 13) - (t["addr"] >> 13)
        mp = {int(k, 16): int(b, 16) for k, b in (x.split(":") for x in t["o"].get("map", "").split(",") if x)}
        w = v & 0xE000
        tb = mp.get(w, t["bank"] + win_to - 0)
        if how == "p":
            for same in (True, False):       # a region of the table's own image first: another stage's program holds other bytes at the same address
                for exact in (True, False):  # a region that begins at the pointer before one that merely holds it (a stage's section order of 8 bytes overlaps the run list that follows it)
                    for nm, bk, ad, ln, sp in reg:
                        if (sp == t["spec"] if same else (sp[0] != "raw" and t["spec"][0] != "raw")) and bk == tb and (v == ad if exact else ad <= v < ad + ln):
                            return nm if v == ad else f"{nm}+${v - ad:X}"
            sys.exit(f"gamegen: {stem}: {t['name']} holds the pointer ${v:04X} (bank ${tb:02X}) that no @disc table of this file holds; "
                     f"add one that covers it")
        pick = {int(k, 16): nm for k, nm in (x.split(":") for x in t["o"].get("pick", "").split(",") if x)}
        names = pick.get(v) and [pick[v]] or routine_index().get((tb, v), [])
        if len(names) > 1 and t.get("ovl"):          # two overlays' routines begin here: the one of the overlay the table belongs to
            same = [n for n in names if _ovl.get(n) == t["ovl"]]
            if len(same) == 1:
                names = same
        if len(names) != 1:
            sys.exit(f"gamegen: {stem}: {t['name']} holds the code address ${v:04X} (bank ${tb:02X}): "
                     + (f"{len(names)} routines begin there {names}; choose with pick={v:04X}:Name" if names else
                        "no routine begins there; give the label with `; @entry Name BB:AAAA` in a converted routine"))
        nm = names[0]
        defined = re.search(rf"^{re.escape(nm)}(:|\s*=)", text, re.M)
        ref = nm if defined else f"NEAR_{nm}"
        return ref + ("-1" if how == "r" else "")

    out = [f"; Made by tools/snes/logic/gamegen.py from the @disc lines of {stem}.s. Do not edit.\n"]
    blocks = {}                                   # (spec, address) -> label of a packed palette block copied into this file

    def pal_fields(t, m, data):
        """{offset: value} of the packed palette pointers in the kind 1 lists of table t (option pal=1): the lists start where a `ptrs` table of this file points into t."""
        starts = set()
        for u in tables:
            if u["fmt"] == "p" and (u["spec"] == t["spec"]):
                for i in range(0, u["n"], 2):
                    a = u["addr"] + i
                    v = byte(m, u, a) | byte(m, u, a + 1) << 8
                    if t["addr"] <= v < t["addr"] + t["n"]:
                        starts.add(v - t["addr"])
        fields = {}
        t["notes"] = []
        for st in sorted(starts):
            o, got, why = st + 2, {}, None
            while True:
                if o >= t["n"] or o + 4 > t["n"] and data[o] != 0xFF:
                    why = "does not end inside the table"
                    break
                if data[o] == 0xFF:
                    break
                v = data[o + 2] | data[o + 3] << 8
                win = (v >> 13) - (t["addr"] >> 13)
                if v and (not 0x8000 <= v < 0xE000 or m.bank.get(t["bank"] + win) is None or t["bank"] + win > t["bank"] + 1):
                    why = f"holds the pointer ${v:04X}, which is not in the image"
                    break
                got[o + 2] = v
                o += 4
            if why:
                t["notes"].append(f"; the list at ${t['addr'] + st:04X} {why}: left as the disc has it (raw bytes)")
            else:
                fields.update(got)
        return fields

    def pal_block(t, m, v):
        """The label of the packed palette block at address v of table t's image (copied into this file once)."""
        if v == 0:
            return "0"
        key = (t["spec"], v)
        if key not in blocks:
            win = (v >> 13) - (t["addr"] >> 13)
            if m.bank.get(t["bank"] + win) is None or not 0x8000 <= v < 0xE000:
                sys.exit(f"gamegen: {stem}: {t['name']} holds the palette pointer ${v:04X}, which is not in the image")
            n = 1 + 9 * (m.bank[t["bank"] + win][v & 0x1FFF] + 1)
            if (v & 0x1FFF) + n > 0x2000:
                sys.exit(f"gamegen: {stem}: the packed palette at ${v:04X} of {t['name']} crosses a bank window")
            sec = t["spec"][1] if t["spec"][0] == "raw" else 0
            src = m.bank[t["bank"] + win]
            blocks[key] = (f"PalBlk{sec:04X}_{v:04X}", colourconv.packed_block(lambda x, src=src, v=v: src[(v & 0x1FFF) + (x - v)], v))
        return blocks[key][0]

    for t in tables:
        m = image(t["spec"])
        data = [byte(m, t, t["addr"] + i) for i in range(t["n"])]
        palfix = pal_fields(t, m, data) if t["o"].get("pal") == "1" else {}
        fmt = t["fmt"]
        size = sum(2 if c in "wpcrk" else 1 for c in fmt)
        if t["n"] % size:
            sys.exit(f"gamegen: {stem}: {t['name']}: LEN {t['n']} is not a multiple of fmt {fmt}")
        extra = {}
        for x in t["o"].get("at", "").split(","):
            if x:
                lab, off = x.split(":")
                extra.setdefault(int(off, 0), []).append(lab)
        out.append(f"{t['name']}:                    ; ${t['bank']:02X}:{t['addr']:04X}, {t['n']} bytes\n")
        out.extend(x + "\n" for x in t.get("notes", []))
        items, i = [], 0
        while i < t["n"]:
            for c in fmt:
                if c == "b" and i in palfix:
                    items.append((i, ".addr", pal_block(t, m, palfix[i])))
                    i += 2
                elif c == "b":
                    items.append((i, ".byte", f"${data[i]:02X}"))
                    i += 1
                elif c == "k":
                    items.append((i, ".word", f"${colourconv.snes(data[i] | data[i + 1] << 8):04X}"))
                    i += 2
                else:
                    v = data[i] | data[i + 1] << 8
                    items.append((i, ".word" if c == "w" else ".addr", f"${v:04X}" if c == "w" else target(t, v, c)))
                    i += 2
        row, rowkind = [], None
        for pos, kind, val in items:
            if pos in extra:
                if row:
                    out.append(f"    {rowkind} {', '.join(row)}\n")
                    row = []
                out.extend(f"{lab}:\n" for lab in extra[pos])
            if rowkind != kind or len(row) >= 8:
                if row:
                    out.append(f"    {rowkind} {', '.join(row)}\n")
                row = []
            rowkind = kind
            row.append(val)
        if row:
            out.append(f"    {rowkind} {', '.join(row)}\n")
    for (spec, v), (lab, bs) in sorted(blocks.items(), key=lambda kv: kv[1][0]):
        out.append(f"{lab}:                    ; ${v:04X}, {len(bs)} bytes: a packed palette block (the count, then rows of eight SNES colours)\n")
        for k in range(0, len(bs), 16):
            out.append("    .byte " + ", ".join(f"${x:02X}" for x in bs[k:k + 16]) + "\n")
    return "".join(out)


def exported(text):
    """Names the file exports and defines as code or data labels (not constants)."""
    names = []
    depth = 0                       # an .export inside a .macro names what the macro makes: the file writes those names' long entries itself
    for ln in text.splitlines():
        if re.match(r"\s*\.macro\b", ln):
            depth += 1
        elif re.match(r"\s*\.endmacro\b", ln):
            depth -= 1
        if depth:
            continue
        m = re.match(r"\s*\.export\s+([^;]*)", ln)
        if m:
            names += [x.strip() for x in m.group(1).split(",") if x.strip()]
    return [n for n in names if not re.search(rf"^{re.escape(n)}\s*=", text, re.M)]


THUNK = """.export {n}__L
{n}__L:
    phb
    phk
    plb
    jsr {n}
    php
    xba
    pla
    plb
    pha
    xba
    plp
    rtl
"""


THUNK_CALLER = """.export {n}__L
{n}__L:
    jsr {n}
    rtl
"""


def db_caller(text):
    """Names of routines preceded by `; @db caller` (their long entry keeps the caller's data bank)."""
    out, pend = set(), False
    for ln in text.splitlines():
        if re.match(r"\s*;\s*@db\s+caller", ln):
            pend = True
        elif pend and not re.match(r"\s*(;|$)", ln):
            m = re.match(r"(\w+):", ln)
            if m:
                out.add(m.group(1))
            pend = False
    return out


GEN = os.path.join(TOP, "build", "snes", "logic", "gen")
_blocks = {}


def table_blocks():
    """{name: [lines]} of every table the prebuilt includes (build/snes/logic/gen/*_data.inc: richter_data, batch1_data, batch2_data) define,
    one block a label, without the `.export` lines. A file that uses such a name gets its own copy (local label, same bank as its code):
    the tables are never reached across banks (snes/game/CONVENTIONS.md section 2)."""
    if _blocks:
        return _blocks
    import glob
    for p in sorted(glob.glob(os.path.join(GEN, "*_data.inc"))):
        cur = None
        for ln in open(p):
            if re.match(r"\s*\.export\b", ln):
                continue
            m = re.match(r"([A-Za-z_]\w*):", ln)
            if m:
                cur = _blocks.setdefault(m.group(1), [])
            if cur is not None and not re.match(r"\s*;", ln) or (cur is not None and m):
                cur.append(ln)
    return _blocks


def code_names(text):
    out = set()
    for ln in text.splitlines():
        out.update(re.findall(r"(?<![\w@.])([A-Za-z_]\w*)\b", ln.split(";")[0]))
    return out


def local_tables(text):
    """(blocks text, names): the copies of the generated tables this source uses and does not define itself, with the tables they point to."""
    blocks = table_blocks()
    own = set(re.findall(r"^([A-Za-z_]\w*):", text, re.M)) | set(re.findall(r"^\s*;\s*@disc\s+(?:bytes|words|ptrs|code|rets)\s+(\w+)", text, re.M))
    for m in re.finditer(r"^\s*;\s*@disc\s+bytes\s+\w+\s+\S+\s+\S+.*\bat=(\S+)", text, re.M):
        own |= {x.split(":")[0] for x in m.group(1).split(",")}
    need, todo = [], [n for n in code_names(text) if n in blocks and n not in own]
    seen = set()
    while todo:
        n = todo.pop()
        if n in seen:
            continue
        seen.add(n)
        need.append(n)
        todo += [m for m in code_names("".join(blocks[n])) if m in blocks and m not in own and m not in seen]
    out = []
    for n in sorted(need):
        for ln in blocks[n]:
            m = re.match(r"(\s*\.addr\s+)(.*)", ln)
            if m:                       # a routine named in a table: its NEAR_ stub unless it is a table of ours or a number
                items = []
                for it in m.group(2).split(","):
                    it = it.strip()
                    base = re.match(r"([A-Za-z_]\w*)", it)
                    items.append(it if not base or base.group(1) in blocks else "NEAR_" + it)
                ln = m.group(1) + ", ".join(items) + "\n"
            out.append(ln)
    return "".join(out), set(need)


def clear_macros(sources):
    """The macros CLEAR_ORIG_<hex address>_<count> the sources use, written to build/snes/logic/gen/clearblocks.inc: a macro clears the
    bytes of the ORIGINAL's base RAM from that address on, wherever the port's map put them (one STZ loop a run of native bytes; X is
    used, A and Y kept: the caller saves X and the flags). The original's block fills (TAI from zeros, STZ loops over a name with a long
    count) assume its contiguous layout; the port's names are spread (snes/game/state.map), so a block clear says which original bytes."""
    import statemap
    want = sorted({(int(a, 16), int(n)) for t in sources for a, n in re.findall(r"\bCLEAR_ORIG_([0-9A-Fa-f]{4})_(\d+)\b", t)})
    m = statemap.Map()
    spans = sorted([(addr, size, name) for name, addr, kind, count, origs, size in m.lines] + [(a0, cnt, n) for n, a0, cnt in m.nlines])
    out = ["; Made by tools/snes/logic/gamegen.py: the block clears of the original, by the original's addresses. Do not edit.\n"]
    for start, count in want:
        nat = sorted(m.native[o - 0x2000] for o in range(start, start + count) if o - 0x2000 in m.native)
        runs = []
        for a in nat:
            if runs and runs[-1][1] == a:
                runs[-1][1] = a + 1
            else:
                runs.append([a, a + 1])
        out.append(f".macro CLEAR_ORIG_{start:04X}_{count}\n")
        for a, b in runs:
            nm = next(((n, a - ad) for ad, sz, n in spans if ad <= a < ad + sz), None)
            ref = (nm[0] + (f"+{nm[1]}" if nm[1] else "")) if nm else f"${a:04X}"
            ln = b - a
            if ln <= 3:
                out.extend(f"    stz {ref}{'+' + str(k) if k else ''}\n" for k in range(ln))
            else:
                assert ln <= 255, (start, count, a, ln)
                out.append(f"    ldx #{ln - 1}\n:   stz {ref},x\n    dex\n    cpx #$FF\n    bne :-\n")
        out.append(".endmacro\n")
    os.makedirs(GEN, exist_ok=True)
    statemap.write_atomic(os.path.join(GEN, "clearblocks.inc"), "".join(out))


def generate_one(stem, outdir):
    """Writes the wrapper of snes/game/<stem>.s into outdir; returns its path."""
    global SRC_OUT
    old = SRC_OUT
    SRC_OUT = outdir
    try:
        return generate(only=stem)
    finally:
        SRC_OUT = old


def generate(only=None):
    """Writes build/snes/game/src/<stem>.s for every source; returns [(stem, bank pin or None)]."""
    os.makedirs(SRC_OUT, exist_ok=True)
    real = os.path.join(TOP, "snes", "game")           # (generate() also runs on the engine's staged copies: the clears are the game's and the engine's together)
    clear_macros([open(os.path.join(d, f)).read() for d in {real, GAME, os.path.join(TOP, "snes", "engine")} if os.path.isdir(d)
                  for f in sorted(os.listdir(d)) if f.endswith(".s")])
    files = []
    for f in sorted(os.listdir(GAME)):
        if not f.endswith(".s") or (only and f[:-2] != only):
            continue
        stem = f[:-2]
        text = open(os.path.join(GAME, f)).read()
        seg = f"C_{stem}"
        body = text.replace('.segment "CODE"', f'.segment "{seg}"')
        if '.segment "' + seg + '"' not in body:
            body = f'.segment "{seg}"\n' + body
        first, _, rest = body.partition("\n")
        body = '.include "call.inc" ' + first + "\n" + rest
        tail = [f"\n; ---- made by tools/snes/logic/gamegen.py ----\n.segment \"{seg}\"\n.p816\n.a8\n.i8\n"]
        dt = disc_tables(stem, text)
        if re.search(r"^\s*;\s*@cells\s", text, re.M):                 # the data behind the overlay header cells (overlaycells.py)
            import overlaycells
            dt += overlaycells.cells(stem, text)
        lt, lnames = local_tables(text)
        if lnames:
            body = re.sub(r"^(\s*\.import\s+)([^;\n]*)$", lambda m: (m.group(1) + ", ".join(x for x in (y.strip() for y in m.group(2).split(",")) if x not in lnames)
                                                                       if any(x.strip() not in lnames for x in m.group(2).split(",")) else "; (tables of this file)"), body, flags=re.M)
            dt += "; ---- tables of the prebuilt includes this file reads (own copies) ----\n" + lt
        tail.append(dt)
        for n in sorted(set(re.findall(r"\bNEAR_(\w+)", body + dt))):
            tail.append(f"NEAR_{n}:\n    jsl {n}__L\n    rts\n")
        dbc = db_caller(text)
        for n in exported(text):
            tail.append((THUNK_CALLER if n in dbc else THUNK).format(n=n))
        open(os.path.join(SRC_OUT, f), "w").write(body + "".join(tail))
        pin = re.search(r"^\s*;\s*@bank\s+(\w+)", text, re.M)
        files.append((stem, pin.group(1) if pin else None))
    return files


if __name__ == "__main__":
    print(len(generate()), "files")
