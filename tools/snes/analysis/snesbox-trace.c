/*
 * snesbox: the prototype cart run headless on the cycle-accurate bsnes core (the Stunt Race FX decomp's
 * patched build: tools/toolchains/bsnes in that repo), with its speed shortcuts off, as sfxbox runs it.
 *
 *   snesbox --core LIB --rom ROM --script FILE --out DIR [--wav FILE] [--raw FILE] [--entropy None|Low|High] [--opt KEY=VALUE]...
 *
 * --entropy: the core's power-on fill of work RAM and the like (bsnes_entropy); None by default, so runs repeat;
 * Low or High as a console's RAM comes up (bsnes seeds it afresh each run).
 * --opt: one core option's answer in place of the table's (repeatable), e.g. to see a player's own settings.
 * --wav: the core's sound, 16-bit stereo, as a WAV file at the core's sample rate. --raw: every frame run as 512 x 448
 * RGB24 (a 256-wide or 224-high picture doubled), for a video encoder (ffmpeg -f rawvideo -pix_fmt rgb24 -s 512x448
 * -r the core's rate, printed at the end).
 *
 * Script, one command per line ('#' starts a comment):
 *   wait N          run N frames, the pad released
 *   press B[+B] N   hold buttons N frames (B Y SELECT START UP DOWN LEFT RIGHT A X L R)
 *   shot NAME       the last frame as DIR/NAME.ppm
 *   iram NAME       the SA-1's I-RAM ($00:3000-$37FF, 2 KB) as DIR/NAME.iram
 *   bwram NAME      BW-RAM ($40:0000-$43:FFFF, 256 KB) as DIR/NAME.bwram
 *   video NAME      VRAM (64 KB), OAM (544 B) and CGRAM (512 B) as DIR/NAME.vid
 *   wram NAME       S-CPU work RAM (128 KB) as DIR/NAME.wram
 *   poke BB:AAAA V [N]  write byte V (hex) at BB:AAAA through the S-CPU bus; with N, before each of N frames run
 *   reset           the console's reset (retro_reset): the cart's RAM and BW-RAM kept, as on the cart
 *   padgame G0 G1 B[+B]  from then on, the buttons held (with any the other commands hold) while the game frame is
 *                   in G0..G1-1: the game frame counted as sprram.py counts it, from the stage's mode (zGameMode 5,
 *                   I-RAM $3030) by zFrameTick ($3032) steps, read through the bus after every frame; so an input
 *                   is the same by game frame however the cart's frames fall against the console's
 *   trace NAME A N [A2 N2]  from then on, after every frame, the bus's bytes A..A+N-1 (and A2..) appended to
 *                   DIR/NAME.trc (hex addresses and lengths)
 * Memory is read through the core's S-CPU bus between frames (I-RAM, BW-RAM: no side effects).
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *outdir;
static const char *entropy = "None";
static char *opts[32];
static unsigned nopts;
static unsigned pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static uint32_t frame[512 * 512];
static unsigned fw, fh;
static uint16_t pad;
static struct { unsigned long g0, g1; uint16_t b; } padg[32];
static unsigned npadg;
static long gframe = -1;                /* the game frame (padgame), -1 before the stage's mode */
static unsigned gtick;
static unsigned long frames;

