/*
 * player_hurt.c: Richter's reaction to a hit: state 9 and its twelve steps (docs: richter-survey.md section 2, "State 9").
 *
 * When a hit is taken the state machine keeps the state and the step he was in (STATE_BEFORE_HIT, STEP_BEFORE_HIT), makes
 * the state 9, step 0, and starts the hit's script. Step 0 (player_hurt_start) works out which way the hit throws him and
 * chooses the reaction by the hit's kind and by the state he was in; the later steps are the knock up, the throw, the fall
 * to the floor, the slide and the stand-up. The reaction ends by giving back the state and the step (resume), or by
 * crouching or standing him.
 *
 * Which step runs which handler, and which reaction each state starts, are tables of the overlay, read through
 * data/player_hurt_tables.h. The original's hit sounds and effects name the sound driver's X and Y registers; here they are
 * the plain sound commands.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/player_hurt_tables.h"
#include "player/player_hurt.h"
#include "player/player_internal.h"
#include "player/player_state.h"
#include "player/player_place.h"

enum {
    /* the objects Richter's overlay keeps beside him, slots 1 and 2 */
    SLOT_FIRST_EXTRA = 1, SLOT_LAST_EXTRA = 2, KIND_KEPT_A = 1, KIND_KEPT_B = 2, KIND_REPLACED = 4,
    /* the sounds */
    SOUND_HURT_LAND = 0x4A, SOUND_HIT = 0x62, SOUND_HIT_EFFECT_20 = 0x12, SOUND_HIT_EFFECT_40 = 0x24,
    SOUND_THROWN = 0x63, SOUND_THROWN_LAND = 0x02,
    /* the hit's bits: its kind in bits 0 to 2, the effects in bits 4 to 6 */
    HIT_KINDS = 0x07, HIT_LOW_BITS = 0x03, HIT_LOW_ONE = 1, HIT_SILENT = 0x60,
    HIT_EFFECT_10 = 0x10, HIT_EFFECT_20 = 0x20, HIT_EFFECT_40 = 0x40,
    HIT_KIND_THREE = 3, HIT_KIND_FOUR = 4, HIT_KIND_FIVE = 5, HIT_KIND_SPIKE = 6, HIT_SPIKE_BECOMES = 2,
    /* the hit effects */
    EFFECT_10_KIND = 1, EFFECT_10_TIMER = 0x0A, EFFECT_10_SCRIPT = 0x0A, EFFECT_20_SCRIPT = 0x01,
    EFFECT_40_SCRIPT = 0x17, SLOW_TIMER = 0x01FF,
    /* the steps of this state */
    STEP_ATTACKING = 1, STEP_KNOCKED_UP = 2, STEP_RESUME = 3, STEP_DOWN = 6, STEP_THROWN_THREE = 7,
    STEP_THROWN_FOUR = 9, STEP_THROWN_LAST = 0x0A, STEP_SLIDE = 1, STEP_SLIDE_LOW = 0x0B,
    /* frames and animations */
    FRAME_CROUCHED = 0x0E, FRAME_KNOCKED_UP = 0x46, FRAME_SLIDE = 0x72, SLIDE_FRAMES = 8, RESUME_FRAMES = 0x20,
    ANIM_DOWN = 0x1E, ANIM_THROWN = 0x1F, ANIM_THROWN_LAND_STOPPED = 0x20, ANIM_THROWN_LAND = 0x21,
    ANIMATION_STOPPED = 0xFF,
    /* speeds (8.8); the *_WHOLE ones are the speed's whole part (pixels a frame), set with the fraction left (set_fall_whole) */
    KNOCK_UP = 0xFC00, IN_AIR_UP = -0x0300, KIND_FIVE_UP = -0x0500, THROWN_AIR_UP = 0xFE50, THROWN_GROUND_UP = 0xFC50,
    THROWN_FOUR_UP = 0xF980, THROWN_FOUR_RIGHT = 0x0380, HELD_FALL_WHOLE = 0x02, HURT_FALL_WHOLE = 0x07,
    FIRST_CLIMB_STATE = 5, WAVE_EVERY_EIGHTH = 0x07
};

static void set_velocity_y(Object *o, uint16_t speed)
{
    o->vy = (int16_t)speed;
}

static void set_velocity_x(Object *o, uint16_t speed)
{
    o->vx = (int16_t)speed;
}

