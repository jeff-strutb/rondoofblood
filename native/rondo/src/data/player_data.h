/*
 * player_data.h: Richter's tables as the game holds them: the schema of gen/player_data.c, which tools/tablegen/gen_player.c
 * writes from the disc (the player overlay, which the extraction readers load themselves: scene 0's first read). data/player_tables.c
 * reads them for the rest of the game (player_tables.h says what each is). An array's length is the table's own entries in the original
 * (the reference's ram.h labels give each one's extent; where there is none, the entries the game reads), and the reason is written
 * at each; a reader ends the run with a message for an index past it.
 *
 * Domains used below (each from the code that reads the table):
 *   state: Richter's state is 0 to 12 (PLAYER_STATES): the thirteen words of the original's own state table; every write to it
 *     in the player's code is a STATE_* constant or one of the climb tables below, whose values the generator checks are 5 to 8.
 *   facing: 0 or 1 (a facing, KNOCK_RIGHT, a side): the writers are 0 and 1, the stage entry records' facing byte (0, 1, or $FF
 *     which is not stored; read from every section's record of all 24 stages) and the climb tables' facings (0 and 1).
 *   item: item_in_hand, 0 to 8 (PLAYER_ITEMS): its writers are 0 and the item change's table, which gives 2 to 8.
 *   attack kind: 0 (the whip) or the item attack table's values, 0 to 3 (PLAYER_ATTACK_KINDS).
 *   climb way: the state less 5, 0 to 3 (PLAYER_CLIMB_WAYS); the handlers that read it run in states 5 to 8 only.
 */
#ifndef RONDO_PLAYER_DATA_H
#define RONDO_PLAYER_DATA_H

#include <stdint.h>

#include "data/player_tables.h"

#define PLAYER_STATES 13
#define PLAYER_FACINGS 2
#define PLAYER_ITEMS 9
#define PLAYER_ATTACK_KINDS 4
#define PLAYER_CLIMB_WAYS 4
#define PLAYER_CLIMB_LAND_STEPS 8       /* RichterClimbLandStepsRight 0xAE4E to Left 0xAE56, and Left's 8 (ram.h:599-600): by the column across a tile */
#define PLAYER_ANIMATION_SOUNDS 122     /* AnimationSounds 0xBE8E to AnimationHitboxIndex 0xBF08 (ram.h:459-460) */
#define PLAYER_ANIMATION_HITBOX_INDEXES 124     /* AnimationHitboxIndex 0xBF08 to AnimationHitbox 0xBF84 (ram.h:460-461) */
#define PLAYER_ANIMATION_HITBOXES 12    /* the hitbox numbers the index table gives, 0 to 11 (gen_player.c checks it): the first 48 bytes of 0xBF84 */
#define PLAYER_CHARGE_COLOURS 12        /* RichterChargePads 0xC4EB, 2 pads, then the colours to RichterFlashFlags 0xC4F9 (ram.h:759-760) */
#define PLAYER_FLASH_FLAGS 12           /* RichterFlashFlags 0xC4F9 to RichterWhipAnimations 0xC505 */
#define PLAYER_FRAME_HITBOXES 146       /* RichterFrameHitboxes 0xDD56 to RichterObjectHitboxes 0xDDE8 (ram.h:762-763) */
#define PLAYER_OBJECT_HITBOXES 31       /* the hitbox numbers 0 to 30 that the frame table gives (the kind $0D pieces use 17 to 20); the
                                           original's table has no label after it, so the entries the game reads are the table's */
#define PLAYER_PROBES 4                 /* the probe pairs: two of the low climb, two of the high */
#define PLAYER_OWN_SLOTS 16             /* slots 1 to 15, indexed by the slot */

