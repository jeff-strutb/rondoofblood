/*
 * measure: what the original game asks of the PC Engine, frame by frame, measured on the pinned core
 * (setup.sh pce). A measuring tool for the SNES port; no part of the port.
 *
 *   measure --core LIB --cue CUE --system DIR --script FILE --out DIR [--idle LO-HI]... [--from FRAME]
 *
 * The script is pcebox's (wait, press, hold, run, include, random, shot, dump, poke, save, load), and
 * `bands on` / `bands off`, the band log below.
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
 * `dump NAME` writes the machine as the game left it at the end of its last finished frame (see
 * frame_end_capture): OUT/NAME.ram (banks $68-$87 and $F8, 8 KB each, then MPR0-7), OUT/NAME.video (the
 * core's video snapshot: VRAM 65,536 words, the sprite table 256 words, the palette 512 words, the VDC's
 * registers), OUT/NAME.vhist (each VRAM word's last four writes: frame and value, 4 bytes each, the value
 * with bit 16 set when the entry is used) and OUT/NAME.frame (the frame of the dump and the frame captured, 8 bytes each).
 * After the script command `bands on`, each `dump NAME` also writes OUT/NAME.bands: every write to the
 * VDC's RCR (6), BXR (7) and BYR (8), byte by byte, and every SATB (19) high byte, with where the VDC and
 * the VCE stood, over four core frames: the two the dump closes (the last finished and the one before)
 * and the next two (see band_note()); and OUT/bands.csv, every such record made while the log is on.
 * OUT/owners.jsonl: which object drew which sprites with which palettes (see picture()).
 * OUT/psg.bin: every write to the PSG's ports: frame (4 bytes, low first), port $080x's x, value.
 * OUT/sound.csv: every call of SoundCommand: frame, the command in A; a second row with taken 1
 * when the driver was free and took it.
 * OUT/rows.csv: for each row of the core's frame, the frames in which it was not one flat colour
 * (which rows of the core's frame are the game's picture).
 * OUT/demand.bin: what the game asks of the picture, one record a game frame, made at its frame end
 * (frame_end_capture), read by tools/snes/measure/demand.py. All little-endian. A header:
 *   "RONDODMD" (8 bytes), version u16 (1), the fixed part's size u16 (91), the layout's length u16,
 *   the layout as text (the same as below, in short).
 * Then each record, a fixed part:
 *   0  frame u32       the core's frames run so far (as `dump`'s frame captured)
 *   4  tick u8         zFrameTick ($2032); 5 mode u8: zGameMode ($2030)
 *   6  cr u16          the VDC's control register; 8 dw u16, 10 dh u16: the picture's width and
 *                      height, derived as picture() does, from the registers at that moment
 *   12 bat_w u32       VRAM words written through the VDC's port since the previous record, into the
 *                      BAT, 16 pat_w u32 elsewhere (split as frames.csv's bat_w and pat_w)
 *   20 vdma_w u32      VRAM words the VDC's own VRAM-to-VRAM DMA was started to copy since the
 *                      previous record (not in bat_w or pat_w; its destination's cells are in written)
 *   24 written u8[64]  the 512 cells (64-word blocks of VRAM, cell = word address / 64, bit c & 7 of
 *                      byte c / 8) written at least once since the previous record, by the port or
 *                      by that DMA
 *   88 nsat u8         the sprite table entries that follow: the 64 at VRAM $1000 the game has just
 *                      written, up to the last that is not all zero; those past it are all zero
 *   89 nhash u16       the hashes that follow
 * and then nsat entries of four u16 (y, x, pattern, attribute, as the VDC reads them), and nhash u64:
 * for each entry, in table order, whose box meets the picture (the test picture() makes), for each
 * of its 16x16 cells in the order picture() takes them (rows of the box, then columns; cell =
 * pattern / 2 with the size's low bits cleared, + column + 2 x row, modulo 1,024), the 64-bit FNV-1a
 * hash of the cell's 64 words (hash_words), 0 for a cell past VRAM's 32,768 words.
 *
 * After the script command `film on` (until `film off`), OUT/film.bin gets one record a core frame,
 * and OUT/film.pic that frame's picture; tools/snes/assets/film.py reads them. A core frame holds one
 * whole display of the game's picture (its scanlines 17 to 241; it starts at scanline 254 of the one
 * before), so the record is everything that display is drawn from. All little-endian. film.bin's
 * header: "RONDOFLM" (8 bytes), version u16 (1). film.pic's: "RONDOPIC" (8 bytes), then each
 * record's picture, w x h pixels of 3 bytes (red, green, blue) as `shot` writes them.
 * Each record:
 *   frame u32          `frames` after the core frame ran (the picture is `shot`'s after it)
 *   clock0, clock1 u64 the core's master clock as the core frame began and as it ended
 *   w, h u16           the picture's size in film.pic
 *   sat u16[256]       the VDC's own sprite table as the core frame began: the one its display draws
 *                      (the VDC copies the game's table to it as a display ends, scanline 242, before
 *                      the core frame starts; vdc.cpp 556-578)
 *   pal u16[512]       the colours as the core frame began
 *   regs u32[19]       the VDC registers of the core's video snapshot as the core frame began
 *   ncells u16         then ncells times: cell u16 and its 64 words: every 64-word cell of the
 *                      65,536-word video memory that differs from the previous record's (all of them
 *                      in a film's first record), as the core frame began
 *   nwrites u32        then nwrites times (9 bytes): kind u8, address u16, value u16, clock u32 (master
 *                      clocks after clock0): every write in the core frame of a VRAM word through the
 *                      VDC's port (kind 0; the address is the word written, the value the word: the low
 *                      byte last written to VWR itself, and the high byte; the VDC commits the word a
 *                      little after the port write, so one written in a core frame's last clocks may be
 *                      in the next record's memory and not this one's), of a
 *                      colour's low (1) or high (2) byte through the VCE's port (the address is the
 *                      colour's, the value the byte), a start of the VDC's VRAM-to-VRAM DMA (3; the
 *                      address its destination, the value its length less one), and of the SATB
 *                      register's high byte (4; the game's ask for its table to be copied: the address
 *                      is the table's, the value 0)
 *   nbands u16         then nbands times eleven i32: the band log's records made in the core frame
 *                      (as OUT/bands.csv: run, scanline, hblank, hcount, vphase, rcrcount, hphase,
 *                      hphasecount, reg, byte, value), and a u64 master clock after clock0 for each
 *   nends u8           then nends times: the game's frame ends in the core frame (frame_end_capture):
 *                      end_frame u32; base RAM ($2000-$3FFF, bank $F8) u8[8192]; the table the game
 *                      has just written, VRAM $1000-$10FF, u16[256]; nemit u8 and nemit times slot u8,
 *                      at u16: each object EmitObjectSprites drew, with the table entry its first
 *                      sprite went to
 * The band log's records are made whether or not `bands on` is given; without `film on` nothing of
 * this is done and every other output is as it was.
 *
 * The routine trace, the oracle of the port's per-routine proofs (tools/snes/logic/):
 *   trace list FILE       the routines to trace, one a line: BB:AAAA NAME, the bank the routine runs from
 *                         and its logical entry address (a routine is entered when the CPU is about to run
 *                         logical address AAAA with bank BB mapped there); writes go to OUT/trace/
 *   trace window F U      trace while core frames F + 1 to U run (`frames` from F to U - 1)
 *   trace cases N         keep at most N cases a routine (256 unless given)
 *   trace writes F U      besides, every write to base RAM while core frames F + 1 to U run, with the instruction
 *                         that made it and the calls it was made inside, to OUT/trace/writes.bin (see wl_step)
 *   trace all BB:AAAA     besides, every call of that listed routine to OUT/trace/all.bin: "RONDOALL", then each
 *                         call with no interrupt in it: u32 frame, the registers at entry and exit (a x y s p, u16
 *                         pc), u16 n and n (u32 phys, u8 value) every data read in order, u16 n and n (u32 phys,
 *                         u8 value) every write in order (callees included)
 * Without `trace list` nothing of this is done and every other output is as it was; with it, the core's
 * read and interrupt hooks are set as well (they change nothing the core does).
 * A call: from the instruction at the entry to the RTS that ends it. Calls nest by the stack pointer: a
 * traced call, and every JSR or BSR made while one runs, is a frame with the stack pointer its callee starts
 * at; an RTS made at a stack pointer at or above a frame's ends it and every frame it covers (so two pulls
 * and an RTS end the caller too), and a stack pointer more than two above a frame ends it as "abnormal".
 * A frame in which an interrupt was taken is counted and dropped (its RAM is the handler's too). Entering a
 * traced routine again at the same stack pointer while it runs (a loop to its own entry) is not a new call.
 * Of the calls that end, a routine keeps (up to N in all) the first three of each path (the sorted set of
 * physical instruction addresses run inside the call, its callees included); each call whose outcome (its
 * path, its exit registers, and every base RAM byte outside the stack page it changed with the value) was not
 * seen before, the first 128 of them and every 16th after; and the 4th, 8th, 16th ... call of a path, up to 8
 * a path. OUT/trace/:
 *   cases.bin     "RONDOTRC", u16 1, then each kept case: u16 routine (the list's line, from 0), u32 frame
 *                 (`frames` at entry), u32 call number, u32 path (the routine's, in paths.bin), u8 flags
 *                 (bit 0 abnormal); entry registers a x y s p and u16 pc, u8 mpr[8]; exit registers a x y s p
 *                 and u16 pc (the instruction after the RTS); base RAM ($2000-$3FFF, bank $F8) at entry,
 *                 u8[8192]; u16 n and n (u16 offset, u8 value): its bytes that differ at exit; u8 rd[1024]
 *                 and wr[1024]: bitmaps of the base RAM bytes the call read and wrote (data accesses only,
 *                 callees included); u16 n and n (u32 phys, u16 logical, u8 value, u8 changed): every other
 *                 byte the call read, the first value and whether a later read differed; u16 n and n (u32
 *                 phys, u8 value): every write outside base RAM, in order; u16 n and n subcalls, each a JSR
 *                 or BSR made inside the call at any depth, in the order they returned: u16 target, u32
 *                 target phys, the registers at the call and at its return (a x y s p, u16 pc: 7 bytes each),
 *                 u32 the order it was made in, u16 its depth (1: made by the routine's own code; n: inside
 *                 n - 1 JSRs and JMPs), u8 kind (0 a JSR or BSR; 1 a JMP abs or JMP (abs), which ends with the RTS of the code that
 *                 made it: its frame has the jumper's stack pointer), u32 n and n (u32 phys, u8 value): every
 *                 write made until it returned
 *   paths.bin     "RONDOPTH", u16 1, u32 routines; each: u16 routine, u32 paths; each: u64 hash, u32 calls,
 *                 u32 kept, u32 first frame, u32 n, n u32 physical addresses
 *   summary.csv   each routine's calls, interrupted, abnormal, kept, paths, new paths not kept (the cap),
 *                 distinct outcomes
 *   exec.bin      "RONDOEXE", then for every physical address an instruction began at in the window: u32
 *                 address, u32 count, u8 the logical pages it ran at (bit n: $2000 * n)
 *   banks_start.bin, banks_end.bin   banks $68-$87 and $F8 (8 KB each) and the MPRs as the window opened
 *                 and closed (which overlay the window ran)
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

static unsigned vdc_sel, vdc_mawr, vdc_cr, vdc_mwr, vdc_lo;
static unsigned vdc_r[32];                /* every VDC register's last value, for demand.bin's DMA */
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
/* Which object each sprite comes from: EmitObjectSprites (72:8066) is entered once an object,
 * with the object in X and the VDC's write address at its first sprite's place in the table. */
