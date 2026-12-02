/*
 * stage5_b_wanted.c: stand-ins for the routines of zStage 5's piece B kinds ($26, $28, $2A, $2B, $2C, $2E) that other record
 * files of the stage own and that are not converted yet (PLAN, "Cross-area calls"). Each is weak, so the owner's definition
 * replaces it when linked, and each prints its name once to stderr and does nothing; the owner deletes its stand-in here
 * when its definition lands. The declarations are in object/stage5_b1.h and object/stage5_b2.h under "wanted".
 */
#include <stdio.h>

#include "object/stage5_b1.h"
#include "object/stage5_b2.h"

#define WEAK __attribute__((weak))

static void said(const char *name)
{
    fprintf(stderr, "rondo: %s is not converted yet (stage 5's piece B calls it): a stand-in answers\n", name);
}

WEAK void stage5_aim_near_player(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_aim_near_player");
    (void)slot;
}

WEAK void stage5_animate_hitbox_then_expire(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_hitbox_then_expire");
    (void)slot;
}

WEAK void stage5_animate_move_then_set_up_at_random(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_move_then_set_up_at_random");
    (void)slot;
}

WEAK void stage5_animate_then_next_step(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_then_next_step");
    (void)slot;
}

WEAK void stage5_animate_then_next_step_b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_then_next_step_b");
    (void)slot;
}

WEAK void stage5_animate_then_number_group_and_leave(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_then_number_group_and_leave");
    (void)slot;
}

WEAK void stage5_animate_then_state_1(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_animate_then_state_1");
    (void)slot;
}

WEAK void stage5_burst_into_eight_pieces(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_burst_into_eight_pieces");
    (void)slot;
}

WEAK void stage5_choose_by_distance(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_choose_by_distance");
    (void)slot;
}

WEAK void stage5_choose_next_move_when_facing_away(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_choose_next_move_when_facing_away");
    (void)slot;
}

WEAK void stage5_count_both_pairs(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_count_both_pairs");
    (void)slot;
}

WEAK void stage5_countdown_next_step_b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_countdown_next_step_b");
    (void)slot;
}

WEAK void stage5_countdown_sound_then_next_state(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_countdown_sound_then_next_state");
    (void)slot;
}

WEAK void stage5_countdown_stop_then_state3(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_countdown_stop_then_state3");
    (void)slot;
}

WEAK void stage5_die_with_sparks(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_die_with_sparks");
    (void)slot;
}

WEAK void stage5_drift_to_player(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_drift_to_player");
    (void)slot;
}

WEAK void stage5_enter_state7_on_flag_or_y_sign_change(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_enter_state7_on_flag_or_y_sign_change");
    (void)slot;
}

WEAK void stage5_enter_state_four_on_flag(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_enter_state_four_on_flag");
    (void)slot;
}

WEAK void stage5_face_the_player_in_some_states(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_face_the_player_in_some_states");
    (void)slot;
}

WEAK void stage5_follow_parent_y_and_leave(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_follow_parent_y_and_leave");
    (void)slot;
}

WEAK void stage5_launch_hop_by_work_e(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_launch_hop_by_work_e");
    (void)slot;
}

WEAK void stage5_leap_away_from_player_table(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_leap_away_from_player_table");
    (void)slot;
}

WEAK void stage5_load_pale_enemy(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_load_pale_enemy");
    (void)slot;
}

WEAK void stage5_next_phase_at_random(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_next_phase_at_random");
    (void)slot;
}

WEAK void stage5_phase_timer_to_state_1(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_phase_timer_to_state_1");
    (void)slot;
}

WEAK void stage5_pick_speed_and_turn_c(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_pick_speed_and_turn_c");
    (void)slot;
}

WEAK void stage5_pick_state_by_player_distance_b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_pick_state_by_player_distance_b");
    (void)slot;
}

WEAK void stage5_pick_wait_then_move(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_pick_wait_then_move");
    (void)slot;
}

WEAK void stage5_set_hitbox_dx_from_frame(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_set_hitbox_dx_from_frame");
    (void)slot;
}

WEAK void stage5_set_hitbox_from_frame_rows_indirect(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_set_hitbox_from_frame_rows_indirect");
    (void)slot;
}

WEAK void stage5_sound_every_fourth_frame(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_sound_every_fourth_frame");
    (void)slot;
}

WEAK void stage5_spawn_shot_from_frame(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_spawn_shot_from_frame");
    (void)slot;
}

WEAK void stage5_start_and_make_neighbour(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_start_and_make_neighbour");
    (void)slot;
}

WEAK void stage5_start_charge_when_player_near(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_start_charge_when_player_near");
    (void)slot;
}

WEAK void stage5_start_group_then_throw(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_start_group_then_throw");
    (void)slot;
}

WEAK void stage5_start_sideways_and_spawn_29b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_start_sideways_and_spawn_29b");
    (void)slot;
}

WEAK void stage5_state7_by_substate(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_state7_by_substate");
    (void)slot;
}

WEAK void stage5_state8_by_substate(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_state8_by_substate");
    (void)slot;
}

WEAK FrameStep stage5_step_frames_facing_player(unsigned slot, unsigned entry)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_step_frames_facing_player");
    (void)slot;
    (void)entry;
    return 0;
}

WEAK void stage5_step_then_next(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_step_then_next");
    (void)slot;
}

WEAK bool stage5_touches_player_mark(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_touches_player_mark");
    (void)slot;
    return 0;
}

WEAK void stage5_turn_on_random_beat_walk_b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_turn_on_random_beat_walk_b");
    (void)slot;
}

WEAK void stage5_wait_then_state_2b(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_wait_then_state_2b");
    (void)slot;
}

WEAK void stage5_wake_when_near(unsigned slot)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_wake_when_near");
    (void)slot;
}

WEAK void stage5_walk_while_frame_changes(unsigned slot, unsigned entry)
{
    static unsigned seen;

    if (!seen++)
        said("stage5_walk_while_frame_changes");
    (void)slot;
    (void)entry;
}
