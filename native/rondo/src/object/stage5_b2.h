/*
 * stage5_b2.h: zStage 5's kinds $2B, $2C and $2E (the objects' overlay at sector 0939, its table at $AB3A) and the routines of
 * the record's stage05_objects_b.c tagged 093D and 093E (runs C016 to C8C8), which the stage's other kinds also call. The
 * integrator adds the kinds to object/stage5.h and the dispatch in object/stage5.c.
 */
#ifndef RONDO_OBJECT_STAGE5_B2_H
#define RONDO_OBJECT_STAGE5_B2_H

#include "object/object.h"

void stage5_kind_2b(unsigned slot);     /* @routine 093D:1BF CountThenByState093D1BF (the piece that orbits) */
void stage5_kind_2c(unsigned slot);     /* @routine 093D:251 ChecksThenByState093D251 (the walker that slashes and hops) */
void stage5_kind_2e(unsigned slot);     /* @routine 093D:7C7 ChecksThenByState093D7C7 (the one that grabs) */

/* Routines of this file that kinds of piece B1 (the 093C routines) name in their tables. */
void stage5_halve_velocity(unsigned slot);              /* @routine 093D:016 HalveVelocity093D */
void stage5_chase_and_rise(unsigned slot);              /* @routine 093D:055 ChaseAndRise093D */
void stage5_hover_near_top(unsigned slot);              /* @routine 093D:102 HoverNearTop093D */
void stage5_become_type_9c_at_list_end(unsigned slot);  /* @routine 093D:1AF BecomeType9CAtListEnd093D */

/* ---- wanted: routines of the stage's other record files (enemies_stage05_temp.c, state_countdown.c, stage05_objects_c.c) that
   these kinds call; no stand-in exists yet (listed in the hand-over note) ---- */
/* @routine 093C:6E9 StepFramesFacingPlayerC: turns to face the player and steps the list `entry` of the word table at $BEFE. */
FrameStep stage5_step_frames_facing_player(unsigned slot, unsigned entry);
/* @routine 093D:33A WalkWhileFrameChangesB: steps the list `entry` of the word table at $C356; on a new frame takes the X speed
   high byte the table at $C35A gives by work_e and moves along X. */
void stage5_walk_while_frame_changes(unsigned slot, unsigned entry);
/* @routine 093D:0F5 SoundEveryFourthFrame: sound $22 when work_h's low two bits are zero. */
void stage5_sound_every_fourth_frame(unsigned slot);
/* @routine 093D:51F SpawnShotFromFrame: from frame $2B a kind $35 shot in a free slot from $30, facing as this one, its life_timer the frame. */
void stage5_spawn_shot_from_frame(unsigned slot);
/* @routine 093D:282 FaceThePlayerInSomeStates: faces the player in the states the table at $C293 marks. */
void stage5_face_the_player_in_some_states(unsigned slot);
/* @routine 093D:2B7 EnterState7OnFlagOrYSignChange */
void stage5_enter_state7_on_flag_or_y_sign_change(unsigned slot);
/* @routine 093D:2D7 SetHitboxFromFrameRowsIndirect */
void stage5_set_hitbox_from_frame_rows_indirect(unsigned slot);
/* kind $2C's handlers of states and substates that live in other record files */
void stage5_start_and_make_neighbour(unsigned slot);    /* @routine 093D:2FD StartAndMakeNeighbour (state 0) */
void stage5_launch_hop_by_work_e(unsigned slot);        /* @routine 093D:43A LaunchHopByF3510 (state 4, substate 0) */
void stage5_countdown_next_step_b(unsigned slot);       /* @routine 093D:45E CountdownNextStepB (state 4, substate 1) */
void stage5_next_phase_at_random(unsigned slot);        /* @routine 093D:4AB NextPhaseAtRandom (state 5, substate 0) */
void stage5_leap_away_from_player_table(unsigned slot); /* @routine 093D:53D LeapAwayFromPlayerTable (state 5, substate 2) */
void stage5_animate_then_next_step_b(unsigned slot);    /* @routine 093D:579 AnimateThenNextStepB (state 5, substate 3) */
void stage5_countdown_stop_then_state3(unsigned slot);  /* @routine 093D:5C3 CountdownStopThenState3 (state 5, substate 5) */
void stage5_burst_into_eight_pieces(unsigned slot);     /* @routine 093D:619 BurstIntoEightPieces (state 7) */
/* kind $2E's handlers of states 0 to 9 (stage05_objects_c.c; the table has them in state order) */
void stage5_load_pale_enemy(unsigned slot);             /* @routine 093E:0EB LoadPaleEnemy093E */
void stage5_wake_when_near(unsigned slot);              /* @routine 093E:0F4 WakeWhenNear093E */
void stage5_step_then_next(unsigned slot);              /* @routine 093E:114 StepThenNext093E */
void stage5_choose_by_distance(unsigned slot);          /* @routine 093E:139 ChooseByDistance093E */
void stage5_pick_wait_then_move(unsigned slot);         /* @routine 093E:179 PickWaitThenMove093E */
void stage5_aim_near_player(unsigned slot);             /* @routine 093E:1D9 AimNearPlayer093E */
void stage5_drift_to_player(unsigned slot);             /* @routine 093E:25A DriftToPlayer093E */
void stage5_state7_by_substate(unsigned slot);            /* @routine 093E:2DF BySubstate093ECADF */
void stage5_state8_by_substate(unsigned slot);            /* @routine 093E:56B BySubstate093ECD6B */
void stage5_die_with_sparks(unsigned slot);             /* @routine 093E:613 DieWithSparks093E */

#endif
