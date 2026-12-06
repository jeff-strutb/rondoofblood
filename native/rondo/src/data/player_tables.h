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

/* The tables of Richter (slot 0). An element is a byte or a 16-bit word, as noted; an index counts elements. A table has as
   many elements as the game can ask for (player_data.h says why for each); an index past them ends the run with a message. */
typedef enum PlayerTable {
    /* bytes */
    PT_FOOT_Y_BY_STATE,                 /* PlayerFootYByState: how far above his position the spike probe reads */
    PT_HIT_INVULNERABLE_FRAMES,         /* HitInvulnerableFrames: frames of invulnerability by hit kind (8) */
    PT_ATTACK_ANIMATIONS,               /* RichterAttackAnimations: the standing attack's animation by attack kind */
    PT_LEDGE_NUDGE,                     /* LedgeNudge: an X nudge off a ledge by facing */
    PT_LEDGE_NUDGE_B,                   /* LedgeNudgeB */
    PT_AIR_STEP3_FRAMES,                /* RichterAirStep3Frames */
    PT_AIR_STEP3_ANIMATIONS,            /* RichterAirStep3Animations: by item in hand (9) */
    PT_AIR_ATTACK_ANIMATIONS,           /* RichterAirAttackAnimations: by attack kind */
    PT_LAND_ATTACK_ANIMATIONS,          /* RichterLandAttackAnimations (4) */
    PT_CLIMB_LAND_ATTACK_ANIMATIONS,    /* RichterClimbLandAttackAnimations */
    PT_CLIMB_LAND_STATES,               /* RichterClimbLandStates (4) */
    PT_CLIMB_LAND_FRAMES,               /* RichterClimbLandFrames (4) */
    PT_CLIMB_LAND_ANIMATIONS,           /* RichterClimbLandAnimations (4) */
    PT_CLIMB_LAND_STEPS_RIGHT,          /* RichterClimbLandStepsRight (8) */
    PT_CLIMB_LAND_STEPS_LEFT,           /* RichterClimbLandStepsLeft (8) */
    PT_CRASH_FRAMES,                    /* RichterCrashFrames */
    PT_CLIMB_STEP_SPEEDS,               /* RichterClimbStepSpeeds (8) */
    PT_CLIMB_PAD_ON,                    /* RichterClimbPadOn (4) */
    PT_CLIMB_PAD_ON_ACROSS,             /* RichterClimbPadOnAcross (4) */
    PT_CLIMB_PAD_ON_UP_DOWN,            /* RichterClimbPadOnUpDown (4) */
    PT_CLIMB_PAD_BACK,                  /* RichterClimbPadBack (4) */
    PT_CLIMB_PAD_BACK_ACROSS,           /* RichterClimbPadBackAcross (4) */
    PT_CLIMB_PAD_BACK_UP_DOWN,          /* RichterClimbPadBackUpDown (4) */
    PT_CLIMB_BACK_ANIMATIONS,           /* RichterClimbBackAnimations (4) */
    PT_CLIMB_BACK_FRAMES,               /* RichterClimbBackFrames (4) */
    PT_CLIMB_BACK_FACINGS,              /* RichterClimbBackFacings (4) */
    PT_CLIMB_BACK_STATES,               /* RichterClimbBackStates (4) */
    PT_CLIMB_ANIMATIONS,                /* RichterClimbAnimations (4) */
    PT_CLIMB_LOW_OFFSETS,               /* RichterClimbLowOffsets */
    PT_CLIMB_REACH_FACINGS,             /* RichterClimbReachFacings (2) */
    PT_CLIMB_PULL_STEPS,                /* RichterClimbPullSteps (2) */
    PT_CLIMB_PULL_PADS,                 /* RichterClimbPullPads (2) */
    PT_CRASH_END_FRAMES,                /* RichterCrashEndFrames (2) */
    PT_CRASH_END_ANIMATIONS,            /* RichterCrashEndAnimations (2) */
    PT_CLIMB_STEPS_HURT_AS_STANDING,    /* RichterClimbStepsHurtAsStanding (6) */
    PT_HURT_FROM_AIR_STATES,            /* RichterHurtFromAirStates (13) */
    PT_HURT_RESUME_FRAMES,              /* RichterHurtResumeFrames (4) */
    PT_TURN_STATES,                     /* RichterTurnStates: whether a state lets him turn at the screen's middle (13) */
    PT_INVINCIBLE_SCRIPTS,              /* RichterInvincibleScripts (6) */
    PT_INVINCIBLE_MARKS,                /* RichterInvincibleMarks (6) */
    PT_PROBE_OFFSETS,                   /* RichterProbeOffsets: (X, Y) pairs */
    PT_ITEM_COSTS,                      /* RichterItemCosts: hearts (a number) an item costs (9) */
    PT_ITEM_CRASH_LISTS,                /* RichterItemCrashLists (9) */
    PT_ITEM_CRASH_SCRIPTS,              /* RichterItemCrashScripts (9) */
    PT_ITEM_THIRD_COSTS,                /* RichterItemThirdCosts (9) */
    PT_ITEM_SECOND_COSTS,               /* RichterItemSecondCosts (9) */
    PT_ITEM_USE_COSTS,                  /* RichterItemUseCosts (9) */
    PT_ITEM_USE_LISTS,                  /* RichterItemUseLists (9) */
    PT_ITEM_USE_SCRIPTS,                /* RichterItemUseScripts (9) */
    PT_ITEM_ATTACKS,                    /* RichterItemAttacks: attack kind of each item (9) */
    PT_COLUMN_OFFSETS,                  /* RichterColumnOffsets: probe column X offset (5 columns x 2 facings) */
    PT_WALL_REACH,                      /* RichterWallReach (2) */
    PT_WALL_PUSH_BITS,                  /* RichterWallPushBits (2) */
    PT_ANIMATION_SOUNDS,                /* AnimationSounds: the sound list started when the frame changes, by animation */
    PT_ANIMATION_HITBOX_INDEX,          /* AnimationHitboxIndex: by frame */
    PT_ANIMATION_HITBOX,                /* AnimationHitbox: four bytes (X, Y, half width, half height) each */
    PT_DEATH_PIECE_X_OFFSET,             /* death piece tables (src/rondo/object/richter_objects.c) */
    PT_DEATH_PIECE_Y_OFFSET,
    PT_COMPANION_PLACE_Y,               /* RichterCompanion places */
    PT_COMPANION_PLACE_X,
    PT_WHIP_ANIMATIONS,                 /* RichterWhipAnimations: by player state ($FF none) */
    PT_CHARGE_PADS,                     /* RichterChargePads */
    PT_FLASH_FLAGS,                     /* RichterFlashFlags */
    PT_FRAME_HITBOXES,                  /* RichterFrameHitboxes: by object frame */
    PT_OBJECT_HITBOXES,                 /* RichterObjectHitboxes: four bytes each */
    PT_BYTE_TABLES,
    /* words */
    PT_WALK_SPEEDS = 0x100,             /* WalkSpeeds: X speed by facing */
    PT_BACKSTEP_SPEEDS,                 /* BackstepSpeeds */
    PT_JUMP_SPEEDS,                     /* JumpSpeeds */
    PT_KNOCK_SPEEDS,                    /* KnockSpeeds */
    PT_FALL_DRIFT_SPEEDS,               /* RichterFallDriftSpeeds */
    PT_AIR_TURN_SPEEDS,                 /* RichterAirTurnSpeeds */
    PT_THROW_SPEEDS_X,                  /* RichterThrowSpeedsX */
    PT_THROWN_LAND_SPEEDS_X,            /* RichterThrownLandSpeedsX */
    PT_KNOCK_SPEEDS_X,                  /* RichterKnockSpeedsX */
    PT_LEAP_SPEEDS,                     /* RichterLeapSpeeds */
    PT_OBJECT_SPEEDS_Y,                 /* RichterObjectSpeedsY */
    PT_OBJECT_SPEEDS_X,                 /* RichterObjectSpeedsX */
    PT_DEATH_PIECE_X_SPEED,             /* death piece X speeds */
    PT_DEATH_PIECE_Y_SPEED,             /* death piece Y speeds: the whole negative speed by slot */
    PT_WALL_LIFTS,                      /* RichterWallLift and RichterWallLiftHigh as one 16-bit lift by column (6) */
    PT_WORD_TABLES
} PlayerTable;

/* Element `index` of a table of bytes or of words (the enum says which). */
uint8_t player_table8(PlayerTable table, unsigned index);
uint16_t player_table16(PlayerTable table, unsigned index);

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
