/*
 * maria_frame.c: Maria's start, her moves to stand, crouch and fall, the spike check while she is pushed, her death's wait and her
 * reaction to a hit, from her overlay.
 *
 * Most of these are Richter's (player_start.c, player_moves.c, player_state.c) with her own numbers: her start fills the health to
 * $5C and her stand does not clear the attack's kind; her spike check ends a state $10 through maria_clear_slot5_as_kind9; her
 * death's wait holds her at Y $00FF and, while another object is out, sets its timer back to one frame instead of waiting on.
 *
 * She is object 0 of g.objects, as Richter is (maria_internal.h).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "object/object.h"
#include "player/maria_air.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_state.h"
#include "system/channels.h"
#include "system/fault.h"

enum {
    LIST_CHANNEL_PLAYER = 7,            /* the list channel of the player's animation sounds */
    START_NEW_RUN = 0,                  /* g.stage_start: a new run: the item and the hearts too */
    START_HEALTH = 1,                   /* the health too */
    START_STAND = 2,                    /* only the stand */
    START_CLEAR = 3,                    /* the clear (her work and object cleared), then the stand */
    START_COUNT = 4,                    /* the words of MariaStartHandlers */
    START_HEARTS = 10,                  /* the hearts a new run starts with */
    START_HEALTH_FULL = 0x5C,
    ANIMATION_STAND = 1,
    ANIMATION_CROUCH = 0x0E,
    ANIMATION_FALL = 0x0D,
    STEP_CROUCH = 3,
    FALL_SPEED = 0x200,                 /* the fall's first Y speed: $0200 */
    FALL_DRIFT_FRAMES = 4,              /* frames until a fall's small drift in X */
    CAMERA_PUSH_IGNORED = 0x18,         /* the camera mode in which a push is not a hit */
    PUSH_ON_FLOOR = 0x01,
    HIT_KIND_SPIKE = 6,
    SPIKE_DAMAGE = 0x10,
    TILE_SPIKE = 0x02,
    SPIKE_COLUMNS = 3,
    SLOT_ITEM = 5,                      /* the slot item 4's object lies in */
    ITEM_KIND_ENDED = 9,
    SOUND_ITEM_ENDED = 0x19,
    DYING_Y = 0xFF,                     /* the death holds her at Y $00FF */
    DYING_HOLD = 1,                     /* the timer's value while another object is still out */
    DEATH_SUB_STEP = 5,                 /* g.sub_step once the dying is over */
    DEATH_TIMER = 0x40,
    SCRIPT_END = 9,                     /* the script that ends the death */
    SCRIPT_HIT = 8,
    SOUND_DEATH = 0x60,
    HIT_KINDS = 0x07,
    OWN_OBJECTS_FIRST = 1,
    OWN_OBJECTS_END = 16
};

/* ---- the start ---- */

/*
 * @routine 01DD:003 MariaVecStart
 * @routine 01DD:12A MariaStart
 * @routine 01DD:139 MariaStartNew
 * @routine 01DD:13F MariaStartHealth
 * @routine 01DD:143 MariaStartClear
 * @routine 01DD:158 MariaStartStand
 * WHAT IT DOES: Starts Maria as g.stage_start says. Each of the four starts goes on into the next: 0 a new run (no item, $10
 * hearts), 1 the health ($5C), 3 the clear (her work and object cleared, kept where she is, live, hit timer 1), 2 the stand (the
 * item not yet used, standing), and each ends in the sound of the first frame.
 * WAITS: no.
 * Note: the original picks the start by a table of four words indexed by g.stage_start (MariaStartHandlers $A131, read from the
 * disc: $A139, $A13F, $A158, $A143 by 0 to 3, then $9364 and $10A9, which name no routine); a value from 4 on has no routine there.
 */
