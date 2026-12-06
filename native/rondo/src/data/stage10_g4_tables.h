/*
 * stage10_g4_tables.h: the tables of stage 10's objects' overlay (sector 1019) that kinds $41 to $4A read (the lead and its trail of
 * pieces, the drop row, the faller, the hopper, the spill and the arena), held in data/stage10_g4_data.h.
 */
#ifndef RONDO_DATA_STAGE10_G4_TABLES_H
#define RONDO_DATA_STAGE10_G4_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* A pair of speeds (X then Y), whole 8.8 values: the original's table bytes are their high bytes with the low byte 0. */
typedef struct G4Move {
    int16_t vx, vy;
} G4Move;

/* ---- kind $41, the lead ---- */
/* The frame lists of its states (pairs of frames held and frame, ended by a hold of 0). */
FrameList g4_lead_land_list(void);         /* state 1 */
FrameList g4_lead_walk_list(void);         /* states 2 and 3 */
FrameList g4_lead_turn_list(void);         /* state 4, substate 1 */
FrameList g4_lead_bob_list(void);          /* state 4, substate 2 */
/* The X speed (8.8) of a walk by its way (0 or 1). */
int16_t g4_lead_walk_speed(unsigned way);
/* The turn its angle takes each frame of the turn, by its facing (0 or 1), and the Y offset (16 bits) its aim at the player takes,
   by the turn's count (0 or 1). */
uint8_t g4_lead_turn(unsigned facing);
uint16_t g4_lead_offset(unsigned pick);

/* ---- kind $42, the pieces ---- */
uint8_t g4_piece_frame(unsigned index);         /* the frame of piece `index` */
uint8_t g4_piece_lag(unsigned index);           /* where in the trail piece `index` reads */
G4Move g4_piece_first_move(uint8_t lead_frame); /* the whole pixels piece 0 lies from the lead, by the lead's frame */
uint8_t g4_orbit_turn(unsigned facing);         /* the turn its angle takes toward the lead's, by the lead's facing */

/* ---- kind $43, the drop row ---- */
typedef struct G4DropSpeed {
    int16_t vx, vy;
} G4DropSpeed;
G4Move g4_drop_move(unsigned nth);              /* the first move's whole speeds, by its number in the row (0 to 7) */
G4DropSpeed g4_drop_speed(unsigned nth);        /* the speeds it falls from, by its number in the row */

/* ---- kind $45, the faller ---- */
typedef struct G4Point {
    uint16_t x, y;
} G4Point;
G4Point g4_circle_point(unsigned pick);         /* one of eight points about the player (an offset of each axis, 16 bits) */
FrameList g4_circle_list(void);

/* ---- kind $49, the hopper ---- */
typedef struct G4Box {
    uint8_t half_w, half_h;
} G4Box;
G4Box g4_scout_box(uint8_t frame);              /* the hit box size of a frame from $74 on */
FrameList g4_scout_walk_list(void);
int16_t g4_scout_walk_speed(unsigned facing);   /* the X speed (8.8) of its walk, by its facing */
uint8_t g4_scout_next_substate(unsigned cycle); /* the substate and the count a cycle's turn picks (cycle 0 to 7) */
uint8_t g4_scout_next_count(unsigned cycle);
FrameList g4_scout_twice_list(void);       /* state 3, substate 1 */
FrameList g4_scout_end_list(void);         /* state 3, substate 2 */
FrameList g4_scout_frame_list(void);       /* state 3, substate 3 */

#endif
