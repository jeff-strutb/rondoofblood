/*
 * player_air.c: Richter in the air: the jump, the knock-back, the fall, and the landings that end them (states 3, 11 and 12
 * the air, 4 the fall, 10 the landing crouch).
 *
 * The air's steps (state 3): 0 a plain jump or knock-back, 1 an attack in the air, 2 the fall after an item crash's hurt
 * jump, 3 the flicker that ends it. The fall (state 4) has step 0, plain, and step 1, attacking. A landing is by the column
 * of the floor read under him (player_land_on_column), or by a marked floor or marked ground under his feet, which puts him on
 * the climb beside it.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "object/item_views.h"
#include "player/player_air.h"
#include "player/player_camera.h"
#include "player/player_internal.h"
#include "player/player_state.h"

enum {
    FRAME_AIR_ATTACK_END = 0x12,        /* the frame he shows when an attack in the air ends */
    DEBRIS_BIT = 0x08,                  /* a column read under him is marked for debris */
    SOUND_DEBRIS = 0x23,
    SCRIPT_DEBRIS = 0x08,
    KIND_CLEARED_BY_DEBRIS = 1,         /* the kind the debris clears from slots 1 and 2 */
    DEBRIS_BELOW = 0x10,                /* the burst is made this far below him */
    DEBRIS_TIMER = 0,                   /* the timer the burst's pieces are given */
    DEBRIS_PIECES = 6, DEBRIS_FIRST_SLOT = 0x30, DEBRIS_END_SLOT = 0x40, KIND_DEBRIS = 0x9A,
    SCAN_AFTER_EMPTIED = 6,             /* where the scan of slots goes on after it emptied one */
    MARK_FROM_ROW = 0x10,               /* ground under the feet counts once he is this far down the screen */
    MARK_BITS = 0x24,
    MARK_ALWAYS = 0x20,
    MARKED_LIFT = 0x08,
    STEP_PLAIN = 0, STEP_ATTACK = 1, STEP_HURT_FALL = 2, STEP_HURT_END = 3,
    FALL_ATTACK_VY = 0x0300, FALL_ATTACK_DRIFT = 4, FALL_NO_DRIFT = 0xFF,
    FALL_PULL = 0x48,                   /* the fall's own pull a frame, 8.8 (the jump's is player_fall_gravity's) */
    FALL_TOP_SPEED = 7,                 /* Y speed high byte at which the fall stops speeding up, and a landing is hard */
    TURN_UNTIL_BAND = 3,                /* the pad's turn in the air works while the animation is before this step */
    KNOCK_BAND = 2, KNOCK_TIMER_LIMIT = 8,
    SCRIPT_HURT_FALL_END = 0x0C, HURT_FALL_TIMER = 0x40,
    SCRIPT_FLICKER_END = 0x09, FLICKER_END_HIT_TIMER = 0x28, FLICKER_SHORT_HIT_TIMER = 1,
    KIND_SHORT = 0x11, KIND_NEXT_STEP = 0x0D, SLOT_FIVE = 5,
    SOUND_LAND = 0x02,
    ANIMATION_LAND_CROUCH = 0x07, ANIMATION_CROUCH_ATTACK_LAND = 0x06,
    LAND_FORCE_FRAMES = 0x10, LAND_FORCE_PAD = 0x40, MARK_FORCE_FRAMES = 0x06,
    PUSH_ON_FLOOR = 0x01,
    JUMP_KNOCKED = 0x01, JUMP_WAY_FACED = 0x80,
    FIRST_CLIMB_STATE = 5,
    PROBE_RIGHT = 8, PROBE_LEFT = -8, PROBE_NEAR = 0x0E, PROBE_DEEP = 0x1E, CLIMB_MARK = 0x04
};

/* A debris piece (the thrown item, kind $9A; item_views.h's ItemOwn): the value it was given, and its number in the burst, 0 to 5. */
#define DEBRIS_PIECE_TIMER(o) THROWN_NUMBER(o)
#define DEBRIS_PIECE_NUMBER(o) THROWN_ROW(o)

