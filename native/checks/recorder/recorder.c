/*
 * recorder.c: records the original Rondo of Blood (the user's disc and System Card 3.0 (J) image) on Beetle PCE through
 * libretro, headless, from input alone, for the field-by-field comparison with the native game (docs/rondo/native/PLAN.md
 * decision 3 and section 6). It is a check: outside the engine and outside the game, never linked into either.
 * Start: nativepce/tests/oracle/oracle.c (the HuCard harness). The format is in README.md; what the core gives and what
 * it does not is in CORE.md.
 *
 *   recorder --core SO --cue DISC.cue --card CARD.pce --frames N --out DIR
 *            [--input FILE] [--shots F,F,...|all|every:N] [--sound FILE] [--psg-hz H[,H...]]
 *            [--no-hook] [--no-video-writes] [--list]
 *
 * Per frame (one retro_run) it records: the work RAM ($F8, 8 KB, from libretro's system RAM and checked against the
 * core's savestate); from the core's savestate (libretro's retro_serialize, parsed here by the layout in
 * mednafen/state.cpp) the CD unit's RAM ($80-$87), the Super System Card's RAM ($68-$7F), the ADPCM RAM, the video
 * memory, the sprite attribute table, the colour table, and every scalar of the CPU, the video controller, the colour
 * encoder, the PSG and the CD unit's ADPCM part; the picture's hash (and the picture itself for the frames asked
 * for). With the hook patch (core-hook.patch) it also records every PSG write, every video controller and colour encoder
 * write and every System Card entry, each with its time.
 *
 * No core code is in this program: it loads the core the user names and reads what libretro hands over.
 */
#define _GNU_SOURCE
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <limits.h>

/* the parts of the libretro interface used here */
struct retro_game_info { const char *path; const void *data; size_t size; const char *meta; };
struct retro_variable { const char *key; const char *value; };
typedef void (*retro_log_printf_t)(int level, const char *fmt, ...);
struct retro_log_callback { retro_log_printf_t log; };
enum { ENV_GET_CAN_DUPE = 3, ENV_GET_SYSTEM_DIRECTORY = 9, ENV_SET_PIXEL_FORMAT = 10, ENV_GET_VARIABLE = 15,
       ENV_GET_VARIABLE_UPDATE = 17, ENV_GET_LOG_INTERFACE = 27, ENV_GET_SAVE_DIRECTORY = 31 };
enum { PIX_0RGB1555 = 0, PIX_XRGB8888 = 1, PIX_RGB565 = 2 };
enum { MEMORY_SYSTEM_RAM = 2 };
enum { ID_B = 0, ID_SELECT = 2, ID_START = 3, ID_UP = 4, ID_DOWN = 5, ID_LEFT = 6, ID_RIGHT = 7, ID_A = 8 };

static void (*p_init)(void);
static void (*p_set_environment)(bool (*)(unsigned, void *));
static void (*p_set_video_refresh)(void (*)(const void *, unsigned, unsigned, size_t));
static void (*p_set_audio_sample)(void (*)(int16_t, int16_t));
static void (*p_set_audio_sample_batch)(size_t (*)(const int16_t *, size_t));
static void (*p_set_input_poll)(void (*)(void));
static void (*p_set_input_state)(int16_t (*)(unsigned, unsigned, unsigned, unsigned));
static bool (*p_load_game)(const struct retro_game_info *);
static void (*p_run)(void);
static void *(*p_get_memory_data)(unsigned);
static size_t (*p_get_memory_size)(unsigned);
static size_t (*p_serialize_size)(void);
static bool (*p_serialize)(void *, size_t);
static void (*p_deinit)(void);
/* the hook (core-hook.patch); absent in an unpatched core */
static void (*p_rec_enable)(unsigned);
static size_t (*p_rec_drain)(uint8_t *, size_t);
static unsigned (*p_rec_dropped)(void);

#define MAXW 2048
#define MAXH 264
#define WRAM_SIZE 8192
#define MASTER_NUM 236250000ULL    /* the master clock is 236250000 / 11 Hz = 21,477,272.7 Hz */
#define MASTER_DEN 11ULL

static unsigned pixfmt = PIX_0RGB1555;
static char sysdir[4096];
static FILE *sound_f;
static uint32_t frame[MAXW * MAXH];
static unsigned fw, fh, frames_seen;
static uint8_t pad_now[5];

static void die(const char *m, const char *a)
{
    fprintf(stderr, "recorder: %s%s\n", m, a ? a : "");
    exit(1);
}

