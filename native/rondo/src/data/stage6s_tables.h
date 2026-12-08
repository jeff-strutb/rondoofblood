/*
 * stage6s_tables.h: the tables of stage 6's secret route's objects' overlay (sector 0B49) its own kinds read, held in
 * data/stage6s_data.h. A frame list is a FrameList for object_play_list; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE6S_TABLES_H
#define RONDO_STAGE6S_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/video_tables.h"

typedef struct Stage6sSpeed {
    int16_t vx, vy;
} Stage6sSpeed;

typedef struct Stage6sHitbox {
    uint8_t dx, dy, half_w, half_h;
} Stage6sHitbox;

typedef enum Stage6sList {
    S6_LIST_GATE_OPEN,                  /* $AF8A @routine 0B4A:6B6 */
    S6_LIST_FLAME,                      /* $BF4C @routine 0B4C:70C FlyFromSlot10_0B4C */
    S6_LIST_FALLING_BLOCK,              /* $C0F6 @routine 0B4D:08F */
    S6_LISTS
} Stage6sList;
FrameList stage6s_list(Stage6sList list);

/* @routine 0B4A:39F: scatter piece `n` (0 to 23): its frame index, its first step (X and Y speeds, whole), then its speeds. */
typedef struct Stage6sScatter {
    uint8_t index;
    int16_t step_vx, step_vy;
    int16_t vx, vy;
} Stage6sScatter;
Stage6sScatter stage6s_scatter(unsigned n);
/* @routine 0B4A:558 (and 0B4D:063): the level's shake by the wave counter's low bits. */
uint16_t stage6s_shake(unsigned phase);
uint16_t stage6s_column_shake(unsigned phase);
/* @routine 0B4A:5A3: the cracked wall's hitbox Y offset and frame by its cracks (1 and 2), and its pieces' X speed by side. */
uint8_t stage6s_wall_dy(unsigned cracks);
uint8_t stage6s_wall_frame(unsigned cracks);
int16_t stage6s_wall_piece_vx(unsigned side);
/* @routine 0B4C:70C: the flame's X speed's high byte by its facing, and its half size by its frame less 1. */
int16_t stage6s_flame_vx(unsigned facing_left);
uint8_t stage6s_flame_half_w(uint8_t frame_less_one);
uint8_t stage6s_flame_half_h(uint8_t frame_less_one);
/* @routine 0B4C:755: the leaper's first X speed's high byte by its facing, and its speeds by its number. */
int16_t stage6s_leap_vx(unsigned facing_left);
Stage6sSpeed stage6s_leap_speed(unsigned n);
/* @routine 0B4C:7B1: the boss's hitbox follower's hitbox by the boss's frame less 1. */
Stage6sHitbox stage6s_follower_hitbox(uint8_t frame_less_one);
/* @routine 0B4D:013: the column's frame by its count's low bit. */
uint8_t stage6s_column_frame(unsigned bit);
/* @routine 0B4D:08F: a falling block's wait by its start argument. */
uint8_t stage6s_block_wait(unsigned arg);
/* @routine 0B4D:0FF: its dissolve: word `word` of pattern `pattern` (0 to 6). */
#define STAGE6S_DISSOLVE_PATTERNS 7u
#define STAGE6S_DISSOLVE_WORDS 64u
TileWord stage6s_dissolve_word(unsigned pattern, unsigned word);
/* @routine 0B4A:6B6: the map entry its burnt floor clears at the place byte `place` (the original's video address $0Fxx). */
MapPlace stage6s_floor_place(uint8_t place);

/* ---- the boss, kind $24 (@routine 0B4B:556 BossFrameRoutinesB and the code its state table names) ---- */