#define EMIT_OBJECT 0xE4066u
static struct { uint8_t slot; uint16_t at; } emit[128];
static unsigned nemit;
static FILE *fowners;
#define SOUND_COMMAND 0xD2393u          /* SoundCommand, 69:4393: the command is in A */
#define SOUND_TAKEN   0xD2397u          /* its first instruction past the busy test */

/* ---- the routine trace (`trace ...`; see the head of this file) ---- */
static void *sym(void *lib, const char *name);
#define TR_ROUTINES 8192
#define TR_STACK 96
#define TR_XREADS 512
typedef struct { uint8_t a, x, y, s, p; uint16_t pc; } TrRegs;
typedef struct { uint64_t hash; uint32_t count, kept, first_frame, naddr; uint32_t *addr; } TrPath;
typedef struct {
    uint32_t phys; uint16_t logical; char name[64];
    unsigned long calls, interrupted, abnormal, kept, unkept_new, outcomes;
    TrPath *path; uint32_t npath, cappath;
    uint64_t *sig; uint32_t nsig, capsig;   /* the outcomes seen: an open-addressed set of hashes */
} TrRoutine;
typedef struct { uint32_t phys; uint8_t v; } TrWrite;
typedef struct {
    uint16_t target; uint32_t tphys; TrRegs in, out; uint32_t nw, capw; TrWrite *w; uint32_t seq; uint16_t depth; uint8_t kind;
} TrSub;
typedef struct {
    int traced;                         /* 1: a traced routine's call; 0: a JSR or BSR inside one, or a JMP */
    int tail;                           /* a JMP: the stack pointer is the jumper's, and it ends with it */
    int routine;                        /* traced: its routine */
    uint32_t seq;                       /* a JSR: the order it was made in */
    uint8_t s;                          /* the stack pointer at the callee's first instruction */
    int interrupted, abnormal;
    TrRegs in; uint8_t mpr[8];
    uint32_t frame;
    uint8_t *ram, *rd, *wr;             /* traced: base RAM at entry, and the bytes of it read and written */
    uint32_t *set; uint32_t nset, capset;   /* traced: the instruction addresses executed */
    uint32_t *hash; uint32_t caphash;
    struct { uint32_t phys; uint16_t logical; uint8_t v, changed; } *xr; uint32_t nxr;
    TrWrite *xw; uint32_t nxw, capxw;
    TrSub *sub; uint32_t nsub, capsub;
    uint32_t nw, capw; TrWrite *w;      /* a JSR inside a traced frame: every write made until it returns */
    TrWrite *ar; uint32_t nar, capar;   /* `trace all`'s routine: every data read, in order */
    TrWrite *aw; uint32_t naw, capaw;   /* and every write, in order */
} TrFrame;
static int tr_on;                       /* a routine list was given */
static int tr_all = -1;                 /* `trace all`: the routine every call of which is written out */
static FILE *tr_all_f;
static unsigned long tr_all_n, tr_all_int;
static unsigned long tr_from = 1, tr_until = 0;     /* the window, in `frames` (core frames finished) */
static int tr_started, tr_ended;
static TrRoutine *tr_rt; static unsigned tr_nrt;
static uint16_t *tr_entry;              /* per physical address: routine index + 1 */
static uint32_t *tr_exec; static uint8_t *tr_page;  /* per physical address: instructions begun in the window,
                                                       and the logical pages it ran at (bit n: $n000 / 2) */
static TrFrame tr_stack[TR_STACK]; static int tr_n;
static uint8_t tr_prev_op; static uint8_t tr_prev_s; static int tr_prev_valid;
static uint32_t tr_seq;                 /* JSRs made inside traced frames, for their order */
static unsigned tr_cap = 256;           /* cases kept a routine */
static FILE *tr_cases;
static char tr_dir[4096];

