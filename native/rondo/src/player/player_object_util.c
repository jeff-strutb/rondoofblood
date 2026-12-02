/*
 * player_object_util.c: what every object of Richter's does: takes his facing and place, is marked, falls, moves with the
 * scroll, has a hitbox, steps through an animation list, and reads the stage's tiles around it.
 *
 * An animation of these objects is a list of pairs (frames to show, frame) in the overlay (data/player_object_tables.h); the
 * pair's first byte is $FF to stop the animation and $FE to start the list over. The object keeps the animation in play
 * (work_a), the step in its list, and the frames left on the step (hurt_timer), as Richter himself does (player_input.c).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "math/math.h"
#include "player/player_objects_internal.h"

enum {
    ANIMATION_STOPPED = 0xFF,
    ANIMATION_LOOPS = 0xFE,
    CAMERA_HOLDS_STILL = 0x17,          /* the camera mode in which the scroll does not move the objects */
    FALL_LIMIT = 7,                     /* the Y speed's high byte a fall is held at ($0700) */
    CHARGE_FROM = 0x0C,                 /* the count from which a thrown whip can be charged */
    CHARGE_FLASH_FIRST = 0x0E,          /* the count from which a charged object flashes */
    FLASH_FRAME_FIRST = 0x8E,           /* the first of the four flashing frames */
    FLASH_BIT = 0x80,
    QUICKEN_STEP = 6, QUICKEN_BY = 4
};

/* The four frames of the whip that have a flashing form (each shows as the flash frame of the same place in the list). */
static const uint8_t flash_frames[4] = { 0x07, 0x0E, 0x15, 0x1C };

/*
 * @routine 01BD:238 RichterObjectMarkOn
 * @routine 01BF:7F8 RichterKind18Mark
 * WHAT IT DOES: Sets bit 4 of an object's sprite attribute. (Kind $12's own copy of this is the same call.)
 * WAITS: no.
 */
void player_object_mark_on(unsigned slot)
{
    g.objects[slot].sprite_attr |= OBJECT_MARK;
}

/*
 * @routine 01BD:3EC RichterObjectMarkOff
 * WHAT IT DOES: Clears bit 4 of an object's sprite attribute.
 * WAITS: no.
 */
void player_object_mark_off(unsigned slot)
{
    g.objects[slot].sprite_attr &= (uint8_t)~OBJECT_MARK;
}

/*
 * @routine 01BD:401 RichterObjectTake2FE8
 * WHAT IT DOES: Gives an object Richter's sprite flip, doubled.
 * WAITS: no.
 */
void player_object_take_flip(unsigned slot)
{
    g.objects[slot].sprite_flip = (uint8_t)(richter()->sprite_flip << 1);
}

/*
 * @routine 01BD:3F8 RichterObjectFromPlayer
 * WHAT IT DOES: Gives an object Richter's facing and his sprite flip, doubled.
 * WAITS: no.
 */
void player_object_from_player(unsigned slot)
{
    player_object_take_flip(slot);
    g.objects[slot].facing_left = richter()->facing_left;
}

/*
 * @routine 01BD:3F5 RichterObjectMarkThenFromPlayer
 * WHAT IT DOES: Marks the object on, then gives it his facing and sprite flip.
 * WAITS: no.
 */
void player_object_mark_then_from_player(unsigned slot)
{
    player_object_mark_on(slot);
    player_object_from_player(slot);
}

/*
 * @routine 01BD:5C5 RichterObjectNextState
 * WHAT IT DOES: Moves an object on to its next state.
 * WAITS: no.
 */
void player_object_next_state(unsigned slot)
{
    g.objects[slot].state++;
}

/*
 * @routine 01BD:47C RichterObjectQuicken
 * WHAT IT DOES: Once, at its animation's step 6 and while the whip has struck, makes an object's frame last 4 longer and
 * Richter's one frame shorter than that. The object's work_g marks it done.
 * WAITS: no.
 */
void player_object_quicken(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->work_g != 0)
        return;
    if (ANIMATION_AT(o) != QUICKEN_STEP)
        return;
    if (g.whip_struck == 0)
        return;
    ANIMATION_TIMER(o) = (uint8_t)(ANIMATION_TIMER(o) + QUICKEN_BY);
    ANIMATION_TIMER(richter()) = (uint8_t)(ANIMATION_TIMER(o) - 1);
    o->work_g++;
}

/*
 * @routine 01BD:49F RichterObjectFlash
 * WHAT IT DOES: While an object is charged (work_f), shows the flashing form of its frame, if it is one of the four that have
 * one (frames $07, $0E, $15, $1C become $8E to $91), with its sprite attribute for the flash: the flash flags by work_d less
 * $0E, with bit 7.
 * WAITS: no.
 */
