/*
 * paltrace: runs the original game in the patched Mednafen PC Engine core and reports which code writes the colour
 * table's entries in a range (the VCE's address and data ports), one line per distinct writer: its PC, the banks
 * mapped at MPR2-6, the first frame, the entries' range and how many writes. A diagnostic tool, not part of the port.
 *
 *   paltrace --core LIB --cue CUE --system DIR --script FILE [--sav FILE] [--from N] [--to N] [--frames N]
 *
 * --sav loads a 2048-byte backup memory file ("HUBM") before the first frame, so a full save reaches the stage
 * select at once. The script: "wait N" (N frames, pad released), "press B+B N" (hold N frames, then release),
 * "shot FILE" (the last frame as a PPM), "save FILE" / "load FILE" (the core's state), "dump BANK FILE" (8 KB of a
 * physical bank, hex), "ram ADDR LEN" (work RAM bytes, hex), "pal FILE" (the 512 colours as written since the run
 * began), "video FILE" (rondo_video_snapshot: VRAM, the SAT, the colours, the VDC registers), "poke ADDR VALUE" and "mpr"; '#' starts a
 * comment. After the script it runs --frames more frames (default 600). Entries --from to --to (hex, default 30 to
 * AF) are watched. PALTRACE_EACH=1 prints every frame a writer writes in, with the effect slots.
 *
 * The core, the disc and the System Card are in the rondoofblood checkout, so build and run with its paths:
 *   cc -O1 -Wall -I ../stuntracefx/tools/toolchains/src/snes9x/libretro -o /tmp/paltrace tools/rondo/paltrace/paltrace.c
 *   /tmp/paltrace --core ../rondoofblood/tools/toolchains/pce/mednafen_pce_libretro.dylib
 *     --cue "../rondoofblood/references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue"
 *     --system ../rondoofblood/build/rondo/system --script SCRIPT [--sav SAVE]
 * The core's write hook does not see ST0/ST1/ST2, so VDC registers are read from "video", not from the writes.
 */
#include <dlfcn.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"

static const char *system_dir;
static unsigned pad;
static unsigned long frames;
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_0RGB1555;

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

/* The last frame as a PPM picture. */
static int shot(const char *path)
{
    FILE *f = fopen(path, "wb");

    if (!f) {
        perror(path);
        return 1;
    }
    fprintf(f, "P6\n%u %u\n255\n", frame_w, frame_h);
    for (unsigned i = 0; i < frame_w * frame_h; i++) {
        uint8_t px[3] = { (uint8_t)(frame_px[i] >> 16), (uint8_t)(frame_px[i] >> 8), (uint8_t)frame_px[i] };

        fwrite(px, 1, 3, f);
    }
    fclose(f);
    return 0;
}
static void audio(int16_t l, int16_t r) { (void)l; (void)r; }
static size_t audio_batch(const int16_t *d, size_t n) { (void)d; return n; }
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
            fprintf(stderr, "paltrace: unknown button %s\n", t);
            exit(2);
        }
        m |= 1u << b[i].id;
    }
    return m;
}

static void (*core_run)(void);
static void *core_lib;
static void *sym(void *lib, const char *name);
static size_t (*core_serialize_size)(void);
static bool (*core_serialize)(void *, size_t);
static bool (*core_unserialize)(const void *, size_t);
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);

/* ---- the colour table's ports: $0402-$0403 the address, $0404-$0405 the data (the high byte's write moves on) ---- */
#define IO_BANK 0xFFu
#define WRITERS 256
#define BASE_RAM_BANK 0xF8u             /* $2000-$3FFF */
#define SCRIPT_SLOTS 12u                /* the effect slots: kinds at $3C00, lists at $3C0C, timers at $3C30 */
#define SLOT_KINDS 0x1C00u
#define SLOT_LISTS 0x1C0Cu
#define SLOT_TIMERS 0x1C30u
static const uint8_t *(*core_bank)(unsigned);
static unsigned watch_from = 0x30, watch_to = 0xAF;