static TrRegs tr_regs(const struct rondo_regs *r) { TrRegs t = { r->a, r->x, r->y, r->s, r->p, r->pc }; return t; }
static void tr_put(FILE *f, const void *p, size_t n) { fwrite(p, 1, n, f); }
static void tr_put_regs(FILE *f, const TrRegs *r) { uint8_t b[7] = { r->a, r->x, r->y, r->s, r->p, (uint8_t)r->pc, (uint8_t)(r->pc >> 8) }; tr_put(f, b, 7); }
static void tr_banks(const char *name)
{
    char path[4096];
    static const uint8_t zero[8192];
    snprintf(path, sizeof path, "%s/%s", tr_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "measure: trace: cannot write %s\n", path); exit(1); }
    for (unsigned b = 0x68; b <= 0x88; b++) { const uint8_t *q = core_bank(b == 0x88 ? 0xF8 : b); fwrite(q ? q : zero, 1, 8192, f); }
    for (int i = 0; i < 8; i++) { uint8_t m = (uint8_t)core_mpr(i); fwrite(&m, 1, 1, f); }
    fclose(f);
}
static void *tr_grow(void *p, uint32_t *cap, uint32_t need, size_t each)
{
    if (need <= *cap) return p;
    uint32_t c = *cap ? *cap * 2 : 64;
    while (c < need) c *= 2;
    p = realloc(p, (size_t)c * each);
    if (!p) { fprintf(stderr, "measure: trace: out of memory\n"); exit(1); }
    *cap = c;
    return p;
}
static int tr_cmp32(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
/* A traced frame's set of instruction addresses: an open-addressed table of phys + 1 (hash, capacity a power of
 * two, at most half full), and the list of them in the order first run (set, nset). */
static void tr_set_add(TrFrame *f, uint32_t phys)
{
    uint32_t key = phys + 1, m = f->caphash - 1, i = (key * 2654435761u) & m;
    while (f->hash[i]) { if (f->hash[i] == key) return; i = (i + 1) & m; }
    f->hash[i] = key;
    f->set = tr_grow(f->set, &f->capset, f->nset + 1, 4); f->set[f->nset++] = phys;
    if (2 * f->nset > f->caphash) {
        uint32_t c = f->caphash * 2;
        free(f->hash); f->hash = calloc(c, 4); f->caphash = c;
        for (uint32_t k = 0; k < f->nset; k++) {
            uint32_t kk = f->set[k] + 1, j = (kk * 2654435761u) & (c - 1);
            while (f->hash[j]) j = (j + 1) & (c - 1);
            f->hash[j] = kk;
        }
    }
}
static void tr_push(int traced, int routine, uint8_t s, const struct rondo_regs *r)
{
    if (tr_n == TR_STACK) { fprintf(stderr, "measure: trace: calls nested deeper than %d\n", TR_STACK); exit(1); }
    TrFrame *f = &tr_stack[tr_n];
    f->traced = traced; f->routine = routine; f->s = s; f->interrupted = 0; f->abnormal = 0;
    f->in = tr_regs(r); memcpy(f->mpr, r->mpr, 8); f->frame = (uint32_t)frames;
    for (uint32_t k = 0; k < f->nsub; k++) { free(f->sub[k].w); f->sub[k].w = NULL; }
    f->nset = 0; f->nxr = 0; f->nxw = 0; f->nsub = 0; f->nw = 0; f->seq = tr_seq++; f->tail = 0; f->nar = 0; f->naw = 0;
    if (traced) {
        if (!f->ram) { f->ram = malloc(8192); f->rd = malloc(1024); f->wr = malloc(1024); f->xr = malloc(sizeof *f->xr * TR_XREADS); }
        memcpy(f->ram, core_bank(0xF8), 8192);
        if (f->caphash != 256) { free(f->hash); f->hash = calloc(256, 4); f->caphash = 256; } else memset(f->hash, 0, 256 * 4);
        memset(f->rd, 0, 1024); memset(f->wr, 0, 1024);
    }
    tr_n++;
}
/* Whether a routine has seen this outcome before (adds it if not). */
static int tr_sig_new(TrRoutine *rt, uint64_t h)
{
    if (!h) h = 1;
    if (2 * (rt->nsig + 1) > rt->capsig) {
        uint32_t c = rt->capsig ? rt->capsig * 2 : 256;
        uint64_t *n = calloc(c, 8);
        for (uint32_t i = 0; i < rt->capsig; i++) if (rt->sig[i]) { uint32_t j = (uint32_t)(rt->sig[i] * 0x9E3779B97F4A7C15ull >> 32) & (c - 1); while (n[j]) j = (j + 1) & (c - 1); n[j] = rt->sig[i]; }
        free(rt->sig); rt->sig = n; rt->capsig = c;
    }
    uint32_t j = (uint32_t)(h * 0x9E3779B97F4A7C15ull >> 32) & (rt->capsig - 1);
    while (rt->sig[j]) { if (rt->sig[j] == h) return 0; j = (j + 1) & (rt->capsig - 1); }
    rt->sig[j] = h; rt->nsig++;
    return 1;
}
/* A traced frame ends: counted, and kept as a case when it is new enough, up to tr_cap a routine: the first
 * three calls of each path; then each call with an outcome not seen before (its path, the registers it exits
 * with, and every base RAM byte outside the stack page it changed, with the new value): the first 128 such,
 * then every 16th; then the 4th, 8th, 16th ... call of a path, up to 8 cases a path. */
static void tr_finish_traced(TrFrame *f, const struct rondo_regs *r)
{
    TrRoutine *rt = &tr_rt[f->routine];
    rt->calls++;
    if (f->routine == tr_all) {
        if (f->interrupted) tr_all_int++;
        else {
            TrRegs out = tr_regs(r);
            uint16_t nr = (uint16_t)f->nar, nw = (uint16_t)f->naw;
            tr_put(tr_all_f, &f->frame, 4); tr_put_regs(tr_all_f, &f->in); tr_put_regs(tr_all_f, &out);
            tr_put(tr_all_f, &nr, 2);
            for (uint32_t i = 0; i < f->nar; i++) { tr_put(tr_all_f, &f->ar[i].phys, 4); tr_put(tr_all_f, &f->ar[i].v, 1); }
            tr_put(tr_all_f, &nw, 2);
            for (uint32_t i = 0; i < f->naw; i++) { tr_put(tr_all_f, &f->aw[i].phys, 4); tr_put(tr_all_f, &f->aw[i].v, 1); }
            tr_all_n++;
        }
    }
    if (f->interrupted) { rt->interrupted++; return; }
    if (f->abnormal) rt->abnormal++;
    qsort(f->set, f->nset, 4, tr_cmp32);
    uint64_t h = 1469598103934665603ull;
    for (uint32_t i = 0; i < f->nset; i++) h = (h ^ f->set[i]) * 1099511628211ull;
    uint32_t p;
    for (p = 0; p < rt->npath && rt->path[p].hash != h; p++) {}
    if (p == rt->npath) {
        rt->path = tr_grow(rt->path, &rt->cappath, rt->npath + 1, sizeof *rt->path);
        TrPath *np = &rt->path[rt->npath++];
        np->hash = h; np->count = 0; np->kept = 0; np->first_frame = f->frame; np->naddr = f->nset;
        np->addr = malloc((size_t)(f->nset ? f->nset : 1) * 4); memcpy(np->addr, f->set, (size_t)f->nset * 4);
    }
    TrPath *pa = &rt->path[p];
    uint32_t n = ++pa->count;
    uint64_t sg = h ^ 0x5bd1e995ull;
    { const uint8_t *now = core_bank(0xF8);
      TrRegs o = tr_regs(r);
      sg = (sg ^ o.a) * 1099511628211ull; sg = (sg ^ o.x) * 1099511628211ull; sg = (sg ^ o.y) * 1099511628211ull;
      sg = (sg ^ (o.p & 0xCB)) * 1099511628211ull;
      for (unsigned i = 0; i < 8192; i++)
          if (now[i] != f->ram[i] && (i < 0x100 || i >= 0x200)) { sg = (sg ^ i) * 1099511628211ull; sg = (sg ^ now[i]) * 1099511628211ull; } }
    int fresh = tr_sig_new(rt, sg);
    if (fresh) rt->outcomes++;
    int want = n <= 3 || (fresh && (rt->outcomes <= 128 || rt->outcomes % 16 == 0)) || (!(n & (n - 1)) && pa->kept < 8);
    if (!want) return;
    if (rt->kept >= tr_cap) { if (!pa->kept) rt->unkept_new++; return; }
    pa->kept++; rt->kept++;
    TrRegs out = tr_regs(r);
    uint16_t ri = (uint16_t)f->routine; uint32_t occ = (uint32_t)rt->calls; uint8_t flags = (uint8_t)(f->abnormal ? 1 : 0);
    tr_put(tr_cases, &ri, 2); tr_put(tr_cases, &f->frame, 4); tr_put(tr_cases, &occ, 4); tr_put(tr_cases, &p, 4); tr_put(tr_cases, &flags, 1);
    tr_put_regs(tr_cases, &f->in); tr_put(tr_cases, f->mpr, 8);
    tr_put_regs(tr_cases, &out);
    tr_put(tr_cases, f->ram, 8192);
    { const uint8_t *now = core_bank(0xF8); uint16_t nd = 0;
      for (unsigned i = 0; i < 8192; i++) nd += now[i] != f->ram[i];
      tr_put(tr_cases, &nd, 2);
      for (unsigned i = 0; i < 8192; i++) if (now[i] != f->ram[i]) { uint16_t o = (uint16_t)i; tr_put(tr_cases, &o, 2); tr_put(tr_cases, &now[i], 1); } }
    tr_put(tr_cases, f->rd, 1024); tr_put(tr_cases, f->wr, 1024);
    { uint16_t n2 = (uint16_t)f->nxr; tr_put(tr_cases, &n2, 2);
      for (uint32_t i = 0; i < f->nxr; i++) { tr_put(tr_cases, &f->xr[i].phys, 4); tr_put(tr_cases, &f->xr[i].logical, 2); tr_put(tr_cases, &f->xr[i].v, 1); tr_put(tr_cases, &f->xr[i].changed, 1); } }
    { uint16_t n2 = (uint16_t)f->nxw; tr_put(tr_cases, &n2, 2);
      for (uint32_t i = 0; i < f->nxw; i++) { tr_put(tr_cases, &f->xw[i].phys, 4); tr_put(tr_cases, &f->xw[i].v, 1); } }
    { uint16_t n2 = (uint16_t)f->nsub; tr_put(tr_cases, &n2, 2);
      for (uint32_t i = 0; i < f->nsub; i++) {
          TrSub *s = &f->sub[i];
          tr_put(tr_cases, &s->target, 2); tr_put(tr_cases, &s->tphys, 4); tr_put_regs(tr_cases, &s->in); tr_put_regs(tr_cases, &s->out);
          tr_put(tr_cases, &s->seq, 4); tr_put(tr_cases, &s->depth, 2); tr_put(tr_cases, &s->kind, 1);
          tr_put(tr_cases, &s->nw, 4);
          for (uint32_t k = 0; k < s->nw; k++) { tr_put(tr_cases, &s->w[k].phys, 4); tr_put(tr_cases, &s->w[k].v, 1); }
      } }
}
static void tr_pop(const struct rondo_regs *r)
{
    TrFrame *f = &tr_stack[--tr_n];
    if (f->traced) { tr_finish_traced(f, r); return; }
    /* A JSR returned: a subcall of every traced frame under it, at the depth of the JSRs between. */
    uint16_t depth = 1;
    for (int i = tr_n - 1; i >= 0; i--) {
        TrFrame *t = &tr_stack[i];
        if (!t->traced) { depth++; continue; }
        if (t->interrupted) continue;
        t->sub = tr_grow(t->sub, &t->capsub, t->nsub + 1, sizeof *t->sub);
        TrSub *s = &t->sub[t->nsub++];
        memset(s, 0, sizeof *s);
        s->target = (uint16_t)(f->in.pc); s->in = f->in; s->out = tr_regs(r); s->seq = f->seq; s->depth = depth;
        s->kind = (uint8_t)f->tail;
        s->tphys = (uint32_t)f->mpr[f->in.pc >> 13] << 13 | (f->in.pc & 0x1FFF);
        s->w = malloc((size_t)(f->nw ? f->nw : 1) * sizeof *s->w); s->capw = f->nw;
        memcpy(s->w, f->w, (size_t)f->nw * sizeof *s->w); s->nw = f->nw;
    }
}
static void tr_close_window(void)
{
    struct rondo_regs r;
    core_get_regs(&r);
    while (tr_n) { tr_stack[tr_n - 1].interrupted = 1; tr_pop(&r); }
    tr_banks("banks_end.bin");
    tr_ended = 1;
}
/* At each instruction, before it runs: the calls that ended, a traced routine entered, the path, a JSR or BSR. */
static void tr_exec_step(unsigned pc, uint32_t phys)
{
    if (frames < tr_from) return;
    if (frames >= tr_until) { if (tr_started && !tr_ended) tr_close_window(); return; }
    if (!tr_started) { tr_started = 1; tr_banks("banks_start.bin"); }
    tr_exec[phys]++;
    tr_page[phys] |= (uint8_t)(1u << (pc >> 13));
    if (!tr_n && !tr_entry[phys]) { tr_prev_valid = 0; return; }
    struct rondo_regs r;
    core_get_regs(&r);
    /* An RTS just made at a stack pointer at or above a frame's own ends that frame and every one under it it
     * covers (two pulls and an RTS end the caller too); a stack pointer two or more above a frame's otherwise. */
    if (tr_prev_valid && tr_prev_op == 0x60)
        while (tr_n && tr_prev_s >= tr_stack[tr_n - 1].s) tr_pop(&r);
    while (tr_n && (int)r.s > (int)tr_stack[tr_n - 1].s + 2) { tr_stack[tr_n - 1].abnormal = 1; tr_pop(&r); }
    unsigned e = tr_entry[phys];
    if (e && tr_rt[e - 1].logical == pc) {
        TrFrame *top = tr_n ? &tr_stack[tr_n - 1] : NULL;
        if (!(top && top->traced && top->routine == (int)e - 1 && top->s == r.s)) {
            tr_push(1, (int)e - 1, r.s, &r);
        }
    }
    for (int i = 0; i < tr_n; i++) {
        TrFrame *f = &tr_stack[i];
        if (f->traced) tr_set_add(f, phys);
    }
    unsigned op = code_byte(pc);
    if (tr_n && (op == 0x20 || op == 0x44)) {
        tr_push(0, -1, (uint8_t)(r.s - 2), &r);
        TrFrame *g = &tr_stack[tr_n - 1];
        g->in.pc = op == 0x20 ? (uint16_t)(code_byte(pc + 1) | code_byte(pc + 2) << 8)
                              : (uint16_t)(pc + 2 + (int8_t)code_byte(pc + 1));
    } else if (tr_n && op == 0x4C && !(tr_stack[tr_n - 1].tail && tr_stack[tr_n - 1].s == r.s)) {
        /* JMP abs: a frame at the jumper's stack pointer, ended by its RTS; a JMP made inside such a frame at
         * the same stack pointer is part of it (a jump inside the routine jumped to, or a loop) */
        tr_push(0, -1, r.s, &r);
        TrFrame *g = &tr_stack[tr_n - 1];
        g->tail = 1;
        g->in.pc = (uint16_t)(code_byte(pc + 1) | code_byte(pc + 2) << 8);
    } else if (tr_n && op == 0x6C && !(tr_stack[tr_n - 1].tail && tr_stack[tr_n - 1].s == r.s)) {
        /* JMP (abs): the same, to the address the pointer holds (the original's jump through zTemp00-01 to the
         * code an object's kind names is a call to it as a JMP abs is) */
        unsigned ptr = code_byte(pc + 1) | code_byte(pc + 2) << 8;
        tr_push(0, -1, r.s, &r);
        TrFrame *g = &tr_stack[tr_n - 1];
        g->tail = 1;
        g->in.pc = (uint16_t)(code_byte(ptr) | code_byte(ptr + 1) << 8);
    }
    tr_prev_op = (uint8_t)op; tr_prev_s = r.s; tr_prev_valid = tr_n > 0;
}
static void tr_read(uint32_t phys, uint8_t v, int kind)
{
    if (kind || !tr_n) return;
    for (int i = 0; i < tr_n; i++)
        if (tr_stack[i].traced && tr_stack[i].routine == tr_all) {
            TrFrame *f = &tr_stack[i];
            f->ar = tr_grow(f->ar, &f->capar, f->nar + 1, sizeof *f->ar); f->ar[f->nar].phys = phys; f->ar[f->nar].v = v; f->nar++;
        }
    for (int i = 0; i < tr_n; i++) {
        TrFrame *f = &tr_stack[i];
        if (!f->traced) continue;
        if ((phys >> 13) == 0xF8) { f->rd[(phys & 0x1FFF) >> 3] |= (uint8_t)(1u << (phys & 7)); continue; }
        uint32_t k;
        for (k = 0; k < f->nxr && f->xr[k].phys != phys; k++) {}
        if (k < f->nxr) { if (f->xr[k].v != v) f->xr[k].changed = 1; continue; }
        if (f->nxr == TR_XREADS) { f->abnormal = 1; continue; }
        unsigned lg = 0xFFFF;
        for (unsigned pg = 0; pg < 8; pg++) if ((core_mpr(pg) & 0xFF) == (phys >> 13)) { lg = pg << 13 | (phys & 0x1FFF); break; }
        f->xr[f->nxr].phys = phys; f->xr[f->nxr].logical = (uint16_t)lg; f->xr[f->nxr].v = v; f->xr[f->nxr].changed = 0; f->nxr++;
    }
}
static void tr_write(uint32_t phys, uint8_t v)
{
    for (int i = 0; i < tr_n; i++) {
        TrFrame *f = &tr_stack[i];
        if (f->traced) {
            if (f->routine == tr_all) { f->aw = tr_grow(f->aw, &f->capaw, f->naw + 1, sizeof *f->aw); f->aw[f->naw].phys = phys; f->aw[f->naw].v = v; f->naw++; }
            if ((phys >> 13) == 0xF8) f->wr[(phys & 0x1FFF) >> 3] |= (uint8_t)(1u << (phys & 7));
            else { f->xw = tr_grow(f->xw, &f->capxw, f->nxw + 1, sizeof *f->xw); f->xw[f->nxw].phys = phys; f->xw[f->nxw].v = v; f->nxw++; }
        } else {
            f->w = tr_grow(f->w, &f->capw, f->nw + 1, sizeof *f->w); f->w[f->nw].phys = phys; f->w[f->nw].v = v; f->nw++;
        }
    }
}
static int wl_irq_seen;
static void tr_irq(void)
{
    for (int i = 0; i < tr_n; i++) tr_stack[i].interrupted = 1;
    wl_irq_seen = 1;
}
/* ---- `trace writes F U`: every write to base RAM while core frames F + 1 to U run, with its writer ----
 * OUT/trace/writes.bin: "RONDOWRT", u16 1, then records, each starting with a kind byte:
 *   0 a write: u32 frame (`frames` then: the write is in core frame frame + 1), u16 offset into base RAM
 *     ($2000-$3FFF less $2000), u8 value, u32 the physical address of the instruction that made it and u16 its
 *     logical address, u8 n and n times (u32, u16) the calls it was made inside, outermost first: the physical
 *     and logical address each JSR or BSR went to, and $FFFFFFFF and $FFFF for an interrupt taken
 *   1 a game frame's end (the SATB ask, as frame_end_capture): u32 frame
 * The calls are kept by the stack pointer, as the routine trace keeps its frames: a JSR or BSR is an entry
 * at the stack pointer its callee starts at, an interrupt one at the handler's; at each instruction every
 * entry the stack pointer has risen above is ended (an RTS, two pulls and an RTS, an RTI). Nothing of this
 * changes what the core does. */
#define WL_STACK 64
static unsigned long wl_from = 1, wl_until = 0;
static FILE *wl_f;
static struct { uint8_t s; uint32_t phys; uint16_t logical; } wl_stack[WL_STACK];
static uint16_t wl_pc;
static int wl_n;
static int wl_in(void) { return wl_f && frames >= wl_from && frames < wl_until; }
static void wl_step(unsigned pc)
{
    if (!wl_in()) { wl_n = 0; wl_irq_seen = 0; return; }
    struct rondo_regs r;
    core_get_regs(&r);
    wl_pc = (uint16_t)pc;
    while (wl_n && r.s > wl_stack[wl_n - 1].s) wl_n--;
    if (wl_irq_seen) {
        wl_irq_seen = 0;
        if (wl_n < WL_STACK) { wl_stack[wl_n].s = r.s; wl_stack[wl_n].phys = 0xFFFFFFFFu; wl_stack[wl_n].logical = 0xFFFF; wl_n++; }
    }
    unsigned op = code_byte(pc);
    if (op == 0x20 || op == 0x44) {
        unsigned t = op == 0x20 ? (code_byte(pc + 1) | code_byte(pc + 2) << 8) : (pc + 2 + (int8_t)code_byte(pc + 1)) & 0xFFFF;
        if (wl_n < WL_STACK) {
            wl_stack[wl_n].s = (uint8_t)(r.s - 2);
            wl_stack[wl_n].phys = ((core_mpr(t >> 13) & 0xFF) << 13) | (t & 0x1FFF);
            wl_stack[wl_n].logical = (uint16_t)t;
            wl_n++;
        }
    }
}
static void wl_write(uint32_t phys, uint8_t v)
{
    if (!wl_in() || (phys >> 13) != 0xF8) return;
    uint8_t kind = 0, n = (uint8_t)wl_n; uint32_t fr = (uint32_t)frames; uint16_t off = (uint16_t)(phys & 0x1FFF);
    fwrite(&kind, 1, 1, wl_f); fwrite(&fr, 4, 1, wl_f); fwrite(&off, 2, 1, wl_f); fwrite(&v, 1, 1, wl_f);
    fwrite(&last_phys, 4, 1, wl_f); fwrite(&wl_pc, 2, 1, wl_f); fwrite(&n, 1, 1, wl_f);
    for (int i = 0; i < wl_n; i++) { fwrite(&wl_stack[i].phys, 4, 1, wl_f); fwrite(&wl_stack[i].logical, 2, 1, wl_f); }
}
static void wl_frame_end(void)
{
    if (!wl_in()) return;
    uint8_t kind = 1; uint32_t fr = (uint32_t)frames;
    fwrite(&kind, 1, 1, wl_f); fwrite(&fr, 4, 1, wl_f);
}
static void tr_rd_hook(uint32_t phys, uint8_t v, int kind) { tr_read(phys, v, kind); }
static void wr_hook(uint32_t phys, uint8_t v);
static void tr_wr_hook(uint32_t phys, uint8_t v) { if (tr_n) tr_write(phys, v); wl_write(phys, v); wr_hook(phys, v); }
static void *tr_lib;
static int tr_load(const char *list)
{
    FILE *f = fopen(list, "r");
    char line[256];
    if (!f) { fprintf(stderr, "measure: trace: cannot open %s\n", list); return 2; }
    tr_rt = calloc(TR_ROUTINES, sizeof *tr_rt);
    tr_entry = calloc(PHYS, 2); tr_exec = calloc(PHYS, 4); tr_page = calloc(PHYS, 1);
    while (fgets(line, sizeof line, f)) {
        unsigned bank, addr; char name[64] = "";
        char *h = strchr(line, '#');
        if (h) *h = 0;
        if (sscanf(line, "%x:%x %63s", &bank, &addr, name) < 2) continue;
        uint32_t phys = (bank & 0xFF) << 13 | (addr & 0x1FFF);
        if (tr_nrt == TR_ROUTINES || addr > 0xFFFF) { fprintf(stderr, "measure: trace: bad entry %s", line); fclose(f); return 2; }
        if (tr_entry[phys]) { fprintf(stderr, "measure: trace: %02X:%04X listed twice\n", bank, addr); fclose(f); return 2; }
        tr_rt[tr_nrt].phys = phys; tr_rt[tr_nrt].logical = (uint16_t)addr;
        snprintf(tr_rt[tr_nrt].name, sizeof tr_rt[tr_nrt].name, "%s", name);
        tr_entry[phys] = (uint16_t)(++tr_nrt);
    }
    fclose(f);
    snprintf(tr_dir, sizeof tr_dir, "%s/trace", out_dir);
    { char cmd[4200]; snprintf(cmd, sizeof cmd, "mkdir -p '%s'", tr_dir); if (system(cmd)) return 2; }
    char path[4200];
    snprintf(path, sizeof path, "%s/cases.bin", tr_dir);
    if (!(tr_cases = fopen(path, "wb"))) { fprintf(stderr, "measure: trace: cannot write %s\n", path); return 2; }
    { uint16_t ver = 1; fwrite("RONDOTRC", 1, 8, tr_cases); fwrite(&ver, 2, 1, tr_cases); }
    ((void (*)(void *, void *, void *))sym(tr_lib, "rondo_set_hooks"))((void *)tr_rd_hook, (void *)tr_wr_hook, (void *)tr_irq);
    tr_on = 1;
    return 0;
}
static void tr_finish(void)
{
    char path[4200];
    if (!tr_on) return;
    if (tr_started && !tr_ended) tr_close_window();
    fclose(tr_cases);
    if (wl_f) fclose(wl_f);
    if (tr_all_f) { fclose(tr_all_f); fprintf(stderr, "measure: trace all: %lu calls written, %lu interrupted\n", tr_all_n, tr_all_int); }
    snprintf(path, sizeof path, "%s/paths.bin", tr_dir);
    FILE *f = fopen(path, "wb");
    if (f) {
        uint16_t ver = 1; uint32_t n = tr_nrt;
        fwrite("RONDOPTH", 1, 8, f); fwrite(&ver, 2, 1, f); fwrite(&n, 4, 1, f);
        for (unsigned i = 0; i < tr_nrt; i++) {
            TrRoutine *rt = &tr_rt[i];
            uint16_t ri = (uint16_t)i;
            fwrite(&ri, 2, 1, f); fwrite(&rt->npath, 4, 1, f);
            for (uint32_t p = 0; p < rt->npath; p++) {
                TrPath *pa = &rt->path[p];
                fwrite(&pa->hash, 8, 1, f); fwrite(&pa->count, 4, 1, f); fwrite(&pa->kept, 4, 1, f); fwrite(&pa->first_frame, 4, 1, f);
                fwrite(&pa->naddr, 4, 1, f); fwrite(pa->addr, 4, pa->naddr, f);
            }
        }
        fclose(f);
    }
    snprintf(path, sizeof path, "%s/summary.csv", tr_dir);
    if ((f = fopen(path, "w"))) {
        fprintf(f, "index,entry,name,calls,interrupted,abnormal,kept,paths,new_paths_not_kept,outcomes\n");
        for (unsigned i = 0; i < tr_nrt; i++) {
            TrRoutine *rt = &tr_rt[i];
            fprintf(f, "%u,%02X:%04X,%s,%lu,%lu,%lu,%lu,%u,%lu,%lu\n", i, rt->phys >> 13, rt->logical, rt->name, rt->calls, rt->interrupted,
                    rt->abnormal, rt->kept, rt->npath, rt->unkept_new, rt->outcomes);
        }
        fclose(f);
    }
    snprintf(path, sizeof path, "%s/exec.bin", tr_dir);
    if ((f = fopen(path, "wb"))) {
        fwrite("RONDOEXE", 1, 8, f);
        for (uint32_t a = 0; a < PHYS; a++) if (tr_exec[a]) { fwrite(&a, 4, 1, f); fwrite(&tr_exec[a], 4, 1, f); fwrite(&tr_page[a], 1, 1, f); }
        fclose(f);
    }
}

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
    if (tr_on) { wl_step(pc); tr_exec_step(pc, last_phys); }
    if (last_phys == 0xE4000u) nemit = 0;                 /* WriteObjectSprites, 72:8000: a new table */
    if (last_phys == EMIT_OBJECT && nemit < 128) {
        struct rondo_regs r;
        core_get_regs(&r);
        emit[nemit].slot = r.x;
        emit[nemit].at = (uint16_t)((vdc_mawr - 0x1000) / 4);
        nemit++;
    }
    if ((last_phys == SOUND_COMMAND || last_phys == SOUND_TAKEN) && fsound) {
        struct rondo_regs r;
        core_get_regs(&r);
        fprintf(fsound, "%lu,%02X,%d\n", frames, r.a, last_phys == SOUND_TAKEN);
    }
    return 0;
}

