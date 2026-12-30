/*
 * maria_state.c: one frame of Maria: the pad, a spike while pushed, the frame's gate (her death, falling off the map, the potion's
 * invincibility, the hit timer, a hit taken off the health, the hold a hit can leave) and the handler of the state in play, then
 * the turn window, the item's hearts, the animation's sound and the hitbox.
 *
 * The twin of player_state.c with her numbers and her own paths: eighteen states (her table of handlers), the item crash's and
 * item 4's hits, and a hit of kind 5 that skips the hold. Her state is her object's state, the step of the state its substate.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "player/maria_air.h"
#include "player/maria_input.h"
#include "player/maria_internal.h"
#include "player/maria_state.h"
#include "system/fault.h"
#include "system/wait.h"
#include "world/world.h"

enum {
    HIT_KINDS = 0x07,
    HIT_KIND_THREE = 3,                 /* from this kind a hit counts in the item crash and in item 4's state */
    HIT_KIND_FIVE = 5,                  /* a hit of this kind counts only when she may go above the map */
    HIT_HELD_BIT = 0x20,                /* a hit with this bit holds her */
    ANIMATION_CRASH = 0x2A,             /* the animations of her item crash: hits of lesser kind do not count in them */
    ANIMATION_CRASH_AIR = 0x2B,
    HIT_TIMER_TAKEN = 0x30,             /* frames of invulnerability a hit taken first gives */
    SCRIPT_HOLD_START = 0,              /* the script that starts the hold after a hit */
    SCRIPT_HELD_HIT = 1,                /* the script of a hit taken while the hold is on */
    SCRIPT_END = 9,                     /* the script that ends a hit timer or a hold */
    HOLD_PRESSES = 8,                   /* presses that free her of the hold */
    BELOW_THE_MAP = 0xFF,               /* Y high byte above the map */
    PAD_DIRECTIONS = 0xF0,
    LIFE_LOST_SUB_STEP = 4,             /* g.sub_step when the health has run out */
    SOUND_LIFE_LOST = 0x68,
    KEEP_LAST_POINT = 1
};

/*
 * @routine 01DD:2C8 MariaStateDispatch
 * WHAT IT DOES: Runs her state's handler (the record's table of eighteen words by state). Above the map (Y high $FF) the pad's
 * buttons are kept and its directions dropped first.
 * WAITS: no.
 */
void maria_state_dispatch(void)
{
    Object *o = maria();

    if (object_y_screen(o) == BELOW_THE_MAP && !world_goes_on_above()) {
        g.pad_held &= PAD_DIRECTIONS;
        g.pad_pressed &= PAD_DIRECTIONS;
    }
    switch (o->state) {
    case MARIA_STATE_STAND:
        maria_state_stand();
        break;
    case MARIA_STATE_WALK:
        maria_state_walk();
        break;
    case MARIA_STATE_CROUCH:
        maria_state_crouch();
        break;
    case MARIA_STATE_JUMP:
    case MARIA_STATE_JUMP_B:
    case MARIA_STATE_JUMP_C:
        maria_state_jump();
        break;
    case MARIA_STATE_FALL:
        maria_state_fall();
        break;
    case MARIA_STATE_CLIMB_LOW_EDGE:
    case MARIA_STATE_CLIMB_LOW_OPEN:
        maria_state_climb_low();
        break;
    case MARIA_STATE_CLIMB_HIGH_EDGE:
    case MARIA_STATE_CLIMB_HIGH_OPEN:
        maria_state_climb_high();
        break;
    case MARIA_STATE_HURT:
        maria_state_hurt();
        break;
    case MARIA_STATE_LANDED:
        maria_state_landed();
        break;
    case MARIA_STATE_SLIDE_HELD:
        maria_state_slide_held();
        break;
    case MARIA_STATE_SLIDE_AIR:
        maria_state_slide_air();
        break;
    case MARIA_STATE_SLIDE:
        maria_state_slide();
        break;
    case MARIA_STATE_ITEM4:
        maria_state_item4();
        break;
    case MARIA_STATE_SEQUENCE:
        maria_state_sequence();
        break;
    default:
        /* the table (MariaStateHandlers $A2E3, read from the disc) has eighteen words, 0 to 17; the words after it are $9864 and
           $F7AD, which name no code of her overlay: a state from 18 on has no routine in the original */
        fault("maria_state_dispatch", "state", o->state, MARIA_STATES);
        break;
    }
}