/* ---- the PSG ($0800-$0BFF of the I/O page): a shadow of its registers, for PALTRACE_PSG=FILE (with "record") ----
   Registers by the address's low four bits: 0 the voice selected, 1 the main balance, 2 and 3 the period's low byte and
   high four bits, 4 the voice's control (bit 7 on, bit 6 direct, bits 0-4 the volume), 5 its balance, 6 its waveform's
   next step (taken while the control's bits 7 and 6 are clear; a control write of bit 6 alone sets the step back to 0),
   7 its noise (bit 7 on, bits 0-4 the rate), 8 the LFO's frequency, 9 its control. A snapshot is written as SoundFrameTick
   (69:4366) begins: the state after the last tick and the commands taken since, as tools/rondo/psgcompare reads it. */
#define PSG_VOICES 6
typedef struct PsgVoice { uint8_t control, balance, noise, wave_at; uint16_t period; uint8_t wave[32]; } PsgVoice;
static PsgVoice psg[PSG_VOICES];
static uint8_t psg_select, psg_main, psg_lfo_freq, psg_lfo_ctrl;
static FILE *psg_file;
static uint32_t psg_ticks;
static uint8_t psg_commands[64];
static unsigned psg_command_count;
static uint8_t psg_voices[16][5];       /* ad_play's _BL _BH (start) _AL _AH (length) _DH (rate), as the card is entered */
static unsigned psg_voice_count;

static void psg_write(unsigned reg, uint8_t v)
{
    PsgVoice *p = &psg[psg_select < PSG_VOICES ? psg_select : 0];

    switch (reg) {
    case 0: psg_select = v & 7u; break;
    case 1: psg_main = v; break;
    case 2: p->period = (uint16_t)((p->period & 0xF00u) | v); break;
    case 3: p->period = (uint16_t)((p->period & 0x0FFu) | (v & 0x0Fu) << 8); break;
    case 4:
        if ((v & 0xC0u) == 0x40u)
            p->wave_at = 0;
        p->control = v;
        break;
    case 5: p->balance = v; break;
    case 6:
        if (!(p->control & 0xC0u)) {
            p->wave[p->wave_at] = v & 0x1Fu;
            p->wave_at = (p->wave_at + 1u) & 31u;
        }
        break;
    case 7: p->noise = v; break;
    case 8: psg_lfo_freq = v; break;
    case 9: psg_lfo_ctrl = v; break;
    default: break;
    }
    if (psg_select >= PSG_VOICES)
        psg_select &= 7u;
}

/* One tick's snapshot: "PSGT", the tick, the commands taken (count, bytes), then per voice the level heard (the
   volume, 0 while off), the balance, the period (2 bytes, low first), the noise (bit 7 on, the rate) and the 32 steps;
   then the main balance and the LFO's frequency and control. */
static void psg_snapshot(void)
{
    uint8_t count = (uint8_t)psg_command_count;

    if (!psg_file)
        return;
    fwrite("PSGT", 1, 4, psg_file);
    fwrite(&psg_ticks, 4, 1, psg_file);
    fwrite(&count, 1, 1, psg_file);
    fwrite(psg_commands, 1, count, psg_file);
    count = (uint8_t)psg_voice_count;
    fwrite(&count, 1, 1, psg_file);
    fwrite(psg_voices, 5, count, psg_file);
    for (unsigned k = 0; k < PSG_VOICES; k++) {
        const PsgVoice *p = &psg[k];
        uint8_t b[5] = { (uint8_t)((p->control & 0x80u) ? p->control & 0x1Fu : 0), p->balance, (uint8_t)(p->period & 0xFFu),
                         (uint8_t)(p->period >> 8), (uint8_t)(k >= 4 ? p->noise & 0x9Fu : 0) };

        fwrite(b, 1, 5, psg_file);
        fwrite(p->wave, 1, 32, psg_file);
    }
    fputc(psg_main, psg_file);
    fputc(psg_lfo_freq, psg_file);
    fputc(psg_lfo_ctrl, psg_file);
    psg_ticks++;
    psg_command_count = 0;
    psg_voice_count = 0;
}
static unsigned colour_at;              /* the address the next colour goes to */
static uint16_t shadow[512];            /* every colour as last written (the low byte's write is kept until the high byte's) */
static uint8_t shadow_low;

typedef struct Writer {
    unsigned pc, mpr[5];
    unsigned long first_frame, writes, last_frame;
    unsigned lowest, highest;
} Writer;
static Writer writers[WRITERS];
static int nwriters;

