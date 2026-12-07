/*
 * player.h: Richter, as the stage and the object system call him (docs/rondo/native/STAGE1.md section 4).
 *
 * The original ran Richter as an overlay of his own at $A000, entered through a table of jumps: one frame of him, his
 * start, the move his camera makes, the objects he owns (slots 1 to 15), his death. Each entry is a function here. Slot 0 of
 * g.objects is Richter; slots 1 to 15 are his whip, his items and his effects (player_objects.c).
 */
#ifndef RONDO_PLAYER_H
#define RONDO_PLAYER_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"
#include "system/wait.h"

#define PLAYER_SLOT 0                   /* Richter's object */
#define PLAYER_FIRST_OWN_SLOT 1         /* the objects he owns: slots 1 to 15 */
#define PLAYER_OWN_SLOT_END 16

/* The player's own state (Richter's and Maria's, slot 0), which the stages' objects set where they take hold of him. */
typedef OBJECT_OWN_VIEW {
    uint8_t fall_drift_delay;           /* frames until a fall's small drift in X */
    union {
        uint8_t pad_force_frames;       /* frames the forced pad lasts */
        uint8_t tally_wait;             /* in the stage's tally: the wait */
    };
    union {
        uint8_t pad_forced;             /* the forced pad */
        uint8_t tally_step;             /* in the stage's tally: its step */
    };
    uint8_t state_before_hit;
    uint8_t step_before_hit;
    uint8_t hit_frames;
    uint8_t death_count;                /* in the death: its steps left (Maria's dissolve clock) */
    uint8_t death_progress;             /* in the death: the progress the stage's rows of points keep (Maria's dissolve phase) */
    bool knock_right;                   /* the hit throws him or her to the right */
    bool knock_forward;                 /* Maria's: the hit knocks her the way she faces (added to her hurt animations) */
} PlayerOwn;
OBJECT_OWN_FITS(PlayerOwn);

/* The player's own state. */
static inline PlayerOwn *player_own(void) { return OBJECT_OWN(PlayerOwn, &g.objects[PLAYER_SLOT]); }

/* Forces the player's pad to `pad` for `frames` frames, as the objects that take hold of him do. */
static inline void player_force_pad(uint8_t frames, uint8_t pad)
{
    player_own()->pad_force_frames = frames;
    player_own()->pad_forced = pad;
}

/* @routine 01BB:000 RichterFrame (the overlay's $A000, StagePlayerFrame 024D:0AB): one frame of Richter: the pad, the hit gate,
   the state's handler, the animation and the hitbox. His movement is made later in the frame, by the camera
   (player_move_x/y below). */
WaitRun player_frame(void);
/* @routine 01BF:3A7 RichterObjects ($A009, StagePlayerObjects 024D:0B1): one frame of the objects he owns, slots 1 to 15. */
WaitRun player_objects(void);

/* ---- what the stage's flow calls (the table of jumps at the overlay's start: docs/rondo/native/STAGE1.md) ---- */
/* @routine 01BB:08C RichterApplyMoveAndPush ($A027, 6B:$80A0 the play step's last call): re-reads his columns and lets a push on
   the floor lift him. */
WaitRun player_move(void);
/* @routine 01BB:003 RichterStart ($A003, RichterVecStart): starts him by g.stage_start (0 restart, 1 next stage, 3 from a main
   stage): new game's item and hearts, health, work bytes cleared, stand, animation sound. */
void player_start(void);
/* @routine 024D:0CB PlayerStageStart (ResetStageVariables, player_stage_start.c): while the game runs, clears the random
   bytes and the work bytes of the stage (the stage calls it after player_start). */
void player_stage_start(void);
/* @routine RichterLeapClearingOthers ($A00C): the death leap: slots 1 to 15 cleared, the sound and scripts started, the leap's
   speed by his facing, the leap animation. */
void player_leap_clearing_others(void);
/* @routine RichterDeathObjects ($A00F): one frame of his death objects (the pieces). */
void player_death_objects(void);
/* @routine RichterAnimationSound ($A012): starts the sound list of the animation's frame when the frame changed. */
void player_animation_sound(void);
/* @routine RichterClearOthersKeepWhip ($A015): slots 1 to 15 cleared but the whip. */
void player_clear_others_keep_whip(void);
/* @routine RichterSetAnimation ($A018): starts an animation from its first step. */
void player_animation_set(uint8_t animation);
/* @routine RichterAnimationTick ($A01B): counts the frame on show down, moving on to the next step. False when stopped. */
bool player_animation_tick(void);
/* @routine RichterObjectApplyVelocity ($A01E): moves Richter (slot 0, as the stage's flow calls it) by his velocity, Y then X.
   His own objects move through player_objects.c's version that takes a slot. */
void player_object_apply_velocity(void);

#endif
