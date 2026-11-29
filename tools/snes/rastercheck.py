#!/usr/bin/env python3
"""rastercheck.py: raster.s against raster.c, on the cart's own RAM.

A reference port of raster.c's 30 handlers (src/rondo/system/raster.c), run over the frame's RAM as NativeRasterFrame
found it, gives the RAM the steps leave (RasterStep, the bands, SavedColours) and what each line shows (BG1's
scroll, TM, the first flat line), by the rules in PLAN.md 5.4. It is compared with what the cart left in BW-RAM:
RasterTableBig, RasterTm, RasterFlatLine and the RAM.

    python3 tools/snes/rastercheck.py BWRAM IRAM
    python3 tools/snes/rastercheck.py --fold DUMP.ram...     (the 128 x 32 BAT's fold over the original's frames)

BWRAM/IRAM: snesbox dumps after a frame that ran NativeRasterFrame, before the next frame's interrupt.
"""
import sys

BGXL, BGXH, BGYL, BGYH = 0x3E39, 0x3E42, 0x3E54, 0x3E5D
SXL, SXH, SYL, SYH = 0x3E08, 0x3E10, 0x3E20, 0x3E28
EFFECT_NOW, RASTER_LINE, RASTER_STEP = 0x3F31, 0x3F32, 0x3F33
WATER_LINE, MARKS, SAVL, SAVH = 0x3EBC, 0x3F8F, 0x3C60, 0x3C70
VDC_CR_SHADOW = 0x3F30
Z_FRAME_TICK, Z_RANDOM3, Z_FRAME_COUNT, Z_CRLO, Z_WAVE, Z_RSTAGE = 0x32, 0x23, 0x47, 0x4A, 0x8B, 0x9E
T = dict(Effect6Bands=0x46A6, Effect6YAdds=0x46AB, Effect6Lines=0x46B0, Effect7YAdds=0x4724, Effect8Bands=0x4832,
         Effect8YAdds=0x4833, Effect8Lines=0x4838, FlickerMasks=0x483B, Effect12Bands=0x4931, Effect12YAdds=0x4934,
         Effect12Lines=0x4935, Effect13Bands=0x49C0, Effect13YAdds=0x49C3, Effect13Lines=0x49CC, WaterWave=0x4AA1,
         Effect16Bands=0x4B14, Effect16YAdds=0x4B18, Effect16Lines=0x4B1C, Effect17Bands=0x4B84, Effect17YAdds=0x4B89,
         Effect17Lines=0x4B8A, DeepWave=0x4EA0, Effect30Bands=0x5093, Effect30YAdds=0x5096, Effect30Lines=0x5097)


class Stop(Exception):
    pass


