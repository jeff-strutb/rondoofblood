/*
 * maria_objects_kind15.c: Maria's flying objects of kinds 16, 22 and 15. Kinds 15 and 16 fly along an angle at a speed (the
 * object's swoop speed and fly angle), which maria_object_fly_along turns into their velocity each frame; both start at her
 * frame $51 and are emptied when she is hit. Kind 15 starts in slot 5 with three more of its kind in slots 6 to 8, rides, can
 * be steered up and down by the pad, and rains pieces of kind 11.
 *
 * Kind 16's and kind 15's states are numbered by what the object's state byte holds, in the order of the original's tables of
 * handlers: kind 16 start, fly, wait, drift, circle; kind 15 start, fly, swoop, ride, spawn, rain.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_kinds_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "player/maria_objects_kind15.h"
#include "system/channels.h"
#include "system/state.h"

/* ---- the object's columns by their use on these kinds ---- */
#define SWOOP_SPEED_LO(o) ((o)->work_f)         /* OBJ_SWOOP_SPEED_LO: the speed's low byte along its angle */
#define SWOOP_SPEED_HI(o) ((o)->work_g)         /* OBJ_SWOOP_SPEED_HI: the speed's high byte */
#define FLY_ANGLE(o) ((o)->work_d)              /* OBJ_FLY_ANGLE: the angle its velocity is set along */
#define RAIN_COUNT(o) ((o)->work_i)             /* OBJ_RAIN_COUNT: the pieces of kind 11 it has dropped */
#define HIT_BY_SLOT(o) ((o)->work_o)            /* OBJ_HIT_BY_SLOT: the slot of the object whose hit test found it */
/* A kind's timer is OBJ_HURT_TIMER (kinds 16 and 15's own timer) or OBJ_ANIM_TIMER; a kind that starts an animation uses
   hurt_timer for the animation's step as well, as the record does. */
#define TIMER(o) ((o)->hurt_timer)

enum {
    PLAYER_SLOT_OBJECT = 0, PLAYER_STATE_HURT = 9, PLAYER_FRAME_START = 0x51, SLOT_FIRST = 5,
    SPRITE_SET_MARIA_OBJECTS = 1, SCRIPT_SLOT_EFFECTS = 3, SCRIPT_EVERY_MASK = 0x1F,
    KIND16_HALF = 0x40, KIND16_WORK_N = 0x0E, KIND16_PLACE_Y_LO = 0xA3, KIND16_PLACE_X_LO = 0xC4, KIND16_PLACE_X_HI = 0xFF,
    KIND16_FRAME = 0x28, KIND16_SPEED_HI = 3, KIND16_ANGLE = 0x24, KIND16_START_TIMER = 0x44, KIND16_FLY_TIMER = 0x10,
    KIND16_ENTRY_VY = 0x0D, KIND16_ENTRY_VX = 0x0E, KIND16_WAIT_TIMER = 8, KIND22 = 0x16, KIND16_DRIFT_TIMER = 0xD0,
    FLY_RESET_SPEED_LO = 0x40, KIND16_CIRCLE_AT = 0x30, KIND16_CIRCLE_ANGLE = 0x38, KIND16_SCRIPT = 2,
    KIND22_HALF = 0x60, KIND22_WORK_N = 0x0D, KIND22_FRAME = 0x29, KIND22_SPEED_ADD = 0x18, KIND22_SOUND = 0x37,
    KIND15 = 0x0F, KIND15_START_HALF = 0x20, KIND15_WORK_N = 0x0E, KIND15_FRAME = 0x26, KIND15_START_TIMER = 0x7F,
    KIND15_SCRIPT = 1, KIND15_SOUND = 0x46, KIND15_ANIM_TIMER = 0x40, KIND15_ANIMATION = 0x12, KIND15_FLY_HALF_H = 0x10,
    KIND15_FLY_HALF_W = 0x18, KIND15_SWOOP_VX_HI = 8, KIND15_SWOOP_FRAME = 0x27, KIND15_SWOOP_SOUND = 0x1E,
    KIND15_RIDE_WAIT = 4, HITBOX_STRIKING = 2, KIND15_RIDE_ADD = 0x80, KIND15_EDGE_RIGHT = 0x40, KIND15_EDGE_LEFT = 0xC0,
    KIND15_RAIN_TIMER = 0x80, KIND15_RAIN_EVERY_MASK = 7, KIND15_RAIN_FIRST_SLOT = 6, KIND15_RAIN_SLOT_END = 0x10,
    KIND15_FIRST_FOLLOWER = 6, KIND15_FOLLOWERS = 3, KIND11 = 0x0B, KIND15_RAIN_SOUND = 0x15, PAD_STEER_UP = 0x10,
    PAD_STEER_UP_DOWN = 0x50
};

