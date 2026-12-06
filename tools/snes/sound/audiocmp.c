/*
 * audiocmp: compares two recordings item by item. A measuring tool for the SNES port's sound; no part of the port.
 *
 *   audiocmp A.raw RATE_A B.raw RATE_B ITEMS.csv [--pitch]
 *
 * A.raw, B.raw: 16-bit little-endian stereo, at the rates given (the original on the PC Engine core, the port on
 * bsnes). ITEMS.csv, a line a item: name,start_a,start_b,seconds (starts in sample pairs of A and of B).
 *
 * Each item's two stretches are mixed to mono and brought to 32 kHz (a Kaiser-windowed sinc, 24 zero crossings),
 * then compared:
 *   len_a len_b   seconds until the last 20 ms window louder than -66 dBFS (0 = nothing heard)
 *   db_a db_b     the RMS of the item's first min(len_a, len_b) seconds, in dBFS (hear -inf as -99)
 *   env           correlation of the two 10 ms RMS envelopes (the best of lags -60..+60 ms), -1..1
 *   lag           that lag in ms (B behind A positive)
 *   spec          correlation of the two long-term log spectra (1/6-octave bands, 100 Hz to 15 kHz), -1..1
 *   pitch         with --pitch: the share of 25 ms frames (loud in both) where the strongest spectral peak (60 Hz to
 *                 4 kHz) is within 50 cents, and the median absolute difference in cents of those that are not
 *                 masked by a pitch jump of an octave or more
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OUT_RATE 32000.0

typedef struct { float *v; size_t n; } Mono;

static Mono load(const char *path, double rate, long start, double seconds)
{
    FILE *f = fopen(path, "rb");
    Mono m = { NULL, 0 };
    if (!f) { fprintf(stderr, "audiocmp: cannot open %s\n", path); exit(2); }
    fseek(f, 0, SEEK_END);
    long total = ftell(f) / 4;
    long take = (long)(seconds * rate) + 256;
    if (start < 0) start = 0;
    if (start + take > total) take = total - start;
    if (take < 0) take = 0;
    int16_t *raw = malloc((size_t)(take > 0 ? take : 1) * 4);
    fseek(f, start * 4L, SEEK_SET);
    size_t got = fread(raw, 4, (size_t)take, f);
    fclose(f);
    double ratio = rate / OUT_RATE;
    size_t outn = (size_t)(seconds * OUT_RATE);
    m.v = calloc(outn + 1, sizeof(float));
    m.n = outn;
    double fc = 0.5 / (ratio > 1 ? ratio : 1) * 0.94;     /* cut-off in input cycles per sample */
    int zc = 24;
    double half = zc / (2 * fc);
    for (size_t o = 0; o < outn; o++) {
        double c = o * ratio;
        long lo = (long)ceil(c - half), hi = (long)floor(c + half);
        double acc = 0, wsum = 0;
        for (long i = lo; i <= hi; i++) {
            if (i < 0 || (size_t)i >= got) continue;
            double x = (i - c) * 2 * fc;                 /* in zero crossings */
            double s = fabs(x) < 1e-9 ? 1.0 : sin(M_PI * x) / (M_PI * x);
            double t = (i - c) / half;
            double w = 0.5 + 0.5 * cos(M_PI * t);        /* Hann */
            double k = s * w;
            acc += k * (raw[2 * i] + raw[2 * i + 1]) * 0.5;
            wsum += k;
        }
        m.v[o] = (float)(wsum > 0.2 ? acc / wsum : 0) / 32768.0f;
    }
    free(raw);
    return m;
}

