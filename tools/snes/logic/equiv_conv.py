"""equiv_conv.py -- the converted side of tools/snes/logic/equiv.py: assemble one snes/game file the way
`tools/snes/build.py --game-one` does, link it alone at $01:8000 against a stub object that gives every import a unique
address in bank $7E, read back the linked bytes, the symbols and the address-to-source-line map, and lay out the native
memory (snes/game/state.map) against the original's base RAM.

Everything is written under build/snes/equiv/ only; the shared build/snes/logic/gen is read, never written.
"""
import bisect
import os
import re
import shutil
import subprocess
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
EQ = os.path.join(TOP, "build", "snes", "equiv")
CA65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ca65")
LD65 = os.path.join(TOP, "tools", "toolchains", "cc65", "ld65")
SRC = os.path.join(TOP, "snes")
BASE = 0x018000             # the file's segment, bank $01
STUB_BASE = 0x7E0000

_state_ready = False


class BuildError(Exception):
    pass


def prepare_gen():
    """build/snes/equiv/gen: copies of the generated data includes, a state.inc and clearblocks.inc made from the current maps."""
    global _state_ready
    gen = os.path.join(EQ, "gen")
    os.makedirs(gen, exist_ok=True)
    if _state_ready:
        return gen
    import gamegen
    import statemap
    shared = os.path.join(TOP, "build", "snes", "logic", "gen")
    if os.path.isdir(shared):
        for f in os.listdir(shared):
            if f.endswith("_data.inc") or f in ("pointers.json",):
                shutil.copy(os.path.join(shared, f), os.path.join(gen, f))
    gamegen.GEN = gen                       # its table copies and clear macros are read and written here, not in the shared directory
    m = statemap.Map()
    with open(os.path.join(gen, "state.inc"), "w") as f:
        f.write(m.include())
    _state_ready = True
    return gen


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr)


def parse_dbg(path):
    files, spans, segs, lines, syms = {}, {}, {}, [], []
    kv = re.compile(r'(\w+)=("[^"]*"|[^,]*)')
    for ln in open(path, errors="replace"):
        kind, _, rest = ln.rstrip("\n").partition("\t")
        d = {k: v.strip('"') for k, v in kv.findall(rest)}
        if kind == "file":
            files[int(d["id"])] = d["name"]
        elif kind == "span":
            spans[int(d["id"])] = (int(d["seg"]), int(d["start"]), int(d["size"]))
        elif kind == "seg":
            segs[int(d["id"])] = (d["name"], int(d["start"], 0), int(d["size"], 0))
        elif kind == "line":
            lines.append((int(d["file"]), int(d["line"]), int(d.get("type", "0")), [int(x) for x in d["span"].split("+")] if "span" in d else []))
        elif kind == "sym":
            syms.append(d)
    return files, spans, segs, lines, syms


class Table:
    def __init__(self, name, bank, addr, n, fmt, spec, opts):
        self.name, self.bank, self.addr, self.n, self.fmt, self.spec, self.opts = name, bank, addr, n, fmt, spec, opts
        self.native = None          # linked address of the label
        self.kind = None


