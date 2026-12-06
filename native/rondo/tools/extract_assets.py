#!/usr/bin/env python3
"""Rondo of Blood's assets, from the user's own disc and System Card, for native/rondo/assets.

    python3 -I native/rondo/tools/extract_assets.py DISC_DIR CARD_IMAGE [--out DIR] [--no-audio]

DISC_DIR is the Redump set (the cue and its 22 tracks, as tools/rondo/disc.py reads it); CARD_IMAGE is the
Super CD-ROM System Card 3.0 (Japan) image. Every input is checked by SHA-1 against the pins in tools/rondo/disc.py
(the disc's tracks and cue, and the card) before a byte of it is used; anything else is refused. Nothing is written
outside --out (default native/rondo/assets, never committed).

Written:
  data/*.bin            the sector ranges tools/assets.csv names, and every read of every scene's op list
  adpcm/*.adpcm         ADPCM sounds, raw (two 4-bit codes a byte, the high four first), by sound number
  cdda/trackNN.flac     the 20 CD audio tracks (01 and 03 to 21), each from its INDEX 01 to the end its CD track table entry gives
  stages.csv            the stages' scenes, ADPCM and CD tracks (StageLoad's tables)
  cdda/tracks.csv       the game's CD track table: entry, start and end, the file, and the start as a frame of it
  font/16.bin, 12.bin   the glyphs of the game's text (tools/strings.csv, and any added by hand in tools/glyphs.csv) from the
                        card's font, in npce/font.h's form (system-card.md 4.8); font/codes.csv says where each code is first seen
  manifest.csv          what each file is and where it came from

Dependencies beyond Python 3's standard library: the FLAC encoder `flac` (the reference encoder, xiph.org), run as
`flac --silent --best`; none is installed on the machine this was written on. --no-audio skips the tracks.

The glyphs are the codes of the strings the game passes to ex_getfnt, read from the disc's string tables named in
tools/strings.csv (docs/rondo/native/INVENTORY.md section 6).
"""
import csv
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))  # the record's own tools, the repository's, not the data's
import disc  # noqa: E402  (PINNED, CARDS, parse_cue, sha1)
from sector import RAW, USER  # noqa: E402

TRACK_START = 0x000F32          # src/rondo/system/disc_load.c: the disc addresses in records, less this
KERNEL_FIRST_SECTOR = 0x43      # docs/rondo/HANDBOOK.md: sector = $43 + (run - $4000) / $800
KERNEL_BASE = 0x4000
KERNEL_END = 0x8000             # the first 16 KB the loader maps at $4000, and the 4 KB after it, in one run
CARD_NAME = "[BIOS] Super CD-ROM System (Japan) (En) (v3.0).pce"
FONT_ROW_STARTS = 0x127E        # card image offset of FontRowStarts ($F27E in the card's bank 0)
FONT16_BASE, FONT12_BASE = 0x10000, 0x30000   # banks 8 and 24 (cards/super-3.0-j/src/font.c, ex_getfnt)
CD_LEAD_IN = 150


def fail(msg):
    print(f"extract_assets: {msg}", file=sys.stderr)
    sys.exit(1)


