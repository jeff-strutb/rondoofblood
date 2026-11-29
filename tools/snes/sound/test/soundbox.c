/*
 * soundbox: the sound test cart run headless on the patched bsnes libretro core (the Stunt Race FX decomp's
 * build, as tools/snes/snesbox uses it), recording what it sounds like and what the SPC700 driver did.
 *
 *   soundbox --core LIB --rom ROM --frames N --out DIR
 *
 * DIR gets:
 *   dsp.wav     the S-DSP's own output, 32 kHz stereo, as the chip makes it (before the core's resampler)
 *   mix.wav     the core's audio output: the S-DSP and the MSU-1 mixed, at the core's rate
 *   voices.txt  after each of the driver's ticks (its write to TickCount), its voices' parameters, in
 *               psgref's line format, so tools/snes/sound/check.py can compare them with the original's
 *   dsp.txt     every S-DSP register write: tick, register, value
 *   echo.txt    each item the driver answers: tick, the count it echoes on port 0
 *   msu.txt     each frame: the MSU-1's status byte ($2000), read from the bus (no side effects)
 *   apuram.bin  SPC RAM at the end; wram.bin the S-CPU's work RAM at the end
 * The ROM's .msu and -N.pcm files sit beside it (the core finds them by its name).
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *outdir;
static FILE *dspwav, *mixwav, *voices, *dsptxt, *msutxt, *echo;
static uint32_t dsp_samples, mix_samples;
static uint8_t *apuram;
static unsigned long ticks;
static int dsp_addr;

enum { TICK_COUNT = 0x0587, V_MAIN = 0x0586, V_CTL = 0x0590, V_BAL = 0x0598, V_FLO = 0x05A0, V_FHI = 0x05A8,
       V_NOISE = 0x05B0, V_WAVE = 0x05B8, V_TICKED = 0x05D0 };

static bool env(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = outdir;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)data = true;
        return true;
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        /* as snesbox: no speed shortcuts, no overclock, no entropy */
        struct retro_variable *v = data;
        static const char *fixed[][2] = {
            { "bsnes_ppu_fast", "OFF" }, { "bsnes_dsp_fast", "OFF" }, { "bsnes_coprocessor_delayed_sync", "OFF" },
            { "bsnes_cpu_overclock", "100" }, { "bsnes_cpu_sfx_overclock", "100" },
            { "bsnes_cpu_sa1_overclock", "100" }, { "bsnes_sa1_overclock", "100" }, { "bsnes_entropy", "None" },
            { "bsnes_hotfixes", "OFF" },
        };
        for (unsigned i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
            if (!strcmp(v->key, fixed[i][0])) {
                v->value = fixed[i][1];
                return true;
            }
        return false;
    }
    default:
        return false;
    }
}

static void video(const void *d, unsigned w, unsigned h, size_t p) { (void)d; (void)w; (void)h; (void)p; }
static void poll(void) {}
static int16_t input(unsigned a, unsigned b, unsigned c, unsigned d) { (void)a; (void)b; (void)c; (void)d; return 0; }

static void put16(FILE *f, int16_t v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }

static void audio(int16_t l, int16_t r) { put16(mixwav, l); put16(mixwav, r); mix_samples++; }
static size_t audio_batch(const int16_t *d, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        put16(mixwav, d[2 * i]);
        put16(mixwav, d[2 * i + 1]);
    }
    mix_samples += (uint32_t)n;
    return n;
}

static void dsp_sample(int16_t l, int16_t r) { put16(dspwav, l); put16(dspwav, r); dsp_samples++; }

static void apu_write(uint16_t address, uint8_t data, int phase)
{
    (void)phase;
    if (address == 0x00F4 && echo)
        fprintf(echo, "%lu %02X\n", ticks, data);
    if (address == 0x00F2) {
        dsp_addr = data;
    } else if (address == 0x00F3) {
        fprintf(dsptxt, "%lu %02X %02X\n", ticks, dsp_addr & 0x7F, data);
    } else if (address == TICK_COUNT && apuram && data == (uint8_t)(apuram[TICK_COUNT] + 1)) {
        /* the tick is done: its voices, before this write lands (the hook runs first) */
        fprintf(voices, "F %lu main %02X", ticks, apuram[V_MAIN]);
        for (int v = 0; v < 6; v++) {
            int wave = apuram[V_WAVE + v] == 0xFF ? -1 : apuram[V_WAVE + v];
            fprintf(voices, " | %02X %02X %03X %02X %d", apuram[V_CTL + v], apuram[V_BAL + v],
                    (apuram[V_FHI + v] & 0x0F) << 8 | apuram[V_FLO + v], apuram[V_NOISE + v], wave);
            if (apuram[V_TICKED + v])
                fprintf(voices, " R%d", apuram[V_TICKED + v]);
        }
        fprintf(voices, "\n");
        ticks++;
    }
}