/*
 * @routine 01DD:299 MariaHeldFrame
 * WHAT IT DOES: The hold a hit leaves on her (g.held), outside the hurt state: its first frame starts script 0 and counts
 * g.held_count to 1; each frame a button is newly pressed counts it on, and at 8 the hold ends (script 9) and the state's
 * handler runs; else the frame ends here. Not held, the state's handler.
 * WAITS: no.
 */
static void held_frame(void)
{
    if (g.held == 0 || maria()->state == MARIA_STATE_HURT) {
        maria_state_dispatch();
        return;
    }
    if (g.held_count == 0) {
        maria_start_hit_script(SCRIPT_HOLD_START);
        g.held_count++;
    }
    if (g.pad_pressed == 0)
        return;
    g.held_count++;
    if (g.held_count != HOLD_PRESSES)
        return;
    g.held = 0;
    maria_start_hit_script(SCRIPT_END);
    maria_state_dispatch();
}

/*
 * @routine 01DD:282 MariaHitTaken
 * WHAT IT DOES: A hit paid for in health: the hit timer $30; held, the held hit's script 1 and the hit cleared; else her reaction
 * to it. Then on as after any hit.
 * WAITS: no.
 */
static void hit_taken(void)
{
    Object *o = maria();

    HIT_TIMER(o) = HIT_TIMER_TAKEN;
    if (g.held != 0) {
        maria_start_hit_script(SCRIPT_HELD_HIT);
        o->hit_taken = 0;
    } else {
        maria_hit_react();
    }
    held_frame();
}

/*
 * @routine 01DD:307 MariaOutOfHealth
 * WHAT IT DOES: No health left: with g.keeps_last_point at 1 she keeps one point and the hit is paid as for any other; else a hit
 * with bit 5 holds her (g.held), and the life is lost: sub-step 4, the door's gate and the top cleared, her hitbox off, sound $68.
 * WAITS: no.
 */
static void out_of_health(void)
{
    Object *o = maria();

    g.player_health = 0;
    if (g.keeps_last_point == KEEP_LAST_POINT) {
        g.player_health = 1;
        hit_taken();
        return;
    }
    if (o->hit_taken & HIT_HELD_BIT)
        g.held = 1;
    g.sub_step = LIFE_LOST_SUB_STEP;
    g.door_ready = 0;
    g.may_leave_top = 0;
    o->hitbox_on = 0;
    sound_play(SOUND_LIFE_LOST);
}

/* The hit's damage (a half again more than the object's) off her health; none left, out of health, else the hit is taken. */
static void pay_hit_damage(void)
{
    Object *o = maria();
    uint8_t health = g.player_health;

    HIT_DAMAGE(o) = (uint8_t)(HIT_DAMAGE(o) + (HIT_DAMAGE(o) >> 1));
    g.player_health = (uint8_t)(health - HIT_DAMAGE(o));
    if (health < HIT_DAMAGE(o) || g.player_health == 0)
        out_of_health();
    else
        hit_taken();
}

/*
 * @routine 01DD:1E9 MariaStateFrame
 * WHAT IT DOES: A frame of her state. Dying, the death's wait. Off the bottom of the map (Y high 1, or Y low $FF on the screen
 * above) she dies. Then the invincibility; while the hit timer runs no hit is taken, and when it ends with no hold or slowing,
 * script 9. A hit then: of kind 5 with her not above the map it is dropped (and the state's handler runs, with no look at the
 * hold); in the item crash (animations $2A and $2B) a hit of kind 3 or more is paid, a lesser one dropped; in item 4's state a
 * hit of kind 3 or more starts her reaction (no damage), a lesser one is dropped; otherwise its damage, half again more, is paid
 * from her health: none left, out of health; else the hit is taken. Then the hold and the state's handler.
 * WAITS: no.
 */
