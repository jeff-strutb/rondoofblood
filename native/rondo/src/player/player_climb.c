/*
 * player_climb.c: Richter climbing: states 5 to 8, each a way along the climb (5 up and across one way, 6 up and across the
 * other, 7 and 8 down), their steps, the pad's turn back along the climb, and the attack on it.
 *
 * A climb state's step: 0 on the ledge, deciding what the pad and the buttons do (an item crash, an attack, going on, going
 * back); 1 an item crash's attack; 2 the reach across to the edge of the ledge; 3 the pull up (states 5 and 6) or the crash's
 * timer (states 7 and 8); 4 the two frames of a step, then he stands; 5 the crash's timer. The way is the state less 5 (less
 * 7 for the states 7 and 8, whose own tables are two long).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "player/player_air.h"
#include "player/player_camera.h"
#include "player/player_internal.h"
#include "player/player_state.h"

enum {
    FIRST_CLIMB_STATE = 5, FIRST_HIGH_CLIMB_STATE = 7,
    PAD_ACROSS = 0xA0, PAD_DIRECTIONS = 0xF0, PAD_BUTTONS = 0x03,
    CLIMB_BACK_AFTER = 7,               /* frames the pad is held the way back before he turns */
    ANIMATION_STOPPED = 0xFF,
    FRAME_CLIMB_LOW = 0x32, FRAME_CLIMB_HIGH = 0x33,
    CLIMB_MARK = 0x04,
    STEP_ATTACK = 1, STEP_REACH = 2, STEP_PULL = 3, STEP_STEPPING = 4, STEP_TIMER = 5,
    FRAME_LOW_STEPPING = 7, TIMER_LOW_STEPPING = 4, FRAME_HIGH_STEPPING = 5, TIMER_HIGH_STEPPING = 2,
    HIGH_PROBE_FIRST = 2,               /* the high climb's probes are the third and fourth of the probe table */
    TURN_UNTIL = 3,
    REACH_FRAME = 6, REACH_TIMER = 6, ANIMATION_HIGH_REACH = 8, ANIMATION_PULL_UP = 4
};

/*
 * @routine 01BA:7D5 RichterClimbBack
 * WHAT IT DOES: Turns him back along the climb once g.climb_turn_count has counted 7 frames (counting it up till then): the way
 * back's animation, frame, facing and state, the animation stopped, step 0, the fractions cleared.
 * WAITS: no.
 */
static void climb_back(uint8_t way)
{
    Object *o = richter();

    if (g.climb_turn_count < CLIMB_BACK_AFTER) {
        g.climb_turn_count++;
        return;
    }
    g.climb_turn_count = 0;
    o->animation = player_climb_back_animation(way);
    ANIMATION_TIMER(o) = ANIMATION_STOPPED;
    o->frame = player_climb_back_frame(way);
    o->facing_left = player_climb_back_facing(way);
    o->state = player_climb_back_state(way);
    SUBSTATE(o) = 0;
    object_set_x_fraction(o, 0);        /* the fractions of his place cleared */
    object_set_y_fraction(o, 0);
}

/*
 * @routine 01BB:004 RichterClimbOn
 * WHAT IT DOES: Goes on along the climb, unless a button is held: the climb's animation for the way, the other of its two
 * (the animation in play plus 1, its bit 0).
 * WAITS: no.
 */
static void climb_on(uint8_t way)
{
    if (g.pad_held & PAD_BUTTONS)
        return;
    player_animation_set((uint8_t)(((richter()->animation + 1) & 1) + player_climb_animation(way)));
}

/*
 * @routine 01BA:797 RichterClimbPad
 * WHAT IT DOES: The pad on the climb: held the way it goes (both directions, the one across, or with no latched press the one
 * up or down) goes on; held the way back likewise turns him back; else nothing.
 * WAITS: no.
 */
static void climb_pad(void)
{
    uint8_t way = (uint8_t)(richter()->state - FIRST_CLIMB_STATE);
    uint8_t held = g.pad_held & PAD_DIRECTIONS;

    if (held == player_climb_pad_on(way) || held == player_climb_pad_on_across(way)) {
        climb_on(way);
        return;
    }
    if (g.forced_press_b == 0 && held == player_climb_pad_on_up_down(way)) {
        climb_on(way);
        return;
    }
    if (held == player_climb_pad_back(way) || held == player_climb_pad_back_across(way)) {
        climb_back(way);
        return;
    }
    if (g.forced_press_b == 0 && held == player_climb_pad_back_up_down(way))
        climb_back(way);
}

/*
 * @routine 01BA:766 RichterClimbStepSpeed
 * WHAT IT DOES: Stops him, then, each time the animation moves on a step while it runs, gives the climb's step: two pixels
 * across and two up or down by the state.
 * WAITS: no.
 */
