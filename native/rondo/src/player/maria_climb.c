/*
 * maria_climb.c: Maria on a ledge: states 5 and 6 (the hold on the ledge ahead of her) and 7 and 8 (the hold behind her), the
 * steps of each, and the checks a hold makes: the jump (or the ladder below), the item crash, the attack, the pad that goes on
 * or changes her hold.
 *
 * A hold's steps: 0 holding, deciding what the pad and the buttons do; 1 waiting on her animation (an attack); 2 going across to
 * the ledge's edge (g.climb_reach); 3 the turn (states 5 and 6 only; 7 and 8 wait as step 1); 4 going up (states 5 and 6;
 * 7 and 8 wait as step 1); 5 the item crash. The way is the state less 5 (less 7 for the states 7 and 8).
 *
 * The twin of player_climb.c: her tables are of her own, she has no pull-up step, and she lets go of the hold with a jump of her
 * own (maria_jump) or onto a ladder.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/maria_tables.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_twins.h"
#include "system/fault.h"

enum {
    FIRST_CLIMB_STATE = 5, FIRST_BEHIND_STATE = 7,
    STEP_UP = 4,
    FRAME_HOLD = 5, FRAME_ACROSS = 6, ACROSS_TIMER = 6,
    HOLD_STOPPED = 0xFF,                /* the animation timer's value for an animation that has stopped */
    ANIM_HOLD_UP = 0x15, ANIM_ATTACK = 0x20, ANIM_GOING_UP = 0x13, ANIM_TURNED = 0x12,
    PAD_DIRECTIONS = 0xF0, PAD_BUTTONS = 0x03,
    TURN_AFTER = 7,                     /* frames the pad is held the other way before her hold changes */
    LEDGE_BIT = 0x04,
    BEHIND_LOOKS = 2,                   /* the probes of the hold behind her start here in the probe offsets (pair numbers) */
    PAD_II = 0x02, PAD_I = 0x01
};

/*
 * @routine 01E0:424 MariaOrForcedPressB
 * WHAT IT DOES: Adds the bits to g.forced_press_b (the pad's second forced press); gives the new value.
 * WAITS: no.
 */
uint8_t maria_or_forced_press_b(uint8_t bits)
{
    g.forced_press_b |= bits;
    return g.forced_press_b;
}

/*
 * @routine 01E0:414 MariaNotePressesB
 * WHAT IT DOES: Keeps this frame's presses of buttons II and I in g.forced_press_b. (The record ORs the first press in twice;
 * the second changes nothing.)
 * WAITS: no.
 */
void maria_note_presses_b(void)
{
    (void)maria_or_forced_press_b((uint8_t)(g.pad_pressed & PAD_II));
    (void)maria_or_forced_press_b((uint8_t)(g.pad_pressed & PAD_I));
}

/*
 * @routine 01E0:2C7 MariaReadAtOffset
 * WHAT IT DOES: Reads the terrain at a point offset from her own X and Y low bytes by the pair at `offset` of her probe offsets;
 * gives the tile's answer. (RichterReadAtOffset in her overlay.)
 * WAITS: no.
 */
uint8_t maria_read_at_offset(unsigned probe_number)
{
    MariaProbeOffset probe = maria_probe_offset(probe_number);
    uint8_t x = (uint8_t)(object_px_x_in_screen(maria()) + probe.x);

    return maria_read_on_screen(x, (uint8_t)probe.y).answer;
}

/*
 * @routine 01E0:37A MariaJumpOrClimb
 * WHAT IT DOES: The jump pressed (g.forced_press_b is cleared then); with down held (pad bit 6) it counts only where a ladder
 * is found below her. (RichterJumpOrClimb in her overlay.)
 * WAITS: no.
 */
bool maria_jump_or_climb(void)
{
    if (!maria_jump_pressed())
        return false;
    g.forced_press_b = 0;
    if (g.pad_held & PAD_UP_HELD)
        return maria_ladder_check();
    return true;
}

