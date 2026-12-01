/*
 * measure: what the original game asks of the PC Engine, frame by frame, measured on the pinned core
 * (setup.sh pce). A measuring tool for the SNES port; no part of the port.
 *
 *   measure --core LIB --cue CUE --system DIR --script FILE --out DIR [--idle LO-HI]... [--from FRAME]
 *
 * The script is pcebox's (wait, press, hold, run, include, random, shot, dump, poke, save, load).
 * --idle marks physical addresses (hex) as idle time: the game's main program is KernelIdle, a jump
 * to itself at bank $69 offset $0174 (D2174-D2176), and all its work runs in the frame interrupt.
 *
 * OUT/frames.csv, one row a frame:
 *   busy, total       master cycles outside the idle range, and in all
 *   bat_w, pat_w      VRAM words written into the BAT, and elsewhere; vce_w palette words; satb table copies
 *   dw, dh, mwr, cr   the picture's size and the VDC's mode registers; emu_w, emu_h the core's frame
 *   nvis              sprites with a pixel on screen; cells their distinct non-blank 16x16 cells
 *   obj16, objmix     OBJ a SNES needs with 16x16 only, and with 16x16 and 32x32
 *   maxpx, maxobj     the most sprite pixels, and 16x16 cells, on one line
 *   spal, scols       sprite palettes in use (mask) and their distinct colours
 *   sdist, sbins      sprite palettes with visible pixels, and how many remain when palettes that agree
 *                     at every colour index both use are merged
 *   bgvis_*, bgall_*  background tiles and palettes in the visible window, and in the whole BAT
 *   bcols, cols       distinct colours of the background, and of the whole picture
 *   miss128, miss96   sprite cells not in an LRU cache of that many cells (cells to upload)
 *   c_spr, c_card, c_snd   master cycles in the sprite table builder (bank $72), the System Card and
 *                     the sound driver (banks $75-$77)
 *   s_all ... s_vio   the frame's instructions priced in SNES master cycles as their direct 65816
 *                     equivalents (snescost.h): all, the three parts above, block moves, and loops
 *                     that write a VDC or VCE port
 *   s_sa1             the same, without the System Card, at the SA-1's bus timings
 * OUT/over.bin: for each frame with more than 8 sprite palettes, their used-index masks and colours.
 * OUT/top.csv: master cycles by physical address from --from on. OUT/marks.csv: frame of each shot.
 * OUT/psg.bin: every write to the PSG's ports: frame (4 bytes, low first), port $080x's x, value.
 * OUT/sound.csv: every call of SoundCommand: frame, the command in A; a second row with taken 1
 * when the driver was free and took it.
 * OUT/rows.csv: for each row of the core's frame, the frames in which it was not one flat colour
 * (which rows of the core's frame are the game's picture).
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"
#include "snescost.h"

static const char *system_dir, *out_dir;
static const char *answer(const char *key)
{
    static const struct { const char *k, *v; } a[] = {
        { "pce_cdbios", "System Card 3" }, { "pce_arcadecard", "disabled" }, { "pce_cdspeed", "1" },
        { "pce_cdimagecache", "disabled" }, { "pce_multitap", "disabled" },
        { "pce_default_joypad_type_p1", "2 Buttons" }, { "pce_Turbo_Toggling", "disabled" },
        { "pce_up_down_allowed", "disabled" }, { "pce_disable_softreset", "disabled" },
        { "pce_psgrevision", "HuC6280" }, { "pce_nospritelimit", "disabled" }, { "pce_ocmultiplier", "1" },
    };
    for (size_t i = 0; i < sizeof a / sizeof a[0]; i++)
        if (!strcmp(key, a[i].k))
            return a[i].v;
    return NULL;
}
static void core_log(enum retro_log_level level, const char *fmt, ...)
{
    va_list ap;
    if (level < RETRO_LOG_WARN) return;
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
}
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static bool environment(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char **)data = system_dir; return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)data = out_dir; return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback *)data)->log = core_log; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixfmt = *(enum retro_pixel_format *)data;
        return pixfmt == RETRO_PIXEL_FORMAT_XRGB8888 || pixfmt == RETRO_PIXEL_FORMAT_RGB565;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        v->value = answer(v->key);
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)data = false; return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *(unsigned *)data = 0; return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES: return true;
    default: return false;
    }
}
static uint32_t frame_px[1024 * 512];
static unsigned frame_w, frame_h;
static unsigned long frames;
static unsigned pad;
static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data) return;
    if (w > 1024) w = 1024;
    if (h > 512) h = 512;
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;
        if (pixfmt == RETRO_PIXEL_FORMAT_XRGB8888) { memcpy(frame_px + y * w, row, w * 4); continue; }
        for (unsigned x = 0; x < w; x++) {
            uint16_t c = ((const uint16_t *)row)[x];
            uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
            frame_px[y * w + x] = ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
        }
    }
    frame_w = w; frame_h = h;
}
static void audio(int16_t l, int16_t r) { (void)l; (void)r; }
static size_t audio_batch(const int16_t *d, size_t n) { (void)d; return n; }
static void input_poll(void) {}
static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    if (port != 0 || device != RETRO_DEVICE_JOYPAD) return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK) return (int16_t)pad;
    return (pad >> id) & 1;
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
            if (!strcmp(t, b[i].n)) break;
        if (i == sizeof b / sizeof b[0]) { fprintf(stderr, "measure: unknown button %s\n", t); exit(2); }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*core_run)(void);
static const uint8_t *(*core_bank)(unsigned);
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);
static uint64_t (*core_clock)(void);
static unsigned (*core_snapshot)(uint8_t *);
static size_t (*core_serialize_size)(void);
static bool (*core_serialize)(void *, size_t);
static bool (*core_unserialize)(const void *, size_t);

/* ---- CPU time ---- */
#define PHYS (1u << 21)
static uint64_t *cyc;                     /* per physical address, from --from on */
static uint8_t *idle;                     /* per physical address: 1 inside an --idle range */
static uint64_t last_clock, f_busy, f_total, f_spr, f_card, f_snd;
static uint32_t last_phys;
static unsigned long from_frame;
static double s_all, s_spr, s_card, s_snd, s_blk, s_vio, s_sa1;   /* s_sa1: everything but the card, at SA-1 timings */
static uint8_t *vionear;                 /* per physical address: within a loop that writes a VDC or VCE port */   /* the frame's work priced in SNES master cycles */

