/*
 * maria_ground.c: Maria walking (state 1) and crouching (state 2), the burst of objects a tile of bit 3 starts, and the slide she
 * starts from a crouch.
 *
 * The crouch's steps are the crouch (0), her attack from it (1), nothing (2), going down (3) and standing up (4). Its ground checks,
 * like the stand's, end the step themselves when one fires, and a step that waits for the animation to end
 * (`if (!maria_animation_wait()) return;`) returns at once while it runs: the original's animation wait dropped the step's return
 * address.
 *
 * The slide: jump pressed while crouched with a direction held, not at that edge of the screen, and no bit 1 ahead of her. It is
 * state $0D with the direction still held, else $0F, at the X speed she faces. A tile of bit 3 under her (or 8 rows less below)
 * starts the burst; otherwise slots 1 and 2 are replaced as kind 4.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/audio.h"
#include "object/object.h"
#include "player/maria_air.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_state.h"
#include "system/fault.h"
#include "world/world.h"

/* The kind $9A objects of the burst: the value they were given, and their number in the burst (0 to 5). */
#define BURST_VALUE(o) (MARIA_OBJECT_OWN(o)->burst_value)
#define BURST_NUMBER(o) (MARIA_OBJECT_OWN(o)->burst_number)

enum {
    FACING_RIGHT = 0,
    FACING_LEFT = 1,
    STEP_DOWN = 0,                      /* the crouch's steps */
    STEP_ATTACK = 1,
    STEP_NONE = 2,
    STEP_START = 3,
    STEP_RISE = 4,
    STEP_COUNT = 5,                     /* the words of MariaCrouchSteps */
    ANIMATION_RISE = 0x0F,
    ANIMATION_CROUCH_ATTACK = 0x21,
    ANIMATION_SLIDE_HELD = 0x16,
    ANIMATION_SLIDE = 0x17,
    EDGE_LEFT = 0x10,                   /* the slide does not start at the screen's edge: X above this facing left */
    EDGE_RIGHT = 0xF0,                  /* and below this facing right */
    AHEAD_BELOW = 0x10,                 /* the slide reads $10 rows below her ahead, and the burst $10 or 8 below her */
    NEAR_BELOW = 0x08,
    TILE_AHEAD_BLOCKS = 0x02,
    TILE_BIT3 = 0x08,
    SOUND_BURST = 0x23,
    BURST_KIND = 1,                     /* the kind of the objects of slots 2 and 1 the burst ends */
    BURST_SCRIPT = 8,
    BURST_DROP = 0x10,                  /* the burst starts its objects this far below her */
    BURST_OBJECT = 0x9A,                /* the kind of the burst's objects */
    BURST_OBJECTS = 6,
    BURST_FIRST_SLOT = 0x30,            /* the burst's objects take slots $30 to $3F */
    BURST_END_SLOT = 0x40,
    BURST_FIRST_SCANNED = 2,            /* the slot the scan of her objects starts at, counting down */
    BURST_SCAN_AFTER_EMPTIED = 6,       /* where the scan goes on after it emptied a slot */
    KIND_REPLACED_FIVE = 5
};

/* ---- state 1: walking ---- */

/*
 * @routine 01DD:7EB MariaStateWalk
 * WHAT IT DOES: State 1, walking: a floor under her, or one pixel lower, or she falls; then the first that applies of a jump, a
 * landing (always), the item crash, the attack, a ledge to climb, the crouch direction. Otherwise the animation steps and, while
 * the way she faces is held, she keeps the walking speed; let go, she stands.
 * WAITS: no.
 */