static void climb_step_speed(void)
{
    Object *o = richter();
    uint8_t before = ANIMATION_AT(o);
    uint8_t at;

    player_stop_moving();
    if (player_animation_ended_after_tick())
        return;
    if (ANIMATION_AT(o) == before)
        return;
    at = (uint8_t)((o->state - FIRST_CLIMB_STATE) << 1);
    /* the speeds are whole pixels, their fractions 0 (stopped just above) */
    o->vx = player_climb_step_speed(at);
    o->vy = player_climb_step_speed(at + 1u);
}

/*
 * @routine 01BA:717 RichterClimbAttack
 * WHAT IT DOES: Starts an attack on the climb: the pad held across, other than the way it goes, turns him back first; then no
 * whip strike yet, the latched buttons cleared, stopped, and the attack with the crash frame's animation.
 * WAITS: no.
 */
void player_climb_attack(void)
{
    uint8_t way = (uint8_t)(richter()->state - FIRST_CLIMB_STATE);
    uint8_t held = g.pad_held & PAD_ACROSS;

    if (held != 0 && held != player_climb_pad_on_across(way))
        climb_back(way);
    g.whip_struck = 0;
    g.forced_press_b = 0;
    player_stop_moving();
    player_attack_with_animation(player_crash_frame());
}

/* The choice step 0 ends in once the animation has ended and the look below found the climb's mark: an item crash, an item's
   use (an attack), or the pad. `high` for the states 7 and 8. */
static void climb_after_mark(bool high)
{
    Object *o = richter();

    if (player_try_item_crash()) {
        if (high)
            player_ledge_hurt_b();
        else
            player_ledge_hurt_a();
        return;
    }
    if (player_use_item_or_up_press()) {
        player_climb_attack();
        return;
    }
    if (high) {
        uint8_t way = (uint8_t)(o->state - FIRST_HIGH_CLIMB_STATE);

        if (!(player_read_at_probe(HIGH_PROBE_FIRST + way) & CLIMB_MARK)) {
            player_speed_walk();
            SUBSTATE(o) = STEP_STEPPING;
            o->frame = FRAME_HIGH_STEPPING;
            ANIMATION_TIMER(o) = TIMER_HIGH_STEPPING;
            return;
        }
    }
    climb_pad();
}

/* What both step 0s start with: the step's speed, the latched presses, the jump or the climb up off the climb. True when that
   (or the animation still running) ends the step for this frame; `high` picks which of the pair goes up. */
static bool climb_step0_start(bool high)
{
    climb_step_speed();
    player_latch_buttons();
    if (player_jump_or_climb()) {
        if (high)
            player_up_whip_right();
        else
            player_up_whip_left();
        return true;
    }
    return ANIMATION_TIMER(richter()) != ANIMATION_STOPPED;
}

/*
 * @routine 01BB:043 RichterClimbLowStep0
 * WHAT IT DOES: States 5 and 6, step 0: the step's speed, the latched buttons; a jump or a climb off it as RichterUpWhipLeft;
 * when the animation ends, the climb's pad override for the way, frame $32, and a look below by the way: on the mark, an item
 * crash, the item's use (an attack), or the pad; off it, step 4 with frame 7 for 4 frames.
 * WAITS: no.
 */
static void climb_low_step0(void)
{
    Object *o = richter();
    uint8_t way;

    if (climb_step0_start(false))
        return;
    way = (uint8_t)(o->state - FIRST_CLIMB_STATE);
    g.pad_overrides[way] = 1;
    o->frame = FRAME_CLIMB_LOW;
    if (player_read_at_probe(player_climb_low_probe(way)) & CLIMB_MARK) {
        climb_after_mark(false);
        return;
    }
    SUBSTATE(o) = STEP_STEPPING;
    o->frame = FRAME_LOW_STEPPING;
    ANIMATION_TIMER(o) = TIMER_LOW_STEPPING;
}

/*
 * @routine 01BB:1C8 RichterClimbHighStep0
 * WHAT IT DOES: States 7 and 8, step 0: as RichterClimbLowStep0, with RichterUpWhipRight, frame $33, the overrides from the
 * third; an item crash as RichterLedgeHurtB; then a look below by the way: on the mark the pad, off it the walk's speed and
 * step 4 with frame 5 for 2 frames.
 * WAITS: no.
 */
static void climb_high_step0(void)
{
    Object *o = richter();

    if (climb_step0_start(true))
        return;
    o->frame = FRAME_CLIMB_HIGH;
    g.pad_overrides[2 + (o->state - FIRST_HIGH_CLIMB_STATE)] = 1;
    climb_after_mark(true);
}

/*
 * @routine 01BB:0C6 RichterClimbStep1
 * WHAT IT DOES: The climb's step 1, an item crash on it: the pad's turn for the animation's first three steps; the crash
 * frame's animation; at its end, as RichterEndItemCrash.
 * WAITS: no.
 */
static void climb_step1(void)
{
    Object *o = richter();

    if (ANIMATION_AT(o) < TURN_UNTIL)
        player_turn_on_pad();
    o->animation = player_crash_frame();
    if (!player_animation_wait())
        return;
    player_end_item_crash();
}

