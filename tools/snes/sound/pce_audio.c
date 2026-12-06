/*
 * pce_audio: the original game run on the pinned PC Engine core (setup.sh pce) with its sound captured. A
 * measuring tool for the SNES port's sound; no part of the port.
 *
 *   pce_audio --core LIB --cue CUE --system DIR --script FILE --out DIR
 *
 * Script, one command a line ('#' starts a comment):
 *   wait N               run N frames, pad released
 *   press B+B N          hold the buttons N frames, then release
 *   hold B+B             hold the buttons from here on
 *   run N                run N frames, the pad as it is
 *   call ADDR [A [X [Y]]]  at the next time the game's main program is idle (KernelIdle, 69:4174) run the routine
 *                        at the logical address ADDR (hex) with A, X, Y (hex, default 0) as the game's own code
 *                        calls it: a return address is pushed that lands back in the idle loop. The routine
 *                        runs in the main program's context, so the frame interrupt may come in the middle of
 *                        it, as it does for a call made by the game outside the interrupt.
 *   mark NAME            OUT/marks.csv: NAME, the frames run, the audio frames (sample pairs) written so far
 *   shot NAME            the last frame as OUT/NAME.ppm
 *   save FILE / load FILE  the core's own state
 *
 * OUT/audio.raw   every sample pair the core makes (16-bit, stereo), at the rate in OUT/rate.txt
 * OUT/marks.csv   name,frames,audio_frames
 * OUT/psg.csv     every write to the PSG's ports: frame,audio_frames,port,value
 * OUT/sound.csv   every call of SoundCommand: frame,audio_frames,command
 * OUT/cd.csv      every call of the System Card's cd_play ($E012), cd_pause ($E018), cd_fade ($E02D): frame,audio_frames,entry,A
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

struct rondo_regs { uint8_t a, x, y, s, p, speed; uint16_t pc; uint8_t mpr[8]; };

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
static unsigned long frames, audio_frames;
static unsigned pad;
static FILE *faudio, *fmarks, *fpsg, *fsound, *fcd;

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
static void audio(int16_t l, int16_t r)
{
    int16_t s[2] = { l, r };
    fwrite(s, 2, 2, faudio);
    audio_frames++;
}
static size_t audio_batch(const int16_t *d, size_t n)
{
    fwrite(d, 4, n, faudio);
    audio_frames += n;
    return n;
}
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
        if (i == sizeof b / sizeof b[0]) { fprintf(stderr, "pce_audio: unknown button %s\n", t); exit(2); }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*core_run)(void);
static const uint8_t *(*core_bank)(unsigned);
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);
static void (*core_get_regs)(struct rondo_regs *);
static void (*core_set_regs)(const struct rondo_regs *);
static void (*core_write)(unsigned, uint8_t);
static uint8_t (*core_read)(unsigned);
static size_t (*core_serialize_size)(void);
static bool (*core_serialize)(void *, size_t);
static bool (*core_unserialize)(const void *, size_t);

#define IDLE_PC 0x4174u
/* a call waiting for the idle loop */
static struct { int pending; unsigned addr; uint8_t a, x, y; } injected;
static unsigned long injected_done;