/*
 * @routine 01E3:6B3 MariaObjectFlyReset
 * WHAT IT DOES: Stops an object and sets it flying slowly at angle 0 (speed $0040), then moves it to its next state.
 * WAITS: no.
 */
static void fly_reset(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_stop(slot);
    SWOOP_SPEED_LO(o) = FLY_RESET_SPEED_LO;
    SWOOP_SPEED_HI(o) = 0;
    FLY_ANGLE(o) = 0;
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:6C6 MariaObjectFlyAlong
 * WHAT IT DOES: Moves an object along its angle at its speed: its velocity is the speed (swoop speed high and low) along its
 * fly angle, then it is moved by that velocity.
 * WAITS: no.
 */
static void fly_along(unsigned slot)
{
    Object *o = &g.objects[slot];
    AngleVelocity v = velocity_from_angle(FLY_ANGLE(o), (uint16_t)(SWOOP_SPEED_HI(o) << 8 | SWOOP_SPEED_LO(o)));

    o->vx_hi = (uint8_t)(v.x >> 8);
    o->vx_lo = (uint8_t)v.x;
    o->vy_hi = (uint8_t)(v.y >> 8);
    o->vy_lo = (uint8_t)v.y;
    maria_object_move_by_velocity(slot);
}

/*
 * @routine 01E3:60D MariaKind16Clear
 * @routine 01E3:610 MariaKind16Start
 * WHAT IT DOES: Kind 16's state 0: emptied when she is hit; at her frame $51 it takes a hitbox $80 square, live, work_n $0E,
 * the place ($FFC4, Y low $A3: left of the screen, Y high as it was), sprite set 1, frame $28, its mark, speed $0300 at angle
 * $24, timer $44, and its next state.
 * WAITS: no.
 */
static void kind16_start(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[PLAYER_SLOT_OBJECT].state == PLAYER_STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (g.objects[PLAYER_SLOT_OBJECT].frame != PLAYER_FRAME_START)
        return;
    o->hitbox_half_h = KIND16_HALF;
    o->hitbox_half_w = KIND16_HALF;
    o->hitbox_on = 1;
    o->work_n = KIND16_WORK_N;
    o->y_lo = KIND16_PLACE_Y_LO;
    o->x_lo = KIND16_PLACE_X_LO;
    o->x_hi = KIND16_PLACE_X_HI;
    o->sprite_set = SPRITE_SET_MARIA_OBJECTS;
    o->frame = KIND16_FRAME;
    maria_object_mark_on(slot);
    SWOOP_SPEED_LO(o) = 0;
    SWOOP_SPEED_HI(o) = KIND16_SPEED_HI;
    FLY_ANGLE(o) = KIND16_ANGLE;
    TIMER(o) = KIND16_START_TIMER;
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:666 MariaKind16Fly
 * WHAT IT DOES: Kind 16's state 1: flies along its angle, turning by two a frame (the angle counts down); when its timer runs
 * out it stops, the timer becomes $10, and it goes to its next state.
 * WAITS: no.
 */
static void kind16_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    fly_along(slot);
    FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) - 2);
    if (--TIMER(o) != 0)
        return;
    TIMER(o) = KIND16_FLY_TIMER;
    maria_object_stop(slot);
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:682 MariaKind16Wait
 * WHAT IT DOES: Kind 16's state 2: waits out its timer; then the Y and X speeds of entries $0D and $0E of Maria's speed tables,
 * turned the way it faces, the timer 8, and its next state.
 * WAITS: no.
 */