void maria_state_walk(void)
{
    Object *o = maria();
    Ledge ledge;

    maria_read_columns();
    if (!maria_floor_check(NULL)) {
        world_player_moves_y(o, 1);
        maria_read_columns();
        if (!maria_floor_check(NULL)) {
            maria_to_fall();
            return;
        }
    }
    if (maria_jump_pressed()) {
        maria_jump();
        return;
    }
    maria_land_on_floor();
    if (maria_try_item_crash()) {
        maria_crash_on_ground();
        return;
    }
    if (maria_use_item()) {
        (void)maria_attack();
        return;
    }
    ledge = maria_ledge_check();
    if (ledge.kind != LEDGE_NONE) {
        maria_climb_start(&ledge);
        return;
    }
    if (maria_up_held()) {
        maria_crouch();
        return;
    }
    maria_animation_tick();
    if (g.pad_held & (o->facing_left == FACING_RIGHT ? PAD_RIGHT_BIT : PAD_LEFT_BIT))
        maria_speed_walk();
    else
        maria_stand();
}

/* ---- state 2: crouching ---- */

/*
 * @routine 01DE:0BF MariaFaceByPad
 * WHAT IT DOES: Faces her the way a pad byte holds right or left (bit 5 right, bit 7 left); neither or both, no change.
 * WAITS: no.
 */
static void face_by_pad(uint8_t pad)
{
    uint8_t sides = (uint8_t)(pad & PAD_HORIZONTAL);

    if (sides == 0 || sides == PAD_HORIZONTAL)
        return;
    maria()->facing_left = sides == PAD_RIGHT_BIT ? FACING_RIGHT : FACING_LEFT;
}

/*
 * @routine 01DE:102 MariaCrouchAttack
 * WHAT IT DOES: Her attack from the crouch: what the attack button said (maria_attack); if it started her attack's object, step 1
 * and animation $21.
 * WAITS: no.
 */
static void crouch_attack(void)
{
    if (!maria_attack())
        return;
    SUBSTATE(maria()) = STEP_ATTACK;
    maria_animation_set(ANIMATION_CROUCH_ATTACK);
}

/*
 * @routine 01DE:0DD MariaCrouchChecks
 * WHAT IT DOES: The checks a crouch's step makes first: the columns under her; no footing, she falls; a landing; then the item
 * crash and the attack button. When one fires, the step ends there (the original pulled its return address and ran the fall, the
 * item crash or the crouching attack in its place): true here says so, and the step returns.
 * WAITS: no.
 */
static bool crouch_checks(void)
{
    maria_read_columns();
    if (maria_has_no_footing()) {
        maria_to_fall();
        return true;
    }
    maria_land_on_floor();
    if (maria_try_item_crash()) {
        maria_crash_on_ground();
        return true;
    }
    if (maria_use_item()) {
        crouch_attack();
        return true;
    }
    return false;
}

/*
 * @routine 01DE:0D2 MariaCrouchRise
 * WHAT IT DOES: Starts her standing up from the crouch: animation $0F, step 4.
 * WAITS: no.
 */
static void crouch_rise(void)
{
    maria_animation_set(ANIMATION_RISE);
    SUBSTATE(maria()) = STEP_RISE;
}

/*
 * @routine 01DE:0AD MariaCrouchFrame
 * WHAT IT DOES: Step 0 of the crouch: the crouch's checks; with neither the crouch direction held nor a mark above her, she starts
 * to stand; a slide, she slides; else she faces the way the pad was pressed.
 * WAITS: no.
 */
static void crouch_frame(void)
{
    if (crouch_checks())
        return;
    if (!maria_up_or_marked_above()) {
        crouch_rise();
        return;
    }
    if (maria_slide_check()) {
        maria_slide_start();
        return;
    }
    face_by_pad(g.pad_pressed);
}

/*
 * @routine 01DE:112 MariaCrouchAttackFrame
 * WHAT IT DOES: Step 1 of the crouch, the attack: while her animation runs, as step 0; when it has stopped, the attack's kind
 * cleared and back to step 0.
 * WAITS: no.
 */
static void crouch_attack_frame(void)
{
    if (!maria_animation_ended_after_tick()) {
        crouch_frame();
        return;
    }
    g.attack_kind = 0;
    SUBSTATE(maria()) = STEP_DOWN;
}

