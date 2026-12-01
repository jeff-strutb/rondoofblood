#!/usr/bin/env python3
"""data_check.py DISC_DIR ASSETS_DIR: stage 3's data checks (docs/rondo/native/PLAN.md section 4).

    python3 -I native/rondo/tools/data_check.py DISC_DIR ASSETS_DIR     (PLANT=1 shows the checks can fail)

DISC_DIR is the Redump set (checked by SHA-1 as tools/extract_assets.py does); ASSETS_DIR is what extract_assets.py
wrote (native/rondo/assets by default there). Nothing is written outside a temporary folder.

1. Ranges: every file of assets/manifest.csv that holds a range of track 02's sectors (the boot blocks, the fixed ADPCM,
   every read of every scene, every ADPCM sound and stream) must be the disc's bytes for that range, read here again.
2. Readers: data/'s readers and math/'s routines, built with tools/data_test.c outside the engine, must give what the
   disc gives, read here a second way from the formats the readers' comments state (the original's own algorithms for
   the maths, step by step): the stage tables, the 95 scenes' steps and their sectors, the ADPCM records, the CD track
   table, the save slots, the sine and arctangent tables, and the maths.
3. State: native/checks/state_fields.csv and src/system/state.h agree (the same names and addresses, no byte of the
   original's RAM claimed twice), and each address is a name in config/rondo/symbols.csv.
4. No disc place in game code outside data/ (an asset call or name, or a table's address), and none of PLAN section 8's
   register-style names in native/rondo/src.
5. With PLANT=1 one byte of a range is changed first: the checks must then fail.
Exits 0 when everything matches. CC names the compiler (default cc); NPCE_ROOT the nativepce checkout."""
import csv
import os
import re
import shutil
import subprocess
import sys
import tempfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.normpath(os.path.join(HERE, ".."))
TOP = os.path.normpath(os.path.join(GAME, "..", ".."))
CHECKS = os.path.join(TOP, "native", "checks")
sys.path.insert(0, HERE)

USER = 2048
KERNEL_FIRST_SECTOR = 0x43
TRACK_START = 0x000F32
CD_LEAD_IN = 150


def engine():
    if os.environ.get("NPCE_ROOT"):
        return os.environ["NPCE_ROOT"]
    c = os.path.normpath(os.path.join(TOP, "..", "nativepce"))
    d = TOP
    while d != os.path.dirname(d):
        c2 = os.path.join(os.path.dirname(d), "nativepce")
        if os.path.isfile(os.path.join(c2, "include", "npce", "npce.h")):
            return c2
        d = os.path.dirname(d)
    if os.path.isfile(os.path.join(c, "include", "npce", "npce.h")):
        return c
    sys.exit("data_check: set NPCE_ROOT to the nativepce checkout")


def mix(s, v):
    return (s * 31 + v) & 0xFFFFFFFF


def le16(b):
    return b[0] | b[1] << 8


def le24(b):
    return b[0] | b[1] << 8 | b[2] << 16


# ---------------------------------------------------------------------------------------------------------------------
# the disc, read a second time (the checked Disc class of the extractor; every format below is written afresh)
# ---------------------------------------------------------------------------------------------------------------------
class Reader:
    def __init__(self, disc_dir):
        import extract_assets
        self.d = extract_assets.Disc(disc_dir)
        self.d.data()
        self.cache = {}

    def sectors(self, first, count):
        key = (first, count)
        if key in self.cache:
            return self.cache[key]
        data = self.d.sectors(first, count)
        if len(data) <= 1 << 20:                # only small reads are kept: a stream is megabytes
            if len(self.cache) > 64:
                self.cache.clear()
            self.cache[key] = data
        return data

    def ker(self, addr, n):
        """bytes of the resident kernel's RAM image at a RAM address ($4000 to $7FFF)"""
        assert 0x4000 <= addr and addr + n <= 0x8000
        return self.d.read(KERNEL_FIRST_SECTOR * USER + addr - 0x4000, n)

    @property
    def user_sectors(self):
        return self.d.user_sectors

    @property
    def audio(self):
        return [t for t in self.d.tracks if t["mode"] != "MODE1/2352"]


# ---------------------------------------------------------------------------------------------------------------------
# 1. ranges
# ---------------------------------------------------------------------------------------------------------------------
RANGE = re.compile(r"(\d+) sectors from (0x[0-9a-fA-F]+)")


