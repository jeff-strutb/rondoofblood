/*
 * maria_objects_kind19.c: Maria's objects of kinds 11 and 18, which fall and ride with her, and kind 19, the nine objects of
 * slots 5 to 14 that fly to their places, wait, fall and end (slot 14 slows the time and starts a fade).
 *
 * Kind 19's states are numbered by what the object's state byte holds, in the order of the original's table of handlers:
 * start, aim, wait, fall, wait for slot 14, end.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/maria_kinds_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "player/maria_internal.h"
#include "player/maria_objects_kind19.h"
#include "system/state.h"

/* ---- the object's columns by their use on these kinds ---- */
#define ANIMATION_AT(o) ((o)->scroll_band)      /* OBJ_ANIMATION_AT: the step in the animation's list */

enum {
    PLAYER_OBJECT = 0, PLAYER_STATE_HURT = 9, SLOT_FIRST = 5, SLOT_LAST = 0x0E, SPRITE_SET_MARIA_OBJECTS = 1,
    KIND11_HALF = 0x0E, KIND11_HIT_KIND = 0x0D, KIND11_ANIMATION = 0x15, KIND11_SPRITE_SET = 3,
    KIND18_FRAME_START = 0x50, KIND18_FRAME_HOLD_A = 0x51, KIND18_FRAME_HOLD_B = 0x52, KIND18_FRAME = 0x2A,
    KIND18_ACROSS = 9, KIND18_DOWN = -15, KIND18_HELD_ACROSS = 7, KIND18_HELD_DOWN = -20,
    KIND19 = 0x13, KIND19_FOLLOWERS = 9, KIND19_HALF_H = 8, KIND19_HALF_W = 5, KIND19_HIT_KIND = 0x0B,
    KIND19_ACROSS = 2, KIND19_DOWN = -2, KIND19_SOUND = 0x5F, KIND19_FALL_ENTRY = 0x0F, KIND19_FALL = -0x38,
    KIND19_FALL_FRAMES = 0x20, KIND19_ANIMATION_AT = 2, KIND19_STATES = 6,
    KIND19_LAST_STATE = 4, KIND19_FADE_END = 2, KIND19_TURN_STEP = 8, KIND19_ANGLE_MASK = 0xF8, KIND19_AIM_SPEED = 0x0100
};

/*
 * @routine 01E4:1B3 MariaKind11
 * WHAT IT DOES: The handler of kind 11, a falling piece: in state 0 a hitbox $1C square, live, hit kind $0D, animation $15,
 * sprite set 3, and its next state; after, it moves with its animation and is emptied when the animation has stopped.
 * WAITS: no.
 */
void maria_kind11(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        o->hitbox_half_h = KIND11_HALF;
        o->hitbox_half_w = KIND11_HALF;
        o->hitbox_on = 1;
        HIT_KIND(o) = KIND11_HIT_KIND;
        maria_object_set_animation(slot, KIND11_ANIMATION);
        o->sprite_set = KIND11_SPRITE_SET;
        maria_object_next_state(slot);
        return;
    }
    maria_object_move(slot);
    if (maria_object_animation_running(slot))
        object_clear(slot);
}

/*
 * @routine 01E4:225 MariaKind18
 * WHAT IT DOES: The handler of kind 18. State 0: emptied when she is hit; at her frame $50 its next state, sprite set 1, frame
 * $2A, and her facing and flip, placed at her place plus (9, -15). After: at her frame $50 the same; at $51 and $52 her place
 * plus (7, -20) (placed first, then her facing and flip); at any other frame of hers a kind 3 slot is claimed and it is
 * emptied.
 * WAITS: no.
 */
