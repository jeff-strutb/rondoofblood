/*
 * player_object_util.c: what every object of Richter's does: takes his facing and place, is marked, falls, moves with the
 * scroll, has a hitbox, steps through an animation list, and reads the stage's tiles around it.
 *
 * An animation of these objects is a list of pairs (frames to show, frame) in the overlay (data/player_object_tables.h); the
 * pair's first byte is $FF to stop the animation and $FE to start the list over. The object keeps the animation in play
 * (animation), the step in its list, and the frames left on the step (hurt_timer), as Richter himself does (player_input.c).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "math/math.h"
#include "player/player_objects_internal.h"
#include "system/fault.h"

enum {
    ANIMATION_STOPPED = 0xFF,
    ANIMATION_LOOPS = 0xFE,
    CAMERA_HOLDS_STILL = 0x17,          /* the camera mode in which the scroll does not move the objects */
    FALL_LIMIT_SPEED = 0x0700,          /* the Y speed a fall is held at (8.8) */
    CHARGE_FROM = 0x0C,                 /* the count from which a thrown whip can be charged */
    CHARGE_FLASH_FIRST = 0x0E,          /* the count from which a charged object flashes */
    FLASH_FRAME_FIRST = 0x8E,           /* the first of the four flashing frames */
    FLASH_BIT = 0x80,
    QUICKEN_STEP = 6, QUICKEN_BY = 4,
    FIRST_SCREEN_LAST_ROW = 0xFF        /* the last row of the first screen down; the Y low byte's add carrying is past it */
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
 * Richter's one frame shorter than that. The object's QUICKENED marks it done.
 * WAITS: no.
 */
void player_object_quicken(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (QUICKENED(o) != 0)
        return;
    if (ANIMATION_AT(o) != QUICKEN_STEP)
        return;
    if (g.whip_struck == 0)
        return;
    /* RichterObjectQuicken: byte adds of the original on the frame counts (a step's count and the one after it, far below $FF) */
    ANIMATION_TIMER(o) = (uint8_t)(ANIMATION_TIMER(o) + QUICKEN_BY);
    ANIMATION_TIMER(richter()) = (uint8_t)(ANIMATION_TIMER(o) - 1);
    QUICKENED(o)++;
}

/*
 * @routine 01BD:49F RichterObjectFlash
 * WHAT IT DOES: While an object is charged (CHARGED), shows the flashing form of its frame, if it is one of the four that have
 * one (frames $07, $0E, $15, $1C become $8E to $91), with its sprite attribute for the flash: the flash flags by OUT_COUNT less
 * $0E, with bit 7.
 * WAITS: no.
 */
void player_object_flash(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned i;

    if (CHARGED(o) == 0)
        return;
    for (i = 0; i < sizeof flash_frames; i++) {
        if (o->frame != flash_frames[i])
            continue;
        o->frame = (uint8_t)(FLASH_FRAME_FIRST + i);
        o->sprite_attr = (uint8_t)(player_flash_flags((uint8_t)(OUT_COUNT(o) - CHARGE_FLASH_FIRST)) | FLASH_BIT);
        return;
    }
}

/*
 * @routine 01BD:4D1 RichterObjectCharge
 * WHAT IT DOES: Charges an object (CHARGED becomes 1) from its count (OUT_COUNT) of $0C on, the first time the way it faces is
 * newly pressed on the pad.
 * WAITS: no.
 */
void player_object_charge(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (OUT_COUNT(o) < CHARGE_FROM)
        return;
    if (CHARGED(o) != 0)
        return;
    if ((g.pad_pressed & player_charge_pad(o->facing_left)) == 0)
        return;
    CHARGED(o)++;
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
 * WHAT IT DOES: Moves an object's X position by a 16-bit amount (the original added the low byte, then the high byte with the
 * carry: one add of the 16-bit pixel position).
 * WAITS: no.
 */
void player_object_add_x(unsigned slot, int16_t amount)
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

    o->vy = (int16_t)(o->vy + pull);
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
    if (o->vy >= FALL_LIMIT_SPEED)      /* RichterObjectFallCapped: a speed whose high byte is 7 or more and not negative is held at $0700 */
        o->vy = FALL_LIMIT_SPEED;
}

