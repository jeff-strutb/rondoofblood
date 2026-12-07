/*
 * stage2_a_tables.h: the tables of stage 2's kinds of the first slice (the record's stage02_objects_a.c, _b.c, enemies_l6_stage04.c,
 * the objects' overlay at sector 051B to 051C), held in data/stage2_data.h (written by tools/tablegen/gen_stage2.c). A reader says
 * which kind reads it and by what; each indexes as the original's code did, in a byte where it took one, so a reader gives what
 * the original read for every index the game can pass. A list is the animation list a kind steps (data/frame_list.h).
 */
#ifndef RONDO_DATA_STAGE2_A_TABLES_H
#define RONDO_DATA_STAGE2_A_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* The lists the kinds step that no table picks, by the kind. */
typedef enum Stage2AList {
    S2A_LIST_THROWN_PIECE,      /* kind $30's list */
    S2A_LIST_BREAK_AT_FIVE,     /* kind $31's */
    S2A_LIST_FALL_OR_LEAVE,     /* kind $3D's list */
    S2A_LIST_WALK_START,        /* kind $22's lists */
    S2A_LIST_JUMP_LAND,
    S2A_LIST_WALK_STEP,
    S2A_LIST_THROW,
    S2A_LIST_WALK_NEAR,
    S2A_LIST_TO_STATE_2,
    S2A_LIST_FOLLOW,            /* kind $32's lists */
    S2A_LIST_COUNT_OUT,
    S2A_LIST_SWAY,              /* kind $24's lists */
    S2A_LIST_DROP_THREE,
    S2A_LIST_SOUND_AT_NINE,
    S2A_LIST_FOLLOW_BELOW,      /* kind $25's list */
    S2A_LIST_FLY,               /* kind $43's lists */
    S2A_LIST_CLEAR,
    S2A_LIST_STEP_46,           /* kind $46's list */
    S2A_LIST_COUNT
} Stage2AList;

/* An X and a Y speed (8.8): a row of four bytes, X low and high, Y low and high. */
typedef struct Stage2ASpeed {
    int16_t vx, vy;
} Stage2ASpeed;
/* Two speed bytes (whole pixels): X, then Y. */
typedef struct Stage2APair {
    uint8_t x, y;
} Stage2APair;
/* One of the two pieces kind $4E bursts into (the original's table keeps each of its six values apart, by piece): the start
   argument and the count of kind $4F, and its X and Y speeds. */
typedef struct Stage2ABurst {
    uint8_t start_arg, count;
    int16_t vx, vy;
} Stage2ABurst;
/* The hit box of kind $4E by its frame (the original's tables keep each byte apart, by row): offset, half size, and the two
   bytes of the record's first (touch_hit, touch_value). */
typedef struct Stage2ABox {
    uint8_t dx, dy, half_w, half_h, touch_hit, touch_value;
} Stage2ABox;

FrameList stage2_a_list(Stage2AList list);

/* Kind $33 (the walker's pieces), by its number 0 to 3 (PIECE_NUMBER): its list (the table of list words), and its two speeds
   (the rows of four bytes, by the number doubled twice in a byte). */
FrameList stage2_a_fall_list(unsigned number);
Stage2ASpeed stage2_a_release_speed(unsigned number);
/* Kind $3D: the speeds of the row a random number's low three bits pick. */
Stage2ASpeed stage2_a_bounce_speed(unsigned pick);
/* Kind $21: the timer (a word) a random number's low two bits pick. */
uint16_t stage2_a_spawn_timer(unsigned pick);

/* Kind $22 (the walker): the list its side and facing pick (a word each, by the sum's low seven bits); the X speed by side
   (state 4's landing, a word each) and by WALK_SIDE (state 5, a word each); the kind and speeds of the throw THROW_NUMBER counts
   through (a byte of the kind and two bytes of the speeds per throw). */
FrameList stage2_a_turn_list(unsigned way);
int16_t stage2_a_side_speed(unsigned side);
int16_t stage2_a_walk_near_speed(unsigned side);
uint8_t stage2_a_throw_kind(unsigned throw_number);
Stage2APair stage2_a_throw_speed(unsigned throw_number);

/* Kind $32: the speeds it takes on landing, by BLOCK_BOUNCES (rows of four bytes, the number doubled twice in a byte). */
Stage2ASpeed stage2_a_land_speed(unsigned bounces);

/* Kind $24: the X speed byte by SWAY_SIDE; the order of its attacks by ATTACK_NEXT (its low three bits); the wave counter's low
   six bits at which it drips (eight of them), and the speed bytes of that drip. */
uint8_t stage2_a_sway_speed(unsigned side);
uint8_t stage2_a_attack_order(unsigned next);
uint8_t stage2_a_drip_time(unsigned row);
Stage2APair stage2_a_drip_speed(unsigned row);

/* Kind $25: the water level word of the entry (the distance's high nibble halved, eight to a step, plus the clock's low three bits). */
uint16_t stage2_a_water_level(unsigned entry);
/* Kind $43: its angle, by its start argument. */
uint8_t stage2_a_launch_angle(uint8_t start_arg);

/* Kind $4E (the big walker): the two pieces it bursts into; the X speed word by the player's side xor PIECE_PLACE (seven bits);
   the X speed it loses by facing, and the leap's X speed by the player's side; the hit box by frame (the table of rows by the
   frame less $29, then each byte by row); the animation list by the number a state names, which is twice the list's place. */
Stage2ABurst stage2_a_burst(unsigned piece);
int16_t stage2_a_player_side_speed(unsigned side_xor_place);
int16_t stage2_a_slow_step(unsigned facing);
int16_t stage2_a_leap_speed(unsigned side);
Stage2ABox stage2_a_box_by_frame(uint8_t frame);
FrameList stage2_a_number_list(unsigned number);

#endif