/*
 * @routine 01BA:70E RichterClearSlotKindFour
 * WHAT IT DOES: Empties an object slot and gives it kind 4.
 * WAITS: no.
 */
static void clear_slot_kind_four(unsigned slot)
{
    object_clear(slot);
    g.objects[slot].kind = KIND_REPLACED;
}

/*
 * @routine 01BA:6F3 RichterReplaceSlotsOneTwo
 * WHAT IT DOES: Gives object slots 1 and 2 kind 4, each emptied first, unless it holds kind 1 or 2.
 * WAITS: no.
 */
void player_replace_slots_one_two(void)
{
    unsigned slot;

    for (slot = SLOT_FIRST_EXTRA; slot <= SLOT_LAST_EXTRA; slot++) {
        uint8_t kind = g.objects[slot].kind;

        if (kind == KIND_KEPT_A || kind == KIND_KEPT_B)
            continue;
        clear_slot_kind_four(slot);
    }
}

/*
 * @routine 01BB:52C RichterHurtLandSound
 * WHAT IT DOES: Slots 1 and 2 to kind 4, then sound $4A.
 * WAITS: no.
 */
static void hurt_land_sound(void)
{
    player_replace_slots_one_two();
    sound_play(SOUND_HURT_LAND);
}

/*
 * @routine 01BB:565 RichterKnockSpeedX
 * WHAT IT DOES: Gives him one pixel a frame of X speed: left for side 0, right for side 1.
 * WAITS: no.
 */
void player_knock_speed_x(unsigned side)
{
    set_velocity_x(richter(), player_table16(PT_KNOCK_SPEEDS_X, side));
}

/*
 * @routine 01BB:562 RichterKnockSpeedXFromHit
 * WHAT IT DOES: The knock speed for the side the hit throws him to (KNOCK_RIGHT).
 * WAITS: no.
 */
static void knock_speed_x_from_hit(void)
{
    player_knock_speed_x(KNOCK_RIGHT(richter()));
}

/*
 * @routine 01BB:592 RichterHurtToCrouch
 * WHAT IT DOES: Ends a reaction in a crouch: the crouched frame, the animation stopped, no speed, state 2 at step 0.
 * WAITS: no.
 */