/*
 * @routine 01BA:6D0 RichterStartDebrisBurst
 * WHAT IT DOES: Starts up to six kind $9A objects at the place given, each in the first free slot from $30, each given the timer
 * and its own number 0 to 5; stops at the first search that finds no slot. (The place is given by the caller; the original is
 * the burst of the object overlays, in Richter's copy, and takes an object's place.)
 * WAITS: no.
 */
static void start_debris_burst_at(uint32_t x, uint32_t y, uint8_t timer)
{
    for (uint8_t number = 0; number < DEBRIS_PIECES; number++) {
        int slot;
        Object *piece;

        g.hit_slot = number;            /* the original keeps its count here, and leaves it */
        slot = object_find_free(DEBRIS_FIRST_SLOT, DEBRIS_END_SLOT);
        if (slot < 0)
            return;
        piece = &g.objects[slot];
        DEBRIS_PIECE_TIMER(piece) = timer;
        piece->kind = KIND_DEBRIS;
        piece->x = x;
        piece->y = y;
        DEBRIS_PIECE_NUMBER(piece) = number;
    }
}

/*
 * @routine 01BA:68B RichterDebrisOnMarkedColumns
 * WHAT IT DOES: When a column read under him is marked for debris (bit 3 of the first three): sound $23; each of slots 2 and
 * 1 holding kind 1 is emptied, with script 8; a burst of debris 16 pixels below him.
 * The scan of slots does not stop at slot 1: after each one it emptied it goes on from slot 6 (slots 6 to 1), clearing any
 * kind 1 it met, the whip's slot 3 among them (the original's count stood at 7 after the script's start).
 * WAITS: no.
 */
void player_debris_on_marked_columns(void)
{
    Object *o = richter();
    unsigned slot;

    if (!((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) & DEBRIS_BIT))
        return;
    sound_play(SOUND_DEBRIS);
    slot = 2;
    while (slot != 0) {
        if (g.objects[slot].kind == KIND_CLEARED_BY_DEBRIS) {
            object_clear(slot);
            player_start_hit_script(SCRIPT_DEBRIS);
            slot = SCAN_AFTER_EMPTIED;
            continue;
        }
        slot--;
    }
    /* His Y 16 pixels down, as one 16.8 add that wraps in the position's 24 bits: the reference (richter_fall.c
       RichterDebrisOnMarkedColumns) adds $10 to the Y pixel byte, carries into the screen byte, which wraps in its byte. */
    start_debris_burst_at(o->x, (o->y + ((uint32_t)DEBRIS_BELOW << 8)) & OBJ_POS_MASK, DEBRIS_TIMER);
}

/*
 * @routine 01BA:3A4 RichterOnMarkedUnderFeet
 * WHAT IT DOES: Whether the ground under his feet is marked, once he is $10 down the screen: a read under his soles with
 * bit 5 set, or with bit 2 set while the direction held for an item's use (down) is held. *row is the row, in its tile, where
 * the read met it.
 * WAITS: no.
 */
bool player_on_marked_under_feet(uint8_t *row)
{
    TerrainPoint under;
    uint8_t answer;

    if (object_px_y_in_screen(richter()) < MARK_FROM_ROW)
        return false;
    under = player_read_under_feet();
    *row = under.down;
    answer = (uint8_t)(under.answer & MARK_BITS);
    if (answer == 0)
        return false;
    if (answer & MARK_ALWAYS)
        return true;
    return (g.pad_held & PAD_DOWN_HELD) != 0;
}

/*
 * @routine 01BA:31F RichterAirTurnSpeed
 * WHAT IT DOES: After a turn in the air, unless attacking (step 1): the turn's X speed by facing.
 * WAITS: no.
 */
static void air_turn_speed(void)
{
    Object *o = richter();

    if (SUBSTATE(o) == STEP_ATTACK)
        return;
    o->vx = player_air_turn_speed(o->facing_left);
}

/* A turn in the air counted, and he faces the way given. */
static void air_turn_to(uint8_t facing_left)
{
    g.air_turn_count++;
    richter()->facing_left = facing_left;
}

/*
 * @routine 01BA:338 RichterAirTurnFacingLeft
 * WHAT IT DOES: Still in the air facing left: left held gives the turn's speed; right held turns him right, counts the turn
 * (g.air_turn_count) and gives it.
 * WAITS: no.
 */
