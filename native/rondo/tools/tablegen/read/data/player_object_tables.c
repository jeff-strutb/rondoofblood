/*
 * player_object_tables.c: the tables of Richter's objects, read from the player overlay by their places in it. This is the one
 * file that knows where each lies (player_object_tables.h).
 *
 * The overlay is the one data/player_tables.c loads (16 KB run at $A000 to $DFFF); it hands it out through
 * player_overlay_image(). A table lies at the offset its run address gives from the base.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_object_tables.h"
#include "data/player_tables.h"

enum { OBJECT_ANIMATION_LISTS = 0xDA99, KIND13_LISTS = 0xDD48, OVERLAY_BYTES = 8 * 2048 };

/* Each byte table's run address, in the enum's order. */
static const uint16_t byte_at[POT_BYTE_TABLES] = {
    [POT_COMPANION_PLACES] = 0xC386, [POT_COMPANION_PLACE_BY_STATE] = 0xC396, [POT_KIND3_DEFLECT_SPEEDS] = 0xC7C7,
    [POT_KIND3_EDGE_SCREENS] = 0xC7FD, [POT_KIND3_ANIMATIONS] = 0xC7FF, [POT_KIND3_TOP_SPEEDS] = 0xC813,
    [POT_KIND6_PLACES] = 0xCA87, [POT_KIND6_TIMERS] = 0xCAB7, [POT_KIND7_FRAMES] = 0xCB5F,
    [POT_KIND11_WOBBLE] = 0xCF57, [POT_KIND11_WOBBLE_STEPS] = 0xCF5F, [POT_KIND11_ANGLES] = 0xCFFF,
    [POT_KIND6_ANGLES] = 0xD025, [POT_KIND8_DELAYS] = 0xD133, [POT_KIND15_FRAMES] = 0xD569,
    [POT_KIND14_DROPS] = 0xD56D, [POT_KIND17_ATTRIBUTES] = 0xD6EA, [POT_KIND18_SOUNDS] = 0xD843,
    [POT_KIND20_ANGLES] = 0xDA2F
};

static const uint16_t word_at[POT_WORD_TABLES - POT_KIND3_EASES] = {
    [POT_KIND3_EASES - POT_KIND3_EASES] = 0xC80F, [POT_KIND5_SPEEDS_Y - POT_KIND3_EASES] = 0xC866,
    [POT_BOUNCE_SPEEDS_X - POT_KIND3_EASES] = 0xC98D, [POT_KIND4_WALL_REACH - POT_KIND3_EASES] = 0xCE0F,
    [POT_KIND12_ACROSS - POT_KIND3_EASES] = 0xD0A0, [POT_KIND12_DROPS - POT_KIND3_EASES] = 0xD0A4,
    [POT_KIND13_REACH_A - POT_KIND3_EASES] = 0xD392, [POT_KIND13_REACH_B - POT_KIND3_EASES] = 0xD396,
    [POT_KIND19_PULLS - POT_KIND3_EASES] = 0xD8D4
};

/* The byte at a run address of the overlay. */
static uint8_t at(unsigned address)
{
    unsigned base;
    const uint8_t *image = player_overlay_image(&base);

    if (address < base || address - base >= OVERLAY_BYTES) {
        fprintf(stderr, "player: a read outside the player overlay\n");
        exit(1);
    }
    return image[address - base];
}

uint8_t player_object_table8(PlayerObjectTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t player_object_table16(PlayerObjectTable table, unsigned index)
{
    unsigned address = word_at[table - POT_KIND3_EASES] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}

/* A pointer into the overlay for the word-table entry at `entry`. */
static const uint8_t *pointed_by(unsigned entry)
{
    unsigned base;
    const uint8_t *image = player_overlay_image(&base);
    unsigned address = (unsigned)(at(entry) | at(entry + 1) << 8);

    at(address);
    return &image[address - base];
}

const uint8_t *player_object_animation_list(unsigned animation)
{
    return pointed_by(OBJECT_ANIMATION_LISTS + 2 * animation);
}

const uint8_t *player_object_kind13_list(unsigned index)
{
    return pointed_by(KIND13_LISTS + 2 * index);
}