static void note_write(unsigned index)
{
    unsigned pc = core_pc(), mpr[5];
    int i;

    for (unsigned m = 0; m < 5; m++)
        mpr[m] = core_mpr(m + 2);
    for (i = 0; i < nwriters; i++)
        if (writers[i].pc == pc && !memcmp(writers[i].mpr, mpr, sizeof mpr))
            break;
    if (i == nwriters) {
        const uint8_t *ram = core_bank(BASE_RAM_BANK);

        if (nwriters == WRITERS)
            return;
        nwriters++;
        writers[i] = (Writer){ pc, { mpr[0], mpr[1], mpr[2], mpr[3], mpr[4] }, frames, 0, index, index };
        /* the effect slots as this writer first runs: kind, list (script) and timer by slot */
        printf("writer %04X first at frame %lu, entry %03X, stage %02X section %02X; slots (kind/list/timer):", pc, frames, index,
               ram[0x0081], ram[0x0082]);
        for (unsigned s = 0; s < SCRIPT_SLOTS; s++)
            printf(" %X:%02X/%02X/%02X", s, ram[SLOT_KINDS + s], ram[SLOT_LISTS + s], ram[SLOT_TIMERS + s]);
        printf("\n");
    }
    if (getenv("PALTRACE_EACH") && (writers[i].writes == 0 || writers[i].last_frame != frames)) {
        const uint8_t *ram = core_bank(BASE_RAM_BANK);

        /* each frame a writer writes in: where it starts, and the slots */
        printf("frame %lu writer %04X from entry %03X; slots:", frames, pc, index);
        for (unsigned s = 0; s < SCRIPT_SLOTS; s++)
            printf(" %X:%02X/%02X/%02X", s, ram[SLOT_KINDS + s], ram[SLOT_LISTS + s], ram[SLOT_TIMERS + s]);
        printf("\n");
    }
    writers[i].last_frame = frames;
    writers[i].writes++;
    if (index < writers[i].lowest)
        writers[i].lowest = index;
    if (index > writers[i].highest)
        writers[i].highest = index;
}

static void wr_hook(uint32_t phys, uint8_t v)
{
    unsigned bank = phys >> 13, off = phys & 0x1FFFu;
    static long watch = -2;

    if (watch == -2)                    /* PALTRACE_WATCH=ADDR (hex, work RAM $2000-$3FFF): each write to it, with the PC and MPRs */
        watch = getenv("PALTRACE_WATCH") ? strtol(getenv("PALTRACE_WATCH"), NULL, 16) : -1;
    if (watch >= 0 && bank == BASE_RAM_BANK && off == ((unsigned)watch & 0x1FFFu))
        printf("watch frame %lu pc %04X mpr2-6 %02X %02X %02X %02X %02X value %02X\n", frames, core_pc(), core_mpr(2), core_mpr(3),
               core_mpr(4), core_mpr(5), core_mpr(6), v);

    if (bank == IO_BANK && (off & 0x1C00u) == 0 && getenv("PALTRACE_VDC")) {
        static unsigned long seen_frame = ~0ul;  /* the banks mapped as the sprite writer (PCs $8066-$819E) first writes the VDC each frame */
        unsigned pc = core_pc();

        unsigned lo = 0x8066, hi = 0x81A0;
        static unsigned last_addr;

        sscanf(getenv("PALTRACE_VDC"), "%x-%x", &lo, &hi);
        static unsigned mawr, seen_mawr[0x10000 / 32];

        if ((off & 3) == 0)
            last_addr = v;                      /* the register selected */
        else if (last_addr == 0 && (off & 3) == 2)
            mawr = (mawr & 0xFF00u) | v;
        else if (last_addr == 0 && (off & 3) == 3) {
            mawr = (mawr & 0x00FFu) | v << 8;
            if (pc >= lo && pc < hi && !(seen_mawr[mawr >> 5] & 1u << (mawr & 31))) {
                seen_mawr[mawr >> 5] |= 1u << (mawr & 31);
                printf("vdc write address %04X from pc %04X frame %lu\n", mawr, pc, frames);
            }
        }
        if (pc >= lo && pc < hi && seen_frame != frames) {
            seen_frame = frames;
            printf("vdc frame %lu pc %04X reg %02X mpr", frames, pc, last_addr);
            for (unsigned m = 0; m < 8; m++)
                printf(" %02X", core_mpr(m));
            printf("\n");
        }
    }
    if (bank == IO_BANK && (off & 0x1C00u) == 0x0800u) {
        psg_write(off & 0x0Fu, v);
        return;
    }
    if (bank != IO_BANK || (off & 0x1C00u) != 0x0400u)
        return;
    switch (off & 0x07u) {
    case 2: colour_at = (colour_at & 0x100u) | v; break;
    case 3: colour_at = (colour_at & 0x0FFu) | (unsigned)(v & 1u) << 8; break;
    case 4: shadow_low = v; break;
    case 5:
        shadow[colour_at & 0x1FFu] = (uint16_t)(shadow_low | (v & 1u) << 8);
        if (colour_at >= watch_from && colour_at <= watch_to)
            note_write(colour_at);
        colour_at = (colour_at + 1u) & 0x1FFu;
        break;
    default: break;
    }
}

