/*
 * maria_stand.c: Maria standing (state 0): the state's steps (still, attacking, the item crash), the ground checks every grounded
 * step makes first, and the ledge she takes hold of.
 *
 * The twin of the standing code of player_stand.c, with her own flow: her ground checks end the step themselves when one fires
 * (the original pulled the step's return address and jumped to the fall, the jump, the item crash or the attack; here the check
 * says so and the step returns), her attack's step runs the still step while the animation runs, and her ledge's reach and facing
 * are her own numbers.
 */
#include <stdbool.h>
#include <stdint.h>

#include "player/maria_air.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_state.h"
#include "system/fault.h"

enum {
    FACING_RIGHT = 0,
    FACING_LEFT = 1,
    STEP_STILL = 0,
    STEP_ATTACK = 1,
    STEP_CRASH = 2,
    STEP_COUNT = 3,                     /* the words of MariaStandSteps */
    ANIMATION_WALK = 0,
    ANIMATION_LOOK = 7,                 /* the idle animation she falls back on, and the one she looks up in */
    ANIMATION_ATTACK = 0x20,            /* the animation of her standing attack */
    LOOK_STEP = 9,                      /* the step of the look animation she starts at */
    LOOK_TIMER = 0x20,
    FRAME_START = 1,                    /* the frame shown while the start pose holds */
    COLUMN_SOLID = 0x01,
    PUSH_ON_FLOOR = 0x01,
    CLIMB_STEP = 2,
    CLIMB_PAST_EDGE = 8,                /* the point read past the ledge's edge */
    CLIMB_LOW_BELOW = 0x0A,             /* rows below her the low ledge is read at */
    CLIMB_HIGH_BELOW = 0x1E,            /* and the high ledge */
    CLIMB_EDGE_BIT = 0x04,
    CLIMB_LOW_NEAR = 7,
    CLIMB_HIGH_EDGE_ADD = 7
};

/*
 * @routine 01DD:5ED MariaGroundChecks
 * WHAT IT DOES: The checks a step on the ground makes first: the columns under her; no footing, she falls; the jump pressed, she
 * jumps; a landing; then the item crash and the attack button. When one of them fires, the step ends there: the original pulled the
 * step's return address and ran the fall, the jump, the item crash or the attack in its place. True here says the same: it fired
 * and its caller must return at once.
 * WAITS: no.
 */
bool maria_ground_checks(void)
{
    maria_read_columns();
    if (maria_has_no_footing()) {
        maria_to_fall();
        return true;
    }
    if (maria_jump_pressed()) {
        maria_jump();
        return true;
    }
    maria_land_on_floor();
    if (maria_try_item_crash()) {
        maria_crash_on_ground();
        return true;
    }
    if (maria_use_item()) {
        maria_attack_from_use();
        return true;
    }
    return false;
}

/*
 * @routine 01DD:746 MariaClimbStart
 * WHAT IT DOES: Takes hold of the ledge the ledge check found, to climb it: the low ledge or the high one, each in one of two
 * holds by whether the point past the ledge's edge reads bit 2: states 5 (edge) and 6 low, 7 and 8 high. g.climb_reach is how far
 * she has to go across to the edge. The point past the edge is the column's offset plus her X plus 8, read $0A (low) or $1E (high)
 * rows below her; the reach is the column's offset less the ledge's pixel (low: what the check found; high: the column's own), less 8
 * (low edge) or plus 7 (high edge), or plus 15 (low) or as it is (high) when the ledge is open. On the high ledge she faces the
 * way the reach points. She starts the walk animation unless she was walking, stops, and the state's step is 2.
 * WAITS: no.
 */
void maria_climb_start(const Ledge *ledge)
{
    Object *o = maria();
    int8_t offset = maria_column_offset(ledge->column);
    uint8_t ahead = (uint8_t)(offset + object_px_x_in_screen(o) + CLIMB_PAST_EDGE);
    int8_t across, reach;
    uint8_t state;
    bool past;

    maria_pad_forces_off();
    g.climb_turn_count = 0;
    g.may_leave_top = 1;
    if (ledge->kind == LEDGE_LOW) {
        past = (maria_read_below(ahead, CLIMB_LOW_BELOW).answer & CLIMB_EDGE_BIT) != 0;
        across = (int8_t)(offset - ledge->edge_x);
        if (past) {
            reach = (int8_t)(across - CLIMB_PAST_EDGE);
            state = MARIA_STATE_CLIMB_LOW_EDGE;
        } else {
            reach = (int8_t)(across + CLIMB_LOW_NEAR + CLIMB_PAST_EDGE);
            state = MARIA_STATE_CLIMB_LOW_OPEN;
        }
    } else {
        past = (maria_read_below(ahead, CLIMB_HIGH_BELOW).answer & CLIMB_EDGE_BIT) != 0;
        across = (int8_t)(offset - g.column_x[ledge->column]);
        if (past) {
            reach = (int8_t)(across + CLIMB_HIGH_EDGE_ADD);
            state = MARIA_STATE_CLIMB_HIGH_EDGE;
        } else {
            reach = across;
            state = MARIA_STATE_CLIMB_HIGH_OPEN;
        }
        o->facing_left = (reach < 0) ? FACING_LEFT : FACING_RIGHT;
    }
    g.climb_reach = reach;
    if (o->state != MARIA_STATE_WALK)
        maria_animation_set(ANIMATION_WALK);
    SUBSTATE(o) = CLIMB_STEP;
    o->state = state;
    maria_stop_moving();
}