class Disc:
    """The checked disc: cue, tracks, and reads of track 02's user sectors by number."""

    def __init__(self, folder):
        cue = os.path.join(folder, disc.CUE)
        if not os.path.isfile(cue):
            fail(f"{disc.CUE} is not in {folder}")
        if disc.sha1(cue) != disc.PINNED[disc.CUE]:
            fail(f"{disc.CUE}: SHA-1 is not the Redump set's")
        self.tracks = disc.parse_cue(cue)
        self.cdda_ends = {}                 # track number: the lengths (sectors) the CD track table plays it for (do_cdda)
        if len(self.tracks) != 22:
            fail(f"the cue has {len(self.tracks)} tracks, not 22")
        lba = 0
        for t in self.tracks:
            t["path"] = os.path.join(folder, t["file"])
            if not os.path.isfile(t["path"]):
                fail(f"{t['file']} is missing")
            t["file_lba"] = lba
            t["sectors"] = os.path.getsize(t["path"]) // RAW
            t["index01"] = t["index"].get(1, 0)
            lba += t["sectors"]
        self.checked = set()

    def check(self, num):
        t = self.tracks[num - 1]
        key = f"Track {num:02d}"
        if num not in self.checked:
            if disc.sha1(t["path"]) != disc.PINNED[key]:
                fail(f"{t['file']}: SHA-1 is not the Redump set's ({key})")
            self.checked.add(num)
        return t

    def data(self):
        t = self.check(2)
        if t["mode"] != "MODE1/2352":
            fail("track 02 is not MODE1/2352")
        start = t["file_lba"] + t["index01"]
        if start != TRACK_START:
            fail(f"track 02's first user sector is at disc address {start:#x}, the record's is {TRACK_START:#x}")
        self.f2 = open(t["path"], "rb")
        self.user_sectors = t["sectors"] - t["index01"]

    def sector(self, n):
        if not 0 <= n < self.user_sectors:
            fail(f"user sector {n:#x} is outside track 02 ({self.user_sectors:#x} sectors)")
        self.f2.seek((self.tracks[1]["index01"] + n) * RAW + 16)
        return self.f2.read(USER)

    def read(self, offset, length):
        """Bytes from track 02's user data by byte offset."""
        out = bytearray()
        while length > 0:
            n, o = divmod(offset, USER)
            take = min(length, USER - o)
            out += self.sector(n)[o:o + take]
            offset += take
            length -= take
        return bytes(out)

    def sectors(self, first, count):
        return b"".join(self.sector(first + i) for i in range(count))

    def kernel(self, ram, length):
        """Bytes of the kernel's resident run at a RAM address."""
        if ram < KERNEL_BASE or ram + length > KERNEL_END:
            fail(f"{ram:#x}+{length:#x} is not in the kernel's resident bytes")
        return self.read(KERNEL_FIRST_SECTOR * USER + ram - KERNEL_BASE, length)


def le24(b):
    return b[0] | b[1] << 8 | b[2] << 16


def user_sector(addr):
    """A record's disc address as a user sector of track 02."""
    n = addr - TRACK_START
    if n < 0:
        fail(f"disc address {addr:#x} is before track 02")
    return n


def parse_int(s):
    return int(s, 0)


def read_rows(path):
    with open(path, newline="") as f:
        lines = [l for l in f if not l.startswith("#")]
    return list(csv.DictReader(lines))


class Out:
    def __init__(self, root):
        self.root = root
        self.rows = []
        self.written = {}

    def put(self, rel, data, what, source):
        p = os.path.join(self.root, rel)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        if self.written.get(rel) == data:
            return
        if rel in self.written:
            fail(f"{rel} written twice with different bytes")
        with open(p, "wb") as f:
            f.write(data)
        self.written[rel] = data
        self.rows.append((rel, len(data), what, source))


def do_sectors(d, out, row):
    first, count = parse_int(row["a"]), parse_int(row["b"])
    out.put(f"data/{row['name']}.bin", d.sectors(first, count), f"{count} sectors from {first:#x}", row["source"])


def scene_ops(d, ptr, scene, dests):
    """The reads of a scene's op list (src/rondo/system/disc_load.c scene_ops): (op, offset, count) until an op it
    does not know; $C0 goes to the address its next two bytes give."""
    reads, seen = [], set()
    while True:
        if ptr in seen:
            fail(f"scene {scene:#x}: the op list loops at {ptr:#x}")
        seen.add(ptr)
        b = d.kernel(ptr, 3)
        op = b[0]
        if op == 0:
            ptr += 4
        elif op < 0x80:
            reads.append((op, b[1], b[2]))
            ptr += 3
        elif op == 0xC0:
            ptr = b[1] | b[2] << 8
        elif op in (0x80, 0x81, 0x82, 0x83):
            ptr += 1
        else:
            return reads


def do_scenes(d, out, row, dests):
    table, n, size = parse_int(row["a"]), parse_int(row["b"]), parse_int(row["c"])
    recs = d.kernel(table, n * size)
    for scene in range(n):
        r = recs[scene * size:(scene + 1) * size]
        base = user_sector(le24(r))
        for k, (op, off, count) in enumerate(scene_ops(d, r[3] | r[4] << 8, scene, dests)):
            first = base + off
            if op not in dests:
                fail(f"scene {scene:#x}: op {op:#x} has no destination in SceneReadDestinations")
            dest = dests[op]
            out.put(f"data/s{first:05X}_{count:02X}.bin", d.sectors(first, count),
                    f"scene {scene:#04x} read {k}: op {op:#x}, {count} sectors from {first:#x}, to ${dest:04X}",
                    row["source"])
            out.rows.append((f"scene {scene:#04x} read {k}", count, f"s{first:05X}_{count:02X}.bin to ${dest:04X}", row["source"]))