typedef struct PlayerData {
    /* ---- the tables ---- */
    uint8_t foot_y_by_state[PLAYER_STATES];                         /* by state */
    uint8_t hit_invulnerable_frames[8];                             /* by the hit's kind, hit_taken & 7 */
    uint8_t attack_animations[PLAYER_ATTACK_KINDS];                 /* by attack kind */
    int8_t ledge_nudge[PLAYER_FACINGS];                            /* by facing */
    int8_t ledge_nudge_b[PLAYER_FACINGS];
    uint8_t air_step3_frames[2];                                    /* by bit 0 of half the animation timer */
    uint8_t air_step3_animations[PLAYER_ITEMS];                     /* by item */
    uint8_t air_attack_animations[PLAYER_ATTACK_KINDS];             /* by attack kind */
    uint8_t land_attack_animations[PLAYER_ATTACK_KINDS];            /* by attack kind */
    uint8_t climb_land_attack_animations[2 * PLAYER_ATTACK_KINDS];  /* by twice the attack kind plus (state less 5) >> 1 of states 5 to 8 */
    uint8_t climb_land_states[4];                                   /* by facing, or facing plus 2 */
    uint8_t climb_land_frames[4];
    uint8_t climb_land_animations[4];
    int8_t climb_land_steps_right[PLAYER_CLIMB_LAND_STEPS];        /* by g.column_x[0], the pixel across a tile */
    int8_t climb_land_steps_left[PLAYER_CLIMB_LAND_STEPS];
    uint8_t crash_frames[4 + PLAYER_ATTACK_KINDS];                  /* by 0 (states 5, 6) or 4 (states 7, 8) plus attack kind */
    int16_t climb_step_speeds[8];                                   /* by twice the climb way, and that plus 1: the 8.8 speed (a whole number of pixels) */
    uint8_t climb_pad_on[PLAYER_CLIMB_WAYS];                        /* by climb way */
    uint8_t climb_pad_on_across[PLAYER_CLIMB_WAYS];
    uint8_t climb_pad_on_up_down[PLAYER_CLIMB_WAYS];
    uint8_t climb_pad_back[PLAYER_CLIMB_WAYS];
    uint8_t climb_pad_back_across[PLAYER_CLIMB_WAYS];
    uint8_t climb_pad_back_up_down[PLAYER_CLIMB_WAYS];
    uint8_t climb_back_animations[PLAYER_CLIMB_WAYS];
    uint8_t climb_back_frames[PLAYER_CLIMB_WAYS];
    uint8_t climb_back_facings[PLAYER_CLIMB_WAYS];
    uint8_t climb_back_states[PLAYER_CLIMB_WAYS];
    uint8_t climb_animations[PLAYER_CLIMB_WAYS];
    uint8_t climb_low_probes[2];                                  /* by the way of states 5 and 6: the number of the probe pair (the original's byte offset halved) */
    uint8_t climb_reach_facings[2];                                 /* by the way less its pair: states 5, 6 or 7, 8 */
    int8_t climb_pull_steps[2];                                    /* by the way of states 5 and 6 */
    uint8_t climb_pull_pads[2];
    uint8_t crash_end_frames[2];                                    /* by (state less 5) >> 1 of states 5 to 8 */
    uint8_t crash_end_animations[2];
    uint8_t climb_steps_hurt_as_standing[6];                        /* by the step of a climb state, 0 to 5 (the six words of the climb's step table) */
    uint8_t hurt_from_air_states[PLAYER_STATES];                    /* by the state he was hit in */
    uint8_t hurt_resume_frames[2];                                  /* by (state hit in less 5) >> 1 of states 5 to 8 */
    uint8_t turn_states[PLAYER_STATES];                             /* by state */
    uint8_t invincible_scripts[6];                                  /* by mark, below INVINCIBLE_MARKS */
    uint8_t invincible_marks[6];
    PlayerProbeOffset probe_offsets[PLAYER_PROBES];                 /* by the probe's number: 0, 1 (the low climb's) and 2, 3 (the high's) */
    uint8_t item_costs[PLAYER_ITEMS];                               /* by item: hearts, a number */
    uint8_t item_crash_lists[PLAYER_ITEMS];
    uint8_t item_crash_scripts[PLAYER_ITEMS];
    uint8_t item_third_costs[PLAYER_ITEMS];                         /* hearts, a number */
    uint8_t item_second_costs[PLAYER_ITEMS];                        /* hearts, a number */
    uint8_t item_use_costs[PLAYER_ITEMS];                           /* hearts, a number */
    uint8_t item_use_lists[PLAYER_ITEMS];
    uint8_t item_use_scripts[PLAYER_ITEMS];
    uint8_t item_attacks[PLAYER_ITEMS];
    int8_t column_offsets[10];                                     /* by twice the column (0 to 4) plus facing */
    int8_t wall_reach[2];                                          /* by side, 0 or 1 */
    uint8_t wall_push_bits[2];                                      /* by side */
    uint8_t animation_sounds[PLAYER_ANIMATION_SOUNDS];               /* by frame */
    uint8_t animation_hitbox_index[PLAYER_ANIMATION_HITBOX_INDEXES];    /* by frame */
    PlayerHitbox animation_hitbox[PLAYER_ANIMATION_HITBOXES];       /* by the hitbox number */
    int8_t death_piece_x_offset[PLAYER_OWN_SLOTS];
    int8_t death_piece_y_offset[PLAYER_OWN_SLOTS];
    int8_t companion_place_y[4];                                   /* by (the frame tick's bit 1) | (slot less 1) of slots 1, 2 */
    int8_t companion_place_x[4];
    uint8_t whip_animations[PLAYER_STATES];                         /* by state */
    uint8_t charge_pads[2];                                         /* by facing */
    uint8_t charge_colours[PLAYER_CHARGE_COLOURS];                  /* by a charged whip's count less $0E (2 plus it was the original's index in the pads' table) */
    uint8_t flash_flags[PLAYER_FLASH_FLAGS];                        /* by the count less $0E */
    uint8_t frame_hitboxes[PLAYER_FRAME_HITBOXES];                   /* by frame */
    PlayerHitbox object_hitboxes[PLAYER_OBJECT_HITBOXES];           /* by the hitbox number */
    int16_t walk_speeds[PLAYER_FACINGS];                           /* by facing */
    int16_t backstep_speeds[PLAYER_FACINGS];
    int16_t jump_speeds[PLAYER_FACINGS];
    int16_t knock_speeds[PLAYER_FACINGS];
    int16_t fall_drift_speeds[PLAYER_FACINGS];
    int16_t air_turn_speeds[PLAYER_FACINGS];
    int16_t throw_speeds_x[PLAYER_FACINGS];                        /* by KNOCK_RIGHT, 0 or 1 */
    int16_t thrown_land_speeds_x[PLAYER_FACINGS];
    int16_t knock_speeds_x[PLAYER_FACINGS];                        /* by side */
    int16_t leap_speeds[PLAYER_FACINGS];
    int16_t object_speeds_y[9];                                    /* by the entries the objects ask for: 1 to 6 and 8 */
    int16_t object_speeds_x[8];                                    /* by the entries 0 to 7 */
    int16_t death_piece_x_speed[PLAYER_OWN_SLOTS];                 /* by slot, 1 to 15 */
    int16_t death_piece_y_speed[PLAYER_OWN_SLOTS];                 /* by slot, 1 to 15: the whole (negative) speed, as 16 bits */
    int16_t wall_lifts[6];                                         /* by the wall probe's column, below 6 */
    /* ---- the animations' lists, by animation: only those the game starts ---- */
    const PlayerAnimEntry *animations;                              /* by animation number, found by search: the animations the game starts */
    unsigned animation_count;
} PlayerData;

extern const PlayerData player_data;

#endif