/*
 * @routine 01DD:61C MariaStandFrame
 * WHAT IT DOES: Step 0 of standing (and of the standing attack, which calls it): the ground checks; a ledge, she takes hold of it;
 * the crouch direction held, she crouches. In step 0 only: the look direction pressed, she looks up (animation 7, its step 9, timer
 * $20, one tick); outside state 0, while the start pose is set, frame 1; else when her animation has stopped, with no push on the
 * floor and all three columns under her solid, the next idle animation (the animation's number plus one), otherwise animation 7.
 * Then, right or left held, she faces that way and, unless button I is held, walks (state 1, animation 0).
 * WAITS: no.
 */
static void stand_frame(void)
{
    Object *o = maria();
    Ledge ledge;
    uint8_t facing;

    if (maria_ground_checks())
        return;
    ledge = maria_ledge_check();
    if (ledge.kind != LEDGE_NONE) {
        maria_climb_start(&ledge);
        return;
    }
    if (maria_up_held()) {
        maria_crouch();
        return;
    }
    if (SUBSTATE(o) != STEP_ATTACK) {
        if (g.pad_pressed & PAD_DOWN_HELD) {            /* the record's "up": bit 4 */
            maria_animation_set(ANIMATION_LOOK);
            ANIMATION_AT(o) = LOOK_STEP;
            ANIMATION_TIMER(o) = LOOK_TIMER;
            maria_animation_tick();
        } else if (o->state != MARIA_STATE_STAND && g.start_pose != 0) {
            o->frame = FRAME_START;
        } else if (maria_animation_ended_after_tick()) {
            bool idle = false;

            if (!(g.player_push & PUSH_ON_FLOOR))
                idle = (g.column_hit[0] & g.column_hit[1] & g.column_hit[2] & COLUMN_SOLID) != 0;
            if (idle) {
                o->animation++;
                maria_animation_set(o->animation);
            } else {
                maria_animation_set(ANIMATION_LOOK);
            }
        }
    }
    if (g.pad_held & PAD_RIGHT_BIT) {
        facing = FACING_RIGHT;
    } else if (g.pad_held & PAD_LEFT_BIT) {
        facing = FACING_LEFT;
    } else {
        return;
    }
    maria_pad_forces_off();
    o->facing_left = facing;
    if (g.pad_held & PAD_JUMP_BIT)
        return;
    o->state = MARIA_STATE_WALK;
    SUBSTATE(o) = 0;
    maria_set_animation_zero();
}

/*
 * @routine 01DD:4C4 MariaStandAttackFrame
 * WHAT IT DOES: Step 1 of standing, the attack: while her animation runs, as standing still (stand_frame), and with her animation
 * still the attack's ($20) that is all; when it has stopped, or the animation has changed, the columns under her, a landing with
 * footing, and, if she is still in state 0, she stands.
 * WAITS: no.
 */
static void stand_attack_frame(void)
{
    if (!maria_animation_ended_after_tick()) {
        stand_frame();
        if (maria()->animation == ANIMATION_ATTACK)
            return;
    }
    maria_read_columns();
    if (!maria_has_no_footing())
        maria_land_on_floor();
    if (maria()->state != MARIA_STATE_STAND)
        return;
    maria_stand();
}

/*
 * @routine 01DD:5E2 MariaStateStand
 * WHAT IT DOES: State 0, standing: runs the step's handler (the record's table of three words by the step): still, attacking, or
 * the item crash.
 * WAITS: no.
 */
void maria_state_stand(void)
{
    switch (SUBSTATE(maria())) {
    case STEP_STILL:
        stand_frame();
        break;
    case STEP_ATTACK:
        stand_attack_frame();
        break;
    case STEP_CRASH:
        maria_crash_frame();
        break;
    default:
        /* MariaStandSteps ($A5E7, read from the disc) has three words, $A61C, $A4C4 and $A4E7; the words after it are $3F20 and
           $20BE, which name no code of her overlay: a step from 3 on has no routine in the original */
        fault("maria_state_stand", "step", SUBSTATE(maria()), STEP_COUNT);
        break;
    }
}