static void air_turn_facing_left(void)
{
    if (g.pad_held & PAD_LEFT_BIT) {
        air_turn_speed();
    } else if (g.pad_held & PAD_RIGHT_BIT) {
        air_turn_to(0);
        air_turn_speed();
    }
}

/*
 * @routine 01BA:308 RichterAirTurnStill
 * WHAT IT DOES: In the air with no X speed: as RichterAirTurnFacingLeft when he faces left; facing right, right held gives
 * the turn's speed, left held turns him left, counts it and gives it.
 * WAITS: no.
 */
static void air_turn_still(void)
{
    if (richter()->facing_left != 0) {
        air_turn_facing_left();
    } else if (g.pad_held & PAD_RIGHT_BIT) {
        air_turn_speed();
    } else if (g.pad_held & PAD_LEFT_BIT) {
        air_turn_to(1);
        air_turn_speed();
    }
}

/*
 * @routine 01BA:34B RichterAirControl
 * WHAT IT DOES: The pad's turn in the air: with no X speed, as RichterAirTurnStill; moving one way while facing the other,
 * the pad held the way he moves turns him to face it, counts the turn (g.air_turn_count), and with the jump button held
 * gives the turn's speed.
 * WAITS: no.
 */
void player_air_control(void)
{
    Object *o = richter();

    if (o->vx == 0) {
        air_turn_still();
        return;
    }
    if (o->vx >= 0) {
        if (o->facing_left != 0 || !(g.pad_held & PAD_LEFT_BIT))
            return;
        o->facing_left = 1;
    } else {
        if (o->facing_left == 0 || !(g.pad_held & PAD_RIGHT_BIT))
            return;
        o->facing_left = 0;
    }
    g.air_turn_count++;
    if (g.pad_held & PAD_JUMP_BIT)
        air_turn_speed();
}

/*
 * @routine 01BA:475 RichterAirAttack
 * WHAT IT DOES: Starts an attack in the air: its animation by the attack's kind, then as RichterAttackWithAnimation.
 * WAITS: no.
 */
void player_air_attack(void)
{
    player_pad_overrides_off();
    player_attack_with_animation(player_air_attack_animation(g.attack_kind));
}

/*
 * @routine 01BA:1DD RichterFallAttacking
 * WHAT IT DOES: The floor goes from under an attack: the attack's animation in the air, then, while that runs, a fall at step
 * 1 with Y speed $0300 and the drift after 4 frames; once it has ended, an ordinary fall.
 * WAITS: no.
 */
void player_fall_attacking(void)
{
    Object *o = richter();

    player_pad_overrides_off();
    o->animation = player_air_attack_animation(g.attack_kind);
    if (player_animation_ended_after_tick()) {
        player_to_fall();
        return;
    }
    o->state = STATE_FALL;
    SUBSTATE(o) = STEP_ATTACK;
    o->vy = FALL_ATTACK_VY;
    FALL_DRIFT_DELAY(o) = FALL_ATTACK_DRIFT;
    player_stop_x();
}

/*
 * The landing check the states in the air make: the columns are read, and a floor whose column is not solid $0E below him
 * is landed on, at that column.
 */
static bool air_landing(uint8_t *column)
{
    player_read_columns();
    if (!player_floor_check(column))
        return false;
    return !player_solid_under_column(*column);
}

/* A mark (bit 2) read below him at his X plus dx (a signed offset), the row his Y plus dy. A row off the screen reads as nothing.
   The read's X is a byte of the screen: the reference (richter_fall.c climb_mark_below) adds dx to his X pixel byte
   (`add_bytes(OBJ_X_LO, dx)`) and passes that byte, so the sum wraps in the byte for a position within 8 pixels of a screen's
   edge, as there. */
static bool mark_beside(int dx, uint8_t dy)
{
    return (player_read_below((uint8_t)(object_px_x_in_screen(richter()) + dx), dy).answer & CLIMB_MARK) != 0;
}

/* Whether his Y speed is at the fall's top speed: its whole part is FALL_TOP_SPEED (richter_fall.c RichterLand, and the
   marked landing's sound test before RichterLandOnMarkedFeet: `vy_hi == FALL_TOP_SPEED`). */
