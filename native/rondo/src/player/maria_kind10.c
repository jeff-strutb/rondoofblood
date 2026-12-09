/*
 * maria_kind10.c: Maria's objects of kind 12, the second object of her item 4 (it follows her and is then held above her), and
 * of kind 10, the object of her sequence (her state $11).
 */
#include "player/maria_internal.h"
#include "player/maria_kinds.h"
#include "player/player_internal.h"
#include "system/fault.h"

/* Maria's object columns by the use these kinds make of them. */
#define HELD_X_OFFSET(o) (MARIA_OBJECT_OWN(o)->held_x_offset)  /* kind 12: her X less its own when it was caught above her */
#define SEQUENCE_TIMER(o) ((o)->hurt_timer)     /* kind 10 in flight: frames it has left (the animation timer's byte) */

enum {
    ITEM4_EXTRA_STATES = 3, SEQUENCE_STATES = 4,    /* the words of MariaItem4ExtraStates ($CDB6) and MariaSequenceObjectStates ($CE77) */
    ITEM4_STEP_THROWN = 1,                      /* her step of item 4 at which kind 12 is let go */
    PLAYER_FRAME_HELD = 0x42,                   /* her frame in which kind 12 does not animate */
    /* kind 10 */
    STATE_RISE = 1, STATE_TURN = 2, STATE_FALLING = 3,
    SEQ_HIT_KIND = 0x0D, SEQ_HALF_H = 6, SEQ_HALF_W = 0x0F, SEQ_DY = 3, SEQ_DX = 0x0F,
    SEQ_START_FRAME = 0x11, SEQ_STOP_FRAME = 0x47, SEQ_FLY_FRAME = 0x46, SEQ_LAST_FRAME = 0x12,
    SEQ_TIMER = 0x20, SEQ_FALL_PULL = 0x24,
    SEQ_SPEED_X_START = 3, SEQ_SPEED_X_FLY = 5, SEQ_SPEED_Y_FLY = 3, SEQ_ANIMATION = 0
};

/*
 * @routine 01E2:5BC MariaItem4ExtraStart
 * WHAT IT DOES: State 0 of kind 12: while she is in item 4's state on the screen, it waits for her step 1, then takes her X and
 * starts falling ($0038 a frame) with animation 7. Out of that state, or with her below the screen, it is emptied.
 * WAITS: no.
 */
static void item4_extra_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *her = maria_kind_player();

    if (her->state != MARIA_STATE_ITEM4 || maria_y_below_screen(her)) {
        object_clear(slot);
        return;
    }
    if (her->substate != ITEM4_STEP_THROWN)
        return;
    /* the reference (maria_objects_kind10.c:103) writes the slot's X low byte alone: the screen number and fraction stay */
    object_set_px_x_in_screen(o, object_px_x_in_screen(her));
    maria_object_fall_start7(slot);
}

/*
 * @routine 01E2:5DF MariaItem4ExtraFollow
 * WHAT IT DOES: State 1 of kind 12: from her (facing and flip), animates, moves, takes her X and falls; below the screen it is
 * emptied. While she is in item 4's state and it is near her, it goes above her, keeps her X less its own in its held offset,
 * and goes to its next state.
 * WAITS: no.
 */
static void item4_extra_follow(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *her = maria_kind_player();

    maria_object_from_player(slot);
    maria_object_animation_tick(slot);
    maria_object_move(slot);
    /* her low byte into the slot's X: the slot's screen number and fraction stay (the original wrote the one byte). They are run-time
       state: the fraction is 0 (start wrote 0, vx is 0) but the screen number moves with the scroll (maria_object_move above carries
       into it), so it is kept, not written */
    object_set_px_x_in_screen(o, object_px_x_in_screen(her));
    maria_object_fall_capped(slot);
    if (maria_y_below_screen(o)) {
        object_clear(slot);
        return;
    }
    if (her->state != MARIA_STATE_ITEM4)
        return;
    if (!maria_object_near_player(slot))
        return;
    maria_object_above_player(slot);
    HELD_X_OFFSET(o) = (uint8_t)(object_px_x_in_screen(her) - object_px_x_in_screen(o));
    maria_object_next_state(slot);
}

/*
 * @routine 01E2:641 MariaItem4ExtraHeld
 * WHAT IT DOES: State 2 of kind 12, held above her: from her; it animates unless her frame is $42; it stays above her at her X
 * less its held offset; when she leaves item 4's state, or is below the screen, it is emptied.
 * WAITS: no.
 */
static void item4_extra_held(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *her = maria_kind_player();

    maria_object_from_player(slot);
    if (her->frame != PLAYER_FRAME_HELD)
        maria_object_animation_tick(slot);
    maria_object_above_player(slot);
    /* as in the follow state: the low byte only, the slot's screen number and fraction kept */
    object_set_px_x_in_screen(o, (uint8_t)(object_px_x_in_screen(her) - HELD_X_OFFSET(o)));
    if (her->state != MARIA_STATE_ITEM4 || maria_y_below_screen(her))
        object_clear(slot);
}