def check_ranges(r, assets):
    n = bad = nbytes = missing = 0
    with open(os.path.join(assets, "manifest.csv"), newline="") as f:
        rows = list(csv.DictReader(f))
    seen = set()
    for row in rows:
        rel = row["file"]
        if "/" not in rel or not (rel.startswith("data/") or rel.startswith("adpcm/")):
            continue
        m = RANGE.search(row["what"])
        if not m:
            print(f"  {rel}: no sector range in its manifest row")
            bad += 1
            continue
        count, first = int(m.group(1)), int(m.group(2), 16)
        if rel in seen:
            continue
        seen.add(rel)
        path = os.path.join(assets, rel)
        if not os.path.isfile(path):
            print(f"  {rel}: missing")
            missing += 1
            continue
        n += 1
        want = r.sectors(first, count)
        with open(path, "rb") as f:
            have = f.read()
        nbytes += len(have)
        if have != want:
            print(f"  {rel}: differs from the disc's {count} sectors at {first:#x}")
            bad += 1
    print(f"ranges: {n} files, {nbytes} B; differing from the disc: {bad}; missing: {missing}")
    return bad + missing, n


# ---------------------------------------------------------------------------------------------------------------------
# 2. readers
# ---------------------------------------------------------------------------------------------------------------------
def bcd(b):
    if (b >> 4) > 9 or (b & 15) > 9:
        return None
    return (b >> 4) * 10 + (b & 15)


def msf(b):
    v = [bcd(x) for x in b]
    if None in v:
        return None
    return (v[0] * 60 + v[1]) * 75 + v[2] - CD_LEAD_IN


def expect_lines(r):
    ker = r.ker
    out = []
    for secret, (sc, ad, tr, n) in enumerate(((0x74B1, 0x7230, 0x7115, 17), (0x74C2, 0x7241, 0x7126, 15))):
        a, b, c = ker(sc, n), ker(ad, n), ker(tr, n)
        for i in range(n):
            out.append(f"stage {secret} {i} {a[i]} {b[i]} {c[i]}")
    for scene in range(95):
        rec = ker(0x74D1 + 5 * scene, 5)
        base = le24(rec) - TRACK_START
        p = le16(rec[3:5])
        steps = []
        for _ in range(256):
            op = ker(p, 1)[0]
            if op == 0xC0:
                p = le16(ker(p + 1, 2))
                continue
            if op == 0:
                steps.append("K0")
                p += 4
            elif op < 0x80:
                off, cnt = ker(p + 1, 2)
                data = r.sectors(base + off, cnt)
                steps.append(f"R:{op}:{cnt}:data/s{base + off:05X}_{cnt:02X}.bin:{len(data)}:{zlib.crc32(data):08X}")
                p += 3
            elif 0x80 <= op <= 0x83:
                steps.append("K" + str({0x80: 2, 0x81: 3, 0x82: 4, 0x83: 5}[op]))
                p += 1
            else:
                break
        out.append(f"scene {scene} {len(steps)}" + "".join(" " + s for s in steps))
    for kind, table, size, count, wide in (("adpcm", 0x7135, 4, 54, False), ("stream", 0x720D, 5, 13, True)):
        for i in range(count):
            rec = ker(table + size * i, size)
            addr, cnt = le24(rec), (le16(rec[3:5]) if wide else rec[3])
            ok = addr >= TRACK_START and addr - TRACK_START + cnt <= r.user_sectors and cnt > 0
            data = r.sectors(addr - TRACK_START, cnt) if ok else b""
            out.append(f"{kind} {i} {cnt if ok else 0} {len(data)} {zlib.crc32(data):08X}")
    data = r.sectors(0x199, 0x20)
    out.append(f"fixed {len(data)} {zlib.crc32(data):08X}")
    cd = "cd"
    for i in range(20):
        rec = ker(0x7250 + 6 * i, 6)
        if rec == bytes(6) or rec[0] == 0xFF:
            cd += f" {i}:-"
            continue
        s, e = msf(rec[0:3]), msf(rec[3:6])
        home = None
        for t in r.audio:
            first = t["file_lba"] + t["index01"]
            if s is not None and first <= s < t["file_lba"] + t["sectors"]:
                home = (t, s - first)
        if home is None or e is None or e < s:
            cd += f" {i}:?"
        else:
            cd += f" {i}:cdda/track{home[0]['num']:02d}.flac:{home[1]}:{e - s}"
    out.append(cd)
    out.append("save " + " ".join(str(b) for b in ker(0x53D4, 3)))
    sine = ker(0x56CF, 256)
    out.append("sine " + " ".join(str(le16(sine[2 * i:2 * i + 2])) for i in range(128)))
    atan = ker(0x58E7, 256)
    out.append("atan " + " ".join(str(b) for b in atan))
    return out, sine, atan