static void core_log(int level, const char *fmt, ...)
{
    va_list ap;
    if (level == 0)             /* debug */
        return;
    fputs("core: ", stderr);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static bool env(unsigned cmd, void *data)
{
    switch (cmd) {
    case ENV_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case ENV_GET_SYSTEM_DIRECTORY:
    case ENV_GET_SAVE_DIRECTORY:
        *(const char **)data = sysdir;
        return true;
    case ENV_SET_PIXEL_FORMAT:
        pixfmt = *(const unsigned *)data;
        return true;
    case ENV_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case ENV_GET_VARIABLE_UPDATE:
        *(bool *)data = false;
        return true;
    case ENV_GET_VARIABLE: {
        struct retro_variable *v = (struct retro_variable *)data;
        /* The oracle's fixed options, with the three a CD game needs: the System Card 3 file, no Arcade Card (the
           game was made for the Super CD-ROM2 and its 192 KB), no disc image cache. */
        static const char *fixed[][2] = {
            { "pce_cdbios", "System Card 3" },
            { "pce_arcadecard", "disabled" },
            { "pce_cdimagecache", "disabled" },
            { "pce_palette", "RGB" },
            { "pce_aspect_ratio", "uncorrected" },
            { "pce_scaling", "auto" },
            { "pce_hires_blend", "disabled" },
            { "pce_h_overscan", "enabled" },
            { "pce_initial_scanline", "0" },
            { "pce_last_scanline", "242" },
            { "pce_psgrevision", "auto" },
            { "pce_resamp_quality", "3" },
            { "pce_nospritelimit", "disabled" },
            { "pce_ocmultiplier", "1" },
            { "pce_multitap", "disabled" },
            { "pce_disable_softreset", "enabled" },
            { "pce_up_down_allowed", "disabled" },
            { "pce_default_joypad_type_p1", "2 Buttons" },
            { "pce_show_advanced_input_settings", "disabled" },
            { "pce_adpcmextraprec", "10-bit" },
        };
        unsigned i;
        for (i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
            if (!strcmp(v->key, fixed[i][0])) {
                v->value = fixed[i][1];
                return true;
            }
        return false;
    }
    }
    return false;
}

static uint64_t pic_hash;

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    unsigned x, y;
    uint64_t hsh = 1469598103934665603ULL;      /* FNV-1a, 64 bits, over width, height and each pixel's 24 bits */
    frames_seen++;
    if (!data)
        return;
    if (w > MAXW || h > MAXH)
        die("the core gave a picture larger than expected", NULL);
    if (pixfmt != PIX_XRGB8888)
        die("the core chose a 16-bit picture: build it with NEED_BPP=32", NULL);
    fw = w;
    fh = h;
    hsh = (hsh ^ w) * 1099511628211ULL;
    hsh = (hsh ^ h) * 1099511628211ULL;
    for (y = 0; y < h; y++) {
        const uint32_t *row = (const uint32_t *)(const void *)((const uint8_t *)data + y * pitch);
        for (x = 0; x < w; x++) {
            uint32_t c = row[x] & 0xFFFFFF;
            frame[y * MAXW + x] = c;
            hsh = (hsh ^ (c & 0xFF)) * 1099511628211ULL;
            hsh = (hsh ^ ((c >> 8) & 0xFF)) * 1099511628211ULL;
            hsh = (hsh ^ (c >> 16)) * 1099511628211ULL;
        }
    }
    pic_hash = hsh;
}

static void sample(int16_t l, int16_t r)
{
    if (sound_f) {
        int16_t b[2] = { l, r };
        fwrite(b, 2, 2, sound_f);
    }
}

static size_t samples(const int16_t *d, size_t n)
{
    if (sound_f)
        fwrite(d, 4, n, sound_f);
    return n;
}

static void poll(void) {}

/* The pad byte (README.md): bit 0 button I, 1 II, 2 Select, 3 Run, 4 up, 5 right, 6 down, 7 left: the core's own order
   (mednafen/pce/input.cpp, libretro.cpp update_input's map). */
static int16_t input(unsigned port, unsigned dev, unsigned idx, unsigned id)
{
    uint8_t p;
    (void)idx;
    if (dev != 1 /* joypad */ || port >= 5)
        return 0;
    p = pad_now[port];
    switch (id) {
    case ID_A:      return (p >> 0) & 1;
    case ID_B:      return (p >> 1) & 1;
    case ID_SELECT: return (p >> 2) & 1;
    case ID_START:  return (p >> 3) & 1;
    case ID_UP:     return (p >> 4) & 1;
    case ID_RIGHT:  return (p >> 5) & 1;
    case ID_DOWN:   return (p >> 6) & 1;
    case ID_LEFT:   return (p >> 7) & 1;
    }
    return 0;
}

/* ---------- the core's savestate, parsed (layout: mednafen/state.cpp WriteStateChunk, SubWrite, MDFNSS_SaveSM) ---------- */

struct ent { char name[96]; const uint8_t *p; uint32_t size; };
#define MAXENT 4096
static struct ent ents[MAXENT];
static int nents;

static uint32_t rd32(const uint8_t *b)
{
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static int parse_state(const uint8_t *b, size_t len)
{
    size_t pos = 32, total;
    nents = 0;
    if (len < 32 || memcmp(b, "MDFNSVST", 8))
        return -1;
    total = rd32(b + 20);
    if (total > len)
        return -1;
    while (pos + 36 <= total) {
        char chunk[33];
        size_t end;
        memcpy(chunk, b + pos, 32);
        chunk[32] = 0;
        end = pos + 36 + rd32(b + pos + 32);
        pos += 36;
        if (end > total)
            return -1;
        while (pos < end) {
            unsigned nl = b[pos++];
            char en[257];
            uint32_t sz;
            if (pos + nl + 4 > end)
                return -1;
            memcpy(en, b + pos, nl);
            en[nl] = 0;
            pos += nl;
            sz = rd32(b + pos);
            pos += 4;
            if (pos + sz > end || nents >= MAXENT)
                return -1;
            snprintf(ents[nents].name, sizeof ents[nents].name, "%s/%s", chunk, en);
            ents[nents].p = b + pos;
            ents[nents].size = sz;
            nents++;
            pos += sz;
        }
    }
    return 0;
}

/* chunks whose entries are recorded: the work RAM's unit, the CPU, the video controller and colour encoder, the PSG and
   its six channels, the card's RAM, and the ADPCM unit */
static int chunk_wanted(const char *name)
{
    static const char *w[] = { "MAIN/", "CPU/", "VCE/", "VPC/", "VDC/", "PSG/", "SCH0/", "SCH1/", "SCH2/", "SCH3/",
                               "SCH4/", "SCH5/", "HuC/", "APCM/" };
    unsigned i;
    for (i = 0; i < sizeof w / sizeof w[0]; i++)
        if (!strncmp(name, w[i], strlen(w[i])))
            return 1;
    return 0;
}

/* never recorded as a region: the work RAM (taken from libretro's system RAM, and checked against this), and the video
   controller's sprite-line scratch (not state a game sees) */
static int region_denied(const char *name)
{
    return !strcmp(name, "MAIN/BaseRAM") || !strcmp(name, "VDC/ExtraState");
}

/* ---------- regions: the big arrays, as changes from the frame before ---------- */

struct region { char name[96]; uint32_t size; uint8_t *prev; int ent; };
#define MAXREG 64
static struct region regs_[MAXREG];
static int nreg;                /* region 0 is the work RAM */

struct scalar { int ent; char name[96]; };
#define MAXSC 2048
static struct scalar scs[MAXSC];
static int nsc;

static FILE *f_frames, *f_deltas, *f_regions, *f_psg, *f_psgraw, *f_vw, *f_calls, *f_meta;
#define MAXQ 8
static FILE *f_psgq[MAXQ];
static unsigned psgq_hz[MAXQ];
static int npsgq;

static void put32(FILE *f, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    fwrite(b, 1, 4, f);
}

static void put16(FILE *f, unsigned v)
{
    uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
    fwrite(b, 1, 2, f);
}

static void run_out(const uint8_t *cur, uint8_t *prev, uint32_t s, uint32_t n)
{
    put32(f_deltas, s);
    put16(f_deltas, n);
    fwrite(cur + s, 1, n, f_deltas);
    memcpy(prev + s, cur + s, n);
}

/* The changes of one region since the frame before: runs of (offset u32, length u16, bytes), changed bytes less than 8
   apart joined into one run, ended by an offset of 0xFFFFFFFF. */
static void write_delta(const uint8_t *cur, uint8_t *prev, uint32_t n)
{
    uint32_t i = 0;
    while (i < n) {
        uint32_t s, e, j;
        if (cur[i] == prev[i]) {
            i++;
            continue;
        }
        s = i;
        e = i + 1;
        j = i + 1;
        while (j < n && j - e < 8) {
            if (cur[j] != prev[j])
                e = j + 1;
            j++;
        }
        while (e - s > 65535) {
            run_out(cur, prev, s, 65535);
            s += 65535;
        }
        run_out(cur, prev, s, e - s);
        i = e;
    }
    put32(f_deltas, 0xFFFFFFFFu);
}

static void print_value(FILE *f, const struct ent *e)
{
    uint64_t v = 0;
    uint32_t i;
    if (e->size == 1 || e->size == 2 || e->size == 4 || e->size == 8) {
        for (i = 0; i < e->size; i++)
            v |= (uint64_t)e->p[i] << (8 * i);
        fprintf(f, "%llu", (unsigned long long)v);
    } else {
        fputs("0x", f);
        for (i = e->size; i > 0; i--)
            fprintf(f, "%02x", e->p[i - 1]);
    }
}

/* ---------- the System Card's entries by address (nativepce/docs/system-card.md section 3) ---------- */

static const char *card_names[81] = {
    "cd_boot", "cd_reset", "cd_base", "cd_read", "cd_seek", "cd_exec", "cd_play", "cd_search", "cd_pause", "cd_stat",
    "cd_subq", "cd_dinfo", "cd_contnts", "cd_subrd", "cd_pcmrd", "cd_fade", "ad_reset", "ad_trans", "ad_read",
    "ad_write", "ad_play", "ad_cplay", "ad_stop", "ad_stat", "bm_format", "bm_free", "bm_read", "bm_write",
    "bm_delete", "bm_files", "ex_getver", "ex_setvec", "ex_getfnt", "ex_joysns", "vec_return_only", "ex_scrsiz",
    "ex_dotmod", "ex_scrmod", "ex_imode", "ex_vmode", "ex_hmode", "ex_vsync", "ex_rcron", "ex_rcroff", "ex_irqon",
    "ex_irqoff", "ex_bgon", "ex_bgoff", "ex_spron", "ex_sproff", "ex_dspon", "ex_dspoff", "ex_dmamod", "ex_sprdma",
    "ex_satclr", "ex_sprput", "ex_setrcr", "ex_setred", "ex_setwrt", "ex_setdma", "ex_binbcd", "ex_bcdbin",
    "ex_rnd", "ma_mul8u", "ma_mul8s", "ma_mul16u", "ma_div16s", "ma_div16u", "ma_sqrt", "ma_sin", "ma_cos",
    "ma_atni", "psg_bios", "grp_bios", "ex_memopen", "run_bank2_tasks", "ex_colorcmd", "ad_trans_begin",
    "ad_trans_step", "ma_mul16s", "ma_div8u",
};

/* ---------- input file ---------- */

static uint8_t (*pads)[5];      /* [frame - 1][pad] */
static long pads_n;

static void read_input(const char *path, long frames)
{
    FILE *f = fopen(path, "r");
    char line[512];
    long fr = 0, ln = 0;
    if (!f)
        die("cannot read ", path);
    while (fgets(line, sizeof line, f)) {
        char *h = strchr(line, '#');
        char *tok[7];
        int nt = 0;
        long count;
        uint8_t v[5] = { 0, 0, 0, 0, 0 };
        int i;
        char *sp;
        ln++;
        if (h)
            *h = 0;
        for (sp = strtok(line, " \t\r\n"); sp && nt < 7; sp = strtok(NULL, " \t\r\n"))
            tok[nt++] = sp;
        if (nt == 0)
            continue;
        if (nt < 2 || nt > 6) {
            fprintf(stderr, "recorder: %s line %ld: want COUNT PAD1 [PAD2 .. PAD5]\n", path, ln);
            exit(1);
        }
        count = strtol(tok[0], NULL, 10);
        if (count <= 0) {
            fprintf(stderr, "recorder: %s line %ld: the count is not a positive number\n", path, ln);
            exit(1);
        }
        for (i = 1; i < nt; i++)
            v[i - 1] = (uint8_t)strtoul(tok[i], NULL, 16);
        while (count-- > 0 && fr < frames)
            memcpy(pads[fr++], v, 5);
    }
    fclose(f);
    pads_n = fr;
}

/* ---------- shots ---------- */

static const char *shots = "";
static long shots_every;
static int shots_all;

static int shot_wanted(long n)
{
    char key[40], buf[4200];
    if (shots_all)
        return 1;
    if (shots_every > 0)
        return n % shots_every == 0;
    snprintf(key, sizeof key, ",%ld,", n);
    snprintf(buf, sizeof buf, ",%s,", shots);
    return strstr(buf, key) != NULL;
}

static void shot(const char *dir, long n)
{
    char path[4300];
    FILE *f;
    unsigned x, y;
    snprintf(path, sizeof path, "%s/shots/frame_%ld.ppm", dir, n);
    f = fopen(path, "wb");
    if (!f)
        die("cannot write ", path);
    fprintf(f, "P6\n%u %u\n255\n", fw, fh);
    for (y = 0; y < fh; y++)
        for (x = 0; x < fw; x++) {
            uint32_t c = frame[y * MAXW + x];
            uint8_t rgb[3] = { (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c };
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
}

/* ---------- main ---------- */

#define LOAD(p, name) do { *(void **)&(p) = dlsym(core, name); if (!(p)) die("the core has no ", name); } while (0)

static FILE *open_out(const char *dir, const char *name)
{
    char path[4300];
    FILE *f;
    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (!f)
        die("cannot write ", path);
    return f;
}

static uint64_t quant(uint64_t t, unsigned hz)
{
    return (uint64_t)(((unsigned __int128)t * hz * MASTER_DEN) / MASTER_NUM);
}

int main(int argc, char **argv)
{
    const char *corepath = NULL, *cue = NULL, *card = NULL, *out = ".", *input_path = NULL, *psg_hz = "60";
    long frames = 0, n;
    int use_hook = 1, video_writes = 1, list = 0, i;
    struct retro_game_info gi;
    void *core;
    char path[4300], cuereal[PATH_MAX], cardreal[PATH_MAX];
    uint8_t *sbuf;
    size_t ssize;
    uint64_t prev_base = 0;
    unsigned psg_skipped = 0, drops_total = 0;
    uint8_t dbuf[40 * 4096];

    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--core") && i + 1 < argc) corepath = argv[++i];
        else if (!strcmp(argv[i], "--cue") && i + 1 < argc) cue = argv[++i];
        else if (!strcmp(argv[i], "--card") && i + 1 < argc) card = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atol(argv[++i]);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) input_path = argv[++i];
        else if (!strcmp(argv[i], "--psg-hz") && i + 1 < argc) psg_hz = argv[++i];
        else if (!strcmp(argv[i], "--shots") && i + 1 < argc) {
            shots = argv[++i];
            if (!strcmp(shots, "all")) shots_all = 1;
            else if (!strncmp(shots, "every:", 6)) shots_every = atol(shots + 6);
        } else if (!strcmp(argv[i], "--sound") && i + 1 < argc) {
            if (!(sound_f = fopen(argv[++i], "wb")))
                die("cannot write ", argv[i]);
        } else if (!strcmp(argv[i], "--no-hook")) use_hook = 0;
        else if (!strcmp(argv[i], "--no-video-writes")) video_writes = 0;
        else if (!strcmp(argv[i], "--list")) list = 1;
        else
            die("usage: recorder --core SO --cue DISC.cue --card CARD.pce --frames N --out DIR [--input FILE] "
                "[--shots F,F,..|all|every:N] [--sound FILE] [--psg-hz H[,H..]] [--no-hook] [--no-video-writes] [--list]",
                NULL);
    }
    if (!corepath || !cue || !card || frames <= 0)
        die("--core, --cue, --card and --frames are needed", NULL);
    if (!realpath(cue, cuereal))
        die("cannot find ", cue);
    if (!realpath(card, cardreal))
        die("cannot find ", card);

    /* the output directory, and in it the system directory the core reads its BIOS from: syscard3.pce is the user's card */
    if (mkdir(out, 0777) && errno != EEXIST)
        die("cannot make ", out);
    snprintf(path, sizeof path, "%s/system", out);
    if (mkdir(path, 0777) && errno != EEXIST)
        die("cannot make ", path);
    snprintf(path, sizeof path, "%s/shots", out);
    if (mkdir(path, 0777) && errno != EEXIST)
        die("cannot make ", path);
    snprintf(sysdir, sizeof sysdir, "%s/system", out);
    snprintf(path, sizeof path, "%s/system/syscard3.pce", out);
    unlink(path);
    if (symlink(cardreal, path))
        die("cannot link the card to ", path);

    pads = calloc((size_t)frames, sizeof *pads);
    if (!pads)
        die("out of memory", NULL);
    if (input_path)
        read_input(input_path, frames);

    core = dlopen(corepath, RTLD_NOW | RTLD_LOCAL);
    if (!core)
        die("cannot load the core: ", dlerror());
    LOAD(p_init, "retro_init");
    LOAD(p_deinit, "retro_deinit");
    LOAD(p_set_environment, "retro_set_environment");
    LOAD(p_set_video_refresh, "retro_set_video_refresh");
    LOAD(p_set_audio_sample, "retro_set_audio_sample");
    LOAD(p_set_audio_sample_batch, "retro_set_audio_sample_batch");
    LOAD(p_set_input_poll, "retro_set_input_poll");
    LOAD(p_set_input_state, "retro_set_input_state");
    LOAD(p_load_game, "retro_load_game");
    LOAD(p_run, "retro_run");
    LOAD(p_get_memory_data, "retro_get_memory_data");
    LOAD(p_get_memory_size, "retro_get_memory_size");
    LOAD(p_serialize_size, "retro_serialize_size");
    LOAD(p_serialize, "retro_serialize");
    *(void **)&p_rec_enable = dlsym(core, "retro_recorder_enable");
    *(void **)&p_rec_drain = dlsym(core, "retro_recorder_drain");
    *(void **)&p_rec_dropped = dlsym(core, "retro_recorder_dropped");
    if (use_hook && !(p_rec_enable && p_rec_drain && p_rec_dropped))
        die("the core has no recorder hook (PSG writes and card calls need it): apply core-hook.patch, "
            "or pass --no-hook to record without them", NULL);
    if (!use_hook)
        p_rec_enable = NULL;

    p_set_environment(env);
    p_init();
    p_set_video_refresh(video);
    p_set_audio_sample(sample);
    p_set_audio_sample_batch(samples);
    p_set_input_poll(poll);
    p_set_input_state(input);
    memset(&gi, 0, sizeof gi);
    gi.path = cuereal;
    if (!p_load_game(&gi))
        die("the core did not load ", cuereal);

    ssize = p_serialize_size();
    if (!ssize)
        die("the core gives no savestate size", NULL);
    ssize += 65536;             /* room, so the core never reallocates (its unguarded warning path) */
    sbuf = malloc(ssize);
    if (!sbuf)
        die("out of memory", NULL);

    if (!list) {
        f_frames = open_out(out, "frames.csv");
        f_deltas = open_out(out, "deltas.bin");
        f_regions = open_out(out, "regions.csv");
        f_meta = open_out(out, "meta.txt");
        if (use_hook) {
            const char *p = psg_hz;
            f_psg = open_out(out, "psg.csv");
            f_psgraw = open_out(out, "psg.txt");
            f_calls = open_out(out, "calls.csv");
            if (video_writes)
                f_vw = open_out(out, "video_writes.csv");
            fputs("frame,time,rel,reg,value,addr\n", f_psg);
            fputs("# PSG register writes of the original, one `TICK REG VALUE` a write, for npce-check writes.\n"
                  "# TICK is the PSG's cycle (the master clock / 3) from power-on; see README.md.\n"
                  "music 7159091\n", f_psgraw);
            fputs("frame,time,rel,pc,name,a,x,y,p,s,mpr0,mpr1,mpr2,mpr3,mpr4,mpr5,mpr6,mpr7,"
                  "al,ah,bl,bh,cl,ch,dl,dh,ret\n", f_calls);
            if (f_vw)
                fputs("frame,time,rel,kind,reg,value\n", f_vw);
            while (*p && npsgq < MAXQ) {
                unsigned hz = (unsigned)strtoul(p, NULL, 10);
                char nm[64];
                if (hz) {
                    snprintf(nm, sizeof nm, "psg_%u.txt", hz);
                    f_psgq[npsgq] = open_out(out, nm);
                    psgq_hz[npsgq] = hz;
                    fprintf(f_psgq[npsgq], "# the same writes, TICK = floor(time * %u / master clock)\nmusic %u\n", hz, hz);
                    npsgq++;
                }
                while (*p && *p != ',')
                    p++;
                if (*p == ',')
                    p++;
            }
            p_rec_enable(1 | 2 | (video_writes ? 4 : 0));
        }
    }

    for (n = 1; n <= frames; n++) {
        const uint8_t *wram;
        size_t wsz;
        int k;
        uint64_t base = 0;

        if (n <= pads_n)
            memcpy(pad_now, pads[n - 1], 5);
        else
            memset(pad_now, 0, 5);
        p_run();
        if ((long)frames_seen != n)
            die("the core did not hand over one picture a frame", NULL);

        wram = (const uint8_t *)p_get_memory_data(MEMORY_SYSTEM_RAM);
        wsz = p_get_memory_size(MEMORY_SYSTEM_RAM);
        if (!wram || wsz < WRAM_SIZE)
            die("the core gives no work RAM of 8 KB", NULL);
        if (!p_serialize(sbuf, ssize))
            die("the core's savestate failed", NULL);
        if (parse_state(sbuf, ssize))
            die("the core's savestate is not in the layout this reads (mednafen/state.cpp)", NULL);

        /* frame 1: fix the regions and the scalar columns from what the savestate holds, then keep to them */
        if (n == 1) {
            int j;
            snprintf(regs_[0].name, sizeof regs_[0].name, "WRAM");
            regs_[0].size = WRAM_SIZE;
            regs_[0].ent = -1;
            nreg = 1;
            for (j = 0; j < nents; j++) {
                struct ent *e = &ents[j];
                const char *kind = "ignored";
                if (chunk_wanted(e->name) && !region_denied(e->name)) {
                    if (e->size > 8 && nreg < MAXREG) {
                        snprintf(regs_[nreg].name, sizeof regs_[nreg].name, "%s", e->name);
                        regs_[nreg].size = e->size;
                        regs_[nreg].ent = j;
                        nreg++;
                        kind = "region";
                    } else if (e->size >= 1 && e->size <= 8 && nsc < MAXSC) {
                        scs[nsc].ent = j;
                        snprintf(scs[nsc].name, sizeof scs[nsc].name, "%s", e->name);
                        nsc++;
                        kind = "scalar";
                    }
                }
                if (list)
                    printf("%s\t%u\t%s\n", e->name, e->size, kind);
            }
            if (list) {
                printf("WRAM\t%u\tregion (libretro system RAM)\n", WRAM_SIZE);
                return 0;
            }
            for (j = 0; j < nreg; j++) {
                regs_[j].prev = calloc(1, regs_[j].size);
                if (!regs_[j].prev)
                    die("out of memory", NULL);
            }
            /* the regions a comparison cannot do without must be there */
            {
                static const char *need[] = { "HuC/CDRAM", "HuC/SysCardRAM", "VDC/VRAM", "VDC/SAT", "VCE/color_table",
                                              "MAIN/PCE_TimestampBase", "CPU/PC" };
                unsigned q;
                for (q = 0; q < sizeof need / sizeof need[0]; q++) {
                    int found = 0;
                    for (j = 0; j < nents; j++)
                        if (!strcmp(ents[j].name, need[q]))
                            found = 1;
                    if (!found)
                        die("the savestate lacks ", need[q]);
                }
            }
            fputs("index,name,size\n", f_regions);
            for (j = 0; j < nreg; j++)
                fprintf(f_regions, "%d,%s,%u\n", j, regs_[j].name, regs_[j].size);
            fputs("frame,pad1,pad2,pad3,pad4,pad5,pic_w,pic_h,pic_fnv64", f_frames);
            for (j = 0; j < nsc; j++)
                fprintf(f_frames, ",%s", ents[scs[j].ent].name);
            fputc('\n', f_frames);
            fwrite("RRD1", 1, 4, f_deltas);
            put32(f_deltas, (uint32_t)nreg);
        }

        /* the work RAM against the savestate's own copy, every frame */
        {
            int found = 0;
            for (k = 0; k < nents; k++)
                if (!strcmp(ents[k].name, "MAIN/BaseRAM")) {
                    found = 1;
                    if (ents[k].size < WRAM_SIZE || memcmp(ents[k].p, wram, WRAM_SIZE))
                        die("the work RAM libretro gives differs from the savestate's", NULL);
                }
            if (!found)
                die("the savestate lacks MAIN/BaseRAM", NULL);
        }

        /* scalars */
        fprintf(f_frames, "%ld,%u,%u,%u,%u,%u,%u,%u,%016llx", n, pad_now[0], pad_now[1], pad_now[2], pad_now[3],
                pad_now[4], fw, fh, (unsigned long long)pic_hash);
        for (k = 0; k < nsc; k++) {
            const struct ent *e;
            if (scs[k].ent >= nents || strcmp(ents[scs[k].ent].name, scs[k].name))
                die("the savestate's layout changed", NULL);
            e = &ents[scs[k].ent];
            fputc(',', f_frames);
            print_value(f_frames, e);
            if (!strcmp(e->name, "MAIN/PCE_TimestampBase") && e->size == 8) {
                int b;
                base = 0;
                for (b = 0; b < 8; b++)
                    base |= (uint64_t)e->p[b] << (8 * b);
            }
        }
        fputc('\n', f_frames);

        /* regions */
        put32(f_deltas, (uint32_t)n);
        for (k = 0; k < nreg; k++) {
            const uint8_t *cur;
            if (k == 0)
                cur = wram;
            else {
                if (regs_[k].ent >= nents || strcmp(ents[regs_[k].ent].name, regs_[k].name) ||
                    ents[regs_[k].ent].size != regs_[k].size)
                    die("the savestate's layout changed at ", regs_[k].name);
                cur = ents[regs_[k].ent].p;
            }
            write_delta(cur, regs_[k].prev, regs_[k].size);
        }

        /* the hook's records of this frame */
        if (p_rec_drain) {
            size_t got;
            unsigned dr = p_rec_dropped();
            while (1) {
                size_t r;
                got = p_rec_drain(dbuf, sizeof dbuf);
                if (!got)
                    break;
                for (r = 0; r + 40 <= got; r += 40) {
                    const uint8_t *e = dbuf + r;
                    uint64_t t = 0;
                    unsigned kind = e[8], reg = e[9], val = e[10], addr = e[12] | (e[13] << 8);
                    long long rel;
                    int b;
                    for (b = 0; b < 8; b++)
                        t |= (uint64_t)e[b] << (8 * b);
                    rel = (long long)t - (long long)prev_base;
                    if (kind == 1) {
                        int q;
                        fprintf(f_psg, "%ld,%llu,%lld,%u,0x%02x,0x%04x\n", n, (unsigned long long)t, rel, reg, val, addr);
                        if (reg > 9) {
                            psg_skipped++;
                            continue;
                        }
                        fprintf(f_psgraw, "%llu %u 0x%02x\n", (unsigned long long)(t / 3), reg, val);
                        for (q = 0; q < npsgq; q++)
                            fprintf(f_psgq[q], "%llu %u 0x%02x\n", (unsigned long long)quant(t, psgq_hz[q]), reg, val);
                    } else if (kind == 2) {
                        unsigned idx = (addr - 0xE000) / 3;
                        fprintf(f_calls, "%ld,%llu,%lld,0x%04x,%s,%u,%u,%u,%u,%u", n, (unsigned long long)t, rel, addr,
                                idx < 81 ? card_names[idx] : "?", e[14], e[15], e[16], e[17], e[18]);
                        for (b = 0; b < 8; b++)
                            fprintf(f_calls, ",%u", e[19 + b]);
                        for (b = 0; b < 8; b++)
                            fprintf(f_calls, ",%u", e[27 + b]);
                        fprintf(f_calls, ",0x%04x\n", (unsigned)((e[35] | (e[36] << 8)) + 1) & 0xFFFF);
                    } else if ((kind == 3 || kind == 4) && f_vw) {
                        fprintf(f_vw, "%ld,%llu,%lld,%s,%u,0x%02x\n", n, (unsigned long long)t, rel,
                                kind == 3 ? "vdc" : "vce", reg, val);
                    }
                }
            }
            dr += p_rec_dropped();
            if (dr) {
                drops_total += dr;
                fprintf(stderr, "recorder: frame %ld: the core's log was full, %u records lost\n", n, dr);
                die("a record was lost; the recording is not complete", NULL);
            }
        }
        prev_base = base;

        if (shot_wanted(n))
            shot(out, n);
    }

    if (p_rec_enable)
        p_rec_enable(0);
    fprintf(f_meta, "frames=%ld\ncore=%s\ncue=%s\ncard=%s\ninput=%s\ninput_frames=%ld\nhook=%s\n", frames, corepath,
            cuereal, cardreal, input_path ? input_path : "", pads_n, use_hook ? "yes" : "no");
    fprintf(f_meta, "regions=%d\nscalars=%d\nsavestate_bytes=%zu\npicture=%ux%u\npsg_writes_outside_regs_0_to_9=%u\n"
            "records_lost=%u\nmaster_clock_hz=21477272.7\n", nreg, nsc, ssize - 65536, fw, fh, psg_skipped, drops_total);
    fclose(f_frames);
    fclose(f_deltas);
    fclose(f_regions);
    fclose(f_meta);
    if (f_psg) fclose(f_psg);
    if (f_psgraw) fclose(f_psgraw);
    if (f_calls) fclose(f_calls);
    if (f_vw) fclose(f_vw);
    for (i = 0; i < npsgq; i++)
        fclose(f_psgq[i]);
    if (sound_f)
        fclose(sound_f);
    p_deinit();
    return 0;
}