/*
 * @routine 01BC:7FC RichterObjectStopX
 * WHAT IT DOES: Stops an object along X.
 * WAITS: no.
 */
void player_object_stop_x(unsigned slot)
{
    g.objects[slot].vx = 0;
}

/*
 * @routine 01BD:005 RichterObjectStopY
 * WHAT IT DOES: Stops an object along Y.
 * WAITS: no.
 */
void player_object_stop_y(unsigned slot)
{
    g.objects[slot].vy = 0;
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
    PlayerHitbox box = player_object_hitbox_record(hitbox);     /* the number counts in six bits: four times it, in a byte, was the index */

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 01C0:524 RichterObjectHitboxByFrame
 * WHAT IT DOES: Gives an object the hitbox of the frame it shows, or none when the frame has none (hitbox number 0).
 * WAITS: no.
 */
void player_object_hitbox_by_frame(unsigned slot)
{
    uint8_t hitbox = player_frame_hitbox(g.objects[slot].frame);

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

        player_object_add_x(slot, (int8_t)step_x);
        player_object_set_y(slot, (uint16_t)(player_object_y(slot) + (uint16_t)(int16_t)(int8_t)step_y));
    }
    player_object_move_by_velocity(slot);
}

/*
 * @routine 01BE:3CC RichterObjectProbe
 * WHAT IT DOES: Reads the stage's terrain at a point offset from an object (`across` along X, `down` along Y, both signed 16-bit);
 * a point past the bottom of the first screen down (a carry out of the Y low byte) reads as nothing. The depth comes back as
 * the tile read leaves it, or for a point past the bottom the Y low byte of the sum.
 * WAITS: no.
 */
uint8_t player_object_probe(unsigned slot, int16_t across, int16_t down, uint8_t *depth)
{
    Object *o = &g.objects[slot];
    unsigned low = (unsigned)object_px_y_in_screen(o) + (uint8_t)down;
    TerrainPoint point;

    *depth = (uint8_t)low;
    if (low > FIRST_SCREEN_LAST_ROW)    /* RichterObjectProbe: the add of the offset's low byte to OBJ_Y_LO carried: the answer is 0 */
        return 0;
    /* The original adds the offset's high byte to OBJ_Y_HI without the low add's carry (richter_objects.c RichterObjectProbe); with no
       carry out of the low byte (just checked) that is the whole 16-bit add of the pixel position and the offset. X is the 16-bit add
       (the low bytes' carry into the high byte). */
    point = stage_tile_read((uint16_t)(player_object_x(slot) + across), (uint16_t)(object_px_y(o) + down));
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

/* The entry of the step in play: how long, then which frame; a hold of $FE starts the list over. False at the end mark. */
static bool read_entry(Object *o)
{
    for (;;) {
        PlayerAnimStep step = player_animation_step(player_object_animation_list(o->animation), ANIMATION_AT(o));

        ANIMATION_TIMER(o) = step.hold;
        if (step.hold == ANIMATION_STOPPED)
            return false;
        if (step.hold != ANIMATION_LOOPS) {
            o->frame = step.frame;
            return true;
        }
        /* a list is started over at its first step; a list whose first step is the loop mark would start over for ever (the original
           would too): it is a fault, and taken as the end mark */
        if (ANIMATION_AT(o) == 0) {
            fault("read_entry", "animation starting with the loop mark", o->animation, 0);
            return false;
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

    o->animation = animation;
    ANIMATION_AT(o) = 0;
    read_entry(o);
}

/* One step of an object's animation. True when the record's zero flag is set at its end: the animation has stopped or the frame
   now shown is 0 (RichterObjectAnimationWait reads that flag). */
static bool step_animation(Object *o)
{
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        return true;
    if (--ANIMATION_TIMER(o) == 0) {
        ANIMATION_AT(o)++;
        if (!read_entry(o))
            return true;
    } else {
        o->frame = player_animation_step(player_object_animation_list(o->animation), ANIMATION_AT(o)).frame;
    }
    return o->frame == 0;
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
    return step_animation(&g.objects[slot]);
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