static unsigned code_byte(unsigned pc)
{
    const uint8_t *b = core_bank(core_mpr((pc >> 13) & 7) & 0xFF);
    return b ? b[pc & 0x1FFF] : 0;
}
static unsigned speed_of(unsigned hi)     /* master cycles of one access at logical address hi:xx */
{
    return (hi >= 0x20 && hi < 0x40) ? 8 : 6;   /* work RAM is slow; ports and (Fast)ROM are 6 */
}
static void price(unsigned pc, uint32_t phys)
{
    unsigned op = code_byte(pc), dsp = 8;
    double m;
    if (idle[phys]) return;
    switch (SNES_COST[op].kind) {
    case 1: dsp = speed_of(code_byte(pc + 2)); break;
    case 6: dsp = speed_of(code_byte(pc + 3)); break;
    case 3: { const uint8_t *z = core_bank(0xF8); dsp = speed_of(z[(code_byte(pc + 1) + 1) & 0xFF]); break; }
    case 5: dsp = 6; break;
    default: break;
    }
    m = SNES_COST[op].f * 6 + SNES_COST[op].p * 8 + SNES_COST[op].d * dsp + SNES_COST[op].i * 6 + SNES_COST[op].b10 * 0.6;
    if (SNES_COST[op].kind == 4) {          /* block move: MVN at 7 cycles a byte, or DMA at 8 master a byte to a port */
        unsigned n = code_byte(pc + 5) | code_byte(pc + 6) << 8, sh = code_byte(pc + 2), dh = code_byte(pc + 4);
        if (!n) n = 65536;
        double per = (sh < 0x20 || dh < 0x20) ? 8 : 3 * 6 + 2 * 8 + 2 * 6;
        m += n * per; s_blk += n * per;
    }
    s_all += m;
    if ((phys >> 13) >= 0x40) {
        unsigned ds = dsp == 8 ? 4 : 2;
        if (SNES_COST[op].kind == 2) ds = 2;
        if (SNES_COST[op].kind == 1 && code_byte(pc + 2) >= 0x20 && code_byte(pc + 2) < 0x28) ds = 2;
        double a = SNES_COST[op].f * 2 + SNES_COST[op].p * 2 + SNES_COST[op].d * ds + SNES_COST[op].i * 2 + SNES_COST[op].b10 * 0.2;
        if (op == 0x20 || op == 0x44 || op == 0x60 || op == 0x4C || op == 0x6C || op == 0x7C || op == 0x80) a += 2;
        if (SNES_COST[op].kind == 4) { unsigned n = code_byte(pc + 5) | code_byte(pc + 6) << 8; if (!n) n = 65536; a += n * (3 * 2 + 2 * 4 + 2 * 2); }
        s_sa1 += a;
    }
    { unsigned b = phys >> 13; if (b < 0x40) s_card += m; else if (b == 0x72 && (phys & 0x1FFF) < 0x220) s_spr += m; else if (b >= 0x75 && b <= 0x77) s_snd += m; else if (vionear[phys]) s_vio += m; }
}

