/*
 * stage6_b.h: the second half of stage 6's object routines (the objects' overlay at sectors 0A99 to 0AA0): the kinds and the routines of
 * the record's stage06_more_c.c, enemies_stage0a_temp.c, leaf_c.c, enemies_common_temp.c, stage0608_entries_c.c, enemies_stage06_temp.c and
 * tile_piece_hit_c.c. Each kind is the handler the stage's table at $AB77 names for it; stage6.c is the dispatch. A routine of the other half
 * (stage6_calls_c.c) that these call is declared under "part A".
 */
#ifndef RONDO_OBJECT_STAGE6_B_H
#define RONDO_OBJECT_STAGE6_B_H

#include "object/object.h"

/* ---- the kinds ---- */
void stage6_kind_22(unsigned slot);     /* @routine 0A9C:1AA ShowFrameByArg0A9C */
void stage6_kind_24(unsigned slot);     /* @routine 0A9C:7F2 FaceBreakAndRun (the cave object, with its partner kind $25) */
void stage6_kind_25(unsigned slot);     /* @routine 0A9D:453 FollowPartner */
void stage6_kind_26(unsigned slot);     /* @routine 0A9D:5AA StartKind27InXRange0A9D */
void stage6_kind_2b(unsigned slot);     /* @routine 0A9A:7B7 RunByState0A9A (a part of the chain) */
void stage6_kind_31(unsigned slot);     /* @routine 0A9F:010 RunByState0A9F_010 */
void stage6_kind_32(unsigned slot);     /* @routine 0A9F:0F0 ByStateThenFollow0A9F */
void stage6_kind_34(unsigned slot);     /* @routine 0A9F:223 CarryChecksThenByState0A9F */
void stage6_kind_36(unsigned slot);     /* @routine 0A9F:54C ChecksThenByState0A9F */
void stage6_kind_39(unsigned slot);     /* @routine 0AA0:298 RunByState0AA0 */
void stage6_kind_3d(unsigned slot);     /* @routine 0A9B:379 RunByState0A9B_379 */
void stage6_kind_3e(unsigned slot);     /* @routine 0A9B:3D0 RunByState0A9B_3D0 */
void stage6_kind_3f(unsigned slot);     /* @routine 0A9C:32B SinkPairWhileStoodOn0A9C */
void stage6_kind_43(unsigned slot);     /* @routine 0A9C:475 ShakeThenDropOnPair0A9C */
void stage6_kind_44(unsigned slot);     /* @routine 0A9C:52F FallWhenSlotBeforeGone0A9C */
void stage6_kind_45(unsigned slot);     /* @routine 0A9B:419 RunByState0A9B_419 */
void stage6_kind_46(unsigned slot);     /* @routine 0A9B:4CF BuildListsUntilScrollY6_0A9B */
void stage6_kind_49(unsigned slot);     /* @routine 0A9B:71C StartWithTwoKindCB0A9B */
void stage6_kind_4d(unsigned slot);     /* @routine 0A9B:560 RunByState0A9B_560 */

/* ---- 0A99 and 0A9A: the chain of parts, the tile piece, the bounce ---- */
void stage6_drift_with_scroll_speed(unsigned slot);             /* @routine 0A9A:794 */
void stage6_count_down_then_state(unsigned slot);               /* @routine 0A9A:7F9 */

/* ---- 0A9B ---- */
void stage6_swing_direction_about_40(unsigned slot);            /* @routine 0A9B:006 */
void stage6_last_part_become_kind_2c(unsigned slot);            /* @routine 0A9B:2D8 */
unsigned stage6_count_kind_2c_from_30(void);                    /* @routine 0A9B:312 */
void stage6_check_partner_or_hit(unsigned slot);                /* @routine 0A9B:33F */
void stage6_load_record_and_event(unsigned slot);               /* @routine 0A9B:391 and 0A9F:331 */
void stage6_fall_and_move(unsigned slot);                       /* @routine 0A9B:413 */
void stage6_count_light_hits_then_state(unsigned slot);         /* @routine 0A9B:5AA */
void stage6_run_by_start_arg(unsigned slot);                    /* @routine 0A9B:5C3 */
void stage6_run_by_substate(unsigned slot);                     /* @routine 0A9B:5D5 */
bool stage6_light_hit_check_by_arg(unsigned slot);              /* @routine 0A9B:633 */
void stage6_play_until_hit_then_burst(unsigned slot);           /* @routine 0A9B:744 */
void stage6_start_kind_cb_from_38(unsigned slot);               /* @routine 0A9B:796 */

