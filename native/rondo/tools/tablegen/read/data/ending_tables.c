/*
 * ending_tables.c: the ending's overlay tables, read from the overlay's bytes by their places in it (ending_tables.h). This is
 * the one file that knows where each lies.
 *
 * The overlay is the first read of scene 7: twelve sectors. A table of the first bank lies at the offset its run address gives
 * from $8000; the second bank (the palette effects' and the list channels', sectors $111 to $114) begins $2000 into the read
 * and runs from $8000 as well.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/ending_tables.h"
#include "system/dev_state.h"

enum {
    OVERLAY_BYTES = 12 * 2048,
    BASE = 0x8000,                      /* where the original ran each bank */
    BANK_BYTES = 0x2000,
    EFFECT_BASE = 0x2000,               /* the second bank's place in the read */
    COMMAND_LENGTHS_AT = 0x8030,        /* a byte for each command */
    SCRIPT_AT = 0x8AA3,                 /* where EndingBegin sets the script */
    FRAME_LISTS_AT = 0x8A05,            /* a word for each list, doubled in a byte */
    CREDIT_SCROLL_AT = 0x8284,          /* two bytes (X high, Y high) for each state of the credit object */
    PIECE_SPEEDS_AT = 0x82D5,
    PIECE_ATTRIBUTES_AT = 0x82DA,
    SCATTER_X_AT = 0x831C,              /* read at the piece's object number: the pieces are objects $10 to $2E */
    SCATTER_Y_AT = 0x833B,
    FLY_SPEEDS_X_LOW_AT = 0x89E2,       /* the four tables of the speeds, five bytes each */
    FLY_SPEEDS_X_HIGH_AT = 0x89E7,
    FLY_SPEEDS_Y_LOW_AT = 0x89EC,
    FLY_SPEEDS_Y_HIGH_AT = 0x89F1,
    EFFECT_LIST_POINTER = 0x9400,       /* words in the second bank that name the tables of lists */
    EFFECT_FADE_POINTER = 0x9402,
    EFFECT_LIST_NEGATIVE = 0x89D2,      /* the tables a list number with its top bit set picks from */
    EFFECT_FADE_NEGATIVE = 0x9442,
    CHANNEL_LISTS_POINTER = 0x9800,     /* a word that names the table of the lists a kind 1 channel plays */
    VRAM_LIST_POINTER = 0x9802,         /* the word that names the table of video-memory lists (numbers below $80) */
    VRAM_LIST_SECOND = 0x82AE           /* the table for numbers from $80: the bank's own, read by its copy at $8142 (0111:142) */
};

static uint8_t overlay[OVERLAY_BYTES];
STATE_KEEP(overlay);
static bool loaded;
STATE_KEEP(loaded);

/* Reads the overlay's bytes once, from scene 7's first read; ends the run with a message when they are missing. */
static void load(void)
{
    SceneStep steps[32];
    unsigned count, i;

    if (loaded)
        return;
    count = scene_steps(ENDING_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (scene_read(&steps[i], overlay, OVERLAY_BYTES) != OVERLAY_BYTES) {
            fprintf(stderr, "ending: the ending's overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        loaded = true;
        return;
    }
    fprintf(stderr, "ending: the ending's overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

/* The first bank's byte at a run address. */
static uint8_t at(unsigned address)
{
    load();
    if (address < BASE || address - BASE >= BANK_BYTES) {
        fprintf(stderr, "ending: a read outside the ending's overlay\n");
        exit(1);
    }
    return overlay[address - BASE];
}

static unsigned word_at(unsigned address)
{
    return at(address) | at(address + 1) << 8;
}

unsigned ending_command_length(unsigned command)
{
    return at(COMMAND_LENGTHS_AT + command);
}

const uint8_t *ending_script(void)
{
    load();
    return &overlay[SCRIPT_AT - BASE];
}

const uint8_t *ending_frame_list(unsigned list)
{
    load();
    return &overlay[word_at(FRAME_LISTS_AT + (uint8_t)(list << 1)) - BASE];
}

uint8_t ending_credit_scroll_x(unsigned state)
{
    return at(CREDIT_SCROLL_AT + (uint8_t)(state << 1));
}

uint8_t ending_credit_scroll_y(unsigned state)
{
    return at(CREDIT_SCROLL_AT + 1 + (uint8_t)(state << 1));
}

uint8_t ending_piece_speed(unsigned object)
{
    return at(PIECE_SPEEDS_AT + object);
}

uint8_t ending_piece_attribute(unsigned index)
{
    return at(PIECE_ATTRIBUTES_AT + index);
}

uint8_t ending_scatter_x(unsigned piece)
{
    return at(SCATTER_X_AT + piece);
}

uint8_t ending_scatter_y(unsigned piece)
{
    return at(SCATTER_Y_AT + piece);
}

uint8_t ending_fly_speed(unsigned part, unsigned argument)
{
    static const unsigned tables[] = { FLY_SPEEDS_X_LOW_AT, FLY_SPEEDS_X_HIGH_AT, FLY_SPEEDS_Y_LOW_AT, FLY_SPEEDS_Y_HIGH_AT };

    return at(tables[part & 3] + argument);
}

/* ---- the second bank: the palette effects' tables ---- */

static bool effect_inside(unsigned address)
{
    static bool said;

    if (address >= BASE && address - BASE < BANK_BYTES)
        return true;
    if (!said) {
        said = true;
        fprintf(stderr, "ending: a read outside the effect bank\n");
    }
    return false;
}

static uint8_t effect8(unsigned address)
{
    load();
    return effect_inside(address) ? overlay[EFFECT_BASE + address - BASE] : 0;
}

static unsigned effect16(unsigned address)
{
    return effect8(address) | effect8(address + 1) << 8;
}

static const uint8_t *effect_at(unsigned address)
{
    static const uint8_t outside[512];

    load();
    return effect_inside(address) ? &overlay[EFFECT_BASE + address - BASE] : outside;
}

/* The list a number names: a word of the table at `negative` (top bit set) or of the table the word at `pointer` names,
   indexed by the number doubled in a byte. */
static const uint8_t *effect_pointed(uint8_t list, unsigned pointer, unsigned negative)
{
    unsigned index = (uint8_t)(list << 1);

    if ((list & 0x80) != 0)
        return effect_at(effect16(negative + index));
    return effect_at(effect16(effect16(pointer) + index));
}

const uint8_t *ending_effect_list(uint8_t list)
{
    return effect_pointed(list, EFFECT_LIST_POINTER, EFFECT_LIST_NEGATIVE);
}

const uint8_t *ending_effect_fade_list(uint8_t list)
{
    return effect_pointed(list, EFFECT_FADE_POINTER, EFFECT_FADE_NEGATIVE);
}

const uint8_t *ending_effect_blocks(const uint8_t *pointer)
{
    return effect_at((unsigned)(pointer[0] | pointer[1] << 8));
}

const uint8_t *ending_channel_list(uint8_t list)
{
    return effect_at(effect16(effect16(CHANNEL_LISTS_POINTER) + (uint8_t)(list << 1)));
}

/*
 * @routine 0111:142 VramListFromTableB
 * WHAT IT DOES: A video-memory list by number: below $80 from the table the word at $9802 names, from $80 the bank's own second
 * table at $82AE.
 */
VramList ending_vram_list(uint8_t number)
{
    unsigned index = (uint8_t)(number << 1);
    VramList list;

    if (number & 0x80)
        list.entries = effect_at(effect16(VRAM_LIST_SECOND + index));
    else
        list.entries = effect_at(effect16(effect16(VRAM_LIST_POINTER) + index));
    return list;
}