static void kind16_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--TIMER(o) != 0)
        return;
    maria_set_velocity_y_from_table(slot, KIND16_ENTRY_VY);
    maria_set_velocity_x_from_table(slot, KIND16_ENTRY_VX);
    maria_object_facing_velocity(slot);
    TIMER(o) = KIND16_WAIT_TIMER;
    maria_object_next_state(slot);
}

/*
 * @routine 01E3:69E MariaKind16Drift
 * WHAT IT DOES: Kind 16's state 3: moves by its velocity; when its timer runs out, slot 6 becomes an object of kind 22, the
 * timer $D0, and it flies again slowly (fly_reset: stopped, speed $0040 at angle 0, next state).
 * WAITS: no.
 */
static void kind16_drift(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    if (--TIMER(o) != 0)
        return;
    g.objects[SLOT_FIRST + 1].kind = KIND22;
    TIMER(o) = KIND16_DRIFT_TIMER;
    fly_reset(slot);
}

/*
 * @routine 01E3:6D9 MariaKind16Circle
 * WHAT IT DOES: Kind 16's state 4: flies along its angle, turning the other way by two a frame (the angle counts up); at timer
 * $30 its speed becomes $0340 at angle $38; every $20 frames script 2 starts; when the timer runs out the object and the next
 * slot are emptied.
 * WAITS: no.
 */
static void kind16_circle(unsigned slot)
{
    Object *o = &g.objects[slot];

    fly_along(slot);
    if (TIMER(o) == KIND16_CIRCLE_AT) {
        SWOOP_SPEED_LO(o) = FLY_RESET_SPEED_LO;
        SWOOP_SPEED_HI(o) = KIND16_SPEED_HI;
        FLY_ANGLE(o) = KIND16_CIRCLE_ANGLE;
    }
    FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) + 2);
    TIMER(o)--;
    if ((TIMER(o) & SCRIPT_EVERY_MASK) == 1)
        script_slot_start_sole(SCRIPT_SLOT_EFFECTS, KIND16_SCRIPT);
    if (TIMER(o) != 0)
        return;
    object_clear(slot + 1);
    object_clear(slot);
}

/*
 * @routine 01E3:5FD MariaKind16
 * WHAT IT DOES: The handler of kind 16: its state's routine (start, fly, wait, drift, circle).
 * WAITS: no.
 */
void maria_kind16(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
        kind16_start(slot);
        break;
    case 1:
        kind16_fly(slot);
        break;
    case 2:
        kind16_wait(slot);
        break;
    case 3:
        kind16_drift(slot);
        break;
    case 4:
        kind16_circle(slot);
        break;
    default:
        /* The original jumped through its table of five words by the state; the circle empties the object before a sixth
           state can be reached, so nothing runs here. */
        break;
    }
}

/*
 * @routine 01E3:71B MariaKind22
 * WHAT IT DOES: The handler of kind 22. State 0: a hitbox $C0 square, live, work_n $0D, sprite set 1, frame $29, its mark, the
 * Y and X speeds of entries $0D and $0E of Maria's speed tables turned the way it faces, and its next state. After: it moves,
 * and its Y speed grows by $0018 a frame and is its X speed too; once off the screen sideways (X high not zero) sound $37 and
 * its X and Y high bytes cleared.
 * WAITS: no.
 */
