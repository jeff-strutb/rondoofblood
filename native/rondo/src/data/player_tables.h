/*
 * player_tables.h: Richter's tables, as typed readers.
 *
 * Richter's tables were in an overlay of 16 KB that the original ran at $A000 to $DFFF. They are now generated at build time as
 * typed arrays (player_data.h, written by tools/tablegen/gen_player.c) and player_tables.c indexes those: nothing here is an
 * address, and no reader hands out the overlay. The game asks for a table by what it is and reads its elements. Each table's
 * comment names the record's symbol (src/rondo/include/ram.h) and the routine that read it.
 */
#ifndef RONDO_PLAYER_TABLES_H
#define RONDO_PLAYER_TABLES_H

#include <stdint.h>

/* A hitbox: the centre's X and Y offsets (signed) from the object and the half width and half height. */
typedef struct PlayerHitbox {
    int8_t dx, dy;
    uint8_t half_w, half_h;
} PlayerHitbox;

/* A probe: how far across (signed) from his X and how far down (a row count) from his Y a point of the terrain lies. */
typedef struct PlayerProbeOffset {
    int8_t across;
    uint8_t down;
} PlayerProbeOffset;

/* The tables of Richter (slot 0), each read by what it holds and by what it is indexed. A table has as many elements as the game
   can ask for (player_data.h says why for each); an index past them ends the run with a message naming the table. Each comment
   names the record's symbol (src/rondo/include/ram.h). */

