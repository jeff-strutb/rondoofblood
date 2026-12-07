/*
 * stage5_b1.h: zStage 5's kinds of the first part of the record's stage05_objects_b (the routines of sector 093C): kinds $26, $28
 * and $2A, one function each, and what they call that another file of the stage owns (under "wanted").
 */
#ifndef RONDO_OBJECT_STAGE5_B1_H
#define RONDO_OBJECT_STAGE5_B1_H

#include <stdbool.h>

void stage5_kind_26(unsigned slot);     /* @routine 093C:02F ItemMarkThenByState093C */
void stage5_kind_28(unsigned slot);     /* @routine 093C:4DF TableThenFollow093C */
void stage5_kind_2a(unsigned slot);     /* @routine 093C:612 CountHitThenByState093C */

/* ---- wanted: owned by the stage's other files (stage05_objects_b's second part, enemies_stage05_temp and its neighbours) ---- */
/* Kind $26's own states (the table at $B853) and substates of state 3 (the table at $BA85). */
void stage5_start_group_then_throw(unsigned slot);              /* @routine 093C:12E StartGroupThenThrow (state 0) */
void stage5_count_both_pairs(unsigned slot);                    /* @routine 093C:1DD CountBothPairs (state 1) */
void stage5_animate_then_state_1(unsigned slot);                /* @routine 093C:23E AnimateThenState1 (state 2) */
void stage5_animate_then_number_group_and_leave(unsigned slot); /* @routine 093C:39A AnimateThenNumberGroupAndLeave (state 4) */
void stage5_choose_next_move_when_facing_away(unsigned slot);   /* @routine 093C:28D (substate 0) */
void stage5_animate_then_next_step(unsigned slot);              /* @routine 093C:338 AnimateThenNextStep (substate 2) */
void stage5_phase_timer_to_state_1(unsigned slot);              /* @routine 093C:374 PhaseTimerToState1 (substate 3) */
/* What kind $26 runs before its state: contact with the player, the hit entering state 4, the mark, the hit box's X offset. */
void stage5_enter_state_four_on_flag(unsigned slot);            /* @routine 093C:068 EnterStateFourOnFlag */
bool stage5_touches_player_mark(unsigned slot);                 /* @routine 093C:082 TouchesPlayerMark: true when the mark applies */
void stage5_set_hitbox_dx_from_frame(unsigned slot);            /* @routine 093C:10A SetHitboxDxFromFrame */
/* Kind $28's states (the table at $BCF7) and what follows them. */
void stage5_start_sideways_and_spawn_shot(unsigned slot);        /* @routine 093C:4FD StartSidewaysAndSpawn29B (state 0) */
void stage5_countdown_sound_then_next_state(unsigned slot);     /* @routine 093C:534 CountdownSoundThenNextState (state 1) */
void stage5_animate_hitbox_then_expire(unsigned slot);          /* @routine 093C:54C AnimateHitboxThenExpire (state 2) */
void stage5_follow_parent_y_and_leave(unsigned slot);           /* @routine 093C:48F FollowParentYAndLeave */
/* Kind $2A's states (the table at $BE2A) and the substates of state 4 (the table at $BF79). */
void stage5_start_charge_when_player_near(unsigned slot);       /* @routine 093C:6AB StartChargeWhenPlayerNear (state 1) */
void stage5_pick_state_by_player_distance_b(unsigned slot);     /* @routine 093C:731 PickStateByPlayerDistanceB (state 2) */
void stage5_turn_on_random_beat_walk_b(unsigned slot);          /* @routine 093D:13E TurnOnRandomBeatWalkB (state 3) */
void stage5_wait_then_state_2b(unsigned slot);                  /* @routine 093D:191 WaitThenState2B (state 5) */
void stage5_become_type_9c_at_list_end(unsigned slot);          /* @routine 093D:1AF BecomeType9CAtListEnd093D (state 6; B2's) */
void stage5_animate_move_then_set_up_at_random(unsigned slot);  /* @routine 093D:02B (substate 1) */
void stage5_chase_and_rise(unsigned slot);                      /* @routine 093D:055 ChaseAndRise093D (substate 2; B2's) */
void stage5_hover_near_top(unsigned slot);                      /* @routine 093D:102 HoverNearTop093D (substate 3; B2's) */
/* SpringAway093C's speed pick: the object's X and Y speeds from the stage's table by its row, one more walk counted, X reversed when
   the player is on its left (the stage's copy of PickSpeedAndTurnFromTable). */
void stage5_pick_speed_and_turn_c(unsigned slot);               /* @routine 093C:7AA PickSpeedAndTurnFromTableC */

#endif