void maria_start(void)
{
    Object *o = maria();
    uint8_t how = g.stage_start;

    switch (how) {
    case START_NEW_RUN:
        ITEM_IN_HAND = 0;
        HEARTS = START_HEARTS;
        /* MariaStartNew goes on into MariaStartHealth */
        /* fall through */
    case START_HEALTH:
        g.player_health = START_HEALTH_FULL;
        /* MariaStartHealth goes on into MariaStartClear */
        /* fall through */
    case START_CLEAR:
        maria_clear_work();
        maria_clear_keep_place();
        o->hitbox_on = 1;
        HIT_KIND(o) = 1;
        HIT_TIMER(o) = 1;
        /* MariaStartClear goes on into MariaStartStand */
        /* fall through */
    case START_STAND:
        break;
    default:
        fault("maria_start", "start", how, START_COUNT);
        break;
    }
    g.item_first_use = 1;
    maria_stand();
    maria_animation_sound();
}

/*
 * @routine 01DD:012 MariaVecAnimationSound
 * @routine 01DD:160 MariaAnimationSound
 * WHAT IT DOES: Starts the sound list that goes with the frame on show on the player's list channel (7).
 * WAITS: no.
 */
void maria_animation_sound(void)
{
    list_channel_start(LIST_CHANNEL_PLAYER, LIST_KIND_ONCE, maria_frame_sound_list(maria()->frame));
}

/* ---- stand, crouch, fall ---- */

/*
 * @routine 01DE:040 MariaStand
 * WHAT IT DOES: Stands her: she may not leave the top, state 0, step 0, animation 1, all speed gone. (Richter's also clears the
 * attack's kind; hers does not.)
 * WAITS: no.
 */
void maria_stand(void)
{
    Object *o = maria();

    g.may_leave_top = 0;
    o->state = MARIA_STATE_STAND;
    SUBSTATE(o) = 0;
    maria_animation_set(ANIMATION_STAND);
    maria_stop_moving();
}

/*
 * @routine 01DE:055 MariaCrouch
 * WHAT IT DOES: Crouches her: the pad's forced presses off, state 2, step 3, animation $0E, all speed gone.
 * WAITS: no.
 */
void maria_crouch(void)
{
    Object *o = maria();

    maria_pad_forces_off();
    o->state = MARIA_STATE_CROUCH;
    SUBSTATE(o) = STEP_CROUCH;
    maria_animation_set(ANIMATION_CROUCH);
    maria_stop_moving();
}

/*
 * @routine 01DE:067 MariaStopMoving
 * WHAT IT DOES: Stops her along Y and X.
 * WAITS: no.
 */
void maria_stop_moving(void)
{
    Object *o = maria();

    o->vy = 0;
    maria_stop_x();
}

/*
 * @routine 01DE:06D MariaStopX
 * WHAT IT DOES: Stops her along X.
 * WAITS: no.
 */
void maria_stop_x(void)
{
    Object *o = maria();

    o->vx = 0;
}

/*
 * @routine 01DE:074 MariaToFall
 * WHAT IT DOES: Drops her: state 4, step 0, animation $0D, Y speed $0200 down, the drift's delay 4 frames, no X speed, and the
 * pad's forced presses off.
 * WAITS: no.
 */
void maria_to_fall(void)
{
    Object *o = maria();

    o->state = MARIA_STATE_FALL;
    SUBSTATE(o) = 0;
    maria_animation_set(ANIMATION_FALL);
    o->vy = FALL_SPEED;
    FALL_DRIFT_DELAY(o) = FALL_DRIFT_FRAMES;
    maria_stop_x();
    maria_pad_forces_off();
}

/* ---- the spike check ---- */

/*
 * @routine 01DD:0EF MariaSpikeBelow
 * WHAT IT DOES: Probes three points at her feet for a tile with bit 1 set (a spike): each point's X is its column's offset pulled
 * one pixel in toward her, its Y her Y plus the table's by state (a row above the top of the map reads nothing).
 * WAITS: no.
 */
static bool spike_below(void)
{
    Object *o = maria();
    unsigned column;

    for (column = 0; column < SPIKE_COLUMNS; column++) {
        int8_t across = maria_column_offset(column);
        TerrainPoint point;

        /* One pixel in toward her, whichever side the column lies. */
        if (across != 0)
            across = (int8_t)(across < 0 ? across + 1 : across - 1);
        point = maria_read_above((uint8_t)(across + object_px_x_in_screen(o)), maria_foot_y(o->state));
        if (point.answer & TILE_SPIKE)
            return true;
    }
    return false;
}