/*
 * @routine 01E0:42B MariaItemOrAttack
 * WHAT IT DOES: On a ledge, the attack button (maria_use_item); when that did nothing, with button II held and the item direction
 * newly pressed, her item thrown as maria_use_item throws it with the direction held. True when she attacks or throws.
 * WAITS: no.
 */
bool maria_item_or_attack(void)
{
    if (maria_use_item())
        return true;
    if ((g.pad_held & PAD_II) && (g.pad_pressed & PAD_DOWN_HELD))
        return maria_use_item_from_throw();
    return false;
}

/*
 * @routine 01DE:52C MariaClimbMove
 * WHAT IT DOES: On a ledge she is stopped, unless her animation has just gone on to a new step: then she moves by her state's
 * speeds (the climb's two pixels, across and down).
 * WAITS: no.
 */
void maria_climb_move(void)
{
    Object *o = maria();
    uint8_t before;
    unsigned way;

    maria_stop_moving();
    before = ANIMATION_AT(o);
    if (maria_animation_ended_after_tick())
        return;
    if (ANIMATION_AT(o) == before)
        return;
    way = (unsigned)(o->state - FIRST_CLIMB_STATE);
    o->vx = maria_climb_move_speed_x(way);
    o->vy = maria_climb_move_speed_y(way);
}

/*
 * @routine 01DE:563 MariaClimbPad
 * WHAT IT DOES: The pad on a ledge's hold: a direction that goes on (the first or second of the tables, or the third while
 * g.forced_press_b is clear) with neither button held starts her animation again; a direction that turns her hold (likewise) held
 * for eight frames (g.climb_turn_count counts them) changes it: the animation, frame, facing and state from the tables, her
 * animation stopped, step 0, no X or Y fraction.
 * WAITS: no.
 */
void maria_climb_pad(void)
{
    Object *o = maria();
    unsigned way = (unsigned)(o->state - FIRST_CLIMB_STATE);
    uint8_t held = (uint8_t)(g.pad_held & PAD_DIRECTIONS);
    bool goes_on = held == maria_climb_pad_a(way) || held == maria_climb_pad_b(way)
        || (g.forced_press_b == 0 && held == maria_climb_pad_c(way));
    bool turns;

    if (goes_on) {
        if (g.pad_held & PAD_BUTTONS)
            return;
        maria_animation_set(o->animation);
        return;
    }
    turns = held == maria_climb_turn_pad_a(way) || held == maria_climb_turn_pad_b(way)
        || (g.forced_press_b == 0 && held == maria_climb_turn_pad_c(way));
    if (!turns)
        return;
    if (g.climb_turn_count < TURN_AFTER) {
        g.climb_turn_count++;
        return;
    }
    g.climb_turn_count = 0;
    o->animation = maria_climb_turn_animation(way);
    ANIMATION_TIMER(o) = HOLD_STOPPED;
    o->frame = maria_climb_turn_frame(way);
    o->facing_left = maria_climb_turn_facing(way);
    o->state = maria_climb_turn_state(way);
    SUBSTATE(o) = 0;
    maria_whole_pixel_x(o);
    maria_whole_pixel_y(o);
}

/*
 * @routine 01DE:79B MariaClimbLetGo
 * WHAT IT DOES: Lets go of the ledge on the jump: the pad's overrides cleared, g.forced_press_b and the turn count cleared; with
 * down held (pad bit 6) she drops if a ladder lies below her (and stays with none), else she jumps.
 * WAITS: no.
 */
void maria_climb_let_go(void)
{
    maria_clear_pad_overrides();
    g.forced_press_b = 0;
    g.air_turn_count = 0;
    if (g.pad_held & PAD_UP_HELD) {
        if (!maria_ladder_check())
            return;
        g.may_leave_top = 0;
        maria_to_fall();
        return;
    }
    g.may_leave_top = 0;
    maria_jump();
}

/*
 * @routine 01DE:666 MariaClimbAttack
 * WHAT IT DOES: Her attack from a ledge: what the attack button said (maria_attack); when her attack's object started, the
 * attack's animation $20 and step 1 in the state she is in.
 * WAITS: no.
 */