def add(a, b, c):
    s = a + b + c
    return s & 255, s >> 8


def py_multiply(value, word):
    """MultiplyBySineWord (math/trig.c), by its own steps: nine rounds over the multiplier's two bytes."""
    t = [value & 255, value >> 8, 0]
    m = [word & 255, word >> 8]
    p = [0, 0, 0]
    for _ in range(9):
        bit = m[1] & 1
        m[1] >>= 1
        carry = bit
        bit = m[0] & 1
        m[0] = (m[0] >> 1) | (carry << 7)
        if bit:
            c = 0
            for i in range(3):
                p[i], c = add(p[i], t[i], c)
        c0 = t[0] >> 7
        t[0] = (t[0] << 1) & 255
        c1 = t[1] >> 7
        t[1] = ((t[1] << 1) | c0) & 255
        t[2] = ((t[2] << 1) | c1) & 255
    return p[0] | p[1] << 8 | p[2] << 16


def py_scale_sine(sine, angle, value):
    idx = (angle << 1) & 255
    prod = py_multiply(value, sine[idx] | sine[idx + 1] << 8)
    if angle & 0x80:
        p = [prod & 255, prod >> 8 & 255, prod >> 16]
        c = 1
        for i in range(3):
            p[i], c = add(p[i] ^ 255, 0, c)
        prod = p[0] | p[1] << 8 | p[2] << 16
    return prod


def py_first_quadrant(atan, x, y):
    t = [x & 255, x >> 8 & 255, y & 255, y >> 8 & 255]
    counter = t[1] | t[3]
    if counter:
        while True:
            c = t[1] & 1
            t[1] >>= 1
            t[0] = (t[0] >> 1) | (c << 7)
            c = t[3] & 1
            t[3] >>= 1
            t[2] = (t[2] >> 1) | (c << 7)
            counter >>= 1
            if counter == 0:
                break
    counter = t[0] | t[2]
    while counter & 0xF0:
        t[0] >>= 1
        t[2] >>= 1
        counter >>= 1
    return atan[((t[2] << 4) & 255) | t[0]]


def py_from_delta(atan, x, y):
    t = [x & 255, x >> 8 & 255, y & 255, y >> 8 & 255]

    def neg(i):
        t[i], c = add(t[i] ^ 255, 0, 1)
        t[i + 1], _ = add(t[i + 1] ^ 255, 0, c)

    if t[3] & 0x80 == 0:
        if t[1] & 0x80 == 0:
            return py_first_quadrant(atan, *[t[0] | t[1] << 8, t[2] | t[3] << 8])
        neg(0)
        a = py_first_quadrant(atan, t[0] | t[1] << 8, t[2] | t[3] << 8)
        return ((((a - 0x80) & 255) ^ 255) + 2) & 255
    if t[1] & 0x80 == 0:
        neg(2)
        a = py_first_quadrant(atan, t[0] | t[1] << 8, t[2] | t[3] << 8)
        return ((a ^ 255) + 2) & 255
    neg(0)
    neg(2)
    a = py_first_quadrant(atan, t[0] | t[1] << 8, t[2] | t[3] << 8)
    return (a + 0x80) & 255


def py_turn(now, target, step):
    if now == target:
        return now
    if now & 0x80:
        down = False if now < target else ((now - 0x80) & 255) < target
    else:
        down = True if now >= target else ((now + 0x80) & 255) < target
    return (now - step) & 255 if down else (now + step) & 255


