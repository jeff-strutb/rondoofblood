/*
 * stage6_b_state.c: the kinds of stage 6's overlay that lie in sectors 0A9F and 0AA0 and run through a table of states (the record's
 * stage06_more_c.c and leaf_c.c, 0A9F:010 to 0AA0:4F3): kinds $31 and $32 (a flying piece and what it follows), $34 (the one that
 * carries and drops), $36 (the walker that closes in, backs off, lunges and leaps) and $39, with the routines they share. Most of their
 * states are part A's.
 *
 * The kinds' own bytes are named below.
 */
#include "audio/audio.h"
#include "data/stage6_b_tables.h"
#include "object/object.h"
#include "object/stage6.h"
#include "object/stage6_b.h"

/* Kind $32, the follower: frames before it arms, then $40 (stage6.h's Stage6Thrown: its wait). */
#define FOLLOW_WAIT(o) (OBJECT_OWN(Stage6Thrown, o)->wait)
/* Kind $34, the one that carries (stage6.h's Stage6LeapingWalker): frames it has run, counted up (it picks anew when the low seven
   bits are 0), and the wait the light hit gives its state 4 (the same place as its steps). */
#define CARRIER_FRAMES(o) (OBJECT_OWN(Stage6LeapingWalker, o)->beat)
#define CARRIER_WAIT(o) (OBJECT_OWN(Stage6LeapingWalker, o)->steps)
/* Kind $36 as the walker that closes in, backs off, lunges and leaps: its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t count;                      /* the frames it keeps on before it stops, counted down */
    uint8_t way;                        /* the way it moves along its list (a facing) */
    uint8_t unused2[OWN_3670 - OWN_35C0];
    uint8_t frames;                     /* frames it has run, counted up (it turns to the player when the low four bits are 0) */
    uint8_t unused3;
    uint8_t step;                       /* the step of its eight-step pattern, counted up */
} ClosingWalker;
OBJECT_OWN_FITS(ClosingWalker);
#define WALKER_FRAMES(o) (OBJECT_OWN(ClosingWalker, o)->frames)
#define WALKER_COUNT(o) (OBJECT_OWN(ClosingWalker, o)->count)
#define WALKER_WAY(o) (OBJECT_OWN(ClosingWalker, o)->way)
#define WALKER_STEP(o) (OBJECT_OWN(ClosingWalker, o)->step)

#define SOUND_ARM 0x26u
#define ARMED_WAIT 0x40u
#define HITBOX_ON 2u
#define DAMAGING_HIT 5u                 /* a hit taken of this or more is damaging; a lighter one is 1 to 4 */
#define STATE_DROPPED 4u                /* the state a light hit sends the carrier to */
#define STATE_STAGGER 7u
#define STATE_CLOSE 5u                  /* kind $36 is close to the player */
#define STATE_BACK_OFF_ENDS 4u
#define STATE_COUNTED 6u
#define CLOSE_DISTANCE 0x30u            /* within this many pixels of the player along X the walker is close */
#define FAR_DISTANCE 0x50u              /* at this many or more it has backed off far enough */
#define FRAME_LUNGE_FIRST 0xB7u         /* the frames $B7 to $BA lunge */
#define FRAME_LUNGE_END 0xBBu
#define BOUNCE_HEIGHT 0x0Fu             /* the probe height of the walker's moves */
#define FRAME_BOX_END 0xCDu             /* from this frame on kind $36's hit box is empty */

/*
 * @routine 0A9F:010 RunByState0A9F_010
 * WHAT IT DOES: Kind $31: runs the handler of its state (all part A's): 0 sets its flight and starts a kind $33, 1 waits and follows in Y,
 * 2 plays its list, moves and falls.
 * WAITS: no.
 */