static int exec_hook(void)
{
    unsigned pc = core_pc();
    unsigned phys = ((core_mpr(pc >> 13) & 0xFF) << 13) | (pc & 0x1FFF);
    if (phys == 0xD2393u && fsound) {   /* SoundCommand 69:4393 */
        struct rondo_regs r;
        core_get_regs(&r);
        fprintf(fsound, "%lu,%lu,%02X\n", frames, audio_frames, r.a);
    }
    if (fcd && (pc == 0xE012 || pc == 0xE018 || pc == 0xE02D)) {
        struct rondo_regs r;
        core_get_regs(&r);
        fprintf(fcd, "%lu,%lu,%04X,%02X\n", frames, audio_frames, pc, r.a);
    }
    if (getenv("PCE_TRACE") && (frames % 60) == 0) { static unsigned long lastf = ~0ul; if (lastf != frames) { lastf = frames; fprintf(stderr, "f%lu pc=%04X mpr2=%02X\n", frames, pc, core_mpr(2)); } }
    if (injected.pending && pc == IDLE_PC && core_mpr(2) == 0x69) {
        struct rondo_regs r;
        core_get_regs(&r);
        unsigned ret = IDLE_PC - 1;              /* RTS adds one: it lands on IDLE_PC */
        core_write(0x2100 + r.s, (uint8_t)(ret >> 8));
        core_write(0x2100 + ((r.s - 1) & 0xFF), (uint8_t)ret);
        r.s = (uint8_t)(r.s - 2);
        r.a = injected.a; r.x = injected.x; r.y = injected.y;
        r.pc = (uint16_t)injected.addr;
        core_set_regs(&r);
        injected.pending = 0;
        injected_done++;
        return 1;
    }
    return 0;
}
static void wr_hook(uint32_t phys, uint8_t v)
{
    unsigned a = phys & 0x1FFF;
    if ((phys >> 13) != 0xFF) return;
    /* the PSG's ports $0800-$0809 of the hardware page */
    if (a >= 0x800 && a < 0xC00 && (a & 15) < 10 && fpsg)
        fprintf(fpsg, "%lu,%lu,%u,%02X\n", frames, audio_frames, a & 15, v);
}