static void state_frame(void)
{
    Object *o = maria();

    if (g.dying != 0) {
        maria_dying_step();
        return;
    }
    if (object_px_y_signed(o) >= 0 && (object_y_screen(o) == 1 || object_px_y_in_screen(o) == 0xFF)) {
        maria_die();
        return;
    }
    maria_invincible_tick();
    if (HIT_TIMER(o) != 0) {
        o->hit_taken = 0;
        if (--HIT_TIMER(o) != 0) {
            held_frame();
            return;
        }
        if ((g.held | g.slow_timer) == 0)
            maria_start_hit_script(SCRIPT_END);
    }
    if (o->hit_taken == 0) {
        held_frame();
        return;
    }
    if ((o->hit_taken & HIT_KINDS) == HIT_KIND_FIVE && g.may_leave_top == 0) {
        o->hit_taken = 0;
        maria_state_dispatch();
        return;
    }
    if (o->animation == ANIMATION_CRASH || o->animation == ANIMATION_CRASH_AIR) {
        if ((o->hit_taken & HIT_KINDS) >= HIT_KIND_THREE) {
            pay_hit_damage();
            return;
        }
        o->hit_taken = 0;
        maria_state_dispatch();
        return;
    }
    if (o->state != MARIA_STATE_ITEM4) {
        pay_hit_damage();
        return;
    }
    if ((o->hit_taken & HIT_KINDS) >= HIT_KIND_THREE) {
        /* The original jumps into the middle of MariaHitTaken: no hit timer, no look at the hold, only the reaction. */
        maria_hit_react();
        held_frame();
        return;
    }
    o->hit_taken = 0;
    maria_state_dispatch();
}

/*
 * @routine 01DD:000 MariaVecFrame
 * @routine 01DD:050 MariaFrame
 * WHAT IT DOES: One frame of Maria: the pad, forced from the object's forced pad while its count runs down, else read (with the
 * start pose cleared); the forced presses ORed in; the pad's overrides cleared; the attack's delay (the object's event byte)
 * counted down; her pad sequence; a spike while pushed; the state's frame; the turn window and the item's hearts; the animation's
 * sound when the frame on show changed; her hitbox from her tables by frame.
 * WAITS: no.
 * Note: her movement is not made here: the handlers set her speeds and the camera moves her later in the frame. Unlike Richter's
 * (player_frame), the pad is read only on a frame the forced pad's count was already out: the last forced frame does not read it.
 */
WaitRun maria_frame(void)
{
    Object *o = maria();
    uint8_t before;
    MariaHitbox hitbox;

    if (PAD_FORCE_FRAMES(o) != 0) {
        PAD_FORCE_FRAMES(o)--;
        g.pad_previous = g.pad_held;
        g.pad_held = PAD_FORCED(o);
        g.pad_pressed = PAD_FORCED(o);
    } else {
        g.start_pose = 0;
        maria_read_pad();
    }
    g.pad_pressed = (uint8_t)(g.forced_press | g.pad_pressed | g.forced_press_b);
    before = o->frame;
    maria_clear_pad_overrides();
    if (o->event_id != 0)
        o->event_id--;
    maria_pad_sequence();
    maria_hit_while_pushed();
    state_frame();
    maria_check_turn_window();
    maria_check_item_hearts();
    if (o->frame != before)
        maria_animation_sound();
    hitbox = maria_hitbox(maria_hitbox_number(o->frame));
    o->hitbox_dx = hitbox.dx;
    o->hitbox_dy = hitbox.dy;
    o->hitbox_half_w = hitbox.half_w;
    o->hitbox_half_h = hitbox.half_h;
    return WAIT_DONE;
}