static void owners_make(void);
static void frame_end_capture(void);
static void demand_record(void);
/* ---- demand.bin: what was written since the previous record ---- */
static uint8_t dem_written[64];
static unsigned long dem_bat, dem_pat, dem_vdma;
static void dem_vram_dma(void)              /* the VDC's VRAM-to-VRAM DMA, started by LENR's high byte */
{
    unsigned dst = vdc_r[0x11], len = (vdc_r[0x12] & 0xFFFF) + 1, down = vdc_r[0x0F] & 8;
    for (unsigned i = 0; i < len; i++) {
        unsigned d = (down ? dst - i : dst + i) & 0xFFFF;
        if (d < 0x8000) dem_written[d >> 9] |= 1u << ((d >> 6) & 7);
    }
    dem_vdma += len;
}
/* ---- the band log (`bands on`) ----
 * Where the VDC and the VCE stood when the game wrote a scroll, raster or SATB register. The hooks run
 * after the write is made, and VCE::WriteVDC (pce/vce.cpp) brings the VCE and the VDC up to the write's
 * time (Sync) before making it, so their state then is the state the write landed in. The harness has no
 * export for that state but the core's save state: retro_serialize, which reads every field and changes
 * none (state.cpp SubWrite; the StateAction functions act only when loading). From it: the VDC section's
 * RCRCount, VPhase, HPhase and HPhaseCounter (hw_video/huc6270/vdc.cpp) and the VCE section's scanline,
 * hblank and hblank_counter (pce/vce.cpp). One record a write, as text:
 *   run         the core frames finished before the write (`frames`: the write is in core frame run + 1)
 *   scanline    the VCE's scanline (the core's picture row is scanline - 14)
 *   hblank, hcount   the VCE's hblank flag and the master cycles left in its present half-line
 *   vphase      the VDC's vertical phase (0 VDS, 1 VDW, 2 VCR, 3 VSW)
 *   rcrcount    the VDC's line counter (0 on the first display line)
 *   hphase, hphasecount   the VDC's horizontal phase (0 HDS, 1 HDS_PART2: the BYR latch done, 2
 *               HDS_PART3: the BXR latch done, 3 HDW: the line drawn, 4 HDW_FINAL, 5 HDE, 6 HSW) and the
 *               VDC clocks left in it
 *   reg, byte, value   the register (6, 7, 8 or 19), 0 for the low byte and 1 for the high, the byte */
