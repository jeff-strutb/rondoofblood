/*
 * stage2_a_tables.h: the tables of stage 2's kinds of the first slice (the record's stage02_objects_a.c, _b.c, enemies_l6_stage04.c,
 * the objects' overlay at sector 051B to 051C). They lie in the banks the stage's scenes loaded and are read by what they are; a
 * place never leaves this area. A list is the animation list a kind steps (pairs of a hold and a frame, ended by a hold of 0).
 */
#ifndef RONDO_DATA_STAGE2_A_TABLES_H
#define RONDO_DATA_STAGE2_A_TABLES_H

#include <stdint.h>

typedef enum Stage2ATable {
    S2A_LIST_THROWN_PIECE,      /* kind $30's list */
    S2A_LIST_BREAK_AT_FIVE,     /* kind $31's */
    S2A_RELEASE_SPEEDS,         /* kind $33's rows of four bytes: X speed low and high, Y speed low and high, by its timer */
    S2A_FALL_LISTS,             /* kind $33's list words by its timer */
    S2A_BOUNCE_SPEEDS,          /* kind $3D's rows of four */
    S2A_LIST_FALL_OR_LEAVE,     /* kind $3D's list */
    S2A_SPAWN_TIMERS,           /* kind $21's four timers (low, high) */
    S2A_LIST_WALK_START,        /* kind $22's lists */
    S2A_LIST_JUMP_LAND,
    S2A_SIDE_SPEEDS,
    S2A_LIST_WALK_STEP,
    S2A_TURN_LISTS,
    S2A_LIST_THROW,
    S2A_THROW_KINDS,
    S2A_THROW_SPEEDS,
    S2A_LIST_WALK_NEAR,
    S2A_WALK_NEAR_SPEEDS,
    S2A_LIST_TO_STATE_2,
    S2A_LIST_FOLLOW,            /* kind $32's lists and the speeds it takes on landing */
    S2A_LAND_SPEEDS,
    S2A_LIST_COUNT_OUT,
    S2A_LIST_SWAY,              /* kind $24's lists, speeds and orders */
    S2A_SWAY_SPEEDS,
    S2A_ATTACK_ORDER,
    S2A_LIST_DROP_THREE,
    S2A_LIST_SOUND_AT_NINE,
    S2A_DRIP_TIMES,
    S2A_DRIP_SPEEDS,
    S2A_LIST_FOLLOW_BELOW,      /* kind $25's list */
    S2A_WATER_LEVELS,           /* and its water levels, a word each by the distance and count */
    S2A_LAUNCH_ANGLES,          /* kind $43's angles by start argument */
    S2A_LIST_FLY,
    S2A_LIST_CLEAR,
    S2A_LIST_STEP_46,           /* kind $46's list */
    S2A_BURST,                  /* kind $4E: the two pieces it bursts into, six bytes each of two (argument, count, X high, X low, Y high, Y low) */
    S2A_SLOW_STEPS,             /* the X speed it loses by facing (low, high) */
    S2A_PLAYER_SIDE_SPEEDS,     /* its X speed words by the player's side and its count */
    S2A_LEAP_SPEEDS,            /* the leap's X speed words by the player's side */
    S2A_BOX_DX,                 /* the hit box, work_c and work_b by row (six rows) */
    S2A_BOX_DY,
    S2A_BOX_HALF_W,
    S2A_BOX_HALF_H,
    S2A_BOX_WORK_C,
    S2A_BOX_WORK_B,
    S2A_BOX_ROWS,               /* the row by the frame less $29 */
    S2A_NUMBER_LISTS,           /* the animation lists by number (a word each) */
    S2A_TABLE_COUNT
} Stage2ATable;

/* The bytes at the table's place; read them by index. */
const uint8_t *stage2_a_bytes(Stage2ATable table);
/* The list a word of a table of list addresses names (`index` counts words). */
const uint8_t *stage2_a_list_by_word(Stage2ATable table, unsigned index);

#endif
