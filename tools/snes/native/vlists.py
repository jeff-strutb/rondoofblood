"""vlists.py -- the VRAM lists of stage 0, run at build time: what each list writes, as the SNES's data.

Used by ncart.py. A VRAM list (vram_update.s VramListRun, the C's vram_list and vram_commands) is a run of entries,
each mapping a bank pair at MPR5-6 (the list's bank byte plus zRamBaseBank) and writing words to the VDC from a
pointer under them: counted blocks of sixteen words (CopyWordsToVdc), or a stream of commands (counted words, a
word repeated, pairs of a byte and a fixed high byte, a new write address). Everything a list reads is the disc's
bytes in banks the game never writes, so its output is fixed when the cart is built. The lists stage 0 runs:

  - the scene loads' overlay calls (LoadSceneScript ops $80-$83: SceneCallOverlay, the overlay's entry 2, a list
    from SceneCallTable), each run over the memory as the scene's earlier ops leave it;
  - the frame overlay's list channels (RunListChannel0251 kind 2 and kind 1's sequences, VramListFromIndex): lists
    by number, below $80 from the table at OverlayListChannelSeqs+2 ($9802), from $80 from VramListFromTableC's
    table at $901F, read in the stage's memory (native.py, stage_memory).

What a list writes becomes, by where it lands in the PC Engine's VRAM (REGIONS, from what stage 0 shows there):
BAT words (tilemap entries, converted here to SNES BG1 entries and written into BG1's map by map.s MapPut), background tiles (the
PC Engine's 4bpp tile format is the SNES's: the words as they are, DMA'd to the same word address), and sprite
cells (16 x 16, four planes of sixteen rows: converted to four SNES 8 x 8 tiles, kept in ROM in quad rows (quad_rows);
the cell table CellSrc points at each one's top half and the sprite writer's cell allocator uploads them, sprites.s).

The list's own RAM writes (zp $08-$0A, $11-$13, $16-$17: its counters, flag, pointer and write address as it
leaves them) and its exit registers (Y, whether X ends 0, V) are worked out here and kept with the list, so the
native routine leaves the game's RAM as the original does.

Blob layout (ROM from BLOB_ROM, SNES bank BLOB_BANK on; vlists.inc names the tables):
  VlT2[n]     3 bytes: list n < $80's descriptor (0: no list there; the native routine stops)
  VlTC[n]     3 bytes: list $80 + n's descriptor
  VlScene[s]  3 bytes: scene s's record: a count of lists ($80: its calls not built), zTemp00-01 and zTemp08-09 as
              LoadSceneScript leaves them, the end op, zProduct1-2 (the last call's list) and whether it is written, then
              the lists' descriptor addresses (3 bytes each), in order
  descriptor: count of ops; mask (bit i: zp DESC_ZP[i] written); the 8 values; Y; X zero (1) or kept (0); V ($40);
              then each op: kind (0 BAT, 1 tiles, 2 cells), address (2: the VRAM word address, or the first cell),
              length (2: words, or cells), source (3)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SNES = os.path.dirname(HERE)
TOP = os.path.dirname(os.path.dirname(SNES))
sys.path.insert(0, SNES)
sys.path.insert(0, os.path.join(TOP, "tools", "rondo"))
import codemap  # noqa: E402

BASE = codemap.BASE
BLOB_ROM = 0x100000                  # ROM offset of the blob: SNES $D0:0000 on
BLOB_BANK = 0xD0
# where stage 0's VRAM holds what (PC Engine word addresses): the BAT is 64 x 64 (ex_scrsiz 5); the stage's blocks
# (CopyTileBlockToVram's 32 blocks in bank base+$0B) use tiles $110-$1E8 and the scene's list loads tiles $110-$1FF at
# $1100; the sprite table uses cells from word $2340 to $6600 (pcesnap's snapshots, build/snes/census/s0snap) and
# the lists load $2000-$7FFF in whole cells
REGIONS = [(0x0000, 0x1000, 0), (0x1000, 0x2000, 1), (0x2000, 0x8000, 2)]
DESC_ZP = [0x08, 0x09, 0x0A, 0x11, 0x12, 0x13, 0x16, 0x17]
OVERLAY_SEQS = 0x9800                 # OverlayListChannelSeqs: kind 1's sequences, then (+2) the list table
TABLE_C = 0x901F                      # VramListFromTableC's table (lists from $80)
FRAME_MPR = [None, codemap.WORK, BASE + 1, BASE + 2, BASE + 4, BASE + 7, BASE + 12, codemap.CARD_ROM]


class ListError(Exception):
    pass


def adc(a, b, c):
    r = a + b + c
    v = ((a ^ r) & (b ^ r) & 0x80) != 0
    return r & 0xFF, r >> 8, v


class Run:
    """One VRAM list run as VramListRun runs it: the words it writes, in order, and the RAM it leaves."""

    def __init__(self, disc, mem, mpr, head):
        self.disc, self.mem = disc, mem
        self.mpr = list(mpr)
        self.writes = []              # (word address, [words])
        self.zp = {}
        self.v = None
        self.xzero = False
        self.run(head)

    def rd(self, a, mpr=None):
        a &= 0xFFFF
        pb = (mpr or self.mpr)[a >> 13]
        if pb is None or a < 0x2000:
            raise ListError("a read at %04X outside the mapped banks" % a)
        d = self.mem.at(pb, a & 0x1FFF)
        if d < 0:
            raise ListError("a read at %04X (bank %02X) holds no disc byte" % (a, pb))
        return self.disc.buf[d]

    def out(self, va, ws):
        if not ws:
            return
        if va + len(ws) > 0x8000:
            raise ListError("a write past the VRAM's end: %04X + %d" % (va, len(ws)))
        self.writes.append((va, ws))

    def run(self, head):
        y = 0
        for _ in range(64):
            b = self.rd(head + y)
            if b == 0xFF:
                self.zp["y"] = y
                return
            # the idle flag (zp $2F) is only ever written zero (KernelStart's clear): bank 0 stays, $28-$2F go down $18
            if 0x28 <= b < 0x30:
                b -= 0x18
            self.mpr[5], self.mpr[6] = (b + BASE) & 0xFF, (b + BASE + 1) & 0xFF
            y = (y + 1) & 0xFF
            flag = self.rd(head + y)
            y = (y + 1) & 0xFF
            self.zp[0x11] = flag
            lo = self.rd(head + y)
            y = (y + 1) & 0xFF
            hi = self.rd(head + y)
            y = (y + 1) & 0xFF
            self.zp[0x16], self.zp[0x17] = lo, hi
            va = lo | hi << 8
            p_lo = self.rd(head + y)
            y = (y + 1) & 0xFF
            p_hi = self.rd(head + y)
            y = (y + 1) & 0xFF
            self.zp[0x12], self.zp[0x13] = p_lo, p_hi
            if flag & 0x80:
                n = self.rd(head + y) or 256
                y = (y + 1) & 0xFF
                self.copy_words(va, n)
            else:
                self.commands(va, flag)
        raise ListError("no end within 64 entries")

    def copy_words(self, va, n):
        """CopyWordsToVdc: n blocks of sixteen words from the pointer, the pointer moving $20 a block."""
        ws = []
        for _ in range(n):
            p = self.zp[0x12] | self.zp[0x13] << 8
            for i in range(16):
                ws.append(self.rd(p + 2 * i) | self.rd(p + 2 * i + 1) << 8)
            r, c, _ = adc(0x20, self.zp[0x12], 0)
            self.zp[0x12] = r
            self.zp[0x13], c, self.v = adc(0, self.zp[0x13], c)
        self.xzero = True
        self.out(va, ws)

    def commands(self, va, flag):
        """VramCommandsFetch's loop, from the pointer: until $FF."""
        cur, ws = va, []
        for _ in range(4096):
            p = self.zp[0x12] | self.zp[0x13] << 8
            c = self.rd(p)
            if c == 0xFF:
                break
            if c == 0x00:                       # pairs: a count, a fixed high byte, the low bytes
                n = self.rd(p + 1)
                hi = self.rd(p + 2)
                self.zp[0x09] = hi
                cnt = n or 256
                y = 2
                for _ in range(cnt):
                    y = (y + 1) & 0xFF
                    ws.append(self.rd(p + y) | hi << 8)
                self.zp[0x08] = 0
            elif c < 0x80:                      # repeat: a count, the word
                w = self.rd(p + 1) | self.rd(p + 2) << 8
                self.zp[0x08], self.zp[0x09], self.zp[0x0A] = 0, w & 0xFF, w >> 8
                ws += [w] * c
                y = 2
            elif c == 0xFE:                     # the write address: the last one set plus two bytes
                self.out(cur, ws)
                ws = []
                lo, cc, _ = adc(self.rd(p + 1), self.zp[0x16], 0)
                hi, _, _ = adc(self.rd(p + 2), self.zp[0x17], cc)
                if not flag & 1:
                    hi &= 0x0F
                cur = lo | hi << 8
                y = 2
            elif c == 0xFD:                     # the write address and its kept copy set
                self.out(cur, ws)
                ws = []
                self.zp[0x16], self.zp[0x17] = self.rd(p + 1), self.rd(p + 2)
                cur = self.zp[0x16] | self.zp[0x17] << 8
                y = 2
            else:                               # counted words
                n = c & 0x7F
                if n == 0:
                    raise ListError("a counted-words command of 0 ($80): 256 words, Y wraps")
                y = 0
                for _ in range(n):
                    w = self.rd(p + y + 1) | self.rd(p + y + 2) << 8
                    ws.append(w)
                    y += 2
                self.zp[0x08] = 0
            # VramCommandsNext: the pointer past the command's last byte (Y)
            r, cc, _ = adc((y + 1) & 0xFF, self.zp[0x12], 0)
            self.zp[0x12] = r
            if cc:
                self.zp[0x13] = (self.zp[0x13] + 1) & 0xFF
            _, _, self.v = adc((y + 1) & 0xFF, p & 0xFF, 0)
        else:
            raise ListError("a command stream with no end")
        self.out(cur, ws)