def py_random(st):
    r0, r1, r2, r3 = st
    r3, _ = add(r3, r2, 0)
    r2, c = add(r2, r1, 0)
    r3, c = add(r3, r1, c)
    r1, c = add(r1, r0, 0)
    r2, c = add(r2, r0, c)
    r3, c = add(r3, r0, c)
    r0 = (r0 + 1) & 255
    if r0 == 0:
        r1 = (r1 + 1) & 255
        if r1 == 0:
            r2 = (r2 + 1) & 255
            if r2 == 0:
                r3 = (r3 + 1) & 255
    return [r0, r1, r2, r3]


def expect_math(sine, atan):
    values = [0, 1, 0x55, 0xFF, 0x100, 0x1234, 0x7FFF, 0x8001, 0xFFFF]
    deltas = [-32768, -1000, -256, -255, -17, -16, -1, 0, 1, 16, 17, 255, 256, 1000, 32767]
    steps = [1, 3, 0x10, 0x80]
    out = []
    s = 0
    for v in values:
        for w in range(0, 0x600, 7):
            s = mix(s, py_multiply(v, w))
    out.append(f"mul {s:08X}")
    s = 0
    for a in range(256):
        for v in values:
            s = mix(s, py_scale_sine(sine, a, v))
            s = mix(s, py_scale_sine(sine, (a + 0x40) & 255, v))
    out.append(f"scale {s:08X}")
    s = 0
    for a in range(256):
        for v in values:
            s = mix(s, py_scale_sine(sine, (a + 0x40) & 255, v) >> 8 & 0xFFFF)
            s = mix(s, py_scale_sine(sine, a, v) >> 8 & 0xFFFF)
    out.append(f"velocity {s:08X}")
    s = 0
    for x in values:
        for y in values:
            s = mix(s, py_first_quadrant(atan, x, y))
    for x in range(300):
        for y in range(300):
            s = mix(s, py_first_quadrant(atan, x, y))
    out.append(f"quadrant {s:08X}")
    s = 0
    for x in deltas:
        for y in deltas:
            s = mix(s, py_from_delta(atan, x & 0xFFFF, y & 0xFFFF))
            dx, dy = (y - x) & 0xFFFF, (x - y) & 0xFFFF            # angle_between(x, y, y, x)
            s = mix(s, py_from_delta(atan, dx, dy))
            dx, dy = (x - 1 + 0x30) & 0xFFFF, (y - 2 + 0xFFD0) & 0xFFFF   # angle_between_offset(1, 2, x, y, 0x30, 0xFFD0)
            s = mix(s, py_from_delta(atan, dx, dy))
    out.append(f"delta {s:08X}")
    s = 0
    for now in range(256):
        for target in range(256):
            for st in steps:
                s = mix(s, py_turn(now, target, st))
    out.append(f"turn {s:08X}")
    s = 0
    for seed in ([0, 0, 0, 0], [255, 255, 255, 255], [1, 2, 3, 4]):
        st = list(seed)
        for _ in range(400):
            st = py_random(st)
            s = mix(s, st[3])
        for b in st:
            s = mix(s, b)
    out.append(f"random {s:08X}")
    return out


def check_readers(r, assets):
    tmp = tempfile.mkdtemp(prefix="rondo-data-check-")
    exe = os.path.join(tmp, "data_test")
    srcs = [os.path.join(HERE, "data_test.c")]
    for sub in ("data", "math"):
        d = os.path.join(GAME, "src", sub)
        srcs += [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".c")]
    subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O1", "-I",
                    os.path.join(GAME, "src"), "-I", os.path.join(engine(), "include"), "-o", exe] + srcs, check=True)
    got = subprocess.run([exe], capture_output=True, text=True,
                         env=dict(os.environ, DATA_TEST_DIR=assets))
    if got.returncode != 0:
        print("  data_test failed:", got.stderr.strip()[:300])
        shutil.rmtree(tmp)
        return 1, 0
    have = got.stdout.split("\n")
    if have and have[-1] == "":
        have.pop()
    want, sine, atan = expect_lines(r)
    want += expect_math(sine, atan)
    bad = 0
    if len(have) != len(want):
        print(f"  {len(have)} lines from the readers, {len(want)} expected")
        bad += 1
    kinds = {}
    for h, w in zip(have, want):
        k = h.split()[0]
        kinds.setdefault(k, [0, 0])
        kinds[k][0] += 1
        if h != w:
            bad += 1
            kinds[k][1] += 1
            if kinds[k][1] <= 2:
                print(f"  differs ({k}): {h[:150]} | want {w[:150]}")
    readers = ("stage_scene_base stage_adpcm_base stage_cd_track scene_steps scene_read adpcm_sound_sectors "
               "adpcm_sound_read adpcm_stream_sectors adpcm_stream_read adpcm_fixed_read cd_track save_slot_offset "
               "sine_word arctangent_nibbles").split()
    maths = ("multiply_by_sine_word scale_by_sine scale_by_cosine velocity_from_angle angle_of_first_quadrant "
             "angle_from_delta angle_between angle_between_offset turn_angle_toward next_random").split()
    print(f"readers: {len(readers)} data readers and {len(maths)} maths routines; "
          + ", ".join(f"{k} {n - b}/{n}" for k, (n, b) in kinds.items()) + f"; differing lines: {bad}")
    shutil.rmtree(tmp)
    return bad, len(readers) + len(maths)


