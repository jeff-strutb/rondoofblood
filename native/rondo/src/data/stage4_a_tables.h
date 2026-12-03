/*
 * stage4_a_tables.h: the tables of stage 4's kinds of the first slice (the record's stage04_objects_a.c and the routines of the
 * objects' overlay at sector 07DA to 07DB, $AA35 to $B300). A place never leaves this area. A list is the animation list a kind
 * steps (pairs of a hold and a frame, ended by a hold of 0).
 */
#ifndef RONDO_DATA_STAGE4_A_TABLES_H
#define RONDO_DATA_STAGE4_A_TABLES_H

#include <stdint.h>

typedef enum Stage4ATable {
    S4A_SHATTER_LEVELS,         /* the water level words by the count's low three bits (kind $3E, the flicker before the shatter) */
    S4A_DROP_LEVELS,            /* and before the drop */
    S4A_SHARDS,                 /* the shards it throws: $18 rows of eight bytes (count, X, Y, X speed high, low, Y speed high, low, wait) */
    S4A_FALL_LISTS,             /* kind $3F's list words by number */
    S4A_LANTERN_PLACES,         /* kind $42's X and Y by number */
    S4A_LANTERN_SPEEDS,         /* and eight bytes by number: X speed word, Y speed word, Y limit, Y step, X step */
    S4A_SHARD_FRAMES,           /* kind $45's frame by argument */
    S4A_SHARD_SPEEDS,           /* its speed words by argument */
    S4A_ARG_LISTS,              /* kind $45's list words by argument */
    S4A_ORBIT_KICKS,            /* kind $47's swing kick by side */
    S4A_LINK_DROPS,             /* kind $48's Y speed high by link */
    S4A_LINK_DELAYS,            /* and its place in the angle history by link */
    S4A_LIST_BOB,               /* kind $49's list */
    S4A_LIST_WAIT_PLAYER,       /* kind $4A's lists */
    S4A_LIST_FADE_CD,
    S4A_SIX_PIECES,             /* kind $20's pieces: six rows of four (byte D, byte E, X speed high, Y speed high) */
    S4A_FACING_LISTS,           /* the list words $20 and $21 step facing the player (by the list's number) */
    S4A_CHARGE_X,               /* kind $20's charge: X speed high by facing, */
    S4A_CHARGE_Y,               /* and Y speed (low, high) by the start argument */
    S4A_PICK_SPEEDS,            /* its speeds: rows of four by byte I (X low, high, Y low, high) */
    S4A_STATE_BY_DISTANCE,      /* the state it takes by the low nibble of the player's distance */
    S4A_PULLS,                  /* its X acceleration words by side */
    S4A_WALK_SPEEDS,            /* the random beat walk: X speed (high, low) by side */
    S4A_WALK_TIMERS,            /* and its eight timers */
    S4A_ALWAYS_LISTS,           /* the list words $22 steps facing the player always */
    S4A_WALK_X,                 /* $22's walk: X speed high by phase */
    S4A_FIRE_TIMERS,            /* its wait after a shot by the count's low two bits */
    S4A_HOP_SPEEDS,             /* its hop's X speed high by direction */
    S4A_SIX_BURST,              /* what it bursts into: six rows of eight */
    S4A_TABLE_COUNT
} Stage4ATable;

const uint8_t *stage4_a_bytes(Stage4ATable table);
const uint8_t *stage4_a_list_by_word(Stage4ATable table, unsigned index);

#endif
