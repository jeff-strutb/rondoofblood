/*
 * stage7s_tables.h: the tables of stage 7's secret route's objects' overlay (sector 0CA9) its own kinds read, at the addresses the
 * original's code read them at. A frame list is a pointer for object_step_frames; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE7S_TABLES_H
#define RONDO_STAGE7S_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/video_tables.h"

typedef enum Stage7sList {
    S7_LIST_BLOCK,                      /* $B187 @routine 0CAB:12F */
    S7_LIST_SHARD,                      /* $BC6F @routine 0CAC:3C1 StartScatteringPiece */
    S7_LIST_BOUNCER,                    /* $BD51 @routine 0CAC:47A */
    S7_LIST_SPARK,                      /* $C0A3 @routine 0CAD:066 SparkPop0CAD */
    S7_LIST_CAGE_SHAKE,                 /* $C196 @routine 0CAD:0BC ShatterOnHits */
    S7_LIST_CAGE_ROLL,                  /* $C191 */
    S7_LISTS
} Stage7sList;
const uint8_t *stage7s_list(Stage7sList list);
/* The lists by a number: kind $28's three, kind $26's three, kind $2B's eight (by start argument), kind $2C's eight. */
const uint8_t *stage7s_sounded_list(unsigned n);
const uint8_t *stage7s_drifter_list(unsigned n);
const uint8_t *stage7s_ring_list(unsigned arg);
const uint8_t *stage7s_orbit_list(unsigned n);

typedef struct Stage7sSpeed {
    int16_t vx, vy;
} Stage7sSpeed;

/* @routine 0CAB:12F: the block's wait by its start argument. */
uint8_t stage7s_block_wait(unsigned arg);
/* @routine 0CAB:882 FollowAndFacePlayer: whether the eye shows at the boss's frame. */
uint8_t stage7s_eye_shows(uint8_t boss_frame);
/* @routine 0CAB:8EF StartSoundedPiece: its X speed's high byte by its facing, its sound by its number. */
uint8_t stage7s_sounded_vx_high(unsigned facing_left);
uint8_t stage7s_sounded_sound(unsigned n);
/* @routine 0CAB:94E StartSideDrifter: its X speed's high byte by its facing, its speeds by its number. */
uint8_t stage7s_drifter_vx_high(unsigned facing_left);
Stage7sSpeed stage7s_drifter_speed(unsigned n);
/* @routine 0CAC:3C1: the shard's speed words (pick 0 to 7): its first step's, then its X and Y speeds. */
int16_t stage7s_shard_step(unsigned pick);
int16_t stage7s_shard_vx(unsigned pick);
int16_t stage7s_shard_vy(unsigned pick);
/* @routine 0CAC:47A: the bouncer's X speed's high byte by its facing, its speed (pick 0 to 7), its angle by its start argument, its
   half height by its frame less $17. */
uint8_t stage7s_bouncer_vx_high(unsigned facing_left);
uint16_t stage7s_bouncer_speed(unsigned pick);
uint8_t stage7s_bouncer_angle(unsigned arg);
uint8_t stage7s_bouncer_half_h(unsigned frame_less_17);
/* @routine 0CAC:59D: the hunter's turn (pick 0 to 3). */
uint8_t stage7s_hunter_turn(unsigned pick);
/* @routine 0CAC:6C3: the ring's angle by its start argument (less $A0). */
uint8_t stage7s_ring_angle(unsigned arg);
/* @routine 0CAC:7BE: the orbiter's angle by its number. */
uint8_t stage7s_orbit_angle(unsigned n);
/* @routine 0CAD:0BC ShatterOnHits: the item it leaves by the player's stock (at most 4). */
uint8_t stage7s_cage_item(unsigned stock);
/* @routine 0CAD:165 WatchVramForMark: the map entry it watches (the original's video address $05FB). */
MapPlace stage7s_watch_place(void);

/* ---- the boss, kind $24 (@routine 0CAB:18E StepWithGuardTable and the code its state table names) ---- */

typedef enum Stage7sBossList {
    S7B_LIST_RISE,                      /* $B3E0 */
    S7B_LIST_SUMMON,                    /* $B582 */
    S7B_LIST_VANISH,                    /* $B5E6 */
    S7B_LIST_APPEAR,                    /* $B65B */
    S7B_LIST_TURN_RIGHT,                /* $B793 */
    S7B_LIST_TURN_LEFT,                 /* $B79E */
    S7B_LIST_PLAYER_DOWN,               /* $B7C4 */
    S7B_LIST_RECOIL,                    /* $B829 */
    S7B_LIST_DEATH,                     /* $B86A */
    S7B_LIST_DEATH_FLOAT,               /* $B8AB */
    S7B_LIST_DEATH_GLOW,                /* $B989 */
    S7B_LIST_DEATH_FALL,                /* $BA0D */
    S7B_LISTS
} Stage7sBossList;
const uint8_t *stage7s_boss_list(Stage7sBossList list);
/* The list channel 5 list (less $81) its frame names; 0 none. */
uint8_t stage7s_boss_frame_list(uint8_t frame);
/* Its hitbox by its frame less 1: whether it has one, and the box. */
typedef struct Stage7sHitbox {
    uint8_t dx, dy, half_w, half_h;
} Stage7sHitbox;
bool stage7s_boss_hitbox(uint8_t frame_less_one, Stage7sHitbox *box);
/* Its drift: the wait between drifts (pick 0 to 3), the speed by its drift count, the slowing by it, and its pause (pick 0 to 3). */
uint8_t stage7s_boss_drift_wait(unsigned pick);
uint16_t stage7s_boss_drift_speed(unsigned count);
uint8_t stage7s_boss_drift_slow(unsigned count);
uint8_t stage7s_boss_drift_pause(unsigned pick);
/* Its attack picked by its health's row and its count. */
uint8_t stage7s_boss_attack(uint8_t row_and_count);
/* Where it reappears (pick 0 to 7, for X and for Y). */
uint8_t stage7s_boss_appear_place(unsigned pick);
/* Dying: the eight angles it sends orbiters at, and the sound by the angle's index. */
uint8_t stage7s_boss_orbit_angle(unsigned n);
uint8_t stage7s_boss_orbit_sound(unsigned n);

#endif