static int bands_on;
static int film_on, film_active;                    /* `film on`; a core frame is being filmed */
static unsigned film_vce_addr;                      /* the VCE's colour address, as the game sets it and its writes step it */
static unsigned film_vwr_lo;                        /* the low byte last written to VWR (register 2): the VDC keeps it apart
                                                       from the other registers' (vdc_lo is any register's, which a raster
                                                       interrupt between a word's two bytes changes) */
struct band_rec;
static void film_band(const struct band_rec *r);
static FILE *fbands;                                /* OUT/bands.csv: every record while the log is on */
static uint8_t *ser_buf;
static size_t ser_size;
struct band_rec { unsigned long run; int scanline, hblank, hcount, vphase, rcrcount, hphase, hphasecount; unsigned reg, byte, value; };
#define BAND_RING 8192
static struct band_rec band_ring[BAND_RING];
static unsigned long band_n;                        /* records made; the ring holds the last BAND_RING */
static struct { FILE *f; unsigned long from, until; } band_out[64];
static unsigned band_nout;

/* The value of field `field` of section `section` in the save state in ser_buf: the state is a 32-byte
 * header, then sections (a 32-byte name, a 4-byte size, then fields: a 1-byte name length, the name, a
 * 4-byte size, the bytes), little-endian (state.cpp WriteStateChunk and SubWrite). */
static long state_field(const char *section, const char *field)
{
    size_t at = 32, nf = strlen(field);
    while (at + 36 <= ser_size) {
        uint32_t size;
        memcpy(&size, ser_buf + at + 32, 4);
        size_t body = at + 36, end = body + size;
        if (!strncmp((const char *)ser_buf + at, section, 32)) {
            while (body < end) {
                unsigned len = ser_buf[body];
                uint32_t fsize;
                memcpy(&fsize, ser_buf + body + 1 + len, 4);
                if (len == nf && !memcmp(ser_buf + body + 1, field, nf)) {
                    long v = 0;
                    const uint8_t *p = ser_buf + body + 5 + len;
                    if (fsize == 1) v = p[0];
                    else if (fsize == 2) v = (int16_t)(p[0] | p[1] << 8);
                    else if (fsize >= 4) { int32_t w; memcpy(&w, p, 4); v = w; }
                    return v;
                }
                body += 5 + len + fsize;
            }
            break;
        }
        at = end;
    }
    fprintf(stderr, "measure: the save state has no %s.%s\n", section, field);
    exit(1);
}
static void band_write_rec(FILE *f, const struct band_rec *r)
{
    fprintf(f, "%lu,%d,%d,%d,%d,%d,%d,%d,%u,%u,%u\n", r->run, r->scanline, r->hblank, r->hcount, r->vphase,
            r->rcrcount, r->hphase, r->hphasecount, r->reg, r->byte, r->value);
}
static void band_note(unsigned reg, unsigned byte, unsigned value)
{
    struct band_rec r;
    if (!ser_buf) { ser_size = core_serialize_size(); ser_buf = malloc(ser_size); }
    if (!ser_buf || !core_serialize(ser_buf, ser_size)) { fprintf(stderr, "measure: band log: the save state failed\n"); exit(1); }
    r.run = frames;
    r.scanline = (int)state_field("VCE", "scanline");
    r.hblank = (int)state_field("VCE", "hblank");
    r.hcount = (int)state_field("VCE", "hblank_counter");
    r.vphase = (int)state_field("VDC", "VPhase");
    r.rcrcount = (int)state_field("VDC", "RCRCount");
    r.hphase = (int)state_field("VDC", "HPhase");
    r.hphasecount = (int)state_field("VDC", "HPhaseCounter");
    r.reg = reg; r.byte = byte; r.value = value;
    if (film_active) film_band(&r);
    band_ring[band_n++ % BAND_RING] = r;
    for (unsigned i = 0; i < band_nout; i++) band_write_rec(band_out[i].f, &r);
    if (fbands) band_write_rec(fbands, &r);
}
/* `dump NAME` with the log on, after F core frames: NAME.bands, the records of core frames F - 1 and F
 * (run F - 2 and F - 1) out of the ring, then every record made until F + 2 core frames have finished. */
static void band_open(const char *name)
{
    char path[4096];
    FILE *f;
    if (band_nout == sizeof band_out / sizeof band_out[0]) { fprintf(stderr, "measure: too many band logs open\n"); exit(1); }
    snprintf(path, sizeof path, "%s/%s.bands", out_dir, name);
    if (!(f = fopen(path, "w"))) return;
    fprintf(f, "run,scanline,hblank,hcount,vphase,rcrcount,hphase,hphasecount,reg,byte,value\n");
    unsigned long first = band_n > BAND_RING ? band_n - BAND_RING : 0, from = frames >= 2 ? frames - 2 : 0;
    for (unsigned long i = first; i < band_n; i++)
        if (band_ring[i % BAND_RING].run >= from) band_write_rec(f, &band_ring[i % BAND_RING]);
    band_out[band_nout].f = f; band_out[band_nout].from = from; band_out[band_nout].until = frames + 2;
    band_nout++;
}
static void band_close(int all)
{
    for (unsigned i = 0; i < band_nout; )
        if (all || frames >= band_out[i].until) { fclose(band_out[i].f); band_out[i] = band_out[--band_nout]; }
        else i++;
}

static void film_write(unsigned kind, unsigned address, unsigned value);
static void film_frame_end(void);

