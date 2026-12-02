/*
 * maria_e2_objects.c: what every object of Maria's does (the twins of Richter's player_object_util.c, with her tables) and the
 * helpers of her overlay that have no twin of his: an object's fall by its own pull, its move against the scroll, its speed
 * turned by the way it faces, its step by facing, the test that it is at her, and the claims of her object slots.
 *
 * Maria is object 0 of g.objects. An object is a slot of g.objects, named by an `unsigned` index. An animation of her objects is a
 * list of pairs (frames to show, frame) in her overlay (data/maria_tables.h, maria_object_animation_list); the pair's first byte is $FF to stop the
 * animation and $FE to start the list over. The object keeps the animation in play (work_a), the step in its list (scroll_band),
 * and the frames left on the step (hurt_timer), as the player does (player_internal.h's ANIMATION macros).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/maria_tables.h"
#include "player/maria_e2.h"
#include "player/player_internal.h"

enum {
    MARK_BIT = 0x10,                    /* bit 4 of an object's sprite attribute: the mark that flickers it */
    ANIMATION_STOPPED = 0xFF,
    ANIMATION_LOOPS = 0xFE,
    FALL_LIMIT = 7,                     /* the Y speed's high byte a fall is held at ($0700) */
    CAMERA_HOLDS_STILL = 0x17,          /* the camera mode in which the scroll does not move the objects */
    NEAR_ON_NEXT_SCREEN = 1,            /* an object on the second screen down counts as near at once */
    NEAR_ACROSS_HALF = 4, NEAR_ACROSS = 8,      /* within 4 either side across: (dx + 4) < 8 */
    NEAR_DOWN_HALF = 0x12, NEAR_DOWN = 0x24,    /* within $12 either side down: (dy + $12) < $24 */
    CLAIM_FIRST = 0x0B, CLAIM_END = 0x0F,       /* the slots MariaClaimSlotsB takes: $0B to $0E */
    CLAIMED_KIND = 0x18,
    REPLACED_KIND = 4, REPLACED_FIRST = 1, REPLACED_END = 3,    /* slots 1 and 2 */
    KIND_WHIP = 1, KIND_ITEM = 2                                /* the kinds that are left standing */
};

static inline uint16_t x_of(unsigned slot)
{
    return (uint16_t)(g.objects[slot].x_hi << 8 | g.objects[slot].x_lo);
}

static inline uint16_t y_of(unsigned slot)
{
    return (uint16_t)(g.objects[slot].y_hi << 8 | g.objects[slot].y_lo);
}

static inline void set_x(unsigned slot, uint16_t x)
{
    g.objects[slot].x_hi = (uint8_t)(x >> 8);
    g.objects[slot].x_lo = (uint8_t)x;
}

static inline void set_y(unsigned slot, uint16_t y)
{
    g.objects[slot].y_hi = (uint8_t)(y >> 8);
    g.objects[slot].y_lo = (uint8_t)y;
}

/*
 * @routine 01E1:37C MariaObjectMarkOn
 * WHAT IT DOES: Sets bit 4 of an object's sprite attribute.
 * WAITS: no.
 */
void maria_object_mark_on(unsigned slot)
{
    g.objects[slot].sprite_attr |= MARK_BIT;
}

/*
 * @routine 01E1:397 MariaObjectTake2FE8
 * WHAT IT DOES: Gives an object Maria's sprite flip, doubled.
 * WAITS: no.
 */
void maria_object_take2fe8(unsigned slot)
{
    g.objects[slot].sprite_flip = (uint8_t)(richter()->sprite_flip << 1);
}

/*
 * @routine 01E1:387 MariaObjectFromPlayer
 * WHAT IT DOES: Gives an object Maria's sprite flip, doubled, and her facing. (The original stores the doubled flip twice, once
 * in its own first instructions and once through MariaObjectTake2FE8; the second store is the same byte.)
 * WAITS: no.
 */
void maria_object_from_player(unsigned slot)
{
    maria_object_take2fe8(slot);
    g.objects[slot].facing_left = richter()->facing_left;
}

/*
 * @routine 01E1:703 MariaObjectSlot
 * WHAT IT DOES: The handler of a slot with no object (kind 0), and of the companions' kind 0: nothing. (The original reads the
 * slot being run into a register, which its callers pass on as the result of the run; native runs need no result.)
 * WAITS: no.
 */
void maria_object_slot(unsigned slot)
{
    (void)slot;
}

/*
 * @routine 01E1:589 MariaObjectNextState
 * WHAT IT DOES: Moves an object on to its next state.
 * WAITS: no.
 */
void maria_object_next_state(unsigned slot)
{
    g.objects[slot].state++;
}

/*
 * @routine 01E1:4EC MariaObjectAtPlayer
 * WHAT IT DOES: Puts an object at Maria's place plus an offset, signed, the X offset turned round when the object faces left.
 * (The original takes the offsets in two bytes of scratch and widens them; here they are the parameters.)
 * WAITS: no.
 */
