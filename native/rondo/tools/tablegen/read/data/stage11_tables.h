/*
 * stage11_tables.h: the tables of stage 11's objects' overlay (sector 1179), read where the original's code read them. A place never
 * leaves data/. A list is the animation list a kind steps (pairs of a hold and a frame, ended by a hold of 0).
 */
#ifndef RONDO_DATA_STAGE11_TABLES_H
#define RONDO_DATA_STAGE11_TABLES_H

#include <stdint.h>

typedef enum Stage11Table {
    S11_BAT_LISTS,              /* kind $23: the list words the bat steps facing the player (by the list's number) */
    S11_BAT_CHARGE_X,           /* its charge's X speed high by facing */
    S11_BAT_STATE_BY_DISTANCE,  /* the state it takes by the low nibble of the player's distance sum */
    S11_BAT_PICK_SPEEDS,        /* its speeds: rows of four by work_i (X low, X high, Y low, Y high) */
    S11_BAT_PULLS,              /* its X acceleration words by side (low, high) */
    S11_BAT_WALK_SPEEDS,        /* the random beat walk: X speed (high, low) by side */
    S11_BAT_WALK_TIMERS,        /* and its eight timers */
    S11_BAT_SIX_PIECES,         /* what it bursts into: six rows of four (work_d, work_e, X speed high, Y speed high) */
    S11_FOLLOW_BOXES,           /* kind $2C: its hitbox by the object before it's frame less $29: rows of four (X offset, Y offset, half width, half height) */
    S11_FALL_FRAMES,            /* kind $2D: its frame by work_d (0 to 4) */
    S11_SPIN_SPEEDS,            /* kind $36: its X speed high by facing */
    S11_SPIN_LIST,              /* and its frame list */
    S11_SPIN_BOXES,             /* and its hitbox by frame less $2C: rows of four (X offset, Y offset, half width, half height) */
    S11_ARM_BOXES,              /* kind $37: its hitbox by the leader's frame less 2: rows of four (X offset, Y offset, half width, half height) */
    S11_COPY_ROWS,              /* kind $39: the $F0 bytes it copies into the stage lists' buffer from its byte $10 */
    S11_LAUNCH_SPEEDS,          /* kind $27: its X speed words (low, high) by facing */
    S11_LAUNCH_LIST,            /* and its frame list */
    S11_PASS_LIST,              /* kind $2A: its frame list */
    S11_SHIELD_BOXES,           /* kind $30: its hitbox by the leader's frame less 1: rows of four (X offset, Y offset, half width, half height) */
    S11_TABLE_COUNT
} Stage11Table;

const uint8_t *stage11_bytes(Stage11Table table);
const uint8_t *stage11_list_by_word(Stage11Table table, unsigned index);

#endif
