/*
 * snesbox: the SNES port run headless on the pinned bsnes core (setup.sh bsnes).
 *
 *   snesbox --core LIB --rom FILE --script FILE --out DIR [--audio]
 *
 * bsnes is run as the console is: the accurate PPU and DSP, the SA-1 at its own speed and
 * in step with the S-CPU, no hotfixes, no overclock, memory starting from zero. Every
 * option the core asks for that bears on emulation is answered here, and every one left at
 * its default is logged. The MSU-1's files are found beside the ROM, by the ROM's name.
 *
 * Script, one command per line ('#' starts a comment), the same form as the original's
 * harness so that one input script can drive both:
 *
 *   wait N              run N frames, pad released
 *   press B+B N         hold the buttons N frames, then release
 *   hold B+B            hold the buttons from here on (wait releases them)
 *   run N               run N frames, the pad as it is
 *   include FILE        run another script here (relative to this one)
 *   shot NAME           the last frame as OUT/NAME.ppm, from the PPU's own 15-bit colours
 *                       (the core's words have red in bits 10-14, green 5-9, blue 0-4, as
 *                       bsnes's light table swaps the CGRAM order, sfc/ppu/ppu.cpp; each
 *                       5-bit channel v becomes v << 3 | v >> 2); the core's frame is
 *                       doubled each way, and is written undoubled when that loses nothing
 *   dump NAME           OUT/NAME.wram   the console's work RAM, 128 KB
 *                       OUT/NAME.bwram  the SA-1's BW-RAM
 *                       OUT/NAME.iram   the SA-1's internal RAM, 2 KB
 *                       OUT/NAME.video  VRAM (32,768 words), OAM (544 bytes), CGRAM (256 words)
 *                       OUT/NAME.frame  the frame number, 8 bytes
 *   film NAME N         run N frames; after each, its picture appended to OUT/NAME.film (256 x 224
 *                       pixels of 3 bytes, red, green, blue, made as `shot` makes them; a frame that
 *                       is not a doubled 256 x 224 one stops the run) and the core's master clock
 *                       then (8 bytes) appended to OUT/NAME.clocks
 *   state NAME N        as film, and after each frame the SA-1's internal RAM (2 KB) and BW-RAM's first
 *                       8 KB (what the SA-1 sees at $6000-$7FFF with BMAP 0) appended to OUT/NAME.state
 *   tape FILE           from here on, each frame run takes the next line of FILE as the pad (buttons joined
 *                       by +, or - for none; relative to this script), until the tape's lines run out
 *   savestate FILE      the whole machine's state to FILE (relative to this script): "SNESBOX1",
 *                       the frame count (8 bytes), then the core's own serialized state
 *   loadstate FILE      the machine as FILE saved it; the frame count restored, the pad released,
 *                       any tape dropped
 *   sa1trace on         from here, every SA-1 instruction recorded: its program counter (bit 31 WAI, bit 30
 *                       asleep, bit 29 an interrupt taken) and the SA-1 clocks counted before it (u32 each)
 *   sa1trace NAME       the records so far to OUT/NAME.sa1, and the trace stopped
 *   marks NAME          OUT/NAME.marks: every mark the cartridge has made so far, one a line,
 *                       "clock value V H": the S-CPU's master clock at the mark (64-bit,
 *                       counted from power on, monotonic), the byte written, and the S-CPU's
 *                       vertical and horizontal counters there (H in master clocks, 0-1363)
 *
 *   exchange IN OUT N   for each record of IN, in turn: write its blocks into the cartridge's memory,
 *                       run frames until its flag byte reads 0 (at most N frames; more stops the run),
 *                       then append to OUT the frames it took (u32) and the bytes of its read-backs.
 *                       IN is "RONDOXCH", then records: u16 n and n blocks (u8 memory: 0 work RAM, 1
 *                       BW-RAM, 2 internal RAM; u32 offset; u16 length; the bytes); u8 the flag's memory,
 *                       u32 its offset; u8 n and n read-backs (u8 memory, u32 offset, u16 length). The
 *                       writes are made between frames, where nothing the console runs is part way
 *                       through an access; the cartridge clears the flag when it has done the record's
 *                       work (tools/snes/logic/prove.py and snes/test/proof.s).
 *
 * A mark is a write by the S-CPU to $21FF, a port nothing answers on this system (the
 * expansion port's, with no device): the core's patch 0002 records it without changing what
 * the write does. The clock is the core's count of the S-CPU's master clocks, read after
 * every frame so that its 32-bit counter's wraps are all seen (tools/toolchains/patches/bsnes).
 *
 * A frame ends where bsnes ends it: at the first clock of the vblank line, before that
 * vblank's NMI is taken (sfc/cpu/timing.cpp). So after N frames a dump shows the work of
 * N - 1 NMIs, and the picture is the one that vblank closes.
 *
 * Buttons: UP DOWN LEFT RIGHT A B X Y L R SELECT START.
 * --audio writes every sample the core makes to OUT/audio.raw (48 kHz, 16-bit, stereo).
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *out_dir;

static const char *answer(const char *key)
{
    static const struct { const char *k, *v; } a[] = {
        { "bsnes_ppu_fast", "OFF" },
        { "bsnes_dsp_fast", "OFF" },
        { "bsnes_coprocessor_delayed_sync", "OFF" },
        { "bsnes_coprocessor_prefer_hle", "OFF" },
        { "bsnes_hotfixes", "OFF" },
        { "bsnes_entropy", "None" },
        { "bsnes_cpu_overclock", "100" },
        { "bsnes_cpu_fastmath", "OFF" },
        { "bsnes_sa1_overclock", "100" },
        { "bsnes_cpu_sa1_overclock", "100" },
        { "bsnes_sfx_overclock", "100" },
        { "bsnes_cpu_sfx_overclock", "100" },
        { "bsnes_ppu_no_sprite_limit", "OFF" },
        { "bsnes_ppu_no_vram_blocking", "OFF" },
        { "bsnes_ppu_deinterlace", "OFF" },
        { "bsnes_ppu_show_overscan", "OFF" },
        { "bsnes_blur_emulation", "OFF" },
        { "bsnes_dsp_cubic", "OFF" },
        { "bsnes_dsp_echo_shadow", "OFF" },
        { "bsnes_run_ahead_frames", "OFF" },
        { "bsnes_video_filter", "None" },
        { "bsnes_mode7_scale", "1x" },
        { "bsnes_mode7_perspective", "OFF" },
        { "bsnes_mode7_supersample", "OFF" },
        { "bsnes_mode7_mosaic", "OFF" },
    };
    for (size_t i = 0; i < sizeof a / sizeof a[0]; i++)
        if (!strcmp(key, a[i].k))
            return a[i].v;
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

static char defaulted[64][64];
static int ndefaulted;

static bool environment(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = out_dir;
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *(enum retro_pixel_format *)data == RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        struct retro_variable *v = data;
        v->value = answer(v->key);
        if (!v->value) {
            int seen = 0;
            for (int i = 0; i < ndefaulted; i++)
                seen |= !strcmp(defaulted[i], v->key);
            if (!seen && ndefaulted < 64)
                snprintf(defaulted[ndefaulted++], 64, "%s", v->key);
        }
        return v->value != NULL;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_SUBSYSTEM_INFO:
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
        return true;
    default:
        return false;
    }
}

static unsigned long frames;
static unsigned pad;
static FILE *faudio;

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    (void)data; (void)w; (void)h; (void)pitch;      /* the picture is read from the PPU's own frame */
}
static void audio(int16_t l, int16_t r)
{
    if (faudio) { int16_t s[2] = { l, r }; fwrite(s, 2, 2, faudio); }
}
static size_t audio_batch(const int16_t *d, size_t n)
{
    if (faudio) fwrite(d, 4, n, faudio);
    return n;
}
static void input_poll(void) {}
static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    if (port != 0 || device != RETRO_DEVICE_JOYPAD)
        return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return (int16_t)pad;
    return (pad >> id) & 1;
}

