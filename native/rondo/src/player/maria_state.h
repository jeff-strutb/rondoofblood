/*
 * maria_state.h: Maria's frame, her start, her death's wait, and her standing, walking, crouching and sliding states, with the
 * changes of state they and the other areas make (stand, crouch, fall, the ledge, the slide).
 *
 * Files: maria_frame.c (the start, the stand, the crouch, the fall, the spike check, the death's wait, the hit's reaction),
 * maria_state.c (the frame, the hit gate, the hold, the state's dispatch), maria_stand.c (state 0, the ground checks, the
 * ledge), maria_ground.c (state 1, state 2, the burst, the slide's start), maria_slide.c (states $0D, $0E and $0F). The twins
 * of Richter's routines are in player_state.c, player_start.c, player_stand.c and player_moves.c: hers have her own numbers.
 *
 * What these files call that other areas own is declared by their headers where one is safe to include together with maria.h
 * (maria_input.h of E1, maria_air.h of B); the rest is declared here under "wanted", with the prototypes of the owners' headers
 * (maria_twins.h, maria_e2.h, maria_hurt.h), which declare some of maria.h's entries with other types and so are not included in
 * the same file as maria_internal.h until that is settled.
 */
#ifndef RONDO_MARIA_STATE_H
#define RONDO_MARIA_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "player/player_terrain.h"
#include "system/wait.h"

/* ---- the table of jumps at the overlay's start (maria.h declares maria_start and maria_animation_sound; maria_frame is here
   with the same type as maria.h's) ---- */

/*
 * The jumps of the table that go to the routines of other areas: each is one jump, so its entry is the target's function.
 * @routine 01DD:018 MariaVecSetAnimation: maria_animation_set (E1, maria_input.h)
 * @routine 01DD:01B MariaVecAnimationTick: maria_animation_tick (E1)
 * @routine 01DD:01E MariaVecObjectApplyVelocity: maria_object_apply_velocity (E2 and D1)
 * @routine 01DD:027 MariaVecApplyMoveAndPush: maria_apply_move_and_push (E1, maria_twins.h)
 */

/* ---- the frame (maria_state.c, maria_frame.c) ---- */
/* @routine 01DD:050 MariaFrame, 01DD:000 MariaVecFrame: one frame of Maria (maria.h). */
WaitRun maria_frame(void);
/* @routine 01DD:2C8 MariaStateDispatch: her state's handler. */
void maria_state_dispatch(void);
/* @routine 01DD:0BE MariaHitWhilePushed: a spike under her while she is pushed is a hit of kind 6. */
void maria_hit_while_pushed(void);
/* @routine 01DD:197 MariaDyingStep: the death's wait. */
void maria_dying_step(void);
/* @routine 01DD:1CF MariaDie: starts her death. */
void maria_die(void);
/* @routine 01DD:334 MariaHitReact: her reaction to a hit: the state and step kept, state 9, the hit's script. */
void maria_hit_react(void);

/* ---- the states of this area, which the dispatch calls ---- */
/* @routine 01DD:5E2 MariaStateStand: state 0, standing: the step's handler (still, attacking, item crash). */
void maria_state_stand(void);
/* @routine 01DD:7EB MariaStateWalk: state 1. */
void maria_state_walk(void);
/* @routine 01DE:09C MariaStateCrouch: state 2: the step's handler. */
void maria_state_crouch(void);
/* @routine 01DF:103 MariaStateSlideHeld: state $0D, sliding with the direction held. */
void maria_state_slide_held(void);
/* @routine 01DF:222 MariaStateSlideAir: state $0E, a slide gone off the floor. */
void maria_state_slide_air(void);
/* @routine 01DF:1B5 MariaStateSlide: state $0F, the slide let go, and the crawl. */
void maria_state_slide(void);

