/*
 * pcesnap: the original game run headless on the pinned PC Engine core (Beetle PCE, the same core and
 * options as pcebox), counting each frame what the picture uses: sprites, their sizes and palettes, and
 * the background palettes. For the SNES port's census; counts only (the core is not cycle exact, so
 * nothing here is a timing).
 *
 *   pcesnap --core LIB --cue CUE --system DIR --script FILE --out DIR
 *
 * The script language is pcebox's (the build of 2026-11-03 that build/rondo/runs/ * /s.txt were written
 * for): wait N, press B+B N, hold B+B, run N, random SEED N H, poke PHYS B [B...], pokes PHYS B N,
 * shot NAME, dump NAME, plus:
 *
 *   padgame G0 G1 B[+B]  the buttons held (with any the other commands hold) while the game frame is in G0..G1-1:
 *                      the game frame counted from the stage's mode (zGameMode $2030 = 5) by zFrameTick ($2032)
 *                      steps, after every frame (as snesbox and tools/snes/port/sprram.py count it on the cart)
 *   ramlog on          after every frame, work RAM $2000-$3FFF (8 KB) appended to OUT/ram.bin
 *   census on|off      write a line to OUT/census.csv for every frame run while on
 *   vdump NAME         OUT/NAME.vid: the core's video snapshot (rondo_video_snapshot: VRAM 64K words,
 *                      the SAT 256 words, the colour table 512 words, the VDC registers)
 *   vdumpif N          while the census is on, OUT/vFRAME.vid for every frame showing N or more sprite palettes
 *   satlog on          while the census is on, each frame's SAT (256 words) appended to OUT/sat.bin
 *   cellog on          while the census is on, each frame's VRAM changes by 16 x 16 cell (64 words: cell n at
 *                      word 64 n) appended to OUT/cells.bin: the frame (32 bits), the count (16), the cells (16
 *                      each); the first frame logged lists every cell (against nothing)
 *
 * A census line, all from the snapshot after the frame:
 *   frame, sprites shown (SAT entries on the screen), sprites by size WxH (16x16 16x32 16x64 32x16 32x32
 *   32x64), sprite palettes in use, the most sprites on one line, the most 8-pixel slivers on one line
 *   (the SNES's 34-per-line count: a 16-wide sprite is 2, a 32-wide one 4), the most PC Engine
 *   16-pixel cells on a line (its own limit is 16), background palettes in the BAT cells on the screen at
 *   the frame's last scroll, background palettes anywhere in the BAT, colour-table palettes holding any
 *   non-zero colour (background, sprite), VDC CR, then: the most SNES objects on one line (sizes 16x16 and
 *   32x32: a 32x16 sprite is two objects across, every other shape one), the distinct 16x16 pattern cells
 *   the shown sprites use, the masks of the sprite palettes and of the background palettes (on the screen,
 *   in the BAT), and four work RAM bytes: zStage ($2081), zStageRequested ($20A1), zGameMode ($2030) and
 *   zRasterEffect ($2045), then zFrameTick ($2032: the game's frames).
 *
 *   cc -O2 -I RONDO/tools/toolchains/src/pce/libretro-common/include -o build/snes/pcesnap tools/snes/pcesnap/pcesnap.c   (RONDO: the rondoofblood checkout)
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *opt_card = "System Card 3";
static const char *system_dir, *out_dir;

/* pcebox's answers, unchanged: a Super System Card 3.0 alone, the drive at its own speed, one 2-button pad,
 * the VDC's sprite limit, no overclock. */
static const char *answer(const char *key)
{
    static const struct { const char *k, *v; } a[] = {
        { "pce_cdbios", NULL },
        { "pce_arcadecard", "disabled" },
        { "pce_cdspeed", "1" },
        { "pce_cdimagecache", "disabled" },
        { "pce_multitap", "disabled" },
        { "pce_default_joypad_type_p1", "2 Buttons" },
        { "pce_Turbo_Toggling", "disabled" },
        { "pce_up_down_allowed", "disabled" },
        { "pce_disable_softreset", "disabled" },
        { "pce_psgrevision", "HuC6280" },
        { "pce_nospritelimit", "disabled" },
        { "pce_ocmultiplier", "1" },
    };
    for (size_t i = 0; i < sizeof a / sizeof a[0]; i++)
        if (!strcmp(key, a[i].k))
            return a[i].v ? a[i].v : opt_card;
    return NULL;
}