def cell_tiles(words):
    """A sprite cell (64 words: planes 0-3, sixteen rows each, bit 15 the leftmost pixel) as the SNES's four 8 x 8
    4bpp tiles: the top two (left, right: 64 bytes, one OAM tile row), then the bottom two."""
    out = bytearray()
    for ty in (0, 1):
        for tx in (0, 1):
            t = bytearray(32)
            for r in range(8):
                for k in range(4):
                    w = words[16 * k + 8 * ty + r]
                    v = (w >> 8) & 0xFF if tx == 0 else w & 0xFF
                    t[(k >> 1) * 16 + 2 * r + (k & 1)] = v
            out += t
    return bytes(out)


def quad_rows(first, cells):
    """Cells first.. (each the SNES's four tiles, cell_tiles) in groups of four by cell number, as a 32 x 32 object's
    rows lie in VRAM (sprites.s: a quad of slots holds cells c..c+3, c a multiple of four): for each group, cells 0 and
    1's top halves (64 bytes each), their bottom halves, cells 2 and 3's top halves, their bottom halves; 512 bytes
    a group, the cells the list does not write left zero. A whole quad goes up in four transfers of 128 bytes, a lone
    cell in two of 64 (its top half, and 128 bytes on its bottom half); the op's source is the first cell's group."""
    g0, g1 = first >> 2, (first + len(cells) - 1) >> 2
    out = bytearray(512 * (g1 - g0 + 1))
    for i, t in enumerate(cells):
        c = first + i
        at = 512 * ((c >> 2) - g0) + 128 * (c & 2) + 64 * (c & 1)
        out[at:at + 64] = t[:64]
        out[at + 128:at + 192] = t[64:]
    return bytes(out)


