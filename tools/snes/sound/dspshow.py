#!/usr/bin/env python3
"""dspshow.py FILE.dsp [V...]: the S-DSP voices' registers by frame from sndbox's dsptrace (VERIFICATION)."""
import struct, sys
d = open(sys.argv[1], "rb").read()
vs = [int(x) for x in sys.argv[2:]] or list(range(6))
prev = None
for i in range(len(d) // 132):
    fr = struct.unpack("<I", d[i * 132:i * 132 + 4])[0]
    r = d[i * 132 + 4:(i + 1) * 132]
    cur = []
    for v in vs:
        b = v * 16
        cur.append("v%d vol %4d/%4d pit %04X src %3d adsr %02X%02X gain %02X envx %3d" % (v, struct.unpack("b", r[b:b+1])[0], struct.unpack("b", r[b+1:b+2])[0],
                   r[b+2] | r[b+3] << 8, r[b+4], r[b+5], r[b+6], r[b+7], r[b+8]))
    line = " | ".join(cur) + "  main %d" % r[0x0C]
    print(fr, line)