void stage6_kind_31(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage6_set_flight_and_spawn_kind_33(slot); break;
    case 1: stage6_wait_then_arm_follow_y(slot); break;
    case 2: stage6_play_list_move_fall(slot); break;
    default: break;                             /* the table has three handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9F:0F0 ByStateThenFollow0A9F
 * WHAT IT DOES: Kind $32: runs the handler of its state, then takes the Y of the slot its byte F names, removed once that slot is in state 4.
 * WAITS: no.
 */
void stage6_kind_32(unsigned slot)
{
    stage6_run_by_state_0f6(slot);
    stage6_follow_parent_y_or_clear(slot);
}

/*
 * @routine 0A9F:0F6 RunByState0A9F_0F6
 * WHAT IT DOES: Runs the handler of kind $32's state: 0 moves and starts a kind $33 (part A's), 1 counts and arms, 2 plays its boxed list and
 * clears (part A's).
 * WAITS: no.
 */
void stage6_run_by_state_0f6(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage6_move_and_spawn_kind_33(slot); break;
    case 1: stage6_count_then_arm(slot); break;
    case 2: stage6_play_boxed_list_then_clear(slot); break;
    default: break;                             /* the table has three handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9F:145 CountThenArm0A9F
 * WHAT IT DOES: Counts the wait down; at 0 plays sound $26, sets the wait to $40 and the hit box on and steps the state on.
 * WAITS: no.
 */
void stage6_count_then_arm(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--FOLLOW_WAIT(o) != 0)
        return;
    sound_play(SOUND_ARM);
    FOLLOW_WAIT(o) = ARMED_WAIT;
    o->hitbox_on = HITBOX_ON;
    o->state++;
}

/*
 * @routine 0A9F:197 HitBoxByFrame0A9F_197
 * WHAT IT DOES: Gives the object the hit box of its frame from $92 on.
 * WAITS: no.
 */
void stage6_hit_box_by_frame_197(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6Box box = stage6_hit_box_92(o->frame);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0A9F:223 CarryChecksThenByState0A9F
 * WHAT IT DOES: Kind $34: counts its frames, carries the slot its byte E names, picks a new byte D now and then, drops on a light hit, then runs
 * the handler of its state: 0 loads its record and records its event, 1 to 4 are part A's, 5 runs the handler of its substate.
 * WAITS: no.
 */
void stage6_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    CARRIER_FRAMES(o)++;
    stage6_carry_held_slot(slot);
    stage6_random_work_d_on_zero_g(slot);
    stage6_light_hit_drop_then_state_4(slot);
    switch (o->state) {
    case 0: stage6_load_record_and_event(slot); break;
    case 1: stage6_land_then_state_on(slot); break;
    case 2: stage6_play_face_then_walk(slot); break;
    case 3: stage6_jump_at_random_then_land(slot); break;
    case 4: stage6_walk_right_counted(slot); break;
    case 5: stage6_run_by_substate_49a(slot); break;
    default: break;                             /* the table has six handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9F:2D0 LightHitDropThenState4_0A9F
 * WHAT IT DOES: Hit lightly (hit taken 1 to 4) in a state below 4: starts its drop, restarts the animation and goes to state 4 with its wait one
 * of four values picked at random.
 * WAITS: no.
 */
void stage6_light_hit_drop_then_state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_taken == 0 || o->hit_taken >= DAMAGING_HIT || o->state >= STATE_DROPPED)
        return;
    stage6_spawn_drop_by_field_93(slot);
    o->anim_step = 0;
    o->anim_timer = 0;
    CARRIER_WAIT(o) = stage6_drop_wait(object_player_distance_sum(slot, false));
    o->state = STATE_DROPPED;
}

/*
 * @routine 0A9F:49A RunBySubstate0A9F_49A
 * WHAT IT DOES: Runs the handler of the object's substate (all part A's): 0 plays its list and rises, 1 flies and starts a kind $35, 2 plays its
 * list, moves in Y and clears.
 * WAITS: no.
 */
void stage6_run_by_substate_49a(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage6_play_list_then_rise_4b2(slot); break;
    case 1: stage6_fly_list_then_spawn_kind_35(slot); break;
    case 2: stage6_play_list_move_y_clear(slot); break;
    default: break;                             /* the table has three handlers: a later substate is never reached */
    }
}