void player_object_flash(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned i;

    if (o->work_f == 0)
        return;
    for (i = 0; i < sizeof flash_frames; i++) {
        if (o->frame != flash_frames[i])
            continue;
        o->frame = (uint8_t)(FLASH_FRAME_FIRST + i);
        o->sprite_attr = (uint8_t)(player_table8(PT_FLASH_FLAGS, (uint8_t)(o->work_d - CHARGE_FLASH_FIRST)) | FLASH_BIT);
        return;
    }
}

/*
 * @routine 01BD:4D1 RichterObjectCharge
 * WHAT IT DOES: Charges an object (work_f becomes 1) from its count (work_d) of $0C on, the first time the way it faces is
 * newly pressed on the pad.
 * WAITS: no.
 */
void player_object_charge(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->work_d < CHARGE_FROM)
        return;
    if (o->work_f != 0)
        return;
    if ((g.pad_pressed & player_table8(PT_CHARGE_PADS, o->facing_left)) == 0)
        return;
    o->work_f++;
}

/*
 * @routine 01BE:67B RichterObjectAtPlayer
 * WHAT IT DOES: Puts an object at Richter's place plus an offset, signed, the X offset turned round when the object faces
 * left.
 * WAITS: no.
 */
void player_object_at_player(unsigned slot, int8_t across, int8_t down)
{
    int16_t x_offset = across;

    if (g.objects[slot].facing_left != 0)
        x_offset = (int16_t)-x_offset;
    player_object_set_x(slot, (uint16_t)(player_object_x(PLAYER_SLOT) + (uint16_t)x_offset));
    player_object_set_y(slot, (uint16_t)(player_object_y(PLAYER_SLOT) + (uint16_t)(int16_t)down));
}

/*
 * @routine 01BE:6BE RichterObjectAtPlayerPlace
 * WHAT IT DOES: Puts an object exactly where Richter is.
 * WAITS: no.
 */
void player_object_at_player_place(unsigned slot)
{
    player_object_to_point(slot, player_object_x(PLAYER_SLOT), player_object_y(PLAYER_SLOT));
}

/*
 * @routine 01BE:6D2 RichterObjectToPoint
 * WHAT IT DOES: Puts an object at a point.
 * WAITS: no.
 */
void player_object_to_point(unsigned slot, uint16_t x, uint16_t y)
{
    player_object_set_x(slot, x);
    player_object_set_y(slot, y);
}

/*
 * @routine 01BD:00C RichterObjectAddXLow
 * @routine 01BD:014 RichterObjectAddXHigh
 * WHAT IT DOES: Moves an object's X position by a 16-bit amount (the low byte, then the high byte with the carry).
 * WAITS: no.
 */
void player_object_add_x(unsigned slot, uint16_t amount)
{
    player_object_set_x(slot, (uint16_t)(player_object_x(slot) + amount));
}

/*
 * @routine 01BD:1CF RichterObjectFall
 * @routine 01BD:1E0 RichterObjectFallSlow
 * @routine 01BD:1D5 RichterObjectSetFall
 * WHAT IT DOES: Pulls an object down: its Y speed grows by `pull` (6 for the plain fall, 3 for the slow one, the carry going
 * into the speed's high byte).
 * WAITS: no.
 */
void player_object_fall(unsigned slot, uint8_t pull)
{
    Object *o = &g.objects[slot];
    uint16_t speed = (uint16_t)(o->vy_hi << 8 | o->vy_lo);

    player_object_set_vy(slot, (uint16_t)(speed + pull));
}

/*
 * @routine 01BD:637 RichterObjectFallCapped
 * WHAT IT DOES: Pulls an object down by `pull` and holds its Y speed at $0700.
 * WAITS: no.
 */
void player_object_fall_capped(unsigned slot, uint8_t pull)
{
    Object *o = &g.objects[slot];

    player_object_fall(slot, pull);
    if (!(o->vy_hi & 0x80) && o->vy_hi >= FALL_LIMIT) {
        o->vy_hi = FALL_LIMIT;
        o->vy_lo = 0;
    }
}

/*
 * @routine 01BC:7FC RichterObjectStopX
 * WHAT IT DOES: Stops an object along X.
 * WAITS: no.
 */
void player_object_stop_x(unsigned slot)
{
    g.objects[slot].vx_lo = 0;
    g.objects[slot].vx_hi = 0;
}

/*
 * @routine 01BD:005 RichterObjectStopY
 * WHAT IT DOES: Stops an object along Y.
 * WAITS: no.
 */
void player_object_stop_y(unsigned slot)
{
    g.objects[slot].vy_lo = 0;
    g.objects[slot].vy_hi = 0;
}

/*
 * @routine 01BD:003 RichterObjectStop
 * WHAT IT DOES: Stops an object along X and Y.
 * WAITS: no.
 */
