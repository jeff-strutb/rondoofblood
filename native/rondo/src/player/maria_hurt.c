/*
 * maria_hurt.c: Maria's reaction to a hit: state 9 and its twelve steps.
 *
 * As Richter's (player_hurt.c): when a hit is taken the state machine keeps the state and the step she was in
 * (STATE_BEFORE_HIT, STEP_BEFORE_HIT), makes the state 9, step 0, and starts the hit's script. Step 0 (maria_hurt_start) works
 * out which way the hit throws her and chooses the reaction by the hit's kind and by the state she was in; the later steps are
 * the knock up, the throw, the fall to the floor, the slide and the stand-up. Hers have her own numbers, her states 0 to $11
 * (item 4's and the pad sequence's too), and, from the hold, a landing on a marked floor that never ends in the original
 * (maria_hurt_held_landing).
 *
 * Which step runs which handler, and which reaction each state starts, are tables of her overlay, read through
 * data/maria_hurt_tables.h.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_hurt_tables.h"
#include "player/maria_hurt.h"
#include "player/player_internal.h"

#define KNOCK_FORWARD(o) ((o)->work_m)          /* OBJ_KNOCK_FORWARD: 1 when the hit knocks her the way she faces */

enum {
    /* the objects beside her, slots 1 and 2 */
    SLOT_FIRST_EXTRA = 1, SLOT_LAST_EXTRA = 2, SLOT_SEQUENCE = 0x0F,
    /* the hit's bits: its kind in bits 0 to 2, the effects in bits 4 to 6 */
    HIT_KINDS = 0x07, HIT_LOW_BITS = 0x03, HIT_LOW_ONE = 1, HIT_SILENT = 0x60,
    HIT_EFFECT_10 = 0x10, HIT_EFFECT_20 = 0x20, HIT_EFFECT_40 = 0x40,
    HIT_KIND_THREE = 3, HIT_KIND_FOUR = 4, HIT_KIND_FIVE = 5, HIT_KIND_SPIKE = 6, HIT_SPIKE_BECOMES = 2,
    /* the hit effects */
    EFFECT_10_KIND = 1, EFFECT_10_TIMER = 0x0A, EFFECT_10_SCRIPT = 0x0A, EFFECT_20_SCRIPT = 0x01,
    EFFECT_40_SCRIPT = 0x1C, SLOW_TIMER_LO = 0xFF, SLOW_TIMER_HI = 0x01,
    /* the sounds */
    SOUND_HIT = 0x66, SOUND_EFFECT_20 = 0x12, SOUND_EFFECT_40 = 0x24, SOUND_THROWN = 0x67, SOUND_THROWN_LAND = 0x02,
    SOUND_HURT_LAND = 0x4A,
    /* the steps of this state */
    STEP_ATTACKING = 1, STEP_KNOCKED_UP = 2, STEP_RESUME = 3, STEP_DOWN = 6, STEP_THROWN_THREE = 7, STEP_THROWN_FOUR = 9,
    STEP_SLIDE = 1, STEP_SLIDE_LOW = 0x0B, STEP_CLIMB_HOLD_A = 1, STEP_CLIMB_HOLD_B = 5,
    /* frames and animations */
    FRAME_CROUCHED = 0x1B, FRAME_SLIDE = 0x16, FRAME_CLIMB_HIT = 0x2C, SLIDE_FRAMES = 8, RESUME_FRAMES = 0x20,
    ANIMATION_KNOCKED = 0x22, ANIMATION_DOWN = 0x1A, ANIMATION_THROWN = 0x1B, ANIMATION_THROWN_LAND = 0x1D,
    ANIMATION_THROWN_HELD = 0x24, ANIMATION_STOPPED = 0xFF,
    /* speeds, as high bytes of the 8.8 speed unless a word */
    KNOCK_UP_HI = 0xFC, IN_AIR_UP_HI = 0xFE, KIND_FIVE_UP_HI = 0xFB, THROWN_UP_LO = 0x50, THROWN_AIR_UP_HI = 0xFE,
    THROWN_GROUND_UP_HI = 0xFC, THROWN_FOUR_UP = 0xF900, THROWN_FOUR_RIGHT = 0x0480, HELD_FALL_HI = 0x02,
    HURT_FALL_HI = 0x07, WAVE_EVERY_EIGHTH = 0x07
};