# ---------------------------------------------------------------------------------------------------------------------
# 3. state
# ---------------------------------------------------------------------------------------------------------------------
DECL = re.compile(r"^\s+([A-Za-z_]\w*)\s+\**(\w+)((?:\[[^\]]*\])*);\s*/\*\s*\$([0-9A-F]{4})\b")


def check_state():
    text = open(os.path.join(GAME, "src", "system", "state.h")).read()
    start = text.index("typedef struct Object {")
    leaves, containers = {}, set()
    for line in text[start:].split("\n"):
        m = DECL.match(line)
        if not m:
            continue
        typ, name, _, addr = m.groups()
        if typ.startswith("uint"):
            leaves.setdefault(name, set()).add(addr)
        else:
            containers.add(name)
    with open(os.path.join(CHECKS, "state_fields.csv")) as f:
        rows = list(csv.DictReader(l for l in f if not l.startswith("#")))
    syms = set()
    with open(os.path.join(TOP, "config", "rondo", "symbols.csv")) as f:
        for row in csv.DictReader(l for l in f if not l.startswith("#")):
            a = int(row["addr"], 16)
            syms.add(a + 0x2000 if row["kind"] == "zp" else a)
    bad = 0
    names, addrs, claimed = {}, set(), {}
    for row in rows:
        last = row["field"].split(".")[-1].replace("[]", "")
        names.setdefault(last, set()).add(row["address"].upper())
        addrs.add(row["address"].upper())
        a, size, count, stride = int(row["address"], 16), int(row["size"]), int(row["count"]), int(row["stride"])
        if a not in syms:
            print(f"  {row['field']}: ${a:04X} is not a name in config/rondo/symbols.csv")
            bad += 1
        for i in range(count):
            for k in range(size):
                key = (row["bank"], a + i * stride + k)
                if key in claimed and claimed[key] != row["field"]:
                    print(f"  {row['field']} and {claimed[key]} both claim ${key[1]:04X}")
                    bad += 1
                claimed[key] = row["field"]
    for name in sorted(set(leaves) | set(names)):
        if name not in leaves:
            print(f"  state_fields.csv has {name}, which state.h does not declare")
            bad += 1
        elif name not in names:
            print(f"  state.h declares {name}, which state_fields.csv does not map")
            bad += 1
        elif names[name] != leaves[name]:
            print(f"  {name}: state.h says {sorted(leaves[name])}, the CSV {sorted(names[name])}")
            bad += 1
    print(f"state: {len(rows)} rows, {len(leaves)} named fields and {len(containers)} records in state.h; problems: {bad}")
    return bad


# ---------------------------------------------------------------------------------------------------------------------
# 4. places and names in game code
# ---------------------------------------------------------------------------------------------------------------------
def code_of(text):
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def game_files():
    for d, _, names in os.walk(os.path.join(GAME, "src")):
        for n in sorted(names):
            if n.endswith((".c", ".h")):
                yield os.path.join(d, n)


FORBIDDEN = [(re.compile(p), what) for p, what in (
    (r"\bcpu\.", "cpu."), (r"\babi_\w*", "abi_"), (r"\b(?:rd8|wr8|RD8|WR8|RDS8|RMW8|INC8|DEC8)\b", "rd8/wr8"),
    (r"\bjsr_push\b", "jsr_push"), (r"\bCALL\(", "CALL("), (r"\bcall_orig\b", "call_orig"), (r"\bgoto\b", "goto"),
    (r"\bMPR[0-7]?\b", "MPR"))]


