/*
 * pceplay: plays the original game in the patched Mednafen PC Engine core, with the port's keys, save states and the
 * invincibility switch, so that a place reached in the original can be compared with the port's (system/dev_state.h).
 * A development tool, not part of the port.
 *
 *   pceplay --core LIB --cue CUE --system DIR [--sav FILE] [--states DIR] [--state FILE]
 *
 * Keys, as the port's: X is I, Z is II, Shift is select, Return is run, the arrow keys the directions; a controller's east
 * and south buttons are I and II, back is select, start is run. Key 1 saves the core's state to DIR (the file paltrace's
 * "load" takes). Key 9 turns the player's invincibility on and off: while on, the hit the player was given ($33B0, slot 0's
 * hit byte) is cleared as each frame's logic begins (FrameInterrupt's full frame, 69:41A1), as the port's switch does.
 * --sav loads the backup memory from FILE and writes it back as the window closes; --state loads a state first.
 *
 *   cc -O2 -Wall -I ../stuntracefx/tools/toolchains/src/snes9x/libretro $(sdl2-config --cflags) \
 *      -o build/pceplay/pceplay tools/rondo/pceplay/pceplay.c $(sdl2-config --libs)
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include <SDL.h>

#include "libretro.h"

#define HIT_TAKEN 0x33B0u               /* the player's (slot 0's) hit byte */
#define WORK_RAM 0x2000u
#define LOGIC_PC 0x41A1u                /* FrameInterrupt's full frame: the frame's logic begins */
#define LOGIC_BANK 0x69u                /* at MPR2 */
#define AUDIO_RATE 44100
#define AUDIO_QUEUE_MAX (AUDIO_RATE / 8 * 4)       /* bytes: past an eighth of a second queued, the queue is dropped */

static const char *system_dir;
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static void *core_lib;
static SDL_AudioDeviceID audio_dev;
static unsigned pad;
static int invincible;
static uint8_t *work_ram;
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);

static void *sym(const char *name)
{
    void *p = dlsym(core_lib, name);

    if (!p) {
        fprintf(stderr, "pceplay: the core has no %s\n", name);
        exit(1);
    }
    return p;
}