/*
 * @routine 01E0:0B2 MariaClearSlot5AsKind9
 * WHAT IT DOES: Empties object slot 5 and gives it kind 9, marks the item's first use to come, and plays sound $19.
 * WAITS: no.
 */
void maria_clear_slot5_as_kind9(void)
{
    object_clear(SLOT_ITEM);
    g.item_first_use = 1;
    g.objects[SLOT_ITEM].kind = ITEM_KIND_ENDED;
    sound_play(SOUND_ITEM_ENDED);
}

/*
 * @routine 01DD:0BE MariaHitWhilePushed
 * WHAT IT DOES: While she is pushed (bit 0 of the push), outside camera mode $18, with no hit timer running and not above the
 * map, a spike under her is a hit of kind 6 (damage $10); a state $10 is ended first by maria_clear_slot5_as_kind9, and the state
 * goes to standing.
 * WAITS: no.
 */
void maria_hit_while_pushed(void)
{
    Object *o = maria();

    if (g.camera_mode == CAMERA_PUSH_IGNORED)
        return;
    if (!(g.player_push & PUSH_ON_FLOOR))
        return;
    if ((HIT_TIMER(o) | g.may_leave_top) != 0)
        return;
    if (!spike_below())
        return;
    o->hit_taken = HIT_KIND_SPIKE;
    HIT_DAMAGE(o) = SPIKE_DAMAGE;
    if (o->state == MARIA_STATE_ITEM4)
        maria_clear_slot5_as_kind9();
    o->state = MARIA_STATE_STAND;
}

/* ---- her death ---- */

/*
 * @routine 01DD:197 MariaDyingStep
 * WHAT IT DOES: The death's wait, from her state frame: holds her still at the top of the map (Y $00FF) on frame 0; counts the
 * timer down; when it is out, empties objects 1 to 15, and if one is still out sets the timer back to one frame (so it looks again
 * next frame); with all of them gone, starts script 9, ends the stage's step (sub-step 5) and the dying.
 * WAITS: no.
 */
void maria_dying_step(void)
{
    Object *o = maria();
    unsigned object;

    maria_stop_x();
    object_set_px_y(o, DYING_Y);
    o->frame = 0;
    if (--g.dying_timer != 0)
        return;
    for (object = OWN_OBJECTS_FIRST; object < OWN_OBJECTS_END; object++) {
        if (g.objects[object].kind != 0) {
            g.dying_timer = DYING_HOLD;
            return;
        }
        object_clear(object);
    }
    maria_start_hit_script(SCRIPT_END);
    g.sub_step = DEATH_SUB_STEP;
    g.door_ready = 0;
    g.dying = 0;
}

/*
 * @routine 01DD:1E1 MariaDeathSound
 * WHAT IT DOES: Fades the music out and plays the death's sound ($60).
 * WAITS: no.
 */
void maria_death_sound(void)
{
    fade_and_stop_sound();
    sound_play(SOUND_DEATH);
}

/*
 * @routine 01DD:1CF MariaDie
 * WHAT IT DOES: Starts her death: no health, the dying flag counted up and its timer $40, the hurt state (9, which she is in while
 * she dies), no speed along X, then the music out and the death's sound.
 * WAITS: no.
 */
void maria_die(void)
{
    g.player_health = 0;
    g.dying++;
    g.dying_timer = DEATH_TIMER;
    maria()->state = MARIA_STATE_HURT;
    maria_stop_x();
    maria_death_sound();
}

/* ---- a hit ---- */

/*
 * @routine 01DD:334 MariaHitReact
 * WHAT IT DOES: Starts her reaction to a hit: the pad's forced presses off, the hit timer by the hit's kind (her table), the state
 * and step she was in kept (STATE_BEFORE_HIT, STEP_BEFORE_HIT), state 9 step 0, and the hit's script (8).
 * WAITS: no.
 */
void maria_hit_react(void)
{
    Object *o = maria();

    maria_pad_forces_off();
    HIT_TIMER(o) = maria_hit_timer(o->hit_taken & HIT_KINDS);
    STATE_BEFORE_HIT(o) = o->state;
    STEP_BEFORE_HIT(o) = SUBSTATE(o);
    o->state = MARIA_STATE_HURT;
    SUBSTATE(o) = 0;
    maria_start_hit_script(SCRIPT_HIT);
}