static void hurt_to_crouch(void)
{
    Object *o = richter();

    o->frame = FRAME_CROUCHED;
    ANIMATION_TIMER(o) = ANIMATION_STOPPED;
    player_stop_moving();
    o->state = STATE_CROUCH;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01BB:38E RichterHitEffects
 * WHAT IT DOES: What a hit does besides hurting, by bits 4 to 6 of the hit taken, the first set of them in that order;
 * then the hit is cleared. Bit 4: slots 1 and 2 emptied and made kind 1, slot 1's timer $0A, script $0A. Bit 5: sound $12,
 * the hold counted up, script 1. Bit 6: sound $24, the scroll's slow timer set to $01FF, script $17.
 * WAITS: no.
 */
static void hit_effects(void)
{
    Object *o = richter();
    uint8_t script;

    if (o->hit_taken & HIT_EFFECT_10) {
        object_clear(SLOT_FIRST_EXTRA);
        object_clear(SLOT_LAST_EXTRA);
        g.objects[SLOT_FIRST_EXTRA].kind = EFFECT_10_KIND;
        g.objects[SLOT_LAST_EXTRA].kind = EFFECT_10_KIND;
        g.objects[SLOT_FIRST_EXTRA].anim_timer = EFFECT_10_TIMER;
        script = EFFECT_10_SCRIPT;
    } else if (o->hit_taken & HIT_EFFECT_20) {
        sound_play(SOUND_HIT_EFFECT_20);
        g.held++;
        script = EFFECT_20_SCRIPT;
    } else if (o->hit_taken & HIT_EFFECT_40) {
        sound_play(SOUND_HIT_EFFECT_40);
        g.slow_timer = SLOW_TIMER;
        script = EFFECT_40_SCRIPT;
    } else {
        o->hit_taken = 0;
        return;
    }
    o->hit_taken = 0;
    player_start_hit_script(script);
}

/*
 * @routine 01BB:383 RichterHitSoundAndEffects
 * WHAT IT DOES: Sound $62 for a hit with neither bit 5 nor bit 6 set, then the hit's effects.
 * WAITS: no.
 */
static void hit_sound_and_effects(void)
{
    if (!(richter()->hit_taken & HIT_SILENT))
        sound_play(SOUND_HIT);
    hit_effects();
}

/*
 * @routine 01BB:5AE RichterHurtResume
 * WHAT IT DOES: The reaction's step 3 (a hit on a ledge): shows the hurt frame for the state he was hit in, and when the
 * hold's frames run out gives back that state and its step; when the step given back is 1 (an item crash on the ledge) the
 * crash ends.
 * WAITS: no.
 */
static void hurt_resume(void)
{
    Object *o = richter();
    uint8_t index = (uint8_t)((uint8_t)(STATE_BEFORE_HIT(o) - FIRST_CLIMB_STATE) >> 1);

    o->frame = player_table8(PT_HURT_RESUME_FRAMES, index);
    if (--HIT_FRAMES(o) != 0)
        return;
    o->state = STATE_BEFORE_HIT(o);
    SUBSTATE(o) = STEP_BEFORE_HIT(o);
    if (STEP_BEFORE_HIT(o) == STEP_ATTACKING)
        player_end_item_crash();
}

/*
 * @routine 01BB:2EB RichterHurtKnockUp
 * WHAT IT DOES: Knocks him up: Y speed $FC00, step 2, frame $46, then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_knock_up(void)
{
    Object *o = richter();

    set_velocity_y(o, KNOCK_UP);
    SUBSTATE(o) = STEP_KNOCKED_UP;
    o->frame = FRAME_KNOCKED_UP;
    hit_sound_and_effects();
}

/*
 * @routine 01BB:302 RichterHurtDown
 * WHAT IT DOES: Puts him down: step 6 with animation $1E, then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_down(void)
{
    SUBSTATE(richter()) = STEP_DOWN;
    player_animation_set(ANIM_DOWN);
    hit_sound_and_effects();
}

/*
 * @routine 01BB:2DB RichterHurtFromStand
 * WHAT IT DOES: A hit while standing or walking: he is put down when the hit's low bits are 1 and he was not attacking;
 * otherwise knocked up.
 * WAITS: no.
 */
static void hurt_from_stand(void)
{
    Object *o = richter();

    if (STEP_BEFORE_HIT(o) != STEP_ATTACKING && (o->hit_taken & HIT_LOW_BITS) == HIT_LOW_ONE)
        hurt_down();
    else
        hurt_knock_up();
}

/*
 * @routine 01BB:30F RichterHurtFromCrouch
 * WHAT IT DOES: A hit while crouched: knocked up unless at step 0; otherwise a slide, step $0B when the hit's low bits are
 * 1, else step 1, with frame $72 for 8 frames; then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_from_crouch(void)
{
    Object *o = richter();

    if (STEP_BEFORE_HIT(o) != 0) {
        hurt_knock_up();
        return;
    }
    SUBSTATE(o) = ((o->hit_taken & HIT_LOW_BITS) == HIT_LOW_ONE) ? STEP_SLIDE_LOW : STEP_SLIDE;
    o->frame = FRAME_SLIDE;
    HIT_FRAMES(o) = SLIDE_FRAMES;
    hit_sound_and_effects();
}

/*
 * @routine 01BB:333 RichterHurtInAir
 * WHAT IT DOES: A hit in the air or in the hit's own state: knocked up, at Y speed $FD00.
 * WAITS: no.
 */
static void hurt_in_air(void)
{
    Object *o = richter();

    hurt_knock_up();
    o->vy = IN_AIR_UP;
}

/*
 * @routine 01BB:341 RichterHurtClimbKindFive
 * WHAT IT DOES: A hit of kind 5 while climbing: nudged off by the second table for states 5 and 7, the first for 6 and 8;
 * knocked up at Y speed $FB00.
 * WAITS: no.
 */
static void hurt_climb_kind_five(void)
{
    Object *o = richter();

    if (!(STATE_BEFORE_HIT(o) & 0x01))
        player_nudge_b();
    else
        player_nudge_a();
    hurt_knock_up();
    o->vy = KIND_FIVE_UP;
}

/*
 * @routine 01BB:35D RichterHurtWhileClimbing
 * WHAT IT DOES: A hit in states 5 to 8: kind 5 as hurt_climb_kind_five; at the steps of the state a table marks (2 to 4) as
 * a hit while standing; otherwise he is held for $20 frames at step 3 (resume), then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_while_climbing(void)
{
    Object *o = richter();

    if ((o->hit_taken & HIT_KINDS) == HIT_KIND_FIVE) {
        hurt_climb_kind_five();
        return;
    }
    if (player_table8(PT_CLIMB_STEPS_HURT_AS_STANDING, STEP_BEFORE_HIT(o)) != 0) {
        hurt_from_stand();
        return;
    }
    HIT_FRAMES(o) = RESUME_FRAMES;
    SUBSTATE(o) = STEP_RESUME;
    hit_sound_and_effects();
}

/* The end both throws share: the step, animation $1F, the way above the map closed, sound $63, then the hit's effects (not
   the hit's own sound). */
static void thrown_end(uint8_t step)
{
    SUBSTATE(richter()) = step;
    player_animation_set(ANIM_THROWN);
    g.may_leave_top = 0;
    sound_play(SOUND_THROWN);
    hit_effects();
}

/*
 * @routine 01BB:3E1 RichterHurtKindThree
 * WHAT IT DOES: A hit of kind 3 throws him: up at $FE50 if he was in the air, else lifted three pixels and up at $FC50;
 * across at $FD80 or $0280 by KNOCK_RIGHT; step 7.
 * WAITS: no.
 */
static void hurt_kind_three(void)
{
    Object *o = richter();

    if (player_table8(PT_HURT_FROM_AIR_STATES, STATE_BEFORE_HIT(o)) != 0) {
        set_velocity_y(o, THROWN_AIR_UP);
    } else {
        player_lift_three();
        set_velocity_y(o, THROWN_GROUND_UP);
    }
    set_velocity_x(o, player_table16(PT_THROW_SPEEDS_X, KNOCK_RIGHT(o)));
    thrown_end(STEP_THROWN_THREE);
}

/*
 * @routine 01BB:439 RichterHurtKindFour
 * WHAT IT DOES: A hit of kind 4 throws him: up at $F980, lifted three pixels, right at $0380; step 9.
 * WAITS: no.
 */
static void hurt_kind_four(void)
{
    Object *o = richter();

    set_velocity_y(o, THROWN_FOUR_UP);
    player_lift_three();
    set_velocity_x(o, THROWN_FOUR_RIGHT);
    thrown_end(STEP_THROWN_FOUR);
}

/* Reads the columns when asked and looks for a floor under him; with none, moves him a pixel down and looks again. These
   are the standing checks of the hurt steps. True when a floor was found. */
static bool floor_under_or_below(bool read_first)
{
    Object *o = richter();

    if (read_first)
        player_read_columns();
    if (player_floor_check(NULL))
        return true;
    player_place_y_add(o, 1);
    player_read_columns();
    return player_floor_check(NULL);
}

/*
 * @routine 01BB:245 RichterHurtStart
 * WHAT IT DOES: The hit's step 0: stands him on a floor a pixel below if there is one, clears the player bytes the hit ends
 * (the attack, the hold, the slow timer, the jump), works out which way the hit throws him (KNOCK_RIGHT: 1 when the object
 * that hit him lies left of him), and goes on by the hit's kind (3 and 4 throw him) or else by the state he was hit in. A
 * spike (kind 6) throws him back from his facing and is taken as kind 2.
 * WAITS: no.
 */
static void hurt_start(void)
{
    Object *o = richter();
    uint8_t kind;

    if (floor_under_or_below(true))
        player_land_on_floor();
    player_pad_overrides_off();
    g.attack_kind = 0;
    g.held = 0;
    g.held_count = 0;
    g.slow_timer = 0;
    g.jump_kind = 0;
    KNOCK_RIGHT(o) = o->facing_left;
    kind = o->hit_taken & HIT_KINDS;
    if (kind == HIT_KIND_SPIKE) {
        o->hit_taken = HIT_SPIKE_BECOMES;
    } else {
        const Object *hitter = &g.objects[HIT_BY_SLOT(o)];

        KNOCK_RIGHT(o) = 0;
        if (object_px_x(hitter) >= 0x100) {
            if (object_px_x(hitter) & 0x8000)
                KNOCK_RIGHT(o) = 1;
        } else if (object_px_x_in_screen(hitter) < object_px_x_in_screen(o)) {
            KNOCK_RIGHT(o) = 1;
        }
    }
    kind = o->hit_taken & HIT_KINDS;
    if (kind == HIT_KIND_THREE) {
        hurt_kind_three();
        return;
    }
    if (kind == HIT_KIND_FOUR) {
        hurt_kind_four();
        return;
    }
    player_stop_moving();
    switch (player_hurt_reaction(STATE_BEFORE_HIT(o))) {
    case HURT_REACTION_FROM_STAND:
        hurt_from_stand();
        break;
    case HURT_REACTION_FROM_CROUCH:
        hurt_from_crouch();
        break;
    case HURT_REACTION_IN_AIR:
        hurt_in_air();
        break;
    case HURT_REACTION_WHILE_CLIMBING:
        hurt_while_climbing();
        break;
    }
}

/*
 * @routine 01BB:457 RichterHurtThrown
 * WHAT IT DOES: The throw's steps 7 and 9: falls with gravity and the animation until, on the first screen row and falling,
 * a floor is under him whose column does not read solid $0E below; then he stands on it (his Y less the column's row),
 * stops, slots 1 and 2 go to kind 4, and the next step starts with animation $20 (and sound 2) if the animation had
 * stopped, else $21, with its X speed by KNOCK_RIGHT (right from step $0A).
 * WAITS: no.
 */
static void hurt_thrown(void)
{
    Object *o = richter();
    bool landed = false;
    uint8_t column = 0;

    player_read_columns();
    if (object_px_y(o) < 0x100 && o->vy >= 0) {
        if (player_floor_check(&column))
            landed = !player_solid_under_column(column);
        if (!landed)
            player_debris_on_marked_columns();
    }
    if (!landed) {
        player_fall_gravity();
        player_animation_tick();
        return;
    }
    player_place_y_add(o, -(int)g.column_row[column]);
    o->vy = 0;
    player_replace_slots_one_two();
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED) {
        sound_play(SOUND_THROWN_LAND);
        player_animation_set(ANIM_THROWN_LAND_STOPPED);
    } else {
        player_animation_set(ANIM_THROWN_LAND);
    }
    SUBSTATE(o)++;
    set_velocity_x(o, player_table16(PT_THROWN_LAND_SPEEDS_X, SUBSTATE(o) == STEP_THROWN_LAST ? 1 : KNOCK_RIGHT(o)));
}