static unsigned buttons(const char *s)
{
    static const struct { const char *n; unsigned id; } b[] = {
        { "UP", RETRO_DEVICE_ID_JOYPAD_UP }, { "DOWN", RETRO_DEVICE_ID_JOYPAD_DOWN },
        { "LEFT", RETRO_DEVICE_ID_JOYPAD_LEFT }, { "RIGHT", RETRO_DEVICE_ID_JOYPAD_RIGHT },
        { "A", RETRO_DEVICE_ID_JOYPAD_A }, { "B", RETRO_DEVICE_ID_JOYPAD_B },
        { "X", RETRO_DEVICE_ID_JOYPAD_X }, { "Y", RETRO_DEVICE_ID_JOYPAD_Y },
        { "L", RETRO_DEVICE_ID_JOYPAD_L }, { "R", RETRO_DEVICE_ID_JOYPAD_R },
        { "SELECT", RETRO_DEVICE_ID_JOYPAD_SELECT }, { "START", RETRO_DEVICE_ID_JOYPAD_START },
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
            fprintf(stderr, "snesbox: unknown button %s\n", t);
            exit(2);
        }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*core_run)(void);
static uint8_t *(*core_memory)(unsigned, unsigned *);
static unsigned (*core_video)(uint8_t *);
static const uint16_t *(*core_frame)(unsigned *, unsigned *, unsigned *);
static uint64_t (*core_clock)(void);
static unsigned (*core_marks)(unsigned *);
static void (*core_mark)(unsigned, uint64_t *, unsigned *, unsigned *, unsigned *);
static size_t (*core_state_size)(void);
static bool (*core_state_save)(void *, size_t);
static bool (*core_state_load)(const void *, size_t);
static void (*core_sa1_trace)(unsigned);
static unsigned (*core_sa1_records)(const uint32_t **);