/* Sound, as the game asks for it and as its driver plays it. */
struct rondo_regs { uint8_t a, x, y, s, p, speed; uint16_t pc; uint8_t mpr[8]; };
static void (*core_get_regs)(struct rondo_regs *);
static FILE *fpsg, *fsound;
#define SOUND_COMMAND 0xD2393u          /* SoundCommand, 69:4393: the command is in A */
#define SOUND_TAKEN   0xD2397u          /* its first instruction past the busy test */

static int exec_hook(void)
{
    uint64_t now = core_clock();
    uint64_t d = now - last_clock;
    unsigned pc = core_pc();

    f_total += d;
    if (!idle[last_phys]) f_busy += d;
    { unsigned b = last_phys >> 13; if (b < 0x40) f_card += d; else if (b == 0x72 && (last_phys & 0x1FFF) < 0x220) f_spr += d; else if (b >= 0x75 && b <= 0x77) f_snd += d; }
    if (frames >= from_frame) cyc[last_phys] += d;
    last_clock = now;
    last_phys = ((core_mpr(pc >> 13) & 0xFF) << 13) | (pc & 0x1FFF);
    price(pc, last_phys);
    if ((last_phys == SOUND_COMMAND || last_phys == SOUND_TAKEN) && fsound) {
        struct rondo_regs r;
        core_get_regs(&r);
        fprintf(fsound, "%lu,%02X,%d\n", frames, r.a, last_phys == SOUND_TAKEN);
    }
    return 0;
}

/* ---- VDC and VCE writes ---- */
static unsigned vdc_sel, vdc_mawr, vdc_cr, vdc_mwr, vdc_lo;
static unsigned long f_bat, f_pat, f_vce, f_satb;
static void wr_hook(uint32_t phys, uint8_t v)
{
    if ((phys >> 13) != 0xFF) return;
    unsigned a = phys & 0x1FFF;
    if (a < 0x800 && !vionear[last_phys]) { uint32_t lo = last_phys >= 40 ? last_phys - 40 : 0; for (uint32_t q = lo; q < last_phys + 24 && q < PHYS; q++) vionear[q] = 1; }
    if (a < 0x400) {
        switch (a & 3) {
        case 0: vdc_sel = v & 31; break;
        case 2:
            vdc_lo = v;
            if (vdc_sel == 0) vdc_mawr = (vdc_mawr & 0xFF00) | v;
            else if (vdc_sel == 5) vdc_cr = (vdc_cr & 0xFF00) | v;
            else if (vdc_sel == 9) vdc_mwr = v;
            break;
        case 3:
            if (vdc_sel == 0) vdc_mawr = (vdc_mawr & 0xFF) | (v << 8);
            else if (vdc_sel == 5) vdc_cr = (vdc_cr & 0xFF) | (v << 8);
            else if (vdc_sel == 0x13) f_satb++;
            else if (vdc_sel == 2) {
                static const unsigned inc[4] = { 1, 32, 64, 128 };
                unsigned bw = 32u << ((vdc_mwr >> 4) & 3), bh = (vdc_mwr & 0x40) ? 64 : 32;
                if (bw > 128) bw = 128;
                if (vdc_mawr < bw * bh) f_bat++; else f_pat++;
                vdc_mawr = (vdc_mawr + inc[(vdc_cr >> 11) & 3]) & 0xFFFF;
            }
            break;
        }
    } else if (a < 0x800) {
        if ((a & 7) == 5) f_vce++;
    } else if (a < 0xC00) {
        if (fpsg && (a & 15) < 10) { uint8_t rec[6] = { (uint8_t)frames, (uint8_t)(frames >> 8), (uint8_t)(frames >> 16), (uint8_t)(frames >> 24), (uint8_t)(a & 15), v }; fwrite(rec, 1, 6, fpsg); }
    }
}

/* ---- the picture ---- */
#define SNAP (131072 + 512 + 1024 + 19 * 4)
static uint8_t snap[SNAP + 64];
static uint16_t vram[65536], sat[256], pal[512];
static uint32_t reg[19];

static uint64_t hash_words(const uint16_t *p, unsigned n, int *blank)
{
    uint64_t h = 1469598103934665603ull;
    int z = 1;
    for (unsigned i = 0; i < n; i++) {
        if (p[i]) z = 0;
        h = (h ^ p[i]) * 1099511628211ull;
    }
    *blank = z;
    return h;
}

