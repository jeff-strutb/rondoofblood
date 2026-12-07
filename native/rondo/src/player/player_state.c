/*
 * player_state.c: one frame of Richter: the pad, a spike while pushed, the frame's gate (death, the potion's invincibility, the hit
 * timer, a hit taken off the health, the blink a hit can leave) and the handler of the state in play, then the turn window,
 * the item's hearts, the animation's sound and the hitbox.
 *
 * Richter is object 0. His state is its state, the step of the state its substate; the handlers of the states are in
 * player_stand.c (stand, walk, crouch) and in the other areas (air, fall, climb, hurt).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "player/player_internal.h"
#include "player/player_camera.h"
#include "player/player_state.h"
#include "player/player_terrain.h"
#include "system/channels.h"

enum {
    SCRIPT_SLOT_PLAYER = 7,             /* the script slot of the player's own scripts */
    LIST_CHANNEL_PLAYER = 7,            /* the list channel of the player's animation sounds */
    LIST_KIND_2 = LIST_KIND_ONCE,
    SCRIPT_KIND_1 = 1,
    SCRIPT_BLINK_START = 0,             /* the script that starts the blink after a hit */
    SCRIPT_BLINK_HIT = 1,               /* the script of a hit taken while the blink is on */
    SCRIPT_HIT = 8,
    SCRIPT_END = 9,                     /* the script that ends a hit timer, a blink or the death */
    HIT_KINDS = 0x07,
    HIT_KIND_IGNORED = 5,               /* a hit of this kind counts only when he may go above the map */
    HIT_KIND_SPIKE = 6,
    SPIKE_DAMAGE = 0x10,
    SPIKE_COLUMNS = 3,
    TILE_SPIKE = 0x02,
    CAMERA_PUSH_IGNORED = 0x18,         /* the camera mode in which a push is not a hit */
    PUSH_ON_FLOOR = 0x01,
    HIT_TIMER_TAKEN = 0x30,             /* frames of invulnerability a hit taken first gives */
    BLINK_PRESSES = 8,                  /* presses that free him of the blink */
    PAD_DIRECTIONS = 0xF0,
    BELOW_THE_MAP = 0xFF,               /* the pixel Y's high byte above the map */
    DEATH_TIMER = 0x60,
    SOUND_DEATH = 0x60,
    SOUND_LIFE_LOST = 0x64,
    SOUND_INVINCIBLE_START = 0x31,
    SOUND_INVINCIBLE_ENDING = 0x32,
    DEATH_SUB_STEP = 5,                 /* g.sub_step once the dying is over */
    LIFE_LOST_SUB_STEP = 4,             /* g.sub_step when the health has run out */
    OWN_OBJECTS_FIRST = 1,
    OWN_OBJECTS_END = 16,
    INVINCIBLE_FLASH = 2,               /* the hit kind he gives while the potion's invincibility runs */
    INVINCIBLE_NORMAL = 1,
    INVINCIBLE_FRAME_BITS = 0x03,       /* the tick works on every fourth frame */
    INVINCIBLE_HIT_TIMER = 0x80,        /* the hit timer value that holds hits off */
    INVINCIBLE_START = 0x80,            /* the timer at which the start sound plays */
    INVINCIBLE_ENDING = 0x10,           /* the timer at which the ending sound plays */
    INVINCIBLE_MARKS = 6
};

/* The script of the player's slot started: the record's StartScriptSlotKind1 with slot 7. */
/*
 * @routine 01B9:2D7 RichterStartHitScript
 * WHAT IT DOES: Starts a script in the player's own script slot (7).
 * WAITS: no.
 */
void player_start_hit_script(uint8_t script)
{
    script_slot_start(SCRIPT_SLOT_PLAYER, SCRIPT_KIND_1, script);
}

/*
 * @routine 01B9:16F RichterAnimationSound
 * WHAT IT DOES: Starts the sound list that goes with the frame on show on the player's list channel (7).
 * WAITS: no.
 */
void player_animation_sound(void)
{
    list_channel_start(LIST_CHANNEL_PLAYER, LIST_KIND_2, player_animation_sound_list(richter()->frame));
}