static bool env(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = outdir;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixfmt = *(const unsigned *)data;
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        /* Every option the core declares, answered at the console's own behaviour: no speed shortcuts (scanline
           PPU, accurate DSP, coprocessors in step), no overclock, no picture processing (blur, NTSC filters,
           overscan, deinterlace), the hardware's limits kept (VRAM writes outside the vertical blank blocked, the
           sprite line limit, no fast maths, no HD mode 7 or run-ahead), no hotfixes; the power-on fill as --entropy
           asks (None by default, so runs repeat). A key not in the table is reported, not left at the core's own
           default. */
        struct retro_variable *v = data;
        static const char *fixed[][2] = {
            { "bsnes_ppu_fast", "OFF" }, { "bsnes_dsp_fast", "OFF" }, { "bsnes_coprocessor_delayed_sync", "OFF" },
            { "bsnes_coprocessor_prefer_hle", "OFF" },
            { "bsnes_cpu_overclock", "100" }, { "bsnes_cpu_sfx_overclock", "100" }, { "bsnes_sfx_overclock", "100" },
            { "bsnes_cpu_sa1_overclock", "100" }, { "bsnes_sa1_overclock", "100" },
            { "bsnes_hotfixes", "OFF" }, { "bsnes_blur_emulation", "OFF" }, { "bsnes_video_filter", "None" },
            { "bsnes_ppu_no_vram_blocking", "OFF" }, { "bsnes_ppu_no_sprite_limit", "OFF" },
            { "bsnes_ppu_show_overscan", "OFF" }, { "bsnes_ppu_deinterlace", "OFF" }, { "bsnes_cpu_fastmath", "OFF" },
            { "bsnes_run_ahead_frames", "OFF" }, { "bsnes_aspect_ratio", "8:7" },
            { "bsnes_dsp_cubic", "OFF" }, { "bsnes_dsp_echo_shadow", "OFF" },
            { "bsnes_mode7_scale", "1x" }, { "bsnes_mode7_perspective", "OFF" }, { "bsnes_mode7_supersample", "OFF" },
            { "bsnes_mode7_mosaic", "OFF" }, { "bsnes_sgb_bios", "SGB1.sfc" },
        };
        for (unsigned i = 0; i < nopts; i++) {
            size_t n = strcspn(opts[i], "=");
            if (strlen(v->key) == n && !strncmp(v->key, opts[i], n)) {
                v->value = opts[i] + n + 1;
                return true;
            }
        }
        if (!strcmp(v->key, "bsnes_entropy")) {
            v->value = entropy;
            return true;
        }
        for (unsigned i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
            if (!strcmp(v->key, fixed[i][0])) {
                v->value = fixed[i][1];
                return true;
            }
        fprintf(stderr, "snesbox: core option %s not answered (left at the core's default)\n", v->key);
        return false;
    }
    default:
        return false;
    }
}

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data)
        return;
    if (w > 512) w = 512;
    if (h > 512) h = 512;
    fw = w;
    fh = h;
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;
        for (unsigned x = 0; x < w; x++) {
            uint32_t c;
            if (pixfmt == RETRO_PIXEL_FORMAT_XRGB8888)
                c = ((const uint32_t *)row)[x];
            else {
                uint16_t p = ((const uint16_t *)row)[x];
                if (pixfmt == RETRO_PIXEL_FORMAT_RGB565)
                    c = ((p >> 11 & 31) << 19) | ((p >> 5 & 63) << 10) | ((p & 31) << 3);
                else
                    c = ((p >> 10 & 31) << 19) | ((p >> 5 & 31) << 11) | ((p & 31) << 3);
            }
            frame[y * 512 + x] = c;
        }
    }
}

static FILE *wav_f, *raw_f;
/* cputrace FILE N: every S-CPU instruction of the next N frames as (master clock, PC) words, through the core's
   per-instruction hook (sfxbox_cpu_exec, returning 0: the instruction runs) and its clock (sfxbox_core_clock) */
static FILE *ct_f;
static unsigned long ct_left;
static int (**ct_hook)(uint32_t);
static uint32_t (*ct_clock)(void);
static uint8_t (*bus_read)(uint32_t);
/* pctrace NAME N PC1 PC2 FROM LEN [FROM LEN]...: over the next N frames, at each execution of PC1 the master clock (a
   record: clock, 0, then $3206, $3226 and the 256 bytes at $40:0000: the cart's FrameReady, VCgDirty, CgBuf); at each of PC2 the clock, 1, then the bus's bytes FROM..FROM+LEN-1 (five ranges at most) */
