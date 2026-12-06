/*
 * menu_tables.c: the front end's overlay tables, read from the overlay's bytes by their places in it. This is the one
 * file that knows where each table lies (menu_tables.h).
 *
 * The overlay is scene 4's first read: eight sectors, the title and attract code of sectors $C1 to $C4 and, after
 * them, the scene's list and effect code. A table lies at the offset its run address gives from $8000.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/menu_tables.h"
#include "system/dev_state.h"

enum {
    OVERLAY_SCENE = 4,                  /* the scene whose first read is the front end's overlay */
    OVERLAY_BYTES = 8 * 2048,
    BASE = 0x8000,                      /* where the original ran the overlay */
    SCRIPT_LENGTHS_AT = 0x87F0,
    SCRIPT_ATTRACT_AT = 0x8F98,
    SCRIPT_RESTART_AT = 0x9192,
    FRAME_LISTS_AT = 0x8EED,
    DEBRIS_AT = 0x8BFE,
    SLIDE_SPEEDS_AT = 0x89E8,           /* the X speeds' high bytes, then the Y speeds' */
    STAGE_VOICES_AT = 0x8268,
    STAGE_STAGES_AT = 0x82BE,
    STAGE_STRINGS_AT = 0x82D5,          /* the words that point to each entry's string */
    START_STAGES_AT = 0x9574,
    START_STAGES_HELD_AT = 0x9581,
    EFFECT_BASE = 0x2000,               /* the effect code and tables are the overlay's second half: bank 6C, whose
                                           addresses run from $8000 */
    EFFECT_LIST_POINTER = 0x9400,       /* words in the overlay that name the tables of lists */
    EFFECT_FADE_POINTER = 0x9402,
    EFFECT_SHADE_POINTER = 0x9404,
    EFFECT_COLOUR_POINTER = 0x9406,
    EFFECT_LIST_NEGATIVE = 0x8A84,      /* the tables a list number with its top bit set picks from */
    EFFECT_FADE_NEGATIVE = 0x9444,
    EFFECT_COLOUR_NEGATIVE = 0x8A84,
    EFFECT_FLASH_COLOURS = 0x86D3,
    EFFECT_FLASH_PALETTES = 0x8753,
    CHANNEL_LISTS_POINTER = 0x9800,     /* a word that names the table of the lists a kind 1 channel plays */
    VRAM_LIST_POINTER = 0x9802,         /* the word that names the table of video-memory lists (numbers below $80) */
    VRAM_LIST_SECOND = 0x8360,          /* the table for numbers from $80 */
    COPY_LISTS = 0x829F             /* the table of the lists a kind 3 channel steps */
};

static uint8_t overlay[OVERLAY_BYTES];
STATE_KEEP(overlay);
static bool loaded;
STATE_KEEP(loaded);