void player_object_stop(unsigned slot)
{
    player_object_stop_x(slot);
    player_object_stop_y(slot);
}

/*
 * @routine 01C0:51B RichterObjectHitboxOff
 * WHAT IT DOES: Takes an object's hitbox away.
 * WAITS: no.
 */
void player_object_hitbox_off(unsigned slot)
{
    g.objects[slot].hitbox_on = 0;
}

/*
 * @routine 01C0:52A RichterObjectHitboxFrom
 * WHAT IT DOES: Gives an object hitbox number `hitbox` of the table of object hitboxes (four bytes each: the centre's X and Y
 * offsets, the half width and the half height). The number is multiplied by four in a byte, so one past 63 wraps.
 * WAITS: no.
 */
void player_object_hitbox_from(unsigned slot, uint8_t hitbox)
{
    Object *o = &g.objects[slot];
    unsigned entry = (uint8_t)(hitbox << 2);

    o->hitbox_dx = player_table8(PT_OBJECT_HITBOXES, entry);
    o->hitbox_dy = player_table8(PT_OBJECT_HITBOXES, entry + 1);
    o->hitbox_half_w = player_table8(PT_OBJECT_HITBOXES, entry + 2);
    o->hitbox_half_h = player_table8(PT_OBJECT_HITBOXES, entry + 3);
}

/*
 * @routine 01C0:524 RichterObjectHitboxByFrame
 * WHAT IT DOES: Gives an object the hitbox of the frame it shows, or none when the frame has none (hitbox number 0).
 * WAITS: no.
 */
void player_object_hitbox_by_frame(unsigned slot)
{
    uint8_t hitbox = player_table8(PT_FRAME_HITBOXES, g.objects[slot].frame);

    if (hitbox == 0)
        player_object_hitbox_off(slot);
    else
        player_object_hitbox_from(slot, hitbox);
}

/*
 * @routine 01C0:51F RichterObjectHitboxOn
 * WHAT IT DOES: Marks an object as having a hitbox and gives it its frame's (taking it away again when the frame has none).
 * WAITS: no.
 */
void player_object_hitbox_on(unsigned slot)
{
    g.objects[slot].hitbox_on = 1;
    player_object_hitbox_by_frame(slot);
}

/*
 * @routine 01BE:673 RichterObjectApplyVelocity
 * WHAT IT DOES: Moves the object in `slot` by its speed, Y then X.
 * WAITS: no.
 */