void maria_kind22(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    if (o->state == 0) {
        o->hitbox_half_h = KIND22_HALF;
        o->hitbox_half_w = KIND22_HALF;
        o->hitbox_on = 1;
        o->work_n = KIND22_WORK_N;
        o->sprite_set = SPRITE_SET_MARIA_OBJECTS;
        o->frame = KIND22_FRAME;
        maria_object_mark_on(slot);
        maria_set_velocity_y_from_table(slot, KIND16_ENTRY_VY);
        maria_set_velocity_x_from_table(slot, KIND16_ENTRY_VX);
        maria_object_facing_velocity(slot);
        maria_object_next_state(slot);
        return;
    }
    maria_object_move_by_velocity(slot);
    speed = (uint16_t)((o->vy_hi << 8 | o->vy_lo) + KIND22_SPEED_ADD);
    o->vy_hi = (uint8_t)(speed >> 8);
    o->vy_lo = (uint8_t)speed;
    o->vx_hi = o->vy_hi;
    o->vx_lo = o->vy_lo;
    if (o->x_hi == 0)
        return;
    sound_play(KIND22_SOUND);
    o->x_hi = 0;
    o->y_hi = 0;
}

/*
 * @routine 01E3:78F MariaKind15Clear
 * @routine 01E3:792 MariaKind15Start
 * WHAT IT DOES: Kind 15's state 0: emptied when she is hit; at her frame $51, from slot 5, slots 6 to 8 become kind 15 too;
 * each takes her facing, a hitbox $40 square, live, work_n $0E, its place by slot (the places of the right-facing table, or
 * the left-facing one when it faces left; X low and Y low only) and its speeds by slot turned the way it faces, sprite set 1,
 * frame $26, timer $7F, and its next state.
 * WAITS: no.
 */
static void kind15_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index, follower;

    if (g.objects[PLAYER_SLOT_OBJECT].state == PLAYER_STATE_HURT) {
        object_clear(slot);
        return;
    }
    if (g.objects[PLAYER_SLOT_OBJECT].frame != PLAYER_FRAME_START)
        return;
    if (slot == SLOT_FIRST) {
        for (follower = KIND15_FIRST_FOLLOWER; follower < KIND15_FIRST_FOLLOWER + KIND15_FOLLOWERS; follower++)
            g.objects[follower].kind = KIND15;
    }
    o->facing_left = g.objects[PLAYER_SLOT_OBJECT].facing_left;
    o->hitbox_half_h = KIND15_START_HALF;
    o->hitbox_half_w = KIND15_START_HALF;
    o->hitbox_on = 1;
    o->work_n = KIND15_WORK_N;
    index = 2u * (unsigned)(uint8_t)(slot - SLOT_FIRST);
    if (o->facing_left != 0) {
        o->x_lo = maria_kinds_table8(MKT_KIND15_START_PLACES_LEFT, index);
        o->y_lo = maria_kinds_table8(MKT_KIND15_START_PLACES_LEFT, index + 1);
    } else {
        o->x_lo = maria_kinds_table8(MKT_KIND15_START_PLACES, index);
        o->y_lo = maria_kinds_table8(MKT_KIND15_START_PLACES, index + 1);
    }
    index = slot - SLOT_FIRST;
    o->vx_hi = (uint8_t)(maria_kinds_table16(MKT_KIND15_START_SPEEDS_X, index) >> 8);
    o->vx_lo = (uint8_t)maria_kinds_table16(MKT_KIND15_START_SPEEDS_X, index);
    o->vy_hi = (uint8_t)(maria_kinds_table16(MKT_KIND15_START_SPEEDS_Y, index) >> 8);
    o->vy_lo = (uint8_t)maria_kinds_table16(MKT_KIND15_START_SPEEDS_Y, index);
    maria_object_facing_velocity(slot);
    o->sprite_set = SPRITE_SET_MARIA_OBJECTS;
    o->frame = KIND15_FRAME;
    TIMER(o) = KIND15_START_TIMER;
    maria_object_next_state(slot);
}

/*
 * @routine 01E4:017 MariaKind15Fly
 * WHAT IT DOES: Kind 15's state 1: moves and keeps its mark; every $20 frames script 1 and sound $46; when its timer runs out,
 * its animation timer is $40, animation $12 starts, and it flies again slowly (fly_reset); outside slot 5 it then shows
 * nothing (frame 0) and its hitbox is off. Its hitbox is $20 high, $30 wide (half sizes $10 and $18).
 * WAITS: no.
 */
