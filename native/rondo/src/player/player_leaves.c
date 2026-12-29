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

#include "player/player_hurt.h"
#include "player/player_internal.h"
#include "player/player_state.h"
#include "player/player_terrain.h"
#include "video/view.h"

enum {
    FACING_LEFT = 1,
    OFF_RANGE_LOW = 0x40,               /* on the first screen, X low from here to OFF_RANGE_HIGH less one is off the map's reach */
    OFF_RANGE_HIGH = 0xC0,
    TOUCH_HALF_WIDTH = 8,               /* the box around him: 8 pixels either side in X */
    TOUCH_HALF_HEIGHT = 0x14,           /* and $14 either side in Y */
    FIRST_CLIMB_STATE = 5,
    ANGLE_STEP = 0x40                   /* the angle's step by the X speed's sign: +$40 or -$40 */
};

/*
 * @routine 01BB:79E RichterReadAtOffset
 * WHAT IT DOES: Reads the terrain at a point offset from his own place by a pair of the probe offsets table: his X low plus
 * the pair's first byte, his Y low plus its second (the carry going into the Y high). Gives the tile's answer.
 * WAITS: no.
 */
uint8_t player_read_at_probe(unsigned probe)
{
    Object *o = richter();
    PlayerProbeOffset at = player_probe_offset(probe);
    /* His X pixel byte plus the pair's byte, added in a byte as the reference does (RichterReadAtOffset, player_leaves.c: `add_bytes(OBJ_X_LO,
       offset)` into the read's X); the read takes that byte. */
    uint8_t x = (uint8_t)(object_px_x_in_screen(o) + at.across);

    return player_read_on_screen(x, at.down).answer;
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
    o->state = player_climb_back_state((uint8_t)(o->state - FIRST_CLIMB_STATE));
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
 * @routine 01BD:01B RichterFlagsAgainstFour
 * WHAT IT DOES: Says whether his animation is at step 4 (the original compared the step of object 0 with 4 and its callers branched on
 * equal; it also loaded zRichterObject into X, which the native callers, taking the slot they run, do not need).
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
    g.objects[slot].vy = player_object_speed_y(entry);
}

/*
 * @routine 01BC:7DD SetVelocityXFromTable
 * WHAT IT DOES: Gives the object a horizontal velocity from the table of words of the object speeds, entry `entry`.
 * WAITS: no.
 */
void player_set_velocity_x_from_table(unsigned slot, unsigned entry)
{
    g.objects[slot].vx = player_object_speed_x(entry);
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

    /* The reference (richter: ClearObjectIfOffRange): Y high zero, else cleared; X high zero keeps it; else X low in $40 to $BF clears it. */
    if (object_px_y(o) < 0x100) {
        if (view_margin() != 0 ? !view_past_x(object_px_x_signed(o), OFF_RANGE_LOW) : object_px_x(o) < 0x100)
            return;
        if (view_margin() == 0 && (object_px_x_in_screen(o) < OFF_RANGE_LOW || object_px_x_in_screen(o) >= OFF_RANGE_HIGH))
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
    object_set_px_x(&g.objects[target], object_px_x(&g.objects[source]));
    object_set_px_y(&g.objects[target], object_px_y(&g.objects[source]));
}

/*
 * @routine 01BE:567 MoveObjectUpBySigned
 * WHAT IT DOES: Moves the object up the screen by the signed amount: its Y position less the amount, the amount sign
 * extended into the high byte. (The original took the amount in a scratch byte; the reference writes its negative arm from the
 * disc's bytes: the Y low less the amount, the high byte less $FF and the borrow.)
 * WAITS: no.
 */
void player_move_object_up_by_signed(unsigned slot, int8_t up)
{
    Object *o = &g.objects[slot];

    object_set_px_y(o, (uint16_t)(object_px_y(o) - (uint16_t)(int16_t)up));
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
    /* The reference (richter, ObjectTouchesPlayerBox) works these in bytes: his Y low plus OBJ_HITBOX_DY, then the object's X low less his,
       plus 8, under $10, and its Y low less that centre, plus $14, under $28. A difference of 248 to 255 passes the first window as
       -8 to -1 does there; the bytes are the original's, kept. */
    uint8_t centre_y = (uint8_t)(object_px_y_in_screen(him) + him->hitbox_dy);

    if (object_px_x(o) >= 0x100)
        return false;
    if ((uint8_t)(object_px_x_in_screen(o) - object_px_x_in_screen(him) + TOUCH_HALF_WIDTH) >= 2 * TOUCH_HALF_WIDTH)
        return false;
    if (object_px_y(o) >= 0x100)
        return false;
    return (uint8_t)(object_px_y_in_screen(o) - centre_y + TOUCH_HALF_HEIGHT) < 2 * TOUCH_HALF_HEIGHT;
}

/*
 * @routine 01BE:4E6 NudgeAngleByVelocityAndScroll
 * WHAT IT DOES: Moves the object's angle (24 bits, the low byte its fraction) first, when it moves
 * sideways, by $40 of the fraction up or down by its X speed's sign (a 24-bit add of +$40 right, -$40 left); then by the
 * scroll's X speed negated, sign extended, into the angle's two bytes.
 * The two steps of the original are tables read by the sign ($40 and $C0 with fills $00 and $FF; $00 and $FF), which are
 * the sign extension of the step.
 * WAITS: no.
 */
void player_nudge_angle_by_velocity_and_scroll(unsigned slot)
{
    Object *o = &g.objects[slot];
    int8_t scroll_negated;
    uint32_t angle = object_angle(o);

    if (o->vx != 0)
        angle = (angle + (o->vx < 0 ? (uint32_t)(0x1000000 - ANGLE_STEP) : ANGLE_STEP)) & OBJ_POS_MASK;
    scroll_negated = (int8_t)(-g.speed_x[0]);       /* the byte negate: -128 stays -128 */
    /* the scroll's step, sign extended, added to the angle's upper two bytes (the reference adds the byte to the middle byte and the
       fill to the top byte with the carry: a 24-bit add of the step shifted up 8) */
    angle = (angle + (uint32_t)((int32_t)scroll_negated * 0x100)) & OBJ_POS_MASK;
    object_set_angle(o, angle);
}
