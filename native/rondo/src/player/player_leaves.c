/*
 * player_leaves.c: the small routines of Richter's overlay that his climb and his objects share: the terrain read at a
 * point beside him, turning him on the pad, the animation countdown, and the helpers the objects of slots 1 to 15 use (speeds
 * from the object speed tables, clearing an object off the map, moving it up, its touch of his box, the nudge of an angle).
 *
 * The overlay's other small routines that sat in the same file belong to the stage (tile handlers, the stage's hit
 * reports, the bank maps) or are Maria's; none is here (docs: richter-handover-hurt.md).
 */
#include <stdbool.h>
#include <stdint.h>

#include "object/object.h"
#include "player/player_hurt.h"
#include "player/player_internal.h"

enum {
    FACING_LEFT = 1,
    OFF_RANGE_LOW = 0x40,               /* on the first screen, X low from here to OFF_RANGE_HIGH less one is off the map's reach */
    OFF_RANGE_HIGH = 0xC0,
    TOUCH_HALF_WIDTH = 8,               /* the box around him: 8 pixels either side in X */
    TOUCH_HALF_HEIGHT = 0x14,           /* and $14 either side in Y */
    FIRST_CLIMB_STATE = 5,
    ANGLE_STEP = 0x40                   /* the angle's step by the X speed's sign: +$40 or -$40 */
};

/* The columns of an object that hold an angle in the objects' use, from the most significant byte down: work_g, work_f and
   work_h (the record names work_f angle_hi and work_g angle_lo; in the adds work_g takes the carry of work_f, and work_f the
   carry of work_h). */
#define ANGLE_HIGH(o) ((o)->work_g)
#define ANGLE_LOW(o) ((o)->work_f)
#define ANGLE_FRACTION(o) ((o)->work_h)

/*
 * @routine 01BB:79E RichterReadAtOffset
 * WHAT IT DOES: Reads the terrain at a point offset from his own place by a pair of the probe offsets table: his X low plus
 * the pair's first byte, his Y low plus its second (the carry going into the Y high). Gives the tile's answer.
 * WAITS: no.
 */
uint8_t player_read_at_offset(unsigned offset)
{
    Object *o = richter();
    uint8_t x = (uint8_t)(o->x_lo + player_table8(PT_PROBE_OFFSETS, offset));
    unsigned row = (unsigned)o->y_lo + player_table8(PT_PROBE_OFFSETS, offset + 1);

    return player_read_on_screen(x, (uint8_t)row, row > 0xFF);
}

/*
 * @routine 01BB:0A0 RichterTurnOnPad
 * WHAT IT DOES: Turns him round when the pad says so: facing right and left held turns him left, facing left and right held
 * turns him right; the state then becomes the one the table of the climb's way back gives for the state less 5.
 * WAITS: no.
 */
void player_turn_on_pad(void)
{
    Object *o = richter();

    if (o->facing_left == 0) {
        if (!(g.pad_held & PAD_LEFT_BIT))
            return;
        o->facing_left = FACING_LEFT;
    } else {
        if (!(g.pad_held & PAD_RIGHT_BIT))
            return;
        o->facing_left = 0;
    }
    o->state = player_table8(PT_CLIMB_BACK_STATES, (uint8_t)(o->state - FIRST_CLIMB_STATE));
}

/*
 * @routine 01BB:1AA CountDownThenStand
 * WHAT IT DOES: Counts his animation timer down; when it reaches zero he stands.
 * WAITS: no.
 */
void player_count_down_then_stand(void)
{
    if (--ANIMATION_TIMER(richter()) == 0)
        player_stand();
}

/*
 * @routine 01BC:7B4 RichterStateDoubled
 * WHAT IT DOES: Twice the state of the object whose code is running (g.richter_object), for a table of words.
 * WAITS: no.
 */
uint8_t player_state_doubled(void)
{
    return (uint8_t)(g.objects[g.richter_object].state << 1);
}

/*
 * @routine 01BD:01B RichterFlagsAgainstFour
 * WHAT IT DOES: Says whether his animation is at step 4 (the original compared the step with 4 and its callers branched on
 * equal; the caller reads the object in play from g.richter_object).
 * WAITS: no.
 */
bool player_flags_against_four(void)
{
    return ANIMATION_AT(richter()) == 4;
}

/*
 * @routine 01BC:7BC SetVelocityYFromTable
 * WHAT IT DOES: Gives the object a vertical velocity from the table of words of the object speeds, entry `entry`.
 * WAITS: no.
 */