/* ---- 0A9C ---- */
void stage6_mark_and_sound_ab(unsigned slot);                   /* @routine 0A9C:46C: OBJ_WORK_F set and sound $AB (stage6_b_platform.c); SoundOnce0A9C of part A goes on into it */
void stage6_rise_to_y_in_a(unsigned slot, uint8_t target);      /* @routine 0A9C:55B */
void stage6_wait_for_slot_then_find(unsigned slot);             /* @routine 0A9C:118 */
void stage6_face_the_player_in_some_states(unsigned slot);      /* @routine 0A9C:7FE */

/* ---- 0A9D: the cave object's moves and the walkers' tests ---- */
void stage6_break_when_hit(unsigned slot);                      /* @routine 0A9D:01F */
void stage6_start_with_partner(unsigned slot);                  /* @routine 0A9D:070 */
void stage6_stop_when_landed(unsigned slot);                    /* @routine 0A9D:088 */
void stage6_slow_to_player(unsigned slot);                      /* @routine 0A9D:113 */
void stage6_choose_attack_by_distance(unsigned slot);           /* @routine 0A9D:133 */
void stage6_turn_when_wait_ends(unsigned slot);                 /* @routine 0A9D:28A */
void stage6_step_with_armor(unsigned slot);                     /* @routine 0A9D:31E */
void stage6_choose_next_move(unsigned slot);                    /* @routine 0A9D:1CF */
void stage6_step_and_shout(unsigned slot);                      /* @routine 0A9D:2A2 */
void stage6_shoot_arrow(unsigned slot, unsigned cue);           /* @routine 0A9D:410 */
void stage6_flash_and_count(unsigned slot);                     /* @routine 0A9D:3DA */
void stage6_bounce_with_height_4(unsigned slot);                /* @routine 0A9D:12B */
void stage6_walk_by_phase(unsigned slot, unsigned phase);       /* @routine 0A9D:0C0 */
void stage6_walk_and_attack_a(unsigned slot);                   /* @routine 0A9D:0A0 */
void stage6_walk_and_attack_b(unsigned slot);                   /* @routine 0A9D:163 */
void stage6_chase_player_a(unsigned slot);                      /* @routine 0A9D:184 */
void stage6_chase_player_b(unsigned slot);                      /* @routine 0A9D:1B1 */
void stage6_step_and_lunge(unsigned slot);                      /* @routine 0A9D:22A */
void stage6_step_and_pounce(unsigned slot);                     /* @routine 0A9D:366 */
void stage6_walk_then_turn(unsigned slot);                      /* @routine 0A9D:269 */
void stage6_flip_below_row_50_at_right(unsigned slot);          /* @routine 0A9D:737 */
bool stage6_player_x_in_range(unsigned slot);                   /* @routine 0A9D:5EF */
void stage6_face_player_then_choose(unsigned slot);             /* @routine 0A9D:7EC */

/* ---- 0A9E ---- */
void stage6_set_work_d4(unsigned slot);                         /* @routine 0A9E:078 */
void stage6_set_speed_by_facing_and_step(unsigned slot);        /* @routine 0A9E:07E */
void stage6_load_wait_and_clear_work(unsigned slot);            /* @routine 0A9E:125 */
void stage6_approach_until_near(unsigned slot);                 /* @routine 0A9E:13F */
void stage6_walk_by_way(unsigned slot);                      /* @routine 0A9E:159 */
void stage6_stop_at_ledge_or_wall(unsigned slot);               /* @routine 0A9E:1E9 */
void stage6_back_away_until_far(unsigned slot);                 /* @routine 0A9E:22C */
void stage6_attack_list_spawn_2d(unsigned slot);                /* @routine 0A9E:248 */
void stage6_kind_2c_run_by_substate(unsigned slot);                 /* @routine 0A9E:297 */
void stage6_jump_after_list(unsigned slot);                     /* @routine 0A9E:2AF */
void stage6_list_then_state_3(unsigned slot);                   /* @routine 0A9E:304 */
void stage6_hop_and_settle(unsigned slot);                      /* @routine 0A9E:4C3 */
void stage6_set_hitbox_by_frame(unsigned slot);                 /* @routine 0A9E:51B */
void stage6_start_knife_thrower(unsigned slot);                 /* @routine 0A9E:53F */
void stage6_throw_by_next_kind(unsigned slot);                  /* @routine 0A9E:591 ThrowByNextKindB */
void stage6_pick_timers_at_random(unsigned slot);               /* @routine 0A9E:5B6 PickTimersAtRandomB */
void stage6_pick_angle_at_random(unsigned slot);                /* @routine 0A9E:5D2 PickAngleAtRandomB */
void stage6_count_both_waits(unsigned slot);                    /* @routine 0A9E:5EE */
void stage6_count_down_then_advance(unsigned slot);             /* @routine 0A9E:5F5 */
void stage6_count_down_angle_then_advance(unsigned slot);       /* @routine 0A9E:61E */
void stage6_kind_30_run_by_substate(unsigned slot);                 /* @routine 0A9E:684 */
void stage6_repeat_or_stand(unsigned slot);                     /* @routine 0A9E:785 */

