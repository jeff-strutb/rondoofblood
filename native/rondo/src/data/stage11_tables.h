/*
 * stage11_tables.h: the tables of stage 11's objects' overlay (sector 1179), held in data/stage11_data.h (written by tools/tablegen
 * from the disc). A reader says which routine reads it and gives the table's entry typed: a list as a FrameList (the animation list a
 * kind steps: pairs of a hold and a frame, ended by a hold of 0), a hitbox as a Stage11Box.
 */
#ifndef RONDO_DATA_STAGE11_TABLES_H
#define RONDO_DATA_STAGE11_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

/* A hitbox: its X offset, Y offset, half width and half height. */
typedef struct Stage11Box {
    uint8_t dx, dy, half_w, half_h;
} Stage11Box;
/* A pair of speeds (8.8). */
typedef struct Stage11Speed {
    int16_t vx, vy;
} Stage11Speed;
/* A piece the bat bursts into: its wait and its life (its first two own bytes), and its X and Y speeds (the original's table bytes are their
   high bytes, the low bytes 0). */
typedef struct Stage11BatBurst {
    uint8_t wait, life;
    int16_t vx, vy;
} Stage11BatBurst;

/* ---- the bat (kind $23) and its pieces (kind $24) ---- */
/* The frame list the bat steps facing the player: the entry of the original's list-word table (the code names 0, 1, 2 and 4, twice
   the entry being the offset it gives). */
FrameList stage11_bat_list(unsigned entry);
/* Its charge's X speed by facing (ChargeWhenPlayerNearB): the original's byte is its high byte, the low byte 0. */
int16_t stage11_bat_charge_x(unsigned facing);
/* The state it takes by the low nibble of the player's distance sum (PickStateByPlayerDistanceC). */
uint8_t stage11_bat_state_by_distance(unsigned sum);
/* Its speeds by work_i (PickSpeedAndTurnFromTable): a row is four bytes, indexed in a byte, so 64 rows. */
Stage11Speed stage11_bat_pick_speed(unsigned row);
/* Its X acceleration by side, 0 or 1 (SwoopAndClimb117B). */
int16_t stage11_bat_pull(unsigned side);
/* The random beat walk's X speed by side, 0 or 1, and its eight timers (TurnOnRandomBeatWalkC). */
int16_t stage11_bat_walk_speed(unsigned side);
uint8_t stage11_bat_walk_timer(unsigned pick);
/* The six pieces it bursts into, by piece number 0 to 5 (SpawnSixPiecesB). */
Stage11BatBurst stage11_bat_piece(unsigned piece);

/* ---- kind $2C: its hitbox by the leader's frame less $29, the row held to $13 (rows 0 to 19) ---- */
Stage11Box stage11_follow_box(unsigned row);
/* ---- kind $2D: its frame by work_d ---- */
uint8_t stage11_fall_frame(unsigned picture);
/* ---- kind $36: its X speed high byte by facing, its frame list, and its hitbox by its frame less $2C (a row is four bytes, indexed
   in a byte, so 64 rows) ---- */
int16_t stage11_spin_speed(unsigned facing);       /* whole X speed: the original byte is its high byte, the low byte 0 */
FrameList stage11_spin_list(void);
Stage11Box stage11_spin_box(unsigned row);
/* ---- kind $37: its hitbox by the leader's frame less 2, the row held to $22 (rows 0 to 34) ---- */
Stage11Box stage11_arm_box(unsigned row);
/* ---- kind $39: the bytes it copies into the stage lists' buffer ---- */
#define STAGE11_COPY_BYTES 0xF0u
uint8_t stage11_copy_byte(unsigned index);
/* ---- kind $27: its X speed (a word) by facing, doubled in a byte, and its frame list ---- */
int16_t stage11_launch_speed(unsigned facing);
FrameList stage11_launch_list(void);
/* ---- kind $2A: its frame list ---- */
FrameList stage11_pass_list(void);
/* ---- kind $30: its hitbox by the leader's frame less 1, below $2D (rows 0 to 44) ---- */
Stage11Box stage11_shield_box(unsigned row);

#endif