static unsigned *tape;              /* `tape FILE`: a pad a frame, taken by each frame run while it lasts */
static unsigned long tape_n, tape_at;

static void run(unsigned long n)
{
    while (n--) {
        if (tape_at < tape_n)
            pad = tape[tape_at++];
        core_run();
        core_clock();               /* keeps the core's widened clock in step with its 32-bit count */
        frames++;
    }
}

static FILE *open_out(const char *name, const char *ext)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s.%s", out_dir, name, ext);
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "snesbox: cannot write %s\n", path);
        exit(1);
    }
    return f;
}

static void shot(const char *name)
{
    unsigned pitch, w, h, step = 1;
    const uint16_t *px = core_frame(&pitch, &w, &h);
    FILE *f = open_out(name, "ppm");
    if (!px) {
        fprintf(stderr, "snesbox: shot %s: no frame yet\n", name);
        exit(2);
    }
#define PX(x, y) (((const uint16_t *)((const uint8_t *)px + (size_t)(y) * pitch))[x])
    /* The accurate PPU always makes a doubled frame (512 wide, two rows a line). When every
     * pixel is the same as its three doubles, the picture is written at its own size. */
    if (!(w & 1) && !(h & 1)) {
        step = 2;
        for (unsigned y = 0; y < h && step == 2; y += 2)
            for (unsigned x = 0; x < w; x += 2)
                if (PX(x + 1, y) != PX(x, y) || PX(x, y + 1) != PX(x, y) || PX(x + 1, y + 1) != PX(x, y)) {
                    step = 1;
                    break;
                }
    }
    fprintf(f, "P6\n%u %u\n255\n", w / step, h / step);
    for (unsigned y = 0; y < h; y += step)
        for (unsigned x = 0; x < w; x += step) {
            unsigned c = PX(x, y), r = (c >> 10) & 31, g = (c >> 5) & 31, b = c & 31;
            uint8_t rgb[3] = { (uint8_t)(r << 3 | r >> 2), (uint8_t)(g << 3 | g >> 2), (uint8_t)(b << 3 | b >> 2) };
            fwrite(rgb, 1, 3, f);
        }
#undef PX
    fclose(f);
}