/* ---- VDC and VCE writes ---- */
static unsigned long f_bat, f_pat, f_vce, f_satb;
/* The last four writes of each VRAM word: the frame and the value (`dump` writes them as NAME.vhist). */
static struct { uint32_t frame; uint32_t value; } vhist[0x8000][4];
static void wr_hook(uint32_t phys, uint8_t v)
{
    if ((phys >> 13) != 0xFF) return;
    unsigned a = phys & 0x1FFF;
    if (a < 0x800 && !vionear[last_phys]) { uint32_t lo = last_phys >= 40 ? last_phys - 40 : 0; for (uint32_t q = lo; q < last_phys + 24 && q < PHYS; q++) vionear[q] = 1; }
    if (a < 0x400) {
        switch (a & 3) {
        case 0: vdc_sel = v & 31; break;
        case 2:
            vdc_r[vdc_sel] = (vdc_r[vdc_sel] & 0xFF00) | v;
            vdc_lo = v;
            if (vdc_sel == 2) film_vwr_lo = v;
            if ((bands_on || film_active) && vdc_sel >= 6 && vdc_sel <= 8) band_note(vdc_sel, 0, v);
            if (vdc_sel == 0) vdc_mawr = (vdc_mawr & 0xFF00) | v;
            else if (vdc_sel == 5) vdc_cr = (vdc_cr & 0xFF00) | v;
            else if (vdc_sel == 9) vdc_mwr = v;
            break;
        case 3:
            vdc_r[vdc_sel] = (vdc_r[vdc_sel] & 0xFF) | (unsigned)v << 8;
            if ((bands_on || film_active) && ((vdc_sel >= 6 && vdc_sel <= 8) || vdc_sel == 0x13)) band_note(vdc_sel, 1, v);
            if (vdc_sel == 0) vdc_mawr = (vdc_mawr & 0xFF) | (v << 8);
            else if (vdc_sel == 5) vdc_cr = (vdc_cr & 0xFF) | (v << 8);
            else if (vdc_sel == 0x13) { if (film_active) film_write(4, vdc_r[0x13], 0); f_satb++; wl_frame_end(); frame_end_capture(); if (film_active) film_frame_end(); demand_record(); owners_make(); }
            else if (vdc_sel == 0x12) { if (film_active) film_write(3, vdc_r[0x11], vdc_r[0x12]); dem_vram_dma(); }
            else if (vdc_sel == 2) {
                static const unsigned inc[4] = { 1, 32, 64, 128 };
                unsigned bw = 32u << ((vdc_mwr >> 4) & 3), bh = (vdc_mwr & 0x40) ? 64 : 32;
                if (bw > 128) bw = 128;
                if (vdc_mawr < bw * bh) f_bat++; else f_pat++;
                if (vdc_mawr < bw * bh) dem_bat++; else dem_pat++;
                if (vdc_mawr < 0x8000) dem_written[vdc_mawr >> 9] |= 1u << ((vdc_mawr >> 6) & 7);
                if (film_active) film_write(0, vdc_mawr, film_vwr_lo | (unsigned)v << 8);
                if (vdc_mawr < 0x8000) { memmove(vhist[vdc_mawr], vhist[vdc_mawr] + 1, 3 * sizeof vhist[0][0]); vhist[vdc_mawr][3].frame = (uint32_t)frames; vhist[vdc_mawr][3].value = vdc_lo | (uint32_t)v << 8 | 0x10000; }
                vdc_mawr = (vdc_mawr + inc[(vdc_cr >> 11) & 3]) & 0xFFFF;
            }
            break;
        }
    } else if (a < 0x800) {
        if ((a & 7) == 5) f_vce++;
        switch (a & 7) {        /* the colour address is followed whether or not a film is made */
        case 2: film_vce_addr = (film_vce_addr & 0x100) | v; break;
        case 3: film_vce_addr = (film_vce_addr & 0xFF) | (v & 1) << 8; break;
        case 4: if (film_active) film_write(1, film_vce_addr, v); break;
        case 5: if (film_active) film_write(2, film_vce_addr, v); film_vce_addr = (film_vce_addr + 1) & 0x1FF; break;
        }
    } else if (a < 0xC00) {
        if (fpsg && (a & 15) < 10) { uint8_t rec[6] = { (uint8_t)frames, (uint8_t)(frames >> 8), (uint8_t)(frames >> 16), (uint8_t)(frames >> 24), (uint8_t)(a & 15), v }; fwrite(rec, 1, 6, fpsg); }
    }
}

/* ---- the picture ---- */
#define SNAP (131072 + 512 + 1024 + 19 * 4)

/* Which object drew which sprites with which palettes, taken at the moment the game has finished its
 * sprite table and asks the VDC to copy it (the SATB write that follows WriteObjectSprites): the table
 * at VRAM $1000, the patterns and the palette are then one frame's. For each object that drew: its
 * slot, kind, sprite set, frame and attribute byte, its count of sprites with a visible pixel, their
 * box on the screen, and for each palette those pixels use, the colour indices used. */
/* The machine as the game left it at the end of its last finished frame: the moment it asks the VDC to
 * copy the sprite table, the last thing its frame interrupt does. The core's own frame ends some 15
 * lines after the next interrupt has begun, so memory read there is part way into the next frame's
 * work (zFrameBusy is set); `dump` and the owners record use this instead. */
static uint8_t end_ram[33 * 8192 + 8], end_video[SNAP + 64];
static unsigned end_video_len;
static unsigned long end_frame;
static void frame_end_capture(void)
{
    static const uint8_t zero[8192];
    for (unsigned b = 0x68; b <= 0x88; b++) { const uint8_t *q = core_bank(b == 0x88 ? 0xF8 : b); memcpy(end_ram + (b - 0x68) * 8192, q ? q : zero, 8192); }
    for (int i = 0; i < 8; i++) end_ram[33 * 8192 + i] = (uint8_t)core_mpr(i);
    end_video_len = core_snapshot(end_video);
    end_frame = frames;
}