class Frame:
    """The steps of one frame over a RAM image m (bank $40, the game's logical addresses; zero page from I-RAM)."""

    def __init__(self, m, zp, vtm):
        self.m, self.zp, self.vtm = m, zp, vtm
        self.scroll = []        # (line L, X, BYR)
        self.cr = []            # (first line, CR)
        self.flat = None
        self.line = 0
        self.next = None

    def r(self, a):
        return self.m[a]

    def w(self, a, v):
        self.m[a] = v & 0xFF

    # the C's helpers
    def step(self):
        return self.r(RASTER_STEP)

    def next_step(self):
        self.w(RASTER_STEP, self.step() + 1)

    def write_band(self, b):
        x = self.r(BGXL + b) | self.r(BGXH + b) << 8
        y = self.r(BGYL + b) | self.r(BGYH + b) << 8
        self.scroll.append((self.line, x, y))

    def work_x_from(self, b):
        self.w(BGXL + 8, self.r(BGXL + b))
        self.w(BGXH + 8, self.r(BGXH + b))

    def work_y_plus(self, b, add):
        lo = self.r(BGYL + b) + add
        self.w(BGYL + 8, lo)
        self.w(BGYH + 8, self.r(BGYH + b) + (lo >> 8))

    def work_y_set(self, lo, hi):
        self.w(BGYL + 8, lo)
        self.w(BGYH + 8, hi)

    def btl(self, b, raw):
        self.write_band(b)
        self.next_step()
        self.next = raw

    def set_next_line(self, raw):
        self.next_step()
        self.next = raw

    def plus40(self, v):
        self.next = (v + 0x40) & 0xFFFF

    def tail(self, v):
        self.next = (v + 0x40) & 0xFF

    def crw(self, v, at=None):
        self.cr.append(((self.line if at is None else at) + 1, v & 0xFF))

    def off(self):
        self.crw(self.zp[Z_CRLO] & 0xBF)

    def on(self):
        self.crw(self.zp[Z_CRLO] | 0x40)

    def table_step(self, bands, yadds, lines):
        s = self.step()
        b = self.r(T[bands] + s)
        self.work_x_from(b)
        self.work_y_plus(b, self.r(T[yadds] + s))
        self.write_band(8)
        self.next_step()
        self.plus40(self.r(T[lines] + s))

    def word_step(self, bands, yadds, lines):
        s = self.step()
        b = self.r(T[bands] + s)
        i = (s << 1) & 0xFF
        self.work_x_from(b)
        lo = self.r(BGYL + b) + self.r(T[yadds] + i)
        self.w(BGYL + 8, lo)
        self.w(BGYH + 8, self.r(BGYH + b) + self.r(T[yadds] + i + 1) + (lo >> 8))
        self.write_band(8)
        self.next_step()
        self.plus40(self.r(T[lines] + (i >> 1)))

    def flatten(self, spr_shadow_grb):
        for k in range(15, 0, -1):
            c = spr_shadow_grb[0x10 - k]
            self.w(SAVL + k, c & 0xFF)
            self.w(SAVH + k, ((c >> 8) & 1) | 0xFE)
        if self.flat is None and self.line < 223:
            self.flat = self.line + 2
        self.crw(self.zp[Z_CRLO] & self.r(T['FlickerMasks'] + (self.zp[Z_FRAME_COUNT] & 1)), at=self.line + 1)
        self.next_step()
        self.next = 0x121

    def wave_x(self, table, idx):
        lo = self.r(T[table] + idx) + self.r(BGXL + 1)
        self.w(BGXL + 8, lo)
        self.w(BGXH + 8, self.r(T[table] + idx + 1) + self.r(BGXH + 1) + (lo >> 8))

    def run(self, effect, spr):
        s = self.step()
        if effect == 0:
            return
        if effect == 1:
            self.write_band(1)
        elif effect == 2:
            if s == 0:
                return self.btl(1, 0xBF)
            self.work_x_from(0)
            self.w(BGYH + 8, self.r(BGYH))
            self.w(BGYL + 8, 0x7F)
            self.write_band(8)
        elif effect == 3:
            if s == 0:
                self.w(BGYL + 8, self.r(BGYL + 3) >> 1)
                return self.btl(1, (0xAF - self.r(BGYL + 8)) & 0xFF)
            if s == 1:
                self.work_x_from(2)
                self.work_y_plus(2, 0x6F)
                return self.btl(8, (0xFF - self.r(BGYL + 3)) & 0xFF)
            self.work_x_from(0)
            self.w(BGYL + 8, 0xBF)
            self.write_band(8)
        elif effect == 4:
            self.work_x_from(0)
            self.w(BGYL + 8, self.r(BGYL + 1))
            self.w(BGYH + 8, self.r(BGYH + 1))
            self.write_band(8)
        elif effect == 5:
            if s == 0:
                return self.btl(1, 0x5F)
            if s == 1:
                self.work_x_from(2), self.work_y_plus(2, 0x1F)
                return self.btl(8, 0x7F)
            if s == 2:
                self.work_x_from(1), self.work_y_plus(1, 0x3F)
                return self.btl(8, 0xFF)
            self.work_x_from(0), self.work_y_plus(0, 0xBF)
            self.write_band(8)
        elif effect in (6, 7):
            if s == 0:
                return self.btl(4, 0x67)
            if s == 6:
                self.work_x_from(1)
                if effect == 6:
                    self.w(BGYL + 8, 0xDB)
                else:
                    self.work_y_set(0x1B, 0x01)
                return self.write_band(8)
            if effect == 6:
                return self.table_step('Effect6Bands', 'Effect6YAdds', 'Effect6Lines')
            return self.word_step('Effect6Bands', 'Effect7YAdds', 'Effect6Lines')
        elif effect == 8:
            if s == 0:
                self.w(BGYH + 5, self.r(BGYH + 5) + 1)
                self.write_band(5)
                self.w(BGYH + 5, self.r(BGYH + 5) - 1)
                return self.set_next_line(0x5F)
            if s < 3:
                return self.word_step('Effect8Bands', 'Effect8YAdds', 'Effect8Lines')
            if s == 3:
                self.work_x_from(0), self.work_y_set(0x6F, 0)
                return self.btl(8, 0xDF)
            if s == 4:
                self.off()
                return self.set_next_line(0xE0)
            if s == 5:
                return self.flatten(spr)
        elif effect in (9, 10):
            l0, y1, l1, y2 = (0x7F, 0x3F, 0xBF, 0x7F) if effect == 9 else (0x9F, 0x5F, 0xDF, 0x9F)
            if s == 0:
                return self.btl(0, l0)
            if s == 1:
                self.work_x_from(1), self.work_y_set(y1, 1)
                return self.btl(8, l1)
            self.work_x_from(0), self.work_y_set(y2, 0)
            self.write_band(8)
        elif effect == 11:
            self.off()
        elif effect == 12:
            if s == 0:
                return self.btl(2, 0x7F)
            if s == 4:
                self.work_x_from(5)
                self.w(BGYL + 8, 0xB8)
                return self.write_band(8)
            return self.table_step('Effect12Bands', 'Effect12YAdds', 'Effect12Lines')
        elif effect == 13:
            if s == 0:
                self.w(BGYH + 4, self.r(BGYH + 4) + 1)
                self.write_band(4)
                self.w(BGYH + 4, self.r(BGYH + 4) - 1)
                return self.set_next_line(0x5F)
            if s == 5:
                self.work_x_from(0)
                self.w(BGYL + 8, 0xCF)
                self.write_band(8)
                if self.r(SXL + 7):
                    self.off()
                return
            return self.word_step('Effect13Bands', 'Effect13YAdds', 'Effect13Lines')
        elif effect == 14:
            if s == 0:
                return self.btl(4, 0x6F)
            if s == 2:
                return self.flatten(spr)
            if s == 3:
                return
            self.work_x_from(0)
            self.w(BGYH + 8, self.r(BGYH))
            self.w(BGYL + 8, 0x2F)
            self.write_band(8)
            self.next_step()
            self.next = 0x111
        elif effect == 15:
            if s == 0:
                return self.btl(2, (0xCF - self.r(WATER_LINE)) & 0xFF)
            if s >= 0x15:
                self.work_x_from(0), self.work_y_set(0xB7, 1)
                return self.write_band(8)
            first = ((((s - 1) << 1) & 0xFF) + self.r(BGYL + 1)) & 0xFF
            lo = first + 0x8F
            self.w(BGYL + 8, lo)
            self.w(BGYH + 8, self.r(BGYH + 1) + (lo >> 8))
            wave = ((((self.zp[Z_FRAME_TICK] >> 3) + s) & 7) << 1)
            self.wave_x('WaterWave', wave)
            self.write_band(8)
            self.w(BGYL + 8, s << 1)
            line = (0xCF - self.r(WATER_LINE)) & 0xFF
            self.next = line + self.r(BGYL + 8)
            self.next_step()
        elif effect in (16, 17, 30):
            first, last, lastb, lasty = {16: (5, 5, 1, 0xBF), 17: (4, 5, 2, 0xD7), 30: (1, 4, 0, None)}[effect]
            if s == 0:
                return self.btl(first, {16: 0x57, 17: 0x67, 30: 0x8F}[effect])
            if s == last:
                self.work_x_from(lastb)
                if effect == 30:
                    self.work_y_set(0xAF, 0)
                else:
                    self.w(BGYL + 8, lasty)
                return self.write_band(8)
            return self.table_step('Effect%dBands' % effect, 'Effect%dYAdds' % effect, 'Effect%dLines' % effect)
        elif effect == 18:
            def work():
                self.w(BGXL + 8, self.r(BGXL)), self.w(BGXH + 8, 1), self.w(BGYL + 8, 0x68), self.w(BGYH + 8, 1)
            if s == 0:
                work()
                self.write_band(8)
                self.next_step()
                return self.tail(self.r(BGYL + 2))
            if s == 1:
                self.w(BGXL + 1, self.r(BGXL)), self.w(BGXH + 1, self.r(BGXH))
                lo = self.r(BGYL) + self.r(BGYL + 2)
                self.w(BGYL + 1, lo), self.w(BGYH + 1, lo >> 8)
                self.write_band(1)
                self.next_step()
                return self.plus40((0xE0 - self.r(BGYL + 2)) & 0xFF)
            work()
            self.write_band(8)
        elif effect == 19:
            if s == 0:
                self.write_band(0), self.off(), self.next_step()
                return self.tail(self.r(BGYL + 5))
            if s == 1:
                self.write_band(1), self.on(), self.next_step()
                return self.plus40(self.r(BGYL + 6))
            if self.r(BGYH + 6) == 0:
                self.off()
            self.write_band(2)
        elif effect == 20:
            if s == 0:
                self.write_band(3), self.next_step()
                line = self.r(BGYL + 5)
                if line >= 0x60:
                    line = 0x5F
                else:
                    self.next_step()
                return self.tail(line)
            if s == 1:
                self.write_band(0)
                if self.r(BGYL + 5) >= 0x77:
                    self.w(RASTER_STEP, 4)
                    return self.tail(0xA7)
                self.next_step()
                return self.tail(self.r(BGYL + 5))
            if s == 2:
                self.write_band(1), self.off(), self.next_step()
                line = self.r(BGYL + 6)
                if line == 0xBF:
                    return
                if line >= 0xA7:
                    self.next_step()
                return self.tail(line)
            if s == 3:
                self.write_band(6), self.on(), self.next_step()
                line = self.r(BGYL + 6)
                return self.tail(line if line >= 0xA8 else 0xA7)
            self.on(), self.write_band(4)
        elif effect == 21:
            if s < 3:
                return self.btl([2, 1, 3][s], [0x7F, 0x87, 0xFF][s])
            if s == 3:
                self.work_x_from(0), self.work_y_set(0xBF, 0), self.write_band(8), self.next_step()
                self.next = 0x107
                return
            if self.zp[Z_RSTAGE] == 3:
                self.off()
            self.work_x_from(0), self.work_y_set(0xC7, 0), self.write_band(8)
        elif effect == 22:
            if s == 0:
                self.work_y_set(0x10, 1), self.work_x_from(2)
                return self.btl(8, 0x67)
            self.work_x_from(0)
            self.w(BGYL + 8, 0x27 + self.r(BGYL)), self.w(BGYH + 8, 0)
            self.write_band(8)
        elif effect in (23, 29):
            if s == 0:
                self.next_step()
                self.next = 0x100 | (0x01 if effect == 23 else 0x18)
                return
            if s == 1:
                return self.flatten(spr)
        elif effect == 25:
            if s == 0:
                return self.flatten(spr)
        elif effect == 24:
            if s == 0:
                self.w(BGXL + 2, 0xFF), self.w(BGXH + 2, 0)
                return self.btl(0, 0xFF)
            if s >= 0x11:
                return self.write_band(1)
            self.w(BGYL + 8, (((s - 1) << 1) + self.r(BGYL + 1)) & 0xFF), self.w(BGYH + 8, 0)
            c = self.zp[Z_WAVE]
            self.wave_x('DeepWave', ((((c >> 3) + s) & 7) << 1))
            self.write_band(8)
            beat = ((((c >> 3) + s) & 0xFF) >> 3) & 1
            lo = beat + 2 + self.r(BGXL + 2)
            self.w(BGXL + 2, lo)
            hi = (self.r(BGXH + 2) + (lo >> 8)) & 0xFF
            self.w(BGXH + 2, hi)
            self.next = (lo & 0xFF) | hi << 8
            self.next_step()
        elif effect in (26, 27):
            limit, shift = (0x71, 1) if effect == 26 else (0x1D, 3)
            if s == 0:
                return self.btl(0, 0x41)
            if s >= limit:
                return self.write_band(1)
            self.w(BGYL + 8, ((((s - 1) << shift) & 0xFF) + 1))
            mark = self.r(MARKS + s)
            if not mark & 0x80:
                self.w(BGXL + 8, 0), self.w(BGYH + 8, 0), self.w(BGXH + 8, 1)
            else:
                self.w(BGYH + 8, 1)
                i = ((((self.zp[Z_WAVE] >> 2) + s) & 7) << 1)
                self.w(BGXL + 8, self.r(T['DeepWave'] + i)), self.w(BGXH + 8, self.r(T['DeepWave'] + i + 1))
            self.w(BGXL + 8, (mark & 0x7F) + self.r(BGXL + 8))
            self.write_band(8)
            self.next = ((s << shift) & 0xFF) + 0x41
            self.next_step()
        elif effect == 28:
            if s == 0:
                return self.btl(3, 0xA7)
            if s >= 0x0C:
                self.work_x_from(0), self.work_y_set(0x7F, 0)
                return self.write_band(8)
            y = ((s << 1) + 0x67) & 0xFF
            if s == 1:
                y = (y - 2) & 0xFF
            self.w(BGYL + 8, y), self.w(BGYH + 8, 0)
            self.work_x_from(3)
            b = ((((self.zp[Z_FRAME_TICK] >> 3) + s) & 0xFF) >> 1)
            if b & 0x0F == 0:
                lo = (self.zp[Z_RANDOM3] & 1) + 1 + self.r(BGXL + 8)
                self.w(BGXL + 8, lo), self.w(BGXH + 8, self.r(BGXH + 8) + (lo >> 8))
            self.write_band(8)
            self.next = ((s << 1) & 0xFF) + 0xA9
            self.next_step()
        elif effect == 31:
            if s == 0:
                self.off(), self.next_step()
                self.next = 0x57
                return
            if s == 2:
                self.work_x_from(0), self.work_y_set(0xA7, 0)
                return self.write_band(8)
            self.on()
            self.w(BGYL + 1, 0x17)
            return self.btl(1, 0xE7)

    def frame(self, spr):
        effect = (self.r(EFFECT_NOW) << 1 & 0xFF) >> 1
        self.line = self.r(RASTER_LINE)
        while self.line <= 225:
            self.next = None
            self.run(effect, spr)
            if self.next is None:
                break
            nl = (self.next & 0x3FF) - 0x40
            if nl <= self.line or nl > 225:
                break
            self.line = nl