static void set_velocity_y(Object *o, uint16_t speed)
{
    o->vy_lo = (uint8_t)speed;
    o->vy_hi = (uint8_t)(speed >> 8);
}

static void set_velocity_x(Object *o, uint16_t speed)
{
    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01DF:60B MariaKnockSpeedX
 * WHAT IT DOES: Gives her the knock's X speed for the side the hit throws her to ($FF00 left, $0100 right).
 * WAITS: no.
 */
void maria_knock_speed_x(void)
{
    Object *o = richter();

    set_velocity_x(o, maria_knock_speed(KNOCK_RIGHT(o)));
}

/*
 * @routine 01DF:2A6 MariaHurtSide
 * WHAT IT DOES: Says which way the hit knocks her (KNOCK_RIGHT): a spike (kind 6, made kind 2) the way she faces; kind 4 to
 * the right; else away from the object that hit her (HIT_BY_SLOT) by its X: right when it lies left of her. KNOCK_FORWARD is 1
 * when that is the way she faces.
 * WAITS: no.
 */
void maria_hurt_side(void)
{
    Object *o = richter();
    uint8_t kind = o->hit_taken & HIT_KINDS;

    if (kind == HIT_KIND_SPIKE) {
        KNOCK_RIGHT(o) = o->facing_left;
        o->hit_taken = HIT_SPIKE_BECOMES;
    } else {
        KNOCK_RIGHT(o) = 0;
        if (kind == HIT_KIND_FOUR) {
            KNOCK_RIGHT(o) = 1;
        } else {
            const Object *hitter = &g.objects[HIT_BY_SLOT(o)];

            if (hitter->x_hi != 0) {
                if (hitter->x_hi & 0x80)
                    KNOCK_RIGHT(o) = 1;
            } else if (hitter->x_lo < o->x_lo) {
                KNOCK_RIGHT(o) = 1;
            }
        }
    }
    KNOCK_FORWARD(o) = (KNOCK_RIGHT(o) ^ o->facing_left) & 0x01;
}

/*
 * @routine 01DF:409 MariaHitEffects
 * WHAT IT DOES: What a hit does besides hurting, by bits 4 to 6 of the hit taken, the first set of them in that order; then the
 * hit is cleared. Bit 4: slots 1 and 2 emptied and made kind 1 (slot 1's timer $0A), script $0A. Bit 5: sound $12, the hold
 * counted up, script 1. Bit 6: sound $24, the scroll's slow timer set to $01FF, script $1C.
 * WAITS: no.
 */
void maria_hit_effects(void)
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
        sound_play(SOUND_EFFECT_20);
        g.held++;
        script = EFFECT_20_SCRIPT;
    } else if (o->hit_taken & HIT_EFFECT_40) {
        sound_play(SOUND_EFFECT_40);
        g.slow_timer_lo = SLOW_TIMER_LO;
        g.slow_timer_hi = SLOW_TIMER_HI;
        script = EFFECT_40_SCRIPT;
    } else {
        o->hit_taken = 0;
        return;
    }
    o->hit_taken = 0;
    maria_start_hit_script(script);
}

/*
 * @routine 01DF:3FE MariaHitSoundAndEffects
 * WHAT IT DOES: Sound $66 for a hit with neither bit 5 nor bit 6 set, then the hit's effects.
 * WAITS: no.
 */
void maria_hit_sound_and_effects(void)
{
    if (!(richter()->hit_taken & HIT_SILENT))
        sound_play(SOUND_HIT);
    maria_hit_effects();
}

/*
 * @routine 01DF:37C MariaHurtKnockUp
 * WHAT IT DOES: Knocks her up: step 2, animation $22 (plus KNOCK_FORWARD), Y speed $FC00, then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_knock_up(void)
{
    Object *o = richter();

    SUBSTATE(o) = STEP_KNOCKED_UP;
    maria_animation_set((uint8_t)(ANIMATION_KNOCKED + KNOCK_FORWARD(o)));
    o->vy_lo = 0;
    o->vy_hi = KNOCK_UP_HI;
    maria_hit_sound_and_effects();
}

/*
 * @routine 01DF:397 MariaHurtDown
 * WHAT IT DOES: Puts her down: step 6 with animation $1A, then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_down(void)
{
    SUBSTATE(richter()) = STEP_DOWN;
    maria_animation_set(ANIMATION_DOWN);
    maria_hit_sound_and_effects();
}

/*
 * @routine 01DF:360 MariaHurtFromItem4
 * WHAT IT DOES: A hit in item 4's state ($10): item 4 ended, then knocked up.
 * WAITS: no.
 */
