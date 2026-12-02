/*
 * maria_input_tables.h: the tables of Maria's overlay that her pad, item, animation and turn routines read, as typed readers.
 *
 * Maria's player overlay is 16 KB run at $A000 (the same shape as Richter's). Where each table lies is written once, in
 * maria_input_tables.c. The overlay itself comes from maria_overlay_image (wanted from the foundation, data/maria_tables.c).
 */
#ifndef RONDO_MARIA_INPUT_TABLES_H
#define RONDO_MARIA_INPUT_TABLES_H

#include <stdint.h>

/* wanted (foundation, data/maria_tables.c): Maria's overlay as the original ran it: 16 KB, its first byte run at *base ($A000). */
const uint8_t *maria_overlay_image(unsigned *base);

typedef enum MariaInputTable {
    /* bytes */
    MIT_PAD_SEQUENCE,                   /* her pad sequence's directions: two bytes (by facing) a step */
    MIT_TURN_STATES,                    /* RichterTurnStates at her address: whether a state lets her turn at the screen's middle */
    MIT_INVINCIBLE_SCRIPTS,             /* the potion's flashing scripts (6) */
    MIT_INVINCIBLE_MARKS,               /* the timer values the scripts start at (6) */
    MIT_ITEM_COSTS,                     /* hearts (BCD) an item costs: for the crash and for the hearts check (9) */
    MIT_ITEM_CRASH_LISTS,               /* the sound list an item's crash starts (9) */
    MIT_ITEM_CRASH_SCRIPTS,             /* the script an item's crash starts (9) */
    MIT_ITEM_USE_SECOND_COSTS,          /* the hearts a second item in flight needs (9) */
    MIT_ITEM_USE_COSTS,                 /* hearts an item's throw costs (9) */
    MIT_ITEM_USE_LISTS,                 /* the sound list a throw's first use starts (9) */
    MIT_ITEM_USE_SCRIPTS,               /* the script a throw's first use starts (9) */
    MIT_BYTE_TABLES,
    /* words */
    MIT_WALK_SPEEDS = 0x100,            /* her X speed on a turn on the ground, by facing */
    MIT_AIR_SPEEDS,                     /* her X speed on a turn in the air, by facing */
    MIT_OBJECT_SPEEDS_Y,                /* the Y speeds of the objects of her overlay (SetVelocityYFromTable) */
    MIT_OBJECT_SPEEDS_X,                /* the X speeds of the objects of her overlay (SetVelocityXFromTable) */
    MIT_WORD_TABLES
} MariaInputTable;

/* Element `index` of a table of bytes or of words (the enum says which; words are low byte first). */
uint8_t maria_input_table8(MariaInputTable table, unsigned index);
uint16_t maria_input_table16(MariaInputTable table, unsigned index);

/* The list of her animation `animation` (her AnimationLists, a word each): pairs of (frames, frame); the first byte $FF stops it and
   $FE starts it over. Valid while the overlay is. */
const uint8_t *maria_animation_list(unsigned animation);

#endif
