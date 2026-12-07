/*
 * stage5_shared_tables.h: the tables of the routines zStage 5's objects share (the record's src/rondo/object/enemies_stage05_temp.c,
 * the routines of sectors 093C and 093D), held in data/stage5_data.h. A reader says which routine reads it. A frame list is a FrameList for
 * object_play_list. Where a table has a fixed length, its count is here, so a caller checks an index against it before reading.
 */
#ifndef RONDO_STAGE5_SHARED_TABLES_H
#define RONDO_STAGE5_SHARED_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage5_record.h"

#define STAGE5_MARK_FRAMES 6u           /* the frames 1 to 6 of the first kind's mark box have an offset */
#define STAGE5_EXPIRE_BOX_FRAMES 7u     /* the rows of the hit box AnimateHitboxThenExpire's list shows (its frames from the first) */
#define STAGE5_INDIRECT_BOX_FRAMES 25u  /* the entries of the row-number table of the walker's hit box */
#define STAGE5_BURST_PIECES 8u          /* the rows of the burst table */
#define STAGE5_LEAP_STEPS 8u            /* the player's distance in steps of 32 pixels, up to the far-away answer */
#define STAGE5_FACING_LISTS 5u          /* the lists StepFramesFacingPlayerC picks from */
#define STAGE5_PHASE_PICKS 16u          /* ChooseNextMoveWhenFacingAway's phases (the four low bits of a random byte) */
#define STAGE5_DISTANCE_STATES 16u      /* PickStateByPlayerDistanceB's states (the four low bits of the player's distance sum) */

/* $B928 (SetHitboxDxFromFrame): the hit box's X offset by the frame less one, 0 to STAGE5_MARK_FRAMES less one. */
uint8_t stage5_shared_mark_dx(unsigned index);
/* $BA5D (AnimateThenState1): the frame list by side (bit 0 of byte H). */
FrameList stage5_shared_group_list(unsigned side);
/* $BAD5, $BAE5, $BAF1 (ChooseNextMoveWhenFacingAway): the phase by a random nibble; the wait by four times the phase plus two random bits; the piece pick by bit 0 of byte H. */
uint8_t stage5_shared_phase(unsigned index);
uint8_t stage5_shared_phase_wait(unsigned index);
uint8_t stage5_shared_piece_pick(unsigned bit);
/* $BB54 (AnimateThenNextStep): the frame list by the word index (twice the phase, plus the pick halved). */
FrameList stage5_shared_step_list(unsigned entry);
/* $BBE5 (AnimateThenNumberGroupAndLeave): the frame list by side. */
FrameList stage5_shared_number_list(unsigned side);
/* $BD63 and $BDA8 (AnimateHitboxThenExpire, SetHitboxFromFrameRows): the list, and the box's row bytes (X offset, Y offset, half width, half height) by row. */
FrameList stage5_shared_expire_list(void);
Stage5Box stage5_shared_expire_box(unsigned row);
/* $B9A3 (ThrowByNextKind): the X speed (whole) by bit 0 of start_arg. */
int16_t stage5_shared_throw_speed(unsigned bit);
/* $B9B9, $B9D5 (PickTimersAtRandom, PickAngleAtRandom): the 16-bit value by pair (0 to 3). */
uint16_t stage5_shared_timer(unsigned pair);
uint16_t stage5_shared_angle(unsigned pair);
/* $BD32 (StartSidewaysAndSpawn29B): the X speed (whole) by facing. */
int16_t stage5_shared_sideways_speed(unsigned facing);
/* $BEFE (StepFramesFacingPlayerC): the frame list by entry (a word each). */
FrameList stage5_shared_facing_list(unsigned entry);
/* $BF57 (PickStateByPlayerDistanceB): the state by the distance sum's low nibble. */
uint8_t stage5_shared_distance_state(unsigned index);
/* $BFD6 (PickSpeedAndTurnFromTableC): the row's whole X and Y speeds by row (0 to 15). */
int16_t stage5_shared_speed_x(unsigned row);
int16_t stage5_shared_speed_y(unsigned row);
/* $C16F, $C173 (TurnOnRandomBeatWalkB): the whole X speed by side, and the wait by three random bits. */
int16_t stage5_shared_beat_speed(unsigned side);
uint8_t stage5_shared_beat_wait(unsigned index);
/* $C293 (FaceThePlayerInSomeStates): whether the state faces the player (states 0 to 7). */
uint8_t stage5_shared_faces_player(unsigned state);
/* $C356, $C35A (WalkWhileFrameChangesB): the frame list by entry, and the X speed (whole) by byte E. */
FrameList stage5_shared_walk_list(unsigned entry);
int8_t stage5_shared_walk_speed(unsigned number);       /* the X speed's whole part by side */
/* $C45C (LaunchHopByF3510): the hop's X speed (whole) by byte E. */
int16_t stage5_shared_hop_speed(unsigned number);
/* $C4CE (NextPhaseAtRandom): the wait by the phase counter's low two bits. */
uint8_t stage5_shared_phase_timer(unsigned index);
/* $C569 (LeapAwayFromPlayerTable): the X speed word by the player's distance in 32 pixel steps. */
uint16_t stage5_shared_leap_speed(unsigned step);
/* $C590 (AnimateThenNextStepB): the frame list. */
FrameList stage5_shared_next_step_list_b(void);
/* $C674 (BurstIntoEightPieces): a piece's frame pick (0) and life (1), and its whole X and Y speeds. */
Stage5BurstPiece stage5_shared_burst_piece(unsigned piece);
int16_t stage5_shared_burst_vx(unsigned piece);
int16_t stage5_shared_burst_vy(unsigned piece);
/* $C6E6, $C6FF (SetHitboxFromFrameRowsIndirect): the row number by the frame less the first, and the row's four bytes (X offset, Y offset, half width, half height). */
uint8_t stage5_shared_box_row(unsigned index);
Stage5Box stage5_shared_box(unsigned row);

#endif