static void core_log(enum retro_log_level level, const char *fmt, ...)
{
    va_list ap;
    if (level < RETRO_LOG_WARN)
        return;
    fprintf(stderr, "core: ");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;

static bool environment(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)data = system_dir;
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = out_dir;
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixfmt = *(enum retro_pixel_format *)data;
        return pixfmt == RETRO_PIXEL_FORMAT_XRGB8888 || pixfmt == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        v->value = answer(v->key);
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)data = 0;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
        return true;
    default:
        return false;
    }
}

static uint32_t frame_px[1024 * 512];
static unsigned frame_w, frame_h;
static unsigned long frames;
static unsigned pad;
static struct { unsigned long g0, g1; unsigned b; } padg[32];
static unsigned npadg;
static long gframe = -1;
static unsigned gtick;
static FILE *ramlog_f;

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data)
        return;
    if (w > 1024) w = 1024;
    if (h > 512) h = 512;
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;
        if (pixfmt == RETRO_PIXEL_FORMAT_XRGB8888) {
            memcpy(frame_px + y * w, row, w * 4);
            continue;
        }
        for (unsigned x = 0; x < w; x++) {
            uint16_t c = ((const uint16_t *)row)[x];
            uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
            frame_px[y * w + x] = ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
        }
    }
    frame_w = w;
    frame_h = h;
}

static void audio(int16_t l, int16_t r) { (void)l; (void)r; }
static size_t audio_batch(const int16_t *d, size_t n) { (void)d; return n; }
static void input_poll(void) {}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    if (port != 0 || device != RETRO_DEVICE_JOYPAD)
        return 0;
    unsigned p = pad;
    for (unsigned i = 0; i < npadg; i++)
        if (gframe >= 0 && (unsigned long)gframe >= padg[i].g0 && (unsigned long)gframe < padg[i].g1)
            p |= padg[i].b;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)p;
    return (p >> id) & 1;
}

static unsigned buttons(const char *s)
{
    static const struct { const char *n; unsigned id; } b[] = {
        { "UP", RETRO_DEVICE_ID_JOYPAD_UP }, { "DOWN", RETRO_DEVICE_ID_JOYPAD_DOWN },
        { "LEFT", RETRO_DEVICE_ID_JOYPAD_LEFT }, { "RIGHT", RETRO_DEVICE_ID_JOYPAD_RIGHT },
        { "I", RETRO_DEVICE_ID_JOYPAD_A }, { "II", RETRO_DEVICE_ID_JOYPAD_B },
        { "SELECT", RETRO_DEVICE_ID_JOYPAD_SELECT }, { "RUN", RETRO_DEVICE_ID_JOYPAD_START },
    };
    unsigned m = 0;
    char buf[128];
    snprintf(buf, sizeof buf, "%s", s);
    for (char *t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
        size_t i;
        for (i = 0; i < sizeof b / sizeof b[0]; i++)
            if (!strcmp(t, b[i].n))
                break;
        if (i == sizeof b / sizeof b[0]) {
            fprintf(stderr, "pcesnap: unknown button %s\n", t);
            exit(2);
        }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*core_run)(void);
static const uint8_t *(*core_bank)(unsigned);
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);
static unsigned (*core_video)(uint8_t *);

enum { SNAP = 65536 * 2 + 256 * 2 + 512 * 2 + 19 * 4 };
static uint8_t snap[SNAP + 4096];
static FILE *census_f;
static int census_on;
static unsigned vdump_if;
static FILE *cellog_f;  /* cellog on: each census frame's changed VRAM cells to OUT/cells.bin */
static FILE *satlog_f;  /* satlog on: each census frame's SAT (256 words) to OUT/sat.bin */  /* vdumpif N: a snapshot of every census frame with N or more sprite palettes */
static FILE *open_out(const char *name, const char *ext);

static unsigned w16(const uint8_t *p, unsigned i) { return p[2 * i] | p[2 * i + 1] << 8; }
static unsigned reg(unsigned r) { const uint8_t *p = snap + 65536 * 2 + 512 + 1024 + 4 * r; return p[0] | p[1] << 8; }