/* `film NAME N`: N frames, each frame's picture and the clock at its end; `state NAME N` besides appends,
 * after each frame, the SA-1's internal RAM (2 KB) and BW-RAM's first 8 KB to OUT/NAME.state. */
static void film(const char *name, unsigned long n, int state)
{
    FILE *f = open_out(name, "film"), *fc = open_out(name, "clocks"), *fs = state ? open_out(name, "state") : NULL;
    static uint8_t row[256 * 3];
    while (n--) {
        unsigned pitch, w, h;
        run(1);
        uint64_t clock = core_clock();
        const uint16_t *px = core_frame(&pitch, &w, &h);
        if (!px || w != 512 || h != 448) {
            fprintf(stderr, "snesbox: film %s: frame %lu is %u x %u, not a doubled 256 x 224\n", name, frames, px ? w : 0, px ? h : 0);
            exit(2);
        }
        for (unsigned y = 0; y < 448; y += 2) {
            const uint16_t *r0 = (const uint16_t *)((const uint8_t *)px + (size_t)y * pitch);
            const uint16_t *r1 = (const uint16_t *)((const uint8_t *)px + (size_t)(y + 1) * pitch);
            for (unsigned x = 0; x < 512; x += 2) {
                unsigned c = r0[x];
                if (r0[x + 1] != c || r1[x] != c || r1[x + 1] != c) {
                    fprintf(stderr, "snesbox: film %s: frame %lu is not doubled at (%u, %u)\n", name, frames, x / 2, y / 2);
                    exit(2);
                }
                unsigned r = (c >> 10) & 31, g = (c >> 5) & 31, b = c & 31;
                row[3 * (x / 2)] = (uint8_t)(r << 3 | r >> 2);
                row[3 * (x / 2) + 1] = (uint8_t)(g << 3 | g >> 2);
                row[3 * (x / 2) + 2] = (uint8_t)(b << 3 | b >> 2);
            }
            fwrite(row, 1, sizeof row, f);
        }
        fwrite(&clock, 8, 1, fc);
        if (fs) {
            unsigned isize = 0, bsize = 0;
            uint8_t *iram = core_memory(2, &isize), *bw = core_memory(1, &bsize);
            if (!iram || isize < 2048 || !bw || bsize < 8192) {
                fprintf(stderr, "snesbox: state %s: the cartridge has no internal RAM or BW-RAM\n", name);
                exit(2);
            }
            fwrite(iram, 1, 2048, fs);
            fwrite(bw, 1, 8192, fs);
        }
    }
    fclose(f);
    fclose(fc);
    if (fs)
        fclose(fs);
}


/* stagecmp additions (a copy of tools/snes/snesbox/snesbox.c with two commands; not part of the shared tool):
 *   snap NAME N   N frames; after each, OUT/NAME.snap gets the SA-1's internal RAM (2 KB), BW-RAM's first 8 KB and
 *                 BW-RAM $41:0000-$41:00FF (the engine's kernel block: EngSa1Frames at +6), 10,496 bytes; no picture.
 *   poke M O HEX  write the bytes (hex digits) at offset O of memory M (0 work RAM, 1 BW-RAM, 2 internal RAM), between frames.
 */