/* A small open-addressing set of 64-bit keys, cleared per use. */
typedef struct { uint64_t *k; unsigned cap, n; } Set;
static void set_init(Set *s, unsigned cap) { s->k = calloc(cap, 8); s->cap = cap; s->n = 0; }
static void set_clear(Set *s) { memset(s->k, 0, (size_t)s->cap * 8); s->n = 0; }
static int set_add(Set *s, uint64_t key)
{
    if (!key) key = 1;
    unsigned i = (unsigned)(key * 0x9E3779B97F4A7C15ull >> 40) % s->cap;
    while (s->k[i]) { if (s->k[i] == key) return 0; i = (i + 1) % s->cap; }
    s->k[i] = key; s->n++;
    return 1;
}

/* LRU cache of sprite cells by content: misses in a frame are cells that would have to be uploaded. */
typedef struct { uint64_t key[256]; unsigned long used[256]; unsigned cap; } Lru;
static unsigned lru_touch(Lru *c, uint64_t key, unsigned long now)
{
    unsigned old = 0;
    for (unsigned i = 0; i < c->cap; i++) {
        if (c->key[i] == key) { c->used[i] = now; return 0; }
        if (c->used[i] < c->used[old]) old = i;
    }
    c->key[old] = key; c->used[old] = now;
    return 1;
}
static Lru lru128 = { .cap = 128 }, lru96 = { .cap = 96 };
static Set cells, bgt, bgc, cols, scols, bcols;
static FILE *fcsv, *fover;