static const uint8_t *wram(void) { return core_bank(0xF8); }

static void census(void)
{
    core_video(snap);
    const uint8_t *vram = snap, *sat = snap + 65536 * 2, *ct = snap + 65536 * 2 + 512;
    unsigned cr = reg(2), mwr = reg(6), hdr = reg(8), vdr = reg(10), bxr = reg(4), byr = reg(5);
    unsigned sw = ((hdr & 0x7F) + 1) * 8, sh = (vdr & 0x1FF) + 1;
    if (sh > 263) sh = 263;
    static uint8_t cellseen[1024];
    memset(cellseen, 0, sizeof cellseen);
    unsigned shown = 0, size[2][3] = { { 0 } }, spal = 0, cells = 0;
    unsigned line[512] = { 0 }, sliv[512] = { 0 }, cell[512] = { 0 }, sobj[512] = { 0 };
    /* the core's own decode (vdc.cpp sprite_height_tab, sprite_height_no_mask): CGY 0 16 lines, 1 32, 2 and 3
     * 64; the pattern number is word 2 bits 1-10, its low bit dropped for CGX 1, bits 1-2 for 64 lines */
    static const unsigned htab[4] = { 16, 32, 64, 64 }, hmask[4] = { ~0u, ~2u, ~6u, ~6u };
    for (unsigned i = 0; i < 64; i++) {
        unsigned y = w16(sat, 4 * i) & 0x3FF, x = w16(sat, 4 * i + 1) & 0x3FF, a = w16(sat, 4 * i + 3);
        unsigned w = a & 0x100 ? 32 : 16, cgy = (a >> 12) & 3, h = htab[cgy];
        int sy = (int)y - 64, sx = (int)x - 32;
        if (sy + (int)h <= 0 || sy >= (int)sh || sx + (int)w <= 0 || sx >= (int)sw)
            continue;
        shown++;
        size[w == 32][h == 16 ? 0 : h == 32 ? 1 : 2]++;
        spal |= 1u << (a & 15);
        unsigned no = (w16(sat, 4 * i + 2) >> 1) & 0x3FF;
        if (w == 32) no &= ~1u;
        no &= hmask[cgy];
        for (unsigned dy = 0; dy < h / 16; dy++)
            for (unsigned dx = 0; dx < w / 16; dx++) {
                unsigned c = (no + dx + 2 * dy) & 0x3FF;
                if (!cellseen[c]) { cellseen[c] = 1; cells++; }
            }
        /* SNES objects on a line with the sizes 16x16 and 32x32: a 32x16 is two 16x16 side by side, the
         * other shapes one object across (16x32, 16x64 a column of 16x16; 32x64 two 32x32) */
        unsigned per_line = (w == 32 && h == 16) ? 2 : 1;
        for (int l = sy < 0 ? 0 : sy; l < sy + (int)h && l < (int)sh; l++) {
            line[l]++;
            sliv[l] += w / 8;
            cell[l] += w / 16;
            sobj[l] += per_line;
        }
    }
    unsigned ml = 0, ms = 0, mc = 0, mo = 0;
    for (unsigned l = 0; l < sh; l++) {
        if (line[l] > ml) ml = line[l];
        if (sliv[l] > ms) ms = sliv[l];
        if (cell[l] > mc) mc = cell[l];
        if (sobj[l] > mo) mo = sobj[l];
    }
    static const unsigned widths[4] = { 32, 64, 128, 128 };
    unsigned bw = widths[(mwr >> 4) & 3], bh = mwr & 0x40 ? 64 : 32;
    unsigned vis = 0, all = 0;
    for (unsigned r = 0; r < bh; r++)
        for (unsigned c = 0; c < bw; c++)
            all |= 1u << (w16(vram, r * bw + c) >> 12);
    /* every BAT cell under the screen at the frame's last scroll, the fine scroll's extra row and column
     * included */
    for (unsigned py = 0; py < sh + 8; py += 8)
        for (unsigned px = 0; px < sw + 8; px += 8) {
            unsigned r = ((byr + py) / 8) % bh, c = ((bxr + px) / 8) % bw;
            vis |= 1u << (w16(vram, r * bw + c) >> 12);
        }
    unsigned bgp = 0, spp = 0;
    for (unsigned p = 0; p < 32; p++)
        for (unsigned k = 1; k < 16; k++)
            if (w16(ct, p * 16 + k) & 0x1FF) {
                if (p < 16) bgp |= 1u << p; else spp |= 1u << (p - 16);
                break;
            }
    const uint8_t *z = wram();
    fprintf(census_f, "%lu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%04X,%u,%u,%04X,%04X,%04X,%02X,%02X,%02X,%02X,%02X\n",
            frames, shown, size[0][0], size[0][1], size[0][2], size[1][0], size[1][1], size[1][2],
            __builtin_popcount(spal), ml, ms, mc, __builtin_popcount(vis), __builtin_popcount(all),
            __builtin_popcount(bgp), __builtin_popcount(spp), sw, cr, mo, cells, spal, vis, all,
            z ? z[0x81] : 0, z ? z[0xA1] : 0, z ? z[0x30] : 0, z ? z[0x45] : 0, z ? z[0x32] : 0);
    if (satlog_f)
        fwrite(sat, 1, 512, satlog_f);
    if (cellog_f) {
        static uint8_t prev[65536 * 2];
        static int have;
        uint16_t list[512];
        unsigned n = 0;
        for (unsigned c = 0; c < 512; c++)
            if (!have || memcmp(prev + 128 * c, vram + 128 * c, 128))
                list[n++] = (uint16_t)c;
        memcpy(prev, vram, sizeof prev);
        have = 1;
        uint32_t fr = (uint32_t)frames;
        uint16_t cnt = (uint16_t)n;
        fwrite(&fr, 4, 1, cellog_f);
        fwrite(&cnt, 2, 1, cellog_f);
        fwrite(list, 2, n, cellog_f);
    }
    if (vdump_if && (unsigned)__builtin_popcount(spal) >= vdump_if) {
        char nm[32];
        snprintf(nm, sizeof nm, "v%lu", frames);
        FILE *f = open_out(nm, "vid");
        fwrite(snap, 1, core_video(snap), f);
        fclose(f);
    }
}