/*
 * The lockstep record ("record FILE"): as each frame's logic begins (FrameInterrupt's full frame, 69:41A1, after the busy
 * check: the last frame's logic and sprite list are done, the point the port's record is taken at), the frame's number, the work RAM ($2000-$3FFF), the SAT (256 words) and
 * the sound calls the game made in it: SoundCommand (69:4393), CdPlayOnce (6A:6F43), CdPlayRepeat (6A:6F4D), AdpcmLoad (6A:6E43)
 * and AdpcmPlayFromDisc (6A:6EEB), each with A at its entry. tools/rondo/lockstep reads it beside the port's.
 */
struct rondo_regs { uint8_t a, x, y, s, p, speed; uint16_t pc; uint8_t mpr[8]; };
static FILE *record_file;
static uint8_t record_events[256][2];
static unsigned record_count;
static void (*core_get_regs)(struct rondo_regs *);

static void record_frame(void);
static uint64_t (*record_clock_fn)(void);      /* rondo_clock, for the record's trailer */
static uint64_t record_last_arm_clock;         /* the master clock at the last execution of $4277 (the write that arms the sprite DMA) */
static int record_arm_seen;

static int record_exec_hook(void)
{
    unsigned pc = core_pc();
    uint8_t kind = 0;
    static int trace_n = -1;
    static unsigned trace_pc[16];

    if (trace_n < 0) {                  /* PALTRACE_PC=A,B,...: at each of these PCs (with the bank at MPR5 given as PALTRACE_PCBANK),
                                           the frame, A, X, Y, P and the X position bytes of object X */
        const char *t = getenv("PALTRACE_PC");

        trace_n = 0;
        while (t && *t && trace_n < 16) {
            trace_pc[trace_n++] = (unsigned)strtoul(t, (char **)&t, 16);
            if (*t == ',')
                t++;
        }
    }
    for (int i = 0; i < trace_n; i++)
        if (pc == trace_pc[i]) {
            struct rondo_regs r;
            const uint8_t *ram = core_bank(BASE_RAM_BANK);

            core_get_regs(&r);
            printf("pc frame %lu pc %04X a %02X x %02X y %02X p %02X mpr5 %02X objx %02X%02X\n", frames, pc, r.a, r.x, r.y, r.p,
                   core_mpr(5), ram[0x0B70 + r.x], ram[0x0BC8 + r.x]);
        }

    static FILE *clock_file;            /* PALTRACE_CLOCK=FILE: the master clock at the sound driver's points (see below) */
    static uint64_t (*core_clock)(void);
    static int clock_init;

    if (!clock_init) {
        clock_init = 1;
        if (getenv("PALTRACE_CLOCK")) {
            clock_file = fopen(getenv("PALTRACE_CLOCK"), "w");
            core_clock = (uint64_t (*)(void))sym(core_lib, "rondo_clock");
        }
    }
    if (clock_file) {                   /* SoundFrameTick, the logic's frame, SoundCommand, ad_play, ad_stat, ad_stop */
        const char *what = (pc == 0x4366u && core_mpr(2) == 0x69u) ? "tick" : (pc == 0x41A1u && core_mpr(2) == 0x69u) ? "logic"
                         : (pc == 0x4393u && core_mpr(2) == 0x69u) ? "command" : pc == 0xE03Cu ? "ad_play" : pc == 0xE045u ? "ad_stat"
                         : pc == 0xE042u ? "ad_stop" : NULL;

        if (what) {
            struct rondo_regs r;

            core_get_regs(&r);
            fprintf(clock_file, "%lu %llu %s %02X\n", frames, (unsigned long long)core_clock(), what, r.a);
        }
    }
    if (pc == 0x4277u && core_mpr(2) == 0x69u && record_file) {
        if (!record_clock_fn)
            record_clock_fn = (uint64_t (*)(void))sym(core_lib, "rondo_clock");
        record_last_arm_clock = record_clock_fn();
        record_arm_seen = 1;
    }
    if (pc == 0x41A1u && core_mpr(2) == 0x69u) {
        record_frame();                 /* FrameInterrupt's full frame begins (INC zFrameBusy): the last frame's logic is done */
        return 0;
    }
    /* An interrupt taken as SoundCommand's first instruction (BIT zSoundBusy, 2 bytes) is fetched calls this hook at $4393
       again after the RTI, with the same registers: one call counted twice. A real call runs $4395 before it can reach $4393
       again, so $4393 is counted only once until $4395 runs. */
    static int sound_entry_open;

    /* SoundFrameTick begins: a driver tick, unless zSoundBusy ($2034) is set: the call returns at once (a tick that began inside the
       tick or the command still running, from a nested frame interrupt; SoundFrameTick, audio/sound_calls.c), no driver frame is run
       and none is a tick of the music. */
    if (pc == 0x4366u && core_mpr(2) == 0x69u && core_bank(BASE_RAM_BANK)[0x34] == 0)
        psg_snapshot();
    /* ad_play ($E03C, the card's JMP): an interrupt taken as the JMP is fetched calls this hook at $E03C again after the RTI.
       A real call runs the JMP's target before it can reach $E03C again (two calls in one frame, with the same arguments, are
       two plays), so $E03C is counted only once until the target runs. */
    static int voice_entry_open;
    static unsigned voice_target;

    if (pc == 0xE03Cu && psg_file && !voice_entry_open) {
        const uint8_t *zp = core_bank(BASE_RAM_BANK);
        const uint8_t *card = core_bank(core_mpr(7));
        uint8_t v[5] = { zp[0xFA], zp[0xFB], zp[0xF8], zp[0xF9], zp[0xFF] };

        voice_target = (unsigned)(card[0x3D] | card[0x3E] << 8);
        voice_entry_open = 1;
        if (psg_voice_count < 16)
            memcpy(psg_voices[psg_voice_count++], v, 5);
    }
    if (voice_entry_open && pc == voice_target)
        voice_entry_open = 0;
    if (pc == 0x4395u && core_mpr(2) == 0x69u)
        sound_entry_open = 0;
    if (pc == 0x4393u && core_mpr(2) == 0x69u) {
        if (sound_entry_open)
            return 0;
        sound_entry_open = 1;
        kind = 1;
        if (psg_command_count < sizeof psg_commands) {
            struct rondo_regs r;

            core_get_regs(&r);
            psg_commands[psg_command_count++] = r.a;
        }
    }
    else if (core_mpr(3) == 0x6Au)
        kind = pc == 0x6F43u ? 2 : pc == 0x6F4Du ? 3 : pc == 0x6E43u ? 4 : pc == 0x6EEBu ? 5 : 0;
    if (kind && record_count < 256) {
        struct rondo_regs r;

        core_get_regs(&r);
        record_events[record_count][0] = kind;
        record_events[record_count][1] = r.a;
        record_count++;
    }
    return 0;
}