static void picture(void)
{
    unsigned n = core_snapshot(snap);
    if (n < SNAP) return;
    for (unsigned i = 0; i < 65536; i++) vram[i] = snap[2 * i] | snap[2 * i + 1] << 8;
    for (unsigned i = 0; i < 256; i++) sat[i] = snap[131072 + 2 * i] | snap[131072 + 2 * i + 1] << 8;
    for (unsigned i = 0; i < 512; i++) pal[i] = (snap[131584 + 2 * i] | snap[131584 + 2 * i + 1] << 8) & 0x1FF;
    for (unsigned i = 0; i < 19; i++) memcpy(&reg[i], snap + 132608 + 4 * i, 4);

    unsigned cr = reg[2], mwr = reg[6], hdr = reg[8], vdw = reg[10];
    unsigned dw = ((hdr & 0x7F) + 1) * 8, dh = (vdw & 0x1FF) + 1;
    if (dh > 242) dh = 242;

    /* sprites */
    static unsigned line_px[1024], line_obj[1024];
    memset(line_px, 0, sizeof line_px); memset(line_obj, 0, sizeof line_obj);
    set_clear(&cells); set_clear(&scols); set_clear(&cols); set_clear(&bcols);
    unsigned nvis = 0, obj16 = 0, objmix = 0, spal = 0, miss128 = 0, miss96 = 0, big = 0, sbins = 0, sdist = 0;
    unsigned used[16] = { 0 };            /* per sprite palette: the colour indices its visible pixels use */
    if (cr & 0x40) for (unsigned i = 0; i < 64; i++) {
        unsigned y = sat[4 * i] & 0x3FF, x = sat[4 * i + 1] & 0x3FF, p = (sat[4 * i + 2] >> 1) & 0x3FF, at = sat[4 * i + 3];
        unsigned w = (at & 0x100) ? 32 : 16, cgy = (at >> 12) & 3, h = cgy == 0 ? 16 : cgy == 1 ? 32 : 64;
        if (w == 32) p &= ~1u;
        if (h == 32) p &= ~2u; else if (h == 64) p &= ~6u;
        if (x + w <= 32 || x >= 32 + dw || y + h <= 64 || y >= 64 + dh) continue;
        unsigned any = 0, nb[4] = { 0 };
        for (unsigned cy = 0; cy < h / 16; cy++)
            for (unsigned cx = 0; cx < w / 16; cx++) {
                unsigned cell = (p + cx + cy * 2) & 0x3FF;
                int blank;
                uint64_t k = hash_words(vram + ((cell * 64) & 0x7FFF), 64, &blank);
                if ((cell * 64) >= 0x8000) blank = 1;
                if (blank) continue;
                any = 1; obj16++; nb[cy / 2]++;
                { const uint16_t *c = vram + cell * 64;
                  for (unsigned r = 0; r < 16; r++) { uint16_t a = c[r], b2 = c[16 + r], c2 = c[32 + r], d2 = c[48 + r];
                    for (unsigned x = 0; x < 16; x++) used[at & 15] |= 1u << (((a >> x) & 1) | ((b2 >> x) & 1) << 1 | ((c2 >> x) & 1) << 2 | ((d2 >> x) & 1) << 3); } }
                if (set_add(&cells, k)) { miss128 += lru_touch(&lru128, k, frames); miss96 += lru_touch(&lru96, k, frames); }
                for (unsigned l = 0; l < 16; l++) { unsigned yy = y + cy * 16 + l; if (yy < 1024) line_obj[yy]++; }
            }
        if (!any) continue;
        nvis++;
        if (w == 32 && h >= 32) { big++; for (unsigned b = 0; b < h / 32; b++) objmix += nb[b] ? 1 : 0; }
        else objmix += nb[0] + nb[1] + nb[2] + nb[3];
        for (unsigned l = 0; l < h; l++) if (y + l < 1024) line_px[y + l] += w;
        spal |= 1u << (at & 15);
    }
    {   /* palettes that can share one SNES palette without touching pixels: equal colours at every index both use */
        unsigned bm[16], bv[16][16], nb2 = 0;
        for (unsigned q = 0; q < 16; q++) {
            unsigned m = used[q] & 0xFFFE, placed = 0;
            if (!m) continue;
            sdist++;
            for (unsigned b = 0; b < nb2 && !placed; b++) {
                unsigned ok = 1;
                for (unsigned c = 1; c < 16; c++) if ((m & bm[b]) >> c & 1 && bv[b][c] != pal[256 + q * 16 + c]) ok = 0;
                if (ok) { for (unsigned c = 1; c < 16; c++) if (m >> c & 1) bv[b][c] = pal[256 + q * 16 + c]; bm[b] |= m; placed = 1; }
            }
            if (!placed) { bm[nb2] = m; for (unsigned c = 1; c < 16; c++) bv[nb2][c] = pal[256 + q * 16 + c]; nb2++; }
        }
        sbins = nb2;
        if (sdist > 8 && fover) { uint16_t rec[2 + 16 + 256]; rec[0] = (uint16_t)frames; rec[1] = (uint16_t)(frames >> 16); for (unsigned q = 0; q < 16; q++) { rec[2 + q] = (uint16_t)used[q]; for (unsigned c = 0; c < 16; c++) rec[18 + q * 16 + c] = pal[256 + q * 16 + c]; } fwrite(rec, 2, 274, fover); }
    }
    unsigned maxpx = 0, maxobj = 0;
    for (unsigned y = 64; y < 64 + dh; y++) { if (line_px[y] > maxpx) maxpx = line_px[y]; if (line_obj[y] > maxobj) maxobj = line_obj[y]; }
    for (unsigned q = 0; q < 16; q++) if (spal >> q & 1)
        for (unsigned c = 1; c < 16; c++) { set_add(&scols, 0x1000 | pal[256 + q * 16 + c]); set_add(&cols, 0x1000 | pal[256 + q * 16 + c]); }

    /* background */
    unsigned bw = 32u << ((mwr >> 4) & 3), bh = (mwr & 0x40) ? 64 : 32;
    if (bw > 128) bw = 128;
    unsigned bxr = reg[4] & 0x3FF, byr = reg[5] & 0x1FF;
    unsigned allpal = 0, vispal = 0, tmax = 0, alltiles, vistiles, viscont;
    set_clear(&bgt);
    for (unsigned i = 0; i < bw * bh; i++) { set_add(&bgt, 0x10000 | (vram[i] & 0xFFF)); allpal |= 1u << (vram[i] >> 12); }
    alltiles = bgt.n;
    set_clear(&bgt); set_clear(&bgc);
    if (cr & 0x80) for (unsigned ry = 0; ry <= dh / 8; ry++)
        for (unsigned rx = 0; rx <= dw / 8; rx++) {
            unsigned e = vram[((byr / 8 + ry) % bh) * bw + ((bxr / 8 + rx) % bw)], t = e & 0xFFF;
            int blank;
            set_add(&bgt, 0x10000 | t);
            if (t > tmax) tmax = t;
            if (t * 16 < 0x8000) set_add(&bgc, hash_words(vram + t * 16, 16, &blank));
            vispal |= 1u << (e >> 12);
        }
    vistiles = bgt.n; viscont = bgc.n;
    set_add(&bcols, 0x1000 | pal[0]); set_add(&cols, 0x1000 | pal[0]);
    for (unsigned q = 0; q < 16; q++) if (vispal >> q & 1)
        for (unsigned c = 1; c < 16; c++) { set_add(&bcols, 0x1000 | pal[q * 16 + c]); set_add(&cols, 0x1000 | pal[q * 16 + c]); }

    fprintf(fcsv, "%lu,%llu,%llu,%lu,%lu,%lu,%lu,%u,%u,%02X,%04X,%u,%u,%u,%u,%u,%u,%u,%u,%04X,%u,%u,%u,%u,%04X,%04X,%u,%u,%u,%u,%u,%u,%u,%llu,%llu,%llu,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%u,%u,%.0f\n",
            frames, (unsigned long long)f_busy, (unsigned long long)f_total, f_bat, f_pat, f_vce, f_satb,
            dw, dh, mwr & 0xFF, cr & 0xFFFF, frame_w, frame_h,
            nvis, cells.n, obj16, objmix, maxpx, maxobj, spal, scols.n,
            vistiles, viscont, alltiles, vispal, allpal, bcols.n, cols.n, miss128, miss96, tmax, big, pad, (unsigned long long)f_spr, (unsigned long long)f_card, (unsigned long long)f_snd, s_all, s_spr, s_card, s_snd, s_blk, s_vio, sdist, sbins, s_sa1);
    f_busy = f_total = f_spr = f_card = f_snd = 0; s_all = s_spr = s_card = s_snd = s_blk = s_vio = s_sa1 = 0; f_bat = f_pat = f_vce = f_satb = 0;
}

