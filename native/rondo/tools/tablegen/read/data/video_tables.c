/*
 * video_tables.c: the screen timing tables of the resident kernel. VceControlTable, VdcHsrTable and VdcHdrTable are the
 * original's names (config/rondo/symbols.csv); a table's place is written here and nowhere else.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data_internal.h"
#include "data/video_tables.h"
#include "system/dev_state.h"

#define MAP_PLACE_ROWS 64u              /* the map's rows in every screen (64 x 64, 32 x 64 or 128 x 64 entries) */

#define VCE_CONTROL_TABLE 0x43CEu       /* a byte a mode (the colour encoder's control) */
#define VDC_HDR_TABLE 0x43D4u           /* a word a mode (the display register) */

#define ENCODER_CLOCK_MASK 0x03u       /* the encoder's control byte: bits 0 and 1 are the dot clock (0 256, 1 341, 2 and 3 512) */
#define ENCODER_CLOCK_FLIPPED 0x04u     /* the frame writes the byte with this bit flipped: it takes no part in the clock */
#define DISPLAY_WIDTH_MASK 0x7Fu        /* the display register's low seven bits: the width in tiles less one */
#define TILE_PIXELS 8u

/*
 * @routine 0043:31C WriteScreenTiming
 * WHAT IT DOES: The screen's set-up for a mode: the display width and borders and the encoder's dot clock.
 */
ScreenSetup screen_setup(unsigned mode)
{
    unsigned encoder = (kernel8(VCE_CONTROL_TABLE + (mode % SCREEN_MODES)) ^ ENCODER_CLOCK_FLIPPED) & ENCODER_CLOCK_MASK;
    unsigned display = kernel16(VDC_HDR_TABLE + 2u * (mode % SCREEN_MODES));
    ScreenSetup setup;

    setup.width = ((display & DISPLAY_WIDTH_MASK) + 1u) * TILE_PIXELS;
    setup.pixel_clock = encoder == 0 ? PIXEL_CLOCK_256 : encoder == 1 ? PIXEL_CLOCK_341 : PIXEL_CLOCK_512;
    setup.lines = 0;
    return setup;
}

/* ---- places in video memory ---- */
#define MAP_WORDS 0x1000u               /* in a VRAM list or copy list, a word address below this is a map entry, from here up a tile word */
#define MAP_WORD_TILE_MASK 0x0FFFu
#define MAP_WORD_PALETTE_SHIFT 12

MapPlace map_place_of(unsigned entry, unsigned columns)
{
    MapPlace p = { entry % columns, entry / columns };

    if (p.row >= MAP_PLACE_ROWS) {              /* past the map's 64 rows: a VRAM address of patterns, never a map entry (said, never silent) */
        static unsigned said;

        if (said++ < 32)
            fprintf(stderr, "rondo: VRAM address %04X taken as a map place is past the map (row %u): a pattern address read as a map entry\n",
                    entry, p.row);
    }

    return p;
}

TileWord tile_word_of(unsigned address)
{
    TileWord t = { address / 16u, address % 16u };

    return t;
}

npce_map_entry map_entry_from_word(uint16_t word)
{
    npce_map_entry e;

    e.tile = (uint16_t)(word & MAP_WORD_TILE_MASK);
    e.palette = (uint8_t)(word >> MAP_WORD_PALETTE_SHIFT);
    return e;
}

uint16_t map_entry_word(npce_map_entry entry)
{
    return (uint16_t)((entry.tile & MAP_WORD_TILE_MASK) | (unsigned)entry.palette << MAP_WORD_PALETTE_SHIFT);
}

