/*
 * stage5s_tables.h: the tables of stage 5's secret route's objects' overlay (sector 09E9) its own kinds read, at the addresses the
 * original's code read them at. A frame list is a pointer for object_step_frames; a reader says which routine reads it.
 */
#ifndef RONDO_STAGE5S_TABLES_H
#define RONDO_STAGE5S_TABLES_H

#include <stdint.h>

typedef struct Stage5sSpeed {
    int16_t vx, vy;
} Stage5sSpeed;

typedef struct Stage5sHitbox {
    uint8_t dx, dy, half_w, half_h;
} Stage5sHitbox;

typedef enum Stage5sList {
    S5_LIST_STANDING_A,                 /* $B70B @routine 09EA:6CD StartOnPlayerAnimation, by slot $10's state */
    S5_LIST_STANDING_B,                 /* $B718 */
    S5_LIST_SPARK,                      /* $B781 @routine 09EA:725 StartFallingSpark09 */
    S5_LIST_DROP_FALL,                  /* $B9F2 @routine 09EC:18D */
    S5_LIST_DROP_END,                   /* $BA14 */
    S5_LIST_SHARD,                      /* $BB0D @routine 09EC:27C LoadTwoSpeeds09EC */
    S5_LIST_RIDER,                      /* $BB33 @routine 09EC:31A LoadThenRideSlot10_09EC */
    S5_LIST_FLASH,                      /* $BC00 @routine 09EC:3D9 LoadFaceOrListClear09EC */
    S5_LIST_STILL,                      /* $C112 @routine 09EC:8EA StartThenStepList */
    S5_LISTS
} Stage5sList;
const uint8_t *stage5s_list(Stage5sList list);
/* @routine 09EA:6CD: which standing list slot $10's state picks (S5_LIST_STANDING_A or _B). */
Stage5sList stage5s_standing_list(uint8_t boss_state);

/* @routine 09EA:4FF PickWaterOnTenth: the scroll's shake by the wave counter's low bits. */
uint16_t stage5s_shake(unsigned phase);
/* Its burst: X and Y speeds' high bytes by its start argument; its swing: speed, angle, the speed's fall, the angle's step. */
uint8_t stage5s_waker_vx_high(unsigned arg);
uint8_t stage5s_waker_vy_high(unsigned arg);
typedef struct Stage5sSwing {
    uint8_t speed, angle, slow, turn;
} Stage5sSwing;
Stage5sSwing stage5s_waker_swing(unsigned arg);

/* @routine 09EA:725: its X speed by its facing. */
int16_t stage5s_spark_vx(unsigned facing_left);
/* @routine 09EA:7A4 FollowPlayerHitbox: the hitbox by slot $10's frame less 5. */
Stage5sHitbox stage5s_follower_hitbox(uint8_t frame_less_five);
/* @routine 09EB:7D3: a rising bubble's wait by its slot less $18. */
uint8_t stage5s_bubble_wait(unsigned n);
/* @routine 09EC:03C: a tail part's wait by its slot less $12, its angle's steps, the head's offset by its facing, and its fall. */
uint8_t stage5s_tail_wait(unsigned n);
uint16_t stage5s_tail_turn(unsigned step);
uint8_t stage5s_tail_lead_vx_high(unsigned facing_left);
Stage5sSpeed stage5s_tail_fall(unsigned n);
/* @routine 09EC:18D: its X speed's high byte by its facing. */
uint8_t stage5s_drop_vx_high(unsigned facing_left);
/* @routine 09EC:223: a falling bit's wait by its slot less $20. */
uint8_t stage5s_bit_wait(unsigned n);
/* @routine 09EC:27C LoadTwoSpeeds09EC: shard `n`'s first step (X and Y speeds' high bytes) and its speeds after. */
uint8_t stage5s_shard_step_x(unsigned n);
uint8_t stage5s_shard_step_y(unsigned n);
Stage5sSpeed stage5s_shard_speed(unsigned n);
/* @routine 09EC:340 ScatterBit09EC: speed pick 0 to 15. */
Stage5sSpeed stage5s_scatter_speed(unsigned pick);
/* @routine 09EC:7BC (the swimmer): its list by its phase, and its X speed by its phase and facing. */
const uint8_t *stage5s_swimmer_list(unsigned phase);
int16_t stage5s_swimmer_vx(unsigned phase, unsigned facing_left);

/* ---- the boss, kind $21 (@routine 09EA:547 StepWithHitTable and the code its state table names) ---- */

typedef enum Stage5sBossList {
    S5B_LIST_WALK,                      /* $AEC3 */
    S5B_LIST_SPIT,                      /* $AF89 */
    S5B_LIST_ROAR,                      /* $AFFE */
    S5B_LIST_HURT,                      /* $B060 */
    S5B_LIST_DROP,                      /* $B101 */
    S5B_LIST_SWIM,                      /* $B13B */
    S5B_LIST_RISE,                      /* $B31C */
    S5B_LIST_STRUCK,                    /* $B41C */
    S5B_LISTS
} Stage5sBossList;
const uint8_t *stage5s_boss_list(Stage5sBossList list);
/* Whether it faces the player in a state; the hit-reaction row of a state (0: none) and the state that row leads to. */
uint8_t stage5s_boss_faces(uint8_t state);
uint8_t stage5s_boss_hit_row(uint8_t state);
uint8_t stage5s_boss_hit_state(uint8_t row);
/* Its health's thresholds and the states they lead to, by how many it has passed. */
uint8_t stage5s_boss_health_mark(unsigned passed);
uint8_t stage5s_boss_health_state(unsigned passed);
/* Its hitbox by its frame less 5. */
Stage5sHitbox stage5s_boss_hitbox(uint8_t frame_less_five);
/* Its next move by a random bit: the state and the sound; and the wait by a random number (0 to 3). */
uint8_t stage5s_boss_move_state(unsigned pick);
uint8_t stage5s_boss_move_sound(unsigned pick);
uint8_t stage5s_boss_move_wait(unsigned pick);
/* The animation timers at which its spit starts script $80 plus the index (indices 0 to 7 for frame 8, 8 to 21 for frame $0A). */
uint8_t stage5s_boss_spit_timer(unsigned index);
/* Its swim's next step by a random number (0 to 15), and its X speed by another (0 to 3). */
uint8_t stage5s_boss_swim_pick(unsigned pick);
int16_t stage5s_boss_swim_vx(unsigned pick);
/* Its wave (0 to 3): the speed its cosine scales, and its angle's step (a word). */
uint16_t stage5s_boss_wave_speed(unsigned wave);
uint16_t stage5s_boss_wave_step(unsigned wave);
/* Sinking at the end: the eight frame counts it throws at, and the piece's X and Y speeds' high bytes. */
#define STAGE5S_BOSS_THROWS 8u
uint8_t stage5s_boss_throw_count(unsigned n);
uint8_t stage5s_boss_throw_vx_high(unsigned n);
uint8_t stage5s_boss_throw_vy_high(unsigned n);

#endif
