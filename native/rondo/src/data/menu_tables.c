/*
 * menu_tables.c: the front end's overlay tables, read from the overlay's bytes by their places in it. This is the one
 * file that knows where each table lies (menu_tables.h).
 *
 * The overlay is scene 4's first read: eight sectors, the title and attract code of sectors $C1 to $C4 and, after
 * them, the scene's list and effect code. A table lies at the offset its run address gives from $8000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/menu_tables.h"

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
    COPY_LISTS = 0x829F             /* the table of the lists a kind 3 channel steps */
};

static uint8_t overlay[OVERLAY_BYTES];
static bool loaded;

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
    p.y_speed_hi = at(from + 2);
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

uint8_t menu_stage_select_voice(unsigned character)
{
    return at(STAGE_VOICES_AT + character);
}

/* ---- the palette effects' tables ---- */

static uint8_t effect8(unsigned address)
{
    menu_tables_load();
    if (address < BASE || address - BASE >= OVERLAY_BYTES - EFFECT_BASE) {
        fprintf(stderr, "menu: a read outside the effect overlay\n");
        exit(1);
    }
    return overlay[EFFECT_BASE + address - BASE];
}

static unsigned effect16(unsigned address)
{
    return effect8(address) | effect8(address + 1) << 8;
}

static const uint8_t *effect_at(unsigned address)
{
    effect8(address);
    return &overlay[EFFECT_BASE + address - BASE];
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

const uint8_t *menu_effect_blocks(unsigned pointer)
{
    return effect_at(pointer);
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

unsigned menu_copy_list_address(uint8_t list)
{
    return effect16(COPY_LISTS + (uint8_t)(list << 1));
}