def do_adpcm(d, out, row):
    table, n, size = parse_int(row["a"]), parse_int(row["b"]), parse_int(row["c"])
    recs = d.kernel(table, n * size)
    skipped = 0
    for i in range(n):
        r = recs[i * size:(i + 1) * size]
        addr, count = le24(r), r[3]
        if addr < TRACK_START or addr - TRACK_START + count > d.user_sectors or count == 0:
            fail(f"{row['name']} record {i:#x} ({addr:#x}, {count} sectors) names no sectors of track 02: the table's size in assets.csv is wrong")
        first = user_sector(addr)
        out.put(f"adpcm/{row['name']}.{i:02x}.adpcm", d.sectors(first, count), f"sound {i:#x}: {count} sectors from {first:#x}", row["source"])
    print(f"{row['name']}: all {n} records name sectors on track 02")


def do_stream(d, out, row):
    table, n, size = parse_int(row["a"]), parse_int(row["b"]), parse_int(row["c"])
    recs = d.kernel(table, n * size)
    skipped = 0
    for i in range(n):
        r = recs[i * size:(i + 1) * size]
        addr, count = le24(r), r[3] | r[4] << 8     # _AL, _AH, _BL 0: the card's ad_cplay count, low first
        if addr < TRACK_START or addr - TRACK_START + count > d.user_sectors or count == 0:
            fail(f"{row['name']} record {i:#x} ({addr:#x}, {count} sectors) names no sectors of track 02: the table's size in assets.csv is wrong")
        first = user_sector(addr)
        out.put(f"adpcm/{row['name']}.{i:02x}.adpcm", d.sectors(first, count), f"stream sound {i:#x}: {count} sectors from {first:#x}", row["source"])
    print(f"{row['name']}: all {n} records name sectors on track 02")


def bcd(b):
    if (b >> 4) > 9 or (b & 15) > 9:
        fail(f"the CD track table holds {b:#x}, not BCD")
    return (b >> 4) * 10 + (b & 15)


def msf_lba(b):
    return (bcd(b[0]) * 60 + bcd(b[1])) * 75 + bcd(b[2]) - CD_LEAD_IN


def do_cdda(d, out, row):
    table, n, size = parse_int(row["a"]), parse_int(row["b"]), parse_int(row["c"])
    recs = d.kernel(table, n * size)
    lines = ["entry,start_lba,end_lba,track,file,start_frame_in_file"]
    audio = [t for t in d.tracks if t["mode"] != "MODE1/2352"]
    if len(audio) != 20:
        fail(f"{len(audio)} audio tracks, not 20")
    for i in range(n):
        r = recs[i * size:(i + 1) * size]
        if r == bytes(size) or r[0] == 0xFF:
            lines.append(f"{i},,,,,")
            continue
        s, e = msf_lba(r[0:3]), msf_lba(r[3:6])
        home = None
        for t in audio:
            first = t["file_lba"] + t["index01"]
            if first <= s < t["file_lba"] + t["sectors"]:
                home = (t, s - first)
        if home is None:
            fail(f"CD track entry {i}: start {s} is on no audio track")
        t, frame = home
        lines.append(f"{i},{s},{e},{t['num']:02d},track{t['num']:02d}.flac,{frame}")
        # where the drive stops (CdPlayOnce) or seeks back from (CdPlayRepeat): the entry's end, which do_flac makes the file's
        # end, since the player plays a file to its end (track 03's file holds 7 sectors past its entry)
        if frame == 0:
            d.cdda_ends.setdefault(t["num"], set()).add(e - s)
    out.put("cdda/tracks.csv", ("\n".join(lines) + "\n").encode(), "the game's CD track table", row["source"])


def do_stages(d, out, row):
    """Which scenes, ADPCM sound and CD track each stage loads (StageLoad, src/rondo/system/stage_load.c): the first
    scene is the table's byte plus the character's number, the second the table's byte plus 2."""
    lines = ["stage,secret,scene_first_base,scene_second,adpcm_base,cd_track"]
    for secret, (sc, ad, tr, n) in ((0, (0x74B1, 0x7230, 0x7115, 17)), (1, (0x74C2, 0x7241, 0x7126, 15))):
        sb, ab, tb = d.kernel(sc, n), d.kernel(ad, n), d.kernel(tr, n)
        for i in range(n):
            lines.append(f"{i},{secret},{sb[i]},{(sb[i] + 2) & 0xFF},{ab[i]},{tb[i]}")
    out.put("stages.csv", ("\n".join(lines) + "\n").encode(), "the stages' scenes, ADPCM and CD tracks", row["source"])