static uint8_t *exchange_mem(unsigned which, uint32_t off, uint32_t len);
static void snap(const char *name, unsigned long n)
{
    FILE *fs = open_out(name, "snap");
    while (n--) {
        run(1);
        unsigned isize = 0, bsize = 0;
        uint8_t *iram = core_memory(2, &isize), *bw = core_memory(1, &bsize);
        if (!iram || isize < 2048 || !bw || bsize < 0x10100) {
            fprintf(stderr, "snesbox: snap %s: memory missing\n", name);
            exit(2);
        }
        fwrite(iram, 1, 2048, fs);
        fwrite(bw, 1, 8192, fs);
        fwrite(bw + 0x10000, 1, 256, fs);
    }
    fclose(fs);
}
static void snap0(const char *name)
{
    FILE *fs = open_out(name, "snap");
    unsigned isize = 0, bsize = 0;
    uint8_t *iram = core_memory(2, &isize), *bw = core_memory(1, &bsize);
    if (!iram || !bw) { fprintf(stderr, "snesbox: snap0: memory missing\n"); exit(2); }
    fwrite(iram, 1, 2048, fs); fwrite(bw, 1, 8192, fs); fwrite(bw + 0x10000, 1, 256, fs);
    fclose(fs);
}
static int poke_cmd(const char *line)
{
    unsigned m; unsigned long off; char hex[2048];
    if (sscanf(line, "%*s %u %lx %2047s", &m, &off, hex) != 3) return 1;
    size_t L = strlen(hex) / 2;
    uint8_t *p = exchange_mem(m, (uint32_t)off, (uint32_t)L);
    for (size_t i = 0; i < L; i++) { unsigned v; sscanf(hex + 2 * i, "%2x", &v); p[i] = (uint8_t)v; }
    return 0;
}
static void dump(const char *name)
{
    static const char *ext[3] = { "wram", "bwram", "iram" };
    static uint8_t vid[65536 + 544 + 512];
    for (unsigned i = 0; i < 3; i++) {
        unsigned size = 0;
        uint8_t *p = core_memory(i, &size);
        FILE *f = open_out(name, ext[i]);
        if (p && size)
            fwrite(p, 1, size, f);
        fclose(f);
    }
    unsigned n = core_video(vid);
    FILE *f = open_out(name, "video");
    fwrite(vid, 1, n, f);
    fclose(f);
    uint64_t fr = frames;
    f = open_out(name, "frame");
    fwrite(&fr, 8, 1, f);
    fclose(f);
}

static void marks(const char *name)
{
    unsigned dropped = 0, n = core_marks(&dropped);
    FILE *f = open_out(name, "marks");
    for (unsigned i = 0; i < n; i++) {
        uint64_t clock;
        unsigned value, v, h;
        core_mark(i, &clock, &value, &v, &h);
        fprintf(f, "%llu %u %u %u\n", (unsigned long long)clock, value, v, h);
    }
    fclose(f);
    if (dropped) {
        fprintf(stderr, "snesbox: marks %s: the core's buffer filled; %u marks were not kept\n", name, dropped);
        exit(1);
    }
}