/*
 * @routine 01B9:0D5 RichterSpikeBelow
 * WHAT IT DOES: Probes three points at his feet for a tile with bit 1 (a spike): each point's X is its column's offset
 * pulled one pixel in toward him, its Y is his Y plus the table's by state (a row off the top of the map reads nothing).
 * WAITS: no.
 */
static bool spike_below(void)
{
    Object *o = richter();
    unsigned column;

    for (column = 0; column < SPIKE_COLUMNS; column++) {
        int8_t across = player_column_offset(column);
        TerrainPoint point;

        /* One pixel in toward him, whichever side the column lies. */
        if (across > 0)
            across--;
        else if (across < 0)
            across++;
        point = player_read_above((uint8_t)(across + object_px_x_in_screen(o)), player_foot_y(o->state));
        if (point.answer & TILE_SPIKE)
            return true;
    }
    return false;
}

/*
 * @routine 01B9:0AE RichterHitWhilePushed
 * WHAT IT DOES: While pushed (bit 0 of the push), outside camera mode $18, with no hit timer running and not above the map,
 * a spike under him is a hit of kind 6 (damage $10), and the state goes to standing.
 * WAITS: no.
 */
static void hit_while_pushed(void)
{
    Object *o = richter();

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
    o->state = STATE_STAND;
}

/*
 * @routine 01B9:1B6 RichterDeathSound
 * WHAT IT DOES: Fades the music out and plays the death's sound.
 * WAITS: no.
 */
void player_death_sound(void)
{
    fade_and_stop_sound();
    sound_play(SOUND_DEATH);
}

/*
 * @routine 01B9:1A4 RichterDie
 * WHAT IT DOES: Starts the player's death: no health, the dying flag and its timer, no speed along X, the hurt state, the
 * music out and the death's sound.
 * WAITS: no.
 */
static void die(void)
{
    g.player_health = 0;
    g.dying++;
    g.dying_timer = DEATH_TIMER;
    player_stop_x();
    richter()->state = STATE_HURT;
    player_death_sound();
}

/*
 * @routine 01B9:17A RichterDyingStep
 * WHAT IT DOES: The death's wait, a frame at a time: holds him still on frame 0 and counts the timer down; when it is out and
 * objects 1 to 15 are all empty, ends the dying (sub-step 5, script 9). An object still live at the moment the timer reaches
 * zero leaves the timer to run round again from $FF (as the original does).
 * WAITS: no.
 */
static void dying_step(void)
{
    unsigned object;

    player_stop_x();
    richter()->frame = 0;
    if (--g.dying_timer != 0)
        return;
    for (object = OWN_OBJECTS_FIRST; object < OWN_OBJECTS_END; object++) {
        if (g.objects[object].kind != 0)
            return;
        object_clear(object);
    }
    g.sub_step = DEATH_SUB_STEP;
    g.door_ready = 0;
    g.dying = 0;
    player_start_hit_script(SCRIPT_END);
}

/*
 * @routine 01BB:73D RichterInvincibleTick
 * WHAT IT DOES: Runs the invincibility a potion gives: while its timer runs, on every fourth frame his hit timer is held at $80
 * and the timer counts down, with a sound as it starts ($80) and another as it wears off ($10), a flashing script at each of
 * six marks, and his hit timer and flash back to 1 at the end.
 * WAITS: no.
 * Note: the reference (richter_state.c RichterInvincibleTick) tests for the second sound the value `compared`: the timer,
 * or, after the first sound was made (timer $80), the first call's saved bank number (tick.first.mpr4) or $31 when that call
 * was not taken. The second sound at timer $80 would play only if that bank number is $10; the reference gives no value for it,
 * so the second sound plays here on the timer's own $10 only, as it did before this pass (the question is in the NOTES).
 */
