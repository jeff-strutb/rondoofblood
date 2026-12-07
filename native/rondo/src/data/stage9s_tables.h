/*
 * stage9s_tables.h: the tables of stage 9's secret route's objects' overlay (sector 0F69) its own kinds read, held in
 * data/stage9s_data.h. A frame list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE9S_TABLES_H
#define RONDO_STAGE9S_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef struct Stage9sSpeed {
    int16_t vx, vy;
} Stage9sSpeed;

/* @routine 0F6B:711: the frame list its own place 0 picks (0 to 6, the table at $BA0A). */
FrameList stage9s_list(unsigned index);

/* @routine 0F6B:100 BreakIntoPiecesAtFifthHit: a piece's speeds (0 to 3). */
Stage9sSpeed stage9s_break_speed(unsigned piece);
/* @routine 0F6B:72F LoadRecordFrameByKindThenFall: its frame and its wait by its start argument (0 to 4). */
uint8_t stage9s_hanging_frame(unsigned arg);
uint8_t stage9s_hanging_wait(unsigned arg);
/* @routine 0F6C:024 DroppingPieceStep: by its start argument (0 to 3) its list, facing, first step's X speed and
   speeds; its sparks' X speed (whole speeds: the original's bytes are their high bytes, the low byte 0). */
uint8_t stage9s_drop_list(unsigned arg);
uint8_t stage9s_drop_facing(unsigned arg);
int16_t stage9s_drop_step_x(unsigned arg);
Stage9sSpeed stage9s_drop_speed(unsigned arg);
int16_t stage9s_drop_spark_vx(unsigned arg);
/* @routine 0F6C:135 ShardByArgArc0F6C: by its start argument (0 to 6) its frame, its first step's X and Y speeds' high bytes and
   its speeds. */
uint8_t stage9s_shard_frame(unsigned arg);
int16_t stage9s_shard_step_x(unsigned arg);
int16_t stage9s_shard_step_y(unsigned arg);
Stage9sSpeed stage9s_shard_speed(unsigned arg);
/* @routine 0F6D:42D PieceArcThenRest0F6D: by its start argument (0 or 1) its frame, speeds and floor. */
uint8_t stage9s_piece_frame(unsigned arg);
Stage9sSpeed stage9s_piece_speed(unsigned arg);
uint8_t stage9s_piece_floor(unsigned arg);
/* @routine 0F6D:4B6 ShardUpThenRest0F6D: its speeds by a random pick (0 to 3). */
Stage9sSpeed stage9s_rising_speed(unsigned pick);

/* @routine 0F6C:39C BossFrameRoutinesD, the boss (kind $28): */
typedef struct Stage9sBox {
    uint8_t half_w, half_h, dx, dy;
} Stage9sBox;
/* the frame list its own place 0 picks (0 to 15, the table at $C585) */
FrameList stage9s_boss_list(unsigned index);
/* whether it is hittable in state `state` (0 to $0E) */
uint8_t stage9s_boss_hittable(unsigned state);
/* its hitbox by its frame */
Stage9sBox stage9s_boss_box(uint8_t frame);
/* whether a new frame at list step `step` of its turning list turns it */
uint8_t stage9s_boss_turns_at(uint8_t step);
/* the point a wall is looked for at, along X, by word number: 0 and 1 near (8 right, 8 left), 2 and 3 far (16 right, 16 left) */
int16_t stage9s_boss_wall_dx(unsigned word);
/* its hop's X speed by the player's distance band (0 to 3) */
int16_t stage9s_boss_hop_vx(unsigned band);
/* the slowing of its slide by its facing: after a throw ($BE61), a lunge ($C160) and a hurt ($C222) */
int16_t stage9s_boss_throw_slowing(unsigned facing_left);
int16_t stage9s_boss_lunge_slowing(unsigned facing_left);
int16_t stage9s_boss_hurt_slowing(unsigned facing_left);

#endif
