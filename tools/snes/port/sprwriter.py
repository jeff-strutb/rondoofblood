# sprwriter.py (PLAN 4c): the C's WriteObjectSprites/EmitObjectSprites over a RAM state: the SAT entries (y+64, x+32, pattern word, attr word)
import sys
sys.path.insert(0, 'tools/snes/port'); sys.path.insert(0, 'tools/snes'); sys.path.insert(0, 'tools/rondo')
import metasprite as M
V = M.view("stage00-R")
LISTS = {}
def rd(a): return V.byte(a)
def write(bw, ir, budget=0x3F):
    """[(slot, part index, y, x, hi, lo_attr, pattern)] in SAT order; y, x as the SAT's (biased) 10-bit words"""
    ram = lambda a: ir[a] if a < 0x200 else bw[a - 0x2000]
    at = lambda base, x: bw[base - 0x2000 + x]
    stage = ir[0x9E]
    lp = V.word(0x81B5 + 2 * ((stage << 1) & 0xFF) // 2) if False else V.word(0x81B5 + ((stage << 1) & 0xFF))
    left_sprites = budget
    out = []
    tick = ir[0x32]
    for i in range(0x58):
        obj = V.byte(lp + i)
        if not at(0x2A68, obj): continue
        if at(0x2B18, obj) & 0x10 and not ((obj ^ tick) & 1): continue
        oy = (at(0x2CD0, obj) | at(0x2C78, obj) << 8) + 0x40 & 0xFFFF
        ox = (at(0x2BC8, obj) | at(0x2B70, obj) << 8) + 0x20 & 0xFFFF
        mir = at(0x2AC0, obj); flipm = at(0x2FE8, obj); pal = at(0x2B18, obj)
        st = at(0x2A10, obj)
        t = V.word(0x81A3 + ((st << 1) & 0xFF))
        if st & 0x80: pass  # carry into nothing for the set (the asm drops it)
        fr = at(0x2A68, obj)
        t2 = t + (0x100 if fr & 0x80 else 0)
        fp = V.byte(t2 + ((fr << 1) & 0xFF)) | V.byte(t2 + ((fr << 1) & 0xFF) + 1) << 8
        n = V.byte(fp)
        if n is None:
            out.append(dict(slot=obj, bad=True, set=st, frame=fr, fp=fp)); continue
        if n == 0: continue
        p = fp + 1
        for k in range(n):
            hi = V.byte(p); yo = V.byte(p + 1)
            y = (yo - 256 if yo & 0x80 else yo) + oy & 0xFFFF
            show = True
            yh = y >> 8
            if yh != 0:
                if yh & 0x80 or yh != 1 or (y & 0xFF) >= 0x30: show = False
            if show:
                w = hi & 1
                if mir:
                    hi ^= 0x08
                    xo = (V.byte(0x819F + w) - V.byte(p + 2)) & 0xFF
                else:
                    xo = V.byte(p + 2)
                x = (xo - 256 if xo & 0x80 else xo) + ox & 0xFFFF
                xh = x >> 8
                if xh == 0:
                    if (x & 0xFF) < V.byte(0x81A1 + w): show = False
                elif xh & 0x80: show = False
                elif xh != 1 or (x & 0xFF) >= 0x20: show = False
            if show:
                lo = V.byte(p + 3); b4 = V.byte(p + 4)
                patw = ((b4 & 0x70) >> 4) << 8 | lo
                if pal & 0x80: a = (b4 & 0x80) | (pal & 15)
                elif pal & 0x40: a = ((b4 + (pal & 15)) & 0xFF) & 0x8F
                else: a = b4 & 0x8F
                a ^= flipm & 0x80
                out.append(dict(slot=obj, part=k, y=y, x=x, hi=hi, attr=a, pat=patw, set=st, frame=fr, left=mir))
                left_sprites -= 1
                if left_sprites < 0: return out
            p += 5
    return out
def snes_objs(e):
    """the SNES objects of a SAT entry: (sy, sx, cell, big, hf, vf) with sy, sx screen coordinates"""
    hi = e["hi"]; y = e["y"] - 0x40; x = e["x"] - 0x20
    cell = e["pat"] >> 1
    w = 32 if hi & 1 else 16
    # objects() takes a part; build an equivalent with zero offsets
    part = [hi, 0, 0, e["pat"] & 0xFF, (e["pat"] >> 8) << 4]
    return [(y + o[0], x + o[1]) + o[2:] for o in M.objects(part, False, (0, 0))]
