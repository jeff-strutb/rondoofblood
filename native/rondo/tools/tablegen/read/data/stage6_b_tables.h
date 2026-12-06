/*
 * stage6_b_tables.h: the tables of stage 6's objects of the overlay at sectors 0A99 to 0AA0 that the second half of its routines
 * read (the record's stage06_more_c.c, enemies_stage0a_temp.c, leaf_c.c, enemies_common_temp.c, stage0608_entries_c.c,
 * enemies_stage06_temp.c and tile_piece_hit_c.c), read from the objects' overlay (data_internal.h overlay_bytes). Each lies at
 * the address the original's code read it at; a reader says which routine reads it. A frame list is a pointer for
 * object_step_frames.
 */
#ifndef RONDO_STAGE6_B_TABLES_H
#define RONDO_STAGE6_B_TABLES_H

#include <stdint.h>

/* A hit box: its centre's offset from the object and its half size. */
typedef struct Stage6Box {
    uint8_t dx, dy, half_w, half_h;
} Stage6Box;

/* A pair of speeds (8.8). */
typedef struct Stage6Velocity {
    int16_t vx, vy;
} Stage6Velocity;

/* The stretch of the stage's X (16 bits) a start argument names: from `from` up to, not including, `to`. */
typedef struct Stage6XRange {
    uint16_t from, to;
} Stage6XRange;

/* ---- the chain of parts and the cave object ---- */
uint16_t stage6_scroll_drift_step(unsigned side);               /* $AFB3 (DriftWithScrollSpeed0A9A): the X step by the scroll speed's sign (0 right, 1 left) */
uint8_t stage6_faces_player(uint8_t state);                     /* $C00F (FaceThePlayerInSomeStatesD): whether the state faces the player */
uint8_t stage6_flip_by_state(uint8_t state);                    /* $C767 (FlipBelowRow50AtRight0A9D): the sprite flip byte by state */

/* ---- the cave object's moves (kind $24's states, enemies_stage0a_temp.c) ---- */
const uint8_t *stage6_walk_list(unsigned phase);                /* $C0ED (WalkByPhase): the frame list by phase (0 to 3) */
int16_t stage6_phase_walk_speed(unsigned phase);                      /* and the X speed, a word, by phase */
uint8_t stage6_move_pick(uint8_t step);                         /* $C21B (ChooseNextMove): the entry of the state table by the move counter's low three bits */
uint8_t stage6_move_state(uint8_t pick);                        /* $C223: the state by entry */
uint8_t stage6_move_wait(unsigned roll);                        /* $C226: the wait by the roll's low two bits */
const uint8_t *stage6_lunge_list(void);                         /* $C260 (StepAndLunge) */
int8_t stage6_lunge_speed(unsigned facing);                     /* $C25E: the X speed high byte by facing */
const uint8_t *stage6_shout_list(uint8_t phase);                /* $C2E4 (StepAndShout): the frame list by byte I */
uint8_t stage6_shout_wait(unsigned roll);                       /* $C2E0: the wait by the roll's low two bits */
const uint8_t *stage6_armor_list(void);                         /* $C347 (StepWithArmor) */
const uint8_t *stage6_pounce_list(void);                        /* $C3C5 (StepAndPounce) */
int16_t stage6_pounce_speed(unsigned step, unsigned facing);    /* $C3BD: the X speed, a word, by the frame less $0C and the facing */
const uint8_t *stage6_flash_list(void);                         /* $C401 (FlashAndCount) */
uint8_t stage6_arrow_cue(unsigned index);                       /* $C43B (FlashAndCount): the eight counts at which an arrow is shot */
int8_t stage6_arrow_speed(unsigned cue, unsigned axis);         /* $C443 (ShootArrow): the arrow's X (0) and Y (1) speed high byte by cue */
Stage6Box stage6_partner_box(uint8_t frame);                    /* $C4AA (FollowPartner): the hit box by the frame of the object before, less 1 */

/* ---- the walkers' tables (0A9D and 0A9E) ---- */
Stage6XRange stage6_x_range(uint8_t arg);                       /* $C626 (PlayerXInRange0A9D) */
int8_t stage6_walk_way_speed(unsigned way);                     /* $C96C (WalkByWorkE0A9E): the X speed high byte by side */
uint8_t stage6_attack_wait(unsigned arg, unsigned round);       /* $CA8F (AttackListSpawn2D0A9E): the wait by start argument and round */
int8_t stage6_jump_speed(unsigned way);                         /* $CAF7 (JumpAfterList0A9E): the X speed high byte by side */
Stage6Velocity stage6_facing_speed(unsigned facing, uint8_t step);   /* $C8AB, $C8AD (SetSpeedByFacingAndStep0A9E): the speeds by facing and byte D */
uint8_t stage6_hitbox_dx(uint8_t frame);                        /* $CD39 (SetHitboxByFrame): the X offset by the frame less $80 */
int8_t stage6_throw_speed(unsigned bit);                        /* $CDB4 (ThrowByNextKindB): the X speed high byte by bit 0 of start_arg */
uint8_t stage6_timer_pair(unsigned pair, unsigned k);           /* $CDCA, $CDE6 (PickTimersAtRandomB, PickAngleAtRandomB): a pair's two bytes (0 first, 1 second) */
uint8_t stage6_angle_pair(unsigned pair, unsigned k);

/* ---- 0A9F and 0AA0 ---- */
uint8_t stage6_drop_wait(unsigned roll);                        /* $D2FB (LightHitDropThenState4_0A9F): OBJ_WORK_F by the roll's low two bits */
Stage6Box stage6_hit_box_92(uint8_t frame);                     /* $D1B9 (HitBoxByFrame0A9F_197): the hit box of a frame from $92 */
Stage6Box stage6_hit_box_ad(uint8_t frame);                     /* $DC3D (HitBoxByFrame0A9F_5F4): the hit box of a frame from $AD */
uint8_t stage6_staggers_in_state(uint8_t state);                /* $D5C2 (StaggerWhenHit0A9F): whether a hit counts in the state */
uint8_t stage6_pattern_substate(unsigned step);                 /* $D743 (NextPatternStep0A9F): the substate by step (0 to 7) */
uint8_t stage6_pattern_pose(uint8_t substate);                /* $D74B: OBJ_WORK_C by substate */
const uint8_t *stage6_lunge_frames_list(void);                  /* $D7E1 (LungeOnFramesB7_0A9F) */
int8_t stage6_lunge_frames_speed(unsigned facing);              /* $D7FC: the X speed high byte by facing */

#endif