void maria_object_at_player(unsigned slot, int8_t across, int8_t down)
{
    int16_t x_offset = across;

    if (g.objects[slot].facing_left != 0)
        x_offset = (int16_t)-x_offset;
    set_x(slot, (uint16_t)(x_of(PLAYER_SLOT) + (uint16_t)x_offset));
    set_y(slot, (uint16_t)(y_of(PLAYER_SLOT) + (uint16_t)(int16_t)down));
}

/*
 * @routine 01E1:27C MariaObjectAddXLow
 * @routine 01E1:284 MariaObjectAddXHigh
 * WHAT IT DOES: Moves an object's X position by a 16-bit amount (the low byte, then the high byte with the carry).
 * WAITS: no.
 */
void maria_object_add_x(unsigned slot, uint16_t amount)
{
    set_x(slot, (uint16_t)(x_of(slot) + amount));
}

/* ---- the animation of her objects ------------------------------------------------------------------------------------- */

/* The entry of the step in play: how long, then which frame; a first byte of $FE starts the list over. False at the end mark. */
static bool read_entry(Object *o)
{
    for (;;) {
        const uint8_t *list = maria_object_animation_list(ANIMATION(o));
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
 * @routine 01E4:5A7 MariaObjectSetAnimation
 * @routine 01E4:5C8 MariaObjectAnimationList
 * WHAT IT DOES: Starts an object's animation from its first step (the list is found by the animation's number, in the table of her
 * overlay).
 * WAITS: no.
 */
void maria_object_set_animation(unsigned slot, uint8_t animation)
{
    Object *o = &g.objects[slot];

    ANIMATION(o) = animation;
    ANIMATION_AT(o) = 0;
    read_entry(o);
}

/* One step of an object's animation; false when it has stopped. */
static bool step_animation(Object *o)
{
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        return false;
    if (--ANIMATION_TIMER(o) == 0) {
        ANIMATION_AT(o)++;
        return read_entry(o);
    }
    o->frame = maria_object_animation_list(ANIMATION(o))[2u * ANIMATION_AT(o) + 1];
    return true;
}

/*
 * @routine 01E4:595 MariaObjectAnimationTick
 * WHAT IT DOES: Counts down an object's frame on show; at zero moves to the next step of its list. A timer of $FF means its
 * animation has stopped.
 * WAITS: no.
 */
void maria_object_animation_tick(unsigned slot)
{
    step_animation(&g.objects[slot]);
}

/*
 * @routine 01E4:58C MariaObjectAnimationRunning
 * WHAT IT DOES: Steps an object's animation; says whether it has ended (the timer is $FF: the record's Z after its compare).
 * WAITS: no.
 */
bool maria_object_animation_running(unsigned slot)
{
    Object *o = &g.objects[slot];

    step_animation(o);
    return ANIMATION_TIMER(o) == ANIMATION_STOPPED;
}

/* The same function under the name the kind 2/10/23 files of area D2 use (the Richter twin's name): UNIFY with the above. */
bool maria_object_animation_ended_after_tick(unsigned slot)
{
    return maria_object_animation_running(slot);
}

/* ---- the movement of her objects -------------------------------------------------------------------------------------- */

/*
 * @routine 01E1:2CB MariaObjectFallCapped
 * WHAT IT DOES: Adds an object's own pull (its work_h, the low byte, and work_i, the high byte) to its Y speed, and holds that speed
 * at $0700: a speed of 7 and up in the high byte (not a negative one) becomes $0700.
 * WAITS: no.
 */
void maria_object_fall_capped(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed = (uint16_t)(o->vy_hi << 8 | o->vy_lo);
    uint16_t pull = (uint16_t)(o->work_i << 8 | o->work_h);

    speed = (uint16_t)(speed + pull);
    o->vy_hi = (uint8_t)(speed >> 8);
    o->vy_lo = (uint8_t)speed;
    if (!(o->vy_hi & 0x80) && o->vy_hi >= FALL_LIMIT) {
        o->vy_hi = FALL_LIMIT;
        o->vy_lo = 0;
    }
}

/*
 * @routine 01E1:328 MariaObjectAgainstScroll
 * WHAT IT DOES: Moves an object by the negative of the frame's scroll on both axes, so it stays put on the map while the screen
 * moves. Each scroll speed (g.speed_x[0], g.speed_y[0]) is negated as a byte and added with its sign.
 * WAITS: no.
 */
void maria_object_against_scroll(unsigned slot)
{
    uint8_t step_x = (uint8_t)-g.speed_x[0];
    uint8_t step_y = (uint8_t)-g.speed_y[0];

    maria_object_add_x(slot, (uint16_t)(int16_t)(int8_t)step_x);
    set_y(slot, (uint16_t)(y_of(slot) + (uint16_t)(int16_t)(int8_t)step_y));
}

/*
 * @routine 01E1:361 MariaObjectApplyVelocity
 * WHAT IT DOES: Moves an object by its speed, Y then X.
 * WAITS: no.
 */
void maria_object_move_by_velocity(unsigned slot)
{
    object_apply_velocity_y(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 01DD:01E MariaVecObjectApplyVelocity ($A01E; the stage's flow calls it for Maria herself)
 * WHAT IT DOES: Moves Maria (slot 0) by her velocity, Y then X, as maria_object_move_by_velocity does for a slot.
 * WAITS: no.
 */
void maria_object_apply_velocity(void)
{
    maria_object_move_by_velocity(PLAYER_SLOT);
}

/*
 * @routine 01E1:358 MariaObjectMove
 * WHAT IT DOES: Moves an object against the scroll, unless the camera is in mode $17 (which holds still), then by its own speed.
 * WAITS: no.
 */
void maria_object_move(unsigned slot)
{
    if (g.camera_mode != CAMERA_HOLDS_STILL)
        maria_object_against_scroll(slot);
    maria_object_move_by_velocity(slot);
}

/*
 * @routine 01E1:369 MariaObjectFacingVelocity
 * WHAT IT DOES: Turns an object's X speed round when it faces left.
 * WAITS: no.
 */
void maria_object_facing_velocity(unsigned slot)
{
    if (g.objects[slot].facing_left != 0)
        object_negate_velocity_x(slot);
}

/*
 * @routine 01E1:677 MariaObjectClear
 * WHAT IT DOES: Empties an object's slot: the end her object handlers go to when an object is done.
 * WAITS: no.
 */
void maria_object_clear(unsigned slot)
{
    object_clear(slot);
}

/*
 * @routine 01E2:080 MariaObjectAccelerate
 * WHAT IT DOES: Adds to an object's X speed the step for the way it faces (a word from her table, by the object's facing), and says
 * whether the speed's sign changed.
 * WAITS: no.
 */
bool maria_object_accelerate(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t before = o->vx_hi;
    uint16_t speed = (uint16_t)(o->vx_hi << 8 | o->vx_lo);

    speed = (uint16_t)(speed + maria_table16(MT_OBJECT_ACCEL_STEPS, o->facing_left));
    o->vx_hi = (uint8_t)(speed >> 8);
    o->vx_lo = (uint8_t)speed;
    return ((o->vx_hi ^ before) & 0x80) != 0;
}

/*
 * @routine 01E2:0A6 MariaObjectNearPlayer
 * WHAT IT DOES: Says whether an object is at Maria: within 4 across (from 4 left to 3 right of her X) and $12 down either way
 * (from $12 above to $11 below) of her point, which is her Y low byte plus her hitbox's Y offset, all in bytes, and only on the
 * first screen across and down. An object on the second screen down (Y high byte 1) counts as near at once, whatever its place.
 * WAITS: no.
 */
bool maria_object_near_player(unsigned slot)
{
    const Object *o = &g.objects[slot];
    uint8_t point;

    if (o->y_hi == NEAR_ON_NEXT_SCREEN)
        return true;
    point = (uint8_t)(richter()->y_lo + richter()->hitbox_dy);
    if (o->x_hi != 0)
        return false;
    if ((uint8_t)((uint8_t)(o->x_lo - richter()->x_lo) + NEAR_ACROSS_HALF) >= NEAR_ACROSS)
        return false;
    if (o->y_hi != 0)
        return false;
    return (uint8_t)((uint8_t)(o->y_lo - point) + NEAR_DOWN_HALF) < NEAR_DOWN;
}

/* ---- the claims of her object slots ----------------------------------------------------------------------------------- */

/*
 * @routine 01DE:48B MariaClaimSlotsB
 * WHAT IT DOES: Takes every free one of object slots $0B to $0E for an object of kind $18: the slot is emptied and given the kind.
 * A slot already in use is left.
 * WAITS: no.
 */
void maria_claim_slots_b(void)
{
    unsigned slot;

    for (slot = CLAIM_FIRST; slot != CLAIM_END; slot++) {
        if (g.objects[slot].kind != 0)
            continue;
        object_clear(slot);
        g.objects[slot].kind = CLAIMED_KIND;
    }
}

/*
 * @routine 01DE:7D7 MariaClearSlotAsKind
 * WHAT IT DOES: Empties an object slot and gives it a kind.
 * WAITS: no.
 */
void maria_clear_slot_as_kind(unsigned slot, uint8_t kind)
{
    object_clear(slot);
    g.objects[slot].kind = kind;
}

/*
 * @routine 01DE:7BA MariaReplaceSlotsOneTwo
 * WHAT IT DOES: Empties object slots 1 and 2 as kind `kind` (4 for MariaReplaceSlotsOneTwo itself), each unless it holds kind 1
 * or 2 (the whip and the item that are left standing).
 * WAITS: no.
 */
void maria_replace_slots_one_two_as(uint8_t kind)
{
    unsigned slot;

    for (slot = REPLACED_FIRST; slot != REPLACED_END; slot++) {
        uint8_t held = g.objects[slot].kind;

        if (held == KIND_WHIP || held == KIND_ITEM)
            continue;
        maria_clear_slot_as_kind(slot, kind);
    }
}

void maria_replace_slots_one_two(void)
{
    maria_replace_slots_one_two_as(REPLACED_KIND);
}
