/*
 * rondoplay: the original game in the patched Beetle PCE (Mednafen) core, played and recorded, then replayed to see
 * which routines the game runs and the machine's state as each starts.
 *
 *   rondoplay play   DIR [--sav FILE]          play and record the run into the directory DIR: the pads, and the game as
 *                     it was played (its trace, terrain reads and keyframes, written live; "A run being recorded" below)
 *   rondoplay trace  REC --out TRACE.gz --input INPUT   replay REC with nothing shown, and write by logic frame (the frames
 *                     whose logic runs: FrameInterrupt with zFrameBusy clear) the pads the game read (INPUT: the pad as the
 *                     frame's BIOS pad read returns, 69:4246) and the traced fields as each one's logic ends (TRACE.gz);
 *                     formats and fields: tests/rondo/runs; with --terrain TERRAIN.gz also every terrain read the logic makes
 *                     (the point, the map place it read, the attribute found), for a port's terrain check, and with
 *                     --keys KEYS.gz the keyframes
 *   rondoplay replay REC --entries FILE --out DIR [--keep N] [--frames 1]   replay REC with nothing shown, and write to DIR:
 *       entered.tsv   each filed routine the game entered: its index (equiv.py's), how often, the first frame
 *       snap/I_K.s    the machine as routine I began the Kth time (K < N, default 2): the CPU's registers and MPRs, and
 *                     every RAM bank (work RAM and $68-$87) by the hash of its contents (the format is equiv.py's)
 *       banks/H.z     each RAM bank's contents met, once, zlib-compressed, under its hash
 *       pcs.bin       every place an instruction ran: 256 banks x 64 KB of run addresses, one bit each
 *       frames/F.s    (--frames 1) the machine as interrupt F began (69:418B, past the video status read), for each that ran a
 *                     routine seen in fewer than 5 such before; frames.tsv: each such interrupt and the routines run until the next
 *
 * A recording (REC, pads.rec in a run's directory) is the pad's buttons and the invincibility for every frame from power-on
 * (and the backup memory the game started with). `trace` and `replay` replay it from power-on; that is the game played only as
 * far as the core gives the same game again, which a run made over sittings resumed from saved states need not be (two runs of
 * 2026-12-09 left the game played in stages 4 and 5). So `play` writes the game itself as it is played, and the runs check
 * ports against that, not against a replay.
 *
 * Keys: the arrows, X (I), Z (II), Right Shift (Select), Return (Run); 9 turns the player's invincibility on and off
 * (as the patched ares does: the player's hit byte, $33B0, cleared as FrameInterrupt's full frame begins at 69:41A1);
 * Tab held runs as fast as it can; Escape (or closing the window) saves and quits.
 *
 * Build (from the rondoofblood checkout):
 *   cc -O2 -Wall -I tools/toolchains/src/pce/libretro-common/include -I tests/rondo/runs/trace $(sdl2-config --cflags) \
 *      -o build/rondo/play/rondoplay tools/rondo/play/rondoplay.c $(sdl2-config --libs) -lz
 * The core is tools/toolchains/pce/mednafen_pce_libretro.dylib; the System Card is in build/rondo/system.
 */
#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <SDL.h>
#include <zlib.h>
#include "libretro.h"
#include "rondo_trace.h"                    /* tests/rondo/runs/trace: the runs' input and trace formats */

#define CORE "tools/toolchains/pce/mednafen_pce_libretro.dylib"
#define SYSTEM "build/rondo/system"
#define CUE "references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue"
#define MAGIC "RONDOREC1\n"
#define INVINCIBLE 0x8000u                  /* a frame's flag beside the joypad's buttons (ids 0-15) */

struct rondo_regs { uint8_t a, x, y, s, p, speed; uint16_t pc; uint8_t mpr[8]; };

static void *lib;
static void (*core_run)(void);
static unsigned (*core_mpr)(unsigned);
static unsigned (*core_pc)(void);
static const uint8_t *(*core_bank)(unsigned);
static void (*core_write)(unsigned, uint8_t);
static void (*core_get_regs)(struct rondo_regs *);
static size_t (*core_serialize_size)(void);
static bool (*core_serialize)(void *, size_t);
static bool (*core_unserialize)(const void *, size_t);
static enum retro_pixel_format pixfmt = RETRO_PIXEL_FORMAT_RGB565;
static uint16_t pad;                       /* this frame's buttons, as the core asks for them */
static bool invincible;
static unsigned long frame_no;