def expected_lines(f, band0, cr0, vtm):
    """Per SNES line 1-224: (BG1HOFS, BG1VOFS mod 512, TM)."""
    def tm(cr):
        return (vtm & 0xEE) | (1 if cr & 0x80 else 0) | (0x10 if cr & 0x40 else 0)
    out = []
    for n in range(1, 225):
        x, v = band0
        for (L, X, B) in f.scroll:
            if L < 224 and n >= L + 1:
                x, v = X, (B - L)
        t = tm(cr0)
        for (first, c) in f.cr:
            if first <= 224 and n >= first:
                t = tm(c)
        out.append((x & 0x3FF, v & 0x1FF, t))
    return out


def cart_lines(bw, iram):
    """The cart's tables for SNES lines 1-224."""
    vr = iram[0x2B4]
    t, i, n, rows = 0x22000, 0, 1, {}
    sc = []
    while bw[t + i]:
        c = bw[t + i]
        h = bw[t + i + 1] | bw[t + i + 2] << 8
        v = bw[t + i + 3] | bw[t + i + 4] << 8
        sc += [(h & 0x3FF, v & 0x1FF)] * c
        i += 5
    tm = None
    if vr & 2:
        tm, j = [], 0
        while bw[0xE00 + j]:
            tm += [bw[0xE00 + j + 1]] * bw[0xE00 + j]
            j += 2
    flat = bw[0xE80] | bw[0xE81] << 8
    return vr, sc, tm, (None if flat == 0xFFFF or not vr & 4 else flat)