static void game_frame(void)
{
    const uint8_t *w = core_bank(0xF8);
    if (!w || w[0x30] != 0x05) {
        gframe = -1;
        return;
    }
    if (gframe < 0)
        gframe = 0;
    else
        gframe += (uint8_t)(w[0x32] - gtick);
    gtick = w[0x32];
}

static void run(unsigned long n)
{
    while (n--) {
        core_run();
        frames++;
        game_frame();
        if (ramlog_f)
            fwrite(core_bank(0xF8), 1, 8192, ramlog_f);
        if (census_on)
            census();
    }
}

static void poke(uint32_t phys, uint8_t v)
{
    uint8_t *b = (uint8_t *)core_bank(phys >> 13);
    if (!b || !((phys >> 13 >= 0x68 && phys >> 13 <= 0x87) || phys >> 13 == 0xF8)) {
        fprintf(stderr, "pcesnap: poke %06X is not RAM\n", phys);
        exit(2);
    }
    b[phys & 0x1FFF] = v;
}

/* pcebox's seeded random play, unchanged, so a seed plays the same. */
static void random_play(uint32_t seed, unsigned long n, unsigned long hold)
{
    static const char *states[] = {
        "RIGHT", "RIGHT", "RIGHT+II", "RIGHT+I", "II", "I", "LEFT", "LEFT+II",
        "DOWN+I", "UP+I", "RIGHT+UP+I", "DOWN", "UP", "RIGHT+II", "I", "RIGHT",
    };
    uint32_t x = seed ? seed : 1;
    while (n) {
        unsigned long k = n < hold ? n : hold;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        pad = (x >> 8) % 7 == 0 ? 0 : buttons(states[x & 15]);
        run(k);
        n -= k;
    }
    pad = 0;
}

static FILE *open_out(const char *name, const char *ext)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s.%s", out_dir, name, ext);
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        exit(1);
    }
    return f;
}

static void shot(const char *name)
{
    FILE *f = open_out(name, "ppm");
    fprintf(f, "P6\n%u %u\n255\n", frame_w, frame_h);
    for (unsigned i = 0; i < frame_w * frame_h; i++) {
        uint32_t p = frame_px[i];
        fputc((p >> 16) & 0xFF, f);
        fputc((p >> 8) & 0xFF, f);
        fputc(p & 0xFF, f);
    }
    fclose(f);
}