class Conv:
    def __init__(self, path):
        self.path = path
        self.stem = os.path.basename(path)[:-2]
        self.src_path = os.path.join(TOP, "snes", "game", self.stem + ".s")
        self.text = open(self.src_path).read()
        self.error = None
        self.build()
        self.parse_routines()
        self.parse_tables()
        self.layout()

    # ---- assemble and link ------------------------------------------------------------------------------------
    def build(self):
        binp0 = os.path.join(EQ, "link", self.stem + ".bin")
        dbg0 = os.path.join(EQ, "link", self.stem + ".dbg")
        gen0 = os.path.join(EQ, "src", self.stem, self.stem + ".s")
        names0 = os.path.join(EQ, "link", self.stem + ".stubs")
        if all(os.path.exists(x) for x in (binp0, dbg0, gen0, names0)) and os.path.getmtime(binp0) >= os.path.getmtime(self.src_path):
            return self.load_link(binp0, dbg0, gen0, names0)
        import gamegen
        gen = prepare_gen()
        d = os.path.join(EQ, "src", self.stem)
        os.makedirs(d, exist_ok=True)
        os.makedirs(os.path.join(EQ, "obj"), exist_ok=True)
        os.makedirs(os.path.join(EQ, "link"), exist_ok=True)
        gamegen.GEN = gen
        gamegen.generate_one(self.stem, d)
        self.gen_path = os.path.join(d, self.stem + ".s")
        self.gen_lines = open(self.gen_path).read().split("\n")
        obj = os.path.join(EQ, "obj", self.stem + ".o")
        rc, out = run([CA65, "--cpu", "65816", "-U", "-g", "-I", os.path.join(SRC, "include"), "-I", os.path.join(SRC, "game"),
                       "-I", gen, "-o", obj, self.gen_path])
        if rc:
            raise BuildError("assembly failed: " + out.strip()[:400])
        seg = "C_" + self.stem
        cfg = os.path.join(EQ, "link", self.stem + ".cfg")
        with open(cfg, "w") as f:
            f.write("MEMORY { M: file = %%O, start = $%06X, size = $8000, fill = no; }\nSEGMENTS { %s: load = M, type = ro; }\n" % (BASE, seg))
        binp = os.path.join(EQ, "link", self.stem + ".bin")
        dbg = os.path.join(EQ, "link", self.stem + ".dbg")
        rc, out = run([LD65, "-C", cfg, "-o", binp, "--dbgfile", dbg, obj])
        names = []
        for m in re.finditer(r"Unresolved external [‘'](.+?)[’']", out):
            if m.group(1) not in names:
                names.append(m.group(1))
        stub = os.path.join(EQ, "link", self.stem + "_stub.s")
        with open(stub, "w") as f:
            f.write(".p816\n")
            for i, n in enumerate(names):
                f.write(f".export {n}\n{n} = ${STUB_BASE + 4 * i:06X}\n")
        sobj = os.path.join(EQ, "link", self.stem + "_stub.o")
        rc, out2 = run([CA65, "--cpu", "65816", "-o", sobj, stub])
        if rc:
            raise BuildError("stub assembly failed: " + out2.strip()[:400])
        for p in (binp, dbg):
            if os.path.exists(p):
                os.remove(p)
        rc, out3 = run([LD65, "-C", cfg, "-o", binp, "--dbgfile", dbg, obj, sobj])
        errs = [ln for ln in out3.split("\n") if ln.strip() and "Warning" not in ln]
        if rc or not os.path.exists(binp):
            raise BuildError("link failed: " + " | ".join(errs)[:500])
        self.stub_names = {STUB_BASE + 4 * i: n for i, n in enumerate(names)}
        open(os.path.join(EQ, "link", self.stem + ".stubs"), "w").write("\n".join(names))
        self.load_link(binp, dbg, self.gen_path, None)

    def load_link(self, binp, dbg, gen_path, names_path):
        seg = "C_" + self.stem
        self.gen_path = gen_path
        self.gen_lines = open(gen_path).read().split("\n")
        if names_path:
            names = [x for x in open(names_path).read().split("\n") if x]
            self.stub_names = {STUB_BASE + 4 * i: n for i, n in enumerate(names)}
        self.rom = open(binp, "rb").read()
        files, spans, segs, lines, syms = parse_dbg(dbg)
        myseg = next(i for i, s in segs.items() if s[0] == seg)
        self.seg_start = segs[myseg][1]
        assert self.seg_start == BASE
        self.labels = {}                # name -> linked address
        self.names_at = {}              # address -> [names]
        for s in syms:
            if s.get("type") == "lab" and int(s.get("seg", -1)) == myseg:
                a = int(s["val"], 0)
                self.labels[s["name"]] = a
                self.names_at.setdefault(a, []).append(s["name"])
        self.sorted_labels = sorted(self.names_at)
        self.files = files
        self.addr_lines = {}            # address -> [(file name, line, type, span size)] in the order of the records
        self.span_at = {}               # address -> smallest span size starting there
        for fid, ln, ty, sp in lines:
            for sid in sp:
                sg, st, sz = spans[sid]
                if sg != myseg:
                    continue
                a = self.seg_start + st
                self.addr_lines.setdefault(a, []).append((files[fid], ln, ty, sz))
                if a not in self.span_at or sz < self.span_at[a]:
                    self.span_at[a] = sz

    def src_line(self, addr):
        """A description of the source line behind an address: the file's own line, and the macro line inside it."""
        recs = self.addr_lines.get(addr, [])
        own = [r for r in recs if r[0] == self.gen_path or r[0].endswith(self.stem + ".s")]
        out = ""
        if own:
            ln = own[0][1]
            txt = self.gen_lines[ln - 1].strip() if 0 < ln <= len(self.gen_lines) else ""
            out = f"{self.stem}.s:{ln}: {txt}"
        inner = [r for r in recs if r not in own]
        if inner:
            f, ln, _, _ = inner[0]
            out += f"  [in {os.path.basename(f)}:{ln}]"
        return out or f"${addr:06X}"

    # ---- routines, headers ------------------------------------------------------------------------------------
    def parse_routines(self):
        self.routines = []              # dicts: name (the original's), label, bank, addr, line
        pend = None
        for n, ln in enumerate(self.text.split("\n"), 1):
            m = re.match(r"\s*;\s*@(original|entry)\s+(\w+)\s+([0-9A-Fa-f]+):([0-9A-Fa-f]+)", ln)
            if m:
                pend = (m.group(1), m.group(2), int(m.group(3), 16), int(m.group(4), 16))
                continue
            if pend:
                if re.match(r"\s*(;|$)", ln):
                    continue
                m2 = re.match(r"([A-Za-z_]\w*):", ln)
                if m2:
                    self.routines.append(dict(kind=pend[0], name=pend[1], label=m2.group(1), bank=pend[2], addr=pend[3], line=n))
                pend = None
        self.routine_labels = {r["label"]: r["name"] for r in self.routines}
        self.routine_by_name = {r["name"]: r for r in self.routines}
        self.entry_addr = {}
        for r in self.routines:
            if r["label"] in self.labels:
                self.entry_addr.setdefault(self.labels[r["label"]], r["name"])

    # ---- @disc tables -----------------------------------------------------------------------------------------
    def parse_tables(self):
        import gamegen
        self.tables = []
        spec = ("stage", 0, 0)
        for d in gamegen.parse_dirs(self.text):
            if d[0] == "load":
                if d[1] == "raw":
                    spec = ("raw", int(d[2], 16), int(d[3], 16), int(d[4], 0))
                else:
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
            t = Table(name, bank, addr, n, fmt, spec, o)
            t.kind = kind
            t.native = self.labels.get(name)
            self.tables.append(t)
        self._mem = {}

    def disc_byte(self, t, a):
        """The original's byte at logical address a, read from table t's disc image."""
        import gamegen
        if t.spec not in self._mem:
            self._mem[t.spec] = gamegen.image(t.spec)
        m = self._mem[t.spec]
        return m.bank[t.bank + ((a >> 13) - (t.addr >> 13))][a & 0x1FFF]

    def table_at_logical(self, a):
        for t in self.tables:
            if t.addr <= a < t.addr + t.n:
                return t
        return None

    def table_at_native(self, a):
        for t in self.tables:
            if t.native is not None and t.native <= a < t.native + t.n:
                return t
        return None

    # ---- native memory ------------------------------------------------------------------------------------------
    def layout(self):
        import statemap
        m = statemap.Map()
        self.map = m
        names = statemap.ram_names()

        def orig(tok):
            mm = re.match(r"(\$[0-9A-Fa-f]+|\w+)(?:\+(\d+))?$", tok)
            base = int(mm.group(1)[1:], 16) if mm.group(1).startswith("$") else names[mm.group(1)]
            return base + int(mm.group(2) or 0) - 0x2000

        # native regions: (lo, hi, name, kind, key function inputs)
        self.nregions = []              # sorted by lo: (lo, hi, name, kind, a, b) kind 'byte' a=orig start; 'word' a=lo orig, b=hi orig
        for name, addr, kind, count, origs, size in m.lines:
            if kind == "byte":
                self.nregions.append((addr, addr + count, name, "byte", orig(origs[0]), None))
            else:
                self.nregions.append((addr, addr + 2 * count, name, "word", orig(origs[0]), orig(origs[1])))
        for name, a0, cnt in m.nlines:
            self.nregions.append((a0, a0 + cnt, name, "native", None, None))
        self.nregions.sort()
        self.nlo = [r[0] for r in self.nregions]
        # original regions: by original offset
        self.oregions = []              # (lo, hi, name) in original offsets (byte lines and the two arrays of a word line)
        for name, addr, kind, count, origs, size in m.lines:
            if kind == "byte":
                o = orig(origs[0])
                self.oregions.append((o, o + count, name))
            else:
                self.oregions.append((orig(origs[0]), orig(origs[0]) + count, name + ".lo"))
                self.oregions.append((orig(origs[1]), orig(origs[1]) + count, name + ".hi"))
        self.oregions.sort()
        self.olo = [r[0] for r in self.oregions]
        self.outside = m.outside        # (name, addr, cnt, bank, oaddr, alias)

    def native_region(self, n):
        i = bisect.bisect_right(self.nlo, n) - 1
        while i >= 0:
            r = self.nregions[i]
            if r[0] <= n < r[1]:
                return r
            if r[1] <= n:
                # a later-starting region may still contain n only if regions overlap, which the map forbids
                break
            i -= 1
        return None

    def orig_region(self, off):
        i = bisect.bisect_right(self.olo, off) - 1
        while i >= 0:
            r = self.oregions[i]
            if r[0] <= off < r[1]:
                return r
            if r[1] <= off:
                break
            i -= 1
        return None

    def xram_at(self, n):
        """(name, orig bank, orig address) for a native address in BW-RAM banks $42-$43, or None."""
        for name, addr, cnt, bank, oaddr, alias in self.outside:
            if addr <= n < addr + cnt:
                return name, bank, oaddr + (n - addr)
        return None

    def xram_region(self, n):
        for name, addr, cnt, bank, oaddr, alias in self.outside:
            if addr <= n < addr + cnt:
                return addr, addr + cnt, name, bank, oaddr
        return None

    def xram_orig(self, a):
        """(name, key) for an original logical address inside an outside-RAM region, or None."""
        for name, addr, cnt, bank, oaddr, alias in self.outside:
            if oaddr <= a < oaddr + cnt:
                return name, (bank, a)
        return None

    # ---- ROM of the linked file ---------------------------------------------------------------------------------
    def rom_byte(self, a):
        o = a - BASE
        return self.rom[o] if 0 <= o < len(self.rom) else None

    def data_extent(self, a):
        """[lo, hi) of the table or data label region of a native address inside the linked segment."""
        t = self.table_at_native(a)
        if t is not None:
            return t.native, t.native + t.n, t.name
        i = bisect.bisect_right(self.sorted_labels, a) - 1
        lo = self.sorted_labels[i] if i >= 0 else BASE
        j = bisect.bisect_right(self.sorted_labels, a)
        hi = self.sorted_labels[j] if j < len(self.sorted_labels) else BASE + len(self.rom)
        nm = self.names_at.get(lo, [f"${lo:06X}"])[0]
        return lo, hi, nm