static char owners_line[65536];
static unsigned owners_len, owners_n, last_dw = 256, last_dh = 225;
static void owners_make(void)
{
    const uint8_t *sn = end_video;
    static uint16_t v[32768];
    unsigned pl[256], all[16] = { 0 }, n = 0, dw = last_dw, dh = last_dh;
    const uint8_t *ram = end_ram + 32 * 8192;
    char *o = owners_line, *end = owners_line + sizeof owners_line - 4096;
    static char hudt[16384];             /* the HUD's 8x8 tiles: each one's set of colours */
    char *ht = hudt;
    hudt[0] = 0;

    if (!nemit || end_video_len < SNAP) { nemit = 0; return; }
    for (unsigned i = 0; i < 32768; i++) v[i] = sn[2 * i] | sn[2 * i + 1] << 8;
    for (unsigned i = 0; i < 256; i++) pl[i] = (sn[131584 + 2 * (256 + i)] | sn[131584 + 2 * (256 + i) + 1] << 8) & 0x1FF;
    o += sprintf(o, "\"objs\":[");
    for (unsigned e = 0; e < nemit && o < end; e++) {
        unsigned lo = emit[e].at, hi = e + 1 < nemit ? emit[e + 1].at : 64, slot = emit[e].slot;
        unsigned um[16] = { 0 }, ns = 0, x0 = 9999, y0 = 9999, x1 = 0, y1 = 0;
        if (hi > 64) hi = 64;
        for (unsigned i = lo; i < hi; i++) {
            const uint16_t *t = v + 0x1000 + 4 * i;
            unsigned y = t[0] & 0x3FF, x = t[1] & 0x3FF, p = (t[2] >> 1) & 0x3FF, at = t[3];
            unsigned w = (at & 0x100) ? 32 : 16, cgy = (at >> 12) & 3, h = cgy == 0 ? 16 : cgy == 1 ? 32 : 64, any = 0;
            if (w == 32) p &= ~1u;
            if (h == 32) p &= ~2u; else if (h == 64) p &= ~6u;
            if (x + w <= 32 || x >= 32 + dw || y + h <= 64 || y >= 64 + dh) continue;
            for (unsigned cy = 0; cy < h / 16; cy++)
                for (unsigned cx = 0; cx < w / 16; cx++) {
                    unsigned cell = (p + cx + cy * 2) & 0x3FF;
                    if (cell * 64 >= 0x8000) continue;
                    const uint16_t *c = v + cell * 64;
                    unsigned quad[4] = { 0 };       /* colour indices in each 8x8 quarter of the cell */
                    for (unsigned r = 0; r < 16; r++) { uint16_t a = c[r], b2 = c[16 + r], c2 = c[32 + r], d2 = c[48 + r];
                        for (unsigned xx = 0; xx < 16; xx++) { unsigned ix = ((a >> xx) & 1) | ((b2 >> xx) & 1) << 1 | ((c2 >> xx) & 1) << 2 | ((d2 >> xx) & 1) << 3; if (ix) { um[at & 15] |= 1u << ix; any = 1; quad[(r >> 3) * 2 + (xx >> 3)] |= 1u << ix; } } }
                    if (slot >= 85 && slot <= 87 && ram[0x750 + slot] == 0)
                        for (unsigned k = 0; k < 4; k++) if (quad[k] && ht < hudt + sizeof hudt - 128) {
                            ht += sprintf(ht, "%s[", ht == hudt ? "" : ",");
                            for (unsigned ix = 1, first = 1; ix < 16; ix++) if (quad[k] >> ix & 1) { ht += sprintf(ht, "%s%u", first ? "" : ",", pl[(at & 15) * 16 + ix]); first = 0; }
                            ht += sprintf(ht, "]");
                        }
                }
            if (!any) continue;
            ns++;
            if (x < x0) x0 = x;
            if (y < y0) y0 = y;
            if (x + w > x1) x1 = x + w;
            if (y + h > y1) y1 = y + h;
        }
        if (!ns) continue;
        o += sprintf(o, "[%u,%u,%u,%u,%u,%u,%d,%d,%d,%d,[", slot, ram[0x750 + slot], ram[0xA10 + slot], ram[0xA68 + slot], ram[0xB18 + slot], ns,
                     (int)x0 - 32, (int)y0 - 64, (int)x1 - 32, (int)y1 - 64);
        for (unsigned q = 0, first = 1; q < 16; q++) if (um[q]) { o += sprintf(o, "%s[%u,%u]", first ? "" : ",", q, um[q]); first = 0; all[q] |= um[q]; }
        o += sprintf(o, "]],");
    }
    o += sprintf(o, "null],\"pal\":[");
    for (unsigned i = 0; i < 256; i++) o += sprintf(o, "%s%u", i ? "," : "", pl[i]);
    o += sprintf(o, "],\"hudtiles\":[%s]", hudt);
    for (unsigned q = 0; q < 16; q++) n += all[q] != 0;
    owners_n = n;
    owners_len = (unsigned)(o - owners_line);
    nemit = 0;
}
/* ---- the film (`film on`; see the head of this file) ---- */
#define FILM_SNAP (131072 + 512 + 1024 + 19 * 4)
static FILE *ffilm, *ffilm_pic;
static uint8_t film_snap[FILM_SNAP + 64];
static uint16_t film_prev[65536];
static int film_have_prev;
static uint64_t film_clock0;
static uint8_t *film_w;                     /* the core frame's writes, 9 bytes each */
static size_t film_nw, film_capw;
static uint8_t *film_b;                     /* the core frame's band records, 44 + 8 bytes each */
static size_t film_nb, film_capb;
#define FILM_ENDS 8
static struct { uint32_t frame; uint8_t zp[8192]; uint16_t table[256]; uint8_t nemit; uint8_t slot[128]; uint16_t at[128]; } film_end_rec[FILM_ENDS];
static unsigned film_nends;
static void *film_grow(uint8_t **buf, size_t *cap, size_t need)
{
    if (need > *cap) {
        size_t c = *cap ? *cap * 2 : 65536;
        while (c < need) c *= 2;
        uint8_t *p = realloc(*buf, c);
        if (!p) { fprintf(stderr, "measure: film: out of memory\n"); exit(1); }
        *buf = p; *cap = c;
    }
    return *buf;
}
static void film_write(unsigned kind, unsigned address, unsigned value)
{
    uint32_t dc = (uint32_t)(core_clock() - film_clock0);
    uint8_t *p = (uint8_t *)film_grow(&film_w, &film_capw, (film_nw + 1) * 9) + film_nw * 9;
    p[0] = (uint8_t)kind; p[1] = (uint8_t)address; p[2] = (uint8_t)(address >> 8);
    p[3] = (uint8_t)value; p[4] = (uint8_t)(value >> 8);
    memcpy(p + 5, &dc, 4);
    film_nw++;
}
static void film_band(const struct band_rec *r)
{
    int32_t v[11] = { (int32_t)r->run, r->scanline, r->hblank, r->hcount, r->vphase, r->rcrcount, r->hphase, r->hphasecount,
                      (int32_t)r->reg, (int32_t)r->byte, (int32_t)r->value };
    uint64_t dc = core_clock() - film_clock0;
    uint8_t *p = (uint8_t *)film_grow(&film_b, &film_capb, (film_nb + 1) * 52) + film_nb * 52;
    memcpy(p, v, 44); memcpy(p + 44, &dc, 8);
    film_nb++;
}
/* At the game's frame end, after frame_end_capture: what the record keeps of it. */
static void film_frame_end(void)
{
    if (film_nends == FILM_ENDS) { fprintf(stderr, "measure: film: more than %d frame ends in a core frame\n", FILM_ENDS); exit(1); }
    film_end_rec[film_nends].frame = (uint32_t)end_frame;
    memcpy(film_end_rec[film_nends].zp, end_ram + 32 * 8192, 8192);
    for (unsigned i = 0; i < 256; i++) film_end_rec[film_nends].table[i] = end_video[2 * (0x1000 + i)] | end_video[2 * (0x1000 + i) + 1] << 8;
    film_end_rec[film_nends].nemit = (uint8_t)nemit;
    for (unsigned i = 0; i < nemit; i++) { film_end_rec[film_nends].slot[i] = emit[i].slot; film_end_rec[film_nends].at[i] = emit[i].at; }
    film_nends++;
}
static void film_begin(void)
{
    if (core_snapshot(film_snap) < FILM_SNAP) { fprintf(stderr, "measure: film: the core's video snapshot is short\n"); exit(1); }
    film_clock0 = core_clock();
    film_nw = film_nb = 0; film_nends = 0;
    film_active = 1;
}
static void film_finish(void)
{
    uint64_t clock1 = core_clock();
    uint32_t fr = (uint32_t)frames, nw = (uint32_t)film_nw;
    uint16_t wh[2] = { (uint16_t)frame_w, (uint16_t)frame_h }, ncells = 0, nb = (uint16_t)film_nb;
    static uint16_t v[65536];
    static uint8_t changed[1024];
    film_active = 0;
    if (film_nb > 65535) { fprintf(stderr, "measure: film: too many band records in a core frame\n"); exit(1); }
    for (unsigned i = 0; i < 65536; i++) v[i] = film_snap[2 * i] | film_snap[2 * i + 1] << 8;
    for (unsigned c = 0; c < 1024; c++) {
        changed[c] = !film_have_prev || memcmp(v + 64 * c, film_prev + 64 * c, 128) != 0;
        ncells += changed[c];
    }
    fwrite(&fr, 4, 1, ffilm); fwrite(&film_clock0, 8, 1, ffilm); fwrite(&clock1, 8, 1, ffilm); fwrite(wh, 2, 2, ffilm);
    fwrite(film_snap + 131072, 1, 512 + 1024 + 19 * 4, ffilm);     /* the sprite table, the colours, the registers */
    fwrite(&ncells, 2, 1, ffilm);
    for (uint16_t c = 0; c < 1024; c++) if (changed[c]) { fwrite(&c, 2, 1, ffilm); fwrite(v + 64 * c, 2, 64, ffilm); }
    fwrite(&nw, 4, 1, ffilm); fwrite(film_w, 9, film_nw, ffilm);
    fwrite(&nb, 2, 1, ffilm); fwrite(film_b, 52, film_nb, ffilm);
    { uint8_t n = (uint8_t)film_nends; fwrite(&n, 1, 1, ffilm); }
    for (unsigned e = 0; e < film_nends; e++) {
        fwrite(&film_end_rec[e].frame, 4, 1, ffilm); fwrite(film_end_rec[e].zp, 1, 8192, ffilm); fwrite(film_end_rec[e].table, 2, 256, ffilm);
        fwrite(&film_end_rec[e].nemit, 1, 1, ffilm);
        for (unsigned i = 0; i < film_end_rec[e].nemit; i++) { fwrite(&film_end_rec[e].slot[i], 1, 1, ffilm); fwrite(&film_end_rec[e].at[i], 2, 1, ffilm); }
    }
    memcpy(film_prev, v, sizeof film_prev);
    film_have_prev = 1;
    for (unsigned i = 0; i < frame_w * frame_h; i++) {
        uint8_t rgb[3] = { frame_px[i] >> 16, frame_px[i] >> 8, frame_px[i] };
        fwrite(rgb, 1, 3, ffilm_pic);
    }
}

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

/* One demand.bin record (see the head of this file), from the capture frame_end_capture has just
 * made; then the counts of what was written start again. */