typedef enum Stage6sBossList {
    S6B_LIST_WALK,                      /* $B7F8 */
    S6B_LIST_PICK,                      /* $B8D2 */
    S6B_LIST_CROUCH,                    /* $B936 */
    S6B_LIST_LEAP,                      /* $B97D */
    S6B_LIST_BREATHE,                   /* $B9D5 */
    S6B_LIST_CHARGE,                    /* $BA3C */
    S6B_LIST_STOMP_RIGHT,               /* $BAA9 */
    S6B_LIST_STOMP_LEFT,                /* $BAB2 */
    S6B_LIST_STOMP_FALL,                /* $BAFD */
    S6B_LIST_SLAM,                      /* $BB1F */
    S6B_LIST_JAB,                       /* $BC00 */
    S6B_LIST_SWIPE,                     /* $BC22 */
    S6B_LIST_STRUCK,                    /* $BC9B */
    S6B_LIST_STRUCK_END,                /* $BCC3 */
    S6B_LIST_DYING,                     /* $BD57 */
    S6B_LIST_STAGGER,                   /* $BDB2 */
    S6B_LIST_TOPPLE,                    /* $BE1A */
    S6B_LIST_COLLAPSE,                  /* $BE76 */
    S6B_LISTS
} Stage6sBossList;
FrameList stage6s_boss_list(Stage6sBossList list);
/* By its state: whether it turns to the player every 8 frames, its damage row, and whether a hit of 5 or more staggers it. */
uint8_t stage6s_boss_faces(uint8_t state);
uint8_t stage6s_boss_damage_row(uint8_t state);
uint8_t stage6s_boss_staggers(uint8_t state);
/* Its hitbox by its frame less 1. */
Stage6sHitbox stage6s_boss_hitbox(uint8_t frame_less_one);
/* Its awakening's steps (from 1): the frame ($FF ends them), the script and the wait. */
uint8_t stage6s_boss_wake_frame(unsigned step);
uint8_t stage6s_boss_wake_script(unsigned step);
uint8_t stage6s_boss_wake_wait(unsigned step);
/* Its walk's X speed's whole part (pixels a frame) by its direction; its next walk's length by its count. */
int8_t stage6s_boss_walk_speed(unsigned direction);
uint8_t stage6s_boss_walk_length(unsigned count);
/* Its next move: the row by its health and a random number, then the state the pick names. */
uint8_t stage6s_boss_move_pick(uint8_t row_and_random);
uint8_t stage6s_boss_move_state(unsigned pick);
/* Its leap's speeds by the distance to the player over 32. */
Stage6sSpeed stage6s_boss_leap(unsigned distance_step);
/* Its charge: its step's X speed and its run's, by its facing; its stomp's hop by its facing. */
int8_t stage6s_boss_charge_step(unsigned facing_left);
int16_t stage6s_boss_charge_run_vx(unsigned facing_left);
int16_t stage6s_boss_stomp_hop_vx(unsigned facing_left);
/* Its jab's step by its facing; struck, its X speed by its facing. */
int8_t stage6s_boss_jab_step(unsigned facing_left);
int16_t stage6s_boss_struck_vx(unsigned facing_left);
/* Dying: its stagger's X speed and its topple's, by its facing; its bounces' Y speeds by its count. */
int16_t stage6s_boss_stagger_vx(unsigned facing_left);
int16_t stage6s_boss_topple_vx(unsigned facing_left);
int16_t stage6s_boss_bounce_vy(unsigned count);
/* Dying: the sixteen counts it throws at, the piece's X and Y speeds, and the scripts of frames $48 to $4A. */
#define STAGE6S_BOSS_THROWS 16u
uint8_t stage6s_boss_throw_count(unsigned n);
int16_t stage6s_boss_throw_vx(unsigned n);
int16_t stage6s_boss_throw_vy(unsigned n);
uint8_t stage6s_boss_collapse_script(unsigned n);
/* Its slam's mark on the map: the entry at column `column` of the floor's row (the original's video address $06xx). */
MapPlace stage6s_slam_place(uint8_t column);
uint8_t stage6s_slam_mark_kind(void);                   /* the terrain kind of the slam's mark */
uint8_t stage6s_floor_blank_kind(void);                 /* and of the burnt floor's blank entry */

#endif