static const unsigned raster_table_at[] = {
    [RASTER_EFFECT6_BANDS] = 0x46A6u,
    [RASTER_EFFECT6_Y_ADDS] = 0x46ABu,
    [RASTER_EFFECT6_LINES] = 0x46B0u,
    [RASTER_EFFECT7_Y_ADDS] = 0x4724u,
    [RASTER_EFFECT8_BANDS] = 0x4832u,
    [RASTER_EFFECT8_Y_ADDS] = 0x4833u,
    [RASTER_EFFECT8_LINES] = 0x4838u,
    [RASTER_FLICKER_MASKS] = 0x483Bu,
    [RASTER_EFFECT12_BANDS] = 0x4931u,
    [RASTER_EFFECT12_Y_ADDS] = 0x4934u,
    [RASTER_EFFECT12_LINES] = 0x4935u,
    [RASTER_EFFECT13_BANDS] = 0x49C0u,
    [RASTER_EFFECT13_Y_ADDS] = 0x49C3u,
    [RASTER_EFFECT13_LINES] = 0x49CCu,
    [RASTER_WATER_WAVE] = 0x4AA1u,
    [RASTER_EFFECT16_BANDS] = 0x4B14u,
    [RASTER_EFFECT16_Y_ADDS] = 0x4B18u,
    [RASTER_EFFECT16_LINES] = 0x4B1Cu,
    [RASTER_EFFECT17_BANDS] = 0x4B84u,
    [RASTER_EFFECT17_Y_ADDS] = 0x4B89u,
    [RASTER_EFFECT17_LINES] = 0x4B8Au,
    [RASTER_DEEP_WAVE] = 0x4EA0u,
    [RASTER_EFFECT30_BANDS] = 0x5093u,
    [RASTER_EFFECT30_Y_ADDS] = 0x5096u,
    [RASTER_EFFECT30_LINES] = 0x5097u,
};

uint8_t raster_table_byte(RasterTable table, unsigned index)
{
    return kernel8(raster_table_at[table] + index);
}

/* ---- the VRAM lists ----
   Entry (six bytes): the source's bank, flags, the write address (two bytes), the source address (two bytes); flags bit 7 set: a
   word copy, with one more byte, the number of blocks of sixteen words (0 is 256); else a stream of commands at the source. Flags
   bit 0: an address-add command keeps its high byte whole. The list ends at a bank byte of $FF.
   Stream commands: $FF end; $FE add the two bytes to the last address set and write there (the high byte masked to four bits
   unless the flags' bit 0); $FD set the write address and the kept address; $00 pairs: a count (0 is 256), a fixed high byte,
   then that many low bytes; $01 to $7F repeat: that count of one word (low, high); $80 to $FC: the count less $80 of words (low,
   high each), inline. */
#define LIST_END 0xFF
#define STREAM_END 0xFF
#define STREAM_ADDRESS_ADD 0xFE
#define STREAM_ADDRESS 0xFD
#define FLAG_WORDS 0x80
#define FLAG_WHOLE_HIGH 0x01
#define BANK_SHIFT_FIRST 0x28           /* banks from here to the next limit are lowered unless the idle flag's bit 0 is set */
#define BANK_SHIFT_LIMIT 0x30
#define BANK_SHIFT 0x18
#define BANK_REPLACEMENT 0x31           /* bank 0, when the idle flag's bit 0 is set */
#define SOURCE_FIRST (40u * 1024u)      /* a source address lies in the two windows above the scene's first */
#define SOURCE_LIMIT (56u * 1024u)
#define RUNNER_FIRST (32u * 1024u)      /* or in the window below them, where the list runner itself is mapped while it runs */
#define RUNNER_BANK 4                   /* the runner's bank (the overlay at sector 00C5, run from bank $6C): scene 4's first read
                                           puts it there, and VramListRun maps only the entry's banks above it */
#define BLOCK_WORDS 16u
#define VRAM_ADDRESS_MASK 0x7FFFu       /* video memory is 32,768 words: an address runs round */
#define UPLOAD_WORDS_MAX (256u * BLOCK_WORDS)

static uint16_t write_at;               /* the video memory's write address now */
STATE_KEEP(write_at);
static uint16_t kept_at;                /* the last address a list or stream set */
STATE_KEEP(kept_at);
static uint16_t upload_words[UPLOAD_WORDS_MAX];
static npce_map_entry upload_entries[UPLOAD_WORDS_MAX];
static VramUploadFn upload_to;
static unsigned upload_columns;         /* the map's width the uploads' map entries are places at */
STATE_KEEP(upload_columns);