def main():
    bw = open(sys.argv[1], 'rb').read()
    ir = open(sys.argv[2], 'rb').read()
    if ir[0x207]:
        print('the SA-1 was inside a frame when dumped (InFrame %d): not judged' % ir[0x207])
        return 2
    m = bytearray(bw[:0x10000])
    zp = ir[:0x100]
    vtm = ir[0x221]
    # the RAM before the steps: the dump's. The steps' own writes are rewritten before any step reads them (band 8;
    # bands 1 and 2 in effects 18, 24 and 31; effects 8 and 13 put back what they raise), and the game's scroll may have
    # moved since RasterStart's copy (the logic runs between), so the bands are taken as the cart left them.
    effect = m[EFFECT_NOW]
    m[RASTER_STEP] = 0
    band0 = (m[BGXL] | m[BGXH] << 8, m[BGYL] | m[BGYH] << 8)
    cr0 = m[VDC_CR_SHADOW]
    # sprite palette 0's colours as the VCE would read them back: SprPalShadow ($40:1A00) SNES -> GRB
    spr = [0] * 16
    for c in range(16):
        v = bw[0x1A00 + 2 * c] | bw[0x1A01 + 2 * c] << 8
        spr[c] = ((v & 0x1C) << 1) | ((v >> 12) & 7) | ((v & 0x380) >> 1)
    f = Frame(m, zp, vtm)
    f.frame(spr)
    exp = expected_lines(f, band0, cr0, vtm)
    vr, sc, tm, flat = cart_lines(bw, ir)
    bad = 0
    for k, (x, v, t) in enumerate(exp):
        cx, cv = sc[k] if k < len(sc) else (None, None)
        ct = tm[k] if tm and k < len(tm) else vtm if not tm else None
        if (x, v) != (cx, cv) or (tm is not None and t != ct):
            if bad < 8:
                print('line %d: expected X %03X V %03X TM %02X, cart X %s V %s TM %s' % (
                    k + 1, x, v, t, cx and '%03X' % cx, cv is not None and '%03X' % cv, ct))
            bad += 1
    ram_bad = [a for a in list(range(0x3E39, 0x3E66)) + [RASTER_STEP] + list(range(SAVL, SAVL + 0x20))
               if m[a] != bw[a]]
    print('effect %d: %d lines, %d differ; scroll bands %d; TM %s; flat line expected %s cart %s; RAM differs at %s'
          % (effect, len(exp), bad, len(f.scroll), 'yes' if tm else 'no', f.flat, flat,
             ['%04X' % a for a in ram_bad] or 'none'))
    return 1 if bad or ram_bad or f.flat != flat else 0