def do_flac(d, out_root, no_audio):
    audio = [t for t in d.tracks if t["mode"] != "MODE1/2352"]
    if no_audio:
        print("audio skipped (--no-audio)")
        return
    flac = shutil.which("flac")
    if not flac:
        fail("the FLAC encoder `flac` (xiph.org) is not installed; install it or give --no-audio")
    os.makedirs(os.path.join(out_root, "cdda"), exist_ok=True)
    for t in audio:
        d.check(t["num"])
        dest = os.path.join(out_root, "cdda", f"track{t['num']:02d}.flac")
        # raw CD audio (16-bit signed little endian, stereo, 44,100 a second) from INDEX 01 to the file's end
        p = subprocess.Popen([flac, "--silent", "--best", "--force", "--endian=little", "--channels=2", "--bps=16",
                              "--sample-rate=44100", "--sign=signed", "--force-raw-format", "-o", dest, "-"],
                             stdin=subprocess.PIPE)
        ends = d.cdda_ends.get(t["num"], set())
        if len(ends) > 1:
            fail(f"track {t['num']:02d}: the CD track table ends it in {len(ends)} places")
        left = (min(ends) if ends else t["sectors"] - t["index01"]) * RAW
        with open(t["path"], "rb") as f:
            f.seek(t["index01"] * RAW)
            while left > 0:
                chunk = f.read(min(RAW * 1024, left))
                if not chunk:
                    break
                p.stdin.write(chunk)
                left -= len(chunk)
        p.stdin.close()
        if p.wait() != 0:
            fail(f"flac failed on track {t['num']:02d}")
        print(f"cdda/track{t['num']:02d}.flac")


def sjis_index(code, row_starts):
    """The glyph number of a Shift-JIS code, as cards/super-3.0-j/src/font.c sjis_to_font_index; None if refused."""
    hi, lo = code >> 8, code & 0xFF
    a = (hi - 0x81) & 0xFF
    if a >= 0x6F:
        return None
    if a >= 0x1F:
        if a < 0x3F:
            return None
        a -= 0x40
    row = ((a << 1) + 0x21) & 0xFF
    t = (lo - 0x40) & 0xFF
    if t >= 0xBD or t == 0x3F:
        return None
    if t < 0x3F:
        t += 1
    if t >= 0x5F:
        row += 1
        col = (t - 0x3E) & 0xFF
    else:
        col = (t + 0x20) & 0xFF
    if row == 0x23:
        if col >= 0x61:
            col -= 6
        if col >= 0x41:
            col -= 7
        col = (col - 0x0F) & 0xFF
    elif row == 0x26:
        if col >= 0x41:
            col -= 8
    elif row == 0x27:
        if col >= 0x51:
            col -= 0x0F
    elif row >= 0x28:
        if row < 0x30 or row >= 0x50:
            return None
        row -= 8
    y = (row - 0x21) & 0xFF            # the card's y is this doubled, a byte offset into FontRowStarts' words: one word a row
    if y >= len(row_starts):
        return None
    return ((col - 0x21) & 0xFF) + row_starts[y]


def glyph16(card, idx):
    o = FONT16_BASE + idx * 32
    return card[o:o + 32]


def glyph12(card, idx):
    """ex_getfnt's 12-dot form: 18 bytes (two rows of 12 dots in three) expanded to 16 rows of two bytes."""
    o = FONT12_BASE + idx * 18
    g = card[o:o + 18]
    out = bytearray()
    for i in range(0, 18, 3):
        f, m, l = g[i], g[i + 1], g[i + 2]
        out += bytes([f, m & 0xF0, ((m << 4) | (l >> 4)) & 0xFF, (l << 4) & 0xF0])
    out += bytes(8)
    return bytes(out)