static bool at_fall_top_speed(const Object *o)
{
    return o->vy >= FALL_TOP_SPEED * 0x100 && o->vy < (FALL_TOP_SPEED + 1) * 0x100;
}

/* The state, frame and animation a landing on a marked floor takes, by the index (facing, or facing plus 2 for the other side). */
static void climb_land_set(uint8_t at)
{
    Object *o = richter();

    o->frame = player_climb_land_frame(at);
    o->state = player_climb_land_state(at);
    o->animation = player_climb_land_animation(at);
}

/* The same landing while attacking: the state, and the attack's animation for that climb, which is stepped. */
static void climb_land_attacking(uint8_t at)
{
    Object *o = richter();
    uint8_t pair;

    o->state = player_climb_land_state(at);
    pair = (uint8_t)((o->state - FIRST_CLIMB_STATE) >> 1);
    o->animation = player_climb_land_attack_animation((uint8_t)((g.attack_kind << 1) + pair));
    player_animation_tick();
}

/* Into the climb on the right side (entered also for a climb the other probe found): an ordinary landing unless
   g.climb_land_facing is 0; at step 1 (an attack) he is moved and the attack goes on. */
static void climb_land_right(void)
{
    Object *o = richter();
    int8_t move;

    if (g.climb_land_facing != 0) {
        player_land();
        return;
    }
    move = player_climb_land_step_right(g.column_x[0]);
    if (SUBSTATE(o) == STEP_ATTACK) {
        object_add_px_x_in_screen(o, move);
        climb_land_attacking(o->facing_left);
        return;
    }
    player_move_stopped(move);
    climb_land_set(o->facing_left);
}

/* Into the climb on the left side. */
static void climb_land_left(void)
{
    Object *o = richter();
    int8_t move = player_climb_land_step_left(g.column_x[0]);

    if (SUBSTATE(o) == STEP_ATTACK) {
        object_add_px_x_in_screen(o, move);
        climb_land_attacking((uint8_t)(o->facing_left + 2));
        return;
    }
    player_move_stopped(move);
    climb_land_set((uint8_t)(o->facing_left + 2));
}

/* What both landings on a mark do once his Y is set: the landing's sound when knocked back or falling at full speed (and the
   pad forced for 6 frames), he may go above the map, he is stopped; then a mark below him a step to either side puts him on
   the climb that way; otherwise an ordinary landing. */
static void land_on_mark(void)
{
    Object *o = richter();

    if ((g.jump_kind & JUMP_KNOCKED) || at_fall_top_speed(o)) {
        player_replace_slots_one_two();
        sound_play(SOUND_LAND);
        PAD_FORCE_FRAMES(o) = MARK_FORCE_FRAMES;
        PAD_FORCED(o) = 0;
    }
    g.jump_kind = 0;
    g.may_leave_top = 1;
    g.climb_land_facing = 0;
    player_stop_moving();
    object_set_x_fraction(o, 0);        /* the fractions of his place cleared */
    object_set_y_fraction(o, 0);
    if (mark_beside(PROBE_RIGHT, PROBE_NEAR)) {
        climb_land_right();
        return;
    }
    if (mark_beside(PROBE_LEFT, PROBE_NEAR)) {
        climb_land_left();
        return;
    }
    g.climb_land_facing = o->facing_left;
    /* The record reads this third probe on the left side, deeper down, and goes into the climb on the right side with it
       (an ordinary landing if he faces left, since the facing is kept in g.climb_land_facing). */
    if (mark_beside(PROBE_LEFT, PROBE_DEEP)) {
        climb_land_right();
        return;
    }
    if (o->facing_left == 1)
        climb_land_left();
    else
        player_land();
}

/*
 * @routine 01BA:522 RichterLandOnMarked
 * WHAT IT DOES: Lands on a marked floor: stands on it (the first column's row), sounds the landing when knocked back or at
 * full fall speed (and forces the pad for 6 frames), lets him go above the map, stops him; then a mark below him a step to
 * either side puts him on the climb that way, at its tile's edge, going on with the attack if he was attacking; otherwise an
 * ordinary landing.
 * WAITS: no.
 */