static void run(unsigned long n)
{
    while (n--) { core_run(); frames++; }
}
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
}
static int run_script(const char *script, int depth)
{
    FILE *s = fopen(script, "r");
    char line[512], cmd[32], a1[128];
    int ln = 0;
    if (!s) { fprintf(stderr, "pce_audio: cannot open %s\n", script); return 2; }
    while (fgets(line, sizeof line, s)) {
        unsigned long n = 0;
        ln++;
        char *h = strchr(line, '#');
        if (h) *h = 0;
        int k = sscanf(line, "%31s %127s %lu", cmd, a1, &n);
        if (k <= 0) continue;
        if (!strcmp(cmd, "wait") && k >= 2) { pad = 0; run(strtoul(a1, NULL, 10)); }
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
        else if (!strcmp(cmd, "call") && k >= 2) {
            unsigned ad = 0, a = 0, x = 0, y = 0;
            int m = sscanf(line, "%*s %x %x %x %x", &ad, &a, &x, &y);
            if (m < 1) { fprintf(stderr, "pce_audio: %s:%d: call ADDR [A [X [Y]]]\n", script, ln); return 2; }
            injected.pending = 1; injected.addr = ad; injected.a = (uint8_t)a; injected.x = (uint8_t)x; injected.y = (uint8_t)y;
            unsigned long before = injected_done;
            for (int guard = 0; guard < 600 && injected_done == before; guard++) { core_run(); frames++; }
            if (injected_done == before) { fprintf(stderr, "pce_audio: %s:%d: the main program was never idle\n", script, ln); return 2; }
            fprintf(fmarks, "call_%x_%02x,%lu,%lu\n", ad, a, frames, audio_frames);
        }
        else if (!strcmp(cmd, "mark") && k == 2) fprintf(fmarks, "%s,%lu,%lu\n", a1, frames, audio_frames);
        else if (!strcmp(cmd, "shot") && k == 2) shot(a1);
        else if (!strcmp(cmd, "save") && k == 2) {
            size_t sz = core_serialize_size(); void *b = malloc(sz); FILE *f = fopen(a1, "wb");
            if (!b || !f || !core_serialize(b, sz)) { fprintf(stderr, "pce_audio: save failed\n"); return 2; }
            fwrite(b, 1, sz, f); fclose(f); free(b);
        }
        else if (!strcmp(cmd, "load") && k == 2) {
            size_t sz = core_serialize_size(); void *b = malloc(sz); FILE *f = fopen(a1, "rb");
            if (!b || !f || fread(b, 1, sz, f) != sz || !core_unserialize(b, sz)) { fprintf(stderr, "pce_audio: load failed\n"); return 2; }
            fclose(f); free(b);
        }
        else { fprintf(stderr, "pce_audio: %s:%d: unsupported command %s\n", script, ln, cmd); fclose(s); return 2; }
    }
    fclose(s);
    return 0;
}
static void *sym(void *lib, const char *name)
{
    void *p = dlsym(lib, name);
    if (!p) { fprintf(stderr, "pce_audio: core has no %s\n", name); exit(1); }
    return p;
}
int main(int argc, char **argv)
{
    const char *core = NULL, *cue = NULL, *script = NULL;
    char path[4096];
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--cue")) cue = argv[i + 1];
        else if (!strcmp(argv[i], "--system")) system_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--script")) script = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out_dir = argv[i + 1];
        else { fprintf(stderr, "pce_audio: unknown argument %s\n", argv[i]); return 2; }
    }
    if (!core || !cue || !system_dir || !script || !out_dir) { fprintf(stderr, "usage: see the head of pce_audio.c\n"); return 2; }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "pce_audio: %s\n", dlerror()); return 1; }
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
    core_get_regs = (void (*)(struct rondo_regs *))sym(lib, "rondo_get_regs");
    core_set_regs = (void (*)(const struct rondo_regs *))sym(lib, "rondo_set_regs");
    core_write = (void (*)(unsigned, uint8_t))sym(lib, "rondo_write");
    core_read = (uint8_t (*)(unsigned))sym(lib, "rondo_read");
    (void)core_bank; (void)core_read;
    ((void (*)(void))sym(lib, "retro_init"))();
    struct retro_game_info game = { cue, NULL, 0, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&game)) { fprintf(stderr, "pce_audio: the core refused %s\n", cue); return 1; }
    ((void (*)(unsigned, unsigned))sym(lib, "retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    ((void (*)(void *, void *, void *))sym(lib, "rondo_set_hooks"))(NULL, (void *)wr_hook, NULL);
    ((void (*)(int (*)(void), void (*)(void)))sym(lib, "rondo_set_exec_hook"))(exec_hook, NULL);
    {
        struct retro_system_av_info av;
        memset(&av, 0, sizeof av);
        ((void (*)(struct retro_system_av_info *))sym(lib, "retro_get_system_av_info"))(&av);
        snprintf(path, sizeof path, "%s/rate.txt", out_dir);
        FILE *f = fopen(path, "w");
        if (f) { fprintf(f, "%.3f %.5f\n", av.timing.sample_rate, av.timing.fps); fclose(f); }
    }
    snprintf(path, sizeof path, "%s/audio.raw", out_dir); faudio = fopen(path, "wb");
    snprintf(path, sizeof path, "%s/marks.csv", out_dir); fmarks = fopen(path, "w");
    snprintf(path, sizeof path, "%s/psg.csv", out_dir); fpsg = fopen(path, "w");
    snprintf(path, sizeof path, "%s/sound.csv", out_dir); fsound = fopen(path, "w");
    snprintf(path, sizeof path, "%s/cd.csv", out_dir); fcd = fopen(path, "w");
    if (!faudio || !fmarks || !fpsg || !fsound || !fcd) { fprintf(stderr, "pce_audio: cannot write to %s\n", out_dir); return 1; }
    fprintf(fmarks, "name,frames,audio_frames\n");
    fprintf(fpsg, "frame,audio_frames,port,value\n");
    fprintf(fsound, "frame,audio_frames,command\n");
    fprintf(fcd, "frame,audio_frames,entry,a\n");
    int rc = run_script(script, 0);
    fclose(faudio); fclose(fmarks); fclose(fpsg); fclose(fsound); fclose(fcd);
    printf("pce_audio: %lu frames, %lu audio frames\n", frames, audio_frames);
    return rc;
}