void menu_tables_load(void)
{
    SceneStep steps[32];
    unsigned count, i;

    if (loaded)
        return;
    count = scene_steps(OVERLAY_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (scene_read(&steps[i], overlay, OVERLAY_BYTES) != OVERLAY_BYTES) {
            fprintf(stderr, "menu: the front end's overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        loaded = true;
        return;
    }
    fprintf(stderr, "menu: the front end's overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

static uint8_t at(unsigned address)
{
    menu_tables_load();
    if (address < BASE || address - BASE >= OVERLAY_BYTES) {
        fprintf(stderr, "menu: a read outside the front end's overlay\n");
        exit(1);
    }
    return overlay[address - BASE];
}

unsigned menu_script_start(ScriptStart which)
{
    return which == SCRIPT_ATTRACT ? SCRIPT_ATTRACT_AT - BASE : SCRIPT_RESTART_AT - BASE;
}

uint8_t menu_script_byte(unsigned position)
{
    return at(BASE + position);
}

uint8_t menu_script_length(uint8_t command)
{
    return at(SCRIPT_LENGTHS_AT + command);
}

const uint8_t *menu_frame_list(unsigned list)
{
    unsigned word = FRAME_LISTS_AT + 2 * list;

    return &overlay[(at(word) | at(word + 1) << 8) - BASE];
}

DebrisPiece menu_debris(unsigned piece)
{
    unsigned from = DEBRIS_AT + 4 * piece;
    DebrisPiece p;

    p.x = at(from);
    p.y = at(from + 1);
    p.y_speed_whole = at(from + 2);
    p.frame = at(from + 3);
    return p;
}

uint8_t menu_slide_speed(unsigned axis, unsigned argument)
{
    return at(SLIDE_SPEEDS_AT + 2 * axis + argument);
}

uint8_t menu_stage_select_stage(unsigned entry)
{
    return at(STAGE_STAGES_AT + entry);
}

const uint8_t *menu_stage_select_string(unsigned entry)
{
    unsigned address = at(STAGE_STRINGS_AT + 2 * entry) | at(STAGE_STRINGS_AT + 2 * entry + 1) << 8;

    at(address);                        /* a string outside the overlay is said once and answered with nothing */
    return &overlay[address - BASE];
}

uint8_t menu_stage_select_voice(unsigned character)
{
    return at(STAGE_VOICES_AT + character);
}

/* ---- the palette effects' tables ---- */

/* A read outside the effect overlay (the stage's own effect code runs with other tables than the title's: its lists are not
   these): said once, and answered with zeros, so a frame of the title's effects over a stage's slots does nothing. */
static uint8_t outside[512];

static bool effect_inside(unsigned address)
{
    static bool said;

    if (address >= BASE && address - BASE < OVERLAY_BYTES - EFFECT_BASE)
        return true;
    if (!said) {
        said = true;
        fprintf(stderr, "menu: a read outside the effect overlay\n");
    }
    return false;
}

static uint8_t effect8(unsigned address)
{
    menu_tables_load();
    return effect_inside(address) ? overlay[EFFECT_BASE + address - BASE] : 0;
}

static unsigned effect16(unsigned address)
{
    return effect8(address) | effect8(address + 1) << 8;
}

static const uint8_t *effect_at(unsigned address)
{
    menu_tables_load();
    return effect_inside(address) ? &overlay[EFFECT_BASE + address - BASE] : outside;
}

/* The list a number names: a word of the table at `negative` (top bit set) or of the table the word at `pointer`
   names, indexed by the number doubled. */
static const uint8_t *effect_pointed(uint8_t list, unsigned pointer, unsigned negative)
{
    unsigned index = (uint8_t)(list << 1);

    if (negative != 0 && (list & 0x80) != 0)
        return effect_at(effect16(negative + index));
    return effect_at(effect16(effect16(pointer) + index));
}

const uint8_t *menu_effect_list(uint8_t list)
{
    return effect_pointed(list, EFFECT_LIST_POINTER, EFFECT_LIST_NEGATIVE);
}

const uint8_t *menu_effect_fade_list(uint8_t list)
{
    return effect_pointed(list, EFFECT_FADE_POINTER, EFFECT_FADE_NEGATIVE);
}

const uint8_t *menu_effect_shade_list(uint8_t list)
{
    return effect_pointed(list, EFFECT_SHADE_POINTER, 0);
}

const uint8_t *menu_effect_colour(uint8_t list)
{
    unsigned carry = (list & 0x40) != 0;
    unsigned step = (uint8_t)(list << 2);
    unsigned table = (list & 0x80) == 0 ? effect16(EFFECT_COLOUR_POINTER) : EFFECT_COLOUR_NEGATIVE;

    return effect_at(table + step + carry);
}

const uint8_t *menu_effect_blocks(const uint8_t *pointer)
{
    return effect_at((unsigned)(pointer[0] | pointer[1] << 8));
}

uint16_t menu_effect_flash_colour(unsigned index)
{
    return (uint16_t)effect16(EFFECT_FLASH_COLOURS + index);
}

const uint8_t *menu_effect_flash_palettes(void)
{
    return effect_at(EFFECT_FLASH_PALETTES);
}

/* ---- the list channels' tables ---- */

const uint8_t *menu_channel_list(uint8_t list)
{
    return effect_at(effect16(effect16(CHANNEL_LISTS_POINTER) + (uint8_t)(list << 1)));
}

uint16_t menu_copy_list_start(uint8_t list)
{
    return (uint16_t)effect16(COPY_LISTS + (uint8_t)(list << 1));
}

CopyStep menu_copy_step(uint16_t place, unsigned map_columns)
{
    return copy_step_decode(effect_at(place), place, map_columns);
}

/* ---- the glyph objects' tables: the third bank of scene 4's third read (12 sectors read to three banks) ---- */

enum {
    GLYPH_READ = 2,                     /* which read of the scene (counting its reads) */
    GLYPH_READ_BYTES = 12 * 2048,
    GLYPH_BANK_AT = 0x4000,             /* the bank's place in the read */
    GLYPH_BANK_BYTES = 0x2000,
    GLYPH_BASE = 0xA000,                /* where the original ran it */
    GLYPH_STRINGS_AT = 0xA230,
    GLYPH_PLACES_AT = 0xA500,
    GLYPH_NUMBERS_AT = 0xA18F,
    GLYPH_FRAMES_AT = 0xA226,
    GLYPH_SETS_AT = 0xA22B
};

static uint8_t glyph_bank[GLYPH_BANK_BYTES];
STATE_KEEP(glyph_bank);
static bool glyph_loaded;
STATE_KEEP(glyph_loaded);

static void glyph_load(void)
{
    static uint8_t read[GLYPH_READ_BYTES];
    SceneStep steps[32];
    unsigned count, i, reads = 0;

    if (glyph_loaded)
        return;
    count = scene_steps(OVERLAY_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ || reads++ != GLYPH_READ)
            continue;
        if (scene_read(&steps[i], read, GLYPH_READ_BYTES) != GLYPH_READ_BYTES) {
            fprintf(stderr, "menu: the glyph objects' overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        memcpy(glyph_bank, read + GLYPH_BANK_AT, GLYPH_BANK_BYTES);
        glyph_loaded = true;
        return;
    }
    fprintf(stderr, "menu: the glyph objects' overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

static uint8_t glyph8(unsigned address)
{
    glyph_load();
    if (address < GLYPH_BASE || address - GLYPH_BASE >= GLYPH_BANK_BYTES) {
        fprintf(stderr, "menu: a read outside the glyph objects' overlay\n");
        exit(1);
    }
    return glyph_bank[address - GLYPH_BASE];
}

static unsigned glyph16(unsigned address)
{
    return glyph8(address) | glyph8(address + 1) << 8;
}

const uint8_t *menu_glyph_string(uint8_t index)
{
    unsigned address = glyph16(GLYPH_STRINGS_AT + 2u * index);

    glyph8(address);
    return &glyph_bank[address - GLYPH_BASE];
}

TileWord menu_glyph_place(unsigned argument)
{
    return tile_word_of(glyph16(GLYPH_PLACES_AT + 2 * argument));
}

uint8_t menu_glyph_number(unsigned step)
{
    return glyph8(GLYPH_NUMBERS_AT + step);
}

uint8_t menu_glyph_frame(unsigned argument)
{
    return glyph8(GLYPH_FRAMES_AT + argument);
}

uint8_t menu_glyph_sprite_set(unsigned argument)
{
    return glyph8(GLYPH_SETS_AT + argument);
}

/* ---- the font ---- */

static npce_font fonts[2];              /* the 12-dot font and the 16-dot font */
static bool font_loaded[2];

/* font/<dots>.bin: a count, the codes (rising), and for each code a glyph in the canvas's form, 16 rows of two
   bytes; npce_font keeps `dots` rows of each. */
static const npce_font *load_font(unsigned slot, unsigned dots, const char *path)
{
    uint8_t *file = malloc(64 * 1024);
    uint32_t size, glyphs, i;
    uint16_t *codes;
    uint32_t *index;
    uint8_t *bits;
    unsigned row_bytes = 2 * dots;

    if (font_loaded[slot])
        return &fonts[slot];
    if (file == 0)
        exit(1);
    size = asset_load(path, file, 64 * 1024);
    if (size == UINT32_MAX || size < 2) {
        fprintf(stderr, "%s: no font: run tools/extract_assets.py on your disc and System Card again\n", path);
        exit(1);
    }
    glyphs = file[0] | file[1] << 8;
    if (size != 2 + glyphs * 2 + glyphs * 32) {
        fprintf(stderr, "%s: the font is the wrong size: run tools/extract_assets.py again\n", path);
        exit(1);
    }
    codes = malloc(glyphs * sizeof *codes + 1);
    index = malloc(glyphs * sizeof *index + 1);
    bits = malloc(glyphs * row_bytes + 1);
    if (codes == 0 || index == 0 || bits == 0)
        exit(1);
    for (i = 0; i < glyphs; i++) {
        codes[i] = (uint16_t)(file[2 + 2 * i] | file[3 + 2 * i] << 8);
        index[i] = i;
        memcpy(bits + i * row_bytes, file + 2 + glyphs * 2 + i * 32, row_bytes);
    }
    fonts[slot] = (npce_font){ (uint8_t)dots, (uint8_t)dots, glyphs, bits, glyphs, codes, index };
    font_loaded[slot] = true;
    free(file);
    return &fonts[slot];
}

const npce_font *menu_font(unsigned dots)
{
    return dots == 12 ? load_font(0, 12, "font/12.bin") : load_font(1, 16, "font/16.bin");
}

VramList menu_vram_list(uint8_t number)
{
    unsigned index = (uint8_t)(number << 1);
    VramList list;

    if (number & 0x80)
        list.entries = effect_at(effect16(VRAM_LIST_SECOND + index));
    else
        list.entries = effect_at(effect16(effect16(VRAM_LIST_POINTER) + index));
    return list;
}

uint8_t menu_start_stage(unsigned progress, bool held_code)
{
    return at((held_code ? START_STAGES_HELD_AT : START_STAGES_AT) + progress);
}