void player_land_on_marked(void)
{
    Object *o = richter();

    object_add_px_y_in_screen(o, -(int)g.column_row[0]);
    land_on_mark();
}

/*
 * @routine 01BA:514 RichterLandOnMarkedFeet
 * WHAT IT DOES: Lands on the mark under his feet: his Y set 8 below where the read met it (`row`, the read's row in its
 * tile), then as RichterLandOnMarked from its sound on.
 * WAITS: no.
 */
void player_land_on_marked_feet(uint8_t row)
{
    Object *o = richter();

    object_add_px_y_in_screen(o, (int)(MARKED_LIFT - row));
    land_on_mark();
}

/*
 * @routine 01BA:4E9 RichterLandAttacking
 * WHAT IT DOES: Lands while attacking: state 0, the attack going on in the standing attack's animation for its kind; stands
 * when it has ended, else stops.
 * WAITS: no.
 */
void player_land_attacking(void)
{
    Object *o = richter();

    player_pad_overrides_off();
    g.jump_kind = 0;
    o->state = STATE_STAND;
    o->animation = player_land_attack_animation(g.attack_kind);
    if (player_animation_ended_after_tick())
        player_stand();
    else
        player_stop_moving();
}

/*
 * @routine 01BA:485 RichterLandHard
 * WHAT IT DOES: A hard landing, at full fall speed or out of a knock-back: slots 1 and 2 to kind 4; an attack lands as
 * RichterLandAttacking; else sound 2 and the landing crouch (state 10, animation 7), a knock-back sliding on backward unless
 * pushed; at step 1 (an attack's step), the crouch's animation while it runs, then a plain crouch (state 2) with down forced
 * for 16 frames.
 * WAITS: no.
 */
void player_land_hard(void)
{
    Object *o = richter();
    uint8_t jump_kind;

    player_pad_overrides_off();
    player_replace_slots_one_two();
    if (g.attack_kind != 0) {
        player_land_attacking();
        return;
    }
    sound_play(SOUND_LAND);
    if (SUBSTATE(o) == STEP_ATTACK) {
        o->animation = ANIMATION_CROUCH_ATTACK_LAND;
        if (!player_animation_ended_after_tick()) {
            o->state = STATE_CROUCH;
            player_stop_moving();
            PAD_FORCE_FRAMES(o) = LAND_FORCE_FRAMES;
            PAD_FORCED(o) = LAND_FORCE_PAD;
            return;
        }
    }
    o->state = STATE_LAND_CROUCH;
    SUBSTATE(o) = 0;
    player_animation_set(ANIMATION_LAND_CROUCH);
    jump_kind = g.jump_kind;
    g.jump_kind = 0;
    if (!(jump_kind & JUMP_KNOCKED) || (g.player_push & PUSH_ON_FLOOR)) {
        player_stop_moving();
        return;
    }
    o->vy = 0;
    player_knock_speed_x(o->facing_left);
}

/*
 * @routine 01BA:457 RichterLand
 * WHAT IT DOES: Lands: hard at full fall speed; attacking, as RichterLandAttacking; out of a jump the way he faced, or any
 * plain jump, he stands; out of a knock-back, hard.
 * WAITS: no.
 */
void player_land(void)
{
    Object *o = richter();

    if (at_fall_top_speed(o)) {
        player_land_hard();
        return;
    }
    if (SUBSTATE(o) == STEP_ATTACK) {
        player_land_attacking();
        return;
    }
    if (!(g.jump_kind & JUMP_WAY_FACED) && g.jump_kind != 0) {
        player_land_hard();
        return;
    }
    player_stand();
}

/*
 * @routine 01BA:451 RichterLandOnColumn
 * WHAT IT DOES: Lands on the floor at a column: lifted out of it, g.whip_struck cleared, then as RichterLand.
 * WAITS: no.
 */
void player_land_on_column(uint8_t column)
{
    player_lift_by_column(column);
    g.whip_struck = 0;
    player_land();
}

/* The marked floor, or marked ground under his feet, that lands him on the climb beside it. True when he landed. */
static bool air_marked_landing(void)
{
    uint8_t row = 0;

    if (player_on_marked_floor()) {
        player_land_on_marked();
        return true;
    }
    if (player_on_marked_under_feet(&row)) {
        player_land_on_marked_feet(row);
        return true;
    }
    return false;
}