static FILE *pt_f;
static uint32_t pt_pc[2], pt_at[6], pt_n[6];
static int ct_exec(uint32_t pc)
{
    if (pt_f) {
        for (int k = 0; k < 2; k++)
            if (pc == pt_pc[k]) {
                uint32_t w[2] = { ct_clock(), (uint32_t)k };
                fwrite(w, 4, 2, pt_f);
                if (!k) {               /* at PC1: FrameReady and VCgDirty, then the background colours (CgBuf) */
                    fputc(bus_read(0x003206), pt_f);
                    fputc(bus_read(0x003226), pt_f);
                    for (uint32_t i = 0; i < 256; i++)
                        fputc(bus_read(0x400000 + i), pt_f);
                }
                if (k)
                    for (int r = 0; r < 6; r++)
                        for (uint32_t i = 0; i < pt_n[r]; i++)
                            fputc(bus_read(pt_at[r] + i), pt_f);
            }
        return 0;
    }
    uint32_t w[2] = { ct_clock(), pc };
    fwrite(w, 4, 2, ct_f);
    return 0;
}
static unsigned long wav_n;
static void audio(int16_t l, int16_t r)
{
    if (wav_f) {
        int16_t s[2] = { l, r };
        fwrite(s, 2, 2, wav_f);
        wav_n++;
    }
}
static size_t audio_batch(const int16_t *d, size_t n)
{
    if (wav_f) {
        fwrite(d, 4, n, wav_f);
        wav_n += n;
    }
    return n;
}
static void raw_frame(void)
{
    static uint8_t row[512 * 3];
    for (unsigned y = 0; y < 448; y++) {
        unsigned sy = fh <= 224 ? y / 2 : y;
        for (unsigned x = 0; x < 512; x++) {
            uint32_t p = frame[sy * 512 + (fw <= 256 ? x / 2 : x)];
            row[3 * x] = p >> 16 & 255;
            row[3 * x + 1] = p >> 8 & 255;
            row[3 * x + 2] = p & 255;
        }
        fwrite(row, 1, sizeof row, raw_f);
    }
}
static void put32(FILE *f, uint32_t v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24, f); }
static void wav_header(FILE *f, unsigned rate, unsigned long n)
{
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); put32(f, 36 + 4 * n); fwrite("WAVEfmt ", 1, 8, f); put32(f, 16);
    put32(f, 1 | 2u << 16); put32(f, rate); put32(f, rate * 4); put32(f, 4 | 16u << 16);
    fwrite("data", 1, 4, f); put32(f, 4 * n);
}
static void poll(void) {}
static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    if (port || device != RETRO_DEVICE_JOYPAD)
        return 0;
    uint16_t p = pad;
    for (unsigned i = 0; i < npadg; i++)
        if (gframe >= 0 && (unsigned long)gframe >= padg[i].g0 && (unsigned long)gframe < padg[i].g1)
            p |= padg[i].b;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)p;
    return (p >> id) & 1;
}

