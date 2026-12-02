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
    S4A_TABLE_COUNT
} Stage4ATable;

const uint8_t *stage4_a_bytes(Stage4ATable table);
const uint8_t *stage4_a_list_by_word(Stage4ATable table, unsigned index);

#endif
