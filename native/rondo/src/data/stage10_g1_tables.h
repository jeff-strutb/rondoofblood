/*
 * stage10_g1_tables.h: the tables of stage 10's objects' overlay (sector 1019) that kinds $23 to $2E read, at the places the original's
 * code read them.
 */
#ifndef RONDO_DATA_STAGE10_G1_TABLES_H
#define RONDO_DATA_STAGE10_G1_TABLES_H

#include <stdint.h>

/* ---- kind $23 (the walker and its box) ---- */
/* The X speed's high byte by the side it walks to (0 or 1: $FC then $04). */
uint8_t stage10_g1_walk_speed_high(unsigned side);
/* Its walking list (frames held, frame; ended by a hold of 0) and the list it waits with. */
const uint8_t *stage10_g1_walk_list(void);
const uint8_t *stage10_g1_wait_list(void);

/* ---- kind $24 (the box beside the previous slot) ---- */
/* The box's centre offsets by the previous slot's frame less 6 (0 to 15). */
typedef struct Stage10G1BoxOffset {
    uint8_t dx, dy;
} Stage10G1BoxOffset;
Stage10G1BoxOffset stage10_g1_box_offset(unsigned index);

/* ---- kind $25 (the pieces thrown) ---- */
/* The speeds (8.8) by the start argument times four, in a byte as the original's index was. */
typedef struct Stage10G1Speeds {
    int16_t vx, vy;
} Stage10G1Speeds;
Stage10G1Speeds stage10_g1_beat_speeds(uint8_t index);

/* ---- kind $28 (the point it chases) ---- */
const uint8_t *stage10_g1_chase_list(void);
/* The target's offsets from the player by the pick (0 to 7), 16 bits each. */
typedef struct Stage10G1ChaseOffset {
    uint16_t x, y;
} Stage10G1ChaseOffset;
Stage10G1ChaseOffset stage10_g1_chase_offset(unsigned pick);

/* ---- kind $2C (the big walker) ---- */
/* The frame list of row `row` (0, 2, 4 ... $14: the table's index in bytes). */
const uint8_t *stage10_g1_row_list(uint8_t row);
/* The hit box of the animation frame (the frame less $25 names a row of the tables): the box, and the record's first two bytes. */
typedef struct Stage10G1FrameBox {
    uint8_t dx, dy, half_w, half_h;
    uint8_t touch_hit;                  /* the original's OBJ_WORK_C */
    uint8_t touch_value;                /* the original's OBJ_WORK_B */
} Stage10G1FrameBox;
Stage10G1FrameBox stage10_g1_frame_box(uint8_t frame);
/* What it takes off its X speed by the facing (the table's word for 0 or 1), 8.8. */
int16_t stage10_g1_slow_step(unsigned facing);
/* Its X speed by the table row (the facing eor its piece place, doubled, in a byte), 8.8. */
int16_t stage10_g1_side_speed(uint8_t entry);
/* Its leap's X speed by the player's side (0 or 1), 8.8. */
int16_t stage10_g1_leap_speed(unsigned side);
/* The two halves it splits into (kind $2D), by the piece (0 or 1): the start argument, the count, the speeds. */
typedef struct Stage10G1Half {
    uint8_t start_arg, count;
    int16_t vx, vy;
} Stage10G1Half;
Stage10G1Half stage10_g1_half(unsigned piece);

/* ---- kind $2D (the fish) ---- */
/* The fish's frame list by its start argument. */
const uint8_t *stage10_g1_fish_list(uint8_t start_arg);

/* ---- kind $2E (the spit) ---- */
const uint8_t *stage10_g1_spit_list(void);

#endif