/* ---- 0A9F and 0AA0 ---- */
void stage6_kind_32_run_by_state(unsigned slot);                    /* @routine 0A9F:0F6 */
void stage6_count_then_arm(unsigned slot);                      /* @routine 0A9F:145 */
void stage6_hit_box_from_frame_92(unsigned slot);                /* @routine 0A9F:197 */
void stage6_light_hit_drop_then_state_4(unsigned slot);         /* @routine 0A9F:2D0 */
void stage6_kind_34_run_by_substate(unsigned slot);                 /* @routine 0A9F:49A */
void stage6_stagger_when_hit(unsigned slot);                    /* @routine 0A9F:5A7 */
void stage6_kind_36_hit_box_by_frame(unsigned slot);                /* @routine 0A9F:5F4 */
void stage6_advance_until_close(unsigned slot);                 /* @routine 0A9F:693 */
void stage6_count_to_state_6(unsigned slot);                    /* @routine 0A9F:6D9 */
void stage6_back_off_until_far(unsigned slot);                  /* @routine 0A9F:6EB */
void stage6_kind_36_run_by_substate(unsigned slot);                 /* @routine 0A9F:706 */
void stage6_next_pattern_step(unsigned slot);                   /* @routine 0A9F:726 */
void stage6_lunge_on_frames_b7(unsigned slot);                  /* @routine 0A9F:7BA */
void stage6_state_4_when_hit_twice(unsigned slot);              /* @routine 0AA0:4DC */
void stage6_state_on_at_column(unsigned slot);                  /* @routine 0AA0:4F3 */