class Blob:
    def __init__(self):
        self.b = bytearray()

    def addr(self, off):
        return ((BLOB_BANK + (off >> 16)) << 16) | (off & 0xFFFF)

    def put(self, data, align=1, whole=False):
        """data at the next offset (aligned); with whole, not across a 64 KB bank (a DMA's source)."""
        while len(self.b) % align:
            self.b.append(0)
        if whole and (len(self.b) & 0xFFFF) + len(data) > 0x10000:
            self.b += bytes(0x10000 - (len(self.b) & 0xFFFF))
        off = len(self.b)
        self.b += data
        return self.addr(off)

    def reserve(self, n):
        off = len(self.b)
        self.b += bytes(n)
        return off

    def poke24(self, off, v):
        self.b[off:off + 3] = v.to_bytes(3, "little")


def ops_of(run, blob):
    """The list's writes as ops: (kind, address, length, source)."""
    ops = []
    for va, ws in run.writes:
        at = 0
        while at < len(ws):
            a = va + at
            lo, hi, kind = next(r for r in REGIONS if r[0] <= a < r[1])
            n = min(len(ws) - at, hi - a)
            part = ws[at:at + n]
            if kind == 2:
                if a % 64 or n % 64:
                    raise ListError("a sprite cell written in part: %04X + %d" % (a, n))
                cells = [cell_tiles(part[64 * i:64 * i + 64]) for i in range(n // 64)]
                ops.append((2, a // 64, n // 64, blob.put(quad_rows(a // 64, cells), 128, True)))
            else:
                if kind == 0:
                    # a BAT entry (tile in bits 0-11, palette in 12-15) as the SNES's BG1 entry: tile - $100 in
                    # bits 0-9 (the background's cells $100-$4FF are BG1's 1,024), palette AND 7 in bits 10-12
                    part = [(((w & 0xFFF) - 0x100) & 0x3FF) | (((w >> 12) & 7) << 10) for w in part]
                data = b"".join(w.to_bytes(2, "little") for w in part)
                ops.append((kind, a, n, blob.put(data, 2, True)))
            at += n
    return ops


def descriptor(run, blob):
    ops = ops_of(run, blob)
    mask, vals = 0, []
    for i, z in enumerate(DESC_ZP):
        if z in run.zp:
            mask |= 1 << i
        vals.append(run.zp.get(z, 0))
    d = bytearray([len(ops), mask] + vals + [run.zp["y"], 1 if run.xzero else 0,
                                             0x40 if run.v else (0x80 if run.v is None else 0)])
    for kind, a, n, src in ops:
        d += bytes([kind]) + a.to_bytes(2, "little") + n.to_bytes(2, "little") + src.to_bytes(3, "little")
    return blob.put(bytes(d)), ops


def table(rd, at):
    """A table of list pointers: its words up to the first place a word points into (codemap's way of ending a
    table: the data that follows it)."""
    out, end = [], at + 256
    i = 0
    while at + 2 * i < end and i < 128:
        w = rd(at + 2 * i) | rd(at + 2 * i + 1) << 8
        if at < w < end:
            end = w
            if at + 2 * i >= end:
                break
        out.append(w)
        i += 1
    return out


def build(stage_memory, order, calls, skip):
    """The blob, its tables and a report: the scenes' lists (order: the scenes loaded, in order, from the boot's;
    scene n's memory is the earlier ones' with its own ops so far; calls: the scenes whose overlay calls are built;
    skip: scenes whose calls draw what the prototype does not show, the title), and the frame's list channels."""
    disc = codemap.Disc()
    mems = codemap.Memories(disc)
    by = {s["n"]: s for s in mems.scenes}
    blob = Blob()
    t2_at = blob.reserve(3 * 128)
    tc_at = blob.reserve(3 * 128)
    sc_at = blob.reserve(3 * 256)
    report = {"scenes": {}, "t2": {}, "tc": {}, "skipped": []}
    krd = lambda a: disc.buf[codemap.kernel_disc(a)]
    # scenes: the lists their overlay calls run, over the memory as their earlier ops leave it
    mem = codemap.Mem(mems.kernel)
    descs, heads = {}, {}
    for n in order:
        mpr = list(mems.kernel_mpr)
        for op in by[n]["ops"]:
            if op[0] == "banks":
                mpr[4:7] = [BASE + b for b in op[1]]
            elif op[0] == "read":
                mem.load(op[1], op[2], op[3], mpr)
            elif op[1] in (0x80, 0x82, 0x83) and n in calls:
                xs = {0x80: (0, 4), 0x83: (2,), 0x82: (scene_call_x(n),)}[op[1]]
                for x in xs:
                    m2 = list(mpr)
                    m2[4] = BASE + 4
                    head = krd(codemap.SCENE_CALLS + x) | krd(codemap.SCENE_CALLS + x + 1) << 8
                    r = Run(disc, mem, m2, head)
                    mpr[5:7] = r.mpr[5:7]
                    a, ops = descriptor(r, blob)
                    descs.setdefault(n, []).append(a)
                    heads[n] = head
                    report["scenes"].setdefault("%02X" % n, []).append(("%04X" % head, ops))
    # every scene's record: LoadSceneScript's own RAM as it leaves it (zTemp00-01 the scene's record, zTemp08-09
    # its end op) and the end op; its lists; $80 for a scene whose overlay calls are not built (the native stops)
    for sc in mems.scenes:
        n = sc["n"]
        p = sc["list"]
        for _ in range(256):
            op = krd(p)
            if op == 0:
                p += 4
            elif op < 0x80:
                p += 3
            elif op == 0xC0:
                p = krd(p + 1) | krd(p + 2) << 8
            elif op in (0x80, 0x81, 0x82, 0x83):
                p += 1
            else:
                break
        has_calls = any(o[0] == "call" and o[1] != 0x81 for o in sc["ops"])
        ds = descs.get(n, [])
        count = len(ds) if (n in calls or n in skip or not has_calls) else 0x80
        rec_at = codemap.SCENE_RECORDS + 5 * n
        h = heads.get(n)
        rec = bytes([count, rec_at & 0xFF, rec_at >> 8, p & 0xFF, p >> 8, op,
                     (h or 0) & 0xFF, (h or 0) >> 8, 1 if h is not None else 0]) + \
            b"".join(a.to_bytes(3, "little") for a in ds)
        blob.poke24(sc_at + 3 * n, blob.put(rec))
    # the frame's list channels
    smem = stage_memory(mems)
    rd = lambda a: frame_rd(disc, smem, a)
    t2 = table(rd, rd(OVERLAY_SEQS + 2) | rd(OVERLAY_SEQS + 3) << 8)
    tc = table(rd, TABLE_C)
    for name, tab, at in (("t2", t2, t2_at), ("tc", tc, tc_at)):
        for i, head in enumerate(tab):
            try:
                r = Run(disc, smem, FRAME_MPR, head)
            except ListError as e:
                report["skipped"].append("%s[%d] at %04X: %s" % (name, i, head, e))
                continue
            a, ops = descriptor(r, blob)
            blob.poke24(at + 3 * i, a)
            report[name][i] = ("%04X" % head, ops)
    tabs = {"VlT2": blob.addr(t2_at), "VlTC": blob.addr(tc_at), "VlScene": blob.addr(sc_at),
            "VlT2Count": len(t2), "VlTCCount": len(tc)}
    return bytes(blob.b), tabs, report


def frame_rd(disc, mem, a):
    pb = FRAME_MPR[(a & 0xFFFF) >> 13]
    d = mem.at(pb, a & 0x1FFF)
    if d < 0:
        raise ListError("frame read at %04X holds no disc byte" % a)
    return disc.buf[d]


def scene_call_x(n):
    """LoadSceneScript's op $82: the SceneCallTable offset by scene (disc_load.s, LoadSceneScript_at5)."""
    return {0x02: 0x0C, 0x58: 0x0C, 0x5A: 0x0C, 0x5C: 0x0C, 0x0E: 0x06, 0x0C: 0x0A, 0x0A: 0x08,
            0x08: 0x0E}.get(n, 0x10)