/* pcebox's dump: frame number, MPR0-7 and PC, then banks $68-$87 and $F8, 8 KB each. */
static void dump(const char *name)
{
    static const uint8_t zero[8192];
    FILE *f = open_out(name, "ram");
    uint8_t hdr[16] = { 0 };
    for (int i = 0; i < 4; i++)
        hdr[i] = (uint8_t)(frames >> (8 * i));
    for (int i = 0; i < 8; i++)
        hdr[4 + i] = (uint8_t)core_mpr(i);
    hdr[12] = (uint8_t)core_pc();
    hdr[13] = (uint8_t)(core_pc() >> 8);
    fwrite(hdr, 1, sizeof hdr, f);
    for (unsigned b = 0x68; b <= 0x88; b++) {
        const uint8_t *p = core_bank(b == 0x88 ? 0xF8 : b);
        fwrite(p ? p : zero, 1, 8192, f);
    }
    fclose(f);
}

static int run_script(const char *script)
{
    FILE *s = fopen(script, "r");
    if (!s) {
        perror(script);
        return 1;
    }
    char line[512];
    int ln = 0;
    while (fgets(line, sizeof line, s)) {
        char cmd[32], a1[128];
        unsigned long n = 0;
        ln++;
        char *h = strchr(line, '#');
        if (h) *h = 0;
        int k = sscanf(line, "%31s %127s %lu", cmd, a1, &n);
        if (k <= 0)
            continue;
        if (!strcmp(cmd, "wait") && k >= 2) {
            pad = 0;
            run(strtoul(a1, NULL, 10));
        } else if (!strcmp(cmd, "random") && k == 3) {
            unsigned long hold = 8;
            char a3[32];
            if (sscanf(line, "%*s %*s %*s %31s", a3) == 1)
                hold = strtoul(a3, NULL, 10);
            random_play((uint32_t)strtoul(a1, NULL, 10), n, hold ? hold : 8);
        } else if (!strcmp(cmd, "hold") && k == 2) {
            pad = buttons(a1);
        } else if (!strcmp(cmd, "run") && k == 2) {
            run(strtoul(a1, NULL, 10));
        } else if (!strcmp(cmd, "press") && k == 3) {
            pad = buttons(a1);
            run(n);
            pad = 0;
        } else if (!strcmp(cmd, "poke") && k >= 2) {
            unsigned long at = strtoul(a1, NULL, 16);
            char *p = line;
            for (int f = 0; f < 2 && *p; f++) {           /* past the command and the address */
                while (*p == ' ' || *p == '\t') p++;
                while (*p && *p != ' ' && *p != '\t' && *p != '\n') p++;
            }
            for (char *t = strtok(p, " \t\r\n"); t; t = strtok(NULL, " \t\r\n"))
                poke((uint32_t)at++, (uint8_t)strtoul(t, NULL, 16));
        } else if (!strcmp(cmd, "pokes") && k >= 2) {
            unsigned long at, v, cnt;
            if (sscanf(line, "%*s %lx %lx %lu", &at, &v, &cnt) != 3) {
                fprintf(stderr, "pcesnap: %s:%d: pokes PHYS BYTE FRAMES\n", script, ln);
                fclose(s);
                return 2;
            }
            while (cnt--) {
                poke((uint32_t)at, (uint8_t)v);
                run(1);
            }
        } else if (!strcmp(cmd, "shot") && k == 2) {
            shot(a1);
        } else if (!strcmp(cmd, "dump") && k == 2) {
            dump(a1);
        } else if (!strcmp(cmd, "vdump") && k == 2) {
            unsigned len = core_video(snap);
            FILE *f = open_out(a1, "vid");
            fwrite(snap, 1, len, f);
            fclose(f);
        } else if (!strcmp(cmd, "cellog") && k == 2) {
            if (!cellog_f && !strcmp(a1, "on"))
                cellog_f = open_out("cells", "bin");
        } else if (!strcmp(cmd, "satlog") && k == 2) {
            if (!satlog_f && !strcmp(a1, "on"))
                satlog_f = open_out("sat", "bin");
        } else if (!strcmp(cmd, "vdumpif") && k == 2) {
            vdump_if = (unsigned)strtoul(a1, NULL, 10);
        } else if (!strcmp(cmd, "padgame")) {
            unsigned long g0, g1;
            char bs[64];
            if (sscanf(line, "%*s %lu %lu %63s", &g0, &g1, bs) != 3 || npadg >= 32) {
                fprintf(stderr, "pcesnap: %s:%d: padgame G0 G1 BUTTONS\n", script, ln);
                fclose(s);
                return 2;
            }
            padg[npadg].g0 = g0; padg[npadg].g1 = g1; padg[npadg].b = buttons(bs); npadg++;
        } else if (!strcmp(cmd, "ramlog") && k == 2) {
            if (!ramlog_f && !strcmp(a1, "on"))
                ramlog_f = open_out("ram", "bin");
        } else if (!strcmp(cmd, "census") && k == 2) {
            census_on = !strcmp(a1, "on");
        } else {
            fprintf(stderr, "pcesnap: %s:%d: bad command\n", script, ln);
            fclose(s);
            return 2;
        }
    }
    fclose(s);
    return 0;
}