static void record_frame(void)
{
    static uint8_t snap[1 << 18];
    uint32_t n = (uint32_t)frames;
    uint8_t count = (uint8_t)record_count;

    ((unsigned (*)(uint8_t *))sym(core_lib, "rondo_video_snapshot"))(snap);
    fwrite("FRAM", 1, 4, record_file);
    fwrite(&n, 4, 1, record_file);
    fwrite(core_bank(BASE_RAM_BANK), 1, 0x2000, record_file);
    fwrite(snap + 131072, 1, 512, record_file);
    fwrite(snap + 0x5000 * 2, 1, 0x2000, record_file);   /* video memory $5000-$5FFF */
    fwrite(snap + 0x7C00 * 2, 1, 0x800, record_file);    /* and $7C00-$7FFF */
    fwrite(&count, 1, 1, record_file);
    fwrite(record_events, 2, record_count, record_file);
    /* The trailer (absent from older records; tools/rondo/lockstep/lockstep.py reads it when the four bytes "SATB" follow the events):
       "SATB", the clock gap from the last $4277 to this interrupt as a uint32 (0xFFFFFFFF if none seen yet; information only), and the 256
       words of video memory at the sprite table's address $1000 (the source of the sprite DMA the game arms with its write to VDC register
       $13, system/interrupt.c:227-229 of the reference; the table is written at $1000 by layer_draw.c:322-327) as they are now, as 512
       bytes, each word low byte first, as the SAT above. */
    {
        uint32_t gap = 0xFFFFFFFFu;

        if (record_arm_seen && record_clock_fn) {
            uint64_t now = record_clock_fn() - record_last_arm_clock;

            gap = now > 0xFFFFFFFEu ? 0xFFFFFFFEu : (uint32_t)now;
        }
        fwrite("SATB", 1, 4, record_file);
        fwrite(&gap, 4, 1, record_file);
        fwrite(snap + 0x1000 * 2, 1, 512, record_file);
    }
    record_count = 0;
}

