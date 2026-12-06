/*
 * stage4s_tables.h: the tables of stage 4's secret route's objects' overlay (sector 0889) its own kinds read, held in
 * data/stage4s_data.h. A reader says which routine reads it. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE4S_TABLES_H
#define RONDO_STAGE4S_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

typedef struct Stage4sSpeed {
    int16_t vx, vy;
} Stage4sSpeed;

/* A hitbox: its centre's offsets and its half sizes. */
typedef struct Stage4sHitbox {
    uint8_t dx, dy, half_w, half_h;
} Stage4sHitbox;

/* @routine 088A:359 StartThenFallAlongList: its frame list. */
FrameList stage4s_faller_list(void);
/* @routine 088A:37F JumpByStateTable088A37F: its frame list before the boss is beaten and after, and as it falls. */
FrameList stage4s_waker_list(bool beaten);
FrameList stage4s_waker_fall_list(void);
/* @routine 088A:4E4 JumpByStateTable088A4E4: the X speed and the wait of shard `n` (its number). */
int16_t stage4s_shard_vx(unsigned n);
uint8_t stage4s_shard_wait(unsigned n);
/* @routine 088B:68F LoadThenByWorkOverOrigin088B: an echo's place in the boss's trail (two tables, by its number) and its frame
   list. */
uint8_t stage4s_echo_lag(unsigned n);
uint8_t stage4s_echo_lag_shadow(unsigned n);
FrameList stage4s_echo_list(unsigned n);
/* @routine 088B:7AF FollowSlot10WithHitBox (and the boss's own): the hitbox by the boss's frame less 1. */
Stage4sHitbox stage4s_boss_hitbox(uint8_t frame_less_one);
Stage4sHitbox stage4s_follower_hitbox(uint8_t frame_less_one);
/* @routine 088B:7FF JumpByStateTable088B7FF: the X speed (8.8, whole pixels) and wait of bobber `n`. */
int16_t stage4s_bobber_vx(unsigned n);
uint8_t stage4s_bobber_wait(unsigned n);
/* @routine 088C:070 LoadSpeedThenFall088C: the speeds of thrown piece `n`, and its frame list. */
Stage4sSpeed stage4s_thrown_speed(unsigned n);
FrameList stage4s_thrown_list(void);

/* ---- the boss, kind $20 (@routine 088A:56A RunAndRecordPath088A and the code its state table names) ---- */

/* Its frame lists, by the index its code passes (0 to 10). */
FrameList stage4s_boss_list(unsigned index);
/* Whether it turns to face the player in a state, and whether a hit of 5 or more stuns it in a state. */
bool stage4s_boss_faces_player(uint8_t state);
bool stage4s_boss_stunnable(uint8_t state);
/* The kinds it starts in slots $11 to $15. */
uint8_t stage4s_boss_helper_kind(unsigned n);
/* Its walk's X speed by its direction: the whole part in the high byte, 0 in the fraction. */
int16_t stage4s_boss_walk_vx(unsigned direction);
/* Its next move: the wait by its count, the row of picks by its health and a random number, the state a pick names. */
uint8_t stage4s_boss_move_wait(unsigned count);
uint8_t stage4s_boss_move_pick(uint8_t row_and_random);
uint8_t stage4s_boss_move_state(unsigned pick);
/* A random flight's speeds (pick 0 to 7). */
Stage4sSpeed stage4s_boss_flight(unsigned pick);
/* Off the walls: the bounce its random number picks (0 to 4), and its X speed back in (whole pixels, 8.8) by its X's top bit. */
uint8_t stage4s_boss_bounce_pick(unsigned random);
int16_t stage4s_boss_return_vx(unsigned left_half);
/* Its swoop's speed (pick 0 to 3). */
uint16_t stage4s_boss_swoop_speed(unsigned pick);
/* Its dash: the X speed and what it gains a frame, by its facing. */
int16_t stage4s_boss_dash_vx(unsigned facing_left);
int16_t stage4s_boss_dash_slow(unsigned facing_left);
/* Struck down: its X speed by the player's side. */
int16_t stage4s_boss_struck_vx(unsigned side);
/* Its graphics' erasure: the address entry `entry` of the table its step picks, as a tile word; `present` false where the table's
   entry is empty. */
TileWord stage4s_boss_erase_word(unsigned table, unsigned entry, unsigned word, bool *present);

#endif