/* ---- by state ---- */
uint8_t player_foot_y(unsigned state);                          /* PlayerFootYByState: how far above his position the spike probe reads */
uint8_t player_turn_state(unsigned state);                      /* RichterTurnStates: whether a state lets him turn at the screen's middle */
uint8_t player_whip_animation(unsigned state);                  /* RichterWhipAnimations: the whip's animation ($FF none) */
uint8_t player_hurt_from_air_state(unsigned state);             /* RichterHurtFromAirStates: not 0 when hit in the air */
/* ---- attacks, items ---- */
uint8_t player_hit_invulnerable_frames(unsigned kind);          /* HitInvulnerableFrames: frames of invulnerability by hit kind (8) */
uint8_t player_attack_animation(unsigned kind);                 /* RichterAttackAnimations: the standing attack's animation by attack kind */
uint8_t player_air_attack_animation(unsigned kind);             /* RichterAirAttackAnimations */
uint8_t player_land_attack_animation(unsigned kind);            /* RichterLandAttackAnimations */
uint8_t player_climb_land_attack_animation(unsigned index);     /* RichterClimbLandAttackAnimations */
uint8_t player_crash_frame_at(unsigned index);                  /* RichterCrashFrames */
uint8_t player_item_cost(unsigned item);                        /* RichterItemCosts: hearts (a number) an item costs */
uint8_t player_item_crash_list(unsigned item);                  /* RichterItemCrashLists */
uint8_t player_item_crash_script(unsigned item);                /* RichterItemCrashScripts */
uint8_t player_item_third_cost(unsigned item);                  /* RichterItemThirdCosts */
uint8_t player_item_second_cost(unsigned item);                 /* RichterItemSecondCosts */
uint8_t player_item_use_cost(unsigned item);                    /* RichterItemUseCosts */
uint8_t player_item_use_list(unsigned item);                    /* RichterItemUseLists */
uint8_t player_item_use_script(unsigned item);                  /* RichterItemUseScripts */
uint8_t player_item_attack(unsigned item);                      /* RichterItemAttacks: attack kind of each item */
uint8_t player_air_step3_frame(unsigned index);                 /* RichterAirStep3Frames */
uint8_t player_air_step3_animation(unsigned item);              /* RichterAirStep3Animations */
/* ---- the climb ---- */
uint8_t player_climb_land_state(unsigned index);                /* RichterClimbLandStates */
uint8_t player_climb_land_frame(unsigned index);                /* RichterClimbLandFrames */
uint8_t player_climb_land_animation(unsigned index);            /* RichterClimbLandAnimations */
int8_t player_climb_land_step_right(unsigned index);            /* RichterClimbLandStepsRight: a move in pixels, by a byte */
int8_t player_climb_land_step_left(unsigned index);             /* RichterClimbLandStepsLeft */
int16_t player_climb_step_speed(unsigned index);                /* RichterClimbStepSpeeds: the 8.8 speed, by twice the climb way and that plus 1 */
uint8_t player_climb_pad_on(unsigned way);                      /* RichterClimbPadOn */
uint8_t player_climb_pad_on_across(unsigned way);               /* RichterClimbPadOnAcross */
uint8_t player_climb_pad_on_up_down(unsigned way);              /* RichterClimbPadOnUpDown */
uint8_t player_climb_pad_back(unsigned way);                    /* RichterClimbPadBack */
uint8_t player_climb_pad_back_across(unsigned way);             /* RichterClimbPadBackAcross */
uint8_t player_climb_pad_back_up_down(unsigned way);            /* RichterClimbPadBackUpDown */
uint8_t player_climb_back_animation(unsigned way);              /* RichterClimbBackAnimations */
uint8_t player_climb_back_frame(unsigned way);                  /* RichterClimbBackFrames */
uint8_t player_climb_back_facing(unsigned way);                 /* RichterClimbBackFacings */
uint8_t player_climb_back_state(unsigned way);                  /* RichterClimbBackStates */
uint8_t player_climb_animation(unsigned way);                   /* RichterClimbAnimations */
uint8_t player_climb_low_probe(unsigned way);                   /* RichterClimbLowOffsets: the number of the probe (player_probe_offset) of the low climb */
uint8_t player_climb_reach_facing(unsigned way);                /* RichterClimbReachFacings */
int8_t player_climb_pull_step(unsigned way);                    /* RichterClimbPullSteps: a move in pixels */
uint8_t player_climb_pull_pad(unsigned way);                    /* RichterClimbPullPads */
uint8_t player_crash_end_frame(unsigned index);                 /* RichterCrashEndFrames */
uint8_t player_crash_end_animation(unsigned index);             /* RichterCrashEndAnimations */
uint8_t player_climb_step_hurts_as_standing(unsigned step);     /* RichterClimbStepsHurtAsStanding: not 0 when the step is hurt as standing */
uint8_t player_hurt_resume_frame(unsigned index);               /* RichterHurtResumeFrames */
/* ---- invincibility ---- */
uint8_t player_invincible_script(unsigned mark);                /* RichterInvincibleScripts */
uint8_t player_invincible_mark(unsigned mark);                  /* RichterInvincibleMarks: the timer value that starts the script */
/* ---- terrain probes ---- */
PlayerProbeOffset player_probe_offset(unsigned probe);          /* RichterProbeOffsets: probes 0, 1 (the low climb's) and 2, 3 (the high's) */
int8_t player_column_offset_at(unsigned index);                 /* RichterColumnOffsets: a probe column's X offset, by twice the column plus facing */
int8_t player_wall_reach(unsigned side);                        /* RichterWallReach */
uint8_t player_wall_push_bit(unsigned side);                    /* RichterWallPushBits */
int16_t player_wall_lift(unsigned column);                      /* RichterWallLift and RichterWallLiftHigh as one lift by column */
/* ---- off a ledge ---- */
int8_t player_ledge_nudge(unsigned facing);                     /* LedgeNudge: an X nudge in pixels off a ledge by facing */
int8_t player_ledge_nudge_b(unsigned facing);                   /* LedgeNudgeB */
/* ---- speeds (8.8) by facing, side or entry ---- */
int16_t player_walk_speed(unsigned facing);                     /* WalkSpeeds */
int16_t player_backstep_speed(unsigned facing);                 /* BackstepSpeeds */
int16_t player_jump_speed_x(unsigned facing);                   /* JumpSpeeds */
int16_t player_knock_speed(unsigned facing);                    /* KnockSpeeds */
int16_t player_fall_drift_speed(unsigned facing);               /* RichterFallDriftSpeeds */
int16_t player_air_turn_speed(unsigned facing);                 /* RichterAirTurnSpeeds */
int16_t player_throw_speed_x(unsigned knock_right);             /* RichterThrowSpeedsX */
int16_t player_thrown_land_speed_x(unsigned knock_right);       /* RichterThrownLandSpeedsX */
int16_t player_knock_side_speed_x(unsigned side);            /* RichterKnockSpeedsX */
int16_t player_leap_speed(unsigned facing);                     /* RichterLeapSpeeds */
int16_t player_object_speed_y(unsigned entry);                  /* RichterObjectSpeedsY */
int16_t player_object_speed_x(unsigned entry);                  /* RichterObjectSpeedsX */
/* ---- animations ---- */
uint8_t player_animation_sound_list(unsigned frame);            /* AnimationSounds: the sound list started when the frame changes */
uint8_t player_animation_hitbox_index(unsigned frame);          /* AnimationHitboxIndex: a hitbox number by frame */
/* The hitbox of number `hitbox` of the animations' table (AnimationHitbox: four bytes each; the original took four times the number
   in a byte, so the number counts in its low six bits). */