static void run_frames(unsigned long n)
{
    while (n--) {
        core_run();
        frames++;
        {
            static long from = -2, to;
            static char dir[400];

            if (from == -2) {           /* PALTRACE_SHOTS=DIR,FROM,TO: a PPM of each frame from FROM to TO, DIR/NNNNNN.ppm */
                const char *e = getenv("PALTRACE_SHOTS");

                from = -1;
                if (e && sscanf(e, "%399[^,],%ld,%ld", dir, &from, &to) != 3)
                    from = -1;
            }
            if (from >= 0 && (long)frames >= from && (long)frames <= to) {
                char path[512];

                snprintf(path, sizeof path, "%s/%06lu.ppm", dir, frames);
                (void)shot(path);
            }
        }
    }
}

static int run_script(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];

    if (!f) {
        perror(path);
        return 1;
    }
    while (fgets(line, sizeof line, f)) {
        char cmd[32], a1[512];
        unsigned long n;
        char *hash = strchr(line, '#');

        if (hash)
            *hash = 0;
        if (sscanf(line, "%31s", cmd) != 1)
            continue;
        if (!strcmp(cmd, "record") && sscanf(line, "%*s %511s", a1) == 1) {
            /* "record FILE": from here on, a lockstep record of every frame */
            record_file = fopen(a1, "wb");
            if (!record_file) {
                fprintf(stderr, "paltrace: record %s failed\n", a1);
                return 1;
            }
            core_get_regs = (void (*)(struct rondo_regs *))sym(core_lib, "rondo_get_regs");
            if (getenv("PALTRACE_PSG") && !psg_file && !(psg_file = fopen(getenv("PALTRACE_PSG"), "wb")))
                fprintf(stderr, "paltrace: PALTRACE_PSG %s failed\n", getenv("PALTRACE_PSG"));
            ((void (*)(int (*)(void), void (*)(void)))sym(core_lib, "rondo_set_exec_hook"))(record_exec_hook, NULL);
        } else if (!strcmp(cmd, "input") && sscanf(line, "%*s %511s", a1) == 1) {
            /* "input FILE": lines "N BUTTONS" (N frames with BUTTONS held, as press names them; - for none) */
            FILE *in = fopen(a1, "r");
            char l2[256], b2[128];
            unsigned long k;

            if (!in) {
                fprintf(stderr, "paltrace: input %s failed\n", a1);
                return 1;
            }
            while (fgets(l2, sizeof l2, in))
                if (l2[0] != '#' && sscanf(l2, "%lu %127s", &k, b2) == 2) {
                    pad = strcmp(b2, "-") ? buttons(b2) : 0;
                    run_frames(k);
                }
            pad = 0;
            fclose(in);
        } else if (!strcmp(cmd, "wait") && sscanf(line, "%*s %lu", &n) == 1) {
            pad = 0;
            run_frames(n);
        } else if (!strcmp(cmd, "press") && sscanf(line, "%*s %511s %lu", a1, &n) == 2) {
            pad = buttons(a1);
            run_frames(n);
            pad = 0;
        } else if (!strcmp(cmd, "dump") && sscanf(line, "%*s %lx %511s", &n, a1) == 2) {
            FILE *d = fopen(a1, "wb");          /* "dump BANK FILE": the 8 KB of a physical bank (hex) */

            if (!d || fwrite(core_bank((unsigned)n), 1, 0x2000, d) != 0x2000) {
                fprintf(stderr, "paltrace: dump %s failed\n", a1);
                fclose(f);
                return 1;
            }
            fclose(d);
        } else if (!strcmp(cmd, "pal") && sscanf(line, "%*s %511s", a1) == 1) {
            FILE *d = fopen(a1, "wb");          /* "pal FILE": the 512 colours, little-endian words */

            if (d) { fwrite(shadow, 2, 512, d); fclose(d); }
        } else if (!strcmp(cmd, "ram") && sscanf(line, "%*s %lx %511s", &n, a1) == 2) {
            const uint8_t *ram = core_bank(BASE_RAM_BANK);   /* "ram ADDR LEN": work RAM bytes ($2000-$3FFF), hex */
            unsigned long len = strtoul(a1, NULL, 16);

            printf("ram %04lX:", n);
            for (unsigned long k = 0; k < len && n - 0x2000 + k < 0x2000; k++)
                printf(" %02X", ram[n - 0x2000 + k]);
            printf("\n");
        } else if (!strcmp(cmd, "video") && sscanf(line, "%*s %511s", a1) == 1) {
            static uint8_t snap[1 << 18];       /* "video FILE": VRAM (64K words), the SAT, the colours, the VDC registers */
            unsigned size = ((unsigned (*)(uint8_t *))sym(core_lib, "rondo_video_snapshot"))(snap);
            FILE *d = fopen(a1, "wb");

            if (d) { fwrite(snap, 1, size, d); fclose(d); }
        } else if (!strcmp(cmd, "poke") && sscanf(line, "%*s %lx %511s", &n, a1) == 2) {
            /* "poke ADDR VALUE": a work RAM byte ($2000-$3FFF), hex */
            ((uint8_t *)core_bank(BASE_RAM_BANK))[(n - 0x2000) & 0x1FFF] = (uint8_t)strtoul(a1, NULL, 16);
        } else if (!strcmp(cmd, "bram") && sscanf(line, "%*s %511s", a1) == 1) {
            /* "bram FILE": the backup memory as it is now (the form --sav reads) */
            void *ram = ((void *(*)(unsigned))sym(core_lib, "retro_get_memory_data"))(RETRO_MEMORY_SAVE_RAM);
            size_t size = ((size_t (*)(unsigned))sym(core_lib, "retro_get_memory_size"))(RETRO_MEMORY_SAVE_RAM);
            FILE *d = fopen(a1, "wb");

            if (d && ram) { fwrite(ram, 1, size, d); fclose(d); }
            else if (d) fclose(d);
            printf("paltrace: bram %zu bytes to %s\n", ram ? size : (size_t)0, a1);
        } else if (!strcmp(cmd, "mpr")) {
            for (unsigned m = 0; m < 8; m++)
                printf("mpr%u %02X ", m, core_mpr(m));
            printf("\n");
        } else if (!strcmp(cmd, "shot") && sscanf(line, "%*s %511s", a1) == 1) {
            if (shot(a1)) {
                fclose(f);
                return 1;
            }
        } else if ((!strcmp(cmd, "save") || !strcmp(cmd, "load")) && sscanf(line, "%*s %511s", a1) == 1) {
            size_t size = core_serialize_size();
            void *buf = malloc(size);
            FILE *s = fopen(a1, cmd[0] == 's' ? "wb" : "rb");
            bool ok = buf && s;

            if (ok && cmd[0] == 's')
                ok = core_serialize(buf, size) && fwrite(buf, 1, size, s) == size;
            else if (ok)
                ok = fread(buf, 1, size, s) == size && core_unserialize(buf, size);
            if (s)
                fclose(s);
            free(buf);
            if (!ok) {
                fprintf(stderr, "paltrace: %s %s failed\n", cmd, a1);
                fclose(f);
                return 1;
            }
        } else {
            fprintf(stderr, "paltrace: %s: cannot read: %s", path, line);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static void *sym(void *lib, const char *name)
{
    void *p = dlsym(lib, name);

    if (!p) {
        fprintf(stderr, "paltrace: the core has no %s\n", name);
        exit(1);
    }
    return p;
}

int main(int argc, char **argv)
{
    const char *core = NULL, *cue = NULL, *script = NULL, *sav = NULL;
    unsigned long after = 600;

    for (int i = 1; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--core")) core = argv[i + 1];
        else if (!strcmp(argv[i], "--cue")) cue = argv[i + 1];
        else if (!strcmp(argv[i], "--system")) system_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--script")) script = argv[i + 1];
        else if (!strcmp(argv[i], "--from")) watch_from = (unsigned)strtoul(argv[i + 1], NULL, 16);
        else if (!strcmp(argv[i], "--to")) watch_to = (unsigned)strtoul(argv[i + 1], NULL, 16);
        else if (!strcmp(argv[i], "--frames")) after = strtoul(argv[i + 1], NULL, 10);
        else if (!strcmp(argv[i], "--sav")) sav = argv[i + 1];
        else {
            fprintf(stderr, "paltrace: unknown argument %s\n", argv[i]);
            return 2;
        }
    }
    if (!core || !cue || !system_dir || !script) {
        fprintf(stderr, "usage: paltrace --core LIB --cue CUE --system DIR --script FILE [--from N] [--to N] [--frames N]\n");
        return 2;
    }
    void *lib = dlopen(core, RTLD_NOW | RTLD_LOCAL);

    core_lib = lib;
    if (!lib) {
        fprintf(stderr, "paltrace: %s\n", dlerror());
        return 1;
    }
    ((void (*)(retro_environment_t))sym(lib, "retro_set_environment"))(environment);
    ((void (*)(retro_video_refresh_t))sym(lib, "retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym(lib, "retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym(lib, "retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym(lib, "retro_set_input_poll"))(input_poll);
    ((void (*)(retro_input_state_t))sym(lib, "retro_set_input_state"))(input_state);
    core_run = (void (*)(void))sym(lib, "retro_run");
    core_mpr = (unsigned (*)(unsigned))sym(lib, "rondo_mpr");
    core_pc = (unsigned (*)(void))sym(lib, "rondo_pc");
    core_bank = (const uint8_t *(*)(unsigned))sym(lib, "rondo_bank");
    ((void (*)(void))sym(lib, "retro_init"))();

    struct retro_game_info game = { cue, NULL, 0, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym(lib, "retro_load_game"))(&game)) {
        fprintf(stderr, "paltrace: the core refused %s\n", cue);
        return 1;
    }
    ((void (*)(unsigned, unsigned))sym(lib, "retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    ((void (*)(void *, void *, void *))sym(lib, "rondo_set_hooks"))(NULL, (void *)wr_hook, NULL);
    core_serialize_size = (size_t (*)(void))sym(lib, "retro_serialize_size");
    core_serialize = (bool (*)(void *, size_t))sym(lib, "retro_serialize");
    core_unserialize = (bool (*)(const void *, size_t))sym(lib, "retro_unserialize");
    if (sav) {                          /* the backup memory, as a frontend loads a save before the first frame */
        void *ram = ((void *(*)(unsigned))sym(lib, "retro_get_memory_data"))(RETRO_MEMORY_SAVE_RAM);
        size_t size = ((size_t (*)(unsigned))sym(lib, "retro_get_memory_size"))(RETRO_MEMORY_SAVE_RAM);
        FILE *s = fopen(sav, "rb");
        size_t got = 0;

        if (ram && s)
            got = fread(ram, 1, size, s);
        if (s)
            fclose(s);
        if (!ram || got == 0) {
            fprintf(stderr, "paltrace: %s: the save could not be loaded (backup memory %zu bytes)\n", sav, size);
            return 1;
        }
        printf("paltrace: %zu bytes of backup memory from %s\n", got, sav);
    }

    if (run_script(script))
        return 2;
    pad = 0;
    run_frames(after);

    printf("paltrace: %lu frames; colours %03X to %03X written by %d writers\n", frames, watch_from, watch_to, nwriters);
    for (int i = 0; i < nwriters; i++)
        printf("pc %04X  mpr2-6 %02X %02X %02X %02X %02X  first frame %lu  entries %03X-%03X  writes %lu\n", writers[i].pc,
               writers[i].mpr[0], writers[i].mpr[1], writers[i].mpr[2], writers[i].mpr[3], writers[i].mpr[4],
               writers[i].first_frame, writers[i].lowest, writers[i].highest, writers[i].writes);
    if (record_file)
        fclose(record_file);
    if (psg_file)
        fclose(psg_file);
    ((void (*)(void))sym(lib, "retro_unload_game"))();
    ((void (*)(void))sym(lib, "retro_deinit"))();
    return 0;
}