static unsigned long row_busy[512];     /* per output row: frames in which it was not one flat colour */
static void rows(void)
{
    for (unsigned y = 0; y < frame_h && y < 512; y++) {
        const uint32_t *r = frame_px + y * frame_w;
        for (unsigned x = 1; x < frame_w; x++)
            if (r[x] != r[0]) { row_busy[y]++; break; }
    }
}
static void run(unsigned long n)
{
    while (n--) { core_run(); frames++; picture(); rows(); }
}
static void random_play(uint32_t seed, unsigned long n, unsigned long hold)
{
    static const char *states[] = {
        "RIGHT", "RIGHT", "RIGHT+II", "RIGHT+I", "II", "I", "LEFT", "LEFT+II",
        "DOWN+I", "UP+I", "RIGHT+UP+I", "DOWN", "UP", "RIGHT+II", "I", "RIGHT",
    };
    uint32_t x = seed ? seed : 1;
    while (n) {
        unsigned long k = n < hold ? n : hold;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        pad = (x >> 8) % 7 == 0 ? 0 : buttons(states[x & 15]);
        run(k);
        n -= k;
    }
    pad = 0;
}
static FILE *fmarks;
static void shot(const char *name)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%u %u\n255\n", frame_w, frame_h);
    for (unsigned i = 0; i < frame_w * frame_h; i++) {
        uint8_t rgb[3] = { frame_px[i] >> 16, frame_px[i] >> 8, frame_px[i] };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    fprintf(fmarks, "%lu,%s\n", frames, name); fflush(fmarks);
}
static int poke(unsigned bank, unsigned off, unsigned v)
{
    uint8_t *p = (uint8_t *)core_bank(bank);
    if (!p || v > 0xFF || off >= 0x2000) return 1;
    p[off] = (uint8_t)v;
    return 0;
}
static int run_script(const char *script, int depth)
{
    FILE *s = fopen(script, "r");
    char line[512], cmd[32], a1[128];
    int ln = 0;
    if (!s) { fprintf(stderr, "measure: cannot open %s\n", script); return 2; }
    while (fgets(line, sizeof line, s)) {
        unsigned long n = 0;
        ln++;
        char *h = strchr(line, '#');
        if (h) *h = 0;
        int k = sscanf(line, "%31s %127s %lu", cmd, a1, &n);
        if (k <= 0) continue;
        if (!strcmp(cmd, "wait") && k >= 2) { pad = 0; run(strtoul(a1, NULL, 10)); }
        else if (!strcmp(cmd, "random") && k == 3) {
            unsigned long hold = 8; char a3[32];
            if (sscanf(line, "%*s %*s %*s %31s", a3) == 1) hold = strtoul(a3, NULL, 10);
            random_play((uint32_t)strtoul(a1, NULL, 10), n, hold ? hold : 8);
        }
        else if (!strcmp(cmd, "hold") && k == 2) pad = buttons(a1);
        else if (!strcmp(cmd, "run") && k == 2) run(strtoul(a1, NULL, 10));
        else if (!strcmp(cmd, "press") && k == 3) { pad = buttons(a1); run(n); pad = 0; }
        else if (!strcmp(cmd, "include") && k == 2) {
            char path[4096];
            const char *slash = strrchr(script, '/');
            if (a1[0] == '/' || !slash) snprintf(path, sizeof path, "%s", a1);
            else snprintf(path, sizeof path, "%.*s/%s", (int)(slash - script), script, a1);
            if (depth > 8 || run_script(path, depth + 1)) { fclose(s); return 2; }
        }
        else if (!strcmp(cmd, "shot") && k == 2) shot(a1);
        else if (!strcmp(cmd, "dump") && k == 2) {
            char path[4096]; snprintf(path, sizeof path, "%s/%s.ram", out_dir, a1);
            FILE *f = fopen(path, "wb"); static const uint8_t zero[8192];
            for (unsigned b = 0x68; b <= 0x88 && f; b++) { const uint8_t *q = core_bank(b == 0x88 ? 0xF8 : b); fwrite(q ? q : zero, 1, 8192, f); }
            if (f) { uint8_t m[8]; for (int i = 0; i < 8; i++) m[i] = (uint8_t)core_mpr(i); fwrite(m, 1, 8, f); fclose(f); }
        }
        else if (!strcmp(cmd, "save") && k == 2) {
            size_t sz = core_serialize_size(); void *b = malloc(sz); FILE *f = fopen(a1, "wb");
            if (!b || !f || !core_serialize(b, sz)) { fprintf(stderr, "measure: save failed\n"); return 2; }
            fwrite(b, 1, sz, f); fclose(f); free(b);
        }
        else if (!strcmp(cmd, "load") && k == 2) {
            size_t sz = core_serialize_size(); void *b = malloc(sz); FILE *f = fopen(a1, "rb");
            if (!b || !f || fread(b, 1, sz, f) != sz || !core_unserialize(b, sz)) { fprintf(stderr, "measure: load failed\n"); return 2; }
            fclose(f); free(b);
        }
        else if (!strcmp(cmd, "poke") && k >= 2) {
            char a2[32]; const char *colon = strchr(a1, ':'); unsigned v, bank, off;
            if (sscanf(line, "%*s %*s %31s", a2) != 1) { fprintf(stderr, "measure: %s:%d: poke\n", script, ln); return 2; }
            v = (unsigned)strtoul(a2[0] == '$' ? a2 + 1 : a2, NULL, 16);
            if (colon) { bank = (unsigned)strtoul(a1, NULL, 16); off = (unsigned)strtoul(colon + 1, NULL, 16); }
            else { unsigned ad = (unsigned)strtoul(a1[0] == '$' ? a1 + 1 : a1, NULL, 16); bank = core_mpr(ad >> 13); off = ad & 0x1FFF; }
            if (poke(bank, off, v)) { fprintf(stderr, "measure: %s:%d: poke: no RAM there\n", script, ln); return 2; }
        }
        else { fprintf(stderr, "measure: %s:%d: unsupported command %s\n", script, ln, cmd); fclose(s); return 2; }
    }
    fclose(s);
    return 0;
}
static void *sym(void *lib, const char *name)
{
    void *p = dlsym(lib, name);
    if (!p) { fprintf(stderr, "measure: core has no %s\n", name); exit(1); }
    return p;
}
typedef struct { uint32_t a; uint64_t c; } Top;
static int top_cmp(const void *x, const void *y)
{
    const Top *a = x, *b = y;
    return a->c < b->c ? 1 : a->c > b->c ? -1 : 0;
}
int main(int argc, char **argv)
{
    const char *core = NULL, *cue = NULL, *script = NULL;
    char path[4096];
    cyc = calloc(PHYS, 8); idle = calloc(PHYS, 1); vionear = calloc(PHYS, 1);
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--cue")) cue = argv[i + 1];
        else if (!strcmp(argv[i], "--system")) system_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--script")) script = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--from")) from_frame = strtoul(argv[i + 1], NULL, 10);
        else if (!strcmp(argv[i], "--idle")) {
            unsigned lo, hi;
            if (sscanf(argv[i + 1], "%x-%x", &lo, &hi) != 2 || hi >= PHYS || lo > hi) { fprintf(stderr, "measure: --idle LO-HI\n"); return 2; }
            for (unsigned a = lo; a <= hi; a++) idle[a] = 1;
        }
        else { fprintf(stderr, "measure: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!core || !cue || !system_dir || !script || !out_dir) { fprintf(stderr, "usage: see the head of measure.c\n"); return 2; }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "measure: %s\n", dlerror()); return 1; }
    ((void (*)(retro_environment_t))sym(lib, "retro_set_environment"))(environment);
    ((void (*)(retro_video_refresh_t))sym(lib, "retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym(lib, "retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym(lib, "retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym(lib, "retro_set_input_poll"))(input_poll);
    ((void (*)(retro_input_state_t))sym(lib, "retro_set_input_state"))(input_state);
    core_run = (void (*)(void))sym(lib, "retro_run");
    core_serialize_size = (size_t (*)(void))sym(lib, "retro_serialize_size");
    core_serialize = (bool (*)(void *, size_t))sym(lib, "retro_serialize");
    core_unserialize = (bool (*)(const void *, size_t))sym(lib, "retro_unserialize");
    core_bank = (const uint8_t *(*)(unsigned))sym(lib, "rondo_bank");
    core_mpr = (unsigned (*)(unsigned))sym(lib, "rondo_mpr");
    core_pc = (unsigned (*)(void))sym(lib, "rondo_pc");
    core_clock = (uint64_t (*)(void))sym(lib, "rondo_clock");
    core_snapshot = (unsigned (*)(uint8_t *))sym(lib, "rondo_video_snapshot");
    core_get_regs = (void (*)(struct rondo_regs *))sym(lib, "rondo_get_regs");
    ((void (*)(void))sym(lib, "retro_init"))();
    struct retro_game_info game = { cue, NULL, 0, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&game)) { fprintf(stderr, "measure: the core refused %s\n", cue); return 1; }
    ((void (*)(unsigned, unsigned))sym(lib, "retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    ((void (*)(void *, void *, void *))sym(lib, "rondo_set_hooks"))(NULL, (void *)wr_hook, NULL);
    ((void (*)(int (*)(void), void (*)(void)))sym(lib, "rondo_set_exec_hook"))(exec_hook, NULL);

    set_init(&cells, 4096); set_init(&bgt, 32768); set_init(&bgc, 32768); set_init(&cols, 2048); set_init(&scols, 2048); set_init(&bcols, 2048);
    snprintf(path, sizeof path, "%s/frames.csv", out_dir);
    fcsv = fopen(path, "w");
    { char p2[4096]; snprintf(p2, sizeof p2, "%s/over.bin", out_dir); fover = fopen(p2, "wb"); }
    snprintf(path, sizeof path, "%s/marks.csv", out_dir);
    fmarks = fopen(path, "w");
    snprintf(path, sizeof path, "%s/psg.bin", out_dir);
    fpsg = fopen(path, "wb");
    snprintf(path, sizeof path, "%s/sound.csv", out_dir);
    fsound = fopen(path, "w");
    if (fsound) fprintf(fsound, "frame,command,taken\n");
    if (!fcsv || !fmarks) { fprintf(stderr, "measure: cannot write to %s\n", out_dir); return 1; }
    fprintf(fcsv, "frame,busy,total,bat_w,pat_w,vce_w,satb,dw,dh,mwr,cr,emu_w,emu_h,nvis,cells,obj16,objmix,maxpx,maxobj,spal,scols,"
                  "bgvis_tiles,bgvis_content,bgall_tiles,bgvis_pal,bgall_pal,bcols,cols,miss128,miss96,tmax,big,pad,c_spr,c_card,c_snd,s_all,s_spr,s_card,s_snd,s_blk,s_vio,sdist,sbins,s_sa1\n");
    last_clock = core_clock();
    int rc = run_script(script, 0);
    fclose(fcsv); fclose(fmarks); if (fover) fclose(fover); if (fpsg) fclose(fpsg); if (fsound) fclose(fsound);

    snprintf(path, sizeof path, "%s/rows.csv", out_dir);
    {   FILE *fr = fopen(path, "w");
        fprintf(fr, "row,frames_not_flat\n");
        for (unsigned y = 0; y < frame_h && y < 512; y++) fprintf(fr, "%u,%lu\n", y, row_busy[y]);
        fclose(fr);
    }
    Top *top = malloc(sizeof(Top) * 400000);
    unsigned nt = 0;
    uint64_t all = 0;
    for (uint32_t a = 0; a < PHYS; a++) all += cyc[a];
    /* keep the 4096 largest by a threshold pass */
    uint64_t thr = 0;
    for (uint32_t a = 0; a < PHYS && nt < 400000; a++) if (cyc[a] > thr) { top[nt].a = a; top[nt].c = cyc[a]; nt++; }
    qsort(top, nt, sizeof(Top), top_cmp);
    snprintf(path, sizeof path, "%s/top.csv", out_dir);
    FILE *f = fopen(path, "w");
    fprintf(f, "bank,offset,cycles,share\n");
    for (unsigned i = 0; i < nt; i++)
        fprintf(f, "%02X,%04X,%llu,%.5f\n", top[i].a >> 13, top[i].a & 0x1FFF, (unsigned long long)top[i].c, (double)top[i].c / (double)all);
    fclose(f);
    printf("measure: %lu frames\n", frames);
    return rc;
}