void maria_climb_attack(void)
{
    if (!maria_attack())
        return;
    /* The record goes on into MariaStandAttack past its store of the state: the animation and the step. */
    maria_animation_set(ANIM_ATTACK);
    SUBSTATE(maria()) = 1;
}

/*
 * @routine 01DE:608 MariaClimbLowFrame
 * WHAT IT DOES: Step 0 of the hold on the ledge ahead (states 5 and 6): the move, the presses noted, a jump lets go; once her
 * animation has stopped: this hold's pad override set, frame 5, and a look ahead (maria_climb_low_look): with no ledge there she
 * goes up (step 4, animation 0, the walking speed, animation number $15); else the item crash, the attack, or the pad.
 * WAITS: no.
 */
void maria_climb_low_frame(void)
{
    Object *o = maria();
    unsigned way;

    maria_climb_move();
    maria_note_presses_b();
    if (maria_jump_or_climb()) {
        maria_climb_let_go();
        return;
    }
    if (ANIMATION_TIMER(o) != HOLD_STOPPED)
        return;
    way = (unsigned)(o->state - FIRST_CLIMB_STATE);
    g.pad_overrides[way] = 1;
    o->frame = FRAME_HOLD;
    if (!(maria_read_at_offset(maria_climb_low_look(way)) & LEDGE_BIT)) {
        SUBSTATE(o) = STEP_UP;
        maria_set_animation_zero();
        maria_speed_walk();
        o->animation = ANIM_HOLD_UP;
        return;
    }
    if (maria_try_item_crash()) {
        maria_crash_in_air();
        return;
    }
    if (maria_item_or_attack()) {
        maria_climb_attack();
        return;
    }
    maria_climb_pad();
}

/*
 * @routine 01DE:74C MariaClimbHighFrame
 * WHAT IT DOES: Step 0 of the hold on the ledge behind her (states 7 and 8): the move, the presses noted, a jump lets go; once
 * her animation has stopped: frame 5, this hold's pad override set, the item crash, the attack; then a look (by the way,
 * doubled, plus 4): with a ledge there the pad, else she stands.
 * WAITS: no.
 */
void maria_climb_high_frame(void)
{
    Object *o = maria();
    unsigned way;

    maria_climb_move();
    maria_note_presses_b();
    if (maria_jump_or_climb()) {
        maria_climb_let_go();
        return;
    }
    if (ANIMATION_TIMER(o) != HOLD_STOPPED)
        return;
    o->frame = FRAME_HOLD;
    way = (unsigned)(o->state - FIRST_BEHIND_STATE);
    g.pad_overrides[2 + way] = 1;
    if (maria_try_item_crash()) {
        maria_crash_in_air();
        return;
    }
    if (maria_item_or_attack()) {
        maria_climb_attack();
        return;
    }
    if (maria_read_at_offset(way + BEHIND_LOOKS) & LEDGE_BIT) {
        maria_climb_pad();
        return;
    }
    maria_stand();
}

/*
 * @routine 01DE:671 MariaClimbWait
 * WHAT IT DOES: A step of the hold that waits on her animation; once it has stopped she is back in her ledge's hold.
 * WAITS: no. (maria_animation_wait ends the step while the animation runs.)
 */
void maria_climb_wait(void)
{
    if (!maria_animation_wait())
        return;
    maria_climb_hold();
}

/* The end of the way across: her facing by the table, no fraction, no X speed. `way` the state less 5 (less 7 for the hold behind). */
static void across_face(unsigned way)
{
    Object *o = maria();

    o->facing_left = maria_climb_facing(way);
    maria_whole_pixel_x(o);
    maria_whole_pixel_y(o);
    maria_stop_x();
}

/*
 * @routine 01DE:677 MariaClimbAcross
 * WHAT IT DOES: Step 2 of a hold, going across to the ledge's edge: a jump lets go into a jump; while g.climb_reach is not zero she
 * moves a pixel a frame toward the edge with her animation, counting it to zero; at the edge, on the ledge ahead frame 6 for 6
 * frames and the next step, on the ledge behind animation $13 and step 0; she faces up the ledge and stops.
 * WAITS: no.
 */