void maria_kind18(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t frame;

    if (o->state == 0) {
        if (g.objects[PLAYER_OBJECT].state == PLAYER_STATE_HURT) {
            object_clear(slot);
            return;
        }
        if (g.objects[PLAYER_OBJECT].frame != KIND18_FRAME_START)
            return;
        maria_object_next_state(slot);
        o->sprite_set = SPRITE_SET_MARIA_OBJECTS;
        o->frame = KIND18_FRAME;
    } else {
        frame = g.objects[PLAYER_OBJECT].frame;
        if (frame != KIND18_FRAME_START) {
            if (frame == KIND18_FRAME_HOLD_A || frame == KIND18_FRAME_HOLD_B) {
                maria_object_at_player(slot, KIND18_HELD_ACROSS, KIND18_HELD_DOWN);
                maria_object_from_player(slot);
                return;
            }
            maria_claim_kind3_slot();
            object_clear(slot);
            return;
        }
    }
    maria_object_from_player(slot);
    maria_object_at_player(slot, KIND18_ACROSS, KIND18_DOWN);
}

/*
 * @routine 01E4:28F MariaKind19Start
 * WHAT IT DOES: Kind 19's state 0: from slot 5, slots 6 to 14 become kind $13 too; each takes a hitbox $10 high and $0A wide,
 * live, hit kind $0B, her facing and flip, her place plus (2, -2), faces right, and starts its animation by slot (the table
 * of kind 19's animations), which moves it to its next state.
 * WAITS: no.
 */
static void kind19_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned follower;

    if (slot == SLOT_FIRST) {
        for (follower = SLOT_FIRST + 1; follower < SLOT_FIRST + 1 + KIND19_FOLLOWERS; follower++)
            g.objects[follower].kind = KIND19;
    }
    o->hitbox_half_h = KIND19_HALF_H;
    o->hitbox_half_w = KIND19_HALF_W;
    o->hitbox_on = 1;
    HIT_KIND(o) = KIND19_HIT_KIND;
    maria_object_from_player(slot);
    maria_object_at_player(slot, KIND19_ACROSS, KIND19_DOWN);
    o->facing_left = 0;
    maria_object_start_animation(slot, maria_kind19_animation(slot - SLOT_FIRST));
}

/*
 * @routine 01E4:36F MariaObjectAimAtPlace
 * WHAT IT DOES: Turns a kind 19 object toward its place (the tables of kind 19's targets by slot less 5; the place's high byte
 * is 0) by up to 8 a frame (its fly angle, kept a multiple of 8), and gives it speed $0100 along it.
 * WAITS: no.
 */
static void aim_at_place(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = slot - SLOT_FIRST;
    uint8_t target, angle;
    MariaKindsPlace place;
    AngleVelocity v;

    place = maria_kind19_target(index);
    target = angle_between(object_px_x(o), object_px_y(o), place.x, place.y);
    angle = (uint8_t)(turn_angle_toward(OBJECT_FLY_ANGLE(o), target, KIND19_TURN_STEP) & KIND19_ANGLE_MASK);
    OBJECT_FLY_ANGLE(o) = angle;
    v = velocity_from_angle(angle, KIND19_AIM_SPEED);
    o->vx = (int16_t)v.x;
    o->vy = (int16_t)v.y;
}

/*
 * @routine 01E4:2D0 MariaKind19Aim
 * WHAT IT DOES: Kind 19's state 1: its animation, its aim, its move; once its Y low byte is below its place's Y (the record
 * compares the low byte alone), slot 14 sounds $5F, slows time and starts a fade; each takes its wait (the table of kind 19's
 * waits by slot less 5), stops, and goes to its next state.
 * WAITS: no.
 */
static void kind19_aim(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned index = slot - SLOT_FIRST;

    maria_object_animation_tick(slot);
    aim_at_place(slot);
    maria_object_move_by_velocity(slot);
    if (object_px_y_in_screen(o) >= maria_kind19_target(index).y)
        return;
    if (slot == SLOT_LAST) {
        sound_play(KIND19_SOUND);
        g.time_slow_mode = 1;
        g.fade_count = 1;
        g.fade_active = 1;
    }
    o->anim_timer = maria_kind19_wait(index);
    maria_object_stop(slot);
    maria_object_next_state(slot);
}