static void invincible_tick(void)
{
    Object *o = richter();
    unsigned mark;
    uint8_t timer = g.invincible_timer;

    if (timer == 0)
        return;
    g.slow_timer = 0;
    HIT_KIND(o) = INVINCIBLE_FLASH;
    if ((g.wave_counter & INVINCIBLE_FRAME_BITS) != 0)
        return;
    HIT_TIMER(o) = INVINCIBLE_HIT_TIMER;
    if (timer == INVINCIBLE_START)
        sound_play(SOUND_INVINCIBLE_START);
    else if (timer == INVINCIBLE_ENDING)
        sound_play(SOUND_INVINCIBLE_ENDING);
    timer = --g.invincible_timer;
    if (timer == 0) {
        HIT_TIMER(o) = 1;
        HIT_KIND(o) = INVINCIBLE_NORMAL;
        return;
    }
    for (mark = 0; mark < INVINCIBLE_MARKS; mark++) {
        if (timer == player_invincible_mark(mark)) {
            player_start_hit_script(player_invincible_script(mark));
            return;
        }
    }
}

/*
 * @routine 01B9:2B2 RichterHitReact
 * WHAT IT DOES: Starts the reaction to a hit: his pad's overrides off, the invulnerable frames by the hit's kind, the state
 * and step kept to come back to, the state set to hurt (9, step 0), and the hit's script (8).
 * WAITS: no.
 */
static void hit_react(void)
{
    Object *o = richter();

    player_pad_overrides_off();
    HIT_TIMER(o) = player_hit_invulnerable_frames(o->hit_taken & HIT_KINDS);
    STATE_BEFORE_HIT(o) = o->state;
    STEP_BEFORE_HIT(o) = SUBSTATE(o);
    o->state = STATE_HURT;
    SUBSTATE(o) = 0;
    player_start_hit_script(SCRIPT_HIT);
}

/* The state's handler (the record's table PlayerStateHandlers, thirteen states). */
static void run_state_handler(void)
{
    switch (richter()->state) {
    case STATE_STAND:
        player_state_stand();
        break;
    case STATE_WALK:
        player_state_walk();
        break;
    case STATE_CROUCH:
        player_state_crouch();
        break;
    case STATE_AIR:
    case STATE_AIR_B:
    case STATE_AIR_C:
        player_state_air();
        break;
    case STATE_FALL:
        player_state_fall();
        break;
    case STATE_CLIMB_LOW_EDGE:
    case STATE_CLIMB_LOW_OPEN:
        player_state_climb_low();
        break;
    case STATE_CLIMB_HIGH_EDGE:
    case STATE_CLIMB_HIGH_OPEN:
        player_state_climb_high();
        break;
    case STATE_HURT:
        player_state_hurt();
        break;
    case STATE_LAND_CROUCH:
        player_state_land_crouch();
        break;
    default:
        /* PlayerStateHandlers (the disc, sector $1B9 offset $27E) has thirteen words, A3D6 A739 A85E ABBD A963 AF54 AF54 B1B6 B1B6
           B227 AE5E ABBD ABBD; the word after them is 9864, outside the overlay's code, so a state of 13 or more has no handler. */
        fprintf(stderr, "run_state_handler: state %u, the table has 13 states (0 to 12)\n", (unsigned)richter()->state);
        exit(1);
    }
}

/*
 * From the hit's aftermath on: the blink a hit leaves (presses of the pad shake it off, eight free him), a pad cut to its
 * directions above the map, and the state's handler. While blinking, out of the hurt state, and until a press is counted to
 * eight, the frame ends here without running the state's handler.
 */
static void after_hit(void)
{
    Object *o = richter();

    if (g.held != 0 && o->state != STATE_HURT) {
        if (g.held_count == 0) {
            player_start_hit_script(SCRIPT_BLINK_START);
            g.held_count++;
        }
        if (g.pad_pressed == 0)
            return;
        g.held_count++;
        if (g.held_count != BLINK_PRESSES)
            return;
        g.held = 0;
        player_start_hit_script(SCRIPT_END);
    }
    if (object_px_y(o) >= BELOW_THE_MAP * 0x100) {
        g.pad_held &= PAD_DIRECTIONS;
        g.pad_pressed &= PAD_DIRECTIONS;
    }
    run_state_handler();
}

/* A hit paid for in health: the hit timer, then the blink's script, or the reaction; then on as after any hit. */
static void hit_taken(void)
{
    Object *o = richter();

    HIT_TIMER(o) = HIT_TIMER_TAKEN;
    if (g.held != 0) {
        player_start_hit_script(SCRIPT_BLINK_HIT);
        o->hit_taken = 0;
    } else {
        hit_react();
    }
    after_hit();
}