static void kind15_fly(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    maria_object_mark_on(slot);
    if ((TIMER(o) & SCRIPT_EVERY_MASK) == 1) {
        script_slot_start_sole(SCRIPT_SLOT_EFFECTS, KIND15_SCRIPT);
        sound_play(KIND15_SOUND);
    }
    if (--TIMER(o) == 0) {
        o->anim_timer = KIND15_ANIM_TIMER;
        maria_object_set_animation(slot, KIND15_ANIMATION);
        fly_reset(slot);
        if (slot != SLOT_FIRST) {
            o->frame = 0;
            o->hitbox_on = 0;
        }
    }
    o->hitbox_half_h = KIND15_FLY_HALF_H;
    o->hitbox_half_w = KIND15_FLY_HALF_W;
}

/*
 * @routine 01E4:059 MariaKind15Swoop
 * WHAT IT DOES: Kind 15's state 2: slot 5 drops its mark and runs its animation; it flies along its angle, turning by two a
 * frame (the angle counts down); when its animation timer runs out, that timer is set by slot (the slot less 5), it stops, its
 * X speed is $08xx the way it faces, script 1 starts, frame $27, no hitter, sound $1E, and its next state.
 * WAITS: no.
 */
static void kind15_swoop(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (slot == SLOT_FIRST) {
        maria_object_mark_off(slot);
        maria_object_animation_tick(slot);
    }
    fly_along(slot);
    FLY_ANGLE(o) = (uint8_t)(FLY_ANGLE(o) - 2);
    if (--o->anim_timer != 0)
        return;
    o->anim_timer = (uint8_t)(slot - SLOT_FIRST);
    maria_object_stop(slot);
    o->vx_hi = KIND15_SWOOP_VX_HI;
    maria_object_facing_velocity(slot);
    script_slot_start_sole(SCRIPT_SLOT_EFFECTS, KIND15_SCRIPT);
    o->frame = KIND15_SWOOP_FRAME;
    HIT_BY_SLOT(o) = 0;
    sound_play(KIND15_SWOOP_SOUND);
    maria_object_next_state(slot);
}

/*
 * @routine 01E4:0FB MariaObjectSteerByPad
 * WHAT IT DOES: With up or down held, the object's Y speed's high byte goes one less (up) or one more (down).
 * WAITS: no.
 */
static void steer_by_pad(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t pad = (uint8_t)(g.pad_held & PAD_STEER_UP_DOWN);

    if (pad == 0)
        return;
    o->vy_hi = (uint8_t)(o->vy_hi + ((pad & PAD_STEER_UP) != 0 ? 0xFF : 0x01));
}

/*
 * The ride of kind 15 (the record's code from $D8C4, which MariaKind15Ride falls on to and MariaKind15Spawn jumps into): moves
 * with the scroll, its X speed (word) up by $0080 and, facing left, by $FF00 more (the ride speeds' high byte by facing),
 * steered by the pad; emptied once it is off the screen sideways: with X high not zero, moving left (speed negative) and X low
 * under $C0, or moving right and X low from $40.
 */
static void ride_on(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed;

    maria_object_move(slot);
    speed = (uint16_t)((o->vx_hi << 8 | o->vx_lo) + KIND15_RIDE_ADD +
                       (maria_kinds_table8(MKT_KIND15_RIDE_SPEEDS_HI, o->facing_left) << 8));
    o->vx_hi = (uint8_t)(speed >> 8);
    o->vx_lo = (uint8_t)speed;
    steer_by_pad(slot);
    if (o->x_hi == 0)
        return;
    if ((o->vx_hi & 0x80) != 0) {
        if (o->x_lo < KIND15_EDGE_LEFT)
            object_clear(slot);
        return;
    }
    if (o->x_lo >= KIND15_EDGE_RIGHT)
        object_clear(slot);
}