void maria_climb_across(void)
{
    Object *o = maria();

    if (maria_jump_or_climb()) {
        maria_jump();
        return;
    }
    if (g.climb_reach != 0) {
        maria_animation_tick();
        if (g.climb_reach < 0) {
            o->vx = -0x100;
            g.climb_reach++;
        } else {
            o->vx = 0x100;
            g.climb_reach--;
        }
        return;
    }
    if (o->state < FIRST_BEHIND_STATE) {
        o->frame = FRAME_ACROSS;
        ANIMATION_TIMER(o) = ACROSS_TIMER;
        SUBSTATE(o)++;
        across_face((unsigned)(o->state - FIRST_CLIMB_STATE));
        return;
    }
    SUBSTATE(o) = 0;
    maria_animation_set(ANIM_GOING_UP);
    across_face((unsigned)(o->state - FIRST_BEHIND_STATE));
}

/*
 * @routine 01DE:6E2 MariaClimbTurn
 * WHAT IT DOES: Step 3 of the hold on the ledge ahead: a jump lets go into a jump; when the timer runs out, with this hold's pad
 * (maria_climb_turn_hold_pad) held she turns (animation $12, step 0), else she is back in the hold.
 * WAITS: no.
 */
void maria_climb_turn(void)
{
    Object *o = maria();

    if (maria_jump_or_climb()) {
        maria_jump();
        return;
    }
    if (--ANIMATION_TIMER(o) != 0)
        return;
    if ((g.pad_held & maria_climb_turn_hold_pad((unsigned)(o->state - FIRST_CLIMB_STATE))) == 0) {
        maria_climb_hold();
        return;
    }
    maria_animation_set(ANIM_TURNED);
    SUBSTATE(o) = 0;
}

/*
 * @routine 01DE:731 MariaClimbUp
 * WHAT IT DOES: Step 4, going up onto the ledge: when her animation has stopped, she stands.
 * WAITS: no.
 */
void maria_climb_up(void)
{
    if (!maria_animation_ended_after_tick())
        return;
    maria_stand();
}

/*
 * @routine 01DE:51A MariaStateClimbLow
 * WHAT IT DOES: States 5 and 6, the hold on the ledge ahead: the step's handler (the six words of the original's table by step:
 * hold, wait, across, turn, up, the item crash).
 * WAITS: no.
 */
void maria_state_climb_low(void)
{
    switch (SUBSTATE(maria())) {
    case 0:
        maria_climb_low_frame();
        break;
    case 1:
        maria_climb_wait();
        break;
    case 2:
        maria_climb_across();
        break;
    case 3:
        maria_climb_turn();
        break;
    case 4:
        maria_climb_up();
        break;
    case 5:
        maria_crash_frame();
        break;
    default:
        /* MariaClimbLowSteps ($AD20, read from the disc) has six words, $AE08, $AE71, $AE77, $AEE2, $AF31 and $A4E7 (the item
           crash, step 5); what follows ($6720, $ADA8) is not entries: a step from 6 on has no routine in the original */
        fault("maria_state_climb_low", "step", SUBSTATE(maria()), 6);
        break;
    }
}

/*
 * @routine 01DE:73A MariaStateClimbHigh
 * WHAT IT DOES: States 7 and 8, the hold on the ledge behind her: the step's handler (the six words of the original's table by
 * step: hold, wait, across, wait, wait, the item crash).
 * WAITS: no.
 */
void maria_state_climb_high(void)
{
    switch (SUBSTATE(maria())) {
    case 0:
        maria_climb_high_frame();
        break;
    case 1:
    case 3:
    case 4:
        maria_climb_wait();
        break;
    case 2:
        maria_climb_across();
        break;
    case 5:
        maria_crash_frame();
        break;
    default:
        /* MariaClimbHighSteps ($AF40, read from the disc) has six words, $AF4C, $AE71, $AE77, $AE71, $AE71 and $A4E7 (the item
           crash, step 5); what follows ($2C20, $20AD) is not entries: a step from 6 on has no routine in the original */
        fault("maria_state_climb_high", "step", SUBSTATE(maria()), 6);
        break;
    }
}