/* `exchange IN OUT N`: see the head of this file. */
static uint8_t *exchange_mem(unsigned which, uint32_t off, uint32_t len)
{
    unsigned size = 0;
    uint8_t *p = which <= 2 ? core_memory(which, &size) : NULL;
    if (!p || off + len > size) {
        fprintf(stderr, "snesbox: exchange: memory %u has no bytes %u-%u\n", which, off, off + len);
        exit(2);
    }
    return p + off;
}
static void exchange(const char *in, const char *out, unsigned long limit)
{
    FILE *fi = fopen(in, "rb"), *fo = fopen(out, "wb");
    char magic[8];
    static uint8_t buf[1 << 20];
    if (!fi || !fo || fread(magic, 1, 8, fi) != 8 || memcmp(magic, "RONDOXCH", 8)) {
        fprintf(stderr, "snesbox: exchange: cannot use %s or %s\n", in, out);
        exit(2);
    }
    uint16_t nb;
    while (fread(&nb, 2, 1, fi) == 1) {
        for (unsigned i = 0; i < nb; i++) {
            uint8_t which; uint32_t off; uint16_t len;
            if (fread(&which, 1, 1, fi) != 1 || fread(&off, 4, 1, fi) != 1 || fread(&len, 2, 1, fi) != 1
                || fread(buf, 1, len, fi) != len) { fprintf(stderr, "snesbox: exchange: %s is short\n", in); exit(2); }
            memcpy(exchange_mem(which, off, len), buf, len);
        }
        uint8_t fm, nr; uint32_t fo_off;
        if (fread(&fm, 1, 1, fi) != 1 || fread(&fo_off, 4, 1, fi) != 1 || fread(&nr, 1, 1, fi) != 1) {
            fprintf(stderr, "snesbox: exchange: %s is short\n", in); exit(2);
        }
        uint32_t took = 0;
        while (*exchange_mem(fm, fo_off, 1)) {
            if (took == limit) { fprintf(stderr, "snesbox: exchange: a record took more than %lu frames\n", limit); exit(2); }
            run(1);
            took++;
        }
        fwrite(&took, 4, 1, fo);
        for (unsigned i = 0; i < nr; i++) {
            uint8_t which; uint32_t off; uint16_t len;
            if (fread(&which, 1, 1, fi) != 1 || fread(&off, 4, 1, fi) != 1 || fread(&len, 2, 1, fi) != 1) {
                fprintf(stderr, "snesbox: exchange: %s is short\n", in); exit(2);
            }
            fwrite(exchange_mem(which, off, len), 1, len, fo);
        }
    }
    fclose(fi);
    fclose(fo);
}

/* `savestate FILE` / `loadstate FILE`: "SNESBOX1", the frame count (8 bytes), the core's own state.
 * Each returns 0, or prints why it could not and returns 1. */
static int savestate(const char *path)
{
    size_t n = core_state_size();
    uint8_t *data = malloc(n);
    uint64_t fr = frames;
    if (!data || !core_state_save(data, n)) {
        fprintf(stderr, "snesbox: savestate %s: the core gave no state\n", path);
        free(data);
        return 1;
    }
    FILE *f = fopen(path, "wb");
    int bad = !f || fwrite("SNESBOX1", 1, 8, f) != 8 || fwrite(&fr, 8, 1, f) != 1 || fwrite(data, 1, n, f) != n;
    if (f && fclose(f))
        bad = 1;
    free(data);
    if (bad)
        fprintf(stderr, "snesbox: savestate: cannot write %s\n", path);
    return bad;
}
static int loadstate(const char *path)
{
    FILE *f = fopen(path, "rb");
    char magic[8];
    uint64_t fr;
    long end;
    if (!f || fread(magic, 1, 8, f) != 8 || memcmp(magic, "SNESBOX1", 8) || fread(&fr, 8, 1, f) != 1
        || fseek(f, 0, SEEK_END) || (end = ftell(f)) < 16 || fseek(f, 16, SEEK_SET)) {
        fprintf(stderr, "snesbox: loadstate: %s is not a snesbox state\n", path);
        if (f)
            fclose(f);
        return 1;
    }
    size_t n = (size_t)end - 16;
    uint8_t *data = malloc(n ? n : 1);
    int bad = !data || fread(data, 1, n, f) != n || !core_state_load(data, n);
    fclose(f);
    free(data);
    if (bad) {
        fprintf(stderr, "snesbox: loadstate: the core refused %s\n", path);
        return 1;
    }
    frames = (unsigned long)fr;
    pad = 0;
    free(tape);
    tape = NULL;
    tape_n = tape_at = 0;
    return 0;
}