/*
 * @routine 01BB:4C5 RichterHurtThrownLanded
 * WHAT IT DOES: The throw's steps 8 and $0A: slots 1 and 2 to kind 4 every eighth frame; while a floor is under him or a
 * pixel below, stands on it and, once the animation ends, crouches; with no floor goes back a step.
 * WAITS: no.
 */
static void hurt_thrown_landed(void)
{
    Object *o = richter();

    if (!(g.wave_counter & WAVE_EVERY_EIGHTH))
        player_replace_slots_one_two();
    if (!floor_under_or_below(true)) {
        SUBSTATE(o)--;
        return;
    }
    player_land_on_floor();
    if (!player_animation_wait())
        return;
    hurt_to_crouch();
}

/*
 * @routine 01BB:576 RichterHurtSlide
 * WHAT IT DOES: The slide's step: falls if no floor is under him or a pixel below; else stands on it and, when the hold's
 * frames run out, crouches.
 * WAITS: no.
 */
static void hurt_slide(void)
{
    Object *o = richter();

    if (!floor_under_or_below(false)) {
        player_to_fall();
        return;
    }
    player_land_on_floor();
    if (--HIT_FRAMES(o) != 0)
        return;
    hurt_to_crouch();
}

/*
 * @routine 01BB:574 RichterHurtSlideStart
 * WHAT IT DOES: The slide's first step: the knock speed, then as hurt_slide.
 * WAITS: no.
 */