/* `count` words of `upload_words` written from the write address on. In a list the words below $1000 are map entries, those from
   there up tile words (the dump of the front end's lists: the map's text rows and entries at $0000 to $0FFF, the tiles' blocks at
   $1100 and up); a run that reaches the end of video memory goes on at its start as the address does, or passes from the map to
   the tiles, as separate uploads. */
static void upload_run(unsigned count)
{
    unsigned done = 0;

    while (done < count) {
        unsigned left = count - done;
        VramUpload u;

        memset(&u, 0, sizeof u);
        if (write_at < MAP_WORDS) {
            unsigned n = left < MAP_WORDS - write_at ? left : MAP_WORDS - write_at;

            for (unsigned i = 0; i < n; i++)
                upload_entries[i] = map_entry_from_word(upload_words[done + i]);
            u.in_map = true;
            u.map = map_place_of(write_at, upload_columns);
            u.count = n;
            u.entries = upload_entries;
            upload_to(&u);
            write_at = (uint16_t)((write_at + n) & VRAM_ADDRESS_MASK);
            done += n;
        } else {
            unsigned room = VRAM_ADDRESS_MASK + 1u - write_at;
            unsigned n = left < room ? left : room;

            u.tile = tile_word_of(write_at);
            u.count = n;
            u.words = upload_words + done;
            upload_to(&u);
            write_at = (uint16_t)((write_at + n) & VRAM_ADDRESS_MASK);
            done += n;
        }
    }
}

/* One stream of commands from `p`, with the entry's flags. */
static void run_commands(const uint8_t *p, uint8_t flags)
{
    for (;;) {
        uint8_t command = p[0];
        unsigned count;

        if (command == STREAM_END)
            return;
        if (command == 0) {                         /* pairs */
            count = p[1] ? p[1] : 256;
            for (unsigned i = 0; i < count; i++)
                upload_words[i] = (uint16_t)(p[3 + i] | p[2] << 8);
            upload_run(count);
            p += 3 + count;
        } else if (!(command & 0x80)) {             /* a word repeated */
            for (unsigned i = 0; i < command; i++)
                upload_words[i] = (uint16_t)(p[1] | p[2] << 8);
            upload_run(command);
            p += 3;
        } else if (command == STREAM_ADDRESS_ADD) {
            unsigned sum = (unsigned)(p[1] | p[2] << 8) + kept_at;

            write_at = (uint16_t)(flags & FLAG_WHOLE_HIGH ? sum : sum & 0x0FFF);
            p += 3;
        } else if (command == STREAM_ADDRESS) {
            kept_at = write_at = (uint16_t)(p[1] | p[2] << 8);
            p += 3;
        } else {                                    /* inline words */
            count = command & 0x7F;
            for (unsigned i = 0; i < count; i++)
                upload_words[i] = (uint16_t)(p[1 + 2 * i] | p[2 + 2 * i] << 8);
            upload_run(count);
            p += 1 + 2 * count;
        }
    }
}

/* The source of an entry: in the two banks its bank byte names (already lowered as the list loop does), mapped at $A000 and $C000;
   below them, in the runner's own bank at $8000, which the original read there; NULL elsewhere. */
static const uint8_t *vram_source(uint8_t bank, uint16_t address)
{
    if (address >= RUNNER_FIRST && address < SOURCE_FIRST)
        return loaded_bank(RUNNER_BANK) + (address - RUNNER_FIRST);
    if (address < SOURCE_FIRST || address >= SOURCE_LIMIT)
        return 0;
    return loaded_bank(bank) + (address - SOURCE_FIRST);
}