static FILE *fdemand;
static void demand_record(void)
{
    const uint8_t *sn = end_video;
    uint32_t reg2[19];
    uint8_t rec[91];
    static uint16_t satw[256], cellw[64];
    static uint64_t hashes[512];
    unsigned nsat = 0, nh = 0;

    if (!fdemand || end_video_len < SNAP) return;
    for (unsigned i = 0; i < 19; i++) memcpy(&reg2[i], sn + 132608 + 4 * i, 4);
    unsigned cr = reg2[2], hdr = reg2[8], vdw = reg2[10];
    unsigned dw = ((hdr & 0x7F) + 1) * 8, dh = (vdw & 0x1FF) + 1;
    if (dh > 242) dh = 242;
    for (unsigned i = 0; i < 256; i++) satw[i] = sn[2 * (0x1000 + i)] | sn[2 * (0x1000 + i) + 1] << 8;
    for (unsigned i = 0; i < 64; i++)
        if (satw[4 * i] | satw[4 * i + 1] | satw[4 * i + 2] | satw[4 * i + 3]) nsat = i + 1;
    for (unsigned i = 0; i < 64; i++) {
        unsigned y = satw[4 * i] & 0x3FF, x = satw[4 * i + 1] & 0x3FF, p = (satw[4 * i + 2] >> 1) & 0x3FF, at = satw[4 * i + 3];
        unsigned w = (at & 0x100) ? 32 : 16, cgy = (at >> 12) & 3, h = cgy == 0 ? 16 : cgy == 1 ? 32 : 64;
        if (w == 32) p &= ~1u;
        if (h == 32) p &= ~2u; else if (h == 64) p &= ~6u;
        if (x + w <= 32 || x >= 32 + dw || y + h <= 64 || y >= 64 + dh) continue;
        for (unsigned cy = 0; cy < h / 16; cy++)
            for (unsigned cx = 0; cx < w / 16; cx++) {
                unsigned cell = (p + cx + cy * 2) & 0x3FF;
                int blank;
                if (cell * 64 >= 0x8000) { hashes[nh++] = 0; continue; }
                for (unsigned k = 0; k < 64; k++) cellw[k] = sn[2 * (cell * 64 + k)] | sn[2 * (cell * 64 + k) + 1] << 8;
                hashes[nh++] = hash_words(cellw, 64, &blank);
            }
    }
    uint32_t fr = (uint32_t)end_frame, bat = (uint32_t)dem_bat, pat = (uint32_t)dem_pat, vdma = (uint32_t)dem_vdma;
    const uint8_t *zp = end_ram + 32 * 8192;
    memcpy(rec + 0, &fr, 4);
    rec[4] = zp[0x32]; rec[5] = zp[0x30];
    rec[6] = (uint8_t)cr; rec[7] = (uint8_t)(cr >> 8);
    rec[8] = (uint8_t)dw; rec[9] = (uint8_t)(dw >> 8);
    rec[10] = (uint8_t)dh; rec[11] = (uint8_t)(dh >> 8);
    memcpy(rec + 12, &bat, 4); memcpy(rec + 16, &pat, 4); memcpy(rec + 20, &vdma, 4);
    memcpy(rec + 24, dem_written, 64);
    rec[88] = (uint8_t)nsat;
    rec[89] = (uint8_t)nh; rec[90] = (uint8_t)(nh >> 8);
    fwrite(rec, 1, sizeof rec, fdemand);
    fwrite(satw, 2, 4 * nsat, fdemand);
    fwrite(hashes, 8, nh, fdemand);
    memset(dem_written, 0, sizeof dem_written);
    dem_bat = dem_pat = dem_vdma = 0;
}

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
    last_dw = dw; last_dh = dh;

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
    unsigned bgused[16] = { 0 }, bgdist = 0;   /* per background palette: the colour indices its visible pixels use */
    static uint16_t bgsets[1024][16];       /* the distinct colour sets of the visible tiles: count, then colours */
    static uint64_t bgseth[1024];
    unsigned nbgsets = 0;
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
            if (t * 16 < 0x8000) {
                const uint16_t *c = vram + t * 16;
                unsigned tm = 0;
                for (unsigned r = 0; r < 8; r++) { unsigned lo = c[r], hi = c[8 + r];
                    for (unsigned xx = 0; xx < 8; xx++) tm |= 1u << (((lo >> xx) & 1) | ((lo >> (8 + xx)) & 1) << 1 | ((hi >> xx) & 1) << 2 | ((hi >> (8 + xx)) & 1) << 3); }
                bgused[e >> 12] |= tm;
                if (tm & 0xFFFE) {
                    uint16_t cs[16]; unsigned nc = 0; uint64_t hh = 1469598103934665603ull;
                    for (unsigned ix = 1; ix < 16; ix++) if (tm >> ix & 1) { unsigned col = pal[(e >> 12) * 16 + ix], k = 0; while (k < nc && cs[k] != col) k++; if (k == nc) cs[nc++] = (uint16_t)col; }
                    for (unsigned i2 = 1; i2 < nc; i2++) { uint16_t t2 = cs[i2]; unsigned j2 = i2; while (j2 && cs[j2 - 1] > t2) { cs[j2] = cs[j2 - 1]; j2--; } cs[j2] = t2; }
                    for (unsigned k = 0; k < nc; k++) hh = (hh ^ cs[k]) * 1099511628211ull;
                    unsigned k = 0;
                    while (k < nbgsets && bgseth[k] != hh) k++;
                    if (k == nbgsets && nbgsets < 1024) { bgseth[nbgsets] = hh; bgsets[nbgsets][0] = (uint16_t)nc; memcpy(bgsets[nbgsets] + 1, cs, nc * 2); nbgsets++; }
                }
            }
            vispal |= 1u << (e >> 12);
        }
    vistiles = bgt.n; viscont = bgc.n;
    for (unsigned q = 0; q < 16; q++) if (bgused[q] & 0xFFFE) bgdist++;
    set_add(&bcols, 0x1000 | pal[0]); set_add(&cols, 0x1000 | pal[0]);
    for (unsigned q = 0; q < 16; q++) if (vispal >> q & 1)
        for (unsigned c = 1; c < 16; c++) { set_add(&bcols, 0x1000 | pal[q * 16 + c]); set_add(&cols, 0x1000 | pal[q * 16 + c]); }

    /* owners.jsonl: the record made when the game finished its sprite table (owners_make), kept for
     * frames over the SNES's 8 sprite palettes, frames with more than 6 background palettes, and every
     * 30th frame; with it the background's palettes and the colour indices their visible pixels use. */
    if (fowners && owners_len && (owners_n > 8 || bgdist > 6 || frames % 30 == 0)) {
        fprintf(fowners, "{\"f\":%lu,\"n\":%u,%s,\"bg\":[", frames, owners_n, owners_line);
        for (unsigned q = 0, first = 1; q < 16; q++) if (bgused[q] & 0xFFFE) { fprintf(fowners, "%s[%u,%u]", first ? "" : ",", q, bgused[q] & 0xFFFE); first = 0; }
        fprintf(fowners, "],\"bgtiles\":[");
        for (unsigned k = 0; k < nbgsets; k++) { fprintf(fowners, "%s[", k ? "," : ""); for (unsigned c2 = 0; c2 < bgsets[k][0]; c2++) fprintf(fowners, "%s%u", c2 ? "," : "", bgsets[k][1 + c2]); fprintf(fowners, "]"); }
        fprintf(fowners, "],\"bgpal\":[");
        for (unsigned i = 0; i < 256; i++) fprintf(fowners, "%s%u", i ? "," : "", pal[i]);
        fprintf(fowners, "]}\n");
    }
    owners_len = 0;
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
    while (n--) { if (film_on) film_begin(); core_run(); frames++; if (film_active) film_finish(); picture(); rows(); if (band_nout) band_close(0); }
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
            char path[4096];
            FILE *f;
            if (!end_video_len) { fprintf(stderr, "measure: %s:%d: dump: the game has not finished a frame yet\n", script, ln); return 2; }
            snprintf(path, sizeof path, "%s/%s.ram", out_dir, a1);
            if ((f = fopen(path, "wb"))) { fwrite(end_ram, 1, sizeof end_ram, f); fclose(f); }
            snprintf(path, sizeof path, "%s/%s.video", out_dir, a1);
            if ((f = fopen(path, "wb"))) { fwrite(end_video, 1, end_video_len, f); fclose(f); }
            snprintf(path, sizeof path, "%s/%s.vhist", out_dir, a1);
            if ((f = fopen(path, "wb"))) { fwrite(vhist, 1, sizeof vhist, f); fclose(f); }
            snprintf(path, sizeof path, "%s/%s.frame", out_dir, a1);
            if ((f = fopen(path, "wb"))) { uint64_t fr[2] = { frames, end_frame }; fwrite(fr, 8, 2, f); fclose(f); }
            if (bands_on) band_open(a1);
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
        else if (!strcmp(cmd, "bands") && k == 2) {
            bands_on = !strcmp(a1, "on");
            if (bands_on && !fbands) {
                char path[4096];
                snprintf(path, sizeof path, "%s/bands.csv", out_dir);
                if ((fbands = fopen(path, "w")))
                    fprintf(fbands, "run,scanline,hblank,hcount,vphase,rcrcount,hphase,hphasecount,reg,byte,value\n");
            }
        }
        else if (!strcmp(cmd, "trace") && k >= 2) {
            char a2[4096] = "", a3[64] = "";
            int m = sscanf(line, "%*s %*s %4095s %63s", a2, a3);
            if (!strcmp(a1, "list") && m >= 1) { if (tr_on || tr_load(a2)) { fprintf(stderr, "measure: %s:%d: trace list\n", script, ln); return 2; } }
            else if (!strcmp(a1, "window") && m == 2) { tr_from = strtoul(a2, NULL, 10); tr_until = strtoul(a3, NULL, 10); }
            else if (!strcmp(a1, "cases") && m >= 1) tr_cap = (unsigned)strtoul(a2, NULL, 10);
            else if (!strcmp(a1, "writes") && m == 2 && tr_on && !wl_f) {
                char path[4400]; uint16_t ver = 1;
                wl_from = strtoul(a2, NULL, 10); wl_until = strtoul(a3, NULL, 10);
                snprintf(path, sizeof path, "%s/writes.bin", tr_dir);
                if (!(wl_f = fopen(path, "wb"))) return 2;
                fwrite("RONDOWRT", 1, 8, wl_f); fwrite(&ver, 2, 1, wl_f);
            }
            else if (!strcmp(a1, "all") && m >= 1 && tr_on) {
                unsigned bank, addr; char path[4400];
                if (sscanf(a2, "%x:%x", &bank, &addr) != 2 || !tr_entry[(bank & 0xFF) << 13 | (addr & 0x1FFF)]) {
                    fprintf(stderr, "measure: %s:%d: trace all: %s is not in the list\n", script, ln, a2); return 2; }
                tr_all = tr_entry[(bank & 0xFF) << 13 | (addr & 0x1FFF)] - 1;
                snprintf(path, sizeof path, "%s/all.bin", tr_dir);
                if (!(tr_all_f = fopen(path, "wb"))) return 2;
                fwrite("RONDOALL", 1, 8, tr_all_f);
            }
            else { fprintf(stderr, "measure: %s:%d: trace list FILE | window FROM UNTIL | cases N\n", script, ln); return 2; }
        }
        else if (!strcmp(cmd, "film") && k == 2) {
            film_on = !strcmp(a1, "on");
            if (film_on && !ffilm) {
                char path[4096];
                snprintf(path, sizeof path, "%s/film.bin", out_dir);
                ffilm = fopen(path, "wb");
                snprintf(path, sizeof path, "%s/film.pic", out_dir);
                ffilm_pic = fopen(path, "wb");
                if (!ffilm || !ffilm_pic) { fprintf(stderr, "measure: cannot write the film to %s\n", out_dir); return 2; }
                { uint16_t ver = 1; fwrite("RONDOFLM", 1, 8, ffilm); fwrite(&ver, 2, 1, ffilm); }
                fwrite("RONDOPIC", 1, 8, ffilm_pic);
            }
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
    snprintf(path, sizeof path, "%s/owners.jsonl", out_dir);
    fowners = fopen(path, "w");
    snprintf(path, sizeof path, "%s/psg.bin", out_dir);
    fpsg = fopen(path, "wb");
    snprintf(path, sizeof path, "%s/sound.csv", out_dir);
    fsound = fopen(path, "w");
    snprintf(path, sizeof path, "%s/demand.bin", out_dir);
    if ((fdemand = fopen(path, "wb"))) {
        static const char layout[] = "frame u32, tick u8, mode u8, cr u16, dw u16, dh u16, bat_w u32, pat_w u32, vdma_w u32, "
                                     "written u8[64], nsat u8, nhash u16; sat u16[4 * nsat]; hash u64[nhash]";
        uint16_t hv[3] = { 1, 91, (uint16_t)(sizeof layout - 1) };
        fwrite("RONDODMD", 1, 8, fdemand);
        fwrite(hv, 2, 3, fdemand);
        fwrite(layout, 1, sizeof layout - 1, fdemand);
    }
    if (fsound) fprintf(fsound, "frame,command,taken\n");
    if (!fcsv || !fmarks) { fprintf(stderr, "measure: cannot write to %s\n", out_dir); return 1; }
    fprintf(fcsv, "frame,busy,total,bat_w,pat_w,vce_w,satb,dw,dh,mwr,cr,emu_w,emu_h,nvis,cells,obj16,objmix,maxpx,maxobj,spal,scols,"
                  "bgvis_tiles,bgvis_content,bgall_tiles,bgvis_pal,bgall_pal,bcols,cols,miss128,miss96,tmax,big,pad,c_spr,c_card,c_snd,s_all,s_spr,s_card,s_snd,s_blk,s_vio,sdist,sbins,s_sa1\n");
    last_clock = core_clock();
    tr_lib = lib;
    int rc = run_script(script, 0);
    tr_finish();
    band_close(1);
    if (fbands) fclose(fbands);
    if (ffilm) fclose(ffilm);
    if (ffilm_pic) fclose(ffilm_pic);
    fclose(fcsv); fclose(fmarks); if (fover) fclose(fover); if (fpsg) fclose(fpsg); if (fsound) fclose(fsound); if (fowners) fclose(fowners); if (fdemand) fclose(fdemand);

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