PlayerHitbox player_animation_hitbox(unsigned hitbox);
/* ---- the objects' (slots 1 to 15) tables that Richter's own share ---- */
int8_t player_death_piece_x_offset(unsigned slot);              /* the death pieces' offsets across and down (richter_objects.c) */
int8_t player_death_piece_y_offset(unsigned slot);
int16_t player_death_piece_x_speed(unsigned slot);              /* the death pieces' speeds */
int16_t player_death_piece_y_speed(unsigned slot);              /* the whole (negative) speed by slot */
int8_t player_companion_place_y(unsigned index);                /* RichterCompanion places */
int8_t player_companion_place_x(unsigned index);
uint8_t player_charge_pad(unsigned facing);                     /* RichterChargePads: the pad a charge is made with, by facing */
uint8_t player_charge_colour(unsigned count);                   /* the charged whip's colour by its count less $0E, in a byte (RichterChargePads' bytes from 2 on) */
uint8_t player_flash_flags(unsigned count);                     /* RichterFlashFlags: by the count less $0E, in a byte */
uint8_t player_frame_hitbox(unsigned frame);                    /* RichterFrameHitboxes: an object's hitbox number by frame */
/* The hitbox of number `hitbox` of the objects' table (RichterObjectHitboxes), the number counting in its low six bits as above. */
PlayerHitbox player_object_hitbox_record(unsigned hitbox);

/* One step of an animation's list: how many frames to hold the frame. A hold of $FF stops the animation (its timer is left at
   $FF) and one of $FE starts the list over; the frame of those two is not used. */
#define PLAYER_ANIMATION_STOP 0xFF
#define PLAYER_ANIMATION_LOOP 0xFE
typedef struct PlayerAnimStep {
    uint8_t hold;
    uint8_t frame;
} PlayerAnimStep;

#define PLAYER_ANIMATION_STEPS 128u     /* a list's step is read at twice the step, in a byte */

/* An animation's list (AnimationLists, a word each): the 128 steps the walk can read from its start (the walk stops at a hold of
   $FF and starts over at $FE; a step carried over from a longer list reads on past that mark, as the original did). */
typedef struct PlayerAnimList {
    const PlayerAnimStep *steps;
    unsigned count;
} PlayerAnimList;

/* The list of animation `animation` (a byte: the animations the game starts have lists, no other does and one asked for ends
   the run with a message). */
PlayerAnimList player_animation_list(unsigned animation);

/* Step `at` of a list, the step taken in seven bits as the original's doubling in a byte did. */
PlayerAnimStep player_animation_step(PlayerAnimList list, unsigned at);

#endif