void vram_list_uploads(VramList list, bool idle, unsigned map_columns, VramUploadFn put)
{
    const uint8_t *p = list.entries;

    if (!p)
        return;
    upload_to = put;
    upload_columns = map_columns;
    while (p[0] != LIST_END) {
        uint8_t bank = p[0];
        uint8_t flags = p[1];
        const uint8_t *source;

        if (bank == 0 && idle)
            bank = BANK_REPLACEMENT;
        if (bank >= BANK_SHIFT_FIRST && bank < BANK_SHIFT_LIMIT && !idle)
            bank = (uint8_t)(bank - BANK_SHIFT);
        kept_at = write_at = (uint16_t)(p[2] | p[3] << 8);
        source = vram_source(bank, (uint16_t)(p[4] | p[5] << 8));
        if (getenv("RONDO_DEV_TRACE")) {         /* a development aid: each entry, and whether its source holds anything */
            unsigned set = 0;

            for (unsigned i = 0; source && i < 32; i++)
                set += source[i] != 0;
            fprintf(stderr, "trace: video list entry bank %02X flags %02X to %04X from %02X%02X: %s, %u of the first 32 bytes non-zero\n",
                    (unsigned)bank, (unsigned)flags, (unsigned)write_at, (unsigned)p[5], (unsigned)p[4],
                    source ? "resolved" : "NOT resolved", set);
        }
        if (!source) {
            fprintf(stderr, "rondo: a VRAM list's source (%02X%02X) lies outside its banks\n", p[5], p[4]);
            p += (flags & FLAG_WORDS) ? 7 : 6;
            continue;
        }
        if (flags & FLAG_WORDS) {
            unsigned blocks = p[6] ? p[6] : 256;
            unsigned count = blocks * BLOCK_WORDS;

            for (unsigned i = 0; i < count; i++)
                upload_words[i] = (uint16_t)(source[2 * i] | source[2 * i + 1] << 8);
            upload_run(count);
            p += 7;
        } else {
            run_commands(source, flags);
            p += 6;
        }
    }
}

/* ---- the lists of copies ----
   An entry is a code and its operands: a code with the top bit set ends the list, 0 holds (its hold, two bytes), 2 starts the list
   over (one byte), 1 copies from a shifted place (the read address's low nibble and the write address's high nibble are one byte;
   five bytes) and any other copies from a plain place (six bytes). */
#define COPY_CODE_HOLD 0
#define COPY_CODE_SHIFTED 1
#define COPY_CODE_RESTART 2

/* The tile or map copy a step of the list at `place` makes: the list holds word addresses, and a copy from the tiles' words ($1000
   up) is of tile words, one from below it of map entries (the dump of the front end's copy lists: lists 0 and 1 copy from $1500 and
   up to $1440 and to $0FF0, the cursor tile's words; lists 2 to 7 copy map entries $0225 to $0425 to $0564 and $0575). */
static void copy_places(CopyStep *step, unsigned from, unsigned to, unsigned columns)
{
    step->from_tiles = from >= MAP_WORDS;
    step->to_tiles = to >= MAP_WORDS;
    if (step->from_tiles)
        step->tile_from = tile_word_of(from);
    else
        step->map_from = map_place_of(from, columns);
    if (step->to_tiles)
        step->tile_to = tile_word_of(to);
    else
        step->map_to = map_place_of(to, columns);
}

CopyStep copy_step_decode(const uint8_t *entry, uint16_t place, unsigned columns)
{
    CopyStep step;
    uint8_t op = entry[0];

    memset(&step, 0, sizeof step);
    step.kind = COPY_STEP_END;
    step.next = place;
    if (op & 0x80)
        return step;
    if (op == COPY_CODE_HOLD) {
        step.kind = COPY_STEP_HOLD;
        step.hold = entry[1];
        step.next = (uint16_t)(place + 2);
    } else if (op == COPY_CODE_RESTART) {
        step.kind = COPY_STEP_RESTART;
    } else if (op == COPY_CODE_SHIFTED) {
        step.kind = COPY_STEP_COPY;
        copy_places(&step, (unsigned)((entry[3] & 0xF0) | entry[1] << 8), (unsigned)(((entry[3] & 0x0F) << 4) | entry[2] << 8), columns);
        step.count = entry[4];
        step.next = (uint16_t)(place + 5);
    } else {
        step.kind = COPY_STEP_COPY;
        copy_places(&step, (unsigned)(entry[1] | entry[2] << 8), (unsigned)(entry[3] | entry[4] << 8), columns);
        step.count = entry[5];
        step.next = (uint16_t)(place + 6);
    }
    return step;
}