def check_places():
    places = set()
    for f in os.listdir(os.path.join(GAME, "src", "data")):
        if f.endswith(".c"):
            for m in re.finditer(r"#define\s+\w+\s+(0x[0-9A-Fa-f]+)u?", code_of(open(os.path.join(GAME, "src", "data", f)).read())):
                if int(m.group(1), 16) >= 0x4000:
                    places.add(int(m.group(1), 16))
    with open(os.path.join(HERE, "assets.csv")) as f:
        for row in csv.DictReader(l for l in f if not l.startswith("#")):
            if row["a"].startswith("0x") and int(row["a"], 0) >= 0x4000:
                places.add(int(row["a"], 0))
    place_rx = [(re.compile(r"\bnpce_asset_\w+"), "asset call"),
                (re.compile(r'"(?:data|adpcm|cdda|font)/'), "asset path"),
                (re.compile(r"stages\.csv|boot_resident|s[0-9A-F]{5}_[0-9A-F]{2}"), "asset name")]
    found = []
    nfiles = 0
    for p in game_files():
        nfiles += 1
        code = code_of(open(p, errors="replace").read())
        inside_data = os.sep + "data" + os.sep in p
        for no, line in enumerate(code.split("\n"), 1):
            if not inside_data:
                if "data_internal.h" in line:
                    found.append(f"{p}:{no}: data_internal.h included outside data/")
                for rx, what in place_rx:
                    if rx.search(line) and not line.lstrip().startswith("#include"):   # "data/data.h" is a header, not an asset
                        found.append(f"{p}:{no}: {what}: {line.strip()[:90]}")
                for m in re.finditer(r"\b0[xX]([0-9A-Fa-f]+)[uU]?\b", line):
                    before, after = line[:m.start()], line[m.end():]
                    if re.search(r"[&|^~]\s*$", before) or re.match(r"\s*[&|^]", after):
                        continue                    # a bit mask (a sign test, a flag), not a place
                    if int(m.group(1), 16) in places:
                        found.append(f"{p}:{no}: a disc table's address {m.group(0)}: {line.strip()[:90]}")
            for rx, what in FORBIDDEN:
                if rx.search(line):
                    found.append(f"{p}:{no}: {what}: {line.strip()[:90]}")
    for f in found:
        print("  ", f)
    print(f"places and names: {nfiles} files in native/rondo/src, {len(found)} found")
    return len(found)


# ---------------------------------------------------------------------------------------------------------------------
def plant(assets):
    """a copy of the assets with one byte of the first boot block changed (symlinks for everything else)"""
    tmp = tempfile.mkdtemp(prefix="rondo-data-plant-")
    for d, _, names in os.walk(assets):
        rel = os.path.relpath(d, assets)
        os.makedirs(os.path.join(tmp, rel), exist_ok=True)
        for n in names:
            os.symlink(os.path.abspath(os.path.join(d, n)), os.path.join(tmp, rel, n))
    victim = os.path.join(tmp, "data", "boot_resident_a.bin")
    os.unlink(victim)
    data = bytearray(open(os.path.join(assets, "data", "boot_resident_a.bin"), "rb").read())
    data[0x74B1 - 0x4000] ^= 0xFF           # the first byte of the stage scene table
    open(victim, "wb").write(data)
    print("planted: the first byte of the stage scene table changed in data/boot_resident_a.bin")
    return tmp


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    disc_dir, assets = sys.argv[1], sys.argv[2]
    if not os.path.isfile(os.path.join(assets, "manifest.csv")):
        sys.exit(f"data_check: {assets} holds no manifest.csv: run tools/extract_assets.py first")
    r = Reader(disc_dir)
    tmp = None
    if os.environ.get("PLANT"):
        tmp = assets = plant(assets)
    fails = 0
    bad, _ = check_ranges(r, assets)
    fails += bad
    bad, _ = check_readers(r, assets)
    fails += bad
    fails += check_state()
    fails += check_places()
    if tmp:
        shutil.rmtree(tmp)
    print("data check:", "PASS" if not fails else f"FAIL ({fails})")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