/*
 * @routine 01E2:5B0 MariaItem4Extra
 * WHAT IT DOES: The handler of kind 12, item 4's second object: its state's routine (wait, follow, held above her).
 * WAITS: no.
 */
void maria_item4_extra(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
        item4_extra_start(slot);
        break;
    case 1:
        item4_extra_follow(slot);
        break;
    case 2:
        item4_extra_held(slot);
        break;
    default:
        /* MariaItem4ExtraStates ($CDB6) has three words (CDBC CDDF CE41); the two after it are $D9A6 $A8AD, not code */
        fault("maria_item4_extra", "state", g.objects[slot].state, ITEM4_EXTRA_STATES);
        break;
    }
}

/*
 * @routine 01E2:67F MariaSequenceObjectStart
 * WHAT IT DOES: State 0 of kind 10: from her (facing and flip) at her place, X speed entry 3 the way it faces, a count of $0D, a
 * hitbox $1E by $0C at 15 across and 3 down, live; animation 0 (which moves it to state 1); frame $11.
 * WAITS: no.
 */
static void sequence_object_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_from_player(slot);
    maria_object_at_player_place(slot);
    maria_set_velocity_x_from_table(slot, SEQ_SPEED_X_START);
    maria_object_facing_velocity(slot);
    HIT_KIND(o) = SEQ_HIT_KIND;
    o->hitbox_half_h = SEQ_HALF_H;
    o->hitbox_half_w = SEQ_HALF_W;
    o->hitbox_dy = SEQ_DY;
    o->hitbox_dx = SEQ_DX;
    o->hitbox_on = 1;
    maria_object_start_animation(slot, SEQ_ANIMATION);
    o->frame = SEQ_START_FRAME;
}

/*
 * @routine 01E2:6B7 MariaSequenceObjectRise
 * @routine 01E2:6E7 MariaSequenceObjectClear
 * WHAT IT DOES: State 1 of kind 10: while she is in the sequence's state it moves; at her frame $47 it stops along X and goes to
 * its next state; either way its frame follows hers. Out of that state it is emptied (MariaSequenceObjectClear, a tail jump to
 * ClearObject).
 * WAITS: no.
 */
static void sequence_object_rise(unsigned slot)
{
    const Object *her = maria_kind_player();

    if (her->state != MARIA_STATE_SEQUENCE) {
        object_clear(slot);
        return;
    }
    maria_object_move(slot);
    if (her->frame == SEQ_STOP_FRAME) {
        maria_object_stop_x(slot);
        maria_object_next_state(slot);
    }
    maria_object_frame_from_player(slot);
}

/*
 * @routine 01E2:6EA MariaSequenceObjectTurn
 * WHAT IT DOES: State 2 of kind 10: while she is in the sequence's state it moves with its frame following hers; at her frame $46
 * it sets off: timer $20, X speed entry 5 the way it faces, Y speed entry 3, a fall of $0024 a frame, no hitbox, and its next
 * state. Out of that state it is emptied.
 * WAITS: no.
 */
static void sequence_object_turn(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *her = maria_kind_player();

    if (her->state != MARIA_STATE_SEQUENCE) {
        object_clear(slot);
        return;
    }
    maria_object_move(slot);
    maria_object_frame_from_player(slot);
    if (her->frame != SEQ_FLY_FRAME)
        return;
    SEQUENCE_TIMER(o) = SEQ_TIMER;
    maria_set_velocity_x_from_table(slot, SEQ_SPEED_X_FLY);
    maria_object_facing_velocity(slot);
    maria_set_velocity_y_from_table(slot, SEQ_SPEED_Y_FLY);
    object_set_fall_pull(o, SEQ_FALL_PULL);
    o->hitbox_on = 0;
    maria_object_next_state(slot);
}

/*
 * @routine 01E2:722 MariaSequenceObjectFall
 * WHAT IT DOES: State 3 of kind 10: until its timer runs out it moves and falls, shows frame $12 and keeps its mark on; then it is
 * emptied.
 * WAITS: no.
 */
static void sequence_object_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--SEQUENCE_TIMER(o) == 0) {
        object_clear(slot);
        return;
    }
    maria_object_move(slot);
    maria_object_fall_capped(slot);
    o->frame = SEQ_LAST_FRAME;
    maria_object_mark_on(slot);
}

/*
 * @routine 01E2:671 MariaSequenceObject
 * WHAT IT DOES: The handler of kind 10, the object of her pad sequence's move: its state's routine (start, rise, turn, fall).
 * WAITS: no.
 */
void maria_sequence_object(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
        sequence_object_start(slot);
        break;
    case STATE_RISE:
        sequence_object_rise(slot);
        break;
    case STATE_TURN:
        sequence_object_turn(slot);
        break;
    case STATE_FALLING:
        sequence_object_fall(slot);
        break;
    default:
        /* MariaSequenceObjectStates ($CE77) has four words (CE7F CEB7 CEEA CF22); the two after it are $D9A6 $8720, not code */
        fault("maria_sequence_object", "state", g.objects[slot].state, SEQUENCE_STATES);
        break;
    }
}