/*
 * @routine 01DE:123 MariaCrouchStart
 * WHAT IT DOES: Step 3 of the crouch, going down: the pad's forced presses off, the crouch's checks, a slide; while her animation
 * runs, nothing more; when it has stopped, step 0.
 * WAITS: no. (The animation's wait returns past this step while it runs.)
 */
static void crouch_start(void)
{
    maria_pad_forces_off();
    if (crouch_checks())
        return;
    if (maria_slide_check()) {
        maria_slide_start();
        return;
    }
    if (!maria_animation_wait())
        return;
    SUBSTATE(maria()) = STEP_DOWN;
}

/*
 * @routine 01DE:13A MariaStandUp
 * WHAT IT DOES: Step 4 of the crouch, standing up: the stand's ground checks; while her animation runs, nothing more; when it has
 * stopped, she stands.
 * WAITS: no. (The animation's wait returns past this step while it runs.)
 */
static void stand_up(void)
{
    if (maria_ground_checks())
        return;
    if (!maria_animation_wait())
        return;
    maria_stand();
}

/*
 * @routine 01DE:09C MariaStateCrouch
 * @routine 01DE:0AC MariaCrouchIdle
 * WHAT IT DOES: State 2, crouching: runs the step's handler (the record's table of five words by the step): the crouch, her
 * attack from it, nothing (step 2: MariaCrouchIdle), going down, standing up.
 * WAITS: no.
 */
void maria_state_crouch(void)
{
    switch (SUBSTATE(maria())) {
    case STEP_DOWN:
        crouch_frame();
        break;
    case STEP_ATTACK:
        crouch_attack_frame();
        break;
    case STEP_NONE:
        break;
    case STEP_START:
        crouch_start();
        break;
    case STEP_RISE:
        stand_up();
        break;
    default:
        /* MariaCrouchSteps ($A8A2, read from the disc) has five words, $A8AD, $A912, $A8AC, $A923 and $A93A; the table ends there:
           what follows is the code's own bytes ($2060, then $A8DD, the operand of a JSR), not entries, so a step from 5 on has no
           routine in the original */
        fault("maria_state_crouch", "step", SUBSTATE(maria()), STEP_COUNT);
        break;
    }
}

/* ---- slots 1 and 2, and the burst ---- */

/*
 * @routine 01DE:7DF MariaReplaceSlotsOneTwoKind5
 * WHAT IT DOES: As MariaReplaceSlotsOneTwo with kind 5: slots 1 and 2 emptied as kind 5, each unless it holds kind 1 or 2.
 * WAITS: no.
 * Note: the original enters MariaReplaceSlotsOneTwo (area E2) past its load of the kind; this does the same work with the kind
 * 5 (E2's maria_replace_slots_one_two_as(5) is this function).
 */
void maria_replace_slots_one_two_kind5(void)
{
    maria_replace_slots_one_two_as(KIND_REPLACED_FIVE);
}

/*
 * @routine 01DE:7E3 MariaCheckBit3Under
 * WHAT IT DOES: Starts the burst when any of the three columns under her read bit 3.
 * WAITS: no.
 */
void maria_check_bit3_under(void)
{
    if ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) & TILE_BIT3)
        maria_bit3_burst();
}

/*
 * @routine 01DF:028 MariaStart9AObjects
 * WHAT IT DOES: Starts six objects of kind $9A where object `from` is, in free slots from $30 to $3F: each with the value given in
 * its value and its number, 0 to 5. With no free slot, stops there.
 * WAITS: no.
 */
static void start_9a_objects(uint8_t value, uint32_t x, uint32_t y)
{
    uint8_t count = 0;

    for (;;) {
        int slot;

        slot = object_find_free(BURST_FIRST_SLOT, BURST_END_SLOT);
        if (slot < 0)
            break;
        BURST_VALUE(&g.objects[slot]) = value;
        g.objects[slot].kind = BURST_OBJECT;
        g.objects[slot].x = x;
        g.objects[slot].y = y;
        BURST_NUMBER(&g.objects[slot]) = count;
        count++;
        if (count >= BURST_OBJECTS)
            break;
    }
}