/*
 * @routine 01E4:30C MariaKind19Wait
 * WHAT IT DOES: Kind 19's state 2: its wait counts down every other frame (when the wave counter is even), its animation
 * running every frame meanwhile; when it runs out, the Y speed of entry $0F of Maria's speed table, a fall of $FFC8 a frame
 * (its fall pull), and its next state.
 * WAITS: no.
 */
static void kind19_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((g.wave_counter & 0x01) != 0 || --o->anim_timer != 0) {
        maria_object_animation_tick(slot);
        return;
    }
    maria_set_velocity_y_from_table(slot, KIND19_FALL_ENTRY);
    object_set_fall_pull(o, KIND19_FALL);
    maria_object_next_state(slot);
}

/* The animation a kind 19 object goes on to once it has fallen: the reference takes its animation number less 3. The animations the
   objects hold are the table's (MariaKind19Animations $DBC9, read from the disc: 0F 10 0F 10 11 0F 11 10 10 0F), $0F, $10 and $11,
   which go on to $0C, $0D and $0E. */
static uint8_t kind19_fall_animation(uint8_t animation)
{
    switch (animation) {
    case 0x0F: return 0x0C;
    case 0x10: return 0x0D;
    case 0x11: return 0x0E;
    default:
        fprintf(stderr, "rondo: kind19_fall_animation is given animation $%02X, which is not one of kind 19's ($0F to $11)\n",
                (unsigned)animation);
        exit(1);
    }
}

/*
 * @routine 01E4:32D MariaKind19Fall
 * WHAT IT DOES: Kind 19's state 3: moves and falls; after $20 frames its animation (number) goes back three and is at step 2,
 * and it goes to its next state.
 * WAITS: no.
 */
static void kind19_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    maria_object_move_by_velocity(slot);
    maria_object_fall_capped(slot);
    o->anim_timer++;
    if (o->anim_timer != KIND19_FALL_FRAMES)
        return;
    o->animation = kind19_fall_animation(o->animation);
    ANIMATION_AT(o) = KIND19_ANIMATION_AT;
    maria_object_next_state(slot);
}

/*
 * @routine 01E4:351 MariaKind19WaitLast
 * WHAT IT DOES: Kind 19's state 4: waits until slot 14 is in state 4 too, then goes to its next state.
 * WAITS: no.
 */
static void kind19_wait_last(unsigned slot)
{
    if (g.objects[SLOT_LAST].state == KIND19_LAST_STATE)
        maria_object_next_state(slot);
}

/*
 * @routine 01E4:35D MariaKind19End
 * WHAT IT DOES: Kind 19's state 5: when its animation has stopped, time back to normal, the fade's count 2, and it is emptied.
 * WAITS: no.
 */
static void kind19_end(unsigned slot)
{
    if (!maria_object_animation_running(slot))
        return;
    g.time_slow_mode = 0;
    g.fade_count = KIND19_FADE_END;
    object_clear(slot);
}

/*
 * @routine 01E4:27D MariaKind19
 * WHAT IT DOES: The handler of kind 19: its state's routine (start, aim, wait, fall, wait for slot 14, end).
 * WAITS: no.
 */
void maria_kind19(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0:
        kind19_start(slot);
        break;
    case 1:
        kind19_aim(slot);
        break;
    case 2:
        kind19_wait(slot);
        break;
    case 3:
        kind19_fall(slot);
        break;
    case 4:
        kind19_wait_last(slot);
        break;
    case 5:
        kind19_end(slot);
        break;
    default:
        /* MariaKind19States ($DA83, read from the disc) has six words, $DA8F, $DAD0, $DB0C, $DB2D, $DB51 and $DB5D; what follows
           ($D9A6, $05E0) is not entries: a state from 6 on has no routine in the original */
        maria_stop_past_table("maria_kind19", g.objects[slot].state, KIND19_STATES);
    }
}