static void *sym(const char *name)
{
    void *p = dlsym(lib, name);

    if (!p) {
        fprintf(stderr, "rondoplay: the core has no %s\n", name);
        exit(1);
    }
    return p;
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
        *(const char **)data = SYSTEM;
        return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        ((struct retro_log_callback *)data)->log = core_log;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        pixfmt = *(enum retro_pixel_format *)data;
        return pixfmt == RETRO_PIXEL_FORMAT_XRGB8888 || pixfmt == RETRO_PIXEL_FORMAT_RGB565;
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

/* ---------------------------------------------------------------- video and sound (play only) */

static bool showing;
static uint32_t px[1024 * 512];
static unsigned px_w = 256, px_h = 240;
static SDL_AudioDeviceID audio_dev;

static void video(const void *data, unsigned w, unsigned h, size_t pitch)
{
    if (!data || !showing)
        return;
    if (w > 1024) w = 1024;
    if (h > 512) h = 512;
    for (unsigned y = 0; y < h; y++) {
        const uint8_t *row = (const uint8_t *)data + y * pitch;

        if (pixfmt == RETRO_PIXEL_FORMAT_XRGB8888) {   /* rows 1024 pixels apart, as the texture is uploaded */
            memcpy(px + y * 1024, row, w * 4);
            continue;
        }
        for (unsigned x = 0; x < w; x++) {
            uint16_t c = ((const uint16_t *)row)[x];
            uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;

            px[y * 1024 + x] = 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
        }
    }
    px_w = w;
    px_h = h;
}

static void audio(int16_t l, int16_t r)
{
    int16_t s[2] = { l, r };

    if (showing && audio_dev)
        SDL_QueueAudio(audio_dev, s, sizeof s);
}

static size_t audio_batch(const int16_t *data, size_t frames)
{
    if (showing && audio_dev)
        SDL_QueueAudio(audio_dev, data, (Uint32)(frames * 4));
    return frames;
}

static void input_poll(void)
{
}

static int16_t input_state(unsigned port, unsigned device, unsigned index, unsigned id)
{
    (void)index;
    if (port != 0 || device != RETRO_DEVICE_JOYPAD || id > 15)
        return 0;
    return (pad >> id) & 1;
}

/* ---------------------------------------------------------------- the instruction hook */

/* The invincibility: the player's hit byte cleared as FrameInterrupt's full frame begins, as the patched ares does. */
static void invincibility(unsigned pc)
{
    if (invincible && pc == 0x41A1 && core_mpr(2) == 0x69)
        core_write(0x33B0, 0x00);
}

/* replay: the routines to watch, by bank and run address */
typedef struct { uint8_t bank; uint16_t run; uint32_t index; uint8_t n; uint8_t bytes[8]; uint32_t disc; } Entry;
static uint8_t *disc_img;                  /* the data track, to tell which overlay's copy is loaded */
static size_t disc_len;
static Entry *entries;
static unsigned nentries;
static uint8_t *is_entry;                  /* bank x run address: some filed routine starts there (a bit each) */
static uint8_t *pcs;                       /* bank x run address: an instruction ran there */
static uint32_t *hits;                     /* by equiv.py's routine index */
/* --frames: the machine as each frame began (69:418B in FrameInterrupt, just past its read of the video chip's status,
   which is in A: a checker cannot know it), for the interrupts that run the frame's logic ($2033 clear), written for the frames that ran a routine
   seen in fewer than FRAME_KEEP frames before, with the routines each ran (frames.tsv) */
#define FRAME_KEEP 5
static bool frames_mode;
static uint8_t frame_banks[34][8192], frame_bank_id[34];
static unsigned frame_nbanks;
static struct rondo_regs frame_regs;
static bool frame_open, frame_needed;
static uint32_t *frame_uses, *frame_list;
static unsigned frame_count;
static unsigned long frame_start_no, frames_written, frame_seq;
static FILE *frames_tsv;
static uint32_t *refused;                  /* entries whose best copy matched the bank too little to be credited */
static uint8_t *refused_best;              /* the best match those had, of 256 sampled bytes (255 for 255 or 256) */
static unsigned long *first_frame;
static uint32_t nroutines;
static unsigned keep = 2;
static const char *out_dir;
static unsigned long snapshots;

static int cmp_entry(const void *a, const void *b)
{
    const Entry *x = a, *y = b;
    uint32_t kx = (uint32_t)x->bank << 16 | x->run, ky = (uint32_t)y->bank << 16 | y->run;

    return kx < ky ? -1 : kx > ky;
}

/* A bank's 8 KB stored once under its contents' hash (DIR/banks/HASH.z); returns the hash. */
static uint64_t store_bank(const uint8_t *bytes)
{
    static uint8_t packed[8192 + 1024];
    uint64_t h = 1469598103934665603ull;
    char path[1024];
    struct stat st;
    uLongf len = sizeof packed;
    FILE *f;

    for (unsigned i = 0; i < 8192; i++)
        h = (h ^ bytes[i]) * 1099511628211ull;
    snprintf(path, sizeof path, "%s/banks/%016llx.z", out_dir, (unsigned long long)h);
    if (stat(path, &st) == 0)
        return h;
    if (compress2(packed, &len, bytes, 8192, 6) != Z_OK)
        return h;
    f = fopen(path, "wb");
    if (f) {
        fwrite(packed, 1, len, f);
        fclose(f);
    }
    return h;
}

/* The machine as a routine begins: the registers and MPRs, and every RAM bank (work RAM $F8 and the CD and Super System
   Card RAM, $68-$87) by the hash it is stored under. */
static void snapshot(uint32_t index, unsigned k)
{
    uint8_t raw[25 + 33 * 9];
    struct rondo_regs r;
    size_t n = 0;
    char path[1024];
    FILE *f;
    unsigned nb = 0;

    core_get_regs(&r);
    raw[n++] = r.a; raw[n++] = r.x; raw[n++] = r.y; raw[n++] = r.s; raw[n++] = r.p; raw[n++] = r.speed;
    raw[n++] = (uint8_t)r.pc; raw[n++] = (uint8_t)(r.pc >> 8);
    memcpy(raw + n, r.mpr, 8); n += 8;
    raw[n++] = (uint8_t)frame_no; raw[n++] = (uint8_t)(frame_no >> 8); raw[n++] = (uint8_t)(frame_no >> 16);
    raw[n++] = (uint8_t)(frame_no >> 24);
    raw[n++] = 0; raw[n++] = 0; raw[n++] = 0; raw[n++] = 0;
    n++;                                    /* the count, below */
    for (unsigned b = 0x68; b <= 0xF8; b = b == 0x87 ? 0xF8 : b + 1) {
        const uint8_t *mem = core_bank(b);
        uint64_t h;

        if (!mem)
            continue;
        h = store_bank(mem);
        raw[n++] = (uint8_t)b;
        for (int i = 0; i < 8; i++)
            raw[n++] = (uint8_t)(h >> (8 * i));
        nb++;
        if (b == 0xF8)
            break;
    }
    raw[24] = (uint8_t)nb;
    snprintf(path, sizeof path, "%s/snap/%u_%u.s", out_dir, index, k);
    f = fopen(path, "wb");
    if (!f)
        return;
    fwrite(raw, 1, n, f);
    fclose(f);
    snapshots++;
}

static void frame_close(void)
{
    uint8_t raw[25 + 34 * 9];
    size_t n = 0;
    char path[1024];
    FILE *f;

    if (!frame_open || !frame_needed)
        return;
    raw[n++] = frame_regs.a; raw[n++] = frame_regs.x; raw[n++] = frame_regs.y; raw[n++] = frame_regs.s;
    raw[n++] = frame_regs.p; raw[n++] = frame_regs.speed;
    raw[n++] = (uint8_t)frame_regs.pc; raw[n++] = (uint8_t)(frame_regs.pc >> 8);
    memcpy(raw + n, frame_regs.mpr, 8); n += 8;
    for (int i = 0; i < 4; i++) raw[n++] = (uint8_t)(frame_start_no >> (8 * i));   /* the video frame; the file is the interrupt's number */
    raw[n++] = 0; raw[n++] = 0; raw[n++] = 0; raw[n++] = 0;
    raw[n++] = (uint8_t)frame_nbanks;
    for (unsigned b = 0; b < frame_nbanks; b++) {
        uint64_t h = store_bank(frame_banks[b]);

        raw[n++] = frame_bank_id[b];
        for (int i = 0; i < 8; i++) raw[n++] = (uint8_t)(h >> (8 * i));
    }
    snprintf(path, sizeof path, "%s/frames/%lu.s", out_dir, frame_seq);
    f = fopen(path, "wb");
    if (f) {
        fwrite(raw, 1, n, f);
        fclose(f);
    }
    fprintf(frames_tsv, "%lu", frame_seq);
    for (unsigned i = 0; i < frame_count; i++)
        fprintf(frames_tsv, " %u", frame_list[i]);
    fprintf(frames_tsv, "\n");
    frames_written++;
}

static void frame_open_now(void)
{
    frame_close();
    core_get_regs(&frame_regs);
    frame_nbanks = 0;
    for (unsigned b = 0x68; b <= 0xF8; b = b == 0x87 ? 0xF8 : b + 1) {
        const uint8_t *mem = core_bank(b);

        if (mem) {
            frame_bank_id[frame_nbanks] = (uint8_t)b;
            memcpy(frame_banks[frame_nbanks++], mem, 8192);
        }
        if (b == 0xF8)
            break;
    }
    frame_open = true;
    frame_seq++;
    frame_needed = false;
    frame_count = 0;
    frame_start_no = frame_no;
}

static void frame_entered(uint32_t index)
{
    if (!frame_open || frame_uses[index] >= FRAME_KEEP)
        return;
    for (unsigned i = 0; i < frame_count; i++)
        if (frame_list[i] == index)
            return;
    frame_uses[index]++;
    frame_list[frame_count++] = index;
    frame_needed = true;
}

/* trace: the logic frame under way (its pad), the pads so far, and the trace being written */
static bool trace_mode, logic_open;
static uint16_t logic_pad, *logic_pads;
static size_t nlogic, logic_cap;
static gzFile trace_gz;
static const char *trace_input;
static const uint16_t trace_places[RT_COUNT][2] = RT_ORIGINAL_PLACES;

/* Keyframes: the game's memory as a logic frame begins, at each logic frame whose game mode, sub-mode or stage differs from the
   last logic frame's start (zGameMode $2030, zGameSubMode $2031, zStage $2081): the boot, the logo, the menus, each scene, each
   stage load and its sections. A port starts from a keyframe by taking the game's state from it (tests/rondo/runs/README.md).
   "RONDOKEYS1\n", then a record a keyframe, little-endian: u32 the logic frame about to run, u64 the video frame, the eight MPRs,
   the 8 KB of each bank MPR1 to MPR6 map ($2000-$DFFF: work RAM, the kernel's and the overlays' RAM), u32 the backup memory's length
   and its bytes. */
#define KEY_BANKS 6
static gzFile keys_gz;
static const char *keys_out;            /* trace --keys: the keyframes of a replay */
static uint8_t key_last[3];
static bool key_have;
static uint8_t *bram;
static size_t bram_len;

static void put_le(uint8_t *b, uint64_t v, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        b[i] = (uint8_t)(v >> (8 * i));
}

static void keyframe(const uint8_t *work)
{
    const uint8_t now[3] = { work[0x30], work[0x31], work[0x81] };
    static const uint8_t none[8192];
    uint8_t head[4 + 8 + 8], len[4];

    if (key_have && memcmp(now, key_last, sizeof now) == 0)
        return;
    memcpy(key_last, now, sizeof now);
    key_have = true;
    put_le(head, nlogic, 4);
    put_le(head + 4, frame_no, 8);
    for (unsigned m = 0; m < 8; m++)
        head[12 + m] = (uint8_t)core_mpr(m);
    gzwrite(keys_gz, head, sizeof head);
    for (unsigned m = 1; m <= KEY_BANKS; m++) {
        const uint8_t *b = core_bank(core_mpr(m));

        gzwrite(keys_gz, b ? b : none, 8192);
    }
    put_le(len, bram_len, 4);
    gzwrite(keys_gz, len, 4);
    if (bram_len)
        gzwrite(keys_gz, bram, (unsigned)bram_len);
}

/* The pad as the game's port gives it (Beetle's map of the libretro buttons): bit 0 I, 1 II, 2 Select, 3 Run, 4 Up,
   5 Right, 6 Down, 7 Left. */
static uint16_t pce_pad(uint16_t buttons)
{
    static const int id[8] = { RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_SELECT,
                               RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_RIGHT,
                               RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT };
    uint16_t out = 0;

    for (int i = 0; i < 8; i++)
        if (buttons >> id[i] & 1)
            out |= (uint16_t)(1 << i);
    return out;
}

static void trace_hook(unsigned pc)
{
    const uint8_t *work;

    if (core_mpr(2) != 0x69 || (pc != 0x418B && pc != 0x4246 && pc != 0x4279) || !(work = core_bank(0xF8)))
        return;
    if (pc == 0x418B) {                    /* FrameInterrupt past its video status read: the logic runs if not busy */
        if (work[0x33] == 0) {
            logic_open = true;
            logic_pad = (uint16_t)(pce_pad(pad) | (invincible ? RONDO_NO_DAMAGE : 0));
            if (keys_gz)
                keyframe(work);
        }
        return;
    }
    if (pc == 0x4246) {                    /* 69:4246, past the frame's JSR BiosExJoysns: the pad the logic reads */
        /* The frame's video, overlay entries and sound tick come before the read, and can run past the end of the core's
           video frame: the read then gives the next frame's pad. The pad is taken here, as the game read it: the byte the
           read left in BiosPadState ($2228), not the libretro buttons, which the core changes on the way to the port (with
           pce_up_down_allowed off, its default, opposite directions held together read as neither). */
        if (logic_open)
            logic_pad = (uint16_t)((logic_pad & RONDO_NO_DAMAGE) | work[0x2228 - 0x2000]);
        return;
    }
    if (!logic_open)                       /* 69:4279, STZ zFrameBusy: this logic frame's end */
        return;
    logic_open = false;
    {
        uint8_t rec[6 + 2 * RT_COUNT];
        uint32_t n = (uint32_t)nlogic;

        rec[0] = (uint8_t)n; rec[1] = (uint8_t)(n >> 8); rec[2] = (uint8_t)(n >> 16); rec[3] = (uint8_t)(n >> 24);
        rec[4] = (uint8_t)logic_pad; rec[5] = (uint8_t)(logic_pad >> 8);
        for (unsigned i = 0; i < RT_COUNT; i++) {
            uint16_t v = work[trace_places[i][0] - 0x2000];

            if (trace_places[i][1])
                v = (uint16_t)(v << 8 | work[trace_places[i][1] - 0x2000]);
            rec[6 + 2 * i] = (uint8_t)v;
            rec[7 + 2 * i] = (uint8_t)(v >> 8);
        }
        gzwrite(trace_gz, rec, sizeof rec);
    }
    if (nlogic >= logic_cap) {               /* (a sitting that goes on from a state starts at its logic frame) */
        while (nlogic >= logic_cap)
            logic_cap = logic_cap ? logic_cap * 2 : 65536;
        logic_pads = realloc(logic_pads, logic_cap * sizeof *logic_pads);
    }
    logic_pads[nlogic++] = logic_pad;
}

/* trace --terrain: every read of the stage's terrain the logic makes (TerrainTileRead, 050F:67F, and its copies at other places in
   other overlays, which have the same bytes): the logic frame, the point (zTemp00-03 as it enters, screen-relative), the place of the
   picture's 64 by 64 map it read (its VRAM word address) and the attribute it found (0 for a tile whose page has none), each read
   one record of TERRAIN_RECORD bytes, little-endian: u32 frame, i16 x, i16 y, u16 address, u8 attribute. A port reads its own
   terrain and uses these to show where the original's map ring answered otherwise (docs/rondo/native/DEPARTURES.md). */
#define TERRAIN_RECORD 11
static gzFile terrain_gz;
static const char *terrain_out;
static const uint8_t terrain_head[8] = { 0xA5, 0x00, 0x18, 0x6D, 0x08, 0x3E, 0x85, 0x04 };   /* its first instructions */
static const uint8_t terrain_read_at[3] = { 0xAD, 0x02, 0x00 };                              /* +92: the VRAM read */
#define TERRAIN_AT_ADDRESS 92u          /* LDA $0002: zTemp05 and zTemp07 hold the word address it set */
#define TERRAIN_AT_ATTRIBUTE 126u       /* the BMI after LDA (zTemp08) at +124: A the attribute */
#define TERRAIN_AT_EMPTY 129u           /* LDA #0: the tile's page has none */
static unsigned terrain_base;           /* the read under way: where its code starts (bank << 16 | pc), or 0 */
static uint8_t terrain_rec[TERRAIN_RECORD];

static int code_at(unsigned pc, const uint8_t *bytes, unsigned n)
{
    const uint8_t *mem = core_bank(core_mpr(pc >> 13));

    return mem && (pc & 0x1FFF) + n <= 0x2000 && memcmp(mem + (pc & 0x1FFF), bytes, n) == 0;
}

static void terrain_hook(unsigned pc)
{
    const uint8_t *work = core_bank(0xF8);
    unsigned key = core_mpr(pc >> 13) << 16 | pc;

    if (!work)
        return;
    if (terrain_base == 0 || key < terrain_base || key > terrain_base + TERRAIN_AT_EMPTY) {
        if (!logic_open || !code_at(pc, terrain_head, sizeof terrain_head)
            || !code_at((pc + TERRAIN_AT_ADDRESS) & 0xFFFF, terrain_read_at, sizeof terrain_read_at))
            return;
        terrain_base = key;
        uint32_t n = (uint32_t)nlogic;
        terrain_rec[0] = (uint8_t)n; terrain_rec[1] = (uint8_t)(n >> 8); terrain_rec[2] = (uint8_t)(n >> 16);
        terrain_rec[3] = (uint8_t)(n >> 24);
        memcpy(terrain_rec + 4, work, 4);   /* zTemp00-03: x, y */
        return;
    }
    if (key == terrain_base + TERRAIN_AT_ADDRESS) {
        terrain_rec[8] = work[5];
        terrain_rec[9] = work[7];
        return;
    }
    if (key == terrain_base + TERRAIN_AT_ATTRIBUTE || key == terrain_base + TERRAIN_AT_EMPTY) {
        struct rondo_regs r;

        core_get_regs(&r);
        terrain_rec[10] = key == terrain_base + TERRAIN_AT_EMPTY ? 0 : r.a;
        gzwrite(terrain_gz, terrain_rec, TERRAIN_RECORD);
        terrain_base = 0;
    }
}

static int exec_hook(void)
{
    unsigned pc = core_pc();

    invincibility(pc);
    if (trace_mode) {
        if (terrain_gz)
            terrain_hook(pc);
        trace_hook(pc);
        return 0;
    }
    if (frames_mode && pc == 0x418B && core_mpr(2) == 0x69) {   /* just past FrameInterrupt's read of the video status, A */
        const uint8_t *work = core_bank(0xF8);

        /* $2033 set: the last frame's logic is still running (this interrupt came inside it, and does no more than the
           little at 69:4298); what runs after its RTI is that frame's, so it stays open */
        if (work && work[0x33] == 0)
            frame_open_now();
    }
    if (pcs) {
        unsigned bank = core_mpr(pc >> 13);
        uint32_t key = bank << 16 | pc;

        pcs[key >> 3] |= (uint8_t)(1 << (key & 7));
        if (is_entry[key >> 3] >> (key & 7) & 1) {
            Entry probe = { (uint8_t)bank, (uint16_t)pc, 0, 0, { 0 }, 0 };
            Entry *e = bsearch(&probe, entries, nentries, sizeof *e, cmp_entry);
            const uint8_t *mem = core_bank(bank);

            Entry *best = NULL;
            int best_score = -1;

            while (e > entries && cmp_entry(e - 1, &probe) == 0)
                e--;
            /* Of the filed copies at this place whose bytes are there, the one whose stretch of the disc the bank holds
               most of (sampled): the overlay that is loaded, not another with the same routine at the same place. */
            for (; e && e < entries + nentries && cmp_entry(e, &probe) == 0; e++) {
                unsigned n = e->n < 0x2000 - (pc & 0x1FFF) ? e->n : 0x2000 - (pc & 0x1FFF);   /* within its bank */
                int score = 0;
                long base;

                if (!mem || memcmp(mem + (pc & 0x1FFF), e->bytes, n) != 0)
                    continue;                  /* another overlay's routine at the same place */
                base = (long)e->disc - (long)(pc & 0x1FFF);
                for (unsigned a = 0; a < 0x2000; a += 32)
                    if (base + (long)a >= 0 && (size_t)(base + a) < disc_len && disc_img[base + a] == mem[a])
                        score++;
                if (score > best_score) {
                    best_score = score;
                    best = e;
                }
            }
            if (best && best_score < 250 && best->index < nroutines) {
                refused[best->index]++;
                if (best_score > refused_best[best->index])
                    refused_best[best->index] = (uint8_t)(best_score > 255 ? 255 : best_score);
            }
            if (best && best_score >= 250 && best->index < nroutines) {   /* that copy really loaded: all but a few sampled bytes (what the game writes into the bank) */
                if (frames_mode)
                    frame_entered(best->index);
                if (hits[best->index]++ == 0)
                    first_frame[best->index] = frame_no;
                if (hits[best->index] <= keep)
                    snapshot(best->index, hits[best->index] - 1);
            }
        }
    }
    return 0;
}

/* ---------------------------------------------------------------- start, recordings */

static void start_core(const char *sav, uint8_t **sav_bytes, size_t *sav_len)
{
    lib = dlopen(CORE, RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        fprintf(stderr, "rondoplay: %s\n", dlerror());
        exit(1);
    }
    ((void (*)(retro_environment_t))sym("retro_set_environment"))(environment);
    ((void (*)(retro_video_refresh_t))sym("retro_set_video_refresh"))(video);
    ((void (*)(retro_audio_sample_t))sym("retro_set_audio_sample"))(audio);
    ((void (*)(retro_audio_sample_batch_t))sym("retro_set_audio_sample_batch"))(audio_batch);
    ((void (*)(retro_input_poll_t))sym("retro_set_input_poll"))(input_poll);
    ((void (*)(retro_input_state_t))sym("retro_set_input_state"))(input_state);
    core_run = (void (*)(void))sym("retro_run");
    core_mpr = (unsigned (*)(unsigned))sym("rondo_mpr");
    core_pc = (unsigned (*)(void))sym("rondo_pc");
    core_bank = (const uint8_t *(*)(unsigned))sym("rondo_bank");
    core_write = (void (*)(unsigned, uint8_t))sym("rondo_write");
    core_get_regs = (void (*)(struct rondo_regs *))sym("rondo_get_regs");
    core_serialize_size = (size_t (*)(void))sym("retro_serialize_size");
    core_serialize = (bool (*)(void *, size_t))sym("retro_serialize");
    core_unserialize = (bool (*)(const void *, size_t))sym("retro_unserialize");
    ((void (*)(void))sym("retro_init"))();
    struct retro_game_info game = { CUE, NULL, 0, NULL };
    if (!((bool (*)(const struct retro_game_info *))sym("retro_load_game"))(&game)) {
        fprintf(stderr, "rondoplay: the core refused the disc (run from the rondoofblood checkout)\n");
        exit(1);
    }
    ((void (*)(unsigned, unsigned))sym("retro_set_controller_port_device"))(0, RETRO_DEVICE_JOYPAD);
    ((void (*)(int (*)(void), void (*)(void)))sym("rondo_set_exec_hook"))(exec_hook, NULL);
    {
        uint8_t *ram = ((void *(*)(unsigned))sym("retro_get_memory_data"))(RETRO_MEMORY_SAVE_RAM);
        size_t size = ((size_t (*)(unsigned))sym("retro_get_memory_size"))(RETRO_MEMORY_SAVE_RAM);

        if (sav) {                          /* a save given now: read it, and it goes into the recording */
            FILE *s = fopen(sav, "rb");

            *sav_bytes = calloc(1, size ? size : 1);
            *sav_len = s ? fread(*sav_bytes, 1, size, s) : 0;
            if (s)
                fclose(s);
            if (!*sav_len) {
                fprintf(stderr, "rondoplay: %s: no backup memory read\n", sav);
                exit(1);
            }
        }
        if (ram && *sav_bytes)
            memcpy(ram, *sav_bytes, *sav_len < size ? *sav_len : size);
        bram = ram;
        bram_len = ram ? size : 0;
    }
}

/* A recording: MAGIC, the backup memory's length (u32) and bytes, then a u16 for each frame. */
typedef struct { uint8_t *sav; size_t sav_len; uint16_t *frames; size_t n, cap; } Rec;

static int read_rec(const char *path, Rec *rec)
{
    FILE *f = fopen(path, "rb");
    char magic[sizeof MAGIC - 1];
    uint8_t len[4];

    if (!f)
        return 0;
    if (fread(magic, 1, sizeof magic, f) != sizeof magic || memcmp(magic, MAGIC, sizeof magic) ||
        fread(len, 1, 4, f) != 4) {
        fprintf(stderr, "rondoplay: %s is not a recording\n", path);
        exit(1);
    }
    rec->sav_len = (size_t)len[0] | (size_t)len[1] << 8 | (size_t)len[2] << 16 | (size_t)len[3] << 24;
    rec->sav = rec->sav_len ? malloc(rec->sav_len) : NULL;
    if (rec->sav_len && fread(rec->sav, 1, rec->sav_len, f) != rec->sav_len)
        exit(1);
    uint8_t b[2];
    while (fread(b, 1, 2, f) == 2) {
        if (rec->n == rec->cap)
            rec->frames = realloc(rec->frames, (rec->cap = rec->cap ? rec->cap * 2 : 65536) * sizeof *rec->frames);
        rec->frames[rec->n++] = (uint16_t)(b[0] | b[1] << 8);
    }
    fclose(f);
    return 1;
}

static void write_rec_head(const char *path, const Rec *rec)
{
    FILE *f = fopen(path, "wb");
    uint8_t len[4] = { (uint8_t)rec->sav_len, (uint8_t)(rec->sav_len >> 8), (uint8_t)(rec->sav_len >> 16),
                       (uint8_t)(rec->sav_len >> 24) };

    if (!f) {
        perror(path);
        exit(1);
    }
    fwrite(MAGIC, 1, sizeof MAGIC - 1, f);
    fwrite(len, 1, 4, f);
    if (rec->sav_len)
        fwrite(rec->sav, 1, rec->sav_len, f);
    fclose(f);
}

static void run_frame(uint16_t frame)
{
    pad = frame & 0x7FFF;
    invincible = (frame & INVINCIBLE) != 0;
    core_run();
    frame_no++;
}

/* ---------------------------------------------------------------- play */

static uint16_t keys_to_pad(void)
{
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    uint16_t p = 0;

    if (k[SDL_SCANCODE_UP]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_UP;
    if (k[SDL_SCANCODE_DOWN]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_DOWN;
    if (k[SDL_SCANCODE_LEFT]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_LEFT;
    if (k[SDL_SCANCODE_RIGHT]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_RIGHT;
    if (k[SDL_SCANCODE_X]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_A;          /* I */
    if (k[SDL_SCANCODE_Z]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_B;          /* II */
    if (k[SDL_SCANCODE_RSHIFT] || k[SDL_SCANCODE_LSHIFT]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_SELECT;
    if (k[SDL_SCANCODE_RETURN]) p |= 1 << RETRO_DEVICE_ID_JOYPAD_START;  /* Run */
    return p;
}

/* A run being recorded is a directory (tests/rondo/runs/NAME): what the game did as it was played, written as it is played.
 *   pads.rec     the pad and the invincibility for every video frame (a recording, as `trace` and `replay` read it)
 *   trace.gz     the trace by logic frame (rondo_trace.h), each logic frame's pad the one the game read
 *   terrain.gz   every terrain read the logic made (trace --terrain's form)
 *   keys.gz      the keyframes (above)
 *   state        the core and the recorder as the last sitting stopped (not stored: the next sitting goes on from it)
 * A sitting goes on from `state`, and the files are cut back to where it was saved, so a run made in many sittings is one game:
 * the one played, whether or not the core would replay it from power-on the same way. The gzip files take a member a stretch
 * (gzip and zlib read them as one). */
#define STATE_MAGIC "RONDOSTATE2\n"
#define CHECKPOINT_FRAMES 3600u            /* a minute: a crash loses at most this */
enum { F_PADS, F_TRACE, F_TERRAIN, F_KEYS, F_COUNT };
static const char *const run_files[F_COUNT] = { "pads.rec", "trace.gz", "terrain.gz", "keys.gz" };

static void run_path(char *out, size_t n, const char *dir, const char *name)
{
    snprintf(out, n, "%s/%s", dir, name);
}

static gzFile open_gz(const char *dir, const char *name, const char *mode)
{
    char path[1024];
    gzFile g;

    run_path(path, sizeof path, dir, name);
    if (!(g = gzopen(path, mode))) {
        perror(path);
        exit(1);
    }
    return g;
}

static void open_logs(const char *dir)
{
    trace_gz = open_gz(dir, run_files[F_TRACE], "ab6");
    terrain_gz = open_gz(dir, run_files[F_TERRAIN], "ab6");
    keys_gz = open_gz(dir, run_files[F_KEYS], "ab6");
}

static void close_logs(void)
{
    gzclose(trace_gz);
    gzclose(terrain_gz);
    gzclose(keys_gz);
    trace_gz = terrain_gz = keys_gz = NULL;
}

/* The recorder's own state beside the core's: what the hooks hold between instructions (a video frame can end inside a logic
   frame, or inside a terrain read). */
static size_t pack_recorder(uint8_t *b, const uint64_t sizes[F_COUNT])
{
    size_t at = 0;

    memcpy(b, STATE_MAGIC, sizeof STATE_MAGIC - 1); at += sizeof STATE_MAGIC - 1;
    put_le(b + at, frame_no, 8); at += 8;
    put_le(b + at, nlogic, 8); at += 8;
    b[at++] = logic_open;
    put_le(b + at, logic_pad, 2); at += 2;
    b[at++] = invincible;
    b[at++] = key_have;
    memcpy(b + at, key_last, 3); at += 3;
    put_le(b + at, terrain_base, 4); at += 4;
    memcpy(b + at, terrain_rec, TERRAIN_RECORD); at += TERRAIN_RECORD;
    for (int i = 0; i < F_COUNT; i++, at += 8)
        put_le(b + at, sizes[i], 8);
    return at;
}

static uint64_t get_le(const uint8_t *b, unsigned n)
{
    uint64_t v = 0;

    for (unsigned i = 0; i < n; i++)
        v |= (uint64_t)b[i] << (8 * i);
    return v;
}

static void checkpoint(const char *dir, FILE *pads)
{
    char path[1024], tmp[1024];
    uint64_t sizes[F_COUNT];
    uint8_t head[128];
    size_t core_size = core_serialize_size(), head_len;
    uint8_t *core = malloc(core_size);
    struct stat st;
    FILE *f;

    fflush(pads);
    close_logs();
    for (int i = 0; i < F_COUNT; i++) {
        run_path(path, sizeof path, dir, run_files[i]);
        sizes[i] = stat(path, &st) ? 0 : (uint64_t)st.st_size;
    }
    if (!core || !core_serialize(core, core_size)) {
        fprintf(stderr, "rondoplay: the core's state was not saved\n");
        exit(1);
    }
    head_len = pack_recorder(head, sizes);
    run_path(path, sizeof path, dir, "state");
    snprintf(tmp, sizeof tmp, "%s.new", path);
    if (!(f = fopen(tmp, "wb")) || fwrite(head, 1, head_len, f) != head_len || fwrite(core, 1, core_size, f) != core_size
        || fclose(f) != 0 || rename(tmp, path) != 0) {
        perror(path);
        exit(1);
    }
    free(core);
    open_logs(dir);
}

/* Goes on from DIR/state: the files cut back to their sizes then, the core and the recorder as they were. */
static int resume(const char *dir)
{
    char path[1024];
    struct stat st;
    uint8_t *buf;
    FILE *f;
    size_t at = sizeof STATE_MAGIC - 1;

    run_path(path, sizeof path, dir, "state");
    if (stat(path, &st) || !(f = fopen(path, "rb")))
        return 0;
    buf = malloc((size_t)st.st_size);
    if (fread(buf, 1, (size_t)st.st_size, f) != (size_t)st.st_size || memcmp(buf, STATE_MAGIC, at) != 0) {
        fprintf(stderr, "rondoplay: %s is not a recorder's state\n", path);
        exit(1);
    }
    fclose(f);
    frame_no = (unsigned long)get_le(buf + at, 8); at += 8;
    nlogic = (size_t)get_le(buf + at, 8); at += 8;
    logic_open = buf[at++];
    logic_pad = (uint16_t)get_le(buf + at, 2); at += 2;
    invincible = buf[at++];
    key_have = buf[at++];
    memcpy(key_last, buf + at, 3); at += 3;
    terrain_base = (unsigned)get_le(buf + at, 4); at += 4;
    memcpy(terrain_rec, buf + at, TERRAIN_RECORD); at += TERRAIN_RECORD;
    for (int i = 0; i < F_COUNT; i++, at += 8) {
        char file[1024];

        run_path(file, sizeof file, dir, run_files[i]);
        if (truncate(file, (off_t)get_le(buf + at, 8)) != 0) {
            perror(file);
            exit(1);
        }
    }
    if (!core_unserialize(buf + at, (size_t)st.st_size - at)) {
        fprintf(stderr, "rondoplay: the core refused %s\n", path);
        exit(1);
    }
    free(buf);
    return 1;
}

static int play(const char *dir, const char *sav)
{
    char path[1024];
    struct stat st;
    Rec rec = { 0 };
    bool had;
    uint8_t *sav_bytes = NULL;
    size_t sav_len = 0;

    run_path(path, sizeof path, dir, run_files[F_PADS]);
    had = stat(path, &st) == 0;
    if (had && sav) {
        fprintf(stderr, "rondoplay: %s goes on from its own start; --sav is for a new recording\n", dir);
        return 2;
    }
    if (had) {
        read_rec(path, &rec);
        sav_bytes = rec.sav;
        sav_len = rec.sav_len;
    } else if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        perror(dir);
        return 1;
    }
    start_core(had ? NULL : sav, &sav_bytes, &sav_len);
    trace_mode = true;
    if (!had) {
        static const char *const names[RT_COUNT] = RT_NAME_LIST;

        rec.sav = sav_bytes;
        rec.sav_len = sav_len;
        write_rec_head(path, &rec);
        trace_gz = open_gz(dir, run_files[F_TRACE], "wb6");
        gzputs(trace_gz, "RONDOTRACE1\n");
        for (unsigned i = 0; i < RT_COUNT; i++) {
            if (i)
                gzputc(trace_gz, ',');
            gzputs(trace_gz, names[i]);
        }
        gzputc(trace_gz, '\n');
        terrain_gz = open_gz(dir, run_files[F_TERRAIN], "wb6");
        gzputs(terrain_gz, "RONDOTERRAIN1\n");
        keys_gz = open_gz(dir, run_files[F_KEYS], "wb6");
        gzputs(keys_gz, "RONDOKEYS1\n");
        close_logs();
    } else if (!resume(dir)) {
        fprintf(stderr, "rondoplay: %s has no state to go on from (it is saved as a sitting ends, and each minute). A replay from\n"
                        "power-on need not be the game that was played, so the run is not continued: start a new one.\n", dir);
        return 1;
    }

    FILE *out = fopen(path, "ab");
    if (!out) {
        perror(path);
        return 1;
    }
    open_logs(dir);
    if (!had)
        checkpoint(dir, out);              /* a state from the first frame: a crash before the first minute can go on */
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "rondoplay: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow(invincible ? "Rondo of Blood (recording, invincible)" : "Rondo of Blood (recording)",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 256 * 3, 240 * 3, SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 1024, 512);
    struct retro_system_av_info av;
    ((void (*)(struct retro_system_av_info *))sym("retro_get_system_av_info"))(&av);
    SDL_AudioSpec want = { 0 }, have;
    want.freq = (int)av.timing.sample_rate;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (audio_dev)
        SDL_PauseAudioDevice(audio_dev, 0);
    showing = true;
    SDL_RenderSetLogicalSize(ren, 256 * 3, 240 * 3);
    fprintf(stderr, "rondoplay: recording to %s from video frame %lu, logic frame %zu; 9 invincibility (%s), Tab fast, Escape "
                    "saves and quits\n", dir, frame_no, nlogic, invincible ? "on" : "off");

    /* A test of the recorder (not for playing): RONDOPLAY_SCRIPT=REC takes the pads from another recording's frames, by video frame,
       in place of the keys, as fast as the core runs; RONDOPLAY_STOP_AT=N ends the sitting (saving, as Escape does) at video
       frame N or the script's end. */
    Rec script = { 0 };
    const char *script_path = getenv("RONDOPLAY_SCRIPT"), *stop_at = getenv("RONDOPLAY_STOP_AT");
    unsigned long stop = stop_at ? strtoul(stop_at, NULL, 10) : 0;

    if (script_path && !read_rec(script_path, &script)) {
        perror(script_path);
        return 1;
    }
    bool quit = false;
    unsigned long since_checkpoint = 0;
    while (!quit) {
        SDL_Event ev;

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                quit = true;
            else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
                if (ev.key.keysym.scancode == SDL_SCANCODE_ESCAPE)
                    quit = true;
                else if (ev.key.keysym.scancode == SDL_SCANCODE_9) {
                    invincible = !invincible;
                    fprintf(stderr, "rondoplay: invincibility %s at frame %lu\n", invincible ? "on" : "off", frame_no);
                    SDL_SetWindowTitle(win, invincible ? "Rondo of Blood (recording, invincible)"
                                                       : "Rondo of Blood (recording)");
                }
            }
        }
        if (quit)
            break;
        if (script_path && (frame_no >= script.n || (stop && frame_no >= stop)))
            break;
        uint16_t frame = script_path ? script.frames[frame_no] : (uint16_t)(keys_to_pad() | (invincible ? INVINCIBLE : 0));
        uint8_t b[2] = { (uint8_t)frame, (uint8_t)(frame >> 8) };
        fwrite(b, 1, 2, out);
        run_frame(frame);
        if (++since_checkpoint >= CHECKPOINT_FRAMES) {
            checkpoint(dir, out);
            since_checkpoint = 0;
        }
        bool fast = script_path || SDL_GetKeyboardState(NULL)[SDL_SCANCODE_TAB];
        if (fast && audio_dev)
            SDL_ClearQueuedAudio(audio_dev);
        if (!fast || frame_no % 8 == 0) {
            SDL_UpdateTexture(tex, NULL, px, 1024 * 4);
            SDL_Rect src = { 0, 0, (int)px_w, (int)px_h };
            SDL_RenderClear(ren);
            SDL_RenderCopy(ren, tex, &src, NULL);
            SDL_RenderPresent(ren);
        }
        while (!fast && audio_dev && SDL_GetQueuedAudioSize(audio_dev) > (Uint32)(have.freq * 4 / 10))
            SDL_Delay(1);                  /* paced by the sound: a tenth of a second queued at most */
    }
    checkpoint(dir, out);
    close_logs();
    fclose(out);
    fprintf(stderr, "rondoplay: %lu video frames, %zu logic frames in %s (state saved for the next sitting)\n", frame_no, nlogic,
            dir);
    SDL_Quit();
    return 0;
}

/* ---------------------------------------------------------------- replay */

/* The entries file (equiv.py writes it): one line per filed routine: index, bank, run (hex), its first bytes (hex). */
static void read_entries(const char *path)
{
    FILE *f = fopen(path, "r");
    char line[256];
    unsigned cap = 0;

    if (!f) {
        perror(path);
        exit(1);
    }
    while (fgets(line, sizeof line, f)) {
        unsigned index, bank, run, d = 0;
        char hex[64] = "";

        if (sscanf(line, "%u %x %x %63s %x", &index, &bank, &run, hex, &d) < 3)
            continue;
        if (nentries == cap)
            entries = realloc(entries, (cap = cap ? cap * 2 : 8192) * sizeof *entries);
        Entry *e = &entries[nentries++];
        e->bank = (uint8_t)bank;
        e->run = (uint16_t)run;
        e->index = index;
        e->disc = d;
        e->n = 0;
        for (size_t i = 0; hex[2 * i] && hex[2 * i + 1] && i < 8; i++) {
            unsigned v;
            sscanf(hex + 2 * i, "%2x", &v);
            e->bytes[e->n++] = (uint8_t)v;
        }
        if (index + 1 > nroutines)
            nroutines = index + 1;
    }
    fclose(f);
    qsort(entries, nentries, sizeof *entries, cmp_entry);
    is_entry = calloc(1, 1 << 21);
    for (unsigned i = 0; i < nentries; i++) {
        uint32_t key = (uint32_t)entries[i].bank << 16 | entries[i].run;
        is_entry[key >> 3] |= (uint8_t)(1 << (key & 7));
    }
}

static void put_u32(FILE *f, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };

    fwrite(b, 1, 4, f);
}

/* trace: the run by logic frame, for ports (tests/rondo/runs/trace/rondo_trace.h) */
static int trace(const char *rec_path)
{
    Rec rec = { 0 };
    FILE *f;

    if (!read_rec(rec_path, &rec)) {
        perror(rec_path);
        return 1;
    }
    trace_gz = gzopen(out_dir, "wb6");
    if (!trace_gz) {
        perror(out_dir);
        return 1;
    }
    {
        static const char *const names[RT_COUNT] = RT_NAME_LIST;

        gzputs(trace_gz, "RONDOTRACE1\n");
        for (unsigned i = 0; i < RT_COUNT; i++) {
            if (i)
                gzputc(trace_gz, ',');
            gzputs(trace_gz, names[i]);
        }
        gzputc(trace_gz, '\n');
    }
    if (terrain_out && !(terrain_gz = gzopen(terrain_out, "wb6"))) {
        perror(terrain_out);
        return 1;
    }
    if (terrain_gz)
        gzputs(terrain_gz, "RONDOTERRAIN1\n");
    if (keys_out && !(keys_gz = gzopen(keys_out, "wb6"))) {
        perror(keys_out);
        return 1;
    }
    if (keys_gz)
        gzputs(keys_gz, "RONDOKEYS1\n");
    trace_mode = true;
    start_core(NULL, &rec.sav, &rec.sav_len);
    for (size_t i = 0; i < rec.n; i++)
        run_frame(rec.frames[i]);
    gzclose(trace_gz);
    if (terrain_gz)
        gzclose(terrain_gz);
    if (keys_gz)
        gzclose(keys_gz);
    f = fopen(trace_input, "wb");
    if (!f) {
        perror(trace_input);
        return 1;
    }
    fputs("RONDOINPUT1\n", f);
    put_u32(f, (uint32_t)rec.sav_len);
    if (rec.sav_len)
        fwrite(rec.sav, 1, rec.sav_len, f);
    put_u32(f, (uint32_t)nlogic);
    for (size_t i = 0; i < nlogic; i++) {
        uint8_t b[2] = { (uint8_t)logic_pads[i], (uint8_t)(logic_pads[i] >> 8) };

        fwrite(b, 1, 2, f);
    }
    fclose(f);
    fprintf(stderr, "rondoplay: %zu video frames, %zu logic frames traced\n", rec.n, nlogic);
    return 0;
}

static int replay(const char *rec_path, const char *entries_path)
{
    Rec rec = { 0 };
    char path[1024];

    if (!read_rec(rec_path, &rec)) {
        perror(rec_path);
        return 1;
    }
    read_entries(entries_path);
    {
        FILE *t = fopen("build/rondo/disc/track02.bin", "rb");

        if (!t) {
            perror("build/rondo/disc/track02.bin");
            return 1;
        }
        fseek(t, 0, SEEK_END);
        disc_len = (size_t)ftell(t);
        fseek(t, 0, SEEK_SET);
        disc_img = malloc(disc_len);
        if (fread(disc_img, 1, disc_len, t) != disc_len)
            return 1;
        fclose(t);
    }
    hits = calloc(nroutines, sizeof *hits);
    first_frame = calloc(nroutines, sizeof *first_frame);
    refused = calloc(nroutines, sizeof *refused);
    frame_uses = calloc(nroutines, sizeof *frame_uses);
    frame_list = calloc(nroutines, sizeof *frame_list);
    if (frames_mode) {
        snprintf(path, sizeof path, "%s/frames", out_dir);
        mkdir(out_dir, 0755);
        mkdir(path, 0755);
        snprintf(path, sizeof path, "%s/frames.tsv", out_dir);
        frames_tsv = fopen(path, "w");
    }
    refused_best = calloc(nroutines, 1);
    pcs = calloc(1, 1 << 21);
    snprintf(path, sizeof path, "%s/snap", out_dir);
    mkdir(out_dir, 0755);
    mkdir(path, 0755);
    snprintf(path, sizeof path, "%s/banks", out_dir);
    mkdir(path, 0755);
    start_core(NULL, &rec.sav, &rec.sav_len);
    for (size_t i = 0; i < rec.n; i++) {
        run_frame(rec.frames[i]);
        if (i % 36000 == 0 && i)
            fprintf(stderr, "rondoplay: %zu of %zu frames\n", i, rec.n);
    }
    if (frames_mode) {
        frame_close();
        fclose(frames_tsv);
        fprintf(stderr, "rondoplay: %lu frames' starts written to %s/frames\n", frames_written, out_dir);
    }
    snprintf(path, sizeof path, "%s/entered.tsv", out_dir);
    FILE *f = fopen(path, "w");
    unsigned entered = 0;
    for (uint32_t i = 0; i < nroutines; i++)
        if (hits[i]) {
            fprintf(f, "%u\t%u\t%lu\n", i, hits[i], first_frame[i]);
            entered++;
        }
    fclose(f);
    snprintf(path, sizeof path, "%s/refused.tsv", out_dir);     /* matched its first bytes, but its copy is not loaded */
    f = fopen(path, "w");
    for (uint32_t i = 0; i < nroutines; i++)
        if (refused[i])
            fprintf(f, "%u\t%u\t%u\t%u\n", i, refused[i], refused_best[i], hits[i]);
    fclose(f);
    snprintf(path, sizeof path, "%s/pcs.bin", out_dir);
    f = fopen(path, "wb");
    fwrite(pcs, 1, 1 << 21, f);
    fclose(f);
    fprintf(stderr, "rondoplay: %zu frames replayed; %u filed routines entered; %lu snapshots in %s/snap\n", rec.n,
            entered, snapshots, out_dir);
    return 0;
}

int main(int argc, char **argv)
{
    const char *sav = NULL, *entries_path = NULL;

    if (argc < 3)
        goto usage;
    for (int i = 3; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--sav")) sav = argv[i + 1];
        else if (!strcmp(argv[i], "--entries")) entries_path = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out_dir = argv[i + 1];
        else if (!strcmp(argv[i], "--keep")) keep = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--frames")) frames_mode = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--input")) trace_input = argv[i + 1];
        else if (!strcmp(argv[i], "--terrain")) terrain_out = argv[i + 1];
        else if (!strcmp(argv[i], "--keys")) keys_out = argv[i + 1];
        else goto usage;
    }
    if (!strcmp(argv[1], "play"))
        return play(argv[2], sav);
    if (!strcmp(argv[1], "replay") && entries_path && out_dir)
        return replay(argv[2], entries_path);
    if (!strcmp(argv[1], "trace") && out_dir && trace_input)
        return trace(argv[2]);
usage:
    fprintf(stderr, "usage: rondoplay play DIR [--sav FILE]\n"
                    "       rondoplay replay REC --entries FILE --out DIR [--keep N] [--frames 1]\n"
                    "       rondoplay trace REC --out TRACE.gz --input INPUT [--terrain TERRAIN.gz] [--keys KEYS.gz]\n");
    return 2;
}