/*
 * @routine 0A9F:54C ChecksThenByState0A9F
 * WHAT IT DOES: Kind $36: counts its frames, faces the player every 16 frames in some states, staggers or goes to state 8 when hit, sets the hit box
 * by frame, then runs the handler of its state (0 to 3 and 7 and 8 are part A's): 4 closes in, 5 backs off, 6 runs the handler of its substate.
 * WAITS: no.
 */
void stage6_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];

    WALKER_FRAMES(o)++;
    stage6_face_player_every_16(slot);
    stage6_stagger_when_hit(slot);
    stage6_state_8_when_hit(slot);
    stage6_hit_box_by_frame_5f4(slot);
    switch (o->state) {
    case 0: stage6_start_parts_hold_doors(slot); break;
    case 1: stage6_state_on_when_near_60(slot); break;
    case 2: stage6_play_list_then_rise_652(slot); break;
    case 3: stage6_land_sound_arm(slot); break;
    case 4: stage6_advance_until_close(slot); break;
    case 5: stage6_back_off_until_far(slot); break;
    case 6: stage6_run_by_substate_706(slot); break;
    case 7: stage6_quarter_work_e_then_state_5(slot); break;
    case 8: stage6_land_then_wipe(slot); break;
    default: break;                             /* the table has nine handlers: a later state is never reached */
    }
}

/*
 * @routine 0A9F:5A7 StaggerWhenHit0A9F
 * WHAT IT DOES: In the states a table marks, an object hit 5 times or more restarts its animation in state 7.
 * WAITS: no.
 */
void stage6_stagger_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage6_staggers_in_state(o->state) == 0 || o->hit_taken < DAMAGING_HIT)
        return;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = STATE_STAGGER;
}

/*
 * @routine 0A9F:5F4 HitBoxByFrame0A9F_5F4
 * WHAT IT DOES: Gives the object the hit box of its frame $AD to $CC; from frame $CD on it has none.
 * WAITS: no.
 */
void stage6_hit_box_by_frame_5f4(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage6Box box;

    if (o->frame >= FRAME_BOX_END) {
        o->hitbox_half_w = 0;
        o->hitbox_half_h = 0;
        return;
    }
    box = stage6_hit_box_ad(o->frame);
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 0A9F:693 AdvanceUntilClose0A9F
 * WHAT IT DOES: Moves the way it faces, bouncing at walls; closer to the player than $30 pixels it goes to state 5, otherwise it counts toward
 * state 6.
 * WAITS: no.
 */
void stage6_advance_until_close(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_bounce_by_list_step(slot);
    WALKER_WAY(o) = o->facing_left;
    if (object_distance_x(slot).distance < CLOSE_DISTANCE) {
        o->state = STATE_CLOSE;
        return;
    }
    stage6_count_to_state_6(slot);
}

/*
 * @routine 0A9F:6D9 CountToState6_0A9F
 * WHAT IT DOES: Counts its count down; at 0 goes to state 6, substate 0.
 * WAITS: no.
 */
void stage6_count_to_state_6(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (WALKER_COUNT(o) != 0) {
        WALKER_COUNT(o)--;
        return;
    }
    o->state = STATE_COUNTED;
    o->substate = 0;
}

/*
 * @routine 0A9F:6EB BackOffUntilFar0A9F
 * WHAT IT DOES: Moves against the way it faces, bouncing at walls; $50 pixels or more from the player it goes to state 4, otherwise it counts
 * toward state 6.
 * WAITS: no.
 */
void stage6_back_off_until_far(unsigned slot)
{
    Object *o = &g.objects[slot];

    stage6_bounce_by_list_step(slot);
    WALKER_WAY(o) = (uint8_t)(o->facing_left ^ 0x01u);
    if (object_distance_x(slot).distance >= FAR_DISTANCE) {
        o->state = STATE_BACK_OFF_ENDS;
        return;
    }
    stage6_count_to_state_6(slot);
}

/*
 * @routine 0A9F:706 RunBySubstate0A9F_706
 * WHAT IT DOES: Runs the handler of the object's substate: 0 takes the next step of its pattern, 1 throws a kind $38, 2 sounds $A5, 3 lunges,
 * 4 leaps (all but the pattern and the lunge part A's), 5 and 6 are the wait, fall and land and the list of the next round.
 * WAITS: no.
 */
void stage6_run_by_substate_706(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: stage6_next_pattern_step(slot); break;
    case 1: stage6_throw_kind_38_at_frame_c3(slot); break;
    case 2: stage6_sound_a5_then_substate_on(slot); break;
    case 3: stage6_lunge_on_frames_b7(slot); break;
    case 4: stage6_leap_by_facing_with_sound(slot); break;
    case 5: stage6_wait_fall_land(slot); break;
    case 6: stage6_play_list_then_next_round(slot); break;
    default: break;                             /* the table has seven handlers: a later substate is never reached */
    }
}

