/*
 * maria_state.h: Maria's frame, her start, her death's wait, and her standing, walking, crouching and sliding states, with the
 * changes of state they and the other areas make (stand, crouch, fall, the ledge, the slide).
 *
 * Files: maria_frame.c (the start, the stand, the crouch, the fall, the spike check, the death's wait, the hit's reaction),
 * maria_state.c (the frame, the hit gate, the hold, the state's dispatch), maria_stand.c (state 0, the ground checks, the
 * ledge), maria_ground.c (state 1, state 2, the burst, the slide's start), maria_slide.c (states $0D, $0E and $0F). The twins
 * of Richter's routines are in player_state.c, player_start.c, player_stand.c and player_moves.c: hers have her own numbers.
 *
 * What these files call that other areas own is declared once, by the owner's header, which this one includes (maria_input.h and
 * maria_twins.h of E1, maria_e2.h of E2, maria_air.h of B, maria_hurt.h of C; Richter's player_state.h for
 * fade_and_stop_sound).
 */
#ifndef RONDO_MARIA_STATE_H
#define RONDO_MARIA_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "player/maria.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_hurt.h"
#include "player/maria_input.h"
#include "player/maria_twins.h"
#include "player/player_state.h"
#include "player/player_terrain.h"
#include "system/wait.h"

/* The table's entries maria_frame (A000), maria_start (A003) and maria_animation_sound (A012) are declared in maria.h; the
   entries that jump to other areas' routines (maria_set_animation, maria_animation_tick, maria_object_apply_velocity,
   maria_apply_move_and_push) are defined by those areas. */

/* ---- the frame (maria_state.c, maria_frame.c) ---- */
/* @routine 01DD:050 MariaFrame, 01DD:000 MariaVecFrame: one frame of Maria: declared in maria.h. */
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

#endif