/* What the air's steps 0 and 1 do about the floor while he is not rising: the landings, and the debris. True when he landed. */
static bool air_floor(void)
{
    uint8_t column;

    if (richter()->vy < 0)
        return false;
    if (air_landing(&column)) {
        player_land_on_column(column);
        return true;
    }
    if (air_marked_landing())
        return true;
    player_debris_on_marked_columns();
    return false;
}

/*
 * @routine 01BA:163 RichterStateFall
 * WHAT IT DOES: State 4, falling: lands on a floor whose column answers 0; once OBJ_FALL_DRIFT_DELAY runs out drifts by
 * facing; debris on marked columns; lands on a marked floor or marked ground; gravity at $0048 a frame to $0700; at step 0 the
 * item may be used (an attack in the air), at step 1 (attacking) the attack runs to its end, frame $12, step 0.
 * WAITS: no.
 */
void player_state_fall(void)
{
    Object *o = richter();
    uint8_t column;

    if (air_landing(&column)) {
        player_land_on_column(column);
        return;
    }
    if (FALL_DRIFT_DELAY(o) != 0 && --FALL_DRIFT_DELAY(o) == 0)
        o->vx = player_fall_drift_speed(o->facing_left);
    player_debris_on_marked_columns();
    if (air_marked_landing())
        return;
    object_pull_down(o, FALL_PULL, FALL_TOP_SPEED);
    if (SUBSTATE(o) == STEP_PLAIN) {
        player_note_item_press();
        if (player_use_item())
            player_air_attack();
        return;
    }
    if (!player_animation_wait())
        return;
    o->frame = FRAME_AIR_ATTACK_END;
    SUBSTATE(o) = STEP_PLAIN;
    g.attack_kind = 0;
}

/*
 * @routine 01BA:256 RichterAirStep1
 * WHAT IT DOES: The air's step 1, an attack in the air: the pad's turn if he has not turned and his animation is before step
 * 3; while falling, the landings and the debris; gravity; when the attack's animation ends, frame $12, step 0, no attack.
 * WAITS: no.
 */
static void air_step1(void)
{
    Object *o = richter();

    if (g.air_turn_count == 0 && ANIMATION_AT(o) < TURN_UNTIL_BAND)
        player_air_control();
    if (air_floor())
        return;
    player_fall_gravity();
    if (!player_animation_wait())
        return;
    g.attack_kind = 0;
    o->frame = FRAME_AIR_ATTACK_END;
    SUBSTATE(o) = STEP_PLAIN;
}

/* Whether a new press of the jump button is a knock-back now: in a plain jump (jump kind 0) not carrying him the way he faces,
   while the animation is at its step 0 with the frame's timer below 8, or at its step 1. */
static bool knock_back_pressed(void)
{
    Object *o = richter();
    int whole = o->vx >> 8;             /* the whole part of the speed, signed */
    bool backward = true;

    if (g.jump_kind != 0)
        return false;
    if (whole != 0) {
        /* The reference (richter_fall.c RichterAirStep0) takes bit 2 of the speed's whole part, against the facing: it is
           backward when they differ. That is the way he moves only while the whole part is -4 to 3, and nothing here bounds it
           (the camera adds g.push_x to the speed, player_camera.c), so no test of the speed's sign gives the same on every
           speed; the reference's test is kept. */
        backward = ((whole & 4) != 0) != (o->facing_left != 0);
    }
    if (!backward || ANIMATION_AT(o) >= KNOCK_BAND)
        return false;
    if (ANIMATION_AT(o) != 1 && ANIMATION_TIMER(o) >= KNOCK_TIMER_LIMIT)
        return false;
    return (g.pad_pressed & PAD_JUMP_BIT) != 0;
}

/*
 * @routine 01BA:3E6 RichterAirStep0
 * WHAT IT DOES: The air's step 0: in a plain jump not carrying him the way he faces, within the first moments of the
 * animation, a new press of the jump button is a knock-back (RichterKnockBack); otherwise the pad's turn if he has not turned,
 * the landings and the debris while falling as RichterAirStep1, gravity, the animation, and the item's use (an attack in the
 * air).
 * WAITS: no.
 */