static void fft(double *re, double *im, int n)
{
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { double t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (int len = 2; len <= n; len <<= 1) {
        double a = -2 * M_PI / len, wr = cos(a), wi = sin(a);
        for (int i = 0; i < n; i += len) {
            double cr = 1, ci = 0;
            for (int j = 0; j < len / 2; j++) {
                double ur = re[i + j], ui = im[i + j];
                double vr = re[i + j + len / 2] * cr - im[i + j + len / 2] * ci;
                double vi = re[i + j + len / 2] * ci + im[i + j + len / 2] * cr;
                re[i + j] = ur + vr; im[i + j] = ui + vi;
                re[i + j + len / 2] = ur - vr; im[i + j + len / 2] = ui - vi;
                double nr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr; cr = nr;
            }
        }
    }
}

static double rms_db(const float *v, size_t a, size_t b)
{
    double s = 0;
    if (b <= a) return -99;
    for (size_t i = a; i < b; i++) s += (double)v[i] * v[i];
    s = sqrt(s / (b - a));
    return s < 1e-5 ? -99 : 20 * log10(s);
}

static double len_heard(const Mono *m)
{
    size_t w = (size_t)(0.02 * OUT_RATE), last = 0;
    for (size_t i = 0; i + w <= m->n; i += w)
        if (rms_db(m->v, i, i + w) > -66) last = i + w;
    return last / OUT_RATE;
}

#define HOP 320     /* 10 ms */
static size_t envelope(const Mono *m, double *e, size_t cap)
{
    size_t n = m->n / HOP;
    if (n > cap) n = cap;
    for (size_t i = 0; i < n; i++) {
        double s = 0;
        for (size_t k = 0; k < HOP; k++) s += (double)m->v[i * HOP + k] * m->v[i * HOP + k];
        e[i] = sqrt(s / HOP);
    }
    return n;
}

static double corr(const double *a, const double *b, size_t n)
{
    double ma = 0, mb = 0, saa = 0, sbb = 0, sab = 0;
    if (n < 2) return 0;
    for (size_t i = 0; i < n; i++) { ma += a[i]; mb += b[i]; }
    ma /= n; mb /= n;
    for (size_t i = 0; i < n; i++) { saa += (a[i] - ma) * (a[i] - ma); sbb += (b[i] - mb) * (b[i] - mb); sab += (a[i] - ma) * (b[i] - mb); }
    if (saa < 1e-18 || sbb < 1e-18) return (saa < 1e-18 && sbb < 1e-18) ? 1.0 : 0.0;
    return sab / sqrt(saa * sbb);
}

#define NB 64
static void bands(const Mono *m, size_t n, double *out)
{
    enum { N = 4096 };
    static double re[N], im[N], acc[N / 2];
    memset(acc, 0, sizeof acc);
    int frames = 0;
    for (size_t at = 0; at + N <= n; at += N / 2) {
        for (int i = 0; i < N; i++) { double w = 0.5 - 0.5 * cos(2 * M_PI * i / N); re[i] = m->v[at + i] * w; im[i] = 0; }
        fft(re, im, N);
        for (int i = 0; i < N / 2; i++) acc[i] += re[i] * re[i] + im[i] * im[i];
        frames++;
    }
    for (int b = 0; b < NB; b++) {
        double f0 = 100 * pow(2, b / 6.0), f1 = 100 * pow(2, (b + 1) / 6.0), s = 0;
        if (f1 > 15000) f1 = 15000;
        int i0 = (int)(f0 * N / OUT_RATE), i1 = (int)(f1 * N / OUT_RATE);
        if (i1 <= i0) i1 = i0 + 1;
        for (int i = i0; i < i1 && i < N / 2; i++) s += acc[i];
        out[b] = frames ? 10 * log10(s / (frames ? frames : 1) / (i1 - i0) + 1e-12) : -120;
    }
}

/* strongest peak between 60 Hz and 4 kHz in a 25 ms frame (800 samples, zero padded to 4096), refined by parabola */
static double peak_hz(const float *v, double *level_db)
{
    enum { N = 4096, L = 800 };
    static double re[N], im[N];
    double s = 0;
    for (int i = 0; i < N; i++) { re[i] = 0; im[i] = 0; }
    for (int i = 0; i < L; i++) { double w = 0.5 - 0.5 * cos(2 * M_PI * i / L); re[i] = v[i] * w; s += (double)v[i] * v[i]; }
    *level_db = 10 * log10(s / L + 1e-12);
    fft(re, im, N);
    int i0 = (int)(60 * N / OUT_RATE), i1 = (int)(4000 * N / OUT_RATE), best = i0;
    double bm = 0;
    for (int i = i0; i < i1; i++) { double m = re[i] * re[i] + im[i] * im[i]; if (m > bm) { bm = m; best = i; } }
    double a = log(re[best - 1] * re[best - 1] + im[best - 1] * im[best - 1] + 1e-30), b = log(bm + 1e-30);
    double c = log(re[best + 1] * re[best + 1] + im[best + 1] * im[best + 1] + 1e-30);
    double d = a - 2 * b + c, off = d != 0 ? 0.5 * (a - c) / d : 0;
    return (best + off) * OUT_RATE / N;
}

static int cmp_d(const void *x, const void *y) { double a = *(const double *)x, b = *(const double *)y; return a < b ? -1 : a > b; }

int main(int argc, char **argv)
{
    int pitch = 0, oct = 0;
    if (argc < 6) { fprintf(stderr, "usage: see the head of audiocmp.c\n"); return 2; }
    for (int i = 6; i < argc; i++) { if (!strcmp(argv[i], "--pitch")) pitch = 1; if (!strcmp(argv[i], "--oct")) oct = 1; }
    double ra = atof(argv[2]), rb = atof(argv[4]);
    FILE *f = fopen(argv[5], "r");
    char line[1024];
    if (!f) { fprintf(stderr, "audiocmp: cannot open %s\n", argv[5]); return 2; }
    printf("%-14s %6s %6s %7s %7s %6s %5s %6s", "item", "len_a", "len_b", "db_a", "db_b", "env", "lag", "spec");
    if (pitch) printf(" %6s %7s", "pitch", "med_ct");
    printf("\n");
    while (fgets(line, sizeof line, f)) {
        char name[128];
        long sa, sb;
        double secs;
        if (sscanf(line, "%127[^,],%ld,%ld,%lf", name, &sa, &sb, &secs) != 4) continue;
        Mono a = load(argv[1], ra, sa, secs), b = load(argv[3], rb, sb, secs);
        double la = len_heard(&a), lb = len_heard(&b);
        size_t common = (size_t)((la < lb ? la : lb) * OUT_RATE);
        double dba = rms_db(a.v, 0, common ? common : a.n), dbb = rms_db(b.v, 0, common ? common : b.n);
        size_t cap = a.n / HOP + 1;
        double *ea = calloc(cap, sizeof(double)), *eb = calloc(cap, sizeof(double));
        size_t na = envelope(&a, ea, cap), nb = envelope(&b, eb, cap);
        size_t n = na < nb ? na : nb;
        double best = -2; int bl = 0;
        for (int lag = -6; lag <= 6; lag++) {
            size_t len = n - 8;
            double *x = calloc(len, sizeof(double)), *y = calloc(len, sizeof(double));
            for (size_t i = 0; i < len; i++) { x[i] = ea[i + 6]; y[i] = eb[i + 6 + lag]; }
            double c = corr(x, y, len);
            free(x); free(y);
            if (c > best) { best = c; bl = lag; }
        }
        double fa[NB], fb[NB];
        bands(&a, a.n, fa); bands(&b, b.n, fb);
        double spec = corr(fa, fb, NB);
        if (oct) {   /* B less A, in dB, by octave from 100 Hz: the mean of its six 1/6-octave bands (the bands with no sound in A are left out) */
            printf("#oct %s (dB, B less A, from 100 Hz by octave):", name);
            for (int o = 0; o < 7; o++) {
                double sum = 0; int k = 0;
                for (int j = 0; j < 6; j++) { int bi = o * 6 + j; if (bi < NB && fa[bi] > -60 && fb[bi] > -60) { sum += fb[bi] - fa[bi]; k++; } }
                if (k) printf(" %.0f:%+.1f", 100 * pow(2, o), sum / k); else printf(" %.0f:--", 100 * pow(2, o));
            }
            printf("\n");
        }
        printf("%-14s %6.2f %6.2f %7.1f %7.1f %6.3f %5d %6.3f", name, la, lb, dba, dbb, best, bl * 10, spec);
        if (pitch) {
            double diffs[4096]; int nd = 0, ok = 0, tot = 0;
            for (size_t at = 0; at + 800 + (size_t)(0.02 * OUT_RATE) < a.n && at + 800 < b.n; at += 800) {
                double la_, lb_;
                double pa = peak_hz(a.v + at, &la_);
                size_t bt = at + (size_t)(bl * 0.01 * OUT_RATE);
                if (bl < 0 && at < (size_t)(-bl * 0.01 * OUT_RATE)) continue;
                double pb = peak_hz(b.v + bt, &lb_);
                if (la_ < -50 || lb_ < -50) continue;
                double ct = 1200 * log2(pb / pa);
                tot++;
                if (fabs(ct) <= 50) ok++;
                if (fabs(ct) < 1100 && nd < 4096) diffs[nd++] = fabs(ct);
            }
            qsort(diffs, nd, sizeof(double), cmp_d);
            printf(" %6.3f %7.1f", tot ? (double)ok / tot : 0.0, nd ? diffs[nd / 2] : 0.0);
        }
        printf("\n");
        free(ea); free(eb); free(a.v); free(b.v);
    }
    fclose(f);
    return 0;
}