void player_set_velocity_y_from_table(unsigned slot, unsigned entry)
{
    uint16_t speed = player_table16(PT_OBJECT_SPEEDS_Y, entry);

    g.objects[slot].vy_lo = (uint8_t)speed;
    g.objects[slot].vy_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01BC:7DD SetVelocityXFromTable
 * WHAT IT DOES: Gives the object a horizontal velocity from the table of words of the object speeds, entry `entry`.
 * WAITS: no.
 */
void player_set_velocity_x_from_table(unsigned slot, unsigned entry)
{
    uint16_t speed = player_table16(PT_OBJECT_SPEEDS_X, entry);

    g.objects[slot].vx_lo = (uint8_t)speed;
    g.objects[slot].vx_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01C0:063 NegateVelocityXIfFacingLeft
 * WHAT IT DOES: Turns the object's horizontal velocity round when its facing byte is set (it faces left).
 * WAITS: no.
 */
void player_negate_velocity_x_if_facing_left(unsigned slot)
{
    if (g.objects[slot].facing_left != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 01BE:174 ClearObjectIfOffRange
 * WHAT IT DOES: Empties the object when it is off the map above or below (its Y high is not zero), or on a screen to the
 * side with its X low from $40 up to $BF (the first screen, and the strips of the next at each side, keep it).
 * WAITS: no.
 */
void player_clear_object_if_off_range(unsigned slot)
{
    const Object *o = &g.objects[slot];

    if (o->y_hi == 0) {
        if (o->x_hi == 0)
            return;
        if (o->x_lo < OFF_RANGE_LOW || o->x_lo >= OFF_RANGE_HIGH)
            return;
    }
    object_clear(slot);
}

/*
 * @routine 01C0:129 ClearObjectInYAndCopyPlace
 * WHAT IT DOES: Empties the object `target`, then gives it the place of `source`: X low, X high, Y low, Y high (the
 * fractions stay cleared).
 * WAITS: no.
 */
void player_clear_object_in_y_and_copy_place(unsigned source, unsigned target)
{
    object_clear(target);
    g.objects[target].x_lo = g.objects[source].x_lo;
    g.objects[target].x_hi = g.objects[source].x_hi;
    g.objects[target].y_lo = g.objects[source].y_lo;
    g.objects[target].y_hi = g.objects[source].y_hi;
}

/*
 * @routine 01BE:567 MoveObjectUpBySigned
 * WHAT IT DOES: Moves the object up the screen by the signed amount: its Y position less the amount, the amount sign
 * extended into the high byte. (The original took the amount in a scratch byte; its negative case no script ran, and was
 * written from the disc's bytes.)
 * WAITS: no.
 */
void player_move_object_up_by_signed(unsigned slot, int8_t up)
{
    Object *o = &g.objects[slot];
    uint16_t y = (uint16_t)(o->y_hi << 8 | o->y_lo);

    y = (uint16_t)(y - (uint16_t)(int16_t)up);
    o->y_lo = (uint8_t)y;
    o->y_hi = (uint8_t)(y >> 8);
}

/*
 * @routine 01BD:7C9 ObjectTouchesPlayerBox
 * WHAT IT DOES: Says whether the object lies within a box around him: from 8 pixels left to 7 right of his X low byte and,
 * about a point his Y low plus his hitbox's Y offset, from $14 up to $13 down. First screen only (both high bytes of the
 * object zero). The original answered 0 for in and 1 for out; this is true for in.
 * WAITS: no.
 */
bool player_object_touches_player_box(unsigned slot)
{
    const Object *o = &g.objects[slot];
    const Object *him = richter();
    uint8_t centre_y = (uint8_t)(him->y_lo + him->hitbox_dy);

    if (o->x_hi != 0)
        return false;
    if ((uint8_t)(o->x_lo - him->x_lo + TOUCH_HALF_WIDTH) >= 2 * TOUCH_HALF_WIDTH)
        return false;
    if (o->y_hi != 0)
        return false;
    return (uint8_t)(o->y_lo - centre_y + TOUCH_HALF_HEIGHT) < 2 * TOUCH_HALF_HEIGHT;
}

/*
 * @routine 01BE:4E6 NudgeAngleByVelocityAndScroll
 * WHAT IT DOES: Moves the object's angle (work_g high, work_f low, work_h the fraction below them) first, when it moves
 * sideways, by $40 of the fraction up or down by its X speed's sign (a 24-bit add of +$40 right, -$40 left); then by the
 * scroll's X speed negated, sign extended, into the angle's two bytes.
 * The two steps of the original are tables read by the sign ($40 and $C0 with fills $00 and $FF; $00 and $FF), which are
 * the sign extension of the step.
 * WAITS: no.
 */
void player_nudge_angle_by_velocity_and_scroll(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t scroll_negated;
    uint16_t angle;

    if ((o->vx_hi | o->vx_lo) != 0) {
        uint32_t whole = (uint32_t)ANGLE_HIGH(o) << 16 | (uint32_t)ANGLE_LOW(o) << 8 | ANGLE_FRACTION(o);

        whole += (o->vx_hi & 0x80) ? (uint32_t)(0x1000000 - ANGLE_STEP) : ANGLE_STEP;
        ANGLE_FRACTION(o) = (uint8_t)whole;
        ANGLE_LOW(o) = (uint8_t)(whole >> 8);
        ANGLE_HIGH(o) = (uint8_t)(whole >> 16);
    }
    scroll_negated = (uint8_t)(-g.speed_x[0]);
    angle = (uint16_t)(ANGLE_HIGH(o) << 8 | ANGLE_LOW(o));
    angle = (uint16_t)(angle + (uint16_t)(int16_t)(int8_t)scroll_negated);
    ANGLE_LOW(o) = (uint8_t)angle;
    ANGLE_HIGH(o) = (uint8_t)(angle >> 8);
}