static void hurt_from_item4(void)
{
    maria_clear_slot5_as_kind9();
    hurt_knock_up();
}

/*
 * @routine 01DF:365 MariaHurtFromSequence
 * WHAT IT DOES: A hit in her pad sequence's move (state $11): its object in slot 15 emptied, then knocked up.
 * WAITS: no.
 */
static void hurt_from_sequence(void)
{
    object_clear(SLOT_SEQUENCE);
    hurt_knock_up();
}

/*
 * @routine 01DF:36C MariaHurtFromStand
 * WHAT IT DOES: A hit while standing or walking: she is put down when the hit's low bits are 1 and she was not at step 1;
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
 * @routine 01DF:3A4 MariaHurtFromCrouch
 * WHAT IT DOES: A hit while crouched: knocked up unless at step 0; otherwise a slide, step $0B when the hit's low bits are 1
 * else step 1, frame $16 for 8 frames; then the hit's sound and effects.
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
    maria_hit_sound_and_effects();
}

/*
 * @routine 01DF:3C8 MariaHurtInAir
 * WHAT IT DOES: A hit in the air, on the ledge ahead or in the hit's own state: knocked up, at Y speed $FE00.
 * WAITS: no.
 */
static void hurt_in_air(void)
{
    Object *o = richter();

    hurt_knock_up();
    o->vy_lo = 0;
    o->vy_hi = IN_AIR_UP_HI;
}

/*
 * @routine 01DF:3D6 MariaHurtClimbKindFive
 * WHAT IT DOES: A hit of kind 5 on the ledge behind her: knocked up, at Y speed $FB00.
 * WAITS: no.
 */
static void hurt_climb_kind_five(void)
{
    Object *o = richter();

    hurt_knock_up();
    o->vy_lo = 0;
    o->vy_hi = KIND_FIVE_UP_HI;
}

/*
 * @routine 01DF:3E4 MariaHurtWhileClimbing
 * WHAT IT DOES: A hit on the ledge behind her (states 7 and 8): kind 5 as hurt_climb_kind_five; else frame $2C for $20
 * frames, step 3 (resume), then the hit's sound and effects.
 * WAITS: no.
 */
static void hurt_while_climbing(void)
{
    Object *o = richter();

    if ((o->hit_taken & HIT_KINDS) == HIT_KIND_FIVE) {
        hurt_climb_kind_five();
        return;
    }
    HIT_FRAMES(o) = RESUME_FRAMES;
    o->frame = FRAME_CLIMB_HIT;
    SUBSTATE(o) = STEP_RESUME;
    maria_hit_sound_and_effects();
}

/* The end both throws share: animation $1B (plus KNOCK_FORWARD), the step, the way above the map closed, sound $67, then the
   hit's effects (not the hit's own sound). */
static void thrown_end(uint8_t step)
{
    Object *o = richter();

    maria_animation_set((uint8_t)(ANIMATION_THROWN + KNOCK_FORWARD(o)));
    SUBSTATE(o) = step;
    g.may_leave_top = 0;
    sound_play(SOUND_THROWN);
    maria_hit_effects();
}

/*
 * @routine 01DF:45C MariaHurtKindThree
 * WHAT IT DOES: A hit of kind 3 throws her: stopped; in the air (by what MariaHurtThrowKinds says of the state she was hit
 * in) up at $FE50, else (item 4's state ended first) lifted three pixels and up at $FC50; across by MariaThrowSpeedsX; step 7.
 * WAITS: no.
 */
static void hurt_kind_three(void)
{
    Object *o = richter();
    uint8_t kind;

    maria_stop_moving();
    kind = maria_hurt_throw_kind(STATE_BEFORE_HIT(o));
    if (kind != MARIA_THROW_GROUND && kind != MARIA_THROW_ITEM4) {
        o->vy_lo = THROWN_UP_LO;
        o->vy_hi = THROWN_AIR_UP_HI;
    } else {
        if (kind == MARIA_THROW_ITEM4)
            maria_clear_slot5_as_kind9();
        maria_lift_three();
        o->vy_lo = THROWN_UP_LO;
        o->vy_hi = THROWN_GROUND_UP_HI;
    }
    set_velocity_x(o, maria_throw_speed_x(KNOCK_RIGHT(o)));
    thrown_end(STEP_THROWN_THREE);
}