void player_object_move_by_velocity(unsigned slot)
{
    object_apply_velocity_y(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 01BE:673 RichterObjectApplyVelocity (the overlay's $A01E, as the stage's flow calls it)
 * WHAT IT DOES: Moves Richter himself (slot 0) by his speed, Y then X.
 * WAITS: no.
 */
void player_object_apply_velocity(void)
{
    player_object_move_by_velocity(PLAYER_SLOT);
}

/*
 * @routine 01BE:63D RichterObjectScrollAndMove
 * WHAT IT DOES: Moves an object against the scroll (unless the camera is in mode $17, which holds still), then by its own
 * speed. The scroll's speed along each axis is negated as a byte and added with its sign.
 * WAITS: no.
 */
void player_object_scroll_and_move(unsigned slot)
{
    if (g.camera_mode != CAMERA_HOLDS_STILL) {
        uint8_t step_x = (uint8_t)-g.speed_x[0];
        uint8_t step_y = (uint8_t)-g.speed_y[0];

        player_object_add_x(slot, (uint16_t)(int16_t)(int8_t)step_x);
        player_object_set_y(slot, (uint16_t)(player_object_y(slot) + (uint16_t)(int16_t)(int8_t)step_y));
    }
    player_object_move_by_velocity(slot);
}

/*
 * @routine 01BE:3CC RichterObjectProbe
 * WHAT IT DOES: Reads the stage's terrain at a point offset from an object (`across` along X, `down` along Y, both 16-bit);
 * a point past the bottom of the first screen down (a carry out of the Y low byte) reads as nothing. The depth comes back as
 * the tile read leaves it, or for a point past the bottom the Y low byte of the sum.
 * WAITS: no.
 */
uint8_t player_object_probe(unsigned slot, uint16_t across, uint16_t down, uint8_t *depth)
{
    Object *o = &g.objects[slot];
    unsigned low = (unsigned)o->y_lo + (down & 0xFF);
    TerrainPoint point;

    *depth = (uint8_t)low;
    if (low > 0xFF)
        return 0;
    point = stage_tile_read((uint16_t)(player_object_x(slot) + across),
                            (uint16_t)((uint8_t)(o->y_hi + (down >> 8)) << 8 | (uint8_t)low));
    *depth = point.down;
    return point.answer;
}

/*
 * @routine 01BE:3BE RichterObjectProbeBelow
 * WHAT IT DOES: Probes straight below an object by `below` pixels; keeps the tile attribute's bits 0, 4 and 5 (solid under,
 * the step, the marked floor).
 * WAITS: no.
 */
uint8_t player_object_probe_below(unsigned slot, uint8_t below, uint8_t *depth)
{
    return (uint8_t)(player_object_probe(slot, 0, below, depth) & 0x31);
}

/*
 * @routine 01BE:428 RichterObjectHitAndMove
 * WHAT IT DOES: Gives an object its hitbox, then moves it with the scroll.
 * WAITS: no.
 */
void player_object_hit_and_move(unsigned slot)
{
    player_object_hitbox_on(slot);
    player_object_scroll_and_move(slot);
}

/*
 * @routine 01BE:6E7 RichterAngleToObject
 * WHAT IT DOES: The angle from one object to another, from the differences of their positions.
 * WAITS: no.
 */
uint8_t player_angle_to_object(unsigned slot, unsigned target)
{
    return angle_between(player_object_x(slot), player_object_y(slot), player_object_x(target), player_object_y(target));
}

/* The entry of the step in play: how long, then which frame; a first byte of $FE starts the list over. False at the end mark. */
static bool read_entry(Object *o)
{
    for (;;) {
        const uint8_t *list = player_object_animation_list(ANIMATION(o));
        unsigned at = 2u * ANIMATION_AT(o);
        uint8_t time = list[at];

        ANIMATION_TIMER(o) = time;
        if (time == ANIMATION_STOPPED)
            return false;
        if (time != ANIMATION_LOOPS) {
            o->frame = list[at + 1];
            return true;
        }
        ANIMATION_AT(o) = 0;
    }
}

/*
 * @routine 01C0:284 RichterObjectAnimationList
 * @routine 01C0:263 RichterObjectSetAnimation
 * WHAT IT DOES: Starts an object's animation from its first step (the list is found by the animation's number).
 * WAITS: no.
 */
void player_object_animation_set(unsigned slot, uint8_t animation)
{
    Object *o = &g.objects[slot];

    ANIMATION(o) = animation;
    ANIMATION_AT(o) = 0;
    read_entry(o);
}

/* One step of an object's animation. Gives the frame now shown, or 0 once the animation has stopped (the record leaves the
   frame in the processor's zero flag, which RichterObjectAnimationWait reads). */
static uint8_t step_animation(Object *o)
{
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        return 0;
    if (--ANIMATION_TIMER(o) == 0) {
        ANIMATION_AT(o)++;
        if (!read_entry(o))
            return 0;
    } else {
        o->frame = player_object_animation_list(ANIMATION(o))[2u * ANIMATION_AT(o) + 1];
    }
    return o->frame;
}

/*
 * @routine 01C0:251 RichterObjectAnimationTick
 * WHAT IT DOES: Counts down an object's frame on show; at zero moves to the next step of its list. A timer of $FF means its
 * animation has stopped.
 * WAITS: no.
 */
void player_object_animation_tick(unsigned slot)
{
    step_animation(&g.objects[slot]);
}

/*
 * @routine 01C0:248 RichterObjectAnimationRunning
 * WHAT IT DOES: Steps an object's animation; says whether it has ended (the timer is $FF).
 * WAITS: no.
 */
bool player_object_animation_ended_after_tick(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_animation(o);
    return ANIMATION_TIMER(o) == ANIMATION_STOPPED;
}

/*
 * @routine 01C0:240 RichterObjectAnimationWait
 * WHAT IT DOES: Steps an object's animation. When it has ended, or shows frame 0, it says so and the routine that called it
 * goes on; until then it says not, and that routine returns at once: the original dropped its caller's return address, so the
 * caller's own work waited for the end.
 * WAITS: no.
 */
bool player_object_animation_wait(unsigned slot)
{
    return step_animation(&g.objects[slot]) == 0;
}

/*
 * @routine 01BD:5BD RichterObjectStartAnimation
 * WHAT IT DOES: Starts an object's animation, gives it sprite set 1, and moves it to its next state.
 * WAITS: no.
 */
void player_object_start_animation(unsigned slot, uint8_t animation)
{
    player_object_animation_set(slot, animation);
    g.objects[slot].sprite_set = SPRITE_SET_PLAYER_OBJECTS;
    player_object_next_state(slot);
}

/*
 * @routine 01BD:409 RichterObjectSlot
 * @routine 01C0:23D RichterObjectSlotLast
 * WHAT IT DOES: The handler of a slot with no object, and of kind $15, which no object has: nothing. (The original's reads the
 * slot being run into a register; no caller uses it.)
 * WAITS: no.
 */
void player_object_empty(unsigned slot)
{
    (void)slot;
}