static void hurt_slide_start(void)
{
    knock_speed_x_from_hit();
    hurt_slide();
}

/*
 * @routine 01BB:5D7 RichterHurtHoldFrame
 * WHAT IT DOES: Runs the animation's time but keeps the frame he shows; stands him when it ends.
 * WAITS: no.
 */
static void hurt_hold_frame(void)
{
    Object *o = richter();
    uint8_t shown = o->frame;

    player_animation_tick();
    o->frame = shown;
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        player_stand();
}

/*
 * @routine 01BB:5ED RichterHurtDownStep
 * WHAT IT DOES: The step he is down in (6): falls if no floor is under him or a pixel below; else stands on it; while held
 * keeps the frame as hurt_hold_frame, else runs the animation and stands him when it ends.
 * WAITS: no.
 */
static void hurt_down_step(void)
{
    if (!floor_under_or_below(false)) {
        player_to_fall();
        return;
    }
    player_land_on_floor();
    if (g.held != 0) {
        hurt_hold_frame();
        return;
    }
    if (player_animation_ended_after_tick())
        player_stand();
}

/* Sets the whole part of the Y speed (8.8) to `whole`, the fraction kept: live here, for the speed has been falling (gravity adds to
   its fraction every frame), and the original wrote the high byte alone: kept live. */