/*
 * @routine 01DF:4C8 MariaHurtKindFour
 * WHAT IT DOES: A hit of kind 4 throws her to the right: stopped (item 4's state ended first), up at $F900, lifted three
 * pixels, right at $0480; step 9.
 * WAITS: no.
 */
static void hurt_kind_four(void)
{
    Object *o = richter();

    KNOCK_RIGHT(o) = 1;
    maria_stop_moving();
    if (maria_hurt_throw_kind(STATE_BEFORE_HIT(o)) == MARIA_THROW_ITEM4)
        maria_clear_slot5_as_kind9();
    set_velocity_y(o, THROWN_FOUR_UP);
    maria_lift_three();
    set_velocity_x(o, THROWN_FOUR_RIGHT);
    thrown_end(STEP_THROWN_FOUR);
}

/* Looks for a floor under her after the columns are read (when asked); with none, moves her a pixel down and looks again. True
   when a floor was found. */
static bool floor_under_or_below(bool read_first)
{
    Object *o = richter();

    if (read_first)
        maria_read_columns();
    if (maria_floor_check(NULL))
        return true;
    o->y_lo++;
    maria_read_columns();
    return maria_floor_check(NULL);
}

/*
 * @routine 01DF:2F3 MariaHurtStart
 * WHAT IT DOES: The hit's step 0: stands her on a floor at her Y or a pixel below if there is one; clears the pad's forced
 * presses, the attack's outcome, the hold and the slowing; says which way she is knocked; kinds 3 and 4 throw her; else she
 * stops and the hit's start by the state she was in runs (MariaHurtByState).
 * WAITS: no.
 */
static void hurt_start(void)
{
    Object *o = richter();
    uint8_t kind;

    if (floor_under_or_below(true))
        maria_land_on_floor();
    maria_pad_forces_off();
    g.attack_kind = 0;
    g.held = 0;
    g.held_count = 0;
    g.slow_timer_lo = 0;
    g.slow_timer_hi = 0;
    maria_hurt_side();
    kind = o->hit_taken & HIT_KINDS;
    if (kind == HIT_KIND_THREE) {
        hurt_kind_three();
        return;
    }
    if (kind == HIT_KIND_FOUR) {
        hurt_kind_four();
        return;
    }
    maria_stop_moving();
    switch (maria_hurt_reaction(STATE_BEFORE_HIT(o))) {
    case MARIA_HURT_FROM_STAND:
        hurt_from_stand();
        break;
    case MARIA_HURT_FROM_CROUCH:
        hurt_from_crouch();
        break;
    case MARIA_HURT_IN_AIR:
        hurt_in_air();
        break;
    case MARIA_HURT_WHILE_CLIMBING:
        hurt_while_climbing();
        break;
    case MARIA_HURT_KNOCK_UP:
        hurt_knock_up();
        break;
    case MARIA_HURT_FROM_ITEM4:
        hurt_from_item4();
        break;
    case MARIA_HURT_FROM_SEQUENCE:
        hurt_from_sequence();
        break;
    case MARIA_HURT_UNKNOWN:
        /* the original jumps to whatever address the table word holds; the record's table has none of these */
        break;
    }
}

/* The tail of MariaHurtKnocked at $B5D5 (@routine 01DF:593): slots 1 and 2 as kind 5, then sound $4A. */
static void hurt_land_sound(void)
{
    maria_replace_slots_one_two_kind5();
    sound_play(SOUND_HURT_LAND);
}

/*
 * @routine 01DF:5F7 MariaHurtHeldLanding
 * @routine 01DF:601 MariaHurtHeldLandingFeet
 * WHAT IT DOES: The held landing on a marked floor (and on marked ground under her feet). Where Richter's matching routine
 * plays the landing's sound, hers calls its own address: a JSR to itself that never returns, so the original's game stops
 * here for good. Written as the record has it: the store of the Y speed's high byte (2), then the freeze. The native form,
 * which ends the frame after the store, is to leave out the loop (proposed, not applied: docs/rondo/native/DEPARTURES.md).
 * WAITS: never ends, as in the original.
 */
static void hurt_held_landing(void)
{
    richter()->vy_hi = HELD_FALL_HI;
    for (;;) {
    }
}