def read_text_codes(d, row):
    """The Shift-JIS codes the game's text of one table passes to ex_getfnt (docs/rondo/native/INVENTORY.md section 6).
    Returns (size, [(code, where)]). The table is the word pointers that end where the first string begins."""
    sec, off, run = parse_int(row["sector"]), parse_int(row["offset"]), parse_int(row["run"])
    table, fmt, size = parse_int(row["table"]), row["format"], int(row["size"])
    base = sec * USER + off - run          # a RAM address in the anchor routine's overlay -> a byte of track 02

    def at(addr, n):
        return d.read(base + addr, n)

    first = struct.unpack("<H", at(table, 2))[0]
    if row["entries"] != "-":
        n = parse_int(row["entries"])       # the code gives the count: the pointers need not end where the first string begins
        first = table + 2 * n
    else:
        span = first - table
        if span <= 0 or span > 0x200 or span % 2 > 0:
            fail(f"strings {row['name']}: the table at {table:#x} does not end where the first string, {first:#x}, begins")
        n = span // 2
    ptrs = [struct.unpack("<H", at(table + 2 * i, 2))[0] for i in range(n)]
    out = []
    for i, p in enumerate(ptrs):
        if not first <= p < table + 0x800:   # a pointer to a string past the table, in the overlay's sector
            fail(f"strings {row['name']}: pointer {i} is {p:#x}, outside the overlay's sector")
        b = at(p, 192)
        where = f"{row['name']}[{i}]"
        if fmt == "reveal":
            q, skip = 1, False
        elif fmt == "text":
            q, skip = 4, False
        elif fmt == "scene":
            q, skip = 2, bool(b[1] & 0x80)       # bit 7 of the attribute: drawn from the overlay's patterns instead
        elif fmt == "pairs":
            q, skip = 0, False
        else:
            fail(f"strings {row['name']}: unknown format {fmt}")
        if skip:
            continue
        g = 0
        while q + 1 < len(b) and b[q] != 0:
            hi, lo = b[q], b[q + 1]
            q += 2
            if fmt == "text":
                # DrawGlyphPair (src/rondo/menu/glyph_text.c): the first of a pair from its table when the high byte
                # is $9C; the second from one of three tables for $9CC9, $9C72 and $E081
                if g % 2 == 0 and hi == 0x9C:
                    g += 1
                    continue
                if g % 2 == 1 and (hi, lo) in ((0x9C, 0xC9), (0x9C, 0x72), (0xE0, 0x81)):
                    g += 1
                    continue
            if fmt == "scene" and hi == 0xE0:    # TEXT_BLANK_CODE: the blank glyph, not the font's
                g += 1
                continue
            out.append(((hi << 8) | lo, where))
            g += 1
        else:
            if q + 1 >= len(b):
                fail(f"strings {row['name']}: {where} does not end within 192 bytes")
    return size, out


def do_font(card, out, path, d, strings_path):
    row_starts = [struct.unpack_from("<H", card, FONT_ROW_STARTS + 2 * i)[0] for i in range(39)]
    want = {16: set(), 12: set()}
    found = {}
    for r in read_rows(strings_path):
        size, codes = read_text_codes(d, r)
        print(f"strings {r['name']}: {len(codes)} glyph codes, {len({c for c, _ in codes})} distinct ({size} dots)")
        for c, where in codes:
            want[size].add(c)
            found.setdefault((size, c), where)
    if os.path.isfile(path):
        for r in read_rows(path):       # codes added by hand, none expected
            want[int(r["size"])].add(int(r["code"], 16))
            found.setdefault((int(r["size"]), int(r["code"], 16)), "glyphs.csv")
    else:
        fail(f"{path} is missing")
    # A code the card's own rules refuse (sjis_to_font_index, ex_getfnt answering A 1) is a code the original asked for and
    # got no glyph for: the game's data holds it (banner_093a[1] has $0909, $0920, $131F and $77BE). It is listed with
    # status refused and given no glyph, so npce_font_glyph answers 0 as ex_getfnt answered 1.
    refused = {sz: {c for c in want[sz] if found[(sz, c)] != "glyphs.csv" and sjis_index(c, row_starts) is None} for sz in want}
    for sz in (16, 12):
        for c in sorted(refused[sz]):
            print(f"refused by the card's font ({sz} dots): {c:04X}, first seen {found[(sz, c)]}")
    out.put("font/codes.csv", ("size,code,first_seen,status\n" + "".join(
        f"{sz},{c:04X},{found[(sz, c)]},{'refused' if c in refused[sz] else 'packaged'}\n" for sz, c in sorted(found))).encode(),
            "the codes of the fonts, and which the card refuses", "tools/strings.csv")
    for size, make in ((16, glyph16), (12, glyph12)):
        codes = sorted(want[size] - refused[size])
        body = b""
        for c in codes:
            idx = sjis_index(c, row_starts)
            if idx is None:
                fail(f"{size}-dot glyph {c:04X} (first seen {found.get((size, c))}): the card's font has no such code")
            body += make(card, idx)
        out.put(f"font/{size}.bin", struct.pack("<H", len(codes)) + b"".join(struct.pack("<H", c) for c in codes) + body,
                f"{len(codes)} glyphs of {size} dots", "decision 5; tools/strings.csv, tools/glyphs.csv")
        print(f"font/{size}.bin: {len(codes)} glyphs, {len(refused[size])} codes refused")