static void *sym(void *lib, const char *name)
{
    void *p = dlsym(lib, name);
    if (!p) {
        fprintf(stderr, "pcesnap: core has no %s\n", name);
        exit(1);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *core = NULL, *cue = NULL, *script = NULL;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--cue")) cue = argv[i + 1];
        else if (!strcmp(argv[i], "--system")) system_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--script")) script = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out_dir = argv[i + 1];
    }
    if (!core || !cue || !system_dir || !script || !out_dir) {
        fprintf(stderr, "usage: pcesnap --core LIB --cue CUE --system DIR --script FILE --out DIR\n");
        return 2;
    }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "pcesnap: %s\n", dlerror());
        return 1;
    }
    void (*set_env)(retro_environment_t) = sym(lib, "retro_set_environment");
    void (*set_video)(retro_video_refresh_t) = sym(lib, "retro_set_video_refresh");
    void (*set_audio)(retro_audio_sample_t) = sym(lib, "retro_set_audio_sample");
    void (*set_audio_batch)(retro_audio_sample_batch_t) = sym(lib, "retro_set_audio_sample_batch");
    void (*set_poll)(retro_input_poll_t) = sym(lib, "retro_set_input_poll");
    void (*set_state)(retro_input_state_t) = sym(lib, "retro_set_input_state");
    void (*init)(void) = sym(lib, "retro_init");
    bool (*load)(const struct retro_game_info *) = sym(lib, "retro_load_game");
    void (*port)(unsigned, unsigned) = sym(lib, "retro_set_controller_port_device");
    core_run = sym(lib, "retro_run");
    core_bank = sym(lib, "rondo_bank");
    core_mpr = sym(lib, "rondo_mpr");
    core_pc = sym(lib, "rondo_pc");
    core_video = sym(lib, "rondo_video_snapshot");
    set_env(environment);
    set_video(video);
    set_audio(audio);
    set_audio_batch(audio_batch);
    set_poll(input_poll);
    set_state(input_state);
    init();
    struct retro_game_info gi = { cue, NULL, 0, NULL };
    if (!load(&gi)) {
        fprintf(stderr, "pcesnap: the core did not load %s\n", cue);
        return 1;
    }
    port(0, RETRO_DEVICE_JOYPAD);
    char path[4096];
    snprintf(path, sizeof path, "%s/census.csv", out_dir);
    census_f = fopen(path, "w");
    if (!census_f) {
        perror(path);
        return 1;
    }
    fprintf(census_f, "frame,sprites,s16x16,s16x32,s16x64,s32x16,s32x32,s32x64,spr_palettes,max_line_sprites,"
                      "max_line_slivers,max_line_cells,bg_palettes_screen,bg_palettes_bat,ct_bg_palettes,"
                      "ct_spr_palettes,screen_w,cr,max_line_snes_objects,sprite_cells,spr_pal_mask,bg_pal_mask_screen,"
                      "bg_pal_mask_bat,stage,stage_requested,game_mode,raster_effect,frame_tick\n");
    int rc = run_script(script);
    fclose(census_f);
    fprintf(stderr, "pcesnap: %lu frames\n", frames);
    return rc;
}