/*
 * @routine 0A9F:726 NextPatternStep0A9F
 * WHAT IT DOES: Restarts the animation and takes the next step of an eight-step pattern: its substate and the pose it shows by the step.
 * WAITS: no.
 */
void stage6_next_pattern_step(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->anim_step = 0;
    o->anim_timer = 0;
    o->substate = stage6_pattern_substate(WALKER_STEP(o));
    o->touch_hit = stage6_pattern_pose(o->substate);     /* each move of its pattern hurts by touch as its table gives */
    WALKER_STEP(o)++;
}

/*
 * @routine 0A9F:7BA LungeOnFramesB7_0A9F
 * WHAT IT DOES: Plays the frame list; on frames $B7 to $BA it takes the X speed of its facing ($0C or $F4) and moves, bouncing at walls; when the
 * list ends it starts the next round in state 4.
 * WAITS: no.
 */
void stage6_lunge_on_frames_b7(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage6_lunge_frames_list());

    if (step == FRAME_LIST_ENDED) {
        stage6_next_round_to_state_4(slot);
        return;
    }
    if (step != FRAME_CHANGED || o->frame < FRAME_LUNGE_FIRST || o->frame >= FRAME_LUNGE_END)
        return;
    o->vx = stage6_lunge_frames_speed(o->facing_left);      /* this kind's X speeds are all whole parts (its negates keep them so): the fraction is 0 */
    (void)object_bounce_at_walls(slot, BOUNCE_HEIGHT);
}

/*
 * @routine 0AA0:298 RunByState0AA0
 * WHAT IT DOES: Kind $39: runs the handler of its state: 0 and 2 load its record, 1 follows and hands off and 3 bounces to rest (part A's), 4 does
 * nothing.
 * WAITS: no.
 */
void stage6_kind_39(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
    case 2: (void)object_load_record(slot); break;
    case 1: stage6_follow_two_back_or_hand_off(slot); break;
    case 3: stage6_bounce_to_rest(slot); break;
    default: break;                             /* state 4 is a bare return; the table has five handlers */
    }
}

/*
 * @routine 0AA0:4DC State4WhenHitTwice0AA0
 * WHAT IT DOES: Puts an object hit twice or more in state 4, substate 0, unless it is in state 4 already.
 * WAITS: no.
 */
void stage6_state_4_when_hit_twice(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_taken < 2 || o->state == 4)
        return;
    o->state = 4;
    o->substate = 0;
}

/*
 * @routine 0AA0:4F3 StateOnAtColumn0AA0
 * WHAT IT DOES: Steps the state on when the object stands in the first screen's column its start argument names (X screen byte 0, the top four
 * bits of its X low byte equal to it).
 * WAITS: no.
 */
void stage6_state_on_at_column(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_x_screen(o) != 0)
        return;
    if ((object_px_x_in_screen(o) & 0xF0u) == o->start_arg)
        o->state++;
}