/*
 * @routine 01DF:5DD MariaHurtLandOnMarked
 * WHAT IT DOES: The knock lands on a marked floor: held, hurt_held_landing; else full fall speed and as MariaLandOnMarked.
 * WAITS: held, never ends in the original.
 */
static void hurt_land_on_marked(void)
{
    if (g.held != 0) {
        hurt_held_landing();
        return;
    }
    richter()->vy_hi = HURT_FALL_HI;
    maria_land_on_marked();
}

/*
 * @routine 01DF:5EA MariaHurtLandOnMarkedFeet
 * WHAT IT DOES: As hurt_land_on_marked for marked ground under her feet: held, hurt_held_landing; else full fall speed and as
 * MariaLandOnMarkedFeet.
 * WAITS: held, never ends in the original.
 */
static void hurt_land_on_marked_feet(uint8_t row)
{
    if (g.held != 0) {
        hurt_held_landing();
        return;
    }
    richter()->vy_hi = HURT_FALL_HI;
    maria_land_on_marked_feet(row);
}

/*
 * @routine 01DF:593 MariaHurtKnocked
 * WHAT IT DOES: The knock's steps 2, 4 and 5: her animation, the knock speed; rising, light gravity; falling, lands on a floor
 * her column stands on (held: Y speed $0200, the landing, slots 1 and 2 as kind 5 and sound $4A; else full fall speed and
 * MariaJumpLand), or on a marked floor or marked ground; else the bit-3 burst; light gravity.
 * WAITS: no.
 */
static void hurt_knocked(void)
{
    Object *o = richter();

    maria_animation_tick();
    maria_knock_speed_x();
    if (!(o->vy_hi & 0x80)) {
        uint8_t column, feet_row;

        maria_read_columns();
        if (maria_floor_check(&column) && !maria_solid_under_column(column)) {
            if (g.held != 0) {
                o->vy_hi = HELD_FALL_HI;
                maria_jump_land(column);
                hurt_land_sound();
                return;
            }
            o->vy_hi = HURT_FALL_HI;
            maria_jump_land(column);
            return;
        }
        if (maria_on_marked_floor()) {
            hurt_land_on_marked();
            return;
        }
        if (maria_feet_on_marked_floor(&feet_row)) {
            hurt_land_on_marked_feet(feet_row);
            return;
        }
        maria_check_bit3_under();
    }
    maria_gravity_light();
}

/*
 * @routine 01DF:50D MariaHurtThrown
 * WHAT IT DOES: The throw's steps 7 and 9: on the map's first screen and falling, lands on a floor her column stands on and
 * does not read solid (her Y up by its row, no Y speed, slots 1 and 2 as kind 5; animation $1D with sound 2 when her animation
 * has stopped, else $24; the next step and the landing's X speed by KNOCK_RIGHT); else the bit-3 burst; light gravity and her
 * animation.
 * WAITS: no.
 */
static void hurt_thrown(void)
{
    Object *o = richter();

    maria_read_columns();
    if (o->y_hi == 0 && !(o->vy_hi & 0x80)) {
        uint8_t column;

        if (maria_floor_check(&column) && !maria_solid_under_column(column)) {
            uint8_t animation;

            o->y_lo = (uint8_t)(o->y_lo - g.column_row[column]);
            o->vy_lo = 0;
            o->vy_hi = 0;
            maria_replace_slots_one_two_kind5();
            if (ANIMATION_TIMER(o) == ANIMATION_STOPPED) {
                sound_play(SOUND_THROWN_LAND);
                animation = ANIMATION_THROWN_LAND;
            } else {
                animation = ANIMATION_THROWN_HELD;
            }
            maria_animation_set(animation);
            SUBSTATE(o)++;
            set_velocity_x(o, maria_thrown_land_speed_x(KNOCK_RIGHT(o)));
            return;
        }
        maria_check_bit3_under();
    }
    maria_gravity_light();
    maria_animation_tick();
}

/* The tail at $B63B shared by MariaHurtThrownLanded and MariaHurtSlide (@routine 01DF:56E, 01DF:61F): ends a reaction in a
   crouch: the crouched frame, the animation stopped, no speed, state 2 at step 0. */