/* ---- what the other areas of Maria call ---- */
/* @routine 01DE:040 MariaStand: state 0, step 0, animation 1, no speed. */
void maria_stand(void);
/* @routine 01DE:055 MariaCrouch: state 2, step 3, animation $0E, no speed. */
void maria_crouch(void);
/* @routine 01DE:067 MariaStopMoving: no speed along Y and X. */
void maria_stop_moving(void);
/* @routine 01DE:06D MariaStopX: no speed along X. */
void maria_stop_x(void);
/* @routine 01DE:074 MariaToFall: state 4, animation $0D, Y speed $0200, no X speed. */
void maria_to_fall(void);
/* @routine 01E0:0B2 MariaClearSlot5AsKind9: slot 5 emptied as kind 9 (item 4's end). */
void maria_clear_slot5_as_kind9(void);
/* @routine 01DD:1E1 MariaDeathSound: fades the music out, plays the death's sound. */
void maria_death_sound(void);
/* @routine 01DE:7DF MariaReplaceSlotsOneTwoKind5: slots 1 and 2 emptied as kind 5, each unless it holds kind 1 or 2. */
void maria_replace_slots_one_two_kind5(void);
/* @routine 01DE:7E3 MariaCheckBit3Under: the burst when a column under her reads bit 3. */
void maria_check_bit3_under(void);
/* @routine 01DE:7F1 MariaBit3Burst: sound $23, slots 2 and 1 of kind 1 ended, six $9A objects below her. */
void maria_bit3_burst(void);
/* @routine 01DD:746 MariaClimbStart: takes hold of the ledge the ledge check found (states 5 to 8, step 2). */
void maria_climb_start(const Ledge *ledge);
/* @routine 01DD:5ED MariaGroundChecks: the checks a step on the ground makes first. True when one fired and ended the step. */
bool maria_ground_checks(void);
/* @routine 01DF:097 MariaSlideStart: starts her slide from the crouch. */
void maria_slide_start(void);
/* @routine 01DF:04B MariaSlideCheck: whether she slides from the crouch (her facing set by the pad when she may). */
bool maria_slide_check(void);

/* ---- wanted from the other areas (each owner declares it too; the prototypes agree) ---- */
/* E1 (maria_twins.h) */
void maria_clear_work(void);                    /* @routine 01DD:16B MariaClearWork */
void maria_clear_keep_place(void);              /* @routine 01DD:17A MariaClearKeepPlace */
void maria_invincible_tick(void);               /* @routine 01E0:266 MariaInvincibleTick */
/* E2 (maria_e2.h: the twins of player_terrain.h's questions; Ledge and TerrainPoint are player_terrain.h's) */
bool maria_has_no_footing(void);                /* @routine 01E0:390 MariaHasNoFooting: after maria_read_columns; true means she falls */
bool maria_floor_check(uint8_t *column);        /* @routine 01E0:5DE MariaFloorCheck: a floor under her; *column (may be NULL) where */
bool maria_solid_under_column(unsigned column); /* @routine 01DE:1C9 MariaSolidUnderColumn */
bool maria_land_on_floor(void);                 /* @routine 01E0:59E MariaLandOnFloor */
bool maria_jump_pressed(void);                  /* @routine 01E0:389 MariaJumpPressed */
bool maria_up_held(void);                       /* @routine 01E0:373 MariaUpHeld */
Ledge maria_ledge_check(void);                  /* @routine 01E0:565 MariaLedgeCheck */
TerrainPoint maria_read_below(uint8_t x, uint8_t dy);   /* @routine 01E0:20E MariaReadBelow */
TerrainPoint maria_read_above(uint8_t x, uint8_t dy);   /* @routine 01E0:1F9 MariaReadAbove */
uint8_t maria_column_offset(unsigned column);   /* @routine 01E0:220 MariaColumnOffset */
bool maria_up_or_marked_above(void);            /* @routine 01E0:36F MariaUpOrMarkedAbove */
bool maria_feet_marked(void);                   /* @routine 01E0:34B MariaFeetMarked: g.feet_on_mark set; returns it */
void maria_replace_slots_one_two(void);         /* @routine 01DE:7BA MariaReplaceSlotsOneTwo: slots 1 and 2 emptied as kind 4 */
void maria_replace_slots_one_two_as(uint8_t kind);   /* the same with another kind (MariaReplaceSlotsOneTwoKind5 calls it with 5) */
/* C (maria_hurt.h) */
void maria_state_hurt(void);                    /* @routine 01DF:288 MariaStateHurt */
/* wanted (core, system): FadeAndStopSound: the music fades out unless the stage's track goes on, and the sound stops. The same
   declaration as player_state.h's; one definition. */
void fade_and_stop_sound(void);

#endif