def fold_check(paths):
    """The 128 x 32 BAT's fold (PLAN.md 5.5) over the original's frames: Beetle dumps (pcesnap `dump`: banks $68-$87
    and $F8). For each frame whose BAT is 128 x 32 (the card's MWR copy, $2242), the frame's raster steps are run (the
    reference above, from the dump's bands) and each band is checked: its view within one half (BXR AND $1FF at most
    $100) and its rows within one 256 (BYR - L + n AND $1FF rising and below $100 over its lines)."""
    bad = judged = 0
    for path in paths:
        r = open(path, 'rb').read()
        wr = lambda a: r[16 + 0x20 * 8192 + (a - 0x2000)]
        shape = (wr(0x2242) >> 4) & 7
        if shape not in (2, 3):
            continue
        m = bytearray(0x10000)
        m[0x2000:0x4000] = r[16 + 0x20 * 8192:16 + 0x21 * 8192]
        m[0x4000:0x6000] = r[16 + 1 * 8192:16 + 2 * 8192]
        zp = bytes(m[0x2000:0x2100])
        m[EFFECT_NOW] = zp[0x45]
        m[RASTER_LINE] = zp[0x46]
        m[RASTER_STEP] = 0
        f = Frame(m, zp, 0)
        f.frame([0] * 16)
        bands = [(-1, m[BGXL] | m[BGXH] << 8, m[BGYL] | m[BGYH] << 8)] + f.scroll if zp[0x45] else \
            [(-1, m[SXL] | m[SXH] << 8, m[SYL] | m[SYH] << 8)]
        judged += 1
        for i, (L, X, B) in enumerate(bands):
            first = L + 1 if L >= 0 else 1
            last = (bands[i + 1][0] if i + 1 < len(bands) else 224)
            last = min(last, 224)
            if first > last:
                continue
            V = B - (L if L >= 0 else 0)
            rows = [(V + n) & 0x1FF for n in (first, last)]
            ok = (X & 0x1FF) <= 0x100 and rows[0] <= rows[1] and rows[1] < 0x100
            if not ok:
                bad += 1
                print('%s: band at line %d: X %03X rows %03X-%03X: across the fold' % (path, first, X, rows[0], rows[1]))
    print('fold check: %d frames with a 128 x 32 BAT, %d bands across the fold' % (judged, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == '--fold':
        sys.exit(fold_check(sys.argv[2:]))
    sys.exit(main())