static void set_fall_whole(Object *o, int whole)
{
    o->vy = (int16_t)(whole * 0x100 + (o->vy & 0xFF));
}

/*
 * @routine 01BB:534 RichterHurtLandOnMarked
 * WHAT IT DOES: The knock lands on a marked floor: held, Y speed $0200 and the landing's sound (sounded twice, as the
 * original does); else full fall speed and an ordinary landing on the marked floor.
 * WAITS: no.
 */
static void hurt_land_on_marked(void)
{
    Object *o = richter();

    if (g.held != 0) {
        set_fall_whole(o, HELD_FALL_WHOLE);
        hurt_land_sound();
        hurt_land_sound();
        return;
    }
    set_fall_whole(o, HURT_FALL_WHOLE);
    player_land_on_marked();
}

/*
 * @routine 01BB:541 RichterHurtLandOnMarkedFeet
 * WHAT IT DOES: As hurt_land_on_marked for marked ground under his feet: held, Y speed $0200 and the landing's sound
 * (twice); else full fall speed and the ordinary landing on marked ground under the feet.
 * WAITS: no.
 */
static void hurt_land_on_marked_feet(uint8_t row)
{
    Object *o = richter();

    if (g.held != 0) {
        set_fall_whole(o, HELD_FALL_WHOLE);
        hurt_land_sound();
        hurt_land_sound();
        return;
    }
    set_fall_whole(o, HURT_FALL_WHOLE);
    player_land_on_marked_feet(row);
}

/*
 * @routine 01BB:4ED RichterHurtKnocked
 * WHAT IT DOES: The knock's steps 2, 4 and 5: the knock speed; while falling, lands on a floor whose column does not read
 * solid $0E below (held: at Y speed $0200 and then the landing's sound; else at full fall speed), or on a marked floor or
 * marked ground; else debris on marked columns; gravity pulls him down in every case that does not land.
 * WAITS: no.
 */
static void hurt_knocked(void)
{
    Object *o = richter();

    knock_speed_x_from_hit();
    if (o->vy >= 0) {
        uint8_t column, feet_row;

        player_read_columns();
        if (player_floor_check(&column) && !player_solid_under_column(column)) {
            if (g.held == 0) {
                set_fall_whole(o, HURT_FALL_WHOLE);
                player_land_on_column(column);
                return;
            }
            set_fall_whole(o, HELD_FALL_WHOLE);
            player_land_on_column(column);
            hurt_land_sound();
            return;
        }
        if (player_on_marked_floor()) {
            hurt_land_on_marked();
            return;
        }
        if (player_on_marked_under_feet(&feet_row)) {
            hurt_land_on_marked_feet(feet_row);
            return;
        }
        player_debris_on_marked_columns();
    }
    player_fall_gravity();
}

/*
 * @routine 01BB:227 RichterStateHurt
 * WHAT IT DOES: State 9, the hit's reaction: runs the handler of the step he is in.
 * WAITS: no.
 */
void player_state_hurt(void)
{
    switch (player_hurt_step_kind(SUBSTATE(richter()))) {
    case HURT_STEP_START:
        hurt_start();
        break;
    case HURT_STEP_SLIDE_START:
        hurt_slide_start();
        break;
    case HURT_STEP_KNOCKED:
        hurt_knocked();
        break;
    case HURT_STEP_RESUME:
        hurt_resume();
        break;
    case HURT_STEP_DOWN:
        hurt_down_step();
        break;
    case HURT_STEP_THROWN:
        hurt_thrown();
        break;
    case HURT_STEP_THROWN_LANDED:
        hurt_thrown_landed();
        break;
    case HURT_STEP_SLIDE:
        hurt_slide();
        break;
    }
}