static void hurt_to_crouch(void)
{
    Object *o = richter();

    o->frame = FRAME_CROUCHED;
    ANIMATION_TIMER(o) = ANIMATION_STOPPED;
    maria_stop_moving();
    o->state = STATE_CROUCH;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01DF:56E MariaHurtThrownLanded
 * WHAT IT DOES: The throw's steps 8 and $0A: slots 1 and 2 as kind 5 every eighth frame; with a floor under her or a pixel
 * below, nothing more while her animation runs and, when it has stopped, the hit ends in a crouch; with none, back to the
 * step before. (Richter's twin also stands him on the floor; hers does not.)
 * WAITS: no.
 */
static void hurt_thrown_landed(void)
{
    Object *o = richter();

    if (!(g.wave_counter & WAVE_EVERY_EIGHTH))
        maria_replace_slots_one_two_kind5();
    if (!floor_under_or_below(true)) {
        SUBSTATE(o)--;
        return;
    }
    if (!maria_animation_wait())
        return;
    hurt_to_crouch();
}

/*
 * @routine 01DF:61F MariaHurtSlide
 * WHAT IT DOES: The slide's step (1 and $0B): falls if no floor is under her or a pixel below; else stands on it and, when its
 * frames run out, the hit ends in a crouch.
 * WAITS: no.
 */
static void hurt_slide(void)
{
    if (!floor_under_or_below(false)) {
        maria_to_fall();
        return;
    }
    maria_land_on_floor();
    if (--HIT_FRAMES(richter()) != 0)
        return;
    hurt_to_crouch();
}

/*
 * @routine 01DF:61D MariaHurtSlideStart
 * WHAT IT DOES: The slide's first step: the knock speed, then as hurt_slide.
 * WAITS: no.
 */
static void hurt_slide_start(void)
{
    maria_knock_speed_x();
    hurt_slide();
}

/*
 * @routine 01DF:657 MariaHurtResume
 * WHAT IT DOES: The hit's step 3: when its frames run out she is back in the state and step she was hit in, and at step 1 or 5
 * back in her ledge's hold.
 * WAITS: no.
 */
static void hurt_resume(void)
{
    Object *o = richter();

    if (--HIT_FRAMES(o) != 0)
        return;
    o->state = STATE_BEFORE_HIT(o);
    SUBSTATE(o) = STEP_BEFORE_HIT(o);
    if (STEP_BEFORE_HIT(o) == STEP_CLIMB_HOLD_A || STEP_BEFORE_HIT(o) == STEP_CLIMB_HOLD_B)
        maria_climb_hold();
}

/*
 * @routine 01DF:674 MariaHurtHoldFrame
 * WHAT IT DOES: Runs the animation's time but keeps the frame she shows; stands her when it ends.
 * WAITS: no.
 */
static void hurt_hold_frame(void)
{
    Object *o = richter();
    uint8_t shown = o->frame;

    maria_animation_tick();
    o->frame = shown;
    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        maria_stand();
}

/*
 * @routine 01DF:68A MariaHurtDownStep
 * WHAT IT DOES: The step she is down in (6): falls if no floor is under her or a pixel below; else stands on it; held, as
 * hurt_hold_frame; else when her animation has stopped she stands.
 * WAITS: no.
 */
static void hurt_down_step(void)
{
    if (!floor_under_or_below(false)) {
        maria_to_fall();
        return;
    }
    maria_land_on_floor();
    if (g.held != 0) {
        hurt_hold_frame();
        return;
    }
    if (maria_animation_ended_after_tick())
        maria_stand();
}

/*
 * @routine 01DF:288 MariaStateHurt
 * WHAT IT DOES: State 9, the hit's reaction: runs the handler of the step she is in (MariaHurtSteps).
 * WAITS: no.
 */
void maria_state_hurt(void)
{
    switch (maria_hurt_step_kind(SUBSTATE(richter()))) {
    case MARIA_STEP_START:
        hurt_start();
        break;
    case MARIA_STEP_SLIDE_START:
        hurt_slide_start();
        break;
    case MARIA_STEP_KNOCKED:
        hurt_knocked();
        break;
    case MARIA_STEP_RESUME:
        hurt_resume();
        break;
    case MARIA_STEP_DOWN:
        hurt_down_step();
        break;
    case MARIA_STEP_THROWN:
        hurt_thrown();
        break;
    case MARIA_STEP_THROWN_LANDED:
        hurt_thrown_landed();
        break;
    case MARIA_STEP_SLIDE:
        hurt_slide();
        break;
    case MARIA_STEP_UNKNOWN:
        break;                          /* the original jumps to a word that is none of these; the record's table has none */
    }
}