/* The core's options: paltrace's, so that a state of either loads in the other. */
static const char *answer(const char *key)
{
    static const struct { const char *k, *v; } a[] = {
        { "pce_cdbios", "System Card 3" },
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

static bool environment(unsigned cmd, void *data)
{
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)data = system_dir;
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

/* ---- the picture ---- */

static uint32_t frame_px[1024 * 512];
static unsigned frame_w, frame_h;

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

/* ---- the sound ---- */

static void audio(int16_t l, int16_t r)
{
    int16_t s[2] = { l, r };

    SDL_QueueAudio(audio_dev, s, sizeof s);
}

static size_t audio_batch(const int16_t *d, size_t n)
{
    if (SDL_GetQueuedAudioSize(audio_dev) > AUDIO_QUEUE_MAX)
        SDL_ClearQueuedAudio(audio_dev);
    SDL_QueueAudio(audio_dev, d, (Uint32)(n * 2 * sizeof *d));
    return n;
}

/* ---- the pad ---- */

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

static unsigned pad_now(SDL_GameController *controller)
{
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    unsigned p = 0;

    if (k[SDL_SCANCODE_X]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_A;
    if (k[SDL_SCANCODE_Z]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_B;
    if (k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_SELECT;
    if (k[SDL_SCANCODE_RETURN]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_START;
    if (k[SDL_SCANCODE_UP]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_UP;
    if (k[SDL_SCANCODE_DOWN]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_DOWN;
    if (k[SDL_SCANCODE_LEFT]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_LEFT;
    if (k[SDL_SCANCODE_RIGHT]) p |= 1u << RETRO_DEVICE_ID_JOYPAD_RIGHT;
    if (controller) {
        static const struct { SDL_GameControllerButton b; unsigned id; } map[] = {
            { SDL_CONTROLLER_BUTTON_B, RETRO_DEVICE_ID_JOYPAD_A },           /* east: I */
            { SDL_CONTROLLER_BUTTON_A, RETRO_DEVICE_ID_JOYPAD_B },           /* south: II */
            { SDL_CONTROLLER_BUTTON_BACK, RETRO_DEVICE_ID_JOYPAD_SELECT },
            { SDL_CONTROLLER_BUTTON_START, RETRO_DEVICE_ID_JOYPAD_START },
            { SDL_CONTROLLER_BUTTON_DPAD_UP, RETRO_DEVICE_ID_JOYPAD_UP },
            { SDL_CONTROLLER_BUTTON_DPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_DOWN },
            { SDL_CONTROLLER_BUTTON_DPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_LEFT },
            { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RETRO_DEVICE_ID_JOYPAD_RIGHT },
        };
        for (size_t i = 0; i < sizeof map / sizeof map[0]; i++)
            if (SDL_GameControllerGetButton(controller, map[i].b))
                p |= 1u << map[i].id;
    }
    return p;
}

/* ---- invincibility: the player's hit cleared as the frame's logic begins ---- */

static int exec_hook(void)
{
    if (invincible && work_ram && core_pc() == LOGIC_PC && core_mpr(2) == LOGIC_BANK)
        work_ram[HIT_TAKEN - WORK_RAM] = 0;
    return 0;
}

/* ---- states and the backup memory ---- */

static int state_file(const char *path, int save)
{
    size_t size = ((size_t (*)(void))sym("retro_serialize_size"))();
    void *buf = malloc(size);
    FILE *f = fopen(path, save ? "wb" : "rb");
    int ok = buf && f;

    if (ok && save)
        ok = ((bool (*)(void *, size_t))sym("retro_serialize"))(buf, size) && fwrite(buf, 1, size, f) == size;
    else if (ok)
        ok = fread(buf, 1, size, f) == size && ((bool (*)(const void *, size_t))sym("retro_unserialize"))(buf, size);
    if (f)
        fclose(f);
    free(buf);
    printf("pceplay: %s %s %s\n", save ? "state saved to" : "state loaded from", path, ok ? "" : "(failed)");
    fflush(stdout);
    return ok;
}

/* A line for a saved state in INDEX.tsv beside it: where the game is, the same fields from the same addresses as the port's
   index (system/dev_state.c). */
static void index_add(const char *states, const char *file, const struct tm *local)
{
    static const char header[] = "file\ttime\tmode_2030\tsub_mode_2031\tsub_step_2038\tstage_2081\tsection_2082\tentry_2083"
                                 "\tcharacter_209F\thealth_2098\thearts_2094\tx_2B70\ty_2C78\tframe_tick_2032\tcd_track_209C\tinvincible\n";
    char path[1200], when[32];
    const uint8_t *r = work_ram;
    FILE *f;
    int fresh;

    if (!r)
        return;
#define RAM(a) r[(a) - WORK_RAM]
    snprintf(path, sizeof path, "%s/INDEX.tsv", states);
    f = fopen(path, "r");
    fresh = f == NULL;
    if (f)
        fclose(f);
    if (!(f = fopen(path, "a")))
        return;
    if (fresh)
        fputs(header, f);
    strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", local);
    fprintf(f, "%s\t%s\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%02X\t%04X\t%04X\t%02X\t%02X\t%d\n", file, when,
            RAM(0x2030), RAM(0x2031), RAM(0x2038), RAM(0x2081), RAM(0x2082), RAM(0x2083), RAM(0x209F), RAM(0x2098), RAM(0x2094),
            RAM(0x2B70) << 8 | RAM(0x2BC8), RAM(0x2C78) << 8 | RAM(0x2CD0), RAM(0x2032), RAM(0x209C), invincible);
#undef RAM
    fclose(f);
}

static void bram_file(const char *path, int save)
{
    void *ram = ((void *(*)(unsigned))sym("retro_get_memory_data"))(RETRO_MEMORY_SAVE_RAM);
    size_t size = ((size_t (*)(unsigned))sym("retro_get_memory_size"))(RETRO_MEMORY_SAVE_RAM);
    FILE *f = fopen(path, save ? "wb" : "rb");
    size_t done = 0;

    if (ram && f)
        done = save ? fwrite(ram, 1, size, f) : fread(ram, 1, size, f);
    if (f)
        fclose(f);
    printf("pceplay: backup memory %s %s: %zu bytes\n", save ? "written to" : "read from", path, done);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    const char *core = NULL, *cue = NULL, *sav = NULL, *states = ".", *state = NULL;
    struct retro_system_av_info av;
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture = NULL;
    SDL_GameController *controller = NULL;
    unsigned tex_w = 0, tex_h = 0;
    double fps;
    Uint64 next, freq;
    int running = 1;

    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--cue")) cue = argv[i + 1];
        else if (!strcmp(argv[i], "--system")) system_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--sav")) sav = argv[i + 1];
        else if (!strcmp(argv[i], "--states")) states = argv[i + 1];
        else if (!strcmp(argv[i], "--state")) state = argv[i + 1];
        else {
            fprintf(stderr, "pceplay: unknown argument %s\n", argv[i]);
            return 2;
        }
    }
    if (!core || !cue || !system_dir) {
        fprintf(stderr, "usage: pceplay --core LIB --cue CUE --system DIR [--sav FILE] [--states DIR] [--state FILE]\n");
        return 2;
    }
    core_lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);
    if (!core_lib) {
        fprintf(stderr, "pceplay: %s\n", dlerror());
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "pceplay: %s\n", SDL_GetError());
        return 1;
    }
    ((void (*)(retro_environment_t))sym("retro_set_environment"))(environment);
    ((void (*)(retro_video_refresh_t))sym("retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym("retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym("retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym("retro_set_input_poll"))(input_poll);
    ((void (*)(retro_input_state_t))sym("retro_set_input_state"))(input_state);
    core_mpr = (unsigned (*)(unsigned))sym("rondo_mpr");
    core_pc = (unsigned (*)(void))sym("rondo_pc");
    ((void (*)(void))sym("retro_init"))();
    {
        struct retro_game_info game = { cue, NULL, 0, NULL };

        if (!((bool (*)(const struct retro_game_info *))sym("retro_load_game"))(&game)) {
            fprintf(stderr, "pceplay: the core refused %s\n", cue);
            return 1;
        }
    }
    ((void (*)(unsigned, unsigned))sym("retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    ((void (*)(struct retro_system_av_info *))sym("retro_get_system_av_info"))(&av);
    work_ram = ((void *(*)(unsigned))sym("retro_get_memory_data"))(RETRO_MEMORY_SYSTEM_RAM);
    ((void (*)(int (*)(void), void (*)(void)))sym("rondo_set_exec_hook"))(exec_hook, NULL);
    if (sav)
        bram_file(sav, 0);
    if (state)
        state_file(state, 0);

    {
        SDL_AudioSpec want = { 0 }, have;

        want.freq = av.timing.sample_rate > 0 ? (int)av.timing.sample_rate : AUDIO_RATE;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
        if (audio_dev)
            SDL_PauseAudioDevice(audio_dev, 0);
    }
    window = SDL_CreateWindow("Rondo (original) - 1 save state, 9 invincibility", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              1024, 768, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!window || !renderer) {
        fprintf(stderr, "pceplay: %s\n", SDL_GetError());
        return 1;
    }
    mkdir(states, 0755);
    fps = av.timing.fps > 1.0 ? av.timing.fps : 59.82;
    freq = SDL_GetPerformanceFrequency();
    next = SDL_GetPerformanceCounter();

    while (running) {
        SDL_Event e;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_CONTROLLERDEVICEADDED && !controller) {
                controller = SDL_GameControllerOpen(e.cdevice.which);
            } else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                if (e.key.keysym.scancode == SDL_SCANCODE_1) {
                    char path[1200], stamp[32];
                    time_t now = time(NULL);
                    struct tm local;

                    localtime_r(&now, &local);
                    strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &local);
                    snprintf(path, sizeof path, "%s/pce-%s.state", states, stamp);
                    if (state_file(path, 1))
                        index_add(states, path + strlen(states) + 1, &local);
                } else if (e.key.keysym.scancode == SDL_SCANCODE_9) {
                    invincible = !invincible;
                    printf("pceplay: invincibility %s\n", invincible ? "on" : "off");
                    fflush(stdout);
                    SDL_SetWindowTitle(window, invincible ? "Rondo (original) - invincible" : "Rondo (original)");
                }
            }
        }
        pad = pad_now(controller);
        ((void (*)(void))sym("retro_run"))();

        if (frame_w && frame_h) {
            int ww, wh;
            SDL_Rect dst;

            if (!texture || tex_w != frame_w || tex_h != frame_h) {
                if (texture)
                    SDL_DestroyTexture(texture);
                texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, (int)frame_w,
                                            (int)frame_h);
                tex_w = frame_w;
                tex_h = frame_h;
            }
            SDL_UpdateTexture(texture, NULL, frame_px, (int)(frame_w * 4));
            SDL_GetRendererOutputSize(renderer, &ww, &wh);
            dst.w = ww;
            dst.h = ww * 3 / 4;
            if (dst.h > wh) {
                dst.h = wh;
                dst.w = wh * 4 / 3;
            }
            dst.x = (ww - dst.w) / 2;
            dst.y = (wh - dst.h) / 2;
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, &dst);
            SDL_RenderPresent(renderer);
        }

        next += (Uint64)((double)freq / fps);
        {
            Uint64 now = SDL_GetPerformanceCounter();

            if (now < next)
                SDL_Delay((Uint32)((next - now) * 1000 / freq));
            else if (now - next > freq / 4)
                next = now;             /* fell far behind (a disc read, a window drag): the pace starts again from now */
        }
    }
    if (sav)
        bram_file(sav, 1);
    ((void (*)(void))sym("retro_unload_game"))();
    ((void (*)(void))sym("retro_deinit"))();
    SDL_Quit();
    return 0;
}