def npce_root():
    """The nativepce checkout: NPCE_ROOT, else a nativepce folder beside this checkout or one above it."""
    if os.environ.get("NPCE_ROOT"):
        return os.environ["NPCE_ROOT"]
    d = TOP
    while d != os.path.dirname(d):
        c = os.path.join(os.path.dirname(d), "nativepce")
        if os.path.isfile(os.path.join(c, "include", "npce", "npce.h")):
            return c
        d = os.path.dirname(d)
    fail("set NPCE_ROOT to the nativepce checkout (tools/tablegen includes its npce.h)")


def do_tables(assets_dir, gen_dir):
    """The game's tables as typed C (tools/tablegen/tablegen.h): the generator built for this machine with CC (default cc) and
    run on the assets just written; it writes gen/, which the game's build compiles. Nothing in gen/ is committed."""
    tg = os.path.join(HERE, "tablegen")
    srcs = sorted(os.path.join(tg, f) for f in os.listdir(tg) if f.endswith(".c"))
    srcs += sorted(os.path.join(tg, "read", "data", f) for f in os.listdir(os.path.join(tg, "read", "data")) if f.endswith(".c"))
    build = os.path.join(TOP, "build", "tablegen")
    os.makedirs(build, exist_ok=True)
    exe = os.path.join(build, "tablegen")
    subprocess.run([os.environ.get("CC", "cc"), "-std=gnu11", "-Wall", "-Wextra", "-Werror", "-O1", "-I", tg, "-I",
                    os.path.join(tg, "read"), "-I", os.path.join(npce_root(), "include"), "-o", exe] + srcs, check=True)
    if os.path.isdir(gen_dir):
        shutil.rmtree(gen_dir)
    os.makedirs(gen_dir)
    subprocess.run([exe, assets_dir, gen_dir], check=True, timeout=600)
    print(f"{len(os.listdir(gen_dir))} table files in {gen_dir}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    flags = [a for a in sys.argv[1:] if a.startswith("--")]
    out_dir = os.path.join(TOP, "native", "rondo", "assets")
    if "--out" in flags:
        i = sys.argv.index("--out")
        out_dir = sys.argv[i + 1]
        args.remove(out_dir)
        flags.remove("--out")
    if len(args) != 2 or any(f not in ("--no-audio",) for f in flags):
        print(__doc__)
        return 2
    folder, card_path = args
    if not os.path.isfile(card_path):
        fail(f"{card_path} is not a file")
    want = dict(disc.CARDS)[CARD_NAME][1]
    if disc.sha1(card_path) != want:
        fail(f"{card_path}: SHA-1 is not the Super CD-ROM System Card 3.0 (Japan)'s ({want})")
    card = open(card_path, "rb").read()
    d = Disc(folder)
    d.data()
    out = Out(out_dir)
    rows = read_rows(os.path.join(HERE, "assets.csv"))
    dests = {}
    for r in rows:
        if r["kind"] == "reads":
            t = d.kernel(parse_int(r["a"]), parse_int(r["b"]) * parse_int(r["c"]))
            dests = {i: t[2 * i] | t[2 * i + 1] << 8 for i in range(parse_int(r["b"]))}
    kinds = {"sectors": lambda r: do_sectors(d, out, r), "scenes": lambda r: do_scenes(d, out, r, dests),
             "adpcm": lambda r: do_adpcm(d, out, r), "stream": lambda r: do_stream(d, out, r),
             "cdda": lambda r: do_cdda(d, out, r), "stages": lambda r: do_stages(d, out, r), "reads": lambda r: None}
    for r in rows:
        if r["kind"] not in kinds:
            fail(f"assets.csv: unknown kind {r['kind']}")
        kinds[r["kind"]](r)
    do_flac(d, out_dir, "--no-audio" in flags)
    do_font(card, out, os.path.join(HERE, "glyphs.csv"), d, os.path.join(HERE, "strings.csv"))
    with open(os.path.join(out_dir, "manifest.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["file", "bytes", "what", "source"])
        w.writerows(out.rows)
    print(f"{len(out.rows)} manifest rows in {out_dir}")
    do_tables(out_dir, os.path.join(TOP, "native", "rondo", "gen"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