static uint16_t buttons(const char *s)
{
    static const struct { const char *n; unsigned id; } b[] = {
        { "B", RETRO_DEVICE_ID_JOYPAD_B }, { "Y", RETRO_DEVICE_ID_JOYPAD_Y },
        { "SELECT", RETRO_DEVICE_ID_JOYPAD_SELECT }, { "START", RETRO_DEVICE_ID_JOYPAD_START },
        { "UP", RETRO_DEVICE_ID_JOYPAD_UP }, { "DOWN", RETRO_DEVICE_ID_JOYPAD_DOWN },
        { "LEFT", RETRO_DEVICE_ID_JOYPAD_LEFT }, { "RIGHT", RETRO_DEVICE_ID_JOYPAD_RIGHT },
        { "A", RETRO_DEVICE_ID_JOYPAD_A }, { "X", RETRO_DEVICE_ID_JOYPAD_X },
        { "L", RETRO_DEVICE_ID_JOYPAD_L }, { "R", RETRO_DEVICE_ID_JOYPAD_R },
    };
    uint16_t m = 0;
    char buf[128];
    snprintf(buf, sizeof buf, "%s", s);
    for (char *t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
        unsigned i;
        for (i = 0; i < sizeof b / sizeof b[0]; i++)
            if (!strcmp(t, b[i].n))
                break;
        if (i == sizeof b / sizeof b[0]) {
            fprintf(stderr, "snesbox: unknown button %s\n", t);
            exit(2);
        }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*run_p)(void);
static void (*reset_p)(void);
static uint8_t (*bus_read)(uint32_t);
static void (*bus_write)(uint32_t, uint8_t);
static void (*snapshot)(uint8_t *);

/* trace NAME FROM LEN [FROM LEN]: after every frame run from then on, the bus's bytes FROM..FROM+LEN-1 (two ranges at
 * most) appended to OUT/NAME.trc */
static FILE *trace_f;
static uint32_t trace_at[2], trace_n[2];
static void trace_frame(void)
{
    if (!trace_f)
        return;
    for (int r = 0; r < 2; r++)
        for (uint32_t i = 0; i < trace_n[r]; i++)
            fputc(bus_read(trace_at[r] + i), trace_f);
}
static void game_frame(void)
{
    uint8_t mode = bus_read(0x003030), t = bus_read(0x003032);
    if (mode != 0x05) {
        gframe = -1;
        return;
    }
    if (gframe < 0)
        gframe = 0;
    else
        gframe += (uint8_t)(t - gtick);
    gtick = t;
}

static FILE *open_out(const char *name, const char *ext);
static void dump_bus(const char *name, const char *ext, uint32_t from, uint32_t n);
static void do_shot(const char *name)
{
    FILE *f = open_out(name, "ppm");
    fprintf(f, "P6\n%u %u\n255\n", fw, fh);
    for (unsigned y = 0; y < fh; y++)
        for (unsigned x = 0; x < fw; x++) {
            uint32_t p = frame[y * 512 + x];
            fputc(p >> 16 & 255, f);
            fputc(p >> 8 & 255, f);
            fputc(p & 255, f);
        }
    fclose(f);
}
static uint8_t *snap;
static void do_video(const char *name)
{
    snapshot(snap);
    FILE *f = open_out(name, "vid");
    fwrite(snap + 0x30000, 1, 0x10000 + 544 + 512, f);
    fclose(f);
}

/* watch A1 V1 A2 V2 DELAY PADDR PVAL PN DUMPS EVERY NAME: once the bus holds V1 at A1 and V2 at A2 after a frame
   (the trigger, its frame printed at the end), PVAL is written at PADDR before each of PN frames from DELAY frames on,
   and DUMPS dumps (iram, bwram, video, shot as NAME<frames from the trigger>) are made every EVERY frames from it:
   a scripted event at a point of the game's own state, whatever the timing */
static int w_on, w_hit;
static uint32_t w_a1, w_v1, w_a2, w_v2, w_delay, w_pa, w_pv, w_pn, w_dumps, w_every;
static unsigned long w_at, w_frame;
static char w_name[64];
static void watch_frame(void)
{
    if (!w_on)
        return;
    if (!w_hit) {
        if (bus_read(w_a1) == w_v1 && bus_read(w_a2) == w_v2) {
            w_hit = 1;
            w_at = frames;
        } else
            return;
    }
    unsigned long d = frames - w_at;
    if (d < (unsigned long)w_dumps * w_every && d % w_every == 0) {
        char nm[96];
        snprintf(nm, sizeof nm, "%s%lu", w_name, d);
        dump_bus(nm, "iram", 0x003000, 0x800);
        dump_bus(nm, "bwram", 0x400000, 0x40000);
        do_video(nm);
        do_shot(nm);
    }
    if (d + 1 >= w_delay && d + 1 < (unsigned long)w_delay + w_pn)
        bus_write(w_pa, (uint8_t)w_pv);         /* before the next frame */
    if (d >= (unsigned long)w_dumps * w_every && d + 1 >= (unsigned long)w_delay + w_pn)
        w_on = 0;
}

static void run(unsigned long n)
{
    while (n--) {
        run_p();
        frames++;
        watch_frame();
        game_frame();
        trace_frame();
        if (raw_f)
            raw_frame();
        if (pt_f && !--ct_left) {
            *ct_hook = 0;
            fclose(pt_f);
            pt_f = 0;
        }
        if (ct_f && !--ct_left) {
            *ct_hook = 0;
            fclose(ct_f);
            ct_f = 0;
        }
    }
}

static FILE *open_out(const char *name, const char *ext)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s.%s", outdir, name, ext);
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        exit(1);
    }
    return f;
}

static void dump_bus(const char *name, const char *ext, uint32_t from, uint32_t n)
{
    FILE *f = open_out(name, ext);
    for (uint32_t i = 0; i < n; i++)
        fputc(bus_read(from + i), f);
    fclose(f);
}

