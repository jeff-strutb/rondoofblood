/*
 * stage10_g2_tables.h: the tables of stage 10's objects' overlay (sector 1019) that kinds $2F, $30, $31, $32, $33, $34, $36 and $37
 * read, held in data/stage10_g2_data.h. A frame list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_DATA_STAGE10_G2_TABLES_H
#define RONDO_DATA_STAGE10_G2_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* ---- kind $2F, the walking shooter ---- */

/* @routine 101C:2C0 HitBoxSizeByFrame101C: the hit box (half width, half height) of a frame (the table at $BAD9 by the frame less $74
   names a size, and the table at $BB01 gives two bytes a size). */
typedef struct Stage10G2Box {
    uint8_t half_w, half_h;
} Stage10G2Box;
Stage10G2Box stage10_g2_shooter_box(uint8_t frame);
/* @routine 101C:326 WalkOnFrameChange101C: its walking list ($BB62) and its X speed by its facing (words at $BB6B: right $0400, left
   $FC00). */
FrameList stage10_g2_shooter_walk_list(void);
int16_t stage10_g2_shooter_walk_vx(unsigned facing_left);
/* @routine 101C:39B PickNextSubstate101C: the substate (the table at $BBCA) and the wait (at $BBD2) by the cycle's low three bits. */
uint8_t stage10_g2_shooter_pick_substate(unsigned pick);
uint8_t stage10_g2_shooter_pick_wait(unsigned pick);
/* The lists of its firing substates: 1 @routine 101C:3DA ($BBFC), 2 @routine 101C:46F ($BC95), 3 @routine 101C:4C6 ($BCE1). */
FrameList stage10_g2_shooter_fire_twice_list(void);
FrameList stage10_g2_shooter_fire_end_list(void);
FrameList stage10_g2_shooter_fire_frame_list(void);
/* @routine 101C:790 CycleWhileUnderState2_101C: the slot number (less $11) kind $36's signal names, by its step (the table at $BFD2, 14 bytes). */
uint8_t stage10_g2_signal_slot(unsigned step);

/* ---- kind $30, the shot ---- */

/* @routine 101C:545 LoadShotByArg101C: its first step's X speed's high byte by its facing (the table at $BD74), its Y speed's high
   byte by its start argument ($BD76) and its X speed by its facing (words at $BD78). */
int16_t stage10_g2_shot_start_vx(unsigned facing_left);   /* whole speeds: the original bytes are their high bytes, the low byte 0 */
int16_t stage10_g2_shot_start_vy(unsigned arg);
int16_t stage10_g2_shot_vx(unsigned facing_left);
/* @routine 101C:580 FlyUntilHit101C: the X speed it takes when the player strikes it, by its facing (words at $BD7C: $0100, $FF00). */
int16_t stage10_g2_shot_struck_vx(unsigned facing_left);

/* ---- kinds $31 and $32, the drifting background pieces ---- */

/* @routine 1020:1EA DriftingBackground1020: its Y low byte by its slot less $48 (the table at $D9E2) and its X speed by its pick of 0
   to 3 (words at $DA5A). */
uint8_t stage10_g2_drift_y(uint8_t index);
int16_t stage10_g2_drift_vx(unsigned pick);
/* @routine 1020:190 StartSixDrifting1020: the X place of piece 0 to 7 (words at $D9D2). */
uint16_t stage10_g2_drift_place(unsigned piece);

/* ---- kind $33, the rising waver ---- */

/* @routine 1020:063 StartAtOffsetByWorkG1020: by its pick of 0 to 7, its list's number ($D962), the X offset added to its place (words at
   $D970) and the step of its angle (words at $D980). */
uint8_t stage10_g2_waver_list_number(unsigned pick);
int16_t stage10_g2_waver_offset(unsigned pick);
uint16_t stage10_g2_waver_step(unsigned pick);
/* @routine 1020:0AA StepListByWorkF1020: the frame list a list number names (the table at $DA62). */
FrameList stage10_g2_waver_list(unsigned number);

/* ---- kind $36, the boss's segments ---- */

/* @routine 101D:025 LoadSegmentByArg101D: the hit box of a segment by its start argument (four bytes each from $C065: X offset, Y
   offset, half width, half height). */
typedef struct Stage10G2SegmentBox {
    uint8_t dx, dy, half_w, half_h;
} Stage10G2SegmentBox;
Stage10G2SegmentBox stage10_g2_segment_box(uint8_t arg);
/* @routine 101D:0E1 CircleUntilSignal101D: the point (X and Y words, from $C16F) it circles toward, by its pick of 0 to 7. */
typedef struct Stage10G2Point {
    uint16_t x, y;
} Stage10G2Point;
Stage10G2Point stage10_g2_signal_point(unsigned pick);
/* @routine 101D:18F HomeForAWhile101D: the X offset of the point it homes on beside the player, by its start argument's bit 0 (words at
   $C203: -$30, $30). */
uint16_t stage10_g2_homing_offset(unsigned arg);

/* ---- kind $37, the crossing flyer ---- */

/* @routine 101F:73E CrossFromRandomSide101F: its X speed ($D7F3) and X place ($D7F7) by its facing, and the step its X speed takes by
   its substate's bit 0 ($D7FB), each a word. */
int16_t stage10_g2_cross_vx(unsigned facing_left);
uint16_t stage10_g2_cross_x(unsigned facing_left);
int16_t stage10_g2_cross_step(unsigned bit);

#endif
