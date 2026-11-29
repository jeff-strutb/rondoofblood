/*
 * brrenc: target samples (16-bit, little-endian, as the S-DSP's decoder gives them) to BRR, each block
 * the filter and shift nearest the target, decoded as the S-DSP decodes (blargg's SPC_DSP, as bsnes runs
 * it), the history carried from block to block; the last block's end flag set, no loop. The same search
 * as sounddata.py's brr_block, in C for the voices' length.
 *
 *   brrenc < samples > brr        (the sample count padded with zeros to a multiple of 16)
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int clamp16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }

static int sample(int nib, int shift, int filt, int p1, int p2)
{
    int s = nib < 8 ? nib : nib - 16;
    s = (s << shift) >> 1;
    if (shift >= 0xD)
        s = s < 0 ? -0x800 : 0;
    int q2 = p2 >> 1;
    if (filt >= 2) {
        s += p1;
        s -= q2;
        if (filt == 2) {
            s += q2 >> 4;
            s += (p1 * -3) >> 6;
        } else {
            s += (p1 * -13) >> 7;
            s += (q2 * 3) >> 4;
        }
    } else if (filt == 1) {
        s += p1 >> 1;
        s += (-p1) >> 5;
    }
    s = clamp16(s);
    return (int16_t)(s * 2);
}

int main(void)
{
    static int16_t in[1 << 22];
    size_t n = fread(in, 2, sizeof in / 2, stdin);
    size_t blocks = (n + 15) / 16;
    int h1 = 0, h2 = 0;
    for (size_t b = 0; b < blocks; b++) {
        int t[16];
        for (int i = 0; i < 16; i++)
            t[i] = b * 16 + i < n ? in[b * 16 + i] : 0;
        double best = -1;
        int bh = 0, bn[16], bo1 = 0, bo2 = 0;
        for (int filt = 0; filt < 4; filt++)
            for (int shift = 0; shift < 13; shift++) {
                int p1 = h1, p2 = h2, nibs[16];
                double err = 0;
                int i;
                for (i = 0; i < 16; i++) {
                    int bnib = 0, bs = 0;
                    double be = -1;
                    for (int nib = 0; nib < 16; nib++) {
                        int s = sample(nib, shift, filt, p1, p2);
                        double e = (double)(s - t[i]) * (s - t[i]);
                        if (be < 0 || e < be) { be = e; bnib = nib; bs = s; }
                    }
                    nibs[i] = bnib;
                    err += be;
                    p2 = p1;
                    p1 = bs;
                    if (best >= 0 && err >= best)
                        break;
                }
                if (i == 16 && (best < 0 || err < best)) {
                    best = err;
                    bh = shift << 4 | filt << 2;
                    for (int k = 0; k < 16; k++) bn[k] = nibs[k];
                    bo1 = p1;
                    bo2 = p2;
                }
            }
        h1 = bo1;
        h2 = bo2;
        putchar(bh | (b == blocks - 1 ? 0x01 : 0));
        for (int k = 0; k < 16; k += 2)
            putchar(bn[k] << 4 | bn[k + 1]);
    }
    return 0;
}