static void air_step0(void)
{
    if (knock_back_pressed()) {
        player_knock_back();
        return;
    }
    if (g.air_turn_count == 0)
        player_air_control();
    if (air_floor())
        return;
    player_fall_gravity();
    player_animation_tick();
    player_note_item_press();
    if (player_use_item())
        player_air_attack();
}

/*
 * @routine 01BA:29E RichterAirStep2
 * WHAT IT DOES: The air's step 2: falls with gravity until the animation ends; then script $0C, the animation timer $40, no
 * speed, and step 3.
 * WAITS: no.
 */
static void air_step2(void)
{
    Object *o = richter();

    player_fall_gravity();
    if (!player_animation_wait())
        return;
    player_start_hit_script(SCRIPT_HURT_FALL_END);
    ANIMATION_TIMER(o) = HURT_FALL_TIMER;
    player_stop_moving();
    SUBSTATE(o)++;
}

/*
 * @routine 01BA:2B5 RichterAirStep3
 * WHAT IT DOES: The air's step 3: shows one of two frames by bit 1 of the timer (OBJ_HURT_TIMER, here counting down from $40)
 * and counts it down; at its end script 9, the hit timer 1 ($28 unless slot 5 holds kind $11), the item's first use set, the
 * item's animation, step 0 (1 when slot 5 holds kind $0D), and the hitbox on.
 * WAITS: no.
 */
static void air_step3(void)
{
    Object *o = richter();

    o->frame = player_air_step3_frame((ANIMATION_TIMER(o) >> 1) & 1);
    if (--ANIMATION_TIMER(o) != 0)
        return;
    player_start_hit_script(SCRIPT_FLICKER_END);
    HIT_TIMER(o) = FLICKER_SHORT_HIT_TIMER;
    if (g.objects[SLOT_FIVE].kind != KIND_SHORT)
        HIT_TIMER(o) = FLICKER_END_HIT_TIMER;
    g.item_first_use = 1;
    player_animation_set(player_air_step3_animation(ITEM_IN_HAND));
    SUBSTATE(o) = 0;
    o->hitbox_on = 1;
    if (g.objects[SLOT_FIVE].kind == KIND_NEXT_STEP)
        SUBSTATE(o)++;
}

/*
 * @routine 01BA:3BD RichterStateAir
 * WHAT IT DOES: States 3, 11 and 12, in the air: runs the step's handler (the four words of the original's table by step: RichterAirSteps).
 * WAITS: no.
 */
void player_state_air(void)
{
    switch (SUBSTATE(richter())) {
    case STEP_PLAIN:
        air_step0();
        break;
    case STEP_ATTACK:
        air_step1();
        break;
    case STEP_HURT_FALL:
        air_step2();
        break;
    case STEP_HURT_END:
        air_step3();
        break;
    default:
        /* RichterAirSteps (the disc, sector $1BA offset $3C3, richter_fall.c RichterStateAir) has four words, ABE6 AA56 AA9E
           AAB5 (steps 0 to 3: air_step0, 1, 2, 3); the word after them is 88AD, not code of the overlay. */
        fprintf(stderr, "player_state_air: step %u, the table has 4 steps (0 to 3)\n", (unsigned)SUBSTATE(richter()));
        exit(1);
    }
}

/*
 * @routine 01BA:65E RichterStateLandCrouch
 * WHAT IT DOES: State 10, the crouch a hard landing ends in: falls if the footing goes; else stands on the floor (stopped at a
 * ledge) and, when the animation ends, crouches (state 2, step 0).
 * WAITS: no.
 */
void player_state_land_crouch(void)
{
    Object *o = richter();

    player_read_columns();
    if (player_has_no_footing()) {
        player_to_fall();
        FALL_DRIFT_DELAY(o) = FALL_NO_DRIFT;
        return;
    }
    player_land_on_floor();
    if (player_ledge_check().kind != LEDGE_NONE)
        player_stop_x();
    if (!player_animation_wait())
        return;
    player_stop_x();
    o->state = STATE_CROUCH;
    SUBSTATE(o) = 0;
}