/* The reach's end: the facing by the way, no fraction and no X speed. */
static void reach_end(uint8_t way)
{
    Object *o = richter();

    o->facing_left = player_climb_reach_facing(way);
    object_set_x_fraction(o, 0);        /* the fractions of his place cleared */
    object_set_y_fraction(o, 0);
    player_stop_x();
}

/*
 * @routine 01BB:0E5 RichterClimbReach
 * WHAT IT DOES: The climb's step 2: a jump takes him into the air; while g.climb_reach is not zero, moves him a pixel a frame
 * toward it, counting it to zero; then, in states 5 and 6, frame 6 for 6 frames, step 3, the facing by the way; in 7 and 8,
 * step 0 with animation 8 and the facing.
 * WAITS: no.
 */
static void climb_reach(void)
{
    Object *o = richter();

    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    if (g.climb_reach != 0) {
        player_animation_tick();
        if (g.climb_reach >= 0) {
            o->vx = 0x0100;
            g.climb_reach--;
        } else {
            o->vx = -0x0100;
            g.climb_reach++;
        }
        return;
    }
    if (o->state < FIRST_HIGH_CLIMB_STATE) {
        o->frame = REACH_FRAME;
        ANIMATION_TIMER(o) = REACH_TIMER;
        SUBSTATE(o)++;
        reach_end((uint8_t)(o->state - FIRST_CLIMB_STATE));
        return;
    }
    SUBSTATE(o) = 0;
    player_animation_set(ANIMATION_HIGH_REACH);
    reach_end((uint8_t)(o->state - FIRST_HIGH_CLIMB_STATE));
}

/*
 * @routine 01BB:151 RichterClimbPullUp
 * WHAT IT DOES: The climb's step 3: a jump takes him into the air; when the timer runs out, a step across by the way and,
 * with the pad held up that way, the pull's animation (4) at step 0; else as RichterEndItemCrash.
 * WAITS: no.
 */
static void climb_pull_up(void)
{
    Object *o = richter();
    uint8_t way;

    if (player_jump_pressed()) {
        player_to_air();
        return;
    }
    if (--ANIMATION_TIMER(o) != 0)
        return;
    way = (uint8_t)(o->state - FIRST_CLIMB_STATE);
    object_add_px_x_in_screen(o, player_climb_pull_step(way));
    if ((g.pad_held & player_climb_pull_pad(way)) == 0) {
        player_end_item_crash();
        return;
    }
    player_animation_set(ANIMATION_PULL_UP);
    SUBSTATE(o) = 0;
}

/*
 * @routine 01BB:1B3 RichterClimbStandTimer
 * WHAT IT DOES: The climb's steps 5 (and 3 of states 7 and 8): as RichterStandStep2Timer.
 * WAITS: no.
 */
static void climb_stand_timer(void)
{
    player_stand_step2_timer();
}

/*
 * @routine 01BA:754 RichterStateClimbLow
 * WHAT IT DOES: States 5 and 6, climbing up: runs the step's handler (the six words of the original's table by step).
 * WAITS: no.
 */
void player_state_climb_low(void)
{
    switch (SUBSTATE(richter())) {
    case 0:
        climb_low_step0();
        break;
    case STEP_ATTACK:
        climb_step1();
        break;
    case STEP_REACH:
        climb_reach();
        break;
    case STEP_PULL:
        climb_pull_up();
        break;
    case STEP_STEPPING:
        player_count_down_then_stand();
        break;
    case STEP_TIMER:
        climb_stand_timer();
        break;
    default:
        /* RichterClimbLowSteps (the disc, sector $1BA offset $75A) has six words, B043 B0C6 B0E5 B151 B1AA B1B3 (steps 0 to 5); the
           two after them are C020 and ADA4, not handlers. */
        fprintf(stderr, "player_state_climb_low: step %u, the table has 6 steps (0 to 5)\n", (unsigned)SUBSTATE(richter()));
        exit(1);
    }
}

/*
 * @routine 01BB:1B6 RichterStateClimbHigh
 * WHAT IT DOES: States 7 and 8, climbing down: runs the step's handler (the six words of the original's table by step).
 * WAITS: no.
 */
void player_state_climb_high(void)
{
    switch (SUBSTATE(richter())) {
    case 0:
        climb_high_step0();
        break;
    case STEP_ATTACK:
        climb_step1();
        break;
    case STEP_REACH:
        climb_reach();
        break;
    case STEP_STEPPING:
        player_count_down_then_stand();
        break;
    case STEP_PULL:                     /* steps 3 and 5 are both the stand timer */
    case STEP_TIMER:
        climb_stand_timer();
        break;
    default:
        /* RichterClimbHighSteps (the disc, sector $1BB offset $1BC) has six words, B1C8 B0C6 B0E5 B1B3 B1AA B1B3 (steps 0 to 5); the
           two after them are 6620 and 20AF, not handlers. */
        fprintf(stderr, "player_state_climb_high: step %u, the table has 6 steps (0 to 5)\n", (unsigned)SUBSTATE(richter()));
        exit(1);
    }
}