/*
 * @routine 01DE:7F1 MariaBit3Burst
 * WHAT IT DOES: Sound $23; each of slots 2 and 1 that holds kind 1 is emptied and starts the hit's script 8; then six objects of
 * kind $9A start where she is, 16 rows below her.
 * WAITS: no.
 * Note: the scan counts the slots down from 2; after each slot it emptied it goes on from slot 6 (the original's script start
 * leaves 7 in its count's register, and the count goes down once more), so any object of kind 1 in slots 3 to 6 is emptied too,
 * and slot 1 or 2 again if it was refilled.
 */
void maria_bit3_burst(void)
{
    Object *o = maria();
    unsigned slot = BURST_FIRST_SCANNED;

    sound_play(SOUND_BURST);
    while (slot != 0) {
        if (g.objects[slot].kind == BURST_KIND) {
            object_clear(slot);
            maria_start_hit_script(BURST_SCRIPT);
            slot = BURST_SCAN_AFTER_EMPTIED;
            continue;
        }
        slot--;
    }
    start_9a_objects(0, o->x, (o->y + (BURST_DROP << 8)) & OBJ_POS_MASK);
}

/* ---- the slide ---- */

/*
 * @routine 01DF:083 MariaReadAhead
 * WHAT IT DOES: Reads the terrain `distance` across from her and 16 rows below, for bit 1.
 * WAITS: no.
 */
static uint8_t read_ahead(int8_t distance)
{
    return (uint8_t)(maria_read_below((uint8_t)(object_px_x_in_screen(maria()) + distance), AHEAD_BELOW).answer & TILE_AHEAD_BLOCKS);
}

/*
 * @routine 01DF:04B MariaSlideCheck
 * WHAT IT DOES: Whether she slides from the crouch: she faces the way the pad holds; with the jump pressed, short of the screen's
 * edge that way ($10 left, $F0 right) and with no bit 1 ahead of her (7 across, by facing), true. Else false and her facing put
 * back as it was.
 * WAITS: no.
 */
bool maria_slide_check(void)
{
    Object *o = maria();
    uint8_t before = o->facing_left;

    face_by_pad(g.pad_held);
    if (maria_jump_pressed()) {
        bool inside = o->facing_left != 0 ? object_px_x_in_screen(o) > EDGE_LEFT : object_px_x_in_screen(o) < EDGE_RIGHT;

        if (inside && read_ahead(maria_slide_ahead(o->facing_left)) == 0)
            return true;
    }
    o->facing_left = before;
    return false;
}

/* The tile at her X, `below` rows down, has bit 3. */
static bool bit3_below(uint8_t below)
{
    return (maria_read_below(object_px_x_in_screen(maria()), below).answer & TILE_BIT3) != 0;
}

/*
 * @routine 01DF:097 MariaSlideStart
 * WHAT IT DOES: Starts her slide: a tile of bit 3 under her (16 rows below, or else 8) starts the burst, otherwise slots 1 and 2
 * are replaced as kind 4; she stops, takes the slide's speed the way she faces, and is in state $0D (animation $16) with left or
 * right still held, else state $0F (animation $17), step 0.
 * WAITS: no.
 */
void maria_slide_start(void)
{
    Object *o = maria();
    if (bit3_below(AHEAD_BELOW) || bit3_below(NEAR_BELOW))
        maria_bit3_burst();
    else
        maria_replace_slots_one_two();
    maria_stop_moving();
    o->vx = maria_slide_speed(o->facing_left);
    if (g.pad_held & PAD_HORIZONTAL) {
        o->state = MARIA_STATE_SLIDE_HELD;
        SUBSTATE(o) = 0;
        maria_animation_set(ANIMATION_SLIDE_HELD);
        return;
    }
    o->state = MARIA_STATE_SLIDE;
    SUBSTATE(o) = 0;
    maria_animation_set(ANIMATION_SLIDE);
}