/*
 * @routine 01B9:298 RichterOutOfHealth
 * WHAT IT DOES: The health has run out: with the keep-one-point flag at 1 he keeps one point and takes the hit; otherwise
 * the sub-mode's step 4 ends the life, with the life-lost sound, and the frame ends.
 * WAITS: no.
 */
static void out_of_health(void)
{
    g.player_health = 0;
    if (g.keeps_last_point == 1) {
        g.player_health = 1;
        hit_taken();
        return;
    }
    g.sub_step = LIFE_LOST_SUB_STEP;
    g.door_ready = 0;
    sound_play(SOUND_LIFE_LOST);
}

/*
 * @routine 01B9:1BE RichterStateFrame
 * WHAT IT DOES: The state's frame: the death in progress; falling off the bottom of the map is death; the potion's
 * invincibility; the hit timer; a hit in hit_taken (of kind 5 only when he may go above the map) taken off the health; the
 * blink a hit can leave, which presses shake off; then the state's handler.
 * WAITS: no.
 */
static void state_frame(void)
{
    Object *o = richter();
    uint8_t damage, health;
    int16_t y = object_px_y_signed(o);

    if (g.dying != 0) {
        dying_step();
        return;
    }
    /* fallen from the map (richter_state.c RichterStateFrame: `!(Y high & 0x80) && (Y high == 1 || Y low == 0xFF)`): not above the
       map (the whole pixel Y not negative), and on its screen 1, or with a pixel low byte of $FF. The reference tests the screen
       number and the low byte, and no one-value test gives the same on every Y, so it reads them by the named part readers. */
    if (y >= 0 && (object_y_screen(o) == 1 || object_px_y_in_screen(o) == 0xFF)) {
        die();
        return;
    }
    invincible_tick();
    if (HIT_TIMER(o) != 0) {
        o->hit_taken = 0;
        if (--HIT_TIMER(o) != 0) {
            after_hit();
            return;
        }
        if ((g.held | g.slow_timer) == 0)
            player_start_hit_script(SCRIPT_END);
    }
    if (o->hit_taken == 0) {
        after_hit();
        return;
    }
    if ((o->hit_taken & HIT_KINDS) == HIT_KIND_IGNORED && g.may_leave_top == 0) {
        o->hit_taken = 0;
        after_hit();
        return;
    }
    health = g.player_health;
    damage = HIT_DAMAGE(o);
    g.player_health = (uint8_t)(health - damage);
    if (health < damage || g.player_health == 0)
        out_of_health();
    else
        hit_taken();
}

/*
 * @routine 01B9:04B RichterFrame
 * WHAT IT DOES: One frame of Richter: the pad, forced while the forced-pad count runs down; the pad's overrides cleared; a spike
 * while pushed; the state's frame; the turn window and the item's hearts; the animation's sound when the frame on show
 * changed; his hitbox from the table by frame.
 * WAITS: no.
 * Note: his movement is not made here: the handlers set his speeds and the camera moves him later in the frame.
 */
WaitRun player_frame(void)
{
    Object *o = richter();
    uint8_t forced_left = 0;
    uint8_t before;
    PlayerHitbox box;

    if (PAD_FORCE_FRAMES(o) != 0) {
        g.pad_previous = g.pad_held;
        g.pad_held = PAD_FORCED(o);
        g.pad_pressed = PAD_FORCED(o);
        forced_left = --PAD_FORCE_FRAMES(o);
    }
    if (forced_left == 0) {
        g.start_pose = 0;
        player_read_pad();
    }
    g.pad_pressed |= (uint8_t)(g.forced_press | g.forced_press_b);
    before = o->frame;
    player_clear_pad_overrides();
    hit_while_pushed();
    state_frame();
    player_check_turn_window();
    player_check_item_hearts();
    if (o->frame != before)
        player_animation_sound();
    box = player_animation_hitbox(player_animation_hitbox_index(o->frame));
    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    return WAIT_DONE;
}