static void *sym(void *lib, const char *n)
{
    void *p = dlsym(lib, n);
    if (!p) {
        fprintf(stderr, "snesbox: core has no %s\n", n);
        exit(1);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *core = NULL, *rom = NULL, *script = NULL, *wav = NULL, *raw = NULL;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--rom")) rom = argv[i + 1];
        else if (!strcmp(argv[i], "--script")) script = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) outdir = argv[i + 1];
        else if (!strcmp(argv[i], "--wav")) wav = argv[i + 1];
        else if (!strcmp(argv[i], "--raw")) raw = argv[i + 1];
        else if (!strcmp(argv[i], "--entropy")) entropy = argv[i + 1];
        else if (!strcmp(argv[i], "--opt") && nopts < 32 && strchr(argv[i + 1], '=')) opts[nopts++] = argv[i + 1];
    }
    if (!core || !rom || !script || !outdir) {
        fprintf(stderr, "usage: snesbox --core LIB --rom ROM --script FILE --out DIR\n");
        return 2;
    }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "snesbox: %s\n", dlerror());
        return 1;
    }
    ((void (*)(retro_environment_t))sym(lib, "retro_set_environment"))(env);
    ((void (*)(retro_video_refresh_t))sym(lib, "retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym(lib, "retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym(lib, "retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym(lib, "retro_set_input_poll"))(poll);
    ((void (*)(retro_input_state_t))sym(lib, "retro_set_input_state"))(input);
    ((void (*)(void))sym(lib, "retro_init"))();
    run_p = (void (*)(void))sym(lib, "retro_run");
    reset_p = (void (*)(void))sym(lib, "retro_reset");
    bus_read = (uint8_t (*)(uint32_t))sym(lib, "sfxbox_core_bus_read");
    bus_write = (void (*)(uint32_t, uint8_t))sym(lib, "sfxbox_core_bus_write");
    snapshot = (void (*)(uint8_t *))sym(lib, "sfxbox_core_snapshot");
    FILE *rf = fopen(rom, "rb");
    if (!rf) {
        perror(rom);
        return 1;
    }
    fseek(rf, 0, SEEK_END);
    long n = ftell(rf);
    fseek(rf, 0, SEEK_SET);
    uint8_t *data = malloc((size_t)n);
    if (fread(data, 1, (size_t)n, rf) != (size_t)n) {
        fprintf(stderr, "snesbox: short read %s\n", rom);
        return 1;
    }
    fclose(rf);
    struct retro_game_info gi = { rom, data, (size_t)n, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&gi)) {
        fprintf(stderr, "snesbox: the core did not load %s\n", rom);
        return 1;
    }
    ((void (*)(unsigned, unsigned))sym(lib, "retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    struct retro_system_av_info av;
    ((void (*)(struct retro_system_av_info *))sym(lib, "retro_get_system_av_info"))(&av);
    if (wav) {
        if (!(wav_f = fopen(wav, "wb"))) { perror(wav); return 1; }
        wav_header(wav_f, (unsigned)(av.timing.sample_rate + 0.5), 0);
    }
    if (raw && !(raw_f = fopen(raw, "wb"))) { perror(raw); return 1; }
    FILE *s = fopen(script, "r");
    if (!s) {
        perror(script);
        return 1;
    }
    char line[512];
    static uint8_t snapbuf[0x20000 + 0x10000 + 0x10000 + 544 + 512 + 0x10000];
    snap = snapbuf;
    while (fgets(line, sizeof line, s)) {
        char cmd[32], a1[128];
        unsigned long k = 0;
        char *h = strchr(line, '#');
        if (h) *h = 0;
        int c = sscanf(line, "%31s %127s %lu", cmd, a1, &k);
        if (c <= 0)
            continue;
        if (!strcmp(cmd, "wait") && c >= 2) {
            pad = 0;
            run(strtoul(a1, NULL, 10));
        } else if (!strcmp(cmd, "press") && c == 3) {
            pad = buttons(a1);
            run(k);
            pad = 0;
        } else if (!strcmp(cmd, "shot") && c == 2) {
            do_shot(a1);
        } else if (!strcmp(cmd, "watch")) {
            if (sscanf(line, "%*s %x %x %x %x %u %x %x %u %u %u %63s", &w_a1, &w_v1, &w_a2, &w_v2, &w_delay, &w_pa,
                       &w_pv, &w_pn, &w_dumps, &w_every, w_name) != 11) {
                fprintf(stderr, "snesbox: bad line: %s", line);
                return 2;
            }
            w_on = 1;
            w_hit = 0;
        } else if (!strcmp(cmd, "iram") && c == 2) {
            dump_bus(a1, "iram", 0x003000, 0x800);
        } else if (!strcmp(cmd, "bwram") && c == 2) {
            dump_bus(a1, "bwram", 0x400000, 0x40000);
        } else if (!strcmp(cmd, "video") && c == 2) {
            do_video(a1);
        } else if (!strcmp(cmd, "wram") && c == 2) {
            snapshot(snap);
            FILE *f = open_out(a1, "wram");
            fwrite(snap, 1, 0x20000, f);
            fclose(f);
        } else if (!strcmp(cmd, "padgame")) {
            unsigned long g0, g1;
            char bs[64];
            if (sscanf(line, "%*s %lu %lu %63s", &g0, &g1, bs) != 3 || npadg >= 32) {
                fprintf(stderr, "snesbox: bad line: %s", line);
                return 2;
            }
            padg[npadg].g0 = g0; padg[npadg].g1 = g1; padg[npadg].b = buttons(bs); npadg++;
        } else if (!strcmp(cmd, "trace")) {
            char nm[128];
            unsigned a0 = 0, n0 = 0, a1_ = 0, n1 = 0;
            if (sscanf(line, "%*s %127s %x %x %x %x", nm, &a0, &n0, &a1_, &n1) < 3) {
                fprintf(stderr, "snesbox: bad line: %s", line);
                return 2;
            }
            trace_f = open_out(nm, "trc");
            trace_at[0] = a0; trace_n[0] = n0; trace_at[1] = a1_; trace_n[1] = n1;
        } else if (!strcmp(cmd, "pctrace")) {
            char nm[128];
            unsigned long k2 = 0;
            unsigned p1 = 0, p2 = 0, a0 = 0, n0 = 0, b0 = 0, m0 = 0, c0 = 0, o0 = 0, d0 = 0, q0 = 0, e0 = 0, r0 = 0;
            if (sscanf(line, "%*s %127s %lu %x %x %x %x %x %x %x %x %x %x %x %x", nm, &k2, &p1, &p2, &a0, &n0, &b0, &m0,
                       &c0, &o0, &d0, &q0, &e0, &r0) < 6) {
                fprintf(stderr, "snesbox: bad line: %s", line);
                return 2;
            }
            ct_hook = (int (**)(uint32_t))sym(lib, "sfxbox_cpu_exec");
            ct_clock = (uint32_t (*)(void))sym(lib, "sfxbox_core_clock");
            pt_f = open_out(nm, "pt");
            pt_pc[0] = p1; pt_pc[1] = p2; pt_at[0] = a0; pt_n[0] = n0; pt_at[1] = b0; pt_n[1] = m0;
            pt_at[2] = c0; pt_n[2] = o0; pt_at[3] = d0; pt_n[3] = q0; pt_at[4] = e0; pt_n[4] = r0;
            ct_left = k2;
            *ct_hook = ct_exec;
        } else if (!strcmp(cmd, "cputrace") && c == 3) {
            ct_hook = (int (**)(uint32_t))sym(lib, "sfxbox_cpu_exec");
            ct_clock = (uint32_t (*)(void))sym(lib, "sfxbox_core_clock");
            ct_f = open_out(a1, "ct");
            ct_left = k;
            *ct_hook = ct_exec;
        } else if (!strcmp(cmd, "reset") && c == 1) {
            reset_p();
        } else if (!strcmp(cmd, "poke") && c >= 2) {
            unsigned bank, addr, v, n = 0;
            if (sscanf(line, "%*s %x:%x %x %u", &bank, &addr, &v, &n) < 3) {
                fprintf(stderr, "snesbox: bad line: %s", line);
                return 2;
            }
            if (!n) {
                bus_write(bank << 16 | (addr & 0xFFFF), (uint8_t)v);
            } else {
                while (n--) {
                    bus_write(bank << 16 | (addr & 0xFFFF), (uint8_t)v);
                    run(1);
                }
            }
        } else {
            fprintf(stderr, "snesbox: bad line: %s", line);
            return 2;
        }
    }
    fclose(s);
    if (w_hit)
        printf("snesbox: watch triggered after frame %lu\n", w_at);
    if (trace_f)
        fclose(trace_f);
    if (wav_f) {
        wav_header(wav_f, (unsigned)(av.timing.sample_rate + 0.5), wav_n);
        fclose(wav_f);
    }
    if (raw_f)
        fclose(raw_f);
    printf("snesbox: %lu frames (%.4f a second, sound %.0f Hz)\n", frames, av.timing.fps, av.timing.sample_rate);
    return 0;
}
