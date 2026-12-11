// paints the world round the rooms: sky, moon, hills, sea, rock and castle, in flat steps of tone
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
typedef struct {
    float r, g, b;
} C;
typedef unsigned char u8;
static int W, H, CX0, CY0, ST;
static float *ROCK, *CAVE;
static int MW, MH, Q = 8;
typedef struct {
    int k;
    float x0, y0, x1, y1, p[8];
} Pr;
static Pr *PR;
static int NP;
static int **BIN, *BN;
static int BW, BH;
static float MX, MY, MR;
enum { BT = 128 };
static inline unsigned h32(int x, int y, int s) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    h *= 2654435769u;
    return h ^ (h >> 15);
}
static inline float rnd(int x, int y, int s) {
    return (h32(x, y, s) & 0xffffff) / 16777216.f;
}
static inline float cl(float x, float a, float b) {
    return x < a ? a : x > b ? b : x;
}
static inline float ss(float a, float b, float x) {
    x = cl((x - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}
static inline float mixf(float a, float b, float t) {
    return a + (b - a) * t;
}
static inline C mx(C a, C b, float t) {
    t = cl(t, 0, 1);
    return (C){a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}
static inline C hx(unsigned v) {
    return (C){(v >> 16 & 255) / 255.f, (v >> 8 & 255) / 255.f, (v & 255) / 255.f};
}
static inline float gn(float x, float y, int s) { // gradient noise
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi, u = fx * fx * fx * (fx * (fx * 6 - 15) + 10),
          v = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    float g[4];
    static const float G[16][2] = {
        {1, 0},  {.92f, .38f},   {.7f, .7f},   {.38f, .92f},   {0, 1},  {-.38f, .92f}, {-.7f, .7f}, {-.92f, .38f},
        {-1, 0}, {-.92f, -.38f}, {-.7f, -.7f}, {-.38f, -.92f}, {0, -1}, {.38f, -.92f}, {.7f, -.7f}, {.92f, -.38f}};
    for (int k = 0; k < 4; k++) {
        const float *q = G[h32(xi + (k & 1), yi + (k >> 1), s) & 15];
        g[k] = q[0] * (fx - (k & 1)) + q[1] * (fy - (k >> 1));
    }
    return 1.5f * mixf(mixf(g[0], g[1], u), mixf(g[2], g[3], u), v);
}
static float fbm(float x, float y, int o, int s) {
    float a = .5f, v = 0;
    for (int i = 0; i < o; i++) {
        v += a * gn(x, y, s + i);
        float nx = .8f * x - .6f * y, ny = .6f * x + .8f * y;
        x = nx * 2.03f + 7;
        y = ny * 2.03f + 3;
        a *= .5f;
    }
    return v;
}
// a ramp with flat steps: v 0..n-1; edges as wide as e
static C ramp(const unsigned *c, int n, float v, float e) {
    v = cl(v, 0, n - 1.001f);
    int i = (int)v;
    float f = v - i;
    return mx(hx(c[i]), hx(c[i + 1]), ss(1 - e, 1, f));
}
static const unsigned SKY[] = {0x04061a, 0x080c2b, 0x0d1440, 0x151f5c, 0x1e2c7c,
                               0x2b3f9f, 0x4460c8, 0x7c9af0, 0xc2d4ff};
static const unsigned VIO[] = {0x07060f, 0x110e1c, 0x1d182c, 0x2d253e, 0x413449,
                               0x5b4759, 0x7b5f6b, 0xa58682, 0xcfb09c};
static const unsigned PNK[] = {0x0b0714, 0x1a0f26, 0x31193d, 0x52275a, 0x7a3c78,
                               0xa45a94, 0xc981b0, 0xe8b0cf, 0xf9d8e6};
static const unsigned GLD[] = {0x0b0910, 0x1a1518, 0x2d2524, 0x473a32, 0x675343,
                               0x8c7150, 0xb4955f, 0xd8bd7a, 0xf2e0a8};
static const unsigned ROF[] = {0x03090d, 0x061418, 0x082422, 0x0a382d, 0x0f5238,
                               0x187044, 0x2f9254, 0x66b76c, 0xa5d88e};
static const unsigned RCK[] = {0x06060f, 0x0d0d1b, 0x161629, 0x222139, 0x322e4b,
                               0x473f5c, 0x62546c, 0x83707c, 0xa8958f};
static const unsigned ERT[] = {0x07060c, 0x100d16, 0x1b1622, 0x29202e, 0x3a2d38,
                               0x503e44, 0x6b5551, 0x8c7262, 0xb29678};
static const unsigned SEA_[] = {0x030716, 0x060f2a, 0x0a1a42, 0x10285f, 0x1a3c82,
                                0x2c5aad, 0x5589d8, 0x9cc4ff, 0xe0eeff};
static const unsigned WOD[] = {0x08060a, 0x140d10, 0x241616, 0x38221d, 0x523325,
                               0x704a30, 0x93683f, 0xb88d58, 0xd8b47c};
static const unsigned *PAL[] = {VIO, PNK, GLD, RCK, WOD};
static float smp(const float *m, float x, float y) {
    x = (x - CX0) / Q - .5f;
    y = (y - CY0) / Q - .5f;
    x = cl(x, 0, MW - 1.01f);
    y = cl(y, 0, MH - 1.01f);
    int i = x, j = y;
    float u = x - i, v = y - j;
    const float *a = m + (size_t)j * MW + i, *b = a + MW;
    return mixf(mixf(a[0], a[1], u), mixf(b[0], b[1], u), v);
}
#define HZ 3640.f
#define WF 4336.f
static float lerpt(const float *t, int n, float x) {
    if (x <= t[0])
        return t[1];
    for (int i = 1; i < n; i++)
        if (x < t[i * 2])
            return mixf(t[i * 2 - 1], t[i * 2 + 1], (x - t[i * 2 - 2]) / (t[i * 2] - t[i * 2 - 2]));
    return t[n * 2 - 1];
}
static const float FGT[] = {-1900, 2150, 8000,  2050, 12500, 2300, 14600, 2600,
                            16500, 3350, 18400, 4250, 19600, 4800, 21000, 5500};
static float FG(float x) {
    return lerpt(FGT, 8, x);
}
static C sky(float x, float y) {
    float dx = x - MX, dy = y - MY, d = sqrtf(dx * dx + dy * dy);
    float wx = fbm(x / 2100, y / 1300, 4, 11) * 1.5f, wy = fbm(x / 2100 + 9, y / 1300 + 4, 4, 19) * 1.2f;
    float c = fbm(x / 2300 + wx, y / 900 + wy, 7, 31);
    float c2 = fbm(x / 900 + wx * 1.3f + 5, y / 380 + wy * 1.7f, 6, 47);
    float glow = expf(-d / 2600.f) * 2.6f + expf(-d / 6500.f) * 1.4f;
    float keep =
        expf(-((x - 25200) * (x - 25200) / (4600.f * 4600) + (y + 2200) * (y + 2200) / (1900.f * 1900))) * 1.7f;
    float ch = expf(-((x - 34000) * (x - 34000) / (3600.f * 3600) + (y + 600) * (y + 600) / (2200.f * 2200))) * 1.2f;
    float v = 1.35f + c * 3.0f + c2 * 1.5f + glow * (.55f + c * 1.5f) + (keep + ch) * (.55f + c * 2.f);
    float sea = ss(27500, 30000, x);
    float low = mixf(ss(-1900, 250, y), ss(600, HZ, y), sea);
    v += low * 1.5f;
    v -= ss(-2700, -4000, y) * .9f;
    // bright veins where two cloud banks meet
    float rg = 1 - fabsf(fbm(x / 1500 + wx * 1.2f, y / 560 + wy, 5, 71)) * 7.f;
    rg = cl(rg, 0, 1);
    v += rg * rg * (.35f + .75f * (keep + ch) + .35f * glow) * ss(-.12f, .25f, c);
    C s = ramp(SKY, 9, v, .16f);
    // fire over the town, green low light over the valley, violet over the harbour
    float f = expf(-((x - 1500) * (x - 1500) / (2600.f * 2600))) * ss(-1500, 250, y) * (1 - ss(240, 520, y));
    f *= .75f + .8f * c;
    static const unsigned FI[] = {0x0a0410, 0x1d0714, 0x3a0c15, 0x671413, 0x9c2412, 0xd2451a, 0xf57f2b, 0xffb75a};
    if (f > .02f)
        s = mx(s, ramp(FI, 8, f * 5.2f + c * 2.2f + c2 * 1.1f, .16f), cl(f * 1.6f, 0, .96f));
    float g = ss(-1500, 350, y) * ss(3500, 7500, x) * (1 - ss(18500, 24500, x));
    static const unsigned GR[] = {0x071026, 0x0a1d33, 0x0d3040, 0x12494a, 0x1f6a55, 0x3f9467, 0x7cc088};
    if (g > .01f)
        s = mx(s, ramp(GR, 7, g * 4.2f + c * 2.4f + c2, .16f), g * .9f);
    float vi = ss(400, HZ, y) * ss(24500, 28500, x);
    static const unsigned VV[] = {0x0b0a2c, 0x1a1248, 0x311c6a, 0x52298a, 0x7d3ba0, 0xb05cb0, 0xe192bd};
    if (vi > .01f)
        s = mx(s, ramp(VV, 7, vi * 4.1f + c * 2.8f + c2 * 1.4f, .16f), vi * .85f);
    // stars, where the sky is dark
    int sx = floorf(x / 90), sy = floorf(y / 90);
    if (v < 2.6f && y < 2500) {
        float a = rnd(sx, sy, 5);
        if (a < .22f) {
            float px = (sx + .15f + .7f * rnd(sx, sy, 6)) * 90, py = (sy + .15f + .7f * rnd(sx, sy, 7)) * 90,
                  r = 1.2f + rnd(sx, sy, 8) * 2.2f;
            float q = hypotf(x - px, y - py);
            float e = 1 - ss(r - .6f, r + .6f, q) + .25f * expf(-q / (r * 2.5f));
            s = mx(s, hx(0xdfe8ff), e * (.35f + .65f * rnd(sx, sy, 9)) * (1 - cl(f * 2.2f, 0, 1)));
        }
    }
    // the moon: a crescent with painted seas, thin cloud across it
    if (d < MR * 1.6f) {
        float R = MR;
        C m;
        float ex = x - (MX - R * .42f), ey = y - (MY - R * .12f), dd = sqrtf(ex * ex + ey * ey);
        float lit = ss(R * .90f, R * 1.06f, dd);
        float t = fbm(dx / R * 1.9f + 3, dy / R * 1.9f, 6, 90) * 3.2f + fbm(dx / R * 6, dy / R * 6, 4, 95) * 1.5f;
        static const unsigned MO[] = {0x1b2a66, 0x2c4391, 0x4565b8, 0x6d8fd8, 0x9db8ee, 0xc9dafa, 0xeef4ff, 0xffffff};
        static const unsigned MD[] = {0x080d2c, 0x0c133a, 0x111b4b, 0x18255f, 0x203173};
        float cr = 0;
        for (int k = 0; k < 9; k++) {
            float qx = (rnd(k, 1, 77) - .1f) * R * 1.2f, qy = (rnd(k, 2, 77) - .5f) * R * 1.7f,
                  qr = R * (.04f + .09f * rnd(k, 3, 77)), q = hypotf(dx - qx, dy - qy) / qr;
            cr += q < 1 ? -.9f * (1 - q * q * .3f) : (q < 1.25f ? .9f * (1.25f - q) * 4 : 0);
        }
        m = mx(ramp(MD, 5, 1.6f + t, .15f), ramp(MO, 8, 3.3f + lit * 2.1f + t + cr, .15f), lit);
        float in = 1 - ss(R - 1.5f, R + 1.5f, d);
        float cov = ss(.10f, .22f, c2 * .8f + c * .5f + .45f * ss(.25f, .95f, dy / R) - .12f);
        s = mx(s, m, in * (1 - .93f * cov));
        if (d > R)
            s = mx(s, hx(0x8fb0ff), .40f * expf(-(d - R) / (R * .16f)) * (.5f + .5f * (dx / d)));
    }
    return s;
}
static float pines(float x, float base, float sz, int s) { // the top line of a wood: returns height above base
    float m = 0;
    for (int L = 0; L < 2; L++) {
        float w = sz * (.42f + .13f * L);
        int i = floorf(x / w + L * .5f);
        for (int k = -1; k <= 1; k++) {
            float cx = (i + k + .5f - L * .5f + (rnd(i + k, L, s) - .5f) * .6f) * w,
                  hh = sz * (.55f + .75f * rnd(i + k, L, s + 1));
            float u = fabsf(x - cx) / (w * .62f);
            if (u < 1) {
                float t = (1 - u) * hh;
                float st = hh * .17f;
                t = floorf(t / st) * st + (t - floorf(t / st) * st) * .45f;
                if (t > m)
                    m = t;
            }
        }
    }
    return m;
}
static C hills(C s, float x, float y) {
    float west = 1 - ss(24000, 26000, x);
    if (west > .5f) {
        if (y < -1500)
            return s;
        for (int k = 0; k < 3; k++) {
            float b = -330 + k * 210;
            float n = fbm(x / (2300 - k * 350) + k * 17, k * 3.1f, 7, 120 + k);
            float top = b - (1 - fabsf(n) * 2.0f) * (760 - k * 190) + ss(9000, 2500, x) * 260;
            if (y > top) {
                float dpt = y - top;
                float ax = x / 520 + fbm(x / 900, y / 700, 3, 145) * .8f + k * 9, ay = y / 820;
                float r0 = 1 - 2.6f * fabsf(fbm(ax, ay, 6, 140 + k)),
                      r1 = 1 - 2.6f * fabsf(fbm(ax + .07f, ay, 6, 140 + k));
                float sd = cl((MX - x) / 1800, -1, 1);
                float nx = (r0 - r1) * sd * 5.5f + (r0 - .5f) * .9f;
                float v = 1.5f + k * .1f + nx * .8f + 1.3f * expf(-dpt / 130.f);
                static const unsigned A[] = {0x0c1433, 0x122046, 0x1a2d5c, 0x26407a, 0x3a5a9a, 0x6184c0, 0x9db9e4};
                C c = ramp(A, 7, v + .4f, .2f);
                C mist = mx(hx(0x5a2030), hx(0x2b7f74), ss(3500, 7000, x));
                c = mx(c, mist, .72f * ss(0, 620, dpt));
                s = mx(s, c, cl((y - top) / 2.f, 0, 1));
            }
        }
        for (int k = 0; k < 4; k++) {
            float b = 40 + k * 150;
            float n = fbm(x / (2300 - k * 250) + k * 31, 1.7f * k, 4, 200 + k);
            float sz = 44 + k * k * 8;
            float g = b + n * 260;
            float top = g - pines(x, g, sz, 300 + k * 7);
            if (y > top) {
                float dpt = y - top;
                float inn = 0;
                for (int r = 1; r < 6; r++) {
                    float gg = g + r * sz * .62f + fbm(x / 400, r * 2.f, 2, 230 + k) * sz;
                    float tt = gg - pines(x + r * 377, gg, sz * (1 + .06f * r), 340 + k * 7 + r);
                    if (y > tt)
                        inn = r + cl(1 - (y - tt) / (sz * .5f), 0, 1) * 1.1f;
                }
                static const unsigned T[] = {0x03080f, 0x061218, 0x0a2023, 0x0f302f, 0x17453c, 0x2a6350, 0x4d8a69};
                float v = 3.5f - k * .5f + (dpt < 3 ? 1.1f : 0) + fbm(x / 700, y / 300, 3, 260) * 1.6f +
                          (inn - floorf(inn)) * 1.2f - inn * .10f;
                C c = ramp(T, 7, v, .2f);
                C mist = mx(hx(0x4a2030), hx(0x3d8f78), ss(3500, 7000, x));
                float m = .8f * ss(sz * 1.1f, sz * 1.1f + 260, dpt) * (1 - k * .15f) *
                          (.75f + .9f * fbm(x / 900, y / 160, 4, 270));
                c = mx(c, mist, cl(m, 0, .9f));
                s = mx(s, c, cl(dpt, 0, 1));
            }
        }
        return s;
    }
    if (y < 2300)
        return s;
    for (int k = 0; k < 2; k++) {
        float b = HZ - 260 + k * 150;
        float n = fbm(x / (1700 - k * 350) + k * 17, k * 3.1f, 7, 120 + k);
        float top = b - (1 - fabsf(n) * 2.0f) * (640 - k * 250) +
                    ss(31000, 34500, x) * (1 - k * .4f) * 300 * (.5f + .5f * sinf(x / 900));
        if (y > top && y < HZ + 20) {
            float dpt = y - top;
            float ax = x / 520 + fbm(x / 900, y / 700, 3, 145) * .8f + k * 9, ay = y / 820;
            float r0 = 1 - 2.6f * fabsf(fbm(ax, ay, 6, 140 + k)), r1 = 1 - 2.6f * fabsf(fbm(ax + .07f, ay, 6, 140 + k));
            float nx = (r1 - r0) * -5.5f + (r0 - .5f) * .9f;
            float v = 1.5f + k * .1f + nx * .8f + 1.3f * expf(-dpt / 130.f);
            static const unsigned A[] = {0x0c1433, 0x122046, 0x1a2d5c, 0x26407a, 0x3a5a9a, 0x6184c0, 0x9db9e4};
            C c = ramp(A, 7, v + .4f, .2f);
            c = mx(c, hx(0x5a3c93), .75f * ss(0, 520, dpt));
            s = mx(s, c, cl((y - top) / 2.f, 0, 1));
        }
    }
    return s;
}
static C fgwood(C s, float x, float y) { // the low country in front of the cliff
    float F = FG(x);
    if (y < F - 600)
        return s;
    for (int k = 0; k < 6; k++) {
        float b = F + k * 390;
        float n = fbm(x / (2600 - k * 250) + k * 31, 1.7f * k, 4, 900 + k);
        float sz = 52 + k * k * 9;
        float g = b + n * 330;
        float top = g - pines(x, g, sz, 930 + k * 7);
        if (y > top) {
            float dpt = y - top;
            float inn = 0;
            for (int r = 1; r < 7; r++) {
                float gg = g + r * sz * .62f + fbm(x / 400, r * 2.f, 2, 960 + k) * sz;
                float tt = gg - pines(x + r * 377, gg, sz * (1 + .06f * r), 970 + k * 7 + r);
                if (y > tt)
                    inn = r + cl(1 - (y - tt) / (sz * .5f), 0, 1) * 1.1f;
            }
            static const unsigned T[] = {0x03080f, 0x061218, 0x0a2023, 0x0f302f, 0x17453c, 0x2a6350, 0x4d8a69};
            float v = 3.7f - k * .5f + (dpt < 3 ? 1.1f : 0) + fbm(x / 700, y / 300, 3, 990) * 1.6f +
                      (inn - floorf(inn)) * 1.2f - inn * .10f;
            C c = ramp(T, 7, v, .2f);
            C mist = mx(hx(0x3d8f78), hx(0x2b5f86), ss(10000, 17000, x));
            float m = .85f * ss(sz * 1.2f, sz * 1.2f + 360, dpt) * (1 - k * .13f) *
                      (.75f + .9f * fbm(x / 900, y / 160, 4, 995));
            c = mx(c, mist, cl(m, 0, .9f));
            s = mx(s, c, cl(dpt, 0, 1));
        }
    }
    return s;
}
static C water(C s, float x, float y) { // the sea, from the horizon forward
    if (y < HZ || x < 17500)
        return s;
    float dep = (y - HZ) / 1100.f;
    float sc = .05f + dep;
    float a = fbm(x / (1500 * sc + 60), y / (75 * sc + 7), 5, 400),
          bn = fbm(x / (420 * sc + 30), y / (26 * sc + 4), 4, 410);
    float v = 3.6f - dep * 2.1f + a * 3.2f + bn * 2.0f;
    float mlane = expf(-powf((x - MX) / (500 + 1500 * dep), 2));
    v += mlane * (1.6f + bn * 5.f);
    if (y - HZ < 5)
        v += 1.5f;
    C c = ramp(SEA_, 9, v, .18f);
    C vi = hx(0x6a3a9e);
    c = mx(c, vi, .33f * expf(-dep * 3.f));
    return c;
}
// --- rock: broad split planes, each catching the moon its own way
static void cell(float x, float y, int s, float *id, float *e, float *nx, float *ny) {
    int i = floorf(x), j = floorf(y);
    float d1 = 9, d2 = 9;
    int bi = 0, bj = 0;
    for (int a = -1; a <= 1; a++)
        for (int b = -1; b <= 1; b++) {
            float px = i + a + .12f + .76f * rnd(i + a, j + b, s), py = j + b + .12f + .76f * rnd(i + a, j + b, s + 1),
                  q = hypotf(px - x, py - y);
            if (q < d1) {
                d2 = d1;
                d1 = q;
                bi = i + a;
                bj = j + b;
            } else if (q < d2)
                d2 = q;
        }
    *id = rnd(bi, bj, s + 2);
    *e = d2 - d1;
    *nx = rnd(bi, bj, s + 3) * 2 - 1;
    *ny = rnd(bi, bj, s + 4) * 2 - 1;
}
static C rock(float x, float y, float d) {
    float wx = fbm(x / 420, y / 420, 4, 500) * 1.1f, wy = fbm(x / 420 + 5, y / 420 + 8, 4, 510) * 1.1f;
    float lx = (MX - x) / 6000.f;
    lx = cl(lx, -1, 1);
    float ly = -.65f;
    float id, e, nx, ny;
    cell(x / 330 + wx * .8f, y / 620 + wy * .7f, 520, &id, &e, &nx, &ny);
    float v = 3.0f + (nx * lx * 1.25f + ny * ly * 1.0f) * 1.1f;
    float crack = 1 - ss(.0f, .055f, e);
    cell(x / 118 + wx * 1.1f, y / 190 + wy, 540, &id, &e, &nx, &ny);
    v += (nx * lx + ny * ly) * .85f;
    float c2 = 1 - ss(.0f, .06f, e);
    cell(x / 40 + wx * 2, y / 58 + wy * 2, 560, &id, &e, &nx, &ny);
    v += (nx * lx + ny * ly) * .42f * ss(-.1f, .3f, fbm(x / 500, y / 500, 3, 570));
    v += fbm(x / 1700, y / 1300, 4, 580) * 3.4f;
    v -= crack * 1.5f + c2 * .7f * ss(-.2f, .2f, fbm(x / 300, y / 300, 2, 590));
    v -= ss(60, 1500, d) * 1.5f;
    v += 1.5f * (1 - ss(0, 16, d));
    float warm = ss(-.1f, .35f, fbm(x / 2600 + 3, y / 2000, 3, 600));
    C a = ramp(RCK, 9, v, .2f), b = ramp(ERT, 9, v, .2f);
    C c = mx(a, b, warm * .9f);
    float green = ss(.12f, .35f, fbm(x / 800 + 20, y / 500, 4, 610) - ss(0, 900, d) * .3f);
    static const unsigned MOS[] = {0x050a0c, 0x0a1614, 0x10261d, 0x193a28, 0x275237,
                                   0x41714a, 0x6b9a63, 0x9cc083, 0xcfe3aa};
    c = mx(c, ramp(MOS, 9, v, .2f), green * .65f);
    return c;
}
// --- masonry
static float brick(float x, float y, float ch, float bw, int s, float *tone) {
    int r = floorf(y / ch);
    float off = rnd(r, 3, s) * bw;
    float u = (x + off) / bw;
    int c = floorf(u);
    float jw = .16f * (rnd(c, r, s + 1) - .5f);
    float fx = u - c;
    float nextj = .16f * (rnd(c + 1, r, s + 1) - .5f);
    if (fx < jw) {
        c--;
        fx += 1;
    } else if (fx > 1 + nextj) {
        c++;
        fx -= 1;
    }
    float ex =
        fminf(fabsf(fx - .16f * (rnd(c, r, s + 1) - .5f)), fabsf(1 + .16f * (rnd(c + 1, r, s + 1) - .5f) - fx)) * bw;
    float fy = (y - r * ch);
    float ey = fminf(fy, ch - fy);
    *tone = rnd(c, r, s + 2) - .5f;
    float m = fminf(ex, ey);
    float edge = (fy < 3.f || ex < 2.f && 0) ? 1 : 0;
    (void)edge;
    return m;
}
static float stone(float x, float y, int s) { // relief of a dressed wall, in steps of tone
    float t, m = brick(x, y, 24, 58, s, &t);
    float show = ss(-.16f, .2f, fbm(x / 210, y / 170, 4, s + 7));
    float v = t * 1.15f * show;
    v -= (1 - ss(.8f, 2.6f, m)) * 1.15f * show;
    float yy = y - floorf(y / 24) * 24;
    if (yy > 2.4f && yy < 5.2f)
        v += .55f * show;
    v += fbm(x / 520, y / 420, 5, s + 9) * 2.3f;
    v += fbm(x / 60, y / 46, 3, s + 10) * .6f;
    float drip = fbm(x / 34, y / 620, 3, s + 12);
    v -= ss(.12f, .4f, drip) * .8f;
    return v;
}
static float
arch(float u, float v, float w, float h,
     int pt) { // distance inside a window with a pointed or round head; u from its centre, v down from its top
    float a = w * .5f;
    float q;
    if (v >= 0 && v < h) {
        float head = pt ? w * 1.0f : a;
        if (v > head)
            q = a - fabsf(u);
        else if (pt) {
            float R = w * 1.25f;
            float cx = R - a;
            float dd = hypotf(fabsf(u) + cx, (head - v) * R / sqrtf(R * R - cx * cx) * 1.0f);
            q = R - dd;
        } else
            q = a - hypotf(u, head - v);
        return fminf(q, fminf(h - v, q));
    }
    return -1;
}
static int lit(int i, int j, int s, float f) {
    return rnd(i, j, s) < f;
}
static void window(C *c, float *lum, float u, float v, float w, float h, int on, int kind,
                   const unsigned *pal) { // u from centre, v from top
    float o = arch(u, v + 7, w + 14, h + 14, kind);
    if (o < 0)
        return;
    float q = arch(u, v, w, h, kind);
    if (q < 0) {
        *c = ramp(pal, 9, o < 2.2f ? 1.2f : (u < 0 ? 5.8f : 4.6f), .2f);
        return;
    }
    C in;
    if (on) {
        static const unsigned L[] = {0x7a3a12, 0xb8641c, 0xe89a34, 0xffcf6e, 0xfff2bd};
        in = ramp(L, 5, 2.6f + 1.6f * (1 - fabsf(u) / (w * .5f)) - 1.3f * fabsf(v / h - .55f) * 2, .25f);
    } else {
        in = hx(q < 5 && u < 0 ? 0x040410 : 0x0a0d24);
        if (v / h < .5f + .3f * u / w && q > 5)
            in = hx(0x151c44);
    }
    float gm = fmodf(v + 400, w * .55f);
    if (fabsf(u) < 1.6f || gm < 2.6f)
        in = mx(in, hx(0x08060e), .85f);
    *c = in;
    (void)lum;
}
static float glowW(float u, float v, float w, float h) {
    float dx = fmaxf(fabsf(u) - w * .5f, 0), dy = fmaxf(fmaxf(-v, v - h), 0);
    return expf(-hypotf(dx, dy) / (w * .9f));
}
static float lightside(float x) {
    return cl((MX - x) / 7000.f, -1, 1);
}
static float ROOMD(float x, float y);
static float *RD;
static int torch(C *c, float u, float v) {
    float q = hypotf(u, v * .8f);
    if (q < 90) {
        C f = hx(0xff9a3c);
        *c = mx(*c, f, .55f * expf(-q / 30.f));
    }
    if (fabsf(u) < 2.5f && v > 0 && v < 26) {
        *c = hx(0x2a1a12);
        return 1;
    }
    float w = 8 * (1 - cl(-v / 24, 0, 1));
    if (v < 2 && v > -24 && fabsf(u + 2 * sinf(v * .4f)) < w) {
        *c = hx(v > -11 && fabsf(u) < w * .5f ? 0xfff3b0 : 0xffa336);
        return 1;
    }
    return 0;
}
static void prim(const Pr *p, float x, float y, C *c) {
    float x0 = p->x0, y0 = p->y0, x1 = p->x1, y1 = p->y1;
    const float *a = p->p;
    switch (p->k) {
    case 0: { // wall: pal, shade, crenel, window kind, dx, dy, lit, seed
        if (x < x0 || x > x1 || y > y1)
            return;
        if (y > y1 - 150 && fabsf(y1 - 4350) > 10) {
            float rk = smp(ROCK, x, y);
            if (rk > 30 && y > y1 - 58 - fbm(x / 120, 3.f, 4, 21) * 110 - fbm(x / 22, 5.f, 2, 22) * 14)
                return;
        }
        int cr = a[2];
        float w = x1 - x0;
        float n = fmaxf(1, roundf(w / 74));
        float per = w / n;
        if (y < y0) {
            if (!cr || y < y0 - 40)
                return;
            float u = fmodf(x - x0, per);
            if (u > per * .58f && x < x1 - per * .0f)
                return;
        }
        const unsigned *pal = PAL[(int)a[0]];
        int s = (int)a[7];
        float ls = lightside(x);
        float v = a[1] + stone(x, y, 900 + s * 13);
        float vv = y - y0;
        if (y < y0) {
            float u = fmodf(x - x0, per);
            v += (y < y0 - 33) ? 1.7f : 0;
            if (u < 4)
                v += ls < 0 ? 1.1f : -1;
            if (u > per * .58f - 5)
                v += ls > 0 ? 1.1f : -1.2f;
        }
        if (cr && vv >= 0) {
            if (vv < 5)
                v += 1.4f;
            else if (vv < 52 && vv > 14) {
                float u = fmodf(x - x0, 37) - 18.5f;
                float q = arch(u, vv - 16, 25, 40, 0);
                if (q >= 0)
                    v -= 2.2f;
                else
                    v += .6f;
            } else if (vv >= 52 && vv < 86)
                v -= 1.6f * (1 - (vv - 52) / 34);
        }
        float sc = fmodf(vv, 448);
        if (vv > 200 && w > 500) {
            if (sc < 9)
                v += 1.5f;
            else if (sc < 26)
                v += .7f;
            else if (sc < 34)
                v -= 1.6f;
        }
        float ex = fminf(x - x0, x1 - x);
        if (ex < 22) {
            int r = floorf(y / 48);
            float qw = (r & 1) ? 22 : 14;
            if (ex < qw)
                v += ((ls > 0) == (x1 - x < x - x0)) ? 1.2f : -.4f;
            if (ex < 2.5f)
                v -= .8f;
        }
        v += .9f * ss(0, 700, vv) * 0;
        *c = ramp(pal, 9, v, .2f);
        if (a[3] > 0 && RD) {
            float dx = a[4], dy = a[5];
            int nx = floorf((w - 60) / dx);
            if (nx < 1)
                nx = 1;
            float ox = x0 + (w - nx * dx) / 2;
            int i = floorf((x - ox) / dx), j = floorf((vv - 110) / dy);
            if (i >= 0 && i < nx && j >= 0 && vv > 110) {
                int k = (int)a[3];
                float cx = ox + (i + .5f) * dx, ty = y0 + 110 + j * dy + dy * .5f;
                float hh = k == 1 ? 92 : k == 2 ? 190 : k == 3 ? 54 : 130;
                ty -= hh * .5f;
                if (ty + hh + 30 < y1 && ty > y0 + 96) {
                    float clear = 1;
                    for (int q = -1; q <= 1; q++)
                        for (int r = 0; r <= 2; r++)
                            if (ROOMD(cx + q * (k == 2 ? 60 : 48), ty + r * hh * .5f) < 46)
                                clear = 0;
                    if (clear) {
                        int on = lit(i, j, s + 50, a[6]);
                        float u = x - cx, vw = y - ty;
                        float ff = ss(0, .34f, .5f - fabsf(u) / dx) *
                                   ss(0, .30f, fminf(fmodf(vv - 110, dy), dy - fmodf(vv - 110, dy)) / dy);
                        if (k == 1) {
                            float tu = u - roundf(cl(u / 34, -1, 1)) * 34;
                            if (on)
                                *c = mx(*c, hx(0xe07a2a), ff * .6f * glowW(u, vw, 100, hh));
                            window(c, 0, tu, vw - (fabsf(u) > 17 ? 10 : 0), 20, hh - (fabsf(u) > 17 ? 10 : 0), on, 1,
                                   pal);
                        } else {
                            float ww = k == 2 ? 84 : k == 3 ? 16 : 44;
                            if (on)
                                *c = mx(*c, hx(0xe07a2a), ff * .6f * glowW(u, vw, ww, hh));
                            window(c, 0, u, vw, ww, hh, on, 1, pal);
                        }
                    }
                }
            }
        }
        return;
    }
    case 1: { // round tower: roof h, overhang, pal, shade, hang, window dy, lit, seed
        float cx = (x0 + x1) * .5f, hw = (x1 - x0) * .5f;
        float u = x - cx;
        const unsigned *pal = PAL[(int)a[2]];
        int s = a[7];
        float rh = a[0], ov = a[1];
        float ls = lightside(cx);
        if (fabsf(ls) < .25f)
            ls = ls < 0 ? -.25f : .25f;
        ls = ls > 0 ? 1 : -1;
        if (y < y0 && rh > 0) {
            float t = (y - (y0 - rh)) / rh;
            if (y < y0 - rh - 46)
                return;
            if (t < 0.02f) {
                float q = y - (y0 - rh);
                if (fabsf(u) < 2.4f || hypotf(u, q + 16) < 7 || (fabsf(q + 30) < 2.2f && fabsf(u) < 11)) {
                    *c = hx(u * ls > 0 ? 0x5f7f7a : 0x0a1218);
                }
                if (t < 0)
                    return;
            }
            float rw = (hw + ov) * (.03f + .62f * t + .35f * powf(t, 4.f));
            if (fabsf(u) > rw)
                return;
            float n = u / rw;
            float tl = 26 * (.35f + .65f * t) * fmaxf(.6f, hw / 120);
            float bow = sqrtf(fmaxf(0, 1 - n * n)) * rw * .10f;
            float ry = (y + (-bow) * 1.f + bow * 0) - (y0 - rh) - 0;
            float yy = y - bow;
            int r = floorf(yy / tl);
            float an = asinf(cl(n, -1, 1));
            float k = fmaxf(5, roundf(2 * rw / (tl * 1.15f)));
            (void)ry;
            float q = an / 3.14159f * k + (r & 1) * .5f;
            int qi = floorf(q);
            float fq = q - qi, fy = yy / tl - r;
            float v = 2.6f + n * ls * 2.4f - .9f * (n * ls > .8f) + (rnd(qi, r, s) - .5f) * 1.3f;
            float ed = hypotf((fq - .5f) * 2, 0);
            if (fy > 1 - .22f * (1 + ed * ed * 0) && 1)
                v -= 1.1f;
            if (fq < .08f)
                v -= .8f;
            v += ss(.45f, 1.f, t) * .9f;
            v += fbm(x / 90, y / 160, 3, s + 30) * 1.6f;
            if (rw - fabsf(u) < 2.5f)
                v += n * ls > 0 ? 2.2f : -1;
            if (y > y0 - 7)
                v -= 2;
            *c = ramp(ROF, 9, v, .22f);
            return;
        }
        float hang = a[4];
        if (hang <= 0 && y > y1 - 120 && y < y1 && fabsf(y1 - 4350) > 10) {
            float rk = smp(ROCK, x, y);
            if (rk > 30 && y > y1 - 40 - fbm(x / 90, 9.f, 4, 23) * 80)
                return;
        }
        float yb = y1;
        float w = hw;
        if (y > y1) {
            if (hang <= 0 || y > y1 + hang)
                return;
            float t = (y - y1) / hang;
            w = hw * (1 - t) * (1 + .35f * t);
            int ring = floorf(t * 7);
            float ft = t * 7 - ring;
            w = hw * (1 - (ring + .15f) / 7.f * .93f) * (1.f - .05f * ft);
            yb = y1 + hang;
        }
        float head = 0;
        if (rh <= 0) {
            if (y < y0) {
                if (y < y0 - 38)
                    return;
                float an = asinf(cl(u / (hw + 14), -1, 1)) / 3.14159f * 5 + .5f;
                if (an - floorf(an) > .58f)
                    return;
            }
        }
        if (y < y0 + 96) {
            w = hw + 14;
            head = 1;
        }
        if (fabsf(u) > w)
            return;
        float n = u / w;
        float an = asinf(cl(n, -1, 1));
        float v = a[3] + n * ls * 2.0f - (n * ls > .86f ? 0.9f : 0) - (n * ls < -.55f ? .9f : 0);
        v += stone(cx + an * w * 1.0f + s * 777, y - sqrtf(1 - n * n) * w * .06f, 1500 + s * 7) * .95f;
        if (w - fabsf(u) < 3)
            v += n * ls > 0 ? 1.4f : -1;
        float vv = y - y0;
        if (rh > 0 && vv >= 0 && vv < 26)
            v -= 2.4f * (1 - vv / 26);
        if (head && vv > 66) {
            float q = an / 3.14159f * 7 + .5f;
            float fu = (q - floorf(q) - .5f) * w * .42f;
            if (arch(fu, vv - 66, w * .28f, 40, 0) >= 0)
                v -= 2.2f;
        } else if (!head && vv < 130)
            v -= 1.8f * (1 - (vv - 96) / 34);
        float sc = fmodf(vv + 200, 640);
        if (vv > 140 && y < y1) {
            if (sc < 8)
                v += 1.5f;
            else if (sc < 22)
                v += .6f;
            else if (sc < 30)
                v -= 1.6f;
        }
        if (y > y1) {
            float t = (y - y1) / hang * 7;
            float ft = t - floorf(t);
            v += ft < .22f ? 1.3f : ft > .75f ? -1.7f : 0;
        }
        *c = ramp(pal, 9, v, .2f);
        if (a[5] > 0 && vv > 120 && y < y1) {
            int j = floorf((vv - 130) / a[5]);
            float ty = y0 + 130 + j * a[5] + a[5] * .35f;
            float ww = fmaxf(13, hw * .24f), hh = ww * 3.1f;
            if (ty + hh + 20 < y1 && (!RD || (ROOMD(cx, ty) > 40 && ROOMD(cx, ty + hh) > 40)))
                for (int k = -1; k <= 1; k++) {
                    if (k == 0 && hw < 40 && 0)
                        continue;
                    float ux = u - sinf(k * .85f) * w;
                    float sq = k ? .72f : 1;
                    int on = lit(k, j, s + 60, a[6]);
                    if (on)
                        *c = mx(*c, hx(0xe07a2a),
                                .45f * ss(0, 60, y - y0 - 100) *
                                    ss(0, .25f, fminf(fmodf(vv - 130, a[5]), a[5] - fmodf(vv - 130, a[5])) / a[5]) *
                                    glowW(ux, y - ty, ww * sq, hh));
                    window(c, 0, ux, y - ty, ww * sq, hh, on, 1, pal);
                }
        }
        return;
    }
    case 2: { // steep hall roof: inset left, inset right, seed, dormers
        if (y < y0 || y > y1 || x < x0 || x > x1)
            return;
        float t = (y - y0) / (y1 - y0);
        float l = x0 + a[0] * (1 - t), r = x1 - a[1] * (1 - t);
        float ls = lightside(x);
        if (x < l || x > r)
            return;
        int s = a[2];
        float th = 20;
        int rr = floorf(y / th);
        float q = x / 30 + (rr & 1) * .5f;
        int qi = floorf(q);
        float fq = q - qi, fy = y / th - rr;
        float v = 2.1f + (rnd(qi, rr, s) - .5f) * 1.1f + fbm(x / 420, y / 150, 4, s + 1) * 3.f + t * .9f;
        if (fy > .8f)
            v -= 1;
        if (fq < .07f)
            v -= .7f;
        if (y - y0 < 7)
            v += 2.6f;
        if (x - l < 5)
            v += ls < 0 ? 2 : -1;
        if (r - x < 5)
            v += ls > 0 ? 2 : -1;
        if (y > y1 - 8)
            v -= 2;
        *c = ramp(ROF, 9, v, .22f);
        if (a[3] > 0) {
            float per = a[3];
            float w = x1 - x0;
            int n = floorf((w - a[0] - a[1]) / per);
            if (n > 0) {
                float ox = x0 + a[0] + ((w - a[0] - a[1]) - n * per) / 2;
                int i = floorf((x - ox) / per);
                if (i >= 0 && i < n) {
                    float u = x - (ox + (i + .5f) * per);
                    float by = y0 + (y1 - y0) * .82f, hh = (y1 - y0) * .5f;
                    float vy = y - (by - hh);
                    if (vy > 0 && y < by) {
                        float g = hh * .42f;
                        float ww = 34;
                        if (vy < g) {
                            if (fabsf(u) < (ww + 9) * vy / g)
                                *c = ramp(ROF, 9, (u * ls > 0 ? 4.6f : 1.6f) + (fmodf(vy, 11) < 2 ? -.8f : 0), .2f);
                        } else if (fabsf(u) < ww) {
                            *c = ramp(VIO, 9, u * ls > 0 ? 4.6f : 3.2f, .2f);
                            window(c, 0, u, vy - g - 8, 30, hh - g - 18, lit(i, 1, s, .5f), 1, VIO);
                        }
                    }
                }
            }
        }
        return;
    }
    case 3:
    case 4: { // stairwell / gallery: warm, flight height, seed
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        float ex = fminf(fminf(x - x0, x1 - x), fminf(y - y0, y1 - y));
        if (ex < 12) {
            float t;
            float m = brick(x, y, 24, 40, 77, &t);
            *c = ramp(VIO, 9, 5.0f + t - (m < 2 ? 2 : 0) - (ex < 2 || ex > 10 ? 2 : 0), .2f);
            return;
        }
        float t, m = brick(x, y, 18, 42, (int)a[2], &t);
        float v = 1.15f + t * .55f - (m < 1.6f ? .6f : 0) + fbm(x / 90, y / 90, 3, 66) * .9f;
        static const unsigned IN[] = {0x070509, 0x120b10, 0x1f1216, 0x33201f, 0x4d3129, 0x6f4a35, 0x9a7048};
        *c = ramp(IN, 7, v, .2f);
        if (p->k == 3) {
            float f = a[1];
            float w = x1 - x0 - 24;
            float ya = y1 - 12 - y;
            int n = floorf((y1 - y0 - 24) / f);
            int j = floorf(ya / f); // flights go up and turn at each wall
            float ux = (x - x0 - 12) / w;
            float land = .17f;
            int dir = j & 1;
            float uu = dir ? 1 - ux : ux;
            float tt = cl((uu - land) / (1 - 2 * land), 0, 1);
            float st = 12 / f;
            float step = floorf(tt / st) * st;
            for (int jj = j - 1; jj <= j + 1; jj++) {
                if (jj < 0 || jj >= n + 1)
                    continue;
                int d = jj & 1;
                float u2 = d ? 1 - ux : ux;
                float t2 = cl((u2 - land) / (1 - 2 * land), 0, 1);
                float h = (floorf(t2 * f / 13) * 13) + jj * f;
                float below = h - ya;
                if (jj == n && below < 0)
                    continue;
                if (below >= 0 && below < 26) {
                    *c = ramp(GLD, 9,
                              below < 3.5f ? 7.2f
                              : below < 7  ? 4.6f
                                           : 2.6f + ((int)(t2 * f / 13) & 1) * .5f,
                              .2f);
                } else if (below < 0 && below > -30) {
                    float px = fmodf(x - x0, 17);
                    if (below < -25 || (px < 3))
                        *c = mx(*c, hx(0x8a6a3c), .85f);
                }
            }
            (void)uu;
            (void)step;
            float cy = fmodf(ya, f * 2) - f * 1.02f;
            torch(c, x - (x0 + x1) * .5f, -(cy - f * .0f) + 0);
        } else {
            float v2 = y1 - 12 - y;
            float per = a[1];
            float i = fmodf(x - x0 + per * 4, per) - per * .5f;
            float q = arch(i, y - y0 - 26, per * .62f, y1 - y0 - 52, 0);
            if (q >= 0) {
                *c = mx(*c, hx(0x0a0816), .75f);
                if (q < 4)
                    *c = hx(0x5a3c30);
            }
            if (v2 < 14) {
                *c = ramp(GLD, 9, v2 > 10 ? 7.2f : 3.6f + ((int)floorf(x / 36) & 1) * .5f, .2f);
            }
            float j = fmodf(x - x0, per) - 0;
            if (j > per * .5f)
                j -= per;
            torch(c, j, y - (y0 + (y1 - y0) * .45f));
        }
        return;
    }
    case 5: { // bridge: span, deck thickness, pal, shade, parapet, pier width
        if (x < x0 || x > x1 || y > y1 || y < y0 - 30)
            return;
        float sp = a[0];
        float n = fmaxf(1, roundf((x1 - x0) / sp));
        sp = (x1 - x0) / n;
        float u = fmodf(x - x0, sp) - sp * .5f;
        float pw = a[5];
        const unsigned *pal = PAL[(int)a[2]];
        float ls = lightside(x) > 0 ? 1 : -1;
        float v = a[3] + stone(x, y, 1700) * .9f;
        if (y < y0) {
            if (!a[4])
                return;
            float q = fmodf(x - x0, 52);
            if (y < y0 - 24 || q < 12 || q > 44) {
                if (y < y0 - 24)
                    v += 1.6f;
                *c = ramp(pal, 9, v, .2f);
            }
            return;
        }
        float vv = y - y0;
        float th = a[1];
        if (vv < th) {
            if (vv < 6)
                v += 1.6f;
            if (vv > th - 14)
                v += .6f;
            if (vv > th - 4)
                v -= 2;
            *c = ramp(pal, 9, v, .2f);
            return;
        }
        float hw = (sp - pw) * .5f;
        float hy = vv - th;
        float head = hw * .95f;
        float open;
        if (hy < head)
            open = hw - hypotf(u, (head - hy) * hw / head);
        else
            open = hw - fabsf(u);
        if (open > 0)
            return;
        if (open > -16)
            v += (u * ls < 0 ? 1.4f : -.6f);
        float pu = fabsf(u) - hw;
        (void)pu;
        v -= ss(0, 260, hy) * .6f;
        if (fmodf(vv, 360) < 12)
            v += 1.1f;
        *c = ramp(pal, 9, v, .2f);
        return;
    }
    case 6: { // open stair from (x0,y0) to (x1,y1): thickness, pal, shade, rail
        float xa = fminf(x0, x1), xb = fmaxf(x0, x1);
        if (x < xa || x > xb)
            return;
        float t = (x - x0) / (x1 - x0);
        float yl = mixf(y0, y1, t);
        float st = 14;
        float slope = (y1 - y0) / (x1 - x0);
        float sx = floorf(x / st) * st + (slope > 0 ? 0 : st);
        float ys = fabsf(slope) < .02f ? yl : y0 + (sx - x0) * slope;
        float dlt = y - ys;
        const unsigned *pal = PAL[(int)a[1]];
        if (dlt < 0) {
            if (a[3] && y > yl - 40) {
                float q = fmodf(x + 9000, 42);
                if (y < yl - 34 || q < 5)
                    *c = ramp(pal, 9, 4.8f, .2f);
            }
            return;
        }
        float th = a[0] * (1 + .35f * fbm(x / 70, y / 90, 3, 33));
        if (dlt > th)
            return;
        float v = a[2] + stone(x, y, 1800) * .7f;
        if (dlt < 4)
            v += 2.4f;
        else if (dlt < 14)
            v -= .4f;
        v -= ss(0, th, dlt) * 1.6f;
        if (th - dlt < 5)
            v -= 1;
        *c = ramp(pal, 9, v, .2f);
        return;
    }
    case 7: { // room surround: type 0 dressed stone, 1 dark rock, 2 timber ; thickness ; sides mask l1 r2 t4 b8
        float th = a[1];
        int sd = a[2];
        float dl = x0 - x, dr = x - x1, dt = y0 - y, db = y - y1;
        float d = fmaxf(fmaxf(dl, dr), fmaxf(dt, db));
        if (d <= 0 || d > th + 46)
            return;
        if ((!(sd & 1) && dl > 0) || (!(sd & 2) && dr > 0) || (!(sd & 4) && dt > 0) || (!(sd & 8) && db > 0))
            return;
        if ((int)a[0] == 0) {
            if (d > th) {
                *c = mx(*c, hx(0x05040c), .75f * (1 - (d - th) / 46));
                return;
            }
            int hor = (dt > 0 || db > 0) && !(dl > 0 && dl >= fmaxf(dt, db)) && !(dr > 0 && dr >= fmaxf(dt, db));
            float q = hor ? x : y;
            float bl = 44;
            int i = floorf(q / bl);
            float f = q - i * bl;
            float v = 4.6f + (rnd(i, hor, 9) - .5f) * 1.4f + fbm(x / 50, y / 50, 3, 12) * 1.2f;
            if (f < 2)
                v -= 2.4f;
            if (d < 3)
                v -= 2.5f;
            if (d > th - 4)
                v += 1.8f;
            if (d > th - 1.5f)
                v -= 3;
            *c = ramp(PAL[(int)a[3]], 9, v, .2f);
        } else {
            float dd = d + fbm(x / 60, y / 60, 4, 14) * 26;
            if (dd < th)
                *c = mx(*c, hx(0x04040b), .93f);
            else
                *c = mx(*c, hx(0x04040b), .93f * (1 - ss(th, th + 46, dd)) * (1));
            if (dd > th - 5 && dd < th)
                *c = mx(*c, hx(0x4c4560), .35f);
        }
        return;
    }
    case 8: { // timber quay: deck at y0 down to y1
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        float vv = y - y0;
        if (vv < 16) {
            int b = floorf(x / 22);
            *c = ramp(WOD, 9, vv < 4 ? 6.8f : 4.2f + (rnd(b, 0, 3) - .5f) * 1.5f - (fmodf(x + 9000, 22) < 2 ? 1.6f : 0),
                      .2f);
            return;
        }
        if (vv < 30) {
            *c = ramp(WOD, 9, 2.4f, .2f);
            return;
        }
        float q = fmodf(x - x0, 120) - 60;
        if (fabsf(q) < 11) {
            *c = ramp(WOD, 9,
                      3.6f + q * (lightside(x) > 0 ? .1f : -.1f) + fbm(x / 9, y / 90, 3, 5) * 2 - ss(0, 300, vv), .2f);
            return;
        }
        float br = fabsf(fabsf(q) - 60 + 0);
        (void)br;
        float dg = fabsf((vv - 30) - (60 - fabsf(q)) * 1.5f);
        if (dg < 6 && vv < 124)
            *c = ramp(WOD, 9, 2.8f, .2f);
        return;
    }
    case 9: { // distant spire in silhouette: depth 0..1
        float cx = (x0 + x1) * .5f, hw = (x1 - x0) * .5f, u = x - cx;
        float rh = hw * 5.2f;
        float w;
        if (y < y0 - rh - 30 || y > y1)
            return;
        if (y < y0) {
            float t = (y - (y0 - rh)) / rh;
            w = t < 0 ? 1.6f : (hw * 1.22f) * (.03f + .6f * t + .37f * powf(t, 4));
        } else
            w = y < y0 + hw * .9f ? hw * 1.12f : hw;
        if (fabsf(u) > w)
            return;
        float ls = lightside(cx) > 0 ? 1 : -1;
        float n = u / w * ls;
        C k = n > .5f ? hx(0x1a2760) : n > -.1f ? hx(0x0e163f) : hx(0x080d29);
        C far = hx(0x15205a);
        k = mx(k, far, a[0] * .55f);
        *c = k;
        return;
    }
    case 10: { // pine or bare tree: height, kind, seed ; foot at (x0..x1 centre, y1)
        float cx = (x0 + x1) * .5f, hh = a[0], u = x - cx, v = y1 - y;
        if (v < 0 || v > hh)
            return;
        float t = v / hh;
        if (t < .12f) {
            if (fabsf(u) < hh * .018f)
                *c = hx(0x0a0a14);
        }
        if (t > .08f) {
            float w = (1 - t) * hh * .24f;
            int L = floorf((1 - t) * 9);
            float f = (1 - t) * 9 - L;
            w *= .62f + .5f * f;
            w *= 1 + .35f * fbm(x / 14, y / 9, 2, (int)a[2]);
            if (fabsf(u) < w) {
                float n = u / w * (lightside(cx) > 0 ? 1 : -1);
                static const unsigned T[] = {0x040a10, 0x07161a, 0x0d2828, 0x174038, 0x2b604c, 0x569070};
                *c = ramp(T, 6, 1.6f + n * 1.7f - f * .9f + fbm(x / 12, y / 10, 2, 8) * 1.5f, .25f);
            }
        }
        return;
    }
    case 11: { // falling water
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        float u = (x - x0) / (x1 - x0);
        float e = fminf(x - x0, x1 - x);
        float n = fbm(x / 13, y / 420 - x * .0007f, 4, (int)a[0] + 8) * 3.4f + fbm(x / 5, y / 160, 2, 9) * 1.3f;
        if (e < 10 + 8 * fbm(x / 9, y / 50, 2, 3) * 2)
            return;
        *c = mx(*c, ramp(SEA_, 9, 5.2f + n - fabsf(u - .5f) * 2, .2f), .95f);
        return;
    }
    case 12: { // buttress/pilaster: pal, shade
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        float w = x1 - x0, u = (x - x0) / w;
        float ls = lightside(x) > 0 ? 1 : -1;
        float v = a[1] + stone(x, y, 1900) * .8f + ((u - .5f) * ls > .2f ? 1.3f : (u - .5f) * ls < -.25f ? -1.2f : 0);
        float vv = y - y0;
        if (vv < 6)
            v += 1.5f;
        if (vv < w * .8f) {
            float q = w * .5f - fabsf(x - (x0 + x1) * .5f);
            if (q < w * .5f - vv * .63f)
                return;
            v += .8f;
        }
        *c = ramp(PAL[(int)a[0]], 9, v, .2f);
        return;
    }
    case 13: { // great door: opening arch with light
        float cx = (x0 + x1) * .5f;
        float w = x1 - x0, h = y1 - y0;
        float o = arch(x - cx, y - y0, w, h, 1);
        if (o < 0)
            return;
        if (o < 18) {
            *c = ramp(PAL[(int)a[0]], 9, ((int)floorf((x + y) / 30) & 1) ? 6.2f : 5.2f, .2f);
            if (o < 2 || o > 16)
                *c = hx(0x0c0814);
            return;
        }
        if (a[1] > 0) {
            float g = (y - y0) / h;
            static const unsigned L[] = {0x2a1010, 0x6a2a12, 0xb8641c, 0xf0a848, 0xffe08a};
            *c = ramp(L, 5, g * 3.6f - fabsf(x - cx) / w * 1.5f + fbm(x / 40, y / 60, 3, 4), .2f);
        } else
            *c = mx(hx(0x05050f), hx(0x1b2050), ss(h * .5f, h, y - y0) * .6f);
        return;
    }
    case 16: { // clock face
        float cx = (x0 + x1) * .5f, cy = (y0 + y1) * .5f, R = (x1 - x0) * .5f;
        float dx = x - cx, dy = y - cy, d = hypotf(dx, dy);
        if (d > R * 1.9f)
            return;
        if (d > R * 1.16f) {
            *c = mx(*c, hx(0xffb04a), .42f * (1 - ss(R * 1.1f, R * 1.9f, d)));
            return;
        }
        if (d > R) {
            *c = ramp(GLD, 9, 4.2f - dy / R * 1.8f + (d > R * 1.12f || d < R * 1.03f ? -2.4f : 0), .2f);
            return;
        }
        static const unsigned L[] = {0x9a4a14, 0xd98224, 0xffbf55, 0xffe59a, 0xfff6cf};
        *c = ramp(L, 5, 3.6f - d / R * 1.9f + fbm(x / 60, y / 60, 3, 4) * .8f, .2f);
        float an = atan2f(dx, -dy) / 6.28318f * 12;
        float f = fabsf(an - roundf(an));
        if (d > R * .74f && d < R * .94f && f * d * .52f < R * .035f)
            *c = hx(0x2a1410);
        if (d > R * .96f || fabsf(d - R * .68f) < R * .012f)
            *c = hx(0x2a1410);
        for (int k = 0; k < 2; k++) {
            float g = k ? -.06f * 6.28318f : .92f * 6.28318f / -1.f * .0f + 5.6f;
            float ux = sinf(g), uy = -cosf(g);
            float al = dx * ux + dy * uy, ac = fabsf(dx * uy - dy * ux);
            float ln = k ? R * .84f : R * .52f;
            if (al > -R * .12f && al < ln && ac < R * (k ? .022f : .035f) * (1.3f - al / ln * .8f))
                *c = hx(0x1a0c0c);
        }
        if (d < R * .06f)
            *c = hx(0x1a0c0c);
        return;
    }
    case 17: { // a light with its glow
        float cx = (x0 + x1) * .5f, cy = (y0 + y1) * .5f, R = a[0];
        float d = hypotf(x - cx, y - cy);
        if (d > R)
            return;
        *c = mx(*c, hx(0xffb04a), .75f * powf(1 - d / R, 2.2f));
        if (fabsf(x - cx) < (x1 - x0) * .5f && fabsf(y - cy) < (y1 - y0) * .5f)
            *c = hx(fabsf(x - cx) < (x1 - x0) * .25f ? 0xfff3c0 : 0xffc860);
        return;
    }
    case 14: {
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        float w = x1 - x0, t = (y - y0) / (y1 - y0), hw = w * (.28f + .22f * t), u = x - (x0 + x1) * .5f;
        if (fabsf(u) > hw)
            return;
        float v = 3.4f + u / hw * 1.6f * (lightside(x) > 0 ? 1 : -1) + fbm(x / 5, y / 90, 3, 41) * 2.2f;
        if (fmodf(y, 170) < 9)
            v -= 2;
        *c = ramp(WOD, 9, v, .2f);
        return;
    }
    case 15: {
        if (x < x0 || x > x1 || y < y0 || y > y1)
            return;
        int r = floorf((y - y0) / 19);
        float off = rnd(r, 1, 51) * 210, f = fmodf(x - x0 + off, 210);
        int b = floorf((x - x0 + off) / 210);
        float fy = y - y0 - r * 19;
        float v =
            2.9f + (rnd(b, r, 52) - .5f) * 1.5f + fbm(x / 110, y / 7, 4, 53) * 2.2f - ss(0, y1 - y0, y - y0) * 1.0f;
        if (fy < 2)
            v -= 1.7f;
        else if (fy < 4)
            v += .9f;
        if (f < 3)
            v -= 1.6f;
        float rb = fmodf(x - x0, 168);
        if (rb < 15)
            v += rb < 4 ? 1.9f : rb > 12 ? -1.4f : .8f;
        *c = ramp(WOD, 9, v, .2f);
        return;
    }
    }
}
static float ROOMD(float x, float y) {
    return smp(RD, x, y);
}
static C pixel(float x, float y) {
    C c = sky(x, y);
    c = hills(c, x, y);
    int bx = (int)((x - CX0) / BT), by = (int)((y - CY0) / BT);
    int bi = by * BW + bx;
    int n = BN[bi];
    int *l = BIN[bi];
    int i = 0;
    for (; i < n && PR[l[i]].p[7] == -9; i++)
        prim(&PR[l[i]], x, y, &c); // things behind the rock
    c = water(c, x, y);
    float rd = smp(ROCK, x, y);
    if (rd > -120) {
        float d = rd + fbm(x / 210, y / 210, 5, 480) * 74 + fbm(x / 44, y / 44, 3, 490) * 12;
        int flat = 0;
        float up = smp(ROCK, x, y - 60);
        (void)flat;
        if (rd > 0 && up > -70 && rd < 60 && y < 720)
            d = fmaxf(d, rd);
        if (d > 0) {
            float e = d;
            C k = rock(x, y, e);
            if (d < 46 && smp(ROCK, x, y - 44) < 6) {
                float b = fbm(x / 7, y / 30, 2, 630) * 9 + fbm(x / 60, 2.f, 2, 631) * 16;
                if (d < 17 + b) {
                    static const unsigned GS[] = {0x07110f, 0x0c2019, 0x143324, 0x1e4c31, 0x337045, 0x5e9c5f};
                    k = ramp(GS, 6, 4.3f - d / 7.f + fbm(x / 4, y / 16, 2, 632) * 2.4f, .25f);
                }
            }
            c = mx(c, k, cl(d, 0, 1));
        }
    }
    float cv = smp(CAVE, x, y);
    if (cv > -60 && smp(ROCK, x, y) > -40) {
        float d = cv + fbm(x / 260, y / 260, 4, 700) * 70;
        if (d > 0) {
            C r = rock(x * 1.15f + 4000, y * 1.1f, 700);
            r = mx(r, hx(0x060a1c), .66f);
            r = mx(r, hx(0x22408a), .16f + .10f * fbm(x / 300, y / 200, 4, 720));
            if (d < 26)
                r = mx(r, hx(0x04040b), .6f * (1 - d / 26));
            if (y > 4080 && x > 19000) {
                C w = water(c, x, HZ + (y - 4080) * 1.6f + 120);
                r = mx(w, hx(0x040a24), .45f);
            }
            c = mx(c, r, cl(d / 3, 0, 1));
        }
    }
    if (x > 17000) {
        float wf = WF + fbm(x / 260, 2.f, 4, 740) * 16 + fbm(x / 40, 3.f, 2, 741) * 5;
        if (y > wf) {
            C w = water(c, x, y);
            if (y - wf < 7)
                w = mx(w, hx(0xbcd4ff), .55f);
            else if (y - wf < 60)
                w = mx(w, hx(0x050a20), .5f * (1 - (y - wf) / 60));
            c = w;
        }
    }
    if (x < 21500)
        c = fgwood(c, x, y);
    for (; i < n; i++)
        prim(&PR[l[i]], x, y, &c);
    {
        float m = 0;
        C k = hx(0x2f8a7c);
        if (x < 20000 && y > 1500) {
            m = fbm(x / 1400, y / 210, 6, 800) * 1.5f + ss(FG(x) - 500, FG(x) + 700, y) * .6f - .42f;
            m *= ss(FG(x) - 700, FG(x) + 100, y) * (1 - ss(17000, 20000, x));
            k = mx(k, hx(0x4b4fae), ss(11000, 17000, x));
        } else if (x >= 20000 && y > 3300) {
            m = fbm(x / 1400, y / 170, 6, 800) * 1.5f + .35f * expf(-powf((y - HZ - 60) / 260, 2)) - .40f;
            m *= ss(3300, 3700, y) * ss(20000, 23000, x);
            k = hx(0x4b4fae);
        }
        float qf = floorf(cl(m, 0, .6f) * 8) / 8;
        if (qf > 0)
            c = mx(c, k, qf * .42f);
    }
    return c;
}
static int SX, SY;
static atomic_int NX;
static u8 *OUT;
static int OW, OH;
static int AA = 1;
static void *work(void *_) {
    (void)_;
    int j;
    while ((j = atomic_fetch_add(&NX, 8)) < OH)
        for (int r = j; r < j + 8 && r < OH; r++)
            for (int i = 0; i < OW; i++) {
                C s = {0, 0, 0};
                for (int a = 0; a < AA; a++)
                    for (int b = 0; b < AA; b++) {
                        C c = pixel(SX + (i + (a + .5f) / AA) * ST, SY + (r + (b + .5f) / AA) * ST);
                        s.r += c.r;
                        s.g += c.g;
                        s.b += c.b;
                    }
                float k = 255.f / (AA * AA);
                u8 *o = OUT + ((size_t)r * OW + i) * 3;
                o[0] = s.r * k + .5f;
                o[1] = s.g * k + .5f;
                o[2] = s.b * k + .5f;
            }
    return 0;
}
int main(int n, char **v) { // scene.txt rock.f32 cave.f32 rooms.f32 out step aa [x y w h]
    FILE *f = fopen(v[1], "r");
    if (fscanf(f, "%d %d %d %d %d %d %f %f %f %d", &CX0, &CY0, &W, &H, &MW, &MH, &MX, &MY, &MR, &NP) != 10)
        return 1;
    PR = calloc(NP, sizeof *PR);
    for (int i = 0; i < NP; i++) {
        Pr *p = PR + i;
        if (fscanf(f, "%d %f %f %f %f", &p->k, &p->x0, &p->y0, &p->x1, &p->y1) != 5)
            return 2;
        for (int k = 0; k < 8; k++)
            if (fscanf(f, "%f", &p->p[k]) != 1)
                return 3;
    }
    fclose(f);
    float **M[3] = {&ROCK, &CAVE, &RD};
    for (int k = 0; k < 3; k++) {
        *M[k] = malloc((size_t)MW * MH * 4);
        f = fopen(v[2 + k], "rb");
        if (fread(*M[k], 4, (size_t)MW * MH, f) != (size_t)MW * MH)
            return 4;
        fclose(f);
    }
    ST = atoi(v[6]);
    AA = atoi(v[7]);
    BW = W / BT + 2;
    BH = H / BT + 2;
    BIN = calloc(BW * BH, sizeof *BIN);
    BN = calloc(BW * BH, sizeof *BN);
    for (int ps = 0; ps < 2; ps++) {
        if (ps)
            for (int i = 0; i < BW * BH; i++) {
                BIN[i] = malloc(sizeof(int) * (BN[i] + 1));
                BN[i] = 0;
            }
        for (int i = 0; i < NP; i++) {
            Pr *p = PR + i;
            float xa = fminf(p->x0, p->x1), xb = fmaxf(p->x0, p->x1), ya = fminf(p->y0, p->y1),
                  yb = fmaxf(p->y0, p->y1), g = 60;
            if (p->k == 1) {
                ya -= p->p[0] + 60;
                yb += p->p[4];
                g += p->p[1] + 20;
            }
            if (p->k == 9)
                ya -= (xb - xa) * 2.8f + 40;
            if (p->k == 10) {
                ya = yb - p->p[0];
                g = p->p[0] * .4f;
            }
            if (p->k == 6)
                yb += p->p[0] * 1.5f;
            if (p->k == 7)
                g += p->p[1];
            if (p->k == 16)
                g += (xb - xa) * .5f;
            if (p->k == 17)
                g += p->p[0];
            for (int b = (int)fmaxf(0, (ya - g - CY0) / BT); b <= (int)((yb + g - CY0) / BT) && b < BH; b++)
                for (int a = (int)fmaxf(0, (xa - g - CX0) / BT); a <= (int)((xb + g - CX0) / BT) && a < BW; a++) {
                    int q = b * BW + a;
                    if (ps)
                        BIN[q][BN[q]] = i;
                    BN[q]++;
                }
        }
    }
    SX = CX0;
    SY = CY0;
    if (n > 11) {
        SX = atoi(v[8]);
        SY = atoi(v[9]);
        W = atoi(v[10]);
        H = atoi(v[11]);
    }
    {
        OW = W / ST;
        OH = H / ST;
        OUT = malloc((size_t)OW * OH * 3);
        pthread_t t[12];
        for (int i = 0; i < 12; i++)
            pthread_create(t + i, 0, work, 0);
        for (int i = 0; i < 12; i++)
            pthread_join(t[i], 0);
    }
    f = fopen(v[5], "wb");
    fwrite(OUT, 3, (size_t)OW * OH, f);
    fclose(f);
    printf("%d %d\n", OW, OH);
    return 0;
}