/*
 * @routine 01E4:09B MariaKind15Ride
 * WHAT IT DOES: Kind 15's state 3: slot 5, once the object its hit found (its hit_by_slot) has a live hitbox (2 or more) and
 * health not negative, sets its animation timer to 4, stops, and goes to its next state. Otherwise, while its animation timer
 * runs it does nothing but count it down; then it rides (ride_on).
 * WAITS: no.
 */
static void kind15_ride(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *hitter;

    if (slot == SLOT_FIRST) {
        /* hit_by_slot is a slot the hit test stored, always inside the object table. */
        hitter = &g.objects[HIT_BY_SLOT(o)];
        if (hitter->hitbox_on >= HITBOX_STRIKING && (hitter->health & 0x80) == 0) {
            o->anim_timer = KIND15_RIDE_WAIT;
            maria_object_stop(slot);
            maria_object_next_state(slot);
            return;
        }
    }
    if (o->anim_timer != 0) {
        o->anim_timer--;
        return;
    }
    ride_on(slot);
}

/*
 * @routine 01E4:113 MariaKind15Spawn
 * WHAT IT DOES: Kind 15's state 4: rides until its animation timer runs out; then slots 6 to 8 are emptied, the timer is $80,
 * its mark is set, it stops, and it goes to its next state.
 * WAITS: no.
 */
static void kind15_spawn(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned follower;

    if (--o->anim_timer != 0) {
        ride_on(slot);
        return;
    }
    for (follower = KIND15_FIRST_FOLLOWER; follower < KIND15_FIRST_FOLLOWER + KIND15_FOLLOWERS; follower++)
        object_clear(follower);
    o->anim_timer = KIND15_RAIN_TIMER;
    maria_object_mark_on(slot);
    maria_object_stop(slot);
    maria_object_next_state(slot);
}

/*
 * @routine 01E4:138 MariaKind15Rain
 * WHAT IT DOES: Kind 15's state 5: moves; every eighth frame (its animation timer's low three bits clear), in the first empty
 * slot of 6 to 15, a piece of kind 11 at its own place plus the rain place picked by its count's low three bits, with sound
 * $15, and the count on; when its timer runs out it is emptied.
 * WAITS: no.
 */
static void kind15_rain(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *piece;
    unsigned n, place;
    uint16_t x, y;

    maria_object_move(slot);
    if ((o->anim_timer & KIND15_RAIN_EVERY_MASK) == 0) {
        for (n = KIND15_RAIN_FIRST_SLOT; n < KIND15_RAIN_SLOT_END; n++) {
            if (g.objects[n].kind != 0)
                continue;
            object_clear(n);
            piece = &g.objects[n];
            piece->kind = KIND11;
            place = 2u * (RAIN_COUNT(o) & 0x07);
            x = (uint16_t)(maria_kinds_table16(MKT_KIND15_RAIN_PLACES, place) + (o->x_hi << 8 | o->x_lo));
            y = (uint16_t)(maria_kinds_table16(MKT_KIND15_RAIN_PLACES, place + 1) + (o->y_hi << 8 | o->y_lo));
            piece->x_hi = (uint8_t)(x >> 8);
            piece->x_lo = (uint8_t)x;
            piece->y_hi = (uint8_t)(y >> 8);
            piece->y_lo = (uint8_t)y;
            sound_play(KIND15_RAIN_SOUND);
            RAIN_COUNT(o)++;
            break;
        }
    }
    if (--o->anim_timer == 0)
        object_clear(slot);
}

/*
 * @routine 01E3:77D MariaKind15
 * WHAT IT DOES: The handler of kind 15: its state's routine (start, fly, swoop, ride, spawn, rain).
 * WAITS: no.
 */
void maria_kind15(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
        kind15_start(slot);
        break;
    case 1:
        kind15_fly(slot);
        break;
    case 2:
        kind15_swoop(slot);
        break;
    case 3:
        kind15_ride(slot);
        break;
    case 4:
        kind15_spawn(slot);
        break;
    case 5:
        kind15_rain(slot);
        break;
    default:
        /* The original jumped through its table of six words by the state; the rain empties the object before a seventh
           state can be reached, so nothing runs here. */
        break;
    }
}