/* ---- the object sprites' tables ---- */
#define SPRITE_BANK 0x0A                /* the bank the frame's last call maps: the sprite code's bank, whose tables are read here */
#define SPRITE_WINDOW (32u * 1024u)     /* the address its tables' pointers are counted from */
/* The windows the frame interrupt (0043 FrameInterrupt) maps as it calls the sprite writer: MPR3 the base bank ($6000), MPR4 the
   sprite code's bank $0A ($8000), MPR5 bank 7 ($A000). The sets' frame tables lie in all three: stage 0's set 6 at $AAC4, sets 4, 7
   and 8 at $6000 to $6CB8. */
#define SPRITE_WINDOW_6000 0x6000u
#define SPRITE_WINDOW_A000 0xA000u
#define SPRITE_BANK_6000 0x00
#define SPRITE_BANK_A000 0x07
#define WINDOW_BYTES (8u * 1024u)
#define MIRROR_TABLE 0x19Fu             /* the tables' places in that bank: mirrored X by width, least X by width, */
#define X_MIN_TABLE 0x1A1u
#define SET_TABLE 0x1A3u                /* the sprite sets' frame tables, */
#define ORDER_TABLE 0x1B5u              /* and the order lists by stage value */
#define PART_BYTES 5

static const uint8_t *sprite_at(unsigned offset)
{
    return loaded_bank(SPRITE_BANK) + offset;
}

/* A pointer the tables hold, as the place it names in the bank its window maps, or NULL outside the three windows (said, never
   silent). */
static const uint8_t *sprite_pointed(const uint8_t *word)
{
    unsigned address = (unsigned)(word[0] | word[1] << 8);

    if (address >= SPRITE_WINDOW_6000 && address < SPRITE_WINDOW_6000 + WINDOW_BYTES)
        return loaded_bank(SPRITE_BANK_6000) + (address - SPRITE_WINDOW_6000);
    if (address >= SPRITE_WINDOW && address < SPRITE_WINDOW + WINDOW_BYTES)
        return sprite_at(address - SPRITE_WINDOW);
    if (address >= SPRITE_WINDOW_A000 && address < SPRITE_WINDOW_A000 + WINDOW_BYTES)
        return loaded_bank(SPRITE_BANK_A000) + (address - SPRITE_WINDOW_A000);
    {
        static unsigned said;

        if (address != 0 && said++ < 32)
            fprintf(stderr, "rondo: a sprite table pointer %04X is outside the windows the sprite writer has mapped: no parts\n", address);
    }
    return 0;
}

/* The description of a frame: its part count, then its parts; NULL where the set or the frame has none. */
static const uint8_t *sprite_description(uint8_t set, uint8_t frame)
{
    const uint8_t *frames = sprite_pointed(sprite_at(SET_TABLE + (((unsigned)set << 1) & 0xFFu)));

    return frames ? sprite_pointed(frames + 2u * frame) : 0;
}

unsigned sprite_frame_parts(uint8_t set, uint8_t frame)
{
    const uint8_t *description = sprite_description(set, frame);

    return description ? description[0] : 0;
}

SpritePart sprite_frame_part(uint8_t set, uint8_t frame, unsigned index)
{
    const uint8_t *part = sprite_description(set, frame) + 1 + index * PART_BYTES;
    SpritePart p = { part[0], part[1], part[2], part[3], part[4] };

    return p;
}

uint8_t sprite_mirror_x(unsigned wide)
{
    return sprite_at(MIRROR_TABLE)[wide];
}

uint8_t sprite_least_x(unsigned wide)
{
    return sprite_at(X_MIN_TABLE)[wide];
}

bool sprite_draw_order(uint8_t value, uint8_t order[SPRITE_ORDER_ENTRIES])
{
    const uint8_t *list = sprite_pointed(sprite_at(ORDER_TABLE + (((unsigned)value << 1) & 0xFFu)));

    if (!list)
        return false;
    for (unsigned i = 0; i < SPRITE_ORDER_ENTRIES; i++)
        order[i] = list[i];
    return true;
}