# ---- additions: the assembler's register widths per address, array extensions, immediate pointers --------------------
def _widths_per_line(lines):
    """For each line of the generated source, the (M, X) state the assembler is in at that line (True = 8-bit)."""
    m, x = True, True
    out = []
    for ln in lines:
        s = ln.split(";")[0].strip().lower()
        if s.startswith(".a8"):
            m = True
        elif s.startswith(".a16"):
            m = False
        elif s.startswith(".i8"):
            x = True
        elif s.startswith(".i16"):
            x = False
        elif s.startswith(".p816") or s.startswith(".smart"):
            pass
        out.append((m, x))
    return out


def _width_at(self, addr):
    if not hasattr(self, "_wl"):
        self._wl = _widths_per_line(self.gen_lines)
    recs = self.addr_lines.get(addr, [])
    own = [r for r in recs if r[0] == self.gen_path or r[0].endswith(self.stem + ".s")]
    if not own:
        return None
    inner = [r for r in recs if r not in own]
    if inner:
        return None             # inside a macro body: the body's own directives decide; not checked here
    ln = own[0][1]
    if 0 < ln <= len(self._wl):
        return self._wl[ln - 1]
    return None


def _extend_of(self, name):
    try:
        import fullmap
        ext = getattr(fullmap, "EXTEND", {})
        return ext.get(name, 0) if isinstance(ext, dict) else 0
    except Exception:
        return 0


Conv.width_at = _width_at
Conv.extend_of = _extend_of