/* ---- part A's routines (stage6_calls_c.c) that these call; part A defines them under these names ---- */
/* @routine 025A:10B StartDebrisBurst (the core's): the burst of debris at the object in `slot`. */
/* part A */
void stage6_load_and_arm_last_part(unsigned slot);              /* @routine 0A9A:7D1 */
void stage6_follow_prev_then_move(unsigned slot);               /* @routine 0A9B:04A */
void stage6_become_kind_2c_in_y(unsigned slot, unsigned part);  /* @routine 0A9B:327: starts a kind $2C in slot `part` at the object's place and removes the object */
void stage6_sound_when_slot_29_low(unsigned slot);              /* @routine 0A9B:397 */
void stage6_set_level_y_steps(unsigned slot);                   /* @routine 0A9B:3AC */
void stage6_load_frame_by_arg(unsigned slot);                   /* @routine 0A9B:3E8 */
void stage6_record_then_speed_by_arg(unsigned slot);            /* @routine 0A9B:3F5 */
void stage6_contact_while_player_moves_y(unsigned slot);        /* @routine 0A9B:433 */
void stage6_contact_then_count_down(unsigned slot);             /* @routine 0A9B:45B */
void stage6_play_list_by_pushed_side(unsigned slot);                 /* @routine 0A9B:46F */
void stage6_load_box_and_wait_by_arg(unsigned slot);            /* @routine 0A9B:578 */
void stage6_frame_and_wait_by_arg(unsigned slot);               /* @routine 0A9B:5EB */
void stage6_rise_then_become_kind(unsigned slot);               /* @routine 0A9B:603 */
void stage6_play_fixed_list(unsigned slot);                     /* @routine 0A9B:738 */
void stage6_sound_once(unsigned slot);                          /* @routine 0A9C:467: OBJ_WORK_F set and sound $AB, the first time only */
int stage6_random_minus_one_to_one(void);                       /* @routine 0A9C:45A: -1, 0 or 1 */
int stage6_random_minus_two_to_two(void);                       /* @routine 0A9C:522: -2 to 2 */
void stage6_choose_by_player_distance(unsigned slot);           /* @routine 0A9D:7FE */
FrameStep stage6_face_player_play_list(unsigned slot, unsigned list);   /* @routine 0A9E:16E: `list` is the number of the list (0 to 3) */
void stage6_land_then_substate_on(unsigned slot);               /* @routine 0A9E:2F9 */
void stage6_pick_move_at_random(unsigned slot);                 /* @routine 0A9E:69E */
void stage6_throw_picked_kind(unsigned slot);                /* @routine 0A9E:704 */
void stage6_play_list_by_work_ij(unsigned slot);                /* @routine 0A9E:749 */
void stage6_stand_in_state_1(unsigned slot);                    /* @routine 0A9E:796 */
void stage6_set_flight_and_spawn_kind_33(unsigned slot);        /* @routine 0A9F:028 */
void stage6_wait_then_arm_follow_y(unsigned slot);              /* @routine 0A9F:085 */
void stage6_follow_parent_y_or_clear(unsigned slot);            /* @routine 0A9F:0A0 */
void stage6_play_list_move_fall(unsigned slot);                 /* @routine 0A9F:0B4 */
void stage6_move_and_spawn_kind_33(unsigned slot);              /* @routine 0A9F:10E */
void stage6_play_boxed_list_then_clear(unsigned slot);          /* @routine 0A9F:15D */
void stage6_carry_held_slot(unsigned slot);                /* @routine 0A9F:24D */
void stage6_random_work_d_on_zero_g(unsigned slot);             /* @routine 0A9F:2C0 */
void stage6_spawn_drop_by_field_93(unsigned slot);              /* @routine 0A9F:2FF */
void stage6_land_then_state_on(unsigned slot);                  /* @routine 0A9F:337 */
void stage6_play_face_then_walk(unsigned slot);                 /* @routine 0A9F:342 */
void stage6_jump_at_random_then_land(unsigned slot);            /* @routine 0A9F:3C3 */
void stage6_walk_right_counted(unsigned slot);                  /* @routine 0A9F:436 */
void stage6_kind_34_play_list_then_rise(unsigned slot);             /* @routine 0A9F:4B2 */
void stage6_fly_list_then_spawn_kind_35(unsigned slot);         /* @routine 0A9F:4D7 */
void stage6_play_list_move_y_clear(unsigned slot);              /* @routine 0A9F:506 */
void stage6_face_player_every_16(unsigned slot);                /* @routine 0A9F:57F */
void stage6_state_8_when_hit(unsigned slot);                    /* @routine 0A9F:5D2 */
void stage6_start_parts_hold_doors(unsigned slot);              /* @routine 0A9F:621 */
void stage6_state_on_when_near_60(unsigned slot);               /* @routine 0A9F:647 */
void stage6_kind_36_play_list_then_rise(unsigned slot);             /* @routine 0A9F:652 */
void stage6_land_sound_arm(unsigned slot);                      /* @routine 0A9F:67E */
void stage6_bounce_by_list_step(unsigned slot);                 /* @routine 0A9F:6AC */
void stage6_throw_kind_38_at_frame_c3(unsigned slot);           /* @routine 0A9F:750 */
void stage6_next_round_to_state_4(unsigned slot);               /* @routine 0A9F:78D */
void stage6_sound_a5_then_substate_on(unsigned slot);           /* @routine 0A9F:7B1 */
void stage6_leap_by_facing_with_sound(unsigned slot);           /* @routine 0A9F:7FE */
void stage6_wait_fall_land(unsigned slot);                      /* @routine 0AA0:022 */
void stage6_play_list_then_next_round(unsigned slot);           /* @routine 0AA0:085 */
void stage6_quarter_work_e_then_state_5(unsigned slot);         /* @routine 0AA0:0BB */
void stage6_land_then_wipe(unsigned slot);                      /* @routine 0AA0:0ED */
void stage6_follow_two_back_or_hand_off(unsigned slot);         /* @routine 0AA0:2B4 */
void stage6_bounce_to_rest(unsigned slot);                      /* @routine 0AA0:357 */

/* A state, substate or kind past its table: prints the routine, the value and the table's entry count to stderr and exits. */
void stage6_past_the_table(const char *routine, unsigned value, unsigned limit);

#endif