static int run_script(const char *script, int depth)
{
    FILE *s = fopen(script, "r");
    char line[512], cmd[32], a1[128];
    int ln = 0;

    if (!s) {
        fprintf(stderr, "snesbox: cannot open %s\n", script);
        return 2;
    }
    while (fgets(line, sizeof line, s)) {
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
        } else if (!strcmp(cmd, "hold") && k == 2) {
            pad = buttons(a1);
        } else if (!strcmp(cmd, "run") && k == 2) {
            run(strtoul(a1, NULL, 10));
        } else if (!strcmp(cmd, "press") && k == 3) {
            pad = buttons(a1);
            run(n);
            pad = 0;
        } else if (!strcmp(cmd, "include") && k == 2) {
            char path[4096];
            const char *slash = strrchr(script, '/');
            if (a1[0] == '/' || !slash)
                snprintf(path, sizeof path, "%s", a1);
            else
                snprintf(path, sizeof path, "%.*s/%s", (int)(slash - script), script, a1);
            if (depth > 8 || run_script(path, depth + 1)) {
                fclose(s);
                return 2;
            }
        } else if (!strcmp(cmd, "shot") && k == 2) {
            shot(a1);
        } else if (!strcmp(cmd, "dump") && k == 2) {
            dump(a1);
        } else if (!strcmp(cmd, "film") && k == 3) {
            film(a1, n, 0);
        } else if (!strcmp(cmd, "state") && k == 3) {
            film(a1, n, 1);
        } else if (!strcmp(cmd, "snap0") && k == 2) {
            snap0(a1);
        } else if (!strcmp(cmd, "snap") && k == 3) {
            snap(a1, n);
        } else if (!strcmp(cmd, "poke") && k >= 3) {
            if (poke_cmd(line)) { fprintf(stderr, "snesbox: %s:%d: poke M OFF HEX\n", script, ln); fclose(s); return 2; }
        } else if (!strcmp(cmd, "marks") && k == 2) {
            marks(a1);
        } else if (!strcmp(cmd, "tape") && k == 2) {
            char path[4096], tl[512];
            const char *slash = strrchr(script, '/');
            if (a1[0] == '/' || !slash)
                snprintf(path, sizeof path, "%s", a1);
            else
                snprintf(path, sizeof path, "%.*s/%s", (int)(slash - script), script, a1);
            FILE *t = fopen(path, "r");
            if (!t) {
                fprintf(stderr, "snesbox: %s:%d: cannot open the tape %s\n", script, ln, path);
                fclose(s);
                return 2;
            }
            free(tape);
            tape = NULL;
            tape_n = tape_at = 0;
            unsigned long cap = 0;
            while (fgets(tl, sizeof tl, t)) {
                char b[128];
                if (sscanf(tl, "%127s", b) != 1)
                    continue;
                if (tape_n == cap) {
                    cap = cap ? 2 * cap : 1024;
                    tape = realloc(tape, cap * sizeof *tape);
                }
                tape[tape_n++] = strcmp(b, "-") ? buttons(b) : 0;
            }
            fclose(t);
        } else if (!strcmp(cmd, "sa1trace") && k == 2) {
            if (!strcmp(a1, "on")) {
                core_sa1_trace(1u << 24);       /* 16M records, 128 MB: several frames of every SA-1 instruction */
            } else {
                const uint32_t *rec;
                unsigned n = core_sa1_records(&rec);
                FILE *f = open_out(a1, "sa1");
                fwrite(rec, 8, n, f);
                fclose(f);
                core_sa1_trace(0);
                if (n == 1u << 24)
                    fprintf(stderr, "snesbox: sa1trace %s: the trace filled; the frames after it were not recorded\n", a1);
            }
        } else if ((!strcmp(cmd, "savestate") || !strcmp(cmd, "loadstate")) && k == 2) {
            char path[4096];
            const char *slash = strrchr(script, '/');
            if (a1[0] == '/' || !slash)
                snprintf(path, sizeof path, "%s", a1);
            else
                snprintf(path, sizeof path, "%.*s/%s", (int)(slash - script), script, a1);
            if (cmd[0] == 's' ? savestate(path) : loadstate(path)) {
                fprintf(stderr, "snesbox: %s:%d: %s failed\n", script, ln, cmd);
                fclose(s);
                return 2;
            }
        } else if (!strcmp(cmd, "exchange") && k >= 2) {
            char a2[4096];
            unsigned long lim;
            if (sscanf(line, "%*s %*s %4095s %lu", a2, &lim) != 2) {
                fprintf(stderr, "snesbox: %s:%d: exchange IN OUT N\n", script, ln);
                fclose(s);
                return 2;
            }
            exchange(a1, a2, lim);
        } else {
            fprintf(stderr, "snesbox: %s:%d: unknown command %s\n", script, ln, cmd);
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
        fprintf(stderr, "snesbox: core has no %s\n", name);
        exit(1);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *core = NULL, *rom = NULL, *script = NULL;
    int want_audio = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--audio")) want_audio = 1;
        else if (i + 1 >= argc) { fprintf(stderr, "snesbox: %s needs a value\n", argv[i]); return 2; }
        else if (!strcmp(argv[i], "--core")) core = argv[++i];
        else if (!strcmp(argv[i], "--rom")) rom = argv[++i];
        else if (!strcmp(argv[i], "--script")) script = argv[++i];
        else if (!strcmp(argv[i], "--out")) out_dir = argv[++i];
        else { fprintf(stderr, "snesbox: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!core || !rom || !script || !out_dir) {
        fprintf(stderr, "usage: snesbox --core LIB --rom FILE --script FILE --out DIR [--audio]\n");
        return 2;
    }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "snesbox: %s\n", dlerror());
        return 1;
    }
    if (want_audio) {
        char path[4096];
        snprintf(path, sizeof path, "%s/audio.raw", out_dir);
        if (!(faudio = fopen(path, "wb"))) {
            fprintf(stderr, "snesbox: cannot write %s\n", path);
            return 1;
        }
    }
    ((void (*)(retro_environment_t))sym(lib, "retro_set_environment"))(environment);
    ((void (*)(retro_video_refresh_t))sym(lib, "retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym(lib, "retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym(lib, "retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym(lib, "retro_set_input_poll"))(input_poll);
    ((void (*)(retro_input_state_t))sym(lib, "retro_set_input_state"))(input_state);
    core_run = (void (*)(void))sym(lib, "retro_run");
    core_memory = (uint8_t *(*)(unsigned, unsigned *))sym(lib, "rondo_snes_memory");
    core_video = (unsigned (*)(uint8_t *))sym(lib, "rondo_snes_video");
    core_frame = (const uint16_t *(*)(unsigned *, unsigned *, unsigned *))sym(lib, "rondo_snes_frame");
    core_clock = (uint64_t (*)(void))sym(lib, "rondo_snes_clock");
    core_marks = (unsigned (*)(unsigned *))sym(lib, "rondo_snes_marks");
    core_mark = (void (*)(unsigned, uint64_t *, unsigned *, unsigned *, unsigned *))sym(lib, "rondo_snes_mark");
    core_state_size = (size_t (*)(void))sym(lib, "retro_serialize_size");
    core_state_save = (bool (*)(void *, size_t))sym(lib, "retro_serialize");
    core_state_load = (bool (*)(const void *, size_t))sym(lib, "retro_unserialize");
    core_sa1_trace = (void (*)(unsigned))sym(lib, "rondo_snes_sa1_trace");
    core_sa1_records = (unsigned (*)(const uint32_t **))sym(lib, "rondo_snes_sa1_records");
    ((void (*)(void))sym(lib, "retro_init"))();

    struct retro_game_info game = { rom, NULL, 0, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&game)) {
        fprintf(stderr, "snesbox: the core refused %s\n", rom);
        return 1;
    }
    for (int i = 0; i < ndefaulted; i++)
        fprintf(stderr, "snesbox: option %s left at the core's default\n", defaulted[i]);

    if (run_script(script, 0))
        return 2;
    printf("snesbox: %lu frames\n", frames);
    if (faudio)
        fclose(faudio);
    ((void (*)(void))sym(lib, "retro_unload_game"))();
    ((void (*)(void))sym(lib, "retro_deinit"))();
    return 0;
}