static void wav_header(FILE *f, uint32_t rate, uint32_t samples)
{
    uint32_t bytes = samples * 4;
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f);
    uint32_t v = 36 + bytes; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f);
    uint16_t s = 1; fwrite(&s, 2, 1, f);
    s = 2; fwrite(&s, 2, 1, f);
    fwrite(&rate, 4, 1, f);
    v = rate * 4; fwrite(&v, 4, 1, f);
    s = 4; fwrite(&s, 2, 1, f);
    s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f);
    fwrite(&bytes, 4, 1, f);
}

static FILE *open_out(const char *name)
{
    char path[4096];
    snprintf(path, sizeof path, "%s/%s", outdir, name);
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        exit(1);
    }
    return f;
}

static void *sym(void *lib, const char *n)
{
    void *p = dlsym(lib, n);
    if (!p) {
        fprintf(stderr, "soundbox: core has no %s\n", n);
        exit(1);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *core = NULL, *rom = NULL;
    unsigned long frames = 0;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--rom")) rom = argv[i + 1];
        else if (!strcmp(argv[i], "--frames")) frames = strtoul(argv[i + 1], NULL, 10);
        else if (!strcmp(argv[i], "--out")) outdir = argv[i + 1];
    }
    if (!core || !rom || !frames || !outdir) {
        fprintf(stderr, "usage: soundbox --core LIB --rom ROM --frames N --out DIR\n");
        return 2;
    }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "soundbox: %s\n", dlerror());
        return 1;
    }
    dspwav = open_out("dsp.wav");
    mixwav = open_out("mix.wav");
    voices = open_out("voices.txt");
    dsptxt = open_out("dsp.txt");
    msutxt = open_out("msu.txt");
    echo = open_out("echo.txt");
    wav_header(dspwav, 32000, 0);
    wav_header(mixwav, 48000, 0);
    *(void (**)(int16_t, int16_t))sym(lib, "sfxbox_dsp_sample") = dsp_sample;
    *(void (**)(uint16_t, uint8_t, int))sym(lib, "sfxbox_apu_write") = apu_write;
    ((void (*)(retro_environment_t))sym(lib, "retro_set_environment"))(env);
    ((void (*)(retro_video_refresh_t))sym(lib, "retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym(lib, "retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym(lib, "retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym(lib, "retro_set_input_poll"))(poll);
    ((void (*)(retro_input_state_t))sym(lib, "retro_set_input_state"))(input);
    ((void (*)(void))sym(lib, "retro_init"))();
    void (*run)(void) = (void (*)(void))sym(lib, "retro_run");
    uint8_t (*bus_read)(uint32_t) = (uint8_t (*)(uint32_t))sym(lib, "sfxbox_core_bus_read");
    uint8_t *(*memory)(const char *, size_t *) = (uint8_t *(*)(const char *, size_t *))sym(lib, "sfxbox_memory");

    FILE *rf = fopen(rom, "rb");
    if (!rf) {
        perror(rom);
        return 1;
    }
    fseek(rf, 0, SEEK_END);
    long n = ftell(rf);
    fseek(rf, 0, SEEK_SET);
    uint8_t *data = malloc((size_t)n);
    if (fread(data, 1, (size_t)n, rf) != (size_t)n)
        return 1;
    fclose(rf);
    struct retro_game_info gi = { rom, data, (size_t)n, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&gi)) {
        fprintf(stderr, "soundbox: the core did not load %s\n", rom);
        return 1;
    }
    struct retro_system_av_info av;
    ((void (*)(struct retro_system_av_info *))sym(lib, "retro_get_system_av_info"))(&av);
    size_t size = 0;
    apuram = memory("apuram", &size);
    if (!apuram || size < 0x10000) {
        fprintf(stderr, "soundbox: the core gives no APU RAM\n");
        return 1;
    }
    for (unsigned long f = 0; f < frames; f++) {
        run();
        fprintf(msutxt, "%lu %02X\n", f, bus_read(0x002000));
    }
    wav_header(dspwav, 32000, dsp_samples);
    wav_header(mixwav, (uint32_t)(av.timing.sample_rate + 0.5), mix_samples);
    fclose(dspwav);
    fclose(mixwav);
    fclose(voices);
    fclose(dsptxt);
    fclose(msutxt);
    fclose(echo);
    FILE *a = open_out("apuram.bin");
    fwrite(apuram, 1, 0x10000, a);
    fclose(a);
    uint8_t *wram = memory("wram", &size);
    if (wram) {
        a = open_out("wram.bin");
        fwrite(wram, 1, size, a);
        fclose(a);
    }
    printf("soundbox: %lu frames, %lu ticks, %u S-DSP samples, %u mixed samples at %.0f Hz\n",
           frames, ticks, dsp_samples, mix_samples, av.timing.sample_rate);
    return 0;
}
